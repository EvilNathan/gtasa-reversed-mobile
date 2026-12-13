// CHud reimplemented from the arm64 disassembly of the locked
// libGTASA.so (0x51BEE4..0x51FE10, Initialise at 0x55C1C8).
// Status: reversed, NOT verified on device (that needs Farhan's
// real-device A/B test).
//
// Claims are labelled TERAMATI (read from DWARF/disassembly/data),
// INFERENSI (name/meaning guessed) or BELUM TERBUKTI in comments.
// Original quirks are preserved on purpose; see per-function
// notes. Classes not integrated yet are reached through
// asm-labelled externals with the original mangled names;
// CSprite2d/CRGBA/CRect come from Renderer/Sprite2d.h (reversed).
// Member functions of external classes take an explicit `self`
// first argument so the ABI matches (in particular the hidden
// CRGBA return pointer of CHudColours::GetRGBA/GetRGB stays in
// x8 with `this` in x0, TERAMATI at every call site).

#include "Hud.h"

#include <cmath>
#include <cstring>

namespace ext { // external symbols, original mangled names

// ---- globals in other TUs (layout only where touched) ----
extern char RsGlobalRaw[] asm("RsGlobal"); // +8 width, +0xC height
extern char TheCameraRaw[] asm("TheCamera");
extern char TheTextRaw[] asm("TheText");
extern char HudColourRaw[] asm("HudColour"); // CHudColours, 0xC20E91
extern char gStringRaw[] asm("gString");
extern char gMobileMenuRaw[] asm("gMobileMenu"); // +0x24, +0x30
extern char FrontEndMenuManagerRaw[] asm("FrontEndMenuManager");
extern int32 gbCineyCamProcessedOnFrameRaw
    asm("gbCineyCamProcessedOnFrame");
extern void* m_pWidgetsRaw[]
    asm("_ZN15CTouchInterface10m_pWidgetsE");
extern char PlayersRaw[] asm("_ZN6CWorld7PlayersE"); // stride 0x1D8
extern uint8 PlayerInFocusRaw asm("_ZN6CWorld13PlayerInFocusE");
extern int32 currAreaRaw asm("_ZN5CGame8currAreaE");
extern int32 bDrawCrossHairRaw
    asm("_ZN11CTheScripts14bDrawCrossHairE");
extern uint8 bDisplayHudRaw asm("_ZN11CTheScripts11bDisplayHudE");
extern uint8 bPlayerIsOffTheMapRaw
    asm("_ZN11CTheScripts18bPlayerIsOffTheMapE");
extern uint8 bDrawSubtitlesBeforeFadeRaw
    asm("_ZN11CTheScripts24bDrawSubtitlesBeforeFadeE");
extern uint8 bDrawOddJobTitleBeforeFadeRaw
    asm("_ZN11CTheScripts26bDrawOddJobTitleBeforeFadeE");
extern uint8 bUseMessageFormattingRaw
    asm("_ZN11CTheScripts21bUseMessageFormattingE");
extern uint16 MessageWidthRaw asm("_ZN11CTheScripts12MessageWidthE");
extern uint16 MessageCentreRaw
    asm("_ZN11CTheScripts13MessageCentreE");
extern char IntroTextLinesRaw[]
    asm("_ZN11CTheScripts14IntroTextLinesE"); // 96 x 0x44
extern float ms_fTimeStepRaw asm("_ZN6CTimer12ms_fTimeStepE");
extern uint32 m_snTimeInMillisecondsRaw
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern uint8 m_UserPauseRaw asm("_ZN6CTimer11m_UserPauseE");
extern int32 m_FrameCounterRaw asm("_ZN6CTimer14m_FrameCounterE");
extern float m_f3rdPersonCHairMultXRaw
    asm("_ZN7CCamera22m_f3rdPersonCHairMultXE");
extern float m_f3rdPersonCHairMultYRaw
    asm("_ZN7CCamera22m_f3rdPersonCHairMultYE");
extern uint8 ms_runningRaw asm("_ZN12CCutsceneMgr10ms_runningE");
extern uint8 ms_cutsceneProcessingRaw
    asm("_ZN12CCutsceneMgr21ms_cutsceneProcessingE");
extern char MessageIDStringRaw[]
    asm("_ZN8CGarages15MessageIDStringE");
extern char OnscnTimerRaw[] asm("_ZN12CUserDisplay10OnscnTimerE");
extern int32 ms_exitEnterStateRaw
    asm("_ZN17CEntryExitManager17ms_exitEnterStateE");
extern uint8 bGangWarsActiveRaw
    asm("_ZN9CGangWars15bGangWarsActiveE");
extern void* m_pCurrZoneInfoRaw
    asm("_ZN9CPopCycle15m_pCurrZoneInfoE");
extern char MobileSettingsRaw[] asm("_ZN14MobileSettings8settingsE");
extern uint8 ms_bTakePhotoRaw asm("_ZN7CWeapon13ms_bTakePhotoE");
extern uint8 num_menus_in_useRaw
    asm("_ZN11CMenuSystem16num_menus_in_useE");
extern uint8 NewMouseControllerStateRaw[]
    asm("_ZN4CPad23NewMouseControllerStateE");

// ---- CFont (reversed, reached via asm labels: Font.h conflicts
// with Sprite2d.h, see Hud.h dedupe note) ----
void FontSetBackground(uint8, uint8)
    asm("_ZN5CFont13SetBackgroundEhh");
void FontSetBackgroundColor(CRGBA)
    asm("_ZN5CFont18SetBackgroundColorE5CRGBA");
void FontSetCentreSize(float) asm("_ZN5CFont13SetCentreSizeEf");
void FontSetColor(CRGBA) asm("_ZN5CFont8SetColorE5CRGBA");
void FontSetDropColor(CRGBA) asm("_ZN5CFont12SetDropColorE5CRGBA");
void FontSetDropShadowPosition(int8)
    asm("_ZN5CFont21SetDropShadowPositionEa");
void FontSetEdge(int8) asm("_ZN5CFont7SetEdgeEa");
void FontSetFontStyle(uint8) asm("_ZN5CFont12SetFontStyleEh");
void FontSetJustify(uint8) asm("_ZN5CFont10SetJustifyEh");
void FontSetOrientation(uint8) asm("_ZN5CFont14SetOrientationEh");
void FontSetProportional(uint8) asm("_ZN5CFont15SetProportionalEh");
void FontSetRightJustifyWrap(float)
    asm("_ZN5CFont19SetRightJustifyWrapEf");
void FontSetScale(float) asm("_ZN5CFont8SetScaleEf");
void FontSetSlant(float) asm("_ZN5CFont8SetSlantEf");
void FontSetWrapx(float) asm("_ZN5CFont8SetWrapxEf");
void FontPrintString(float, float, uint16*)
    asm("_ZN5CFont11PrintStringEffPt");
void FontPrintStringFromBottom(float, float, uint16*)
    asm("_ZN5CFont21PrintStringFromBottomEffPt");
int16 FontGetNumberLines(float, float, uint16*)
    asm("_ZN5CFont14GetNumberLinesEffPt");
float FontGetHeight(bool) asm("_ZN5CFont9GetHeightEb");

// ---- CHudColours (not reversed yet) ----
CRGBA HudColoursGetRGBA(void* self, uint8 index)
    asm("_ZN11CHudColours7GetRGBAEh");
CRGBA HudColoursGetRGB(void* self, uint8 index, uint8 alpha)
    asm("_ZN11CHudColours6GetRGBEhh");

// ---- widgets / touch ----
void WidgetHelpTextAddMessage(void* self, uint16* text, bool flag,
                              uint16 stat, float v1, float v2,
                              uint32 time)
    asm("_ZN15CWidgetHelpText17AddMessageToQueueEPtbtffj");
void WidgetHelpTextClearQueue(void* self, bool flag)
    asm("_ZN15CWidgetHelpText10ClearQueueEb");
void WidgetHelpTextProcess(void* self)
    asm("_ZN15CWidgetHelpText7ProcessEv");
bool WidgetGetEnabled(void* self) asm("_ZN7CWidget10GetEnabledEv");
void WidgetButtonDraw(void* self) asm("_ZN13CWidgetButton4DrawEv");
bool TouchIsReleased(int32 widget, void* pos, int32 type)
    asm("_ZN15CTouchInterface10IsReleasedENS_9WidgetIDsEP9CVector2Di");
void TouchDrawAll(bool) asm("_ZN15CTouchInterface7DrawAllEb");
void TouchVisualizeAll(bool)
    asm("_ZN15CTouchInterface12VisualizeAllEb");
int32 HIDGetInputType() asm("_ZN4CHID12GetInputTypeEv");

// ---- messages / text ----
void MessagesAddToPreviousBriefArray(char const*, uint16*, int32,
                                     int32, int32, int32, int32,
                                     int32, uint16*)
    asm("_ZN9CMessages23AddToPreviousBriefArrayEPKcPtiiiiiiS2_");
void MessagesInsertNumberInString(uint16*, int32, int32, int32,
                                  int32, int32, int32, uint16*)
    asm("_ZN9CMessages20InsertNumberInStringEPtiiiiiiS0_");
void AsciiToGxtChar(char const*, uint16*)
    asm("_Z14AsciiToGxtCharPKcPt");
uint16* TextGet(void* self, char const* key)
    asm("_ZN5CText3GetEPKc");

// ---- player / ped / vehicle ----
void* FindPlayerPed(int32) asm("_Z13FindPlayerPedi");
void* FindPlayerVehicle(int32, bool) asm("_Z17FindPlayerVehicleib");
float PlayerPedGetWeaponRadius(void* self)
    asm("_ZN10CPlayerPed23GetWeaponRadiusOnScreenEv");
void* PedIntelligenceGetTaskUseGun(void const* self)
    asm("_ZNK16CPedIntelligence13GetTaskUseGunEv");
bool PedIntelligenceGetUsingParachute(void const* self)
    asm("_ZNK16CPedIntelligence17GetUsingParachuteEv");
bool WeaponIsTypeMelee(void const* self)
    asm("_ZNK7CWeapon11IsTypeMeleeEv");
void* WeaponInfoGetWeaponInfo(int32 type, int8 skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
void* PadGetPad(int32) asm("_ZN4CPad6GetPadEi");
uint8 PadGetDisplayScreenRecord(void* self)
    asm("_ZN4CPad22GetDisplayScreenRecordEv");
uint8 PadGetDisplayVitalStats(void* self, void* ped)
    asm("_ZN4CPad20GetDisplayVitalStatsEP4CPed");

// ---- camera / game logic / scripts / menu ----
uint8 CameraGetFading(void* self) asm("_ZN7CCamera9GetFadingEv");
int32 CameraGetScreenFadeStatus(void* self)
    asm("_ZN7CCamera19GetScreenFadeStatusEv");
float CameraGetCutsceneBarHeight(void* self)
    asm("_ZN7CCamera20GetCutsceneBarHeightEv");
uint8 GameLogicIsCoopGameGoingOn()
    asm("_ZN10CGameLogic17IsCoopGameGoingOnEv");
uint8 GameLogicSkipCanBeActivated()
    asm("_ZN10CGameLogic18SkipCanBeActivatedEv");
void ScriptsDrawScriptSpritesAndRectangles(uint8)
    asm("_ZN11CTheScripts30DrawScriptSpritesAndRectanglesEh");
void MenuSystemProcess(int8) asm("_ZN11CMenuSystem7ProcessEa");
void RadarDrawMap() asm("_ZN6CRadar7DrawMapEv");
void RadarDrawBlips(float) asm("_ZN6CRadar9DrawBlipsEf");
void RadarDraw3dMarkers() asm("_ZN6CRadar13Draw3dMarkersEv");
void HoldEffectDraw(void* self) asm("_ZN11CHoldEffect4DrawEv");
int32 OS_SystemForm() asm("_Z13OS_SystemFormv");
void emu_GammaSet(uint8) asm("_Z12emu_GammaSeth");

// ---- renderware / txd ----
void RwRenderStateSet(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
void* RwTextureRead(char const*, char const*)
    asm("_Z13RwTextureReadPKcS0_");
void SpriteRenderOneXLUSprite(float, float, float, float, float,
                              uint8, uint8, uint8, int16, float,
                              uint8, uint8, uint8, float, float)
    asm("_ZN7CSprite18RenderOneXLUSpriteEfffffhhhsfhhhff");
void* TextureDatabaseGetDatabase(char const*)
    asm("_ZN22TextureDatabaseRuntime11GetDatabaseEPKc");
void TextureDatabaseRegister(void*)
    asm("_ZN22TextureDatabaseRuntime8RegisterEPS_");
int32 TxdFindSlot(char const*) asm("_ZN9CTxdStore11FindTxdSlotEPKc");
void TxdRemoveSlot(int32) asm("_ZN9CTxdStore13RemoveTxdSlotEi");
int32 TxdAddSlot(char const*, char const*, bool)
    asm("_ZN9CTxdStore10AddTxdSlotEPKcS1_b");
void TxdLoad(int32, char const*) asm("_ZN9CTxdStore7LoadTxdEiPKc");
void TxdAddRef(int32) asm("_ZN9CTxdStore6AddRefEi");
void TxdPushCurrent() asm("_ZN9CTxdStore14PushCurrentTxdEv");
void TxdSetCurrent(int32, char const*)
    asm("_ZN9CTxdStore13SetCurrentTxdEiPKc");
void TxdPopCurrent() asm("_ZN9CTxdStore13PopCurrentTxdEv");

} // namespace ext

// File-scope globals of the original hud.cpp TU (TERAMATI via
// nm/GOT; owned here so the symbols exist exactly once).
extern "C" {
float BigMessageInUse[8];       // 0xC20E00
float BigMessageX[8];           // 0xC20E20
float BigMessageAlpha[8];       // 0xC20E40
uint16 LastBigMessage[8][128];  // 0xC20580, right after m_BigMessage
int16 OddJob2On;                // 0xC20E60
uint16 OddJob2Timer;            // 0xC20E62
float OddJob2XOffset;           // 0xC20E64
float OddJob2OffTimer;          // 0xC20E68
float PagerXOffset;             // 0x886B44 (.data; initial value
                                // BELUM TERBUKTI, ReInitialise sets 150)
}

namespace {

template <typename T>
T& At(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
T& At(char* base, int32 offset) {
    return *reinterpret_cast<T*>(base + offset);
}

int32 ScreenW() { return At<int32>(ext::RsGlobalRaw, 8); }
int32 ScreenH() { return At<int32>(ext::RsGlobalRaw, 0xC); }
float ScreenWf() { return static_cast<float>(ScreenW()); }
float ScreenHf() { return static_cast<float>(ScreenH()); }
// TheCamera byte +0x43 (widescreen/cutscene flag, name
// INFERENSI; every gate below is TERAMATI).
uint8 CameraFlag43() { return At<uint8>(ext::TheCameraRaw, 0x43); }

// (uint32)(ms_fTimeStep / 50 * 1000) with fcvtzu semantics
// (negative/NaN saturate to 0), TERAMATI everywhere.
uint32 DtMs() {
    float v = ext::ms_fTimeStepRaw / 50.0f * 1000.0f;
    return v > 0.0f ? static_cast<uint32>(v) : 0;
}
float DtMsF() { return static_cast<float>(DtMs()); }

void RenderState(int32 state, int32 value) {
    ext::RwRenderStateSet(
        state, reinterpret_cast<void*>(
                   static_cast<uintptr_t>(static_cast<uint32>(value))));
}

CRGBA Colour(uint8 r, uint8 g, uint8 b, uint8 a) {
    return CRGBA(r, g, b, a);
}
CRGBA HudColourRGBA(uint8 index) {
    return ext::HudColoursGetRGBA(ext::HudColourRaw, index);
}
CRGBA HudColourRGB(uint8 index, uint8 alpha) {
    return ext::HudColoursGetRGB(ext::HudColourRaw, index, alpha);
}
uint8 AlphaByte(float alpha) {
    return static_cast<uint8>(static_cast<int32>(alpha));
}

} // namespace

// ---- CHud static storage (addresses in Hud.h) ----
uint16* CHud::m_pZoneName;
uint16* CHud::m_pLastZoneName;
uint16* CHud::m_ZoneToPrint;
uint16 CHud::m_Message[400];
uint16 CHud::m_BigMessage[8][128];
int32 CHud::m_ZoneNameTimer;
int32 CHud::m_ZoneFadeTimer;
int32 CHud::m_ZoneState;
bool CHud::m_Wants_To_Draw_Hud;
bool CHud::m_Wants_To_Draw_3dMarkers;
uint8 CHud::bDrawingVitalStats;
uint16* CHud::m_pVehicleName;
uint16* CHud::m_pLastVehicleName;
int32 CHud::m_VehicleNameTimer;
int32 CHud::m_VehicleFadeTimer;
int32 CHud::m_VehicleState;
uint16* CHud::m_pVehicleNameToPrint;
int32 CHud::m_LastTimeEnergyLost;
int32 CHud::m_EnergyLostTimer;
int32 CHud::m_EnergyLostFadeTimer;
int32 CHud::m_EnergyLostState;
int32 CHud::m_LastDisplayScore;
int32 CHud::m_DisplayScoreTimer;
int32 CHud::m_DisplayScoreFadeTimer;
int32 CHud::m_DisplayScoreState;
int32 CHud::m_LastWanted;
int32 CHud::m_WantedTimer;
int32 CHud::m_WantedFadeTimer;
int32 CHud::m_WantedState;
int32 CHud::m_LastWeapon;
int32 CHud::m_WeaponTimer;
int32 CHud::m_WeaponFadeTimer;
int32 CHud::m_WeaponState;
uint32 CHud::m_LastBreathTime;
CSprite2d CHud::Sprites[6];
int16 CHud::m_ItemToFlash;
uint8 CHud::bScriptDontDisplayRadar;
uint8 CHud::bScriptForceDisplayWithCounters;
uint8 CHud::bScriptDontDisplayVehicleName;
uint8 CHud::bScriptDontDisplayAreaName;
// m_ClockState intentionally not defined: DWARF-only, no symbol
// in the locked build (see Hud.h).

// 0x55C1C8 (Core/Init_overlay.cpp in the original)
void CHud::Initialise() {
    int32 slot = ext::TxdAddSlot("hud", "txd", false);
    ext::TxdLoad(slot, "MODELS\\HUD.TXD");
    ext::TxdAddRef(slot);
    ext::TxdPushCurrent();
    ext::TxdSetCurrent(slot, nullptr);
    Sprites[0].SetTexture(const_cast<char*>("fist"),
                          const_cast<char*>("fistm"));
    Sprites[1].SetTexture(const_cast<char*>("siteM16"),
                          const_cast<char*>("siteM16m"));
    Sprites[2].SetTexture(const_cast<char*>("siterocket"),
                          const_cast<char*>("siterocketm"));
    Sprites[3].SetTexture(const_cast<char*>("radardisc"),
                          const_cast<char*>("radardiscA"));
    Sprites[4].SetTexture(const_cast<char*>("radarRingPlane"),
                          const_cast<char*>("radarRingPlaneA"));
    Sprites[5].SetTexture(const_cast<char*>("skipicon"),
                          const_cast<char*>("SkipIconA"));
    ext::TxdPopCurrent();
    ReInitialise();
}

// 0x51BEE4
void CHud::Shutdown() {
    for (int32 i = 0; i < 6; i++)
        Sprites[i].Delete();
    ext::TxdRemoveSlot(ext::TxdFindSlot("hud"));
}

// 0x51BF40. Quirk: m_pLastZoneName/m_ZoneToPrint are only
// half-reset (LastZoneName cleared, ZoneToPrint untouched),
// and the four fade states start at 5 (ZONE_FORCE_ON value).
void CHud::ReInitialise() {
    m_Wants_To_Draw_Hud = true;
    m_Wants_To_Draw_3dMarkers = true;
    m_ZoneNameTimer = 0;
    m_pZoneName = nullptr;
    m_pLastZoneName = nullptr;
    m_ZoneState = 0;
    m_pVehicleName = nullptr;
    m_pLastVehicleName = nullptr;
    m_pVehicleNameToPrint = nullptr;
    m_VehicleNameTimer = 0;
    m_VehicleFadeTimer = 0;
    m_VehicleState = 0;
    std::memset(m_Message, 0, sizeof(m_Message));
    std::memset(BigMessageInUse, 0, sizeof(BigMessageInUse));
    std::memset(m_BigMessage, 0, sizeof(m_BigMessage));
    m_ItemToFlash = -1;
    PagerXOffset = 150.0f;
    m_EnergyLostState = 5;
    m_DisplayScoreState = 5;
    m_WantedState = 5;
    m_WeaponState = 5;
    char* player = ext::PlayersRaw +
                   ext::PlayerInFocusRaw * 0x1D8;
    m_LastTimeEnergyLost = At<int32>(player, 0x120);
    bScriptDontDisplayRadar = 0;
    bScriptForceDisplayWithCounters = 0;
    bScriptDontDisplayVehicleName = 0;
    bScriptDontDisplayAreaName = 0;
    OddJob2On = 0;
    OddJob2Timer = 0;
    OddJob2XOffset = 0.0f;
    OddJob2OffTimer = 0.0f;
    m_EnergyLostTimer = 0;
    m_EnergyLostFadeTimer = 0;
    m_DisplayScoreTimer = 0;
    m_DisplayScoreFadeTimer = 0;
    m_LastWanted = 0;
    m_WantedTimer = 0;
    m_WantedFadeTimer = 0;
    m_LastWeapon = 0;
    m_WeaponTimer = 0;
    m_WeaponFadeTimer = 0;
    m_LastDisplayScore = At<int32>(player, 0xF4);
    m_LastBreathTime = 0;
}

// 0x51C194. Quirk: a big-message slot is cleared only while
// its BigMessageInUse timer is exactly 0, and slots 1 and 4
// additionally only when `arg` is 0.
void CHud::GetRidOfAllHudMessages(uint8 arg) {
    m_ZoneNameTimer = 0;
    m_pZoneName = nullptr;
    m_ZoneState = 0;
    m_pVehicleName = nullptr;
    m_pVehicleNameToPrint = nullptr;
    m_VehicleNameTimer = 0;
    m_VehicleFadeTimer = 0;
    m_VehicleState = 0;
    std::memset(m_Message, 0, sizeof(m_Message));
    for (int32 i = 0; i < 8; i++) {
        if (BigMessageInUse[i] != 0.0f)
            continue;
        if ((i == 1 || i == 4) && arg != 0)
            continue;
        std::memset(m_BigMessage[i], 0, sizeof(m_BigMessage[i]));
    }
}

// 0x51C358. Players[player] byte +0x18B is the health percent
// (name INFERENSI); above 100 the y is returned unchanged,
// otherwise y += (height / -448) * amount (sign TERAMATI).
float CHud::GetYPosBasedOnHealth(uint8 player, float y,
                                 int8 amount) {
    char* info = ext::PlayersRaw + player * 0x1D8;
    if (At<uint8>(info, 0x18B) > 100)
        return y;
    return y + ScreenHf() / -448.0f * static_cast<float>(amount);
}

// 0x51C3A4
void CHud::SetZoneName(uint16* name, uint8 force) {
    if (!force && (m_ZoneState | ext::currAreaRaw) != 0)
        return;
    m_pZoneName = name;
}

// 0x51C3E0. Help widget is m_pWidgets[162] (0x510/8).
void CHud::SetHelpMessage(char const* key, uint16* text,
                          bool /*unused*/, bool queueFlag,
                          bool addToBrief, uint32 time) {
    void* widget = ext::m_pWidgetsRaw[162];
    if (widget) {
        if (text)
            ext::WidgetHelpTextAddMessage(widget, text, queueFlag,
                                          0, 0.0f, 0.0f, time);
        else
            ext::WidgetHelpTextClearQueue(widget, false);
    }
    if (addToBrief)
        ext::MessagesAddToPreviousBriefArray(
            key, text, -1, -1, -1, -1, -1, -1, nullptr);
}

// 0x51C488. Quirk: the sign is written into gString as a
// 2-byte store ('+'/'-' plus NUL), then converted.
void CHud::SetHelpMessageStatUpdate(uint8 increase, uint16 statId,
                                    float value1, float value2) {
    void* widget = ext::m_pWidgetsRaw[162];
    if (!widget)
        return;
    uint16 buffer[400];
    *reinterpret_cast<uint16*>(ext::gStringRaw) =
        increase ? '+' : '-';
    ext::AsciiToGxtChar(ext::gStringRaw, buffer);
    ext::WidgetHelpTextAddMessage(widget, buffer, false, statId,
                                  value1, value2, 0);
}

// 0x51C518
void CHud::SetVehicleName(uint16* name) { m_pVehicleName = name; }

// 0x51C528. Quirk: a full 400-char copy writes the terminator
// at m_Message[400], which in the original layout is
// m_BigMessage[0][0] (0xC1FA60+800 == 0xC1FD80, TERAMATI);
// reproduced explicitly instead of overflowing the array.
void CHud::SetMessage(uint16* text) {
    uint16 i = 0;
    if (text) {
        while (text[i]) {
            m_Message[i] = text[i];
            i = static_cast<uint16>(i + 1);
            if (i >= 400)
                break;
        }
    }
    if (i < 400)
        m_Message[i] = 0;
    else
        m_BigMessage[0][0] = 0;
}

// 0x51C574. Only writes while BigMessageInUse[slot] == 0
// (slot is not bounds-checked, TERAMATI). Slot 5 also mirrors
// into LastBigMessage and resets the OddJob2 off-timer on any
// differing character. Non-5 slots clear text[0] afterwards
// (quirk). A full 128-char copy terminates at [128], i.e. the
// next slot / LastBigMessage[0][0] for slot 7 (layout
// TERAMATI, reproduced explicitly).
void CHud::SetBigMessage(uint16* text, uint16 slot) {
    if (BigMessageInUse[slot] != 0.0f)
        return;
    uint16 i = 0;
    if (slot == 5) {
        while (text[i]) {
            if (text[i] != LastBigMessage[slot][i]) {
                OddJob2OffTimer = 0.0f;
                OddJob2On = 0;
            }
            m_BigMessage[slot][i] = text[i];
            LastBigMessage[slot][i] = text[i];
            i = static_cast<uint16>(i + 1);
            if (i >= 128)
                break;
        }
    } else {
        while (text[i]) {
            m_BigMessage[slot][i] = text[i];
            i = static_cast<uint16>(i + 1);
            if (i >= 128)
                break;
        }
        text[0] = 0;
    }
    if (i < 128) {
        m_BigMessage[slot][i] = 0;
        LastBigMessage[slot][i] = 0;
    } else if (slot < 7) {
        m_BigMessage[slot + 1][0] = 0;
        LastBigMessage[slot + 1][0] = 0;
    } else {
        LastBigMessage[0][0] = 0; // m_BigMessage end == Last[0]
        // Last end == BigMessageInUse; the original strh only
        // clears the low half of the float (quirk).
        uint16 zero16 = 0;
        std::memcpy(BigMessageInUse, &zero16, sizeof(zero16));
    }
}

// 0x51C670
void CHud::ResetWastedText() {
    BigMessageInUse[2] = 0.0f;
    m_BigMessage[2][0] = 0;
    BigMessageInUse[0] = 0.0f;
    m_BigMessage[0][0] = 0;
}

// 0x51C694. Camera mode is TheCamera.Cams[active].mode
// (+0x5F index, stride 0x228, +0x186 uint16; names INFERENSI,
// offsets TERAMATI). Weapon type is ped weapons[slot] with
// slot at ped+0x8DC (int8), array at ped+0x730, stride 0x20.
void CHud::DrawCrossHairs() {
    char* playerInfo = ext::PlayersRaw +
                       ext::PlayerInFocusRaw * 0x1D8;
    void* ped = At<void*>(playerInfo, 0);
    if (!ped)
        return;
    uint8 activeCam = At<uint8>(ext::TheCameraRaw, 0x5F);
    uint16 mode = At<uint16>(ext::TheCameraRaw,
                             activeCam * 0x228 + 0x186);
    int8 weaponSlot = At<int8>(ped, 0x8DC);
    char* weapon = static_cast<char*>(ped) + weaponSlot * 0x20 +
                   0x730;
    int32 weaponType = At<int32>(weapon, 0);
    bool drawCrossHair = false;
    bool drawThirdPerson = false;

    auto modeIn = [mode](uint64 mask) {
        return mode < 64 && (mask & (1ull << mode)) != 0;
    };
    if (mode <= 0x33) {
        if (modeIn(0x08600400000180ull)) { // 7,8,34,45,46,51
            drawCrossHair = !ext::WeaponIsTypeMelee(weapon);
        } else if (mode == 0x10) {
            void* vehicle = ext::FindPlayerVehicle(-1, false);
            if (!vehicle) {
                drawCrossHair = false;
                drawThirdPerson = false;
                goto targetedCheck;
            }
            vehicle = ext::FindPlayerVehicle(-1, false);
            if (At<uint16>(vehicle, 0x32) == 0x208) { // 520
                drawThirdPerson = false;
                drawCrossHair = true;
                goto targetedCheck;
            }
            vehicle = ext::FindPlayerVehicle(-1, false);
            drawCrossHair = false;
            drawThirdPerson = false;
            if (At<uint16>(vehicle, 0x32) == 0x1A9) { // 425
                drawCrossHair = true;
                goto targetedCheck;
            }
        }
    }
    if (mode <= 0x34 && modeIn(0x10058000000000ull)) // 39,40,42,52
        drawThirdPerson = true;

targetedCheck:
    if (!At<void*>(ped, 0x8E0)) {
        void* pedFlagObj = At<void*>(ped, 0x540);
        if (At<uint8>(pedFlagObj, 0x48) & 0x8) {
            void* intelligence = At<void*>(ped, 0x538);
            void* task = ext::PedIntelligenceGetTaskUseGun(
                intelligence);
            bool taskBusy = false;
            if (task) {
                task = ext::PedIntelligenceGetTaskUseGun(
                    intelligence);
                taskBusy = At<uint8>(task, 0x16) != 0;
            }
            if (!taskBusy && mode >= 0x35 && mode <= 0x41 &&
                ((1u << (mode - 0x35)) & 0x1005u) && // 53,55,65
                (At<int32>(ped, 0x54C) | 2) != 0x3B &&
                ((weaponType >= 0x25 && weaponType <= 0x27) ||
                 (weaponType >= 0x16 && weaponType <= 0x21))) {
                drawThirdPerson =
                    mode != 0x35 ||
                    At<uint8>(ext::TheCameraRaw, 0x5E) == 0;
                if (drawCrossHair)
                    goto draw;
                goto scriptCheck;
            }
        }
    }
    if (drawCrossHair)
        goto draw;
scriptCheck:
    if (!drawThirdPerson && ext::bDrawCrossHairRaw == 0)
        return;

draw:
    RenderState(9, 2);
    RenderState(8, 0);
    float width = ScreenWf();
    float height = ScreenHf();
    if (drawThirdPerson && mode >= 0x35 && mode <= 0x41 &&
        ((1u << (mode - 0x35)) & 0x1005u)) {
        float cx = ext::m_f3rdPersonCHairMultXRaw * width;
        float cy = ext::m_f3rdPersonCHairMultYRaw * height;
        float radius = ext::PlayerPedGetWeaponRadius(ped);
        if (radius == 0.2f)
            CSprite2d::DrawRect(
                CRect(cx - 1.0f, cy + 1.0f, cx + 1.0f, cy - 1.0f),
                Colour(255, 255, 255, 255));
        float size = radius * (height / 448.0f * 64.0f);
        float half = size * 0.5f;
        // Four quadrant rects of Sprites[1]; left>right in the
        // original corner order (quirk, TERAMATI).
        Sprites[1].Draw(CRect(cx - half, cy, cx, cy - half),
                        Colour(255, 255, 255, 255));
        Sprites[1].Draw(CRect(cx + half, cy, cx, cy - half),
                        Colour(255, 255, 255, 255));
        Sprites[1].Draw(CRect(cx - half, cy, cx, cy + half),
                        Colour(255, 255, 255, 255));
        Sprites[1].Draw(CRect(cx + half, cy, cx, cy + half),
                        Colour(255, 255, 255, 255));
        goto restore;
    }
    {
        float cx = width * 0.5f;
        float cy = height * 0.5f;
        if (ext::bDrawCrossHairRaw != 2 && mode <= 0x2D &&
            modeIn(0x260400000000ull)) { // 34,41,42,45
            float size = height / 448.0f * 64.0f;
            float half = size * 0.5f;
            Sprites[1].Draw(CRect(cx - half, cy, cx, cy - half),
                            Colour(255, 255, 255, 255));
            Sprites[1].Draw(CRect(cx + half, cy, cx, cy - half),
                            Colour(255, 255, 255, 255));
            Sprites[1].Draw(CRect(cx - half, cy, cx, cy + half),
                            Colour(255, 255, 255, 255));
            Sprites[1].Draw(CRect(cx + half, cy, cx, cy + half),
                            Colour(255, 255, 255, 255));
            goto restore;
        }
        // Sniper/camera scope (also the fall-through for other
        // modes when bDrawCrossHair == 2).
        RenderState(9, 2);
        int32 minDim = ScreenW() > ScreenH() ? ScreenH()
                                             : ScreenW();
        float scopeSize = static_cast<float>(minDim);
        int32 scriptCrossHair = ext::bDrawCrossHairRaw;
        float xOffset = 0.0f;
        float yOffset = 0.0f;
        void* texture;
        if (scriptCrossHair != 2 && weaponType != 0x2B &&
            weaponType != 0x22) {
            if (!(mode <= 0x34 &&
                  modeIn(0x118010001010100ull))) // 8,16,24,40,51,52
                goto restore;
            scopeSize *= 0.04f;
            xOffset = width / 640.0f * 20.0f;
            yOffset = height / 448.0f * 20.0f;
            texture = Sprites[2].mpTexture;
            if (!texture)
                goto restore;
        } else {
            void* info = ext::WeaponInfoGetWeaponInfo(weaponType,
                                                      1);
            if (At<int32>(info, 0xC) <= 0 &&
                ext::bDrawCrossHairRaw != 2)
                goto restore;
            bool camera = weaponType == 0x2B ||
                          scriptCrossHair == 2;
            scopeSize *= camera ? 0.275f : 0.4f;
            ext::TextureDatabaseRegister(
                ext::TextureDatabaseGetDatabase("gta3"));
            // Texture choice re-reads bDrawCrossHair (quirk).
            bool cameraName = weaponType == 0x2B ||
                              ext::bDrawCrossHairRaw == 2;
            texture = ext::RwTextureRead(
                cameraName ? "cameraCrosshair" : "SNIPERcrosshair",
                "");
            if (!texture)
                goto restore;
        }
        if (mode == 7) {
            float top = cy - scopeSize;
            float bottom = cy + scopeSize;
            CSprite2d::DrawRect(
                CRect(0.0f, top + 1.0f, width, 0.0f),
                Colour(0, 0, 0, 255));
            CSprite2d::DrawRect(
                CRect(0.0f, height, width, bottom - 1.0f),
                Colour(0, 0, 0, 255));
            CSprite2d::DrawRect(
                CRect(0.0f, bottom, cx - scopeSize + 1.0f, top),
                Colour(0, 0, 0, 255));
            CSprite2d::DrawRect(
                CRect(cx + scopeSize - 1.0f, bottom, width, top),
                Colour(0, 0, 0, 255));
        }
        RenderState(6, 0);
        RenderState(2, 3);
        ext::RwRenderStateSet(1, At<void*>(texture, 0));
        float half = scopeSize * 0.5f;
        float left = cx - half - xOffset;
        float top = cy - half - yOffset;
        float right = cx + half + xOffset;
        float bottom = cy + half + yOffset;
        auto quad = [&](float x, float y, uint8 flipX,
                        uint8 flipY) {
            ext::SpriteRenderOneXLUSprite(
                x, y, 10.0f, half, half, 255, 255, 255, 255,
                0.01f, 255, flipX, flipY, 0.0125f, 0.0f);
        };
        quad(left, top, 0, 0);
        quad(right, top, 1, 0);
        quad(left, bottom, 0, 1);
        quad(right, bottom, 1, 1);
        RenderState(8, 0);
    }
restore:
    RenderState(10, 5);
    RenderState(11, 6);
    RenderState(8, 1);
}

// 0x51CFCC. Tail-calls IsReleased and discards the result.
void CHud::DrawVitalStats() {
    if (CameraFlag43())
        return;
    ext::TouchIsReleased(0xB7, nullptr, 2);
}

// 0x51CFF0. Radar widget is m_pWidgets[161] (0x508/8); its
// rect floats are at +0x2C..+0x38, alpha byte at +0x58, hold
// effect pointer at +0x98 (offsets TERAMATI).
void CHud::DrawRadar() {
    if (static_cast<uint32>(ext::ms_exitEnterStateRaw - 1) < 2)
        return;
    if (m_ItemToFlash == 8 &&
        ext::m_snTimeInMillisecondsRaw % 350 < 151)
        return;
    RenderState(9, 2);
    RenderState(7, 1);
    ext::RadarDrawMap();
    void* vehicle = ext::FindPlayerVehicle(-1, false);
    void* widget = ext::m_pWidgetsRaw[161];
    if (widget) {
        float x1 = At<float>(widget, 0x2C);
        float y1 = At<float>(widget, 0x30);
        float x2 = At<float>(widget, 0x34);
        float y2 = At<float>(widget, 0x38);
        float cx = (x1 + x2) * 0.5f;
        float cy = (y1 + y2) * 0.5f;
        float halfW = std::fabs(x2 - x1) * 0.5f;
        float halfH = std::fabs(y1 - y2) * 0.5f;
        uint8 alpha =
            At<uint8>(ext::FrontEndMenuManagerRaw, 0x199) == 5
                ? 255
                : At<uint8>(widget, 0x58);
        bool altitude = false;
        if (vehicle) {
            int32 vehicleType = At<int32>(vehicle, 0x738);
            if (vehicleType == 4 &&
                At<uint16>(vehicle, 0x32) != 0x21B) { // 539
                // Plane heading ring, Sprites[4].
                void* matrix = At<void*>(vehicle, 0x18);
                float angle = -0.7853981852531433f -
                              std::atan2(-At<float>(matrix, 0x8),
                                         At<float>(matrix, 0x28));
                float rx = halfW * 1.6f;
                float ry = halfH * 1.6f;
                float px[4], py[4];
                float steps[4] = {0.0f, 1.5707963705062866f,
                                  3.1415927410125732f,
                                  4.71238899230957f};
                for (int32 i = 0; i < 4; i++) {
                    px[i] = cx + rx * std::sin(angle + steps[i]);
                    py[i] = cy + ry * std::cos(angle + steps[i]);
                }
                // Corner order 1,0,2,3 (TERAMATI).
                Sprites[4].Draw(px[1], py[1], px[0], py[0],
                                px[2], py[2], px[3], py[3],
                                Colour(255, 255, 255, alpha));
            }
            vehicleType = At<int32>(vehicle, 0x738);
            if (vehicleType == 4 || vehicleType == 3)
                altitude = At<uint16>(vehicle, 0x32) != 0x21B;
        }
        if (!altitude) {
            void* ped = ext::FindPlayerPed(-1);
            if (ext::PedIntelligenceGetUsingParachute(
                    At<void*>(ped, 0x538))) {
                if (!vehicle)
                    vehicle = ped;
                altitude = true;
            }
        }
        if (altitude) {
            void* matrix = At<void*>(vehicle, 0x18);
            char* pos = matrix
                            ? static_cast<char*>(matrix) + 0x30
                            : static_cast<char*>(vehicle) + 0x8;
            float z = At<float>(pos, 0x8);
            float divisor = z > 200.0f ? 950.0f : 200.0f;
            RenderState(1, 0);
            float barLeft = cx + halfW * 1.25f;
            float barRight = cx + halfW * 1.35f;
            float barTop = cy - halfH * 0.75f;
            float barBottom = cy + halfH * 0.75f;
            float fillY =
                barBottom - 1.5f * (halfH * (z / divisor));
            CSprite2d::DrawRect(
                CRect(barLeft - 2.0f, barBottom + 2.0f,
                      barRight + 2.0f, barTop - 2.0f),
                Colour(0, 0, 0, alpha));
            CSprite2d::DrawRect(
                CRect(barLeft, fillY, barRight, barTop),
                Colour(0x60, 0x60, 0x60, alpha));
            CSprite2d::DrawRect(
                CRect(barLeft, barBottom, barRight, fillY),
                Colour(0xF0, 0xF0, 0xF0, alpha));
            float markLeft = cx + halfW * 1.2f;
            float markRight = cx + halfW * 1.4f;
            float markY = fillY + static_cast<float>(
                                      static_cast<int32>(
                                          halfH * 0.05f));
            CSprite2d::DrawRect(
                CRect(markLeft, markY, markRight, fillY),
                Colour(0, 0, 0, alpha));
            CSprite2d::DrawRect(
                CRect(markLeft + 1.0f, markY - 1.0f,
                      markRight - 1.0f, fillY + 1.0f),
                Colour(255, 255, 255, alpha));
        }
        // Radar disc border, Sprites[3], quadrant order as in
        // DrawCrossHairs (left>right quirk).
        float rx = halfW * 1.02f;
        float ry = halfH * 1.02f;
        Sprites[3].Draw(CRect(cx - rx, cy, cx, cy - ry),
                        Colour(0, 0, 0, alpha));
        Sprites[3].Draw(CRect(cx + rx, cy, cx, cy - ry),
                        Colour(0, 0, 0, alpha));
        Sprites[3].Draw(CRect(cx - rx, cy, cx, cy + ry),
                        Colour(0, 0, 0, alpha));
        Sprites[3].Draw(CRect(cx + rx, cy, cx, cy + ry),
                        Colour(0, 0, 0, alpha));
        void* hold = At<void*>(widget, 0x98);
        if (hold)
            ext::HoldEffectDraw(hold);
    }
    ext::RadarDrawBlips(-1.0f);
}

// 0x51D568. Zone state machine (states in Hud.h). Quirk: a
// pending m_Message or big-message slot 1/2 forces the zone
// into FADEOUT and suppresses the draw.
void CHud::DrawAreaName() {
    if (!m_pZoneName)
        return;
    int32 state;
    if (m_pZoneName != m_pLastZoneName) {
        state = m_ZoneState;
        switch (state) {
        case ZONE_OFF:
            if ((ext::bPlayerIsOffTheMapRaw ||
                 !ext::bDisplayHudRaw) &&
                static_cast<uint32>(ext::ms_exitEnterStateRaw -
                                    1) > 1) {
                state = ZONE_OFF;
                break;
            }
            m_ZoneState = ZONE_FADEIN;
            m_ZoneNameTimer = 0;
            m_ZoneFadeTimer = 0;
            m_ZoneToPrint = m_pZoneName;
            if (static_cast<uint32>(m_VehicleState - 1) <= 1)
                m_VehicleState = ZONE_FADEOUT;
            state = ZONE_FADEIN;
            break;
        case ZONE_ON:
        case ZONE_FADEIN:
        case ZONE_FADEOUT:
            m_ZoneState = ZONE_FADEOUT_NEW_WAITING;
            m_ZoneNameTimer = 0;
            state = ZONE_FADEOUT_NEW_WAITING;
            break;
        case ZONE_FADEOUT_NEW_WAITING:
            m_ZoneNameTimer = 0;
            state = ZONE_FADEOUT_NEW_WAITING;
            break;
        default:
            break;
        }
        m_pLastZoneName = m_pZoneName;
    } else {
        state = m_ZoneState;
    }

    float alpha = 255.0f;
    switch (state) {
    case ZONE_OFF:
        return;
    case ZONE_ON:
        m_ZoneFadeTimer = 1000;
        if (m_ZoneNameTimer >= 3001) {
            m_ZoneState = ZONE_FADEOUT;
            m_ZoneFadeTimer = 1000;
        }
        break;
    case ZONE_FADEIN:
        if (!ext::CameraGetFading(ext::TheCameraRaw) &&
            ext::CameraGetScreenFadeStatus(ext::TheCameraRaw) !=
                2)
            m_ZoneFadeTimer += static_cast<int32>(DtMs());
        if (m_ZoneFadeTimer > 1000) {
            m_ZoneFadeTimer = 1000;
            m_ZoneState = ZONE_ON;
        }
        if (ext::CameraGetScreenFadeStatus(ext::TheCameraRaw) ==
            2) {
            m_ZoneState = ZONE_FADEOUT;
            m_ZoneFadeTimer = 1000;
        } else {
            alpha = m_ZoneFadeTimer / 1000.0f * 255.0f;
        }
        break;
    case ZONE_FADEOUT:
        if (!ext::CameraGetFading(ext::TheCameraRaw) &&
            ext::CameraGetScreenFadeStatus(ext::TheCameraRaw) !=
                2)
            m_ZoneFadeTimer -= static_cast<int32>(DtMs());
        if (m_ZoneFadeTimer < 0) {
            m_ZoneFadeTimer = 0;
            m_ZoneState = ZONE_OFF;
        }
        if (ext::CameraGetScreenFadeStatus(ext::TheCameraRaw) ==
            2) {
            m_ZoneFadeTimer = 1000;
        } else {
            alpha = m_ZoneFadeTimer / 1000.0f * 255.0f;
        }
        break;
    case ZONE_FADEOUT_NEW_WAITING:
        m_ZoneFadeTimer -= static_cast<int32>(DtMs());
        if (m_ZoneFadeTimer < 0) {
            m_ZoneFadeTimer = 0;
            m_ZoneState = ZONE_FADEIN;
            m_ZoneToPrint = m_pZoneName;
        }
        alpha = m_ZoneFadeTimer / 1000.0f * 255.0f;
        break;
    default:
        break;
    }

    if (m_Message[0] || BigMessageInUse[1] != 0.0f ||
        BigMessageInUse[2] != 0.0f) {
        m_ZoneState = ZONE_FADEOUT;
        return;
    }
    m_ZoneNameTimer += static_cast<int32>(DtMs());
    ext::FontSetProportional(1);
    ext::FontSetBackground(0, 0);
    ext::FontSetScale(ScreenHf() / 448.0f * 1.2f);
    ext::FontSetEdge(2);
    ext::FontSetOrientation(2);
    ext::FontSetRightJustifyWrap(ScreenWf() / 640.0f * 180.0f);
    uint8 alphaByte = AlphaByte(alpha);
    ext::FontSetDropColor(Colour(0, 0, 0, alphaByte));
    ext::FontSetFontStyle(0);
    void* zoneInfo = ext::m_pCurrZoneInfoRaw;
    if (ext::bGangWarsActiveRaw && zoneInfo &&
        At<uint8>(zoneInfo, 0xB) && At<uint8>(zoneInfo, 0xC) &&
        At<uint8>(zoneInfo, 0xD)) {
        ext::FontSetColor(Colour(At<uint8>(zoneInfo, 0xB),
                                 At<uint8>(zoneInfo, 0xC),
                                 At<uint8>(zoneInfo, 0xD),
                                 alphaByte));
    } else {
        ext::FontSetColor(HudColourRGB(3, alphaByte));
    }
    float width = ScreenWf();
    float height = ScreenHf();
    float x = std::fmin(width + width / -640.0f * 10.0f, width);
    float y = std::fmin(height + height / -448.0f * 30.0f,
                        height - ext::FontGetHeight(false));
    ext::FontPrintString(x, y, m_ZoneToPrint);
    ext::FontSetSlant(0.0f);
}

// 0x51DB48. Same state machine as DrawAreaName minus the
// camera-fade checks; a null name resets everything.
void CHud::DrawVehicleName() {
    if (!m_pVehicleName) {
        m_VehicleState = 0;
        m_VehicleNameTimer = 0;
        m_VehicleFadeTimer = 0;
        m_pLastVehicleName = nullptr;
        return;
    }
    int32 state;
    if (m_pVehicleName != m_pLastVehicleName) {
        state = m_VehicleState;
        if (static_cast<uint32>(state - 1) < 5) {
            m_VehicleState = ZONE_FADEOUT_NEW_WAITING;
            m_VehicleNameTimer = 0;
            state = ZONE_FADEOUT_NEW_WAITING;
        } else if (state == ZONE_OFF) {
            m_VehicleState = ZONE_FADEIN;
            m_VehicleNameTimer = 0;
            m_VehicleFadeTimer = 0;
            m_pVehicleNameToPrint = m_pVehicleName;
            if (static_cast<uint32>(m_ZoneState - 1) <= 1)
                m_ZoneState = ZONE_FADEOUT;
            state = ZONE_FADEIN;
        }
        m_pLastVehicleName = m_pVehicleName;
    } else {
        state = m_VehicleState;
    }

    float alpha = 255.0f;
    switch (state) {
    case ZONE_OFF:
        return;
    case ZONE_ON:
        if (m_VehicleNameTimer >= 3001) {
            m_VehicleState = ZONE_FADEOUT;
            m_VehicleFadeTimer = 1000;
        }
        break;
    case ZONE_FADEIN:
        m_VehicleFadeTimer += static_cast<int32>(DtMs());
        if (m_VehicleFadeTimer > 1000) {
            m_VehicleFadeTimer = 1000;
            m_VehicleState = ZONE_ON;
        }
        alpha = m_VehicleFadeTimer / 1000.0f * 255.0f;
        break;
    case ZONE_FADEOUT:
        m_VehicleFadeTimer -= static_cast<int32>(DtMs());
        if (m_VehicleFadeTimer < 0) {
            m_VehicleFadeTimer = 0;
            m_VehicleState = ZONE_OFF;
        }
        alpha = m_VehicleFadeTimer / 1000.0f * 255.0f;
        break;
    case ZONE_FADEOUT_NEW_WAITING:
        m_VehicleFadeTimer -= static_cast<int32>(DtMs());
        if (m_VehicleFadeTimer < 0) {
            m_VehicleFadeTimer = 0;
            m_VehicleNameTimer = 0;
            m_VehicleState = ZONE_FADEIN;
            m_pVehicleNameToPrint = m_pVehicleName;
        }
        alpha = m_VehicleFadeTimer / 1000.0f * 255.0f;
        break;
    default:
        break;
    }

    if (m_Message[0])
        return;
    m_VehicleNameTimer += static_cast<int32>(DtMs());
    ext::FontSetProportional(1);
    ext::FontSetBackground(0, 0);
    ext::FontSetScale(ScreenHf() / 448.0f * 0.9f);
    ext::FontSetOrientation(2);
    ext::FontSetRightJustifyWrap(0.0f);
    ext::FontSetFontStyle(2);
    ext::FontSetEdge(1);
    uint8 alphaByte = AlphaByte(alpha);
    ext::FontSetColor(HudColourRGB(1, alphaByte));
    ext::FontSetDropColor(Colour(0, 0, 0, alphaByte));
    if (ext::bDisplayHudRaw) {
        float width = ScreenWf();
        float height = ScreenHf();
        float x = std::fmin(width + width / -640.0f * 10.0f,
                            width);
        float y = std::fmin(height + height / -448.0f * 20.0f,
                            height - ext::FontGetHeight(false));
        ext::FontPrintString(x, y, m_pVehicleNameToPrint);
    }
    ext::FontSetSlant(0.0f);
}

// 0x51DF8C. OnscnTimer byte +0x150 gates the widget poll.
void CHud::DrawMissionTimers() {
    if (!At<uint8>(ext::OnscnTimerRaw, 0x150))
        return;
    if (m_BigMessage[4][0] && !bScriptForceDisplayWithCounters)
        return;
    if (ext::MessageIDStringRaw[0])
        return;
    ext::TouchIsReleased(0xB0, nullptr, 2);
}

// 0x51DFF0
void CHud::DrawHelpText() {
    if (ext::ms_runningRaw || ext::MessageIDStringRaw[0])
        return;
    void* widget = ext::m_pWidgetsRaw[162];
    if (widget)
        ext::WidgetHelpTextProcess(widget);
}

// 0x51E02C. IntroTextLines: 96 entries, stride 0x44. Field
// offsets from the entry base (TERAMATI): +0x04 scale, +0x08
// colour word, +0x0C justify, +0x0D centre, +0x0E background,
// +0x10 wrapx, +0x14 centreSize, +0x18 background colour,
// +0x1C proportional, +0x1D drop colour (unaligned), +0x21
// drop shadow, +0x22 edge, +0x23 beforeFade, +0x24 right
// justify, +0x28 font style (int32), +0x2C x, +0x30 y,
// +0x34 text key, +0x3C/+0x40 numbers.
void CHud::DrawScriptText(uint8 beforeFade) {
    ext::ScriptsDrawScriptSpritesAndRectangles(beforeFade);
    for (int32 i = 0; i < 96; i++) {
        char* line = ext::IntroTextLinesRaw + i * 0x44;
        if (!At<char>(line, 0x34))
            continue;
        if (At<uint8>(line, 0x23) != beforeFade)
            continue;
        ext::FontSetScale(At<float>(line, 0x4) *
                          (ScreenHf() / 448.0f) * 0.5f);
        CRGBA colour;
        uint32 colourWord = At<uint32>(line, 0x8);
        std::memcpy(static_cast<void*>(&colour), &colourWord,
                    sizeof(colour));
        ext::FontSetColor(colour);
        ext::FontSetJustify(At<uint8>(line, 0xC));
        ext::FontSetOrientation(At<uint8>(line, 0x24)   ? 2
                                : At<uint8>(line, 0xD) ? 0
                                                       : 1);
        ext::FontSetWrapx(At<float>(line, 0x10) *
                          (ScreenWf() / 640.0f));
        ext::FontSetCentreSize(At<float>(line, 0x14) *
                               (ScreenWf() / 640.0f));
        ext::FontSetBackground(At<uint8>(line, 0xE), 0);
        uint32 bgWord = At<uint32>(line, 0x18);
        std::memcpy(static_cast<void*>(&colour), &bgWord,
                    sizeof(colour));
        ext::FontSetBackgroundColor(colour);
        ext::FontSetProportional(At<uint8>(line, 0x1C));
        uint32 dropWord;
        std::memcpy(&dropWord, line + 0x1D, sizeof(dropWord));
        std::memcpy(static_cast<void*>(&colour), &dropWord,
                    sizeof(colour));
        ext::FontSetDropColor(colour);
        if (At<uint8>(line, 0x22))
            ext::FontSetEdge(
                static_cast<int8>(At<uint8>(line, 0x22)));
        else
            ext::FontSetDropShadowPosition(
                static_cast<int8>(At<uint8>(line, 0x21)));
        ext::FontSetFontStyle(
            static_cast<uint8>(At<int32>(line, 0x28)));
        uint16 buffer[400];
        ext::MessagesInsertNumberInString(
            ext::TextGet(ext::TheTextRaw, line + 0x34),
            At<int32>(line, 0x3C), At<int32>(line, 0x40), -1, -1,
            -1, -1, buffer);
        float width = ScreenWf();
        float height = ScreenHf();
        float x = width - (640.0f - At<float>(line, 0x2C)) *
                              (width / 640.0f);
        float y = height - (448.0f - At<float>(line, 0x30)) *
                               (height / 448.0f);
        ext::FontPrintString(x, y, buffer);
        ext::FontSetEdge(0);
    }
}

// 0x51E21C. Quirks: leaving a cutscene clears m_Message[0]
// but the (now empty) message is still drawn that frame; the
// non-formatted path sets scale twice (1.22 then 1.0 factor).
void CHud::DrawSubtitles() {
    static uint8 AreWeInCutScene; // 0xC20E6C
    if (!m_Message[0])
        return;
    if (m_BigMessage[1][0] && !ext::GameLogicIsCoopGameGoingOn())
        return;
    if (m_VehicleState)
        m_VehicleState = ZONE_FADEOUT;
    if (m_ZoneState)
        m_ZoneState = ZONE_FADEOUT;
    ext::FontSetBackground(0, 0);
    ext::FontSetBackgroundColor(Colour(0, 0, 0, 128));
    ext::FontSetOrientation(0);
    ext::FontSetProportional(1);
    ext::FontSetDropShadowPosition(0);
    ext::FontSetFontStyle(1);
    ext::FontSetColor(Colour(225, 225, 225, 255));
    ext::FontSetDropShadowPosition(2);
    ext::FontSetDropColor(Colour(0, 0, 0, 255));
    ext::FontSetEdge(1);

    float width = ScreenWf();
    float height = ScreenHf();
    if (CameraFlag43()) {
        AreWeInCutScene = 1;
        if (!At<int32>(ext::MobileSettingsRaw, 0x3D0)) {
            ext::FontSetDropShadowPosition(0);
            return;
        }
        ext::FontSetCentreSize(
            width - std::fmax(width / 640.0f * 40.0f, 0.0f));
        float scaleFactor = ext::OS_SystemForm() == 1 ? 1.02f
                                                      : 0.85f;
        ext::FontSetScale(scaleFactor * (height / 448.0f));
        float y = height - std::fmax(
                               ext::CameraGetCutsceneBarHeight(
                                   ext::TheCameraRaw),
                               0.0f);
        float barHeight =
            ext::CameraGetCutsceneBarHeight(ext::TheCameraRaw);
        float fontHeight = ext::FontGetHeight(false);
        int16 lines =
            ext::FontGetNumberLines(width * 0.5f, y, m_Message);
        if (barHeight > fontHeight * lines) {
            ext::FontPrintString(width * 0.5f, y, m_Message);
        } else {
            fontHeight = ext::FontGetHeight(false);
            lines = ext::FontGetNumberLines(width * 0.5f, y,
                                            m_Message);
            ext::FontPrintString(
                width * 0.5f,
                y + fontHeight * lines * -1.1f, m_Message);
        }
        ext::FontSetDropShadowPosition(0);
        return;
    }

    if (AreWeInCutScene == 1)
        m_Message[0] = 0;
    AreWeInCutScene = 0;
    ext::FontSetScale(height / 448.0f * 1.22f);
    if (ext::bUseMessageFormattingRaw) {
        ext::FontSetCentreSize(width / 640.0f *
                               ext::MessageWidthRaw);
        float x = width / 640.0f * ext::MessageCentreRaw;
        float y = height + height / 448.0f * -105.0f +
                  height / 448.0f * -2.0f;
        ext::FontPrintString(x, y, m_Message);
    } else {
        ext::FontSetCentreSize(width + width / -640.0f * 280.0f);
        // Widgets 180 and 156 shrink the centre size when
        // enabled (indices TERAMATI from 0x5A0/8, 0x4E0/8).
        const int32 widgetIndices[2] = {180, 156};
        for (int32 index : widgetIndices) {
            void* widget = ext::m_pWidgetsRaw[index];
            if (widget && ext::WidgetGetEnabled(widget)) {
                float widgetWidth =
                    std::fabs(At<float>(widget, 0x34) -
                              At<float>(widget, 0x2C));
                ext::FontSetCentreSize(width -
                                       widgetWidth * 2.5f);
            }
        }
        ext::FontSetScale(height / 448.0f);
        float fontHeight = ext::FontGetHeight(false);
        int16 lines = ext::FontGetNumberLines(
            static_cast<float>(ScreenW() / 2), 0.0f, m_Message);
        float y = static_cast<float>(
                      ScreenH() -
                      static_cast<int32>(fontHeight * lines)) +
                  height / 448.0f * -25.0f;
        ext::FontPrintString(width * 0.5f, y, m_Message);
    }
    ext::FontSetDropShadowPosition(0);
}

// 0x51E6C0, big-message slot 0. BigMessageX[0] animates but
// the print x is always screen centre (quirk). The first
// frame only initialises state and picks complete_y_position.
void CHud::DrawSuccessFailedMessage() {
    static float complete_y_position = // 0xC20E70
        ScreenH() / 2 + ScreenHf() / -448.0f * 10.0f;
    if (!m_BigMessage[0][0]) {
        BigMessageInUse[0] = 0.0f;
        return;
    }
    if (BigMessageInUse[0] == 0.0f) {
        BigMessageX[0] = -60.0f;
        BigMessageInUse[0] = 1.0f;
        BigMessageAlpha[0] = 0.0f;
        float height = ScreenHf();
        if (m_BigMessage[3][0] || m_BigMessage[5][0]) {
            complete_y_position =
                ScreenH() / 2 + height / -448.0f * -10.0f +
                height / -448.0f * 25.0f;
        } else if (m_BigMessage[1][0] ||
                   ext::FontGetNumberLines(
                       ScreenW() / 2,
                       ScreenH() / 2 + height / -448.0f * 10.0f,
                       m_BigMessage[0]) < 2) {
            complete_y_position =
                ScreenH() / 2 + height / -448.0f * 10.0f;
        } else {
            complete_y_position =
                ScreenH() / 2 + height / -448.0f * -10.0f +
                height / -448.0f * -15.0f;
        }
        return;
    }
    ext::FontSetBackground(0, 0);
    ext::FontSetScale(static_cast<float>(
        static_cast<double>(ScreenHf() / 448.0f) * 1.8));
    ext::FontSetProportional(1);
    ext::FontSetJustify(0);
    ext::FontSetOrientation(0);
    ext::FontSetCentreSize(ScreenWf() / 640.0f * 590.0f);
    ext::FontSetFontStyle(3);
    ext::FontSetEdge(2);
    ext::FontSetDropColor(
        Colour(0, 0, 0, AlphaByte(BigMessageAlpha[0])));
    ext::FontSetColor(
        HudColourRGB(7, AlphaByte(BigMessageAlpha[0])));
    if (BigMessageX[0] < ScreenW() - 20) {
        float delta = DtMsF() * 0.3f;
        BigMessageX[0] += delta;
        BigMessageAlpha[0] += delta;
        if (BigMessageAlpha[0] > 255.0f)
            BigMessageAlpha[0] = 255.0f;
    } else {
        BigMessageInUse[0] += ext::ms_fTimeStepRaw;
        if (BigMessageInUse[0] < 120.0f) {
            if (BigMessageAlpha[0] <= 0.0f) {
                BigMessageAlpha[0] = 0.0f;
                m_BigMessage[0][0] = 0;
            }
        } else {
            BigMessageInUse[0] = 120.0f;
            BigMessageAlpha[0] += DtMsF() * -0.3f;
            if (BigMessageAlpha[0] <= 0.0f) {
                BigMessageAlpha[0] = 0.0f;
                m_BigMessage[0][0] = 0;
            }
        }
    }
    ext::FontPrintString(ScreenW() / 2, complete_y_position,
                         m_BigMessage[0]);
}

// 0x51EAD8, big-message slot 2. No CentreSize is set (quirk:
// whatever the previous draw left in place is used).
void CHud::DrawBustedWastedMessage() {
    static float wasted_y_position = // 0xC20E80
        ScreenH() / 2 + ScreenHf() / -448.0f * 30.0f;
    if (!m_BigMessage[2][0]) {
        BigMessageInUse[2] = 0.0f;
        return;
    }
    if (BigMessageInUse[2] == 0.0f) {
        BigMessageInUse[2] = 1.0f;
        BigMessageAlpha[2] = 0.0f;
        if (m_VehicleState)
            m_VehicleState = 0;
        if (m_ZoneState)
            m_ZoneState = 0;
        wasted_y_position =
            ScreenH() / 2 + ScreenHf() / -448.0f * 30.0f;
        return;
    }
    BigMessageAlpha[2] =
        std::fmin(BigMessageAlpha[2] + DtMsF() * 0.4f, 255.0f);
    ext::FontSetBackground(0, 0);
    ext::FontSetScale(ScreenHf() / 448.0f * 2.1f);
    ext::FontSetProportional(1);
    ext::FontSetJustify(0);
    ext::FontSetOrientation(0);
    ext::FontSetFontStyle(0);
    ext::FontSetEdge(3);
    ext::FontSetDropColor(
        Colour(0, 0, 0, AlphaByte(BigMessageAlpha[2])));
    ext::FontSetColor(
        HudColourRGB(5, AlphaByte(BigMessageAlpha[2])));
    ext::FontPrintStringFromBottom(ScreenW() / 2,
                                   wasted_y_position,
                                   m_BigMessage[2]);
}

// 0x51ED38. Slots 4/6/7/3/5 with independent font setups;
// slot 5 is the sliding OddJob2 message (its XOffset animates
// state but the print x stays centred, quirk, and Justify is
// not set in that block).
void CHud::DrawOddJobMessage(uint8 beforeFade) {
    if (ext::bDrawOddJobTitleBeforeFadeRaw == beforeFade &&
        !m_BigMessage[1][0] && m_BigMessage[4][0]) {
        ext::FontSetBackground(0, 0);
        ext::FontSetJustify(0);
        ext::FontSetScale(ScreenHf() / 448.0f * 1.35f);
        ext::FontSetOrientation(0);
        ext::FontSetProportional(1);
        ext::FontSetCentreSize(ScreenWf() / 640.0f * 350.0f);
        ext::FontSetFontStyle(2);
        ext::FontSetEdge(2);
        ext::FontSetDropColor(Colour(0, 0, 0, 255));
        ext::FontSetColor(HudColourRGBA(7));
        ext::FontPrintStringFromBottom(
            ScreenW() / 2, ScreenHf() / 448.0f * 140.0f,
            m_BigMessage[4]);
    }
    if (!beforeFade)
        return;
    if (m_BigMessage[6][0]) {
        ext::FontSetBackground(0, 0);
        ext::FontSetJustify(0);
        ext::FontSetScale(ScreenHf() / 448.0f * 1.8f);
        ext::FontSetOrientation(0);
        ext::FontSetProportional(1);
        ext::FontSetCentreSize(ScreenWf() / 640.0f * 500.0f);
        ext::FontSetFontStyle(3);
        ext::FontSetEdge(2);
        ext::FontSetDropColor(Colour(0, 0, 0, 255));
        ext::FontSetColor(HudColourRGBA(3));
        ext::FontPrintString(ScreenW() / 2,
                             ScreenHf() / 448.0f * 60.0f,
                             m_BigMessage[6]);
    }
    if (m_BigMessage[7][0]) {
        ext::FontSetBackground(0, 0);
        ext::FontSetJustify(1);
        ext::FontSetScale(ScreenHf() / 448.0f * 1.8f);
        ext::FontSetOrientation(0);
        ext::FontSetProportional(1);
        ext::FontSetCentreSize(ScreenWf() / 640.0f * 500.0f);
        ext::FontSetFontStyle(3);
        ext::FontSetEdge(0);
        ext::FontSetDropColor(Colour(0, 0, 0, 255));
        ext::FontSetColor(HudColourRGBA(3));
        ext::FontPrintString(
            ScreenW() / 2,
            std::fmax(ScreenHf() * 0.025f, 0.0f),
            m_BigMessage[7]);
    }
    if (m_BigMessage[3][0]) {
        ext::FontSetBackground(0, 0);
        ext::FontSetJustify(0);
        ext::FontSetScale(ScreenHf() / 448.0f * 1.35f);
        ext::FontSetOrientation(0);
        ext::FontSetProportional(1);
        ext::FontSetCentreSize(ScreenWf() / 640.0f * 500.0f);
        ext::FontSetFontStyle(2);
        ext::FontSetEdge(2);
        ext::FontSetDropColor(Colour(0, 0, 0, 255));
        ext::FontSetColor(HudColourRGBA(7));
        ext::FontPrintString(ScreenW() / 2,
                             ScreenHf() / 448.0f * 155.0f,
                             m_BigMessage[3]);
    }
    if (OddJob2OffTimer > 0.0f)
        OddJob2OffTimer -= DtMsF();
    if (!m_BigMessage[5][0] || OddJob2OffTimer > 0.0f)
        return;
    switch (OddJob2On) {
    case 0:
        OddJob2On = 1;
        OddJob2XOffset = 380.0f;
        break;
    case 1:
        if (OddJob2XOffset > 2.0f) {
            OddJob2XOffset -=
                std::fmin(OddJob2XOffset / 6.0f, 40.0f);
        } else {
            OddJob2On = 2;
            OddJob2Timer = 0;
        }
        break;
    case 2:
        OddJob2Timer = static_cast<uint16>(OddJob2Timer +
                                           DtMs());
        if (OddJob2Timer >= 1501)
            OddJob2On = 3;
        break;
    case 3:
        OddJob2XOffset -= std::fmax(OddJob2XOffset / 5.0f,
                                    30.0f);
        if (OddJob2XOffset < -380.0f) {
            OddJob2On = 0;
            OddJob2OffTimer = 5000.0f;
        }
        break;
    default:
        break;
    }
    if (m_BigMessage[1][0])
        return;
    ext::FontSetBackground(0, 0);
    ext::FontSetScale(ScreenHf() / 448.0f * 1.35f);
    ext::FontSetOrientation(0);
    ext::FontSetProportional(1);
    ext::FontSetCentreSize(ScreenWf() / 640.0f * 500.0f);
    ext::FontSetFontStyle(2);
    ext::FontSetEdge(2);
    ext::FontSetDropColor(Colour(0, 0, 0, 255));
    ext::FontSetColor(HudColourRGBA(5));
    ext::FontPrintString(ScreenW() / 2,
                         ScreenHf() / 448.0f * 217.0f,
                         m_BigMessage[5]);
}

// 0x51F438, big-message slot 1. Alpha fade-out subtracts the
// full DtMs (not DtMs*0.3 like slot 0, quirk).
void CHud::DrawMissionTitle() {
    if (!m_BigMessage[1][0]) {
        BigMessageInUse[1] = 0.0f;
        return;
    }
    if (BigMessageInUse[1] == 0.0f) {
        BigMessageX[1] = -60.0f;
        BigMessageInUse[1] = 1.0f;
        m_ZoneState = 0;
        m_ZoneFadeTimer = 0;
        void* widget = ext::m_pWidgetsRaw[162];
        if (widget)
            ext::WidgetHelpTextClearQueue(widget, false);
        return;
    }
    ext::FontSetBackground(0, 0);
    ext::FontSetProportional(1);
    ext::FontSetRightJustifyWrap(0.0f);
    ext::FontSetOrientation(2);
    ext::FontSetFontStyle(3);
    ext::FontSetScale(ScreenHf() / 448.0f * 1.3f);
    if (BigMessageX[1] < ScreenW() - 20) {
        BigMessageX[1] += DtMsF() * 0.3f;
        BigMessageAlpha[1] = 255.0f;
    } else {
        BigMessageInUse[1] += ext::ms_fTimeStepRaw;
        if (BigMessageInUse[1] < 120.0f) {
            if (BigMessageAlpha[1] <= 0.0f) {
                m_BigMessage[1][0] = 0;
                BigMessageInUse[1] = 0.0f;
                BigMessageAlpha[1] = 0.0f;
            }
        } else {
            BigMessageInUse[1] = 120.0f;
            BigMessageAlpha[1] -= DtMsF();
            if (BigMessageAlpha[1] <= 0.0f) {
                m_BigMessage[1][0] = 0;
                BigMessageInUse[1] = 0.0f;
                BigMessageAlpha[1] = 0.0f;
            }
        }
    }
    ext::FontSetEdge(2);
    ext::FontSetDropColor(
        Colour(0, 0, 0, AlphaByte(BigMessageAlpha[1])));
    ext::FontSetColor(
        HudColourRGB(7, AlphaByte(BigMessageAlpha[1])));
    float width = ScreenWf();
    float height = ScreenHf();
    float x = std::fmin(width + width / -640.0f * 20.0f, width);
    float y = height + height / -448.0f * 115.0f;
    ext::FontPrintStringFromBottom(x, y, m_BigMessage[1]);
    ext::FontSetEdge(0);
}

// 0x51F6F0
void CHud::Draw() {
    static uint8 DisplayedHelperTextForTripSkip; // 0xC20E90
    if (ext::ms_bTakePhotoRaw ||
        At<int32>(ext::gMobileMenuRaw, 0x24) ||
        At<void*>(ext::gMobileMenuRaw, 0x30) ||
        ext::gbCineyCamProcessedOnFrameRaw ==
            ext::m_FrameCounterRaw)
        return;
    RenderState(9, 1);
    RenderState(12, 0);
    RenderState(14, 0);
    RenderState(10, 5);
    RenderState(11, 6);
    RenderState(12, 1);
    RenderState(9, 2);
    RenderState(2, 3);
    RenderState(1, 0);
    RenderState(7, 1);
    RenderState(0x1D, 5);
    RenderState(0x1E, 0);
    if (!CameraFlag43()) {
        DrawCrossHairs();
        if (!bScriptDontDisplayVehicleName)
            DrawVehicleName();
        if (!bDrawingVitalStats &&
            At<uint8>(ext::OnscnTimerRaw, 0x150) &&
            !(m_BigMessage[4][0] &&
              !bScriptForceDisplayWithCounters) &&
            !ext::MessageIDStringRaw[0])
            ext::TouchIsReleased(0xB0, nullptr, 2);
    }
    if (!bScriptDontDisplayRadar && !CameraFlag43()) {
        ext::PadGetDisplayScreenRecord(ext::PadGetPad(0));
        void* pad = ext::PadGetPad(0);
        bDrawingVitalStats = ext::PadGetDisplayVitalStats(
            pad, ext::FindPlayerPed(-1));
        if (bDrawingVitalStats && !CameraFlag43())
            ext::TouchIsReleased(0xB7, nullptr, 2);
        DrawRadar();
        if (ext::GameLogicSkipCanBeActivated()) {
            if (!DisplayedHelperTextForTripSkip)
                DisplayedHelperTextForTripSkip = 1;
        } else {
            DisplayedHelperTextForTripSkip = 0;
        }
    }
    if (m_Wants_To_Draw_3dMarkers && !CameraFlag43())
        ext::RadarDraw3dMarkers();
    if (ext::m_UserPauseRaw)
        return;
    ext::emu_GammaSet(1);
    if (!m_BigMessage[0][0]) {
        if (ext::num_menus_in_useRaw)
            ext::MenuSystemProcess(-99);
        DrawScriptText(1);
    }
    if (ext::bDrawSubtitlesBeforeFadeRaw)
        DrawSubtitles();
    DrawOddJobMessage(1);
    DrawSuccessFailedMessage();
    DrawBustedWastedMessage();
    ext::emu_GammaSet(0);
}

// 0x51F9B0. FindPlayerVehicle is called up to three times
// (quirk, preserved); the area name only draws on foot / in a
// plain car with no menu or cutscene processing active.
void CHud::DrawAfterFade() {
    RenderState(9, 1);
    RenderState(2, 3);
    RenderState(12, 0);
    if (ext::m_UserPauseRaw || ext::ms_bTakePhotoRaw)
        return;
    ext::emu_GammaSet(1);
    bool drawArea = false;
    void* vehicle = ext::FindPlayerVehicle(-1, false);
    if (vehicle) {
        vehicle = ext::FindPlayerVehicle(-1, false);
        if (At<int32>(vehicle, 0x738) != 4) {
            vehicle = ext::FindPlayerVehicle(-1, false);
            if (!At<void*>(ext::gMobileMenuRaw, 0x30) &&
                At<int32>(vehicle, 0x738) != 3 &&
                !ext::ms_cutsceneProcessingRaw &&
                !At<int32>(ext::gMobileMenuRaw, 0x24))
                drawArea = true;
        }
    } else if (!ext::ms_cutsceneProcessingRaw &&
               !At<int32>(ext::gMobileMenuRaw, 0x24) &&
               !At<void*>(ext::gMobileMenuRaw, 0x30)) {
        drawArea = true;
    }
    if (drawArea && !CameraFlag43() &&
        !bScriptDontDisplayAreaName && !m_VehicleState)
        DrawAreaName();
    if (!m_BigMessage[0][0])
        DrawScriptText(0);
    ext::emu_GammaSet(0);
    ext::PadGetPad(0);
    if (ext::NewMouseControllerStateRaw[1] &&
        ext::HIDGetInputType() != 2) {
        ext::PadGetPad(0);
        ext::TouchVisualizeAll(
            ext::NewMouseControllerStateRaw[0] != 0);
    }
    ext::TouchDrawAll(true);
    if (!ext::ms_runningRaw && !ext::MessageIDStringRaw[0]) {
        void* widget = ext::m_pWidgetsRaw[162];
        if (widget)
            ext::WidgetHelpTextProcess(widget);
    }
    void* button = ext::m_pWidgetsRaw[41]; // 0x148/8
    if (button)
        ext::WidgetButtonDraw(button);
    if (!ext::bDrawSubtitlesBeforeFadeRaw)
        DrawSubtitles();
    DrawMissionTitle();
    DrawOddJobMessage(0);
}

// 0x51FBBC. Returns the fade alpha 0..255 and
// advances the selected state/timer/fade triple. An out-of-
// range `which` still runs the state logic on uninitialised
// locals in the original (BELUM TERBUKTI values); here it is
// treated as state 5 / timer 0 / fade 0 and stores nothing.
float CHud::DrawFadeState(DRAW_FADE_STATE which, int forceOn) {
    int32* statePtr = nullptr;
    int32* timerPtr = nullptr;
    int32* fadePtr = nullptr;
    switch (which) {
    case DS_WANTED:
        statePtr = &m_WantedState;
        timerPtr = &m_WantedTimer;
        fadePtr = &m_WantedFadeTimer;
        break;
    case DS_ENERGY_LOST:
        statePtr = &m_EnergyLostState;
        timerPtr = &m_EnergyLostTimer;
        fadePtr = &m_EnergyLostFadeTimer;
        break;
    case DS_DISPLAY_SCORE:
        statePtr = &m_DisplayScoreState;
        timerPtr = &m_DisplayScoreTimer;
        fadePtr = &m_DisplayScoreFadeTimer;
        break;
    case DS_WEAPON:
        statePtr = &m_WeaponState;
        timerPtr = &m_WeaponTimer;
        fadePtr = &m_WeaponFadeTimer;
        break;
    }
    int32 state = statePtr ? *statePtr : 5;
    int32 timer = timerPtr ? *timerPtr : 0;
    int32 fade = fadePtr ? *fadePtr : 0;
    float alpha = 255.0f;
    bool advanceTimer = true;

    auto fadeIn = [&](int32 timerBase) {
        int32 raw = fade + static_cast<int32>(DtMs());
        fade = raw > 1000 ? 1000 : raw;
        alpha = fade / 1000.0f * 255.0f;
        state = raw > 1000 ? ZONE_ON : ZONE_FADEIN;
        timer = timerBase;
    };

    if (forceOn) {
        switch (state) {
        case ZONE_OFF:
            fade = 0;
            fadeIn(5);
            break;
        case ZONE_ON:
        case ZONE_FADEOUT:
            fadeIn(5);
            break;
        case ZONE_FADEIN:
            fadeIn(timer);
            break;
        case ZONE_FORCE_ON:
            state = ZONE_FORCE_ON;
            advanceTimer = false;
            break;
        default: // ZONE_FADEOUT_NEW_WAITING and beyond
            break;
        }
    } else {
        switch (state) {
        case ZONE_OFF:
        case ZONE_FORCE_ON:
            advanceTimer = false;
            break;
        case ZONE_ON:
            if (timer > 10000) {
                state = ZONE_FADEOUT_NEW_WAITING;
                fade = 3000;
            } else {
                state = ZONE_ON;
                fade = 1000;
            }
            break;
        case ZONE_FADEIN:
            fadeIn(timer);
            break;
        case ZONE_FADEOUT:
            fade -= static_cast<int32>(DtMs());
            if (fade < 0) {
                fade = 0;
                state = ZONE_OFF;
            }
            alpha = fade / 1000.0f * 255.0f;
            break;
        default:
            break;
        }
    }
    if (advanceTimer)
        timer += static_cast<int32>(DtMs());
    if (statePtr) {
        *statePtr = state;
        *timerPtr = timer;
        *fadePtr = fade;
    }
    return std::fmin(std::fmax(alpha, 0.0f), 255.0f);
}
