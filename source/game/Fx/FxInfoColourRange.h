#pragma once

#include "FxInfoManager.h" // FxInfo_c base + FxInfoColourRange_c decl

// FxInfoColourRange_c — original in Effects/fxInfo.cpp (DWARF
// decl Effects/fxInfo.h:345, size 0x30). All 6 ledger
// FxInfoColourRange_c rows (ctor C1/C2 alias, Load, GetValue,
// dtor D2/D0; no D1 row in the original) are reimplemented in
// FxInfoColourRange.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...af11,
// verified) at 0x43C220..0x43C324 and 0x43CD14..0x43CD5C.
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
// FX_INFO_CLASS macro line for FxInfoColourRange_c, type
// 0x4100, attribs 7) and is reused here, not redefined;
// VALIDATE_SIZE / VALIDATE_OFFSET for the class are emitted
// there.
//
// QUIRKS preserved (TERAMATI):
// - Ctor sets m_type = 0x4100 and m_interpInfo.m_numAttribs = 7
//   and pool-allocates m_interpInfo.m_keys as 0x38 bytes
//   (7 pointers) at align 4 from g_fxMan's FxMemoryPool_c
//   (+0x100); the allocation is unchecked. m_timeModeParticle
//   is left uninitialised (set later by FxInfoManager_c::Load).
// - Load(file, version) tail-calls m_interpInfo.Load(file);
//   version is ignored entirely.
// - GetValue(a, b, c, d, flag, out): c and flag are ignored.
//   The interp time is a / d when m_timeModeParticle != 0 and
//   b when it is 0 (the division is computed unconditionally
//   before the select). The 7 interp values are interleaved
//   into out as colour = {v0, v2, v4, v6} and colour2 =
//   {v1, v3, v5, untouched}: colour2.a (out+7) is never
//   written (INFERENSI: the out type is RenderInfo_t and the
//   attrib order is r/g/b min-max pairs plus alpha; the byte
//   offsets are TERAMATI). Each value is converted with
//   fcvtzu to uint32 and stored as its low byte, so values
//   above 255 wrap modulo 256 while negative/NaN values
//   saturate to 0 and huge values saturate to 0xFF. Finally
//   colId (out+8, int32) is set to 1; nothing else in `out`
//   is touched.
// - Dtor only destroys m_interpInfo; the m_keys array (pool
//   memory) is not freed.
//
// CONFLICTS / DEDUPE for the coordinator: FxInfoManager.h
// already declares this class via FX_INFO_CLASS; keep that
// line (or move the declaration here) — do not declare it
// twice. Access specifiers are BELUM TERBUKTI (see
// FxInfoManager.h); public there, ABI identical.

static_assert(sizeof(FxInfoColourRange_c) == 0x30,
              "FxInfoColourRange_c size");
