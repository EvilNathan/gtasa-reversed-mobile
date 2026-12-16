#include "WidgetRouletteSpin.h"

#include <cmath>
#include <cstdio>

// CWidgetRouletteSpin, reversed from libGTASA.so arm64
// 0x3874F8..0x3877F8 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original
// are kept and noted inline.

namespace ext { // external symbols, original mangled names
void SpriteDraw(CSprite2d* self, CRect const& rect,
                CRGBA const& colour)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA"); // 0x6ED6E0
void SetRightJustifyWrap(float wrap)
    asm("_ZN5CFont19SetRightJustifyWrapEf"); // 0x6CF0D0
float GetHeight(bool useRenderState)
    asm("_ZN5CFont9GetHeightEb"); // 0x6CCE5C
void AsciiToGxtChar(char const* ascii, uint16* gxt)
    asm("_Z14AsciiToGxtCharPKcPt"); // 0x6CBEF0
} // namespace ext

// 0x3874F8. No texture, position {0, 0, 10, 10}, flags 20
// (4|16, unnamed in Widget.h), no HID mapping; ball starts
// red ("roulred") with number 0 (TERAMATI).
CWidgetRouletteSpin::CWidgetRouletteSpin()
    : CWidget(nullptr, WidgetPosition(0.0f, 0.0f, 10.0f, 10.0f),
              20, HID_MAPPING_UNKNOWN),
      m_nBallNumber(0) {
    SetTexture(m_SpriteBallColor, (char*)"roulred", true);
}

// 0x387574. Base update, then alpha management; nothing
// else (TERAMATI).
void CWidgetRouletteSpin::Update() {
    CWidget::Update();
    ManageAlpha();
}

// 0x387598. Ball sprite over the screen rect tinted with
// m_Color, then the ball number centred in white. Quirks
// (TERAMATI): the early-out tests only the alpha byte; the
// font scale is 0.0175 * |top - bottom|; the text y is the
// rect centre minus half the font height (GetHeight(false)),
// computed as fmadd in the original.
void CWidgetRouletteSpin::Draw() {
    if (m_Color.a == 0)
        return;

    ext::SpriteDraw(&m_SpriteBallColor, m_RectScreen, m_Color);

    CFont::SetBackground(0, 0);
    CFont::SetProportional(1);
    CFont::SetFontStyle(2);
    CFont::SetOrientation(0);
    ext::SetRightJustifyWrap(0.0f);
    CFont::SetEdge(0);
    CFont::SetColor(CRGBA(255, 255, 255, m_Color.a));
    CFont::SetScale(std::fabs(m_RectScreen.top -
                              m_RectScreen.bottom) *
                    0.0175f);

    // Buffer sizes INFERENSI from the stack frame (gxt at
    // sp+0, CRGBA at sp+0x200, text at sp+0x208, frame
    // 0x310): 256 uint16 / 256 char.
    char text[256];
    uint16 gxt[256];
    std::sprintf(text, "%d", m_nBallNumber);
    ext::AsciiToGxtChar(text, gxt);

    float const centreX =
        (m_RectScreen.left + m_RectScreen.right) * 0.5f;
    float const y = (m_RectScreen.top + m_RectScreen.bottom) *
                        0.5f -
                    ext::GetHeight(false) * 0.5f;
    CFont::PrintString(centreX, y, gxt);
}

// 0x3876DC. a selects the ball colour (1 black, 2 red,
// 3 green; any other value, NaN included, leaves the sprite
// alone) and b is truncated into the ball number. The three
// tests are separate ifs in the original, not else-if
// (TERAMATI).
void CWidgetRouletteSpin::SetWidgetValue2(float a, float b) {
    if (a == 1.0f)
        SetTexture(m_SpriteBallColor, (char*)"roulbla", true);
    if (a == 2.0f)
        SetTexture(m_SpriteBallColor, (char*)"roulred", true);
    if (a == 3.0f)
        SetTexture(m_SpriteBallColor, (char*)"roulgre", true);
    m_nBallNumber = (int32)b;
}
