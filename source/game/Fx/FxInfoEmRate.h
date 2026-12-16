#pragma once

#include "FxInfoManager.h" // FxInfo_c base, EmissionInfo_t, and the
                           // FxInfoEmRate_c declaration itself
                           // (canonical owner; reused, not redefined)

// FxInfoEmRate_c — original in Effects/fxInfo.cpp (DWARF decl
// Effects/fxInfo.h:312, size 0x30; ctor fxInfo.cpp:514). All 6
// ledger FxInfoEmRate_c rows (ctor C1/C2 alias, Load, GetValue,
// dtor D2, dtor D0) are reimplemented in FxInfoEmRate.cpp from
// the arm64 disassembly at 0x43A804..0x43A934 and
// 0x43C534..0x43C57C of the locked target build (libGTASA.so
// sha256 12527bfd...af11, verified). Status: reversed, NOT
// verified on device.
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
// - The ctor sets m_type = 0x1001 and m_interpInfo.m_numAttribs
//   = 1, then unconditionally pool-allocates m_interpInfo.m_keys
//   as 8 bytes (1 pointer) at align 4 from g_fxMan's
//   FxMemoryPool_c (+0x100). m_timeModeParticle and
//   m_interpInfo.m_numKeys are left uninitialised.
// - Load ignores its version argument entirely and tail-calls
//   m_interpInfo.Load(file).
// - GetValue always calls m_interpInfo.GetVal(&value, a) first,
//   even when flag is 0 and the value is then unused (its key
//   reads still happen). The second float `b` is never used.
//   With flag != 0: count = value * c. With flag == 0 the
//   integral form GetVal(0, time, delta) is used instead: if
//   a - c >= 0, count = GetVal(0, a, c); otherwise count =
//   GetVal(0, d, -(a - c)) stored to `out` first, then +=
//   GetVal(0, a, (a - c) + c) — the delta is recomputed as
//   (a - c) + c, not plain `a`, so float rounding can differ.
//   A NaN `a` (or `c`) makes a - c >= 0 false and takes the
//   two-integral branch. Parameter meanings beyond that are
//   INFERENSI (a = time, c = delta-like span, d = wrap time);
//   BELUM TERBUKTI. Only EmissionInfo_t::count (out+0) is
//   written; `out` is dereferenced unchecked.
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
VALIDATE_SIZE(FxInfoEmRate_c, 0x30);
VALIDATE_OFFSET(FxInfoEmRate_c, m_type, 0x8);
VALIDATE_OFFSET(FxInfoEmRate_c, m_timeModeParticle, 0xA);
VALIDATE_OFFSET(FxInfoEmRate_c, m_interpInfo, 0x10);
#pragma GCC diagnostic pop
