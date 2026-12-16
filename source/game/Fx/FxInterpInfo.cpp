#include "FxInterpInfo.h"

// FxInterpInfo_c — see FxInterpInfo.h. Reimplemented from
// the arm64 disassembly at 0x43CE34..0x43CE58 of the locked
// target. Status: reversed, NOT verified on device. No
// external symbols are touched by either body. Defining
// the dtor here (the key function) also emits the vtable
// naturally; its D0 is the abstract-class `brk #1` trap of
// the original (0x43CE54), not operator delete.

// 0x43CE34 (C2 only; abstract base, no C1). Zeroes only
// m_looped/m_times; m_numKeys/m_numAttribs and the padding
// are left uninitialised (TERAMATI).
FxInterpInfo_c::FxInterpInfo_c() : m_looped(0), m_times(nullptr) {}

// 0x43CE50 (D1/D2): empty; m_times is pool memory and is
// not freed (TERAMATI).
FxInterpInfo_c::~FxInterpInfo_c() {}
