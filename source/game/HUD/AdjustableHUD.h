#pragma once

#include "../../core/Types.h"

// CAdjustableHUD — FrontEnd/AdjustableHUD.cpp in the original
// (DWARF AdjustableHUD.h:67, byte_size 0x548, no vtable). All 15
// ledger CAdjustableHUD symbols reimplemented in AdjustableHUD.cpp
// from the arm64 disassembly at 0x33D350..0x341C1C of the locked
// target build (SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device.
//
// Layout, offsets and signatures are DWARF/disassembly of the
// locked build (TERAMATI) unless marked INFERENSI / BELUM
// TERBUKTI. Members are public here so VALIDATE_OFFSET can name
// them (layout/mangling unaffected).
//
// NOTE (integration/dedupe, coordinator): CVector2D / CRect /
// CRGBA / CSprite2d / CWidget / CTouchInterface / CHID / CFont /
// CText / CFileMgr below are minimal copies/declarations like the
// other HUD headers carry; including this header next to
// Widget.h/TouchInterface.h/Font.h is a redefinition until the
// coordinator dedupes them. CVector2D here deliberately has NO
// NSDMI: the original ctor leaves m_vecDragAnchor/m_vecCoords
// uninitialised (quirk, TERAMATI), which Range.h's =0 NSDMI
// would hide. CWidget here is non-polymorphic; only the field
// offsets this TU reads are claimed.

class CVector2D {
public:
    float x; // 0x00
    float y; // 0x04

    CVector2D() = default;
    CVector2D(float x_, float y_) : x(x_), y(y_) {}
};
VALIDATE_SIZE(CVector2D, 0x8);
VALIDATE_OFFSET(CVector2D, x, 0x0);
VALIDATE_OFFSET(CVector2D, y, 0x4);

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

// CRect minimal (size 0x10, default is the inverted huge rect).
class CRect {
public:
    float left = 1000000.0f;   // 0x00
    float top = -1000000.0f;   // 0x04
    float right = -1000000.0f; // 0x08
    float bottom = 1000000.0f; // 0x0C

    CRect() = default;
    CRect(float l, float t, float r, float b)
        : left(l), top(t), right(r), bottom(b) {}
};
VALIDATE_SIZE(CRect, 0x10);
VALIDATE_OFFSET(CRect, left, 0x0);
VALIDATE_OFFSET(CRect, top, 0x4);
VALIDATE_OFFSET(CRect, right, 0x8);
VALIDATE_OFFSET(CRect, bottom, 0xC);

// CSprite2d minimal (size 8, one texture pointer).
class CSprite2d {
public:
    void* m_pTexture; // 0x00

    CSprite2d();
    ~CSprite2d();
    void SetTexture(char* name);
    void Draw(CRect const& rect, CRGBA const& colour);
    static void DrawRect(CRect const& rect, CRGBA const& c1,
                         CRGBA const& c2, CRGBA const& c3,
                         CRGBA const& c4);
};
VALIDATE_SIZE(CSprite2d, 0x8);
VALIDATE_OFFSET(CSprite2d, m_pTexture, 0x0);

// HIDMapping (DWARF, size 4; only the value this TU passes).
enum HIDMapping {
    HID_MAPPING_MENU_BACK = 65,
};

class CHID {
public:
    static bool IsReleased(HIDMapping mapping); // external
};

// CWidget minimal: only the offsets this TU reads (TERAMATI).
class CWidget {
public:
    uint8 pad00[0x10];
    CSprite2d m_Sprite; // 0x10
    uint8 pad18[0x42];
    bool m_bCachedEnabled; // 0x5A
    uint8 pad5B[0x4D];

    static bool IsInsideRect(CVector2D coords, CRect rect);
    static void DrawTitleSafeArea();
};
VALIDATE_SIZE(CWidget, 0xA8);
VALIDATE_OFFSET(CWidget, m_Sprite, 0x10);
VALIDATE_OFFSET(CWidget, m_bCachedEnabled, 0x5A);

struct TextureDatabaseRuntime;

// CTouchInterface minimal (all-static; only what this TU calls).
class CTouchInterface {
public:
    enum WidgetIDs {
        NUM_WIDGETS = 190,
    };
    enum WidgetPositionIDs {
        WIDGET_POSITION_PLAYER_INFO = 112,
        NUM_WIDGET_POSITIONS = 138,
    };

    static CWidget* m_pWidgets[NUM_WIDGETS];
    static char m_pszWidgetTextures[NUM_WIDGETS][128];
    static char const* m_pszWidgetPositionNames[NUM_WIDGET_POSITIONS];

    static TextureDatabaseRuntime* LoadTextureDB();
    static void UnloadTextureDB(TextureDatabaseRuntime* db);
    static void LoadDefaultConfigFile();
    static void LoadFromFile(char const* name, bool isDefault);
    static void RepositionAdjustableWidgets();
    static bool IsTouchDown(int32 index);
    static void GetWidgetPosition(WidgetPositionIDs id, float& x,
                                  float& y, float& sx, float& sy);
};

// CFont minimal (only what Draw calls).
class CFont {
public:
    static void SetBackground(uint8 on, uint8 outline);
    static void SetOrientation(uint8 orientation);
    static void SetCentreSize(float size);
    static void SetProportional(uint8 on);
    static void SetEdge(int8 amount);
    static void SetFontStyle(uint8 style);
    static void SetScale(float scale);
    static void SetColor(CRGBA colour);
    static void SetDropColor(CRGBA colour);
    static float GetStringWidth(uint16* str, uint8 wholeString,
                                uint8 includeColorCodes);
    static float GetHeight(bool useRenderState);
    static void PrintString(float x, float y, uint16* str);
    static void RenderFontBuffer();
};

// CText minimal.
class CText {
public:
    uint16* Get(char const* key); // external
};
extern CText TheText;

// CFileMgr minimal (only what SaveToDisk/RestoreDefaults call).
class CFileMgr {
public:
    static void SetDirMyDocuments();
    static void SetDir(char const* dir);
    static unsigned long long OpenFileForWriting(char const* name);
    static int32 Write(unsigned long long file, char* buf,
                       int32 size);
    static int32 CloseFile(unsigned long long file);
};

// AdjustableButton (DWARF AdjustableHUD.h, size 0x30). Its ctor
// exists in the binary but is not in the ledger (inlined into the
// CAdjustableHUD ctor here via the implicit member construction).
struct AdjustableButton {
    CTouchInterface::WidgetIDs m_WidgetID;             // 0x00
    CTouchInterface::WidgetPositionIDs m_WidgetPositionID; // 0x04
    CRect m_RectScreen;                                // 0x08
    CSprite2d m_SpriteBackground;                      // 0x18
    CSprite2d m_Sprite;                                // 0x20
    int32 m_nAdjustmentModeFlags;                      // 0x28
    bool m_bShownAsRed;                                // 0x2C
    bool m_bEnabled;                                   // 0x2D
    // pad 0x2E..0x2F
};
VALIDATE_SIZE(AdjustableButton, 0x30);
VALIDATE_OFFSET(AdjustableButton, m_WidgetID, 0x00);
VALIDATE_OFFSET(AdjustableButton, m_WidgetPositionID, 0x04);
VALIDATE_OFFSET(AdjustableButton, m_RectScreen, 0x08);
VALIDATE_OFFSET(AdjustableButton, m_SpriteBackground, 0x18);
VALIDATE_OFFSET(AdjustableButton, m_Sprite, 0x20);
VALIDATE_OFFSET(AdjustableButton, m_nAdjustmentModeFlags, 0x28);
VALIDATE_OFFSET(AdjustableButton, m_bShownAsRed, 0x2C);
VALIDATE_OFFSET(AdjustableButton, m_bEnabled, 0x2D);

class CAdjustableHUD {
public:
    static CAdjustableHUD* m_pInstance; // 0x8BE528

    int32 m_nAdjustmentMode;                 // 0x000
    CRect m_RectOnFoot;                      // 0x004
    CRect m_RectInCar;                       // 0x014
    CRect m_RectCancel;                      // 0x024
    CRect m_RectSave;                        // 0x034
    CRect m_RectRestoreDefaults;             // 0x044
    CRect m_RectOverlapDialog;               // 0x054
    int32 m_nInitialTouchID;                 // 0x064
    AdjustableButton m_AdjustableButtons[19]; // 0x068
    CRect m_SavedButtonPositions[19];        // 0x3F8
    int32 m_nSelectedButton;                 // 0x528
    bool m_bMovedButton;                     // 0x52C
    bool m_bOverlappingDialog;               // 0x52D
    bool m_bQueuedExit;                      // 0x52E
    // pad 0x52F
    CVector2D m_vecDragOffset; // 0x530
    CVector2D m_vecDragAnchor; // 0x538 (ctor leaves uninitialised)
    CVector2D m_vecCoords;     // 0x540 (ctor leaves uninitialised)

    CAdjustableHUD();
    ~CAdjustableHUD();

    void Update();
    void Draw();
    void RestoreButtonPositions();
    float GetTopAreaHeight();

    // DWARF-declared with no symbol in the binary: header-inline
    // in the original (INFERENSI from the names).
    int32 GetMode() { return m_nAdjustmentMode; }
    static CAdjustableHUD* GetInstance() { return m_pInstance; }

    static void Toggle();

    void ConstrainToDraggableRegion(CVector2D& pos, float half);
    void EnableButtons();
    bool IsValidPosition(CVector2D const& center, float width,
                         CVector2D* out);
    void RestoreDefaults();
    void SaveToDisk();
    void SetTextures();
};
VALIDATE_SIZE(CAdjustableHUD, 0x548);
VALIDATE_OFFSET(CAdjustableHUD, m_nAdjustmentMode, 0x000);
VALIDATE_OFFSET(CAdjustableHUD, m_RectOnFoot, 0x004);
VALIDATE_OFFSET(CAdjustableHUD, m_RectInCar, 0x014);
VALIDATE_OFFSET(CAdjustableHUD, m_RectCancel, 0x024);
VALIDATE_OFFSET(CAdjustableHUD, m_RectSave, 0x034);
VALIDATE_OFFSET(CAdjustableHUD, m_RectRestoreDefaults, 0x044);
VALIDATE_OFFSET(CAdjustableHUD, m_RectOverlapDialog, 0x054);
VALIDATE_OFFSET(CAdjustableHUD, m_nInitialTouchID, 0x064);
VALIDATE_OFFSET(CAdjustableHUD, m_AdjustableButtons, 0x068);
VALIDATE_OFFSET(CAdjustableHUD, m_SavedButtonPositions, 0x3F8);
VALIDATE_OFFSET(CAdjustableHUD, m_nSelectedButton, 0x528);
VALIDATE_OFFSET(CAdjustableHUD, m_bMovedButton, 0x52C);
VALIDATE_OFFSET(CAdjustableHUD, m_bOverlappingDialog, 0x52D);
VALIDATE_OFFSET(CAdjustableHUD, m_bQueuedExit, 0x52E);
VALIDATE_OFFSET(CAdjustableHUD, m_vecDragOffset, 0x530);
VALIDATE_OFFSET(CAdjustableHUD, m_vecDragAnchor, 0x538);
VALIDATE_OFFSET(CAdjustableHUD, m_vecCoords, 0x540);
