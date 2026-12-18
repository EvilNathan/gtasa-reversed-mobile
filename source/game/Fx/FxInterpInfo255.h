#pragma once

#include "FxInterpInfoFloat.h" // FxInterpInfo_c base (reused, not redefined)

// FxInterpInfo255_c — original in Effects/fxInterp.cpp +
// Effects/fxLoad.cpp (DWARF decl Effects/fxInterp.h:200, size
// 0x20). All 7 ledger FxInterpInfo255_c rows (ctor C1/C2, dtor
// D0/D1/D2, GetVal, Load) reimplemented in FxInterpInfo255.cpp
// from the arm64 disassembly at 0x43D5D4..0x43D7B8 and
// 0x55B418 of the locked target build (libGTASA.so sha256
// 12527bfd...af11, verified). Status: reversed, NOT verified.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI. u_native is spelled
// unsigned long long (mangling `y`).
//
// Layout (TERAMATI): base FxInterpInfo_c 0x18 (vptr 0x00,
// m_looped 0x08 bool8, m_numKeys 0x09 int8, m_numAttribs 0x0A
// int8, m_times 0x10 uint16*, times stored as time*256).
// Derived adds m_keys 0x18 (int16**, m_keys[attrib][key],
// values stored as value*128 despite the "255" name: Load uses
// fcvtzs #7 and GetVal multiplies by 0.0078125f = 1/128).
//
// QUIRKS preserved (TERAMATI):
// - Ctor zeroes only m_looped/m_times/m_keys (inlined base);
//   m_numKeys/m_numAttribs left uninitialised. Dtor empty,
//   pool memory not freed; D0 tail-calls operator delete.
// - GetVal interpolation has a reversed slope: result is
//   prev/128 + ratio * (prev/128 - cur/128). fnmsub at
//   0x43D798 computes prev - cur*scale (FNMSUB Sd,Sn,Sm,Sa
//   = Sa - Sn*Sm; rechecked against ab39a4ce disassembly
//   2026-12-18, host test_fx_interp_info255). Single-key
//   and past-the-end branches return stored value/128.
// - GetVal with m_numKeys <= 0 (and != 1) reads
//   m_keys[attrib][m_numKeys - 1] (negative index); looped wrap
//   truncates time/lastTime to int32; NaN time falls through
//   to the past-the-end values.
// - Load ignores every ReadLine/sscanf result; "%s" unbounded.
//   Caller presets m_numAttribs and the m_keys array itself
//   (INFERENSI: Load never allocates m_keys nor sets
//   m_numAttribs, re-reads m_looped/m_numKeys and re-fills
//   m_times per attrib, allocating m_times only for attrib 0).
//   Both allocs are (int8)m_numKeys * 2 bytes, align 2.
//   Stored time = (uint16)(int)(value * 256), stored key =
//   (int16)(int)(value * 128) (truncation, wrap on overflow).
//
// CONFLICTS / DEDUPE for the coordinator: base FxInterpInfo_c
// comes from FxInterpInfoFloat.h pending a shared fxInterp.h;
// including this header also declares FxInterpInfoFloat_c.
// FxManager.h (used by the .cpp for g_fxMan.m_fxMemPool)
// defines its own FxMemoryPool_c; do not include
// Fx/FxMemoryPool.h together with it until deduped.

class FxInterpInfo255_c : public FxInterpInfo_c {
public:
    int16** m_keys; // 0x18

    FxInterpInfo255_c();           // 0x43D5D4 (C1/C2)
    ~FxInterpInfo255_c() override; // 0x43CE50 (D1/D2), 0x43D5F0 (D0)

    void Load(unsigned long long file) override; // 0x55B418
    // 0x43D5F4: values[attrib] at `time` for every attrib.
    void GetVal(float* values, float time);
};
VALIDATE_SIZE(FxInterpInfo255_c, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(FxInterpInfo255_c, m_keys, 0x18);
#pragma GCC diagnostic pop
