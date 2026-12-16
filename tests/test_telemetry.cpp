// Host tests for Telemetry::SendTelemetry
// (source/game/HUD/Telemetry.cpp, 0x36B950).
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 -Isource
//       tests/test_telemetry.cpp source/game/HUD/Telemetry.cpp
//       -o /tmp/test_telemetry
// No reversed symbols are called, so there are no weak
// stubs; the not-yet-reversed externals
// (TelemetryDataSend/Flush, OS_SystemGetBuildinfo) and the
// Telemetry.cpp globals are strong. No libc/std/new/delete/
// vtable/typeinfo stubs (gettimeofday is the real one: cases
// set firstStartTime relative to the real clock, half a day
// inside each day bucket so the boundary cannot race), and
// no vptr assertions.
#undef NDEBUG
#include "../source/game/HUD/Telemetry.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <sys/time.h>

// ---- strong definitions of the not-yet-reversed externals ----------------
long long firstStartTime = 0;
int DailyUse[30] = {};
int TimeInBackground[30] = {};
char strforjson[5120] = {};

static std::string log_;
void TelemetryDataSend(const char* key, const char* value) {
    log_ += "send:";
    log_ += key;
    log_ += "=";
    log_ += value;
    log_ += ";";
}
void TelemetryDataFlush() { log_ += "flush;"; }
const char* OS_SystemGetBuildinfo(int index) {
    char buf[16];
    std::snprintf(buf, sizeof(buf), "info%d;", index);
    log_ += buf;
    return index == 0 ? "AAA" : index == 1 ? "BBB" : "CCC";
}

static int failures = 0;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)

// Put "now" `days` whole days (plus half a day) after
// firstStartTime; negative days puts firstStartTime ahead.
static void SetDays(long long days) {
    timeval tv;
    gettimeofday(&tv, nullptr);
    const long long nowMs = static_cast<long long>(tv.tv_sec) * 1000;
    // Elapsed = days*86400000 +/- half a day (sign of days),
    // so truncation toward zero lands on `days` either way.
    firstStartTime = nowMs - days * 86400000LL -
                     (days >= 0 ? 43200000LL : -43200000LL);
}

static void Reset() {
    std::memset(DailyUse, 0, sizeof(DailyUse));
    std::memset(TimeInBackground, 0, sizeof(TimeInBackground));
    std::memset(strforjson, 0, sizeof(strforjson));
    log_.clear();
}

static void ExpectUsage(const char* usageJson) {
    const std::string want = std::string("send:usage=") + usageJson +
        ";info0;info0;info1;info2;"
        "send:device={\"and_AAA_BBB_CCC\"};flush;";
    if (log_ != want)
        std::printf("  log got:  %s\n  log want: %s\n", log_.c_str(),
                    want.c_str());
    CHECK(log_ == want);
    CHECK(std::strcmp(strforjson, "{\"and_AAA_BBB_CCC\"}") == 0);
}

int main() {
    // days == 0: only entry 0 counts.
    Reset();
    DailyUse[0] = 10;
    DailyUse[1] = 999;
    TimeInBackground[0] = 4;
    TimeInBackground[1] = 999;
    SetDays(0);
    Telemetry::SendTelemetry();
    ExpectUsage("{\"u\":10,\"i\":4}");

    // days == 2: average of the first 3 entries.
    Reset();
    DailyUse[0] = 3; DailyUse[1] = 6; DailyUse[2] = 9; DailyUse[3] = 100;
    TimeInBackground[0] = 30; TimeInBackground[1] = 60;
    TimeInBackground[2] = 90; TimeInBackground[3] = 100;
    SetDays(2);
    Telemetry::SendTelemetry();
    ExpectUsage("{\"u\":6,\"i\":60}");

    // Unsigned truncation: sum 10 over 3 days -> 3.
    Reset();
    DailyUse[0] = 10;
    SetDays(2);
    Telemetry::SendTelemetry();
    ExpectUsage("{\"u\":3,\"i\":0}");

    // days == 29 and days >= 30: all 30 entries, /30 (cap).
    for (long long days : {29LL, 30LL, 100LL}) {
        Reset();
        for (int i = 0; i < 30; i++) {
            DailyUse[i] = 30;
            TimeInBackground[i] = i; // sum 435, /30 = 14
        }
        SetDays(days);
        Telemetry::SendTelemetry();
        ExpectUsage("{\"u\":30,\"i\":14}");
    }

    // Negative days (firstStartTime in the future): sums stay
    // 0; days == -1 is the original's udiv-by-zero case.
    for (long long days : {-1LL, -2LL}) {
        Reset();
        DailyUse[0] = 10;
        TimeInBackground[0] = 10;
        SetDays(days);
        Telemetry::SendTelemetry();
        ExpectUsage("{\"u\":0,\"i\":0}");
    }

    // Unsigned sum printed with %d: -1 wraps to 0xFFFFFFFF.
    Reset();
    DailyUse[0] = -1;
    TimeInBackground[0] = -2;
    SetDays(0);
    Telemetry::SendTelemetry();
    ExpectUsage("{\"u\":-1,\"i\":-2}");

    if (failures == 0) std::printf("test_telemetry: all checks passed\n");
    return failures != 0;
}
