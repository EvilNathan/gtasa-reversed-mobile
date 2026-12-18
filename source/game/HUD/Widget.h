#pragma once

#include "../../core/Types.h"
#include "../Core/Range.h" // CVector2D

// CWidget — FrontEnd/Widget.cpp in the original (DWARF Widget.h:146,
// byte_size 0xA8, vtable 35 slots incl. the two destructor slots).
// All 58 ledger CWidget symbols reimplemented in Widget.cpp from the
// arm64 disassembly at 0x371BDC..0x3735D8 of the locked target build
// (SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. CWidgetButton/CWidgetRegion are separate TUs
// (WidgetButton.cpp/WidgetRegion.cpp), not part of this batch.
//
// Layout, enum values, flag constants and signatures are DWARF of
// the locked build (TERAMATI) unless marked INFERENSI / BELUM
// TERBUKTI. Members are protected in the original; public here so
// VALIDATE_OFFSET can name them (layout/mangling unaffected).
// Header-inline accessors declared in DWARF but with no symbol in
// the binary are defined inline below (INFERENSI from the names).
//
// NOTE (integration/dedupe, coordinator):
// - CRGBA / CRect / CSprite2d below are minimal copies (layout
//   TERAMATI from DWARF); HUD/Radar.h and HUD/MenuManager.h carry
//   their own, so including this header next to either is a
//   redefinition until the coordinator dedupes them.
// - CHoldEffect / CTouchInterface / CHID / CFont are minimal
//   declarations of not-yet-reversed classes, only what CWidget
//   calls. CHoldEffect size 1400 and the member offsets used here
//   are DWARF (TERAMATI); the rest of its layout is not claimed.
// - The original deleting destructor (D0, 0x371EF4) is a bare
//   `brk #1` trap (abstract class, unreachable); the compiler
//   generated D0 here deletes normally. Quirk noted, not kept.

// HIDMapping (DWARF, size 4, values TERAMATI).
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

// Widget flags (DWARF Widget.h:61-74, const uint32, TERAMATI).
// Values 4/8/16/256..2048 are not declared in this TU's DWARF.
static const uint32 WIDGET_FLAG_CIRCULAR = 1;
static const uint32 WIDGET_FLAG_PRESERVE_ASPECT = 2;
static const uint32 WIDGET_FLAG_ALLOW_EARLY_TOUCH = 32;
static const uint32 WIDGET_FLAG_ALLLOW_SLIDING_TOUCH = 64; // sic
static const uint32 WIDGET_FLAG_PULSATE = 128;
static const uint32 WIDGET_FLAG_640_448_ASPECT = 4096;
static const uint32 WIDGET_FLAG_ALT_INPUT_BACK = 8192;

// WidgetPosition (DWARF Widget.h:111, size 0x10). Ctors/dtor have
// no symbols (inline in the original, INFERENSI).
struct WidgetPosition {
    float m_fOriginX; // 0x00
    float m_fOriginY; // 0x04
    float m_fScaleX;  // 0x08
    float m_fScaleY;  // 0x0C

    WidgetPosition() = default;
    WidgetPosition(WidgetPosition const&) = default;
    WidgetPosition(float x, float y, float sx, float sy)
        : m_fOriginX(x), m_fOriginY(y), m_fScaleX(sx), m_fScaleY(sy) {}
};
VALIDATE_SIZE(WidgetPosition, 0x10);
VALIDATE_OFFSET(WidgetPosition, m_fOriginX, 0x0);
VALIDATE_OFFSET(WidgetPosition, m_fScaleY, 0xC);

// CRGBA minimal (size 4). User ctor+dtor make it non-trivially
// copyable, so by-value arguments pass by invisible reference like
// the original (TERAMATI at CreateHoldEffect/SetColor call sites).
class CRGBA {
public:
    uint8 r; // 0x00
    uint8 g; // 0x01
    uint8 b; // 0x02
    uint8 a; // 0x03

    CRGBA() = default; // inlined empty in the original (no symbol)
    CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_); // external
    ~CRGBA() {} // inlined empty in the original (TERAMATI: no call
                // in ~CWidget)
};
VALIDATE_SIZE(CRGBA, 0x4);
VALIDATE_OFFSET(CRGBA, r, 0x0);
VALIDATE_OFFSET(CRGBA, a, 0x3);

// CRect minimal (size 0x10, top is the maximum y). Default values
// TERAMATI from the CWidget ctor's rect initialisation.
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
VALIDATE_OFFSET(CRect, top, 0x4);
VALIDATE_OFFSET(CRect, right, 0x8);
VALIDATE_OFFSET(CRect, bottom, 0xC);

// CSprite2d minimal (size 8, one texture pointer). Only the
// methods CWidget calls are declared (all external).
class CSprite2d {
public:
    void* m_pTexture; // 0x00 (RwTexture*; name at +0x20 TERAMATI
                      // from the strcasecmp in ctor/SetTexture)

    CSprite2d();
    ~CSprite2d();
    void SetTexture(char* name);

    static void DrawRect(CRect const& rect, CRGBA const& colour);
    static void DrawCircleAtNearClip(CVector2D const& pos,
                                     float radius,
                                     CRGBA const& colour, int32 type);
};
VALIDATE_SIZE(CSprite2d, 0x8);

// CHoldEffect minimal (DWARF size 1400; offsets TERAMATI).
class CHoldEffect {
public:
    CHoldEffect* m_pPrev;   // 0x00
    CHoldEffect* m_pNext;   // 0x08
    CSprite2d m_Sprite;     // 0x10
    CRect m_RectScreen;     // 0x18
    float m_fProgress;      // 0x28
    bool m_bSquare;         // 0x2C
    CRGBA m_Color;          // 0x2D
    bool m_bExplicitRender; // 0x31
    uint8 pad32[1400 - 0x32];

    CHoldEffect(char const* name, bool square, CRGBA colour,
                bool explicitRender); // external 0x352060
    ~CHoldEffect();                   // external 0x35212C
};
VALIDATE_SIZE(CHoldEffect, 1400);
VALIDATE_OFFSET(CHoldEffect, m_RectScreen, 0x18);
VALIDATE_OFFSET(CHoldEffect, m_fProgress, 0x28);

class CWidget;
struct TextureDatabaseRuntime;

// CTouchInterface minimal (not reversed; only what CWidget calls).
class CTouchInterface {
public:
    // DWARF WidgetIDs values used here (TERAMATI); the full enum
    // (0..189) belongs to the CTouchInterface batch.
    enum WidgetIDs {
        WIDGET_ATTACK = 1,
        WIDGET_PHONE = 8,
        WIDGET_GRAB = 66,
        WIDGET_RADAR = 161,
    };

    static CWidget* m_pWidgets[190]; // external 0x8D2010
    static TextureDatabaseRuntime* LoadTextureDB(); // external
    static void UnloadTextureDB(TextureDatabaseRuntime* db);
    static CVector2D GetTouchPosition(int32 index); // external
    static bool IsTouchDown(int32 index);           // external
};

// CHID minimal (not reversed; only what CWidget calls).
class CHID {
public:
    static bool Implements(HIDMapping mapping); // external
    static bool Replaces(HIDMapping mapping);   // external
    static bool IsPressed(HIDMapping mapping, float* value);
    static bool IsReleased(HIDMapping mapping);    // external
    static bool IsDoubleTapped(HIDMapping mapping); // external
    static void DrawHelpIcon(char const* name, HIDMapping mapping,
                             float x, float y, float z, int32 type,
                             bool flag); // external
};

// CFont minimal (not reversed; only what Visualize calls).
class CFont {
public:
    static void SetFontStyle(uint8 style);              // external
    static void SetBackground(uint8 bg, uint8 bgOnly);  // external
    static void SetWrapx(float x);                      // external
    static void SetScale(float scale);                  // external
    static void SetOrientation(uint8 orientation);      // external
    static void SetCentreSize(float size);              // external
    static void SetProportional(uint8 proportional);    // external
    static void SetColor(CRGBA colour);                 // external
    static void SetDropColor(CRGBA colour);             // external
    static void SetEdge(int8 edge);                     // external
    static void PrintString(float x, float y, uint16* text);
};

class CWidget {
public:
    // Statics (addresses TERAMATI from nm).
    static float SWIPE_DISTANCE;                 // 0x8D8E88
    static CWidget* m_pInitialTouchWidget[4];    // 0x8D8E00
    static CWidget* m_pReleasedWidget[4];        // 0x8D8E20
    static CWidget* m_pSwipedWidget[4];          // 0x8D8E40
    static CWidget* m_pPinchZoomWidget;          // 0x8D8E60
    static CVector2D m_vecTouchAnchor[4];        // 0x8D8E68
    static double m_fTime;                       // 0x8D8DE8
    static double m_fElapsedTime;                // 0x8D8DF0
    static bool m_bInsidePause;                  // 0x8D8DF8

    HIDMapping m_HIDMapping;       // 0x08 (pad 0x0C)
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
    bool m_bCachedEnabled;         // 0x5A (pad 0x5B)
    float m_fTapHistory[10];       // 0x5C, newest first
    int32 m_nTouchIndex;           // 0x84
    int32 m_nFrameCount;           // 0x88
    uint32 m_nFlags;               // 0x8C
    float m_fUserData;             // 0x90 (pad 0x94)
    CHoldEffect* m_pHoldEffect;    // 0x98
    float m_fHoldEffectPeriod;     // 0xA0 (pad 0xA4)

    CWidget(char const* textureName, WidgetPosition const& pos,
            uint32 flags, HIDMapping mapping); // 0x371BDC (C2 only;
                                               // no C1 symbol)
    virtual ~CWidget();                        // 0x371DAC

    void ClearTapHistory();                    // 0x371D98
    void CreateHoldEffect(char const* name, bool square,
                          CRGBA colour, bool explicitRender);
                                               // 0x373420
    void DecrementFrameCount();                // 0x373084
    bool AndroidBackEnabled();                 // 0x372580
    bool GetEnabled(); // DWARF: const bool                   // 0x3725C8
    CRGBA GetGradientColor(float value, int32 alpha); // 0x3730C0
    int32 GetNumTapsInTime(float time);        // 0x372D78
    void ManageAlpha();                        // 0x3731D0
    void SetEnabled(bool enabled);             // 0x3730B0
    void SetScreenRect(CRect const& rect);     // 0x373108
    void SetTexture(CSprite2d& sprite, char* name, bool force);
                                               // 0x371D08

    // Header-inline in the original (DWARF decl, no symbol);
    // bodies INFERENSI from the names.
    int32 GetAlpha() { return m_Color.a; }
    bool GetCachedEnabled() { return m_bCachedEnabled; }
    uint32 GetFlags() { return m_nFlags; }
    HIDMapping GetHIDMapping() { return m_HIDMapping; }
    CHoldEffect* GetHoldEffect() { return m_pHoldEffect; }
    float GetHoldEffectPeriod() { return m_fHoldEffectPeriod; }
    CRect GetScreenRect() { return m_RectScreen; }
    CSprite2d& GetSprite() { return m_Sprite; }
    // Declared in DWARF, no symbol, body BELUM TERBUKTI (probably
    // the sprite texture name); not defined here.
    char const* GetSpriteTextureName();
    float GetTapHoldTime() { return m_fTapHoldTime; }
    int32 GetTouchIndex() { return m_nTouchIndex; }
    void SetAlpha(int32 alpha) { m_Color.a = (uint8)alpha; }
    void SetExtraPaddingScale(float scale) {
        m_fExtraPaddingScale = scale;
    }
    void SetFadeRate(float rate) { m_fFadeRate = rate; }
    void SetFlags(uint32 flags) { m_nFlags = flags; }
    void SetOriginAndScale(float x, float y, float sx, float sy) {
        m_fOriginX = x;
        m_fOriginY = y;
        m_fScaleX = sx;
        m_fScaleY = sy;
    }

    // Virtuals in vtable order (DWARF vtable_elem_location).
    virtual char const* GetName() = 0;         // slot 2, pure
    virtual bool CoordsAreInsideWidget(CVector2D const& coords,
                                       bool padded); // 0x372A54
    virtual void DrawHelpIcon(char const* name, float x, float y,
                              float z, int32 type);  // 0x372F88
    virtual void Draw();                             // 0x373510
    virtual float GetPinchDistance();                // 0x372C80
    virtual float GetWidgetValue();                  // 0x373514
    virtual void GetWidgetValue2(float* a, float* b); // 0x37351C
    virtual bool IsButton();                         // 0x373520
    virtual bool IsDoubleTapped();                   // 0x373010
    virtual bool IsHeldDown();                       // 0x373528
    virtual bool IsPinchZooming(CVector2D* coords);  // 0x37288C
    virtual bool IsReleased(CVector2D* coords);      // 0x372794
    virtual bool IsRegion();                         // 0x373530
    virtual bool IsSwiped();                         // 0x373538
    virtual bool IsSwipedDown();                     // 0x37297C
    virtual bool IsSwipedLeft();                     // 0x3728A4
    virtual bool IsSwipedRight();                    // 0x372910
    virtual bool IsSwipedUp();                       // 0x3729E8
    virtual bool IsTouched(CVector2D* coords);       // 0x3725D0
    virtual void OnInitialTouch();                   // 0x372C48
    virtual void OnPinchZoomStart();                 // 0x3735A8
    virtual void OnReleasedTouch();                  // 0x3735AC
    virtual void OnSwipeTouch();                     // 0x3735B0
    virtual void Pulsate();                          // 0x3735B4
    virtual void SetEquippedItem(int32 item);        // 0x3735B8
    virtual void SetSliderRange(float min, float max); // 0x3735BC
    virtual void SetWidgetValue(float value);        // 0x3735C0
    virtual void SetWidgetValue2(float a, float b);  // 0x3735C8
    virtual void SetWidgetValue3(float a, float b, float c);
                                                     // 0x3735CC
    virtual void SetWidgetInfo(char* name, float value, bool a,
                               bool b, bool c, bool d, int32 type);
                                                     // 0x3735D0
    virtual void SetWidgetInfo2(int32 a, int32 b, int32 c, int32 d,
                                char* e, char* f);   // 0x3735D4
    virtual void Update();                           // 0x371EF8
    virtual void Visualize();                        // 0x372288

    // Statics.
    static void DrawTitleSafeArea();           // 0x37350C (empty)
    static double GetElapsedTime() { return m_fElapsedTime; }
    static CWidget* GetInitialTouchWidget(int32 index) {
        return m_pInitialTouchWidget[index];
    }
    static uint32 GetScreenWidth();            // 0x3730BC
    static CVector2D GetTouchAnchor(int32 index) {
        return m_vecTouchAnchor[index];
    }
    static bool IsInsideRect(CVector2D coords, CRect rect);
                                               // 0x3734AC
    static bool IsInsideCircle(CVector2D coords, CRect rect);
                                               // 0x3734D4
    static void SetInitialTouchWidget(int32 index, CWidget* widget);
                                               // 0x372B74
    static void SetPinchZoomWidget(CWidget* widget); // 0x372BC4
    static void SetReleasedWidget(int32 index, CWidget* widget);
                                               // 0x372BA0
    static void SetScissor(CRect& rect);       // 0x373290
    static void SetSwipedWidget(int32 index, CWidget* widget);
                                               // 0x372C24
    static void SetTextureStatic(CSprite2d& sprite, char* name);
                                               // 0x3733E0
    static void SetTouchAnchor(int32 index,
                               CVector2D const& anchor) {
        m_vecTouchAnchor[index] = anchor;
    }
    static void UpdateTiming();                // 0x373228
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
