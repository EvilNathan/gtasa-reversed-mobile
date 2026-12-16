#include "WidgetButtonEnterCar.h"

#include <cmath>

// CWidgetButtonEnterCar, reversed from libGTASA.so arm64
// 0x375734..0x375CD8 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original are
// kept and noted inline.

namespace ext { // external symbols, original mangled names
// FindPlayerPed(int) 0x4EFAE0 / FindPlayerVehicle(int, bool)
// 0x4EFDEC; CPed/CVehicle layouts are only touched by offset
// here (TERAMATI): CPed::m_pPedIntelligence +0x538,
// CEntity::m_nModelIndex +0x32, CPlaceable matrix +0x18 and
// transform position +0x8 (matrix position +0x30).
void* FindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");
void* FindPlayerVehicle(int32 player, bool flag)
    asm("_Z17FindPlayerVehicleib");
// CPedIntelligence::GetTaskJetPack() const.
void* GetTaskJetPack(void const* intelligence)
    asm("_ZNK16CPedIntelligence14GetTaskJetPackEv");
// CSprite2d::DrawRotated(CRect&, float, CRGBA const&); the
// canonical CSprite2d (Widget.h) lacks this overload.
void SpriteDrawRotated(CSprite2d& sprite, CRect& rect, float angle,
                       CRGBA const& colour)
    asm("_ZN9CSprite2d11DrawRotatedER5CRectfRK5CRGBA");

// TheCamera (0xBBA8D0), a CCamera/CPlaceable: only the
// transform heading (+0x14) and matrix pointer (+0x18) are
// read here (TERAMATI). The matrix holds right/up/at vectors
// at +0x0/+0x10/+0x20 (INFERENSI from the dot products).
struct CameraPlaceable {
    uint8 pad00[0x14];
    float heading; // 0x14
    float const* matrix; // 0x18, right/up vectors, stride 0x10
};
extern CameraPlaceable TheCamera asm("TheCamera");

template <typename T> T at(void const* base, int offset) {
    return *reinterpret_cast<T const*>(
        static_cast<char const*>(base) + offset);
}
} // namespace ext

// 0x375734. Button flags are hardcoded to
// BUTTON_FLAGS_TURNS_RED (1), widget flags to 0 (the base
// forces CIRCULAR|PRESERVE_ASPECT on top) and the mapping to
// HID_MAPPING_ENTER_CAR (TERAMATI). Quirk kept: m_RectDot is
// default-constructed (CRect sentinel values) and then zeroed
// before the initial SetEnterCarVehicleType call.
CWidgetButtonEnterCar::CWidgetButtonEnterCar(
    char const* textureName, WidgetPosition const& pos)
    : CWidgetButton(textureName, pos, BUTTON_FLAGS_TURNS_RED, 0,
                    HID_MAPPING_ENTER_CAR),
      m_fRadians(0.0f) {
    SetTexture(m_SpriteIndicator,
               const_cast<char*>("hud_arrow"), true);
    m_RectDot = CRect(0.0f, 0.0f, 0.0f, 0.0f);
    SetEnterCarVehicleType(0, 0, false, CVector(), -1);
}

namespace {
// Icon texture per vehicle type (TERAMATI, both jump tables
// agree except where noted in SetEnterCarVehicleType).
char const* IconForType(int32 vehicleType) {
    switch (vehicleType) {
    case 1: return "hud_monstertruck";
    case 2: return "hud_bike";
    case 3: return "hud_chopper";
    case 4: return "hud_plane";
    case 5: return "hud_boat";
    case 6: return "hud_train";
    case 8: return "hud_plane";
    case 9: return "hud_bike";
    case 10: return "hud_bicycle";
    case 11: return "hud_trailer";
    default: return "hud_car"; // -1, 0, 7 and out of range
    }
}
} // namespace

// 0x3757D8. Loads the texture DB, zeroes m_RectDot, picks the
// icon, and (on some paths) computes the arrow angle/rect
// from targetPos; the DB is unloaded on every path (TERAMATI).
void CWidgetButtonEnterCar::SetEnterCarVehicleType(
    int32 vehicleType, int32 vehicleFlags, bool inVehicle,
    CVector const& targetPos, int32 modelIndex) {
    TextureDatabaseRuntime* db = CTouchInterface::LoadTextureDB();
    m_RectDot = CRect(0.0f, 0.0f, 0.0f, 0.0f);

    bool computeArrow = false;
    if (inVehicle) {
        // Model 539 forces the boat icon whatever the type is
        // (TERAMATI). Quirk kept: type 0 then still gets the
        // hydraulic override when flag bit 17 is set, on both
        // the boat-model path and the plain type-0 path (the
        // original shares that tail).
        SetTexture(m_Sprite,
                   const_cast<char*>(modelIndex == 539
                                         ? "hud_boat"
                                         : IconForType(vehicleType)),
                   true);
        if (vehicleType == 0 && (vehicleFlags & (1 << 17)))
            SetTexture(m_Sprite,
                       const_cast<char*>("hydraulicCar"), true);
        computeArrow = true;
    } else if (ext::FindPlayerPed(-1) &&
               ext::GetTaskJetPack(ext::at<void*>(
                   ext::FindPlayerPed(-1), 0x538))) {
        // Quirk kept: FindPlayerPed is called twice and the
        // second result dereferenced unchecked (TERAMATI).
        SetTexture(m_Sprite,
                   const_cast<char*>("hud_drop_jetpack"), true);
    } else if (ext::FindPlayerVehicle(-1, false) &&
               ext::at<uint16>(ext::FindPlayerVehicle(-1, false),
                               0x32) == 539) {
        // Same double-call quirk (TERAMATI).
        SetTexture(m_Sprite, const_cast<char*>("hud_boat"), true);
    } else {
        SetTexture(m_Sprite,
                   const_cast<char*>(IconForType(vehicleType)),
                   true);
        // Quirk kept: only the plane types (4 and 8) fall
        // through to the arrow computation on this branch;
        // every other icon returns with m_RectDot zeroed.
        computeArrow = vehicleType == 4 || vehicleType == 8;
    }

    if (computeArrow && (targetPos.x != 0.0f || targetPos.y != 0.0f)) {
        // targetPos.z is ignored by the zero test (TERAMATI).
        if (void const* ped = ext::FindPlayerPed(-1)) {
            float const* matrix = ext::at<float const*>(ped, 0x18);
            float const* pedPos =
                matrix ? matrix + 0x30 / sizeof(float)
                       : reinterpret_cast<float const*>(
                             static_cast<char const*>(ped) + 0x8);
            float dx = pedPos[0] - targetPos.x;
            float dy = pedPos[1] - targetPos.y;
            float dz = pedPos[2] - targetPos.z;

            float rightDot, upDot;
            if (float const* camMatrix = ext::TheCamera.matrix) {
                rightDot = dx * camMatrix[0] + dy * camMatrix[1] +
                           dz * camMatrix[2];
                upDot = dx * camMatrix[4] + dy * camMatrix[5] +
                        dz * camMatrix[6];
            } else {
                float heading = ext::TheCamera.heading;
                float c = std::cos(heading);
                float s = std::sin(heading);
                rightDot = dx * c + dy * s + dz * 0.0f;
                upDot = dx * -s + dy * c + dz * 0.0f;
            }
            m_fRadians = std::atan2(upDot, rightDot);

            // Arrow rect around the screen rect centre, offset
            // by -0.0075/-0.005 of its size plus 0.51 of its
            // size along the arrow direction, half-extent
            // 0.11 of the width (constants TERAMATI).
            float width = std::fabs(m_RectScreen.right -
                                    m_RectScreen.left);
            float height = std::fabs(m_RectScreen.top -
                                     m_RectScreen.bottom);
            float centreX = (m_RectScreen.left +
                             m_RectScreen.right) * 0.5f +
                            width * -0.0075f +
                            width * std::cos(m_fRadians) * 0.51f;
            float centreY = (m_RectScreen.top +
                             m_RectScreen.bottom) * 0.5f +
                            height * -0.005f +
                            std::sin(m_fRadians) * height * 0.51f;
            float half = width * 0.11f;
            m_RectDot = CRect(centreX - half, centreY + half,
                              centreX + half, centreY - half);
        }
    }

    CTouchInterface::UnloadTextureDB(db);
}

// 0x375BB4. Base draw, then the indicator sprite rotated by
// m_fRadians - pi/2 over m_RectDot, but only when some rect
// component is non-zero (TERAMATI; checked in the order
// left, bottom, right, top).
void CWidgetButtonEnterCar::Draw() {
    CWidgetButton::Draw();
    if (m_RectDot.left != 0.0f || m_RectDot.bottom != 0.0f ||
        m_RectDot.right != 0.0f || m_RectDot.top != 0.0f)
        ext::SpriteDrawRotated(m_SpriteIndicator, m_RectDot,
                               m_fRadians + -1.5707964f, m_Color);
}
