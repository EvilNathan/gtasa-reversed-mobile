// Host tests for CLoadMonitor (reversed, NOT verified on device).
// Externals stubbed here; stubs for symbols already reversed in
// other repo files (CTimer, Core/Timer.cpp) are weak (attribute in
// front of the out-of-line definition), the rest (FindPlayerPed,
// not yet reversed) are strong test doubles.
#include "../source/game/Core/LoadMonitor.h"
#include "../source/game/Core/Timer.h"
#include "../source/game/Peds/Ped.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <new>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- stubs ----
static uint32 stubCycles = 0;
static uint32 stubCyclesPerMs = 1000;
static int stubCyclesPerMsCalls = 0;
static CPed* stubPed = nullptr;
static int stubFindPedCalls = 0;
static int32 stubFindPedArg = 0;

__attribute__((weak)) uint32 CTimer::m_snTimeInMilliseconds = 0;
__attribute__((weak)) uint32 CTimer::GetCurrentTimeInCycles() {
    return stubCycles;
}
__attribute__((weak)) uint32 CTimer::GetCyclesPerMillisecond() {
    ++stubCyclesPerMsCalls;
    return stubCyclesPerMs;
}
CPed* FindPlayerPed(int32 player) {
    ++stubFindPedCalls;
    stubFindPedArg = player;
    return stubPed;
}

// Fake ped/vehicle: raw storage, fields poked by offset
// (m_vecMoveSpeed +0x68, bInVehicle byte +0x585, m_pMyVehicle
// +0x708; offsets TERAMATI, see LoadMonitor.cpp).
struct FakePhysical {
    alignas(16) char bytes[0x800];
    void SetSpeed(float x, float y, float z) {
        std::memset(bytes, 0, sizeof(bytes));
        float speed[3] = {x, y, z};
        std::memcpy(bytes + 0x68, speed, sizeof(speed));
    }
    void SetInVehicle(bool inVehicle, void* vehicle) {
        bytes[0x585] = inVehicle ? 1 : 0;
        std::memcpy(bytes + 0x708, &vehicle, sizeof(vehicle));
    }
    CPed* AsPed() { return reinterpret_cast<CPed*>(bytes); }
};

static void FreshMonitor(CLoadMonitor& m, uint32 lastTime) {
    std::memset(static_cast<void*>(&m), 0, sizeof(m));
    CTimer::m_snTimeInMilliseconds = lastTime;
    new (&m) CLoadMonitor();
    stubPed = nullptr;
}

int main() {
    // Ctor: exact partial init over poisoned storage. Untouched
    // fields keep the poison (they rely on static zero-fill).
    {
        alignas(16) char storage[sizeof(CLoadMonitor)];
        std::memset(storage, 0xFF, sizeof(storage));
        CTimer::m_snTimeInMilliseconds = 123456;
        CLoadMonitor* m = new (storage) CLoadMonitor();
        CHECK(m->m_bInFrame == 0);
        CHECK(m->m_bUseLoadMonitor == 1);
        CHECK(m->m_DisplayType == eNone);
        CHECK(m->m_VarConsoleDisplayType == 0);
        CHECK(m->m_eProcLevel == eProcLevelOk);
        CHECK(m->m_bEnableAmbientCrime == true);
        CHECK(m->m_LastTime == 123456);
        CHECK(m->m_NumFramesThisSec == 0 && m->m_FPS == 0);
        for (int i = 0; i < eNumLoadTypes; i++) {
            CHECK(m->m_iMaxCycles[i] == 0);
            CHECK(m->m_fAveragedCyclesThisSecond[i] == 0.0f);
            for (int j = 0; j < 8; j++)
                CHECK(m->m_iCyclesHistory[i][j] == 0);
        }
        CHECK(m->m_fPeakLevels[0] == 15.0f);
        CHECK(m->m_fPeakLevels[1] == 20.0f);
        CHECK(m->m_fPeakLevels[2] == 10.0f);
        CHECK(m->m_fPeakLevels[3] == 50.0f);
        // Not written by the ctor (TERAMATI):
        CHECK(m->m_bForceProcLevel == 0xFFFFFFFFu);
        CHECK(m->m_eProcLevelToForce ==
              static_cast<EProcessingLevel>(-1));
        CHECK(m->m_iStartTimes[0] == 0xFFFFFFFFu);
        CHECK(m->m_iCyclesThisFrame[3] == 0xFFFFFFFFu);
        uint32 bits;
        std::memcpy(&bits, &m->m_fSmoothedValues[0], 4);
        CHECK(bits == 0xFFFFFFFFu);
        std::memcpy(&bits, &m->m_fNormalizedPeakRangeValues[3], 4);
        CHECK(bits == 0xFFFFFFFFu);
        CHECK(m->m_GraphPoints[3][99] == 0xFF);
        CHECK(m->m_iCurrentGraphIndex == -1);
        m->~CLoadMonitor();
    }

    // Inline accessors (INFERENSI bodies).
    {
        CLoadMonitor m;
        FreshMonitor(m, 0);
        CHECK(m.GetInUse());
        m.SetInUse(false);
        CHECK(!m.GetInUse() && m.m_bUseLoadMonitor == 0);
        m.SetInUse(true);
        CHECK(m.GetInUse() && m.m_bUseLoadMonitor == 1);
        CHECK(!m.IsForcingProcLevel());
        m.ForceProcLevel(eProcLevelHigh);
        CHECK(m.IsForcingProcLevel());
        CHECK(m.m_eProcLevelToForce == eProcLevelHigh);
        CHECK(m.GetProcLevel() == eProcLevelOk); // not applied yet
        m.StopForcingProcLevel();
        CHECK(!m.IsForcingProcLevel());
        CHECK(m.IsAmbientCrimeEnabled());
        m.DisableAmbientCrime();
        CHECK(!m.IsAmbientCrimeEnabled());
        m.EnableAmbientCrime();
        CHECK(m.IsAmbientCrimeEnabled());
        m.SetTimeForThisFrame(eNumStreamingRequests, 42);
        CHECK(m.m_iCyclesThisFrame[2] == 42);
    }

    // BeginFrame zeroes the cycle slots and sets m_bInFrame even
    // when the monitor is not in use; Start/EndTimer accumulate
    // with uint32 wrap.
    {
        CLoadMonitor m;
        FreshMonitor(m, 0);
        m.SetInUse(false);
        for (int i = 0; i < 4; i++)
            m.m_iCyclesThisFrame[i] = 99;
        m.BeginFrame();
        CHECK(m.m_bInFrame == 1);
        for (int i = 0; i < 4; i++)
            CHECK(m.m_iCyclesThisFrame[i] == 0);
        stubCycles = 1000;
        m.StartTimer(ePedAI);
        CHECK(m.m_iStartTimes[0] == 1000);
        stubCycles = 1750;
        m.EndTimer(ePedAI);
        CHECK(m.m_iCyclesThisFrame[0] == 750);
        stubCycles = 2000;
        m.StartTimer(ePedAI);
        stubCycles = 2600;
        m.EndTimer(ePedAI);
        CHECK(m.m_iCyclesThisFrame[0] == 1350); // accumulates
        stubCycles = 0xFFFFFFF0u;
        m.StartTimer(eCollision);
        stubCycles = 0x10;
        m.EndTimer(eCollision);
        CHECK(m.m_iCyclesThisFrame[1] == 0x20); // wraps
    }

    // Render is a no-op.
    {
        CLoadMonitor m;
        std::memset(static_cast<void*>(&m), 0xA5, sizeof(m));
        m.Render();
        const unsigned char* p =
            reinterpret_cast<const unsigned char*>(&m);
        bool unchanged = true;
        for (std::size_t i = 0; i < sizeof(m); i++)
            unchanged &= p[i] == 0xA5;
        CHECK(unchanged);
    }

    // EndFrame move-speed slot: null ped leaves it, ped speed is
    // |(v*50)| truncated, vehicle speed only when bInVehicle and
    // m_pMyVehicle non-null.
    {
        CLoadMonitor m;
        FreshMonitor(m, 1000);
        CTimer::m_snTimeInMilliseconds = 1016; // mid-second
        m.m_iCyclesThisFrame[3] = 777;
        stubPed = nullptr;
        stubFindPedCalls = 0;
        m.EndFrame();
        CHECK(stubFindPedCalls == 1 && stubFindPedArg == -1);
        CHECK(m.m_iCyclesThisFrame[3] == 777);

        FakePhysical ped, vehicle;
        ped.SetSpeed(0.06f, 0.08f, 0.0f); // *50 = (3,4,0) -> 5
        vehicle.SetSpeed(0.0f, 0.0f, 0.2f); // *50 = 10
        ped.SetInVehicle(false, vehicle.bytes);
        stubPed = ped.AsPed();
        m.EndFrame();
        CHECK(m.m_iCyclesThisFrame[3] == 5); // flag clear: ped
        ped.SetInVehicle(true, nullptr);
        m.EndFrame();
        CHECK(m.m_iCyclesThisFrame[3] == 5); // no vehicle: ped
        ped.SetInVehicle(true, vehicle.bytes);
        m.EndFrame();
        CHECK(m.m_iCyclesThisFrame[3] == 10); // vehicle
        ped.SetSpeed(0.019f, 0.0f, 0.0f); // *50 = 0.95 -> trunc 0
        ped.SetInVehicle(false, nullptr);
        m.EndFrame();
        CHECK(m.m_iCyclesThisFrame[3] == 0);
        stubPed = nullptr;
    }

    // Mid-second EndFrame: maxima/averages accumulate (unsigned
    // max), frame count increments, forced level applies, and
    // m_bInFrame is NOT cleared. Boundaries 999/1000.
    {
        CLoadMonitor m;
        FreshMonitor(m, 5000);
        m.BeginFrame();
        m.m_iCyclesThisFrame[0] = 300;
        m.m_iMaxCycles[0] = 500;
        m.m_iCyclesThisFrame[1] = 900;
        m.m_iMaxCycles[1] = 500;
        m.m_fAveragedCyclesThisSecond[0] = 100.0f;
        m.ForceProcLevel(eProcLevelMed);
        CTimer::m_snTimeInMilliseconds = 5000 + 999;
        m.EndFrame();
        CHECK(m.m_NumFramesThisSec == 1);
        CHECK(m.m_LastTime == 5000);
        CHECK(m.m_iMaxCycles[0] == 500); // smaller: kept
        CHECK(m.m_iMaxCycles[1] == 900); // larger: taken
        CHECK(m.m_fAveragedCyclesThisSecond[0] == 400.0f);
        CHECK(m.m_fAveragedCyclesThisSecond[1] == 900.0f);
        CHECK(m.GetProcLevel() == eProcLevelMed); // forced
        CHECK(m.m_bInFrame == 1);                 // never cleared
    }

    // Stall > 2000 ms: window resyncs, FPS/averages/maxima kept.
    // Boundary 2000 is rollover, 2001 is stall (checked below).
    {
        CLoadMonitor m;
        FreshMonitor(m, 5000);
        m.m_NumFramesThisSec = 33;
        m.m_FPS = 60;
        m.m_iCyclesThisFrame[0] = 700;
        m.m_fAveragedCyclesThisSecond[0] = 100.0f;
        CTimer::m_snTimeInMilliseconds = 5000 + 2001;
        m.EndFrame();
        CHECK(m.m_LastTime == 7001);
        CHECK(m.m_NumFramesThisSec == 0);
        CHECK(m.m_FPS == 60);
        CHECK(m.m_iMaxCycles[0] == 700);
        CHECK(m.m_fAveragedCyclesThisSecond[0] == 800.0f);
    }

    // Second rollover at exactly 1000 and 2000 ms; history shift,
    // smoothed/normalized values, proc-level thresholds, NaN
    // smoothed for a never-timed type, GetCyclesPerMillisecond
    // called exactly twice (types 0 and 1 only).
    for (uint32 elapsed : {1000u, 2000u}) {
        CLoadMonitor m;
        FreshMonitor(m, 10000);
        stubCyclesPerMs = 1000;
        m.m_NumFramesThisSec = 4; // invFrames = 0.25
        // Type 0: averaged 12000/frame-count -> 3000 history,
        // max 4000. Smoothed pre = min(3000/8, 4000) = 375 cycles
        // = 0.375 ms; ratio 0.375/15 = 0.025 (ok).
        m.m_fAveragedCyclesThisSecond[0] = 8000.0f;
        m.m_iCyclesThisFrame[0] = 4000;
        // Type 1: averaged 320000 -> 80000 history, max 80000.
        // Smoothed pre = min(80000/8, 80000) = 10000 cycles
        // = 10 ms; ratio 10/20 = 0.5 (med, not high).
        m.m_fAveragedCyclesThisSecond[1] = 240000.0f;
        m.m_iCyclesThisFrame[1] = 80000;
        // Type 2: raw count, no ms conversion. averaged 400 ->
        // 100 history, max 100; smoothed pre = 12.5;
        // ratio 12.5/10 = 1.25 (high).
        m.m_fAveragedCyclesThisSecond[2] = 300.0f;
        m.m_iCyclesThisFrame[2] = 100;
        // Type 3: never timed (null ped keeps slot 0): max 0.
        m.m_iCyclesHistory[0][0] = 11;
        m.m_iCyclesHistory[0][6] = 66;
        m.m_iCyclesHistory[0][7] = 77;
        stubCyclesPerMsCalls = 0;
        CTimer::m_snTimeInMilliseconds = 10000 + elapsed;
        m.EndFrame();
        CHECK(m.m_FPS == 4);
        CHECK(m.m_LastTime == 10000 + elapsed);
        CHECK(m.m_NumFramesThisSec == 0);
        for (int i = 0; i < 4; i++)
            CHECK(m.m_fAveragedCyclesThisSecond[i] == 0.0f);
        CHECK(m.m_iCyclesHistory[0][0] == 3000);
        CHECK(m.m_iCyclesHistory[0][1] == 11); // shifted right
        CHECK(m.m_iCyclesHistory[0][7] == 66); // old [6], 77 dropped
        CHECK(m.m_iCyclesHistory[1][0] == 80000);
        CHECK(m.m_iCyclesHistory[2][0] == 100);
        CHECK(m.m_iCyclesHistory[3][0] == 0);
        // History sums include the shifted-in old values:
        // type 0 sum = 3000+11+66 = 3077, *0.125 = 384.625.
        CHECK(m.m_fSmoothedValues[0] == 384.625f / 4000.0f);
        CHECK(m.m_fNormalizedPeakRangeValues[0] ==
              (384.625f / 1000.0f) / 15.0f);
        CHECK(m.m_fSmoothedValues[1] == 10000.0f / 80000.0f);
        CHECK(m.m_fNormalizedPeakRangeValues[1] == 0.5f);
        CHECK(m.m_fSmoothedValues[2] == 12.5f / 100.0f);
        CHECK(m.m_fNormalizedPeakRangeValues[2] == 1.25f);
        CHECK(std::isnan(m.m_fSmoothedValues[3])); // 0/0 quirk
        CHECK(m.m_fNormalizedPeakRangeValues[3] == 0.0f);
        CHECK(m.GetProcLevel() == eProcLevelHigh); // type 2 wins
        CHECK(stubCyclesPerMsCalls == 2);
    }

    // Rollover with zero frames: FPS takes 0, division uses 1.
    // Smoothed cap: history average above max is capped at max.
    {
        CLoadMonitor m;
        FreshMonitor(m, 0);
        stubCyclesPerMs = 1000;
        m.m_NumFramesThisSec = 0;
        m.m_fAveragedCyclesThisSecond[0] = 5000.0f;
        m.m_iCyclesThisFrame[0] = 100; // max becomes 100
        for (int j = 0; j < 8; j++)
            m.m_iCyclesHistory[0][j] = 8000;
        CTimer::m_snTimeInMilliseconds = 1500;
        m.EndFrame();
        CHECK(m.m_FPS == 0);
        CHECK(m.m_iCyclesHistory[0][0] == 5100); // (5000+100)/1
        // sum = 5100 + 7*8000 = 61100, *0.125 = 7637.5 > max 100
        // -> capped at 100; smoothed = 100/100 = 1,
        // ratio = (100/1000)/15.
        CHECK(m.m_fSmoothedValues[0] == 1.0f);
        CHECK(m.m_fNormalizedPeakRangeValues[0] ==
              (100.0f / 1000.0f) / 15.0f);
        CHECK(m.GetProcLevel() == eProcLevelOk);
    }

    // Forced level overrides the computed rollover level.
    {
        CLoadMonitor m;
        FreshMonitor(m, 0);
        m.m_NumFramesThisSec = 1;
        m.m_iCyclesThisFrame[2] = 1000; // ratio >> high
        m.ForceProcLevel(eProcLevelOk);
        CTimer::m_snTimeInMilliseconds = 1000;
        m.EndFrame();
        CHECK(m.m_fNormalizedPeakRangeValues[2] > 0.66666f);
        CHECK(m.GetProcLevel() == eProcLevelOk);
    }

    // g_LoadMonitor is the constructed global.
    CHECK(g_LoadMonitor.m_bUseLoadMonitor == 1);
    CHECK(g_LoadMonitor.m_fPeakLevels[3] == 50.0f);
    CHECK(g_LoadMonitor.m_bEnableAmbientCrime == true);

    if (failures == 0)
        std::printf("test_load_monitor: all checks passed\n");
    return failures ? 1 : 0;
}
