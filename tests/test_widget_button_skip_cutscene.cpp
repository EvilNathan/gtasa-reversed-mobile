// Host tests for CWidgetButtonSkipCutscene (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak; CRGBA::CRGBA is not reversed yet and has a
// weak inert stub in collision_stubs.cpp, so its stubs here
// are strong. No libc/libm/std::/new/delete/vtable/typeinfo
// stubs, and no vptr assertions.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/WidgetButtonSkipCutscene.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>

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
static uint32 g_ctorButtonFlags, g_ctorWidgetFlags;
static HIDMapping g_ctorMapping;
static int g_fillCount;
static int g_buttonUpdateCount;
static uint32 g_flagsAtButtonUpdate;
static int32 g_inputType;
static int g_inputTypeCount;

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
    g_ctorTexture = textureName;
    g_ctorButtonFlags = buttonFlags;
    g_ctorWidgetFlags = widgetFlags;
    g_ctorMapping = mapping;
}
WEAK void CWidgetButton::Update() {
    g_buttonUpdateCount++;
    g_flagsAtButtonUpdate = m_nFlags;
}
WEAK void CWidgetButton::Draw() {}
WEAK void CWidgetButton::DrawHelpIcon(char const*, float, float,
                                      float, int32) {}
WEAK char const* CWidgetButton::GetName() { return "BTN"; }
WEAK bool CWidgetButton::IsButton() { return true; }
WEAK void CWidgetButton::Pulsate() {}
WEAK void CWidgetButton::SetFillSprite(char const*, float, float) {
    g_fillCount++;
}

WEAK int32 HIDGetInputTypeStub() asm("_ZN4CHID12GetInputTypeEv");
WEAK int32 HIDGetInputTypeStub() {
    g_inputTypeCount++;
    return g_inputType;
}

static void ResetControls() {
    g_fillCount = 0;
    g_buttonUpdateCount = 0;
    g_flagsAtButtonUpdate = 0;
    g_inputType = 0;
    g_inputTypeCount = 0;
}

int main() {
    ResetControls();
    WidgetPosition pos(0.5f, 0.6f, 0.1f, 0.2f);
    CWidgetButtonSkipCutscene btn("skipbtn", pos);
    // Hardcoded flags/mapping, texture passed through, and no
    // fill sprite set (TERAMATI).
    CHECK(std::strcmp(g_ctorTexture, "skipbtn") == 0);
    CHECK(g_ctorButtonFlags ==
          (uint32)CWidgetButton::BUTTON_FLAGS_TURNS_RED);
    CHECK(g_ctorWidgetFlags ==
          (WIDGET_FLAG_ALT_INPUT_BACK | 4u));
    CHECK(g_ctorMapping == HID_MAPPING_SKIP_CUTSCENE);
    CHECK(btn.m_nButtonFlags == 1);
    CHECK(btn.m_HIDMapping == HID_MAPPING_SKIP_CUTSCENE);
    CHECK(btn.m_nFlags == (WIDGET_FLAG_ALT_INPUT_BACK | 4u));
    CHECK(g_fillCount == 0);
    CHECK(std::strcmp(btn.GetName(), "BT Skip") == 0);
    // Virtual dispatch reaches the overrides.
    CWidget* base = &btn;
    CHECK(std::strcmp(base->GetName(), "BT Skip") == 0);

    // Draw is a bare ret: no state changes (quirk).
    btn.m_nFlags = 0x1234u;
    btn.m_Color = CRGBA(1, 2, 3, 4);
    btn.Draw();
    base->Draw();
    CHECK(btn.m_nFlags == 0x1234u);
    CHECK(btn.m_Color.r == 1 && btn.m_Color.a == 4);

    // Update, KEYBOARD (2): flag 2048 cleared, other bits
    // kept, flag already written when the base update runs.
    ResetControls();
    g_inputType = 2;
    btn.m_nFlags = 2048u | 0x2007u;
    btn.Update();
    CHECK(g_inputTypeCount == 1);
    CHECK(g_buttonUpdateCount == 1);
    CHECK(btn.m_nFlags == 0x2007u);
    CHECK(g_flagsAtButtonUpdate == 0x2007u);

    // Update, TOUCH (0) and JOYPAD (1): flag 2048 set.
    for (int32 type = 0; type <= 1; type++) {
        ResetControls();
        g_inputType = type;
        btn.m_nFlags = 0x2007u;
        btn.Update();
        CHECK(g_inputTypeCount == 1);
        CHECK(g_buttonUpdateCount == 1);
        CHECK(btn.m_nFlags == (0x2007u | 2048u));
        CHECK(g_flagsAtButtonUpdate == (0x2007u | 2048u));
    }

    // Any other value (incl. negative / out of enum range)
    // also sets the flag: only == 2 clears it (TERAMATI cmp).
    for (int32 type : {-1, 3, 99}) {
        ResetControls();
        g_inputType = type;
        btn.m_nFlags = 0u;
        btn.Update();
        CHECK(btn.m_nFlags == 2048u);
        CHECK(g_buttonUpdateCount == 1);
    }
    // Keyboard with the flag already clear stays clear.
    ResetControls();
    g_inputType = 2;
    btn.m_nFlags = 0u;
    btn.Update();
    CHECK(btn.m_nFlags == 0u);

    if (failures == 0)
        std::printf("test_widget_button_skip_cutscene: OK\n");
    return failures ? 1 : 0;
}
