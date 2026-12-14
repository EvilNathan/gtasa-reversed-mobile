#include "WidgetSlider.h"

#include <cmath>
#include <cstdio>
#include <cstring>

// CWidgetSlider, reversed from libGTASA.so arm64
// 0x387B20..0x388768 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original are
// kept and noted inline.

namespace ext { // external symbols, original mangled names
void SpriteDraw(CSprite2d& sprite, CRect const& rect,
                CRGBA const& colour)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA"); // 0x6ED6E0
bool TouchIsTouched(CTouchInterface::WidgetIDs id, CVector2D* coords,
                    int32 type)
    asm("_ZN15CTouchInterface9IsTouchedENS_9WidgetIDsEP9CVector2Di");
                                                // 0x36FC60
void AsciiToGxtChar(char const* ascii, uint16* gxt)
    asm("_Z14AsciiToGxtCharPKcPt");             // 0x6CBEF0

// RsGlobal (0xC9B320): only the screen size fields are claimed.
struct RsGlobalType {
    uint8 pad00[8];
    int32 maximumWidth;  // 0x08
    int32 maximumHeight; // 0x0C
};
extern RsGlobalType RsGlobal asm("RsGlobal");
} // namespace ext

namespace {
// Sprite drawn twice: black shadow copy offset by (-2,+2,+2,-2)
// (TERAMATI rodata vec4), then the colour with its alpha scaled
// by the widget alpha (truncating, no clamp).
void DrawShadowed(CSprite2d& sprite, CRect const& rect,
                  CRGBA const& colour, uint8 widgetAlpha) {
    ext::SpriteDraw(sprite,
                    CRect(rect.left - 2.0f, rect.top + 2.0f,
                          rect.right + 2.0f, rect.bottom - 2.0f),
                    CRGBA(0, 0, 0, widgetAlpha));
    ext::SpriteDraw(
        sprite, rect,
        CRGBA(colour.r, colour.g, colour.b,
              (uint8)(int32)((float)colour.a / 255.0f *
                             (float)widgetAlpha)));
}
} // namespace

// 0x387B20. Base HID mapping is hard-wired to UNKNOWN
// (TERAMATI). Default notch values run 1..100; numNotches is
// not clamped to the 100-entry array (quirk), and numNotches==1
// divides by zero, leaving values[0] NaN (quirk).
CWidgetSlider::CWidgetSlider(
    char const* textureName, WidgetPosition const& pos,
    uint32 sliderFlags, uint32 widgetFlags, uint32 numNotches,
    CTouchInterface::WidgetIDs leftControlButtonID,
    CTouchInterface::WidgetIDs rightControlButtonID)
    : CWidget(textureName, pos, widgetFlags, HID_MAPPING_UNKNOWN),
      m_LeftControlButtonID(leftControlButtonID),
      m_RightControlButtonID(rightControlButtonID),
      m_ColorBar(0, 0, 255, 255), m_ColorThumb(255, 0, 0, 255) {
    std::memset(m_fNotchValues, 0, sizeof(m_fNotchValues));
    m_nSliderFlags = sliderFlags;
    m_fSliderPosition = 0.0f;
    m_nCurrentNotch = 0;
    m_nNotches = (int32)numNotches;
    if (m_nNotches >= 1) {
        float step = 99.0f / (float)(m_nNotches - 1);
        for (int32 i = 0; i < m_nNotches; i++)
            m_fNotchValues[i] = step * (float)i + 1.0f;
    }
    SetTexture(m_SpriteThumb, const_cast<char*>("SliderThumb"),
               true);
    SetTexture(m_SpriteNotch, const_cast<char*>("White"), true);
}

// 0x388648: member sprites destruct in reverse, then the base
// (compiler-generated here, same order).
CWidgetSlider::~CWidgetSlider() {}

// 0x387CB4. No clamp to 100 entries; numNotches==1 divides by
// zero (quirk, as in the ctor).
void CWidgetSlider::SetupNotches(int32 numNotches, float min,
                                 float max) {
    m_nNotches = numNotches;
    if (m_nNotches >= 1) {
        float step = (max - min) / (float)(m_nNotches - 1);
        for (int32 i = 0; i < m_nNotches; i++)
            m_fNotchValues[i] = step * (float)i + min;
    }
}

// 0x387CF4.
void CWidgetSlider::Update() {
    CWidget::Update();
    float step = 1.0f / ((float)m_nNotches - 1.0f);
    if (m_pInitialTouchWidget[m_nTouchIndex] == this) {
        CVector2D touch =
            CTouchInterface::GetTouchPosition(m_nTouchIndex);
        float position =
            (touch.x - m_RectBar.left) /
            std::fabs(m_RectBar.right - m_RectBar.left);
        position = std::fmin(std::fmax(position, 0.0f), 1.0f);
        m_fSliderPosition = position;
        m_nCurrentNotch = (int32)(position / step);
    } else if (!(m_nSliderFlags &
                 SLIDER_FLAGS_ALLOW_RANDOM_ACCESS)) {
        // Snap to the nearest notch. The floor-plus-remainder
        // form is the original's (TERAMATI); no clamping.
        int32 notch = (int32)std::floor(m_fSliderPosition / step +
                                        0.5f);
        float remainder =
            m_fSliderPosition - step * (float)notch;
        if (remainder >= step * 0.5f)
            notch++;
        m_nCurrentNotch = notch;
        m_fSliderPosition = step * (float)notch;
    }
    ManageAlpha();
    if (m_bEnabled &&
        (m_nSliderFlags & SLIDER_FLAGS_HAS_CONTROL_BUTTONS)) {
        float size = std::fabs(m_RectScreen.top -
                               m_RectScreen.bottom) *
                     0.75f;
        CWidget* left =
            CTouchInterface::m_pWidgets[m_LeftControlButtonID];
        if (left)
            left->SetScreenRect(
                CRect(m_RectBar.left, m_RectScreen.bottom + size,
                      m_RectBar.left - size, m_RectScreen.bottom));
        CWidget* right =
            CTouchInterface::m_pWidgets[m_RightControlButtonID];
        if (right)
            right->SetScreenRect(CRect(
                m_RectBar.right, m_RectScreen.bottom + size,
                m_RectBar.right + size, m_RectScreen.bottom));
        // Held control buttons drag the position at 0.4/s
        // (double math, TERAMATI); only the far side clamps.
        if (ext::TouchIsTouched(m_LeftControlButtonID, nullptr,
                                1)) {
            m_fSliderPosition = std::fmax(
                (float)((double)m_fSliderPosition +
                        m_fElapsedTime * (double)-0.4f),
                0.0f);
            m_nCurrentNotch =
                (int32)(m_fSliderPosition / step);
        }
        if (ext::TouchIsTouched(m_RightControlButtonID, nullptr,
                                1)) {
            m_fSliderPosition = std::fmin(
                (float)((double)m_fSliderPosition +
                        m_fElapsedTime * (double)0.4f),
                1.0f);
            m_nCurrentNotch =
                (int32)(m_fSliderPosition / step);
        }
    }
}

// 0x387F04.
void CWidgetSlider::Draw() {
    if (m_Color.a == 0)
        return;
    float thumbHalf = std::fmax(
        (float)GetScreenWidth() * 0.0125f, 5.5f);
    float barHalfHeight = std::fabs(m_RectScreen.top -
                                    m_RectScreen.bottom) *
                          0.2f;
    // Both bar top and bottom shift down by barHalfHeight
    // (TERAMATI, quirk kept).
    m_RectBar.left = m_RectScreen.left + thumbHalf;
    m_RectBar.top = m_RectScreen.top - barHalfHeight;
    m_RectBar.right = m_RectScreen.right - thumbHalf;
    m_RectBar.bottom = m_RectScreen.bottom - barHalfHeight;
    if (m_Sprite.m_pTexture)
        DrawShadowed(m_Sprite, m_RectBar, m_ColorBar, m_Color.a);
    if ((m_nSliderFlags & SLIDER_FLAGS_SHOW_NOTCHES) &&
        m_nNotches >= 1) {
        float stepX = std::fabs(m_RectBar.right -
                                m_RectBar.left) /
                      (float)(m_nNotches - 1);
        for (int32 i = 0; i < m_nNotches; i++) {
            float x = m_RectBar.left + stepX * (float)i;
            float halfHeight = std::fabs(m_RectScreen.top -
                                         m_RectScreen.bottom) *
                               0.2f;
            ext::SpriteDraw(
                m_SpriteNotch,
                CRect(x - 2.5f, m_RectBar.bottom + halfHeight,
                      x + 2.5f, m_RectBar.bottom - halfHeight),
                m_Color);
        }
    }
    float thumbX = m_RectBar.left +
                   m_fSliderPosition *
                       std::fabs(m_RectBar.right -
                                 m_RectBar.left);
    float thumbCentreY =
        m_RectBar.bottom +
        std::fabs(m_RectBar.top - m_RectBar.bottom) * 0.5f;
    CRect thumbRect(thumbX - thumbHalf,
                    thumbCentreY + 2.0f * thumbHalf,
                    thumbX + thumbHalf, thumbCentreY);
    DrawShadowed(m_SpriteThumb, thumbRect, m_ColorThumb,
                 m_Color.a);
    if (m_nSliderFlags & SLIDER_FLAGS_SHOW_NONE)
        return;
    CFont::SetFontStyle(1);
    CFont::SetBackground(0, 0);
    CFont::SetScale((float)ext::RsGlobal.maximumHeight / 448.0f);
    CFont::SetOrientation(0);
    // /640*640 is the original's (TERAMATI, quirk kept).
    CFont::SetCentreSize((float)ext::RsGlobal.maximumWidth /
                         640.0f * 640.0f);
    CFont::SetProportional(1);
    CFont::SetColor(CRGBA(255, 255, 255, m_Color.a));
    CFont::SetDropColor(CRGBA(0, 0, 0, m_Color.a));
    CFont::SetEdge(0);
    // Buffer sizes BELUM TERBUKTI (original sprintf is unbounded
    // into a stack buffer); ours are generously sized.
    char buffer[256];
    float value = GetWidgetValue();
    if (m_nSliderFlags & SLIDER_FLAGS_SHOW_PCT)
        std::sprintf(buffer, "%d%%", (int32)value);
    else if (m_nSliderFlags & SLIDER_FLAGS_SHOW_FLOATS)
        std::sprintf(buffer, "%.2f", (double)value);
    else if (m_nSliderFlags & SLIDER_FLAGS_SHOW_INTS)
        std::sprintf(buffer, "%d", (int32)value);
    else
        buffer[0] = '\0';
    uint16 gxtBuffer[256];
    ext::AsciiToGxtChar(buffer, gxtBuffer);
    CFont::PrintString((thumbRect.left + thumbRect.right) * 0.5f,
                       thumbRect.top, gxtBuffer);
}

// 0x3886D0.
char const* CWidgetSlider::GetName() { return "Slider"; }

// 0x38852C. Position exactly 1 reads the last notch instead of
// m_nCurrentNotch (which may be stale; quirk kept).
float CWidgetSlider::GetNotchedValue() {
    if (m_fSliderPosition == 1.0f)
        return m_fNotchValues[m_nNotches - 1];
    return m_fNotchValues[m_nCurrentNotch];
}

// 0x3884B0. Reads values[m_nCurrentNotch + 1] whenever the
// position is not exactly 1, even at the last notch (quirk).
float CWidgetSlider::GetTweenedValue() {
    if (m_fSliderPosition == 1.0f)
        return m_fNotchValues[m_nCurrentNotch];
    float step = 1.0f / ((float)m_nNotches - 1.0f);
    float fraction = std::fmod(m_fSliderPosition, step);
    float t = fraction * (1.0f / step);
    return m_fNotchValues[m_nCurrentNotch] +
           (m_fNotchValues[m_nCurrentNotch + 1] -
            m_fNotchValues[m_nCurrentNotch]) *
               t;
}

// 0x3886DC.
float CWidgetSlider::GetWidgetValue() {
    if (m_nSliderFlags & SLIDER_FLAGS_ALLOW_RANDOM_ACCESS)
        return GetTweenedValue();
    return GetNotchedValue();
}

// 0x388558. Only ascending ranges match; a value outside every
// notch interval (or fewer than 2 notches) leaves the position
// untouched, and m_nCurrentNotch is never updated (quirks).
void CWidgetSlider::SetWidgetValue(float value) {
    if (m_nNotches < 2)
        return;
    for (int32 i = 0; i < m_nNotches - 1; i++) {
        if (m_fNotchValues[i] <= value &&
            m_fNotchValues[i + 1] >= value) {
            float t = (value - m_fNotchValues[i]) /
                      (m_fNotchValues[i + 1] -
                       m_fNotchValues[i]);
            m_fSliderPosition =
                (t + (float)i) / ((float)m_nNotches - 1.0f);
            return;
        }
    }
}

// 0x3885C4. min exactly 50 forces 96 notches (TERAMATI special
// case); all 100 array entries are rewritten either way, each
// clamped above by max only.
void CWidgetSlider::SetSliderRange(float min, float max) {
    float intervals;
    if (min == 50.0f) {
        m_nNotches = 96;
        intervals = 95.0f;
    } else {
        intervals = (float)m_nNotches - 1.0f;
    }
    float step = (max - min) / intervals;
    for (int32 i = 0; i < 100; i++)
        m_fNotchValues[i] =
            std::fmin(min + step * (float)i, max);
}
