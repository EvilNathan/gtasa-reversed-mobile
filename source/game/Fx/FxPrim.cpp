#include "FxPrim.h"

// FxPrim_c — see FxPrim.h. Reimplemented from the arm64
// disassembly at 0x43EBD4..0x43EC18 of the locked target.
// Status: reversed, NOT yet verified on device. No external
// symbols are touched by any of the three bodies.

// 0x43EBD4 (C2 only; protected, abstract base). Nulls both
// pointers and sets m_enabled = 1; the tail padding
// 0x19..0x1F is left untouched (TERAMATI).
FxPrim_c::FxPrim_c()
    : m_bpPtr(nullptr), m_fxSysPtr(nullptr), m_enabled(1) {}

// 0x43EBF4 (D1/D2; pure virtual, D0 0x43EC0C is a `brk #1`
// trap in the original). Nulls both pointers again;
// m_enabled is NOT touched (TERAMATI).
FxPrim_c::~FxPrim_c() {
    m_bpPtr = nullptr;
    m_fxSysPtr = nullptr;
}

// 0x43EC10. Stores the raw byte, no bool normalisation
// (TERAMATI).
void FxPrim_c::Enable(uint8 enable) {
    m_enabled = enable;
}
