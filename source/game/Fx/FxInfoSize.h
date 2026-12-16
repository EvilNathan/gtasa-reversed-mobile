#pragma once

#include "FxInfoManager.h" // FxInfo_c base, RenderInfo_t, and the
                           // FxInfoSize_c declaration itself
                           // (canonical owner; reused, not redefined)

// FxInfoSize_c — original in Effects/fxInfo.cpp (DWARF decl
// Effects/fxInfo.h:337, size 0x30). All 6 ledger FxInfoSize_c
// rows (ctor C1/C2 alias, Load, GetValue, dtor D2, dtor D0) are
// reimplemented in FxInfoSize.cpp from the arm64 disassembly
// at 0x43BCB8..0x43BDB0 and 0x43CB1C..0x43CB64 of the locked
// target build (libGTASA.so sha256 12527bfd...af11, verified).
// Status: reversed, NOT verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI. DWARF bool8 is
// spelled uint8 in the base header (same ABI/mangling:
// GetValue ...h, not ...b); u_native is spelled unsigned long
// long (mangling `y`).
//
// Layout (TERAMATI, DWARF + disassembly): size 0x30, base
// FxInfo_c 0x10 (vptr 0x00, m_type 0x08, m_timeModeParticle
// 0x0A) + m_interpInfo (FxInterpInfo32_c) at 0x10, size 0x20
// (m_looped 0x18, m_numKeys 0x19, m_numAttribs 0x1A, m_times
// 0x20, m_keys 0x28). The class declaration lives in
// FxInfoManager.h (FX_INFO_CLASS macro); this header only adds
// the per-class documentation and layout validation.
//
// QUIRKS preserved (TERAMATI):
// - The ctor sets m_type = 0x4002 and m_interpInfo.m_numAttribs
//   = 4, then unconditionally pool-allocates m_interpInfo.m_keys
//   as 0x20 bytes (4 pointers) at align 4 from g_fxMan's
//   FxMemoryPool_c (+0x100). m_timeModeParticle and
//   m_interpInfo.m_numKeys are left uninitialised.
// - Load downgrades m_interpInfo.m_numAttribs to 2 when the
//   version argument is <= 104 (signed compare; negative
//   versions included), otherwise leaves it as the ctor set
//   it, then tail-calls m_interpInfo.Load(file). INFERENSI:
//   old-format files carry only size.x/size.y, no sizeBias.
// - GetValue picks the interp time by m_timeModeParticle:
//   zero -> a / d, nonzero -> b. The division is computed
//   unconditionally (result discarded in the nonzero case).
//   The third float and the flag byte are ignored. values[0]
//   and values[1] always land in RenderInfo_t::size; sizeBias
//   gets values[2]/values[3] only when m_numAttribs is exactly
//   4, and is zeroed for any other count (including counts
//   above 4 whose extra values were just computed). No other
//   RenderInfo_t field is touched, and `out` is dereferenced
//   unchecked. The original's stack values buffer has room
//   for 16 floats before the saved registers, so a corrupt
//   m_numAttribs above 16 overruns it (mirrored here).
// - The dtor only destroys m_interpInfo (pool memory for
//   m_keys/m_times is not freed); D0 additionally tail-calls
//   operator delete. No D1 symbol exists in the original
//   (only D2/D0 in the ledger and dynamic symbol table); the
//   C++ definition here also emits D1 as an alias, which is
//   ABI-harmless (BELUM TERBUKTI why the original lacks it,
//   INFERENSI: no complete-object destruction site).
//
// CONFLICTS / DEDUPE for the coordinator: FxInfoManager.h
// already declares this class (and the other 31 FxInfo*_c
// subclasses) via its FX_INFO_CLASS macro and includes the
// FxInterpInfo{Float,32,U255,255}.h headers; including this
// header together with FxInfoManager.h is intended. FxManager.h
// is deliberately not included (duplicate FxMemoryPool_c /
// FxSystem.h types); the .cpp reaches g_fxMan's pool the same
// way FxInfoManager.cpp does.

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(FxInfoSize_c, 0x30);
VALIDATE_OFFSET(FxInfoSize_c, m_type, 0x8);
VALIDATE_OFFSET(FxInfoSize_c, m_timeModeParticle, 0xA);
VALIDATE_OFFSET(FxInfoSize_c, m_interpInfo, 0x10);
#pragma GCC diagnostic pop
