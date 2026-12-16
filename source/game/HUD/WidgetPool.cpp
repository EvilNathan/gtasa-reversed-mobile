#include "WidgetPool.h"

#include <cmath>
#include <cstring>
#include <strings.h>

// CWidgetPool, reversed from libGTASA.so arm64
// 0x37E784..0x37EDBC (locked SHA-256 12527bfd...). Status:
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

bool IsShown(char const* label) {
    return std::strlen(label) > 0 &&
           strcasecmp(label, "DUMMY") != 0;
}
} // namespace

// 0x37E784. Base flags 4, no HID mapping; both cells are
// default-constructed (TERAMATI).
CWidgetPool::CWidgetPool(char const* pszSprite,
                         WidgetPosition const& widgetPos)
    : CWidget(pszSprite, widgetPos, 4, HID_MAPPING_UNKNOWN) {}

// 0x37E7E0
void CWidgetPool::Update() {
    CWidget::Update();
    ManageAlpha();
}

// 0x37E804. Quirks (TERAMATI): the row height is always
// half the widget height minus 0.5, even when only one of
// the two cells is shown; the row count is the number of
// shown labels, but the text-shrink pass and the row
// rendering both walk the first count cells, so a "DUMMY"
// or empty cell among them is still rendered (label lookup
// included) while a shown cell past the count is dropped;
// the shrink limit is 42.5% of the row width when the
// cell's text is shown and 90% otherwise, applied to both
// the label and the text measurement; a row whose text is
// not shown prints only the label, centred in blue, and
// skips RenderFontBuffer (the two-column form flushes it);
// the integer fields of the cells are never read here.
void CWidgetPool::Draw() {
    if (m_Color.a == 0)
        return;

    int32 count = 0;
    for (int32 i = 0; i < 2; i++) {
        if (IsShown(m_DataCell[i].m_szLabel))
            count++;
    }
    if (count == 0)
        return;

    float const rowHeight =
        std::fabs(m_RectScreen.top - m_RectScreen.bottom) * 0.5f -
        0.5f;
    float const fAlpha = m_Color.a / 255.0f;
    uint8 const alpha = Alpha(fAlpha * 255.0f);

    CFont::SetBackground(0, 0);
    CFont::SetProportional(1);
    CFont::SetFontStyle(2);
    CFont::SetOrientation(1);
    ext::FontSetRightJustifyWrap(0.0f);
    CFont::SetEdge(0);
    CFont::SetDropColor(CRGBA(0, 0, 0, alpha));
    CFont::SetWrapx((float)ext::RsGlobal.maximumWidth);
    CFont::SetCentreSize((float)ext::RsGlobal.maximumWidth);
    float textScale = rowHeight * 0.0325f;
    CFont::SetScale(textScale);
    if (count < 1) // dead in the original (count checked above)
        return;

    // Shrink the shared text scale until the label and the
    // text of the first count cells fit the limit.
    float const width = std::fabs(m_RectScreen.right -
                                  m_RectScreen.left);
    for (int32 i = 0; i < count; i++) {
        SDataCell const& cell = m_DataCell[i];
        float const limit =
            width * (IsShown(cell.m_szText) ? 0.425f : 0.9f);
        if (IsShown(cell.m_szLabel)) {
            float const labelWidth = ext::FontGetStringWidth(
                ext::TextGet(&ext::TheText, cell.m_szLabel), 1, 0);
            if (labelWidth > limit) {
                textScale *= limit / labelWidth;
                CFont::SetScale(textScale);
            }
        }
        if (IsShown(cell.m_szText)) {
            float const textWidth = ext::FontGetStringWidth(
                ext::TextGet(&ext::TheText, cell.m_szText), 1, 0);
            if (textWidth > limit) {
                textScale *= limit / textWidth;
                CFont::SetScale(textScale);
            }
        }
    }

    // Black gradient rows stack upward from the bottom:
    // top corners at fAlpha*128, bottom at fAlpha*255, both
    // truncating (TERAMATI; the 128 comes from a fixed-point
    // fcvtzs with 7 fractional bits).
    uint8 const topAlpha = Alpha(fAlpha * 128.0f);
    float rowBottom = m_RectScreen.bottom;
    for (int32 i = 0; i < count; i++) {
        SDataCell const& cell = m_DataCell[i];
        CRect const rect(m_RectScreen.left, rowBottom + rowHeight,
                         m_RectScreen.right, rowBottom);
        ext::DrawRect4(rect, CRGBA(0, 0, 0, topAlpha),
                       CRGBA(0, 0, 0, topAlpha),
                       CRGBA(0, 0, 0, alpha), CRGBA(0, 0, 0, alpha));

        float const inset = width * 0.03f;
        if (IsShown(cell.m_szText)) {
            CFont::SetOrientation(1);
            CFont::SetColor(CRGBA(255, 255, 255, alpha));
            float const centreY =
                (rect.top + rect.bottom) * 0.5f +
                ext::FontGetHeight(false) * -0.5f;
            CFont::PrintString(
                rect.left + inset, centreY,
                ext::TextGet(&ext::TheText, cell.m_szLabel));
            CFont::SetOrientation(2);
            CFont::SetColor(CRGBA(93, 142, 190, alpha));
            CFont::PrintString(
                rect.right - inset, centreY,
                ext::TextGet(&ext::TheText, cell.m_szText));
            ext::RenderFontBuffer();
        } else {
            CFont::SetOrientation(0);
            CFont::SetColor(CRGBA(93, 142, 190, alpha));
            float const centreY =
                (rect.top + rect.bottom) * 0.5f +
                ext::FontGetHeight(false) * -0.5f;
            CFont::PrintString(
                (rect.left + rect.right) * 0.5f, centreY,
                ext::TextGet(&ext::TheText, cell.m_szLabel));
        }
        rowBottom += rowHeight + 1.0f;
    }
}

// 0x37ECD4. nValue0 is the cell index (unsigned compare, so
// negative indices are ignored too); null strings become
// "". Quirk (TERAMATI): nValue1..nValue3 are ignored, the
// cell's three integer fields are always stored as 0.
void CWidgetPool::SetWidgetInfo2(int32 nValue0, int32 /*nValue1*/,
                                 int32 /*nValue2*/,
                                 int32 /*nValue3*/, char* pszText0,
                                 char* pszText1) {
    if ((uint32)nValue0 > 1)
        return;
    m_DataCell[nValue0] =
        SDataCell(pszText0 ? pszText0 : "",
                  pszText1 ? pszText1 : "", 0, 0, 0);
}
