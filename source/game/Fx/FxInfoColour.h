#pragma once

#include "FxInfoManager.h" // FxInfo_c base, RenderInfo_t, and the
                           // FxInfoColour_c declaration itself
                           // (canonical owner; reused, not redefined)

// FxInfoColour_c — original in Effects/fxInfo.cpp (DWARF decl
// Effects/fxInfo.h:336, size 0x30; ctor fxInfo.cpp:1636). All 6
// ledger FxInfoColour_c rows (ctor C1/C2 alias, Load, GetValue,
// dtor D2, dtor D0) are reimplemented in FxInfoColour.cpp from
// the arm64 disassembly at 0x43BBE0..0x43BCB8 and
// 0x43CAD4..0x43CB1C of the locked target build (libGTASA.so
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
// 0x0A) + m_interpInfo (FxInterpInfoU255_c) at 0x10, size 0x20
// (m_looped 0x18, m_numKeys 0x19, m_numAttribs 0x1A, m_times
// 0x20, m_keys 0x28). The class declaration lives in
// FxInfoManager.h (FX_INFO_CLASS macro); this header only adds
// the per-class documentation and layout validation.
//
// QUIRKS preserved (TERAMATI):
// - The ctor sets m_type = 0x4001 and m_interpInfo.m_numAttribs
//   = 4, then unconditionally pool-allocates m_interpInfo.m_keys
//   as 0x20 bytes (4 pointers) at align 4 from g_fxMan's
//   FxMemoryPool_c (+0x100). m_timeModeParticle and
//   m_interpInfo.m_numKeys are left uninitialised.
// - Load ignores its version argument entirely and tail-calls
//   m_interpInfo.Load(file).
// - GetValue picks the interp time from m_timeModeParticle, NOT
//   from the `flag` argument (flag and `c` are never used):
//   m_timeModeParticle == 0 -> time = b; otherwise time = a / d
//   (the division is computed unconditionally before the select,
//   so a == d == 0 still produces a NaN that is then discarded
//   in the == 0 branch). Parameter meanings beyond that are
//   INFERENSI (a = particle age, b = normalised time, d = life
//   span); BELUM TERBUKTI. The 4 interp values are truncated
//   toward zero to int32 (fcvtzs: NaN -> 0, out-of-range
//   saturates) and only the low byte of each is stored, into
//   RenderInfo_t::colour r/g/b/a (out+0..3); nothing else in
//   `out` is written and `out` is dereferenced unchecked.
//   Values outside 0..255 therefore wrap modulo 256.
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
VALIDATE_SIZE(FxInfoColour_c, 0x30);
VALIDATE_OFFSET(FxInfoColour_c, m_type, 0x8);
VALIDATE_OFFSET(FxInfoColour_c, m_timeModeParticle, 0xA);
VALIDATE_OFFSET(FxInfoColour_c, m_interpInfo, 0x10);
#pragma GCC diagnostic pop
