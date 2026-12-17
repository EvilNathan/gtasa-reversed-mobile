// Host tests for the Core/Timer.cpp free functions
// (TimerFree, reversed, not device-verified). Weak stubs for
// the external functions (OS_TimeAccurate, already-reversed
// RsTimer); no libc/libm/std::/new/delete/vtable/typeinfo
// stubs.

#undef NDEBUG
#include "../source/game/Core/TimerFree.h"

#include <cmath>
#include <cstdio>
#include <limits>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- weak stubs: externals ----
static double ctlSeconds;
static int32 ctlOsCalls;
__attribute__((weak)) double stubOsTimeAccurate()
    asm("_Z15OS_TimeAccuratev");
__attribute__((weak)) double stubOsTimeAccurate() {
    ctlOsCalls++;
    return ctlSeconds;
}

static uint32 ctlRsTimer;
static int32 ctlRsCalls;
__attribute__((weak)) uint32 stubRsTimer() asm("_Z7RsTimerv");
__attribute__((weak)) uint32 stubRsTimer() {
    ctlRsCalls++;
    return ctlRsTimer;
}

int main() {
    // GetOSWPerformanceTime: seconds * 1e6, truncated
    // (fcvtzu), one OS_TimeAccurate call per invocation.
    ctlOsCalls = 0;
    ctlSeconds = 0.0;
    CHECK(GetOSWPerformanceTime() == 0);
    ctlSeconds = 1.5;
    CHECK(GetOSWPerformanceTime() == 1500000);
    ctlSeconds = 100.25;
    CHECK(GetOSWPerformanceTime() == 100250000);
    ctlSeconds = 0.0000015; // 1.5 us truncates to 1
    CHECK(GetOSWPerformanceTime() == 1);
    ctlSeconds = 0.0000009; // 0.9 us truncates to 0
    CHECK(GetOSWPerformanceTime() == 0);
    CHECK(ctlOsCalls == 5);

    // fcvtzu edges: negative/NaN -> 0, overflow saturates.
    ctlSeconds = -1.5;
    CHECK(GetOSWPerformanceTime() == 0);
    ctlSeconds = std::nan("");
    CHECK(GetOSWPerformanceTime() == 0);
    ctlSeconds = std::numeric_limits<double>::infinity();
    CHECK(GetOSWPerformanceTime() ==
          std::numeric_limits<uint64>::max());
    ctlSeconds = 1e20; // 1e26 us, past 2^64
    CHECK(GetOSWPerformanceTime() ==
          std::numeric_limits<uint64>::max());
    // Largest whole second count still below saturation:
    // 1.8e13 s -> 1.8e19 us < 2^64 (~1.8446744e19).
    ctlSeconds = 1.8e13;
    CHECK(GetOSWPerformanceTime() == 18000000000000000000ull);

    // GetMillisecondTime: RsTimer zero-extended, unscaled.
    ctlRsCalls = 0;
    ctlRsTimer = 0;
    CHECK(GetMillisecondTime() == 0);
    ctlRsTimer = 123456;
    CHECK(GetMillisecondTime() == 123456);
    ctlRsTimer = 0xFFFFFFFFu;
    CHECK(GetMillisecondTime() == 4294967295ull);
    // High half is zero, not sign- or garbage-extended.
    CHECK((GetMillisecondTime() >> 32) == 0);
    CHECK(ctlRsCalls == 4);

    // SetupPerformanceCounters: callable no-op, touches
    // neither clock.
    const int32 osCalls = ctlOsCalls;
    const int32 rsCalls = ctlRsCalls;
    SetupPerformanceCounters();
    SetupPerformanceCounters();
    CHECK(ctlOsCalls == osCalls);
    CHECK(ctlRsCalls == rsCalls);

    if (failures == 0)
        std::printf("test_timer_free: all checks passed\n");
    return failures ? 1 : 0;
}
