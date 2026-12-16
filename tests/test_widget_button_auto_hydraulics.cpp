// Host tests for CWidgetButtonAutoHydraulics (reversed, not
// device-verified). Stubs for symbols already reversed in
// the repo are weak; CRGBA::CRGBA is not reversed yet and
// has a weak inert stub in collision_stubs.cpp, so its
// stubs here are strong. No libc/libm/std::/new/delete/
// vtable/typeinfo stubs, and no vptr assertions.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/WidgetButtonAutoHydraulics.h"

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
static int g_buttonUpdateCount;
static int g_widgetDtorCount;
static uint32 g_ctorButtonFlags, g_ctorWidgetFlags;
static HIDMapping g_ctorMapping;
// IsPlayerOnAMission return sequence (the original calls it
// up to three times per Update, TERAMATI quirk).
static uint8 g_missionSeq[16];
static int g_missionCalls;
static bool g_vehiclePresent;
static int32 g_findPlayerArg;
static bool g_findFlagArg;
alignas(16) static uint8 g_vehicleBuf[0x100];
struct TexCall {
    void* sprite;
    char name[64];
    bool force;
};
static TexCall g_tex[32];
static int g_texCalls;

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
WEAK void CWidget::SetTexture(CSprite2d& sprite, char* name,
                              bool force) {
    if (g_texCalls < 32) {
        g_tex[g_texCalls].sprite = &sprite;
        std::strncpy(g_tex[g_texCalls].name, name, 63);
        g_tex[g_texCalls].name[63] = '\0';
        g_tex[g_texCalls].force = force;
    }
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
    g_ctorMapping = mapping;
}
WEAK void CWidgetButton::Update() { g_buttonUpdateCount++; }
WEAK void CWidgetButton::Draw() {}
WEAK void CWidgetButton::DrawHelpIcon(char const*, float, float,
                                      float, int32) {}
WEAK char const* CWidgetButton::GetName() { return "BTN"; }
WEAK bool CWidgetButton::IsButton() { return true; }
WEAK void CWidgetButton::Pulsate() {}

WEAK uint8 IsPlayerOnAMissionStub()
    asm("_ZN11CTheScripts18IsPlayerOnAMissionEv");
WEAK uint8 IsPlayerOnAMissionStub() {
    uint8 value = g_missionSeq[g_missionCalls < 16
                                   ? g_missionCalls
                                   : 15];
    g_missionCalls++;
    return value;
}
WEAK void* FindPlayerVehicleStub(int32 player, bool flag)
    asm("_Z17FindPlayerVehicleib");
WEAK void* FindPlayerVehicleStub(int32 player, bool flag) {
    g_findPlayerArg = player;
    g_findFlagArg = flag;
    return g_vehiclePresent ? g_vehicleBuf : nullptr;
}

static void SetMissionSeq(uint8 a, uint8 b, uint8 c) {
    g_missionSeq[0] = a;
    g_missionSeq[1] = b;
    g_missionSeq[2] = c;
    g_missionCalls = 0;
}
static void SetModel(int16 model) {
    std::memcpy(g_vehicleBuf + 0x32, &model, sizeof(model));
}
static char const* LastTexName() {
    return g_tex[g_texCalls - 1].name;
}

int main() {
    CHECK(sizeof(CWidgetButtonAutoHydraulics) == 0xC8);

    // Ctor: hardcoded flags/mapping (TERAMATI), member clear.
    WidgetPosition pos(0.5f, 0.6f, 0.1f, 0.2f);
    CWidgetButtonAutoHydraulics widget("menu_up", pos);
    CHECK(g_ctorButtonFlags ==
          (uint32)CWidgetButton::BUTTON_FLAGS_TURNS_RED);
    CHECK(g_ctorWidgetFlags == (1024u | 2048u));
    CHECK(g_ctorMapping == HID_MAPPING_AUTO_HYDRAULICS);
    CHECK(widget.m_HIDMapping == HID_MAPPING_AUTO_HYDRAULICS);
    CHECK(widget.m_bIsPlayerOnAMission == 0);
    CHECK(std::strcmp(widget.GetName(), "Auto Hydraulics") == 0);

    // No vehicle, flag unchanged: two mission calls (compare
    // + store), no reset, no texture work, early return.
    widget.m_fUserData = 5.0f;
    SetMissionSeq(0, 0, 0);
    widget.Update();
    CHECK(g_buttonUpdateCount == 1);
    CHECK(g_missionCalls == 2);
    CHECK(widget.m_fUserData == 5.0f);
    CHECK(widget.m_bIsPlayerOnAMission == 0);
    CHECK(g_texCalls == 0);
    CHECK(g_findPlayerArg == -1 && !g_findFlagArg);

    // Rising edge: three calls, m_fUserData zeroed.
    SetMissionSeq(1, 1, 1);
    widget.Update();
    CHECK(g_missionCalls == 3);
    CHECK(widget.m_fUserData == 0.0f);
    CHECK(widget.m_bIsPlayerOnAMission == 1);

    // Unchanged on-mission: no reset.
    widget.m_fUserData = 5.0f;
    SetMissionSeq(1, 1, 1);
    widget.Update();
    CHECK(g_missionCalls == 2);
    CHECK(widget.m_fUserData == 5.0f);

    // Falling edge: no reset either.
    SetMissionSeq(0, 0, 0);
    widget.Update();
    CHECK(g_missionCalls == 3);
    CHECK(widget.m_fUserData == 5.0f);
    CHECK(widget.m_bIsPlayerOnAMission == 0);

    // Quirk: the calls are not cached. Second call zero
    // suppresses the reset even though first/third are set,
    // and the stored flag is the third call's byte.
    SetMissionSeq(1, 0, 1);
    widget.Update();
    CHECK(g_missionCalls == 3);
    CHECK(widget.m_fUserData == 5.0f);
    CHECK(widget.m_bIsPlayerOnAMission == 1);
    // First call differs, second nonzero resets, third is
    // what gets stored (0 here).
    SetMissionSeq(0, 1, 0);
    widget.Update();
    CHECK(widget.m_fUserData == 0.0f);
    CHECK(widget.m_bIsPlayerOnAMission == 0);

    // Raw Bool8 byte: a value of 2 is stored as 2 and then
    // compares equal (no normalisation to bool).
    widget.m_fUserData = 5.0f;
    SetMissionSeq(2, 2, 2);
    widget.Update();
    CHECK(widget.m_fUserData == 0.0f);
    CHECK(widget.m_bIsPlayerOnAMission == 2);
    widget.m_fUserData = 5.0f;
    SetMissionSeq(2, 2, 2);
    widget.Update();
    CHECK(g_missionCalls == 2);
    CHECK(widget.m_fUserData == 5.0f);
    widget.m_bIsPlayerOnAMission = 0;

    // Vehicle present, ordinary model: texture reset every
    // frame on m_Sprite, force=false; sign sense is
    // positive -> menu_down, zero/negative/NaN -> menu_up.
    g_vehiclePresent = true;
    SetModel(400);
    struct Case {
        float userData;
        char const* normalName;
        char const* specialName;
    };
    Case cases[] = {
        {1.0f, "menu_down", "menu_up"},
        {0.0f, "menu_up", "menu_down"},
        {-1.0f, "menu_up", "menu_down"},
        {NAN, "menu_up", "menu_down"},
    };
    for (Case const& c : cases) {
        widget.m_fUserData = c.userData;
        SetMissionSeq(0, 0, 0);
        int texBefore = g_texCalls;
        widget.Update();
        CHECK(g_texCalls == texBefore + 1);
        CHECK(std::strcmp(LastTexName(), c.normalName) == 0);
        CHECK(g_tex[g_texCalls - 1].sprite == &widget.m_Sprite);
        CHECK(!g_tex[g_texCalls - 1].force);
    }
    // Same value again: still reset (no change check).
    widget.m_fUserData = 1.0f;
    SetMissionSeq(0, 0, 0);
    widget.Update();
    CHECK(std::strcmp(LastTexName(), "menu_down") == 0);

    // Models 531 and 525 invert the sense.
    for (int16 model : {(int16)531, (int16)525}) {
        SetModel(model);
        for (Case const& c : cases) {
            widget.m_fUserData = c.userData;
            SetMissionSeq(0, 0, 0);
            widget.Update();
            CHECK(std::strcmp(LastTexName(), c.specialName) ==
                  0);
        }
    }
    // Neighbouring models do not.
    for (int16 model : {(int16)524, (int16)526, (int16)530,
                        (int16)532, (int16)-1}) {
        SetModel(model);
        widget.m_fUserData = 1.0f;
        SetMissionSeq(0, 0, 0);
        widget.Update();
        CHECK(std::strcmp(LastTexName(), "menu_down") == 0);
    }

    // Virtual dispatch through the base (no vptr assert).
    CWidget* base = &widget;
    CHECK(std::strcmp(base->GetName(), "Auto Hydraulics") == 0);
    int updatesBefore = g_buttonUpdateCount;
    SetModel(400);
    widget.m_fUserData = 0.0f;
    SetMissionSeq(0, 0, 0);
    base->Update();
    CHECK(g_buttonUpdateCount == updatesBefore + 1);
    CHECK(std::strcmp(LastTexName(), "menu_up") == 0);

    // Deleting destructor path (real new/delete): the base
    // destructor runs exactly once for the heap object.
    int dtorsBefore = g_widgetDtorCount;
    CWidgetButtonAutoHydraulics* heap =
        new CWidgetButtonAutoHydraulics("menu_up", pos);
    delete heap;
    CHECK(g_widgetDtorCount == dtorsBefore + 1);

    if (failures == 0)
        std::printf("test_widget_button_auto_hydraulics: OK\n");
    return failures ? 1 : 0;
}
