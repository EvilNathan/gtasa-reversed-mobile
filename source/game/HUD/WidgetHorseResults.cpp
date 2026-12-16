#include "WidgetHorseResults.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <strings.h>

// CWidgetHorseResults, reversed from libGTASA.so arm64
// 0x3781FC..0x378C34 (locked SHA-256 12527bfd...). Status:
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
void GxtCharStrcpy(uint16* dst, uint16 const* src)
    asm("_Z13GxtCharStrcpyPtPKt");
void GxtCharStrcat(uint16* dst, uint16* src)
    asm("_Z13GxtCharStrcatPtS_");
void InsertNumberInString(uint16* src, int32 n0, int32 n1,
                          int32 n2, int32 n3, int32 n4, int32 n5,
                          uint16* dst)
    asm("_ZN9CMessages20InsertNumberInStringEPtiiiiiiS0_");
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

// Inner square colour for rows 1..5, keyed by
// m_nIntegerValue0 (TERAMATI); any other value keeps the
// panel's top colour, black at fAlpha*128 (quirk).
CRGBA InnerColour(int32 value, uint8 alpha128, uint8 alpha255) {
    switch (value) {
    case 0: return CRGBA(42, 96, 228, alpha255);
    case 1: return CRGBA(209, 116, 116, alpha255);
    case 2: return CRGBA(222, 185, 103, alpha255);
    case 3: return CRGBA(133, 65, 190, alpha255);
    case 4: return CRGBA(65, 190, 151, alpha255);
    default: return CRGBA(0, 0, 0, alpha128);
    }
}
} // namespace

// 0x3781FC. Base flags 20, no HID mapping; the seven cells
// are default-constructed (TERAMATI).
CWidgetHorseResults::CWidgetHorseResults(
    char const* pszSprite, WidgetPosition const& widgetPos)
    : CWidget(pszSprite, widgetPos, 20, HID_MAPPING_UNKNOWN) {}

// 0x3782B4
void CWidgetHorseResults::Update() {
    CWidget::Update();
    ManageAlpha();
}

// 0x3782D8. Rows stack upward from m_RectScreen.bottom;
// rows 0 and 6 are 1.5 rows tall and carry a centred
// "<label>~g~ <DOLLAR><value>" line at 1.5x text scale,
// rows 1..5 carry a coloured inner square, the label, and
// an ordinal (FIRST/SECOND/THIRD/NTH 4/NTH 5) at the right.
// Quirks (TERAMATI): nothing is drawn unless ALL seven
// cells are shown (count != 7 returns); the shrink pass
// only measures labels (62.5% of the row width), never the
// ordinal/value text; m_szText, m_nIntegerValue1 and
// m_nColor are never read — m_nIntegerValue0 doubles as
// the inner-square colour index (rows 1..5) and the dollar
// amount (rows 0/6); the value is sprintf'd unbounded into
// a stack buffer (size INFERENSI, 256); RenderFontBuffer
// runs once per row, after the last print.
void CWidgetHorseResults::Draw() {
    if (m_Color.a == 0)
        return;

    int32 count = 0;
    for (int32 i = 0; i < 7; i++) {
        if (IsShown(m_DataCell[i].m_szLabel))
            count++;
    }
    if (count != 7)
        return;

    float const rowHeight =
        (std::fabs(m_RectScreen.top - m_RectScreen.bottom) -
         6.0f) *
        0.125f;
    float const fAlpha = m_Color.a / 255.0f;
    uint8 const alpha128 = Alpha(fAlpha * 128.0f);
    uint8 const alpha255 = Alpha(fAlpha * 255.0f);
    float const width =
        std::fabs(m_RectScreen.right - m_RectScreen.left);

    CFont::SetBackground(0, 0);
    CFont::SetProportional(1);
    CFont::SetOrientation(1);
    ext::FontSetRightJustifyWrap(0.0f);
    CFont::SetEdge(0);
    CFont::SetDropColor(CRGBA(0, 0, 0, alpha255));
    CFont::SetWrapx((float)ext::RsGlobal.maximumWidth);
    CFont::SetFontStyle(2);

    float textScale = rowHeight * 0.021f;
    CFont::SetScale(textScale);
    for (int32 i = 0; i < 7; i++) {
        SDataCell const& cell = m_DataCell[i];
        if (!IsShown(cell.m_szLabel))
            continue;
        float const labelWidth = ext::FontGetStringWidth(
            ext::TextGet(&ext::TheText, cell.m_szLabel), 1, 0);
        float const limit = width * 0.625f;
        if (labelWidth > limit) {
            textScale *= limit / labelWidth;
            CFont::SetScale(textScale);
        }
    }

    float rowBottom = m_RectScreen.bottom;
    for (int32 i = 0; i < 7; i++) {
        SDataCell const& cell = m_DataCell[i];
        bool const titleRow = (i == 0 || i == 6);
        float const height =
            titleRow ? rowHeight * 1.5f : rowHeight;
        CRect const rect(m_RectScreen.left, rowBottom + height,
                         m_RectScreen.right, rowBottom);
        // Black gradient panel: top corners at fAlpha*128,
        // bottom corners at fAlpha*255 (TERAMATI).
        ext::DrawRect4(rect, CRGBA(0, 0, 0, alpha128),
                       CRGBA(0, 0, 0, alpha128),
                       CRGBA(0, 0, 0, alpha255),
                       CRGBA(0, 0, 0, alpha255));
        // GetHeight is re-queried for every print in the
        // original (TERAMATI).
        auto centreY = [&]() {
            return (rect.top + rect.bottom) * 0.5f +
                   ext::FontGetHeight(false) * -0.5f;
        };

        if (!titleRow) {
            float const rectHeight =
                std::fabs(rect.top - rect.bottom);
            float const inset = rectHeight * 0.15f;
            CRect const inner(rect.left + inset,
                              rect.top - inset,
                              rect.left + rectHeight - inset,
                              rect.bottom + inset);
            CSprite2d::DrawRect(
                inner, InnerColour(cell.m_nIntegerValue0,
                                   alpha128, alpha255));

            CFont::SetScale(textScale);
            CFont::SetOrientation(1);
            CFont::SetColor(CRGBA(255, 255, 255, alpha255));
            CFont::PrintString(
                inner.right + width * 0.03f, centreY(),
                ext::TextGet(&ext::TheText, cell.m_szLabel));

            uint16 gxt[256]; // 0x200-byte stack buffer
                             // (TERAMATI)
            switch (i) {
            case 1:
                ext::GxtCharStrcpy(
                    gxt, ext::TextGet(&ext::TheText, "FIRST"));
                break;
            case 2:
                ext::GxtCharStrcpy(
                    gxt, ext::TextGet(&ext::TheText, "SECOND"));
                break;
            case 3:
                ext::GxtCharStrcpy(
                    gxt, ext::TextGet(&ext::TheText, "THIRD"));
                break;
            default: // rows 4 and 5
                ext::InsertNumberInString(
                    ext::TextGet(&ext::TheText, "NTH"), i, -1, -1,
                    -1, -1, -1, gxt);
                break;
            }
            CFont::SetOrientation(2);
            CFont::PrintString(rect.right + width * -0.03f,
                               centreY(), gxt);
        } else {
            uint16 gxt[256];
            uint16 tmp[256];
            ext::GxtCharStrcpy(
                gxt, ext::TextGet(&ext::TheText, cell.m_szLabel));
            ext::AsciiToGxtChar("~g~ ", tmp);
            ext::GxtCharStrcat(gxt, tmp);
            ext::GxtCharStrcat(
                gxt, ext::TextGet(&ext::TheText, "DOLLAR"));
            char buffer[256];
            std::sprintf(buffer, "%d", cell.m_nIntegerValue0);
            ext::AsciiToGxtChar(buffer, tmp);
            ext::GxtCharStrcat(gxt, tmp);

            CFont::SetScale(textScale * 1.5f);
            CFont::SetColor(CRGBA(255, 255, 255, alpha255));
            CFont::SetOrientation(0);
            CFont::PrintString(
                (rect.left + rect.right) * 0.5f, centreY(), gxt);
        }
        ext::RenderFontBuffer();
        rowBottom += height + 1.0f;
    }
}

// 0x378B34. nValue0 is the cell index (unsigned compare, so
// negative indices are ignored too); null strings become ""
// (TERAMATI).
void CWidgetHorseResults::SetWidgetInfo2(int32 nValue0,
                                        int32 nValue1,
                                        int32 nValue2,
                                        int32 nValue3,
                                        char* pszText0,
                                        char* pszText1) {
    if ((uint32)nValue0 > 6)
        return;
    m_DataCell[nValue0] =
        SDataCell(pszText0 ? pszText0 : "",
                  pszText1 ? pszText1 : "", nValue1, nValue2,
                  nValue3);
}
