#include "WidgetWager.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <strings.h>

// CWidgetWager, reversed from libGTASA.so arm64
// 0x389BFC..0x38A900 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original are
// kept and noted inline.

namespace ext { // external symbols, original mangled names
void RenderFontBuffer()
    asm("_ZN5CFont16RenderFontBufferEv"); // 0x6CCEA0
float FontGetHeight(bool useRenderState)
    asm("_ZN5CFont9GetHeightEb"); // 0x6CCE5C
float FontGetStringWidth(uint16* text, uint8 wholeString,
                         uint8 script)
    asm("_ZN5CFont14GetStringWidthEPthh"); // 0x6CE760
void FontSetRightJustifyWrap(float wrap)
    asm("_ZN5CFont19SetRightJustifyWrapEf");
void DrawRect4(CRect const& rect, CRGBA const& c1, CRGBA const& c2,
               CRGBA const& c3, CRGBA const& c4)
    asm("_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBAS5_S5_S5_");
extern char TheText asm("TheText"); // 0xCA0888
uint16* TextGet(void* self, char const* key)
    asm("_ZN5CText3GetEPKc"); // 0x66DB9C
void AsciiToGxtChar(char const* ascii, uint16* gxt)
    asm("_Z14AsciiToGxtCharPKcPt");
} // namespace ext

namespace {
// Truncating float->int alpha, no clamping (TERAMATI).
uint8 Alpha(float value) { return (uint8)(int32)value; }

// Black gradient panel: top corners at fAlpha*128, bottom
// corners at fAlpha*255, both truncating (TERAMATI; the 128
// comes from a fixed-point fcvtzs with 7 fractional bits).
void DrawPanel(CRect const& rect, float fAlpha) {
    uint8 const top = Alpha(fAlpha * 128.0f);
    uint8 const bottom = Alpha(fAlpha * 255.0f);
    ext::DrawRect4(rect, CRGBA(0, 0, 0, top), CRGBA(0, 0, 0, top),
                   CRGBA(0, 0, 0, bottom), CRGBA(0, 0, 0, bottom));
}

bool IsShown(char const* label) {
    return std::strlen(label) > 0 &&
           strcasecmp(label, "DUMMY") != 0;
}
} // namespace

// 0x389BFC. Base flags 4, no HID mapping; the title defaults
// to the GXT key "WAGER1" and only its first 7 bytes are
// written (TERAMATI).
CWidgetWager::CWidgetWager(char const* pszSprite,
                           WidgetPosition const& widgetPos)
    : CWidget(pszSprite, widgetPos, 4, HID_MAPPING_UNKNOWN) {
    std::strcpy(m_szTitle, "WAGER1");
    m_bExtraCell = false;
}

// 0x389D1C
void CWidgetWager::Update() {
    CWidget::Update();
    ManageAlpha();
}

// 0x389D40. Quirks (TERAMATI): the row count is the number of
// shown cells, but the text-shrink pass and the row rendering
// both walk the first count cells from the end, so a "DUMMY"
// or empty cell among them is still rendered (as a numeric
// row) while a shown cell past the count is dropped; the
// numeric form is chosen when the label is empty OR the text
// is "DUMMY"; "BJ_OR2" text renders "%d/%d" instead of a GXT
// lookup; with the extra cell on, the roulette widgets
// (58/59/60/61/184) are repositioned every Draw.
void CWidgetWager::Draw() {
    if (m_Color.a == 0)
        return;

    int32 count = 0;
    for (int32 i = 0; i < 4; i++) {
        if (IsShown(m_DataCell[i].m_szLabel))
            count++;
    }
    if (count == 0)
        return;

    float const rowHeight =
        (std::fabs(m_RectScreen.top - m_RectScreen.bottom) -
         (float)count) /
        5.25f;
    float const fAlpha = m_Color.a / 255.0f;

    CFont::SetBackground(0, 0);
    CFont::SetProportional(1);
    CFont::SetFontStyle(2);
    CFont::SetOrientation(1);
    ext::FontSetRightJustifyWrap(0.0f);
    CFont::SetEdge(0);
    CFont::SetDropColor(CRGBA(0, 0, 0, Alpha(fAlpha * 255.0f)));
    float textScale = rowHeight * 0.0175f;
    CFont::SetScale(textScale);

    // Shrink the shared text scale until every label and value
    // of the first count cells fits the row width.
    float const widthLimit =
        std::fabs(m_RectScreen.right - m_RectScreen.left) +
        std::fabs(m_RectScreen.right - m_RectScreen.left) *
            -0.0675f * 2.0f;
    for (int32 i = 0; i < count; i++) {
        SDataCell const& cell = m_DataCell[i];
        float width = ext::FontGetStringWidth(
            ext::TextGet(&ext::TheText, cell.m_szLabel), 1, 0);
        if (width > widthLimit) {
            textScale *= widthLimit / width;
            CFont::SetScale(textScale);
        }

        uint16* value;
        char buffer[256];
        uint16 gxt[256];
        if (std::strlen(cell.m_szLabel) > 0 &&
            strcasecmp(cell.m_szText, "DUMMY") != 0) {
            value = ext::TextGet(&ext::TheText, cell.m_szText);
        } else {
            std::sprintf(buffer,
                         cell.m_nColor == 1 ? "$~1~%d" : "%d",
                         cell.m_nIntegerValue0);
            ext::AsciiToGxtChar(buffer, gxt);
            value = gxt;
        }
        width = ext::FontGetStringWidth(value, 1, 0);
        if (width > widthLimit) {
            textScale *= widthLimit / width;
            CFont::SetScale(textScale);
        }
    }

    float rowTop = m_RectScreen.top;
    if (m_bExtraCell) {
        CRect const extra(m_RectScreen.left, m_RectScreen.top,
                          m_RectScreen.right,
                          m_RectScreen.top - rowHeight * 2.5f);
        DrawPanel(extra, fAlpha);
        rowTop = extra.bottom;

        float const size =
            std::fabs(extra.top - extra.bottom) * 0.425f;
        float const pad =
            std::fabs(extra.top - extra.bottom) * 0.05f;
        float const centreX = (extra.left + extra.right) * 0.5f;
        float const centreY = (extra.top + extra.bottom) * 0.5f;
        // WIDGET_ROULETTE_LEFT / RIGHT / UP / DOWN / SPIN.
        if (CWidget* w = CTouchInterface::m_pWidgets[60])
            w->SetScreenRect(CRect(extra.left + pad,
                                   centreY + size * 0.5f,
                                   extra.left + pad + size,
                                   centreY - size * 0.5f));
        if (CWidget* w = CTouchInterface::m_pWidgets[61])
            w->SetScreenRect(CRect(extra.right - pad - size,
                                   centreY + size * 0.5f,
                                   extra.right - pad,
                                   centreY - size * 0.5f));
        if (CWidget* w = CTouchInterface::m_pWidgets[58])
            w->SetScreenRect(CRect(centreX - size * 0.5f,
                                   extra.bottom + pad + size,
                                   centreX + size * 0.5f,
                                   extra.bottom + pad));
        if (CWidget* w = CTouchInterface::m_pWidgets[59])
            w->SetScreenRect(CRect(centreX - size * 0.5f,
                                   extra.top - pad,
                                   centreX + size * 0.5f,
                                   extra.top - pad - size));
        if (CWidget* w = CTouchInterface::m_pWidgets[184]) {
            float const half =
                std::fabs(extra.top - extra.bottom) * 0.85f *
                0.5f;
            w->SetScreenRect(CRect(centreX - half, centreY + half,
                                   centreX + half,
                                   centreY - half));
        }
    }

    for (int32 i = count - 1; i >= 0; i--) {
        SDataCell const& cell = m_DataCell[i];
        CRect const rect(m_RectScreen.left, rowTop,
                         m_RectScreen.right, rowTop - rowHeight);
        DrawPanel(rect, fAlpha);

        char buffer[256];
        uint16 gxt[256];
        uint16* bottom;
        if (std::strlen(cell.m_szLabel) > 0 &&
            strcasecmp(cell.m_szText, "DUMMY") != 0) {
            if (strcasecmp(cell.m_szText, "BJ_OR2") == 0) {
                std::sprintf(buffer, "%d/%d",
                             cell.m_nIntegerValue0,
                             cell.m_nIntegerValue1);
                ext::AsciiToGxtChar(buffer, gxt);
                bottom = gxt;
            } else {
                bottom = ext::TextGet(&ext::TheText, cell.m_szText);
            }
        } else {
            std::sprintf(buffer,
                         cell.m_nColor == 1 ? "$~1~%d" : "%d",
                         cell.m_nIntegerValue0);
            ext::AsciiToGxtChar(buffer, gxt);
            bottom = gxt;
        }
        RenderRowText(ext::TextGet(&ext::TheText, cell.m_szLabel),
                      bottom, rect, cell.m_nColor, fAlpha);
        rowTop -= rowHeight + 1.0f;
    }

    CRect const titleRect(m_RectScreen.left, rowTop,
                          m_RectScreen.right,
                          rowTop - rowHeight * 1.25f);
    DrawPanel(titleRect, fAlpha);
    RenderTitleText(titleRect, fAlpha);
}

// 0x38A52C. Colour index 1 is green (0,103,0), 2 is blue
// (93,142,190), anything else white; the bottom colour alpha
// is the colour's own alpha (255) times fAlpha (TERAMATI).
void CWidgetWager::RenderRowText(uint16* pGxtTop,
                                 uint16* pGxtBottom, CRect rectCell,
                                 int32 nColorIndex, float fAlpha) {
    CFont::SetColor(
        CRGBA(255, 255, 255, Alpha(fAlpha * 255.0f)));
    float const x = rectCell.left +
                    std::fabs(rectCell.right - rectCell.left) *
                        0.0675f;
    float const centreY = (rectCell.top + rectCell.bottom) * 0.5f;
    CFont::PrintString(
        x, centreY + ext::FontGetHeight(false) * -1.25f, pGxtTop);
    ext::RenderFontBuffer();

    CRGBA colour(255, 255, 255, 255);
    if (nColorIndex == 1)
        colour = CRGBA(0, 103, 0, 255);
    else if (nColorIndex == 2)
        colour = CRGBA(93, 142, 190, 255);
    CFont::SetColor(CRGBA(colour.r, colour.g, colour.b,
                          Alpha(colour.a * fAlpha)));
    CFont::PrintString(
        x, centreY + ext::FontGetHeight(false) * 0.25f,
        pGxtBottom);
    ext::RenderFontBuffer();
}

// 0x38A6C0. The title is looked up a second time for printing
// even if the first lookup returned null (quirk, TERAMATI).
void CWidgetWager::RenderTitleText(CRect rectCell, float fAlpha) {
    CFont::SetFontStyle(0);
    CFont::SetColor(
        CRGBA(255, 255, 255, Alpha(fAlpha * 255.0f)));
    float const scale =
        std::fabs(rectCell.top - rectCell.bottom) * 0.0325f;
    CFont::SetScale(scale);

    float const width = ext::FontGetStringWidth(
        ext::TextGet(&ext::TheText, m_szTitle), 1, 0);
    float const limit =
        std::fabs(rectCell.right - rectCell.left) * 0.875f;
    if (width > limit)
        CFont::SetScale(scale * (limit / width));

    float const x = rectCell.left +
                    std::fabs(rectCell.right - rectCell.left) *
                        0.0675f;
    float const y = (rectCell.top + rectCell.bottom) * 0.5f +
                    ext::FontGetHeight(false) * -0.5f;
    CFont::PrintString(x, y,
                       ext::TextGet(&ext::TheText, m_szTitle));
    ext::RenderFontBuffer();
}

// 0x38A7EC. nValue0 is the cell index (unsigned compare, so
// negative indices are ignored too); null strings become ""
// (TERAMATI).
void CWidgetWager::SetWidgetInfo2(int32 nValue0, int32 nValue1,
                                  int32 nValue2, int32 nValue3,
                                  char* pszText0, char* pszText1) {
    if ((uint32)nValue0 > 3)
        return;
    m_DataCell[nValue0] =
        SDataCell(pszText0 ? pszText0 : "",
                  pszText1 ? pszText1 : "", nValue1, nValue2,
                  nValue3);
}
