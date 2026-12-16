// Host tests for CWidgetButtonVCShoot (reversed, not
// device-verified). Stubs for symbols already reversed in
// the repo are weak; CRGBA::CRGBA and FindPlayerPed are not
// reversed yet and have weak inert stubs in
// collision_stubs.cpp, so their stubs here are strong. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs, and the
// vptr is never asserted.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/WidgetButtonVCShoot.h"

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
static uint32 g_ctorButtonFlags, g_ctorWidgetFlags;
static char const* g_ctorTextureName;
static int g_buttonUpdateCount;
static int g_setTextureCount;
static CSprite2d* g_setTextureSprite;
static char* g_setTextureName;
static bool g_setTextureForce;
static void* g_pedQueue[8];
static int g_pedQueueLen;
static int g_findPedCount;
static int32 g_findPedArg;
static int32 g_inputType;
static int g_inputTypeCount;
static void const* g_jetPackTask;
static int g_jetPackCount;
static void const* g_jetPackArg;

// ---- strong stubs: not yet reversed --------------------------------
CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
void* FindPlayerPedStub(int32 player) asm("_Z13FindPlayerPedi");
void* FindPlayerPedStub(int32 player) {
    g_findPedArg = player;
    int index = g_findPedCount++;
    if (index < g_pedQueueLen)
        return g_pedQueue[index];
    return g_pedQueueLen ? g_pedQueue[g_pedQueueLen - 1]
                         : nullptr;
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
WEAK void CWidget::SetTexture(CSprite2d& sprite, char* name,
                              bool force) {
    g_setTextureCount++;
    g_setTextureSprite = &sprite;
    g_setTextureName = name;
    g_setTextureForce = force;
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
    g_ctorTextureName = textureName;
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

WEAK int32 GetInputTypeStub() asm("_ZN4CHID12GetInputTypeEv");
WEAK int32 GetInputTypeStub() {
    g_inputTypeCount++;
    return g_inputType;
}
WEAK void const* GetTaskJetPackStub(void const* intelligence)
    asm("_ZNK16CPedIntelligence14GetTaskJetPackEv");
WEAK void const* GetTaskJetPackStub(void const* intelligence) {
    g_jetPackCount++;
    g_jetPackArg = intelligence;
    return g_jetPackTask;
}

static void ResetControls() {
    g_buttonUpdateCount = 0;
    g_setTextureCount = 0;
    g_setTextureSprite = nullptr;
    g_setTextureName = nullptr;
    g_setTextureForce = true; // Update must clear it (force=false)
    g_pedQueueLen = 0;
    g_findPedCount = 0;
    g_findPedArg = 0;
    g_inputType = 0;
    g_inputTypeCount = 0;
    g_jetPackTask = nullptr;
    g_jetPackCount = 0;
    g_jetPackArg = nullptr;
}

static void QueuePed(void* ped) {
    g_pedQueueLen = 1;
    g_pedQueue[0] = ped;
}

static bool TextureIs(char const* name) {
    return g_setTextureName != nullptr &&
           std::strcmp(g_setTextureName, name) == 0;
}

int main() {
    ResetControls();
    WidgetPosition pos(0.5f, 0.6f, 0.1f, 0.2f);
    CWidgetButtonVCShoot btn("shoot", pos);
    // Hardcoded flags/mapping (TERAMATI).
    CHECK(g_ctorTextureName != nullptr &&
          std::strcmp(g_ctorTextureName, "shoot") == 0);
    CHECK(g_ctorButtonFlags ==
          (uint32)CWidgetButton::BUTTON_FLAGS_TURNS_RED);
    CHECK(g_ctorWidgetFlags == 256);
    CHECK(btn.m_nButtonFlags == 1);
    CHECK(btn.m_nFlags == 256);
    CHECK(btn.m_HIDMapping == HID_MAPPING_ATTACK);
    CHECK(std::strcmp(btn.GetName(), "VC Shoot") == 0);
    CHECK(sizeof(CWidgetButtonVCShoot) == 0xC8);

    // Fake peds: m_pPedIntelligence at +0x538, weapon slots
    // (stride 0x20, type int32 at +0) at +0x730,
    // m_nCurrentWeapon (int8) at +0x8DC.
    alignas(8) static char ped[0x900];
    alignas(8) static char ped2[0x900];
    alignas(8) static char intelligence[0x10];
    alignas(8) static char intelligence2[0x10];
    alignas(8) static char jetPackTask[0x10];
    std::memset(ped, 0, sizeof(ped));
    std::memset(ped2, 0, sizeof(ped2));
    *reinterpret_cast<void**>(ped + 0x538) = intelligence;
    *reinterpret_cast<void**>(ped2 + 0x538) = intelligence2;
    auto setWeapon = [](char* p, int8 slot, int32 type) {
        *reinterpret_cast<int8*>(p + 0x8DC) = slot;
        *reinterpret_cast<int32*>(p + 0x730 + slot * 0x20) = type;
    };

    // Update, no ped, touch input: base update, "shoot"
    // texture unforced, mapping rewritten to ATTACK, one
    // ped lookup, no jetpack check.
    ResetControls();
    g_inputType = 0;
    g_jetPackTask = jetPackTask;
    btn.m_HIDMapping = HID_MAPPING_FLIGHT_SECONDARY_ATTACK;
    btn.Update();
    CHECK(g_buttonUpdateCount == 1);
    CHECK(g_setTextureCount == 1);
    CHECK(g_setTextureSprite == &btn.m_Sprite);
    CHECK(TextureIs("shoot"));
    CHECK(!g_setTextureForce);
    CHECK(g_inputTypeCount == 1);
    CHECK(g_findPedCount == 1 && g_findPedArg == -1);
    CHECK(g_jetPackCount == 0);
    CHECK(btn.m_HIDMapping == HID_MAPPING_ATTACK);

    // Current weapon is the camera (43): "hud_camera". The
    // second lookup's ped is the one read (quirk), so queue
    // a non-camera ped first and a camera ped second.
    ResetControls();
    setWeapon(ped, 0, 22);
    setWeapon(ped2, 2, 43);
    g_pedQueue[0] = ped;
    g_pedQueue[1] = ped2;
    g_pedQueueLen = 2;
    btn.Update();
    CHECK(TextureIs("hud_camera"));
    CHECK(!g_setTextureForce);
    CHECK(g_findPedCount == 2 && g_findPedArg == -1);
    CHECK(btn.m_HIDMapping == HID_MAPPING_ATTACK);

    // Any other weapon type keeps "shoot".
    const int32 otherTypes[] = {0, 42, 44, -1, 100};
    for (int32 type : otherTypes) {
        ResetControls();
        setWeapon(ped, 1, type);
        QueuePed(ped);
        btn.Update();
        CHECK(TextureIs("shoot"));
        CHECK(g_findPedCount == 2);
    }

    // Negative current slot reads before the slots (quirk,
    // no bounds check): type 43 at 0x730 - 0x20.
    ResetControls();
    *reinterpret_cast<int8*>(ped + 0x8DC) = -1;
    *reinterpret_cast<int32*>(ped + 0x730 - 0x20) = 43;
    QueuePed(ped);
    btn.Update();
    CHECK(TextureIs("hud_camera"));

    // Joypad input (1): jetpack ignored, mapping ATTACK.
    ResetControls();
    setWeapon(ped, 0, 22);
    QueuePed(ped);
    g_inputType = 1;
    g_jetPackTask = jetPackTask;
    btn.m_HIDMapping = HID_MAPPING_FLIGHT_SECONDARY_ATTACK;
    btn.Update();
    CHECK(g_findPedCount == 2);
    CHECK(g_jetPackCount == 0);
    CHECK(btn.m_HIDMapping == HID_MAPPING_ATTACK);

    // Keyboard input (2), no ped: texture lookup and the
    // keyboard-branch lookup both fail, mapping ATTACK.
    ResetControls();
    g_inputType = 2;
    btn.m_HIDMapping = HID_MAPPING_FLIGHT_SECONDARY_ATTACK;
    btn.Update();
    CHECK(TextureIs("shoot"));
    CHECK(g_findPedCount == 2);
    CHECK(g_jetPackCount == 0);
    CHECK(btn.m_HIDMapping == HID_MAPPING_ATTACK);

    // Keyboard, ped without jetpack: four lookups, the
    // fourth result's intelligence is queried (quirk).
    ResetControls();
    setWeapon(ped, 0, 43);
    g_pedQueue[0] = ped;
    g_pedQueue[1] = ped;
    g_pedQueue[2] = ped;
    g_pedQueue[3] = ped2;
    g_pedQueueLen = 4;
    g_inputType = 2;
    g_jetPackTask = nullptr;
    btn.Update();
    CHECK(TextureIs("hud_camera"));
    CHECK(g_findPedCount == 4 && g_findPedArg == -1);
    CHECK(g_jetPackCount == 1);
    CHECK(g_jetPackArg == intelligence2);
    CHECK(btn.m_HIDMapping == HID_MAPPING_ATTACK);

    // Keyboard, jetpack task present: mapping becomes
    // FLIGHT_SECONDARY_ATTACK (89).
    ResetControls();
    setWeapon(ped, 0, 22);
    QueuePed(ped);
    g_inputType = 2;
    g_jetPackTask = jetPackTask;
    btn.Update();
    CHECK(TextureIs("shoot"));
    CHECK(g_findPedCount == 4);
    CHECK(g_jetPackCount == 1);
    CHECK(g_jetPackArg == intelligence);
    CHECK(btn.m_HIDMapping ==
          HID_MAPPING_FLIGHT_SECONDARY_ATTACK);
    CHECK(btn.m_HIDMapping == 89);

    // Back to touch: mapping rewritten to ATTACK again.
    ResetControls();
    QueuePed(ped);
    g_inputType = 0;
    btn.Update();
    CHECK(btn.m_HIDMapping == HID_MAPPING_ATTACK);

    if (failures == 0)
        std::printf("test_widget_button_vc_shoot: OK\n");
    return failures ? 1 : 0;
}
