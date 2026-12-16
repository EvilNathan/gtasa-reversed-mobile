// Host tests for CWidgetRegionPoolEnglish (reversed, not
// device-verified). Stubs for symbols already reversed in
// the repo are weak and out-of-line up front. No libc/libm/
// std::/new/delete/vtable/typeinfo stubs, and the vptr is
// never asserted.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/WidgetRegionPoolEnglish.h"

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
static int g_deltaCount;
static int32 g_deltaIndex[2];
static CVector2D g_deltas[2];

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

// CTouchInterface::GetTouchDelta, reversed elsewhere but not
// declared in HUD/Widget.h, so asm-labelled here.
WEAK CVector2D GetTouchDeltaStub(int32 index)
    asm("_ZN15CTouchInterface13GetTouchDeltaEi");
WEAK CVector2D GetTouchDeltaStub(int32 index) {
    int call = g_deltaCount++;
    if (call < 2)
        g_deltaIndex[call] = index;
    return g_deltas[call < 1 ? 0 : 1];
}

int main() {
    WidgetPosition pos(0.5f, 0.25f, 0.1f, 0.2f);
    CWidgetRegionPoolEnglish widget("pooltex", pos);
    CWidgetRegionPoolEnglish other("other", pos);

    // Ctor forwards name/pos with flags 4, mapping unknown.
    CHECK(std::strcmp(g_ctorName, "other") == 0);
    CHECK(g_ctorFlags == 4);
    CHECK(g_ctorMapping == HID_MAPPING_UNKNOWN);
    CHECK(widget.m_nFlags == 4);
    CHECK(std::strcmp(widget.GetName(), "Pool English") == 0);
    CHECK(widget.IsRegion()); // inherited from CWidgetRegion

    // GetWidgetValue2: raw delta, fetched twice (quirk), x
    // from the first call, y from the second, no scaling.
    widget.m_nTouchIndex = 2;
    g_deltas[0] = CVector2D(10.5f, 999.0f);
    g_deltas[1] = CVector2D(888.0f, -20.25f);
    float a = 0.0f, b = 0.0f;
    widget.GetWidgetValue2(&a, &b);
    CHECK(g_deltaCount == 2);
    CHECK(g_deltaIndex[0] == 2 && g_deltaIndex[1] == 2);
    CHECK(a == 10.5f);
    CHECK(b == -20.25f);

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

    if (failures) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("all ok\n");
    return 0;
}
