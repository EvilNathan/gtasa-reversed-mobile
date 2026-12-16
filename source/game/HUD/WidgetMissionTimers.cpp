#include "WidgetMissionTimers.h"

#include "OnscreenTimer.h" // COnscreenTimer layout (canonical)

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <strings.h>

// CWidgetMissionTimers, reversed from libGTASA.so arm64
// 0x37C274..0x37CCDC (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original are
// kept and noted inline.

namespace ext { // external symbols, original mangled names
void FontSetRightJustifyWrap(float wrap)
    asm("_ZN5CFont19SetRightJustifyWrapEf");
float FontGetStringWidth(uint16* text, uint8 wholeString,
                         uint8 script)
    asm("_ZN5CFont14GetStringWidthEPthh");
float FontGetHeight(bool useRenderState)
    asm("_ZN5CFont9GetHeightEb");
void DrawRect4(CRect const& rect, CRGBA const& c1, CRGBA const& c2,
               CRGBA const& c3, CRGBA const& c4)
    asm("_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBAS5_S5_S5_");
void DrawBarChart(float x, float y, uint16 width, uint8 height,
                  float percentage, int8 progressAdd,
                  uint8 drawPercentage, uint8 drawBorder,
                  CRGBA colour1, CRGBA colour2)
    asm("_ZN9CSprite2d12DrawBarChartEffthfahh5CRGBAS0_");
void GetWidgetPosition(int32 id, float& x, float& y, float& sx,
                       float& sy)
    asm("_ZN15CTouchInterface17GetWidgetPositionENS_"
        "17WidgetPositionIDsERfS1_S1_S1_");
extern char TheText asm("TheText");
uint16* TextGet(void* self, char const* key)
    asm("_ZN5CText3GetEPKc");
void GxtCharStrcpy(uint16* dst, uint16 const* src)
    asm("_Z13GxtCharStrcpyPtPKt");
void AsciiToGxtChar(char const* src, uint16* dst)
    asm("_Z14AsciiToGxtCharPKcPt");
extern char HudColour asm("HudColour");
CRGBA HudColoursGetRGBA(void* self, uint8 index)
    asm("_ZN11CHudColours7GetRGBAEh");
extern uint8 bDrawingVitalStats
    asm("_ZN4CHud18bDrawingVitalStatsE"); // bool8 (h, TERAMATI)
// Script name is a char array at +0x10 (TERAMATI).
extern void* pActiveScripts
    asm("_ZN11CTheScripts14pActiveScriptsE");
extern COnscreenTimer OnscnTimer
    asm("_ZN12CUserDisplay10OnscnTimerE");

// RsGlobal: only the screen width field is claimed (TERAMATI).
struct RsGlobalType {
    uint8 pad00[8];
    int32 maximumWidth; // 0x08
};
extern RsGlobalType RsGlobal asm("RsGlobal");
} // namespace ext

// 0x37C274. Base flags 4 (unnamed in DWARF), HID mapping unknown
// (TERAMATI); no own members to initialise.
CWidgetMissionTimers::CWidgetMissionTimers(
    char const* textureName, WidgetPosition const& pos)
    : CWidget(textureName, pos, 4, HID_MAPPING_UNKNOWN) {}

// 0x37C2AC. Disabled while vital stats are drawn, and while the
// gang-region widget (id 105, INFERENSI name) is enabled and
// overlaps this widget's right edge. Position id 124 (mission
// timers, INFERENSI name) is re-read every frame.
// Quirk (TERAMATI at the call site): the four position outputs
// are stored swapped — originX/originY and scaleX/scaleY trade
// places versus the (x, y, sx, sy) order other widgets use, and
// the gym-script +10 shift overwrites the origin pair with the
// scale pair + 10 before that swapped store.
void CWidgetMissionTimers::Update() {
    if (ext::bDrawingVitalStats)
        SetEnabled(false);
    CWidget* gang = CTouchInterface::m_pWidgets[105];
    if (gang && gang->GetEnabled() &&
        m_RectScreen.right > gang->m_RectScreen.left)
        SetEnabled(false);
    float a = 0.0f, b = 0.0f, c = 0.0f, d = 0.0f;
    ext::GetWidgetPosition(124, a, b, c, d);
    void* script = ext::pActiveScripts;
    if (script) {
        char const* name = static_cast<char const*>(script) + 0x10;
        if (strcasecmp(name, "gymls") == 0 ||
            strcasecmp(name, "gymbike") == 0 ||
            strcasecmp(name, "gymdumb") == 0) {
            b = d + 10.0f;
            a = c + 10.0f;
        }
    }
    m_fOriginX = b;
    m_fOriginY = a;
    m_fScaleX = d;
    m_fScaleY = c;
    CWidget::Update();
    ManageAlpha();
}

// 0x37C3C4. Builds up to 5 rows (1 clock + 4 counters) from
// CUserDisplay::OnscnTimer, then draws a gradient backdrop row,
// a left label and either a right value string or a bar chart
// per row. Quirks kept (all TERAMATI): font setup and the first
// SetScale happen even when no row is active; the shrink-to-fit
// scale only ever shrinks across rows; a GYM1_72 counter whose
// value matches no case leaves the right string empty, so it
// falls into the bar-chart path with value 0.
void CWidgetMissionTimers::Draw() {
    uint8 alpha = m_Color.a;
    if (!alpha)
        return;
    uint16 label[5][256];
    uint16 valueText[5][256];
    CRGBA labelColour[5];
    CRGBA barColour[5];
    int32 barValue[5];
    for (int32 i = 0; i < 5; i++) {
        ext::AsciiToGxtChar("", label[i]);
        ext::AsciiToGxtChar("", valueText[i]);
        labelColour[i] = CRGBA(255, 255, 255, 255);
        barValue[i] = 0;
        barColour[i] = CRGBA(255, 255, 255, 255);
    }

    COnscreenTimer& timer = ext::OnscnTimer;
    int32 count = 0;
    if (timer.TimerEntry[0].Clock &&
        timer.TimerEntry[0].ClockTextKey[0]) {
        ext::GxtCharStrcpy(
            label[0],
            ext::TextGet(&ext::TheText,
                         timer.TimerEntry[0].ClockTextKey));
        ext::AsciiToGxtChar(timer.TimerEntry[0].ClockString,
                            valueText[0]);
        count = 1;
    }
    for (int32 i = 0; i < 4; i++) {
        COnscreenCounterEntry& counter = timer.CounterEntry[i];
        if (!counter.Counter)
            continue;
        if (counter.CounterTextKey[0]) {
            labelColour[count] = ext::HudColoursGetRGBA(
                &ext::HudColour, counter.iColour_id);
            ext::GxtCharStrcpy(
                label[count],
                ext::TextGet(&ext::TheText, counter.CounterTextKey));
        }
        if (counter.CounterDisplayMethod == 1) {
            barValue[count] = std::atoi(counter.CounterString);
            barColour[count] = ext::HudColoursGetRGBA(
                &ext::HudColour, counter.iColour_id);
        } else if (strcasecmp(counter.CounterTextKey, "GYM1_72") !=
                   0) {
            ext::AsciiToGxtChar(counter.CounterString,
                                valueText[count]);
        } else {
            // Gym weight -> GXT key; unmatched values leave the
            // right string empty (bar-chart path, value 0).
            char const* key = nullptr;
            switch (std::atoi(counter.CounterString)) {
            case 20: key = "GYM1_26"; break;
            case 30: key = "GYM1_27"; break;
            case 40: key = "GYM1_8"; break;
            case 50: key = "GYM1_29"; break;
            case 60: key = "GYM1_9"; break;
            case 70: key = "GYM1_31"; break;
            case 80: key = "GYM1_10"; break;
            case 90: key = "GYM1_33"; break;
            case 100: key = "GYM1_11"; break;
            case 110: key = "GYM1_35"; break;
            case 120: key = "GYM1_12"; break;
            case 160: key = "GYM1_13"; break;
            case 200: key = "GYM1_14"; break;
            case 240: key = "GYM1_15"; break;
            case 280: key = "GYM1_16"; break;
            case 320: key = "GYM1_17"; break;
            default: break;
            }
            if (key)
                ext::GxtCharStrcpy(
                    valueText[count],
                    ext::TextGet(&ext::TheText, key));
        }
        count++;
    }

    CFont::SetBackground(0, 0);
    CFont::SetProportional(1);
    CFont::SetFontStyle(2);
    ext::FontSetRightJustifyWrap(0.0f);
    CFont::SetEdge(0);
    CFont::SetWrapx((float)ext::RsGlobal.maximumWidth);
    float rowHeight =
        (std::fabs(m_RectScreen.top - m_RectScreen.bottom) - 2.0f) /
        3.0f;
    float scale = rowHeight * 0.0325f;
    CFont::SetScale(scale);
    if (count < 1)
        return;
    float alphaFrac = (float)alpha / 255.0f;
    float width = std::fabs(m_RectScreen.right - m_RectScreen.left);
    for (int32 i = 0; i < count; i++) {
        float labelWidth =
            ext::FontGetStringWidth(label[i], 1, 0);
        float labelLimit = width * 0.55f;
        if (labelWidth > labelLimit) {
            scale *= labelLimit / labelWidth;
            CFont::SetScale(scale);
        }
        float valueWidth =
            ext::FontGetStringWidth(valueText[i], 1, 0);
        float valueLimit = width * 0.425f;
        if (valueWidth > valueLimit) {
            scale *= valueLimit / valueWidth;
            CFont::SetScale(scale);
        }
    }

    int32 halfAlpha = (int32)(alphaFrac * 128.0f);
    int32 fullAlpha = (int32)(alphaFrac * 255.0f);
    float inset = width * 0.03f;
    float y = m_RectScreen.bottom;
    for (int32 i = 0; i < count; i++) {
        CRect rect(m_RectScreen.left, y + rowHeight,
                   m_RectScreen.right, y);
        ext::DrawRect4(rect, CRGBA(0, 0, 0, (uint8)halfAlpha),
                       CRGBA(0, 0, 0, (uint8)halfAlpha),
                       CRGBA(0, 0, 0, (uint8)fullAlpha),
                       CRGBA(0, 0, 0, (uint8)fullAlpha));
        CRGBA colour = labelColour[i];
        colour.a = (uint8)(int32)(alphaFrac * (float)colour.a);
        CFont::SetColor(colour);
        CFont::SetDropColor(CRGBA(0, 0, 0, (uint8)fullAlpha));
        CFont::SetOrientation(1);
        float textY = y + rowHeight * 0.5f -
                      ext::FontGetHeight(false) * 0.5f;
        CFont::PrintString(m_RectScreen.left + inset, textY,
                           label[i]);
        if (valueText[i][0]) {
            CFont::SetOrientation(2);
            CFont::SetColor(CRGBA(93, 142, 190, (uint8)fullAlpha));
            float rightY = y + rowHeight * 0.5f -
                           ext::FontGetHeight(false) * 0.5f;
            CFont::PrintString(m_RectScreen.right - inset, rightY,
                               valueText[i]);
        } else {
            double barWidth = (double)width * 0.39;
            float barX = (float)(int32)(
                (double)(m_RectScreen.right - inset * 0.5f) -
                barWidth);
            float barY =
                (float)(int32)(rowHeight * 0.225f + y);
            ext::DrawBarChart(barX, barY, (uint16)(int32)barWidth,
                              (uint8)(int32)(rowHeight * 0.575f),
                              (float)barValue[i], 0, 0, 1,
                              barColour[i], CRGBA(0, 0, 0, 0));
        }
        y += rowHeight + 1.0f;
    }
}

// 0x37CCD4.
char const* CWidgetMissionTimers::GetName() { return "Timers"; }
