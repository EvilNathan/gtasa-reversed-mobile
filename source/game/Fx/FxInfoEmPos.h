#pragma once

#include "FxInfoManager.h" // FxInfo_c base, EmissionInfo_t, and the
                           // FxInfoEmPos_c declaration itself
                           // (canonical owner; reused, not redefined)

// FxInfoEmPos_c — original in Effects/fxInfo.cpp. All 6 ledger
// FxInfoEmPos_c rows (ctor C1/C2 alias, Load, GetValue, dtor
// D2, dtor D0) are reimplemented in FxInfoEmPos.cpp from the
// arm64 disassembly at 0x43ACAC..0x43AD5C and
// 0x43C6E4..0x43C72C of the locked target build (libGTASA.so
// sha256 12527bfd...af11, verified). Status: reversed, NOT
// verified on device.
// Claims are TERAMATI (disassembly/relocations of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI. DWARF bool8
// is spelled uint8 in the base header (same ABI/mangling:
// GetValue ...h, not ...b); u_native is spelled unsigned long
// long (mangling `y`, not uint64/`m`).
//
// Layout (TERAMATI, disassembly): size 0x30, public base
// FxInfo_c at 0x00, size 0x10 (vptr 0x00, m_type 0x08,
// m_timeModeParticle 0x0A) + m_interpInfo (FxInterpInfoFloat_c)
// at 0x10, size 0x20 (its vptr 0x10, m_looped 0x18, m_numKeys
// 0x19, m_numAttribs 0x1A, m_times 0x20, m_keys 0x28). Vtable
// _ZTV13FxInfoEmPos_c at 0x82C518 (slots D2, D0, Load,
// GetValue per the FxInfo_c base declaration, INFERENSI from
// the sibling classes; vtable contents not dumped). The class
// declaration lives in FxInfoManager.h (FX_INFO_CLASS macro);
// this header only adds per-class documentation and layout
// validation, it does not redefine the class. The exact DWARF
// declaration line in Effects/fxInfo.h is BELUM TERBUKTI (not
// extracted; ledger only gives the file).
//
// QUIRKS preserved (TERAMATI):
// - The ctor constructs m_interpInfo first (FxInterpInfoFloat_c
//   C1 at this+0x10), sets m_type = 0x1080 and
//   m_interpInfo.m_numAttribs = 3, then unconditionally
//   pool-allocates m_interpInfo.m_keys as 0x18 bytes
//   (3 pointers) at align 4 from g_fxMan's FxMemoryPool_c
//   (+0x100). m_timeModeParticle and m_interpInfo.m_numKeys
//   are left uninitialised.
// - Load ignores its version argument entirely and tail-calls
//   m_interpInfo.Load(file) (the version register is passed
//   through to the callee, which takes no such parameter).
// - GetValue uses only its first float as the interp time;
//   the other three floats and the flag byte are ignored. The
//   3 interp values are copied verbatim to EmissionInfo_t::pos
//   (out+0x44/0x48/0x4C, INFERENSI: the out type; TERAMATI:
//   the offsets). No other field of `out` is touched and `out`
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
// - Whether DWARF declares a class operator new (as for the
//   sibling FxInfoEmDir_c) is BELUM TERBUKTI; no
//   _ZN13FxInfoEmPos_cnwEm symbol or ledger row exists and it
//   is not declared here (INFERENSI: shared-macro declaration,
//   unused, pool construction bypasses it).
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
VALIDATE_SIZE(FxInfoEmPos_c, 0x30);
VALIDATE_OFFSET(FxInfoEmPos_c, m_type, 0x8);
VALIDATE_OFFSET(FxInfoEmPos_c, m_timeModeParticle, 0xA);
VALIDATE_OFFSET(FxInfoEmPos_c, m_interpInfo, 0x10);
#pragma GCC diagnostic pop
