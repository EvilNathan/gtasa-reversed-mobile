// Host tests for CWidgetInfoFrame (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak; RsGlobal (not yet reversed, weak-inert stub in
// collision_stubs.cpp) is strong. No libc/libm/std::/new/delete/
// vtable/typeinfo stubs for this class.

#include "../source/game/HUD/WidgetInfoFrame.h"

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
static int g_fontSetup[16];
static int g_fontSetupCount;
static float g_scales[8];
static int g_scaleCount;
static CRGBA g_colors[8];
static int g_colorCount;
static CRGBA g_dropColor;
static float g_wrapx, g_rightJustifyWrap;
static float g_fontHeight = 10.0f;
static float g_widths[4];
static int g_widthCount;
static int g_textGetCount;
static char g_lastTextKey[32];
static uint16 g_titleGxt[64];
static int g_printCount;
static float g_printX[4], g_printY[4];
static char g_printText[4][64];
static int g_renderBufferCount;
static int g_drawRectCount;
static CRect g_drawRect;
static CRGBA g_drawRectColors[4];

static void NoteSetup(int code) {
    if (g_fontSetupCount < 16)
        g_fontSetup[g_fontSetupCount++] = code;
}
static void ResetLog() {
    g_baseUpdateCount = g_manageAlphaCount = 0;
    g_setEnabledCount = 0;
    g_fontSetupCount = g_scaleCount = g_colorCount = 0;
    g_widthCount = 0;
    g_textGetCount = 0;
    g_printCount = 0;
    g_renderBufferCount = 0;
    g_drawRectCount = 0;
}
static void ToAscii(uint16* gxt, char* out) {
    int i = 0;
    while (gxt[i] && i < 63) {
        out[i] = (char)gxt[i];
        i++;
    }
    out[i] = '\0';
}

// ---- weak stubs: already reversed ---------------------------------
WEAK CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}

WEAK CSprite2d::CSprite2d() : m_pTexture(nullptr) {}
WEAK CSprite2d::~CSprite2d() {}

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
WEAK bool CWidget::GetEnabled() { return m_bEnabled; }
WEAK void CWidget::SetEnabled(bool enabled) {
    m_bEnabled = enabled;
    g_setEnabledCount++;
    g_lastEnabled = enabled;
}
WEAK void CWidget::Update() { g_baseUpdateCount++; }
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
WEAK void CWidget::SetWidgetInfo2(int32, int32, int32, int32, char*,
                                  char*) {}
WEAK void CWidget::Visualize() {}

WEAK void CFont::SetBackground(uint8, uint8) { NoteSetup(1); }
WEAK void CFont::SetProportional(uint8) { NoteSetup(2); }
WEAK void CFont::SetFontStyle(uint8) { NoteSetup(3); }
WEAK void CFont::SetOrientation(uint8 o) { NoteSetup(10 + o); }
WEAK void CFont::SetEdge(int8) { NoteSetup(4); }
WEAK void CFont::SetWrapx(float x) { g_wrapx = x; }
WEAK void CFont::SetScale(float scale) {
    if (g_scaleCount < 8)
        g_scales[g_scaleCount++] = scale;
}
WEAK void CFont::SetColor(CRGBA colour) {
    if (g_colorCount < 8)
        g_colors[g_colorCount++] = colour;
}
WEAK void CFont::SetDropColor(CRGBA colour) { g_dropColor = colour; }
WEAK void CFont::PrintString(float x, float y, uint16* text) {
    if (g_printCount < 4) {
        g_printX[g_printCount] = x;
        g_printY[g_printCount] = y;
        ToAscii(text, g_printText[g_printCount]);
    }
    g_printCount++;
}

WEAK void AsciiToGxtChar(char const* ascii, uint16* gxt) {
    int i = 0;
    while (ascii[i]) {
        gxt[i] = (uint8)ascii[i];
        i++;
    }
    gxt[i] = 0;
}

// ---- weak stubs: asm-labelled externals, already reversed ---------
WEAK void FontSetRightJustifyWrapStub(float wrap)
    asm("_ZN5CFont19SetRightJustifyWrapEf");
WEAK void FontSetRightJustifyWrapStub(float wrap) {
    NoteSetup(5);
    g_rightJustifyWrap = wrap;
}
WEAK float FontGetHeightStub(bool) asm("_ZN5CFont9GetHeightEb");
WEAK float FontGetHeightStub(bool) { return g_fontHeight; }
WEAK float FontGetStringWidthStub(uint16*, uint8, uint8)
    asm("_ZN5CFont14GetStringWidthEPthh");
WEAK float FontGetStringWidthStub(uint16*, uint8, uint8) {
    float w = g_widths[g_widthCount < 4 ? g_widthCount : 3];
    g_widthCount++;
    return w;
}
WEAK void FontRenderFontBufferStub()
    asm("_ZN5CFont16RenderFontBufferEv");
WEAK void FontRenderFontBufferStub() { g_renderBufferCount++; }
WEAK void DrawRect4Stub(CRect const& rect, CRGBA const& c1,
                        CRGBA const& c2, CRGBA const& c3,
                        CRGBA const& c4)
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
WEAK char g_theText[16] asm("TheText");
WEAK uint16* TextGetStub(void*, char const* key)
    asm("_ZN5CText3GetEPKc");
WEAK uint16* TextGetStub(void*, char const* key) {
    g_textGetCount++;
    std::strncpy(g_lastTextKey, key, sizeof(g_lastTextKey) - 1);
    int i = 0;
    while (key[i] && i < 63) {
        g_titleGxt[i] = (uint8)key[i];
        i++;
    }
    g_titleGxt[i] = 0;
    return g_titleGxt;
}
WEAK uint8 g_drawingVitalStats asm("_ZN4CHud18bDrawingVitalStatsE");

// ---- strong stub: not yet reversed (weak-inert in collision) ------
struct RsGlobalType {
    uint8 pad00[8];
    int32 maximumWidth;
    int32 maximumHeight;
};
RsGlobalType g_rsGlobal asm("RsGlobal");

int main() {
    WidgetPosition pos(0.0f, 0.0f, 1.0f, 1.0f);
    g_rsGlobal.maximumWidth = 1920;
    g_rsGlobal.maximumHeight = 1080;

    // Ctor defaults + chain append.
    CHECK(CWidgetInfoFrame::m_pChainHead == nullptr);
    CHECK(!CWidgetInfoFrame::AnyObjectEnabled());
    {
        CWidgetInfoFrame a(nullptr, pos);
        CHECK(g_ctorFlags == 20);
        CHECK(g_ctorMapping == HID_MAPPING_UNKNOWN);
        CHECK(a.TextLabel[0] == '\0');
        CHECK(a.m_nValue == 0 && a.m_nColorType == 0);
        CHECK(!a.m_bHasTitle && !a.m_bIsPercentage && !a.m_bIsTime &&
              !a.m_bIsNumber);
        CHECK(CWidgetInfoFrame::m_pChainHead == &a);
        CHECK(CWidgetInfoFrame::m_pChainTail == &a);
        CHECK(a.m_pPrev == nullptr && a.m_pNext == nullptr);
        CHECK(std::strcmp(a.GetName(), "InfoFrame") == 0);
        {
            CWidgetInfoFrame b(nullptr, pos);
            CWidgetInfoFrame c(nullptr, pos);
            CHECK(CWidgetInfoFrame::m_pChainHead == &a);
            CHECK(CWidgetInfoFrame::m_pChainTail == &c);
            CHECK(a.m_pNext == &b && b.m_pPrev == &a);
            CHECK(b.m_pNext == &c && c.m_pPrev == &b);
            CHECK(!CWidgetInfoFrame::AnyObjectEnabled());
            c.m_bEnabled = true;
            CHECK(CWidgetInfoFrame::AnyObjectEnabled());
            c.m_bEnabled = false;
            b.m_bEnabled = true;
            CHECK(CWidgetInfoFrame::AnyObjectEnabled());
        } // c, then b unlink
        CHECK(CWidgetInfoFrame::m_pChainHead == &a);
        CHECK(CWidgetInfoFrame::m_pChainTail == &a);
        CHECK(a.m_pNext == nullptr);
        CHECK(!CWidgetInfoFrame::AnyObjectEnabled());

        // SetWidgetInfo: plain, percentage, time (ms/1000 trunc).
        char label[] = "STAT";
        a.SetWidgetInfo(label, 42.9f, true, false, false, true,
                        CWidgetInfoFrame::GREEN);
        CHECK(std::strcmp(a.TextLabel, "STAT") == 0);
        CHECK(a.m_nValue == 42);
        CHECK(a.m_bHasTitle && !a.m_bIsPercentage && !a.m_bIsTime &&
              a.m_bIsNumber);
        CHECK(a.m_nColorType == CWidgetInfoFrame::GREEN);
        CHECK(a.m_nFrameCount == 2);
        a.SetWidgetInfo(label, 125999.0f, true, false, true, false,
                        CWidgetInfoFrame::WHITE);
        CHECK(a.m_nValue == 125);
        CHECK(a.m_bIsTime && !a.m_bIsNumber);

        // Update: vital stats forces disable, then base + alpha.
        ResetLog();
        g_drawingVitalStats = 0;
        a.m_bEnabled = true;
        a.Update();
        CHECK(g_setEnabledCount == 0);
        CHECK(g_baseUpdateCount == 1 && g_manageAlphaCount == 1);
        CHECK(a.m_bEnabled);
        ResetLog();
        g_drawingVitalStats = 1;
        a.Update();
        CHECK(g_setEnabledCount == 1 && !g_lastEnabled);
        CHECK(!a.m_bEnabled);
        CHECK(g_baseUpdateCount == 1 && g_manageAlphaCount == 1);
        g_drawingVitalStats = 0;

        // Draw with alpha 0: no-op.
        a.m_RectScreen = CRect(100.0f, 200.0f, 300.0f, 100.0f);
        a.m_Color.a = 0;
        ResetLog();
        a.Draw();
        CHECK(g_fontSetupCount == 0 && g_drawRectCount == 0 &&
              g_printCount == 0);

        // Draw full: time value, GREEN, title fits.
        a.SetWidgetInfo(label, 125000.0f, true, false, true, false,
                        CWidgetInfoFrame::GREEN);
        a.m_Color.a = 200;
        ResetLog();
        g_widths[0] = 100.0f; // title, limit 122.5
        g_widths[1] = 40.0f;  // value, limit 55
        a.Draw();
        // Setup order: bg, proportional, style, orient1,
        // right-justify, edge, then RenderRowText orient1, orient2.
        const int wantSetup[] = {1, 2, 3, 11, 5, 4, 11, 12};
        CHECK(g_fontSetupCount == 8);
        for (int i = 0; i < 8 && i < g_fontSetupCount; i++)
            CHECK(g_fontSetup[i] == wantSetup[i]);
        CHECK_F(g_rightJustifyWrap, 0.0f);
        CHECK(g_scaleCount == 2);
        CHECK_F(g_scales[0], 2.0f); // height 100 * 0.02
        CHECK_F(g_scales[1], 2.0f); // RenderRowText scale
        CHECK(g_colorCount == 2);
        CHECK(g_colors[0].r == 255 && g_colors[0].g == 255 &&
              g_colors[0].b == 255 && g_colors[0].a == 200);
        CHECK(g_dropColor.r == 0 && g_dropColor.a == 200);
        CHECK(g_colors[1].r == 154 && g_colors[1].g == 204 &&
              g_colors[1].b == 151 && g_colors[1].a == 200);
        CHECK(g_drawRectCount == 1);
        // Quirk rect: top = bottom + |top-bottom| = 200 here.
        CHECK_F(g_drawRect.left, 100.0f);
        CHECK_F(g_drawRect.top, 200.0f);
        CHECK_F(g_drawRect.right, 300.0f);
        CHECK_F(g_drawRect.bottom, 100.0f);
        CHECK(g_drawRectColors[0].a == 78); // 200/255*100 trunc
        CHECK(g_drawRectColors[1].a == 78);
        CHECK(g_drawRectColors[2].a == 200);
        CHECK(g_drawRectColors[3].a == 200);
        // Title Get in Draw, discarded Get, Get in RenderRowText.
        CHECK(g_textGetCount == 3);
        CHECK(std::strcmp(g_lastTextKey, "STAT") == 0);
        CHECK(g_printCount == 2);
        CHECK(std::strcmp(g_printText[0], "STAT") == 0);
        CHECK_F(g_printX[0], 100.0f + 200.0f * 0.055f);
        CHECK_F(g_printY[0], 150.0f - 5.0f);
        CHECK(std::strcmp(g_printText[1], "2:05") == 0);
        CHECK_F(g_printX[1], 300.0f - 200.0f * 0.052f);
        CHECK_F(g_printY[1], 145.0f);
        CHECK_F(g_wrapx, 1920.0f);
        CHECK(g_renderBufferCount == 1);

        // Draw: percentage, MONEY prefix + green, title shrinks.
        a.SetWidgetInfo(label, 73.0f, true, true, false, false,
                        CWidgetInfoFrame::MONEY);
        ResetLog();
        g_widths[0] = 245.0f; // > 122.5, scale halves
        g_widths[1] = 10.0f;
        a.Draw();
        CHECK(g_scaleCount == 3);
        CHECK_F(g_scales[1], 1.0f);
        CHECK_F(g_scales[2], 1.0f);
        CHECK(std::strcmp(g_printText[1], "$~1~73%") == 0);
        CHECK(g_colors[1].r == 154 && g_colors[1].g == 204);

        // Draw without title: backdrop only, no row text.
        a.SetWidgetInfo(label, 5.0f, false, false, false, true,
                        CWidgetInfoFrame::BLUE);
        ResetLog();
        g_widths[0] = 10.0f;
        a.Draw();
        CHECK(g_drawRectCount == 1);
        CHECK(g_printCount == 0);
        CHECK(g_renderBufferCount == 0);
        CHECK(g_textGetCount == 2); // title width + discarded

        // RenderRowText: no value flags -> title only, early out.
        a.SetWidgetInfo(label, 5.0f, true, false, false, false,
                        CWidgetInfoFrame::RED);
        ResetLog();
        a.RenderRowText(CRect(0.0f, 50.0f, 100.0f, 0.0f), "5",
                        1.5f);
        CHECK(g_printCount == 1);
        CHECK(g_colorCount == 0);
        CHECK(g_renderBufferCount == 0);

        // RenderRowText colours: BLUE, RED, WHITE (no SetColor),
        // out-of-range (no SetColor); value shrink.
        const struct {
            int32 type;
            int colors;
            int r, g, b;
        } cases[] = {
            {CWidgetInfoFrame::BLUE, 1, 93, 142, 190},
            {CWidgetInfoFrame::RED, 1, 255, 0, 0},
            {CWidgetInfoFrame::WHITE, 0, 0, 0, 0},
            {9, 0, 0, 0, 0},
        };
        for (auto const& tc : cases) {
            a.SetWidgetInfo(label, 5.0f, true, false, false, true,
                            tc.type);
            ResetLog();
            g_widths[0] = 110.0f; // value limit 27.5 -> /4
            a.RenderRowText(CRect(0.0f, 50.0f, 100.0f, 0.0f), "5",
                            2.0f);
            CHECK(g_colorCount == tc.colors);
            if (tc.colors) {
                CHECK(g_colors[0].r == tc.r &&
                      g_colors[0].g == tc.g &&
                      g_colors[0].b == tc.b &&
                      g_colors[0].a == 200);
            }
            CHECK(g_printCount == 2);
            CHECK(std::strcmp(g_printText[1], "5") == 0);
            CHECK_F(g_scales[g_scaleCount - 1], 0.5f);
            CHECK(g_renderBufferCount == 1);
        }
    }
    CHECK(CWidgetInfoFrame::m_pChainHead == nullptr);
    CHECK(CWidgetInfoFrame::m_pChainTail == nullptr);

    if (failures == 0)
        std::printf("test_widget_info_frame: all checks passed\n");
    return failures ? 1 : 0;
}
