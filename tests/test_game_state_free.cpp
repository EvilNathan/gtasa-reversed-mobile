// Host tests for the win/GameState.cpp free functions
// (GameStateFree, reversed, not device-verified). Weak stubs
// for the external functions, storage for the external data
// globals defined here. No libc/libm/std::/new/delete/
// vtable/typeinfo stubs. gMobileMenu / FrontEndMenuManager /
// RsGlobal are raw buffers reached by the TERAMATI offsets,
// so no constructor or vptr is involved. DoGameState's
// function-local static needsDownload persists across cases,
// so the state-6/7 cases below are ordered around it.

#undef NDEBUG
#include "../source/game/Core/GameStateFree.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

template <typename T>
static T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) +
                                 offset);
}

// ---- external storage (data symbols, defined here) ----
uint32 gGameState;
int32 startupDeactivate;
int32 SkipBankLoader;
int32 WasForegroundApp;
int32 RwInitialized;
bool bFirstTime;
alignas(16) char g_rsGlobal[0x50] asm("RsGlobal");
alignas(16) char g_mobileMenu[0xD0] asm("gMobileMenu");
alignas(16) char g_frontEnd[0x1B60] asm("FrontEndMenuManager");
alignas(16) char g_audioEngine[16] asm("AudioEngine");
alignas(16) char g_controls[16] asm("ControlsManager");
alignas(16) char g_pcSave[4] asm("PcSaveHelper");
alignas(16) char g_theText[16] asm("TheText");
alignas(16) char g_settings[37 * 0x28]
    asm("_ZN14MobileSettings8settingsE");
uint8 g_missionScript
    asm("_ZN11CTheScripts29bAlreadyRunningAMissionScriptE");
bool g_saveFailed asm("_ZN19CGenericGameStorage10ms_bFailedE");
alignas(16) char g_newMouse[0x14]
    asm("_ZN4CPad23NewMouseControllerStateE");
alignas(16) char g_oldMouse[0x14]
    asm("_ZN4CPad23OldMouseControllerStateE");

// Field accessors at the TERAMATI offsets.
static int32& MaxFPS() { return At<int32>(g_rsGlobal, 0x10); }
static int32& Quit() { return At<int32>(g_rsGlobal, 0x14); }
static uint32& MenuEntries() {
    return At<uint32>(g_mobileMenu, 0x24);
}
static void*& PendingScreen() {
    return At<void*>(g_mobileMenu, 0x30);
}
static uint8& WantsRestart() { return At<uint8>(g_mobileMenu, 0x6C); }
static bool& WantsToLoad() {
    return At<bool>(g_mobileMenu, 0x6D);
}
static uint8& MainMenu() { return At<uint8>(g_frontEnd, 0xB9); }
static int32& FrameLimiter() {
    return At<int32>(g_settings, 30 * 0x28 + 0x10);
}

// ---- weak stubs: external functions ----
static std::string log_;
static void Log(const char* name) { log_ += name; log_ += ';'; }
static void LogArg(const char* name, long arg) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%s(%ld);", name, arg);
    log_ += buf;
}

static bool ctlEssentials = true, ctlNeedsDownload,
    ctlProcessDownload, ctlCheckInput, ctlSlotValid;
static int32 ctlJoyButton, ctlRsKey = 68;
static uint32 ctlCycles, ctlCyclesPerMs = 1000;
static bool ctlKeys[128];
static char fakePad[0x158];
static uint16 fakeText[4];

#define WEAK __attribute__((weak))

WEAK void stubUpdatePads() asm("_ZN4CPad10UpdatePadsEv");
WEAK void stubUpdatePads() { Log("UpdatePads"); }
WEAK void* stubGetPad(int32 pad) asm("_ZN4CPad6GetPadEi");
WEAK void* stubGetPad(int32 pad) {
    CHECK(pad == 0);
    Log("GetPad");
    return fakePad;
}
WEAK bool stubCheckInput(void*)
    asm("_ZN16CControllerState13CheckForInputEv");
WEAK bool stubCheckInput(void* self) {
    CHECK(self == fakePad); // NewState is at CPad+0
    Log("CheckForInput");
    return ctlCheckInput;
}
WEAK int32 stubJoy(void*)
    asm("_ZN24CControllerConfigManager20GetJoyButtonJustDownEv");
WEAK int32 stubJoy(void*) {
    Log("GetJoyButtonJustDown");
    return ctlJoyButton;
}
WEAK bool stubKeyPressed(int32 key)
    asm("_Z19LIB_KeyboardPressed13OSKeyboardKey");
WEAK bool stubKeyPressed(int32 key) {
    LogArg("LIB_KeyboardPressed", key);
    return key >= 0 && key < 128 && ctlKeys[key];
}
WEAK int32 stubRsKey(int32 key) asm("_Z13RsKeyToOSWKey10RsKeyCodes");
WEAK int32 stubRsKey(int32 key) {
    CHECK(key == 32);
    Log("RsKeyToOSWKey");
    return ctlRsKey;
}
WEAK void stubMenuInit(void*) asm("_ZN10MobileMenu10InitializeEv");
WEAK void stubMenuInit(void*) { Log("MobileMenu.Initialize"); }
WEAK void stubInitTitle(void*) asm("_ZN10MobileMenu12InitForTitleEv");
WEAK void stubInitTitle(void*) { Log("InitForTitle"); }
WEAK void stubInitDownload(void*)
    asm("_ZN10MobileMenu15InitForDownloadEv");
WEAK void stubInitDownload(void*) { Log("InitForDownload"); }
WEAK void stubSaveFailed(void*) asm("_ZN10MobileMenu10SaveFailedEv");
WEAK void stubSaveFailed(void*) { Log("SaveFailed"); }
WEAK bool stubNeedsDownload() asm("_Z19NeedsAmazonDownloadv");
WEAK bool stubNeedsDownload() {
    Log("NeedsAmazonDownload");
    return ctlNeedsDownload;
}
WEAK bool stubProcessDownload() asm("_Z19ProcessDataDownloadv");
WEAK bool stubProcessDownload() {
    Log("ProcessDataDownload");
    return ctlProcessDownload;
}
WEAK void stubSendLanguage() asm("_Z16SendLanguageToSCv");
WEAK void stubSendLanguage() { Log("SendLanguageToSC"); }
WEAK void stubInitialiseGame() asm("_Z14InitialiseGamev");
WEAK void stubInitialiseGame() { Log("InitialiseGame"); }
WEAK void stubCheckAniso() asm("_Z10CheckAnisov");
WEAK void stubCheckAniso() { Log("CheckAniso"); }
WEAK void stubUpdateInput() asm("_Z11UpdateInputv");
WEAK void stubUpdateInput() { Log("UpdateInput"); }
WEAK void stubThreadSleep(int32 ms) asm("_Z14OS_ThreadSleepi");
WEAK void stubThreadSleep(int32 ms) { LogArg("OS_ThreadSleep", ms); }
WEAK int32 stubRsEvent(int32 event, void* param)
    asm("_Z14RsEventHandler7RsEventPv");
WEAK int32 stubRsEvent(int32 event, void* param) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "RsEventHandler(%d,%p);", event,
                  param);
    log_ += buf;
    return 1;
}
WEAK bool stubEssentials() asm("_ZN5CGame27InitialiseEssentialsAfterRWEv");
WEAK bool stubEssentials() {
    Log("InitialiseEssentialsAfterRW");
    return ctlEssentials;
}
WEAK bool stubCoreData() asm("_ZN5CGame25InitialiseCoreDataAfterRWEv");
WEAK bool stubCoreData() {
    Log("InitialiseCoreDataAfterRW");
    return true;
}
WEAK bool stubGameShutdown() asm("_ZN5CGame8ShutdownEv");
WEAK bool stubGameShutdown() {
    Log("CGame.Shutdown");
    return true;
}
WEAK void stubShutDownRestart() asm("_ZN5CGame18ShutDownForRestartEv");
WEAK void stubShutDownRestart() { Log("ShutDownForRestart"); }
WEAK void stubInitRestarting()
    asm("_ZN5CGame24InitialiseWhenRestartingEv");
WEAK void stubInitRestarting() { Log("InitialiseWhenRestarting"); }
WEAK void stubResetCheats() asm("_ZN6CCheat11ResetCheatsEv");
WEAK void stubResetCheats() { Log("ResetCheats"); }
WEAK void stubStopPads() asm("_ZN4CPad15StopPadsShakingEv");
WEAK void stubStopPads() { Log("StopPadsShaking"); }
WEAK void stubTimerStop() asm("_ZN6CTimer4StopEv");
WEAK void stubTimerStop() { Log("CTimer.Stop"); }
WEAK void stubTimerSuspend() asm("_ZN6CTimer7SuspendEv");
WEAK void stubTimerSuspend() { Log("CTimer.Suspend"); }
WEAK void stubTimerResume() asm("_ZN6CTimer6ResumeEv");
WEAK void stubTimerResume() { Log("CTimer.Resume"); }
WEAK uint32 stubCycles() asm("_ZN6CTimer22GetCurrentTimeInCyclesEv");
WEAK uint32 stubCycles() {
    Log("GetCurrentTimeInCycles");
    return ctlCycles;
}
WEAK uint32 stubCyclesPerMs()
    asm("_ZN6CTimer23GetCyclesPerMillisecondEv");
WEAK uint32 stubCyclesPerMs() {
    Log("GetCyclesPerMillisecond");
    return ctlCyclesPerMs;
}
WEAK void stubUnloadTextures(void*)
    asm("_ZN12CMenuManager14UnloadTexturesEv");
WEAK void stubUnloadTextures(void*) { Log("UnloadTextures"); }
WEAK void stubLoadingShutdown(bool legal)
    asm("_ZN14CLoadingScreen8ShutdownEb");
WEAK void stubLoadingShutdown(bool legal) {
    LogArg("CLoadingScreen.Shutdown", legal);
}
WEAK void stubSetChunks(int32 num, bool addTo)
    asm("_ZN14CLoadingScreen15SetChunksToLoadEib");
WEAK void stubSetChunks(int32 num, bool addTo) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "SetChunksToLoad(%d,%d);", num,
                  addTo);
    log_ += buf;
}
WEAK void stubDoPCScreen(uint32 a, uint32 b)
    asm("_ZN14CLoadingScreen16DoPCScreenChangeEjj");
WEAK void stubDoPCScreen(uint32 a, uint32 b) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "DoPCScreenChange(%u,%u);", a, b);
    log_ += buf;
}
WEAK void stubAudioTune(void*) asm("_ZN12CAudioEngine16StartLoadingTuneEv");
WEAK void stubAudioTune(void*) { Log("StartLoadingTune"); }
WEAK void stubAudioPost(void*)
    asm("_ZN12CAudioEngine21InitialisePostLoadingEv");
WEAK void stubAudioPost(void*) { Log("InitialisePostLoading"); }
WEAK void stubAudioShutdown(void*) asm("_ZN12CAudioEngine8ShutdownEv");
WEAK void stubAudioShutdown(void*) { Log("AudioEngine.Shutdown"); }
WEAK uint16* stubTextGet(void*, const char* key)
    asm("_ZN5CText3GetEPKc");
WEAK uint16* stubTextGet(void*, const char* key) {
    CHECK(std::strcmp(key, "CKP_SAV") == 0);
    Log("TheText.Get");
    return fakeText;
}
WEAK void stubHelp(const char* key, uint16* text, bool a, bool b,
                   bool c, uint32 time)
    asm("_ZN4CHud14SetHelpMessageEPKcPtbbbj");
WEAK void stubHelp(const char* key, uint16* text, bool a, bool b,
                   bool c, uint32 time) {
    CHECK(std::strcmp(key, "CKP_SAV") == 0);
    CHECK(text == fakeText && !a && !b && !c && time == 0);
    Log("SetHelpMessage");
}
WEAK int8 stubSaveSlot(void*, int8 slot, bool flag)
    asm("_ZN8C_PcSave8SaveSlotEab");
WEAK int8 stubSaveSlot(void*, int8 slot, bool flag) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "SaveSlot(%d,%d);", slot, flag);
    log_ += buf;
    return 0;
}
WEAK void stubPopulate(void*) asm("_ZN8C_PcSave16PopulateSlotInfoEv");
WEAK void stubPopulate(void*) { Log("PopulateSlotInfo"); }
WEAK bool stubCheckSlot(int32 slot, bool del)
    asm("_ZN19CGenericGameStorage18CheckSlotDataValidEib");
WEAK bool stubCheckSlot(int32 slot, bool del) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "CheckSlotDataValid(%d,%d);", slot,
                  del);
    log_ += buf;
    return ctlSlotValid;
}
WEAK int32 stubServiceCmd(const char* cmd, const char* arg)
    asm("_Z20OS_ServiceAppCommandPKcS0_");
WEAK int32 stubServiceCmd(const char* cmd, const char* arg) {
    CHECK(std::strcmp(cmd, "Analytic") == 0);
    char buf[96];
    std::snprintf(buf, sizeof buf, "OS_ServiceAppCommand(%s);",
                  arg ? arg : "(null)");
    log_ += buf;
    return 0;
}

static void Reset() {
    log_.clear();
    gGameState = 0;
    startupDeactivate = 0;
    SkipBankLoader = 7;
    WasForegroundApp = 0;
    RwInitialized = 1;
    bFirstTime = false;
    std::memset(g_rsGlobal, 0, sizeof g_rsGlobal);
    std::memset(g_mobileMenu, 0, sizeof g_mobileMenu);
    std::memset(g_frontEnd, 0, sizeof g_frontEnd);
    std::memset(g_settings, 0, sizeof g_settings);
    g_missionScript = 0;
    g_saveFailed = false;
    g_newMouse[0] = g_oldMouse[0] = 0;
    ctlEssentials = true;
    ctlNeedsDownload = ctlProcessDownload = false;
    ctlCheckInput = false;
    ctlSlotValid = false;
    ctlJoyButton = 0;
    ctlRsKey = 68;
    ctlCycles = 0;
    ctlCyclesPerMs = 1000;
    std::memset(ctlKeys, 0, sizeof ctlKeys);
}

int main() {
    // IsPlayingGame / SaveCheckpoint
    Reset();
    gGameState = 9;
    CHECK(IsPlayingGame());
    gGameState = 8;
    CHECK(!IsPlayingGame());
    SaveCheckpoint("x", 3);
    SaveCheckpoint(nullptr, -1);
    CHECK(log_.empty());

    // DoGameState: simple transitions
    Reset();
    gGameState = 0;
    DoGameState();
    CHECK(gGameState == 5);
    CHECK(log_ == "MobileMenu.Initialize;");
    CHECK(WasForegroundApp == 1);
    Reset();
    WasForegroundApp = 5; // kept, not overwritten
    gGameState = 1;
    DoGameState();
    CHECK(gGameState == 2 && log_.empty());
    CHECK(WasForegroundApp == 5);
    Reset();
    gGameState = 3;
    DoGameState();
    CHECK(gGameState == 4 && log_.empty());
    Reset();
    gGameState = 10; // >9: nothing but the foreground flag
    DoGameState();
    CHECK(gGameState == 10 && log_.empty());
    CHECK(WasForegroundApp == 1);

    // State 5: essentials ok / failed (quit flag)
    Reset();
    gGameState = 5;
    DoGameState();
    CHECK(gGameState == 6 && Quit() == 0);
    CHECK(log_ == "InitialiseEssentialsAfterRW;"
                  "InitialiseCoreDataAfterRW;CheckAniso;");
    Reset();
    ctlEssentials = false;
    gGameState = 5;
    DoGameState();
    CHECK(gGameState == 6 && Quit() == 1);

    // State 6 (title) then 7: needsDownload stays false, so
    // state 7 does not call ProcessDataDownload.
    Reset();
    gGameState = 6;
    DoGameState();
    CHECK(gGameState == 7 && SkipBankLoader == 0);
    CHECK(log_ == "NeedsAmazonDownload;InitForTitle;"
                  "SendLanguageToSC;");
    Reset();
    gGameState = 7;
    WantsToLoad() = false;
    DoGameState();
    CHECK(gGameState == 7 && MaxFPS() == 30);
    CHECK(log_.find("RsEventHandler(27,") == 0);
    CHECK(log_.find("ProcessDataDownload") == std::string::npos);

    // State 6 (download) then 7 with WantsToLoad: full load
    // path; ProcessDataDownload returning false clears the
    // static for the next state 7.
    Reset();
    ctlNeedsDownload = true;
    gGameState = 6;
    DoGameState();
    CHECK(log_ == "NeedsAmazonDownload;InitForDownload;"
                  "SendLanguageToSC;");
    Reset();
    ctlProcessDownload = false;
    gGameState = 7;
    WantsToLoad() = true;
    MainMenu() = 1;
    DoGameState();
    CHECK(gGameState == 9 && MainMenu() == 0);
    CHECK(log_.find("ProcessDataDownload;") != std::string::npos);
    CHECK(log_.find("StartLoadingTune;DoPCScreenChange(0,1);"
                    "SetChunksToLoad(30,1);InitialiseGame;"
                    "InitialisePostLoading;") !=
          std::string::npos);
    CHECK(log_.find("CLoadingScreen.Shutdown") ==
          std::string::npos); // WantsToLoad still true
    Reset();
    gGameState = 7; // static cleared: no ProcessDataDownload
    DoGameState();
    CHECK(log_.find("ProcessDataDownload") == std::string::npos);

    // State 8 enters at the WantsToLoad tail directly.
    Reset();
    gGameState = 8;
    WantsToLoad() = true;
    DoGameState();
    CHECK(gGameState == 9 && MaxFPS() == 0);
    CHECK(log_ == "StartLoadingTune;DoPCScreenChange(0,1);"
                  "SetChunksToLoad(30,1);InitialiseGame;"
                  "InitialisePostLoading;");
    Reset();
    gGameState = 8;
    DoGameState();
    CHECK(gGameState == 8 && log_.empty());

    // State 2/4 skip poll: no input, exact call order.
    Reset();
    gGameState = 2;
    DoGameState();
    CHECK(gGameState == 2);
    CHECK(log_ ==
          "UpdatePads;GetJoyButtonJustDown;GetPad;CheckForInput;"
          "GetPad;GetPad;LIB_KeyboardPressed(53);GetPad;"
          "RsKeyToOSWKey;LIB_KeyboardPressed(68);GetPad;"
          "LIB_KeyboardPressed(67);LIB_KeyboardPressed(69);"
          "GetPad;LIB_KeyboardPressed(27);");
    // Each trigger advances by one.
    Reset();
    startupDeactivate = 1;
    gGameState = 4;
    DoGameState();
    CHECK(gGameState == 5);
    CHECK(log_ == "UpdatePads;");
    Reset();
    ctlJoyButton = 2;
    gGameState = 2;
    DoGameState();
    CHECK(gGameState == 3);
    Reset();
    ctlCheckInput = true;
    gGameState = 2;
    DoGameState();
    CHECK(gGameState == 3);
    Reset();
    g_newMouse[0] = 1; // fresh left click
    gGameState = 2;
    DoGameState();
    CHECK(gGameState == 3);
    Reset();
    g_newMouse[0] = g_oldMouse[0] = 1; // held: no advance
    gGameState = 2;
    DoGameState();
    CHECK(gGameState == 2);
    for (int key : {53, 68, 67, 69, 27}) {
        Reset();
        ctlKeys[key] = true;
        gGameState = 4;
        DoGameState();
        CHECK(gGameState == 5);
    }
    Reset();
    ctlRsKey = 100; // invalid space key: not polled
    ctlKeys[100] = true;
    gGameState = 2;
    DoGameState();
    CHECK(gGameState == 2);
    CHECK(log_.find("LIB_KeyboardPressed(100)") ==
          std::string::npos);

    // State 9 frame limiter.
    Reset();
    gGameState = 9;
    MenuEntries() = 1; // menu up: 30 FPS
    ctlCycles = 1000;  // 1000/(1000*0.001)=1000 <= 1e6/30
    DoGameState();
    CHECK(MaxFPS() == 30);
    CHECK(log_.find("OS_ThreadSleep(100);") != std::string::npos);
    Reset();
    gGameState = 9;
    FrameLimiter() = 0; // in game, limiter off: 20 FPS
    ctlCycles = 200000; // > 1e6/20
    DoGameState();
    CHECK(MaxFPS() == 20);
    CHECK(log_.find("UpdateInput;RsEventHandler(26,0x1);") !=
          std::string::npos);
    Reset();
    gGameState = 9;
    FrameLimiter() = 1; // limiter on: 30 FPS
    ctlCycles = 200000;
    DoGameState();
    CHECK(MaxFPS() == 30);
    Reset();
    gGameState = 9;
    PendingScreen() = fakePad; // pending screen: 30 FPS
    DoGameState();
    CHECK(MaxFPS() == 30);
    Reset();
    gGameState = 9;
    RwInitialized = 0; // sleeps regardless of cycles
    ctlCycles = 4000000000u;
    DoGameState();
    CHECK(log_.find("OS_ThreadSleep(100);") != std::string::npos);
    CHECK(log_.find("UpdateInput") == std::string::npos);

    // DoGameRestart: no restart requested.
    Reset();
    gGameState = 9;
    CHECK(!DoGameRestart());
    CHECK(RwInitialized == 0);
    CHECK(log_ == "UnloadTextures;CGame.Shutdown;"
                  "NeedsAmazonDownload;AudioEngine.Shutdown;");
    Reset();
    gGameState = 9;
    ctlNeedsDownload = true;
    CHECK(!DoGameRestart());
    CHECK(log_ == "UnloadTextures;CGame.Shutdown;"
                  "NeedsAmazonDownload;");
    Reset();
    gGameState = 8; // not playing: no CGame.Shutdown
    CHECK(!DoGameRestart());
    CHECK(log_.find("CGame.Shutdown") == std::string::npos);

    // Restart with WantsToLoad.
    Reset();
    WantsRestart() = 1;
    WantsToLoad() = true;
    bFirstTime = true;
    CHECK(DoGameRestart());
    CHECK(!WantsToLoad() && WantsRestart() == 0 && !bFirstTime);
    CHECK(log_ == "UnloadTextures;ResetCheats;StopPadsShaking;"
                  "CTimer.Stop;ShutDownForRestart;"
                  "InitialiseWhenRestarting;"
                  "CLoadingScreen.Shutdown(0);");
    // First-time restart: timer stop + state 8 only.
    Reset();
    WantsRestart() = 1;
    bFirstTime = true;
    gGameState = 9;
    CHECK(DoGameRestart());
    CHECK(gGameState == 8 && !bFirstTime);
    CHECK(log_ == "UnloadTextures;ResetCheats;StopPadsShaking;"
                  "CTimer.Stop;CTimer.Stop;"
                  "CLoadingScreen.Shutdown(0);");
    // Ordinary restart.
    Reset();
    WantsRestart() = 1;
    CHECK(DoGameRestart());
    CHECK(log_ == "UnloadTextures;ResetCheats;StopPadsShaking;"
                  "CTimer.Stop;ResetCheats;ShutDownForRestart;"
                  "CTimer.Stop;InitialiseWhenRestarting;"
                  "CLoadingScreen.Shutdown(0);");

    // SaveGameForPause: refused outside state 9, but
    // SaveGameStateType is still stored.
    Reset();
    gGameState = 8;
    char name[] = "mission";
    CHECK(!SaveGameForPause(eAutoSave, name));
    CHECK(SaveGameStateType == eAutoSave);
    CHECK(log_ == "CTimer.Suspend;CTimer.Resume;");

    // Type x mission matrix in state 9.
    // pass[mission][type], slot for passing types.
    const bool pass[2][7] = {
        {true, true, true, true, true, true, false},
        {true, true, true, false, false, true, false},
    };
    const int slot[7] = {9, 8, 8, 9, 9, 9, -1};
    for (int mission = 0; mission < 2; mission++) {
        for (int type = 0; type < 7; type++) {
            Reset();
            gGameState = 9;
            g_missionScript = mission;
            bool ok = SaveGameForPause(
                static_cast<eSaveTypes>(type), name);
            CHECK(ok == pass[mission][type]);
            CHECK(SaveGameStateType ==
                  static_cast<eSaveTypes>(type));
            char buf[32];
            std::snprintf(buf, sizeof buf, "SaveSlot(%d,1);",
                          slot[type]);
            if (ok) {
                CHECK(log_.find(buf) != std::string::npos);
                CHECK(log_.find("PopulateSlotInfo;CTimer.Resume;") !=
                      std::string::npos);
                bool help = type == 0 || type == 4;
                CHECK((log_.find("SetHelpMessage;") !=
                       std::string::npos) == help);
            } else {
                CHECK(log_.find("SaveSlot") == std::string::npos);
            }
            if (type == 5)
                CHECK(log_.find("OS_ServiceAppCommand(mission);") !=
                      std::string::npos);
        }
    }
    // Out-of-enum type is refused too.
    Reset();
    gGameState = 9;
    CHECK(!SaveGameForPause(static_cast<eSaveTypes>(7), name));
    CHECK(SaveGameStateType == static_cast<eSaveTypes>(7));

    // Failed save: ms_bFailed cleared, SaveFailed notified.
    Reset();
    gGameState = 9;
    g_saveFailed = true;
    CHECK(SaveGameForPause(eCheckpointSave, name));
    CHECK(!g_saveFailed);
    CHECK(log_.find("SaveSlot(9,1);SaveFailed;PopulateSlotInfo;") !=
          std::string::npos);

    // IsSaveGameForPause forwards (9, false).
    Reset();
    ctlSlotValid = true;
    CHECK(IsSaveGameForPause());
    CHECK(log_ == "CheckSlotDataValid(9,0);");
    Reset();
    CHECK(!IsSaveGameForPause());

    if (failures == 0)
        std::printf("test_game_state_free: all checks passed\n");
    return failures ? 1 : 0;
}
