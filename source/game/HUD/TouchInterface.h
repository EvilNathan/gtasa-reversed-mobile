#pragma once

#include "../../core/Types.h"
#include "../Core/Range.h" // CVector2D

// CTouchInterface — FrontEnd/TouchInterface.cpp in the original
// (DWARF TouchInterface.h:35, byte_size 0x01, all-static class).
// All 56 ledger CTouchInterface symbols reimplemented in
// TouchInterface.cpp from the arm64 disassembly at
// 0x36C1B8..0x371BDC of the locked target build
// (SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device (no cloudphone/ADB in this batch).
//
// Layout, enum values and signatures are DWARF of the locked
// build (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// The four DWARF-declared methods with no symbol in the binary
// (GetWidget/GetWidgetPositionName/GetWidgetTextureName/
// IsSwiped) are defined inline below (INFERENSI: header-inline
// in the original).
//
// NOTE (integration/dedupe, coordinator):
// - HIDMapping / WidgetPosition / CRGBA / CRect / CSprite2d /
//   CWidget / CHID below are copies of the definitions in
//   HUD/Widget.h (which also carries a minimal CTouchInterface
//   declaration). Including this header next to Widget.h (or
//   Radar.h/MenuManager.h, which carry their own CRGBA/CRect/
//   CSprite2d) is a redefinition until the coordinator dedupes
//   them; the intended end state is Widget.h including this
//   header and dropping its minimal CTouchInterface.
// - Core/Cheat.cpp has a local minimal CTouchInterface +
//   WidgetPosition; Core/Pad.cpp and Core/Camera.cpp reach
//   CTouchInterface symbols through asm labels. Those will
//   collide/duplicate at integration; coordinator to dedupe.

enum HIDMapping {
    HID_MAPPING_UNKNOWN = 0,
    HID_MAPPING_ATTACK = 1,
    HID_MAPPING_SPRINT = 2,
    HID_MAPPING_JUMP = 3,
    HID_MAPPING_CROUCH = 4,
    HID_MAPPING_ENTER_CAR = 5,
    HID_MAPPING_BRAKE = 6,
    HID_MAPPING_HANDBRAKE = 7,
    HID_MAPPING_ACCELERATE = 8,
    HID_MAPPING_CAMERA_CLOSER = 9,
    HID_MAPPING_CAMERA_FARTHER = 10,
    HID_MAPPING_HORN = 11,
    HID_MAPPING_RADIO_PREV_STATION = 12,
    HID_MAPPING_RADIO_NEXT_STATION = 13,
    HID_MAPPING_VITAL_STATS = 14,
    HID_MAPPING_NEXT_WEAPON = 15,
    HID_MAPPING_PREV_WEAPON = 16,
    HID_MAPPING_RADAR = 17,
    HID_MAPPING_PED_LOOK_BACK = 18,
    HID_MAPPING_VEHICLE_LOOK_LEFT = 19,
    HID_MAPPING_VEHICLE_LOOK_RIGHT = 20,
    HID_MAPPING_VEHICLE_LOOK_BACK = 21,
    HID_MAPPING_MISSION_START_AND_CANCEL = 22,
    HID_MAPPING_MISSION_START_AND_CANCEL_VIGILANTE = 23,
    HID_MAPPING_VEHICLE_STEER_X = 24,
    HID_MAPPING_VEHICLE_STEER_Y = 25,
    HID_MAPPING_VEHICLE_STEER_LEFT = 26,
    HID_MAPPING_VEHICLE_STEER_RIGHT = 27,
    HID_MAPPING_LOOK_X = 28,
    HID_MAPPING_LOOK_Y = 29,
    HID_MAPPING_PED_MOVE_X = 30,
    HID_MAPPING_PED_MOVE_Y = 31,
    HID_MAPPING_AUTO_HYDRAULICS = 32,
    HID_MAPPING_SWAP_WEAPONS_AND_PURCHASE = 33,
    HID_MAPPING_WEAPON_ZOOM_IN = 34,
    HID_MAPPING_WEAPON_ZOOM_OUT = 35,
    HID_MAPPING_ENTER_AND_EXIT_TARGETING = 36,
    HID_MAPPING_VEHICLE_BOMB = 37,
    HID_MAPPING_TURRET_LEFT = 38,
    HID_MAPPING_TURRET_RIGHT = 39,
    HID_MAPPING_MAGNET = 40,
    HID_MAPPING_SKIP_CUTSCENE = 41,
    HID_MAPPING_GANG_RECRUIT = 42,
    HID_MAPPING_GANG_IGNORE = 43,
    HID_MAPPING_GANG_FOLLOW = 44,
    HID_MAPPING_GANG_HOLD_POSITION = 45,
    HID_MAPPING_RHYTHM_UP = 46,
    HID_MAPPING_RHYTHM_DOWN = 47,
    HID_MAPPING_RHYTHM_LEFT = 48,
    HID_MAPPING_RHYTHM_RIGHT = 49,
    HID_MAPPING_DROP_CRANE = 50,
    HID_MAPPING_DROP_ITEM = 51,
    HID_MAPPING_PHONE = 52,
    HID_MAPPING_NITRO = 53,
    HID_MAPPING_CRANE_UP = 54,
    HID_MAPPING_CRANE_DOWN = 55,
    HID_MAPPING_ACCEPT = 56,
    HID_MAPPING_CANCEL = 57,
    HID_MAPPING_GRAB = 58,
    HID_MAPPING_STINGER = 59,
    HID_MAPPING_MENU_DOWN = 60,
    HID_MAPPING_MENU_UP = 61,
    HID_MAPPING_MENU_LEFT = 62,
    HID_MAPPING_MENU_RIGHT = 63,
    HID_MAPPING_MENU_ACCEPT = 64,
    HID_MAPPING_MENU_BACK = 65,
    HID_MAPPING_MENU_MAP = 66,
    HID_MAPPING_ARCADE_BUTTON = 67,
    HID_MAPPING_ARCADE_POWER_OFF = 68,
    HID_MAPPING_ARCADE_RESET = 69,
    HID_MAPPING_ARCADE_JOYSTICK = 70,
    HID_MAPPING_GYM_ACTION = 71,
    HID_MAPPING_GYM_EASIER_LEVEL = 72,
    HID_MAPPING_GYM_HARDER_LEVEL = 73,
    HID_MAPPING_BLACK_JACK_SPLIT = 74,
    HID_MAPPING_BLACK_JACK_DOUBLE = 75,
    HID_MAPPING_BLACK_JACK_HIT = 76,
    HID_MAPPING_BLACK_JACK_STAND = 77,
    HID_MAPPING_PLACE_BET = 78,
    HID_MAPPING_REMOVE_BET = 79,
    HID_MAPPING_NEXT_TARGET = 80,
    HID_MAPPING_PREV_TARGET = 81,
    HID_MAPPING_WAYPOINT_BLIP = 82,
    HID_MAPPING_HELICOPTER_MAGNET_UP = 83,
    HID_MAPPING_HELICOPTER_MAGNET_DOWN = 84,
    HID_MAPPING_LOCK_HYDRAULICS = 85,
    HID_MAPPING_FLIGHT_ASCEND = 86,
    HID_MAPPING_FLIGHT_DESCEND = 87,
    HID_MAPPING_FLIGHT_PRIMARY_ATTACK = 88,
    HID_MAPPING_FLIGHT_SECONDARY_ATTACK = 89,
    HID_MAPPING_FLIGHT_ALT_LEFT = 90,
    HID_MAPPING_FLIGHT_ALT_RIGHT = 91,
    HID_MAPPING_FLIGHT_ALT_UP = 92,
    HID_MAPPING_FLIGHT_ALT_DOWN = 93,
    HID_MAPPING_BASKETBALL_SHOOT = 94,
    HID_MAPPING_BUNNY_HOP = 95,
    HID_MAPPING_MAP_ZOOM_IN = 96,
    HID_MAPPING_MAP_ZOOM_OUT = 97,
    HID_MAPPING_ALT_ATTACK = 98,
    HID_MAPPING_BLOCK = 99,
    HID_MAPPING_TAKE_COVER_LEFT = 100,
    HID_MAPPING_TAKE_COVER_RIGHT = 101,
    HID_MAPPING_TOGGLE_LANDING_GEAR = 102,
    HID_MAPPING_KISS = 103,
    HID_MAPPING_DANCING_UP = 104,
    HID_MAPPING_DANCING_DOWN = 105,
    HID_MAPPING_DANCING_LEFT = 106,
    HID_MAPPING_DANCING_RIGHT = 107,
    HID_MAPPING_REPLAY = 108,
    NUM_HID_MAPPINGS = 109,
};

struct WidgetPosition {
    float m_fOriginX; // 0x00
    float m_fOriginY; // 0x04
    float m_fScaleX;  // 0x08
    float m_fScaleY;  // 0x0C

    WidgetPosition() = default;
    WidgetPosition(WidgetPosition const&) = default;
    WidgetPosition& operator=(WidgetPosition const&) = default;
    WidgetPosition(float x, float y, float sx, float sy)
        : m_fOriginX(x), m_fOriginY(y), m_fScaleX(sx), m_fScaleY(sy) {}
};
VALIDATE_SIZE(WidgetPosition, 0x10);
VALIDATE_OFFSET(WidgetPosition, m_fOriginX, 0x0);
VALIDATE_OFFSET(WidgetPosition, m_fOriginY, 0x4);
VALIDATE_OFFSET(WidgetPosition, m_fScaleX, 0x8);
VALIDATE_OFFSET(WidgetPosition, m_fScaleY, 0xC);

// CRGBA minimal (size 4; user ctor+dtor like the original, so
// by-value arguments pass by invisible reference, TERAMATI).
class CRGBA {
public:
    uint8 r; // 0x00
    uint8 g; // 0x01
    uint8 b; // 0x02
    uint8 a; // 0x03

    CRGBA();
    CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_);
    ~CRGBA() {}
};
VALIDATE_SIZE(CRGBA, 0x4);
VALIDATE_OFFSET(CRGBA, r, 0x0);
VALIDATE_OFFSET(CRGBA, a, 0x3);

// CRect minimal (size 0x10).
class CRect {
public:
    float left = 1000000.0f;    // 0x00
    float top = -1000000.0f;    // 0x04
    float right = -1000000.0f;  // 0x08
    float bottom = 1000000.0f;  // 0x0C

    CRect() = default;
    CRect(float l, float t, float r, float b)
        : left(l), top(t), right(r), bottom(b) {}
};
VALIDATE_SIZE(CRect, 0x10);
VALIDATE_OFFSET(CRect, left, 0x0);
VALIDATE_OFFSET(CRect, bottom, 0xC);

// CSprite2d minimal (size 8, one texture pointer).
class CSprite2d {
public:
    void* m_pTexture; // 0x00

    CSprite2d();
    ~CSprite2d();
    void SetTexture(char* name);
};
VALIDATE_SIZE(CSprite2d, 0x8);

class CHoldEffect;
struct TextureDatabaseRuntime;

// CHID minimal (not reversed; only what CTouchInterface calls).
class CHID {
public:
    static int32 currentInstanceIndex; // 0x8BE728
    static bool Implements(HIDMapping mapping);
    static bool Replaces(HIDMapping mapping);
    static void DrawHelpIcon(char const* name, HIDMapping mapping,
                             float x, float y, float z, int32 type,
                             bool flag);
};

// CWidget (DWARF Widget.h:146, size 0xA8, vtable 35 slots incl.
// the two destructor slots; copy of HUD/Widget.h, see dedupe
// note above). Members public here so VALIDATE_OFFSET can name
// them (layout/mangling unaffected).
class CWidget {
public:
    static float SWIPE_DISTANCE;                 // 0x8D8E88
    static CWidget* m_pInitialTouchWidget[4];    // 0x8D8E00
    static CWidget* m_pReleasedWidget[4];        // 0x8D8E20
    static CWidget* m_pSwipedWidget[4];          // 0x8D8E40
    static CWidget* m_pPinchZoomWidget;          // 0x8D8E60
    static CVector2D m_vecTouchAnchor[4];        // 0x8D8E68
    static double m_fTime;                       // 0x8D8DE8
    static double m_fElapsedTime;                // 0x8D8DF0
    static bool m_bInsidePause;                  // 0x8D8DF8

    HIDMapping m_HIDMapping;       // 0x08
    CSprite2d m_Sprite;            // 0x10
    float m_fOriginX;              // 0x18
    float m_fOriginY;              // 0x1C
    float m_fScaleX;               // 0x20
    float m_fScaleY;               // 0x24
    float m_fFadeRate;             // 0x28
    CRect m_RectScreen;            // 0x2C
    float m_fExtraPaddingScale;    // 0x3C
    CRect m_RectPaddedScreen;      // 0x40
    float m_fTapHoldTime;          // 0x50
    bool m_bTaphold;               // 0x54
    CRGBA m_Color;                 // 0x55
    bool m_bEnabled;               // 0x59
    bool m_bCachedEnabled;         // 0x5A
    float m_fTapHistory[10];       // 0x5C
    int32 m_nTouchIndex;           // 0x84
    int32 m_nFrameCount;           // 0x88
    uint32 m_nFlags;               // 0x8C
    float m_fUserData;             // 0x90
    CHoldEffect* m_pHoldEffect;    // 0x98
    float m_fHoldEffectPeriod;     // 0xA0 (pad 0xA4: button flags
                                   // live here, TERAMATI from
                                   // AddButtonFlag; the member
                                   // name is BELUM TERBUKTI)

    CWidget(char const* textureName, WidgetPosition const& pos,
            uint32 flags, HIDMapping mapping);
    virtual ~CWidget();

    void ClearTapHistory();
    void CreateHoldEffect(char const* name, bool square,
                          CRGBA colour, bool explicitRender);
    void DecrementFrameCount();
    bool GetEnabled(); // DWARF: const bool
    void SetEnabled(bool enabled);
    void SetTexture(CSprite2d& sprite, char* name, bool force);

    // Virtuals in vtable order (DWARF vtable_elem_location).
    virtual char const* GetName() = 0;         // slot 2, pure
    virtual bool CoordsAreInsideWidget(CVector2D const& coords,
                                       bool padded);
    virtual void DrawHelpIcon(char const* name, float x, float y,
                              float z, int32 type);
    virtual void Draw();
    virtual float GetPinchDistance();
    virtual float GetWidgetValue();
    virtual void GetWidgetValue2(float* a, float* b);
    virtual bool IsButton();
    virtual bool IsDoubleTapped();
    virtual bool IsHeldDown();
    virtual bool IsPinchZooming(CVector2D* coords);
    virtual bool IsReleased(CVector2D* coords);
    virtual bool IsRegion();
    virtual bool IsSwiped();
    virtual bool IsSwipedDown();
    virtual bool IsSwipedLeft();
    virtual bool IsSwipedRight();
    virtual bool IsSwipedUp();
    virtual bool IsTouched(CVector2D* coords);
    virtual void OnInitialTouch();
    virtual void OnPinchZoomStart();
    virtual void OnReleasedTouch();
    virtual void OnSwipeTouch();
    virtual void Pulsate();
    virtual void SetEquippedItem(int32 item);
    virtual void SetSliderRange(float min, float max);
    virtual void SetWidgetValue(float value);
    virtual void SetWidgetValue2(float a, float b);
    virtual void SetWidgetValue3(float a, float b, float c);
    virtual void SetWidgetInfo(char* name, float value, bool a,
                               bool b, bool c, bool d, int32 type);
    virtual void SetWidgetInfo2(int32 a, int32 b, int32 c, int32 d,
                                char* e, char* f);
    virtual void Update();
    virtual void Visualize();

    static void DrawTitleSafeArea();
    static void SetInitialTouchWidget(int32 index, CWidget* widget);
    static void SetPinchZoomWidget(CWidget* widget);
    static void SetReleasedWidget(int32 index, CWidget* widget);
    static void SetSwipedWidget(int32 index, CWidget* widget);
    static void UpdateTiming();
};
VALIDATE_SIZE(CWidget, 0xA8);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CWidget, m_HIDMapping, 0x08);
VALIDATE_OFFSET(CWidget, m_Sprite, 0x10);
VALIDATE_OFFSET(CWidget, m_fOriginX, 0x18);
VALIDATE_OFFSET(CWidget, m_fScaleX, 0x20);
VALIDATE_OFFSET(CWidget, m_fFadeRate, 0x28);
VALIDATE_OFFSET(CWidget, m_RectScreen, 0x2C);
VALIDATE_OFFSET(CWidget, m_fExtraPaddingScale, 0x3C);
VALIDATE_OFFSET(CWidget, m_RectPaddedScreen, 0x40);
VALIDATE_OFFSET(CWidget, m_fTapHoldTime, 0x50);
VALIDATE_OFFSET(CWidget, m_bTaphold, 0x54);
VALIDATE_OFFSET(CWidget, m_Color, 0x55);
VALIDATE_OFFSET(CWidget, m_bEnabled, 0x59);
VALIDATE_OFFSET(CWidget, m_bCachedEnabled, 0x5A);
VALIDATE_OFFSET(CWidget, m_fTapHistory, 0x5C);
VALIDATE_OFFSET(CWidget, m_nTouchIndex, 0x84);
VALIDATE_OFFSET(CWidget, m_nFrameCount, 0x88);
VALIDATE_OFFSET(CWidget, m_nFlags, 0x8C);
VALIDATE_OFFSET(CWidget, m_fUserData, 0x90);
VALIDATE_OFFSET(CWidget, m_pHoldEffect, 0x98);
VALIDATE_OFFSET(CWidget, m_fHoldEffectPeriod, 0xA0);
#pragma GCC diagnostic pop

namespace touchdetail {
// CPad::GetPad + DisablePlayerControls offset, for the inline
// IsSwiped gate below (TERAMATI: Pad.h layout, +0x110).
struct PadLayout {
    uint8 pad00[0x110];
    uint16 DisablePlayerControls; // 0x110
};
PadLayout* GetPad(int32 pad) asm("_ZN4CPad6GetPadEi");
} // namespace touchdetail

class CTouchInterface {
public:
    enum WidgetIDs {
        WIDGET_ENTER_CAR = 0,
        WIDGET_ATTACK = 1,
        WIDGET_ACCELERATE = 2,
        WIDGET_BRAKE = 3,
        WIDGET_HANDBRAKE = 4,
        WIDGET_VEHICLE_STEER_LEFT = 5,
        WIDGET_VEHICLE_STEER_RIGHT = 6,
        WIDGET_HORN = 7,
        WIDGET_PHONE = 8,
        WIDGET_GIFT = 9,
        WIDGET_KISS = 10,
        WIDGET_CAR_SHOOT = 11,
        WIDGET_HYDRAULICS = 12,
        WIDGET_AUTO_HYDRAULICS = 13,
        WIDGET_DROP_CRANE = 14,
        WIDGET_DROP_ITEM = 15,
        WIDGET_VEHICLE_SHOOT_LEFT = 16,
        WIDGET_VEHICLE_SHOOT_RIGHT = 17,
        WIDGET_CAM_TOGGLE = 18,
        WIDGET_ENTER_TARGETING = 19,
        WIDGET_EXIT_TARGETING = 20,
        WIDGET_VC_SHOOT = 21,
        WIDGET_VC_SHOOT_ALT = 22,
        WIDGET_AIR_GUN = 23,
        WIDGET_ROCKET = 24,
        WIDGET_VEHICLE_BOMB = 25,
        WIDGET_VEHICLE_TURRET_LEFT = 26,
        WIDGET_VEHICLE_TURRET_RIGHT = 27,
        WIDGET_PURCHASE = 28,
        WIDGET_SWAP_WEAPONS = 29,
        WIDGET_NITRO = 30,
        WIDGET_BUTTON_SPRINT = 31,
        WIDGET_BUTTON_CROUCH = 32,
        WIDGET_BUTTON_DIVE = 33,
        WIDGET_BUTTON_SWIM = 34,
        WIDGET_POOL_ENGLISH = 35,
        WIDGET_POOL_BALL_IN_HAND = 36,
        WIDGET_ARCADE_BUTTON = 37,
        WIDGET_ARCADE_POWER_OFF = 38,
        WIDGET_ARCADE_RESET = 39,
        WIDGET_ARCADE_JOYSTICK = 40,
        WIDGET_SKIP_CUTSCENE = 41,
        WIDGET_TRAIN_NEXT_STATION = 42,
        WIDGET_TAP_METER_BUTTON = 43,
        WIDGET_CRANE_UP = 44,
        WIDGET_CRANE_DOWN = 45,
        WIDGET_HELICOPTER_MAGNET_UP = 46,
        WIDGET_HELICOPTER_MAGNET_DOWN = 47,
        WIDGET_GYM_EASIER = 48,
        WIDGET_GYM_HARDER = 49,
        WIDGET_ZOOM_IN = 50,
        WIDGET_ZOOM_OUT = 51,
        WIDGET_RACE_LEFT = 52,
        WIDGET_RACE_RIGHT = 53,
        WIDGET_STORE_ACCEPT = 54,
        WIDGET_STORE_CANCEL = 55,
        WIDGET_STORE_BACK = 56,
        WIDGET_STORE_BUY = 57,
        WIDGET_ROULETTE_UP = 58,
        WIDGET_ROULETTE_DOWN = 59,
        WIDGET_ROULETTE_LEFT = 60,
        WIDGET_ROULETTE_RIGHT = 61,
        WIDGET_PLACE_BET = 62,
        WIDGET_REMOVE_BET = 63,
        WIDGET_STEERING_SELECTION = 64,
        WIDGET_TOUCH_LAYOUT_SELECTION = 65,
        WIDGET_GRAB = 66,
        WIDGET_MAGNET = 67,
        WIDGET_STINGER = 68,
        WIDGET_MISSION_START = 69,
        WIDGET_MISSION_START_VIGILANTE = 70,
        WIDGET_MISSION_CANCEL = 71,
        WIDGET_MISSION_CANCEL_VIGILANTE = 72,
        WIDGET_MINIGAME_START = 73,
        WIDGET_MINIGAME_CANCEL = 74,
        WIDGET_SCHOOL_EXIT = 75,
        WIDGET_SCHOOL_LEFT = 76,
        WIDGET_SCHOOL_RIGHT = 77,
        WIDGET_SCHOOL_START = 78,
        WIDGET_SCHOOL_CONTINUE = 79,
        WIDGET_SCHOOL_TITLE_BACKGROUND = 80,
        WIDGET_SCHOOL_AWARD = 81,
        WIDGET_SCHOOL_RESULTS = 82,
        WIDGET_SCHOOL_FRAME_ONE = 83,
        WIDGET_SCHOOL_FRAME_TWO = 84,
        WIDGET_SCHOOL_FRAME_THREE = 85,
        WIDGET_SCHOOL_FRAME_FOUR = 86,
        WIDGET_BASKETBALL_SHOOT = 87,
        WIDGET_BASKETBALL_TRICK = 88,
        WIDGET_GAMBLING_QUIT = 89,
        WIDGET_GAMBLING_CONTINUE = 90,
        WIDGET_BLACK_JACK_SPLIT = 91,
        WIDGET_BLACK_JACK_DOUBLE = 92,
        WIDGET_BLACK_JACK_HIT = 93,
        WIDGET_BLACK_JACK_STAND = 94,
        WIDGET_BLACK_JACK_REGION = 95,
        WIDGET_MENU_SLIDER = 96,
        WIDGET_RHYTHM_UP = 97,
        WIDGET_RHYTHM_DOWN = 98,
        WIDGET_RHYTHM_LEFT = 99,
        WIDGET_RHYTHM_RIGHT = 100,
        WIDGET_RHYTHM_SELECT = 101,
        WIDGET_RHYTHM_EXIT = 102,
        WIDGET_PLAYER_SCORE = 103,
        WIDGET_OPPOSITION_SCORE = 104,
        WIDGET_GANG_REGION = 105,
        WIDGET_GANG_RECRUIT = 106,
        WIDGET_GANG_IGNORE = 107,
        WIDGET_GANG_FOLLOW = 108,
        WIDGET_GANG_HOLD_POSITION = 109,
        WIDGET_POSITIVE = 110,
        WIDGET_NEGATIVE = 111,
        WIDGET_COLOR_PICKER = 112,
        WIDGET_VEHICLE_SLIDER_LEFT_BUTTON = 113,
        WIDGET_VEHICLE_SLIDER_RIGHT_BUTTON = 114,
        WIDGET_WOF_FIRST_BET = 115,
        WIDGET_WOF_SECOND_BET = 116,
        WIDGET_WOF_THIRD_BET = 117,
        WIDGET_WOF_FOURTH_BET = 118,
        WIDGET_WOF_FIFTH_BET = 119,
        WIDGET_WOF_SIXTH_BET = 120,
        WIDGET_VIDEO_POKER_ADD_COIN = 121,
        WIDGET_VIDEO_POKER_REMOVE_COIN = 122,
        WIDGET_VIDEO_POKER_DEAL = 123,
        WIDGET_VIDEO_POKER_HOLD_FIRST_CARD = 124,
        WIDGET_VIDEO_POKER_HOLD_SECOND_CARD = 125,
        WIDGET_VIDEO_POKER_HOLD_THIRD_CARD = 126,
        WIDGET_VIDEO_POKER_HOLD_FOURTH_CARD = 127,
        WIDGET_VIDEO_POKER_HOLD_FIFTH_CARD = 128,
        WIDGET_VIDEO_POKER_HOLD_FIRST_CARD_REGION = 129,
        WIDGET_VIDEO_POKER_HOLD_SECOND_CARD_REGION = 130,
        WIDGET_VIDEO_POKER_HOLD_THIRD_CARD_REGION = 131,
        WIDGET_VIDEO_POKER_HOLD_FOURTH_CARD_REGION = 132,
        WIDGET_VIDEO_POKER_HOLD_FIFTH_CARD_REGION = 133,
        WIDGET_VIDEO_POKER_EXIT = 134,
        WIDGET_ITB_FIRST_HORSE = 135,
        WIDGET_ITB_SECOND_HORSE = 136,
        WIDGET_ITB_THIRD_HORSE = 137,
        WIDGET_ITB_FOURTH_HORSE = 138,
        WIDGET_ITB_FIFTH_HORSE = 139,
        WIDGET_ITB_FIRST_BET = 140,
        WIDGET_ITB_SECOND_BET = 141,
        WIDGET_ITB_THIRD_BET = 142,
        WIDGET_ITB_FOURTH_BET = 143,
        WIDGET_ITB_FIFTH_BET = 144,
        WIDGET_ITB_SIXTH_BET = 145,
        WIDGET_ITB_SEVENTH_BET = 146,
        WIDGET_ITB_EIGHTH_BET = 147,
        WIDGET_ITB_PLACE_BET = 148,
        WIDGET_ITB_EXIT = 149,
        WIDGET_MAP = 150,
        WIDGET_WEAPON_SLOT_CHEATS = 151,
        WIDGET_CAR_CHEATS = 152,
        WIDGET_MISSION_SKIP = 153,
        WIDGET_CHEATS = 154,
        WIDGET_CHEAT_MENU = 155,
        WIDGET_SHOP = 156,
        WIDGET_RESPONSE = 157,
        WIDGET_DRIVE_HYBRID = 158,
        WIDGET_REPLAY = 159,
        WIDGET_PLAYER_INFO = 160,
        WIDGET_RADAR = 161,
        WIDGET_HELP_TEXT = 162,
        WIDGET_TAP_METER = 163,
        WIDGET_THUMB_CIRCLE = 164,
        WIDGET_MENU = 165,
        WIDGET_SWIPE_RADIO = 166,
        WIDGET_PED_MOVE = 167,
        WIDGET_SPRINT = 168,
        WIDGET_BASKETBALL_JUMP = 169,
        WIDGET_SHOOT_LOOK = 170,
        WIDGET_VEHICLE_LANECORRECTION = 171,
        WIDGET_VEHICLE_STEER_ANALOG = 172,
        WIDGET_VEHICLE_FLICK = 173,
        WIDGET_CHEATS_RECT = 174,
        WIDGET_LOOK = 175,
        WIDGET_MISSION_TIMERS = 176,
        WIDGET_RACING = 177,
        WIDGET_RACE_RESULTS = 178,
        WIDGET_HORSE_RESULTS = 179,
        WIDGET_WAGER = 180,
        WIDGET_POOL = 181,
        WIDGET_POKER_PAYOUT = 182,
        WIDGET_VITAL_STATS = 183,
        WIDGET_ROULETTE_SPIN = 184,
        WIDGET_AIRPORT_LEFT = 185,
        WIDGET_AIRPORT_RIGHT = 186,
        WIDGET_PARACHUTE = 187,
        WIDGET_TATTOO_PREVIEW = 188,
        WIDGET_SAVE_NOTIFICATION = 189,
        NUM_WIDGETS = 190,
    };

    enum WidgetPositionIDs {
        WIDGET_POSITION_ENTER_CAR = 0,
        WIDGET_POSITION_CAR_SHOOT = 1,
        WIDGET_POSITION_ACCELERATE = 2,
        WIDGET_POSITION_BUTTON_SPRINT_AND_SWIM = 3,
        WIDGET_POSITION_BRAKE = 4,
        WIDGET_POSITION_VEHICLE_STEER_LEFT = 5,
        WIDGET_POSITION_VEHICLE_STEER_RIGHT = 6,
        WIDGET_POSITION_HORN = 7,
        WIDGET_POSITION_HORN_ALT = 8,
        WIDGET_POSITION_PHONE = 9,
        WIDGET_POSITION_VEHICLE_SHOOT_LEFT = 10,
        WIDGET_POSITION_VEHICLE_SHOOT_RIGHT = 11,
        WIDGET_POSITION_HANDBRAKE_AND_AIR_SHOOT = 12,
        WIDGET_POSITION_CAM_TOGGLE = 13,
        WIDGET_POSITION_TARGETING_AND_ATTACK = 14,
        WIDGET_POSITION_VC_SHOOT = 15,
        WIDGET_POSITION_VC_SHOOT_ALT = 16,
        WIDGET_POSITION_SWAP_WEAPONS = 17,
        WIDGET_POSITION_PLACE_BET = 18,
        WIDGET_POSITION_REMOVE_BET = 19,
        WIDGET_POSITION_NEGATIVE = 20,
        WIDGET_POSITION_POSITIVE = 21,
        WIDGET_POSITION_POOL_ENGLISH = 22,
        WIDGET_POSITION_ARCADE_BUTTON = 23,
        WIDGET_POSITION_ARCADE_POWER_OFF = 24,
        WIDGET_POSITION_ARCADE_RESET = 25,
        WIDGET_POSITION_ARCADE_JOYSTICK = 26,
        WIDGET_POSITION_SKIP_CUTSCENE = 27,
        WIDGET_POSITION_RACE_LEFT = 28,
        WIDGET_POSITION_RACE_RIGHT = 29,
        WIDGET_POSITION_STORE_ACCEPT = 30,
        WIDGET_POSITION_STORE_CANCEL = 31,
        WIDGET_POSITION_STORE_BUY = 32,
        WIDGET_POSITION_STEERING_SELECTION = 33,
        WIDGET_POSITION_TOUCH_LAYOUT_SELECTION = 34,
        WIDGET_POSITION_THUMB_CIRCLE = 35,
        WIDGET_POSITION_TAP_METER = 36,
        WIDGET_POSITION_TAP_METER_BUTTON = 37,
        WIDGET_POSITION_MISSION_START_AND_MISSION_CANCEL = 38,
        WIDGET_POSITION_MISSION_CANCEL_ALT = 39,
        WIDGET_POSITION_SCHOOL_EXIT = 40,
        WIDGET_POSITION_SCHOOL_LEFT = 41,
        WIDGET_POSITION_SCHOOL_RIGHT = 42,
        WIDGET_POSITION_SCHOOL_START = 43,
        WIDGET_POSITION_SCHOOL_CONTINUE = 44,
        WIDGET_POSITION_SCHOOL_TITLE_BACKGROUND = 45,
        WIDGET_POSITION_SCHOOL_AWARD = 46,
        WIDGET_POSITION_SCHOOL_RESULTS = 47,
        WIDGET_POSITION_SCHOOL_FRAME_ONE = 48,
        WIDGET_POSITION_SCHOOL_FRAME_TWO = 49,
        WIDGET_POSITION_SCHOOL_FRAME_THREE = 50,
        WIDGET_POSITION_SCHOOL_FRAME_FOUR = 51,
        WIDGET_POSITION_BASKETBALL_SHOOT = 52,
        WIDGET_POSITION_BASKETBALL_TRICK = 53,
        WIDGET_POSITION_GAMBLING_QUIT = 54,
        WIDGET_POSITION_GAMBLING_CONTINUE = 55,
        WIDGET_POSITION_BLACK_JACK_SPLIT = 56,
        WIDGET_POSITION_BLACK_JACK_DOUBLE = 57,
        WIDGET_POSITION_BLACK_JACK_HIT = 58,
        WIDGET_POSITION_BLACK_JACK_STAND = 59,
        WIDGET_POSITION_BLACK_JACK_REGION = 60,
        WIDGET_POSITION_BLACK_JACK_SLIDER = 61,
        WIDGET_POSITION_RHYTHM_UP = 62,
        WIDGET_POSITION_RHYTHM_DOWN = 63,
        WIDGET_POSITION_RHYTHM_LEFT = 64,
        WIDGET_POSITION_RHYTHM_RIGHT = 65,
        WIDGET_POSITION_RHYTHM_SELECT = 66,
        WIDGET_POSITION_RHYTHM_EXIT = 67,
        WIDGET_POSITION_PLAYER_SCORE = 68,
        WIDGET_POSITION_OPPOSITION_SCORE = 69,
        WIDGET_POSITION_GANG_REGION = 70,
        WIDGET_POSITION_COLOR_PICKER = 71,
        WIDGET_POSITION_COLOR_PICKER_PHONES = 72,
        WIDGET_POSITION_WOF_FIRST_BET = 73,
        WIDGET_POSITION_WOF_SECOND_BET = 74,
        WIDGET_POSITION_WOF_THIRD_BET = 75,
        WIDGET_POSITION_WOF_FOURTH_BET = 76,
        WIDGET_POSITION_WOF_FIFTH_BET = 77,
        WIDGET_POSITION_WOF_SIXTH_BET = 78,
        WIDGET_POSITION_VIDEO_POKER_ADD_COIN = 79,
        WIDGET_POSITION_VIDEO_POKER_REMOVE_COIN = 80,
        WIDGET_POSITION_VIDEO_POKER_HOLD_FIRST_CARD = 81,
        WIDGET_POSITION_VIDEO_POKER_HOLD_SECOND_CARD = 82,
        WIDGET_POSITION_VIDEO_POKER_HOLD_THIRD_CARD = 83,
        WIDGET_POSITION_VIDEO_POKER_HOLD_FOURTH_CARD = 84,
        WIDGET_POSITION_VIDEO_POKER_HOLD_FIFTH_CARD = 85,
        WIDGET_POSITION_VIDEO_POKER_HOLD_FIRST_CARD_REGION = 86,
        WIDGET_POSITION_VIDEO_POKER_HOLD_SECOND_CARD_REGION = 87,
        WIDGET_POSITION_VIDEO_POKER_HOLD_THIRD_CARD_REGION = 88,
        WIDGET_POSITION_VIDEO_POKER_HOLD_FOURTH_CARD_REGION = 89,
        WIDGET_POSITION_VIDEO_POKER_HOLD_FIFTH_CARD_REGION = 90,
        WIDGET_POSITION_VIDEO_POKER_EXIT = 91,
        WIDGET_POSITION_VIDEO_POKER_DEAL = 92,
        WIDGET_POSITION_ITB_FIRST_HORSE = 93,
        WIDGET_POSITION_ITB_SECOND_HORSE = 94,
        WIDGET_POSITION_ITB_THIRD_HORSE = 95,
        WIDGET_POSITION_ITB_FOURTH_HORSE = 96,
        WIDGET_POSITION_ITB_FIFTH_HORSE = 97,
        WIDGET_POSITION_ITB_FIRST_BET = 98,
        WIDGET_POSITION_ITB_SECOND_BET = 99,
        WIDGET_POSITION_ITB_THIRD_BET = 100,
        WIDGET_POSITION_ITB_FOURTH_BET = 101,
        WIDGET_POSITION_ITB_FIFTH_BET = 102,
        WIDGET_POSITION_ITB_SIXTH_BET = 103,
        WIDGET_POSITION_ITB_SEVENTH_BET = 104,
        WIDGET_POSITION_ITB_EIGHTH_BET = 105,
        WIDGET_POSITION_ITB_PLACE_BET = 106,
        WIDGET_POSITION_ITB_EXIT = 107,
        WIDGET_POSITION_MAP = 108,
        WIDGET_POSITION_RESPONSE = 109,
        WIDGET_POSITION_HYDRAULICS = 110,
        WIDGET_POSITION_DRIVE = 111,
        WIDGET_POSITION_PLAYER_INFO = 112,
        WIDGET_POSITION_RADAR = 113,
        WIDGET_POSITION_HELP_TEXT = 114,
        WIDGET_POSITION_HELP_TEXT_ALT = 115,
        WIDGET_POSITION_HELP_TEXT_ALT_SHOPS = 116,
        WIDGET_POSITION_SWIPE_RADIO = 117,
        WIDGET_POSITION_PED_MOVE = 118,
        WIDGET_POSITION_SPRINT_AND_BASKETBALL_JUMP = 119,
        WIDGET_POSITION_SHOOT_LOOK = 120,
        WIDGET_POSITION_VEHICLE_STEER_ANALOG = 121,
        WIDGET_POSITION_VEHICLE_FLICK = 122,
        WIDGET_POSITION_LOOK = 123,
        WIDGET_POSITION_MISSION_TIMERS = 124,
        WIDGET_POSITION_RACING = 125,
        WIDGET_POSITION_RACE_RESULTS = 126,
        WIDGET_POSITION_HORSE_RESULTS = 127,
        WIDGET_POSITION_WAGER = 128,
        WIDGET_POSITION_POOL = 129,
        WIDGET_POSITION_POKER_PAYOUT = 130,
        WIDGET_POSITION_VITAL_STATS = 131,
        WIDGET_POSITION_MINIGAME_CANCEL = 132,
        WIDGET_POSITION_AIRPORT_LEFT = 133,
        WIDGET_POSITION_AIRPORT_RIGHT = 134,
        WIDGET_POSITION_TATTOO_PREVIEW = 135,
        WIDGET_POSITION_SAVE_NOTIFICATION = 136,
        WIDGET_POSITION_REPLAY = 137,
        NUM_WIDGET_POSITIONS = 138,
    };

    // Statics (addresses TERAMATI from nm/GOT).
    static CWidget* m_pWidgets[NUM_WIDGETS];            // 0x8D2010
    static char m_pszWidgetTextures[NUM_WIDGETS][128];  // 0x8D2EE8
    static WidgetPosition m_WidgetPosition[NUM_WIDGET_POSITIONS];
                                                        // 0x8D2600
    static char const* m_pszWidgetPositionNames[NUM_WIDGET_POSITIONS];
                                                        // 0x85E750
    static bool m_bPinchZoom;                           // 0x8D2EA0
    static int32 m_nMaxTouches;                         // 0x85E748 (=4)
    static bool m_bTouchDown[4];                        // 0x8D2EA1
    static CVector2D m_vecCachedPos[4];                 // 0x8D2EA8
    static CVector2D m_vecCachedDelta[4];               // 0x8D2EC8

    static void LoadDefaultConfigFile();                // 0x36C1B8
    static void LoadFromFile(char const* name, bool isDefault);
                                                        // 0x36C274
    static void LoadTouchControls();                    // 0x36C7D4
    static void CreateAll();                            // 0x36D0C8
    static TextureDatabaseRuntime* LoadTextureDB();     // 0x36ED14
    static void DeleteAll();                            // 0x36ED44
    static void CreateThumbCircleWidget();              // 0x36ED8C
    static void CreateTapMeterWidget();                 // 0x36EDF4
    static void SetupLayoutObjects();                   // 0x36EE5C
    static void SetupSteeringMode();                    // 0x36F018
    static void UnloadTextureDB(TextureDatabaseRuntime* db);
                                                        // 0x36F1F4
    static void RepositionAdjustableWidgets();          // 0x36F1F8
    static void Clear();                                // 0x36F374
    static bool IsTouchDown(int32 index);               // 0x36F9A4
    static CVector2D GetTouchPosition(int32 index);     // 0x36F9C8
    static int32 GetNumTouches();                       // 0x36F9DC
    static void Update();                               // 0x36FA74
    static void DrawAll(bool alt);                      // 0x36FB00
    static void VisualizeAll(bool force);               // 0x36FC04
    static bool IsTouched(WidgetIDs id, CVector2D* coords,
                          int32 priority);              // 0x36FC60
    static bool IsReleased(WidgetIDs id, CVector2D* coords,
                           int32 priority);             // 0x36FD1C
    static bool IsPinchZooming(WidgetIDs id, CVector2D* coords,
                               int32 priority);         // 0x36FDD8
    static bool IsSwipedLeft(WidgetIDs id, int32 priority);
                                                        // 0x36FE94
    static bool IsSwipedRight(WidgetIDs id, int32 priority);
                                                        // 0x36FF3C
    static bool IsSwipedUp(WidgetIDs id, int32 priority);
                                                        // 0x36FFE4
    static bool IsHeldDown(WidgetIDs id, int32 priority);
                                                        // 0x37008C
    static bool IsSwipedDown(WidgetIDs id, int32 priority);
                                                        // 0x370134
    static void ClearTapHistory(WidgetIDs id);          // 0x3701DC
    static void DrawHelpIcon(char const* name, float x, float y,
                             float scale, int32 alpha); // 0x3701F4
    static bool IsDoubleTapped(WidgetIDs id, bool showEffect,
                               int32 priority);         // 0x371120
    static float GetWidgetValue(WidgetIDs id);          // 0x371218
    static void GetWidgetValue2(WidgetIDs id, float* a, float* b);
                                                        // 0x371284
    static void SetWidgetValue(WidgetIDs id, float value);
                                                        // 0x371320
    static void SetWidgetValue2(WidgetIDs id, float a, float b);
                                                        // 0x37139C
    static void SetWidgetValue3(WidgetIDs id, float a, float b,
                                float c);               // 0x371420
    static void SetWidgetInfo(WidgetIDs id, char* name, float value,
                              bool a, bool b, bool c, bool d,
                              int32 type);              // 0x3714B8
    static void SetWidgetInfo2(WidgetIDs id, int32 a, int32 b,
                               int32 c, int32 d, char* e, char* f);
                                                        // 0x371570
    static void SetWidgetTexture(WidgetIDs id, char* name);
                                                        // 0x371614
    static void SetEquippedItem(WidgetIDs id, int32 item);
                                                        // 0x37163C
    static void SetSliderRange(WidgetIDs id, float min, float max);
                                                        // 0x37165C
    static void AddWidgetFlag(WidgetIDs id, int32 flag);    // 0x3716E0
    static void RemoveWidgetFlag(WidgetIDs id, int32 flag); // 0x371700
    static void AddButtonFlag(WidgetIDs id, int32 flag);    // 0x371720
    static void RemoveButtonFlag(WidgetIDs id, int32 flag); // 0x37177C
    static bool GetWidgetPosition(WidgetIDs id, float& x, float& y,
                                  float& sx, float& sy); // 0x3717D8
    static void GetWidgetPosition(WidgetPositionIDs id, float& x,
                                  float& y, float& sx, float& sy);
                                                        // 0x37182C
    static CVector2D GetTouchDelta(int32 index);        // 0x37185C
    static void CreateListTextWidget(char const** list, int32 count,
                                     WidgetIDs id, bool a, bool b,
                                     bool c);           // 0x371870
    static void CreateListTextWidget(char const** list, int32 count,
                                     WidgetIDs id,
                                     WidgetPosition& pos, bool a,
                                     bool b, bool c);   // 0x37194C
    static void CreateShopWidget(char const* title,
                                 char const** list, int32 count,
                                 WidgetPosition& pos, bool a);
                                                        // 0x3719FC
    static void DeleteWidget(WidgetIDs id);             // 0x371AA0
    static void LoadAllTextureDBs();                    // 0x371AE0
    static void UnloadAllTextureDBs();                  // 0x371B0C
    static void DebugReload();                          // 0x371B38
    static void MarketingHack(int32 value);             // 0x371B50
    static bool AnyWidgetsUsingAltBack();               // 0x371B84

    // Header-inline in the original (DWARF decl, no symbol);
    // bodies INFERENSI from the names + the identical gate
    // pattern of the out-of-line Is* siblings (TERAMATI there).
    static CWidget* GetWidget(WidgetIDs id) {
        return m_pWidgets[id];
    }
    static char const* GetWidgetPositionName(WidgetPositionIDs id) {
        return m_pszWidgetPositionNames[id];
    }
    static char const* GetWidgetTextureName(WidgetIDs id) {
        return m_pszWidgetTextures[id];
    }
    static bool IsSwiped(WidgetIDs id, int32 priority) {
        CWidget* w = m_pWidgets[id];
        if (!w)
            return false;
        if (touchdetail::GetPad(0)->DisablePlayerControls &&
            !(w->m_nFlags & 0x4))
            return false;
        if (priority >= 1) {
            w->SetEnabled(true);
            if (priority > w->m_nFrameCount)
                w->m_nFrameCount = priority;
        }
        return w->IsSwiped();
    }
};
VALIDATE_SIZE(CTouchInterface, 0x1);
