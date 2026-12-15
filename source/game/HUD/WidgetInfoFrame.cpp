#include "WidgetInfoFrame.h"

#include <cmath>
#include <cstdio>
#include <cstring>

// CWidgetInfoFrame, reversed from libGTASA.so arm64
// 0x378C34..0x379390 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original are
// kept and noted inline.

void AsciiToGxtChar(char const* ascii, uint16* gxt); // external

namespace ext { // external symbols, original mangled names
void FontSetRightJustifyWrap(float wrap)
    asm("_ZN5CFont19SetRightJustifyWrapEf");
float FontGetHeight(bool useRenderState)
    asm("_ZN5CFont9GetHeightEb");
float FontGetStringWidth(uint16* text, uint8 wholeString,
                         uint8 script)
    asm("_ZN5CFont14GetStringWidthEPthh");
void FontRenderFontBuffer() asm("_ZN5CFont16RenderFontBufferEv");
void DrawRect4(CRect const& rect, CRGBA const& c1, CRGBA const& c2,
               CRGBA const& c3, CRGBA const& c4)
    asm("_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBAS5_S5_S5_");
extern char TheText asm("TheText");
uint16* TextGet(void* self, char const* key)
    asm("_ZN5CText3GetEPKc");
extern uint8 DrawingVitalStats
    asm("_ZN4CHud18bDrawingVitalStatsE");

// RsGlobal: only the screen size fields are claimed (TERAMATI).
struct RsGlobalType {
    uint8 pad00[8];
    int32 maximumWidth;  // 0x08
    int32 maximumHeight; // 0x0C
};
extern RsGlobalType RsGlobal asm("RsGlobal");
} // namespace ext

CWidgetInfoFrame* CWidgetInfoFrame::m_pChainHead;
CWidgetInfoFrame* CWidgetInfoFrame::m_pChainTail;

// 0x378C34. Base flags 20 (0x14, unnamed in DWARF), HID mapping
// unknown. Appends itself to the chain (TERAMATI).
CWidgetInfoFrame::CWidgetInfoFrame(char const* textureName,
                                   WidgetPosition const& pos)
    : CWidget(textureName, pos, 20, HID_MAPPING_UNKNOWN) {
    m_pPrev = m_pChainTail;
    m_pNext = nullptr;
    if (m_pChainTail)
        m_pChainTail->m_pNext = this;
    else
        m_pChainHead = this;
    m_pChainTail = this;
    TextLabel[0] = '\0';
    m_nColorType = WHITE;
    m_nValue = 0;
    m_bHasTitle = false;
    m_bIsPercentage = false;
    m_bIsTime = false;
    m_bIsNumber = false;
}

// 0x378CA4 (D1/D2; D0 0x378CF0 also deletes). Unlinks itself
// from the chain (TERAMATI).
CWidgetInfoFrame::~CWidgetInfoFrame() {
    if (m_pPrev)
        m_pPrev->m_pNext = m_pNext;
    else
        m_pChainHead = m_pNext;
    if (m_pNext)
        m_pNext->m_pPrev = m_pPrev;
    else
        m_pChainTail = m_pPrev;
}

// 0x378D5C.
void CWidgetInfoFrame::Update() {
    if (ext::DrawingVitalStats)
        SetEnabled(false);
    CWidget::Update();
    ManageAlpha();
}

// 0x378DA0.
void CWidgetInfoFrame::Draw() {
    uint8 alpha = m_Color.a;
    if (!alpha)
        return;
    float height =
        std::fabs(m_RectScreen.top - m_RectScreen.bottom);
    float alphaFrac = (float)alpha / 255.0f;
    CFont::SetBackground(0, 0);
    CFont::SetProportional(1);
    CFont::SetFontStyle(2);
    CFont::SetOrientation(1);
    ext::FontSetRightJustifyWrap(0.0f);
    CFont::SetEdge(0);
    // Quirk: alpha round-trips through float (TERAMATI).
    int32 alphaByte = (int32)(alphaFrac * 255.0f);
    CFont::SetColor(CRGBA(255, 255, 255, (uint8)alphaByte));
    CFont::SetDropColor(CRGBA(0, 0, 0, (uint8)alphaByte));
    float scale = height * 0.02f;
    CFont::SetScale(scale);
    float widthLimit =
        std::fabs(m_RectScreen.right - m_RectScreen.left) * 0.6125f;
    uint16* title = ext::TextGet(&ext::TheText, TextLabel);
    float titleWidth = ext::FontGetStringWidth(title, 1, 0);
    if (titleWidth > widthLimit) {
        scale = scale * (widthLimit / titleWidth);
        CFont::SetScale(scale);
    }
    // Quirk: rect top is bottom + |top - bottom|, not top itself
    // (TERAMATI).
    CRect rect(m_RectScreen.left, m_RectScreen.bottom + height,
               m_RectScreen.right, m_RectScreen.bottom);
    int32 backdropAlpha = (int32)(alphaFrac * 100.0f);
    ext::DrawRect4(rect, CRGBA(0, 0, 0, (uint8)backdropAlpha),
                   CRGBA(0, 0, 0, (uint8)backdropAlpha),
                   CRGBA(0, 0, 0, (uint8)alphaByte),
                   CRGBA(0, 0, 0, (uint8)alphaByte));
    // Quirk: result discarded (TERAMATI).
    ext::TextGet(&ext::TheText, TextLabel);
    char value[256]; // size INFERENSI from the stack frame
    if (m_bIsTime)
        std::sprintf(value, "%d:%.2d", m_nValue / 60,
                     m_nValue % 60);
    else if (m_bIsPercentage)
        std::sprintf(value, "%d%%", m_nValue);
    else
        std::sprintf(value, "%d", m_nValue);
    if (m_bHasTitle)
        RenderRowText(rect, value, scale);
}

// 0x379060.
void CWidgetInfoFrame::RenderRowText(CRect rect, char const* text,
                                     float scale) {
    CFont::SetWrapx((float)ext::RsGlobal.maximumWidth);
    CFont::SetScale(scale);
    CFont::SetOrientation(1);
    float width = std::fabs(rect.right - rect.left);
    float x = rect.left + width * 0.055f;
    float midY = (rect.top + rect.bottom) * 0.5f;
    float y = midY - ext::FontGetHeight(false) * 0.5f;
    CFont::PrintString(x, y, ext::TextGet(&ext::TheText, TextLabel));
    if (!m_bIsPercentage && !m_bIsTime && !m_bIsNumber)
        return;
    // WHITE and out-of-range types keep the colour Draw set;
    // MONEY shares the GREEN colour (TERAMATI jump table).
    // Quirk: alpha round-trips through float (TERAMATI).
    uint8 alphaByte =
        (uint8)(int32)((float)m_Color.a / 255.0f * 255.0f);
    switch (m_nColorType) {
    case BLUE:
        CFont::SetColor(CRGBA(93, 142, 190, alphaByte));
        break;
    case GREEN:
    case MONEY:
        CFont::SetColor(CRGBA(154, 204, 151, alphaByte));
        break;
    case RED:
        CFont::SetColor(CRGBA(255, 0, 0, alphaByte));
        break;
    default:
        break;
    }
    char value[256];  // size INFERENSI from the stack frame
    uint16 gxt[256];  // size INFERENSI from the stack frame
    if (m_nColorType == MONEY)
        std::sprintf(value, "$~1~%s", text);
    else
        std::strcpy(value, text);
    AsciiToGxtChar(value, gxt);
    float textWidth = ext::FontGetStringWidth(gxt, 1, 0);
    float widthLimit = width * 0.275f;
    if (textWidth > widthLimit)
        CFont::SetScale(widthLimit / textWidth * scale);
    CFont::SetOrientation(2);
    float valueX = rect.right + width * -0.052f;
    float valueY = midY - ext::FontGetHeight(false) * 0.5f;
    CFont::PrintString(valueX, valueY, gxt);
    ext::FontRenderFontBuffer();
}

// 0x3792A4. Quirk: unbounded strcpy into TextLabel[10]; a time
// value is divided by 1000 (ms to s) and truncated (TERAMATI).
void CWidgetInfoFrame::SetWidgetInfo(char* name, float value,
                                     bool hasTitle,
                                     bool isPercentage, bool isTime,
                                     bool isNumber,
                                     int32 colorType) {
    std::strcpy(TextLabel, name);
    m_bHasTitle = hasTitle;
    m_bIsPercentage = isPercentage;
    m_bIsTime = isTime;
    m_bIsNumber = isNumber;
    m_nColorType = colorType;
    m_nValue = (int32)(isTime ? value / 1000.0f : value);
    m_nFrameCount = 2;
}

// 0x37933C.
bool CWidgetInfoFrame::AnyObjectEnabled() {
    for (CWidgetInfoFrame* frame = m_pChainHead; frame;
         frame = frame->m_pNext) {
        if (frame->GetEnabled())
            return true;
    }
    return false;
}

// 0x379384.
char const* CWidgetInfoFrame::GetName() { return "InfoFrame"; }
