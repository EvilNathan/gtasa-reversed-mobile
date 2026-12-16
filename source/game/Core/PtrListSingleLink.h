#pragma once

#include "PtrList.h" // canonical CPtrNode + CPtrList

// CPtrListSingleLink — original in Core/PtrList.h:86 (DWARF
// byte_size 0x08, TERAMATI; DWARF here is limited: no members
// or inheritance are recorded). The single ledger symbol is
// reimplemented in PtrListSingleLink.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11, verified before starting):
// Flush 0x4F2978 (132 bytes). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (DWARF/disassembly/
// relocations of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Layout: a single head pointer at +0x00 (TERAMATI: Flush
// loads [this] and stores the successor back to [this]).
// No vtable (TERAMATI: size 0x08, no virtuals in DWARF).
// Inheritance from CPtrList (PtrList.h:71, also 0x08) is
// INFERENSI (the model Core/World.h already uses; DWARF
// records no base), modelled here by reusing the canonical
// Core/PtrList.h instead of duplicating CPtrNode/CPtrList.
// The ctor is artificial/inlined in DWARF with no out-of-line
// symbol (TERAMATI), so the implicit ctor is used and the
// head starts nullptr via CPtrList's member initializer
// (that the original ctor nulls it is INFERENSI from the
// inlined uses; its exact body is BELUM TERBUKTI). Unlike
// CPtrListDoubleLink there is no dtor symbol at all (nm
// TERAMATI): destroying a single-link list does not flush
// it, its nodes simply leak back to nobody (quirk kept by
// declaring no destructor).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Core/World.h defines its own CPtrNode/CPtrList plus a
//   CPtrListSingleLink deriving from them, and
//   Core/QuadTree.h a flat CPtrListSingleLink with a
//   CPtrNodeSingleLink* head; neither can be included
//   together with this header. This is the full class and
//   should replace those copies. Core/PtrNodeSingleLink.h
//   likewise redefines CPtrNode, so it cannot be included
//   together with PtrList.h yet; Flush therefore reaches
//   the pool through Core/Pools.h (forward-declared node
//   type) exactly as the original inlines
//   CPtrNodeSingleLink::operator delete.
// - Core/QuadTree.cpp and Control/EntryExitManager.cpp
//   reach Flush through asm-label externals; the real
//   definition now exists here, so those still link,
//   unchanged.
// - tests/test_world.cpp, tests/test_entry_exit_manager.cpp
//   and tests/test_quad_tree_node.cpp carry STRONG stubs for
//   Flush; they will collide at link time once
//   PtrListSingleLink.cpp joins gtarev and must be dropped
//   or made weak by the integrator. The weak stub in
//   tests/collision_stubs.cpp is superseded by the strong
//   definition (no collision).

class CPtrListSingleLink : public CPtrList {
public:
    // 0x4F2978. Unlinks every node reachable from m_pHead
    // (generic remove-node search from the head, inlined)
    // and returns each node to
    // CPools::ms_pPtrNodeSingleLinkPool via the inlined
    // CPtrNodeSingleLink::operator delete. See the .cpp
    // for the quirks (empty list never touches the pool,
    // items are not deleted, no dtor flush).
    void Flush();
};
VALIDATE_SIZE(CPtrListSingleLink, 0x8);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CPtrListSingleLink, m_pHead, 0x0);
#pragma GCC diagnostic pop
