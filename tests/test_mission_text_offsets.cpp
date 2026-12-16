// Host tests for CMissionTextOffsets (reversed, not
// device-verified). The stub for the already-reversed
// external (CFileMgr::Read_old) is weak and out-of-line
// so the real definition wins if linked;
// libc/libm/std::/new/delete are never stubbed. The
// entries > 0xFFFF hang and the >2 GiB negative read size
// are not exercised (they would hang / need a huge file);
// the no-clamp overrun past OffsetEntries[200] is pinned
// with a guard area behind the object instead.

#undef NDEBUG

#include "../source/game/Core/MissionTextOffsets.h"

#include <cstdio>
#include <cstring>
#include <vector>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

#define WEAK __attribute__((weak))

// ---- stub state -----------------------------------------------------
static std::vector<uint8> g_fileData;
static unsigned long long g_readFile;
static char* g_readBuf;
static int32 g_readSize;
static int g_readCalls;
static int32 g_readResult;

WEAK int32 stub_Read_old(unsigned long long file, char* buf,
                         int32 size)
    asm("_ZN8CFileMgr8Read_oldEyPci");
WEAK int32 stub_Read_old(unsigned long long file, char* buf,
                         int32 size) {
    g_readFile = file;
    g_readBuf = buf;
    g_readSize = size;
    g_readCalls++;
    if (size > 0) {
        std::size_t n = g_fileData.size();
        if (n > static_cast<std::size_t>(size))
            n = static_cast<std::size_t>(size);
        std::memcpy(buf, g_fileData.data(), n);
    }
    return g_readResult;
}

static void SetEntries(const char* stems, const uint32* offsets,
                       std::size_t count) {
    g_fileData.assign(count * 12, 0);
    for (std::size_t i = 0; i < count; i++) {
        std::memcpy(&g_fileData[i * 12], stems + i * 8, 8);
        std::memcpy(&g_fileData[i * 12 + 8], &offsets[i], 4);
    }
}

int main() {
    // Layout is pinned in MissionTextOffsets.h; spot-check.
    CHECK(sizeof(MissionTextOffset) == 0xC);
    CHECK(sizeof(CMissionTextOffsets) == 0x964);

    // ---- Load: contents, offset, unused/result ignored -------------
    {
        const char stems[16] = {'M', 'A', 'I', 'N', 0, 0, 0, 0,
                                'S', 'W', 'E', 'E', 'T', 0, 0, 0};
        const uint32 offsets[2] = {0x1234, 0xABCDE};
        SetEntries(stems, offsets, 2);
        g_readCalls = 0;
        g_readResult = -5; // ignored by Load (quirk)
        CMissionTextOffsets obj;
        std::memset(&obj, 0xFF, sizeof(obj));
        uint32 offset = 100;
        CMissionTextOffsets_Load(&obj, 24, 0x1234, &offset, -777);
        CHECK(obj.NumberOfEntries == 2);
        CHECK(offset == 124);
        CHECK(g_readCalls == 1 && g_readFile == 0x1234 &&
              g_readSize == 24 &&
              g_readBuf == reinterpret_cast<char*>(&obj));
        CHECK(std::memcmp(obj.OffsetEntries[0].KeyStem, "MAIN",
                          5) == 0);
        CHECK(obj.OffsetEntries[0].Offset == 0x1234);
        CHECK(std::memcmp(obj.OffsetEntries[1].KeyStem, "SWEET",
                          6) == 0);
        CHECK(obj.OffsetEntries[1].Offset == 0xABCDE);
        // Trailing int32 is ignored: another value, same result.
        offset = 0;
        CMissionTextOffsets_Load(&obj, 24, 0x1234, &offset,
                                 0x7FFFFFFF);
        CHECK(obj.NumberOfEntries == 2 && offset == 24);
    }

    // ---- Remainder size % 12 is neither read nor counted -----------
    {
        const char stems[8] = {'A', 0, 0, 0, 0, 0, 0, 0};
        const uint32 offsets[1] = {42};
        SetEntries(stems, offsets, 1);
        g_fileData.resize(23, 0xEE); // 11 remainder bytes present
        CMissionTextOffsets obj;
        std::memset(&obj, 0, sizeof(obj));
        uint32 offset = 7;
        CMissionTextOffsets_Load(&obj, 23, 1, &offset, 0);
        CHECK(obj.NumberOfEntries == 1);
        CHECK(offset == 19);    // 7 + 12, remainder dropped
        CHECK(g_readSize == 12);
        CHECK(obj.OffsetEntries[0].Offset == 42);
        CHECK(obj.OffsetEntries[1].KeyStem[0] == 0);
    }

    // ---- Size < 12: zero entries, still reads/offsets 0 ------------
    for (uint32 size : {0u, 1u, 11u}) {
        g_fileData.assign(11, 0xEE);
        CMissionTextOffsets obj;
        std::memset(&obj, 0xFF, sizeof(obj));
        obj.NumberOfEntries = 199;
        uint32 offset = 42;
        CMissionTextOffsets_Load(&obj, size, 1, &offset, 3);
        CHECK(obj.NumberOfEntries == 0);
        CHECK(offset == 42 && g_readSize == 0);
        CHECK(obj.OffsetEntries[0].KeyStem[0] ==
              static_cast<char>(0xFF)); // untouched
    }

    // ---- Offset wraps as uint32 ------------------------------------
    {
        g_fileData.assign(12, 0);
        CMissionTextOffsets obj;
        uint32 offset = 0xFFFFFFF8u;
        CMissionTextOffsets_Load(&obj, 12, 1, &offset, 0);
        CHECK(offset == 4);
        CHECK(obj.NumberOfEntries == 1);
    }

    // ---- No clamp at 200: entry 200 overruns into the guard --------
    // and NumberOfEntries (overwritten by the read) is stored last.
    {
        const std::size_t count = 201;
        g_fileData.assign(count * 12, 0);
        for (std::size_t i = 0; i < count; i++) {
            uint32 off = static_cast<uint32>(i * 10);
            std::memcpy(&g_fileData[i * 12 + 8], &off, 4);
        }
        // Poison the bytes that land on NumberOfEntries (+0x960,
        // i.e. entry 200's KeyStem) so only the final store can
        // produce 201.
        std::memset(&g_fileData[200 * 12], 0xFF, 8);
        struct Guarded {
            CMissionTextOffsets obj;
            uint8 guard[64];
        };
        Guarded g;
        std::memset(&g, 0, sizeof(g));
        uint32 offset = 0;
        CMissionTextOffsets_Load(&g.obj,
                                 static_cast<uint32>(count * 12),
                                 1, &offset, 0);
        CHECK(g.obj.NumberOfEntries == 201);
        CHECK(offset == count * 12 && g_readSize ==
              static_cast<int32>(count * 12));
        CHECK(g.obj.OffsetEntries[199].Offset == 1990);
        // Entry 200's Offset field lands in the guard area.
        uint32 guardOff;
        std::memcpy(&guardOff, &g.guard[4], 4);
        CHECK(guardOff == 2000);
    }

    if (failures == 0)
        std::printf("test_mission_text_offsets: all checks "
                    "passed\n");
    return failures ? 1 : 0;
}
