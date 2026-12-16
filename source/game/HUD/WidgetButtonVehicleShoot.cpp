#include "WidgetButtonVehicleShoot.h"

// CWidgetButtonVehicleShoot, reversed from libGTASA.so arm64
// 0x375448..0x3756AC (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original are
// kept and noted inline.

namespace ext { // external symbols, original mangled names
// CTouchInterface::GetWidgetPosition(WidgetPositionIDs, float&,
// float&, float&, float&) 0x37182C; the enum type cannot be
// named here (see header note), ids are TouchInterface.h
// WidgetPositionIDs values (TERAMATI).
void GetWidgetPosition(int32 id, float& x, float& y, float& sx,
                       float& sy)
    asm("_ZN15CTouchInterface17GetWidgetPositionENS_"
        "17WidgetPositionIDsERfS1_S1_S1_");

// MobileSettings::settings (0x8BEB38): entries of stride 0x28
// with the int32 value at +0x10 (layout TERAMATI, see
// HUD/SelectScreen.h MobileSettingsEntry); only the steer-type
// entry (index 3, MS_SteerType) is read here, at +0x88.
struct MobileSettingsEntry {
    uint8 pad00[0x10];
    int32 value; // 0x10
    uint8 pad14[0x28 - 0x14];
};
extern MobileSettingsEntry MobileSettings_settings[]
    asm("_ZN14MobileSettings8settingsE");
} // namespace ext

// 0x375448. Button flags are hardcoded to
// BUTTON_FLAGS_TURNS_RED (1) and widget flags to 0 (the base
// forces CIRCULAR|PRESERVE_ASPECT on top, TERAMATI).
CWidgetButtonVehicleShoot::CWidgetButtonVehicleShoot(
    char const* textureName, WidgetPosition const& pos,
    HIDMapping mapping)
    : CWidgetButton(textureName, pos, BUTTON_FLAGS_TURNS_RED, 0,
                    mapping) {}

// 0x375488. Base update, then reposition (UpdatePosition is
// inlined into Update in the original, TERAMATI).
void CWidgetButtonVehicleShoot::Update() {
    CWidgetButton::Update();
    UpdatePosition();
}

// 0x37551C. The button follows the vehicle steer position, or
// the vehicle shoot position when the steer-type setting is
// exactly 1 (TERAMATI; which steer mode 1 is, is BELUM
// TERBUKTI). Quirk kept: for any mapping other than
// VEHICLE_LOOK_LEFT/RIGHT no position is fetched, but the
// zero-initialised locals are still written over
// origin/scale, zeroing them (TERAMATI).
void CWidgetButtonVehicleShoot::UpdatePosition() {
    float x = 0.0f, y = 0.0f, sx = 0.0f, sy = 0.0f;
    // WidgetPositionIDs (TouchInterface.h, TERAMATI).
    enum {
        WIDGET_POSITION_VEHICLE_STEER_LEFT = 5,
        WIDGET_POSITION_VEHICLE_STEER_RIGHT = 6,
        WIDGET_POSITION_VEHICLE_SHOOT_LEFT = 10,
        WIDGET_POSITION_VEHICLE_SHOOT_RIGHT = 11,
    };
    if (m_HIDMapping == HID_MAPPING_VEHICLE_LOOK_RIGHT) {
        ext::GetWidgetPosition(
            ext::MobileSettings_settings[3].value == 1
                ? WIDGET_POSITION_VEHICLE_SHOOT_RIGHT
                : WIDGET_POSITION_VEHICLE_STEER_RIGHT,
            x, y, sx, sy);
    } else if (m_HIDMapping == HID_MAPPING_VEHICLE_LOOK_LEFT) {
        ext::GetWidgetPosition(
            ext::MobileSettings_settings[3].value == 1
                ? WIDGET_POSITION_VEHICLE_SHOOT_LEFT
                : WIDGET_POSITION_VEHICLE_STEER_LEFT,
            x, y, sx, sy);
    }
    m_fOriginX = x;
    m_fOriginY = y;
    m_fScaleX = sx;
    m_fScaleY = sy;
}

// 0x3755AC. When a HID implements this mapping, the touch
// coords are ignored entirely and the HID pressed state is
// returned (TERAMATI quirk); otherwise the base touch test.
bool CWidgetButtonVehicleShoot::IsTouched(CVector2D* coords) {
    if (CHID::Implements(m_HIDMapping))
        return CHID::IsPressed(m_HIDMapping, nullptr);
    return CWidget::IsTouched(coords);
}

// 0x3755F4. With a HID for this mapping AND for ATTACK, held
// means both this mapping and ATTACK are pressed (ATTACK is
// hardcoded whatever the mapping is, TERAMATI); if this
// mapping is not pressed it returns false with no fallback.
// Without either HID it falls back to CWidget::IsTouched
// (nullptr), not IsHeldDown (TERAMATI quirk).
bool CWidgetButtonVehicleShoot::IsHeldDown() {
    if (CHID::Implements(m_HIDMapping) &&
        CHID::Implements(HID_MAPPING_ATTACK)) {
        if (CHID::IsPressed(m_HIDMapping, nullptr))
            return CHID::IsPressed(HID_MAPPING_ATTACK, nullptr);
        return false;
    }
    return CWidget::IsTouched(nullptr);
}
