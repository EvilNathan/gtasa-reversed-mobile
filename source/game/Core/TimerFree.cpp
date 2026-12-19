// TimerFree — see TimerFree.h for scope/status. Bodies follow
// the arm64 disassembly of the locked target build function
// by function; addresses in comments are the original entry
// points. Status: reversed, NOT verified.
#include "TimerFree.h"

#include <limits>

namespace {

// arm64 fcvtzu (TERAMATI at 0x504344): NaN/negative -> 0,
// overflow saturates. A plain C++ cast would be UB there;
// the original cannot trap. Same helper shape as Timer.cpp.
uint64 DToU64(double v) {
    if (!(v > 0.0)) return 0;
    if (v >= 18446744073709551616.0)
        return std::numeric_limits<uint64>::max();
    return static_cast<uint64>(v);
}

} // namespace

// 0x50432C. Sole definition (batch32 dedupe dropped the
// byte-identical copy in Timer.cpp; ledger attribution here).
uint64 GetOSWPerformanceTime() {
    return DToU64(OS_TimeAccurate() * 1000000.0);
}

// 0x504350. RsTimer is uint32 (DWARF RwUInt32); the widening
// to the uint64 return zero-extends, as `mov w0, w0` does.
uint64 GetMillisecondTime() { return RsTimer(); }

// 0x504368: bare ret (see header).
void SetupPerformanceCounters() {}
