// CameraFree — see CameraFree.h for scope/status. Bodies
// follow the arm64 disassembly of the locked target build
// function by function; addresses in comments are the
// original entry points. Status: reversed, NOT verified.
#include "CameraFree.h"

#include <cmath> // sinf, powf, modff, fabs, fmin (real libm)

#include "../Collision/ColModel.h" // CColModel, CCollisionData, CColSphere
#include "Osw.h"                   // Scene (GlobalScene)
#include "Timer.h"                 // CTimer::ms_fTimeStep
#include "WaterLevel.h"            // CWaterLevel::GetWaterLevel

namespace {

// Float constants TERAMATI from .rodata: pi at 0x70C190
// (bits 0x40490FDB), 2pi at 0x710AF4 (0x40C90FDB); the
// negative forms at 0x710AEC / 0x710AF0 are their negations.
constexpr float kPi = 3.1415927f;
constexpr float kTwoPi = 6.2831855f;
static_assert(kPi == 3.141592653589793f, "pi float bits");
static_assert(kTwoPi == 6.283185307179586f, "2pi float bits");

// The wrap both MakeAngleLessThan180 and WellBufferMe inline:
// repeated subtraction/addition, comparisons exactly as the
// original (angle >= pi wraps down, angle < -pi wraps up).
float WrapPi(float angle) {
    if (angle >= kPi) {
        do {
            angle += -kTwoPi;
        } while (angle >= kPi);
    }
    if (angle < -kPi) {
        do {
            angle += kTwoPi;
        } while (angle < -kPi);
    }
    return angle;
}

// One FTrunc component with precomputed powers (VecTrunc
// shares them across components, TERAMATI).
float TruncWithPowers(float value, float powNext,
                      float powDigits) {
    float intPart;
    modff((powNext * value + (value < 0.0f ? -5.0f : 5.0f)) /
              10.0f,
          &intPart);
    return intPart / powDigits;
}

CCam& ActiveCam() {
    return TheCamera.Cams[TheCamera.ActiveCam];
}

// CPedModelInfo view: canonical PedWeaponTimeModelInfo.h
// cannot be included here (its BaseModelInfo.h stub CCamera
// collides with Camera.h's, TERAMATI by probe compile), so
// the one field read is reached by offset. m_pHitColModel
// +0x60 is TERAMATI in the canonical header and here.
struct PedModelInfoView {
    uint8 pad00[0x60];
    CColModel* m_pHitColModel; // 0x60
};
VALIDATE_OFFSET(PedModelInfoView, m_pHitColModel, 0x60);

// RwCamera view: nearPlane +0xA8 (Renderer/RwCamera.h layout
// note; that header also cannot be combined here, TERAMATI
// by probe compile).
struct RwCameraView {
    uint8 pad00[0xA8];
    float nearPlane; // 0xA8
};
VALIDATE_OFFSET(RwCameraView, nearPlane, 0xA8);

} // namespace

// --- Shared globals (extern only; definitions elsewhere) ---
extern CPad* currentPad asm("currentPad"); // 0xBBA8C8, Cam.cpp

// Model-index globals (uint16, TERAMATI ldrh + relocations).
extern uint16 MI_SINGLESTREETLIGHTS1;    // 0x8861D2
extern uint16 MI_SINGLESTREETLIGHTS2;    // 0x8861D4
extern uint16 MI_SINGLESTREETLIGHTS3;    // 0x8861D6
extern uint16 MI_BOLLARDLIGHT;           // 0x886244
extern uint16 MI_MLAMPPOST;              // 0x886260
extern uint16 MI_STREETLAMP1;            // 0x8861DA
extern uint16 MI_STREETLAMP2;            // 0x8861DC
extern uint16 MI_TELPOLE02;              // 0x886266
extern uint16 MI_TRAFFICLIGHTS_MIAMI;    // 0x8861C4
extern uint16 MI_TRAFFICLIGHTS_TWOVERTICAL; // 0x8861C8
extern uint16 MI_TRAFFICLIGHTS_3;        // 0x8861CA
extern uint16 MI_TRAFFICLIGHTS_4;        // 0x8861CC
extern uint16 MI_TRAFFICLIGHTS_GAY;      // 0x8861D0
extern uint16 MI_TRAFFICLIGHTS_5;        // 0x8861CE

// CModelInfo::ms_modelInfoPtrs (0xB666E0); canonical
// ModelInfo.h cannot be combined with Camera.h (above), so
// the array is externed by its mangled name as void*.
extern void* CModelInfo_ms_modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
// CPedModelInfo::AnimatePedColModelSkinnedWorld (0x45DAD8,
// reversed); returns CColModel*, discarded by the caller here.
void* CPedModelInfo_AnimatePedColModelSkinnedWorld(void* self,
                                                   void* clump)
    asm("_ZN13CPedModelInfo30AnimatePedColModelSkinnedWorld"
        "EP7RpClump");

// 0x2348D0: bare ret (see header).
extern "C" void CameraFreeGlobalArrayDtor24()
    asm("__cxx_global_array_dtor.24.CameraFree");
extern "C" void CameraFreeGlobalArrayDtor24() {}

// 0x49EEA0
CPad* GetCurrentCameraPad() {
    return currentPad ? currentPad : CPad::GetPad(0);
}

// 0x49EEB8: bare ret (see header).
void CheckValidCam() {}

// 0x4B035C
bool bIsLampPost(int32 model) {
    return model == MI_SINGLESTREETLIGHTS1 ||
           model == MI_SINGLESTREETLIGHTS2 ||
           model == MI_SINGLESTREETLIGHTS3 ||
           model == MI_BOLLARDLIGHT || model == MI_MLAMPPOST ||
           model == MI_STREETLAMP1 || model == MI_STREETLAMP2 ||
           model == MI_TELPOLE02 ||
           model == MI_TRAFFICLIGHTS_MIAMI ||
           model == MI_TRAFFICLIGHTS_TWOVERTICAL ||
           model == MI_TRAFFICLIGHTS_3 ||
           model == MI_TRAFFICLIGHTS_4 ||
           model == MI_TRAFFICLIGHTS_GAY ||
           model == MI_TRAFFICLIGHTS_5;
}

// 0x4B04E0
void WellBufferMe(float target, float* value, float* speed,
                  float diffScale, float accelScale,
                  bool wrapAngle) {
    float diff = target - *value;
    if (wrapAngle)
        diff = WrapPi(diff);
    float oldSpeed = *speed;
    diff *= diffScale;
    float delta = diff - oldSpeed;
    float step = CTimer::ms_fTimeStep *
                 (std::fabs(delta) * accelScale);
    // fcsel gt: only a strictly positive delta steps up;
    // zero/NaN take the negated branch (TERAMATI).
    float newSpeed = oldSpeed + (delta > 0.0f ? step : -step);
    *speed = newSpeed;
    if ((diff < 0.0f && newSpeed < diff) ||
        (diff > 0.0f && newSpeed > diff)) {
        newSpeed = diff;
        *speed = diff;
    }
    float timeStep = CTimer::ms_fTimeStep;
    *value += newSpeed * (timeStep < 10.0f ? timeStep : 10.0f);
}

// 0x4B05B0. Stores only on the branch that wrapped
// (TERAMATI); WrapPi on a local would store unconditionally,
// which differs only for NaN bit patterns, so the branches
// are spelled out here.
void MakeAngleLessThan180(float& angle) {
    float a = angle;
    if (a >= kPi) {
        do {
            a += -kTwoPi;
        } while (a >= kPi);
        angle = a;
    }
    if (a < -kPi) {
        do {
            a += kTwoPi;
        } while (a < -kPi);
        angle = a;
    }
}

// 0x4B13C8. digits+1 wraps in the original (add w8, w19, #1
// then scvtf); keep the wrap instead of signed-overflow UB.
float FTrunc(float value, int32 digits) {
    int32 next = static_cast<int32>(
        static_cast<uint32>(digits) + 1u);
    float powNext = powf(10.0f, static_cast<float>(next));
    float intPart;
    modff((powNext * value + (value < 0.0f ? -5.0f : 5.0f)) /
              10.0f,
          &intPart);
    // Second powf after the modff, as in the original.
    return intPart / powf(10.0f, static_cast<float>(digits));
}

// 0x4B1438
void VecTrunc(CVector* vec, int32 digits) {
    int32 next = static_cast<int32>(
        static_cast<uint32>(digits) + 1u);
    float powNext = powf(10.0f, static_cast<float>(next));
    float powDigits = powf(10.0f, static_cast<float>(digits));
    vec->x = TruncWithPowers(vec->x, powNext, powDigits);
    vec->y = TruncWithPowers(vec->y, powNext, powDigits);
    vec->z = TruncWithPowers(vec->z, powNext, powDigits);
}

// 0x4BF020
bool CameraObscuredByWaterLevel() {
    CCam& cam = ActiveCam();
    float level;
    if (!CWaterLevel::GetWaterLevel(cam.Source.x, cam.Source.y,
                                    cam.Source.z, &level, true,
                                    nullptr))
        return false;
    return level >= cam.Source.z;
}

// 0x4C0218
float GetNearestDistanceOfPedSphereToCameraNearClip(CPed* ped) {
    // CEntity fields (canonical Entity.h): m_pRwObject +0x20
    // (the RpClump here), m_nModelIndex +0x32 (TERAMATI).
    const CEntity& entity =
        *reinterpret_cast<const CEntity*>(ped);
    void* modelInfo =
        CModelInfo_ms_modelInfoPtrs[entity.m_nModelIndex];
    CPedModelInfo_AnimatePedColModelSkinnedWorld(
        modelInfo, entity.m_pRwObject);
    const CColSphere* spheres =
        static_cast<const PedModelInfoView*>(modelInfo)
            ->m_pHitColModel->m_pColData->m_pSphereArray;
    float nearPlane =
        reinterpret_cast<const RwCameraView*>(Scene.camera)
            ->nearPlane;
    const CCam& cam = ActiveCam();
    // Dot products in the original's y, x, z accumulation
    // order (TERAMATI fmadd chain).
    float plane = cam.Front.x * cam.Source.x +
                  cam.Front.y * cam.Source.y;
    plane = cam.Front.z * cam.Source.z + plane;
    float nearest = 999999.0f; // .rodata 0x744794
    for (int32 i = 0; i < 12; i++) {
        const CColSphere& sphere = spheres[i];
        float dist = sphere.m_vecCentre.x * cam.Front.x +
                     sphere.m_vecCentre.y * cam.Front.y;
        dist = sphere.m_vecCentre.z * cam.Front.z + dist;
        dist = dist - plane;
        dist = dist - sphere.m_fRadius;
        dist = dist - nearPlane;
        nearest = std::fmin(nearest, dist);
    }
    return nearest;
}

// 0x4C0CB4
float WaveFunc(float value, float start, float end,
               float cycles) {
    float phase = (value - start) / (end - start);
    phase *= cycles;
    phase *= 360.0f;
    phase *= kPi;
    phase /= 180.0f;
    return sinf(phase);
}
