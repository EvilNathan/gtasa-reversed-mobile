// Host tests for CWidgetButtonTargeting (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak; CRGBA::CRGBA is not reversed yet and has a
// weak inert stub in collision_stubs.cpp, so its stubs here
// are strong. No libc/libm/std::/new/delete/vtable/typeinfo
// stubs, and no vptr assertions.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/WidgetButtonTargeting.h"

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
static int g_widgetDtorCount;
static uint32 g_ctorButtonFlags, g_ctorWidgetFlags;

// ---- strong stubs: not yet reversed --------------------------------
CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}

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
WEAK CWidget::~CWidget() { g_widgetDtorCount++; }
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

WEAK CWidgetButton::CWidgetButton(char const* textureName,
                                  WidgetPosition const& pos,
                                  uint32 buttonFlags,
                                  uint32 widgetFlags,
                                  HIDMapping mapping)
    : CWidget(textureName, pos, widgetFlags, mapping),
      m_nButtonFlags(buttonFlags), m_fPulssateTime(0.0f),
      m_fFillLevel(0.0f), m_fTVTop(0.0f), m_fTVBottom(1.0f) {
    g_ctorButtonFlags = buttonFlags;
    g_ctorWidgetFlags = widgetFlags;
}
WEAK void CWidgetButton::Update() { g_buttonUpdateCount++; }
WEAK void CWidgetButton::Draw() {}
WEAK void CWidgetButton::DrawHelpIcon(char const*, float, float,
                                      float, int32) {}
WEAK char const* CWidgetButton::GetName() { return "BTN"; }
WEAK bool CWidgetButton::IsButton() { return true; }
WEAK void CWidgetButton::Pulsate() {}


int main() {
    CHECK(sizeof(CWidgetButtonTargeting) == 0xC8);

    // Ctor: hardcoded flags/mapping (TERAMATI); origin/scale
    // come straight from pos (no refetch, unlike Horn).
    WidgetPosition pos(0.5f, 0.6f, 0.1f, 0.2f);
    CWidgetButtonTargeting tgt("tgt", pos);
    CHECK(g_ctorButtonFlags ==
          (uint32)CWidgetButton::BUTTON_FLAGS_TURNS_RED);
    CHECK(g_ctorWidgetFlags == 0);
    CHECK(tgt.m_nButtonFlags == 1);
    CHECK(tgt.m_HIDMapping ==
          HID_MAPPING_ENTER_AND_EXIT_TARGETING);
    CHECK(tgt.m_HIDMapping == 36);
    CHECK_F(tgt.m_fOriginX, 0.5f);
    CHECK_F(tgt.m_fOriginY, 0.6f);
    CHECK_F(tgt.m_fScaleX, 0.1f);
    CHECK_F(tgt.m_fScaleY, 0.2f);
    CHECK(std::strcmp(tgt.GetName(), "TGT") == 0);
    CHECK(tgt.IsButton());

    // Update is a bare tail call to CWidgetButton::Update
    // (TERAMATI): exactly one base update per call, nothing
    // else changes.
    tgt.Update();
    CHECK(g_buttonUpdateCount == 1);
    tgt.Update();
    CHECK(g_buttonUpdateCount == 2);
    CHECK_F(tgt.m_fOriginX, 0.5f);
    CHECK(tgt.m_nButtonFlags == 1);

    // Virtual dispatch through the base (no vptr assert):
    // GetName and Update resolve to the Targeting overrides.
    CWidget* base = &tgt;
    CHECK(std::strcmp(base->GetName(), "TGT") == 0);
    base->Update();
    CHECK(g_buttonUpdateCount == 3);

    // Deleting destructor path (real new/delete): the base
    // destructor runs exactly once for the heap object.
    int dtorsBefore = g_widgetDtorCount;
    CWidgetButtonTargeting* heap =
        new CWidgetButtonTargeting("tgt", pos);
    CHECK(std::strcmp(heap->GetName(), "TGT") == 0);
    delete heap;
    CHECK(g_widgetDtorCount == dtorsBefore + 1);

    // Delete through the base pointer (D0 path).
    CWidget* heapBase = new CWidgetButtonTargeting("tgt", pos);
    delete heapBase;
    CHECK(g_widgetDtorCount == dtorsBefore + 2);

    if (failures == 0)
        std::printf("test_widget_button_targeting: OK\n");
    return failures ? 1 : 0;
}
