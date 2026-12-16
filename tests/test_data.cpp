// Host tests for CData (reversed, not device-verified).
// The stub for the already-reversed external
// (CFileMgr::Read_old) is weak and out-of-line so the real
// definition wins if linked; libc/libm/std::/new/delete
// are never stubbed.

#undef NDEBUG

#include "../source/game/Core/Data.h"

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
static int32 g_readSize;
static int g_readCalls;
static int32 g_readResult;

WEAK int32 stub_Read_old(unsigned long long file, char* buf,
                         int32 size)
    asm("_ZN8CFileMgr8Read_oldEyPci");
WEAK int32 stub_Read_old(unsigned long long file, char* buf,
                         int32 size) {
    g_readFile = file;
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

static void SetFileChars(const uint16* chars, std::size_t count) {
    g_fileData.assign(count * 2, 0);
    if (count)
        std::memcpy(g_fileData.data(), chars, count * 2);
}

int main() {
    // Layout is pinned in Data.h; spot-check here too.
    CHECK(sizeof(CData) == 0x10);

    // ---- Load: contents, offset, flag/result ignored --------------
    {
        const uint16 raw[] = {0x0041, 0x00E9, 0x1234};
        SetFileChars(raw, 3);
        g_readCalls = 0;
        g_readResult = -5; // ignored by Load (quirk)
        CData data{nullptr, 999};
        uint32 offset = 100;
        uint8 ok = CData_Load(&data, 6, 0x1234, &offset, 0xFF);
        CHECK(ok == 1);
        CHECK(data.Count == 3 && data.pBuffer != nullptr);
        CHECK(offset == 106);
        CHECK(g_readCalls == 1 && g_readFile == 0x1234 &&
              g_readSize == 6);
        CHECK(data.pBuffer[0] == 0x0041 &&
              data.pBuffer[1] == 0x00E9 &&
              data.pBuffer[2] == 0x1234);
        CData_Unload(&data);
        CHECK(data.pBuffer == nullptr && data.Count == 0);
        CData_Unload(&data); // double unload is a no-op
        CHECK(data.pBuffer == nullptr && data.Count == 0);
    }

    // ---- Load: odd size truncates Count, full size read/offset ----
    {
        // Only 4 file bytes are supplied so the stub does not
        // reproduce the original's 1-byte heap overrun; the
        // requested read size is what is pinned here.
        const uint16 raw[] = {7, 8};
        SetFileChars(raw, 2);
        g_readResult = 5;
        CData data{nullptr, 0};
        uint32 offset = 7;
        CHECK(CData_Load(&data, 5, 1, &offset, 0) == 1);
        CHECK(data.Count == 2);   // 5 >> 1
        CHECK(offset == 12);      // full size counted
        CHECK(g_readSize == 5);   // full size requested
        CHECK(data.pBuffer[0] == 7 && data.pBuffer[1] == 8);
        CData_Unload(&data);

        // Size 1: Count 0, still reads/offsets 1 byte.
        g_fileData.clear();
        offset = 0;
        CHECK(CData_Load(&data, 1, 1, &offset, 1) == 1);
        CHECK(data.Count == 0 && offset == 1 && g_readSize == 1);
        CData_Unload(&data);
    }

    // ---- Load: size 0, previous buffer leaked not freed -----------
    {
        SetFileChars(nullptr, 0);
        CData data{nullptr, 0};
        uint32 offset = 42;
        CHECK(CData_Load(&data, 0, 1, &offset, 1) == 1);
        CHECK(data.Count == 0 && offset == 42 && g_readSize == 0);
        uint16* first = data.pBuffer;
        // Reload overwrites pBuffer without freeing the old one.
        const uint16 raw[] = {0xBEEF};
        SetFileChars(raw, 1);
        CHECK(CData_Load(&data, 2, 1, &offset, 1) == 1);
        CHECK(data.pBuffer != first && data.Count == 1 &&
              data.pBuffer[0] == 0xBEEF && offset == 44);
        delete[] first; // leaked by Load; test cleans up itself
        CData_Unload(&data);
    }

    // ---- Load: *offset wraps as uint32 ----------------------------
    {
        const uint16 raw[] = {1, 2};
        SetFileChars(raw, 2);
        CData data{nullptr, 0};
        uint32 offset = 0xFFFFFFFEu;
        CHECK(CData_Load(&data, 4, 1, &offset, 0) == 1);
        CHECK(offset == 2);
        CData_Unload(&data);
    }

    // ---- Unload: null buffer still clears Count -------------------
    {
        CData data{nullptr, 5};
        CData_Unload(&data);
        CHECK(data.pBuffer == nullptr && data.Count == 0);
    }

    if (failures == 0)
        std::printf("test_data: all checks passed\n");
    return failures ? 1 : 0;
}
