// FxEmitter_c — see FxEmitter_c.h for layout, quirks and
// conflicts. Reversed from arm64 disassembly 0x438D34..
// 0x439B10 of the locked target build; NOT verified on
// device.
#include "FxEmitter_c.h"

#include <cmath>
#include <cstdlib>

// External statics/functions (asm labels where the C++
// spelling would need another worker's header; mangled names
// TERAMATI from PLT/GOT relocations).
extern float ext_CWeather_Wind asm("_ZN8CWeather4WindE");
extern float ext_CWeather_Rain asm("_ZN8CWeather4RainE");
extern float ext_CMaths_SinTable[256]
    asm("_ZN6CMaths11ms_SinTableE");
// MobileSettings::settings entry stride 0x28, value at +0x10
// (TERAMATI; entry 0 is the FX quality, INFERENSI).
struct MobileSettingsEntry {
    const char* name;            // 0x00
    const char* const* values;   // 0x08
    int32 value;                 // 0x10
    uint8 m_pad14[0x14];
};
extern MobileSettingsEntry ext_MobileSettings_settings[]
    asm("_ZN14MobileSettings8settingsE");

void RwMatrixMultiply(RwMatrixTag* dst, const RwMatrixTag* a,
                      const RwMatrixTag* b);
RwMatrixTag* RwMatrixUpdate(RwMatrixTag* matrix);
void TestMatrix(RwMatrixTag* matrix);
RwV3d* RwV3dNormalize(RwV3d* dst, const RwV3d* src);
RwV3d* RwV3dTransformVectors(RwV3d* dst, const RwV3d* src,
                             int32 count,
                             const RwMatrixTag* matrix);
void RotateVecIntoVec(RwV3d* dst, RwV3d* a, RwV3d* b);

namespace {

// rand()%10000 scaled: signed [-1,1) and unsigned [0,1).
// Constants are the exact .rodata floats (TERAMATI).
float RandSigned() {
    return static_cast<float>(std::rand() % 10000) * 0.0002f -
           1.0f;
}
float Rand01() {
    return static_cast<float>(std::rand() % 10000) * 0.0001f;
}

FxEmitterBP_c* Bp(FxPrim_c* prim) {
    return static_cast<FxEmitterBP_c*>(prim->m_bpPtr);
}

// Identity as written by both AddParticle overloads: basis
// and pos set, flags ORed with 0x20003, pad words untouched.
void SetIdentity(RwMatrixTag* matrix) {
    matrix->right = {1.0f, 0.0f, 0.0f};
    matrix->flags |= 0x20003;
    matrix->up = {0.0f, 1.0f, 0.0f};
    matrix->at = {0.0f, 0.0f, 1.0f};
    matrix->pos = {0.0f, 0.0f, 0.0f};
}

// Shared tail of both AddParticle overloads once the local
// matrix is built. testMatrix is the matrix overload's two
// extra TestMatrix calls (TERAMATI).
void AddParticleTail(FxEmitter_c* self, RwMatrixTag* world,
                     RwMatrixTag* combined, RwMatrixTag* local,
                     RwV3d* vel, float a, FxPrtMult_c* mult,
                     float b, float c, uint8 d,
                     EmissionInfo_t* info, bool testMatrix) {
    FxSystem_c* system = self->m_fxSysPtr;
    if (system->m_parentMat) {
        RwMatrixMultiply(combined, local, system->m_parentMat);
    } else {
        *combined = *local;
    }
    if (testMatrix) {
        TestMatrix(combined);
    }
    RwMatrixTag* bpMatrix = g_fxMan.FxRwMatrixCreate();
    Bp(self)->GetRWMatrix(bpMatrix);
    RwMatrixMultiply(world, bpMatrix, combined);
    g_fxMan.FxRwMatrixDestroy(bpMatrix);
    if (testMatrix) {
        TestMatrix(world);
    }
    FxEmitterPrt_c* particle =
        self->CreateParticle(info, world, vel, a, mult, c, d);
    if (b >= 0.0f && particle) {
        particle->m_zRot =
            static_cast<uint8>(static_cast<int32>(b * 0.5f));
    }
    g_fxMan.FxRwMatrixDestroy(local);
    g_fxMan.FxRwMatrixDestroy(combined);
    g_fxMan.FxRwMatrixDestroy(world);
}

void ProcessEmission(FxEmitter_c* self, EmissionInfo_t* info) {
    FxSystem_c* system = self->m_fxSysPtr;
    Bp(self)->m_fxInfoMan.ProcessEmissionInfo(
        0.0f, 0.0f, system->m_bpPtr->m_length,
        system->m_useConstTime, info);
}

} // namespace

// 0x438D34. m_enabled is left untouched.
uint8 FxEmitter_c::Init(FxPrimBP_c* bp, FxSystem_c* system) {
    m_bpPtr = bp;
    m_fxSysPtr = system;
    m_particleCount = 0.0f;
    return 1;
}

// 0x438D48.
void FxEmitter_c::Update(float currTime, float deltaTime) {
    if (m_enabled && !m_fxSysPtr->m_stopParticleCreation) {
        CreateParticles(currTime, deltaTime);
    }
}

// 0x439010.
void FxEmitter_c::Reset() {
    m_particleCount = 0.0f;
}

// 0x438D64.
void FxEmitter_c::CreateParticles(float currTime,
                                  float deltaTime) {
    FxSystem_c* system = m_fxSysPtr;
    FxEmitterBP_c* bp = Bp(this);
    EmissionInfo_t info;
    bp->m_fxInfoMan.ProcessEmissionInfo(
        currTime, deltaTime, system->m_bpPtr->m_length,
        system->m_useConstTime, &info);

    float rate = static_cast<float>(system->m_rateMult_ui16) /
                 1000.0f;
    int32 quality = ext_MobileSettings_settings[0].value;
    if (quality == 0) {
        rate *= 0.5f;
    } else if (quality == 1) {
        rate *= 0.75f;
    }

    float lodStart =
        static_cast<float>(bp->m_lodStart_ui16) * 0.015625f;
    float lodFactor;
    if (system->m_distToCam < lodStart) {
        lodFactor = 1.0f;
    } else {
        float lodEnd =
            static_cast<float>(bp->m_lodEnd_ui16) * 0.015625f;
        lodFactor = 0.0f;
        if (system->m_distToCam <= lodEnd) {
            lodFactor = 1.0f - (system->m_distToCam - lodStart) /
                                   (lodEnd - lodStart);
        }
    }
    // Accumulated before the weather/count early-outs: a
    // rejected frame keeps the count (quirk).
    m_particleCount += rate * (lodFactor * info.count);

    if (ext_CWeather_Wind < info.weather[0] ||
        ext_CWeather_Wind > info.weather[1] ||
        ext_CWeather_Rain < info.weather[2] ||
        m_particleCount < 1.0f ||
        ext_CWeather_Rain > info.weather[3]) {
        return;
    }

    RwMatrixTag* world = g_fxMan.FxRwMatrixCreate();
    RwMatrixTag* combined = g_fxMan.FxRwMatrixCreate();
    TestMatrix(&system->m_offsetMat);
    RwMatrixUpdate(&system->m_offsetMat);
    if (system->m_parentMat) {
        RwMatrixMultiply(combined, &system->m_offsetMat,
                         system->m_parentMat);
    } else {
        *combined = system->m_offsetMat;
    }
    RwMatrixTag* bpMatrix = g_fxMan.FxRwMatrixCreate();
    bp->GetRWMatrix(bpMatrix);
    RwMatrixMultiply(world, bpMatrix, combined);
    g_fxMan.FxRwMatrixDestroy(bpMatrix);

    int32 count = static_cast<int32>(m_particleCount);
    for (int32 i = 0; i < count; ++i) {
        FxPrtMult_c mult;
        float b = static_cast<float>(i) * deltaTime /
                  m_particleCount;
        CreateParticle(&info, world, nullptr, 1.2f, &mult, b,
                       system->m_createLocal);
        count = static_cast<int32>(m_particleCount);
    }
    m_particleCount -= static_cast<float>(count);

    g_fxMan.FxRwMatrixDestroy(combined);
    g_fxMan.FxRwMatrixDestroy(world);
}

// 0x439018.
void FxEmitter_c::AddParticle(RwV3d* pos, RwV3d* vel, float a,
                              FxPrtMult_c* mult, float b,
                              float c, uint8 d) {
    EmissionInfo_t info;
    ProcessEmission(this, &info);
    RwMatrixTag* world = g_fxMan.FxRwMatrixCreate();
    RwMatrixTag* combined = g_fxMan.FxRwMatrixCreate();
    RwMatrixTag* local = g_fxMan.FxRwMatrixCreate();
    SetIdentity(local);
    local->pos = *pos;
    RwMatrixUpdate(local);
    AddParticleTail(this, world, combined, local, vel, a, mult,
                    b, c, d, &info, false);
}

// 0x4398DC. The identity write is fully overwritten by the
// argument copy (dead writes in the original, kept).
void FxEmitter_c::AddParticle(RwMatrixTag* matrix, RwV3d* vel,
                              float a, FxPrtMult_c* mult,
                              float b, float c, uint8 d) {
    EmissionInfo_t info;
    ProcessEmission(this, &info);
    RwMatrixTag* world = g_fxMan.FxRwMatrixCreate();
    RwMatrixTag* combined = g_fxMan.FxRwMatrixCreate();
    RwMatrixTag* local = g_fxMan.FxRwMatrixCreate();
    SetIdentity(local);
    *local = *matrix;
    RwMatrixUpdate(local);
    AddParticleTail(this, world, combined, local, vel, a, mult,
                    b, c, d, &info, true);
}

// 0x439210.
FxEmitterPrt_c* FxEmitter_c::CreateParticle(
    EmissionInfo_t* info, RwMatrixTag* matrix, RwV3d* vel,
    float a, FxPrtMult_c* mult, float b, uint8 localToSystem) {
    FxSystem_c* system = m_fxSysPtr;
    FxEmitterBP_c* bp = Bp(this);
    FxEmitterPrt_c* particle = static_cast<FxEmitterPrt_c*>(
        g_fxMan.GetParticle(0));
    if (!particle && system->m_mustCreatePrts) {
        g_fxMan.FreeUpParticle();
        particle = static_cast<FxEmitterPrt_c*>(
            g_fxMan.GetParticle(0));
    }
    if (!particle) {
        return nullptr;
    }

    particle->m_currLife = 0.0f;
    particle->m_life =
        mult->m_life * (info->life.y * RandSigned() + info->life.x);
    particle->m_fxSysPtr = system;
    particle->m_multR =
        static_cast<uint8>(static_cast<int32>(mult->m_red * 255.0f));
    particle->m_multG = static_cast<uint8>(
        static_cast<int32>(mult->m_green * 255.0f));
    particle->m_multB = static_cast<uint8>(
        static_cast<int32>(mult->m_blue * 255.0f));
    particle->m_multA = static_cast<uint8>(
        static_cast<int32>(mult->m_alpha * 255.0f));
    particle->m_multSize = static_cast<uint8>(
        static_cast<int32>(mult->m_size * 255.0f));
    particle->m_localToSystem = localToSystem;
    particle->m_multRot = static_cast<uint8>(
        static_cast<int32>(mult->m_rot * 255.0f));
    particle->m_randR =
        static_cast<uint8>(static_cast<int32>(Rand01() * 255.0f));
    particle->m_randG =
        static_cast<uint8>(static_cast<int32>(Rand01() * 255.0f));
    particle->m_randB =
        static_cast<uint8>(static_cast<int32>(Rand01() * 255.0f));
    particle->m_brightness =
        static_cast<uint8>(static_cast<int32>(b * 100.0f));
    particle->m_currRot =
        info->rot[0] + Rand01() * (info->rot[1] - info->rot[0]);
    particle->m_zRot = 0xFF;

    if (particle->m_localToSystem) {
        // Overwrites the caller's matrix (quirk).
        bp->GetRWMatrix(matrix);
    }

    RwV3d offset;
    if (std::fabs(info->radius) < 0.001f) {
        offset.x = info->sizeMin.x +
                   Rand01() * (info->sizeMax.x - info->sizeMin.x);
        offset.y = info->sizeMin.y +
                   Rand01() * (info->sizeMax.y - info->sizeMin.y);
        offset.z = info->sizeMin.z +
                   Rand01() * (info->sizeMax.z - info->sizeMin.z);
    } else {
        offset.x = RandSigned();
        offset.y = RandSigned();
        offset.z = RandSigned();
        float scale;
        if (info->radius < 0.0f) {
            scale = (1.0f / std::sqrt(offset.x * offset.x +
                                      offset.y * offset.y +
                                      offset.z * offset.z)) *
                    info->radius;
        } else {
            scale = (1.0f / std::sqrt(offset.x * offset.x +
                                      offset.y * offset.y +
                                      offset.z * offset.z)) *
                    Rand01() * info->radius;
        }
        offset.x *= scale;
        offset.y *= scale;
        offset.z *= scale;
    }
    offset.x += info->pos.x;
    offset.y += info->pos.y;
    offset.z += info->pos.z;
    particle->m_pos.x = matrix->pos.x + offset.x * matrix->right.x +
                        offset.y * matrix->up.x +
                        offset.z * matrix->at.x;
    particle->m_pos.y = matrix->pos.y + offset.x * matrix->right.y +
                        offset.y * matrix->up.y +
                        offset.z * matrix->at.y;
    particle->m_pos.z = matrix->pos.z + offset.x * matrix->right.z +
                        offset.y * matrix->up.z +
                        offset.z * matrix->at.z;

    if (vel) {
        particle->m_vel = *vel;
    } else {
        float angle1 = Rand01() * 6.28318f;
        // As written in the binary, not a min/max lerp:
        // deg2rad * (angle.x + rand01 * (angle.x - angle.y)).
        float angle2 = 0.01745328f * info->angle.x +
                       Rand01() * (0.01745328f * info->angle.x -
                                   0.01745328f * info->angle.y);
        auto sinIndex = [](float angle) {
            // fcvtzu + & 0xFF in the original; negative
            // angles saturate to 0 there.
            if (!(angle > 0.0f)) {
                return 0u;
            }
            return static_cast<uint32>(angle * 256.0f /
                                       6.2831855f) &
                   0xFFu;
        };
        uint32 i1 = sinIndex(angle1);
        uint32 i2 = sinIndex(angle2);
        RwV3d sinDir;
        sinDir.x = ext_CMaths_SinTable[i2] *
                   ext_CMaths_SinTable[(i1 + 64) & 0xFFu];
        sinDir.y = ext_CMaths_SinTable[(i2 + 64) & 0xFFu];
        sinDir.z = ext_CMaths_SinTable[i2] *
                   ext_CMaths_SinTable[i1];
        RwV3d dirBase =
            info->dir.x > 10.0f ? particle->m_pos : info->dir;
        RwV3dNormalize(&dirBase, &dirBase);
        RwV3d transformed;
        RwV3dTransformVectors(&transformed, &dirBase, 1, matrix);
        RwV3d rotated;
        RotateVecIntoVec(&rotated, &sinDir, &transformed);
        float speed =
            info->speed.y * RandSigned() + info->speed.x;
        particle->m_vel.x = rotated.x * speed;
        particle->m_vel.y = rotated.y * speed;
        particle->m_vel.z = rotated.z * speed;
    }
    particle->m_vel.x += system->m_velAdd.x;
    particle->m_vel.y += system->m_velAdd.y;
    particle->m_vel.z += system->m_velAdd.z;

    bp->UpdateParticle(a, particle);
    bp->m_particleList.AddItem(particle);
    return particle;
}
