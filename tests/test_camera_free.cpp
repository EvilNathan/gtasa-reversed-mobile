// Host tests for the Core/Camera.cpp free functions
// (CameraFree, reversed, not device-verified). Weak stubs for
// the already-reversed external functions (CPad::GetPad,
// CWaterLevel::GetWaterLevel,
// CPedModelInfo::AnimatePedColModelSkinnedWorld); storage for
// the external data globals is defined here. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs: sinf,
// powf, modff and fminf are the real ones. TheCamera / Scene /
// ped / model-info are raw buffers reached by the TERAMATI
// offsets, so no constructor or vptr is involved.

#undef NDEBUG
#include "../source/game/Core/CameraFree.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

static bool Near(float a, float b) {
    return std::fabs(a - b) < 1e-5f;
}
template <typename T>
static T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) +
                                 offset);
}

// ---- external storage (data symbols, defined here) ----
void* g_currentPad asm("currentPad");
uint16 MI_SINGLESTREETLIGHTS1, MI_SINGLESTREETLIGHTS2,
    MI_SINGLESTREETLIGHTS3, MI_BOLLARDLIGHT, MI_MLAMPPOST,
    MI_STREETLAMP1, MI_STREETLAMP2, MI_TELPOLE02,
    MI_TRAFFICLIGHTS_MIAMI, MI_TRAFFICLIGHTS_TWOVERTICAL,
    MI_TRAFFICLIGHTS_3, MI_TRAFFICLIGHTS_4, MI_TRAFFICLIGHTS_GAY,
    MI_TRAFFICLIGHTS_5;
alignas(16) char g_theCamera[0xDB0] asm("TheCamera");
alignas(16) char g_scene[0x10] asm("Scene");
float g_timeStep asm("_ZN6CTimer12ms_fTimeStepE");
void* g_modelInfoPtrs[20000]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");

// CCamera/CCam offsets (Camera.h, TERAMATI): ActiveCam +0x5F,
// Cams +0x178, CCam stride 0x228, Front +0x168, Source +0x174.
static void SetActiveCam(uint8 index) {
    At<uint8>(g_theCamera, 0x5F) = index;
}
static float& CamField(uint8 index, std::size_t field,
                       int32 component) {
    return At<float>(g_theCamera,
                     0x178 + index * 0x228 + field +
                         component * 4);
}

// ---- weak stubs: reversed externals ----
static int32 ctlGetPadCalls;
static char fakePad[16], fakePad2[16];
__attribute__((weak)) void* stubGetPad(int32 pad)
    asm("_ZN4CPad6GetPadEi");
__attribute__((weak)) void* stubGetPad(int32 pad) {
    CHECK(pad == 0);
    ctlGetPadCalls++;
    return fakePad2;
}

static bool ctlWaterOk;
static float ctlWaterLevel;
static float seenWater[3];
__attribute__((weak)) bool stubGetWaterLevel(float x, float y,
                                             float z,
                                             float* level,
                                             bool touching,
                                             void* normal)
    asm("_ZN11CWaterLevel13GetWaterLevelEfffPfbP7CVector");
__attribute__((weak)) bool stubGetWaterLevel(float x, float y,
                                             float z,
                                             float* level,
                                             bool touching,
                                             void* normal) {
    seenWater[0] = x;
    seenWater[1] = y;
    seenWater[2] = z;
    CHECK(touching);
    CHECK(normal == nullptr);
    *level = ctlWaterLevel;
    return ctlWaterOk;
}

static void* seenAnimateSelf;
static void* seenAnimateClump;
static float* ctlAnimateSphereZ; // mutated to prove read order
__attribute__((weak)) void* stubAnimate(void* self, void* clump)
    asm("_ZN13CPedModelInfo30AnimatePedColModelSkinnedWorld"
        "EP7RpClump");
__attribute__((weak)) void* stubAnimate(void* self, void* clump) {
    seenAnimateSelf = self;
    seenAnimateClump = clump;
    if (ctlAnimateSphereZ)
        *ctlAnimateSphereZ = 12.0f;
    return nullptr; // return value is discarded by the caller
}

int main() {
    const float kPi = 3.1415927f;
    const float kTwoPi = 6.2831855f;

    // GetCurrentCameraPad: currentPad wins, else GetPad(0).
    g_currentPad = fakePad;
    ctlGetPadCalls = 0;
    CHECK(GetCurrentCameraPad() ==
          reinterpret_cast<CPad*>(fakePad));
    CHECK(ctlGetPadCalls == 0);
    g_currentPad = nullptr;
    CHECK(GetCurrentCameraPad() ==
          reinterpret_cast<CPad*>(fakePad2));
    CHECK(ctlGetPadCalls == 1);

    // Empty bodies: callable, no effect.
    CheckValidCam();
    CameraFreeGlobalArrayDtor24();

    // bIsLampPost: each of the 14 MI globals, nothing else.
    uint16* mis[] = {&MI_SINGLESTREETLIGHTS1,
                     &MI_SINGLESTREETLIGHTS2,
                     &MI_SINGLESTREETLIGHTS3, &MI_BOLLARDLIGHT,
                     &MI_MLAMPPOST, &MI_STREETLAMP1,
                     &MI_STREETLAMP2, &MI_TELPOLE02,
                     &MI_TRAFFICLIGHTS_MIAMI,
                     &MI_TRAFFICLIGHTS_TWOVERTICAL,
                     &MI_TRAFFICLIGHTS_3, &MI_TRAFFICLIGHTS_4,
                     &MI_TRAFFICLIGHTS_GAY, &MI_TRAFFICLIGHTS_5};
    for (int32 i = 0; i < 14; i++)
        *mis[i] = static_cast<uint16>(1000 + i);
    for (int32 i = 0; i < 14; i++)
        CHECK(bIsLampPost(1000 + i));
    CHECK(!bIsLampPost(999));
    CHECK(!bIsLampPost(1014));
    CHECK(!bIsLampPost(-1000));
    // Full int32 compare against the uint16 global.
    CHECK(!bIsLampPost(1000 + 65536));

    // MakeAngleLessThan180.
    float a = 0.0f;
    MakeAngleLessThan180(a);
    CHECK(a == 0.0f);
    a = kPi;
    MakeAngleLessThan180(a);
    CHECK(a == -kPi); // exactly pi wraps to -pi
    a = -kPi;
    MakeAngleLessThan180(a);
    CHECK(a == -kPi);
    a = 4.0f;
    MakeAngleLessThan180(a);
    CHECK(Near(a, 4.0f - kTwoPi));
    a = -4.0f;
    MakeAngleLessThan180(a);
    CHECK(Near(a, -4.0f + kTwoPi));
    a = 7.0f;
    MakeAngleLessThan180(a);
    CHECK(Near(a, 7.0f - kTwoPi));
    a = -7.0f;
    MakeAngleLessThan180(a);
    CHECK(Near(a, -7.0f + kTwoPi));
    a = 20.0f;
    MakeAngleLessThan180(a);
    CHECK(Near(a, 20.0f - 3.0f * kTwoPi));
    a = std::nanf("");
    MakeAngleLessThan180(a);
    CHECK(std::isnan(a));

    // WellBufferMe.
    float value, speed;
    g_timeStep = 1.0f;
    value = 0.0f;
    speed = 0.0f;
    WellBufferMe(10.0f, &value, &speed, 1.0f, 1.0f, false);
    CHECK(Near(speed, 10.0f));
    CHECK(Near(value, 10.0f));

    g_timeStep = 0.5f;
    value = 0.0f;
    speed = 0.0f;
    WellBufferMe(10.0f, &value, &speed, 1.0f, 0.1f, false);
    CHECK(Near(speed, 0.5f));  // 0.5 * |10| * 0.1
    CHECK(Near(value, 0.25f)); // 0 + 0.5 * 0.5

    g_timeStep = 1.0f;
    value = 0.0f;
    speed = 0.0f;
    WellBufferMe(-10.0f, &value, &speed, 1.0f, 0.1f, false);
    CHECK(Near(speed, -1.0f));
    CHECK(Near(value, -1.0f));

    // Overshoot clamp: speed would reach 19, clamped to diff.
    value = 0.0f;
    speed = 9.0f;
    WellBufferMe(10.0f, &value, &speed, 1.0f, 10.0f, false);
    CHECK(Near(speed, 10.0f));
    CHECK(Near(value, 10.0f));

    // diffScale multiplies diff before the speed update.
    value = 0.0f;
    speed = 0.0f;
    WellBufferMe(10.0f, &value, &speed, 0.5f, 0.2f, false);
    CHECK(Near(speed, 1.0f)); // |5 - 0| * 0.2
    CHECK(Near(value, 1.0f));

    // Angle wrap: diff 6 wraps to 6 - 2pi before buffering.
    value = -3.0f;
    speed = 0.0f;
    WellBufferMe(3.0f, &value, &speed, 1.0f, 1.0f, true);
    CHECK(Near(speed, 6.0f - kTwoPi));
    CHECK(Near(value, -3.0f + (6.0f - kTwoPi)));
    // Same inputs without wrap go the long way round.
    value = -3.0f;
    speed = 0.0f;
    WellBufferMe(3.0f, &value, &speed, 1.0f, 1.0f, false);
    CHECK(Near(speed, 6.0f));
    CHECK(Near(value, 3.0f));

    // Time step above 10 is capped for the value update only
    // (the speed step still uses the full time step).
    g_timeStep = 20.0f;
    value = 0.0f;
    speed = 0.0f;
    WellBufferMe(100.0f, &value, &speed, 1.0f, 0.01f, false);
    CHECK(Near(speed, 20.0f));  // 20 * 100 * 0.01
    CHECK(Near(value, 200.0f)); // 20 * min(20, 10), overshoots

    // FTrunc / VecTrunc (rounding, despite the name).
    CHECK(Near(FTrunc(1.234f, 2), 1.23f));
    CHECK(Near(FTrunc(1.236f, 2), 1.24f));
    CHECK(Near(FTrunc(-1.234f, 2), -1.23f));
    CHECK(Near(FTrunc(-1.236f, 2), -1.24f));
    CHECK(Near(FTrunc(1.6f, 0), 2.0f));
    CHECK(Near(FTrunc(1.4f, 0), 1.0f));
    CHECK(Near(FTrunc(-1.6f, 0), -2.0f));
    CHECK(Near(FTrunc(123.456f, 1), 123.5f));
    CVector vec(1.234f, -1.236f, 9.99f);
    VecTrunc(&vec, 2);
    CHECK(Near(vec.x, 1.23f));
    CHECK(Near(vec.y, -1.24f));
    CHECK(Near(vec.z, 9.99f));

    // WaveFunc.
    CHECK(Near(WaveFunc(0.0f, 0.0f, 1.0f, 1.0f), 0.0f));
    CHECK(Near(WaveFunc(0.25f, 0.0f, 1.0f, 1.0f), 1.0f));
    CHECK(Near(WaveFunc(0.75f, 0.0f, 1.0f, 1.0f), -1.0f));
    CHECK(Near(WaveFunc(0.5f, 0.0f, 2.0f, 1.0f), 1.0f));
    CHECK(Near(WaveFunc(0.25f, 0.0f, 1.0f, 2.0f), 0.0f));
    CHECK(Near(WaveFunc(1.25f, 1.0f, 2.0f, 1.0f), 1.0f));

    // CameraObscuredByWaterLevel: active cam 1, Source
    // (1, 2, 5); cam 0 has a different Source to prove the
    // ActiveCam index is used.
    std::memset(g_theCamera, 0, sizeof(g_theCamera));
    SetActiveCam(1);
    CamField(1, 0x174, 0) = 1.0f;
    CamField(1, 0x174, 1) = 2.0f;
    CamField(1, 0x174, 2) = 5.0f;
    CamField(0, 0x174, 2) = -100.0f;
    ctlWaterOk = true;
    ctlWaterLevel = 5.0f;
    CHECK(CameraObscuredByWaterLevel()); // level >= z, equal
    CHECK(seenWater[0] == 1.0f && seenWater[1] == 2.0f &&
          seenWater[2] == 5.0f);
    ctlWaterLevel = 4.9f;
    CHECK(!CameraObscuredByWaterLevel());
    ctlWaterOk = false;
    ctlWaterLevel = 100.0f;
    CHECK(!CameraObscuredByWaterLevel());

    // GetNearestDistanceOfPedSphereToCameraNearClip.
    // Front (0,0,1), Source (0,0,10) on active cam 1, near
    // plane 0.5: candidate = centre.z - 10 - radius - 0.5.
    CamField(1, 0x168, 0) = 0.0f;
    CamField(1, 0x168, 1) = 0.0f;
    CamField(1, 0x168, 2) = 1.0f;
    CamField(1, 0x174, 0) = 0.0f;
    CamField(1, 0x174, 1) = 0.0f;
    CamField(1, 0x174, 2) = 10.0f;
    alignas(16) static char rwCamera[0xB0];
    At<float>(rwCamera, 0xA8) = 0.5f; // nearPlane
    At<void*>(g_scene, 0x8) = rwCamera;

    alignas(16) static char spheres[12 * 0x14];
    for (int32 i = 0; i < 12; i++) {
        At<float>(spheres, i * 0x14 + 0x0) = 0.0f;
        At<float>(spheres, i * 0x14 + 0x4) = 0.0f;
        At<float>(spheres, i * 0x14 + 0x8) = 20.0f;
        At<float>(spheres, i * 0x14 + 0xC) = 1.0f;
    }
    alignas(16) static char colData[0x58];
    At<void*>(colData, 0x8) = spheres; // m_pSphereArray
    alignas(16) static char colModel[0x38];
    At<void*>(colModel, 0x30) = colData; // m_pColData
    alignas(16) static char modelInfo[0x78];
    At<void*>(modelInfo, 0x60) = colModel; // m_pHitColModel
    g_modelInfoPtrs[7] = modelInfo;

    alignas(16) static char ped[0x40];
    static char clump[16];
    At<void*>(ped, 0x20) = clump;       // m_pRwObject
    At<int16>(ped, 0x32) = 7;           // m_nModelIndex
    ctlAnimateSphereZ = nullptr;
    float nearest = GetNearestDistanceOfPedSphereToCameraNearClip(
        reinterpret_cast<CPed*>(ped));
    CHECK(seenAnimateSelf == modelInfo);
    CHECK(seenAnimateClump == clump);
    CHECK(Near(nearest, 8.5f)); // 20 - 10 - 1 - 0.5

    // One nearer sphere wins; a NaN sphere is ignored (fmin).
    At<float>(spheres, 3 * 0x14 + 0x8) = 15.0f;
    At<float>(spheres, 3 * 0x14 + 0xC) = 2.0f;
    At<float>(spheres, 4 * 0x14 + 0x8) = std::nanf("");
    nearest = GetNearestDistanceOfPedSphereToCameraNearClip(
        reinterpret_cast<CPed*>(ped));
    CHECK(Near(nearest, 2.5f)); // 15 - 10 - 2 - 0.5

    // Spheres are read after Animate... runs: the stub moves
    // sphere 0 to z=12, giving 12 - 10 - 1 - 0.5 = 0.5.
    ctlAnimateSphereZ = &At<float>(spheres, 0x8);
    nearest = GetNearestDistanceOfPedSphereToCameraNearClip(
        reinterpret_cast<CPed*>(ped));
    CHECK(Near(nearest, 0.5f));
    ctlAnimateSphereZ = nullptr;

    if (failures == 0)
        std::printf("test_camera_free: all checks passed\n");
    return failures ? 1 : 0;
}
