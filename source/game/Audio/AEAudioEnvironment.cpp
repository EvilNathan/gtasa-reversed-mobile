// CAEAudioEnvironment — see AEAudioEnvironment.h.
// Reversed from the arm64 disassembly of the locked build
// (0x46C208..0x46C680); NOT verified on device. Quirks of the
// original are preserved and marked "quirk".
#include "AEAudioEnvironment.h"

#include <cmath>

#include "../Core/Camera.h"     // TheCamera, CCam modes
#include "../Core/Game.h"       // CGame::currArea
#include "../Maths/Matrix.h"    // CMatrix
#include "../Renderer/Weather.h" // CWeather::UnderWaterness

// FindPlayerPed (0x4EFAE0, not reversed in this batch; the
// result is only read as a CPlaceable position).
class CPed;
CPed* FindPlayerPed(int32 player);

// CAudioZones (Audio/audiozones.h:58, size 0x01, all-static;
// not reversed yet). Layout TERAMATI from DWARF/disassembly
// and identical to the copy in AEAmbienceTrackManager.cpp;
// dedupe into an audiozones.h when that class lands. Only the
// statics read here are declared.
class CAudioZoneData {
public:
    char m_Name[8];  // 0x00
    int16 m_Sound;   // 0x08
    int16 m_bActive; // 0x0A
};
VALIDATE_SIZE(CAudioZoneData, 0xC);
VALIDATE_OFFSET(CAudioZoneData, m_Sound, 0x08);
VALIDATE_OFFSET(CAudioZoneData, m_bActive, 0x0A);

class CAudioSphere : public CAudioZoneData {
public:
    CVector m_Coors; // 0x0C
    float m_Range;   // 0x18
};
VALIDATE_SIZE(CAudioSphere, 0x1C);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CAudioSphere, m_Coors, 0x0C);
VALIDATE_OFFSET(CAudioSphere, m_Range, 0x18);
#pragma GCC diagnostic pop

class CAudioBox : public CAudioZoneData {
public:
    int16 m_iMinX; // 0x0C
    int16 m_iMinY; // 0x0E
    int16 m_iMinZ; // 0x10
    int16 m_iMaxX; // 0x12
    int16 m_iMaxY; // 0x14
    int16 m_iMaxZ; // 0x16
};
VALIDATE_SIZE(CAudioBox, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CAudioBox, m_iMinX, 0x0C);
VALIDATE_OFFSET(CAudioBox, m_iMaxZ, 0x16);
#pragma GCC diagnostic pop

class CAudioZones {
public:
    static CAudioSphere m_aSpheres[3];  // 0xBB9550
    static CAudioBox m_aBoxes[158];     // 0xBB95A4
    static int32 m_NumActiveSpheres;    // 0xBBA47C
    static int32 m_NumActiveBoxes;      // 0xBBA480
    static int32 m_aActiveSpheres[10];  // 0xBBA484
    static int32 m_aActiveBoxes[10];    // 0xBBA4AC
};
VALIDATE_SIZE(CAudioZones, 0x1);

namespace {

// Inlined CPlaceable position read (TERAMATI at every site
// below): m_pMat translation when a matrix is allocated, else
// the simple transform's translation.
const CVector& PlaceablePosition(const CPlaceable& placeable) {
    return placeable.m_pMat
               ? *reinterpret_cast<const CVector*>(
                     &placeable.m_pMat->tx)
               : placeable.m_transform.m_translate;
}

} // namespace

// 0x46C208. The status call happens unconditionally, before
// any early-out (TERAMATI); only its low byte is tested.
float CAEAudioEnvironment::GetDopplerRelativeFrequency(
    float distanceLastFrame, float distance,
    uint32 timeLastUpdated, uint32 timeUpdated, float doppler) {
    const uint8 justSwitched =
        TheCamera.Get_Just_Switched_Status();
    if (timeUpdated <= timeLastUpdated) {
        return 1.0f;
    }
    const float distanceDelta = distance - distanceLastFrame;
    if (distanceDelta == 0.0f || doppler == 0.0f ||
        (justSwitched & 0xFF) != 0) {
        return 1.0f;
    }
    // Double math with the millisecond delta rounded through
    // float first (ucvtf + fcvt, TERAMATI). A NaN velocity
    // fails the fabs >= 340 test and the b.ge 0 test
    // (unordered), so it takes the negative branch and
    // fmaxnm(NaN, -35) = -35: result 340/305 (quirk,
    // TERAMATI 0x46C2A0).
    const float velocity = static_cast<float>(
        static_cast<double>(distanceDelta) * 1000.0 /
        static_cast<double>(static_cast<float>(
            timeUpdated - timeLastUpdated)) *
        static_cast<double>(doppler));
    if (std::fabs(velocity) >= 340.0f) {
        return 1.0f;
    }
    const float clamped = velocity >= 0.0f
                              ? std::fmin(velocity, 35.0f)
                              : std::fmax(velocity, -35.0f);
    return 340.0f / (clamped + 340.0f);
}

// 0x46C2E0. The local matrix is default-constructed (and
// destroyed) even when position is null, but *out is then
// left untouched (quirk, TERAMATI).
void CAEAudioEnvironment::GetPositionRelativeToCamera(
    CVector* out, CVector* position) {
    CMatrix matrix;
    if (!position) {
        return;
    }
    const CVector& cameraPosition = PlaceablePosition(TheCamera);
    CVector listener;
    const int16 mode =
        TheCamera.Cams[TheCamera.ActiveCam].Mode;
    // Modes 0 (MODE_NONE), 15 (MODE_1STPERSON) and 16
    // (MODE_FLYBY): bitmask 0x18001 with an unsigned <= 16
    // range check first, so negative modes take the other
    // branch (TERAMATI).
    if (static_cast<uint16>(mode) <= 16 &&
        (0x18001u >> mode) & 1u) {
        matrix = TheCamera.m_cameraMatrix;
        listener.x = cameraPosition.x - matrix.xy * 2.0f;
        listener.y = cameraPosition.y - matrix.yy * 2.0f;
        listener.z = cameraPosition.z - matrix.zy * 2.0f;
    } else {
        float factor = 0.0f;
        if (const CPed* player = FindPlayerPed(-1)) {
            const CVector& playerPosition = PlaceablePosition(
                *reinterpret_cast<const CPlaceable*>(player));
            const float dx = playerPosition.x - cameraPosition.x;
            const float dy = playerPosition.y - cameraPosition.y;
            const float dz = playerPosition.z - cameraPosition.z;
            const float distance =
                std::sqrt(dx * dx + dy * dy + dz * dz) - 0.5f;
            // clamp(distance, 0, 0.5); NaN gives 0.5 (quirk,
            // from the fcmp/fccmp/fcsel sequence, TERAMATI).
            factor = distance < 0.0f
                         ? 0.0f
                         : (distance < 0.5f ? distance : 0.5f);
        }
        matrix = TheCamera.m_cameraMatrix;
        listener.x = cameraPosition.x + matrix.xy * factor;
        listener.y = cameraPosition.y + matrix.yy * factor;
        listener.z = cameraPosition.z + matrix.zy * factor;
    }
    const float relX = position->x - listener.x;
    const float relY = position->y - listener.y;
    const float relZ = position->z - listener.z;
    // Quirk (TERAMATI): out.x negates only the z term of the
    // right-column dot; out.y/out.z are plain up/at dots. The
    // position is fully read before *out is stored, so
    // out == position is safe.
    out->x = relX * matrix.xx + relY * matrix.yx -
             relZ * matrix.zx;
    out->y = relX * matrix.xy + relY * matrix.yy +
             relZ * matrix.zy;
    out->z = relX * matrix.xz + relY * matrix.yz +
             relZ * matrix.zz;
}

// 0x46C4C0. Tail call with the placeable's position pointer;
// no null check on placeable (quirk).
void CAEAudioEnvironment::GetPositionRelativeToCamera(
    CVector* out, CPlaceable* placeable) {
    GetPositionRelativeToCamera(
        out, const_cast<CVector*>(&PlaceablePosition(*placeable)));
}

// gAudioFreeSpacePathLoss (AEAudioEnvironment.cpp:323,
// float[1280] @ 0x74869C, internal linkage). Contents
// TERAMATI from .rodata: 0 up to index 49 (4.9 m), then a
// free-space path-loss curve in 0.01 dB steps to -84.29 at
// index 1279. Every literal below round-trips to the exact
// float32 bits in the binary.
static const float gAudioFreeSpacePathLoss[1280] = {
    0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f,
    0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f,
    0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f,
    0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f,
    0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f,
    0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f,
    0.00f, 0.00f, -0.38f, -0.76f, -1.13f, -1.49f, -1.86f, -2.21f,
    -2.56f, -2.91f, -3.25f, -3.58f, -3.91f, -4.24f, -4.56f, -4.88f,
    -5.20f, -5.51f, -5.82f, -6.12f, -6.42f, -6.72f, -7.01f, -7.30f,
    -7.59f, -7.87f, -8.15f, -8.43f, -8.71f, -8.98f, -9.25f, -9.51f,
    -9.78f, -10.04f, -10.30f, -10.55f, -10.81f, -11.06f, -11.31f, -11.55f,
    -11.80f, -12.04f, -12.28f, -12.52f, -12.75f, -12.99f, -13.22f, -13.45f,
    -13.68f, -13.90f, -14.13f, -14.35f, -14.57f, -14.79f, -15.01f, -15.22f,
    -15.44f, -15.65f, -15.86f, -16.07f, -16.27f, -16.48f, -16.68f, -16.89f,
    -17.09f, -17.29f, -17.49f, -17.68f, -17.88f, -18.07f, -18.27f, -18.46f,
    -18.65f, -18.84f, -19.02f, -19.21f, -19.39f, -19.58f, -19.76f, -19.94f,
    -20.12f, -20.30f, -20.48f, -20.66f, -20.83f, -21.01f, -21.18f, -21.36f,
    -21.53f, -21.70f, -21.87f, -22.04f, -22.20f, -22.37f, -22.54f, -22.70f,
    -22.86f, -23.03f, -23.19f, -23.35f, -23.51f, -23.67f, -23.83f, -23.99f,
    -24.14f, -24.30f, -24.45f, -24.61f, -24.76f, -24.91f, -25.07f, -25.22f,
    -25.37f, -25.52f, -25.66f, -25.81f, -25.96f, -26.11f, -26.25f, -26.40f,
    -26.54f, -26.68f, -26.83f, -26.97f, -27.11f, -27.25f, -27.39f, -27.53f,
    -27.67f, -27.81f, -27.95f, -28.08f, -28.22f, -28.35f, -28.49f, -28.62f,
    -28.76f, -28.89f, -29.02f, -29.16f, -29.29f, -29.42f, -29.55f, -29.68f,
    -29.81f, -29.94f, -30.06f, -30.19f, -30.32f, -30.44f, -30.57f, -30.70f,
    -30.82f, -30.94f, -31.07f, -31.19f, -31.31f, -31.44f, -31.56f, -31.68f,
    -31.80f, -31.92f, -32.04f, -32.16f, -32.28f, -32.40f, -32.52f, -32.63f,
    -32.75f, -32.87f, -32.98f, -33.10f, -33.21f, -33.33f, -33.44f, -33.56f,
    -33.67f, -33.78f, -33.90f, -34.01f, -34.12f, -34.23f, -34.34f, -34.45f,
    -34.56f, -34.67f, -34.78f, -34.89f, -35.00f, -35.11f, -35.22f, -35.33f,
    -35.43f, -35.54f, -35.65f, -35.75f, -35.86f, -35.96f, -36.07f, -36.17f,
    -36.28f, -36.38f, -36.49f, -36.59f, -36.69f, -36.79f, -36.90f, -37.00f,
    -37.10f, -37.20f, -37.30f, -37.40f, -37.50f, -37.60f, -37.70f, -37.80f,
    -37.90f, -38.00f, -38.10f, -38.20f, -38.29f, -38.39f, -38.49f, -38.58f,
    -38.68f, -38.78f, -38.87f, -38.97f, -39.06f, -39.16f, -39.25f, -39.35f,
    -39.44f, -39.54f, -39.63f, -39.72f, -39.82f, -39.91f, -40.00f, -40.09f,
    -40.19f, -40.28f, -40.37f, -40.46f, -40.55f, -40.64f, -40.73f, -40.82f,
    -40.91f, -41.00f, -41.09f, -41.18f, -41.27f, -41.36f, -41.45f, -41.53f,
    -41.62f, -41.71f, -41.80f, -41.89f, -41.97f, -42.06f, -42.15f, -42.23f,
    -42.32f, -42.40f, -42.49f, -42.57f, -42.66f, -42.74f, -42.83f, -42.91f,
    -43.00f, -43.08f, -43.16f, -43.25f, -43.33f, -43.41f, -43.50f, -43.58f,
    -43.66f, -43.74f, -43.83f, -43.91f, -43.99f, -44.07f, -44.15f, -44.23f,
    -44.31f, -44.39f, -44.48f, -44.56f, -44.64f, -44.72f, -44.79f, -44.87f,
    -44.95f, -45.03f, -45.11f, -45.19f, -45.27f, -45.35f, -45.42f, -45.50f,
    -45.58f, -45.66f, -45.73f, -45.81f, -45.89f, -45.97f, -46.04f, -46.12f,
    -46.19f, -46.27f, -46.35f, -46.42f, -46.50f, -46.57f, -46.65f, -46.72f,
    -46.80f, -46.87f, -46.95f, -47.02f, -47.09f, -47.17f, -47.24f, -47.32f,
    -47.39f, -47.46f, -47.54f, -47.61f, -47.68f, -47.75f, -47.83f, -47.90f,
    -47.97f, -48.04f, -48.11f, -48.19f, -48.26f, -48.33f, -48.40f, -48.47f,
    -48.54f, -48.61f, -48.68f, -48.75f, -48.82f, -48.89f, -48.96f, -49.03f,
    -49.10f, -49.17f, -49.24f, -49.31f, -49.38f, -49.45f, -49.52f, -49.59f,
    -49.66f, -49.72f, -49.79f, -49.86f, -49.93f, -50.00f, -50.06f, -50.13f,
    -50.20f, -50.27f, -50.33f, -50.40f, -50.47f, -50.53f, -50.60f, -50.67f,
    -50.73f, -50.80f, -50.87f, -50.93f, -51.00f, -51.06f, -51.13f, -51.19f,
    -51.26f, -51.32f, -51.39f, -51.45f, -51.52f, -51.58f, -51.65f, -51.71f,
    -51.78f, -51.84f, -51.90f, -51.97f, -52.03f, -52.10f, -52.16f, -52.22f,
    -52.29f, -52.35f, -52.41f, -52.47f, -52.54f, -52.60f, -52.66f, -52.72f,
    -52.79f, -52.85f, -52.91f, -52.97f, -53.04f, -53.10f, -53.16f, -53.22f,
    -53.28f, -53.34f, -53.40f, -53.47f, -53.53f, -53.59f, -53.65f, -53.71f,
    -53.77f, -53.83f, -53.89f, -53.95f, -54.01f, -54.07f, -54.13f, -54.19f,
    -54.25f, -54.31f, -54.37f, -54.43f, -54.49f, -54.55f, -54.60f, -54.66f,
    -54.72f, -54.78f, -54.84f, -54.90f, -54.96f, -55.01f, -55.07f, -55.13f,
    -55.19f, -55.25f, -55.30f, -55.36f, -55.42f, -55.48f, -55.53f, -55.59f,
    -55.65f, -55.71f, -55.76f, -55.82f, -55.88f, -55.93f, -55.99f, -56.05f,
    -56.10f, -56.16f, -56.22f, -56.27f, -56.33f, -56.38f, -56.44f, -56.50f,
    -56.55f, -56.61f, -56.66f, -56.72f, -56.77f, -56.83f, -56.88f, -56.94f,
    -56.99f, -57.05f, -57.10f, -57.16f, -57.21f, -57.27f, -57.32f, -57.38f,
    -57.43f, -57.48f, -57.54f, -57.59f, -57.65f, -57.70f, -57.75f, -57.81f,
    -57.86f, -57.91f, -57.97f, -58.02f, -58.07f, -58.13f, -58.18f, -58.23f,
    -58.29f, -58.34f, -58.39f, -58.45f, -58.50f, -58.55f, -58.60f, -58.66f,
    -58.71f, -58.76f, -58.81f, -58.86f, -58.92f, -58.97f, -59.02f, -59.07f,
    -59.12f, -59.17f, -59.23f, -59.28f, -59.33f, -59.38f, -59.43f, -59.48f,
    -59.53f, -59.58f, -59.63f, -59.69f, -59.74f, -59.79f, -59.84f, -59.89f,
    -59.94f, -59.99f, -60.04f, -60.09f, -60.14f, -60.19f, -60.24f, -60.29f,
    -60.34f, -60.39f, -60.44f, -60.49f, -60.54f, -60.59f, -60.64f, -60.69f,
    -60.74f, -60.78f, -60.83f, -60.88f, -60.93f, -60.98f, -61.03f, -61.08f,
    -61.13f, -61.18f, -61.22f, -61.27f, -61.32f, -61.37f, -61.42f, -61.47f,
    -61.51f, -61.56f, -61.61f, -61.66f, -61.71f, -61.75f, -61.80f, -61.85f,
    -61.90f, -61.94f, -61.99f, -62.04f, -62.09f, -62.13f, -62.18f, -62.23f,
    -62.28f, -62.32f, -62.37f, -62.42f, -62.46f, -62.51f, -62.56f, -62.60f,
    -62.65f, -62.70f, -62.74f, -62.79f, -62.84f, -62.88f, -62.93f, -62.97f,
    -63.02f, -63.07f, -63.11f, -63.16f, -63.20f, -63.25f, -63.30f, -63.34f,
    -63.39f, -63.43f, -63.48f, -63.52f, -63.57f, -63.61f, -63.66f, -63.71f,
    -63.75f, -63.80f, -63.84f, -63.89f, -63.93f, -63.98f, -64.02f, -64.06f,
    -64.11f, -64.15f, -64.20f, -64.24f, -64.29f, -64.33f, -64.38f, -64.42f,
    -64.46f, -64.51f, -64.55f, -64.60f, -64.64f, -64.69f, -64.73f, -64.77f,
    -64.82f, -64.86f, -64.90f, -64.95f, -64.99f, -65.03f, -65.08f, -65.12f,
    -65.17f, -65.21f, -65.25f, -65.29f, -65.34f, -65.38f, -65.42f, -65.47f,
    -65.51f, -65.55f, -65.60f, -65.64f, -65.68f, -65.72f, -65.77f, -65.81f,
    -65.85f, -65.89f, -65.94f, -65.98f, -66.02f, -66.06f, -66.11f, -66.15f,
    -66.19f, -66.23f, -66.27f, -66.32f, -66.36f, -66.40f, -66.44f, -66.48f,
    -66.52f, -66.57f, -66.61f, -66.65f, -66.69f, -66.73f, -66.77f, -66.82f,
    -66.86f, -66.90f, -66.94f, -66.98f, -67.02f, -67.06f, -67.10f, -67.14f,
    -67.19f, -67.23f, -67.27f, -67.31f, -67.35f, -67.39f, -67.43f, -67.47f,
    -67.51f, -67.55f, -67.59f, -67.63f, -67.67f, -67.71f, -67.75f, -67.79f,
    -67.83f, -67.87f, -67.91f, -67.95f, -67.99f, -68.03f, -68.07f, -68.11f,
    -68.15f, -68.19f, -68.23f, -68.27f, -68.31f, -68.35f, -68.39f, -68.43f,
    -68.47f, -68.51f, -68.55f, -68.59f, -68.63f, -68.67f, -68.71f, -68.75f,
    -68.79f, -68.82f, -68.86f, -68.90f, -68.94f, -68.98f, -69.02f, -69.06f,
    -69.10f, -69.14f, -69.17f, -69.21f, -69.25f, -69.29f, -69.33f, -69.37f,
    -69.41f, -69.44f, -69.48f, -69.52f, -69.56f, -69.60f, -69.64f, -69.67f,
    -69.71f, -69.75f, -69.79f, -69.83f, -69.86f, -69.90f, -69.94f, -69.98f,
    -70.01f, -70.05f, -70.09f, -70.13f, -70.17f, -70.20f, -70.24f, -70.28f,
    -70.32f, -70.35f, -70.39f, -70.43f, -70.47f, -70.50f, -70.54f, -70.58f,
    -70.61f, -70.65f, -70.69f, -70.73f, -70.76f, -70.80f, -70.84f, -70.87f,
    -70.91f, -70.95f, -70.98f, -71.02f, -71.06f, -71.09f, -71.13f, -71.17f,
    -71.20f, -71.24f, -71.28f, -71.31f, -71.35f, -71.39f, -71.42f, -71.46f,
    -71.49f, -71.53f, -71.57f, -71.60f, -71.64f, -71.68f, -71.71f, -71.75f,
    -71.78f, -71.82f, -71.86f, -71.89f, -71.93f, -71.96f, -72.00f, -72.03f,
    -72.07f, -72.11f, -72.14f, -72.18f, -72.21f, -72.25f, -72.28f, -72.32f,
    -72.35f, -72.39f, -72.42f, -72.46f, -72.50f, -72.53f, -72.57f, -72.60f,
    -72.64f, -72.67f, -72.71f, -72.74f, -72.78f, -72.81f, -72.85f, -72.88f,
    -72.92f, -72.95f, -72.99f, -73.02f, -73.05f, -73.09f, -73.12f, -73.16f,
    -73.19f, -73.23f, -73.26f, -73.30f, -73.33f, -73.37f, -73.40f, -73.43f,
    -73.47f, -73.50f, -73.54f, -73.57f, -73.61f, -73.64f, -73.67f, -73.71f,
    -73.74f, -73.78f, -73.81f, -73.84f, -73.88f, -73.91f, -73.95f, -73.98f,
    -74.01f, -74.05f, -74.08f, -74.11f, -74.15f, -74.18f, -74.22f, -74.25f,
    -74.28f, -74.32f, -74.35f, -74.38f, -74.42f, -74.45f, -74.48f, -74.52f,
    -74.55f, -74.58f, -74.62f, -74.65f, -74.68f, -74.72f, -74.75f, -74.78f,
    -74.82f, -74.85f, -74.88f, -74.91f, -74.95f, -74.98f, -75.01f, -75.05f,
    -75.08f, -75.11f, -75.14f, -75.18f, -75.21f, -75.24f, -75.28f, -75.31f,
    -75.34f, -75.37f, -75.41f, -75.44f, -75.47f, -75.50f, -75.54f, -75.57f,
    -75.60f, -75.63f, -75.67f, -75.70f, -75.73f, -75.76f, -75.79f, -75.83f,
    -75.86f, -75.89f, -75.92f, -75.95f, -75.99f, -76.02f, -76.05f, -76.08f,
    -76.11f, -76.15f, -76.18f, -76.21f, -76.24f, -76.27f, -76.31f, -76.34f,
    -76.37f, -76.40f, -76.43f, -76.46f, -76.50f, -76.53f, -76.56f, -76.59f,
    -76.62f, -76.65f, -76.68f, -76.72f, -76.75f, -76.78f, -76.81f, -76.84f,
    -76.87f, -76.90f, -76.93f, -76.97f, -77.00f, -77.03f, -77.06f, -77.09f,
    -77.12f, -77.15f, -77.18f, -77.21f, -77.24f, -77.28f, -77.31f, -77.34f,
    -77.37f, -77.40f, -77.43f, -77.46f, -77.49f, -77.52f, -77.55f, -77.58f,
    -77.61f, -77.64f, -77.68f, -77.71f, -77.74f, -77.77f, -77.80f, -77.83f,
    -77.86f, -77.89f, -77.92f, -77.95f, -77.98f, -78.01f, -78.04f, -78.07f,
    -78.10f, -78.13f, -78.16f, -78.19f, -78.22f, -78.25f, -78.28f, -78.31f,
    -78.34f, -78.37f, -78.40f, -78.43f, -78.46f, -78.49f, -78.52f, -78.55f,
    -78.58f, -78.61f, -78.64f, -78.67f, -78.70f, -78.73f, -78.76f, -78.79f,
    -78.82f, -78.85f, -78.88f, -78.91f, -78.94f, -78.97f, -79.00f, -79.03f,
    -79.05f, -79.08f, -79.11f, -79.14f, -79.17f, -79.20f, -79.23f, -79.26f,
    -79.29f, -79.32f, -79.35f, -79.38f, -79.41f, -79.44f, -79.46f, -79.49f,
    -79.52f, -79.55f, -79.58f, -79.61f, -79.64f, -79.67f, -79.70f, -79.73f,
    -79.75f, -79.78f, -79.81f, -79.84f, -79.87f, -79.90f, -79.93f, -79.96f,
    -79.98f, -80.01f, -80.04f, -80.07f, -80.10f, -80.13f, -80.16f, -80.18f,
    -80.21f, -80.24f, -80.27f, -80.30f, -80.33f, -80.36f, -80.38f, -80.41f,
    -80.44f, -80.47f, -80.50f, -80.53f, -80.55f, -80.58f, -80.61f, -80.64f,
    -80.67f, -80.70f, -80.72f, -80.75f, -80.78f, -80.81f, -80.84f, -80.86f,
    -80.89f, -80.92f, -80.95f, -80.98f, -81.00f, -81.03f, -81.06f, -81.09f,
    -81.12f, -81.14f, -81.17f, -81.20f, -81.23f, -81.25f, -81.28f, -81.31f,
    -81.34f, -81.36f, -81.39f, -81.42f, -81.45f, -81.48f, -81.50f, -81.53f,
    -81.56f, -81.59f, -81.61f, -81.64f, -81.67f, -81.70f, -81.72f, -81.75f,
    -81.78f, -81.80f, -81.83f, -81.86f, -81.89f, -81.91f, -81.94f, -81.97f,
    -82.00f, -82.02f, -82.05f, -82.08f, -82.10f, -82.13f, -82.16f, -82.19f,
    -82.21f, -82.24f, -82.27f, -82.29f, -82.32f, -82.35f, -82.37f, -82.40f,
    -82.43f, -82.45f, -82.48f, -82.51f, -82.54f, -82.56f, -82.59f, -82.62f,
    -82.64f, -82.67f, -82.70f, -82.72f, -82.75f, -82.78f, -82.80f, -82.83f,
    -82.86f, -82.88f, -82.91f, -82.93f, -82.96f, -82.99f, -83.01f, -83.04f,
    -83.07f, -83.09f, -83.12f, -83.15f, -83.17f, -83.20f, -83.23f, -83.25f,
    -83.28f, -83.30f, -83.33f, -83.36f, -83.38f, -83.41f, -83.44f, -83.46f,
    -83.49f, -83.51f, -83.54f, -83.57f, -83.59f, -83.62f, -83.64f, -83.67f,
    -83.70f, -83.72f, -83.75f, -83.77f, -83.80f, -83.83f, -83.85f, -83.88f,
    -83.90f, -83.93f, -83.95f, -83.98f, -84.01f, -84.03f, -84.06f, -84.08f,
    -84.11f, -84.13f, -84.16f, -84.19f, -84.21f, -84.24f, -84.26f, -84.29f,
};

// 0x46C4D8. No lower clamp: a negative distance indexes
// before the table (quirk). NaN fails the >= test and
// fcvtms converts it to 0, hence the explicit guard (the
// C++ cast of NaN would be UB).
float CAEAudioEnvironment::GetDistanceAttenuation(
    float distance) {
    if (distance >= 128.0f) {
        return -100.0f;
    }
    if (std::isnan(distance)) {
        return gAudioFreeSpacePathLoss[0];
    }
    return gAudioFreeSpacePathLoss[static_cast<int32>(
        distance * 10.0f)];
}

// 0x46C510. The dot is with (0, 1, 0) — the compiler folded
// the x/z terms to * 0.0f (TERAMATI); only the normalised y
// matters. NaN y falls through to the formula (quirk).
float CAEAudioEnvironment::GetDirectionalMikeAttenuation(
    const CVector& relativePosition) {
    CVector normalised = relativePosition;
    normalised.Normalise();
    const float y = normalised.y;
    if (y >= 0.707f) {
        return 0.0f;
    }
    if (y <= -0.707f) {
        return -6.0f;
    }
    return (0.707f - y) / 1.414f * -6.0f;
}

// tReverbEnvironmentAndDepth (AEAudioEnvironment.cpp:509,
// size 0x08). Field names INFERENSI (the DWARF type is an
// anonymous struct; names BELUM TERBUKTI).
struct tReverbEnvironmentAndDepth {
    int8 environment; // 0x00
    int8 pad[3];      // 0x01
    int32 depth;      // 0x04
};
VALIDATE_SIZE(tReverbEnvironmentAndDepth, 0x8);
VALIDATE_OFFSET(tReverbEnvironmentAndDepth, environment, 0x0);
VALIDATE_OFFSET(tReverbEnvironmentAndDepth, depth, 0x4);

// gAudioZoneToReverbEnvironmentMap
// (AEAudioEnvironment.cpp:585, [68] @ 0x8679B4, external).
// Contents TERAMATI from .data.
tReverbEnvironmentAndDepth
    gAudioZoneToReverbEnvironmentMap[68] = {
        {23, {0, 0, 0}, -100}, {19, {0, 0, 0}, -100},
        {15, {0, 0, 0}, -100}, {16, {0, 0, 0}, -100},
        {4, {0, 0, 0}, -12},   {23, {0, 0, 0}, -100},
        {4, {0, 0, 0}, -12},   {23, {0, 0, 0}, -100},
        {10, {0, 0, 0}, -30},  {23, {0, 0, 0}, -100},
        {23, {0, 0, 0}, -100}, {23, {0, 0, 0}, -100},
        {23, {0, 0, 0}, -100}, {23, {0, 0, 0}, -100},
        {4, {0, 0, 0}, -12},   {4, {0, 0, 0}, -12},
        {4, {0, 0, 0}, -12},   {5, {0, 0, 0}, -30},
        {2, {0, 0, 0}, -20},   {10, {0, 0, 0}, -30},
        {10, {0, 0, 0}, -30},  {4, {0, 0, 0}, -12},
        {2, {0, 0, 0}, -20},   {10, {0, 0, 0}, -30},
        {4, {0, 0, 0}, -12},   {4, {0, 0, 0}, -12},
        {4, {0, 0, 0}, -12},   {2, {0, 0, 0}, -20},
        {2, {0, 0, 0}, -20},   {5, {0, 0, 0}, -30},
        {4, {0, 0, 0}, -12},   {23, {0, 0, 0}, -100},
        {4, {0, 0, 0}, -12},   {5, {0, 0, 0}, -30},
        {2, {0, 0, 0}, -20},   {4, {0, 0, 0}, -12},
        {1, {0, 0, 0}, -12},   {2, {0, 0, 0}, -20},
        {23, {0, 0, 0}, -100}, {2, {0, 0, 0}, -20},
        {4, {0, 0, 0}, -12},   {9, {0, 0, 0}, -20},
        {4, {0, 0, 0}, -12},   {4, {0, 0, 0}, -12},
        {4, {0, 0, 0}, -12},   {4, {0, 0, 0}, -12},
        {4, {0, 0, 0}, -12},   {4, {0, 0, 0}, -12},
        {5, {0, 0, 0}, -20},   {2, {0, 0, 0}, -20},
        {10, {0, 0, 0}, -30},  {23, {0, 0, 0}, -100},
        {4, {0, 0, 0}, -12},   {4, {0, 0, 0}, -12},
        {4, {0, 0, 0}, -12},   {4, {0, 0, 0}, -12},
        {4, {0, 0, 0}, -12},   {4, {0, 0, 0}, -12},
        {4, {0, 0, 0}, -12},   {4, {0, 0, 0}, -12},
        {4, {0, 0, 0}, -12},   {4, {0, 0, 0}, -12},
        {4, {0, 0, 0}, -12},   {4, {0, 0, 0}, -12},
        {4, {0, 0, 0}, -12},   {4, {0, 0, 0}, -12},
        {2, {0, 0, 0}, -20},   {4, {0, 0, 0}, -12},
};

// 0x46C594. Only the FIRST active sphere/box is consulted,
// and a sphere wins over a box even when its m_Sound is -1
// (the box branch is not retried, quirk). The sound id is
// loaded as uint16, compared against 0xFFFF, then
// sign-extended from int16 for the map index (sxth,
// TERAMATI), with no bounds check (quirk). NaN UnderWaterness
// fails the >= test and takes the zone path (quirk).
void CAEAudioEnvironment::GetReverbEnvironmentAndDepth(
    int8* environment, int32* depth) {
    if (CWeather::UnderWaterness >= 0.5f) {
        *environment = 22;
        *depth = -12;
        return;
    }
    int16 sound = -1;
    if (CAudioZones::m_NumActiveSpheres >= 1) {
        sound = CAudioZones::m_aSpheres
                    [CAudioZones::m_aActiveSpheres[0]]
                        .m_Sound;
    } else if (CAudioZones::m_NumActiveBoxes >= 1) {
        sound = CAudioZones::m_aBoxes
                    [CAudioZones::m_aActiveBoxes[0]]
                        .m_Sound;
    }
    if (sound == -1) {
        if (CGame::currArea == 0) {
            *environment = 23;
            *depth = -100;
            return;
        }
        sound = 14;
    }
    const tReverbEnvironmentAndDepth& entry =
        gAudioZoneToReverbEnvironmentMap[sound];
    *environment = entry.environment;
    *depth = entry.depth;
}
