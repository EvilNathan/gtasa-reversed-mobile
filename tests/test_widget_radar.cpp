// Host tests for CWidgetRadar (reversed, not
// device-verified). Stubs for symbols already reversed in
// the repo are weak and come first, out-of-line; CRGBA is
// not reversed yet and has a weak inert stub in
// collision_stubs.cpp, so its stub here is strong. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs.

#undef NDEBUG
#include <cassert>
#include "../source/game/HUD/WidgetRadar.h"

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
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)
#define WEAK __attribute__((weak))

// ---- stub control state -------------------------------------------
static char g_log[64];
static int g_logLen;
static void Log(char c) {
    if (g_logLen < 63)
        g_log[g_logLen++] = c;
    g_log[g_logLen] = '\0';
}
static char g_baseName[64];
static uint32 g_baseFlags;
static HIDMapping g_baseMapping;
static int g_spriteCtorCount, g_spriteDtorCount, g_baseDtorCount;
static char g_holdName[64];
static bool g_holdSquare, g_holdExplicit;
static CRGBA g_holdColour;
static float g_holdPeriodAtCall;
static CHoldEffect* g_holdToInstall;
static void* g_textureSprite;
static char g_textureName[64], g_textureAlpha[64];
static bool g_hidImplements, g_hidPressed;
static int g_hidPressedCalls;
static HIDMapping g_hidPressedMapping;
static float* g_hidPressedValue;

static void Reset() {
    g_logLen = 0;
    g_log[0] = '\0';
    g_baseName[0] = '\0';
    g_baseFlags = 0;
    g_baseMapping = HID_MAPPING_UNKNOWN;
    g_spriteCtorCount = g_spriteDtorCount = g_baseDtorCount = 0;
    g_holdName[0] = '\0';
    g_holdSquare = g_holdExplicit = false;
    g_holdColour = CRGBA(0, 0, 0, 0);
    g_holdPeriodAtCall = -1.0f;
    g_holdToInstall = nullptr;
    g_textureSprite = nullptr;
    g_textureName[0] = g_textureAlpha[0] = '\0';
    g_hidImplements = g_hidPressed = false;
    g_hidPressedCalls = 0;
    g_hidPressedMapping = HID_MAPPING_UNKNOWN;
    g_hidPressedValue = (float*)1;
}

// ---- strong stubs: not yet reversed --------------------------------
CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}

// ---- weak stubs: already reversed ----------------------------------
WEAK CSprite2d::CSprite2d() : m_pTexture(nullptr) {
    Log('S');
    g_spriteCtorCount++;
}
WEAK CSprite2d::~CSprite2d() { g_spriteDtorCount++; }
WEAK void SpriteSetTextureStub(void* sprite, char* name,
                               char* alphaName)
    asm("_ZN9CSprite2d10SetTextureEPcS0_");
WEAK void SpriteSetTextureStub(void* sprite, char* name,
                               char* alphaName) {
    Log('T');
    g_textureSprite = sprite;
    std::strncpy(g_textureName, name, sizeof(g_textureName) - 1);
    std::strncpy(g_textureAlpha, alphaName,
                 sizeof(g_textureAlpha) - 1);
}

WEAK CWidget::CWidget(char const* name, WidgetPosition const& pos,
                      uint32 flags, HIDMapping mapping)
    : m_HIDMapping(mapping),
      m_fOriginX(pos.m_fOriginX),
      m_fOriginY(pos.m_fOriginY),
      m_fScaleX(pos.m_fScaleX),
      m_fScaleY(pos.m_fScaleY),
      m_fFadeRate(768.0f),
      m_RectScreen(10.0f, 100.0f, 210.0f, 20.0f),
      m_fExtraPaddingScale(1.0f),
      m_fTapHoldTime(0.0f),
      m_bTaphold(true),
      m_Color(200, 150, 100, 0),
      m_bEnabled(false),
      m_bCachedEnabled(false),
      m_fTapHistory{},
      m_nTouchIndex(0),
      m_nFrameCount(0),
      m_nFlags(flags),
      m_fUserData(0.0f),
      m_pHoldEffect(nullptr),
      m_fHoldEffectPeriod(1.2f) {
    Log('B');
    std::strncpy(g_baseName, name, sizeof(g_baseName) - 1);
    g_baseFlags = flags;
    g_baseMapping = mapping;
}
WEAK CWidget::~CWidget() { g_baseDtorCount++; }
WEAK void CWidget::CreateHoldEffect(char const* name, bool square,
                                    CRGBA colour,
                                    bool explicitRender) {
    Log('H');
    std::strncpy(g_holdName, name, sizeof(g_holdName) - 1);
    g_holdSquare = square;
    g_holdColour = colour;
    g_holdExplicit = explicitRender;
    g_holdPeriodAtCall = m_fHoldEffectPeriod;
    m_pHoldEffect = g_holdToInstall;
}
WEAK void CWidget::ManageAlpha() { Log('M'); }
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
WEAK void CWidget::Update() { Log('U'); }
WEAK void CWidget::Visualize() {}

WEAK bool CHID::Implements(HIDMapping) { return g_hidImplements; }
WEAK bool CHID::IsPressed(HIDMapping mapping, float* value) {
    g_hidPressedCalls++;
    g_hidPressedMapping = mapping;
    g_hidPressedValue = value;
    return g_hidPressed;
}

int main() {
    // Fake hold effect (no ctor: only m_RectScreen is used).
    alignas(CHoldEffect) static unsigned char
        holdBuf[sizeof(CHoldEffect)];
    CHoldEffect* hold = reinterpret_cast<CHoldEffect*>(holdBuf);

    // Ctor: base args, hold effect, period overwrite, texture.
    Reset();
    g_holdToInstall = hold;
    WidgetPosition pos(0.1f, 0.2f, 0.3f, 0.4f);
    CWidgetRadar* w = new CWidgetRadar("radar_bg", pos);
    // base sprite, base body, crosshair sprite, hold, texture
    CHECK(std::strcmp(g_log, "SBSHT") == 0);
    CHECK(std::strcmp(g_baseName, "radar_bg") == 0);
    CHECK(g_baseFlags == 0x402);
    CHECK(g_baseMapping == HID_MAPPING_RADAR);
    CHECK_F(w->m_fOriginX, 0.1f);
    CHECK_F(w->m_fScaleY, 0.4f);
    CHECK(std::strcmp(g_holdName, "hud_ticks") == 0);
    CHECK(!g_holdSquare);
    CHECK(g_holdExplicit);
    CHECK(g_holdColour.r == 255 && g_holdColour.g == 255 &&
          g_holdColour.b == 255 && g_holdColour.a == 255);
    CHECK_F(g_holdPeriodAtCall, 1.2f); // before the overwrite
    CHECK_F(w->m_fHoldEffectPeriod, 0.66f);
    CHECK(w->m_pHoldEffect == hold);
    CHECK(g_textureSprite == &w->mSpriteCrossHairs);
    CHECK(std::strcmp(g_textureName, "crosshair") == 0);
    CHECK(std::strcmp(g_textureAlpha, "crosshaira") == 0);
    CHECK(std::strcmp(w->GetName(), "Radar") == 0);
    CWidget* base = w;
    CHECK(std::strcmp(base->GetName(), "Radar") == 0);

    // Update: base + ManageAlpha, hold rect recentred square.
    // Rect (10,100,210,20): centre (110,60), half = 200*0.52.
    Reset();
    hold->m_RectScreen = CRect(0.0f, 0.0f, 0.0f, 0.0f);
    w->Update();
    CHECK(std::strcmp(g_log, "UM") == 0);
    CHECK_F(hold->m_RectScreen.left, 6.0f);
    CHECK_F(hold->m_RectScreen.top, 164.0f);
    CHECK_F(hold->m_RectScreen.right, 214.0f);
    CHECK_F(hold->m_RectScreen.bottom, -44.0f);

    // Height feeds only centre y; half still from width.
    w->m_RectScreen = CRect(0.0f, 10.0f, 100.0f, 0.0f);
    w->Update();
    CHECK_F(hold->m_RectScreen.left, -2.0f);  // 50 - 52
    CHECK_F(hold->m_RectScreen.right, 102.0f);
    CHECK_F(hold->m_RectScreen.top, 57.0f);   // 5 + 52
    CHECK_F(hold->m_RectScreen.bottom, -47.0f);

    // Inverted width: fabs keeps the half-extent positive.
    w->m_RectScreen = CRect(210.0f, 100.0f, 10.0f, 20.0f);
    w->Update();
    CHECK_F(hold->m_RectScreen.left, 6.0f);
    CHECK_F(hold->m_RectScreen.right, 214.0f);

    // No hold effect: still base update + ManageAlpha.
    Reset();
    w->m_pHoldEffect = nullptr;
    w->Update();
    CHECK(std::strcmp(g_log, "UM") == 0);
    w->m_pHoldEffect = hold;

    // IsHeldDown, touch path (no HID): tap time vs period.
    Reset();
    w->m_fTapHoldTime = 0.65f;
    CHECK(!w->IsHeldDown());
    w->m_fTapHoldTime = 0.66f;
    CHECK(w->IsHeldDown());
    w->m_fTapHoldTime = 2.0f;
    CHECK(w->IsHeldDown());
    CHECK(g_hidPressedCalls == 0);

    // IsHeldDown, HID path: gated by tap time, then IsPressed.
    g_hidImplements = true;
    g_hidPressed = true;
    w->m_fTapHoldTime = 0.65f;
    CHECK(!w->IsHeldDown());
    CHECK(g_hidPressedCalls == 0);
    w->m_fTapHoldTime = 0.66f;
    CHECK(w->IsHeldDown());
    CHECK(g_hidPressedCalls == 1);
    CHECK(g_hidPressedMapping == HID_MAPPING_RADAR);
    CHECK(g_hidPressedValue == nullptr);
    g_hidPressed = false;
    CHECK(!w->IsHeldDown());

    // NaN tap time: HID path still queries, touch path false.
    w->m_fTapHoldTime = std::numeric_limits<float>::quiet_NaN();
    g_hidPressed = true;
    int callsBefore = g_hidPressedCalls;
    CHECK(w->IsHeldDown());
    CHECK(g_hidPressedCalls == callsBefore + 1);
    g_hidImplements = false;
    CHECK(!w->IsHeldDown());
    CHECK(g_hidPressedCalls == callsBefore + 1);

    // Deleting through the base destructs both sprites + base.
    Reset();
    delete base;
    CHECK(g_spriteDtorCount == 2);
    CHECK(g_baseDtorCount == 1);

    if (failures) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("all tests passed\n");
    return 0;
}
