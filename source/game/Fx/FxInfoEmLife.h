#pragma once

#include "FxInfoManager.h" // FxInfo_c base + FxInfoEmLife_c decl

// FxInfoEmLife_c — original in Effects/fxInfo.cpp (DWARF decl
// Effects/fxInfo.h:317, size 0x30). All 6 ledger FxInfoEmLife_c
// rows (ctor C1/C2 alias, Load, GetValue, dtor D2/D0; no D1 row
// in the original) are reimplemented in FxInfoEmLife.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...af11, verified) at
// 0x43AC04..0x43ACAC and 0x43C69C..0x43C6E4.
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
// FX_INFO_CLASS macro line for FxInfoEmLife_c, type 0x1040,
// attribs 2) and is reused here, not redefined; VALIDATE_SIZE
// / VALIDATE_OFFSET for the class are emitted there.
//
// QUIRKS preserved (TERAMATI):
// - Ctor sets m_type = 0x1040 and m_interpInfo.m_numAttribs = 2
//   and pool-allocates m_interpInfo.m_keys as 0x10 bytes
//   (2 pointers) at align 4 from g_fxMan's FxMemoryPool_c
//   (+0x100); the allocation is unchecked. m_timeModeParticle
//   is left uninitialised (set later by FxInfoManager_c::Load).
// - Load(file, version) tail-calls m_interpInfo.Load(file);
//   version is ignored entirely.
// - GetValue(a, b, c, d, flag, out) uses only `a` as the
//   interp time: b, c, d and flag are ignored. It writes the
//   two interp values to out+0x3C/+0x40, i.e.
//   EmissionInfo_t::life.x/life.y (INFERENSI: the out type;
//   offsets TERAMATI), and touches nothing else in `out`.
// - Dtor only destroys m_interpInfo; the m_keys array (pool
//   memory) is not freed.
//
// CONFLICTS / DEDUPE for the coordinator: FxInfoManager.h
// already declares this class via FX_INFO_CLASS; keep that
// line (or move the declaration here) — do not declare it
// twice. Access specifiers are BELUM TERBUKTI (see
// FxInfoManager.h); public there, ABI identical.

static_assert(sizeof(FxInfoEmLife_c) == 0x30, "FxInfoEmLife_c size");
