// Host tests for CWidgetRegionBasketBallJump (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak. No libc/libm/std::/new/delete/vtable/
// typeinfo stubs, and the vptr is never asserted.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/WidgetRegionBasketBallJump.h"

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
static int g_regionUpdateCount, g_baseInitialTouchCount;
static int g_isTouchDownCount, g_spriteDtorCount;
static int32 g_ctorFlags, g_lastTouchIndex;
static HIDMapping g_ctorMapping;
static char g_ctorName[64];
static bool g_touchDown;

// ---- weak stubs: already reversed ---------------------------------
WEAK CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
WEAK CSprite2d::CSprite2d() : m_pTexture(nullptr) {}
WEAK CSprite2d::~CSprite2d() { g_spriteDtorCount++; }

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
WEAK bool CWidget::IsTouched(CVector2D*) { return false; }
WEAK void CWidget::OnInitialTouch() {
    g_baseInitialTouchCount++;
}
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
WEAK void CWidgetRegion::Update() { g_regionUpdateCount++; }
WEAK void CWidgetRegion::Draw() {}
WEAK void CWidgetRegion::DrawFrame(float, CRect, float) {}
WEAK float CWidgetRegion::StretchX(float value) { return value; }
WEAK float CWidgetRegion::StretchY(float value) { return value; }

WEAK bool CTouchInterface::IsTouchDown(int32 index) {
    g_isTouchDownCount++;
    g_lastTouchIndex = index;
    return g_touchDown;
}

int main() {
    WidgetPosition pos(0.5f, 0.25f, 0.1f, 0.2f);
    {
        CWidgetRegionBasketBallJump jump("bbtex", pos);
        // Ctor: flags 0 / no HID mapping into the base, then
        // flag bit 4 OR-ed in; latch starts clear.
        CHECK(std::strcmp(g_ctorName, "bbtex") == 0);
        CHECK(g_ctorFlags == 0);
        CHECK(g_ctorMapping == HID_MAPPING_UNKNOWN);
        CHECK(jump.m_nFlags == 4);
        CHECK(!jump.m_bTouched);
        CHECK(std::strcmp(jump.GetName(), "BB Jump") == 0);
        CHECK(jump.IsRegion());

        // IsTouched ignores coords (even null) and reports
        // only the latch (quirk).
        CVector2D coords(10.0f, 20.0f);
        CHECK(!jump.IsTouched(&coords));
        CHECK(!jump.IsTouched(nullptr));

        // OnInitialTouch runs the CWidget base, then latches.
        jump.OnInitialTouch();
        CHECK(g_baseInitialTouchCount == 1);
        CHECK(jump.m_bTouched);
        CHECK(jump.IsTouched(nullptr));

        // Update while the touch stays down: region update
        // runs, latch survives, queried with m_nTouchIndex.
        jump.m_nTouchIndex = 3;
        g_touchDown = true;
        jump.Update();
        CHECK(g_regionUpdateCount == 1);
        CHECK(g_isTouchDownCount == 1);
        CHECK(g_lastTouchIndex == 3);
        CHECK(jump.m_bTouched);

        // Update once released: latch clears.
        g_touchDown = false;
        jump.Update();
        CHECK(g_regionUpdateCount == 2);
        CHECK(!jump.m_bTouched);
        CHECK(!jump.IsTouched(&coords));

        // Update never sets the latch by itself.
        g_touchDown = true;
        jump.Update();
        CHECK(!jump.m_bTouched);
    }
    // Only the base sprite destructs.
    CHECK(g_spriteDtorCount == 1);

    if (failures) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("all ok\n");
    return 0;
}
