// Host tests for CQuadTreeNode (reversed, NOT verified on
// device). Externals not yet reversed (CPtrNodeSingleLink
// operator new/delete, CPtrListSingleLink::Flush) are stubbed
// strong here with a plain malloc-backed list; no
// already-reversed symbol is stubbed, and no
// libc/std::/global new/delete/vtable/typeinfo.
#include "../source/game/Core/QuadTree.h"

#include <cmath>
#include <cstdio>
#include <limits>
#include <new>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- strong stubs for not-yet-reversed externals ----
static int g_nodeNews = 0;
static int g_nodeDeletes = 0;
static int g_flushes = 0;

extern "C" void* stub_PtrNodeNew(std::size_t size)
    asm("_ZN18CPtrNodeSingleLinknwEm");
extern "C" void* stub_PtrNodeNew(std::size_t size) {
    ++g_nodeNews;
    return ::operator new(size);
}

extern "C" void stub_PtrNodeDelete(void* ptr)
    asm("_ZN18CPtrNodeSingleLinkdlEPv");
extern "C" void stub_PtrNodeDelete(void* ptr) {
    ++g_nodeDeletes;
    ::operator delete(ptr);
}

extern "C" void stub_PtrListFlush(void* list)
    asm("_ZN18CPtrListSingleLink5FlushEv");
extern "C" void stub_PtrListFlush(void* list) {
    ++g_flushes;
    auto* head = static_cast<CPtrListSingleLink*>(list);
    CPtrNodeSingleLink* node = head->m_pHead;
    while (node) {
        CPtrNodeSingleLink* next = node->m_pNext;
        ::operator delete(node);
        node = next;
    }
    head->m_pHead = nullptr;
}

// Exposes the protected members for testing; adds no fields.
struct Probe : CQuadTreeNode {
    using CQuadTreeNode::CQuadTreeNode;
    using CQuadTreeNode::FindSector;
    using CQuadTreeNode::InSector;
    using CQuadTreeNode::ms_pQuadTreeNodePool;
};

static std::vector<void*> Drain(CPtrListSingleLink& list) {
    std::vector<void*> items;
    for (CPtrNodeSingleLink* node = list.m_pHead; node;
         node = node->m_pNext)
        items.push_back(node->m_pVoid);
    list.Flush();
    return items;
}

static std::vector<void*> g_cbItems;
static const void* g_cbQuery = nullptr;
static void CbRect(const CRect& rect, void* item) {
    g_cbQuery = &rect;
    g_cbItems.push_back(item);
}
static void CbPoint(const CVector2D& point, void* item) {
    g_cbQuery = &point;
    g_cbItems.push_back(item);
}

static int g_itemA, g_itemB, g_itemC;
static void* const kA = &g_itemA;
static void* const kB = &g_itemB;
static void* const kC = &g_itemC;
static const CRect kWorld(-100.0f, 100.0f, 100.0f, -100.0f);

int main() {
    // ---- InitPool + pool operator new/delete ----
    CQuadTreeNode::InitPool();
    auto* pool = Probe::ms_pQuadTreeNodePool;
    CHECK(pool != nullptr);
    CQuadTreeNode::InitPool(); // idempotent
    CHECK(Probe::ms_pQuadTreeNodePool == pool);
    CHECK(pool->m_nSize == 400);
    CHECK(pool->m_nFreeIndex == -1);
    CHECK(pool->m_bOwnsArrays);
    for (int i = 0; i < 400; ++i)
        CHECK(pool->m_aFlags[i] == 0x80);

    void* a = CQuadTreeNode::operator new(sizeof(CQuadTreeNode));
    void* b = CQuadTreeNode::operator new(sizeof(CQuadTreeNode));
    CHECK(a == &pool->m_aStorage[0]);
    CHECK(b == &pool->m_aStorage[1]);
    CHECK(pool->m_aFlags[0] == 1); // generation bumped, free bit clear
    CHECK(pool->m_nFreeIndex == 1);
    CQuadTreeNode::operator delete(a);
    CHECK(pool->m_aFlags[0] == 0x81); // free again, generation kept
    CHECK(pool->m_nFreeIndex == 0);   // rewound
    // Scan starts at freeIndex + 1, so the just-freed slot 0 is
    // not reused until the scan wraps.
    void* c = CQuadTreeNode::operator new(sizeof(CQuadTreeNode));
    CHECK(c == &pool->m_aStorage[2]);
    CQuadTreeNode::operator delete(b);
    CQuadTreeNode::operator delete(c);

    // Pool exhaustion: 400 slots, the 401st allocation is null.
    {
        void* ptrs[400];
        for (int i = 0; i < 400; ++i) {
            ptrs[i] =
                CQuadTreeNode::operator new(sizeof(CQuadTreeNode));
            CHECK(ptrs[i] != nullptr);
        }
        CHECK(CQuadTreeNode::operator new(sizeof(CQuadTreeNode)) ==
              nullptr);
        for (int i = 0; i < 400; ++i)
            CQuadTreeNode::operator delete(ptrs[i]);
    }

    // ---- ctor / depth-0 leaf behaviour (stack node) ----
    {
        Probe leaf(kWorld, 0);
        CHECK(leaf.m_rect.left == -100.0f && leaf.m_rect.top == 100.0f);
        CHECK(leaf.m_DataItems.m_pHead == nullptr);
        for (int i = 0; i < 4; ++i)
            CHECK(leaf.mp_Children[i] == nullptr);
        CHECK(leaf.m_Depth == 0);
        // m_pad (0x3C) is uninitialized in the original; never read.

        leaf.AddItem(kA, kWorld);
        leaf.AddItem(kB, kWorld); // list is now B, A (prepend)
        CPtrListSingleLink out;
        leaf.GetAll(out);
        // Copying prepends again: out is A, B.
        CHECK(Drain(out) == std::vector<void*>({kA, kB}));

        const CRect query(-90.0f, 90.0f, -10.0f, 10.0f);
        g_cbItems.clear();
        leaf.ForAllMatching(query, CbRect);
        CHECK(g_cbQuery == &query); // callback gets the query itself
        CHECK(g_cbItems == std::vector<void*>({kB, kA})); // list order

        const int deletesBefore = g_nodeDeletes;
        leaf.DeleteItem(kA);
        CHECK(g_nodeDeletes == deletesBefore + 1);
        leaf.GetAll(out);
        CHECK(Drain(out) == std::vector<void*>({kB}));
        // Duplicate copies: one DeleteItem removes only one.
        leaf.AddItem(kB, kWorld);
        leaf.DeleteItem(kB);
        leaf.GetAll(out);
        CHECK(Drain(out) == std::vector<void*>({kB}));
    } // dtor flushes the remaining node
    CHECK(g_flushes > 0);

    // ---- InSector / FindSector ----
    {
        Probe node(kWorld, 1);
        const CRect tl(-90.0f, 90.0f, -10.0f, 10.0f);
        CHECK(node.InSector(tl, CQuadTreeNode::TOP_LEFT));
        CHECK(!node.InSector(tl, CQuadTreeNode::TOP_RIGHT));
        CHECK(!node.InSector(tl, CQuadTreeNode::BOTTOM_LEFT));
        CHECK(!node.InSector(tl, CQuadTreeNode::BOTTOM_RIGHT));
        // Invalid sector tests the whole rect.
        CHECK(node.InSector(tl, 4));
        CHECK(node.InSector(tl, -1));
        CHECK(!node.InSector(CRect(200.0f, 300.0f, 300.0f, 200.0f), 4));
        // Touching a sector edge counts as overlapping.
        CHECK(node.InSector(CRect(0.0f, 90.0f, 10.0f, 10.0f),
                            CQuadTreeNode::TOP_LEFT));

        CHECK(node.FindSector(tl) == CQuadTreeNode::TOP_LEFT);
        CHECK(node.FindSector(CRect(10.0f, 90.0f, 90.0f, 10.0f)) ==
              CQuadTreeNode::TOP_RIGHT);
        CHECK(node.FindSector(CRect(-90.0f, -10.0f, -10.0f, -90.0f)) ==
              CQuadTreeNode::BOTTOM_LEFT);
        CHECK(node.FindSector(CRect(10.0f, -10.0f, 90.0f, -90.0f)) ==
              CQuadTreeNode::BOTTOM_RIGHT);
        // Straddling or touching a midline: no sector.
        CHECK(node.FindSector(CRect(-10.0f, 10.0f, 10.0f, -10.0f)) == -1);
        CHECK(node.FindSector(CRect(-90.0f, 90.0f, 0.0f, 10.0f)) == -1);
        CHECK(node.FindSector(CRect(-90.0f, 90.0f, -10.0f, 0.0f)) == -1);

        CHECK(node.FindSector(CVector2D(-1.0f, 1.0f)) ==
              CQuadTreeNode::TOP_LEFT);
        CHECK(node.FindSector(CVector2D(0.0f, 0.0f)) ==
              CQuadTreeNode::TOP_RIGHT); // on both midlines
        CHECK(node.FindSector(CVector2D(-1.0f, -1.0f)) ==
              CQuadTreeNode::BOTTOM_LEFT);
        CHECK(node.FindSector(CVector2D(1.0f, -1.0f)) ==
              CQuadTreeNode::BOTTOM_RIGHT);
        const float nan = std::numeric_limits<float>::quiet_NaN();
        // NaN x goes left in FindSector (x >= midX test).
        CHECK(node.FindSector(CVector2D(nan, 1.0f)) ==
              CQuadTreeNode::TOP_LEFT);
        // NaN rect.bottom: out-of-line InSector says false.
        CHECK(!node.InSector(CRect(-90.0f, 90.0f, -10.0f, nan),
                             CQuadTreeNode::TOP_LEFT));

        Probe leaf(kWorld, 0);
        CHECK(!leaf.InSector(tl, CQuadTreeNode::TOP_LEFT));
        CHECK(leaf.FindSector(tl) == -1);
        CHECK(leaf.FindSector(CVector2D(-1.0f, 1.0f)) == -1);
    }

    // ---- depth-1 tree: AddItem duplication, queries, deletes ----
    {
        auto* root = new CQuadTreeNode(kWorld, 1);
        const CRect tlRect(-90.0f, 90.0f, -10.0f, 10.0f);
        root->AddItem(kA, tlRect);
        CHECK(root->mp_Children[0] != nullptr);
        CHECK(root->mp_Children[1] == nullptr);
        CHECK(root->mp_Children[0]->m_Depth == 0);
        CHECK(root->mp_Children[0]->m_rect.left == -100.0f);
        CHECK(root->mp_Children[0]->m_rect.top == 100.0f);
        CHECK(root->mp_Children[0]->m_rect.right == 0.0f);
        CHECK(root->mp_Children[0]->m_rect.bottom == 0.0f);
        CHECK(root->m_DataItems.m_pHead == nullptr); // leaves only

        // Straddling item is duplicated into all four leaves.
        root->AddItem(kB, CRect(-10.0f, 10.0f, 10.0f, -10.0f));
        for (int i = 0; i < 4; ++i)
            CHECK(root->mp_Children[i] != nullptr);
        // Outside item matches no sector and is dropped.
        root->AddItem(kC, CRect(200.0f, 300.0f, 300.0f, 200.0f));

        CPtrListSingleLink out;
        root->GetAll(out);
        CHECK(Drain(out).size() == 5); // A once, B four times

        root->GetAllMatching(tlRect, out);
        CHECK(Drain(out) == std::vector<void*>({kA, kB}));
        root->GetAllMatching(CVector2D(-50.0f, 50.0f), out);
        CHECK(Drain(out) == std::vector<void*>({kA, kB}));
        root->GetAllMatching(CVector2D(50.0f, -50.0f), out);
        CHECK(Drain(out) == std::vector<void*>({kB}));

        g_cbItems.clear();
        const CVector2D point(50.0f, 50.0f);
        root->ForAllMatching(point, CbPoint);
        CHECK(g_cbQuery == &point);
        CHECK(g_cbItems == std::vector<void*>({kB}));
        g_cbItems.clear();
        root->ForAllMatching(tlRect, CbRect);
        CHECK(g_cbItems == std::vector<void*>({kB, kA})); // list order

        // Rect delete visits only overlapping sectors: the TL
        // copy of B goes, the other three stay. (All overlapping
        // children exist here; a missing one would deref null.)
        root->DeleteItem(kB, tlRect);
        root->GetAll(out);
        CHECK(Drain(out).size() == 4);
        // Plain delete removes one copy from every node.
        root->DeleteItem(kB);
        root->GetAll(out);
        CHECK(Drain(out) == std::vector<void*>({kA}));

        CQuadTreeNode* child0 = root->mp_Children[0];
        const int flushesBefore = g_flushes;
        delete root; // dtor: children first, then own Flush
        CHECK(g_flushes == flushesBefore + 5);
        const auto index = static_cast<int32>(
            (reinterpret_cast<const char*>(child0) -
             reinterpret_cast<const char*>(pool->m_aStorage)) >>
            6);
        CHECK(pool->m_aFlags[index] & 0x80); // slot freed
    }

    // ---- depth-2 tree + NaN query quirks ----
    {
        auto* root = new CQuadTreeNode(kWorld, 2);
        root->AddItem(kA, CRect(-90.0f, 90.0f, -60.0f, 60.0f));
        CQuadTreeNode* child = root->mp_Children[0];
        CHECK(child != nullptr && child->m_Depth == 1);
        CQuadTreeNode* grandchild = child->mp_Children[0];
        CHECK(grandchild != nullptr && grandchild->m_Depth == 0);
        CHECK(grandchild->m_rect.right == -50.0f);
        CHECK(grandchild->m_rect.bottom == 50.0f);
        CPtrListSingleLink out;
        root->GetAll(out);
        CHECK(Drain(out) == std::vector<void*>({kA}));
        delete root;
    }
    {
        auto* root = new CQuadTreeNode(kWorld, 1);
        root->AddItem(kA, CRect(-90.0f, 90.0f, -10.0f, 10.0f));
        root->AddItem(kB, CRect(10.0f, 90.0f, 90.0f, 10.0f));
        const float nan = std::numeric_limits<float>::quiet_NaN();
        CPtrListSingleLink out;
        // Inlined overlap test: NaN query bottom still recurses
        // into TL (unlike out-of-line InSector, checked above).
        root->GetAllMatching(CRect(-90.0f, 90.0f, -10.0f, nan), out);
        CHECK(Drain(out) == std::vector<void*>({kA}));
        // Inlined point sector: NaN x goes right (unlike
        // FindSector, checked above).
        root->GetAllMatching(CVector2D(nan, 50.0f), out);
        CHECK(Drain(out) == std::vector<void*>({kB}));
        delete root;
    }

    // Negative depth never reaches the leaf case; an item
    // matching no sector is dropped without creating children.
    {
        Probe node(kWorld, -1);
        node.AddItem(kA, CRect(200.0f, 300.0f, 300.0f, 200.0f));
        CHECK(node.m_DataItems.m_pHead == nullptr);
        for (int i = 0; i < 4; ++i)
            CHECK(node.mp_Children[i] == nullptr);
    }

    if (failures == 0)
        std::printf("test_quad_tree_node: all checks passed\n");
    return failures ? 1 : 0;
}
