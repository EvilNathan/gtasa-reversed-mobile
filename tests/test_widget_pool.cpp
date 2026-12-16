// Host tests for CWidgetPool (reversed, not
// device-verified). Stubs for symbols already reversed in
// the repo are weak. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/WidgetPool.h"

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
static float g_fontScale, g_wrapx, g_centreSize;
static float g_labelWidth = 10.0f, g_textWidth = 10.0f;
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
WEAK void CFont::SetCentreSize(float size) { g_centreSize = size; }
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
    return text[0] == 'L' ? g_labelWidth : g_textWidth;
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

int main() {
    int32 const screenWidth = 640;
    std::memcpy(RsGlobalStub + 8, &screenWidth, sizeof(int32));

    CWidgetPool* pool = new CWidgetPool(
        "tex", WidgetPosition(0.0f, 0.0f, 1.0f, 1.0f));
    CHECK(g_ctorFlags == 4 &&
          g_ctorMapping == HID_MAPPING_UNKNOWN);
    for (int i = 0; i < 2; i++) {
        CHECK(pool->m_DataCell[i].m_szLabel[0] == '\0');
        CHECK(pool->m_DataCell[i].m_szText[0] == '\0');
        CHECK(pool->m_DataCell[i].m_nIntegerValue0 == 0 &&
              pool->m_DataCell[i].m_nIntegerValue1 == 0 &&
              pool->m_DataCell[i].m_nColor == 0);
    }
    CHECK(std::strcmp(pool->GetName(), "Pool") == 0);

    // SetWidgetInfo2: quirk, the integer values are ignored
    // and always stored as 0; null strings become "";
    // out-of-range indices (incl. negative) are ignored.
    pool->SetWidgetInfo2(1, 11, 22, 33, const_cast<char*>("LBL2"),
                         const_cast<char*>("TXT2"));
    CHECK(std::strcmp(pool->m_DataCell[1].m_szLabel, "LBL2") == 0);
    CHECK(std::strcmp(pool->m_DataCell[1].m_szText, "TXT2") == 0);
    CHECK(pool->m_DataCell[1].m_nIntegerValue0 == 0 &&
          pool->m_DataCell[1].m_nIntegerValue1 == 0 &&
          pool->m_DataCell[1].m_nColor == 0);
    pool->SetWidgetInfo2(1, 0, 0, 0, nullptr, nullptr);
    CHECK(pool->m_DataCell[1].m_szLabel[0] == '\0' &&
          pool->m_DataCell[1].m_szText[0] == '\0');
    pool->SetWidgetInfo2(2, 99, 99, 99, const_cast<char*>("NOPE"),
                         nullptr);
    pool->SetWidgetInfo2(-1, 99, 99, 99, const_cast<char*>("NOPE"),
                         nullptr);
    CHECK(pool->m_DataCell[0].m_szLabel[0] == '\0' &&
          pool->m_DataCell[1].m_szLabel[0] == '\0');

    pool->Update();
    CHECK(g_baseUpdateCount == 1 && g_manageAlphaCount == 1);

    // Alpha 0 and no shown labels draw nothing ("dummy" is
    // case-insensitive).
    pool->m_RectScreen = CRect(0.0f, 201.0f, 200.0f, 0.0f);
    pool->SetWidgetInfo2(0, 0, 0, 0, const_cast<char*>("LBL1"),
                         const_cast<char*>("TXT1"));
    pool->m_Color = CRGBA(255, 255, 255, 0);
    pool->Draw();
    CHECK(g_printCount == 0 && g_drawRect4Count == 0);
    pool->m_Color = CRGBA(255, 255, 255, 255);
    pool->SetWidgetInfo2(0, 0, 0, 0, const_cast<char*>("dummy"),
                         const_cast<char*>("TXT1"));
    pool->Draw();
    CHECK(g_printCount == 0 && g_drawRect4Count == 0);

    // Two shown cells: row 0 two-column (label white left,
    // text blue right, RenderFontBuffer), row 1 label-only
    // (centred blue, no flush). rowHeight = 201/2 - 0.5 =
    // 100, scale = 100 * 0.0325 = 3.25.
    pool->SetWidgetInfo2(0, 0, 0, 0, const_cast<char*>("LBL1"),
                         const_cast<char*>("TXT1"));
    pool->SetWidgetInfo2(1, 0, 0, 0, const_cast<char*>("LBL2"),
                         const_cast<char*>("DUMMY"));
    g_printCount = g_renderCount = g_drawRect4Count = 0;
    g_colourCount = 0;
    pool->Draw();
    CHECK(g_drawRect4Count == 2);
    CHECK_F(g_panelRects[0].bottom, 0.0f);
    CHECK_F(g_panelRects[0].top, 100.0f);
    CHECK_F(g_panelRects[1].bottom, 101.0f);
    CHECK_F(g_panelRects[1].top, 201.0f);
    CHECK(g_panelColours[0][0].a == 128 &&
          g_panelColours[0][1].a == 128 &&
          g_panelColours[0][2].a == 255 &&
          g_panelColours[0][3].a == 255);
    CHECK_F(g_wrapx, 640.0f);
    CHECK_F(g_centreSize, 640.0f);
    CHECK_F(g_fontScale, 3.25f);
    CHECK(g_fontStyle == 2);
    CHECK(g_printCount == 3 && g_renderCount == 1);
    CHECK(std::strcmp(g_printText[0], "LBL1") == 0);
    CHECK_F(g_printX[0], 6.0f);  // 200 * 0.03
    CHECK_F(g_printY[0], 40.0f); // centre 50 - 20/2
    CHECK(g_printOrientation[0] == 1);
    CHECK(std::strcmp(g_printText[1], "TXT1") == 0);
    CHECK_F(g_printX[1], 194.0f);
    CHECK_F(g_printY[1], 40.0f);
    CHECK(g_printOrientation[1] == 2);
    CHECK(std::strcmp(g_printText[2], "LBL2") == 0);
    CHECK_F(g_printX[2], 100.0f); // centred
    CHECK_F(g_printY[2], 141.0f); // centre 151 - 10
    CHECK(g_printOrientation[2] == 0);
    CHECK(g_colourCount == 3);
    CHECK(g_colourHistory[0].r == 255 &&
          g_colourHistory[0].g == 255 &&
          g_colourHistory[0].b == 255);
    CHECK(g_colourHistory[1].r == 93 &&
          g_colourHistory[1].g == 142 &&
          g_colourHistory[1].b == 190);
    CHECK(g_colourHistory[2].r == 93 &&
          g_colourHistory[2].b == 190);

    // Quirk: DUMMY label + shown label => count 1, only the
    // first cell renders (DUMMY label printed two-column),
    // the shown second cell is dropped, and the row height
    // is still half the widget height.
    pool->SetWidgetInfo2(0, 0, 0, 0, const_cast<char*>("DUMMY"),
                         const_cast<char*>("TXT1"));
    pool->SetWidgetInfo2(1, 0, 0, 0, const_cast<char*>("LBL2"),
                         const_cast<char*>("TXT2"));
    g_printCount = g_renderCount = g_drawRect4Count = 0;
    pool->Draw();
    CHECK(g_drawRect4Count == 1);
    CHECK_F(g_panelRects[0].top, 100.0f);
    CHECK(g_printCount == 2 && g_renderCount == 1);
    CHECK(std::strcmp(g_printText[0], "DUMMY") == 0);
    CHECK(std::strcmp(g_printText[1], "TXT1") == 0);

    // Shrink with text shown: limit 200 * 0.425 = 85 for
    // both label and text, each 170 wide halves the scale.
    pool->SetWidgetInfo2(0, 0, 0, 0, const_cast<char*>("LBL1"),
                         const_cast<char*>("TXT1"));
    pool->SetWidgetInfo2(1, 0, 0, 0, nullptr, nullptr);
    g_labelWidth = g_textWidth = 170.0f;
    pool->Draw();
    CHECK_F(g_fontScale, 3.25f * 0.25f);
    // Shrink without text: limit 200 * 0.9 = 180, label 360
    // halves once.
    pool->SetWidgetInfo2(0, 0, 0, 0, const_cast<char*>("LBL1"),
                         nullptr);
    g_labelWidth = 360.0f;
    pool->Draw();
    CHECK_F(g_fontScale, 3.25f * 0.5f);
    g_labelWidth = g_textWidth = 10.0f;

    // Truncating panel alpha: a=200 => top trunc(200/255 *
    // 128) = 100.
    pool->m_Color = CRGBA(255, 255, 255, 200);
    g_drawRect4Count = 0;
    pool->Draw();
    CHECK(g_panelColours[0][0].a == 100);

    int const spriteDtorBefore = g_spriteDtorCount;
    delete pool;
    CHECK(g_spriteDtorCount == spriteDtorBefore + 1);

    if (failures == 0)
        std::printf("test_widget_pool: OK\n");
    return failures ? 1 : 0;
}
