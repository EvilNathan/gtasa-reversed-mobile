// Host tests for CWidgetButtonHydraulics (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak; CRGBA::CRGBA is not reversed yet and has a
// weak inert stub in collision_stubs.cpp, so its stubs here
// are strong. No libc/libm/std::/new/delete/vtable/typeinfo
// stubs.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/WidgetButtonHydraulics.h"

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
static uint32 g_ctorButtonFlags, g_ctorWidgetFlags;
static HIDMapping g_ctorMapping;
static int g_buttonUpdateCount, g_buttonDrawCount;
static bool g_released, g_touched;
static int32 g_taps;
static float g_tapsArg;
static int32 g_inputType;
static bool g_exitVehicle;
static bool g_vehiclePresent;
alignas(16) static uint8 g_vehicleBuf[0x600];
static CVector2D g_touchPos[4], g_touchDelta;
static bool g_touchDown[4];
static int g_deltaCalls, g_posCalls;
struct TexCall {
    void* sprite;
    char name[64];
    bool force;
};
static TexCall g_tex[8];
static int g_texCalls;
struct DrawCall {
    void* sprite;
    CRect rect;
    CRGBA colour;
};
static DrawCall g_draw[8];
static int g_drawCalls;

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
      m_RectScreen(100.0f, 300.0f, 300.0f, 100.0f),
      m_fExtraPaddingScale(1.0f), m_fTapHoldTime(0.0f),
      m_bTaphold(false), m_Color(255, 255, 255, 200),
      m_bEnabled(true), m_bCachedEnabled(true), m_nTouchIndex(1),
      m_nFrameCount(0), m_nFlags(flags), m_fUserData(0.0f),
      m_pHoldEffect(nullptr), m_fHoldEffectPeriod(0.0f) {
    std::memset(m_fTapHistory, 0, sizeof(m_fTapHistory));
}
WEAK CWidget::~CWidget() {}
WEAK void CWidget::SetTexture(CSprite2d& sprite, char* name,
                              bool force) {
    if (g_texCalls < 8) {
        g_tex[g_texCalls].sprite = &sprite;
        std::strncpy(g_tex[g_texCalls].name, name, 63);
        g_tex[g_texCalls].force = force;
    }
    g_texCalls++;
}
WEAK int32 CWidget::GetNumTapsInTime(float time) {
    g_tapsArg = time;
    return g_taps;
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
WEAK bool CWidget::IsReleased(CVector2D*) { return g_released; }
WEAK bool CWidget::IsRegion() { return false; }
WEAK bool CWidget::IsSwiped() { return false; }
WEAK bool CWidget::IsSwipedDown() { return false; }
WEAK bool CWidget::IsSwipedLeft() { return false; }
WEAK bool CWidget::IsSwipedRight() { return false; }
WEAK bool CWidget::IsSwipedUp() { return false; }
WEAK bool CWidget::IsTouched(CVector2D*) { return g_touched; }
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
    g_ctorMapping = mapping;
}
WEAK void CWidgetButton::Update() { g_buttonUpdateCount++; }
WEAK void CWidgetButton::Draw() { g_buttonDrawCount++; }
WEAK void CWidgetButton::DrawHelpIcon(char const*, float, float,
                                      float, int32) {}
WEAK char const* CWidgetButton::GetName() { return "BTN"; }
WEAK bool CWidgetButton::IsButton() { return true; }
WEAK void CWidgetButton::Pulsate() {}
WEAK void CWidgetButton::SetFillSprite(char const*, float, float) {}

WEAK bool CTouchInterface::IsTouchDown(int32 index) {
    return g_touchDown[index];
}
WEAK CVector2D CTouchInterface::GetTouchPosition(int32 index) {
    g_posCalls++;
    return g_touchPos[index];
}

// ---- weak stubs: external asm-labelled symbols --------------------
WEAK void* FindPlayerVehicleStub(int32, bool)
    asm("_Z17FindPlayerVehicleib");
WEAK void* FindPlayerVehicleStub(int32, bool) {
    return g_vehiclePresent ? (void*)g_vehicleBuf : nullptr;
}
WEAK void* PadGetPadStub(int32) asm("_ZN4CPad6GetPadEi");
WEAK void* PadGetPadStub(int32) { return nullptr; }
WEAK bool PadGetExitVehicleStub(void*)
    asm("_ZN4CPad14GetExitVehicleEv");
WEAK bool PadGetExitVehicleStub(void*) { return g_exitVehicle; }
WEAK int32 HIDGetInputTypeStub() asm("_ZN4CHID12GetInputTypeEv");
WEAK int32 HIDGetInputTypeStub() { return g_inputType; }
WEAK CVector2D TouchGetTouchDeltaStub(int32)
    asm("_ZN15CTouchInterface13GetTouchDeltaEi");
WEAK CVector2D TouchGetTouchDeltaStub(int32) {
    g_deltaCalls++;
    return g_touchDelta;
}
WEAK void SpriteDrawStub(CSprite2d& sprite, CRect const& rect,
                         CRGBA const& colour)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA");
WEAK void SpriteDrawStub(CSprite2d& sprite, CRect const& rect,
                         CRGBA const& colour) {
    if (g_drawCalls < 8) {
        g_draw[g_drawCalls].sprite = &sprite;
        g_draw[g_drawCalls].rect = rect;
        g_draw[g_drawCalls].colour = colour;
    }
    g_drawCalls++;
}
WEAK float TimerMsFTimeStepStub asm("_ZN6CTimer12ms_fTimeStepE") =
    0.0f;

static void SetAnglePos(float degrees) {
    // degrees = atan2(-(x-200), y-200) for anchor (200,200).
    double rad = degrees * 3.141592653589793 / 180.0;
    g_touchPos[1] = CVector2D(
        200.0f - (float)(100.0 * std::sin(rad)),
        200.0f + (float)(100.0 * std::cos(rad)));
}

int main() {
    WidgetPosition pos(0.5f, 0.6f, 0.1f, 0.2f);
    CWidgetButtonHydraulics w("hydra", pos);

    // Ctor: hardcoded flags/mapping, pi radians, lock texture.
    CHECK(g_ctorButtonFlags ==
          (uint32)CWidgetButton::BUTTON_FLAGS_TURNS_RED);
    CHECK(g_ctorWidgetFlags == 0);
    CHECK(g_ctorMapping == HID_MAPPING_LOCK_HYDRAULICS);
    CHECK(w.m_eHydraulicState ==
          CWidgetButtonHydraulics::INACTIVE);
    CHECK(w.GetHydraulicState() == 0);
    CHECK(!w.m_bLocked && !w.m_bHasHydraulics);
    CHECK_F(w.fRadians, 3.1415927f);
    CHECK_F(w.fCurRadians, 3.1415927f);
    CHECK_F(w.vCurrAnchor.x, 0.0f);
    CHECK_F(w.vCurrPoint.y, 0.0f);
    CHECK(g_texCalls == 1);
    CHECK(g_tex[0].sprite == &w.m_SpriteLock);
    CHECK(std::strcmp(g_tex[0].name, "lock") == 0);
    CHECK(g_tex[0].force);
    CHECK(std::strcmp(w.GetName(), "Hydraulics") == 0);
    CHECK(w.IsButton());

    // Draw without hydraulics: not even the base draw.
    w.Draw();
    CHECK(g_buttonDrawCount == 0 && g_drawCalls == 0);
    // Unlocked: base draw only, rect untouched.
    w.m_bHasHydraulics = true;
    w.Draw();
    CHECK(g_buttonDrawCount == 1 && g_drawCalls == 0);
    CHECK_F(w.m_RectScreen.left, 100.0f);
    // Locked: rect shrunk in place, right/bottom insets from
    // the already-shrunk left/top (quirk): (150,250,262.5,
    // 137.5); lock sprite white at widget alpha.
    w.m_bLocked = true;
    w.Draw();
    CHECK(g_drawCalls == 1);
    CHECK(g_draw[0].sprite == &w.m_SpriteLock);
    CHECK_F(w.m_RectScreen.left, 150.0f);
    CHECK_F(w.m_RectScreen.top, 250.0f);
    CHECK_F(w.m_RectScreen.right, 262.5f);
    CHECK_F(w.m_RectScreen.bottom, 137.5f);
    CHECK_F(g_draw[0].rect.left, 150.0f);
    CHECK(g_draw[0].colour.r == 255 && g_draw[0].colour.g == 255 &&
          g_draw[0].colour.b == 255 && g_draw[0].colour.a == 200);
    // Second locked Draw shrinks again (quirk).
    w.Draw();
    CHECK(w.m_RectScreen.left > 150.0f);
    w.m_RectScreen = CRect(100.0f, 300.0f, 300.0f, 100.0f);
    w.m_bLocked = false;

    // Update, no vehicle / incapable vehicle: all cleared.
    g_vehiclePresent = false;
    w.m_bLocked = true;
    w.m_eHydraulicState = 5;
    w.Update();
    CHECK(g_buttonUpdateCount == 1);
    CHECK(!w.m_bLocked && !w.m_bHasHydraulics);
    CHECK(w.m_eHydraulicState == 0);
    g_vehiclePresent = true;
    g_vehicleBuf[0x4BA] = 0;
    w.m_bLocked = true;
    w.m_eHydraulicState = 5;
    w.Update();
    CHECK(!w.m_bLocked && w.m_eHydraulicState == 0);
    g_vehicleBuf[0x4BA] = 2; // hydraulics-capable

    // Release toggle: non-touch input toggles unconditionally,
    // locking keeps the state; touch input needs a tap in
    // 0.42s, unlocking clears the state.
    w.m_eHydraulicState = 5;
    g_released = true;
    g_inputType = 1;
    g_taps = 0;
    w.Update();
    CHECK(w.m_bLocked && w.m_bHasHydraulics);
    CHECK(w.m_eHydraulicState == 5);
    g_inputType = 0;
    g_taps = 1;
    w.Update();
    CHECK(!w.m_bLocked && w.m_eHydraulicState == 0);
    CHECK_F(g_tapsArg, 0.42f);
    w.m_eHydraulicState = 5;
    g_taps = 0;
    g_touched = false;
    w.Update(); // no toggle, falls through, nLastTouch == -1
    CHECK(!w.m_bLocked && w.m_eHydraulicState == 5);
    g_released = false;

    // GetExitVehicle clears locked/has/state but falls
    // through (quirk): the release check still runs.
    w.m_bLocked = true;
    g_exitVehicle = true;
    g_released = true;
    g_inputType = 1;
    w.Update();
    CHECK(w.m_bLocked);       // toggled back on after clearing
    CHECK(!w.m_bHasHydraulics); // cleared, not restored
    CHECK(w.m_eHydraulicState == 0);
    g_exitVehicle = false;
    g_released = false;
    w.m_bLocked = false;
    w.m_eHydraulicState = 0;

    // Touched, no movement yet: anchor = rect centre, angle
    // skipped, delta fetched once per axis (quirk).
    g_touched = true;
    g_touchDelta = CVector2D(0.0f, 0.0f);
    g_deltaCalls = 0;
    g_posCalls = 0;
    SetAnglePos(0.0f);
    w.Update();
    CHECK_F(w.vCurrAnchor.x, 200.0f);
    CHECK_F(w.vCurrAnchor.y, 200.0f);
    CHECK(g_deltaCalls == 2);
    CHECK(g_posCalls == 0);
    CHECK(w.m_eHydraulicState == 0);
    CHECK_F(w.fRadians, 3.1415927f); // untouched

    // Movement arms angle tracking; one delta call when |x|
    // already exceeds 2.5, position fetched per axis.
    g_touchDelta = CVector2D(3.0f, 0.0f);
    g_deltaCalls = 0;
    w.Update();
    CHECK(g_deltaCalls == 1);
    CHECK(g_posCalls == 2);
    CHECK(w.m_eHydraulicState ==
          CWidgetButtonHydraulics::BACK_2_ACTIVE);
    CHECK_F(w.fRadians, 0.0f);
    CHECK_F(w.vCurrPoint.x, 200.0f);
    CHECK_F(w.vCurrPoint.y, 300.0f);

    // Sector sweep (45-degree sectors, open intervals).
    struct {
        float degrees;
        int32 state;
    } sectors[] = {
        {45.0f, CWidgetButtonHydraulics::BACK_RIGHT_ACTIVE},
        {90.0f, CWidgetButtonHydraulics::LEFT_2_ACTIVE},
        {135.0f, CWidgetButtonHydraulics::FRONT_LEFT_ACTIVE},
        {180.0f, CWidgetButtonHydraulics::FRONT_2_ACTIVE},
        {-135.0f, CWidgetButtonHydraulics::FRONT_RIGHT_ACTIVE},
        {-90.0f, CWidgetButtonHydraulics::RIGHT_2_ACTIVE},
        {-45.0f, CWidgetButtonHydraulics::BACK_LEFT_ACTIVE},
        {0.0f, CWidgetButtonHydraulics::BACK_2_ACTIVE},
    };
    for (auto& s : sectors) {
        SetAnglePos(s.degrees);
        w.Update();
        CHECK(w.m_eHydraulicState == s.state);
    }
    // NaN angle: state unchanged; fCurRadians never written.
    g_touchPos[1] = CVector2D(NAN, NAN);
    w.Update();
    CHECK(w.m_eHydraulicState ==
          CWidgetButtonHydraulics::BACK_2_ACTIVE);
    CHECK_F(w.fCurRadians, 3.1415927f);

    // Same angle held: timer += ms_fTimeStep/50 per update,
    // locks only once strictly over 2s.
    TimerMsFTimeStepStub = 50.0f;
    SetAnglePos(0.0f);
    w.Update(); // angle changed from NaN: timer reset
    CHECK(!w.m_bLocked);
    w.Update(); // timer 1
    w.Update(); // timer 2, not > 2
    CHECK(!w.m_bLocked);
    w.Update(); // timer 3 > 2
    CHECK(w.m_bLocked);
    TimerMsFTimeStepStub = 0.0f;

    // Tail: untouched + not touch-down resets the shared
    // statics; locked keeps the state.
    g_touched = false;
    g_touchDown[1] = false;
    g_touchDelta = CVector2D(0.0f, 0.0f);
    w.Update();
    CHECK(w.m_eHydraulicState ==
          CWidgetButtonHydraulics::BACK_2_ACTIVE);
    CHECK(w.m_bLocked);
    // nLastTouch was reset: untouched update returns early.
    g_posCalls = 0;
    w.Update();
    CHECK(g_posCalls == 0);

    // Unlocked tail clears the state, but only once the touch
    // is really down no longer.
    w.m_bLocked = false;
    g_touched = true;
    g_touchDelta = CVector2D(3.0f, 0.0f);
    SetAnglePos(90.0f);
    w.Update(); // re-anchor, state LEFT_2
    CHECK(w.m_eHydraulicState ==
          CWidgetButtonHydraulics::LEFT_2_ACTIVE);
    g_touched = false;
    g_touchDown[1] = true;
    w.Update();
    CHECK(w.m_eHydraulicState ==
          CWidgetButtonHydraulics::LEFT_2_ACTIVE);
    g_touchDown[1] = false;
    w.Update();
    CHECK(w.m_eHydraulicState ==
          CWidgetButtonHydraulics::INACTIVE);

    if (failures == 0)
        std::printf("test_widget_button_hydraulics: OK\n");
    return failures ? 1 : 0;
}
