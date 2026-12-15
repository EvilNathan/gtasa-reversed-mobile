#include "WidgetRegionSteer.h"

#include <cmath>

// CWidgetRegionSteer, reversed from libGTASA.so arm64
// 0x383A98..0x384024 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original
// are kept and noted inline.

namespace steerext {
// CSprite2d::Draw(CRect const&, CRGBA const&); not declared on
// the minimal CSprite2d in HUD/Widget.h.
void SpriteDraw(void* sprite, CRect const& rect,
                CRGBA const& colour)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA");

// MobileSettings::settings (0x8BEB38): only the int32 at
// +0x3A8 read by Update is claimed (TERAMATI offset/type;
// its setting name is BELUM TERBUKTI).
extern int32 MobileSettings_settings[]
    asm("_ZN14MobileSettings8settingsE");

// RsGlobal: only the screen size fields are claimed
// (TERAMATI: int32 width at +0x08, height at +0x0C).
struct RsGlobalType {
    uint8 pad00[8];
    int32 maximumWidth;  // 0x08
    int32 maximumHeight; // 0x0C
};
extern RsGlobalType RsGlobal asm("RsGlobal");
} // namespace steerext

namespace {
// Touch radius in pixels; multiplication order TERAMATI:
// limit * (scaleX * (width / 640)).
float TouchRadius(CWidgetRegionSteer const& w) {
    return w.m_fTouchLimit *
           (w.m_fScaleX *
            ((float)steerext::RsGlobal.maximumWidth / 640.0f));
}
} // namespace

// 0x383A98. Flags 32 = WIDGET_FLAG_ALLOW_EARLY_TOUCH, mapping
// HID_MAPPING_UNKNOWN (0) (TERAMATI immediates; quirk: unlike
// CWidgetRegionMove it does not claim a steer mapping).
CWidgetRegionSteer::CWidgetRegionSteer(
    char const* textureName, WidgetPosition const& pos)
    : CWidgetRegion(textureName, pos,
                    (int32)WIDGET_FLAG_ALLOW_EARLY_TOUCH,
                    HID_MAPPING_UNKNOWN),
      m_fTouchLimit(0.275f),
      m_vecIndicatorOrigin(0.0f, 0.0f),
      m_vecTouchAnchorInternal(0.0f, 0.0f) {
    SetTexture(m_SpriteIndicator,
               const_cast<char*>("hud_analognub"), true);
}

// 0x383FA8 (D2) / 0x383FDC (D0): destroys m_SpriteIndicator,
// then ~CWidget directly (CWidgetRegion dtor inline-empty).
CWidgetRegionSteer::~CWidgetRegionSteer() {}

// 0x383C30. Quirk (TERAMATI): only the left bound clamps x
// (fmax) and only the bottom bound clamps y (fmin against
// height - radius); the other two sides are not clamped.
void CWidgetRegionSteer::ClampInternalTouchAnchor() {
    float radius = TouchRadius(*this);
    CVector2D const& anchor = m_vecTouchAnchor[m_nTouchIndex];
    m_vecTouchAnchorInternal.x = std::fmax(anchor.x, radius);
    m_vecTouchAnchorInternal.y =
        std::fmin(anchor.y,
                  (float)steerext::RsGlobal.maximumHeight -
                      radius);
}

// 0x383B00. Unlike CWidgetRegionMove::Update, the indicator
// origin is NOT moved here (that happens in IsTouched,
// TERAMATI); Update only refreshes the limit, clamps the
// anchor and fades alpha.
void CWidgetRegionSteer::Update() {
    CWidgetRegion::Update();

    // Limit from the settings int32 at +0x3A8:
    // value / -100.0f + 0.65f (TERAMATI constants/order;
    // e.g. 20 -> 0.45, 0 -> 0.65).
    m_fTouchLimit =
        (float)steerext::MobileSettings_settings[0x3A8 / 4] /
            -100.0f +
        0.65f;
    ClampInternalTouchAnchor(); // inlined in the original

    // Alpha: full when enabled, touched and the internal
    // anchor is inside; fades out while inside; 0 outside.
    // CoordsAreInsideWidget is called a second time on the
    // not-full path even when it just returned false (quirk,
    // TERAMATI).
    if (m_bEnabled &&
        CTouchInterface::IsTouchDown(m_nTouchIndex) &&
        CoordsAreInsideWidget(m_vecTouchAnchorInternal,
                              false)) {
        m_Color.a = 255;
    } else if (CoordsAreInsideWidget(m_vecTouchAnchorInternal,
                                     false)) {
        double alpha = (double)m_Color.a -
                       m_fElapsedTime * (double)m_fFadeRate;
        m_Color.a =
            (uint8)(int32)std::fmax((float)alpha, 0.0f);
    } else {
        m_Color.a = 0;
    }
}

// 0x383C8C. Quirk (TERAMATI): Draw first calls the virtual
// IsTouched(nullptr) — with its indicator-moving side
// effects — and draws nothing when it returns false, even
// at full alpha; the alpha-0 check comes second. The outer
// sprite uses the touch radius around the internal anchor,
// the indicator nub 0.15 of the un-limited radius around
// the indicator origin (TERAMATI constant at 0x73ABA8).
void CWidgetRegionSteer::Draw() {
    if (!IsTouched(nullptr))
        return;
    if (!m_Color.a)
        return;
    float radius = TouchRadius(*this);
    CRect rect(m_vecTouchAnchorInternal.x - radius,
               m_vecTouchAnchorInternal.y + radius,
               m_vecTouchAnchorInternal.x + radius,
               m_vecTouchAnchorInternal.y - radius);
    steerext::SpriteDraw(&m_Sprite, rect, m_Color);

    float nubRadius =
        m_fScaleX *
        ((float)steerext::RsGlobal.maximumWidth / 640.0f) *
        0.15f;
    CRect nubRect(m_vecIndicatorOrigin.x - nubRadius,
                  m_vecIndicatorOrigin.y + nubRadius,
                  m_vecIndicatorOrigin.x + nubRadius,
                  m_vecIndicatorOrigin.y - nubRadius);
    steerext::SpriteDraw(&m_SpriteIndicator, nubRect, m_Color);
}

// 0x383D84
bool CWidgetRegionSteer::IsTouched(CVector2D* coords) {
    // Quirk (TERAMATI): either steer mapping being
    // implemented enters the HID path (CWidgetRegionMove
    // requires both of its mappings).
    if (CHID::Implements(HID_MAPPING_VEHICLE_STEER_X) ||
        CHID::Implements(HID_MAPPING_VEHICLE_STEER_Y)) {
        // IsPressed is called with coords / &coords->y (or
        // nullptr) first, then again with nullptr to decide
        // (quirk, TERAMATI).
        CHID::IsPressed(HID_MAPPING_VEHICLE_STEER_X,
                        coords ? &coords->x : nullptr);
        CHID::IsPressed(HID_MAPPING_VEHICLE_STEER_Y,
                        coords ? &coords->y : nullptr);
        if (CHID::IsPressed(HID_MAPPING_VEHICLE_STEER_X,
                            nullptr) ||
            CHID::IsPressed(HID_MAPPING_VEHICLE_STEER_Y,
                            nullptr)) {
            if (coords) {
                coords->x *= 128.0f;
                coords->y *= 128.0f;
            }
            return true;
        }
        // Neither pressed: falls through to the touch path.
    }

    // Touch path: clamp the touch offset to the radius and,
    // while touched down, move the indicator origin (side
    // effect even for nullptr coords, e.g. from Draw;
    // TERAMATI).
    CVector2D pos =
        CTouchInterface::GetTouchPosition(m_nTouchIndex);
    float dx = pos.x - m_vecTouchAnchorInternal.x;
    float dy = pos.y - m_vecTouchAnchorInternal.y;
    float radius = TouchRadius(*this);
    float length = std::sqrt(dx * dx + dy * dy);
    if (length > radius) {
        // 1 / (length / radius), not radius / length (quirk,
        // TERAMATI).
        float scale = 1.0f / (length / radius);
        dx *= scale;
        dy *= scale;
    }
    if (CTouchInterface::IsTouchDown(m_nTouchIndex)) {
        m_vecIndicatorOrigin.x =
            m_vecTouchAnchorInternal.x + dx;
        m_vecIndicatorOrigin.y =
            m_vecTouchAnchorInternal.y + dy;
    }

    if (coords) {
        float inv = 1.0f / radius;
        coords->x = (m_vecIndicatorOrigin.x -
                     m_vecTouchAnchorInternal.x) *
                    inv * 128.0f;
        coords->y = (m_vecIndicatorOrigin.y -
                     m_vecTouchAnchorInternal.y) *
                    inv * 128.0f;
    }
    return CWidget::IsTouched(coords);
}

// 0x383F2C. Skips CWidgetRegion::OnInitialTouch (TERAMATI:
// it calls CWidget::OnInitialTouch directly; the clamp is
// inlined in the original).
void CWidgetRegionSteer::OnInitialTouch() {
    CWidget::OnInitialTouch();
    ClampInternalTouchAnchor();
    m_vecIndicatorOrigin = m_vecTouchAnchorInternal;
}
