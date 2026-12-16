#pragma once

#include "FxInfoManager.h" // FxInfo_c base, RenderInfo_t and the
                           // FxInfoFlat_c declaration itself
                           // (macro there; reused, not redefined)

// FxInfoFlat_c — original in Effects/fxInfo.cpp (DWARF decl
// Effects/fxInfo.h:342, size 0x30). All 6 ledger FxInfoFlat_c
// rows (ctor C1/C2 aliases, Load, GetValue, dtor D2/D0) are
// reimplemented in FxInfoFlat.cpp from the arm64 disassembly
// of the locked target build (libGTASA.so SHA-256
// 12527bfd...af11, verified), 0x43BF80..0x43C080 and
// 0x43CC3C..0x43CC84. Status: reversed, NOT verified on
// device. Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI. DWARF bool8
// is spelled uint8 here (same ABI/mangling: ...h, not ...b);
// u_native is spelled unsigned long long (mangling `y`).
//
// Layout (TERAMATI, DWARF + disassembly): vptr 0x00,
// FxInfo_c::m_type 0x08 (uint16), m_timeModeParticle 0x0A
// (bool8), m_interpInfo 0x10 (FxInterpInfoFloat_c, 0x20:
// m_looped 0x18, m_numKeys 0x19, m_numAttribs 0x1A,
// m_times 0x20, m_keys 0x28). Size 0x30. Vtable
// _ZTV12FxInfoFlat_c at 0x82C8A8: D2, D0, Load, GetValue
// (TERAMATI via relocations); no D1 symbol exists in the
// original ledger/nm (the compiler here may emit D1 as an
// alias of D2).
//
// Behaviour (TERAMATI):
// - Ctor (0x43BF80): constructs m_interpInfo, sets
//   m_type = 0x4020 and m_interpInfo.m_numAttribs = 9, then
//   allocates m_interpInfo.m_keys as a fixed 0x48 bytes
//   (9 attrib pointers) at align 4 from g_fxMan's
//   FxMemoryPool_c (+0x100). m_timeModeParticle and
//   m_interpInfo.m_numKeys are left uninitialised; a null
//   GetMem result is stored as-is.
// - Load (0x43BFE0): tail-calls m_interpInfo.Load(file);
//   `version` is ignored.
// - GetValue (0x43BFE8): the interp time is a / d when
//   m_timeModeParticle == 0 and b otherwise (the division is
//   computed either way; c and flag are ignored). It evaluates
//   m_interpInfo.GetVal(values, time) into a 9-float stack
//   buffer, sets RenderInfo_t::isFlat (+0x78) to 1, copies
//   values[0..8] into flatMat.right/up/at (+0x38..+0x64,
//   skipping the flags/pad words at +0x44/+0x54) and finally
//   calls RwMatrixUpdate(&flatMat), ignoring its result.
//   flatMat.flags, flatMat.pos, the pad words and everything
//   else in `out` are left untouched (quirk). If
//   m_numAttribs was lowered after construction, the
//   unwritten buffer slots are copied uninitialised (quirk,
//   preserved by the uninitialised local array).
// - Dtor (0x43CC3C D2 / 0x43CC50 D0): destroys m_interpInfo
//   only (tail-call to FxInterpInfoFloat_c D1); pool memory
//   (m_keys/m_times) is not freed. The original does not call
//   FxInfo_c's dtor (a bare `ret` at 0x439BA0); the implicit
//   base-dtor call emitted here is behaviourally identical
//   (INFERENSI).
//
// BELUM TERBUKTI: parameter names (a..d, flag, version, file)
// and access specifiers; the semantic names of a/b/d (INFERENSI:
// a/d is a normalised particle age, b an absolute time, from
// the m_timeModeParticle switch). CONFLICT for the
// coordinator: FxInfoManager.h declares this class via its
// FX_INFO_CLASS macro and comments its bodies as external;
// this TU now provides the bodies — update that comment at
// integration, do not add a second declaration.

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(FxInfoFlat_c, 0x30);
VALIDATE_OFFSET(FxInfoFlat_c, m_type, 0x8);
VALIDATE_OFFSET(FxInfoFlat_c, m_timeModeParticle, 0xA);
VALIDATE_OFFSET(FxInfoFlat_c, m_interpInfo, 0x10);
#pragma GCC diagnostic pop
