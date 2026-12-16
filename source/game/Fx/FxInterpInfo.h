#pragma once

#include "../../core/Types.h"

// FxInterpInfo_c — original decl Effects/fxInterp.h:58,
// bodies Effects/fxInterp.cpp (DWARF; ctor decl line 67,
// defined fxInterp.cpp:38). All 4 ledger FxInterpInfo_c rows
// (ctor C2, dtor D0/D1/D2) are reimplemented in
// FxInterpInfo.cpp from the arm64 disassembly at
// 0x43CE34..0x43CE58 of the locked target build
// (libGTASA.so sha256 12527bfd...af11, verified). Status:
// reversed, NOT verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI. DWARF bool8 is spelled uint8
// here (same ABI/mangling `h`, not bool `b`); u_native is
// spelled unsigned long long (mangling `y`, not uint64/`m`).
//
// Layout (TERAMATI, DWARF byte_size 0x18; member offsets
// from the ctor/sibling disassembly, DWARF member DIEs are
// not present in this build): vptr 0x00, m_looped 0x08
// (bool8), m_numKeys 0x09 (int8), m_numAttribs 0x0A (int8),
// m_times 0x10 (uint16*, key times stored as time*256 by
// the derived Load bodies). 0x0B..0x0F is padding with no
// explicit pad member, matching the copy this header
// replaces; derived classes add m_keys at 0x18 (size 0x20).
//
// Abstract only through Load: the vtable _ZTV14FxInterpInfo_c
// at 0x82C9F8 relocates slot 0 to D2 (0x43CE50), slot 1 to
// D0 (0x43CE54) and slot 2 to __cxa_pure_virtual (Load);
// offset-to-top and typeinfo words are 0, i.e. no RTTI
// (all TERAMATI from the .rela.dyn entries). So the dtor is
// NOT pure virtual (a pure dtor would put
// __cxa_pure_virtual in slots 0/1, as in FxPrim_c). Only
// the C2 ctor symbol exists (no C1: no complete objects of
// an abstract class), and D0 is a bare `brk #1` trap, which
// NDK clang emits for the deleting dtor of an abstract
// class; it can never be reached through a derived vtable.
// There is no GetVal in the base (derived-only, no slot).
//
// QUIRKS preserved (TERAMATI):
// - Ctor zeroes only m_looped and m_times; m_numKeys,
//   m_numAttribs and the 0x0B..0x0F padding are left
//   uninitialised. Callers preset m_numAttribs (and the
//   derived m_keys array) before Load (INFERENSI from the
//   derived Load bodies, which never set m_numAttribs).
// - Dtor is empty (`ret`): m_times is pool memory owned by
//   g_fxMan's FxMemoryPool_c and is not freed.
//
// Access: ctor is public (TERAMATI, DWARF accessibility);
// the rest is BELUM TERBUKTI (no member/method DIEs in this
// build) and spelled public as in the copy replaced here,
// ABI identical either way.
//
// CONFLICTS / DEDUPE for the coordinator (do not include
// together): Fx/FxInterpInfoFloat.h still defines its own
// identical FxInterpInfo_c (its header notes it is pending
// this shared header); at integration delete that copy and
// include this header there instead. The U255/32/255
// siblings and Fx/FxInfoManager.h reach the base through
// FxInterpInfoFloat.h, so they pick this definition up
// transitively once that include is swapped. The FxInfo*_c
// declarations stay owned by the FX_INFO_CLASS macro in
// Fx/FxInfoManager.h; nothing of theirs is redeclared here.

class FxInterpInfo_c {
public:
    uint8 m_looped;     // 0x08 (bool8)
    int8 m_numKeys;     // 0x09
    int8 m_numAttribs;  // 0x0A
    // 0x0B..0x0F padding, no explicit pad member
    uint16* m_times;    // 0x10

    FxInterpInfo_c();          // 0x43CE34 (C2 only)
    virtual ~FxInterpInfo_c(); // 0x43CE50 (D1/D2), 0x43CE54 (D0)
    virtual void Load(unsigned long long file) = 0; // slot 2
};
VALIDATE_SIZE(FxInterpInfo_c, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(FxInterpInfo_c, m_looped, 0x8);
VALIDATE_OFFSET(FxInterpInfo_c, m_numKeys, 0x9);
VALIDATE_OFFSET(FxInterpInfo_c, m_numAttribs, 0xA);
VALIDATE_OFFSET(FxInterpInfo_c, m_times, 0x10);
#pragma GCC diagnostic pop
