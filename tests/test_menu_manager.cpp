// Host tests for CMenuManager (source/game/HUD/MenuManager.cpp).
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 tests/test_menu_manager.cpp
//       source/game/HUD/MenuManager.cpp -o /tmp/test_menu_manager
// Stubs for already-reversed classes are weak; the rest are strong
// test doubles. No libc/std/new/delete/vtable/typeinfo stubs.
#include "../source/game/HUD/MenuManager.h"
#include "../source/game/Audio/AudioEngine.h"
#include "../source/game/Core/FileMgr.h"
#include "../source/game/Core/Timer.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

static int failures = 0;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.0001f)

// ---- controllable stub state ----------------------------------------------
static int cntSaveSettings, cntLoadSettings, cntPrintString;
static int cntPrintBottom, cntDrawRect, cntSpriteDraw, cntDeleteSprite;
static int cntSetTexture, cntRemoveTxd, cntLoadTxd, cntOpenLink;
static int cntRateApp, cntTextLoad, cntEFIGS, cntRussian, cntJapanese;
static int cntReinit, cntPopulate, cntRsEvent, cntAdjustableHud;
static int cntMusicVol, cntSfxVol, lastMusicVol, lastSfxVol;
static int cntBass, cntRetune, cntReportEvent, lastReportEvent;
static bool stubPlaying = true, stubCutscene = false;
static bool stubRetuneProgress = false, stubCloud = false;
static bool stubNewCloud = false, stubSlotValid = true;
static bool stubDeleteSlot = true, stubSaveSlotFail = false;
static int stubFxQuality = 2, stubRadioId = 5;
static int stubKeyboardPressedKey = -1, stubKeyboardDownKey = -1;
static bool stubKeyboardState = false;
static int16 stubNumberLines = 1;
static int stubFindTxdResult = -1;
static std::string stubLastTxdName;
static char stubFileContent[512];
static int stubFileSize = 0, stubFilePos = 0;
static bool stubFileOpen = false;
static int stubStatCount = 0;
static uint16 stubGxt[256];
static char stubAscii[256];

sMenuScreen aScreens[51];

// ---- raw globals (strong: not reversed yet) -------------------------------
alignas(16) char stubRsGlobal[64] asm("RsGlobal");
alignas(16) char stubTheText[256] asm("TheText");
alignas(16) char stubHudColour[64] asm("HudColour");
alignas(16) char stubFx[64] asm("g_fx");
char stubGString[512] asm("gString");
uint16 stubGxtString[256] asm("gGxtString");
uint16 stubGxtString2[256] asm("gGxtString2");
char* stubFilenames[25][2] asm("FrontEndFilenames");
alignas(16) char stubMobileMenu[256] asm("gMobileMenu");
alignas(16) char stubPcSave[64] asm("PcSaveHelper");
uint8 stubMouseHelper[8] asm("MousePointerStateHelper");
CRGBA stubCloudColor asm("CloudColor");
uint8 stubBSaveSettings asm("bSaveSettings");
uint8 stubWasResume asm("WasDoingResumeBeforeRate");
uint8 stubSaveFromMenu asm("SaveGameFromMenu");
alignas(16) char stubScene[64] asm("Scene");
static char stubRwEngine[0x300];
void* stubRwEnginePtr asm("RwEngineInstance") = stubRwEngine;
alignas(16) char stubMobileSettings[1024] asm(
    "_ZN14MobileSettings8settingsE");
alignas(16) char stubPreviousBriefs[0x30 * 24] asm(
    "_ZN9CMessages14PreviousBriefsE");
uint8 stubMissionPackGame asm("_ZN5CGame16bMissionPackGameE");
int32 stubMsSlots[16] asm("_ZN19CGenericGameStorage8ms_SlotsE");
float stubLodScale asm("_ZN9CRenderer15ms_lodDistScaleE") = 1.2f;
float stubMouseAccel asm("_ZN7CCamera20m_fMouseAccelHorzntlE");
uint8 stubMouseSteering asm("_ZN8CVehicle22m_bEnableMouseSteeringE");
uint8 stubMouseFlying asm("_ZN8CVehicle20m_bEnableMouseFlyingE");

// ---- weak stubs: already-reversed classes ---------------------------------
#define WEAK __attribute__((weak))
WEAK CAudioEngine AudioEngine;
WEAK CControllerConfigManager ControlsManager;
WEAK CMouseControllerState CPad::NewMouseControllerState;
WEAK CMouseControllerState CPad::OldMouseControllerState;
WEAK uint32 CTimer::m_snTimeInMillisecondsPauseMode;
WEAK uint32 CTimer::m_FrameCounter;
WEAK char stubLastMission[64] asm("_ZN6CStats21LastMissionPassedNameE");
WEAK uint16 stubBarChart asm("_ZN6CStats21m_ThisStatIsABarChartE");

static CPad stubPad;
WEAK CPad* CPad::GetPad(int32) { return &stubPad; }
WEAK void CPad::StopPadsShaking() {}
WEAK void CPad::UpdatePads() {}
WEAK bool CPad::GetEscapeJustDown() { return false; }
WEAK int32* CPad::EditCodesForControls(int32* p, int32) { return p; }
WEAK int16 CPad::GetPedWalkLeftRight() { return 0; }

WEAK void CAudioEngine::SetMusicMasterVolume(int8 v) {
    cntMusicVol++;
    lastMusicVol = v;
}
WEAK void CAudioEngine::SetEffectsMasterVolume(int8 v) {
    cntSfxVol++;
    lastSfxVol = v;
}
WEAK void CAudioEngine::ReportFrontendAudioEvent(int32 e, float, float) {
    cntReportEvent++;
    lastReportEvent = e;
}
WEAK void CAudioEngine::SetRadioAutoRetuneOnOff(uint8) { cntRetune++; }
WEAK void CAudioEngine::SetBassEnhanceOnOff(uint8) { cntBass++; }
WEAK uint8 CAudioEngine::IsRadioRetuneInProgress() {
    return stubRetuneProgress;
}
WEAK int8 CAudioEngine::GetCurrentRadioStationID() {
    return static_cast<int8>(stubRadioId);
}
WEAK uint8 CAudioEngine::IsCutsceneTrackActive() { return stubCutscene; }
WEAK CAudioEngine::~CAudioEngine() {}

WEAK void CTimer::Update() {}
WEAK void CTimer::Stop() {}
WEAK void CTimer::StartUserPause() {}
WEAK void CTimer::EndUserPause() {}

WEAK void CFileMgr::SetDir(const char*) {}
WEAK void CFileMgr::SetDirMyDocuments() {}
WEAK unsigned long long CFileMgr::OpenFile(const char*, const char*) {
    return stubFileOpen ? 1 : 0;
}
WEAK int32 CFileMgr::ReadBytes(unsigned long long, char* buf, int32 n) {
    int32 done = 0;
    while (done < n && stubFilePos < stubFileSize)
        buf[done++] = stubFileContent[stubFilePos++];
    return done;
}
WEAK int32 CFileMgr::CloseFile(unsigned long long) { return 1; }
WEAK int32 CFileMgr::GetTotalSize(unsigned long long) {
    return stubFileSize;
}

WEAK eJOY_BUTTONS CControllerConfigManager::GetJoyButtonJustDown() {
    return static_cast<eJOY_BUTTONS>(0);
}
WEAK void CControllerConfigManager::ClearSettingsAssociatedWithAction(
    e_ControllerAction, eControllerType) {}
WEAK void CControllerConfigManager::ReinitControls() { cntReinit++; }
WEAK GxtChar*
CControllerConfigManager::GetControllerSettingTextWithOrderNumber(
    e_ControllerAction, eContSetOrder order) {
    return order == FIRST ? stubGxt : nullptr;
}
WEAK void CControllerConfigManager::SetControllerKeyAssociatedWithAction(
    e_ControllerAction, int32, eControllerType) {}
WEAK int32 CControllerConfigManager::GetControllerKeyAssociatedWithAction(
    e_ControllerAction, eControllerType) {
    return 0x420;
}
WEAK void CControllerConfigManager::DeleteMatchingActionInitiators(
    e_ControllerAction, int32, eControllerType) {}

namespace stubweak {
int32 ConstructStatLine(int32, uint8) asm(
    "_ZN6CStats17ConstructStatLineEih");
uint16* FindCriminalRatingString() asm(
    "_ZN6CStats24FindCriminalRatingStringEv");
int32 FindCriminalRatingNumber() asm(
    "_ZN6CStats24FindCriminalRatingNumberEv");
void MakeSpaceFor(int32) asm("_ZN10CStreaming12MakeSpaceForEi");
void ImGonnaUse() asm("_ZN10CStreaming25ImGonnaUseStreamingMemoryEv");
void IHaveUsed() asm("_ZN10CStreaming24IHaveUsedStreamingMemoryEv");
WEAK int32 ConstructStatLine(int32, uint8) { return stubStatCount; }
WEAK uint16* FindCriminalRatingString() { return stubGxt; }
WEAK int32 FindCriminalRatingNumber() { return 42; }
WEAK void MakeSpaceFor(int32) {}
WEAK void ImGonnaUse() {}
WEAK void IHaveUsed() {}
} // namespace stubweak

// ---- strong stubs: not reversed yet ---------------------------------------
namespace stub {
void FontSetAlphaFade(float) asm("_ZN5CFont12SetAlphaFadeEf");
void FontInitPerFrame() asm("_ZN5CFont12InitPerFrameEv");
void FontRenderFontBuffer() asm("_ZN5CFont16RenderFontBufferEv");
void FontSetBackground(uint8, uint8) asm("_ZN5CFont13SetBackgroundEhh");
void FontSetProportional(uint8) asm("_ZN5CFont15SetProportionalEh");
void FontSetOrientation(uint8) asm("_ZN5CFont14SetOrientationEh");
void FontSetFontStyle(uint8) asm("_ZN5CFont12SetFontStyleEh");
void FontSetScale(float) asm("_ZN5CFont8SetScaleEf");
void FontSetEdge(int8) asm("_ZN5CFont7SetEdgeEa");
void FontSetColor(CRGBA) asm("_ZN5CFont8SetColorE5CRGBA");
void FontSetDropColor(CRGBA) asm("_ZN5CFont12SetDropColorE5CRGBA");
void FontSetDropShadowPosition(int8) asm(
    "_ZN5CFont21SetDropShadowPositionEa");
void FontSetWrapx(float) asm("_ZN5CFont8SetWrapxEf");
void FontSetRightJustifyWrap(float) asm(
    "_ZN5CFont19SetRightJustifyWrapEf");
void FontSetCentreSize(float) asm("_ZN5CFont13SetCentreSizeEf");
void FontPrintString(float, float, uint16*) asm(
    "_ZN5CFont11PrintStringEffPt");
void FontPrintStringFromBottom(float, float, uint16*) asm(
    "_ZN5CFont21PrintStringFromBottomEffPt");
float FontGetStringWidth(uint16*, uint8, uint8) asm(
    "_ZN5CFont14GetStringWidthEPthh");
int16 FontGetNumberLines(float, float, uint16*) asm(
    "_ZN5CFont14GetNumberLinesEffPt");
void FontGetTextRect(CRect*, float, float, uint16*) asm(
    "_ZN5CFont11GetTextRectEP5CRectffPt");
void FontAddEFIGSFont() asm("_ZN5CFont12AddEFIGSFontEv");
void FontAddRussianTexture() asm("_ZN5CFont17AddRussianTextureEv");
void FontAddJapaneseTexture() asm("_ZN5CFont18AddJapaneseTextureEv");
uint16* TextGet(const char*) asm("_ZN5CText3GetEPKc");
void TextLoad(uint8) asm("_ZN5CText4LoadEh");
void TextLoadMissionText(const char*) asm(
    "_ZN5CText15LoadMissionTextEPc");
void TextGetNameOfLoadedMissionText(char*) asm(
    "_ZN5CText26GetNameOfLoadedMissionTextEPc");
CRGBA HudColoursGetRGBA(uint8) asm("_ZN11CHudColours7GetRGBAEh");
void LocalisationSetNormalGame() asm(
    "_ZN13CLocalisation13SetNormalGameEv");
void LocalisationSetFrenchGame() asm(
    "_ZN13CLocalisation13SetFrenchGameEv");
int32 TxdFindSlot(const char*) asm("_ZN9CTxdStore11FindTxdSlotEPKc");
int32 TxdAddSlot(const char*, const char*, bool) asm(
    "_ZN9CTxdStore10AddTxdSlotEPKcS1_b");
void TxdLoad(int32, const char*) asm("_ZN9CTxdStore7LoadTxdEiPKc");
void TxdAddRef(int32) asm("_ZN9CTxdStore6AddRefEi");
void TxdRemove(int32) asm("_ZN9CTxdStore9RemoveTxdEi");
void TxdPushCurrent() asm("_ZN9CTxdStore14PushCurrentTxdEv");
void TxdPopCurrent() asm("_ZN9CTxdStore13PopCurrentTxdEv");
void TxdSetCurrent(int32, const char*) asm(
    "_ZN9CTxdStore13SetCurrentTxdEiPKc");
void GameTidyUpMemory(bool, bool) asm("_ZN5CGame12TidyUpMemoryEbb");
bool CheckSlotDataValid(int32, bool) asm(
    "_ZN19CGenericGameStorage18CheckSlotDataValidEib");
uint16* GetNameOfSavedGame(int32) asm(
    "_ZN19CGenericGameStorage18GetNameOfSavedGameEi");
uint16* GetSavedGameDateAndTime(int32) asm(
    "_Z23GetSavedGameDateAndTimei");
void PcSavePopulateSlotInfo() asm("_ZN8C_PcSave16PopulateSlotInfoEv");
bool PcSaveDeleteSlot(int8) asm("_ZN8C_PcSave10DeleteSlotEa");
bool PcSaveSaveSlot(int8, bool) asm("_ZN8C_PcSave8SaveSlotEab");
int32 GetRandomNumberInRange(int32, int32) asm(
    "_ZN15CAEAudioUtility22GetRandomNumberInRangeEii");
void FxSetQuality(int32) asm("_ZN4Fx_c12SetFxQualityE11FxQuality_e");
int32 FxGetQuality() asm("_ZN4Fx_c12GetFxQualityEv");
void* MemoryCalloc(unsigned long, unsigned long) asm(
    "_ZN10CMemoryMgr6CallocEmm");
void MemoryFree(void*) asm("_ZN10CMemoryMgr4FreeEPv");
void AdjustableHudToggle() asm("_ZN14CAdjustableHUD6ToggleEv");
void MenuSaveSettings() asm("_Z17Menu_SaveSettingsv");
void MenuLoadSettings() asm("_Z17Menu_LoadSettingsv");
void DefinedState2d() asm("_Z14DefinedState2dv");
bool IsPlayingGame() asm("_Z13IsPlayingGamev");
bool IsSCCloudAvailable() asm("_Z18IsSCCloudAvailablev");
bool NewSCCloudSaveAvailable(int32) asm(
    "_Z23NewSCCloudSaveAvailablei");
void SCCloudSaveStateUpdate() asm("_Z22SCCloudSaveStateUpdatev");
int32 OSScreenGetWidth() asm("_Z17OS_ScreenGetWidthv");
int32 OSScreenGetHeight() asm("_Z18OS_ScreenGetHeightv");
void OSServiceOpenLink(const char*) asm("_Z18OS_ServiceOpenLinkPKc");
void OSServiceRateApp(const char*) asm("_Z17OS_ServiceRateAppPKc");
void EmuSetAltRenderTarget(int32, int32) asm(
    "_Z22emu_SetAltRenderTargetii");
bool EmuIsAltRenderTarget() asm("_Z21emu_IsAltRenderTargetv");
void EmuFlushAltRenderTarget() asm("_Z24emu_FlushAltRenderTargetv");
bool RsCameraBeginUpdate(void*) asm(
    "_Z19RsCameraBeginUpdateP8RwCamera");
void RsEventHandler(int32, void*) asm("_Z14RsEventHandler7RsEventPv");
void DoRWStuffStartOfFrame(int16, int16, int16, int16, int16, int16,
                           int16) asm(
    "_Z21DoRWStuffStartOfFramesssssss");
void DoRWStuffEndOfFrame(bool) asm("_Z19DoRWStuffEndOfFrameb");
void RwTextureSetMipmapping(int32) asm("_Z22RwTextureSetMipmappingi");
bool LibKeyboardPressed(int32) asm(
    "_Z19LIB_KeyboardPressed13OSKeyboardKey");
bool LibKeyboardIsDown(int32) asm(
    "_Z18LIB_KeyboardIsDown13OSKeyboardKey");
bool LibKeyboardState(int32) asm("_Z17LIB_KeyboardState13OSKeyboardKey");
void AsciiToGxtChar(const char*, uint16*) asm(
    "_Z14AsciiToGxtCharPKcPt");
char* GxtCharToAscii(uint16*, uint8) asm("_Z14GxtCharToAsciiPth");
uint32 GxtCharStrlen(const uint16*) asm("_Z13GxtCharStrlenPKt");
void GxtCharStrcpy(uint16*, const uint16*) asm(
    "_Z13GxtCharStrcpyPtPKt");
void GxtCharStrcat(uint16*, uint16*) asm("_Z13GxtCharStrcatPtS_");

void FontSetAlphaFade(float) {}
void FontInitPerFrame() {}
void FontRenderFontBuffer() {}
void FontSetBackground(uint8, uint8) {}
void FontSetProportional(uint8) {}
void FontSetOrientation(uint8) {}
void FontSetFontStyle(uint8) {}
void FontSetScale(float) {}
void FontSetEdge(int8) {}
void FontSetColor(CRGBA) {}
void FontSetDropColor(CRGBA) {}
void FontSetDropShadowPosition(int8) {}
void FontSetWrapx(float) {}
void FontSetRightJustifyWrap(float) {}
void FontSetCentreSize(float) {}
void FontPrintString(float, float, uint16*) { cntPrintString++; }
void FontPrintStringFromBottom(float, float, uint16*) {
    cntPrintBottom++;
}
float FontGetStringWidth(uint16*, uint8, uint8) { return 50.0f; }
int16 FontGetNumberLines(float, float, uint16*) {
    return stubNumberLines;
}
void FontGetTextRect(CRect* rect, float x, float y, uint16*) {
    *rect = CRect(x, y + 20.0f, x + 100.0f, y);
}
void FontAddEFIGSFont() { cntEFIGS++; }
void FontAddRussianTexture() { cntRussian++; }
void FontAddJapaneseTexture() { cntJapanese++; }
uint16* TextGet(const char*) {
    stubGxt[0] = 'X';
    stubGxt[1] = 0;
    return stubGxt;
}
void TextLoad(uint8) { cntTextLoad++; }
void TextLoadMissionText(const char*) {}
void TextGetNameOfLoadedMissionText(char* buf) { buf[0] = 0; }
CRGBA HudColoursGetRGBA(uint8) { return CRGBA(1, 2, 3, 255); }
void LocalisationSetNormalGame() {}
void LocalisationSetFrenchGame() {}
int32 TxdFindSlot(const char* name) {
    stubLastTxdName = name;
    return stubFindTxdResult;
}
int32 TxdAddSlot(const char*, const char*, bool) { return 3; }
void TxdLoad(int32, const char*) { cntLoadTxd++; }
void TxdAddRef(int32) {}
void TxdRemove(int32) { cntRemoveTxd++; }
void TxdPushCurrent() {}
void TxdPopCurrent() {}
void TxdSetCurrent(int32, const char*) {}
void GameTidyUpMemory(bool, bool) {}
bool CheckSlotDataValid(int32, bool) { return stubSlotValid; }
uint16* GetNameOfSavedGame(int32) { return stubGxt; }
uint16* GetSavedGameDateAndTime(int32) { return stubGxt; }
void PcSavePopulateSlotInfo() { cntPopulate++; }
bool PcSaveDeleteSlot(int8) { return stubDeleteSlot; }
bool PcSaveSaveSlot(int8, bool) { return stubSaveSlotFail; }
int32 GetRandomNumberInRange(int32, int32) { return 7; }
void FxSetQuality(int32 q) { stubFxQuality = q; }
int32 FxGetQuality() { return stubFxQuality; }
void* MemoryCalloc(unsigned long n, unsigned long size) {
    return std::calloc(n, size);
}
void MemoryFree(void* p) { std::free(p); }
void AdjustableHudToggle() { cntAdjustableHud++; }
void MenuSaveSettings() { cntSaveSettings++; }
void MenuLoadSettings() { cntLoadSettings++; }
void DefinedState2d() {}
bool IsPlayingGame() { return stubPlaying; }
bool IsSCCloudAvailable() { return stubCloud; }
bool NewSCCloudSaveAvailable(int32) { return stubNewCloud; }
void SCCloudSaveStateUpdate() {}
int32 OSScreenGetWidth() { return 640; }
int32 OSScreenGetHeight() { return 448; }
void OSServiceOpenLink(const char*) { cntOpenLink++; }
void OSServiceRateApp(const char*) { cntRateApp++; }
void EmuSetAltRenderTarget(int32, int32) {}
bool EmuIsAltRenderTarget() { return false; }
void EmuFlushAltRenderTarget() {}
bool RsCameraBeginUpdate(void*) { return true; }
void RsEventHandler(int32, void*) { cntRsEvent++; }
void DoRWStuffStartOfFrame(int16, int16, int16, int16, int16, int16,
                           int16) {}
void DoRWStuffEndOfFrame(bool) {}
void RwTextureSetMipmapping(int32) {}
bool LibKeyboardPressed(int32 key) {
    return key == stubKeyboardPressedKey;
}
bool LibKeyboardIsDown(int32 key) { return key == stubKeyboardDownKey; }
bool LibKeyboardState(int32) { return stubKeyboardState; }
void AsciiToGxtChar(const char* src, uint16* dst) {
    while (*src)
        *dst++ = static_cast<uint8>(*src++);
    *dst = 0;
}
char* GxtCharToAscii(uint16* src, uint8) {
    char* out = stubAscii;
    while (*src)
        *out++ = static_cast<char>(*src++);
    *out = 0;
    return stubAscii;
}
uint32 GxtCharStrlen(const uint16* s) {
    uint32 n = 0;
    while (s[n])
        n++;
    return n;
}
void GxtCharStrcpy(uint16* dst, const uint16* src) {
    while (*src)
        *dst++ = *src++;
    *dst = 0;
}
void GxtCharStrcat(uint16* dst, uint16* src) {
    while (*dst)
        dst++;
    GxtCharStrcpy(dst, src);
}
} // namespace stub

// CRGBA / CSprite2d (not reversed yet).
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_) {
    r = r_;
    g = g_;
    b = b_;
    a = a_;
}
CRGBA::~CRGBA() {}
CSprite2d::CSprite2d() : m_pTexture(nullptr) {}
CSprite2d::~CSprite2d() {}
void CSprite2d::Delete() { cntDeleteSprite++; }
void CSprite2d::SetTexture(char*, char*) { cntSetTexture++; }
void CSprite2d::SetAddressing(RwTextureAddressMode) {}
void CSprite2d::SetRecipNearClip() {}
void CSprite2d::Draw(CRect const&, CRGBA const&) { cntSpriteDraw++; }
void CSprite2d::Draw(float, float, float, float, CRGBA const&) {
    cntSpriteDraw++;
}
void CSprite2d::DrawRect(CRect const&, CRGBA const&) { cntDrawRect++; }
void CSprite2d::InitPerFrame() {}

CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}

static void SetScreenSize(int32 w, int32 h) {
    *reinterpret_cast<int32*>(stubRsGlobal + 8) = w;
    *reinterpret_cast<int32*>(stubRsGlobal + 0xC) = h;
}
static void SetOption(int32 screen, int32 i, uint8 action,
                      const char* name, uint8 type = 0,
                      int8 target = 0) {
    sMenuOption& o = aScreens[screen].options[i];
    o = sMenuOption{};
    o.action = action;
    std::strncpy(o.name, name, 8);
    o.type = type;
    o.targetScreen = target;
    o.x = 320;
    o.y = static_cast<int16>(100 + i * 30);
}

int main() {
    // Layout (DWARF).
    static_assert(sizeof(CMenuManager) == 0x1B60, "size");
    static_assert(offsetof(CMenuManager, CurrentScreen) == 0x199, "off");
    static_assert(offsetof(CMenuManager, FrontEndSprites) == 0xD0,
                  "off");
    static_assert(offsetof(CMenuManager, MissionPack) == 0x19C, "off");
    static_assert(offsetof(CMenuManager, TimeToStopPadShaking) ==
                      0x1B58,
                  "off");
    static_assert(sizeof(sMenuScreen) == 0xE2, "screen size");

    SetScreenSize(640, 448);
    for (int i = 0; i < 25; i++) {
        stubFilenames[i][0] = const_cast<char*>("tex");
        stubFilenames[i][1] = const_cast<char*>("mask");
    }
    CMenuManager& menu = FrontEndMenuManager;

    // Ctor defaults (global was constructed at startup).
    CHECK(menu.m_PrefsSfxVolume == 64);
    CHECK(menu.m_PrefsMusicVolume == 64);
    CHECK(menu.m_PrefsRadioStation == 7); // stub random
    CHECK(menu.m_ControlMethod == 2);
    CHECK(menu.m_PrefsMobileEffects == 2);
    CHECK(menu.MouseInBounds == 16);
    CHECK(menu.m_KeyPressedCode == -1);
    CHECK_F(menu.m_PrefsLOD, 1.25f);
    CHECK_F(stubLodScale, 1.25f);
    CHECK_F(stubMouseAccel, 0.0025f);

    // Ctor audio quirk: reads global prefs, not this.
    menu.m_PrefsMusicVolume = 33;
    menu.m_PrefsSfxVolume = 44;
    {
        CMenuManager local;
        CHECK(local.m_PrefsMusicVolume == 64);
        CHECK(lastMusicVol == 33);
        CHECK(lastSfxVol == 44);
    }
    menu.m_PrefsMusicVolume = 64;
    menu.m_PrefsSfxVolume = 64;

    // SetDefaultPreferences.
    menu.m_PrefsSfxVolume = 1;
    menu.SetDefaultPreferences(3);
    CHECK(menu.m_PrefsSfxVolume == 64);
    menu.m_PrefsFrameLimiter = 0;
    menu.SetDefaultPreferences(4);
    CHECK(menu.m_PrefsFrameLimiter == 1);
    menu.m_ControlMethod = 0;
    menu.SetDefaultPreferences(37);
    CHECK(menu.m_ControlMethod == 2);
    menu.m_ControlMethod = 1;
    menu.SetDefaultPreferences(99);
    CHECK(menu.m_ControlMethod == 1);
    menu.m_ControlMethod = 2;

    // Stretch.
    CHECK_F(menu.StretchX(320.0f), 320.0f);
    CHECK_F(menu.StretchY(224.0f), 224.0f);
    SetScreenSize(1280, 896);
    CHECK_F(menu.StretchX(320.0f), 640.0f);
    CHECK_F(menu.StretchY(224.0f), 448.0f);
    SetScreenSize(640, 448);

    // Empty + tail-call functions.
    menu.SetFrontEndRenderStates();
    menu.PrintMap();
    menu.PrintStats();
    menu.PrintBrief();
    menu.SwitchMenuOnAndOff();
    menu.DoSettingsBeforeStartingAGame();
    menu.ProcessStreaming(1);
    menu.CentreMousePointer();
    int before = cntSaveSettings;
    menu.SaveSettings();
    CHECK(cntSaveSettings == before + 1);
    before = cntLoadSettings;
    menu.LoadSettings();
    CHECK(cntLoadSettings == before + 1);

    // Helper text / language.
    menu.SetHelperText(3);
    CHECK(menu.CurrentHelperMessage == 3);
    CHECK(menu.DefaultsFadeCounter == 300);
    menu.ResetHelperText();
    CHECK(menu.CurrentHelperMessage == 0);
    menu.m_PrefsLanguage = 0;
    menu.m_previousLanguage = 0;
    CHECK(menu.HasLanguageChanged() == 0);
    menu.ChangeLanguage(2);
    CHECK(menu.m_PrefsLanguage == 2);
    CHECK(menu.bFrontEnd_ReloadObrTxtGxt == 1);
    CHECK(menu.HasLanguageChanged() == 1);
    CHECK(menu.m_previousLanguage == 2);
    menu.m_PrefsLanguage = 0;
    menu.bFrontEnd_ReloadObrTxtGxt = 0;

    // InitialiseChangedLanguageSettings.
    menu.bFrontEnd_ReloadObrTxtGxt = 1;
    menu.m_SystemLanguage = LANGUAGE_ENGLISH;
    menu.m_PrefsLanguage = 5;
    before = cntTextLoad;
    int efigs = cntEFIGS, russian = cntRussian;
    menu.InitialiseChangedLanguageSettings(true);
    CHECK(menu.bFrontEnd_ReloadObrTxtGxt == 0);
    CHECK(cntTextLoad == before + 1);
    CHECK(cntRussian == russian + 1);
    CHECK(cntEFIGS == efigs); // Russian skips EFIGS
    CHECK(cntReinit >= 1);
    menu.m_PrefsLanguage = 0;

    // Initialise.
    menu.Initialise();
    CHECK(menu.CurrentScreen == 43);
    CHECK(menu.InOptionsMenu == 1);
    CHECK(menu.m_PrefsRadioStation == 5);
    CHECK(menu.BriefDisplay == 3);

    // DrawFrontEnd converts 43.
    menu.m_MainMenu = 1;
    menu.TexturesLoaded = 0;
    menu.DrawFrontEnd();
    CHECK(menu.CurrentScreen == 34);
    menu.CurrentScreen = 43;
    menu.m_MainMenu = 0;
    menu.DrawFrontEnd();
    CHECK(menu.CurrentScreen == 42);
    menu.m_MainMenu = 1;

    // SwitchToNewScreen.
    std::memset(aScreens, 0, sizeof(aScreens));
    aScreens[10].prevScreen = 34;
    aScreens[10].field9 = 2;
    menu.CurrentScreen = 10;
    menu.SwitchToNewScreen(-2);
    CHECK(menu.CurrentScreen == 34);
    CHECK(menu.CurrentOption == 2);
    SetOption(34, 0, 5, "GO", 0, 27);
    menu.CurrentScreen = 34;
    menu.CurrentOption = 0;
    menu.SwitchToNewScreen(0);
    CHECK(menu.CurrentScreen == 27);
    stubPlaying = false;
    menu.CurrentScreen = 42;
    menu.SwitchToNewScreen(5);
    CHECK(menu.CurrentScreen == 42); // blocked
    stubPlaying = true;
    stubSaveFromMenu = 0;
    menu.SwitchToNewScreen(16);
    CHECK(menu.CurrentScreen == 16);
    CHECK(menu.CurrentOption == 9);
    CHECK(stubSaveFromMenu == 1);
    menu.CurrentScreen = 34;
    menu.SwitchToNewScreen(11);
    CHECK(menu.CurrentScreen == 13); // main-menu remap
    menu.CurrentSelectedMissionPack = 4;
    menu.SwitchToNewScreen(8);
    CHECK(stubMissionPackGame == 4);
    menu.SwitchToNewScreen(6);
    CHECK(stubMissionPackGame == 0);

    // JumpToGenericMessageScreen.
    menu.CurrentScreen = 34;
    menu.JumpToGenericMessageScreen(20, "FET_TIT", "FES_MSG");
    CHECK(menu.CurrentScreen == 20);
    CHECK(aScreens[20].options[1].targetScreen == 1);
    CHECK(std::strncmp(aScreens[20].name, "FET_TIT", 8) == 0);

    // GetNumberOfMenuOptions + cache.
    std::memset(aScreens, 0, sizeof(aScreens));
    SetOption(30, 0, 1, "HEAD");
    SetOption(30, 1, 5, "A");
    SetOption(30, 2, 20, "B");
    SetOption(30, 3, 5, "C");
    menu.CurrentScreen = 30;
    CHECK(menu.GetNumberOfMenuOptions() == 2);
    SetOption(30, 4, 5, "D");
    CHECK(menu.GetNumberOfMenuOptions() == 2); // cached
    menu.CurrentScreen = 2;
    CHECK(menu.GetNumberOfMenuOptions() == 2);

    // ProcessUserInput down/up with action-20 skip and wrap.
    std::memset(aScreens, 0, sizeof(aScreens));
    SetOption(31, 0, 1, "HEAD");
    SetOption(31, 1, 5, "A");
    SetOption(31, 2, 20, "B");
    SetOption(31, 3, 5, "C");
    menu.CurrentScreen = 31;
    menu.CurrentOption = 1;
    menu.ProcessUserInput(1, 0, 0, 0, 0);
    CHECK(menu.CurrentOption == 3); // skipped 20
    menu.ProcessUserInput(1, 0, 0, 0, 0);
    CHECK(menu.CurrentOption == 1); // wrapped past heading
    menu.ProcessUserInput(0, 1, 0, 0, 0);
    CHECK(menu.CurrentOption == 3); // up wraps to last
    menu.ProcessUserInput(0, 1, 0, 0, 0);
    CHECK(menu.CurrentOption == 1);

    // CheckSliderMovement clamps.
    std::memset(aScreens, 0, sizeof(aScreens));
    SetOption(27, 0, 28, "MUS", 15);
    menu.CurrentScreen = 27;
    menu.CurrentOption = 0;
    menu.m_PrefsMusicVolume = 62;
    menu.CheckSliderMovement(1);
    CHECK(menu.m_PrefsMusicVolume == 64);
    menu.m_PrefsMusicVolume = 2;
    menu.CheckSliderMovement(-1);
    CHECK(menu.m_PrefsMusicVolume == 0);
    SetOption(27, 0, 64, "LOD", 15);
    menu.m_PrefsLOD = 1.74f;
    menu.CheckSliderMovement(1);
    CHECK_F(menu.m_PrefsLOD, 1.75f);
    CHECK_F(stubLodScale, 1.75f);
    menu.m_PrefsLOD = 0.88f;
    menu.CheckSliderMovement(-1);
    CHECK_F(menu.m_PrefsLOD, 0.875f);
    SetOption(27, 0, 65, "MSE", 15);
    stubMouseAccel = 0.0049f;
    menu.CheckSliderMovement(1);
    CHECK_F(stubMouseAccel, 0.005f);
    stubMouseAccel = 0.0004f;
    menu.CheckSliderMovement(-1);
    CHECK_F(stubMouseAccel, 0.0003125f);

    // ScrollRadioStations literal wrap.
    stubCutscene = false;
    menu.m_PrefsRadioStation = 5;
    menu.ScrollRadioStations(1);
    CHECK(menu.m_PrefsRadioStation == 7); // +1 csinc quirk
    menu.m_PrefsRadioStation = 13;
    menu.ScrollRadioStations(1);
    CHECK(menu.m_PrefsRadioStation == 0);
    menu.m_PrefsRadioStation = 0;
    before = cntSaveSettings;
    menu.ScrollRadioStations(1);
    CHECK(menu.m_PrefsRadioStation == 0);
    CHECK(cntSaveSettings == before);

    // CheckHover strict bounds.
    menu.MousePosX = 100;
    menu.MousePosY = 100;
    CHECK(menu.CheckHover(50, 150, 50, 150) == 1);
    CHECK(menu.CheckHover(100, 150, 50, 150) == 0);
    CHECK(menu.CheckHover(50, 100, 50, 150) == 0);

    // ProcessMenuOptions toggle + language cycle.
    std::memset(aScreens, 0, sizeof(aScreens));
    SetOption(27, 0, 25, "SUB");
    menu.CurrentScreen = 27;
    menu.CurrentOption = 0;
    menu.DisplayTheMouse = 0;
    menu.m_PrefsShowSubtitles = 1;
    uint8 back = 0;
    before = cntSaveSettings;
    menu.ProcessMenuOptions(0, &back, 1);
    CHECK(menu.m_PrefsShowSubtitles == 0);
    CHECK(cntSaveSettings == before + 1);
    SetOption(27, 0, 36, "LANG");
    menu.m_PrefsLanguage = 4;
    menu.ProcessMenuOptions(1, &back, 1);
    CHECK(menu.m_PrefsLanguage == 0);
    SetOption(27, 0, 2, "BACK");
    back = 0;
    menu.ProcessMenuOptions(0, &back, 1);
    CHECK(back == 1);

    // ProcessPCMenuOptions.
    SetOption(27, 0, 24, "FRM");
    menu.m_PrefsFrameLimiter = 1;
    CHECK(menu.ProcessPCMenuOptions(0, 1) == 1);
    CHECK(menu.m_PrefsFrameLimiter == 0);
    SetOption(27, 0, 66, "PLY");
    menu.m_PrefsPlayMode = 2;
    menu.ProcessPCMenuOptions(1, 1);
    CHECK(menu.m_PrefsPlayMode == 0);
    menu.ProcessPCMenuOptions(-1, 1);
    CHECK(menu.m_PrefsPlayMode == 2);
    SetOption(27, 0, 71, "SET");
    int32* rec = reinterpret_cast<int32*>(stubMobileSettings);
    rec[0x10 / 4] = 2;
    rec[0x18 / 4] = 0;
    rec[0x1C / 4] = 2;
    menu.ProcessPCMenuOptions(0, 1);
    CHECK(rec[0x10 / 4] == 0); // wrapped to min
    SetOption(27, 0, 99, "???");
    CHECK(menu.ProcessPCMenuOptions(0, 1) == 0);

    // Textures: load / unload / swap.
    menu.TexturesLoaded = 0;
    stubFindTxdResult = -1;
    cntSetTexture = 0;
    cntLoadTxd = 0;
    menu.LoadAllTextures();
    CHECK(menu.TexturesLoaded == 1);
    CHECK(cntSetTexture == 23);
    CHECK(cntLoadTxd == 3);
    menu.LoadAllTextures(); // early return
    CHECK(cntLoadTxd == 3);
    cntDeleteSprite = 0;
    cntRemoveTxd = 0;
    stubFindTxdResult = 5;
    menu.UnloadTextures();
    CHECK(menu.TexturesLoaded == 0);
    CHECK(cntDeleteSprite == 23); // 21/22 kept (quirk)
    CHECK(cntRemoveTxd == 3);
    cntDeleteSprite = 0;
    menu.SwapTexturesRound(1);
    CHECK(cntDeleteSprite == 8); // frontend2 sprites 13..20
    cntDeleteSprite = 0;
    menu.SwapTexturesRound(1); // cached, no-op
    CHECK(cntDeleteSprite == 0);
    menu.SwapTexturesRound(0);
    CHECK(cntDeleteSprite == 2); // frontend3 sprites 21/22

    // DisplaySlider return = last bright segment x.
    cntDrawRect = 0;
    int32 sliderX = menu.DisplaySlider(500.0f, 125.0f, 4.0f, 20.0f,
                                       100.0f, 0.5f, 3);
    CHECK(sliderX == 543);
    CHECK(cntDrawRect == 32);
    CHECK(menu.DisplaySlider(500.0f, 125.0f, 4.0f, 20.0f, 100.0f,
                             0.0f, 3) == 0);

    // PrintRadioStationList.
    menu.m_PrefsRadioStation = 5;
    cntSpriteDraw = 0;
    menu.PrintRadioStationList();
    CHECK(cntSpriteDraw == 12);

    // DrawStandardMenus smoke (slider + on/off + heading).
    std::memset(aScreens, 0, sizeof(aScreens));
    std::strncpy(aScreens[27].name, "FED_TIT", 8);
    SetOption(27, 0, 1, "HEAD");
    SetOption(27, 1, 25, "SUB");
    SetOption(27, 2, 28, "MUS", 15);
    menu.CurrentScreen = 27;
    menu.CurrentOption = 1;
    menu.InOptionsMenu = 1;
    menu.MousePosX = 0;
    menu.MousePosY = 0;
    cntPrintString = 0;
    menu.DrawStandardMenus(1);
    CHECK(cntPrintString >= 3);

    // Message / window smoke.
    cntDrawRect = 0;
    menu.MessageScreen(const_cast<char*>("HELLO"), true, false);
    CHECK(cntDrawRect >= 3);
    menu.DrawWindow(CRect(10.0f, 100.0f, 200.0f, 20.0f),
                    const_cast<char*>("TITLE"), 0, CRGBA(0, 0, 0, 190),
                    0, 1);
    menu.DrawWindowedText(100.0f, 100.0f, 200.0f,
                          const_cast<char*>("TITLE"),
                          const_cast<char*>("TEXT"), 0);
    menu.SmallMessageScreen("HELLO");

    // DrawBackground warning timeout.
    menu.TexturesLoaded = 1;
    menu.CurrentScreen = 34;
    std::memset(aScreens, 0, sizeof(aScreens));
    menu.DisplayWarningScreenForUnboundControls = 1;
    CTimer::m_snTimeInMillisecondsPauseMode = 1000;
    menu.DrawBackground();
    CHECK(menu.DisplayWarningScreenForUnboundControls == 1);
    CTimer::m_snTimeInMillisecondsPauseMode = 9000;
    menu.DrawBackground();
    CHECK(menu.DisplayWarningScreenForUnboundControls == 0);
    menu.TexturesLoaded = 0;

    // ProcessFileActions delete two-call.
    menu.CurrentScreen = 14;
    *reinterpret_cast<int32*>(stubMobileMenu + 0x70) = 2;
    stubDeleteSlot = true;
    menu.ProcessFileActions();
    CHECK(menu.CurrentScreen == 14); // armed only
    menu.ProcessFileActions();
    CHECK(menu.CurrentScreen == 15);
    CHECK(menu.CurrentOption == 1);

    // Process() warehouse link.
    menu.CurrentScreen = 50;
    before = cntOpenLink;
    menu.Process();
    CHECK(cntOpenLink == before + 1);
    CHECK(menu.CurrentScreen == 43);

    // AdditionalOptionInput.
    menu.CurrentScreen = 2;
    menu.BriefDisplay = 10;
    *reinterpret_cast<void**>(stubPreviousBriefs + 10 * 0x30 + 0x38) =
        stubGxt;
    stubKeyboardPressedKey = 0x4F;
    uint8 upFlag = 0, downFlag = 0;
    menu.AdditionalOptionInput(&upFlag, &downFlag);
    CHECK(menu.BriefDisplay == 11);
    CHECK(upFlag == 1);
    stubKeyboardPressedKey = 0x50;
    menu.AdditionalOptionInput(&upFlag, &downFlag);
    CHECK(menu.BriefDisplay == 10);
    CHECK(downFlag == 1);
    stubKeyboardPressedKey = -1;

    // CheckFrontEnd inputs via keyboard stub.
    stubKeyboardPressedKey = 0x4F;
    CHECK(menu.CheckFrontEndUpInput() == 1);
    CHECK(menu.CheckFrontEndDownInput() == 0);
    stubKeyboardPressedKey = -1;

    // Controller setup draw smoke.
    menu.CurrentScreen = 39;
    menu.RedefiningControls = 0;
    menu.m_ControlMethod = 2;
    menu.m_EditingControlOptions = 0;
    menu.ListSelection = 0;
    menu.MenuIsAbleToQuit = 1;
    cntPrintString = 0;
    menu.DrawControllerSetupScreen();
    CHECK(cntPrintString > 20);
    CHECK(menu.MenuIsAbleToQuit == 1);
    menu.DrawContollerScreenExtraText(-8);
    menu.DisplayHelperText(const_cast<char*>("FET_CIG"));
    menu.CurrentHelperMessage = 1;
    menu.CurrentScreen = 27;
    menu.DisplayHelperText(nullptr);

    // CheckCodesForControls.
    menu.OptionToChange = 3;
    menu.m_KeyPressedCode = 1000;
    menu.pControlEdit = &menu.m_KeyPressedCode;
    menu.m_EditingControlOptions = 1;
    menu.CheckCodesForControls(0); // cancel key
    CHECK(menu.pControlEdit == nullptr);
    CHECK(menu.m_EditingControlOptions == 0);
    menu.m_KeyPressedCode = 65;
    menu.pControlEdit = &menu.m_KeyPressedCode;
    menu.m_EditingControlOptions = 1;
    before = cntSaveSettings;
    menu.CheckCodesForControls(0);
    CHECK(cntSaveSettings == before + 1);
    CHECK(menu.m_KeyPressedCode == -1);

    // CheckRedefineControlInput gates.
    menu.m_EditingControlOptions = 0;
    menu.pControlEdit = nullptr;
    CHECK(menu.CheckRedefineControlInput() == 0);
    menu.m_EditingControlOptions = 1;
    menu.m_bJustEnteredOption = true;
    menu.pControlEdit = &menu.m_KeyPressedCode;
    CHECK(menu.CheckRedefineControlInput() == 1);
    CHECK(menu.m_bJustEnteredOption == false);
    menu.m_EditingControlOptions = 0;

    // RedefineScreenUserInput back toggles list.
    menu.CurrentScreen = 39;
    menu.RedefiningControls = 0;
    menu.MenuIsAbleToQuit = 1;
    menu.DisplayWarningScreenForUnboundControls = 0;
    stubKeyboardPressedKey = -1;
    // Escape via triangle just-down.
    stubPad.NewState.ButtonTriangle = 1;
    stubPad.OldState.ButtonTriangle = 0;
    uint8 sel = 0, bck = 0;
    menu.RedefineScreenUserInput(&sel, &bck);
    CHECK(bck == 1);
    CHECK(menu.RedefiningControls == 1);
    stubPad.NewState.ButtonTriangle = 0;

    // SaveLoadFileError_SetUpErrorScreen.
    *reinterpret_cast<int32*>(stubPcSave) = 7;
    menu.CurrentScreen = 34;
    menu.SaveLoadFileError_SetUpErrorScreen();
    CHECK(menu.CurrentScreen == 32);

    // UserInput smoke: warning blocks everything.
    menu.DisplayWarningScreenForUnboundControls = 1;
    menu.UserInput();
    menu.DisplayWarningScreenForUnboundControls = 0;
    menu.CurrentScreen = 34;
    std::memset(aScreens, 0, sizeof(aScreens));
    SetOption(34, 0, 5, "PLAY");
    SetOption(34, 1, 5, "OPT");
    menu.CurrentOption = 0;
    menu.DisplayTheMouse = 0;
    menu.oldMousePosX = 0;
    menu.oldMousePosY = 0;
    menu.UserInput();
    CHECK(menu.CurrentScreen == 34);

    // ProcessMissionPackNewGame: no files, then one pack.
    stubFileOpen = false;
    stubMissionPackGame = 0;
    menu.ProcessMissionPackNewGame();
    CHECK(menu.CurrentScreen == 6);
    std::strcpy(stubFileContent, "3#MY PACK#\n");
    stubFileSize = static_cast<int>(std::strlen(stubFileContent));
    stubFilePos = 0;
    stubFileOpen = true;
    menu.ProcessMissionPackNewGame();
    CHECK(menu.CurrentScreen == 7);
    CHECK(menu.MissionPack[0].id == 3);
    CHECK(std::strcmp(menu.MissionPack[0].name, "MY PACK") == 0);
    stubFileOpen = false;

    // CheckMissionPackValidMenu.
    stubFileOpen = true;
    CHECK(menu.CheckMissionPackValidMenu() == 1);
    stubFileOpen = false;
    stubMissionPackGame = 2;
    stubKeyboardPressedKey = 0x35;
    CHECK(menu.CheckMissionPackValidMenu() == 0);
    CHECK(stubMissionPackGame == 0);
    stubKeyboardPressedKey = -1;

    // SaveStatsToFile (writes stats.html in cwd).
    auto identity = [](char* s) { return s; };
    *reinterpret_cast<void**>(stubRwEngine + 0x228) =
        reinterpret_cast<void*>(+identity);
    stubStatCount = 0;
    menu.SaveStatsToFile();
    CHECK(menu.CurrentHelperMessage == 6);
    std::FILE* stats = std::fopen("stats.html", "r");
    CHECK(stats != nullptr);
    if (stats) {
        char buf[128] = {};
        (void)!std::fread(buf, 1, sizeof(buf) - 1, stats);
        CHECK(std::strstr(buf, "Grand Theft Auto") != nullptr);
        std::fclose(stats);
        std::remove("stats.html");
    }

    // DrawQuitGameScreen.
    before = cntRsEvent;
    menu.DrawQuitGameScreen();
    CHECK(cntRsEvent == before + 1);
    CHECK(menu.DisplayTheMouse == 0);

    if (failures == 0)
        std::printf("ALL PASS\n");
    else
        std::printf("%d FAILURES\n", failures);
    return failures ? 1 : 0;
}
