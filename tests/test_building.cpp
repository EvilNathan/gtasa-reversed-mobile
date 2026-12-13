// Host tests for CBuilding + CAnimatedBuilding + CDummyObject
// + CCutsceneObject. No device. Everything not yet reversed
// (CEntity/CPhysical/CObject/CDummy bodies, RenderWare,
// streaming, shadows, lighting) is stubbed below with call
// counters; the logic under test is Building.cpp only.
#include <cmath>
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Buildings/Building.h"
#include "../source/game/Collision/ColPrimitives.h" // CColPoint
#include "../source/game/Core/KeyGen.h"
#include "../source/game/Core/Timer.h"              // CTimer
#include "../source/game/ModelInfo/BaseModelInfo.h" // CBaseModelInfo


// ModelInfo/ModelInfo.h currently does not compile together
// with Maths/Matrix.h (duplicate RwMatrixDestroy declaration
// in VehicleModelInfo.h, other worker's file), so only the
// one static is declared here; dedupe when that lands.
class CModelInfo {
public:
    static CBaseModelInfo* ms_modelInfoPtrs[20000]; // 0xB666E0
};

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
static bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }

// --- call counters / stub state --------------------------------
struct Calls {
    int deleteRwObject = 0, preRender = 0, updateRwFrame = 0;
    int updateRpHAnim = 0, attach = 0, detach = 0;
    bool attachUpdateMatrix = false;
    int removeModel = -1;
    int includeEntityIpl = -1;
    CEntity* includeEntity = nullptr;
    int checkScript = 0;
    bool createSawImBeingRendered = false;
    int activate = 0, deactivate = 0, ambient = 0;
    int removeLights = 0, scorched = 0;
    float scorchedAmount = 0, fxMult = -1, lightColours = -1;
    int shadow = 0, storeShadow = 0, shoulder = 0;
    float shadowArgs[6] = {};
    int clumpInit = 0, forAllAtomics = 0, forcePipe = 0;
    int physicalProcessControl = 0, objectSetIsStatic = -1;
    int verticalLine = 0;
    CVector verticalStart;
    float verticalEndZ = 0;
    bool verticalBools[6] = {};
    int simpleUpdateRwMatrix = 0, matrixUpdateRwMatrix = 0;
};
static Calls g;
static CObject* g_nextCreatedObject = nullptr;
static float g_brightness = 0.8f, g_lightingFromCol = 0.5f;
static bool g_verticalHit = false;
static uint8 g_lightingByte = 0;
static RpAtomic* g_atomic = nullptr;
static void* g_skin = nullptr;
static RwMatrixTag g_boneMatrices[4];
static RwMatrixTag g_ltm;

// --- CPlaceable / CMatrix / CSimpleTransform stubs -------------
CPlaceable::CPlaceable() = default;
CPlaceable::~CPlaceable() = default;
void CPlaceable::AllocateMatrix() {}
CMatrix::CMatrix(RwMatrixTag* matrix, bool) {
    tx = matrix->pos.x;
    ty = matrix->pos.y;
    tz = matrix->pos.z;
    xx = matrix->right.x;
}
CMatrix::~CMatrix() = default;
CMatrix& CMatrix::operator=(const CMatrix& other) {
    tx = other.tx;
    ty = other.ty;
    tz = other.tz;
    xx = other.xx;
    return *this;
}
void CMatrix::UpdateRwMatrix(RwMatrixTag*) const {
    ++g.matrixUpdateRwMatrix;
}
void CSimpleTransform::UpdateRwMatrix(RwMatrixTag*) const {
    ++g.simpleUpdateRwMatrix;
}

// --- CEntity stubs ---------------------------------------------
CEntity::CEntity()
    : m_pRwObject(nullptr), RandomSeed(0), m_nModelIndex(-1),
      pReferences(nullptr), m_pLastRenderedLink(nullptr),
      m_nScanCode(0), m_iplIndex(0), m_areaCode(0), m_pLod(nullptr),
      numLodChildren(0), numLodChildrenRendered(0) {
    std::memset(&m_nFlags, 0, sizeof(m_nFlags));
    m_info.nType = 0;
    m_info.nStatus = 4;
}
CEntity::~CEntity() = default;
void CEntity::Add() {}
void CEntity::Add(const CRect&) {}
void CEntity::Remove() {}
void CEntity::SetIsStatic(bool) {}
void CEntity::SetModelIndex(uint32 index) {
    m_nModelIndex = static_cast<int16>(index);
}
void CEntity::SetModelIndexNoCreate(uint32 index) {
    m_nModelIndex = static_cast<int16>(index);
}
void CEntity::CreateRwObject() {}
void CEntity::DeleteRwObject() {
    ++g.deleteRwObject;
    m_pRwObject = nullptr;
}
CRect CEntity::GetBoundRect() const { return CRect(); }
void CEntity::ProcessControl() {}
void CEntity::ProcessCollision() {}
void CEntity::ProcessShift() {}
bool CEntity::TestCollision(bool) { return false; }
void CEntity::Teleport(CVector, uint8) {}
void CEntity::SpecialEntityPreCollisionStuff(CPhysical*, bool,
                                             bool&, bool&, bool&,
                                             bool&) {}
uint8 CEntity::SpecialEntityCalcCollisionSteps(bool&, bool&) {
    return 1;
}
void CEntity::PreRender() { ++g.preRender; }
void CEntity::Render() {}
bool CEntity::SetupLighting() { return false; }
void CEntity::RemoveLighting(bool) {}
void CEntity::FlagToDestroyWhenNextProcessed() {}
void CEntity::AttachToRwObject(RwObject* object, bool update) {
    ++g.attach;
    g.attachUpdateMatrix = update;
    m_pRwObject = object;
}
void CEntity::DetachFromRwObject() {
    ++g.detach;
    m_pRwObject = nullptr;
}
void CEntity::UpdateRwFrame() { ++g.updateRwFrame; }
void CEntity::UpdateRpHAnim() { ++g.updateRpHAnim; }

// --- CDummy / CPhysical / CObject stubs ------------------------
CDummy::CDummy() { SetType(5); }
CDummy::~CDummy() = default;
void* CDummy::operator new(std::size_t size) {
    return ::operator new(size);
}
void CDummy::operator delete(void* ptr) { ::operator delete(ptr); }

CPhysical::CPhysical()
    : m_fPrevDistFromCam(0), m_LastCollisionTime(0),
      m_nPhysicalFlags(0), m_vecMoveSpeed(0, 0, 0),
      m_lightingFromCollision(0), m_lightingFromPointLights(0),
      m_pRealTimeShadow(nullptr) {}
CPhysical::~CPhysical() = default;
void CPhysical::Add() {}
void CPhysical::Remove() {}
CRect CPhysical::GetBoundRect() const { return CRect(); }
void CPhysical::ProcessControl() { ++g.physicalProcessControl; }
void CPhysical::ProcessCollision() {}
void CPhysical::ProcessShift() {}
bool CPhysical::TestCollision(bool) { return false; }
bool CPhysical::ProcessEntityCollision(CEntity*, CColPoint*) {
    return false;
}
float CPhysical::GetLightingFromCol(bool) const {
    return g_lightingFromCol;
}

CObject::CObject() : ObjectCreatedBy(0) { SetType(4); }
CObject::~CObject() = default;
void* CObject::operator new(std::size_t size) {
    return ::operator new(size);
}
void CObject::operator delete(void* ptr) { ::operator delete(ptr); }
CObject* CObject::Create(CDummyObject* dummy) {
    g.createSawImBeingRendered = dummy->m_nFlags.bImBeingRendered;
    return g_nextCreatedObject;
}
void CObject::SetIsStatic(bool isStatic) {
    g.objectSetIsStatic = isStatic ? 1 : 0;
}
void CObject::CreateRwObject() {}
void CObject::ProcessControl() {}
void CObject::Teleport(CVector, uint8) {}
void CObject::SpecialEntityPreCollisionStuff(CPhysical*, bool,
                                             bool&, bool&, bool&,
                                             bool&) {}
uint8 CObject::SpecialEntityCalcCollisionSteps(bool&, bool&) {
    return 1;
}
void CObject::PreRender() {}
void CObject::Render() {}
bool CObject::SetupLighting() { return false; }
void CObject::RemoveLighting(bool) {}

// --- globals / free-function stubs -----------------------------
CBaseModelInfo* CModelInfo::ms_modelInfoPtrs[20000] = {};
float CTimer::ms_fTimeStep = 1.0f;
int32 ClumpOffset = 0x40;

class CStreaming {
public:
    static void RemoveModel(int32 modelIndex);
};
void CStreaming::RemoveModel(int32 modelIndex) {
    g.removeModel = modelIndex;
}
class CPedGenerator;
class CScriptsForBrains {
public:
    void CheckIfNewEntityNeedsScript(CEntity*, int8,
                                     CPedGenerator*);
};
void CScriptsForBrains::CheckIfNewEntityNeedsScript(
    CEntity*, int8, CPedGenerator*) {
    ++g.checkScript;
}
class CTheScripts {
public:
    static CScriptsForBrains ScriptsForBrains;
};
CScriptsForBrains CTheScripts::ScriptsForBrains;
class CIplStore {
public:
    static void IncludeEntity(int32 iplIndex, CEntity* entity);
};
void CIplStore::IncludeEntity(int32 iplIndex, CEntity* entity) {
    g.includeEntityIpl = iplIndex;
    g.includeEntity = entity;
}

struct BuildingPool {
    CBuilding* m_objects;
    int8* m_flags;
    int32 m_size;
    int32 m_next;
};
static BuildingPool g_buildingPool;
BuildingPool* ms_pBuildingPool
    asm("_ZN6CPools16ms_pBuildingPoolE") = &g_buildingPool;
struct IplPool {
    char* m_objects;
};
static IplPool g_iplPool;
IplPool* ms_pIplPool asm("_ZN9CIplStore8ms_pPoolE") = &g_iplPool;

void ActivateDirectional() { ++g.activate; }
void DeActivateDirectional() { ++g.deactivate; }
void SetAmbientColours() { ++g.ambient; }
void SetLightColoursForPedsCarsAndObjects(float brightness) {
    g.lightColours = brightness;
}
struct RpWorld;
void WorldReplaceNormalLightsWithScorched(RpWorld*, float amount) {
    ++g.scorched;
    g.scorchedAmount = amount;
}
struct SceneStruct {
    RpWorld* world;
    char pad[64];
};
SceneStruct Scene asm("Scene") = {};
void CarFXSetFxEnvMapLightMult(float mult)
    asm("_ZN14CCarFXRenderer20SetFxEnvMapLightMultEf");
void CarFXSetFxEnvMapLightMult(float mult) { g.fxMult = mult; }

class CPointLights {
public:
    static float GenerateLightsAffectingObject(const CVector*,
                                               float* brightness,
                                               CEntity*);
    static void RemoveLightsAffectingObject();
};
float CPointLights::GenerateLightsAffectingObject(
    const CVector*, float* brightness, CEntity*) {
    *brightness = 0.25f;
    return g_brightness;
}
void CPointLights::RemoveLightsAffectingObject() {
    ++g.removeLights;
}
class CShadows {
public:
    static void StoreShadowForPedObject(CEntity*, float a, float b,
                                        float c, float d, float e,
                                        float f);
};
void CShadows::StoreShadowForPedObject(CEntity*, float a, float b,
                                       float c, float d, float e,
                                       float f) {
    ++g.storeShadow;
    g.shadowArgs[0] = a;
    g.shadowArgs[1] = b;
    g.shadowArgs[2] = c;
    g.shadowArgs[3] = d;
    g.shadowArgs[4] = e;
    g.shadowArgs[5] = f;
}
class CRealTimeShadowManager {
public:
    void DoShadowThisFrame(CPhysical*);
};
void CRealTimeShadowManager::DoShadowThisFrame(CPhysical*) {
    ++g.shadow;
}
CRealTimeShadowManager g_realTimeShadowMan
    asm("g_realTimeShadowMan");
int32 ct_CurrentStoredValue
    asm("_ZN10CTimeCycle20m_CurrentStoredValueE") = 1;
float ct_ShadowDisplacementX[4]
    asm("_ZN10CTimeCycle22m_fShadowDisplacementXE") = {0, 1, 0, 0};
float ct_ShadowDisplacementY[4]
    asm("_ZN10CTimeCycle22m_fShadowDisplacementYE") = {0, 2, 0, 0};
float ct_ShadowFrontX[4]
    asm("_ZN10CTimeCycle15m_fShadowFrontXE") = {0, 3, 0, 0};
float ct_ShadowFrontY[4]
    asm("_ZN10CTimeCycle15m_fShadowFrontYE") = {0, 4, 0, 0};
float ct_ShadowSideX[4]
    asm("_ZN10CTimeCycle14m_fShadowSideXE") = {0, 5, 0, 0};
float ct_ShadowSideY[4]
    asm("_ZN10CTimeCycle14m_fShadowSideYE") = {0, 6, 0, 0};
float dn_BalanceParam
    asm("_ZN25CCustomBuildingDNPipeline17m_fDNBalanceParamE") =
        0.5f;

RpAtomic* GetFirstAtomic(RpClump*) { return g_atomic; }
extern "C" RpSkin* RpSkinGeometryGetSkin(void*) {
    return static_cast<RpSkin*>(g_skin);
}
RpClump* RpClumpForAllAtomics(RpClump* clump,
                              RpAtomic* (*)(RpAtomic*, void*),
                              void*) {
    ++g.forAllAtomics;
    return clump;
}
RpAtomic* ForceVehiclePipeOnAtomicCB(RpAtomic* atomic, void*)
    asm("_ZL26ForceVehiclePipeOnAtomicCBP8RpAtomicPv");
RpAtomic* ForceVehiclePipeOnAtomicCB(RpAtomic* atomic, void*) {
    ++g.forcePipe;
    return atomic;
}
RpHAnimHierarchy* GetAnimHierarchyFromClump(RpClump*) {
    return reinterpret_cast<RpHAnimHierarchy*>(0x1000);
}
RwMatrixTag* RpHAnimHierarchyGetMatrixArray(RpHAnimHierarchy*) {
    return g_boneMatrices;
}
RwMatrixTag* RwFrameGetLTM(RwFrame*) { return &g_ltm; }
void PedShoulderBoneRotation(RpClump*)
    asm("_ZN4CPed20ShoulderBoneRotationEP7RpClump");
void PedShoulderBoneRotation(RpClump*) { ++g.shoulder; }
struct CStoredCollPoly;
bool WorldProcessVerticalLine(const CVector& start, float endZ,
                              CColPoint& colPoint, CEntity*&,
                              bool a, bool b, bool c, bool d,
                              bool e, bool f, CStoredCollPoly*)
    asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPoint"
        "RP7CEntitybbbbbbP15CStoredCollPoly");
bool WorldProcessVerticalLine(const CVector& start, float endZ,
                              CColPoint& colPoint, CEntity*&,
                              bool a, bool b, bool c, bool d,
                              bool e, bool f, CStoredCollPoly*) {
    ++g.verticalLine;
    g.verticalStart = start;
    g.verticalEndZ = endZ;
    g.verticalBools[0] = a;
    g.verticalBools[1] = b;
    g.verticalBools[2] = c;
    g.verticalBools[3] = d;
    g.verticalBools[4] = e;
    g.verticalBools[5] = f;
    colPoint.m_dataB.m_lighting = g_lightingByte;
    return g_verticalHit;
}
void RpAnimBlendClumpInit(RpClump*) { ++g.clumpInit; }
uint32 CKeyGen::GetUppercaseKey(const char* str) {
    uint32 hash = 0;
    for (; *str; ++str)
        hash = hash * 31 + static_cast<uint8>(*str);
    return hash;
}

// Fake model info: raw storage, only the touched fields set.
alignas(16) static char g_modelInfoStorage[2][0x100];
static CBaseModelInfo* FakeModelInfo(int slot, uint32 hashKey,
                                     int16 numRefs) {
    auto* info =
        reinterpret_cast<CBaseModelInfo*>(g_modelInfoStorage[slot]);
    info->m_hashKey = hashKey;
    info->m_numRefs = numRefs;
    info->m_alpha = 0;
    return info;
}
static RwObject* FakeRwObject(uint8 type) {
    alignas(16) static char storage[4][0x100];
    static int next = 0;
    char* p = storage[next++ & 3];
    std::memset(p, 0, 0x100);
    p[0] = static_cast<char>(type);
    return reinterpret_cast<RwObject*>(p);
}

int main() {
    // CBuilding ctor + pool operator new/delete.
    {
        alignas(CBuilding) static char objects[3][sizeof(CBuilding)];
        int8 flags[3] = {static_cast<int8>(0x80),
                         static_cast<int8>(0x85), 0x03};
        g_buildingPool = {reinterpret_cast<CBuilding*>(objects),
                          flags, 3, 0};
        void* a = CBuilding::operator new(sizeof(CBuilding));
        CHECK(a == objects[1]);            // slot 1 was free
        CHECK((flags[1] & 0x80) == 0);     // now used
        CHECK((flags[1] & 0x7F) == 6);     // generation bumped
        void* b = CBuilding::operator new(sizeof(CBuilding));
        CHECK(b == objects[0]);            // wrapped to slot 0
        void* c = CBuilding::operator new(sizeof(CBuilding));
        CHECK(c == nullptr);               // full after wrap
        CBuilding::operator delete(a);
        CHECK(flags[1] & 0x80);
        // Hint is 0 after the failed scan and is only pulled
        // back when greater than the freed index: stays 0.
        CHECK(g_buildingPool.m_next == 0);
        CHECK(CBuilding::operator new(sizeof(CBuilding)) ==
              objects[1]); // freed slot reused first
        // Through a function pointer so gcc does not warn
        // about deleting stack storage: these are pool slots.
        void (*poolDelete)(void*) = &CBuilding::operator delete;
        char* base = reinterpret_cast<char*>(objects);
        poolDelete(base);
        CHECK(g_buildingPool.m_next == 0);
        g_buildingPool.m_next = 2;
        poolDelete(base + sizeof(CBuilding));
        CHECK(g_buildingPool.m_next == 1); // pulled back

        CBuilding building;
        CHECK(building.GetType() == 1);
        CHECK(building.m_nFlags.bUsesCollision);
    }

    // ReplaceWithNewModel: refcount 0 drops old model.
    {
        CModelInfo::ms_modelInfoPtrs[10] = FakeModelInfo(0, 0, 0);
        CBuilding building;
        building.m_nModelIndex = 10;
        building.m_pRwObject = FakeRwObject(1);
        building.ReplaceWithNewModel(20);
        CHECK(g.deleteRwObject == 1);
        CHECK(g.removeModel == 10);
        CHECK(building.m_nModelIndex == 20);
        CModelInfo::ms_modelInfoPtrs[20] = FakeModelInfo(1, 0, 3);
        building.ReplaceWithNewModel(30);
        CHECK(g.removeModel == 10); // still referenced, kept
        CHECK(building.m_nModelIndex == 30);
    }

    // CAnimatedBuilding.
    {
        CAnimatedBuilding building;
        building.ProcessControl(); // empty, must not crash
        building.ProcessCollision();
        CHECK(building.m_nFlags.bIsInSafePosition);
        building.PreRender(); // no RwObject: no calls
        CHECK(g.preRender == 0 && g.updateRpHAnim == 0);
        building.m_pRwObject = FakeRwObject(2);
        building.PreRender();
        CHECK(g.preRender == 1 && g.updateRwFrame == 1 &&
              g.updateRpHAnim == 1);
    }

    // CDummyObject from CObject, CreateObject, UpdateFromObject.
    {
        CObject object;
        object.m_nModelIndex = 42;
        object.m_pRwObject = FakeRwObject(1);
        object.m_iplIndex = 7;
        object.m_areaCode = 3;
        CDummyObject dummy(&object);
        CHECK(dummy.m_nModelIndex == 42);
        CHECK(dummy.m_pRwObject != nullptr);
        CHECK(object.m_pRwObject == nullptr); // detached
        CHECK(dummy.m_iplIndex == 7 && dummy.m_areaCode == 3);
        CHECK(g.includeEntityIpl == 7 &&
              g.includeEntity == &dummy);
        CHECK(g.attachUpdateMatrix);

        CObject created;
        CBuilding lod;
        dummy.m_pLod = &lod;
        dummy.m_nFlags.bUsesCollision = true;
        dummy.m_nFlags.bIsVisible = true;
        g_nextCreatedObject = &created;
        CObject* result = dummy.CreateObject();
        CHECK(result == &created);
        CHECK(g.createSawImBeingRendered);
        CHECK(!dummy.m_nFlags.bImBeingRendered);
        CHECK(!dummy.m_nFlags.bUsesCollision);
        CHECK(!dummy.m_nFlags.bIsVisible);
        CHECK(created.m_pLod == &lod && dummy.m_pLod == nullptr);
        CHECK(g.checkScript == 1);
        g_nextCreatedObject = nullptr;
        CHECK(dummy.CreateObject() == nullptr);

        // UpdateFromObject with IPL flag byte set: copies flags.
        static char iplObjects[0x34 * 4] = {};
        iplObjects[2 * 0x34 + 0x2F] = 1;
        g_iplPool.m_objects = iplObjects;
        CObject source;
        source.m_pRwObject = FakeRwObject(1);
        source.m_iplIndex = 2;
        source.m_nFlags.bRenderDamaged = true;
        source.m_nFlags.bIsVisible = false;
        source.m_nFlags.bUsesCollision = false;
        source.m_pLod = &lod;
        CDummyObject dummy2;
        dummy2.UpdateFromObject(&source);
        CHECK(dummy2.m_pRwObject != nullptr);
        CHECK(source.m_pRwObject == nullptr);
        CHECK(dummy2.m_nFlags.bRenderDamaged);
        CHECK(!dummy2.m_nFlags.bIsVisible);
        CHECK(!dummy2.m_nFlags.bUsesCollision);
        CHECK(dummy2.m_pLod == &lod && source.m_pLod == nullptr);
        CHECK(g.simpleUpdateRwMatrix == 1); // no matrix allocated
    }

    // CCutsceneObject ctor.
    {
        CCutsceneObject object;
        CHECK(object.ObjectCreatedBy == 4);
        CHECK(object.GetStatus() == 2);
        CHECK(!object.m_nFlags.bUsesCollision);
        CHECK(object.m_nFlags.bStreamingDontDelete);
        CHECK(object.m_nFlags.bLightObject);
        CHECK(!object.m_nFlags.bBackfaceCulled);
        CHECK(object.m_pFrame == nullptr && object.m_pObj == nullptr);
        CHECK(object.m_vecInitialPos.x == 0 &&
              object.m_vecAddPos.z == 0);
        CHECK(Near(object.m_lightingFromCollision, 0.5f));
        CHECK(g.objectSetIsStatic == 0);
    }

    // SetModelIndex: clump init, velocity ptr, alpha, vehicle
    // pipe only for the listed model names.
    {
        CCutsceneObject object;
        RwObject* clump = FakeRwObject(2);
        object.m_pRwObject = clump;
        static char clumpData[0x28];
        static char frameData[0x20];
        std::memset(clumpData, 0, sizeof(clumpData));
        std::memset(frameData, 0, sizeof(frameData));
        *reinterpret_cast<char**>(clumpData + 0x20) = frameData;
        *reinterpret_cast<char**>(reinterpret_cast<char*>(clump) +
                                  ClumpOffset) = clumpData;
        CModelInfo::ms_modelInfoPtrs[55] = FakeModelInfo(
            0, CKeyGen::GetUppercaseKey("csbravura"), 1);
        object.SetModelIndex(55);
        CHECK(object.m_nModelIndex == 55);
        CHECK(g.clumpInit == 1);
        CHECK(*reinterpret_cast<float**>(clumpData + 0x18) ==
              &object.m_vecMoveSpeed.x);
        CHECK(frameData[0] & 0x10);
        CHECK(g.forAllAtomics == 1);
        CHECK(CModelInfo::ms_modelInfoPtrs[55]->m_alpha == 0xFF);
        CModelInfo::ms_modelInfoPtrs[56] =
            FakeModelInfo(1, 12345, 1);
        object.SetModelIndex(56);
        CHECK(g.forAllAtomics == 1); // not a vehicle-pipe model
        object.m_pRwObject = FakeRwObject(1); // atomic: no clump work
        object.SetModelIndex(56);
        CHECK(g.clumpInit == 2);
    }

    // ProcessControl: free movement, frozen flags, attach defer.
    {
        CCutsceneObject object;
        CMatrix matrix;
        object.m_pMat = &matrix;
        object.m_vecInitialPos = CVector(10, 20, 30);
        object.m_vecMoveSpeed = CVector(2, 4, 6);
        CTimer::ms_fTimeStep = 0.5f;
        object.ProcessControl();
        // speed scaled by 1/0.5, addPos += 0.5 * scaled
        CHECK(Near(object.m_vecMoveSpeed.x, 4));
        CHECK(Near(object.m_vecAddPos.x, 2));
        CHECK(Near(matrix.tx, 12) && Near(matrix.ty, 24) &&
              Near(matrix.tz, 36));
        object.m_nPhysicalFlags = 0x2000; // frozen by script
        object.ProcessControl();
        CHECK(object.m_vecMoveSpeed.x == 0);
        object.m_nPhysicalFlags = 0;

        // Attached to bone: first call only defers.
        CCutsceneObject parent;
        parent.m_pRwObject = FakeRwObject(2);
        object.m_pObj = &parent;
        object.m_boneIndex = 2;
        g_boneMatrices[2].pos = {7, 8, 9};
        const int physBefore = g.physicalProcessControl;
        object.ProcessControl();
        CHECK(object.m_nFlags.bWasPostponed);
        CHECK(g.physicalProcessControl == physBefore);
        object.ProcessControl();
        CHECK(!object.m_nFlags.bWasPostponed);
        CHECK(Near(matrix.tx, 7) && Near(matrix.tz, 9));
    }

    // PreRender: shadow, vertical line lighting blend.
    {
        CCutsceneObject object;
        object.m_pRwObject = FakeRwObject(1); // atomic, no clump
        object.m_nModelIndex = 5;
        object.m_transform.m_translate = CVector(1, 2, 3);
        object.m_lightingFromCollision = 0.5f;
        CTimer::ms_fTimeStep = 1.0f;
        g_verticalHit = true;
        g_lightingByte = 0xF0; // low 0, high 15
        object.PreRender();
        CHECK(g.shadow == 1 && g.storeShadow == 1);
        CHECK(g.shadowArgs[0] == 1 && g.shadowArgs[5] == 6);
        CHECK(g.verticalLine == 1);
        CHECK(Near(g.verticalStart.z, 3.5f));
        CHECK(Near(g.verticalEndZ, -1.5f));
        CHECK(g.verticalBools[0] && !g.verticalBools[1]);
        // target = 0*(1-.5) + .5*(15*.5/15) = .25
        // blend = .1 -> .25*.1 + .5*.9 = .475
        CHECK(Near(object.m_lightingFromCollision, 0.475f));
        object.m_pRealTimeShadow =
            reinterpret_cast<CRealTimeShadow*>(0x1000);
        object.PreRender();
        CHECK(g.storeShadow == 1); // has real-time shadow: skipped
    }

    // SetupLighting / RemoveLighting, incl. scorched branch.
    {
        CCutsceneObject object;
        object.m_transform.m_translate = CVector(0, 0, 0);
        CHECK(object.SetupLighting());
        CHECK(g.activate == 1);
        // 0.8 * (0.05 + 0.5*0.95) = 0.42
        CHECK(Near(g.fxMult, 0.42f));
        CHECK(Near(g.lightColours, 0.42f));
        CHECK(Near(object.m_lightingFromPointLights, 0.25f));
        object.RemoveLighting(true); // bool ignored
        CHECK(g.removeLights == 1 && g.ambient == 1 &&
              g.deactivate == 1);
        object.m_nPhysicalFlags = 1u << 29; // bRenderScorched
        CHECK(!object.SetupLighting());
        CHECK(g.scorched == 1 && Near(g.scorchedAmount, 0.18f));
        object.RemoveLighting(false);
        CHECK(g.removeLights == 1); // scorched: not removed again
    }

    if (failures == 0)
        std::printf("test_building: all checks passed\n");
    return failures ? 1 : 0;
}
