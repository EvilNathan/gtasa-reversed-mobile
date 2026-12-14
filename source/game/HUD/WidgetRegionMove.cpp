#include "WidgetRegionMove.h"

#include <cmath>
#include <cstring>

// CWidgetRegionMove, reversed from libGTASA.so arm64
// 0x381EA0..0x382650 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original are
// kept and noted inline.

namespace moveext {
// CPad::GetPad(int); byte at +0x145 is bHasJetPack (INFERENSI,
// same offset CWidgetRegionLook::IsTouched reads via the pad).
void* GetPad(int32 pad) asm("_ZN4CPad6GetPadEi");
// CSprite2d::Draw(CRect const&, CRGBA const&); not declared on
// the minimal CSprite2d in HUD/Widget.h.
void SpriteDraw(void* sprite, CRect const& rect, CRGBA const& colour)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA");

// RsGlobal: only the screen size fields are claimed (TERAMATI:
// int32 width at +0x08, height at +0x0C).
struct RsGlobalType {
    uint8 pad00[8];
    int32 maximumWidth;  // 0x08
    int32 maximumHeight; // 0x0C
};
extern RsGlobalType RsGlobal asm("RsGlobal");
} // namespace moveext

namespace {
// Touch radius in pixels; multiplication order TERAMATI.
float TouchRadius(CWidgetRegionMove const& w) {
    return w.m_fTouchLimit *
           (w.m_fScaleX *
            ((float)moveext::RsGlobal.maximumWidth / 640.0f));
}
} // namespace

// 0x381EA0. Flags 32 = WIDGET_FLAG_ALLOW_EARLY_TOUCH, mapping
// HID_MAPPING_PED_MOVE_X (TERAMATI immediates).
CWidgetRegionMove::CWidgetRegionMove(char const* textureName,
                                     WidgetPosition const& pos)
    : CWidgetRegion(textureName, pos,
                    (int32)WIDGET_FLAG_ALLOW_EARLY_TOUCH,
                    HID_MAPPING_PED_MOVE_X),
      m_fRadians(0.0f),
      m_fTouchLimit(0.45f),
      m_vecIndicatorOrigin(0.0f, 0.0f),
      m_vecTouchAnchorInternal(0.0f, 0.0f) {
    SetTexture(m_SpriteIndicator,
               const_cast<char*>("hud_analognub"), true);
}

// 0x3825D4 (D2) / 0x382608 (D0): destroys m_SpriteIndicator,
// then ~CWidget directly (CWidgetRegion dtor inline-empty).
CWidgetRegionMove::~CWidgetRegionMove() {}

// 0x3820FC. Quirk (TERAMATI): only the left bound clamps x
// (fmax) and only the bottom bound clamps y (fmin against
// height - radius); the other two sides are not clamped.
void CWidgetRegionMove::ClampInternalTouchAnchor() {
    float radius = TouchRadius(*this);
    CVector2D const& anchor = m_vecTouchAnchor[m_nTouchIndex];
    m_vecTouchAnchorInternal.x = std::fmax(anchor.x, radius);
    m_vecTouchAnchorInternal.y =
        std::fmin(anchor.y,
                  (float)moveext::RsGlobal.maximumHeight - radius);
}

// 0x381F08
void CWidgetRegionMove::Update() {
    CWidgetRegion::Update();

    // Jetpack widens the touch limit 0.45 -> 0.495 (TERAMATI
    // table at 0x73E380 indexed by the pad byte != 0).
    uint8 hasJetPack =
        static_cast<uint8*>(moveext::GetPad(0))[0x145];
    m_fTouchLimit = hasJetPack ? 0.495f : 0.45f;
    ClampInternalTouchAnchor(); // inlined in the original

    // Alpha: full when enabled, touched and the internal anchor
    // is inside; fades out while inside; 0 outside.
    // CoordsAreInsideWidget is called a second time on the
    // not-full path even when it just returned false (quirk,
    // TERAMATI).
    if (m_bEnabled && CTouchInterface::IsTouchDown(m_nTouchIndex) &&
        CoordsAreInsideWidget(m_vecTouchAnchorInternal, false)) {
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

    CVector2D pos = CTouchInterface::GetTouchPosition(m_nTouchIndex);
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
        m_vecIndicatorOrigin.x = m_vecTouchAnchorInternal.x + dx;
        m_vecIndicatorOrigin.y = m_vecTouchAnchorInternal.y + dy;
    }

    // Radians are recomputed even when not touched (quirk,
    // TERAMATI).
    if (dy == 0.0f && dx == 0.0f) {
        m_fRadians = 0.0f;
    } else {
        float radians = std::atan2(dy, dx) + 1.57079637f;
        m_fRadians = radians;
        if (radians < 0.0f)
            m_fRadians = radians + 6.28318548f;
    }
}

// 0x382158. Nothing is drawn at alpha 0 (TERAMATI); the outer
// sprite uses the touch radius, the indicator nub 0.15 of the
// un-limited radius (TERAMATI constant at 0x73ABA8).
void CWidgetRegionMove::Draw() {
    if (!m_Color.a)
        return;
    float radius = TouchRadius(*this);
    CRect rect(m_vecTouchAnchorInternal.x - radius,
               m_vecTouchAnchorInternal.y + radius,
               m_vecTouchAnchorInternal.x + radius,
               m_vecTouchAnchorInternal.y - radius);
    moveext::SpriteDraw(&m_Sprite, rect, m_Color);

    float nubRadius =
        m_fScaleX *
        ((float)moveext::RsGlobal.maximumWidth / 640.0f) * 0.15f;
    CRect nubRect(m_vecIndicatorOrigin.x - nubRadius,
                  m_vecIndicatorOrigin.y + nubRadius,
                  m_vecIndicatorOrigin.x + nubRadius,
                  m_vecIndicatorOrigin.y - nubRadius);
    moveext::SpriteDraw(&m_SpriteIndicator, nubRect, m_Color);
}

// 0x38223C
bool CWidgetRegionMove::IsTouched(CVector2D* coords) {
    if (CHID::Implements(HID_MAPPING_PED_MOVE_X) &&
        CHID::Implements(HID_MAPPING_PED_MOVE_Y)) {
        // IsPressed is called with coords / &coords->y (or
        // nullptr) first, then again with nullptr to decide
        // (quirk, TERAMATI).
        CHID::IsPressed(HID_MAPPING_PED_MOVE_X,
                        coords ? &coords->x : nullptr);
        CHID::IsPressed(HID_MAPPING_PED_MOVE_Y,
                        coords ? &coords->y : nullptr);
        if (CHID::IsPressed(HID_MAPPING_PED_MOVE_X, nullptr) ||
            CHID::IsPressed(HID_MAPPING_PED_MOVE_Y, nullptr)) {
            if (coords) {
                coords->x *= 128.0f;
                coords->y *= 128.0f;
            }
            return true;
        }
        // Neither pressed: falls through to the touch path.
    }
    if (coords) {
        float radius = TouchRadius(*this);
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

// 0x38234C. Crouch mapping (TERAMATI immediate 4).
bool CWidgetRegionMove::IsDoubleTapped() {
    if (CHID::Replaces(HID_MAPPING_CROUCH))
        return CHID::IsReleased(HID_MAPPING_CROUCH);
    if (CHID::Implements(HID_MAPPING_CROUCH) &&
        CHID::IsReleased(HID_MAPPING_CROUCH))
        return true;
    return GetNumTapsInTime(0.33f) > 1;
}

// 0x3823BC. this is unused (TERAMATI). Left/up pass flag true,
// right/down and the plain "widget_ped_move" pass false; the
// vehicle steer names map onto the ped-move mappings (TERAMATI
// strstr order and immediates).
void CWidgetRegionMove::DrawHelpIcon(char const* name, float x,
                                     float y, float z, int32 type) {
    if (std::strstr(name, "widget_ped_move_left") ||
        std::strstr(name, "widget_vehicle_steer_left")) {
        CHID::DrawHelpIcon(name, HID_MAPPING_PED_MOVE_X, x, y, z,
                           type, true);
    } else if (std::strstr(name, "widget_ped_move_right") ||
               std::strstr(name, "widget_vehicle_steer_right")) {
        CHID::DrawHelpIcon(name, HID_MAPPING_PED_MOVE_X, x, y, z,
                           type, false);
    } else if (std::strstr(name, "widget_ped_move_up")) {
        CHID::DrawHelpIcon(name, HID_MAPPING_PED_MOVE_Y, x, y, z,
                           type, true);
    } else if (std::strstr(name, "widget_ped_move_down")) {
        CHID::DrawHelpIcon(name, HID_MAPPING_PED_MOVE_Y, x, y, z,
                           type, false);
    } else if (std::strstr(name, "widget_ped_move")) {
        CHID::DrawHelpIcon(name, HID_MAPPING_PED_MOVE_X, x, y, z,
                           type, false);
    }
}

// 0x3824E4. Skips CWidgetRegion::OnInitialTouch (TERAMATI: it
// calls CWidget::OnInitialTouch directly; the clamp is inlined
// in the original).
void CWidgetRegionMove::OnInitialTouch() {
    CWidget::OnInitialTouch();
    ClampInternalTouchAnchor();
    m_vecIndicatorOrigin = m_vecTouchAnchorInternal;
}

// 0x382560. GetTouchPosition is called twice, x from the first
// call and y from the second (quirk, TERAMATI). IsTouched is a
// virtual call with nullptr coords.
void CWidgetRegionMove::GetWidgetValue2(float* a, float* b) {
    if (IsTouched(nullptr)) {
        *a = CTouchInterface::GetTouchPosition(m_nTouchIndex).x -
             m_vecTouchAnchorInternal.x;
        *b = CTouchInterface::GetTouchPosition(m_nTouchIndex).y -
             m_vecTouchAnchorInternal.y;
    } else {
        *a = 0.0f;
        *b = 0.0f;
    }
}
