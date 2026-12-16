// Host tests for CWidgetButtonAnimatedArcade (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak; CRGBA::CRGBA is not reversed yet and has a
// weak inert stub in collision_stubs.cpp, so its stubs here
// are strong. No libc/libm/std::/new/delete/vtable/typeinfo
// stubs, and no vptr assertions.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/WidgetButtonAnimatedArcade.h"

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
#define WEAK __attribute__((weak))

// ---- stub control state -------------------------------------------
static char const* g_ctorTexture;
static char const* g_ctorDepressed;
static WidgetPosition g_ctorPos;
static uint32 g_ctorButtonFlags, g_ctorWidgetFlags;
static char const* g_ctorText;
static HIDMapping g_ctorMapping;
static int g_animatedDtorCount;
static int g_animatedSetValueCount;
static CSprite2d* g_textureSprites[8];
static char g_textureNames[8][32];
static bool g_textureForce[8];
static int g_textureCount;

// ---- strong stubs: not yet reversed --------------------------------
CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}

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
    if (g_textureCount < 8) {
        g_textureSprites[g_textureCount] = &sprite;
        std::strncpy(g_textureNames[g_textureCount], name, 31);
        g_textureNames[g_textureCount][31] = '\0';
        g_textureForce[g_textureCount] = force;
    }
    g_textureCount++;
    sprite.m_pTexture = (void*)name;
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
      m_fFillLevel(0.0f), m_fTVTop(0.0f), m_fTVBottom(1.0f) {}
WEAK void CWidgetButton::Update() {}
WEAK void CWidgetButton::Draw() {}
WEAK void CWidgetButton::DrawHelpIcon(char const*, float, float,
                                      float, int32) {}
WEAK char const* CWidgetButton::GetName() { return "BTN"; }
WEAK bool CWidgetButton::IsButton() { return true; }
WEAK void CWidgetButton::Pulsate() {}
WEAK void CWidgetButton::SetFillSprite(char const*, float, float) {}

WEAK CWidgetButtonAnimated::CWidgetButtonAnimated(
    char const* textureName, char const* textureNameDepressed,
    WidgetPosition const& pos, uint32 buttonFlags,
    uint32 widgetFlags, char const* text, HIDMapping mapping)
    : CWidgetButton(textureName, pos, buttonFlags, widgetFlags,
                    mapping),
      m_pPrev(nullptr), m_pNext(nullptr),
      m_TextColor(255, 255, 255, 255), m_fTextPctY(0.5f),
      m_HIDMappingInitial(mapping) {
    g_ctorTexture = textureName;
    g_ctorDepressed = textureNameDepressed;
    g_ctorPos = pos;
    g_ctorButtonFlags = buttonFlags;
    g_ctorWidgetFlags = widgetFlags;
    g_ctorText = text;
    g_ctorMapping = mapping;
    std::strcpy(m_szText, text ? text : "");
}
WEAK CWidgetButtonAnimated::~CWidgetButtonAnimated() {
    g_animatedDtorCount++;
}
WEAK void CWidgetButtonAnimated::Draw() {}
WEAK char const* CWidgetButtonAnimated::GetName() {
    return "BTN AN";
}
WEAK float CWidgetButtonAnimated::GetWidgetValue() {
    return (m_nButtonFlags &
            CWidgetButton::BUTTON_FLAG_IS_STUCK_DOWN)
               ? 1.0f
               : 0.0f;
}
WEAK void CWidgetButtonAnimated::SetWidgetValue(float) {
    g_animatedSetValueCount++;
}
WEAK void CWidgetButtonAnimated::SetWidgetValue2(float, float) {}
WEAK void CWidgetButtonAnimated::Update() {}

static void ResetTextures() { g_textureCount = 0; }

// One colour: exactly two forced SetTexture calls, normal
// sprite to the Released name first, depressed sprite to the
// Pressed name second (TERAMATI order).
static void CheckColour(CWidgetButtonAnimatedArcade& btn,
                        float value, char const* released,
                        char const* pressed) {
    ResetTextures();
    btn.SetWidgetValue(value);
    CHECK(g_textureCount == 2);
    CHECK(g_textureSprites[0] == &btn.m_Sprite);
    CHECK(std::strcmp(g_textureNames[0], released) == 0);
    CHECK(g_textureForce[0]);
    CHECK(g_textureSprites[1] == &btn.m_SpriteDepressed);
    CHECK(std::strcmp(g_textureNames[1], pressed) == 0);
    CHECK(g_textureForce[1]);
}

int main() {
    WidgetPosition pos(0.5f, 0.6f, 0.1f, 0.2f);
    CWidgetButtonAnimatedArcade btn(
        "tex", "texDown", pos, 7u, 32u, "hello",
        HID_MAPPING_ATTACK);
    // Ctor forwards every argument unchanged (TERAMATI).
    CHECK(std::strcmp(g_ctorTexture, "tex") == 0);
    CHECK(std::strcmp(g_ctorDepressed, "texDown") == 0);
    CHECK(g_ctorPos.m_fOriginX == 0.5f &&
          g_ctorPos.m_fOriginY == 0.6f &&
          g_ctorPos.m_fScaleX == 0.1f &&
          g_ctorPos.m_fScaleY == 0.2f);
    CHECK(g_ctorButtonFlags == 7u);
    CHECK(g_ctorWidgetFlags == 32u);
    CHECK(std::strcmp(g_ctorText, "hello") == 0);
    CHECK(g_ctorMapping == HID_MAPPING_ATTACK);
    CHECK(btn.m_nButtonFlags == 7u);
    // GetName is inherited from the base ("BTN AN").
    CHECK(std::strcmp(btn.GetName(), "BTN AN") == 0);

    // The four colours (TERAMATI names/order/force).
    CheckColour(btn, 0.0f, "ArcadeGreenReleased",
                "ArcadeGreenPressed");
    CheckColour(btn, 1.0f, "ArcadeYellowReleased",
                "ArcadeYellowPressed");
    CheckColour(btn, 2.0f, "ArcadeRedReleased",
                "ArcadeRedPressed");
    CheckColour(btn, 3.0f, "ArcadeBlackReleased",
                "ArcadeBlackPressed");
    // -0.0f compares equal to 0.0f, as in the original fcmp.
    CheckColour(btn, -0.0f, "ArcadeGreenReleased",
                "ArcadeGreenPressed");

    // Any other value changes nothing (TERAMATI): no texture
    // calls at all, NaN included.
    float const ignored[] = {
        4.0f, -1.0f, 0.5f, 2.5f,
        std::numeric_limits<float>::quiet_NaN(),
        std::numeric_limits<float>::infinity(),
    };
    for (float value : ignored) {
        ResetTextures();
        btn.SetWidgetValue(value);
        CHECK(g_textureCount == 0);
    }

    // Quirk: the base override is never called and
    // IS_STUCK_DOWN is never touched, even by value 1
    // (TERAMATI) — GetWidgetValue keeps reporting the stuck
    // state, not the colour.
    CHECK(g_animatedSetValueCount == 0);
    btn.m_nButtonFlags = 0;
    btn.SetWidgetValue(1.0f);
    CHECK(btn.m_nButtonFlags == 0u);
    CHECK(btn.GetWidgetValue() == 0.0f);
    btn.m_nButtonFlags =
        CWidgetButton::BUTTON_FLAG_IS_STUCK_DOWN;
    btn.SetWidgetValue(0.0f);
    CHECK(btn.m_nButtonFlags ==
          (uint32)CWidgetButton::BUTTON_FLAG_IS_STUCK_DOWN);
    CHECK(btn.GetWidgetValue() == 1.0f);

    // Virtual dispatch reaches this override (slot 0x1C).
    CWidget* base = &btn;
    ResetTextures();
    base->SetWidgetValue(2.0f);
    CHECK(g_textureCount == 2);
    CHECK(std::strcmp(g_textureNames[0], "ArcadeRedReleased") ==
          0);

    // Heap delete runs the (inline) destructor chain into
    // the base D2 exactly once.
    int const dtorBefore = g_animatedDtorCount;
    CWidgetButtonAnimatedArcade* heap =
        new CWidgetButtonAnimatedArcade(
            nullptr, nullptr, pos, 0u, 0u, nullptr,
            HID_MAPPING_UNKNOWN);
    delete heap;
    CHECK(g_animatedDtorCount == dtorBefore + 1);

    if (failures == 0)
        std::printf("test_widget_button_animated_arcade: OK\n");
    return failures ? 1 : 0;
}
