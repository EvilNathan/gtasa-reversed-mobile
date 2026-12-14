// Host tests for CWidgetButton (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak; CRGBA::CRGBA and RsGlobal are not reversed
// yet and have weak inert stubs in collision_stubs.cpp, so
// their stubs here are strong. m_StaticSprite is declared in
// WidgetButton.h but deliberately not defined in
// WidgetButton.cpp (see the header note), so its stub here is
// weak. No libc/libm/std::/new/delete/vtable/typeinfo stubs.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/WidgetButton.h"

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
static int g_baseUpdateCount, g_manageAlphaCount;
static bool g_touched;
static CSprite2d* g_textureSprites[8];
static char g_textureNames[8][32];
static bool g_textureForce[8];
static int g_textureCount;
static CSprite2d* g_staticTextureSprite;
static char g_staticTextureName[32];
static int g_staticTextureCount;
struct DrawRec {
    CSprite2d* sprite;
    CRect rect;
    CRGBA colour;
    float uv[8];
    bool hasUV;
};
static DrawRec g_draws[16];
static int g_drawCount;
static bool g_implements;
static HIDMapping g_implementsMapping;
static int g_helpCount;
static char const* g_helpName;
static HIDMapping g_helpMapping;
static float g_helpX, g_helpY, g_helpZ;
static int32 g_helpType;
static bool g_helpFlag;

// ---- strong stubs: not yet reversed --------------------------------
CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
struct RsGlobalStub {
    uint8 pad00[8];
    int32 maximumWidth;
    int32 maximumHeight;
};
RsGlobalStub RsGlobalStorage asm("RsGlobal");

// ---- weak stubs: already reversed ----------------------------------
WEAK CSprite2d::CSprite2d() : m_pTexture(nullptr) {}
WEAK CSprite2d::~CSprite2d() {}
WEAK CSprite2d CWidgetButton::m_StaticSprite;
WEAK bool g_showMappings asm("_ZN6CCheat15m_bShowMappingsE");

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
WEAK void CWidget::Update() { g_baseUpdateCount++; }
WEAK void CWidget::ManageAlpha() { g_manageAlphaCount++; }
WEAK void CWidget::SetTexture(CSprite2d& sprite, char* name,
                              bool force) {
    if (g_textureCount < 8) {
        g_textureSprites[g_textureCount] = &sprite;
        std::strncpy(g_textureNames[g_textureCount], name, 31);
        g_textureForce[g_textureCount] = force;
    }
    g_textureCount++;
}
WEAK void CWidget::SetTextureStatic(CSprite2d& sprite,
                                    char* name) {
    g_staticTextureSprite = &sprite;
    std::strncpy(g_staticTextureName, name, 31);
    g_staticTextureCount++;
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
WEAK void CWidget::Visualize() {}
WEAK double CWidget::m_fElapsedTime;

WEAK bool CHID::Implements(HIDMapping mapping) {
    g_implementsMapping = mapping;
    return g_implements;
}
WEAK void CHID::DrawHelpIcon(char const* name, HIDMapping mapping,
                             float x, float y, float z,
                             int32 type, bool flag) {
    g_helpName = name;
    g_helpMapping = mapping;
    g_helpX = x;
    g_helpY = y;
    g_helpZ = z;
    g_helpType = type;
    g_helpFlag = flag;
    g_helpCount++;
}
WEAK void SpriteDrawStub(CSprite2d& sprite, CRect const& rect,
                         CRGBA const& colour)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA");
WEAK void SpriteDrawStub(CSprite2d& sprite, CRect const& rect,
                         CRGBA const& colour) {
    if (g_drawCount < 16) {
        g_draws[g_drawCount] = {&sprite, rect, colour, {}, false};
    }
    g_drawCount++;
}
WEAK void SpriteDrawUVStub(CSprite2d& sprite, CRect const& rect,
                           CRGBA const& colour, float u1, float v1,
                           float u2, float v2, float u3, float v3,
                           float u4, float v4)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBAffffffff");
WEAK void SpriteDrawUVStub(CSprite2d& sprite, CRect const& rect,
                           CRGBA const& colour, float u1, float v1,
                           float u2, float v2, float u3, float v3,
                           float u4, float v4) {
    if (g_drawCount < 16) {
        g_draws[g_drawCount] = {&sprite, rect, colour,
                                {u1, v1, u2, v2, u3, v3, u4, v4},
                                true};
    }
    g_drawCount++;
}

static void ResetControls() {
    g_baseUpdateCount = g_manageAlphaCount = 0;
    g_touched = false;
    g_textureCount = 0;
    g_staticTextureCount = 0;
    g_drawCount = 0;
    g_implements = false;
    g_helpCount = 0;
    g_showMappings = false;
    CWidget::m_fElapsedTime = 0.0;
    RsGlobalStorage.maximumWidth = 1280;
    RsGlobalStorage.maximumHeight = 896;
}

int main() {
    ResetControls();
    WidgetPosition pos(0.5f, 0.5f, 0.1f, 0.2f);
    CWidgetButton btn("btn", pos,
                      CWidgetButton::BUTTON_FLAGS_TURNS_RED, 32,
                      HID_MAPPING_ATTACK);
    // CIRCULAR|PRESERVE_ASPECT forced on top of caller's 32.
    CHECK(btn.m_nFlags == (32 | 1 | 2));
    CHECK(btn.m_nButtonFlags == 1);
    CHECK(btn.m_HIDMapping == HID_MAPPING_ATTACK);
    CHECK_F(btn.m_fPulssateTime, 0.0f);
    CHECK_F(btn.m_fFillLevel, 0.0f);
    CHECK_F(btn.m_fTVTop, 0.0f);
    CHECK_F(btn.m_fTVBottom, 1.0f);
    CHECK(std::strcmp(btn.GetName(), "BTN") == 0);
    CHECK(btn.IsButton());
    btn.SetButtonFlags(5);
    CHECK(btn.GetButtonFlags() == 5);
    btn.SetButtonFlags(CWidgetButton::BUTTON_FLAGS_TURNS_RED);

    // Update tinting.
    btn.m_Color.a = 77;
    g_touched = true;
    btn.Update();
    CHECK(g_baseUpdateCount == 1 && g_manageAlphaCount == 1);
    CHECK(btn.m_Color.r == 102 && btn.m_Color.g == 51 &&
          btn.m_Color.b == 102 && btn.m_Color.a == 77);
    btn.SetButtonFlags(0);
    btn.Update();
    CHECK(btn.m_Color.r == 255 && btn.m_Color.g == 255 &&
          btn.m_Color.b == 255);
    btn.SetButtonFlags(CWidgetButton::BUTTON_FLAGS_TURNS_RED);
    g_touched = false;
    btn.m_Color.r = 1;
    btn.Update();
    CHECK(btn.m_Color.r == 255);

    // SetFillSprite.
    ResetControls();
    btn.SetFillSprite("fill", 0.25f, 0.75f);
    CHECK_F(btn.m_fTVTop, 0.25f);
    CHECK_F(btn.m_fTVBottom, 0.75f);
    CHECK(g_textureCount == 1);
    CHECK(g_textureSprites[0] == &btn.m_SpriteFill);
    CHECK(std::strcmp(g_textureNames[0], "fill") == 0);
    CHECK(g_textureForce[0]);

    // Draw: alpha 0 draws nothing.
    btn.m_RectScreen = CRect(100.0f, 200.0f, 300.0f, 100.0f);
    btn.m_Sprite.m_pTexture = (void*)1;
    btn.m_SpriteFill.m_pTexture = (void*)2;
    btn.m_Color = CRGBA(10, 20, 30, 0);
    btn.Draw();
    CHECK(g_drawCount == 0 && g_helpCount == 0);

    // Draw: main sprite + two fill bands. v = .25+.5*.5 = .5,
    // w = .5, splitY = 100 + .5*100 = 150.
    btn.m_fFillLevel = 0.5f;
    btn.m_Color.a = 200;
    btn.Draw();
    CHECK(g_drawCount == 3);
    CHECK(g_draws[0].sprite == &btn.m_Sprite && !g_draws[0].hasUV);
    CHECK_F(g_draws[0].rect.left, 100.0f);
    CHECK(g_draws[0].colour.r == 10 && g_draws[0].colour.a == 200);
    CHECK(g_draws[1].sprite == &btn.m_SpriteFill &&
          g_draws[1].hasUV);
    CHECK_F(g_draws[1].rect.top, 150.0f);
    CHECK_F(g_draws[1].rect.bottom, 100.0f);
    CHECK(g_draws[1].colour.r == 255 &&
          g_draws[1].colour.a == 200);
    CHECK_F(g_draws[1].uv[5], 0.5f);
    CHECK_F(g_draws[1].uv[7], 0.5f);
    CHECK_F(g_draws[2].rect.top, 200.0f);
    CHECK_F(g_draws[2].rect.bottom, 150.0f);
    CHECK(g_draws[2].colour.r == 0x99 &&
          g_draws[2].colour.g == 0xCC &&
          g_draws[2].colour.b == 0x99);
    CHECK_F(g_draws[2].uv[1], 0.5f);
    CHECK_F(g_draws[2].uv[7], 1.0f);
    // Mapping not implemented: no help icon.
    CHECK(g_helpCount == 0);

    // Help icon gating: implemented but neither flag nor cheat.
    ResetControls();
    g_implements = true;
    btn.Draw();
    CHECK(g_helpCount == 0);
    // Cheat on: icon at right/top minus 0.375*height, alpha as
    // type.
    g_showMappings = true;
    btn.Draw();
    CHECK(g_helpCount == 1);
    CHECK(g_helpName == nullptr);
    CHECK(g_helpMapping == HID_MAPPING_ATTACK);
    CHECK_F(g_helpZ, 37.5f);
    CHECK_F(g_helpX, 300.0f - 37.5f);
    CHECK_F(g_helpY, 200.0f - 37.5f);
    CHECK(g_helpType == 200 && !g_helpFlag);
    // 640x448 flag alone also enables it.
    g_showMappings = false;
    btn.m_nFlags |= WIDGET_FLAG_640_448_ASPECT;
    btn.Draw();
    CHECK(g_helpCount == 2);
    btn.m_nFlags &= ~WIDGET_FLAG_640_448_ASPECT;

    // Pulsate: ratios 2x2, centre (1,1), half = scale*.1*2.
    ResetControls();
    btn.m_fPulssateTime = 0.0f;
    btn.Pulsate();
    CHECK_F(btn.m_RectScreen.left, 0.8f);
    CHECK_F(btn.m_RectScreen.top, 1.2f);
    CHECK_F(btn.m_RectScreen.right, 1.2f);
    CHECK_F(btn.m_RectScreen.bottom, 0.8f);
    btn.m_fPulssateTime = 1.15f; // first ramp: scale 1.0725
    btn.Pulsate();
    CHECK_F(btn.m_RectScreen.right, 1.0f + 1.0725f * 0.2f);
    btn.m_fPulssateTime = 1.25f; // between windows: scale 1
    btn.Pulsate();
    CHECK_F(btn.m_RectScreen.right, 1.2f);
    btn.m_fPulssateTime = 1.35f; // second ramp
    btn.Pulsate();
    CHECK_F(btn.m_RectScreen.right, 1.0f + 1.0725f * 0.2f);
    btn.m_fPulssateTime = 1.4f; // wraps modulo 1.5
    CWidget::m_fElapsedTime = 0.2;
    btn.Pulsate();
    CHECK_F(btn.m_fPulssateTime, 0.1f);
    CHECK_F(btn.m_RectScreen.right, 1.2f);

    // DrawHelpIcon implemented: forwards to CHID.
    ResetControls();
    g_implements = true;
    btn.DrawHelpIcon("ico", 10.0f, 20.0f, 30.0f, 40);
    CHECK(g_helpCount == 1 && g_drawCount == 0);
    CHECK(std::strcmp(g_helpName, "ico") == 0);
    CHECK_F(g_helpX, 10.0f);
    CHECK_F(g_helpZ, 30.0f);
    CHECK(g_helpType == 40);
    // Not implemented: fill then main, type as alpha.
    ResetControls();
    btn.DrawHelpIcon("ico", 10.0f, 20.0f, 30.0f, 40);
    CHECK(g_helpCount == 0 && g_drawCount == 2);
    CHECK(g_draws[0].sprite == &btn.m_SpriteFill);
    CHECK(g_draws[1].sprite == &btn.m_Sprite);
    CHECK_F(g_draws[0].rect.left, 10.0f);
    CHECK_F(g_draws[0].rect.top, 50.0f);
    CHECK_F(g_draws[0].rect.right, 40.0f);
    CHECK_F(g_draws[0].rect.bottom, 20.0f);
    CHECK(g_draws[0].colour.a == 40);
    // No textures: nothing.
    btn.m_Sprite.m_pTexture = nullptr;
    btn.m_SpriteFill.m_pTexture = nullptr;
    btn.DrawHelpIcon("ico", 10.0f, 20.0f, 30.0f, 40);
    CHECK(g_drawCount == 2);

    // DrawHelpIconExplicit implemented: CHID with null name.
    ResetControls();
    g_implements = true;
    CWidgetButton::DrawHelpIconExplicit(HID_MAPPING_JUMP, "jmp",
                                        1.0f, 2.0f, 3.0f, 4);
    CHECK(g_helpCount == 1 && g_helpName == nullptr);
    CHECK(g_helpMapping == HID_MAPPING_JUMP);
    CHECK(g_staticTextureCount == 0 && g_drawCount == 0);
    // Not implemented: static sprite retextured and drawn even
    // with no texture.
    ResetControls();
    CWidgetButton::m_StaticSprite.m_pTexture = nullptr;
    CWidgetButton::DrawHelpIconExplicit(HID_MAPPING_JUMP, "jmp",
                                        1.0f, 2.0f, 3.0f, 4);
    CHECK(g_staticTextureCount == 1);
    CHECK(g_staticTextureSprite ==
          &CWidgetButton::m_StaticSprite);
    CHECK(std::strcmp(g_staticTextureName, "jmp") == 0);
    CHECK(g_drawCount == 1);
    CHECK(g_draws[0].sprite == &CWidgetButton::m_StaticSprite);
    CHECK_F(g_draws[0].rect.top, 5.0f);
    CHECK(g_draws[0].colour.a == 4);

    // Deleting destructor through the base.
    CWidget* heap = new CWidgetButton("h", pos, 0, 0,
                                      HID_MAPPING_UNKNOWN);
    delete heap;

    if (failures == 0)
        std::printf("test_widget_button: OK\n");
    return failures ? 1 : 0;
}
