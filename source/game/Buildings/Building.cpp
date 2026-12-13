#include "Building.h"

#include "../Collision/ColPrimitives.h" // CColPoint
#include "../Core/KeyGen.h"             // CKeyGen
#include "../Core/Timer.h"              // CTimer::ms_fTimeStep
#include "../ModelInfo/BaseModelInfo.h" // CBaseModelInfo fields


// ModelInfo/ModelInfo.h currently does not compile together
// with Maths/Matrix.h (duplicate RwMatrixDestroy declaration
// in VehicleModelInfo.h, other worker's file), so only the
// one static is declared here; dedupe when that lands.
class CModelInfo {
public:
    static CBaseModelInfo* ms_modelInfoPtrs[20000]; // 0xB666E0
};

// Bodies for the four classes in Building.h; see there for the
// symbol map. External dependencies not yet reversed are
// declared minimally below with their original mangled
// names/addresses (TERAMATI via PLT/GOT) for dedupe when their
// classes land. Asm labels are used where the class name
// already has a placeholder declaration elsewhere in the repo
// (CPed/CWorld in Collision/Collision.h, CPools in
// Collision/ColModel.h).

// CPool<CBuilding> layout TERAMATI from operator new/delete:
// objects, per-slot flag bytes (bit 7 = free, low 7 bits =
// generation), size, next-free hint.
struct BuildingPool {
    CBuilding* m_objects; // 0x00
    int8* m_flags;        // 0x08
    int32 m_size;         // 0x10
    int32 m_next;         // 0x14
};

namespace {

char* At(void* base, std::ptrdiff_t offset) {
    return static_cast<char*>(base) + offset;
}
template <typename T>
T& AtRef(void* base, std::ptrdiff_t offset) {
    return *reinterpret_cast<T*>(At(base, offset));
}

} // namespace

extern BuildingPool* ms_pBuildingPool
    asm("_ZN6CPools16ms_pBuildingPoolE"); // 0xBC3BC8

class CStreaming {
public:
    static void RemoveModel(int32 modelIndex); // 0x391FF0
};

// --- CBuilding -------------------------------------------------

CBuilding::CBuilding() {
    SetType(1); // building
    m_nFlags.bUsesCollision = true;
}

CBuilding::~CBuilding() = default;

// CPool::New inlined (0x33AB00): scan from m_next+1, wrap once,
// give up (nullptr) after a full wrap. The size argument is
// ignored, as in the original.
void* CBuilding::operator new(std::size_t) noexcept {
    BuildingPool* pool = ms_pBuildingPool;
    bool wrapped = false;
    for (;;) {
        int32 index = pool->m_next + 1;
        pool->m_next = index;
        if (index == pool->m_size) {
            pool->m_next = 0;
            if (wrapped)
                return nullptr;
            index = 0;
            wrapped = true;
        }
        if (pool->m_flags[index] < 0) { // free slot
            pool->m_flags[index] &= 0x7F;
            int8& flag = pool->m_flags[pool->m_next];
            flag = static_cast<int8>((flag & 0x80) |
                                     ((flag + 1) & 0x7F));
            return &pool->m_objects[pool->m_next];
        }
    }
}

// CPool::Delete inlined (0x33AB84): mark free, pull the
// next-free hint back. No bounds/null check, as in the
// original.
void CBuilding::operator delete(void* ptr) {
    BuildingPool* pool = ms_pBuildingPool;
    const int32 index = static_cast<int32>(
        (static_cast<char*>(ptr) -
         reinterpret_cast<char*>(pool->m_objects)) /
        sizeof(CBuilding));
    pool->m_flags[index] |= static_cast<int8>(0x80);
    if (pool->m_next > index)
        pool->m_next = index;
}

void CBuilding::ReplaceWithNewModel(int32 modelIndex) {
    DeleteRwObject();
    if (CModelInfo::ms_modelInfoPtrs[m_nModelIndex]->m_numRefs ==
        0)
        CStreaming::RemoveModel(m_nModelIndex);
    m_nModelIndex = static_cast<int16>(modelIndex);
}

// --- CAnimatedBuilding -----------------------------------------

CAnimatedBuilding::~CAnimatedBuilding() = default;

void CAnimatedBuilding::ProcessControl() {}

void CAnimatedBuilding::ProcessCollision() {
    m_nFlags.bIsInSafePosition = true;
}

void CAnimatedBuilding::PreRender() {
    if (m_pRwObject) {
        CEntity::PreRender();
        UpdateRwFrame();
        UpdateRpHAnim();
    }
}

// --- CDummyObject ----------------------------------------------

class CPedGenerator;
class CScriptsForBrains {
public:
    void CheckIfNewEntityNeedsScript(
        CEntity* entity, int8 createdBy,
        CPedGenerator* generator); // 0x3F9378
};
class CTheScripts {
public:
    static CScriptsForBrains ScriptsForBrains; // 0x9F613C
};
class CIplStore {
public:
    static void IncludeEntity(int32 iplIndex,
                              CEntity* entity); // 0x33C034
};
// CIplStore::ms_pPool (0x8BE3A8): pool whose first member is
// the IplDef array, element size 0x34, byte +0x2F tested in
// UpdateFromObject (field name BELUM TERBUKTI).
struct IplPool {
    char* m_objects;
};
extern IplPool* ms_pIplPool asm("_ZN9CIplStore8ms_pPoolE");

CDummyObject::CDummyObject() = default;

CDummyObject::CDummyObject(CObject* object) {
    SetModelIndexNoCreate(
        static_cast<uint32>(object->m_nModelIndex));
    if (object->m_pRwObject)
        AttachToRwObject(object->m_pRwObject, true);
    object->DetachFromRwObject();
    m_iplIndex = object->m_iplIndex;
    m_areaCode = object->m_areaCode;
    CIplStore::IncludeEntity(m_iplIndex, this);
}

CDummyObject::~CDummyObject() = default;

CObject* CDummyObject::CreateObject() {
    m_nFlags.bImBeingRendered = true;
    CObject* object = CObject::Create(this);
    m_nFlags.bImBeingRendered = false;
    if (object) {
        CTheScripts::ScriptsForBrains.CheckIfNewEntityNeedsScript(
            object, 1, nullptr);
        m_nFlags.bUsesCollision = false;
        m_nFlags.bIsVisible = false;
        object->m_pLod = m_pLod;
        m_pLod = nullptr;
    }
    return object;
}

void CDummyObject::UpdateFromObject(CObject* object) {
    m_nFlags.bUsesCollision = true;
    m_nFlags.bIsVisible = true;
    object->m_nFlags.bImBeingRendered = true;
    // No null check on the RwObject, as in the original.
    AttachToRwObject(object->m_pRwObject, false);
    object->m_nFlags.bImBeingRendered = false;
    if (m_pRwObject) {
        RwFrame* frame = AtRef<RwFrame*>(m_pRwObject, 0x8);
        if (m_pMat)
            m_pMat->UpdateRwMatrix(&frame->modelling);
        else
            m_transform.UpdateRwMatrix(&frame->modelling);
    }
    object->DetachFromRwObject();
    if (object->m_iplIndex &&
        ms_pIplPool->m_objects[object->m_iplIndex * 0x34 + 0x2F]) {
        m_nFlags.bRenderDamaged = object->m_nFlags.bRenderDamaged;
        m_nFlags.bIsVisible = object->m_nFlags.bIsVisible;
        m_nFlags.bUsesCollision = object->m_nFlags.bUsesCollision;
    }
    m_pLod = object->m_pLod;
    object->m_pLod = nullptr;
}

// --- CCutsceneObject -------------------------------------------

void ActivateDirectional();   // 0x6F6678
void DeActivateDirectional(); // 0x6F6664
void SetAmbientColours();     // 0x6F6738
void SetLightColoursForPedsCarsAndObjects(float brightness);
                              // 0x6F6788
struct RpWorld;
void WorldReplaceNormalLightsWithScorched(RpWorld* world,
                                          float amount); // 0x6F6150
struct SceneStruct {
    RpWorld* world; // 0x00, rest BELUM TERBUKTI
};
extern SceneStruct Scene asm("Scene"); // 0xC9B370

// CCarFXRenderer is already declared in
// ModelInfo/ClumpModelInfo.h without this method, so it goes
// through an asm label.
void CarFXSetFxEnvMapLightMult(float mult)
    asm("_ZN14CCarFXRenderer20SetFxEnvMapLightMultEf"); // 0x38B25C
class CPointLights {
public:
    static float GenerateLightsAffectingObject(
        const CVector* pos, float* brightness,
        CEntity* entity); // 0x6D5CF8
    static void RemoveLightsAffectingObject(); // 0x6D6058
};
class CShadows {
public:
    static void StoreShadowForPedObject(
        CEntity* entity, float dispX, float dispY, float frontX,
        float frontY, float sideX, float sideY); // 0x6DE5C4
};
class CRealTimeShadowManager {
public:
    void DoShadowThisFrame(CPhysical* physical); // 0x6DCFD8
};
extern CRealTimeShadowManager g_realTimeShadowMan
    asm("g_realTimeShadowMan"); // 0xCEB040

// CTimeCycle shadow tables, indexed by m_CurrentStoredValue.
extern int32 ct_CurrentStoredValue
    asm("_ZN10CTimeCycle20m_CurrentStoredValueE"); // 0xBDC2D0
extern float ct_ShadowDisplacementX[]
    asm("_ZN10CTimeCycle22m_fShadowDisplacementXE"); // 0xBDC494
extern float ct_ShadowDisplacementY[]
    asm("_ZN10CTimeCycle22m_fShadowDisplacementYE"); // 0xBDC4D4
extern float ct_ShadowFrontX[]
    asm("_ZN10CTimeCycle15m_fShadowFrontXE"); // 0xBDC394
extern float ct_ShadowFrontY[]
    asm("_ZN10CTimeCycle15m_fShadowFrontYE"); // 0xBDC3D4
extern float ct_ShadowSideX[]
    asm("_ZN10CTimeCycle14m_fShadowSideXE"); // 0xBDC414
extern float ct_ShadowSideY[]
    asm("_ZN10CTimeCycle14m_fShadowSideYE"); // 0xBDC454
extern float dn_BalanceParam
    asm("_ZN25CCustomBuildingDNPipeline17m_fDNBalanceParamE");
    // 0x85EBBC

extern int32 ClumpOffset asm("ClumpOffset"); // 0xBA962C
RpAtomic* GetFirstAtomic(RpClump* clump);    // 0x6F5070
extern "C" RpSkin* RpSkinGeometryGetSkin(void* geometry);
                                             // 0x25DEA0
RpClump* RpClumpForAllAtomics(
    RpClump* clump, RpAtomic* (*callback)(RpAtomic*, void*),
    void* data); // 0x2BA020
// File-static in the original (0x5511BC), reached by its
// mangled name.
RpAtomic* ForceVehiclePipeOnAtomicCB(RpAtomic* atomic, void* data)
    asm("_ZL26ForceVehiclePipeOnAtomicCBP8RpAtomicPv");
RpHAnimHierarchy* GetAnimHierarchyFromClump(RpClump* clump);
                                             // 0x6F55D4
RwMatrixTag* RpHAnimHierarchyGetMatrixArray(
    RpHAnimHierarchy* hierarchy);            // 0x255B68
RwMatrixTag* RwFrameGetLTM(RwFrame* frame);  // 0x26FE10
// CPed/CWorld have placeholder declarations in
// Collision/Collision.h, so these go through asm labels.
void PedShoulderBoneRotation(RpClump* clump)
    asm("_ZN4CPed20ShoulderBoneRotationEP7RpClump"); // 0x59BF84
struct CStoredCollPoly;
bool WorldProcessVerticalLine(const CVector& start, float endZ,
                              CColPoint& colPoint,
                              CEntity*& entity, bool a, bool b,
                              bool c, bool d, bool e, bool f,
                              CStoredCollPoly* poly)
    asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPoint"
        "RP7CEntitybbbbbbP15CStoredCollPoly"); // 0x50A700

namespace {

bool IsClump(const RwObject* object) {
    return AtRef<const uint8>(const_cast<RwObject*>(object), 0) ==
           2; // rwCLUMP
}
RpClump* AsClump(RwObject* object) {
    return reinterpret_cast<RpClump*>(object);
}
// CAnimBlendClumpData at clump+ClumpOffset; +0x18 extracted
// velocity pointer, +0x20 frame data array (layout TERAMATI,
// see Animation/AnimBlendHierarchy.h).
char* ClumpData(RpClump* clump) {
    return AtRef<char*>(clump, ClumpOffset);
}
// Matrix of the attach target: bone matrix of m_pObj's clump,
// or the frame LTM. Caller guarantees the union is non-null.
RwMatrixTag* AttachMatrix(CCutsceneObject* self) {
    if (self->m_pObj) {
        RwMatrixTag* array = RpHAnimHierarchyGetMatrixArray(
            GetAnimHierarchyFromClump(
                AsClump(self->m_pObj->m_pRwObject)));
        return &array[self->m_boneIndex];
    }
    return RwFrameGetLTM(self->m_pFrame);
}

} // namespace

CCutsceneObject::CCutsceneObject() {
    m_vecInitialPos = CVector(0.0f, 0.0f, 0.0f);
    m_vecAddPos = CVector(0.0f, 0.0f, 0.0f);
    ObjectCreatedBy = 4;
    SetStatus(2);
    m_nFlags.bUsesCollision = false;
    m_nFlags.bStreamingDontDelete = true;
    m_nFlags.bLightObject = true;
    m_pFrame = nullptr;
    m_pObj = nullptr;
    SetIsStatic(false); // CObject::SetIsStatic
    m_lightingFromCollision = 0.5f;
    m_nFlags.bBackfaceCulled = false;
}

CCutsceneObject::~CCutsceneObject() = default;

void CCutsceneObject::SetModelIndex(uint32 index) {
    CEntity::SetModelIndex(index);
    if (IsClump(m_pRwObject)) {
        RpClump* clump = AsClump(m_pRwObject);
        RpAnimBlendClumpInit(clump);
        char* data = ClumpData(clump);
        AtRef<float*>(data, 0x18) = &m_vecMoveSpeed.x;
        // First frame-data byte gains the 0x10 flag.
        AtRef<uint8>(AtRef<char*>(data, 0x20), 0) |= 0x10;
        // Models that must render through the vehicle pipe;
        // hash keys cached in function statics behind a manual
        // guard byte in the original (0xC45B04), TERAMATI.
        static uint32 vehiclePipeKeys[6];
        static bool keysReady = false;
        if (!keysReady) {
            keysReady = true;
            vehiclePipeKeys[0] =
                CKeyGen::GetUppercaseKey("cscopcarla92");
            vehiclePipeKeys[1] =
                CKeyGen::GetUppercaseKey("cscopcarsf");
            vehiclePipeKeys[2] =
                CKeyGen::GetUppercaseKey("csbravura");
            vehiclePipeKeys[3] =
                CKeyGen::GetUppercaseKey("CsFireLa");
            vehiclePipeKeys[4] =
                CKeyGen::GetUppercaseKey("csmothership");
            vehiclePipeKeys[5] =
                CKeyGen::GetUppercaseKey("CsVoodoo");
        }
        const uint32 hashKey =
            CModelInfo::ms_modelInfoPtrs[index]->m_hashKey;
        for (uint32 key : vehiclePipeKeys) {
            if (hashKey == key) {
                RpClumpForAllAtomics(
                    clump, ForceVehiclePipeOnAtomicCB, nullptr);
                break;
            }
        }
    }
    CModelInfo::ms_modelInfoPtrs[index]->m_alpha = 0xFF;
}

void CCutsceneObject::ProcessControl() {
    if (m_pFrame && m_pObj && !m_nFlags.bWasPostponed) {
        // Attached and not yet processed this frame: defer.
        m_nFlags.bWasPostponed = true;
        return;
    }
    CPhysical::ProcessControl();
    if (m_pFrame) {
        if (m_pObj)
            m_pObj->UpdateRpHAnim();
        // No m_pMat null check, as in the original.
        *m_pMat = CMatrix(AttachMatrix(this), false);
        if (m_pObj)
            m_nFlags.bWasPostponed = false;
        return;
    }
    const float timeStep = CTimer::ms_fTimeStep;
    const float scale = timeStep < 0.01f ? 100.0f : 1.0f / timeStep;
    m_vecMoveSpeed.x *= scale;
    m_vecMoveSpeed.y *= scale;
    m_vecMoveSpeed.z *= scale;
    if (m_nPhysicalFlags & 0x2020) { // door physics / frozen
        m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
        return;
    }
    m_vecAddPos.x += timeStep * m_vecMoveSpeed.x;
    m_vecAddPos.y += timeStep * m_vecMoveSpeed.y;
    m_vecAddPos.z += timeStep * m_vecMoveSpeed.z;
    m_pMat->tx = m_vecInitialPos.x + m_vecAddPos.x;
    m_pMat->ty = m_vecInitialPos.y + m_vecAddPos.y;
    m_pMat->tz = m_vecInitialPos.z + m_vecAddPos.z;
}

void CCutsceneObject::PreRender() {
    if (m_pFrame)
        *m_pMat = CMatrix(AttachMatrix(this), false);
    if (IsClump(m_pRwObject)) {
        RpClump* clump = AsClump(m_pRwObject);
        RpAtomic* atomic = GetFirstAtomic(clump);
        if (atomic && RpSkinGeometryGetSkin(atomic->geometry)) {
            atomic = GetFirstAtomic(clump);
            // Skin plugin data at geometry+0xA0 and the frame
            // data fields copied into it: offsets TERAMATI,
            // field names BELUM TERBUKTI.
            char* skin = AtRef<char*>(atomic->geometry, 0xA0);
            char* frameData = AtRef<char*>(ClumpData(clump), 0x20);
            AtRef<uint32>(skin, 0x10) =
                AtRef<uint32>(frameData, 0x18);
            AtRef<void*>(skin, 0x8) = AtRef<void*>(frameData, 0x10);
        }
        UpdateRpHAnim();
    }
    g_realTimeShadowMan.DoShadowThisFrame(this);
    if (!m_pRealTimeShadow) {
        const int32 i = ct_CurrentStoredValue;
        CShadows::StoreShadowForPedObject(
            this, ct_ShadowDisplacementX[i],
            ct_ShadowDisplacementY[i], ct_ShadowFrontX[i],
            ct_ShadowFrontY[i], ct_ShadowSideX[i],
            ct_ShadowSideY[i]);
    }
    if (m_nModelIndex == 1) {
        PedShoulderBoneRotation(AsClump(m_pRwObject));
        m_nFlags.bDontUpdateHierarchy = true;
    }
    CVector start = GetPosition();
    start.z += 0.5f;
    CColPoint colPoint;
    CEntity* hitEntity = nullptr;
    if (WorldProcessVerticalLine(start, start.z - 5.0f, colPoint,
                                 hitEntity, true, false, false,
                                 false, false, false, nullptr)) {
        const uint8 lighting = colPoint.m_dataB.m_lighting;
        const float low = (lighting & 0xF) * 0.5f / 15.0f;
        const float high = (lighting >> 4) * 0.5f / 15.0f;
        const float target =
            low * (1.0f - dn_BalanceParam) + dn_BalanceParam * high;
        const float blend = CTimer::ms_fTimeStep * 0.1f;
        m_lightingFromCollision =
            target * blend + m_lightingFromCollision * (1.0f - blend);
    }
}

bool CCutsceneObject::SetupLighting() {
    ActivateDirectional();
    CarFXSetFxEnvMapLightMult(1.0f);
    if (m_nPhysicalFlags & (1u << 29)) { // bRenderScorched
        WorldReplaceNormalLightsWithScorched(Scene.world, 0.18f);
        return false;
    }
    CVector pos = GetPosition();
    m_lightingFromPointLights = 0.0f;
    const float brightness =
        CPointLights::GenerateLightsAffectingObject(
            &pos, &m_lightingFromPointLights, this);
    const float mult = brightness *
                       (0.05f + GetLightingFromCol(true) * 0.95f);
    CarFXSetFxEnvMapLightMult(mult);
    SetLightColoursForPedsCarsAndObjects(mult);
    return true;
}

void CCutsceneObject::RemoveLighting(bool) {
    if (!(m_nPhysicalFlags & (1u << 29))) // bRenderScorched
        CPointLights::RemoveLightsAffectingObject();
    SetAmbientColours();
    DeActivateDirectional();
}
