// Host tests for CWidgetThumbCircle (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak; CRGBA ctors are not reversed yet and have weak
// inert stubs in collision_stubs.cpp, so their stubs here are
// strong. No libc/libm/std::/new/delete/vtable/typeinfo stubs.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/WidgetThumbCircle.h"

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
static int g_baseInitialTouchCount;
static uint32 g_baseFlags;
static HIDMapping g_baseMapping;
static char g_baseTexture[32];
static CSprite2d* g_textureSprite;
static char g_textureName[32];
static bool g_textureForce;
static int g_textureCount;
static bool g_touchDown;
static CVector2D g_touchPos;
static int32 g_inputType;
static int g_gradientCount;
static float g_gradientValue;
static int32 g_gradientAlpha;

struct DrawCall {
    int kind; // 0 sprite, 1 rect1, 2 rect4
    CSprite2d* sprite;
    CRect rect;
    CRGBA colours[4];
};
static DrawCall g_draws[16];
static int g_drawCount;

// ---- strong stubs: not yet reversed --------------------------------
CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}

// ---- weak stubs: already reversed ----------------------------------
WEAK CSprite2d::CSprite2d() : m_pTexture(nullptr) {}
WEAK CSprite2d::~CSprite2d() {}

WEAK CWidget::CWidget(char const* textureName,
                      WidgetPosition const& pos, uint32 flags,
                      HIDMapping mapping)
    : m_HIDMapping(mapping), m_fOriginX(pos.m_fOriginX),
      m_fOriginY(pos.m_fOriginY), m_fScaleX(pos.m_fScaleX),
      m_fScaleY(pos.m_fScaleY), m_fFadeRate(0.0f),
      m_fExtraPaddingScale(1.0f), m_fTapHoldTime(0.0f),
      m_bTaphold(false), m_Color(255, 255, 255, 255),
      m_bEnabled(true), m_bCachedEnabled(true), m_nTouchIndex(0),
      m_nFrameCount(0), m_nFlags(flags), m_fUserData(0.0f),
      m_pHoldEffect(nullptr), m_fHoldEffectPeriod(0.0f) {
    std::memset(m_fTapHistory, 0, sizeof(m_fTapHistory));
    g_baseFlags = flags;
    g_baseMapping = mapping;
    std::strncpy(g_baseTexture, textureName ? textureName : "",
                 sizeof(g_baseTexture) - 1);
}
WEAK CWidget::~CWidget() {}
WEAK void CWidget::Update() { g_baseUpdateCount++; }
WEAK void CWidget::ManageAlpha() { g_manageAlphaCount++; }
WEAK void CWidget::SetTexture(CSprite2d& sprite, char* name,
                              bool force) {
    g_textureSprite = &sprite;
    std::strncpy(g_textureName, name, sizeof(g_textureName) - 1);
    g_textureForce = force;
    g_textureCount++;
}
WEAK CRGBA CWidget::GetGradientColor(float value, int32 alpha) {
    g_gradientCount++;
    g_gradientValue = value;
    g_gradientAlpha = alpha;
    return CRGBA(10, 20, 30, (uint8)alpha);
}
WEAK void CWidget::OnInitialTouch() { g_baseInitialTouchCount++; }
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
WEAK CVector2D CWidget::m_vecTouchAnchor[4];
WEAK double CWidget::m_fElapsedTime;

WEAK bool CTouchInterface::IsTouchDown(int32) { return g_touchDown; }
WEAK CVector2D CTouchInterface::GetTouchPosition(int32) {
    return g_touchPos;
}
WEAK void CSprite2d::DrawRect(CRect const& rect,
                              CRGBA const& colour) {
    if (g_drawCount < 16) {
        g_draws[g_drawCount] = {1, nullptr, rect,
                                {colour, colour, colour, colour}};
    }
    g_drawCount++;
}
WEAK void SpriteDrawStub(CSprite2d& sprite, CRect const& rect,
                         CRGBA const& colour)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA");
WEAK void SpriteDrawStub(CSprite2d& sprite, CRect const& rect,
                         CRGBA const& colour) {
    if (g_drawCount < 16) {
        g_draws[g_drawCount] = {0, &sprite, rect,
                                {colour, colour, colour, colour}};
    }
    g_drawCount++;
}
WEAK void DrawRect4Stub(CRect const& rect, CRGBA const& c1,
                        CRGBA const& c2, CRGBA const& c3,
                        CRGBA const& c4)
    asm("_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBAS5_S5_S5_");
WEAK void DrawRect4Stub(CRect const& rect, CRGBA const& c1,
                        CRGBA const& c2, CRGBA const& c3,
                        CRGBA const& c4) {
    if (g_drawCount < 16)
        g_draws[g_drawCount] = {2, nullptr, rect, {c1, c2, c3, c4}};
    g_drawCount++;
}
WEAK int32 GetInputTypeStub() asm("_ZN4CHID12GetInputTypeEv");
WEAK int32 GetInputTypeStub() { return g_inputType; }

static void ResetControls() {
    g_baseUpdateCount = g_manageAlphaCount = 0;
    g_baseInitialTouchCount = 0;
    g_textureCount = 0;
    g_touchDown = false;
    g_touchPos = CVector2D(0.0f, 0.0f);
    g_inputType = 0;
    g_gradientCount = 0;
    g_drawCount = 0;
    CWidget::m_fElapsedTime = 0.0;
    for (int i = 0; i < 4; i++) {
        CWidget::m_pInitialTouchWidget[i] = nullptr;
        CWidget::m_vecTouchAnchor[i] = CVector2D(0.0f, 0.0f);
    }
}

int main() {
    ResetControls();
    WidgetPosition pos(0.5f, 0.5f, 0.1f, 0.1f);
    CWidgetThumbCircle w("circleTex", pos);

    // Ctor: hard-wired base flags/mapping, indicator texture,
    // defaults (m_nLastSubsection deliberately not checked: the
    // original leaves it uninitialised).
    CHECK(g_baseFlags == 6u);
    CHECK(g_baseMapping == HID_MAPPING_GYM_ACTION);
    CHECK(std::strcmp(g_baseTexture, "circleTex") == 0);
    CHECK(g_textureCount == 1);
    CHECK(g_textureSprite == &w.m_SpriteIndicator);
    CHECK(std::strcmp(g_textureName, "hud_analognub") == 0);
    CHECK(g_textureForce);
    CHECK_F(w.m_vecIndicatorOrigin.x, 0.0f);
    CHECK_F(w.m_vecMouseToOrigin.y, 0.0f);
    CHECK_F(w.m_fPower, 0.0f);
    CHECK_F(w.m_fLosePowerRate, 0.5f);
    CHECK_F(w.m_fGainPowerRate, 0.75f);
    CHECK_F(w.m_fDragDirection, 1.0f);
    CHECK_F(w.m_RectClient.left, 1000000.0f);
    CHECK_F(w.m_RectTop.top, -1000000.0f);
    CHECK_F(w.m_RectBottom.bottom, 1000000.0f);
    CHECK(std::strcmp(w.GetName(), "Circle") == 0);
    CHECK_F(w.GetWidgetValue(), 0.0f);

    // SetWidgetValue writes the lose rate, not the power.
    w.SetWidgetValue(2.0f);
    CHECK_F(w.m_fLosePowerRate, 0.75f);
    CHECK_F(w.m_fPower, 0.0f);
    w.SetWidgetValue(-4.0f);
    CHECK_F(w.m_fLosePowerRate, 0.0f);

    // OnInitialTouch: base, then anchor copy.
    w.m_nTouchIndex = 2;
    CWidget::m_vecTouchAnchor[2] = CVector2D(11.0f, 22.0f);
    w.OnInitialTouch();
    CHECK(g_baseInitialTouchCount == 1);
    CHECK_F(w.m_vecIndicatorOrigin.x, 11.0f);
    CHECK_F(w.m_vecIndicatorOrigin.y, 22.0f);
    w.m_nTouchIndex = 0;

    // Update geometry: screen rect 0..200 x 0..400 (top=400).
    // split = 0 + 400*0.225 = 90; top strip 0..90, bottom
    // 91..400, client centre (100, 245.5), half = 309*0.375.
    w.m_RectScreen = CRect(0.0f, 400.0f, 200.0f, 0.0f);
    w.m_nLastSubsection = -1;
    w.m_fPower = 0.5f;
    w.m_fLosePowerRate = 0.5f;
    CWidget::m_fElapsedTime = 0.2; // drain 0.1
    w.Update();
    CHECK(g_baseUpdateCount == 1);
    CHECK(g_manageAlphaCount == 1);
    CHECK_F(w.m_RectTop.top, 90.0f);
    CHECK_F(w.m_RectTop.bottom, 0.0f);
    CHECK_F(w.m_RectBottom.top, 400.0f);
    CHECK_F(w.m_RectBottom.bottom, 91.0f);
    CHECK_F(w.m_RectClient.left, 100.0f - 115.875f);
    CHECK_F(w.m_RectClient.right, 100.0f + 115.875f);
    CHECK_F(w.m_RectClient.top, 245.5f + 115.875f);
    CHECK_F(w.m_RectClient.bottom, 245.5f - 115.875f);
    // No touch: mouse was (0,0) -> defaults down, scaled to
    // radius 115.875. Angle atan2(-r,0)+pi/2 = 0 -> subsection
    // 0 != -1, gain 0.75*0.125 on top of drained 0.4.
    CHECK_F(w.m_vecMouseToOrigin.x, 0.0f);
    CHECK_F(w.m_vecMouseToOrigin.y, -115.875f);
    CHECK(w.m_nLastSubsection == 0);
    CHECK_F(w.m_fPower, 0.4f + 0.09375f);

    // Same subsection again: only the drain applies.
    w.Update();
    CHECK(w.m_nLastSubsection == 0);
    CHECK_F(w.m_fPower, 0.49375f - 0.1f);

    // Touch to the right of centre: direction (1,0) scaled,
    // angle pi/2 -> subsection 2, gain again; power capped.
    CWidget::m_pInitialTouchWidget[0] = &w;
    g_touchDown = true;
    g_touchPos = CVector2D(300.0f, 200.0f); // centre (100,200)
    w.m_fPower = 0.99f;
    CWidget::m_fElapsedTime = 0.0;
    w.Update();
    CHECK_F(w.m_vecMouseToOrigin.x, 115.875f);
    CHECK_F(w.m_vecMouseToOrigin.y, 0.0f);
    CHECK(w.m_nLastSubsection == 2);
    CHECK_F(w.m_fPower, 1.0f);

    // Touch flag set but initial widget is someone else: the
    // direction is kept (renormalised), no gain.
    CWidget::m_pInitialTouchWidget[0] = nullptr;
    g_touchPos = CVector2D(0.0f, 0.0f);
    w.m_fPower = 0.5f;
    w.Update();
    CHECK_F(w.m_vecMouseToOrigin.x, 115.875f);
    CHECK(w.m_nLastSubsection == 2);
    CHECK_F(w.m_fPower, 0.5f);

    // Power floor at 0.
    CWidget::m_fElapsedTime = 10.0;
    w.m_fLosePowerRate = 0.5f;
    w.Update();
    CHECK_F(w.m_fPower, 0.0f);
    CWidget::m_fElapsedTime = 0.0;

    // Draw: alpha 0 and input type 1 both suppress everything.
    w.m_Color = CRGBA(255, 255, 255, 0);
    w.Draw();
    CHECK(g_drawCount == 0);
    w.m_Color = CRGBA(255, 255, 255, 128);
    g_inputType = 1;
    w.Draw();
    CHECK(g_drawCount == 0);
    g_inputType = 0;

    // Full draw: rect4 top, rect4 bottom, sprite client, sprite
    // indicator, rect1 frame, rect4 power bar.
    w.m_fPower = 0.5f;
    w.Draw();
    CHECK(g_drawCount == 6);
    CHECK(g_draws[0].kind == 2);
    CHECK_F(g_draws[0].rect.top, 90.0f);
    // Scaled alphas: (int)(128/255*100)=50, *255=128.
    CHECK(g_draws[0].colours[0].a == 50);
    CHECK(g_draws[0].colours[1].a == 50);
    CHECK(g_draws[0].colours[2].a == 128);
    CHECK(g_draws[0].colours[3].a == 128);
    CHECK(g_draws[0].colours[0].r == 0);
    CHECK(g_draws[1].kind == 2);
    CHECK_F(g_draws[1].rect.bottom, 91.0f);
    CHECK(g_draws[2].kind == 0);
    CHECK(g_draws[2].sprite == &w.m_Sprite);
    CHECK_F(g_draws[2].rect.left, w.m_RectClient.left);
    CHECK(g_draws[3].kind == 0);
    CHECK(g_draws[3].sprite == &w.m_SpriteIndicator);
    // Nub centre = client centre + mouse (115.875, 0); half =
    // 231.75*0.175 = 40.55625.
    CHECK_F(g_draws[3].rect.left, 215.875f - 40.55625f);
    CHECK_F(g_draws[3].rect.top, 245.5f + 40.55625f);
    CHECK_F(g_draws[3].rect.right, 215.875f + 40.55625f);
    CHECK_F(g_draws[3].rect.bottom, 245.5f - 40.55625f);
    // Frame inset 90*0.125=11.25 into top strip; alpha 20.
    CHECK(g_draws[4].kind == 1);
    CHECK_F(g_draws[4].rect.left, 11.25f);
    CHECK_F(g_draws[4].rect.top, 78.75f);
    CHECK_F(g_draws[4].rect.right, 188.75f);
    CHECK_F(g_draws[4].rect.bottom, 11.25f);
    CHECK(g_draws[4].colours[0].r == 255);
    CHECK(g_draws[4].colours[0].a == 20);
    // Power bar: inset 90*0.075=6.75; left 18, width
    // (177.5-13.5)*0.5=82 -> right 100; top 78.75-6.75=72,
    // bottom 11.25+6.75=18.
    CHECK(g_draws[5].kind == 2);
    CHECK_F(g_draws[5].rect.left, 18.0f);
    CHECK_F(g_draws[5].rect.top, 72.0f);
    CHECK_F(g_draws[5].rect.right, 100.0f);
    CHECK_F(g_draws[5].rect.bottom, 18.0f);
    CHECK(g_draws[5].colours[0].g == 255);
    CHECK(g_draws[5].colours[0].a == 128);
    CHECK(g_draws[5].colours[1].r == 10);
    CHECK(g_draws[5].colours[2].g == 255);
    CHECK(g_draws[5].colours[3].r == 10);
    CHECK(g_gradientCount == 2);
    CHECK_F(g_gradientValue, 0.5f);
    CHECK(g_gradientAlpha == 128);

    if (failures == 0)
        std::printf("test_widget_thumb_circle: all checks "
                    "passed\n");
    return failures ? 1 : 0;
}
