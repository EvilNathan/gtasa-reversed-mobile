// Host tests for CWidgetRaceResults (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak; AsciiToGxtChar (not yet reversed, weak inert
// stub in collision_stubs.cpp) is strong. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/WidgetRaceResults.h"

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
static uint32 g_ctorFlags;
static HIDMapping g_ctorMapping;
static float g_fontScale, g_wrapx;
static float g_labelWidth = 10.0f, g_valueWidth = 10.0f;
static float g_titleWidth = 10.0f;
static uint8 g_orientation, g_fontStyle;
static CRGBA g_colourHistory[16];
static int g_colourCount;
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
WEAK void CFont::SetFontStyle(uint8 style) { g_fontStyle = style; }
WEAK void CFont::SetOrientation(uint8 orientation) {
    g_orientation = orientation;
}
WEAK void CFont::SetEdge(int8) {}
WEAK void CFont::SetScale(float scale) { g_fontScale = scale; }
WEAK void CFont::SetWrapx(float x) { g_wrapx = x; }
WEAK void CFont::SetColor(CRGBA colour) {
    if (g_colourCount < 16)
        g_colourHistory[g_colourCount] = colour;
    g_colourCount++;
}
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
    if (!text)
        return 0.0f;
    if (text[0] == 'L')
        return g_labelWidth;
    if (text[0] == 'W')
        return g_titleWidth;
    return g_valueWidth;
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

    CWidgetRaceResults* results = new CWidgetRaceResults(
        "tex", WidgetPosition(0.0f, 0.0f, 1.0f, 1.0f));
    CHECK(g_ctorFlags == 4 &&
          g_ctorMapping == HID_MAPPING_UNKNOWN);
    CHECK(std::strcmp(results->m_szTitle, "WTF") == 0);
    for (int i = 0; i < 5; i++) {
        CHECK(results->m_DataCell[i].m_szLabel[0] == '\0');
        CHECK(results->m_DataCell[i].m_szText[0] == '\0');
        CHECK(results->m_DataCell[i].m_nIntegerValue0 == 0 &&
              results->m_DataCell[i].m_nIntegerValue1 == 0 &&
              results->m_DataCell[i].m_nColor == 0);
    }
    CHECK(std::strcmp(results->GetName(), "Race Results") == 0);

    // SetWidgetInfo2: last cell, null strings, bad indices.
    results->SetWidgetInfo2(4, 11, 22, 33,
                            const_cast<char*>("LBL5"),
                            const_cast<char*>("TXT5"));
    CHECK(std::strcmp(results->m_DataCell[4].m_szLabel,
                      "LBL5") == 0);
    CHECK(results->m_DataCell[4].m_nIntegerValue0 == 11 &&
          results->m_DataCell[4].m_nIntegerValue1 == 22 &&
          results->m_DataCell[4].m_nColor == 33);
    results->SetWidgetInfo2(4, 0, 0, 0, nullptr, nullptr);
    CHECK(results->m_DataCell[4].m_szLabel[0] == '\0' &&
          results->m_DataCell[4].m_szText[0] == '\0');
    results->SetWidgetInfo2(5, 99, 99, 99,
                            const_cast<char*>("NOPE"), nullptr);
    results->SetWidgetInfo2(-1, 99, 99, 99,
                            const_cast<char*>("NOPE"), nullptr);
    CHECK(results->m_DataCell[4].m_nIntegerValue0 == 0);

    results->Update();
    CHECK(g_baseUpdateCount == 1 && g_manageAlphaCount == 1);

    // Alpha 0 and no shown cells draw nothing.
    results->m_RectScreen = CRect(0.0f, 652.0f, 200.0f, 0.0f);
    results->m_Color = CRGBA(255, 255, 255, 0);
    results->Draw();
    CHECK(g_printCount == 0 && g_drawRect4Count == 0);
    results->m_Color = CRGBA(255, 255, 255, 255);
    results->Draw();
    CHECK(g_printCount == 0 && g_drawRect4Count == 0);

    // Quirk: shown + DUMMY + shown => count 2, first two
    // cells rendered (DUMMY label printed), third dropped.
    // rowHeight = (652 - 2) / 6.5 = 100.
    results->SetWidgetInfo2(0, 125, 1, 0,
                            const_cast<char*>("LBL1"),
                            const_cast<char*>("IGNORED"));
    results->SetWidgetInfo2(1, 7, 0, 1,
                            const_cast<char*>("DUMMY"),
                            const_cast<char*>("IGNORED"));
    results->SetWidgetInfo2(2, 42, 0, 0,
                            const_cast<char*>("LBL3"),
                            const_cast<char*>("IGNORED"));
    g_printCount = g_renderCount = g_drawRect4Count = 0;
    g_colourCount = 0;
    results->Draw();
    CHECK(g_drawRect4Count == 3); // title + 2 rows
    CHECK_F(g_panelRects[0].bottom, 0.0f);
    CHECK_F(g_panelRects[0].top, 150.0f); // 1.5 rows
    CHECK_F(g_panelRects[1].bottom, 151.0f);
    CHECK_F(g_panelRects[1].top, 251.0f);
    CHECK_F(g_panelRects[2].bottom, 252.0f);
    CHECK_F(g_panelRects[2].top, 352.0f);
    CHECK(g_panelColours[0][0].a == 128 &&
          g_panelColours[0][2].a == 255);
    CHECK_F(g_wrapx, 640.0f);
    CHECK_F(g_fontScale, 2.1f); // 100 * 0.021, no shrink
    CHECK(g_fontStyle == 2);
    CHECK(g_printCount == 5 && g_renderCount == 3);
    // Title first, centred, orientation 0.
    CHECK(std::strcmp(g_printText[0], "WTF") == 0);
    CHECK_F(g_printX[0], 100.0f);
    CHECK_F(g_printY[0], 65.0f); // centre 75 - 20/2
    CHECK(g_printOrientation[0] == 0);
    // Row 0: label left, time value right, blue.
    CHECK(std::strcmp(g_printText[1], "LBL1") == 0);
    CHECK_F(g_printX[1], 6.0f);   // 200 * 0.03
    CHECK_F(g_printY[1], 191.0f); // centre 201 - 10
    CHECK(g_printOrientation[1] == 1);
    CHECK(std::strcmp(g_printText[2], "2:05") == 0);
    CHECK_F(g_printX[2], 194.0f);
    CHECK(g_printOrientation[2] == 2);
    // Row 1: DUMMY label still printed, money value green.
    CHECK(std::strcmp(g_printText[3], "DUMMY") == 0);
    CHECK(std::strcmp(g_printText[4], "$~1~7") == 0);
    // Colours: title white, label white, value blue,
    // label white, value green.
    CHECK(g_colourCount == 5);
    CHECK(g_colourHistory[2].r == 93 &&
          g_colourHistory[2].g == 142 &&
          g_colourHistory[2].b == 190);
    CHECK(g_colourHistory[4].r == 0 &&
          g_colourHistory[4].g == 103 &&
          g_colourHistory[4].b == 0);

    // Plain blue value (no time flag, no money colour).
    results->SetWidgetInfo2(0, 42, 0, 2,
                            const_cast<char*>("LBL1"), nullptr);
    results->SetWidgetInfo2(1, 0, 0, 0, nullptr, nullptr);
    results->SetWidgetInfo2(2, 0, 0, 0, nullptr, nullptr);
    g_printCount = g_colourCount = 0;
    results->Draw(); // count 1
    CHECK(std::strcmp(g_printText[2], "42") == 0);
    CHECK(g_colourHistory[2].b == 190);

    // Shrink: label 250 over limit 125 halves, value 100
    // over limit 50 halves again.
    g_labelWidth = 250.0f;
    g_valueWidth = 100.0f;
    results->Draw();
    // rowHeight = (652 - 1) / 6.5, scale *0.021 then /4.
    CHECK_F(g_fontScale, (651.0f / 6.5f) * 0.021f * 0.25f);
    g_labelWidth = g_valueWidth = 10.0f;

    // RenderTitleText: centred, truncating alpha, shrink.
    g_printCount = g_renderCount = g_colourCount = 0;
    results->RenderTitleText(CRect(0.0f, 100.0f, 200.0f, 0.0f),
                             0.5f);
    CHECK_F(g_fontScale, 3.25f); // 100 * 0.0325
    CHECK(g_fontStyle == 0 && g_orientation == 0);
    CHECK(g_colourHistory[0].a == 127); // trunc(0.5 * 255)
    CHECK_F(g_printX[0], 100.0f);
    CHECK_F(g_printY[0], 40.0f);
    CHECK(g_renderCount == 1);
    g_titleWidth = 350.0f; // limit 200 * 0.875 = 175
    results->RenderTitleText(CRect(0.0f, 100.0f, 200.0f, 0.0f),
                             1.0f);
    CHECK_F(g_fontScale, 1.625f);
    g_titleWidth = 10.0f;

    int const spriteDtorBefore = g_spriteDtorCount;
    delete results;
    CHECK(g_spriteDtorCount == spriteDtorBefore + 1);

    if (failures == 0)
        std::printf("test_widget_race_results: OK\n");
    return failures ? 1 : 0;
}
