#include "WidgetButtonSchool.h"

#include <cmath>
#include <cstring>

// CWidgetButtonSchool, reversed from libGTASA.so arm64
// 0x374FA8..0x37520C (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original are
// kept and noted inline.

namespace ext { // external symbols, original mangled names
// CFont methods Widget.h's minimal CFont lacks (TERAMATI
// mangling: bool=b, uint8=h).
float FontGetHeight(bool useRenderState)
    asm("_ZN5CFont9GetHeightEb");            // 0x6CCE5C
float FontGetStringWidth(uint16* text, uint8 wholeString,
                         uint8 script)
    asm("_ZN5CFont14GetStringWidthEPthh");   // 0x6CE760
extern char TheText asm("TheText");          // 0xCA0888
uint16* TextGet(void* self, char const* key)
    asm("_ZN5CText3GetEPKc");                // 0x66DB9C
} // namespace ext

// 0x374FA8. Button flags are hardcoded to
// BUTTON_FLAGS_TURNS_RED (1, TERAMATI); widgetFlags and
// mapping pass through to CWidgetButton (which forces
// CIRCULAR|PRESERVE_ASPECT on top), then CIRCULAR is cleared
// back off m_nFlags unconditionally, whatever the caller
// passed (TERAMATI quirk; net effect: PRESERVE_ASPECT forced
// on, CIRCULAR forced off). A null text becomes "". The copy
// is an unbounded strcpy into the 256-byte m_szText
// (TERAMATI quirk). m_fFadeRate is set to 2560.0f (TERAMATI;
// far above the usual fade rates, so alpha snaps).
CWidgetButtonSchool::CWidgetButtonSchool(
    char const* textureName, WidgetPosition const& pos,
    char const* text, int32 widgetFlags, HIDMapping mapping)
    : CWidgetButton(textureName, pos, BUTTON_FLAGS_TURNS_RED,
                    (uint32)widgetFlags, mapping) {
    std::strcpy(m_szText, text ? text : "");
    m_fFadeRate = 2560.0f;
    m_nFlags &= ~WIDGET_FLAG_CIRCULAR;
}

// 0x37500C. The base button draws first; the school text is
// then drawn over it, but only at non-zero alpha with a
// non-empty m_szText (TERAMATI). Font state is hardcoded:
// background off, proportional on, style 2, orientation 0,
// edge 0, black drop colour at the widget alpha. The text
// colour is red (255,0,0) while touched, white otherwise,
// alpha re-read after IsTouched (TERAMATI). Scale starts at
// 1% of the rect height (double multiply, TERAMATI) and is
// shrunk so the string fits 65% of the rect width. The
// string is centred horizontally; vertically its baseline
// sits at the rect centre minus half the font height
// (TERAMATI). CText::Get is called twice, once for the width
// and once for printing (TERAMATI quirk).
void CWidgetButtonSchool::Draw() {
    CWidgetButton::Draw();
    if (m_Color.a == 0)
        return;
    if (std::strlen(m_szText) == 0)
        return;
    CFont::SetBackground(0, 0);
    CFont::SetProportional(1);
    CFont::SetFontStyle(2);
    CFont::SetOrientation(0);
    CFont::SetEdge(0);
    CFont::SetDropColor(CRGBA(0, 0, 0, m_Color.a));
    if (IsTouched(nullptr))
        CFont::SetColor(CRGBA(255, 0, 0, m_Color.a));
    else
        CFont::SetColor(CRGBA(255, 255, 255, m_Color.a));
    float scale = (float)((double)std::fabs(m_RectScreen.top -
                                            m_RectScreen.bottom) *
                          0.01);
    CFont::SetScale(scale);
    float width = ext::FontGetStringWidth(
        ext::TextGet(&ext::TheText, m_szText), 1, 0);
    float maxWidth =
        std::fabs(m_RectScreen.right - m_RectScreen.left) *
        0.65f;
    if (width > maxWidth)
        CFont::SetScale(maxWidth / width * scale);
    float centreX =
        (m_RectScreen.left + m_RectScreen.right) * 0.5f;
    float y = (m_RectScreen.top + m_RectScreen.bottom) * 0.5f +
              ext::FontGetHeight(false) * -0.5f;
    CFont::PrintString(centreX, y,
                       ext::TextGet(&ext::TheText, m_szText));
}
