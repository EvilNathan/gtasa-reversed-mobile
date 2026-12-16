#pragma once

#include "FxInfoManager.h" // FxInfo_c base + FxInfoNoise_c decl

// FxInfoNoise_c — original in Effects/fxInfo.cpp (DWARF decl
// Effects/fxInfo.h:323, size 0x30). All 6 ledger FxInfoNoise_c
// rows (ctor C1/C2 alias at 0x43AEA4, Load 0x43AF04, GetValue
// 0x43AF0C, dtor D2 0x43C7BC / D0 0x43C7D0; no D1 row in the
// original) are reimplemented in FxInfoNoise.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...af11, verified).
// Status: reversed, NOT verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI. DWARF bool8 is
// spelled uint8 here (same ABI/mangling: ...h, not ...b);
// u_native is spelled unsigned long long (mangling `y`).
//
// Layout (TERAMATI, DWARF): base FxInfo_c (size 0x10: vptr
// 0x00, m_type 0x08 uint16, m_timeModeParticle 0x0A bool8) +
// m_interpInfo 0x10 (FxInterpInfo32_c, size 0x20; its
// m_numAttribs at +0x1A, m_keys at +0x28). Total size 0x30.
// The class declaration itself lives in FxInfoManager.h (the
// FX_INFO_CLASS macro line for FxInfoNoise_c, type 0x2001,
// attribs 1) and is reused here, not redefined; VALIDATE_SIZE
// / VALIDATE_OFFSET for the class are emitted there.
//
// QUIRKS preserved (TERAMATI):
// - Ctor sets m_type = 0x2001 and m_interpInfo.m_numAttribs
//   = 1 and pool-allocates m_interpInfo.m_keys as 8 bytes
//   (1 pointer) at align 4 from g_fxMan's FxMemoryPool_c
//   (+0x100); the allocation is unchecked.
//   m_timeModeParticle is left uninitialised (set later by
//   FxInfoManager_c::Load).
// - Load(file, version) tail-calls m_interpInfo.Load(file);
//   version is ignored entirely.
// - GetValue(a, b, c, d, flag, out): flag is ignored. The
//   interp time is a / d when m_timeModeParticle == 0, else
//   b; the division a / d is evaluated unconditionally
//   before the select (fdiv + fcsel eq, TERAMATI), so a zero
//   d still produces its Inf/NaN even when b is used. Only
//   the single interp value values[0] is read.
// - The noise vector is three successive rand() draws, each
//   mapped by a fused multiply-add: (rand() % 10000) *
//   0.0002f - 1.0f, i.e. components in [-1, 0.9998] in
//   0.0002 steps, then RwV3dNormalize(&noise, &noise) in
//   place (return value ignored), then scaled by
//   values[0] * c. There is no guard against a zero /
//   near-zero noise vector before normalising (whatever
//   RwV3dNormalize does with it is external, BELUM
//   TERBUKTI here).
// - out is MovementInfo_t (INFERENSI: type 0x2001 is in the
//   movement range and only out+0x0C..0x17 is touched, which
//   is MovementInfo_t::vel; the offsets themselves are
//   TERAMATI). vel is perturbed but its speed is preserved:
//   oldLen = RwV3dLength(&vel) is taken BEFORE vel += noise;
//   afterwards, only if the new length is > 0 (fcmp/b.le, so
//   NaN also skips), vel is normalised in place; finally
//   vel *= oldLen unconditionally. So a zero old velocity
//   ends exactly zero, and a perturbation that cancels vel
//   to zero (or NaN) skips the normalise but is still
//   rescaled by oldLen. Nothing else in `out` is touched.
// - Dtor only destroys m_interpInfo; the m_keys array (pool
//   memory) is not freed.
//
// CONFLICTS / DEDUPE for the coordinator: FxInfoManager.h
// already declares this class via FX_INFO_CLASS; keep that
// line (or move the declaration here) — do not declare it
// twice. RwV3dNormalize's return type is spelled float here
// (as in Fx/Fx.cpp; Fx/FxEmitter.cpp spells RwV3d*) — same
// mangling either way, return ignored at both call sites,
// true return type BELUM TERBUKTI. Access specifiers are
// BELUM TERBUKTI (see FxInfoManager.h); public there, ABI
// identical.

static_assert(sizeof(FxInfoNoise_c) == 0x30, "FxInfoNoise_c size");
