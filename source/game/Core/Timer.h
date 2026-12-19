#pragma once

#include "../../core/Types.h"

// CTimer — Core/Timer.cpp in the original (DWARF Timer.h, all-static
// class). All 13 ledger symbols reimplemented in Timer.cpp from the
// arm64 disassembly at 0x50436C..0x504958, plus the file-local helper
// GetOSWPerformanceTime (0x50432C) that Initialise installs into
// timerDef. Status: reversed, NOT yet verified on device.
//
// Static storage below is owned by this repo for now; each comment
// gives the original address (libGTASA+offset) so it can later be
// bound to the real global. Types from DWARF where checked
// (m_snTimeInMilliseconds uint32, ms_fTimeScale/game_FPS/
// ms_fSlowMotionScale float, m_UserPause bool, bSlowMotionActive
// bool8) and from access width elsewhere (INFERENSI).

// TimerDefinition — DWARF Timer.cpp:96, size 0x10. Member names are
// INFERENSI from use: +0x0 function pointer returning a cycle count
// (GetOSWPerformanceTime), +0x8 cycles per millisecond (1000 after
// Initialise; read as uint32 by GetCyclesPerMillisecond/Update).
struct TimerDefinition {
    uint64 (*timerFunction)() = nullptr;  // 0x00
    uint32 cyclesPerMillisecond = 0;      // 0x08
    uint32 pad = 0;                       // 0x0C
};

VALIDATE_SIZE(TimerDefinition, 0x10);
VALIDATE_OFFSET(TimerDefinition, timerFunction, 0x0);
VALIDATE_OFFSET(TimerDefinition, cyclesPerMillisecond, 0x8);

// Platform dependency (TERAMATI): OS_TimeAccurate at libGTASA+0x31FA84,
// called through PLT 0x2208D0 by Initialise/GetCurrentTimeInCycles/
// GetOSWPerformanceTime; returns seconds as double (multiplied by
// 1e6). Declared here, NOT defined in this repo — the host test
// provides a stub; on device it must bind to the real function.
double OS_TimeAccurate();

// libGTASA+0x50432C. (uint64)(OS_TimeAccurate() * 1e6).
uint64 GetOSWPerformanceTime();

// External game global touched by CTimer::Update/UpdateVariables
// (minimum-time-step gate). Declared here (placeholder class);
// storage is the bool in Renderer/SpecialFX.cpp (batch33
// dedupe). Original at libGTASA+0xCFE388.
class CSpecialFX {
public:
    static uint8 bSnapShotActive;  // libGTASA+0xCFE388
};

class CTimer {
public:
    static uint32 m_snTimeInMilliseconds;                    // libGTASA+0xBDC558
    static uint32 m_snTimeInMillisecondsNonClipped;          // libGTASA+0xBDC55C
    static uint32 m_snTimeInMillisecondsPauseMode;           // libGTASA+0xBDC560
    static uint32 m_snPreviousTimeInMilliseconds;            // libGTASA+0xBDC564
    static uint32 m_snPPreviousTimeInMilliseconds;           // libGTASA+0xBDC568
    static uint32 m_snPPPreviousTimeInMilliseconds;          // libGTASA+0xBDC56C
    static uint32 m_snPPPPreviousTimeInMilliseconds;         // libGTASA+0xBDC570
    static uint32 m_snPreviousTimeInMillisecondsNonClipped;  // libGTASA+0xBDC574
    static float ms_fTimeScale;                              // libGTASA+0xBDC578
    static float ms_fSlowMotionScale;                        // libGTASA+0xBDC57C
    static float ms_fTimeStep;                               // libGTASA+0xBDC580
    static float ms_fTimeStepNonClipped;                     // libGTASA+0xBDC584
    static float ms_fOldTimeStep;                            // libGTASA+0xBDC588
    static float game_FPS;                                   // libGTASA+0xBDC58C
    static uint32 m_FrameCounter;                            // libGTASA+0xBDC590
    static bool m_UserPause;                                 // libGTASA+0xBDC594
    static bool m_CodePause;                                 // libGTASA+0xBDC595
    static uint8 bSlowMotionActive;                          // libGTASA+0xBDC596 (bool8)
    static uint8 bSkipProcessThisFrame;                      // libGTASA+0xBDC597 (bool8, INFERENSI)

    static void Initialise();
    static void Shutdown();
    static void Update();
    static void UpdateVariables(float elapsedCycles);
    static void Suspend();
    static void Resume();
    static uint32 GetCyclesPerMillisecond();
    static uint32 GetCyclesPerFrame();
    static uint32 GetCurrentTimeInCycles();
    static void Stop();
    static bool GetIsSlowMotionActive();
    static void StartUserPause();
    static void EndUserPause();
};

// All-static class; DWARF byte_size for CClock is 1, CTimer assumed
// the same shape (INFERENSI — no instance members in either).
VALIDATE_SIZE(CTimer, 0x1);

// libGTASA+0xBDC598, size 0x10.
extern TimerDefinition timerDef;
