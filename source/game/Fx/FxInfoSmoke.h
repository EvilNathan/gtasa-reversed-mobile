#pragma once

#include "FxInfoManager.h" // FxInfo_c base + FxInfoSmoke_c decl

// FxInfoSmoke_c — original in Effects/fxInfo.cpp (DWARF
// decl Effects/fxInfo.h:348, size 0x30). All 6 ledger
// FxInfoSmoke_c rows (ctor C1/C2 alias, Load, GetValue,
// dtor D2/D0; no D1 row in the original) are reimplemented
// in FxInfoSmoke.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...af11,
// verified) at 0x43C460..0x43C534 and 0x43CDEC..0x43CE34.
// Status: reversed, NOT verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI. DWARF bool8 is
// spelled uint8 here (same ABI/mangling: ...h, not ...b);
// u_native is spelled unsigned long long (mangling `y`).
//
// Layout (TERAMATI, DWARF): base FxInfo_c (size 0x10: vptr
// 0x00, m_type 0x08 uint16, m_timeModeParticle 0x0A bool8) +
// m_interpInfo 0x10 (FxInterpInfoU255_c, size 0x20; its
// m_numAttribs at +0x1A, m_keys at +0x28). Total size 0x30.
// The class declaration itself lives in FxInfoManager.h (the
// FX_INFO_CLASS macro line for FxInfoSmoke_c, type 0x8001,
// attribs 8) and is reused here, not redefined; VALIDATE_SIZE
// / VALIDATE_OFFSET for the class are emitted there.
//
// QUIRKS preserved (TERAMATI):
// - Ctor sets m_type = 0x8001 and m_interpInfo.m_numAttribs = 8
//   and pool-allocates m_interpInfo.m_keys as 0x40 bytes
//   (8 pointers) at align 4 from g_fxMan's FxMemoryPool_c
//   (+0x100); the allocation is unchecked. m_timeModeParticle
//   is left uninitialised (set later by FxInfoManager_c::Load).
// - Load(file, version) tail-calls m_interpInfo.Load(file);
//   version is ignored entirely.
// - GetValue(a, b, c, d, flag, out): c and flag are ignored.
//   The interp time is a / d when m_timeModeParticle != 0 and
//   b when it is 0 (the division is computed unconditionally
//   before the select). Of the 8 interp values, v0 becomes
//   smokeType (out+0x7B, int8) via fcvtzs to int32 stored as
//   its low byte, so it truncates toward zero and wraps
//   modulo 256 (300 -> 44, 128 -> -128, -1.5 -> -1), while
//   NaN converts to 0 and out-of-range values saturate to
//   INT32_MAX / INT32_MIN first (low bytes 0xFF / 0x00).
//   v1..v7 are copied raw as floats to smokeRed..smokeTime
//   (out+0x88..0xA3); nothing else in `out` is touched
//   (INFERENSI: the out type is RenderInfo_t and the attrib
//   order is type/r/g/b/a/bright/size/time; the byte offsets
//   are TERAMATI).
// - Dtor only destroys m_interpInfo; the m_keys array (pool
//   memory) is not freed.
//
// CONFLICTS / DEDUPE for the coordinator: FxInfoManager.h
// already declares this class via FX_INFO_CLASS; keep that
// line (or move the declaration here) — do not declare it
// twice. Access specifiers are BELUM TERBUKTI (see
// FxInfoManager.h); public there, ABI identical.

static_assert(sizeof(FxInfoSmoke_c) == 0x30,
              "FxInfoSmoke_c size");
