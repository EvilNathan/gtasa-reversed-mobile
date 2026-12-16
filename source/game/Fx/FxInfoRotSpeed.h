#pragma once

#include "FxInfoManager.h" // FxInfo_c base, MovementInfo_t and the
                           // FxInfoRotSpeed_c declaration itself
                           // (macro there; reused, not redefined)

// FxInfoRotSpeed_c — original in Effects/fxInfo.cpp (DWARF decl
// Effects/fxInfo.h:331, size 0x30). All 6 ledger
// FxInfoRotSpeed_c rows (ctor C1/C2 aliases, Load, GetValue,
// dtor D2/D0) are reimplemented in FxInfoRotSpeed.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...af11, verified), 0x43BA88..0x43BB38 and
// 0x43C9FC..0x43CA44. Status: reversed, NOT verified on device.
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
// _ZTV16FxInfoRotSpeed_c at 0x82C728: D2, D0, Load, GetValue
// (TERAMATI); no D1 symbol exists in the original ledger/nm
// (the compiler here may emit D1 as an alias of D2).
//
// Behaviour (TERAMATI):
// - Ctor (0x43BA88): constructs m_interpInfo
//   (FxInterpInfoFloat_c C1), sets m_type = 0x2100 and
//   m_interpInfo.m_numAttribs = 4, then allocates
//   m_interpInfo.m_keys as a fixed 0x20 bytes (4 attrib
//   pointers) at align 4 from g_fxMan's FxMemoryPool_c
//   (+0x100). m_timeModeParticle and m_interpInfo.m_numKeys
//   are left uninitialised; a null GetMem result is stored
//   as-is.
// - Load (0x43BAE8): tail-calls m_interpInfo.Load(file)
//   (FxInterpInfoFloat_c::Load); `version` is ignored.
// - GetValue (0x43BAF0): the interp time is a / d when
//   m_timeModeParticle is any nonzero byte, else b; the
//   division is computed unconditionally before the select
//   (quirk, preserved). c and flag are ignored. It evaluates
//   m_interpInfo.GetVal(values, time) into a 4-float stack
//   buffer and copies all 16 bytes to MovementInfo_t::rot
//   (+0x18 of `out`); nothing else in `out` is touched. If
//   m_numAttribs was lowered after construction, the
//   unwritten buffer slots are copied uninitialised (quirk,
//   preserved by the uninitialised local array).
// - Dtor (0x43C9FC D2 / 0x43CA10 D0): destroys m_interpInfo
//   only (tail-call to FxInterpInfoFloat_c D1, D0 then
//   tail-calls operator delete); pool memory (m_keys/m_times)
//   is not freed. The original does not call FxInfo_c's dtor
//   (a bare `ret` at 0x439BA0); the implicit base-dtor call
//   emitted here is behaviourally identical (INFERENSI).
//
// BELUM TERBUKTI: parameter names (a..d, flag, version, file)
// and access specifiers; the meaning of rot[0..3] (INFERENSI:
// rotation-speed curve values, from the class/field naming in
// FxInfoManager.h) and of a/b/d beyond the time select above.
// CONFLICT for the coordinator: FxInfoManager.h declares this
// class via its FX_INFO_CLASS macro and comments its bodies as
// external; this TU now provides the bodies — update that
// comment at integration, do not add a second declaration.

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(FxInfoRotSpeed_c, 0x30);
VALIDATE_OFFSET(FxInfoRotSpeed_c, m_type, 0x8);
VALIDATE_OFFSET(FxInfoRotSpeed_c, m_timeModeParticle, 0xA);
VALIDATE_OFFSET(FxInfoRotSpeed_c, m_interpInfo, 0x10);
#pragma GCC diagnostic pop
