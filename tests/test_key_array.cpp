// Host tests for CKeyArray (reversed, not device-verified).
// Stubs for the already-reversed externals
// (CFileMgr::Read_old, CKeyGen::GetUppercaseKey) are weak
// and out-of-line so the real definitions win if linked;
// libc/libm/std::/new/delete are never stubbed.

#undef NDEBUG

#include "../source/game/Core/KeyArray.h"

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
static uint32 g_searchHash;
static const char* g_searchKey;
static int g_hashCalls;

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

WEAK uint32 stub_GetUppercaseKey(const char* str)
    asm("_ZN7CKeyGen15GetUppercaseKeyEPKc");
WEAK uint32 stub_GetUppercaseKey(const char* str) {
    g_searchKey = str;
    g_hashCalls++;
    return g_searchHash;
}

// ---- helpers ----------------------------------------------------------
static void SetFileEntries(const uint32 (*entries)[2],
                           std::size_t count,
                           std::size_t trailing = 0) {
    g_fileData.assign(count * 8 + trailing, 0xEE);
    for (std::size_t i = 0; i < count; i++) {
        std::memcpy(&g_fileData[i * 8], &entries[i][0], 4);
        std::memcpy(&g_fileData[i * 8 + 4], &entries[i][1], 4);
    }
}

static CKeyArray MakeArray(const uint32* hashes, uint32 count,
                           uint16* dataBase) {
    CKeyArray keys;
    keys.pBuffer = count ? new CKeyEntry[count] : nullptr;
    keys.Count = count;
    for (uint32 i = 0; i < count; i++) {
        keys.pBuffer[i].pData = dataBase + i;
        keys.pBuffer[i].TextHashKey = hashes[i];
    }
    return keys;
}

int main() {
    // Layout is pinned in KeyArray.h; spot-check here too.
    CHECK(sizeof(CKeyArray) == 0x10 && sizeof(CKeyEntry) == 0x10);

    // ---- Load: entries, offset, flag/result ignored -------------
    {
        const uint32 raw[][2] = {{0, 10}, {4, 20}, {0xFFFFFFF0u, 30}};
        SetFileEntries(raw, 3);
        g_readCalls = 0;
        g_readResult = -5; // ignored by Load (quirk)
        CKeyArray keys{nullptr, 999};
        uint32 offset = 100;
        uint8 ok = CKeyArray_Load(&keys, 24, 0x1234, &offset, 0xFF);
        CHECK(ok == 1);
        CHECK(keys.Count == 3 && keys.pBuffer != nullptr);
        CHECK(offset == 124);
        CHECK(g_readCalls == 1 && g_readFile == 0x1234 &&
              g_readSize == 24);
        CHECK(keys.pBuffer[0].pData ==
              reinterpret_cast<uint16*>(std::uintptr_t(0)));
        CHECK(keys.pBuffer[1].pData ==
              reinterpret_cast<uint16*>(std::uintptr_t(4)));
        // dataOffset zero-extends, never sign-extends.
        CHECK(keys.pBuffer[2].pData ==
              reinterpret_cast<uint16*>(std::uintptr_t(0xFFFFFFF0u)));
        CHECK(keys.pBuffer[0].TextHashKey == 10 &&
              keys.pBuffer[1].TextHashKey == 20 &&
              keys.pBuffer[2].TextHashKey == 30);
        CKeyArray_Unload(&keys);
        CHECK(keys.pBuffer == nullptr && keys.Count == 0);
        CKeyArray_Unload(&keys); // double unload is a no-op
        CHECK(keys.pBuffer == nullptr && keys.Count == 0);
    }

    // ---- Load: size not a multiple of 8 ---------------------------
    {
        const uint32 raw[][2] = {{8, 77}};
        SetFileEntries(raw, 1, 5); // 13 bytes total
        g_readResult = 13;
        CKeyArray keys{nullptr, 0};
        uint32 offset = 7;
        CHECK(CKeyArray_Load(&keys, 13, 1, &offset, 0) == 1);
        CHECK(keys.Count == 1);          // 13 >> 3
        CHECK(offset == 20);             // full size counted
        CHECK(g_readSize == 13);
        CHECK(keys.pBuffer[0].TextHashKey == 77);
        CKeyArray_Unload(&keys);
    }

    // ---- Load: size 0, previous buffer leaked not freed -----------
    {
        SetFileEntries(nullptr, 0);
        CKeyArray keys{nullptr, 0};
        uint32 offset = 42;
        CHECK(CKeyArray_Load(&keys, 0, 1, &offset, 1) == 1);
        CHECK(keys.Count == 0 && offset == 42 && g_readSize == 0);
        CKeyEntry* first = keys.pBuffer;
        // Reload overwrites pBuffer without freeing the old one.
        const uint32 raw[][2] = {{0, 1}};
        SetFileEntries(raw, 1);
        CHECK(CKeyArray_Load(&keys, 8, 1, &offset, 1) == 1);
        CHECK(keys.pBuffer != first && keys.Count == 1);
        delete[] first; // leaked by Load; test cleans up itself
        CKeyArray_Unload(&keys);
    }

    // ---- Unload: null buffer still clears Count -------------------
    {
        CKeyArray keys{nullptr, 5};
        CKeyArray_Unload(&keys);
        CHECK(keys.pBuffer == nullptr && keys.Count == 0);
    }

    // ---- Update: raw byte rebase, Count 0 no deref ----------------
    {
        uint16 storage[4] = {1, 2, 3, 4};
        const uint32 hashes[] = {10, 20};
        CKeyArray keys = MakeArray(hashes, 2, storage);
        keys.pBuffer[0].pData =
            reinterpret_cast<uint16*>(std::uintptr_t(0));
        keys.pBuffer[1].pData =
            reinterpret_cast<uint16*>(std::uintptr_t(4));
        CKeyArray_Update(&keys, storage);
        // Byte addition: +4 bytes, not +4 GxtChars.
        CHECK(keys.pBuffer[0].pData == storage);
        CHECK(keys.pBuffer[1].pData ==
              reinterpret_cast<uint16*>(
                  reinterpret_cast<std::uintptr_t>(storage) + 4));
        CKeyArray_Update(&keys, nullptr); // unchanged
        CHECK(keys.pBuffer[0].pData == storage);
        CKeyArray_Unload(&keys);

        CKeyArray empty{nullptr, 0};
        CKeyArray_Update(&empty, storage); // must not deref null
        CHECK(empty.pBuffer == nullptr && empty.Count == 0);
    }

    // ---- BinarySearch: hits, misses, subrange, empty range --------
    {
        uint16 storage[8] = {};
        const uint32 hashes[] = {10, 20, 30, 40, 50};
        CKeyArray keys = MakeArray(hashes, 5, storage);
        CHECK(CKeyArray_BinarySearch(&keys, 10, keys.pBuffer, 0, 4) ==
              &keys.pBuffer[0]);
        CHECK(CKeyArray_BinarySearch(&keys, 30, keys.pBuffer, 0, 4) ==
              &keys.pBuffer[2]);
        CHECK(CKeyArray_BinarySearch(&keys, 50, keys.pBuffer, 0, 4) ==
              &keys.pBuffer[4]);
        CHECK(CKeyArray_BinarySearch(&keys, 25, keys.pBuffer, 0, 4) ==
              nullptr);
        CHECK(CKeyArray_BinarySearch(&keys, 5, keys.pBuffer, 0, 4) ==
              nullptr);
        CHECK(CKeyArray_BinarySearch(&keys, 99, keys.pBuffer, 0, 4) ==
              nullptr);
        // Subrange excludes outside entries.
        CHECK(CKeyArray_BinarySearch(&keys, 10, keys.pBuffer, 1, 3) ==
              nullptr);
        CHECK(CKeyArray_BinarySearch(&keys, 40, keys.pBuffer, 1, 3) ==
              &keys.pBuffer[3]);
        // lo > hi, and self is ignored (null self works).
        CHECK(CKeyArray_BinarySearch(&keys, 10, keys.pBuffer, 3, 2) ==
              nullptr);
        CHECK(CKeyArray_BinarySearch(nullptr, 20, keys.pBuffer, 0,
                                     4) == &keys.pBuffer[1]);
        // Negative lo: mid truncates toward zero, index (uint16)mid.
        CHECK(CKeyArray_BinarySearch(&keys, 10, keys.pBuffer, -1, 1) ==
              &keys.pBuffer[0]);
        CKeyArray_Unload(&keys);
    }

    // ---- BinarySearch: int16 bound wrap keeps searching -----------
    {
        std::vector<CKeyEntry> big(32769);
        for (auto& e : big) {
            e.pData = nullptr;
            e.TextHashKey = 0;
        }
        // lo == hi == 32767, entry hash < target: lo wraps to
        // -32768, mid becomes 0, entries[0] matches.
        big[0].TextHashKey = 100;
        big[32767].TextHashKey = 50;
        CHECK(CKeyArray_BinarySearch(nullptr, 100, big.data(), 32767,
                                     32767) == &big[0]);
        // lo == hi == -32768: index (uint16)mid == 32768, entry
        // hash > target: hi wraps to 32767, mid becomes 0.
        big[32768].TextHashKey = 200;
        CHECK(CKeyArray_BinarySearch(nullptr, 100, big.data(), -32768,
                                     -32768) == &big[0]);
    }

    // ---- Search: found / not found / empty / Count truncation -----
    {
        uint16 storage[8] = {11, 22, 33};
        const uint32 hashes[] = {10, 20, 30};
        CKeyArray keys = MakeArray(hashes, 3, storage);
        uint8 found = 0xAB;
        g_searchHash = 20;
        g_hashCalls = 0;
        uint16* hit = CKeyArray_Search(&keys, "SOMEKEY", &found);
        CHECK(hit == &storage[1] && found == 1);
        CHECK(g_hashCalls == 1 &&
              std::strcmp(g_searchKey, "SOMEKEY") == 0);
        found = 0xAB;
        g_searchHash = 25;
        CHECK(CKeyArray_Search(&keys, "MISS", &found) == nullptr &&
              found == 0);
        CKeyArray_Unload(&keys);

        CKeyArray empty{nullptr, 0};
        found = 0xAB;
        g_searchHash = 10;
        CHECK(CKeyArray_Search(&empty, "X", &found) == nullptr &&
              found == 0);

        // Count > 32768: hi = (int16)(Count - 1) is negative, so
        // even a matching first entry is never found (quirk).
        CKeyArray huge = MakeArray(hashes, 3, storage);
        huge.Count = 32769;
        found = 0xAB;
        g_searchHash = 10;
        CHECK(CKeyArray_Search(&huge, "X", &found) == nullptr &&
              found == 0);
        huge.Count = 65536;
        found = 0xAB;
        CHECK(CKeyArray_Search(&huge, "X", &found) == nullptr &&
              found == 0);
        huge.Count = 3;
        CKeyArray_Unload(&huge);
    }

    if (failures == 0)
        std::printf("test_key_array: all checks passed\n");
    return failures ? 1 : 0;
}
