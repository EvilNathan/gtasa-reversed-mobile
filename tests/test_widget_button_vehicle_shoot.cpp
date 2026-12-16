// Host tests for CWidgetButtonVehicleShoot (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak; CRGBA::CRGBA and MobileSettings::settings are
// not reversed yet and have weak inert stubs in
// collision_stubs.cpp, so their stubs here are strong. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/WidgetButtonVehicleShoot.h"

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
static uint32 g_ctorButtonFlags, g_ctorWidgetFlags;
static bool g_baseTouched;
static int g_baseTouchedCount;
static CVector2D* g_baseTouchedCoords;
static bool g_implements[128];
static bool g_pressed[128];
static int g_pressedCount;
static HIDMapping g_pressedOrder[8];
static bool g_pressedValueNonNull;
static int g_posId, g_posCount;

// ---- strong stubs: not yet reversed --------------------------------
CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
struct SettingsEntryStub {
    uint8 pad00[0x10];
    int32 value;
    uint8 pad14[0x28 - 0x14];
};
SettingsEntryStub MobileSettingsSettingsStub[8]
    asm("_ZN14MobileSettings8settingsE");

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
WEAK void CWidgetButton::Update() { g_buttonUpdateCount++; }
WEAK void CWidgetButton::Draw() {}
WEAK void CWidgetButton::DrawHelpIcon(char const*, float, float,
                                      float, int32) {}
WEAK char const* CWidgetButton::GetName() { return "BTN"; }
WEAK bool CWidgetButton::IsButton() { return true; }
WEAK void CWidgetButton::Pulsate() {}
WEAK void CWidgetButton::SetFillSprite(char const*, float, float) {}

WEAK bool CHID::Implements(HIDMapping mapping) {
    return g_implements[mapping];
}
WEAK bool CHID::IsPressed(HIDMapping mapping, float* value) {
    if (value)
        g_pressedValueNonNull = true;
    if (g_pressedCount < 8)
        g_pressedOrder[g_pressedCount] = mapping;
    g_pressedCount++;
    return g_pressed[mapping];
}
WEAK void GetWidgetPositionStub(int32 id, float& x, float& y,
                                float& sx, float& sy)
    asm("_ZN15CTouchInterface17GetWidgetPositionENS_"
        "17WidgetPositionIDsERfS1_S1_S1_");
WEAK void GetWidgetPositionStub(int32 id, float& x, float& y,
                                float& sx, float& sy) {
    g_posId = id;
    g_posCount++;
    x = (float)id;
    y = (float)id + 0.1f;
    sx = (float)id + 0.2f;
    sy = (float)id + 0.3f;
}

static void ResetControls() {
    g_buttonUpdateCount = 0;
    g_baseTouched = false;
    g_baseTouchedCount = 0;
    g_baseTouchedCoords = nullptr;
    std::memset(g_implements, 0, sizeof(g_implements));
    std::memset(g_pressed, 0, sizeof(g_pressed));
    g_pressedCount = 0;
    g_pressedValueNonNull = false;
    g_posId = -1;
    g_posCount = 0;
    MobileSettingsSettingsStub[3].value = 0;
}

int main() {
    ResetControls();
    WidgetPosition pos(0.5f, 0.6f, 0.1f, 0.2f);
    CWidgetButtonVehicleShoot left("shoot", pos,
                                   HID_MAPPING_VEHICLE_LOOK_LEFT);
    // Hardcoded button/widget flags (TERAMATI).
    CHECK(g_ctorButtonFlags ==
          (uint32)CWidgetButton::BUTTON_FLAGS_TURNS_RED);
    CHECK(g_ctorWidgetFlags == 0);
    CHECK(left.m_nButtonFlags == 1);
    CHECK(left.m_HIDMapping == HID_MAPPING_VEHICLE_LOOK_LEFT);
    CHECK(std::strcmp(left.GetName(), "BTN VEH SHOOT") == 0);

    // UpdatePosition: steer position unless steer type == 1.
    left.Update();
    CHECK(g_buttonUpdateCount == 1); // base update first
    CHECK(g_posCount == 1 && g_posId == 5); // STEER_LEFT
    CHECK_F(left.m_fOriginX, 5.0f);
    CHECK_F(left.m_fOriginY, 5.1f);
    CHECK_F(left.m_fScaleX, 5.2f);
    CHECK_F(left.m_fScaleY, 5.3f);
    MobileSettingsSettingsStub[3].value = 1;
    left.UpdatePosition();
    CHECK(g_posId == 10); // VEHICLE_SHOOT_LEFT
    CHECK_F(left.m_fOriginX, 10.0f);
    MobileSettingsSettingsStub[3].value = 2; // only exactly 1
    left.UpdatePosition();
    CHECK(g_posId == 5);

    CWidgetButtonVehicleShoot right("shoot", pos,
                                    HID_MAPPING_VEHICLE_LOOK_RIGHT);
    right.UpdatePosition();
    CHECK(g_posId == 6); // STEER_RIGHT
    MobileSettingsSettingsStub[3].value = 1;
    right.UpdatePosition();
    CHECK(g_posId == 11); // VEHICLE_SHOOT_RIGHT
    CHECK_F(right.m_fScaleY, 11.3f);

    // Other mapping: no fetch, origin/scale zeroed (quirk).
    CWidgetButtonVehicleShoot other("shoot", pos,
                                    HID_MAPPING_ATTACK);
    ResetControls();
    other.UpdatePosition();
    CHECK(g_posCount == 0);
    CHECK_F(other.m_fOriginX, 0.0f);
    CHECK_F(other.m_fOriginY, 0.0f);
    CHECK_F(other.m_fScaleX, 0.0f);
    CHECK_F(other.m_fScaleY, 0.0f);

    // IsTouched: no HID -> base test with coords passed on.
    CVector2D coords(1.0f, 2.0f);
    ResetControls();
    g_baseTouched = true;
    CHECK(left.IsTouched(&coords));
    CHECK(g_baseTouchedCount == 1);
    CHECK(g_baseTouchedCoords == &coords);
    // HID implements mapping -> pressed state, coords ignored.
    ResetControls();
    g_implements[HID_MAPPING_VEHICLE_LOOK_LEFT] = true;
    g_pressed[HID_MAPPING_VEHICLE_LOOK_LEFT] = true;
    CHECK(left.IsTouched(&coords));
    CHECK(g_baseTouchedCount == 0);
    CHECK(g_pressedCount == 1);
    CHECK(g_pressedOrder[0] == HID_MAPPING_VEHICLE_LOOK_LEFT);
    CHECK(!g_pressedValueNonNull);
    g_pressed[HID_MAPPING_VEHICLE_LOOK_LEFT] = false;
    g_baseTouched = true; // must not be consulted
    CHECK(!left.IsTouched(&coords));
    CHECK(g_baseTouchedCount == 0);

    // IsHeldDown: no HID -> CWidget::IsTouched(nullptr) quirk.
    ResetControls();
    g_baseTouched = true;
    CHECK(left.IsHeldDown());
    CHECK(g_baseTouchedCount == 1);
    CHECK(g_baseTouchedCoords == nullptr);
    // Only own mapping implemented -> still fallback.
    ResetControls();
    g_implements[HID_MAPPING_VEHICLE_LOOK_LEFT] = true;
    g_pressed[HID_MAPPING_VEHICLE_LOOK_LEFT] = true;
    g_baseTouched = false;
    CHECK(!left.IsHeldDown());
    CHECK(g_baseTouchedCount == 1);
    CHECK(g_pressedCount == 0);
    // Only ATTACK implemented -> fallback too.
    ResetControls();
    g_implements[HID_MAPPING_ATTACK] = true;
    g_baseTouched = true;
    CHECK(left.IsHeldDown());
    CHECK(g_baseTouchedCount == 1);
    // Both implemented, own not pressed -> false, no fallback,
    // ATTACK pressed state not even queried.
    ResetControls();
    g_implements[HID_MAPPING_VEHICLE_LOOK_LEFT] = true;
    g_implements[HID_MAPPING_ATTACK] = true;
    g_pressed[HID_MAPPING_ATTACK] = true;
    g_baseTouched = true;
    CHECK(!left.IsHeldDown());
    CHECK(g_baseTouchedCount == 0);
    CHECK(g_pressedCount == 1);
    // Both pressed -> true, queried own then ATTACK.
    g_pressed[HID_MAPPING_VEHICLE_LOOK_LEFT] = true;
    g_pressedCount = 0;
    CHECK(left.IsHeldDown());
    CHECK(g_pressedCount == 2);
    CHECK(g_pressedOrder[0] == HID_MAPPING_VEHICLE_LOOK_LEFT);
    CHECK(g_pressedOrder[1] == HID_MAPPING_ATTACK);
    CHECK(!g_pressedValueNonNull);
    // Own pressed, ATTACK not -> false.
    g_pressed[HID_MAPPING_ATTACK] = false;
    CHECK(!left.IsHeldDown());

    if (failures == 0)
        std::printf("test_widget_button_vehicle_shoot: OK\n");
    return failures ? 1 : 0;
}
