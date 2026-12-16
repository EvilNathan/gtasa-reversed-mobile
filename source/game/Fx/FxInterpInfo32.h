#pragma once

#include "FxInterpInfoFloat.h" // FxInterpInfo_c base (fxInterp.h:58)

// FxInterpInfo32_c — original in Effects/fxInterp.cpp +
// Effects/fxLoad.cpp (DWARF decl Effects/fxInterp.h:165, size
// 0x20). All 7 ledger FxInterpInfo32_c symbols (ctor C1/C2,
// dtor D0/D1/D2 aliases counted separately, GetVal, Load)
// reimplemented in FxInterpInfo32.cpp from the arm64
// disassembly at 0x43D3EC..0x43D5D4 and 0x55B1D4 of the locked
// target build (libGTASA.so sha256 12527bfd...af11, verified).
// Status: reversed, NOT verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI. DWARF bool8 is
// spelled uint8 in the base header (same ABI/mangling);
// u_native is spelled unsigned long long (mangling `y`, not
// uint64/`m`).
//
// Layout (TERAMATI, DWARF): base FxInterpInfo_c (size 0x18,
// vtable: ~dtor slots 0/1, pure Load slot 2) has vptr 0x00,
// m_looped 0x08 (bool8), m_numKeys 0x09 (int8), m_numAttribs
// 0x0A (int8), m_times 0x10 (uint16*, key times stored as
// time*256). Derived adds m_keys 0x18 (int16**, DWARF
// fxInterp.h:189; m_keys[attrib][key], values stored as
// value*1000, TERAMATI: Load multiplies by 1000.0f and GetVal
// divides by 1000.0f, constant at 0x7338EC).
//
// QUIRKS preserved (TERAMATI):
// - The ctor only zeroes m_looped/m_times/m_keys;
//   m_numKeys/m_numAttribs are left uninitialised. Load relies
//   on the caller presetting m_numAttribs and the m_keys array
//   itself (INFERENSI: caller side; Load never allocates the
//   m_keys array nor sets m_numAttribs, and re-reads
//   m_looped/m_numKeys and re-fills m_times for every attrib,
//   allocating m_times only for attrib 0).
// - Load ignores every ReadLine/sscanf result; "%s" is
//   unbounded. Both m_times and m_keys[attrib] alloc sizes use
//   signed int8 m_numKeys*2 with align 2 (unlike the Float
//   sibling, whose key alloc is zero-extended *4/align 4).
//   Key values are truncated toward zero after *1000, so
//   |value| >= 32.768 wraps in the int16 store.
// - GetVal with m_numKeys <= 0 (and != 1) reads
//   m_keys[attrib][m_numKeys - 1] (negative index); looped wrap
//   truncates time/lastTime to int32. NaN time falls through
//   to the past-the-end values.
//
// CONFLICTS / DEDUPE for the coordinator: FxInterpInfo_c is
// defined in FxInterpInfoFloat.h pending a shared fxInterp.h
// for the U255/32/255/Float siblings; it is reused here, not
// redefined. FxManager.h (used by the .cpp for
// g_fxMan.m_fxMemPool) defines its own FxMemoryPool_c;
// Fx/FxMemoryPool.h is the canonical owner of that class, so
// do not include both until deduped.

class FxInterpInfo32_c : public FxInterpInfo_c {
public:
    int16** m_keys; // 0x18, values stored as value*1000

    FxInterpInfo32_c();           // 0x43D3EC (C1/C2)
    ~FxInterpInfo32_c() override; // 0x43CE50 (D1/D2), 0x43D408 (D0)

    void Load(unsigned long long file) override; // 0x55B1D4
    // 0x43D40C: values[attrib] at `time` for every attrib.
    void GetVal(float* values, float time);
};
VALIDATE_SIZE(FxInterpInfo32_c, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(FxInterpInfo32_c, m_keys, 0x18);
#pragma GCC diagnostic pop
