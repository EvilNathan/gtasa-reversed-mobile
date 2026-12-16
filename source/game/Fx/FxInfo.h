#pragma once

#include "FxInfoManager.h" // FxInfo_c declaration itself (canonical
                           // owner there; reused, not redefined)

// FxInfo_c — original decl Effects/fxInfo.h:188, dtor body
// Effects/fxInfo.cpp:70 (DWARF). All 3 ledger FxInfo_c rows
// (dtor D1/D2 aliases + D0) are reimplemented in FxInfo.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...af11, verified),
// 0x439BA0..0x439BA8. Status: reversed, NOT verified on
// device. Claims are TERAMATI (DWARF/disassembly of the
// locked build) unless marked INFERENSI / BELUM TERBUKTI.
// DWARF bool8 is spelled uint8 here (same ABI/mangling `h`,
// not bool `b`); u_native is spelled unsigned long long
// (mangling `y`, Load _ZN8FxInfo_c4LoadEyi, GetValue
// _ZN8FxInfo_c8GetValueEffffhPv).
//
// Layout (TERAMATI, DWARF byte_size 0x10): vptr 0x00,
// m_type 0x08 (uint16), m_timeModeParticle 0x0A (bool8),
// 0x0B..0x0F tail padding (explicit m_pad0B[5] in the owner
// header; no derived member reuses it — the 32 subclasses
// put m_interpInfo at 0x10). Abstract: dtor (vtable slot
// 0/1), Load (slot 2) and GetValue (slot 3) are all pure
// virtual (TERAMATI, DWARF virtuality + vtable_elem_location).
// No ctor symbol and no _ZTV8FxInfo_c/_ZTI8FxInfo_c symbol
// exist in the original (nm); Load/GetValue have no bodies.
// The pure-virtual dtor still has the out-of-line body in
// FxInfo.cpp, run from derived dtors.
//
// QUIRKS preserved (TERAMATI):
// - D1/D2 (0x439BA0) is a bare `ret`: it touches nothing —
//   m_type, m_timeModeParticle and the tail padding keep
//   whatever they held, and pool memory is not freed.
// - D0 (0x439BA4) is a bare `brk #1` trap, never reached
//   through the abstract vtable; deleting a derived object
//   through an FxInfo_c* uses the derived D0.
// - No ctor: m_type/m_timeModeParticle are left
//   uninitialised by construction; the subclass ctor sets
//   m_type and FxInfoManager_c::Load sets
//   m_timeModeParticle (see FxInfoManager.h).
//
// CONFLICTS / DEDUPE for the coordinator (do not include
// together): FxInfoManager.h is the canonical owner of the
// FxInfo_c declaration and comments the subclass bodies as
// external; this TU now provides the base dtor body —
// update that comment at integration, do not add a second
// declaration. DWARF marks the members and all three
// virtuals protected, yet the owner header spells them
// public (manager calls them through FxInfo_c*); ABI is
// identical, access spelling is the coordinator's call.
// Fx/FxEmitter.h carries its own FxInfo_c copy with the
// virtuals non-pure and Load returning uint8, both
// contradicted by DWARF/disassembly (pure, void); delete
// that copy at integration. Every sibling test
// (tests/test_fx_info_*.cpp, test_fx_info_manager.cpp)
// stubs FxInfo_c::~FxInfo_c strong and inert as a
// not-yet-reversed base; once FxInfo.cpp joins the library
// those stubs collide and must go weak or be removed.
// BELUM TERBUKTI: parameter names (file, version, a..d,
// flag, out).

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(FxInfo_c, 0x10);
VALIDATE_OFFSET(FxInfo_c, m_type, 0x8);
VALIDATE_OFFSET(FxInfo_c, m_timeModeParticle, 0xA);
#pragma GCC diagnostic pop
