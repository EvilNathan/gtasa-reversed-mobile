#pragma once

// CEntryInfoList — original in Core/EntryInfoList.h (DWARF
// decl line 11, byte size 0x08, TERAMATI). The single ledger
// symbol, Flush 0x4CFFD8, is reimplemented in
// EntryInfoList.cpp from the arm64 disassembly of the locked
// target build (libGTASA.so SHA-256 12527bfd...c6af11,
// verified). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// The class definition is canonical in Core/Physical.h and
// is reused here, NOT redefined. Layout (TERAMATI, DWARF):
// no vtable, no base; m_pHead (CEntryInfoNode*) at 0x00,
// size 0x08. The DWARF ctor (EntryInfoList.h:19), dtor
// (line 20) and GetHeadPtr (line 23) have no out-of-line
// symbols (inlined at every call site, TERAMATI) and are
// not ledger rows, so they are not declared here;
// Physical.cpp's m_listEntryInfo uses the implicit default
// ctor and assigns m_pHead directly.
//
// CONFLICTS (do not edit those files from here; dedupe when
// integrating):
// - Core/Physical.h makes m_pHead public; DWARF says
//   protected (EntryInfoList.h:16). Offset and size agree;
//   the canonical access is kept so Physical.cpp keeps
//   compiling.
// - Core/Pools.h (CPool<CEntryInfoNode>, CPools::
//   ms_pEntryInfoNodePool at 0xBC3BB0) cannot be included
//   together with Core/Physical.h: Collision/ColModel.h,
//   pulled in by Physical.h, defines a minimal CPools that
//   clashes with Pools.h (TERAMATI by compiling, cf.
//   Buildings/EntryInfoNode.h). EntryInfoList.cpp therefore
//   reaches the pool through an asm-label extern with a
//   minimal layout mirror, like Buildings/EntryInfoNode.cpp.
// - tests/collision_stubs.cpp weak-stubs Flush; the strong
//   definition here wins at link time.

#include "Physical.h" // CEntryInfoList, CEntryInfoNode (canonical)

VALIDATE_SIZE(CEntryInfoList, 0x8);
VALIDATE_OFFSET(CEntryInfoList, m_pHead, 0x00);
