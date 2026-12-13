// CMenuManager reimplemented from the arm64 disassembly of the
// locked libGTASA.so (0x5132BC..0x51BEE4). Status: reversed, NOT
// verified on device (that needs Farhan's real-device A/B test).
//
// Claims are labelled TERAMATI (read from DWARF/disassembly/data),
// INFERENSI (name/meaning guessed) or BELUM TERBUKTI in comments.
// Original quirks are preserved on purpose; see the per-function
// notes. Classes not reversed yet are reached through asm-labelled
// externals with the original mangled names, following the
// ControllerConfig.cpp convention; already-reversed classes
// (CPad/CControllerConfigManager via the header, CAudioEngine,
// CTimer, CFileMgr) are used through their real headers.

#include "MenuManager.h"
#include "../Audio/AudioEngine.h"
#include "../Core/FileMgr.h"
#include "../Core/Timer.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <strings.h>

namespace mmext { // external symbols, original mangled names

// ---- globals in other TUs (layout only where touched) ----
extern char RsGlobalRaw[] asm("RsGlobal"); // +8 width, +0xC height
inline int32& ScreenWidth() {
    return *reinterpret_cast<int32*>(RsGlobalRaw + 8);
}
inline int32& ScreenHeight() {
    return *reinterpret_cast<int32*>(RsGlobalRaw + 0xC);
}
extern char TheTextRaw[] asm("TheText");   // CText, +0x42/+0x4C used
extern char HudColourRaw[] asm("HudColour"); // CHudColours
extern char gFxRaw[] asm("g_fx");          // Fx_c
extern char gStringRaw[] asm("gString");
extern uint16 gGxtStringRaw[] asm("gGxtString");
extern uint16 gGxtString2Raw[] asm("gGxtString2");
extern char* FrontEndFilenamesRaw[25][2] asm("FrontEndFilenames");
extern char gMobileMenuRaw[] asm("gMobileMenu"); // +0x6D, +0x70 slot
extern char PcSaveHelperRaw[] asm("PcSaveHelper"); // C_PcSave, +0 err
extern uint8 MousePointerStateHelperRaw[]
    asm("MousePointerStateHelper"); // byte +1 used
extern CRGBA CloudColorRaw asm("CloudColor");
extern uint8 bSaveSettingsRaw asm("bSaveSettings");
extern uint8 WasDoingResumeBeforeRateRaw
    asm("WasDoingResumeBeforeRate");
extern uint8 SaveGameFromMenuRaw asm("SaveGameFromMenu");
extern char SceneRaw[] asm("Scene"); // camera pointer at +8
extern void* RwEngineInstanceRaw asm("RwEngineInstance");
extern uint8 bMissionPackGameRaw asm("_ZN5CGame16bMissionPackGameE");
extern int32 msSlotsRaw[] asm("_ZN19CGenericGameStorage8ms_SlotsE");
extern float msLodDistScaleRaw asm("_ZN9CRenderer15ms_lodDistScaleE");
extern float mouseAccelRaw asm("_ZN7CCamera20m_fMouseAccelHorzntlE");
extern uint8 enableMouseSteeringRaw
    asm("_ZN8CVehicle22m_bEnableMouseSteeringE");
extern uint8 enableMouseFlyingRaw
    asm("_ZN8CVehicle20m_bEnableMouseFlyingE");
extern char lastMissionPassedNameRaw[]
    asm("_ZN6CStats21LastMissionPassedNameE");
extern uint16 thisStatIsABarChartRaw
    asm("_ZN6CStats21m_ThisStatIsABarChartE");
extern char mobileSettingsRaw[] asm("_ZN14MobileSettings8settingsE");
extern char previousBriefsRaw[] asm("_ZN9CMessages14PreviousBriefsE");

inline int32& MobileMenuSlot() {
    return *reinterpret_cast<int32*>(gMobileMenuRaw + 0x70);
}

// ---- CFont (not reversed yet) ----
void FontSetAlphaFade(float) asm("_ZN5CFont12SetAlphaFadeEf");
void FontInitPerFrame() asm("_ZN5CFont12InitPerFrameEv");
void FontRenderFontBuffer() asm("_ZN5CFont16RenderFontBufferEv");
void FontSetBackground(uint8, uint8)
    asm("_ZN5CFont13SetBackgroundEhh");
void FontSetProportional(uint8) asm("_ZN5CFont15SetProportionalEh");
void FontSetOrientation(uint8) asm("_ZN5CFont14SetOrientationEh");
void FontSetFontStyle(uint8) asm("_ZN5CFont12SetFontStyleEh");
void FontSetScale(float) asm("_ZN5CFont8SetScaleEf");
void FontSetEdge(int8) asm("_ZN5CFont7SetEdgeEa");
void FontSetColor(CRGBA) asm("_ZN5CFont8SetColorE5CRGBA");
void FontSetDropColor(CRGBA) asm("_ZN5CFont12SetDropColorE5CRGBA");
void FontSetDropShadowPosition(int8)
    asm("_ZN5CFont21SetDropShadowPositionEa");
void FontSetWrapx(float) asm("_ZN5CFont8SetWrapxEf");
void FontSetRightJustifyWrap(float)
    asm("_ZN5CFont19SetRightJustifyWrapEf");
void FontSetCentreSize(float) asm("_ZN5CFont13SetCentreSizeEf");
void FontPrintString(float, float, uint16*)
    asm("_ZN5CFont11PrintStringEffPt");
void FontPrintStringFromBottom(float, float, uint16*)
    asm("_ZN5CFont21PrintStringFromBottomEffPt");
float FontGetStringWidth(uint16*, uint8, uint8)
    asm("_ZN5CFont14GetStringWidthEPthh");
int16 FontGetNumberLines(float, float, uint16*)
    asm("_ZN5CFont14GetNumberLinesEffPt");
void FontGetTextRect(CRect*, float, float, uint16*)
    asm("_ZN5CFont11GetTextRectEP5CRectffPt");
void FontAddEFIGSFont() asm("_ZN5CFont12AddEFIGSFontEv");
void FontAddRussianTexture() asm("_ZN5CFont17AddRussianTextureEv");
void FontAddJapaneseTexture() asm("_ZN5CFont18AddJapaneseTextureEv");

// ---- CText / CHudColours / localisation ----
uint16* TextGet(const char*) asm("_ZN5CText3GetEPKc");
void TextLoad(uint8) asm("_ZN5CText4LoadEh");
void TextLoadMissionText(char*) asm("_ZN5CText15LoadMissionTextEPc");
void TextGetNameOfLoadedMissionText(char*)
    asm("_ZN5CText26GetNameOfLoadedMissionTextEPc");
CRGBA HudColoursGetRGBA(uint8) asm("_ZN11CHudColours7GetRGBAEh");
void LocalisationSetNormalGame()
    asm("_ZN13CLocalisation13SetNormalGameEv");
void LocalisationSetFrenchGame()
    asm("_ZN13CLocalisation13SetFrenchGameEv");

// ---- TXD / streaming / game ----
int32 TxdFindSlot(const char*) asm("_ZN9CTxdStore11FindTxdSlotEPKc");
int32 TxdAddSlot(const char*, const char*, bool)
    asm("_ZN9CTxdStore10AddTxdSlotEPKcS1_b");
void TxdLoad(int32, const char*) asm("_ZN9CTxdStore7LoadTxdEiPKc");
void TxdAddRef(int32) asm("_ZN9CTxdStore6AddRefEi");
void TxdRemove(int32) asm("_ZN9CTxdStore9RemoveTxdEi");
void TxdPushCurrent() asm("_ZN9CTxdStore14PushCurrentTxdEv");
void TxdPopCurrent() asm("_ZN9CTxdStore13PopCurrentTxdEv");
void TxdSetCurrent(int32, const char*)
    asm("_ZN9CTxdStore13SetCurrentTxdEiPKc");
void StreamingMakeSpaceFor(int32)
    asm("_ZN10CStreaming12MakeSpaceForEi");
void StreamingImGonnaUse()
    asm("_ZN10CStreaming25ImGonnaUseStreamingMemoryEv");
void StreamingIHaveUsed()
    asm("_ZN10CStreaming24IHaveUsedStreamingMemoryEv");
void GameTidyUpMemory(bool, bool) asm("_ZN5CGame12TidyUpMemoryEbb");

// ---- save storage ----
bool CheckSlotDataValid(int32, bool)
    asm("_ZN19CGenericGameStorage18CheckSlotDataValidEib");
uint16* GetNameOfSavedGame(int32)
    asm("_ZN19CGenericGameStorage18GetNameOfSavedGameEi");
uint16* GetSavedGameDateAndTime(int32)
    asm("_Z23GetSavedGameDateAndTimei");
void PcSavePopulateSlotInfo() asm("_ZN8C_PcSave16PopulateSlotInfoEv");
bool PcSaveDeleteSlot(int8) asm("_ZN8C_PcSave10DeleteSlotEa");
bool PcSaveSaveSlot(int8, bool) asm("_ZN8C_PcSave8SaveSlotEab");

// ---- stats ----
int32 StatsConstructStatLine(int32, uint8)
    asm("_ZN6CStats17ConstructStatLineEih");
uint16* StatsFindCriminalRatingString()
    asm("_ZN6CStats24FindCriminalRatingStringEv");
int32 StatsFindCriminalRatingNumber()
    asm("_ZN6CStats24FindCriminalRatingNumberEv");

// ---- misc game/platform ----
int32 GetRandomNumberInRange(int32, int32)
    asm("_ZN15CAEAudioUtility22GetRandomNumberInRangeEii");
void FxSetQuality(int32) asm("_ZN4Fx_c12SetFxQualityE11FxQuality_e");
int32 FxGetQuality() asm("_ZN4Fx_c12GetFxQualityEv");
void* MemoryCalloc(unsigned long, unsigned long)
    asm("_ZN10CMemoryMgr6CallocEmm");
void MemoryFree(void*) asm("_ZN10CMemoryMgr4FreeEPv");
void AdjustableHudToggle() asm("_ZN14CAdjustableHUD6ToggleEv");
void MenuSaveSettings() asm("_Z17Menu_SaveSettingsv");
void MenuLoadSettings() asm("_Z17Menu_LoadSettingsv");
void DefinedState2d() asm("_Z14DefinedState2dv");
bool IsPlayingGame() asm("_Z13IsPlayingGamev");
bool IsSCCloudAvailable() asm("_Z18IsSCCloudAvailablev");
bool NewSCCloudSaveAvailable(int32)
    asm("_Z23NewSCCloudSaveAvailablei");
void SCCloudSaveStateUpdate() asm("_Z22SCCloudSaveStateUpdatev");
int32 OSScreenGetWidth() asm("_Z17OS_ScreenGetWidthv");
int32 OSScreenGetHeight() asm("_Z18OS_ScreenGetHeightv");
void OSServiceOpenLink(const char*) asm("_Z18OS_ServiceOpenLinkPKc");
void OSServiceRateApp(const char*) asm("_Z17OS_ServiceRateAppPKc");
void EmuSetAltRenderTarget(int32, int32)
    asm("_Z22emu_SetAltRenderTargetii");
int32 EmuIsAltRenderTarget() asm("_Z21emu_IsAltRenderTargetv");
void EmuFlushAltRenderTarget() asm("_Z24emu_FlushAltRenderTargetv");
bool RsCameraBeginUpdate(void*) asm("_Z19RsCameraBeginUpdateP8RwCamera");
void RsEventHandler(int32, void*) asm("_Z14RsEventHandler7RsEventPv");
void DoRWStuffStartOfFrame(int16, int16, int16, int16, int16, int16,
                           int16)
    asm("_Z21DoRWStuffStartOfFramesssssss");
void DoRWStuffEndOfFrame(bool) asm("_Z19DoRWStuffEndOfFrameb");
void RwTextureSetMipmapping(int32) asm("_Z22RwTextureSetMipmappingi");
bool LibKeyboardPressed(int32) asm("_Z19LIB_KeyboardPressed13OSKeyboardKey");
bool LibKeyboardIsDown(int32) asm("_Z18LIB_KeyboardIsDown13OSKeyboardKey");
bool LibKeyboardState(int32) asm("_Z17LIB_KeyboardState13OSKeyboardKey");

// ---- GXT helpers ----
void AsciiToGxtChar(const char*, uint16*)
    asm("_Z14AsciiToGxtCharPKcPt");
char* GxtCharToAscii(uint16*, uint8) asm("_Z14GxtCharToAsciiPth");
uint32 GxtCharStrlen(const uint16*) asm("_Z13GxtCharStrlenPKt");
void GxtCharStrcpy(uint16*, const uint16*)
    asm("_Z13GxtCharStrcpyPtPKt");
void GxtCharStrcat(uint16*, uint16*) asm("_Z13GxtCharStrcatPtS_");

// Inlined StretchX/StretchY forms used all over the original:
// native size keeps the constant, otherwise size * ratio where
// ratio = value / native (TERAMATI; float op order differs from
// StretchX itself, which divides first).
inline float StretchXConst(float value, float ratio) {
    int32 w = ScreenWidth();
    return w == 640 ? value : static_cast<float>(w) * ratio;
}
inline float StretchYConst(float value, float ratio) {
    int32 h = ScreenHeight();
    return h == 448 ? value : static_cast<float>(h) * ratio;
}
inline float StretchXOf(float x) {
    int32 w = ScreenWidth();
    return w == 640 ? x : x / 640.0f * static_cast<float>(w);
}
inline float StretchYOf(float y) {
    int32 h = ScreenHeight();
    return h == 448 ? y : y / 448.0f * static_cast<float>(h);
}

// Controller action tables (TERAMATI .rodata contents at
// 0x753454 / 0x7534C4; names from the original symbols
// ControllerActionsAvailableOnFoot / ...InCar).
const int32 kActionsOnFoot[28] = {0,  2,  3,  12, 13, 11, 10, 4,
                                  5,  6,  7,  14, 15, 16, 22, 23,
                                  24, 26, 27, 28, 29, 34, 36, 37,
                                  38, 39, 42, 1};
const int32 kActionsInCar[25] = {0,  1,  4,  5,  6,  7,  8,  9,  16,
                                 10, 17, 18, 19, 20, 21, 22, 25, 34,
                                 35, 36, 37, 30, 31, 32, 33};
// In-car action -> bound action (TERAMATI table at 0x753530,
// entries 0..42; -1/-2 are sentinels in the original).
const int32 kInCarBoundAction[43] = {
    18, 19, -1, -1, 24, 25, 20, 21, 22, 23, 47, -1, -1, -1, -1,
    -1, 10, 26, 27, 28, 29, 30, 11, -1, -1, 31, -1, -1, -1, -1,
    38, 39, 41, 40, 36, 37, 34, 35, -1, -1, 18, 18, -1};

} // namespace mmext
using namespace mmext;

CMenuManager FrontEndMenuManager;

// 0x5132BC. Quirk (TERAMATI): the audio calls read the prefs from
// the global FrontEndMenuManager, not from this, and the display
// defaults block runs twice.
CMenuManager::CMenuManager() {
    m_DeleteAllBoundControls = 0;
    m_DeleteAllNextDefine = 0;
    m_PrefsSubSystem = 0;
    FxSetQuality(2);
    m_PrefsLOD = 1.25f;
    msLodDistScaleRaw = 1.25f;
    m_PrefsResolutionDisp = m_PrefsResolution;
    m_PrefsUseWideScreen = 0;
    m_PrefsShowLegend = 0;
    m_PrefsFrameLimiter = 1;
    m_PrefsShowFPS = 0;
    m_PrefsDisplayHud = 1;
    m_PrefsSavePhotosToGallery = true;
    m_PrefsMipMap = true;
    m_PrefsAntiAliasing = 1;
    m_PrefsAntiAliasingDisp = 1;
    m_PrefsShowSubtitles = 1;
    m_PrefsMobileEffects = 2;
    m_ControlMethod = 2;
    mouseAccelRaw = 0.0025f;
    MousePointerStateHelperRaw[1] = 0;
    enableMouseSteeringRaw = 0;
    enableMouseFlyingRaw = 0;
    MouseInBounds = 16;
    m_PrefsSfxVolume = 64;
    m_PrefsMusicVolume = 64;
    m_PrefsJoyLeftXInvert = false;
    m_PrefsJoyLeftYInvert = false;
    m_PrefsJoyRightXInvert = false;
    m_PrefsJoyRightYInvert = false;
    m_PrefsJoyLeftAxisInvert = false;
    m_PrefsJoyRightAxisInvert = false;
    pControlEdit = nullptr;
    OS_Language = 0;
    m_PrefsLastUserTrackID = 0;
    ListSelection = 0;
    m_MainMenu = 1;
    oldMousePosX = 0;
    oldMousePosY = 0;
    DisplayTheMouse = 0;
    bPauseWhenInWidescreen = 0;
    m_PrefsAudioOutputMode = 1;
    m_PrefsUseBass = 1;
    m_PrefsAutoRetune = 1;
    m_PrefsAutoMediaScan = false;
    m_PrefsPlayMode = 0;
    MousePosX = WinMousePosX;
    MousePosY = WinMousePosY;
    AudioEngine.SetMusicMasterVolume(
        FrontEndMenuManager.m_PrefsMusicVolume);
    AudioEngine.SetEffectsMasterVolume(
        FrontEndMenuManager.m_PrefsSfxVolume);
    AudioEngine.SetBassEnhanceOnOff(FrontEndMenuManager.m_PrefsUseBass);
    AudioEngine.SetRadioAutoRetuneOnOff(
        FrontEndMenuManager.m_PrefsAutoRetune);
    FxSetQuality(2);
    m_PrefsLOD = 1.25f;
    msLodDistScaleRaw = 1.25f;
    m_PrefsResolutionDisp = m_PrefsResolution;
    m_PrefsUseWideScreen = 0;
    m_PrefsShowLegend = 0;
    m_PrefsFrameLimiter = 1;
    m_PrefsShowFPS = 0;
    m_PrefsDisplayHud = 1;
    m_PrefsSavePhotosToGallery = true;
    m_PrefsMipMap = true;
    m_PrefsAntiAliasing = 1;
    m_PrefsAntiAliasingDisp = 1;
    m_PrefsShowSubtitles = 1;
    m_PrefsMobileEffects = 2;
    m_PrefsRadioStation =
        static_cast<int8>(GetRandomNumberInRange(1, 13));
    bFrontEnd_ReloadObrTxtGxt = 0;
    m_PrefsLanguage = 0;
    m_previousLanguage = 0;
    m_PrefsKeyboardLanguage = LANGUAGE_ENGLISH;
    m_SystemLanguage = LANGUAGE_ENGLISH;
    m_PrefsUseVibration = 1;
    m_DisplayControllerOnFoot = 0;
    m_UseDebugScripts = 0;
    m_KeyPressedCode = -1;
    m_PrefsMarketing = 0;
}

// 0x513580. Only screens 3 (audio), 4/27 (display) and 37
// (controls) do anything. Audio calls again read the global.
void CMenuManager::SetDefaultPreferences(int8 screen) {
    switch (screen) {
    case 3:
        m_PrefsAutoMediaScan = false;
        m_PrefsPlayMode = 0;
        m_PrefsUseBass = 1;
        m_PrefsAutoRetune = 1;
        m_PrefsAudioOutputMode = 1;
        m_PrefsSfxVolume = 64;
        m_PrefsMusicVolume = 64;
        AudioEngine.SetMusicMasterVolume(
            FrontEndMenuManager.m_PrefsMusicVolume);
        AudioEngine.SetEffectsMasterVolume(
            FrontEndMenuManager.m_PrefsSfxVolume);
        AudioEngine.SetBassEnhanceOnOff(
            FrontEndMenuManager.m_PrefsUseBass);
        AudioEngine.SetRadioAutoRetuneOnOff(
            FrontEndMenuManager.m_PrefsAutoRetune);
        break;
    case 4:
    case 27:
        FxSetQuality(2);
        m_PrefsLOD = 1.25f;
        msLodDistScaleRaw = 1.25f;
        m_PrefsAntiAliasing = 1;
        m_PrefsAntiAliasingDisp = 1;
        m_PrefsResolutionDisp = m_PrefsResolution;
        m_PrefsUseWideScreen = 0;
        m_PrefsShowLegend = 0;
        m_PrefsFrameLimiter = 1;
        m_PrefsShowFPS = 0;
        m_PrefsDisplayHud = 1;
        m_PrefsSavePhotosToGallery = true;
        m_PrefsMipMap = true;
        m_PrefsShowSubtitles = 1;
        m_PrefsMobileEffects = 2;
        break;
    case 37:
        m_ControlMethod = 2;
        MousePointerStateHelperRaw[1] = 0;
        enableMouseSteeringRaw = 0;
        enableMouseFlyingRaw = 0;
        mouseAccelRaw = 0.0025f;
        m_PrefsJoyLeftXInvert = false;
        m_PrefsJoyLeftYInvert = false;
        m_PrefsJoyRightXInvert = false;
        m_PrefsJoyRightYInvert = false;
        m_PrefsJoyLeftAxisInvert = false;
        m_PrefsJoyRightAxisInvert = false;
        break;
    default:
        break;
    }
}

// 0x5136D0 (sprites destroyed by the member array afterwards).
CMenuManager::~CMenuManager() { UnloadTextures(); }

// 0x5137B8. Quirk: sprites 21/22 are not deleted here.
void CMenuManager::UnloadTextures() {
    if (!TexturesLoaded)
        return;
    SwapTexturesRound(0);
    int32 slot = TxdFindSlot("frontend1");
    for (int32 i = 0; i <= 12; i++)
        FrontEndSprites[i].Delete();
    TxdRemove(slot);
    slot = TxdFindSlot("frontend_pc");
    FrontEndSprites[23].Delete();
    FrontEndSprites[24].Delete();
    TxdRemove(slot);
    slot = TxdFindSlot("frontend2");
    for (int32 i = 13; i <= 20; i++)
        FrontEndSprites[i].Delete();
    TxdRemove(slot);
    TexturesLoaded = 0;
}

// 0x5138EC.
void CMenuManager::Initialise() {
    bSaveSettingsRaw = 0;
    EmuSetAltRenderTarget(OSScreenGetWidth(), OSScreenGetHeight());
    TimeToStopPadShaking = 0;
    CurrentOption = 0;
    MobileMenuSlot() = 0;
    BriefDisplay = 3;
    CPad::StopPadsShaking();
    CurrentScreen = 43;
    InOptionsMenu = 1;
    oldMousePosX = 0;
    oldMousePosY = 0;
    DisplayTheMouse = 0;
    m_PrefsRadioStation = AudioEngine.GetCurrentRadioStationID();
    CFileMgr::SetDir("");
    PcSavePopulateSlotInfo();
    CTimer::StartUserPause();
}

namespace {
void LoadTxdSprites(CMenuManager& menu, const char* txdName,
                    const char* path, int32 first, int32 last) {
    TxdPushCurrent();
    int32 slot = TxdFindSlot(txdName);
    if (slot == -1)
        slot = TxdAddSlot(txdName, "txd", false);
    TxdLoad(slot, path);
    TxdAddRef(slot);
    TxdSetCurrent(slot, nullptr);
    for (int32 i = first; i <= last; i++) {
        menu.FrontEndSprites[i].SetTexture(FrontEndFilenamesRaw[i][0],
                                           FrontEndFilenamesRaw[i][1]);
        menu.FrontEndSprites[i].SetAddressing(
            static_cast<RwTextureAddressMode>(3));
    }
    TxdPopCurrent();
}
} // namespace

// 0x513990. Quirk: the frontend2 block skips TidyUpMemory and
// uses backslashes in its path, SwapTexturesRound does not.
void CMenuManager::LoadAllTextures() {
    if (TexturesLoaded)
        return;
    CTimer::Stop();
    StreamingMakeSpaceFor(0x21000);
    StreamingImGonnaUse();
    GameTidyUpMemory(false, true);
    LoadTxdSprites(*this, "frontend1", "MODELS\\FRONTEN1.TXD", 0, 12);
    StreamingIHaveUsed();
    StreamingMakeSpaceFor(0x3000);
    StreamingImGonnaUse();
    GameTidyUpMemory(false, true);
    LoadTxdSprites(*this, "frontend_pc", "MODELS/FRONTEN_pc.TXD", 23,
                   24);
    StreamingIHaveUsed();
    StreamingMakeSpaceFor(0x4C000);
    StreamingImGonnaUse();
    LoadTxdSprites(*this, "frontend2", "MODELS\\FRONTEN2.TXD", 13, 20);
    StreamingIHaveUsed();
    TexturesLoaded = 1;
    CTimer::Update();
}

// 0x513CAC. Quirk: swapped==0 with no frontend3 slot (FindTxdSlot
// returns 0) takes the frontend3-loading path.
void CMenuManager::SwapTexturesRound(uint8 swapped) {
    static uint8 TexturesSwapped;
    if (TexturesSwapped == swapped)
        return;
    TexturesSwapped = swapped;
    if (swapped || TxdFindSlot("frontend3") == 0) {
        int32 slot = TxdFindSlot("frontend2");
        for (int32 i = 13; i <= 20; i++)
            FrontEndSprites[i].Delete();
        TxdRemove(slot);
        StreamingMakeSpaceFor(0x6800);
        StreamingImGonnaUse();
        LoadTxdSprites(*this, "frontend3", "MODELS/FRONTEN3.TXD", 21,
                       22);
        StreamingIHaveUsed();
    } else {
        int32 slot = TxdFindSlot("frontend3");
        FrontEndSprites[21].Delete();
        FrontEndSprites[22].Delete();
        TxdRemove(slot);
        StreamingMakeSpaceFor(0x4C000);
        StreamingImGonnaUse();
        LoadTxdSprites(*this, "frontend2", "MODELS/FRONTEN2.TXD", 13,
                       20);
        StreamingIHaveUsed();
    }
}

// 0x513F7C. Everything, including the reinit, is inside the
// reload-flag check.
void CMenuManager::InitialiseChangedLanguageSettings(
    bool reinitControls) {
    if (!bFrontEnd_ReloadObrTxtGxt)
        return;
    bFrontEnd_ReloadObrTxtGxt = 0;
    CTimer::Stop();
    char missionText[8];
    TextGetNameOfLoadedMissionText(missionText);
    TextLoad(bMissionPackGameRaw ? 1 : 0);
    if (missionText[0])
        TextLoadMissionText(missionText);
    CTimer::Update();
    if (m_SystemLanguage != LANGUAGE_FRENCH &&
        m_SystemLanguage != LANGUAGE_GERMAN) {
        switch (m_PrefsLanguage) {
        case 0:
        case 2:
        case 3:
        case 4:
            LocalisationSetNormalGame();
            break;
        case 1:
            LocalisationSetFrenchGame();
            break;
        case 5:
            FontAddRussianTexture();
            break;
        case 6:
            FontAddJapaneseTexture();
            break;
        default:
            break;
        }
    }
    uint8 language = static_cast<uint8>(m_PrefsLanguage);
    if (language != 5 && language != 6 && language != 7)
        FontAddEFIGSFont();
    if (m_SystemLanguage == LANGUAGE_FRENCH)
        LocalisationSetFrenchGame();
    if (reinitControls)
        ControlsManager.ReinitControls();
}

// 0x5140B8.
void CMenuManager::DrawFrontEnd() {
    if (EmuIsAltRenderTarget())
        EmuFlushAltRenderTarget();
    SCCloudSaveStateUpdate();
    FontSetAlphaFade(255.0f);
    CSprite2d::InitPerFrame();
    FontInitPerFrame();
    DefinedState2d();
    MenuIsAbleToQuit = 1;
    if (AudioEngine.IsRadioRetuneInProgress())
        MenuIsAbleToQuit = 0;
    if (CurrentScreen == 43)
        CurrentScreen = m_MainMenu ? 34 : 42;
    if (CurrentOption == 0 &&
        aScreens[CurrentScreen].options[0].action == 1)
        CurrentOption = 1;
    DrawBackground();
}

// 0x514178 / 0x514670 / 0x5168E0 / 0x5168E4 / 0x517B30 /
// 0x517B34 / 0x517E04 / 0x51AD74: empty in the original.
void CMenuManager::SetFrontEndRenderStates() {}
void CMenuManager::PrintMap() {}
void CMenuManager::PrintStats() {}
void CMenuManager::PrintBrief() {}
void CMenuManager::SwitchMenuOnAndOff() {}
void CMenuManager::DoSettingsBeforeStartingAGame() {}
void CMenuManager::ProcessStreaming(uint8) {}
void CMenuManager::CentreMousePointer() {}

// 0x5199F8 / 0x51AD78: tail calls, not empty.
void CMenuManager::SaveSettings() { MenuSaveSettings(); }
void CMenuManager::LoadSettings() { MenuLoadSettings(); }

// 0x514618 / 0x514644 (this unused).
float CMenuManager::StretchX(float x) { return StretchXOf(x); }
float CMenuManager::StretchY(float y) { return StretchYOf(y); }

// 0x51417C.
void CMenuManager::DrawBackground() {
    if (!TexturesLoaded)
        return;
    int32 width = ScreenWidth();
    int32 height = ScreenHeight();
    CSprite2d::DrawRect(
        CRect(-5.0f, static_cast<float>(height + 5),
              static_cast<float>(width + 5), -5.0f),
        CRGBA(0, 0, 0, 255));
    if (CurrentScreen == 34) {
        uint16 version[8];
        AsciiToGxtChar("v1.01", version);
        FontSetScale(StretchYConst(0.5f, 0.001116071478f));
        FontSetColor(CRGBA(255, 255, 255, 100));
        FontPrintStringFromBottom(
            StretchXConst(590.0f, 0.921875f),
            static_cast<float>(height) -
                StretchYConst(10.0f, 0.022321429f),
            version);
    }
    if (CurrentScreen == 44)
        DrawQuitGameScreen();
    else if (CurrentScreen == 39)
        DrawControllerSetupScreen();
    else
        DrawStandardMenus(1);

    if (DisplayWarningScreenForUnboundControls) {
        static uint32 LastFrame =
            CTimer::m_snTimeInMillisecondsPauseMode;
        static uint8 GetNewTime;
        uint32 now = CTimer::m_snTimeInMillisecondsPauseMode;
        if (GetNewTime == 1) {
            GetNewTime = 0;
            LastFrame = now;
        }
        char* key = const_cast<char*>(
            DisplayWarningScreenForUnboundControls == 2   ? "FEC_ER2"
            : DisplayWarningScreenForUnboundControls == 1 ? "FEC_ER3"
                                                          : "FEC_ERI");
        MessageScreen(key, false, false);
        FontRenderFontBuffer();
        uint32 elapsed = now - LastFrame;
        if (elapsed > 7000) {
            DisplayWarningScreenForUnboundControls = 0;
            GetNewTime = 1;
            return;
        }
        if (CPad::GetPad(0)->GetEscapeJustDown() && elapsed >= 1001) {
            DisplayWarningScreenForUnboundControls = 0;
            GetNewTime = 1;
        }
        return;
    }
    if (DisplayWarningScreenForUserTrackScanning) {
        static uint8 GetNewTime;
        static uint8 dir;
        static int32 anim_x = 320; // .data initial (TERAMATI)
        MessageScreen(const_cast<char*>("FEA_SMP"), false, false);
        if (CTimer::m_FrameCounter & 4) {
            anim_x += dir == 0 ? 1 : -1;
            if (anim_x < 370 && anim_x <= 270)
                dir = 0;
            if (anim_x >= 370)
                dir = 1;
        }
        CSprite2d::DrawRect(
            CRect(StretchX(270.0f), StretchY(250.0f), StretchX(375.0f),
                  StretchY(245.0f)),
            CRGBA(50, 50, 50, 255));
        CSprite2d::DrawRect(
            CRect(StretchX(static_cast<float>(anim_x)),
                  StretchY(250.0f),
                  StretchX(static_cast<float>(anim_x + 5)),
                  StretchY(245.0f)),
            CRGBA(225, 225, 225, 255));
        FontRenderFontBuffer();
        ResetHelperText();
        // Quirk: set here, never cleared in this branch.
        if (!(GetNewTime & 1))
            GetNewTime = 1;
    }
}

namespace {
// On/off right-column text shared by many DrawStandardMenus cases.
uint16* OnOffText(uint8 value) {
    return TextGet(value ? "FEM_ON" : "FEM_OFF");
}
} // namespace

// 0x514674. Mutates aScreens option x/y (auto-layout) and action
// (mission-pack slots) like the original.
void CMenuManager::DrawStandardMenus(uint8 drawTitle) {
    int32 width = ScreenWidth();
    int32 height = ScreenHeight();
    FontSetBackground(0, 0);
    FontSetProportional(1);
    FontSetOrientation(1);
    FontSetWrapx(static_cast<float>(width - 10));
    FontSetRightJustifyWrap(10.0f);
    FontSetCentreSize(static_cast<float>(width));

    sMenuScreen& screen = aScreens[CurrentScreen];
    if (drawTitle && screen.name[0] &&
        !(CurrentScreen == 5 && InOptionsMenu)) {
        FontSetOrientation(1);
        FontSetFontStyle(0);
        FontSetScale(StretchYConst(2.1f, 0.0046874997f));
        FontSetEdge(1);
        FontSetColor(HudColoursGetRGBA(3));
        FontSetDropColor(HudColoursGetRGBA(6));
        FontPrintString(StretchXConst(40.0f, 0.0625f),
                        StretchYConst(28.0f, 0.0625f),
                        TextGet(screen.name));
    }

    if (screen.options[0].action == 1) {
        FontSetWrapx(static_cast<float>(width - 40));
        FontSetFontStyle(1);
        FontSetScale(StretchYConst(1.2f, 0.0026785715f));
        FontSetOrientation(1);
        FontSetEdge(2);
        FontSetDropColor(CRGBA(0, 0, 0, 255));
        FontSetColor(CRGBA(74, 90, 107, 255));
        const char* heading = screen.options[0].name;
        switch (CurrentScreen) {
        case 6:
            if (m_MainMenu)
                heading = "FESZ_QQ";
            break;
        case 11:
            if (m_MainMenu)
                heading = "FES_LCG";
            break;
        case 17: {
            int32 state = msSlotsRaw[MobileMenuSlot()];
            if (state == 0)
                heading = "FESZ_QO";
            else if (state == 2)
                heading = "FESZ_QC";
            break;
        }
        case 35:
            if (m_MainMenu)
                heading = "FEQ_SRW";
            break;
        default:
            break;
        }
        FontPrintString(StretchXConst(60.0f, 0.09375f),
                        StretchYConst(97.0f, 0.21651785f),
                        TextGet(heading));
        FontSetWrapx(static_cast<float>(width - 10));
        FontSetRightJustifyWrap(10.0f);
    }

    bool editingFlag = false;
    if (CurrentScreen == 39) {
        editingFlag = m_EditingControlOptions != 0;
        DrawContollerScreenExtraText(-8);
    }

    float lineAdvance = 0.0f;
    for (int32 i = 0; i < 12; i++) {
        sMenuOption& option = screen.options[i];
        FontSetFontStyle(2);
        bool slotType = option.type >= 1 && option.type <= 10;
        if (slotType) {
            FontSetEdge(1);
            FontSetScale(StretchYConst(0.95f, 0.0021205356f));
        } else {
            FontSetScale(StretchYConst(1.0f, 0.002232143f));
            FontSetEdge(2);
        }
        FontSetDropColor(CRGBA(0, 0, 0, 255));
        if (i == CurrentOption && InOptionsMenu)
            FontSetColor(CRGBA(172, 203, 241, 255));
        else
            FontSetColor(CRGBA(74, 90, 107, 255));
        if (CurrentScreen == 42 && !IsPlayingGame() &&
            (option.targetScreen == 16 || option.targetScreen == 5))
            FontSetColor(CRGBA(50, 50, 50, 255));
        FontSetOrientation(option.align == 2   ? 2
                           : option.align == 1 ? 1
                                               : 0);
        if ((option.x == 0 && option.y == 0) || option.type == 12) {
            if (i == 0 || (screen.options[0].action == 1 && i == 1)) {
                option.x = 320;
                option.y = 130;
            } else {
                option.x = screen.options[i - 1].x;
                option.y =
                    static_cast<int16>(screen.options[i - 1].y + 30);
            }
        }
        uint16* leftText = nullptr;
        uint16* rightText = nullptr;
        int32 highlightX = 0;
        if (option.action != 1 && option.name[0]) {
            if (slotType) {
                option.x = 80;
                FontSetOrientation(1);
                int32 slot = i == 1 ? 8 : i - 2;
                int32 slotFlag = slot | 1;
                if (slotFlag == 7 && IsSCCloudAvailable() &&
                    NewSCCloudSaveAvailable(slot - 6))
                    PcSavePopulateSlotInfo();
                int32 state = msSlotsRaw[slot];
                bool haveName = false;
                if (state == 2) {
                    leftText = TextGet("FESZ_CS");
                    haveName = true;
                } else if (state == 0) {
                    static uint16 pEmpty[2]; // BELUM TERBUKTI content
                    uint16* name =
                        (CurrentScreen == 16 && !IsSCCloudAvailable() &&
                         slotFlag == 7)
                            ? pEmpty
                            : GetNameOfSavedGame(slot);
                    if (name && GxtCharStrlen(name) >= 0xFE) {
                        AsciiToGxtChar("...", gGxtString2Raw);
                        GxtCharStrcat(name, gGxtString2Raw);
                    }
                    rightText = GetSavedGameDateAndTime(slot);
                    leftText = name;
                    haveName = name != nullptr;
                }
                if (haveName && leftText && leftText[0]) {
                    highlightX = 0;
                } else {
                    if (slotFlag == 7) {
                        if (IsSCCloudAvailable()) {
                            std::sprintf(gStringRaw, "FEM_CS%d",
                                         slot + 1);
                        } else {
                            char noCloud[] = "FEM_NC";
                            std::sprintf(gStringRaw, noCloud, slot);
                            if (i != CurrentOption)
                                FontSetColor(CRGBA(76, 196, 232, 255));
                        }
                    } else {
                        std::sprintf(gStringRaw, "FEM_SL%d", slot + 1);
                    }
                    FontSetOrientation(0);
                    option.x = 320;
                    leftText = TextGet(gStringRaw);
                    highlightX =
                        width == 640
                            ? 40
                            : static_cast<int32>(
                                  static_cast<float>(width) * 0.0625f);
                }
                if (slotFlag == 9 && i != CurrentOption)
                    FontSetColor(CRGBA(0, 204, 255, 255));
                else if (slotFlag == 7 && i != CurrentOption)
                    FontSetColor(CloudColorRaw);
            } else if (option.type == 13) {
                if (m_ControlMethod == 2 || m_ControlMethod == 0)
                    leftText = TextGet("FEC_MOU");
                else if (m_ControlMethod == 1)
                    leftText = TextGet("FEJ_TIT");
            } else if (option.type == 12) {
                MissionPackStruct& pack = MissionPack[i - 2];
                if (pack.id == 0) {
                    option.action = 20;
                    // Raw copy of the int16 six bytes before this
                    // option's y (previous option's y for i >= 1).
                    option.y = *reinterpret_cast<int16*>(
                        reinterpret_cast<char*>(&option) + 6);
                } else {
                    AsciiToGxtChar(pack.name, gGxtStringRaw);
                    leftText = gGxtStringRaw;
                    option.action = 11;
                }
            } else {
                leftText = TextGet(option.name);
            }

            switch (option.action) {
            case 24: rightText = OnOffText(m_PrefsFrameLimiter); break;
            case 25: rightText = OnOffText(m_PrefsShowSubtitles); break;
            case 26: rightText = OnOffText(m_PrefsUseWideScreen); break;
            case 30: rightText = OnOffText(m_PrefsUseBass); break;
            case 31: rightText = OnOffText(m_PrefsAutoRetune); break;
            case 33: rightText = OnOffText(m_PrefsShowLegend); break;
            case 35: rightText = OnOffText(m_PrefsDisplayHud); break;
            case 36: {
                static const char* const kLanguages[8] = {
                    "FEL_ENG", "FEL_FRE", "FEL_GER", "FEL_ITA",
                    "FEL_SPA", "FEL_RUS", "FEL_JPN", "FEL_KOR"};
                if (m_PrefsLanguage >= 0 && m_PrefsLanguage <= 7)
                    rightText = TextGet(kLanguages[m_PrefsLanguage]);
                break;
            }
            case 45: {
                static const char* const kFx[4] = {"FED_FXL", "FED_FXM",
                                                   "FED_FXH", "FED_FXV"};
                int32 quality = FxGetQuality();
                if (quality >= 0 && quality <= 3)
                    rightText = TextGet(kFx[quality]);
                break;
            }
            case 46:
                rightText = OnOffText(m_PrefsMipMap ? 1 : 0);
                if (!m_PrefsSavePhotosToGallery)
                    FontSetColor(CRGBA(14, 30, 47, 255));
                break;
            case 47: {
                char* buf = static_cast<char*>(MemoryCalloc(100, 1));
                if (m_PrefsResolutionDisp < 2) {
                    rightText = TextGet("FEM_OFF");
                } else {
                    // Function pointer at *RwEngineInstance+0x1D0,
                    // format "%d" (TERAMATI); signature INFERENSI.
                    using FormatFn = void (*)(char*, const char*,
                                              int32);
                    auto format = *reinterpret_cast<FormatFn*>(
                        static_cast<char*>(RwEngineInstanceRaw) +
                        0x1D0);
                    format(buf, "%d", m_PrefsResolutionDisp - 1);
                    static thread_local uint16 resolutionText[64];
                    AsciiToGxtChar(buf, resolutionText);
                    rightText = resolutionText;
                }
                MemoryFree(buf);
                break;
            }
            case 49:
                rightText = OnOffText(MousePointerStateHelperRaw[1]);
                break;
            case 50: rightText = OnOffText(m_PrefsJoyLeftXInvert); break;
            case 51: rightText = OnOffText(m_PrefsJoyLeftYInvert); break;
            case 52:
                rightText = OnOffText(m_PrefsJoyRightXInvert);
                break;
            case 53:
                rightText = OnOffText(m_PrefsJoyRightYInvert);
                break;
            case 54:
                rightText = OnOffText(m_PrefsJoyLeftAxisInvert);
                break;
            case 55:
                rightText = OnOffText(m_PrefsJoyRightAxisInvert);
                break;
            case 61:
                if (m_ControlMethod == 2)
                    rightText = TextGet("FET_TCH");
                else if (m_ControlMethod == 1)
                    rightText = TextGet("FET_CCN");
                else if (m_ControlMethod == 0)
                    rightText = TextGet("FET_SCN");
                break;
            case 62:
            case 63:
                rightText = TextGet("FEM_OFF");
                if (m_ControlMethod == 1)
                    FontSetColor(CRGBA(14, 30, 47, 255));
                break;
            case 66:
                if (m_PrefsAudioOutputMode == 2)
                    rightText = TextGet("FEA_PR3");
                else if (m_PrefsAudioOutputMode == 1)
                    rightText = TextGet("FEA_PR2");
                else if (m_PrefsAudioOutputMode == 0)
                    rightText = TextGet("FEA_PR1");
                break;
            case 67:
                rightText = OnOffText(m_PrefsAutoMediaScan ? 1 : 0);
                break;
            case 68:
                rightText =
                    OnOffText(m_PrefsSavePhotosToGallery ? 1 : 0);
                break;
            case 70:
                // Quirk: global, not this.
                rightText =
                    OnOffText(FrontEndMenuManager.m_PrefsMarketing);
                break;
            case 71:
            case 74:
            case 75:
            case 76:
            case 77:
            case 78:
            case 79:
            case 80:
            case 81:
            case 82: {
                // MobileSettings record: stride 40, keys char** at
                // +8, value +0x10, min +0x18 (TERAMATI offsets).
                char* record = mobileSettingsRaw +
                               (option.action - 71) * 40;
                int32 valueIndex =
                    *reinterpret_cast<int32*>(record + 0x10) -
                    *reinterpret_cast<int32*>(record + 0x18);
                char** keys =
                    *reinterpret_cast<char***>(record + 8);
                rightText = TextGet(keys[valueIndex]);
                if (option.action == 74 &&
                    *reinterpret_cast<int32*>(mobileSettingsRaw +
                                              0x88) == -1)
                    rightText = TextGet("FET_NOT");
                break;
            }
            default:
                break;
            }

            if (leftText)
                FontPrintString(StretchXOf(static_cast<float>(option.x)),
                                StretchYOf(static_cast<float>(option.y)),
                                leftText);
            if (rightText) {
                FontSetFontStyle(2);
                FontSetEdge(1);
                FontSetOrientation(2);
                FontSetScale(slotType
                                 ? StretchYConst(0.95f, 0.0021205356f)
                                 : StretchYConst(1.0f, 0.002232143f));
                FontPrintString(
                    static_cast<float>(width) -
                        StretchXConst(40.0f, 0.0625f),
                    StretchYOf(static_cast<float>(option.y)),
                    rightText);
            }

            if (leftText && i == CurrentOption && CurrentScreen != 2 &&
                CurrentScreen != 5) {
                float widthRatio =
                    static_cast<float>(width) / 640.0f;
                float margin = StretchXConst(40.0f, 0.0625f);
                if (static_cast<uint16>(highlightX) == 0) {
                    if (option.align == 2)
                        highlightX = static_cast<int32>(
                            widthRatio *
                                static_cast<float>(option.x) +
                            margin);
                    else if (option.align == 1)
                        highlightX = static_cast<int32>(
                            margin - widthRatio *
                                         static_cast<float>(option.x));
                    else
                        highlightX = static_cast<int32>(
                            margin -
                            widthRatio *
                                static_cast<float>(option.x) -
                            0.5f * FontGetStringWidth(leftText, 1, 0));
                }
                bool skipSprite = !InOptionsMenu ||
                    (CurrentScreen >= 0 && CurrentScreen <= 0x12 &&
                     ((1 << CurrentScreen) & 0x46000) != 0);
                if (!skipSprite) {
                    float left =
                        static_cast<float>(static_cast<int16>(highlightX));
                    float yStretch =
                        static_cast<float>(height) / 448.0f *
                        static_cast<float>(option.y);
                    FrontEndSprites[0].Draw(
                        CRect(left,
                              yStretch +
                                  StretchXConst(47.0f, 0.073437497f),
                              left + StretchXConst(32.0f, 0.05f),
                              yStretch -
                                  StretchXConst(5.0f, 0.0078125f)),
                        CRGBA(255, 255, 255, 255));
                }
            }
        }

        // Helper-text sync for resolution/AA pending changes.
        const char* currentName =
            screen.options[CurrentOption].name;
        if (m_PrefsResolutionDisp == m_PrefsResolution &&
            std::strcmp(currentName, "FED_RES") == 0 &&
            CurrentHelperMessage == 1)
            ResetHelperText();
        if (m_PrefsAntiAliasingDisp == m_PrefsAntiAliasing &&
            std::strcmp(currentName, "FED_AAS") == 0 &&
            CurrentHelperMessage == 1)
            ResetHelperText();
        if (m_PrefsResolutionDisp != m_PrefsResolution &&
            std::strcmp(currentName, "FED_RES") == 0)
            SetHelperText(1);
        if (m_PrefsAntiAliasingDisp != m_PrefsAntiAliasing) {
            if (std::strcmp(currentName, "FED_AAS") == 0)
                SetHelperText(1);
            if (m_PrefsAntiAliasingDisp != m_PrefsAntiAliasing &&
                std::strcmp(currentName, "FED_AAS") != 0 &&
                (CurrentScreen == 27 || CurrentScreen == 4)) {
                m_PrefsAntiAliasingDisp = m_PrefsAntiAliasing;
                SetHelperText(3);
            }
        }
        if (m_PrefsResolutionDisp != m_PrefsResolution &&
            std::strcmp(currentName, "FED_RES") != 0 &&
            (CurrentScreen == 27 || CurrentScreen == 4)) {
            m_PrefsResolutionDisp = m_PrefsResolution;
            SetHelperText(3);
        }

        if (option.action == 28 || option.action == 29 ||
            option.action == 64 || option.action == 65) {
            float fraction;
            if (option.action == 28)
                fraction =
                    static_cast<float>(m_PrefsMusicVolume) * 0.015625f;
            else if (option.action == 29)
                fraction =
                    static_cast<float>(m_PrefsSfxVolume) * 0.015625f;
            else if (option.action == 64)
                fraction = (m_PrefsLOD - 0.875f) / 0.875f;
            else
                fraction = mouseAccelRaw / 0.005f;
            int32 segWidth =
                width == 640
                    ? 3
                    : static_cast<int32>(static_cast<float>(width) *
                                         0.0046875002f);
            int32 sliderReturn = DisplaySlider(
                StretchXConst(500.0f, 0.78125f),
                StretchYConst(125.0f, 0.27901787f),
                StretchYConst(4.0f, 0.0089285718f),
                StretchYConst(20.0f, 0.044642858f),
                StretchXConst(100.0f, 0.15625f), fraction, segWidth);
            if (i == CurrentOption && !editingFlag) {
                float segFloat = StretchXConst(3.0f, 0.0046875002f);
                int32 y1, y2;
                if (option.action == 28) {
                    y1 = height == 448
                             ? 95
                             : static_cast<int32>(
                                   static_cast<float>(height) *
                                   0.21205357f);
                    y2 = height == 448
                             ? 120
                             : static_cast<int32>(
                                   static_cast<float>(height) *
                                   0.26785713f);
                } else {
                    y1 = height == 448
                             ? 125
                             : static_cast<int32>(
                                   static_cast<float>(height) *
                                   0.27901787f);
                    y2 = height == 448
                             ? 150
                             : static_cast<int32>(
                                   static_cast<float>(height) *
                                   0.33482143f);
                }
                int32 firstCode = option.action == 28   ? 11
                                  : option.action == 29 ? 13
                                  : option.action == 64 ? 9
                                                        : 15;
                int32 secondCode = option.action == 28   ? 10
                                   : option.action == 29 ? 12
                                   : option.action == 64 ? 8
                                                         : 14;
                if (CheckHover(
                        0,
                        static_cast<int32>(
                            static_cast<float>(sliderReturn) - segFloat),
                        y1, y2)) {
                    MouseInBounds = firstCode;
                } else {
                    int32 x1 = static_cast<int32>(
                        500.0f + static_cast<float>(width) *
                                     0.0046875002f);
                    int32 x2 = width == 640
                                   ? 640
                                   : static_cast<int32>(
                                         static_cast<float>(width) /
                                         640.0f *
                                         static_cast<float>(width));
                    if (!CheckHover(x1, x2, y1, y2)) {
                        MouseInBounds = 16;
                    } else {
                        MouseInBounds = secondCode;
                        if (StretchXConst(500.0f, 0.78125f) >
                            static_cast<float>(MousePosX)) {
                            MouseInBounds = 16;
                        } else if (option.action != 65 &&
                                   (static_cast<float>(y1) >
                                        static_cast<float>(MousePosY) ||
                                    static_cast<float>(y2) <
                                        static_cast<float>(MousePosY))) {
                            MouseInBounds = 16;
                        }
                    }
                }
            }
        }

        if (leftText) {
            lineAdvance += static_cast<float>(
                static_cast<int16>(
                    FontGetNumberLines(60.0f, lineAdvance, leftText)) *
                29);
            if (option.action == 32)
                lineAdvance += 70.0f;
        }
    }
}

// 0x5163D8.
void CMenuManager::MessageScreen(char* text, bool black, bool inFrame) {
    if (!inFrame) {
        void* camera = *reinterpret_cast<void**>(SceneRaw + 8);
        if (!RsCameraBeginUpdate(camera))
            return;
    }
    auto blackRect = [] {
        CSprite2d::DrawRect(
            CRect(0.0f, static_cast<float>(ScreenHeight()),
                  static_cast<float>(ScreenWidth()), 0.0f),
            CRGBA(0, 0, 0, 255));
    };
    if (black)
        blackRect();
    FrontEndSprites[0].SetRecipNearClip();
    CSprite2d::InitPerFrame();
    FontInitPerFrame();
    DefinedState2d();
    if (black)
        blackRect();
    SmallMessageScreen(text);
    FontRenderFontBuffer();
}

// 0x5164DC. Returns x of the last bright segment (0 if none).
int32 CMenuManager::DisplaySlider(float x, float y, float w, float h,
                                  float value, float max, int32 seg) {
    float top = std::fmax(w, h) + y;
    int32 result = 0;
    float padX = StretchXConst(2.0f, 0.003125f);
    float padY = StretchYConst(2.0f, 0.0044642859f);
    for (int32 i = 0; i < 16; i++) {
        float segX = x + static_cast<float>(i) * value * 0.0625f;
        float frac = static_cast<float>(i) * 0.0625f + 0.03125f;
        float segHeight =
            (static_cast<float>(i) * h +
             static_cast<float>(16 - i) * w) *
            0.0625f;
        bool bright = frac < max;
        if (bright)
            result = static_cast<int32>(segX);
        CSprite2d::DrawRect(
            CRect(segX + padX, top + padY,
                  segX + static_cast<float>(seg) + padX,
                  top - segHeight + padY),
            CRGBA(0, 0, 0, 200));
        CSprite2d::DrawRect(
            CRect(segX, top, segX + static_cast<float>(seg),
                  top - segHeight),
            bright ? CRGBA(172, 203, 241, 255)
                   : CRGBA(74, 90, 107, 255));
    }
    return result;
}

// 0x5166BC.
void CMenuManager::PrintRadioStationList() {
    int32 xPos = 44;
    for (int32 station = 1; station <= 12; station++) {
        if (station != m_PrefsRadioStation)
            FrontEndSprites[station].Draw(
                StretchXOf(static_cast<float>(xPos)),
                StretchYConst(300.0f, 0.66964286f),
                StretchXConst(35.0f, 0.0546875f),
                StretchYConst(35.0f, 0.078125f),
                CRGBA(255, 255, 255, 30));
        xPos += 47;
    }
    if (static_cast<uint8>(m_PrefsRadioStation - 1) <= 12)
        FrontEndSprites[m_PrefsRadioStation].Draw(
            StretchXOf(static_cast<float>(m_PrefsRadioStation * 47 - 15)),
            StretchYConst(290.0f, 0.6473214f),
            StretchXConst(60.0f, 0.09375f),
            StretchYConst(60.0f, 0.13392857f),
            CRGBA(255, 255, 255, 255));
}

// 0x5168E8.
void CMenuManager::JumpToGenericMessageScreen(int8 screen,
                                              const char* title,
                                              const char* heading) {
    SwitchToNewScreen(screen);
    if (screen == 20)
        aScreens[CurrentScreen].options[1].targetScreen = 1;
    else if (screen == 21)
        aScreens[CurrentScreen].options[1].targetScreen = 16;
    std::strncpy(aScreens[CurrentScreen].name, title, 8);
    std::strncpy(aScreens[CurrentScreen].options[0].name, heading, 8);
}

// 0x5169A4.
void CMenuManager::SwitchToNewScreen(int8 screen) {
    if (screen == 16 || screen == 5) {
        if (!IsPlayingGame())
            return;
        if (screen == 16 && CurrentScreen == 42)
            SaveGameFromMenuRaw = 1;
    }
    PreviousScreen = CurrentScreen;
    DisplayWarningScreenForUnboundControls = 0;
    ResetHelperText();
    if (CurrentScreen == 4) {
        m_PrefsAntiAliasingDisp = m_PrefsAntiAliasing;
        m_PrefsResolutionDisp = m_PrefsResolution;
    }
    int8 old = CurrentScreen;
    int8 next = old;
    if (screen != -2 && screen != 0) {
        CurrentOption = 0;
        CurrentScreen = screen;
        next = screen;
    }
    if (screen == -2) {
        if (m_MainMenu && old == 35)
            CurrentOption = 2;
        else if (m_MainMenu && old == 33)
            CurrentOption = 1;
        else if (m_MainMenu && old == 1)
            CurrentOption = 0;
        else
            CurrentOption = aScreens[old].field9;
        CurrentScreen = aScreens[old].prevScreen;
        next = CurrentScreen;
    } else if (screen == 0) {
        next = aScreens[old].options[CurrentOption].targetScreen;
        CurrentOption = 0;
        CurrentScreen = next;
    }
    if (next == 16)
        CurrentOption = 9;
    if (m_MainMenu) {
        if (next == 11)
            CurrentScreen = 13;
        else if (next == 8)
            bMissionPackGameRaw = CurrentSelectedMissionPack;
        else if (next == 6)
            bMissionPackGameRaw = 0;
    }
}

// 0x516B74.
void CMenuManager::ChangeLanguage(int8 language) {
    m_PrefsLanguage = language;
    bFrontEnd_ReloadObrTxtGxt = 1;
}

// 0x516B84.
void CMenuManager::Process() {
    InitialiseChangedLanguageSettings(false);
    UserInput();
    ProcessFileActions();
    if (CurrentScreen == 50) {
        OSServiceOpenLink("http://www.rockstarwarehouse.com/");
        CurrentScreen = 43;
    }
}

namespace {
// Inline SwitchToNewScreen head shared by ProcessFileActions and
// ProcessMenuOptions (no main-menu remaps in the original there).
void SwitchInline(CMenuManager& menu, int8 next, int32 option) {
    menu.PreviousScreen = menu.CurrentScreen;
    menu.DisplayWarningScreenForUnboundControls = 0;
    menu.ResetHelperText();
    if (menu.CurrentScreen == 4) {
        menu.m_PrefsAntiAliasingDisp = menu.m_PrefsAntiAliasing;
        menu.m_PrefsResolutionDisp = menu.m_PrefsResolution;
    }
    menu.CurrentOption = option;
    menu.CurrentScreen = next;
}
void SetScreenNames(int8 screen, const char* name,
                    const char* heading) {
    // 8-byte fields, NUL-padded (TERAMATI immediate stores).
    std::memset(aScreens[screen].name, 0, 8);
    std::memcpy(aScreens[screen].name, name, std::strlen(name));
    std::memset(aScreens[screen].options[0].name, 0, 8);
    std::memcpy(aScreens[screen].options[0].name, heading,
                std::strlen(heading));
}
} // namespace

// 0x516BD8. Two-call pattern per file action via function-local
// statics (first call arms, second performs).
void CMenuManager::ProcessFileActions() {
    static uint8 CurrentlyDeleting;
    static uint8 CurrentlySaving;
    static uint8 CurrentlyLoading;
    if (CurrentScreen == 13) {
        if (!CurrentlyLoading) {
            CurrentlyLoading = 1;
            return;
        }
        if (CheckSlotDataValid(MobileMenuSlot(), true)) {
            gMobileMenuRaw[0x6D] = 1;
            bMissionPackGameRaw = 0;
            CurrentlyLoading = 0;
        } else {
            SwitchInline(*this, 20, 0);
            aScreens[20].options[1].targetScreen = 1;
            std::strncpy(aScreens[20].name, "FET_LG", 8);
            SetScreenNames(20, aScreens[20].name, "FES_LCE");
            CurrentlyLoading = 0;
        }
    } else if (CurrentScreen == 18) {
        if (!(CurrentlySaving & 1)) {
            CurrentlySaving = 1;
            return;
        }
        bool fileOk = true;
        if (bMissionPackGameRaw) {
            CFileMgr::SetDirMyDocuments();
            std::sprintf(gStringRaw, "MPACK//MPACK%d//SCR.SCM",
                         bMissionPackGameRaw);
            unsigned long long file =
                CFileMgr::OpenFile(gStringRaw, "rb");
            if (!file)
                fileOk = false;
            else
                CFileMgr::CloseFile(file);
        }
        if (!fileOk && bMissionPackGameRaw) {
            SwitchInline(*this, 21, 0);
            aScreens[21].options[1].targetScreen = 16;
            std::strncpy(aScreens[21].name, "FET_SG", 8);
            SetScreenNames(21, aScreens[21].name, "FES_INM");
            CurrentlySaving = 0;
            return;
        }
        bool failed = PcSaveSaveSlot(
            static_cast<int8>(MobileMenuSlot()),
            SaveGameFromMenuRaw != 0);
        PcSavePopulateSlotInfo();
        if (!failed) {
            SwitchInline(*this, 19, 0);
        } else {
            SwitchInline(*this, 21, 0);
            aScreens[21].options[1].targetScreen = 16;
            std::strncpy(aScreens[21].name, "FET_SG", 8);
            SetScreenNames(21, aScreens[21].name, "FES_CMP");
        }
        CurrentlySaving = 0;
    } else if (CurrentScreen == 14) {
        if (!(CurrentlyDeleting & 1)) {
            CurrentlyDeleting = 1;
            return;
        }
        if (PcSaveDeleteSlot(static_cast<int8>(MobileMenuSlot()))) {
            PcSavePopulateSlotInfo();
            SwitchInline(*this, 15, 1);
            CurrentlyDeleting = 0;
        } else {
            SwitchInline(*this, 20, 0);
            aScreens[20].options[1].targetScreen = 1;
            SetScreenNames(20, "FES_DEL", "FES_DE");
            CurrentlyDeleting = 0;
        }
    }
}

// 0x517030.
void CMenuManager::ProcessUserInput(uint8 down, uint8 up, uint8 select,
                                    uint8 back, int8 sliderDir) {
    if (CurrentScreen == 44)
        return;
    if (CheckRedefineControlInput())
        return;
    sMenuScreen& screen = aScreens[CurrentScreen];
    if (down && GetNumberOfMenuOptions() >= 2) {
        bool first = true;
        for (;;) {
            if (CurrentScreen != 5 || !first)
                CurrentOption++;
            first = false;
            uint8 action = screen.options[CurrentOption].action;
            if (action == 20)
                continue;
            if (CurrentOption > 11 || action == 0)
                CurrentOption =
                    screen.options[0].action == 1 ? 1 : 0;
            break;
        }
    }
    if (up && GetNumberOfMenuOptions() >= 2) {
        int32 first = screen.options[0].action == 1 ? 1 : 0;
        if (CurrentOption > first) {
            do {
                CurrentOption--;
            } while (screen.options[CurrentOption].action == 20);
        } else if (CurrentOption <= 10) {
            int32 k = CurrentOption - 1;
            while (screen.options[CurrentOption + 1].action != 0 &&
                   k < 10) {
                k++;
                CurrentOption++;
            }
            if (screen.options[CurrentOption].action == 20) {
                do {
                    CurrentOption--;
                } while (screen.options[CurrentOption].action == 20);
            }
        }
    }
    if (select) {
        if (CurrentScreen == 39) {
            m_bJustEnteredOption = true;
            m_EditingControlOptions = 1;
            pControlEdit = &m_KeyPressedCode;
            MouseInBounds = 16;
        }
        ProcessMenuOptions(0, &back, select);
    }
    if (sliderDir != 0 &&
        screen.options[CurrentOption].type == 15) {
        ProcessMenuOptions(sliderDir, &back, 0);
        CheckSliderMovement(sliderDir);
    }
}

// 0x5172C0. Cached by screen (TERAMATI statics).
uint8 CMenuManager::GetNumberOfMenuOptions() {
    if (CurrentScreen == 2 || CurrentScreen == 5)
        return 2;
    static int32 oldCurrentScreen = -99; // .data initial
    static uint8 numOptions;
    if (oldCurrentScreen == CurrentScreen)
        return numOptions;
    uint8 num = 0;
    for (int32 i = 0; i < 12; i++) {
        uint8 action = aScreens[CurrentScreen].options[i].action;
        if (action == 0)
            break;
        if (action != 1 && action != 20)
            num++;
    }
    numOptions = num;
    oldCurrentScreen = CurrentScreen;
    return num;
}

// 0x517504. Toggles here are field = field == 0 ? 1 : 0
// (ProcessPCMenuOptions uses XOR instead; both TERAMATI).
void CMenuManager::ProcessMenuOptions(int8 dir, uint8* back,
                                      uint8 select) {
    sMenuOption& option = aScreens[CurrentScreen].options[CurrentOption];
    if (DisplayTheMouse &&
        !CheckHover(0, ScreenWidth(),
                    static_cast<int32>(StretchYOf(
                        static_cast<float>(option.y))),
                    static_cast<int32>(StretchYOf(
                        static_cast<float>(option.y + 25)))))
        return;
    if (ProcessPCMenuOptions(dir, select))
        return;
    switch (option.action) {
    case 2:
        *back = 1;
        break;
    case 3:
    case 4:
    case 5:
        SwitchToNewScreen(option.targetScreen);
        break;
    case 10:
        ProcessMissionPackNewGame();
        break;
    case 11:
        CurrentSelectedMissionPack =
            MissionPack[CurrentOption - 2].id;
        SwitchInline(*this, 8, 0);
        if (m_MainMenu)
            bMissionPackGameRaw = CurrentSelectedMissionPack;
        break;
    case 12:
        if (m_MainMenu)
            bMissionPackGameRaw = CurrentSelectedMissionPack;
        break;
    case 13: {
        if (option.type < 1 || option.type > 10)
            break;
        int32 slot = CurrentOption == 1 ? 8 : CurrentOption - 2;
        MobileMenuSlot() = slot;
        if (CurrentScreen == 10) {
            if (msSlotsRaw[slot] == 1)
                break;
            SwitchInline(*this, 12, 0);
        } else if (CurrentScreen == 9) {
            if (static_cast<uint32>(msSlotsRaw[slot] - 1) < 2)
                break;
            // Direct 11, bypassing SwitchToNewScreen's 11 -> 13.
            SwitchInline(*this, m_MainMenu ? 11 : 13, 0);
        }
        break;
    }
    case 14:
        bMissionPackGameRaw = 0;
        break;
    case 18: {
        if (option.type < 1 || option.type > 10)
            break;
        int32 slot = CurrentOption == 1 ? 8 : CurrentOption - 2;
        MobileMenuSlot() = slot;
        SwitchInline(*this, 17, 0);
        break;
    }
    case 23:
        m_DisplayControllerOnFoot = m_DisplayControllerOnFoot == 0;
        break;
    case 25:
        m_PrefsShowSubtitles = m_PrefsShowSubtitles == 0;
        SaveSettings();
        break;
    case 26:
        m_PrefsUseWideScreen = m_PrefsUseWideScreen == 0;
        SaveSettings();
        break;
    case 30:
        m_PrefsUseBass = m_PrefsUseBass == 0;
        AudioEngine.SetBassEnhanceOnOff(m_PrefsUseBass);
        SaveSettings();
        break;
    case 31:
        m_PrefsAutoRetune = m_PrefsAutoRetune == 0;
        AudioEngine.SetRadioAutoRetuneOnOff(m_PrefsAutoRetune);
        SaveSettings();
        break;
    case 32:
        ScrollRadioStations(dir);
        break;
    case 33:
        m_PrefsShowLegend = m_PrefsShowLegend == 0;
        break;
    case 35:
        m_PrefsDisplayHud = m_PrefsDisplayHud == 0;
        SaveSettings();
        break;
    case 36: {
        m_previousLanguage = -99;
        if (dir > 0)
            m_PrefsLanguage =
                m_PrefsLanguage == 4 ? 0 : m_PrefsLanguage + 1;
        else
            m_PrefsLanguage =
                m_PrefsLanguage == 0 ? 4 : m_PrefsLanguage - 1;
        bFrontEnd_ReloadObrTxtGxt = 1;
        InitialiseChangedLanguageSettings(false);
        SaveSettings();
        break;
    }
    case 70:
        m_PrefsMarketing = m_PrefsMarketing == 0;
        break;
    default:
        break;
    }
}

// 0x5179D8.
void CMenuManager::CheckSliderMovement(int8 dir) {
    uint8 action =
        aScreens[CurrentScreen].options[CurrentOption].action;
    switch (action) {
    case 28:
    case 29: {
        int8& volume =
            action == 28 ? m_PrefsMusicVolume : m_PrefsSfxVolume;
        int32 value = static_cast<uint8>(volume) + dir * 4;
        if (value & 0x80)
            value = 0;
        if (static_cast<int8>(value) >= 64)
            value = 64;
        volume = static_cast<int8>(value);
        if (action == 28)
            AudioEngine.SetMusicMasterVolume(volume);
        else
            AudioEngine.SetEffectsMasterVolume(volume);
        SaveSettings();
        break;
    }
    case 64: {
        float delta = dir > 0 ? 0.0546875f : -0.0546875f;
        m_PrefsLOD = std::fmax(std::fmin(m_PrefsLOD + delta, 1.75f),
                               0.875f);
        msLodDistScaleRaw = m_PrefsLOD;
        SaveSettings();
        break;
    }
    case 65:
        mouseAccelRaw = std::fmin(
            std::fmax(mouseAccelRaw +
                          static_cast<float>(dir) * 0.005f / 15.0f,
                      0.0003125f),
            0.005f);
        SaveSettings();
        break;
    default:
        break;
    }
}

// 0x517B38. Wrap transcribed literally (TERAMATI csinc step).
void CMenuManager::ScrollRadioStations(int8 dir) {
    if (m_PrefsRadioStation == 0)
        return;
    if (AudioEngine.IsCutsceneTrackActive())
        return;
    int32 value = static_cast<uint8>(m_PrefsRadioStation) +
                  static_cast<uint8>(dir);
    if (static_cast<int8>(value) < 1)
        value = 13;
    value = static_cast<int8>(value) <= 13 ? value + 1 : 0;
    m_PrefsRadioStation = static_cast<int8>(value);
    SaveSettings();
}

namespace {
// Shared CheckFrontEnd*Input body; the discarded first GetPad(0)
// is in the original (TERAMATI).
bool8 FrontEndDirectionInput(int32 key, int16 CControllerState::*field) {
    CPad::GetPad(0);
    if (LibKeyboardPressed(key))
        return 1;
    CPad* pad = CPad::GetPad(0);
    return pad->NewState.*field != 0 && pad->OldState.*field == 0;
}
} // namespace

// 0x517BB0 / 0x517C04 / 0x517C58 / 0x517CAC.
bool8 CMenuManager::CheckFrontEndUpInput() {
    return FrontEndDirectionInput(0x4F, &CControllerState::DPadUp);
}
bool8 CMenuManager::CheckFrontEndDownInput() {
    return FrontEndDirectionInput(0x50, &CControllerState::DPadDown);
}
bool8 CMenuManager::CheckFrontEndLeftInput() {
    return FrontEndDirectionInput(0x51, &CControllerState::DPadLeft);
}
bool8 CMenuManager::CheckFrontEndRightInput() {
    return FrontEndDirectionInput(0x52, &CControllerState::DPadRight);
}

// 0x517D00. PreviousBriefs entry stride 0x30, pointer at +0x38
// (TERAMATI offsets; layout BELUM TERBUKTI).
void CMenuManager::AdditionalOptionInput(uint8* upFlag,
                                         uint8* downFlag) {
    if (CurrentScreen != 2)
        return;
    if (CheckFrontEndUpInput() && BriefDisplay <= 0x12 &&
        *reinterpret_cast<void**>(previousBriefsRaw +
                                  BriefDisplay * 0x30 + 0x38) !=
            nullptr) {
        BriefDisplay++;
        *upFlag = 1;
    }
    if (CheckFrontEndDownInput() && BriefDisplay >= 4) {
        BriefDisplay--;
        *downFlag = 1;
    }
}

// 0x517DE0.
bool8 CMenuManager::HasLanguageChanged() {
    if (m_previousLanguage == m_PrefsLanguage)
        return 0;
    m_previousLanguage = m_PrefsLanguage;
    return 1;
}

// 0x517E08. Parameter b is unused in the original.
void CMenuManager::DrawWindow(CRect const& rect, char* title,
                              uint8 alpha, CRGBA colour, uint8,
                              uint8 drawRect) {
    if (drawRect)
        CSprite2d::DrawRect(rect, colour);
    if (!title || !title[0])
        return;
    FontSetWrapx(rect.right);
    uint8 grey = static_cast<uint8>(0xE1 - alpha);
    FontSetColor(CRGBA(grey, grey, grey, 255));
    FontSetDropColor(CRGBA(0, 0, 0, 255));
    FontSetEdge(2);
    FontSetOrientation(1);
    FontSetFontStyle(0);
    FontSetScale(static_cast<float>(ScreenHeight()) / 448.0f * 1.4f);
    FontSetProportional(1);
    float x = rect.left +
              static_cast<float>(ScreenWidth()) / 640.0f * 10.0f;
    float y = std::fmin(rect.bottom, rect.top) +
              static_cast<float>(ScreenHeight()) / 448.0f * -16.0f;
    FontPrintString(x, y, TextGet(title));
}

// 0x517F50.
void CMenuManager::DrawWindowedText(float x, float y, float w,
                                    char* title, char* text,
                                    uint8 orientation) {
    float widthRatio = static_cast<float>(ScreenWidth()) / 640.0f;
    FontSetWrapx(x + w - widthRatio * 10.0f);
    FontSetRightJustifyWrap(x - w + widthRatio * 10.0f);
    FontSetCentreSize(w + widthRatio * 10.0f * -2.0f);
    FontSetFontStyle(1);
    FontSetOrientation(orientation);
    FontSetScale(StretchYConst(1.0f, 0.002232143f));
    CRect rect;
    FontGetTextRect(&rect, x, y, TextGet(text));
    rect.left -= 4.0f;
    rect.bottom += StretchYConst(22.0f, 0.049107142f);
    CSprite2d::DrawRect(rect, CRGBA(0, 0, 0, 190));
    FontSetColor(CRGBA(225, 225, 225, 255));
    FontSetDropColor(CRGBA(0, 0, 0, 255));
    FontSetEdge(2);
    FontSetOrientation(1);
    FontSetFontStyle(0);
    FontSetScale(static_cast<float>(ScreenHeight()) / 448.0f * 1.4f);
    FontSetWrapx(rect.right);
    if (title && title[0])
        FontPrintString(
            rect.left + widthRatio * 20.0f,
            rect.top +
                static_cast<float>(ScreenHeight()) / -448.0f * 16.0f,
            TextGet(title));
    if (text && text[0]) {
        FontSetWrapx(x + w - widthRatio * 10.0f);
        FontSetRightJustifyWrap(x - w + widthRatio * 10.0f);
        FontSetCentreSize(w + widthRatio * 10.0f * -2.0f);
        FontSetFontStyle(1);
        FontSetOrientation(orientation);
        FontSetScale(StretchYConst(1.0f, 0.002232143f));
        FontSetColor(HudColoursGetRGBA(3));
        FontSetDropShadowPosition(2);
        FontSetDropColor(CRGBA(0, 0, 0, 255));
        FontPrintString(
            x,
            y + static_cast<float>(ScreenHeight()) / 448.0f * 15.0f,
            TextGet(text));
    }
}

// 0x5182F0.
void CMenuManager::SmallMessageScreen(const char* text) {
    FontSetBackground(0, 0);
    FontSetProportional(1);
    FontSetFontStyle(1);
    FontSetCentreSize(static_cast<float>(ScreenWidth()) / 640.0f *
                      430.0f);
    FontSetOrientation(0);
    FontSetColor(HudColoursGetRGBA(5));
    FontSetDropShadowPosition(0);
    FontSetScale(StretchYConst(1.0f, 0.002232143f));
    float left = StretchXConst(95.0f, 0.1484375f);
    CSprite2d::DrawRect(
        CRect(left,
              static_cast<float>(ScreenHeight()) -
                  StretchYConst(165.0f, 0.36830357f),
              static_cast<float>(ScreenWidth()) - left,
              StretchYConst(125.0f, 0.27901787f)),
        CRGBA(0, 0, 0, 255));
    int16 lines = FontGetNumberLines(
        StretchXConst(320.0f, 0.5f),
        StretchYConst(135.0f, 0.3013393f), TextGet(text));
    float y;
    if (lines >= 2)
        y = ScreenHeight() == 448
                ? 200.0f - 9.0f * static_cast<float>(lines)
                : static_cast<float>(ScreenHeight()) * 0.44642857f -
                      static_cast<float>(ScreenHeight()) *
                          0.020089285f * static_cast<float>(lines);
    else
        y = StretchYConst(190.0f, 0.42410713f);
    int32 yPix = static_cast<int32>(y);
    uint16* gxt = TextGet(text);
    // Quirk (TERAMATI): the CD-key comparisons can never all pass,
    // so the conversion effectively always runs when the flag byte
    // at TheText+0x42 is clear.
    if (TheTextRaw[0x42] == 0 &&
        !(strcasecmp("NOCD", text) == 0 &&
          strcasecmp("OPENCD", text) == 0 &&
          strcasecmp("WRONGCD", text) == 0 &&
          strcasecmp("CDERROR", text) == 0))
        AsciiToGxtChar(TheTextRaw + 0x4C, gxt);
    FontPrintString(StretchXConst(320.0f, 0.5f),
                    static_cast<float>(yPix), gxt);
}

namespace {
bool MouseMoved(CMenuManager& menu) {
    return menu.oldMousePosX != 0 && menu.oldMousePosY != 0 &&
           (menu.oldMousePosX != menu.MousePosX ||
            menu.oldMousePosY != menu.MousePosY);
}
bool MouseLeftJustDown() {
    return CPad::NewMouseControllerState.m_bLeftButton &&
           !CPad::OldMouseControllerState.m_bLeftButton;
}
bool MouseLeftJustUp() {
    return !CPad::NewMouseControllerState.m_bLeftButton &&
           CPad::OldMouseControllerState.m_bLeftButton;
}
bool WheelUpJustDown() {
    return CPad::NewMouseControllerState.m_bWheelMovedUp &&
           !CPad::OldMouseControllerState.m_bWheelMovedUp;
}
bool WheelDownJustDown() {
    return CPad::NewMouseControllerState.m_bWheelMovedDown &&
           !CPad::OldMouseControllerState.m_bWheelMovedDown;
}
bool ButtonJustDown(int16 CControllerState::*field) {
    CPad* pad = CPad::GetPad(0);
    return pad->NewState.*field != 0 && pad->OldState.*field == 0;
}
} // namespace

// 0x5185C8.
void CMenuManager::UserInput() {
    if (DisplayWarningScreenForUserTrackScanning ||
        DisplayWarningScreenForUnboundControls)
        return;
    uint8 back = 0, select = 0, up = 0, down = 0;

    if (!DisplayTheMouse && MouseMoved(*this))
        DisplayTheMouse = 1;
    static int8 oldOption; // .data (TERAMATI)
    oldOption = static_cast<int8>(CurrentOption);
    bool hoverBreak = false;
    for (int32 i = 0; i < 12 && !hoverBreak; i++) {
        sMenuOption& option = aScreens[CurrentScreen].options[i];
        if (option.action >= 2) {
            FontGetStringWidth(TextGet(option.name), 1, 0);
            if (StretchYOf(static_cast<float>(option.y)) <
                    static_cast<float>(MousePosY) &&
                StretchYOf(static_cast<float>(option.y + 26)) >
                    static_cast<float>(MousePosY)) {
                static int32 oldScreen; // guard only in original
                (void)oldScreen;
                CurrentMouseOption = i;
                if (MouseMoved(*this)) {
                    CurrentOption = i;
                    DisplayTheMouse = 1;
                }
                uint8 action = option.action;
                if (action == 32 || action == 33 || action == 64 ||
                    action == 65 || action == 66) {
                    hoverBreak = true;
                    break;
                }
                MouseInBounds = 2;
                if (!DisplayTheMouse)
                    hoverBreak = true;
                break;
            }
        }
        if (DisplayTheMouse) {
            CurrentMouseOption = oldOption;
            CurrentOption = oldOption;
        }
    }
    if (DisplayTheMouse && CurrentOption != oldOption) {
        if (aScreens[CurrentScreen].options[CurrentOption].action ==
            1) {
            CurrentOption++;
            CurrentMouseOption++;
        }
        AudioEngine.ReportFrontendAudioEvent(3, 0.0f, 1.0f);
    }
    oldMousePosX = MousePosX;
    oldMousePosY = MousePosY;
    MousePosX = WinMousePosX;
    MousePosY = WinMousePosY;
    if (MousePosX < 0)
        MousePosX = 0;
    if (MousePosX > ScreenWidth())
        MousePosX = ScreenWidth();
    if (MousePosY < 0)
        MousePosY = 0;
    if (MousePosY > ScreenHeight())
        MousePosY = ScreenHeight();

    int32 sliderDir = 0;
    if (CurrentScreen == 39) {
        if (!DisplayWarningScreenForUnboundControls)
            RedefineScreenUserInput(&select, &back);
    } else {
        if (GetNumberOfMenuOptions() >= 2) {
            AdditionalOptionInput(&up, &down);
            if (CheckFrontEndDownInput()) {
                DisplayTheMouse = 0;
                down = 1;
            } else if (CheckFrontEndUpInput()) {
                DisplayTheMouse = 0;
                up = 1;
            }
        }
        if (CurrentOption == 0 && CurrentScreen == 42) {
            CPad::GetPad(0);
            if (!LibKeyboardState(0x35)) {
                DisplayTheMouse = 0;
                select = 1;
            } else {
                CPad* pad = CPad::GetPad(0);
                if (pad->NewState.ButtonCross == 0 &&
                    pad->OldState.ButtonCross != 0) {
                    DisplayTheMouse = 0;
                    select = 1;
                }
            }
        } else {
            CPad::GetPad(0);
            if (LibKeyboardPressed(0x35) ||
                ButtonJustDown(&CControllerState::ButtonCross)) {
                DisplayTheMouse = 0;
                select = 1;
            }
        }
        CPad::GetPad(0);
        if (MouseLeftJustUp() && MouseInBounds == 2) {
            if (CurrentScreen == 5) {
                if (StretchYOf(388.0f) <
                    static_cast<float>(MousePosY))
                    select = 1;
            } else if (DisplayTheMouse) {
                select = 1;
            }
        }
        CPad::GetPad(0);
        if (CPad::NewMouseControllerState.m_bLeftButton &&
            MouseInBounds <= 15) {
            if (MouseInBounds == 6 || MouseInBounds == 8 ||
                MouseInBounds == 10 || MouseInBounds == 12 ||
                MouseInBounds == 14)
                CheckSliderMovement(1);
            else if (MouseInBounds == 7 || MouseInBounds == 9 ||
                     MouseInBounds == 11 || MouseInBounds == 13 ||
                     MouseInBounds == 15)
                CheckSliderMovement(-1);
        }
        CPad::GetPad(0);
        bool leftRight = MouseLeftJustDown();
        if (!leftRight) {
            CPad::GetPad(0);
            leftRight = LibKeyboardPressed(0x51);
        }
        if (!leftRight) {
            CPad::GetPad(0);
            leftRight = LibKeyboardPressed(0x52);
        }
        if (!leftRight)
            leftRight = ButtonJustDown(&CControllerState::DPadLeft);
        if (!leftRight)
            leftRight = ButtonJustDown(&CControllerState::DPadRight);
        if (!leftRight) {
            CPad::GetPad(0);
            leftRight = WheelUpJustDown();
        }
        if (!leftRight) {
            CPad::GetPad(0);
            leftRight = WheelDownJustDown();
        }
        if (leftRight) {
            uint8 action =
                aScreens[CurrentScreen].options[CurrentOption].action;
            if (action == 32 || action == 33 || action == 64 ||
                action == 65)
                AudioEngine.ReportFrontendAudioEvent(1, 0.0f, 1.0f);
            else if (action == 29)
                AudioEngine.ReportFrontendAudioEvent(5, 0.0f, 1.0f);
        }
        bool backPressed =
            ButtonJustDown(&CControllerState::ButtonTriangle);
        if (!backPressed) {
            CPad::GetPad(0);
            backPressed = CPad::GetPad(0)->GetEscapeJustDown();
        }
        if (backPressed) {
            int8 screen = CurrentScreen;
            if (screen != 14 && screen != 16 && screen != 18 &&
                screen != 22 && screen != 34 && screen != 36 &&
                screen != 42 && screen != 44) {
                DisplayTheMouse = 0;
                back = 1;
            }
        }
        if (down || up || select)
            back = 0;
    }

    // Held left/right with 201 ms debounce (two statics).
    static uint32 LastKeyPressLeft;
    static uint32 LastKeyPressRight;
    auto sliderAction = [this] {
        uint8 action =
            aScreens[CurrentScreen].options[CurrentOption].action;
        return action == 32 || action == 33 || action == 58 ||
               action == 59 || action == 61 || action == 62 ||
               action == 63;
    };
    bool leftHeld = LibKeyboardIsDown(0x51);
    if (!leftHeld) {
        CPad::GetPad(0);
        leftHeld = CPad::GetPad(0)->GetPedWalkLeftRight() < 0;
    }
    if (!leftHeld) {
        CPad::GetPad(0);
        leftHeld = CPad::GetPad(0)->NewState.DPadLeft != 0;
    }
    if (leftHeld) {
        uint32 now = CTimer::m_snTimeInMillisecondsPauseMode;
        if (now - LastKeyPressLeft >= 201) {
            sliderDir = sliderAction() ? -1 : 0;
            LastKeyPressLeft = now;
        }
    } else {
        bool rightHeld = LibKeyboardIsDown(0x52);
        if (!rightHeld) {
            CPad::GetPad(0);
            rightHeld = CPad::GetPad(0)->GetPedWalkLeftRight() > 0;
        }
        if (!rightHeld) {
            CPad::GetPad(0);
            rightHeld = CPad::GetPad(0)->NewState.DPadRight != 0;
        }
        if (rightHeld) {
            uint32 now = CTimer::m_snTimeInMillisecondsPauseMode;
            if (now - LastKeyPressRight >= 201) {
                sliderDir = sliderAction() ? 1 : 0;
                LastKeyPressRight = now;
            }
        }
    }
    CPad::GetPad(0);
    if (WheelUpJustDown()) {
        if (CurrentScreen != 5)
            sliderDir = 1;
    } else {
        CPad::GetPad(0);
        if (WheelDownJustDown() && CurrentScreen != 5)
            sliderDir = -1;
    }
    if (CheckFrontEndRightInput()) {
        sliderDir = 1;
        DisplayTheMouse = 0;
    } else if (CheckFrontEndLeftInput()) {
        sliderDir = -1;
        DisplayTheMouse = 0;
    }
    ProcessUserInput(down, up, select, back,
                     static_cast<int8>(sliderDir));
}

// 0x518E10.
void CMenuManager::RedefineScreenUserInput(uint8* select, uint8* back) {
    if (m_EditingControlOptions)
        return;
    int32 count = 0; // only set on screen 39 in the original
    if (CurrentScreen == 39)
        count = RedefiningControls
                    ? 25
                    : (m_ControlMethod == 0 ? 22 : 28);
    CPad::GetPad(0);
    if (LibKeyboardPressed(0x35) ||
        ButtonJustDown(&CControllerState::ButtonCross)) {
        DisplayTheMouse = 0;
        *select = 1;
    }
    CPad::GetPad(0);
    if (LibKeyboardPressed(0x1A) && CurrentScreen == 39 &&
        !JustExitedRedefine) {
        MouseInBounds = 16;
        m_EditingControlOptions = 1;
        m_bJustEnteredOption = true;
        m_DeleteAllBoundControls = 1;
        pControlEdit = &m_KeyPressedCode;
    }
    JustExitedRedefine = 0;
    static uint32 LastPressed;
    uint32 now = CTimer::m_snTimeInMillisecondsPauseMode;
    if (now - LastPressed >= 201) {
        for (int32 i = 0; i < 5; i++)
            key_pressed[i] = 0;
        LastPressed = now;
    }
    bool upWheel = false;
    bool up = LibKeyboardIsDown(0x4F);
    if (!up)
        up = ButtonJustDown(&CControllerState::DPadUp);
    if (!up) {
        CPad::GetPad(0);
        up = WheelUpJustDown();
        upWheel = up;
    }
    if (up) {
        DisplayTheMouse = upWheel ? 1 : 0;
        if (!key_pressed[2]) {
            key_pressed[2] = 1;
            LastPressed = CTimer::m_snTimeInMillisecondsPauseMode;
            if (ListSelection == 0)
                ListSelection = static_cast<uint8>(count) - 1;
            else if (ListSelection - 1 >= 0)
                ListSelection--;
        }
    } else {
        key_pressed[2] = 0;
    }
    bool downWheel = false;
    bool down = LibKeyboardIsDown(0x50);
    if (!down)
        down = ButtonJustDown(&CControllerState::DPadDown);
    if (!down) {
        CPad::GetPad(0);
        down = WheelDownJustDown();
        downWheel = down;
    }
    if (down) {
        DisplayTheMouse = downWheel ? 1 : 0;
        if (!key_pressed[3]) {
            key_pressed[3] = 1;
            LastPressed = CTimer::m_snTimeInMillisecondsPauseMode;
            if (ListSelection == static_cast<uint8>(count) - 1)
                ListSelection = 0;
            else if (ListSelection < count - 1)
                ListSelection++;
        }
    } else {
        key_pressed[3] = 0;
    }
    CPad::GetPad(0);
    if (CPad::GetPad(0)->GetEscapeJustDown() ||
        ButtonJustDown(&CControllerState::ButtonTriangle)) {
        DisplayTheMouse = 0;
        *back = 1;
    }
    CPad::GetPad(0);
    if (MouseLeftJustDown() && MouseInBounds == 3)
        *back = 1;
    CPad::GetPad(0);
    if (MouseLeftJustDown() && MouseInBounds == 4) {
        AudioEngine.ReportFrontendAudioEvent(1, 0.0f, 1.0f);
        MouseInBounds = 5;
    }
    if (*back) {
        if (MenuIsAbleToQuit) {
            RedefiningControls = RedefiningControls == 0 ? 1 : 0;
            DrawControllerBound(0x45, true);
            if (!MenuIsAbleToQuit)
                DisplayWarningScreenForUnboundControls =
                    RedefiningControls ? 2 : 1;
        } else {
            DisplayWarningScreenForUnboundControls = 3;
        }
    }
}

namespace {
// On-foot action remap (TERAMATI switch 0x5191C4). -1 = blank row.
int32 OnFootBoundAction(int32 tableAction, int8 controlMethod) {
    switch (tableAction) {
    case 0: case 1: case 2: case 3: case 4: case 5: case 6: case 7:
        return tableAction;
    case 8: case 9: case 40: case 41:
        return 0;
    case 10: return 47;
    case 11: return 48;
    case 12: return 49;
    case 13: return 50;
    case 14: return 8;
    case 15: return 9;
    case 16: return 10;
    case 22: return 11;
    case 23: return 12;
    case 24: return 13;
    case 26: return 45;
    case 27: return 15;
    case 28: return 16;
    case 29: return 17;
    case 34: return 14;
    case 36: return controlMethod == 0 ? 32 : -1;
    case 37: return controlMethod == 0 ? 33 : -1;
    case 38: return 51;
    case 39: return 52;
    case 42: return 44;
    default: return -1;
    }
}
} // namespace

// 0x5191C4.
void CMenuManager::DrawControllerBound(uint16 y, bool check) {
    int32 step;
    int32 count;
    if (RedefiningControls == 1) {
        step = 13;
        count = 25;
    } else if (RedefiningControls == 0) {
        step = m_ControlMethod == 0 ? 15 : 11;
        count = m_ControlMethod == 0 ? 22 : 28;
    } else {
        return;
    }
    float yStretch = StretchYOf(static_cast<float>(y));
    int32 yCur = y + step;
    for (int32 i = 0; i < count; i++) {
        float xBase = StretchXOf(270.0f);
        FontSetColor(CRGBA(255, 255, 255, 255));
        int32 action = 0;
        if (RedefiningControls == 1) {
            int32 tableAction = kActionsInCar[i];
            if ((tableAction >= 0 && tableAction <= 39) ||
                tableAction == 42)
                action = kInCarBoundAction[tableAction];
        } else {
            action = OnFootBoundAction(kActionsOnFoot[i],
                                       m_ControlMethod);
        }
        int32 w21 = y;
        if (i == ListSelection && !check) {
            int32 yPix = static_cast<int16>(ListSelection * step + y + 1);
            w21 = yPix;
            FontSetColor(CRGBA(255, 255, 255, 255));
            CSprite2d::DrawRect(
                CRect(StretchXOf(260.0f),
                      StretchYOf(static_cast<float>(yPix + 10)),
                      static_cast<float>(ScreenWidth()) -
                          StretchXOf(20.0f),
                      StretchYOf(static_cast<float>(yPix))),
                CRGBA(172, 203, 241, 255));
        }
        FontSetOrientation(1);
        FontSetScale(StretchYOf(0.6f));
        FontSetFontStyle(1);
        FontSetWrapx(static_cast<float>(ScreenWidth()) +
                     StretchXOf(100.0f));
        bool selected = i == ListSelection;
        if (action != -1) {
            int32 xPix = static_cast<int32>(xBase);
            float printY =
                static_cast<float>(static_cast<int32>(yStretch));
            int32 bound = 0;
            bool deleteAll = m_DeleteAllNextDefine && selected;
            if (!deleteAll) {
                for (int32 order = 1; order <= 4; order++) {
                    if (order > 1 && m_DeleteAllNextDefine && selected)
                        break;
                    uint16* text =
                        ControlsManager
                            .GetControllerSettingTextWithOrderNumber(
                                static_cast<e_ControllerAction>(action),
                                static_cast<eContSetOrder>(order));
                    if (text) {
                        bound++;
                        if (!check)
                            FontPrintString(
                                static_cast<float>(xPix), printY, text);
                        xPix = static_cast<int32>(
                            StretchXOf(75.0f) +
                            static_cast<float>(xPix));
                    }
                }
                w21 = xPix;
            }
            if (action == -2) {
                FontSetColor(CRGBA(0, 0, 0, 255));
                if (!check)
                    FontPrintString(static_cast<float>(xPix), printY,
                                    TextGet("FEC_CMP"));
            } else if (bound == 0 && !deleteAll) {
                MenuIsAbleToQuit = 0;
                if (!(selected && m_EditingControlOptions)) {
                    FontSetColor(CRGBA(200, 50, 50, 255));
                    if (!check)
                        FontPrintString(static_cast<float>(w21),
                                        printY, TextGet("FEC_UNB"));
                }
                if (selected)
                    goto flashHelper;
            } else if (selected) {
                OptionToChange = action;
                goto flashHelper;
            }
        }
        goto endRow;
    flashHelper:
        if (m_EditingControlOptions) {
            static uint8 ColourSwitch;
            static uint32 LastFlash;
            uint32 now = CTimer::m_snTimeInMillisecondsPauseMode;
            if (now - LastFlash >= 151) {
                ColourSwitch = ColourSwitch == 0 ? 1 : 0;
                LastFlash = now;
            }
            if (ColourSwitch) {
                FontSetColor(CRGBA(0, 0, 0, 255));
                uint16* text = TextGet("FEC_QUE");
                if (!check)
                    FontPrintString(static_cast<float>(y),
                                    static_cast<float>(
                                        static_cast<int32>(yStretch)),
                                    text);
            }
            if (m_DeleteAllBoundControls) {
                DisplayHelperText(const_cast<char*>("FET_CIG"));
                CanBeDefined = 0;
                m_DeleteAllBoundControls = 0;
            } else {
                DisplayHelperText(const_cast<char*>("FET_RIG"));
                CanBeDefined = 1;
            }
        } else {
            DisplayHelperText(const_cast<char*>("FET_CIG"));
            CanBeDefined = 0;
            m_DeleteAllBoundControls = 0;
        }
    endRow:
        if (selected)
            DisplayHelperText(const_cast<char*>("FET_EIG"));
        yStretch = StretchYOf(static_cast<float>(yCur));
        yCur += step;
    }
}

// 0x519988.
void CMenuManager::DrawQuitGameScreen() {
    DisplayTheMouse = 0;
    CSprite2d::DrawRect(
        CRect(0.0f, static_cast<float>(ScreenHeight()),
              static_cast<float>(ScreenWidth()), 0.0f),
        CRGBA(0, 0, 0, 255));
    MenuSaveSettings();
    RsEventHandler(30, nullptr);
}

// 0x5199FC.
void CMenuManager::DrawControllerSetupScreen() {
    uint16* labels[44] = {};
    auto get = [](const char* key) { return TextGet(key); };
    labels[0] = get("FEC_FIR");
    labels[1] = get("FEC_FIA");
    labels[2] = get("FEC_NWE");
    labels[3] = get("FEC_PWE");
    labels[4] = get(RedefiningControls == 0 ? "FEC_FOR" : "FEC_ACC");
    labels[5] = get(RedefiningControls == 0 ? "FEC_BAC" : "FEC_BRA");
    labels[10] = get(RedefiningControls == 0 ? "FEC_COY" : "FEC_TSK");
    labels[6] = get("FEC_LEF");
    labels[7] = get("FEC_RIG");
    labels[8] = get("FEC_PLU");
    labels[9] = get("FEC_PLD");
    labels[11] = get("FEC_CON");
    labels[12] = get("FEC_GPF");
    labels[13] = get("FEC_GPB");
    labels[14] = get("FEC_ZIN");
    labels[15] = get("FEC_ZOT");
    labels[16] = get("FEC_EEX");
    labels[17] = get("FEC_RSC");
    labels[18] = get("FEC_RSP");
    labels[19] = get("FEC_RTS");
    labels[20] = get("FEC_HRN");
    labels[21] = get("FEC_SUB");
    labels[22] = get("FEC_CMR");
    labels[23] = get("FEC_JMP");
    labels[24] = get("FEC_SPN");
    labels[25] = get("FEC_HND");
    labels[26] = get("FEC_TAR");
    labels[27] = get("FEC_CRO");
    labels[28] = get("FEC_ANS");
    labels[29] = get("FEC_PDW");
    labels[30] = get("FEC_TFL");
    labels[31] = get("FEC_TFR");
    labels[32] = get("FEC_TFU");
    labels[33] = get("FEC_TFD");
    labels[34] = get("FEC_LBA");
    labels[35] = get("FEC_VML");
    labels[36] = get("FEC_LOL");
    labels[37] = get("FEC_LOR");
    labels[39] = get("FEC_LUD");
    labels[38] = get("FEC_LDU");
    labels[42] = get("FEC_CEN");
    labels[43] = nullptr;

    FontSetFontStyle(0);
    FontSetScale(StretchYOf(1.7f));
    FontSetEdge(0);
    FontSetColor(HudColoursGetRGBA(3));
    FontSetOrientation(2);
    FontPrintString(static_cast<float>(ScreenWidth()) -
                        StretchXOf(48.0f),
                    StretchYOf(11.0f),
                    TextGet(m_ControlMethod ? "FET_CCN" : "FET_SCN"));
    FontSetOrientation(1);
    int32 step;
    if (RedefiningControls == 1) {
        FontPrintString(StretchXOf(48.0f), StretchYOf(11.0f),
                        TextGet("FET_CCR"));
        step = 13;
    } else if (RedefiningControls == 0) {
        FontPrintString(StretchXOf(48.0f), StretchYOf(11.0f),
                        TextGet("FET_CFT"));
        step = m_ControlMethod == 0 ? 15 : 11;
    } else {
        step = 0;
    }
    CSprite2d::DrawRect(
        CRect(StretchXOf(20.0f),
              static_cast<float>(ScreenHeight()) - StretchYOf(50.0f),
              static_cast<float>(ScreenWidth()) - StretchXOf(20.0f),
              StretchYOf(50.0f)),
        CRGBA(49, 101, 148, 100));
    int32 count = RedefiningControls
                      ? 25
                      : (m_ControlMethod == 0 ? 22 : 28);
    for (int32 i = 0; i < count; i++) {
        if (!m_EditingControlOptions &&
            StretchXOf(20.0f) < static_cast<float>(MousePosX) &&
            StretchXOf(600.0f) > static_cast<float>(MousePosX) &&
            StretchYOf(static_cast<float>(step * i + 69)) <
                static_cast<float>(MousePosY) &&
            StretchYOf(static_cast<float>(step + 69 + step * i)) >
                static_cast<float>(MousePosY)) {
            CurrentMouseOption = i;
            if (MouseMoved(*this))
                ListSelection = static_cast<uint8>(i);
            if (MouseInBounds == 5) {
                if (ListSelection == i) {
                    MouseInBounds = 16;
                    m_EditingControlOptions = 1;
                    m_bJustEnteredOption = true;
                    pControlEdit = &m_KeyPressedCode;
                }
            } else {
                MouseInBounds = 16;
            }
        }
        FontSetColor(CRGBA(74, 90, 107, 255));
        FontSetScale(StretchYOf(0.6f));
        FontSetFontStyle(2);
        FontSetWrapx(static_cast<float>(ScreenWidth()) +
                     StretchXOf(100.0f));
        if (RedefiningControls == 0 || RedefiningControls == 1) {
            int32 tableAction = RedefiningControls == 1
                                    ? kActionsInCar[i]
                                    : kActionsOnFoot[i];
            FontPrintString(
                StretchXOf(40.0f),
                StretchYOf(static_cast<float>(step * i + 69)),
                labels[tableAction]);
        }
    }
    DrawControllerBound(69, false);
    if (!m_EditingControlOptions) {
        FontSetScale(StretchYOf(1.0f));
        float backWidth = FontGetStringWidth(TextGet("FEDS_TB"), 1, 0);
        if (StretchXOf(35.0f) + StretchXOf(backWidth) >
                static_cast<float>(MousePosX) &&
            StretchXOf(15.0f) < static_cast<float>(MousePosX) &&
            static_cast<float>(ScreenHeight()) - StretchYOf(33.0f) <
                static_cast<float>(MousePosY) &&
            static_cast<float>(ScreenHeight()) - StretchYOf(10.0f) >
                static_cast<float>(MousePosY))
            MouseInBounds = 3;
        else if (StretchXOf(20.0f) < static_cast<float>(MousePosX) &&
                 StretchXOf(600.0f) > static_cast<float>(MousePosX) &&
                 StretchYOf(48.0f) < static_cast<float>(MousePosY) &&
                 static_cast<float>(ScreenHeight()) -
                         StretchYOf(33.0f) >
                     static_cast<float>(MousePosY))
            MouseInBounds = 4;
        else
            MouseInBounds = 16;
    }
    FontSetFontStyle(2);
    FontSetScale(StretchYOf(1.0f));
    FontSetOrientation(1);
    FontSetEdge(0);
    FontSetColor(CRGBA(74, 90, 107, 255));
    FontPrintString(StretchXOf(33.0f),
                    static_cast<float>(ScreenHeight()) -
                        StretchYOf(38.0f),
                    TextGet("FEDS_TB"));
}

// 0x51A46C.
void CMenuManager::DrawContollerScreenExtraText(int32 yOffset) {
    int32 count, step;
    if (RedefiningControls == 1) {
        count = 25;
        step = 13;
    } else if (RedefiningControls != 0) {
        return;
    } else {
        count = m_ControlMethod == 0 ? 22 : 28;
        step = m_ControlMethod == 0 ? 15 : 11;
    }
    for (int32 action = 0; action < count; action++) {
        int32 x = static_cast<int32>(StretchXOf(240.0f));
        for (int32 order = 1; order <= 4; order++) {
            uint16* text =
                ControlsManager.GetControllerSettingTextWithOrderNumber(
                    static_cast<e_ControllerAction>(action),
                    static_cast<eContSetOrder>(order));
            if (text) {
                FontPrintString(static_cast<float>(x),
                                StretchYOf(
                                    static_cast<float>(yOffset)),
                                text);
                x = static_cast<int32>(StretchXOf(75.0f) +
                                       static_cast<float>(x));
            }
        }
        if (action == CurrentOption && m_EditingControlOptions) {
            static uint8 ColourSwitch;
            static uint32 LastFlash;
            uint32 now = CTimer::m_snTimeInMillisecondsPauseMode;
            if (now - LastFlash >= 151) {
                ColourSwitch ^= 1;
                LastFlash = now;
            }
            if (ColourSwitch) {
                FontSetColor(CRGBA(0, 0, 0, 255));
                // Quirk: y not stretched here.
                FontPrintString(static_cast<float>(x),
                                static_cast<float>(yOffset),
                                TextGet("FEC_QUE"));
                FontSetColor(CRGBA(74, 90, 107, 255));
            }
        }
        yOffset += step;
    }
}

// 0x51A728.
void CMenuManager::DisplayHelperText(char* text) {
    FontSetScale(StretchYOf(CurrentScreen == 5 ? 0.5f : 0.6f));
    FontSetFontStyle(2);
    FontSetOrientation(2);
    FontSetEdge(0);
    uint16* gxt = nullptr;
    float yOffset = StretchYOf(10.0f);
    if (text) {
        gxt = TextGet(text);
        FontSetColor(CRGBA(255, 255, 255, 255));
    } else {
        uint8 alpha = 255;
        if (static_cast<uint32>(CurrentHelperMessage) >= 2) {
            static uint32 LastFlash;
            uint32 now = CTimer::m_snTimeInMillisecondsPauseMode;
            if (now - LastFlash > 10) {
                LastFlash = now;
                DefaultsFadeCounter -= 2;
                if (DefaultsFadeCounter <= 0) {
                    CurrentHelperMessage = 0;
                    DefaultsFadeCounter = 300;
                }
            } else if (DefaultsFadeCounter <= 0) {
                CurrentHelperMessage = 0;
                DefaultsFadeCounter = 300;
            }
            alpha = DefaultsFadeCounter > 255
                        ? static_cast<uint8>(DefaultsFadeCounter)
                        : 255;
        }
        FontSetColor(CRGBA(255, 255, 255, alpha));
        switch (CurrentHelperMessage) {
        case 1: gxt = TextGet("FET_APP"); break;
        case 2: gxt = TextGet("FET_HRD"); break;
        case 3: gxt = TextGet("FET_RSO"); break;
        case 4: gxt = TextGet("FEA_SCF"); break;
        case 5: gxt = TextGet("FEA_SCS"); break;
        case 6: gxt = TextGet("FET_STS"); break;
        default: {
            uint8 action =
                aScreens[CurrentScreen].options[CurrentOption].action;
            switch (action) {
            case 2: gxt = TextGet("FEH_BPO"); break;
            case 5: case 7: case 8: case 9:
                gxt = TextGet("FEH_JMP");
                break;
            case 6: gxt = TextGet("FEH_SNC"); break;
            case 59: gxt = TextGet("FET_MIG"); break;
            default:
                gxt = TextGet(m_MainMenu ? "FEH_SSA" : "FET_MIG");
                yOffset = StretchYOf(CurrentScreen == 5 ? 2.0f : 10.0f);
                break;
            }
            break;
        }
        }
    }
    FontPrintStringFromBottom(StretchXOf(610.0f),
                              static_cast<float>(ScreenHeight()) -
                                  yOffset,
                              gxt);
}

// 0x51AA3C.
void CMenuManager::CheckCodesForControls(int32 code) {
    int32 option = OptionToChange;
    int32 type;
    if (code == 2) {
        AudioEngine.ReportFrontendAudioEvent(1, 0.0f, 1.0f);
        type = 2;
    } else if (code == 3) {
        AudioEngine.ReportFrontendAudioEvent(1, 0.0f, 1.0f);
        type = 3;
    } else if (code != 0) {
        goto cleanup;
    } else {
        int32 key = *pControlEdit;
        if (key == 1001 || key == 1002 || key == 1003 ||
            key == 1009 || key == 1052 || key == 1053 || key == 1054) {
            AudioEngine.ReportFrontendAudioEvent(4, 0.0f, 1.0f);
            return;
        }
        if (key == 1000) {
            AudioEngine.ReportFrontendAudioEvent(4, 0.0f, 1.0f);
            m_DeleteAllNextDefine = 0;
            pControlEdit = nullptr;
            m_KeyPressedCode = -1;
            m_bJustEnteredOption = false;
            m_EditingControlOptions = 0;
            return;
        }
        if (key == 0) {
            AudioEngine.ReportFrontendAudioEvent(4, 0.0f, 1.0f);
            return;
        }
        AudioEngine.ReportFrontendAudioEvent(1, 0.0f, 1.0f);
        type = ControlsManager.GetControllerKeyAssociatedWithAction(
                       static_cast<e_ControllerAction>(option),
                       KEYBOARD) == 0x420
                   ? 0
                   : (ControlsManager
                              .GetControllerKeyAssociatedWithAction(
                                  static_cast<e_ControllerAction>(
                                      option),
                                  KEYBOARD) != *pControlEdit
                          ? 1
                          : 0);
    }
    if (m_DeleteAllNextDefine) {
        for (int32 t = 0; t < 4; t++)
            ControlsManager.ClearSettingsAssociatedWithAction(
                static_cast<e_ControllerAction>(OptionToChange),
                static_cast<eControllerType>(t));
        m_DeleteAllNextDefine = 0;
    }
    ControlsManager.ClearSettingsAssociatedWithAction(
        static_cast<e_ControllerAction>(option),
        static_cast<eControllerType>(type));
    if (code == 0) {
        ControlsManager.DeleteMatchingActionInitiators(
            static_cast<e_ControllerAction>(option), *pControlEdit,
            KEYBOARD);
        ControlsManager.DeleteMatchingActionInitiators(
            static_cast<e_ControllerAction>(option), *pControlEdit,
            OPTIONAL_EXTRA_KEY);
        ControlsManager.SetControllerKeyAssociatedWithAction(
            static_cast<e_ControllerAction>(option), *pControlEdit,
            static_cast<eControllerType>(type));
    } else if (code == 2) {
        ControlsManager.DeleteMatchingActionInitiators(
            static_cast<e_ControllerAction>(option),
            MouseButtonJustClicked, MOUSE);
        ControlsManager.SetControllerKeyAssociatedWithAction(
            static_cast<e_ControllerAction>(option),
            MouseButtonJustClicked,
            static_cast<eControllerType>(type));
    } else {
        ControlsManager.DeleteMatchingActionInitiators(
            static_cast<e_ControllerAction>(option),
            JoyButtonJustClicked, JOY_STICK);
        ControlsManager.SetControllerKeyAssociatedWithAction(
            static_cast<e_ControllerAction>(option),
            JoyButtonJustClicked, static_cast<eControllerType>(type));
    }
cleanup:
    pControlEdit = nullptr;
    m_KeyPressedCode = -1;
    m_bJustEnteredOption = false;
    m_EditingControlOptions = 0;
    MenuSaveSettings();
}

// 0x51ACEC.
void CMenuManager::SaveLoadFileError_SetUpErrorScreen() {
    switch (*reinterpret_cast<int32*>(PcSaveHelperRaw)) {
    case 1: case 2: case 3: SwitchToNewScreen(30); break;
    case 4: case 5: case 6: SwitchToNewScreen(31); break;
    case 7: SwitchToNewScreen(32); break;
    case 8: case 9: case 10: SwitchToNewScreen(29); break;
    default: break;
    }
}

// 0x51AD3C. Strict bounds; argument order (x1, x2, y1, y2).
bool8 CMenuManager::CheckHover(int32 x1, int32 x2, int32 y1, int32 y2) {
    return MousePosX > x1 && MousePosX < x2 && MousePosY > y1 &&
           MousePosY < y2;
}

// 0x51AD7C. HTML literals transcribed from .rodata (TERAMATI).
void CMenuManager::SaveStatsToFile() {
    CFileMgr::SetDirMyDocuments();
    char dateBuf[8] = "NO_DATE";
    uint16* mission = TextGet(lastMissionPassedNameRaw[0]
                                  ? lastMissionPassedNameRaw
                                  : "ITBEG");
    std::FILE* file = std::fopen("stats.html", "w");
    if (file) {
        auto write = [file](const char* literal) {
            std::fwrite(literal, std::strlen(literal), 1, file);
        };
        // Function pointer at *RwEngineInstance+0x228 applied to
        // ASCII text (TERAMATI); exact role BELUM TERBUKTI.
        using TransformFn = char* (*)(char*);
        auto transform = [] {
            return *reinterpret_cast<TransformFn*>(
                static_cast<char*>(RwEngineInstanceRaw) + 0x228);
        };
        write("<title>Grand Theft Auto San Andreas Stats</title>\n");
        write("<body bgcolor=\"#000000\" leftmargin=\"10\" "
              "topmargin=\"10\" marginwidth=\"10\" "
              "marginheight=\"10\">\n");
        write("<table width=\"560\" align=\"center\" border=\"0\" "
              "cellpadding=\"5\" cellspacing=\"0\">\n");
        write("<tr align=\"center\" valign=\"top\"> \n");
        write("<td height=\"59\" colspan=\"2\" "
              "bgcolor=\"#000000\"><div align=\"center\"><font "
              "color=\"#FFFFFF\" size=\"5\" face=\"Arial, \n");
        write("Helvetica, sans-serif\">---------------------------"
              "----------------------------------------</font><font \n");
        write("size=\"5\" face=\"Arial, Helvetica, "
              "sans-serif\"><br>\n");
        write("<strong><font color=\"#FFFFFF\">GRAND THEFT AUTO SAN "
              "ANDREAS ");
        std::fprintf(file, "%s</font></strong><br><font\n",
                     transform()(GxtCharToAscii(TextGet("FEH_STA"),
                                                0)));
        write("color=\"#FFFFFF\">-------------------------------"
              "------------------------------------</font></font>"
              "</div></td> </tr>\n");
        write("<tr align=\"center\" valign=\"top\" "
              "bgcolor=\"#000000\"> <td height=\"22\" "
              "colspan=\"2\">&nbsp;</td> </tr>\n");
        write("<tr align=\"center\" valign=\"top\" "
              "bgcolor=\"#000000\"> \n");
        std::fprintf(
            file,
            "<td height=\"40\" colspan=\"2\"> <p><font "
            "color=\"#F0000C\" size=\"2\" face=\"Arial, Helvetica, "
            "sans-serif\"><strong><font color=\"#F0000C\" "
            "size=\"1\">%s: \n",
            GxtCharToAscii(TextGet("FES_DAT"), 0));
        std::fprintf(file, "%s</font><br> %s: </strong>", dateBuf,
                     GxtCharToAscii(TextGet("FES_CMI"), 0));
        std::fprintf(file, "%s<strong><br></strong> </font></p></td>"
                           "</tr>\n",
                     transform()(GxtCharToAscii(mission, 0)));
        write("<tr align=\"center\" valign=\"top\" "
              "bgcolor=\"#000000\"> <td height=\"5\" "
              "colspan=\"2\"></td> </tr> <tr align=\"center\" "
              "valign=\"top\" bgcolor=\"#000000\"> \n");
        write("<td height=\"10\" colspan=\"2\"></td> </tr> <tr "
              "align=\"center\" valign=\"top\" "
              "bgcolor=\"#000000\"> \n");
        std::fprintf(file,
                     "<td height=\"20\" colspan=\"2\"><font "
                     "color=\"#F0000C\" size=\"2\" face=\"Arial, "
                     "Helvetica, sans-serif\"><strong>%s</strong>\n",
                     GxtCharToAscii(TextGet("CRIMRA"), 0));
        GxtCharStrcpy(gGxtStringRaw, StatsFindCriminalRatingString());
        char* rating = GxtCharToAscii(gGxtStringRaw, 0);
        std::fprintf(file,
                     "%s (%d)</font></td> </tr> <tr align=\"left\" "
                     "valign=\"top\" bgcolor=\"#000000\"><td "
                     "height=\"10\" colspan=\"2\"></td> </tr>\n",
                     rating, StatsFindCriminalRatingNumber());
        static const char* const kCategories[8] = {
            "FES_PLA", "FES_MON", "FES_WEA", "FES_GAN",
            "FES_CRI", "FES_ACH", "FES_MIS", "FES_MSC"};
        const char* separator =
            "</font></strong></div></td> </tr> <tr align=\"left\" "
            "valign=\"top\" bgcolor=\"#000000\"> <td height=\"25\" "
            "colspan=\"2\"></td> </tr>\n";
        const char* separator10 =
            "</font></strong></div></td> </tr> <tr align=\"left\" "
            "valign=\"top\" bgcolor=\"#000000\"> <td height=\"10\" "
            "colspan=\"2\"></td> </tr>\n";
        for (int32 category = 0; category < 8; category++) {
            int32 count = StatsConstructStatLine(
                0x1869F, static_cast<uint8>(category));
            write(separator);
            write("<tr align=\"left\" valign=\"top\"><td "
                  "height=\"30\" bgcolor=\"#000000\"><font "
                  "color=\"#009900\" size=\"4\" face=\"Arial, "
                  "Helvetica, sans-serif\"><strong>\n");
            std::fputs(
                GxtCharToAscii(TextGet(kCategories[category]), 0),
                file);
            write("</strong></font></td> <td width=\"500\" "
                  "align=\"right\" valign=\"middle\" "
                  "bgcolor=\"#000000\"> <div "
                  "align=\"right\"><strong><font "
                  "color=\"#FF0CCC\">\n");
            for (int32 line = 0; line < count; line++) {
                StatsConstructStatLine(
                    line, static_cast<uint8>(category));
                char* name = GxtCharToAscii(gGxtStringRaw, 0);
                if (name[0])
                    write(separator10);
                write("<tr align=\"left\" valign=\"top\"><td "
                      "width=\"500\" height=\"22\" "
                      "bgcolor=\"#555555\"><font color=\"#FFFFFF\" "
                      "size=\"2\" face=\"Arial, Helvetica, "
                      "sans-serif\"><strong>\n");
                if (name[0])
                    std::fputs(name, file);
                else
                    std::fputc(' ', file);
                write("</strong></font></td> <td width=\"500\" "
                      "align=\"right\" valign=\"middle\" "
                      "bgcolor=\"#555555\"> <div "
                      "align=\"right\"><strong><font "
                      "color=\"#FFFFFF\">\n");
                char* value = GxtCharToAscii(gGxtString2Raw, 0);
                if (thisStatIsABarChartRaw)
                    std::sprintf(
                        value, "%0.0f%%",
                        static_cast<double>(std::fmin(
                            static_cast<float>(std::atoi(value)) /
                                    1000.0f * 100.0f,
                            100.0f)));
                for (char* p = value; *p; p++)
                    if (*p == '|')
                        *p = static_cast<char>(0xBA);
                std::fputs(value, file);
            }
        }
        write(separator10);
        write("</table><br><table width=\"560\" border=\"0\" "
              "align=\"center\" cellspacing=\"0\" "
              "cellpadding=\"5\"><tr align=\"center\" "
              "valign=\"middle\" bgcolor=\"#000000\">");
        write("<td><font color=\"#F0000C\" size=\"2\" face=\"Arial, "
              "Helvetica, sans-serif\"><a "
              "href=\"http://www.rockstargames.com/sanandreas\">"
              "rockstargames.com/sanandreas</a></font></td>\n");
        write("<td><font color=\"#F0000C\" size=\"2\" face=\"Arial, "
              "Helvetica, sans-serif\"><a "
              "href=\"http://www.rockstargames.com\">"
              "rockstargames.com</a></font></td>\n");
        write("&nbsp;<a href=\"http://www.rockstarnorth.com\">"
              "rockstarnorth.com</a></font></td></tr>\n");
        write("</table>\n</body>\n");
        std::fclose(file);
    }
    CFileMgr::SetDir("");
    CurrentHelperMessage = 6;
    DefaultsFadeCounter = 300;
}

// 0x51B410 / 0x51B420.
void CMenuManager::SetHelperText(int32 message) {
    CurrentHelperMessage = message;
    DefaultsFadeCounter = 300;
}
void CMenuManager::ResetHelperText() {
    CurrentHelperMessage = 0;
    DefaultsFadeCounter = 300;
}

// 0x51B430. Toggles here are XOR 1 (TERAMATI).
bool8 CMenuManager::ProcessPCMenuOptions(int8 dir, uint8) {
    uint8 action =
        aScreens[CurrentScreen].options[CurrentOption].action;
    switch (action) {
    case 6:
        DisplayWarningScreenForUserTrackScanning = true;
        return 1;
    case 7:
        SwitchToNewScreen(m_ControlMethod == 1 ? 41 : 40);
        return 1;
    case 8:
        RedefiningControls = 0;
        SwitchToNewScreen(39);
        ListSelection = 0;
        return 1;
    case 9:
        RedefiningControls = 1;
        SwitchToNewScreen(39);
        ListSelection = 0;
        return 1;
    case 24:
        m_PrefsFrameLimiter = m_PrefsFrameLimiter == 0;
        MenuSaveSettings();
        return 1;
    case 37: case 38: case 39: case 40:
    case 41: case 42: case 43: case 44: {
        int8 language = static_cast<int8>(action - 37);
        if (m_PrefsLanguage == language)
            return 1;
        m_PrefsLanguage = language;
        bFrontEnd_ReloadObrTxtGxt = 1;
        InitialiseChangedLanguageSettings(false);
        MenuSaveSettings();
        return 1;
    }
    case 45: {
        int32 quality = FxGetQuality();
        if (quality == 3)
            FxSetQuality(0);
        else if (quality == 2)
            FxSetQuality(3);
        else if (quality == 1)
            FxSetQuality(2);
        else if (quality == 0)
            FxSetQuality(1);
        MenuSaveSettings();
        return 1;
    }
    case 46:
        if (m_MainMenu) {
            m_PrefsMipMap = !m_PrefsMipMap;
            RwTextureSetMipmapping(m_PrefsMipMap ? 1 : 0);
            MenuSaveSettings();
        }
        return 1;
    case 47:
        return 1;
    case 48:
        OptionToChange = CurrentOption;
        CanBeDefined = 1;
        m_bJustEnteredOption = true;
        m_EditingControlOptions = 1;
        pControlEdit = &m_KeyPressedCode;
        return 1;
    case 49:
        MousePointerStateHelperRaw[1] ^= 1;
        MenuSaveSettings();
        return 1;
    case 50: m_PrefsJoyLeftXInvert ^= 1; MenuSaveSettings(); return 1;
    case 51: m_PrefsJoyLeftYInvert ^= 1; MenuSaveSettings(); return 1;
    case 52: m_PrefsJoyRightXInvert ^= 1; MenuSaveSettings(); return 1;
    case 53: m_PrefsJoyRightYInvert ^= 1; MenuSaveSettings(); return 1;
    case 54: m_PrefsJoyLeftAxisInvert ^= 1; MenuSaveSettings(); return 1;
    case 55: m_PrefsJoyRightAxisInvert ^= 1; MenuSaveSettings(); return 1;
    case 56:
        SwitchToNewScreen(44);
        return 1;
    case 57:
        if (IsPlayingGame())
            return 1;
        if (!CheckSlotDataValid(9, true))
            return 1;
        MobileMenuSlot() = 9;
        CurrentScreen = 13;
        return 1;
    case 58:
        SwitchToNewScreen(-2);
        return 1;
    case 59:
        return 1;
    case 60: {
        int8 target = aScreens[CurrentScreen].options[2].targetScreen;
        SetDefaultPreferences(target);
        if (target == 37)
            ControlsManager.ReinitControls();
        MenuSaveSettings();
        SwitchToNewScreen(
            aScreens[CurrentScreen].options[2].targetScreen);
        CurrentHelperMessage = 2;
        DefaultsFadeCounter = 300;
        return 1;
    }
    case 61:
        MenuSaveSettings();
        return 1;
    case 62:
        return 1;
    case 63:
        if (m_ControlMethod == 0)
            MenuSaveSettings();
        return 1;
    case 66: {
        int32 value = m_PrefsPlayMode + static_cast<uint8>(dir);
        if (value & 0x80)
            value = 2;
        if (static_cast<int8>(value) > 2)
            value = 0;
        m_PrefsPlayMode = static_cast<int8>(value);
        MenuSaveSettings();
        return 1;
    }
    case 67:
        m_PrefsAutoMediaScan = !m_PrefsAutoMediaScan;
        MenuSaveSettings();
        return 1;
    case 68:
        m_PrefsSavePhotosToGallery = !m_PrefsSavePhotosToGallery;
        MenuSaveSettings();
        return 1;
    case 69:
        AdjustableHudToggle();
        return 1;
    case 71:
    case 74: case 75: case 76: case 77: case 78:
    case 79: case 80: case 81: case 82: {
        char* record = mobileSettingsRaw + (action - 71) * 40;
        int32 old = *reinterpret_cast<int32*>(record + 0x10);
        *reinterpret_cast<int32*>(record + 0x10) = old + 1;
        if (old >= *reinterpret_cast<int32*>(record + 0x1C))
            *reinterpret_cast<int32*>(record + 0x10) =
                *reinterpret_cast<int32*>(record + 0x18);
        MenuSaveSettings();
        return 1;
    }
    case 83:
        OSServiceRateApp("");
        [[fallthrough]];
    case 84:
        CurrentScreen = PreviousScreen;
        if (WasDoingResumeBeforeRateRaw) {
            if (!IsPlayingGame() && CheckSlotDataValid(9, true)) {
                MobileMenuSlot() = 9;
                CurrentScreen = 13;
            }
        } else {
            DoSettingsBeforeStartingAGame();
        }
        return 1;
    case 85:
        return 1;
    default:
        return 0;
    }
}

// 0x51B8D4.
bool8 CMenuManager::CheckRedefineControlInput() {
    if (!m_EditingControlOptions)
        return pControlEdit != nullptr;
    if (m_bJustEnteredOption) {
        m_bJustEnteredOption = false;
        return pControlEdit != nullptr;
    }
    pControlEdit = CPad::EditCodesForControls(pControlEdit, 1);
    MouseButtonJustClicked = static_cast<eMouseButtons>(0);
    JoyButtonJustClicked = static_cast<eJOY_BUTTONS>(0);
    const CMouseControllerState& mouse =
        CPad::NewMouseControllerState;
    const CMouseControllerState& oldMouse =
        CPad::OldMouseControllerState;
    CPad::GetPad(0);
    if (mouse.m_bLeftButton && !oldMouse.m_bLeftButton)
        MouseButtonJustClicked = static_cast<eMouseButtons>(1);
    else {
        CPad::GetPad(0);
        if (mouse.m_bRightButton && !oldMouse.m_bRightButton)
            MouseButtonJustClicked = static_cast<eMouseButtons>(3);
        else {
            CPad::GetPad(0);
            if (mouse.m_bMiddleButton && !oldMouse.m_bMiddleButton)
                MouseButtonJustClicked = static_cast<eMouseButtons>(2);
            else {
                CPad::GetPad(0);
                if (mouse.m_bWheelMovedUp && !oldMouse.m_bWheelMovedUp)
                    MouseButtonJustClicked = static_cast<eMouseButtons>(4);
                else {
                    CPad::GetPad(0);
                    if (mouse.m_bWheelMovedDown &&
                        !oldMouse.m_bWheelMovedDown)
                        MouseButtonJustClicked = static_cast<eMouseButtons>(5);
                    else {
                        CPad::GetPad(0);
                        if (mouse.m_bMsFirstXButton &&
                            !oldMouse.m_bMsFirstXButton)
                            MouseButtonJustClicked = static_cast<eMouseButtons>(6);
                        else {
                            CPad::GetPad(0);
                            if (mouse.m_bMsSecondXButton &&
                                !oldMouse.m_bMsSecondXButton)
                                MouseButtonJustClicked = static_cast<eMouseButtons>(7);
                        }
                    }
                }
            }
        }
    }
    JoyButtonJustClicked = ControlsManager.GetJoyButtonJustDown();
    int32 code = *pControlEdit == 0x420
                     ? (MouseButtonJustClicked ? 2 : 3)
                     : 0;
    if (CanBeDefined) {
        if (m_DeleteAllBoundControls) {
            AudioEngine.ReportFrontendAudioEvent(1, 0.0f, 1.0f);
            CanBeDefined = 0;
            m_DeleteAllNextDefine = 1;
            m_DeleteAllBoundControls = 0;
            return pControlEdit != nullptr;
        }
        if (MouseButtonJustClicked || JoyButtonJustClicked ||
            *pControlEdit != 0x420) {
            CheckCodesForControls(code);
            JustExitedRedefine = 1;
            return pControlEdit != nullptr;
        }
        return pControlEdit != nullptr;
    }
    pControlEdit = nullptr;
    m_EditingControlOptions = 0;
    m_KeyPressedCode = -1;
    m_bJustEnteredOption = false;
    return 0;
}

// 0x51BAF0. Token buffer size INFERENSI (stack frame 0x190).
void CMenuManager::ProcessMissionPackNewGame() {
    for (int32 i = 0; i < 25; i++)
        MissionPack[i].id = 0;
    bool found = false;
    int32 count = 0;
    for (int32 pack = 0; pack < 25; pack++) {
        CFileMgr::SetDirMyDocuments();
        std::sprintf(gStringRaw, "MPACK//MPACK%d//MPACK.DAT", pack);
        unsigned long long file =
            CFileMgr::OpenFile(gStringRaw, "rb");
        if (!file)
            continue;
        int32 size = CFileMgr::GetTotalSize(file);
        if (size >= 1) {
            char token[256];
            uint8 len = 0;
            bool first = true;
            for (int32 i = 0; size > static_cast<uint8>(i); i++) {
                char c = 0;
                CFileMgr::ReadBytes(file, &c, 1);
                if (c == '\n' || c == '\r')
                    continue;
                if (c == '#') {
                    if (len != 0) {
                        token[len] = 0;
                        if (first) {
                            MissionPack[count].id =
                                static_cast<uint8>(std::atoi(token));
                        } else {
                            std::strcpy(MissionPack[count].name,
                                        token);
                            count++;
                        }
                        first = !first;
                        len = 0;
                    } else {
                        len = 0;
                    }
                } else {
                    token[len++] = c;
                }
            }
        }
        CFileMgr::CloseFile(file);
        found = true;
    }
    if (found) {
        SwitchToNewScreen(7);
    } else {
        SwitchToNewScreen(6);
        SetScreenNames(6, aScreens[6].name,
                       bMissionPackGameRaw ? "FESZ_MR" : "FESZ_QR");
    }
}

// 0x51BD88.
bool8 CMenuManager::CheckMissionPackValidMenu() {
    CFileMgr::SetDirMyDocuments();
    std::sprintf(gStringRaw, "MPACK//MPACK%d//SCR.SCM",
                 bMissionPackGameRaw);
    unsigned long long scr = CFileMgr::OpenFile(gStringRaw, "rb");
    std::sprintf(gStringRaw, "MPACK//MPACK%d//TEXT.GXT",
                 bMissionPackGameRaw);
    unsigned long long gxt = CFileMgr::OpenFile(gStringRaw, "rb");
    CFileMgr::SetDir("");
    if (scr && gxt) {
        CFileMgr::CloseFile(scr);
        CFileMgr::CloseFile(gxt);
        return 1;
    }
    if (scr)
        CFileMgr::CloseFile(scr);
    if (gxt)
        CFileMgr::CloseFile(gxt);
    CTimer::StartUserPause();
    for (;;) {
        CPad::UpdatePads();
        // Quirk: global this, not the caller's.
        FrontEndMenuManager.MessageScreen(
            const_cast<char*>("NO_PAK"), true, false);
        DoRWStuffStartOfFrame(0, 0, 0, 0, 0, 0, 0);
        DoRWStuffEndOfFrame(false);
        CPad::GetPad(0);
        if (LibKeyboardPressed(0x35))
            break;
        if (ButtonJustDown(&CControllerState::ButtonCross))
            break;
    }
    CTimer::EndUserPause();
    bMissionPackGameRaw = 0;
    FrontEndMenuManager.DoSettingsBeforeStartingAGame();
    return 0;
}
