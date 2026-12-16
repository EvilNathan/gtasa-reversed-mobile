// Host tests for CWidgetButtonSwapWeapons (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak; CRGBA::CRGBA is not reversed yet and has a
// weak inert stub in collision_stubs.cpp, so its stubs here
// are strong. No libc/libm/std::/new/delete/vtable/typeinfo
// stubs, and no vptr assertions.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/WidgetButtonSwapWeapons.h"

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
static int g_posId, g_posCount;
static int g_posCountAtButtonUpdate;
static bool g_posWrite;
static bool g_coop;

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
WEAK void CWidgetButton::Update() {
    g_buttonUpdateCount++;
    g_posCountAtButtonUpdate = g_posCount;
}
WEAK void CWidgetButton::Draw() {}
WEAK void CWidgetButton::DrawHelpIcon(char const*, float, float,
                                      float, int32) {}
WEAK char const* CWidgetButton::GetName() { return "BTN"; }
WEAK bool CWidgetButton::IsButton() { return true; }
WEAK void CWidgetButton::Pulsate() {}

WEAK void GetWidgetPositionStub(int32 id, float& x, float& y,
                                float& sx, float& sy)
    asm("_ZN15CTouchInterface17GetWidgetPositionENS_"
        "17WidgetPositionIDsERfS1_S1_S1_");
WEAK void GetWidgetPositionStub(int32 id, float& x, float& y,
                                float& sx, float& sy) {
    g_posId = id;
    g_posCount++;
    if (!g_posWrite)
        return; // leave the zero-initialised locals untouched
    x = (float)id;
    y = (float)id + 0.1f;
    sx = (float)id + 0.2f;
    sy = (float)id + 0.3f;
}
WEAK bool IsCoopGameGoingOnStub()
    asm("_ZN10CGameLogic17IsCoopGameGoingOnEv");
WEAK bool IsCoopGameGoingOnStub() { return g_coop; }

int main() {
    CHECK(sizeof(CWidgetButtonSwapWeapons) == 0xC8);
    g_posWrite = true;
    g_coop = false;

    // Ctor: hardcoded flags/mapping (TERAMATI), and unlike
    // Horn no position refetch: the passed pos is kept as-is
    // until the first Update (quirk).
    WidgetPosition pos(0.5f, 0.6f, 0.1f, 0.2f);
    CWidgetButtonSwapWeapons btn("swap", pos);
    CHECK(g_ctorButtonFlags ==
          (uint32)CWidgetButton::BUTTON_FLAGS_TURNS_RED);
    CHECK(g_ctorWidgetFlags == 0xC00);
    CHECK(btn.m_nButtonFlags == 1);
    CHECK(btn.m_HIDMapping ==
          HID_MAPPING_SWAP_WEAPONS_AND_PURCHASE);
    CHECK(std::strcmp(btn.GetName(), "BTN SW") == 0);
    CHECK(g_posCount == 0);
    CHECK_F(btn.m_fOriginX, 0.5f);
    CHECK_F(btn.m_fOriginY, 0.6f);
    CHECK_F(btn.m_fScaleX, 0.1f);
    CHECK_F(btn.m_fScaleY, 0.2f);

    // Update, no coop: refetch WIDGET_POSITION_SWAP_WEAPONS
    // (17) BEFORE the base update (posCount already bumped
    // when the base update runs, TERAMATI order).
    btn.Update();
    CHECK(g_posCount == 1 && g_posId == 17);
    CHECK(g_buttonUpdateCount == 1);
    CHECK(g_posCountAtButtonUpdate == 1);
    CHECK_F(btn.m_fOriginX, 17.0f);
    CHECK_F(btn.m_fOriginY, 17.1f);
    CHECK_F(btn.m_fScaleX, 17.2f);
    CHECK_F(btn.m_fScaleY, 17.3f);

    // Update, coop: refetch
    // WIDGET_POSITION_TARGETING_AND_ATTACK (14) instead
    // (quirk), every frame even when unchanged.
    g_coop = true;
    btn.Update();
    CHECK(g_posCount == 2 && g_posId == 14);
    CHECK(g_buttonUpdateCount == 2);
    CHECK(g_posCountAtButtonUpdate == 2);
    CHECK_F(btn.m_fOriginX, 14.0f);
    CHECK_F(btn.m_fOriginY, 14.1f);
    CHECK_F(btn.m_fScaleX, 14.2f);
    CHECK_F(btn.m_fScaleY, 14.3f);
    btn.Update();
    CHECK(g_posCount == 3 && g_posId == 14);
    CHECK(g_buttonUpdateCount == 3);

    // Zero-initialised locals: a fetch that writes nothing
    // zeroes origin/scale, base update still runs.
    g_posWrite = false;
    btn.Update();
    CHECK(g_posCount == 4 && g_posId == 14);
    CHECK(g_buttonUpdateCount == 4);
    CHECK_F(btn.m_fOriginX, 0.0f);
    CHECK_F(btn.m_fOriginY, 0.0f);
    CHECK_F(btn.m_fScaleX, 0.0f);
    CHECK_F(btn.m_fScaleY, 0.0f);
    g_posWrite = true;
    g_coop = false;

    // Virtual dispatch through the base (no vptr assert):
    // GetName and Update resolve to the SwapWeapons
    // overrides.
    CWidget* base = &btn;
    CHECK(std::strcmp(base->GetName(), "BTN SW") == 0);
    base->Update();
    CHECK(g_posCount == 5 && g_posId == 17);
    CHECK(g_buttonUpdateCount == 5);
    CHECK_F(btn.m_fOriginX, 17.0f);

    // Deleting destructor path (real new/delete): the base
    // destructor runs exactly once for the heap object, and
    // the ctor still does not refetch the position.
    int dtorsBefore = g_widgetDtorCount;
    CWidgetButtonSwapWeapons* heap =
        new CWidgetButtonSwapWeapons("swap", pos);
    CHECK(g_posCount == 5);
    CHECK_F(heap->m_fOriginX, 0.5f);
    delete heap;
    CHECK(g_widgetDtorCount == dtorsBefore + 1);

    if (failures == 0)
        std::printf("test_widget_button_swap_weapons: OK\n");
    return failures ? 1 : 0;
}
