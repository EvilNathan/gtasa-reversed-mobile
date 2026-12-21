#include "Renderer.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <cstring>

#include "../ModelInfo/BaseModelInfo.h" // CBaseModelInfo, RwV3d/RwMatrixTag
#include "Entity.h"                     // CEntity layout + virtuals
#include "World.h"                      // CPtrList/CSector/CWorld statics

// CRenderer bodies; see Renderer.h for the symbol map. External
// dependencies are declared minimally below with their original
// mangled names (asm labels, TERAMATI via PLT/GOT) so they do
// not collide with placeholder declarations in other TUs
// (Renderer/VisibilityPlugins.cpp's partial CRenderer,
// ModelInfo/BaseModelInfo.h's partial CCamera/TheCamera,
// Collision/Collision.h's CLink/CWorld copies — dedupe at
// integration). Field accesses into not-yet-reversed classes
// (CCamera, CVehicle, CPed, CTimeCycle, MobileSettings, RW
// objects) stay offset-based; names for those offsets are
// BELUM TERBUKTI where noted.
//
// Quirks kept (TERAMATI): ConstructReflectionList takes the
// camera position from the player ped and adds pi to the
// no-matrix heading, ConstructRenderList uses the camera and
// does neither; neither resets ms_nNoOfVisibleSuperLods;
// RequestObjectsInDirection ignores its flags argument;
// RemoveVehiclePedLights ignores its bool; the LOD lists live
// in PC_Scratch with no bounds checks; visible-pointer arrays
// are appended with no bounds checks.

namespace {

template <typename T>
T& At(void* base, std::ptrdiff_t offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<uintptr_t>(base) + offset);
}
template <typename T>
T& At(const void* base, std::ptrdiff_t offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<uintptr_t>(base) + offset);
}

// CEntity flag word: the original loads/stores all 64 bits at
// +0x28 (32 flag bits + bdummy carried through).
uint64& FlagWord(CEntity* entity) { return At<uint64>(entity, 0x28); }
bool Flag(CEntity* entity, int bit) {
    return (FlagWord(entity) >> bit) & 1;
}
int32 TypeOf(CEntity* entity) { return entity->m_info.nType; }

CVector PositionOf(CEntity* entity) { return entity->GetPosition(); }

float DistToCamera(CEntity* entity) {
    CVector pos = PositionOf(entity);
    float dx = pos.x - CRenderer::ms_vecCameraPosition.x;
    float dy = pos.y - CRenderer::ms_vecCameraPosition.y;
    float dz = pos.z - CRenderer::ms_vecCameraPosition.z;
    // fmadd order TERAMATI: dy*dy, then dx*dx+.., then dz*dz+...
    return std::sqrt(dz * dz + (dx * dx + dy * dy));
}

} // namespace

// --- External globals (asm labels; addresses TERAMATI) ---
extern "C" {
extern char ext_TheCamera[] asm("TheCamera"); // 0xBBA8D0, CCamera
extern char ext_PC_Scratch[] asm("PC_Scratch"); // 0xD2D638
extern float FadeDistMult asm("FadeDistMult");  // 0x88636C
extern uint8 ext_RQCaps[] asm("RQCaps");        // 0x896130
extern char ext_Scene[] asm("Scene");           // 0xC9B370, RpWorld*
extern char ext_MobileSettings[] asm("_ZN14MobileSettings8settingsE");
extern int32 ext_currArea asm("_ZN5CGame8currAreaE");
extern CBaseModelInfo* ext_modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE"); // 0xB666E0
extern char ext_m_CurrentColours[]
    asm("_ZN10CTimeCycle16m_CurrentColoursE");
extern int32 ext_TypeOfMirror asm("_ZN8CMirrors12TypeOfMirrorE");
extern bool ext_ms_disableStreaming
    asm("_ZN10CStreaming19ms_disableStreamingE");
extern int32 ext_ms_numModelsRequested
    asm("_ZN10CStreaming21ms_numModelsRequestedE");
extern char ext_ms_aInfoForModel[] asm("_ZN10CStreaming16ms_aInfoForModelE");
extern bool ext_m_bNightVision asm("_ZN12CPostEffects14m_bNightVisionE");
extern bool ext_m_bInfraredVision
    asm("_ZN12CPostEffects17m_bInfraredVisionE");
extern char ext_m_alphaEntityList[]
    asm("_ZN18CVisibilityPlugins17m_alphaEntityListE");
extern char ext_m_alphaUnderwaterEntityList[]
    asm("_ZN18CVisibilityPlugins27m_alphaUnderwaterEntityListE");
extern bool gbFirstPersonRunThisFrame asm("gbFirstPersonRunThisFrame");
}

// --- External functions (asm labels; PLT targets TERAMATI) ---
int32 ext_FindTunnelAttributes(CVector posn)
    asm("_ZN10CCullZones28FindTunnelAttributesForCoorsE7CVector");
void ext_ProcessBeforeRendering()
    asm("_ZN10COcclusion22ProcessBeforeRenderingEv");
void ext_BeforeConstructRenderList()
    asm("_ZN8CMirrors25BeforeConstructRenderListEv");
void ext_StartRenderEntities() asm("_ZN10CStreaming19StartRenderEntitiesEv");
CEntity* ext_FindPlayerPed(int32 index) asm("_Z13FindPlayerPedi");
CEntity* ext_FindPlayerVehicle(int32 index, bool remote)
    asm("_Z17FindPlayerVehicleib");
bool ext_IsPlayerRemotePlane() asm("_Z19IsPlayerRemotePlanev");
float ext_CalculateGroundHeight(void* camera, uint32 type)
    asm("_ZN7CCamera21CalculateGroundHeightEj");
int32 ext_GetLookDirection(void* camera)
    asm("_ZN7CCamera16GetLookDirectionEv");
void ext_InitAlphaEntityList()
    asm("_ZN18CVisibilityPlugins19InitAlphaEntityListEv");
void ext_InitAlphaAtomicList()
    asm("_ZN18CVisibilityPlugins19InitAlphaAtomicListEv");
bool ext_InsertEntityIntoSortedList(CEntity* entity, float dist)
    asm("_ZN18CVisibilityPlugins26InsertEntityIntoSortedListEP7CEntityf");
bool ext_InsertEntityIntoUnderwaterList(CEntity* entity, float dist)
    asm("_ZN18CVisibilityPlugins30InsertEntityIntoUnderwaterListEP7CEntityf");
int32 ext_GetClumpAlpha(void* clump)
    asm("_ZN18CVisibilityPlugins13GetClumpAlphaEP7RpClump");
void ext_SetupVehicleVariables(void* clump)
    asm("_ZN18CVisibilityPlugins21SetupVehicleVariablesEP7RpClump");
void ext_RenderAlphaAtomics()
    asm("_ZN18CVisibilityPlugins18RenderAlphaAtomicsEv");
void ext_RenderFadingEntities()
    asm("_ZN18CVisibilityPlugins20RenderFadingEntitiesEv");
void ext_RenderFadingUnderwaterEntities()
    asm("_ZN18CVisibilityPlugins30RenderFadingUnderwaterEntitiesEv");
void ext_RenderEntity(void* entity, float dist)
    asm("_ZN18CVisibilityPlugins12RenderEntityEPvf");
bool ext_IsVisionFXActive() asm("_ZN12CPostEffects16IsVisionFXActiveEv");
void ext_FilterFX_Store()
    asm("_ZN12CPostEffects35FilterFX_StoreAndSetDayNightBalanceEv");
void ext_FilterFX_Restore()
    asm("_ZN12CPostEffects31FilterFX_RestoreDayNightBalanceEv");
void ext_NightVisionSetLights()
    asm("_ZN12CPostEffects20NightVisionSetLightsEv");
void ext_InfraredVisionSetLights()
    asm("_ZN12CPostEffects40InfraredVisionSetLightsForDefaultObjectsEv");
void ext_RenderExtraPlayerShadows()
    asm("_ZN8CShadows24RenderExtraPlayerShadowsEv");
void ext_RequestModel(int32 model, int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");
bool ext_GetIsTimeInRange(uint8 on, uint8 off)
    asm("_ZN6CClock16GetIsTimeInRangeEhh");
float ext_LimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
bool ext_IsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void ext_RenderDriverAndPassengers(void* vehicle)
    asm("_ZN8CVehicle25RenderDriverAndPassengersEv");
void ext_SetupRender(void* vehicle) asm("_ZN8CVehicle11SetupRenderEv");
void ext_ResetAfterRender(void* vehicle)
    asm("_ZN8CVehicle16ResetAfterRenderEv");
void ext_RemoveLightsAffectingObject()
    asm("_ZN12CPointLights27RemoveLightsAffectingObjectEv");
struct RwV2d {
    float x, y;
};
void ext_ScanWorld(RwV2d* points, int32 count,
                   void (*callback)(int32, int32))
    asm("_ZN10CWorldScan9ScanWorldEP5RwV2diPFviiE");
enum RwRenderState : int32;
enum RwOpCombineType : int32;
int32 ext_RwRenderStateSet(RwRenderState state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
void ext_DeActivateDirectional() asm("_Z21DeActivateDirectionalv");
void ext_SetAmbientColours() asm("_Z17SetAmbientColoursv");
RwV3d* ext_RwV3dTransformPoints(RwV3d* out, const RwV3d* in, int32 count,
                                const RwMatrixTag* matrix)
    asm("_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag");
RwMatrixTag* ext_RwMatrixRotate(RwMatrixTag* matrix, const RwV3d* axis,
                                float angle, RwOpCombineType combine)
    asm("_Z14RwMatrixRotateP11RwMatrixTagPK5RwV3df15RwOpCombineType");
RwMatrixTag* ext_RwMatrixTranslate(RwMatrixTag* matrix, const RwV3d* offset,
                                   RwOpCombineType combine)
    asm("_Z17RwMatrixTranslateP11RwMatrixTagPK5RwV3d15RwOpCombineType");
void* ext_RwCameraEndUpdate(void* camera)
    asm("_Z17RwCameraEndUpdateP8RwCamera");
void* ext_RwCameraBeginUpdate(void* camera)
    asm("_Z19RwCameraBeginUpdateP8RwCamera");
void* ext_RwFrameUpdateObjects(void* frame)
    asm("_Z20RwFrameUpdateObjectsP7RwFrame");
void* ext_RwFrameOrthoNormalize(void* frame)
    asm("_Z21RwFrameOrthoNormalizeP7RwFrame");
int32 ext_sortLODs(const void* a, const void* b) asm("_Z8sortLODsPKvS0_");
RwMatrixTag* ext_RwMatrixUpdate(RwMatrixTag* matrix)
    asm("_Z14RwMatrixUpdateP11RwMatrixTag");

namespace {

// CCamera field access by offset (Camera.h cannot be included
// with BaseModelInfo.h's partial CCamera; offsets TERAMATI).
CMatrix* CameraMatrix() { return At<CMatrix*>(ext_TheCamera, 0x18); }
CVector CameraPosition() {
    if (CMatrix* mat = CameraMatrix())
        return CVector(mat->tx, mat->ty, mat->tz);
    return At<CVector>(ext_TheCamera, 0x8);
}
void* RwCamera() { return At<void*>(ext_TheCamera, 0x930); }
float CameraLodDistMultiplier() { return At<float>(ext_TheCamera, 0xF4); }
int16 CameraMode() {
    uint8 active = At<uint8>(ext_TheCamera, 0x5F);
    return At<int16>(ext_TheCamera, active * 0x228 + 0x186);
}

void SetRenderState(int32 state, intptr_t value) {
    ext_RwRenderStateSet(static_cast<RwRenderState>(state),
                         reinterpret_cast<void*>(value));
}

// Shared head of ConstructReflectionList/ConstructRenderList.
void UpdateTunnelFlags() {
    int32 attrs = ext_FindTunnelAttributes(CameraPosition());
    CRenderer::ms_bRenderTunnels = (attrs & 0x880) != 0;
    CRenderer::ms_bRenderOutsideTunnels =
        (attrs & 0x80) ? true : (1 & ~(attrs >> 11)) != 0;
    CRenderer::ms_bInTheSky = false;
}

void ResetCountsAndLists() {
    CRenderer::ms_nNoOfVisibleEntities = 0;
    CRenderer::ms_nNoOfVisibleLods = 0;
    CRenderer::ms_nNoOfInVisibleEntities = 0;
    // ms_nNoOfVisibleSuperLods is NOT reset (quirk).
}

void FinishConstruct() {
    CRenderer::ms_fFarClipPlane = At<float>(RwCamera(), 0xAC);
    CRenderer::ms_pLodRenderList =
        reinterpret_cast<EntityInfo*>(ext_PC_Scratch + 0x60);
    CRenderer::ms_pLodDontRenderList =
        reinterpret_cast<EntityInfo*>(ext_PC_Scratch + 0x8000);
}

// Frustum corner points: p[0] origin, p[1..4] far-plane
// corners from the RW camera view window (+0x90/+0x94) scaled
// by farClip, p[5..12] zeroed (memset in the original).
void BuildFrustumPoints(RwV3d points[13], float farClip) {
    void* rwCamera = RwCamera();
    float viewX = At<float>(rwCamera, 0x90);
    float viewY = At<float>(rwCamera, 0x94);
    points[0] = {0.0f, 0.0f, 0.0f};
    points[1] = {-farClip * viewX, farClip * viewY, farClip};
    points[2] = {farClip * viewX, farClip * viewY, farClip};
    points[3] = {farClip * viewX, -farClip * viewY, farClip};
    points[4] = {-farClip * viewX, -farClip * viewY, farClip};
    std::memset(static_cast<void*>(&points[5]), 0, 8 * sizeof(RwV3d));
}

// points[i] = points[src] * 300 * (1/farClip), in that order.
void ScalePoint300(RwV3d* points, int i, int src, float farClip) {
    float inv = 1.0f / farClip;
    points[i].x = inv * (points[src].x * 300.0f);
    points[i].y = inv * (points[src].y * 300.0f);
    points[i].z = inv * (points[src].z * 300.0f);
}

void IncrementScanCode() {
    if (CWorld::ms_nCurrentScanCode == 0xFFFF) {
        CWorld::ClearScanCodes();
        CWorld::ms_nCurrentScanCode = 1;
    } else {
        CWorld::ms_nCurrentScanCode++;
    }
}

CBaseModelInfo* ModelInfoOf(CEntity* entity) {
    return ext_modelInfoPtrs[entity->m_nModelIndex];
}

bool AreaMatches(CEntity* entity) {
    return entity->m_areaCode == 13 ||
           ext_currArea == entity->m_areaCode;
}

} // namespace

// File statics (TERAMATI nm): gStreamingFlags 0xBD3E40
// (_ZL15gStreamingFlags), gpEntityList 0xBD3E48
// (_ZL12gpEntityList).
static int32 gStreamingFlags;
static CEntity** gpEntityList;

// --- Statics (initial values TERAMATI from .data) ---
CVector CRenderer::ms_vecCameraPosition;
float CRenderer::ms_fCameraHeading;
float CRenderer::ms_fFarClipPlane;
bool CRenderer::ms_bRenderOutsideTunnels;
bool CRenderer::ms_bRenderTunnels;
int32 CRenderer::ms_nNoOfVisibleEntities;
int32 CRenderer::ms_nNoOfVisibleLods;
int32 CRenderer::ms_nNoOfVisibleSuperLods;
int32 CRenderer::ms_nNoOfInVisibleEntities;
unsigned long long CRenderer::ms_aVisibleEntityPtrs[1000];
unsigned long long CRenderer::ms_aVisibleLodPtrs[1000];
unsigned long long CRenderer::ms_aVisibleSuperLodPtrs[50];
unsigned long long CRenderer::ms_aInVisibleEntityPtrs[150];
bool CRenderer::m_loadingPriority;
bool CRenderer::ms_bInTheSky;
CEntity* CRenderer::m_pFirstPersonVehicle;
float CRenderer::ms_lodDistScale = 1.2f;
float CRenderer::ms_lowLodDistScale = 1.0f;
EntityInfo* CRenderer::ms_pLodRenderList;
EntityInfo* CRenderer::ms_pLodDontRenderList;

void CRenderer::Init() {}
void CRenderer::Shutdown() {}

void CRenderer::ResetLodRenderLists() {
    ms_pLodRenderList =
        reinterpret_cast<EntityInfo*>(ext_PC_Scratch + 0x60);
    ms_pLodDontRenderList =
        reinterpret_cast<EntityInfo*>(ext_PC_Scratch + 0x8000);
}

EntityInfo* CRenderer::GetLodRenderListBase() {
    return reinterpret_cast<EntityInfo*>(ext_PC_Scratch + 0x60);
}

EntityInfo* CRenderer::GetLodDontRenderListBase() {
    return reinterpret_cast<EntityInfo*>(ext_PC_Scratch + 0x8000);
}

void CRenderer::AddToLodRenderList(CEntity* entity, float dist) {
    ms_pLodRenderList->pEntity = entity;
    ms_pLodRenderList->dist = dist;
    ms_pLodRenderList++;
}

void CRenderer::AddToLodDontRenderList(CEntity* entity, float dist) {
    ms_pLodDontRenderList->pEntity = entity;
    ms_pLodDontRenderList->dist = dist;
    ms_pLodDontRenderList++;
}

void CRenderer::ConstructReflectionList() {
    UpdateTunnelFlags();
    ms_lowLodDistScale = At<float>(ext_m_CurrentColours, 0xA8) * 10.0f;
    ext_ProcessBeforeRendering();
    ResetCountsAndLists();
    // Quirk: position from the player ped, no null check.
    ms_vecCameraPosition = PositionOf(ext_FindPlayerPed(-1));
    if (CMatrix* mat = CameraMatrix())
        ms_fCameraHeading = std::atan2(mat->xy, -mat->yy);
    else
        ms_fCameraHeading = At<float>(ext_TheCamera, 0x14) + 3.14159f;
    FinishConstruct();
    ScanWorld();
    ProcessLodRenderLists();
    ext_StartRenderEntities();
}

void CRenderer::ConstructRenderList() {
    UpdateTunnelFlags();
    ms_lowLodDistScale = 1.0f;
    CEntity* ped = ext_FindPlayerPed(-1);
    if (ped && ped->m_areaCode == 0) {
        float ground0 = ext_CalculateGroundHeight(ext_TheCamera, 0);
        float ground2 = ext_CalculateGroundHeight(ext_TheCamera, 2);
        bool remotePlane = ext_IsPlayerRemotePlane();
        float pedZ = PositionOf(ped).z;
        if (pedZ - ground0 > 50.0f && pedZ - ground2 > 10.0f &&
            !remotePlane && ext_FindPlayerVehicle(-1, false))
            ms_bInTheSky = true;
        float camZ = CameraPosition().z;
        if (!remotePlane && camZ > 80.0f) {
            float t = (camZ - 80.0f) / 170.0f;
            if (t > 1.0f)
                t = 1.0f;
            ms_lowLodDistScale = t * 1.2f + 1.0f; // fmadd
        }
    }
    ms_lowLodDistScale =
        At<float>(ext_m_CurrentColours, 0xA8) * ms_lowLodDistScale;
    ext_BeforeConstructRenderList();
    ext_ProcessBeforeRendering();
    ResetCountsAndLists();
    ms_vecCameraPosition = CameraPosition();
    if (CMatrix* mat = CameraMatrix())
        ms_fCameraHeading = std::atan2(-mat->xy, mat->yy);
    else
        ms_fCameraHeading = At<float>(ext_TheCamera, 0x14);
    FinishConstruct();
    ScanWorld();
    ProcessLodRenderLists();
    ext_StartRenderEntities();
}

void CRenderer::ScanWorld() {
    static CVector oldCameraPosn;
    static CVector oldCameraView;
    RwV3d points[13];
    float farClip = At<float>(RwCamera(), 0xAC);
    BuildFrustumPoints(points, farClip);
    m_pFirstPersonVehicle = nullptr;
    ext_InitAlphaEntityList();
    IncrementScanCode();
    oldCameraPosn = CameraPosition();
    oldCameraView = At<CVector>(ext_TheCamera, 0x980);
    ScalePoint300(points, 5, 1, farClip);
    ScalePoint300(points, 6, 2, farClip);
    points[7] = points[5];
    points[7].x *= 0.2f;
    points[7].y *= 0.2f;
    points[8] = points[6];
    points[8].x *= 0.2f;
    points[8].y *= 0.2f;
    ScalePoint300(points, 9, 3, farClip);
    ScalePoint300(points, 10, 4, farClip);
    points[11] = points[9];
    points[11].x *= 0.2f;
    points[11].y *= 0.2f;
    points[12] = points[10];
    points[12].x *= 0.2f;
    points[12].y *= 0.2f;
    void* frame = At<void*>(RwCamera(), 8);
    ext_RwV3dTransformPoints(
        points, points, 13,
        reinterpret_cast<RwMatrixTag*>(reinterpret_cast<char*>(frame) +
                                       0x20));
    m_loadingPriority = false;
    RwV2d polygon[5] = {
        {points[0].x / 50.0f + 60.0f, points[0].y / 50.0f + 60.0f},
        {points[5].x / 50.0f + 60.0f, points[5].y / 50.0f + 60.0f},
        {points[6].x / 50.0f + 60.0f, points[6].y / 50.0f + 60.0f},
        {points[9].x / 50.0f + 60.0f, points[9].y / 50.0f + 60.0f},
        {points[10].x / 50.0f + 60.0f, points[10].y / 50.0f + 60.0f},
    };
    ext_ScanWorld(polygon, 5, &CRenderer::ScanSectorList);
    RwV2d bigPolygon[5] = {
        {points[0].x / 200.0f + 15.0f, points[0].y / 200.0f + 15.0f},
        {points[1].x / 200.0f + 15.0f, points[1].y / 200.0f + 15.0f},
        {points[2].x / 200.0f + 15.0f, points[2].y / 200.0f + 15.0f},
        {points[3].x / 200.0f + 15.0f, points[3].y / 200.0f + 15.0f},
        {points[4].x / 200.0f + 15.0f, points[4].y / 200.0f + 15.0f},
    };
    ext_ScanWorld(bigPolygon, 5, &CRenderer::ScanBigBuildingList);
    (void)oldCameraPosn;
    (void)oldCameraView;
}

void CRenderer::ProcessLodRenderLists() {
    EntityInfo* base = GetLodRenderListBase();
    EntityInfo* end = ms_pLodRenderList;
    // Phase 1: drop entries whose entity is not visible.
    for (EntityInfo* e = base; e != end; e++) {
        if (e->pEntity && !Flag(e->pEntity, 7)) {
            e->pEntity->numLodChildrenRendered = 0;
            e->pEntity = nullptr;
        }
    }
    if (end == base)
        return;
    // Phase 2: repeat passes until no entry completes its LOD
    // children (register-faithful; see disassembly 0x4F4864).
    EntityInfo* x8 = end;
    EntityInfo* x9 = end;
    EntityInfo* cur = base;
    int32 w24 = 1;
    x9 = x8 = end;
    cur = base;
    w24 = 1;
phase2:
    cur++;
phase2body:
    {
        CEntity* entity = cur[-1].pEntity;
        if (entity) {
            if (entity->numLodChildren != 0 &&
                entity->numLodChildrenRendered ==
                    entity->numLodChildren) {
                entity->numLodChildrenRendered = 0;
                x9 = ms_pLodRenderList;
                w24 = 0;
                cur[-1].pEntity = nullptr;
                if (x9 != cur)
                    goto phase2;
                x8 = cur;
                if (cur != base + 1) {
                    x9 = x8 = end;
                    cur = base;
                    w24 = 1;
                    goto phase2;
                }
                goto phase3;
            }
            if (CEntity* lod = entity->m_pLod) {
                if (ModelInfoOf(entity)->m_alpha != 255 &&
                    At<uint8>(lod, 0x59) != 0x80 && Flag(lod, 25))
                    lod->numLodChildrenRendered = 0;
                if (!entity->m_pRwObject) {
                    if (Flag(lod, 25))
                        At<uint8>(lod, 0x59) = 0x80;
                    cur[-1].pEntity = nullptr;
                    entity->numLodChildrenRendered = 0;
                    ext_RequestModel(entity->m_nModelIndex, 0);
                    x9 = x8 = ms_pLodRenderList;
                }
            }
        }
    }
    {
        EntityInfo* next = cur + 1;
        if (cur != x8) {
            cur = next;
            goto phase2body;
        }
        int32 single = (next == base + 2) ? 1 : 0;
        cur = base;
        int32 done = w24 | single;
        x8 = next - 1;
        w24 = 1;
        if (!(done & 1))
            goto phase2;
        cur = x9;
        x8 = cur;
    }
phase3:
    for (EntityInfo* e = base; e != x8; e++) {
        CEntity* entity = e->pEntity;
        if (entity && entity->numLodChildrenRendered >= 1) {
            entity->numLodChildrenRendered = 0;
            FlagWord(entity) &= ~(uint64(1) << 25);
            e->pEntity = nullptr;
        }
    }
    for (EntityInfo* e = base; e != x8; e++) {
        CEntity* entity = e->pEntity;
        if (!entity)
            continue;
        if (At<uint8>(entity, 0x59) == 0) {
            uint64 flags = FlagWord(entity);
            FlagWord(entity) = flags | (uint64(1) << 25);
            if (ModelInfoOf(entity)->m_alpha != 255)
                FlagWord(entity) = flags | 0x02008000;
            AddEntityToRenderList(entity, e->dist);
            x8 = ms_pLodRenderList;
        }
        entity->numLodChildrenRendered = 0;
    }
}

void CRenderer::PreRender() {
    FadeDistMult = 1.0f;
    int32 setting = At<int32>(ext_MobileSettings, 0x10);
    uint8 caps = ext_RQCaps[4] | ext_RQCaps[5] | ext_RQCaps[14];
    if (caps) {
        if (setting == 2)
            FadeDistMult = 0.6f;
        else if (setting == 1)
            FadeDistMult = 0.25f;
        else if (setting == 0)
            FadeDistMult = 0.0f;
    } else {
        if (setting == 1)
            FadeDistMult = 0.5f;
        else if (setting == 0)
            FadeDistMult = 0.0f;
    }
    for (int32 i = 0; i < ms_nNoOfVisibleLods; i++)
        reinterpret_cast<CEntity*>(ms_aVisibleLodPtrs[i])->PreRender();
    for (int32 i = 0; i < ms_nNoOfVisibleEntities; i++)
        reinterpret_cast<CEntity*>(ms_aVisibleEntityPtrs[i])->PreRender();
    for (int32 i = 0; i < ms_nNoOfVisibleSuperLods; i++)
        reinterpret_cast<CEntity*>(ms_aVisibleSuperLodPtrs[i])->PreRender();
    for (int32 i = 0; i < ms_nNoOfInVisibleEntities; i++)
        reinterpret_cast<CEntity*>(ms_aInVisibleEntityPtrs[i])->PreRender();
    // Alpha entity lists: CLink<AlphaObjectInfo> walk (link
    // +0x20 next, list+0x28 sentinel; item pObj +0, RenderFn +8).
    char* lists[2] = {ext_m_alphaEntityList,
                      ext_m_alphaUnderwaterEntityList};
    for (char* list : lists) {
        char* sentinel = list + 0x28;
        for (char* link = At<char*>(list, 0x20); link != sentinel;
             link = At<char*>(link, 0x20)) {
            if (At<void*>(link, 8) ==
                reinterpret_cast<void*>(&ext_RenderEntity)) {
                CEntity* entity = At<CEntity*>(link, 0);
                FlagWord(entity) &= ~(uint64(1) << 17);
                entity->PreRender();
            }
        }
    }
    if (At<int32>(ext_MobileSettings, 0xD8) != 2)
        ext_RenderExtraPlayerShadows();
}

namespace {
void SetRoadRenderStates() {
    SetRenderState(14, 1);
    SetRenderState(12, 1);
    SetRenderState(20, 2);
    ext_DeActivateDirectional();
    ext_SetAmbientColours();
}
} // namespace

void CRenderer::RenderOneRoad(CEntity* entity) {
    if (ext_IsVisionFXActive()) {
        ext_FilterFX_Store();
        entity->Render();
        ext_FilterFX_Restore();
    } else {
        entity->Render();
    }
}

void CRenderer::RenderRoads() {
    SetRoadRenderStates();
    for (int32 i = 0; i < ms_nNoOfVisibleEntities; i++) {
        CEntity* entity =
            reinterpret_cast<CEntity*>(ms_aVisibleEntityPtrs[i]);
        if (TypeOf(entity) == 1 &&
            (ModelInfoOf(entity)->m_flags & 0x100))
            RenderOneRoad(entity);
    }
}

void CRenderer::RenderFadingInEntities() {
    SetRoadRenderStates();
    ext_RenderFadingEntities();
}

void CRenderer::RenderFadingInUnderwaterEntities() {
    // No render states here (quirk vs RenderFadingInEntities).
    ext_DeActivateDirectional();
    ext_SetAmbientColours();
    ext_RenderFadingUnderwaterEntities();
}

void CRenderer::RenderOneNonRoad(CEntity* entity) {
    if (TypeOf(entity) == 3 && At<int32>(entity, 0x54C) == 50)
        return;
    bool lit = entity->SetupLighting();
    bool vehicle = TypeOf(entity) == 2;
    if (vehicle) {
        ext_SetupVehicleVariables(entity->m_pRwObject);
        ext_InitAlphaAtomicList();
        ext_RenderDriverAndPassengers(entity);
        ext_SetupRender(entity);
    } else if (!Flag(entity, 27)) {
        SetRenderState(20, 1);
    }
    if (ext_IsVisionFXActive()) {
        if (ext_m_bNightVision)
            ext_NightVisionSetLights();
        if (ext_m_bInfraredVision)
            ext_InfraredVisionSetLights();
        ext_FilterFX_Store();
        entity->Render();
        ext_FilterFX_Restore();
    } else {
        entity->Render();
    }
    if (vehicle) {
        FlagWord(entity) |= uint64(1) << 13;
        ext_RenderAlphaAtomics();
        FlagWord(entity) &= ~(uint64(1) << 13);
        ext_ResetAfterRender(entity);
    } else if (!Flag(entity, 27)) {
        SetRenderState(20, 2);
    }
    entity->RemoveLighting(lit & 1);
}

void CRenderer::RenderEverythingBarRoads() {
    SetRenderState(14, 1);
    SetRenderState(12, 1);
    SetRenderState(20, 2);
    if (ext_currArea == 0)
        SetRenderState(30, 0x8C);
    int16 camMode = CameraMode();
    bool sortedObjects = camMode == 0x11 || camMode == 0x0F;
    auto visible = [](int32 i) {
        return reinterpret_cast<CEntity*>(ms_aVisibleEntityPtrs[i]);
    };
    // Player peds.
    for (int32 i = 0; i < ms_nNoOfVisibleEntities; i++) {
        CEntity* e = visible(i);
        if (TypeOf(e) == 3 && ext_IsPlayer(e) &&
            (ext_GetClumpAlpha(e->m_pRwObject) == 0xFF ||
             !ext_InsertEntityIntoSortedList(e, DistToCamera(e))))
            RenderOneNonRoad(e);
    }
    // Buildings/dummies/etc. except wet-road-reflection models.
    for (int32 i = 0; i < ms_nNoOfVisibleEntities; i++) {
        CEntity* e = visible(i);
        if ((uint32(TypeOf(e) - 2) & 0xFF) >= 3 &&
            !(ModelInfoOf(e)->m_flags & 0x100))
            RenderOneNonRoad(e);
    }
    // Non-player peds.
    for (int32 i = 0; i < ms_nNoOfVisibleEntities; i++) {
        CEntity* e = visible(i);
        if (TypeOf(e) == 3 && !ext_IsPlayer(e) &&
            (ext_GetClumpAlpha(e->m_pRwObject) == 0xFF ||
             !ext_InsertEntityIntoSortedList(e, DistToCamera(e))))
            RenderOneNonRoad(e);
    }
    // Objects.
    for (int32 i = 0; i < ms_nNoOfVisibleEntities; i++) {
        CEntity* e = visible(i);
        if (TypeOf(e) != 4)
            continue;
        if (sortedObjects &&
            ext_InsertEntityIntoSortedList(e, DistToCamera(e)))
            continue;
        RenderOneNonRoad(e);
    }
    // Vehicles.
    for (int32 i = 0; i < ms_nNoOfVisibleEntities; i++) {
        CEntity* e = visible(i);
        if (TypeOf(e) != 2)
            continue;
        bool sorted;
        if (At<int32>(e, 0x734) == 5) {
            int16 mode = CameraMode();
            if (mode == 0x0E) {
                sorted = true;
            } else if (mode == 0x10 && ext_GetLookDirection(ext_TheCamera) != 3 &&
                       ext_GetLookDirection(ext_TheCamera) != 0) {
                sorted = true;
            } else {
                sorted = ext_GetClumpAlpha(e->m_pRwObject) != 0xFF;
                if (!sorted) {
                    if (!ext_InsertEntityIntoUnderwaterList(
                            e, DistToCamera(e)))
                        RenderOneNonRoad(e);
                    continue;
                }
            }
        } else if (At<uint8>(e, 0x67) & 0x08) {
            if (!ext_InsertEntityIntoUnderwaterList(e, DistToCamera(e)))
                RenderOneNonRoad(e);
            continue;
        } else {
            sorted = true;
        }
        if (sorted && !ext_InsertEntityIntoSortedList(e, DistToCamera(e)))
            RenderOneNonRoad(e);
    }
    // Shift the scene camera frame back along its at vector,
    // render the LODs sorted, then restore. Table at 0x750744
    // indexed by RQCaps[0]: {0.2f, 0.05f, ...} (entries past 1
    // BELUM TERBUKTI).
    static const float kShiftTable[2] = {0.2f, 0.05f};
    float shift = kShiftTable[ext_RQCaps[0]];
    void* sceneCamera = At<void*>(ext_Scene, 8);
    ext_RwCameraEndUpdate(sceneCamera);
    char* frame = At<char*>(sceneCamera, 8);
    float* pos = reinterpret_cast<float*>(frame + 0x50);
    float* at = reinterpret_cast<float*>(frame + 0x40);
    for (int i = 0; i < 3; i++)
        // batch50 TERAMATI A/B + fmsub: pos - shift*at
        // (fmsub Ra-Rn*Rm), rev lama terbalik tanda.
        pos[i] = pos[i] - shift * at[i];
    RwMatrixTag* frameMatrix =
        reinterpret_cast<RwMatrixTag*>(frame + 0x20);
    ext_RwMatrixUpdate(frameMatrix);
    ext_RwFrameUpdateObjects(frame);
    ext_RwFrameOrthoNormalize(frame);
    ext_RwCameraBeginUpdate(sceneCamera);
    std::qsort(ms_aVisibleLodPtrs, ms_nNoOfVisibleLods, 8, &ext_sortLODs);
    for (int32 i = 0; i < ms_nNoOfVisibleLods; i++)
        RenderOneNonRoad(
            reinterpret_cast<CEntity*>(ms_aVisibleLodPtrs[i]));
    ext_RwCameraEndUpdate(sceneCamera);
    for (int i = 0; i < 3; i++)
        pos[i] = shift * at[i] + pos[i]; // fmadd
    ext_RwMatrixUpdate(frameMatrix);
    ext_RwFrameUpdateObjects(frame);
    ext_RwFrameOrthoNormalize(frame);
    ext_RwCameraBeginUpdate(sceneCamera);
}

void CRenderer::RenderFirstPersonVehicle() {
    if (!m_pFirstPersonVehicle)
        return;
    void* ped = At<void*>(CWorld::Players, 0);
    int8 weaponSlot = At<int8>(ped, 0x8DC);
    int32 weapon = At<int32>(ped, weaponSlot * 32 + 0x730);
    if (weapon == 0x1C)
        SetRenderState(30, 0x50);
    SetRenderState(14, 1);
    SetRenderState(8, 1);
    SetRenderState(6, 1);
    SetRenderState(12, 1);
    SetRenderState(10, 5);
    SetRenderState(11, 6);
    RenderOneNonRoad(m_pFirstPersonVehicle);
    SetRenderState(14, 0);
    if (weapon == 0x1C)
        SetRenderState(30, 0);
}

void CRenderer::RemoveVehiclePedLights(CPhysical* physical, bool) {
    if (!(At<uint8>(physical, 0x67) & 0x20))
        ext_RemoveLightsAffectingObject();
}

void CRenderer::AddEntityToRenderList(CEntity* entity, float dist) {
    ModelInfoOf(entity)->m_flags &= ~1;
    if (Flag(entity, 15)) {
        if (ext_InsertEntityIntoSortedList(entity, dist))
            return;
    } else if (Flag(entity, 14)) {
        if (ext_InsertEntityIntoSortedList(entity, dist)) {
            FlagWord(entity) &= ~(uint64(1) << 15);
            return;
        }
    }
    if (entity->numLodChildren != 0 && !Flag(entity, 12))
        ms_aVisibleLodPtrs[ms_nNoOfVisibleLods++] =
            reinterpret_cast<unsigned long long>(entity);
    else
        ms_aVisibleEntityPtrs[ms_nNoOfVisibleEntities++] =
            reinterpret_cast<unsigned long long>(entity);
}

namespace {
// Shared tunnel gate (SetupEntityVisibility vehicles and
// SetupMapEntityVisibility): false = do not render.
bool TunnelGate(CEntity* entity) {
    if (Flag(entity, 31))
        return true;
    if (Flag(entity, 30) && !CRenderer::ms_bRenderTunnels)
        return false;
    if (!CRenderer::ms_bRenderOutsideTunnels && !Flag(entity, 30))
        return false;
    return true;
}

bool MirrorGate(CEntity* entity) {
    // Visible, or in a mirror with model index 0.
    return Flag(entity, 7) ||
           (ext_TypeOfMirror != 0 && entity->m_nModelIndex == 0);
}

void ClearPreRendered(CBaseModelInfo* model) {
    if (!(model->m_flags & 1))
        model->m_alpha = 255;
    model->m_flags &= ~1;
}
} // namespace

__attribute__((weak)) CRenderer::VisibilityState
CRenderer::SetupMapEntityVisibility(CEntity* entity,
                                    CBaseModelInfo* model, float dist,
                                    bool flag) {
    float fade = FadeDistMult * 22.0f;
    float lodDist = model->m_lodDistance;
    float radius = At<float>(model->m_pColModel, 0x24);
    float limit = lodDist * CameraLodDistMultiplier();
    float farLimit = ms_fFarClipPlane + radius;
    if (farLimit < limit)
        limit = farLimit; // fminnm
    if (!TunnelGate(entity))
        return ENTITY_INVISIBLE;
    CEntity* lod = entity->m_pLod;
    void* modelRwObject = model->m_pRwObject;
    bool hasLod = false;
    bool checkFade = false;
    float fadeDist = fade;
    if (lod && modelRwObject) {
        hasLod = true;
    } else if (lod) {
        if (lod->numLodChildren >= 2 && (fade + dist) - fade < limit) {
            AddToLodRenderList(entity, dist);
            return ENTITY_STREAM_MODEL;
        }
        if (Flag(entity, 19))
            return ENTITY_INVISIBLE;
        goto fadeCheck;
    } else {
        float capped = lodDist < limit ? lodDist : limit; // fminnm
        if (capped > 150.0f)
            fadeDist = capped / 15.0f + 10.0f;
        if (!Flag(entity, 8))
            limit *= ms_lowLodDistScale;
        if (!modelRwObject) {
            if (Flag(entity, 19))
                return ENTITY_INVISIBLE;
            goto fadeCheck;
        }
    }
    if ((fadeDist + dist) - fade < limit) {
        if (!entity->m_pRwObject) {
            entity->CreateRwObject();
            if (!entity->m_pRwObject || !Flag(entity, 7))
                return ENTITY_INVISIBLE;
        } else if (!Flag(entity, 7)) {
            return ENTITY_INVISIBLE;
        }
        if (entity->GetIsOnScreen() && !entity->IsEntityOccluded()) {
            uint64 flags = FlagWord(entity);
            FlagWord(entity) = model->m_alpha != 255
                                   ? flags | (uint64(1) << 15)
                                   : flags & ~(uint64(1) << 15);
            if (hasLod) {
                if (model->m_alpha == 255)
                    lod->numLodChildrenRendered++;
                if (lod->numLodChildren >= 2) {
                    AddToLodRenderList(entity, dist);
                    return ENTITY_INVISIBLE;
                }
            }
            return ENTITY_VISIBLE;
        }
        ClearPreRendered(model);
        return ENTITY_OFFSCREEN;
    }
    checkFade = true;
    if (Flag(entity, 19))
        return ENTITY_INVISIBLE;
fadeCheck:
    if (checkFade && dist - fade < limit) {
        if (!entity->m_pRwObject) {
            entity->CreateRwObject();
            if (!entity->m_pRwObject || !Flag(entity, 7))
                return ENTITY_INVISIBLE;
        } else if (!Flag(entity, 7)) {
            return ENTITY_INVISIBLE;
        }
        if (entity->GetIsOnScreen() && !entity->IsEntityOccluded()) {
            FlagWord(entity) |= uint64(1) << 15;
            CEntity* lodEntity = entity->m_pLod;
            if (lodEntity && lodEntity->numLodChildren >= 2) {
                AddToLodRenderList(entity, dist);
                return ENTITY_INVISIBLE;
            }
            AddEntityToRenderList(entity, dist);
            return ENTITY_INVISIBLE;
        }
        ClearPreRendered(model);
        return ENTITY_INVISIBLE;
    }
    if (dist - (fade + (fade + 10.0f)) >= limit)
        return ENTITY_INVISIBLE;
    if (!flag || !Flag(entity, 7))
        return ENTITY_INVISIBLE;
    if (!entity->m_pRwObject)
        entity->CreateRwObject();
    return ENTITY_STREAM_MODEL;
}

CRenderer::VisibilityState
CRenderer::SetupEntityVisibility(CEntity* entity, float& dist) {
    CBaseModelInfo* model = ModelInfoOf(entity);
    void* atomic = model->AsAtomicModelInfoPtr();
    if (TypeOf(entity) == 2 && !TunnelGate(entity))
        return ENTITY_INVISIBLE;
    uint8 modelType = model->GetModelType();
    bool generalFlag = true;
    if (atomic && modelType == 3) {
        CTimeInfo* time = model->GetTimeInfo();
        int16 other = time->m_otherModel;
        if (!ext_GetIsTimeInRange(time->m_on, time->m_off)) {
            if (other != -1 &&
                !ext_modelInfoPtrs[other]->m_pRwObject) {
                generalFlag = false;
                goto general;
            }
            entity->DeleteRwObject();
            return ENTITY_INVISIBLE;
        }
        if (other == -1 || !ext_modelInfoPtrs[other]->m_pRwObject)
            goto general;
        model->m_alpha = 255;
        // Falls through into the non-atomic checks (quirk).
    } else if (atomic) {
        if (Flag(entity, 19)) {
            if (!entity->m_pRwObject || !MirrorGate(entity))
                return ENTITY_INVISIBLE;
            if (!entity->GetIsOnScreen() || entity->IsEntityOccluded())
                return ENTITY_OFFSCREEN;
            if (Flag(entity, 14)) {
                ext_InsertEntityIntoSortedList(entity,
                                               DistToCamera(entity));
                FlagWord(entity) &= ~(uint64(1) << 15);
                return ENTITY_INVISIBLE;
            }
            return ENTITY_VISIBLE;
        }
        goto general;
    }
    if (modelType == 5 || model->GetModelType() == 4)
        goto general;
    if (ext_FindPlayerVehicle(-1, false) == entity &&
        gbFirstPersonRunThisFrame) {
        int32 camField = At<int32>(
            ext_TheCamera, At<uint8>(ext_TheCamera, 0x5F) * 0x228 + 0x198);
        if (At<int32>(entity, 0x734) == 9 &&
            At<int8>(entity, 0x800) < 0)
            goto nonAtomic;
        if (camField == 3 || entity->m_nModelIndex == 0x1B0 ||
            entity->m_nModelIndex == 0x1B5 ||
            At<uint8>(ext_TheCamera, 0x28) != 0)
            return ENTITY_OFFSCREEN;
        if (camField == 0) {
            void* ptr = At<void*>(entity, 0x4A8);
            if (At<uint8>(ptr, 0xCD) & 0x40)
                return ENTITY_OFFSCREEN;
            if (At<int32>(entity, 0x734) == 5) {
                uint32 index = uint32(entity->m_nModelIndex - 0x1AE);
                if (index > 0x1E ||
                    !((0x41800001u >> index) & 1))
                    goto nonAtomic;
            }
        }
        m_pFirstPersonVehicle = entity;
        return ENTITY_OFFSCREEN;
    }
nonAtomic:
    if (!entity->m_pRwObject || !MirrorGate(entity))
        return ENTITY_INVISIBLE;
    if (!AreaMatches(entity) && TypeOf(entity) == 2)
        return ENTITY_INVISIBLE;
    if (!entity->GetIsOnScreen() || entity->IsEntityOccluded())
        return ENTITY_OFFSCREEN;
    if (Flag(entity, 14)) {
        FlagWord(entity) &= ~(uint64(1) << 15);
        AddEntityToRenderList(entity, DistToCamera(entity));
        return ENTITY_INVISIBLE;
    }
    return ENTITY_VISIBLE;
general:
    if (!AreaMatches(entity))
        return ENTITY_INVISIBLE;
    {
        CEntity* posEntity = entity->m_pLod ? entity->m_pLod : entity;
        float d = DistToCamera(posEntity);
        dist = d;
        float lodScaled = model->m_lodDistance *
                          CameraLodDistMultiplier();
        if (d > 300.0f && lodScaled > 300.0f &&
            d < FadeDistMult * 22.0f + lodScaled)
            dist = d + (lodScaled - 300.0f);
        return SetupMapEntityVisibility(entity, model, dist,
                                        generalFlag);
    }
}

CRenderer::VisibilityState
CRenderer::SetupBigBuildingVisibility(CEntity* entity, float& dist) {
    if (!AreaMatches(entity))
        return ENTITY_INVISIBLE;
    CBaseModelInfo* model = ModelInfoOf(entity);
    bool generalFlag = true;
    if (model->GetModelType() == 3) {
        CTimeInfo* time = model->GetTimeInfo();
        int16 other = time->m_otherModel;
        if (!ext_GetIsTimeInRange(time->m_on, time->m_off)) {
            if (other != -1 &&
                !ext_modelInfoPtrs[other]->m_pRwObject) {
                generalFlag = false;
            } else {
                entity->DeleteRwObject();
                return ENTITY_INVISIBLE;
            }
        } else if (other != -1 &&
                   ext_modelInfoPtrs[other]->m_pRwObject) {
            model->m_alpha = 255;
        }
    } else if (model->GetModelType() == 6) {
        if (!entity->IsVisible() || entity->IsEntityOccluded())
            return ENTITY_INVISIBLE;
        return ENTITY_VISIBLE;
    }
    CEntity* lod = entity->m_pLod;
    CEntity* posEntity = lod ? lod : entity;
    dist = DistToCamera(posEntity);
    if (entity->numLodChildrenRendered >= 1) {
        if (lod)
            lod->numLodChildrenRendered++;
        if (entity->numLodChildren < 2) {
            entity->numLodChildrenRendered = 0;
        } else {
            AddToLodRenderList(entity, dist);
            if (entity->m_pRwObject)
                return ENTITY_STREAM_MODEL;
            entity->CreateRwObject();
            return ENTITY_STREAM_MODEL;
        }
        if (entity->m_pRwObject)
            return ENTITY_STREAM_MODEL;
        entity->CreateRwObject();
        return ENTITY_STREAM_MODEL;
    }
    VisibilityState state =
        SetupMapEntityVisibility(entity, model, dist, generalFlag);
    if (state != ENTITY_VISIBLE)
        return state;
    if (entity->numLodChildren < 2)
        return ENTITY_VISIBLE;
    if (lod && model->m_alpha == 255)
        lod->numLodChildrenRendered++;
    AddToLodRenderList(entity, dist);
    return ENTITY_INVISIBLE;
}

namespace {
// The 5 sector lists in PC_Scratch order (TERAMATI): sector
// buildings, repeat objects, repeat vehicles, repeat peds,
// sector dummies. Sector/dummy are null outside 0..0x77.
void BuildSectorLists(int32 x, int32 y, CPtrList* lists[5]) {
    CRepeatSector& repeat =
        CWorld::ms_aRepeatSectors[(x & 15) | ((y & 15) << 4)];
    lists[1] = &repeat.m_ptrListArray[2];
    lists[2] = &repeat.m_ptrListArray[0];
    lists[3] = &repeat.m_ptrListArray[1];
    if (x >= 0 && x <= 0x77 && y >= 0 && y <= 0x77) {
        CSector& sector = CWorld::ms_aSectors[y * 120 + x];
        lists[0] = &sector.m_buildingPtrListArray;
        lists[4] = &sector.m_dummyPtrListArray;
    } else {
        lists[0] = nullptr;
        lists[4] = nullptr;
    }
    // Original stores the array in PC_Scratch (quirk).
    std::memcpy(ext_PC_Scratch, lists, 5 * sizeof(CPtrList*));
}

template <typename Fn>
void ScanLists(CPtrList* lists[5], int32 count, Fn&& fn) {
    for (int32 i = 0; i < count; i++) {
        if (!lists[i])
            continue;
        for (CPtrNode* node = lists[i]->m_pHead; node;
             node = node->m_pNext) {
            CEntity* entity = static_cast<CEntity*>(node->m_pVoid);
            if (entity->m_nScanCode == CWorld::ms_nCurrentScanCode)
                continue;
            entity->m_nScanCode = CWorld::ms_nCurrentScanCode;
            fn(entity);
        }
    }
}
} // namespace

void CRenderer::ScanSectorList(int32 x, int32 y) {
    float centreX = (x - 60) * 50.0f + 25.0f;
    float centreY = (y - 60) * 50.0f + 25.0f;
    float dx = centreX - ms_vecCameraPosition.x;
    float dy = centreY - ms_vecCameraPosition.y;
    bool near = dx * dx + dy * dy < 10000.0f ||
                std::fabs(ext_LimitRadianAngle(
                    std::atan2(-dx, dy) - ms_fCameraHeading)) < 0.36f;
    CPtrList* lists[5];
    BuildSectorLists(x, y, lists);
    ScanLists(lists, 5, [&](CEntity* entity) {
        FlagWord(entity) &= ~(uint64(1) << 17);
        float dist = 0.0f;
        VisibilityState state = SetupEntityVisibility(entity, dist);
        switch (state) {
        case ENTITY_INVISIBLE:
            if (TypeOf(entity) == 4) {
                void* atomic = ModelInfoOf(entity)->AsAtomicModelInfoPtr();
                if (atomic &&
                    ((At<uint16>(atomic, 0x2C) & 0x7000) | 0x800) ==
                        0x2800)
                    FlagWord(entity) |= uint64(1) << 17;
                else
                    return;
            } else {
                return;
            }
            [[fallthrough]];
        case ENTITY_OFFSCREEN:
            if (!Flag(entity, 21))
                return;
            {
                CVector pos = PositionOf(entity);
                float limit = TypeOf(entity) == 2 &&
                                      (At<uint8>(entity, 0x56D) & 1)
                                  ? 200.0f
                                  : 30.0f;
                float ddx = ms_vecCameraPosition.x - pos.x;
                float ddy = ms_vecCameraPosition.y - pos.y;
                if (ddx > -limit && ddx < limit && ddy > -limit &&
                    ddy < limit && ms_nNoOfInVisibleEntities <= 0x94)
                    ms_aInVisibleEntityPtrs[ms_nNoOfInVisibleEntities++] =
                        reinterpret_cast<unsigned long long>(entity);
            }
            return;
        case ENTITY_VISIBLE:
            AddEntityToRenderList(entity, dist);
            return;
        case ENTITY_STREAM_MODEL:
            if (ext_ms_disableStreaming || !entity->GetIsOnScreen() ||
                ms_bInTheSky)
                return;
            {
                uint8 loadState = At<uint8>(
                    ext_ms_aInfoForModel,
                    entity->m_nModelIndex * 0x14 + 0x10);
                bool priority;
                if (loadState == 1)
                    priority = near;
                else
                    priority = near && !entity->IsEntityOccluded();
                if (priority) {
                    m_loadingPriority = true;
                } else if (m_loadingPriority &&
                           ext_ms_numModelsRequested > 0) {
                    return;
                }
                ext_RequestModel(entity->m_nModelIndex, 0);
            }
            return;
        }
    });
}

void CRenderer::ScanBigBuildingList(int32 x, int32 y) {
    if (x < 0 || x > 0x1D || y < 0 || y > 0x1D)
        return;
    float centreX = (x - 15) * 200.0f + 100.0f;
    float centreY = (y - 15) * 200.0f + 100.0f;
    float dx = centreX - ms_vecCameraPosition.x;
    float dy = centreY - ms_vecCameraPosition.y;
    bool behind = dx * dx + dy * dy >= 80000.0f &&
                  std::fabs(ext_LimitRadianAngle(
                      std::atan2(-dx, dy) - ms_fCameraHeading)) > 0.7f;
    CPtrList* lists[1] = {&CWorld::ms_aLodPtrLists[y * 30 + x]};
    ScanLists(lists, 1, [&](CEntity* entity) {
        float dist = 0.0f;
        VisibilityState state =
            SetupBigBuildingVisibility(entity, dist);
        if (state == ENTITY_VISIBLE) {
            AddEntityToRenderList(entity, dist + 0.01f);
            FlagWord(entity) &= ~(uint64(1) << 17);
        } else if (state == ENTITY_STREAM_MODEL) {
            if (!behind && !ext_ms_disableStreaming)
                ext_RequestModel(entity->m_nModelIndex, 0);
        }
    });
}

bool CRenderer::ShouldModelBeStreamed(CEntity* entity,
                                      const CVector& posn,
                                      float farClip) {
    if (!AreaMatches(entity))
        return false;
    CBaseModelInfo* model = ModelInfoOf(entity);
    if (CTimeInfo* time = model->GetTimeInfo()) {
        if (!ext_GetIsTimeInRange(time->m_on, time->m_off))
            return false;
    }
    CVector pos = PositionOf(entity);
    float dx = pos.x - posn.x;
    float dy = pos.y - posn.y;
    float dz = pos.z - posn.z;
    float dist = std::sqrt(dz * dz + (dx * dx + dy * dy));
    if (dist > At<float>(model->m_pColModel, 0x24) + farClip)
        return false;
    return model->m_lodDistance * CameraLodDistMultiplier() > dist;
}

void CRenderer::ScanPtrList_RequestModels(CPtrList& list) {
    CPtrList* lists[1] = {&list};
    ScanLists(lists, 1, [&](CEntity* entity) {
        if (ShouldModelBeStreamed(entity, ms_vecCameraPosition,
                                  ms_fFarClipPlane))
            ext_RequestModel(entity->m_nModelIndex, gStreamingFlags);
    });
}

void CRenderer::ScanSectorList_RequestModels(int32 x, int32 y) {
    if (x < 0 || x > 0x77 || y < 0 || y > 0x77)
        return;
    CSector& sector = CWorld::ms_aSectors[y * 120 + x];
    CRepeatSector& repeat =
        CWorld::ms_aRepeatSectors[(x & 15) | ((y & 15) << 4)];
    CPtrList* lists[3] = {&sector.m_buildingPtrListArray,
                          &sector.m_dummyPtrListArray,
                          &repeat.m_ptrListArray[2]};
    ScanLists(lists, 3, [&](CEntity* entity) {
        if (ShouldModelBeStreamed(entity, ms_vecCameraPosition,
                                  ms_fFarClipPlane))
            ext_RequestModel(entity->m_nModelIndex, gStreamingFlags);
    });
}

void CRenderer::RequestObjectsInDirection(const CVector& posn,
                                          float angle, int32) {
    // Identity-ish matrix built on the stack in the original:
    // right (1,0,0), up (0,0,1)... (TERAMATI stack stores).
    RwMatrixTag matrix{};
    float* m = reinterpret_cast<float*>(&matrix);
    m[0] = 1.0f;  // right.x
    m[5] = 1.0f;  // up.y
    m[10] = 1.0f; // at.z
    At<int32>(&matrix, 0xC) = -1; // row pad word (TERAMATI)
    RwV3d axisX = {1.0f, 0.0f, 0.0f};
    RwV3d axisZ = {0.0f, 0.0f, 1.0f};
    ext_RwMatrixRotate(&matrix, &axisX, 90.0f,
                       static_cast<RwOpCombineType>(0));
    ext_RwMatrixRotate(&matrix, &axisZ,
                       angle * 180.0f / 3.1415927f + 180.0f,
                       static_cast<RwOpCombineType>(2));
    ext_RwMatrixTranslate(&matrix, reinterpret_cast<const RwV3d*>(&posn),
                          static_cast<RwOpCombineType>(2));
    RequestObjectsInFrustum(&matrix, 0x20);
}

namespace {
// Shared frustum scan for RequestObjectsInFrustum (3-point
// polygon from the 300-scaled corners) and GetObjectsInFrustum
// (3-point polygon from the far corners).
void ScanFrustum(RwMatrixTag* matrix, float farClip, bool scaled,
                 void (*callback)(int32, int32)) {
    RwV3d points[13];
    BuildFrustumPoints(points, farClip);
    if (At<float>(matrix, 0x28) > 0.0f) {
        RwV3d tmp = points[1];
        points[1] = points[4];
        points[4] = tmp;
        tmp = points[2];
        points[2] = points[3];
        points[3] = tmp;
    }
    if (scaled) {
        ScalePoint300(points, 5, 1, farClip);
        ScalePoint300(points, 6, 2, farClip);
    }
    ext_RwV3dTransformPoints(points, points, 13, matrix);
    int a = scaled ? 5 : 1;
    int b = scaled ? 6 : 2;
    RwV2d polygon[3] = {
        {points[0].x / 50.0f + 60.0f, points[0].y / 50.0f + 60.0f},
        {points[a].x / 50.0f + 60.0f, points[a].y / 50.0f + 60.0f},
        {points[b].x / 50.0f + 60.0f, points[b].y / 50.0f + 60.0f},
    };
    ext_ScanWorld(polygon, 3, callback);
}

RwMatrixTag* CameraFrameMatrix() {
    void* frame = At<void*>(RwCamera(), 8);
    return reinterpret_cast<RwMatrixTag*>(
        reinterpret_cast<char*>(frame) + 0x20);
}
} // namespace

void CRenderer::RequestObjectsInFrustum(RwMatrixTag* matrix,
                                        int32 flags) {
    float farClip = At<float>(RwCamera(), 0xAC);
    IncrementScanCode();
    if (!matrix)
        matrix = CameraFrameMatrix();
    ms_vecCameraPosition = At<CVector>(matrix, 0x30);
    ms_fFarClipPlane = 300.0f;
    gStreamingFlags = flags;
    ScanFrustum(matrix, farClip, true,
                &CRenderer::ScanSectorList_RequestModels);
}

void CRenderer::ScanSectorList_ListModels(int32 x, int32 y) {
    CPtrList* lists[5];
    BuildSectorLists(x, y, lists);
    ScanLists(lists, 5, [&](CEntity* entity) {
        if (AreaMatches(entity))
            *gpEntityList++ = entity;
    });
}

void CRenderer::ScanSectorList_ListModelsVisible(int32 x, int32 y) {
    CPtrList* lists[5];
    BuildSectorLists(x, y, lists);
    ScanLists(lists, 5, [&](CEntity* entity) {
        if (AreaMatches(entity) && entity->IsVisible())
            *gpEntityList++ = entity;
    });
}

int32 CRenderer::GetObjectsInFrustum(CEntity** entities, float farClip,
                                     RwMatrixTag* matrix) {
    IncrementScanCode();
    bool hasMatrix = matrix != nullptr;
    if (!matrix)
        matrix = CameraFrameMatrix();
    ms_vecCameraPosition = CameraPosition();
    ms_fFarClipPlane = 300.0f;
    gpEntityList = entities;
    ScanFrustum(matrix, farClip, false,
                hasMatrix ? &CRenderer::ScanSectorList_ListModels
                          : &CRenderer::ScanSectorList_ListModelsVisible);
    return int32(gpEntityList - entities);
}
