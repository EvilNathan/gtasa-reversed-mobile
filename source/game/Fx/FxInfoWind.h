#pragma once

#include "FxInfoManager.h" // FxInfo_c base, MovementInfo_t and the
                           // FxInfoWind_c declaration itself
                           // (macro there; reused, not redefined)

// FxInfoWind_c — original in Effects/fxInfo.cpp (DWARF decl
// Effects/fxInfo.h:329, size 0x30). All 6 ledger FxInfoWind_c
// rows (ctor C1/C2 aliases, Load, GetValue, dtor D2/D0) are
// reimplemented in FxInfoWind.cpp from the arm64 disassembly
// of the locked target build (libGTASA.so SHA-256
// 12527bfd...af11, verified), 0x43B7F8..0x43B8FC and
// 0x43C96C..0x43C9B4. Status: reversed, NOT verified on
// device. Claims are TERAMATI (DWARF/disassembly of the
// locked build) unless marked INFERENSI / BELUM TERBUKTI.
// DWARF bool8 is spelled uint8 here (same ABI/mangling:
// ...h, not ...b); u_native is spelled unsigned long long
// (mangling `y`).
//
// Layout (TERAMATI, DWARF + disassembly): vptr 0x00,
// FxInfo_c::m_type 0x08 (uint16), m_timeModeParticle 0x0A
// (bool8), m_interpInfo 0x10 (FxInterpInfo32_c, 0x20:
// m_looped 0x18, m_numKeys 0x19, m_numAttribs 0x1A,
// m_times 0x20, m_keys 0x28). Size 0x30. Vtable
// _ZTV12FxInfoWind_c at 0x82C6C8: D2, D0, Load, GetValue
// (TERAMATI); no D1 symbol exists in the original ledger/nm
// (the compiler here may emit D1 as an alias of D2).
//
// Behaviour (TERAMATI):
// - Ctor (0x43B7F8): constructs m_interpInfo
//   (FxInterpInfo32_c C1), sets m_type = 0x2040 and
//   m_interpInfo.m_numAttribs = 1, then allocates
//   m_interpInfo.m_keys as a fixed 0x8 bytes (1 attrib
//   pointer) at align 4 from g_fxMan's FxMemoryPool_c
//   (+0x100). m_timeModeParticle and m_interpInfo.m_numKeys
//   are left uninitialised; a null GetMem result is stored
//   as-is.
// - Load (0x43B858): tail-calls m_interpInfo.Load(file)
//   (FxInterpInfo32_c::Load); `version` is ignored.
// - GetValue (0x43B860): interp time is a / d when
//   m_timeModeParticle == 0, else b (fcsel eq picks the
//   quotient; the division is evaluated either way). It
//   evaluates m_interpInfo.GetVal(values, time) into a
//   1-float stack buffer, then accumulates into
//   MovementInfo_t::vel (+0x0C of `out`):
//   scale = (*g_fxMan.m_windStrength * values[0]) * c and
//   vel += g_fxMan.m_windDir[xyz] * scale component-wise
//   (m_windDir at g_fxMan+0x58, m_windStrength at +0x60;
//   the m_windDir pointer is reloaded for the y and z
//   components). `flag` is ignored; nothing else in `out`
//   is touched. Null wind pointers are dereferenced as-is.
// - Dtor (0x43C96C D2 / 0x43C980 D0): destroys m_interpInfo
//   only (tail-call to FxInterpInfo32_c D1, D0 then
//   tail-calls operator delete); pool memory (m_keys/
//   m_times) is not freed. The original does not call
//   FxInfo_c's dtor (a bare `ret` at 0x439BA0); the implicit
//   base-dtor call emitted here is behaviourally identical
//   (INFERENSI).
//
// BELUM TERBUKTI: parameter names (a..d, flag, version,
// file) and access specifiers; the semantic roles of a/b/c/d
// beyond the arithmetic above (INFERENSI: a/d are particle
// age/lifetime, b system time, c a delta scale, matching the
// movement-info call site). CONFLICTS for the coordinator:
// FxInfoManager.h declares this class via its FX_INFO_CLASS
// macro and comments its bodies as external; this TU now
// provides the bodies — update that comment at integration,
// do not add a second declaration. FxManager.h (canonical
// owner of m_windDir/m_windStrength offsets) also defines
// its own FxMemoryPool_c, so FxInfoWind.cpp accesses g_fxMan
// by byte offset instead of including it. Note FxInfoForce_c
// has the identical fcsel sequence (0x43B124) but its
// reversed code selects the opposite time branch — flagged
// for the coordinator, not fixed here.

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(FxInfoWind_c, 0x30);
VALIDATE_OFFSET(FxInfoWind_c, m_type, 0x8);
VALIDATE_OFFSET(FxInfoWind_c, m_timeModeParticle, 0xA);
VALIDATE_OFFSET(FxInfoWind_c, m_interpInfo, 0x10);
#pragma GCC diagnostic pop
