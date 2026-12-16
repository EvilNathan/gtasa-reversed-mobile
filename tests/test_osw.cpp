// Host tests for Osw (win/osw.cpp free functions; reversed,
// not device-verified).
//
// Stub policy: externals already reversed in other TUs are
// weak out-of-line stubs (the real .cpp wins when linked);
// unreversed OS/LIB/RW externals are strong inert recording
// stubs. No libc/libm/std::/new/delete/vtable stubbed.

#undef NDEBUG
#include <cassert>

#include "../source/game/Core/Osw.h"
#include "../source/game/Animation/CutsceneMgr.h"
#include "../source/game/Audio/AEAudioHardware.h"
#include "../source/game/Core/MemoryMgr.h"
#include "../source/game/Core/MousePointerStateHelper.h"
#include "../source/game/Core/Text.h"
#include "../source/game/Core/Timer.h"
#include "../source/game/HUD/MenuManager.h"
#include "../source/game/Renderer/RenderQueue.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,      \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// --- Types mirrored from Osw.cpp (canonical headers collide) ---
enum RsEvent : int32 {
    rsCAMERASIZE = 0, rsRWINITIALIZE = 21, rsRWTERMINATE = 22,
    rsINITIALIZE = 24, rsTERMINATE = 25, rsPADBUTTONDOWN = 31,
    rsPADBUTTONUP = 32, rsACTIVATE = 38,
};
enum OSGamepadType : int32 {
    OSGT_Xbox360 = 0, OSGT_XperiaPlay = 1, OSGT_Generic = 5,
};
enum OSThreadPriority : int32 { OSTP_HIGH = 2 };
enum eSaveTypes : int32 { eExitSave = 3 };
struct RwV2d { float x, y; };
class CPed;
class MobileSettings {
public:
    static void SetRendererDefaults();
};
class CTouchInterface {
public:
    static bool AnyWidgetsUsingAltBack();
};

// --- Recording state ---
static std::string log_;
static void Log(const char* s) { log_ += s; log_ += ';'; }
static int32 rsEventResult[64];
static int32 lastCameraSize[3];
static float lastMousePos[2];
static int32 rwCameraBeginResult;
static void* rwCameraBeginArg;
static uint32 osTimeMs;
static int32 systemCheckPauseResult;
static int32 doGameRestartResult;
static bool doGameStateSetsQuit;
static int32 osLanguage;
static int32 serviceAppCommandResult;
static const char* serviceAppCommandArg;
static uint32 screenRes[2];
static int threadRunningQueue[8];
static int threadRunningCount;
static void* launchedFunc;
static const char* launchedName;
static int32 launchedPriority;
static uint32 launchedStack;
static int32 launchedField;
static bool gamepadConnected;
static OSGamepadType gamepadTypeOut;
static bool gamepadButtons[16];
static float gamepadAxes[0x50];
static uint32 padEventIds[8];
static int padEventCount;
static int32 padEventTypes[8];
static int32 saveGameType;
static bool anyWidgetsAltBack;
static CPed* findPlayerPedResult;
static int32 textLoadCount, textUnloadCount;
static int32 pauseOpenALArg, pauseOpenALCount;
static int32 timerUpdateCount, startPauseCount, endPauseCount;
static int32 renderFlushCount, renderProcessCount;
static int32 joyPadButtonsArg;
static bool mouseSetOrderArg;
static void* rwFreeArg;
static CPad fakePad;

// --- Storage for external globals ---
alignas(16) unsigned char femmBuf_storage[sizeof(CMenuManager)] asm("FrontEndMenuManager") __attribute__((used));
alignas(16) unsigned char controlsBuf_storage[
    sizeof(CControllerConfigManager)] asm("ControlsManager") __attribute__((used));
alignas(16) unsigned char theTextBuf_storage[sizeof(CText)] asm("TheText") __attribute__((used));
alignas(16) unsigned char audioBuf_storage[sizeof(CAEAudioHardware)] asm("AEAudioHardware") __attribute__((used));
alignas(16) unsigned char mouseHelperBuf_storage[
    sizeof(CMousePointerStateHelper)] asm("MousePointerStateHelper") __attribute__((used));
alignas(16) unsigned char rsGlobalBuf_storage[0x50] asm("RsGlobal") __attribute__((used));
alignas(16) unsigned char psGlobalBuf_storage[sizeof(psGlobalType)] asm("PsGlobal") __attribute__((used));
alignas(16) unsigned char sceneBuf_storage[sizeof(GlobalScene)] asm("Scene") __attribute__((used));
alignas(16) unsigned char mobileMenuBuf_storage[0xD0] asm("gMobileMenu") __attribute__((used));
alignas(16) unsigned char mobileSettingsBuf_storage[37 * 0x28] asm("_ZN14MobileSettings8settingsE") __attribute__((used));
bool cutsceneRunning asm("_ZN12CCutsceneMgr10ms_runningE") __attribute__((used));
bool cutsceneHack asm("_ZN12CCutsceneMgr21IntroTextIsActiveHackE") __attribute__((used));
uint8 mapPadOneToPadTwo asm("_ZN4CPad20m_bMapPadOneToPadTwoE") __attribute__((used));

bool ForceGermanBuild;
int32 WasForegroundApp;
int32 GcurSel;
bool AnisoAvailable;
uint32 gGameState;
int32 RwInitialized;
void* mainThread;
void (*EnterGameFromSCFunc)();
int32 WaitForApplicationInit;
bool DoLowMemoryCleanup;
bool bPendingPause;
bool MarketingControllerEnabled;
OSGamepadType GamepadType;
bool hackNextTick;
struct OswV2d { float x, y; };
OswV2d leftStickPos[2];
OswV2d rightStickPos[2];
RenderQueue* renderQueue;

// Fake RwGlobals: stringFuncs at +0x1D0, memoryFuncs +0x248.
alignas(16) unsigned char engineBuf[0x288] __attribute__((used));
void* RwEngineInstance = engineBuf;

static CMenuManager& Femm() {
    return *reinterpret_cast<CMenuManager*>(femmBuf_storage);
}
static CControllerConfigManager& Controls() {
    return *reinterpret_cast<CControllerConfigManager*>(controlsBuf_storage);
}
static int32& RsQuit() {
    return *reinterpret_cast<int32*>(rsGlobalBuf_storage + 0x14);
}
static void SetRsScreen(int32 w, int32 h) {
    *reinterpret_cast<int32*>(rsGlobalBuf_storage + 0x08) = w;
    *reinterpret_cast<int32*>(rsGlobalBuf_storage + 0x0C) = h;
}

// --- Weak stubs: reversed in other TUs ---
__attribute__((weak)) void* CMemoryMgr::Malloc(unsigned long n) {
    return std::malloc(n);
}
__attribute__((weak)) void CMemoryMgr::Free(void* p) { std::free(p); }
__attribute__((weak)) void* CMemoryMgr::Realloc(void* p,
                                                unsigned long n) {
    return std::realloc(p, n);
}
__attribute__((weak)) void* CMemoryMgr::Calloc(unsigned long a,
                                               unsigned long b) {
    return std::calloc(a, b);
}
__attribute__((weak)) void CMemoryMgr::Shutdown() { Log("memShutdown"); }
__attribute__((weak)) void CText::Load(uint8) {
    textLoadCount++; Log("textLoad");
}
__attribute__((weak)) void CText::Unload(uint8) {
    textUnloadCount++; Log("textUnload");
}
__attribute__((weak)) void
CControllerConfigManager::MakeControllerActionsBlank() {
    Log("makeBlank");
}
__attribute__((weak)) void
CControllerConfigManager::InitDefaultControlConfiguration() {
    Log("initDefault");
}
__attribute__((weak)) void
CControllerConfigManager::InitDefaultControlConfigMouse(
    const CMouseControllerState&, bool setOrder) {
    mouseSetOrderArg = setOrder; Log("initMouse");
}
__attribute__((weak)) void
CControllerConfigManager::InitDefaultControlConfigJoyPad(
    uint32 buttons) {
    joyPadButtonsArg = static_cast<int32>(buttons); Log("initJoyPad");
}
__attribute__((weak)) CMouseControllerState
CMousePointerStateHelper::GetMouseSetUp() {
    Log("getMouseSetUp");
    return CMouseControllerState{};
}
__attribute__((weak)) void RenderQueue::Initialize() {
    Log("rqInitialize");
}
__attribute__((weak)) void RenderQueue::Kill() { Log("rqKill"); }
__attribute__((weak)) void RenderQueue::Flush() {
    renderFlushCount++; Log("rqFlush");
}
__attribute__((weak)) bool RenderQueue::Process() {
    renderProcessCount++; Log("rqProcess");
    return true;
}
__attribute__((weak)) void MobileSettings::SetRendererDefaults() {
    Log("setRendererDefaults");
}
__attribute__((weak)) bool CTouchInterface::AnyWidgetsUsingAltBack() {
    return anyWidgetsAltBack;
}
__attribute__((weak)) void CTimer::Update() { timerUpdateCount++; }
__attribute__((weak)) void CTimer::StartUserPause() {
    startPauseCount++;
}
__attribute__((weak)) void CTimer::EndUserPause() { endPauseCount++; }
__attribute__((weak)) void CAEAudioHardware::PauseOpenAL(int pause) {
    pauseOpenALArg = pause; pauseOpenALCount++;
}
__attribute__((weak)) CPad* CPad::GetPad(int32) { return &fakePad; }

// --- Strong inert stubs: unreversed externals ---
int32 RsEventHandler(RsEvent event, void* param) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "rs%d", static_cast<int32>(event));
    Log(buf);
    if (event == rsCAMERASIZE && param)
        std::memcpy(lastCameraSize, param, sizeof(lastCameraSize));
    return rsEventResult[static_cast<int32>(event)];
}
int32 RsPadEventHandler(RsEvent event, void* param) {
    padEventTypes[padEventCount] = static_cast<int32>(event);
    padEventIds[padEventCount++] = *static_cast<uint32*>(param);
    return 1;
}
void RsMouseSetPos(RwV2d* pos) {
    lastMousePos[0] = pos->x; lastMousePos[1] = pos->y;
    Log("mousePos");
}
int32 RwCameraBeginUpdate(RwCamera* camera) {
    rwCameraBeginArg = camera;
    return rwCameraBeginResult;
}
void RwCameraShowRaster(RwCamera*, void*, uint32) { Log("showRaster"); }
uint32 OS_TimeMS() { return osTimeMs; }
double OS_TimeAccurate() { return 2.5; }
int32 OS_SystemCheckPause(int32 timeout) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "checkPause%d", timeout);
    Log(buf);
    return timeout == 10 ? systemCheckPauseResult : 0;
}
void updateUsage(bool active) { Log(active ? "usageOn" : "usageOff"); }
int32 DoGameRestart() { Log("doRestart"); return doGameRestartResult; }
void DoGameState() {
    Log("doGameState");
    if (doGameStateSetsQuit)
        RsQuit() = 1;
}
void SCCloudSaveStateUpdate() { Log("cloudSave"); }
void LIB_InputUpdate(int32) { Log("inputUpdate"); }
void LIB_PointerGetCoordinates(int32, int32* x, int32* y, float*) {
    *x = 11; *y = 22; Log("pointerCoords");
}
int32 OS_LanguageUserSelected() { Log("osLanguage"); return osLanguage; }
void Menu_LoadSettings() { Log("menuLoadSettings"); }
void LoadTelemetry() { Log("loadTelemetry"); }
void InitProfileData() { Log("initProfile"); }
void EnterGameFromSC() { Log("enterGame"); }
void SaveGameForPause(eSaveTypes type, char*) {
    saveGameType = static_cast<int32>(type); Log("saveForPause");
}
CPed* FindPlayerPed(int32) { return findPlayerPedResult; }
void OS_ScreenSetResolution(uint32 w, uint32 h) {
    screenRes[0] = w; screenRes[1] = h; Log("setResolution");
}
int32 OS_ServiceAppCommand(const char* command, const char*) {
    serviceAppCommandArg = command;
    return serviceAppCommandResult;
}
bool OS_ThreadIsRunning(void*) {
    Log("isRunning");
    if (threadRunningCount > 0) {
        int v = threadRunningQueue[0];
        std::memmove(threadRunningQueue, threadRunningQueue + 1,
                     sizeof(int) * 7);
        threadRunningCount--;
        return v != 0;
    }
    return true;
}
void OS_ThreadSleep(int32 ms) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "sleep%d", ms);
    Log(buf);
}
void OS_ThreadClose(void*) { Log("threadClose"); }
void OS_ThreadUnmakeCurrent() { Log("unmakeCurrent"); }
void OS_ThreadMakeCurrent() { Log("makeCurrent"); }
void* OS_ThreadLaunch(uint32 (*func)(void*), void*, uint32 stackSize,
                      const char* name, int32 field,
                      OSThreadPriority priority) {
    launchedFunc = reinterpret_cast<void*>(func);
    launchedName = name;
    launchedStack = stackSize;
    launchedField = field;
    launchedPriority = static_cast<int32>(priority);
    Log("threadLaunch");
    return reinterpret_cast<void*>(static_cast<uintptr_t>(0x1234));
}
void OS_ThreadWait(void*) { Log("threadWait"); }
void OS_MutexObtain(void*) { Log("mutexObtain"); }
void OS_MutexRelease(void*) { Log("mutexRelease"); }
bool OS_GamepadIsConnected(uint32, OSGamepadType* type) {
    if (type && gamepadConnected)
        *type = gamepadTypeOut;
    return gamepadConnected;
}
bool OS_GamepadButton(uint32, uint32 button) {
    return gamepadButtons[button];
}
float OS_GamepadAxis(uint32, uint32 axis) { return gamepadAxes[axis]; }
extern "C" int mpg123_init() { Log("mpgInit"); return 0; }
extern "C" void mpg123_exit() { Log("mpgExit"); }

// Fake RW string/memory funcs for psPathnameCreate/Destroy.
static char* FakeStrcpy(char* d, const char* s) {
    return std::strcpy(d, s);
}
static char* FakeStrchr(const char* s, int32 c) {
    return const_cast<char*>(std::strchr(s, c));
}
static unsigned long FakeStrlen(const char* s) {
    return std::strlen(s);
}
static void FakeRwFree(void* p) { rwFreeArg = p; std::free(p); }

static void ResetLog() { log_.clear(); }

int main() {
    // Trivial stubs / constants.
    CHECK(!PlayerDrivingCar());
    CHECK(!IsCarTurret());
    psErrorMessage("x");
    psWarningMessage("x");
    psMouseSetVisibility(1);
    psDebugMessageHandler(rwDEBUGERROR, "x");
    psTerminate();
    CHECK(psGrabScreen(nullptr) == nullptr);
    CHECK(psPathGetSeparator() == '\\');
    CHECK(psInstallFileSystem() == 1);
    CHECK(psNativeTextureSupport() == 1);
    CHECK(psAlwaysOnTop(1) == 0);
    CHECK(IsForegroundApp());
    CHECK(psSelectDevice() == 1);
    CHECK(GetBestRefreshRate(1920, 1080, 32) == 60);
    osTimeMs = 4242;
    CHECK(psTimer() == 4242);

    // psCameraBeginUpdate ignores its argument (quirk).
    auto* scene = reinterpret_cast<GlobalScene*>(sceneBuf_storage);
    scene->camera = reinterpret_cast<RwCamera*>(
        static_cast<uintptr_t>(0xBEEF));
    rwCameraBeginResult = 1;
    ResetLog();
    CHECK(psCameraBeginUpdate(nullptr) == 1);
    CHECK(rwCameraBeginArg == scene->camera);
    CHECK(log_.empty());
    rwCameraBeginResult = 0;
    CHECK(psCameraBeginUpdate(nullptr) == 0);
    CHECK(log_ == "rs38;"); // rsACTIVATE

    ResetLog();
    psCameraShowRaster(nullptr);
    CHECK(log_ == "showRaster;");

    // psPathnameCreate/Destroy through RwGlobals func tables.
    auto** strFuncs = reinterpret_cast<void**>(engineBuf + 0x1D0);
    strFuncs[2] = reinterpret_cast<void*>(&FakeStrcpy);  // +0x10
    strFuncs[7] = reinterpret_cast<void*>(&FakeStrchr);  // +0x38
    strFuncs[10] = reinterpret_cast<void*>(&FakeStrlen); // +0x50
    auto** memFuncs = reinterpret_cast<void**>(engineBuf + 0x248);
    memFuncs[1] = reinterpret_cast<void*>(&FakeRwFree);  // rwfree
    char* path = psPathnameCreate("data/maps/a/b.txt");
    CHECK(path && std::strcmp(path, "data\\maps\\a\\b.txt") == 0);
    psPathnameDestroy(path);
    CHECK(rwFreeArg == path);
    rwFreeArg = nullptr;
    psPathnameDestroy(nullptr);
    CHECK(rwFreeArg == nullptr);

    RwMemoryFunctions* mf = psGetMemoryFunctions();
    CHECK(mf == psGetMemoryFunctions());
    CHECK(mf->rwmalloc == &CMemoryMgr::Malloc);
    CHECK(mf->rwfree == &CMemoryMgr::Free);
    CHECK(mf->rwrealloc == &CMemoryMgr::Realloc);
    CHECK(mf->rwcalloc == &CMemoryMgr::Calloc);

    // Foreground helpers.
    WasForegroundApp = 1;
    CHECK(WasForegroundAppLastFrame());
    CHECK(!HasAppJustRegainedForeground());
    WasForegroundApp = 0;
    CHECK(!WasForegroundAppLastFrame());
    CHECK(HasAppJustRegainedForeground());

    // GetVideoCardName: stride 0x50, no bounds check.
    GcurSel = 0;
    const char* name0 = GetVideoCardName();
    CHECK(name0[0] == '\0');
    GcurSel = 3;
    CHECK(GetVideoCardName() - name0 == 3 * 0x50);
    GcurSel = 0;

    AnisoAvailable = true;
    CheckAniso();
    CHECK(!AnisoAvailable);
    ResetLog();
    UpdateInput();
    CHECK(log_ == "inputUpdate;");

    Femm().m_PrefsMobileEffects = 7;
    CHECK(GetMobileEffectSetting() == 7);

    // InitialiseLanguage mapping (jump table TERAMATI).
    struct { int32 os; int32 lang; } cases[] = {
        {4, 4}, {5, 4}, {6, 1}, {7, 1}, {8, 2}, {9, 0}, {10, 3},
        {11, 5}, {12, 0}, {13, 0}, {14, 6}, {0, 0}, {99, 0},
    };
    ForceGermanBuild = false;
    for (auto c : cases) {
        osLanguage = c.os;
        textLoadCount = textUnloadCount = 0;
        InitialiseLanguage();
        CHECK(Femm().OS_Language == c.os);
        CHECK(static_cast<int32>(Femm().m_PrefsKeyboardLanguage) ==
              c.lang);
        CHECK(Femm().m_PrefsLanguage == c.lang);
        CHECK(*reinterpret_cast<int32*>(mobileSettingsBuf_storage + 0x2B8) ==
              c.lang);
        CHECK(textLoadCount == 1 && textUnloadCount == 1);
    }
    // ForceGermanBuild overrides to German but the OS query
    // still runs (quirk).
    ForceGermanBuild = true;
    osLanguage = 6;
    ResetLog();
    InitialiseLanguage();
    CHECK(log_.find("osLanguage;") == 0);
    CHECK(Femm().OS_Language == 8);
    CHECK(Femm().m_PrefsLanguage == LANGUAGE_GERMAN);
    ForceGermanBuild = false;

    // psInitialize.
    auto* ps = reinterpret_cast<psGlobalType*>(psGlobalBuf_storage);
    ps->fullScreen = 9;
    ps->lastMousePos[0] = 3.0f;
    ps->lastMousePos[1] = 4.0f;
    ps->lastRenderTime = 777;
    gGameState = 5;
    EnterGameFromSCFunc = nullptr;
    osLanguage = 8;
    textLoadCount = textUnloadCount = 0;
    ResetLog();
    CHECK(psInitialize() == 1);
    CHECK(ps->fullScreen == 0);
    CHECK(ps->lastMousePos[0] == 0.0f && ps->lastMousePos[1] == 0.0f);
    CHECK(ps->lastRenderTime == 777); // untouched (quirk)
    CHECK(*reinterpret_cast<void**>(rsGlobalBuf_storage + 0x18) ==
          static_cast<void*>(ps));
    CHECK(gGameState == 0);
    CHECK(EnterGameFromSCFunc == &EnterGameFromSC);
    CHECK(textLoadCount == 1 && textUnloadCount == 2);
    CHECK(log_.find("menuLoadSettings;loadTelemetry;initProfile;") !=
          std::string::npos);

    // OS_ApplicationInitialize.
    ResetLog();
    serviceAppCommandResult = 1;
    CHECK(OS_ApplicationInitialize(1, nullptr));
    CHECK(log_.find("setResolution") == std::string::npos);
    CHECK(ForceGermanBuild);
    CHECK(std::strcmp(serviceAppCommandArg, "ForceGermanBuild") == 0);
    serviceAppCommandResult = 0;
    CHECK(OS_ApplicationInitialize(2, nullptr));
    CHECK(screenRes[0] == 0x500 && screenRes[1] == 0x2D0);
    CHECK(!ForceGermanBuild);

    // OS_ApplicationStartup: rsINITIALIZE failure.
    std::memset(rsEventResult, 0, sizeof(rsEventResult));
    ResetLog();
    CHECK(!OS_ApplicationStartup(0, 0, 0, nullptr));
    CHECK(log_ == "mpgInit;rs24;");

    // Success path with a fake render queue.
    alignas(16) static unsigned char rqBuf[sizeof(RenderQueue)];
    static char queueMem[0x1000];
    renderQueue = reinterpret_cast<RenderQueue*>(rqBuf);
    std::memset(rqBuf, 0, sizeof(rqBuf));
    renderQueue->multiThread = false;
    renderQueue->useMutex = true;
    renderQueue->commandMutex =
        reinterpret_cast<void*>(static_cast<uintptr_t>(0x99));
    renderQueue->queueStart = queueMem;
    renderQueue->queueEnd = queueMem + 0x1000;
    renderQueue->mainPointer = queueMem;
    renderQueue->mainWorkPointer = queueMem;
    Femm().m_ControlMethod = 0;
    rsEventResult[rsINITIALIZE] = 1;
    rsEventResult[rsRWINITIALIZE] = 1;
    renderFlushCount = renderProcessCount = 0;
    ResetLog();
    CHECK(OS_ApplicationStartup(0, 0, 0, nullptr));
    CHECK(WaitForApplicationInit == 1);
    CHECK(*reinterpret_cast<int32*>(queueMem) == rqInit);
    CHECK(renderQueue->curQueueingCommand == rqInit);
    CHECK(renderQueue->mainPointer == queueMem + 4);
    CHECK(renderQueue->mainWorkPointer == queueMem + 4);
    CHECK(renderProcessCount == 1);
    CHECK(renderFlushCount == 1); // only the unconditional Flush
    CHECK(joyPadButtonsArg == 0x20);
    CHECK(mouseSetOrderArg);
    CHECK(log_.find("mutexObtain;") < log_.find("mutexRelease;"));
    CHECK(log_.find("setRendererDefaults;rs21;") !=
          std::string::npos);

    // rsRWINITIALIZE failure sends rsTERMINATE.
    rsEventResult[rsRWINITIALIZE] = 0;
    renderQueue->mainPointer = queueMem;
    renderQueue->mainWorkPointer = queueMem;
    ResetLog();
    CHECK(!OS_ApplicationStartup(0, 0, 0, nullptr));
    CHECK(log_.find("rs21;rs25;") != std::string::npos);
    rsEventResult[rsRWINITIALIZE] = 1;

    // OS_ApplicationTick: launch, wait, running, dead.
    mainThread = nullptr;
    threadRunningQueue[0] = 0;
    threadRunningQueue[1] = 1;
    threadRunningCount = 2;
    ResetLog();
    CHECK(OS_ApplicationTick(0.016f));
    CHECK(mainThread != nullptr);
    CHECK(launchedFunc ==
          reinterpret_cast<void*>(&MainGameFunc));
    CHECK(std::strcmp(launchedName, "MainThread") == 0);
    CHECK(launchedStack == 1 && launchedField == 1);
    CHECK(launchedPriority == 2); // OSTP_HIGH
    CHECK(log_.find("sleep1000;") != std::string::npos);
    threadRunningQueue[0] = 1;
    threadRunningCount = 1;
    ResetLog();
    CHECK(OS_ApplicationTick(0.0f));
    CHECK(log_.find("sleep5000;") != std::string::npos);
    threadRunningQueue[0] = 0;
    threadRunningCount = 1;
    ResetLog();
    CHECK(!OS_ApplicationTick(0.0f));
    CHECK(log_.find("threadClose;mpgExit;") != std::string::npos);
    CHECK(mainThread != nullptr); // not nulled (quirk)
    mainThread = nullptr;

    // OS_ApplicationEvent.
    RsQuit() = 0;
    ResetLog();
    OS_ApplicationEvent(OSET_RequestExit, nullptr);
    CHECK(RsQuit() == 1);
    CHECK(log_ == "threadWait;");
    DoLowMemoryCleanup = false;
    OS_ApplicationEvent(OSET_LowMemory, nullptr);
    CHECK(DoLowMemoryCleanup);
    ResetLog();
    OS_ApplicationEvent(OSET_KeyboardDown, nullptr);
    OS_ApplicationEvent(static_cast<OSEventType>(99), nullptr);
    CHECK(log_.empty());

    // Pause: clean state sets bPendingPause.
    std::memset(&fakePad, 0, sizeof(fakePad));
    std::memset(mobileMenuBuf_storage, 0, sizeof(mobileMenuBuf_storage));
    cutsceneRunning = cutsceneHack = false;
    anyWidgetsAltBack = false;
    findPlayerPedResult =
        reinterpret_cast<CPed*>(static_cast<uintptr_t>(0x1));
    bPendingPause = false;
    pauseOpenALCount = startPauseCount = 0;
    OS_ApplicationEvent(OSET_Pause, nullptr);
    CHECK(saveGameType == 3); // eExitSave
    CHECK(startPauseCount == 1);
    CHECK(bPendingPause);
    CHECK(pauseOpenALCount == 1 && pauseOpenALArg == 1);
    // Pause: menu open -> no pending pause.
    *reinterpret_cast<int32*>(mobileMenuBuf_storage + 0x24) = 1;
    bPendingPause = false;
    OS_ApplicationEvent(OSET_Pause, nullptr);
    CHECK(!bPendingPause);
    // Pause: controls disabled -> checks skipped entirely.
    *reinterpret_cast<int32*>(mobileMenuBuf_storage + 0x24) = 0;
    fakePad.DisablePlayerControls = 1;
    OS_ApplicationEvent(OSET_Pause, nullptr);
    CHECK(!bPendingPause);
    fakePad.DisablePlayerControls = 0;

    // Resume.
    timerUpdateCount = endPauseCount = 0;
    OS_ApplicationEvent(OSET_Resume, nullptr);
    CHECK(timerUpdateCount == 1 && endPauseCount == 1);
    CHECK(pauseOpenALArg == 0);
    *reinterpret_cast<int32*>(mobileMenuBuf_storage + 0x24) = 2;
    OS_ApplicationEvent(OSET_Resume, nullptr);
    CHECK(endPauseCount == 1); // menu open: no EndUserPause
    *reinterpret_cast<int32*>(mobileMenuBuf_storage + 0x24) = 0;

    // MainGameFunc: quit already set, no restart.
    SetRsScreen(800, 600);
    RsQuit() = 1;
    RwInitialized = 0;
    doGameRestartResult = 0;
    renderFlushCount = 0;
    ResetLog();
    CHECK(MainGameFunc(nullptr) == 0);
    CHECK(lastCameraSize[0] == 0 && lastCameraSize[1] == 800 &&
          lastCameraSize[2] == 600);
    CHECK(lastMousePos[0] == 400.0f && lastMousePos[1] == 300.0f);
    CHECK(RwInitialized == 1);
    CHECK(log_.find("rs0;mousePos;doRestart;rs22;rs25;rqFlush;"
                    "rqKill;memShutdown;") != std::string::npos);

    // MainGameFunc: one frame, pause-check path, gGameState==9
    // skips LIB_InputUpdate.
    RsQuit() = 0;
    doGameStateSetsQuit = true;
    gGameState = 9;
    systemCheckPauseResult = 1;
    ResetLog();
    CHECK(MainGameFunc(nullptr) == 0);
    CHECK(log_.find("checkPause10;usageOff;checkPause-1;usageOn;") !=
          std::string::npos);
    CHECK(log_.find("inputUpdate") == std::string::npos);
    CHECK(log_.find("pointerCoords;doGameState;cloudSave;") !=
          std::string::npos);
    CHECK(Femm().WinMousePosX == 11 && Femm().WinMousePosY == 22);
    // gGameState != 9 runs UpdateInput; usage timer path.
    RsQuit() = 0;
    gGameState = 0;
    systemCheckPauseResult = 0;
    osTimeMs = 1000000;
    ResetLog();
    CHECK(MainGameFunc(nullptr) == 0);
    CHECK(log_.find("inputUpdate;") != std::string::npos);
    CHECK(log_.find("usageOff;") != std::string::npos);
    doGameStateSetsQuit = false;

    // DoesPadHaveInput.
    gamepadConnected = false;
    CHECK(!DoesPadHaveInput(0));
    gamepadConnected = true;
    std::memset(gamepadButtons, 0, sizeof(gamepadButtons));
    std::memset(gamepadAxes, 0, sizeof(gamepadAxes));
    CHECK(!DoesPadHaveInput(0));
    gamepadButtons[12] = true;
    CHECK(DoesPadHaveInput(0));
    gamepadButtons[12] = false;
    gamepadAxes[0x40] = 0.4f; // threshold is strict >
    CHECK(!DoesPadHaveInput(0));
    gamepadAxes[0x45] = -0.41f;
    CHECK(DoesPadHaveInput(0));
    std::memset(gamepadAxes, 0, sizeof(gamepadAxes));

    // CapturePad: generic mapping incl. skipped 0x800 bit.
    gamepadTypeOut = OSGT_Generic;
    MarketingControllerEnabled = false;
    hackNextTick = false;
    mapPadOneToPadTwo = 0;
    Controls().m_bJoyJustInitialised = false;
    Controls().m_OldJoyState = 0;
    Controls().m_NewJoyState = 0x1234;
    std::memset(gamepadButtons, 0, sizeof(gamepadButtons));
    gamepadButtons[1] = gamepadButtons[8] = gamepadButtons[10] = true;
    gamepadAxes[0x40] = 0.5f;
    gamepadAxes[0x41] = -0.25f;
    gamepadAxes[0x42] = 0.1f;
    gamepadAxes[0x43] = 0.5f;
    gamepadAxes[0x44] = 0.8f;  // trigger bit 0x40
    gamepadAxes[0x45] = 0.75f; // strict >, no bit
    std::memset(&fakePad, 0, sizeof(fakePad));
    padEventCount = 0;
    CHECK(CapturePad(0) == 1);
    CHECK(Controls().m_OldJoyState == 0x1234);
    CHECK(Controls().m_NewJoyState == (0x01 | 0x40 | 0x1000 | 0x8000));
    CHECK(GamepadType == OSGT_Generic);
    CHECK(leftStickPos[0].x == 0.5f && rightStickPos[0].y == 0.5f);
    // Generic deadzone 0.05: all four sticks written, Y negated.
    CHECK(fakePad.PCTempJoyState.LeftStickX == 64);
    CHECK(fakePad.PCTempJoyState.LeftStickY == -32);
    CHECK(fakePad.PCTempJoyState.RightStickX == 12); // 0.1*128 trunc
    CHECK(fakePad.PCTempJoyState.RightStickY == -64);
    CHECK(padEventCount == 3);
    CHECK(padEventTypes[0] == 32 && padEventTypes[1] == 32 &&
          padEventTypes[2] == 31); // up, up, down (quirk)
    CHECK(padEventIds[0] == 0 && padEventIds[2] == 0);

    // Xbox360 deadzone 0.3: small deflections leave state alone.
    gamepadTypeOut = OSGT_Xbox360;
    gamepadAxes[0x40] = 0.2f;
    gamepadAxes[0x41] = 0.31f;
    std::memset(&fakePad, 0, sizeof(fakePad));
    fakePad.PCTempJoyState.LeftStickX = 99;
    CapturePad(0);
    CHECK(fakePad.PCTempJoyState.LeftStickX == 99);
    CHECK(fakePad.PCTempJoyState.LeftStickY ==
          static_cast<int16>(0.31f * 128.0f));

    // XperiaPlay mapping: 6 buttons only.
    gamepadTypeOut = OSGT_XperiaPlay;
    std::memset(gamepadButtons, 0, sizeof(gamepadButtons));
    gamepadButtons[0] = gamepadButtons[6] = gamepadButtons[5] = true;
    CapturePad(0);
    CHECK(Controls().m_NewJoyState == (0x02 | 0x10));

    // Just-initialised zeroes both states first.
    Controls().m_bJoyJustInitialised = true;
    Controls().m_OldJoyState = Controls().m_NewJoyState = 0x777;
    gamepadConnected = false;
    CapturePad(0);
    CHECK(!Controls().m_bJoyJustInitialised);
    CHECK(Controls().m_OldJoyState == 0);
    CHECK(Controls().m_NewJoyState == 0);
    CHECK(GamepadType == static_cast<OSGamepadType>(-1));

    // Marketing controller: capture skipped, New state stale.
    gamepadConnected = true;
    MarketingControllerEnabled = true;
    Controls().m_NewJoyState = 0x55;
    CapturePad(0);
    CHECK(Controls().m_OldJoyState == 0x55);
    CHECK(Controls().m_NewJoyState == 0x55);
    MarketingControllerEnabled = false;

    // hackNextTick forces bit 0 and clears itself.
    hackNextTick = true;
    gamepadConnected = false;
    CapturePad(0);
    CHECK(!hackNextTick);
    CHECK(Controls().m_NewJoyState == 1);

    // Pad remapping: events 2/3 and stick reads use pad 1.
    mapPadOneToPadTwo = 1;
    gamepadConnected = true;
    gamepadTypeOut = OSGT_Generic;
    gamepadAxes[0x40] = 1.0f;
    leftStickPos[1].x = -1.0f; // stale pad-1 value is what is read
    std::memset(&fakePad, 0, sizeof(fakePad));
    padEventCount = 0;
    CapturePad(0);
    CHECK(padEventIds[0] == 0 && padEventIds[1] == 1 &&
          padEventIds[2] == 1);
    CHECK(fakePad.PCTempJoyState.LeftStickX == -128);
    mapPadOneToPadTwo = 0;

    if (failures == 0)
        std::printf("test_osw: all checks passed\n");
    return failures ? 1 : 0;
}
