#include "WidgetRegionDriveHybrid.h"

#include "../Core/Vector.h" // CVector (GetSpeed return)

#include <cmath>
#include <cstring>

// CWidgetRegionDriveHybrid, reversed from libGTASA.so arm64
// 0x380754..0x380D5C (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original
// are kept and noted inline. External field offsets are
// TERAMATI; their names are INFERENSI from Pad.h/Vehicle.h
// layouts already reversed in this repo.

namespace driveext {
// CSprite2d::Draw(CRect const&, CRGBA const&); not declared on
// the minimal CSprite2d in HUD/Widget.h.
void SpriteDraw(void* sprite, CRect const& rect,
                CRGBA const& colour)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA");

void* FindPlayerVehicle(int32 player, bool flag)
    asm("_Z17FindPlayerVehicleib");
void* FindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");
void* GetPadFromPlayer(void* ped)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
void* GetPad(int32 pad) asm("_ZN4CPad6GetPadEi");
bool IsFlyingRCVehicle(void* pad)
    asm("_ZN4CPad17IsFlyingRCVehicleEv");
bool VehicleIsDriver(void const* vehicle, void const* ped)
    asm("_ZNK8CVehicle8IsDriverEPK4CPed");
// CPhysical::GetSpeed(CVector) (Physical.h:368).
CVector GetSpeed(void* physical, CVector point)
    asm("_ZN9CPhysical8GetSpeedE7CVector");
// CTouchInterface::IsTouched(WidgetIDs, CVector2D*, int32);
// WidgetIDs 4 = WIDGET_HANDBRAKE (TouchInterface.h enum).
bool TouchIsTouched(int32 id, CVector2D* coords, int32 index)
    asm("_ZN15CTouchInterface9IsTouchedENS_9WidgetIDsEP9CVector2Di");

// CTheScripts::pActiveScripts; script name at +0x10 (TERAMATI).
extern void* pActiveScripts
    asm("_ZN11CTheScripts14pActiveScriptsE");

// RsGlobal: only the screen size fields are claimed (TERAMATI:
// int32 width at +0x08, height at +0x0C).
struct RsGlobalType {
    uint8 pad00[8];
    int32 maximumWidth;  // 0x08
    int32 maximumHeight; // 0x0C
};
extern RsGlobalType RsGlobal asm("RsGlobal");

template <typename T>
T& Field(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
// CVehicle::m_vehicleType (Vehicle.h, +0x738).
int32 VehicleType(void* vehicle) {
    return Field<int32>(vehicle, 0x738);
}
// CPad bytes (Pad.h): bApplyGas 0x11B, bApplyBrake 0x11C,
// bHasJetPack 0x145, bTrainPassenger 0x147.
uint8& PadByte(int32 offset) {
    return Field<uint8>(GetPadFromPlayer(FindPlayerPed(-1)),
                        offset);
}
} // namespace driveext

// 0x380754. Flags 0, mapping HID_MAPPING_ACCELERATE (8)
// (TERAMATI immediates).
CWidgetRegionDriveHybrid::CWidgetRegionDriveHybrid(
    char const* textureName, WidgetPosition const& pos)
    : CWidgetRegion(textureName, pos, 0, HID_MAPPING_ACCELERATE),
      m_nAlpha(0) {
    SetTexture(m_SpriteCornerGradient,
               const_cast<char*>("CornerGradient"), true);
    SetTexture(m_SpriteAccelerate,
               const_cast<char*>("accelerate_solo"), true);
}

// 0x380CC0 (D2) / 0x380D04 (D0): destroys both sprites, then
// ~CWidget directly (CWidgetRegion dtor inline-empty).
CWidgetRegionDriveHybrid::~CWidgetRegionDriveHybrid() {}

// 0x3807DC. Hybrid gas/brake assist: while the region is
// touched at speed (or double-tapped in some vehicle types)
// it forces the pad gas+brake bytes; otherwise it clears
// them, with exemptions for vehicle types 3/4, RC vehicles
// and the "lowgame" script (TERAMATI). FindPlayerVehicle /
// FindPlayerPed+GetPadFromPlayer are re-fetched for almost
// every read/write (quirk, TERAMATI).
void CWidgetRegionDriveHybrid::Update() {
    CWidgetRegion::Update();

    bool show = false;
    if (driveext::FindPlayerVehicle(-1, false)) {
        // Forward speed: dot(GetSpeed(zero), matrix up row at
        // vehicle+0x18 -> +0x10) / (1/180), dead-zoned to 0
        // below 0.42 (TERAMATI constants/order; the up-row
        // identification is INFERENSI).
        CVector speed = driveext::GetSpeed(
            driveext::FindPlayerVehicle(-1, false),
            CVector(0.0f, 0.0f, 0.0f));
        float* up = driveext::Field<float*>(
                        driveext::FindPlayerVehicle(-1, false),
                        0x18) +
                    4;
        float forward =
            (speed.y * up[1] + speed.x * up[0] + speed.z * up[2]) /
            0.00555556f;
        if ((double)std::fabs(forward) < 0.42)
            forward = 0.0f;

        if (IsTouched(nullptr)) {
            if (forward > 15.0f) {
                show = true;
            } else if (!IsDoubleTapped()) {
                show = true;
            } else if (driveext::VehicleType(
                           driveext::FindPlayerVehicle(-1,
                                                       false)) ==
                       10) {
                show = true;
            } else {
                show = true;
                if (driveext::VehicleType(
                        driveext::FindPlayerVehicle(-1, false)) !=
                    4) {
                    driveext::PadByte(0x11B) = 1; // bApplyGas
                    driveext::PadByte(0x11C) = 1; // bApplyBrake
                }
            }
        } else {
            show = driveext::PadByte(0x11B) != 0 ||
                   driveext::PadByte(0x11C) != 0;
            bool exempt =
                driveext::VehicleType(
                    driveext::FindPlayerVehicle(-1, false)) == 4 ||
                driveext::VehicleType(
                    driveext::FindPlayerVehicle(-1, false)) == 3;
            if (!exempt &&
                !driveext::IsFlyingRCVehicle(driveext::GetPad(0))) {
                void* script = driveext::pActiveScripts;
                bool lowgame =
                    script &&
                    std::strcmp(static_cast<char*>(script) + 0x10,
                                "lowgame") == 0;
                if (!lowgame) {
                    // Moving, or handbrake widget untouched:
                    // clear a previously forced gas/brake.
                    bool handbrakeTouched =
                        forward == 0.0f &&
                        driveext::TouchIsTouched(4, nullptr, 1);
                    if (show && !handbrakeTouched) {
                        driveext::PadByte(0x11B) = 0;
                        driveext::PadByte(0x11C) = 0;
                    }
                    show = false;
                    goto fade;
                }
            }
            if (show) {
                driveext::PadByte(0x11B) = 0;
                driveext::PadByte(0x11C) = 0;
            }
            show = false;
        }
    }

fade:
    // Alpha 0..100 (not 255), rising at 0.39x and falling at
    // 0.69x elapsed*fadeRate, truncated to int (quirk,
    // TERAMATI constants/order).
    double delta = m_fElapsedTime * (double)m_fFadeRate;
    if (show) {
        float alpha = (float)((double)m_nAlpha + delta * 0.39);
        m_nAlpha = (int32)std::fmin(alpha, 100.0f);
    } else {
        float alpha = (float)((double)m_nAlpha + delta * -0.69);
        m_nAlpha = (int32)std::fmax(alpha, 0.0f);
    }
}

// 0x380A84. Without a vehicle it stays touchable only with a
// jetpack or as train passenger; otherwise it disables
// itself and reports untouched (TERAMATI). A touched brake
// (widget 3) or handbrake (widget 4) button suppresses it.
bool CWidgetRegionDriveHybrid::IsTouched(CVector2D* coords) {
    if (!driveext::FindPlayerVehicle(-1, false)) {
        // GetPad(0): the null vehicle pointer is still in the
        // argument register (quirk, TERAMATI).
        if (!driveext::Field<uint8>(driveext::GetPad(0), 0x145) &&
            !driveext::Field<uint8>(driveext::GetPad(0), 0x147)) {
            SetEnabled(false);
            return false;
        }
    }
    if (!CWidget::IsTouched(coords))
        return false;
    for (int32 id = 3; id <= 4; id++) {
        CWidget* widget = CTouchInterface::m_pWidgets[id];
        if (widget && widget->GetEnabled() &&
            widget->IsTouched(nullptr))
            return false;
    }
    return true;
}

// 0x380B60. Screen-relative rects, not the widget rect
// (TERAMATI): accelerate sprite bottom-right with alpha
// scaled by 2.55, corner gradient over the bottom-right
// eighth with the raw 0..100 alpha (quirk, TERAMATI).
void CWidgetRegionDriveHybrid::Draw() {
    if (!m_bEnabled || m_nAlpha < 2)
        return;
    void* vehicle = driveext::FindPlayerVehicle(-1, false);
    if (!vehicle)
        return;
    vehicle = driveext::FindPlayerVehicle(-1, false);
    if (!driveext::VehicleIsDriver(
            vehicle, driveext::FindPlayerPed(-1)))
        return;

    float width = (float)driveext::RsGlobal.maximumWidth;
    float height = (float)driveext::RsGlobal.maximumHeight;

    float top = height + height * -0.02f;
    float right = width + width * -0.015f;
    CRect rect(right + width * -0.0625f, top, right,
               top + height * -0.0835f);
    CRGBA colour(255, 255, 255,
                 (uint8)(int32)((float)m_nAlpha * 2.55f));
    driveext::SpriteDraw(&m_SpriteAccelerate, rect, colour);

    CRect corner(width + width * -0.125f, height, width,
                 height + height * -0.167f);
    CRGBA cornerColour(255, 255, 255, (uint8)m_nAlpha);
    driveext::SpriteDraw(&m_SpriteCornerGradient, corner,
                         cornerColour);
}
