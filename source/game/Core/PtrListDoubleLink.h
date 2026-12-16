#pragma once

#include "PtrNodeDoubleLink.h" // canonical CPtrNodeDoubleLink + pool

// CPtrListDoubleLink — original in Core/PtrList.h:104 (DWARF
// byte_size 0x08, TERAMATI; DWARF here is limited: no members
// or inheritance are recorded). Both ledger symbols are
// reimplemented in PtrListDoubleLink.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11, verified before starting):
// Flush 0x4F29FC (164 bytes), ~CPtrListDoubleLink 0x512054
// (weak, 4 bytes). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (DWARF/disassembly/relocations
// of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Layout: a single head pointer at +0x00 (TERAMATI: Flush
// loads [this] and stores the successor back to [this]).
// No vtable (TERAMATI: size 0x08, no virtuals in DWARF).
// Inheritance from CPtrList (PtrList.h:71, also 0x08) is
// INFERENSI (the model Core/World.h already uses, and sector
// double lists are passed where CPtrList& is expected), but
// it is not modelled here: the canonical Core/PtrList.h and
// Core/PtrNodeDoubleLink.h each define CPtrNode, so they
// cannot be included together yet. This header reuses the
// canonical node header (node layout + pool operator
// new/delete) and keeps the list flat, like the stand-in in
// Task/Cover.h but with a typed head; once CPtrNode is
// deduped, make this inherit CPtrList and drop m_pHead.
// Member name m_pHead follows World.h (INFERENSI); that the
// ctor nulls it is INFERENSI from the inlined uses (the
// DWARF ctor is artificial/inlined, no out-of-line symbol),
// its exact body is BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Core/World.h defines its own CPtrListDoubleLink deriving
//   from its CPtrList (Flush declared external) and
//   Task/Cover.h a flat copy with a void* head; neither can
//   be included together with this header. This is the full
//   class and should replace those copies.
// - Core/Game.cpp and Task/Cover.cpp reach Flush through
//   asm-label externals; the real definition now exists
//   here, so those still link, unchanged.
// - tests/test_world.cpp, tests/test_cover.cpp and
//   tests/test_game.cpp carry STRONG stubs for Flush; they
//   will collide at link time once PtrListDoubleLink.cpp
//   joins gtarev and must be dropped or made weak by the
//   integrator. The weak stub in tests/collision_stubs.cpp
//   is superseded by the strong definition (no collision).

class CPtrListDoubleLink {
public:
    CPtrNodeDoubleLink* m_pHead = nullptr; // 0x00

    // 0x512054 (weak D2 in the original): a 4-byte tail
    // branch through the PLT to Flush (relocation TERAMATI),
    // i.e. destroying the list flushes its nodes back to
    // the pool (quirk kept). The head is left nullptr by
    // Flush; the items the nodes point at are not touched.
    ~CPtrListDoubleLink();

    // 0x4F29FC. Unlinks every node reachable from m_pHead
    // (fixing head / previous->next / next->previous, in
    // that order) and returns each node to
    // CPools::ms_pPtrNodeDoubleLinkPool via the inlined
    // CPtrNodeDoubleLink::operator delete. See the .cpp
    // for the quirks (empty list never touches the pool,
    // items are not deleted, a stale head->m_pPrevious is
    // propagated to every successor).
    void Flush();
};
VALIDATE_SIZE(CPtrListDoubleLink, 0x8);
VALIDATE_OFFSET(CPtrListDoubleLink, m_pHead, 0x0);
