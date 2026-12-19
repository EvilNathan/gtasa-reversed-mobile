#include "Timer.h"

#include <cmath>
#include <limits>

// Reimplemented from arm64 disassembly of the locked target build
// (SHA-256 in docs/TARGET.md). GOT relocations resolved every global
// (see Timer.h for addresses); PLT 0x2208D0 = OS_TimeAccurate.
// Constants from .rodata: 1e6 double at 0x736D20, 1000.0f at
// 0x7338EC, 0.01f (bits 0x3C23D70A) at 0x7109B4, 1e-5f (bits
// 0x3727C5AC) at 0x7338C0. Everything below is TERAMATI
// (transcribed); quirks are kept as-is.

uint32 CTimer::m_snTimeInMilliseconds = 0;
uint32 CTimer::m_snTimeInMillisecondsNonClipped = 0;
uint32 CTimer::m_snTimeInMillisecondsPauseMode = 0;
uint32 CTimer::m_snPreviousTimeInMilliseconds = 0;
uint32 CTimer::m_snPPreviousTimeInMilliseconds = 0;
uint32 CTimer::m_snPPPreviousTimeInMilliseconds = 0;
uint32 CTimer::m_snPPPPreviousTimeInMilliseconds = 0;
uint32 CTimer::m_snPreviousTimeInMillisecondsNonClipped = 0;
float CTimer::ms_fTimeScale = 0.0f;
float CTimer::ms_fSlowMotionScale = 0.0f;
float CTimer::ms_fTimeStep = 0.0f;
float CTimer::ms_fTimeStepNonClipped = 0.0f;
float CTimer::ms_fOldTimeStep = 0.0f;
float CTimer::game_FPS = 0.0f;
uint32 CTimer::m_FrameCounter = 0;
bool CTimer::m_UserPause = false;
bool CTimer::m_CodePause = false;
uint8 CTimer::bSlowMotionActive = 0;
uint8 CTimer::bSkipProcessThisFrame = 0;

// CSpecialFX::bSnapShotActive storage: Renderer/SpecialFX.cpp
// (bool, DWARF); declared via the Timer.h placeholder.
TimerDefinition timerDef;

// File-local originals (LOCAL symbols in symtab).
static int32 gSuspendDepth = 0;        // libGTASA+0xBDC5A8
static uint8 gTimerRunning = 0;        // libGTASA+0xBDC5AC
static uint64 oldTimerValue = 0;       // libGTASA+0xBDC5B0
static uint64 suspendTimerValue = 0;   // libGTASA+0xBDC5B8

namespace {

// arm64 fcvtzu: NaN/negative -> 0, overflow saturates. Plain C++
// casts would be UB there; the original cannot trap.
uint32 FToU32(float v) {
    if (!(v > 0.0f)) return 0;
    if (v >= 4294967296.0f) return std::numeric_limits<uint32>::max();
    return static_cast<uint32>(v);
}
uint64 DToU64(double v) {
    if (!(v > 0.0)) return 0;
    if (v >= 18446744073709551616.0)
        return std::numeric_limits<uint64>::max();
    return static_cast<uint64>(v);
}

// Shared tail of Update (0x50460C) and UpdateVariables (0x5046FC):
// cap the millisecond delta at 300, floor the time step at 0.01
// unless paused/snapshot, then clamp into ms_fTimeStep.
void ApplyTimeStep(float scaledMs, bool paused) {
    uint32 delta = FToU32(scaledMs);
    if (delta > 300) delta = 300;
    CTimer::m_snTimeInMilliseconds += delta;

    float step = scaledMs / 20.0f;
    CTimer::ms_fTimeStepNonClipped = step;
    // fcmp + b.ge in the original: NaN also enters the floor branch.
    if (!(step >= 0.01f) && !paused && !CSpecialFX::bSnapShotActive) {
        step = 0.01f;
        CTimer::ms_fTimeStepNonClipped = step;
    }
    CTimer::ms_fOldTimeStep = CTimer::ms_fTimeStep;
    // fminnm(step, 3) then fmaxnm(., 1e-5); NaN yields the bound.
    float clamped = std::fmin(step, 3.0f);
    clamped = std::fmax(clamped, 1e-5f);
    CTimer::ms_fTimeStep = clamped;
}

}  // namespace

// 0x50432C GetOSWPerformanceTime: sole definition lives in
// TimerFree.cpp (ledger attribution, batch32 dedupe; the copy
// that used to be here was byte-identical, same DToU64 helper
// shape). Declaration in Timer.h; Initialise below installs
// its address into timerDef.timerFunction.

// 0x50436C. Quirk: ms_fTimeStepNonClipped is NOT reset here.
void CTimer::Initialise() {
    m_snTimeInMillisecondsNonClipped = 1;
    m_snTimeInMillisecondsPauseMode = 1;
    ms_fTimeScale = 1.0f;
    ms_fTimeStep = 1.0f;
    ms_fOldTimeStep = 1.0f;
    ms_fSlowMotionScale = -1.0f;  // bits 0xBF800000
    m_UserPause = false;
    m_CodePause = false;
    bSlowMotionActive = 0;
    bSkipProcessThisFrame = 0;
    m_snPPPPreviousTimeInMilliseconds = 0;
    m_snPPPreviousTimeInMilliseconds = 0;
    m_snPPreviousTimeInMilliseconds = 0;
    m_snPreviousTimeInMilliseconds = 0;
    m_snPreviousTimeInMillisecondsNonClipped = 0;
    m_snTimeInMilliseconds = 0;
    m_FrameCounter = 0;
    gSuspendDepth = 0;
    game_FPS = 0.0f;
    gTimerRunning = 0;
    timerDef.timerFunction = &GetOSWPerformanceTime;
    timerDef.cyclesPerMillisecond = 1000;
    oldTimerValue = DToU64(OS_TimeAccurate() * 1000000.0);
}

// 0x5044A8.
void CTimer::Shutdown() { gTimerRunning = 0; }

// 0x5044B4. No-op until timerDef.timerFunction is set.
void CTimer::Update() {
    if (!timerDef.timerFunction) return;
    gTimerRunning = 1;

    m_snPPPPreviousTimeInMilliseconds = m_snPPPreviousTimeInMilliseconds;
    m_snPPPreviousTimeInMilliseconds = m_snPPreviousTimeInMilliseconds;
    m_snPPreviousTimeInMilliseconds = m_snPreviousTimeInMilliseconds;
    m_snPreviousTimeInMilliseconds = m_snTimeInMilliseconds;
    // Unsigned wrap kept; division by zero gives inf/NaN as in asm.
    game_FPS = 1000.0f / static_cast<float>(
        m_snTimeInMillisecondsNonClipped -
        m_snPreviousTimeInMillisecondsNonClipped);
    m_snPreviousTimeInMillisecondsNonClipped =
        m_snTimeInMillisecondsNonClipped;

    const uint64 now = timerDef.timerFunction();
    const bool paused = m_UserPause || m_CodePause;
    const float cyclesPerMs =
        static_cast<float>(timerDef.cyclesPerMillisecond);
    const float elapsed =
        static_cast<float>(now - oldTimerValue);  // u64 -> float
    const float scaled = ms_fTimeScale * elapsed;
    // Paused: PauseMode advances unscaled, game time frozen (0).
    // Running: both advance by the scaled amount.
    const float pauseElapsed = paused ? elapsed : scaled;
    const float gameElapsed = paused ? 0.0f : scaled;

    m_snTimeInMillisecondsPauseMode = FToU32(
        pauseElapsed / cyclesPerMs +
        static_cast<float>(m_snTimeInMillisecondsPauseMode));
    oldTimerValue = now;
    const float scaledMs = gameElapsed / cyclesPerMs;
    m_snTimeInMillisecondsNonClipped = FToU32(
        scaledMs + static_cast<float>(m_snTimeInMillisecondsNonClipped));

    ApplyTimeStep(scaledMs, paused);
    ++m_FrameCounter;
}

// 0x5046B4. Argument is elapsed cycles (INFERENSI name): divided by
// cycles-per-millisecond, accumulated into NonClipped, then the
// same capped/floored/clamped step as Update. FrameCounter and the
// previous-time chain are NOT touched here.
void CTimer::UpdateVariables(float elapsedCycles) {
    const float scaledMs = elapsedCycles /
        static_cast<float>(timerDef.cyclesPerMillisecond);
    m_snTimeInMillisecondsNonClipped = FToU32(
        scaledMs + static_cast<float>(m_snTimeInMillisecondsNonClipped));
    ApplyTimeStep(scaledMs, m_UserPause || m_CodePause);
}

// 0x5047A4. Only the first nested Suspend captures the clock;
// timerFunction is called unchecked (original would crash if null).
void CTimer::Suspend() {
    if (gTimerRunning != 1) return;
    if (static_cast<uint32>(++gSuspendDepth) > 1) return;
    suspendTimerValue = timerDef.timerFunction();
}

// 0x5047F4. On the last Resume, the suspended span is folded into
// oldTimerValue so Update does not see it as elapsed time.
void CTimer::Resume() {
    if (gTimerRunning != 1) return;
    if (--gSuspendDepth != 0) return;
    oldTimerValue += timerDef.timerFunction() - suspendTimerValue;
}

// 0x504858.
uint32 CTimer::GetCyclesPerMillisecond() {
    return timerDef.cyclesPerMillisecond;
}

// 0x504868.
uint32 CTimer::GetCyclesPerFrame() {
    return FToU32(static_cast<float>(timerDef.cyclesPerMillisecond) *
                  20.0f);
}

// 0x504888. Quirk: oldTimerValue is loaded as 32-bit (ldr w8) and
// the subtraction is 32-bit, so this wraps every ~71.6 minutes.
uint32 CTimer::GetCurrentTimeInCycles() {
    const uint64 now = DToU64(OS_TimeAccurate() * 1000000.0);
    return static_cast<uint32>(now) -
           static_cast<uint32>(oldTimerValue);
}

// 0x5048B8.
void CTimer::Stop() {
    m_snPPPPreviousTimeInMilliseconds = m_snTimeInMilliseconds;
    m_snPPPreviousTimeInMilliseconds = m_snTimeInMilliseconds;
    m_snPPreviousTimeInMilliseconds = m_snTimeInMilliseconds;
    m_snPreviousTimeInMilliseconds = m_snTimeInMilliseconds;
    gTimerRunning = 0;
    m_snPreviousTimeInMillisecondsNonClipped =
        m_snTimeInMillisecondsNonClipped;
}

// 0x504918. Reads ms_fTimeScale, not bSlowMotionActive.
// cset lt after fcmp: a NaN time scale returns true
// (unordered sets N != V), hence the negated >=.
bool CTimer::GetIsSlowMotionActive() {
    return !(ms_fTimeScale >= 1.0f);
}

// 0x504934.
void CTimer::StartUserPause() { m_UserPause = true; }

// 0x504948.
void CTimer::EndUserPause() { m_UserPause = false; }
