// Host tests for Buoyancy.cpp (cBuoyancy, 10 ledger symbols).
// Weak stubs for symbols already reversed elsewhere come first
// (out-of-line, so the real TUs win when linked into gtarev and
// these win over tests/collision_stubs.cpp's weak-inert stubs
// by link order); the one not-yet-reversed external
// (FxPrtMult_c ctor, Effects/fxUtils.cpp) gets a strong stub.
// No libc/libm/std::/new/delete or vtable/typeinfo stubs.
// Objects are raw zeroed storage at the DWARF offsets, so no
// ctor externals run. Build (standalone):
//   g++ -std=c++17 -Wall -Wextra -O2 tests/test_buoyancy.cpp
//       source/game/Vehicles/Buoyancy.cpp
//       tests/collision_stubs.cpp -o /tmp/test_buoyancy
#undef NDEBUG
#include <cmath>
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Maths/Maths.h"  // Multiply3x3 decl
#include "../source/game/Vehicles/Buoyancy.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

template <typename T>
static T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

// --- recording / control state ---------------------------------
static bool waterReturns = true;
static float waterValue = 0.0f;
static CVector waterNormal(0.0f, 0.0f, 1.0f);
static int getWaterCalls = 0;
static bool lastWaterTouching = false;
static int getColModelCalls = 0;
static CVector speedValue(0.0f, 0.0f, 0.0f);
static int turnForceCalls = 0;
static CVector lastTurnForce, lastTurnPoint;
static float angleValue = 10.0f;
static void* taskSwimPtr = nullptr;
struct ParticleCall {
    void* system;
    CVector pos, vel;
    float a, b, c, d;
    float multSize, multLife;
    uint8 e;
};
static ParticleCall particles[64];
static int particleCalls = 0;
static int reportSplashCalls = 0;
static float lastReportVolume = 0.0f;
static int pedAudioCalls = 0;
static int32 lastPedAudioEvent = -1;
static int matrixDtorCalls = 0;

// --- weak stubs: already reversed ------------------------------
// Multiply3x3 / operator* (Maths.cpp), CVector::Normalise
// (Vector.cpp), CMatrix (Matrix.cpp), CWaterLevel
// (WaterLevel.cpp), CTimer (Timer.cpp), CEntity::GetColModel
// (Entity.cpp), CPhysical::GetSpeed/ApplyTurnForce
// (Physical.cpp), CGeneral (General.cpp), FxSystem_c::
// AddParticle (FxSystem.cpp), CAudioEngine::ReportWaterSplash
// (AudioEngine.cpp), CAEPedAudioEntity::AddAudioEvent
// (AEPedAudioEntity.cpp), CPedIntelligence::GetTaskSwim
// (PedIntelligence.cpp), g_fx (Fx.cpp), AudioEngine
// (AudioEngine.cpp).
__attribute__((weak)) CVector
StubMultiply3x3(const CMatrix& m, const CVector& v)
    asm("_Z11Multiply3x3RK7CMatrixRK7CVector");
__attribute__((weak)) CVector
StubMultiply3x3(const CMatrix& m, const CVector& v) {
    return CVector(m.xx * v.x + m.xy * v.y + m.xz * v.z,
                   m.yx * v.x + m.yy * v.y + m.yz * v.z,
                   m.zx * v.x + m.zy * v.y + m.zz * v.z);
}
__attribute__((weak)) CVector
StubMatrixTimesVector(const CMatrix& m, const CVector& v)
    asm("_ZmlRK7CMatrixRK7CVector");
__attribute__((weak)) CVector
StubMatrixTimesVector(const CMatrix& m, const CVector& v) {
    CVector r = StubMultiply3x3(m, v);
    return CVector(r.x + m.tx, r.y + m.ty, r.z + m.tz);
}
__attribute__((weak)) void CVector::Normalise() {
    const float mag2 = x * x + y * y + z * z;
    if (mag2 > 0.0f) {
        const float inv = 1.0f / std::sqrt(mag2);
        x *= inv;
        y *= inv;
        z *= inv;
    } else {
        x = 1.0f;  // original zero-length quirk
    }
}
__attribute__((weak)) CMatrix& CMatrix::operator=(
    const CMatrix& other) {
    std::memcpy(&xx, &other.xx, 0x40);
    return *this;
}
__attribute__((weak)) CMatrix::~CMatrix() { ++matrixDtorCalls; }
__attribute__((weak)) bool StubGetWaterLevel(float, float, float,
                                             float* level,
                                             bool touching,
                                             CVector* normal)
    asm("_ZN11CWaterLevel13GetWaterLevelEfffPfbP7CVector");
__attribute__((weak)) bool StubGetWaterLevel(float, float, float,
                                             float* level,
                                             bool touching,
                                             CVector* normal) {
    ++getWaterCalls;
    lastWaterTouching = touching;
    *level = waterValue;
    if (normal)
        *normal = waterNormal;
    return waterReturns;
}
extern float stubTimeStep asm("_ZN6CTimer12ms_fTimeStepE");
__attribute__((weak)) float stubTimeStep = 1.0f;
alignas(16) static char colModelStorage[0x38];
__attribute__((weak)) void* StubGetColModel(void*)
    asm("_ZN7CEntity11GetColModelEv");
__attribute__((weak)) void* StubGetColModel(void*) {
    ++getColModelCalls;
    return colModelStorage;
}
__attribute__((weak)) CVector StubGetSpeed(void*, CVector)
    asm("_ZN9CPhysical8GetSpeedE7CVector");
__attribute__((weak)) CVector StubGetSpeed(void*, CVector) {
    return speedValue;
}
__attribute__((weak)) void StubApplyTurnForce(void*, CVector force,
                                              CVector point)
    asm("_ZN9CPhysical14ApplyTurnForceE7CVectorS0_");
__attribute__((weak)) void StubApplyTurnForce(void*, CVector force,
                                              CVector point) {
    ++turnForceCalls;
    lastTurnForce = force;
    lastTurnPoint = point;
}
__attribute__((weak)) float StubGetAngle(float, float, float, float)
    asm("_ZN8CGeneral21GetAngleBetweenPointsEffff");
__attribute__((weak)) float StubGetAngle(float, float, float,
                                         float) {
    return angleValue;
}
__attribute__((weak)) float StubLimitAngle(float angle)
    asm("_ZN8CGeneral10LimitAngleEf");
__attribute__((weak)) float StubLimitAngle(float angle) {
    return angle;
}
__attribute__((weak)) void StubAddParticle(void* system,
                                           CVector* pos,
                                           CVector* vel, float a,
                                           void* mult, float b,
                                           float c, float d, uint8 e)
    asm("_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_c"
        "fffh");
__attribute__((weak)) void StubAddParticle(void* system,
                                           CVector* pos,
                                           CVector* vel, float a,
                                           void* mult, float b,
                                           float c, float d,
                                           uint8 e) {
    if (particleCalls < 64) {
        particles[particleCalls] = {system, *pos, *vel, a, b, c, d,
                                    At<float>(mult, 0x10),
                                    At<float>(mult, 0x18), e};
    }
    ++particleCalls;
}
__attribute__((weak)) alignas(16) char stubGFx[0xA8] asm("g_fx");
__attribute__((weak)) alignas(16) char stubAudioEngine[64]
    asm("AudioEngine");
__attribute__((weak)) void StubReportWaterSplash(void*, void*,
                                                 float volume,
                                                 uint8)
    asm("_ZN12CAudioEngine17ReportWaterSplashEP9CPhysicalfh");
__attribute__((weak)) void StubReportWaterSplash(void*, void*,
                                                 float volume,
                                                 uint8) {
    ++reportSplashCalls;
    lastReportVolume = volume;
}
__attribute__((weak)) void StubPedAudioEvent(void*, int32 event,
                                             float, float, void*,
                                             uint8, int32, uint32)
    asm("_ZN17CAEPedAudioEntity13AddAudioEventEiffP9CPhysicalhij");
__attribute__((weak)) void StubPedAudioEvent(void*, int32 event,
                                             float, float, void*,
                                             uint8, int32, uint32) {
    ++pedAudioCalls;
    lastPedAudioEvent = event;
}
__attribute__((weak)) void* StubGetTaskSwim(const void*)
    asm("_ZNK16CPedIntelligence11GetTaskSwimEv");
__attribute__((weak)) void* StubGetTaskSwim(const void*) {
    return taskSwimPtr;
}

// --- strong stub: not reversed yet -----------------------------
// FxPrtMult_c ctor (Effects/fxUtils.cpp, ledger unmapped).
void StubFxPrtMultCtor(void* mult, float red, float green,
                       float blue, float alpha, float size,
                       float rot, float life)
    asm("_ZN11FxPrtMult_cC1Efffffff");
void StubFxPrtMultCtor(void* mult, float red, float green,
                       float blue, float alpha, float size,
                       float rot, float life) {
    At<float>(mult, 0x00) = red;
    At<float>(mult, 0x04) = green;
    At<float>(mult, 0x08) = blue;
    At<float>(mult, 0x0C) = alpha;
    At<float>(mult, 0x10) = size;
    At<float>(mult, 0x14) = rot;
    At<float>(mult, 0x18) = life;
}

// --- fixtures ----------------------------------------------------
alignas(16) static char physStorage[0x800];
alignas(16) static char handlingStorage[0xE0];
static CMatrix physMatrix;
alignas(cBuoyancy) static char buoyancyStorage[sizeof(cBuoyancy)];
static cBuoyancy* buoy = nullptr;
static char wakeSystem, waterSplashSystem;

static void SetIdentity(CMatrix& m, float tx = 0.0f, float ty = 0.0f,
                        float tz = 0.0f) {
    std::memset(static_cast<void*>(&m), 0, sizeof(m));
    m.xx = m.yy = m.zz = 1.0f;
    m.tx = tx;
    m.ty = ty;
    m.tz = tz;
}

static void Reset() {
    waterReturns = true;
    waterValue = 0.0f;
    waterNormal = CVector(0.0f, 0.0f, 1.0f);
    getWaterCalls = 0;
    getColModelCalls = 0;
    speedValue = CVector(0.0f, 0.0f, 0.0f);
    turnForceCalls = 0;
    taskSwimPtr = nullptr;
    particleCalls = 0;
    reportSplashCalls = 0;
    pedAudioCalls = 0;
    stubTimeStep = 1.0f;
    fVolMultiplier = 1.0f;
    At<void*>(stubGFx, 0x68) = &wakeSystem;
    At<void*>(stubGFx, 0x70) = &waterSplashSystem;
    std::memset(physStorage, 0, sizeof(physStorage));
    std::memset(handlingStorage, 0, sizeof(handlingStorage));
    std::memset(colModelStorage, 0, sizeof(colModelStorage));
    SetIdentity(physMatrix);
    At<CMatrix*>(physStorage, 0x18) = &physMatrix;
    At<void*>(physStorage, 0x4A8) = handlingStorage;
    std::memset(buoyancyStorage, 0, sizeof(buoyancyStorage));
    buoy = new (buoyancyStorage) cBuoyancy();
    SetIdentity(buoy->mat);
}

static CPhysical* Phys() {
    return reinterpret_cast<CPhysical*>(physStorage);
}
static void SetType(uint8 type) {
    At<uint8>(physStorage, 0x5A) = type;
}
static void SetModel(int16 model) {
    At<int16>(physStorage, 0x32) = model;
}
static void SetColBox(float minX, float minY, float minZ, float maxX,
                      float maxY, float maxZ) {
    At<float>(colModelStorage, 0x00) = minX;
    At<float>(colModelStorage, 0x04) = minY;
    At<float>(colModelStorage, 0x08) = minZ;
    At<float>(colModelStorage, 0x0C) = maxX;
    At<float>(colModelStorage, 0x10) = maxY;
    At<float>(colModelStorage, 0x14) = maxZ;
}

int main() {
    // Globals as defined in Buoyancy.cpp (before Reset mutates
    // fVolMultiplier).
    CHECK_NEAR(fVolMultiplier, 1.0f);
    CHECK_NEAR(fBoatVolumeDistribution[0], 0.75f);
    CHECK_NEAR(fBoatVolumeDistributionSail[4], 1.1f);
    CHECK_NEAR(fBoatVolumeDistributionDinghy[7], 0.95f);
    CHECK_NEAR(fBoatVolumeDistributionSpeed[6], 0.6f);
    CHECK_NEAR(BOAT_BUOYANCY_DAMPING, 3.5f);
    CHECK(sizeof(cBuoyancy) == 0xE0);

    // CalcBuoyancyForce: invalid leaves outputs untouched.
    Reset();
    buoy->bBuoyancyCalcValid = false;
    CVector pos(9.0f, 9.0f, 9.0f), force(9.0f, 9.0f, 9.0f);
    CHECK(!buoy->CalcBuoyancyForce(Phys(), &pos, &force));
    CHECK_NEAR(pos.x, 9.0f);
    CHECK_NEAR(force.z, 9.0f);
    // Valid: basis scale 2, volume 10 * 0.5 * timeStep 2 = 10.
    buoy->bBuoyancyCalcValid = true;
    buoy->mat.xx = buoy->mat.yy = buoy->mat.zz = 2.0f;
    buoy->CentreOfBuoyancy = CVector(1.0f, 2.0f, 3.0f);
    buoy->VolumeUnderWater = 10.0f;
    buoy->BuoyancyConstant = 0.5f;
    stubTimeStep = 2.0f;
    CHECK(buoy->CalcBuoyancyForce(Phys(), &pos, &force));
    CHECK_NEAR(pos.x, 2.0f);
    CHECK_NEAR(pos.y, 4.0f);
    CHECK_NEAR(pos.z, 6.0f);
    CHECK_NEAR(force.x, 0.0f);
    CHECK_NEAR(force.z, 10.0f);
    // Downward momentum above 4x force zeroes it.
    At<float>(physStorage, 0x70) = 1.0f;   // moveSpeed.z
    At<float>(physStorage, 0xB0) = 100.0f; // mass
    CHECK(buoy->CalcBuoyancyForce(Phys(), &pos, &force));
    CHECK_NEAR(force.z, 0.0f);

    // FindWaterLevel / Norm clamping.
    Reset();
    buoy->Pos = CVector(10.0f, 20.0f, 5.0f);
    buoy->MinLimits = CVector(0.0f, 0.0f, 0.0f);
    buoy->MaxLimits = CVector(0.0f, 0.0f, 10.0f);
    CVector point(1.0f, 2.0f, 0.0f);
    tWaterLevel level = HIGH_N_DRY;
    waterValue = 8.0f;
    buoy->FindWaterLevel(CVector(0.0f, 0.0f, 5.0f), &point, &level);
    CHECK(level == IN_WATER);
    CHECK_NEAR(point.x, 1.0f);
    CHECK_NEAR(point.z, 3.0f);
    CHECK(lastWaterTouching);
    point = CVector(1.0f, 2.0f, 0.0f);
    waterValue = 20.0f;
    CVector normal;
    buoy->FindWaterLevelNorm(CVector(0.0f, 0.0f, 5.0f), &point,
                             &level, &normal);
    CHECK(level == SUBMERGED);
    CHECK_NEAR(point.z, 10.0f);
    CHECK_NEAR(normal.z, 1.0f);
    point = CVector(1.0f, 2.0f, 0.0f);
    waterValue = 0.0f;
    buoy->FindWaterLevel(CVector(0.0f, 0.0f, 5.0f), &point, &level);
    CHECK(level == HIGH_N_DRY);
    CHECK_NEAR(point.z, 0.0f);

    // PreCalcSetup: boat model 446.
    Reset();
    SetType(2);
    At<int32>(physStorage, 0x734) = 5;
    SetModel(446);
    SetColBox(-2.0f, -4.0f, -1.0f, 2.0f, 4.0f, 3.0f);
    SetIdentity(physMatrix, 7.0f, 8.0f, 9.0f);
    buoy->fWaterLevel = 10.0f;
    buoy->fWaveOffset = 0.25f;
    buoy->PreCalcSetup(Phys(), 0.75f);
    CHECK(buoy->bIsBoat);
    CHECK_NEAR(buoy->MaxLimits.y, 3.6f);
    CHECK_NEAR(buoy->MinLimits.y, -3.6f);
    CHECK_NEAR(buoy->xstep, 2.0f);
    CHECK_NEAR(buoy->ystep, 3.6f);
    CHECK_NEAR(buoy->zstep, 2.0f);
    CHECK_NEAR(buoy->xsc, 3.0f / 3.6f);
    CHECK_NEAR(buoy->ysc, 1.0f);
    CHECK_NEAR(buoy->zsc, 2.0f / 3.6f);
    CHECK_NEAR(buoy->Pos.x, 7.0f);
    CHECK_NEAR(buoy->ShipPos.z, 9.0f);
    CHECK_NEAR(buoy->ShipPos.x, 0.0f);
    CHECK_NEAR(buoy->fWaterLevel, 10.25f);
    CHECK_NEAR(buoy->BuoyancyConstant, 0.75f);
    CHECK_NEAR(buoy->count, 1.0f);
    CHECK(!buoy->bBuoyancyCalcValid);
    // Model 460 (non-boat): MinLimits.y from MaxLimits.y.
    Reset();
    SetType(2);
    SetModel(460);
    SetColBox(-2.0f, -4.0f, -1.0f, 2.0f, 4.0f, 3.0f);
    buoy->PreCalcSetup(Phys(), 1.0f);
    CHECK(!buoy->bIsBoat);
    CHECK_NEAR(buoy->MaxLimits.x, 0.6f);
    CHECK_NEAR(buoy->MaxLimits.y, 5.6f);
    CHECK_NEAR(buoy->MinLimits.y, -2.4f);
    CHECK_NEAR(buoy->MinLimits.z, -1.1f);
    // Vehicle type 3: mirrored y, flipped z limits.
    Reset();
    SetType(2);
    At<int32>(physStorage, 0x738) = 3;
    SetModel(100);
    SetColBox(-2.0f, -4.0f, -1.0f, 2.0f, 4.0f, 3.0f);
    buoy->PreCalcSetup(Phys(), 1.0f);
    CHECK_NEAR(buoy->MinLimits.y, -4.0f);
    CHECK_NEAR(buoy->MaxLimits.z, 1.1f);
    CHECK_NEAR(buoy->MinLimits.z, -0.85f);

    // SimpleSumBuoyancyData.
    Reset();
    buoy->MinLimits = CVector(0.0f, 0.0f, 0.0f);
    buoy->xsc = 0.5f;
    buoy->ysc = 0.25f;
    buoy->zsc = 2.0f;
    buoy->count = 1.0f;
    CVector sample(2.0f, 4.0f, 2.0f);
    CHECK_NEAR(buoy->SimpleSumBuoyancyData(sample, IN_WATER), 2.0f);
    CHECK_NEAR(buoy->VolumeUnderWater, 2.0f);
    CHECK_NEAR(buoy->CentreOfBuoyancy.x, 2.0f);
    CHECK_NEAR(buoy->CentreOfBuoyancy.y, 2.0f);
    CHECK_NEAR(buoy->CentreOfBuoyancy.z, 4.0f);
    CHECK_NEAR(buoy->count, 2.0f);
    CHECK(buoy->bBuoyancyCalcValid);
    CHECK_NEAR(buoy->SimpleSumBuoyancyData(sample, SUBMERGED), 2.0f);
    CHECK_NEAR(buoy->CentreOfBuoyancy.z, 4.0f);
    // Shallow sample contributes nothing.
    buoy->bBuoyancyCalcValid = false;
    fVolMultiplier = 0.5f;
    CVector shallow(0.0f, 0.0f, 0.1f);
    CHECK_NEAR(buoy->SimpleSumBuoyancyData(shallow, IN_WATER), 0.0f);
    CHECK(!buoy->bBuoyancyCalcValid);
    // Boat squares the scaled depth.
    buoy->bIsBoat = true;
    CVector boatSample(0.0f, 0.0f, 2.0f);
    CHECK_NEAR(buoy->SimpleSumBuoyancyData(boatSample, IN_WATER),
               0.5625f);

    // AddSplashParticles: too slow returns silently.
    Reset();
    SetType(2);
    At<float>(physStorage, 0x70) = 0.01f;
    buoy->AddSplashParticles(Phys(), CVector(0, 0, 0),
                             CVector(2, 0, 0), CVector(0, 1, 0), 0);
    CHECK(particleCalls == 0);
    CHECK(reportSplashCalls == 0);
    // Moving: (int)(2 * length) + 1 = 5 particles, clamped speed.
    At<float>(physStorage, 0x70) = 0.2f;
    SetIdentity(physMatrix, 10.0f, 0.0f, 0.0f);
    buoy->AddSplashParticles(Phys(), CVector(0, 0, 0),
                             CVector(2, 0, 0), CVector(0, 1, 0), 1);
    CHECK(particleCalls == 5);
    CHECK(particles[0].system ==
          static_cast<void*>(&waterSplashSystem));
    CHECK_NEAR(particles[0].vel.x, 6.0f);
    CHECK_NEAR(particles[0].vel.z, 12.0f);
    CHECK_NEAR(particles[0].multSize, 0.25f);  // halved
    CHECK_NEAR(particles[0].multLife, 0.1f);   // halved
    CHECK_NEAR(particles[0].b, -1.0f);
    CHECK_NEAR(particles[0].c, 1.2f);
    CHECK_NEAR(particles[0].d, 0.6f);
    CHECK(reportSplashCalls == 1);
    CHECK_NEAR(lastReportVolume, -100.0f);
    // Ped wake + audio, skipped while swimming.
    Reset();
    SetType(3);
    At<float>(physStorage, 0x70) = 0.2f;
    buoy->AddSplashParticles(Phys(), CVector(0, 0, 0),
                             CVector(0, 0, 0), CVector(1, 0, 0), 0);
    CHECK(particleCalls == 2);  // splash + wake
    CHECK(particles[1].system == static_cast<void*>(&wakeSystem));
    CHECK_NEAR(particles[1].pos.z, 0.5f);
    CHECK_NEAR(particles[1].b, 190.0f);  // angle 10 + 180
    CHECK(pedAudioCalls == 1);
    CHECK(lastPedAudioEvent == 76);
    Reset();
    SetType(3);
    At<float>(physStorage, 0x70) = 0.2f;
    taskSwimPtr = physStorage;
    buoy->AddSplashParticles(Phys(), CVector(0, 0, 0),
                             CVector(0, 0, 0), CVector(1, 0, 0), 0);
    CHECK(particleCalls == 1);  // splash only
    CHECK(pedAudioCalls == 0);
    CHECK(reportSplashCalls == 1);

    // SimpleCalcBuoyancy: all wet, edge splashes fire.
    Reset();
    SetType(2);
    At<float>(physStorage, 0x70) = 0.2f;
    buoy->MinLimits = CVector(-2.0f, -2.0f, -1.0f);
    buoy->MaxLimits = CVector(2.0f, 2.0f, 1.0f);
    buoy->xstep = buoy->ystep = 2.0f;
    buoy->xsc = buoy->ysc = buoy->zsc = 1.0f;
    buoy->count = 1.0f;
    waterValue = 0.5f;
    buoy->SimpleCalcBuoyancy(Phys());
    CHECK_NEAR(buoy->VolumeUnderWater, 0.75f);
    CHECK(buoy->bBuoyancyCalcValid);
    CHECK(particleCalls == 40);  // 8 edges * 5
    CHECK(reportSplashCalls == 8);
    // All dry: no volume, no splash.
    Reset();
    SetType(2);
    At<float>(physStorage, 0x70) = 0.2f;
    buoy->MinLimits = CVector(-2.0f, -2.0f, -1.0f);
    buoy->MaxLimits = CVector(2.0f, 2.0f, 1.0f);
    buoy->xstep = buoy->ystep = 2.0f;
    buoy->xsc = buoy->ysc = buoy->zsc = 1.0f;
    buoy->count = 1.0f;
    waterValue = -10.0f;
    buoy->SimpleCalcBuoyancy(Phys());
    CHECK_NEAR(buoy->VolumeUnderWater, 0.0f);
    CHECK(!buoy->bBuoyancyCalcValid);
    CHECK(particleCalls == 0);

    // ProcessBuoyancy: no water returns false even for boats.
    Reset();
    waterReturns = false;
    buoy->bIsBoat = true;
    pos = CVector(9, 9, 9);
    force = CVector(9, 9, 9);
    CHECK(!buoy->ProcessBuoyancy(Phys(), 1.0f, &pos, &force));
    CHECK_NEAR(force.z, 9.0f);
    // Ped analytic path.
    Reset();
    SetType(3);
    SetColBox(-1.0f, -1.0f, -1.0f, 1.0f, 1.0f, 1.0f);
    waterValue = 0.9f;
    CHECK(buoy->ProcessBuoyancy(Phys(), 2.0f, &pos, &force));
    CHECK(getColModelCalls >= 1);
    CHECK_NEAR(buoy->VolumeUnderWater, 1.0f);
    CHECK_NEAR(force.z, 2.0f);
    CHECK(particleCalls == 0);  // ratio == 1, no splash
    // Boat with invalid calculation still returns true.
    Reset();
    SetType(2);
    At<int32>(physStorage, 0x734) = 5;
    SetModel(446);
    SetColBox(-2.0f, -2.0f, -1.0f, 2.0f, 2.0f, 1.0f);
    waterValue = -10.0f;
    force = CVector(9, 9, 9);
    CHECK(buoy->ProcessBuoyancy(Phys(), 1.0f, &pos, &force));
    CHECK(!buoy->bBuoyancyCalcValid);
    CHECK_NEAR(force.z, 9.0f);  // untouched

    // ProcessBuoyancyBoat: Sail table, turn forces.
    Reset();
    SetType(2);
    At<int32>(physStorage, 0x734) = 5;
    SetModel(484);
    SetColBox(-2.0f, -2.0f, -1.0f, 2.0f, 2.0f, 1.0f);
    At<float>(handlingStorage, 0xB0) = 0.5f;  // damping
    waterValue = 0.5f;
    force = CVector(7.0f, 8.0f, 0.0f);
    CHECK(buoy->ProcessBuoyancyBoat(
        reinterpret_cast<CVehicle*>(physStorage), 18.0f, &pos,
        &force, false));
    {
        const float sail[9] = {0.55f, 0.95f, 0.55f, 0.75f, 1.1f,
                               0.75f, 0.3f,  0.8f,  0.3f};
        float expected = 0.0f;
        for (float mult : sail) {
            const float volume = (0.5f + mult) * mult;
            expected += (1.0f / 18.0f) * volume * volume * 18.0f;
        }
        CHECK_NEAR(force.z, expected);
    }
    CHECK_NEAR(force.x, 7.0f);  // never written
    CHECK_NEAR(force.y, 8.0f);
    CHECK(turnForceCalls == 9);
    CHECK_NEAR(lastTurnForce.x, 0.0f);
    CHECK(lastTurnForce.z > 0.0f);
    // noTurnForce suppresses ApplyTurnForce only.
    Reset();
    SetType(2);
    At<int32>(physStorage, 0x734) = 5;
    SetModel(484);
    SetColBox(-2.0f, -2.0f, -1.0f, 2.0f, 2.0f, 1.0f);
    waterValue = 0.5f;
    force = CVector(0, 0, 0);
    CHECK(buoy->ProcessBuoyancyBoat(
        reinterpret_cast<CVehicle*>(physStorage), 18.0f, &pos,
        &force, true));
    CHECK(turnForceCalls == 0);
    CHECK(force.z > 0.0f);
    // No water.
    Reset();
    waterReturns = false;
    CHECK(!buoy->ProcessBuoyancyBoat(
        reinterpret_cast<CVehicle*>(physStorage), 1.0f, &pos,
        &force, false));

    if (failures == 0)
        std::printf("test_buoyancy: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
