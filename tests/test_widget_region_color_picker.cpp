// Host tests for CWidgetRegionColorPicker (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak and out-of-line. No libc/libm/std::/new/
// delete/vtable/typeinfo stubs, and the vptr is never
// asserted.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/WidgetRegionColorPicker.h"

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

// ---- stub control state -------------------------------------------
static int32 g_ctorFlags;
static HIDMapping g_ctorMapping;
static char g_ctorName[64];
static bool g_touched;
static CVector2D* g_isTouchedArg;
static int g_isTouchedCount;
static int g_touchPosCount;
static int32 g_touchPosIndex[4];
static CVector2D g_touchPosQueue[4];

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
WEAK bool CWidget::IsTouched(CVector2D* coords) {
    g_isTouchedCount++;
    g_isTouchedArg = coords;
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

WEAK CVector2D CTouchInterface::GetTouchPosition(int32 index) {
    if (g_touchPosCount < 4)
        g_touchPosIndex[g_touchPosCount] = index;
    CVector2D pos = g_touchPosQueue[g_touchPosCount < 4
                                        ? g_touchPosCount
                                        : 3];
    g_touchPosCount++;
    return pos;
}

static void QueueTouch(float x1, float y1, float x2, float y2) {
    g_touchPosCount = 0;
    g_touchPosQueue[0] = CVector2D(x1, y1);
    g_touchPosQueue[1] = CVector2D(x2, y2);
}

int main() {
    WidgetPosition pos(0.5f, 0.25f, 0.1f, 0.2f);
    CWidgetRegionColorPicker picker("pickertex", pos);
    CHECK(std::strcmp(g_ctorName, "pickertex") == 0);
    CHECK(g_ctorFlags == 4);
    CHECK(g_ctorMapping == HID_MAPPING_UNKNOWN);
    CHECK(std::strcmp(picker.GetName(), "Color Pick") == 0);
    CHECK(picker.IsRegion());

    // Rect 160x160: left 100, top 210, right 260, bottom 50.
    picker.m_RectScreen = CRect(100.0f, 210.0f, 260.0f, 50.0f);
    picker.m_nTouchIndex = 3;

    // Not touched: 0.0f, touch position never fetched, and
    // IsTouched receives nullptr.
    g_touched = false;
    QueueTouch(180.0f, 130.0f, 180.0f, 130.0f);
    CHECK(picker.GetWidgetValue() == 0.0f);
    CHECK(g_isTouchedCount == 1);
    CHECK(g_isTouchedArg == nullptr);
    CHECK(g_touchPosCount == 0);

    // Centre touch: column 4, row 4 -> 36. Fetched twice,
    // both times with m_nTouchIndex.
    g_touched = true;
    QueueTouch(180.0f, 130.0f, 180.0f, 130.0f);
    CHECK(picker.GetWidgetValue() == 36.0f);
    CHECK(g_touchPosCount == 2);
    CHECK(g_touchPosIndex[0] == 3 && g_touchPosIndex[1] == 3);

    // Two-sample quirk: x comes from the first fetch, y from
    // the second; the other components are ignored.
    QueueTouch(110.0f, 999.0f, 999.0f, 60.0f);
    CHECK(picker.GetWidgetValue() == 0.0f);
    QueueTouch(259.0f, 0.0f, 0.0f, 209.0f);
    CHECK(picker.GetWidgetValue() == 63.0f);

    // No clamping: on/past the right/top edge gives 8+.
    QueueTouch(260.0f, 0.0f, 0.0f, 50.0f);
    CHECK(picker.GetWidgetValue() == 8.0f);
    QueueTouch(420.0f, 0.0f, 0.0f, 370.0f);
    CHECK(picker.GetWidgetValue() == 16.0f + 16.0f * 8.0f);

    // Truncation toward zero, not floor, for negatives.
    QueueTouch(90.0f, 0.0f, 0.0f, 50.0f); // -0.5 -> column 0
    CHECK(picker.GetWidgetValue() == 0.0f);
    QueueTouch(70.0f, 0.0f, 0.0f, 30.0f); // -1.5 -> -1, -1 -> -8
    CHECK(picker.GetWidgetValue() == -9.0f);

    // fabs on the extents: a reversed rect flips the sign of
    // the fraction instead of the denominator.
    picker.m_RectScreen = CRect(260.0f, 50.0f, 100.0f, 210.0f);
    QueueTouch(180.0f, 0.0f, 0.0f, 130.0f);
    CHECK(picker.GetWidgetValue() == -4.0f + -4.0f * 8.0f);

    if (failures) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("all ok\n");
    return 0;
}
