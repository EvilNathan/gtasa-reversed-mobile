#pragma once

#include "FxInfoManager.h" // FxInfo_c base + FxInfoHeatHaze_c decl

// FxInfoHeatHaze_c — original in Effects/fxInfo.cpp (DWARF
// decl Effects/fxInfo.h:339, size 0x30). All 6 ledger
// FxInfoHeatHaze_c rows (ctor C1/C2 alias, Load, GetValue,
// dtor D2/D0; no D1 row in the original) are reimplemented
// in FxInfoHeatHaze.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...af11,
// verified) at 0x43BE5C..0x43BEB0 and 0x43CBAC..0x43CBF4.
// Status: reversed, NOT verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI. DWARF bool8 is
// spelled uint8 here (same ABI/mangling: ...h, not ...b);
// u_native is spelled unsigned long long (mangling `y`).
//
// Layout (TERAMATI, DWARF): base FxInfo_c (size 0x10: vptr
// 0x00, m_type 0x08 uint16, m_timeModeParticle 0x0A bool8) +
// m_interpInfo 0x10 (FxInterpInfo255_c, size 0x20; its
// m_numAttribs at +0x1A, m_keys at +0x28). Total size 0x30.
// The class declaration itself lives in FxInfoManager.h (the
// FX_INFO_CLASS macro line for FxInfoHeatHaze_c, type 0x4008,
// attribs 0) and is reused here, not redefined; VALIDATE_SIZE
// / VALIDATE_OFFSET for the class are emitted there.
//
// QUIRKS preserved (TERAMATI):
// - Ctor sets m_type = 0x4008 and m_interpInfo.m_numAttribs = 0
//   and, unlike the attrib-bearing siblings, pool-allocates
//   nothing: m_interpInfo.m_keys stays nullptr (set by the
//   FxInterpInfo255_c ctor). m_timeModeParticle is left
//   uninitialised (set later by FxInfoManager_c::Load).
// - Load(file, version) still tail-calls m_interpInfo.Load(file)
//   even though there are 0 attribs; version is ignored.
// - GetValue(a, b, c, d, flag, out) ignores every argument
//   except `out` and never consults m_interpInfo: it only
//   stores 1 at out+0x36, i.e. RenderInfo_t::hasHeatHaze
//   (INFERENSI: the out type; offset TERAMATI).
// - Dtor only destroys m_interpInfo; nothing is freed.
//
// CONFLICTS / DEDUPE for the coordinator: FxInfoManager.h
// already declares this class via FX_INFO_CLASS; keep that
// line (or move the declaration here) — do not declare it
// twice. Access specifiers are BELUM TERBUKTI (see
// FxInfoManager.h); public there, ABI identical.

static_assert(sizeof(FxInfoHeatHaze_c) == 0x30,
              "FxInfoHeatHaze_c size");
