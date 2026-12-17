// Host tests for RwTexDbRuntime (batexdb_runtime.cpp free
// functions). No device, no game process. The platform /
// loading-screen externals get strong recording fakes with
// the original mangled names (standard stub pattern);
// everything else is the real RwTexDbRuntime.cpp. The
// CheckForPump timeline is a single sequence because
// lastPump is a function-local static seeded on first call.
#include <cstdio>

#include "../source/game/Renderer/RwTexDbRuntime.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- recording fakes: OS_TimeMS / pump / loading flags -----------
static uint32 g_now = 0;
static int g_timeCalls = 0, g_pumpCalls = 0, g_displayCalls = 0;

uint32 OS_TimeMS() {
    ++g_timeCalls;
    return g_now;
}
void Pump_SwapBuffers() { ++g_pumpCalls; }
bool bLoadingScene = false;
volatile bool CLoadingScreen::m_bActive = false;
void CLoadingScreen::DisplayPCScreen() { ++g_displayCalls; }

int main() {
    // Empty thread hooks: callable, no observable effect.
    StartTexdbThread();
    StopTexdbThread();

    // Fixed answers, no device probe (quirks).
    CHECK(IsLowSpecDevice() == false);
    CHECK(GetMaxStorage() == 0x2D00000);
    CHECK(GetMaxStorage() == 45 * 1024 * 1024);

    // First call seeds lastPump = 1000 and reads now = 1000,
    // so it cannot pump even with bLoadingScene set.
    bLoadingScene = true;
    g_now = 1000;
    CheckForPump();
    CHECK(g_timeCalls == 2); // seed + now
    CHECK(g_pumpCalls == 0 && g_displayCalls == 0);

    // 33 ms elapsed: still throttled. Exactly 34: pumps.
    g_now = 1033;
    CheckForPump();
    CHECK(g_pumpCalls == 0);
    g_now = 1034;
    CheckForPump();
    CHECK(g_pumpCalls == 1 && g_displayCalls == 0);

    // Loading screen wins over bLoadingScene at 34 ms.
    CLoadingScreen::m_bActive = true;
    g_now = 1067;
    CheckForPump();
    CHECK(g_displayCalls == 0);
    g_now = 1068;
    CheckForPump();
    CHECK(g_displayCalls == 1 && g_pumpCalls == 1);

    // Neither flag: nothing pumps, but lastPump still
    // advances to 1102 (proved by the 33 ms no-pump after).
    CLoadingScreen::m_bActive = false;
    bLoadingScene = false;
    g_now = 1102;
    CheckForPump();
    CHECK(g_pumpCalls == 1 && g_displayCalls == 1);
    bLoadingScene = true;
    g_now = 1135;
    CheckForPump();
    CHECK(g_pumpCalls == 1);
    g_now = 1136;
    CheckForPump();
    CHECK(g_pumpCalls == 2);

    // Unsigned wrap: lastPump near 2^32, now just past it.
    g_now = 0xFFFFFFF0u;
    CheckForPump();
    CHECK(g_pumpCalls == 3);
    g_now = 0x00000011u; // 33 ms across the wrap
    CheckForPump();
    CHECK(g_pumpCalls == 3);
    g_now = 0x00000012u; // 34 ms across the wrap
    CheckForPump();
    CHECK(g_pumpCalls == 4 && g_displayCalls == 1);

    if (failures) {
        std::printf("test_rw_tex_db_runtime: %d failure(s)\n",
                    failures);
        return 1;
    }
    std::printf("test_rw_tex_db_runtime: all pass\n");
    return 0;
}
