#pragma once

#include "FxInfoManager.h" // FxInfo_c base, MovementInfo_t and the
                           // FxInfoFloat_c declaration itself
                           // (macro there; reused, not redefined)

// FxInfoFloat_c — original in Effects/fxInfo.cpp (DWARF decl
// Effects/fxInfo.h:332, size 0x30). All 6 ledger FxInfoFloat_c
// rows (ctor C1/C2 aliases, Load, GetValue, dtor D2/D0) are
// reimplemented in FxInfoFloat.cpp from the arm64 disassembly
// of the locked target build (libGTASA.so SHA-256
// 12527bfd...af11, verified), 0x43BB38..0x43BB8C and
// 0x43CA44..0x43CA8C. Status: reversed, NOT verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI. DWARF bool8 is
// spelled uint8 here (same ABI/mangling: ...h, not ...b);
// u_native is spelled unsigned long long (mangling `y`).
//
// Layout (TERAMATI, DWARF + disassembly): vptr 0x00,
// FxInfo_c::m_type 0x08 (uint16), m_timeModeParticle 0x0A
// (bool8), m_interpInfo 0x10 (FxInterpInfoFloat_c, 0x20:
// m_looped 0x18, m_numKeys 0x19, m_numAttribs 0x1A,
// m_times 0x20, m_keys 0x28). Size 0x30. Vtable
// _ZTV13FxInfoFloat_c at 0x82C758: D2, D0, Load, GetValue
// (TERAMATI from .data.rel.ro relocations); no D1 symbol
// exists in the original ledger/nm (the compiler here may
// emit D1 as an alias of D2).
//
// Behaviour (TERAMATI):
// - Ctor (0x43BB38): constructs m_interpInfo
//   (FxInterpInfoFloat_c C1), sets m_type = 0x2200 and
//   m_interpInfo.m_numAttribs = 0. Unlike the attrib-bearing
//   siblings it allocates NOTHING from g_fxMan's pool (no
//   m_keys array: 0 attribs), and m_timeModeParticle and
//   m_interpInfo.m_numKeys are left uninitialised.
// - Load (0x43BB78): tail-calls m_interpInfo.Load(file)
//   (FxInterpInfoFloat_c::Load) even though m_numAttribs is
//   0; `version` is ignored. What that Load then reads with
//   0 attribs is the interp class's business (reversed
//   elsewhere), not special-cased here (quirk preserved).
// - GetValue (0x43BB80, 12 bytes): writes the single byte 1
//   to out+0x28 — MovementInfo_t::hasFloatInfo — and returns.
//   a, b, c, d and flag are all ignored, m_interpInfo is
//   never evaluated, and nothing else in `out` is touched
//   (quirk: presence of this info alone flags the particle
//   as floating; no magnitude is produced).
// - Dtor (0x43CA44 D2 / 0x43CA58 D0): destroys m_interpInfo
//   only (tail-call to FxInterpInfoFloat_c D1, D0 then
//   tail-calls operator delete); pool memory is not freed
//   (none was allocated). The original does not call
//   FxInfo_c's dtor (a bare `ret` at 0x439BA0); the implicit
//   base-dtor call emitted here is behaviourally identical
//   (INFERENSI).
//
// BELUM TERBUKTI: parameter names (a..d, flag, version, file)
// and access specifiers. CONFLICT for the coordinator:
// FxInfoManager.h declares this class via its FX_INFO_CLASS
// macro and comments its bodies as external; this TU now
// provides the bodies — update that comment at integration,
// do not add a second declaration.

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(FxInfoFloat_c, 0x30);
VALIDATE_OFFSET(FxInfoFloat_c, m_type, 0x8);
VALIDATE_OFFSET(FxInfoFloat_c, m_timeModeParticle, 0xA);
VALIDATE_OFFSET(FxInfoFloat_c, m_interpInfo, 0x10);
#pragma GCC diagnostic pop
