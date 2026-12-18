// Osw — win/osw.cpp free functions, reversed from the arm64
// disassembly/DWARF/relocations of the locked target
// (0x70A7C4..0x70B7B0). Status: reversed, NOT verified.
// See Osw.h for conflicts/dedupe notes. Claims TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.

#include "Osw.h"

#include <cmath>
#include <cstdlib>

#include "../Animation/CutsceneMgr.h" // CCutsceneMgr statics
#include "../Audio/AEAudioHardware.h" // CAEAudioHardware, AEAudioHardware
#include "../HUD/MenuManager.h"       // CMenuManager, FrontEndMenuManager,
                                      // CControllerConfigManager,
                                      // ControlsManager, CPad, LANGUAGE
#include "../Renderer/RenderQueue.h"  // RenderQueue, renderQueue, rqInit
#include "MemoryMgr.h"                // CMemoryMgr
#include "MousePointerStateHelper.h"  // CMousePointerStateHelper, global
#include "Text.h"                     // CText, TheText
#include "Timer.h"                    // CTimer

// Definisi storage TU ini (Scene @ 0xC9B370, 16 B .bss
// {RpWorld* world; RwCamera* camera}): sebelumnya hanya
// extern di semua TU, sehingga referensi rev mengikat objek
// libGTASA.so asli dan rev_Scene adapter tidak ada.
GlobalScene Scene;
// Definisi storage TU ini (audit adapter dua-sisi):
// sebelumnya hanya extern di semua TU, sehingga referensi
// rev mengikat objek libGTASA.so asli dan rev_<nama>
// adapter tidak ada. Ukuran/alamat/init symtab+.data asli
// persis (TERAMATI); .bss nol.
uint32 gGameState asm("gGameState"); // 0xD3D640 .bss

// --- Local mirrors of types whose canonical headers cannot be
// included here (see Osw.h). Layouts/values DWARF TERAMATI. ---

// RsEvent (skeleton.h:98). Only values this TU sends are named;
// full DWARF list is sequential rsCAMERASIZE=0..rsSETMEMORYFUNCS=39.
enum RsEvent : int32 {
    rsCAMERASIZE = 0,
    rsRWINITIALIZE = 21,
    rsRWTERMINATE = 22,
    rsINITIALIZE = 24,
    rsTERMINATE = 25,
    rsPADBUTTONDOWN = 31,
    rsPADBUTTONUP = 32,
    rsACTIVATE = 38,
};

// RsGlobalType (skeleton.h:158, size 0x50). Member names DWARF
// (screenWidth/screenHeight; Skeleton.h spells maximum*).
struct RsInputDeviceMirror { // size 0x10, opaque here
    int32 inputDeviceType;   // 0x00
    int32 attached;          // 0x04
    void* inputEventHandler; // 0x08
};
struct RsGlobalType {
    const char* appName;          // 0x00
    int32 screenWidth;            // 0x08
    int32 screenHeight;           // 0x0C
    int32 maxFPS;                 // 0x10
    int32 quit;                   // 0x14 RwBool
    void* ps;                     // 0x18
    RsInputDeviceMirror keyboard; // 0x20
    RsInputDeviceMirror mouse;    // 0x30
    RsInputDeviceMirror pad;      // 0x40
};
VALIDATE_SIZE(RsGlobalType, 0x50);
VALIDATE_OFFSET(RsGlobalType, screenWidth, 0x08);
VALIDATE_OFFSET(RsGlobalType, quit, 0x14);
VALIDATE_OFFSET(RsGlobalType, ps, 0x18);
extern RsGlobalType RsGlobal asm("RsGlobal"); // 0xC9B320

struct RwV2d; // batypes.h, size 0x08 (RsMouseSetPos param only)

// RwStringFunctions (size 0x78, DWARF members TERAMATI); only
// vecStrcpy/vecStrchr/vecStrlen are used by this TU.
struct RwStringFunctions {
    void* vecSprintf;  // 0x00
    void* vecVsprintf; // 0x08
    char* (*vecStrcpy)(char*, const char*);        // 0x10
    void* vecStrncpy;                              // 0x18
    void* vecStrcat;                               // 0x20
    void* vecStrncat;                              // 0x28
    void* vecStrrchr;                              // 0x30
    char* (*vecStrchr)(const char*, int32);        // 0x38
    void* vecStrcmp;                               // 0x40
    void* vecStricmp;                              // 0x48
    unsigned long (*vecStrlen)(const char*);       // 0x50 size_t
    void* vecStrupr;                               // 0x58
    void* vecStrlwr;                               // 0x60
    void* vecStrtok;                               // 0x68
    void* vecSscanf;                               // 0x70
};
VALIDATE_SIZE(RwStringFunctions, 0x78);
VALIDATE_OFFSET(RwStringFunctions, vecStrcpy, 0x10);
VALIDATE_OFFSET(RwStringFunctions, vecStrchr, 0x38);
VALIDATE_OFFSET(RwStringFunctions, vecStrlen, 0x50);

// RwGlobals (size 0x288, DWARF TERAMATI); only stringFuncs
// (+0x1D0) and memoryFuncs (+0x248) are reached here.
struct RwGlobals {
    unsigned char pad000[0x1D0];
    RwStringFunctions stringFuncs;   // 0x1D0
    unsigned char pad248[0x248 - 0x1D0 - 0x78];
    RwMemoryFunctions memoryFuncs;   // 0x248
    unsigned char pad268[0x288 - 0x248 - 0x20];
};
VALIDATE_SIZE(RwGlobals, 0x288);
VALIDATE_OFFSET(RwGlobals, stringFuncs, 0x1D0);
VALIDATE_OFFSET(RwGlobals, memoryFuncs, 0x248);
extern RwGlobals* RwEngineInstance asm("RwEngineInstance"); // 0x89A358

// OSGamepadType (OSGamepad.h:28; canonical copy in HUD/HID.h,
// which cannot be included with MenuManager.h). Values TERAMATI.
enum OSGamepadType : int32 {
    OSGT_Xbox360 = 0,
    OSGT_XperiaPlay = 1,
    OSGT_60beat = 2,
    OSGT_Gamestop = 3,
    OSGT_Moga = 4,
    OSGT_Generic = 5,
    OSGT_Nyko = 6,
    OSGT_MogaPro = 7,
    OSGT_PS3 = 8,
    OSGT_IOSExtended = 9,
    OSGT_IOSSimple = 10,
    OSGT_IOSMicro = 11,
    OSGT_AmazonRemote = 12,
    OSGT_AmazonGamepad = 13,
    OSGT_AndroidTV = 14,
};

// OSThreadPriority (OSThread.h:14, DWARF TERAMATI).
enum OSThreadPriority : int32 {
    OSTP_LOW = 0,
    OSTP_NORMAL = 1,
    OSTP_HIGH = 2,
    OSTP_MAX = 3,
};

// eSaveTypes (DWARF enumerators TERAMATI, incl. the original
// "eTeminateSave" spelling).
enum eSaveTypes : int32 {
    eCheckpointSave = 0,
    eAutoSave = 1,
    eTeminateSave = 2,
    eExitSave = 3,
    eOddjobSave = 4,
    eStartmissionSave = 5,
    eNormalSave = 6,
};

class CPed; // FindPlayerPed result, null-checked only

// MobileSettings (canonical HUD/MobileSettings.h cannot be
// included here). settings[MS_Language=17].value is at
// +0x2B8 (17*0x28+0x10, TERAMATI).
class MobileSettings {
public:
    static void SetRendererDefaults(); // 0x36AC88
};
extern unsigned char MobileSettings_settings[]
    asm("_ZN14MobileSettings8settingsE"); // 0x8BEB38

// CTouchInterface (canonical HUD/TouchInterface.h cannot be
// included here).
class CTouchInterface {
public:
    static bool AnyWidgetsUsingAltBack(); // 0x371B84
};

// gMobileMenu (canonical HUD/MobileMenu.h cannot be included
// here; screenStack/pendingScreen are protected there anyway).
// Offsets TERAMATI: screenStack.numEntries +0x24,
// pendingScreen +0x30, m_WantsToRestartGame +0x6C.
extern unsigned char gMobileMenu[] asm("gMobileMenu"); // 0x8BE780
static int32 MobileMenuScreenCount() {
    return *reinterpret_cast<const int32*>(gMobileMenu + 0x24);
}
static void* MobileMenuPendingScreen() {
    return *reinterpret_cast<void* const*>(gMobileMenu + 0x30);
}
static bool MobileMenuWantsRestart() {
    return gMobileMenu[0x6C] != 0;
}

// --- External globals (types/addresses DWARF/nm TERAMATI) ---
extern bool ForceGermanBuild;          // 0xD2D634
extern int32 WasForegroundApp;         // 0xD3D66C RwBool
extern int32 GcurSel;                  // 0xD3D670 RwInt32
extern bool AnisoAvailable;            // 0xD2855C
extern uint32 gGameState;              // 0xD3D640
extern int32 RwInitialized;            // 0xD3D668 RwBool
extern void* mainThread;               // 0xD3DC30 OSThreadHandle
extern void (*EnterGameFromSCFunc)();  // undefined in target (U)
extern int32 WaitForApplicationInit;   // 0xD2D630
extern bool DoLowMemoryCleanup;        // 0xD2D635
extern bool bPendingPause;             // 0xD3D664
extern bool MarketingControllerEnabled; // 0xD3DC38
extern OSGamepadType GamepadType;      // 0x88F868, .data
extern bool hackNextTick;              // 0xD3D6A4
struct OswV2d {
    float x, y;
};
extern OswV2d leftStickPos[2];  // 0xD3D674 RwV2d[2]
extern OswV2d rightStickPos[2]; // 0xD3D684 RwV2d[2]

// --- External functions (unreversed; mangling TERAMATI) ---
int32 RsEventHandler(RsEvent event, void* param);
int32 RsPadEventHandler(RsEvent event, void* param);
void RsMouseSetPos(RwV2d* pos);
int32 RwCameraBeginUpdate(RwCamera* camera); // RwBool
void RwCameraShowRaster(RwCamera* camera, void* raster,
                        uint32 flags);
uint32 OS_TimeMS();
double OS_TimeAccurate();
int32 OS_SystemCheckPause(int32 timeout);
void updateUsage(bool active);
int32 DoGameRestart();
void DoGameState();
void SCCloudSaveStateUpdate();
void LIB_InputUpdate(int32 mode);
void LIB_PointerGetCoordinates(int32 pointer, int32* x, int32* y,
                               float* pressure);
int32 OS_LanguageUserSelected();
void Menu_LoadSettings();
void LoadTelemetry();
void InitProfileData();
void EnterGameFromSC();
void SaveGameForPause(eSaveTypes type, char* name);
CPed* FindPlayerPed(int32 player);
void OS_ScreenSetResolution(uint32 width, uint32 height);
int32 OS_ServiceAppCommand(const char* command, const char* arg);
bool OS_ThreadIsRunning(void* thread);
void OS_ThreadSleep(int32 ms);
void OS_ThreadClose(void* thread);
void OS_ThreadUnmakeCurrent();
void OS_ThreadMakeCurrent();
void* OS_ThreadLaunch(uint32 (*func)(void*), void* param,
                      uint32 stackSize, const char* name,
                      int32 field, OSThreadPriority priority);
void OS_ThreadWait(void* thread);
void OS_MutexObtain(void* mutex);
void OS_MutexRelease(void* mutex);
bool OS_GamepadIsConnected(uint32 pad, OSGamepadType* type);
bool OS_GamepadButton(uint32 pad, uint32 button);
float OS_GamepadAxis(uint32 pad, uint32 axis);
extern "C" int mpg123_init();
extern "C" void mpg123_exit();

// --- Stubs / trivial platform answers ---

bool PlayerDrivingCar() { // 0x70A7C4
    return false;
}

bool IsCarTurret() { // 0x70A7CC
    return false;
}

void psErrorMessage(const char*) { // 0x70A804
}

void psWarningMessage(const char*) { // 0x70A808
}

int32 psCameraBeginUpdate(RwCamera*) { // 0x70A80C
    // Quirk: argument ignored, Scene.camera is used.
    if (RwCameraBeginUpdate(Scene.camera))
        return 1;
    RsEventHandler(rsACTIVATE, nullptr);
    return 0;
}

void psCameraShowRaster(RwCamera* camera) { // 0x70A84C
    RwCameraShowRaster(camera, nullptr, 0);
}

uint32 psTimer() { // 0x70A858
    return OS_TimeMS();
}

RwImage* psGrabScreen(RwCamera*) { // 0x70A85C
    return nullptr;
}

void psMouseSetVisibility(int32) { // 0x70A864
}

char* psPathnameCreate(const char* pathname) { // 0x70A868
    RwGlobals* engine = RwEngineInstance;
    char* copy = static_cast<char*>(
        CMemoryMgr::Malloc(engine->stringFuncs.vecStrlen(pathname) + 1));
    if (copy) {
        engine->stringFuncs.vecStrcpy(copy, pathname);
        // Quirk: '/' is rewritten to '\\' on mobile too.
        while (char* slash = engine->stringFuncs.vecStrchr(copy, '/'))
            *slash = '\\';
    }
    return copy;
}

void psPathnameDestroy(char* pathname) { // 0x70A900
    if (pathname)
        RwEngineInstance->memoryFuncs.rwfree(pathname);
}

char psPathGetSeparator() { // 0x70A91C
    return '\\';
}

RwMemoryFunctions* psGetMemoryFunctions() { // 0x70A924
    // Static initialised from CMemoryMgr thunks (relocations
    // TERAMATI: Malloc/Free/Realloc/Calloc in this order).
    static RwMemoryFunctions memFuncs = {
        &CMemoryMgr::Malloc, &CMemoryMgr::Free,
        &CMemoryMgr::Realloc, &CMemoryMgr::Calloc,
    };
    return &memFuncs;
}

int32 psInstallFileSystem() { // 0x70A930
    return 1;
}

int32 psNativeTextureSupport() { // 0x70A938
    return 1;
}

void psDebugMessageHandler(RwDebugType, const char*) { // 0x70A940
}

void InitialiseLanguage() { // 0x70AA60
    // Quirk: OS_LanguageUserSelected() is always called; its
    // result is discarded when ForceGermanBuild is set (the
    // forced value 8 maps to German below).
    int32 selected = OS_LanguageUserSelected();
    int32 osLanguage = ForceGermanBuild ? 8 : selected;
    // OS language -> LANGUAGE mapping (jump table TERAMATI);
    // anything unlisted (incl. 9/12/13) falls back to English.
    LANGUAGE language;
    switch (osLanguage) {
    case 6:
    case 7:
        language = LANGUAGE_FRENCH;
        break;
    case 8:
        language = LANGUAGE_GERMAN;
        break;
    case 10:
        language = LANGUAGE_ITALIAN;
        break;
    case 4:
    case 5:
        language = LANGUAGE_SPANISH;
        break;
    case 11:
        language = LANGUAGE_RUSSIAN;
        break;
    case 14:
        language = LANGUAGE_JAPANESE;
        break;
    default:
        language = LANGUAGE_ENGLISH;
        break;
    }
    FrontEndMenuManager.OS_Language = osLanguage;
    FrontEndMenuManager.m_PrefsKeyboardLanguage = language;
    FrontEndMenuManager.m_PrefsLanguage =
        static_cast<int8>(language);
    *reinterpret_cast<int32*>(MobileSettings_settings + 0x2B8) =
        static_cast<int32>(language) & 0xFF;
    TheText.Unload(0);
    TheText.Load(0);
}

int32 psInitialize() { // 0x70A944
    // lastRenderTime (+0x0C) is left untouched (quirk).
    PsGlobal.fullScreen = 0;
    PsGlobal.lastMousePos[0] = 0.0f;
    PsGlobal.lastMousePos[1] = 0.0f;
    RsGlobal.ps = &PsGlobal;
    InitialiseLanguage(); // inlined in the original
    gGameState = 0;
    Menu_LoadSettings();
    LoadTelemetry();
    InitProfileData();
    EnterGameFromSCFunc = &EnterGameFromSC;
    TheText.Unload(0); // second Unload, after Load (quirk)
    return 1;
}

void psTerminate() { // 0x70AB20
}

int32 psAlwaysOnTop(int32) { // 0x70AB24
    return 0;
}

bool IsForegroundApp() { // 0x70AB2C
    return true;
}

bool WasForegroundAppLastFrame() { // 0x70AB34
    return WasForegroundApp != 0;
}

bool HasAppJustRegainedForeground() { // 0x70AB4C
    return !WasForegroundAppLastFrame();
}

int32 GetBestRefreshRate(uint32, uint32, uint32) { // 0x70AB64
    return 60;
}

// GsubSysInfo: 16 entries x 0x50 (size 0x500, _ZL11GsubSysInfo
// TERAMATI).
static char GsubSysInfo[16][80];

const char* GetVideoCardName() { // 0x70AB6C
    return GsubSysInfo[GcurSel]; // no bounds check (quirk)
}

int32 psSelectDevice() { // 0x70AB90
    return 1;
}

void CheckAniso() { // 0x70AB98
    AnisoAvailable = false;
}

void UpdateInput() { // 0x70ABA8
    LIB_InputUpdate(1);
}

uint32 MainGameFunc(void* param) { // 0x70ABB0
    static double lastTime __attribute__((used));
    static uint32 lastUsageTime;
    // Seed quirk: low 32 bits of the local param slot address
    // (0 when param is null) plus truncated scaled time.
    void* paramSlot = param;
    uint32 seedBase = paramSlot
        ? static_cast<uint32>(
              reinterpret_cast<uintptr_t>(&paramSlot))
        : 0;
    ::srand(seedBase + static_cast<uint32>(
                OS_TimeAccurate() * 1234234234.0));
    struct CameraSize {
        int32 field0;
        int32 width;
        int32 height;
    } cameraSize = {0, RsGlobal.screenWidth, RsGlobal.screenHeight};
    RsEventHandler(rsCAMERASIZE, &cameraSize);
    RwInitialized = 1;
    for (;;) {
        OswV2d mousePos = {RsGlobal.screenWidth * 0.5f,
                           RsGlobal.screenHeight * 0.5f};
        RsMouseSetPos(reinterpret_cast<RwV2d*>(&mousePos));
        while (!RsGlobal.quit && !MobileMenuWantsRestart()) {
            lastTime = OS_TimeAccurate(); // written, never read
            (void)lastTime;
            if (OS_SystemCheckPause(10) & 1) {
                updateUsage(false);
                OS_SystemCheckPause(-1);
                updateUsage(true);
            } else {
                uint32 now = OS_TimeMS();
                if (now - lastUsageTime >= 0x7531) {
                    updateUsage(false);
                    lastUsageTime = now;
                }
            }
            if (gGameState != 9)
                UpdateInput(); // inlined in the original
            LIB_PointerGetCoordinates(
                0, &FrontEndMenuManager.WinMousePosX,
                &FrontEndMenuManager.WinMousePosY, nullptr);
            DoGameState();
            SCCloudSaveStateUpdate();
        }
        if (!(DoGameRestart() & 1))
            break;
    }
    RsEventHandler(rsRWTERMINATE, nullptr);
    RsEventHandler(rsTERMINATE, nullptr);
    renderQueue->Flush();
    RenderQueue::Kill();
    CMemoryMgr::Shutdown();
    return 0;
}

int32 GetMobileEffectSetting() { // 0x70AD80
    return FrontEndMenuManager.m_PrefsMobileEffects;
}

bool OS_ApplicationInitialize(int32 argc, const char**) { // 0x70AD90
    if (argc >= 2)
        OS_ScreenSetResolution(0x500, 0x2D0);
    ForceGermanBuild =
        (OS_ServiceAppCommand("ForceGermanBuild", "") & 1) != 0;
    return true;
}

bool OS_ApplicationStartup(int32, int32, int32,
                           const char**) { // 0x70ADDC
    mpg123_init();
    if (!RsEventHandler(rsINITIALIZE, nullptr))
        return false;
    ControlsManager.MakeControllerActionsBlank();
    ControlsManager.InitDefaultControlConfiguration();
    CMouseControllerState mouseState =
        MousePointerStateHelper.GetMouseSetUp();
    ControlsManager.InitDefaultControlConfigMouse(
        mouseState, FrontEndMenuManager.m_ControlMethod == 0);
    ControlsManager.InitDefaultControlConfigJoyPad(0x20);
    OS_ThreadMakeCurrent();
    RenderQueue::Initialize();
    WaitForApplicationInit = 1;
    // Inlined queueing of the rqInit command (no null check on
    // renderQueue, quirk): write opcode, advance cursor, then
    // atomically commit mainPointer up to mainWorkPointer.
    char* work = renderQueue->mainWorkPointer;
    renderQueue->curQueueingCommand = rqInit;
    *reinterpret_cast<int32*>(work) = rqInit;
    renderQueue->mainWorkPointer = work + 4;
    if (renderQueue->useMutex)
        OS_MutexObtain(renderQueue->commandMutex);
    __atomic_fetch_add(
        &renderQueue->mainPointer,
        renderQueue->mainWorkPointer - renderQueue->mainPointer,
        __ATOMIC_ACQ_REL);
    if (renderQueue->useMutex)
        OS_MutexRelease(renderQueue->commandMutex);
    if (!renderQueue->multiThread)
        renderQueue->Process();
    if (renderQueue->mainPointer + 0x400 > renderQueue->queueEnd)
        renderQueue->Flush();
    renderQueue->Flush();
    MobileSettings::SetRendererDefaults();
    if (RsEventHandler(rsRWINITIALIZE, nullptr))
        return true;
    RsEventHandler(rsTERMINATE, nullptr);
    return false;
}

bool OS_ApplicationTick(float) { // 0x70AF48, delta ignored
    if (mainThread) {
        if (OS_ThreadIsRunning(mainThread)) {
            OS_ThreadSleep(5000);
            return true;
        }
        OS_ThreadClose(mainThread);
        mpg123_exit();
        return false; // mainThread is NOT nulled (quirk)
    }
    OS_ThreadUnmakeCurrent();
    mainThread = OS_ThreadLaunch(&MainGameFunc, nullptr, 1,
                                 "MainThread", 1, OSTP_HIGH);
    while (!OS_ThreadIsRunning(mainThread))
        OS_ThreadSleep(1000);
    return true;
}

void OS_ApplicationEvent(OSEventType type, void*) { // 0x70AFEC
    switch (type) {
    case OSET_RequestExit:
        RsGlobal.quit = 1;
        OS_ThreadWait(mainThread);
        break;
    case OSET_Pause:
        SaveGameForPause(eExitSave, nullptr);
        CTimer::StartUserPause();
        if (CPad::GetPad(0)->DisablePlayerControls == 0 &&
            MobileMenuScreenCount() == 0 &&
            !CCutsceneMgr::ms_running &&
            !CCutsceneMgr::IntroTextIsActiveHack &&
            MobileMenuPendingScreen() == nullptr &&
            !CTouchInterface::AnyWidgetsUsingAltBack() &&
            FindPlayerPed(-1))
            bPendingPause = true;
        AEAudioHardware.PauseOpenAL(1);
        break;
    case OSET_Resume:
        OS_ThreadUnmakeCurrent();
        CTimer::Update();
        if (MobileMenuScreenCount() == 0 &&
            MobileMenuPendingScreen() == nullptr)
            CTimer::EndUserPause();
        AEAudioHardware.PauseOpenAL(0);
        break;
    case OSET_LowMemory:
        DoLowMemoryCleanup = true;
        break;
    default:
        break;
    }
}

bool DoesPadHaveInput(int32 pad) { // 0x70B120
    if (!OS_GamepadIsConnected(static_cast<uint32>(pad), nullptr))
        return false;
    for (uint32 button = 0; button <= 12; button++)
        if (OS_GamepadButton(static_cast<uint32>(pad), button) & 1)
            return true;
    for (uint32 axis = 0x40; axis <= 0x45; axis++)
        if (std::fabs(OS_GamepadAxis(static_cast<uint32>(pad),
                                     axis)) > 0.4f)
            return true;
    return false;
}

int32 CapturePad(uint32 pad) { // 0x70B2CC
    struct {
        OSGamepadType type;
        uint32 pad;
    } info = {OSGT_Generic, pad};
    if (ControlsManager.m_bJoyJustInitialised) {
        // Zeroes m_OldJoyState and m_NewJoyState (8 bytes).
        ControlsManager.m_OldJoyState = 0;
        ControlsManager.m_NewJoyState = 0;
        ControlsManager.m_bJoyJustInitialised = false;
    } else {
        ControlsManager.m_OldJoyState =
            ControlsManager.m_NewJoyState;
    }
    if (!OS_GamepadIsConnected(pad, &info.type)) {
        GamepadType = static_cast<OSGamepadType>(-1);
        ControlsManager.m_NewJoyState = 0;
    } else if (!MarketingControllerEnabled) {
        // MarketingControllerEnabled skips capture entirely,
        // leaving m_NewJoyState stale (quirk).
        leftStickPos[pad].x = OS_GamepadAxis(pad, 0x40);
        leftStickPos[pad].y = OS_GamepadAxis(pad, 0x41);
        rightStickPos[pad].x = OS_GamepadAxis(pad, 0x42);
        rightStickPos[pad].y = OS_GamepadAxis(pad, 0x43);
        ControlsManager.m_NewJoyState = 0;
        GamepadType = info.type;
        int32& state = ControlsManager.m_NewJoyState;
        auto button = [&](uint32 index, int32 bit) {
            if (OS_GamepadButton(pad, index) & 1)
                state |= bit;
        };
        if (info.type == OSGT_XperiaPlay) {
            // Call order TERAMATI; only 6 buttons polled.
            button(0, 0x02);
            button(2, 0x04);
            button(3, 0x08);
            button(1, 0x01);
            button(7, 0x20);
            button(6, 0x10);
        } else {
            button(1, 0x01);
            button(0, 0x02);
            button(2, 0x04);
            button(3, 0x08);
            button(6, 0x10);
            button(7, 0x20);
            if (OS_GamepadAxis(pad, 0x44) > 0.75f)
                state |= 0x40;
            if (OS_GamepadAxis(pad, 0x45) > 0.75f)
                state |= 0x80;
            button(5, 0x100);
            button(12, 0x200);
            button(13, 0x400);
            button(8, 0x1000); // 0x800 skipped (quirk)
            button(11, 0x2000);
            button(9, 0x4000);
            button(10, 0x8000);
        }
    }
    if (hackNextTick) {
        hackNextTick = false;
        ControlsManager.m_NewJoyState |= 1;
    }
    // Button-up is sent twice (second time with the possibly
    // remapped pad id), then button-down (quirk/order TERAMATI).
    RsPadEventHandler(rsPADBUTTONUP, &info.pad);
    if (CPad::m_bMapPadOneToPadTwo)
        info.pad = 1;
    RsPadEventHandler(rsPADBUTTONUP, &info.pad);
    RsPadEventHandler(rsPADBUTTONDOWN, &info.pad);
    CPad* padObject = CPad::GetPad(
        CPad::m_bMapPadOneToPadTwo ? 1 : static_cast<int32>(info.pad));
    // Deadzone: Xbox360 (type 0) 0.3, everything else 0.05
    // (float table TERAMATI). Stick reads use the possibly
    // remapped info.pad, not the captured pad (quirk).
    float deadzone = info.type == OSGT_Xbox360 ? 0.3f : 0.05f;
    CControllerState& joy = padObject->PCTempJoyState;
    if (std::fabs(leftStickPos[info.pad].x) > deadzone)
        joy.LeftStickX =
            static_cast<int16>(leftStickPos[info.pad].x * 128.0f);
    if (std::fabs(leftStickPos[info.pad].y) > deadzone)
        joy.LeftStickY =
            static_cast<int16>(leftStickPos[info.pad].y * 128.0f);
    if (std::fabs(rightStickPos[info.pad].x) > deadzone)
        joy.RightStickX =
            static_cast<int16>(rightStickPos[info.pad].x * 128.0f);
    if (std::fabs(rightStickPos[info.pad].y) > deadzone)
        joy.RightStickY =
            static_cast<int16>(rightStickPos[info.pad].y * -128.0f);
    return 1;
}
