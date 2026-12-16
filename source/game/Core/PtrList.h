#pragma once

#include "../../core/Types.h"

// CPtrNode / CPtrList — originals in Core/PtrList.h (DWARF
// decl PtrList.h:18 / PtrList.h:71, byte_size 0x10 / 0x08,
// TERAMATI; DWARF here is limited: no members recorded).
// Both ledger CPtrList symbols are reimplemented in
// PtrList.cpp from the arm64 disassembly of the locked
// target build (libGTASA.so SHA-256 12527bfd...c6af11,
// verified before starting): CountElements 0x4F2AA0,
// IsMemberOfList 0x4F2AC4. Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (DWARF/disassembly
// of the locked build) unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Signatures TERAMATI from DWARF + mangling: CountElements
// returns Int32 (PtrList.h:79) and IsMemberOfList returns
// bool (PtrList.h:80); neither is const (no K in
// _ZN8CPtrList13CountElementsEv /
// _ZN8CPtrList14IsMemberOfListEPv), so neither can be
// called on a const list. No vtable (TERAMATI: no virtuals
// in DWARF, head pointer at +0x00).
//
// The ctor CPtrList() (PtrList.h:76, protected in DWARF,
// TERAMATI) and GetHeadPtr/SetHeadPtr (DWARF declarations)
// have no out-of-line symbols; they were inlined everywhere
// (INFERENSI). They are public here, like the existing
// copies in World.h/PlayerInfo.h, so existing call sites
// (arrays of CPtrList, direct head access) keep working;
// layout is unchanged. That the ctor nulls m_pHead is
// INFERENSI from the inlined uses; its exact body is BELUM
// TERBUKTI. Member name m_pHead follows World.h (INFERENSI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating): Core/World.h and
// Core/PlayerInfo.h each define their own CPtrNode/CPtrList
// (World.h additionally declares CountElements as
// `uint32 ...() const` and IsMemberOfList as const, which
// mangle differently from the originals above and must be
// corrected), Core/PtrNodeSingleLink.h and
// Core/PtrNodeDoubleLink.h each define CPtrNode, and
// Core/Physical.h / Peds/Ped.h carry further copies. This
// header is the canonical definition (the original file);
// those stand-ins must be replaced by an include of it
// before they can be included together with it. Derived
// CPtrListSingleLink/CPtrListDoubleLink (PtrList.h:86/104)
// are separate ledger classes, not declared here.
// tests/collision_stubs.cpp carries a weak stub for
// IsMemberOfList and tests/test_cover.cpp an asm-label
// external; the real definition now exists here, so the
// weak stub is superseded at link time (no collision).

// CPtrNode (PtrList.h:18, size 0x10, DWARF). Field offsets
// TERAMATI from the two functions below: item at +0x00
// (compared in IsMemberOfList), next at +0x08 (walked by
// both).
class CPtrNode {
public:
    void* m_pVoid;     // 0x00
    CPtrNode* m_pNext; // 0x08
};
VALIDATE_SIZE(CPtrNode, 0x10);
VALIDATE_OFFSET(CPtrNode, m_pVoid, 0x0);
VALIDATE_OFFSET(CPtrNode, m_pNext, 0x8);

class CPtrList {
public:
    CPtrNode* m_pHead = nullptr; // 0x00, TERAMATI (both
                                 // functions load [this])

    // Inlined in the original (no symbol); bodies INFERENSI.
    CPtrNode* GetHeadPtr() { return m_pHead; }
    void SetHeadPtr(CPtrNode* head) { m_pHead = head; }

    int32 CountElements();              // 0x4F2AA0
    bool IsMemberOfList(void* item);    // 0x4F2AC4
};
VALIDATE_SIZE(CPtrList, 0x8);
VALIDATE_OFFSET(CPtrList, m_pHead, 0x0);
