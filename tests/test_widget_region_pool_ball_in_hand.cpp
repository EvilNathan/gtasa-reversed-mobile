// Host tests for CWidgetRegionPoolBallInHand (reversed, not
// device-verified). Stubs for symbols already reversed in
// the repo are weak and out-of-line up front. No libc/libm/
// std::/new/delete/vtable/typeinfo stubs, and the vptr is
// never asserted.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/WidgetRegionPoolBallInHand.h"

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
#define WEAK __attribute__((weak))

static bool Near(float a, float b) {
    return std::fabs(a - b) < 0.001f;
}

// ---- stub control state -------------------------------------------
static int32 g_ctorFlags;
static HIDMapping g_ctorMapping;
static char g_ctorName[64];
static int g_deltaCount, g_widthCount, g_setRectCount;
static int32 g_deltaIndex[2];
static uint32 g_widths[2];
static CVector2D g_deltas[2];
static CRect g_setRect;
static int g_calcCount;
static float g_calcIn[3], g_calcOutInit[3];
static bool g_calcNullScales, g_calcChecks, g_calcResult;
static float g_calcScreen[3];

// ---- weak stubs: already reversed ---------------------------------
WEAK CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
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
    std::strncpy(g_ctorName, textureName ? textureName : "",
                 sizeof(g_ctorName) - 1);
}
WEAK CWidget::~CWidget() {}
WEAK void CWidget::SetScreenRect(CRect const& rect) {
    g_setRectCount++;
    g_setRect = rect;
    m_RectScreen = rect;
}
WEAK uint32 CWidget::GetScreenWidth() {
    return g_widths[g_widthCount++ < 1 ? 0 : 1];
}
WEAK CWidget* CWidget::m_pInitialTouchWidget[4];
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
WEAK void CWidget::Update() {}
WEAK void CWidget::Visualize() {}

WEAK CWidgetRegion::CWidgetRegion(char const* textureName,
                                  WidgetPosition const& pos,
                                  int32 flags, HIDMapping mapping)
    : CWidget(textureName, pos, (uint32)flags, mapping) {
    g_ctorFlags = flags;
    g_ctorMapping = mapping;
}
WEAK void CWidgetRegion::Update() {}
WEAK void CWidgetRegion::Draw() {}
WEAK void CWidgetRegion::DrawFrame(float, CRect, float) {}
WEAK float CWidgetRegion::StretchX(float value) { return value; }
WEAK float CWidgetRegion::StretchY(float value) { return value; }

// CTouchInterface::GetTouchDelta / CSprite::CalcScreenCoors,
// reversed elsewhere but not declared in HUD/Widget.h, so
// asm-labelled here (bool=b in the mangling).
struct Vec3Stub {
    float x, y, z;
};
WEAK CVector2D GetTouchDeltaStub(int32 index)
    asm("_ZN15CTouchInterface13GetTouchDeltaEi");
WEAK CVector2D GetTouchDeltaStub(int32 index) {
    int call = g_deltaCount++;
    if (call < 2)
        g_deltaIndex[call] = index;
    return g_deltas[call < 1 ? 0 : 1];
}
WEAK bool CalcScreenCoorsStub(Vec3Stub const& pos, Vec3Stub* screen,
                              float* a, float* b, bool checkNear,
                              bool checkFar)
    asm("_ZN7CSprite15CalcScreenCoorsERK5RwV3dPS0_PfS4_bb");
WEAK bool CalcScreenCoorsStub(Vec3Stub const& pos, Vec3Stub* screen,
                              float* a, float* b, bool checkNear,
                              bool checkFar) {
    g_calcCount++;
    g_calcIn[0] = pos.x;
    g_calcIn[1] = pos.y;
    g_calcIn[2] = pos.z;
    g_calcOutInit[0] = screen->x;
    g_calcOutInit[1] = screen->y;
    g_calcOutInit[2] = screen->z;
    g_calcNullScales = !a && !b;
    g_calcChecks = checkNear && checkFar;
    screen->x = g_calcScreen[0];
    screen->y = g_calcScreen[1];
    screen->z = g_calcScreen[2];
    return g_calcResult;
}

int main() {
    WidgetPosition pos(0.5f, 0.25f, 0.1f, 0.2f);
    CWidgetRegionPoolBallInHand widget("pooltex", pos);
    CWidgetRegionPoolBallInHand other("other", pos);

    // Ctor forwards name/pos with flags 4, mapping unknown.
    CHECK(std::strcmp(g_ctorName, "other") == 0);
    CHECK(g_ctorFlags == 4);
    CHECK(g_ctorMapping == HID_MAPPING_UNKNOWN);
    CHECK(widget.m_nFlags == 4);
    CHECK(std::strcmp(widget.GetName(), "Pool BIH") == 0);
    CHECK(widget.IsRegion()); // inherited from CWidgetRegion

    // GetWidgetValue2: delta+width fetched twice (quirk), x
    // from the first pair, y (negated) from the second.
    widget.m_nTouchIndex = 2;
    g_deltas[0] = CVector2D(10.0f, 999.0f);
    g_deltas[1] = CVector2D(888.0f, 20.0f);
    g_widths[0] = 512;
    g_widths[1] = 256;
    float a = 0.0f, b = 0.0f;
    widget.GetWidgetValue2(&a, &b);
    CHECK(g_deltaCount == 2 && g_widthCount == 2);
    CHECK(g_deltaIndex[0] == 2 && g_deltaIndex[1] == 2);
    CHECK(Near(a, 4.0f));   // 10 * 0.2 * (1024/512)
    CHECK(Near(b, -16.0f)); // 20 * -0.2 * (1024/256)

    // IsTouched: only initial-touch ownership counts; the
    // coords argument is ignored (nullptr is fine).
    CHECK(!widget.IsTouched(nullptr));
    CWidget::m_pInitialTouchWidget[2] = &other;
    CHECK(!widget.IsTouched(nullptr));
    CWidget::m_pInitialTouchWidget[2] = &widget;
    CVector2D coords(1.0f, 2.0f);
    CHECK(widget.IsTouched(&coords));
    CHECK(widget.IsTouched(nullptr));
    CWidget::m_pInitialTouchWidget[2] = nullptr;

    // SetWidgetValue3: projection recentres the rect; right
    // uses half-height, bottom half-width (swapped quirk).
    // Rect 200 wide x 80 high, centre projected to (100, 50):
    // left 0, top 90, right 140 (not 200), bottom -50.
    widget.m_RectScreen = CRect(0.0f, 80.0f, 200.0f, 0.0f);
    g_calcScreen[0] = 100.0f;
    g_calcScreen[1] = 50.0f;
    g_calcScreen[2] = 7.0f;
    g_calcResult = true;
    widget.SetWidgetValue3(1.0f, 2.0f, 3.0f);
    CHECK(g_calcCount == 1);
    CHECK(Near(g_calcIn[0], 1.0f) && Near(g_calcIn[1], 2.0f) &&
          Near(g_calcIn[2], 3.0f));
    CHECK(Near(g_calcOutInit[0], 0.0f) &&
          Near(g_calcOutInit[1], 0.0f) &&
          Near(g_calcOutInit[2], 0.0f));
    CHECK(g_calcNullScales && g_calcChecks);
    CHECK(g_setRectCount == 1);
    CHECK(Near(g_setRect.left, 0.0f));
    CHECK(Near(g_setRect.top, 90.0f));
    CHECK(Near(g_setRect.right, 140.0f));
    CHECK(Near(g_setRect.bottom, -50.0f));

    // Failed projection is ignored (quirk): rect still
    // recentres, now on whatever the output holds.
    widget.m_RectScreen = CRect(0.0f, 80.0f, 200.0f, 0.0f);
    g_calcResult = false;
    widget.SetWidgetValue3(4.0f, 5.0f, 6.0f);
    CHECK(g_setRectCount == 2);
    CHECK(Near(g_setRect.left, 0.0f));
    CHECK(Near(g_setRect.top, 90.0f));

    if (failures) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("all ok\n");
    return 0;
}
