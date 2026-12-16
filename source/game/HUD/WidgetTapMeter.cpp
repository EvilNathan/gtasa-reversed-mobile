#include "WidgetTapMeter.h"

#include "../Core/Stats.h" // CStats::GetStatValue (canonical)
#include "../Core/Timer.h" // CTimer::m_snTimeInMilliseconds

#include <cmath>

// CWidgetTapMeter, reversed from libGTASA.so arm64
// 0x388784..0x388C9C (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original are
// kept and noted inline.

namespace ext { // external symbols, original mangled names
void DrawRect4(CRect const& rect, CRGBA const& c1, CRGBA const& c2,
               CRGBA const& c3, CRGBA const& c4)
    asm("_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBAS5_S5_S5_");
void DrawRect1(CRect const& rect, CRGBA const& colour)
    asm("_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBA");
// WidgetIDs 43 is WIDGET_TAP_METER_BUTTON (TouchInterface.h).
bool TouchIsReleased(int32 widgetId, CVector2D* coords, int32 type)
    asm("_ZN15CTouchInterface10IsReleasedENS_9WidgetIDsEP9CVector2Di");
} // namespace ext

namespace {
// fmaxnm/fminnm clamp: a NaN input yields the bound, not NaN
// (TERAMATI; std::fmax/fmin have the same NaN rule).
float Clamp01(float value) {
    return std::fmin(std::fmax(value, 0.0f), 1.0f);
}

// Seconds stamp written on construction and on a successful
// tap/release; nothing in this TU reads it back (TERAMATI).
float StateTimeNow() {
    return (float)CTimer::m_snTimeInMilliseconds / 1000.0f;
}

// Truncating alpha scale, no clamping; the division is float,
// the multiply double (TERAMATI).
uint8 AlphaScaled(uint8 alpha, double scale) {
    return (uint8)(int32)((double)(alpha / 255.0f) * scale);
}
} // namespace

// 0x388784. Base flags 6, no HID mapping; level starts at 0
// rising at rate 1, success window [0, 0.1] until the first
// Update recomputes the max (TERAMATI).
CWidgetTapMeter::CWidgetTapMeter(char const* pszSprite,
                                 WidgetPosition const& widgetPos)
    : CWidget(pszSprite, widgetPos, 6, HID_MAPPING_UNKNOWN),
      m_nState(STATE_ANIMATING), m_fStateTime(StateTimeNow()),
      m_fLevel(0.0f), m_fLevelInc(1.0f), m_fLevelRate(1.0f),
      m_fSuccessLevelMin(0.0f), m_fSuccessLevelMax(0.1f) {}

// 0x388804. Quirks (TERAMATI): the success max is recomputed
// from stat 23 on every Update whatever the state; the
// displaying-results state falls back to animating on the
// very next Update (m_fStateTime is never consulted); any
// other state value freezes the level; the level integration
// is double precision and the direction flips only when the
// clamped level lands exactly on 0 or 1.
void CWidgetTapMeter::Update() {
    CWidget::Update();
    m_RectClient = CRect(m_RectScreen.left + 3.0f,
                         m_RectScreen.top - 3.0f,
                         m_RectScreen.right - 3.0f,
                         m_RectScreen.bottom + 3.0f);
    ManageAlpha();

    float const stat = CStats::GetStatValue(23);
    m_fSuccessLevelMax =
        Clamp01((stat - 50.0f) / 950.0f) * 0.2f + 0.1f;

    if (m_nState == STATE_DISPLAYING_RESULTS) {
        m_nState = STATE_ANIMATING;
        return;
    }
    if (m_nState != STATE_ANIMATING)
        return;

    m_fLevel = Clamp01((float)((double)m_fLevel +
                               (double)m_fElapsedTime *
                                   (double)m_fLevelInc *
                                   (double)m_fLevelRate));
    if (m_fLevel == 0.0f || m_fLevel == 1.0f)
        m_fLevelInc = -m_fLevelInc;
}

// 0x3888F4. Quirks (TERAMATI): the level bar is drawn from
// the client rect inset by 3, but the success zone mixes
// m_RectScreen left/right with m_RectClient top/bottom;
// GetGradientColor is called twice with identical arguments
// for the two bottom corners; panel alpha is a/255*100 for
// the top corners and a/255*255 for the bottom ones.
void CWidgetTapMeter::Draw() {
    if (m_Color.a == 0)
        return;
    uint8 const alpha = m_Color.a;

    ext::DrawRect4(m_RectScreen,
                   CRGBA(0, 0, 0, AlphaScaled(alpha, 100.0)),
                   CRGBA(0, 0, 0, AlphaScaled(alpha, 100.0)),
                   CRGBA(0, 0, 0, AlphaScaled(alpha, 255.0)),
                   CRGBA(0, 0, 0, AlphaScaled(alpha, 255.0)));

    float const clientHeight =
        std::fabs(m_RectClient.top - m_RectClient.bottom) - 6.0f;
    CRect const levelRect(
        m_RectClient.left + 3.0f, m_RectClient.top - 3.0f,
        m_RectClient.right - 3.0f,
        (m_RectClient.top - 3.0f) - m_fLevel * clientHeight);
    ext::DrawRect4(levelRect, CRGBA(0, 255, 0, alpha),
                   CRGBA(0, 255, 0, alpha),
                   GetGradientColor(1.0f - m_fLevel, alpha),
                   GetGradientColor(1.0f - m_fLevel, alpha));

    CRect const successRect(
        m_RectScreen.left + 1.0f,
        (m_RectClient.top - 3.0f) -
            m_fSuccessLevelMax * clientHeight,
        m_RectScreen.right - 1.0f, m_RectClient.top - 1.0f);
    ext::DrawRect1(successRect,
                   CRGBA(128, 128, 128,
                         (uint8)(int32)(alpha * 0.75f)));
}

// 0x388B44. Succeeds only while animating with the level
// inside [min, max]; a NaN level fails both compares and
// returns false (TERAMATI).
bool CWidgetTapMeter::RespondToTap() {
    if (m_nState != STATE_ANIMATING)
        return false;
    if (!(m_fLevel >= m_fSuccessLevelMin))
        return false;
    if (!(m_fLevel <= m_fSuccessLevelMax))
        return false;
    m_nState = STATE_DISPLAYING_RESULTS;
    m_fStateTime = StateTimeNow();
    return true;
}

// 0x388BBC. The coords argument is ignored; release is the
// tap-meter button's release or this widget being the
// released widget for its touch index (TERAMATI). Quirk: the
// min compare is a bare b.lt, so a NaN level passes it and
// only the max compare rejects NaN.
bool CWidgetTapMeter::IsReleased(CVector2D* /*coords*/) {
    if (!ext::TouchIsReleased(43, nullptr, 1) &&
        m_pReleasedWidget[m_nTouchIndex] != this)
        return false;
    if (m_nState != STATE_ANIMATING)
        return false;
    if (m_fLevel < m_fSuccessLevelMin)
        return false;
    if (!(m_fLevel <= m_fSuccessLevelMax))
        return false;
    m_nState = STATE_DISPLAYING_RESULTS;
    m_fStateTime = StateTimeNow();
    return true;
}

// 0x388C58. Sets the level rate, not the level (TERAMATI).
void CWidgetTapMeter::SetWidgetValue(float value) {
    m_fLevelRate = 1.0f + value * 0.125f;
}
