// Host tests for CWidgetButtonMissionCancel (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak; CRGBA::CRGBA is not reversed yet and has a
// weak inert stub in collision_stubs.cpp, so its stubs here
// are strong. No libc/libm/std::/new/delete/vtable/typeinfo
// stubs, and no vptr assertions.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/WidgetButtonMissionCancel.h"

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
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)
#define WEAK __attribute__((weak))

// ---- stub control state -------------------------------------------
static char const* g_ctorTexture;
static uint32 g_ctorButtonFlags, g_ctorWidgetFlags;
static HIDMapping g_ctorMapping;
static int g_fillCount;
static int g_buttonUpdateCount;
static int g_posCount;
static int32 g_posIds[4];
static int g_texCount;
static char const* g_texNames[4];
static bool g_texForce[4];
static CSprite2d* g_texSprite;
static char g_events[128];
static void* g_switchTo; // script installed by SetTexture
static bool g_switchArmed;

static void LogEvent(char const* token) {
    std::strcat(g_events, token);
    std::strcat(g_events, ";");
}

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
WEAK void* pActiveScriptsStub
    asm("_ZN11CTheScripts14pActiveScriptsE");

WEAK void CWidget::SetTexture(CSprite2d& sprite, char* name,
                              bool force) {
    if (g_texCount < 4) {
        g_texNames[g_texCount] = name;
        g_texForce[g_texCount] = force;
    }
    g_texCount++;
    g_texSprite = &sprite;
    LogEvent(name);
    if (g_switchArmed &&
        std::strcmp(name, "hud_drop_jetpack") == 0)
        pActiveScriptsStub = g_switchTo;
}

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
    LogEvent("base");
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

WEAK void GetWidgetPositionStub(int32 id, float& x, float& y,
                                float& sx, float& sy)
    asm("_ZN15CTouchInterface17GetWidgetPositionENS_"
        "17WidgetPositionIDsERfS1_S1_S1_");
WEAK void GetWidgetPositionStub(int32 id, float& x, float& y,
                                float& sx, float& sy) {
    if (g_posCount < 4)
        g_posIds[g_posCount] = id;
    g_posCount++;
    char token[16];
    std::snprintf(token, sizeof(token), "pos%d", (int)id);
    LogEvent(token);
    x = (float)id;
    y = (float)id + 0.1f;
    sx = (float)id + 0.2f;
    sy = (float)id + 0.3f;
}

static char g_scriptBuf[64];
static char g_scriptBuf2[64];
static void SetScript(char* buf, char const* name) {
    std::memset(buf, 0, 64);
    std::strcpy(buf + 0x10, name); // name at +0x10 (TERAMATI)
    pActiveScriptsStub = buf;
}

static void ResetControls() {
    g_fillCount = 0;
    g_buttonUpdateCount = 0;
    g_posCount = 0;
    g_posIds[0] = g_posIds[1] = -1;
    g_texCount = 0;
    g_texNames[0] = g_texNames[1] = nullptr;
    g_texForce[0] = g_texForce[1] = true;
    g_texSprite = nullptr;
    g_events[0] = '\0';
    g_switchTo = nullptr;
    g_switchArmed = false;
    pActiveScriptsStub = nullptr;
}

int main() {
    ResetControls();
    WidgetPosition pos(0.5f, 0.6f, 0.1f, 0.2f);
    CWidgetButtonMissionCancel btn(
        "cancelbtn", pos, HID_MAPPING_MISSION_START_AND_CANCEL);
    // Hardcoded flags, texture/mapping passed through, and no
    // fill sprite set (TERAMATI).
    CHECK(std::strcmp(g_ctorTexture, "cancelbtn") == 0);
    CHECK(g_ctorButtonFlags ==
          (uint32)CWidgetButton::BUTTON_FLAGS_TURNS_RED);
    CHECK(g_ctorWidgetFlags == 0x2C00u);
    CHECK(g_ctorWidgetFlags ==
          (WIDGET_FLAG_ALT_INPUT_BACK | 2048u | 1024u));
    CHECK(g_ctorMapping == HID_MAPPING_MISSION_START_AND_CANCEL);
    CHECK(btn.m_nButtonFlags == 1);
    CHECK(btn.m_HIDMapping ==
          HID_MAPPING_MISSION_START_AND_CANCEL);
    CHECK(g_fillCount == 0);
    CHECK(std::strcmp(btn.GetName(), "BT Cancel") == 0);
    CWidget* base = &btn;
    CHECK(std::strcmp(base->GetName(), "BT Cancel") == 0);

    // No active script: base update, position 38 written over
    // origin/scale, sprite reset to hud_x, then return.
    ResetControls();
    btn.Update();
    CHECK(g_buttonUpdateCount == 1);
    CHECK(g_posCount == 1 && g_posIds[0] == 38);
    CHECK_F(btn.m_fOriginX, 38.0f);
    CHECK_F(btn.m_fOriginY, 38.1f);
    CHECK_F(btn.m_fScaleX, 38.2f);
    CHECK_F(btn.m_fScaleY, 38.3f);
    CHECK(g_texCount == 1);
    CHECK(std::strcmp(g_texNames[0], "hud_x") == 0);
    CHECK(g_texForce[0] == false);
    CHECK(g_texSprite == &btn.m_Sprite);
    CHECK(std::strcmp(g_events, "base;pos38;hud_x;") == 0);

    // Unrelated script: same, no second texture/position.
    ResetControls();
    SetScript(g_scriptBuf, "intro1");
    btn.Update();
    CHECK(g_posCount == 1 && g_posIds[0] == 38);
    CHECK(g_texCount == 1);
    CHECK(std::strcmp(g_events, "base;pos38;hud_x;") == 0);

    // bball / bbchal: sprite becomes hud_drop_jetpack, but no
    // second reposition (final name is not shr...).
    for (char const* name : {"bball", "bbchal"}) {
        ResetControls();
        SetScript(g_scriptBuf, name);
        btn.Update();
        CHECK(g_posCount == 1 && g_posIds[0] == 38);
        CHECK(g_texCount == 2);
        CHECK(std::strcmp(g_texNames[1], "hud_drop_jetpack") ==
              0);
        CHECK(g_texForce[1] == false);
        CHECK(std::strcmp(
                  g_events,
                  "base;pos38;hud_x;hud_drop_jetpack;") == 0);
    }

    // shr...: jetpack sprite, then the quirk reposition with
    // id 0 (strcmp result in w0), overwriting origin/scale.
    ResetControls();
    SetScript(g_scriptBuf, "shrange");
    btn.Update();
    CHECK(g_posCount == 2);
    CHECK(g_posIds[0] == 38 && g_posIds[1] == 0);
    CHECK_F(btn.m_fOriginX, 0.0f);
    CHECK_F(btn.m_fOriginY, 0.1f);
    CHECK_F(btn.m_fScaleX, 0.2f);
    CHECK_F(btn.m_fScaleY, 0.3f);
    CHECK(g_texCount == 2);
    CHECK(std::strcmp(g_events,
                      "base;pos38;hud_x;hud_drop_jetpack;pos0;") ==
          0);

    // pActiveScripts is reloaded after the second SetTexture:
    // bball switching to shr... during it still repositions.
    ResetControls();
    SetScript(g_scriptBuf, "bball");
    std::memset(g_scriptBuf2, 0, sizeof(g_scriptBuf2));
    std::strcpy(g_scriptBuf2 + 0x10, "shrange");
    g_switchTo = g_scriptBuf2;
    g_switchArmed = true;
    btn.Update();
    CHECK(g_posCount == 2 && g_posIds[1] == 0);

    // ...switching to no script returns before repositioning.
    ResetControls();
    SetScript(g_scriptBuf, "bball");
    g_switchTo = nullptr;
    g_switchArmed = true;
    btn.Update();
    CHECK(g_posCount == 1);
    CHECK(g_texCount == 2);

    // ...switching to an unrelated script: no reposition.
    ResetControls();
    SetScript(g_scriptBuf, "shrange");
    std::memset(g_scriptBuf2, 0, sizeof(g_scriptBuf2));
    std::strcpy(g_scriptBuf2 + 0x10, "intro1");
    g_switchTo = g_scriptBuf2;
    g_switchArmed = true;
    btn.Update();
    CHECK(g_posCount == 1 && g_posIds[0] == 38);

    if (failures == 0)
        std::printf("test_widget_button_mission_cancel: OK\n");
    return failures ? 1 : 0;
}
