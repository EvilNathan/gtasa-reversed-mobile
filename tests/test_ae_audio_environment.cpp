// Host tests for CAEAudioEnvironment. No device, no game
// process. Externals already reversed elsewhere (TheCamera,
// CCamera::Get_Just_Switched_Status, CMatrix::operator=/~,
// CVector::Normalise, CWeather::UnderWaterness,
// CGame::currArea) are stubbed weak so the real definitions
// win when linked; not-yet-reversed externals that only have
// weak inert stubs in collision_stubs.cpp (FindPlayerPed,
// CAudioZones statics) are stubbed strong here and must be
// removed when those land. No libc/libm/std::/new/delete/
// vtable/typeinfo symbols are stubbed.
#undef NDEBUG
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>

#include "../source/game/Audio/AEAudioEnvironment.h"
#include "../source/game/Core/Camera.h"  // CCamera layout
#include "../source/game/Maths/Matrix.h" // CMatrix layout

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 1e-4f)

// --- stub state -------------------------------------------------
static struct {
    uint8 justSwitched = 0;
    int justSwitchedCalls = 0;
    void* ped = nullptr;
    int pedCalls = 0;
    int32 lastPedPlayer = 99;
} S;

// --- weak stubs: already reversed -------------------------------
__attribute__((weak)) alignas(16) uint8
    stub_TheCamera[sizeof(CCamera)] asm("TheCamera");

__attribute__((weak)) uint8
CCamera::Get_Just_Switched_Status() {
    ++S.justSwitchedCalls;
    return S.justSwitched;
}

__attribute__((weak)) CMatrix&
CMatrix::operator=(const CMatrix& other) {
    std::memcpy(this, &other, sizeof(CMatrix));
    return *this;
}
__attribute__((weak)) CMatrix::~CMatrix() {}

__attribute__((weak)) void CVector::Normalise() {
    const float mag = std::sqrt(x * x + y * y + z * z);
    if (mag > 0.0f) {
        x /= mag;
        y /= mag;
        z /= mag;
    } else {
        x = 1.0f; // original zero-length quirk
    }
}

__attribute__((weak)) float stub_UnderWaterness
    asm("_ZN8CWeather14UnderWaternessE");
__attribute__((weak)) int32 stub_currArea
    asm("_ZN5CGame8currAreaE");

// --- strong stubs: not yet reversed -----------------------------
void* stub_FindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");
void* stub_FindPlayerPed(int32 player) {
    ++S.pedCalls;
    S.lastPedPlayer = player;
    return S.ped;
}

alignas(16) uint8 stub_m_aSpheres[3 * 0x1C]
    asm("_ZN11CAudioZones10m_aSpheresE");
alignas(16) uint8 stub_m_aBoxes[158 * 0x18]
    asm("_ZN11CAudioZones8m_aBoxesE");
int32 stub_m_NumActiveSpheres
    asm("_ZN11CAudioZones18m_NumActiveSpheresE");
int32 stub_m_NumActiveBoxes
    asm("_ZN11CAudioZones16m_NumActiveBoxesE");
int32 stub_m_aActiveSpheres[10]
    asm("_ZN11CAudioZones16m_aActiveSpheresE");
int32 stub_m_aActiveBoxes[10]
    asm("_ZN11CAudioZones14m_aActiveBoxesE");

// --- helpers ------------------------------------------------------
static CCamera& Cam() {
    return *reinterpret_cast<CCamera*>(stub_TheCamera);
}

static void SetSphereSound(int32 index, int16 sound) {
    std::memcpy(stub_m_aSpheres + index * 0x1C + 0x08, &sound,
                sizeof(sound));
}
static void SetBoxSound(int32 index, int16 sound) {
    std::memcpy(stub_m_aBoxes + index * 0x18 + 0x08, &sound,
                sizeof(sound));
}

static void Reset() {
    std::memset(stub_TheCamera, 0, sizeof(stub_TheCamera));
    std::memset(stub_m_aSpheres, 0, sizeof(stub_m_aSpheres));
    std::memset(stub_m_aBoxes, 0, sizeof(stub_m_aBoxes));
    std::memset(stub_m_aActiveSpheres, 0,
                sizeof(stub_m_aActiveSpheres));
    std::memset(stub_m_aActiveBoxes, 0,
                sizeof(stub_m_aActiveBoxes));
    stub_m_NumActiveSpheres = 0;
    stub_m_NumActiveBoxes = 0;
    stub_UnderWaterness = 0.0f;
    stub_currArea = 0;
    S = {};
    // Camera at (10,20,30), no matrix; basis columns
    // right=(1,2,3), up=(4,5,6), at=(7,8,9).
    Cam().m_transform.m_translate = CVector(10.0f, 20.0f, 30.0f);
    Cam().m_pMat = nullptr;
    CMatrix& m = Cam().m_cameraMatrix;
    m.xx = 1.0f; m.yx = 2.0f; m.zx = 3.0f;
    m.xy = 4.0f; m.yy = 5.0f; m.zy = 6.0f;
    m.xz = 7.0f; m.yz = 8.0f; m.zz = 9.0f;
    m.tx = m.ty = m.tz = 0.0f;
    m.m_pRwMat = nullptr;
    m.m_owner = 0;
    Cam().ActiveCam = 0;
    Cam().Cams[0].Mode = 4; // MODE_FOLLOWPED
}

static void CheckVec(const CVector& v, float x, float y,
                     float z) {
    CHECK_NEAR(v.x, x);
    CHECK_NEAR(v.y, y);
    CHECK_NEAR(v.z, z);
}

int main() {
    const float nan = std::numeric_limits<float>::quiet_NaN();

    // --- GetDopplerRelativeFrequency ---
    Reset();
    using Env = CAEAudioEnvironment;
    CHECK_NEAR(Env::GetDopplerRelativeFrequency(10, 11, 0, 1000,
                                                1.0f),
               340.0f / 341.0f);
    CHECK_NEAR(Env::GetDopplerRelativeFrequency(11, 10, 0, 1000,
                                                1.0f),
               340.0f / 339.0f);
    // Velocity clamped to +/-35.
    CHECK_NEAR(Env::GetDopplerRelativeFrequency(0, 100, 0, 1000,
                                                1.0f),
               340.0f / 375.0f);
    CHECK_NEAR(Env::GetDopplerRelativeFrequency(100, 0, 0, 1000,
                                                1.0f),
               340.0f / 305.0f);
    // |velocity| >= 340, equal/reversed times, no distance
    // change, zero doppler: all 1.
    CHECK_NEAR(Env::GetDopplerRelativeFrequency(0, 340, 0, 1000,
                                                1.0f),
               1.0f);
    CHECK_NEAR(Env::GetDopplerRelativeFrequency(10, 11, 1000,
                                                1000, 1.0f),
               1.0f);
    CHECK_NEAR(Env::GetDopplerRelativeFrequency(10, 11, 2000,
                                                1000, 1.0f),
               1.0f);
    CHECK_NEAR(Env::GetDopplerRelativeFrequency(10, 10, 0, 1000,
                                                1.0f),
               1.0f);
    CHECK_NEAR(Env::GetDopplerRelativeFrequency(10, 11, 0, 1000,
                                                0.0f),
               1.0f);
    // Doppler factor scales the velocity.
    CHECK_NEAR(Env::GetDopplerRelativeFrequency(10, 11, 0, 1000,
                                                2.0f),
               340.0f / 342.0f);
    // Just-switched camera suppresses doppler; the status is
    // queried even on early-out paths.
    S.justSwitched = 1;
    const int callsBefore = S.justSwitchedCalls;
    CHECK_NEAR(Env::GetDopplerRelativeFrequency(10, 11, 0, 1000,
                                                1.0f),
               1.0f);
    CHECK(S.justSwitchedCalls == callsBefore + 1);
    S.justSwitched = 0;
    // NaN velocity: fabs>=340 and >=0 b.ge both not taken
    // (unordered), fmaxnm(NaN, -35) = -35 (TERAMATI
    // 0x46C29C/0x46C2A4).
    CHECK_NEAR(Env::GetDopplerRelativeFrequency(nan, 11, 0, 1000,
                                                1.0f),
               340.0f / 305.0f);

    // --- GetPositionRelativeToCamera (CVector*) ---
    Reset();
    CVector out(0, 0, 0);
    CVector pos(11.0f, 22.0f, 33.0f);
    // No player ped: listener = camera position. rel=(1,2,3);
    // out.x negates only the z term (quirk).
    Env::GetPositionRelativeToCamera(&out, &pos);
    CheckVec(out, -4.0f, 32.0f, 50.0f);
    CHECK(S.pedCalls == 1);
    CHECK(S.lastPedPlayer == -1);
    // Null position leaves out untouched.
    out = CVector(9.0f, 9.0f, 9.0f);
    Env::GetPositionRelativeToCamera(
        &out, static_cast<CVector*>(nullptr));
    CheckVec(out, 9.0f, 9.0f, 9.0f);
    // Mode 15 (1st person): listener = cam - 2*up = (2,10,18),
    // rel = (9,12,15). ActiveCam indexing is honoured.
    Cam().ActiveCam = 1;
    Cam().Cams[0].Mode = 4;
    Cam().Cams[1].Mode = 15;
    Env::GetPositionRelativeToCamera(&out, &pos);
    CheckVec(out, -12.0f, 186.0f, 294.0f);
    CHECK(S.pedCalls == 1); // no ped lookup in this branch
    // Modes 0 and 16 take the same branch; mode 17 does not.
    Cam().Cams[1].Mode = 0;
    Env::GetPositionRelativeToCamera(&out, &pos);
    CheckVec(out, -12.0f, 186.0f, 294.0f);
    Cam().Cams[1].Mode = 16;
    Env::GetPositionRelativeToCamera(&out, &pos);
    CheckVec(out, -12.0f, 186.0f, 294.0f);
    Cam().Cams[1].Mode = 17;
    Env::GetPositionRelativeToCamera(&out, &pos);
    CheckVec(out, -4.0f, 32.0f, 50.0f);
    Cam().ActiveCam = 0;

    // Player ped 0.75 from the camera: factor 0.25, listener
    // = cam + 0.25*up = (11,21.25,31.5), rel = (0,0.75,1.5).
    alignas(16) uint8 pedBuffer[0x20] = {};
    CPlaceable& ped = *reinterpret_cast<CPlaceable*>(pedBuffer);
    ped.m_transform.m_translate = CVector(10.75f, 20.0f, 30.0f);
    ped.m_pMat = nullptr;
    S.ped = pedBuffer;
    Env::GetPositionRelativeToCamera(&out, &pos);
    CheckVec(out, -3.0f, 12.75f, 19.5f);
    // Ped far away: factor clamps to 0.5, listener =
    // (12,22.5,33), rel = (-1,-0.5,0).
    ped.m_transform.m_translate = CVector(30.0f, 20.0f, 30.0f);
    Env::GetPositionRelativeToCamera(&out, &pos);
    CheckVec(out, -2.0f, -6.5f, -11.0f);
    // Ped at the camera: factor 0.
    ped.m_transform.m_translate = CVector(10.0f, 20.0f, 30.0f);
    Env::GetPositionRelativeToCamera(&out, &pos);
    CheckVec(out, -4.0f, 32.0f, 50.0f);
    S.ped = nullptr;

    // Camera position from m_pMat when allocated.
    alignas(16) uint8 camMatBuffer[sizeof(CMatrix)] = {};
    CMatrix& camMat = *reinterpret_cast<CMatrix*>(camMatBuffer);
    camMat.tx = 10.0f;
    camMat.ty = 20.0f;
    camMat.tz = 30.0f;
    Cam().m_transform.m_translate = CVector(0, 0, 0);
    Cam().m_pMat = &camMat;
    Env::GetPositionRelativeToCamera(&out, &pos);
    CheckVec(out, -4.0f, 32.0f, 50.0f);
    Cam().m_pMat = nullptr;
    Cam().m_transform.m_translate = CVector(10.0f, 20.0f, 30.0f);

    // --- GetPositionRelativeToCamera (CPlaceable*) ---
    alignas(16) uint8 placeableBuffer[0x20] = {};
    CPlaceable& placeable =
        *reinterpret_cast<CPlaceable*>(placeableBuffer);
    placeable.m_transform.m_translate =
        CVector(11.0f, 22.0f, 33.0f);
    placeable.m_pMat = nullptr;
    Env::GetPositionRelativeToCamera(&out, &placeable);
    CheckVec(out, -4.0f, 32.0f, 50.0f);
    // Matrix position wins over the simple transform.
    camMat.tx = 11.0f;
    camMat.ty = 22.0f;
    camMat.tz = 33.0f;
    placeable.m_transform.m_translate = CVector(0, 0, 0);
    placeable.m_pMat = &camMat;
    Env::GetPositionRelativeToCamera(&out, &placeable);
    CheckVec(out, -4.0f, 32.0f, 50.0f);

    // --- GetDistanceAttenuation ---
    CHECK_NEAR(Env::GetDistanceAttenuation(0.0f), 0.0f);
    CHECK_NEAR(Env::GetDistanceAttenuation(4.99f), 0.0f);
    CHECK_NEAR(Env::GetDistanceAttenuation(5.0f), -0.38f);
    CHECK_NEAR(Env::GetDistanceAttenuation(5.09f), -0.38f);
    CHECK_NEAR(Env::GetDistanceAttenuation(5.1f), -0.76f);
    CHECK_NEAR(Env::GetDistanceAttenuation(10.0f), -14.57f);
    CHECK_NEAR(Env::GetDistanceAttenuation(20.0f), -30.82f);
    CHECK_NEAR(Env::GetDistanceAttenuation(127.99f), -84.29f);
    CHECK_NEAR(Env::GetDistanceAttenuation(128.0f), -100.0f);
    CHECK_NEAR(Env::GetDistanceAttenuation(1000.0f), -100.0f);
    CHECK_NEAR(Env::GetDistanceAttenuation(
                   std::numeric_limits<float>::infinity()),
               -100.0f);
    CHECK_NEAR(Env::GetDistanceAttenuation(nan), 0.0f);

    // --- GetDirectionalMikeAttenuation ---
    CHECK_NEAR(Env::GetDirectionalMikeAttenuation(
                   CVector(0, 1, 0)),
               0.0f);
    CHECK_NEAR(Env::GetDirectionalMikeAttenuation(
                   CVector(0, -1, 0)),
               -6.0f);
    CHECK_NEAR(Env::GetDirectionalMikeAttenuation(
                   CVector(3, 4, 0)),
               0.0f); // normalised y = 0.8
    const float side = (0.707f - 0.0f) / 1.414f * -6.0f;
    CHECK_NEAR(Env::GetDirectionalMikeAttenuation(
                   CVector(1, 0, 0)),
               side);
    // Zero vector normalises to (1,0,0) (CVector quirk).
    CHECK_NEAR(Env::GetDirectionalMikeAttenuation(
                   CVector(0, 0, 0)),
               side);
    CHECK_NEAR(Env::GetDirectionalMikeAttenuation(
                   CVector(0, -1, 1.7320508f)),
               (0.707f + 0.5f) / 1.414f * -6.0f);

    // --- GetReverbEnvironmentAndDepth ---
    Reset();
    int8 environment = 0;
    int32 depth = 0;
    // No zones, main map.
    Env::GetReverbEnvironmentAndDepth(&environment, &depth);
    CHECK(environment == 23 && depth == -100);
    // No zones, interior: entry 14.
    stub_currArea = 1;
    Env::GetReverbEnvironmentAndDepth(&environment, &depth);
    CHECK(environment == 4 && depth == -12);
    stub_currArea = 0;
    // Underwater wins over zones.
    stub_UnderWaterness = 0.5f;
    Env::GetReverbEnvironmentAndDepth(&environment, &depth);
    CHECK(environment == 22 && depth == -12);
    stub_UnderWaterness = 0.49f;
    // Active sphere (index via m_aActiveSpheres[0]).
    stub_m_NumActiveSpheres = 1;
    stub_m_aActiveSpheres[0] = 2;
    SetSphereSound(2, 36);
    Env::GetReverbEnvironmentAndDepth(&environment, &depth);
    CHECK(environment == 1 && depth == -12);
    // Sphere sound -1 does NOT fall through to the box
    // (quirk); currArea 0 gives 23/-100.
    SetSphereSound(2, -1);
    stub_m_NumActiveBoxes = 1;
    stub_m_aActiveBoxes[0] = 0;
    SetBoxSound(0, 36);
    Env::GetReverbEnvironmentAndDepth(&environment, &depth);
    CHECK(environment == 23 && depth == -100);
    // Box only.
    stub_m_NumActiveSpheres = 0;
    Env::GetReverbEnvironmentAndDepth(&environment, &depth);
    CHECK(environment == 1 && depth == -12);
    SetBoxSound(0, 67);
    Env::GetReverbEnvironmentAndDepth(&environment, &depth);
    CHECK(environment == 4 && depth == -12);
    SetBoxSound(0, 0);
    Env::GetReverbEnvironmentAndDepth(&environment, &depth);
    CHECK(environment == 23 && depth == -100);
    // NaN UnderWaterness takes the zone path (quirk).
    stub_UnderWaterness = nan;
    Env::GetReverbEnvironmentAndDepth(&environment, &depth);
    CHECK(environment == 23 && depth == -100);

    if (failures == 0) {
        std::printf("test_ae_audio_environment: all checks "
                    "passed\n");
    }
    return failures == 0 ? 0 : 1;
}
