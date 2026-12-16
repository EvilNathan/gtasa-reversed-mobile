#pragma once

#include "FxInfoManager.h" // FxInfo_c base + FxInfoUnderwater_c decl

// FxInfoUnderwater_c — original in Effects/fxInfo.cpp (DWARF
// decl Effects/fxInfo.h:333, size 0x30). All 6 ledger
// FxInfoUnderwater_c rows (ctor C1/C2 alias, Load, GetValue,
// dtor D2/D0; no D1 row in the original) are reimplemented in
// FxInfoUnderwater.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...af11,
// verified) at 0x43BB8C..0x43BBE0 and 0x43CA8C..0x43CAD4.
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
// FX_INFO_CLASS macro line for FxInfoUnderwater_c, type
// 0x2400, attribs 0) and is reused here, not redefined;
// VALIDATE_SIZE / VALIDATE_OFFSET for the class are emitted
// there.
//
// QUIRKS preserved (TERAMATI):
// - Ctor sets m_type = 0x2400 and m_interpInfo.m_numAttribs
//   = 0 (single strb at +0x1A) and, unlike siblings with
//   attribs, pool-allocates nothing: m_interpInfo.m_keys is
//   whatever the FxInterpInfoU255_c ctor left (nullptr).
//   m_timeModeParticle is left uninitialised (set later by
//   FxInfoManager_c::Load).
// - Load(file, version) tail-calls m_interpInfo.Load(file)
//   even though m_numAttribs is 0; version is ignored
//   entirely.
// - GetValue(a, b, c, d, flag, out) ignores `this` and every
//   argument except `out`: it unconditionally stores byte 1
//   at out+0x29, i.e. MovementInfo_t::hasUnderwaterInfo
//   (INFERENSI: the out type; offset TERAMATI), and touches
//   nothing else. It never reads the interp info, so the
//   flag/floats cannot suppress the marker.
// - Dtor only destroys m_interpInfo; nothing is freed (no
//   m_keys array was ever allocated).
//
// CONFLICTS / DEDUPE for the coordinator: FxInfoManager.h
// already declares this class via FX_INFO_CLASS; keep that
// line (or move the declaration here) — do not declare it
// twice. Access specifiers are BELUM TERBUKTI (see
// FxInfoManager.h); public there, ABI identical.

static_assert(sizeof(FxInfoUnderwater_c) == 0x30,
              "FxInfoUnderwater_c size");
