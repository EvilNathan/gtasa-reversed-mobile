// Host tests for CWidgetTapMeter (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak. No libc/libm/std::/new/delete/vtable/typeinfo
// stubs, and no vptr assertions.

#undef NDEBUG
#include <cassert>

#include "../source/game/Core/Stats.h"
#include "../source/game/Core/Timer.h"
#include "../source/game/HUD/WidgetTapMeter.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>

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
static int g_drawRect4Count, g_drawRect1Count, g_gradientCount;
static uint32 g_ctorFlags;
static HIDMapping g_ctorMapping;
static float g_statValue;
static uint16 g_statIndex;
static bool g_touchReleased;
static int32 g_touchWidgetId, g_touchType;
static CVector2D* g_touchCoords;
static CRect g_rects4[4], g_rect1;
static CRGBA g_colours4[4][4], g_colour1;
static float g_gradientValue;
static int32 g_gradientAlpha;

// ---- weak stubs: already reversed ---------------------------------
WEAK CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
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
    g_ctorFlags = flags;
    g_ctorMapping = mapping;
}
WEAK CWidget::~CWidget() {}
WEAK void CWidget::ManageAlpha() { g_manageAlphaCount++; }
WEAK CRGBA CWidget::GetGradientColor(float value, int32 alpha) {
    g_gradientCount++;
    g_gradientValue = value;
    g_gradientAlpha = alpha;
    return CRGBA(9, 8, 7, (uint8)alpha);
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
WEAK void CWidget::Update() { g_baseUpdateCount++; }
WEAK void CWidget::Visualize() {}

WEAK CWidget* CWidget::m_pReleasedWidget[4];
WEAK double CWidget::m_fElapsedTime;
WEAK uint32 CTimer::m_snTimeInMilliseconds;
WEAK float CStats::GetStatValue(uint16 stat) {
    g_statIndex = stat;
    return g_statValue;
}

// ---- weak stubs: external asm-labelled, already reversed ----------
WEAK void DrawRect4Stub(CRect const&, CRGBA const&, CRGBA const&,
                        CRGBA const&, CRGBA const&)
    asm("_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBAS5_S5_S5_");
WEAK void DrawRect4Stub(CRect const& rect, CRGBA const& c1,
                        CRGBA const& c2, CRGBA const& c3,
                        CRGBA const& c4) {
    if (g_drawRect4Count < 4) {
        g_rects4[g_drawRect4Count] = rect;
        g_colours4[g_drawRect4Count][0] = c1;
        g_colours4[g_drawRect4Count][1] = c2;
        g_colours4[g_drawRect4Count][2] = c3;
        g_colours4[g_drawRect4Count][3] = c4;
    }
    g_drawRect4Count++;
}
WEAK void DrawRect1Stub(CRect const&, CRGBA const&)
    asm("_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBA");
WEAK void DrawRect1Stub(CRect const& rect, CRGBA const& colour) {
    g_rect1 = rect;
    g_colour1 = colour;
    g_drawRect1Count++;
}
WEAK bool TouchReleasedStub(int32, CVector2D*, int32)
    asm("_ZN15CTouchInterface10IsReleasedENS_9WidgetIDsEP9CVector2Di");
WEAK bool TouchReleasedStub(int32 widgetId, CVector2D* coords,
                            int32 type) {
    g_touchWidgetId = widgetId;
    g_touchCoords = coords;
    g_touchType = type;
    return g_touchReleased;
}

int main() {
    CTimer::m_snTimeInMilliseconds = 2500;
    CWidgetTapMeter* meter = new CWidgetTapMeter(
        "tex", WidgetPosition(0.0f, 0.0f, 1.0f, 1.0f));
    CHECK(g_ctorFlags == 6 && g_ctorMapping == HID_MAPPING_UNKNOWN);
    CHECK(std::strcmp(meter->GetName(), "Tap") == 0);
    CHECK(meter->m_nState == CWidgetTapMeter::STATE_ANIMATING);
    CHECK_F(meter->m_fStateTime, 2.5f);
    CHECK_F(meter->m_fLevel, 0.0f);
    CHECK_F(meter->m_fLevelInc, 1.0f);
    CHECK_F(meter->m_fLevelRate, 1.0f);
    CHECK_F(meter->m_fSuccessLevelMin, 0.0f);
    CHECK_F(meter->m_fSuccessLevelMax, 0.1f);
    CHECK_F(meter->m_RectClient.left, 1000000.0f);
    CHECK_F(meter->m_RectClient.bottom, 1000000.0f);

    // SetWidgetValue sets the rate: 1 + value/8.
    meter->SetWidgetValue(8.0f);
    CHECK_F(meter->m_fLevelRate, 2.0f);
    meter->SetWidgetValue(0.0f);
    CHECK_F(meter->m_fLevelRate, 1.0f);

    // Update: client rect inset, success max from stat 23,
    // level integration in double, flip at exactly 1 and 0.
    meter->m_RectScreen = CRect(10.0f, 110.0f, 60.0f, 10.0f);
    g_statValue = 525.0f; // (525-50)/950 = 0.5 -> max 0.2
    CWidget::m_fElapsedTime = 0.25;
    meter->Update();
    CHECK(g_baseUpdateCount == 1 && g_manageAlphaCount == 1);
    CHECK(g_statIndex == 23);
    CHECK_F(meter->m_RectClient.left, 13.0f);
    CHECK_F(meter->m_RectClient.top, 107.0f);
    CHECK_F(meter->m_RectClient.right, 57.0f);
    CHECK_F(meter->m_RectClient.bottom, 13.0f);
    CHECK_F(meter->m_fSuccessLevelMax, 0.2f);
    CHECK_F(meter->m_fLevel, 0.25f);
    CHECK_F(meter->m_fLevelInc, 1.0f);

    CWidget::m_fElapsedTime = 10.0; // overshoot clamps to 1, flips
    meter->Update();
    CHECK_F(meter->m_fLevel, 1.0f);
    CHECK_F(meter->m_fLevelInc, -1.0f);
    meter->Update(); // overshoot clamps to 0, flips back
    CHECK_F(meter->m_fLevel, 0.0f);
    CHECK_F(meter->m_fLevelInc, 1.0f);

    // Stat clamp ends.
    g_statValue = -100.0f;
    meter->Update();
    CHECK_F(meter->m_fSuccessLevelMax, 0.1f);
    g_statValue = 5000.0f;
    meter->Update();
    CHECK_F(meter->m_fSuccessLevelMax, 0.3f);
    g_statValue = std::numeric_limits<float>::quiet_NaN();
    meter->Update(); // fmaxnm: NaN yields the bound
    CHECK_F(meter->m_fSuccessLevelMax, 0.1f);

    // Displaying-results resets on the next Update, level
    // untouched; other states freeze the level but the
    // success max still recomputes.
    meter->m_nState = CWidgetTapMeter::STATE_DISPLAYING_RESULTS;
    meter->m_fLevel = 0.5f;
    CWidget::m_fElapsedTime = 0.25;
    meter->Update();
    CHECK(meter->m_nState == CWidgetTapMeter::STATE_ANIMATING);
    CHECK_F(meter->m_fLevel, 0.5f);
    meter->m_nState = 7;
    g_statValue = 1000.0f;
    meter->Update();
    CHECK(meter->m_nState == 7);
    CHECK_F(meter->m_fLevel, 0.5f);
    CHECK_F(meter->m_fSuccessLevelMax, 0.3f);
    meter->m_nState = CWidgetTapMeter::STATE_ANIMATING;

    // RespondToTap window [min, max], state gate, NaN.
    meter->m_fSuccessLevelMin = 0.2f;
    meter->m_fSuccessLevelMax = 0.4f;
    meter->m_fLevel = 0.19f;
    CHECK(!meter->RespondToTap());
    meter->m_fLevel = 0.41f;
    CHECK(!meter->RespondToTap());
    meter->m_fLevel = std::numeric_limits<float>::quiet_NaN();
    CHECK(!meter->RespondToTap());
    CHECK(meter->m_nState == CWidgetTapMeter::STATE_ANIMATING);
    meter->m_fLevel = 0.2f;
    CTimer::m_snTimeInMilliseconds = 4000;
    CHECK(meter->RespondToTap());
    CHECK(meter->m_nState ==
          CWidgetTapMeter::STATE_DISPLAYING_RESULTS);
    CHECK_F(meter->m_fStateTime, 4.0f);
    meter->m_fLevel = 0.3f;
    CHECK(!meter->RespondToTap()); // not animating
    meter->m_nState = CWidgetTapMeter::STATE_ANIMATING;
    meter->m_fLevel = 0.4f;
    CHECK(meter->RespondToTap()); // max edge inclusive
    meter->m_nState = CWidgetTapMeter::STATE_ANIMATING;

    // IsReleased: button release (id 43, null coords, type 1)
    // or released-widget match; coords argument ignored.
    meter->m_fLevel = 0.3f;
    g_touchReleased = false;
    CWidget::m_pReleasedWidget[0] = nullptr;
    CHECK(!meter->IsReleased(nullptr));
    CHECK(g_touchWidgetId == 43 && g_touchCoords == nullptr &&
          g_touchType == 1);
    CWidget::m_pReleasedWidget[0] = meter;
    CHECK(meter->IsReleased(nullptr));
    CHECK(meter->m_nState ==
          CWidgetTapMeter::STATE_DISPLAYING_RESULTS);
    meter->m_nState = CWidgetTapMeter::STATE_ANIMATING;
    CWidget::m_pReleasedWidget[0] = nullptr;
    g_touchReleased = true;
    meter->m_fLevel = 0.9f; // outside window
    CHECK(!meter->IsReleased(nullptr));
    meter->m_fLevel = std::numeric_limits<float>::quiet_NaN();
    CHECK(!meter->IsReleased(nullptr));
    meter->m_fLevel = 0.3f;
    CHECK(meter->IsReleased(nullptr));
    meter->m_nState = CWidgetTapMeter::STATE_ANIMATING;

    // Draw: alpha 0 draws nothing.
    meter->m_Color.a = 0;
    meter->Draw();
    CHECK(g_drawRect4Count == 0 && g_drawRect1Count == 0);

    // Draw geometry and colours at alpha 200, level 0.5.
    meter->m_Color.a = 200;
    meter->m_fLevel = 0.5f;
    meter->m_fSuccessLevelMax = 0.25f;
    meter->m_RectScreen = CRect(10.0f, 110.0f, 60.0f, 10.0f);
    meter->m_RectClient = CRect(13.0f, 107.0f, 57.0f, 13.0f);
    meter->Draw();
    CHECK(g_drawRect4Count == 2 && g_drawRect1Count == 1);
    CHECK(g_gradientCount == 2); // identical call twice (quirk)
    CHECK_F(g_gradientValue, 0.5f);
    CHECK(g_gradientAlpha == 200);
    // Panel: screen rect, black, top a/255*100=78, bottom 200.
    CHECK_F(g_rects4[0].left, 10.0f);
    CHECK_F(g_rects4[0].top, 110.0f);
    CHECK(g_colours4[0][0].a == 78 && g_colours4[0][1].a == 78);
    CHECK(g_colours4[0][2].a == 200 && g_colours4[0][3].a == 200);
    CHECK(g_colours4[0][0].r == 0 && g_colours4[0][0].g == 0);
    // Level bar: client inset 3, bottom = 104 - 0.5*(94-6)=60.
    CHECK_F(g_rects4[1].left, 16.0f);
    CHECK_F(g_rects4[1].top, 104.0f);
    CHECK_F(g_rects4[1].right, 54.0f);
    CHECK_F(g_rects4[1].bottom, 60.0f);
    CHECK(g_colours4[1][0].g == 255 && g_colours4[1][0].a == 200);
    CHECK(g_colours4[1][1].g == 255);
    CHECK(g_colours4[1][2].r == 9 && g_colours4[1][3].r == 9);
    // Success zone: screen left/right, client top/bottom,
    // top = 104 - 0.25*88 = 82, bottom = client top - 1.
    CHECK_F(g_rect1.left, 11.0f);
    CHECK_F(g_rect1.top, 82.0f);
    CHECK_F(g_rect1.right, 59.0f);
    CHECK_F(g_rect1.bottom, 106.0f);
    CHECK(g_colour1.r == 128 && g_colour1.g == 128 &&
          g_colour1.b == 128 && g_colour1.a == 150);

    delete meter;
    if (failures == 0)
        std::printf("all CWidgetTapMeter tests passed\n");
    return failures ? 1 : 0;
}
