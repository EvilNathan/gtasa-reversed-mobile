// Host tests for CWidgetHorseResults (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak; AsciiToGxtChar/GxtCharStrcpy/GxtCharStrcat/
// CMessages::InsertNumberInString (not yet reversed, weak
// inert stubs in collision_stubs.cpp) are strong. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/WidgetHorseResults.h"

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
static int g_drawRect4Count, g_drawRectCount, g_printCount;
static int g_spriteDtorCount;
static uint32 g_ctorFlags;
static HIDMapping g_ctorMapping;
static float g_fontScale, g_wrapx;
static float g_labelWidth = 10.0f;
static uint8 g_orientation, g_fontStyle;
static CRGBA g_panelColours[8][4];
static CRect g_panelRects[8];
static CRGBA g_innerColours[8];
static CRect g_innerRects[8];
static float g_printX[16], g_printY[16], g_printScale[16];
static uint8 g_printOrientation[16];
static char g_printText[16][64];
static uint16 g_textBuffers[8][256];
static int g_textBufferIndex;

static void RecordPrint(float x, float y, uint16* text) {
    if (g_printCount < 16) {
        g_printX[g_printCount] = x;
        g_printY[g_printCount] = y;
        g_printScale[g_printCount] = g_fontScale;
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
WEAK void CFont::SetColor(CRGBA) {}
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
WEAK float FontWidthStub(uint16*, uint8, uint8)
    asm("_ZN5CFont14GetStringWidthEPthh");
WEAK float FontWidthStub(uint16*, uint8, uint8) {
    return g_labelWidth;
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
WEAK void CSprite2d::DrawRect(CRect const& rect,
                              CRGBA const& colour) {
    if (g_drawRectCount < 8) {
        g_innerRects[g_drawRectCount] = rect;
        g_innerColours[g_drawRectCount] = colour;
    }
    g_drawRectCount++;
}
WEAK alignas(16) char RsGlobalStub[64] asm("RsGlobal");

// ---- strong stubs: not yet reversed, weak inert in collision ------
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
void GxtCharStrcpyStub(uint16* dst, uint16 const* src)
    asm("_Z13GxtCharStrcpyPtPKt");
void GxtCharStrcpyStub(uint16* dst, uint16 const* src) {
    int i = 0;
    while (src[i]) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = 0;
}
void GxtCharStrcatStub(uint16* dst, uint16* src)
    asm("_Z13GxtCharStrcatPtS_");
void GxtCharStrcatStub(uint16* dst, uint16* src) {
    int i = 0, j = 0;
    while (dst[i])
        i++;
    while (src[j])
        dst[i++] = src[j++];
    dst[i] = 0;
}
// Stub only: prefixes the number, e.g. "4NTH".
void InsertNumberStub(uint16* src, int32 n0, int32, int32, int32,
                      int32, int32, uint16* dst)
    asm("_ZN9CMessages20InsertNumberInStringEPtiiiiiiS0_");
void InsertNumberStub(uint16* src, int32 n0, int32, int32, int32,
                      int32, int32, uint16* dst) {
    dst[0] = (uint16)('0' + n0);
    GxtCharStrcpyStub(dst + 1, src);
}

int main() {
    int32 const screenWidth = 640;
    std::memcpy(RsGlobalStub + 8, &screenWidth, sizeof(int32));

    CWidgetHorseResults* results = new CWidgetHorseResults(
        "tex", WidgetPosition(0.0f, 0.0f, 1.0f, 1.0f));
    CHECK(g_ctorFlags == 20 &&
          g_ctorMapping == HID_MAPPING_UNKNOWN);
    for (int i = 0; i < 7; i++) {
        CHECK(results->m_DataCell[i].m_szLabel[0] == '\0');
        CHECK(results->m_DataCell[i].m_szText[0] == '\0');
        CHECK(results->m_DataCell[i].m_nIntegerValue0 == 0 &&
              results->m_DataCell[i].m_nIntegerValue1 == 0 &&
              results->m_DataCell[i].m_nColor == 0);
    }
    CHECK(std::strcmp(results->GetName(), "Horse Results") == 0);

    // SetWidgetInfo2: last cell, null strings, bad indices.
    results->SetWidgetInfo2(6, 11, 22, 33,
                            const_cast<char*>("LBL7"),
                            const_cast<char*>("TXT7"));
    CHECK(std::strcmp(results->m_DataCell[6].m_szLabel,
                      "LBL7") == 0);
    CHECK(results->m_DataCell[6].m_nIntegerValue0 == 11 &&
          results->m_DataCell[6].m_nIntegerValue1 == 22 &&
          results->m_DataCell[6].m_nColor == 33);
    results->SetWidgetInfo2(6, 0, 0, 0, nullptr, nullptr);
    CHECK(results->m_DataCell[6].m_szLabel[0] == '\0' &&
          results->m_DataCell[6].m_szText[0] == '\0');
    results->SetWidgetInfo2(7, 99, 99, 99,
                            const_cast<char*>("NOPE"), nullptr);
    results->SetWidgetInfo2(-1, 99, 99, 99,
                            const_cast<char*>("NOPE"), nullptr);
    CHECK(results->m_DataCell[6].m_nIntegerValue0 == 0);

    results->Update();
    CHECK(g_baseUpdateCount == 1 && g_manageAlphaCount == 1);

    // rect height 806 => rowHeight (806 - 6) / 8 = 100.
    results->m_RectScreen = CRect(0.0f, 806.0f, 200.0f, 0.0f);
    char labels[7][8];
    int32 const values[7] = {500, 0, 1, 2, 3, 9, 50};
    for (int i = 0; i < 7; i++) {
        std::sprintf(labels[i], "LBL%d", i);
        results->SetWidgetInfo2(i, values[i], 0, 0, labels[i],
                                const_cast<char*>("IGNORED"));
    }

    // Alpha 0 draws nothing; quirk: one DUMMY cell (count 6
    // of 7) also draws nothing at all.
    results->m_Color = CRGBA(255, 255, 255, 0);
    results->Draw();
    CHECK(g_printCount == 0 && g_drawRect4Count == 0);
    results->m_Color = CRGBA(255, 255, 255, 255);
    results->SetWidgetInfo2(3, 2, 0, 0,
                            const_cast<char*>("DUMMY"), nullptr);
    results->Draw();
    CHECK(g_printCount == 0 && g_drawRect4Count == 0);
    results->SetWidgetInfo2(3, 2, 0, 0, labels[3], nullptr);

    g_printCount = g_renderCount = g_drawRect4Count = 0;
    g_drawRectCount = 0;
    results->Draw();
    CHECK(g_drawRect4Count == 7 && g_drawRectCount == 5);
    CHECK(g_printCount == 12 && g_renderCount == 7);
    CHECK_F(g_wrapx, 640.0f);
    CHECK(g_fontStyle == 2);
    // Panels stack upward; rows 0/6 are 150 tall.
    CHECK_F(g_panelRects[0].bottom, 0.0f);
    CHECK_F(g_panelRects[0].top, 150.0f);
    CHECK_F(g_panelRects[1].bottom, 151.0f);
    CHECK_F(g_panelRects[1].top, 251.0f);
    CHECK_F(g_panelRects[5].bottom, 555.0f);
    CHECK_F(g_panelRects[5].top, 655.0f);
    CHECK_F(g_panelRects[6].bottom, 656.0f);
    CHECK_F(g_panelRects[6].top, 806.0f);
    CHECK(g_panelColours[0][0].a == 128 &&
          g_panelColours[0][2].a == 255);
    // Inner squares: inset 15, colours by m_nIntegerValue0;
    // row 5 value 9 falls back to black at alpha 128.
    CHECK_F(g_innerRects[0].left, 15.0f);
    CHECK_F(g_innerRects[0].top, 236.0f);
    CHECK_F(g_innerRects[0].right, 85.0f);
    CHECK_F(g_innerRects[0].bottom, 166.0f);
    CHECK(g_innerColours[0].r == 42 &&
          g_innerColours[0].g == 96 &&
          g_innerColours[0].b == 228 &&
          g_innerColours[0].a == 255);
    CHECK(g_innerColours[1].r == 209 &&
          g_innerColours[1].g == 116);
    CHECK(g_innerColours[2].r == 222 &&
          g_innerColours[2].g == 185 &&
          g_innerColours[2].b == 103);
    CHECK(g_innerColours[3].r == 133 &&
          g_innerColours[3].g == 65 &&
          g_innerColours[3].b == 190);
    CHECK(g_innerColours[4].r == 0 && g_innerColours[4].g == 0 &&
          g_innerColours[4].b == 0 &&
          g_innerColours[4].a == 128);
    // Row 0: centred title line at 1.5x scale (2.1 * 1.5).
    CHECK(std::strcmp(g_printText[0], "LBL0~g~ DOLLAR500") == 0);
    CHECK_F(g_printX[0], 100.0f);
    CHECK_F(g_printY[0], 65.0f); // centre 75 - 20/2
    CHECK(g_printOrientation[0] == 0);
    CHECK_F(g_printScale[0], 3.15f);
    // Row 1: label right of inner square, ordinal right.
    CHECK(std::strcmp(g_printText[1], "LBL1") == 0);
    CHECK_F(g_printX[1], 91.0f); // 85 + 200 * 0.03
    CHECK_F(g_printY[1], 191.0f);
    CHECK(g_printOrientation[1] == 1);
    CHECK_F(g_printScale[1], 2.1f); // 100 * 0.021
    CHECK(std::strcmp(g_printText[2], "FIRST") == 0);
    CHECK_F(g_printX[2], 194.0f); // 200 - 200 * 0.03
    CHECK(g_printOrientation[2] == 2);
    CHECK(std::strcmp(g_printText[4], "SECOND") == 0);
    CHECK(std::strcmp(g_printText[6], "THIRD") == 0);
    CHECK(std::strcmp(g_printText[8], "4NTH") == 0);
    CHECK(std::strcmp(g_printText[10], "5NTH") == 0);
    // Row 6: centred title line again.
    CHECK(std::strcmp(g_printText[11], "LBL6~g~ DOLLAR50") == 0);
    CHECK_F(g_printY[11], 721.0f); // centre 731 - 10
    CHECK(g_printOrientation[11] == 0);

    // Shrink quirk: every one of the 7 labels over the 125
    // limit halves the shared scale again (stub width is
    // scale-independent, as in the original measurement).
    g_labelWidth = 250.0f;
    g_printCount = 0;
    results->Draw();
    CHECK_F(g_printScale[1], 2.1f / 128.0f);
    g_labelWidth = 10.0f;

    int const spriteDtorBefore = g_spriteDtorCount;
    delete results;
    CHECK(g_spriteDtorCount == spriteDtorBefore + 1);

    if (failures == 0)
        std::printf("test_widget_horse_results: OK\n");
    return failures ? 1 : 0;
}
