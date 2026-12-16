#pragma once

#include "FxInfoManager.h" // FxInfo_c base, RenderInfo_t and the
                           // FxInfoAnimTexture_c declaration
                           // itself (macro there; reused, not
                           // redefined)

// FxInfoAnimTexture_c — original in Effects/fxInfo.cpp (DWARF
// decl Effects/fxInfo.h:344, size 0x30). All 6 ledger
// FxInfoAnimTexture_c rows (ctor C1/C2 aliases, Load, GetValue,
// dtor D2/D0) are reimplemented in FxInfoAnimTexture.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...af11, verified),
// 0x43C164..0x43C220 and 0x43CCCC..0x43CD14. Status: reversed,
// NOT verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI. DWARF bool8 is spelled uint8
// here (same ABI/mangling: ...h, not ...b); u_native is
// spelled unsigned long long (mangling `y`).
//
// Layout (TERAMATI, DWARF + disassembly): vptr 0x00,
// FxInfo_c::m_type 0x08 (uint16), m_timeModeParticle 0x0A
// (bool8), m_interpInfo 0x10 (FxInterpInfo32_c, 0x20:
// m_looped 0x18, m_numKeys 0x19, m_numAttribs 0x1A,
// m_times 0x20, m_keys 0x28). Size 0x30. Vtable
// _ZTV19FxInfoAnimTexture_c at 0x82C908: D2, D0, Load,
// GetValue (TERAMATI from .rela.dyn slots +0x10..+0x28); no
// D1 symbol exists in the original ledger/nm (the compiler
// here may emit D1 as an alias of D2).
//
// Behaviour (TERAMATI):
// - Ctor (0x43C164): constructs m_interpInfo
//   (FxInterpInfo32_c C1), sets m_type = 0x4080 and
//   m_interpInfo.m_numAttribs = 1, then allocates
//   m_interpInfo.m_keys as a fixed 0x8 bytes (1 attrib
//   pointer) at align 4 from g_fxMan's FxMemoryPool_c
//   (+0x100). m_timeModeParticle and m_interpInfo.m_numKeys
//   are left uninitialised; a null GetMem result is stored
//   as-is.
// - Load (0x43C1C4): tail-calls m_interpInfo.Load(file)
//   (FxInterpInfo32_c::Load); `version` is ignored.
// - GetValue (0x43C1CC): evaluates m_interpInfo.GetVal(values,
//   time) into a 1-float stack buffer, where time is a / d
//   when m_timeModeParticle == 0 and b otherwise (a / d is
//   computed unconditionally, quirk; fcsel s0, s0, s1, eq
//   after cmp m_timeModeParticle, #0). It then writes
//   RenderInfo_t::hasAnimTextures (+0x34 of `out`) = 1 and
//   currTexId (+0x35) = (int8)(int32)values[0] (fcvtzs then
//   strb: truncation toward zero, then wrap mod 256). c and
//   `flag` are ignored; nothing else in `out` is touched. If
//   m_numAttribs was lowered to 0 after construction, the
//   unwritten buffer slot is used uninitialised (quirk,
//   preserved by the uninitialised local array).
// - Dtor (0x43CCCC D2 / 0x43CCE0 D0): destroys m_interpInfo
//   only (tail-call to FxInterpInfo32_c D1, D0 then tail-calls
//   operator delete); pool memory (m_keys/m_times) is not
//   freed. The original does not call FxInfo_c's dtor (a bare
//   `ret` at 0x439BA0); the implicit base-dtor call emitted
//   here is behaviourally identical (INFERENSI).
//
// BELUM TERBUKTI: parameter names (a..d, flag, version, file)
// and access specifiers; the semantic roles of a/b/d beyond
// the formula above; float->int32 conversion of values[0]
// outside int32 range / NaN (original fcvtzs saturates /
// yields 0, the C++ cast here is UB there). CONFLICT for the
// coordinator: FxInfoManager.h declares this class via its
// FX_INFO_CLASS macro and comments its bodies as external;
// this TU now provides the bodies — update that comment at
// integration, do not add a second declaration. Also note
// FxInfoForce.cpp reads the identical fcsel sequence the
// opposite way (time = b when m_timeModeParticle == 0); per
// FCSEL semantics (cond true picks the first source) the
// reading here and in FxInfoFriction.cpp is the correct one.

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(FxInfoAnimTexture_c, 0x30);
VALIDATE_OFFSET(FxInfoAnimTexture_c, m_type, 0x8);
VALIDATE_OFFSET(FxInfoAnimTexture_c, m_timeModeParticle, 0xA);
VALIDATE_OFFSET(FxInfoAnimTexture_c, m_interpInfo, 0x10);
#pragma GCC diagnostic pop
