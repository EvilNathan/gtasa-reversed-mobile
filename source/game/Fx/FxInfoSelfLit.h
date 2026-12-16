#pragma once

#include "FxInfoManager.h" // FxInfo_c base + FxInfoSelfLit_c decl

// FxInfoSelfLit_c — original in Effects/fxInfo.cpp (DWARF decl
// Effects/fxInfo.h:346, size 0x30). All 6 ledger
// FxInfoSelfLit_c rows (ctor C1/C2 alias, Load, GetValue, dtor
// D2/D0; no D1 row in the original) are reimplemented in
// FxInfoSelfLit.cpp from the arm64 disassembly of the locked
// target build (libGTASA.so SHA-256 12527bfd...af11, verified)
// at 0x43C324..0x43C374 and 0x43CD5C..0x43CDA4.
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
// FX_INFO_CLASS macro line for FxInfoSelfLit_c, type 0x4200,
// attribs 0) and is reused here, not redefined; VALIDATE_SIZE
// / VALIDATE_OFFSET for the class are emitted there.
//
// QUIRKS preserved (TERAMATI):
// - Ctor sets m_type = 0x4200 and m_interpInfo.m_numAttribs = 0
//   and, unlike siblings with attribs > 0, does NOT
//   pool-allocate m_interpInfo.m_keys (the interp ctor leaves
//   it null). m_timeModeParticle is left uninitialised (set
//   later by FxInfoManager_c::Load).
// - Load(file, version) is a bare `ret`: both arguments are
//   ignored and m_interpInfo.Load is never called, so no file
//   data is consumed for this info (INFERENSI: the .fxp format
//   carries no payload for self-lit).
// - GetValue(a, b, c, d, flag, out) ignores a/b/c/d/flag and
//   `this` entirely; it only writes byte 1 at out+0x37, i.e.
//   RenderInfo_t::isSelfLit (INFERENSI: the out type; offset
//   TERAMATI), and touches nothing else in `out`. It never
//   writes 0, so a reused RenderInfo_t keeps isSelfLit set.
// - Dtor only destroys m_interpInfo; nothing is freed.
//
// CONFLICTS / DEDUPE for the coordinator: FxInfoManager.h
// already declares this class via FX_INFO_CLASS; keep that
// line (or move the declaration here) — do not declare it
// twice. Access specifiers are BELUM TERBUKTI (see
// FxInfoManager.h); public there, ABI identical.

static_assert(sizeof(FxInfoSelfLit_c) == 0x30, "FxInfoSelfLit_c size");
