// Host tests for CWidgetButtonHorn (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak; CRGBA::CRGBA is not reversed yet and has a
// weak inert stub in collision_stubs.cpp, so its stubs here
// are strong. No libc/libm/std::/new/delete/vtable/typeinfo
// stubs, and no vptr assertions.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/WidgetButtonHorn.h"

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
static int g_buttonUpdateCount;
static int g_widgetDtorCount;
static uint32 g_ctorButtonFlags, g_ctorWidgetFlags;
static int g_posId, g_posCount;
static bool g_posWrite;
// Fake CRunningScript: name char array at +0x10 (TERAMATI).
alignas(16) static char g_script[64];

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
WEAK CWidget::~CWidget() { g_widgetDtorCount++; }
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
    g_ctorButtonFlags = buttonFlags;
    g_ctorWidgetFlags = widgetFlags;
}
WEAK void CWidgetButton::Update() { g_buttonUpdateCount++; }
WEAK void CWidgetButton::Draw() {}
WEAK void CWidgetButton::DrawHelpIcon(char const*, float, float,
                                      float, int32) {}
WEAK char const* CWidgetButton::GetName() { return "BTN"; }
WEAK bool CWidgetButton::IsButton() { return true; }
WEAK void CWidgetButton::Pulsate() {}

WEAK void GetWidgetPositionStub(int32 id, float& x, float& y,
                                float& sx, float& sy)
    asm("_ZN15CTouchInterface17GetWidgetPositionENS_"
        "17WidgetPositionIDsERfS1_S1_S1_");
WEAK void GetWidgetPositionStub(int32 id, float& x, float& y,
                                float& sx, float& sy) {
    g_posId = id;
    g_posCount++;
    if (!g_posWrite)
        return; // leave the zero-initialised locals untouched
    x = (float)id;
    y = (float)id + 0.1f;
    sx = (float)id + 0.2f;
    sy = (float)id + 0.3f;
}
WEAK void* pActiveScriptsStub
    asm("_ZN11CTheScripts14pActiveScriptsE");

static void SetScriptName(char const* name) {
    std::memset(g_script, 0, sizeof(g_script));
    std::strcpy(g_script + 0x10, name);
    pActiveScriptsStub = g_script;
}

int main() {
    CHECK(sizeof(CWidgetButtonHorn) == 0xC8);
    g_posWrite = true;
    SetScriptName("other");

    // Ctor: hardcoded flags/mapping (TERAMATI), and the
    // inlined SetupPositionAndScale overwrites the passed
    // pos with WIDGET_POSITION_HORN (7) while bRhythm is
    // still false in a fresh process (quirk).
    WidgetPosition pos(0.5f, 0.6f, 0.1f, 0.2f);
    CWidgetButtonHorn horn("horn", pos);
    CHECK(g_ctorButtonFlags ==
          (uint32)CWidgetButton::BUTTON_FLAGS_TURNS_RED);
    CHECK(g_ctorWidgetFlags == 0);
    CHECK(horn.m_nButtonFlags == 1);
    CHECK(horn.m_HIDMapping == HID_MAPPING_HORN);
    CHECK(std::strcmp(horn.GetName(), "BT Horn") == 0);
    CHECK(g_posCount == 1 && g_posId == 7);
    CHECK_F(horn.m_fOriginX, 7.0f);
    CHECK_F(horn.m_fOriginY, 7.1f);
    CHECK_F(horn.m_fScaleX, 7.2f);
    CHECK_F(horn.m_fScaleY, 7.3f);

    // SetupPositionAndScale refetches the same position.
    horn.SetupPositionAndScale();
    CHECK(g_posCount == 2 && g_posId == 7);
    // Zero-initialised locals: a fetch that writes nothing
    // zeroes origin/scale (TERAMATI).
    g_posWrite = false;
    horn.SetupPositionAndScale();
    CHECK(g_posCount == 3 && g_posId == 7);
    CHECK_F(horn.m_fOriginX, 0.0f);
    CHECK_F(horn.m_fOriginY, 0.0f);
    CHECK_F(horn.m_fScaleX, 0.0f);
    CHECK_F(horn.m_fScaleY, 0.0f);
    g_posWrite = true;

    // Update with a non-"lowgame" script: base update runs,
    // bRhythm stays false, no refetch (origin stays zeroed).
    horn.Update();
    CHECK(g_buttonUpdateCount == 1);
    CHECK(g_posCount == 3);
    CHECK_F(horn.m_fOriginX, 0.0f);

    // Flip to "lowgame": refetch WIDGET_POSITION_HORN_ALT.
    SetScriptName("lowgame");
    horn.Update();
    CHECK(g_buttonUpdateCount == 2);
    CHECK(g_posCount == 4 && g_posId == 8);
    CHECK_F(horn.m_fOriginX, 8.0f);
    CHECK_F(horn.m_fOriginY, 8.1f);
    CHECK_F(horn.m_fScaleX, 8.2f);
    CHECK_F(horn.m_fScaleY, 8.3f);
    // Unchanged: no refetch.
    horn.Update();
    CHECK(g_buttonUpdateCount == 3);
    CHECK(g_posCount == 4);

    // While bRhythm, SetupPositionAndScale and a fresh ctor
    // both use the alternate position.
    horn.SetupPositionAndScale();
    CHECK(g_posCount == 5 && g_posId == 8);
    CWidgetButtonHorn hornAlt("horn", pos);
    CHECK(g_posCount == 6 && g_posId == 8);
    CHECK_F(hornAlt.m_fOriginX, 8.0f);
    CHECK(hornAlt.m_HIDMapping == HID_MAPPING_HORN);

    // Flip away (exact strcmp: "lowgameX" and "Lowgame" do
    // not match): refetch the plain horn position once.
    SetScriptName("lowgameX");
    horn.Update();
    CHECK(g_posCount == 7 && g_posId == 7);
    CHECK_F(horn.m_fOriginX, 7.0f);
    horn.Update();
    CHECK(g_posCount == 7);
    SetScriptName("Lowgame");
    horn.Update();
    CHECK(g_posCount == 7); // still not rhythm, no flip
    SetScriptName("lowgame");
    horn.Update();
    CHECK(g_posCount == 8 && g_posId == 8);
    SetScriptName("");
    horn.Update();
    CHECK(g_posCount == 9 && g_posId == 7);

    // Virtual dispatch through the base (no vptr assert):
    // GetName and Update resolve to the Horn overrides, and
    // an unchanged script still runs the base update only.
    CWidget* base = &horn;
    CHECK(std::strcmp(base->GetName(), "BT Horn") == 0);
    int updatesBefore = g_buttonUpdateCount;
    base->Update();
    CHECK(g_buttonUpdateCount == updatesBefore + 1);
    CHECK(g_posCount == 9);

    // Deleting destructor path (real new/delete): the base
    // destructor runs exactly once for the heap object.
    int dtorsBefore = g_widgetDtorCount;
    CWidgetButtonHorn* heap = new CWidgetButtonHorn("horn", pos);
    CHECK(g_posCount == 10 && g_posId == 7);
    delete heap;
    CHECK(g_widgetDtorCount == dtorsBefore + 1);

    if (failures == 0)
        std::printf("test_widget_button_horn: OK\n");
    return failures ? 1 : 0;
}
