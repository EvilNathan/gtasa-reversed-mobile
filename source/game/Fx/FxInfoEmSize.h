#pragma once

#include "FxInfoManager.h" // FxInfo_c base, EmissionInfo_t, and the
                           // FxInfoEmSize_c declaration itself
                           // (canonical owner; reused, not redefined)

// FxInfoEmSize_c — original in Effects/fxInfo.cpp (DWARF decl
// Effects/fxInfo.h:313, size 0x30). All 6 ledger FxInfoEmSize_c
// rows (ctor C1/C2 alias, Load, GetValue, dtor D2, dtor D0) are
// reimplemented in FxInfoEmSize.cpp from the arm64 disassembly
// at 0x43A934..0x43AA04 and 0x43C57C..0x43C5C4 of the locked
// target build (libGTASA.so sha256 12527bfd...af11, verified).
// Status: reversed, NOT verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI. DWARF bool8 is
// spelled uint8 in the base header (same ABI/mangling:
// GetValue ...h, not ...b); u_native is spelled unsigned long
// long (mangling `y`).
//
// Layout (TERAMATI, DWARF + disassembly): size 0x30, base
// FxInfo_c 0x10 (vptr 0x00, m_type 0x08, m_timeModeParticle
// 0x0A) + m_interpInfo (FxInterpInfo32_c) at 0x10, size 0x20
// (m_looped 0x18, m_numKeys 0x19, m_numAttribs 0x1A, m_times
// 0x20, m_keys 0x28). The class declaration lives in
// FxInfoManager.h (FX_INFO_CLASS macro); this header only adds
// the per-class documentation and layout validation.
//
// QUIRKS preserved (TERAMATI):
// - The ctor sets m_type = 0x1004 and m_interpInfo.m_numAttribs
//   = 7, then unconditionally pool-allocates m_interpInfo.m_keys
//   as 0x38 bytes (7 pointers) at align 4 from g_fxMan's
//   FxMemoryPool_c (+0x100). m_timeModeParticle and
//   m_interpInfo.m_numKeys are left uninitialised.
// - Load ignores its version argument entirely and tail-calls
//   m_interpInfo.Load(file) (the version register is passed
//   through to the callee, which takes no such parameter).
// - GetValue uses only its first float as the interp time;
//   the other three floats and the flag byte are ignored. The
//   7 interp values map interleaved into EmissionInfo_t:
//   values[0] -> radius, values[1/3/5] -> sizeMin.x/y/z,
//   values[2/4/6] -> sizeMax.x/y/z. No other EmissionInfo_t
//   field is touched, and `out` is dereferenced unchecked.
// - The dtor only destroys m_interpInfo (pool memory for
//   m_keys/m_times is not freed); D0 additionally tail-calls
//   operator delete. No D1 symbol exists in the original
//   (only D2/D0 in the ledger and dynamic symbol table); the
//   C++ definition here also emits D1 as an alias, which is
//   ABI-harmless (BELUM TERBUKTI why the original lacks it,
//   INFERENSI: no complete-object destruction site).
//
// CONFLICTS / DEDUPE for the coordinator: FxInfoManager.h
// already declares this class (and the other 31 FxInfo*_c
// subclasses) via its FX_INFO_CLASS macro and includes the
// FxInterpInfo{Float,32,U255,255}.h headers; including this
// header together with FxInfoManager.h is intended. FxManager.h
// is deliberately not included (duplicate FxMemoryPool_c /
// FxSystem.h types); the .cpp reaches g_fxMan's pool the same
// way FxInfoManager.cpp does.

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(FxInfoEmSize_c, 0x30);
VALIDATE_OFFSET(FxInfoEmSize_c, m_type, 0x8);
VALIDATE_OFFSET(FxInfoEmSize_c, m_timeModeParticle, 0xA);
VALIDATE_OFFSET(FxInfoEmSize_c, m_interpInfo, 0x10);
#pragma GCC diagnostic pop
