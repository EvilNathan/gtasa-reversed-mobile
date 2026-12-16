#include "WidgetRacing.h"

#include <cmath>
#include <cstdio>

// CWidgetRacing, reversed from libGTASA.so arm64
// 0x37F71C..0x37FCE0 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original are
// kept and noted inline.

namespace ext { // external symbols, original mangled names
void RenderFontBuffer()
    asm("_ZN5CFont16RenderFontBufferEv");
float FontGetHeight(bool useRenderState)
    asm("_ZN5CFont9GetHeightEb");
float FontGetStringWidth(uint16* text, uint8 wholeString,
                         uint8 script)
    asm("_ZN5CFont14GetStringWidthEPthh");
void FontSetRightJustifyWrap(float wrap)
    asm("_ZN5CFont19SetRightJustifyWrapEf");
void DrawRect4(CRect const& rect, CRGBA const& c1, CRGBA const& c2,
               CRGBA const& c3, CRGBA const& c4)
    asm("_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBAS5_S5_S5_");
extern char TheText asm("TheText");
uint16* TextGet(void* self, char const* key)
    asm("_ZN5CText3GetEPKc");
void AsciiToGxtChar(char const* ascii, uint16* gxt)
    asm("_Z14AsciiToGxtCharPKcPt");
extern uint8 bDrawingVitalStats
    asm("_ZN4CHud18bDrawingVitalStatsE");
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
} // namespace

// 0x37F71C. Base flags 0, no HID mapping; all five counters
// start at 0 (TERAMATI).
CWidgetRacing::CWidgetRacing(char const* pszSprite,
                             WidgetPosition const& widgetPos)
    : CWidget(pszSprite, widgetPos, 0, HID_MAPPING_UNKNOWN),
      m_nPlace(0), m_nOpponents(0), m_nCurrentLap(0),
      m_nMaxLaps(0), m_nTimeInSeconds(0) {}

// 0x37F760. Quirk (TERAMATI): while vital stats are being
// drawn the widget disables itself every Update and nothing
// here ever re-enables it.
void CWidgetRacing::Update() {
    if (ext::bDrawingVitalStats)
        SetEnabled(false);
    CWidget::Update();
    ManageAlpha();
}

// 0x37F7A4. Rows stack upward from the bottom of the screen
// rect: place, then lap (only when m_nMaxLaps != 0), then
// time. Quirks (TERAMATI): the row height always divides by
// 3 even when only 2 rows are drawn; the text-shrink pass
// measures all three labels (RAC_PTN/RAC_LAP/RAC_TIM) and
// shrinks cumulatively even when the lap row is not drawn;
// the value strings are sprintf'd unbounded into a stack
// buffer (size INFERENSI, 256).
void CWidgetRacing::Draw() {
    if (m_Color.a == 0)
        return;

    float const rowHeight =
        (std::fabs(m_RectScreen.top - m_RectScreen.bottom) -
         2.0f) /
        3.0f;
    int32 const rowCount = m_nMaxLaps != 0 ? 3 : 2;
    float const fAlpha = m_Color.a / 255.0f;

    CFont::SetBackground(0, 0);
    CFont::SetProportional(1);
    CFont::SetFontStyle(2);
    CFont::SetOrientation(1);
    ext::FontSetRightJustifyWrap(0.0f);
    CFont::SetEdge(0);
    uint8 const alpha255 = Alpha(fAlpha * 255.0f);
    CFont::SetColor(CRGBA(255, 255, 255, alpha255));
    CFont::SetDropColor(CRGBA(0, 0, 0, alpha255));
    CFont::SetWrapx((float)ext::RsGlobal.maximumWidth);

    float textScale = rowHeight * 0.0325f;
    CFont::SetScale(textScale);
    float const widthLimit =
        std::fabs(m_RectScreen.right - m_RectScreen.left) *
        0.6125f;
    char const* const labelKeys[3] = {"RAC_PTN", "RAC_LAP",
                                      "RAC_TIM"};
    for (int32 i = 0; i < 3; i++) {
        float const width = ext::FontGetStringWidth(
            ext::TextGet(&ext::TheText, labelKeys[i]), 1, 0);
        if (width > widthLimit) {
            textScale *= widthLimit / width;
            CFont::SetScale(textScale);
        }
    }

    // Top corners at fAlpha*128, bottom at fAlpha*255, both
    // truncating (TERAMATI; the 128 comes from a fixed-point
    // fcvtzs with 7 fractional bits).
    uint8 const alpha128 = Alpha(fAlpha * 128.0f);
    float rowBottom = m_RectScreen.bottom;
    for (int32 i = 0; i < rowCount; i++) {
        CRect const rect(m_RectScreen.left,
                         rowBottom + rowHeight,
                         m_RectScreen.right, rowBottom);
        ext::DrawRect4(rect, CRGBA(0, 0, 0, alpha128),
                       CRGBA(0, 0, 0, alpha128),
                       CRGBA(0, 0, 0, alpha255),
                       CRGBA(0, 0, 0, alpha255));

        char buffer[256];
        char const* labelKey;
        if (i == rowCount - 1) { // time row is always last
            std::sprintf(buffer, "%d:%.2d",
                         m_nTimeInSeconds / 60,
                         m_nTimeInSeconds % 60);
            labelKey = "RAC_TIM";
        } else if (i == 1) { // lap row, only with max laps
            std::sprintf(buffer, "~f~%d~w~/%d", m_nCurrentLap,
                         m_nMaxLaps);
            labelKey = "RAC_LAP";
        } else { // place row
            std::sprintf(buffer, "~f~%d~w~/%d", m_nPlace,
                         m_nOpponents);
            labelKey = "RAC_PTN";
        }
        RenderRowText(labelKey, rect, buffer, textScale);
        rowBottom += rowHeight + 1.0f;
    }
}

// 0x37FB60. Label left-justified (orientation 1), value
// right-justified (orientation 2, left set afterwards); both
// share the vertical centre minus half the font height. The
// value shrinks the scale if wider than 27.5% of the cell;
// the shrunk scale is not restored here (the next row's
// RenderRowText re-sets it, TERAMATI). RenderFontBuffer runs
// once, after the value only.
void CWidgetRacing::RenderRowText(char const* pszLabelKey,
                                  CRect rectCell,
                                  char const* pszValue,
                                  float fScale) {
    CFont::SetScale(fScale);
    CFont::SetOrientation(1);

    float const width =
        std::fabs(rectCell.right - rectCell.left);
    float const inset = width * 0.03f;
    float const centreY = (rectCell.top + rectCell.bottom) * 0.5f;
    float const y =
        centreY + ext::FontGetHeight(false) * -0.5f;
    CFont::PrintString(rectCell.left + inset, y,
                       ext::TextGet(&ext::TheText, pszLabelKey));

    uint16 gxt[256]; // 0x200-byte stack buffer (TERAMATI)
    ext::AsciiToGxtChar(pszValue, gxt);
    float const valueWidth =
        ext::FontGetStringWidth(gxt, 1, 0);
    float const limit = width * 0.275f;
    if (valueWidth > limit)
        CFont::SetScale(fScale * (limit / valueWidth));

    CFont::SetOrientation(2);
    float const valueY =
        centreY + ext::FontGetHeight(false) * -0.5f;
    CFont::PrintString(rectCell.right - inset, valueY, gxt);
    ext::RenderFontBuffer();
}

// 0x37FC88. Truncating float->int, no clamping (TERAMATI).
void CWidgetRacing::SetWidgetValue2(float fCurrentLap,
                                    float fMaxLaps) {
    m_nCurrentLap = (int32)fCurrentLap;
    m_nMaxLaps = (int32)fMaxLaps;
}

// 0x37FC98. Truncating float->int, no clamping (TERAMATI).
void CWidgetRacing::SetWidgetValue3(float fPlace,
                                    float fOpponents,
                                    float fTimeInSeconds) {
    m_nPlace = (int32)fPlace;
    m_nOpponents = (int32)fOpponents;
    m_nTimeInSeconds = (int32)fTimeInSeconds;
}
