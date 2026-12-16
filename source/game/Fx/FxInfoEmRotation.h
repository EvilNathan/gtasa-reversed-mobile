#pragma once

#include "FxInfoManager.h" // FxInfo_c base, EmissionInfo_t and the
                           // FxInfoEmRotation_c declaration itself
                           // (macro there; reused, not redefined)

// FxInfoEmRotation_c — original in Effects/fxInfo.cpp (DWARF
// decl Effects/fxInfo.h:320, size 0x30). All 6 ledger
// FxInfoEmRotation_c rows (ctor C1/C2 aliases, Load, GetValue,
// dtor D2/D0) are reimplemented in FxInfoEmRotation.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...af11, verified),
// 0x43ADFC..0x43AEA4 and 0x43C774..0x43C7BC. Status: reversed,
// NOT verified on device. Claims are TERAMATI (DWARF/
// disassembly of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI. DWARF bool8 is spelled uint8 here (same
// ABI/mangling: ...h, not ...b); u_native is spelled unsigned
// long long (mangling `y`).
//
// Layout (TERAMATI, DWARF + disassembly): vptr 0x00,
// FxInfo_c::m_type 0x08 (uint16), m_timeModeParticle 0x0A
// (bool8), m_interpInfo 0x10 (FxInterpInfoFloat_c, 0x20:
// m_looped 0x18, m_numKeys 0x19, m_numAttribs 0x1A,
// m_times 0x20, m_keys 0x28). Size 0x30. Vtable
// _ZTV18FxInfoEmRotation_c at 0x82C578: D2, D0, Load,
// GetValue (TERAMATI, relocations); no D1 symbol exists in
// the original ledger/nm (the compiler here may emit D1 as
// an alias of D2).
//
// Behaviour (TERAMATI):
// - Ctor (0x43ADFC): constructs m_interpInfo, sets
//   m_type = 0x1200 and m_interpInfo.m_numAttribs = 2, then
//   allocates m_interpInfo.m_keys as a fixed 0x10 bytes
//   (2 attrib pointers) at align 4 from g_fxMan's
//   FxMemoryPool_c (+0x100). m_timeModeParticle and
//   m_interpInfo.m_numKeys are left uninitialised; a null
//   GetMem result is stored as-is.
// - Load (0x43AE5C): tail-calls m_interpInfo.Load(file);
//   `version` is ignored.
// - GetValue (0x43AE64): evaluates m_interpInfo.GetVal(values,
//   a) into a 2-float stack buffer and copies values[0]/[1]
//   to EmissionInfo_t::rot[0]/rot[1] (+0x50/+0x54 of `out`).
//   b, c, d and flag are ignored; nothing else in `out` is
//   touched. If m_numAttribs was lowered after construction,
//   the unwritten buffer slots are copied uninitialised
//   (quirk, preserved by the uninitialised local array).
// - Dtor (0x43C774 D2 / 0x43C788 D0): destroys m_interpInfo
//   only (tail-call to FxInterpInfoFloat_c D1); pool memory
//   (m_keys/m_times) is not freed. The original does not call
//   FxInfo_c's dtor (a bare `ret` at 0x439BA0); the implicit
//   base-dtor call emitted here is behaviourally identical
//   (INFERENSI).
//
// BELUM TERBUKTI: parameter names (a..d, flag, version, file)
// and access specifiers; whether rot[0]/rot[1] are min/max
// (INFERENSI from EmissionInfo_t field naming in
// FxInfoManager.h). CONFLICT for the coordinator:
// FxInfoManager.h declares this class via its FX_INFO_CLASS
// macro and comments its bodies as external; this TU now
// provides the bodies — update that comment at integration,
// do not add a second declaration. tests/collision_stubs.cpp
// carries a weak stub for the ctor and
// tests/test_fx_info_manager.cpp a local FX_INFO_STUB for this
// class; both are coordinator-owned and untouched here.

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(FxInfoEmRotation_c, 0x30);
VALIDATE_OFFSET(FxInfoEmRotation_c, m_type, 0x8);
VALIDATE_OFFSET(FxInfoEmRotation_c, m_timeModeParticle, 0xA);
VALIDATE_OFFSET(FxInfoEmRotation_c, m_interpInfo, 0x10);
#pragma GCC diagnostic pop
