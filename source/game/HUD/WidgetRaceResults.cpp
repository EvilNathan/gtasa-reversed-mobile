#include "WidgetRaceResults.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <strings.h>

// CWidgetRaceResults, reversed from libGTASA.so arm64
// 0x37EDBC..0x37F71C (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original
// are kept and noted inline.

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
// RsGlobal: only maximumWidth at +8 is touched (TERAMATI).
struct RsGlobalType {
    char pad0[8];
    int32 maximumWidth; // +0x08
};
extern RsGlobalType RsGlobal asm("RsGlobal");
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

// 0x37EDBC. Base flags 4, no HID mapping; the title defaults
// to the GXT key "WTF" (TERAMATI) and the five cells are
// default-constructed.
CWidgetRaceResults::CWidgetRaceResults(
    char const* pszSprite, WidgetPosition const& widgetPos)
    : CWidget(pszSprite, widgetPos, 4, HID_MAPPING_UNKNOWN) {
    std::strcpy(m_szTitle, "WTF");
}

// 0x37EE54
void CWidgetRaceResults::Update() {
    CWidget::Update();
    ManageAlpha();
}

// 0x37EE78. The title panel (1.5 rows tall) is drawn first
// at the bottom, then the rows stack upward from it.
// Quirks (TERAMATI): the row height always divides by 6.5
// (5 rows + 1.5 title) even when fewer rows are shown; the
// row count is the number of shown cells, but the
// text-shrink pass and the row rendering both walk the
// first count cells, so a "DUMMY" or empty cell among them
// is still rendered (label lookup included) while a shown
// cell past the count is dropped; the shrink pass measures
// the value in its plain/money form even when the row
// renders as a time; m_szText is never read here; the value
// strings are sprintf'd unbounded into a stack buffer (size
// INFERENSI, 256); RenderFontBuffer runs once per row,
// after the value only.
void CWidgetRaceResults::Draw() {
    if (m_Color.a == 0)
        return;

    int32 count = 0;
    for (int32 i = 0; i < 5; i++) {
        if (IsShown(m_DataCell[i].m_szLabel))
            count++;
    }
    if (count == 0)
        return;

    float const rowHeight =
        (std::fabs(m_RectScreen.top - m_RectScreen.bottom) -
         (float)count) /
        6.5f;
    float const fAlpha = m_Color.a / 255.0f;

    CFont::SetBackground(0, 0);
    CFont::SetProportional(1);
    CFont::SetOrientation(1);
    ext::FontSetRightJustifyWrap(0.0f);
    CFont::SetEdge(0);
    CFont::SetDropColor(CRGBA(0, 0, 0, Alpha(fAlpha * 255.0f)));
    CFont::SetWrapx((float)ext::RsGlobal.maximumWidth);

    CRect const titleRect(m_RectScreen.left,
                          m_RectScreen.bottom + rowHeight * 1.5f,
                          m_RectScreen.right, m_RectScreen.bottom);
    DrawPanel(titleRect, fAlpha);
    RenderTitleText(titleRect, fAlpha);

    CFont::SetFontStyle(2);
    float textScale = rowHeight * 0.021f;
    CFont::SetScale(textScale);
    if (count < 1) // dead in the original (count checked above)
        return;

    // Shrink the shared text scale until every label (62.5%
    // of the row width) and value (25%) of the first count
    // cells fits.
    float const width = std::fabs(m_RectScreen.right -
                                  m_RectScreen.left);
    for (int32 i = 0; i < count; i++) {
        SDataCell const& cell = m_DataCell[i];
        if (IsShown(cell.m_szLabel)) {
            float const labelWidth = ext::FontGetStringWidth(
                ext::TextGet(&ext::TheText, cell.m_szLabel), 1, 0);
            float const limit = width * 0.625f;
            if (labelWidth > limit) {
                textScale *= limit / labelWidth;
                CFont::SetScale(textScale);
            }
        }

        char buffer[256];
        uint16 gxt[256]; // 0x200-byte stack buffer (TERAMATI)
        std::sprintf(buffer,
                     cell.m_nColor == 1 ? "$~1~%d" : "%d",
                     cell.m_nIntegerValue0);
        ext::AsciiToGxtChar(buffer, gxt);
        float const valueWidth =
            ext::FontGetStringWidth(gxt, 1, 0);
        float const limit = width * 0.25f;
        if (valueWidth > limit) {
            textScale *= limit / valueWidth;
            CFont::SetScale(textScale);
        }
    }

    float rowBottom = titleRect.top + 1.0f;
    for (int32 i = 0; i < count; i++) {
        SDataCell const& cell = m_DataCell[i];
        CRect const rect(m_RectScreen.left, rowBottom + rowHeight,
                         m_RectScreen.right, rowBottom);
        DrawPanel(rect, fAlpha);

        float const inset = width * 0.03f;
        float const centreY = (rect.top + rect.bottom) * 0.5f;
        CFont::SetOrientation(1);
        CFont::SetColor(
            CRGBA(255, 255, 255, Alpha(fAlpha * 255.0f)));
        CFont::PrintString(
            rect.left + inset,
            centreY + ext::FontGetHeight(false) * -0.5f,
            ext::TextGet(&ext::TheText, cell.m_szLabel));

        // Colour 1 is green money; anything else is blue,
        // as a time (m_nIntegerValue1 == 1) or a plain
        // number (TERAMATI).
        char buffer[256];
        if (cell.m_nColor == 1) {
            CFont::SetColor(
                CRGBA(0, 103, 0, Alpha(fAlpha * 255.0f)));
            std::sprintf(buffer, "$~1~%d", cell.m_nIntegerValue0);
        } else if (cell.m_nIntegerValue1 == 1) {
            CFont::SetColor(
                CRGBA(93, 142, 190, Alpha(fAlpha * 255.0f)));
            std::sprintf(buffer, "%d:%.2d",
                         cell.m_nIntegerValue0 / 60,
                         cell.m_nIntegerValue0 % 60);
        } else {
            CFont::SetColor(
                CRGBA(93, 142, 190, Alpha(fAlpha * 255.0f)));
            std::sprintf(buffer, "%d", cell.m_nIntegerValue0);
        }
        uint16 gxt[256];
        ext::AsciiToGxtChar(buffer, gxt);
        CFont::SetOrientation(2);
        CFont::PrintString(
            rect.right - inset,
            centreY + ext::FontGetHeight(false) * -0.5f, gxt);
        ext::RenderFontBuffer();
        rowBottom += rowHeight + 1.0f;
    }
}

// 0x37F4EC. Centred title (orientation 0); the title is
// looked up a second time for printing even if the first
// lookup returned null (quirk, TERAMATI).
void CWidgetRaceResults::RenderTitleText(CRect rectCell,
                                        float fAlpha) {
    CFont::SetOrientation(0);
    CFont::SetFontStyle(0);
    CFont::SetColor(CRGBA(255, 255, 255, Alpha(fAlpha * 255.0f)));
    float const scale =
        std::fabs(rectCell.top - rectCell.bottom) * 0.0325f;
    CFont::SetScale(scale);

    float const width = ext::FontGetStringWidth(
        ext::TextGet(&ext::TheText, m_szTitle), 1, 0);
    float const limit =
        std::fabs(rectCell.right - rectCell.left) * 0.875f;
    if (width > limit)
        CFont::SetScale(scale * (limit / width));

    float const x = (rectCell.left + rectCell.right) * 0.5f;
    float const y = (rectCell.top + rectCell.bottom) * 0.5f +
                    ext::FontGetHeight(false) * -0.5f;
    CFont::PrintString(x, y,
                       ext::TextGet(&ext::TheText, m_szTitle));
    ext::RenderFontBuffer();
}

// 0x37F61C. nValue0 is the cell index (unsigned compare, so
// negative indices are ignored too); null strings become ""
// (TERAMATI).
void CWidgetRaceResults::SetWidgetInfo2(int32 nValue0,
                                       int32 nValue1,
                                       int32 nValue2,
                                       int32 nValue3,
                                       char* pszText0,
                                       char* pszText1) {
    if ((uint32)nValue0 > 4)
        return;
    m_DataCell[nValue0] =
        SDataCell(pszText0 ? pszText0 : "",
                  pszText1 ? pszText1 : "", nValue1, nValue2,
                  nValue3);
}
