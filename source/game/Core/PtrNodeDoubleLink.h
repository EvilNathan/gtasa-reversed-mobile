#pragma once

#include <cstddef>

#include "../../core/Types.h"
#include "Pools.h" // CPool<CPtrNodeDoubleLink> / CPools pool static

// CPtrNode / CPtrNodeDoubleLink — originals in Core/PtrList.h
// (DWARF decl PtrList.h:18 / PtrList.h:51, byte_size 0x10 /
// 0x18, TERAMATI; DWARF here is limited: no members or
// inheritance are recorded). Both ledger CPtrNodeDoubleLink
// symbols are reimplemented in PtrNodeDoubleLink.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11): operator new 0x4F28AC, operator
// delete 0x4F2930. Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Layout (offsets TERAMATI from use, e.g. CPtrListDoubleLink::
// Flush 0x4F29FC reads next at +0x08 and previous at +0x10, and
// the inlined ctor at 0x4CB3E0 stores the item at +0x00 and
// null at +0x10): item, next, previous. Inheritance from
// CPtrNode is INFERENSI (the model Core/World.h already uses
// for these classes); member names follow World.h.
//
// The ctor CPtrNodeDoubleLink(void*) (PtrList.h:57, DWARF) has
// no out-of-line symbol; it is inlined at its call sites
// (TERAMATI at 0x4CB3E0 / 0x4CB558: item stored, m_pPrevious
// nulled, m_pNext left untouched for the caller/list insert to
// set — quirk kept below). A defaulted default ctor is kept
// for existing repo call sites (`new CPtrNodeDoubleLink` then
// field assignment); whether the original declared one is
// BELUM TERBUKTI, and it leaves every field uninitialised.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating): Core/World.h, Core/Physical.h and
// Peds/Ped.h each define their own CPtrNode/CPtrNodeDoubleLink
// (Physical/Ped name the base fields item/next, World matches
// the names here but declares no operator new/delete), and
// Objects/Object.h defines a flat CPtrNodeDoubleLink
// (m_pItem/m_pNext/m_pPrev). This header is the canonical
// definition; those stand-ins must be replaced by an include
// of it (renaming their field uses) before they can be
// included together with it. Entity.cpp also carries a local
// struct of the same name. Pools.h only forward-declares the
// class, so including it above is safe.

class CPtrNode {
public:
    void* m_pVoid;     // 0x00
    CPtrNode* m_pNext; // 0x08

protected:
    // PtrList.h:24/25, DWARF accessibility protected
    // (TERAMATI). The item ctor does not touch m_pNext
    // (TERAMATI from the inlined derived ctor, see above).
    CPtrNode() = default;
    CPtrNode(void* item) : m_pVoid(item) {}
};
VALIDATE_SIZE(CPtrNode, 0x10);
VALIDATE_OFFSET(CPtrNode, m_pVoid, 0x0);
VALIDATE_OFFSET(CPtrNode, m_pNext, 0x8);

class CPtrNodeDoubleLink : public CPtrNode {
public:
    CPtrNodeDoubleLink* m_pPrevious; // 0x10

    CPtrNodeDoubleLink() = default;
    CPtrNodeDoubleLink(void* item)
        : CPtrNode(item), m_pPrevious(nullptr) {}

    // Pool allocation (Pools.h macro in the original, ledger
    // decl AndNSight/.../Core/Pools.h) over
    // CPools::ms_pPtrNodeDoubleLinkPool @ 0xBC3BA8 (6000 slots
    // of 0x18, TERAMATI in CPools::Initialise). operator new
    // scans from m_nFreeIndex + 1, wrapping once, and returns
    // nullptr when the pool is full — the size argument is
    // ignored and no exception is thrown (quirks TERAMATI).
    // The empty throw spec (as in the Objects/Object.h
    // stand-in) is what permits the nullptr return; callers
    // still do not null-check the result before constructing
    // in it (TERAMATI at 0x4CB550), so a full pool crashes
    // there regardless.
    // operator delete only marks the slot free; no
    // null/bounds check (quirk TERAMATI).
    static void* operator new(std::size_t size) throw(); // 0x4F28AC
    static void operator delete(void* ptr);      // 0x4F2930
};
VALIDATE_SIZE(CPtrNodeDoubleLink, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CPtrNodeDoubleLink, m_pVoid, 0x0);
VALIDATE_OFFSET(CPtrNodeDoubleLink, m_pNext, 0x8);
VALIDATE_OFFSET(CPtrNodeDoubleLink, m_pPrevious, 0x10);
#pragma GCC diagnostic pop
