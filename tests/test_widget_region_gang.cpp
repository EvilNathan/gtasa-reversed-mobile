// Host tests for CWidgetRegionGang (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak. No libc/libm/std::/new/delete/vtable/
// typeinfo stubs, and the vptr is never asserted.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/WidgetRegionGang.h"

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
#define WEAK __attribute__((weak))

static bool Near(float a, float b) {
    return std::fabs(a - b) < 0.001f;
}

// ---- stub control state -------------------------------------------
static int g_regionUpdateCount, g_manageAlphaCount;
static int g_setTextureCount, g_spriteDrawCount, g_xluCount;
static int g_spriteDtorCount, g_setRectCount;
static int32 g_ctorFlags;
static HIDMapping g_ctorMapping;
static char g_ctorName[64];
static char g_textureNames[4][64];
static CSprite2d* g_textureSprites[4];
static bool g_textureForce[4];
static CSprite2d* g_drawSprite;
static CRect g_drawRect, g_xluRect;
static CRGBA g_drawColour, g_xluColours[4];

// ---- weak stubs: already reversed ---------------------------------
WEAK CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
WEAK CSprite2d::CSprite2d() : m_pTexture(nullptr) {}
WEAK CSprite2d::~CSprite2d() { g_spriteDtorCount++; }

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
    std::strncpy(g_ctorName, textureName ? textureName : "",
                 sizeof(g_ctorName) - 1);
}
WEAK CWidget::~CWidget() {}
WEAK void CWidget::ManageAlpha() { g_manageAlphaCount++; }
WEAK bool CWidget::GetEnabled() { return m_bEnabled; }
WEAK void CWidget::SetEnabled(bool enabled) {
    m_bEnabled = enabled;
}
WEAK void CWidget::SetScreenRect(CRect const& rect) {
    g_setRectCount++;
    m_RectScreen = rect;
}
WEAK void CWidget::SetTexture(CSprite2d& sprite, char* name,
                              bool force) {
    if (g_setTextureCount < 4) {
        g_textureSprites[g_setTextureCount] = &sprite;
        g_textureForce[g_setTextureCount] = force;
        std::strncpy(g_textureNames[g_setTextureCount],
                     name ? name : "", 63);
    }
    g_setTextureCount++;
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

WEAK CWidgetRegion::CWidgetRegion(char const* textureName,
                                  WidgetPosition const& pos,
                                  int32 flags, HIDMapping mapping)
    : CWidget(textureName, pos, (uint32)flags, mapping) {
    g_ctorFlags = flags;
    g_ctorMapping = mapping;
}
WEAK void CWidgetRegion::Update() { g_regionUpdateCount++; }
WEAK void CWidgetRegion::Draw() {}
WEAK void CWidgetRegion::DrawFrame(float, CRect, float) {}
WEAK float CWidgetRegion::StretchX(float value) { return value; }
WEAK float CWidgetRegion::StretchY(float value) { return value; }

WEAK CWidget* CTouchInterface::m_pWidgets[190];

// CSprite2d::Draw / DrawRectXLU, reversed in Sprite2d.cpp but
// not declared in HUD/Widget.h, so asm-labelled here.
WEAK void SpriteDrawStub(CSprite2d& sprite, CRect const& rect,
                         CRGBA const& colour)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA");
WEAK void SpriteDrawStub(CSprite2d& sprite, CRect const& rect,
                         CRGBA const& colour) {
    g_spriteDrawCount++;
    g_drawSprite = &sprite;
    g_drawRect = rect;
    g_drawColour = colour;
}
WEAK void DrawRectXLUStub(CRect const& rect, CRGBA const& c1,
                          CRGBA const& c2, CRGBA const& c3,
                          CRGBA const& c4)
    asm("_ZN9CSprite2d11DrawRectXLUERK5CRectRK5CRGBAS5_S5_S5_");
WEAK void DrawRectXLUStub(CRect const& rect, CRGBA const& c1,
                          CRGBA const& c2, CRGBA const& c3,
                          CRGBA const& c4) {
    g_xluCount++;
    g_xluRect = rect;
    g_xluColours[0] = c1;
    g_xluColours[1] = c2;
    g_xluColours[2] = c3;
    g_xluColours[3] = c4;
}

namespace {
struct FakeWidget : CWidget {
    FakeWidget()
        : CWidget("fake", WidgetPosition(0, 0, 0, 0), 0,
                  HID_MAPPING_UNKNOWN) {}
    char const* GetName() override { return "Fake"; }
};
} // namespace

int main() {
    // Replay widget slot: raw zeroed storage, GangWidgetActive
    // is the byte at +0xB1 (checked there, no vptr assert).
    alignas(16) static uint8 replayStorage[0xC8];
    std::memset(replayStorage, 0, sizeof(replayStorage));
    CTouchInterface::m_pWidgets[159] =
        reinterpret_cast<CWidget*>(replayStorage);

    WidgetPosition pos(0.5f, 0.25f, 0.1f, 0.2f);
    {
        CWidgetRegionGang gang("gangtex", pos);
        CHECK(std::strcmp(g_ctorName, "gangtex") == 0);
        CHECK(g_ctorFlags == 0xC0C);
        CHECK(g_ctorMapping == HID_MAPPING_GANG_RECRUIT);
        CHECK(std::strcmp(gang.GetName(), "Gang") == 0);
        CHECK(gang.IsRegion());
        // Overlay texture first, then the gang title.
        CHECK(g_setTextureCount == 2);
        CHECK(std::strcmp(g_textureNames[0], "white") == 0);
        CHECK(g_textureSprites[0] == &gang.mSpriteOverlay);
        CHECK(std::strcmp(g_textureNames[1],
                          "GangBackground") == 0);
        CHECK(g_textureSprites[1] == &gang.mGangTitle);
        CHECK(g_textureForce[0] && g_textureForce[1]);

        // BuildRects with no gang widgets: only mTitle moves.
        // rect (0,200,100,0): inset 10, cornerWidth 40.
        gang.m_RectScreen = CRect(0.0f, 200.0f, 100.0f, 0.0f);
        gang.BuildRects();
        CHECK(g_setRectCount == 0);
        CHECK(Near(gang.mTitle.left, 4.5f));
        CHECK(Near(gang.mTitle.top, 54.0f));
        CHECK(Near(gang.mTitle.right, 54.5f));
        CHECK(Near(gang.mTitle.bottom, 10.0f));

        FakeWidget buttons[6];
        for (int i = 0; i < 6; i++)
            CTouchInterface::m_pWidgets[106 + i] = &buttons[i];

        // All six present, positive/negative disabled: rects
        // pushed alternating, gang buttons stay enabled.
        buttons[4].m_bEnabled = false; // 110 positive
        buttons[5].m_bEnabled = false; // 111 negative
        gang.BuildRects();
        CHECK(g_setRectCount == 6);
        CHECK(Near(buttons[0].m_RectScreen.left, 10.0f));
        CHECK(Near(buttons[0].m_RectScreen.top, 190.0f));
        CHECK(Near(buttons[0].m_RectScreen.right, 50.0f));
        CHECK(Near(buttons[0].m_RectScreen.bottom, 150.0f));
        CHECK(Near(buttons[1].m_RectScreen.left, 50.0f));
        CHECK(Near(buttons[1].m_RectScreen.right, 90.0f));
        CHECK(Near(buttons[2].m_RectScreen.left, 10.0f));
        CHECK(Near(buttons[3].m_RectScreen.left, 50.0f));
        CHECK(Near(buttons[4].m_RectScreen.left, 10.0f));
        CHECK(Near(buttons[5].m_RectScreen.left, 50.0f));
        CHECK(buttons[0].m_bEnabled && buttons[1].m_bEnabled &&
              buttons[2].m_bEnabled && buttons[3].m_bEnabled);

        // Negative enabled: the four gang buttons disable.
        buttons[5].m_bEnabled = true;
        gang.BuildRects();
        CHECK(!buttons[0].m_bEnabled && !buttons[1].m_bEnabled &&
              !buttons[2].m_bEnabled && !buttons[3].m_bEnabled);
        CHECK(buttons[5].m_bEnabled);

        // One null widget skips the whole block (quirk), but
        // mTitle is still rebuilt.
        for (int i = 0; i < 4; i++)
            buttons[i].m_bEnabled = true;
        CTouchInterface::m_pWidgets[108] = nullptr;
        int rectsBefore = g_setRectCount;
        gang.m_RectScreen = CRect(0.0f, 400.0f, 200.0f, 0.0f);
        gang.BuildRects();
        CHECK(g_setRectCount == rectsBefore);
        CHECK(buttons[0].m_bEnabled);
        CHECK(Near(gang.mTitle.left, 9.0f));
        CHECK(Near(gang.mTitle.bottom, 20.0f));
        CTouchInterface::m_pWidgets[108] = &buttons[2];
        gang.m_RectScreen = CRect(0.0f, 200.0f, 100.0f, 0.0f);

        // Update: nobody enabled -> region off, replay byte
        // cleared; region update + ManageAlpha still run.
        for (int i = 0; i < 6; i++)
            buttons[i].m_bEnabled = false;
        replayStorage[0xB1] = 1;
        gang.Update();
        CHECK(!gang.m_bEnabled);
        CHECK(replayStorage[0xB1] == 0);
        CHECK(g_regionUpdateCount == 1);
        CHECK(g_manageAlphaCount == 1);

        // One enabled button turns the region (and replay
        // byte) on; BuildRects then disables the gang four
        // because negative is the enabled one (quirk chain).
        buttons[5].m_bEnabled = true;
        gang.Update();
        CHECK(gang.m_bEnabled);
        CHECK(replayStorage[0xB1] == 1);
        CHECK(g_regionUpdateCount == 2);
        CHECK(!buttons[0].m_bEnabled);

        // Draw: alpha 0 is inert; otherwise gradient + title.
        gang.m_Color.a = 0;
        gang.Draw();
        CHECK(g_xluCount == 0 && g_spriteDrawCount == 0);
        gang.m_Color.a = 101;
        gang.Draw();
        CHECK(g_xluCount == 1 && g_spriteDrawCount == 1);
        CHECK(Near(g_xluRect.right, 100.0f));
        CHECK(g_xluColours[0].a == 50 &&
              g_xluColours[1].a == 50 &&
              g_xluColours[2].a == 101 &&
              g_xluColours[3].a == 101);
        CHECK(g_xluColours[0].r == 0 && g_xluColours[3].b == 0);
        CHECK(g_drawSprite == &gang.mGangTitle);
        CHECK(Near(g_drawRect.left, gang.mTitle.left));
        CHECK(g_drawColour.r == 255 && g_drawColour.g == 255 &&
              g_drawColour.b == 255 && g_drawColour.a == 101);

        for (int i = 0; i < 6; i++)
            CTouchInterface::m_pWidgets[106 + i] = nullptr;
    }
    // Base sprite + mGangTitle + mSpriteOverlay destruct
    // (fake widgets are already gone; count only grows here
    // by the gang's three, checked loosely below).
    CHECK(g_spriteDtorCount == 9);

    if (failures) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("all ok\n");
    return 0;
}
