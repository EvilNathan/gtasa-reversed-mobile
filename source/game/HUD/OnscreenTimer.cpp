// COnscreenTimer + entry classes — see OnscreenTimer.h. All logic
// from the arm64 disassembly of the locked target (TERAMATI);
// quirks kept and noted inline.

#include "OnscreenTimer.h"

#include "Hud.h" // CHud::m_Wants_To_Draw_Hud (canonical; not with Font.h)
#include "../Core/GenericGameStorage.h"
#include "../Core/Timer.h"        // CTimer::ms_fTimeStep
#include "../Scripts/TheScripts.h" // CTheScripts::ScriptSpace

#include <cstdio>
#include <cstdlib>
#include <cstring>

// Externals reached by asm label (same pattern as HUD/Hud.cpp for
// TheCamera): CAudioEngine::ReportFrontendAudioEvent 0x49AADC on the
// AudioEngine global 0xBB65F8; TheCamera 0xBBA8D0, byte +0x43 is
// CCamera::m_WideScreenOn (Core/Camera.h, TERAMATI).
extern char AudioEngineRaw[] asm("AudioEngine");
extern char TheCameraRaw[] asm("TheCamera");
void ReportFrontendAudioEvent(void* engine, int32 event, float a, float b)
    asm("_ZN12CAudioEngine24ReportFrontendAudioEventEiff");

namespace {

// Script variable: int32 at ScriptSpace + byte offset (TERAMATI,
// index is not scaled by 4).
int32& ScriptVar(uint32 index) {
    return *reinterpret_cast<int32*>(CTheScripts::ScriptSpace + index);
}

void SetTextKey(char* key, char* text) {
    // strncpy(key, text, 10): a >=10-char key stays unterminated
    // (quirk, TERAMATI); null text clears only the first byte.
    if (text) {
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wstringop-truncation"
#endif
        std::strncpy(key, text, 10);
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif
    }
    else
        key[0] = '\0';
}

} // namespace

// 0x3DAC10. Minutes wrap modulo 100 (quirk, TERAMATI: the %02d
// argument is (value/60000) % 100, truncating division).
void COnscreenTimerEntry::ProcessForDisplayClock() {
    int32 value = ScriptVar(ClockIndex);
    std::sprintf(ClockString, "%02d:%02d", (value / 60000) % 100,
                 (value / 1000) % 60);
}

// 0x3DACA0. Negative values clamp to 0 (bic with sign mask,
// TERAMATI), they are not abs(). Method > 2 writes nothing, leaving
// CounterString stale (quirk). Method 2's second value is raw.
void COnscreenCounterEntry::ProcessForDisplayCounter(uint16 displayMethod) {
    int32 value = ScriptVar(CounterIndex);
    if (value < 0)
        value = 0;
    if (displayMethod < 2)
        std::sprintf(CounterString, "%d", value);
    else if (displayMethod == 2)
        std::sprintf(CounterString, "%d / %d", value,
                     ScriptVar(CounterIndex2));
}

// 0x3DACF0.
void COnscreenCounterEntry::SetColourID(uint8 colourId) {
    iColour_id = colourId;
}

// 0x3DACF8 (also inlined into COnscreenTimer::Process).
void COnscreenTimerEntry::Process() {
    if (!ClockIndex)
        return;
    // ms_fTimeStep is in 1/50s units; delta is whole milliseconds
    // (fcvtzu truncation, TERAMATI).
    uint32 delta =
        static_cast<uint32>(CTimer::ms_fTimeStep / 50.0f * 1000.0f);
    int32 value = ScriptVar(ClockIndex);
    if (!bCountDown) {
        ScriptVar(ClockIndex) =
            static_cast<int32>(static_cast<uint32>(value) + delta);
        return;
    }
    int32 next = static_cast<int32>(static_cast<uint32>(value) - delta);
    ScriptVar(ClockIndex) = next;
    if (next < 0) {
        // Expired: var zeroed, clock removed; bCountDown untouched
        // (quirk, TERAMATI).
        ScriptVar(ClockIndex) = 0;
        ClockIndex = 0;
        ClockTextKey[0] = '\0';
        Clock = false;
        return;
    }
    // Beep check uses the pre-subtraction value and fires every
    // frame below the threshold, not just on crossing (quirks,
    // TERAMATI). Unsigned compare.
    if (static_cast<uint32>(value / 1000) < SecsToStartBeeping &&
        !TheCameraRaw[0x43])
        ReportFrontendAudioEvent(AudioEngineRaw, 0x21, 0.0f, 1.0f);
}

// 0x3DADBC. Only the fields below are written (TERAMATI):
// ClockOrCountersToDisplay, colour ids and the display strings
// keep whatever they held (quirk). bCountDown defaults to true and
// SecsToStartBeeping to 12; every counter flashes by default.
void COnscreenTimer::Init() {
    FreezeTimers = 0;
    TimerEntry[0].ClockIndex = 0;
    std::memset(TimerEntry[0].ClockTextKey, 0, 10);
    TimerEntry[0].ClockString[0] = '\0';
    TimerEntry[0].ClockString[1] = '\0';
    TimerEntry[0].Clock = false;
    TimerEntry[0].bCountDown = true;
    TimerEntry[0].SecsToStartBeeping = 12;
    for (auto& entry : CounterEntry) {
        entry.CounterIndex = 0;
        entry.CounterIndex2 = 0;
        std::memset(entry.CounterTextKey, 0, 10);
        entry.CounterDisplayMethod = 0;
        entry.Counter = 0;
        entry.bFlashWhenFirstDisplayed = 1;
    }
}

// 0x3DAE30 (entry display code inlined in the original). If the HUD
// is not wanted, returns without clearing any flag, so stale
// Clock/Counter/ClockOrCountersToDisplay survive (quirk, TERAMATI).
void COnscreenTimer::ProcessForDisplay() {
    if (!CHud::m_Wants_To_Draw_Hud)
        return;
    ClockOrCountersToDisplay = 0;
    TimerEntry[0].Clock = false;
    if (TimerEntry[0].ClockIndex) {
        TimerEntry[0].ProcessForDisplayClock();
        TimerEntry[0].Clock = true;
        ClockOrCountersToDisplay = 1;
    }
    for (auto& entry : CounterEntry) {
        entry.Counter = 0;
        if (entry.CounterIndex) {
            entry.ProcessForDisplayCounter(entry.CounterDisplayMethod);
            entry.Counter = 1;
            ClockOrCountersToDisplay = 1;
        }
    }
}

// 0x3DB098 (TimerEntry[0].Process inlined in the original).
void COnscreenTimer::Process() {
    if (FreezeTimers)
        return;
    TimerEntry[0].Process();
}

// 0x3DB168. No-op while a clock is already set; Clock flag itself
// is not touched (only ProcessForDisplay sets it).
void COnscreenTimer::AddClock(uint32 var, char* text, bool countDown) {
    if (TimerEntry[0].ClockIndex)
        return;
    TimerEntry[0].ClockIndex = var;
    TimerEntry[0].bCountDown = countDown;
    SetTextKey(TimerEntry[0].ClockTextKey, text);
}

// 0x3DB1A0. `counter` slot is not bounds-checked (quirk, TERAMATI).
// No-op if that slot is occupied. Sets flash=1 and colour=3;
// Counter flag untouched.
void COnscreenTimer::AddCounter(uint32 var, uint16 displayMethod, char* text,
                                uint16 counter) {
    COnscreenCounterEntry& entry = CounterEntry[counter];
    if (entry.CounterIndex)
        return;
    entry.CounterIndex = var;
    SetTextKey(entry.CounterTextKey, text);
    entry.CounterIndex2 = 0;
    entry.CounterDisplayMethod = displayMethod;
    entry.bFlashWhenFirstDisplayed = 1;
    entry.iColour_id = 3;
}

// 0x3DB21C. Like AddCounter with method forced to 2, but the colour
// id is NOT reset (quirk difference, TERAMATI). Slot unchecked.
void COnscreenTimer::AddCounterCounter(uint32 var, uint32 var2, char* text,
                                       uint16 counter) {
    COnscreenCounterEntry& entry = CounterEntry[counter];
    if (entry.CounterIndex)
        return;
    entry.CounterIndex = var;
    entry.CounterIndex2 = var2;
    SetTextKey(entry.CounterTextKey, text);
    entry.CounterDisplayMethod = 2;
    entry.bFlashWhenFirstDisplayed = 1;
}

// 0x3DB290. Clearing also resets bCountDown to true (quirk).
void COnscreenTimer::ClearClock(uint32 var) {
    if (TimerEntry[0].ClockIndex != var)
        return;
    TimerEntry[0].ClockIndex = 0;
    TimerEntry[0].ClockTextKey[0] = '\0';
    TimerEntry[0].Clock = false;
    TimerEntry[0].bCountDown = true;
}

// 0x3DB2B4. Every matching counter is cleared; flash/colour/string
// are left alone (TERAMATI).
void COnscreenTimer::ClearCounter(uint32 var) {
    for (auto& entry : CounterEntry) {
        if (entry.CounterIndex != var)
            continue;
        entry.CounterDisplayMethod = 0;
        entry.Counter = 0;
        entry.CounterTextKey[0] = '\0';
        entry.CounterIndex = 0;
        entry.CounterIndex2 = 0;
    }
}

// 0x3DB338. Applies to every matching counter, raw byte stored.
void COnscreenTimer::SetCounterFlashWhenFirstDisplayed(uint32 var,
                                                       uint8 flash) {
    for (auto& entry : CounterEntry)
        if (entry.CounterIndex == var)
            entry.bFlashWhenFirstDisplayed = flash;
}

// 0x3DB37C.
void COnscreenTimer::SetClockBeepCountdownSecs(uint32 var, uint32 secs) {
    if (TimerEntry[0].ClockIndex == var)
        TimerEntry[0].SecsToStartBeeping = secs;
}

// 0x3DB390. Applies to every matching counter.
void COnscreenTimer::SetCounterColourID(uint32 var, uint8 colourId) {
    for (auto& entry : CounterEntry)
        if (entry.CounterIndex == var)
            entry.SetColourID(colourId);
}

// 0x57B4FC. TimerEntry (0x40) then CounterEntry[4] (0x110) via
// malloc'd copies; ClockOrCountersToDisplay/FreezeTimers are not
// saved (quirk, TERAMATI). malloc result unchecked in the original.
void COnscreenTimer::Save() {
    void* buf = std::malloc(sizeof(TimerEntry));
    std::memcpy(buf, TimerEntry, sizeof(TimerEntry));
    CGenericGameStorage::_SaveDataToWorkBuffer(
        buf, static_cast<int32>(sizeof(TimerEntry)));
    std::free(buf);
    buf = std::malloc(sizeof(CounterEntry));
    std::memcpy(buf, CounterEntry, sizeof(CounterEntry));
    CGenericGameStorage::_SaveDataToWorkBuffer(
        buf, static_cast<int32>(sizeof(CounterEntry)));
    std::free(buf);
}

// 0x57C4B8. Mirror of Save; the two flag bytes are not loaded.
void COnscreenTimer::Load() {
    CGenericGameStorage::_LoadDataFromWorkBuffer(
        TimerEntry, static_cast<int32>(sizeof(TimerEntry)));
    CGenericGameStorage::_LoadDataFromWorkBuffer(
        CounterEntry, static_cast<int32>(sizeof(CounterEntry)));
}
