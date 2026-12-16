#pragma once

// CEntryInfoNode — original in Core/EntryInfoNode.h (DWARF
// decl line 11, byte size 0x28, TERAMATI). The 2 ledger
// symbols, operator new 0x4CFF0C and operator delete
// 0x4CFF90, are reimplemented in EntryInfoNode.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11, verified). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// The class definition is canonical in Core/Physical.h and
// is reused here, NOT redefined. Layout (TERAMATI, DWARF):
// no vtable, no base; m_pList 0x00, m_pNode 0x08, union
// m_pSector 0x10, m_pPrevious 0x18, m_pNext 0x20, size 0x28.
// The DWARF ctors (default, CSector and CRepeatSector forms,
// EntryInfoNode.h:27/30/31) and the Get/Set accessors
// (lines 36..44) have no out-of-line symbols (inlined at
// every call site, TERAMATI) and are not ledger rows, so
// they are not declared here; Physical.cpp's
// `new CEntryInfoNode` uses the implicit default ctor over
// the pool allocation below.
//
// CONFLICTS (do not edit those files from here; dedupe when
// integrating):
// - Core/Physical.h names the members m_ppListHead
//   (CPtrNodeDoubleLink**) / m_pPtrNode / m_pSector
//   (CRepeatSector* only) and makes them public; DWARF says
//   m_pList (CPtrListDoubleLink*) / m_pNode / m_pSector as
//   a union { CSector* m_pStandardSector; CRepeatSector*
//   m_pRepeatSector; }, all protected. Offsets and size
//   agree; the canonical names are kept so Physical.cpp
//   keeps compiling.
// - Core/Pools.h (CPool<CEntryInfoNode>, CPools::
//   ms_pEntryInfoNodePool at 0xBC3BB0) cannot be included
//   together with Core/Physical.h: Collision/ColModel.h,
//   pulled in by Physical.h, defines a minimal CPools and
//   struct CColModelPool that clash with Pools.h
//   (TERAMATI by compiling). EntryInfoNode.cpp therefore
//   reaches the pool through an asm-label extern with a
//   minimal layout mirror, like Buildings/Building.cpp.
// - The canonical operator new declaration lacks the
//   noexcept/throw() the nullptr-on-full return requires
//   (cf. Core/Dummy.h, Core/PtrNodeDoubleLink.h): callers
//   compiled against Physical.h cannot null-check the
//   result, the compiler folds the check away at -O2
//   (TERAMATI). Add noexcept there when integrating; the
//   mangled name is unaffected.
// - tests/collision_stubs.cpp weak-stubs both symbols; the
//   strong definitions here win. tests/test_physical.cpp
//   defines strong malloc/free versions of both operators;
//   those must be removed when this TU joins the library
//   or test_physical will fail to link (duplicate symbol).

#include "../Core/Physical.h" // CEntryInfoNode (canonical)

VALIDATE_SIZE(CEntryInfoNode, 0x28);
VALIDATE_OFFSET(CEntryInfoNode, m_ppListHead, 0x00);
VALIDATE_OFFSET(CEntryInfoNode, m_pPtrNode, 0x08);
VALIDATE_OFFSET(CEntryInfoNode, m_pSector, 0x10);
VALIDATE_OFFSET(CEntryInfoNode, m_pPrevious, 0x18);
VALIDATE_OFFSET(CEntryInfoNode, m_pNext, 0x20);
