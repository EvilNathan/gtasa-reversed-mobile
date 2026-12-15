// Host tests for CWidgetRegion (reversed, not device-verified).
// Stubs for symbols already reversed in the repo are weak and
// come first; no libc/libm/std::/new/delete/vtable/typeinfo
// stubs for the class under test.

#undef NDEBUG
#include <cassert>
#include "../source/game/HUD/WidgetRegion.h"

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
static int g_baseUpdateCount;
static char g_baseTexName[64];
static uint32 g_baseFlags;
static HIDMapping g_baseMapping;
static void* g_drawSprite[16];
static CRect g_drawRect[16];
static CRGBA g_drawColour[16];
static float g_drawUV[16][8];
static int g_drawCalls, g_drawUVCalls;

// ---- weak stubs: already reversed ---------------------------------
WEAK CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
WEAK CSprite2d::CSprite2d() : m_pTexture(nullptr) {}
WEAK CSprite2d::~CSprite2d() {}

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
    std::strncpy(g_baseTexName, name, sizeof(g_baseTexName) - 1);
    g_baseFlags = flags;
    g_baseMapping = mapping;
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
WEAK void CWidget::Update() { g_baseUpdateCount++; }
WEAK void CWidget::Visualize() {}
WEAK float CWidget::SWIPE_DISTANCE = 10.0f;
WEAK CWidget* CWidget::m_pInitialTouchWidget[4];
WEAK CWidget* CWidget::m_pReleasedWidget[4];
WEAK CWidget* CWidget::m_pSwipedWidget[4];
WEAK CWidget* CWidget::m_pPinchZoomWidget;
WEAK CVector2D CWidget::m_vecTouchAnchor[4];
WEAK double CWidget::m_fTime;
WEAK double CWidget::m_fElapsedTime;
WEAK bool CWidget::m_bInsidePause;

// ---- weak stubs: external asm-labelled symbols ---------------------
WEAK void SpriteDrawStub(void* sprite, CRect const& rect,
                         CRGBA const& colour)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA");
WEAK void SpriteDrawStub(void* sprite, CRect const& rect,
                         CRGBA const& colour) {
    if (g_drawCalls < 16) {
        g_drawSprite[g_drawCalls] = sprite;
        g_drawRect[g_drawCalls] = rect;
        g_drawColour[g_drawCalls] = colour;
    }
    g_drawCalls++;
}
WEAK void SpriteDrawUVStub(void* sprite, CRect const& rect,
                           CRGBA const& colour, float u0, float v0,
                           float u1, float v1, float u2, float v2,
                           float u3, float v3)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBAffffffff");
WEAK void SpriteDrawUVStub(void* sprite, CRect const& rect,
                           CRGBA const& colour, float u0, float v0,
                           float u1, float v1, float u2, float v2,
                           float u3, float v3) {
    int i = g_drawUVCalls;
    if (i < 16) {
        g_drawSprite[i] = sprite;
        g_drawRect[i] = rect;
        g_drawColour[i] = colour;
        g_drawUV[i][0] = u0;
        g_drawUV[i][1] = v0;
        g_drawUV[i][2] = u1;
        g_drawUV[i][3] = v1;
        g_drawUV[i][4] = u2;
        g_drawUV[i][5] = v2;
        g_drawUV[i][6] = u3;
        g_drawUV[i][7] = v3;
    }
    g_drawUVCalls++;
}
struct RsGlobalStubType {
    uint8 pad00[8];
    int32 maximumWidth;
    int32 maximumHeight;
};
WEAK RsGlobalStubType RsGlobalStub asm("RsGlobal");

static void Reset() {
    g_baseUpdateCount = 0;
    g_drawCalls = 0;
    g_drawUVCalls = 0;
    RsGlobalStub.maximumWidth = 640;
    RsGlobalStub.maximumHeight = 448;
}

int main() {
    Reset();
    CWidgetRegion* w = new CWidgetRegion(
        "tex", WidgetPosition(1.0f, 2.0f, 3.0f, 4.0f), 4116,
        HID_MAPPING_RADAR);
    CHECK(std::strcmp(g_baseTexName, "tex") == 0);
    CHECK(g_baseFlags == 4116u);
    CHECK(g_baseMapping == HID_MAPPING_RADAR);
    CHECK_F(w->m_fOriginX, 1.0f);
    CHECK_F(w->m_fScaleY, 4.0f);
    CHECK(std::strcmp(w->GetName(), "RGN") == 0);
    CHECK(w->IsRegion());
    CHECK(!w->IsButton()); // base default still reachable

    // ---- Update: straight to base ----
    w->Update();
    w->Update();
    CHECK(g_baseUpdateCount == 2);

    // ---- Draw: texture + alpha gates ----
    Reset();
    w->m_Color.a = 128;
    w->Draw(); // no texture
    CHECK(g_drawCalls == 0);
    int dummy = 0;
    w->m_Sprite.m_pTexture = &dummy;
    w->m_Color.a = 0;
    w->Draw(); // alpha 0
    CHECK(g_drawCalls == 0);
    w->m_Color.a = 128;
    w->Draw();
    CHECK(g_drawCalls == 1);
    CHECK(g_drawSprite[0] == &w->m_Sprite);
    CHECK_F(g_drawRect[0].left, 10.0f);
    CHECK_F(g_drawRect[0].top, 100.0f);
    CHECK_F(g_drawRect[0].right, 210.0f);
    CHECK_F(g_drawRect[0].bottom, 20.0f);
    CHECK(g_drawColour[0].r == 200 && g_drawColour[0].a == 128);

    // ---- StretchX/Y: reference size is identity ----
    Reset();
    CHECK_F(w->StretchX(123.5f), 123.5f);
    CHECK_F(w->StretchY(123.5f), 123.5f);
    RsGlobalStub.maximumWidth = 1280;
    RsGlobalStub.maximumHeight = 224;
    CHECK_F(w->StretchX(100.0f), 200.0f);
    CHECK_F(w->StretchY(100.0f), 50.0f);
    RsGlobalStub.maximumWidth = 320;
    CHECK_F(w->StretchX(-64.0f), -32.0f);

    // ---- DrawFrame: 3x3 nine-slice, bottom row first ----
    Reset();
    // rect 200x80, corner 10 -> cx = cy = 10; alpha truncates.
    w->DrawFrame(10.0f, CRect(0.0f, 80.0f, 200.0f, 0.0f), 200.9f);
    CHECK(g_drawUVCalls == 9);
    for (int i = 0; i < 9; i++) {
        CHECK(g_drawSprite[i] == &w->m_Sprite);
        CHECK(g_drawColour[i].r == 255 && g_drawColour[i].g == 255 &&
              g_drawColour[i].b == 255 && g_drawColour[i].a == 200);
    }
    // bottom-left, bottom-middle, bottom-right
    CHECK_F(g_drawRect[0].left, 0.0f);
    CHECK_F(g_drawRect[0].top, 10.0f);
    CHECK_F(g_drawRect[0].right, 10.0f);
    CHECK_F(g_drawRect[0].bottom, 0.0f);
    CHECK_F(g_drawRect[1].left, 10.0f);
    CHECK_F(g_drawRect[1].right, 190.0f);
    CHECK_F(g_drawRect[2].left, 190.0f);
    CHECK_F(g_drawRect[2].right, 200.0f);
    // middle row
    CHECK_F(g_drawRect[3].top, 70.0f);
    CHECK_F(g_drawRect[3].bottom, 10.0f);
    CHECK_F(g_drawRect[4].left, 10.0f);
    CHECK_F(g_drawRect[4].right, 190.0f);
    CHECK_F(g_drawRect[5].left, 190.0f);
    // top row
    CHECK_F(g_drawRect[6].top, 80.0f);
    CHECK_F(g_drawRect[6].bottom, 70.0f);
    CHECK_F(g_drawRect[8].left, 190.0f);
    CHECK_F(g_drawRect[8].top, 80.0f);
    // UV bands 0 / 0.33 / 0.66 / 1
    CHECK_F(g_drawUV[0][0], 0.0f);
    CHECK_F(g_drawUV[0][1], 0.0f);
    CHECK_F(g_drawUV[0][2], 0.33f);
    CHECK_F(g_drawUV[0][5], 0.33f);
    CHECK_F(g_drawUV[4][0], 0.33f);
    CHECK_F(g_drawUV[4][1], 0.33f);
    CHECK_F(g_drawUV[4][2], 0.66f);
    CHECK_F(g_drawUV[4][7], 0.66f);
    CHECK_F(g_drawUV[8][0], 0.66f);
    CHECK_F(g_drawUV[8][1], 0.66f);
    CHECK_F(g_drawUV[8][2], 1.0f);
    CHECK_F(g_drawUV[8][7], 1.0f);

    // corner clamped to half-extent per axis: 20x10 rect,
    // corner 100 -> cx 10, cy 5 (middle bands collapse)
    Reset();
    w->DrawFrame(100.0f, CRect(0.0f, 10.0f, 20.0f, 0.0f), 255.0f);
    CHECK(g_drawUVCalls == 9);
    CHECK_F(g_drawRect[0].right, 10.0f);
    CHECK_F(g_drawRect[0].top, 5.0f);
    CHECK_F(g_drawRect[1].left, 10.0f);
    CHECK_F(g_drawRect[1].right, 10.0f);
    CHECK_F(g_drawRect[4].top, 5.0f);
    CHECK_F(g_drawRect[4].bottom, 5.0f);
    CHECK(g_drawColour[0].a == 255);

    // inverted rect (right < left): fabs keeps corner positive
    Reset();
    w->DrawFrame(10.0f, CRect(200.0f, 0.0f, 0.0f, 80.0f), 0.0f);
    CHECK(g_drawUVCalls == 9); // no alpha early-out (quirk)
    CHECK_F(g_drawRect[0].left, 200.0f);
    CHECK_F(g_drawRect[0].right, 210.0f);
    CHECK_F(g_drawRect[0].top, 90.0f);
    CHECK_F(g_drawRect[0].bottom, 80.0f);
    CHECK(g_drawColour[0].a == 0);

    delete w;
    if (failures) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("all tests passed\n");
    return 0;
}
