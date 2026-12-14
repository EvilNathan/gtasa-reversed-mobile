// Host tests for COnscreenTimer (+ entry classes), reversed, not
// device-verified. Already-reversed external symbols are stubbed
// weak so real definitions win if linked.

#include "../source/game/HUD/OnscreenTimer.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static int failures;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)

// ---- weak stubs for already-reversed symbols ------------------------
extern bool stub_WantsToDrawHud asm("_ZN4CHud19m_Wants_To_Draw_HudE");
__attribute__((weak)) bool stub_WantsToDrawHud;
extern float stub_TimeStep asm("_ZN6CTimer12ms_fTimeStepE");
__attribute__((weak)) float stub_TimeStep;
extern uint8 stub_ScriptSpace[339000] asm("_ZN11CTheScripts11ScriptSpaceE");
__attribute__((weak)) uint8 stub_ScriptSpace[339000];
extern "C" {
__attribute__((weak)) char AudioEngine[0x1000];
__attribute__((weak)) char TheCamera[0x100];
}

static int beepCount;
static int beepEvent;
__attribute__((weak)) void stub_ReportFrontendAudioEvent(void*, int32 event,
                                                          float, float)
    asm("_ZN12CAudioEngine24ReportFrontendAudioEventEiff");
__attribute__((weak)) void stub_ReportFrontendAudioEvent(void*, int32 event,
                                                          float, float) {
    beepCount++;
    beepEvent = event;
}

static std::vector<std::string> savedChunks;
static std::vector<std::string> loadChunks;
__attribute__((weak)) bool stub_SaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) bool stub_SaveData(void* data, int32 size) {
    savedChunks.emplace_back(static_cast<char*>(data),
                             static_cast<std::size_t>(size));
    return true;
}
__attribute__((weak)) bool stub_LoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) bool stub_LoadData(void* data, int32 size) {
    if (loadChunks.empty())
        return false;
    std::memcpy(data, loadChunks.front().data(),
                static_cast<std::size_t>(size));
    loadChunks.erase(loadChunks.begin());
    return true;
}

static int32& Var(uint32 index) {
    return *reinterpret_cast<int32*>(stub_ScriptSpace + index);
}

int main() {
    COnscreenTimer timer;
    std::memset(&timer, 0xAA, sizeof(timer));
    timer.ClockOrCountersToDisplay = 7;
    timer.CounterEntry[0].iColour_id = 9;
    std::strcpy(timer.CounterEntry[0].CounterString, "stale");
    timer.Init();
    CHECK(timer.FreezeTimers == 0);
    CHECK(timer.ClockOrCountersToDisplay == 7); // quirk: untouched
    CHECK(timer.TimerEntry[0].ClockIndex == 0);
    CHECK(timer.TimerEntry[0].ClockTextKey[0] == '\0');
    CHECK(timer.TimerEntry[0].Clock == false);
    CHECK(timer.TimerEntry[0].bCountDown == true);
    CHECK(timer.TimerEntry[0].SecsToStartBeeping == 12);
    for (auto& e : timer.CounterEntry) {
        CHECK(e.CounterIndex == 0 && e.CounterIndex2 == 0);
        CHECK(e.CounterDisplayMethod == 0 && e.Counter == 0);
        CHECK(e.bFlashWhenFirstDisplayed == 1);
    }
    CHECK(timer.CounterEntry[0].iColour_id == 9); // quirk: untouched
    CHECK(std::strcmp(timer.CounterEntry[0].CounterString, "stale") == 0);

    // AddClock + occupied no-op + unterminated 10-char key quirk.
    char key1[] = "TIMERKEY12"; // exactly 10 chars
    timer.AddClock(100, key1, true);
    CHECK(timer.TimerEntry[0].ClockIndex == 100);
    CHECK(std::memcmp(timer.TimerEntry[0].ClockTextKey, "TIMERKEY12", 10) ==
          0);
    char key2[] = "OTHER";
    timer.AddClock(200, key2, false);
    CHECK(timer.TimerEntry[0].ClockIndex == 100);
    CHECK(timer.TimerEntry[0].bCountDown == true);
    timer.ClearClock(200); // no match
    CHECK(timer.TimerEntry[0].ClockIndex == 100);
    timer.TimerEntry[0].bCountDown = false;
    timer.ClearClock(100);
    CHECK(timer.TimerEntry[0].ClockIndex == 0);
    CHECK(timer.TimerEntry[0].ClockTextKey[0] == '\0');
    CHECK(timer.TimerEntry[0].bCountDown == true); // quirk reset
    timer.AddClock(100, nullptr, false);
    CHECK(timer.TimerEntry[0].ClockTextKey[0] == '\0');
    CHECK(timer.TimerEntry[0].bCountDown == false);

    // Count-up Process: timestep 1.0 (1/50s) = 20ms.
    stub_TimeStep = 1.0f;
    Var(100) = 1000;
    timer.Process();
    CHECK(Var(100) == 1020);
    timer.FreezeTimers = 1;
    timer.Process();
    CHECK(Var(100) == 1020); // frozen
    timer.FreezeTimers = 0;

    // Count-down + beep (pre-subtraction value, every frame).
    timer.ClearClock(100);
    timer.AddClock(100, key2, true);
    timer.SetClockBeepCountdownSecs(999, 3); // no match
    CHECK(timer.TimerEntry[0].SecsToStartBeeping == 12);
    timer.SetClockBeepCountdownSecs(100, 5);
    CHECK(timer.TimerEntry[0].SecsToStartBeeping == 5);
    Var(100) = 10000; // 10s, above threshold
    beepCount = 0;
    timer.Process();
    CHECK(Var(100) == 9980 && beepCount == 0);
    Var(100) = 4000; // 4s < 5s
    timer.Process();
    CHECK(Var(100) == 3980 && beepCount == 1 && beepEvent == 0x21);
    TheCamera[0x43] = 1; // widescreen suppresses beep
    timer.Process();
    CHECK(beepCount == 1);
    TheCamera[0x43] = 0;
    // Expiry.
    Var(100) = 10;
    timer.TimerEntry[0].Clock = true;
    timer.Process();
    CHECK(Var(100) == 0);
    CHECK(timer.TimerEntry[0].ClockIndex == 0);
    CHECK(timer.TimerEntry[0].Clock == false);
    CHECK(timer.TimerEntry[0].ClockTextKey[0] == '\0');

    // Counters: AddCounter sets colour 3, occupied slot no-op.
    char ckey[] = "COUNT";
    timer.AddCounter(300, 1, ckey, 0);
    CHECK(timer.CounterEntry[0].CounterIndex == 300);
    CHECK(timer.CounterEntry[0].CounterIndex2 == 0);
    CHECK(timer.CounterEntry[0].CounterDisplayMethod == 1);
    CHECK(timer.CounterEntry[0].bFlashWhenFirstDisplayed == 1);
    CHECK(timer.CounterEntry[0].iColour_id == 3);
    timer.AddCounter(400, 0, ckey, 0);
    CHECK(timer.CounterEntry[0].CounterIndex == 300);
    // AddCounterCounter: method 2, colour NOT reset.
    timer.CounterEntry[1].iColour_id = 8;
    timer.AddCounterCounter(500, 600, nullptr, 1);
    CHECK(timer.CounterEntry[1].CounterIndex == 500);
    CHECK(timer.CounterEntry[1].CounterIndex2 == 600);
    CHECK(timer.CounterEntry[1].CounterDisplayMethod == 2);
    CHECK(timer.CounterEntry[1].CounterTextKey[0] == '\0');
    CHECK(timer.CounterEntry[1].iColour_id == 8);
    // Duplicate var in another slot: setters/clear hit all matches.
    timer.AddCounter(300, 0, ckey, 2);
    timer.SetCounterFlashWhenFirstDisplayed(300, 0);
    CHECK(timer.CounterEntry[0].bFlashWhenFirstDisplayed == 0);
    CHECK(timer.CounterEntry[2].bFlashWhenFirstDisplayed == 0);
    CHECK(timer.CounterEntry[1].bFlashWhenFirstDisplayed == 1);
    timer.SetCounterColourID(300, 5);
    CHECK(timer.CounterEntry[0].GetColourID() == 5);
    CHECK(timer.CounterEntry[2].iColour_id == 5);
    timer.CounterEntry[3].SetColourID(2);
    CHECK(timer.CounterEntry[3].iColour_id == 2);

    // ProcessForDisplay gated by m_Wants_To_Draw_Hud (stale flags).
    timer.AddClock(100, key2, true);
    Var(100) = 3661000; // 61min 1s -> "61:01"
    Var(300) = -42;     // clamps to 0
    Var(500) = 7;
    Var(600) = -3; // raw second value
    stub_WantsToDrawHud = false;
    timer.ClockOrCountersToDisplay = 7;
    timer.ProcessForDisplay();
    CHECK(timer.ClockOrCountersToDisplay == 7); // untouched
    stub_WantsToDrawHud = true;
    timer.ProcessForDisplay();
    CHECK(timer.ClockOrCountersToDisplay == 1);
    CHECK(timer.TimerEntry[0].Clock == true);
    CHECK(std::strcmp(timer.TimerEntry[0].ClockString, "61:01") == 0);
    CHECK(timer.CounterEntry[0].Counter == 1);
    CHECK(std::strcmp(timer.CounterEntry[0].CounterString, "0") == 0);
    CHECK(std::strcmp(timer.CounterEntry[1].CounterString, "7 / -3") == 0);
    CHECK(timer.CounterEntry[3].Counter == 0);
    // Minutes wrap at 100.
    Var(100) = 100 * 60000 + 5000;
    timer.TimerEntry[0].ProcessForDisplayClock();
    CHECK(std::strcmp(timer.TimerEntry[0].ClockString, "00:05") == 0);
    // Display method > 2 writes nothing.
    std::strcpy(timer.CounterEntry[0].CounterString, "keep");
    timer.CounterEntry[0].ProcessForDisplayCounter(3);
    CHECK(std::strcmp(timer.CounterEntry[0].CounterString, "keep") == 0);

    // ClearCounter clears all matches, leaves flash/colour.
    timer.ClearCounter(300);
    CHECK(timer.CounterEntry[0].CounterIndex == 0);
    CHECK(timer.CounterEntry[2].CounterIndex == 0);
    CHECK(timer.CounterEntry[0].Counter == 0);
    CHECK(timer.CounterEntry[0].CounterDisplayMethod == 0);
    CHECK(timer.CounterEntry[0].iColour_id == 5);
    CHECK(timer.CounterEntry[1].CounterIndex == 500);

    // Save/Load: 0x40 then 0x110, flag bytes not transferred.
    savedChunks.clear();
    timer.ClockOrCountersToDisplay = 1;
    timer.FreezeTimers = 1;
    timer.Save();
    CHECK(savedChunks.size() == 2);
    CHECK(savedChunks[0].size() == 0x40);
    CHECK(savedChunks[1].size() == 0x110);
    CHECK(std::memcmp(savedChunks[0].data(), timer.TimerEntry, 0x40) == 0);
    CHECK(std::memcmp(savedChunks[1].data(), timer.CounterEntry, 0x110) ==
          0);
    COnscreenTimer loaded;
    std::memset(&loaded, 0, sizeof(loaded));
    loaded.ClockOrCountersToDisplay = 6;
    loaded.FreezeTimers = 3;
    loadChunks = savedChunks;
    loaded.Load();
    CHECK(std::memcmp(loaded.TimerEntry, timer.TimerEntry, 0x40) == 0);
    CHECK(std::memcmp(loaded.CounterEntry, timer.CounterEntry, 0x110) == 0);
    CHECK(loaded.ClockOrCountersToDisplay == 6); // quirk: not loaded
    CHECK(loaded.FreezeTimers == 3);

    if (failures == 0)
        std::printf("test_onscreen_timer: all checks passed\n");
    return failures ? 1 : 0;
}
