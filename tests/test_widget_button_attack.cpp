// Host tests for CWidgetButtonAttack (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak; CRGBA::CRGBA and FindPlayerPed are not
// reversed yet and have weak inert stubs in
// collision_stubs.cpp, so their stubs here are strong. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs, and the
// vptr is never asserted.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/WidgetButtonAttack.h"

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
    g_setTextureForce = false;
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

int main() {
    ResetControls();
    WidgetPosition pos(0.5f, 0.6f, 0.1f, 0.2f);
    CWidgetButtonAttack btn("shoot", pos);
    // Hardcoded flags/mapping (TERAMATI).
    CHECK(g_ctorTextureName != nullptr &&
          std::strcmp(g_ctorTextureName, "shoot") == 0);
    CHECK(g_ctorButtonFlags ==
          (uint32)CWidgetButton::BUTTON_FLAGS_TURNS_RED);
    CHECK(g_ctorWidgetFlags == 256);
    CHECK(btn.m_nButtonFlags == 1);
    CHECK(btn.m_nFlags == 256);
    CHECK(btn.m_HIDMapping == HID_MAPPING_ATTACK);
    CHECK(std::strcmp(btn.GetName(), "BTN ATK") == 0);
    CHECK(sizeof(CWidgetButtonAttack) == 0xC8);

    // Fake ped: m_pPedIntelligence at +0x538, weapon slots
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
    int8& currentWeapon =
        *reinterpret_cast<int8*>(ped + 0x8DC);
    auto setWeaponType = [&](int32 type) {
        *reinterpret_cast<int32*>(ped + 0x730 +
                                  currentWeapon * 0x20) = type;
    };

    // GetTextureName with no ped: default, one lookup.
    ResetControls();
    CHECK(std::strcmp(btn.GetTextureName(), "shoot") == 0);
    CHECK(g_findPedCount == 1 && g_findPedArg == -1);

    // Table types (mask 0..18, 37, 39..42, 44..46).
    struct Case {
        int32 type;
        char const* name;
    };
    const Case cases[] = {
        {0, "punch"},          {1, "brassknuckle"},
        {2, "hud_golfclub"},   {3, "hud_nightstick"},
        {4, "hud_knife"},      {5, "hud_bat"},
        {6, "shovel"},         {7, "hud_poolcue"},
        {8, "hud_katana"},     {9, "hud_chainsaw"},
        {10, "hud_dildo1"},    {11, "hud_dildo1"},
        {12, "hud_dildo2"},    {13, "hud_dildo2"},
        {14, "hud_flowers"},   {15, "hud_cane"},
        {16, "hud_throw"},     {17, "hud_teargas"},
        {18, "hud_throw"},     {37, "flamethrower"},
        {39, "hud_throw"},     {40, "hud_detonator"},
        {41, "hud_spraycan"},  {42, "hud_extinguisher"},
        {44, "goggles"},       {45, "goggles"},
        {46, "punch"},
        // Outside the mask / out of range: default "shoot".
        {19, "shoot"}, {22, "shoot"}, {29, "shoot"},
        {36, "shoot"}, {38, "shoot"}, {43, "shoot"},
        {47, "shoot"}, {100, "shoot"}, {-1, "shoot"},
    };
    currentWeapon = 2;
    for (const Case& c : cases) {
        ResetControls();
        QueuePed(ped);
        setWeaponType(c.type);
        char const* name = btn.GetTextureName();
        if (std::strcmp(name, c.name) != 0)
            std::printf("type %d: got %s want %s\n", c.type,
                        name, c.name);
        CHECK(std::strcmp(name, c.name) == 0);
        CHECK(g_findPedCount == 1 && g_findPedArg == -1);
    }

    // Negative current slot reads before the slots (quirk,
    // no bounds check): type at 0x730 - 0x20.
    ResetControls();
    QueuePed(ped);
    currentWeapon = -1;
    *reinterpret_cast<int32*>(ped + 0x730 - 0x20) = 8;
    CHECK(std::strcmp(btn.GetTextureName(), "hud_katana") == 0);
    currentWeapon = 0;
    setWeaponType(22); // pistol: "shoot"

    // Update, touch input: base update, forced texture,
    // mapping rewritten to ATTACK, no jetpack check.
    ResetControls();
    QueuePed(ped);
    g_inputType = 0;
    g_jetPackTask = jetPackTask;
    btn.m_HIDMapping = HID_MAPPING_FLIGHT_PRIMARY_ATTACK;
    btn.Update();
    CHECK(g_buttonUpdateCount == 1);
    CHECK(g_setTextureCount == 1);
    CHECK(g_setTextureSprite == &btn.m_Sprite);
    CHECK(g_setTextureName != nullptr &&
          std::strcmp(g_setTextureName, "shoot") == 0);
    CHECK(g_setTextureForce);
    CHECK(g_inputTypeCount == 1);
    CHECK(g_findPedCount == 1); // only GetTextureName's
    CHECK(g_jetPackCount == 0);
    CHECK(btn.m_HIDMapping == HID_MAPPING_ATTACK);

    // Update, joypad input (1): same, jetpack ignored.
    ResetControls();
    QueuePed(ped);
    g_inputType = 1;
    g_jetPackTask = jetPackTask;
    btn.Update();
    CHECK(g_findPedCount == 1);
    CHECK(g_jetPackCount == 0);
    CHECK(btn.m_HIDMapping == HID_MAPPING_ATTACK);

    // Update, keyboard input (2), no ped: second lookup
    // fails, mapping stays ATTACK, no third lookup.
    ResetControls();
    g_inputType = 2;
    btn.m_HIDMapping = HID_MAPPING_FLIGHT_PRIMARY_ATTACK;
    btn.Update();
    CHECK(g_setTextureCount == 1);
    CHECK(std::strcmp(g_setTextureName, "shoot") == 0);
    CHECK(g_findPedCount == 2);
    CHECK(g_jetPackCount == 0);
    CHECK(btn.m_HIDMapping == HID_MAPPING_ATTACK);

    // Update, keyboard, ped without jetpack: three lookups,
    // intelligence of the third result is queried.
    ResetControls();
    g_pedQueue[0] = ped;
    g_pedQueue[1] = ped;
    g_pedQueue[2] = ped2;
    g_pedQueueLen = 3;
    g_inputType = 2;
    g_jetPackTask = nullptr;
    currentWeapon = 0;
    setWeaponType(4); // hud_knife
    btn.Update();
    CHECK(std::strcmp(g_setTextureName, "hud_knife") == 0);
    CHECK(g_findPedCount == 3 && g_findPedArg == -1);
    CHECK(g_jetPackCount == 1);
    CHECK(g_jetPackArg == intelligence2);
    CHECK(btn.m_HIDMapping == HID_MAPPING_ATTACK);

    // Update, keyboard, jetpack task present: mapping
    // becomes FLIGHT_PRIMARY_ATTACK (88).
    ResetControls();
    QueuePed(ped);
    g_inputType = 2;
    g_jetPackTask = jetPackTask;
    btn.Update();
    CHECK(g_findPedCount == 3);
    CHECK(g_jetPackCount == 1);
    CHECK(g_jetPackArg == intelligence);
    CHECK(btn.m_HIDMapping ==
          HID_MAPPING_FLIGHT_PRIMARY_ATTACK);
    CHECK(btn.m_HIDMapping == 88);

    // Back to touch: mapping rewritten to ATTACK again.
    ResetControls();
    QueuePed(ped);
    g_inputType = 0;
    btn.Update();
    CHECK(btn.m_HIDMapping == HID_MAPPING_ATTACK);

    if (failures == 0)
        std::printf("test_widget_button_attack: OK\n");
    return failures ? 1 : 0;
}
