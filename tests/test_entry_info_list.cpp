// Host tests for CEntryInfoList (reversed, not
// device-verified). The only external is the already
// reversed CPools::ms_pEntryInfoNodePool global (Pools.cpp),
// stubbed weak at the front, out-of-line, so a strong
// definition wins when linked with the real TU. The class
// has no base, so no inert base fake is needed. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs.
#undef NDEBUG
#include <cstddef>
#include <cstdio>
#include <cstring>

#include "../source/game/Core/EntryInfoList.h"

static int failures = 0;
#define CHECK(cond)                                             \
    do {                                                        \
        if (!(cond)) {                                          \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, \
                        #cond);                                 \
            ++failures;                                         \
        }                                                       \
    } while (0)

// ---- weak stub: CPools::ms_pEntryInfoNodePool (reversed) ----------
// Mirror of the CPool<CEntryInfoNode> layout EntryInfoList.cpp
// reaches through the asm label (Core/Pools.h cannot be
// included with Core/Physical.h; see EntryInfoList.h).
struct EntryInfoNodePool {
    CEntryInfoNode* m_aStorage; // 0x00
    uint8* m_aFlags;            // 0x08
    int32 m_nSize;              // 0x10
    int32 m_nFreeIndex;         // 0x14
};
__attribute__((weak)) EntryInfoNodePool* ms_pEntryInfoNodePool
    asm("_ZN6CPools21ms_pEntryInfoNodePoolE");

// ---- fake pool ------------------------------------------------------
static CEntryInfoNode g_storage[4];
static uint8 g_flags[4];
static EntryInfoNodePool g_pool;

static void ResetPool(int32 freeIndex) {
    std::memset(g_storage, 0, sizeof(g_storage));
    for (uint8& flag : g_flags)
        flag = 0x80; // free, generation 0
    g_pool.m_aStorage = g_storage;
    g_pool.m_aFlags = g_flags;
    g_pool.m_nSize = 4;
    g_pool.m_nFreeIndex = freeIndex;
    ms_pEntryInfoNodePool = &g_pool;
}

// Link slots [a, b, c, ...] as a doubly linked list and
// mark them occupied with distinct generations.
static void Link(CEntryInfoList& list, int32 a, int32 b, int32 c) {
    const int32 slots[3] = {a, b, c};
    for (int32 i = 0; i < 3; ++i) {
        CEntryInfoNode& node = g_storage[slots[i]];
        node.m_pPrevious = i > 0 ? &g_storage[slots[i - 1]] : nullptr;
        node.m_pNext = i < 2 ? &g_storage[slots[i + 1]] : nullptr;
        g_flags[slots[i]] = static_cast<uint8>(slots[i] + 1);
    }
    list.m_pHead = &g_storage[a];
}

int main() {
    CHECK(sizeof(CEntryInfoList) == 0x8);
    CHECK(sizeof(CEntryInfoNode) == 0x28);

    // Empty list: returns before the pool is touched, so
    // even a null pool pointer is safe (quirk).
    {
        CEntryInfoList list;
        list.m_pHead = nullptr;
        ms_pEntryInfoNodePool = nullptr;
        list.Flush();
        CHECK(list.m_pHead == nullptr);
    }

    // Three nodes in slot order 3 -> 1 -> 2, hint at 3:
    // all freed with generations preserved, head left
    // null, hint pulled back to the smallest flushed
    // index (1). Previous links end null (each next node
    // inherits its predecessor's previous); next links
    // and the sector-side fields keep stale contents.
    ResetPool(3);
    {
        CEntryInfoList list;
        Link(list, 3, 1, 2);
        g_storage[3].m_pSector =
            reinterpret_cast<CRepeatSector*>(&g_storage[0]);
        g_storage[1].m_pPtrNode =
            reinterpret_cast<CPtrNodeDoubleLink*>(&g_storage[0]);
        list.Flush();
        CHECK(list.m_pHead == nullptr);
        CHECK(g_flags[3] == 0x84);
        CHECK(g_flags[1] == 0x82);
        CHECK(g_flags[2] == 0x83);
        CHECK(g_flags[0] == 0x80); // untouched
        CHECK(g_pool.m_nFreeIndex == 1);
        CHECK(g_storage[3].m_pPrevious == nullptr);
        CHECK(g_storage[1].m_pPrevious == nullptr);
        CHECK(g_storage[2].m_pPrevious == nullptr);
        CHECK(g_storage[3].m_pNext == &g_storage[1]);
        CHECK(g_storage[1].m_pNext == &g_storage[2]);
        CHECK(g_storage[2].m_pNext == nullptr);
        CHECK(g_storage[3].m_pSector ==
              reinterpret_cast<CRepeatSector*>(&g_storage[0]));
        CHECK(g_storage[1].m_pPtrNode ==
              reinterpret_cast<CPtrNodeDoubleLink*>(&g_storage[0]));

        // Double flush is a no-op: m_pHead is null.
        g_pool.m_nFreeIndex = 3;
        list.Flush();
        CHECK(g_pool.m_nFreeIndex == 3);
        CHECK(g_flags[1] == 0x82);
    }

    // Single node behind the hint: freed, hint pulled
    // back to it.
    ResetPool(3);
    {
        CEntryInfoList list;
        list.m_pHead = &g_storage[2];
        g_flags[2] = 0x05;
        list.Flush();
        CHECK(list.m_pHead == nullptr);
        CHECK(g_flags[2] == 0x85);
        CHECK(g_pool.m_nFreeIndex == 2);
    }

    // Single node ahead of the hint: hint is not pushed
    // forward.
    ResetPool(0);
    {
        CEntryInfoList list;
        list.m_pHead = &g_storage[1];
        g_flags[1] = 0x07;
        list.Flush();
        CHECK(g_flags[1] == 0x87);
        CHECK(g_pool.m_nFreeIndex == 0);
    }

    // Inconsistent list: the head still has a previous
    // node. Flush advances the head AND unlinks through
    // previous->next (generic unlink, TERAMATI).
    ResetPool(3);
    {
        CEntryInfoList list;
        list.m_pHead = &g_storage[1];
        g_storage[1].m_pPrevious = &g_storage[0];
        g_storage[1].m_pNext = nullptr;
        g_storage[0].m_pNext = &g_storage[1];
        g_flags[1] = 0x02;
        list.Flush();
        CHECK(list.m_pHead == nullptr);
        CHECK(g_storage[0].m_pNext == nullptr);
        CHECK(g_flags[1] == 0x82);
        CHECK(g_flags[0] == 0x80); // stray node not freed
        CHECK(g_pool.m_nFreeIndex == 1);
    }

    if (failures == 0)
        std::printf("test_entry_info_list: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
