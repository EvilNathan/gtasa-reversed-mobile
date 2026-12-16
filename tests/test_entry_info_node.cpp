// Host tests for CEntryInfoNode (reversed, not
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

#include "../source/game/Buildings/EntryInfoNode.h"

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
// Mirror of the CPool<CEntryInfoNode> layout EntryInfoNode.cpp
// reaches through the asm label (Core/Pools.h cannot be
// included with Core/Physical.h; see EntryInfoNode.h).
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

static void* Alloc() {
    return CEntryInfoNode::operator new(sizeof(CEntryInfoNode));
}

// The canonical declaration in Core/Physical.h has no
// noexcept, so the compiler assumes operator new never
// returns null and folds a direct == nullptr check to
// false at -O2 (TERAMATI). Observe exhaustion through a
// volatile sink instead; adding noexcept to the canonical
// declaration is an integration fix (see EntryInfoNode.h).
static bool AllocReturnsNull() {
    void* volatile ptr = Alloc();
    return ptr == nullptr;
}

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wfree-nonheap-object"
static void Free(int32 index) {
    // Pool slots, not heap objects: that is the point.
    CEntryInfoNode::operator delete(&g_storage[index]);
}
#pragma GCC diagnostic pop

int main() {
    CHECK(sizeof(CEntryInfoNode) == 0x28);

    // CPools pools start with the hint at 0, so the first
    // allocation skips slot 0 (quirk): order 1, 2, 3, then
    // wrap to 0, then nullptr with the hint left at 0.
    // The size argument is ignored.
    ResetPool(0);
    CHECK(Alloc() == &g_storage[1]);
    CHECK(g_pool.m_nFreeIndex == 1);
    CHECK(g_flags[1] == 1); // claimed, generation bumped
    CHECK(CEntryInfoNode::operator new(9999) == &g_storage[2]);
    CHECK(CEntryInfoNode::operator new(0) == &g_storage[3]);
    CHECK(Alloc() == &g_storage[0]);
    CHECK(g_pool.m_nFreeIndex == 0);
    CHECK(AllocReturnsNull());
    CHECK(g_pool.m_nFreeIndex == 0);
    for (uint8 flag : g_flags)
        CHECK(flag == 1);

    // Delete marks free, keeps the generation, and does not
    // pull the hint forward; the slot is found again only
    // when the scan reaches it.
    Free(2);
    CHECK(g_flags[2] == 0x81);
    CHECK(g_pool.m_nFreeIndex == 0);
    CHECK(Alloc() == &g_storage[2]); // scans past occupied 1
    CHECK(g_flags[2] == 2);          // generation bumped again
    CHECK(g_pool.m_nFreeIndex == 2);

    // Delete behind the hint pulls the hint back to it, but
    // the next scan still starts after it and wraps around
    // the occupied slots before reusing it.
    Free(1);
    CHECK(g_flags[1] == 0x81);
    CHECK(g_pool.m_nFreeIndex == 1);
    CHECK(Alloc() == &g_storage[1]);
    CHECK(g_flags[1] == 2);
    CHECK(AllocReturnsNull()); // full again, hint back to 0
    CHECK(g_pool.m_nFreeIndex == 0);

    // Double delete is not detected: flag and hint just get
    // rewritten.
    Free(3);
    Free(3);
    CHECK(g_flags[3] == 0x81);
    CHECK(g_pool.m_nFreeIndex == 0);
    CHECK(Alloc() == &g_storage[3]);

    // Generation wraps 0x7F -> 0 on claim.
    ResetPool(-1);
    g_flags[0] = 0xFF; // free, generation 0x7F
    CHECK(Alloc() == &g_storage[0]);
    CHECK(g_flags[0] == 0);

    // Only slot 0 free with the hint past it: one wrap
    // finds it.
    ResetPool(2);
    g_flags[0] = 0x85;
    g_flags[1] = g_flags[2] = g_flags[3] = 0x01;
    CHECK(Alloc() == &g_storage[0]);
    CHECK(g_flags[0] == 6);
    CHECK(AllocReturnsNull());
    CHECK(g_pool.m_nFreeIndex == 0);

    // new/delete expressions route through the pool; the
    // implicit default ctor leaves the slot bytes untouched
    // (stale contents preserved, quirk).
    ResetPool(0);
    g_storage[1].m_pNext = &g_storage[3];
    CEntryInfoNode* node = new CEntryInfoNode;
    CHECK(node == &g_storage[1]);
    CHECK(node->m_pNext == &g_storage[3]);
    delete node;
    CHECK(g_flags[1] == 0x81);
    CHECK(g_pool.m_nFreeIndex == 1);

    if (failures == 0)
        std::printf("test_entry_info_node: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
