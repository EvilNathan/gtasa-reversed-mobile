// Host tests for CWidgetRouletteSpin (reversed, not
// device-verified). Stubs for symbols already reversed in
// the repo are weak. No libc/libm/std::/new/delete/vtable/
// typeinfo stubs, and no vptr assertions.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/WidgetRouletteSpin.h"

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
static char g_log[512];
static void Log(char const* s) { std::strcat(g_log, s); }
static char const* g_ctorTexture;
static WidgetPosition g_ctorPos;
static uint32 g_ctorFlags;
static HIDMapping g_ctorMapping;
static int g_baseUpdateCount, g_manageAlphaCount;
static int g_setTextureCount;
static CSprite2d* g_setTextureSprite;
static char g_setTextureName[32];
static bool g_setTextureForce;
static CSprite2d* g_drawSprite;
static CRect g_drawRect;
static CRGBA g_drawColour;
static int g_bg0, g_bg1, g_proportional, g_fontStyle;
static int g_orientation, g_edge;
static float g_wrap, g_scale, g_fontHeight;
static bool g_getHeightArg;
static CRGBA g_fontColour;
static char g_asciiText[64];
static float g_printX, g_printY;
static uint16 g_printGxt[64];

// ---- weak stubs: already reversed ---------------------------------
WEAK CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
WEAK CSprite2d::CSprite2d() : m_pTexture(nullptr) {}
WEAK CSprite2d::~CSprite2d() {}

WEAK CWidget::CWidget(char const* textureName,
                      WidgetPosition const& pos, uint32 flags,
                      HIDMapping mapping)
    : m_HIDMapping(mapping), m_fOriginX(pos.m_fOriginX),
      m_fOriginY(pos.m_fOriginY), m_fScaleX(pos.m_fScaleX),
      m_fScaleY(pos.m_fScaleY), m_fFadeRate(0.0f),
      m_fExtraPaddingScale(1.0f), m_fTapHoldTime(0.0f),
      m_bTaphold(false), m_Color(255, 255, 255, 255),
      m_bEnabled(true), m_bCachedEnabled(true), m_nTouchIndex(0),
      m_nFrameCount(0), m_nFlags(flags), m_fUserData(0.0f),
      m_pHoldEffect(nullptr), m_fHoldEffectPeriod(0.0f) {
    std::memset(m_fTapHistory, 0, sizeof(m_fTapHistory));
    g_ctorTexture = textureName;
    g_ctorPos = pos;
    g_ctorFlags = flags;
    g_ctorMapping = mapping;
}
WEAK CWidget::~CWidget() {}
WEAK void CWidget::Update() {
    g_baseUpdateCount++;
    Log("U");
}
WEAK void CWidget::ManageAlpha() {
    g_manageAlphaCount++;
    Log("M");
}
WEAK void CWidget::SetTexture(CSprite2d& sprite, char* name,
                              bool force) {
    g_setTextureCount++;
    g_setTextureSprite = &sprite;
    std::strncpy(g_setTextureName, name,
                 sizeof(g_setTextureName) - 1);
    g_setTextureForce = force;
    Log("T");
}
// Inert base virtuals (vtable references only).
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
WEAK void CWidget::Visualize() {}

WEAK void CFont::SetBackground(uint8 bg, uint8 bgOnly) {
    g_bg0 = bg;
    g_bg1 = bgOnly;
    Log("b");
}
WEAK void CFont::SetProportional(uint8 proportional) {
    g_proportional = proportional;
    Log("p");
}
WEAK void CFont::SetFontStyle(uint8 style) {
    g_fontStyle = style;
    Log("s");
}
WEAK void CFont::SetOrientation(uint8 orientation) {
    g_orientation = orientation;
    Log("o");
}
WEAK void CFont::SetEdge(int8 edge) {
    g_edge = edge;
    Log("e");
}
WEAK void CFont::SetColor(CRGBA colour) {
    g_fontColour = colour;
    Log("c");
}
WEAK void CFont::SetScale(float scale) {
    g_scale = scale;
    Log("S");
}
WEAK void CFont::PrintString(float x, float y, uint16* text) {
    g_printX = x;
    g_printY = y;
    std::memcpy(g_printGxt, text, sizeof(g_printGxt));
    Log("P");
}

// ---- weak stubs: external asm-labelled, already reversed ----------
WEAK void SpriteDrawStub(CSprite2d*, CRect const&, CRGBA const&)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA");
WEAK void SpriteDrawStub(CSprite2d* self, CRect const& rect,
                         CRGBA const& colour) {
    g_drawSprite = self;
    g_drawRect = rect;
    g_drawColour = colour;
    Log("D");
}
WEAK void SetRightJustifyWrapStub(float)
    asm("_ZN5CFont19SetRightJustifyWrapEf");
WEAK void SetRightJustifyWrapStub(float wrap) {
    g_wrap = wrap;
    Log("w");
}
WEAK float GetHeightStub(bool) asm("_ZN5CFont9GetHeightEb");
WEAK float GetHeightStub(bool useRenderState) {
    g_getHeightArg = useRenderState;
    Log("h");
    return g_fontHeight;
}
WEAK void AsciiToGxtCharStub(char const*, uint16*)
    asm("_Z14AsciiToGxtCharPKcPt");
WEAK void AsciiToGxtCharStub(char const* ascii, uint16* gxt) {
    std::strncpy(g_asciiText, ascii, sizeof(g_asciiText) - 1);
    int i = 0;
    while (ascii[i]) {
        gxt[i] = (uint16)(uint8)ascii[i];
        i++;
    }
    gxt[i] = 0;
    Log("a");
}

int main() {
    CWidgetRouletteSpin* spin = new CWidgetRouletteSpin();
    CHECK(g_ctorTexture == nullptr);
    CHECK_F(g_ctorPos.m_fOriginX, 0.0f);
    CHECK_F(g_ctorPos.m_fOriginY, 0.0f);
    CHECK_F(g_ctorPos.m_fScaleX, 10.0f);
    CHECK_F(g_ctorPos.m_fScaleY, 10.0f);
    CHECK(g_ctorFlags == 20);
    CHECK(g_ctorMapping == HID_MAPPING_UNKNOWN);
    CHECK(spin->m_nBallNumber == 0);
    CHECK(g_setTextureCount == 1);
    CHECK(g_setTextureSprite == &spin->m_SpriteBallColor);
    CHECK(std::strcmp(g_setTextureName, "roulred") == 0);
    CHECK(g_setTextureForce);
    // Quirk: literal name string in the original.
    CHECK(std::strcmp(spin->GetName(), "Rte Spin") == 0);

    // Update: base then ManageAlpha, in that order.
    g_log[0] = '\0';
    spin->Update();
    CHECK(g_baseUpdateCount == 1 && g_manageAlphaCount == 1);
    CHECK(std::strcmp(g_log, "UM") == 0);

    // SetWidgetValue2: colour select + truncated number.
    spin->SetWidgetValue2(1.0f, 17.9f);
    CHECK(std::strcmp(g_setTextureName, "roulbla") == 0);
    CHECK(spin->m_nBallNumber == 17);
    spin->SetWidgetValue2(2.0f, -3.9f);
    CHECK(std::strcmp(g_setTextureName, "roulred") == 0);
    CHECK(spin->m_nBallNumber == -3);
    spin->SetWidgetValue2(3.0f, 0.0f);
    CHECK(std::strcmp(g_setTextureName, "roulgre") == 0);
    CHECK(spin->m_nBallNumber == 0);
    int const before = g_setTextureCount;
    spin->SetWidgetValue2(0.0f, 36.0f); // no colour change
    spin->SetWidgetValue2(4.0f, 36.0f);
    spin->SetWidgetValue2(
        std::numeric_limits<float>::quiet_NaN(), 36.0f);
    CHECK(g_setTextureCount == before);
    CHECK(spin->m_nBallNumber == 36);

    // Draw with alpha 0: nothing at all.
    spin->m_Color = CRGBA(10, 20, 30, 0);
    g_log[0] = '\0';
    spin->Draw();
    CHECK(g_log[0] == '\0');

    // Draw: sprite, font state, centred number.
    spin->m_Color = CRGBA(10, 20, 30, 200);
    spin->m_RectScreen = CRect(100.0f, 300.0f, 200.0f, 100.0f);
    g_fontHeight = 20.0f;
    g_log[0] = '\0';
    spin->Draw();
    CHECK(std::strcmp(g_log, "DbpsowecSahP") == 0);
    CHECK(g_drawSprite == &spin->m_SpriteBallColor);
    CHECK_F(g_drawRect.left, 100.0f);
    CHECK_F(g_drawRect.top, 300.0f);
    CHECK_F(g_drawRect.right, 200.0f);
    CHECK_F(g_drawRect.bottom, 100.0f);
    CHECK(g_drawColour.r == 10 && g_drawColour.g == 20 &&
          g_drawColour.b == 30 && g_drawColour.a == 200);
    CHECK(g_bg0 == 0 && g_bg1 == 0);
    CHECK(g_proportional == 1);
    CHECK(g_fontStyle == 2);
    CHECK(g_orientation == 0);
    CHECK_F(g_wrap, 0.0f);
    CHECK(g_edge == 0);
    CHECK(g_fontColour.r == 255 && g_fontColour.g == 255 &&
          g_fontColour.b == 255 && g_fontColour.a == 200);
    CHECK_F(g_scale, 200.0f * 0.0175f); // |top-bottom| * 0.0175
    CHECK(std::strcmp(g_asciiText, "36") == 0);
    CHECK(g_printGxt[0] == '3' && g_printGxt[1] == '6' &&
          g_printGxt[2] == 0);
    CHECK(!g_getHeightArg);
    CHECK_F(g_printX, 150.0f); // centre x
    CHECK_F(g_printY, 190.0f); // centre y - height/2

    // Negative ball number prints with its sign; scale uses
    // fabs, so an inverted rect gives the same scale.
    spin->SetWidgetValue2(2.0f, -7.0f);
    spin->m_RectScreen = CRect(0.0f, 100.0f, 50.0f, 300.0f);
    spin->Draw();
    CHECK(std::strcmp(g_asciiText, "-7") == 0);
    CHECK_F(g_scale, 200.0f * 0.0175f);
    CHECK_F(g_printX, 25.0f);
    CHECK_F(g_printY, 190.0f);

    delete spin;
    if (failures == 0)
        std::printf("test_widget_roulette_spin: all passed\n");
    return failures ? 1 : 0;
}
