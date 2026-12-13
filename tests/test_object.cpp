// Host tests for CObject (reversed, NOT verified on device).
// All externals are stubbed here; meaningful stubs only where a
// test exercises the path, generic asm-label stubs elsewhere.
#include "../source/game/Objects/Object.h"
#include "../source/game/Core/Timer.h"
#include "../source/game/Core/General.h"
#include "../source/game/Maths/Maths.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); failures++; } } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 1e-4f)

// ---- generic stubs ----
#define STUB(mangled) \
    extern "C" void stub_##mangled() __asm__(#mangled); \
    extern "C" void stub_##mangled() {}
STUB(_Z13RwMatrixScaleP11RwMatrixTagPK5RwV3d15RwOpCombineType)
STUB(_Z14GetFirstAtomicP7RpClump)
STUB(_Z16RwTextureDestroyP9RwTexture)
STUB(_Z17SetAmbientColoursv)
STUB(_Z19ActivateDirectionalv)
STUB(_Z20RwFrameUpdateObjectsP7RwFrame)
STUB(_Z21DeActivateDirectionalv)
STUB(_Z36SetLightColoursForPedsCarsAndObjectsf)
STUB(_Z36WorldReplaceNormalLightsWithScorchedP7RpWorldf)
STUB(_ZN10CExplosion12AddExplosionEP7CEntityS1_14eExplosionType7CVectorjhfh)
STUB(_ZN10CStreaming28SetMissionDoesntRequireModelEi)
STUB(_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_cfffh)
STUB(_ZN10FxSystem_c11PlayAndKillEv)
STUB(_ZN11CObjectData13SetObjectDataEiR7CObject)
STUB(_ZN11CTheScripts36RemoveFromWaitingForScriptBrainArrayEP7CEntitys)
STUB(_ZN11FxManager_c14CreateFxSystemEP12FxSystemBP_cP11RwMatrixTagS3_h)
STUB(_ZN11FxManager_c14CreateFxSystemEP12FxSystemBP_cP5RwV3dP11RwMatrixTagh)
STUB(_ZN11FxPrtMult_cC2Efffffff)
STUB(_ZN12CAudioEngine18ReportDoorMovementEP9CPhysical)
STUB(_ZN12CAudioEngine23ReportObjectDestructionEP7CEntity)
STUB(_ZN12CPointLights27RemoveLightsAffectingObjectEv)
STUB(_ZN14BreakManager_c3AddEP7CObjectP5RwV3dfi)
STUB(_ZN14CCarFXRenderer20SetFxEnvMapLightMultEf)
STUB(_ZN15CProjectileInfo13AddProjectileEP7CEntity11eWeaponType7CVectorfPS3_S1_)
STUB(_ZN17CVehicleModelInfo16SetVehicleColourEhhhh)
STUB(_ZN17CVehicleModelInfo22SetEditableMaterialsCBEP8RpAtomicPv)
STUB(_ZN22WaterCreatureManager_c25TryToFreeUpWaterCreaturesEi)
STUB(_ZN18CVisibilityPlugins13GetClumpAlphaEP7RpClump)
STUB(_ZN18CVisibilityPlugins13SetClumpAlphaEP7RpClumpi)
STUB(_ZN23CCustomBuildingRenderer22IsCBPCPipelineAttachedEP8RpAtomic)
STUB(_ZN4Fx_c16CreateMatFromVecEP11RwMatrixTagP7CVectorS3_)
STUB(_ZN5CFire10ExtinguishEv)
STUB(_ZN5CRope21ReleasePickedUpObjectEv)
STUB(_ZN6CRadar18ClearBlipForEntityE9eBlipTypei)
STUB(_ZN6CRopes12RegisterRopeEyj7CVectorbhbP9CPhysicali)
STUB(_ZN6CTrain16FindNearestTrainE7CVectorb)
STUB(_ZN6CWorld3AddEP7CEntity)
STUB(_ZN6CWorld6RemoveEP7CEntity)
STUB(_ZN7CEntity13UpdateRpHAnimEv)
STUB(_ZN7CEntity13UpdateRwFrameEv)
STUB(_ZN7CEntity14CreateRwObjectEv)
STUB(_ZN7CEntity14DeleteRwObjectEv)
STUB(_ZN7CEntity16AttachToRwObjectEP8RwObjectb)
STUB(_ZN7CEntity17RegisterReferenceEPPS_)
STUB(_ZN7CEntity18DetachFromRwObjectEv)
STUB(_ZN7CEntity30FlagToDestroyWhenNextProcessedEv)
STUB(_ZN7CEntity3AddERK5CRect)
STUB(_ZN7CEntity6RenderEv)
STUB(_ZN7CEntity9PreRenderEv)
STUB(_ZN7CGarage22BuildRotatedDoorMatrixEP7CEntityf)
STUB(_ZN8CShadows18AddPermanentShadowEhP9RwTextureP7CVectorffffshhhfjf)
STUB(_ZN8CShadows23StoreShadowToBeRenderedEhP9RwTextureP7CVectorffffshhhfbfP15CRealTimeShadowb)
STUB(_ZN9CColStore6AddRefEi)
STUB(_ZN9CColStore9RemoveRefEi)
STUB(_ZN9CPathFind20SetLinksBridgeLightsEffffb)
STUB(_ZN9CPhysical12ProcessShiftEv)
STUB(_ZN9CPhysical14ApplyMoveForceE7CVector)
STUB(_ZN9CPhysical14ApplyTurnForceE7CVectorS0_)
STUB(_ZN9CPhysical14ProcessControlEv)
STUB(_ZN9CPhysical15AddToMovingListEv)
STUB(_ZN9CPhysical16ProcessCollisionEv)
STUB(_ZN9CPhysical20AttachEntityToEntityEP7CEntityP7CVectorP6RtQuat)
STUB(_ZN9CPhysical20RemoveFromMovingListEv)
STUB(_ZN9CPhysical3AddEv)
STUB(_ZN9CPhysical6RemoveEv)
STUB(_ZNK16CPedIntelligence14GetTaskJetPackEv)
STUB(_ZNK16CSimpleTransform14UpdateRwMatrixEP11RwMatrixTag)
STUB(_ZNK7CMatrix14UpdateRwMatrixEP11RwMatrixTag)
STUB(_ZNK8CVehicle20GetVehicleAppearanceEv)
#undef STUB

// ---- external variables ----
#define VAR(type, name, mangled, init) \
    extern type name __asm__(mangled); type name = init
#define VARARR(name, mangled, size) \
    extern uint8 name[size] __asm__(mangled); uint8 name[size] = {}
VARARR(AudioEngine, "AudioEngine", 64);
VARARR(var_TheCamera, "TheCamera", 0x400);
VARARR(ThePaths, "ThePaths", 64);
VARARR(g_breakMan, "g_breakMan", 64);
VARARR(g_fx, "g_fx", 0x100);
VARARR(g_fxMan, "g_fxMan", 64);
VARARR(g_waterCreatureMan, "g_waterCreatureMan", 64);
VARARR(mod_Buoyancy, "mod_Buoyancy", 64);
VARARR(Scene, "Scene", 64);
VAR(void*, gpShadowPedTex, "gpShadowPedTex", nullptr);
VAR(void*, gpShadowHeliTex, "gpShadowHeliTex", nullptr);
VARARR(var_aGarages, "_ZN8CGarages8aGaragesE", 0xF4 * 4);
VARARR(var_aRopes, "_ZN6CRopes6aRopesE", 0x340 * 2);
VARARR(var_ScriptsForBrains, "_ZN11CTheScripts16ScriptsForBrainsE", 0x14 * 4);
VARARR(var_TimeCycleColours, "_ZN10CTimeCycle16m_CurrentColoursE", 0x100);
VAR(void*, var_ms_pRemapTexture, "_ZN17CVehicleModelInfo16ms_pRemapTextureE", nullptr);
VAR(float, var_fDNBalanceParam, "_ZN25CCustomBuildingDNPipeline17m_fDNBalanceParamE", 0.5f);
VAR(void*, var_listObjects, "_ZN6CWorld29ms_listObjectsWithControlCodeE", nullptr);
VAR(void*, var_ms_pObjectPool, "_ZN6CPools14ms_pObjectPoolE", nullptr);

#define MI(name, value) VAR(uint16, name, #name, value)
MI(MI_BUOY, 1001); MI(MI_TRAFFICLIGHTS_MIAMI, 1002); MI(MI_MLAMPPOST, 1003);
MI(MI_SINGLESTREETLIGHTS1, 1004); MI(MI_SINGLESTREETLIGHTS2, 1005);
MI(MI_SINGLESTREETLIGHTS3, 1006); MI(MI_DOUBLESTREETLIGHTS, 1007);
MI(MI_TRAFFICLIGHTS_TWOVERTICAL, 1008); MI(MI_TRAFFICLIGHTS_VEGAS, 1009);
MI(MI_SAMSITE, 1010); MI(MI_SAMSITE2, 1011); MI(MI_TRAINCROSSING, 1012);
MI(MI_TRAINCROSSING1, 1013); MI(MI_MAGNOCRANE, 1014); MI(MI_CRANETROLLEY, 1015);
MI(MI_QUARRYCRANE_ARM, 1016); MI(MI_CRANE_MAGNET, 1017);
MI(MI_CRANE_HARNESS, 1018); MI(MI_MINI_MAGNET, 1019);
MI(MI_WRECKING_BALL, 1020); MI(MI_RCBOMB, 1021); MI(MI_IMY_SHASH_WALL, 1022);
MI(MI_GRASSPLANT, 1023); MI(MI_GRASSHOUSE, 1024); MI(MI_FIRE_HYDRANT, 1025);
#undef MI

// CTimer statics used by Object.cpp
uint32 CTimer::m_snTimeInMilliseconds = 0;
uint32 CTimer::m_snPreviousTimeInMilliseconds = 0;
float CTimer::ms_fTimeStep = 1.0f;
uint32 CTimer::m_FrameCounter = 0;

// ---- meaningful stubs ----
CPlaceable::CPlaceable() { m_transform = CSimpleTransform(); m_pMat = nullptr; }
CPlaceable::~CPlaceable() {}
CEntity::CEntity() { m_pRwObject = nullptr; m_nModelIndex = -1; }
CEntity::~CEntity() {}
void CEntity::SetIsStatic(bool) {}
void CEntity::Teleport(CVector, uint8) {}
void CEntity::SpecialEntityPreCollisionStuff(CPhysical*, bool, bool&, bool&, bool&, bool&) {}
uint8 CEntity::SpecialEntityCalcCollisionSteps(bool&, bool&) { return 1; }
bool CEntity::SetupLighting() { return false; }
void CEntity::RemoveLighting(bool) {}
CBaseModelInfo::CBaseModelInfo() { std::memset(reinterpret_cast<uint8*>(this)+sizeof(void*),0,sizeof(CBaseModelInfo)-sizeof(void*)); }
CAtomicModelInfo* CBaseModelInfo::AsAtomicModelInfoPtr() { return nullptr; }
CDamageAtomicModelInfo* CBaseModelInfo::AsDamageAtomicModelInfoPtr() { return nullptr; }
CLodAtomicModelInfo* CBaseModelInfo::AsLodAtomicModelInfoPtr() { return nullptr; }
CTimeInfo* CBaseModelInfo::GetTimeInfo() { return nullptr; }
void CBaseModelInfo::Init() {}
void CBaseModelInfo::Shutdown() {}
void CBaseModelInfo::SetAnimFile(const char*) {}
void CBaseModelInfo::ConvertAnimFileIndex() {}
u_native CBaseModelInfo::GetAnimFileIndex() { return static_cast<u_native>(-1); }
CBoundingBox::CBoundingBox() {}
void CEntity::Add() {}
void CEntity::Remove() {}
CRect CEntity::GetBoundRect() const { return CRect(); }
void CEntity::ProcessControl() {}
void CEntity::ProcessCollision() {}
void CEntity::ProcessShift() {}
bool CEntity::TestCollision(bool) { return false; }
CColModel::CColModel() {}
CColModel::~CColModel() {}

CPhysical::CPhysical() {
    std::memset(reinterpret_cast<uint8*>(this) + sizeof(void*), 0,
                sizeof(CPhysical) - sizeof(void*));
    m_nModelIndex = -1;
    m_fMass = 1.0f;
}
CPhysical::~CPhysical() {}
CRect CPhysical::GetBoundRect() const { return CRect(); }
bool CPhysical::TestCollision(bool) { return false; }
CVector CPhysical::GetSpeed(CVector) { return m_vecMoveSpeed; }
float CPhysical::GetLightingFromCol(bool) const { return 1.0f; }
bool CPhysical::CanPhysicalBeDamaged(eWeaponType, uint8*) { return true; }

void CEntity::SetModelIndex(uint32 i) { m_nModelIndex = static_cast<int16>(i); }
void CEntity::SetModelIndexNoCreate(uint32 i) { m_nModelIndex = static_cast<int16>(i); }
bool CEntity::IsVisible() { return m_nFlags.bIsVisible; }

static CColModel g_colModel;
CColModel& CEntity::GetColModel() { return g_colModel; }

void CPlaceable::AllocateMatrix() { m_pMat = new CMatrix(); }
void CPlaceable::SetMatrix(const CMatrix& m) {
    if (!m_pMat) m_pMat = new CMatrix();
    *m_pMat = m;
}
void CSimpleTransform::UpdateMatrix(CMatrix* m) const {
    m->tx = m_translate.x; m->ty = m_translate.y; m->tz = m_translate.z;
}

CMatrix::CMatrix(const CMatrix& o) { std::memcpy(this, &o, sizeof(*this)); m_pRwMat = nullptr; }
CMatrix::~CMatrix() {}
CMatrix& CMatrix::operator=(const CMatrix& o) {
    float* d = &xx; const float* s = &o.xx;
    for (int i = 0; i < 16; i++) d[i] = s[i];
    return *this;
}
void CMatrix::SetRotateZOnly(float a) {
    float c = std::cos(a), s = std::sin(a);
    xx = c; yx = s; zx = 0; xy = -s; yy = c; zy = 0; xz = 0; yz = 0; zz = 1;
}

CVector CrossProduct(const CVector& a, const CVector& b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
CVector Multiply3x3(const CMatrix& m, const CVector& v) {
    return {m.xx * v.x + m.xy * v.y + m.xz * v.z,
            m.yx * v.x + m.yy * v.y + m.yz * v.z,
            m.zx * v.x + m.zy * v.y + m.zz * v.z};
}
CVector operator*(const CMatrix& m, const CVector& v) {
    CVector r = Multiply3x3(m, v);
    return {r.x + m.tx, r.y + m.ty, r.z + m.tz};
}
CMatrix& Invert(const CMatrix& m, CMatrix& out) { out = m; return out; }
float CGeneral::GetATanOfXY(float x, float y) { return std::atan2(x, y); }

void* CPtrNodeDoubleLink::operator new(std::size_t s) throw() { return std::malloc(s); }
void CPtrNodeDoubleLink::operator delete(void* p) { std::free(p); }

// Fake model info: only m_flags/m_pColModel/GetModelType touched.
struct FakeModelInfo : CBaseModelInfo {
    uint8 type = 1;
    CAtomicModelInfo* AsAtomicModelInfoPtr() override {
        return reinterpret_cast<CAtomicModelInfo*>(this);
    }
    uint8 GetModelType() override { return type; }
    void DeleteRwObject() override {}
    int32 GetRwModelType() override { return 0; }
    RwObject* CreateInstance() override { return nullptr; }
    RwObject* CreateInstance(RwMatrixTag*) override { return nullptr; }
};
static FakeModelInfo g_models[1100];
extern CBaseModelInfo* var_modelInfoPtrs[20000]
    __asm__("_ZN10CModelInfo16ms_modelInfoPtrsE");
CBaseModelInfo* var_modelInfoPtrs[20000];
void CBaseModelInfo::AddRef() {}
void CBaseModelInfo::RemoveRef() {}

extern CObjectInfo var_ms_aObjectInfo __asm__("_ZN11CObjectData14ms_aObjectInfoE");
CObjectInfo var_ms_aObjectInfo;

extern "C" {
void* stub_FindPlayerPed(int) __asm__("_Z13FindPlayerPedi");
void* stub_FindPlayerPed(int) { return nullptr; }
void* stub_FindPlayerVehicle(int, bool) __asm__("_Z17FindPlayerVehicleib");
void* stub_FindPlayerVehicle(int, bool) { return nullptr; }
bool stub_IsModelIndexADoor(int) __asm__("_ZN8CGarages17IsModelIndexADoorEi");
bool stub_IsModelIndexADoor(int) { return false; }
int stub_FindGarageForObject(void*) __asm__("_ZN8CGarages19FindGarageForObjectEP7CObject");
int stub_FindGarageForObject(void*) { return -1; }
bool stub_IsCarriedByRope(void*) __asm__("_ZN6CRopes15IsCarriedByRopeEP9CPhysical");
bool stub_IsCarriedByRope(void*) { return false; }
int stub_FindRope(uint64_t) __asm__("_ZN6CRopes8FindRopeEy");
int stub_FindRope(uint64_t) { return 0; }
float stub_FindPickUpHeight(void*) __asm__("_ZN6CRopes16FindPickUpHeightEP7CEntity");
float stub_FindPickUpHeight(void*) { return 2.0f; }
bool stub_ProcessBuoyancy(void*, void*, float, void*, void*)
    __asm__("_ZN9cBuoyancy15ProcessBuoyancyEP9CPhysicalfP7CVectorS3_");
bool stub_ProcessBuoyancy(void*, void*, float, void*, void*) { return false; }
float stub_GenerateLights(const void*, float*, void*)
    __asm__("_ZN12CPointLights29GenerateLightsAffectingObjectEPK7CVectorPfP7CEntity");
float stub_GenerateLights(const void*, float*, void*) { return 0.5f; }
bool stub_ProcessVerticalLine(const CVector&, float, void*, void*&,
                              bool, bool, bool, bool, bool, bool, void*)
    __asm__("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly");
bool stub_ProcessVerticalLine(const CVector&, float, void* colPoint, void*&,
                              bool, bool, bool, bool, bool, bool, void*) {
    static_cast<uint8*>(colPoint)[0x25] = 0x42;
    return true;
}
}

// Save/load capture
static uint8 g_saved[0x40];
static int g_savedSizes[4];
static int g_savedCount = 0;
extern "C" {
void stub_SaveData(void* data, int size)
    __asm__("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void stub_SaveData(void* data, int size) {
    g_savedSizes[g_savedCount++] = size;
    std::memcpy(g_saved, data, size);
}
void stub_LoadData(void* data, int size)
    __asm__("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void stub_LoadData(void* data, int size) { std::memset(data, 0xAB, size); }
void stub_SaveConstruct(void* s, void*)
    __asm__("_ZN20CObjectSaveStructure9ConstructEP7CObject");
void stub_SaveConstruct(void* s, void*) { std::memset(s, 0xCD, 0x34); }
void stub_SaveExtract(void*, void*)
    __asm__("_ZN20CObjectSaveStructure7ExtractEP7CObject");
void stub_SaveExtract(void*, void*) {}
}

// ---- pool fixture ----
struct PoolFixture {
    uint8* objects;
    int8* byteMap;
    int32 size;
    int32 firstFree;
    uint8 pad, allocating;
    PoolFixture(int32 n) : size(n), firstFree(-1), pad(0), allocating(0) {
        objects = static_cast<uint8*>(std::calloc(n, 0x220));
        byteMap = static_cast<int8*>(std::malloc(n));
        std::memset(byteMap, 0xFF, n); // all free, generation 127
        var_ms_pObjectPool = this;
    }
};

int main() {
    for (int i = 0; i < 1100; i++) {
        g_models[i].m_pColModel = &g_colModel;
        g_models[i].m_flags = 1 << 11; // atomic type 1
        var_modelInfoPtrs[i] = &g_models[i];
    }
    g_colModel.m_boxBound.m_vecMin = {-1, -1, -1};
    g_colModel.m_boxBound.m_vecMax = {1, 1, 3};
    g_colModel.m_sphereBound.m_fRadius = 2.0f;
    var_ms_aObjectInfo.fDamageMultiplier = 1.0f;

    PoolFixture pool(8);

    // Default ctor: Init ran, createdBy overwritten to 0 (quirk).
    CObject* obj = CObject::Create(500, true); // bool ignored, NoCreate
    CHECK(obj != nullptr);
    CHECK(obj->m_nModelIndex == 500);
    CHECK(obj->ObjectCreatedBy == 1); // Create path keeps Init value
    CHECK(obj->m_info.nType == 4);
    CHECK_F(obj->m_fHealth, 1000.0f);
    CHECK_F(obj->m_fOriginalAngle, -1000.0f);
    CHECK_F(obj->m_fScale, 1.0f);
    CHECK(obj->m_areaCode == 13);
    CHECK(obj->m_nObjectFlags.bWinchCanPickMeUp == 1);
    CHECK(obj->m_nObjectFlags.bLampPostCollision == 1); // atomic type 1
    CHECK(obj->m_storedCollisionLighting == 0x48);
    CHECK(obj->m_pObjectInfo == &var_ms_aObjectInfo);
    CHECK_F(obj->m_vecCOM.z, -1.0f + 4.0f * 0.2f);

    // CanBeDeleted table.
    const uint8 expect[8] = {1, 1, 0, 1, 0, 0, 0, 1};
    for (uint8 i = 0; i < 8; i++) {
        obj->ObjectCreatedBy = i;
        CHECK(obj->CanBeDeleted() == expect[i]);
    }
    obj->ObjectCreatedBy = 1;

    // Targettable round-trip.
    obj->SetObjectTargettable(1);
    CHECK(obj->CanBeTargetted() == 1);
    obj->SetObjectTargettable(0);
    CHECK(obj->CanBeTargetted() == 0);

    // Control-code list add/remove.
    obj->AddToControlCodeList();
    CHECK(var_listObjects == obj->m_pControlListNode);
    obj->RemoveFromControlCodeList();
    CHECK(var_listObjects == nullptr);
    CHECK(obj->m_pControlListNode == nullptr);

    // Lighting from below + SetupLighting gate.
    obj->GetLightingFromCollisionBelow();
    CHECK(obj->m_storedCollisionLighting == 0x42);
    CHECK(obj->SetupLighting() == false); // bLightObject clear, not scorched
    obj->m_nFlags.bLightObject = 1;
    CHECK(obj->SetupLighting() == true);
    obj->m_nPhysicalFlags.bRenderScorched = 1;
    CHECK(obj->SetupLighting() == true); // scorched first check
    obj->m_nPhysicalFlags.bRenderScorched = 0;
    obj->RemoveLighting(false); // no-op
    obj->RemoveLighting(true);

    // ObjectDamage: health reduced even with effect 0.
    obj->m_nFlags.bUsesCollision = 1;
    obj->m_nCollisionDamageEffect = 0;
    obj->ObjectDamage(100.0f, nullptr, nullptr, nullptr,
                      static_cast<eWeaponType>(10));
    CHECK_F(obj->m_fHealth, 900.0f);
    // Breakable destroy.
    obj->m_nCollisionDamageEffect = 20;
    obj->m_nFlags.bIsVisible = 1;
    obj->ObjectDamage(10000.0f, nullptr, nullptr, nullptr,
                      static_cast<eWeaponType>(10));
    CHECK_F(obj->m_fHealth, 0.0f);
    CHECK(obj->m_nFlags.bIsVisible == 0);
    CHECK(obj->m_nFlags.bIsStatic == 1);

    // TryToExplode gating.
    var_ms_aObjectInfo.bExplodes = 0;
    CHECK(obj->TryToExplode() == 0);
    var_ms_aObjectInfo.bExplodes = 1;
    obj->m_nCollisionDamageEffect = 0;
    CHECK(obj->TryToExplode() == 1);
    CHECK(obj->TryToExplode() == 0); // already exploded

    // Rope height/carried through record 0.
    obj->SetRopeHeight(7.5f);
    CHECK_F(obj->GetRopeHeight(), 7.5f);
    CHECK(obj->GetObjectCarriedWithRope() == nullptr);
    obj->ReleaseObjectCarriedWithRope();

    // Save/Load chunk sizes.
    CHECK(obj->Save() == true);
    CHECK(g_savedCount == 2 && g_savedSizes[0] == 4 && g_savedSizes[1] == 0x34);
    CHECK(obj->Load() == true);

    // SetIsStatic door angle capture + LockDoor/ResetDoorAngle.
    obj->m_nPhysicalFlags.bDoorPhysics = 1;
    obj->m_fOriginalAngle = -2000.0f;
    obj->SetIsStatic(false);
    CHECK_F(obj->m_fOriginalAngle, 0.0f); // heading 0, no matrix
    obj->m_fOriginalAngle = 0.5f;
    obj->m_nObjectFlags.bWasDoorLocked = 1;
    obj->LockDoor();
    CHECK(obj->m_nPhysicalFlags.bInfiniteMass == 1);
    CHECK(obj->m_nObjectFlags.bWasDoorLocked == 0);
    CHECK_F(obj->m_transform.m_heading, 0.5f);
    CHECK(obj->m_nFlags.bIsStatic == 1);

    // CalcCollisionSteps: pool ball speed vs sphere radius.
    obj->m_nPhysicalFlags.bDoorPhysics = 0;
    obj->m_nPhysicalFlags.bPoolBallPhysics = 1;
    obj->m_vecMoveSpeed = {0, 0, 0};
    bool a = false, b = false;
    CHECK(obj->SpecialEntityCalcCollisionSteps(a, b) == 1);
    obj->m_vecMoveSpeed = {10, 0, 0}; // 100 vs radius^2=4 -> ceil(10/2)=5
    CHECK(obj->SpecialEntityCalcCollisionSteps(a, b) == 5);
    obj->m_nPhysicalFlags.bPoolBallPhysics = 0;

    // Pool operator new/delete + handle form.
    void* slot = CObject::operator new(sizeof(CObject));
    CHECK(slot != nullptr);
    int32 idx = static_cast<int32>(
        (static_cast<uint8*>(slot) - pool.objects) / 0x220);
    CHECK(pool.byteMap[idx] >= 0); // used
    CObject::operator delete(slot);
    CHECK(pool.byteMap[idx] < 0); // free again
    void* slot2 = CObject::operator new(sizeof(CObject), (3 << 8) | 5);
    CHECK(slot2 == pool.objects + 3 * 0x220);
    CHECK((pool.byteMap[3] & 0x7F) == 5);
    CObject::operator delete(slot2);

    // DeleteAllTempObjects removes createdBy==3 only.
    CObject* temp = CObject::Create(500, false);
    temp->ObjectCreatedBy = 3;
    CObject::nNoTempObjects = 1;
    CObject::DeleteAllTempObjects();
    CHECK(CObject::nNoTempObjects == 0);

    delete obj;
    if (failures == 0)
        std::printf("test_object: all checks passed\n");
    return failures ? 1 : 0;
}
