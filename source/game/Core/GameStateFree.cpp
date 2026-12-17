// GameStateFree — win/GameState.cpp free functions, reversed
// from the arm64 disassembly/DWARF/relocations of the locked
// target (0x70A1F0..0x70A7C4, SHA-256 12527bfd...c6af11,
// verified). Status: reversed, NOT verified on device.
// Claims TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
// Quirks are kept as-is and noted.
//
// Canonical Core headers are included for CPad /
// CControllerConfigManager / CGame / CTimer / CText / CCheat /
// C_PcSave / CGenericGameStorage. The HUD/Audio/RsGlobal
// types are minimal local mirrors with the original mangled
// names (same practice as Osw.cpp / CheatFree.cpp): their
// canonical headers cannot be combined with Pad.h in one TU
// yet (Renderer/Sprite2d.h CVector2D/CRGBA/CRect/CSprite2d
// collide with Core/Range.h and HUD/MenuManager.h, and
// Skeleton.h's rsNULL collides with ControllerConfig.h's —
// TERAMATI by trial compile). Dedupe is the coordinator's.

#include "GameStateFree.h"

#include "Cheat.h"              // CCheat
#include "ControllerConfig.h"   // CControllerConfigManager,
                                // ControlsManager, RsKeyCodes
#include "Game.h"               // CGame
#include "GenericGameStorage.h" // CGenericGameStorage
#include "Pad.h"                // CPad
#include "PcSave.h"             // C_PcSave, PcSaveHelper
#include "Text.h"               // CText, TheText
#include "Timer.h"              // CTimer

// --- Local mirrors (layouts DWARF TERAMATI) ---

// RsEvent (skeleton.h): only the values this TU sends.
// 26/27 names from MainFree.cpp's AppEventHandler switch;
// Skeleton.h names a conflicting subset, so the numeric
// values are what is TERAMATI here.
enum RsEvent : int32 {
    rsIDLE = 26,
    rsFRONTENDIDLE = 27,
};
int32 RsEventHandler(RsEvent event, void* param); // 0x5D49A4

// RsGlobalType (skeleton.h:158, size 0x50); only maxFPS and
// quit are touched here.
struct RsGlobalType {
    const char* appName;   // 0x00
    int32 maximumWidth;    // 0x08
    int32 maximumHeight;   // 0x0C
    int32 maxFPS;          // 0x10
    int32 quit;            // 0x14 (RwBool)
    uint8 pad18[0x50 - 0x18];
};
VALIDATE_SIZE(RsGlobalType, 0x50);
VALIDATE_OFFSET(RsGlobalType, maxFPS, 0x10);
VALIDATE_OFFSET(RsGlobalType, quit, 0x14);
extern RsGlobalType RsGlobal asm("RsGlobal"); // 0xC9B320

// MobileMenu (canonical HUD/MobileMenu.h, size 0xD0).
class MobileMenu {
public:
    uint8 pad00[0x24];
    uint32 screenStackNumEntries; // 0x24 screenStack.numEntries
    uint8 pad28[0x30 - 0x28];
    void* pendingScreen;          // 0x30
    uint8 pad38[0x6C - 0x38];
    uint8 m_WantsToRestartGame;   // 0x6C (bool8)
    bool WantsToLoad;             // 0x6D
    uint8 pad6E[0xD0 - 0x6E];

    void Initialize();     // 0x355B74
    void InitForTitle();   // 0x357588
    void InitForDownload(); // 0x3575F0
    void SaveFailed();     // 0x357A04
};
VALIDATE_SIZE(MobileMenu, 0xD0);
VALIDATE_OFFSET(MobileMenu, screenStackNumEntries, 0x24);
VALIDATE_OFFSET(MobileMenu, pendingScreen, 0x30);
VALIDATE_OFFSET(MobileMenu, m_WantsToRestartGame, 0x6C);
VALIDATE_OFFSET(MobileMenu, WantsToLoad, 0x6D);
extern MobileMenu gMobileMenu asm("gMobileMenu"); // 0x8BE780

// CMenuManager (canonical HUD/MenuManager.h, size 0x1B60);
// only m_MainMenu (+0xB9) and UnloadTextures are used here.
class CMenuManager {
public:
    uint8 pad00[0xB9];
    uint8 m_MainMenu; // 0xB9 (bool8)
    uint8 padBA[0x1B60 - 0xBA];

    void UnloadTextures(); // 0x5137B8
};
VALIDATE_SIZE(CMenuManager, 0x1B60);
VALIDATE_OFFSET(CMenuManager, m_MainMenu, 0xB9);
extern CMenuManager FrontEndMenuManager
    asm("FrontEndMenuManager"); // 0xC1DE40

// MobileSettings::settings entry (canonical
// HUD/MobileSettings.h): stride 0x28, value at +0x10. Only
// settings[30] (MS_FrameLimiter) is read here, at +0x4C0
// (TERAMATI offset; index arithmetic INFERENSI).
struct MobileSettingView {
    uint8 pad00[0x10];
    int32 value; // 0x10
    uint8 pad14[0x28 - 0x14];
};
VALIDATE_SIZE(MobileSettingView, 0x28);
VALIDATE_OFFSET(MobileSettingView, value, 0x10);
extern MobileSettingView MobileSettings_settings[]
    asm("_ZN14MobileSettings8settingsE"); // 0x8BEB38

// CLoadingScreen (canonical HUD/LoadingScreen.h, all-static).
class CLoadingScreen {
public:
    static void Shutdown(bool legalScreen);              // 0x520208
    static void SetChunksToLoad(int32 num, bool addTo);  // 0x520718
    static void DoPCScreenChange(uint32 lastOne,
                                 uint32 change);         // 0x520734
};

// CAudioEngine (canonical Audio/AudioEngine.h).
class CAudioEngine {
public:
    void InitialisePostLoading(); // 0x49AC38
    void Shutdown();              // 0x49B180
    void StartLoadingTune();      // 0x49BAE8
};
extern CAudioEngine AudioEngine asm("AudioEngine"); // 0xBB65F8

// CHud (canonical HUD/Hud.h, all-static).
class CHud {
public:
    static void SetHelpMessage(const char* key, uint16* text,
                               bool unused, bool queueFlag,
                               bool addToBrief, uint32 time);
};

// CTheScripts: only the mission-script flag is read here.
class CTheScripts {
public:
    static uint8 bAlreadyRunningAMissionScript; // 0x9FF398
};

// OSKeyboardKey (OSKeyboard.h:13): only the keys this TU
// polls; values DWARF TERAMATI via HUD/HIDKeyboard.h.
enum OSKeyboardKey : int32 {
    KK_TAB = 27,
    KK_ENTER = 53,
    KK_LEFTALT = 67,
    KK_RIGHTALT = 69,
};
bool LIB_KeyboardPressed(OSKeyboardKey key);        // 0x327114
OSKeyboardKey RsKeyToOSWKey(RsKeyCodes key);        // 0x70B7B0

// --- External globals (types/addresses nm/DWARF TERAMATI) ---
extern uint32 gGameState;        // 0xD3D640, win/osw.cpp
extern int32 startupDeactivate;  // 0xD3D63C
extern int32 SkipBankLoader;     // 0x85DCE8, .data
extern int32 WasForegroundApp;   // 0xD3D66C (RwBool)
extern int32 RwInitialized;      // 0xD3D668 (RwBool)
extern bool bFirstTime;          // 0x88F890, .data

// --- External functions (unreversed or other TUs) ---
bool NeedsAmazonDownload();   // 0x35250C, MobileMenuFree.cpp
bool ProcessDataDownload();   // 0x353054, MobileMenuFree.cpp
void SendLanguageToSC();      // 0x367B20
void InitialiseGame();        // 0x4D93F4, MainFree.cpp
void CheckAniso();            // 0x70AB98, Osw.cpp
void UpdateInput();           // 0x70ABA8, Osw.cpp
void OS_ThreadSleep(int32 ms);
int32 OS_ServiceAppCommand(const char* command,
                           const char* arg); // 0x333150

// Defined here: DWARF decl win/GameState.cpp:507.
eSaveTypes SaveGameStateType; // 0x88F850

bool IsPlayingGame() { // 0x70A1F0
    return gGameState == 9;
}

void DoGameState() { // 0x70A208
    // Function-local static (0xD2D610): survives across calls,
    // set in state 6, refreshed in state 7 (TERAMATI).
    static bool needsDownload;

    switch (gGameState) {
    case 0:
        gMobileMenu.Initialize();
        gGameState = 5;
        break;
    case 1:
        gGameState = 2;
        break;
    case 2:
    case 4: {
        // Splash/intro skip poll: any input advances the
        // state by one (re-read, so a state changed by a
        // callee is incremented, TERAMATI). The repeated
        // GetPad(0) calls with discarded results are in the
        // original, in exactly these positions.
        CPad::UpdatePads();
        if (startupDeactivate)
            goto advance;
        if (ControlsManager.GetJoyButtonJustDown() !=
            NO_JOYBUTTONS)
            goto advance;
        if (CPad::GetPad(0)->NewState.CheckForInput())
            goto advance;
        CPad::GetPad(0);
        if (CPad::NewMouseControllerState.m_bLeftButton &&
            !CPad::OldMouseControllerState.m_bLeftButton)
            goto advance;
        CPad::GetPad(0);
        if (LIB_KeyboardPressed(KK_ENTER))
            goto advance;
        CPad::GetPad(0);
        {
            // RsKeyCodes 32 is ASCII space; 100 is the
            // invalid-key sentinel (TERAMATI compare).
            OSKeyboardKey key =
                RsKeyToOSWKey(static_cast<RsKeyCodes>(32));
            if (key != static_cast<OSKeyboardKey>(100) &&
                LIB_KeyboardPressed(key))
                goto advance;
        }
        CPad::GetPad(0);
        if (LIB_KeyboardPressed(KK_LEFTALT))
            goto advance;
        if (LIB_KeyboardPressed(KK_RIGHTALT))
            goto advance;
        CPad::GetPad(0);
        if (!LIB_KeyboardPressed(KK_TAB))
            break;
    advance:
        gGameState++;
        break;
    }
    case 3:
        gGameState = 4;
        break;
    case 5:
        if (!CGame::InitialiseEssentialsAfterRW())
            RsGlobal.quit = 1;
        CGame::InitialiseCoreDataAfterRW();
        gGameState = 6;
        CheckAniso();
        break;
    case 6:
        needsDownload = NeedsAmazonDownload();
        if (needsDownload)
            gMobileMenu.InitForDownload();
        else
            gMobileMenu.InitForTitle();
        gGameState = 7;
        SkipBankLoader = 0;
        SendLanguageToSC();
        break;
    case 7:
        RsGlobal.maxFPS = 30;
        RsEventHandler(rsFRONTENDIDLE, nullptr);
        if (needsDownload)
            needsDownload = ProcessDataDownload();
        [[fallthrough]];
    case 8:
        // State 8 enters here directly, skipping the
        // maxFPS/event/download work above (TERAMATI jump
        // table). Without WantsToLoad nothing happens and
        // the state stays put.
        if (gMobileMenu.WantsToLoad) {
            AudioEngine.StartLoadingTune();
            CLoadingScreen::DoPCScreenChange(0, 1);
            if (gMobileMenu.WantsToLoad)
                CLoadingScreen::SetChunksToLoad(30, true);
            InitialiseGame();
            gGameState = 9;
            FrontEndMenuManager.m_MainMenu = 0;
            AudioEngine.InitialisePostLoading();
            if (!gMobileMenu.WantsToLoad)
                CLoadingScreen::Shutdown(false);
        }
        break;
    case 9: {
        // Frame limiter: 30 FPS while a menu screen is up,
        // 20 FPS in game when MS_FrameLimiter is off
        // (TERAMATI offsets/values).
        int32 maxFPS = 30;
        if (gMobileMenu.screenStackNumEntries == 0 &&
            gMobileMenu.pendingScreen == nullptr &&
            MobileSettings_settings[30].value == 0)
            maxFPS = 20;
        RsGlobal.maxFPS = maxFPS;
        uint32 start = CTimer::GetCurrentTimeInCycles();
        uint32 cyclesPerMs = CTimer::GetCyclesPerMillisecond();
        // Quirk (TERAMATI): the absolute cycle count, not an
        // elapsed delta, is compared against the frame
        // budget; unsigned conversions for both timer
        // values, signed for maxFPS, constants 0.001f and
        // 1000000.0f exactly as in the binary.
        if (RwInitialized &&
            static_cast<float>(start) /
                    (static_cast<float>(cyclesPerMs) * 0.001f) >
                1000000.0f / static_cast<float>(RsGlobal.maxFPS)) {
            UpdateInput();
            RsEventHandler(rsIDLE,
                           reinterpret_cast<void*>(1));
        } else {
            OS_ThreadSleep(100);
        }
        break;
    }
    default:
        break;
    }

    if (!WasForegroundApp)
        WasForegroundApp = 1;
}

bool DoGameRestart() { // 0x70A528
    RwInitialized = 0;
    FrontEndMenuManager.UnloadTextures();
    if (!gMobileMenu.m_WantsToRestartGame) {
        if (gGameState == 9)
            CGame::Shutdown();
        if (!NeedsAmazonDownload())
            AudioEngine.Shutdown();
        return false;
    }
    CCheat::ResetCheats();
    CPad::StopPadsShaking();
    CTimer::Stop();
    if (gMobileMenu.WantsToLoad) {
        CGame::ShutDownForRestart();
        CGame::InitialiseWhenRestarting();
        gMobileMenu.WantsToLoad = false;
    } else if (bFirstTime) {
        // First restart only stops the timer and drops back
        // to state 8; no shutdown/reinitialise (TERAMATI).
        CTimer::Stop();
        gGameState = 8;
    } else {
        CCheat::ResetCheats();
        CGame::ShutDownForRestart();
        CTimer::Stop();
        CGame::InitialiseWhenRestarting();
        gMobileMenu.m_WantsToRestartGame = 0;
    }
    gMobileMenu.m_WantsToRestartGame = 0;
    bFirstTime = false;
    CLoadingScreen::Shutdown(false);
    return true;
}

void SaveCheckpoint(const char*, int32) { // 0x70A618
    // Bare ret in this build: arguments ignored (TERAMATI).
}

bool SaveGameForPause(eSaveTypes type, char* name) { // 0x70A61C
    CTimer::Suspend();
    if (type == eStartmissionSave)
        OS_ServiceAppCommand("Analytic", name);
    // Stored before every gate, even on refusal (TERAMATI).
    SaveGameStateType = type;
    if (gGameState != 9) {
        CTimer::Resume();
        return false;
    }

    const bool mission =
        CTheScripts::bAlreadyRunningAMissionScript != 0;
    // Gate arithmetic exactly as compiled (TERAMATI).
    // Net effect for the named types: 0, 1, 2 and 5 always
    // pass; 3 and 4 pass only with no mission script
    // running; 6 (eNormalSave) and any other value are
    // always refused.
    if (type != eCheckpointSave && type != eStartmissionSave) {
        const bool refused =
            (type != eExitSave || mission) &&
            (type != eOddjobSave || mission) &&
            type != eAutoSave && type != eTeminateSave;
        if (refused) {
            CTimer::Resume();
            return false;
        }
    }

    // (type | 4) == 4 exactly for types 0 and 4 (TERAMATI).
    if ((type | 4) == 4) {
        uint16* text = TheText.Get("CKP_SAV");
        CHud::SetHelpMessage("CKP_SAV", text, false, false,
                             false, 0);
    }

    // Slot selection as compiled (TERAMATI): slot 9 unless
    // both booleans below say otherwise. Net effect for the
    // named types that pass the gate: 1 and 2 save to slot
    // 8, the rest to slot 9.
    const bool slotGateA =
        type != eExitSave && mission &&
        type != eStartmissionSave && (type | 4) != 4;
    const bool slotGateB = (type != eAutoSave || mission) &&
                           (type != eTeminateSave || mission);
    const int8 slot = (slotGateB && !slotGateA) ? 9 : 8;
    PcSaveHelper.SaveSlot(slot, true);
    if (CGenericGameStorage::ms_bFailed) {
        CGenericGameStorage::ms_bFailed = false;
        gMobileMenu.SaveFailed();
    }
    PcSaveHelper.PopulateSlotInfo();
    CTimer::Resume();
    return true;
}

bool IsSaveGameForPause() { // 0x70A7B8
    return CGenericGameStorage::CheckSlotDataValid(9, false);
}
