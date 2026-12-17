// Host tests for the Core/World.cpp global array destructors
// (WorldFree2, reversed, not device-verified). Weak stubs for
// the already-reversed external functions
// (CPlayerPedData::~CPlayerPedData,
// CPtrListSingleLink::Flush, CPtrListDoubleLink::Flush);
// storage for the CWorld static arrays is defined here as raw
// buffers under their original mangled names, so no
// constructor/destructor of the canonical types runs. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs.
#include "../source/game/Core/WorldFree2.h"

#include <cstddef>
#include <cstdio>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- external storage (data symbols, defined here) ----
// Sizes/strides TERAMATI: Players 2*0x1D8, ms_aSectors
// 14400*0x10, ms_aRepeatSectors 256*0x18, ms_aLodPtrLists
// 900*0x08.
alignas(16) char g_players[2 * 0x1D8]
    asm("_ZN6CWorld7PlayersE");
alignas(16) char g_sectors[14400 * 0x10]
    asm("_ZN6CWorld11ms_aSectorsE");
alignas(16) char g_repeatSectors[256 * 0x18]
    asm("_ZN6CWorld17ms_aRepeatSectorsE");
alignas(16) char g_lodPtrLists[900 * 0x8]
    asm("_ZN6CWorld15ms_aLodPtrListsE");

// ---- call recording ----
// Codes: 1000+player, 100000+sector (building, single),
// 200000+sector (dummy, double), 300000+repeat*3+list
// (double), 400000+lod (single), -1 = unexpected pointer.
static int32 g_codes[40000];
static int32 g_count;
static void Record(int32 code) {
    if (g_count < 40000)
        g_codes[g_count] = code;
    g_count++;
}
static std::ptrdiff_t Offset(const char* base, const void* p) {
    return static_cast<const char*>(p) - base;
}

// ---- weak stubs: reversed externals ----
__attribute__((weak)) void stubPedDataDtor(void* self)
    asm("_ZN14CPlayerPedDataD1Ev");
__attribute__((weak)) void stubPedDataDtor(void* self) {
    std::ptrdiff_t off = Offset(g_players, self);
    // Only the +0x08 subobject of each element (quirk).
    CHECK(off == 0x8 || off == 0x1D8 + 0x8);
    Record(1000 + static_cast<int32>((off - 0x8) / 0x1D8));
}

__attribute__((weak)) void stubSingleFlush(void* self)
    asm("_ZN18CPtrListSingleLink5FlushEv");
__attribute__((weak)) void stubSingleFlush(void* self) {
    std::ptrdiff_t sectorOff = Offset(g_sectors, self);
    std::ptrdiff_t lodOff = Offset(g_lodPtrLists, self);
    if (sectorOff >= 0 &&
        sectorOff < static_cast<std::ptrdiff_t>(sizeof(g_sectors))) {
        CHECK(sectorOff % 0x10 == 0); // building list at +0x00
        Record(100000 + static_cast<int32>(sectorOff / 0x10));
    } else if (lodOff >= 0 &&
               lodOff <
                   static_cast<std::ptrdiff_t>(sizeof(g_lodPtrLists))) {
        CHECK(lodOff % 0x8 == 0);
        Record(400000 + static_cast<int32>(lodOff / 0x8));
    } else {
        Record(-1);
    }
}

__attribute__((weak)) void stubDoubleFlush(void* self)
    asm("_ZN18CPtrListDoubleLink5FlushEv");
__attribute__((weak)) void stubDoubleFlush(void* self) {
    std::ptrdiff_t sectorOff = Offset(g_sectors, self);
    std::ptrdiff_t repeatOff = Offset(g_repeatSectors, self);
    if (sectorOff >= 0 &&
        sectorOff < static_cast<std::ptrdiff_t>(sizeof(g_sectors))) {
        CHECK(sectorOff % 0x10 == 0x8); // dummy list at +0x08
        Record(200000 +
               static_cast<int32>((sectorOff - 0x8) / 0x10));
    } else if (repeatOff >= 0 &&
               repeatOff < static_cast<std::ptrdiff_t>(
                               sizeof(g_repeatSectors))) {
        CHECK(repeatOff % 0x8 == 0);
        Record(300000 + static_cast<int32>(repeatOff / 0x8));
    } else {
        Record(-1);
    }
}

int main() {
    // Layout pins (also in WorldFree2.cpp / World.h).
    CHECK(sizeof(CPlayerInfo) == 0x1D8);
    CHECK(sizeof(CSector) == 0x10);
    CHECK(sizeof(CRepeatSector) == 0x18);
    CHECK(sizeof(CPtrListSingleLink) == 0x8);
    CHECK(sizeof(CPtrListDoubleLink) == 0x8);

    // 0x235AA8: Players[1] ped-data, then Players[0].
    g_count = 0;
    WorldFree2GlobalArrayDtor();
    CHECK(g_count == 2);
    CHECK(g_codes[0] == 1001);
    CHECK(g_codes[1] == 1000);

    // 0x235AD4: sectors 14399..0, dummy before building.
    g_count = 0;
    WorldFree2GlobalArrayDtor4();
    CHECK(g_count == 14400 * 2);
    for (int32 n = 0; n < 14400; n++) {
        int32 i = 14399 - n;
        CHECK(g_codes[2 * n] == 200000 + i);
        CHECK(g_codes[2 * n + 1] == 100000 + i);
    }

    // 0x235B24: repeat sectors 255..0, lists [2], [1], [0].
    g_count = 0;
    WorldFree2GlobalArrayDtor6();
    CHECK(g_count == 256 * 3);
    for (int32 n = 0; n < 256; n++) {
        int32 i = 255 - n;
        CHECK(g_codes[3 * n] == 300000 + i * 3 + 2);
        CHECK(g_codes[3 * n + 1] == 300000 + i * 3 + 1);
        CHECK(g_codes[3 * n + 2] == 300000 + i * 3 + 0);
    }

    // 0x235B74: LOD lists 899..0.
    g_count = 0;
    WorldFree2GlobalArrayDtor8();
    CHECK(g_count == 900);
    for (int32 n = 0; n < 900; n++)
        CHECK(g_codes[n] == 400000 + (899 - n));

    if (failures == 0)
        std::printf("test_world_free2: all checks passed\n");
    return failures ? 1 : 0;
}
