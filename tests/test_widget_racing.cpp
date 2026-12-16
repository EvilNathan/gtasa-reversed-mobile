// Host tests for CWidgetRacing (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak; AsciiToGxtChar (not yet reversed, weak inert
// stub in collision_stubs.cpp) is strong. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/WidgetRacing.h"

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
static int g_baseUpdateCount, g_manageAlphaCount, g_renderCount;
static int g_drawRect4Count, g_printCount, g_spriteDtorCount;
static int g_setEnabledCount;
static bool g_lastEnabled;
static uint32 g_ctorFlags;
static HIDMapping g_ctorMapping;
static float g_fontScale, g_wrapx;
static float g_labelWidth = 10.0f, g_valueWidth = 10.0f;
static uint8 g_orientation;
static CRGBA g_lastFontColour{0, 0, 0, 0};
static CRGBA g_panelColours[8][4];
static CRect g_panelRects[8];
static float g_printX[16], g_printY[16];
static uint8 g_printOrientation[16];
static char g_printText[16][64];
static uint16 g_textBuffers[8][256];
static int g_textBufferIndex;

static void RecordPrint(float x, float y, uint16* text) {
    if (g_printCount < 16) {
        g_printX[g_printCount] = x;
        g_printY[g_printCount] = y;
        g_printOrientation[g_printCount] = g_orientation;
        int i = 0;
        if (text) {
            while (text[i] && i < 63) {
                g_printText[g_printCount][i] = (char)text[i];
                i++;
            }
        }
        g_printText[g_printCount][i] = '\0';
    }
    g_printCount++;
}

// ---- weak stubs: already reversed ---------------------------------
WEAK CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
WEAK CSprite2d::CSprite2d() : m_pTexture(nullptr) {}
WEAK CSprite2d::~CSprite2d() { g_spriteDtorCount++; }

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
    g_ctorFlags = flags;
    g_ctorMapping = mapping;
}
WEAK CWidget::~CWidget() {}
WEAK void CWidget::ManageAlpha() { g_manageAlphaCount++; }
WEAK void CWidget::SetEnabled(bool enabled) {
    g_setEnabledCount++;
    g_lastEnabled = enabled;
    m_bEnabled = enabled;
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
WEAK void CWidget::Update() { g_baseUpdateCount++; }
WEAK void CWidget::Visualize() {}

WEAK void CFont::SetBackground(uint8, uint8) {}
WEAK void CFont::SetProportional(uint8) {}
WEAK void CFont::SetFontStyle(uint8) {}
WEAK void CFont::SetOrientation(uint8 orientation) {
    g_orientation = orientation;
}
WEAK void CFont::SetEdge(int8) {}
WEAK void CFont::SetScale(float scale) { g_fontScale = scale; }
WEAK void CFont::SetWrapx(float x) { g_wrapx = x; }
WEAK void CFont::SetColor(CRGBA colour) { g_lastFontColour = colour; }
WEAK void CFont::SetDropColor(CRGBA) {}
WEAK void CFont::PrintString(float x, float y, uint16* text) {
    RecordPrint(x, y, text);
}

// ---- weak stubs: external asm-labelled, already reversed ----------
WEAK void RenderFontBufferStub()
    asm("_ZN5CFont16RenderFontBufferEv");
WEAK void RenderFontBufferStub() { g_renderCount++; }
WEAK float FontHeightStub(bool) asm("_ZN5CFont9GetHeightEb");
WEAK float FontHeightStub(bool) { return 20.0f; }
WEAK float FontWidthStub(uint16* text, uint8, uint8)
    asm("_ZN5CFont14GetStringWidthEPthh");
WEAK float FontWidthStub(uint16* text, uint8, uint8) {
    // Label keys start with 'R' (RAC_*); values do not.
    return (text && text[0] == 'R') ? g_labelWidth : g_valueWidth;
}
WEAK void FontWrapStub(float) asm("_ZN5CFont19SetRightJustifyWrapEf");
WEAK void FontWrapStub(float) {}
WEAK char TheTextStub asm("TheText");
WEAK uint16* TextGetStub(void*, char const* key)
    asm("_ZN5CText3GetEPKc");
WEAK uint16* TextGetStub(void*, char const* key) {
    uint16* buffer = g_textBuffers[g_textBufferIndex++ & 7];
    int i = 0;
    while (key[i]) {
        buffer[i] = (uint8)key[i];
        i++;
    }
    buffer[i] = 0;
    return buffer;
}
WEAK void DrawRect4Stub(CRect const&, CRGBA const&, CRGBA const&,
                        CRGBA const&, CRGBA const&)
    asm("_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBAS5_S5_S5_");
WEAK void DrawRect4Stub(CRect const& rect, CRGBA const& c1,
                        CRGBA const& c2, CRGBA const& c3,
                        CRGBA const& c4) {
    if (g_drawRect4Count < 8) {
        g_panelRects[g_drawRect4Count] = rect;
        g_panelColours[g_drawRect4Count][0] = c1;
        g_panelColours[g_drawRect4Count][1] = c2;
        g_panelColours[g_drawRect4Count][2] = c3;
        g_panelColours[g_drawRect4Count][3] = c4;
    }
    g_drawRect4Count++;
}
WEAK uint8 bDrawingVitalStatsStub
    asm("_ZN4CHud18bDrawingVitalStatsE");
WEAK alignas(16) char RsGlobalStub[64] asm("RsGlobal");

// ---- strong stub: not yet reversed, weak inert in collision -------
void AsciiToGxtCharStub(char const* ascii, uint16* gxt)
    asm("_Z14AsciiToGxtCharPKcPt");
void AsciiToGxtCharStub(char const* ascii, uint16* gxt) {
    int i = 0;
    while (ascii[i]) {
        gxt[i] = (uint8)ascii[i];
        i++;
    }
    gxt[i] = 0;
}

int main() {
    int32 const screenWidth = 640;
    std::memcpy(RsGlobalStub + 8, &screenWidth, sizeof(int32));

    CWidgetRacing* racing = new CWidgetRacing(
        "tex", WidgetPosition(0.0f, 0.0f, 1.0f, 1.0f));
    CHECK(g_ctorFlags == 0 &&
          g_ctorMapping == HID_MAPPING_UNKNOWN);
    CHECK(racing->m_nPlace == 0 && racing->m_nOpponents == 0 &&
          racing->m_nCurrentLap == 0 && racing->m_nMaxLaps == 0 &&
          racing->m_nTimeInSeconds == 0);
    CHECK(std::strcmp(racing->GetName(), "Race") == 0);

    // SetWidgetValue2/3: truncating float->int.
    racing->SetWidgetValue2(2.9f, 5.9f);
    CHECK(racing->m_nCurrentLap == 2 && racing->m_nMaxLaps == 5);
    racing->SetWidgetValue3(3.7f, 8.2f, 125.9f);
    CHECK(racing->m_nPlace == 3 && racing->m_nOpponents == 8 &&
          racing->m_nTimeInSeconds == 125);
    racing->SetWidgetValue3(-1.9f, -2.9f, -61.9f);
    CHECK(racing->m_nPlace == -1 && racing->m_nOpponents == -2 &&
          racing->m_nTimeInSeconds == -61);
    racing->SetWidgetValue3(3.0f, 8.0f, 125.0f);

    // Update: vital stats disables, then base + ManageAlpha.
    bDrawingVitalStatsStub = 1;
    racing->Update();
    CHECK(g_setEnabledCount == 1 && !g_lastEnabled);
    CHECK(g_baseUpdateCount == 1 && g_manageAlphaCount == 1);
    bDrawingVitalStatsStub = 0;
    racing->Update();
    CHECK(g_setEnabledCount == 1); // never re-enabled here
    CHECK(g_baseUpdateCount == 2 && g_manageAlphaCount == 2);

    // Draw with laps: 3 rows upward from bottom.
    // rowHeight = (302 - 2) / 3 = 100, step 101.
    racing->m_RectScreen = CRect(0.0f, 302.0f, 200.0f, 0.0f);
    g_printCount = g_renderCount = g_drawRect4Count = 0;
    racing->Draw();
    CHECK(g_drawRect4Count == 3);
    CHECK_F(g_panelRects[0].bottom, 0.0f);
    CHECK_F(g_panelRects[0].top, 100.0f);
    CHECK_F(g_panelRects[1].bottom, 101.0f);
    CHECK_F(g_panelRects[1].top, 201.0f);
    CHECK_F(g_panelRects[2].bottom, 202.0f);
    CHECK_F(g_panelRects[2].top, 302.0f);
    // Gradient: top alpha 128, bottom alpha 255 at full alpha.
    CHECK(g_panelColours[0][0].a == 128 &&
          g_panelColours[0][2].a == 255);
    CHECK(g_lastFontColour.a == 255);
    CHECK_F(g_wrapx, 640.0f);
    CHECK_F(g_fontScale, 3.25f); // 100 * 0.0325, no shrink
    CHECK(g_printCount == 6 && g_renderCount == 3);
    CHECK(std::strcmp(g_printText[0], "RAC_PTN") == 0);
    CHECK_F(g_printX[0], 6.0f);  // 200 * 0.03
    CHECK_F(g_printY[0], 40.0f); // centre 50 - 20/2
    CHECK(g_printOrientation[0] == 1);
    CHECK(std::strcmp(g_printText[1], "~f~3~w~/8") == 0);
    CHECK_F(g_printX[1], 194.0f);
    CHECK_F(g_printY[1], 40.0f);
    CHECK(g_printOrientation[1] == 2);
    CHECK(std::strcmp(g_printText[2], "RAC_LAP") == 0);
    CHECK(std::strcmp(g_printText[3], "~f~2~w~/5") == 0);
    CHECK_F(g_printY[3], 141.0f); // centre 151 - 10
    CHECK(std::strcmp(g_printText[4], "RAC_TIM") == 0);
    CHECK(std::strcmp(g_printText[5], "2:05") == 0);
    CHECK_F(g_printY[5], 242.0f); // centre 252 - 10

    // No max laps: 2 rows (place, time), row height still /3.
    racing->SetWidgetValue2(0.0f, 0.0f);
    g_printCount = g_renderCount = g_drawRect4Count = 0;
    racing->Draw();
    CHECK(g_drawRect4Count == 2 && g_printCount == 4);
    CHECK(std::strcmp(g_printText[0], "RAC_PTN") == 0);
    CHECK(std::strcmp(g_printText[2], "RAC_TIM") == 0);
    CHECK(std::strcmp(g_printText[3], "2:05") == 0);
    CHECK_F(g_panelRects[1].top, 201.0f);

    // Label shrink: width 245 over limit 122.5 halves the
    // scale per label; all 3 labels measured even with only
    // 2 rows drawn (quirk): 3.25 / 8 = 0.40625.
    g_labelWidth = 245.0f;
    racing->Draw();
    CHECK_F(g_fontScale, 0.40625f);
    g_labelWidth = 10.0f;

    // Alpha 0 draws nothing; half alpha truncates gradient.
    racing->m_Color = CRGBA(255, 255, 255, 0);
    g_printCount = g_drawRect4Count = 0;
    racing->Draw();
    CHECK(g_printCount == 0 && g_drawRect4Count == 0);
    racing->m_Color = CRGBA(255, 255, 255, 128);
    g_drawRect4Count = 0;
    racing->Draw();
    CHECK(g_panelColours[0][0].a == 64); // trunc(128/255*128)
    racing->m_Color = CRGBA(255, 255, 255, 255);

    // RenderRowText direct: value width 110 over limit 55
    // halves the scale; orientation left 2; one render.
    g_valueWidth = 110.0f;
    g_printCount = g_renderCount = 0;
    racing->RenderRowText("RAC_PTN",
                          CRect(0.0f, 100.0f, 200.0f, 0.0f),
                          "~f~1~w~/2", 2.0f);
    CHECK_F(g_fontScale, 1.0f);
    CHECK(g_orientation == 2);
    CHECK(g_printCount == 2 && g_renderCount == 1);
    CHECK_F(g_printX[0], 6.0f);
    CHECK_F(g_printX[1], 194.0f);
    CHECK_F(g_printY[0], 40.0f);
    g_valueWidth = 10.0f;

    int const dtorsBefore = g_spriteDtorCount;
    delete racing; // deleting destructor (D0)
    CHECK(g_spriteDtorCount > dtorsBefore);

    if (failures == 0)
        std::printf("test_widget_racing: all checks passed\n");
    return failures ? 1 : 0;
}
