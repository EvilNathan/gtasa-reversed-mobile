#include "WidgetButtonAnimated.h"

#include <cmath>
#include <cstring>

// CWidgetButtonAnimated, reversed from libGTASA.so arm64
// 0x373BE4..0x3742D8 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original are
// kept and noted inline.

namespace ext { // external symbols, original mangled names
void SpriteDraw(CSprite2d& sprite, CRect const& rect,
                CRGBA const& colour)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA"); // 0x6ED6E0
float FontGetHeight(bool useRenderState)
    asm("_ZN5CFont9GetHeightEb");               // 0x6CCE5C
float FontGetStringWidth(uint16* text, uint8 wholeString,
                         uint8 script)
    asm("_ZN5CFont14GetStringWidthEPthh");      // 0x6CE760
extern char TheText asm("TheText");             // 0xCA0888
uint16* TextGet(void* self, char const* key)
    asm("_ZN5CText3GetEPKc");                   // 0x66DB9C
extern bool CheatShowMappings
    asm("_ZN6CCheat15m_bShowMappingsE");        // 0x976972

// RsGlobal (0xC9B320): only the screen size fields are claimed.
struct RsGlobalType {
    uint8 pad00[8];
    int32 maximumWidth;  // 0x08
    int32 maximumHeight; // 0x0C
};
extern RsGlobalType RsGlobal asm("RsGlobal");
} // namespace ext

CWidgetButtonAnimated* CWidgetButtonAnimated::m_pChainHead;
CWidgetButtonAnimated* CWidgetButtonAnimated::m_pChainTail;

// 0x373BE4. CIRCULAR|PRESERVE_ASPECT are forced into the flags
// passed to CWidgetButton (which forces them again), then
// CIRCULAR is cleared back off m_nFlags unconditionally,
// whatever the caller passed (TERAMATI quirk; net effect:
// PRESERVE_ASPECT forced on, CIRCULAR forced off).
// The instance appends itself to the chain tail. A null
// depressed texture name leaves m_SpriteDepressed empty; a
// null text becomes "". m_TextColor starts white and
// m_fTextPctY at 0.5.
CWidgetButtonAnimated::CWidgetButtonAnimated(
    char const* textureName, char const* textureNameDepressed,
    WidgetPosition const& pos, uint32 buttonFlags,
    uint32 widgetFlags, char const* text, HIDMapping mapping)
    : CWidgetButton(textureName, pos, buttonFlags,
                    widgetFlags | WIDGET_FLAG_CIRCULAR |
                        WIDGET_FLAG_PRESERVE_ASPECT,
                    mapping),
      m_TextColor(255, 255, 255, 255), m_fTextPctY(0.5f) {
    m_HIDMappingInitial = m_HIDMapping;
    m_pPrev = m_pChainTail;
    m_pNext = nullptr;
    if (m_pChainTail)
        m_pChainTail->m_pNext = this;
    else
        m_pChainHead = this;
    m_pChainTail = this;
    m_nFlags &= ~WIDGET_FLAG_CIRCULAR;
    if (textureNameDepressed)
        SetTexture(m_SpriteDepressed,
                   const_cast<char*>(textureNameDepressed), true);
    std::strcpy(m_szText, text ? text : "");
}

// 0x373CFC. Unlinks from the chain; m_SpriteDepressed and the
// base are then destroyed by the compiler, as in the original
// (which inlines ~CWidgetButton's sprite destruction).
CWidgetButtonAnimated::~CWidgetButtonAnimated() {
    if (m_pPrev)
        m_pPrev->m_pNext = m_pNext;
    else
        m_pChainHead = m_pNext;
    if (m_pNext)
        m_pNext->m_pPrev = m_pPrev;
    else
        m_pChainTail = m_pPrev;
}

// 0x373E14. A CAN_STICK_DOWN button toggles IS_STUCK_DOWN on
// release (only while enabled). Afterwards the HID mapping is
// suppressed to UNKNOWN while MAPPING_DISABLED is set and
// restored to the ctor mapping otherwise (TERAMATI).
void CWidgetButtonAnimated::Update() {
    CWidgetButton::Update();
    if ((m_nButtonFlags & BUTTON_FLAG_CAN_STICK_DOWN) &&
        m_bEnabled && IsReleased(nullptr))
        m_nButtonFlags ^= BUTTON_FLAG_IS_STUCK_DOWN;
    m_HIDMapping =
        (m_nButtonFlags & BUTTON_FLAG_MAPPING_DISABLED)
            ? HID_MAPPING_UNKNOWN
            : m_HIDMappingInitial;
}

// 0x373E88. Nothing draws at alpha 0. The depressed sprite is
// drawn when it has a texture and the button is touched or
// stuck down; otherwise the normal sprite is drawn only when
// NOT touched (TERAMATI quirk: touched with no depressed
// texture draws no sprite at all, and IsTouched is called a
// second time on the fall-through path). IS_HIGHLIGHTED draws
// m_Sprite again, green at 30% alpha, over the fabs-normalised
// rect, with no texture check. Text is centred horizontally,
// at m_fTextPctY of the height, shifted diagonally by 1% of
// the width while touched. The HID help icon gate uses flag
// 2048 here, not WIDGET_FLAG_640_448_ASPECT (4096) as in
// CWidgetButton::Draw (TERAMATI); the widget alpha is passed
// as the icon "type".
void CWidgetButtonAnimated::Draw() {
    if (m_Color.a == 0)
        return;
    if (m_SpriteDepressed.m_pTexture &&
        (IsTouched(nullptr) ||
         (m_nButtonFlags & BUTTON_FLAG_IS_STUCK_DOWN))) {
        ext::SpriteDraw(m_SpriteDepressed, m_RectScreen, m_Color);
    } else if (m_Sprite.m_pTexture && !IsTouched(nullptr)) {
        ext::SpriteDraw(m_Sprite, m_RectScreen, m_Color);
    }
    if (m_nButtonFlags & BUTTON_FLAG_IS_HIGHLIGHTED) {
        float centreX =
            (m_RectScreen.left + m_RectScreen.right) * 0.5f;
        float centreY =
            (m_RectScreen.top + m_RectScreen.bottom) * 0.5f;
        float halfW = std::fabs(m_RectScreen.right -
                                m_RectScreen.left) *
                      0.5f;
        float halfH = std::fabs(m_RectScreen.top -
                                m_RectScreen.bottom) *
                      0.5f;
        ext::SpriteDraw(
            m_Sprite,
            CRect(centreX - halfW, centreY + halfH,
                  centreX + halfW, centreY - halfH),
            CRGBA(0, 255, 0,
                  (uint8)(int32)((float)m_Color.a * 0.3f)));
    }
    if (std::strlen(m_szText) != 0) {
        CFont::SetBackground(0, 0);
        CFont::SetProportional(1);
        CFont::SetFontStyle(2);
        CFont::SetOrientation(0);
        CFont::SetEdge(0);
        CFont::SetDropColor(CRGBA(0, 0, 0, m_Color.a));
        CFont::SetColor(CRGBA(
            m_TextColor.r, m_TextColor.g, m_TextColor.b,
            (uint8)(int32)((float)m_TextColor.a / 255.0f *
                           (float)m_Color.a)));
        float scale = (float)(std::fabs(m_RectScreen.top -
                                        m_RectScreen.bottom) *
                              0.01);
        CFont::SetScale(scale);
        float width = ext::FontGetStringWidth(
            ext::TextGet(&ext::TheText, m_szText), 1, 0);
        float maxWidth = std::fabs(m_RectScreen.right -
                                   m_RectScreen.left) *
                         0.65f;
        // Original branches on width <= maxWidth, so a NaN
        // width takes the rescale path (TERAMATI).
        if (!(width <= maxWidth))
            CFont::SetScale(maxWidth / width * scale);
        float x = (m_RectScreen.left + m_RectScreen.right) * 0.5f;
        float y = m_RectScreen.bottom +
                  std::fabs(m_RectScreen.top -
                            m_RectScreen.bottom) *
                      m_fTextPctY;
        if (IsTouched(nullptr)) {
            float shift = std::fabs(m_RectScreen.right -
                                    m_RectScreen.left) *
                          0.01f;
            x += shift;
            y += shift;
        }
        y -= ext::FontGetHeight(false) * 0.5f;
        CFont::PrintString(
            x, y, ext::TextGet(&ext::TheText, m_szText));
    }
    if (CHID::Implements(m_HIDMapping) &&
        ((m_nFlags & 2048) || ext::CheatShowMappings)) {
        float size =
            (float)ext::RsGlobal.maximumWidth / 640.0f * 18.0f;
        CHID::DrawHelpIcon(nullptr, m_HIDMapping,
                           m_RectScreen.right - size,
                           m_RectScreen.top - size, size,
                           m_Color.a, false);
    }
}

// 0x3741D4. Static: true when any chained instance is enabled.
bool CWidgetButtonAnimated::AnyObjectEnabled() {
    for (CWidgetButtonAnimated* widget = m_pChainHead; widget;
         widget = widget->m_pNext)
        if (widget->GetEnabled())
            return true;
    return false;
}

// 0x37421C. a == 1.0 exactly blacks out the text colour
// (alpha 255); b always becomes m_fTextPctY (TERAMATI quirk).
void CWidgetButtonAnimated::SetWidgetValue2(float a, float b) {
    if (a == 1.0f)
        m_TextColor = CRGBA(0, 0, 0, 255);
    m_fTextPctY = b;
}

// 0x374294. Exactly 1.0 sticks the button down, anything else
// (including NaN) unsticks it.
void CWidgetButtonAnimated::SetWidgetValue(float value) {
    if (value == 1.0f)
        m_nButtonFlags |= BUTTON_FLAG_IS_STUCK_DOWN;
    else
        m_nButtonFlags &= ~BUTTON_FLAG_IS_STUCK_DOWN;
}

// 0x3742B4
float CWidgetButtonAnimated::GetWidgetValue() {
    return (m_nButtonFlags & BUTTON_FLAG_IS_STUCK_DOWN) ? 1.0f
                                                         : 0.0f;
}

// 0x3742CC
char const* CWidgetButtonAnimated::GetName() { return "BTN AN"; }
