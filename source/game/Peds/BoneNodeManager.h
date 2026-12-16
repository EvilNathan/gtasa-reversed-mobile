#pragma once

// BoneNodeManager_c — original in Ragdoll/BoneNode.cpp
// (DWARF decl Ragdoll/BoneNode.h:163, size 0x6018, no
// vtable, no base). All 10 ledger symbols (C1/C2 and D1/D2
// share bodies, so 8 unique addresses) reimplemented in
// BoneNodeManager.cpp from the arm64 disassembly at
// 0x5D2330..0x5D247C of the locked target build
// (libGTASA.so SHA-256 12527bfd...af11, verified). Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Layout (TERAMATI, DWARF): m_boneNodes is BoneNode_c[128]
// at 0x00 (128 * 0xC0 = 0x6000), m_boneNodePool is a List_c
// at 0x6000. The ctor constructs each node's ListItem_c
// base + m_childList (the BoneNode_c ctor inlined,
// 0x5D2330) and then the pool; the dtor destroys the pool
// first, then the nodes in reverse order (0x5D237C). No
// other member exists, so the implicit member order gives
// exactly the original construction/destruction order.
//
// Pool order quirk (TERAMATI): Init/Reset add the nodes in
// ascending index order through List_c::AddItem, which
// prepends, so the pool head is m_boneNodes[127] and
// GetBoneNode hands out nodes in descending index order
// (127, 126, ...). ReturnBoneNode also prepends, so a
// returned node is the next one handed out (LIFO).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Peds/BoneNode.h (canonical owner of BoneNode_c) still
//   carries a stub definition of BoneNodeManager_c (only
//   ms_boneInfos + Get/ReturnBoneNode) for IKChain_c's
//   sake. It is renamed by macro around the include below
//   until the stub is removed from BoneNode.h; this header
//   is the canonical owner of BoneNodeManager_c.
// - Fx/FxList.h is the canonical owner of List_c/ListItem_c
//   but cannot be included together with BoneNode.h, which
//   defines its own copies. BoneNode.h's List_c declares
//   AddItem/RemoveAll as returning void; the originals
//   return int32 (old count / 0, TERAMATI at 0x43D7D4 /
//   0x43D884) and this class ignores those returns, so the
//   void declarations are call-compatible (same mangling).
//   RemoveHead/GetNumItems are not declared in BoneNode.h's
//   List_c at all, so BoneNodeManager.cpp reaches them
//   through asm-label externals. At integration, BoneNode.h
//   should include Fx/FxList.h instead of defining List_c.
// - Peds/IKChain.h has stand-in definitions of BoneNode_c,
//   BoneNodeManager_c, BoneInfo_t, List_c and ListItem_c
//   plus its own g_boneNodeMan declaration; do not include
//   it together with this header until it switches over.
// - Core/Game.cpp reaches Init/Exit/Reset and g_boneNodeMan
//   through EXT/EXTV asm declarations; switch it to this
//   header at integration.

#define BoneNodeManager_c BoneNodeManager_c_boneNodeHeaderStub
#include "BoneNode.h" // BoneNode_c, BoneInfo_t, List_c, bool8
#undef BoneNodeManager_c

class BoneNodeManager_c {
public:
    BoneNode_c m_boneNodes[128]; // 0x0000
    List_c m_boneNodePool;       // 0x6000

    // Static bone table (0x88C5F8). Declaration only: the
    // definition and its 32-entry contents are data in the
    // original TU and are not part of this batch (BELUM
    // TERBUKTI here; BoneNode_c/IKChain_c read it).
    static BoneInfo_t ms_boneInfos[32]; // 0x88C5F8

    BoneNodeManager_c();  // 0x5D2330 (C1/C2)
    ~BoneNodeManager_c(); // 0x5D237C (D1/D2)

    // Adds all 128 nodes to the pool in ascending index
    // order (AddItem prepends, so head ends at index 127).
    // Does NOT clear the pool first: calling Init twice
    // double-adds every node (count 256, list corrupted),
    // as in the original (TERAMATI, kept). Always returns 1.
    bool8 Init(); // 0x5D23C8
    // RemoveAll on the pool only; nodes are neither
    // destructed nor reset, their links are left as-is.
    void Exit(); // 0x5D2410
    // Exit's RemoveAll plus re-adding all 128 nodes in
    // ascending index order, exactly like Init.
    void Reset(); // 0x5D2418
    // Pops the pool head (List_c::RemoveHead); nullptr when
    // the pool is empty. The ListItem_c* is returned as
    // BoneNode_c* unchecked (TERAMATI tail call).
    BoneNode_c* GetBoneNode(); // 0x5D2464
    // Prepends the node to the pool (List_c::AddItem). No
    // null/membership check: returning nullptr dereferences
    // it inside AddItem, as in the original (TERAMATI).
    // Declared void in DWARF although the tail-called
    // AddItem leaves its old-count return in w0.
    void ReturnBoneNode(BoneNode_c* boneNode); // 0x5D246C
    // List_c::GetNumItems on the pool.
    int32 GetNumBoneNodesLeft(); // 0x5D2474
};
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(BoneNodeManager_c, 0x6018);
VALIDATE_OFFSET(BoneNodeManager_c, m_boneNodes, 0x0);
VALIDATE_OFFSET(BoneNodeManager_c, m_boneNodePool, 0x6000);
#pragma GCC diagnostic pop

// The one global instance (BSS 0xC92328, constructed by the
// original TU's static initialiser). Declaration only; the
// definition is not part of this batch.
extern BoneNodeManager_c g_boneNodeMan; // 0xC92328
