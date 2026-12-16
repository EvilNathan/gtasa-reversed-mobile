// Host tests for CWidgetButtonMissionStart (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak; CRGBA::CRGBA is not reversed yet and has a
// weak inert stub in collision_stubs.cpp, so its stubs here
// are strong. No libc/libm/std::/new/delete/vtable/typeinfo
// stubs, and no vptr assertions.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/WidgetButtonMissionStart.h"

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
static int g_buttonUpdateCount;
static int g_widgetDtorCount;
static uint32 g_ctorButtonFlags, g_ctorWidgetFlags;
static int g_setEnabledCount;
static CWidget* g_lastSetEnabledThis;
static bool g_lastSetEnabledValue;
static int g_seq, g_lastSetEnabledSeq, g_lastBaseUpdateSeq;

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
    g_lastBaseUpdateSeq = ++g_seq;
}
WEAK void CWidgetButton::Draw() {}
WEAK void CWidgetButton::DrawHelpIcon(char const*, float, float,
                                      float, int32) {}
WEAK char const* CWidgetButton::GetName() { return "BTN"; }
WEAK bool CWidgetButton::IsButton() { return true; }
WEAK void CWidgetButton::Pulsate() {}

WEAK bool CWidget::GetEnabled() { return m_bEnabled; }
WEAK void CWidget::SetEnabled(bool enabled) {
    g_setEnabledCount++;
    g_lastSetEnabledThis = this;
    g_lastSetEnabledValue = enabled;
    g_lastSetEnabledSeq = ++g_seq;
    m_bEnabled = enabled;
}
WEAK CWidget* CTouchInterface::m_pWidgets[190];

int main() {
    CHECK(sizeof(CWidgetButtonMissionStart) == 0xC8);
    WidgetPosition pos(0.5f, 0.6f, 0.1f, 0.2f);

    // Ctor: hardcoded flags (TERAMATI), mapping passed
    // through (two different mappings prove it).
    CWidgetButtonMissionStart btn(
        "start", pos, HID_MAPPING_MISSION_START_AND_CANCEL);
    CHECK(g_ctorButtonFlags ==
          (uint32)CWidgetButton::BUTTON_FLAGS_TURNS_RED);
    CHECK(g_ctorWidgetFlags == 0xC80u);
    CHECK(btn.m_nButtonFlags == 1);
    CHECK(btn.m_HIDMapping ==
          HID_MAPPING_MISSION_START_AND_CANCEL);
    CHECK(std::strcmp(btn.GetName(), "BT Start") == 0);
    CWidgetButtonMissionStart btn2(
        "start", pos,
        HID_MAPPING_MISSION_START_AND_CANCEL_VIGILANTE);
    CHECK(btn2.m_HIDMapping ==
          HID_MAPPING_MISSION_START_AND_CANCEL_VIGILANTE);
    CHECK(g_ctorWidgetFlags == 0xC80u);

    // Stand-ins for m_pWidgets[25] (vehicle bomb) and [66]
    // (grab); only their enabled state matters here.
    CWidgetButtonMissionStart bomb("bomb", pos,
                                   HID_MAPPING_VEHICLE_BOMB);
    CWidgetButtonMissionStart grab("grab", pos,
                                   HID_MAPPING_GRAB);

    // Both slots null: base update only, stays enabled.
    CTouchInterface::m_pWidgets[25] = nullptr;
    CTouchInterface::m_pWidgets[66] = nullptr;
    btn.Update();
    CHECK(g_buttonUpdateCount == 1);
    CHECK(g_setEnabledCount == 0);
    CHECK(btn.m_bEnabled);

    // Bomb enabled, grab absent: disables itself once,
    // before the base update runs (quirk order).
    bomb.m_bEnabled = true;
    CTouchInterface::m_pWidgets[25] = &bomb;
    btn.Update();
    CHECK(g_buttonUpdateCount == 2);
    CHECK(g_setEnabledCount == 1);
    CHECK(g_lastSetEnabledThis == &btn);
    CHECK(g_lastSetEnabledValue == false);
    CHECK(g_lastSetEnabledSeq < g_lastBaseUpdateSeq);
    CHECK(!btn.m_bEnabled);
    CHECK(bomb.m_bEnabled); // the other widget is untouched

    // Bomb present but disabled, grab enabled: still
    // disables (second check runs independently).
    btn.m_bEnabled = true;
    bomb.m_bEnabled = false;
    grab.m_bEnabled = true;
    CTouchInterface::m_pWidgets[66] = &grab;
    btn.Update();
    CHECK(g_setEnabledCount == 2);
    CHECK(!btn.m_bEnabled);
    CHECK(grab.m_bEnabled);

    // Both enabled: SetEnabled(false) twice in one frame
    // (quirk), second check not short-circuited.
    btn.m_bEnabled = true;
    bomb.m_bEnabled = true;
    btn.Update();
    CHECK(g_setEnabledCount == 4);
    CHECK(!btn.m_bEnabled);

    // Both present but disabled: no disable, and Update
    // never re-enables a disabled button either.
    bomb.m_bEnabled = false;
    grab.m_bEnabled = false;
    btn.m_bEnabled = true;
    btn.Update();
    CHECK(g_setEnabledCount == 4);
    CHECK(btn.m_bEnabled);
    btn.m_bEnabled = false;
    CTouchInterface::m_pWidgets[25] = nullptr;
    CTouchInterface::m_pWidgets[66] = nullptr;
    btn.Update();
    CHECK(g_setEnabledCount == 4);
    CHECK(!btn.m_bEnabled);

    // Virtual dispatch through the base (no vptr assert).
    btn.m_bEnabled = true;
    CWidget* base = &btn;
    CHECK(std::strcmp(base->GetName(), "BT Start") == 0);
    int updatesBefore = g_buttonUpdateCount;
    base->Update();
    CHECK(g_buttonUpdateCount == updatesBefore + 1);
    CHECK(btn.m_bEnabled);

    // Deleting destructor path (real new/delete): the base
    // destructor runs exactly once for the heap object.
    int dtorsBefore = g_widgetDtorCount;
    CWidgetButtonMissionStart* heap =
        new CWidgetButtonMissionStart(
            "start", pos, HID_MAPPING_MISSION_START_AND_CANCEL);
    delete heap;
    CHECK(g_widgetDtorCount == dtorsBefore + 1);

    if (failures == 0)
        std::printf("test_widget_button_mission_start: OK\n");
    return failures ? 1 : 0;
}
