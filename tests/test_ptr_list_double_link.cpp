// Host tests for CPtrListDoubleLink (reversed, not
// device-verified). Externals are the already-reversed pool
// static (Pools.cpp) and CPtrNodeDoubleLink::operator
// delete (PtrNodeDoubleLink.cpp), stubbed weak below, first
// and out-of-line, so the strong real definitions win if
// they are ever linked in. The operator-delete stub repeats
// the documented pool-free behaviour (flag bit 7 set,
// generation kept, hint rewound) so Flush's observable
// pool effects can be checked standalone.

#undef NDEBUG
#include <cstddef>
#include <cstdio>
#include <cstring>

#include "../source/game/Core/PtrListDoubleLink.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

#define WEAK __attribute__((weak))

// --- weak stubs: reversed externals -------------------------
WEAK CPtrNodeDoubleLinkPool* CPools::ms_pPtrNodeDoubleLinkPool =
    nullptr;

WEAK void CPtrNodeDoubleLink::operator delete(void* ptr) {
    CPtrNodeDoubleLinkPool* pool =
        CPools::ms_pPtrNodeDoubleLinkPool;
    const int32 index = static_cast<int32>(
        static_cast<CPtrNodeDoubleLink*>(ptr) - pool->m_aStorage);
    pool->m_aFlags[index] |= 0x80;
    if (pool->m_nFreeIndex > index)
        pool->m_nFreeIndex = index;
}

namespace {

constexpr int32 kSlots = 6;
alignas(CPtrNodeDoubleLink)
    char g_storage[kSlots * sizeof(CPtrNodeDoubleLink)];
uint8 g_flags[kSlots];
CPtrNodeDoubleLinkPool g_pool;

void ResetPool(int32 freeIndex) {
    std::memset(g_storage, 0, sizeof(g_storage));
    for (int32 i = 0; i < kSlots; ++i)
        g_flags[i] = 0x80; // free, generation 0
    g_pool.m_aStorage =
        reinterpret_cast<CPtrNodeDoubleLink*>(g_storage);
    g_pool.m_aFlags = g_flags;
    g_pool.m_nSize = kSlots;
    g_pool.m_nFreeIndex = freeIndex;
    g_pool.m_bOwnsArrays = false;
    g_pool.m_bDealWithNoMemory = false;
    CPools::ms_pPtrNodeDoubleLinkPool = &g_pool;
}

// Claim slot `index` as an occupied node holding `item`.
CPtrNodeDoubleLink* Node(int32 index, void* item) {
    g_flags[index] = 0x01; // occupied, generation 1
    CPtrNodeDoubleLink* node = &g_pool.m_aStorage[index];
    node->m_pVoid = item;
    node->m_pNext = nullptr;
    node->m_pPrevious = nullptr;
    return node;
}

void Link(CPtrNodeDoubleLink* a, CPtrNodeDoubleLink* b) {
    a->m_pNext = b;
    b->m_pPrevious = a;
}

} // namespace

int main() {
    CHECK(sizeof(CPtrListDoubleLink) == 0x8);
    {
        CPtrListDoubleLink probe;
        CHECK(probe.m_pHead == nullptr);
        CHECK(reinterpret_cast<char*>(&probe.m_pHead) -
                  reinterpret_cast<char*>(&probe) ==
              0x0);
    }

    // Empty list: Flush and the dtor return before touching
    // the pool (quirk), so a null pool pointer is fine.
    CPools::ms_pPtrNodeDoubleLinkPool = nullptr;
    {
        CPtrListDoubleLink list;
        list.Flush();
        CHECK(list.m_pHead == nullptr);
    } // dtor on empty list, pool still null

    // Single node: head nulled, slot freed with generation
    // kept, hint rewound to it, item and node fields left
    // as they were.
    ResetPool(4);
    int itemA = 0;
    {
        CPtrListDoubleLink list;
        list.m_pHead = Node(2, &itemA);
        g_flags[2] = 0x05; // occupied, generation 5
        list.Flush();
        CHECK(list.m_pHead == nullptr);
        CHECK(g_flags[2] == 0x85);
        CHECK(g_pool.m_nFreeIndex == 2);
        CHECK(g_pool.m_aStorage[2].m_pVoid == &itemA);
        CHECK(g_pool.m_aStorage[2].m_pNext == nullptr);
        CHECK(g_pool.m_aStorage[2].m_pPrevious == nullptr);
        // Second Flush is a no-op and needs no pool.
        CPools::ms_pPtrNodeDoubleLinkPool = nullptr;
        list.Flush();
        CHECK(list.m_pHead == nullptr);
    }

    // Three nodes in list order slots 3 -> 0 -> 4: all
    // freed, head null, hint ends at the smallest freed
    // slot reached by the rewinds (3, then 0, then stays),
    // items untouched, freed nodes keep their m_pNext and
    // end with m_pPrevious null (each successor inherits
    // the removed node's previous, starting from null).
    ResetPool(5);
    int items[3] = {1, 2, 3};
    {
        CPtrListDoubleLink list;
        CPtrNodeDoubleLink* a = Node(3, &items[0]);
        CPtrNodeDoubleLink* b = Node(0, &items[1]);
        CPtrNodeDoubleLink* c = Node(4, &items[2]);
        Link(a, b);
        Link(b, c);
        list.m_pHead = a;
        list.Flush();
        CHECK(list.m_pHead == nullptr);
        CHECK(g_flags[3] == 0x81);
        CHECK(g_flags[0] == 0x81);
        CHECK(g_flags[4] == 0x81);
        CHECK(g_pool.m_nFreeIndex == 0);
        CHECK(a->m_pVoid == &items[0]);
        CHECK(b->m_pVoid == &items[1]);
        CHECK(c->m_pVoid == &items[2]);
        CHECK(a->m_pNext == b);
        CHECK(b->m_pNext == c);
        CHECK(c->m_pNext == nullptr);
        CHECK(a->m_pPrevious == nullptr);
        CHECK(b->m_pPrevious == nullptr);
        CHECK(c->m_pPrevious == nullptr);
        CHECK(items[0] == 1 && items[1] == 2 && items[2] == 3);
    }

    // Hint before every freed slot: freeing never moves it
    // forward.
    ResetPool(0);
    {
        CPtrListDoubleLink list;
        CPtrNodeDoubleLink* a = Node(2, &items[0]);
        CPtrNodeDoubleLink* b = Node(3, &items[1]);
        Link(a, b);
        list.m_pHead = a;
        list.Flush();
        CHECK(g_pool.m_nFreeIndex == 0);
        CHECK(g_flags[2] == 0x81 && g_flags[3] == 0x81);
    }

    // Stale head->m_pPrevious (quirk): the outside node x
    // is never freed, but its m_pNext is rewritten at each
    // step (ending nullptr) and every successor inherits x
    // as its m_pPrevious.
    ResetPool(5);
    {
        CPtrListDoubleLink list;
        CPtrNodeDoubleLink* x = Node(1, &items[0]);
        CPtrNodeDoubleLink* a = Node(2, &items[0]);
        CPtrNodeDoubleLink* b = Node(3, &items[1]);
        Link(a, b);
        a->m_pPrevious = x;
        x->m_pNext = a;
        list.m_pHead = a;
        list.Flush();
        CHECK(list.m_pHead == nullptr);
        CHECK(g_flags[1] == 0x01); // x still occupied
        CHECK(g_flags[2] == 0x81 && g_flags[3] == 0x81);
        CHECK(x->m_pNext == nullptr);
        CHECK(a->m_pPrevious == x);
        CHECK(b->m_pPrevious == x);
    }

    // Dtor flushes (quirk): leaving the scope frees the
    // nodes and rewinds the hint, with no explicit Flush.
    ResetPool(5);
    {
        CPtrListDoubleLink list;
        CPtrNodeDoubleLink* a = Node(4, &items[0]);
        CPtrNodeDoubleLink* b = Node(2, &items[1]);
        Link(a, b);
        list.m_pHead = a;
    }
    CHECK(g_flags[4] == 0x81);
    CHECK(g_flags[2] == 0x81);
    CHECK(g_pool.m_nFreeIndex == 2);

    if (failures == 0)
        std::printf(
            "test_ptr_list_double_link: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
