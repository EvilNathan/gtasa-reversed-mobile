// Host tests for CWidgetListText (reversed, not
// device-verified). Stubs for symbols already reversed in the
// repo are weak; stubs for not-yet-reversed symbols that have a
// weak inert stub in collision_stubs.cpp (AsciiToGxtChar,
// RsGlobal) are strong. No libc/libm/std::/new/delete/vtable/
// typeinfo stubs.

#undef NDEBUG
#include <cassert>

#include "../source/game/HUD/WidgetListText.h"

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
static int g_baseUpdateCount, g_baseDrawCount, g_renderCount;
static int g_printCount, g_spriteDtorCount;
static CRGBA g_lastFontColour{0, 0, 0, 0};
static CRect g_lastScissor;
static float g_fade = 1.0f, g_fontScale, g_shrinkArg, g_wrapx;
static float g_centreSize, g_charSize = 4.0f;
static uint8 g_fontStyle, g_orientation, g_proportional;
static int8 g_edge;
static float g_printX[16], g_printY[16];
static char g_printText[16][64];
static uint16 g_textBuffer[256];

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
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
WEAK CSprite2d::CSprite2d() : m_pTexture(nullptr) {}
WEAK CSprite2d::~CSprite2d() { g_spriteDtorCount++; }

WEAK CWidget::CWidget(char const*, WidgetPosition const& pos, uint32,
                      HIDMapping mapping)
    : m_HIDMapping(mapping), m_fOriginX(pos.m_fOriginX),
      m_fOriginY(pos.m_fOriginY), m_fScaleX(pos.m_fScaleX),
      m_fScaleY(pos.m_fScaleY), m_fFadeRate(0.0f),
      m_fExtraPaddingScale(1.0f), m_fTapHoldTime(0.0f),
      m_bTaphold(false), m_Color(255, 255, 255, 255), m_bEnabled(true),
      m_bCachedEnabled(true), m_nTouchIndex(0), m_nFrameCount(0),
      m_nFlags(0), m_fUserData(0.0f), m_pHoldEffect(nullptr),
      m_fHoldEffectPeriod(0.0f) {
    std::memset(m_fTapHistory, 0, sizeof(m_fTapHistory));
}
WEAK CWidget::~CWidget() {}
WEAK void CWidget::SetScissor(CRect& rect) { g_lastScissor = rect; }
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
WEAK void CWidget::Update() {}
WEAK void CWidget::Visualize() {}

WEAK CWidgetList::CWidgetList(char const*, WidgetPosition const& pos,
                              char const** entries, int32 numEntries,
                              bool, bool localize, bool showNumbers)
    : CWidget(nullptr, pos, 0, HID_MAPPING_UNKNOWN),
      m_ColorBorder(255, 255, 255, 255),
      m_ColorSelectedItemLeft(192, 192, 192, 192),
      m_ColorSelectedItemRight(192, 192, 192, 192),
      m_ColorEvenItem(255, 0, 0, 192), m_ColorOddItem(192, 0, 0, 192),
      m_ColorEquippedItem(192, 0, 0, 255) {
    m_nEntries = numEntries < 256 ? numEntries : 256;
    m_bLocalize = localize;
    m_bAlwaysHasSelection = false;
    m_bScrolling = false;
    m_bShowNumbers = showNumbers;
    m_fRowHeight = 15.0f;
    m_fScroll = m_fScrollVelocity = 0.0f;
    m_nSelectedItem = m_nEquippedItem = -1;
    for (int32 i = 0; i < m_nEntries; i++)
        m_ItemData[i] =
            ItemData(entries[i], "0", CRect(0.0f, 1.0f, 1.0f, 0.0f),
                     CRGBA(255, 255, 255, 255), false);
}
WEAK CWidgetList::~CWidgetList() {}
WEAK void CWidgetList::AddItem(char const* name, char const* price) {
    m_ItemData[m_nEntries] =
        ItemData(name, price, CRect(0.0f, 1.0f, 1.0f, 0.0f),
                 CRGBA(255, 255, 255, 255), false);
    m_nEntries++;
}
WEAK void CWidgetList::Draw() { g_baseDrawCount++; }
WEAK float CWidgetList::GetAlphaAtIndex(int32) { return g_fade; }
WEAK float CWidgetList::GetWidgetValue() { return 0.0f; }
WEAK bool CWidgetList::IsReleased(CVector2D*) { return false; }
WEAK bool CWidgetList::IsSwiped() { return false; }
WEAK bool CWidgetList::IsSwipedLeft() { return false; }
WEAK bool CWidgetList::IsSwipedRight() { return false; }
WEAK void CWidgetList::OnInitialTouch() {}
WEAK void CWidgetList::SetEquippedItem(int32) {}
WEAK void CWidgetList::SetWidgetValue(float) {}
WEAK void CWidgetList::ShrinkTextToFit(float maxWidth) {
    g_shrinkArg = maxWidth;
}
WEAK void CWidgetList::Update() { g_baseUpdateCount++; }
WEAK void CWidgetList::Visualize() {}

WEAK void CFont::SetBackground(uint8, uint8) {}
WEAK void CFont::SetWrapx(float x) { g_wrapx = x; }
WEAK void CFont::SetOrientation(uint8 o) { g_orientation = o; }
WEAK void CFont::SetCentreSize(float size) { g_centreSize = size; }
WEAK void CFont::SetProportional(uint8 p) { g_proportional = p; }
WEAK void CFont::SetEdge(int8 edge) { g_edge = edge; }
WEAK void CFont::SetFontStyle(uint8 style) { g_fontStyle = style; }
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
WEAK float FontCharSizeStub(uint16, bool)
    asm("_ZN5CFont16GetCharacterSizeEtb");
WEAK float FontCharSizeStub(uint16, bool) { return g_charSize; }
WEAK char TheTextStub asm("TheText");
WEAK uint16* TextGetStub(void*, char const* key)
    asm("_ZN5CText3GetEPKc");
WEAK uint16* TextGetStub(void*, char const* key) {
    int i = 0;
    while (key[i]) {
        g_textBuffer[i] = (uint8)key[i];
        i++;
    }
    g_textBuffer[i] = 0;
    return g_textBuffer;
}
WEAK uint16* GxtCharStrcpyStub(uint16* dst, uint16 const* src)
    asm("_Z13GxtCharStrcpyPtPKt");
WEAK uint16* GxtCharStrcpyStub(uint16* dst, uint16 const* src) {
    int i = 0;
    while (src[i]) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = 0;
    return dst;
}

// ---- strong stubs: not yet reversed, weak inert in collision ------
void AsciiToGxtChar(char const* ascii, uint16* gxt) {
    int i = 0;
    while (ascii[i]) {
        gxt[i] = (uint8)ascii[i];
        i++;
    }
    gxt[i] = 0;
}
struct RsGlobalStub {
    uint8 pad00[8];
    int32 maximumWidth;
    int32 maximumHeight;
};
RsGlobalStub RsGlobalStubStorage asm("RsGlobal");

int main() {
    RsGlobalStubStorage.maximumWidth = 640;
    RsGlobalStubStorage.maximumHeight = 448;

    // Static scroll starts at zero and round-trips through the
    // header-inline accessors.
    CHECK_F(CWidgetListText::m_fLastScroll, 0.0f);
    CWidgetListText::SetScroll(33.0f);
    CHECK_F(CWidgetListText::GetScroll(), 33.0f);

    // Ctor: row height/text scale from the screen height, scroll
    // restored from the shared static.
    char const* entries[] = {"alpha", "beta", "gamma"};
    CWidgetListText* list = new CWidgetListText(
        "tex", WidgetPosition(0.0f, 0.0f, 1.0f, 1.0f), entries, 3,
        false, false, true);
    CHECK(std::strcmp(list->GetName(), "ListText") == 0);
    CHECK_F(list->m_fRowHeight, 22.0f); // 448/448*22
    CHECK_F(list->m_fTextScale, 22.0f * 0.045f);
    CHECK_F(list->m_fScroll, 33.0f);
    CHECK(list->m_bShowNumbers && !list->m_bLocalize);

    // Update: base update, then the static follows this list.
    list->m_fScroll = 7.5f;
    list->Update();
    CHECK(g_baseUpdateCount == 1);
    CHECK_F(CWidgetListText::m_fLastScroll, 7.5f);

    // A second list inherits that scroll (shared static quirk).
    CWidgetListText* list2 = new CWidgetListText(
        "tex", WidgetPosition(0.0f, 0.0f, 1.0f, 1.0f), entries, 0,
        false, true, false);
    CHECK_F(list2->m_fScroll, 7.5f);
    CHECK(list2->m_bLocalize && !list2->m_bShowNumbers);

    // Draw with numbers: '9' width 4*3=12 (>= 10, kept).
    list->m_RectScreen = CRect(0.0f, 200.0f, 200.0f, 0.0f);
    list->m_RectClient = CRect(2.0f, 198.0f, 198.0f, 0.0f);
    list->m_RectScissor = CRect(1.0f, 199.0f, 199.0f, 1.0f);
    list->m_Color = CRGBA(255, 255, 255, 128);
    g_fade = 0.5f;
    g_charSize = 4.0f;
    g_printCount = g_renderCount = g_baseDrawCount = 0;
    list->Draw();
    CHECK(g_baseDrawCount == 1 && g_renderCount == 1);
    CHECK(g_fontStyle == 1 && g_orientation == 1 &&
          g_proportional == 1 && g_edge == 0);
    CHECK_F(g_wrapx, 640.0f);
    CHECK_F(g_centreSize, 640.0f);
    CHECK_F(g_fontScale, list->m_fTextScale);
    CHECK(g_lastFontColour.a == 64); // trunc(0.5*128)
    // Shrink width: |198-2| - 12 - 2.
    CHECK_F(g_shrinkArg, 182.0f);
    // Number + text per row, number keeps its trailing newline.
    CHECK(g_printCount == 6);
    CHECK(std::strcmp(g_printText[0], "1\n") == 0);
    CHECK_F(g_printX[0], 3.0f);          // client.left + 1
    CHECK_F(g_printY[0], 11.0f - 10.0f); // row mid - height/2
    CHECK(std::strcmp(g_printText[1], "alpha") == 0);
    CHECK_F(g_printX[1], 15.0f); // 3 + number width 12
    CHECK(std::strcmp(g_printText[2], "2\n") == 0);
    CHECK_F(g_printY[2], 22.0f + 1.0f);
    CHECK(std::strcmp(g_printText[5], "gamma") == 0);
    CHECK_F(g_lastScissor.left, 0.0f); // cleared at the end
    CHECK_F(g_lastScissor.top, 0.0f);

    // Narrow '9' (3*3=9 < 10): number width falls back to 30.
    g_charSize = 3.0f;
    g_printCount = 0;
    list->m_nEntries = 1;
    list->Draw();
    CHECK_F(g_shrinkArg, 196.0f - 30.0f - 2.0f);
    CHECK(g_printCount == 2);
    CHECK_F(g_printX[1], 33.0f); // 3 + 30

    // Rows outside the screen band are skipped entirely.
    list->m_nEntries = 3;
    list->m_RectClient.bottom = -100.0f;
    g_printCount = g_baseDrawCount = g_renderCount = 0;
    list->Draw();
    CHECK(g_printCount == 0);
    CHECK(g_baseDrawCount == 1 && g_renderCount == 1);
    list->m_RectClient.bottom = 0.0f;

    // Localized, no numbers: text via TheText, no number column.
    list2->m_nEntries = 2;
    std::strcpy(list2->m_ItemData[0].m_szItemName, "KEY1");
    std::strcpy(list2->m_ItemData[1].m_szItemName, "KEY2");
    list2->m_RectScreen = CRect(0.0f, 200.0f, 200.0f, 0.0f);
    list2->m_RectClient = CRect(2.0f, 198.0f, 198.0f, 0.0f);
    g_printCount = 0;
    list2->Draw();
    CHECK(g_printCount == 2);
    CHECK(std::strcmp(g_printText[0], "KEY1") == 0);
    CHECK_F(g_printX[0], 3.0f);
    CHECK_F(g_shrinkArg, 196.0f - 2.0f); // no number column

    // Empty list: base draw + render + scissor clear still run.
    list2->m_nEntries = 0;
    g_printCount = g_baseDrawCount = g_renderCount = 0;
    list2->Draw();
    CHECK(g_printCount == 0);
    CHECK(g_baseDrawCount == 1 && g_renderCount == 1);
    CHECK_F(g_lastScissor.right, 0.0f);

    int const dtorsBefore = g_spriteDtorCount;
    delete list; // deleting destructor (D0)
    delete list2;
    CHECK(g_spriteDtorCount > dtorsBefore);

    if (failures == 0)
        std::printf("test_widget_list_text: all checks passed\n");
    return failures ? 1 : 0;
}
