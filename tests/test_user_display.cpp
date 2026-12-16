// Host tests for CUserDisplay. No device. The already-reversed
// dependencies (CPlaceName ctor/Init/Process in
// Core/PlaceName.cpp, COnscreenTimer::Init/Process in
// HUD/OnscreenTimer.cpp, CCurrentVehicle ctor/Init/Process in
// Core/CurrentVehicle.cpp) are stubbed weak below, first and
// out-of-line, so the strong real definitions win if they are
// ever linked in. The stubs record call order and the `this`
// pointer, and mimic the real Init field resets, so the tests
// pin Init/Process to delegating to PlaceName, OnscnTimer,
// then CurrentVehicle — in that order, on the statics
// themselves. COnscreenTimer has no ctor in its canonical
// header (zero-initialised static), so none is stubbed.
#undef NDEBUG
#include <cstdio>
#include <cstring>

#include "../source/game/HUD/UserDisplay.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

#define WEAK __attribute__((weak))

// Call log: one char per stubbed call (lowercase = Init,
// uppercase = Process), plus the `this` seen for each call.
// Plain POD so the static ctors below can record into it
// before main() regardless of TU init order.
static char g_log[64] = {};
static const void* g_this[64] = {};
static int g_calls = 0;
static int g_placeNameCtors = 0;
static int g_currentVehicleCtors = 0;

static void Record(char tag, const void* self) {
    if (g_calls < 63) {
        g_log[g_calls] = tag;
        g_this[g_calls] = self;
        ++g_calls;
        g_log[g_calls] = '\0';
    }
}

static void ResetLog() {
    g_calls = 0;
    g_log[0] = '\0';
    std::memset(g_this, 0, sizeof(g_this));
}

// --- weak stubs: already-reversed dependencies ----------------
WEAK CPlaceName::CPlaceName() { ++g_placeNameCtors; }
WEAK void CPlaceName::Init() {
    Record('p', this);
    pNavZone = nullptr; // mimic the real Init resets
    Timer = 0;
}
WEAK void CPlaceName::Process() { Record('P', this); }

WEAK void COnscreenTimer::Init() {
    Record('o', this);
    ClockOrCountersToDisplay = 0; // mimic the real Init resets
    FreezeTimers = 0;
}
WEAK void COnscreenTimer::Process() { Record('O', this); }

WEAK CCurrentVehicle::CCurrentVehicle() { ++g_currentVehicleCtors; }
WEAK void CCurrentVehicle::Init() {
    Record('c', this);
    pCurrentVehicle = nullptr; // mimic the real Init reset
}
WEAK void CCurrentVehicle::Process() { Record('C', this); }

int main() {
    // Layout: all-static class, size 1; the three statics keep
    // their canonical sizes and do not overlap.
    CHECK(sizeof(CUserDisplay) == 0x1);
    CHECK(sizeof(CUserDisplay::PlaceName) == 0x10);
    CHECK(sizeof(CUserDisplay::OnscnTimer) == 0x154);
    CHECK(sizeof(CUserDisplay::CurrentVehicle) == 0x8);
    CHECK(&CUserDisplay::PlaceName !=
          reinterpret_cast<CPlaceName*>(&CUserDisplay::OnscnTimer));
    CHECK(&CUserDisplay::OnscnTimer !=
          reinterpret_cast<COnscreenTimer*>(
              &CUserDisplay::CurrentVehicle));

    // The statics in UserDisplay.cpp were constructed exactly
    // once before main (COnscreenTimer has no ctor to count).
    CHECK(g_placeNameCtors == 1);
    CHECK(g_currentVehicleCtors == 1);

    // Init: PlaceName, OnscnTimer, CurrentVehicle — in that
    // order, each on the static itself, and dirty state is
    // reset through the delegation.
    CUserDisplay::PlaceName.pNavZone =
        reinterpret_cast<CZone*>(0x1000);
    CUserDisplay::PlaceName.Timer = 123;
    CUserDisplay::OnscnTimer.ClockOrCountersToDisplay = 1;
    CUserDisplay::OnscnTimer.FreezeTimers = 1;
    CUserDisplay::CurrentVehicle.pCurrentVehicle =
        reinterpret_cast<CVehicle*>(0x2000);
    ResetLog();
    CUserDisplay::Init();
    CHECK(std::strcmp(g_log, "poc") == 0);
    CHECK(g_this[0] == &CUserDisplay::PlaceName);
    CHECK(g_this[1] == &CUserDisplay::OnscnTimer);
    CHECK(g_this[2] == &CUserDisplay::CurrentVehicle);
    CHECK(CUserDisplay::PlaceName.pNavZone == nullptr);
    CHECK(CUserDisplay::PlaceName.Timer == 0);
    CHECK(CUserDisplay::OnscnTimer.ClockOrCountersToDisplay == 0);
    CHECK(CUserDisplay::OnscnTimer.FreezeTimers == 0);
    CHECK(CUserDisplay::CurrentVehicle.pCurrentVehicle == nullptr);

    // Process: same three, same order, same objects; Init
    // state is left alone by Process itself.
    ResetLog();
    CUserDisplay::Process();
    CHECK(std::strcmp(g_log, "POC") == 0);
    CHECK(g_this[0] == &CUserDisplay::PlaceName);
    CHECK(g_this[1] == &CUserDisplay::OnscnTimer);
    CHECK(g_this[2] == &CUserDisplay::CurrentVehicle);

    // Init then Process back to back keeps the full sequence —
    // no call is dropped, duplicated, or reordered.
    ResetLog();
    CUserDisplay::Init();
    CUserDisplay::Process();
    CUserDisplay::Process();
    CHECK(std::strcmp(g_log, "pocPOCPOC") == 0);

    if (failures == 0)
        std::printf("test_user_display: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
