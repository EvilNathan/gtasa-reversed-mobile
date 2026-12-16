#pragma once

#include "FxInfoManager.h" // FxInfo_c base, EmissionInfo_t, and the
                           // FxInfoEmWeather_c declaration itself
                           // (canonical owner; reused, not redefined)

// FxInfoEmWeather_c — original in Effects/fxInfo.cpp (DWARF decl
// Effects/fxInfo.h:319, size 0x30; ctor fxInfo.cpp:834). All 6
// ledger FxInfoEmWeather_c rows (ctor C1/C2 alias, Load,
// GetValue, dtor D2, dtor D0) are reimplemented in
// FxInfoEmWeather.cpp from the arm64 disassembly at
// 0x43AD5C..0x43ADFC and 0x43C72C..0x43C774 of the locked target
// build (libGTASA.so sha256 12527bfd...af11, verified). Status:
// reversed, NOT verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI. DWARF bool8 is
// spelled uint8 in the base header (same ABI/mangling:
// GetValue ...h, not ...b); u_native is spelled unsigned long
// long (mangling `y`).
//
// Layout (TERAMATI, DWARF + disassembly): size 0x30, base
// FxInfo_c 0x10 (vptr 0x00, m_type 0x08, m_timeModeParticle
// 0x0A) + m_interpInfo (FxInterpInfoFloat_c) at 0x10, size 0x20
// (m_looped 0x18, m_numKeys 0x19, m_numAttribs 0x1A, m_times
// 0x20, m_keys 0x28). The class declaration lives in
// FxInfoManager.h (FX_INFO_CLASS macro); this header only adds
// the per-class documentation and layout validation.
//
// QUIRKS preserved (TERAMATI):
// - The ctor sets m_type = 0x1100 and m_interpInfo.m_numAttribs
//   = 4, then unconditionally pool-allocates m_interpInfo.m_keys
//   as 0x20 bytes (4 pointers) at align 4 from g_fxMan's
//   FxMemoryPool_c (+0x100). m_timeModeParticle and
//   m_interpInfo.m_numKeys are left uninitialised.
// - Load ignores its version argument entirely and tail-calls
//   m_interpInfo.Load(file).
// - GetValue uses only `a` (passed as the interp time to
//   m_interpInfo.GetVal(values, a)); b, c, d and flag are never
//   read. It copies all 4 interpolated values into
//   EmissionInfo_t::weather (out+0x58, one 16-byte vector
//   load/store in the original) and writes nothing else in
//   `out`, which is dereferenced unchecked. The meaning/order
//   of the 4 weather floats (wind/rain min/max) is INFERENSI;
//   BELUM TERBUKTI.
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
VALIDATE_SIZE(FxInfoEmWeather_c, 0x30);
VALIDATE_OFFSET(FxInfoEmWeather_c, m_type, 0x8);
VALIDATE_OFFSET(FxInfoEmWeather_c, m_timeModeParticle, 0xA);
VALIDATE_OFFSET(FxInfoEmWeather_c, m_interpInfo, 0x10);
#pragma GCC diagnostic pop
