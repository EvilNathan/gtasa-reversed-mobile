// Host tests for CWidgetRegionFlick (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak and come first; no libc/libm/std::/new/delete/
// vtable/typeinfo stubs for the class under test.

#undef NDEBUG
#include <cassert>
#include "../source/game/HUD/WidgetRegionFlick.h"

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
static bool g_implements[128], g_pressed[128];
static float g_pressedValue[128];
static bool g_baseTouched;
static int g_baseTouchedCalls;
static CVector2D* g_baseTouchedArg;
static int g_regionUpdateCount, g_regionDrawCount;
static int32 g_regionFlags;
static HIDMapping g_regionMapping;
static CVector2D g_touchPos;
static int g_touchPosCalls;
static int32 g_touchPosIndex;
static void* g_texSprite;
static char g_texName[64];
static bool g_texForce;
static int g_texCalls;
static int g_spriteDtorCount, g_widgetDtorCount;
struct PressCall {
    HIDMapping mapping;
    bool nullValue;
};
static PressCall g_pressLog[8];
static int g_pressCalls;
struct DrawCall {
    void* sprite;
    CRect rect;
    CRGBA colour;
    float angle;
    bool rotated;
};
static DrawCall g_draw[8];
static int g_drawCalls;
alignas(8) static uint8 g_padBuf[0x200];
static int g_getPadCalls;
static int32 g_getPadIndex;

template <typename T> static T& At(void* base, int32 off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

// ---- weak stubs: already reversed ---------------------------------
WEAK CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
WEAK CSprite2d::CSprite2d() : m_pTexture(nullptr) {}
WEAK CSprite2d::~CSprite2d() { g_spriteDtorCount++; }

WEAK CWidget::CWidget(char const*, WidgetPosition const& pos,
                      uint32 flags, HIDMapping mapping)
    : m_HIDMapping(mapping),
      m_fOriginX(pos.m_fOriginX),
      m_fOriginY(pos.m_fOriginY),
      m_fScaleX(pos.m_fScaleX),
      m_fScaleY(pos.m_fScaleY),
      m_fFadeRate(768.0f),
      m_RectScreen(0.0f, 100.0f, 200.0f, 0.0f),
      m_fExtraPaddingScale(1.0f),
      m_fTapHoldTime(0.0f),
      m_bTaphold(true),
      m_Color(255, 255, 255, 0),
      m_bEnabled(false),
      m_bCachedEnabled(false),
      m_fTapHistory{},
      m_nTouchIndex(0),
      m_nFrameCount(0),
      m_nFlags(flags),
      m_fUserData(0.0f),
      m_pHoldEffect(nullptr),
      m_fHoldEffectPeriod(1.2f) {}
WEAK CWidget::~CWidget() { g_widgetDtorCount++; }
WEAK void CWidget::SetTexture(CSprite2d& sprite, char* name,
                              bool force) {
    g_texSprite = &sprite;
    std::strncpy(g_texName, name, sizeof(g_texName) - 1);
    g_texForce = force;
    g_texCalls++;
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
    g_baseTouchedCalls++;
    g_baseTouchedArg = coords;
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
WEAK CVector2D CWidget::m_vecTouchAnchor[4];

// CWidgetRegion is reversed (HUD/WidgetRegion.h): weak stubs.
WEAK CWidgetRegion::CWidgetRegion(char const* name,
                                  WidgetPosition const& pos,
                                  int32 flags, HIDMapping mapping)
    : CWidget(name, pos, (uint32)flags, mapping) {
    g_regionFlags = flags;
    g_regionMapping = mapping;
}
WEAK void CWidgetRegion::Draw() { g_regionDrawCount++; }
WEAK void CWidgetRegion::Update() { g_regionUpdateCount++; }

WEAK CVector2D CTouchInterface::GetTouchPosition(int32 index) {
    g_touchPosCalls++;
    g_touchPosIndex = index;
    return g_touchPos;
}
WEAK bool CHID::Implements(HIDMapping m) { return g_implements[m]; }
WEAK bool CHID::IsPressed(HIDMapping m, float* value) {
    if (g_pressCalls < 8) {
        g_pressLog[g_pressCalls].mapping = m;
        g_pressLog[g_pressCalls].nullValue = value == nullptr;
    }
    g_pressCalls++;
    if (value)
        *value = g_pressedValue[m];
    return g_pressed[m];
}

// ---- weak stubs: external asm-labelled symbols ---------------------
WEAK void SpriteDrawStub(CSprite2d& sprite, CRect const& rect,
                         CRGBA const& colour)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA");
WEAK void SpriteDrawStub(CSprite2d& sprite, CRect const& rect,
                         CRGBA const& colour) {
    if (g_drawCalls < 8)
        g_draw[g_drawCalls] = {&sprite, rect, colour, 0.0f, false};
    g_drawCalls++;
}
WEAK void SpriteDrawRotatedStub(CSprite2d& sprite, CRect& rect,
                                float angle, CRGBA const& colour)
    asm("_ZN9CSprite2d11DrawRotatedER5CRectfRK5CRGBA");
WEAK void SpriteDrawRotatedStub(CSprite2d& sprite, CRect& rect,
                                float angle, CRGBA const& colour) {
    if (g_drawCalls < 8)
        g_draw[g_drawCalls] = {&sprite, rect, colour, angle, true};
    g_drawCalls++;
}
WEAK void* GetPadStub(int32 pad) asm("_ZN4CPad6GetPadEi");
WEAK void* GetPadStub(int32 pad) {
    g_getPadCalls++;
    g_getPadIndex = pad;
    return g_padBuf;
}
struct RsGlobalStubType {
    uint8 pad00[8];
    int32 maximumWidth;
    int32 maximumHeight;
};
WEAK RsGlobalStubType RsGlobalStub asm("RsGlobal");

// ---- fixture --------------------------------------------------------
static void Reset() {
    std::memset(g_implements, 0, sizeof(g_implements));
    std::memset(g_pressed, 0, sizeof(g_pressed));
    std::memset(g_pressedValue, 0, sizeof(g_pressedValue));
    std::memset(g_padBuf, 0, sizeof(g_padBuf));
    g_baseTouched = false;
    g_baseTouchedCalls = 0;
    g_baseTouchedArg = reinterpret_cast<CVector2D*>(1);
    g_regionUpdateCount = g_regionDrawCount = 0;
    g_touchPos = CVector2D(100.0f, 200.0f);
    g_touchPosCalls = 0;
    g_touchPosIndex = -1;
    g_texCalls = 0;
    g_pressCalls = 0;
    g_drawCalls = 0;
    g_getPadCalls = 0;
    g_getPadIndex = -1;
    CWidget::m_vecTouchAnchor[0] = CVector2D(100.0f, 200.0f);
    RsGlobalStub.maximumWidth = 1280;
    RsGlobalStub.maximumHeight = 720;
}

int main() {
    // ---- ctor / name ----
    Reset();
    CWidgetRegionFlick* w = new CWidgetRegionFlick(
        "tex", WidgetPosition(0.0f, 0.0f, 1.0f, 1.0f));
    CHECK(g_regionFlags == 0);
    CHECK(g_regionMapping == HID_MAPPING_UNKNOWN);
    CHECK(w->m_nSteerAmount == 0);
    CHECK(g_texCalls == 1);
    CHECK(g_texSprite == &w->mSpriteArrow);
    CHECK(std::strcmp(g_texName, "Arrow") == 0);
    CHECK(g_texForce);
    CHECK(std::strcmp(w->GetName(), "Flick Steer") == 0);
    CHECK(w->IsRegion());

    // ---- Update: flick right latches, Draw arrow unrotated ----
    Reset();
    g_baseTouched = true;
    g_touchPos = CVector2D(110.0f, 200.0f); // > 100 + 1280*0.004883
    w->Update();
    CHECK(g_regionUpdateCount == 1);
    CHECK(g_baseTouchedArg == nullptr);
    CHECK(w->m_nSteerAmount == 128);
    // latched: movement the other way is ignored
    g_touchPos = CVector2D(0.0f, 200.0f);
    w->Update();
    CHECK(w->m_nSteerAmount == 128);
    CHECK(g_touchPosCalls == 1);
    // Draw at the touch point (fetched again)
    g_touchPos = CVector2D(100.0f, 200.0f);
    w->Draw();
    CHECK(g_regionDrawCount == 1);
    CHECK(g_getPadCalls == 1 && g_getPadIndex == 0);
    CHECK(g_drawCalls == 1);
    CHECK(!g_draw[0].rotated);
    CHECK(g_draw[0].sprite == &w->mSpriteArrow);
    CHECK(g_draw[0].colour.r == 255 && g_draw[0].colour.g == 255 &&
          g_draw[0].colour.b == 255 && g_draw[0].colour.a == 255);
    // centre (100 + 1280*0.032227, 200 + 720*-0.065104), half 40
    CHECK_F(g_draw[0].rect.left, 101.2506f);
    CHECK_F(g_draw[0].rect.top, 193.1251f);
    CHECK_F(g_draw[0].rect.right, 181.2506f);
    CHECK_F(g_draw[0].rect.bottom, 113.1251f);

    // ---- release clears latch and arrow flags ----
    Reset();
    w->Update(); // untouched
    CHECK(w->m_nSteerAmount == 0);
    g_baseTouched = true;
    w->Draw();
    CHECK(g_drawCalls == 0);

    // ---- Update: flick left, Draw rotated 3.14 ----
    Reset();
    g_baseTouched = true;
    g_touchPos = CVector2D(90.0f, 200.0f); // < 100 - 6.25024
    w->Update();
    CHECK(w->m_nSteerAmount == -128);
    g_touchPos = CVector2D(100.0f, 200.0f);
    w->Draw();
    CHECK(g_drawCalls == 1);
    CHECK(g_draw[0].rotated);
    CHECK_F(g_draw[0].angle, 3.14f);
    CHECK_F(g_draw[0].rect.left, 18.7494f);
    CHECK_F(g_draw[0].rect.right, 98.7494f);
    CHECK_F(g_draw[0].rect.top, 193.1251f);
    CHECK_F(g_draw[0].rect.bottom, 113.1251f);

    // ---- boundary equality flicks neither way ----
    Reset();
    w->Update(); // release previous latch/flags
    Reset();
    g_baseTouched = true;
    float threshold = 1280.0f * 0.004883f;
    g_touchPos = CVector2D(100.0f + threshold, 200.0f);
    w->Update();
    CHECK(w->m_nSteerAmount == 0);
    g_touchPos = CVector2D(100.0f - threshold, 200.0f);
    w->Update();
    CHECK(w->m_nSteerAmount == 0);
    g_touchPos = CVector2D(100.0f, 200.0f);
    w->Update();
    CHECK(w->m_nSteerAmount == 0);
    w->Draw(); // touched but no flick: position still fetched
    CHECK(g_drawCalls == 0);
    CHECK(g_touchPosCalls == 4);

    // ---- quirk: NaN touch x flicks left ----
    Reset();
    w->Update(); // release previous latch/flags
    Reset();
    g_baseTouched = true;
    g_touchPos = CVector2D(
        std::numeric_limits<float>::quiet_NaN(), 200.0f);
    w->Update();
    CHECK(w->m_nSteerAmount == -128);

    // ---- Draw gates: controls disabled / untouched ----
    Reset();
    w->Update(); // release previous latch/flags
    Reset();
    g_baseTouched = true;
    g_touchPos = CVector2D(110.0f, 200.0f);
    w->Update();
    CHECK(w->m_nSteerAmount == 128);
    At<uint16>(g_padBuf, 0x110) = 1; // DisablePlayerControls
    int touchedBefore = g_baseTouchedCalls;
    w->Draw();
    CHECK(g_drawCalls == 0);
    CHECK(g_baseTouchedCalls == touchedBefore); // pad checked first
    Reset();
    w->Draw(); // untouched, arrow flag still set from before
    CHECK(g_drawCalls == 0);
    CHECK(g_touchPosCalls == 0);

    // ---- IsTouched: HID steer axis ----
    Reset();
    w->m_nSteerAmount = 128;
    g_implements[HID_MAPPING_VEHICLE_STEER_X] = true;
    g_pressed[HID_MAPPING_VEHICLE_STEER_X] = true;
    g_pressedValue[HID_MAPPING_VEHICLE_STEER_X] = 0.5f;
    g_pressedValue[HID_MAPPING_VEHICLE_STEER_Y] = -0.25f;
    CVector2D coords(0.0f, 0.0f);
    CHECK(w->IsTouched(&coords));
    CHECK_F(coords.x, 64.0f);
    CHECK_F(coords.y, -32.0f);
    // read pair (results discarded), then deciding pair
    // short-circuits on X
    CHECK(g_pressCalls == 3);
    CHECK(g_pressLog[0].mapping == HID_MAPPING_VEHICLE_STEER_X &&
          !g_pressLog[0].nullValue);
    CHECK(g_pressLog[1].mapping == HID_MAPPING_VEHICLE_STEER_Y &&
          !g_pressLog[1].nullValue);
    CHECK(g_pressLog[2].mapping == HID_MAPPING_VEHICLE_STEER_X &&
          g_pressLog[2].nullValue);
    CHECK(g_baseTouchedCalls == 0);
    CHECK(w->IsTouched(nullptr));

    // only Y pressed: all four IsPressed calls happen
    Reset();
    g_implements[HID_MAPPING_VEHICLE_STEER_Y] = true;
    g_pressed[HID_MAPPING_VEHICLE_STEER_Y] = true;
    g_pressedValue[HID_MAPPING_VEHICLE_STEER_X] = 0.25f;
    g_pressedValue[HID_MAPPING_VEHICLE_STEER_Y] = 0.5f;
    coords = CVector2D(0.0f, 0.0f);
    CHECK(w->IsTouched(&coords));
    CHECK_F(coords.x, 32.0f);
    CHECK_F(coords.y, 64.0f);
    CHECK(g_pressCalls == 4);

    // implemented but neither pressed: coords read then overwritten
    // by the base path (quirk)
    Reset();
    w->m_nSteerAmount = -128;
    g_implements[HID_MAPPING_VEHICLE_STEER_X] = true;
    g_pressedValue[HID_MAPPING_VEHICLE_STEER_X] = 0.5f;
    g_pressedValue[HID_MAPPING_VEHICLE_STEER_Y] = 0.5f;
    g_baseTouched = true;
    coords = CVector2D(0.0f, 0.0f);
    CHECK(w->IsTouched(&coords));
    CHECK_F(coords.x, -128.0f);
    CHECK_F(coords.y, 0.0f);
    CHECK(g_pressCalls == 4);
    CHECK(g_baseTouchedArg == nullptr); // not the caller's coords

    // ---- IsTouched: no HID, base path overwrites coords ----
    Reset();
    w->m_nSteerAmount = 128;
    coords = CVector2D(3.0f, 4.0f);
    CHECK(!w->IsTouched(&coords)); // untouched, still overwritten
    CHECK_F(coords.x, 128.0f);
    CHECK_F(coords.y, 0.0f);
    CHECK(g_pressCalls == 0);
    g_baseTouched = true;
    CHECK(w->IsTouched(nullptr));
    w->m_nSteerAmount = 0;

    // ---- destructor destroys arrow sprite and base ----
    g_spriteDtorCount = 0;
    g_widgetDtorCount = 0;
    delete w;
    CHECK(g_spriteDtorCount == 2); // m_Sprite + mSpriteArrow
    CHECK(g_widgetDtorCount == 1);

    if (failures) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("all tests passed\n");
    return 0;
}
