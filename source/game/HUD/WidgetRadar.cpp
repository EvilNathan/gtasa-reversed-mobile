#include "WidgetRadar.h"

#include <cmath>

// CWidgetRadar, reversed from libGTASA.so arm64
// 0x37FCE0..0x37FED4 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original
// are kept and noted inline.

namespace radarext {
// CSprite2d::SetTexture(char*, char*) (name + alpha name);
// not declared on the minimal CSprite2d in HUD/Widget.h.
void SpriteSetTexture(void* sprite, char* name, char* alphaName)
    asm("_ZN9CSprite2d10SetTextureEPcS0_");
} // namespace radarext

// 0x37FCE0. Base flags 0x402 and HID_MAPPING_RADAR are
// literals in the original (TERAMATI); 0x400 has no named
// constant in HUD/Widget.h (BELUM TERBUKTI what it means),
// 0x2 is WIDGET_FLAG_PRESERVE_ASPECT. The hold effect is
// created before m_fHoldEffectPeriod is overwritten with
// 0.66f (TERAMATI order), so CreateHoldEffect still sees
// the base period.
CWidgetRadar::CWidgetRadar(char const* textureName,
                           WidgetPosition const& pos)
    : CWidget(textureName, pos, 0x402, HID_MAPPING_RADAR) {
    CreateHoldEffect("hud_ticks", false,
                     CRGBA(255, 255, 255, 255), true);
    m_fHoldEffectPeriod = 0.66f;
    radarext::SpriteSetTexture(&mSpriteCrossHairs,
                               (char*)"crosshair",
                               (char*)"crosshaira");
}

// 0x37FD84. Base update, then ManageAlpha, then the hold
// effect rect is recentred as a square on m_RectScreen
// (TERAMATI): half-extent is fabs(width) * 0.52f on BOTH
// axes (the height only feeds the centre y — quirk kept),
// in the original operation order.
void CWidgetRadar::Update() {
    CWidget::Update();
    ManageAlpha();
    if (m_pHoldEffect) {
        float centreX = (m_RectScreen.left + m_RectScreen.right) *
                        0.5f;
        float centreY = (m_RectScreen.top + m_RectScreen.bottom) *
                        0.5f;
        float half =
            fabsf(m_RectScreen.right - m_RectScreen.left) * 0.52f;
        m_pHoldEffect->m_RectScreen.left = centreX - half;
        m_pHoldEffect->m_RectScreen.top = centreY + half;
        m_pHoldEffect->m_RectScreen.right = centreX + half;
        m_pHoldEffect->m_RectScreen.bottom = centreY - half;
    }
}

// 0x37FDFC. With a HID mapping implemented, held means the
// HID input is pressed once the tap-hold time reaches the
// hold-effect period (0.66f from the ctor); without HID it
// is the tap-hold time alone (TERAMATI branch shape,
// including NaN: neither comparison fires, so the HID path
// still queries IsPressed and the touch path returns
// false).
bool CWidgetRadar::IsHeldDown() {
    if (CHID::Implements(m_HIDMapping)) {
        if (m_fTapHoldTime < m_fHoldEffectPeriod)
            return false;
        return CHID::IsPressed(m_HIDMapping, nullptr);
    }
    return m_fTapHoldTime >= m_fHoldEffectPeriod;
}
