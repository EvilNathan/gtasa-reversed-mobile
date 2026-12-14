#include "WidgetButton.h"

#include <cmath>

// CWidgetButton, reversed from libGTASA.so arm64
// 0x3735D8..0x373BE4 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original are
// kept and noted inline.

namespace ext { // external symbols, original mangled names
void SpriteDraw(CSprite2d& sprite, CRect const& rect,
                CRGBA const& colour)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA"); // 0x6ED6E0
void SpriteDrawUV(CSprite2d& sprite, CRect const& rect,
                  CRGBA const& colour, float u1, float v1,
                  float u2, float v2, float u3, float v3,
                  float u4, float v4)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBAffffffff");
                                                // 0x6EDC5C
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

// 0x3735D8. CIRCULAR|PRESERVE_ASPECT are forced into the base
// widget flags whatever the caller passes (TERAMATI quirk).
// m_fFillLevel/m_fTVTop start at 0, m_fTVBottom at 1.
CWidgetButton::CWidgetButton(char const* textureName,
                             WidgetPosition const& pos,
                             uint32 buttonFlags,
                             uint32 widgetFlags, HIDMapping mapping)
    : CWidget(textureName, pos,
              widgetFlags | WIDGET_FLAG_CIRCULAR |
                  WIDGET_FLAG_PRESERVE_ASPECT,
              mapping),
      m_nButtonFlags(buttonFlags), m_fPulssateTime(0.0f),
      m_fFillLevel(0.0f), m_fTVTop(0.0f), m_fTVBottom(1.0f) {}

// 0x37362C. Touched buttons tint (102,51,102) when
// BUTTON_FLAGS_TURNS_RED is set, white otherwise; alpha is
// left to ManageAlpha (TERAMATI).
void CWidgetButton::Update() {
    CWidget::Update();
    if (IsTouched(nullptr) &&
        (m_nButtonFlags & BUTTON_FLAGS_TURNS_RED)) {
        m_Color.r = 102;
        m_Color.g = 51;
        m_Color.b = 102;
    } else {
        m_Color.r = 255;
        m_Color.g = 255;
        m_Color.b = 255;
    }
    ManageAlpha();
}

// 0x373698. Nothing draws at alpha 0. The fill sprite is drawn
// in two horizontal bands split at bottom + (1-v)*|height|,
// where v interpolates m_fTVTop..m_fTVBottom by m_fFillLevel:
// the lower band white with UV v 0..(1-v), the upper band
// (153,204,153) with UV v (1-v)..1 (TERAMATI). The HID help
// icon is drawn only when the mapping is implemented and
// either WIDGET_FLAG_640_448_ASPECT is set or the
// show-mappings cheat is on; the widget alpha is passed as
// the icon "type" (TERAMATI quirk).
void CWidgetButton::Draw() {
    if (m_Color.a == 0)
        return;
    if (m_Sprite.m_pTexture)
        ext::SpriteDraw(m_Sprite, m_RectScreen, m_Color);
    if (m_SpriteFill.m_pTexture) {
        float v = m_fTVTop +
                  (m_fTVBottom - m_fTVTop) * m_fFillLevel;
        float w = 1.0f - v;
        float splitY =
            m_RectScreen.bottom +
            w * std::fabs(m_RectScreen.top - m_RectScreen.bottom);
        ext::SpriteDrawUV(
            m_SpriteFill,
            CRect(m_RectScreen.left, splitY, m_RectScreen.right,
                  m_RectScreen.bottom),
            CRGBA(255, 255, 255, m_Color.a), 0.0f, 0.0f, 1.0f,
            0.0f, 0.0f, w, 1.0f, w);
        ext::SpriteDrawUV(
            m_SpriteFill,
            CRect(m_RectScreen.left, m_RectScreen.top,
                  m_RectScreen.right, splitY),
            CRGBA(0x99, 0xCC, 0x99, m_Color.a), 0.0f, w, 1.0f, w,
            0.0f, 1.0f, 1.0f, 1.0f);
    }
    if (CHID::Implements(m_HIDMapping) &&
        ((m_nFlags & WIDGET_FLAG_640_448_ASPECT) ||
         ext::CheatShowMappings)) {
        float size = std::fabs(m_RectScreen.top -
                               m_RectScreen.bottom) *
                     0.375f;
        CHID::DrawHelpIcon(nullptr, m_HIDMapping,
                           m_RectScreen.right - size,
                           m_RectScreen.top - size, size,
                           m_Color.a, false);
    }
}

// 0x373848. Phase advances by the frame time modulo 1.5s; the
// scale is 1 except in the (1.1,1.2) and (1.3,1.4) windows,
// where it ramps 1 -> 1.145 (TERAMATI; the branch structure
// below also preserves the original's NaN behaviour, where a
// NaN phase takes the first ramp and poisons the rect). The
// rect is rebuilt from origin/scaleX only, for both axes
// (TERAMATI; m_fScaleY is not read).
void CWidgetButton::Pulsate() {
    m_fPulssateTime = std::fmod(
        (float)((double)m_fPulssateTime + m_fElapsedTime), 1.5f);
    float scale;
    if (m_fPulssateTime <= 1.1f || m_fPulssateTime >= 1.2f) {
        if (m_fPulssateTime <= 1.3f || m_fPulssateTime >= 1.4f)
            scale = 1.0f;
        else
            scale = 1.0f + (m_fPulssateTime - 1.3f) * 1.45f;
    } else {
        scale = 1.0f + (m_fPulssateTime - 1.1f) * 1.45f;
    }
    float half = scale * m_fScaleX *
                 ((float)ext::RsGlobal.maximumWidth / 640.0f);
    float centreX = m_fOriginX *
                    ((float)ext::RsGlobal.maximumWidth / 640.0f);
    float centreY = m_fOriginY *
                    ((float)ext::RsGlobal.maximumHeight / 448.0f);
    m_RectScreen.left = centreX - half;
    m_RectScreen.top = centreY + half;
    m_RectScreen.right = centreX + half;
    m_RectScreen.bottom = centreY - half;
}

// 0x373954
void CWidgetButton::SetFillSprite(char const* name, float tvTop,
                                  float tvBottom) {
    m_fTVTop = tvTop;
    m_fTVBottom = tvBottom;
    SetTexture(m_SpriteFill, const_cast<char*>(name), true);
}

// 0x37396C. When the HID mapping is not implemented, both the
// fill sprite and the main sprite are drawn into the
// (x, y+z)..(x+z, y) rect with white at alpha=type (TERAMATI:
// type doubles as alpha), each only if it has a texture.
void CWidgetButton::DrawHelpIcon(char const* name, float x,
                                 float y, float z, int32 type) {
    if (CHID::Implements(m_HIDMapping)) {
        CHID::DrawHelpIcon(name, m_HIDMapping, x, y, z, type,
                           false);
        return;
    }
    CRect rect(x, y + z, x + z, y);
    CRGBA colour(255, 255, 255, (uint8)type);
    if (m_SpriteFill.m_pTexture)
        ext::SpriteDraw(m_SpriteFill, rect, colour);
    if (m_Sprite.m_pTexture)
        ext::SpriteDraw(m_Sprite, rect, colour);
}

// 0x373A84. Static. Like DrawHelpIcon but with an explicit
// mapping and the shared m_StaticSprite, which is retextured
// from name and drawn with NO texture null check (TERAMATI
// quirk, unlike DrawHelpIcon).
void CWidgetButton::DrawHelpIconExplicit(HIDMapping mapping,
                                         char const* name,
                                         float x, float y,
                                         float z, int32 type) {
    if (CHID::Implements(mapping)) {
        CHID::DrawHelpIcon(nullptr, mapping, x, y, z, type,
                           false);
        return;
    }
    SetTextureStatic(m_StaticSprite, const_cast<char*>(name));
    ext::SpriteDraw(m_StaticSprite, CRect(x, y + z, x + z, y),
                    CRGBA(255, 255, 255, (uint8)type));
}

// 0x373BD0
char const* CWidgetButton::GetName() { return "BTN"; }

// 0x373BDC
bool CWidgetButton::IsButton() { return true; }
