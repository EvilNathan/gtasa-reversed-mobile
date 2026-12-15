// Host tests for CWidgetWager (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak; AsciiToGxtChar (not yet reversed, weak inert
// stub in collision_stubs.cpp) is strong. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/WidgetWager.h"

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
static float g_fontScale, g_stringWidth = 10.0f;
static CRGBA g_lastFontColour{0, 0, 0, 0};
static CRGBA g_panelColours[8][4];
static CRect g_panelRects[8];
static float g_printX[16], g_printY[16];
static char g_printText[16][64];
static uint16 g_textBuffers[8][256];
static int g_textBufferIndex;

static void RecordPrint(float x, float y, uint16* text) {
    if (g_printCount < 16) {
        g_printX[g_printCount] = x;
        g_printY[g_printCount] = y;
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
WEAK void CWidget::SetScreenRect(CRect const& rect) {
    m_RectScreen = rect;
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

WEAK CWidget* CTouchInterface::m_pWidgets[190];

WEAK void CFont::SetBackground(uint8, uint8) {}
WEAK void CFont::SetProportional(uint8) {}
WEAK void CFont::SetFontStyle(uint8) {}
WEAK void CFont::SetOrientation(uint8) {}
WEAK void CFont::SetEdge(int8) {}
WEAK void CFont::SetScale(float scale) { g_fontScale = scale; }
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
WEAK float FontWidthStub(uint16*, uint8, uint8)
    asm("_ZN5CFont14GetStringWidthEPthh");
WEAK float FontWidthStub(uint16*, uint8, uint8) {
    return g_stringWidth;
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
    // SDataCell defaults and parameter ctor.
    SDataCell empty;
    CHECK(empty.m_szLabel[0] == '\0' && empty.m_szText[0] == '\0');
    CHECK(empty.m_nIntegerValue0 == 0 &&
          empty.m_nIntegerValue1 == 0 && empty.m_nColor == 0);
    SDataCell cell("L", "T", 1, 2, 3);
    CHECK(std::strcmp(cell.m_szLabel, "L") == 0 &&
          std::strcmp(cell.m_szText, "T") == 0 &&
          cell.m_nIntegerValue0 == 1 &&
          cell.m_nIntegerValue1 == 2 && cell.m_nColor == 3);

    CWidgetWager* wager = new CWidgetWager(
        "tex", WidgetPosition(0.0f, 0.0f, 1.0f, 1.0f));
    CHECK(g_ctorFlags == 4 &&
          g_ctorMapping == HID_MAPPING_UNKNOWN);
    CHECK(std::strcmp(wager->m_szTitle, "WAGER1") == 0);
    CHECK(std::strcmp(wager->GetName(), "Wager") == 0);
    CHECK(!wager->m_bExtraCell);
    for (int i = 0; i < 4; i++)
        CHECK(wager->m_DataCell[i].m_szLabel[0] == '\0');

    // SetWidgetValue: only exactly 1.0f turns the extra cell on.
    wager->SetWidgetValue(1.0f);
    CHECK(wager->m_bExtraCell);
    wager->SetWidgetValue(0.5f);
    CHECK(!wager->m_bExtraCell);
    wager->SetWidgetValue(2.0f);
    CHECK(!wager->m_bExtraCell);

    // SetWidgetInfo2: index, ints, null strings, range guard.
    wager->SetWidgetInfo2(0, 50, 7, 1, const_cast<char*>("BET"),
                          const_cast<char*>("DUMMY"));
    wager->SetWidgetInfo2(1, 3, 2, 2, const_cast<char*>("ODDS"),
                          const_cast<char*>("BJ_OR2"));
    CHECK(std::strcmp(wager->m_DataCell[0].m_szLabel, "BET") == 0);
    CHECK(wager->m_DataCell[0].m_nIntegerValue0 == 50 &&
          wager->m_DataCell[0].m_nIntegerValue1 == 7 &&
          wager->m_DataCell[0].m_nColor == 1);
    wager->SetWidgetInfo2(2, 1, 1, 1, nullptr, nullptr);
    CHECK(wager->m_DataCell[2].m_szLabel[0] == '\0' &&
          wager->m_DataCell[2].m_szText[0] == '\0');
    wager->SetWidgetInfo2(4, 9, 9, 9, const_cast<char*>("X"),
                          const_cast<char*>("Y"));
    wager->SetWidgetInfo2(-1, 9, 9, 9, const_cast<char*>("X"),
                          const_cast<char*>("Y"));
    CHECK(wager->m_DataCell[3].m_szLabel[0] == '\0');

    // Update: base update then ManageAlpha.
    wager->Update();
    CHECK(g_baseUpdateCount == 1 && g_manageAlphaCount == 1);

    // Draw: two rows (reverse order) plus title.
    // rowHeight = (212 - 2) / 5.25 = 40.
    wager->m_RectScreen = CRect(0.0f, 212.0f, 200.0f, 0.0f);
    g_printCount = g_renderCount = g_drawRect4Count = 0;
    wager->Draw();
    CHECK(g_drawRect4Count == 3);
    CHECK_F(g_panelRects[0].top, 212.0f);
    CHECK_F(g_panelRects[0].bottom, 172.0f);
    CHECK_F(g_panelRects[1].top, 171.0f); // step rowHeight + 1
    CHECK_F(g_panelRects[1].bottom, 131.0f);
    CHECK_F(g_panelRects[2].top, 130.0f);
    CHECK_F(g_panelRects[2].bottom, 80.0f); // title 1.25 rows
    // Gradient: top alpha 128, bottom alpha 255 at full alpha.
    CHECK(g_panelColours[0][0].a == 128 &&
          g_panelColours[0][2].a == 255);
    CHECK(g_printCount == 5 && g_renderCount == 5);
    CHECK(std::strcmp(g_printText[0], "ODDS") == 0);
    CHECK_F(g_printX[0], 13.5f); // 200 * 0.0675
    CHECK_F(g_printY[0], 167.0f); // centre 192 - 1.25*20
    CHECK(std::strcmp(g_printText[1], "3/2") == 0); // BJ_OR2
    CHECK_F(g_printY[1], 197.0f); // centre + 0.25*20
    CHECK(std::strcmp(g_printText[2], "BET") == 0);
    CHECK(std::strcmp(g_printText[3], "$~1~50") == 0);
    CHECK(std::strcmp(g_printText[4], "WAGER1") == 0);
    CHECK_F(g_printY[4], 95.0f); // centre 105 - 0.5*20
    CHECK_F(g_fontScale, 1.625f); // title: 50 * 0.0325

    // Text shrink: width 346 over limit 173 halves the scale
    // for the label and again for the value of each cell.
    g_stringWidth = 346.0f;
    wager->SetWidgetInfo2(1, 0, 0, 0, nullptr, nullptr);
    g_printCount = 0;
    wager->Draw(); // count 1, rowHeight (212-1)/5.25
    // Title scale is set last; check via RenderTitleText below.
    g_stringWidth = 10.0f;

    // Alpha 0 and no shown cells draw nothing.
    wager->m_Color = CRGBA(255, 255, 255, 0);
    g_printCount = g_drawRect4Count = 0;
    wager->Draw();
    CHECK(g_printCount == 0 && g_drawRect4Count == 0);
    wager->m_Color = CRGBA(255, 255, 255, 255);
    wager->SetWidgetInfo2(0, 0, 0, 0, const_cast<char*>("DUMMY"),
                          const_cast<char*>("DUMMY"));
    wager->Draw();
    CHECK(g_printCount == 0 && g_drawRect4Count == 0);

    // Quirk: DUMMY first cell + shown second cell => count 1,
    // the DUMMY cell is rendered numerically, REAL dropped.
    wager->SetWidgetInfo2(1, 0, 0, 0, const_cast<char*>("REAL"),
                          const_cast<char*>("TXT"));
    g_printCount = g_drawRect4Count = 0;
    wager->Draw();
    CHECK(g_drawRect4Count == 2); // one row + title
    CHECK(std::strcmp(g_printText[0], "DUMMY") == 0);
    CHECK(std::strcmp(g_printText[1], "0") == 0);

    // Extra cell: panel plus roulette widget repositioning.
    CWidgetWager* roulette[5];
    int const ids[5] = {58, 59, 60, 61, 184};
    for (int i = 0; i < 5; i++) {
        roulette[i] = new CWidgetWager(
            "tex", WidgetPosition(0.0f, 0.0f, 1.0f, 1.0f));
        CTouchInterface::m_pWidgets[ids[i]] = roulette[i];
    }
    wager->SetWidgetInfo2(0, 50, 7, 1, const_cast<char*>("BET"),
                          const_cast<char*>("DUMMY"));
    wager->SetWidgetInfo2(1, 3, 2, 2, const_cast<char*>("ODDS"),
                          const_cast<char*>("BJ_OR2"));
    wager->SetWidgetValue(1.0f);
    g_printCount = g_drawRect4Count = 0;
    wager->Draw();
    CHECK(g_drawRect4Count == 4); // extra + 2 rows + title
    CHECK_F(g_panelRects[0].top, 212.0f);
    CHECK_F(g_panelRects[0].bottom, 112.0f); // 212 - 2.5*40
    CHECK_F(g_panelRects[1].top, 112.0f);
    // size 42.5, pad 5, centre (100, 162).
    CHECK_F(roulette[2]->m_RectScreen.left, 5.0f);     // LEFT
    CHECK_F(roulette[2]->m_RectScreen.top, 183.25f);
    CHECK_F(roulette[2]->m_RectScreen.right, 47.5f);
    CHECK_F(roulette[2]->m_RectScreen.bottom, 140.75f);
    CHECK_F(roulette[3]->m_RectScreen.left, 152.5f);   // RIGHT
    CHECK_F(roulette[3]->m_RectScreen.right, 195.0f);
    CHECK_F(roulette[0]->m_RectScreen.left, 78.75f);   // UP
    CHECK_F(roulette[0]->m_RectScreen.top, 159.5f);
    CHECK_F(roulette[0]->m_RectScreen.bottom, 117.0f);
    CHECK_F(roulette[1]->m_RectScreen.top, 207.0f);    // DOWN
    CHECK_F(roulette[1]->m_RectScreen.bottom, 164.5f);
    CHECK_F(roulette[4]->m_RectScreen.left, 57.5f);    // SPIN
    CHECK_F(roulette[4]->m_RectScreen.top, 204.5f);
    CHECK_F(roulette[4]->m_RectScreen.right, 142.5f);
    CHECK_F(roulette[4]->m_RectScreen.bottom, 119.5f);
    for (int i = 0; i < 5; i++) {
        CTouchInterface::m_pWidgets[ids[i]] = nullptr;
        delete roulette[i];
    }
    wager->SetWidgetValue(0.0f);

    // RenderRowText colours: 1 green, 2 blue, else white;
    // alpha truncates.
    uint16 top[4] = {'A', 0, 0, 0};
    uint16 bottom[4] = {'B', 0, 0, 0};
    CRect const row(0.0f, 100.0f, 200.0f, 60.0f);
    g_printCount = 0;
    wager->RenderRowText(top, bottom, row, 1, 0.5f);
    CHECK(g_lastFontColour.r == 0 && g_lastFontColour.g == 103 &&
          g_lastFontColour.b == 0 && g_lastFontColour.a == 127);
    wager->RenderRowText(top, bottom, row, 2, 1.0f);
    CHECK(g_lastFontColour.r == 93 && g_lastFontColour.g == 142 &&
          g_lastFontColour.b == 190 && g_lastFontColour.a == 255);
    wager->RenderRowText(top, bottom, row, 9, 1.0f);
    CHECK(g_lastFontColour.r == 255 && g_lastFontColour.a == 255);
    CHECK_F(g_printY[0], 55.0f); // centre 80 - 25
    CHECK_F(g_printY[1], 85.0f); // centre 80 + 5

    // RenderTitleText shrink: scale 50*0.0325, width 350 over
    // limit 175 halves it.
    g_stringWidth = 350.0f;
    wager->RenderTitleText(CRect(0.0f, 130.0f, 200.0f, 80.0f),
                           1.0f);
    CHECK_F(g_fontScale, 0.8125f);
    g_stringWidth = 10.0f;

    int const dtorsBefore = g_spriteDtorCount;
    delete wager; // deleting destructor (D0)
    CHECK(g_spriteDtorCount > dtorsBefore);

    if (failures == 0)
        std::printf("test_widget_wager: all checks passed\n");
    return failures ? 1 : 0;
}
