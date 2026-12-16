#include "WidgetRegionFlick.h"

#include "../Core/Pad.h" // CPad::GetPad, DisablePlayerControls

// CWidgetRegionFlick, reversed from libGTASA.so arm64
// 0x380D5C..0x381144 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original are
// kept and noted inline.

namespace flickext {
// CSprite2d::Draw(CRect const&, CRGBA const&); not declared on
// the minimal CSprite2d in HUD/Widget.h.
void SpriteDraw(CSprite2d& sprite, CRect const& rect,
                CRGBA const& colour)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA");
// CSprite2d::DrawRotated(CRect&, float, CRGBA const&) — the rect
// is a non-const reference in the original (TERAMATI mangling).
void SpriteDrawRotated(CSprite2d& sprite, CRect& rect, float angle,
                       CRGBA const& colour)
    asm("_ZN9CSprite2d11DrawRotatedER5CRectfRK5CRGBA");

// RsGlobal: only the screen size fields are claimed (TERAMATI:
// int32 width at +0x08, height at +0x0C).
struct RsGlobalType {
    uint8 pad00[8];
    int32 maximumWidth;  // 0x08
    int32 maximumHeight; // 0x0C
};
extern RsGlobalType RsGlobal asm("RsGlobal");
} // namespace flickext

namespace {
// File-scope arrow flags in the original (internal symbols
// bDrawRight 0x8EA1E0 / bDrawLeft 0x8EA1E4, TERAMATI); shared by
// every instance (quirk).
bool bDrawRight;
bool bDrawLeft;
} // namespace

// 0x380D5C. Flags 0, HID mapping unknown (TERAMATI registers);
// the arrow sprite is textured "Arrow" with force (TERAMATI).
CWidgetRegionFlick::CWidgetRegionFlick(char const* textureName,
                                       WidgetPosition const& pos)
    : CWidgetRegion(textureName, pos, 0, HID_MAPPING_UNKNOWN),
      m_nSteerAmount(0) {
    SetTexture(mSpriteArrow, const_cast<char*>("Arrow"), true);
}

// 0x380DB8. A flick past the anchor by more than width * 0.004883
// latches m_nSteerAmount to +/-128 until the touch is released
// (TERAMATI); while latched, further movement is ignored. The
// base IsTouched is called explicitly, skipping this override
// (TERAMATI). Boundary equality flicks neither way; a NaN touch x
// flicks left (quirk of the original fcmp/b.ge, TERAMATI).
void CWidgetRegionFlick::Update() {
    CWidgetRegion::Update();
    if (!CWidget::IsTouched(nullptr)) {
        bDrawRight = false;
        bDrawLeft = false;
        m_nSteerAmount = 0;
        return;
    }
    if (m_nSteerAmount)
        return;
    CVector2D pos = CTouchInterface::GetTouchPosition(m_nTouchIndex);
    float anchorX = m_vecTouchAnchor[m_nTouchIndex].x;
    float threshold =
        (float)flickext::RsGlobal.maximumWidth * 0.004883f;
    if (pos.x > anchorX + threshold) {
        bDrawRight = true;
        bDrawLeft = false;
        m_nSteerAmount = 128;
    } else if (!(pos.x >= anchorX - threshold)) {
        bDrawLeft = true;
        bDrawRight = false;
        m_nSteerAmount = -128;
    }
}

// 0x380E94. Draws the arrow beside the touch point while a flick
// is latched: right unrotated, left rotated by 3.14 (not pi,
// quirk, TERAMATI constants). Nothing is drawn while player
// controls are disabled or the widget is untouched; the touch
// position is fetched before the arrow flags are checked
// (TERAMATI order). The rect is square, half-extent
// width * 0.03125, centred at the touch point offset by
// (width * +/-0.032227, height * -0.065104) (TERAMATI fmadd).
void CWidgetRegionFlick::Draw() {
    CWidgetRegion::Draw();
    if (CPad::GetPad(0)->DisablePlayerControls)
        return;
    if (!CWidget::IsTouched(nullptr))
        return;
    CVector2D pos = CTouchInterface::GetTouchPosition(m_nTouchIndex);
    float offsetX;
    bool rotated;
    if (bDrawRight) {
        offsetX = 0.032227f;
        rotated = false;
    } else if (bDrawLeft) {
        offsetX = -0.032227f;
        rotated = true;
    } else {
        return;
    }
    float width = (float)flickext::RsGlobal.maximumWidth;
    float height = (float)flickext::RsGlobal.maximumHeight;
    float centreX = pos.x + width * offsetX;
    float centreY = pos.y + height * -0.065104f;
    float half = width * 0.03125f;
    CRect rect(centreX - half, centreY + half, centreX + half,
               centreY - half);
    CRGBA colour(255, 255, 255, 255);
    if (rotated)
        flickext::SpriteDrawRotated(mSpriteArrow, rect, 3.14f,
                                    colour);
    else
        flickext::SpriteDraw(mSpriteArrow, rect, colour);
}

// 0x381000. With a HID steer axis implemented, the axis values are
// read into coords first and their results discarded; a second
// pair of IsPressed(nullptr) calls decides (quirk, TERAMATI), and
// pressed coords are scaled by 128. Otherwise the base result is
// returned with coords overwritten by (m_nSteerAmount, 0) even
// when untouched, and the base is queried with nullptr, not the
// caller's coords (quirks, TERAMATI).
bool CWidgetRegionFlick::IsTouched(CVector2D* coords) {
    if (CHID::Implements(HID_MAPPING_VEHICLE_STEER_X) ||
        CHID::Implements(HID_MAPPING_VEHICLE_STEER_Y)) {
        CHID::IsPressed(HID_MAPPING_VEHICLE_STEER_X,
                        coords ? &coords->x : nullptr);
        CHID::IsPressed(HID_MAPPING_VEHICLE_STEER_Y,
                        coords ? &coords->y : nullptr);
        if (CHID::IsPressed(HID_MAPPING_VEHICLE_STEER_X, nullptr) ||
            CHID::IsPressed(HID_MAPPING_VEHICLE_STEER_Y, nullptr)) {
            if (coords) {
                coords->x *= 128.0f;
                coords->y *= 128.0f;
            }
            return true;
        }
    }
    bool touched = CWidget::IsTouched(nullptr);
    if (coords) {
        coords->x = (float)m_nSteerAmount;
        coords->y = 0.0f;
    }
    return touched;
}
