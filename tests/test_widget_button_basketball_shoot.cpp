// Host tests for CWidgetButtonBasketballShoot (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak; CRGBA::CRGBA is not reversed yet and has a
// weak inert stub in collision_stubs.cpp, so its stubs here
// are strong. No libc/libm/std::/new/delete/vtable/typeinfo
// stubs, and the vptr is never asserted.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/WidgetButtonBasketballShoot.h"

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
#define WEAK __attribute__((weak))

// ---- stub control state -------------------------------------------
static uint32 g_ctorButtonFlags, g_ctorWidgetFlags;
static bool g_baseTouched;
static int g_baseTouchedCount;
static CVector2D* g_baseTouchedCoords;
static int g_manageAlphaCount;
static float g_statValue;
static int g_statCount;
static uint16 g_statId;
// Call order log: 'B' base button update, 'T' IsTouched,
// 'A' ManageAlpha.
static char g_order[64];
static int g_orderLen;
static void LogCall(char c) {
    if (g_orderLen < (int)sizeof(g_order) - 1) {
        g_order[g_orderLen++] = c;
        g_order[g_orderLen] = '\0';
    }
}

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
WEAK CWidget::~CWidget() {}
WEAK void CWidget::ManageAlpha() {
    g_manageAlphaCount++;
    LogCall('A');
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
WEAK bool CWidget::IsTouched(CVector2D* coords) {
    g_baseTouchedCount++;
    g_baseTouchedCoords = coords;
    LogCall('T');
    return g_baseTouched;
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
WEAK void CWidgetButton::Update() { LogCall('B'); }
WEAK void CWidgetButton::Draw() {}
WEAK void CWidgetButton::DrawHelpIcon(char const*, float, float,
                                      float, int32) {}
WEAK char const* CWidgetButton::GetName() { return "BTN"; }
WEAK bool CWidgetButton::IsButton() { return true; }
WEAK void CWidgetButton::Pulsate() {}
WEAK void CWidgetButton::SetFillSprite(char const*, float, float) {}

WEAK float GetStatValueStub(uint16 stat)
    asm("_ZN6CStats12GetStatValueEt");
WEAK float GetStatValueStub(uint16 stat) {
    g_statCount++;
    g_statId = stat;
    return g_statValue;
}
WEAK float TimerMsFTimeStepStub asm("_ZN6CTimer12ms_fTimeStepE") =
    0.0f;

static void ResetControls() {
    g_baseTouched = false;
    g_baseTouchedCount = 0;
    g_baseTouchedCoords = nullptr;
    g_manageAlphaCount = 0;
    g_statValue = 0.0f;
    g_statCount = 0;
    g_statId = 0;
    g_orderLen = 0;
    g_order[0] = '\0';
    TimerMsFTimeStepStub = 0.0f;
}

static void CheckColor(CWidgetButtonBasketballShoot& w, int r,
                       int g, int b, int a) {
    CHECK(w.m_Color.r == r);
    CHECK(w.m_Color.g == g);
    CHECK(w.m_Color.b == b);
    CHECK(w.m_Color.a == a);
}

// Overrides IsTouched to prove Update dispatches virtually
// instead of calling CWidget::IsTouched directly.
class DerivedShoot : public CWidgetButtonBasketballShoot {
public:
    bool touched;
    int calls;
    DerivedShoot(char const* name, WidgetPosition const& pos)
        : CWidgetButtonBasketballShoot(name, pos), touched(false),
          calls(0) {}
    bool IsTouched(CVector2D* coords) override {
        calls++;
        CHECK(coords == nullptr);
        return touched;
    }
};

int main() {
    ResetControls();
    WidgetPosition pos(0.5f, 0.6f, 0.1f, 0.2f);
    CWidgetButtonBasketballShoot w("shoot", pos);
    // Hardcoded button/widget flags and mapping (TERAMATI).
    CHECK(g_ctorButtonFlags ==
          (uint32)CWidgetButton::BUTTON_FLAGS_TURNS_RED);
    CHECK(g_ctorWidgetFlags == 4);
    CHECK(w.m_nButtonFlags == 1);
    CHECK(w.m_HIDMapping == HID_MAPPING_BASKETBALL_SHOOT);
    CHECK(std::strcmp(w.GetName(), "Basketball Shoot") == 0);
    CWidget* asWidget = &w;
    CHECK(std::strcmp(asWidget->GetName(), "Basketball Shoot") ==
          0);

    // Not touched: white, alpha untouched, stat never queried,
    // base update -> IsTouched(nullptr) -> ManageAlpha.
    w.m_Color = CRGBA(1, 2, 3, 4);
    w.Update();
    CheckColor(w, 255, 255, 255, 4);
    CHECK(g_statCount == 0);
    CHECK(g_baseTouchedCount == 1);
    CHECK(g_baseTouchedCoords == nullptr);
    CHECK(g_manageAlphaCount == 1);
    CHECK(std::strcmp(g_order, "BTA") == 0);

    // Touched, stat 0: target 0.55, window [0.4675, 0.6325].
    // ms_fTimeStep 5 adds 0.1 to fTimeDown per update.
    ResetControls();
    g_baseTouched = true;
    TimerMsFTimeStepStub = 5.0f;
    w.Update(); // t = 0.1, early ramp (tops out at 200)
    CheckColor(w, 157, 42, 0, 4);
    CHECK(g_statCount == 1);
    CHECK(g_statId == 23);
    w.Update(); // t = 0.2
    CheckColor(w, 114, 85, 0, 4);
    w.Update(); // t = 0.3
    w.Update(); // t = 0.4
    w.Update(); // t = 0.5, inside the window
    CheckColor(w, 0, 255, 0, 4);
    w.Update(); // t = 0.6, still inside
    CheckColor(w, 0, 255, 0, 4);
    w.Update(); // t = 0.7, past the window
    CheckColor(w, 54, 200, 0, 4);
    CHECK(g_manageAlphaCount == 7);

    // Held far too long: red clamps at 255, green at 0.
    TimerMsFTimeStepStub = 5000.0f; // t += 100
    w.Update();
    CheckColor(w, 255, 0, 0, 4);

    // Releasing resets fTimeDown: the next touch starts the
    // ramp from the beginning again.
    g_baseTouched = false;
    TimerMsFTimeStepStub = 5.0f;
    w.Update();
    CheckColor(w, 255, 255, 255, 4);
    g_baseTouched = true;
    w.Update(); // t = 0.1 again
    CheckColor(w, 157, 42, 0, 4);

    // Stat 1000 widens the target to 0.7, window
    // [0.595, 0.805]: t = 0.5 is still on the early ramp.
    g_baseTouched = false;
    w.Update(); // reset fTimeDown
    ResetControls();
    g_baseTouched = true;
    g_statValue = 1000.0f;
    TimerMsFTimeStepStub = 25.0f; // t += 0.5
    w.Update();
    CheckColor(w, 31, 168, 0, 4);

    // NaN time step: fTimeDown becomes NaN and both channels
    // truncate to 0 (original fcvtzs behaviour), blue 0.
    g_baseTouched = false;
    w.Update(); // reset fTimeDown
    g_baseTouched = true;
    g_statValue = 0.0f;
    TimerMsFTimeStepStub =
        std::numeric_limits<float>::quiet_NaN();
    w.Update();
    CheckColor(w, 0, 0, 0, 4);
    g_baseTouched = false;
    w.Update(); // reset the NaN away
    CheckColor(w, 255, 255, 255, 4);

    // Virtual dispatch: a derived IsTouched override is used
    // and the base stub is not consulted.
    DerivedShoot d("shoot", pos);
    ResetControls();
    g_baseTouched = true; // must not be consulted
    d.touched = false;
    d.Update();
    CHECK(d.calls == 1);
    CHECK(g_baseTouchedCount == 0);
    CheckColor(d, 255, 255, 255, 255);
    d.touched = true;
    TimerMsFTimeStepStub = 5.0f;
    d.Update(); // t = 0.1
    CHECK(d.calls == 2);
    CHECK(g_baseTouchedCount == 0);
    CheckColor(d, 157, 42, 0, 255);

    if (failures == 0)
        std::printf("test_widget_button_basketball_shoot: OK\n");
    return failures ? 1 : 0;
}
