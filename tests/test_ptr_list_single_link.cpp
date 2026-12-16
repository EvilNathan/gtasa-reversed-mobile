// Host tests for CPtrListSingleLink (reversed, not
// device-verified). The only external is the already-
// reversed pool static (Pools.cpp), stubbed weak below,
// first and out-of-line, so the strong real definition
// wins if it is ever linked in. Flush inlines the pool
// free itself (as the original inlines
// CPtrNodeSingleLink::operator delete), so its observable
// pool effects are checked directly.

#undef NDEBUG
#include <cstddef>
#include <cstdio>
#include <cstring>

#include "../source/game/Core/Pools.h"
#include "../source/game/Core/PtrListSingleLink.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

#define WEAK __attribute__((weak))

// --- weak stub: reversed external ---------------------------
WEAK CPtrNodeSingleLinkPool* CPools::ms_pPtrNodeSingleLinkPool =
    nullptr;

namespace {

constexpr int32 kSlots = 6;
alignas(CPtrNode) char g_storage[kSlots * sizeof(CPtrNode)];
uint8 g_flags[kSlots];
CPtrNodeSingleLinkPool g_pool;

void ResetPool(int32 freeIndex) {
    std::memset(g_storage, 0, sizeof(g_storage));
    for (int32 i = 0; i < kSlots; ++i)
        g_flags[i] = 0x80; // free, generation 0
    g_pool.m_aStorage = reinterpret_cast<CPtrNodeSingleLink*>(
        reinterpret_cast<CPtrNode*>(g_storage));
    g_pool.m_aFlags = g_flags;
    g_pool.m_nSize = kSlots;
    g_pool.m_nFreeIndex = freeIndex;
    g_pool.m_bOwnsArrays = false;
    g_pool.m_bDealWithNoMemory = false;
    CPools::ms_pPtrNodeSingleLinkPool = &g_pool;
}

// Claim slot `index` as an occupied node holding `item`.
CPtrNode* Node(int32 index, void* item) {
    g_flags[index] = 0x01; // occupied, generation 1
    CPtrNode* node =
        &reinterpret_cast<CPtrNode*>(g_storage)[index];
    node->m_pVoid = item;
    node->m_pNext = nullptr;
    return node;
}

} // namespace

int main() {
    CHECK(sizeof(CPtrListSingleLink) == 0x8);
    {
        CPtrListSingleLink probe;
        CHECK(probe.m_pHead == nullptr);
        CHECK(probe.GetHeadPtr() == nullptr);
        CHECK(reinterpret_cast<char*>(&probe.m_pHead) -
                  reinterpret_cast<char*>(&probe) ==
              0x0);
    }

    // Empty list: Flush returns before touching the pool
    // (quirk), so a null pool pointer is fine.
    CPools::ms_pPtrNodeSingleLinkPool = nullptr;
    {
        CPtrListSingleLink list;
        list.Flush();
        CHECK(list.m_pHead == nullptr);
    }

    // Single node: head nulled, slot freed with generation
    // kept, hint rewound to it, item and node fields left
    // as they were.
    ResetPool(4);
    int itemA = 0;
    {
        CPtrListSingleLink list;
        list.m_pHead = Node(2, &itemA);
        g_flags[2] = 0x05; // occupied, generation 5
        list.Flush();
        CHECK(list.m_pHead == nullptr);
        CHECK(g_flags[2] == 0x85);
        CHECK(g_pool.m_nFreeIndex == 2);
        CHECK(reinterpret_cast<CPtrNode*>(g_storage)[2].m_pVoid ==
              &itemA);
        CHECK(reinterpret_cast<CPtrNode*>(g_storage)[2].m_pNext ==
              nullptr);
        // Second Flush is a no-op and needs no pool.
        CPools::ms_pPtrNodeSingleLinkPool = nullptr;
        list.Flush();
        CHECK(list.m_pHead == nullptr);
    }

    // Three nodes in list order slots 3 -> 0 -> 4: all
    // freed, head null, hint ends at the smallest freed
    // slot reached by the rewinds (3, then 0, then stays),
    // items untouched, freed nodes keep their m_pNext.
    ResetPool(5);
    int items[3] = {1, 2, 3};
    {
        CPtrListSingleLink list;
        CPtrNode* a = Node(3, &items[0]);
        CPtrNode* b = Node(0, &items[1]);
        CPtrNode* c = Node(4, &items[2]);
        a->m_pNext = b;
        b->m_pNext = c;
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
        CHECK(items[0] == 1 && items[1] == 2 && items[2] == 3);
    }

    // Hint before every freed slot: freeing never moves it
    // forward.
    ResetPool(0);
    {
        CPtrListSingleLink list;
        CPtrNode* a = Node(2, &items[0]);
        CPtrNode* b = Node(3, &items[1]);
        a->m_pNext = b;
        list.m_pHead = a;
        list.Flush();
        CHECK(g_pool.m_nFreeIndex == 0);
        CHECK(g_flags[2] == 0x81 && g_flags[3] == 0x81);
    }

    // No dtor flush (quirk, unlike the double-link list):
    // leaving the scope without Flush frees nothing and
    // leaves the hint alone.
    ResetPool(5);
    {
        CPtrListSingleLink list;
        CPtrNode* a = Node(4, &items[0]);
        CPtrNode* b = Node(2, &items[1]);
        a->m_pNext = b;
        list.m_pHead = a;
    }
    CHECK(g_flags[4] == 0x01);
    CHECK(g_flags[2] == 0x01);
    CHECK(g_pool.m_nFreeIndex == 5);

    if (failures == 0)
        std::printf(
            "test_ptr_list_single_link: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
