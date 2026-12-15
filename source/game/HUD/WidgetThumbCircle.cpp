#include "WidgetThumbCircle.h"

#include <cmath>

// CWidgetThumbCircle, reversed from libGTASA.so arm64
// 0x388C9C..0x3893BC (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original are
// kept and noted inline.

namespace ext { // external symbols, original mangled names
void SpriteDraw(CSprite2d& sprite, CRect const& rect,
                CRGBA const& colour)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA"); // 0x6ED6E0
void DrawRect4(CRect const& rect, CRGBA const& c1, CRGBA const& c2,
               CRGBA const& c3, CRGBA const& c4)
    asm("_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBAS5_S5_S5_");
                                                // 0x6EECC0
int32 GetInputType() asm("_ZN4CHID12GetInputTypeEv"); // 0x3472C8
} // namespace ext

namespace {
// Alpha scaled in double from the widget alpha (TERAMATI):
// (int)((double)(alpha / 255.0f) * scale), truncating, no clamp.
uint8 ScaledAlpha(uint8 alpha, double scale) {
    return (uint8)(int32)((double)((float)alpha / 255.0f) * scale);
}
} // namespace

// 0x388C9C. Base flags are hard-wired to 6
// (WIDGET_FLAG_PRESERVE_ASPECT | 4; the 4 bit has no DWARF name
// in this TU, BELUM TERBUKTI) and the HID mapping to
// HID_MAPPING_GYM_ACTION (71), both TERAMATI. m_nLastSubsection
// is never initialised (quirk kept: left indeterminate here too,
// so the first Update may or may not count as a subsection
// change). m_fDragDirection is set to 1 but never read by any
// function of this class (TERAMATI in this TU).
CWidgetThumbCircle::CWidgetThumbCircle(
    char const* pszSprite, WidgetPosition const& WidgetPos)
    : CWidget(pszSprite, WidgetPos,
              WIDGET_FLAG_PRESERVE_ASPECT | 4u,
              HID_MAPPING_GYM_ACTION) {
    SetTexture(m_SpriteIndicator,
               const_cast<char*>("hud_analognub"), true);
    m_vecIndicatorOrigin = CVector2D(0.0f, 0.0f);
    m_vecMouseToOrigin = CVector2D(0.0f, 0.0f);
    m_fPower = 0.0f;
    m_fLosePowerRate = 0.5f;
    m_fGainPowerRate = 0.75f;
    m_fDragDirection = 1.0f;
}

// 0x388D24.
void CWidgetThumbCircle::Update() {
    CWidget::Update();
    ManageAlpha();

    // Split the screen rect: the top strip is the lower 22.5%
    // (TERAMATI constant), the bottom strip is everything above
    // it plus a 1px overlap into the top strip (quirk: the two
    // strips overlap by 1 and neither is the "top" its name
    // suggests in screen terms).
    float const left = m_RectScreen.left;
    float const top = m_RectScreen.top;
    float const right = m_RectScreen.right;
    float const bottom = m_RectScreen.bottom;
    float const split =
        bottom + std::fabs(top - bottom) * 0.225f;
    m_RectTop = CRect(left, split, right, bottom);
    m_RectBottom = CRect(left, top, right, split + 1.0f);
    // Client circle inscribed in the bottom strip: centre of
    // that strip, half-extent 0.75 * its height / 2 on both axes
    // (TERAMATI; the width plays no part).
    float const centreX = (left + right) * 0.5f;
    float const centreY = (split + 1.0f + top) * 0.5f;
    float const half =
        std::fabs(top - (split + 1.0f)) * 0.75f * 0.5f;
    m_RectClient = CRect(centreX - half, centreY + half,
                         centreX + half, centreY - half);

    // Power drains every frame, floored at 0 (double math,
    // TERAMATI).
    m_fPower = std::fmax(
        (float)((double)m_fPower -
                m_fElapsedTime * (double)m_fLosePowerRate),
        0.0f);

    if (m_pInitialTouchWidget[m_nTouchIndex] == this &&
        CTouchInterface::IsTouchDown(m_nTouchIndex)) {
        CVector2D const touch =
            CTouchInterface::GetTouchPosition(m_nTouchIndex);
        m_vecMouseToOrigin.x = touch.x - centreX;
        m_vecMouseToOrigin.y =
            touch.y - (top + bottom) * 0.5f;
    }

    float x = m_vecMouseToOrigin.x;
    float y = m_vecMouseToOrigin.y;
    if (x == 0.0f && y == 0.0f) {
        // Dead centre defaults to pointing down (TERAMATI).
        x = 0.0f;
        y = -1.0f;
        m_vecMouseToOrigin = CVector2D(x, y);
    }
    float const lengthSq = y * y + x * x;
    if (lengthSq > 0.0f) {
        float const inv = 1.0f / std::sqrt(lengthSq);
        x = x * inv;
        y = y * inv;
        m_vecMouseToOrigin = CVector2D(x, y);
    } else {
        // Unreachable for finite non-zero input; the original
        // writes only x=1 and leaves y as-is (quirk kept).
        x = 1.0f;
        m_vecMouseToOrigin.x = 1.0f;
    }
    float const radius =
        std::fabs(m_RectClient.right - m_RectClient.left) * 0.5f;
    x = x * radius;
    y = y * radius;
    m_vecMouseToOrigin = CVector2D(x, y);

    // Eight subsections around the circle, offset by pi/2
    // (TERAMATI constants 1.5707964 / 6.2831855 / 0.78539819).
    // Entering a new subsection gains power, capped at 1; the
    // gain is gainRate * 0.125 regardless of elapsed time
    // (quirk kept).
    float angle = std::atan2(y, x) + 1.5707964f;
    if (angle < 0.0f)
        angle += 6.2831855f;
    int32 const subsection = (int32)(angle / 0.78539819f);
    if (subsection != m_nLastSubsection) {
        m_nLastSubsection = subsection;
        m_fPower = std::fmin(
            m_fPower + m_fGainPowerRate * 0.125f, 1.0f);
    }
}

// 0x388F34.
void CWidgetThumbCircle::Draw() {
    if (m_Color.a == 0)
        return;
    if (ext::GetInputType() == 1)
        return;

    // Black gradient strips: alpha 100/100/255/255 scaled by the
    // widget alpha (TERAMATI), recomputed identically for the
    // bottom strip.
    for (int32 i = 0; i < 2; i++) {
        ext::DrawRect4(i == 0 ? m_RectTop : m_RectBottom,
                       CRGBA(0, 0, 0, ScaledAlpha(m_Color.a, 100.0)),
                       CRGBA(0, 0, 0, ScaledAlpha(m_Color.a, 100.0)),
                       CRGBA(0, 0, 0, ScaledAlpha(m_Color.a, 255.0)),
                       CRGBA(0, 0, 0, ScaledAlpha(m_Color.a, 255.0)));
    }

    ext::SpriteDraw(m_Sprite, m_RectClient, m_Color);

    // Indicator nub at client centre + mouse offset, half-extent
    // 0.175 * client width (TERAMATI).
    float const centreX =
        (m_RectClient.left + m_RectClient.right) * 0.5f +
        m_vecMouseToOrigin.x;
    float const centreY =
        (m_RectClient.top + m_RectClient.bottom) * 0.5f +
        m_vecMouseToOrigin.y;
    float const nubHalf =
        std::fabs(m_RectClient.right - m_RectClient.left) *
        0.175f;
    ext::SpriteDraw(m_SpriteIndicator,
                    CRect(centreX - nubHalf, centreY + nubHalf,
                          centreX + nubHalf, centreY - nubHalf),
                    m_Color);

    // White frame inset into the top strip by 0.125 of its
    // height on every side (TERAMATI), alpha scaled to 40.
    float const frameInset =
        std::fabs(m_RectTop.top - m_RectTop.bottom) * 0.125f;
    CRect const frame(m_RectTop.left + frameInset,
                      m_RectTop.top - frameInset,
                      m_RectTop.right - frameInset,
                      m_RectTop.bottom + frameInset);
    CSprite2d::DrawRect(
        frame, CRGBA(255, 255, 255, ScaledAlpha(m_Color.a, 40.0)));

    // Power bar inside the frame, inset by 0.075 of the top
    // strip height; width scaled by m_fPower (TERAMATI). The
    // gradient colour is computed twice, identically (quirk
    // kept), from 1 - power.
    float const barInset =
        std::fabs(m_RectTop.top - m_RectTop.bottom) * 0.075f;
    float const barLeft = frame.left + barInset;
    float const barWidth =
        std::fabs(frame.right - frame.left) - 2.0f * barInset;
    CRect const bar(barLeft, frame.top - barInset,
                    barLeft + m_fPower * barWidth,
                    frame.bottom + barInset);
    ext::DrawRect4(bar, CRGBA(0, 255, 0, m_Color.a),
                   GetGradientColor(1.0f - m_fPower, m_Color.a),
                   CRGBA(0, 255, 0, m_Color.a),
                   GetGradientColor(1.0f - m_fPower, m_Color.a));
}

// 0x3892E4.
float CWidgetThumbCircle::GetWidgetValue() { return m_fPower; }

// 0x3892EC. Sets the lose rate, not the power (TERAMATI quirk):
// 0.5 + value * 0.125, unclamped.
void CWidgetThumbCircle::SetWidgetValue(float value) {
    m_fLosePowerRate = 0.5f + value * 0.125f;
}
