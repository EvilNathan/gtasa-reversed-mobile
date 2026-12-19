// Host tests for CClock + CTimer. No device, no game process.
// OS_TimeAccurate and CStats::IncrementStat are external in the
// original; stubs here drive/record them.
#include <cmath>
#include <cstdio>

#include "../source/game/Core/Clock.h"
#include "../source/game/Core/Timer.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static bool Near(float a, float b) { return std::fabs(a - b) < 1e-6f; }

// Storage defined by Renderer/SpecialFX.cpp in the full library
// (batch33 dedupe removed the Timer.cpp copy). This test does
// not pull SpecialFX.cpp.o -- the weak stub in
// collision_stubs.cpp would otherwise satisfy the reference
// with a function in .text -- so it provides the byte itself.
uint8 CSpecialFX::bSnapShotActive = 0;

static double g_fakeSeconds = 100.0;
double OS_TimeAccurate() { return g_fakeSeconds; }

static int g_statCalls = 0;
static uint16 g_lastStat = 0;
static float g_lastStatValue = 0.0f;
void CStats::IncrementStat(uint16 stat, float value) {
    ++g_statCalls;
    g_lastStat = stat;
    g_lastStatValue = value;
}

int main() {
    // CTimer::Initialise + cycles helpers.
    g_fakeSeconds = 100.0;
    CTimer::ms_fTimeStepNonClipped = 7.0f;
    CTimer::Initialise();
    CHECK(CTimer::m_snTimeInMilliseconds == 0);
    CHECK(CTimer::m_snTimeInMillisecondsNonClipped == 1);
    CHECK(CTimer::m_snTimeInMillisecondsPauseMode == 1);
    CHECK(CTimer::ms_fTimeScale == 1.0f && CTimer::ms_fTimeStep == 1.0f);
    CHECK(CTimer::ms_fSlowMotionScale == -1.0f);
    CHECK(CTimer::ms_fTimeStepNonClipped == 7.0f);  // quirk: not reset
    CHECK(CTimer::GetCyclesPerMillisecond() == 1000);
    CHECK(CTimer::GetCyclesPerFrame() == 20000);
    CHECK(timerDef.timerFunction == &GetOSWPerformanceTime);
    g_fakeSeconds = 100.25;
    CHECK(CTimer::GetCurrentTimeInCycles() == 250000);

    // CTimer::Update: 20 ms elapsed at scale 1.
    g_fakeSeconds = 100.02;
    CTimer::Update();
    CHECK(CTimer::m_snTimeInMilliseconds == 20);
    CHECK(CTimer::m_snTimeInMillisecondsNonClipped == 21);
    CHECK(CTimer::m_snTimeInMillisecondsPauseMode == 21);
    CHECK(Near(CTimer::ms_fTimeStepNonClipped, 1.0f));
    CHECK(Near(CTimer::ms_fTimeStep, 1.0f));
    CHECK(CTimer::m_FrameCounter == 1);
    CHECK(Near(CTimer::game_FPS, 1000.0f));  // diff vs prev (1-0) on frame 1

    // Paused: game time frozen, PauseMode advances, step floored.
    CTimer::StartUserPause();
    g_fakeSeconds = 100.05;
    CTimer::Update();
    CHECK(CTimer::m_snTimeInMilliseconds == 20);
    CHECK(CTimer::m_snTimeInMillisecondsNonClipped == 21);
    CHECK(CTimer::m_snTimeInMillisecondsPauseMode == 51);
    CHECK(Near(CTimer::ms_fTimeStepNonClipped, 0.0f));  // no floor paused
    CHECK(Near(CTimer::ms_fTimeStep, 1e-5f));           // clamp floor
    CTimer::EndUserPause();

    // Slow motion scale + GetIsSlowMotionActive reads the scale.
    CHECK(!CTimer::GetIsSlowMotionActive());
    CTimer::ms_fTimeScale = 0.5f;
    CHECK(CTimer::GetIsSlowMotionActive());
    g_fakeSeconds = 100.09;  // 40 ms real -> 20 ms game
    CTimer::Update();
    CHECK(CTimer::m_snTimeInMilliseconds == 40);
    CTimer::ms_fTimeScale = 1.0f;

    // Delta cap 300 ms; step clamp ceiling 3.
    g_fakeSeconds = 101.09;
    CTimer::Update();
    CHECK(CTimer::m_snTimeInMilliseconds == 340);
    CHECK(Near(CTimer::ms_fTimeStep, 3.0f));

    // Minimum step floor 0.01 when running and not snapshot.
    g_fakeSeconds = 101.0901;  // 0.1 ms
    CTimer::Update();
    CHECK(Near(CTimer::ms_fTimeStepNonClipped, 0.01f));
    CSpecialFX::bSnapShotActive = 1;
    g_fakeSeconds = 101.0902;
    CTimer::Update();
    CHECK(CTimer::ms_fTimeStepNonClipped < 0.01f);
    CSpecialFX::bSnapShotActive = 0;

    // UpdateVariables: direct elapsed-cycles path, no frame counter.
    {
        const uint32 frames = CTimer::m_FrameCounter;
        const uint32 before = CTimer::m_snTimeInMilliseconds;
        CTimer::UpdateVariables(20000.0f);  // 20 ms at 1000 cycles/ms
        CHECK(CTimer::m_snTimeInMilliseconds == before + 20);
        CHECK(CTimer::m_FrameCounter == frames);
    }

    // Suspend/Resume: suspended span excluded from next Update.
    g_fakeSeconds = 102.0;
    CTimer::Update();
    const uint32 t0 = CTimer::m_snTimeInMilliseconds;
    CTimer::Suspend();
    CTimer::Suspend();  // nested: must not recapture
    g_fakeSeconds = 110.0;
    CTimer::Resume();   // still suspended (depth 1)
    g_fakeSeconds = 120.0;
    CTimer::Resume();   // folds 18 s into oldTimerValue
    g_fakeSeconds = 120.02;
    CTimer::Update();
    CHECK(CTimer::m_snTimeInMilliseconds == t0 + 20);

    // Stop collapses the previous-time chain; Shutdown stops running
    // (Suspend then becomes a no-op, proven by a clean Resume cycle
    // after the next Update re-arms gTimerRunning).
    CTimer::Stop();
    CHECK(CTimer::m_snPreviousTimeInMilliseconds ==
          CTimer::m_snTimeInMilliseconds);
    CHECK(CTimer::m_snPPPPreviousTimeInMilliseconds ==
          CTimer::m_snTimeInMilliseconds);
    CTimer::Shutdown();
    CTimer::Suspend();  // not running: no capture
    CTimer::Resume();

    // Update with no timer function is a no-op.
    timerDef.timerFunction = nullptr;
    const uint32 frames2 = CTimer::m_FrameCounter;
    CTimer::Update();
    CHECK(CTimer::m_FrameCounter == frames2);
    timerDef.timerFunction = &GetOSWPerformanceTime;

    // CClock::Initialise: 12:00, day/month 1, CurrentDay 4.
    CTimer::m_snTimeInMilliseconds = 5000;
    CClock::Initialise(1000);
    CHECK(CClock::ms_nGameClockHours == 12 &&
          CClock::ms_nGameClockMinutes == 0 &&
          CClock::ms_nGameClockDays == 1 &&
          CClock::ms_nGameClockMonths == 1 && CClock::CurrentDay == 4);
    CHECK(CClock::ms_nLastClockTick == 5000);
    CHECK(CClock::daysInMonth[1] == 29);  // February, always leap

    // Update: not due yet -> only seconds recomputed.
    CTimer::m_snTimeInMilliseconds = 5500;
    CClock::Update();
    CHECK(CClock::ms_nGameClockMinutes == 0);
    CHECK(CClock::ms_nGameClockSeconds == 30);
    // Due (strictly greater): one minute, tick advances by perMinute.
    CTimer::m_snTimeInMilliseconds = 6001;
    CClock::Update();
    CHECK(CClock::ms_nGameClockMinutes == 1);
    CHECK(CClock::ms_nLastClockTick == 6000);
    CHECK(CClock::ms_nGameClockSeconds == 0);

    // Midnight rollover + stat + CurrentDay wrap 7 -> 1.
    CClock::SetGameClock(23, 59, 0);
    CClock::CurrentDay = 7;
    CClock::ms_nGameClockDays = 15;
    g_statCalls = 0;
    CTimer::m_snTimeInMilliseconds += 1001;
    CClock::Update();
    CHECK(CClock::ms_nGameClockHours == 0 &&
          CClock::ms_nGameClockMinutes == 0);
    CHECK(CClock::ms_nGameClockDays == 16 && CClock::CurrentDay == 1);
    CHECK(g_statCalls == 1 && g_lastStat == 134 &&
          g_lastStatValue == 1.0f);

    // Month rollover quirk: Update wraps at days >= daysInMonth,
    // so Jan 31 is skipped (30 -> Feb 1).
    CClock::SetGameClock(23, 59, 0);
    CClock::ms_nGameClockMonths = 1;
    CClock::ms_nGameClockDays = 30;
    CTimer::m_snTimeInMilliseconds += 1001;
    CClock::Update();
    CHECK(CClock::ms_nGameClockMonths == 2 &&
          CClock::ms_nGameClockDays == 1);

    // Cheat gates: 0x12 forces a minute every Update; 0x3F freezes.
    CCheat::m_aCheatsActive[0x12] = 1;
    const uint8 minBefore = CClock::ms_nGameClockMinutes;
    CClock::Update();
    CHECK(CClock::ms_nGameClockMinutes == minBefore + 1);
    CCheat::m_aCheatsActive[0x3F] = 1;
    CClock::Update();
    CHECK(CClock::ms_nGameClockMinutes == minBefore + 1);
    CCheat::m_aCheatsActive[0x12] = 0;
    CCheat::m_aCheatsActive[0x3F] = 0;

    // SetGameClock normalisation + day argument.
    CClock::ms_nGameClockDays = 10;
    CClock::SetGameClock(25, 90, 3);
    CHECK(CClock::ms_nGameClockHours == 2 &&
          CClock::ms_nGameClockMinutes == 30);
    CHECK(CClock::ms_nGameClockDays == 12);  // +1 day arg, +1 rollover
    CHECK(CClock::CurrentDay == 3);
    // Fixed-31 day limit in SetGameClock (not daysInMonth):
    CClock::ms_nGameClockMonths = 2;
    CClock::ms_nGameClockDays = 30;
    CClock::SetGameClock(24, 0, 0);  // days 31, not > 31: stays Feb 31
    CHECK(CClock::ms_nGameClockMonths == 2 &&
          CClock::ms_nGameClockDays == 31);
    // Hours >= 47: q = (hours - 24) / 24 extra days
    // (csel hi at 0x4C1E68), so 50 -> 2 next-next day.
    CClock::SetGameClock(50, 0, 0);
    CHECK(CClock::ms_nGameClockHours == 2);

    // NormaliseGameClock from raw globals incl. seconds.
    CClock::ms_nGameClockMonths = 12;
    CClock::ms_nGameClockDays = 31;
    CClock::ms_nGameClockHours = 23;
    CClock::ms_nGameClockMinutes = 59;
    CClock::ms_nGameClockSeconds = 125;
    CClock::NormaliseGameClock();
    CHECK(CClock::ms_nGameClockSeconds == 5);
    CHECK(CClock::ms_nGameClockMinutes == 1);
    CHECK(CClock::ms_nGameClockHours == 0);
    CHECK(CClock::ms_nGameClockDays == 1 &&
          CClock::ms_nGameClockMonths == 1);  // Dec -> Jan wrap

    // MinutesUntil / IsTimeInRange.
    CClock::SetGameClock(22, 30, 0);
    CHECK(CClock::GetGameClockMinutesUntil(23, 0) == 30);
    CHECK(CClock::GetGameClockMinutesUntil(1, 0) == 150);
    CHECK(CClock::GetGameClockMinutesUntil(22, 30) == 0);
    CHECK(CClock::GetIsTimeInRange(22, 6));    // wraps midnight
    CHECK(!CClock::GetIsTimeInRange(6, 22));
    CHECK(!CClock::GetIsTimeInRange(22, 22));  // empty range

    // Store/Restore (CurrentDay not stored, flag not cleared).
    CClock::SetGameClock(8, 15, 0);
    CClock::ms_nGameClockSeconds = 42;
    CClock::StoreClock();
    CHECK(CClock::bClockHasBeenStored == 1);
    CClock::SetGameClock(9, 45, 0);
    CClock::RestoreClock();
    CHECK(CClock::ms_nGameClockHours == 8 &&
          CClock::ms_nGameClockMinutes == 15 &&
          CClock::ms_nGameClockSeconds == 42);
    CHECK(CClock::bClockHasBeenStored == 1);

    // OffsetClockByADay both directions across month/year bounds.
    CClock::ms_nGameClockMonths = 1;
    CClock::ms_nGameClockDays = 31;
    CClock::CurrentDay = 7;
    CClock::OffsetClockByADay(1);
    CHECK(CClock::ms_nGameClockMonths == 2 &&
          CClock::ms_nGameClockDays == 1 && CClock::CurrentDay == 1);
    CClock::OffsetClockByADay(0);  // back to Jan 31, CurrentDay 7
    CHECK(CClock::ms_nGameClockMonths == 1 &&
          CClock::ms_nGameClockDays == 31 && CClock::CurrentDay == 7);
    CClock::ms_nGameClockMonths = 1;
    CClock::ms_nGameClockDays = 1;
    CClock::OffsetClockByADay(0);  // Dec 31 previous year
    CHECK(CClock::ms_nGameClockMonths == 12 &&
          CClock::ms_nGameClockDays == 31);
    // February has 29 days here, and Offset uses > (29 reachable).
    CClock::ms_nGameClockMonths = 2;
    CClock::ms_nGameClockDays = 28;
    CClock::OffsetClockByADay(1);
    CHECK(CClock::ms_nGameClockDays == 29 &&
          CClock::ms_nGameClockMonths == 2);

    if (failures == 0) {
        std::printf("all clock/timer tests passed\n");
        return 0;
    }
    std::printf("%d check(s) failed\n", failures);
    return 1;
}
