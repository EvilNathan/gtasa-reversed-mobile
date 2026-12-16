#pragma once

#include "FxInfoManager.h" // FxInfo_c base, MovementInfo_t and the
                           // FxInfoAttractPt_c declaration itself
                           // (macro there; reused, not redefined)

// FxInfoAttractPt_c — original in Effects/fxInfo.cpp (DWARF
// decl Effects/fxInfo.h:326, size 0x30). All 6 ledger
// FxInfoAttractPt_c rows (ctor C1/C2 aliases, Load, GetValue,
// dtor D2/D0) are reimplemented in FxInfoAttractPt.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...af11, verified),
// 0x43B258..0x43B3A8 and 0x43C894..0x43C8DC. Status: reversed,
// NOT verified on device.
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
// _ZTV17FxInfoAttractPt_c at 0x82C638: D2, D0, Load, GetValue
// (TERAMATI); no D1 symbol exists in the original ledger/nm
// (the compiler here may emit D1 as an alias of D2).
//
// Behaviour (TERAMATI):
// - Ctor (0x43B258): constructs m_interpInfo
//   (FxInterpInfo32_c C1), sets m_type = 0x2008 and
//   m_interpInfo.m_numAttribs = 4, then allocates
//   m_interpInfo.m_keys as a fixed 0x20 bytes (4 attrib
//   pointers) at align 4 from g_fxMan's FxMemoryPool_c
//   (+0x100). m_timeModeParticle and m_interpInfo.m_numKeys
//   are left uninitialised; a null GetMem result is stored
//   as-is.
// - Load (0x43B2B8): tail-calls m_interpInfo.Load(file)
//   (FxInterpInfo32_c::Load); `version` is ignored.
// - GetValue (0x43B2C0): evaluates m_interpInfo.GetVal(values,
//   time) into a 4-float stack buffer, where time is a / d
//   when m_timeModeParticle == 0 and b otherwise (a / d is
//   computed unconditionally, then selected). `flag` is
//   ignored. diff = {values[0], values[1], values[2]} -
//   MovementInfo_t::pos; len = RwV3dLength(&diff); if
//   len > 0, RwV3dNormalize(&diff, &diff); if len > 0.1f,
//   MovementInfo_t::vel += diff * (values[0] * c). pos, rot
//   and the has*Info bytes are never written; vel is written
//   only in the len > 0.1f branch. NaN len skips both the
//   normalize and the vel update (b.le in the original).
// - Dtor (0x43C894 D2 / 0x43C8A8 D0): destroys m_interpInfo
//   only (tail-call to FxInterpInfo32_c D1, D0 then tail-calls
//   operator delete); pool memory (m_keys/m_times) is not
//   freed. The original does not call FxInfo_c's dtor (a bare
//   `ret` at 0x439BA0); the implicit base-dtor call emitted
//   here is behaviourally identical (INFERENSI).
//
// QUIRK preserved (TERAMATI): values[3] is never read. The
// attraction scale is values[0] * c — the attract point's x
// coordinate doubles as the strength — not values[3] * c as
// the 4th attrib would suggest (compare FxInfoAttractLine_c
// at 0x43B4F0, which does load its last attrib values[6] for
// the same scale; whether this is an original source bug is
// INFERENSI). The normalize also runs before the 0.1f
// threshold test, so it executes even when vel is not
// updated.
//
// BELUM TERBUKTI: parameter names (a..d, flag, version, file)
// and access specifiers; the semantic names of a..d (INFERENSI:
// a/d is a normalised time, b a particle time, c a strength
// scale, from the ProcessMovementInfo call site in
// FxInfoManager.h). CONFLICT for the coordinator:
// FxInfoManager.h declares this class via its FX_INFO_CLASS
// macro and comments its bodies as external; this TU now
// provides the bodies — update that comment at integration,
// do not add a second declaration.

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(FxInfoAttractPt_c, 0x30);
VALIDATE_OFFSET(FxInfoAttractPt_c, m_type, 0x8);
VALIDATE_OFFSET(FxInfoAttractPt_c, m_timeModeParticle, 0xA);
VALIDATE_OFFSET(FxInfoAttractPt_c, m_interpInfo, 0x10);
#pragma GCC diagnostic pop
