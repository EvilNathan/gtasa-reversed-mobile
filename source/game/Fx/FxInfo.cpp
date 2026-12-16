#include "FxInfo.h"

// FxInfo_c — see FxInfo.h. Reimplemented from the arm64
// disassembly at 0x439BA0..0x439BA8 of the locked target.
// Status: reversed, NOT verified on device. No external
// symbols are touched.

// 0x439BA0 (D1/D2; pure virtual, D0 0x439BA4 is a `brk #1`
// trap in the original). Bare `ret`: touches nothing, pool
// memory is not freed (TERAMATI).
FxInfo_c::~FxInfo_c() {}
