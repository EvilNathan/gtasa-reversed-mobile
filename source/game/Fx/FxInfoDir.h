#pragma once

#include "FxInfoManager.h" // FxInfo_c base, RenderInfo_t, and the
                           // FxInfoDir_c declaration itself
                           // (canonical owner; reused, not redefined)

// FxInfoDir_c — original in Effects/fxInfo.cpp (DWARF decl
// Effects/fxInfo.h:343, size 0x30). All 6 ledger FxInfoDir_c
// rows (ctor C1/C2 alias, Load, GetValue, dtor D2, dtor D0) are
// reimplemented in FxInfoDir.cpp from the arm64 disassembly at
// 0x43C080..0x43C164 and 0x43CC84..0x43CCD0 of the locked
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
// m_timeModeParticle 0x0A) + m_interpInfo (FxInterpInfoFloat_c)
// at 0x10, size 0x20 (its vptr 0x10, m_looped 0x18, m_numKeys
// 0x19, m_numAttribs 0x1A, m_times 0x20, m_keys 0x28). Vtable
// _ZTV11FxInfoDir_c at 0x82C8D8: D2, D0, Load, GetValue
// (DWARF vtable slots 0/1 dtor, 2 Load, 3 GetValue). The class
// declaration lives in FxInfoManager.h (FX_INFO_CLASS macro);
// this header only adds per-class documentation and layout
// validation, it does not redefine the class.
//
// QUIRKS preserved (TERAMATI):
// - The ctor constructs m_interpInfo first (zeroing its
//   m_looped/m_times/m_keys), sets m_type = 0x4040 and
//   m_interpInfo.m_numAttribs = 3, then unconditionally
//   pool-allocates m_interpInfo.m_keys as 0x18 bytes
//   (3 pointers) at align 4 from g_fxMan's FxMemoryPool_c
//   (+0x100). m_timeModeParticle and m_interpInfo.m_numKeys
//   are left uninitialised.
// - Load ignores its version argument entirely and tail-calls
//   m_interpInfo.Load(file) (the version register is passed
//   through to the callee, which takes no such parameter).
// - GetValue picks the interp time by m_timeModeParticle:
//   zero -> a / d (so d == 0 yields inf/NaN time), nonzero ->
//   b. The fdiv a/d is computed unconditionally in the
//   original and discarded when m_timeModeParticle is nonzero.
//   The third float (c) and the flag byte are ignored. The 3
//   interp values are copied verbatim (not normalised) to
//   RenderInfo_t::dirVec (out+0x7C/0x80/0x84, INFERENSI: the
//   out type; TERAMATI: the offsets) and hasDir (out+0x79) is
//   set to 1 unconditionally. Then RwV3dLength(&dirVec) is
//   compared against 0.001f (rodata 0x71A1E0): only when the
//   length is strictly below it is useVel (out+0x7A) set to 1;
//   useVel is never cleared, so a previous 1 survives a long
//   direction. No other field of `out` is touched and `out`
//   is dereferenced unchecked.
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
// - DWARF declares a class operator new (fxInfo.h:343) but no
//   _ZN11FxInfoDir_cnwEm symbol or ledger row exists; it is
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
VALIDATE_SIZE(FxInfoDir_c, 0x30);
VALIDATE_OFFSET(FxInfoDir_c, m_type, 0x8);
VALIDATE_OFFSET(FxInfoDir_c, m_timeModeParticle, 0xA);
VALIDATE_OFFSET(FxInfoDir_c, m_interpInfo, 0x10);
#pragma GCC diagnostic pop
