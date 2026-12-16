// Telemetry::SendTelemetry (0x36B950, 660 bytes) —
// FrontEnd/Telemetry.cpp:224. Reversed from the arm64
// disassembly + DWARF of the locked target; NOT verified on
// device.
//
// Body (TERAMATI): elapsed whole days since firstStartTime
// (ms) = (gettimeofday tv_sec * 1000 - firstStartTime) /
// 86400000, signed 64-bit division truncated toward zero
// (magic-multiply verified against that divisor). Averages
// of the per-day counters DailyUse / TimeInBackground over
// the first min(days + 1, 30) entries, summed and divided as
// unsigned 32-bit (w-register adds + udiv; the >= 30 path is
// the same sum over all 30 with a /30 magic). Then:
//   sprintf(strforjson, "{\"u\":%d,\"i\":%d}", avgUse, avgBg)
//   TelemetryDataSend("usage", strforjson)
//   sprintf(strforjson, "{\"and_%s_%s_%s\"}",
//           OS_SystemGetBuildinfo(0), (1), (2))
//   TelemetryDataSend("device", strforjson)
//   TelemetryDataFlush()  (tail call)
//
// Quirks preserved (TERAMATI):
// - gettimeofday(&tv, nullptr) is called TWICE back to back;
//   the first result is overwritten unread, tv_usec is never
//   used, and both return values are ignored. So "now" is
//   truncated to whole seconds before the *1000.
// - OS_SystemGetBuildinfo(0) is likewise called twice; the
//   first result is discarded, the second is the first %s.
// - Negative elapsed days (firstStartTime in the future):
//   both sums stay 0 and the code still divides by
//   (unsigned)(days + 1); for days == -1 that divisor is 0
//   and AArch64 udiv yields 0. Returning 0/0 here is the
//   same observable result without the UB.
// - The averages are unsigned but printed with %d, so a sum
//   wrapping past INT_MAX prints negative.
#include "Telemetry.h"

#include <cstdint>
#include <cstdio>
#include <sys/time.h>

// Globals from FrontEnd/Telemetry.cpp (DWARF types/lines
// TERAMATI; definitions belong to the not-yet-reversed
// Update/Save/LoadTelemetry TU, so only declared here).
extern long long firstStartTime;    // :46,  0x8BF118
extern int DailyUse[30];            // :192, 0x8D0AFC
extern int TimeInBackground[30];    // :193, 0x8D0B74
extern char strforjson[5120];       // :223, 0x8D0C00

// Not-yet-reversed externals (TERAMATI PLT/relocations).
void TelemetryDataSend(const char* key, const char* value);
void TelemetryDataFlush();
const char* OS_SystemGetBuildinfo(int index); // 0x32147C

void Telemetry::SendTelemetry() {
    timeval tv;
    gettimeofday(&tv, nullptr); // discarded (quirk)
    gettimeofday(&tv, nullptr);

    const long long days =
        (static_cast<long long>(tv.tv_sec) * 1000 - firstStartTime) /
        86400000LL;

    std::uint32_t avgUse = 0;
    std::uint32_t avgBg = 0;
    if (days >= 0) {
        const int count = days >= 30 ? 30 : static_cast<int>(days) + 1;
        std::uint32_t sumUse = 0;
        std::uint32_t sumBg = 0;
        for (int i = 0; i < count; i++) {
            sumUse += static_cast<std::uint32_t>(DailyUse[i]);
            sumBg += static_cast<std::uint32_t>(TimeInBackground[i]);
        }
        avgUse = sumUse / static_cast<std::uint32_t>(count);
        avgBg = sumBg / static_cast<std::uint32_t>(count);
    }

    std::sprintf(strforjson, "{\"u\":%d,\"i\":%d}",
                 static_cast<int>(avgUse), static_cast<int>(avgBg));
    TelemetryDataSend("usage", strforjson);

    OS_SystemGetBuildinfo(0); // discarded (quirk)
    const char* info0 = OS_SystemGetBuildinfo(0);
    const char* info1 = OS_SystemGetBuildinfo(1);
    const char* info2 = OS_SystemGetBuildinfo(2);
    std::sprintf(strforjson, "{\"and_%s_%s_%s\"}", info0, info1, info2);
    TelemetryDataSend("device", strforjson);

    TelemetryDataFlush();
}
