#pragma once

#include "FxInfoManager.h" // FxInfo_c base, MovementInfo_t and the
                           // FxInfoGroundCollide_c declaration
                           // itself (macro there; reused, not
                           // redefined)

// FxInfoGroundCollide_c — original in Effects/fxInfo.cpp
// (DWARF decl Effects/fxInfo.h:328, size 0x30). All 6 ledger
// FxInfoGroundCollide_c rows (ctor C1/C2 aliases, Load,
// GetValue, dtor D2/D0) are reimplemented in
// FxInfoGroundCollide.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...af11,
// verified), 0x43B544..0x43B7F8 and 0x43C924..0x43C96C.
// Status: reversed, NOT verified on device. Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI. DWARF bool8 is spelled
// uint8 here (same ABI/mangling: ...h, not ...b); u_native is
// spelled unsigned long long (mangling `y`). The bool
// parameters of CWorld::ProcessVerticalLine keep `bool`
// (mangling ...bbbbbb, TERAMATI).
//
// Layout (TERAMATI, DWARF + disassembly): vptr 0x00,
// FxInfo_c::m_type 0x08 (uint16), m_timeModeParticle 0x0A
// (bool8), m_interpInfo 0x10 (FxInterpInfo32_c, 0x20:
// m_looped 0x18, m_numKeys 0x19, m_numAttribs 0x1A,
// m_times 0x20, m_keys 0x28). Size 0x30. Vtable
// _ZTV21FxInfoGroundCollide_c at 0x82C698: D2, D0, Load,
// GetValue (TERAMATI); no D1 symbol exists in the original
// ledger/nm (the compiler here may emit D1 as an alias of D2).
//
// Behaviour (TERAMATI):
// - Ctor (0x43B544): constructs m_interpInfo, sets
//   m_type = 0x2020 and m_interpInfo.m_numAttribs = 3, then
//   allocates m_interpInfo.m_keys as a fixed 0x18 bytes
//   (3 attrib pointers) at align 4 from g_fxMan's
//   FxMemoryPool_c (+0x100). m_timeModeParticle and
//   m_interpInfo.m_numKeys are left uninitialised; a null
//   GetMem result is stored as-is.
// - Load (0x43B5A4): tail-calls m_interpInfo.Load(file);
//   `version` is ignored.
// - GetValue (0x43B5AC): `out` is a MovementInfo_t*; `flag`
//   is ignored. The interp time is a / d when
//   m_timeModeParticle == 0 and b otherwise (a / d is
//   computed either way). It calls
//   CWorld::ProcessVerticalLine(pos copy, pos.z - vel.z,
//   colPoint, entity, true, false, false, false, false,
//   false, nullptr) and returns untouched when that fails.
//   QUIRK (TERAMATI, preserved exactly): it then returns
//   when colPoint.z > pos.z AND also returns when
//   pos.z >= colPoint.z, so for any ordered (non-NaN) pair
//   the bounce below is unreachable; only a NaN in pos.z or
//   colPoint.z falls through. Whether that is an original
//   source bug is INFERENSI; the compiled behaviour is not.
//   Past the guards it evaluates m_interpInfo.GetVal(values,
//   time) (3 values), reflects vel about the colPoint normal
//   scaled by values[0] (vel - normal * (values[0] *
//   2 * (normal . vel))), adds a normalised random vector
//   (each component (rand() % 10000) * 0.0002f - 1, constant
//   at 0x744494) scaled by values[2] * c * 5, normalises the
//   sum, and writes pos.z = colPoint.z and vel =
//   values[1] * (pre-add reflected length) * normalised sum.
//   pos.x/pos.y and the rest of MovementInfo_t are untouched.
// - Dtor (0x43C924 D2 / 0x43C938 D0): destroys m_interpInfo
//   only (tail-call to FxInterpInfo32_c D1); pool memory
//   (m_keys/m_times) is not freed. The original does not call
//   FxInfo_c's dtor; the implicit base-dtor call emitted here
//   is behaviourally identical (INFERENSI).
//
// BELUM TERBUKTI: parameter names (a..d, flag, version, file)
// and access specifiers; the semantic names of the three
// interp values (bounce factor / speed scale / random scale
// above are INFERENSI from their use). CONFLICT for the
// coordinator: FxInfoManager.h declares this class via its
// FX_INFO_CLASS macro and comments its bodies as external;
// this TU now provides the bodies — update that comment at
// integration, do not add a second declaration. The .cpp
// declares CWorld::ProcessVerticalLine / RwV3dNormalize /
// RwV3dLength with asm labels and a local CColPoint layout
// stand-in instead of including Core/World.h /
// Collision/ColPrimitives.h (canonical owners, reversed
// elsewhere); no type is redefined.

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(FxInfoGroundCollide_c, 0x30);
VALIDATE_OFFSET(FxInfoGroundCollide_c, m_type, 0x8);
VALIDATE_OFFSET(FxInfoGroundCollide_c, m_timeModeParticle, 0xA);
VALIDATE_OFFSET(FxInfoGroundCollide_c, m_interpInfo, 0x10);
#pragma GCC diagnostic pop
