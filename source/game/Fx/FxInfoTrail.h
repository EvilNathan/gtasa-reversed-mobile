#pragma once

#include "FxInfoManager.h" // FxInfo_c base, RenderInfo_t, and the
                           // FxInfoTrail_c declaration itself
                           // (canonical owner; reused, not redefined)

// FxInfoTrail_c — original in Effects/fxInfo.cpp (DWARF decl
// Effects/fxInfo.h:341, size 0x30). All 6 ledger FxInfoTrail_c
// rows (ctor C1/C2 alias, Load, GetValue, dtor D2, dtor D0) are
// reimplemented in FxInfoTrail.cpp from the arm64 disassembly
// at 0x43BEB0..0x43BF80 and 0x43CBF4..0x43CC3C of the locked
// target build (libGTASA.so sha256 12527bfd...af11, verified).
// Status: reversed, NOT verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI. DWARF bool8 is
// spelled uint8 in the base header (same ABI/mangling:
// GetValue ...h, not ...b); u_native is spelled unsigned long
// long (mangling `y`, not uint64/`m`).
//
// Layout (TERAMATI, DWARF + disassembly): size 0x30, public
// base FxInfo_c at 0x00, size 0x10 (vptr 0x00, m_type 0x08,
// m_timeModeParticle 0x0A) + m_interpInfo (FxInterpInfoU255_c)
// at 0x10, size 0x20 (its vptr 0x10, m_looped 0x18, m_numKeys
// 0x19, m_numAttribs 0x1A, m_times 0x20, m_keys 0x28). Vtable
// _ZTV13FxInfoTrail_c at 0x82C878: D2, D0, Load, GetValue
// (DWARF vtable slots 0/1 dtor, 2 Load, 3 GetValue; TERAMATI
// from the vtable relocations). The class declaration lives in
// FxInfoManager.h (FX_INFO_CLASS macro); this header only adds
// per-class documentation and layout validation, it does not
// redefine the class.
//
// QUIRKS preserved (TERAMATI):
// - The ctor constructs m_interpInfo first (zeroing its
//   m_looped/m_times/m_keys), sets m_type = 0x4010 and
//   m_interpInfo.m_numAttribs = 2, then unconditionally
//   pool-allocates m_interpInfo.m_keys as 0x10 bytes
//   (2 pointers) at align 4 from g_fxMan's FxMemoryPool_c
//   (+0x100). m_timeModeParticle and m_interpInfo.m_numKeys
//   are left uninitialised.
// - Load ignores its version argument entirely and tail-calls
//   m_interpInfo.Load(file) (the version register is passed
//   through to the callee, which takes no such parameter).
// - GetValue interp time: a / d when m_timeModeParticle == 0,
//   otherwise b (fcsel eq at 0x43BF3C picks the a/d result on
//   the == 0 path; the division is evaluated either way).
//   NOTE: this is the opposite selection from the one the
//   FxInfoForce_c reimplementation documents for the identical
//   fdiv/cmp/fcsel-eq sequence — flagged for the coordinator,
//   not changed here. `c` and the flag byte are ignored. The
//   2 interp values land in RenderInfo_t (INFERENSI: the out
//   type; TERAMATI: the offsets): trailId (out+0x2C) = 1 and
//   trailTime (out+0x30) = values[0] are stored together
//   first, then trailId is overwritten with 2 only when
//   values[1] > 0.1f (constant at 0x713514, bits 0x3DCCCCCD;
//   values[1] == 0.1f or NaN leaves trailId = 1, TERAMATI
//   from fcmp + b.le). No other field of `out` is touched and
//   `out` is dereferenced unchecked.
// - The dtor only destroys m_interpInfo (pool memory for
//   m_keys/m_times is not freed); D0 additionally tail-calls
//   operator delete. No D1 symbol exists in the original
//   (only D2/D0 in the ledger and dynamic symbol table); the
//   C++ definition here also emits D1 as an alias of D2, which
//   is ABI-harmless (BELUM TERBUKTI why the original lacks it,
//   INFERENSI: no complete-object destruction site). The
//   original dtor also makes no call to the FxInfo_c base
//   dtor; INFERENSI it was inlined empty, so the implicit
//   base-dtor call in this reimplementation is behaviourally
//   inert.
// - DWARF declares a class operator new (fxInfo.h:341) but no
//   _ZN13FxInfoTrail_cnwEm symbol or ledger row exists; it is
//   not declared here (BELUM TERBUKTI whether it was ever
//   defined; INFERENSI: inherited/declared by a shared macro
//   and unused, pool construction bypasses it).
//
// CONFLICTS / DEDUPE for the coordinator: FxInfoManager.h
// already declares this class (and the other 31 FxInfo*_c
// subclasses) via its FX_INFO_CLASS macro and includes the
// FxInterpInfo{Float,32,U255,255}.h headers; including this
// header together with FxInfoManager.h is intended. FxManager.h
// is deliberately not included (duplicate FxMemoryPool_c /
// FxSystem.h types); the .cpp reaches g_fxMan's pool the same
// way FxInfoManager.cpp does. tests/collision_stubs.cpp carries
// a weak C1 stub for this class and test_fx_info_manager.cpp
// stubs it too; both must yield to this definition at
// integration (not edited here).

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(FxInfoTrail_c, 0x30);
VALIDATE_OFFSET(FxInfoTrail_c, m_type, 0x8);
VALIDATE_OFFSET(FxInfoTrail_c, m_timeModeParticle, 0xA);
VALIDATE_OFFSET(FxInfoTrail_c, m_interpInfo, 0x10);
#pragma GCC diagnostic pop
