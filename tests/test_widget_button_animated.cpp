// Host tests for CWidgetButtonAnimated (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak; CRGBA::CRGBA, CText::Get, TheText and
// RsGlobal are not reversed yet and have weak inert stubs in
// collision_stubs.cpp, so their stubs here are strong. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/WidgetButtonAnimated.h"

#include <cmath>
#include <cstdio>
#include <cstring>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)
#define WEAK __attribute__((weak))

// ---- stub control state -------------------------------------------
static int g_buttonUpdateCount;
static bool g_touched, g_released;
static int g_isTouchedCount;
static CSprite2d* g_textureSprites[8];
static char g_textureNames[8][32];
static bool g_textureForce[8];
static int g_textureCount;
struct DrawRec {
    CSprite2d* sprite;
    CRect rect;
    CRGBA colour;
};
static DrawRec g_draws[16];
static int g_drawCount;
static bool g_implements;
static int g_helpCount;
static HIDMapping g_helpMapping;
static float g_helpX, g_helpY, g_helpZ;
static int32 g_helpType;
static float g_fontScale[4];
static int g_fontScaleCount;
static CRGBA g_fontColour = {}, g_fontDropColour = {};
static float g_stringWidth;
static float g_fontHeight;
static float g_printX, g_printY;
static int g_printCount;
static int g_textGetCount;

// ---- strong stubs: not yet reversed --------------------------------
CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
struct RsGlobalStub {
    uint8 pad00[8];
    int32 maximumWidth;
    int32 maximumHeight;
};
RsGlobalStub RsGlobalStorage asm("RsGlobal");
char TheTextStorage[64] asm("TheText");
static uint16 g_gxt[256];
uint16* TextGetStub(void*, char const* key)
    asm("_ZN5CText3GetEPKc");
uint16* TextGetStub(void*, char const* key) {
    g_textGetCount++;
    int i = 0;
    while (key[i] && i < 255) {
        g_gxt[i] = (uint8)key[i];
        i++;
    }
    g_gxt[i] = 0;
    return g_gxt;
}

// ---- weak stubs: already reversed ----------------------------------
WEAK CSprite2d::CSprite2d() : m_pTexture(nullptr) {}
WEAK CSprite2d::~CSprite2d() {}
WEAK bool g_showMappings asm("_ZN6CCheat15m_bShowMappingsE");

WEAK CWidget::CWidget(char const*, WidgetPosition const& pos,
                      uint32 flags, HIDMapping mapping)
    : m_HIDMapping(mapping), m_fOriginX(pos.m_fOriginX),
      m_fOriginY(pos.m_fOriginY), m_fScaleX(pos.m_fScaleX),
      m_fScaleY(pos.m_fScaleY), m_fFadeRate(0.0f),
      m_fExtraPaddingScale(1.0f), m_fTapHoldTime(0.0f),
      m_bTaphold(false), m_Color(255, 255, 255, 255),
      m_bEnabled(true), m_bCachedEnabled(true), m_nTouchIndex(0),
      m_nFrameCount(0), m_nFlags(flags), m_fUserData(0.0f),
      m_pHoldEffect(nullptr), m_fHoldEffectPeriod(0.0f) {
    std::memset(m_fTapHistory, 0, sizeof(m_fTapHistory));
}
WEAK CWidget::~CWidget() {}
WEAK bool CWidget::GetEnabled() { return m_bEnabled; }
WEAK void CWidget::SetTexture(CSprite2d& sprite, char* name,
                              bool force) {
    if (g_textureCount < 8) {
        g_textureSprites[g_textureCount] = &sprite;
        std::strncpy(g_textureNames[g_textureCount], name, 31);
        g_textureForce[g_textureCount] = force;
    }
    g_textureCount++;
    sprite.m_pTexture = (void*)name;
}
WEAK bool CWidget::CoordsAreInsideWidget(CVector2D const&, bool) {
    return false;
}
WEAK void CWidget::DrawHelpIcon(char const*, float, float, float,
                                int32) {}
WEAK void CWidget::Draw() {}
WEAK float CWidget::GetPinchDistance() { return 0.0f; }
WEAK float CWidget::GetWidgetValue() { return 0.0f; }
WEAK void CWidget::GetWidgetValue2(float*, float*) {}
WEAK bool CWidget::IsButton() { return false; }
WEAK bool CWidget::IsDoubleTapped() { return false; }
WEAK bool CWidget::IsHeldDown() { return false; }
WEAK bool CWidget::IsPinchZooming(CVector2D*) { return false; }
WEAK bool CWidget::IsReleased(CVector2D*) { return g_released; }
WEAK bool CWidget::IsRegion() { return false; }
WEAK bool CWidget::IsSwiped() { return false; }
WEAK bool CWidget::IsSwipedDown() { return false; }
WEAK bool CWidget::IsSwipedLeft() { return false; }
WEAK bool CWidget::IsSwipedRight() { return false; }
WEAK bool CWidget::IsSwipedUp() { return false; }
WEAK bool CWidget::IsTouched(CVector2D*) {
    g_isTouchedCount++;
    return g_touched;
}
WEAK void CWidget::OnInitialTouch() {}
WEAK void CWidget::OnPinchZoomStart() {}
WEAK void CWidget::OnReleasedTouch() {}
WEAK void CWidget::OnSwipeTouch() {}
WEAK void CWidget::Pulsate() {}
WEAK void CWidget::SetEquippedItem(int32) {}
WEAK void CWidget::SetSliderRange(float, float) {}
WEAK void CWidget::SetWidgetValue(float) {}
WEAK void CWidget::SetWidgetValue2(float, float) {}
WEAK void CWidget::SetWidgetValue3(float, float, float) {}
WEAK void CWidget::SetWidgetInfo(char*, float, bool, bool, bool,
                                 bool, int32) {}
WEAK void CWidget::SetWidgetInfo2(int32, int32, int32, int32,
                                  char*, char*) {}
WEAK void CWidget::Update() {}
WEAK void CWidget::Visualize() {}

WEAK CWidgetButton::CWidgetButton(char const* textureName,
                                  WidgetPosition const& pos,
                                  uint32 buttonFlags,
                                  uint32 widgetFlags,
                                  HIDMapping mapping)
    : CWidget(textureName, pos,
              widgetFlags | WIDGET_FLAG_CIRCULAR |
                  WIDGET_FLAG_PRESERVE_ASPECT,
              mapping),
      m_nButtonFlags(buttonFlags), m_fPulssateTime(0.0f),
      m_fFillLevel(0.0f), m_fTVTop(0.0f), m_fTVBottom(1.0f) {}
WEAK void CWidgetButton::Update() { g_buttonUpdateCount++; }
WEAK void CWidgetButton::Draw() {}
WEAK void CWidgetButton::DrawHelpIcon(char const*, float, float,
                                      float, int32) {}
WEAK char const* CWidgetButton::GetName() { return "BTN"; }
WEAK bool CWidgetButton::IsButton() { return true; }
WEAK void CWidgetButton::Pulsate() {}
WEAK void CWidgetButton::SetFillSprite(char const*, float, float) {}

WEAK bool CHID::Implements(HIDMapping) { return g_implements; }
WEAK void CHID::DrawHelpIcon(char const*, HIDMapping mapping,
                             float x, float y, float z,
                             int32 type, bool) {
    g_helpMapping = mapping;
    g_helpX = x;
    g_helpY = y;
    g_helpZ = z;
    g_helpType = type;
    g_helpCount++;
}
WEAK void CFont::SetFontStyle(uint8) {}
WEAK void CFont::SetBackground(uint8, uint8) {}
WEAK void CFont::SetOrientation(uint8) {}
WEAK void CFont::SetProportional(uint8) {}
WEAK void CFont::SetColor(CRGBA colour) { g_fontColour = colour; }
WEAK void CFont::SetDropColor(CRGBA colour) {
    g_fontDropColour = colour;
}
WEAK void CFont::SetEdge(int8) {}
WEAK void CFont::SetScale(float scale) {
    if (g_fontScaleCount < 4)
        g_fontScale[g_fontScaleCount] = scale;
    g_fontScaleCount++;
}
WEAK void CFont::PrintString(float x, float y, uint16*) {
    g_printX = x;
    g_printY = y;
    g_printCount++;
}
WEAK float FontGetHeightStub(bool) asm("_ZN5CFont9GetHeightEb");
WEAK float FontGetHeightStub(bool) { return g_fontHeight; }
WEAK float FontGetStringWidthStub(uint16*, uint8, uint8)
    asm("_ZN5CFont14GetStringWidthEPthh");
WEAK float FontGetStringWidthStub(uint16*, uint8, uint8) {
    return g_stringWidth;
}
WEAK void SpriteDrawStub(CSprite2d& sprite, CRect const& rect,
                         CRGBA const& colour)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA");
WEAK void SpriteDrawStub(CSprite2d& sprite, CRect const& rect,
                         CRGBA const& colour) {
    if (g_drawCount < 16)
        g_draws[g_drawCount] = {&sprite, rect, colour};
    g_drawCount++;
}

static void ResetControls() {
    g_buttonUpdateCount = 0;
    g_touched = g_released = false;
    g_isTouchedCount = 0;
    g_textureCount = 0;
    g_drawCount = 0;
    g_implements = false;
    g_helpCount = 0;
    g_showMappings = false;
    g_fontScaleCount = 0;
    g_stringWidth = 10.0f;
    g_fontHeight = 20.0f;
    g_printCount = 0;
    g_textGetCount = 0;
    RsGlobalStorage.maximumWidth = 1280;
    RsGlobalStorage.maximumHeight = 896;
}

int main() {
    ResetControls();
    CHECK(!CWidgetButtonAnimated::AnyObjectEnabled());
    WidgetPosition pos(0.5f, 0.5f, 0.1f, 0.2f);
    {
        CWidgetButtonAnimated a("btn", "btnDown", pos,
                                CWidgetButton::BUTTON_FLAG_CAN_STICK_DOWN,
                                32, "EXIT", HID_MAPPING_ACCEPT);
        // CIRCULAR cleared again, PRESERVE_ASPECT forced.
        CHECK(a.m_nFlags == (32 | 2));
        CHECK(a.m_HIDMapping == HID_MAPPING_ACCEPT);
        CHECK(a.m_HIDMappingInitial == HID_MAPPING_ACCEPT);
        CHECK(std::strcmp(a.m_szText, "EXIT") == 0);
        CHECK(a.m_TextColor.r == 255 && a.m_TextColor.a == 255);
        CHECK_F(a.m_fTextPctY, 0.5f);
        CHECK(std::strcmp(a.GetName(), "BTN AN") == 0);
        CHECK(g_textureCount == 1);
        CHECK(g_textureSprites[0] == &a.m_SpriteDepressed);
        CHECK(std::strcmp(g_textureNames[0], "btnDown") == 0);
        CHECK(g_textureForce[0]);
        CHECK(CWidgetButtonAnimated::m_pChainHead == &a);
        CHECK(CWidgetButtonAnimated::m_pChainTail == &a);
        CHECK(a.m_pPrev == nullptr && a.m_pNext == nullptr);
        CHECK(CWidgetButtonAnimated::AnyObjectEnabled());

        CWidgetButtonAnimated b("btn2", nullptr, pos, 0, 1,
                                nullptr, HID_MAPPING_CANCEL);
        CHECK(b.m_nFlags == 2); // caller CIRCULAR also cleared
        CHECK(b.m_szText[0] == '\0');
        CHECK(g_textureCount == 1); // no depressed texture
        CHECK(a.m_pNext == &b && b.m_pPrev == &a);
        CHECK(CWidgetButtonAnimated::m_pChainTail == &b);
        a.m_bEnabled = false;
        CHECK(CWidgetButtonAnimated::AnyObjectEnabled()); // b
        b.m_bEnabled = false;
        CHECK(!CWidgetButtonAnimated::AnyObjectEnabled());
        a.m_bEnabled = b.m_bEnabled = true;

        // Set/GetWidgetValue: exactly 1.0 sticks.
        CHECK_F(a.GetWidgetValue(), 0.0f);
        a.SetWidgetValue(1.0f);
        CHECK_F(a.GetWidgetValue(), 1.0f);
        a.SetWidgetValue(0.5f);
        CHECK_F(a.GetWidgetValue(), 0.0f);
        a.SetWidgetValue(NAN);
        CHECK_F(a.GetWidgetValue(), 0.0f);

        // SetWidgetValue2: a==1 blacks text, b sets pctY.
        a.SetWidgetValue2(0.0f, 0.25f);
        CHECK(a.m_TextColor.r == 255);
        CHECK_F(a.m_fTextPctY, 0.25f);
        a.SetWidgetValue2(1.0f, 0.75f);
        CHECK(a.m_TextColor.r == 0 && a.m_TextColor.g == 0 &&
              a.m_TextColor.b == 0 && a.m_TextColor.a == 255);
        CHECK_F(a.m_fTextPctY, 0.75f);
        a.SetWidgetValue2(1.0f, 0.5f);

        // Update: release toggles stuck, mapping suppression.
        g_released = true;
        a.Update();
        CHECK(g_buttonUpdateCount == 1);
        CHECK_F(a.GetWidgetValue(), 1.0f);
        a.Update();
        CHECK_F(a.GetWidgetValue(), 0.0f);
        g_released = false;
        a.Update();
        CHECK_F(a.GetWidgetValue(), 0.0f);
        a.m_nButtonFlags |=
            CWidgetButton::BUTTON_FLAG_MAPPING_DISABLED;
        a.Update();
        CHECK(a.m_HIDMapping == HID_MAPPING_UNKNOWN);
        a.m_nButtonFlags &=
            ~CWidgetButton::BUTTON_FLAG_MAPPING_DISABLED;
        a.Update();
        CHECK(a.m_HIDMapping == HID_MAPPING_ACCEPT);
        // Disabled button does not toggle.
        a.m_bEnabled = false;
        g_released = true;
        a.Update();
        CHECK_F(a.GetWidgetValue(), 0.0f);
        a.m_bEnabled = true;
        g_released = false;

        // Draw: alpha 0 draws nothing.
        a.m_RectScreen = CRect(100.0f, 200.0f, 300.0f, 100.0f);
        a.m_Sprite.m_pTexture = (void*)"tex";
        a.m_Color.a = 0;
        a.Draw();
        CHECK(g_drawCount == 0 && g_printCount == 0);
        a.m_Color.a = 200;

        // Untouched: normal sprite (IsTouched called twice:
        // depressed present but not stuck).
        ResetControls();
        a.Draw();
        CHECK(g_drawCount == 1);
        CHECK(g_draws[0].sprite == &a.m_Sprite);
        CHECK(g_isTouchedCount == 3); // 2 sprite + 1 text
        CHECK(g_printCount == 1);
        CHECK(g_textGetCount == 2);
        CHECK_F(g_printX, 200.0f);
        // y = 100 + 100*0.5 - 20*0.5
        CHECK_F(g_printY, 140.0f);
        CHECK(g_fontScaleCount == 1);
        CHECK_F(g_fontScale[0], 1.0f); // |top-bottom| * 0.01
        CHECK(g_fontColour.r == 0 && g_fontColour.a == 200);
        CHECK(g_fontDropColour.a == 200);
        CHECK(g_helpCount == 0);

        // Touched: depressed sprite, text shifted by 1% width.
        ResetControls();
        g_touched = true;
        a.Draw();
        CHECK(g_drawCount == 1);
        CHECK(g_draws[0].sprite == &a.m_SpriteDepressed);
        CHECK_F(g_printX, 202.0f);
        CHECK_F(g_printY, 142.0f);

        // Stuck down also draws depressed while untouched.
        ResetControls();
        a.SetWidgetValue(1.0f);
        a.Draw();
        CHECK(g_drawCount == 1);
        CHECK(g_draws[0].sprite == &a.m_SpriteDepressed);
        a.SetWidgetValue(0.0f);

        // No depressed texture + touched: no sprite (quirk).
        ResetControls();
        g_touched = true;
        b.m_RectScreen = CRect(0.0f, 100.0f, 100.0f, 0.0f);
        b.m_Sprite.m_pTexture = (void*)"tex";
        b.Draw();
        CHECK(g_drawCount == 0);
        CHECK(g_printCount == 0); // empty text

        // Highlight: extra green draw over normalised rect.
        ResetControls();
        a.m_nButtonFlags |=
            CWidgetButton::BUTTON_FLAG_IS_HIGHLIGHTED;
        a.m_RectScreen = CRect(300.0f, 100.0f, 100.0f, 200.0f);
        a.Draw();
        CHECK(g_drawCount == 2);
        CHECK(g_draws[1].sprite == &a.m_Sprite);
        CHECK_F(g_draws[1].rect.left, 100.0f);
        CHECK_F(g_draws[1].rect.top, 200.0f);
        CHECK_F(g_draws[1].rect.right, 300.0f);
        CHECK_F(g_draws[1].rect.bottom, 100.0f);
        CHECK(g_draws[1].colour.r == 0 &&
              g_draws[1].colour.g == 255 &&
              g_draws[1].colour.b == 0 &&
              g_draws[1].colour.a == 60); // 200 * 0.3
        a.m_nButtonFlags &=
            ~CWidgetButton::BUTTON_FLAG_IS_HIGHLIGHTED;
        a.m_RectScreen = CRect(100.0f, 200.0f, 300.0f, 100.0f);

        // Wide text rescales: maxWidth = 200*0.65 = 130.
        ResetControls();
        g_stringWidth = 260.0f;
        a.Draw();
        CHECK(g_fontScaleCount == 2);
        CHECK_F(g_fontScale[1], 0.5f);

        // Help icon: flag 2048 gate, size = 1280/640*18 = 36.
        ResetControls();
        g_implements = true;
        a.Draw();
        CHECK(g_helpCount == 0);
        a.m_nFlags |= 2048;
        a.Draw();
        CHECK(g_helpCount == 1);
        CHECK(g_helpMapping == HID_MAPPING_ACCEPT);
        CHECK_F(g_helpX, 300.0f - 36.0f);
        CHECK_F(g_helpY, 200.0f - 36.0f);
        CHECK_F(g_helpZ, 36.0f);
        CHECK(g_helpType == 200);
        a.m_nFlags &= ~2048u;
        g_showMappings = true;
        a.Draw();
        CHECK(g_helpCount == 2);
    }
    // Both destructed: chain empty again.
    CHECK(CWidgetButtonAnimated::m_pChainHead == nullptr);
    CHECK(CWidgetButtonAnimated::m_pChainTail == nullptr);
    CHECK(!CWidgetButtonAnimated::AnyObjectEnabled());

    if (failures == 0)
        std::printf("test_widget_button_animated: OK\n");
    return failures ? 1 : 0;
}
