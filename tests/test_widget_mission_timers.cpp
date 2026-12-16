// Host tests for CWidgetMissionTimers (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak; RsGlobal (not yet reversed, weak-inert stub in
// collision_stubs.cpp) is strong. No libc/libm/std::/new/delete/
// vtable/typeinfo stubs for this class.

#undef NDEBUG
#include "../source/game/HUD/WidgetMissionTimers.h"
#include "../source/game/HUD/OnscreenTimer.h"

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
static uint32 g_ctorFlags;
static int32 g_ctorMapping;
static int g_baseUpdateCount, g_manageAlphaCount;
static int g_setEnabledCount;
static bool g_lastEnabled;
static int g_posId;
static int g_fontSetup[32];
static int g_fontSetupCount;
static float g_scales[8];
static int g_scaleCount;
static CRGBA g_colors[8];
static int g_colorCount;
static float g_wrapx;
static float g_stringWidth = 10.0f;
static int g_textGetCount;
static char g_lastTextKey[32];
static uint16 g_gxt[64];
static int g_printCount;
static float g_printX[8], g_printY[8];
static uint16 g_printFirst[8];
static int g_drawRectCount;
static CRect g_drawRect;
static CRGBA g_drawRectColors[4];
static int g_barCount;
static float g_barX, g_barY, g_barPct;
static int g_barW, g_barH, g_barBorder;
static CRGBA g_barColour1, g_barColour2;

static void NoteSetup(int code) {
    if (g_fontSetupCount < 32)
        g_fontSetup[g_fontSetupCount++] = code;
}
static void ResetLog() {
    g_baseUpdateCount = g_manageAlphaCount = 0;
    g_setEnabledCount = 0;
    g_fontSetupCount = g_scaleCount = g_colorCount = 0;
    g_textGetCount = 0;
    g_printCount = 0;
    g_drawRectCount = 0;
    g_barCount = 0;
}

// ---- weak stubs: already reversed ---------------------------------
WEAK CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}

WEAK CSprite2d::CSprite2d() : m_pTexture(nullptr) {}
WEAK CSprite2d::~CSprite2d() {}

WEAK CWidget* CTouchInterface::m_pWidgets[190];

WEAK CWidget::CWidget(char const*, WidgetPosition const& pos,
                      uint32 flags, HIDMapping mapping)
    : m_HIDMapping(mapping),
      m_fOriginX(pos.m_fOriginX),
      m_fOriginY(pos.m_fOriginY),
      m_fScaleX(pos.m_fScaleX),
      m_fScaleY(pos.m_fScaleY),
      m_fFadeRate(768.0f),
      m_fExtraPaddingScale(1.0f),
      m_fTapHoldTime(0.0f),
      m_bTaphold(true),
      m_Color(255, 255, 255, 0),
      m_bEnabled(false),
      m_bCachedEnabled(false),
      m_fTapHistory{},
      m_nTouchIndex(0),
      m_nFrameCount(0),
      m_nFlags(flags),
      m_fUserData(0.0f),
      m_pHoldEffect(nullptr),
      m_fHoldEffectPeriod(1.2f) {
    g_ctorFlags = flags;
    g_ctorMapping = mapping;
}
WEAK CWidget::~CWidget() {}
WEAK void CWidget::Update() { g_baseUpdateCount++; }
WEAK void CWidget::ManageAlpha() { g_manageAlphaCount++; }
WEAK void CWidget::SetEnabled(bool enabled) {
    g_setEnabledCount++;
    g_lastEnabled = enabled;
    m_bEnabled = enabled;
}
WEAK bool CWidget::GetEnabled() { return m_bEnabled; }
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
WEAK void CWidget::SetWidgetInfo2(int32, int32, int32, int32, char*,
                                  char*) {}
WEAK void CWidget::Visualize() {}

WEAK void CFont::SetBackground(uint8, uint8) { NoteSetup(1); }
WEAK void CFont::SetProportional(uint8) { NoteSetup(2); }
WEAK void CFont::SetFontStyle(uint8 s) { NoteSetup(10 + s); }
WEAK void CFont::SetOrientation(uint8 o) { NoteSetup(20 + o); }
WEAK void CFont::SetEdge(int8) { NoteSetup(3); }
WEAK void CFont::SetWrapx(float x) { g_wrapx = x; }
WEAK void CFont::SetScale(float scale) {
    if (g_scaleCount < 8)
        g_scales[g_scaleCount++] = scale;
}
WEAK void CFont::SetColor(CRGBA colour) {
    if (g_colorCount < 8)
        g_colors[g_colorCount++] = colour;
}
WEAK void CFont::SetDropColor(CRGBA) { NoteSetup(5); }
WEAK void CFont::PrintString(float x, float y, uint16* text) {
    if (g_printCount < 8) {
        g_printX[g_printCount] = x;
        g_printY[g_printCount] = y;
        g_printFirst[g_printCount] = text[0];
    }
    g_printCount++;
}

// ---- weak stubs: asm-labelled externals, already reversed ---------
WEAK void FontSetRightJustifyWrapStub(float)
    asm("_ZN5CFont19SetRightJustifyWrapEf");
WEAK void FontSetRightJustifyWrapStub(float) { NoteSetup(4); }
WEAK float FontGetStringWidthStub(uint16*, uint8, uint8)
    asm("_ZN5CFont14GetStringWidthEPthh");
WEAK float FontGetStringWidthStub(uint16*, uint8 whole, uint8) {
    CHECK(whole == 1);
    return g_stringWidth;
}
WEAK float FontGetHeightStub(bool) asm("_ZN5CFont9GetHeightEb");
WEAK float FontGetHeightStub(bool) { return 10.0f; }
WEAK void DrawRect4Stub(CRect const&, CRGBA const&, CRGBA const&,
                        CRGBA const&, CRGBA const&)
    asm("_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBAS5_S5_S5_");
WEAK void DrawRect4Stub(CRect const& rect, CRGBA const& c1,
                        CRGBA const& c2, CRGBA const& c3,
                        CRGBA const& c4) {
    g_drawRectCount++;
    g_drawRect = rect;
    g_drawRectColors[0] = c1;
    g_drawRectColors[1] = c2;
    g_drawRectColors[2] = c3;
    g_drawRectColors[3] = c4;
}
WEAK void DrawBarChartStub(float, float, uint16, uint8, float, int8,
                           uint8, uint8, CRGBA, CRGBA)
    asm("_ZN9CSprite2d12DrawBarChartEffthfahh5CRGBAS0_");
WEAK void DrawBarChartStub(float x, float y, uint16 width,
                           uint8 height, float pct, int8 add,
                           uint8 drawPct, uint8 border,
                           CRGBA c1, CRGBA c2) {
    CHECK(add == 0 && drawPct == 0);
    g_barCount++;
    g_barX = x;
    g_barY = y;
    g_barW = width;
    g_barH = height;
    g_barPct = pct;
    g_barBorder = border;
    g_barColour1 = c1;
    g_barColour2 = c2;
}
WEAK void GetWidgetPositionStub(int32, float&, float&, float&,
                                float&)
    asm("_ZN15CTouchInterface17GetWidgetPositionENS_"
        "17WidgetPositionIDsERfS1_S1_S1_");
WEAK void GetWidgetPositionStub(int32 id, float& a, float& b,
                                float& c, float& d) {
    g_posId = id;
    a = 1.0f;
    b = 2.0f;
    c = 3.0f;
    d = 4.0f;
}
WEAK char g_theText[16] asm("TheText");
WEAK uint16* TextGetStub(void*, char const*)
    asm("_ZN5CText3GetEPKc");
WEAK uint16* TextGetStub(void*, char const* key) {
    g_textGetCount++;
    std::strncpy(g_lastTextKey, key, sizeof(g_lastTextKey) - 1);
    int i = 0;
    while (key[i] && i < 63) {
        g_gxt[i] = (uint8)key[i];
        i++;
    }
    g_gxt[i] = 0;
    return g_gxt;
}
WEAK void GxtCharStrcpyStub(uint16*, uint16 const*)
    asm("_Z13GxtCharStrcpyPtPKt");
WEAK void GxtCharStrcpyStub(uint16* dst, uint16 const* src) {
    int i = 0;
    while (src[i]) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = 0;
}
WEAK void AsciiToGxtCharStub(char const*, uint16*)
    asm("_Z14AsciiToGxtCharPKcPt");
WEAK void AsciiToGxtCharStub(char const* src, uint16* dst) {
    int i = 0;
    while (src[i]) {
        dst[i] = (uint8)src[i];
        i++;
    }
    dst[i] = 0;
}
WEAK char g_hudColour[16] asm("HudColour");
WEAK CRGBA HudColoursGetRGBAStub(void*, uint8)
    asm("_ZN11CHudColours7GetRGBAEh");
WEAK CRGBA HudColoursGetRGBAStub(void*, uint8 index) {
    return CRGBA(index, (uint8)(index + 1), (uint8)(index + 2), 200);
}
WEAK uint8 g_vitalStats asm("_ZN4CHud18bDrawingVitalStatsE");
WEAK void* g_activeScripts asm("_ZN11CTheScripts14pActiveScriptsE");
WEAK COnscreenTimer g_onscnTimer
    asm("_ZN12CUserDisplay10OnscnTimerE");

// ---- strong stub: not yet reversed (weak-inert in collision) ------
struct RsGlobalType {
    uint8 pad00[8];
    int32 maximumWidth;
};
RsGlobalType g_rsGlobal asm("RsGlobal");

static void ClearTimer() {
    std::memset(&g_onscnTimer, 0, sizeof(g_onscnTimer));
}

int main() {
    WidgetPosition pos(0.0f, 0.0f, 1.0f, 1.0f);
    g_rsGlobal.maximumWidth = 1920;
    CWidgetMissionTimers w(nullptr, pos);
    CWidgetMissionTimers gang(nullptr, pos);

    // Ctor: flags 4, mapping unknown; size is base-only.
    CHECK(g_ctorFlags == 4);
    CHECK(g_ctorMapping == HID_MAPPING_UNKNOWN);
    CHECK(sizeof(CWidgetMissionTimers) == 0xA8);
    CHECK(std::strcmp(w.GetName(), "Timers") == 0);

    // Update: swapped position store (quirk), base + alpha.
    w.m_RectScreen = CRect(100.0f, 200.0f, 300.0f, 100.0f);
    ResetLog();
    w.Update();
    CHECK(g_posId == 124);
    CHECK_F(w.m_fOriginX, 2.0f);
    CHECK_F(w.m_fOriginY, 1.0f);
    CHECK_F(w.m_fScaleX, 4.0f);
    CHECK_F(w.m_fScaleY, 3.0f);
    CHECK(g_baseUpdateCount == 1 && g_manageAlphaCount == 1);
    CHECK(g_setEnabledCount == 0);

    // Vital stats drawn -> disabled.
    g_vitalStats = 1;
    w.m_bEnabled = true;
    ResetLog();
    w.Update();
    CHECK(g_setEnabledCount == 1 && !g_lastEnabled && !w.m_bEnabled);
    g_vitalStats = 0;

    // Gang widget enabled and overlapping right edge -> disabled;
    // not overlapping (left == right) -> untouched.
    gang.m_bEnabled = true;
    gang.m_RectScreen = CRect(250.0f, 0.0f, 400.0f, 0.0f);
    CTouchInterface::m_pWidgets[105] = &gang;
    w.m_bEnabled = true;
    ResetLog();
    w.Update();
    CHECK(g_setEnabledCount == 1 && !w.m_bEnabled);
    gang.m_RectScreen.left = 300.0f;
    w.m_bEnabled = true;
    ResetLog();
    w.Update();
    CHECK(g_setEnabledCount == 0 && w.m_bEnabled);
    CTouchInterface::m_pWidgets[105] = nullptr;

    // Gym script: origin pair overwritten with scale pair + 10,
    // then swapped store (quirk).
    static char script[64];
    std::memset(script, 0, sizeof(script));
    std::strcpy(script + 0x10, "GymBike");
    g_activeScripts = script;
    w.Update();
    CHECK_F(w.m_fOriginX, 14.0f); // d + 10
    CHECK_F(w.m_fOriginY, 13.0f); // c + 10
    CHECK_F(w.m_fScaleX, 4.0f);
    CHECK_F(w.m_fScaleY, 3.0f);
    std::strcpy(script + 0x10, "other");
    w.Update();
    CHECK_F(w.m_fOriginX, 2.0f);
    g_activeScripts = nullptr;

    // Draw alpha 0: no-op.
    ClearTimer();
    w.m_Color.a = 0;
    ResetLog();
    w.Draw();
    CHECK(g_drawRectCount == 0 && g_fontSetupCount == 0 &&
          g_printCount == 0);

    // Draw no rows: font setup + first scale still happen (quirk).
    w.m_Color.a = 255;
    ResetLog();
    w.Draw();
    CHECK(g_drawRectCount == 0 && g_printCount == 0);
    CHECK(g_scaleCount == 1);
    // rowHeight (100-2)/3 = 32.667, scale *0.0325.
    CHECK_F(g_scales[0], 32.6667f * 0.0325f);
    CHECK_F(g_wrapx, 1920.0f);
    const int wantSetup[] = {1, 2, 12, 4, 3};
    CHECK(g_fontSetupCount == 5);
    for (int i = 0; i < 5 && i < g_fontSetupCount; i++)
        CHECK(g_fontSetup[i] == wantSetup[i]);

    // Clock row + bar counter row.
    ClearTimer();
    g_onscnTimer.TimerEntry[0].Clock = true;
    std::strcpy(g_onscnTimer.TimerEntry[0].ClockTextKey, "CLK");
    std::strcpy(g_onscnTimer.TimerEntry[0].ClockString, "1:23");
    g_onscnTimer.CounterEntry[0].Counter = 1;
    std::strcpy(g_onscnTimer.CounterEntry[0].CounterTextKey, "CNT");
    g_onscnTimer.CounterEntry[0].CounterDisplayMethod = 1;
    std::strcpy(g_onscnTimer.CounterEntry[0].CounterString, "42");
    g_onscnTimer.CounterEntry[0].iColour_id = 7;
    ResetLog();
    w.Draw();
    CHECK(g_drawRectCount == 2);
    CHECK(g_printCount == 3); // clock label+value, counter label
    CHECK(g_printFirst[0] == 'C' && g_printFirst[1] == '1');
    CHECK(g_printFirst[2] == 'C');
    // Row 1 backdrop: left 100, top 100+32.667, right 300,
    // bottom 100; alphas 128/128/255/255 at full alpha.
    CHECK_F(g_drawRect.left, 100.0f);
    CHECK_F(g_drawRect.right, 300.0f);
    CHECK(g_drawRectColors[0].a == 128 &&
          g_drawRectColors[2].a == 255);
    // Label x = left + width*0.03 = 106; value x = 294.
    CHECK_F(g_printX[0], 106.0f);
    CHECK_F(g_printX[1], 294.0f);
    // Bar: width 200*0.39=78, x=(int)(300-3-78)=219,
    // y=(int)(32.667*0.225 + 133.667)=141, h=(int)(32.667*.575)=18
    CHECK(g_barCount == 1);
    CHECK_F(g_barX, 219.0f);
    CHECK_F(g_barY, 141.0f);
    CHECK(g_barW == 78 && g_barH == 18 && g_barBorder == 1);
    CHECK_F(g_barPct, 42.0f);
    CHECK(g_barColour1.r == 7 && g_barColour1.a == 200);
    CHECK(g_barColour2.a == 0);
    // Counter label colour from HudColour, alpha scaled by 1.
    CHECK(g_colors[2].r == 7 && g_colors[2].a == 200);
    // Right value colour is fixed 93/142/190.
    CHECK(g_colors[0].r == 255); // clock label white
    bool sawValueColour = false;
    for (int i = 0; i < g_colorCount; i++)
        if (g_colors[i].r == 93 && g_colors[i].g == 142 &&
            g_colors[i].b == 190)
            sawValueColour = true;
    CHECK(sawValueColour);

    // GYM1_72 counter: 40 -> GYM1_8 right string; 45 -> no case,
    // bar-chart path with value 0 (quirk).
    ClearTimer();
    g_onscnTimer.CounterEntry[1].Counter = 1;
    std::strcpy(g_onscnTimer.CounterEntry[1].CounterTextKey,
                "GYM1_72");
    g_onscnTimer.CounterEntry[1].CounterDisplayMethod = 0;
    std::strcpy(g_onscnTimer.CounterEntry[1].CounterString, "40");
    ResetLog();
    w.Draw();
    CHECK(std::strcmp(g_lastTextKey, "GYM1_8") == 0);
    CHECK(g_printCount == 2 && g_barCount == 0);
    std::strcpy(g_onscnTimer.CounterEntry[1].CounterString, "45");
    ResetLog();
    w.Draw();
    CHECK(g_printCount == 1 && g_barCount == 1);
    CHECK_F(g_barPct, 0.0f);

    // Plain counter string row + shrink-to-fit (label limit
    // 200*0.55=110; width 220 halves the scale).
    ClearTimer();
    g_onscnTimer.CounterEntry[2].Counter = 1;
    std::strcpy(g_onscnTimer.CounterEntry[2].CounterTextKey, "KEY");
    g_onscnTimer.CounterEntry[2].CounterDisplayMethod = 2;
    std::strcpy(g_onscnTimer.CounterEntry[2].CounterString, "99");
    g_stringWidth = 220.0f;
    ResetLog();
    w.Draw();
    CHECK(g_printCount == 2);
    CHECK(g_printFirst[1] == '9');
    CHECK(g_scaleCount >= 2);
    CHECK_F(g_scales[1], g_scales[0] * 0.5f);
    g_stringWidth = 10.0f;

    if (failures == 0)
        std::printf("test_widget_mission_timers OK\n");
    return failures ? 1 : 0;
}
