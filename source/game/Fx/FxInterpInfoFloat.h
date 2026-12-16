#pragma once

#include "../../core/Types.h"

// FxInterpInfoFloat_c — original in Effects/fxInterp.cpp +
// Effects/fxLoad.cpp (DWARF decl Effects/fxInterp.h:96, size
// 0x20). All 8 ledger FxInterpInfoFloat_c symbols (ctor/dtor
// C1/C2/D0/D1/D2 aliases counted separately, GetVal x2, Load)
// reimplemented in FxInterpInfoFloat.cpp from the arm64
// disassembly at 0x43CE58..0x43D224 and 0x55AD7C of the locked
// target build (libGTASA.so sha256 12527bfd...af11, verified).
// Status: reversed, NOT verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI. DWARF bool8 is
// spelled uint8 here (same ABI/mangling); u_native is spelled
// unsigned long long (mangling `y`, not uint64/`m`).
//
// Layout (TERAMATI, DWARF): base FxInterpInfo_c (fxInterp.h:58,
// size 0x18, vtable: ~dtor slots 0/1, pure Load slot 2) has
// vptr 0x00, m_looped 0x08 (bool8), m_numKeys 0x09 (int8),
// m_numAttribs 0x0A (int8), m_times 0x10 (uint16*, key times
// stored as time*256). Derived adds m_keys 0x18 (float**,
// m_keys[attrib][key]).
//
// The base class is declared here only because no canonical
// fxInterp.h header exists yet; its ctor/dtor (0x43CE34 /
// 0x43CE50, D0 is a brk trap) are NOT reversed in this TU.
// QUIRKS preserved (TERAMATI):
// - Neither ctor initialises m_numKeys/m_numAttribs; the derived
//   ctor only zeroes m_looped/m_times/m_keys. Load relies on the
//   caller presetting m_numAttribs and the m_keys array itself
//   (INFERENSI: caller side; Load never allocates m_keys nor
//   sets m_numAttribs, and re-reads m_looped/m_numKeys and
//   re-fills m_times for every attrib, allocating m_times only
//   for attrib 0).
// - Load ignores every ReadLine/sscanf result; "%s" is unbounded.
//   m_times alloc size uses signed int8 m_numKeys*2, m_keys
//   alloc size uses zero-extended (uint8)m_numKeys*4.
// - GetVal(float*, float) with m_numKeys <= 0 (and != 1) reads
//   m_keys[attrib][m_numKeys - 1] (negative index); looped wrap
//   truncates time/lastTime to int32. NaN time falls through to
//   the past-the-end values.
// - GetVal(int, float, float) integrates the curve over
//   [time - delta, time] (trapezoid, parameter names INFERENSI)
//   and returns the integral, not divided by delta. With
//   m_numKeys == 0 it reads m_keys[attrib][-1] * delta; with
//   m_numKeys < 0 it returns 0. A key time past `time` at index
//   0 interpolates from m_times[-1]/m_keys[attrib][-1]. The
//   post-loop final segment width is prevTime - lastTime, which
//   is 0 when the loop ran to completion (dead in practice).
//
// CONFLICTS / DEDUPE for the coordinator (do not include
// together): FxInterpInfo_c is defined here pending a shared
// fxInterp.h for the U255/32/255 siblings. FxManager.h (used by
// the .cpp for g_fxMan.m_fxMemPool) defines its own
// FxMemoryPool_c; Fx/FxMemoryPool.h is the canonical owner of
// that class, so do not include both until deduped.

class FxInterpInfo_c {
public:
    uint8 m_looped;     // 0x08 (bool8)
    int8 m_numKeys;     // 0x09
    int8 m_numAttribs;  // 0x0A
    uint16* m_times;    // 0x10

    FxInterpInfo_c();          // 0x43CE34 (C2 only), not reversed here
    virtual ~FxInterpInfo_c(); // 0x43CE50 (D1/D2), not reversed here
    virtual void Load(unsigned long long file) = 0; // slot 2
};
VALIDATE_SIZE(FxInterpInfo_c, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(FxInterpInfo_c, m_looped, 0x8);
VALIDATE_OFFSET(FxInterpInfo_c, m_numKeys, 0x9);
VALIDATE_OFFSET(FxInterpInfo_c, m_numAttribs, 0xA);
VALIDATE_OFFSET(FxInterpInfo_c, m_times, 0x10);
#pragma GCC diagnostic pop

class FxInterpInfoFloat_c : public FxInterpInfo_c {
public:
    float** m_keys; // 0x18

    FxInterpInfoFloat_c();           // 0x43CE58 (C1/C2)
    ~FxInterpInfoFloat_c() override; // 0x43CE50 (D1/D2), 0x43CE74 (D0)

    void Load(unsigned long long file) override; // 0x55AD7C
    // 0x43CE78: values[attrib] at `time` for every attrib.
    void GetVal(float* values, float time);
    // 0x43CFEC: integral of attrib's curve over
    // [time - delta, time] (names INFERENSI).
    float GetVal(int32 attrib, float time, float delta);
};
VALIDATE_SIZE(FxInterpInfoFloat_c, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(FxInterpInfoFloat_c, m_keys, 0x18);
#pragma GCC diagnostic pop
