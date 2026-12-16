// Host tests for CStuntJumpManager::Save/Load (reversed, NOT
// verified on device). The CStuntJumpManager statics (defined in
// Control/StuntJumpManager.cpp) and the CGenericGameStorage
// work-buffer entry points (defined in Core/GenericGameStorage.cpp)
// are already reversed elsewhere, so their definitions here are
// weak out-of-line stubs that yield to the real ones when linked.
// malloc/free/memcpy are libc and are not stubbed. No base class
// is involved (all-static). The load stub records a nullptr
// destination instead of memcpying into it like the real one
// would; that only affects the pool-full case, where the point
// under test is that the call happens at all.

#undef NDEBUG
#include "../source/game/Core/StuntJumpManagerSaveLoad.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)

#define WEAK __attribute__((weak))

// ---- weak stubs: already reversed elsewhere ----------------------
WEAK CStuntJumpPool* CStuntJumpManager::mp_poolStuntJumps;
WEAK int32 CStuntJumpManager::m_iNumJumps;
WEAK int32 CStuntJumpManager::m_iNumCompleted; // untouched check

static std::vector<uint8> g_saved;
static std::vector<int32> g_saveSizes;
static bool g_saveResult = true;
static std::vector<uint8> g_loadSrc;
static std::size_t g_loadPos = 0;
static std::vector<void*> g_loadPtrs;
static std::vector<int32> g_loadSizes;
static bool g_loadWrites = true;

WEAK bool CGenericGameStorage::_SaveDataToWorkBuffer(void* data,
                                                     int32 size) {
    g_saveSizes.push_back(size);
    const uint8* p = static_cast<const uint8*>(data);
    g_saved.insert(g_saved.end(), p, p + size);
    return g_saveResult;
}

WEAK bool CGenericGameStorage::_LoadDataFromWorkBuffer(void* data,
                                                       int32 size) {
    g_loadPtrs.push_back(data);
    g_loadSizes.push_back(size);
    if (g_loadWrites && data)
        std::memcpy(data, g_loadSrc.data() + g_loadPos,
                    static_cast<std::size_t>(size));
    g_loadPos += static_cast<std::size_t>(size);
    return g_loadWrites;
}

// ---- fixtures ----------------------------------------------------
static CStuntJump g_storage[256];
static uint8 g_flags[256];
static CStuntJumpPool g_pool;

static void ResetPool(int32 size, int32 freeIndex) {
    std::memset(static_cast<void*>(g_storage), 0, sizeof(g_storage));
    std::memset(g_flags, 0x80, sizeof(g_flags)); // all free, gen 0
    g_pool.m_aStorage = g_storage;
    g_pool.m_aFlags = g_flags;
    g_pool.m_nSize = size;
    g_pool.m_nFreeIndex = freeIndex;
    g_pool.m_bOwnsArrays = false;
    CStuntJumpManager::mp_poolStuntJumps = &g_pool;
    CStuntJumpManager::m_iNumJumps = 0;
    CStuntJumpManager::m_iNumCompleted = 77;
    g_saved.clear();
    g_saveSizes.clear();
    g_saveResult = true;
    g_loadSrc.clear();
    g_loadPos = 0;
    g_loadPtrs.clear();
    g_loadSizes.clear();
    g_loadWrites = true;
}

// Fill a slot with a recognisable raw pattern (incl. tail padding).
static void FillSlot(int32 i, uint8 seed) {
    uint8* p = reinterpret_cast<uint8*>(&g_storage[i]);
    for (int32 b = 0; b < 0x44; ++b)
        p[b] = static_cast<uint8>(seed + b);
    g_flags[i] = 0x01; // occupied
}

static void PushLoadCount(int32 count) {
    const uint8* p = reinterpret_cast<const uint8*>(&count);
    g_loadSrc.insert(g_loadSrc.end(), p, p + 4);
}

static void PushLoadRecord(uint8 seed) {
    for (int32 b = 0; b < 0x44; ++b)
        g_loadSrc.push_back(static_cast<uint8>(seed + b));
}

static bool SlotEquals(int32 i, uint8 seed) {
    const uint8* p = reinterpret_cast<const uint8*>(&g_storage[i]);
    for (int32 b = 0; b < 0x44; ++b)
        if (p[b] != static_cast<uint8>(seed + b))
            return false;
    return true;
}

int main() {
    CHECK(sizeof(CStuntJump) == 0x44);

    // ---- Save: count static + occupied slots in order, raw ----
    // m_nSize is 4 but the scan is a hardcoded 256 (quirk): the
    // occupied slot 200 is written too. The count (999) need not
    // match the 3 records written (quirk).
    ResetPool(4, 3);
    FillSlot(0, 0x10);
    FillSlot(2, 0x40);
    FillSlot(200, 0x70);
    g_flags[1] = 0xFF; // free (sign bit), skipped
    CStuntJumpManager::m_iNumJumps = 999;
    CHECK(CStuntJumpManager::Save());
    CHECK(g_saveSizes.size() == 4);
    CHECK(g_saveSizes[0] == 4);
    CHECK(g_saveSizes[1] == 0x44 && g_saveSizes[2] == 0x44 &&
          g_saveSizes[3] == 0x44);
    CHECK(g_saved.size() == 4 + 3 * 0x44);
    int32 savedCount = 0;
    std::memcpy(&savedCount, g_saved.data(), 4);
    CHECK(savedCount == 999);
    CHECK(std::memcmp(g_saved.data() + 4, &g_storage[0], 0x44) == 0);
    CHECK(std::memcmp(g_saved.data() + 4 + 0x44, &g_storage[2],
                      0x44) == 0);
    CHECK(std::memcmp(g_saved.data() + 4 + 2 * 0x44, &g_storage[200],
                      0x44) == 0);
    CHECK(CStuntJumpManager::m_iNumCompleted == 77);

    // Save with nothing occupied: only the count. A failing
    // work-buffer call is ignored; Save still returns true.
    ResetPool(256, -1);
    CStuntJumpManager::m_iNumJumps = 5;
    g_saveResult = false;
    CHECK(CStuntJumpManager::Save());
    CHECK(g_saved.size() == 4);
    std::memcpy(&savedCount, g_saved.data(), 4);
    CHECK(savedCount == 5);

    // ---- Load: allocates from freeIndex+1, raw records ----
    ResetPool(256, -1);
    PushLoadCount(3);
    PushLoadRecord(0x10);
    PushLoadRecord(0x40);
    PushLoadRecord(0x70);
    CHECK(CStuntJumpManager::Load());
    CHECK(g_loadSizes.size() == 4);
    CHECK(g_loadSizes[0] == 4 && g_loadSizes[1] == 0x44);
    CHECK(g_loadPtrs[1] == &g_storage[0]);
    CHECK(g_loadPtrs[2] == &g_storage[1]);
    CHECK(g_loadPtrs[3] == &g_storage[2]);
    CHECK(SlotEquals(0, 0x10) && SlotEquals(1, 0x40) &&
          SlotEquals(2, 0x70));
    // Flag 0x80 -> occupied with generation bumped to 1.
    CHECK(g_flags[0] == 1 && g_flags[1] == 1 && g_flags[2] == 1);
    CHECK(g_pool.m_nFreeIndex == 2);
    CHECK(CStuntJumpManager::m_iNumJumps == 3);
    CHECK(CStuntJumpManager::m_iNumCompleted == 77); // not restored

    // Load appends: occupied slots are skipped, generations wrap
    // in the low 7 bits (0x83 -> 4, 0xFF -> 0).
    ResetPool(256, 0);
    g_flags[0] = 0x05; // occupied
    g_flags[1] = 0x83; // free, gen 3
    g_flags[2] = 0x00; // occupied
    g_flags[3] = 0xFF; // free, gen 127
    PushLoadCount(2);
    PushLoadRecord(0x20);
    PushLoadRecord(0x50);
    CHECK(CStuntJumpManager::Load());
    CHECK(g_loadPtrs[1] == &g_storage[1]);
    CHECK(g_loadPtrs[2] == &g_storage[3]);
    CHECK(g_flags[0] == 0x05 && g_flags[2] == 0x00);
    CHECK(g_flags[1] == 4);
    CHECK(g_flags[3] == 0);
    CHECK(g_pool.m_nFreeIndex == 3);
    CHECK(CStuntJumpManager::m_iNumJumps == 2);

    // Allocation wraps once past the end of the pool.
    ResetPool(4, 2);
    g_flags[3] = 0x01; // occupied; slot 0 is free
    PushLoadCount(1);
    PushLoadRecord(0x30);
    CHECK(CStuntJumpManager::Load());
    CHECK(g_loadPtrs[1] == &g_storage[0]);
    CHECK(g_pool.m_nFreeIndex == 0);

    // Count 0 / negative: no records read, count stored verbatim.
    ResetPool(256, -1);
    PushLoadCount(0);
    CHECK(CStuntJumpManager::Load());
    CHECK(g_loadSizes.size() == 1);
    CHECK(CStuntJumpManager::m_iNumJumps == 0);
    ResetPool(256, -1);
    CStuntJumpManager::m_iNumJumps = 9;
    PushLoadCount(-5);
    CHECK(CStuntJumpManager::Load());
    CHECK(g_loadSizes.size() == 1);
    CHECK(CStuntJumpManager::m_iNumJumps == -5);

    // Pool full: element is nullptr, the load call still happens
    // (recorded by the stub), free index ends reset to 0, and
    // m_iNumJumps still becomes the saved count (quirks).
    ResetPool(2, 1);
    g_flags[0] = 0x01;
    g_flags[1] = 0x01;
    PushLoadCount(2);
    PushLoadRecord(0x10);
    PushLoadRecord(0x40);
    CHECK(CStuntJumpManager::Load());
    CHECK(g_loadPtrs.size() == 3);
    CHECK(g_loadPtrs[1] == nullptr);
    CHECK(g_loadPtrs[2] == nullptr);
    CHECK(g_pool.m_nFreeIndex == 0);
    CHECK(CStuntJumpManager::m_iNumJumps == 2);

    // Null storage with chosen index 0: nullptr element, but the
    // flag byte is still consumed and its generation bumped.
    ResetPool(4, -1);
    g_pool.m_aStorage = nullptr;
    PushLoadCount(1);
    PushLoadRecord(0x10);
    CHECK(CStuntJumpManager::Load());
    CHECK(g_loadPtrs[1] == nullptr);
    CHECK(g_flags[0] == 1);
    CHECK(CStuntJumpManager::m_iNumJumps == 1);

    // Work buffer writes nothing (storage failed): the original
    // reads an uninitialised stack count; here it is 0 (noted
    // deviation), so no records are read and the count is stored.
    ResetPool(256, -1);
    CStuntJumpManager::m_iNumJumps = 9;
    g_loadWrites = false;
    CHECK(CStuntJumpManager::Load());
    CHECK(g_loadSizes.size() == 1);
    CHECK(CStuntJumpManager::m_iNumJumps == 0);

    // ---- Round trip Save -> Load into a fresh pool ----
    ResetPool(256, -1);
    FillSlot(5, 0x21);
    FillSlot(9, 0x55);
    g_storage[5].m_bPassed = true;
    g_storage[5].m_bFound = false;
    g_storage[9].m_bPassed = false;
    g_storage[9].m_bFound = true;
    CStuntJumpManager::m_iNumJumps = 2;
    CHECK(CStuntJumpManager::Save());
    std::vector<uint8> image = g_saved;
    ResetPool(256, -1);
    g_loadSrc = image;
    CHECK(CStuntJumpManager::Load());
    CHECK(CStuntJumpManager::m_iNumJumps == 2);
    CHECK(g_storage[0].m_bPassed && !g_storage[0].m_bFound);
    CHECK(g_storage[1].m_bFound && !g_storage[1].m_bPassed);
    CHECK(std::memcmp(&g_storage[0], image.data() + 4, 0x44) == 0);
    CHECK(std::memcmp(&g_storage[1], image.data() + 4 + 0x44,
                      0x44) == 0);

    if (failures == 0)
        std::printf("test_stunt_jump_manager_save_load: OK\n");
    return failures ? 1 : 0;
}
