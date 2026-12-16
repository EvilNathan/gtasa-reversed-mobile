// Host tests for CWidgetRegionArcadeStick (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak and come first; no libc/libm/std::/new/delete/
// vtable/typeinfo stubs for the class under test.

#undef NDEBUG
#include <cassert>
#include "../source/game/HUD/WidgetRegionArcadeStick.h"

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
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.0001f)
#define WEAK __attribute__((weak))

// ---- stub control state -------------------------------------------
static char g_regionTexName[64];
static int32 g_regionFlags;
static HIDMapping g_regionMapping;
static int g_regionUpdateCount, g_manageAlphaCount;
static bool g_touchDown;
static int32 g_touchDownIndex, g_touchPosIndex;
static int g_touchDownCalls, g_touchPosCalls;
static CVector2D g_touchPos;
static char g_texName[64];
static void* g_texSprite;
static bool g_texForce;
static int g_texCalls;
static void* g_drawSprite;
static CRect g_drawRect;
static CRGBA g_drawColour;
static float g_drawUV[8];
static int g_drawCalls;

// ---- weak stubs: already reversed ---------------------------------
WEAK CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
WEAK CSprite2d::CSprite2d() : m_pTexture(nullptr) {}
WEAK CSprite2d::~CSprite2d() {}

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
      m_Color(200, 150, 100, 255),
      m_bEnabled(false),
      m_bCachedEnabled(false),
      m_fTapHistory{},
      m_nTouchIndex(0),
      m_nFrameCount(0),
      m_nFlags(flags),
      m_fUserData(0.0f),
      m_pHoldEffect(nullptr),
      m_fHoldEffectPeriod(1.2f) {}
WEAK CWidget::~CWidget() {}
WEAK void CWidget::ManageAlpha() { g_manageAlphaCount++; }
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
WEAK CWidget* CWidget::m_pInitialTouchWidget[4];
WEAK CVector2D CWidget::m_vecTouchAnchor[4];

WEAK CWidgetRegion::CWidgetRegion(char const* name,
                                  WidgetPosition const& pos,
                                  int32 flags, HIDMapping mapping)
    : CWidget(name, pos, (uint32)flags, mapping) {
    std::strncpy(g_regionTexName, name, sizeof(g_regionTexName) - 1);
    g_regionFlags = flags;
    g_regionMapping = mapping;
}
WEAK void CWidgetRegion::Draw() {}
WEAK void CWidgetRegion::Update() { g_regionUpdateCount++; }

WEAK bool CTouchInterface::IsTouchDown(int32 index) {
    g_touchDownIndex = index;
    g_touchDownCalls++;
    return g_touchDown;
}
WEAK CVector2D CTouchInterface::GetTouchPosition(int32 index) {
    g_touchPosIndex = index;
    g_touchPosCalls++;
    return g_touchPos;
}

// ---- weak stubs: external asm-labelled symbols ---------------------
WEAK void SpriteDrawUVStub(void* sprite, CRect const& rect,
                           CRGBA const& colour, float u0, float v0,
                           float u1, float v1, float u2, float v2,
                           float u3, float v3)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBAffffffff");
WEAK void SpriteDrawUVStub(void* sprite, CRect const& rect,
                           CRGBA const& colour, float u0, float v0,
                           float u1, float v1, float u2, float v2,
                           float u3, float v3) {
    g_drawSprite = sprite;
    g_drawRect = rect;
    g_drawColour = colour;
    g_drawUV[0] = u0;
    g_drawUV[1] = v0;
    g_drawUV[2] = u1;
    g_drawUV[3] = v1;
    g_drawUV[4] = u2;
    g_drawUV[5] = v2;
    g_drawUV[6] = u3;
    g_drawUV[7] = v3;
    g_drawCalls++;
}

static void Reset() {
    g_regionUpdateCount = 0;
    g_manageAlphaCount = 0;
    g_touchDown = false;
    g_touchDownCalls = 0;
    g_touchPosCalls = 0;
    g_touchPos = CVector2D(0.0f, 0.0f);
    g_texCalls = 0;
    g_drawCalls = 0;
    for (int i = 0; i < 4; i++) {
        CWidget::m_pInitialTouchWidget[i] = nullptr;
        CWidget::m_vecTouchAnchor[i] = CVector2D(0.0f, 0.0f);
    }
}

int main() {
    Reset();
    CWidgetRegionArcadeStick* w = new CWidgetRegionArcadeStick(
        "tex", WidgetPosition(1.0f, 2.0f, 3.0f, 4.0f), 7188,
        HID_MAPPING_ARCADE_JOYSTICK);
    CHECK(std::strcmp(g_regionTexName, "tex") == 0);
    CHECK(g_regionFlags == 7188);
    CHECK(g_regionMapping == HID_MAPPING_ARCADE_JOYSTICK);
    CHECK_F(w->m_fOriginX, 1.0f);
    CHECK_F(w->m_fScaleY, 4.0f);
    CHECK(w->m_nCellX == 1 && w->m_nCellY == 1);
    CHECK(std::strcmp(w->GetName(), "STICK") == 0);
    CHECK(w->IsRegion());
    CHECK(!w->IsButton()); // base default still reachable
    // Fixture rect is 200 wide (left 0, right 200), 100 tall
    // (top 100, bottom 0): thresholds dx +-20, dy +-10.
    w->m_Color.a = 128;

    // ---- GetWidgetValue2: raw cells, no clamping ----
    float a = -9.0f, b = -9.0f;
    w->GetWidgetValue2(&a, &b);
    CHECK_F(a, 1.0f);
    CHECK_F(b, 1.0f);
    w->m_nCellX = 5;
    w->m_nCellY = -1;
    w->GetWidgetValue2(&a, &b);
    CHECK_F(a, 5.0f);
    CHECK_F(b, -1.0f);

    // ---- Update: region update, then ManageAlpha ----
    Reset();
    w->Update();
    w->Update();
    CHECK(g_regionUpdateCount == 2);
    CHECK(g_manageAlphaCount == 2);

    // ---- Draw: alpha 0 is a full no-op, cells kept (quirk) ----
    Reset();
    w->m_nCellX = 2;
    w->m_nCellY = 0;
    w->m_Color.a = 0;
    w->Draw();
    CHECK(g_drawCalls == 0);
    CHECK(g_touchDownCalls == 0);
    CHECK(w->m_nCellX == 2 && w->m_nCellY == 0);
    w->m_Color.a = 128;

    // ---- Draw untouched: cells reset, square knob quad ----
    // No texture set: still drawn (quirk, no texture check).
    Reset();
    w->Draw();
    CHECK(w->m_nCellX == 1 && w->m_nCellY == 1);
    CHECK(g_drawCalls == 1);
    CHECK(g_drawSprite == &w->m_Sprite);
    CHECK(g_drawColour.r == 200 && g_drawColour.g == 150 &&
          g_drawColour.b == 100 && g_drawColour.a == 128);
    // side = 0.75 * 100 = 75, centre-x 100, top aligned.
    CHECK_F(g_drawRect.left, 62.5f);
    CHECK_F(g_drawRect.top, 100.0f);
    CHECK_F(g_drawRect.right, 137.5f);
    CHECK_F(g_drawRect.bottom, 25.0f);
    // Cell (1,1) tile scaled by 0.333f exactly, not 1/3.
    CHECK(g_drawUV[0] == 0.333f && g_drawUV[1] == 0.333f);
    CHECK(g_drawUV[2] == 2.0f * 0.333f && g_drawUV[3] == 0.333f);
    CHECK(g_drawUV[4] == 0.333f && g_drawUV[5] == 2.0f * 0.333f);
    CHECK(g_drawUV[6] == 2.0f * 0.333f &&
          g_drawUV[7] == 2.0f * 0.333f);

    // ---- Draw: touch down but started elsewhere ----
    Reset();
    g_touchDown = true;
    g_touchPos = CVector2D(-100.0f, -100.0f);
    w->Draw(); // m_pInitialTouchWidget[0] is null
    CHECK(w->m_nCellX == 1 && w->m_nCellY == 1);
    CHECK(g_touchPosCalls == 0);
    CHECK(g_drawCalls == 1);

    // ---- Draw: drag past both thresholds ----
    Reset();
    g_touchDown = true;
    CWidget::m_pInitialTouchWidget[0] = w;
    CWidget::m_vecTouchAnchor[0] = CVector2D(100.0f, 50.0f);
    g_touchPos = CVector2D(79.0f, 61.0f); // dx -21, dy +11
    w->Draw();
    CHECK(g_touchDownIndex == 0 && g_touchPosIndex == 0);
    CHECK(w->m_nCellX == 0 && w->m_nCellY == 2);
    CHECK(g_drawUV[0] == 0.0f && g_drawUV[1] == 2.0f * 0.333f);
    CHECK(g_drawUV[2] == 0.333f && g_drawUV[7] == 3.0f * 0.333f);

    // ---- Draw: exact thresholds stay centred, past flips ----
    Reset();
    g_touchDown = true;
    CWidget::m_pInitialTouchWidget[0] = w;
    CWidget::m_vecTouchAnchor[0] = CVector2D(100.0f, 50.0f);
    g_touchPos = CVector2D(80.0f, 40.0f); // dx -20, dy -10 exact
    w->Draw();
    CHECK(w->m_nCellX == 1 && w->m_nCellY == 1);
    g_touchPos = CVector2D(120.0f, 60.0f); // dx +20, dy +10 exact
    w->Draw();
    CHECK(w->m_nCellX == 1 && w->m_nCellY == 1);
    g_touchPos = CVector2D(120.5f, 39.5f); // dx +20.5, dy -10.5
    w->Draw();
    CHECK(w->m_nCellX == 2 && w->m_nCellY == 0);

    // ---- Draw: NaN drag ends at (2,2) (quirk) ----
    Reset();
    g_touchDown = true;
    CWidget::m_pInitialTouchWidget[0] = w;
    CWidget::m_vecTouchAnchor[0] = CVector2D(100.0f, 50.0f);
    float nan = std::numeric_limits<float>::quiet_NaN();
    g_touchPos = CVector2D(nan, nan);
    w->Draw();
    CHECK(w->m_nCellX == 2 && w->m_nCellY == 2);

    // ---- Draw: touch index selects the anchor/initial slots ----
    Reset();
    g_touchDown = true;
    w->m_nTouchIndex = 2;
    CWidget::m_pInitialTouchWidget[2] = w;
    CWidget::m_vecTouchAnchor[2] = CVector2D(100.0f, 50.0f);
    g_touchPos = CVector2D(79.0f, 50.0f);
    w->Draw();
    CHECK(g_touchDownIndex == 2 && g_touchPosIndex == 2);
    CHECK(w->m_nCellX == 0 && w->m_nCellY == 1);
    w->m_nTouchIndex = 0;

    // ---- Draw: inverted rect uses fabs extents ----
    Reset();
    w->m_RectScreen = CRect(200.0f, 0.0f, 0.0f, 100.0f);
    g_touchDown = true;
    CWidget::m_pInitialTouchWidget[0] = w;
    CWidget::m_vecTouchAnchor[0] = CVector2D(100.0f, 50.0f);
    g_touchPos = CVector2D(79.0f, 61.0f);
    w->Draw();
    CHECK(w->m_nCellX == 0 && w->m_nCellY == 2);
    CHECK_F(g_drawRect.left, 62.5f);
    CHECK_F(g_drawRect.top, 0.0f);
    CHECK_F(g_drawRect.right, 137.5f);
    CHECK_F(g_drawRect.bottom, -75.0f);
    w->m_RectScreen = CRect(0.0f, 100.0f, 200.0f, 0.0f);

    // ---- SetWidgetValue: exact match picks the knob ----
    Reset();
    const char* names[4] = {"ArcadeJoystick_Knob",
                            "ArcadeJoystick_Knob_orange",
                            "ArcadeJoystick_Knob_Teal",
                            "ArcadeJoystick_Knob_white"};
    for (int i = 0; i < 4; i++) {
        w->SetWidgetValue((float)i);
        CHECK(g_texCalls == i + 1);
        CHECK(std::strcmp(g_texName, names[i]) == 0);
        CHECK(g_texSprite == &w->m_Sprite);
        CHECK(g_texForce);
    }
    w->SetWidgetValue(-0.0f); // == 0.0f, quirk
    CHECK(g_texCalls == 5);
    CHECK(std::strcmp(g_texName, names[0]) == 0);
    w->SetWidgetValue(4.0f);
    w->SetWidgetValue(-1.0f);
    w->SetWidgetValue(0.5f);
    w->SetWidgetValue(nan);
    CHECK(g_texCalls == 5);

    delete w;
    if (failures) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("all tests passed\n");
    return 0;
}
