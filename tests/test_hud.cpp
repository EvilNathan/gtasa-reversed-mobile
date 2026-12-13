// Host tests for CHud (reversed, not device-verified).
// External symbols are stubbed here only; symbols already
// reversed in the repo (CFont, CSprite2d, CRadar, CPad, CHID,
// CMenuSystem, CGameLogic, CCamera, CTouchInterface,
// TextureDatabaseRuntime, CPlayerPed, CPedIntelligence,
// CWeapon, CWidget) are weak, the rest are strong test doubles.

#include "../source/game/HUD/Hud.h"

#include <cmath>
#include <cstdio>
#include <cstring>

static int failures;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.01f)

#define WEAK __attribute__((weak))

extern "C" {
extern float BigMessageInUse[8];
extern float BigMessageX[8];
extern float BigMessageAlpha[8];
extern uint16 LastBigMessage[8][128];
extern int16 OddJob2On;
extern uint16 OddJob2Timer;
extern float OddJob2XOffset;
extern float OddJob2OffTimer;
extern float PagerXOffset;
}

// ---- recording state ----
static int fontPrintCount;
static float fontPrintX, fontPrintY;
static uint16 fontPrintText[16];
static int fontPrintFromBottomCount;
static float fontScale;
static CRGBA fontColour;
static int spriteDrawCount, spriteDrawRectCount;
static int renderStateCount;
static int touchReleasedCount, touchReleasedWidget;
static int helpAddCount, helpClearCount, helpProcessCount;
static uint16 helpStatId;
static float helpValue1;
static int briefCount;
static int txdAddCount, txdRemoveCount, spriteDeleteCount;
static char spriteTextureName[32];
static int radarMapCount, radarBlipsCount, radarMarkersCount;
static int gammaCount, gammaLast;
static int scriptSpritesCount;
static float weaponRadius;
static void* playerVehicle;
static void* playerPed;
static int findVehicleCount;
static int coopValue, skipValue;
static int cameraFading, cameraFadeStatus;
static float cutsceneBarHeight;
static int osSystemForm;
static int menuProcessCount;
static int drawAllCount, visualizeCount, buttonDrawCount;
static int displayVitalStatsValue;
static uint16 textGetBuffer[8] = {'T', 'E', 'X', 'T', 0};

// ---- stub globals ----
WEAK alignas(16) char stub_RsGlobal[64] asm("RsGlobal");
WEAK alignas(16) char stub_TheCamera[0x10000] asm("TheCamera");
WEAK alignas(16) char stub_TheText[256] asm("TheText");
WEAK alignas(16) char stub_HudColour[64] asm("HudColour");
WEAK alignas(16) char stub_gString[256] asm("gString");
WEAK alignas(16) char stub_gMobileMenu[256] asm("gMobileMenu");
WEAK alignas(16) char stub_FrontEndMenuManager[512]
    asm("FrontEndMenuManager");
WEAK int32 stub_gbCineyCam asm("gbCineyCamProcessedOnFrame");
WEAK void* stub_m_pWidgets[256]
    asm("_ZN15CTouchInterface10m_pWidgetsE");
WEAK alignas(16) char stub_Players[4096] asm("_ZN6CWorld7PlayersE");
WEAK uint8 stub_PlayerInFocus asm("_ZN6CWorld13PlayerInFocusE");
WEAK int32 stub_currArea asm("_ZN5CGame8currAreaE");
WEAK int32 stub_bDrawCrossHair
    asm("_ZN11CTheScripts14bDrawCrossHairE");
WEAK uint8 stub_bDisplayHud asm("_ZN11CTheScripts11bDisplayHudE");
WEAK uint8 stub_bPlayerIsOffTheMap
    asm("_ZN11CTheScripts18bPlayerIsOffTheMapE");
WEAK uint8 stub_bDrawSubtitlesBeforeFade
    asm("_ZN11CTheScripts24bDrawSubtitlesBeforeFadeE");
WEAK uint8 stub_bDrawOddJobTitleBeforeFade
    asm("_ZN11CTheScripts26bDrawOddJobTitleBeforeFadeE");
WEAK uint8 stub_bUseMessageFormatting
    asm("_ZN11CTheScripts21bUseMessageFormattingE");
WEAK uint16 stub_MessageWidth
    asm("_ZN11CTheScripts12MessageWidthE");
WEAK uint16 stub_MessageCentre
    asm("_ZN11CTheScripts13MessageCentreE");
WEAK alignas(16) char stub_IntroTextLines[8192]
    asm("_ZN11CTheScripts14IntroTextLinesE");
WEAK float stub_ms_fTimeStep asm("_ZN6CTimer12ms_fTimeStepE");
WEAK uint32 stub_m_snTimeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
WEAK uint8 stub_m_UserPause asm("_ZN6CTimer11m_UserPauseE");
WEAK int32 stub_m_FrameCounter asm("_ZN6CTimer14m_FrameCounterE");
WEAK float stub_multX asm("_ZN7CCamera22m_f3rdPersonCHairMultXE");
WEAK float stub_multY asm("_ZN7CCamera22m_f3rdPersonCHairMultYE");
WEAK uint8 stub_ms_running asm("_ZN12CCutsceneMgr10ms_runningE");
WEAK uint8 stub_ms_cutsceneProcessing
    asm("_ZN12CCutsceneMgr21ms_cutsceneProcessingE");
WEAK char stub_MessageIDString[256]
    asm("_ZN8CGarages15MessageIDStringE");
WEAK alignas(16) char stub_OnscnTimer[512]
    asm("_ZN12CUserDisplay10OnscnTimerE");
WEAK int32 stub_ms_exitEnterState
    asm("_ZN17CEntryExitManager17ms_exitEnterStateE");
WEAK uint8 stub_bGangWarsActive
    asm("_ZN9CGangWars15bGangWarsActiveE");
WEAK void* stub_m_pCurrZoneInfo
    asm("_ZN9CPopCycle15m_pCurrZoneInfoE");
WEAK alignas(16) char stub_MobileSettings[4096]
    asm("_ZN14MobileSettings8settingsE");
WEAK uint8 stub_ms_bTakePhoto asm("_ZN7CWeapon13ms_bTakePhotoE");
WEAK uint8 stub_num_menus_in_use
    asm("_ZN11CMenuSystem16num_menus_in_useE");
WEAK uint8 stub_NewMouseControllerState[16]
    asm("_ZN4CPad23NewMouseControllerStateE");

// ---- CRGBA / CSprite2d (reversed; CRGBA default ctor/dtor
// are inlined in the original and have no symbol) ----
WEAK CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
WEAK CRGBA::~CRGBA() {}
WEAK CSprite2d::CSprite2d() : mpTexture(nullptr) {}
WEAK CSprite2d::~CSprite2d() {}
WEAK void CSprite2d::Delete() { spriteDeleteCount++; }
WEAK void CSprite2d::SetTexture(char* name, char*) {
    std::strncpy(spriteTextureName, name,
                 sizeof(spriteTextureName) - 1);
}
WEAK void CSprite2d::Draw(CRect const&, CRGBA const&) {
    spriteDrawCount++;
}
WEAK void CSprite2d::Draw(float, float, float, float, float,
                          float, float, float, CRGBA const&) {
    spriteDrawCount++;
}
WEAK void CSprite2d::DrawRect(CRect const&, CRGBA const&) {
    spriteDrawRectCount++;
}

// ---- CFont (reversed) ----
WEAK void stub_FontSetBackground(uint8, uint8)
    asm("_ZN5CFont13SetBackgroundEhh");
WEAK void stub_FontSetBackground(uint8, uint8) {}
WEAK void stub_FontSetBackgroundColor(CRGBA)
    asm("_ZN5CFont18SetBackgroundColorE5CRGBA");
WEAK void stub_FontSetBackgroundColor(CRGBA) {}
WEAK void stub_FontSetCentreSize(float)
    asm("_ZN5CFont13SetCentreSizeEf");
WEAK void stub_FontSetCentreSize(float) {}
WEAK void stub_FontSetColor(CRGBA) asm("_ZN5CFont8SetColorE5CRGBA");
WEAK void stub_FontSetColor(CRGBA c) { fontColour = c; }
WEAK void stub_FontSetDropColor(CRGBA)
    asm("_ZN5CFont12SetDropColorE5CRGBA");
WEAK void stub_FontSetDropColor(CRGBA) {}
WEAK void stub_FontSetDropShadowPosition(int8)
    asm("_ZN5CFont21SetDropShadowPositionEa");
WEAK void stub_FontSetDropShadowPosition(int8) {}
WEAK void stub_FontSetEdge(int8) asm("_ZN5CFont7SetEdgeEa");
WEAK void stub_FontSetEdge(int8) {}
WEAK void stub_FontSetFontStyle(uint8)
    asm("_ZN5CFont12SetFontStyleEh");
WEAK void stub_FontSetFontStyle(uint8) {}
WEAK void stub_FontSetJustify(uint8) asm("_ZN5CFont10SetJustifyEh");
WEAK void stub_FontSetJustify(uint8) {}
WEAK void stub_FontSetOrientation(uint8)
    asm("_ZN5CFont14SetOrientationEh");
WEAK void stub_FontSetOrientation(uint8) {}
WEAK void stub_FontSetProportional(uint8)
    asm("_ZN5CFont15SetProportionalEh");
WEAK void stub_FontSetProportional(uint8) {}
WEAK void stub_FontSetRightJustifyWrap(float)
    asm("_ZN5CFont19SetRightJustifyWrapEf");
WEAK void stub_FontSetRightJustifyWrap(float) {}
WEAK void stub_FontSetScale(float) asm("_ZN5CFont8SetScaleEf");
WEAK void stub_FontSetScale(float s) { fontScale = s; }
WEAK void stub_FontSetSlant(float) asm("_ZN5CFont8SetSlantEf");
WEAK void stub_FontSetSlant(float) {}
WEAK void stub_FontSetWrapx(float) asm("_ZN5CFont8SetWrapxEf");
WEAK void stub_FontSetWrapx(float) {}
static void recordPrint(float x, float y, uint16* text) {
    fontPrintCount++;
    fontPrintX = x;
    fontPrintY = y;
    for (int i = 0; i < 15 && text && text[i]; i++)
        fontPrintText[i] = text[i];
    fontPrintText[15] = 0;
}
WEAK void stub_FontPrintString(float, float, uint16*)
    asm("_ZN5CFont11PrintStringEffPt");
WEAK void stub_FontPrintString(float x, float y, uint16* t) {
    recordPrint(x, y, t);
}
WEAK void stub_FontPrintStringFromBottom(float, float, uint16*)
    asm("_ZN5CFont21PrintStringFromBottomEffPt");
WEAK void stub_FontPrintStringFromBottom(float x, float y,
                                         uint16* t) {
    fontPrintFromBottomCount++;
    recordPrint(x, y, t);
}
WEAK int16 stub_FontGetNumberLines(float, float, uint16*)
    asm("_ZN5CFont14GetNumberLinesEffPt");
WEAK int16 stub_FontGetNumberLines(float, float, uint16*) {
    return 1;
}
WEAK float stub_FontGetHeight(bool) asm("_ZN5CFont9GetHeightEb");
WEAK float stub_FontGetHeight(bool) { return 20.0f; }

// ---- CHudColours (not reversed: strong) ----
CRGBA stub_HudColoursGetRGBA(void*, uint8 index)
    asm("_ZN11CHudColours7GetRGBAEh");
CRGBA stub_HudColoursGetRGBA(void*, uint8 index) {
    return CRGBA(index, 0, 0, 255);
}
CRGBA stub_HudColoursGetRGB(void*, uint8 index, uint8 alpha)
    asm("_ZN11CHudColours6GetRGBEhh");
CRGBA stub_HudColoursGetRGB(void*, uint8 index, uint8 alpha) {
    return CRGBA(index, 0, 0, alpha);
}

// ---- widgets / touch ----
void stub_WidgetHelpTextAddMessage(void*, uint16*, bool, uint16,
                                   float, float, uint32)
    asm("_ZN15CWidgetHelpText17AddMessageToQueueEPtbtffj");
void stub_WidgetHelpTextAddMessage(void*, uint16* text, bool,
                                   uint16 stat, float v1, float,
                                   uint32) {
    helpAddCount++;
    helpStatId = stat;
    helpValue1 = v1;
    if (text)
        fontPrintText[0] = text[0];
}
void stub_WidgetHelpTextClearQueue(void*, bool)
    asm("_ZN15CWidgetHelpText10ClearQueueEb");
void stub_WidgetHelpTextClearQueue(void*, bool) {
    helpClearCount++;
}
void stub_WidgetHelpTextProcess(void*)
    asm("_ZN15CWidgetHelpText7ProcessEv");
void stub_WidgetHelpTextProcess(void*) { helpProcessCount++; }
WEAK bool stub_WidgetGetEnabled(void*)
    asm("_ZN7CWidget10GetEnabledEv");
WEAK bool stub_WidgetGetEnabled(void*) { return true; }
void stub_WidgetButtonDraw(void*) asm("_ZN13CWidgetButton4DrawEv");
void stub_WidgetButtonDraw(void*) { buttonDrawCount++; }
WEAK bool stub_TouchIsReleased(int32, void*, int32)
    asm("_ZN15CTouchInterface10IsReleasedENS_9WidgetIDsEP9CVector2Di");
WEAK bool stub_TouchIsReleased(int32 widget, void*, int32) {
    touchReleasedCount++;
    touchReleasedWidget = widget;
    return false;
}
WEAK void stub_TouchDrawAll(bool)
    asm("_ZN15CTouchInterface7DrawAllEb");
WEAK void stub_TouchDrawAll(bool) { drawAllCount++; }
WEAK void stub_TouchVisualizeAll(bool)
    asm("_ZN15CTouchInterface12VisualizeAllEb");
WEAK void stub_TouchVisualizeAll(bool) { visualizeCount++; }
WEAK int32 stub_HIDGetInputType() asm("_ZN4CHID12GetInputTypeEv");
WEAK int32 stub_HIDGetInputType() { return 0; }

// ---- messages / text ----
void stub_MessagesAddToPreviousBriefArray(char const*, uint16*,
                                          int32, int32, int32,
                                          int32, int32, int32,
                                          uint16*)
    asm("_ZN9CMessages23AddToPreviousBriefArrayEPKcPtiiiiiiS2_");
void stub_MessagesAddToPreviousBriefArray(char const*, uint16*,
                                          int32, int32, int32,
                                          int32, int32, int32,
                                          uint16*) {
    briefCount++;
}
void stub_MessagesInsertNumberInString(uint16*, int32, int32,
                                       int32, int32, int32, int32,
                                       uint16*)
    asm("_ZN9CMessages20InsertNumberInStringEPtiiiiiiS0_");
void stub_MessagesInsertNumberInString(uint16* src, int32, int32,
                                       int32, int32, int32, int32,
                                       uint16* dst) {
    int i = 0;
    while (src && src[i] && i < 100) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = 0;
}
void stub_AsciiToGxtChar(char const*, uint16*)
    asm("_Z14AsciiToGxtCharPKcPt");
void stub_AsciiToGxtChar(char const* src, uint16* dst) {
    int i = 0;
    while (src[i]) {
        dst[i] = static_cast<uint8>(src[i]);
        i++;
    }
    dst[i] = 0;
}
uint16* stub_TextGet(void*, char const*) asm("_ZN5CText3GetEPKc");
uint16* stub_TextGet(void*, char const*) { return textGetBuffer; }

// ---- player / ped / vehicle ----
void* stub_FindPlayerPed(int32) asm("_Z13FindPlayerPedi");
void* stub_FindPlayerPed(int32) { return playerPed; }
void* stub_FindPlayerVehicle(int32, bool)
    asm("_Z17FindPlayerVehicleib");
void* stub_FindPlayerVehicle(int32, bool) {
    findVehicleCount++;
    return playerVehicle;
}
WEAK float stub_PlayerPedGetWeaponRadius(void*)
    asm("_ZN10CPlayerPed23GetWeaponRadiusOnScreenEv");
WEAK float stub_PlayerPedGetWeaponRadius(void*) {
    return weaponRadius;
}
WEAK void* stub_PedIntelligenceGetTaskUseGun(void const*)
    asm("_ZNK16CPedIntelligence13GetTaskUseGunEv");
WEAK void* stub_PedIntelligenceGetTaskUseGun(void const*) {
    return nullptr;
}
WEAK bool stub_PedIntelligenceGetUsingParachute(void const*)
    asm("_ZNK16CPedIntelligence17GetUsingParachuteEv");
WEAK bool stub_PedIntelligenceGetUsingParachute(void const*) {
    return false;
}
WEAK bool stub_WeaponIsTypeMelee(void const*)
    asm("_ZNK7CWeapon11IsTypeMeleeEv");
WEAK bool stub_WeaponIsTypeMelee(void const*) { return false; }
void* stub_WeaponInfoGetWeaponInfo(int32, int8)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
static int32 weaponInfoBlock[8] = {0, 0, 0, 10};
void* stub_WeaponInfoGetWeaponInfo(int32, int8) {
    return weaponInfoBlock;
}
WEAK void* stub_PadGetPad(int32) asm("_ZN4CPad6GetPadEi");
static char padBlock[64];
WEAK void* stub_PadGetPad(int32) { return padBlock; }
WEAK uint8 stub_PadGetDisplayScreenRecord(void*)
    asm("_ZN4CPad22GetDisplayScreenRecordEv");
WEAK uint8 stub_PadGetDisplayScreenRecord(void*) { return 0; }
WEAK uint8 stub_PadGetDisplayVitalStats(void*, void*)
    asm("_ZN4CPad20GetDisplayVitalStatsEP4CPed");
WEAK uint8 stub_PadGetDisplayVitalStats(void*, void*) {
    return static_cast<uint8>(displayVitalStatsValue);
}

// ---- camera / game logic / scripts / menu ----
WEAK uint8 stub_CameraGetFading(void*)
    asm("_ZN7CCamera9GetFadingEv");
WEAK uint8 stub_CameraGetFading(void*) {
    return static_cast<uint8>(cameraFading);
}
WEAK int32 stub_CameraGetScreenFadeStatus(void*)
    asm("_ZN7CCamera19GetScreenFadeStatusEv");
WEAK int32 stub_CameraGetScreenFadeStatus(void*) {
    return cameraFadeStatus;
}
WEAK float stub_CameraGetCutsceneBarHeight(void*)
    asm("_ZN7CCamera20GetCutsceneBarHeightEv");
WEAK float stub_CameraGetCutsceneBarHeight(void*) {
    return cutsceneBarHeight;
}
WEAK uint8 stub_GameLogicIsCoop()
    asm("_ZN10CGameLogic17IsCoopGameGoingOnEv");
WEAK uint8 stub_GameLogicIsCoop() {
    return static_cast<uint8>(coopValue);
}
WEAK uint8 stub_GameLogicSkip()
    asm("_ZN10CGameLogic18SkipCanBeActivatedEv");
WEAK uint8 stub_GameLogicSkip() {
    return static_cast<uint8>(skipValue);
}
WEAK void stub_ScriptsDrawScriptSprites(uint8)
    asm("_ZN11CTheScripts30DrawScriptSpritesAndRectanglesEh");
WEAK void stub_ScriptsDrawScriptSprites(uint8) {
    scriptSpritesCount++;
}
WEAK void stub_MenuSystemProcess(int8)
    asm("_ZN11CMenuSystem7ProcessEa");
WEAK void stub_MenuSystemProcess(int8) { menuProcessCount++; }
WEAK void stub_RadarDrawMap() asm("_ZN6CRadar7DrawMapEv");
WEAK void stub_RadarDrawMap() { radarMapCount++; }
WEAK void stub_RadarDrawBlips(float) asm("_ZN6CRadar9DrawBlipsEf");
WEAK void stub_RadarDrawBlips(float) { radarBlipsCount++; }
WEAK void stub_RadarDraw3dMarkers()
    asm("_ZN6CRadar13Draw3dMarkersEv");
WEAK void stub_RadarDraw3dMarkers() { radarMarkersCount++; }
void stub_HoldEffectDraw(void*) asm("_ZN11CHoldEffect4DrawEv");
void stub_HoldEffectDraw(void*) {}
int32 stub_OS_SystemForm() asm("_Z13OS_SystemFormv");
int32 stub_OS_SystemForm() { return osSystemForm; }
void stub_emu_GammaSet(uint8) asm("_Z12emu_GammaSeth");
void stub_emu_GammaSet(uint8 v) {
    gammaCount++;
    gammaLast = v;
}

// ---- renderware / txd ----
void stub_RwRenderStateSet(int32, void*)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
void stub_RwRenderStateSet(int32, void*) { renderStateCount++; }
static void* textureRaster;
static void* textureBlock[4];
void* stub_RwTextureRead(char const*, char const*)
    asm("_Z13RwTextureReadPKcS0_");
void* stub_RwTextureRead(char const*, char const*) {
    textureBlock[0] = &textureRaster;
    return textureBlock;
}
void stub_SpriteRenderOneXLUSprite(float, float, float, float,
                                   float, uint8, uint8, uint8,
                                   int16, float, uint8, uint8,
                                   uint8, float, float)
    asm("_ZN7CSprite18RenderOneXLUSpriteEfffffhhhsfhhhff");
void stub_SpriteRenderOneXLUSprite(float, float, float, float,
                                   float, uint8, uint8, uint8,
                                   int16, float, uint8, uint8,
                                   uint8, float, float) {
    spriteDrawCount++;
}
WEAK void* stub_TextureDatabaseGetDatabase(char const*)
    asm("_ZN22TextureDatabaseRuntime11GetDatabaseEPKc");
WEAK void* stub_TextureDatabaseGetDatabase(char const*) {
    return nullptr;
}
WEAK void stub_TextureDatabaseRegister(void*)
    asm("_ZN22TextureDatabaseRuntime8RegisterEPS_");
WEAK void stub_TextureDatabaseRegister(void*) {}
int32 stub_TxdFindSlot(char const*)
    asm("_ZN9CTxdStore11FindTxdSlotEPKc");
int32 stub_TxdFindSlot(char const*) { return 7; }
void stub_TxdRemoveSlot(int32) asm("_ZN9CTxdStore13RemoveTxdSlotEi");
void stub_TxdRemoveSlot(int32) { txdRemoveCount++; }
int32 stub_TxdAddSlot(char const*, char const*, bool)
    asm("_ZN9CTxdStore10AddTxdSlotEPKcS1_b");
int32 stub_TxdAddSlot(char const*, char const*, bool) {
    txdAddCount++;
    return 3;
}
void stub_TxdLoad(int32, char const*)
    asm("_ZN9CTxdStore7LoadTxdEiPKc");
void stub_TxdLoad(int32, char const*) {}
void stub_TxdAddRef(int32) asm("_ZN9CTxdStore6AddRefEi");
void stub_TxdAddRef(int32) {}
void stub_TxdPushCurrent() asm("_ZN9CTxdStore14PushCurrentTxdEv");
void stub_TxdPushCurrent() {}
void stub_TxdSetCurrent(int32, char const*)
    asm("_ZN9CTxdStore13SetCurrentTxdEiPKc");
void stub_TxdSetCurrent(int32, char const*) {}
void stub_TxdPopCurrent() asm("_ZN9CTxdStore13PopCurrentTxdEv");
void stub_TxdPopCurrent() {}

static void resetAll() {
    std::memset(stub_RsGlobal, 0, sizeof(stub_RsGlobal));
    *reinterpret_cast<int32*>(stub_RsGlobal + 8) = 640;
    *reinterpret_cast<int32*>(stub_RsGlobal + 0xC) = 448;
    std::memset(stub_TheCamera, 0, sizeof(stub_TheCamera));
    std::memset(stub_gMobileMenu, 0, sizeof(stub_gMobileMenu));
    std::memset(stub_FrontEndMenuManager, 0,
                sizeof(stub_FrontEndMenuManager));
    std::memset(stub_m_pWidgets, 0, sizeof(stub_m_pWidgets));
    std::memset(stub_Players, 0, sizeof(stub_Players));
    std::memset(stub_IntroTextLines, 0,
                sizeof(stub_IntroTextLines));
    std::memset(stub_MessageIDString, 0,
                sizeof(stub_MessageIDString));
    std::memset(stub_OnscnTimer, 0, sizeof(stub_OnscnTimer));
    std::memset(stub_MobileSettings, 0,
                sizeof(stub_MobileSettings));
    std::memset(stub_NewMouseControllerState, 0,
                sizeof(stub_NewMouseControllerState));
    stub_PlayerInFocus = 0;
    stub_currArea = 0;
    stub_bDrawCrossHair = 0;
    stub_bDisplayHud = 1;
    stub_bPlayerIsOffTheMap = 0;
    stub_bDrawSubtitlesBeforeFade = 0;
    stub_bDrawOddJobTitleBeforeFade = 0;
    stub_bUseMessageFormatting = 0;
    stub_MessageWidth = 0;
    stub_MessageCentre = 0;
    stub_ms_fTimeStep = 25.0f; // DtMs() == 500
    stub_m_snTimeInMilliseconds = 0;
    stub_m_UserPause = 0;
    stub_m_FrameCounter = 10;
    stub_gbCineyCam = 0;
    stub_multX = 0.5f;
    stub_multY = 0.5f;
    stub_ms_running = 0;
    stub_ms_cutsceneProcessing = 0;
    stub_ms_exitEnterState = 0;
    stub_bGangWarsActive = 0;
    stub_m_pCurrZoneInfo = nullptr;
    stub_ms_bTakePhoto = 0;
    stub_num_menus_in_use = 0;
    CHud::m_pZoneName = nullptr;
    CHud::m_pLastZoneName = nullptr;
    CHud::m_ZoneToPrint = nullptr;
    std::memset(CHud::m_Message, 0, sizeof(CHud::m_Message));
    std::memset(CHud::m_BigMessage, 0, sizeof(CHud::m_BigMessage));
    std::memset(BigMessageInUse, 0, sizeof(float) * 8);
    std::memset(BigMessageX, 0, sizeof(float) * 8);
    std::memset(BigMessageAlpha, 0, sizeof(float) * 8);
    std::memset(LastBigMessage, 0, sizeof(uint16) * 8 * 128);
    OddJob2On = 0;
    OddJob2Timer = 0;
    OddJob2XOffset = 0;
    OddJob2OffTimer = 0;
    CHud::m_ZoneNameTimer = CHud::m_ZoneFadeTimer = 0;
    CHud::m_ZoneState = 0;
    CHud::m_VehicleNameTimer = CHud::m_VehicleFadeTimer = 0;
    CHud::m_VehicleState = 0;
    CHud::m_pVehicleName = nullptr;
    CHud::m_pLastVehicleName = nullptr;
    CHud::m_pVehicleNameToPrint = nullptr;
    CHud::bDrawingVitalStats = 0;
    CHud::bScriptDontDisplayRadar = 0;
    CHud::bScriptForceDisplayWithCounters = 0;
    CHud::bScriptDontDisplayVehicleName = 0;
    CHud::bScriptDontDisplayAreaName = 0;
    CHud::m_ItemToFlash = -1;
    fontPrintCount = fontPrintFromBottomCount = 0;
    spriteDrawCount = spriteDrawRectCount = 0;
    renderStateCount = touchReleasedCount = 0;
    helpAddCount = helpClearCount = helpProcessCount = 0;
    briefCount = txdAddCount = txdRemoveCount = 0;
    spriteDeleteCount = radarMapCount = radarBlipsCount = 0;
    radarMarkersCount = gammaCount = scriptSpritesCount = 0;
    findVehicleCount = menuProcessCount = 0;
    drawAllCount = visualizeCount = buttonDrawCount = 0;
    weaponRadius = 0.5f;
    playerVehicle = nullptr;
    playerPed = nullptr;
    coopValue = skipValue = 0;
    cameraFading = cameraFadeStatus = 0;
    cutsceneBarHeight = 40.0f;
    osSystemForm = 0;
    displayVitalStatsValue = 0;
    std::memset(fontPrintText, 0, sizeof(fontPrintText));
}

static uint16 zoneText[] = {'Z', 'O', 'N', 'E', 0};
static uint16 vehicleText[] = {'C', 'A', 'R', 0};
static uint16 helloText[] = {'H', 'I', 0};

int main() {
    // SetMessage / SetBigMessage quirks
    resetAll();
    CHud::SetMessage(helloText);
    CHECK(CHud::m_Message[0] == 'H' && CHud::m_Message[2] == 0);
    CHud::SetMessage(nullptr);
    CHECK(CHud::m_Message[0] == 0);
    static uint16 longText[401];
    for (int i = 0; i < 400; i++)
        longText[i] = 'A';
    longText[400] = 0;
    CHud::m_BigMessage[0][0] = 'X';
    CHud::SetMessage(longText);
    CHECK(CHud::m_Message[399] == 'A');
    CHECK(CHud::m_BigMessage[0][0] == 0); // terminator spill

    resetAll();
    uint16 bigText[] = {'B', 'I', 'G', 0};
    CHud::SetBigMessage(bigText, 3);
    CHECK(CHud::m_BigMessage[3][0] == 'B');
    CHECK(bigText[0] == 0); // non-5 slots clear the source
    CHECK(LastBigMessage[3][0] == 0 && LastBigMessage[3][3] == 0);
    uint16 oddText[] = {'O', 'D', 'D', 0};
    OddJob2On = 2;
    OddJob2OffTimer = 99.0f;
    CHud::SetBigMessage(oddText, 5);
    CHECK(LastBigMessage[5][0] == 'O');
    CHECK(OddJob2On == 0 && OddJob2OffTimer == 0.0f);
    CHECK(oddText[0] == 'O'); // slot 5 does not clear
    BigMessageInUse[5] = 1.0f;
    uint16 oddText2[] = {'N', 'E', 'W', 0};
    CHud::SetBigMessage(oddText2, 5);
    CHECK(CHud::m_BigMessage[5][0] == 'O'); // in use: blocked

    // GetRidOfAllHudMessages slot sparing
    resetAll();
    for (int i = 0; i < 8; i++)
        CHud::m_BigMessage[i][0] = 'M';
    CHud::GetRidOfAllHudMessages(1);
    CHECK(CHud::m_BigMessage[0][0] == 0);
    CHECK(CHud::m_BigMessage[1][0] == 'M');
    CHECK(CHud::m_BigMessage[4][0] == 'M');
    CHud::GetRidOfAllHudMessages(0);
    CHECK(CHud::m_BigMessage[1][0] == 0);
    CHECK(CHud::m_BigMessage[4][0] == 0);
    BigMessageInUse[2] = 5.0f;
    CHud::m_BigMessage[2][0] = 'M';
    CHud::GetRidOfAllHudMessages(0);
    CHECK(CHud::m_BigMessage[2][0] == 'M');

    // SetZoneName gate + GetYPosBasedOnHealth
    resetAll();
    stub_currArea = 1;
    CHud::SetZoneName(zoneText, 0);
    CHECK(CHud::m_pZoneName == nullptr);
    CHud::SetZoneName(zoneText, 1);
    CHECK(CHud::m_pZoneName == zoneText);
    stub_Players[0x18B] = 50;
    CHECK_F(CHud::GetYPosBasedOnHealth(0, 100.0f, 10), 90.0f);
    stub_Players[0x18B] = 150;
    CHECK_F(CHud::GetYPosBasedOnHealth(0, 100.0f, 10), 100.0f);

    // ReInitialise
    resetAll();
    *reinterpret_cast<int32*>(stub_Players + 0x120) = 1234;
    *reinterpret_cast<int32*>(stub_Players + 0xF4) = 5678;
    CHud::ReInitialise();
    CHECK(CHud::m_Wants_To_Draw_Hud);
    CHECK(CHud::m_ItemToFlash == -1);
    CHECK_F(PagerXOffset, 150.0f);
    CHECK(CHud::m_EnergyLostState == 5);
    CHECK(CHud::m_WeaponState == 5);
    CHECK(CHud::m_LastTimeEnergyLost == 1234);
    CHECK(CHud::m_LastDisplayScore == 5678);

    // DrawFadeState
    resetAll();
    CHud::m_WantedState = ZONE_OFF;
    float alpha = CHud::DrawFadeState(DS_WANTED, 1);
    CHECK(CHud::m_WantedState == ZONE_FADEIN);
    CHECK_F(alpha, 127.5f);
    CHECK(CHud::m_WantedTimer == 505);
    alpha = CHud::DrawFadeState(DS_WANTED, 1);
    // fade == 1000 exactly stays FADEIN (quirk, TERAMATI)
    CHECK(CHud::m_WantedState == ZONE_FADEIN);
    CHECK_F(alpha, 255.0f);
    alpha = CHud::DrawFadeState(DS_WANTED, 1);
    CHECK(CHud::m_WantedState == ZONE_ON);
    CHud::m_WantedTimer = 20000;
    alpha = CHud::DrawFadeState(DS_WANTED, 0);
    CHECK(CHud::m_WantedState == ZONE_FADEOUT_NEW_WAITING);
    CHECK(CHud::m_WantedFadeTimer == 3000);
    CHud::m_WeaponState = ZONE_FADEOUT;
    CHud::m_WeaponFadeTimer = 400;
    alpha = CHud::DrawFadeState(DS_WEAPON, 0);
    CHECK(CHud::m_WeaponState == ZONE_OFF);
    CHECK_F(alpha, 0.0f);

    // Help message queue + brief + stat update
    resetAll();
    static char helpWidget[64];
    stub_m_pWidgets[162] = helpWidget;
    CHud::SetHelpMessage("KEY", helloText, false, true, true,
                         1000);
    CHECK(helpAddCount == 1 && briefCount == 1);
    CHud::SetHelpMessage("KEY", nullptr, false, false, false, 0);
    CHECK(helpClearCount == 1 && briefCount == 1);
    CHud::SetHelpMessageStatUpdate(1, 42, 3.5f, 1.0f);
    CHECK(helpAddCount == 2 && helpStatId == 42);
    CHECK(fontPrintText[0] == '+');
    CHud::SetHelpMessageStatUpdate(0, 42, 3.5f, 1.0f);
    CHECK(fontPrintText[0] == '-');

    // DrawAreaName fade-in then on
    resetAll();
    CHud::m_pZoneName = zoneText;
    CHud::DrawAreaName(); // OFF -> FADEIN, alpha 127.5
    CHECK(CHud::m_ZoneState == ZONE_FADEIN);
    CHECK(fontPrintCount == 1);
    CHECK(fontColour.r == 3 && fontColour.a == 127);
    CHud::DrawAreaName(); // fade == 1000 exactly: still FADEIN
    CHECK(CHud::m_ZoneState == ZONE_FADEIN);
    CHud::DrawAreaName(); // fade exceeds 1000 -> ON
    CHECK(CHud::m_ZoneState == ZONE_ON);
    CHud::m_Message[0] = 'M';
    CHud::DrawAreaName(); // suppressed, forced fadeout
    CHECK(CHud::m_ZoneState == ZONE_FADEOUT);
    CHECK(fontPrintCount == 3);

    // DrawVehicleName
    resetAll();
    CHud::m_pVehicleName = vehicleText;
    CHud::DrawVehicleName();
    CHECK(CHud::m_VehicleState == ZONE_FADEIN);
    CHECK(fontPrintCount == 1);
    CHECK(fontColour.r == 1);
    CHud::m_pVehicleName = nullptr;
    CHud::DrawVehicleName();
    CHECK(CHud::m_VehicleState == 0);
    CHECK(CHud::m_pLastVehicleName == nullptr);

    // DrawSubtitles + cutscene-clear quirk
    resetAll();
    CHud::m_Message[0] = 'S';
    CHud::DrawSubtitles();
    CHECK(fontPrintCount == 1);
    stub_TheCamera[0x43] = 1;
    *reinterpret_cast<int32*>(stub_MobileSettings + 0x3D0) = 1;
    CHud::DrawSubtitles();
    CHECK(fontPrintCount == 2);
    stub_TheCamera[0x43] = 0;
    CHud::DrawSubtitles(); // clears message, still prints
    CHECK(CHud::m_Message[0] == 0);
    CHECK(fontPrintCount == 3);

    // Success / busted / mission title init-then-draw
    resetAll();
    CHud::m_BigMessage[0][0] = 'W';
    CHud::DrawSuccessFailedMessage();
    CHECK(BigMessageInUse[0] == 1.0f && fontPrintCount == 0);
    CHud::DrawSuccessFailedMessage();
    CHECK(fontPrintCount == 1);
    CHECK(BigMessageAlpha[0] > 0.0f);
    CHud::m_BigMessage[2][0] = 'B';
    CHud::DrawBustedWastedMessage();
    CHECK(BigMessageInUse[2] == 1.0f);
    CHud::DrawBustedWastedMessage();
    CHECK(fontPrintFromBottomCount == 1);
    CHud::m_BigMessage[1][0] = 'T';
    stub_m_pWidgets[162] = helpWidget;
    CHud::DrawMissionTitle();
    CHECK(BigMessageInUse[1] == 1.0f && helpClearCount == 1);
    CHud::DrawMissionTitle();
    CHECK(BigMessageAlpha[1] == 255.0f);
    CHud::ResetWastedText();
    CHECK(CHud::m_BigMessage[0][0] == 0);
    CHECK(BigMessageInUse[2] == 0.0f);

    // OddJob slot 5 state machine
    resetAll();
    CHud::m_BigMessage[5][0] = 'J';
    CHud::DrawOddJobMessage(1);
    CHECK(OddJob2On == 1);
    CHECK_F(OddJob2XOffset, 380.0f);
    CHECK(fontPrintCount == 1);
    OddJob2XOffset = 1.0f;
    CHud::DrawOddJobMessage(1);
    CHECK(OddJob2On == 2);
    CHud::DrawOddJobMessage(0); // beforeFade=0: slot 5 skipped
    CHECK(OddJob2Timer == 0);

    // DrawScriptText one line
    resetAll();
    char* line = stub_IntroTextLines;
    *reinterpret_cast<float*>(line + 0x4) = 1.0f;
    *reinterpret_cast<uint32*>(line + 0x8) = 0xFF112233;
    *reinterpret_cast<float*>(line + 0x2C) = 320.0f;
    *reinterpret_cast<float*>(line + 0x30) = 224.0f;
    line[0x23] = 1;
    std::strcpy(line + 0x34, "KEY");
    CHud::DrawScriptText(1);
    CHECK(scriptSpritesCount == 1);
    CHECK(fontPrintCount == 1);
    CHECK_F(fontPrintX, 320.0f);
    CHECK_F(fontPrintY, 224.0f);
    CHud::DrawScriptText(0);
    CHECK(fontPrintCount == 1);

    // DrawCrossHairs: third-person, fixed, scope
    resetAll();
    static char pedBlock[0x1000];
    std::memset(pedBlock, 0, sizeof(pedBlock));
    *reinterpret_cast<void**>(stub_Players) = pedBlock;
    stub_TheCamera[0x5F] = 0;
    *reinterpret_cast<uint16*>(stub_TheCamera + 0x186) = 53;
    *reinterpret_cast<int32*>(pedBlock + 0x730) = 30;
    static char pedFlagObj[128];
    std::memset(pedFlagObj, 0, sizeof(pedFlagObj));
    pedFlagObj[0x48] = 0x8;
    *reinterpret_cast<void**>(pedBlock + 0x540) = pedFlagObj;
    static char intelligence[128];
    *reinterpret_cast<void**>(pedBlock + 0x538) = intelligence;
    CHud::DrawCrossHairs();
    CHECK(spriteDrawCount == 4);
    resetAll();
    *reinterpret_cast<void**>(stub_Players) = pedBlock;
    *reinterpret_cast<uint16*>(stub_TheCamera + 0x186) = 34;
    CHud::DrawCrossHairs(); // fixed crosshair via mode mask
    CHECK(spriteDrawCount == 4);
    resetAll();
    *reinterpret_cast<void**>(stub_Players) = pedBlock;
    *reinterpret_cast<uint16*>(stub_TheCamera + 0x186) = 7;
    stub_bDrawCrossHair = 2;
    CHud::DrawCrossHairs(); // scope + black bars
    CHECK(spriteDrawCount == 4);
    CHECK(spriteDrawRectCount == 4);

    // DrawRadar widget + flash gate
    resetAll();
    static char radarWidget[256];
    std::memset(radarWidget, 0, sizeof(radarWidget));
    *reinterpret_cast<float*>(radarWidget + 0x2C) = 10.0f;
    *reinterpret_cast<float*>(radarWidget + 0x30) = 400.0f;
    *reinterpret_cast<float*>(radarWidget + 0x34) = 110.0f;
    *reinterpret_cast<float*>(radarWidget + 0x38) = 300.0f;
    radarWidget[0x58] = 200;
    stub_m_pWidgets[161] = radarWidget;
    playerPed = pedBlock;
    CHud::DrawRadar();
    CHECK(radarMapCount == 1 && radarBlipsCount == 1);
    CHECK(spriteDrawCount == 4); // disc border
    CHud::m_ItemToFlash = 8;
    stub_m_snTimeInMilliseconds = 100; // 100 % 350 < 151
    CHud::DrawRadar();
    CHECK(radarMapCount == 1);
    stub_m_snTimeInMilliseconds = 200;
    CHud::DrawRadar();
    CHECK(radarMapCount == 2);

    // Mission timers / help text / vital stats gates
    resetAll();
    CHud::DrawMissionTimers();
    CHECK(touchReleasedCount == 0);
    stub_OnscnTimer[0x150] = 1;
    CHud::DrawMissionTimers();
    CHECK(touchReleasedCount == 1 && touchReleasedWidget == 0xB0);
    stub_m_pWidgets[162] = helpWidget;
    CHud::DrawHelpText();
    CHECK(helpProcessCount == 1);
    stub_ms_running = 1;
    CHud::DrawHelpText();
    CHECK(helpProcessCount == 1);
    CHud::DrawVitalStats();
    CHECK(touchReleasedWidget == 0xB7);
    stub_TheCamera[0x43] = 1;
    int before = touchReleasedCount;
    CHud::DrawVitalStats();
    CHECK(touchReleasedCount == before);

    // Initialise / Shutdown
    resetAll();
    *reinterpret_cast<int32*>(stub_Players + 0x120) = 1;
    CHud::Initialise();
    CHECK(txdAddCount == 1);
    CHECK(std::strcmp(spriteTextureName, "skipicon") == 0);
    CHud::Shutdown();
    CHECK(spriteDeleteCount == 6 && txdRemoveCount == 1);

    // Draw / DrawAfterFade smoke
    resetAll();
    *reinterpret_cast<void**>(stub_Players) = pedBlock;
    playerPed = pedBlock;
    stub_m_pWidgets[161] = radarWidget;
    stub_m_pWidgets[162] = helpWidget;
    static char buttonWidget[64];
    stub_m_pWidgets[41] = buttonWidget;
    CHud::m_Wants_To_Draw_3dMarkers = true;
    CHud::Draw();
    CHECK(gammaLast == 0);
    CHECK(radarMarkersCount == 1);
    CHud::DrawAfterFade();
    CHECK(drawAllCount == 1);
    CHECK(buttonDrawCount == 1);
    CHECK(helpProcessCount >= 1);
    stub_ms_bTakePhoto = 1;
    int gammaBefore = gammaCount;
    CHud::Draw();
    CHECK(gammaCount == gammaBefore);

    if (failures == 0)
        std::printf("test_hud: all checks passed\n");
    return failures ? 1 : 0;
}
