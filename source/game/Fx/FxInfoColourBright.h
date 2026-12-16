#pragma once

#include "FxInfoManager.h" // FxInfo_c base, RenderInfo_t, and the
                           // FxInfoColourBright_c declaration
                           // itself (canonical owner; reused,
                           // not redefined)

// FxInfoColourBright_c — original in Effects/fxInfo.cpp
// (DWARF decl Effects/fxInfo.h:347, size 0x30; ctor
// fxInfo.cpp:2245). All 6 ledger FxInfoColourBright_c rows
// (ctor C1/C2 alias, Load, GetValue, dtor D2, dtor D0) are
// reimplemented in FxInfoColourBright.cpp from the arm64
// disassembly at 0x43C374..0x43C460 and 0x43CDA4..0x43CE0C
// of the locked target build (libGTASA.so sha256
// 12527bfd...af11, verified). Status: reversed, NOT verified
// on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI. DWARF bool8 is
// spelled uint8 in the base header (same ABI/mangling:
// GetValue ...h, not ...b); u_native is spelled unsigned long
// long (mangling `y`).
//
// Layout (TERAMATI, DWARF + disassembly): size 0x30, base
// FxInfo_c 0x10 (vptr 0x00, m_type 0x08, m_timeModeParticle
// 0x0A) + m_interpInfo (FxInterpInfoU255_c) at 0x10, size
// 0x20 (m_looped 0x18, m_numKeys 0x19, m_numAttribs 0x1A,
// m_times 0x20, m_keys 0x28). The class declaration lives in
// FxInfoManager.h (FX_INFO_CLASS macro); this header only
// adds the per-class documentation and layout validation.
//
// QUIRKS preserved (TERAMATI):
// - The ctor sets m_type = 0x4400 and
//   m_interpInfo.m_numAttribs = 5, then unconditionally
//   pool-allocates m_interpInfo.m_keys as 0x28 bytes (5
//   pointers) at align 4 from g_fxMan's FxMemoryPool_c
//   (+0x100). m_timeModeParticle and m_interpInfo.m_numKeys
//   are left uninitialised.
// - Load ignores its version argument entirely and tail-calls
//   m_interpInfo.Load(file).
// - GetValue picks the interp time from m_timeModeParticle,
//   NOT from the `flag` argument (flag and `c` are never
//   used): m_timeModeParticle == 0 -> time = a / d; otherwise
//   time = b (fcsel eq at 0x43C400 selects the ratio; the
//   division is computed unconditionally before the select,
//   so a == d == 0 still produces a NaN that is then
//   discarded in the nonzero branch). Parameter meanings
//   beyond that are INFERENSI (a = particle age, b =
//   normalised time, d = life span); BELUM TERBUKTI. The 5
//   interp values are converted with fcvtzu (UNSIGNED:
//   truncate toward zero, NaN and negatives become 0,
//   out-of-range saturates to UINT32_MAX) and only the low
//   byte of each is stored: values[0..3] into
//   RenderInfo_t::colour r/g/b/a (out+0..3), values[4] into
//   colour2.a (out+7) — colour2.r/g/b are NOT written — and
//   colId (out+8, int32) is unconditionally set to 2.
//   Nothing else in `out` is written and `out` is
//   dereferenced unchecked. Values above 255 therefore wrap
//   modulo 256, but negative values clamp to 0 (unlike
//   FxInfoColour_c's signed fcvtzs).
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
// header together with FxInfoManager.h is intended.
// FxManager.h is deliberately not included (duplicate
// FxMemoryPool_c / FxSystem.h types); the .cpp reaches
// g_fxMan's pool the same way FxInfoManager.cpp does.
// NOTE: FxInfoColour.h/.cpp and its test describe the
// sibling class's identical fcsel (0x43BC6C: fcsel s0, s0,
// s1, eq after fdiv s0, s0, s3) with the opposite branch
// meaning (== 0 -> b); the encoding selects the ratio when
// m_timeModeParticle == 0, as implemented here. Flagged for
// the coordinator; those files were not touched.

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(FxInfoColourBright_c, 0x30);
VALIDATE_OFFSET(FxInfoColourBright_c, m_type, 0x8);
VALIDATE_OFFSET(FxInfoColourBright_c, m_timeModeParticle, 0xA);
VALIDATE_OFFSET(FxInfoColourBright_c, m_interpInfo, 0x10);
#pragma GCC diagnostic pop
