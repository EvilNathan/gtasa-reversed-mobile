#include "FxSystem.h"

#include <cstdlib>
#include <cstring>

#include "../Core/KeyGen.h"    // CKeyGen::GetUppercaseKey (reversed)
#include "../Core/MemoryMgr.h" // CMemoryMgr::Malloc/Free (external)

// FxSystem_c — see FxSystem.h. Reimplemented from the arm64
// disassembly at 0x43EFE4..0x440728 of the locked target.
// Status: reversed, NOT yet verified on device.

// ---- Externals (not reversed yet; asm labels are the original
// mangled names, length prefixes checked against nm) ----
void TestMatrix(RwMatrixTag* matrix)
    asm("_Z10TestMatrixP11RwMatrixTag"); // 0x43D9F8
RwMatrixTag* RwMatrixCreate() asm("_Z14RwMatrixCreatev"); // 0x27F260
int32 RwMatrixDestroy(RwMatrixTag* matrix)
    asm("_Z15RwMatrixDestroyP11RwMatrixTag"); // 0x27F220
RwMatrixTag* RwMatrixUpdate(RwMatrixTag* matrix)
    asm("_Z14RwMatrixUpdateP11RwMatrixTag"); // 0x27E218
RwMatrixTag* RwMatrixMultiply(RwMatrixTag* out,
                              const RwMatrixTag* a,
                              const RwMatrixTag* b)
    asm("_Z16RwMatrixMultiplyP11RwMatrixTagPKS_S2_"); // 0x27E230
float RwV3dLength(const RwV3d* vec)
    asm("_Z11RwV3dLengthPK5RwV3d"); // 0x282104
RwV3d* RwV3dTransformPoints(RwV3d* out, const RwV3d* in,
                            int32 count, const RwMatrixTag* matrix)
    asm("_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag"); // 0x28235C

struct RpClump;
struct RpHAnimHierarchy;
RpHAnimHierarchy* GetAnimHierarchyFromSkinClump(RpClump* clump)
    asm("_Z29GetAnimHierarchyFromSkinClumpP7RpClump"); // 0x6F54CC
int32 RpHAnimIDGetIndex(RpHAnimHierarchy* hierarchy, int32 id)
    asm("_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi"); // 0x255BE8
RwMatrixTag* RpHAnimHierarchyGetMatrixArray(
    RpHAnimHierarchy* hierarchy)
    asm("_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy"); // 0x255B68

// Fx_c / FxManager_c minimal local declarations (parallel work
// owns Fx/Fx.h; do not include it here — ListItem_c would
// collide). Return of GetFxQuality is FxQuality_e in DWARF,
// spelled int32 here (same ABI).
class Fx_c {
public:
    // Padded to the canonical size (Fx/Fx.h VALIDATE_SIZE
    // 0xA8, TERAMATI); extern-only here, defined in
    // Fx.cpp (batch18 stub consistency).
    char m_pad0[0xA8];
    int32 GetFxQuality(); // 0x436160
};
VALIDATE_SIZE(Fx_c, 0xA8);
extern Fx_c g_fx; // 0xA062A8

class FxManager_c {
public:
    FxFrustumInfo_c* GetFrustumInfo();       // 0x43DDD0
    RwMatrixTag* FxRwMatrixCreate();         // 0x43E844
    void FxRwMatrixDestroy(RwMatrixTag* m);  // 0x43E860
};
extern FxManager_c g_fxMan; // 0xA06380

namespace {

// Reset every prim (the loop Play/Stop/Kill/Update share).
inline void ResetPrims(FxSystem_c* system) {
    for (int32 i = 0; i < system->m_bpPtr->m_numFxPrimBPs; i++) {
        system->m_fxPrimPtrs[i]->Reset();
    }
}

// m_loopInterval = min + (rand() % 10000) * 0.0001f * (max - min)
// with the original's fmadd grouping (TERAMATI).
inline float RollLoopInterval(FxSystemBP_c* bp) {
    float t = static_cast<float>(std::rand() % 10000) * 0.0001f;
    return t * (bp->m_loopIntervalMax - bp->m_loopIntervalMin) +
           bp->m_loopIntervalMin;
}

// AddParticle FxQuality gate: r in [0,100); LOW quality drops
// r < 50, MEDIUM drops r <= 24. GetFxQuality is called twice
// on the passing path, as in the original (TERAMATI).
inline bool PassesQualityGate() {
    int32 r = static_cast<int32>(
        static_cast<float>(std::rand() & 0xFFFF) *
        1.52587890625e-05f * 100.0f);
    if (g_fx.GetFxQuality() == 0 && r < 50) {
        return false;
    }
    int32 quality = g_fx.GetFxQuality();
    if (r <= 24 && quality == 1) {
        return false;
    }
    return true;
}

// Copy a bounding sphere into a fresh CMemoryMgr allocation
// (0x14 bytes, m_lastPlaneRejected zeroed before the copy).
inline FxSphere_c* CopySphere(const FxSphere_c* sphere) {
    FxSphere_c* copy = static_cast<FxSphere_c*>(
        CMemoryMgr::Malloc(sizeof(FxSphere_c)));
    copy->m_lastPlaneRejected = 0;
    *copy = *sphere;
    return copy;
}

} // namespace

FxSystem_c::FxSystem_c() {
    // Inlined CAEFireAudioEntity ctor writes (TERAMATI): only
    // ScratchSound.m_pPhysicalEntity and m_pParentEffectSystem
    // are zeroed; m_pFireSound/m_pFireSound2 stay uninitialised.
    // m_offsetMat/m_velAdd are left untouched here, as in the
    // original (anonymous-union members in FxSystem.h; r5
    // ctor_23 proved rev zeroing them was a deviation).
    m_FireAudioEntity.ScratchSound.m_pPhysicalEntity = nullptr;
    m_FireAudioEntity.m_pParentEffectSystem = nullptr;
    m_bpPtr = nullptr;
    m_boundingSphere = nullptr;
    m_mustCreatePrts = 0;
}

FxSystem_c::~FxSystem_c() {
    if (m_boundingSphere) {
        CMemoryMgr::Free(m_boundingSphere);
    }
    m_bpPtr = nullptr;
    if (m_allocatedParentMat) {
        RwMatrixDestroy(m_parentMat);
    }
    // m_FireAudioEntity and the ListItem_c base destruct after
    // this body; the original inlines the fire entity teardown
    // (vtable reset + CAESound::~CAESound) at this point.
}

void FxSystem_c::Play() {
    if (m_playStatus != 2) {
        m_currTime = 0.0f;
        ResetPrims(this);
    }
    m_playStatus = 0;
    m_killStatus = 0;
    m_loopInterval = RollLoopInterval(m_bpPtr);
    m_stopParticleCreation = 0;
    m_prevCulled = 0;
}

void FxSystem_c::Pause() {
    if (m_playStatus == 1) {
        return;
    }
    m_playStatus = (m_playStatus == 2) ? 0 : 2;
}

void FxSystem_c::Stop() {
    m_playStatus = 1;
    m_currTime = 0.0f;
    ResetPrims(this);
}

void FxSystem_c::PlayAndKill() {
    Play();
    if (m_bpPtr->m_playMode == 0) {
        m_killStatus = 1;
    }
}

void FxSystem_c::Kill() {
    Stop();
    m_killStatus = 2;
}

void FxSystem_c::AttachToBone(CEntity* entity, int32 boneId) {
    // CEntity::m_pRwObject at +0x20 (TERAMATI; Entity.h layout).
    RpClump* clump = *reinterpret_cast<RpClump**>(
        reinterpret_cast<uint8*>(entity) + 0x20);
    RpHAnimHierarchy* hierarchy =
        GetAnimHierarchyFromSkinClump(clump);
    int32 index = RpHAnimIDGetIndex(hierarchy, boneId);
    m_parentMat =
        RpHAnimHierarchyGetMatrixArray(hierarchy) + index;
    TestMatrix(m_parentMat);
    m_pEntity = entity;
}

void FxSystem_c::AddParticle(RwV3d* pos, RwV3d* vel, float a,
                             FxPrtMult_c* mult, float b, float c,
                             float d, uint8 e) {
    if (!PassesQualityGate()) {
        return;
    }
    float adj = (c < d) ? (1.0f - d + c) : 1.0f;
    for (int32 i = 0; i < m_bpPtr->m_numFxPrimBPs; i++) {
        FxPrim_c* prim = m_fxPrimPtrs[i];
        if (prim->m_enabled) {
            prim->AddParticle(pos, vel, a, mult, b, adj, e);
        }
    }
}

void FxSystem_c::AddParticle(RwMatrixTag* matrix, RwV3d* vel,
                             float a, FxPrtMult_c* mult, float b,
                             float c, float d, uint8 e) {
    if (!PassesQualityGate()) {
        return;
    }
    float adj = (c < d) ? (1.0f - d + c) : 1.0f;
    for (int32 i = 0; i < m_bpPtr->m_numFxPrimBPs; i++) {
        // No m_enabled check in this overload (quirk, TERAMATI).
        m_fxPrimPtrs[i]->AddParticle(matrix, vel, a, mult, b, adj,
                                     e);
    }
}

void FxSystem_c::EnablePrim(int32 primId, uint8 enable) {
    m_fxPrimPtrs[primId]->Enable(enable);
}

void FxSystem_c::SetMatrix(RwMatrixTag* matrix) {
    TestMatrix(matrix);
    if (m_allocatedParentMat) {
        *m_parentMat = *matrix;
    } else {
        m_parentMat = matrix;
    }
}

void FxSystem_c::SetOffsetPos(RwV3d* pos) {
    m_offsetMat.pos = *pos;
    RwMatrixUpdate(&m_offsetMat);
}

void FxSystem_c::AddOffsetPos(RwV3d* pos) {
    m_offsetMat.pos.x += pos->x;
    m_offsetMat.pos.y += pos->y;
    m_offsetMat.pos.z += pos->z;
    RwMatrixUpdate(&m_offsetMat);
}

void FxSystem_c::SetConstTime(uint8 useConstTime, float time) {
    m_useConstTime = useConstTime;
    // fcvtzs with 8 fraction bits: trunc(time * 256).
    m_constTime_ui16 =
        static_cast<uint16>(static_cast<int32>(time * 256.0f));
}

void FxSystem_c::SetRateMult(float rateMult) {
    m_rateMult_ui16 =
        static_cast<uint16>(static_cast<int32>(rateMult * 1000.0f));
}

void FxSystem_c::SetTimeMult(float timeMult) {
    m_timeMult_ui16 =
        static_cast<uint16>(static_cast<int32>(timeMult * 1000.0f));
}

void FxSystem_c::SetVelAdd(RwV3d* velAdd) {
    m_velAdd = *velAdd;
}

uint8 FxSystem_c::Init(FxSystemBP_c* bp, RwMatrixTag* offsetMat,
                       RwMatrixTag* parentMat) {
    m_bpPtr = bp;
    m_offsetMat = *offsetMat;
    m_parentMat = parentMat;
    TestMatrix(parentMat);
    m_playStatus = 1;
    m_killStatus = 0;
    m_rateMult_ui16 = 1000;
    m_timeMult_ui16 = 1000;
    m_pEntity = nullptr;
    m_currTime = 0.0f;
    m_useConstTime = 0;
    m_allocatedParentMat = 0;
    m_createLocal = 0;
    m_useZTest = 1;
    m_constTime_ui16 = 0;
    m_velAdd = RwV3d{0.0f, 0.0f, 0.0f};
    m_boundingSphere = nullptr; // leaks any previous sphere
    if (bp->m_boundingSphere) {
        m_boundingSphere = CopySphere(bp->m_boundingSphere);
    }
    m_fxPrimPtrs = new FxPrim_c*[bp->m_numFxPrimBPs];
    for (int32 i = 0; i < bp->m_numFxPrimBPs; i++) {
        FxPrimBP_c* primBP = bp->m_fxPrimBPPtrs[i];
        m_fxPrimPtrs[i] = primBP->CreateInstance();
        m_fxPrimPtrs[i]->Init(primBP, this);
    }
    m_FireAudioEntity.Initialise(this);
    TestMatrix(&m_offsetMat);
    return 1;
}

void FxSystem_c::Exit() {
    for (int32 i = 0; i < m_bpPtr->m_numFxPrimBPs; i++) {
        delete m_fxPrimPtrs[i]; // deleting dtor, null-safe
    }
    delete[] m_fxPrimPtrs; // pointer not nulled (quirk)
    m_FireAudioEntity.Terminate();
}

uint8 FxSystem_c::IsVisible() {
    FxSphere_c sphere;
    sphere.m_lastPlaneRejected = 0;
    if (GetBoundingSphereWld(&sphere) &&
        !g_fxMan.GetFrustumInfo()->IsCollision(&sphere)) {
        return 0;
    }
    return 1;
}

uint8 FxSystem_c::GetBoundingSphereWld(FxSphere_c* sphere) {
    if (!m_boundingSphere) {
        return 0;
    }
    RwMatrixTag* matrix = g_fxMan.FxRwMatrixCreate();
    GetCompositeMatrix(matrix);
    RwV3dTransformPoints(&sphere->m_center,
                         &m_boundingSphere->m_center, 1, matrix);
    sphere->m_radius = m_boundingSphere->m_radius;
    g_fxMan.FxRwMatrixDestroy(matrix);
    return 1;
}

uint8 FxSystem_c::Update(RwCamera* camera, float deltaTime) {
    if (m_killStatus == 3) {
        return 1;
    }
    if (m_killStatus == 2) {
        m_killStatus = 3;
        return 0;
    }

    RwMatrixTag* matrix = g_fxMan.FxRwMatrixCreate();
    GetCompositeMatrix(matrix);
    float prevDistToCam = m_distToCam;
    // RwCamera::frame at +0x08, frame matrix position at +0x50
    // (TERAMATI offsets; field names INFERENSI).
    uint8* frame = *reinterpret_cast<uint8**>(
        reinterpret_cast<uint8*>(camera) + 0x8);
    // The matrix is returned to the pool BEFORE its position is
    // read below and for DoFxAudio (quirk, TERAMATI).
    g_fxMan.FxRwMatrixDestroy(matrix);
    RwV3d diff;
    diff.x = *reinterpret_cast<float*>(frame + 0x50) - matrix->pos.x;
    diff.y = *reinterpret_cast<float*>(frame + 0x54) - matrix->pos.y;
    diff.z = *reinterpret_cast<float*>(frame + 0x58) - matrix->pos.z;
    m_distToCam = RwV3dLength(&diff);

    float cullDist = static_cast<float>(m_bpPtr->m_cullDist_ui16) *
                     0.00390625f;
    uint8 culled = 0;
    if (m_bpPtr->m_playMode != 0) {
        if (m_distToCam >= cullDist) {
            culled = 1;
        } else {
            FxSphere_c sphere;
            sphere.m_lastPlaneRejected = 0;
            if (GetBoundingSphereWld(&sphere) &&
                !g_fxMan.GetFrustumInfo()->IsCollision(&sphere)) {
                culled = 1;
            }
        }
    }

    if (!culled && m_playStatus == 0) {
        float dt = deltaTime *
                   (static_cast<float>(m_timeMult_ui16) / 1000.0f);
        if (m_useConstTime) {
            m_currTime = static_cast<float>(m_constTime_ui16) *
                         0.00390625f;
        } else {
            m_currTime += dt;
        }
        if (m_bpPtr->m_playMode == 2 &&
            m_bpPtr->m_loopIntervalMin > 0.0f) {
            if (m_currTime > m_bpPtr->m_length) {
                m_stopParticleCreation = 1;
            }
            if (m_currTime >
                m_bpPtr->m_length + m_loopInterval) {
                m_currTime -= m_bpPtr->m_length + m_loopInterval;
                m_loopInterval = RollLoopInterval(m_bpPtr);
                m_stopParticleCreation = 0;
            }
        } else if (m_currTime > m_bpPtr->m_length) {
            switch (m_bpPtr->m_playMode) {
            case 0: {
                int8 killStatus = m_killStatus;
                Stop();
                if (killStatus == 1) {
                    m_killStatus = 2;
                }
                break;
            }
            case 1:
                m_currTime = m_bpPtr->m_length;
                break;
            case 2:
                m_currTime -= m_bpPtr->m_length;
                break;
            case 3:
                Stop();
                break;
            default:
                break;
            }
        }
        float primDt = m_prevCulled ? dt + 0.25f : dt;
        for (int32 i = 0; i < m_bpPtr->m_numFxPrimBPs; i++) {
            m_fxPrimPtrs[i]->Update(m_currTime, primDt);
        }
    } else {
        // Culled, or not playing: a stopped playMode-3 system
        // that just crossed into cull range starts playing.
        if (m_playStatus == 1 && prevDistToCam >= cullDist &&
            m_distToCam < cullDist && m_bpPtr->m_playMode == 3) {
            Play();
        }
    }

    m_prevCulled = culled;
    if (m_playStatus == 0) {
        DoFxAudio(CVector(matrix->pos.x, matrix->pos.y,
                          matrix->pos.z));
    }
    return 0;
}

void FxSystem_c::GetCompositeMatrix(RwMatrixTag* matrix) {
    TestMatrix(&m_offsetMat);
    if (m_parentMat) {
        TestMatrix(m_parentMat);
        RwMatrixMultiply(matrix, &m_offsetMat, m_parentMat);
    } else {
        *matrix = m_offsetMat;
    }
    TestMatrix(matrix);
}

void FxSystem_c::DoFxAudio(CVector position) {
    // All hashes recomputed every call, in this order
    // (TERAMATI); m_hashName is re-read before each compare.
    uint32 fire = CKeyGen::GetUppercaseKey("fire");
    uint32 fireMed = CKeyGen::GetUppercaseKey("fire_med");
    uint32 fireLarge = CKeyGen::GetUppercaseKey("fire_large");
    uint32 fireCar = CKeyGen::GetUppercaseKey("fire_car");
    uint32 fireBike = CKeyGen::GetUppercaseKey("fire_bike");
    uint32 flame = CKeyGen::GetUppercaseKey("Flame");
    uint32 molotovFlame =
        CKeyGen::GetUppercaseKey("molotov_flame");
    uint32 waterHydrant =
        CKeyGen::GetUppercaseKey("water_hydrant");
    uint32 waterFountain =
        CKeyGen::GetUppercaseKey("water_fountain");
    uint32 waterFntTme =
        CKeyGen::GetUppercaseKey("water_fnt_tme");
    uint32 smokeFlare = CKeyGen::GetUppercaseKey("smoke_flare");
    uint32 teargas = CKeyGen::GetUppercaseKey("teargas");
    uint32 heliDust = CKeyGen::GetUppercaseKey("heli_dust");

    if (m_bpPtr->m_hashName == fire) {
        m_FireAudioEntity.AddAudioEvent(0x82, position);
    }
    if (m_bpPtr->m_hashName == fireMed) {
        m_FireAudioEntity.AddAudioEvent(0x83, position);
    }
    if (m_bpPtr->m_hashName == fireLarge) {
        m_FireAudioEntity.AddAudioEvent(0x84, position);
    }
    if (m_bpPtr->m_hashName == fireCar) {
        m_FireAudioEntity.AddAudioEvent(0x85, position);
    }
    if (m_bpPtr->m_hashName == fireBike) {
        m_FireAudioEntity.AddAudioEvent(0x86, position);
    }
    if (m_bpPtr->m_hashName == flame) {
        m_FireAudioEntity.AddAudioEvent(0x87, position);
    }
    if (m_bpPtr->m_hashName == molotovFlame) {
        m_FireAudioEntity.AddAudioEvent(0x88, position);
    }
    if (m_bpPtr->m_hashName == waterHydrant) {
        m_FireAudioEntity.AddAudioEvent(0x89, position);
    }
    if (m_bpPtr->m_hashName == waterFountain) {
        m_FireAudioEntity.AddAudioEvent(0x89, position);
    }
    if (m_bpPtr->m_hashName == waterFntTme) {
        m_FireAudioEntity.AddAudioEvent(0x89, position);
    }
    if (m_bpPtr->m_hashName == smokeFlare) {
        m_FireAudioEntity.AddAudioEvent(0x8A, position);
    }
    if (m_bpPtr->m_hashName == teargas) {
        m_FireAudioEntity.AddAudioEvent(0x8B, position);
    }
    if (m_bpPtr->m_hashName == heliDust) {
        m_FireAudioEntity.AddAudioEvent(0x8C, position);
    }
}

void FxSystem_c::CopyParentMatrix() {
    RwMatrixTag* parentMat = m_parentMat;
    m_parentMat = RwMatrixCreate();
    *m_parentMat = *parentMat;
    m_allocatedParentMat = 1;
}

int32 FxSystem_c::GetPlayStatus() {
    return m_playStatus;
}

void FxSystem_c::SetLocalParticles(uint8 createLocal) {
    m_createLocal = createLocal;
}

int32 FxSystem_c::ForAllParticles(
    void (*callback)(Particle_c*, int32, void**), void* data) {
    int32 count = 0;
    for (int32 i = 0; i < m_bpPtr->m_numFxPrimBPs; i++) {
        FxPrimBP_c* primBP = m_bpPtr->m_fxPrimBPPtrs[i];
        Particle_c* particle = static_cast<Particle_c*>(
            primBP->m_particleList.m_head);
        while (particle) {
            // m_type is re-read per particle; the callback only
            // fires when it is 0, so its int argument is always
            // 0 (quirk, TERAMATI). Owning system at +0x30.
            if (primBP->m_type == 0 &&
                *reinterpret_cast<FxSystem_c**>(
                    reinterpret_cast<uint8*>(particle) + 0x30) ==
                    this) {
                callback(particle, primBP->m_type, &data);
                count++;
            }
            particle = static_cast<Particle_c*>(particle->m_next);
        }
    }
    return count;
}

void FxSystem_c::UpdateBoundingBoxCB(Particle_c* particle,
                                     int32 type, void** data) {
    if (type != 0) {
        return;
    }
    FxBox_c* box = static_cast<FxBox_c*>(*data);
    // Particle position at +0x18 (TERAMATI offset).
    const RwV3d* pos = reinterpret_cast<const RwV3d*>(
        reinterpret_cast<const uint8*>(particle) + 0x18);
    if (pos->x < box->minX) {
        box->minX = pos->x;
    }
    if (pos->x > box->maxX) {
        box->maxX = pos->x;
    }
    if (pos->y < box->minY) {
        box->minY = pos->y;
    }
    if (pos->y > box->maxY) {
        box->maxY = pos->y;
    }
    if (pos->z < box->minZ) {
        box->minZ = pos->z;
    }
    if (pos->z > box->maxZ) {
        box->maxZ = pos->z;
    }
}

void FxSystem_c::GetBoundingBox(FxBox_c* box) {
    box->minX = 999999.0f;
    box->maxX = -999999.0f;
    box->minY = 999999.0f;
    box->maxY = -999999.0f;
    box->minZ = 999999.0f;
    box->maxZ = -999999.0f;
    if (ForAllParticles(&FxSystem_c::UpdateBoundingBoxCB, box) ==
        0) {
        RwMatrixTag* matrix = g_fxMan.FxRwMatrixCreate();
        GetCompositeMatrix(matrix);
        box->minX = box->maxX = matrix->pos.x;
        box->minY = box->maxY = matrix->pos.y;
        box->minZ = box->maxZ = matrix->pos.z;
        g_fxMan.FxRwMatrixDestroy(matrix);
    }
}

uint8 FxSystem_c::GetBoundingSphereLcl(FxSphere_c* sphere) {
    if (!m_boundingSphere) {
        return 0;
    }
    *sphere = *m_boundingSphere;
    return 1;
}

void FxSystem_c::SetBoundingSphere(FxSphere_c* sphere) {
    if (sphere) {
        if (!m_boundingSphere) {
            m_boundingSphere = CopySphere(sphere);
        } else {
            *m_boundingSphere = *sphere;
        }
    } else if (m_boundingSphere) {
        CMemoryMgr::Free(m_boundingSphere);
        m_boundingSphere = nullptr;
    }
}

void FxSystem_c::ResetBoundingSphere() {
    SetBoundingSphere(m_bpPtr->m_boundingSphere);
}

void FxSystem_c::SetZTestEnable(uint8 enable) {
    m_useZTest = enable;
}

void FxSystem_c::SetMustCreatePrts(uint8 mustCreate) {
    m_mustCreatePrts = mustCreate;
}
