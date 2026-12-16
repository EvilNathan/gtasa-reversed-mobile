#pragma once

#include "FxInfoManager.h" // FxInfo_c base, MovementInfo_t and the
                           // FxInfoJitter_c declaration itself
                           // (macro there; reused, not redefined)

// FxInfoJitter_c — original in Effects/fxInfo.cpp (DWARF decl
// Effects/fxInfo.h:330, size 0x30). All 6 ledger
// FxInfoJitter_c rows (ctor C1/C2 aliases, Load, GetValue,
// dtor D2/D0) are reimplemented in FxInfoJitter.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...af11, verified), 0x43B8FC..0x43BA88 and
// 0x43C9B4..0x43C9FC. Status: reversed, NOT verified on
// device. Claims are TERAMATI (DWARF/disassembly of the
// locked build) unless marked INFERENSI / BELUM TERBUKTI.
// DWARF bool8 is spelled uint8 here (same ABI/mangling: ...h,
// not ...b); u_native is spelled unsigned long long
// (mangling `y`).
//
// Layout (TERAMATI, DWARF + disassembly): vptr 0x00,
// FxInfo_c::m_type 0x08 (uint16), m_timeModeParticle 0x0A
// (bool8), m_interpInfo 0x10 (FxInterpInfo32_c, 0x20:
// m_looped 0x18, m_numKeys 0x19, m_numAttribs 0x1A,
// m_times 0x20, m_keys 0x28). Size 0x30. Vtable
// _ZTV14FxInfoJitter_c at 0x82C6F8: D2, D0, Load, GetValue
// (TERAMATI); no D1 symbol exists in the original ledger/nm
// (the compiler here may emit D1 as an alias of D2).
//
// Behaviour (TERAMATI):
// - Ctor (0x43B8FC): constructs m_interpInfo
//   (FxInterpInfo32_c C1), sets m_type = 0x2080 and
//   m_interpInfo.m_numAttribs = 1, then allocates
//   m_interpInfo.m_keys as a fixed 0x8 bytes (1 attrib
//   pointer) at align 4 from g_fxMan's FxMemoryPool_c
//   (+0x100). m_timeModeParticle and m_interpInfo.m_numKeys
//   are left uninitialised; a null GetMem result is stored
//   as-is.
// - Load (0x43B95C): tail-calls m_interpInfo.Load(file)
//   (FxInterpInfo32_c::Load); `version` is ignored.
// - GetValue (0x43B964): interp time is b, or a / d when
//   m_timeModeParticle != 0 (the division is evaluated either
//   way, before the select). It evaluates
//   m_interpInfo.GetVal(values, time) into a 1-float stack
//   buffer, then draws three libc rand() values (x, y, z in
//   that order), each mapped to (rand() % 10000) * 0.0002f -
//   1.0f (range [-1, 0.9998], fused multiply-add in the
//   original), normalises the vector in place with
//   RwV3dNormalize(&vec, &vec) (return value ignored), and
//   accumulates vec * (values[0] * c) into MovementInfo_t::pos
//   (+0x00 of `out`). `flag` is ignored; nothing else in
//   `out` is touched. Quirks preserved: a zero/near-zero
//   random vector is handed to RwV3dNormalize as-is, and if
//   m_numAttribs was lowered to 0 after construction the
//   uninitialised values[0] is still used.
// - Dtor (0x43C9B4 D2 / 0x43C9C8 D0): destroys m_interpInfo
//   only (tail-call to FxInterpInfo32_c D1, D0 then tail-calls
//   operator delete); pool memory (m_keys/m_times) is not
//   freed. The original does not call FxInfo_c's dtor; the
//   implicit base-dtor call emitted here is behaviourally
//   identical (INFERENSI).
//
// BELUM TERBUKTI: parameter names (a..d, flag, version, file)
// and access specifiers; the semantic names of a/b/c/d
// (INFERENSI: a = elapsed, b = particle time ratio, c =
// scale, d = life, from the ProcessMovementInfo call site).
// CONFLICT for the coordinator: FxInfoManager.h declares this
// class via its FX_INFO_CLASS macro and comments its bodies
// as external; this TU now provides the bodies — update that
// comment at integration, do not add a second declaration.

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(FxInfoJitter_c, 0x30);
VALIDATE_OFFSET(FxInfoJitter_c, m_type, 0x8);
VALIDATE_OFFSET(FxInfoJitter_c, m_timeModeParticle, 0xA);
VALIDATE_OFFSET(FxInfoJitter_c, m_interpInfo, 0x10);
#pragma GCC diagnostic pop
