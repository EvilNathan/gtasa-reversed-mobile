#include "WidgetListText.h"

#include <cmath>
#include <cstdio>

// CWidgetListText, reversed from libGTASA.so arm64
// 0x37BD2C..0x37C1C4 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original are
// kept and noted inline.

namespace ext { // external symbols, original mangled names
void RenderFontBuffer()
    asm("_ZN5CFont16RenderFontBufferEv"); // 0x6CCEA0
float FontGetHeight(bool useRenderState)
    asm("_ZN5CFont9GetHeightEb"); // 0x6CCE5C
float FontGetCharacterSize(uint16 ch, bool useRenderState)
    asm("_ZN5CFont16GetCharacterSizeEtb"); // 0x6CC080
extern char TheText asm("TheText");        // 0xCA0888
uint16* TextGet(void* self, char const* key)
    asm("_ZN5CText3GetEPKc"); // 0x66DB9C
uint16* GxtCharStrcpy(uint16* dst, uint16 const* src)
    asm("_Z13GxtCharStrcpyPtPKt");

// RsGlobal (0xC9B320): only the screen size fields are claimed.
struct RsGlobalType {
    uint8 pad00[8];
    int32 maximumWidth;  // 0x08
    int32 maximumHeight; // 0x0C
};
extern RsGlobalType RsGlobal asm("RsGlobal");
} // namespace ext

float CWidgetListText::m_fLastScroll;

// 0x37BD2C. Quirk (TERAMATI): the scroll position is restored
// from the static m_fLastScroll shared by all instances, so a
// freshly created list starts where the last updated one left
// off; m_fTextScale is derived from the new row height.
CWidgetListText::CWidgetListText(char const* pszSprite,
                                 WidgetPosition const& WidgetPos,
                                 char const** pszEntries,
                                 int32 nNumEntries,
                                 bool bAlphabetize, bool bLocalize,
                                 bool bShowNumbers)
    : CWidgetList(pszSprite, WidgetPos, pszEntries, nNumEntries,
                  bAlphabetize, bLocalize, bShowNumbers) {
    m_fRowHeight = ext::RsGlobal.maximumHeight / 448.0f * 22.0f;
    m_fScroll = m_fLastScroll;
    m_fTextScale = m_fRowHeight * 0.045f;
}

// 0x37BDC8
void CWidgetListText::Update() {
    CWidgetList::Update();
    m_fLastScroll = m_fScroll;
}

// 0x37BE00. The font state is reset inside the row loop, not
// once before it (quirk, TERAMATI). A localized entry whose
// lookup returns null is passed straight to GxtCharStrcpy with
// no null check (quirk, TERAMATI). Buffer sizes are INFERENSI
// from the stack frame layout.
void CWidgetListText::Draw() {
    CWidgetList::Draw();
    SetScissor(m_RectScissor);

    for (int32 i = 0; i < m_nEntries; i++) {
        float const rowBottom =
            m_RectClient.bottom + m_fRowHeight * i;
        if (rowBottom <=
                m_RectScreen.bottom - m_fRowHeight + 2.0f ||
            m_RectClient.bottom + m_fRowHeight * (i + 1) >=
                m_RectScreen.top + m_fRowHeight - 2.0f)
            continue;
        float const fade = GetAlphaAtIndex(i);

        CFont::SetWrapx((float)ext::RsGlobal.maximumWidth);
        CFont::SetFontStyle(1);
        CFont::SetBackground(0, 0);
        CFont::SetScale(m_fTextScale);
        CFont::SetOrientation(1);
        // As in the original: divided and re-multiplied by 640.
        CFont::SetCentreSize(ext::RsGlobal.maximumWidth / 640.0f *
                             640.0f);
        CFont::SetProportional(1);
        // Truncating float->int alpha, no clamping (TERAMATI).
        CFont::SetColor(CRGBA(255, 255, 255,
                              (uint8)(int32)(fade * m_Color.a)));
        CFont::SetDropColor(CRGBA(0, 0, 0,
                                  (uint8)(int32)(fade * m_Color.a)));
        CFont::SetEdge(0);

        // Number column width: three '9' glyphs, but never
        // below 30 when that is narrower (quirk, TERAMATI: the
        // comparison is against 10, the fallback is 30).
        float const numberWidthRaw =
            ext::FontGetCharacterSize('9', false) * 3.0f;
        float const numberWidth =
            numberWidthRaw < 10.0f ? 30.0f : numberWidthRaw;

        float const clientWidth =
            std::fabs(m_RectClient.right - m_RectClient.left);
        ShrinkTextToFit((m_bShowNumbers
                             ? clientWidth - numberWidth
                             : clientWidth) -
                        2.0f);

        uint16 text[128];
        if (m_bLocalize)
            ext::GxtCharStrcpy(
                text, ext::TextGet(&ext::TheText,
                                   m_ItemData[i].m_szItemName));
        else
            AsciiToGxtChar(m_ItemData[i].m_szItemName, text);

        float const textY = rowBottom + m_fRowHeight * 0.5f -
                            ext::FontGetHeight(false) * 0.5f;
        float textX = m_RectClient.left + 1.0f;
        if (m_bShowNumbers) {
            char numberAscii[16];
            uint16 number[16];
            // The trailing newline is as in the original
            // (quirk, TERAMATI).
            std::sprintf(numberAscii, "%d\n", i + 1);
            AsciiToGxtChar(numberAscii, number);
            CFont::PrintString(textX, textY, number);
            textX += numberWidth;
        }
        CFont::PrintString(textX, textY, text);
    }

    ext::RenderFontBuffer();
    CRect empty(0.0f, 0.0f, 0.0f, 0.0f);
    SetScissor(empty);
}
