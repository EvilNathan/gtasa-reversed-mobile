#include "WidgetSaveNotification.h"

#include <cmath>

// CWidgetSaveNotification, reversed from libGTASA.so arm64
// 0x3877F8..0x387B20 (locked SHA-256 12527bfd...). Status:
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
extern char TheText asm("TheText");
uint16* TextGet(void* self, char const* key)
    asm("_ZN5CText3GetEPKc");

// RsGlobal: only the screen width field is claimed (TERAMATI).
struct RsGlobalType {
    uint8 pad00[8];
    int32 maximumWidth; // 0x08
};
extern RsGlobalType RsGlobal asm("RsGlobal");
} // namespace ext

// 0x3877F8. Base flags 4 (unnamed in DWARF), HID mapping unknown;
// both timers zeroed with one 8-byte store (TERAMATI).
CWidgetSaveNotification::CWidgetSaveNotification(
    char const* textureName, WidgetPosition const& pos)
    : CWidget(textureName, pos, 4, HID_MAPPING_UNKNOWN),
      m_fTimeRemaining(0.0f),
      m_fTimeEnabled(0.0f) {}

// 0x387834. Quirk: m_bEnabled is forced on while time remains but
// never forced off when it runs out (ManageAlpha then keeps the
// alpha up until something else disables the widget); a NaN
// remaining also forces it on (b.le not taken, TERAMATI).
void CWidgetSaveNotification::Update() {
    CWidget::Update();
    double remaining = (double)m_fTimeRemaining - m_fElapsedTime;
    m_fTimeRemaining = remaining <= 0.0 ? 0.0f : (float)remaining;
    if (!(m_fTimeRemaining <= 0.0f))
        m_bEnabled = true;
    ManageAlpha();
}

// 0x387894. Gradient backdrop (half alpha at the first two
// corners, full at the last two) plus the centred "SAV_GAM"
// string, shrunk to 87.5% of the rect width if needed. Quirk:
// TheText.Get("SAV_GAM") is called twice, the first result only
// measured (TERAMATI).
void CWidgetSaveNotification::Draw() {
    uint8 alpha = m_Color.a;
    if (!alpha)
        return;
    int32 halfAlpha = (int32)((float)alpha * 0.5f);
    ext::DrawRect4(m_RectScreen, CRGBA(0, 0, 0, (uint8)halfAlpha),
                   CRGBA(0, 0, 0, (uint8)halfAlpha),
                   CRGBA(0, 0, 0, alpha), CRGBA(0, 0, 0, alpha));
    CFont::SetBackground(0, 0);
    CFont::SetProportional(1);
    CFont::SetFontStyle(1);
    CFont::SetOrientation(0);
    ext::FontSetRightJustifyWrap(0.0f);
    CFont::SetEdge(0);
    CFont::SetColor(CRGBA(255, 255, 255, alpha));
    CFont::SetDropColor(CRGBA(0, 0, 0, alpha));
    CFont::SetWrapx((float)ext::RsGlobal.maximumWidth);
    CFont::SetCentreSize((float)ext::RsGlobal.maximumWidth);
    float scale = std::fabs(m_RectScreen.top - m_RectScreen.bottom) *
                  0.0325f;
    CFont::SetScale(scale);
    float widthLimit =
        std::fabs(m_RectScreen.right - m_RectScreen.left) * 0.875f;
    uint16* text = ext::TextGet(&ext::TheText, "SAV_GAM");
    float textWidth = ext::FontGetStringWidth(text, 1, 0);
    if (!(textWidth <= widthLimit))
        CFont::SetScale(scale * (widthLimit / textWidth));
    float x = (m_RectScreen.left + m_RectScreen.right) * 0.5f;
    float y = (m_RectScreen.top + m_RectScreen.bottom) * 0.5f -
              ext::FontGetHeight(false) * 0.5f;
    CFont::PrintString(x, y, ext::TextGet(&ext::TheText, "SAV_GAM"));
}

// 0x387AB8. Keeps the notification up for at least 2 seconds in
// total: remaining is 2s minus however long the save already
// took, or 0 if it took longer (TERAMATI). Quirk: never started
// (m_fTimeEnabled 0) also yields 0 once m_fTime > 2.
void CWidgetSaveNotification::EndSave() {
    float elapsed = (float)(m_fTime - (double)m_fTimeEnabled);
    m_fTimeRemaining = elapsed > 2.0f ? 0.0f : 2.0f - elapsed;
}

// 0x387B14.
char const* CWidgetSaveNotification::GetName() {
    return "Save Notify";
}
