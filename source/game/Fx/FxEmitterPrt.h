#pragma once

#include "FxEmitter.h" // FxEmitterPrt_c layout + operator new[] decl

// FxEmitterPrt_c — original in Effects/fxEmitter.cpp (DWARF decl
// Effects/fxEmitter.h:40, size 0x48). The single ledger symbol
// for this class, operator new[] at 0x4370C0 (32 bytes), is
// reimplemented in FxEmitterPrt.cpp from the arm64 disassembly
// of the locked target build (libGTASA.so SHA-256
// 12527bfd...af11, verified). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (DWARF/disassembly
// of the locked build) unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Layout (TERAMATI, DWARF; definition reused from Fx/FxEmitter.h,
// not duplicated here): Particle_c/ListItem_c base 0x00..0x0F
// (m_prev 0x00, m_next 0x08, no vtable), m_life 0x10,
// m_currLife 0x14, m_pos 0x18, m_vel 0x24, m_fxSysPtr 0x30,
// m_multR..m_multRot 0x38..0x3D, m_randR..m_randB 0x3E..0x40,
// m_brightness 0x41, m_zRot 0x42, m_localToSystem 0x43 (bool8,
// spelled uint8), m_currRot 0x44; size 0x48. No ctor/dtor
// symbol exists for this class in the ledger (DWARF artificial
// ctor, inlined; only the ListItem_c base ctor runs per pool
// element), so both stay defaulted in FxEmitter.h.
//
// QUIRK preserved (TERAMATI, 0x4370C0): operator new[] does
// NOT use the global allocator. It tail-calls
// g_fxMan.m_fxMemPool.GetMem((int32)size, 4) — the pool at
// g_fxMan+0x100, align hard-coded to 4, and the unsigned long
// size truncated to int32 (mov w1, w9), so sizes >= 2^31 wrap
// negative/huge in GetMem's uint32 arithmetic and the result
// (including nullptr) is returned unchecked, with no
// bad_alloc. Callers (FxManager_c pool fill, TERAMATI in
// FxManager.cpp) pass count*sizeof+8 for the array cookie.
//
// CONFLICTS / DEDUPE for the coordinator (do not include
// together): Fx/FxManager.h defines its own FxEmitterPrt_c
// (tail padding instead of the real fields at 0x3E..0x47, no
// operator new[] declaration); Fx/FxEmitter_c.h defines
// another full copy (also without operator new[]). FxEmitter.h
// is reused here because it carries the full DWARF fields and
// the operator new[] declaration. tests/test_fx_manager.cpp
// and tests/collision_stubs.cpp still stub
// _ZN14FxEmitterPrt_cnaEm weak; drop those stubs when this
// file is integrated into a target that also links them.

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
// Size and the remaining offsets are already validated in
// FxEmitter.h; pin the members it does not.
VALIDATE_SIZE(FxEmitterPrt_c, 0x48);
VALIDATE_OFFSET(FxEmitterPrt_c, m_currLife, 0x14);
VALIDATE_OFFSET(FxEmitterPrt_c, m_multA, 0x3B);
VALIDATE_OFFSET(FxEmitterPrt_c, m_brightness, 0x41);
VALIDATE_OFFSET(FxEmitterPrt_c, m_localToSystem, 0x43);
#pragma GCC diagnostic pop
