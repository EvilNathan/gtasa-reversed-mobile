// cBuoyancy — see Buoyancy.h for scope/status. Bodies from the
// arm64 disassembly of the locked target build; addresses in
// the header. Status: reversed, NOT verified on device.
//
// Layout/access notes (TERAMATI unless marked):
// - CPhysical is the canonical Core/Physical.h class. CVehicle
//   and CPed fields are raw offsets (names from the DWARF
//   layouts in Vehicles/Vehicle.h / Peds/Ped.h, which cannot be
//   included here, see Buoyancy.h): CVehicle m_baseVehicleType
//   +0x734, m_vehicleType +0x738, pHandling +0x4A8 and
//   tHandlingData::fSuspensionDamping at pHandling+0xB0; CPed
//   m_PedAudioEntity +0x198, m_pPedIntelligence +0x538,
//   m_pPlayerData +0x540 and the float at m_pPlayerData+0xAC
//   (inside CPlayerPedData's opaque tail, name BELUM TERBUKTI).
// - Fx_c / CAudioEngine / CAEPedAudioEntity / CPedIntelligence
//   are reached through asm-labelled externals with the
//   original mangled names (their headers redefine Fx_c /
//   CAudioEngine against Core/Physical.h's partial copies).
//   g_fx member offsets +0x68 (m_fxSysWake) and +0x70
//   (m_fxSysWaterSplash) and FxPrtMult_c m_size +0x10 /
//   m_life +0x18 are the DWARF layout in Fx/Fx.h.

#include "Buoyancy.h"

#include <cmath>
#include <cstdlib>

#include "../Core/General.h"     // CGeneral
#include "../Core/Physical.h"    // CPhysical, CEntity, CColModel
#include "../Core/WaterLevel.h"  // CWaterLevel::GetWaterLevel
#include "../Maths/Maths.h"      // Multiply3x3, operator*

// --- Floater.cpp globals (.data contents TERAMATI) ---
float fVolMultiplier = 1.0f;
float fBoatVolumeDistribution[9] = {0.75f, 0.9f, 0.75f, 0.95f,
                                    1.0f,  0.95f, 0.4f, 0.7f,
                                    0.4f};
float fBoatVolumeDistributionCat[9] = {0.9f, 0.3f, 0.9f, 1.0f,
                                       0.5f, 1.0f, 0.95f, 0.4f,
                                       0.95f};
float fBoatVolumeDistributionSail[9] = {0.55f, 0.95f, 0.55f, 0.75f,
                                        1.1f,  0.75f, 0.3f,  0.8f,
                                        0.3f};
float fBoatVolumeDistributionDinghy[9] = {0.65f, 0.85f, 0.65f, 0.85f,
                                          1.1f,  0.85f, 0.65f, 0.95f,
                                          0.65f};
float fBoatVolumeDistributionSpeed[9] = {0.7f, 0.9f, 0.7f, 0.95f,
                                         1.0f, 0.95f, 0.6f, 0.7f,
                                         0.6f};
float BOAT_BUOYANCY_DAMPING = 3.5f;

// mod_Buoyancy storage: raw BSS exactly as the original global
// initialiser leaves it (zeroed, mat.m_pRwMat/m_owner zero);
// a typed definition would register a D1 destructor the
// original does not have (see Buoyancy.h).
__attribute__((used)) alignas(cBuoyancy) static char
    mod_BuoyancyStorage[sizeof(cBuoyancy)]
    asm("mod_Buoyancy");

namespace {

template <typename T>
T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
const T& At(const void* base, std::size_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

// Position reference exactly as the original computes it
// (m_pMat ? &m_pMat->tx : &m_transform.m_translate).
CVector& PosRef(CPhysical* physical) {
    return physical->m_pMat
               ? *reinterpret_cast<CVector*>(&physical->m_pMat->tx)
               : physical->m_transform.m_translate;
}

}  // namespace

// --- Externals with conflicting partial declarations (original
// mangled names). FxPrtMult_c ctor is Effects/fxUtils.cpp, not
// reversed yet; the rest are reversed in their own TUs. ---
void FxPrtMultCtor(void* mult, float red, float green, float blue,
                   float alpha, float size, float rot, float life)
    asm("_ZN11FxPrtMult_cC1Efffffff");  // 0x440764
void FxAddParticle(void* system, CVector* pos, CVector* vel,
                   float a, void* mult, float b, float c, float d,
                   uint8 e)
    asm("_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_c"
        "fffh");  // 0x43F3C0
extern char g_fxStorage[] asm("g_fx");  // 0xA062A8
void ReportWaterSplash(void* engine, CPhysical* physical,
                       float volume, uint8 a)
    asm("_ZN12CAudioEngine17ReportWaterSplashEP9CPhysicalfh");
extern char AudioEngineStorage[] asm("AudioEngine");  // 0xBB65F8
void PedAudioAddEvent(void* audio, int32 event, float volume,
                      float frequency, CPhysical* physical,
                      uint8 surface, int32 event2, uint32 delay)
    asm("_ZN17CAEPedAudioEntity13AddAudioEventEiffP9CPhysicalhij");
void* GetTaskSwim(const void* intelligence)
    asm("_ZNK16CPedIntelligence11GetTaskSwimEv");

// 0x693258 (D2 only, weak in the original): tail-call to
// CMatrix::~CMatrix on mat; nothing else is destroyed.
__attribute__((used)) void DestructBuoyancy(cBuoyancy* self)
    asm("_ZN9cBuoyancyD2Ev");
void DestructBuoyancy(cBuoyancy* self) { self->mat.~CMatrix(); }

// 0x691F04. Sets bIsBoat, copies the collision bounding box
// into Min/MaxLimits, applies the per-model limit tweaks below
// (model ids and factors TERAMATI from the switch jump table at
// 0x761B64 and the .rodata constants), derives step/scale, and
// snapshots Pos/ShipPos. Quirks: fWaterLevel accumulates
// fWaveOffset on every call; pObject, CalcSubsample,
// bUpsideDown and bSkipping are NOT reset here; the scale
// normalisation compares against MaxLimits.z, not xstep.
void cBuoyancy::PreCalcSetup(CPhysical* physical,
                             float buoyancyConstant) {
    bIsBoat = physical->m_info.nType == 2 &&
              At<int32>(physical, 0x734) == 5;
    const CColModel& colModel = physical->GetColModel();
    MinLimits = colModel.m_boxBound.m_vecMin;
    MaxLimits = colModel.m_boxBound.m_vecMax;
    const int32 model = physical->m_nModelIndex;
    if (bIsBoat) {
        switch (model) {
        case 446:
            MaxLimits.y *= 0.9f;
            MinLimits.y *= 0.9f;
            break;
        case 452:
            MaxLimits.y *= 1.25f;
            MinLimits.y *= 0.83f;
            break;
        case 453:
        case 493:
            MinLimits.y *= 0.9f;
            break;
        case 454:
            MaxLimits.y *= 1.3f;
            MinLimits.y *= 0.82f;
            MinLimits.z += -0.2f;
            break;
        case 472:
            MaxLimits.y *= 1.1f;
            MinLimits.y *= 0.9f;
            MinLimits.z += -0.3f;
            break;
        case 473:
            MaxLimits.y *= 1.3f;
            MinLimits.y *= 0.9f;
            MinLimits.z += -0.2f;
            break;
        case 484:
            MaxLimits.y *= 1.1f;
            MinLimits.y *= 0.9f;
            break;
        case 595:
            MaxLimits.y *= 1.25f;
            MinLimits.y *= 0.8f;
            MinLimits.z += -0.1f;
            break;
        default:
            MaxLimits.y *= 1.05f;
            MinLimits.y *= 0.9f;
            break;
        }
    } else if (model == 460) {
        // MinLimits.y is derived from MaxLimits.y, not scaled
        // from its own value (TERAMATI 0x691FE0).
        const float maxY = MaxLimits.y;
        MaxLimits.x *= 0.3f;
        MaxLimits.y = maxY * 1.4f;
        MinLimits.x *= 0.3f;
        MinLimits.y = maxY * -0.6f;
        MinLimits.z += -0.1f;
    } else if (model == 417) {
        MaxLimits.y *= 1.15f;
        MinLimits.y *= 0.4f;
    } else if (physical->m_info.nType == 2 &&
               At<int32>(physical, 0x738) == 3) {
        MinLimits.y = -MaxLimits.y;
        const float minZ = MinLimits.z;
        MaxLimits.z = minZ * -1.1f;
        MinLimits.z = minZ * 0.85f;
    }
    xstep = (MaxLimits.x - MinLimits.x) * 0.5f;
    ystep = (MaxLimits.y - MinLimits.y) * 0.5f;
    zstep = (MaxLimits.z - MinLimits.z) * 0.5f;
    if (zstep > MaxLimits.z && zstep > ystep) {
        xsc = MaxLimits.z / zstep;
        ysc = ystep / zstep;
        zsc = 1.0f;
    } else if (ystep > MaxLimits.z && ystep > zstep) {
        xsc = MaxLimits.z / ystep;
        ysc = 1.0f;
        zsc = zstep / ystep;
    } else {
        xsc = 1.0f;
        ysc = ystep / MaxLimits.z;
        zsc = zstep / MaxLimits.z;
    }
    bBuoyancyCalcValid = false;
    VolumeUnderWater = 0.0f;
    CentreOfBuoyancy = CVector(0.0f, 0.0f, 0.0f);
    count = 1.0f;
    Pos = PosRef(physical);
    ShipPos = CVector(0.0f, 0.0f, Pos.z);
    BuoyancyConstant = buoyancyConstant;
    fWaterLevel += fWaveOffset;
}

// 0x692B14. Also inlined at the end of ProcessBuoyancy.
bool cBuoyancy::CalcBuoyancyForce(CPhysical* physical,
                                  CVector* pos, CVector* force) {
    if (!bBuoyancyCalcValid)
        return false;
    *pos = Multiply3x3(mat, CentreOfBuoyancy);
    force->x = 0.0f;
    force->y = 0.0f;
    force->z = VolumeUnderWater * BuoyancyConstant *
               CTimer::ms_fTimeStep;
    const float momentum =
        physical->m_vecMoveSpeed.z * physical->m_fMass;
    if (momentum > force->z * 4.0f) {
        const float reduced = force->z - momentum;
        force->z = reduced > 0.0f ? reduced : 0.0f;
    }
    return true;
}

// Shared body of FindWaterLevel / FindWaterLevelNorm (the
// originals differ only in the normal pointer passed through).
// *out enters as the local sample point and leaves with z
// replaced by the clamped depth below the water surface
// relative to in.z; x/y are left as entered. The GetWaterLevel
// return value is ignored (TERAMATI): on failure out->z keeps
// whatever GetWaterLevel left there and is still clamped.
static void FindWaterLevelImpl(cBuoyancy* self, const CVector& in,
                               CVector* out, tWaterLevel* level,
                               CVector* normal) {
    *level = IN_WATER;
    const CVector rotated = Multiply3x3(self->mat, *out);
    CWaterLevel::GetWaterLevel(self->Pos.x + rotated.x,
                               rotated.y + self->Pos.y,
                               self->Pos.z, &out->z, true, normal);
    out->z -= rotated.z + in.z;
    if (out->z > self->MaxLimits.z) {
        *level = SUBMERGED;
        out->z = self->MaxLimits.z;
    } else if (out->z < self->MinLimits.z) {
        *level = HIGH_N_DRY;
        out->z = self->MinLimits.z;
    }
}

// 0x692BBC.
void cBuoyancy::FindWaterLevel(const CVector& in, CVector* out,
                               tWaterLevel* level) {
    FindWaterLevelImpl(this, in, out, level, nullptr);
}

// 0x692C78.
void cBuoyancy::FindWaterLevelNorm(const CVector& in, CVector* out,
                                   tWaterLevel* level,
                                   CVector* normal) {
    FindWaterLevelImpl(this, in, out, level, normal);
}

// 0x692D38. Accumulates one sample point into
// VolumeUnderWater / CentreOfBuoyancy and returns the sample
// volume. Quirks: the tWaterLevel parameter is unused; the
// running-average statics keep their values between calls (and
// between objects); a sample whose depth is within
// (1 - fVolMultiplier) of MinLimits.z contributes nothing and
// does not set bBuoyancyCalcValid; boats square the scaled
// depth. fThisVolume/fFraction/fRemainingSlice/
// AverageOfWaterLevel are the original function statics
// (0xCA6740..0xCA6758, TERAMATI via nm).
float cBuoyancy::SimpleSumBuoyancyData(CVector& pos,
                                       tWaterLevel /*level*/) {
    // `used` keeps the original static symbols (the values
    // themselves are rewritten on every contributing call).
    static float fFraction __attribute__((used));
    static float fRemainingSlice __attribute__((used));
    static float fThisVolume __attribute__((used));
    static CVector AverageOfWaterLevel;
    fThisVolume =
        std::fabs(pos.z - MinLimits.z) - (1.0f - fVolMultiplier);
    if (fThisVolume < 0.0f)
        return 0.0f;
    float volume;
    if (bIsBoat) {
        volume = fThisVolume * fVolMultiplier;
        volume *= volume;
        fThisVolume = volume;
    } else {
        volume = fThisVolume;
    }
    VolumeUnderWater += volume;
    AverageOfWaterLevel = CVector(
        pos.x * xsc, pos.y * ysc,
        zsc * ((pos.z + MinLimits.z) * 0.5f));
    if (bUpsideDown) {
        AverageOfWaterLevel.x = -AverageOfWaterLevel.x;
        AverageOfWaterLevel.y = -AverageOfWaterLevel.y;
        AverageOfWaterLevel.z = -AverageOfWaterLevel.z;
    }
    fFraction = 1.0f / count;
    fRemainingSlice = 1.0f - fFraction;
    count += 1.0f;
    CentreOfBuoyancy.x =
        fRemainingSlice * CentreOfBuoyancy.x +
        fFraction * AverageOfWaterLevel.x * volume;
    CentreOfBuoyancy.y =
        fRemainingSlice * CentreOfBuoyancy.y +
        fFraction * AverageOfWaterLevel.y * volume;
    CentreOfBuoyancy.z =
        fRemainingSlice * CentreOfBuoyancy.z +
        fFraction * AverageOfWaterLevel.z * volume;
    bBuoyancyCalcValid = true;
    return volume;
}

// 0x6922AC. Splash particles along the local segment a..b;
// dir is only used for peds (for everything else the direction
// is recomputed from the world point). `this` is unused.
// Quirks: speed <= 0.05 returns before even the audio splash;
// the move speed is clamped to magnitude 0.1 for the particle
// velocity but only its z component survives (x/y are
// multiplied by 0 in the original, TERAMATI 0x69242C); the
// ped wake uses m_fxSysWake and is skipped entirely while a
// swim task exists; ReportWaterSplash always runs last with
// volume -100.
void cBuoyancy::AddSplashParticles(CPhysical* physical, CVector a,
                                   CVector b, CVector dir,
                                   uint8 halveSizeLife) {
    CVector moveSpeed = physical->m_vecMoveSpeed;
    float speed = std::sqrt(moveSpeed.y * moveSpeed.y +
                            moveSpeed.x * moveSpeed.x +
                            moveSpeed.z * moveSpeed.z);
    if (speed > 0.1f) {
        const float scale = 1.0f / speed;
        moveSpeed.x = moveSpeed.x * scale * 0.1f;
        moveSpeed.y = moveSpeed.y * scale * 0.1f;
        moveSpeed.z = moveSpeed.z * scale * 0.1f;
        speed = 0.1f;
    } else if (speed <= 0.05f) {
        return;
    }
    const CVector diff(b.x - a.x, b.y - a.y, b.z - a.z);
    const float length = std::sqrt(diff.y * diff.y +
                                   diff.x * diff.x +
                                   diff.z * diff.z);
    alignas(4) char mult[0x1C];  // FxPrtMult_c, Fx/Fx.h layout
    FxPrtMultCtor(mult, 1.0f, 1.0f, 1.0f, 0.1f, 0.5f, 1.0f, 0.2f);
    if (halveSizeLife) {
        At<float>(mult, 0x10) *= 0.5f;  // m_size
        At<float>(mult, 0x18) *= 0.5f;  // m_life
    }
    int32 particleCount = static_cast<int32>(length + length);
    particleCount = particleCount > 1 ? particleCount + 1 : 1;
    for (int32 i = 0; i < particleCount; ++i) {
        const float t = static_cast<float>(i) /
                        static_cast<float>(particleCount);
        const CVector local(diff.x * t + a.x, diff.y * t + a.y,
                            diff.z * t + a.z);
        // Dereferences m_pMat unchecked, as in the original.
        CVector point = *physical->m_pMat * local;
        CVector direction = dir;
        if (physical->m_info.nType != 3) {
            const CVector& pos = PosRef(physical);
            direction = CVector(point.x - pos.x, point.y - pos.y,
                                point.z - pos.z);
        }
        direction.z = 0.0f;
        direction.Normalise();
        CVector velocity(speed * direction.x * 60.0f,
                         speed * direction.y * 60.0f,
                         moveSpeed.z * 120.0f -
                             speed * direction.z * 60.0f);
        const float jitter =
            static_cast<float>(std::rand()) * 4.6566129e-10f *
                0.5f +
            0.0f;
        point.x += direction.x * jitter;
        point.y += direction.y * jitter;
        point.z += direction.z * jitter;
        FxAddParticle(At<void*>(g_fxStorage, 0x70), &point,
                      &velocity, 0.0f, mult, -1.0f, 1.2f, 0.6f,
                      0);
    }
    if (physical->m_info.nType == 3) {
        // Dereferences m_pMat unchecked, as in the original.
        const float angle = CGeneral::LimitAngle(
            CGeneral::GetAngleBetweenPoints(physical->m_pMat->xy,
                                            physical->m_pMat->yy,
                                            0.0f, 0.0f));
        alignas(4) char wakeMult[0x1C];
        FxPrtMultCtor(wakeMult, 1.0f, 1.0f, 1.0f, 0.2f, 0.4f,
                      0.0f, 0.5f);
        CVector wakeVel(0.0f, 0.0f, 0.0f);
        const CVector& pos = PosRef(physical);
        CVector wakePos;
        if (physical->m_pMat) {
            wakePos = CVector(pos.x + physical->m_pMat->xy * 0.4f,
                              pos.y + physical->m_pMat->yy * 0.4f,
                              pos.z + physical->m_pMat->zy * 0.4f);
        } else {
            // Unreachable after the m_pMat dereference above;
            // kept because the original branches on it here.
            const float heading = physical->m_transform.m_heading;
            wakePos = CVector(pos.x - std::sin(heading) * 0.4f,
                              pos.y + std::cos(heading) * 0.4f,
                              pos.z);
        }
        if (!GetTaskSwim(At<void*>(physical, 0x538))) {
            void* playerData = At<void*>(physical, 0x540);
            if (playerData)
                wakePos.z = At<float>(playerData, 0xAC);
            else
                wakePos.z += 0.5f;
            FxAddParticle(At<void*>(g_fxStorage, 0x68), &wakePos,
                          &wakeVel, 0.0f, wakeMult, angle + 180.0f,
                          1.2f, 0.6f, 0);
            PedAudioAddEvent(
                static_cast<char*>(static_cast<void*>(physical)) +
                    0x198,
                76, 0.0f, 1.0f, nullptr, 0, 0, 0);
        }
    }
    ReportWaterSplash(AudioEngineStorage, physical, -100.0f, 0);
}

// 0x692734. 3x3 sample grid over MinLimits..MaxLimits in x/y.
// Quirks: dry samples are stored as (0, 0, MinLimits.z), not
// at their grid position, which feeds the edge-splash checks
// below; fVolMultiplier is reset to 1 for every sample; the
// edge splashes only fire when both endpoints' depths lie in
// the open interval (midZ, MaxLimits.z).
void cBuoyancy::SimpleCalcBuoyancy(CPhysical* physical) {
    CVector points[3][3];
    float gridX = MinLimits.x;
    for (int32 i = 0; i < 3; ++i) {
        float gridY = MinLimits.y;
        for (int32 j = 0; j < 3; ++j) {
            // The original inlines FindWaterLevel(ShipPos, ...)
            // here, with x/y as running sums (TERAMATI).
            CVector point(gridX, gridY, 0.0f);
            tWaterLevel level;
            FindWaterLevel(ShipPos, &point, &level);
            fVolMultiplier = 1.0f;
            if (level == HIGH_N_DRY) {
                points[i][j] = CVector(0.0f, 0.0f, MinLimits.z);
            } else {
                SimpleSumBuoyancyData(point, level);
                points[i][j] = point;
            }
            gridY += ystep;
        }
        gridX += xstep;
    }
    VolumeUnderWater /= (MaxLimits.z - MinLimits.z) * 9.0f;
    const float midZ =
        MinLimits.z + (MaxLimits.z - MinLimits.z) * 0.5f;
    struct Edge {
        int32 ai, aj, bi, bj;
        CVector dir;
    };
    const Edge edges[8] = {
        {0, 0, 1, 0, CVector(0.0f, -1.0f, 0.0f)},
        {0, 2, 1, 2, CVector(0.0f, 1.0f, 0.0f)},
        {1, 0, 2, 0, CVector(0.0f, -1.0f, 0.0f)},
        {1, 2, 2, 2, CVector(0.0f, 1.0f, 0.0f)},
        {0, 0, 0, 1, CVector(-1.0f, 0.0f, 0.0f)},
        {2, 0, 2, 1, CVector(1.0f, 0.0f, 0.0f)},
        {0, 1, 0, 2, CVector(-1.0f, 0.0f, 0.0f)},
        {2, 1, 2, 2, CVector(1.0f, 0.0f, 0.0f)},
    };
    for (const Edge& edge : edges) {
        const CVector& a = points[edge.ai][edge.aj];
        const CVector& b = points[edge.bi][edge.bj];
        if (a.z > midZ && a.z < MaxLimits.z && b.z > midZ &&
            b.z < MaxLimits.z)
            AddSplashParticles(physical, a, b, edge.dir, 0);
    }
}

// 0x691C98. Quirks: returns false outright when there is no
// water at the physical's position (bIsBoat is not ORed in on
// that path); mat is copied from *physical->m_pMat unchecked
// (crashes without a matrix); peds (type 3) take the analytic
// volume path with a discarded GetColModel() call and splash
// only while the volume ratio is in the open interval (0, 1);
// the return value is bBuoyancyCalcValid OR bIsBoat, so a boat
// reports true even when the calculation was invalid. The
// CalcBuoyancyForce body is inlined at the end in the
// original; calling it here is the same computation.
bool cBuoyancy::ProcessBuoyancy(CPhysical* physical,
                                float buoyancyConstant,
                                CVector* pos, CVector* force) {
    const CVector& physicalPos = PosRef(physical);
    if (!CWaterLevel::GetWaterLevel(
            physicalPos.x, physicalPos.y, physicalPos.z,
            &fWaterLevel,
            physical->m_nPhysicalFlags.bForceFullWaterCheck,
            nullptr))
        return false;
    mat = *physical->m_pMat;
    PreCalcSetup(physical, buoyancyConstant);
    if (physical->m_info.nType == 3) {
        physical->GetColModel();  // result discarded (TERAMATI)
        bBuoyancyCalcValid = true;
        float ratio =
            (fWaterLevel - PosRef(physical).z + 1.0f) / 1.9f;
        VolumeUnderWater = ratio;
        if (ratio > 1.0f) {
            VolumeUnderWater = 1.0f;
            ratio = 1.0f;
        } else if (ratio < 0.0f) {
            ratio = 0.0f;
            VolumeUnderWater = 0.0f;
            bBuoyancyCalcValid = false;
        }
        CentreOfBuoyancy = CVector(0.0f, 0.0f, 0.0f);
        if (ratio > 0.0f && ratio < 1.0f) {
            const float depth = fWaterLevel - PosRef(physical).z;
            CVector up;
            if (physical->m_pMat) {
                up = CVector(-physical->m_pMat->xy,
                             -physical->m_pMat->yy,
                             -physical->m_pMat->zy);
            } else {
                // Unreachable after the mat copy above; kept
                // because the original branches on it here.
                const float heading =
                    physical->m_transform.m_heading;
                up = CVector(-std::sin(heading),
                             -std::cos(heading), 0.0f);
            }
            AddSplashParticles(physical, CVector(0.0f, 0.0f, depth),
                               CVector(0.0f, 0.0f, depth), up, 1);
        }
    } else {
        SimpleCalcBuoyancy(physical);
    }
    bool valid = false;
    if (bBuoyancyCalcValid)
        valid = CalcBuoyancyForce(physical, pos, force);
    return valid || bIsBoat;
}

// 0x692EA0. Boat variant: per-sample turn force instead of one
// aggregated force. Quirks: force->x/y are never written (only
// force->z accumulates); the damping factor uses
// pHandling->fSuspensionDamping, not BOAT_BUOYANCY_DAMPING;
// the distribution table is indexed [j * 3 + i] (x fastest);
// models 461/493/595 use the Speed table, 472/473 Dinghy, 484
// Sail, everything else the default table (the Cat table is
// never selected here); returns bIsBoat if set, else
// bBuoyancyCalcValid. noTurnForce suppresses ApplyTurnForce
// but the force->z accumulation still runs.
bool cBuoyancy::ProcessBuoyancyBoat(CVehicle* vehicle,
                                    float buoyancyConstant,
                                    CVector* pos, CVector* force,
                                    bool noTurnForce) {
    CPhysical* physical = vehicle;
    const CVector& physicalPos = PosRef(physical);
    if (!CWaterLevel::GetWaterLevel(
            physicalPos.x, physicalPos.y, physicalPos.z,
            &fWaterLevel,
            physical->m_nPhysicalFlags.bForceFullWaterCheck,
            nullptr))
        return false;
    mat = *physical->m_pMat;
    PreCalcSetup(physical, buoyancyConstant);
    const float invVolume =
        1.0f / ((MaxLimits.z - MinLimits.z) * 9.0f);
    const float* distribution;
    switch (physical->m_nModelIndex) {
    case 461:
    case 493:
    case 595:
        distribution = fBoatVolumeDistributionSpeed;
        break;
    case 472:
    case 473:
        distribution = fBoatVolumeDistributionDinghy;
        break;
    case 484:
        distribution = fBoatVolumeDistributionSail;
        break;
    default:
        distribution = fBoatVolumeDistribution;
        break;
    }
    float gridX = MinLimits.x;
    for (int32 i = 0; i < 3; ++i) {
        float gridY = MinLimits.y;
        for (int32 j = 0; j < 3; ++j) {
            CVector point(gridX, gridY, 0.0f);
            CVector normal(0.0f, 0.0f, 1.0f);
            tWaterLevel level;
            FindWaterLevelNorm(ShipPos, &point, &level, &normal);
            normal = CVector((normal.x + 0.0f) * (1.0f / 3.0f),
                             (normal.y + 0.0f) * (1.0f / 3.0f),
                             (normal.z + 2.0f) * (1.0f / 3.0f));
            fVolMultiplier = distribution[j * 3 + i];
            if (level != HIGH_N_DRY) {
                const float volume =
                    SimpleSumBuoyancyData(point, level);
                const float scalar = invVolume * volume *
                                     BuoyancyConstant *
                                     CTimer::ms_fTimeStep;
                const CVector local(gridX, gridY, 0.0f);
                // Dereferences m_pMat unchecked, as in the
                // original.
                const CVector world =
                    Multiply3x3(*physical->m_pMat, local);
                const CVector speed = physical->GetSpeed(world);
                const float dot = speed.x * normal.x +
                                  speed.y * normal.y +
                                  speed.z * normal.z;
                const float damping =
                    At<float>(At<void*>(physical, 0x4A8), 0xB0);
                float factor = 1.0f - damping * dot;
                if (factor < 0.0f)
                    factor = 0.0f;
                const float sampleForce = scalar * factor;
                force->z += sampleForce;
                if (!noTurnForce) {
                    const CVector pointWorld =
                        Multiply3x3(mat, point);
                    physical->ApplyTurnForce(
                        CVector(sampleForce * normal.x,
                                sampleForce * normal.y,
                                sampleForce * normal.z),
                        pointWorld);
                }
            }
            gridY += ystep;
        }
        gridX += xstep;
    }
    VolumeUnderWater *= invVolume;
    *pos = Multiply3x3(mat, CentreOfBuoyancy);
    return bIsBoat ? true : bBuoyancyCalcValid;
}
