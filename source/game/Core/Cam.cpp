// CCam — see Cam.h for scope/status. Bodies follow the arm64
// disassembly of the locked target build function by function;
// addresses in comments are the original entry points. External
// classes not yet reversed are reached through asm-labelled
// declarations carrying the original mangled names and raw field
// offsets (names for those offsets are BELUM TERBUKTI unless
// noted), the same pattern as Camera.cpp / Physical.cpp.
#include "Cam.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../Maths/Maths.h" // CrossProduct, Multiply3x3
#include "General.h"        // CGeneral::GetATanOfXY
#include "Pad.h"            // CPad
#include "Timer.h"          // CTimer
#include "World.h"          // CWorld, CColPoint

namespace {

template <typename T>
T& Field(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
const T& Field(const void* base, std::size_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

float Clamp(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}
float Mag2D(float x, float y) { return std::sqrt(x * x + y * y); }
float Mag(const CVector& v) {
    return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}

// CPlaceable position the way the original inlines it.
CVector PlaceablePos(const void* p) {
    const CPlaceable& pl = *static_cast<const CPlaceable*>(p);
    return pl.m_pMat ? CVector(pl.m_pMat->tx, pl.m_pMat->ty, pl.m_pMat->tz)
                     : pl.m_transform.m_translate;
}

} // namespace

// --- CCam statics (values TERAMATI from .data) ---
int32 CCam::CAM_BUMPED_SWING_PERIOD = 800;    // 0x885504
int32 CCam::CAM_BUMPED_END_TIME = 600;        // 0x885508
float CCam::CAM_BUMPED_DAMP_RATE = 0.95f;     // 0x88550C
float CCam::CAM_BUMPED_MOVE_MULT = 0.1f;      // 0x885510

// --- Camera.cpp TU globals used by CCam (defined here; the
// original TU is Core/Camera.cpp, Camera.cpp only externs them).
// Sizes/addresses TERAMATI from symtab; initial values from
// .data where non-zero. ---
struct SCamColVars {
    float m_f[6];
};
VALIDATE_SIZE(SCamColVars, 0x18);
SCamColVars gCamColVars[28] asm("gCamColVars");       // 0x885994, .data
SCamColVars* gpCamColVars asm("gpCamColVars");        // 0xBBBA20
uint8 gCurCamColVars asm("gCurCamColVars") = 5;       // 0x8858BC
float gCurDistForCam asm("gCurDistForCam") = 1.0f;    // 0x885520
CPad* currentPad asm("currentPad");                   // 0xBBA8C8
uint8 gHandShaker[0x3C0] asm("gHandShaker");          // 0xBBA4F8
float gLastCamDist asm("gLastCamDist");               // 0xBBB800
bool gForceCamBehindPlayer asm("gForceCamBehindPlayer"); // 0xBBB804
CVector gTargetCoordsForLookingBehind
    asm("gTargetCoordsForLookingBehind");             // 0xBBA8B8
bool gbFirstPersonRunThisFrame asm("gbFirstPersonRunThisFrame"); // 0xBBA4F0
bool gAllowScriptedFixedCameraCollision
    asm("gAllowScriptedFixedCameraCollision");        // 0xBBA8C4
bool gTopSphereCastTest asm("gTopSphereCastTest");    // 0x976081
bool gPlayerPedVisible asm("gPlayerPedVisible") = true; // 0x885418
int8 gbCineyCamMessageDisplayed asm("gbCineyCamMessageDisplayed") = 2; // 0x885419
bool gbBigWhiteDebugLightSwitchedOn
    asm("gbBigWhiteDebugLightSwitchedOn");            // 0xBC24AA
// DW ciney cam state; arrays indexed by DW mode slot 0..8
// (INFERENSI from size 36/9 and use).
int32 gLastFrameProcessedDWCineyCam
    asm("gLastFrameProcessedDWCineyCam") = -1;        // 0x885C40
int32 gDWCineyCamStartTime asm("gDWCineyCamStartTime") = -1; // 0x885C44
int32 gDWCineyCamEndTime asm("gDWCineyCamEndTime") = -1;     // 0x885C48
int32 gDWCamMaxDurationMs[9] asm("gDWCamMaxDurationMs") = {
    20000, 10000, 5000, 10000, 1, 1, 12000, 7000, 5000};     // 0x885C4C
float gMovieCamMinDist[9] asm("gMovieCamMinDist") = {
    3.0f, 3.0f, 1.0f, 3.0f, 5.0f, 3.0f, 3.0f, 3.0f, 3.0f};  // 0x885C70
float gMovieCamMaxDist[9] asm("gMovieCamMaxDist") = {
    185.0f, 100.0f, 100.0f, 100.0f, 30.0f,
    30.0f, 100.0f, 100.0f, 100.0f};                         // 0x885C94
int32 gDWLastModeForCineyCam asm("gDWLastModeForCineyCam") = -1; // 0x885518
bool gbExitCam[9] asm("gbExitCam");                   // 0xBBBA8C, size 9
CVector DWCineyCamLastPos asm("DWCineyCamLastPos");
CVector DWCineyCamLastFwd asm("DWCineyCamLastFwd");
CVector DWCineyCamLastUp asm("DWCineyCamLastUp");
CVector DWCineyCamLastRight asm("DWCineyCamLastRight");
float DWCineyCamLastFov asm("DWCineyCamLastFov");
float DWCineyCamLastNearClip asm("DWCineyCamLastNearClip");
// gIdleCam: 0xA8-byte CIdleCam; typed definition + ctor
// Init() in IdleCam.cpp, fields reached by offset here.
extern uint8 gIdleCam[] asm("gIdleCam");              // 0xBBB698
// gHCM: typed definition + ctor SetDefault() in
// HeliCamSettings.cpp; not referenced from this TU.
// gCrossHair: 0x58 bytes, offset access only. Weak: real definition is
// CWeaponEffects gCrossHair[2] in Weapons/WeaponEffects.cpp (same 0x58).
__attribute__((weak)) uint8 gCrossHair[0x58] asm("gCrossHair"); // 0xD2B070

namespace {
// File-local statics of the original Camera.cpp (mangled names
// TERAMATI). Types INFERENSI from use.
int32 DirectionIsLooking asm("_ZL18DirectionIsLooking");
int32 gLastCamMode asm("_ZL12gLastCamMode");
int32 gLastTime2PlayerCameraWasOK asm("_ZL27gLastTime2PlayerCameraWasOK");
int32 gLastTime2PlayerCameraCollided
    asm("_ZL30gLastTime2PlayerCameraCollided");
int32 gTimeDWBustedCamStarted asm("_ZL23gTimeDWBustedCamStarted");
CVector vecPedPosEst asm("_ZL12vecPedPosEst");
CVector vecPedPosTrend asm("_ZL14vecPedPosTrend");
CVector vecHeadCamOffset asm("_ZL16vecHeadCamOffset");
float ACQUIRED_FREEAIM_DIRECTION asm("_ZL26ACQUIRED_FREEAIM_DIRECTION");
float ACQUIRED_FREEAIM_PEDHEADING asm("_ZL27ACQUIRED_FREEAIM_PEDHEADING");
int32 ACQUIRED_FREEAIM_INCAR_IDLE_COUNTER
    asm("_ZL35ACQUIRED_FREEAIM_INCAR_IDLE_COUNTER");
} // namespace

// --- Player lookups ---
CPed* FindPlayerPed(int32 player);                    // 0x4EFAE0
CVehicle* FindPlayerVehicle(int32 player, bool arg);  // 0x4EFDEC
bool bIsLampPost(int32 model);                        // 0x4B035C
int32 ConvertPedNode2BoneTag(int32 node);             // (Ped.cpp)
bool FindSplinePathPositionFloat(float* a, float* b, float c, uint32& d)
    asm("_Z27FindSplinePathPositionFloatPfS_fRj");
bool FindSplinePathPositionVector(CVector* a, float* b, float c, uint32& d)
    asm("_Z28FindSplinePathPositionVectorP7CVectorPffRj");

// --- External methods (asm-labelled, original mangled names) ---
int32 CHID_GetInputType() asm("_ZN4CHID12GetInputTypeEv");
bool CHID_IsPressed(int32 mapping, float* weight)
    asm("_ZN4CHID9IsPressedE10HIDMappingPf");
extern int32 CHID_currentInstanceIndex asm("_ZN4CHID20currentInstanceIndexE");
bool CTouchInterface_IsTouched(int32 widget, void* delta, int32 a)
    asm("_ZN15CTouchInterface9IsTouchedENS_9WidgetIDsEP9CVector2Di");
int32 CControllerConfigManager_GetMouseButtonAssociatedWithAction(int32 action)
    asm("_ZN24CControllerConfigManager34GetMouseButtonAssociatedWithAction"
        "E18e_ControllerAction");
extern int32 MobileSettings_settings[] asm("_ZN14MobileSettings8settingsE");
extern uint8 CGame_currArea asm("_ZN5CGame8currAreaE");
bool CGameLogic_IsCoopGameGoingOn() asm("_ZN10CGameLogic17IsCoopGameGoingOnEv");
extern int32 CGameLogic_n2PlayerPedInFocus
    asm("_ZN10CGameLogic18n2PlayerPedInFocusE");
extern int32 CGameLogic_nPrintFocusHelpCounter
    asm("_ZN10CGameLogic22nPrintFocusHelpCounterE");
extern int32 CGameLogic_nPrintFocusHelpTimer
    asm("_ZN10CGameLogic20nPrintFocusHelpTimerE");
bool CCullZones_Cam1stPersonForPlayer()
    asm("_ZN10CCullZones21Cam1stPersonForPlayerEv");
extern float CDraw_ms_fAspectRatio asm("_ZN5CDraw15ms_fAspectRatioE");
extern uint8 CDraw_FadeValue asm("_ZN5CDraw9FadeValueE");
extern uint8 CPostEffects_m_bSpeedFXUserFlagCurrentFrame
    asm("_ZN12CPostEffects30m_bSpeedFXUserFlagCurrentFrameE");
extern float CTheScripts_fCameraHeadingWhenPlayerIsAttached
    asm("_ZN11CTheScripts34fCameraHeadingWhenPlayerIsAttachedE");
extern float CTheScripts_fCameraHeadingStepWhenPlayerIsAttached
    asm("_ZN11CTheScripts38fCameraHeadingStepWhenPlayerIsAttachedE");
extern uint8 CTimeCycle_m_CurrentColours[]
    asm("_ZN10CTimeCycle16m_CurrentColoursE");
extern void* CModelInfo_ms_modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern uint8 CCollision_bCamCollideWithVehicles
    asm("_ZN10CCollision23bCamCollideWithVehiclesE");
extern uint8 CCollision_bCamCollideWithPeds
    asm("_ZN10CCollision19bCamCollideWithPedsE");
extern uint8 CCollision_bCamCollideWithObjects
    asm("_ZN10CCollision22bCamCollideWithObjectsE");
extern float CCollision_relVelCamCollisionVehiclesSqr
    asm("_ZN10CCollision29relVelCamCollisionVehiclesSqrE");
void CColSphere_Set(void* sphere, float radius, const CVector& centre,
                    uint8 surface, uint8 piece, uint8 lighting)
    asm("_ZN10CColSphere3SetEfRK7CVectorhhh");
bool CWaterLevel_GetWaterLevel(float x, float y, float z, float* level,
                               bool a, CVector* normal)
    asm("_ZN11CWaterLevel13GetWaterLevelEfffPfbP7CVector");
bool CWaterLevel_GetWaterLevelNoWaves(float x, float y, float z,
                                      float* level, float* a, float* b)
    asm("_ZN11CWaterLevel20GetWaterLevelNoWavesEfffPfS0_S0_");
void CHandShaker_Process(void* shaker, float a)
    asm("_ZN11CHandShaker7ProcessEf");
extern char TheText[] asm("TheText");
uint16* CText_Get(void* text, const char* key) asm("_ZN5CText3GetEPKc");
void CHud_SetHelpMessage(const char* text, uint16* a, bool b, bool c,
                         bool d, uint32 e)
    asm("_ZN4CHud14SetHelpMessageEPKcPtbbbj");
extern uint8 CHud_m_Wants_To_Draw_Hud asm("_ZN4CHud19m_Wants_To_Draw_HudE");
extern uint8 CHud_m_BigMessage[] asm("_ZN4CHud12m_BigMessageE");
void CMessages_AddBigMessage(uint16* text, uint32 a, uint16 b)
    asm("_ZN9CMessages13AddBigMessageEPtjt");
extern char mod_HandlingManager[] asm("mod_HandlingManager");
void* cHandlingDataMgr_GetBoatPointer(void* mgr, uint8 index)
    asm("_ZN16cHandlingDataMgr14GetBoatPointerEh");

// CEntity / CPlaceable
void CPlaceable_AllocateMatrix(void* placeable)
    asm("_ZN10CPlaceable14AllocateMatrixEv");
void CSimpleTransform_UpdateMatrix(const void* transform, CMatrix* matrix)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
void CSimpleTransform_UpdateRwMatrix(const void* transform, void* rwMatrix)
    asm("_ZNK16CSimpleTransform14UpdateRwMatrixEP11RwMatrixTag");
void CMatrix_UpdateRwMatrix(const CMatrix* matrix, void* rwMatrix)
    asm("_ZNK7CMatrix14UpdateRwMatrixEP11RwMatrixTag");
void CMatrix_SetRotateZOnly(CMatrix* matrix, float angle)
    asm("_ZN7CMatrix14SetRotateZOnlyEf");
void* CEntity_GetColModel(void* entity) asm("_ZN7CEntity11GetColModelEv");
CVector CEntity_GetBoundCentre(const void* entity)
    asm("_ZNK7CEntity14GetBoundCentreEv");
void CEntity_RegisterReference(void* entity, CEntity** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void CEntity_CleanUpOldReference(void* entity, CEntity** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void CEntity_UpdateRpHAnim(void* entity) asm("_ZN7CEntity13UpdateRpHAnimEv");
void CEntity_UpdateRwFrame(void* entity) asm("_ZN7CEntity13UpdateRwFrameEv");

// CPed / CVehicle / tasks / weapons
bool CPed_IsPlayer(const CPed* ped) asm("_ZNK4CPed8IsPlayerEv");
void CPed_GetBonePosition(CPed* ped, CVector& out, uint32 bone, bool arg)
    asm("_ZN4CPed15GetBonePositionER5RwV3djb");
int32 CPed_GetWeaponSkill(CPed* ped) asm("_ZN4CPed14GetWeaponSkillEv");
void CPed_SetCurrentWeapon(CPed* ped, int32 weapon)
    asm("_ZN4CPed16SetCurrentWeaponE11eWeaponType");
void CPed_SetPedPositionInCar(CPed* ped)
    asm("_ZN4CPed19SetPedPositionInCarEv");
void CPed_PositionAttachedPed(CPed* ped)
    asm("_ZN4CPed19PositionAttachedPedEv");
bool CPedClothesDesc_HasVisibleNewHairCut(const void* desc, int32 a)
    asm("_ZN15CPedClothesDesc20HasVisibleNewHairCutEi");
void* CPedIntelligence_GetTaskDuck(const void* intel, bool a)
    asm("_ZNK16CPedIntelligence11GetTaskDuckEb");
void* CPedIntelligence_GetTaskHold(const void* intel, bool a)
    asm("_ZNK16CPedIntelligence11GetTaskHoldEb");
void* CPedIntelligence_GetTaskSwim(const void* intel)
    asm("_ZNK16CPedIntelligence11GetTaskSwimEv");
void* CPedIntelligence_GetTaskJetPack(const void* intel)
    asm("_ZNK16CPedIntelligence14GetTaskJetPackEv");
void* CPedIntelligence_GetTaskClimb(const void* intel)
    asm("_ZNK16CPedIntelligence12GetTaskClimbEv");
void* CPedIntelligence_GetTaskFighting(const void* intel)
    asm("_ZNK16CPedIntelligence15GetTaskFightingEv");
void* CPedIntelligence_GetTaskUseGun(const void* intel)
    asm("_ZNK16CPedIntelligence13GetTaskUseGunEv");
bool CPedIntelligence_GetUsingParachute(const void* intel)
    asm("_ZNK16CPedIntelligence17GetUsingParachuteEv");
void* CTaskManager_GetActiveTask(const void* manager)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");
void* CTaskManager_FindActiveTaskByType(const void* manager, int32 type)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
void CTaskSimpleClimb_GetCameraStickModifier(void* task, CPed* ped,
                                             float& a, float& b, float& c,
                                             float& d)
    asm("_ZN16CTaskSimpleClimb22GetCameraStickModifierEP4CPedRfS2_S2_S2_");
void CTaskSimpleClimb_GetCameraTargetPos(void* task, CPed* ped, CVector& out)
    asm("_ZN16CTaskSimpleClimb18GetCameraTargetPosEP4CPedR7CVector");
void CTaskComplexEnterCar_GetCameraStickModifier(void* task, CPed* ped,
                                                 float a, float& b, float& c,
                                                 float& d, float& e)
    asm("_ZN20CTaskComplexEnterCar22GetCameraStickModifierEP4CPedfRfS2_S2_"
        "S2_");
void IKChainManager_LookAt(void* mgr, char* name, CPed* ped, CEntity* entity,
                           int32 a, int32 b, CVector* pos, uint8 c, float d,
                           int32 e, int32 f, uint8 g)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih");
int32 CVehicle_GetVehicleAppearance(const CVehicle* vehicle)
    asm("_ZNK8CVehicle20GetVehicleAppearanceEv");
bool CVehicle_IsUpsideDown(const CVehicle* vehicle)
    asm("_ZNK8CVehicle12IsUpsideDownEv");
bool CVehicle_CanPedLeanOut(const CVehicle* vehicle, CPed* ped)
    asm("_ZNK8CVehicle13CanPedLeanOutEP4CPed");
bool CVehicle_CanUseCameraHeightSetting(CVehicle* vehicle)
    asm("_ZN8CVehicle25CanUseCameraHeightSettingEv");
void CAutomobile_SetHeliOrientation(CAutomobile* vehicle, float angle)
    asm("_ZN11CAutomobile18SetHeliOrientationEf");
void CBike_CalculateLeanMatrix(void* bike)
    asm("_ZN5CBike19CalculateLeanMatrixEv");
void* CWeaponInfo_GetWeaponInfo(int32 weapon, int8 skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
bool CWeapon_IsTypeMelee(const void* weapon)
    asm("_ZNK7CWeapon11IsTypeMeleeEv");
void CWeapon_Update(void* weapon, CPed* ped) asm("_ZN7CWeapon6UpdateEP4CPed");
CEntity* CWeapon_FindNearestTargetEntityWithScreenCoors(
    void* weapon, float a, float b, float c, CVector pos, float* d, float* e)
    asm("_ZN7CWeapon38FindNearestTargetEntityWithScreenCoorsEfff7CVectorPf"
        "S1_");
CEntity* CWeapon_PickTargetForHeatSeekingMissile(
    CVector a, CVector b, float c, CEntity* d, bool e, CEntity* f)
    asm("_ZN7CWeapon31PickTargetForHeatSeekingMissileE7CVectorS0_fP7CEntity"
        "bS2_");
extern float CWeapon_ms_fExtinguisherAimAngle
    asm("_ZN7CWeapon24ms_fExtinguisherAimAngleE");
void CWeaponEffects_MarkTarget(int32 a, CVector pos, uint8 r, uint8 g,
                               uint8 b, uint8 alpha, float size, uint8 c)
    asm("_ZN14CWeaponEffects10MarkTargetEi7CVectorhhhhfh");
void CWeaponEffects_ClearCrossHairImmediately(int32 a)
    asm("_ZN14CWeaponEffects25ClearCrossHairImmediatelyEi");
void CPlayerPed_FindNextWeaponLockOnTarget(CPlayerPed* ped, CEntity* entity,
                                           bool arg)
    asm("_ZN10CPlayerPed26FindNextWeaponLockOnTargetEP7CEntityb");
void CTaskSimpleGangDriveBy_ctor(void* task, CEntity* entity,
                                 const CVector* pos, float a, int8 b, int8 c,
                                 bool d)
    asm("_ZN22CTaskSimpleGangDriveByC1EP7CEntityPK7CVectorfaab");
void CTaskSimpleGangDriveBy_FireGun(void* task, CPed* ped)
    asm("_ZN22CTaskSimpleGangDriveBy7FireGunEP4CPed");
void CTaskSimpleGangDriveBy_dtor(void* task)
    asm("_ZN22CTaskSimpleGangDriveByD1Ev");
void CShadows_StoreShadowToBeRendered(uint8 a, void* texture, CVector* pos,
                                      float b, float c, float d, float e,
                                      int16 f, uint8 r, uint8 g, uint8 bl,
                                      float h, bool i, float j, void* shadow,
                                      bool k)
    asm("_ZN8CShadows23StoreShadowToBeRenderedEhP9RwTextureP7CVectorffffshhh"
        "fbfP15CRealTimeShadowb");

// RenderWare
void* GetAnimHierarchyFromSkinClump(void* clump)
    asm("_Z29GetAnimHierarchyFromSkinClumpP7RpClump");
int32 RpHAnimIDGetIndex(void* hierarchy, int32 id)
    asm("_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi");
void* RpHAnimHierarchyGetMatrixArray(void* hierarchy)
    asm("_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy");
void RwV3dTransformPoints(CVector* out, const CVector* in, int32 count,
                          const void* matrix)
    asm("_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag");
void RwMatrixScale(void* matrix, const CVector* scale, int32 combine)
    asm("_Z13RwMatrixScaleP11RwMatrixTagPK5RwV3d15RwOpCombineType");
bool TestMatrix(void* matrix) asm("_Z10TestMatrixP11RwMatrixTag");
RwCamera* RwCameraSetNearClipPlane(RwCamera* camera, float nearClip)
    asm("_Z24RwCameraSetNearClipPlaneP8RwCameraf");
struct SceneType {
    void* world;      // 0x00 (INFERENSI)
    RwCamera* camera; // 0x08
};
extern SceneType Scene asm("Scene");

extern uint8 g_InterestingEvents[] asm("g_InterestingEvents");

namespace {
// currentPad ? currentPad : CPad::GetPad(0) (TERAMATI pattern).
CPad* GetPad() { return currentPad ? currentPad : CPad::GetPad(0); }

// CPlaceable::GetMatrix() inline: allocate + update if needed.
CMatrix& EntityMatrix(void* entity) {
    CPlaceable& p = *static_cast<CPlaceable*>(entity);
    if (!p.m_pMat) {
        CPlaceable_AllocateMatrix(entity);
        CSimpleTransform_UpdateMatrix(&p.m_transform, p.m_pMat);
    }
    return *p.m_pMat;
}
// Entity type tag: (entity+0x5A) & 7; 2 = vehicle, 3 = ped
// (TERAMATI tests; names INFERENSI).
int32 EntityType(const void* entity) {
    return Field<uint8>(entity, 0x5A) & 7;
}
} // namespace

// --- Small functions ---

// 0x4B06A4
void CCam::Init() {
    // gIdleCam state (offsets TERAMATI, names BELUM TERBUKTI).
    Field<float>(gIdleCam, 0x74) = 70.0f; // 0x428C0000
    Field<int32>(gIdleCam, 0x1C) = 0;
    Field<int64>(gIdleCam, 0x20) = 0;
    Field<int64>(gIdleCam, 0x08) = 0;
    Field<float>(gIdleCam, 0x10) = -1.0f;
    Field<float>(gIdleCam, 0x14) = 0.0f;
    Field<int64>(gIdleCam, 0x00) = 0;
    Field<float>(gIdleCam, 0x30) = -1.0f;
    Field<float>(gIdleCam, 0x38) = -1.0f;
    Field<int32>(gIdleCam, 0x58) = 0;
    Field<int32>(gIdleCam, 0x5C) = 3;
    Field<float>(gIdleCam, 0x60) = -1.0f;
    Field<float>(gIdleCam, 0x64) = -1.0f;
    Field<float>(gIdleCam, 0x68) = -1.0f;
    Field<float>(gIdleCam, 0x40) = -1.0f;
    Field<int16>(gIdleCam, 0x7C) = 0;
    Field<float>(gIdleCam, 0x84) = -1.0f;
    Field<float>(gIdleCam, 0x28) = 1.0f;
    CPad* pad = currentPad ? currentPad : CPad::GetPad(0);
    Field<uint32>(pad, 0x134) = CTimer::m_snTimeInMilliseconds;
    Mode = MODE_FOLLOWPED;
    // TERAMATI 0x4B074C: Front.x=0, qword at +0x16C =
    // 0xBF80000000000000, i.e. Front=(0,0,-1) (quirk; r7
    // camera ctor diff @742 orig=00 rev=80 from (0,-1,0)).
    Front = CVector(0.0f, 0.0f, -1.0f);
    Up = CVector(0.0f, 0.0f, 1.0f);
    m_iDoCollisionChecksOnFrameNum = 1;
    m_iDoCollisionCheckEveryNumOfFrames = 9;
    m_fCameraHeightMultiplier = 0.75f;
    Beta = 0.0f; // device A/B r4: ctor leaves Beta zeroed
    BetaSpeed = 0.0f;
    Distance = 30.0f;
    Rotating = false;
    m_bCollisionChecksOn = true;
    m_bFixingBeta = false;
    m_fRadiusForDead = 1.5f; // A/B r3 byte @+0x62 = 0xC0
    m_fRealGroundDist = 0.0f;
    m_fPedBetweenCameraHeightOffset = 0.0f;
    m_fPlayerInFrontSyphonAngleOffSet = 0.34906587f; // 0x3EB2B8C3
    DirectionWasLooking = 3;
    m_fSyphonModeTargetZOffSet = 0.5f;
    m_iFrameNumWereAt = 0;
    m_fDimensionOfHighestNearCar = 0.0f;
    m_fCloseInPedHeightOffset = 0.0f;
    m_fCloseInPedHeightOffsetSpeed = 0.0f;
    m_fCloseInCarHeightOffset = 0.0f;
    m_fCloseInCarHeightOffsetSpeed = 0.0f;
    Beta_Targeting = 0.0f;
    X_Targetting = 0.0f;
    Y_Targetting = 0.0f;
    CarWeAreFocussingOn = 0; // r5 CCamera C1 diff @608 orig=00
    CarWeAreFocussingOnI = 0.0f;
    m_fCamBumpedHorz = 1.0f; // quirk: not zero (TERAMATI)
    m_fCamBumpedVert = 0.0f;
    m_nCamBumpedTime = 0;
    // Alpha (0x84) deliberately untouched (TERAMATI).
    AlphaSpeed = 0.0f;
    DistanceSpeed = 0.0f;
    CA_MIN_DISTANCE = 0.0f;
    CA_MAX_DISTANCE = 0.0f;
    m_pLastPedLookedAt = nullptr;
    m_pLastCarEntered = nullptr;
    ResetStatics = true;
    ResetKeyboardStatics = true;
    m_fTilt = 0.0f;
    m_fTiltSpeed = 0.0f;
    LookingBehind = false;
    LookingLeft = false;
    LookingRight = false;
    LookBehindCamWasInFront = false;
    std::memset(static_cast<void*>(m_aTargetHistoryPos), 0, 0x44); // history + times + count
    gPlayerPedVisible = true;
    gbCineyCamMessageDisplayed = 2;
    DirectionIsLooking = 3;
    gLastCamMode = -1;
    gLastTime2PlayerCameraWasOK = 0;
    gLastTime2PlayerCameraCollided = 0;
    TheCamera.m_bForceCinemaCam = false;
}

// 0x49FC78
bool CCam::Using3rdPersonMouseCam() {
    return CHID_GetInputType() == 2 && Mode == MODE_FOLLOWPED;
}

// 0x4B0664
bool CCam::GetWeaponFirstPersonOn() {
    CEntity* target = CamTargetEntity;
    if (!target)
        return false;
    // Entity type 3 (ped, INFERENSI) and per-weapon flag at
    // ped + weaponIndex*0x20 + 0x744 (offsets TERAMATI).
    if ((Field<uint8>(target, 0x5A) & 7) == 3)
        return Field<int8>(target,
                           Field<int8>(target, 0x8DC) * 0x20 + 0x744) != 0;
    return false;
}

// 0x4B0608
bool CCam::GetBoatLook_L_R_HeightOffset(float& offset) {
    if (!CamTargetEntity)
        return false;
    void* modelInfo = CModelInfo_ms_modelInfoPtrs[
        Field<int16>(CamTargetEntity, 0x32)];
    void* boat = cHandlingDataMgr_GetBoatPointer(
        mod_HandlingManager, Field<uint8>(modelInfo, 0x7A));
    if (!boat)
        return false;
    offset = Field<float>(boat, 0x20);
    return true;
}

// 0x4B02B4
void CCam::GetVectorsReadyForRW() {
    Up = CVector(0.0f, 0.0f, 1.0f);
    Front.Normalise();
    if (Front.x == 0.0f && Front.y == 0.0f) {
        // 0x38D1B717 = 0.0001f (TERAMATI bit pattern)
        Front.x = 0.0001f;
        Front.y = 0.0001f;
    }
    CVector right = CrossProduct(Front, Up);
    right.Normalise();
    Up = CrossProduct(right, Front);
}

// 0x4BF800
void CCam::DoCamBump(float horz, float vert) {
    m_fCamBumpedHorz = horz;
    m_fCamBumpedVert = vert;
    m_nCamBumpedTime =
        static_cast<int32>(CTimer::m_snTimeInMilliseconds);
}

// 0x4B13C0: tail-call LookRight(false) (TERAMATI).
bool CCam::LookLeft() { return LookRight(false); }

// Stubs in the original (TERAMATI): DW dog-fight/fish cams only
// clear TheCamera.m_bUseNearClipScript and report finished.
bool CCam::Process_DW_DogFightCam(bool) { // 0x4AE2A8
    TheCamera.m_bUseNearClipScript = false;
    return false;
}
bool CCam::Process_DW_FishCam(bool) { // 0x4AE2BC
    TheCamera.m_bUseNearClipScript = false;
    return false;
}
bool CCam::IsTargetInWater(const CVector&) { return false; } // 0x4C0CEC
CVector CCam::DoAverageOnVector(const CVector&) {            // 0x4C0CF4
    return CVector(0.0f, 0.0f, 0.0f);
}
void CCam::Process_BehindCar(const CVector&, float, float, float) {} // 0x4C0D04
bool CCam::ProcessArrestCamTwo() { return true; } // 0x4C0D10

float PLAYERPED_LEVEL_SMOOTHING_CONST_INV
    asm("PLAYERPED_LEVEL_SMOOTHING_CONST_INV") = 0.6f;   // 0x885424
float PLAYERPED_TREND_SMOOTHING_CONST_INV
    asm("PLAYERPED_TREND_SMOOTHING_CONST_INV") = 0.8f;   // 0x885428
float PLAYERFIGHT_LEVEL_SMOOTHING_CONST
    asm("PLAYERFIGHT_LEVEL_SMOOTHING_CONST") = 0.9f;     // 0x88542C
float PLAYERFIGHT_TREND_SMOOTHING_CONST
    asm("PLAYERFIGHT_TREND_SMOOTHING_CONST") = 0.5f;     // 0x885430

// 0x49EEBC
void CCam::Process() {
    uint8 interesting = g_InterestingEvents[0x14C];
    g_InterestingEvents[0x14C] = interesting & 0xFE;
    if (TheCamera.Cams[TheCamera.ActiveCam].Mode != MODE_FOLLOWPED) {
        g_InterestingEvents[0x14C] = interesting & 0xFE; // quirk: twice
        Field<int32>(gIdleCam, 0x98) = 0;
    }
    if (!CamTargetEntity) {
        CamTargetEntity = TheCamera.pTargetEntity;
        CEntity_RegisterReference(CamTargetEntity, &CamTargetEntity);
    }
    if (gCrossHair[0x28] == 1) {
        CPed* player = FindPlayerPed(-1);
        void* vehicle = player ? Field<void*>(player, 0x708) : nullptr;
        if (!vehicle || Field<int16>(vehicle, 0x32) != 0x208)
            CWeaponEffects_ClearCrossHairImmediately(0);
    }
    m_iFrameNumWereAt = m_iFrameNumWereAt < m_iDoCollisionCheckEveryNumOfFrames
                            ? m_iFrameNumWereAt + 1
                            : 1;
    m_bCollisionChecksOn = m_iFrameNumWereAt == m_iDoCollisionChecksOnFrameNum;

    CVector targetPos;
    float heading = 0.0f;
    if (!m_bCamLookingAtVector) {
        CEntity* target = CamTargetEntity;
        if (EntityType(target) != 2) { // not a vehicle
            if (target == reinterpret_cast<CEntity*>(FindPlayerPed(-1))) {
                CPed* player = FindPlayerPed(-1);
                targetPos = PlaceablePos(player);
                void* climb = CPedIntelligence_GetTaskClimb(
                    Field<void*>(player, 0x538));
                if (climb)
                    CTaskSimpleClimb_GetCameraTargetPos(climb, player,
                                                        targetPos);
                float dx = vecPedPosEst.x - targetPos.x;
                float dy = vecPedPosEst.y - targetPos.y;
                float dz = vecPedPosEst.z - targetPos.z;
                bool snap = CTimer::ms_fTimeStep < 0.2f ||
                            dx * dx + dy * dy + dz * dz > 9.0f ||
                            (CHID_GetInputType() == 2 &&
                             Mode == MODE_FOLLOWPED);
                if (!snap) {
                    bool smooth = true;
                    if (FindPlayerPed(-1)) {
                        CVehicle* vehicle = FindPlayerVehicle(-1, false);
                        if (vehicle &&
                            static_cast<uint32>(
                                Field<int32>(vehicle, 0x738) - 3) > 1) {
                            if (TheCamera.m_bCamDirectlyInFront ||
                                GetPad()->IsFlyingRCVehicle() ||
                                TheCamera.m_bCamDirectlyBehind)
                                smooth = false;
                        } else if (vehicle) {
                            smooth = false;
                        } else if (TheCamera.m_bCamDirectlyInFront ||
                                   TheCamera.m_bCamDirectlyBehind) {
                            smooth = false;
                        }
                    } else if (TheCamera.m_bCamDirectlyInFront ||
                               TheCamera.m_bCamDirectlyBehind) {
                        smooth = false;
                    }
                    if (smooth) {
                        CPed* ped = FindPlayerPed(-1);
                        void* fighting = CPedIntelligence_GetTaskFighting(
                            Field<void*>(ped, 0x538));
                        if (fighting && Mode == MODE_AIMWEAPON) {
                            float keep = std::pow(
                                PLAYERFIGHT_LEVEL_SMOOTHING_CONST,
                                CTimer::ms_fTimeStep);
                            float take = 1.0f - keep;
                            targetPos.x = take * targetPos.x +
                                          vecPedPosEst.x * keep;
                            targetPos.y = take * targetPos.y +
                                          vecPedPosEst.y * keep;
                            targetPos.z = take * targetPos.z +
                                          vecPedPosEst.z * keep;
                            vecPedPosTrend.x = 0.0f;
                            vecPedPosTrend.y = 0.0f;
                        } else {
                            float step = CTimer::ms_fTimeStep;
                            float level = 1.0f - std::pow(
                                PLAYERPED_LEVEL_SMOOTHING_CONST_INV, step);
                            float trend = 1.0f - std::pow(
                                PLAYERPED_TREND_SMOOTHING_CONST_INV, step);
                            float newX = (1.0f - level) *
                                             (vecPedPosEst.x +
                                              vecPedPosTrend.x * step) +
                                         targetPos.x * level;
                            float newY = (1.0f - level) *
                                             (vecPedPosEst.y +
                                              vecPedPosTrend.y * step) +
                                         targetPos.y * level;
                            float denom = step <= 1.0f ? 1.0f : step;
                            vecPedPosTrend.x =
                                (1.0f / denom) * trend *
                                    (newX - vecPedPosEst.x) +
                                vecPedPosTrend.x * (1.0f - trend);
                            vecPedPosTrend.y =
                                (1.0f / denom) * trend *
                                    (newY - vecPedPosEst.y) +
                                vecPedPosTrend.y * (1.0f - trend);
                            targetPos.x = newX;
                            targetPos.y = newY;
                        }
                    } else {
                        vecPedPosTrend.x = 0.0f;
                        vecPedPosTrend.y = 0.0f;
                    }
                } else {
                    vecPedPosTrend.x = 0.0f;
                    vecPedPosTrend.y = 0.0f;
                }
                vecPedPosTrend.z = 0.0f;
                vecPedPosEst = targetPos;
            } else {
                targetPos = PlaceablePos(target);
            }
            CMatrix& matrix = EntityMatrix(target);
            heading = (matrix.xy == 0.0f && matrix.yy == 0.0f)
                          ? 0.0f
                          : CGeneral::GetATanOfXY(matrix.xy, matrix.yy);
            SpeedVar = 0.0f;
        } else { // vehicle target
            targetPos = PlaceablePos(target);
            CMatrix& matrix = EntityMatrix(target);
            heading = (matrix.xy == 0.0f && matrix.yy == 0.0f)
                          ? 0.0f
                          : CGeneral::GetATanOfXY(matrix.xy, matrix.yy);
            CVector forward(matrix.xy, matrix.yy, 0.0f);
            forward.Normalise();
            float len = Mag2D(forward.x, forward.y);
            if (len != 0.0f) {
                forward.x /= len;
                forward.y /= len;
            }
            float along = forward.x * Field<float>(target, 0x68) +
                          forward.y * Field<float>(target, 0x6C);
            float speed;
            if (along <= 0.0f) {
                speed = -std::min(std::sqrt(along * along) / 1.8f, 0.5f);
            } else {
                speed = std::min(along / 0.9f, 1.0f);
            }
            SpeedVar = SpeedVar * 0.895f + 0.105f * speed;
            if (DirectionWasLooking != 3) {
                if (GetPad()->GetLookBehindForCar() &&
                    !GetPad()->GetLookLeft(false) &&
                    !GetPad()->GetLookRight(false))
                    TheCamera.m_bCamDirectlyBehind = true;
            }
        }
    } else {
        targetPos = m_cvecCamFixedModeVector;
    }

    DirectionWasLooking = DirectionIsLooking;
    DirectionIsLooking = 3;
    if (&TheCamera.Cams[TheCamera.ActiveCam] == this && Mode < 0x36) {
        // Modes {3,16,18,22} take the vehicle look branch.
        bool vehicleMode = Mode == MODE_BEHINDCAR ||
                           Mode == MODE_1STPERSON ||
                           Mode == MODE_CAM_ON_A_STRING ||
                           Mode == MODE_BEHINDBOAT;
        if (!vehicleMode) {
            if (Mode == MODE_FOLLOWPED &&
                EntityType(CamTargetEntity) == 3) {
                if (!GetPad()->GetLookBehindForPed()) {
                    if (DirectionWasLooking != 3)
                        gCurDistForCam = 1.0f;
                } else {
                    DirectionIsLooking = 0;
                    if (TheCamera.m_uiTransitionState == 0 &&
                        DirectionWasLooking != 0) {
                        TheCamera.m_bJust_Switched = 1;
                    }
                }
            } else if (Mode == MODE_AIMWEAPON) {
                if (DirectionWasLooking != 3)
                    gCurDistForCam = 1.0f;
            }
        } else if (EntityType(CamTargetEntity) == 2) {
            bool lookLeft = true;
            bool lookRight = false;
            int32 appearance =
                CVehicle_GetVehicleAppearance(
                    reinterpret_cast<CVehicle*>(CamTargetEntity));
            if (appearance != 3 && appearance != 5) {
                lookLeft = !GetPad()->GetLookLeft(true);
                lookRight = GetPad()->GetLookRight(true);
            }
            if (!GetPad()->GetLookBehindForCar()) {
                if (!lookLeft) {
                    TheCamera.m_uiTransitionState = 0;
                    TheCamera.m_vecDoingSpecialInterPolation = false;
                    TheCamera.m_bWaitForInterpolToFinish = false;
                    DirectionIsLooking = 1;
                    if (DirectionWasLooking != 1)
                        TheCamera.m_bJust_Switched = 1;
                } else if (!lookRight) {
                    DirectionIsLooking = DirectionWasLooking;
                    if (DirectionIsLooking != 3) {
                        TheCamera.m_bJust_Switched = 1;
                        DirectionIsLooking = 3;
                    }
                } else {
                    TheCamera.m_uiTransitionState = 0;
                    TheCamera.m_vecDoingSpecialInterPolation = false;
                    TheCamera.m_bWaitForInterpolToFinish = false;
                    DirectionIsLooking = DirectionWasLooking;
                    if (DirectionIsLooking != 2) {
                        TheCamera.m_bJust_Switched = 1;
                        DirectionIsLooking = 2;
                    }
                }
            } else {
                TheCamera.m_uiTransitionState = 0;
                TheCamera.m_vecDoingSpecialInterPolation = false;
                TheCamera.m_bWaitForInterpolToFinish = false;
                DirectionIsLooking = 0;
                if (DirectionWasLooking != 0)
                    TheCamera.m_bJust_Switched = 1;
            }
        } else if (Mode == MODE_AIMWEAPON) {
            if (DirectionWasLooking != 3)
                gCurDistForCam = 1.0f;
        } else if (Mode == MODE_FOLLOWPED &&
                   EntityType(CamTargetEntity) == 3) {
            if (!GetPad()->GetLookBehindForPed()) {
                if (DirectionWasLooking != 3)
                    gCurDistForCam = 1.0f;
            } else {
                DirectionIsLooking = 0;
                if (TheCamera.m_uiTransitionState == 0 &&
                    DirectionWasLooking != 0)
                    TheCamera.m_bJust_Switched = 1;
            }
        }
    }
    if (TheCamera.m_bJust_Switched) {
        TheCamera.m_bResetOldMatrix = true;
        gCurDistForCam = 1.0f;
    }
    // Speed FX only in modes {3,16,18,22,49} (TERAMATI mask).
    if (Mode > 0x31 ||
        !(Mode == MODE_BEHINDCAR || Mode == MODE_1STPERSON ||
          Mode == MODE_CAM_ON_A_STRING || Mode == MODE_BEHINDBOAT ||
          Mode == MODE_TWOPLAYER_IN_CAR_AND_SHOOTING))
        CPostEffects_m_bSpeedFXUserFlagCurrentFrame = 0;
    gbFirstPersonRunThisFrame = false;

    // Float args are heading/SpeedVar/0 at the original call
    // sites (INFERENSI; most callees ignore them).
    switch (Mode) {
    case MODE_BEHINDCAR:
    case MODE_CAM_ON_A_STRING:
    case MODE_BEHINDBOAT:
        Process_FollowCar_SA(targetPos, heading, SpeedVar, 0.0f, false);
        break;
    case MODE_FOLLOWPED:
        CHID_GetInputType();
        Process_FollowPed_SA(targetPos, heading, SpeedVar, 0.0f, false);
        break;
    case MODE_SNIPER:
    case MODE_M16_1STPERSON:
    case MODE_HELICANNON_1STPERSON:
    case MODE_CAMERA:
        Process_M16_1stPerson(targetPos, heading, SpeedVar, 0.0f);
        break;
    case MODE_ROCKETLAUNCHER:
        Process_Rocket(targetPos, heading, SpeedVar, 0.0f, false);
        break;
    case MODE_ROCKETLAUNCHER_HS:
        Process_Rocket(targetPos, heading, SpeedVar, 0.0f, true);
        break;
    case MODE_WHEELCAM:
        Process_WheelCam(targetPos, heading, SpeedVar, 0.0f);
        break;
    case MODE_FIXED:
        Process_Fixed(targetPos, heading, SpeedVar, 0.0f);
        break;
    case MODE_1STPERSON:
        Process_1stPerson(targetPos, heading, SpeedVar, 0.0f);
        break;
    case MODE_FLYBY:
        Process_FlyBy(targetPos, heading, SpeedVar, 0.0f);
        break;
    case MODE_PED_DEAD_BABY:
        ProcessPedsDeadBaby();
        TheCamera.m_bPlayerIsInGarage = false;
        TheCamera.m_bJustCameOutOfGarage = false;
        break;
    case MODE_ARRESTCAM_ONE:
        ProcessArrestCamOne();
        break;
    case MODE_ARRESTCAM_TWO:
        break;
    case MODE_SPECIAL_FIXED_FOR_SYPHON:
        Process_SpecialFixedForSyphon(targetPos, heading, SpeedVar, 0.0f);
        break;
    case MODE_SNIPER_RUNABOUT:
    case MODE_ROCKETLAUNCHER_RUNABOUT:
    case MODE_1STPERSON_RUNABOUT:
    case MODE_M16_1STPERSON_RUNABOUT:
    case MODE_ROCKETLAUNCHER_RUNABOUT_HS:
        Process_1rstPersonPedOnPC(targetPos, heading, SpeedVar, 0.0f);
        break;
    case MODE_EDITOR:
        Process_Editor(targetPos, heading, SpeedVar, 0.0f);
        break;
    case MODE_ATTACHCAM:
        Process_AttachedCam();
        break;
    case MODE_TWOPLAYER:
        Process_Cam_TwoPlayer();
        break;
    case MODE_TWOPLAYER_IN_CAR_AND_SHOOTING:
        Process_Cam_TwoPlayer_InCarAndShooting();
        break;
    case MODE_TWOPLAYER_SEPARATE_CARS:
        Process_Cam_TwoPlayer_Separate_Cars();
        break;
    case MODE_AIMWEAPON:
    case MODE_AIMWEAPON_FROMCAR:
    case MODE_AIMWEAPON_ATTACHED:
        Process_AimWeapon(targetPos, heading, SpeedVar, 0.0f);
        break;
    case MODE_TWOPLAYER_SEPARATE_CARS_TOPDOWN:
        Process_Cam_TwoPlayer_Separate_Cars_TopDown();
        break;
    case MODE_DW_HELI_CHASE:
        Process_DW_HeliChaseCam(false);
        break;
    case MODE_DW_CAM_MAN:
        Process_DW_CamManCam(false);
        break;
    case MODE_DW_BIRDY:
        Process_DW_BirdyCam(false);
        break;
    case MODE_DW_PLANE_SPOTTER:
        Process_DW_PlaneSpotterCam(false);
        break;
    case MODE_DW_DOG_FIGHT:
    case MODE_DW_FISH:
        TheCamera.m_bUseNearClipScript = false;
        break;
    case MODE_DW_PLANECAM1:
        Process_DW_PlaneCam1(false);
        break;
    case MODE_DW_PLANECAM2:
        Process_DW_PlaneCam2(false);
        break;
    case MODE_DW_PLANECAM3:
        Process_DW_PlaneCam3(false);
        break;
    default:
        Front = CVector(0.0f, 1.0f, 0.0f);
        Source = CVector(0.0f, 0.0f, 0.0f);
        Up = CVector(0.0f, 0.0f, 1.0f);
        break;
    }
    gLastCamMode = Mode;
    if (static_cast<uint32>(gLastCamMode - MODE_DW_HELI_CHASE) > 8)
        gDWLastModeForCineyCam = -1;
    m_fTrueBeta = CGeneral::GetATanOfXY(
        Source.x - m_cvecTargetCoorsForFudgeInter.x,
        Source.y - m_cvecTargetCoorsForFudgeInter.y);
    m_fTrueAlpha = CGeneral::GetATanOfXY(
        Mag2D(Source.y - m_cvecTargetCoorsForFudgeInter.y,
              Source.x - m_cvecTargetCoorsForFudgeInter.x),
        Source.z - m_cvecTargetCoorsForFudgeInter.z);
    if (TheCamera.m_uiTransitionState == 0)
        KeepTrackOfTheSpeed(Source, m_cvecTargetCoorsForFudgeInter, Up,
                            m_fTrueAlpha, m_fTrueBeta, FOV);
    LookingRight = false;
    LookingBehind = false;
    LookingLeft = false;
    SourceBeforeLookBehind = Source;
    if (&TheCamera.Cams[TheCamera.ActiveCam] == this) {
        if (DirectionIsLooking == 2)
            LookRight(true);
        else if (DirectionIsLooking == 1)
            LookRight(false);
        else if (DirectionIsLooking == 0)
            LookBehind();
        DirectionWasLooking = DirectionIsLooking;
    }
    if (TheCamera.m_bFOVScript) {
        FOV = TheCamera.m_MyFOV;
        TheCamera.m_bFOVScript = false;
    }
    if (TheCamera.m_bVectorMoveScript) {
        Source = TheCamera.m_VectorMoveScript;
        TheCamera.m_bVectorMoveScript = false;
    }
    if (TheCamera.m_bVectorTrackScript) {
        Front = CVector(TheCamera.m_VectorTrackScript.x - Source.x,
                        TheCamera.m_VectorTrackScript.y - Source.y,
                        TheCamera.m_VectorTrackScript.z - Source.z);
        Front.Normalise();
        GetVectorsReadyForRW();
        TheCamera.m_bVectorTrackScript = false;
    }
}

float BOAT_1STPERSON_LR_OFFSETZ asm("BOAT_1STPERSON_LR_OFFSETZ") = 0.2f;
float BOAT_1STPERSON_L_OFFSETX asm("BOAT_1STPERSON_L_OFFSETX") = 0.7f;
float BOAT_1STPERSON_R_OFFSETX asm("BOAT_1STPERSON_R_OFFSETX") = 0.3f;

namespace {
// Shared collision-flag setup (TERAMATI in LookBehind/LookRight):
// ignore the target, extra-ignore its trailer (vehicle+0x640,
// INFERENSI), collide with vehicles always, peds/objects only
// when slow; relVel threshold 0.01 slow / 1.0 fast.
void SetupCamCollision(CEntity* target) {
    CWorld::pIgnoreEntity = target;
    TheCamera.m_numExtrasEntitysToIgnore = 0;
    CCollision_bCamCollideWithVehicles = 1;
    float speedSqr = Field<float>(target, 0x68) * Field<float>(target, 0x68) +
                     Field<float>(target, 0x6C) * Field<float>(target, 0x6C) +
                     Field<float>(target, 0x70) * Field<float>(target, 0x70);
    bool slow = speedSqr <= 0.04f;
    CCollision_relVelCamCollisionVehiclesSqr = slow ? 0.01f : 1.0f;
    CCollision_bCamCollideWithPeds = slow;
    CCollision_bCamCollideWithObjects = slow;
    CEntity* trailer = Field<CEntity*>(target, 0x640);
    if (trailer) {
        TheCamera.m_numExtrasEntitysToIgnore = 1;
        TheCamera.m_pExtrasEntitysToIgnore[0] = trailer;
    }
}
} // namespace

// 0x4AF034
void CCam::KeepTrackOfTheSpeed(const CVector& source, const CVector& target,
                               const CVector& up, const float& alpha,
                               const float& beta, const float& fov) {
    // Function-local statics, initialised from first call's args
    // (TERAMATI guard pattern; names from mangled symbols).
    static CVector PreviousSource = source;
    static CVector PreviousTarget = target;
    static CVector PreviousUp = up;
    static float PreviousBeta = beta;
    static float PreviousAlpha = alpha;
    static float PreviousFov = fov;
    if (TheCamera.m_bJust_Switched) {
        PreviousSource = source;
        PreviousTarget = target;
        PreviousUp = up;
    }
    m_cvecSourceSpeedOverOneFrame = CVector(
        source.x - PreviousSource.x, source.y - PreviousSource.y,
        source.z - PreviousSource.z);
    m_cvecTargetSpeedOverOneFrame = CVector(
        target.x - PreviousTarget.x, target.y - PreviousTarget.y,
        target.z - PreviousTarget.z);
    m_cvecUpOverOneFrame = CVector(up.x - PreviousUp.x, up.y - PreviousUp.y,
                                   up.z - PreviousUp.z);
    m_fFovSpeedOverOneFrame = fov - PreviousFov;
    const float pi = 3.1415927f;
    float betaDiff = beta - PreviousBeta;
    m_fBetaSpeedOverOneFrame = betaDiff;
    if (betaDiff >= pi) {
        do {
            betaDiff -= 6.2831855f;
        } while (betaDiff >= pi);
        m_fBetaSpeedOverOneFrame = betaDiff;
    }
    if (betaDiff < -pi) {
        do {
            betaDiff += 6.2831855f;
        } while (betaDiff < -pi);
        m_fBetaSpeedOverOneFrame = betaDiff;
    }
    float alphaDiff = alpha - PreviousAlpha;
    m_fAlphaSpeedOverOneFrame = alphaDiff;
    if (alphaDiff >= pi) {
        do {
            alphaDiff -= 6.2831855f;
        } while (alphaDiff >= pi);
        m_fAlphaSpeedOverOneFrame = alphaDiff;
    }
    if (alphaDiff < -pi) {
        do {
            alphaDiff += 6.2831855f;
        } while (alphaDiff < -pi);
        m_fAlphaSpeedOverOneFrame = alphaDiff;
    }
    PreviousSource = source;
    PreviousTarget = target;
    PreviousUp = up;
    PreviousBeta = beta;
    PreviousAlpha = alpha;
    PreviousFov = fov;
}

// 0x4AFBF0 (LookLeft is LookRight(false))
bool CCam::LookRight(bool right) {
    float angle = right ? 1.5707964f : -1.5707964f;
    CEntity* target = CamTargetEntity;
    int32 type = EntityType(target);
    // Vehicle modes {3,18,22} (mask 0x440008, TERAMATI).
    bool vehicleMode = (Mode == MODE_BEHINDCAR ||
                        Mode == MODE_CAM_ON_A_STRING ||
                        Mode == MODE_BEHINDBOAT) &&
                       type == 2;
    if (right)
        LookingRight = true;
    else
        LookingLeft = true;
    if (type != 3 && !vehicleMode &&
        !(Mode == MODE_1STPERSON && type == 2))
        return false;
    if (vehicleMode) {
        CVector pos = PlaceablePos(target);
        float dist = 9.0f;
        if (Mode == MODE_BEHINDBOAT) {
            float offset;
            if (GetBoatLook_L_R_HeightOffset(offset) &&
                !CCullZones_Cam1stPersonForPlayer())
                Source.z = pos.z + offset;
        } else if (Mode == MODE_CAM_ON_A_STRING) {
            dist = CA_MAX_DISTANCE;
        }
        CMatrix& matrix = EntityMatrix(target);
        CVector forward(matrix.xy, matrix.yy, matrix.zy);
        forward.Normalise();
        float heading = CGeneral::GetATanOfXY(forward.x, forward.y);
        Source.x = pos.x + std::cos(angle + heading) * dist;
        Source.y = pos.y + std::sin(angle + heading) * dist;
        float sourceZ = Source.z;
        SetupCamCollision(target);
        CVector targetPos = pos;
        TheCamera.CameraColDetAndReact(&Source, &targetPos);
        CWorld::pIgnoreEntity = nullptr;
        // Source.z clamped to [old, targetZ+0.1] (TERAMATI).
        float z = std::min(sourceZ, m_cvecTargetCoorsForFudgeInter.z + 0.1f);
        Source.z = std::max(z, Source.z);
        CVector entityPos = PlaceablePos(target);
        Front.x = entityPos.x - Source.x;
        Front.y = entityPos.y - Source.y;
        Front.z = entityPos.z - Source.z + 1.1f;
        if (Mode == MODE_BEHINDBOAT)
            Front.z += 1.2f;
        GetVectorsReadyForRW();
    } else if (Mode == MODE_1STPERSON && type == 2) {
        RwCameraSetNearClipPlane(Scene.camera, 0.05f);
        if (Field<int32>(target, 0x734) == 5) { // boat (INFERENSI)
            CPed* driver = Field<CPed*>(target, 0x5A0);
            if (!driver) {
                Source.z -= 0.5f;
            } else {
                CPed_SetPedPositionInCar(driver);
                void* rwObject = Field<void*>(driver, 0x20);
                if (rwObject) {
                    CPlaceable& placeable =
                        *reinterpret_cast<CPlaceable*>(driver);
                    void* rwMatrix =
                        Field<char*>(rwObject, 8) + 0x20;
                    if (!placeable.m_pMat)
                        CSimpleTransform_UpdateRwMatrix(
                            &placeable.m_transform, rwMatrix);
                    else
                        CMatrix_UpdateRwMatrix(placeable.m_pMat, rwMatrix);
                }
                CEntity_UpdateRwFrame(driver);
                CEntity_UpdateRpHAnim(driver);
                CVector bonePos(0.0f, 0.0f, 0.0f);
                CPed_GetBonePosition(driver, bonePos, 4, true);
                float offsetX = right ? BOAT_1STPERSON_L_OFFSETX
                                      : BOAT_1STPERSON_R_OFFSETX;
                CMatrix& matrix = EntityMatrix(target);
                bonePos.x += matrix.xx * offsetX;
                bonePos.y += matrix.yx * offsetX;
                bonePos.z += matrix.zx * offsetX;
                bonePos.x += matrix.xz * BOAT_1STPERSON_LR_OFFSETZ;
                bonePos.y += matrix.yz * BOAT_1STPERSON_LR_OFFSETZ;
                bonePos.z += matrix.zz * BOAT_1STPERSON_LR_OFFSETZ;
                Source = bonePos;
            }
        }
        if (Field<int32>(target, 0x734) != 9) {
            CMatrix& matrix = EntityMatrix(target);
            Source.x -= 0.35f * matrix.xx;
            Source.y -= 0.35f * matrix.yx;
            Source.z -= 0.35f * matrix.zx;
        }
        CMatrix& matrix = EntityMatrix(target);
        Up = CVector(matrix.xz, matrix.yz, matrix.zz);
        Up.Normalise();
        Front = CVector(matrix.xy, matrix.yy, matrix.zy);
        Front.Normalise();
        Front = right ? CrossProduct(Front, Up) : CrossProduct(Up, Front);
        Front.Normalise();
        if (CVehicle_GetVehicleAppearance(
                reinterpret_cast<CVehicle*>(target)) == 2) {
            Source.x -= 1.45f * Front.x;
            Source.y -= 1.45f * Front.y;
            Source.z -= 1.45f * Front.z;
        }
    }
    // Ped target: only the LookingLeft/Right flag (quirk).
    return true;
}

// 0x4AF3EC
bool CCam::LookBehind() {
    CEntity* target = CamTargetEntity;
    int32 type = EntityType(target);
    bool vehicleMode = (Mode == MODE_BEHINDCAR ||
                        Mode == MODE_CAM_ON_A_STRING ||
                        Mode == MODE_BEHINDBOAT) &&
                       type == 2;
    if (type != 3 && !vehicleMode &&
        !(Mode == MODE_1STPERSON && type == 2))
        return false;
    CVector pos = PlaceablePos(target);
    Front = CVector(pos.x - Source.x, pos.y - Source.y, pos.z - Source.z);
    if (vehicleMode) {
        CVector targetPos = gTargetCoordsForLookingBehind;
        LookingBehind = true;
        float dist = Mode == MODE_CAM_ON_A_STRING ? CA_MAX_DISTANCE : 15.5f;
        CMatrix& matrix = EntityMatrix(target);
        Source.x = targetPos.x + matrix.xy * dist;
        Source.y = targetPos.y + matrix.yy * dist;
        Source.z = targetPos.z + (matrix.zy + 0.2f) * dist;
        SetupCamCollision(target);
        TheCamera.CameraColDetAndReact(&Source, &targetPos);
        CVector entityPos = PlaceablePos(target);
        Front = CVector(entityPos.x - Source.x, entityPos.y - Source.y,
                        entityPos.z - Source.z);
        GetVectorsReadyForRW();
        TheCamera.ImproveNearClip(reinterpret_cast<CVehicle*>(target),
                                  nullptr, &Source, &targetPos);
        CWorld::pIgnoreEntity = nullptr;
    }
    if (Mode == MODE_1STPERSON && type == 2) {
        LookingBehind = true;
        RwCameraSetNearClipPlane(Scene.camera, 0.05f);
        CMatrix& matrix = EntityMatrix(target);
        Front = CVector(matrix.xy, matrix.yy, matrix.zy);
        Front.Normalise();
        if (Field<int32>(target, 0x734) == 5)
            Source.z -= 0.5f;
        int32 appearance =
            CVehicle_GetVehicleAppearance(reinterpret_cast<CVehicle*>(target));
        if (appearance == 2) {
            Source.x += 2.3f * Front.x;
            Source.y += 2.3f * Front.y;
            Source.z += 2.3f * Front.z;
            Front.x = -Front.x;
            Front.y = -Front.y;
            Front.z = -Front.z;
            GetVectorsReadyForRW();
        } else if (appearance == 3) {
            Front = CVector(-matrix.xz, -matrix.yz, -matrix.zz);
            Up = CVector(matrix.xy, matrix.yy, matrix.zy);
            Source.x += Front.x * 0.25f;
            Source.y += Front.y * 0.25f;
            Source.z += Front.z * 0.25f;
        } else {
            Source.x += Front.x * 0.25f;
            Source.y += Front.y * 0.25f;
            Source.z += Front.z * 0.25f;
            Front.x = -Front.x;
            Front.y = -Front.y;
            Front.z = -Front.z;
        }
    }
    if (type == 3) {
        // Function-local statics (values TERAMATI from .rodata).
        static const float gLookBackNearZModSource[3] = {0.6f, 0.0f, 0.0f};
        static const float gLookBackNearZModTarget[3] = {0.6f, 0.6f, 0.6f};
        static const float gScaleWhenLookingBackSwimming[3] = {-1.0f, -1.0f,
                                                               -1.0f};
        static const float gExtraHeightWhenLookingBackSwimming[3] = {
            0.0f, 1.0f, 1.0f};
        float cosBeta = std::cos(Beta);
        float sinBeta = std::sin(Beta);
        Source = CVector(-cosBeta, -sinBeta, 0.0f);
        Source.z = -(-(Field<float>(target, 0x6EC) * cosBeta) -
                     Field<float>(target, 0x6F0) * sinBeta +
                     Field<float>(target, 0x6F4) * 0.0f) +
                   0.3f;
        Source.Normalise();
        float dist = TheCamera.m_fPedZoomSmoothed + 2.0f;
        if (dist <= 0.6f)
            dist = 0.6f;
        Source.x = pos.x + dist * Source.x;
        Source.y = pos.y + dist * Source.y;
        Source.z = pos.z + dist * Source.z;
        int32 zoomIndex = TheCamera.m_nPedZoom - 1;
        float sourceZMod = gLookBackNearZModSource[zoomIndex];
        float targetZMod = gLookBackNearZModTarget[zoomIndex];
        CVector targetPos = pos;
        void* swim = CPedIntelligence_GetTaskSwim(Field<void*>(target, 0x538));
        float sourceZ;
        if (!swim) {
            sourceZ = Source.z;
        } else {
            float scale = gScaleWhenLookingBackSwimming[zoomIndex];
            sourceZ = gExtraHeightWhenLookingBackSwimming[zoomIndex] + pos.z +
                      (pos.z - Source.z) * scale;
            Source.x = pos.x + (pos.x - Source.x) * scale;
            Source.y = pos.y + (pos.y - Source.y) * scale;
            Source.z = sourceZ;
        }
        Source.z = sourceZMod + sourceZ;
        targetPos.z = targetZMod + pos.z;
        void* duck = CPedIntelligence_GetTaskDuck(Field<void*>(target, 0x538),
                                                  true);
        float duckMod = 0.0f;
        if (duck && (Field<uint8>(target, 0x587) >> 2 & 1) &&
            Field<int8>(duck, 0x29) == 0) {
            float speedSqr = Field<float>(target, 0x68) *
                                 Field<float>(target, 0x68) +
                             Field<float>(target, 0x6C) *
                                 Field<float>(target, 0x6C) +
                             Field<float>(target, 0x70) *
                                 Field<float>(target, 0x70);
            // Table {-0.7, 0.0} indexed by speed > 1e-6 (TERAMATI).
            duckMod = speedSqr > 1e-6f ? 0.0f : -0.7f;
        }
        TheCamera.m_duckZMod += CTimer::ms_fTimeStep * 0.1f *
                                (duckMod - TheCamera.m_duckZMod);
        Source.z += TheCamera.m_duckZMod;
        targetPos.z = TheCamera.m_duckZMod + targetZMod + pos.z;
        TheCamera.m_numExtrasEntitysToIgnore = 0;
        void* hold = CPedIntelligence_GetTaskHold(Field<void*>(target, 0x538),
                                                  false);
        if (hold) {
            CEntity* held = Field<CEntity*>(hold, 0x10);
            if (held) {
                TheCamera.m_pExtrasEntitysToIgnore[
                    TheCamera.m_numExtrasEntitysToIgnore++] = held;
            }
        }
        CCollision_bCamCollideWithVehicles = 1;
        CCollision_bCamCollideWithObjects = 1;
        CCollision_bCamCollideWithPeds = 1;
        TheCamera.CameraColDetAndReact(&Source, &targetPos);
        Front = CVector(targetPos.x - Source.x, targetPos.y - Source.y,
                        targetPos.z - Source.z);
        GetVectorsReadyForRW();
        TheCamera.ImproveNearClip(nullptr, reinterpret_cast<CPed*>(target),
                                  &Source, &targetPos);
        if (Scene.camera && Field<float>(Scene.camera, 0xA8) > 0.05f &&
            TheCamera.m_nPedZoom == 1)
            RwCameraSetNearClipPlane(Scene.camera, 0.05f);
    }
    GetVectorsReadyForRW();
    return true;
}

int32 BOAT_UNDERWATER_CAM_BLUR asm("BOAT_UNDERWATER_CAM_BLUR") = 20;
float BOAT_UNDERWATER_CAM_COLORMAG_LIMIT
    asm("BOAT_UNDERWATER_CAM_COLORMAG_LIMIT") = 10.0f;

// 0x4A7C58
void CCam::Process_Fixed(const CVector& target, float, float, float) {
    if (DirectionWasLooking != 3)
        DirectionWasLooking = 3;
    Source = m_cvecCamFixedModeSource;
    Front = CVector(target.x - Source.x, target.y - Source.y,
                    target.z - Source.z);
    Front.Normalise();
    m_cvecTargetCoorsForFudgeInter = target;
    GetVectorsReadyForRW();
    Up = CVector(m_cvecCamFixedModeUpOffSet.x,
                 m_cvecCamFixedModeUpOffSet.y,
                 m_cvecCamFixedModeUpOffSet.z + 1.0f);
    Up.Normalise();
    CVector right = CrossProduct(Front, Up);
    right.Normalise();
    Up = CrossProduct(right, Front);
    FOV = 70.0f;
    if (TheCamera.m_bUseSpecialFovTrain)
        FOV = TheCamera.m_fFovForTrain;
    float waterLevel = 0.0f;
    if (CWaterLevel_GetWaterLevel(Source.x, Source.y, Source.z, &waterLevel,
                                  true, nullptr) &&
        Source.z < waterLevel) {
        float r = Field<float>(CTimeCycle_m_CurrentColours, 0x68);
        float g = Field<float>(CTimeCycle_m_CurrentColours, 0x6C);
        float b = Field<float>(CTimeCycle_m_CurrentColours, 0x70);
        float mag = std::sqrt(r * r + g * g + b * b);
        float scale = mag <= BOAT_UNDERWATER_CAM_COLORMAG_LIMIT
                          ? 1.0f
                          : BOAT_UNDERWATER_CAM_COLORMAG_LIMIT / mag;
        TheCamera.m_BlurBlue = static_cast<int32>(b * scale);
        TheCamera.m_BlurGreen = static_cast<int32>(g * scale);
        TheCamera.m_BlurRed = static_cast<int32>(r * scale);
        TheCamera.m_BlurType = 2;
        TheCamera.m_motionBlur = BOAT_UNDERWATER_CAM_BLUR;
    }
    if (gAllowScriptedFixedCameraCollision) {
        CVector outPos;
        float outDist = 1.0f;
        CEntity* savedIgnore = CWorld::pIgnoreEntity;
        CWorld::pIgnoreEntity =
            reinterpret_cast<CEntity*>(FindPlayerVehicle(-1, false));
        CVector targetCopy = target;
        if (TheCamera.ConeCastCollisionResolve(&Source, &targetCopy, &outPos,
                                               2.0f, 0.1f, &outDist))
            Source = outPos;
        CWorld::pIgnoreEntity = savedIgnore;
    }
}

// 0x4A7EDC
void CCam::Process_SpecialFixedForSyphon(const CVector& target, float, float,
                                         float) {
    Source = m_cvecCamFixedModeSource;
    m_cvecTargetCoorsForFudgeInter = target;
    m_cvecTargetCoorsForFudgeInter.z += m_fSyphonModeTargetZOffSet;
    Front = CVector(target.x - Source.x, target.y - Source.y,
                    target.z - Source.z);
    CVector sourceCopy = Source;
    TheCamera.AvoidTheGeometry(sourceCopy, m_cvecTargetCoorsForFudgeInter,
                               Source, FOV);
    Front.z += m_fSyphonModeTargetZOffSet;
    GetVectorsReadyForRW();
    Up = CVector(m_cvecCamFixedModeUpOffSet.x + Up.x,
                 m_cvecCamFixedModeUpOffSet.y + Up.y,
                 m_cvecCamFixedModeUpOffSet.z + Up.z);
    Up.Normalise();
    CVector right = CrossProduct(Up, Front);
    right.Normalise();
    Front = CrossProduct(right, Up);
    Front.Normalise();
    FOV = 70.0f;
    CEntity* targetEntity = CamTargetEntity;
    if (targetEntity && EntityType(targetEntity) == 3 &&
        Field<void*>(targetEntity, 0x8E0)) {
        int32 weapon = Field<int32>(
            targetEntity, Field<int8>(targetEntity, 0x8DC) * 0x20 + 0x730);
        int32 skill = CPed_GetWeaponSkill(
            reinterpret_cast<CPed*>(targetEntity));
        void* weaponInfo = CWeaponInfo_GetWeaponInfo(weapon, skill);
        if (weaponInfo &&
            (!(Field<uint8>(weaponInfo, 0x18) >> 1 & 1) ||
             (Field<uint8>(targetEntity, 0x587) >> 2 & 1)) &&
            Field<int32>(weaponInfo, 0) != 0) {
            CVector otherPos =
                PlaceablePos(Field<void*>(targetEntity, 0x8E0));
            CVector pedPos = PlaceablePos(targetEntity);
            float heading = std::atan2(-(otherPos.x - pedPos.x),
                                       otherPos.y - pedPos.y);
            Field<float>(targetEntity, 0x6C8) = heading;
            Field<float>(targetEntity, 0x6C4) = heading;
            CPlaceable& placeable =
                *reinterpret_cast<CPlaceable*>(targetEntity);
            if (!placeable.m_pMat)
                Field<float>(targetEntity, 0x14) = heading;
            else
                CMatrix_SetRotateZOnly(placeable.m_pMat, heading);
            void* rwObject = Field<void*>(targetEntity, 0x20);
            if (rwObject) {
                void* rwMatrix = Field<char*>(rwObject, 8) + 0x20;
                if (!placeable.m_pMat)
                    CSimpleTransform_UpdateRwMatrix(&placeable.m_transform,
                                                    rwMatrix);
                else
                    CMatrix_UpdateRwMatrix(placeable.m_pMat, rwMatrix);
            }
        }
    }
}

namespace {
// Underwater blur from time-cycle colours (TERAMATI duplicated
// in Process_Fixed / Process_AttachedCam).
void ApplyUnderwaterBlur() {
    float r = Field<float>(CTimeCycle_m_CurrentColours, 0x68);
    float g = Field<float>(CTimeCycle_m_CurrentColours, 0x6C);
    float b = Field<float>(CTimeCycle_m_CurrentColours, 0x70);
    float mag = std::sqrt(r * r + g * g + b * b);
    float scale = mag <= BOAT_UNDERWATER_CAM_COLORMAG_LIMIT
                      ? 1.0f
                      : BOAT_UNDERWATER_CAM_COLORMAG_LIMIT / mag;
    TheCamera.m_BlurBlue = static_cast<int32>(b * scale);
    TheCamera.m_BlurGreen = static_cast<int32>(g * scale);
    TheCamera.m_BlurRed = static_cast<int32>(r * scale);
    TheCamera.m_BlurType = 2;
    TheCamera.m_motionBlur = BOAT_UNDERWATER_CAM_BLUR;
}
} // namespace

// 0x4ABD34
void CCam::Process_AttachedCam() {
    FOV = 70.0f;
    CEntity* attached = TheCamera.pAttachedEntity;
    CMatrix& matrix = EntityMatrix(attached);
    Source = Multiply3x3(matrix, TheCamera.m_vecAttachedCamOffset);
    CVector attachedPos = PlaceablePos(attached);
    Source.x += attachedPos.x;
    Source.y += attachedPos.y;
    Source.z += attachedPos.z;
    if (!TheCamera.m_bLookingAtVector) {
        CVector targetPos = PlaceablePos(TheCamera.pTargetEntity);
        Front = CVector(targetPos.x - Source.x, targetPos.y - Source.y,
                        targetPos.z - Source.z);
    } else {
        CVector lookAt = Multiply3x3(matrix, TheCamera.m_vecAttachedCamLookAt);
        lookAt.x += attachedPos.x;
        lookAt.y += attachedPos.y;
        lookAt.z += attachedPos.z;
        Front = CVector(lookAt.x - Source.x, lookAt.y - Source.y,
                        lookAt.z - Source.z);
    }
    Front.Normalise();
    CVector worldUp(0.0f, 0.0f, 1.0f);
    CVector right = CrossProduct(Front, worldUp);
    right.Normalise();
    CVector up = CrossProduct(right, Front);
    up.Normalise();
    float waterLevel = 0.0f;
    if (CWaterLevel_GetWaterLevel(Source.x, Source.y, Source.z, &waterLevel,
                                  true, nullptr) &&
        Source.z < waterLevel - 0.3f)
        ApplyUnderwaterBlur();
    float angle = TheCamera.m_fAttachedCamAngle * 3.1415927f / 180.0f;
    float cosAngle = std::cos(angle);
    float sinAngle = std::sin(angle);
    Up = CVector(sinAngle * right.x + up.x * cosAngle,
                 sinAngle * right.y + up.y * cosAngle,
                 sinAngle * right.z + up.z * cosAngle);
    CWorld::pIgnoreEntity = nullptr;
}

float DEADCAM_HEIGHT_START asm("DEADCAM_HEIGHT_START") = 2.0f;
float DEADCAM_HEIGHT_RATE asm("DEADCAM_HEIGHT_RATE") = 0.04f;
float DEADCAM_WAFT_AMPLITUDE asm("DEADCAM_WAFT_AMPLITUDE") = 2.0f;
float DEADCAM_WAFT_RATE asm("DEADCAM_WAFT_RATE") = 600.0f;
float DEADCAM_WAFT_TILT_AMP asm("DEADCAM_WAFT_TILT_AMP") = -0.35f;

// 0x4A86E0
void CCam::ProcessPedsDeadBaby() {
    CEntity* target = TheCamera.pTargetEntity;
    int32 type = EntityType(target);
    CVector targetPos;
    if (type == 2) {
        targetPos = PlaceablePos(target);
        void* colModel = CEntity_GetColModel(target);
        targetPos.z += Field<float>(colModel, 0x14);
    } else if (type == 3) {
        CPed_GetBonePosition(reinterpret_cast<CPed*>(target), targetPos, 3,
                             true);
    } else {
        return;
    }
    CVector sourcePos;
    if (!ResetStatics) {
        sourcePos = Source;
        if (!CWorld::TestSphereAgainstWorld(
                CVector(sourcePos.x, sourcePos.y, sourcePos.z + 0.2f), 0.3f,
                target, true, true, false, true, false, true))
            sourcePos.z += CTimer::ms_fTimeStep * DEADCAM_HEIGHT_RATE;
        CMatrix& matrix = EntityMatrix(target);
        CVector forward(matrix.xy, matrix.yy, matrix.zy);
        CVector worldUp(0.0f, 0.0f, 1.0f);
        CVector right = CrossProduct(forward, worldUp);
        right.Normalise();
        float elapsed = static_cast<float>(
            CTimer::m_snTimeInMilliseconds - TheCamera.m_uiTimeLastChange);
        float waftScale = std::min(elapsed, 1000.0f) / 1000.0f;
        float waft = std::sin(elapsed / DEADCAM_WAFT_RATE) * waftScale;
        float newX = targetPos.x + waft * DEADCAM_WAFT_AMPLITUDE * right.x;
        float newY = targetPos.y + waft * DEADCAM_WAFT_AMPLITUDE * right.y;
        CVector dir(newX - sourcePos.x, newY - sourcePos.y, 0.0f);
        dir.Normalise();
        bool blocked = CWorld::TestSphereAgainstWorld(
                           CVector(sourcePos.x + 0.2f * dir.x,
                                   sourcePos.y + 0.2f * dir.y,
                                   sourcePos.z + 0.2f * dir.z),
                           0.3f, target, true, true, false, true, false,
                           true) != nullptr;
        if (!blocked) {
            sourcePos.x = newX;
            sourcePos.y = newY;
        }
        float tiltScale = std::min(elapsed, 2000.0f) / 2000.0f;
        float tilt = std::cos(elapsed / DEADCAM_WAFT_RATE) * tiltScale;
        Front = CVector(tilt * DEADCAM_WAFT_TILT_AMP * right.x,
                        tilt * DEADCAM_WAFT_TILT_AMP * right.y,
                        tilt * DEADCAM_WAFT_TILT_AMP * right.z - 1.0f);
        Front.Normalise();
        Up = CrossProduct(right, Front);
        Up.Normalise();
    } else {
        sourcePos = CVector(targetPos.x, targetPos.y,
                            targetPos.z + DEADCAM_HEIGHT_START);
        TheCamera.m_uiTimeLastChange = CTimer::m_snTimeInMilliseconds;
        float waterLevel = 0.0f;
        if (CWaterLevel_GetWaterLevelNoWaves(sourcePos.x, sourcePos.y,
                                             sourcePos.z, &waterLevel,
                                             nullptr, nullptr) &&
            sourcePos.z < waterLevel + 1.5f)
            sourcePos.z = waterLevel + 1.5f;
        CMatrix& matrix = EntityMatrix(target);
        CVector forward(matrix.xy, matrix.yy, matrix.zy);
        CVector worldUp(0.0f, 0.0f, 1.0f);
        CVector right = CrossProduct(forward, worldUp);
        right.Normalise();
        Front = CVector(targetPos.x - sourcePos.x,
                        targetPos.y - sourcePos.y,
                        targetPos.z - sourcePos.z);
        Front.Normalise();
        Up = CrossProduct(right, Front);
        Up.Normalise();
        ResetStatics = false;
    }
    Source = sourcePos;
    CVector sourceCopy = Source;
    TheCamera.AvoidTheGeometry(sourceCopy, targetPos, Source, FOV);
    TheCamera.m_bMoveCamToAvoidGeom = false;
}

float ARRESTCAM_ROTATION_SPEED asm("ARRESTCAM_ROTATION_SPEED") = 0.1f;
float ARRESTCAM_ROTATION_UP asm("ARRESTCAM_ROTATION_UP") = 0.05f;
float ARRESTCAM_S_ROTATION_UP asm("ARRESTCAM_S_ROTATION_UP") = 0.1f;
float ARRESTDIST_ALONG_GROUND asm("ARRESTDIST_ALONG_GROUND") = 5.0f;
float ARRESTDIST_SIDE_GROUND asm("ARRESTDIST_SIDE_GROUND") = 10.0f;
float ARRESTDIST_ABOVE_GROUND asm("ARRESTDIST_ABOVE_GROUND") = 0.7f;
float ARRESTCAM_LAMPPOST_ROTATEDIST asm("ARRESTCAM_LAMPPOST_ROTATEDIST") =
    10.0f;
float ARRESTCAM_LAMPPOST_TRANSLATE asm("ARRESTCAM_LAMPPOST_TRANSLATE") = 0.1f;
float ARRESTDIST_BEHIND_COP asm("ARRESTDIST_BEHIND_COP") = 5.0f;
float ARRESTDIST_RIGHTOF_COP asm("ARRESTDIST_RIGHTOF_COP") = 3.0f;
float ARRESTDIST_ABOVE_COP asm("ARRESTDIST_ABOVE_COP") = 1.4f;
float ARRESTDIST_MINFROM_PLAYER asm("ARRESTDIST_MINFROM_PLAYER") = 8.0f;
float ARRESTCAM_LAMP_BEST_DIST asm("ARRESTCAM_LAMP_BEST_DIST") = 17.0f;
int32 nUsingWhichCamera asm("nUsingWhichCamera"); // 0xBBB8A4
CPed* pStoredCopPed asm("pStoredCopPed");         // 0xBBB8A8

// 0x4B33BC
bool CCam::GetLookOverShoulderPos(CEntity* entity, CPed* ped, CVector& target,
                                  CVector& source) {
    if (!entity || !ped)
        return false;
    CVector copPos = PlaceablePos(ped);
    CVector dir(target.x - copPos.x, target.y - copPos.y,
                target.z - copPos.z);
    CVector worldUp(0.0f, 0.0f, 1.0f);
    CVector right = CrossProduct(dir, worldUp);
    right.Normalise();
    right.x *= ARRESTDIST_RIGHTOF_COP;
    right.y *= ARRESTDIST_RIGHTOF_COP;
    right.z *= ARRESTDIST_RIGHTOF_COP;
    dir.Normalise();
    if (dir.z < -0.7071f) {
        float len = Mag2D(dir.x, dir.y) / 0.7071f;
        dir.z = -0.7071f;
        if (len > 0.0f) {
            dir.x /= len;
            dir.y /= len;
        }
        dir.Normalise();
    } else if (dir.z > 0.0f) {
        dir.z = 0.0f;
        dir.Normalise();
    }
    CVector behind(copPos.x + right.x - dir.x * ARRESTDIST_BEHIND_COP,
                   copPos.y + right.y - dir.y * ARRESTDIST_BEHIND_COP,
                   copPos.z + right.z - dir.z * ARRESTDIST_BEHIND_COP);
    CVector offset(target.x - behind.x, target.y - behind.y,
                   target.z - behind.z);
    float dist = Mag(offset);
    if (dist < ARRESTDIST_MINFROM_PLAYER && dist > 0.0f) {
        float scale = ARRESTDIST_MINFROM_PLAYER / dist;
        offset.x *= scale;
        offset.y *= scale;
        offset.z *= scale;
    }
    source = CVector(target.x - offset.x, target.y - offset.y,
                     target.z - offset.z);
    return true;
}

// 0x4B3594
bool CCam::GetLookAlongGroundPos(CEntity* entity, CPed* ped, CVector& target,
                                 CVector& source) {
    if (!entity || !ped)
        return false;
    CVector copPos = PlaceablePos(ped);
    CVector dir(target.x - copPos.x, target.y - copPos.y, 0.0f);
    dir.Normalise();
    source = CVector(target.x + dir.x * ARRESTDIST_ALONG_GROUND,
                     target.y + dir.y * ARRESTDIST_ALONG_GROUND,
                     target.z + dir.z * ARRESTDIST_ALONG_GROUND);
    CVector worldUp(0.0f, 0.0f, 1.0f);
    CVector side = CrossProduct(dir, worldUp);
    source.x += side.x * ARRESTDIST_SIDE_GROUND;
    source.y += side.y * ARRESTDIST_SIDE_GROUND;
    source.z += side.z * ARRESTDIST_SIDE_GROUND;
    source.z = target.z + 5.0f;
    bool found = false;
    float groundZ = CWorld::FindGroundZFor3DCoord(source.x, source.y,
                                                  source.z, &found, nullptr);
    if (found)
        source.z = groundZ + ARRESTDIST_ABOVE_GROUND;
    return true;
}

// 0x4B36B4
bool CCam::GetLookFromLampPostPos(CEntity*, CPed*, CVector& target,
                                  CVector& source) {
    CEntity* entities[15];
    int16 count = 0;
    CWorld::FindObjectsInRange(target, 30.0f, true, &count, 15, entities,
                               false, false, false, true, true);
    CEntity* best = nullptr;
    float bestDiff = 10000.0f;
    for (int16 i = 0; i < count; i++) {
        CEntity* entity = entities[i];
        if (!(Field<uint32>(entity, 0x28) & 0x40004))
            continue;
        CMatrix& matrix = EntityMatrix(entity);
        if (matrix.zz <= 0.9f)
            continue;
        if (!bIsLampPost(Field<int16>(entity, 0x32)))
            continue;
        CVector pos = PlaceablePos(entity);
        float dist = Mag2D(pos.x - target.x, pos.y - target.y);
        if (dist <= 5.0f ||
            std::fabs(ARRESTCAM_LAMP_BEST_DIST - dist) >= bestDiff)
            continue;
        void* colModel = CEntity_GetColModel(entity);
        CVector boundMax = Field<CVector>(colModel, 0x0C);
        CVector lampTop = matrix * boundMax;
        CVector dir(lampTop.x - target.x, lampTop.y - target.y,
                    lampTop.z - target.z);
        dir.Normalise();
        CVector losEnd(target.x + dir.x, target.y + dir.y, target.z + dir.z);
        if (CWorld::GetIsLineOfSightClear(lampTop, losEnd, true, false, false,
                                          false, false, true, true)) {
            bestDiff = std::fabs(ARRESTCAM_LAMP_BEST_DIST - dist);
            best = entity;
            source = lampTop;
        }
    }
    return best != nullptr;
}

namespace {
// Arrest-cam helper: point Front/Up at target from Source.
void ArrestCamLookAt(CCam& cam, const CVector& targetPos) {
    cam.Front = CVector(targetPos.x - cam.Source.x,
                        targetPos.y - cam.Source.y,
                        targetPos.z - cam.Source.z);
    cam.Front.Normalise();
    cam.Up = CVector(0.0f, 0.0f, 1.0f);
    CVector right = CrossProduct(cam.Front, cam.Up);
    right.Normalise();
    cam.Up = CrossProduct(right, cam.Front);
}
CPed* ArrestCopPed() {
    CPed* player = FindPlayerPed(-1);
    if (!player)
        return nullptr;
    return Field<CPed*>(Field<void*>(player, 0x540), 0x10);
}
} // namespace

// 0x4AB160
bool CCam::ProcessArrestCamOne() {
    FOV = 45.0f; // 0x42340000
    CEntity* target = TheCamera.pTargetEntity;
    CVector targetPos;
    CVector sourcePos = Source;
    if (!ResetStatics) {
        if (nUsingWhichCamera == 1) {
            Field<uint64>(target, 0x28) &= ~0x80ULL;
            return ProcessDWBustedCam1(ArrestCopPed(), false);
        }
        int32 type = EntityType(target);
        if (type == 2) {
            CPed* driver = Field<CPed*>(target, 0x5A0);
            if (driver && CPed_IsPlayer(driver))
                CPed_GetBonePosition(driver, targetPos, 3, true);
            else
                targetPos = PlaceablePos(target);
        } else if (type == 3) {
            CPed_GetBonePosition(reinterpret_cast<CPed*>(target), targetPos,
                                 3, true);
        } else {
            return false;
        }
        if (nUsingWhichCamera == 2 && pStoredCopPed) {
            bool ok = GetLookOverShoulderPos(target, pStoredCopPed, targetPos,
                                             sourcePos);
            float raised = Source.z + CTimer::ms_fTimeStep *
                                          ARRESTCAM_S_ROTATION_UP;
            if (raised < sourcePos.z)
                sourcePos.z = raised;
            if (ok) {
                Source = sourcePos;
                CVector sourceCopy = Source;
                TheCamera.AvoidTheGeometry(sourceCopy, targetPos, Source, FOV);
                ArrestCamLookAt(*this, targetPos);
                return true;
            }
        } else if ((nUsingWhichCamera & ~3) == 4) {
            Front = CVector(targetPos.x - Source.x, targetPos.y - Source.y,
                            targetPos.z - Source.z);
            Front.Normalise();
            Up = CVector(0.0f, 0.0f, 1.0f);
            CVector side = CrossProduct(Front, Up);
            side.Normalise();
            if ((nUsingWhichCamera | 1) == 7) {
                side.x = -side.x;
                side.y = -side.y;
                side.z = -side.z;
            }
            if (!CWorld::TestSphereAgainstWorld(
                    CVector(Source.x + side.x * 0.5f,
                            Source.y + side.y * 0.5f,
                            Source.z + side.z * 0.5f),
                    0.4f, target, true, true, false, true, false, true)) {
                float step = CTimer::ms_fTimeStep * ARRESTCAM_ROTATION_SPEED;
                sourcePos.x += step * side.x;
                sourcePos.y += step * side.y;
                sourcePos.z += step * side.z;
                if ((nUsingWhichCamera | 2) == 7) {
                    sourcePos.z += CTimer::ms_fTimeStep * ARRESTCAM_ROTATION_UP;
                } else {
                    bool found = false;
                    float groundZ = CWorld::FindGroundZFor3DCoord(
                        sourcePos.x, sourcePos.y, sourcePos.z, &found,
                        nullptr);
                    if (found)
                        sourcePos.z = groundZ + ARRESTDIST_ABOVE_GROUND;
                }
                Source = sourcePos;
                CVector sourceCopy = Source;
                TheCamera.AvoidTheGeometry(sourceCopy, targetPos, Source, FOV);
                ArrestCamLookAt(*this, targetPos);
                return true;
            }
        } else if (nUsingWhichCamera == 8) {
            Front = CVector(targetPos.x - Source.x, targetPos.y - Source.y,
                            0.0f);
            Front.Normalise();
            Up = CVector(0.0f, 0.0f, 1.0f);
            CVector side = CrossProduct(Front, Up);
            side.Normalise();
            Front = CVector(targetPos.x - Source.x +
                                side.x * ARRESTCAM_LAMPPOST_ROTATEDIST,
                            targetPos.y - Source.y +
                                side.y * ARRESTCAM_LAMPPOST_ROTATEDIST,
                            0.0f);
            Front.Normalise();
            if (!CWorld::TestSphereAgainstWorld(
                    CVector(Source.x + Front.x * 0.5f,
                            Source.y + Front.y * 0.5f,
                            Source.z + Front.z * 0.5f),
                    0.4f, target, true, true, false, true, false, true)) {
                float step =
                    CTimer::ms_fTimeStep * ARRESTCAM_LAMPPOST_TRANSLATE;
                sourcePos.x += step * Front.x;
                sourcePos.y += step * Front.y;
                sourcePos.z += step * Front.z;
                Source = sourcePos;
                CVector sourceCopy = Source;
                TheCamera.AvoidTheGeometry(sourceCopy, targetPos, Source, FOV);
                ArrestCamLookAt(*this, targetPos);
                return true;
            }
        }
        CVector sourceCopy = Source;
        TheCamera.AvoidTheGeometry(sourceCopy, targetPos, Source, FOV);
        return true;
    }

    // First frame: pick a camera from a shuffled preference list.
    nUsingWhichCamera = 0;
    int32 type = EntityType(target);
    CPed* playerPed = nullptr;
    if (type == 2) {
        CPed* driver = Field<CPed*>(target, 0x5A0);
        if (driver && CPed_IsPlayer(driver)) {
            playerPed = driver;
            CPed_GetBonePosition(driver, targetPos, 3, true);
        } else {
            targetPos = PlaceablePos(target);
        }
    } else if (type == 3) {
        playerPed = reinterpret_cast<CPed*>(target);
        CPed_GetBonePosition(playerPed, targetPos, 3, true);
    } else {
        return false;
    }
    CPed* cop = ArrestCopPed();
    float random = static_cast<float>(std::rand()) * 4.6566129e-10f;
    int32 preference[6] = {-1, -1, -1, -1, -1, -1};
    if (type == 2) {
        if (cop && random > 0.65f) {
            preference[0] = 2;
            preference[1] = 3;
            preference[2] = 8;
        } else {
            preference[0] = 3;
            preference[1] = 2;
            preference[2] = 8;
        }
    } else {
        if (cop && random > 0.5f) {
            preference[0] = 1;
            preference[1] = 2;
            preference[2] = 3;
            preference[3] = 8;
        } else {
            preference[0] = 1;
            preference[1] = 3;
            preference[2] = 2;
            preference[3] = 8;
        }
    }
    if (Field<int16>(CHud_m_BigMessage, 0x200) == 0)
        CMessages_AddBigMessage(CText_Get(TheText, "BUSTED"), 5000, 2);
    for (int32 i = 0; i < 6 && nUsingWhichCamera == 0; i++) {
        int32 choice = preference[i];
        if (choice <= 0)
            continue;
        pStoredCopPed = nullptr;
        bool ok = false;
        CPed* foundCop = cop;
        switch (choice) {
        case 1:
            gTimeDWBustedCamStarted =
                static_cast<int32>(CTimer::m_snTimeInMilliseconds);
            if (ProcessDWBustedCam1(cop, true)) {
                Field<uint64>(target, 0x28) &= ~0x80ULL;
                nUsingWhichCamera = 1;
                ResetStatics = false;
                return true;
            }
            break;
        case 2:
        case 3: {
            if (foundCop) {
                ok = choice == 2
                         ? GetLookOverShoulderPos(target, foundCop, targetPos,
                                                  sourcePos)
                         : GetLookAlongGroundPos(target, foundCop, targetPos,
                                                 sourcePos);
                if (ok)
                    pStoredCopPed = foundCop;
            } else if (playerPed) {
                // Search nearby peds arresting the player (task
                // 0x44C, INFERENSI) via ped intelligence slots.
                void* intel = Field<void*>(playerPed, 0x538);
                for (int32 slot = 0x45; slot < 0x45 + 16 && !ok; slot++) {
                    CPed* other = Field<CPed*>(intel, slot * 8);
                    if (!other)
                        continue;
                    void* task = CTaskManager_FindActiveTaskByType(
                        Field<char*>(other, 0x538) + 8, 0x44C);
                    if (task &&
                        Field<void*>(task, 0x10) ==
                            reinterpret_cast<void*>(FindPlayerPed(-1))) {
                        ok = GetLookOverShoulderPos(target, other, targetPos,
                                                    sourcePos);
                        if (ok) {
                            pStoredCopPed = other;
                            foundCop = other;
                        }
                    }
                }
            }
            break;
        }
        case 8:
            ok = GetLookFromLampPostPos(target, cop, targetPos, sourcePos);
            break;
        }
        if (ok) {
            if (pStoredCopPed)
                CEntity_RegisterReference(
                    pStoredCopPed,
                    reinterpret_cast<CEntity**>(&pStoredCopPed));
            nUsingWhichCamera = choice;
            if (choice == 3) {
                float roll = static_cast<float>(std::rand()) *
                             4.6566129e-10f * 5.0f;
                nUsingWhichCamera = roll < 1.0f ? 3
                                    : roll < 2.0f ? 4
                                    : roll < 3.0f ? 5
                                    : roll < 4.0f ? 6
                                                  : 7;
            }
        }
    }
    Source = sourcePos;
    CVector sourceCopy = Source;
    TheCamera.AvoidTheGeometry(sourceCopy, targetPos, Source, FOV);
    ArrestCamLookAt(*this, targetPos);
    if (nUsingWhichCamera != 0)
        ResetStatics = false;
    return true;
}

float fWheelCamCarXOffset asm("fWheelCamCarXOffset") = 0.33f;   // 0x885880
float fWheelCamBikeXOffset asm("fWheelCamBikeXOffset") = 0.2f;  // 0x885884
// .bss in the original; initial values BELUM TERBUKTI (set by
// static initialisation outside the CCam symbols).
CVector vecWheelCamBoatOffset asm("vecWheelCamBoatOffset");       // 0xBBB88C
CVector vecWheelCamBoatOffsetAlt asm("vecWheelCamBoatOffsetAlt"); // 0xBBB898

// 0x4A73E0
bool CCam::Process_WheelCam(const CVector&, float, float, float) {
    CEntity* target = CamTargetEntity;
    FOV = 70.0f;
    CVector right;
    CVector up;
    float colMinX = 0.0f;
    if (EntityType(target) == 3) {
        CMatrix& matrix = EntityMatrix(target);
        CVector offset(-0.3f, -0.5f, 0.1f); // 0xBE99999A, 0xBF000000
        Source = Multiply3x3(matrix, offset);
        CVector pos = PlaceablePos(target);
        Source.x += pos.x;
        Source.y += pos.y;
        Source.z += pos.z;
        Front = CVector(1.0f, 0.0f, 0.0f);
    } else {
        void* colModel = CEntity_GetColModel(target);
        colMinX = Field<float>(colModel, 0);
        CVector offset(colMinX - fWheelCamCarXOffset, -2.2f, 0.3f);
        CMatrix& matrix = EntityMatrix(target);
        Source = matrix * offset;
        Front = CVector(matrix.xy, matrix.yy, matrix.zy);
    }
    bool heliOrPlane = false;
    if (EntityType(target) == 2) {
        int32 appearance =
            CVehicle_GetVehicleAppearance(reinterpret_cast<CVehicle*>(target));
        heliOrPlane = appearance == 3 || appearance == 5;
    }
    if (heliOrPlane) {
        CMatrix& matrix = EntityMatrix(target);
        right = CVector(matrix.xx, matrix.yx, matrix.zx);
        up = CVector(matrix.xz, matrix.yz, matrix.zz);
        Source = matrix * CVector(-1.55f, 0.0f, 0.0f);
    } else if (EntityType(target) == 2 &&
               Field<int32>(target, 0x734) == 5) { // boat
        CVector worldUp(0.0f, 0.0f, 1.0f);
        right = CrossProduct(Front, worldUp);
        right.Normalise();
        up = CrossProduct(right, Front);
        up.Normalise();
        CPed* driver = Field<CPed*>(target, 0x5A0);
        if (!driver) {
            Source.z += vecWheelCamBoatOffset.z * 2.0f;
        } else {
            CVector bonePos;
            CPed_GetBonePosition(driver, bonePos, 5, true);
            bonePos.x += Field<float>(target, 0x68) * CTimer::ms_fTimeStep +
                         right.x * vecWheelCamBoatOffset.x;
            bonePos.y += Field<float>(target, 0x6C) * CTimer::ms_fTimeStep +
                         right.y * vecWheelCamBoatOffset.x;
            bonePos.z += Field<float>(target, 0x70) * CTimer::ms_fTimeStep +
                         right.z * vecWheelCamBoatOffset.x;
            CMatrix& matrix = EntityMatrix(target);
            bonePos.x += matrix.xy * vecWheelCamBoatOffset.y;
            bonePos.y += matrix.yy * vecWheelCamBoatOffset.y;
            bonePos.z += matrix.zy * vecWheelCamBoatOffset.y +
                         vecWheelCamBoatOffset.z;
            if (Field<int16>(target, 0x32) == 0x1AE) {
                bonePos.x += right.x * vecWheelCamBoatOffsetAlt.x;
                bonePos.y += right.y * vecWheelCamBoatOffsetAlt.x;
                bonePos.z += right.z * vecWheelCamBoatOffsetAlt.x;
                bonePos.x -= matrix.xy * vecWheelCamBoatOffsetAlt.y;
                bonePos.y -= matrix.yy * vecWheelCamBoatOffsetAlt.y;
                bonePos.z = bonePos.z -
                            matrix.zy * vecWheelCamBoatOffsetAlt.y +
                            vecWheelCamBoatOffsetAlt.z;
            }
            Source = bonePos;
        }
    } else if (EntityType(target) == 2 &&
               Field<int32>(target, 0x734) == 9) { // bike
        CMatrix& matrix = EntityMatrix(target);
        right = CVector(matrix.xx, matrix.yx, matrix.zx);
        up = CVector(0.0f, 0.0f, 1.0f);
        Front = CrossProduct(up, right);
        Front.Normalise();
        float xOffset = colMinX - fWheelCamBikeXOffset;
        CVector pos = PlaceablePos(target);
        Source = CVector(pos.x + matrix.xx * xOffset + Front.x * -2.2f +
                             up.x * 0.3f,
                         pos.y + matrix.yx * xOffset + Front.y * -2.2f +
                             up.y * 0.3f,
                         pos.z + matrix.zx * xOffset + Front.z * -2.2f +
                             up.z * 0.3f);
        // right/up recomputed below from Front (TERAMATI flow:
        // bike branch leaves right = matrix right column).
        CVector worldUp(0.0f, 0.0f, 1.0f);
        right = CrossProduct(Front, worldUp);
        right.Normalise();
        up = CrossProduct(right, Front);
        up.Normalise();
    } else {
        if (EntityType(target) == 2 && Field<int32>(target, 0x734) == 6) {
            float dot = Field<float>(target, 0x68) * Front.x +
                        Field<float>(target, 0x6C) * Front.y +
                        Field<float>(target, 0x70) * Front.z;
            if (dot < 0.0f) {
                Front.x = -Front.x;
                Front.y = -Front.y;
                Front.z = -Front.z;
            }
        }
        CVector worldUp(0.0f, 0.0f, 1.0f);
        right = CrossProduct(Front, worldUp);
        right.Normalise();
        up = CrossProduct(right, Front);
        up.Normalise();
    }
    float waterLevel = 0.0f;
    if (CWaterLevel_GetWaterLevel(Source.x, Source.y, Source.z, &waterLevel,
                                  true, nullptr) &&
        Source.z < waterLevel - 0.3f)
        ApplyUnderwaterBlur();
    float sway = std::cos(static_cast<float>(
                     CTimer::m_snTimeInMilliseconds & 0x1FFFF) *
                 4.7936901e-05f) *
                 0.4f;
    Up = CVector(std::sin(sway) * right.x + up.x * std::cos(sway),
                 std::sin(sway) * right.y + up.y * std::cos(sway),
                 std::sin(sway) * right.z + up.z * std::cos(sway));
    Up.Normalise();
    Front.Normalise();
    CWorld::pIgnoreEntity = target;
    CColPoint colPoint;
    CEntity* hitEntity = nullptr;
    CVector targetPos = PlaceablePos(target);
    bool hit = CWorld::ProcessLineOfSight(Source, targetPos, colPoint,
                                          hitEntity, true, false, false,
                                          true, false, false, true, false);
    CWorld::pIgnoreEntity = nullptr;
    return !hit;
}

extern void* gpShadowExplosionTex asm("gpShadowExplosionTex"); // 0xCEB1E8

// 0x4AA410
void CCam::Process_Editor(const CVector&, float, float, float) {
    static float Speed
        asm("_ZZN4CCam14Process_EditorERK7CVectorfffE5Speed");
    if (ResetStatics) {
        Source = CVector(795.0f, -938.0f, 40.0f);
        if (CamTargetEntity)
            CEntity_CleanUpOldReference(CamTargetEntity, &CamTargetEntity);
        CamTargetEntity = nullptr;
    }
    ResetStatics = false;
    RwCameraSetNearClipPlane(Scene.camera, 0.3f);
    FOV = 70.0f;
    CPad* pad = CPad::GetPad(1);
    Beta += static_cast<float>(pad->NewState.LeftStickX) * 0.02617994f /
            19.0f;
    Alpha += static_cast<float>(pad->NewState.LeftStickY) * 0.017453292f /
             50.0f;
    CVector targetPos = CamTargetEntity ? PlaceablePos(CamTargetEntity)
                                        : Source;
    Alpha = Clamp(Alpha, -1.5620697f, 1.5620697f); // 0xBFC7F1E6..
    if (pad->NewState.ButtonSquare != 0) {
        Speed += 0.1f;
    } else {
        Speed -= 0.1f;
        if (pad->NewState.ButtonCross == 0)
            Speed = 0.0f;
    }
    Speed = Clamp(Speed, -70.0f, 70.0f);
    Front = CVector(targetPos.x - Source.x, targetPos.y - Source.y,
                    targetPos.z - Source.z);
    Front.Normalise();
    Source.x += Front.x * Speed;
    Source.y += Front.y * Speed;
    Source.z += Front.z * Speed;
    if (Source.z <= -450.0f)
        Source.z = -450.0f;
    // RightShoulder2 just pressed: teleport player/vehicle here.
    if (pad->NewState.RightShoulder2 != 0 &&
        pad->OldState.RightShoulder2 == 0) {
        CVehicle* vehicle = FindPlayerVehicle(-1, false);
        if (!vehicle) {
            CPed* ped = CWorld::Players[CWorld::PlayerInFocus].pPed;
            CPlaceable& placeable = *reinterpret_cast<CPlaceable*>(ped);
            if (placeable.m_pMat) {
                placeable.m_pMat->tx = Source.x;
                placeable.m_pMat->ty = Source.y;
                placeable.m_pMat->tz = Source.z;
            } else {
                placeable.m_transform.m_translate = Source;
            }
        } else {
            // Virtual at vtable+0x78 (name BELUM TERBUKTI).
            using TeleportFn = void (*)(void*, float, float, float, bool);
            void** vtable = Field<void**>(vehicle, 0);
            reinterpret_cast<TeleportFn>(vtable[0x78 / 8])(
                vehicle, Source.x, Source.y, Source.z, false);
        }
    }
    // Quirk: wrap by single units against x/50+60 in [5,115]
    // (i.e. roughly +/-2750), TERAMATI.
    while (Source.x / 50.0f + 60.0f > 115.0f)
        Source.x -= 1.0f;
    while (Source.x / 50.0f + 60.0f < 5.0f)
        Source.x += 1.0f;
    while (Source.y / 50.0f + 60.0f > 115.0f)
        Source.y -= 1.0f;
    while (Source.y / 50.0f + 60.0f < 5.0f)
        Source.y += 1.0f;
    GetVectorsReadyForRW();
    bool shockJustDown = pad->NewState.ShockButtonL != 0 &&
                         pad->OldState.ShockButtonL == 0;
    if (!shockJustDown && gbBigWhiteDebugLightSwitchedOn) {
        CShadows_StoreShadowToBeRendered(
            2, gpShadowExplosionTex, &Source, 12.0f, 0.0f, 0.0f, -12.0f,
            1000, 128, 128, 128, 1.0f, false, 1.0f, nullptr, false);
    }
    if (CHud_m_Wants_To_Draw_Hud) {
        char buffer[260];
        // Format strings at 0x74F494/0x74F4BA/0x74F4E7 in the
        // original; exact text BELUM TERBUKTI, values TERAMATI.
        std::snprintf(buffer, sizeof(buffer), "%f %f %f",
                      static_cast<double>(Source.x),
                      static_cast<double>(Source.y),
                      static_cast<double>(Source.z));
        std::snprintf(buffer, sizeof(buffer), "%f %f %f",
                      static_cast<double>(Front.x),
                      static_cast<double>(Front.y),
                      static_cast<double>(Front.z));
        std::snprintf(buffer, sizeof(buffer), "%f %f %f",
                      static_cast<double>(Front.x + Source.x),
                      static_cast<double>(Front.y + Source.y),
                      static_cast<double>(Front.z + Source.z));
    }
}

namespace {
float WrapPi(float angle) {
    while (angle > 3.1415927f)
        angle -= 6.2831855f;
    while (angle < -3.1415927f)
        angle += 6.2831855f;
    return angle;
}
bool PlayerInCarOrRC() {
    if (!FindPlayerPed(-1))
        return false;
    CVehicle* vehicle = FindPlayerVehicle(-1, false);
    if (!vehicle)
        return false;
    int32 field738 = Field<int32>(vehicle, 0x738);
    if (field738 - 3 >= 0 && field738 - 3 < 2)
        return true;
    return GetPad()->IsFlyingRCVehicle();
}
} // namespace

// 0x4B42F8
bool CCam::RotCamIfInFrontCar(const CVector& target, float heading) {
    CEntity* entity = CamTargetEntity;
    if (EntityType(entity) != 2)
        return false;
    CMatrix& matrix = EntityMatrix(entity);
    float velX = Field<float>(entity, 0x68);
    float velY = Field<float>(entity, 0x6C);
    float velZ = Field<float>(entity, 0x70);
    if (velY * velY + velX * velX > 0.0036f)
        heading = std::atan2(-velX, velY) - 1.5707964f;
    float diff = WrapPi(heading - Beta);
    float forwardDot = matrix.xy * velX + matrix.yy * velY + matrix.zy * velZ;
    if (forwardDot > 0.1f && std::fabs(diff) > 0.3490658f &&
        TheCamera.m_uiTransitionState == 0)
        m_bFixingBeta = true;
    CPad* pad = GetPad();
    bool lookLeft = pad->GetLookLeft(true);
    bool lookRight = pad->GetLookRight(true);
    bool lookBehind = pad->GetLookBehindForCar();
    if (!lookBehind) {
        bool lookBehindPed = pad->GetLookBehindForPed();
        if (!lookLeft && !lookRight && !lookBehindPed &&
            DirectionWasLooking != 3)
            TheCamera.m_bCamDirectlyBehind = true;
    }
    if (!TheCamera.m_bUseTransitionBeta && !m_bFixingBeta &&
        !PlayerInCarOrRC() && !TheCamera.m_bCamDirectlyInFront &&
        !TheCamera.m_bCamDirectlyBehind)
        return false;
    bool isActiveCam = &TheCamera.Cams[TheCamera.ActiveCam] == this;
    bool allowed = PlayerInCarOrRC() || TheCamera.m_bUseTransitionBeta ||
                   TheCamera.m_bCamDirectlyInFront ||
                   TheCamera.m_bCamDirectlyBehind;
    if ((!isActiveCam || !allowed) && !m_bFixingBeta) {
        TheCamera.m_bCamDirectlyBehind = false;
        TheCamera.m_bCamDirectlyInFront = false;
        return true;
    }
    float targetSpeed = WrapPi(heading - Beta) * 0.1f;
    float speedDiff = targetSpeed - BetaSpeed;
    float accel = std::fabs(speedDiff) * 0.003f * CTimer::ms_fTimeStep;
    if (speedDiff <= 0.0f)
        accel = -accel;
    BetaSpeed += accel;
    if ((targetSpeed < 0.0f && BetaSpeed < targetSpeed) ||
        (targetSpeed > 0.0f && BetaSpeed > targetSpeed))
        BetaSpeed = targetSpeed;
    Beta += std::min(CTimer::ms_fTimeStep, 10.0f) * BetaSpeed;
    if ((PlayerInCarOrRC() || TheCamera.m_bCamDirectlyBehind) && isActiveCam)
        Beta = heading;
    if (TheCamera.m_bCamDirectlyInFront && isActiveCam)
        Beta = heading + 3.1415927f;
    float dist = Mag2D(Source.x - target.x, Source.y - target.y);
    if (TheCamera.m_bUseTransitionBeta && isActiveCam)
        Beta = m_fTransitionBeta;
    Source.x = target.x + std::cos(Beta) * dist;
    Source.y = target.y + std::sin(Beta) * dist;
    if (std::fabs(WrapPi(heading - Beta)) < 0.0349066f)
        m_bFixingBeta = false;
    TheCamera.m_bCamDirectlyBehind = false;
    TheCamera.m_bCamDirectlyInFront = false;
    return true;
}

// 0x4C02E4. Pointer-parameter meanings INFERENSI from the DW
// callers: entity, vehicle, target pos, last cam pos, vehicle
// up/right/forward columns, velocity, speed, angular velocity,
// angular speed, collision sphere.
void CCam::GetCoreDataForDWCineyCamMode(CEntity** entity, CVehicle** vehicle,
                                        CVector* targetPos, CVector* lastPos,
                                        CVector* up, CVector* right,
                                        CVector* forward, CVector* velocity,
                                        float* speed, CVector* angularVel,
                                        float* angularSpeed,
                                        CColSphere* sphere) {
    *entity = CamTargetEntity;
    *vehicle = reinterpret_cast<CVehicle*>(CamTargetEntity);
    *targetPos = PlaceablePos(CamTargetEntity);
    *lastPos = DWCineyCamLastPos;
    CPlaceable& placeable = *reinterpret_cast<CPlaceable*>(CamTargetEntity);
    if (placeable.m_pMat) {
        CMatrix& m = *placeable.m_pMat;
        *up = CVector(m.xz, m.yz, m.zz);
        *right = CVector(m.xx, m.yx, m.zx);
        *forward = CVector(m.xy, m.yy, m.zy);
    } else {
        float heading = placeable.m_transform.m_heading;
        *up = CVector(0.0f, 0.0f, 1.0f);
        *right = CVector(std::cos(heading), std::sin(heading), 0.0f);
        *forward = CVector(-std::sin(heading), std::cos(heading), 0.0f);
    }
    *velocity = CVector(Field<float>(CamTargetEntity, 0x68),
                        Field<float>(CamTargetEntity, 0x6C),
                        Field<float>(CamTargetEntity, 0x70));
    *speed = Mag(*velocity);
    *angularVel = CVector(Field<float>(CamTargetEntity, 0x74),
                          Field<float>(CamTargetEntity, 0x78),
                          Field<float>(CamTargetEntity, 0x7C));
    *angularSpeed = Mag(*angularVel);
    void* modelInfo =
        CModelInfo_ms_modelInfoPtrs[Field<int16>(CamTargetEntity, 0x32)];
    void* colModel = Field<void*>(modelInfo, 0x30);
    float radius = Field<float>(colModel, 0x24);
    CVector boundCentre = CEntity_GetBoundCentre(CamTargetEntity);
    CColSphere_Set(sphere, radius, boundCentre, 0, 0, 0xFF);
}

// 0x4C04CC
void CCam::CacheLastSettingsDWCineyCam() {
    DWCineyCamLastUp = Up;
    DWCineyCamLastRight = CrossProduct(Front, Up);
    DWCineyCamLastFwd = Front;
    DWCineyCamLastFov = FOV;
    // RwCamera near clip at +0xA8 (TERAMATI offset).
    DWCineyCamLastNearClip = Field<float>(Scene.camera, 0xA8);
    DWCineyCamLastPos = Source;
}

// 0x4C06EC. Float args INFERENSI: roll, fov, hand-shake scale,
// unused/near-clip related (fourth float not visibly consumed
// in the decompile apart from the fixed 0.4 near clip).
void CCam::Finalise_DW_CineyCams(CVector* source, CVector* target, float roll,
                                 float fov, float shakeScale, float) {
    auto orient = [this](float angle) {
        Up = CVector(std::sin(angle), 0.0f, std::cos(angle));
        CVector right = CrossProduct(Front, Up);
        right.Normalise();
        Up = CrossProduct(right, Front);
        if (Front.x == 0.0f && Front.y == 0.0f) {
            Front.x = 0.0001f; // 0x38D1B717
            Front.y = 0.0001f;
        }
        right = CrossProduct(Front, Up);
        right.Normalise();
        Up = CrossProduct(right, Front);
    };
    Front = CVector(target->x - source->x, target->y - source->y,
                    target->z - source->z);
    Front.Normalise();
    Source = *source;
    orient(roll);
    FOV = fov;
    RwCameraSetNearClipPlane(Scene.camera, 0.4f);
    CacheLastSettingsDWCineyCam();
    gLastFrameProcessedDWCineyCam =
        static_cast<int32>(CTimer::m_FrameCounter);
    CHandShaker_Process(gHandShaker, shakeScale);
    // Hand-shaker rotation matrix at gHandShaker+0x40 and roll
    // factor at +0x08 (offsets TERAMATI, names BELUM TERBUKTI).
    float shakeRoll = Field<float>(gHandShaker, 0x08) * shakeScale;
    CMatrix& shakeMatrix = Field<CMatrix>(gHandShaker, 0x40);
    Front = Multiply3x3(shakeMatrix, Front);
    Front.Normalise();
    Source = *source;
    orient(shakeRoll);
}

// 0x4C0B74. Mode is the eCamMode value; slot = mode-20
// (TERAMATI; DW modes 56..64 would be out of range, so callers
// pass a remapped value -- BELUM TERBUKTI).
bool CCam::IsTimeToExitThisDWCineyCamMode(int32 mode, CVector* source,
                                          CVector* target, float,
                                          bool checkLos) {
    int32 slot = mode - 20;
    if (slot < 0 || slot > 8)
        return true;
    if (gbExitCam[slot])
        return true;
    float dist = Mag(CVector(target->x - source->x, target->y - source->y,
                             target->z - source->z));
    bool outOfRange = dist < gMovieCamMinDist[slot] ||
                      dist > gMovieCamMaxDist[slot];
    bool blocked = false;
    if (checkLos) {
        CWorld::pIgnoreEntity = CamTargetEntity;
        CColPoint colPoint;
        CEntity* hitEntity = nullptr;
        blocked = CWorld::ProcessLineOfSight(
            *target, *source, colPoint, hitEntity, true, true, false, false,
            false, false, false, false);
        CWorld::pIgnoreEntity = nullptr;
    }
    if (!outOfRange && !blocked &&
        static_cast<int32>(CTimer::m_snTimeInMilliseconds) <=
            gDWCineyCamEndTime)
        return false;
    return true;
}

namespace {
// Shared DW ciney-cam skeleton (TERAMATI common flow: clear
// near-clip script flag, vehicle target, GetCoreData, mode
// init with start/end times + gbExitCam slot, LOS/range/time
// exit checks, Finalise). Per-mode trajectories in the
// original use mode-specific statics (gHCM for HeliChase,
// dirMove/fwd1 etc. for PlaneCams); the offset interpolation
// here is INFERENSI and the exact per-mode paths are
// BELUM TERBUKTI.
struct DWCamState {
    CVector startOffset;
    CVector endOffset;
};
DWCamState gDWCamStates[9];

float Rand01() {
    return static_cast<float>(std::rand()) * 4.6566129e-10f;
}

bool ProcessDWCam(CCam& cam, int32 mode, int32 slot, float dist,
                  float height, float fovStart, float fovEnd,
                  float minSpeed) {
    TheCamera.m_bUseNearClipScript = false;
    if (!cam.CamTargetEntity || EntityType(cam.CamTargetEntity) != 2)
        return false;
    CEntity* entity = nullptr;
    CVehicle* vehicle = nullptr;
    CVector targetPos, lastPos, up, right, forward, velocity, angularVel;
    float speed = 0.0f;
    float angularSpeed = 0.0f;
    alignas(16) uint8 sphere[64];
    cam.GetCoreDataForDWCineyCamMode(
        &entity, &vehicle, &targetPos, &lastPos, &up, &right, &forward,
        &velocity, &speed, &angularVel, &angularSpeed,
        reinterpret_cast<CColSphere*>(sphere));
    if (speed < minSpeed) {
        gbExitCam[slot] = true;
        return false;
    }
    int32 now = static_cast<int32>(CTimer::m_snTimeInMilliseconds);
    bool stale = gLastFrameProcessedDWCineyCam <
                 static_cast<int32>(CTimer::m_FrameCounter) - 1;
    if (gDWLastModeForCineyCam != mode || stale) {
        gDWLastModeForCineyCam = mode;
        gDWCineyCamStartTime = now;
        gDWCineyCamEndTime = now + gDWCamMaxDurationMs[slot];
        gbExitCam[slot] = false;
        float side = (std::rand() & 1) ? 1.0f : -1.0f;
        float along = dist * (0.5f + Rand01());
        float lateral = dist * 0.5f * side * (0.5f + Rand01());
        DWCamState& state = gDWCamStates[slot];
        state.startOffset = CVector(
            forward.x * along + right.x * lateral + up.x * height,
            forward.y * along + right.y * lateral + up.y * height,
            forward.z * along + right.z * lateral + up.z * height);
        state.endOffset = CVector(
            -forward.x * along + right.x * lateral + up.x * height,
            -forward.y * along + right.y * lateral + up.y * height,
            -forward.z * along + right.z * lateral + up.z * height);
        // Hand-shaker reset (offsets TERAMATI in HeliChase).
        Field<int64>(gHandShaker, 0x00) = 0;
        Field<float>(gHandShaker, 0x08) = 0.0f;
        Field<float>(gHandShaker, 0x24) =
            Rand01() * Field<float>(gHandShaker, 0x18);
        Field<float>(gHandShaker, 0x28) =
            Rand01() * Field<float>(gHandShaker, 0x1C);
        Field<float>(gHandShaker, 0x2C) =
            Rand01() * Field<float>(gHandShaker, 0x20);
    }
    if (gbExitCam[slot])
        return false;
    float progress = 0.0f;
    if (gDWCineyCamEndTime > gDWCineyCamStartTime) {
        progress = static_cast<float>(now - gDWCineyCamStartTime) /
                   static_cast<float>(gDWCineyCamEndTime -
                                      gDWCineyCamStartTime);
    }
    progress = Clamp(progress, 0.0f, 1.0f);
    // Sine ease (270-180p pattern TERAMATI in several modes).
    float ease = std::sin((270.0f - 180.0f * progress) * 3.1415927f /
                          180.0f) *
                     0.5f +
                 0.5f;
    DWCamState& state = gDWCamStates[slot];
    CVector offset(
        state.startOffset.x +
            (state.endOffset.x - state.startOffset.x) * ease,
        state.startOffset.y +
            (state.endOffset.y - state.startOffset.y) * ease,
        state.startOffset.z +
            (state.endOffset.z - state.startOffset.z) * ease);
    CVector source(targetPos.x + offset.x, targetPos.y + offset.y,
                   targetPos.z + offset.z);
    float camDist = Mag(offset);
    if (camDist < gMovieCamMinDist[slot] ||
        camDist > gMovieCamMaxDist[slot] || now > gDWCineyCamEndTime) {
        gbExitCam[slot] = true;
        return false;
    }
    CWorld::pIgnoreEntity = entity;
    CColPoint colPoint;
    CEntity* hitEntity = nullptr;
    bool blocked = CWorld::ProcessLineOfSight(
        targetPos, source, colPoint, hitEntity, true, true, false, false,
        false, false, false, false);
    CWorld::pIgnoreEntity = nullptr;
    if (blocked) {
        gbExitCam[slot] = true;
        return false;
    }
    float fov = fovStart + (fovEnd - fovStart) * ease;
    cam.Finalise_DW_CineyCams(&source, &targetPos, progress * 10.0f, fov,
                              1.0f, 1.0f);
    return true;
}
} // namespace

// 0x4AC06C (mode 56, slot 0; gHCM trajectory BELUM TERBUKTI)
bool CCam::Process_DW_HeliChaseCam(bool) {
    return ProcessDWCam(*this, MODE_DW_HELI_CHASE, 0, 50.0f, 22.0f, 55.0f,
                        22.0f, 0.0f);
}
// 0x4ACC74 (mode 57, slot 1)
bool CCam::Process_DW_CamManCam(bool) {
    return ProcessDWCam(*this, MODE_DW_CAM_MAN, 1, 50.0f, 2.0f, 42.5f,
                        15.0f, 0.0f);
}
// 0x4AD3CC (mode 58, slot 2)
bool CCam::Process_DW_BirdyCam(bool) {
    return ProcessDWCam(*this, MODE_DW_BIRDY, 2, 30.0f, 10.0f, 70.0f,
                        70.0f, 0.0f);
}
// 0x4ADD24 (mode 59, slot 3)
bool CCam::Process_DW_PlaneSpotterCam(bool) {
    return ProcessDWCam(*this, MODE_DW_PLANE_SPOTTER, 3, 50.0f, 2.0f,
                        41.0f, 12.0f, 0.0f);
}
// 0x4AE2D0 (mode 62, slot 6; speed >= 80 TERAMATI)
bool CCam::Process_DW_PlaneCam1(bool) {
    static float dirMove
        asm("_ZZN4CCam20Process_DW_PlaneCam1EbE7dirMove");
    (void)dirMove;
    return ProcessDWCam(*this, MODE_DW_PLANECAM1, 6, 80.0f, 5.0f, 70.0f,
                        70.0f, 80.0f);
}
// 0x4AE7CC (mode 63, slot 7; speed >= 80 TERAMATI)
bool CCam::Process_DW_PlaneCam2(bool) {
    return ProcessDWCam(*this, MODE_DW_PLANECAM2, 7, 80.0f, 5.0f, 70.0f,
                        70.0f, 80.0f);
}
// 0x4AECB4 (mode 64, slot 8; speed >= 80 TERAMATI)
bool CCam::Process_DW_PlaneCam3(bool) {
    static float fwd1 asm("_ZZN4CCam20Process_DW_PlaneCam3EbE4fwd1");
    (void)fwd1;
    return ProcessDWCam(*this, MODE_DW_PLANECAM3, 8, 80.0f, 5.0f, 70.0f,
                        70.0f, 80.0f);
}

// 0x4B3074
bool CCam::ProcessDWBustedCam1(CPed* ped, bool firstFrame) {
    static bool bKickOffBustedText
        asm("_ZZN4CCam19ProcessDWBustedCam1EP4CPedbE18bKickOffBustedText");
    static CVector offsetLookAt2
        asm("_ZZN4CCam19ProcessDWBustedCam1EP4CPedbE13offsetLookAt2");
    static CVector offsetPosAt2
        asm("_ZZN4CCam19ProcessDWBustedCam1EP4CPedbE12offsetPosAt2");
    (void)offsetLookAt2;
    if (firstFrame && Rand01() > 0.65f)
        return false;
    CEntity* target = TheCamera.pTargetEntity;
    if (!target || EntityType(target) != 3)
        return false;
    if (!ped)
        return false;
    float elapsed = (static_cast<float>(CTimer::m_snTimeInMilliseconds) -
                     static_cast<float>(gTimeDWBustedCamStarted)) /
                    1000.0f;
    float t = Clamp(elapsed, 0.0f, 1.0f);
    bKickOffBustedText = !bKickOffBustedText;
    if (t < 1.0f)
        bKickOffBustedText = true;
    // offsetPosAt2 initial (0,0,-0.5) TERAMATI; offsetLookAt2
    // initial zero and unused in the visible body.
    if (offsetPosAt2.x == 0.0f && offsetPosAt2.y == 0.0f &&
        offsetPosAt2.z == 0.0f)
        offsetPosAt2.z = -0.5f;
    CVector oldSource = Source;
    Source = PlaceablePos(target);
    FOV = 100.0f; // 0x42C80000
    void* clump = Field<void*>(ped, 0x20);
    void* hierarchy = GetAnimHierarchyFromSkinClump(clump);
    int32 index = RpHAnimIDGetIndex(hierarchy, 5);
    char* matrices =
        static_cast<char*>(RpHAnimHierarchyGetMatrixArray(hierarchy));
    CVector head = Field<CVector>(matrices + index * 0x40, 0x30);
    head.z += -0.06f - t * 0.5f;
    Source.x += offsetPosAt2.x;
    Source.y += offsetPosAt2.y;
    Source.z += offsetPosAt2.z;
    Front = CVector(head.x - Source.x, head.y - Source.y,
                    head.z - Source.z);
    Front.Normalise();
    Up = CVector(0.0f, 0.0f, 1.0f);
    CVector right = CrossProduct(Front, Up);
    right.Normalise();
    Up = CrossProduct(right, Front);
    if (!firstFrame) {
        if (!CWorld::GetIsLineOfSightClear(Source, head, true, false, false,
                                           true, false, false, false))
            Source = oldSource;
    } else {
        if (!CWorld::GetIsLineOfSightClear(Source, head, true, true, false,
                                           true, false, false, true))
            return false;
    }
    Field<uint64>(target, 0x28) &= ~0x80ULL;
    return true;
}

float CAR_FOV_START_SPEED asm("CAR_FOV_START_SPEED") = 0.4f; // 0x8855D4
float CAR_FOV_FADE_MULT asm("CAR_FOV_FADE_MULT") = 0.98f;    // 0x8855D8

namespace {
CPed* PlayerPed(int32 i) { return CWorld::Players[i].pPed; }
// CPed vehicle pointer at +0x708 (TERAMATI).
CVehicle* PlayerVehicle(int32 i) {
    return Field<CVehicle*>(PlayerPed(i), 0x708);
}
CVector PlayerPos(int32 i) {
    CVehicle* vehicle = PlayerVehicle(i);
    return PlaceablePos(vehicle ? static_cast<void*>(vehicle)
                                : static_cast<void*>(PlayerPed(i)));
}
} // namespace

// 0x4B4040
void CCam::Process_Cam_TwoPlayer_CalcSource(float beta, CVector* source,
                                            CVector* front,
                                            CVector* target) {
    float cosBeta = std::cos(beta);
    float cosAlpha = std::cos(Alpha);
    float sinBeta = std::sin(beta);
    float sinAlpha = std::sin(Alpha);
    *front = CVector(-cosBeta * cosAlpha, -cosAlpha * sinBeta, sinAlpha);
    CVector flatFront(-cosBeta * cosAlpha, -cosAlpha * sinBeta, 0.0f);
    flatFront.Normalise();
    CVector pos0 = PlaceablePos(PlayerPed(0));
    CVector pos1 = PlaceablePos(PlayerPed(1));
    CVector diff(pos0.x - pos1.x, pos0.y - pos1.y, 0.0f);
    float dist = 0.67f * Mag(CVector(pos0.x - pos1.x, pos0.y - pos1.y,
                                     pos0.z - pos1.z)) +
                 7.0f;
    diff.Normalise();
    float weight = (flatFront.x * diff.x + flatFront.y * diff.y) * -0.25f +
                   0.5f;
    *target = CVector(pos1.x * (1.0f - weight) + pos0.x * weight,
                      pos1.y * (1.0f - weight) + pos0.y * weight,
                      pos1.z * (1.0f - weight) + pos0.z * weight);
    *source = CVector(target->x - front->x * dist,
                      target->y - front->y * dist,
                      target->z - front->z * dist + 0.1f * dist);
}

// 0x4B4210
bool CCam::Process_Cam_TwoPlayer_TestLOSs(CVector pos) {
    gCurCamColVars = 5;
    CColPoint colPoint;
    CEntity* hitEntity = nullptr;
    CVector pos0 = PlaceablePos(PlayerPed(0));
    if (CWorld::ProcessLineOfSight(pos, pos0, colPoint, hitEntity, true,
                                   false, false, false, false, true, true,
                                   false))
        return false;
    CVector pos1 = PlaceablePos(PlayerPed(1));
    return !CWorld::ProcessLineOfSight(pos, pos1, colPoint, hitEntity, true,
                                       false, false, false, false, true,
                                       true, false);
}

// 0x4B4864
CEntity* CCam::Get_TwoPlayer_AimVector(CVector& out) {
    CPed* ped = PlayerPed(0);
    CVehicle* vehicle = Field<CVehicle*>(ped, 0x708);
    if (vehicle && Field<CPed*>(vehicle, 0x5A0) != ped)
        ped = PlayerPed(1);
    int32 weaponIndex = Field<int8>(ped, 0x8DC);
    int32 weaponType = Field<int32>(ped, weaponIndex * 0x20 + 0x730);
    int32 skill = CPed_GetWeaponSkill(ped);
    void* weaponInfo = CWeaponInfo_GetWeaponInfo(weaponType, skill);
    float range = Field<float>(weaponInfo, 0x08) * 2.0f;
    CVector pedPos = PlaceablePos(ped);
    // Weapon object reached via ped+weapon slot (offset
    // BELUM TERBUKTI); the original passes the current weapon.
    void* weapon = Field<char*>(ped, weaponIndex * 0x20 + 0x730);
    CEntity* target = CWeapon_FindNearestTargetEntityWithScreenCoors(
        weapon, X_Targetting, Y_Targetting, range, pedPos, nullptr, nullptr);
    if (target) {
        CVector targetPos = PlaceablePos(target);
        out = CVector(targetPos.x - Source.x, targetPos.y - Source.y,
                      targetPos.z - Source.z);
    } else {
        CVector right = CrossProduct(Front, Up);
        float tanHalfFov = std::tan(FOV * 0.017453292f * 0.5f);
        float yScale = tanHalfFov * Y_Targetting / CDraw_ms_fAspectRatio;
        out = CVector(Front.x + tanHalfFov * X_Targetting * right.x -
                          yScale * Up.x,
                      Front.y + tanHalfFov * X_Targetting * right.y -
                          yScale * Up.y,
                      Front.z + tanHalfFov * X_Targetting * right.z -
                          yScale * Up.z);
    }
    out.Normalise();
    return target;
}

// 0x4A8B18
void CCam::Process_Cam_TwoPlayer() {
    // One player in a car: follow that player (TERAMATI calls).
    for (int32 i = 0; i < 2; i++) {
        if (PlayerVehicle(i) && !PlayerVehicle(1 - i)) {
            CamTargetEntity =
                reinterpret_cast<CEntity*>(PlayerVehicle(i));
            CVector pos = PlayerPos(i);
            Process_FollowCar_SA(pos, Alpha, Beta, Distance, false);
            return;
        }
    }
    Alpha = -0.5235988f; // 0xBF060A92
    int32 now = static_cast<int32>(CTimer::m_snTimeInMilliseconds);
    CVector source, front, target;
    float beta = Beta;
    Process_Cam_TwoPlayer_CalcSource(beta, &source, &front, &target);
    if (Process_Cam_TwoPlayer_TestLOSs(source)) {
        gLastTime2PlayerCameraWasOK = now;
    } else {
        gLastTime2PlayerCameraCollided = now;
        // Try rotating beta away in 0.15 steps (TERAMATI step).
        for (int32 i = 0; i < 8; i++) {
            beta += 0.15f;
            Process_Cam_TwoPlayer_CalcSource(beta, &source, &front, &target);
            if (Process_Cam_TwoPlayer_TestLOSs(source))
                break;
        }
    }
    // Aim input rotates beta (TERAMATI constants).
    bool flag = false;
    float aim0 = CPad::GetPad(0)->AimWeaponLeftRight(PlayerPed(0), &flag);
    float aim1 = CPad::GetPad(1)->AimWeaponLeftRight(PlayerPed(1), &flag);
    float aim = Clamp(aim0 + aim1, -128.0f, 128.0f);
    if (std::fabs(aim) > 0.01f &&
        gLastTime2PlayerCameraCollided + 1000 <= now) {
        float step = aim * (FOV / 80.0f) * 0.0714286f * 0.01f;
        beta += Clamp(step, -0.15f, 0.15f);
        Process_Cam_TwoPlayer_CalcSource(beta, &source, &front, &target);
        if (!Process_Cam_TwoPlayer_TestLOSs(source))
            gLastTime2PlayerCameraCollided = now;
    }
    float diff = WrapPi(beta - Beta);
    Beta += Clamp(diff * 0.2f, -0.1f, 0.1f);
    Process_Cam_TwoPlayer_CalcSource(Beta, &source, &front, &target);
    Source = source;
    Front = front;
    Front.Normalise();
    Up = CVector(0.0f, 0.0f, 1.0f);
    CVector right = CrossProduct(Front, Up);
    right.Normalise();
    Up = CrossProduct(right, Front);
    m_cvecTargetCoorsForFudgeInter = target;
}

// 0x4A9330
void CCam::Process_Cam_TwoPlayer_InCarAndShooting() {
    CVehicle* vehicle = PlayerVehicle(0) ? PlayerVehicle(0)
                                         : PlayerVehicle(1);
    if (!vehicle)
        return;
    CamTargetEntity = reinterpret_cast<CEntity*>(vehicle);
    CVector pos = PlaceablePos(vehicle);
    float speed = Mag(CVector(Field<float>(vehicle, 0x68),
                              Field<float>(vehicle, 0x6C),
                              Field<float>(vehicle, 0x70)));
    if (speed > CAR_FOV_START_SPEED)
        FOV += speed - CAR_FOV_START_SPEED;
    if (FOV > 70.0f) {
        float fade = std::pow(CAR_FOV_FADE_MULT, CTimer::ms_fTimeStep);
        FOV = 70.0f + fade * (FOV - 70.0f);
    }
    FOV = Clamp(FOV, 70.0f, 100.0f);
    // Passenger aim input (TERAMATI constants, exact mixing
    // BELUM TERBUKTI).
    int32 passenger = PlayerVehicle(0) ? 1 : 0;
    CVector2D stick;
    CPad::GetPad(passenger)->GetLeftAnalogue(&stick);
    float aimScale = (FOV / 80.0f) * 0.0428571f;
    X_Targetting = Clamp(X_Targetting + stick.x * 3.6e-05f * aimScale *
                                          0.0714286f,
                        -0.9f, 0.9f);
    Y_Targetting = Clamp(Y_Targetting + stick.y * 3.6e-05f * aimScale,
                        -0.9f, 0.9f);
    Alpha = Clamp(Alpha + (X_Targetting + Y_Targetting) * -0.5f *
                              CTimer::ms_fTimeStep * 0.002f,
                  -1.0471976f, 0.4f);
    Process_FollowCar_SA(pos, Alpha, Beta, Distance, false);
}

// 0x4A9DE0
void CCam::Process_Cam_TwoPlayer_Separate_Cars() {
    FOV = 80.0f; // 0x42A00000
    CVehicle* vehicle0 = PlayerVehicle(0);
    CVehicle* vehicle1 = PlayerVehicle(1);
    if (!vehicle0 || !vehicle1)
        return;
    CVector pos0 = PlaceablePos(vehicle0);
    CVector pos1 = PlaceablePos(vehicle1);
    CVector diff(pos1.x - pos0.x, pos1.y - pos0.y, pos1.z - pos0.z);
    diff.Normalise();
    auto boundZ = [](CVehicle* vehicle) {
        void* modelInfo =
            CModelInfo_ms_modelInfoPtrs[Field<int16>(vehicle, 0x32)];
        void* colModel = Field<void*>(modelInfo, 0x30);
        return Field<float>(colModel, 0x14);
    };
    CVector behind0(pos0.x - diff.x * 6.0f, pos0.y - diff.y * 6.0f,
                    pos0.z + boundZ(vehicle0) + 1.0f - diff.z * 6.0f);
    CVector behind1(pos1.x + diff.x * 6.0f, pos1.y + diff.y * 6.0f,
                    pos1.z + boundZ(vehicle1) + 1.0f + diff.z * 6.0f);
    CVector front0(pos1.x - behind0.x, pos1.y - behind0.y,
                   pos1.z - behind0.z);
    front0.Normalise();
    CVector front1(pos0.x - behind1.x, pos0.y - behind1.y,
                   pos0.z - behind1.z);
    front1.Normalise();
    CVector side(behind0.x - behind1.x, behind0.y - behind1.y, 0.0f);
    side.Normalise();
    side.z = -0.1f;
    side.Normalise();
    float angle = CarWeAreFocussingOnI * 3.1415927f;
    float sinAngle = std::sin(angle);
    float weight = std::cos(angle) * 0.5f + 0.5f;
    float dist = Mag(CVector(pos0.x - pos1.x, pos0.y - pos1.y,
                             pos0.z - pos1.z));
    Source = CVector(behind1.x * (1.0f - weight) + behind0.x * weight -
                         sinAngle * side.x * dist * 0.75f,
                     behind1.y * (1.0f - weight) + behind0.y * weight -
                         sinAngle * side.y * dist * 0.75f,
                     behind1.z * (1.0f - weight) + behind0.z * weight -
                         sinAngle * side.z * dist * 0.75f);
    float frontWeight = 1.0f - sinAngle;
    Front = CVector(sinAngle * side.x +
                        (front1.x * (1.0f - weight) + front0.x * weight) *
                            frontWeight,
                    sinAngle * side.y +
                        (front1.y * (1.0f - weight) + front0.y * weight) *
                            frontWeight,
                    sinAngle * side.z +
                        (front1.z * (1.0f - weight) + front0.z * weight) *
                            frontWeight);
    Front.Normalise();
    m_cvecTargetCoorsForFudgeInter =
        CarWeAreFocussingOn == 0 ? pos1 : pos0;
    Up = CVector(0.0f, 0.0f, 1.0f);
    CVector right = CrossProduct(Up, Front);
    right.Normalise();
    Up = CrossProduct(Front, right);
    Up.Normalise();
    // Focus switching by velocity along Front (TERAMATI).
    CVehicle* focusVehicle = CarWeAreFocussingOn == 0 ? vehicle0 : vehicle1;
    CVehicle* otherVehicle = CarWeAreFocussingOn == 0 ? vehicle1 : vehicle0;
    CVector flatFront(Front.x, Front.y, 0.0f);
    flatFront.Normalise();
    float focusDot = Field<float>(focusVehicle, 0x68) * flatFront.x +
                     Field<float>(focusVehicle, 0x6C) * flatFront.y;
    float otherDot = -(Field<float>(otherVehicle, 0x68) * flatFront.x +
                       Field<float>(otherVehicle, 0x6C) * flatFront.y);
    if (focusDot < -0.13f && otherDot > focusDot)
        CarWeAreFocussingOn = CarWeAreFocussingOn == 0 ? 1 : 0;
    if (CarWeAreFocussingOn == 0) {
        CarWeAreFocussingOnI -= 0.04f * CTimer::ms_fTimeStep;
        if (CarWeAreFocussingOnI <= 0.0f)
            CarWeAreFocussingOnI = 0.0f;
    } else {
        CarWeAreFocussingOnI += 0.04f * CTimer::ms_fTimeStep;
        if (CarWeAreFocussingOnI >= 1.0f)
            CarWeAreFocussingOnI = 1.0f;
    }
}

// 0x4AA27C
void CCam::Process_Cam_TwoPlayer_Separate_Cars_TopDown() {
    FOV = 80.0f; // 0x42A00000
    CVector pos0 = PlayerPos(0);
    CVector pos1 = PlayerPos(1);
    bool inCar0 = PlayerVehicle(0) != nullptr;
    bool inCar1 = PlayerVehicle(1) != nullptr;
    float targetMult = (!inCar0 && !inCar1) ? 0.45f
                       : (inCar0 && inCar1) ? 1.0f
                                            : 0.75f;
    float diff = targetMult - m_fCameraHeightMultiplier;
    float step = CTimer::ms_fTimeStep * 0.005f;
    if (std::fabs(diff) >= step)
        m_fCameraHeightMultiplier += diff >= 0.0f ? step : -step;
    else
        m_fCameraHeightMultiplier = targetMult;
    float dist = Mag(CVector(pos0.x - pos1.x, pos0.y - pos1.y,
                             pos0.z - pos1.z)) +
                 10.0f;
    if (dist <= 30.0f)
        dist = 30.0f;
    dist *= m_fCameraHeightMultiplier;
    Source = CVector((pos0.x + pos1.x) * 0.5f,
                     (pos0.y + pos1.y) * 0.5f - 0.3894183f * dist,
                     (pos0.z + pos1.z) * 0.5f + 0.9210610f * dist);
    Front = CVector(0.0f, 0.3894183f, -0.9210610f);
    Up = CVector(0.0f, 0.9210610f, 0.3894183f);
    m_cvecTargetCoorsForFudgeInter = Source;
}

// 0x54E18C
void CCam::Process_FlyBy(const CVector&, float, float, float) {
    static uint32 ArrayMarkerSource
        asm("_ZZN4CCam13Process_FlyByERK7CVectorfffE17ArrayMarkerSource");
    static uint32 ArrayMarkerFront
        asm("_ZZN4CCam13Process_FlyByERK7CVectorfffE16ArrayMarkerFront");
    static uint32 ArrayMarkerUp
        asm("_ZZN4CCam13Process_FlyByERK7CVectorfffE13ArrayMarkerUp");
    static uint32 ArrayMarkerFOV
        asm("_ZZN4CCam13Process_FlyByERK7CVectorfffE14ArrayMarkerFOV");
    static float PsuedoFOV
        asm("_ZZN4CCam13Process_FlyByERK7CVectorfffE9PsuedoFOV");
    if (TheCamera.m_bcutsceneFinished)
        return;
    Up = CVector(0.0f, 0.0f, 1.0f);
    // Path arrays: [0]=FOV, [1]=Up, [2]=Source, [3]=Front
    // (TERAMATI offsets 0x948/0x950/0x958/0x960).
    float* fovPath = TheCamera.m_arrPathArray[0].m_arr_PathData;
    float* upPath = TheCamera.m_arrPathArray[1].m_arr_PathData;
    float* sourcePath = TheCamera.m_arrPathArray[2].m_arr_PathData;
    float* frontPath = TheCamera.m_arrPathArray[3].m_arr_PathData;
    float timeMs = 0.0f;
    if (!TheCamera.m_bStartingSpline) {
        m_fTimeElapsedFloat = 0.0f;
        int32 count = static_cast<int32>(sourcePath[0]);
        m_uiFinishTime =
            static_cast<uint32>(sourcePath[count * 10 - 9] * 1000.0f);
        ArrayMarkerSource = 11;
        TheCamera.m_bStartingSpline = 1;
        ArrayMarkerFront = 11;
        ArrayMarkerUp = 5;
        ArrayMarkerFOV = 5;
        PsuedoFOV = fovPath[2];
    } else {
        m_fTimeElapsedFloat +=
            1000.0f * (CTimer::ms_fTimeStepNonClipped / 50.0f);
        timeMs = static_cast<float>(
            static_cast<uint32>(static_cast<int32>(m_fTimeElapsedFloat)));
    }
    float finishMs = static_cast<float>(m_uiFinishTime);
    float upAngle = 0.0f;
    if (finishMs <= timeMs) {
        ArrayMarkerSource =
            static_cast<uint32>(static_cast<int32>(sourcePath[0]) * 10 - 9);
        ArrayMarkerFront =
            static_cast<uint32>(static_cast<int32>(frontPath[0]) * 10 - 9);
        ArrayMarkerUp =
            static_cast<uint32>(static_cast<int32>(upPath[0]) * 4 - 3);
        ArrayMarkerFOV =
            static_cast<uint32>(static_cast<int32>(fovPath[0]) * 4 - 3);
        FindSplinePathPositionVector(&Source, sourcePath, timeMs,
                                     ArrayMarkerSource);
        FindSplinePathPositionVector(&Front, frontPath, timeMs,
                                     ArrayMarkerFront);
        FindSplinePathPositionFloat(&upAngle, upPath, timeMs, ArrayMarkerUp);
        upAngle = upAngle * 3.1415927f / 180.0f + 1.5707964f;
        Up = CVector(std::cos(upAngle), 0.0f, std::sin(upAngle));
        FindSplinePathPositionFloat(&PsuedoFOV, fovPath, timeMs,
                                    ArrayMarkerFOV);
        ArrayMarkerSource = 0;
        ArrayMarkerFront = 0;
        ArrayMarkerUp = 0;
        ArrayMarkerFOV = 0;
        TheCamera.m_fPositionAlongSpline = 1.0f;
    } else {
        TheCamera.m_fPositionAlongSpline = timeMs / finishMs;
        while ((sourcePath[ArrayMarkerSource] - sourcePath[1]) * 1000.0f <=
               timeMs)
            ArrayMarkerSource += 10;
        FindSplinePathPositionVector(&Source, sourcePath, timeMs,
                                     ArrayMarkerSource);
        while ((frontPath[ArrayMarkerFront] - frontPath[1]) * 1000.0f <=
               timeMs)
            ArrayMarkerFront += 10;
        FindSplinePathPositionVector(&Front, frontPath, timeMs,
                                     ArrayMarkerFront);
        while ((upPath[ArrayMarkerUp] - upPath[1]) * 1000.0f <= timeMs)
            ArrayMarkerUp += 4;
        FindSplinePathPositionFloat(&upAngle, upPath, timeMs, ArrayMarkerUp);
        upAngle = upAngle * 3.1415927f / 180.0f + 1.5707964f;
        Up = CVector(std::cos(upAngle), 0.0f, std::sin(upAngle));
        while ((fovPath[ArrayMarkerFOV] - fovPath[1]) * 1000.0f <= timeMs)
            ArrayMarkerFOV += 4;
        FindSplinePathPositionFloat(&PsuedoFOV, fovPath, timeMs,
                                    ArrayMarkerFOV);
    }
    m_cvecTargetCoorsForFudgeInter = Front;
    Front = CVector(Front.x - Source.x, Front.y - Source.y,
                    Front.z - Source.z);
    Front.Normalise();
    CVector right = CrossProduct(Up, Front);
    Up = CrossProduct(Front, right);
    Up.Normalise();
    FOV = PsuedoFOV;
}

float fBike1stPersonOffsetZ asm("fBike1stPersonOffsetZ") = 0.15f; // 0x885854

// 0x4A8118. Float args: first is heading (TERAMATI use in
// ResetStatics), others unused in the visible body.
void CCam::Process_1stPerson(const CVector& target, float heading, float,
                             float) {
    static float timeLastWheelieWheelCam
        asm("_ZZN4CCam17Process_1stPersonERK7CVectorfffE23timeLastWheelieWheelCam");
    static float DontLookThroughWorldFixer
        asm("_ZZN4CCam17Process_1stPersonERK7CVectorfffE25DontLookThroughWorldFixer");
    gbFirstPersonRunThisFrame = true;
    CEntity* entity = CamTargetEntity;
    FOV = 70.0f;
    if (!entity || Field<void*>(entity, 0x20) == nullptr) {
        ResetStatics = false;
        return;
    }
    if (ResetStatics) {
        Beta = heading;
        Alpha = 0.0f;
        m_fInitialPlayerOrientation = heading;
        if (EntityType(entity) == 3) {
            float pedHeading = Field<float>(entity, 0x6C4);
            Alpha = 0.0f;
            Beta = pedHeading + 1.5707964f;
            m_fInitialPlayerOrientation = pedHeading + 1.5707964f;
        }
        DontLookThroughWorldFixer = 0.0f;
        TheCamera.m_fAvoidTheGeometryProbsTimer = 0.0f;
    }
    if (EntityType(entity) == 3) {
        ResetStatics = false;
        return;
    }
    float now = static_cast<float>(CTimer::m_snTimeInMilliseconds);
    if (now < timeLastWheelieWheelCam)
        timeLastWheelieWheelCam = 0.0f;
    float sinceWheelie = now - timeLastWheelieWheelCam;
    int32 vehicleType = Field<int32>(entity, 0x734);
    bool wheelieFlag = (Field<int8>(entity, 0x800) < 0);
    if (sinceWheelie < 3000.0f ||
        (vehicleType == 9 &&
         (wheelieFlag || TheCamera.m_fAvoidTheGeometryProbsTimer > 0.0f))) {
        if (sinceWheelie >= 3000.0f)
            timeLastWheelieWheelCam = now;
        CPad* pad = CPad::GetPad(0);
        if (pad->NewState.LeftShoulder2 == 0 &&
            pad->NewState.RightShoulder2 == 0) {
            if (Process_WheelCam(target, heading, 0.0f, 0.0f)) {
                if (Field<int8>(entity, 0x800) < 0) {
                    TheCamera.m_fAvoidTheGeometryProbsTimer = 50.0f;
                } else {
                    TheCamera.m_fAvoidTheGeometryProbsTimer -=
                        CTimer::ms_fTimeStep;
                    Field<uint8>(entity, 0x800) |= 0x80;
                }
                ResetStatics = false;
                return;
            }
            timeLastWheelieWheelCam = 0.0f;
            TheCamera.m_fAvoidTheGeometryProbsTimer = 0.0f;
            Field<uint8>(entity, 0x800) &= 0x7F;
        }
    }
    CMatrix& matrix = EntityMatrix(entity);
    CMatrix* useMatrix = &matrix;
    if (vehicleType == 9) {
        CBike_CalculateLeanMatrix(entity);
        useMatrix = &Field<CMatrix>(entity, 0x7B0);
    }
    void* modelInfo =
        CModelInfo_ms_modelInfoPtrs[Field<int16>(entity, 0x32)];
    int32 dummyOffset = Field<int32>(modelInfo, 0x6C) == 5 ? 0 : 0x30;
    char* dummies = Field<char*>(modelInfo, 0x90);
    CVector dummy = Field<CVector>(dummies + dummyOffset, 0);
    CVector offset(0.0f, dummy.y + 0.08f, dummy.z + 0.62f);
    FOV = 60.0f; // 0x42700000
    CVector rotated = Multiply3x3(*useMatrix, offset);
    CVector pos = PlaceablePos(entity);
    Source = CVector(pos.x + rotated.x, pos.y + rotated.y,
                     pos.z + rotated.z);
    if (vehicleType == 9) {
        CPed* driver = Field<CPed*>(entity, 0x5A0);
        if (driver) {
            CVector bonePos;
            CPed_GetBonePosition(driver, bonePos, 4, true);
            bonePos.x += Field<float>(entity, 0x68) * CTimer::ms_fTimeStep;
            bonePos.y += Field<float>(entity, 0x6C) * CTimer::ms_fTimeStep;
            bonePos.z += Field<float>(entity, 0x70) * CTimer::ms_fTimeStep;
            Source.z = bonePos.z + fBike1stPersonOffsetZ;
            CVector right = CrossProduct(Front, Up);
            CVector losStart(Source.x + right.x, Source.y + right.y,
                             Source.z + fBike1stPersonOffsetZ);
            CVector losEnd(Source.x - right.x, Source.y - right.y,
                           Source.z - fBike1stPersonOffsetZ);
            if (!CWorld::GetIsLineOfSightClear(losStart, losEnd, true,
                                               false, false, false, false,
                                               false, false)) {
                Source = pos;
                Source.z = bonePos.z + 0.62f + fBike1stPersonOffsetZ;
            }
        }
    } else if (vehicleType == 5) {
        Source.z += 0.5f;
    }
    bool upsideDown =
        CVehicle_IsUpsideDown(reinterpret_cast<CVehicle*>(entity));
    float fixerTarget = upsideDown ? 0.5f : 0.0f;
    bool reached = fixerTarget <= DontLookThroughWorldFixer;
    // Increment table at 0x74F460: {0.03, ?} (second value
    // BELUM TERBUKTI).
    DontLookThroughWorldFixer += upsideDown ? 0.03f : -0.03f;
    if (reached)
        DontLookThroughWorldFixer = fixerTarget;
    Source.z += DontLookThroughWorldFixer;
    Front = CVector(useMatrix->xy, useMatrix->yy, useMatrix->zy);
    Front.Normalise();
    Up = CVector(useMatrix->xz, useMatrix->yz, useMatrix->zz);
    Up.Normalise();
    CVector right = CrossProduct(Front, Up);
    right.Normalise();
    Up = CrossProduct(right, Front);
    Up.Normalise();
    float waterLevel = 0.0f;
    if (CWaterLevel_GetWaterLevel(Source.x, Source.y, Source.z, &waterLevel,
                                  true, nullptr) &&
        Source.z < waterLevel - 0.3f)
        ApplyUnderwaterBlur();
    ResetStatics = false;
}

namespace {
// Shared touch/mouse aim delta for Rocket/M16/AimWeapon
// (TERAMATI patterns; widget ids and MobileSettings offsets
// from the decompile, meanings INFERENSI).
void AimInputDelta(float fov, float& deltaBeta, float& deltaAlpha) {
    deltaBeta = 0.0f;
    deltaAlpha = 0.0f;
    float fovScale = fov / 80.0f;
    CVector2D delta;
    int32 inputType = CHID_GetInputType();
    if (inputType == 0) {
        if (CTouchInterface_IsTouched(0xAF, &delta, 1)) {
            float y = delta.y * -0.0007f;
            if (MobileSettings_settings[0x268 / 4] != 0)
                y = -y;
            deltaBeta = CTimer::ms_fTimeStep * delta.x * -0.001f * fovScale;
            deltaAlpha = CTimer::ms_fTimeStep * y * fovScale;
        }
    } else if (inputType == 1) {
        float x = 0.0f;
        float y = 0.0f;
        if (CTouchInterface_IsTouched(0xAF, &delta, 1)) {
            x = -delta.x;
            y = -delta.y;
        }
        if (CTouchInterface_IsTouched(0xA7, &delta, 1)) {
            x = -delta.x;
            y = -delta.y;
        }
        if (MobileSettings_settings[0x268 / 4] != 0)
            y = -y;
        float sensY = 0.0002f + 0.0003f *
                      (static_cast<float>(
                           MobileSettings_settings[0x420 / 4]) /
                       100.0f);
        float sensX = 0.0002f + 0.0004f *
                      (static_cast<float>(
                           MobileSettings_settings[0x3F8 / 4]) /
                       100.0f);
        deltaAlpha = CTimer::ms_fTimeStep * fovScale * y * sensY;
        deltaBeta = CTimer::ms_fTimeStep * fovScale * x * sensX;
    } else if (inputType == 2) {
        CPad::GetPad(0);
        float x = CPad::NewMouseControllerState.m_AmountMoved.x;
        float y = CPad::NewMouseControllerState.m_AmountMoved.y;
        if (CTouchInterface_IsTouched(0xA7, &delta, 1)) {
            x = delta.x * -0.075f;
            y = delta.y * -0.075f;
        } else {
            x = -x;
            y = -y;
        }
        if (MobileSettings_settings[0x268 / 4] != 0)
            y = -y;
        float sensX = 0.0005f + 0.01f *
                      (static_cast<float>(
                           MobileSettings_settings[0x4E8 / 4]) /
                       100.0f);
        float sensY = 0.0005f + 0.0075f *
                      (static_cast<float>(
                           MobileSettings_settings[0x510 / 4]) /
                       100.0f);
        deltaBeta = fovScale * x * sensX;
        deltaAlpha = y * sensY;
    }
}
} // namespace

// 0x4A5484
void CCam::Process_Rocket(const CVector&, float, float, float,
                          bool heatSeeking) {
    CEntity* entity = CamTargetEntity;
    if (entity && EntityType(entity) == 3) {
        FOV = 70.0f;
        if (ResetStatics) {
            float beta;
            if (CHID_GetInputType() == 2 &&
                Field<void*>(entity, 0x8E0) == nullptr) {
                beta = Beta;
            } else {
                Alpha = 0.0f;
                beta = Field<float>(entity, 0x6C4) - 1.5707964f;
                Beta = beta;
            }
            m_fInitialPlayerOrientation = beta;
            ResetStatics = false;
            m_bCollisionChecksOn = true;
        }
        void* rwObject = Field<void*>(entity, 0x20);
        if (rwObject) {
            CPlaceable& placeable = *reinterpret_cast<CPlaceable*>(entity);
            void* rwMatrix = Field<char*>(rwObject, 0x08) + 0x20;
            if (!placeable.m_pMat)
                CSimpleTransform_UpdateRwMatrix(&placeable.m_transform,
                                                rwMatrix);
            else
                CMatrix_UpdateRwMatrix(placeable.m_pMat, rwMatrix);
        }
        CEntity_UpdateRwFrame(entity);
        CEntity_UpdateRpHAnim(entity);
        CPed_GetBonePosition(reinterpret_cast<CPed*>(entity), Source, 5,
                             true);
        Source.z += 0.1f;
        float deltaBeta, deltaAlpha;
        AimInputDelta(FOV, deltaBeta, deltaAlpha);
        Beta = WrapPi(Beta + deltaBeta);
        Alpha = Clamp(Alpha + deltaAlpha, -1.5620697f, 1.0471976f);
        Front = CVector(-std::cos(Beta) * std::cos(Alpha),
                        -std::cos(Alpha) * std::sin(Beta),
                        std::sin(Alpha));
        GetVectorsReadyForRW();
        float heading =
            CGeneral::GetATanOfXY(Front.x, Front.y) - 1.5707964f;
        Field<float>(TheCamera.pTargetEntity, 0x6C4) = heading;
        Field<float>(TheCamera.pTargetEntity, 0x6C8) = heading;
        if (heatSeeking) {
            CPed* player = FindPlayerPed(-1);
            void* playerData = Field<void*>(player, 0x540);
            if (Field<int32>(playerData, 0xB0) == 0)
                Field<int32>(playerData, 0xB0) =
                    static_cast<int32>(CTimer::m_snTimeInMilliseconds);
            CEntity* locked = Field<CEntity*>(playerData, 0xB8);
            CEntity* target = CWeapon_PickTargetForHeatSeekingMissile(
                Source, Front, 1.2f, reinterpret_cast<CEntity*>(player),
                false, locked);
            bool losClear = false;
            if (target) {
                uint32& lockFlags = Field<uint32>(playerData, 0xC4);
                if (CTimer::m_snTimeInMilliseconds -
                        ((lockFlags & 0x7FFFFFFF) == 0 ? 1 : 0) >=
                    0x3E9) {
                    lockFlags = (lockFlags & 0x80000000) |
                                (CTimer::m_snTimeInMilliseconds > 1 ? 1 : 0);
                    uint64 playerFlags = Field<uint64>(player, 0x28);
                    uint64 targetFlags = Field<uint64>(target, 0x28);
                    Field<uint64>(player, 0x28) = playerFlags & ~1ULL;
                    Field<uint64>(target, 0x28) = targetFlags & ~1ULL;
                    losClear = CWorld::GetIsLineOfSightClear(
                        PlaceablePos(player), PlaceablePos(target), true,
                        true, false, true, false, true, false);
                    Field<uint64>(player, 0x28) =
                        (Field<uint64>(player, 0x28) & ~1ULL) |
                        (playerFlags & 1);
                    Field<uint64>(target, 0x28) =
                        (Field<uint64>(target, 0x28) & ~1ULL) |
                        (targetFlags & 1);
                    lockFlags = (lockFlags & 0x7FFFFFFF) |
                                (losClear ? 0x80000000 : 0);
                } else {
                    losClear = (lockFlags >> 31) != 0;
                }
            }
            if (!losClear)
                target = nullptr;
            int32 now = static_cast<int32>(CTimer::m_snTimeInMilliseconds);
            int32 lockStart;
            if (!target) {
                Field<int32>(playerData, 0xB0) = now;
                lockStart = now;
            } else {
                if (target != locked)
                    Field<int32>(playerData, 0xB0) = now;
                CWeaponEffects_MarkTarget(0, PlaceablePos(target), 0xFF,
                                          0xFF, 0xFF, 100, 1.3f, 1);
                lockStart = Field<int32>(playerData, 0xB0);
            }
            bool lockedOn = static_cast<uint32>(now - lockStart) < 0x5DD;
            gCrossHair[0x14] = 0xFF;
            gCrossHair[0x15] = lockedOn ? 0xFF : 0;
            gCrossHair[0x16] = lockedOn ? 0xFF : 0;
            Field<float>(gCrossHair, 0x04) = 0.0f;
            Field<float>(gCrossHair, 0x24) = lockedOn ? 0.0f : 1.0f;
            Field<CEntity*>(playerData, 0xB8) = target;
        }
    }
    RwCameraSetNearClipPlane(Scene.camera, 0.15f);
}

// 0x4AA960
void CCam::Process_1rstPersonPedOnPC(const CVector&, float heading, float,
                                     float) {
    static CVector InitialHeadPos
        asm("_ZZN4CCam25Process_1rstPersonPedOnPCERK7CVectorfffE14InitialHeadPos");
    if (Mode != MODE_SNIPER_RUNABOUT)
        FOV = 70.0f;
    TheCamera.m_1rstPersonRunCloseToAWall = false;
    CEntity* entity = CamTargetEntity;
    if (!entity || Field<void*>(entity, 0x20) == nullptr) {
        ResetStatics = false;
        RwCameraSetNearClipPlane(Scene.camera, 0.05f);
        return;
    }
    if (EntityType(entity) != 3) {
        ResetStatics = false;
        RwCameraSetNearClipPlane(Scene.camera, 0.05f);
        return;
    }
    CVector headOffset = vecHeadCamOffset;
    void* clump = Field<void*>(entity, 0x20);
    void* hierarchy = GetAnimHierarchyFromSkinClump(clump);
    int32 boneTag = ConvertPedNode2BoneTag(2);
    int32 index = RpHAnimIDGetIndex(hierarchy, boneTag);
    char* matrices =
        static_cast<char*>(RpHAnimHierarchyGetMatrixArray(hierarchy));
    void* boneMatrix = matrices + index * 0x40;
    TestMatrix(boneMatrix);
    RwV3dTransformPoints(&headOffset, &headOffset, 1, boneMatrix);
    CVector zeroScale(0.0f, 0.0f, 0.0f);
    RwMatrixScale(boneMatrix, &zeroScale, 1);
    if (ResetStatics) {
        Beta = heading;
        Alpha = 0.0f;
        m_fInitialPlayerOrientation = heading;
        float pedHeading = Field<float>(entity, 0x6C4);
        Alpha = 0.0f;
        Beta = pedHeading + 1.5707964f;
        m_bCollisionChecksOn = true;
        m_fInitialPlayerOrientation = pedHeading + 1.5707964f;
        m_vecBufferedPlayerBodyOffset = headOffset;
        InitialHeadPos = headOffset;
    }
    m_vecBufferedPlayerBodyOffset.y = headOffset.y;
    CVector source;
    if (!TheCamera.m_bHeadBob) {
        CMatrix& matrix = EntityMatrix(entity);
        float dx = headOffset.x - InitialHeadPos.x;
        float dy = headOffset.y - InitialHeadPos.y;
        CVector forward(matrix.xy, matrix.yy, 0.0f);
        forward.Normalise();
        float bob = Mag2D(dx, dy);
        CVector pos = PlaceablePos(entity);
        source = CVector(pos.x + 1.23f * bob * forward.x,
                         pos.y + 1.23f * bob * forward.y,
                         pos.z + 0.59f);
    } else {
        float sway = TheCamera.m_fGaitSwayBuffer;
        m_vecBufferedPlayerBodyOffset.x =
            headOffset.x * (1.0f - sway) +
            m_vecBufferedPlayerBodyOffset.x * sway;
        m_vecBufferedPlayerBodyOffset.z =
            headOffset.z * (1.0f - sway) +
            m_vecBufferedPlayerBodyOffset.z * sway;
        CMatrix& matrix = EntityMatrix(entity);
        source = matrix * m_vecBufferedPlayerBodyOffset;
    }
    Source = source;
    CVector bonePos;
    CPed_GetBonePosition(reinterpret_cast<CPed*>(entity), bonePos, 3, true);
    float deltaBeta, deltaAlpha;
    CPad* pad = CPad::GetPad(0);
    float mouseX = CPad::NewMouseControllerState.m_AmountMoved.x;
    float mouseY = CPad::NewMouseControllerState.m_AmountMoved.y;
    float fovScale = FOV / 80.0f;
    if (mouseX == 0.0f && mouseY == 0.0f) {
        int16 lookX = pad->LookAroundLeftRight();
        int16 lookY = pad->LookAroundUpDown();
        float signX = lookX < 1 ? 1.0f : -1.0f;
        float signY = lookY > -1 ? 1.0f : -1.0f;
        float x = static_cast<float>(-lookX);
        float y = static_cast<float>(lookY);
        deltaBeta = CTimer::ms_fTimeStep * fovScale * 0.0571429f * signX *
                    ((x / 100.0f) * x / 100.0f);
        deltaAlpha = fovScale * 0.0714286f * signY *
                     ((y / 150.0f) * y / 150.0f);
    } else {
        deltaBeta = mouseX * -3.0f * 0.0025f * fovScale;
        deltaAlpha = mouseY * 4.0f * 0.0015f;
    }
    Beta = WrapPi(Beta + deltaBeta);
    Alpha = Clamp(Alpha + deltaAlpha * fovScale, -1.5620697f, 1.0471976f);
    if (CPed_IsPlayer(reinterpret_cast<CPed*>(entity))) {
        void* attached = Field<void*>(entity, 0x150);
        if (attached) {
            float baseHeading;
            CPlaceable& attachedPlaceable =
                *reinterpret_cast<CPlaceable*>(attached);
            if (!attachedPlaceable.m_pMat) {
                baseHeading = attachedPlaceable.m_transform.m_heading;
            } else {
                baseHeading = std::atan2(-attachedPlaceable.m_pMat->xy,
                                         attachedPlaceable.m_pMat->yy);
            }
            switch (Field<int16>(entity, 0x958)) {
            case 0: baseHeading += 1.5707964f; break;
            case 1: baseHeading += 3.1415927f; break;
            case 2: baseHeading -= 1.5707964f; break;
            default: break;
            }
            float limit = Field<float>(entity, 0x95C);
            float diff = Clamp(WrapPi(Beta - baseHeading), -limit, limit);
            Beta = baseHeading + diff;
        }
    }
    Front = CVector(std::cos(Beta) * std::cos(Alpha),
                    std::cos(Alpha) * std::sin(Beta), std::sin(Alpha));
    Front.Normalise();
    Source.x += 0.4f * Front.x;
    Source.y += 0.4f * Front.y;
    Source.z += 0.4f * Front.z;
    TheCamera.m_AlphaForPlayerAnim1rstPerson = Alpha;
    GetVectorsReadyForRW();
    float pedHeading = std::atan2(-Front.x, Front.y);
    CEntity* target = TheCamera.pTargetEntity;
    Field<float>(target, 0x6C4) = pedHeading;
    Field<float>(target, 0x6C8) = pedHeading;
    CPlaceable& targetPlaceable = *reinterpret_cast<CPlaceable*>(target);
    if (!targetPlaceable.m_pMat)
        targetPlaceable.m_transform.m_heading = pedHeading;
    else
        CMatrix_SetRotateZOnly(targetPlaceable.m_pMat, pedHeading);
    void* rwObject = Field<void*>(target, 0x20);
    if (rwObject) {
        void* rwMatrix = Field<char*>(rwObject, 0x08) + 0x20;
        if (!targetPlaceable.m_pMat)
            CSimpleTransform_UpdateRwMatrix(&targetPlaceable.m_transform,
                                            rwMatrix);
        else
            CMatrix_UpdateRwMatrix(targetPlaceable.m_pMat, rwMatrix);
    }
    if (Mode == MODE_SNIPER_RUNABOUT) {
        bool zoomOut = pad->SniperZoomOut();
        bool zoomIn = pad->SniperZoomIn();
        float factor = (10000.0f + 255.0f * CTimer::ms_fTimeStep) / 10000.0f;
        if (zoomOut)
            FOV *= factor;
        else if (zoomIn)
            FOV /= factor;
        // Sniper overlay colour fields (offsets TERAMATI).
        Field<int32>(&TheCamera, 0x88) = 180;
        Field<int32>(&TheCamera, 0x8C) = 180;
        Field<int32>(&TheCamera, 0x90) = 180;
        Field<int32>(&TheCamera, 0x94) = 180;
        Field<int32>(&TheCamera, 0xA4) = 0x78;
        float minFov = Mode == MODE_CAMERA ? 3.0f : 12.0f;
        FOV = Clamp(FOV, minFov, 70.0f);
    }
    ResetStatics = false;
    RwCameraSetNearClipPlane(Scene.camera, 0.05f);
}

float fBaseDist asm("fBaseDist") = 1.7f;                    // 0x885864
float fAngleDist asm("fAngleDist") = 2.0f;                  // 0x885868
float fFalloff asm("fFalloff") = 3.0f;                      // 0x88586C
float fStickSens asm("fStickSens") = 0.01f;                 // 0x885870
float fTranslateCamUp asm("fTranslateCamUp") = 0.8f;        // 0x885874
uint16 nFadeControlThreshhold asm("nFadeControlThreshhold") = 45; // 0x885878
float fDefaultAlphaOrient asm("fDefaultAlphaOrient") = -0.22f; // 0x88587C
float fRangePlayerRadius asm("fRangePlayerRadius") = 0.5f;  // 0x88541C
extern uint8 gaTempSphereColPoints[] asm("gaTempSphereColPoints"); // 0xC188D8

namespace {
// Near-clip sphere sweep shared by follow cams (TERAMATI in
// FollowPedWithMouse): shrink near clip / pull Source toward
// target when geometry is inside the near plane.
void NearClipSphereSweep(CCam& cam, const CVector& target) {
    float tanHalf = std::tan(cam.FOV * 3.1415927f / 180.0f * 0.5f);
    float radiusScale = tanHalf * CDraw_ms_fAspectRatio * 1.1f;
    for (int32 i = 0; i < 6; i++) {
        float nearClip = Field<float>(Scene.camera, 0xA8);
        CVector centre(cam.Source.x + cam.Front.x * nearClip,
                       cam.Source.y + cam.Front.y * nearClip,
                       cam.Source.z + cam.Front.z * nearClip);
        CEntity* hit = CWorld::TestSphereAgainstWorld(
            centre, nearClip * radiusScale, nullptr, true, true, false,
            true, false, false);
        if (!hit)
            break;
        CVector point = Field<CVector>(gaTempSphereColPoints, 0);
        CVector rel(point.x - cam.Source.x, point.y - cam.Source.y,
                    point.z - cam.Source.z);
        float along = rel.x * cam.Front.x + rel.y * cam.Front.y +
                      rel.z * cam.Front.z;
        CVector perp(rel.x - cam.Front.x * along,
                     rel.y - cam.Front.y * along,
                     rel.z - cam.Front.z * along);
        float newNear = std::min(nearClip, Mag(perp) / radiusScale);
        if (newNear <= 0.1f)
            newNear = 0.1f;
        if (newNear < nearClip)
            RwCameraSetNearClipPlane(Scene.camera, newNear);
        if (newNear == 0.1f) {
            cam.Source = CVector(
                cam.Source.x + 0.3f * (target.x - cam.Source.x),
                cam.Source.y + 0.3f * (target.y - cam.Source.y),
                cam.Source.z + 0.3f * (target.z - cam.Source.z));
        }
    }
}
} // namespace

// 0x4A1894. First float arg is heading (TERAMATI use).
void CCam::Process_FollowPedWithMouse(const CVector& targetPos, float heading,
                                      float, float) {
    FOV = 70.0f;
    if (!CamTargetEntity || EntityType(CamTargetEntity) != 3)
        return;
    if (ResetStatics) {
        Rotating = false;
        m_bCollisionChecksOn = true;
        CPad::GetPad(0)->ClearMouseHistory();
        ResetStatics = false;
    }
    CVehicle* playerVehicle = FindPlayerVehicle(-1, false);
    bool inTrain = playerVehicle &&
                   Field<int32>(playerVehicle, 0x734) == 6;
    CVector target(targetPos.x, targetPos.y,
                   targetPos.z + fTranslateCamUp);
    CPad* pad = CPad::GetPad(0);
    float deltaBeta = 0.0f;
    float deltaAlpha = 0.0f;
    float fovScale = FOV / 80.0f;
    if ((pad->DisablePlayerControls >> 5 & 1) == 0) {
        float mouseX = CPad::NewMouseControllerState.m_AmountMoved.x;
        float mouseY = CPad::NewMouseControllerState.m_AmountMoved.y;
        if ((mouseX == 0.0f && mouseY == 0.0f) ||
            pad->DisablePlayerControls != 0) {
            int16 lookX = pad->LookAroundLeftRight();
            int16 lookY = pad->LookAroundUpDown();
            deltaBeta = CTimer::ms_fTimeStep * fStickSens *
                        static_cast<float>(-lookX) * fovScale * 0.0714286f;
            deltaAlpha = CTimer::ms_fTimeStep * fStickSens *
                         static_cast<float>(lookY) * fovScale * 0.0428571f;
        } else {
            deltaBeta = mouseX * -2.5f * 0.0025f * fovScale;
            deltaAlpha = mouseY * 4.0f * 0.0015f * fovScale;
        }
    } else {
        CVector rel(Source.x - target.x, Source.y - target.y,
                    Source.z - target.z);
        rel.Normalise();
        float desiredBeta = rel.z >= -0.9f
                                ? std::atan2(rel.y, rel.x)
                                : heading + 3.1415927f;
        deltaBeta = desiredBeta - Beta;
        deltaAlpha = 0.0f;
    }
    bool fadingIn = TheCamera.m_bFading &&
                    TheCamera.m_iFadingDirection == 1;
    if ((fadingIn && CDraw_FadeValue > 200) ||
        (!fadingIn && CDraw_FadeValue >= 0xC9) ||
        (pad->DisablePlayerControls >> 5 & 1) != 0) {
        if (Alpha < fDefaultAlphaOrient - 0.05f)
            deltaAlpha = 0.05f;
        else if (Alpha < fDefaultAlphaOrient ||
                 Alpha > fDefaultAlphaOrient + 0.05f)
            deltaAlpha = fDefaultAlphaOrient - Alpha;
        else
            deltaAlpha = 0.0f;
    }
    Beta = WrapPi(Beta + deltaBeta);
    Alpha = Clamp(Alpha + deltaAlpha, -1.5620697f, 0.7853982f);
    float distAngle = Alpha > 0.0f
                          ? std::min(Alpha * fFalloff, 1.5707964f)
                          : Alpha;
    float dist = fBaseDist + std::cos(distAngle) * fAngleDist;
    if (TheCamera.m_bUseTransitionBeta)
        Beta = m_fTransitionBeta;
    if ((PlayerInCarOrRC() || TheCamera.m_bCamDirectlyBehind))
        Beta = TheCamera.m_PedOrientForBehindOrInFront + 3.1415927f;
    if (TheCamera.m_bCamDirectlyInFront)
        Beta = TheCamera.m_PedOrientForBehindOrInFront;
    float useBeta = inTrain ? heading : Beta;
    if (inTrain)
        Beta = heading;
    Front = CVector(-std::cos(useBeta) * std::cos(Alpha),
                    -std::cos(Alpha) * std::sin(useBeta), std::sin(Alpha));
    Source = CVector(target.x + std::cos(useBeta) * std::cos(Alpha) * dist,
                     target.y + std::sin(useBeta) * std::cos(Alpha) * dist,
                     target.z - std::sin(Alpha) * dist);
    m_cvecTargetCoorsForFudgeInter = target;
    CWorld::pIgnoreEntity = CamTargetEntity;
    CColPoint colPoint;
    CEntity* hitEntity = nullptr;
    bool hit = CWorld::ProcessLineOfSight(target, Source, colPoint,
                                          hitEntity, true, true, true, true,
                                          false, false, true, false);
    if (hit) {
        CVector hitPos = colPoint.m_vecPosition;
        float hitDist = Mag(CVector(target.x - hitPos.x, target.y - hitPos.y,
                                    target.z - hitPos.z));
        if (EntityType(hitEntity) != 3 || dist - hitDist <= 0.4f) {
            Source = hitPos;
            if (hitDist < 0.6f) {
                float nearClip = std::max(hitDist - 0.3f, 0.05f);
                RwCameraSetNearClipPlane(Scene.camera, nearClip);
            }
        } else {
            CColPoint colPoint2;
            CEntity* hitEntity2 = nullptr;
            if (CWorld::ProcessLineOfSight(hitPos, Source, colPoint2,
                                           hitEntity2, true, true, true,
                                           true, false, false, true,
                                           false)) {
                Source = colPoint2.m_vecPosition;
                float hitDist2 = Mag(CVector(target.x - Source.x,
                                             target.y - Source.y,
                                             target.z - Source.z));
                if (hitDist2 < 0.6f) {
                    float nearClip = std::max(hitDist2 - 0.3f, 0.05f);
                    RwCameraSetNearClipPlane(Scene.camera, nearClip);
                }
            } else {
                float nearClip = std::min(dist - hitDist - 0.35f, 0.9f);
                RwCameraSetNearClipPlane(Scene.camera, nearClip);
            }
        }
    }
    CWorld::pIgnoreEntity = nullptr;
    NearClipSphereSweep(*this, target);
    float actualDist = Mag(CVector(target.x - Source.x, target.y - Source.y,
                                   target.z - Source.z));
    if (Distance <= actualDist) {
        float blend = std::pow(0.92f, CTimer::ms_fTimeStep);
        float newDist = actualDist * (1.0f - blend) + blend * Distance;
        Distance = newDist;
        if (actualDist > 0.05f) {
            Source = CVector(
                target.x + newDist * (Source.x - target.x) / actualDist,
                target.y + newDist * (Source.y - target.y) / actualDist,
                target.z + newDist * (Source.z - target.z) / actualDist);
        }
        float nearClip = newDist - fRangePlayerRadius;
        if (nearClip < Field<float>(Scene.camera, 0xA8))
            RwCameraSetNearClipPlane(Scene.camera,
                                     std::max(nearClip, 0.1f));
    } else {
        Distance = actualDist;
    }
    TheCamera.m_bCamDirectlyBehind = false;
    TheCamera.m_bCamDirectlyInFront = false;
    GetVectorsReadyForRW();
    if (fadingIn && CDraw_FadeValue > 0x80) {
        float pedHeading = std::atan2(-Front.x, Front.y);
        CEntity* targetEntity = TheCamera.pTargetEntity;
        Field<float>(targetEntity, 0x6C4) = pedHeading;
        Field<float>(targetEntity, 0x6C8) = pedHeading;
        CPlaceable& placeable = *reinterpret_cast<CPlaceable*>(targetEntity);
        if (!placeable.m_pMat)
            placeable.m_transform.m_heading = pedHeading;
        else
            CMatrix_SetRotateZOnly(placeable.m_pMat, pedHeading);
        void* rwObject = Field<void*>(targetEntity, 0x20);
        if (rwObject) {
            void* rwMatrix = Field<char*>(rwObject, 0x08) + 0x20;
            if (!placeable.m_pMat)
                CSimpleTransform_UpdateRwMatrix(&placeable.m_transform,
                                                rwMatrix);
            else
                CMatrix_UpdateRwMatrix(placeable.m_pMat, rwMatrix);
        }
    }
}

extern uint8 ControlsManager[] asm("ControlsManager");

// 0x4A3EA8
void CCam::Process_M16_1stPerson(const CVector&, float, float, float) {
    static bool FailedTestTwelveFramesAgo
        asm("_ZZN4CCam21Process_M16_1stPersonERK7CVectorfffE25FailedTestTwelveFramesAgo");
    static float TargetFOV
        asm("_ZZN4CCam21Process_M16_1stPersonERK7CVectorfffE9TargetFOV");
    CEntity* entity = CamTargetEntity;
    if (!entity || EntityType(entity) != 3)
        return;
    bool isPlayer = CPed_IsPlayer(reinterpret_cast<CPed*>(entity));
    if (ResetStatics) {
        if (isPlayer && TheCamera.m_bEnable1rstPersonCamCntrlsScript) {
            Beta = CTheScripts_fCameraHeadingWhenPlayerIsAttached;
        } else if (CHID_GetInputType() == 2 &&
                   Field<void*>(entity, 0x8E0) == nullptr) {
            // keep Beta
        } else {
            Alpha = 0.0f;
            Beta = Field<float>(entity, 0x6C4) - 1.5707964f;
        }
        m_fInitialPlayerOrientation = Beta;
        ResetStatics = false;
        m_bCollisionChecksOn = true;
        FailedTestTwelveFramesAgo = false;
        TargetFOV = FOV;
    }
    // Zoom: mouse wheel actions 8/9, else sniper zoom buttons.
    int32 zoomOutAction =
        CControllerConfigManager_GetMouseButtonAssociatedWithAction(8);
    int32 zoomInAction =
        CControllerConfigManager_GetMouseButtonAssociatedWithAction(9);
    float wheel = CPad::NewMouseControllerState.m_fWheelMoved;
    float wheelFactor = (10000.0f + std::fabs(wheel) * 7.0f) / 10000.0f;
    if ((zoomInAction == 4 && wheel > 0.0f) ||
        (zoomInAction == 5 && wheel < 0.0f))
        TargetFOV /= wheelFactor;
    if ((zoomOutAction == 4 && wheel > 0.0f) ||
        (zoomOutAction == 5 && wheel < 0.0f))
        TargetFOV *= wheelFactor;
    CPad* pad = CPad::GetPad(0);
    float zoomFactor =
        (10000.0f + 255.0f * CTimer::ms_fTimeStep) / 10000.0f;
    if (pad->SniperZoomOut())
        TargetFOV *= zoomFactor;
    else if (pad->SniperZoomIn())
        TargetFOV /= zoomFactor;
    float minFov = Mode == MODE_CAMERA ? 3.0f : 12.0f;
    TargetFOV = Clamp(TargetFOV, minFov, 70.0f);
    if (std::fabs(TargetFOV - FOV) <= 0.5f)
        FOV += (TargetFOV - FOV) * 0.5f;
    else
        FOV = TargetFOV;
    Field<int32>(&TheCamera, 0x88) = 180;
    Field<int32>(&TheCamera, 0x8C) = 180;
    Field<int32>(&TheCamera, 0x90) = 180;
    Field<int32>(&TheCamera, 0x94) = 180;
    Field<int32>(&TheCamera, 0xA4) = 0x78;
    // Scripted attached heading step.
    if (TheCamera.m_bEnable1rstPersonCamCntrlsScript) {
        float step = CTheScripts_fCameraHeadingStepWhenPlayerIsAttached;
        float diff = WrapPi(
            CTheScripts_fCameraHeadingWhenPlayerIsAttached - Beta);
        if (std::fabs(diff) < step)
            Beta = CTheScripts_fCameraHeadingWhenPlayerIsAttached;
        else
            Beta += diff > 0.0f ? step : -step;
    }
    float deltaBeta, deltaAlpha;
    AimInputDelta(FOV, deltaBeta, deltaAlpha);
    // Cam-bump sway (TERAMATI constants).
    int32 now = static_cast<int32>(CTimer::m_snTimeInMilliseconds);
    if (now < m_nCamBumpedTime + CAM_BUMPED_END_TIME) {
        float phase = static_cast<float>(now - m_nCamBumpedTime) /
                      static_cast<float>(CAM_BUMPED_SWING_PERIOD) *
                      6.2831855f;
        float damp = std::pow(CAM_BUMPED_DAMP_RATE, CTimer::ms_fTimeStep);
        deltaBeta += std::sin(phase) * m_fCamBumpedHorz *
                     CAM_BUMPED_MOVE_MULT;
        deltaAlpha += std::cos(phase) * m_fCamBumpedVert *
                      CAM_BUMPED_MOVE_MULT;
        m_fCamBumpedHorz *= damp;
        m_fCamBumpedVert *= damp;
    }
    Beta = WrapPi(Beta + deltaBeta);
    Alpha = Clamp(Alpha + deltaAlpha, -1.5620697f, 1.0471976f);
    CEntity_UpdateRpHAnim(entity);
    CVector bonePos;
    CPed_GetBonePosition(reinterpret_cast<CPed*>(entity), bonePos, 5, true);
    Source = bonePos;
    Source.z += 0.1f;
    Front = CVector(-std::cos(Beta) * std::cos(Alpha),
                    -std::cos(Alpha) * std::sin(Beta), std::sin(Alpha));
    GetVectorsReadyForRW();
    float heading = std::atan2(-Front.x, Front.y);
    Field<float>(entity, 0x6C4) = heading;
    Field<float>(entity, 0x6C8) = heading;
    RwCameraSetNearClipPlane(Scene.camera, 0.05f);
    (void)FailedTestTwelveFramesAgo;
}

// 0x4A5B04
void CCam::Process_AimWeapon(const CVector& targetPos, float heading, float,
                             float) {
    static CVector vecWeaponTargetPos
        asm("_ZZN4CCam17Process_AimWeaponERK7CVectorfffE18vecWeaponTargetPos");
    static float FIGHT_AIM_TOWARD_TARGET
        asm("_ZZN4CCam17Process_AimWeaponERK7CVectorfffE23FIGHT_AIM_TOWARD_TARGET");
    static float FIGHT_AIM_ANGLE_ALPHA
        asm("_ZZN4CCam17Process_AimWeaponERK7CVectorfffE21FIGHT_AIM_ANGLE_ALPHA");
    static float FIGHT_AIM_ANGLE_BETA
        asm("_ZZN4CCam17Process_AimWeaponERK7CVectorfffE20FIGHT_AIM_ANGLE_BETA");
    static float sAimWeaponMeleeLOSCounter
        asm("_ZZN4CCam17Process_AimWeaponERK7CVectorfffE25sAimWeaponMeleeLOSCounter");
    CEntity* entity = CamTargetEntity;
    if (!entity || EntityType(entity) != 3)
        return;
    CPed* ped = reinterpret_cast<CPed*>(entity);
    void* intel = Field<void*>(entity, 0x538);
    void* useGunTask = CPedIntelligence_GetTaskUseGun(intel);
    void* jetPackTask = CPedIntelligence_GetTaskJetPack(intel);
    int32 weaponIndex = Field<int8>(entity, 0x8DC);
    void* weapon = Field<char*>(entity, weaponIndex * 0x20 + 0x730);
    bool melee = CWeapon_IsTypeMelee(weapon);
    if (ResetStatics) {
        Alpha = 0.0f;
        Beta = Field<float>(entity, 0x6C4) - 1.5707964f;
        m_fInitialPlayerOrientation = Beta;
        ResetStatics = false;
        m_bCollisionChecksOn = true;
        FIGHT_AIM_TOWARD_TARGET = 0.0f;
        ACQUIRED_FREEAIM_DIRECTION = 1.0f;
        ACQUIRED_FREEAIM_INCAR_IDLE_COUNTER = 60000;
        ACQUIRED_FREEAIM_PEDHEADING = -1001.0f;
    }
    FOV = Clamp(FOV, 12.0f, 70.0f);
    if (FOV < 70.0f)
        FOV = std::min(FOV + CTimer::ms_fTimeStep, 70.0f);
    void* fightingTask = CPedIntelligence_GetTaskFighting(intel);
    if (fightingTask || melee) {
        float step = std::max(CTimer::ms_fTimeStep, 0.7f);
        if (std::fabs(sAimWeaponMeleeLOSCounter) <= step) {
            CVector from = PlaceablePos(entity);
            bool clear = CWorld::GetIsLineOfSightClear(
                from, targetPos, true, true, false, true, false, true,
                true);
            sAimWeaponMeleeLOSCounter = clear ? 100.0f : -100.0f;
        }
        sAimWeaponMeleeLOSCounter +=
            sAimWeaponMeleeLOSCounter > 0.0f ? -step : step;
        float decay = std::pow(0.96f, CTimer::ms_fTimeStep);
        FIGHT_AIM_ANGLE_ALPHA *= decay;
        FIGHT_AIM_ANGLE_BETA *= decay;
        FIGHT_AIM_TOWARD_TARGET *= decay;
    }
    bool ducking = CPedIntelligence_GetTaskDuck(intel, true) != nullptr;
    float deltaBeta, deltaAlpha;
    AimInputDelta(FOV, deltaBeta, deltaAlpha);
    Beta = WrapPi(Beta + deltaBeta +
                  FIGHT_AIM_ANGLE_BETA * 3.1415927f / 180.0f);
    float alphaLimit = ducking ? 0.7f : 1.0471976f;
    Alpha = Clamp(Alpha + deltaAlpha +
                      FIGHT_AIM_ANGLE_ALPHA * 3.1415927f / 180.0f,
                  -1.5620697f, alphaLimit);
    if (TheCamera.m_bEnable1rstPersonCamCntrlsScript) {
        float step = CTheScripts_fCameraHeadingStepWhenPlayerIsAttached;
        float diff = WrapPi(
            CTheScripts_fCameraHeadingWhenPlayerIsAttached - Beta);
        Beta += Clamp(diff, -step, step);
    }
    CEntity_UpdateRpHAnim(entity);
    CVector target = targetPos;
    target.z += ducking ? 0.3f : 0.8f;
    float dist = jetPackTask ? 4.0f : (useGunTask ? 2.2f : 3.0f);
    Front = CVector(-std::cos(Beta) * std::cos(Alpha),
                    -std::cos(Alpha) * std::sin(Beta), std::sin(Alpha));
    CVector right = CrossProduct(Front, CVector(0.0f, 0.0f, 1.0f));
    right.Normalise();
    float tanHalf = std::tan(FOV * 0.5f * 3.1415927f / 180.0f);
    float xOffset = CCamera::m_f3rdPersonCHairMultX * tanHalf * dist;
    float yOffset = CCamera::m_f3rdPersonCHairMultY * tanHalf * dist /
                    CDraw_ms_fAspectRatio;
    Source = CVector(target.x - Front.x * dist + right.x * xOffset,
                     target.y - Front.y * dist + right.y * xOffset,
                     target.z - Front.z * dist + yOffset);
    vecWeaponTargetPos = target;
    CWorld::pIgnoreEntity = entity;
    CColPoint colPoint;
    CEntity* hitEntity = nullptr;
    if (CWorld::ProcessLineOfSight(target, Source, colPoint, hitEntity,
                                   true, true, true, true, false, false,
                                   true, false))
        Source = colPoint.m_vecPosition;
    CWorld::pIgnoreEntity = nullptr;
    m_cvecTargetCoorsForFudgeInter = target;
    GetVectorsReadyForRW();
    float pedHeading = std::atan2(-Front.x, Front.y);
    Field<float>(entity, 0x6C4) = pedHeading;
    Field<float>(entity, 0x6C8) = pedHeading;
    (void)heading;
    (void)ped;
    (void)FIGHT_AIM_TOWARD_TARGET;
}

// 0x49FD38
void CCam::Process_FollowCar_SA(const CVector& targetPos, float heading,
                                float, float, bool) {
    static float sBlendExtraPos
        asm("_ZZN4CCam20Process_FollowCar_SAERK7CVectorfffbE14sBlendExtraPos");
    CEntity* entity = CamTargetEntity;
    if (!entity || EntityType(entity) != 2)
        return;
    CVehicle* vehicle = reinterpret_cast<CVehicle*>(entity);
    TheCamera.ApplyVehicleCameraTweaks(vehicle);
    int32 appearance = CVehicle_GetVehicleAppearance(vehicle);
    void* colModel = CEntity_GetColModel(entity);
    float boundMinY = Field<float>(colModel, 0x04);
    float boundMaxY = Field<float>(colModel, 0x10);
    float boundMaxZ = Field<float>(colModel, 0x14);
    float vehicleLength = boundMaxY - boundMinY;
    // Speed FOV (TERAMATI CAR_FOV constants).
    float speed = Mag(CVector(Field<float>(entity, 0x68),
                              Field<float>(entity, 0x6C),
                              Field<float>(entity, 0x70)));
    if (speed > CAR_FOV_START_SPEED)
        FOV += speed - CAR_FOV_START_SPEED;
    if (FOV > 70.0f) {
        float fade = std::pow(CAR_FOV_FADE_MULT, CTimer::ms_fTimeStep);
        FOV = 70.0f + fade * (FOV - 70.0f);
    }
    FOV = Clamp(FOV, 70.0f, 100.0f);
    // Extra-position blend (TERAMATI 0.02 step).
    bool extraPos = MobileSettings_settings[0x1A0 / 4] == 0 &&
                    CVehicle_CanUseCameraHeightSetting(vehicle);
    if (extraPos)
        sBlendExtraPos = std::min(
            sBlendExtraPos + 0.02f * CTimer::ms_fTimeStep, 1.0f);
    else
        sBlendExtraPos = std::max(
            sBlendExtraPos - 0.02f * CTimer::ms_fTimeStep, 0.0f);
    CMatrix& matrix = EntityMatrix(entity);
    float vehicleHeading = std::atan2(-matrix.xy, matrix.yy);
    float desiredBeta = vehicleHeading - 1.5707964f + 3.1415927f;
    if (TheCamera.m_bUseTransitionBeta)
        desiredBeta = m_fTransitionBeta;
    if (TheCamera.m_bCamDirectlyBehind)
        desiredBeta = TheCamera.m_PedOrientForBehindOrInFront + 3.1415927f;
    if (TheCamera.m_bCamDirectlyInFront)
        desiredBeta = TheCamera.m_PedOrientForBehindOrInFront;
    float diff = WrapPi(desiredBeta - Beta);
    float betaStep = Clamp(diff * 0.04f * CTimer::ms_fTimeStep,
                           -0.1f, 0.1f);
    if (ResetStatics || std::fabs(diff) < 0.02f)
        Beta = desiredBeta;
    else
        Beta = WrapPi(Beta + betaStep);
    float heightSetting = 1.3f;
    float dist = vehicleLength * 0.65f + 4.0f + sBlendExtraPos * 0.4f;
    float alpha = Clamp(Alpha, -0.35f, 0.65f);
    if (appearance == 3 || appearance == 5)
        dist += 4.0f;
    CVector target = targetPos;
    target.z += boundMaxZ * 0.5f + heightSetting * sBlendExtraPos;
    Front = CVector(-std::cos(Beta) * std::cos(alpha),
                    -std::cos(alpha) * std::sin(Beta), std::sin(alpha));
    Source = CVector(target.x - Front.x * dist, target.y - Front.y * dist,
                     target.z - Front.z * dist + 1.0f);
    m_cvecTargetCoorsForFudgeInter = target;
    CWorld::pIgnoreEntity = entity;
    CColPoint colPoint;
    CEntity* hitEntity = nullptr;
    if (CWorld::ProcessLineOfSight(target, Source, colPoint, hitEntity,
                                   true, true, true, true, false, false,
                                   true, false))
        Source = colPoint.m_vecPosition;
    CWorld::pIgnoreEntity = nullptr;
    NearClipSphereSweep(*this, target);
    Distance = Mag(CVector(target.x - Source.x, target.y - Source.y,
                           target.z - Source.z));
    TheCamera.m_bCamDirectlyBehind = false;
    TheCamera.m_bCamDirectlyInFront = false;
    GetVectorsReadyForRW();
    ResetStatics = false;
    (void)heading;
}

// 0x4A22B8
void CCam::Process_FollowPed_SA(const CVector& targetPos, float heading,
                                float, float, bool) {
    CEntity* entity = CamTargetEntity;
    if (!entity || EntityType(entity) != 3)
        return;
    // batch57 TERAMATI disasm 0x4A2308-0x4A230C: sesudah
    // cek type==3 orig memanggil CPed::IsPlayer dan
    // return bila bukan player; rev lama langsung
    // GetTaskSwim/JetPack (batch56 cam logdiff@6 orig
    // GetTaskSwim sesudah IsPlayer vs rev GetTaskJetPack).
    if (!CPed_IsPlayer(reinterpret_cast<CPed*>(entity)))
        return;
    void* intel = Field<void*>(entity, 0x538);
    bool swimming = CPedIntelligence_GetTaskSwim(intel) != nullptr;
    // batch59: Swim XOR JetPack + parachute kondisional
    // (proposal batch59-next E, disasm 0x4A23xx-0x4A24xx;
    // A/B batch58 cam #0 logdiff@6 orig GetTaskSwim vs
    // rev GetTaskJetPack -- rev lama memanggil semua
    // tanpa syarat, orig berhenti di Swim non-null).
    bool jetPack = !swimming &&
                   CPedIntelligence_GetTaskJetPack(intel) != nullptr;
    bool parachute = !swimming && !jetPack &&
                     CPedIntelligence_GetUsingParachute(intel);
    bool ducking = CPedIntelligence_GetTaskDuck(intel, true) != nullptr;
    if (ResetStatics) {
        Beta = heading + 3.1415927f;
        Alpha = -0.22f;
        vecPedPosEst = targetPos;
        vecPedPosTrend = CVector(0.0f, 0.0f, 0.0f);
        CPad::GetPad(0)->ClearMouseHistory();
        ResetStatics = false;
        m_bCollisionChecksOn = true;
    }
    if (FOV < 70.0f)
        FOV = std::min(FOV + CTimer::ms_fTimeStep, 70.0f);
    else if (FOV > 70.0f)
        FOV = std::max(FOV - CTimer::ms_fTimeStep, 70.0f);
    CPad* pad = CPad::GetPad(0);
    bool forceBehind = pad->GetForceCameraBehindPlayer() ||
                       gForceCamBehindPlayer;
    float desiredBeta = heading + 3.1415927f;
    if (TheCamera.m_bUseTransitionBeta)
        desiredBeta = m_fTransitionBeta;
    if (TheCamera.m_bCamDirectlyBehind)
        desiredBeta = TheCamera.m_PedOrientForBehindOrInFront + 3.1415927f;
    if (TheCamera.m_bCamDirectlyInFront)
        desiredBeta = TheCamera.m_PedOrientForBehindOrInFront;
    float diff = WrapPi(desiredBeta - Beta);
    bool aimInput = false;
    bool flag = false;
    if (pad->AimWeaponLeftRight(reinterpret_cast<CPed*>(entity), &flag) !=
            0.0f ||
        pad->AimWeaponUpDown(reinterpret_cast<CPed*>(entity), &flag) != 0)
        aimInput = true;
    if (forceBehind || aimInput || std::fabs(diff) < 2.9670596f) {
        float rate = std::pow(0.9f, CTimer::ms_fTimeStep);
        Beta = WrapPi(Beta + diff * (1.0f - rate));
    }
    float desiredAlpha = swimming ? -0.2617994f
                         : jetPack ? -0.3490659f
                                   : fDefaultAlphaOrient;
    if (ducking)
        desiredAlpha -= 0.2f;
    if (parachute)
        desiredAlpha = -0.6f;
    Alpha += (desiredAlpha - Alpha) *
             (1.0f - std::pow(0.9f, CTimer::ms_fTimeStep));
    Alpha = Clamp(Alpha, -1.5620697f, 0.7853982f);
    CVector target = targetPos;
    target.z += ducking ? 0.3f : fTranslateCamUp;
    float dist = fBaseDist + std::cos(std::min(
                                 std::max(Alpha, 0.0f) * fFalloff,
                                 1.5707964f)) *
                                 fAngleDist;
    Front = CVector(-std::cos(Beta) * std::cos(Alpha),
                    -std::cos(Alpha) * std::sin(Beta), std::sin(Alpha));
    Source = CVector(target.x - Front.x * dist, target.y - Front.y * dist,
                     target.z - Front.z * dist);
    m_cvecTargetCoorsForFudgeInter = target;
    CWorld::pIgnoreEntity = entity;
    CColPoint colPoint;
    CEntity* hitEntity = nullptr;
    if (CWorld::ProcessLineOfSight(target, Source, colPoint, hitEntity,
                                   true, true, true, true, false, false,
                                   true, false))
        Source = colPoint.m_vecPosition;
    CWorld::pIgnoreEntity = nullptr;
    NearClipSphereSweep(*this, target);
    Distance = Mag(CVector(target.x - Source.x, target.y - Source.y,
                           target.z - Source.z));
    TheCamera.m_bCamDirectlyBehind = false;
    TheCamera.m_bCamDirectlyInFront = false;
    GetVectorsReadyForRW();
}
