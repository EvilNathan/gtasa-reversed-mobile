#pragma once

#include "FxInterpInfoFloat.h" // FxInterpInfo_c base (reused)

// FxInterpInfoU255_c — original in Effects/fxInterp.cpp +
// Effects/fxLoad.cpp (DWARF decl Effects/fxInterp.h:131, size
// 0x20). All 7 ledger FxInterpInfoU255_c symbols (ctor C1/C2,
// dtor D0/D1/D2 aliases counted separately, GetVal, Load)
// reimplemented in FxInterpInfoU255.cpp from the arm64
// disassembly at 0x43D224..0x43D3EC and 0x55AFA4 of the locked
// target build (libGTASA.so sha256 12527bfd...af11, verified).
// Status: reversed, NOT verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI. u_native is spelled
// unsigned long long (mangling `y`, not uint64/`m`).
//
// Layout (TERAMATI, DWARF): base FxInterpInfo_c (size 0x18, see
// FxInterpInfoFloat.h) + m_keys 0x18 (uint16**, decl line 155;
// m_keys[attrib][key], values stored as value*256, like the
// uint16 key times time*256).
//
// QUIRKS preserved (TERAMATI):
// - Interpolation is normal: result = prev + ratio *
//   (next - prev). fnmsub at 0x43D3CC computes
//   next*scale - prev (FNMSUB Sd,Sn,Sm,Sa = Sn*Sm - Sa);
//   an earlier wave misread it as prev - next, disproven
//   by device A/B (fx_interp_getval probe0, wave 2).
// - Ctor zeroes only m_looped/m_times/m_keys;
//   m_numKeys/m_numAttribs left uninitialised. Load relies on
//   the caller presetting m_numAttribs and the m_keys array
//   itself (INFERENSI: caller side; Load never allocates the
//   m_keys array nor sets m_numAttribs, and re-reads
//   m_looped/m_numKeys and re-fills m_times for every attrib,
//   allocating m_times only for attrib 0).
// - Load ignores every ReadLine/sscanf result; "%s" is
//   unbounded. Both allocs are (int8)m_numKeys * 2 bytes,
//   align 2. Key time and value are both stored via fixed-
//   point fcvtzs #8 (value*256 truncated to int32, low 16 bits
//   kept); overflow/NaN saturation of fcvtzs is BELUM
//   TERBUKTI in this reimplementation (plain C++ cast).
// - GetVal with m_numKeys <= 0 (and != 1) reads
//   m_keys[attrib][m_numKeys - 1] (negative index); looped wrap
//   truncates time/lastTime to int32. NaN time falls through
//   to the past-the-end values.
//
// CONFLICTS / DEDUPE for the coordinator: base FxInterpInfo_c
// comes from FxInterpInfoFloat.h pending a shared fxInterp.h.
// FxManager.h (used by the .cpp for g_fxMan.m_fxMemPool)
// defines its own FxMemoryPool_c; Fx/FxMemoryPool.h is the
// canonical owner, so do not include both until deduped.

class FxInterpInfoU255_c : public FxInterpInfo_c {
public:
    uint16** m_keys; // 0x18

    FxInterpInfoU255_c();           // 0x43D224 (C1/C2)
    ~FxInterpInfoU255_c() override; // 0x43CE50 (D1/D2), 0x43D240 (D0)

    void Load(unsigned long long file) override; // 0x55AFA4
    // 0x43D244: values[attrib] at `time` for every attrib.
    void GetVal(float* values, float time);
};
VALIDATE_SIZE(FxInterpInfoU255_c, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(FxInterpInfoU255_c, m_keys, 0x18);
#pragma GCC diagnostic pop
