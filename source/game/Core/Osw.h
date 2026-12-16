#pragma once

#include "../../core/Types.h"

// Osw — win/osw.cpp in the original (DWARF decl_file
// ../win/osw.cpp). All 36 ledger free functions of that TU
// (0x70A7C4..0x70B7B0, CJoySticks already done in
// HUD/JoySticks.h) reimplemented in Osw.cpp from the arm64
// disassembly/DWARF/relocations of the locked target
// (libGTASA.so SHA-256 12527bfd...c6af11, verified before
// starting). Status: reversed, NOT verified on device.
// Claims are TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Return/param types are DWARF of the locked build; RwBool /
// RwUInt32 / RwChar are spelled int32 / uint32 / char here
// (same convention as Skeleton.h) so this header does not
// collide with the RwBool alias in Animation/RpAnimBlend.h.
//
// Integration conflicts (coordinator, outside this worker's
// 3 files):
// - Core/Skeleton.h's RsEvent values are WRONG against DWARF
//   (skeleton.h:98 enumerators TERAMATI: rsCAMERASIZE=0,
//   rsCOMMANDLINE=1, rsINITDEBUG=3, rsINPUTDEVICEATTACH=4,
//   rsPLUGINATTACH=9, rsREGISTERIMAGELOADER=10, rsIDLE=26,
//   rsFRONTENDIDLE=27, rsPADBUTTONDOWN=31, rsPADBUTTONUP=32,
//   rsACTIVATE=38; Skeleton.h has 1/2/3/4/9/10/37 for several
//   of these). Osw.cpp therefore does NOT include Skeleton.h
//   and declares RsEvent/RsGlobalType locally with the DWARF
//   values; dedupe by fixing Skeleton.h, then drop the local
//   declarations. RsGlobalType layout itself matches.
// - HUD/MenuManager.h cannot be included together with
//   HUD/MobileSettings.h / HUD/MobileMenu.h / HUD/HID.h /
//   HUD/TouchInterface.h (CRGBA/CRect/CVector2D/CSprite2d/
//   HIDMapping redefinitions, TERAMATI by probe compile).
//   Osw.cpp includes MenuManager.h (CMenuManager,
//   CControllerConfigManager, CPad, LANGUAGE) and reaches
//   MobileSettings::settings, gMobileMenu, OSGamepadType and
//   CTouchInterface through asm-labelled/local declarations
//   with DWARF offsets; replace those on dedupe.
// - MobileMenu::screenStack/pendingScreen are protected in
//   HUD/MobileMenu.h, so Osw.cpp reads them by byte offset
//   (+0x24 numEntries, +0x30 pendingScreen) regardless.

struct RwCamera; // bacamera.h, incomplete here
struct RwImage;  // baimage.h; canonical layout Renderer/RwTexture.h

// RwMemoryFunctions (bamemory.h:458, size 0x20, DWARF TERAMATI).
struct RwMemoryFunctions {
    void* (*rwmalloc)(unsigned long);              // 0x00 size_t
    void (*rwfree)(void*);                         // 0x08
    void* (*rwrealloc)(void*, unsigned long);      // 0x10
    void* (*rwcalloc)(unsigned long, unsigned long); // 0x18
};
VALIDATE_SIZE(RwMemoryFunctions, 0x20);
VALIDATE_OFFSET(RwMemoryFunctions, rwmalloc, 0x00);
VALIDATE_OFFSET(RwMemoryFunctions, rwfree, 0x08);
VALIDATE_OFFSET(RwMemoryFunctions, rwrealloc, 0x10);
VALIDATE_OFFSET(RwMemoryFunctions, rwcalloc, 0x18);

// RwDebugType (badebug.h:291, DWARF enumerators TERAMATI).
enum RwDebugType : int32 {
    rwNADEBUGTYPE = 0,
    rwDEBUGASSERT = 1,
    rwDEBUGERROR = 2,
    rwDEBUGMESSAGE = 3,
    rwDEBUGTRACE = 4,
    rwDEBUGTYPEFORCEENUMSIZEINT = 2147483647,
};

// OSEventType (OSEvent.h:15 anonymous enum, typedef :48;
// enumerators TERAMATI). OS_ApplicationEvent only handles
// RequestExit/Pause/Resume/LowMemory; the rest are no-ops.
enum OSEventType : int32 {
    OSET_RequestExit = 0,
    OSET_KeyboardDown = 1,
    OSET_KeyboardUp = 2,
    OSET_PointerMove = 3,
    OSET_PointerButton = 4,
    OSET_GamepadConnection = 5,
    OSET_GamepadButtonDown = 6,
    OSET_GamepadButtonUp = 7,
    OSET_Pause = 8,
    OSET_Resume = 9,
    OSET_KeyboardSoft = 10,
    OSET_BillingChange = 11,
    OSET_GameServiceChange = 12,
    OSET_GameServiceSignInFailed = 13,
    OSET_GameServiceAchievementsReady = 14,
    OSET_GameServiceCloudLoadReady = 15,
    OSET_GameServiceCloudSaveReady = 16,
    OSET_GameServiceSnapshotCountLoaded = 17,
    OSET_GameServiceSnapshotLoading = 18,
    OSET_GameServiceSnapshotSelected = 19,
    OSET_LowMemory = 20,
    OSET_Notification = 21,
    OSET_Crash = 22,
    OSET_PointerWheel = 23,
    OSET_DragFile = 24,
    OSET_NetworkChanged = 25,
    OSET_HandoffOccurred = 26,
    OSET_HandoffReceived = 27,
    OSET_Headphones = 28,
    OSET_SystemUIShowing = 29,
    OSET_SystemUIClosed = 30,
    OSET_MAX = 31,
};

// psGlobalType (anonymous struct, size 0x10, DWARF TERAMATI).
// lastMousePos is RwV2d at the unaligned offset 0x04.
struct psGlobalType {
    int32 fullScreen;       // 0x00 RwBool
    float lastMousePos[2];  // 0x04 RwV2d
    uint32 lastRenderTime;  // 0x0C RwUInt32
};
VALIDATE_SIZE(psGlobalType, 0x10);
VALIDATE_OFFSET(psGlobalType, fullScreen, 0x00);
VALIDATE_OFFSET(psGlobalType, lastMousePos, 0x04);
VALIDATE_OFFSET(psGlobalType, lastRenderTime, 0x0C);

// GlobalScene (GlobalSceneTag, size 0x10, DWARF TERAMATI).
struct GlobalScene {
    void* world;       // 0x00 RpWorld*
    RwCamera* camera;  // 0x08
};
VALIDATE_SIZE(GlobalScene, 0x10);
VALIDATE_OFFSET(GlobalScene, world, 0x00);
VALIDATE_OFFSET(GlobalScene, camera, 0x08);

// TU globals (addresses TERAMATI from nm/DWARF), external:
// defined by the original TU, declared here for Osw.cpp/tests.
extern psGlobalType PsGlobal asm("PsGlobal"); // 0xD3D694
extern GlobalScene Scene asm("Scene");        // 0xC9B370

// --- win/osw.cpp -------------------------------------------------
bool PlayerDrivingCar();  // 0x70A7C4, always false (stub)
bool IsCarTurret();       // 0x70A7CC, always false (stub)
void psErrorMessage(const char* message);   // 0x70A804, empty
void psWarningMessage(const char* message); // 0x70A808, empty
// 0x70A80C RwBool. Quirk: the camera argument is ignored;
// Scene.camera is begun, and on failure rsACTIVATE is sent.
int32 psCameraBeginUpdate(RwCamera* camera);
void psCameraShowRaster(RwCamera* camera); // 0x70A84C
uint32 psTimer();                          // 0x70A858 RwUInt32
RwImage* psGrabScreen(RwCamera* camera);   // 0x70A85C, nullptr
void psMouseSetVisibility(int32 visible);  // 0x70A864, empty
// 0x70A868 RwChar*. Copies via RwGlobals stringFuncs and
// rewrites every '/' to '\\' (quirk kept on mobile).
char* psPathnameCreate(const char* pathname);
void psPathnameDestroy(char* pathname);    // 0x70A900
char psPathGetSeparator();                 // 0x70A91C, '\\'
RwMemoryFunctions* psGetMemoryFunctions(); // 0x70A924
int32 psInstallFileSystem();               // 0x70A930 RwBool, 1
int32 psNativeTextureSupport();            // 0x70A938 RwBool, 1
void psDebugMessageHandler(RwDebugType type,
                           const char* message); // 0x70A940, empty
int32 psInitialize();        // 0x70A944 RwBool, always 1
void InitialiseLanguage();   // 0x70AA60
void psTerminate();          // 0x70AB20, empty
int32 psAlwaysOnTop(int32 always); // 0x70AB24 RwBool, always 0
bool IsForegroundApp();            // 0x70AB2C, always true
bool WasForegroundAppLastFrame();  // 0x70AB34
// 0x70AB4C. Quirk: literally !WasForegroundAppLastFrame().
bool HasAppJustRegainedForeground();
int32 GetBestRefreshRate(uint32 width, uint32 height,
                         uint32 depth); // 0x70AB64, always 60
const char* GetVideoCardName();         // 0x70AB6C
int32 psSelectDevice();                 // 0x70AB90 RwBool, 1
void CheckAniso();                      // 0x70AB98
void UpdateInput();                     // 0x70ABA8
uint32 MainGameFunc(void* param);       // 0x70ABB0
int32 GetMobileEffectSetting();         // 0x70AD80
bool OS_ApplicationInitialize(int32 argc,
                              const char** argv); // 0x70AD90
bool OS_ApplicationStartup(int32 width, int32 height,
                           int32 depth,
                           const char** argv);    // 0x70ADDC
bool OS_ApplicationTick(float delta);             // 0x70AF48
void OS_ApplicationEvent(OSEventType type,
                         void* param);            // 0x70AFEC
bool DoesPadHaveInput(int32 pad);                 // 0x70B120
int32 CapturePad(uint32 pad);                     // 0x70B2CC, always 1
