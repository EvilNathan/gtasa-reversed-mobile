#pragma once

#include "FxInfoManager.h" // FxInfo_c base, MovementInfo_t and the
                           // FxInfoForce_c declaration itself
                           // (macro there; reused, not redefined)

// FxInfoForce_c — original in Effects/fxInfo.cpp (DWARF decl
// Effects/fxInfo.h:324, size 0x30). All 6 ledger
// FxInfoForce_c rows (ctor C1/C2 aliases, Load, GetValue,
// dtor D2/D0) are reimplemented in FxInfoForce.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...af11, verified), 0x43B094..0x43B174 and
// 0x43C804..0x43C84C. Status: reversed, NOT verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI. DWARF bool8 is
// spelled uint8 here (same ABI/mangling: ...h, not ...b);
// u_native is spelled unsigned long long (mangling `y`).
//
// Layout (TERAMATI, DWARF + disassembly): vptr 0x00,
// FxInfo_c::m_type 0x08 (uint16), m_timeModeParticle 0x0A
// (bool8), m_interpInfo 0x10 (FxInterpInfo32_c, 0x20:
// m_looped 0x18, m_numKeys 0x19, m_numAttribs 0x1A,
// m_times 0x20, m_keys 0x28). Size 0x30. Vtable
// _ZTV13FxInfoForce_c at 0x82C5D8: D2, D0, Load, GetValue
// (TERAMATI); no D1 symbol exists in the original ledger/nm
// (the compiler here may emit D1 as an alias of D2).
//
// Behaviour (TERAMATI):
// - Ctor (0x43B094): constructs m_interpInfo
//   (FxInterpInfo32_c C1), sets m_type = 0x2002 and
//   m_interpInfo.m_numAttribs = 3, then allocates
//   m_interpInfo.m_keys as a fixed 0x18 bytes (3 attrib
//   pointers) at align 4 from g_fxMan's FxMemoryPool_c
//   (+0x100). m_timeModeParticle and m_interpInfo.m_numKeys
//   are left uninitialised; a null GetMem result is stored
//   as-is.
// - Load (0x43B0F4): tail-calls m_interpInfo.Load(file)
//   (FxInterpInfo32_c::Load); `version` is ignored.
// - GetValue (0x43B0FC): the interp time is b when
//   m_timeModeParticle == 0, else a / d (the fdiv is computed
//   unconditionally before the select, so FP flags may be
//   raised even in the b branch — quirk). It evaluates
//   m_interpInfo.GetVal(values, time) into a 3-float stack
//   buffer and accumulates into MovementInfo_t::vel
//   (+0x0C/+0x10/+0x14 of `out`):
//   vel.{x,y,z} += values[0..2] * c (fmadd). `flag` is
//   ignored; nothing else in `out` is touched. If
//   m_numAttribs was lowered after construction, the
//   unwritten buffer slots are accumulated uninitialised
//   (quirk, preserved by the uninitialised local array).
// - Dtor (0x43C804 D2 / 0x43C818 D0): destroys m_interpInfo
//   only (tail-call to FxInterpInfo32_c D1, D0 then tail-calls
//   operator delete); pool memory (m_keys/m_times) is not
//   freed. The original does not call FxInfo_c's dtor (a bare
//   `ret` at 0x439BA0); the implicit base-dtor call emitted
//   here is behaviourally identical (INFERENSI).
//
// BELUM TERBUKTI: parameter names (a..d, flag, version, file)
// and access specifiers; the semantic names of a/b/c/d
// (INFERENSI: a/d are particle age/lifetime, b system time,
// c a delta-time scale, from the ProcessMovementInfo call
// shape in FxInfoManager.h). CONFLICT for the coordinator:
// FxInfoManager.h declares this class via its FX_INFO_CLASS
// macro and comments its bodies as external; this TU now
// provides the bodies — update that comment at integration,
// do not add a second declaration.

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(FxInfoForce_c, 0x30);
VALIDATE_OFFSET(FxInfoForce_c, m_type, 0x8);
VALIDATE_OFFSET(FxInfoForce_c, m_timeModeParticle, 0xA);
VALIDATE_OFFSET(FxInfoForce_c, m_interpInfo, 0x10);
#pragma GCC diagnostic pop
