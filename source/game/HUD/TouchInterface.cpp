#include "TouchInterface.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <strings.h>

// CTouchInterface, reversed from libGTASA.so arm64
// 0x36C1B8..0x371BDC (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original are
// kept and noted inline. Labels: TERAMATI = read from the
// disassembly/DWARF, INFERENSI = inferred, BELUM TERBUKTI =
// not proven.
//
// The widget subclasses constructed here are not reversed yet,
// so they are built through their original mangled ctor symbols
// with the exact allocation sizes TERAMATI at each operator new
// call site, instead of declaring 57 partial derived classes.

namespace touchext { // external symbols, original mangled names
TextureDatabaseRuntime* TexDB_GetDatabase(char const* name)
    asm("_ZN22TextureDatabaseRuntime11GetDatabaseEPKc");
void TexDB_Register(TextureDatabaseRuntime* db)
    asm("_ZN22TextureDatabaseRuntime8RegisterEPS_");
void TexDB_Unregister(TextureDatabaseRuntime* db)
    asm("_ZN22TextureDatabaseRuntime10UnregisterEPS_");
int32 OS_SystemForm() asm("_Z13OS_SystemFormv");
int32 OS_PointerGetNumber() asm("_Z19OS_PointerGetNumberv");
uint32 OS_ScreenGetWidth() asm("_Z17OS_ScreenGetWidthv");
uint32 OS_ScreenGetHeight() asm("_Z18OS_ScreenGetHeightv");
int32 LIB_PointerGetButton(int32 index, int32 button)
    asm("_Z20LIB_PointerGetButtonii");
void LIB_PointerGetCoordinates(int32 index, int32* x, int32* y,
                               float* pressure)
    asm("_Z25LIB_PointerGetCoordinatesiPiS_Pf");
void CFileMgr_SetDir(char const* dir) asm("_ZN8CFileMgr6SetDirEPKc");
void CFileMgr_SetDirMyDocuments()
    asm("_ZN8CFileMgr17SetDirMyDocumentsEv");
uint64 CFileMgr_OpenFile(char const* name, char const* mode)
    asm("_ZN8CFileMgr8OpenFileEPKcS1_");
void CFileMgr_CloseFile(uint64 file) asm("_ZN8CFileMgr9CloseFileEy");
char* CFileLoader_LoadLine(uint64 file)
    asm("_ZN11CFileLoader8LoadLineEy");
void CTapEffect_UpdateAll() asm("_ZN10CTapEffect9UpdateAllEv");
void CTapEffect_DrawAll() asm("_ZN10CTapEffect7DrawAllEv");
void CHoldEffect_UpdateAll() asm("_ZN11CHoldEffect9UpdateAllEv");
void CHoldEffect_DrawAll() asm("_ZN11CHoldEffect7DrawAllEv");
void CWidgetButton_DrawHelpIconExplicit(HIDMapping mapping,
                                        char const* texture, float x,
                                        float y, float scale,
                                        int32 alpha)
    asm("_ZN13CWidgetButton20DrawHelpIconExplicitE10HIDMappingPKcfffi");
void CWidgetListShop_LoadFromFile()
    asm("_ZN15CWidgetListShop12LoadFromFileEv");
void* FindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");
void* CPlayerPed_GetPadFromPlayer(void* ped)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
int32 CPad_GetSteeringMode(void* pad)
    asm("_ZN4CPad15GetSteeringModeEv");
void CTapEffect_Ctor(void* self, char const* name, CVector2D pos)
    asm("_ZN10CTapEffectC1EPKc9CVector2D");

// RsGlobal: only the screen size fields are claimed (TERAMATI).
struct RsGlobalType {
    uint8 pad00[8];
    int32 maximumWidth;  // 0x08
    int32 maximumHeight; // 0x0C
};
extern RsGlobalType RsGlobal asm("RsGlobal");
extern uint8 gMobileMenu[] asm("gMobileMenu"); // fields +0x24/+0x30
extern bool ms_bTakePhoto asm("_ZN7CWeapon13ms_bTakePhotoE");
extern uint8 fontRenderState[] asm("_ZN5CFont11RenderStateE");
// MobileSettings::settings: Setting[37], size 0x28, value at
// +0x10 (DWARF TERAMATI). Only setting 9 (touch layout,
// INFERENSI) is read here, at byte offset 9*0x28+0x10 = 0x178.
extern uint8 mobileSettings[] asm("_ZN14MobileSettings8settingsE");

void Ctor_CWidgetButton(void* self, char const*, WidgetPosition const&, uint32, uint32, HIDMapping) asm("_ZN13CWidgetButtonC1EPKcRK14WidgetPositionjj10HIDMapping"); // size 0xc8
void Ctor_CWidgetButtonAnimated(void* self, char const*, char const*, WidgetPosition const&, uint32, uint32, char const*, HIDMapping) asm("_ZN21CWidgetButtonAnimatedC1EPKcS1_RK14WidgetPositionjjS1_10HIDMapping"); // size 0x1f0
void Ctor_CWidgetButtonAnimatedArcade(void* self, char const*, char const*, WidgetPosition const&, uint32, uint32, char const*, HIDMapping) asm("_ZN27CWidgetButtonAnimatedArcadeC1EPKcS1_RK14WidgetPositionjjS1_10HIDMapping"); // size 0x1f0
void Ctor_CWidgetButtonAttack(void* self, char const*, WidgetPosition const&) asm("_ZN19CWidgetButtonAttackC1EPKcRK14WidgetPosition"); // size 0xc8
void Ctor_CWidgetButtonAutoHydraulics(void* self, char const*, WidgetPosition const&) asm("_ZN27CWidgetButtonAutoHydraulicsC1EPKcRK14WidgetPosition"); // size 0xc8
void Ctor_CWidgetButtonBasketballShoot(void* self, char const*, WidgetPosition const&) asm("_ZN28CWidgetButtonBasketballShootC1EPKcRK14WidgetPosition"); // size 0xc8
void Ctor_CWidgetButtonDrop(void* self, char const*, WidgetPosition const&, HIDMapping) asm("_ZN17CWidgetButtonDropC1EPKcRK14WidgetPosition10HIDMapping"); // size 0xc8
void Ctor_CWidgetButtonEnterCar(void* self, char const*, WidgetPosition const&) asm("_ZN21CWidgetButtonEnterCarC1EPKcRK14WidgetPosition"); // size 0xe0
void Ctor_CWidgetButtonHydraulics(void* self, char const*, WidgetPosition const&) asm("_ZN23CWidgetButtonHydraulicsC1EPKcRK14WidgetPosition"); // size 0xf0
void Ctor_CWidgetButtonMissionCancel(void* self, char const*, WidgetPosition const&, HIDMapping) asm("_ZN26CWidgetButtonMissionCancelC1EPKcRK14WidgetPosition10HIDMapping"); // size 0xc8
void Ctor_CWidgetButtonMissionStart(void* self, char const*, WidgetPosition const&, HIDMapping) asm("_ZN25CWidgetButtonMissionStartC1EPKcRK14WidgetPosition10HIDMapping"); // size 0xc8
void Ctor_CWidgetButtonRocket(void* self, char const*, WidgetPosition const&) asm("_ZN19CWidgetButtonRocketC1EPKcRK14WidgetPosition"); // size 0xc8
void Ctor_CWidgetButtonSchool(void* self, char const*, WidgetPosition const&, char const*, int32, HIDMapping) asm("_ZN19CWidgetButtonSchoolC1EPKcRK14WidgetPositionS1_i10HIDMapping"); // size 0x1c8
void Ctor_CWidgetButtonSkipCutscene(void* self, char const*, WidgetPosition const&) asm("_ZN25CWidgetButtonSkipCutsceneC1EPKcRK14WidgetPosition"); // size 0xc8
void Ctor_CWidgetButtonSprint(void* self, char const*, WidgetPosition const&) asm("_ZN19CWidgetButtonSprintC1EPKcRK14WidgetPosition"); // size 0xc8
void Ctor_CWidgetButtonSwapWeapons(void* self, char const*, WidgetPosition const&) asm("_ZN24CWidgetButtonSwapWeaponsC1EPKcRK14WidgetPosition"); // size 0xc8
void Ctor_CWidgetButtonSwim(void* self, char const*, WidgetPosition const&) asm("_ZN17CWidgetButtonSwimC1EPKcRK14WidgetPosition"); // size 0xc8
void Ctor_CWidgetButtonTargeting(void* self, char const*, WidgetPosition const&) asm("_ZN22CWidgetButtonTargetingC1EPKcRK14WidgetPosition"); // size 0xc8
void Ctor_CWidgetButtonVCShoot(void* self, char const*, WidgetPosition const&) asm("_ZN20CWidgetButtonVCShootC1EPKcRK14WidgetPosition"); // size 0xc8
void Ctor_CWidgetButtonVehicleShoot(void* self, char const*, WidgetPosition const&, HIDMapping) asm("_ZN25CWidgetButtonVehicleShootC1EPKcRK14WidgetPosition10HIDMapping"); // size 0xc8
void Ctor_CWidgetButtonZoom(void* self, char const*, WidgetPosition const&, HIDMapping) asm("_ZN17CWidgetButtonZoomC1EPKcRK14WidgetPosition10HIDMapping"); // size 0xc8
void Ctor_CWidgetHelpText(void* self, char const*, WidgetPosition const&) asm("_ZN15CWidgetHelpTextC1EPKcRK14WidgetPosition"); // size 0x20d8
void Ctor_CWidgetHorseResults(void* self, char const*, WidgetPosition const&) asm("_ZN19CWidgetHorseResultsC1EPKcRK14WidgetPosition"); // size 0x7f8
void Ctor_CWidgetInfoFrame(void* self, char const*, WidgetPosition const&) asm("_ZN16CWidgetInfoFrameC1EPKcRK14WidgetPosition"); // size 0xd0
void Ctor_CWidgetListShop(void* self, char const*, char const*, WidgetPosition const&, char const**, int32, bool) asm("_ZN15CWidgetListShopC1EPKcS1_RK14WidgetPositionPS1_ib"); // size 0x12210
void Ctor_CWidgetListText(void* self, char const*, WidgetPosition const&, char const**, int32, bool, bool, bool) asm("_ZN15CWidgetListTextC1EPKcRK14WidgetPositionPS1_ibbb"); // size 0x12108
void Ctor_CWidgetMap(void* self, char const*, WidgetPosition const&) asm("_ZN10CWidgetMapC1EPKcRK14WidgetPosition"); // size 0xa8
void Ctor_CWidgetMissionTimers(void* self, char const*, WidgetPosition const&) asm("_ZN20CWidgetMissionTimersC1EPKcRK14WidgetPosition"); // size 0xa8
void Ctor_CWidgetPlayerInfo(void* self, char const*, WidgetPosition const&) asm("_ZN17CWidgetPlayerInfoC1EPKcRK14WidgetPosition"); // size 0xd8
void Ctor_CWidgetPool(void* self, char const*, WidgetPosition const&) asm("_ZN11CWidgetPoolC1EPKcRK14WidgetPosition"); // size 0x2c0
void Ctor_CWidgetRaceResults(void* self, char const*, WidgetPosition const&) asm("_ZN18CWidgetRaceResultsC1EPKcRK14WidgetPosition"); // size 0x660
void Ctor_CWidgetRacing(void* self, char const*, WidgetPosition const&) asm("_ZN13CWidgetRacingC1EPKcRK14WidgetPosition"); // size 0xb8
void Ctor_CWidgetRadar(void* self, char const*, WidgetPosition const&) asm("_ZN12CWidgetRadarC1EPKcRK14WidgetPosition"); // size 0xb0
void Ctor_CWidgetRegion(void* self, char const*, WidgetPosition const&, int32, HIDMapping) asm("_ZN13CWidgetRegionC1EPKcRK14WidgetPositioni10HIDMapping"); // size 0xa8
void Ctor_CWidgetRegionArcadeStick(void* self, char const*, WidgetPosition const&, int32, HIDMapping) asm("_ZN24CWidgetRegionArcadeStickC1EPKcRK14WidgetPositioni10HIDMapping"); // size 0xb0
void Ctor_CWidgetRegionBasketBallJump(void* self, char const*, WidgetPosition const&) asm("_ZN27CWidgetRegionBasketBallJumpC1EPKcRK14WidgetPosition"); // size 0xa8
void Ctor_CWidgetRegionColorPicker(void* self, char const*, WidgetPosition const&) asm("_ZN24CWidgetRegionColorPickerC1EPKcRK14WidgetPosition"); // size 0xa8
void Ctor_CWidgetRegionDriveHybrid(void* self, char const*, WidgetPosition const&) asm("_ZN24CWidgetRegionDriveHybridC1EPKcRK14WidgetPosition"); // size 0xb8
void Ctor_CWidgetRegionFlick(void* self, char const*, WidgetPosition const&) asm("_ZN18CWidgetRegionFlickC1EPKcRK14WidgetPosition"); // size 0xb0
void Ctor_CWidgetRegionGang(void* self, char const*, WidgetPosition const&) asm("_ZN17CWidgetRegionGangC1EPKcRK14WidgetPosition"); // size 0xc8
void Ctor_CWidgetRegionLook(void* self, char const*, WidgetPosition const&) asm("_ZN17CWidgetRegionLookC1EPKcRK14WidgetPosition"); // size 0xa8
void Ctor_CWidgetRegionMove(void* self, char const*, WidgetPosition const&) asm("_ZN17CWidgetRegionMoveC1EPKcRK14WidgetPosition"); // size 0xc8
void Ctor_CWidgetRegionPoolBallInHand(void* self, char const*, WidgetPosition const&) asm("_ZN27CWidgetRegionPoolBallInHandC1EPKcRK14WidgetPosition"); // size 0xa8
void Ctor_CWidgetRegionPoolEnglish(void* self, char const*, WidgetPosition const&) asm("_ZN24CWidgetRegionPoolEnglishC1EPKcRK14WidgetPosition"); // size 0xa8
void Ctor_CWidgetRegionResponse(void* self, char const*, WidgetPosition const&) asm("_ZN21CWidgetRegionResponseC1EPKcRK14WidgetPosition"); // size 0xa8
void Ctor_CWidgetRegionSprint(void* self, char const*, WidgetPosition const&) asm("_ZN19CWidgetRegionSprintC1EPKcRK14WidgetPosition"); // size 0xc0
void Ctor_CWidgetRegionSteer(void* self, char const*, WidgetPosition const&) asm("_ZN18CWidgetRegionSteerC1EPKcRK14WidgetPosition"); // size 0xc0
void Ctor_CWidgetRegionSteeringSelection(void* self, char const*, WidgetPosition const&) asm("_ZN30CWidgetRegionSteeringSelectionC1EPKcRK14WidgetPosition"); // size 0x130
void Ctor_CWidgetRegionSwipeRadio(void* self, char const*, WidgetPosition const&) asm("_ZN23CWidgetRegionSwipeRadioC1EPKcRK14WidgetPosition"); // size 0xa8
void Ctor_CWidgetRegionTouchLayoutSelection(void* self, char const*, WidgetPosition const&) asm("_ZN33CWidgetRegionTouchLayoutSelectionC1EPKcRK14WidgetPosition"); // size 0x118
void Ctor_CWidgetReplay(void* self, char const*, WidgetPosition const&) asm("_ZN13CWidgetReplayC1EPKcRK14WidgetPosition"); // size 0xc0
void Ctor_CWidgetRouletteSpin(void* self) asm("_ZN19CWidgetRouletteSpinC1Ev"); // size 0xb8
void Ctor_CWidgetSaveNotification(void* self, char const*, WidgetPosition const&) asm("_ZN23CWidgetSaveNotificationC1EPKcRK14WidgetPosition"); // size 0xb0
void Ctor_CWidgetTapMeter(void* self, char const*, WidgetPosition const&) asm("_ZN15CWidgetTapMeterC1EPKcRK14WidgetPosition"); // size 0xd0
void Ctor_CWidgetThumbCircle(void* self, char const*, WidgetPosition const&) asm("_ZN18CWidgetThumbCircleC1EPKcRK14WidgetPosition"); // size 0x108
void Ctor_CWidgetVitalStats(void* self, char const*, WidgetPosition const&) asm("_ZN17CWidgetVitalStatsC1EPKcRK14WidgetPosition"); // size 0xa8
void Ctor_CWidgetWager(void* self, char const*, WidgetPosition const&) asm("_ZN12CWidgetWagerC1EPKcRK14WidgetPosition"); // size 0x558
} // namespace touchext

namespace {

template <typename F, typename... Args>
CWidget* MakeWidget(std::size_t size, F ctor, Args... args) {
    void* mem = ::operator new(size);
    ctor(mem, args...);
    return static_cast<CWidget*>(mem);
}

// The gate shared by the Is*/Get*/Set* per-widget functions
// (TERAMATI): null widget, or player controls disabled without
// flag bit 2 (0x4) on the widget, blocks the call.
bool WidgetBlocked(CWidget* w) {
    return !w || (touchdetail::GetPad(0)->DisablePlayerControls &&
                  !(w->m_nFlags & 0x4));
}

void ApplyPriority(CWidget* w, int32 priority) {
    if (priority >= 1) {
        w->SetEnabled(true);
        // Original goes through float fmaxnm (TERAMATI); the int
        // max is equivalent for frame counts in float range.
        if (priority > w->m_nFrameCount)
            w->m_nFrameCount = priority;
    }
}

void DeleteSlot(int32 id) {
    delete CTouchInterface::m_pWidgets[id];
    CTouchInterface::m_pWidgets[id] = nullptr;
}

char const* const kConfigFiles[6] = {
    "TouchDefaultTablet4x3.cfg",       // 0
    "TouchDefaultTabletWidescreen.cfg", // 1
    "TouchDefaultPhone3x2.cfg",        // 2
    "TouchDefaultPhoneWidescreen.cfg", // 3
    "360Default1280x720.cfg",          // 4: never selected (quirk)
    "360Default960x720.cfg",           // 5: never selected (quirk)
};

int32 DefaultConfigIndex() {
    float aspect = (float)touchext::RsGlobal.maximumWidth /
                   (float)touchext::RsGlobal.maximumHeight;
    int32 wide = aspect >= 1.5f ? 1 : 0;
    // TERAMATI: system form 1 (tablet) picks 0/1, anything else
    // picks 2/3; the 360 entries are unreachable.
    return touchext::OS_SystemForm() == 1 ? wide : wide + 2;
}

int32 TouchLayoutSetting() {
    return *reinterpret_cast<int32*>(touchext::mobileSettings + 0x178);
}

} // namespace

CWidget* CTouchInterface::m_pWidgets[NUM_WIDGETS];
char CTouchInterface::m_pszWidgetTextures[NUM_WIDGETS][128];
WidgetPosition CTouchInterface::m_WidgetPosition[NUM_WIDGET_POSITIONS];
char const* CTouchInterface::m_pszWidgetPositionNames
    [NUM_WIDGET_POSITIONS] = {
    "WIDGET_POSITION_ENTER_CAR",
    "WIDGET_POSITION_CAR_SHOOT",
    "WIDGET_POSITION_ACCELERATE",
    "WIDGET_POSITION_BUTTON_SPRINT_AND_SWIM",
    "WIDGET_POSITION_BRAKE",
    "WIDGET_POSITION_VEHICLE_STEER_LEFT",
    "WIDGET_POSITION_VEHICLE_STEER_RIGHT",
    "WIDGET_POSITION_HORN",
    "WIDGET_POSITION_HORN_ALT",
    "WIDGET_POSITION_PHONE",
    "WIDGET_POSITION_VEHICLE_SHOOT_LEFT",
    "WIDGET_POSITION_VEHICLE_SHOOT_RIGHT",
    "WIDGET_POSITION_HANDBRAKE_AND_AIR_SHOOT",
    "WIDGET_POSITION_CAM_TOGGLE",
    "WIDGET_POSITION_TARGETING_AND_ATTACK",
    "WIDGET_POSITION_VC_SHOOT",
    "WIDGET_POSITION_VC_SHOOT_ALT",
    "WIDGET_POSITION_SWAP_WEAPONS",
    "WIDGET_POSITION_PLACE_BET",
    "WIDGET_POSITION_REMOVE_BET",
    "WIDGET_POSITION_NEGATIVE",
    "WIDGET_POSITION_POSITIVE",
    "WIDGET_POSITION_POOL_ENGLISH",
    "WIDGET_POSITION_ARCADE_BUTTON",
    "WIDGET_POSITION_ARCADE_POWER_OFF",
    "WIDGET_POSITION_ARCADE_RESET",
    "WIDGET_POSITION_ARCADE_JOYSTICK",
    "WIDGET_POSITION_SKIP_CUTSCENE",
    "WIDGET_POSITION_RACE_LEFT",
    "WIDGET_POSITION_RACE_RIGHT",
    "WIDGET_POSITION_STORE_ACCEPT",
    "WIDGET_POSITION_STORE_CANCEL",
    "WIDGET_POSITION_STORE_BUY",
    "WIDGET_POSITION_STEERING_SELECTION",
    "WIDGET_POSITION_TOUCH_LAYOUT_SELECTION",
    "WIDGET_POSITION_THUMB_CIRCLE",
    "WIDGET_POSITION_TAP_METER",
    "WIDGET_POSITION_TAP_METER_BUTTON",
    "WIDGET_POSITION_MISSION_START_AND_MISSION_CANCEL",
    "WIDGET_POSITION_MISSION_CANCEL_ALT",
    "WIDGET_POSITION_SCHOOL_EXIT",
    "WIDGET_POSITION_SCHOOL_LEFT",
    "WIDGET_POSITION_SCHOOL_RIGHT",
    "WIDGET_POSITION_SCHOOL_START",
    "WIDGET_POSITION_SCHOOL_CONTINUE",
    "WIDGET_POSITION_SCHOOL_TITLE_BACKGROUND",
    "WIDGET_POSITION_SCHOOL_AWARD",
    "WIDGET_POSITION_SCHOOL_RESULTS",
    "WIDGET_POSITION_SCHOOL_FRAME_ONE",
    "WIDGET_POSITION_SCHOOL_FRAME_TWO",
    "WIDGET_POSITION_SCHOOL_FRAME_THREE",
    "WIDGET_POSITION_SCHOOL_FRAME_FOUR",
    "WIDGET_POSITION_BASKETBALL_SHOOT",
    "WIDGET_POSITION_BASKETBALL_TRICK",
    "WIDGET_POSITION_GAMBLING_QUIT",
    "WIDGET_POSITION_GAMBLING_CONTINUE",
    "WIDGET_POSITION_BLACK_JACK_SPLIT",
    "WIDGET_POSITION_BLACK_JACK_DOUBLE",
    "WIDGET_POSITION_BLACK_JACK_HIT",
    "WIDGET_POSITION_BLACK_JACK_STAND",
    "WIDGET_POSITION_BLACK_JACK_REGION",
    "WIDGET_POSITION_BLACK_JACK_SLIDER",
    "WIDGET_POSITION_RHYTHM_UP",
    "WIDGET_POSITION_RHYTHM_DOWN",
    "WIDGET_POSITION_RHYTHM_LEFT",
    "WIDGET_POSITION_RHYTHM_RIGHT",
    "WIDGET_POSITION_RHYTHM_SELECT",
    "WIDGET_POSITION_RHYTHM_EXIT",
    "WIDGET_POSITION_PLAYER_SCORE",
    "WIDGET_POSITION_OPPOSITION_SCORE",
    "WIDGET_POSITION_GANG_REGION",
    "WIDGET_POSITION_COLOR_PICKER",
    "WIDGET_POSITION_COLOR_PICKER_PHONES",
    "WIDGET_POSITION_WOF_FIRST_BET",
    "WIDGET_POSITION_WOF_SECOND_BET",
    "WIDGET_POSITION_WOF_THIRD_BET",
    "WIDGET_POSITION_WOF_FOURTH_BET",
    "WIDGET_POSITION_WOF_FIFTH_BET",
    "WIDGET_POSITION_WOF_SIXTH_BET",
    "WIDGET_POSITION_VIDEO_POKER_ADD_COIN",
    "WIDGET_POSITION_VIDEO_POKER_REMOVE_COIN",
    "WIDGET_POSITION_VIDEO_POKER_HOLD_FIRST_CARD",
    "WIDGET_POSITION_VIDEO_POKER_HOLD_SECOND_CARD",
    "WIDGET_POSITION_VIDEO_POKER_HOLD_THIRD_CARD",
    "WIDGET_POSITION_VIDEO_POKER_HOLD_FOURTH_CARD",
    "WIDGET_POSITION_VIDEO_POKER_HOLD_FIFTH_CARD",
    "WIDGET_POSITION_VIDEO_POKER_HOLD_FIRST_CARD_REGION",
    "WIDGET_POSITION_VIDEO_POKER_HOLD_SECOND_CARD_REGION",
    "WIDGET_POSITION_VIDEO_POKER_HOLD_THIRD_CARD_REGION",
    "WIDGET_POSITION_VIDEO_POKER_HOLD_FOURTH_CARD_REGION",
    "WIDGET_POSITION_VIDEO_POKER_HOLD_FIFTH_CARD_REGION",
    "WIDGET_POSITION_VIDEO_POKER_EXIT",
    "WIDGET_POSITION_VIDEO_POKER_DEAL",
    "WIDGET_POSITION_ITB_FIRST_HORSE",
    "WIDGET_POSITION_ITB_SECOND_HORSE",
    "WIDGET_POSITION_ITB_THIRD_HORSE",
    "WIDGET_POSITION_ITB_FOURTH_HORSE",
    "WIDGET_POSITION_ITB_FIFTH_HORSE",
    "WIDGET_POSITION_ITB_FIRST_BET",
    "WIDGET_POSITION_ITB_SECOND_BET",
    "WIDGET_POSITION_ITB_THIRD_BET",
    "WIDGET_POSITION_ITB_FOURTH_BET",
    "WIDGET_POSITION_ITB_FIFTH_BET",
    "WIDGET_POSITION_ITB_SIXTH_BET",
    "WIDGET_POSITION_ITB_SEVENTH_BET",
    "WIDGET_POSITION_ITB_EIGHTH_BET",
    "WIDGET_POSITION_ITB_PLACE_BET",
    "WIDGET_POSITION_ITB_EXIT",
    "WIDGET_POSITION_MAP",
    "WIDGET_POSITION_RESPONSE",
    "WIDGET_POSITION_HYDRAULICS",
    "WIDGET_POSITION_DRIVE",
    "WIDGET_POSITION_PLAYER_INFO",
    "WIDGET_POSITION_RADAR",
    "WIDGET_POSITION_HELP_TEXT",
    "WIDGET_POSITION_HELP_TEXT_ALT",
    "WIDGET_POSITION_HELP_TEXT_ALT_SHOPS",
    "WIDGET_POSITION_SWIPE_RADIO",
    "WIDGET_POSITION_PED_MOVE",
    "WIDGET_POSITION_SPRINT_AND_BASKETBALL_JUMP",
    "WIDGET_POSITION_SHOOT_LOOK",
    "WIDGET_POSITION_VEHICLE_STEER_ANALOG",
    "WIDGET_POSITION_VEHICLE_FLICK",
    "WIDGET_POSITION_LOOK",
    "WIDGET_POSITION_MISSION_TIMERS",
    "WIDGET_POSITION_RACING",
    "WIDGET_POSITION_RACE_RESULTS",
    "WIDGET_POSITION_HORSE_RESULTS",
    "WIDGET_POSITION_WAGER",
    "WIDGET_POSITION_POOL",
    "WIDGET_POSITION_POKER_PAYOUT",
    "WIDGET_POSITION_VITAL_STATS",
    "WIDGET_POSITION_MINIGAME_CANCEL",
    "WIDGET_POSITION_AIRPORT_LEFT",
    "WIDGET_POSITION_AIRPORT_RIGHT",
    "WIDGET_POSITION_TATTOO_PREVIEW",
    "WIDGET_POSITION_SAVE_NOTIFICATION",
    "WIDGET_POSITION_REPLAY",
};
bool CTouchInterface::m_bPinchZoom;
int32 CTouchInterface::m_nMaxTouches = 4; // .data initial (TERAMATI)
bool CTouchInterface::m_bTouchDown[4];
CVector2D CTouchInterface::m_vecCachedPos[4];
CVector2D CTouchInterface::m_vecCachedDelta[4];

void CTouchInterface::LoadDefaultConfigFile() { // 0x36C1B8
    LoadFromFile(kConfigFiles[DefaultConfigIndex()], true);
}

void CTouchInterface::LoadFromFile(char const* name,
                                   bool isDefault) { // 0x36C274
    if (isDefault)
        touchext::CFileMgr_SetDir("data");
    else
        touchext::CFileMgr_SetDirMyDocuments();
    uint64 file = touchext::CFileMgr_OpenFile(name, "rb");
    if (!file && !isDefault) {
        // Quirk (TERAMATI, disasm 0x36c2e4: cbnz file ->
        // proceed; tbnz isDefault -> proceed): only the
        // non-default path resets the directory and
        // returns when the open fails. The default path
        // falls through to LoadLine(0)/SetDir("")/
        // CloseFile(0) (batch57 _an orig log).
        touchext::CFileMgr_SetDir("");
        return;
    }
    char* line;
    while ((line = touchext::CFileLoader_LoadLine(file)) != nullptr) {
        if (!line[0] || !std::strstr(line, "PositionAndScale"))
            continue;
        // Detection order (TERAMATI): any SCALE_* token selects
        // the short parse. Note SCALE_SMALL also matches inside
        // SCALE_SMALLER/SMALLEST; the value order below differs.
        static char const* const kScaleTokens[] = {
            "SCALE_SMALLEST", "SCALE_SMALLER", "SCALE_SMALL",
            "SCALE_MEDIUM",   "SCALE_LARGE",   "SCALE_LARGER",
            "SCALE_LARGEST",  "SCALE_LARGEST_PHONE",
        };
        bool hasScale = false;
        for (char const* token : kScaleTokens)
            if (std::strstr(line, token)) {
                hasScale = true;
                break;
            }
        char token1[256];
        char token4[256];
        char token5[256];
        char nameBuf[256];
        float fx = 0.0f, fy = 0.0f, scaleX = 0.0f, scaleY = 0.0f;
        if (hasScale) {
            std::sscanf(line, "%s %f %f %s %s %s", token1, &fx, &fy,
                        token4, token5, nameBuf);
            // Value order (TERAMATI, substring quirks kept):
            // LARGEST_PHONE, LARGEST, LARGER, LARGE, SMALLEST,
            // SMALLER, MEDIUM, SMALL; else 0. Wide aspect
            // (> 1.9) takes the smaller value.
            struct ScaleEntry {
                char const* token;
                float wide;
                float narrow;
            };
            static ScaleEntry const kScales[] = {
                {"SCALE_LARGEST_PHONE", 35.7f, 42.0f},
                {"SCALE_LARGEST", 30.6f, 36.0f},
                {"SCALE_LARGER", 27.2f, 32.0f},
                {"SCALE_LARGE", 24.65f, 29.0f},
                {"SCALE_SMALLEST", 9.775f, 11.5f},
                {"SCALE_SMALLER", 11.9f, 14.0f},
                {"SCALE_MEDIUM", 20.4f, 24.0f},
                {"SCALE_SMALL", 14.45f, 17.0f},
            };
            float scale = 0.0f;
            for (ScaleEntry const& entry : kScales) {
                if (std::strstr(line, entry.token)) {
                    float aspect =
                        (float)touchext::OS_ScreenGetWidth() /
                        (float)touchext::OS_ScreenGetHeight();
                    scale = aspect > 1.9f ? entry.wide : entry.narrow;
                    break;
                }
            }
            scaleX = scaleY = scale;
        } else {
            std::sscanf(line, "%s %f %f %f %f %s %s", token1, &fx,
                        &fy, &scaleX, &scaleY, token5, nameBuf);
        }
        int32 index = -1;
        for (int32 i = 0; i < NUM_WIDGET_POSITIONS; i++) {
            if (strcasecmp(nameBuf, m_pszWidgetPositionNames[i]) ==
                0) {
                index = i;
                break;
            }
        }
        if (index < 0)
            continue;
        // Quirk (TERAMATI): the isDefault "clamp" of fx against
        // 160/480 and the RADAR adjustment both add 0.0f, so
        // fx/fy are stored unchanged.
        m_WidgetPosition[index] = WidgetPosition(fx, fy, scaleX, scaleY);
    }
    touchext::CFileMgr_SetDir("");
    touchext::CFileMgr_CloseFile(file);
}

void CTouchInterface::LoadTouchControls() { // 0x36C7D4
    float num = (float)touchext::OS_PointerGetNumber();
    m_nMaxTouches = (int32)std::fmin(num, 4.0f);
    LoadFromFile(kConfigFiles[DefaultConfigIndex()], true);
    LoadFromFile("Adjustable.cfg", false);
    // Texture names per widget id (TERAMATI; ids not listed are
    // left untouched, i.e. empty in a fresh process).
    std::strcpy(m_pszWidgetTextures[0], "hud_car");
    std::strcpy(m_pszWidgetTextures[1], "punch");
    std::strcpy(m_pszWidgetTextures[2], "accelerate");
    std::strcpy(m_pszWidgetTextures[3], "brake");
    std::strcpy(m_pszWidgetTextures[4], "handbrake");
    std::strcpy(m_pszWidgetTextures[5], "hud_left");
    std::strcpy(m_pszWidgetTextures[6], "hud_right");
    std::strcpy(m_pszWidgetTextures[7], "horn");
    std::strcpy(m_pszWidgetTextures[8], "hud_Cellphone");
    std::strcpy(m_pszWidgetTextures[9], "Gift");
    std::strcpy(m_pszWidgetTextures[10], "kiss");
    std::strcpy(m_pszWidgetTextures[11], "shoot");
    std::strcpy(m_pszWidgetTextures[12], "fadeinbox");
    std::strcpy(m_pszWidgetTextures[13], "menu_up");
    std::strcpy(m_pszWidgetTextures[14], "crane_release");
    std::strcpy(m_pszWidgetTextures[15], "drop_item");
    std::strcpy(m_pszWidgetTextures[16], "leftshoot");
    std::strcpy(m_pszWidgetTextures[17], "shoot");
    std::strcpy(m_pszWidgetTextures[18], "cam-toggle");
    std::strcpy(m_pszWidgetTextures[19], "hud_lockon");
    std::strcpy(m_pszWidgetTextures[20], "hud_lockon");
    std::strcpy(m_pszWidgetTextures[21], "shoot");
    std::strcpy(m_pszWidgetTextures[22], "shoot");
    std::strcpy(m_pszWidgetTextures[23], "shoot");
    std::strcpy(m_pszWidgetTextures[24], "hud_rockets");
    std::strcpy(m_pszWidgetTextures[25], "hud_detonator");
    std::strcpy(m_pszWidgetTextures[26], "hud_tank_left");
    std::strcpy(m_pszWidgetTextures[27], "hud_tank_right");
    std::strcpy(m_pszWidgetTextures[28], "hud_buy");
    std::strcpy(m_pszWidgetTextures[29], "hud_swapgun");
    std::strcpy(m_pszWidgetTextures[30], "hud_nitro");
    std::strcpy(m_pszWidgetTextures[31], "hud_circle");
    std::strcpy(m_pszWidgetTextures[32], "hud_crouch");
    std::strcpy(m_pszWidgetTextures[33], "hud_dive");
    std::strcpy(m_pszWidgetTextures[34], "hud_circle");
    std::strcpy(m_pszWidgetTextures[37], "ArcadeGreenReleased");
    std::strcpy(m_pszWidgetTextures[38], "ArcadeButton_ExitUp");
    std::strcpy(m_pszWidgetTextures[39], "ArcadeButton_ResetUp");
    std::strcpy(m_pszWidgetTextures[40], "ArcadeJoystick_Knob");
    std::strcpy(m_pszWidgetTextures[41], "hud_right");
    std::strcpy(m_pszWidgetTextures[42], "hud_right");
    std::strcpy(m_pszWidgetTextures[43], "crane_up");
    std::strcpy(m_pszWidgetTextures[44], "crane_up");
    std::strcpy(m_pszWidgetTextures[45], "crane_down");
    std::strcpy(m_pszWidgetTextures[46], "crane_up");
    std::strcpy(m_pszWidgetTextures[47], "crane_down");
    std::strcpy(m_pszWidgetTextures[48], "hud_left");
    std::strcpy(m_pszWidgetTextures[49], "hud_right");
    std::strcpy(m_pszWidgetTextures[50], "hud_plus");
    std::strcpy(m_pszWidgetTextures[51], "hud_minus");
    std::strcpy(m_pszWidgetTextures[52], "hud_left");
    std::strcpy(m_pszWidgetTextures[53], "hud_right");
    std::strcpy(m_pszWidgetTextures[54], "hud_check");
    std::strcpy(m_pszWidgetTextures[55], "hud_drop_jetpack");
    std::strcpy(m_pszWidgetTextures[56], "menu_back");
    std::strcpy(m_pszWidgetTextures[57], "StoreBuy");
    std::strcpy(m_pszWidgetTextures[58], "menu_up");
    std::strcpy(m_pszWidgetTextures[59], "menu_down");
    std::strcpy(m_pszWidgetTextures[60], "hud_left");
    std::strcpy(m_pszWidgetTextures[61], "hud_right");
    std::strcpy(m_pszWidgetTextures[62], "hud_plus");
    std::strcpy(m_pszWidgetTextures[63], "hud_minus");
    std::strcpy(m_pszWidgetTextures[64], "DialogBox");
    std::strcpy(m_pszWidgetTextures[65], "DialogBox");
    std::strcpy(m_pszWidgetTextures[66], "StopHand");
    std::strcpy(m_pszWidgetTextures[67], "hud_magnet");
    std::strcpy(m_pszWidgetTextures[68], "hud_stinger");
    std::strcpy(m_pszWidgetTextures[69], "mission_start");
    std::strcpy(m_pszWidgetTextures[70], "mission_start");
    std::strcpy(m_pszWidgetTextures[71], "hud_x");
    std::strcpy(m_pszWidgetTextures[72], "hud_x");
    std::strcpy(m_pszWidgetTextures[73], "mission_start");
    std::strcpy(m_pszWidgetTextures[74], "hud_drop_jetpack");
    std::strcpy(m_pszWidgetTextures[76], "TVArrow_Left");
    std::strcpy(m_pszWidgetTextures[77], "TVArrow_Right");
    std::strcpy(m_pszWidgetTextures[79], "hud_right");
    std::strcpy(m_pszWidgetTextures[87], "basketball_shoot");
    std::strcpy(m_pszWidgetTextures[88], "basketball_trick");
    std::strcpy(m_pszWidgetTextures[89], "hud_x");
    std::strcpy(m_pszWidgetTextures[90], "hud_check");
    std::strcpy(m_pszWidgetTextures[91], "BJSplit");
    std::strcpy(m_pszWidgetTextures[92], "BJDouble");
    std::strcpy(m_pszWidgetTextures[93], "BJHit");
    std::strcpy(m_pszWidgetTextures[94], "BJStand");
    std::strcpy(m_pszWidgetTextures[97], "YellowArrow");
    std::strcpy(m_pszWidgetTextures[98], "BlueArrow");
    std::strcpy(m_pszWidgetTextures[99], "RedArrow");
    std::strcpy(m_pszWidgetTextures[100], "GreenArrow");
    std::strcpy(m_pszWidgetTextures[102], "hud_drop_jetpack");
    std::strcpy(m_pszWidgetTextures[105], "GangBackground");
    std::strcpy(m_pszWidgetTextures[106], "FistBump");
    std::strcpy(m_pszWidgetTextures[107], "hud_x");
    std::strcpy(m_pszWidgetTextures[108], "LetsGoHand");
    std::strcpy(m_pszWidgetTextures[109], "StopHand");
    std::strcpy(m_pszWidgetTextures[110], "Yes");
    std::strcpy(m_pszWidgetTextures[111], "No");
    std::strcpy(m_pszWidgetTextures[159], "circle");
    std::strcpy(m_pszWidgetTextures[164], "hud_circle");
    std::strcpy(m_pszWidgetTextures[167], "hud_circle");
    std::strcpy(m_pszWidgetTextures[172], "hud_circle");
    std::strcpy(m_pszWidgetTextures[187], "hud_parachute");
}

void CTouchInterface::CreateAll() { // 0x36D0C8
    int32 systemForm = touchext::OS_SystemForm();
    TextureDatabaseRuntime* db =
        touchext::TexDB_GetDatabase("mobile");
    touchext::TexDB_Register(db);
    DeleteAll();
    m_pWidgets[3] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[3], m_WidgetPosition[4], 1, 64, (HIDMapping)6);
    m_pWidgets[4] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[4], m_WidgetPosition[12], 1, 64, (HIDMapping)7);
    m_pWidgets[0] = MakeWidget(0xe0, touchext::Ctor_CWidgetButtonEnterCar, m_pszWidgetTextures[0], m_WidgetPosition[0]);
    m_pWidgets[1] = MakeWidget(0xc8, touchext::Ctor_CWidgetButtonAttack, m_pszWidgetTextures[1], m_WidgetPosition[14]);
    m_pWidgets[7] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[7], m_WidgetPosition[7], 1, 0, (HIDMapping)11);
    m_pWidgets[8] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[8], m_WidgetPosition[9], 1, 0, (HIDMapping)52);
    m_pWidgets[9] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[9], m_WidgetPosition[9], 1, 2048, (HIDMapping)14);
    m_pWidgets[10] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[10], m_WidgetPosition[9], 1, 0, (HIDMapping)103);
    m_pWidgets[11] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[11], m_WidgetPosition[1], 1, 0, (HIDMapping)1);
    m_pWidgets[18] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[18], m_WidgetPosition[13], 1, 0, (HIDMapping)9);
    m_pWidgets[16] = MakeWidget(0xc8, touchext::Ctor_CWidgetButtonVehicleShoot, m_pszWidgetTextures[16], m_WidgetPosition[10], (HIDMapping)19);
    m_pWidgets[17] = MakeWidget(0xc8, touchext::Ctor_CWidgetButtonVehicleShoot, m_pszWidgetTextures[17], m_WidgetPosition[11], (HIDMapping)20);
    m_pWidgets[12] = MakeWidget(0xf0, touchext::Ctor_CWidgetButtonHydraulics, m_pszWidgetTextures[12], m_WidgetPosition[110]);
    m_pWidgets[13] = MakeWidget(0xc8, touchext::Ctor_CWidgetButtonAutoHydraulics, m_pszWidgetTextures[13], m_WidgetPosition[1]);
    m_pWidgets[14] = MakeWidget(0xc8, touchext::Ctor_CWidgetButtonDrop, m_pszWidgetTextures[14], m_WidgetPosition[0], (HIDMapping)50);
    m_pWidgets[15] = MakeWidget(0xc8, touchext::Ctor_CWidgetButtonDrop, m_pszWidgetTextures[15], m_WidgetPosition[14], (HIDMapping)51);
    m_pWidgets[21] = MakeWidget(0xc8, touchext::Ctor_CWidgetButtonVCShoot, m_pszWidgetTextures[21], m_WidgetPosition[15]);
    m_pWidgets[22] = MakeWidget(0xc8, touchext::Ctor_CWidgetButtonVCShoot, m_pszWidgetTextures[21], m_WidgetPosition[16]);
    m_pWidgets[19] = MakeWidget(0xc8, touchext::Ctor_CWidgetButtonTargeting, m_pszWidgetTextures[19], m_WidgetPosition[14]);
    m_pWidgets[20] = MakeWidget(0xc8, touchext::Ctor_CWidgetButtonTargeting, m_pszWidgetTextures[20], m_WidgetPosition[14]);
    m_pWidgets[23] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[23], m_WidgetPosition[12], 1, 0, (HIDMapping)88);
    m_pWidgets[25] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[25], m_WidgetPosition[38], 1, 3072, (HIDMapping)37);
    m_pWidgets[24] = MakeWidget(0xc8, touchext::Ctor_CWidgetButtonRocket, m_pszWidgetTextures[24], m_WidgetPosition[1]);
    m_pWidgets[26] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[26], m_WidgetPosition[10], 1, 0, (HIDMapping)38);
    m_pWidgets[27] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[27], m_WidgetPosition[11], 1, 0, (HIDMapping)39);
    m_pWidgets[28] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[28], m_WidgetPosition[38], 1, 3072, (HIDMapping)33);
    m_pWidgets[30] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[30], m_WidgetPosition[1], 1, 0, (HIDMapping)53);
    m_pWidgets[29] = MakeWidget(0xc8, touchext::Ctor_CWidgetButtonSwapWeapons, m_pszWidgetTextures[29], m_WidgetPosition[17]);
    m_pWidgets[111] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[111], m_WidgetPosition[20], 1, 3076, (HIDMapping)43);
    m_pWidgets[110] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[110], m_WidgetPosition[21], 1, 11268, (HIDMapping)42);
    m_pWidgets[35] = MakeWidget(0xa8, touchext::Ctor_CWidgetRegionPoolEnglish, m_pszWidgetTextures[35], m_WidgetPosition[22]);
    m_pWidgets[36] = MakeWidget(0xa8, touchext::Ctor_CWidgetRegionPoolBallInHand, m_pszWidgetTextures[36], WidgetPosition(320.0f, 224.0f, 30.0f, 30.0f));
    m_pWidgets[37] = MakeWidget(0x1f0, touchext::Ctor_CWidgetButtonAnimatedArcade, m_pszWidgetTextures[37], "ArcadeGreenPressed", m_WidgetPosition[23], 0, 7188, nullptr, (HIDMapping)67);
    m_pWidgets[38] = MakeWidget(0x1f0, touchext::Ctor_CWidgetButtonAnimated, m_pszWidgetTextures[38], "ArcadeButton_ExitDown", m_WidgetPosition[24], 0, 15380, nullptr, (HIDMapping)68);
    m_pWidgets[39] = MakeWidget(0x1f0, touchext::Ctor_CWidgetButtonAnimated, m_pszWidgetTextures[39], "ArcadeButton_ResetDown", m_WidgetPosition[25], 0, 7188, nullptr, (HIDMapping)69);
    m_pWidgets[40] = MakeWidget(0xb0, touchext::Ctor_CWidgetRegionArcadeStick, m_pszWidgetTextures[40], m_WidgetPosition[26], 7188, (HIDMapping)70);
    m_pWidgets[41] = MakeWidget(0xc8, touchext::Ctor_CWidgetButtonSkipCutscene, m_pszWidgetTextures[41], m_WidgetPosition[27]);
    m_pWidgets[42] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[42], m_WidgetPosition[38], 1, 3076, (HIDMapping)56);
    m_pWidgets[43] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[43], m_WidgetPosition[37], 1, 3076, (HIDMapping)71);
    m_pWidgets[44] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[44], m_WidgetPosition[1], 1, 4, (HIDMapping)54);
    m_pWidgets[45] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[45], m_WidgetPosition[12], 1, 4, (HIDMapping)55);
    m_pWidgets[46] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[46], m_WidgetPosition[1], 1, 3076, (HIDMapping)83);
    m_pWidgets[47] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[47], m_WidgetPosition[12], 1, 3076, (HIDMapping)84);
    m_pWidgets[48] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[48], m_WidgetPosition[57], 1, 3076, (HIDMapping)72);
    m_pWidgets[49] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[49], m_WidgetPosition[58], 1, 3076, (HIDMapping)73);
    m_pWidgets[50] = MakeWidget(0xc8, touchext::Ctor_CWidgetButtonZoom, m_pszWidgetTextures[50], m_WidgetPosition[5], (HIDMapping)34);
    m_pWidgets[51] = MakeWidget(0xc8, touchext::Ctor_CWidgetButtonZoom, m_pszWidgetTextures[51], m_WidgetPosition[6], (HIDMapping)35);
    m_pWidgets[52] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[52], m_WidgetPosition[28], 1, 3076, (HIDMapping)62);
    m_pWidgets[53] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[53], m_WidgetPosition[29], 1, 3076, (HIDMapping)63);
    m_pWidgets[54] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[54], m_WidgetPosition[30], 1, 3076, (HIDMapping)56);
    m_pWidgets[55] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[55], m_WidgetPosition[31], 1, 11268, (HIDMapping)57);
    m_pWidgets[56] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[56], m_WidgetPosition[31], 1, 11268, (HIDMapping)57);
    m_pWidgets[57] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[57], m_WidgetPosition[32], 1, 3076, (HIDMapping)56);
    m_pWidgets[58] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[58], WidgetPosition(0.0f, 0.0f, 10.0f, 10.0f), 1, 1044, (HIDMapping)61);
    m_pWidgets[59] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[59], WidgetPosition(0.0f, 0.0f, 10.0f, 10.0f), 1, 1044, (HIDMapping)60);
    m_pWidgets[60] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[60], WidgetPosition(0.0f, 0.0f, 10.0f, 10.0f), 1, 1044, (HIDMapping)62);
    m_pWidgets[61] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[61], WidgetPosition(0.0f, 0.0f, 10.0f, 10.0f), 1, 1044, (HIDMapping)63);
    m_pWidgets[62] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[62], m_WidgetPosition[18], 1, 3076, (HIDMapping)78);
    m_pWidgets[63] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[63], m_WidgetPosition[19], 1, 3076, (HIDMapping)79);
    m_pWidgets[64] = MakeWidget(0x130, touchext::Ctor_CWidgetRegionSteeringSelection, m_pszWidgetTextures[64], m_WidgetPosition[33]);
    m_pWidgets[65] = MakeWidget(0x118, touchext::Ctor_CWidgetRegionTouchLayoutSelection, m_pszWidgetTextures[65], m_WidgetPosition[34]);
    m_pWidgets[66] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[66], m_WidgetPosition[38], 1, 3072, (HIDMapping)58);
    m_pWidgets[67] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[67], m_WidgetPosition[12], 1, 3072, (HIDMapping)40);
    m_pWidgets[68] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[68], m_WidgetPosition[38], 1, 3072, (HIDMapping)59);
    m_pWidgets[69] = MakeWidget(0xc8, touchext::Ctor_CWidgetButtonMissionStart, m_pszWidgetTextures[69], m_WidgetPosition[38], (HIDMapping)22);
    m_pWidgets[71] = MakeWidget(0xc8, touchext::Ctor_CWidgetButtonMissionCancel, m_pszWidgetTextures[71], m_WidgetPosition[38], (HIDMapping)22);
    m_pWidgets[70] = MakeWidget(0xc8, touchext::Ctor_CWidgetButtonMissionStart, m_pszWidgetTextures[70], m_WidgetPosition[38], (HIDMapping)23);
    m_pWidgets[72] = MakeWidget(0xc8, touchext::Ctor_CWidgetButtonMissionCancel, m_pszWidgetTextures[72], m_WidgetPosition[38], (HIDMapping)23);
    m_pWidgets[73] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[73], m_WidgetPosition[0], 1, 3200, (HIDMapping)22);
    m_pWidgets[74] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[74], m_WidgetPosition[132], 1, 11284, (HIDMapping)22);
    m_pWidgets[80] = MakeWidget(0xd0, touchext::Ctor_CWidgetInfoFrame, m_pszWidgetTextures[80], m_WidgetPosition[45]);
    m_pWidgets[80]->m_fFadeRate = 9999.0f;
    m_pWidgets[80]->m_nFlags &= ~0x10u;
    m_pWidgets[81] = MakeWidget(0xd0, touchext::Ctor_CWidgetInfoFrame, m_pszWidgetTextures[81], m_WidgetPosition[46]);
    m_pWidgets[81]->m_nFlags &= ~0x10u;
    m_pWidgets[82] = MakeWidget(0xd0, touchext::Ctor_CWidgetInfoFrame, m_pszWidgetTextures[82], m_WidgetPosition[47]);
    m_pWidgets[82]->m_nFlags &= ~0x10u;
    m_pWidgets[83] = MakeWidget(0xd0, touchext::Ctor_CWidgetInfoFrame, m_pszWidgetTextures[83], m_WidgetPosition[48]);
    m_pWidgets[83]->m_nFlags &= ~0x10u;
    m_pWidgets[84] = MakeWidget(0xd0, touchext::Ctor_CWidgetInfoFrame, m_pszWidgetTextures[84], m_WidgetPosition[49]);
    m_pWidgets[84]->m_nFlags &= ~0x10u;
    m_pWidgets[85] = MakeWidget(0xd0, touchext::Ctor_CWidgetInfoFrame, m_pszWidgetTextures[85], m_WidgetPosition[50]);
    m_pWidgets[85]->m_nFlags &= ~0x10u;
    m_pWidgets[86] = MakeWidget(0xd0, touchext::Ctor_CWidgetInfoFrame, m_pszWidgetTextures[86], m_WidgetPosition[51]);
    m_pWidgets[86]->m_nFlags &= ~0x10u;
    m_pWidgets[79] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[79], m_WidgetPosition[44], 1, 3092, (HIDMapping)56);
    m_pWidgets[76] = MakeWidget(0x1c8, touchext::Ctor_CWidgetButtonSchool, m_pszWidgetTextures[76], m_WidgetPosition[41], nullptr, 5140, (HIDMapping)62);
    m_pWidgets[77] = MakeWidget(0x1c8, touchext::Ctor_CWidgetButtonSchool, m_pszWidgetTextures[77], m_WidgetPosition[42], nullptr, 5140, (HIDMapping)63);
    m_pWidgets[75] = MakeWidget(0x1c8, touchext::Ctor_CWidgetButtonSchool, m_pszWidgetTextures[75], m_WidgetPosition[40], "EXIT", 15380, (HIDMapping)65);
    m_pWidgets[78] = MakeWidget(0x1c8, touchext::Ctor_CWidgetButtonSchool, m_pszWidgetTextures[78], m_WidgetPosition[43], "START", 7188, (HIDMapping)64);
    m_pWidgets[76]->m_fFadeRate = 9999.0f;
    m_pWidgets[77]->m_fFadeRate = 9999.0f;
    m_pWidgets[75]->m_fFadeRate = 9999.0f;
    m_pWidgets[78]->m_fFadeRate = 9999.0f;
    m_pWidgets[78]->m_fExtraPaddingScale = 1.75f;
    m_pWidgets[75]->m_fExtraPaddingScale = 1.75f;
    m_pWidgets[76]->m_fExtraPaddingScale = 3.0f;
    m_pWidgets[77]->m_fExtraPaddingScale = 3.0f;
    m_pWidgets[87] = MakeWidget(0xc8, touchext::Ctor_CWidgetButtonBasketballShoot, m_pszWidgetTextures[87], m_WidgetPosition[52]);
    m_pWidgets[88] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[88], m_WidgetPosition[53], 1, 4, (HIDMapping)3);
    m_pWidgets[89] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[89], m_WidgetPosition[54], 1, 11284, (HIDMapping)57);
    m_pWidgets[90] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[90], m_WidgetPosition[55], 1, 3092, (HIDMapping)56);
    m_pWidgets[91] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[91], m_WidgetPosition[56], 1, 3076, (HIDMapping)74);
    m_pWidgets[92] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[92], m_WidgetPosition[57], 1, 3076, (HIDMapping)75);
    m_pWidgets[93] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[93], m_WidgetPosition[58], 1, 3076, (HIDMapping)76);
    m_pWidgets[94] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[94], m_WidgetPosition[59], 1, 3076, (HIDMapping)77);
    m_pWidgets[95] = MakeWidget(0xa8, touchext::Ctor_CWidgetRegion, m_pszWidgetTextures[95], m_WidgetPosition[60], 4, (HIDMapping)0);
    m_pWidgets[97] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[97], m_WidgetPosition[62], 1, 4, (HIDMapping)46);
    m_pWidgets[98] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[98], m_WidgetPosition[63], 1, 4, (HIDMapping)47);
    m_pWidgets[99] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[99], m_WidgetPosition[64], 1, 4, (HIDMapping)48);
    m_pWidgets[100] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[100], m_WidgetPosition[65], 1, 4, (HIDMapping)49);
    m_pWidgets[102] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[102], m_WidgetPosition[67], 1, 11268, (HIDMapping)22);
    m_pWidgets[103] = MakeWidget(0xd0, touchext::Ctor_CWidgetInfoFrame, m_pszWidgetTextures[83], m_WidgetPosition[68]);
    m_pWidgets[104] = MakeWidget(0xd0, touchext::Ctor_CWidgetInfoFrame, m_pszWidgetTextures[83], m_WidgetPosition[69]);
    m_pWidgets[106] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[106], WidgetPosition(0.0f, 0.0f, 10.0f, 10.0f), 1, 3076, (HIDMapping)42);
    m_pWidgets[107] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[107], WidgetPosition(0.0f, 0.0f, 10.0f, 10.0f), 1, 3076, (HIDMapping)43);
    m_pWidgets[108] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[108], WidgetPosition(0.0f, 0.0f, 10.0f, 10.0f), 1, 3076, (HIDMapping)44);
    m_pWidgets[109] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[109], WidgetPosition(0.0f, 0.0f, 10.0f, 10.0f), 1, 3076, (HIDMapping)45);
    m_pWidgets[109]->CreateHoldEffect("hud_ticks", false, CRGBA(255, 255, 255, 255), false);
    m_pWidgets[105] = MakeWidget(0xc8, touchext::Ctor_CWidgetRegionGang, m_pszWidgetTextures[105], m_WidgetPosition[70]);
    m_pWidgets[112] = MakeWidget(0xa8, touchext::Ctor_CWidgetRegionColorPicker, m_pszWidgetTextures[112], (systemForm == 1 ? m_WidgetPosition[72] : m_WidgetPosition[71]));
    m_pWidgets[115] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[115], m_WidgetPosition[73], 0, 4, (HIDMapping)0);
    m_pWidgets[116] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[116], m_WidgetPosition[74], 0, 4, (HIDMapping)0);
    m_pWidgets[117] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[117], m_WidgetPosition[75], 0, 4, (HIDMapping)0);
    m_pWidgets[118] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[118], m_WidgetPosition[76], 0, 4, (HIDMapping)0);
    m_pWidgets[119] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[119], m_WidgetPosition[77], 0, 4, (HIDMapping)0);
    m_pWidgets[120] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[120], m_WidgetPosition[78], 0, 4, (HIDMapping)0);
    m_pWidgets[121] = MakeWidget(0x1f0, touchext::Ctor_CWidgetButtonAnimated, "ArrowRight", "ArrowRightPressed", m_WidgetPosition[79], 0, 7188, "", (HIDMapping)56);
    m_pWidgets[122] = MakeWidget(0x1f0, touchext::Ctor_CWidgetButtonAnimated, "ArrowLeft", "ArrowLeftPressed", m_WidgetPosition[80], 0, 7188, "", (HIDMapping)56);
    m_pWidgets[124] = MakeWidget(0x1f0, touchext::Ctor_CWidgetButtonAnimated, "HoldButton", "HoldButtonPressed", m_WidgetPosition[81], 0, 7188, "VP19", (HIDMapping)56);
    m_pWidgets[125] = MakeWidget(0x1f0, touchext::Ctor_CWidgetButtonAnimated, "HoldButton", "HoldButtonPressed", m_WidgetPosition[82], 0, 7188, "VP19", (HIDMapping)56);
    m_pWidgets[126] = MakeWidget(0x1f0, touchext::Ctor_CWidgetButtonAnimated, "HoldButton", "HoldButtonPressed", m_WidgetPosition[83], 0, 7188, "VP19", (HIDMapping)56);
    m_pWidgets[127] = MakeWidget(0x1f0, touchext::Ctor_CWidgetButtonAnimated, "HoldButton", "HoldButtonPressed", m_WidgetPosition[84], 0, 7188, "VP19", (HIDMapping)56);
    m_pWidgets[128] = MakeWidget(0x1f0, touchext::Ctor_CWidgetButtonAnimated, "HoldButton", "HoldButtonPressed", m_WidgetPosition[85], 0, 7188, "VP19", (HIDMapping)56);
    m_pWidgets[129] = MakeWidget(0xa8, touchext::Ctor_CWidgetRegion, "", m_WidgetPosition[86], 4116, (HIDMapping)0);
    m_pWidgets[130] = MakeWidget(0xa8, touchext::Ctor_CWidgetRegion, "", m_WidgetPosition[87], 4116, (HIDMapping)0);
    m_pWidgets[131] = MakeWidget(0xa8, touchext::Ctor_CWidgetRegion, "", m_WidgetPosition[88], 4116, (HIDMapping)0);
    m_pWidgets[132] = MakeWidget(0xa8, touchext::Ctor_CWidgetRegion, "", m_WidgetPosition[89], 4116, (HIDMapping)0);
    m_pWidgets[133] = MakeWidget(0xa8, touchext::Ctor_CWidgetRegion, "", m_WidgetPosition[90], 4116, (HIDMapping)0);
    m_pWidgets[134] = MakeWidget(0x1f0, touchext::Ctor_CWidgetButtonAnimated, "PokerButton", "PokerButtonPressed", m_WidgetPosition[91], 0, 15380, "EXIT", (HIDMapping)56);
    m_pWidgets[123] = MakeWidget(0x1f0, touchext::Ctor_CWidgetButtonAnimated, "PokerButton", "PokerButtonPressed", m_WidgetPosition[92], 0, 7188, "VP21", (HIDMapping)56);
    m_pWidgets[121]->m_fFadeRate = 9999.900390625f;
    m_pWidgets[122]->m_fFadeRate = 9999.900390625f;
    m_pWidgets[124]->m_fFadeRate = 9999.900390625f;
    m_pWidgets[125]->m_fFadeRate = 9999.900390625f;
    m_pWidgets[126]->m_fFadeRate = 9999.900390625f;
    m_pWidgets[127]->m_fFadeRate = 9999.900390625f;
    m_pWidgets[128]->m_fFadeRate = 9999.900390625f;
    m_pWidgets[123]->m_fFadeRate = 9999.900390625f;
    m_pWidgets[134]->m_fFadeRate = 9999.900390625f;
    m_pWidgets[135] = MakeWidget(0xa8, touchext::Ctor_CWidgetRegion, m_pszWidgetTextures[135], m_WidgetPosition[93], 4116, (HIDMapping)0);
    m_pWidgets[136] = MakeWidget(0xa8, touchext::Ctor_CWidgetRegion, m_pszWidgetTextures[136], m_WidgetPosition[94], 4116, (HIDMapping)0);
    m_pWidgets[137] = MakeWidget(0xa8, touchext::Ctor_CWidgetRegion, m_pszWidgetTextures[137], m_WidgetPosition[95], 4116, (HIDMapping)0);
    m_pWidgets[138] = MakeWidget(0xa8, touchext::Ctor_CWidgetRegion, m_pszWidgetTextures[138], m_WidgetPosition[96], 4116, (HIDMapping)0);
    m_pWidgets[139] = MakeWidget(0xa8, touchext::Ctor_CWidgetRegion, m_pszWidgetTextures[139], m_WidgetPosition[97], 4116, (HIDMapping)0);
    m_pWidgets[140] = MakeWidget(0xa8, touchext::Ctor_CWidgetRegion, m_pszWidgetTextures[140], m_WidgetPosition[98], 4116, (HIDMapping)0);
    m_pWidgets[141] = MakeWidget(0xa8, touchext::Ctor_CWidgetRegion, m_pszWidgetTextures[141], m_WidgetPosition[99], 4116, (HIDMapping)0);
    m_pWidgets[142] = MakeWidget(0xa8, touchext::Ctor_CWidgetRegion, m_pszWidgetTextures[142], m_WidgetPosition[100], 4116, (HIDMapping)0);
    m_pWidgets[143] = MakeWidget(0xa8, touchext::Ctor_CWidgetRegion, m_pszWidgetTextures[143], m_WidgetPosition[101], 4116, (HIDMapping)0);
    m_pWidgets[144] = MakeWidget(0xa8, touchext::Ctor_CWidgetRegion, m_pszWidgetTextures[144], m_WidgetPosition[102], 4116, (HIDMapping)0);
    m_pWidgets[145] = MakeWidget(0xa8, touchext::Ctor_CWidgetRegion, m_pszWidgetTextures[145], m_WidgetPosition[103], 4116, (HIDMapping)0);
    m_pWidgets[146] = MakeWidget(0xa8, touchext::Ctor_CWidgetRegion, m_pszWidgetTextures[146], m_WidgetPosition[104], 4116, (HIDMapping)0);
    m_pWidgets[147] = MakeWidget(0xa8, touchext::Ctor_CWidgetRegion, m_pszWidgetTextures[147], m_WidgetPosition[105], 4116, (HIDMapping)0);
    m_pWidgets[148] = MakeWidget(0xa8, touchext::Ctor_CWidgetRegion, m_pszWidgetTextures[148], m_WidgetPosition[106], 4116, (HIDMapping)0);
    m_pWidgets[149] = MakeWidget(0x1f0, touchext::Ctor_CWidgetButtonAnimated, "", "", m_WidgetPosition[107], 0, 15380, "EXIT", (HIDMapping)57);
    m_pWidgets[150] = MakeWidget(0xa8, touchext::Ctor_CWidgetMap, m_pszWidgetTextures[150], m_WidgetPosition[108]);
    m_pWidgets[157] = MakeWidget(0xa8, touchext::Ctor_CWidgetRegionResponse, m_pszWidgetTextures[157], m_WidgetPosition[109]);
    m_pWidgets[160] = MakeWidget(0xd8, touchext::Ctor_CWidgetPlayerInfo, m_pszWidgetTextures[160], m_WidgetPosition[112]);
    m_pWidgets[161] = MakeWidget(0xb0, touchext::Ctor_CWidgetRadar, m_pszWidgetTextures[161], m_WidgetPosition[113]);
    m_pWidgets[162] = MakeWidget(0x20d8, touchext::Ctor_CWidgetHelpText, m_pszWidgetTextures[162], m_WidgetPosition[114]);
    delete m_pWidgets[164];
    m_pWidgets[164] = nullptr;
    m_pWidgets[164] = MakeWidget(0x108, touchext::Ctor_CWidgetThumbCircle, m_pszWidgetTextures[164], m_WidgetPosition[35]);
    delete m_pWidgets[163];
    m_pWidgets[163] = nullptr;
    m_pWidgets[163] = MakeWidget(0xd0, touchext::Ctor_CWidgetTapMeter, m_pszWidgetTextures[163], m_WidgetPosition[36]);
    m_pWidgets[166] = MakeWidget(0xa8, touchext::Ctor_CWidgetRegionSwipeRadio, m_pszWidgetTextures[166], m_WidgetPosition[117]);
    m_pWidgets[167] = MakeWidget(0xc8, touchext::Ctor_CWidgetRegionMove, m_pszWidgetTextures[167], m_WidgetPosition[118]);
    m_pWidgets[169] = MakeWidget(0xa8, touchext::Ctor_CWidgetRegionBasketBallJump, m_pszWidgetTextures[169], m_WidgetPosition[119]);
    m_pWidgets[174] = MakeWidget(0xa8, touchext::Ctor_CWidgetRegion, m_pszWidgetTextures[174], m_WidgetPosition[112], 0, (HIDMapping)0);
    m_pWidgets[175] = MakeWidget(0xa8, touchext::Ctor_CWidgetRegionLook, m_pszWidgetTextures[175], m_WidgetPosition[123]);
    m_pWidgets[176] = MakeWidget(0xa8, touchext::Ctor_CWidgetMissionTimers, m_pszWidgetTextures[176], m_WidgetPosition[124]);
    m_pWidgets[177] = MakeWidget(0xb8, touchext::Ctor_CWidgetRacing, m_pszWidgetTextures[177], m_WidgetPosition[125]);
    m_pWidgets[178] = MakeWidget(0x660, touchext::Ctor_CWidgetRaceResults, m_pszWidgetTextures[178], m_WidgetPosition[126]);
    m_pWidgets[179] = MakeWidget(0x7f8, touchext::Ctor_CWidgetHorseResults, m_pszWidgetTextures[179], m_WidgetPosition[127]);
    m_pWidgets[180] = MakeWidget(0x558, touchext::Ctor_CWidgetWager, m_pszWidgetTextures[180], m_WidgetPosition[128]);
    m_pWidgets[181] = MakeWidget(0x2c0, touchext::Ctor_CWidgetPool, m_pszWidgetTextures[181], m_WidgetPosition[129]);
    m_pWidgets[183] = MakeWidget(0xa8, touchext::Ctor_CWidgetVitalStats, m_pszWidgetTextures[183], m_WidgetPosition[131]);
    m_pWidgets[184] = MakeWidget(0xb8, touchext::Ctor_CWidgetRouletteSpin);
    m_pWidgets[182] = MakeWidget(0xd0, touchext::Ctor_CWidgetInfoFrame, m_pszWidgetTextures[182], m_WidgetPosition[130]);
    m_pWidgets[33] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[33], m_WidgetPosition[15], 1, 64, (HIDMapping)1);
    m_pWidgets[185] = MakeWidget(0xa8, touchext::Ctor_CWidgetRegion, m_pszWidgetTextures[185], m_WidgetPosition[133], 4, (HIDMapping)62);
    m_pWidgets[186] = MakeWidget(0xa8, touchext::Ctor_CWidgetRegion, m_pszWidgetTextures[186], m_WidgetPosition[134], 4, (HIDMapping)63);
    m_pWidgets[187] = MakeWidget(0xc8, touchext::Ctor_CWidgetButton, m_pszWidgetTextures[187], m_WidgetPosition[14], 1, 3072, (HIDMapping)1);
    m_pWidgets[188] = MakeWidget(0xa8, touchext::Ctor_CWidgetRegion, m_pszWidgetTextures[188], m_WidgetPosition[135], 0, (HIDMapping)0);
    m_pWidgets[189] = MakeWidget(0xb0, touchext::Ctor_CWidgetSaveNotification, m_pszWidgetTextures[189], m_WidgetPosition[136]);
    m_pWidgets[159] = MakeWidget(0xc0, touchext::Ctor_CWidgetReplay, m_pszWidgetTextures[159], m_WidgetPosition[137]);
    SetupLayoutObjects();
    SetupSteeringMode();
    touchext::TexDB_Unregister(db);
}

TextureDatabaseRuntime* CTouchInterface::LoadTextureDB() { // 0x36ED14
    TextureDatabaseRuntime* db =
        touchext::TexDB_GetDatabase("mobile");
    touchext::TexDB_Register(db);
    return db;
}

void CTouchInterface::DeleteAll() { // 0x36ED44
    for (int32 i = 0; i < NUM_WIDGETS; i++)
        DeleteSlot(i);
}

void CTouchInterface::CreateThumbCircleWidget() { // 0x36ED8C
    DeleteSlot(WIDGET_THUMB_CIRCLE);
    m_pWidgets[WIDGET_THUMB_CIRCLE] = MakeWidget(
        0x108, touchext::Ctor_CWidgetThumbCircle,
        m_pszWidgetTextures[WIDGET_THUMB_CIRCLE],
        m_WidgetPosition[WIDGET_POSITION_THUMB_CIRCLE]);
}

void CTouchInterface::CreateTapMeterWidget() { // 0x36EDF4
    DeleteSlot(WIDGET_TAP_METER);
    m_pWidgets[WIDGET_TAP_METER] = MakeWidget(
        0xd0, touchext::Ctor_CWidgetTapMeter,
        m_pszWidgetTextures[WIDGET_TAP_METER],
        m_WidgetPosition[WIDGET_POSITION_TAP_METER]);
}

void CTouchInterface::SetupLayoutObjects() { // 0x36EE5C
    DeleteSlot(WIDGET_ACCELERATE);
    DeleteSlot(WIDGET_BUTTON_CROUCH);
    DeleteSlot(WIDGET_BUTTON_SWIM);
    DeleteSlot(WIDGET_BUTTON_SPRINT);
    DeleteSlot(WIDGET_DRIVE_HYBRID);
    DeleteSlot(WIDGET_SPRINT);
    TextureDatabaseRuntime* db =
        touchext::TexDB_GetDatabase("mobile");
    touchext::TexDB_Register(db);
    int32 layout = TouchLayoutSetting();
    if (layout == 1) { // TL_ADAPTED (INFERENSI name)
        m_pWidgets[WIDGET_DRIVE_HYBRID] = MakeWidget(
            0xb8, touchext::Ctor_CWidgetRegionDriveHybrid,
            m_pszWidgetTextures[WIDGET_DRIVE_HYBRID],
            m_WidgetPosition[WIDGET_POSITION_DRIVE]);
        m_pWidgets[WIDGET_SPRINT] = MakeWidget(
            0xc0, touchext::Ctor_CWidgetRegionSprint,
            m_pszWidgetTextures[WIDGET_SPRINT],
            m_WidgetPosition
                [WIDGET_POSITION_SPRINT_AND_BASKETBALL_JUMP]);
    } else if (layout == 0) { // TL_CLASSIC (INFERENSI name)
        m_pWidgets[WIDGET_ACCELERATE] = MakeWidget(
            0xc8, touchext::Ctor_CWidgetButton,
            m_pszWidgetTextures[WIDGET_ACCELERATE],
            m_WidgetPosition[WIDGET_POSITION_ACCELERATE], 1u, 0x40u,
            HID_MAPPING_ACCELERATE);
        m_pWidgets[WIDGET_BUTTON_SWIM] = MakeWidget(
            0xc8, touchext::Ctor_CWidgetButtonSwim,
            m_pszWidgetTextures[WIDGET_BUTTON_SWIM],
            m_WidgetPosition[WIDGET_POSITION_BUTTON_SPRINT_AND_SWIM]);
        m_pWidgets[WIDGET_BUTTON_SPRINT] = MakeWidget(
            0xc8, touchext::Ctor_CWidgetButtonSprint,
            m_pszWidgetTextures[WIDGET_BUTTON_SPRINT],
            m_WidgetPosition[WIDGET_POSITION_BUTTON_SPRINT_AND_SWIM]);
    }
    // Other layout values create nothing (TERAMATI).
    touchext::TexDB_Unregister(db);
}

void CTouchInterface::SetupSteeringMode() { // 0x36F018
    void* ped = touchext::FindPlayerPed(-1);
    if (!ped)
        return;
    int32 mode = touchext::CPad_GetSteeringMode(
        touchext::CPlayerPed_GetPadFromPlayer(ped));
    // Already-built check (TERAMATI): mode 1 needs widget 5,
    // mode 0 widget 172, mode 2 widget 173; any other mode, or
    // the needed widget present, returns without rebuilding.
    if (mode == 1 && m_pWidgets[WIDGET_VEHICLE_STEER_LEFT])
        return;
    if (mode == 0 && m_pWidgets[WIDGET_VEHICLE_STEER_ANALOG])
        return;
    if (mode == 2 && m_pWidgets[WIDGET_VEHICLE_FLICK])
        return;
    if (mode != 0 && mode != 1 && mode != 2)
        return;
    TextureDatabaseRuntime* db =
        touchext::TexDB_GetDatabase("mobile");
    touchext::TexDB_Register(db);
    DeleteSlot(WIDGET_VEHICLE_STEER_LEFT);
    DeleteSlot(WIDGET_VEHICLE_STEER_RIGHT);
    DeleteSlot(WIDGET_VEHICLE_STEER_ANALOG);
    DeleteSlot(WIDGET_VEHICLE_FLICK);
    if (mode == 1) {
        m_pWidgets[WIDGET_VEHICLE_STEER_LEFT] = MakeWidget(
            0xc8, touchext::Ctor_CWidgetButton,
            m_pszWidgetTextures[WIDGET_VEHICLE_STEER_LEFT],
            m_WidgetPosition[WIDGET_POSITION_VEHICLE_STEER_LEFT], 1u,
            0x40u, HID_MAPPING_VEHICLE_STEER_LEFT);
        m_pWidgets[WIDGET_VEHICLE_STEER_RIGHT] = MakeWidget(
            0xc8, touchext::Ctor_CWidgetButton,
            m_pszWidgetTextures[WIDGET_VEHICLE_STEER_RIGHT],
            m_WidgetPosition[WIDGET_POSITION_VEHICLE_STEER_RIGHT],
            1u, 0x40u, HID_MAPPING_VEHICLE_STEER_RIGHT);
    } else if (mode == 0) {
        m_pWidgets[WIDGET_VEHICLE_STEER_ANALOG] = MakeWidget(
            0xc0, touchext::Ctor_CWidgetRegionSteer,
            m_pszWidgetTextures[WIDGET_VEHICLE_STEER_ANALOG],
            m_WidgetPosition[WIDGET_POSITION_VEHICLE_STEER_ANALOG]);
    } else { // mode == 2
        m_pWidgets[WIDGET_VEHICLE_FLICK] = MakeWidget(
            0xb0, touchext::Ctor_CWidgetRegionFlick,
            m_pszWidgetTextures[WIDGET_VEHICLE_FLICK],
            m_WidgetPosition[WIDGET_POSITION_VEHICLE_FLICK]);
    }
    touchext::TexDB_Unregister(db);
}

void CTouchInterface::UnloadTextureDB(
    TextureDatabaseRuntime* db) { // 0x36F1F4
    touchext::TexDB_Unregister(db);
}

void CTouchInterface::RepositionAdjustableWidgets() { // 0x36F1F8
    // (widget, position) pairs TERAMATI from rodata 0x73BA00.
    static int32 const kPairs[][2] = {
        {0, 0},   {14, 0},  {73, 0},  {1, 14},  {15, 14},
        {19, 14}, {20, 14}, {21, 15}, {33, 15}, {22, 16},
        {29, 17}, {25, 38}, {28, 38}, {42, 38}, {68, 38},
        {69, 38}, {71, 38}, {70, 38}, {72, 38}, {66, 38},
        {2, 2},   {3, 4},   {4, 12},  {23, 12}, {45, 12},
        {47, 12}, {67, 12}, {50, 5},  {5, 5},   {51, 6},
        {6, 6},   {7, 7},   {18, 13}, {16, 10}, {26, 10},
        {17, 11}, {27, 11}, {11, 1},  {13, 1},  {12, 110},
        {24, 1},  {30, 1},  {44, 1},  {46, 1},  {34, 3},
        {31, 3},  {8, 9},   {9, 9},   {10, 9},
    };
    for (auto const& pair : kPairs) {
        CWidget* w = m_pWidgets[pair[0]];
        if (!w)
            continue;
        WidgetPosition const& pos = m_WidgetPosition[pair[1]];
        w->m_fOriginX = pos.m_fOriginX;
        w->m_fOriginY = pos.m_fOriginY;
        w->m_fScaleX = pos.m_fScaleX;
        w->m_fScaleY = pos.m_fScaleY;
    }
}

void CTouchInterface::Clear() { // 0x36F374
    // Despite the name this is the per-frame touch processing
    // (TERAMATI).
    CWidget::UpdateTiming();
    if (m_nMaxTouches == 0) {
        CWidget::SetPinchZoomWidget(nullptr);
        m_bPinchZoom = false;
        for (int32 i = 0; i < NUM_WIDGETS; i++)
            if (m_pWidgets[i])
                m_pWidgets[i]->DecrementFrameCount();
        return;
    }
    for (int32 i = 0;; i++) {
        int32 button = touchext::LIB_PointerGetButton(i, 0);
        int32 x = 0, y = 0;
        touchext::LIB_PointerGetCoordinates(i, &x, &y, nullptr);
        CVector2D oldPos = m_vecCachedPos[i];
        CVector2D newPos((float)x, (float)y);
        CVector2D delta(0.0f, 0.0f);
        // Delta rules (TERAMATI): zero when the old position is
        // (0,0), when button == 2, or when both new coords are
        // 0 (with the exact short-circuit order of the original
        // the result is the same).
        if (!(oldPos.x == 0.0f && oldPos.y == 0.0f) && button != 2 &&
            !(x == 0 && y == 0))
            delta = CVector2D(newPos.x - oldPos.x,
                              newPos.y - oldPos.y);
        m_vecCachedPos[i] = newPos;
        m_vecCachedDelta[i] = delta;
        // Loop bound is re-read and compared unsigned (TERAMATI).
        if ((uint32)(i + 1) >= (uint32)m_nMaxTouches)
            break;
    }
    if (m_nMaxTouches < 1) {
        CWidget::SetPinchZoomWidget(nullptr);
        m_bPinchZoom = false;
        for (int32 i = 0; i < NUM_WIDGETS; i++)
            if (m_pWidgets[i])
                m_pWidgets[i]->DecrementFrameCount();
        return;
    }
    // Releases.
    for (int32 i = 0; i < m_nMaxTouches; i++) {
        CWidget::SetReleasedWidget(i, nullptr);
        CWidget::SetSwipedWidget(i, nullptr);
        bool down = (touchext::LIB_PointerGetButton(i, 0) | 1) == 3;
        if (down || !m_bTouchDown[i])
            continue;
        for (int32 j = 0; j < NUM_WIDGETS; j++) {
            CWidget* w = m_pWidgets[j];
            if (!w || !w->m_bEnabled ||
                w != CWidget::m_pInitialTouchWidget[i])
                continue;
            if (w->CoordsAreInsideWidget(m_vecCachedPos[i], true) ||
                (w->m_nFlags & 0x100))
                CWidget::SetReleasedWidget(i, w);
            if (w->m_nFlags & 0x8)
                break;
        }
        for (int32 j = 0; j < NUM_WIDGETS; j++) {
            CWidget* w = m_pWidgets[j];
            if (!w || !w->m_bEnabled ||
                w != CWidget::m_pInitialTouchWidget[i])
                continue;
            CVector2D anchor = CWidget::m_vecTouchAnchor[i];
            if (std::fabs(m_vecCachedPos[i].x - anchor.x) >
                    CWidget::SWIPE_DISTANCE ||
                std::fabs(m_vecCachedPos[i].y - anchor.y) >
                    CWidget::SWIPE_DISTANCE)
                CWidget::SetSwipedWidget(i, w);
            if (w->m_nFlags & 0x8)
                break;
        }
        CWidget::SetInitialTouchWidget(i, nullptr);
        m_bTouchDown[i] = false;
    }
    if (m_nMaxTouches < 1) {
        CWidget::SetPinchZoomWidget(nullptr);
        m_bPinchZoom = false;
        for (int32 i = 0; i < NUM_WIDGETS; i++)
            if (m_pWidgets[i])
                m_pWidgets[i]->DecrementFrameCount();
        return;
    }
    // Presses.
    for (int32 i = 0; i < m_nMaxTouches; i++) {
        bool down = (touchext::LIB_PointerGetButton(i, 0) | 1) == 3;
        if (!down || m_bTouchDown[i])
            continue;
        CWidget::m_vecTouchAnchor[i] = m_vecCachedPos[i];
        CWidget* found = nullptr;
        for (int32 j = 0; j < NUM_WIDGETS; j++) {
            CWidget* w = m_pWidgets[j];
            if (!w || !w->m_bEnabled ||
                !w->CoordsAreInsideWidget(m_vecCachedPos[i], false))
                continue;
            found = w;
            CWidget::SetInitialTouchWidget(i, w);
            if (w->m_nFlags & 0x8)
                break;
        }
        if (!found || !found->IsButton()) {
            // Nearest enabled button whose padded rect contains
            // the touch (TERAMATI; centre distance squared, the
            // original uses a fused multiply-subtract).
            float best = 99999.8984375f;
            for (int32 j = 0; j < NUM_WIDGETS; j++) {
                CWidget* w = m_pWidgets[j];
                if (!w || !w->m_bEnabled || !w->IsButton() ||
                    !w->CoordsAreInsideWidget(m_vecCachedPos[i],
                                              true))
                    continue;
                float cx = (w->m_RectScreen.left +
                            w->m_RectScreen.right) *
                           0.5f;
                float cy = (w->m_RectScreen.top +
                            w->m_RectScreen.bottom) *
                           0.5f;
                float dx = m_vecCachedPos[i].x - cx;
                float dy = m_vecCachedPos[i].y - cy;
                float dist2 = dx * dx + dy * dy;
                if (dist2 < best) {
                    CWidget::SetInitialTouchWidget(i, w);
                    best = dist2;
                }
            }
        }
        m_bTouchDown[i] = true;
    }
    // Pinch zoom. Quirk (TERAMATI): the touch count is computed
    // twice; the second computation can skip clearing an
    // existing pinch state.
    if (GetNumTouches() < 2) {
        CWidget::SetPinchZoomWidget(nullptr);
        m_bPinchZoom = false;
    } else if (GetNumTouches() >= 2 && !m_bPinchZoom) {
        for (int32 j = 0; j < NUM_WIDGETS; j++) {
            CWidget* w = m_pWidgets[j];
            if (!w || !w->m_bEnabled ||
                !w->CoordsAreInsideWidget(m_vecCachedPos[0], false) ||
                !w->CoordsAreInsideWidget(m_vecCachedPos[1], false))
                continue;
            CWidget::SetPinchZoomWidget(w);
            if (w->m_nFlags & 0x8)
                break;
        }
        // Set even when no widget matched (TERAMATI).
        m_bPinchZoom = true;
    }
    for (int32 i = 0; i < NUM_WIDGETS; i++)
        if (m_pWidgets[i])
            m_pWidgets[i]->DecrementFrameCount();
}

bool CTouchInterface::IsTouchDown(int32 index) { // 0x36F9A4
    return (touchext::LIB_PointerGetButton(index, 0) | 1) == 3;
}

CVector2D CTouchInterface::GetTouchPosition(int32 index) { // 0x36F9C8
    return m_vecCachedPos[index]; // no bounds check (TERAMATI)
}

int32 CTouchInterface::GetNumTouches() { // 0x36F9DC
    int32 count = 0;
    for (int32 i = 0; i < m_nMaxTouches; i++)
        count += m_bTouchDown[i] ? 1 : 0;
    return count;
}

void CTouchInterface::Update() { // 0x36FA74
    SetupSteeringMode();
    if (touchdetail::GetPad(0)->DisablePlayerControls) {
        for (int32 i = 0; i < NUM_WIDGETS; i++) {
            CWidget* w = m_pWidgets[i];
            if (w && !(w->m_nFlags & 0x4))
                w->SetEnabled(false);
        }
    }
    for (int32 i = 0; i < NUM_WIDGETS; i++)
        if (m_pWidgets[i])
            m_pWidgets[i]->Update();
    touchext::CTapEffect_UpdateAll();
    touchext::CHoldEffect_UpdateAll();
}

void CTouchInterface::DrawAll(bool alt) { // 0x36FB00
    if (touchext::ms_bTakePhoto)
        return;
    if (*reinterpret_cast<int32*>(touchext::gMobileMenu + 0x24) != 0)
        return;
    if (*reinterpret_cast<void**>(touchext::gMobileMenu + 0x30) !=
        nullptr)
        return;
    for (int32 i = 0; i < NUM_WIDGETS; i++) {
        CWidget* w = m_pWidgets[i];
        if (!w)
            continue;
        CHID::currentInstanceIndex = 0;
        bool replaced = CHID::Replaces(w->m_HIDMapping);
        if (!replaced) {
            CHID::currentInstanceIndex = 1;
            replaced = CHID::Replaces(w->m_HIDMapping);
            CHID::currentInstanceIndex = 0;
        }
        // TERAMATI: a HID-replaced widget needs flag bit 10 to
        // be considered at all; then bit 4 must equal `alt`.
        if (replaced && !(w->m_nFlags & 0x400))
            continue;
        if (((w->m_nFlags >> 4) & 1) == (uint32)(alt ? 1 : 0))
            w->Draw();
        w->m_bCachedEnabled = w->m_bEnabled;
    }
    if (!alt) {
        touchext::CTapEffect_DrawAll();
        touchext::CHoldEffect_DrawAll();
    }
    CWidget::DrawTitleSafeArea();
}

void CTouchInterface::VisualizeAll(bool force) { // 0x36FC04
    // Quirk (TERAMATI): widget 0 is never visualized.
    for (int32 i = NUM_WIDGETS - 1; i >= 1; i--) {
        CWidget* w = m_pWidgets[i];
        if (w && (w->m_bEnabled || force))
            w->Visualize();
    }
}

bool CTouchInterface::IsTouched(WidgetIDs id, CVector2D* coords,
                                int32 priority) { // 0x36FC60
    CWidget* w = m_pWidgets[id];
    if (WidgetBlocked(w))
        return false;
    ApplyPriority(w, priority);
    return w->IsTouched(coords);
}

bool CTouchInterface::IsReleased(WidgetIDs id, CVector2D* coords,
                                 int32 priority) { // 0x36FD1C
    CWidget* w = m_pWidgets[id];
    if (WidgetBlocked(w))
        return false;
    ApplyPriority(w, priority);
    return w->IsReleased(coords);
}

bool CTouchInterface::IsPinchZooming(WidgetIDs id, CVector2D* coords,
                                     int32 priority) { // 0x36FDD8
    CWidget* w = m_pWidgets[id];
    if (WidgetBlocked(w))
        return false;
    ApplyPriority(w, priority);
    return w->IsPinchZooming(coords);
}

bool CTouchInterface::IsSwipedLeft(WidgetIDs id,
                                   int32 priority) { // 0x36FE94
    CWidget* w = m_pWidgets[id];
    if (WidgetBlocked(w))
        return false;
    ApplyPriority(w, priority);
    return w->IsSwipedLeft();
}

bool CTouchInterface::IsSwipedRight(WidgetIDs id,
                                    int32 priority) { // 0x36FF3C
    CWidget* w = m_pWidgets[id];
    if (WidgetBlocked(w))
        return false;
    ApplyPriority(w, priority);
    return w->IsSwipedRight();
}

bool CTouchInterface::IsSwipedUp(WidgetIDs id,
                                 int32 priority) { // 0x36FFE4
    CWidget* w = m_pWidgets[id];
    if (WidgetBlocked(w))
        return false;
    ApplyPriority(w, priority);
    return w->IsSwipedUp();
}

bool CTouchInterface::IsHeldDown(WidgetIDs id,
                                 int32 priority) { // 0x37008C
    CWidget* w = m_pWidgets[id];
    if (WidgetBlocked(w))
        return false;
    ApplyPriority(w, priority);
    return w->IsHeldDown();
}

bool CTouchInterface::IsSwipedDown(WidgetIDs id,
                                   int32 priority) { // 0x370134
    CWidget* w = m_pWidgets[id];
    if (WidgetBlocked(w))
        return false;
    ApplyPriority(w, priority);
    return w->IsSwipedDown();
}

void CTouchInterface::ClearTapHistory(WidgetIDs id) { // 0x3701DC
    if (m_pWidgets[id])
        m_pWidgets[id]->ClearTapHistory();
}

void CTouchInterface::DrawHelpIcon(char const* name, float x, float y,
                                   float scale,
                                   int32 alpha) { // 0x3701F4
    if (!name)
        return;
    // Font colour bytes (INFERENSI); all zero suppresses icons.
    if (((touchext::fontRenderState[0x14] |
          touchext::fontRenderState[0x15] |
          touchext::fontRenderState[0x16]) &
         0xff) == 0)
        return;
    char buf[256];
    buf[0] = '\0';
    char const* p = std::strstr(name, "widget");
    if (p) {
        char const* tilde = std::strchr(p, '~');
        if (tilde) {
            std::size_t len = (std::size_t)(tilde - p);
            std::strncpy(buf, p, len);
            buf[len] = '\0';
        }
    }
    if (std::strlen(buf) == 0)
        return;
    // Mapping table in the original strcasecmp check order
    // (TERAMATI). Kind: TEX = explicit texture, HID = explicit
    // HID mapping, WID = widget id, SPECIAL = layout-dependent.
    enum Kind { TEX, HID, WID, SPECIAL };
    struct Entry {
        char const* name;
        Kind kind;
        int32 value;
        char const* texture;
    };
    static Entry const kEntries[] = {
{"widget_explicit_bicycle", TEX, 5, "hud_bicycle"},
{"widget_explicit_extinguisher", TEX, 1, "hud_extinguisher"},
{"widget_explicit_punch", TEX, 1, "punch"},
{"widget_explicit_throw", TEX, 1, "hud_throw"},
{"widget_explicit_detonator", TEX, 1, "hud_detonator"},
{"widget_explicit_shoot", TEX, 1, "shoot"},
{"widget_explicit_NVG", TEX, 1, "goggles"},
{"widget_explicit_prev_weapon", HID, 16, nullptr},
{"widget_explicit_next_weapon", HID, 15, nullptr},
{"widget_explicit_look_back_keyboard", HID, 21, nullptr},
{"widget_explicit_flight_ascend", HID, 86, nullptr},
{"widget_explicit_flight_descend", HID, 87, nullptr},
{"widget_explicit_flight_primary_attack", HID, 88, nullptr},
{"widget_explicit_flight_secondary_attack", HID, 89, nullptr},
{"widget_explicit_camera_zoom_in", HID, 9, nullptr},
{"widget_explicit_camera_zoom_out", HID, 10, nullptr},
{"widget_explicit_bunny_hop", HID, 95, nullptr},
{"widget_explicit_accept", HID, 56, nullptr},
{"widget_explicit_look_x", HID, 28, nullptr},
{"widget_explicit_move_x", HID, 30, nullptr},
{"widget_explicit_take_cover_left", HID, 100, nullptr},
{"widget_explicit_take_cover_right", HID, 101, nullptr},
{"widget_explicit_alt_attack", HID, 98, nullptr},
{"widget_explicit_toggle_landing_gear", HID, 102, nullptr},
{"widget_explicit_jump", HID, 3, nullptr},
{"widget_explicit_crouch", HID, 4, nullptr},
{"widget_camera", WID, 18, nullptr},
{"widget_ped_move", WID, 167, nullptr},
{"widget_ped_move_left", WID, 167, nullptr},
{"widget_ped_move_right", WID, 167, nullptr},
{"widget_ped_move_up", WID, 167, nullptr},
{"widget_ped_move_down", WID, 167, nullptr},
{"widget_enter_car", WID, 0, nullptr},
{"widget_brake", WID, 3, nullptr},
{"widget_swipe_radio_up", WID, 166, nullptr},
{"widget_swipe_radio_down", WID, 166, nullptr},
{"widget_phone", WID, 8, nullptr},
{"widget_gift", WID, 9, nullptr},
{"widget_kiss", WID, 10, nullptr},
{"widget_attack", WID, 1, nullptr},
{"widget_swap_weapons", WID, 29, nullptr},
{"widget_player_info", WID, 160, nullptr},
{"widget_gang_follow", WID, 108, nullptr},
{"widget_look_left", WID, 175, nullptr},
{"widget_look_right", WID, 175, nullptr},
{"widget_gang_recruit", WID, 106, nullptr},
{"widget_gang_hold", WID, 109, nullptr},
{"widget_reply_yes", WID, 110, nullptr},
{"widget_reply_no", WID, 111, nullptr},
{"widget_black_jack_hit", WID, 93, nullptr},
{"widget_black_jack_stand", WID, 94, nullptr},
{"widget_black_jack_double", WID, 92, nullptr},
{"widget_black_jack_split", WID, 91, nullptr},
{"widget_mission_start", WID, 69, nullptr},
{"widget_mission_cancel", WID, 71, nullptr},
{"widget_mission_start_vigilante", WID, 70, nullptr},
{"widget_mission_cancel_vigilante", WID, 72, nullptr},
{"widget_minigame_start", WID, 73, nullptr},
{"widget_minigame_cancel", WID, 74, nullptr},
{"widget_skip_cutscene", WID, 41, nullptr},
{"widget_gambling_continue", WID, 90, nullptr},
{"widget_gambling_quit", WID, 89, nullptr},
{"widget_enter_targeting", WID, 19, nullptr},
{"widget_zoom_in", WID, 50, nullptr},
{"widget_zoom_out", WID, 51, nullptr},
{"widget_crane_up", WID, 44, nullptr},
{"widget_crane_down", WID, 45, nullptr},
{"widget_helicopter_magnet_up", WID, 46, nullptr},
{"widget_helicopter_magnet_down", WID, 47, nullptr},
{"widget_vc_shoot", WID, 21, nullptr},
{"widget_purchase", WID, 28, nullptr},
{"widget_race_left", WID, 52, nullptr},
{"widget_race_right", WID, 53, nullptr},
{"widget_store_buy", WID, 57, nullptr},
{"widget_roulette_up", WID, 58, nullptr},
{"widget_roulette_down", WID, 59, nullptr},
{"widget_roulette_left", WID, 60, nullptr},
{"widget_roulette_right", WID, 61, nullptr},
{"widget_place_bet", WID, 62, nullptr},
{"widget_remove_bet", WID, 63, nullptr},
{"widget_store_accept", WID, 54, nullptr},
{"widget_store_cancel", WID, 55, nullptr},
{"widget_store_back", WID, 56, nullptr},
{"widget_button_dive", WID, 33, nullptr},
{"widget_grab", WID, 66, nullptr},
{"widget_vehicle_bomb", WID, 25, nullptr},
{"widget_nitro", WID, 30, nullptr},
{"widget_magnet", WID, 67, nullptr},
{"widget_drop_item", WID, 15, nullptr},
{"widget_drop_crane", WID, 14, nullptr},
{"widget_vehicle_shoot_left", WID, 16, nullptr},
{"widget_vehicle_shoot_right", WID, 17, nullptr},
{"widget_vehicle_turret_left", WID, 26, nullptr},
{"widget_vehicle_turret_right", WID, 27, nullptr},
{"widget_horn", WID, 7, nullptr},
{"widget_stinger", WID, 68, nullptr},
{"widget_rocket", WID, 24, nullptr},
{"widget_basketball_shoot", WID, 87, nullptr},
{"widget_arcade_button", WID, 37, nullptr},
{"widget_arcade_power_off", WID, 38, nullptr},
{"widget_arcade_reset", WID, 39, nullptr},
{"widget_arcade_joystick", WID, 40, nullptr},
{"widget_train_next_station", WID, 42, nullptr},
{"widget_tap_meter_button", WID, 43, nullptr},
{"widget_handbrake", WID, 4, nullptr},
{"widget_auto_hydraulics", WID, 13, nullptr},
{"widget_radar", WID, 161, nullptr},
{"widget_rhythm_exit", WID, 102, nullptr},
{"widget_air_gun", WID, 23, nullptr},
{"widget_school_left", WID, 76, nullptr},
{"widget_school_right", WID, 77, nullptr},
{"widget_hydraulics", WID, 12, nullptr},
{"widget_gym_easier", WID, 48, nullptr},
{"widget_gym_harder", WID, 49, nullptr},
{"widget_school_continue", WID, 79, nullptr},
{"widget_school_exit", WID, 75, nullptr},
{"widget_itb_exit", WID, 149, nullptr},
{"widget_video_poker_exit", WID, 134, nullptr},
{"widget_thumb_circle", WID, 164, nullptr},
{"widget_accelerate", SPECIAL, 3608760, nullptr},
{"widget_button_swim", SPECIAL, 3608788, nullptr},
{"widget_sprint", SPECIAL, 3608804, nullptr},
{"widget_vehicle_steer_left", SPECIAL, 3608832, nullptr},
    };
    for (Entry const& entry : kEntries) {
        if (strcasecmp(buf, entry.name) != 0)
            continue;
        switch (entry.kind) {
        case TEX:
            touchext::CWidgetButton_DrawHelpIconExplicit(
                (HIDMapping)entry.value, entry.texture, x, y, scale,
                alpha);
            return;
        case HID:
            CHID::DrawHelpIcon(name, (HIDMapping)entry.value, x, y,
                               scale, alpha, false);
            return;
        case WID: {
            CWidget* w = m_pWidgets[entry.value];
            if (w)
                w->DrawHelpIcon(name, x, y, scale, alpha);
            return;
        }
        case SPECIAL: {
            // TERAMATI special cases at the end of the chain.
            int32 id;
            if (strcasecmp(buf, "widget_accelerate") == 0)
                id = TouchLayoutSetting() == 1 ? WIDGET_DRIVE_HYBRID
                                               : WIDGET_ACCELERATE;
            else if (strcasecmp(buf, "widget_button_swim") == 0)
                id = TouchLayoutSetting() == 1 ? WIDGET_SPRINT
                                               : WIDGET_BUTTON_SWIM;
            else if (strcasecmp(buf, "widget_sprint") == 0)
                id = TouchLayoutSetting() == 1 ? WIDGET_SPRINT
                                               : WIDGET_BUTTON_SPRINT;
            else // widget_vehicle_steer_left
                id = m_pWidgets[WIDGET_VEHICLE_STEER_LEFT]
                         ? WIDGET_VEHICLE_STEER_LEFT
                         : WIDGET_PED_MOVE;
            CWidget* w = m_pWidgets[id];
            if (w)
                w->DrawHelpIcon(name, x, y, scale, alpha);
            return;
        }
        }
    }
    // Last check in the original (TERAMATI): steer right falls
    // back to the ped-move widget when absent.
    if (strcasecmp(buf, "widget_vehicle_steer_right") == 0) {
        int32 id = m_pWidgets[WIDGET_VEHICLE_STEER_RIGHT]
                       ? WIDGET_VEHICLE_STEER_RIGHT
                       : WIDGET_PED_MOVE;
        CWidget* w = m_pWidgets[id];
        if (w)
            w->DrawHelpIcon(name, x, y, scale, alpha);
    }
}

bool CTouchInterface::IsDoubleTapped(WidgetIDs id, bool showEffect,
                                     int32 priority) { // 0x371120
    CWidget* w = m_pWidgets[id];
    if (WidgetBlocked(w))
        return false;
    ApplyPriority(w, priority);
    bool result = w->IsDoubleTapped();
    if (result && showEffect && !CHID::Implements(w->m_HIDMapping)) {
        // Intentionally leaked; the effect self-registers
        // (INFERENSI from the missing delete, TERAMATI).
        void* mem = ::operator new(0x38);
        touchext::CTapEffect_Ctor(
            mem, "hud_circle", m_vecCachedPos[w->m_nTouchIndex]);
    }
    return result;
}

float CTouchInterface::GetWidgetValue(WidgetIDs id) { // 0x371218
    CWidget* w = m_pWidgets[id];
    if (WidgetBlocked(w))
        return 0.0f;
    w->SetEnabled(true);
    return w->GetWidgetValue();
}

void CTouchInterface::GetWidgetValue2(WidgetIDs id, float* a,
                                      float* b) { // 0x371284
    if (!a || !b)
        return;
    CWidget* w = m_pWidgets[id];
    if (!w)
        return;
    if (touchdetail::GetPad(0)->DisablePlayerControls &&
        !(w->m_nFlags & 0x4)) {
        // Quirk (TERAMATI): outputs are zeroed but the call
        // still goes through.
        *a = 0.0f;
        *b = 0.0f;
    }
    w->SetEnabled(true);
    w->GetWidgetValue2(a, b);
}

void CTouchInterface::SetWidgetValue(WidgetIDs id,
                                     float value) { // 0x371320
    CWidget* w = m_pWidgets[id];
    if (WidgetBlocked(w))
        return;
    w->SetEnabled(true);
    w->SetWidgetValue(value);
}

void CTouchInterface::SetWidgetValue2(WidgetIDs id, float a,
                                      float b) { // 0x37139C
    CWidget* w = m_pWidgets[id];
    if (WidgetBlocked(w))
        return;
    w->SetEnabled(true);
    w->SetWidgetValue2(a, b);
}

void CTouchInterface::SetWidgetValue3(WidgetIDs id, float a, float b,
                                      float c) { // 0x371420
    CWidget* w = m_pWidgets[id];
    if (WidgetBlocked(w))
        return;
    w->SetEnabled(true);
    w->SetWidgetValue3(a, b, c);
}

void CTouchInterface::SetWidgetInfo(WidgetIDs id, char* name,
                                    float value, bool a, bool b,
                                    bool c, bool d,
                                    int32 type) { // 0x3714B8
    // No pad gate here (TERAMATI).
    CWidget* w = m_pWidgets[id];
    if (!w)
        return;
    w->SetEnabled(true);
    w->SetWidgetInfo(name, value, a, b, c, d, type);
}

void CTouchInterface::SetWidgetInfo2(WidgetIDs id, int32 a, int32 b,
                                     int32 c, int32 d, char* e,
                                     char* f) { // 0x371570
    CWidget* w = m_pWidgets[id];
    if (!w)
        return;
    w->SetEnabled(true);
    w->SetWidgetInfo2(a, b, c, d, e, f);
}

void CTouchInterface::SetWidgetTexture(WidgetIDs id,
                                       char* name) { // 0x371614
    CWidget* w = m_pWidgets[id];
    if (w)
        w->SetTexture(w->m_Sprite, name, true);
}

void CTouchInterface::SetEquippedItem(WidgetIDs id,
                                      int32 item) { // 0x37163C
    CWidget* w = m_pWidgets[id];
    if (w)
        w->SetEquippedItem(item);
}

void CTouchInterface::SetSliderRange(WidgetIDs id, float min,
                                     float max) { // 0x37165C
    CWidget* w = m_pWidgets[id];
    if (WidgetBlocked(w))
        return;
    w->SetEnabled(true);
    w->SetSliderRange(min, max);
}

void CTouchInterface::AddWidgetFlag(WidgetIDs id,
                                    int32 flag) { // 0x3716E0
    CWidget* w = m_pWidgets[id];
    if (w)
        w->m_nFlags |= (uint32)flag;
}

void CTouchInterface::RemoveWidgetFlag(WidgetIDs id,
                                       int32 flag) { // 0x371700
    CWidget* w = m_pWidgets[id];
    if (w)
        w->m_nFlags &= ~(uint32)flag;
}

void CTouchInterface::AddButtonFlag(WidgetIDs id,
                                    int32 flag) { // 0x371720
    CWidget* w = m_pWidgets[id];
    if (!w || !w->IsButton())
        return;
    // Button flags at +0xA4 (TERAMATI offset; member name
    // BELUM TERBUKTI).
    *reinterpret_cast<uint32*>(reinterpret_cast<char*>(w) + 0xA4) |=
        (uint32)flag;
}

void CTouchInterface::RemoveButtonFlag(WidgetIDs id,
                                       int32 flag) { // 0x37177C
    CWidget* w = m_pWidgets[id];
    if (!w || !w->IsButton())
        return;
    *reinterpret_cast<uint32*>(reinterpret_cast<char*>(w) + 0xA4) &=
        ~(uint32)flag;
}

bool CTouchInterface::GetWidgetPosition(WidgetIDs id, float& x,
                                        float& y, float& sx,
                                        float& sy) { // 0x3717D8
    CWidget* w = m_pWidgets[id];
    if (!w)
        return false;
    x = w->m_fOriginX;
    y = w->m_fOriginY;
    sx = w->m_fScaleX;
    sy = w->m_fScaleY;
    return true;
}

void CTouchInterface::GetWidgetPosition(WidgetPositionIDs id,
                                        float& x, float& y, float& sx,
                                        float& sy) { // 0x37182C
    WidgetPosition const& pos = m_WidgetPosition[id];
    x = pos.m_fOriginX;
    y = pos.m_fOriginY;
    sx = pos.m_fScaleX;
    sy = pos.m_fScaleY;
}

CVector2D CTouchInterface::GetTouchDelta(int32 index) { // 0x37185C
    return m_vecCachedDelta[index]; // no bounds check (TERAMATI)
}

void CTouchInterface::CreateListTextWidget(
    char const** list, int32 count, WidgetIDs id, bool a, bool b,
    bool c) { // 0x371870
    DeleteSlot(id);
    // Quirk (TERAMATI): car-cheats list is narrower.
    WidgetPosition pos(320.0f, 220.0f,
                       id == WIDGET_CAR_CHEATS ? 60.0f : 100.0f,
                       200.0f);
    m_pWidgets[id] = MakeWidget(0x12108,
                                touchext::Ctor_CWidgetListText,
                                m_pszWidgetTextures[id], pos, list,
                                count, a, b, c);
}

void CTouchInterface::CreateListTextWidget(
    char const** list, int32 count, WidgetIDs id,
    WidgetPosition& pos, bool a, bool b, bool c) { // 0x37194C
    DeleteSlot(id);
    m_pWidgets[id] = MakeWidget(0x12108,
                                touchext::Ctor_CWidgetListText,
                                m_pszWidgetTextures[id], pos, list,
                                count, a, b, c);
}

void CTouchInterface::CreateShopWidget(char const* title,
                                       char const** list,
                                       int32 count,
                                       WidgetPosition& pos,
                                       bool a) { // 0x3719FC
    DeleteSlot(WIDGET_SHOP);
    m_pWidgets[WIDGET_SHOP] = MakeWidget(
        0x12210, touchext::Ctor_CWidgetListShop, title,
        m_pszWidgetTextures[WIDGET_SHOP], pos, list, count, a);
}

void CTouchInterface::DeleteWidget(WidgetIDs id) { // 0x371AA0
    DeleteSlot(id);
}

void CTouchInterface::LoadAllTextureDBs() { // 0x371AE0
    touchext::TexDB_Register(touchext::TexDB_GetDatabase("mobile"));
    touchext::TexDB_Register(touchext::TexDB_GetDatabase("txd"));
}

void CTouchInterface::UnloadAllTextureDBs() { // 0x371B0C
    touchext::TexDB_Unregister(touchext::TexDB_GetDatabase("mobile"));
    touchext::TexDB_Unregister(touchext::TexDB_GetDatabase("txd"));
}

void CTouchInterface::DebugReload() { // 0x371B38
    touchext::CWidgetListShop_LoadFromFile();
    LoadTouchControls();
    CreateAll();
}

void CTouchInterface::MarketingHack(int32 value) { // 0x371B50
    for (int32 i = 0; i < NUM_WIDGETS; i++) {
        CWidget* w = m_pWidgets[i];
        if (w && w->m_nFrameCount >= 1)
            w->m_nFrameCount = value;
    }
}

bool CTouchInterface::AnyWidgetsUsingAltBack() { // 0x371B84
    for (int32 i = 0; i < NUM_WIDGETS; i++) {
        CWidget* w = m_pWidgets[i];
        if (w && w->GetEnabled() && (w->m_nFlags & 0x2000))
            return true;
    }
    return false;
}
