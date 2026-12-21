// CObject reimplementation from the arm64 disassembly of the
// locked target build. Status: reversed, NOT verified on device.
// Claims TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
// Externals not yet reversed are asm-label free functions /
// variables carrying the original mangled name (address in the
// trailing comment), so placeholder classes in other repo headers
// cannot collide with them.

#include "Object.h"

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <new>

#include "../Core/General.h"
#include "../Core/Timer.h"
#include "../Maths/Maths.h" // CrossProduct, Multiply3x3, operator*

// ---- external functions (mangled name = asm label) ----
#define EXT(ret, name, mangled, args) \
    extern ret name args __asm__(mangled)

struct RpWorld;
struct ColPointBuf { uint8 bytes[0x30]; }; // CColPoint, size BELUM TERBUKTI, >= 0x26 used
struct CStoredCollPoly;
struct FxSystem_c;
struct FxPrtMult_c { float v[7]; }; // layout BELUM TERBUKTI, by-value only via pointer

EXT(int32, ext_FindGarageForObject, "_ZN8CGarages19FindGarageForObjectEP7CObject", (CObject*)); // 0x3DA730
EXT(void, ext_BuildRotatedDoorMatrix, "_ZN7CGarage22BuildRotatedDoorMatrixEP7CEntityf", (CEntity*, float)); // 0x3D955C
EXT(bool, ext_IsModelIndexADoor, "_ZN8CGarages17IsModelIndexADoorEi", (int32)); // 0x3DAB58
EXT(void, ext_ActivateDirectional, "_Z19ActivateDirectionalv", ()); // 0x6F6678
EXT(void, ext_DeActivateDirectional, "_Z21DeActivateDirectionalv", ()); // 0x6F6664
EXT(void, ext_SetAmbientColours, "_Z17SetAmbientColoursv", ()); // 0x6F6738
EXT(void, ext_SetLightColours, "_Z36SetLightColoursForPedsCarsAndObjectsf", (float)); // 0x6F6788
EXT(void, ext_WorldReplaceScorched, "_Z36WorldReplaceNormalLightsWithScorchedP7RpWorldf", (RpWorld*, float)); // 0x6F6150
EXT(void, ext_SetFxEnvMapLightMult, "_ZN14CCarFXRenderer20SetFxEnvMapLightMultEf", (float)); // 0x38B25C
EXT(float, ext_GenerateLights, "_ZN12CPointLights29GenerateLightsAffectingObjectEPK7CVectorPfP7CEntity", (const CVector*, float*, CEntity*)); // 0x6D5CF8
EXT(void, ext_RemoveLights, "_ZN12CPointLights27RemoveLightsAffectingObjectEv", ()); // 0x6D6058
EXT(void, ext_SetObjectData, "_ZN11CObjectData13SetObjectDataEiR7CObject", (int32, CObject&)); // 0x53F584
EXT(void, ext_ColStoreAddRef, "_ZN9CColStore6AddRefEi", (int32)); // 0x3A5824
EXT(void, ext_ColStoreRemoveRef, "_ZN9CColStore9RemoveRefEi", (int32)); // 0x3A5850
EXT(RpAtomic*, ext_GetFirstAtomic, "_Z14GetFirstAtomicP7RpClump", (RpClump*)); // 0x6F5070
EXT(bool, ext_IsCBPCPipelineAttached, "_ZN23CCustomBuildingRenderer22IsCBPCPipelineAttachedEP8RpAtomic", (RpAtomic*)); // 0x38B5A8
EXT(void, ext_SetMissionDoesntRequireModel, "_ZN10CStreaming28SetMissionDoesntRequireModelEi", (int32)); // 0x391ED0
EXT(void, ext_RemoveFromWaitingBrain, "_ZN11CTheScripts36RemoveFromWaitingForScriptBrainArrayEP7CEntitys", (CEntity*, int16)); // 0x3F98B8
EXT(void, ext_ClearBlipForEntity, "_ZN6CRadar18ClearBlipForEntityE9eBlipTypei", (int32, int32)); // 0x527C00
EXT(void, ext_RwTextureDestroy, "_Z16RwTextureDestroyP9RwTexture", (RwTexture*)); // 0x273E2C
EXT(void, ext_SetLinksBridgeLights, "_ZN9CPathFind20SetLinksBridgeLightsEffffb", (void*, float, float, float, float, bool)); // this = ThePaths // 0x3DF974
EXT(void, ext_FireExtinguish, "_ZN5CFire10ExtinguishEv", (CFire*)); // 0x4D31FC
EXT(void, ext_WorldAdd, "_ZN6CWorld3AddEP7CEntity", (CEntity*)); // 0x507518
EXT(void, ext_WorldRemove, "_ZN6CWorld6RemoveEP7CEntity", (CEntity*)); // 0x5073A0
EXT(bool, ext_ProcessVerticalLine, "_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly",
    (const CVector&, float, ColPointBuf&, CEntity*&, bool, bool, bool, bool, bool, bool, CStoredCollPoly*)); // 0x50A700
EXT(void, ext_TryToFreeUpWaterCreatures, "_ZN22WaterCreatureManager_c25TryToFreeUpWaterCreaturesEi", (void*, int32)); // 0x6B85B0, this = g_waterCreatureMan
EXT(bool, ext_IsCarriedByRope, "_ZN6CRopes15IsCarriedByRopeEP9CPhysical", (CPhysical*)); // 0x4FA270
EXT(int32, ext_FindRope, "_ZN6CRopes8FindRopeEy", (uint64)); // 0x4FA410
EXT(void, ext_RegisterRope, "_ZN6CRopes12RegisterRopeEyj7CVectorbhbP9CPhysicali",
    (uint64, int32, CVector, bool, uint8, bool, CPhysical*, uint32)); // 0x4F96D8, signature INFERENSI from registers
EXT(float, ext_FindPickUpHeight, "_ZN6CRopes16FindPickUpHeightEP7CEntity", (CEntity*)); // 0x4FA340
EXT(void, ext_RopeReleasePickedUp, "_ZN5CRope21ReleasePickedUpObjectEv", (void*)); // 0x4FA3CC, this = &aRopes[i]
EXT(bool, ext_ProcessBuoyancy, "_ZN9cBuoyancy15ProcessBuoyancyEP9CPhysicalfP7CVectorS3_",
    (void*, CPhysical*, float, CVector*, CVector*)); // 0x691C98, this = mod_Buoyancy; class name INFERENSI
EXT(void, ext_ReportDoorMovement, "_ZN12CAudioEngine18ReportDoorMovementEP9CPhysical", (void*, CObject*)); // 0x49B39C, this = AudioEngine
EXT(void, ext_ReportObjectDestruction, "_ZN12CAudioEngine23ReportObjectDestructionEP7CEntity", (void*, CEntity*)); // 0x49B370
EXT(CEntity*, ext_FindPlayerPed, "_Z13FindPlayerPedi", (int32)); // 0x4EFAE0
EXT(CEntity*, ext_FindPlayerVehicle, "_Z17FindPlayerVehicleib", (int32, bool)); // 0x4EFDEC
EXT(int32, ext_GetVehicleAppearance, "_ZNK8CVehicle20GetVehicleAppearanceEv", (CEntity*)); // 0x6A65DC
EXT(void*, ext_GetTaskJetPack, "_ZNK16CPedIntelligence14GetTaskJetPackEv", (void*)); // 0x5B5C94
EXT(void, ext_AddProjectile, "_ZN15CProjectileInfo13AddProjectileEP7CEntity11eWeaponType7CVectorfPS3_S1_",
    (CEntity*, uint32, CVector, float, CVector*, CEntity*)); // 0x6FE51C
EXT(CEntity*, ext_FindNearestTrain, "_ZN6CTrain16FindNearestTrainE7CVectorb", (CVector, bool)); // 0x6A4588
EXT(void, ext_BreakManAdd, "_ZN14BreakManager_c3AddEP7CObjectP5RwV3dfi",
    (void*, CObject*, CVector*, float, int32)); // 0x53B0B0, this = g_breakMan
EXT(void, ext_CreateMatFromVec, "_ZN4Fx_c16CreateMatFromVecEP11RwMatrixTagP7CVectorS3_",
    (void*, RwMatrixTag*, CVector*, CVector*)); // 0x436774, this = g_fx; class name INFERENSI
EXT(FxSystem_c*, ext_CreateFxSystemMat, "_ZN11FxManager_c14CreateFxSystemEP12FxSystemBP_cP11RwMatrixTagS3_h",
    (void*, FxSystemBP_c*, RwMatrixTag*, CVector*, uint8)); // 0x43E3A8, this = g_fxMan
EXT(FxSystem_c*, ext_CreateFxSystemVec, "_ZN11FxManager_c14CreateFxSystemEP12FxSystemBP_cP5RwV3dP11RwMatrixTagh",
    (void*, FxSystemBP_c*, CVector*, RwMatrixTag*, uint8)); // 0x43E5D4
EXT(void, ext_FxPlayAndKill, "_ZN10FxSystem_c11PlayAndKillEv", (FxSystem_c*)); // 0x43F1F8
EXT(void, ext_FxAddParticle, "_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_cfffh",
    (FxSystem_c*, CVector*, CVector*, float, FxPrtMult_c*, float, float, float, uint8)); // 0x43F3C0
EXT(void, ext_FxPrtMultCtor, "_ZN11FxPrtMult_cC2Efffffff", (FxPrtMult_c*, float, float, float, float, float, float, float)); // 0x440764
EXT(void, ext_FxPrtMultDefaultCtor, "_ZN11FxPrtMult_cC1Ev", (FxPrtMult_c*));
EXT(void, ext_AddExplosion, "_ZN10CExplosion12AddExplosionEP7CEntityS1_14eExplosionType7CVectorjhfh",
    (CEntity*, CEntity*, int32, CVector, uint32, uint8, float, uint8)); // 0x6FCFAC
EXT(void, ext_StoreShadow, "_ZN8CShadows23StoreShadowToBeRenderedEhP9RwTextureP7CVectorffffshhhfbfP15CRealTimeShadowb",
    (uint8, RwTexture*, CVector*, float, float, float, float, int16, uint8, uint8, uint8,
     float, bool, float, CRealTimeShadow*, bool)); // 0x6DDD68
EXT(void, ext_AddPermanentShadow, "_ZN8CShadows18AddPermanentShadowEhP9RwTextureP7CVectorffffshhhfjf",
    (uint8, RwTexture*, CVector*, float, float, float, float, int16, uint8, uint8, uint8,
     float, uint32, float)); // 0x6DD5C0
EXT(int32, ext_GetClumpAlpha, "_ZN18CVisibilityPlugins13GetClumpAlphaEP7RpClump", (RpClump*)); // 0x6FA290
EXT(void, ext_SetClumpAlpha, "_ZN18CVisibilityPlugins13SetClumpAlphaEP7RpClumpi", (RpClump*, int32)); // 0x6FB9C0
EXT(void, ext_RwMatrixScale, "_Z13RwMatrixScaleP11RwMatrixTagPK5RwV3d15RwOpCombineType",
    (RwMatrixTag*, const CVector*, int32)); // 0x27EA9C
EXT(void, ext_RwFrameUpdateObjects, "_Z20RwFrameUpdateObjectsP7RwFrame", (void*)); // 0x26F7B4
EXT(void, ext_SetVehicleColour, "_ZN17CVehicleModelInfo16SetVehicleColourEhhhh",
    (CBaseModelInfo*, uint8, uint8, uint8, uint8)); // 0x4604D4
EXT(void, ext_SetEditableMaterialsCB, "_ZN17CVehicleModelInfo22SetEditableMaterialsCBEP8RpAtomicPv",
    (RpAtomic*, void*)); // 0x460350
EXT(void, ext_SaveDataToWorkBuffer, "_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi", (void*, int32)); // 0x575490
EXT(void, ext_LoadDataFromWorkBuffer, "_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi", (void*, int32)); // 0x575588
EXT(void, ext_ObjectSaveConstruct, "_ZN20CObjectSaveStructure9ConstructEP7CObject", (void*, CObject*)); // 0x576540
EXT(void, ext_ObjectSaveExtract, "_ZN20CObjectSaveStructure7ExtractEP7CObject", (void*, CObject*)); // 0x57663C

#undef EXT

// ---- external globals (mangled name = asm label) ----
#define EXTV(type, name, mangled) extern type name __asm__(mangled)

EXTV(CBaseModelInfo*, ext_modelInfoPtrs[20000], "_ZN10CModelInfo16ms_modelInfoPtrsE"); // 0xB666E0
EXTV(CObjectInfo, ext_ms_aObjectInfo, "_ZN11CObjectData14ms_aObjectInfoE"); // 0xC32F18
EXTV(CPtrNodeDoubleLink*, ext_listObjectsWithControlCode, "_ZN6CWorld29ms_listObjectsWithControlCodeE"); // 0xC18348
EXTV(uint8, ext_aGarages[], "_ZN8CGarages8aGaragesE"); // 0x9825B8, stride 0xF4
EXTV(uint8, ext_aRopes[], "_ZN6CRopes6aRopesE"); // 0xBD3E50, stride 0x340
EXTV(uint8, ext_ScriptsForBrains[], "_ZN11CTheScripts16ScriptsForBrainsE"); // 0x9F613C, stride 0x14
EXTV(void*, ext_ms_pObjectPool, "_ZN6CPools14ms_pObjectPoolE"); // 0xBC3BD0
EXTV(RpWorld*, ext_SceneWorld, "Scene"); // 0xC9B370, first field is RpWorld*
EXTV(uint8, ext_TheCamera[], "TheCamera"); // 0xBBA8D0
EXTV(uint8, ext_ThePaths[], "ThePaths"); // 0x9869C0
EXTV(uint8, ext_AudioEngine[], "AudioEngine"); // 0xBB65F8
EXTV(uint8, ext_g_waterCreatureMan[], "g_waterCreatureMan"); // 0xCB4540
EXTV(uint8, ext_mod_Buoyancy[], "mod_Buoyancy"); // 0xCA6760
EXTV(uint8, ext_g_breakMan[], "g_breakMan"); // 0xC31CF0
EXTV(uint8, ext_g_fx[], "g_fx"); // 0xA062A8
EXTV(uint8, ext_g_fxMan[], "g_fxMan"); // 0xA06380
EXTV(RwTexture*, ext_gpShadowPedTex, "gpShadowPedTex"); // 0xCEB1C8
EXTV(RwTexture*, ext_gpShadowHeliTex, "gpShadowHeliTex"); // 0xCEB1D0
EXTV(uint8, ext_TimeCycleColours[], "_ZN10CTimeCycle16m_CurrentColoursE"); // 0xBD75C8
EXTV(RwTexture*, ext_ms_pRemapTexture, "_ZN17CVehicleModelInfo16ms_pRemapTextureE"); // 0xB8DAB0
EXTV(float, ext_fDNBalanceParam, "_ZN25CCustomBuildingDNPipeline17m_fDNBalanceParamE"); // 0x85EBBC

#define MI(name, addr) EXTV(uint16, name, #name) // addr
MI(MI_BUOY, 0x88624A); MI(MI_TRAFFICLIGHTS_MIAMI, 0x8861C4);
MI(MI_MLAMPPOST, 0x886260); MI(MI_SINGLESTREETLIGHTS1, 0x8861D2);
MI(MI_SINGLESTREETLIGHTS2, 0x8861D4); MI(MI_SINGLESTREETLIGHTS3, 0x8861D6);
MI(MI_DOUBLESTREETLIGHTS, 0x8861D8); MI(MI_TRAFFICLIGHTS_TWOVERTICAL, 0x8861C8);
MI(MI_TRAFFICLIGHTS_VEGAS, 0x8861C6); MI(MI_SAMSITE, 0x8862AC);
MI(MI_SAMSITE2, 0x8862AE); MI(MI_TRAINCROSSING, 0x8862B0);
MI(MI_TRAINCROSSING1, 0x8862B2); MI(MI_MAGNOCRANE, 0x8862B4);
MI(MI_CRANETROLLEY, 0x8862B6); MI(MI_QUARRYCRANE_ARM, 0x8862B8);
MI(MI_CRANE_MAGNET, 0x8862D8); MI(MI_CRANE_HARNESS, 0x8862D6);
MI(MI_MINI_MAGNET, 0x8862F8); MI(MI_WRECKING_BALL, 0x8862E6);
MI(MI_RCBOMB, 0x886270); MI(MI_IMY_SHASH_WALL, 0x8862FC);
MI(MI_GRASSPLANT, 0x8862D4); MI(MI_GRASSHOUSE, 0x8862D0);
MI(MI_FIRE_HYDRANT, 0x886210);
#undef MI
#undef EXTV

namespace {
// ---- small helpers (ponytail: no operator overloads invented
// in Vector.h from here) ----
CVector add(const CVector& a, const CVector& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
CVector sub(const CVector& a, const CVector& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
CVector scale(const CVector& a, float s) { return {a.x * s, a.y * s, a.z * s}; }
float magSqr(const CVector& a) { return a.x * a.x + a.y * a.y + a.z * a.z; }
using FlagsWord = uint32 __attribute__((may_alias));
uint32& entityFlags(CEntity* e) { return reinterpret_cast<FlagsWord&>(e->m_nFlags); }
uint32& physicalFlags(CPhysical* p) { return reinterpret_cast<FlagsWord&>(p->m_nPhysicalFlags); }
uint32& objectFlags(CObject* o) { return reinterpret_cast<FlagsWord&>(o->m_nObjectFlags); }

// RwObject type byte at +0x00 (1 = atomic, 2 = clump, TERAMATI);
// frame pointer at +0x08, frame matrix at frame + 0x20.
uint8 rwType(RwObject* o) { return *reinterpret_cast<uint8*>(o); }
void* rwFrame(RwObject* o) { return *reinterpret_cast<void**>(reinterpret_cast<uint8*>(o) + 8); }
RwMatrixTag* rwFrameMatrix(RwObject* o) {
    return reinterpret_cast<RwMatrixTag*>(static_cast<uint8*>(rwFrame(o)) + 0x20);
}

// UpdateRwMatrix pattern inlined all over the original.
void updateRwMatrix(CEntity* e) {
    if (!e->m_pRwObject)
        return;
    if (e->m_pMat)
        e->m_pMat->UpdateRwMatrix(rwFrameMatrix(e->m_pRwObject));
    else
        e->m_transform.UpdateRwMatrix(rwFrameMatrix(e->m_pRwObject));
}

// Object pool (Templates/pool.h in the original): stride 0x220,
// byteMap bit7 = free, low 7 bits = generation. Byte at +0x19 is
// set during Create allocation; name/semantics BELUM TERBUKTI.
struct ObjectPool {
    uint8* m_pObjects;   // 0x00
    int8* m_byteMap;     // 0x08
    int32 m_nSize;       // 0x10
    int32 m_nFirstFree;  // 0x14
    uint8 pad18;         // 0x18
    uint8 allocating;    // 0x19
};
ObjectPool* pool() { return static_cast<ObjectPool*>(ext_ms_pObjectPool); }
CObject* poolSlot(int32 i) {
    return reinterpret_cast<CObject*>(pool()->m_pObjects + i * 0x220);
}
int32 poolIndex(const void* ptr) {
    return static_cast<int32>((static_cast<const uint8*>(ptr) - pool()->m_pObjects) / 0x220);
}
void poolFree(void* ptr) {
    int32 i = poolIndex(ptr);
    pool()->m_byteMap[i] |= static_cast<int8>(0x80);
    if (pool()->m_nFirstFree > i)
        pool()->m_nFirstFree = i;
}

} // namespace

uint16 CObject::nNoTempObjects;
int16 CObject::nBodyCastHealth;
float CObject::fDistToNearestTree;
bool CObject::bArea51SamSiteDisabled;
bool CObject::bAircraftCarrierSamSiteDisabled;

// 0x53B828. Quirk: Init sets ObjectCreatedBy = 1, the default ctor
// then overwrites it with 0.
CObject::CObject() {
    m_pRelatedDummy = nullptr;
    Init();
    ObjectCreatedBy = 0;
}

// 0x53BC64
CObject::CObject(int32 modelIndex, bool createRwObject) {
    m_pRelatedDummy = nullptr;
    if (createRwObject)
        SetModelIndex(static_cast<uint32>(modelIndex));
    else
        SetModelIndexNoCreate(static_cast<uint32>(modelIndex));
    Init();
}

// 0x53BCC4. Quirk: m_pRelatedDummy is NOT set to dummy here; its
// value is whatever the pool slot held.
CObject::CObject(CDummyObject* dummy) {
    SetModelIndexNoCreate(static_cast<uint32>(dummy->m_nModelIndex));
    if (dummy->m_pRwObject) {
        AttachToRwObject(dummy->m_pRwObject, true);
    } else {
        if (!dummy->m_pMat) {
            dummy->AllocateMatrix();
            dummy->m_transform.UpdateMatrix(dummy->m_pMat);
        }
        SetMatrix(*dummy->m_pMat);
    }
    dummy->DetachFromRwObject();
    Init();
    m_iplIndex = dummy->m_iplIndex;
    m_areaCode = dummy->m_areaCode;
    m_nFlags.bRenderDamaged = dummy->m_nFlags.bRenderDamaged;
    if (m_pRwObject) {
        RpAtomic* atomic = rwType(m_pRwObject) == 1
            ? reinterpret_cast<RpAtomic*>(m_pRwObject)
            : ext_GetFirstAtomic(reinterpret_cast<RpClump*>(m_pRwObject));
        if (!ext_IsCBPCPipelineAttached(atomic))
            entityFlags(this) |= 0x10000000; // bLightObject
    }
}

// 0x53B868
void CObject::Init() {
    m_info.nType = 4;
    m_pObjectInfo = &ext_ms_aObjectInfo;
    m_nCollisionDamageEffect = 0;
    m_nStoredCollisionDamageEffect = 0;
    // KeepieUppyCounter untouched (quirk).
    ObjectCreatedBy = 1;
    SetIsStatic(true);
    objectFlags(this) = (objectFlags(this) & 0xFC000000u) | 0x40000u; // keep bits 26..31, bWinchCanPickMeUp

    if (m_nModelIndex != -1 && ext_modelInfoPtrs[m_nModelIndex]->m_pColModel) {
        ext_SetObjectData(m_nModelIndex, *this);
        CColModel* col = ext_modelInfoPtrs[m_nModelIndex]->m_pColModel;
        if (col->m_hasCollisionVolumes) {
            ext_ColStoreAddRef(col->m_level);
            m_nObjectFlags.bReferencedCollision = 1;
        }
        CAtomicModelInfo* atomic = ext_modelInfoPtrs[m_nModelIndex]->AsAtomicModelInfoPtr();
        if (atomic) {
            uint32 type = (atomic->m_flags & 0x7800) >> 11;
            if ((type == 1 || type == 2) && !m_nPhysicalFlags.bInfiniteMass) {
                float minZ = col->m_boxBound.m_vecMin.z;
                float maxZ = col->m_boxBound.m_vecMax.z;
                m_vecCOM.z = (maxZ - minZ) * 0.2f + minZ;
            }
        }
    }
    if (m_nPhysicalFlags.bDoorPhysics) {
        CCollisionData* data = GetColModel().m_pColData;
        if (data)
            data->m_nNoOfSpheres = 0;
    }

    m_nEndOfLifeTime = 0;
    ObjectMessage = 0;
    ObjectMessageAmount = 0;
    m_colour1 = 0;
    m_colour2 = 0; // m_colour3/m_colour4 untouched (quirk)
    m_fHealth = 1000.0f;
    m_fOriginalAngle = -10000.0f; // batch61: ctor cutscene A/B diff byte-1
    m_nParentModelIndex = -1;
    m_Garage = -1;
    LastDamagedWeaponType = -1;
    m_pFire = nullptr;

    if (m_nModelIndex == MI_BUOY)
        physicalFlags(this) |= 0x08000000; // bForceFullWaterCheck
    if (m_nModelIndex != -1 &&
        ext_modelInfoPtrs[m_nModelIndex]->GetModelType() == 4)
        entityFlags(this) |= 0x10000000; // bLightObject

    const int32 model = m_nModelIndex;
    if (model == MI_TRAFFICLIGHTS_MIAMI || model == MI_MLAMPPOST ||
        model == MI_SINGLESTREETLIGHTS1 || model == MI_SINGLESTREETLIGHTS2 ||
        model == MI_SINGLESTREETLIGHTS3 || model == MI_DOUBLESTREETLIGHTS ||
        model == MI_TRAFFICLIGHTS_TWOVERTICAL || model == MI_TRAFFICLIGHTS_VEGAS) {
        m_nObjectFlags.bLampPostCollision = 1;
    } else {
        // Original calls AsAtomicModelInfoPtr twice here (quirk).
        CAtomicModelInfo* atomic = model == -1 ? nullptr
            : ext_modelInfoPtrs[model]->AsAtomicModelInfoPtr();
        if (atomic)
            atomic = ext_modelInfoPtrs[model]->AsAtomicModelInfoPtr();
        uint32 type = atomic ? (atomic->m_flags & 0x7800) >> 11 : 0;
        m_nObjectFlags.bLampPostCollision = (type == 1 || type == 2) ? 1 : 0;
    }

    m_nObjectFlags.bCanBeTargettedByPlayer = 0;
    m_areaCode = 13;
    m_nPhysicalFlags.bNeverGoStatic = 0;
    m_remapTxdName = nullptr;
    m_pRemapTexture = nullptr;
    m_pControlListNode = nullptr;

    if (model == MI_SAMSITE || model == MI_SAMSITE2 ||
        model == MI_TRAINCROSSING || model == MI_TRAINCROSSING1 ||
        model == MI_MAGNOCRANE || model == MI_CRANETROLLEY ||
        model == MI_QUARRYCRANE_ARM || ext_IsModelIndexADoor(model))
        AddToControlCodeList();

    m_burnTimer = 0;
    m_fScale = 1.0f;
    m_storedCollisionLighting = 0x48;
    StreamedScriptBrainToLoad = -1;
    // m_burnMult untouched (quirk).
}

// 0x53BDA0 (D1/D2), D0 0x53C014 adds poolFree via operator delete.
CObject::~CObject() {
    if (m_nObjectFlags.ScriptBrainStatus != 0) {
        if (StreamedScriptBrainToLoad >= 0) {
            int16 brainModel = *reinterpret_cast<int16*>(
                ext_ScriptsForBrains + StreamedScriptBrainToLoad * 0x14);
            ext_SetMissionDoesntRequireModel(brainModel + 0x6676);
            ext_RemoveFromWaitingBrain(this, StreamedScriptBrainToLoad);
        }
        m_nObjectFlags.ScriptBrainStatus = 0;
        StreamedScriptBrainToLoad = -1;
    }
    if (m_nObjectFlags.bReferencedCollision)
        ext_ColStoreRemoveRef(ext_modelInfoPtrs[m_nModelIndex]->m_pColModel->m_level);
    int32 index = poolIndex(this);
    int32 handle = (index << 8) | static_cast<uint8>(pool()->m_byteMap[index]);
    ext_ClearBlipForEntity(3, handle);
    if (m_nParentModelIndex != -1)
        ext_modelInfoPtrs[m_nParentModelIndex]->RemoveRef();
    if (m_remapTxdName && m_pRemapTexture)
        ext_RwTextureDestroy(m_pRemapTexture);
    if (ObjectCreatedBy == 3 && nNoTempObjects != 0)
        nNoTempObjects--;
    RemoveFromControlCodeList();
    if (m_nModelIndex == MI_TRAINCROSSING1) {
        CVector pos = m_pRelatedDummy->GetPosition(); // no null check (quirk)
        ext_SetLinksBridgeLights(ext_ThePaths, pos.x - 12.0f, pos.x + 12.0f,
                                 pos.y - 12.0f, pos.y + 12.0f, false);
    }
    if (m_pFire)
        ext_FireExtinguish(m_pFire);
}

// 0x53C700. Quirk: no check for an existing node; calling twice
// leaks/orphans the old node.
void CObject::AddToControlCodeList() {
    auto* node = new CPtrNodeDoubleLink;
    node->m_pItem = this;
    node->m_pPrev = nullptr;
    node->m_pNext = ext_listObjectsWithControlCode;
    if (node->m_pNext)
        node->m_pNext->m_pPrev = node;
    ext_listObjectsWithControlCode = node;
    m_pControlListNode = node;
}

// 0x53BF98
void CObject::RemoveFromControlCodeList() {
    CPtrNodeDoubleLink* node = m_pControlListNode;
    if (!node)
        return;
    if (node->m_pNext)
        node->m_pNext->m_pPrev = node->m_pPrev;
    if (node->m_pPrev)
        node->m_pPrev->m_pNext = node->m_pNext;
    else
        ext_listObjectsWithControlCode = node->m_pNext;
    delete node;
    m_pControlListNode = nullptr;
}

// 0x53C078
void CObject::operator delete(void* ptr) { poolFree(ptr); }

// 0x53C0C0. Size ignored; scan from firstFree+1, wrap once.
void* CObject::operator new(std::size_t) throw() {
    ObjectPool* p = pool();
    int32 i = p->m_nFirstFree;
    for (int32 pass = 0; pass < 2; pass++) {
        while (++i < p->m_nSize) {
            if (p->m_byteMap[i] < 0) { // free bit set
                p->m_nFirstFree = i;
                uint8 gen = static_cast<uint8>((p->m_byteMap[i] + 1) & 0x7F);
                p->m_byteMap[i] = static_cast<int8>(gen); // used, generation++
                return p->m_pObjects + i * 0x220;
            }
        }
        i = -1;
    }
    return nullptr;
}

// 0x53C144. Quirk: the firstFree rescan has no bounds check; a
// full pool scans past the byteMap.
void* CObject::operator new(std::size_t, int32 handle) throw() {
    ObjectPool* p = pool();
    int32 i = (handle >> 8) & 0xFFFFFF;
    p->m_byteMap[i] = static_cast<int8>((p->m_byteMap[i] & 0x80) | (handle & 0x7F));
    p->m_byteMap[i] &= 0x7F; // mark used
    int32 free = 0;
    while (p->m_byteMap[free] >= 0)
        free++;
    p->m_nFirstFree = free;
    return p->m_pObjects + i * 0x220;
}

namespace {
// Create allocation pattern shared by both Create overloads.
// Quirk: if the second allocation also fails, the ctor still runs
// on nullptr in the original; reproduced as-is.
template <typename F>
CObject* createFromPool(F&& construct) {
    pool()->allocating = 1;
    void* mem = CObject::operator new(sizeof(CObject));
    if (!mem) {
        CObject::TryToFreeUpTempObjects(5);
        ext_TryToFreeUpWaterCreatures(ext_g_waterCreatureMan, 5);
        mem = CObject::operator new(sizeof(CObject));
    }
    CObject* obj = construct(mem);
    pool()->allocating = 0;
    return obj;
}
} // namespace

// 0x53C19C. Quirk: createRwObject is ignored; always NoCreate.
CObject* CObject::Create(int32 modelIndex, bool) {
    return createFromPool([&](void* mem) {
        return ::new (mem) CObject(modelIndex, false);
    });
}

// 0x53C4E4
CObject* CObject::Create(CDummyObject* dummy) {
    return createFromPool([&](void* mem) {
        return ::new (mem) CObject(dummy);
    });
}

// 0x53C3F8. Return value: DWARF says int32 but the disassembly
// leaves no meaningful value (BELUM TERBUKTI); returns count left.
int32 CObject::TryToFreeUpTempObjects(int32 count) {
    if (count < 1)
        return count;
    while (count > 0) {
        bool freed = false;
        for (int32 i = pool()->m_nSize - 1; i >= 0; i--) {
            if (pool()->m_byteMap[i] < 0)
                continue;
            CObject* obj = poolSlot(i);
            if (obj && obj->ObjectCreatedBy == 3 && !obj->IsVisible()) {
                ext_WorldRemove(obj);
                delete obj; // virtual D0
                count--;
                freed = true;
                break; // original rescans from the top
            }
        }
        if (!freed)
            break;
    }
    return count;
}

// 0x53C74C: tail-call to CEntity, skipping CPhysical.
void CObject::CreateRwObject() { CEntity::CreateRwObject(); }

// 0x53C750. Quirk: createdBy==2 yields 0x100 in the register,
// truncated to 0 by the Bool8 return.
Bool8 CObject::CanBeDeleted() {
    switch (ObjectCreatedBy) {
    case 2: case 4: case 5: case 6: return 0;
    default: return 1; // includes 3
    }
}

// 0x53C77C. No null check on dummy (quirk).
void CObject::SetRelatedDummy(CDummyObject* dummy) {
    m_pRelatedDummy = dummy;
    dummy->RegisterReference(reinterpret_cast<CEntity**>(&m_pRelatedDummy));
}

// 0x53C790
void CObject::ProcessControl() {
    CBaseModelInfo* modelInfo = ext_modelInfoPtrs[m_nModelIndex];
    // Byte at modelInfo+0x2D bit0 = m_flags bit8, name BELUM TERBUKTI.
    bool hasRwObjectForDamageModel = modelInfo->GetModelType() == 2 &&
        (modelInfo->m_flags & 0x100) && m_pRwObject != nullptr;

    if (m_fDamageImpulseMagnitude > 0.0f &&
        m_nObjectFlags.bLandedOnMovingCol && !m_pAttachToEntity &&
        m_nModelIndex != MI_CRANE_MAGNET && m_nModelIndex != MI_CRANE_HARNESS &&
        m_nModelIndex != MI_MINI_MAGNET && m_nModelIndex != MI_WRECKING_BALL &&
        !(physicalFlags(this) & 0x60) && m_pDamageEntity &&
        (m_pDamageEntity->m_nModelIndex == 0x212 ||
         m_pDamageEntity->m_nModelIndex == 0x196) &&
        !ext_IsCarriedByRope(this)) {
        if (m_nCollisionDamageEffect != 0 && m_fDamageImpulseMagnitude > 5.0f)
            ObjectDamage(m_fDamageImpulseMagnitude, &m_vecDamagePos,
                         &m_vecDamageNormal, m_pDamageEntity,
                         static_cast<eWeaponType>(49));
        if (m_vecDamageNormal.z > 0.3f) {
            m_nNoOfStaticFrames = 0;
            CVector diffPos = sub(GetPosition(), m_pDamageEntity->GetPosition());
            CVector speedDiff = sub(
                static_cast<CPhysical*>(m_pDamageEntity)->GetSpeed(diffPos),
                m_vecMoveSpeed);
            if (magSqr(speedDiff) < 0.0001f && magSqr(m_vecTurnSpeed) < 0.0001f) {
                AttachEntityToEntity(m_pDamageEntity, nullptr, nullptr);
                m_fElasticity = 0.2f;
            }
        }
    }

    m_nObjectFlags.bLandedOnMovingCol = 0;
    if (!(entityFlags(this) & 0x40014) && !(physicalFlags(this) & 0xE0)) {
        m_vecAverageMoveSpeed = scale(add(m_vecMoveSpeed, m_vecAverageMoveSpeed), 0.5f);
        m_vecAverageTurnSpeed = scale(add(m_vecTurnSpeed, m_vecAverageTurnSpeed), 0.5f);
        float threshold = CTimer::ms_fTimeStep * 0.003f;
        threshold *= threshold;
        if (magSqr(m_vecAverageMoveSpeed) < threshold &&
            magSqr(m_vecAverageTurnSpeed) < threshold) {
            if (++m_nNoOfStaticFrames >= 11 && !m_nPhysicalFlags.bNeverGoStatic) {
                m_nNoOfStaticFrames = 10;
                if (!hasRwObjectForDamageModel)
                    SetIsStatic(true);
                m_vecMoveSpeed = m_vecTurnSpeed = {0, 0, 0};
                m_vecMoveFriction = m_vecTurnFriction = {0, 0, 0};
                return;
            }
        } else {
            m_nNoOfStaticFrames = 0;
        }
    }
    if (!(entityFlags(this) & 0x40004))
        CPhysical::ProcessControl();
    if (hasRwObjectForDamageModel)
        SetIsStatic(false);

    CVector moveForce, turnForce;
    if (ext_ProcessBuoyancy(ext_mod_Buoyancy, this, m_fBuoyancyConstant,
                            &turnForce, &moveForce)) {
        physicalFlags(this) |= 0x08000100; // bIsInWater | bForceFullWaterCheck
        SetIsStatic(false);
        ApplyMoveForce(moveForce);
        ApplyTurnForce(moveForce, turnForce);
        float damp = std::pow(0.97f, CTimer::ms_fTimeStep);
        m_vecMoveSpeed = scale(m_vecMoveSpeed, damp);
        m_vecTurnSpeed = scale(m_vecTurnSpeed, damp);
    } else if (m_nModelIndex != MI_BUOY) {
        m_nPhysicalFlags.bForceFullWaterCheck = 0;
    }

    if (m_pObjectInfo->bExplodes && m_nObjectFlags.bHasExploded &&
        m_nFlags.bIsVisible && (std::rand() & 31) == 10) {
        entityFlags(this) &= ~0x82u; // bCollisionProcessed | bIsVisible
        m_nPhysicalFlags.bDoGravity = 0;
        m_nPhysicalFlags.bIgnoresExplosions = 1;
        m_vecMoveSpeed = {0, 0, 0};
        DeleteRwObject();
    }

    if (m_nModelIndex == MI_RCBOMB) {
        // m_pMat dereferenced without null check (quirk).
        ApplyTurnForce(scale(m_vecMoveSpeed, m_fTurnMass * -0.05f),
                       {-m_pMat->xy, -m_pMat->yy, -m_pMat->zy});
        m_vecMoveSpeed = scale(m_vecMoveSpeed,
            std::pow(1.0f - 0.2f * magSqr(m_vecMoveSpeed), CTimer::ms_fTimeStep));
    }

    if (m_nFlags.bIsBIGBuilding)
        m_nFlags.bIsInSafePosition = 1;

    if (m_nPhysicalFlags.bDoorPhysics && m_fOriginalAngle > -1000.0f) {
        float heading = m_pMat ? std::atan2(-m_pMat->xy, m_pMat->yy)
                               : m_transform.m_heading;
        const float pi = 3.1415927410125732f;
        if (heading > m_fOriginalAngle + pi)
            heading -= 2.0f * pi;
        else if (heading < m_fOriginalAngle - pi)
            heading += 2.0f * pi; // single adjustment only (quirk)
        float diff = m_fOriginalAngle - heading;
        if (std::fabs(diff) > 0.5235987901687622f)
            m_nObjectFlags.bDoorOpenedEnough = 1;
        if (diff > 0.3f || diff < -0.3f ||
            (diff > 0.0f && m_vecTurnSpeed.z < 0.02f) ||
            (diff < 0.0f && m_vecTurnSpeed.z > -0.02f))
            m_vecTurnSpeed.z += diff * 0.002f * CTimer::ms_fTimeStep;
        if (diff != 0.0f && m_nObjectFlags.bWasDoorLocked)
            ext_ReportDoorMovement(ext_AudioEngine, this);
        if (std::fabs(diff) < 0.01f && !(entityFlags(this) & 0x40014) &&
            (m_nObjectFlags.bWasDoorLocked || std::fabs(m_vecTurnSpeed.z) < 0.01f)) {
            SetIsStatic(true);
            m_vecMoveSpeed = m_vecTurnSpeed = {0, 0, 0};
            m_vecMoveFriction = m_vecTurnFriction = {0, 0, 0};
            if (m_nObjectFlags.bWasDoorLocked && m_nObjectFlags.bDoorOpenedEnough)
                LockDoor();
        }
    }
}

namespace {
// Shared destroy tail of ObjectDamage/ObjectFireDamage.
void destroyObject(CObject* obj, bool shattered) {
    uint32 flags = entityFlags(obj);
    entityFlags(obj) = flags & ~0x82u;
    if (!(flags & 0x40004))
        obj->RemoveFromMovingList();
    obj->m_nFlags.bIsStatic = 1;
    obj->m_nPhysicalFlags.bIgnoresExplosions = 1;
    obj->m_vecMoveSpeed = obj->m_vecTurnSpeed = {0, 0, 0};
    if (shattered)
        obj->m_nObjectFlags.bHasBeenShattered = 1;
    obj->DeleteRwObject();
}

// FX spawn shared by ObjectDamage (sentinel path) and Explode.
void spawnObjectFx(CObject* obj) {
    CMatrix mat = *obj->m_pMat; // no null check (quirk)
    CVector fxPos = add(obj->GetPosition(),
                        Multiply3x3(mat, obj->m_pObjectInfo->vecFxOffset));
    FxSystem_c* fx = ext_CreateFxSystemVec(ext_g_fxMan,
        obj->m_pObjectInfo->pFxSystemBP, &fxPos, nullptr, 0);
    if (fx)
        ext_FxPlayAndKill(fx);
}
} // namespace

// 0x53CF40
void CObject::ObjectDamage(float damage, CVector* pos, CVector* normal,
                           CEntity* attacker, eWeaponType weapon) {
    if (!m_nFlags.bUsesCollision)
        return;
    if (attacker && weapon == 55 && attacker->m_info.nType == 2)
        weapon = static_cast<eWeaponType>(50);
    if (!CanPhysicalBeDamaged(weapon, nullptr))
        return;
    // Health is reduced before the damage-effect check (quirk).
    float scaled = m_pObjectInfo->fDamageMultiplier * damage;
    m_fHealth = std::fmax(m_fHealth - scaled, 0.0f);
    if (m_nCollisionDamageEffect == 0)
        return;
    if (m_nPhysicalFlags.bOnlyDamagedByPlayer &&
        attacker != ext_FindPlayerPed(-1) &&
        attacker != ext_FindPlayerVehicle(-1, false))
        return;
    if (m_nModelIndex == MI_IMY_SHASH_WALL) {
        if (!attacker)
            return;
        if (attacker->m_info.nType == 3) {
            // Ped fields at +0x585/+0x708: names BELUM TERBUKTI.
            uint8* ped = reinterpret_cast<uint8*>(attacker);
            if (!(ped[0x585] & 1))
                return;
            CEntity* vehicle = *reinterpret_cast<CEntity**>(ped + 0x708);
            if (!vehicle || vehicle->m_nModelIndex != 0x259)
                return;
        } else if (attacker->m_info.nType == 2) {
            if (attacker->m_nModelIndex != 0x259)
                return;
        } else {
            return;
        }
    } else if (attacker && attacker->m_nModelIndex == 0x212) {
        return;
    }
    LastDamagedWeaponType = static_cast<int8>(weapon);

    bool destroyed = false;
    if (scaled > 150.0f || m_fHealth == 0.0f) {
        switch (m_nCollisionDamageEffect) {
        case 200: case 202: {
            CVector vec = m_pObjectInfo->vecBreak;
            ext_BreakManAdd(ext_g_breakMan, this, &vec,
                            m_pObjectInfo->fBreakArg,
                            scaled > m_pObjectInfo->fBreakThreshold * 150.0f);
            destroyObject(this, true);
            destroyed = true;
            break;
        }
        case 20:
            destroyObject(this, false);
            destroyed = true;
            break;
        case 21:
            if (m_nFlags.bRenderDamaged) {
                destroyObject(this, false);
                destroyed = true;
            } else {
                DeleteRwObject();
                m_nFlags.bRenderDamaged = 1;
            }
            break;
        case 1:
            if (!m_nFlags.bRenderDamaged) {
                DeleteRwObject();
                destroyed = true;
            }
            m_nFlags.bRenderDamaged = 1;
            break;
        default:
            break;
        }
    }
    if (!(entityFlags(this) & 0x81))
        m_fHealth = 0.0f;
    if (destroyed) {
        if (m_pObjectInfo->bExplodes && !m_nObjectFlags.bHasExploded) {
            m_nObjectFlags.bHasExploded = 1;
            Explode();
        }
        ext_ReportObjectDestruction(ext_AudioEngine, this);
    }

    uint8 fxType = m_pObjectInfo->nFxType;
    bool doFx = fxType == 3 || (fxType == 2 && destroyed) ||
                (fxType == 1 && !destroyed && damage > 30.0f);
    if (!doFx)
        return;
    if (m_pObjectInfo->vecFxOffset.x < -500.0f) {
        if (!pos)
            return;
        alignas(16) uint8 matBuf[0x40]; // RwMatrixTag, layout opaque
        auto* mat = reinterpret_cast<RwMatrixTag*>(matBuf);
        ext_CreateMatFromVec(ext_g_fx, mat, pos, normal);
        FxSystem_c* fx = ext_CreateFxSystemMat(ext_g_fxMan,
            m_pObjectInfo->pFxSystemBP, mat, nullptr, 0);
        if (fx)
            ext_FxPlayAndKill(fx);
    } else {
        spawnObjectFx(this);
    }
}

// 0x53D418
void CObject::LockDoor() {
    physicalFlags(this) |= 0xC; // bInfiniteMass | bInfiniteMassFixed
    m_nObjectFlags.bWasDoorLocked = 0;
    ResetDoorAngle();
}

// 0x53D434
void CObject::ProcessControlLogic() {
    const int32 model = m_nModelIndex;
    if (model == MI_SAMSITE || model == MI_SAMSITE2)
        ProcessSamSiteBehaviour();
    if (model == MI_TRAINCROSSING || model == MI_TRAINCROSSING1)
        ProcessTrainCrossingBehaviour();
    if (model == MI_MAGNOCRANE || model == MI_CRANETROLLEY ||
        model == MI_QUARRYCRANE_ARM) {
        int32 ropeIndex = ext_FindRope(reinterpret_cast<uint64>(this));
        uint32 segmentCount = 0;
        float zOffset = 0.0f;
        if (ropeIndex >= 0) {
            uint8* rope = ext_aRopes + ropeIndex * 0x340;
            // Rope fields +0x30C/+0x310/+0x330: names BELUM TERBUKTI.
            float f330 = *reinterpret_cast<float*>(rope + 0x330);
            float f310 = *reinterpret_cast<float*>(rope + 0x310);
            float f30C = *reinterpret_cast<float*>(rope + 0x30C);
            segmentCount = static_cast<uint32>(f330 * 32.0f);
            zOffset = f310 * static_cast<float>(static_cast<int32>(f330 * 32.0f)) -
                      f330 * f30C;
        }
        CVector vec{0, 0, 0};
        int32 type;
        if (model == MI_MAGNOCRANE) {
            // Bit patterns TERAMATI: y 0x42128F5C, z 0xBFD851EC.
            vec = {0, 37.13999938964844f, -0.8450000286102295f};
            type = 4;
        } else if (model == MI_CRANETROLLEY) {
            type = GetPosition().x < 0.0f ? 5 : 7;
        } else {
            vec = {0, 0, 59.0f};
            type = 6;
        }
        CVector worldVec = *m_pMat * vec; // no null check (quirk)
        worldVec.z += zOffset;
        ext_RegisterRope(reinterpret_cast<uint64>(this), type, worldVec, false,
                         static_cast<uint8>(segmentCount), true, this, 20000);
    }
    if (ext_IsModelIndexADoor(model))
        ProcessGarageDoorBehaviour();
}

// 0x53D640
void CObject::ProcessSamSiteBehaviour() {
    if (m_nObjectFlags.bHasBeenShattered)
        return;
    CVector pos = GetPosition();
    if (pos.x < -1000.0f) {
        if (bAircraftCarrierSamSiteDisabled)
            return;
    } else if (bArea51SamSiteDisabled) {
        return;
    }
    float angle = CGeneral::GetATanOfXY(m_pMat->xy, m_pMat->yy);
    const float pi = 3.1415927410125732f;

    CEntity* target = nullptr;
    CEntity* vehicle = ext_FindPlayerVehicle(-1, false);
    if (vehicle) {
        int32 appearance = ext_GetVehicleAppearance(vehicle);
        if (appearance == 2 || appearance == 1)
            target = vehicle;
    }
    if (!target) {
        CEntity* ped = ext_FindPlayerPed(-1);
        if (ped) {
            // Ped intelligence pointer at +0x538 (TERAMATI offset).
            void* intelligence = *reinterpret_cast<void**>(
                reinterpret_cast<uint8*>(ped) + 0x538);
            if (intelligence && ext_GetTaskJetPack(intelligence))
                target = ped;
        }
    }
    bool idle = !target;
    CVector targetPos{0, 0, 0};
    if (target) {
        targetPos = target->GetPosition();
        // Quirk: target y > 2100 is an idle gate, not a distance.
        if (targetPos.z < pos.z - 2.0f || targetPos.y > 2100.0f)
            idle = true;
    }
    if (idle) {
        angle += CTimer::ms_fTimeStep * 0.005f;
        m_pMat->SetRotateZOnly(angle - pi / 2.0f);
        updateRwMatrix(this);
        UpdateRwFrame();
        return;
    }
    float desired = CGeneral::GetATanOfXY(targetPos.x - pos.x, targetPos.y - pos.y);
    float diff = desired - angle;
    while (diff > pi)
        diff -= 2.0f * pi;
    while (diff < -pi)
        diff += 2.0f * pi;
    float step = CTimer::ms_fTimeStep * 0.05f;
    if (std::fabs(diff) > step)
        angle += diff > 0.0f ? step : -step;
    else
        angle = desired;
    m_pMat->SetRotateZOnly(angle - pi / 2.0f);
    updateRwMatrix(this);
    UpdateRwFrame();

    float dx = targetPos.x - pos.x, dy = targetPos.y - pos.y;
    if (std::sqrt(dx * dx + dy * dy) < 120.0f && std::fabs(diff) < 0.1f &&
        CTimer::m_snTimeInMilliseconds / 1000 !=
            CTimer::m_snPreviousTimeInMilliseconds / 1000) {
        CVector direction{m_pMat->xy + m_pMat->xz, m_pMat->yy + m_pMat->yz,
                          m_pMat->zy + m_pMat->zz};
        CVector projectilePos = *m_pMat * CVector{0, 2, 4};
        ext_AddProjectile(this, 20, projectilePos, 0.0f, &direction, target);
    }
}

// 0x53E91C. `this` unused in the original.
void CObject::SetMatrixForTrainCrossing(CMatrix* matrix, float angle) {
    CVector cross = CrossProduct(CVector{0, 0, 1},
                                 CVector{matrix->xx, matrix->yx, matrix->zx});
    CVector newY = add(scale(cross, std::cos(angle)),
                       CVector{0, 0, std::sin(angle)});
    CVector newZ = CrossProduct(CVector{matrix->xx, matrix->yx, matrix->zx}, newY);
    matrix->xy = newY.x; matrix->yy = newY.y; matrix->zy = newY.z;
    matrix->xz = newZ.x; matrix->yz = newZ.y; matrix->zz = newZ.z;
}

// 0x53D998
void CObject::ProcessTrainCrossingBehaviour() {
    if (!((CTimer::m_FrameCounter + RandomSeed) & 16)) {
        bool wasNearby = m_nObjectFlags.bTrainNearby;
        CEntity* train = ext_FindNearestTrain(GetPosition(), true);
        m_nObjectFlags.bTrainNearby = 0;
        if (train) {
            CVector pos = GetPosition(), trainPos = train->GetPosition();
            float dx = trainPos.x - pos.x, dy = trainPos.y - pos.y;
            if (std::sqrt(dx * dx + dy * dy) < 120.0f)
                m_nObjectFlags.bTrainNearby = 1;
        }
        if (m_nModelIndex == MI_TRAINCROSSING1 &&
            wasNearby != static_cast<bool>(m_nObjectFlags.bTrainNearby)) {
            CVector dummyPos = m_pRelatedDummy->GetPosition(); // no null check
            ext_SetLinksBridgeLights(ext_ThePaths, dummyPos.x - 12.0f,
                dummyPos.x + 12.0f, dummyPos.y - 12.0f, dummyPos.y + 12.0f,
                static_cast<bool>(m_nObjectFlags.bTrainNearby));
        }
    }
    if (m_nModelIndex != MI_TRAINCROSSING1) {
        float angle = std::acos(m_pMat->zz);
        if (m_nObjectFlags.bTrainNearby) {
            angle -= CTimer::ms_fTimeStep * 0.005f;
            if (angle < 0.0f)
                angle = 0.0f;
        } else {
            angle += CTimer::ms_fTimeStep * 0.005f;
            if (angle > 1.3508849f)
                angle = 1.3508849f;
        }
        SetMatrixForTrainCrossing(m_pMat, angle);
        updateRwMatrix(this);
        UpdateRwFrame();
    }
}

// 0x53DC2C
void CObject::DoBurnEffect() {
    CColModel& col = GetColModel();
    CVector min = col.m_boxBound.m_vecMin, max = col.m_boxBound.m_vecMax;
    int32 count = static_cast<int32>(m_burnMult *
        ((max.x - min.x) * (max.y - min.y) * (max.z - min.z)) / 20.0f);
    if (count < 1)
        return;
    for (int32 i = 0; i < count; i++) {
        auto rnd = [] { return std::rand() * 4.656612873e-10f; };
        CVector local{min.x + (max.x - min.x) * rnd(),
                      min.y + (max.y - min.y) * rnd(),
                      min.z + (max.z - min.z) * rnd()};
        CVector world = *m_pMat * local; // no null check (quirk)
        FxPrtMult_c mult;
        // Orig calls the default ctor first, then the 7-float
        // ctor (TERAMATI disasm ab39a4ce 0x53DD40/0x53DD64).
        ext_FxPrtMultDefaultCtor(&mult);
        ext_FxPrtMultCtor(&mult, 0, 0, 0, 1, 1, 1, 0.4f);
        CVector velocity{0, 0, 0.02f}; // orig w21=0x3CA3D70A (0x53DCD4)
        FxSystem_c* system = *reinterpret_cast<FxSystem_c**>(ext_g_fx + 0x48);
        ext_FxAddParticle(system, &world, &velocity, 0.0f, &mult,
                          -1.0f, 1.2f, 0.6f, 0);
    }
}

// 0x53DDD4
void CObject::GetLightingFromCollisionBelow() {
    ColPointBuf colPoint;
    CEntity* entity = nullptr;
    CVector pos = GetPosition();
    if (ext_ProcessVerticalLine(pos, -1000.0f, colPoint, entity,
                                true, false, false, false, false, true, nullptr))
        // Lighting byte at CColPoint +0x25 (TERAMATI offset; the
        // local above is only sized by the callee's writes).
        m_storedCollisionLighting =
            reinterpret_cast<uint8*>(&colPoint)[0x25];
}

// 0x53DE48
void CObject::PreRender() {
    if (m_nObjectFlags.bCalculateLighting)
        GetLightingFromCollisionBelow();
    if (static_cast<uint32>(m_burnTimer) > CTimer::m_snTimeInMilliseconds)
        DoBurnEffect();
    if (m_nModelIndex == 1265 || m_nModelIndex == 1230) {
        // Camera position via TheCamera placeable part (TERAMATI).
        CVector camPos = reinterpret_cast<CEntity*>(ext_TheCamera)->GetPosition();
        CVector pos = GetPosition();
        if (std::sqrt(magSqr(sub(camPos, pos))) < 50.0f) {
            uint16 intensity = *reinterpret_cast<uint16*>(ext_TimeCycleColours + 0x48);
            ext_StoreShadow(1, ext_gpShadowPedTex, &pos, 0.6f, 0, 0, -0.6f,
                            static_cast<int16>(intensity),
                            static_cast<uint8>(intensity),
                            static_cast<uint8>(intensity),
                            static_cast<uint8>(intensity),
                            20.0f, false, 1.0f, nullptr, false);
        }
    }
    if (!m_pAttachToEntity) {
        float day = (m_storedCollisionLighting & 0xF) * 0.5f / 15.0f;
        float night = (m_storedCollisionLighting >> 4) * 0.5f / 15.0f;
        m_lightingFromCollision =
            day + ext_fDNBalanceParam * (night - day);
    }
    if (m_pRwObject && rwType(m_pRwObject) == 2 && m_nObjectFlags.bFadeOut) {
        int32 alpha = ext_GetClumpAlpha(reinterpret_cast<RpClump*>(m_pRwObject)) - 16;
        ext_SetClumpAlpha(reinterpret_cast<RpClump*>(m_pRwObject),
                          alpha < 0 ? 0 : alpha);
    }
    CEntity::PreRender();
    if (m_fScale != 1.0f || m_nObjectFlags.bScaled) {
        CVector scaleVec{m_fScale, m_fScale, m_fScale};
        updateRwMatrix(this);
        // Original dereferences the frame even if m_pRwObject is
        // null on this path (quirk, kept).
        ext_RwMatrixScale(rwFrameMatrix(m_pRwObject), &scaleVec, 1);
        ext_RwFrameUpdateObjects(rwFrame(m_pRwObject));
        m_nObjectFlags.bScaled = 0;
    }
    if (m_pRwObject && rwType(m_pRwObject) == 2)
        UpdateRpHAnim();
}

// 0x53E0F0
void CObject::Render() {
    if (m_nObjectFlags.bDoPreRenderButDontRender)
        return;
    if (m_nParentModelIndex != -1 && m_nObjectFlags.bParentIsACar &&
        ObjectCreatedBy == 3) {
        ext_ms_pRemapTexture = m_pRemapTexture;
        ext_SetVehicleColour(ext_modelInfoPtrs[m_nParentModelIndex],
                             m_colour1, m_colour2, m_colour3, m_colour4);
        if (rwType(m_pRwObject) == 1) {
            // Function-local static in the original (0xC32718).
            static void* gStoredMaterials = nullptr;
            void* arg = &gStoredMaterials;
            ext_SetEditableMaterialsCB(
                reinterpret_cast<RpAtomic*>(m_pRwObject), &arg);
        }
    }
    CEntity::Render();
}

// 0x53E18C
void CObject::SpecialEntityPreCollisionStuff(CPhysical* physical, bool applySpeed,
                                             bool& collided, bool& state1,
                                             bool& state2, bool& state3) {
    auto tail = [&] {
        if (!state1 && (applySpeed || m_nFlags.bIsStuck))
            state3 = true;
    };
    if (m_pNOCollisionVehicle == physical ||
        physical->m_pNOCollisionVehicle == this) {
        state1 = true;
        return;
    }
    if (m_pAttachToEntity == physical ||
        physical->m_pAttachToEntity == this ||
        (m_pAttachToEntity &&
         m_pAttachToEntity == physical->m_pAttachToEntity)) {
        collided = true;
        tail();
        return;
    }
    uint32 flags = physicalFlags(this);
    if ((flags & 0x82) == 0x80 && !physical->m_nPhysicalFlags.bPoolBallPhysics) {
        collided = true; // pool ball without gravity vs non-pool-ball
        tail();
        return;
    }
    if (m_nPhysicalFlags.bPoolBallPhysics) {
        if (applySpeed || m_nFlags.bIsStuck || physical->m_nFlags.bIsStuck)
            state3 = true;
        tail();
        return;
    }
    if (flags & 0x60) { // door/hanging physics
        if (applySpeed || m_nFlags.bIsStuck) {
            collided = true;
        } else if (physical->m_nFlags.bIsStuck) {
            if (physical->m_nFlags.bHasHitWall)
                state2 = true;
            else
                state3 = true;
        }
        tail();
        return;
    }
    if (m_nObjectFlags.bLampPostCollision &&
        (m_pMat->zz < 0.66f || m_nFlags.bIsStuck) &&
        (physical->m_info.nType & 6) == 2) {
        state1 = true;
        if (physical->m_info.nType == 2)
            m_pNOCollisionVehicle = physical;
        tail();
        return;
    }
    if (physical->m_info.nType == 2) { // vehicle
        if (m_nModelIndex >= 374 && m_nModelIndex <= 381) {
            collided = true;
            tail();
            return;
        }
        if (ObjectCreatedBy != 3 && !m_nObjectFlags.bHasExploded &&
            (entityFlags(this) & 0x40004)) {
            tail();
            return;
        }
        int32 otherModel = physical->m_nModelIndex;
        if (otherModel == 406 || otherModel == 530 || otherModel == 486) {
            if (applySpeed || m_nFlags.bIsStuck || physical->m_nFlags.bIsStuck)
                state3 = true;
            tail();
            return;
        }
        if (m_nCollisionDamageEffect > 19) {
            tail();
            return;
        }
        CColModel& col = GetColModel();
        if (col.m_boxBound.m_vecMax.x >= 1.0f ||
            col.m_boxBound.m_vecMax.y >= 1.0f ||
            col.m_boxBound.m_vecMax.z >= 1.0f) {
            tail();
            return;
        }
        // Quirk: full matrix multiply (with translation) of the
        // bounding-box extent.
        CVector vec = *m_pMat * sub(col.m_boxBound.m_vecMax, col.m_boxBound.m_vecMin);
        if (vec.z < physical->GetPosition().z) {
            state1 = true;
            m_pNOCollisionVehicle = physical;
        } else {
            CMatrix inv;
            Invert(*physical->m_pMat, inv);
            vec = inv * vec;
            if (vec.z < 0.0f) {
                state1 = true;
                m_pNOCollisionVehicle = physical;
            }
        }
        tail();
        return;
    }
    if (m_nModelIndex == 342 && physical->m_info.nType == 3 &&
        m_pMat->tz < physical->m_pMat->tz) {
        collided = true;
        tail();
        return;
    }
    if (physical->m_info.nType == 4) { // other object
        auto* other = static_cast<CObject*>(physical);
        if (other->m_pObjectInfo->field14 > 0.0f && !m_pAttachToEntity &&
            (physicalFlags(physical) & 0xC) != 4 &&
            m_fMass < physical->m_fMass * 10.0f)
            state2 = true;
    }
    tail();
}

// 0x53E4DC. Both bool refs unused in the original.
uint8 CObject::SpecialEntityCalcCollisionSteps(bool&, bool&) {
    auto stepsFor = [](float speedSqrTimesStepSqr, float divisor) {
        return static_cast<uint8>(std::ceil(
            std::sqrt(speedSqrTimesStepSqr) / divisor));
    };
    float timeStep = CTimer::ms_fTimeStep;
    if (m_nPhysicalFlags.bPoolBallPhysics || m_pObjectInfo->field1D == 5) {
        float radius = ext_modelInfoPtrs[m_nModelIndex]->m_pColModel
                           ->m_sphereBound.m_fRadius;
        float v = magSqr(m_vecMoveSpeed) * timeStep * timeStep;
        if (v < radius * radius)
            return 1;
        return stepsFor(v, radius);
    }
    if (m_nPhysicalFlags.bDoorPhysics) {
        CColModel& col = GetColModel();
        float extent = std::fmax(col.m_boxBound.m_vecMax.x,
                                 col.m_boxBound.m_vecMax.y);
        float negExtent = -std::fmin(col.m_boxBound.m_vecMin.x,
                                     col.m_boxBound.m_vecMin.y);
        if (extent < negExtent)
            extent = negExtent;
        float v = std::fabs(m_vecTurnSpeed.z * extent);
        if (v <= 0.1f)
            return 1;
        // Quirk: sqrt of the unsquared value (TERAMATI).
        return static_cast<uint8>(std::ceil(std::sqrt(v) / 0.1f));
    }
    if (m_nPhysicalFlags.bHangingPhysics) {
        CVector point = Multiply3x3(*m_pMat, GetColModel().m_boxBound.m_vecMin);
        float v = magSqr(GetSpeed(point)) * timeStep * timeStep;
        if (v < 0.0225f)
            return 1;
        return stepsFor(v, 0.15f);
    }
    if (ObjectCreatedBy == 3 && !m_nObjectFlags.bHasExploded)
        return 1;
    if (m_pObjectInfo->field1D == 1) {
        CColModel& col = GetColModel();
        CVector top = Multiply3x3(*m_pMat, CVector{0, 0, col.m_boxBound.m_vecMax.z});
        CVector bottom = Multiply3x3(*m_pMat, CVector{0, 0, col.m_boxBound.m_vecMin.z});
        CVector speedTop = GetSpeed(top), speedBottom = GetSpeed(bottom);
        const CVector& faster = magSqr(speedTop) > magSqr(speedBottom)
            ? speedTop : speedBottom;
        float v = magSqr(faster) * timeStep * timeStep;
        if (v < 0.09f)
            return 1;
        return stepsFor(v, 0.3f);
    }
    if (m_nObjectFlags.bHasExploded || m_pObjectInfo->field1D == 4 ||
        m_pObjectInfo->field1D == 2) {
        CColModel& col = GetColModel();
        CVector extent = sub(col.m_boxBound.m_vecMax, col.m_boxBound.m_vecMin);
        float minExtent = std::fmin(extent.x, std::fmin(extent.y, extent.z)) * 0.5f;
        float v = magSqr(m_vecMoveSpeed) * timeStep * timeStep;
        if (v < minExtent * minExtent)
            return 1;
        float steps = std::ceil(std::sqrt(v) / minExtent);
        return static_cast<uint8>(std::fmin(steps, 255.0f));
    }
    float v = magSqr(m_vecMoveSpeed) * timeStep * timeStep;
    if (v < 0.09f)
        return 1;
    return stepsFor(v, 0.3f);
}

// 0x53E8A8
void CObject::SetIsStatic(bool isStatic) {
    m_nFlags.bIsStatic = isStatic ? 1 : 0;
    if (m_nPhysicalFlags.bDoorPhysics && !isStatic &&
        m_fOriginalAngle < -1000.0f)
        m_fOriginalAngle = m_pMat ? std::atan2(-m_pMat->xy, m_pMat->yy)
                                  : m_transform.m_heading;
    m_nPhysicalFlags.bDoorHitEndStop = 0;
}

// 0x53E9DC
Bool8 CObject::TryToExplode() {
    if (!m_pObjectInfo->bExplodes || m_nObjectFlags.bHasExploded)
        return 0;
    m_nObjectFlags.bHasExploded = 1;
    Explode();
    return 1;
}

// 0x53EA24
void CObject::Explode() {
    CVector pos = GetPosition();
    pos.z += 0.5f;
    ext_AddExplosion(this, ext_FindPlayerPed(-1), 9, pos, 100, 1, -1.0f, 0);
    if ((m_nCollisionDamageEffect | 2) == 202) { // 200 or 202
        pos.z -= 1.0f;
        CVector normal{0, 0, 1};
        ObjectDamage(10000.0f, &pos, &normal, this,
                     static_cast<eWeaponType>(51));
    } else if (!m_nPhysicalFlags.bInfiniteMass) {
        m_vecMoveSpeed.z += 0.5f;
        m_vecMoveSpeed.x += ((std::rand() & 0xFF) - 128) * 0.0002f;
        m_vecMoveSpeed.y += ((std::rand() & 0xFF) - 128) * 0.0002f;
        if (entityFlags(this) & 0x40004) {
            SetIsStatic(false);
            AddToMovingList();
        }
    }
    if (m_pObjectInfo->nFxType == 2)
        spawnObjectFx(this);
}

// 0x53EC34. Only grass plant/house models take fire damage.
void CObject::ObjectFireDamage(float damage, CEntity* attacker) {
    if (m_nModelIndex != MI_GRASSPLANT && m_nModelIndex != MI_GRASSHOUSE)
        return;
    m_fHealth = std::fmax(m_fHealth - damage, 0.0f);
    if (m_nCollisionDamageEffect == 0)
        return;
    if (m_nPhysicalFlags.bOnlyDamagedByPlayer &&
        attacker != ext_FindPlayerPed(-1) &&
        attacker != ext_FindPlayerVehicle(-1, false))
        return;
    if (m_nModelIndex == MI_GRASSPLANT) {
        m_burnTimer = static_cast<int32>(CTimer::m_snTimeInMilliseconds + 3000);
        m_burnMult = 1.0f + m_fHealth / -2000.0f;
        if (m_fHealth != 0.0f)
            return;
    } else if (m_fHealth != 0.0f) {
        return;
    }
    m_burnTimer = 0;
    if (m_nCollisionDamageEffect == 202 || m_nCollisionDamageEffect == 200) {
        if (!m_nObjectFlags.bHasBeenShattered)
            ext_ReportObjectDestruction(ext_AudioEngine, this);
        CVector vec = m_pObjectInfo->vecBreak;
        ext_BreakManAdd(ext_g_breakMan, this, &vec, m_pObjectInfo->fBreakArg, 1);
        destroyObject(this, true);
    } else if (m_nCollisionDamageEffect == 1 && !m_nFlags.bRenderDamaged) {
        m_nFlags.bRenderDamaged = 1;
        DeleteRwObject();
        CVector pos = GetPosition();
        ext_AddPermanentShadow(1, ext_gpShadowHeliTex, &pos, 3.0f, 0, 0, -3.0f,
                               200, 0, 0, 0, 10.0f, 30000, 1.0f);
    }
}

// 0x53EE90
void CObject::SetObjectTargettable(uint8 targettable) {
    m_nObjectFlags.bCanBeTargettedByPlayer = targettable & 1;
}

// 0x53EEA4
Bool8 CObject::CanBeTargetted() {
    return m_nObjectFlags.bCanBeTargettedByPlayer;
}

// 0x53EEB0
void CObject::RefModelInfo(int32 modelIndex) {
    m_nParentModelIndex = static_cast<int16>(modelIndex);
    ext_modelInfoPtrs[modelIndex]->AddRef();
}

// 0x53EEC4. Texture refcount at +0x64 (TERAMATI offset).
void CObject::SetRemapTexture(RwTexture* texture, const char* txdName) {
    m_remapTxdName = txdName;
    m_pRemapTexture = texture;
    if (txdName)
        (*reinterpret_cast<int32*>(reinterpret_cast<uint8*>(texture) + 0x64))++;
}

// 0x53EEDC. resetRotation unused in the original.
void CObject::Teleport(CVector pos, uint8) {
    ext_WorldRemove(this);
    if (m_pMat) {
        m_pMat->tx = pos.x;
        m_pMat->ty = pos.y;
        m_pMat->tz = pos.z;
    } else {
        m_transform.m_translate = pos;
    }
    updateRwMatrix(this);
    UpdateRwFrame();
    ext_WorldAdd(this);
}

namespace {
template <typename Pred>
void deleteAllMatching(Pred&& pred) {
    for (int32 i = 0; i < pool()->m_nSize; i++) {
        if (pool()->m_byteMap[i] < 0)
            continue;
        CObject* obj = poolSlot(i);
        if (obj && pred(obj)) {
            ext_WorldRemove(obj);
            delete obj; // virtual D0
        }
    }
}
} // namespace

// 0x53EF7C
void CObject::DeleteAllTempObjects() {
    deleteAllMatching([](CObject* o) { return o->ObjectCreatedBy == 3; });
}

// 0x53F014. (createdBy | 4) == 6 means 2 or 6 (TERAMATI).
void CObject::DeleteAllMissionObjects() {
    deleteAllMatching([](CObject* o) { return (o->ObjectCreatedBy | 4) == 6; });
}

// 0x53F0B0
void CObject::DeleteAllTempObjectsInArea(CVector pos, float radius) {
    float radiusSqr = radius * radius;
    deleteAllMatching([&](CObject* o) {
        return o->ObjectCreatedBy == 3 &&
               magSqr(sub(pos, o->GetPosition())) < radiusSqr;
    });
}

namespace {
// Rope record: stride 0x340, carried object at +0x328, height at
// +0x330, owner entity at +0x320 (offsets TERAMATI, names
// INFERENSI). No index check in the original (quirk): FindRope
// returning -1 indexes before the array.
uint8* ropeRecord(CObject* obj) {
    return ext_aRopes + ext_FindRope(reinterpret_cast<uint64>(obj)) * 0x340;
}
} // namespace

// 0x53F1A4
float CObject::GetRopeHeight() {
    return *reinterpret_cast<float*>(ropeRecord(this) + 0x330);
}

// 0x53F1CC
void CObject::SetRopeHeight(float height) {
    *reinterpret_cast<float*>(ropeRecord(this) + 0x330) = height;
}

// 0x53F200
CPhysical* CObject::GetObjectCarriedWithRope() {
    return *reinterpret_cast<CPhysical**>(ropeRecord(this) + 0x328);
}

// 0x53F228
void CObject::ReleaseObjectCarriedWithRope() {
    ext_RopeReleasePickedUp(ropeRecord(this));
}

// 0x53F24C
void CObject::GrabObjectToCarryWithRope(CPhysical* physical) {
    uint8* rope = ropeRecord(this);
    ext_RopeReleasePickedUp(rope);
    auto** carried = reinterpret_cast<CPhysical**>(rope + 0x328);
    *carried = physical;
    physical->RegisterReference(reinterpret_cast<CEntity**>(carried));
    CEntity* owner = *reinterpret_cast<CEntity**>(rope + 0x320);
    CVector pos = *physical->m_pMat *
                  CVector{0, 0, ext_FindPickUpHeight(physical)};
    if (owner->m_pMat) {
        owner->m_pMat->tx = pos.x;
        owner->m_pMat->ty = pos.y;
        owner->m_pMat->tz = pos.z;
    } else {
        owner->m_transform.m_translate = pos;
    }
    owner->m_nFlags.bUsesCollision = 0;
}

// 0x53F308
Bool8 CObject::CanBeUsedToTakeCoverBehind() {
    if (ObjectCreatedBy == 2)
        return 0;
    if (m_nModelIndex == MI_FIRE_HYDRANT)
        return 1;
    CBaseModelInfo* modelInfo = ext_modelInfoPtrs[m_nModelIndex];
    // Original calls AsAtomicModelInfoPtr twice (quirk).
    if (modelInfo->AsAtomicModelInfoPtr()) {
        CAtomicModelInfo* atomic = modelInfo->AsAtomicModelInfoPtr();
        if ((atomic->m_flags & 0x7800) == 0x5800)
            return 0;
    }
    CColModel* col = modelInfo->m_pColModel;
    float height = col->m_boxBound.m_vecMax.z - col->m_boxBound.m_vecMin.z;
    if (height >= 1.25f || height <= 0.75f)
        return 0;
    return m_pMat->zz > 0.9f ? 1 : 0; // no null check (quirk)
}

// 0x53F3F0
void CObject::ResetDoorAngle() {
    if (!m_nPhysicalFlags.bDoorPhysics || m_fOriginalAngle <= -1000.0f)
        return;
    if (m_pMat)
        m_pMat->SetRotateZOnly(m_fOriginalAngle);
    else
        m_transform.m_heading = m_fOriginalAngle;
    SetIsStatic(true);
    m_vecMoveSpeed = m_vecTurnSpeed = {0, 0, 0};
    m_vecAverageMoveSpeed = m_vecAverageTurnSpeed = {0, 0, 0};
    updateRwMatrix(this);
    UpdateRwFrame();
}

// 0x3DA994
void CObject::ProcessGarageDoorBehaviour() {
    if (m_Garage < 0) {
        m_Garage = static_cast<int8>(ext_FindGarageForObject(this));
        if (m_Garage < 0)
            return;
    }
    // Garage record stride 0xF4; field names INFERENSI, offsets
    // TERAMATI: +0x38 door ratio, +0x50 type, +0x52 flags.
    uint8* garage = ext_aGarages + m_Garage * 0xF4;
    float ratio = *reinterpret_cast<float*>(garage + 0x38);
    uint8 type = garage[0x50];
    uint8 flags = garage[0x52];
    CColModel* col = ext_modelInfoPtrs[m_nModelIndex]->m_pColModel;
    float height = (col->m_boxBound.m_vecMax.z - col->m_boxBound.m_vecMin.z) - 0.1f;
    CVector dummyPos = m_pRelatedDummy->GetPosition(); // no null check
    if (flags & 0x8) {
        m_pMat->tz = dummyPos.z + height * ratio * 0.48f;
        ext_BuildRotatedDoorMatrix(this, (flags & 0x10) ? ratio : -ratio);
    } else if (type == 45) {
        m_pMat->tx = ratio * m_pMat->xx * -14.0f + dummyPos.x;
    } else if (type == 44) {
        m_pMat->tz = dummyPos.z - height * ratio;
    } else {
        m_pMat->tz = dummyPos.z + (height * ratio) / 1.1f;
    }
    m_nFlags.bUsesCollision = (flags & 0x40) ? 1 : 0;
    updateRwMatrix(this);
    UpdateRwFrame();
}

// 0x4F59D4. Quirk: the second scorched check returns false after
// ActivateDirectional/SetFxEnvMapLightMult already ran.
bool CObject::SetupLighting() {
    if (m_nPhysicalFlags.bRenderScorched) {
        ext_WorldReplaceScorched(ext_SceneWorld, 0.18f);
        return true;
    }
    if (!m_nFlags.bLightObject)
        return false;
    ext_ActivateDirectional();
    ext_SetFxEnvMapLightMult(1.0f);
    if (m_nPhysicalFlags.bRenderScorched) {
        ext_WorldReplaceScorched(ext_SceneWorld, 0.18f);
        return false;
    }
    m_lightingFromPointLights = 0.0f;
    CVector pos = GetPosition();
    float mult = ext_GenerateLights(&pos, &m_lightingFromPointLights, this);
    mult *= 0.05f + GetLightingFromCol(true) * 0.95f;
    ext_SetFxEnvMapLightMult(mult);
    ext_SetLightColours(mult);
    return true;
}

// 0x4F5ADC
void CObject::RemoveLighting(bool reset) {
    if (!reset)
        return;
    if (!m_nPhysicalFlags.bRenderScorched)
        ext_RemoveLights();
    ext_SetAmbientColours();
    ext_DeActivateDirectional();
}

namespace {
// CObjectSaveStructure is 0x34 bytes (TERAMATI); contents are the
// save batch's business.
void saveChunk(const void* data, int32 size) {
    void* buf = std::malloc(static_cast<std::size_t>(size));
    std::memcpy(buf, data, static_cast<std::size_t>(size));
    ext_SaveDataToWorkBuffer(buf, size);
    std::free(buf);
}
} // namespace

// 0x5771E4
bool CObject::Save() {
    alignas(8) uint8 structure[0x34];
    ext_ObjectSaveConstruct(structure, this);
    int32 size = 0x34;
    saveChunk(&size, 4);
    saveChunk(structure, 0x34);
    return true;
}

// 0x577274. Quirk: the stored size is read but ignored; the
// structure is always read as 0x34 bytes.
bool CObject::Load() {
    int32 size;
    ext_LoadDataFromWorkBuffer(&size, 4);
    alignas(8) uint8 structure[0x34];
    ext_LoadDataFromWorkBuffer(structure, 0x34);
    ext_ObjectSaveExtract(structure, this);
    return true;
}
