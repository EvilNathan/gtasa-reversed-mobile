// Host tests for CWidgetSlider (reversed, not device-verified).
// Stubs for symbols already reversed in the repo are weak;
// CRGBA::CRGBA, AsciiToGxtChar and RsGlobal are not reversed yet
// and have weak inert stubs in collision_stubs.cpp, so their
// stubs here are strong. No libc/libm/std::/new/delete/vtable/
// typeinfo stubs.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/WidgetSlider.h"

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
static int g_baseUpdateCount, g_manageAlphaCount;
static uint32 g_screenWidth = 640;
static CVector2D g_touchPos;
static bool g_leftTouched, g_rightTouched;
static int g_isTouchedCount;
static CSprite2d* g_textureSprites[8];
static char g_textureNames[8][32];
static bool g_textureForce[8];
static int g_textureCount;
static CWidget* g_rectWidgets[8];
static CRect g_rects[8];
static int g_rectCount;
static CSprite2d* g_drawSprites[32];
static CRect g_drawRects[32];
static CRGBA g_drawColours[32] = {};
static int g_drawCount;
static float g_fontScale, g_fontCentre;
static CRGBA g_fontColour = {}, g_fontDropColour = {};
static char g_printedText[64];
static float g_printX, g_printY;
static int g_printCount;

// ---- strong stubs: not yet reversed --------------------------------
CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
void AsciiToGxtChar(char const* ascii, uint16* gxt) {
    int i = 0;
    while (ascii[i]) {
        gxt[i] = (uint8)ascii[i];
        i++;
    }
    gxt[i] = 0;
}
struct RsGlobalStub {
    uint8 pad00[8];
    int32 maximumWidth;
    int32 maximumHeight;
};
RsGlobalStub RsGlobalStorage asm("RsGlobal");

// ---- weak stubs: already reversed ----------------------------------
WEAK CSprite2d::CSprite2d() : m_pTexture(nullptr) {}
WEAK CSprite2d::~CSprite2d() {}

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
WEAK void CWidget::Update() { g_baseUpdateCount++; }
WEAK void CWidget::ManageAlpha() { g_manageAlphaCount++; }
WEAK void CWidget::SetTexture(CSprite2d& sprite, char* name,
                              bool force) {
    if (g_textureCount < 8) {
        g_textureSprites[g_textureCount] = &sprite;
        std::strncpy(g_textureNames[g_textureCount], name, 31);
        g_textureForce[g_textureCount] = force;
    }
    g_textureCount++;
}
WEAK void CWidget::SetScreenRect(CRect const& rect) {
    if (g_rectCount < 8) {
        g_rectWidgets[g_rectCount] = this;
        g_rects[g_rectCount] = rect;
    }
    g_rectCount++;
    m_RectScreen = rect;
}
WEAK uint32 CWidget::GetScreenWidth() { return g_screenWidth; }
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
WEAK bool CWidget::IsReleased(CVector2D*) { return false; }
WEAK bool CWidget::IsRegion() { return false; }
WEAK bool CWidget::IsSwiped() { return false; }
WEAK bool CWidget::IsSwipedDown() { return false; }
WEAK bool CWidget::IsSwipedLeft() { return false; }
WEAK bool CWidget::IsSwipedRight() { return false; }
WEAK bool CWidget::IsSwipedUp() { return false; }
WEAK bool CWidget::IsTouched(CVector2D*) { return false; }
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
WEAK void CWidget::Visualize() {}
WEAK CWidget* CWidget::m_pInitialTouchWidget[4];
WEAK double CWidget::m_fElapsedTime;

WEAK CWidget* CTouchInterface::m_pWidgets[190];
WEAK CVector2D CTouchInterface::GetTouchPosition(int32) {
    return g_touchPos;
}
WEAK bool TouchIsTouchedStub(CTouchInterface::WidgetIDs id,
                             CVector2D*, int32)
    asm("_ZN15CTouchInterface9IsTouchedENS_9WidgetIDsEP9CVector2Di");
WEAK bool TouchIsTouchedStub(CTouchInterface::WidgetIDs id,
                             CVector2D*, int32) {
    g_isTouchedCount++;
    return id == (CTouchInterface::WidgetIDs)10 ? g_leftTouched
           : id == (CTouchInterface::WidgetIDs)11
               ? g_rightTouched
               : false;
}
WEAK void SpriteDrawStub(CSprite2d& sprite, CRect const& rect,
                         CRGBA const& colour)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA");
WEAK void SpriteDrawStub(CSprite2d& sprite, CRect const& rect,
                         CRGBA const& colour) {
    if (g_drawCount < 32) {
        g_drawSprites[g_drawCount] = &sprite;
        g_drawRects[g_drawCount] = rect;
        g_drawColours[g_drawCount] = colour;
    }
    g_drawCount++;
}
WEAK void CFont::SetFontStyle(uint8) {}
WEAK void CFont::SetBackground(uint8, uint8) {}
WEAK void CFont::SetScale(float scale) { g_fontScale = scale; }
WEAK void CFont::SetOrientation(uint8) {}
WEAK void CFont::SetCentreSize(float size) {
    g_fontCentre = size;
}
WEAK void CFont::SetProportional(uint8) {}
WEAK void CFont::SetColor(CRGBA colour) { g_fontColour = colour; }
WEAK void CFont::SetDropColor(CRGBA colour) {
    g_fontDropColour = colour;
}
WEAK void CFont::SetEdge(int8) {}
WEAK void CFont::PrintString(float x, float y, uint16* text) {
    g_printX = x;
    g_printY = y;
    int i = 0;
    while (text[i] && i < 63) {
        g_printedText[i] = (char)text[i];
        i++;
    }
    g_printedText[i] = '\0';
    g_printCount++;
}

static void ResetControls() {
    g_baseUpdateCount = g_manageAlphaCount = 0;
    g_leftTouched = g_rightTouched = false;
    g_isTouchedCount = 0;
    g_textureCount = g_rectCount = g_drawCount = g_printCount = 0;
    g_printedText[0] = '\0';
    CWidget::m_pInitialTouchWidget[0] = nullptr;
    CWidget::m_fElapsedTime = 0.0;
}

int main() {
    RsGlobalStorage.maximumWidth = 640;
    RsGlobalStorage.maximumHeight = 448;
    ResetControls();

    // Ctor: default notches 1..100, colours, textures.
    CWidgetSlider* slider = new CWidgetSlider(
        "tex", WidgetPosition(0.5f, 0.5f, 0.4f, 0.1f),
        CWidgetSlider::SLIDER_FLAGS_SHOW_NOTCHES |
            CWidgetSlider::SLIDER_FLAGS_SHOW_PCT,
        123, 5, (CTouchInterface::WidgetIDs)10,
        (CTouchInterface::WidgetIDs)11);
    CHECK(slider->m_nNotches == 5);
    CHECK_F(slider->m_fNotchValues[0], 1.0f);
    CHECK_F(slider->m_fNotchValues[1], 25.75f);
    CHECK_F(slider->m_fNotchValues[4], 100.0f);
    CHECK_F(slider->m_fSliderPosition, 0.0f);
    CHECK(slider->m_nCurrentNotch == 0);
    CHECK(slider->m_nFlags == 123);
    CHECK(slider->m_HIDMapping == HID_MAPPING_UNKNOWN);
    CHECK(slider->m_ColorBar.b == 255 &&
          slider->m_ColorBar.r == 0);
    CHECK(slider->m_ColorThumb.r == 255 &&
          slider->m_ColorThumb.b == 0);
    CHECK(g_textureCount == 2);
    CHECK(g_textureSprites[0] == &slider->m_SpriteThumb);
    CHECK(std::strcmp(g_textureNames[0], "SliderThumb") == 0);
    CHECK(g_textureSprites[1] == &slider->m_SpriteNotch);
    CHECK(std::strcmp(g_textureNames[1], "White") == 0);
    CHECK(g_textureForce[0] && g_textureForce[1]);
    CHECK(std::strcmp(slider->GetName(), "Slider") == 0);
    slider->SetColors(CRGBA(1, 2, 3, 4), CRGBA(5, 6, 7, 8));
    CHECK(slider->m_ColorBar.g == 2 &&
          slider->m_ColorThumb.a == 8);
    slider->SetColors(CRGBA(0, 0, 255, 255),
                      CRGBA(255, 0, 0, 255));

    // SetupNotches / value getters.
    slider->SetupNotches(5, 0.0f, 100.0f);
    CHECK_F(slider->m_fNotchValues[2], 50.0f);
    slider->m_fSliderPosition = 0.625f;
    slider->m_nCurrentNotch = 2;
    CHECK_F(slider->GetNotchedValue(), 50.0f);
    CHECK_F(slider->GetTweenedValue(), 62.5f);
    CHECK_F(slider->GetWidgetValue(), 50.0f);
    slider->m_nSliderFlags |=
        CWidgetSlider::SLIDER_FLAGS_ALLOW_RANDOM_ACCESS;
    CHECK_F(slider->GetWidgetValue(), 62.5f);
    slider->m_fSliderPosition = 1.0f;
    // Quirk: notched reads last, tweened reads current.
    CHECK_F(slider->GetNotchedValue(), 100.0f);
    CHECK_F(slider->GetTweenedValue(), 50.0f);
    slider->m_nSliderFlags &=
        ~CWidgetSlider::SLIDER_FLAGS_ALLOW_RANDOM_ACCESS;

    // SetWidgetValue: interval search, no current-notch update.
    slider->m_nCurrentNotch = 2;
    slider->SetWidgetValue(62.5f);
    CHECK_F(slider->m_fSliderPosition, 0.625f);
    CHECK(slider->m_nCurrentNotch == 2);
    slider->SetWidgetValue(1000.0f);
    CHECK_F(slider->m_fSliderPosition, 0.625f);
    slider->SetWidgetValue(-5.0f);
    CHECK_F(slider->m_fSliderPosition, 0.625f);
    slider->SetWidgetValue(0.0f);
    CHECK_F(slider->m_fSliderPosition, 0.0f);
    slider->SetupNotches(3, 100.0f, 0.0f); // descending: no match
    slider->m_fSliderPosition = 0.5f;
    slider->SetWidgetValue(50.0f);
    CHECK_F(slider->m_fSliderPosition, 0.5f);

    // SetSliderRange: all 100 entries, clamped above by max;
    // min==50 forces 96 notches.
    slider->SetupNotches(5, 0.0f, 100.0f);
    slider->SetSliderRange(0.0f, 200.0f);
    CHECK(slider->m_nNotches == 5);
    CHECK_F(slider->m_fNotchValues[4], 200.0f);
    CHECK_F(slider->m_fNotchValues[99], 200.0f);
    slider->SetSliderRange(50.0f, 145.0f);
    CHECK(slider->m_nNotches == 96);
    CHECK_F(slider->m_fNotchValues[0], 50.0f);
    CHECK_F(slider->m_fNotchValues[95], 145.0f);
    CHECK_F(slider->m_fNotchValues[96], 145.0f);
    slider->SetupNotches(5, 0.0f, 100.0f);

    // Update: snap when not touched and no random access.
    ResetControls();
    slider->m_fSliderPosition = 0.30f;
    slider->Update();
    CHECK(slider->m_nCurrentNotch == 1);
    CHECK_F(slider->m_fSliderPosition, 0.25f);
    slider->m_fSliderPosition = 0.40f;
    slider->Update();
    CHECK(slider->m_nCurrentNotch == 2);
    CHECK_F(slider->m_fSliderPosition, 0.5f);
    CHECK(g_baseUpdateCount == 2 && g_manageAlphaCount == 2);
    slider->m_nSliderFlags |=
        CWidgetSlider::SLIDER_FLAGS_ALLOW_RANDOM_ACCESS;
    slider->m_fSliderPosition = 0.30f;
    slider->Update();
    CHECK_F(slider->m_fSliderPosition, 0.30f);
    slider->m_nSliderFlags &=
        ~CWidgetSlider::SLIDER_FLAGS_ALLOW_RANDOM_ACCESS;

    // Update: drag while initial touch widget.
    slider->m_RectBar = CRect(100.0f, 90.0f, 300.0f, 10.0f);
    CWidget::m_pInitialTouchWidget[0] = slider;
    g_touchPos = CVector2D(200.0f, 0.0f);
    slider->Update();
    CHECK_F(slider->m_fSliderPosition, 0.5f);
    CHECK(slider->m_nCurrentNotch == 2);
    g_touchPos = CVector2D(400.0f, 0.0f);
    slider->Update();
    CHECK_F(slider->m_fSliderPosition, 1.0f);
    CHECK(slider->m_nCurrentNotch == 4);
    g_touchPos = CVector2D(0.0f, 0.0f);
    slider->Update();
    CHECK_F(slider->m_fSliderPosition, 0.0f);
    CWidget::m_pInitialTouchWidget[0] = nullptr;

    // Update: control buttons.
    CWidgetSlider* leftBtn = new CWidgetSlider(
        "l", WidgetPosition(0, 0, 1, 1), 0, 0, 2,
        (CTouchInterface::WidgetIDs)0,
        (CTouchInterface::WidgetIDs)0);
    CWidgetSlider* rightBtn = new CWidgetSlider(
        "r", WidgetPosition(0, 0, 1, 1), 0, 0, 2,
        (CTouchInterface::WidgetIDs)0,
        (CTouchInterface::WidgetIDs)0);
    CTouchInterface::m_pWidgets[10] = leftBtn;
    CTouchInterface::m_pWidgets[11] = rightBtn;
    ResetControls();
    slider->m_nSliderFlags |=
        CWidgetSlider::SLIDER_FLAGS_HAS_CONTROL_BUTTONS |
        CWidgetSlider::SLIDER_FLAGS_ALLOW_RANDOM_ACCESS;
    slider->m_RectScreen = CRect(0.0f, 100.0f, 200.0f, 20.0f);
    slider->m_RectBar = CRect(50.0f, 90.0f, 150.0f, 10.0f);
    slider->m_fSliderPosition = 0.5f;
    CWidget::m_fElapsedTime = 0.5;
    g_leftTouched = true;
    slider->Update();
    CHECK_F(slider->m_fSliderPosition, 0.3f);
    CHECK(slider->m_nCurrentNotch == 1);
    CHECK(g_rectCount == 2);
    CHECK(g_rectWidgets[0] == (CWidget*)leftBtn);
    CHECK_F(g_rects[0].left, 50.0f);
    CHECK_F(g_rects[0].top, 80.0f);
    CHECK_F(g_rects[0].right, -10.0f);
    CHECK_F(g_rects[0].bottom, 20.0f);
    CHECK(g_rectWidgets[1] == (CWidget*)rightBtn);
    CHECK_F(g_rects[1].left, 150.0f);
    CHECK_F(g_rects[1].right, 210.0f);
    g_leftTouched = false;
    g_rightTouched = true;
    slider->Update();
    CHECK_F(slider->m_fSliderPosition, 0.5f);
    // Clamp at 0 on the left button.
    g_rightTouched = false;
    g_leftTouched = true;
    slider->m_fSliderPosition = 0.1f;
    CWidget::m_fElapsedTime = 1.0;
    slider->Update();
    CHECK_F(slider->m_fSliderPosition, 0.0f);
    // Disabled: no button handling at all.
    slider->m_bEnabled = false;
    int touchedBefore = g_isTouchedCount;
    slider->Update();
    CHECK(g_isTouchedCount == touchedBefore);
    slider->m_bEnabled = true;
    slider->m_nSliderFlags &=
        ~(CWidgetSlider::SLIDER_FLAGS_HAS_CONTROL_BUTTONS |
          CWidgetSlider::SLIDER_FLAGS_ALLOW_RANDOM_ACCESS);

    // Draw: bar + notches + thumb + percent text.
    ResetControls();
    slider->m_RectScreen = CRect(0.0f, 100.0f, 200.0f, 20.0f);
    slider->m_Sprite.m_pTexture = (void*)1;
    slider->m_fSliderPosition = 0.5f;
    slider->m_nCurrentNotch = 2;
    slider->Draw();
    CHECK_F(slider->m_RectBar.left, 8.0f);
    CHECK_F(slider->m_RectBar.top, 84.0f);
    CHECK_F(slider->m_RectBar.right, 192.0f);
    CHECK_F(slider->m_RectBar.bottom, 4.0f);
    CHECK(g_drawCount == 9); // 2 bar + 5 notches + 2 thumb
    CHECK(g_drawSprites[0] == &slider->m_Sprite);
    CHECK_F(g_drawRects[0].left, 6.0f);
    CHECK_F(g_drawRects[0].top, 86.0f);
    CHECK(g_drawColours[0].a == 255 &&
          g_drawColours[0].r == 0);
    CHECK(g_drawColours[1].b == 255);
    CHECK(g_drawSprites[2] == &slider->m_SpriteNotch);
    CHECK_F(g_drawRects[2].left, 5.5f);
    CHECK_F(g_drawRects[2].top, 20.0f);
    CHECK_F(g_drawRects[2].right, 10.5f);
    CHECK_F(g_drawRects[2].bottom, -12.0f);
    CHECK(g_drawSprites[8] == &slider->m_SpriteThumb);
    CHECK_F(g_drawRects[8].left, 92.0f);
    CHECK_F(g_drawRects[8].top, 60.0f);
    CHECK_F(g_drawRects[8].right, 108.0f);
    CHECK_F(g_drawRects[8].bottom, 44.0f);
    CHECK(g_drawColours[8].r == 255);
    CHECK(g_printCount == 1);
    CHECK(std::strcmp(g_printedText, "50%") == 0);
    CHECK_F(g_printX, 100.0f);
    CHECK_F(g_printY, 60.0f);
    CHECK_F(g_fontScale, 1.0f);
    CHECK_F(g_fontCentre, 640.0f);
    CHECK(g_fontColour.r == 255 && g_fontDropColour.r == 0);

    // Draw: alpha 0 draws nothing.
    ResetControls();
    slider->m_Color.a = 0;
    slider->Draw();
    CHECK(g_drawCount == 0 && g_printCount == 0);
    slider->m_Color.a = 255;

    // Draw: no bar texture, SHOW_NONE suppresses text.
    ResetControls();
    slider->m_Sprite.m_pTexture = nullptr;
    slider->m_nSliderFlags |=
        CWidgetSlider::SLIDER_FLAGS_SHOW_NONE;
    slider->Draw();
    CHECK(g_drawCount == 7);
    CHECK(g_printCount == 0);
    slider->m_nSliderFlags &=
        ~CWidgetSlider::SLIDER_FLAGS_SHOW_NONE;

    // Draw: float / int / empty value text.
    ResetControls();
    slider->m_nSliderFlags =
        CWidgetSlider::SLIDER_FLAGS_ALLOW_RANDOM_ACCESS |
        CWidgetSlider::SLIDER_FLAGS_SHOW_FLOATS;
    slider->m_fSliderPosition = 0.625f;
    slider->m_nCurrentNotch = 2;
    slider->Draw();
    CHECK(std::strcmp(g_printedText, "62.50") == 0);
    ResetControls();
    slider->m_nSliderFlags =
        CWidgetSlider::SLIDER_FLAGS_SHOW_INTS;
    slider->Draw();
    CHECK(std::strcmp(g_printedText, "50") == 0);
    ResetControls();
    slider->m_nSliderFlags = 0;
    slider->Draw();
    CHECK(g_printCount == 1 && g_printedText[0] == '\0');

    delete leftBtn;
    delete rightBtn;
    delete slider;
    if (failures == 0)
        std::printf("test_widget_slider: all checks passed\n");
    return failures ? 1 : 0;
}
