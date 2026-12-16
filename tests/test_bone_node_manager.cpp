// Host tests for BoneNodeManager_c (reversed, NOT verified
// on device). Already-reversed symbols stubbed here
// (BoneNode_c ctor/dtor, List_c ctor/dtor/AddItem/RemoveAll/
// RemoveHead/GetNumItems) are weak, out-of-line, attribute
// in front, with bodies faithful to the reversed originals
// so the real definitions win when linked. ListItem_c
// ctor/dtor are not reversed yet (weak-inert in
// collision_stubs.cpp), so they are strong here. No
// libc/std::/new/delete/vtable/typeinfo stubs, and no vptr
// assertions (the class has no vtable).
#include "../source/game/Peds/BoneNodeManager.h"

#include <cstdio>
#include <new>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)

// ---- strong stubs: ListItem_c (not yet reversed) ----
// Original bodies: ctor zeroes both links (0x43D7B8), dtor
// is empty (0x43D7C0), TERAMATI.
ListItem_c::ListItem_c() : m_prev(nullptr), m_next(nullptr) {}
ListItem_c::~ListItem_c() = default;

// ---- weak stubs: already-reversed symbols ----
// BoneNode_c ctor/dtor are defaulted in the reversed
// BoneNode.cpp (base + m_childList only).
__attribute__((weak)) BoneNode_c::BoneNode_c() = default;
__attribute__((weak)) BoneNode_c::~BoneNode_c() = default;

// List_c bodies faithful to Fx/FxList.cpp. AddItem/RemoveAll
// are declared void in BoneNode.h (the originals return
// int32; same mangling, return ignored by the manager).
__attribute__((weak)) List_c::List_c()
    : m_head(nullptr), m_tail(nullptr), m_numItems(0) {}
__attribute__((weak)) List_c::~List_c() {}
__attribute__((weak)) void List_c::AddItem(ListItem_c* item) {
    ListItem_c* oldHead = m_head;
    m_head = item;
    item->m_prev = nullptr;
    item->m_next = oldHead;
    if (oldHead)
        oldHead->m_prev = item;
    else
        m_tail = item;
    m_numItems++;
}
__attribute__((weak)) void List_c::RemoveAll() {
    m_numItems = 0;
    m_head = nullptr;
    m_tail = nullptr;
}
extern "C" __attribute__((weak)) ListItem_c* stub_RemoveHead(
    List_c* list) asm("_ZN6List_c10RemoveHeadEv");
extern "C" __attribute__((weak)) ListItem_c* stub_RemoveHead(
    List_c* list) {
    ListItem_c* head = list->m_head;
    if (!head)
        return nullptr;
    if (head == list->m_tail) {
        list->m_tail = nullptr;
        list->m_head = nullptr;
    } else {
        list->m_head = head->m_next;
        if (list->m_head)
            list->m_head->m_prev = nullptr;
    }
    --list->m_numItems;
    return head;
}
extern "C" __attribute__((weak)) int32 stub_GetNumItems(
    List_c* list) asm("_ZN6List_c11GetNumItemsEv");
extern "C" __attribute__((weak)) int32 stub_GetNumItems(
    List_c* list) {
    return list->m_numItems;
}

// Pool must hold nodes in descending index order (head =
// m_boneNodes[127], tail = m_boneNodes[0]) with consistent
// prev/next links, as Init/Reset leave it.
static void CheckFullPoolDescending(BoneNodeManager_c& mgr) {
    CHECK(mgr.GetNumBoneNodesLeft() == 128);
    CHECK(mgr.m_boneNodePool.m_head == &mgr.m_boneNodes[127]);
    CHECK(mgr.m_boneNodePool.m_tail == &mgr.m_boneNodes[0]);
    ListItem_c* cur = mgr.m_boneNodePool.m_head;
    for (int32 i = 127; i >= 0; i--) {
        CHECK(cur == &mgr.m_boneNodes[i]);
        if (!cur)
            return;
        CHECK(cur->m_prev ==
              (i < 127 ? static_cast<ListItem_c*>(
                             &mgr.m_boneNodes[i + 1])
                       : nullptr));
        CHECK(cur->m_next ==
              (i > 0 ? static_cast<ListItem_c*>(
                           &mgr.m_boneNodes[i - 1])
                     : nullptr));
        cur = cur->m_next;
    }
    CHECK(cur == nullptr);
}

int main() {
    // ctor: pool empty, every node unlinked with an empty
    // child list; GetBoneNode on an empty pool is nullptr
    // and does not drive the count negative.
    {
        BoneNodeManager_c mgr;
        CHECK(mgr.GetNumBoneNodesLeft() == 0);
        CHECK(mgr.m_boneNodePool.m_head == nullptr);
        CHECK(mgr.m_boneNodePool.m_tail == nullptr);
        for (int32 i = 0; i < 128; i++) {
            CHECK(mgr.m_boneNodes[i].m_prev == nullptr);
            CHECK(mgr.m_boneNodes[i].m_next == nullptr);
            CHECK(mgr.m_boneNodes[i].m_childList.m_head ==
                  nullptr);
            CHECK(mgr.m_boneNodes[i].m_childList.m_tail ==
                  nullptr);
            CHECK(mgr.m_boneNodes[i].m_childList.m_numItems ==
                  0);
        }
        CHECK(mgr.GetBoneNode() == nullptr);
        CHECK(mgr.GetNumBoneNodesLeft() == 0);
    }

    // Init: returns 1, pool holds all 128 descending;
    // GetBoneNode pops 127, 126, ... (LIFO).
    {
        BoneNodeManager_c mgr;
        CHECK(mgr.Init() == 1);
        CheckFullPoolDescending(mgr);
        CHECK(mgr.GetBoneNode() == &mgr.m_boneNodes[127]);
        CHECK(mgr.GetNumBoneNodesLeft() == 127);
        CHECK(mgr.m_boneNodePool.m_head == &mgr.m_boneNodes[126]);
        CHECK(mgr.m_boneNodes[126].m_prev == nullptr);
        CHECK(mgr.GetBoneNode() == &mgr.m_boneNodes[126]);
        CHECK(mgr.GetNumBoneNodesLeft() == 126);

        // ReturnBoneNode prepends: the returned node is the
        // next one handed out.
        mgr.ReturnBoneNode(&mgr.m_boneNodes[127]);
        CHECK(mgr.GetNumBoneNodesLeft() == 127);
        CHECK(mgr.m_boneNodePool.m_head == &mgr.m_boneNodes[127]);
        CHECK(mgr.m_boneNodes[127].m_next ==
              &mgr.m_boneNodes[125]);
        CHECK(mgr.GetBoneNode() == &mgr.m_boneNodes[127]);
        CHECK(mgr.GetNumBoneNodesLeft() == 126);

        // A foreign node can be returned and popped back.
        BoneNode_c foreign;
        mgr.ReturnBoneNode(&foreign);
        CHECK(mgr.GetNumBoneNodesLeft() == 127);
        CHECK(mgr.GetBoneNode() == &foreign);
        CHECK(mgr.GetNumBoneNodesLeft() == 126);

        // Exit: pool cleared, nodes untouched (links of a
        // pooled node survive RemoveAll).
        ListItem_c* staleNext = mgr.m_boneNodes[125].m_next;
        mgr.Exit();
        CHECK(mgr.GetNumBoneNodesLeft() == 0);
        CHECK(mgr.m_boneNodePool.m_head == nullptr);
        CHECK(mgr.m_boneNodePool.m_tail == nullptr);
        CHECK(mgr.m_boneNodes[125].m_next == staleNext);
        CHECK(mgr.GetBoneNode() == nullptr);
        CHECK(mgr.GetNumBoneNodesLeft() == 0);
    }

    // Drain the whole pool: exact descending sequence, then
    // empty.
    {
        BoneNodeManager_c mgr;
        mgr.Init();
        for (int32 i = 127; i >= 0; i--) {
            CHECK(mgr.GetBoneNode() == &mgr.m_boneNodes[i]);
            CHECK(mgr.GetNumBoneNodesLeft() == i);
        }
        CHECK(mgr.m_boneNodePool.m_head == nullptr);
        CHECK(mgr.m_boneNodePool.m_tail == nullptr);
        CHECK(mgr.GetBoneNode() == nullptr);
        CHECK(mgr.GetNumBoneNodesLeft() == 0);
    }

    // Reset from fresh, and Reset after partial use, both
    // leave the full descending pool.
    {
        BoneNodeManager_c mgr;
        mgr.Reset();
        CheckFullPoolDescending(mgr);
        mgr.GetBoneNode();
        mgr.GetBoneNode();
        mgr.GetBoneNode();
        CHECK(mgr.GetNumBoneNodesLeft() == 125);
        mgr.Reset();
        CheckFullPoolDescending(mgr);
        mgr.Exit();
        mgr.Reset();
        CheckFullPoolDescending(mgr);
    }

    // Quirk: Init does not clear the pool first, so a
    // second Init double-adds every node (count 256). The
    // list itself is corrupted by the double-add, so only
    // the count/head are checked, then Exit cleans up.
    {
        BoneNodeManager_c mgr;
        CHECK(mgr.Init() == 1);
        CHECK(mgr.Init() == 1);
        CHECK(mgr.GetNumBoneNodesLeft() == 256);
        CHECK(mgr.m_boneNodePool.m_head == &mgr.m_boneNodes[127]);
        mgr.Exit();
        CHECK(mgr.GetNumBoneNodesLeft() == 0);
        mgr.Reset();
        CheckFullPoolDescending(mgr);
    }

    // Dtor does not RemoveAll: pool head/count and node
    // links survive destruction (pool dtor is empty, node
    // dtors do not unlink).
    {
        alignas(BoneNodeManager_c) static unsigned char buf
            [sizeof(BoneNodeManager_c)];
        BoneNodeManager_c* mgr =
            new (buf) BoneNodeManager_c();
        mgr->Init();
        mgr->~BoneNodeManager_c();
        CHECK(mgr->m_boneNodePool.m_numItems == 128);
        CHECK(mgr->m_boneNodePool.m_head ==
              &mgr->m_boneNodes[127]);
        CHECK(mgr->m_boneNodePool.m_tail == &mgr->m_boneNodes[0]);
        CHECK(mgr->m_boneNodes[127].m_next ==
              &mgr->m_boneNodes[126]);
        // Reconstruct so the buffer ends in a clean state.
        mgr = new (buf) BoneNodeManager_c();
        CHECK(mgr->GetNumBoneNodesLeft() == 0);
        mgr->~BoneNodeManager_c();
    }

    if (failures == 0)
        std::printf("test_bone_node_manager: all checks passed\n");
    return failures ? 1 : 0;
}
