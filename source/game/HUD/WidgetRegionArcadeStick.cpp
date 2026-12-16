#include "WidgetRegionArcadeStick.h"

#include <cmath>

// CWidgetRegionArcadeStick, reversed from libGTASA.so arm64
// 0x380298..0x380588 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original are
// kept and noted inline.

namespace arcadeext {
// CSprite2d::Draw(CRect const&, CRGBA const&, 8 UV floats); not
// declared on the minimal CSprite2d in HUD/Widget.h.
void SpriteDrawUV(void* sprite, CRect const& rect,
                  CRGBA const& colour, float u0, float v0, float u1,
                  float v1, float u2, float v2, float u3, float v3)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBAffffffff");
} // namespace arcadeext

// 0x380298. Cells start centred (1,1) (TERAMATI: one 64-bit
// store of 0x100000001 at +0xA4).
CWidgetRegionArcadeStick::CWidgetRegionArcadeStick(
    char const* textureName, WidgetPosition const& pos, int32 flags,
    HIDMapping mapping)
    : CWidgetRegion(textureName, pos, flags, mapping),
      m_nCellX(1),
      m_nCellY(1) {}

// 0x3802D0. Base update, then alpha management (TERAMATI: calls
// CWidgetRegion::Update, tail-calls CWidget::ManageAlpha).
void CWidgetRegionArcadeStick::Update() {
    CWidgetRegion::Update();
    ManageAlpha();
}

// 0x3802F4. Alpha 0 draws nothing and leaves the cells untouched
// (quirk, TERAMATI: the m_Color.a check comes before the cell
// reset). Otherwise the cells reset to (1,1) every Draw, then a
// touch that started on this widget moves each cell to 0/2 when
// the drag from the touch anchor passes 10% of the rect extent
// on that axis (TERAMATI +-0.1f thresholds; equality stays 1,
// and the negated comparisons keep the original NaN behaviour:
// both assignments fire, ending at 2). m_nTouchIndex indexes
// the touch arrays unchecked (quirk, TERAMATI). The knob quad
// is square: side 0.75 * |rect height| (rect width ignored),
// centred on the rect centre-x, top aligned to the rect top
// (TERAMATI). No texture check, unlike CWidgetRegion::Draw
// (quirk, TERAMATI). UVs are the cell's 1/3-atlas tile scaled
// by 0.333f, not 1/3, so cell 2 tops out at 0.999 (quirk,
// TERAMATI constant).
void CWidgetRegionArcadeStick::Draw() {
    if (!m_Color.a)
        return;

    m_nCellX = 1;
    m_nCellY = 1;

    if (CTouchInterface::IsTouchDown(m_nTouchIndex) &&
        m_pInitialTouchWidget[m_nTouchIndex] == this) {
        CVector2D pos =
            CTouchInterface::GetTouchPosition(m_nTouchIndex);
        CVector2D anchor = m_vecTouchAnchor[m_nTouchIndex];
        float dx = pos.x - anchor.x;
        float dy = pos.y - anchor.y;

        float width = std::fabs(m_RectScreen.right - m_RectScreen.left);
        if (!(dx >= width * -0.1f))
            m_nCellX = 0;
        if (!(dx <= width * 0.1f))
            m_nCellX = 2;

        float height =
            std::fabs(m_RectScreen.top - m_RectScreen.bottom);
        if (!(dy >= height * -0.1f))
            m_nCellY = 0;
        if (!(dy <= height * 0.1f))
            m_nCellY = 2;
    }

    float side =
        std::fabs(m_RectScreen.top - m_RectScreen.bottom) * 0.75f;
    float centreX = (m_RectScreen.left + m_RectScreen.right) * 0.5f;
    float half = side * 0.5f;
    CRect rect(centreX - half, m_RectScreen.top, centreX + half,
               m_RectScreen.top - side);

    float u0 = (float)m_nCellX * 0.333f;
    float v0 = (float)m_nCellY * 0.333f;
    float u1 = (float)(m_nCellX + 1) * 0.333f;
    float v1 = (float)(m_nCellY + 1) * 0.333f;
    arcadeext::SpriteDrawUV(&m_Sprite, rect, m_Color, u0, v0, u1, v0,
                            u0, v1, u1, v1);
}

// 0x38047C. Cells as floats, no reset or clamping (TERAMATI).
void CWidgetRegionArcadeStick::GetWidgetValue2(float* a, float* b) {
    *a = (float)m_nCellX;
    *b = (float)m_nCellY;
}

// 0x380498. Exact float match picks the knob texture (TERAMATI
// strings); any other value, NaN included, is a no-op. The
// checks are sequential ifs, not else-if (TERAMATI).
void CWidgetRegionArcadeStick::SetWidgetValue(float value) {
    if (value == 0.0f)
        SetTexture(m_Sprite,
                   const_cast<char*>("ArcadeJoystick_Knob"), true);
    if (value == 1.0f)
        SetTexture(m_Sprite,
                   const_cast<char*>("ArcadeJoystick_Knob_orange"),
                   true);
    if (value == 2.0f)
        SetTexture(m_Sprite,
                   const_cast<char*>("ArcadeJoystick_Knob_Teal"),
                   true);
    if (value == 3.0f)
        SetTexture(m_Sprite,
                   const_cast<char*>("ArcadeJoystick_Knob_white"),
                   true);
}
