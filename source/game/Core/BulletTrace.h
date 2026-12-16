#pragma once

// CBulletTrace::Update -- 0x6E6700, 36 bytes, the single
// ledger row of class CBulletTrace (Weapons) in the locked
// target (libGTASA.so arm64, SHA-256 12527bfd...).
// Status: reversed, NOT verified on device.
//
// Ponytail / canonical owner: the CBulletTrace struct (and
// its Update() declaration) already lives in
// Renderer/BulletTraces.h, reversed with CBulletTraces from
// Renderer/specialfx.h (DWARF decl specialfx.h:27). This
// header only forwards to it -- no duplicate definition,
// layout or VALIDATE_* here. Layout (TERAMATI, validated
// there): size 0x2C; Start +0x00, End +0x0C (CVector),
// bIsUsed +0x18 (bool), TimeCreated +0x1C / LifeTime +0x20
// (uint32), Size +0x24 (float), Opaqueness +0x28 (uint8).
//
// Behaviour (TERAMATI, disasm 0x6E6700..0x6E6724): if the
// unsigned elapsed time CTimer::m_snTimeInMilliseconds -
// TimeCreated is >= LifeTime, bIsUsed is cleared (strb 0 at
// +0x18); otherwise nothing is written. Quirks kept:
// - No bIsUsed check (unlike the copy inlined into
//   CBulletTraces::Update 0x6E4D30): an unused trace, or a
//   raw bIsUsed byte > 1, is still cleared on expiry, and
//   left byte-for-byte untouched before expiry.
// - Expiry is >=, so LifeTime == 0 expires immediately and
//   elapsed == LifeTime already expires.
// - Elapsed is uint32 subtraction (cmp/b.lo unsigned), so
//   it wraps correctly across a TimeCreated near 2^32; a
//   TimeCreated in the future yields a huge elapsed and
//   expires at once unless LifeTime is even huger.
// - No other field (incl. padding) is ever written.

#include "../Renderer/BulletTraces.h" // CBulletTrace (canonical)
