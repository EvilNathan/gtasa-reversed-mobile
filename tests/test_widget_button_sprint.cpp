// Host tests for CWidgetButtonSprint (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak; CRGBA::CRGBA and FindPlayerPed are not
// reversed yet and have weak inert stubs in
// collision_stubs.cpp, so their stubs here are strong. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/WidgetButtonSprint.h"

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
static int g_buttonUpdateCount;
static char const* g_fillName;
static float g_fillTop, g_fillBottom;
static int g_fillCount;
static bool g_baseDoubleTapped;
static int g_baseDoubleTappedCount;
static int g_baseDrawHelpCount;
static char const* g_baseDrawName;
static float g_baseDrawX, g_baseDrawY, g_baseDrawZ;
static int32 g_baseDrawType;
static bool g_implements[128];
static HIDMapping g_implementsArg;
static bool g_released[128];
static int g_releasedCount;
static HIDMapping g_releasedArg;
static int g_hidDrawCount;
static char const* g_hidDrawName;
static HIDMapping g_hidDrawMapping;
static float g_hidDrawX, g_hidDrawY, g_hidDrawZ;
static int32 g_hidDrawType;
static bool g_hidDrawFlag;
static void* g_ped;
static int g_findPedCount;
static int32 g_findPedArg;
static float g_modifier;
static int g_modifierCount;
static int32 g_modifierArg;

// ---- strong stubs: not yet reversed --------------------------------
CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
void* FindPlayerPedStub(int32 player) asm("_Z13FindPlayerPedi");
void* FindPlayerPedStub(int32 player) {
    g_findPedCount++;
    g_findPedArg = player;
    return g_ped;
}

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
WEAK bool CWidget::IsDoubleTapped() {
    g_baseDoubleTappedCount++;
    return g_baseDoubleTapped;
}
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
WEAK void CWidgetButton::DrawHelpIcon(char const* name, float x,
                                      float y, float z,
                                      int32 type) {
    g_baseDrawHelpCount++;
    g_baseDrawName = name;
    g_baseDrawX = x;
    g_baseDrawY = y;
    g_baseDrawZ = z;
    g_baseDrawType = type;
}
WEAK char const* CWidgetButton::GetName() { return "BTN"; }
WEAK bool CWidgetButton::IsButton() { return true; }
WEAK void CWidgetButton::Pulsate() {}
WEAK void CWidgetButton::SetFillSprite(char const* name,
                                       float tvTop,
                                       float tvBottom) {
    g_fillCount++;
    g_fillName = name;
    g_fillTop = tvTop;
    g_fillBottom = tvBottom;
    m_fTVTop = tvTop;
    m_fTVBottom = tvBottom;
}

WEAK bool CHID::Implements(HIDMapping mapping) {
    g_implementsArg = mapping;
    return g_implements[mapping];
}
WEAK bool CHID::IsReleased(HIDMapping mapping) {
    g_releasedCount++;
    g_releasedArg = mapping;
    return g_released[mapping];
}
WEAK void CHID::DrawHelpIcon(char const* name,
                             HIDMapping mapping, float x,
                             float y, float z, int32 type,
                             bool flag) {
    g_hidDrawCount++;
    g_hidDrawName = name;
    g_hidDrawMapping = mapping;
    g_hidDrawX = x;
    g_hidDrawY = y;
    g_hidDrawZ = z;
    g_hidDrawType = type;
    g_hidDrawFlag = flag;
}
WEAK float GetFatAndMuscleModifierStub(int32 ability)
    asm("_ZN6CStats23GetFatAndMuscleModifierE"
        "17eStatModAbilities");
WEAK float GetFatAndMuscleModifierStub(int32 ability) {
    g_modifierCount++;
    g_modifierArg = ability;
    return g_modifier;
}

static void ResetControls() {
    g_buttonUpdateCount = 0;
    g_fillCount = 0;
    g_baseDoubleTapped = false;
    g_baseDoubleTappedCount = 0;
    g_baseDrawHelpCount = 0;
    std::memset(g_implements, 0, sizeof(g_implements));
    std::memset(g_released, 0, sizeof(g_released));
    g_releasedCount = 0;
    g_hidDrawCount = 0;
    g_ped = nullptr;
    g_findPedCount = 0;
    g_modifier = 150.0f;
    g_modifierCount = 0;
}

int main() {
    ResetControls();
    WidgetPosition pos(0.5f, 0.6f, 0.1f, 0.2f);
    CWidgetButtonSprint btn("sprintbtn", pos);
    // Hardcoded flags/mapping and fill sprite (TERAMATI).
    CHECK(g_ctorButtonFlags ==
          (uint32)CWidgetButton::BUTTON_FLAGS_TURNS_RED);
    CHECK(g_ctorWidgetFlags == WIDGET_FLAG_ALLLOW_SLIDING_TOUCH);
    CHECK(btn.m_nButtonFlags == 1);
    CHECK(btn.m_HIDMapping == HID_MAPPING_SPRINT);
    CHECK(g_fillCount == 1);
    CHECK(std::strcmp(g_fillName, "sprint") == 0);
    CHECK_F(g_fillTop, 0.12f);
    CHECK_F(g_fillBottom, 0.88f);
    CHECK(std::strcmp(btn.GetName(), "BTN SPRINT") == 0);

    // Fake ped: m_pPlayerData at +0x540, m_fSprintEnergy at
    // playerData+0x24.
    alignas(8) static char ped[0x548];
    alignas(8) static char playerData[0x28];
    std::memset(ped, 0, sizeof(ped));
    std::memset(playerData, 0, sizeof(playerData));
    *reinterpret_cast<void**>(ped + 0x540) = playerData;
    float& energy = *reinterpret_cast<float*>(playerData + 0x24);

    // Update with no ped: base update only, fill untouched.
    ResetControls();
    btn.m_fFillLevel = 0.42f;
    btn.Update();
    CHECK(g_buttonUpdateCount == 1);
    CHECK(g_findPedCount == 1 && g_findPedArg == -1);
    CHECK(g_modifierCount == 0);
    CHECK_F(btn.m_fFillLevel, 0.42f);

    // Update with ped: 1 - (energy+150)/(modifier+150),
    // FindPlayerPed called twice, ability 7.
    ResetControls();
    g_ped = ped;
    g_modifier = 150.0f; // denominator 300
    energy = 0.0f;
    btn.Update();
    CHECK(g_buttonUpdateCount == 1);
    CHECK(g_findPedCount == 2 && g_findPedArg == -1);
    CHECK(g_modifierCount == 1 && g_modifierArg == 7);
    CHECK_F(btn.m_fFillLevel, 0.5f);
    energy = 150.0f;
    btn.Update();
    CHECK_F(btn.m_fFillLevel, 0.0f);
    energy = -150.0f;
    btn.Update();
    CHECK_F(btn.m_fFillLevel, 1.0f);
    energy = 450.0f; // 1 - 2 = -1, clamped to 0
    btn.Update();
    CHECK_F(btn.m_fFillLevel, 0.0f);
    energy = -300.0f; // 1 + 0.5 = 1.5, clamped to 1
    btn.Update();
    CHECK_F(btn.m_fFillLevel, 1.0f);
    g_modifier = 450.0f; // denominator 600
    energy = 150.0f;
    btn.Update();
    CHECK_F(btn.m_fFillLevel, 0.5f);

    // IsDoubleTapped: JUMP implemented -> IsReleased(JUMP),
    // base not consulted (quirk).
    ResetControls();
    g_implements[HID_MAPPING_JUMP] = true;
    g_released[HID_MAPPING_JUMP] = true;
    CHECK(btn.IsDoubleTapped());
    CHECK(g_implementsArg == HID_MAPPING_JUMP);
    CHECK(g_releasedCount == 1);
    CHECK(g_releasedArg == HID_MAPPING_JUMP);
    CHECK(g_baseDoubleTappedCount == 0);
    g_released[HID_MAPPING_JUMP] = false;
    g_baseDoubleTapped = true; // must not be consulted
    CHECK(!btn.IsDoubleTapped());
    CHECK(g_baseDoubleTappedCount == 0);
    // Only SPRINT implemented -> still the base path.
    ResetControls();
    g_implements[HID_MAPPING_SPRINT] = true;
    g_baseDoubleTapped = true;
    CHECK(btn.IsDoubleTapped());
    CHECK(g_implementsArg == HID_MAPPING_JUMP);
    CHECK(g_releasedCount == 0);
    CHECK(g_baseDoubleTappedCount == 1);
    g_baseDoubleTapped = false;
    CHECK(!btn.IsDoubleTapped());

    // DrawHelpIcon: SPRINT implemented -> CHID version with
    // flag=false, base not called.
    ResetControls();
    g_implements[HID_MAPPING_SPRINT] = true;
    btn.DrawHelpIcon("icon", 1.0f, 2.0f, 3.0f, 200);
    CHECK(g_implementsArg == HID_MAPPING_SPRINT);
    CHECK(g_hidDrawCount == 1);
    CHECK(std::strcmp(g_hidDrawName, "icon") == 0);
    CHECK(g_hidDrawMapping == HID_MAPPING_SPRINT);
    CHECK_F(g_hidDrawX, 1.0f);
    CHECK_F(g_hidDrawY, 2.0f);
    CHECK_F(g_hidDrawZ, 3.0f);
    CHECK(g_hidDrawType == 200);
    CHECK(!g_hidDrawFlag);
    CHECK(g_baseDrawHelpCount == 0);
    // Not implemented -> CWidgetButton version, args passed on.
    ResetControls();
    btn.DrawHelpIcon("icon2", 4.0f, 5.0f, 6.0f, 128);
    CHECK(g_hidDrawCount == 0);
    CHECK(g_baseDrawHelpCount == 1);
    CHECK(std::strcmp(g_baseDrawName, "icon2") == 0);
    CHECK_F(g_baseDrawX, 4.0f);
    CHECK_F(g_baseDrawY, 5.0f);
    CHECK_F(g_baseDrawZ, 6.0f);
    CHECK(g_baseDrawType == 128);

    if (failures == 0)
        std::printf("test_widget_button_sprint: OK\n");
    return failures ? 1 : 0;
}
