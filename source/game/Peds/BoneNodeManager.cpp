// BoneNodeManager_c — see BoneNodeManager.h. Bodies from
// the arm64 disassembly at 0x5D2330..0x5D247C of the locked
// target. Externals: List_c/ListItem_c and BoneNode_c
// ctor/dtor (declared via BoneNode.h), plus List_c::
// RemoveHead/GetNumItems reached by asm label because
// BoneNode.h's List_c does not declare them (Fx/FxList.h is
// the canonical owner; see the header's conflict notes).
#include "BoneNodeManager.h"

extern "C" ListItem_c* List_c_RemoveHead(List_c* list)
    asm("_ZN6List_c10RemoveHeadEv"); // 0x43D840
extern "C" int32 List_c_GetNumItems(List_c* list)
    asm("_ZN6List_c11GetNumItemsEv"); // 0x43D894

// The original ctor (0x5D2330) calls ListItem_c::ListItem_c
// and List_c::List_c(&node.m_childList) for each of the 128
// nodes in ascending order (the BoneNode_c ctor inlined),
// then List_c::List_c(&m_boneNodePool) as a tail call. The
// defaulted ctor constructs the members in declaration
// order, which is the same sequence; only the call graph
// differs (BoneNode_c ctor called, not inlined), with no
// observable difference because that ctor is itself just
// base + m_childList (TERAMATI 0x5D1990). Every other
// BoneNode_c member stays uninitialised, modulo the RwV3d
// zero-initialisation deviation noted in BoneNode.h.
BoneNodeManager_c::BoneNodeManager_c() = default; // 0x5D2330

// The original dtor (0x5D237C) calls List_c::~List_c on the
// pool first (empty body, items not unlinked), then for
// each node in descending order List_c::~List_c on its
// m_childList and ListItem_c::~ListItem_c on the node (the
// BoneNode_c dtor inlined). The defaulted dtor destroys
// members in reverse declaration order: the same sequence.
// No RemoveAll is done, so pool links/count survive
// destruction untouched (TERAMATI, kept).
BoneNodeManager_c::~BoneNodeManager_c() = default; // 0x5D237C

bool8 BoneNodeManager_c::Init() { // 0x5D23C8
    // Ascending adds through prepending AddItem leave
    // m_boneNodes[127] at the pool head. No RemoveAll
    // first, so a second Init double-adds every node
    // (quirk kept). AddItem's int32 return is ignored,
    // as in the original.
    for (int32 i = 0; i < 128; i++)
        m_boneNodePool.AddItem(&m_boneNodes[i]);
    return 1;
}

void BoneNodeManager_c::Exit() { // 0x5D2410
    // Tail call to List_c::RemoveAll; its int32 return is
    // left in w0 but the DWARF return type is void.
    m_boneNodePool.RemoveAll();
}

void BoneNodeManager_c::Reset() { // 0x5D2418
    m_boneNodePool.RemoveAll();
    for (int32 i = 0; i < 128; i++)
        m_boneNodePool.AddItem(&m_boneNodes[i]);
}

BoneNode_c* BoneNodeManager_c::GetBoneNode() { // 0x5D2464
    // Tail call to List_c::RemoveHead, result returned
    // unchecked as BoneNode_c* (nullptr when pool empty).
    return static_cast<BoneNode_c*>(
        List_c_RemoveHead(&m_boneNodePool));
}

void BoneNodeManager_c::ReturnBoneNode(
    BoneNode_c* boneNode) { // 0x5D246C
    // Tail call to List_c::AddItem (prepends, so this node
    // is handed out next). No null/membership check.
    m_boneNodePool.AddItem(boneNode);
}

int32 BoneNodeManager_c::GetNumBoneNodesLeft() { // 0x5D2474
    // Tail call to List_c::GetNumItems.
    return List_c_GetNumItems(&m_boneNodePool);
}
