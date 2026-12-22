// CCamera — see Camera.h for scope/status. Bodies below follow
// the arm64 disassembly of the locked target build function by
// function; addresses in comments are the original entry points.
// External classes not yet reversed are reached through
// asm-labelled declarations carrying the original mangled names
// and raw field offsets (names for those offsets are BELUM
// TERBUKTI unless noted), the same pattern as Physical.cpp.
#include "Camera.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../Maths/Maths.h" // CrossProduct, Multiply3x3, Invert
#include "General.h"        // CGeneral::GetATanOfXY
#include "Pad.h"            // CPad
#include "Timer.h"          // CTimer
#include "World.h"          // CWorld, CColPoint

CCamera TheCamera; // 0xBBA8D0
float CCamera::m_fMouseAccelHorzntl;   // 0xBBB680
float CCamera::m_fMouseAccelVertical;  // 0xBBB684
float CCamera::m_f3rdPersonCHairMultX; // 0xBBB688
float CCamera::m_f3rdPersonCHairMultY; // 0xBBB68C

namespace {

// --- Raw-offset field access for not-yet-reversed classes ---
template <typename T>
T& Field(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
const T& Field(const void* base, std::size_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

// CPlaceable position the way the original inlines it: matrix
// translation when allocated, else the simple transform. For
// CCamera itself m_pMat points at m_cameraMatrix (ctor quirk).
CVector PlaceablePos(const CPlaceable& p) {
    return p.m_pMat ? CVector(p.m_pMat->tx, p.m_pMat->ty, p.m_pMat->tz)
                    : p.m_transform.m_translate;
}
CVector EntityPos(const void* e) {
    return PlaceablePos(*static_cast<const CPlaceable*>(e));
}

float Clamp(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

} // namespace

// --- Player lookups (Core/Player.cpp in the original) ---
CPed* FindPlayerPed(int32 player);                    // 0x4EFAE0
CVehicle* FindPlayerVehicle(int32 player, bool arg);  // 0x4EFDEC
CEntity* FindPlayerEntity(int32 player);             // (Player.cpp)
CVector FindPlayerCoors(int32 player);                // (Player.cpp)
CVector FindPlayerSpeed(int32 player);                // (Player.cpp)

// --- CPed / CVehicle / CPlayerPed methods (asm-labelled) ---
bool CPed_IsAlive(const CPed* ped) asm("_ZNK4CPed7IsAliveEv");
bool CPed_IsPlayer(const CPed* ped) asm("_ZNK4CPed8IsPlayerEv");
void CPed_SetPedState(CPed* ped, int32 state)
    asm("_ZN4CPed11SetPedStateE9ePedState");
bool CPed_CanWeRunAndFireWithWeapon(CPed* ped)
    asm("_ZN4CPed25CanWeRunAndFireWithWeaponEv");
void CPlayerPed_ClearWeaponTarget(CPlayerPed* ped)
    asm("_ZN10CPlayerPed17ClearWeaponTargetEv");
int32 CVehicle_GetVehicleAppearance(const CVehicle* vehicle)
    asm("_ZNK8CVehicle20GetVehicleAppearanceEv");
bool CVehicle_CanPedOpenLocks(const CVehicle* vehicle, const CPed* ped)
    asm("_ZNK8CVehicle15CanPedOpenLocksEPK4CPed");
extern bool CVehicle_m_bEnableMouseSteering
    asm("_ZN8CVehicle22m_bEnableMouseSteeringE");

// CPedIntelligence tasks: only null-ness is tested here.
void* CPedIntelligence_GetTaskDuck(const void* intel, bool a)
    asm("_ZNK16CPedIntelligence11GetTaskDuckEb");
void* CPedIntelligence_GetTaskHold(const void* intel, bool a)
    asm("_ZNK16CPedIntelligence11GetTaskHoldEb");
void* CPedIntelligence_GetTaskSwim(const void* intel)
    asm("_ZNK16CPedIntelligence11GetTaskSwimEv");
void* CPedIntelligence_GetTaskJetPack(const void* intel)
    asm("_ZNK16CPedIntelligence14GetTaskJetPackEv");
bool CPedIntelligence_GetUsingParachute(const void* intel)
    asm("_ZNK16CPedIntelligence17GetUsingParachuteEv");

// --- World / collision / water / cull zones ---
bool CWaterLevel_GetWaterLevel(float x, float y, float z, float* level,
                               bool a, CVector* normal)
    asm("_ZN11CWaterLevel13GetWaterLevelEfffPfbP7CVector");
bool CWaterLevel_GetWaterLevelNoWaves(float x, float y, float z,
                                      float* level, float* a, float* b)
    asm("_ZN11CWaterLevel20GetWaterLevelNoWavesEfffPfS0_S0_");
extern float CWaterLevel_ms_WaterFog asm("_ZN11CWaterLevel11ms_WaterFogE");
bool CCullZones_CamCloseInForPlayer()
    asm("_ZN10CCullZones19CamCloseInForPlayerEv");
bool CCullZones_CamStairsForPlayer()
    asm("_ZN10CCullZones18CamStairsForPlayerEv");
bool CCullZones_FindZoneWithStairsAttributeForPlayer()
    asm("_ZN10CCullZones36FindZoneWithStairsAttributeForPlayerEv");
bool CGarages_IsPointInAGarageCameraZone(CVector pos)
    asm("_ZN8CGarages26IsPointInAGarageCameraZoneE7CVector");
bool CGarages_CameraShouldBeOutside()
    asm("_ZN8CGarages21CameraShouldBeOutsideEv");
void CGarage_FindDoorsWithGarage(CGarage* garage, void** door1,
                                 void** door2)
    asm("_ZN7CGarage19FindDoorsWithGarageEPP7CObjectS2_");
bool CGameLogic_IsCoopGameGoingOn()
    asm("_ZN10CGameLogic17IsCoopGameGoingOnEv");
extern int32 CGameLogic_n2PlayerPedInFocus
    asm("_ZN10CGameLogic18n2PlayerPedInFocusE");
extern uint32 CCheat_m_nLastScriptBypasstime
    asm("_ZN6CCheat23m_nLastScriptBypasstimeE");

// CCollision statics + cone cast (Collision.h placeholder
// CCamera prevents including it here; asm labels instead).
extern uint8 CCollision_bCamCollideWithVehicles
    asm("_ZN10CCollision23bCamCollideWithVehiclesE");
extern uint8 CCollision_bCamCollideWithPeds
    asm("_ZN10CCollision19bCamCollideWithPedsE");
extern uint8 CCollision_bCamCollideWithObjects
    asm("_ZN10CCollision22bCamCollideWithObjectsE");
extern float CCollision_relVelCamCollisionVehiclesSqr
    asm("_ZN10CCollision29relVelCamCollisionVehiclesSqrE");
bool CCollision_CheckPeds(CVector* a, CVector* b, float* dist)
    asm("_ZN10CCollision9CheckPedsEP7CVectorS1_Pf");
bool CCollision_CameraConeCastVsWorldCollision(void* sphere1,
                                               void* sphere2,
                                               float* dist, float a)
    asm("_ZN10CCollision30CameraConeCastVsWorldCollisionEP10CColSphereS1_"
        "Pff");
void CColSphere_Set(void* sphere, float radius, const CVector& centre,
                    uint8 surface, uint8 piece, uint8 lighting)
    asm("_ZN10CColSphere3SetEfRK7CVectorhhh");

// --- CDraw / CHud / CText / sprites ---
extern uint8 CDraw_FadeRed asm("_ZN5CDraw7FadeRedE");
extern uint8 CDraw_FadeGreen asm("_ZN5CDraw9FadeGreenE");
extern uint8 CDraw_FadeBlue asm("_ZN5CDraw8FadeBlueE");
extern float CDraw_ms_fAspectRatio asm("_ZN5CDraw15ms_fAspectRatioE");
extern float CDraw_ms_fFOV asm("_ZN5CDraw7ms_fFOVE");
extern float CDraw_ms_fNearClipZ asm("_ZN5CDraw13ms_fNearClipZE");
extern float CDraw_ms_fFarClipZ asm("_ZN5CDraw12ms_fFarClipZE");
extern uint8 CDraw_FadeValue asm("_ZN5CDraw9FadeValueE");
void CDraw_SetFOV(float fov, bool a) asm("_ZN5CDraw6SetFOVEfb");
extern float CRenderer_ms_lodDistScale
    asm("_ZN9CRenderer15ms_lodDistScaleE");
extern float CMBlur_Drunkness asm("_ZN6CMBlur9DrunknessE");
void CMBlur_MotionBlurRender(RwCamera* camera, uint32 red, uint32 green,
                             uint32 blue, int32 alpha, uint32 type,
                             int32 addAlpha)
    asm("_ZN6CMBlur16MotionBlurRenderEP8RwCamerajjjjij");
extern uint8 CCutsceneMgr_ms_running asm("_ZN12CCutsceneMgr10ms_runningE");
extern uint8 CCutsceneMgr_ms_useLodMultiplier
    asm("_ZN12CCutsceneMgr19ms_useLodMultiplierE");
extern float CWeather_WaterDepth asm("_ZN8CWeather10WaterDepthE");
extern float CWeather_UnderWaterness asm("_ZN8CWeather14UnderWaternessE");
extern uint8 CPostEffects_m_bSpeedFXUserFlagCurrentFrame
    asm("_ZN12CPostEffects30m_bSpeedFXUserFlagCurrentFrameE");
extern uint8 CPostEffects_m_bSpeedFXTestMode
    asm("_ZN12CPostEffects18m_bSpeedFXTestModeE");

// --- Audio ---
extern char AudioEngine[] asm("AudioEngine"); // 0xBB65F8, size 0x2F50
bool CAudioEngine_IsLoadingTuneActive(void* engine)
    asm("_ZN12CAudioEngine19IsLoadingTuneActiveEv");
void CAudioEngine_SetMusicFaderScalingFactor(void* engine, float factor)
    asm("_ZN12CAudioEngine26SetMusicFaderScalingFactorEf");

// --- RenderWare ---
RwCamera* RwCameraSetNearClipPlane(RwCamera* camera, float nearClip)
    asm("_Z24RwCameraSetNearClipPlaneP8RwCameraf");
RwCamera* RwCameraSetFarClipPlane(RwCamera* camera, float farClip)
    asm("_Z23RwCameraSetFarClipPlaneP8RwCameraf");
int32 RwRenderStateSet(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
void RwFrameUpdateObjects(void* frame) asm("_Z20RwFrameUpdateObjectsP7RwFrame");
void RwFrameOrthoNormalize(void* frame)
    asm("_Z21RwFrameOrthoNormalizeP7RwFrame");
void TransformVectors(CVector* out, int32 count, const CMatrix& matrix,
                      const CVector* in)
    asm("_Z16TransformVectorsP5RwV3diRK7CMatrixPKS_");
void RwV3dTransformPoints(CVector* out, const CVector* in, int32 count,
                          const void* matrix)
    asm("_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag");

// RsGlobal (0xC9B320, size 0x50): only the screen size fields
// are touched here (+0x08/+0x0C, TERAMATI GetCutsceneBarHeight).
struct RsGlobalType {
    char m_pad0[8];
    int32 maximumWidth;  // 0x08
    int32 maximumHeight; // 0x0C
    char m_pad1[0x50 - 0x10];
};
extern RsGlobalType RsGlobal asm("RsGlobal");
// Scene (0xC9B370, size 0x10): RwCamera* at +0x00 (INFERENSI
// from CopyCameraMatrixToRWCam use).
struct SceneType {
    void* world;       // 0x00 (INFERENSI)
    RwCamera* camera;  // 0x08 (TERAMATI SetNearClipBasedOnPedCollision)
};
extern SceneType Scene asm("Scene");

// --- Camera collision variable sets (Camera.cpp globals) ---
// SCamColVars (DWARF Camera.h:1181, size 0x18); field names
// BELUM TERBUKTI, accessed by index.
struct SCamColVars {
    float m_f[6];
};
VALIDATE_SIZE(SCamColVars, 0x18);
extern SCamColVars gCamColVars[28] asm("gCamColVars"); // 0x885994
extern SCamColVars* gpCamColVars asm("gpCamColVars");  // 0xBBBA20
extern uint8 gCurCamColVars asm("gCurCamColVars");     // 0x8858BC
extern float gCurDistForCam asm("gCurDistForCam");     // 0x885520

// --- Misc globals (addresses TERAMATI, nm) ---
extern bool bDidWeProcessAnyCinemaCam asm("bDidWeProcessAnyCinemaCam");
extern int8 gbCineyCamMessageDisplayed asm("gbCineyCamMessageDisplayed");
extern int8 gCinematicModeSwitchDir asm("gCinematicModeSwitchDir");
extern CPad* currentPad asm("currentPad"); // 0xBBA8C8
extern int32 PostLoadingTimer asm("PostLoadingTimer");
extern float CurrentTextureShiftV asm("CurrentTextureShiftV");
extern uint8 gHandShaker[] asm("gHandShaker"); // 0xBBA4F8, size 0x3C0
void CHandShaker_Process(void* shaker, float a)
    asm("_ZN11CHandShaker7ProcessEf");
extern CVector DWCineyCamLastPos asm("DWCineyCamLastPos");
extern CVector DWCineyCamLastFwd asm("DWCineyCamLastFwd");
extern CVector DWCineyCamLastUp asm("DWCineyCamLastUp");
extern CVector DWCineyCamLastRight asm("DWCineyCamLastRight");
extern float DWCineyCamLastFov asm("DWCineyCamLastFov");
extern float DWCineyCamLastNearClip asm("DWCineyCamLastNearClip");
extern float gLastRadiusUsedInCollisionPreventionOfCamera
    asm("gLastRadiusUsedInCollisionPreventionOfCamera");
extern float gRadiusScalarForLengthToVehicle
    asm("gRadiusScalarForLengthToVehicle");
extern float fRangePlayerRadius asm("fRangePlayerRadius");
extern float fCloseNearClipLimit asm("fCloseNearClipLimit");
extern float fAvoidTweakFOV asm("fAvoidTweakFOV");
extern float fAvoidProbTimerDamp asm("fAvoidProbTimerDamp");
extern bool bAvoidTest1 asm("bAvoidTest1");
extern float gLastCamDist asm("gLastCamDist");
extern float gPedClipDist asm("gPedClipDist");
extern int32 gDWCineyCamEndTime asm("gDWCineyCamEndTime");
extern int32 gLastFrameProcessedDWCineyCam
    asm("gLastFrameProcessedDWCineyCam");
extern bool gbExitCam asm("gbExitCam");
extern float gMovieCamMinDist asm("gMovieCamMinDist");
extern float gMovieCamMaxDist asm("gMovieCamMaxDist");

// Obbe cinema camera mode sequences (.data, values read from
// the locked build; element type INFERENSI int32 mode ids).
extern int32 SequenceOfCarCams[] asm("SequenceOfCarCams");     // 0x30
extern int32 SequenceOfHeliCams[] asm("SequenceOfHeliCams");   // 0x20
extern int32 SequenceOfBoatCams[] asm("SequenceOfBoatCams");   // 0x10
extern int32 SequenceOfTrainCams[] asm("SequenceOfTrainCams"); // 0x1C
extern int32 SequenceOfPlaneCams[] asm("SequenceOfPlaneCams"); // 0x1C
extern const char* CINCAM asm("CINCAM");

// HID / touch (mobile input layer).
int32 CHID_GetInputType() asm("_ZN4CHID12GetInputTypeEv");
bool CHID_Implements(int32 mapping) asm("_ZN4CHID10ImplementsE10HIDMapping");
bool CHID_IsReleased(int32 mapping) asm("_ZN4CHID10IsReleasedE10HIDMapping");
float CHID_GetMappingWeight(int32 mapping)
    asm("_ZN4CHID16GetMappingWeightE10HIDMapping");
extern int32 CHID_currentInstanceIndex asm("_ZN4CHID20currentInstanceIndexE");
extern bool CHID_bAllowKeyboardInstance
    asm("_ZN4CHID22bAllowKeyboardInstanceE");
bool CTouchInterface_IsPinchZooming(int32 widget, void* delta, int32 a)
    asm("_ZN15CTouchInterface14IsPinchZoomingENS_9WidgetIDsEP9CVector2Di");

// Text / HUD help messages.
extern char TheText[] asm("TheText"); // 0xCA0888, size 0xAB0
uint16* CText_Get(void* text, const char* key) asm("_ZN5CText3GetEPKc");
void CHud_SetHelpMessage(const char* text, uint16* a, bool b, bool c,
                         bool d, uint32 e)
    asm("_ZN4CHud14SetHelpMessageEPKcPtbbbj");

// File loading for path splines.
char* CFileLoader_LoadLine(uint64 file) asm("_ZN11CFileLoader8LoadLineEy");

void ResetMadeInvisibleObjects() asm("_Z25ResetMadeInvisibleObjectsv");
extern CMatrix StoreMatrixForMirror asm("StoreMatrixForMirror");
CMatrix InvertMatrix(const CMatrix& matrix) asm("_Z6InvertRK7CMatrix");
void CPlaceable_SetMatrix(void* placeable, const CMatrix& matrix)
    asm("_ZN10CPlaceable9SetMatrixERK7CMatrix");
// Mobile render queue (mirror command 0x29); raw layout TERAMATI,
// thread/atomics semantics BELUM TERBUKTI.
extern void* renderQueue asm("renderQueue");
extern uint8 AEAudioHardware[] asm("AEAudioHardware");
// File-static in the original Camera.cpp (LOCAL OBJECT 4 B
// .bss, DWARF decl lines 376/377/272); asm labels keep the
// _ZL mangling with global binding (Cam.cpp pattern) so the
// two-sided adapter can reach rev__ZL... .
float AvoidTheWallsFraction
    asm("_ZL21AvoidTheWallsFraction"); // 0xBBB8EC
float DrunkRotation asm("_ZL13DrunkRotation"); // 0xBBB950
void CCam_KeepTrackOfTheSpeed(void* cam, const CVector& source,
                              const CVector& target, const CVector& up,
                              const float& alpha, const float& beta,
                              const float& fov)
    asm("_ZN4CCam19KeepTrackOfTheSpeedERK7CVectorS2_S2_RKfS4_S4_");
extern void* CPools_ms_pVehiclePool asm("_ZN6CPools15ms_pVehiclePoolE");
extern float fHeliMinHeightAboveWater asm("fHeliMinHeightAboveWater");
extern float fSeaplaneMinHeightAboveWater
    asm("fSeaplaneMinHeightAboveWater");
void* CTaskManager_GetSimplestActiveTask(const void* manager)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
int16 CPad_CinemaCamera(void* pad) asm("_ZN4CPad12CinemaCameraEv");
bool CCam_Process_DW_HeliChaseCam(void* cam, bool)
    asm("_ZN4CCam23Process_DW_HeliChaseCamEb");
bool CCam_Process_DW_CamManCam(void* cam, bool)
    asm("_ZN4CCam20Process_DW_CamManCamEb");
bool CCam_Process_DW_BirdyCam(void* cam, bool)
    asm("_ZN4CCam19Process_DW_BirdyCamEb");
bool CCam_Process_DW_PlaneSpotterCam(void* cam, bool)
    asm("_ZN4CCam26Process_DW_PlaneSpotterCamEb");
bool CCam_Process_DW_PlaneCam1(void* cam, bool)
    asm("_ZN4CCam20Process_DW_PlaneCam1Eb");
bool CCam_Process_DW_PlaneCam2(void* cam, bool)
    asm("_ZN4CCam20Process_DW_PlaneCam2Eb");
bool CCam_Process_DW_PlaneCam3(void* cam, bool)
    asm("_ZN4CCam20Process_DW_PlaneCam3Eb");
bool CEntity_GetIsOnScreen(void* entity)
    asm("_ZN7CEntity13GetIsOnScreenEv");
extern uint8 gMobileMenu[] asm("gMobileMenu");
extern bool gPlayerPedVisible asm("gPlayerPedVisible");
void CCam_Get_TwoPlayer_AimVector(void* cam, CVector& out)
    asm("_ZN4CCam23Get_TwoPlayer_AimVectorER7CVector");
float AvoidTheWallsFractionSpeed
    asm("_ZL26AvoidTheWallsFractionSpeed"); // 0xBBB8F0
extern CColPoint gaTempSphereColPoints[] asm("gaTempSphereColPoints");
bool CPedIntelligence_GetUsingParachuteBool(const void* intel)
    asm("_ZNK16CPedIntelligence17GetUsingParachuteEv");
void* CPedIntelligence_GetTaskSwim(const void* intel)
    asm("_ZNK16CPedIntelligence11GetTaskSwimEv");
void* CPedIntelligence_GetTaskJetPack(const void* intel)
    asm("_ZNK16CPedIntelligence14GetTaskJetPackEv");
void CPedModelInfo_AnimatePedColModelSkinnedWorld(void* modelInfo,
                                                  void* clump)
    asm("_ZN13CPedModelInfo30AnimatePedColModelSkinnedWorldEP7RpClump");
void* CEntity_GetColModel(void* entity) asm("_ZN7CEntity11GetColModelEv");
void CPlaceable_AllocateMatrix(void* placeable)
    asm("_ZN10CPlaceable14AllocateMatrixEv");
void CSimpleTransform_UpdateMatrix(const void* transform, void* matrix)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
extern void* CModelInfo_ms_modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
void OS_MutexObtain(void* mutex) asm("_Z14OS_MutexObtainPv");
void OS_MutexRelease(void* mutex) asm("_Z15OS_MutexReleasePv");
void RenderQueue_Process(void* queue) asm("_ZN11RenderQueue7ProcessEv");
void RenderQueue_Flush(void* queue) asm("_ZN11RenderQueue5FlushEv");
// CRGBA (size 4) + CSprite2d::DrawRect, external.
struct CRGBA {
    uint8 r, g, b, a;
    CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
        asm("_ZN5CRGBAC1Ehhhh");
};
void CSprite2d_DrawRect(const CRect& rect, const CRGBA& colour)
    asm("_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBA");
void CMBlur_MotionBlurOpen(RwCamera* camera)
    asm("_ZN6CMBlur14MotionBlurOpenEP8RwCamera");
extern float ZOOM_ONE_DISTANCE[5] asm("ZOOM_ONE_DISTANCE");
extern float ZOOM_TWO_DISTANCE[5] asm("ZOOM_TWO_DISTANCE");
extern float ZOOM_THREE_DISTANCE[5] asm("ZOOM_THREE_DISTANCE");

// Vector helpers (inlined in the original; CVector has no
// operators in this repo yet).
inline CVector operator+(const CVector& a, const CVector& b) {
    return CVector(a.x + b.x, a.y + b.y, a.z + b.z);
}
inline CVector operator-(const CVector& a, const CVector& b) {
    return CVector(a.x - b.x, a.y - b.y, a.z - b.z);
}
inline CVector operator*(const CVector& a, float s) {
    return CVector(a.x * s, a.y * s, a.z * s);
}
inline CVector& operator+=(CVector& a, const CVector& b) {
    a.x += b.x; a.y += b.y; a.z += b.z; return a;
}
inline CVector& operator-=(CVector& a, const CVector& b) {
    a.x -= b.x; a.y -= b.y; a.z -= b.z; return a;
}
inline float DotProduct(const CVector& a, const CVector& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
inline float MagnitudeSqr(const CVector& a) {
    return DotProduct(a, a);
}
inline float Magnitude(const CVector& a) {
    return std::sqrt(MagnitudeSqr(a));
}
inline CVector& MatrixPos(CMatrix& m) {
    return *reinterpret_cast<CVector*>(&m.tx);
}
inline const CVector& MatrixPos(const CMatrix& m) {
    return *reinterpret_cast<const CVector*>(&m.tx);
}
inline CVector& MatrixAxisX(CMatrix& m) {
    return *reinterpret_cast<CVector*>(&m.xx);
}
inline CVector& MatrixAxisY(CMatrix& m) {
    return *reinterpret_cast<CVector*>(&m.xy);
}
inline CVector& MatrixAxisZ(CMatrix& m) {
    return *reinterpret_cast<CVector*>(&m.xz);
}
inline const CVector& MatrixAxisY(const CMatrix& m) {
    return *reinterpret_cast<const CVector*>(&m.xy);
}
// --- Construction / destruction ---

// 0x4B49E8. Quirk: m_pMat is pointed at the camera's own
// m_cameraMatrix member, and most scalar members are left
// uninitialised (Init() fills them). The zeroed CVector/CMatrix
// members in this port come from those classes' default ctors;
// the original only zeroed the matrices' m_pRwMat/m_owner pair
// and m_arrPathArray (TERAMATI).
CCamera::CCamera() {
    for (CCam& cam : Cams) {
        cam.Init();
    }
    for (CCamPathSplines& spline : m_arrPathArray) {
        spline.m_arr_PathData = nullptr;
    }
    for (CVehicleCamTweak& tweak : m_VehicleTweaks) {
        tweak.m_ModelId = -1;
        tweak.m_LenMod = 1.0f;
        tweak.m_TargetZMod = 1.0f;
        tweak.m_PitchMod = 0.0f;
    }
    m_duckZMod = 0.0f;
    m_duckZMod_Aim = 0.0f;
    m_vectorTrackStartTime = -1.0f;
    m_vectorTrackEndTime = -1.0f;
    m_FOVLerpStartTime = -1.0f;
    m_FOVLerpEndTime = -1.0f;
    m_FOVLerpStart = 0.0f;
    m_FOVLerpEnd = 0.0f;
    m_CurShakeCam = 1;
    m_bMusicFadedOut = false;
    m_pMat = &m_cameraMatrix;
    m_shakeStartTime = -1.0f;
    m_shakeEndTime = -1.0f;
    m_bVectorTrackSmoothEnds = true;
    m_bFOVLerpSmoothEnds = true;
    m_bVectorMoveSmoothEnds = true;
    m_vectorMoveStartTime = -1.0f;
    m_vectorMoveEndTime = -1.0f;
    m_bVectorTrackScript = false;
    m_bFOVScript = false;
    m_bVectorMoveScript = false;
    m_bPersistFOV = false;
    m_bPersistCamPos = false;
    m_bPersistCamLookAt = false;
    m_sphereMapRadius = 0.0f;
}

// 0x4B4B78 (D1/D2; D0 deleting is compiler-generated).
// Matrices are destroyed in reverse declaration order by the
// implicit member dtors; m_pMat is nulled first so the
// CPlaceable dtor does not free m_cameraMatrix into the pool.
CCamera::~CCamera() { m_pMat = nullptr; }

// 0x4B4B34
void CCamera::InitialiseScriptableComponents() {
    m_vectorTrackStartTime = -1.0f;
    m_vectorTrackEndTime = -1.0f;
    m_shakeStartTime = -1.0f;
    m_shakeEndTime = -1.0f;
    m_FOVLerpStartTime = -1.0f;
    m_FOVLerpEndTime = -1.0f;
    m_FOVLerpStart = 0.0f;
    m_FOVLerpEnd = 0.0f;
    m_bVectorTrackSmoothEnds = true;
    m_bFOVLerpSmoothEnds = true;
    m_bVectorMoveSmoothEnds = true;
    m_vectorMoveStartTime = -1.0f;
    m_vectorMoveEndTime = -1.0f;
    m_bVectorTrackScript = false;
    m_bFOVScript = false;
    m_bVectorMoveScript = false;
    m_bPersistFOV = false;
    m_bPersistCamPos = false;
    m_bPersistCamLookAt = false;
}

// 0x4B9E5C, empty in the original.
void CCamera::InitialiseCameraForDebugMode() {}

// --- Trivial accessors / setters ---

uint8 CCamera::GetFading() { return m_bFading; } // 0x4B2BCC

// 0x4B2BD4. Quirk: returns 2 when not fading at all.
int32 CCamera::GetFadingDirection() {
    if (!m_bFading) {
        return 2;
    }
    return m_iFadingDirection == FADE_IN ? 1 : 0;
}

// 0x4B9D58: 0 = not faded, 1 = fully faded (255), 2 = in between.
int32 CCamera::GetScreenFadeStatus() { // 0x4B9D58
    // TERAMATI disasm + r12 camera fail (orig=2 rev=1 at
    // fade=255, 3 fails = 255/128/-1): fully faded (255)
    // is 2, mid-fade is 1, no fade (0) is 0.
    if (m_fFloatingFade == 0.0f) {
        return 0;
    }
    return m_fFloatingFade == 255.0f ? 2 : 1;
}

uint8 CCamera::Get_Just_Switched_Status() { // 0x4B9D50
    return m_bJust_Switched;
}

CVector* CCamera::GetGameCamPosition() { // 0x4B9D7C
    return &m_vecGameCamPos;
}

float CCamera::GetPositionAlongSpline() { // 0x4B9E54
    return m_fPositionAlongSpline;
}

// 0x4C0D08: hard-coded true in this build (TERAMATI).
int8 CCamera::ShouldPedControlsBeRelative() { return 1; }

float CCamera::FindCamFOV() { // 0x4B9AC4
    return Cams[ActiveCam].FOV;
}

// 0x4BD414. Quirk: the squared radius is stored; IsSphereVisible
// compares squared distances against it.
void CCamera::SetToSphereMap(float radius) {
    m_sphereMapRadius = radius * radius;
}

void CCamera::SetNearClipScript(float nearClip) { // 0x4BA948
    m_fNearClipScript = nearClip;
    m_bUseNearClipScript = true;
}

void CCamera::SetMotionBlurAlpha(int32 alpha) { // 0x4B9940
    m_imotionBlurAddAlpha = alpha;
}

// 0x4B2F40. Register order TERAMATI: blue/green/red land in
// m_BlurBlue/Green/Red, the 4th argument in m_motionBlur and
// the 5th in m_BlurType.
void CCamera::SetMotionBlur(int32 red, int32 green, int32 blue,
                            int32 alpha, int32 type) {
    m_BlurBlue = blue;
    m_BlurGreen = green;
    m_BlurRed = red;
    m_BlurType = type;
    m_motionBlur = alpha;
}

// 0x4BF08C
void CCamera::RenderMotionBlur() {
    if (m_BlurType) {
        CMBlur_MotionBlurRender(m_pRwCamera,
                                static_cast<uint32>(m_BlurRed),
                                static_cast<uint32>(m_BlurGreen),
                                static_cast<uint32>(m_BlurBlue),
                                m_motionBlur,
                                static_cast<uint32>(m_BlurType),
                                m_imotionBlurAddAlpha);
    }
}

void CCamera::Enable1rstPersonCamCntrlsScript() { // 0x4B9978
    m_bEnable1rstPersonCamCntrlsScript = true;
}

void CCamera::Enable1rstPersonWeaponsCamera() { // 0x4B9984
    m_bAllow1rstPersonWeaponsCamera = true;
}

// 0x4BF34C: single halfword store 0x0100 at +0x42, i.e.
// m_bWantsToSwitchWidescreenOff = false, m_WideScreenOn = true.
void CCamera::SetWideScreenOn() {
    m_bWantsToSwitchWidescreenOff = false;
    m_WideScreenOn = true;
}

// 0x4B80E4. Quirk: copies m_WideScreenOn into the "wants off"
// flag instead of setting it true; ProcessWideScreenOn only
// acts when the flag is set, so calling this while widescreen
// is already off does nothing.
void CCamera::SetWideScreenOff() {
    m_bWantsToSwitchWidescreenOff = m_WideScreenOn;
}

// 0x4BC820
void CCamera::ProcessWideScreenOn() {
    if (m_bWantsToSwitchWidescreenOff) {
        m_bWantsToSwitchWidescreenOff = false;
        m_WideScreenOn = false;
        m_ScreenReductionPercentage = 0.0f;
        m_fFOV_Wide_Screen = 0.0f;
        m_fWideScreenReductionAmount = 0.0f;
    } else {
        m_ScreenReductionPercentage = 30.0f;
        m_fFOV_Wide_Screen = Cams[ActiveCam].FOV * 0.3f;
        m_fWideScreenReductionAmount = 1.0f;
    }
}

// 0x4B9948: max(0, (height - 0.5625 * width) * 0.5)
float CCamera::GetCutsceneBarHeight() {
    float bar = (static_cast<float>(RsGlobal.maximumHeight) -
                 0.5625f * static_cast<float>(RsGlobal.maximumWidth)) *
                0.5f;
    return bar > 0.0f ? bar : 0.0f;
}

void CCamera::SetCamCutSceneOffSet(const CVector& offset) { // 0x4BF0B0
    m_vecCutSceneOffset = offset;
}

void CCamera::UpdateAimingCoors(const CVector& coors) { // 0x4BF7EC
    m_cvecAimingTargetCoors = coors;
}

void CCamera::AllowShootingWith2PlayersInCar(bool allow) { // 0x4BF468
    m_bAllowShootingWith2PlayersInCar = allow;
}

// 0x4BF2F0: percentages are stored as fractions (divided by 100).
void CCamera::SetParametersForScriptInterpolation(float percentStopMoving,
                                                  float percentCatchUp,
                                                  uint32 time) {
    m_fScriptTimeForInterPolation = time;
    m_bScriptParametersSetForInterPol = true;
    m_fScriptPercentageInterToStopMoving = percentStopMoving / 100.0f;
    m_fScriptPercentageInterToCatchUp = percentCatchUp / 100.0f;
}

// 0x4BF7C8
void CCamera::TakeControlWithSpline(int16 switchType) {
    m_bLookingAtPlayer = false;
    m_bLookingAtVector = false;
    m_bcutsceneFinished = false;
    m_iTypeOfSwitch = switchType;
    m_iModeToGoTo = MODE_FLYBY;
    m_bStartInterScript = true;
}

void CCamera::ProcessObbeCinemaCameraPed() {} // 0x4BF088, empty

// 0x4B8CFC
void CCamera::DontProcessObbeCinemaCamera() {
    bDidWeProcessAnyCinemaCam = false;
}

// 0x4B94A8
void CCamera::StartTransitionWhenNotFinishedInter(int16 mode) {
    m_vecDoingSpecialInterPolation = true;
    StartTransition(mode);
}

// --- Fade ---

// 0x4B9990
void CCamera::Fade(float duration, int16 direction) {
    m_iFadingDirection = direction;
    m_fTimeToFadeOut = duration;
    m_bFading = true;
    uint32 now = CTimer::m_snTimeInMilliseconds;
    m_uiFadeTimeStarted = now;
    if (direction != FADE_IN && m_bIgnoreFadingStuffForMusic) {
        return;
    }
    m_bMusicFading = true;
    m_iMusicFadingDirection = direction;
    float musicTime = Clamp(duration * 0.3f, 0.3f, duration);
    float wait = 0.0f;
    if (direction == FADE_OUT) {
        wait = duration - musicTime;
        musicTime = Clamp(musicTime - 0.1f, 0.0f, musicTime);
    }
    m_fTimeToFadeMusic = musicTime;
    m_fTimeToWaitToFadeMusic = wait;
    m_uiFadeTimeStartedMusic = now;
}

// 0x4BF224. Quirk: (2,2,2) is the splash-screen sentinel.
void CCamera::SetFadeColour(uint8 red, uint8 green, uint8 blue) {
    m_FadeTargetIsSplashScreen = (red == 2 && green == 2 && blue == 2);
    CDraw_FadeRed = red;
    CDraw_FadeGreen = green;
    CDraw_FadeBlue = blue;
}

// --- Cutscene spline helpers ---

namespace {
// The flyby cam is the active cam or the other of the first
// two (TERAMATI pattern in FinishCutscene et al.).
CCam* FlyByCam(CCamera& camera) {
    if (camera.Cams[camera.ActiveCam].Mode == MODE_FLYBY) {
        return &camera.Cams[camera.ActiveCam];
    }
    CCam& other = camera.Cams[(~camera.ActiveCam) & 1];
    return other.Mode == MODE_FLYBY ? &other : nullptr;
}
} // namespace

// 0x4B9A14
void CCamera::FinishCutscene() {
    if (CCam* cam = FlyByCam(*this)) {
        cam->m_fTimeElapsedFloat =
            static_cast<float>(cam->m_uiFinishTime);
    }
    m_fPositionAlongSpline = 1.0f;
    m_bcutsceneFinished = true;
}

// 0x4B9A6C
void CCamera::SetPercentAlongCutScene(float percent) {
    if (CCam* cam = FlyByCam(*this)) {
        cam->m_fTimeElapsedFloat =
            percent / 100.0f * static_cast<float>(cam->m_uiFinishTime);
    }
}

// 0x4B9D08
uint32 CCamera::GetCutSceneFinishTime() {
    CCam* cam = FlyByCam(*this);
    return cam ? cam->m_uiFinishTime : 0;
}

// --- Weapon mode ---

// 0x4BF27C
void CCamera::SetNewPlayerWeaponMode(int16 mode, int16 minZoom,
                                     int16 maxZoom) {
    PlayerWeaponMode.Mode = mode;
    PlayerWeaponMode.MaxZoom = maxZoom;
    PlayerWeaponMode.MinZoom = minZoom;
    PlayerWeaponMode.Duration = 0.0f;
}

// 0x4B81DC. Quirk: FindPlayerPed(-1) is called up to three
// times instead of caching the result.
void CCamera::ClearPlayerWeaponMode() {
    PlayerWeaponMode.Mode = MODE_NONE;
    PlayerWeaponMode.Duration = 0.0f;
    PlayerWeaponMode.MinZoom = -1;
    PlayerWeaponMode.MaxZoom = 1;
    if (FindPlayerPed(-1) &&
        Field<int32>(FindPlayerPed(-1), 0x54C) == 12) {
        CPed_SetPedState(FindPlayerPed(-1), 1);
    }
}

// 0x4B811C: bitmask over modes 7..65 (TERAMATI); set bits are
// MODE_SNIPER, MODE_ROCKETLAUNCHER, MODE_M16_1STPERSON,
// MODE_HELICANNON_1STPERSON, MODE_CAMERA,
// MODE_ROCKETLAUNCHER_HS and MODE_AIMWEAPON_ATTACHED.
bool CCamera::Using1stPersonWeaponMode() {
    uint32 mode = static_cast<uint16>(PlayerWeaponMode.Mode) - 7;
    if (mode > 0x3A) {
        return false;
    }
    const uint64 mask = 0x040010C008000003ULL;
    return (mask >> mode) & 1;
}

// --- Cooperative mode ---

// 0x4BF434 / 0x4BF450. Quirk: both store 2 into
// CGameLogic::n2PlayerPedInFocus.
void CCamera::StartCooperativeCamMode() {
    m_bCooperativeCamMode = true;
    CGameLogic_n2PlayerPedInFocus = 2;
}

void CCamera::StopCooperativeCamMode() {
    m_bCooperativeCamMode = false;
    CGameLogic_n2PlayerPedInFocus = 2;
}

// --- Zoom script values ---

// 0x4BF358: table {0.25, 1.5, 2.9} at 0x74F3E4 (TERAMATI).
// The script flag is set even for an out-of-range zoom.
void CCamera::SetZoomValueFollowPedScript(int16 zoom) {
    static const float kZoom[3] = {0.25f, 1.5f, 2.9f};
    if (static_cast<uint16>(zoom) <= 2) {
        m_fPedZoomValueScript = kZoom[zoom];
    }
    m_bUseScriptZoomValuePed = true;
}

// --- Shake / scripted motion setters ---

// 0x4B96E0. Only the first argument (strength) and the target
// position are used; the decay is -0.001/ms (TERAMATI).
void CCamera::CamShake(float strength, float x, float y, float z) {
    const CVector& source = Cams[ActiveCam].Source;
    float dx = source.x - x;
    float dy = source.y - y;
    float dz = source.z - z;
    float dist = std::sqrt(std::sqrt(dx * dx + dy * dy) *
                               std::sqrt(dx * dx + dy * dy) +
                           dz * dz);
    if (dist > 100.0f) {
        dist = 100.0f;
    }
    float scale = static_cast<float>(1.0 + dist * -0.01);
    uint32 now = CTimer::m_snTimeInMilliseconds;
    float force = m_fCamShakeForce +
                  static_cast<float>(now - m_uiCamShakeStart) * -0.001f;
    force *= scale;
    force = Clamp(force, 0.0f, 2.0f);
    float wanted = scale * 0.35f * strength;
    if (wanted > force) {
        m_fCamShakeForce = wanted;
        m_uiCamShakeStart = now;
    }
}

// 0x4BF9D4: arguments 2..5 are ignored in this build.
void CCamera::AddShake(float duration, float, float, float, float) {
    m_DegreeHandShake = 1.0f;
    m_CurShakeCam = 1;
    float now = static_cast<float>(CTimer::m_snTimeInMilliseconds);
    m_shakeStartTime = now;
    m_shakeEndTime = now + duration;
}

// 0x4BFA04
void CCamera::AddShakeSimple(float duration, int32 type, float speed) {
    m_DegreeHandShake = speed;
    m_CurShakeCam = type;
    float now = static_cast<float>(CTimer::m_snTimeInMilliseconds);
    m_shakeStartTime = now;
    m_shakeEndTime = now + duration;
}

// 0x4BFA2C
void CCamera::LerpFOV(float from, float to, float time, bool smoothEnds) {
    m_FOVLerpStart = from;
    m_FOVLerpEnd = to;
    float now = static_cast<float>(CTimer::m_snTimeInMilliseconds);
    m_FOVLerpStartTime = now;
    m_FOVLerpEndTime = now + time;
    m_bFOVLerpSmoothEnds = smoothEnds;
}

// 0x4BF93C: first pointer is the destination, second the
// origin (TERAMATI store order).
void CCamera::VectorMoveLinear(CVector* to, CVector* from, float time,
                               bool smoothEnds) {
    float now = static_cast<float>(CTimer::m_snTimeInMilliseconds);
    m_vectorMoveStartTime = now;
    m_vectorMoveEndTime = now + time;
    m_vectorMoveFrom = *from;
    m_vectorMoveTo = *to;
    m_bVectorMoveSmoothEnds = smoothEnds;
}

// 0x4BF988: same argument order quirk as VectorMoveLinear.
void CCamera::VectorTrackLinear(CVector* to, CVector* from, float time,
                                bool smoothEnds) {
    float now = static_cast<float>(CTimer::m_snTimeInMilliseconds);
    m_vectorTrackStartTime = now;
    m_vectorTrackEndTime = now + time;
    m_vectorTrackFrom = *from;
    m_vectorTrackTo = *to;
    m_bVectorTrackSmoothEnds = smoothEnds;
}

// 0x4BC874: percent argument is the current time in ms as a
// float (TERAMATI tail call).
void CCamera::ProcessShake() {
    float now = static_cast<float>(CTimer::m_snTimeInMilliseconds);
    if (m_shakeEndTime >= now) {
        ProcessShake(now);
    }
}

// --- Directly-behind / special cases ---

// 0x49FCB8
bool CCamera::GetCamDirectlyBehind() {
    if (FindPlayerPed(-1)) {
        CVehicle* vehicle = FindPlayerVehicle(-1, false);
        if (vehicle) {
            int32 type = Field<int32>(vehicle, 0x738);
            if (static_cast<uint32>(type - 3) < 2) {
                return true;
            }
            CPad* pad = currentPad ? currentPad : CPad::GetPad(0);
            if (pad->IsFlyingRCVehicle()) {
                return true;
            }
        }
    }
    return m_bCamDirectlyBehind;
}

namespace {
void AddExtraEntityToIgnore(CCamera& camera, CEntity* entity) {
    camera.m_pExtrasEntitysToIgnore[camera.m_numExtrasEntitysToIgnore++] =
        entity;
}
} // namespace

// 0x4B08DC
void CCamera::CameraGenericModeSpecialCases(CPed* ped) {
    m_numExtrasEntitysToIgnore = 0;
    if (!ped) {
        return;
    }
    void* task = CPedIntelligence_GetTaskHold(
        Field<void*>(ped, 0x538), false);
    if (task && Field<CEntity*>(task, 0x10)) {
        AddExtraEntityToIgnore(*this, Field<CEntity*>(task, 0x10));
    }
}

// 0x4B092C
void CCamera::CameraVehicleModeSpecialCases(CVehicle* vehicle) {
    CVector velocity = Field<CVector>(vehicle, 0x68);
    float speedSqr = velocity.x * velocity.x + velocity.y * velocity.y +
                     velocity.z * velocity.z;
    CCollision_bCamCollideWithVehicles = 1;
    CCollision_relVelCamCollisionVehiclesSqr =
        speedSqr > 0.04f ? 1.0f : 0.01f;
    uint8 collide = speedSqr <= 0.04f ? 1 : 0;
    CCollision_bCamCollideWithPeds = collide;
    CCollision_bCamCollideWithObjects = collide;
    if (Field<CEntity*>(vehicle, 0x640)) {
        AddExtraEntityToIgnore(*this, Field<CEntity*>(vehicle, 0x640));
    }
}

// 0x4B1394
void CCamera::CameraPedModeSpecialCases(CPed*) {
    CCollision_bCamCollideWithVehicles = 1;
    CCollision_bCamCollideWithObjects = 1;
    CCollision_bCamCollideWithPeds = 1;
}

// 0x4B1794
void CCamera::CameraPedAimModeSpecialCases(CPed* ped) {
    CCollision_bCamCollideWithVehicles = 1;
    CCollision_bCamCollideWithObjects = 1;
    CCollision_bCamCollideWithPeds = 1;
    if ((Field<uint8>(ped, 0x585) & 1) &&
        Field<CEntity*>(ped, 0x708)) {
        AddExtraEntityToIgnore(*this, Field<CEntity*>(ped, 0x708));
    }
}

// --- Collision variable sets (static in the original) ---

namespace {
void SetCamColVars(int32 index) {
    if (gCurCamColVars == index) {
        return;
    }
    gCurCamColVars = static_cast<uint8>(index);
    gCurDistForCam = 1.0f;
    gpCamColVars = &gCamColVars[index];
}
} // namespace

// 0x4BF818
void CCamera::SetCamCollisionVarDataSet(int32 set) { SetCamColVars(set); }

// 0x4B2BF4: mode 0 -> zoom+3, mode 1 -> zoom+6, else nothing.
void CCamera::SetColVarsPed(int32 mode, int32 zoom) {
    if (mode == 0) {
        SetCamColVars(zoom + 3);
    } else if (mode == 1) {
        SetCamColVars(zoom + 6);
    }
}

// 0x4B2E68: switch table TERAMATI (mode: base index).
void CCamera::SetColVarsVehicle(int32 mode, int32 zoom) {
    static const int32 kBase[7] = {9, 12, 15, 18, 9, 21, 24};
    if (static_cast<uint32>(mode) > 6) {
        return;
    }
    SetCamColVars(zoom + kBase[mode]);
}

// 0x4B2E3C: table {0,1,2,4,3} for types 1..5 (TERAMATI).
bool CCamera::GetArrPosForVehicleType(int32 type, int32& pos) {
    static const int32 kPos[5] = {0, 1, 2, 4, 3};
    if (static_cast<uint32>(type - 1) > 4) {
        return false;
    }
    pos = kPos[type - 1];
    return true;
}

// 0x4B2C68. Quirk: the current tweak values are reset on every
// call, but the table itself is only initialised once; entry 0
// is model 501 with pitch 0.18f (0x3E374AFD), the rest are
// model -1 (TERAMATI).
void CCamera::InitCameraVehicleTweaks() {
    m_VehicleTweakLenMod = 1.0f;
    m_VehicleTweakTargetZMod = 1.0f;
    m_VehicleTweakPitchMod = 0.0f;
    m_VehicleTweakLastModelId = -1;
    if (m_bInitedVehicleCamTweaks) {
        return;
    }
    for (CVehicleCamTweak& tweak : m_VehicleTweaks) {
        tweak.m_ModelId = -1;
        tweak.m_LenMod = 1.0f;
        tweak.m_TargetZMod = 1.0f;
        tweak.m_PitchMod = 0.0f;
    }
    m_VehicleTweaks[0].m_ModelId = 501;
    uint32 pitchBits = 0x3E374AFD;
    std::memcpy(&m_VehicleTweaks[0].m_PitchMod, &pitchBits, 4);
    m_bInitedVehicleCamTweaks = true;
}
// --- Targeting / look direction ---

namespace {
bool PedIsTargeting(const void* ped) {
    void* intel = Field<void*>(ped, 0x540);
    if (Field<uint8>(intel, 0x48) & 0x8) {
        return true;
    }
    return Field<void*>(ped, 0x8E0) != nullptr;
}
} // namespace

// 0x4B8154
bool CCamera::IsTargetingActive() {
    if (FindPlayerPed(-1) && PedIsTargeting(FindPlayerPed(-1))) {
        return true;
    }
    return Using1stPersonWeaponMode();
}

// 0x4BF290
bool CCamera::IsTargetingActive(CPlayerPed* player) {
    if (player && PedIsTargeting(player)) {
        return true;
    }
    return Using1stPersonWeaponMode();
}

// 0x4B9DC0: DirectionWasLooking only in modes {4,16,18,22},
// 3 (forward) otherwise. TERAMATI decode: sub mode,#4 then
// lsl/bfxil is a rotate-right-1 of low16(mode-4); the mask
// 0x2c1 bits {0,6,7,9} map back to modes 4/16/18/22
// (MODE_FOLLOWPED/MODE_1STPERSON/MODE_CAM_ON_A_STRING/
// MODE_BEHINDBOAT). r6 look_direction first fail mode 7
// orig 3 rev 0 confirms MODE_SNIPER is NOT in the set.
int32 CCamera::GetLookDirection() {
    const CCam& cam = Cams[ActiveCam];
    return (cam.Mode == MODE_FOLLOWPED ||
            cam.Mode == MODE_1STPERSON ||
            cam.Mode == MODE_CAM_ON_A_STRING ||
            cam.Mode == MODE_BEHINDBOAT)
               ? cam.DirectionWasLooking
               : 3;
}

// 0x4B9D84
bool CCamera::GetLookingLRBFirstPerson() {
    const CCam& cam = Cams[ActiveCam];
    return cam.Mode == MODE_1STPERSON && cam.DirectionWasLooking != 3;
}

// 0x4B9E18
bool CCamera::GetLookingForwardFirstPerson() {
    const CCam& cam = Cams[ActiveCam];
    return cam.Mode == MODE_1STPERSON && cam.DirectionWasLooking == 3;
}

// 0x4BF8F4
bool CCamera::ConsiderPedAsDucking(CPed* ped) {
    void* task =
        CPedIntelligence_GetTaskDuck(Field<void*>(ped, 0x538), true);
    if (!task) {
        return false;
    }
    if (!(Field<uint8>(ped, 0x587) & 0x4)) {
        return false;
    }
    return Field<uint8>(task, 0x29) == 0;
}

// 0x4BF8B0
bool CCamera::IsExtraEntityToIgnore(CEntity* entity) {
    for (int32 i = 0; i < m_numExtrasEntitysToIgnore; ++i) {
        if (m_pExtrasEntitysToIgnore[i] == entity) {
            return true;
        }
    }
    return false;
}

// 0x4BF860
void CCamera::SetNearClipBasedOnPedCollision(float distSqr) {
    float t = std::sqrt(distSqr) / gPedClipDist * 0.25f;
    float base = gpCamColVars->m_f[4];
    float nearClip = base + t * (0.3f - base);
    if (nearClip < base) {
        nearClip = base;
    }
    RwCameraSetNearClipPlane(Scene.camera, nearClip);
}

// 0x4C01DC
float CCamera::GetRoughDistanceToGround() {
    float ground = CalculateGroundHeight(0);
    return Cams[ActiveCam].Source.z - ground;
}
// --- Directly behind / in front ---

namespace {
// Ped heading from its matrix xy/yy column; no null check on
// m_pMat in the original (TERAMATI).
float PedOrient(CPed* ped) {
    const CMatrix* matrix = Field<const CMatrix*>(ped, 0x18);
    return CGeneral::GetATanOfXY(matrix->xy, matrix->yy);
}
} // namespace

// 0x4B822C. Quirk: sets TheCamera's flag, not this->, then
// stores the orientation into this.
void CCamera::SetCameraDirectlyBehindForFollowPed_CamOnAString() {
    TheCamera.m_bCamDirectlyBehind = true;
    if (CPed* ped = FindPlayerPed(-1)) {
        m_PedOrientForBehindOrInFront = PedOrient(ped);
    }
}

// 0x4BF0C4
void CCamera::SetCameraDirectlyInFrontForFollowPed_CamOnAString() {
    m_bCamDirectlyInFront = true;
    if (CPed* ped = FindPlayerPed(-1)) {
        m_PedOrientForBehindOrInFront = PedOrient(ped);
    }
}

// 0x4BF384
void CCamera::SetZoomValueCamStringScript(int16 zoom) {
    CEntity* target = Cams[0].CamTargetEntity;
    if (target->m_info.nType == 2) { // vehicle
        int32 appearance =
            CVehicle_GetVehicleAppearance(
                reinterpret_cast<const CVehicle*>(target)) -
            1;
        int32 arrPos = 0;
        if (static_cast<uint32>(appearance) <= 4) {
            static const int32 kArrPos[5] = {0, 1, 2, 4, 3};
            arrPos = kArrPos[appearance];
        }
        if (static_cast<uint16>(zoom) <= 2) {
            const float* table[3] = {ZOOM_ONE_DISTANCE, ZOOM_TWO_DISTANCE,
                                     ZOOM_THREE_DISTANCE};
            m_fCarZoomValueScript = table[zoom][arrPos];
        }
        m_bUseScriptZoomValueCar = true;
    } else {
        SetZoomValueFollowPedScript(zoom);
    }
}

// 0x4BF59C
void CCamera::TakeControlNoEntity(const CVector& pos, int16 switchType,
                                  int32 who) {
    if (who == 2 && WhoIsInControlOfTheCamera == 1) {
        return;
    }
    WhoIsInControlOfTheCamera = who;
    m_iModeToGoTo = MODE_FIXED;
    m_bLookingAtPlayer = false;
    m_bLookingAtVector = true;
    m_vecFixedModeVector = pos;
    m_iTypeOfSwitch = switchType;
    m_bStartInterScript = true;
}

// 0x4BF318
void CCamera::SetRwCamera(RwCamera* camera) {
    m_pRwCamera = camera;
    m_viewMatrix.Attach(
        reinterpret_cast<RwMatrixTag*>(
            reinterpret_cast<char*>(camera) + 0x40),
        false);
    CMBlur_MotionBlurOpen(m_pRwCamera);
}

// 0x4B80F0
void CCamera::SetCamPositionForFixedMode(const CVector& source,
                                         const CVector& upOffset) {
    m_vecFixedModeSource = source;
    m_vecFixedModeUpOffSet = upOffset;
    m_bGarageFixedCamPositionSet = false;
}
// --- Ducking / aim pitch / vehicle tweaks ---

// 0x4B1520
void CCamera::ResetDuckingSystem(CPed* ped) {
    m_duckZMod = 0.0f;
    m_duckZMod_Aim = 0.0f;
    if (ped && ConsiderPedAsDucking(ped)) {
        CVector velocity = Field<CVector>(ped, 0x68);
        float speedSqr = velocity.x * velocity.x +
                         velocity.y * velocity.y +
                         velocity.z * velocity.z;
        // Table {-0.7, -0.2} at 0x74F418 (TERAMATI).
        m_duckZMod = speedSqr > 1e-6f ? -0.2f : -0.7f;
        m_duckZMod_Aim = -0.35f;
    }
}

// 0x4B1678 (static)
void CCamera::SetColVarsAimWeapon(int32 weapon) {
    if (static_cast<uint32>(weapon) <= 3) {
        SetCamColVars(weapon);
    }
}

// 0x4B17E4
float CCamera::Find3rdPersonQuickAimPitch() {
    const CCam& cam = Cams[ActiveCam];
    float fovRad = cam.FOV * 0.5f * 3.1415927f / 180.0f;
    float pitch = std::atan(std::tan(fovRad) *
                            (1.0f - 2.0f * m_f3rdPersonCHairMultY) /
                            CDraw_ms_fAspectRatio);
    return -(cam.Alpha + pitch);
}

// 0x4B2CF8 (InitCameraVehicleTweaks inlined in the original)
void CCamera::ApplyVehicleCameraTweaks(CVehicle* vehicle) {
    int32 modelIndex = Field<int16>(vehicle, 0x32);
    if (m_VehicleTweakLastModelId == modelIndex) {
        return;
    }
    InitCameraVehicleTweaks();
    for (const CVehicleCamTweak& tweak : m_VehicleTweaks) {
        if (tweak.m_ModelId >= 0 && tweak.m_ModelId == modelIndex) {
            m_VehicleTweakLastModelId = tweak.m_ModelId;
            m_VehicleTweakLenMod = tweak.m_LenMod;
            m_VehicleTweakTargetZMod = tweak.m_TargetZMod;
            m_VehicleTweakPitchMod = tweak.m_PitchMod;
            return;
        }
    }
}
// --- Restore / screen rect / widescreen borders ---

namespace {
void SetTargetEntity(CCamera& camera, CEntity* entity) {
    if (camera.pTargetEntity) {
        camera.pTargetEntity->CleanUpOldReference(
            &camera.pTargetEntity);
    }
    camera.pTargetEntity = entity;
    entity->RegisterReference(&camera.pTargetEntity);
}
} // namespace

// 0x4B7F40
void CCamera::Restore() {
    m_bUseNearClipScript = false;
    m_fPositionAlongSpline = 0.0f;
    m_bStartingSpline = 0;
    m_bScriptParametersSetForInterPol = false;
    m_bLookingAtPlayer = true;
    m_bLookingAtVector = false;
    m_iTypeOfSwitch = TRANS_INTERPOLATION;
    m_iModeObbeCamIsInForCar = 30;
    WhoIsInControlOfTheCamera = 0;
    CVehicle* vehicle = FindPlayerVehicle(-1, false);
    if (!vehicle) {
        m_iModeToGoTo = MODE_FOLLOWPED;
        SetTargetEntity(
            *this,
            reinterpret_cast<CEntity*>(
                CWorld::Players[CWorld::PlayerInFocus].pPed));
    } else {
        m_iModeToGoTo = MODE_CAM_ON_A_STRING;
        SetTargetEntity(*this,
                        reinterpret_cast<CEntity*>(
                            FindPlayerVehicle(-1, false)));
    }
    CPed* ped = CWorld::Players[CWorld::PlayerInFocus].pPed;
    int32 pedState = Field<int32>(ped, 0x54C);
    if (pedState == 59 || pedState == 57 || pedState == 53) {
        m_iModeToGoTo = MODE_CAM_ON_A_STRING;
    }
    if (Field<int32>(ped, 0x54C) == 61) {
        m_iModeToGoTo = MODE_FOLLOWPED;
        SetTargetEntity(*this, reinterpret_cast<CEntity*>(ped));
    }
    if (pAttachedEntity) {
        pAttachedEntity->CleanUpOldReference(&pAttachedEntity);
        pAttachedEntity = nullptr;
    }
    m_bEnable1rstPersonCamCntrlsScript = false;
    m_bAllow1rstPersonWeaponsCamera = false;
    m_bUseScriptZoomValuePed = false;
    m_bUseScriptZoomValueCar = false;
    m_bStartInterScript = true;
    m_bCameraJustRestored = true;
    m_fAvoidTheGeometryProbsTimer = 0.0f;
}

// 0x4B97A0
void CCamera::GetScreenRect(CRect& rect) {
    rect.left = 0.0f;
    rect.right = static_cast<float>(RsGlobal.maximumWidth);
    if (!m_WideScreenOn) {
        rect.top = 0.0f;
        rect.bottom = static_cast<float>(RsGlobal.maximumHeight);
        return;
    }
    float height = static_cast<float>(RsGlobal.maximumHeight);
    float half = static_cast<float>(RsGlobal.maximumHeight / 2);
    float reduction = m_ScreenReductionPercentage / 100.0f;
    rect.top = height / 448.0f * -22.0f + half * reduction;
    rect.bottom = height - half * reduction + height / 448.0f * -14.0f;
}

// 0x4B9850. Quirk: (m_BlurType | 2) == 2, i.e. BlurType 0 or 2,
// resets the motion-blur alpha to 0x50.
void CCamera::DrawBordersForWideScreen() {
    if ((m_BlurType | 2) == 2) {
        m_imotionBlurAddAlpha = 0x50;
    }
    RwRenderStateSet(1, nullptr);
    float width = static_cast<float>(RsGlobal.maximumWidth);
    float height = static_cast<float>(RsGlobal.maximumHeight);
    float bar = (height - width * 0.5625f) * 0.5f;
    if (bar > 0.0f) {
        CRGBA black(0, 0, 0, 255);
        CRect top(0.0f, bar, width, 0.0f);
        CSprite2d_DrawRect(top, black);
        // batch61: urutan orig (0,height-bar,width,height)
        // (log A/B batch60 wave55 draw_borders).
        CRect bottom(0.0f, height - bar, width, height);
        CSprite2d_DrawRect(bottom, black);
    }
}

// 0x4B94B4
void CCamera::RestoreWithJumpCut() {
    m_iTypeOfSwitch = TRANS_JUMP_CUT;
    m_bLookingAtVector = false;
    WhoIsInControlOfTheCamera = 0;
    m_fPositionAlongSpline = 0.0f;
    m_bStartingSpline = 0;
    m_bUseNearClipScript = false;
    m_bScriptParametersSetForInterPol = false;
    m_bEnable1rstPersonCamCntrlsScript = false;
    m_bRestoreByJumpCut = true;
    m_bLookingAtPlayer = true;
    m_iModeObbeCamIsInForCar = 30;
    m_bCameraJustRestored = true;
    m_bAllow1rstPersonWeaponsCamera = false;
    if (FindPlayerVehicle(-1, false)) {
        m_iModeToGoTo = MODE_CAM_ON_A_STRING;
        SetTargetEntity(*this,
                        reinterpret_cast<CEntity*>(
                            FindPlayerVehicle(-1, false)));
    } else {
        m_iModeToGoTo = MODE_FOLLOWPED;
        SetTargetEntity(
            *this,
            reinterpret_cast<CEntity*>(
                CWorld::Players[CWorld::PlayerInFocus].pPed));
    }
    CPed* ped = CWorld::Players[CWorld::PlayerInFocus].pPed;
    int32 pedState = Field<int32>(ped, 0x54C);
    if (pedState == 59 || pedState == 57 || pedState == 53) {
        m_iModeToGoTo = MODE_CAM_ON_A_STRING;
    }
    if (Field<int32>(ped, 0x54C) == 61) {
        m_iModeToGoTo = MODE_FOLLOWPED;
        SetTargetEntity(*this, reinterpret_cast<CEntity*>(ped));
    }
    CPed* player1 = CWorld::Players[0].pPed;
    CPed* player2 = CWorld::Players[1].pPed;
    if (m_bCooperativeCamMode && player1 && player2) {
        if (pTargetEntity) {
            pTargetEntity->CleanUpOldReference(&pTargetEntity);
        }
        void* vehicle1 = Field<void*>(player1, 0x708);
        void* vehicle2 = Field<void*>(player2, 0x708);
        CEntity* target = reinterpret_cast<CEntity*>(player1);
        if (!(Field<uint8>(player1, 0x585) & 0x1) ||
            !(Field<uint8>(player2, 0x585) & 0x1) || !vehicle1 ||
            !vehicle2) {
            m_iModeToGoTo = m_ModeForTwoPlayersNotBothInCar;
        } else if (vehicle1 == vehicle2) {
            m_iModeToGoTo =
                m_bAllowShootingWith2PlayersInCar
                    ? m_ModeForTwoPlayersSameCarShootingAllowed
                    : m_ModeForTwoPlayersSameCarShootingNotAllowed;
            target = static_cast<CEntity*>(vehicle1);
        } else {
            m_iModeToGoTo = m_ModeForTwoPlayersSeparateCars;
            target = static_cast<CEntity*>(vehicle1);
        }
        pTargetEntity = target;
        pTargetEntity->RegisterReference(&pTargetEntity);
    }
    m_bUseScriptZoomValuePed = false;
    m_bUseScriptZoomValueCar = false;
}
// --- ForAPed / cutscene memory / mirrored matrix ---

namespace {
// Quirk: pTargetEntity/CamTargetEntity are set on TheCamera,
// flags/orientation on this.
void SetCamTargetToPed(CPed* ped) {
    TheCamera.pTargetEntity = reinterpret_cast<CEntity*>(ped);
    CEntity*& slot =
        TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity;
    if (slot) {
        slot->CleanUpOldReference(&slot);
    }
    slot = reinterpret_cast<CEntity*>(ped);
    slot->RegisterReference(&slot);
}
} // namespace

// 0x4BF104
void CCamera::SetCameraDirectlyBehindForFollowPed_ForAPed_CamOnAString(
    CPed* ped) {
    if (ped) {
        m_bLookingAtPlayer = false;
        m_bCamDirectlyBehind = true;
        SetCamTargetToPed(ped);
        m_PedOrientForBehindOrInFront = PedOrient(ped);
    }
}

// 0x4BF194
void CCamera::SetCameraDirectlyInFrontForFollowPed_ForAPed_CamOnAString(
    CPed* ped) {
    if (ped) {
        m_bLookingAtPlayer = false;
        SetCamTargetToPed(ped);
        m_bCamDirectlyInFront = true;
        m_PedOrientForBehindOrInFront = PedOrient(ped);
    }
}

// 0x54DDA0
void CCamera::DeleteCutSceneCamDataMemory() {
    for (CCamPathSplines& spline : m_arrPathArray) {
        if (spline.m_arr_PathData) {
            delete[] spline.m_arr_PathData;
            spline.m_arr_PathData = nullptr;
        }
    }
}

// 0x4BCF28: reflect a matrix across the plane (normal, d).
void CCamera::CalculateMirroredMatrix(CVector normal, float d,
                                      CMatrix* in, CMatrix* out) {
    float dist = 2.0f * (DotProduct(MatrixPos(*in), normal) - d);
    MatrixPos(*out) = MatrixPos(*in) - normal * dist;
    CVector y = MatrixAxisY(*in);
    y -= normal * (2.0f * DotProduct(y, normal));
    MatrixAxisY(*out) = y;
    CVector z = MatrixAxisZ(*in);
    z -= normal * (2.0f * DotProduct(z, normal));
    MatrixAxisZ(*out) = z;
    MatrixAxisX(*out) = CrossProduct(z, y);
}
// --- Mirror ---

namespace {
void UpdateHeading(CCamera& camera) {
    float x = camera.m_cameraMatrix.xy;
    float y = camera.m_cameraMatrix.yy;
    if (x == 0.0f && y == 0.0f) {
        camera.m_cameraMatrix.xy = 0.0001f; // 0x38D1B717
        x = 0.0001f;
    }
    float len = std::sqrt(x * x + y * y);
    camera.CamFrontXNorm = x;
    camera.CamFrontYNorm = y;
    if (len == 0.0f) {
        camera.CamFrontXNorm = 1.0f;
    } else {
        camera.CamFrontXNorm = x / len;
        camera.CamFrontYNorm = y / len;
    }
}

void PushMirrorCommand(int32 arg) {
    void* queue = renderQueue;
    Field<int32>(queue, 0x428) = 0x29;
    int32*& cursor = Field<int32*>(queue, 0x420);
    *cursor++ = 0x29;
    *cursor++ = arg;
    if (Field<uint8>(queue, 0x3E9)) {
        OS_MutexObtain(Field<void*>(queue, 0x3F0));
    }
    // Original: atomic add of (cursor - base) into base counter.
    int64 base = Field<int64>(queue, 0x418);
    Field<int64>(queue, 0x418) =
        base + (reinterpret_cast<int64>(cursor) - base);
    if (Field<uint8>(queue, 0x3E9)) {
        OS_MutexRelease(Field<void*>(queue, 0x3F0));
    }
    if (!Field<uint8>(queue, 0x3E8)) {
        RenderQueue_Process(queue);
    }
    if (Field<uint64>(queue, 0x400) <
        static_cast<uint64>(Field<int64>(queue, 0x418)) + 0x400) {
        RenderQueue_Flush(queue);
    }
}
} // namespace

// 0x4BCFD4
void CCamera::SetCameraUpForMirror() {
    StoreMatrixForMirror = m_cameraMatrix;
    m_cameraMatrix = m_matMirror;
    CopyCameraMatrixToRWCam(true);
    m_matInverse = InvertMatrix(m_cameraMatrix);
    CalculateFrustumPlanes(true);
    UpdateHeading(*this);
    PushMirrorCommand(1);
}

// 0x4BD168
void CCamera::RestoreCameraAfterMirror() {
    CPlaceable_SetMatrix(this, StoreMatrixForMirror);
    CopyCameraMatrixToRWCam(true);
    m_matInverse = InvertMatrix(m_cameraMatrix);
    CalculateFrustumPlanes(false);
    UpdateHeading(*this);
    PushMirrorCommand(0);
}

// 0x4BD2E4
void CCamera::DealWithMirrorBeforeConstructRenderList(bool active,
                                                      CVector normal,
                                                      float d,
                                                      CMatrix* matrix) {
    m_bMirrorActive = active;
    if (active) {
        if (!matrix) {
            CalculateMirroredMatrix(normal, d, &m_cameraMatrix,
                                    &m_matMirror);
        } else {
            m_matMirror = *matrix;
        }
        m_matMirrorInverse = InvertMatrix(m_matMirror);
    }
}

// 0x4BD420
// noinline (batch66): Set/RestoreCameraAfterMirror in
// the original call this and CopyCameraMatrixToRWCam
// out-of-line; the rev compiler inlines both into the
// mirror functions (same TU, IPA), so the wave55
// entry-hooks never fire on the rev side and the
// inlined Copy dereferences the fabricated RwCamera
// frame (batch65 wave55 diag rev mirror crash sig11,
// diag sync + diag orig pass). Behaviour unchanged.
__attribute__((noinline)) void
CCamera::CalculateFrustumPlanes(bool mirror) {
    // Constant is 0x3C8EF921 (0.0174527783f, i.e. 6.283/360),
    // not pi/180 -- TERAMATI .rodata @0x74EE28; the pi/180
    // value shifted cos(halfFov) by 0x53 ULP (r8 camera).
    float halfFov = CDraw_ms_fFOV * 0.0174527783f * 0.5f;
    float cosHalf = std::cos(halfFov);
    float sinHalf = std::sin(halfFov);
    m_vecFrustumNormals[FRUSTUM_LEFT] = {cosHalf, -sinHalf, 0.0f};
    m_vecFrustumNormals[FRUSTUM_RIGHT] = {-cosHalf, -sinHalf, 0.0f};
    float aspect = static_cast<float>(RsGlobal.maximumHeight) /
                   static_cast<float>(RsGlobal.maximumWidth);
    m_vecFrustumNormals[FRUSTUM_BOTTOM] = {0.0f, -(sinHalf * aspect),
                                           -(cosHalf * aspect)};
    m_vecFrustumNormals[FRUSTUM_TOP] = {0.0f, -(sinHalf * aspect),
                                        cosHalf * aspect};
    CVector* worldNormals = mirror ? m_vecFrustumWorldNormals_Mirror
                                   : m_vecFrustumWorldNormals;
    float* offsets =
        mirror ? m_fFrustumPlaneOffsets_Mirror : m_fFrustumPlaneOffsets;
    TransformVectors(worldNormals, 4, m_cameraMatrix,
                     m_vecFrustumNormals);
    CVector pos = PlaceablePos(*this);
    for (int32 i = 0; i < 4; ++i) {
        offsets[i] = DotProduct(worldNormals[i], pos);
    }
}
// --- Visibility ---

namespace {
bool SphereInFrustum(const CCamera& camera, CVector centre, float radius,
                     const CMatrix& inverse) {
    CVector point = centre;
    RwV3dTransformPoints(&point, &point, 1,
                         reinterpret_cast<const RwMatrixTag*>(&inverse));
    if (point.y + radius < CDraw_ms_fNearClipZ ||
        CDraw_ms_fFarClipZ < point.y - radius) {
        return false;
    }
    const CVector* normals = camera.m_vecFrustumNormals;
    if (radius < point.y * normals[0].y + normals[0].x * point.x ||
        radius < point.y * normals[1].y + normals[1].x * point.x ||
        radius < point.z * normals[2].z + normals[2].y * point.y) {
        return false;
    }
    return point.z * normals[3].z + normals[3].y * point.y <= radius;
}
} // namespace

// 0x3C0430
bool CCamera::IsSphereVisible(const CVector& centre, float radius) {
    if (m_sphereMapRadius != 0.0f) {
        CVector delta = centre - PlaceablePos(*this);
        return MagnitudeSqr(delta) <
               m_sphereMapRadius + radius * radius;
    }
    if (SphereInFrustum(*this, centre, radius, m_matInverse)) {
        return true;
    }
    if (m_bMirrorActive) {
        return SphereInFrustum(*this, centre, radius,
                               m_matMirrorInverse);
    }
    return false;
}
// --- Fade processing ---

// 0x4BC5C0
void CCamera::ProcessFade() {
    if (!m_bFading) {
        return;
    }
    float fade = m_fFloatingFade;
    if (m_iFadingDirection == FADE_OUT) {
        if (255.0f <= m_fFloatingFade) {
            m_bFading = false;
        }
        if (m_fTimeToFadeOut == 0.0f) {
            m_fFloatingFade = 255.0f;
            fade = 255.0f;
        } else {
            fade = m_fFloatingFade +
                   (CTimer::ms_fTimeStep / 50.0f * 255.0f) /
                       m_fTimeToFadeOut;
            m_fFloatingFade = fade;
            if (fade >= 255.0f) {
                m_fFloatingFade = 255.0f;
                fade = 255.0f;
            }
        }
    } else if (m_iFadingDirection == FADE_IN) {
        if (m_fTimeToFadeOut == 0.0f) {
            m_bFading = false;
            m_fFloatingFade = 0.0f;
            fade = 0.0f;
        } else {
            fade = m_fFloatingFade +
                   (CTimer::ms_fTimeStep / -50.0f * 255.0f) /
                       m_fTimeToFadeOut;
            m_fFloatingFade = fade;
            if (fade <= 0.0f) {
                m_bFading = false;
                m_fFloatingFade = 0.0f;
                fade = 0.0f;
            }
        }
    }
    CDraw_FadeValue = static_cast<uint8>(static_cast<int32>(fade));
}

// 0x4BC6C0
void CCamera::ProcessMusicFade() {
    if (!m_bMusicFading) {
        return;
    }
    if (m_fTimeToWaitToFadeMusic > 0.0f) {
        m_fTimeToWaitToFadeMusic += CTimer::ms_fTimeStep / -50.0f;
    } else if (m_iMusicFadingDirection == FADE_IN) {
        if (m_fTimeToFadeMusic <= 0.0f) {
            m_bMusicFading = false;
            m_bMusicFadedOut = false;
            m_fFloatingFadeMusic = 1.0f;
        } else {
            float volume = m_fFloatingFadeMusic +
                           (CTimer::ms_fTimeStep / 50.0f) /
                               m_fTimeToFadeMusic;
            m_fFloatingFadeMusic = volume;
            if (volume >= 1.0f) {
                m_bMusicFading = false;
                m_bMusicFadedOut = false;
                m_fFloatingFadeMusic = 1.0f;
            }
        }
    } else if (m_iFadingDirection == FADE_OUT) {
        float volume = m_fFloatingFadeMusic;
        if (volume <= 0.0f) {
            volume = 0.0f;
            m_fFloatingFadeMusic = 0.0f;
            m_bMusicFading = false;
            m_bMusicFadedOut = true;
        }
        if (m_fTimeToFadeMusic <= 0.0f) {
            m_fFloatingFadeMusic = 0.0f;
        } else {
            volume += (CTimer::ms_fTimeStep / -50.0f) /
                      m_fTimeToFadeMusic;
            m_fFloatingFadeMusic = volume;
            if (volume > 0.0f) {
                goto apply;
            }
            m_fFloatingFadeMusic = 0.0f;
        }
    }
apply:
    if (!CAudioEngine_IsLoadingTuneActive(AudioEngine)) {
        CAudioEngine_SetMusicFaderScalingFactor(
            AudioEngine, m_fFloatingFadeMusic);
        Field<float>(AEAudioHardware, 0x1FC) = m_fFloatingFadeMusic;
    }
}
// --- Scripted commands (vector move/track, FOV lerp) ---

namespace {
float SmoothFactor(float t, bool smooth) {
    if (!smooth) {
        return t;
    }
    // TERAMATI: original constant is 270, not 90 (0x73EB40 in
    // ProcessVectorMoveLinear/Track/FOVLerp): factor(0)=0,
    // factor(1)=1. 90 inverted the lerp direction.
    return std::sin((270.0f - 180.0f * t) * 3.1415927f / 180.0f) *
               0.5f +
           0.5f;
}

CVector LerpVector(const CVector& from, const CVector& to, float t,
                   bool smooth) {
    float factor = SmoothFactor(t, smooth);
    return from + (to - from) * factor;
}
} // namespace

// 0x4BFD34
void CCamera::ProcessVectorMoveLinear(float t) {
    m_bVectorMoveScript = true;
    m_VectorMoveScript =
        LerpVector(m_vectorMoveFrom, m_vectorMoveTo, t,
                   m_bVectorMoveSmoothEnds);
}

// 0x4BFC2C
void CCamera::ProcessVectorMoveLinear() {
    float now = static_cast<float>(CTimer::m_snTimeInMilliseconds);
    if (now <= m_vectorMoveEndTime) {
        float t = (now - m_vectorMoveStartTime) /
                  (m_vectorMoveEndTime - m_vectorMoveStartTime);
        ProcessVectorMoveLinear(t);
    } else if (m_bPersistCamPos) {
        m_bVectorMoveScript = true;
    }
}

// 0x4BFB64
void CCamera::ProcessVectorTrackLinear(float t) {
    m_bVectorTrackScript = true;
    m_VectorTrackScript =
        LerpVector(m_vectorTrackFrom, m_vectorTrackTo, t,
                   m_bVectorTrackSmoothEnds);
}

// 0x4BFA5C
void CCamera::ProcessVectorTrackLinear() {
    float now = static_cast<float>(CTimer::m_snTimeInMilliseconds);
    if (now <= m_vectorTrackEndTime) {
        float t = (now - m_vectorTrackStartTime) /
                  (m_vectorTrackEndTime - m_vectorTrackStartTime);
        ProcessVectorTrackLinear(t);
    } else if (m_bPersistCamLookAt) {
        m_bVectorTrackScript = true;
    }
}

// 0x4C0164
void CCamera::ProcessFOVLerp(float t) {
    m_bFOVScript = true;
    float factor = SmoothFactor(t, m_bFOVLerpSmoothEnds);
    m_MyFOV =
        m_FOVLerpStart + (m_FOVLerpEnd - m_FOVLerpStart) * factor;
}

// 0x4C00AC
void CCamera::ProcessFOVLerp() {
    float now = static_cast<float>(CTimer::m_snTimeInMilliseconds);
    if (now <= m_FOVLerpEndTime) {
        float t = (now - m_FOVLerpStartTime) /
                  (m_FOVLerpEndTime - m_FOVLerpStartTime);
        ProcessFOVLerp(t);
    } else if (m_bPersistFOV) {
        m_bFOVScript = true;
    }
}

// 0x4BC360 (three blocks inlined in the original)
void CCamera::ProcessScriptedCommands() {
    ProcessVectorMoveLinear();
    ProcessVectorTrackLinear();
    ProcessFOVLerp();
}
// --- Shake processing ---

namespace {
// One-time CHandShaker preset table (6 shakers, stride 0xA0),
// raw field writes TERAMATI from 0x4BFDFC.
void InitShakeCams() {
    static bool done = false;
    if (done) {
        return;
    }
    done = true;
    struct Write {
        uint32 offset;
        uint32 value;
    };
    static const Write kWrites[] = {
        {0x130, 0x3E99999A}, {0x134, 0x3F800000}, {0x138, 0x0000000F},
        {0x13C, 0x3A83126F}, {0x14C, 0x3CA3D70A}, {0x150, 0x3CA3D70A},
        {0x154, 0x3D23D70A}, {0x158, 0x3951B717}, {0x0BC, 0x3951B717},
        {0x0C0, 0x38D1B717}, {0x0D0, 0x3FA66666}, {0x0D4, 0x3FA66666},
        {0x0D8, 0x3FB33333}, {0x0B4, 0x3C23D70A}, {0x0B8, 0x3951B717},
        {0x0AC, 0x3CA3D70A}, {0x0B0, 0x3CA3D70A}, {0x15C, 0x3951B717},
        {0x160, 0x38D1B717}, {0x170, 0x3FA66666}, {0x174, 0x3FA66666},
        {0x178, 0x3FB33333}, {0x1D0, 0x3E99999A}, {0x1D4, 0x3F800000},
        {0x1D8, 0x00000014}, {0x1DC, 0x3A83126F}, {0x1F4, 0x3C23D70A},
        {0x1F8, 0x3951B717}, {0x1EC, 0x3CA3D70A}, {0x1F0, 0x3CA3D70A},
        {0x1FC, 0x3951B717}, {0x200, 0x38D1B717}, {0x210, 0x3FA66666},
        {0x214, 0x3FA66666}, {0x218, 0x3FB33333}, {0x278, 0x0000000A},
        {0x27C, 0x3A03126F}, {0x270, 0x3E99999A}, {0x274, 0x3F800000},
        {0x294, 0x3C23D70A}, {0x298, 0x3951B717}, {0x28C, 0x3CA3D70A},
        {0x290, 0x3CA3D70A}, {0x29C, 0x3951B717}, {0x2A0, 0x38D1B717},
        {0x2B0, 0x3FA66666}, {0x2B4, 0x3FA66666}, {0x2B8, 0x3FB33333},
        {0x318, 0x00000014}, {0x31C, 0x3B03126F}, {0x310, 0x3E99999A},
        {0x314, 0x3F800000}, {0x334, 0x3C23D70A}, {0x338, 0x3951B717},
        {0x32C, 0x3CA3D70A}, {0x330, 0x3CA3D70A}, {0x33C, 0x3951B717},
        {0x340, 0x38D1B717}, {0x350, 0x3FA66666}, {0x354, 0x3FA66666},
        {0x358, 0x3FB33333}, {0x3B0, 0x3E99999A}, {0x3B4, 0x3F800000},
        {0x3B8, 0x00000002}, {0x3BC, 0x3B449BA6},
    };
    for (const Write& write : kWrites) {
        Field<uint32>(gHandShaker, write.offset) = write.value;
    }
}
} // namespace

// 0x4BFDFC. The float argument is unused (TERAMATI).
void CCamera::ProcessShake(float /*time*/) {
    InitShakeCams();
    uint8* shaker = gHandShaker + m_CurShakeCam * 0xA0;
    CHandShaker_Process(shaker, m_DegreeHandShake);
    CCam& cam = Cams[ActiveCam];
    float angle = Field<float>(shaker, 0x08) * m_DegreeHandShake;
    cam.Front = Multiply3x3(cam.Front,
                            Field<CMatrix>(shaker, 0x40));
    cam.Front.Normalise();
    cam.Up = CVector(std::sin(angle), 0.0f, std::cos(angle));
    for (int32 i = 0; i < 2; ++i) {
        CVector right = CrossProduct(cam.Front, cam.Up);
        right.Normalise();
        cam.Up = CrossProduct(right, cam.Front);
        if (cam.Front.x == 0.0f && cam.Front.y == 0.0f) {
            cam.Front.x = 0.0001f;
            cam.Front.y = 0.0001f;
        }
    }
}
// --- Derived values / sound distances ---

// 0x4BC93C
void CCamera::CalculateDerivedValues(bool mirror, bool heading) {
    m_matInverse = InvertMatrix(m_cameraMatrix);
    CalculateFrustumPlanes(mirror);
    float x = m_cameraMatrix.xy;
    float y = m_cameraMatrix.yy;
    if (x == 0.0f && y == 0.0f) {
        m_cameraMatrix.xy = 0.0001f;
        x = 0.0001f;
    } else if (heading) {
        Orientation = std::atan2(x, y);
    }
    float len = std::sqrt(x * x + y * y);
    CamFrontXNorm = x;
    CamFrontYNorm = y;
    if (len == 0.0f) {
        CamFrontXNorm = 1.0f;
    } else {
        CamFrontXNorm = x / len;
        CamFrontYNorm = y / len;
    }
}

// 0x4BCDC8
void CCamera::UpdateSoundDistances() {
    float dist = 5.0f;
    uint32 mode = static_cast<uint16>(Cams[ActiveCam].Mode);
    if (mode < 53 &&
        ((0x186F8400010180ULL >> mode) & 1) &&
        pTargetEntity->m_info.nType == 3) {
        dist = 0.5f;
    }
    CVector soundPos = PlaceablePos(*this) + MatrixAxisY(m_cameraMatrix) * dist;
    uint32 frame = CTimer::m_FrameCounter;
    float soundDist;
    if (frame % 12 == 0) {
        soundDist = 20.0f;
        SoundDistUpAsReadOld = SoundDistUpAsRead;
        CColPoint colPoint;
        CEntity* entity = nullptr;
        if (CWorld::ProcessVerticalLine(soundPos, soundPos.z + 20.0f,
                                        colPoint, entity, true, false,
                                        false, false, true, false,
                                        nullptr)) {
            soundDist = colPoint.m_vecPosition.z - soundPos.z;
        }
        SoundDistUpAsRead = soundDist;
    } else {
        soundDist = SoundDistUpAsRead;
    }
    float t = static_cast<float>(frame % 12 + 1) / 6.0f;
    SoundDistUp =
        SoundDistUpAsReadOld - SoundDistUpAsReadOld * t + soundDist * t;
}
// --- RW camera matrix ---

// 0x4BCA24
// noinline: see CalculateFrustumPlanes above (batch66).
__attribute__((noinline)) void
CCamera::CopyCameraMatrixToRWCam(bool mirror) {
    void* frame = Field<void*>(m_pRwCamera, 0x08);
    uint8* rwMatrix = static_cast<uint8*>(frame) + 0x20;
    if (!mirror) {
        m_cameraMatrixOld.UpdateMatrix(
            reinterpret_cast<RwMatrixTag*>(rwMatrix));
    }
    Field<CVector>(rwMatrix, 0x30) = MatrixPos(m_cameraMatrix);
    Field<CVector>(rwMatrix, 0x20) = MatrixAxisY(m_cameraMatrix);
    Field<CVector>(rwMatrix, 0x10) = MatrixAxisZ(m_cameraMatrix);
    Field<CVector>(rwMatrix, 0x00) = MatrixAxisX(m_cameraMatrix);
    // Snap tiny changes back to the last frame's values.
    static CVector lastTrans(-99999.0f, -99999.0f, -99999.0f);
    static CVector lastAt(-99999.0f, -99999.0f, -99999.0f);
    static CVector lastUp(-99999.0f, -99999.0f, -99999.0f);
    static CVector lastRight(-99999.0f, -99999.0f, -99999.0f);
    CVector& trans = Field<CVector>(rwMatrix, 0x30);
    CVector& at = Field<CVector>(rwMatrix, 0x20);
    CVector& up = Field<CVector>(rwMatrix, 0x10);
    CVector& right = Field<CVector>(rwMatrix, 0x00);
    if (MagnitudeSqr(lastTrans - trans) < 1e-10f) {
        trans = lastTrans;
    }
    if (MagnitudeSqr(lastAt - at) < 1e-10f) {
        at = lastAt;
    }
    if (MagnitudeSqr(lastUp - up) < 1e-10f) {
        up = lastUp;
    }
    if (MagnitudeSqr(lastRight - right) < 1e-10f) {
        right = lastRight;
    }
    lastTrans = trans;
    lastAt = at;
    lastUp = up;
    lastRight = right;
    RwMatrixUpdate(reinterpret_cast<RwMatrixTag*>(rwMatrix));
    RwFrameUpdateObjects(frame);
    RwFrameOrthoNormalize(frame);
    if (m_bResetOldMatrix && !mirror) {
        m_cameraMatrixOld.UpdateMatrix(
            reinterpret_cast<RwMatrixTag*>(rwMatrix));
        m_bResetOldMatrix = false;
    }
}
// --- Ground height ---

// 0x4BA958
float CCamera::CalculateGroundHeight(uint32 type) {
    static CVector lastPos(0.0f, 0.0f, 0.0f);
    static float groundHeight = 0.0f;
    static float groundHeightBase = 0.0f;
    static float groundHeightTop = 0.0f;
    CVector pos = PlaceablePos(*this);
    bool cached = std::fabs(lastPos.x - pos.x) <= 20.0f &&
                  std::fabs(lastPos.y - pos.y) <= 20.0f &&
                  std::fabs(lastPos.z - pos.z) <= 20.0f;
    if (!cached) {
        CVector start(pos.x, pos.y, 1000.0f);
        CColPoint colPoint;
        CEntity* entity = nullptr;
        if (CWorld::ProcessVerticalLine(start, -1000.0f, colPoint,
                                        entity, true, false, false,
                                        false, true, false, nullptr)) {
            groundHeight = colPoint.m_vecPosition.z;
            void* modelInfo =
                CModelInfo_ms_modelInfoPtrs[entity->m_nModelIndex];
            // CColModel bounding box (min xyz, max xyz).
            const float* box =
                Field<const float*>(modelInfo, 0x30);
            float entityZ = EntityPos(entity).z;
            groundHeightTop = entityZ + box[5];
            float base = colPoint.m_vecPosition.z;
            if (box[3] - box[0] <= 120.0f &&
                box[4] - box[1] <= 120.0f) {
                base = box[2] + entityZ;
            }
            groundHeightBase = base < 0.0f ? 0.0f : base;
        }
        lastPos = PlaceablePos(*this);
    }
    if (type == 1) {
        return groundHeight;
    }
    if (type == 2) {
        return groundHeightTop;
    }
    return groundHeightBase;
}
// --- Take control ---

namespace {
CEntity* PlayerEntityOrVehicle() {
    if (CVehicle* vehicle = FindPlayerVehicle(-1, false)) {
        return reinterpret_cast<CEntity*>(vehicle);
    }
    return reinterpret_cast<CEntity*>(
        CWorld::Players[CWorld::PlayerInFocus].pPed);
}
} // namespace

// 0x4BF474
void CCamera::TakeControl(CEntity* entity, int16 mode, int16 switchType,
                          int32 who) {
    if (who == 2 && WhoIsInControlOfTheCamera == 1 &&
        !m_bForceCinemaCam) {
        return;
    }
    WhoIsInControlOfTheCamera = who;
    if (!entity) {
        entity = PlayerEntityOrVehicle();
    } else if (mode == MODE_NONE) {
        uint32 type = pTargetEntity->m_info.nType;
        mode = type == 3 ? MODE_FOLLOWPED
                         : (type == 2 ? MODE_CAM_ON_A_STRING
                                      : MODE_NONE);
    }
    m_bLookingAtVector = false;
    SetTargetEntity(*this, entity);
    m_iModeToGoTo = mode;
    m_iTypeOfSwitch = switchType;
    m_bLookingAtPlayer = false;
    m_bStartInterScript = true;
}

// 0x4BF5E8
void CCamera::TakeControlAttachToEntity(CEntity* entity,
                                        CEntity* attachEntity,
                                        CVector& offset, CVector& lookAt,
                                        float tilt, int16 switchType,
                                        int32 who) {
    if (who == 2 && WhoIsInControlOfTheCamera == 1) {
        return;
    }
    WhoIsInControlOfTheCamera = who;
    if (!attachEntity) {
        attachEntity = PlayerEntityOrVehicle();
    }
    if (!entity) {
        m_bLookingAtVector = true;
        m_vecAttachedCamLookAt =
            (lookAt.x == offset.x && lookAt.y == offset.y &&
             lookAt.z == offset.z)
                ? CVector(0.0f, 0.0f, 0.0f)
                : lookAt;
    } else {
        SetTargetEntity(*this, entity);
        m_bLookingAtVector = false;
    }
    m_vecAttachedCamOffset =
        (offset.x == 0.0f && offset.y == 0.0f && offset.z == 0.0f)
            ? CVector(0.0f, 0.0f, 2.0f)
            : offset;
    m_fAttachedCamAngle = tilt;
    if (pAttachedEntity) {
        pAttachedEntity->CleanUpOldReference(&pAttachedEntity);
    }
    pAttachedEntity = attachEntity;
    pAttachedEntity->RegisterReference(&pAttachedEntity);
    m_iTypeOfSwitch = switchType;
    m_bLookingAtPlayer = false;
    m_iModeToGoTo = MODE_ATTACHCAM;
    m_bStartInterScript = true;
}
// --- Ducking motion ---

// 0x4B1298
void CCamera::HandleCameraMotionForDucking(CPed* ped, CVector* source,
                                           CVector* target,
                                           bool updateOnly) {
    float wanted = 0.0f;
    if (ConsiderPedAsDucking(ped)) {
        CVector velocity = Field<CVector>(ped, 0x68);
        float speedSqr = MagnitudeSqr(velocity);
        wanted = speedSqr > 1e-6f ? -0.2f : -0.7f;
    }
    float duckZ = m_duckZMod;
    if (!updateOnly) {
        duckZ += CTimer::ms_fTimeStep * 0.1f * (wanted - duckZ);
        m_duckZMod = duckZ;
    }
    if (source) {
        source->z += duckZ;
    }
    if (target) {
        target->z += m_duckZMod;
    }
}

// 0x4B15A8
void CCamera::HandleCameraMotionForDuckingDuringAim(CPed* ped,
                                                    CVector* source,
                                                    CVector* target,
                                                    bool updateOnly) {
    float wanted = ConsiderPedAsDucking(ped) ? -0.35f : 0.0f;
    float duckZ = m_duckZMod_Aim;
    if (!updateOnly) {
        duckZ += CTimer::ms_fTimeStep * 0.13f * (wanted - duckZ);
        m_duckZMod_Aim = duckZ;
    }
    if (source) {
        source->z += duckZ;
    }
    if (target) {
        target->z += m_duckZMod_Aim;
    }
}
// --- Near clip ---

namespace {
float SceneNearClip() {
    return Field<float>(Scene.camera, 0xA8);
}
} // namespace

// 0x4B0E78
void CCamera::ImproveNearClip(CVehicle* vehicle, CPed* ped,
                              CVector* source, CVector* target) {
    CCam& cam = Cams[ActiveCam];
    float dist = Magnitude(*source - *target);
    if (dist > 10.0f && SceneNearClip() < gCurDistForCam) {
        RwCameraSetNearClipPlane(Scene.camera, gCurDistForCam);
    }
    float nearClip = -1.0f;
    if (vehicle) {
        int32 vehicleType = Field<int32>(vehicle, 0x738);
        if (vehicleType == 3 || vehicleType == 4) {
            if (gCurDistForCam <= 0.3f) {
                if (vehicleType == 3) {
                    nearClip = 0.1f;
                }
            } else if (cam.Source.z - CalculateGroundHeight(0) >
                       10.0f) {
                nearClip = std::min(dist * 0.1f, gCurDistForCam * 5.0f);
                if (nearClip <= SceneNearClip()) {
                    nearClip = -1.0f;
                }
            }
        }
    } else if (ped) {
        if (!(Field<uint8>(ped, 0x584) & 0x1)) {
            void* intel = Field<void*>(ped, 0x538);
            bool parachute = CPedIntelligence_GetUsingParachuteBool(intel);
            void* swimTask = CPedIntelligence_GetTaskSwim(intel);
            if (swimTask) {
                int16 swimState = Field<int16>(swimTask, 0x12);
                float waterZ = 0.0f;
                bool water = CWaterLevel_GetWaterLevel(
                    source->x, source->y, source->z, &waterZ, false,
                    nullptr);
                if ((!water ||
                     std::fabs(waterZ - source->z) >= 0.3f) &&
                    (swimState != 4 || m_nCarZoom != 1)) {
                    // keep near clip
                } else {
                    nearClip = 0.1f;
                }
            } else if ((parachute ||
                        CPedIntelligence_GetTaskJetPack(intel)) &&
                       cam.Source.z - CalculateGroundHeight(0) >
                           10.0f) {
                nearClip = std::min(dist * 0.3f, gCurDistForCam * 2.0f);
                if (nearClip <= SceneNearClip()) {
                    nearClip = -1.0f;
                }
            }
        } else {
            float sinFov = std::sin((90.0f - cam.FOV * 0.5f) *
                                    3.1415927f / 180.0f);
            void* modelInfo =
                CModelInfo_ms_modelInfoPtrs[Field<int16>(ped, 0x32)];
            CPedModelInfo_AnimatePedColModelSkinnedWorld(
                modelInfo, Field<void*>(ped, 0x20));
            // Col spheres: modelInfo+0x60 -> +0x30 -> +0x08 array,
            // 12 spheres of 0x14 bytes (TERAMATI).
            void* colModel = Field<void*>(modelInfo, 0x60);
            void* spheres = Field<void*>(
                Field<void*>(colModel, 0x30), 0x08);
            float minDist = 999999.0f;
            for (int32 i = 0; i < 12; ++i) {
                const uint8* sphere =
                    static_cast<const uint8*>(spheres) + i * 0x14;
                CVector centre = Field<CVector>(sphere, 0x00);
                float radius = Field<float>(sphere, 0x0C);
                float d = DotProduct(centre, cam.Front) -
                          DotProduct(cam.Source, cam.Front) - radius;
                if (Field<uint8>(sphere, 0x11) == 9) {
                    d -= radius;
                }
                minDist = std::min(minDist, d);
            }
            float wanted =
                gLastRadiusUsedInCollisionPreventionOfCamera * sinFov;
            if (minDist <= wanted) {
                wanted = std::max(minDist, 0.02f);
            }
            nearClip = std::min(wanted, 0.3f);
            nearClip =
                static_cast<float>(static_cast<int32>(nearClip * 100.0f)) /
                100.0f;
        }
    }
    if (nearClip >= 0.0f) {
        RwCameraSetNearClipPlane(Scene.camera, nearClip);
    }
    float checkDist = 999999.0f;
    CCollision_CheckPeds(source, &cam.Front, &checkDist);
}
// --- Camera collision ---

// 0x4B2F50
bool CCamera::ConeCastCollisionResolve(CVector* source, CVector* target,
                                       CVector* pos, float radius,
                                       float minDist, float* outDist) {
    if (source->x == target->x && source->y == target->y &&
        source->z == target->z) {
        return false;
    }
    CColSphere targetSphere;
    CColSphere_Set(&targetSphere, radius, *target, 0, 0, 0xFF);
    CColSphere sourceSphere;
    CColSphere_Set(&sourceSphere, radius, *source, 0, 0, 0xFF);
    bool hit = CCollision_CameraConeCastVsWorldCollision(
        &targetSphere, &sourceSphere, outDist, minDist);
    if (!hit) {
        *pos = *source;
        *outDist = 1.0f;
    } else {
        *pos = *target + (*source - *target) * *outDist;
    }
    return hit;
}

// 0x4B09B4
bool CCamera::CameraColDetAndReact(CVector* source, CVector* target) {
    static float lowestZ = 0.0f;
    static int32 lowestZModel = 0;
    static CVector camPosCached(0.0f, 0.0f, 0.0f);
    CVector delta = *source - *target;
    float radius = gpCamColVars->m_f[0] *
                   gRadiusScalarForLengthToVehicle * Magnitude(delta);
    bool isBike = false;
    CEntity* ignore = CWorld::pIgnoreEntity;
    if (gCurCamColVars > 9 && ignore) {
        float limit;
        if (ignore->m_info.nType == 2 &&
            Field<int32>(ignore, 0x738) == 0) {
            if (lowestZModel != ignore->m_nModelIndex) {
                void* colModel = CEntity_GetColModel(ignore);
                // Triangle data at colModel+0x30: count int16,
                // array ptr at +0x08, stride 0x14, z at +0x08.
                uint8* triangles = Field<uint8*>(colModel, 0x30);
                lowestZ = 100.0f;
                if (triangles && Field<int16>(triangles, 0x00) > 0) {
                    int16 count = Field<int16>(triangles, 0x00);
                    const float* data = reinterpret_cast<const float*>(
                        Field<uint8*>(triangles, 0x08) + 0x0C);
                    float best = 100.0f;
                    for (int32 i = 0; i < count; ++i, data += 5) {
                        float z = data[-1] - data[0];
                        if (z < best) {
                            best = z;
                            lowestZ = z;
                        }
                    }
                }
                lowestZModel = ignore->m_nModelIndex;
            }
            CVector entityPos = EntityPos(ignore);
            if (!ignore->m_pMat) {
                CPlaceable_AllocateMatrix(ignore);
                CSimpleTransform_UpdateMatrix(
                    reinterpret_cast<uint8*>(ignore) + 0x08,
                    ignore->m_pMat);
            }
            CVector up = MatrixAxisZ(*ignore->m_pMat);
            limit = DotProduct(*target - entityPos, up) - lowestZ;
            if (limit <= 0.2f) {
                limit = 0.2f;
            }
        } else {
            void* modelInfo =
                CModelInfo_ms_modelInfoPtrs[ignore->m_nModelIndex];
            const float* box = Field<const float*>(modelInfo, 0x30);
            float half[3] = {(box[5] - box[2]) * 0.5f,
                             (box[4] - box[1]) * 0.5f,
                             (box[3] - box[0]) * 0.5f};
            limit = std::min(half[0], std::min(half[1], half[2]));
        }
        radius = std::min(std::min(gpCamColVars->m_f[1], limit),
                          radius);
    }
    radius = std::min(radius, gpCamColVars->m_f[1]);
    if (radius <= 0.65f) {
        radius = 0.65f;
    }
    float minDist;
    if (gCurCamColVars < 10) {
        minDist = (gCurCamColVars < 4 ? 0.18f : 0.3f) /
                  Magnitude(delta);
    } else {
        minDist = gpCamColVars->m_f[2];
        if (ignore && ignore->m_info.nType == 2) {
            isBike = Field<int32>(ignore, 0x734) == 9;
            if (isBike) {
                minDist = 0.05f;
            }
        }
    }
    gLastRadiusUsedInCollisionPreventionOfCamera = radius;
    CVector pos;
    float dist = 0.0f;
    bool hit = ConeCastCollisionResolve(source, target, &pos, radius,
                                        minDist, &dist);
    if (hit && dist <= gpCamColVars->m_f[3]) {
        RwCameraSetNearClipPlane(Scene.camera, gpCamColVars->m_f[4]);
    }
    float curDist;
    if (gCurDistForCam <= dist) {
        if (MagnitudeSqr(*source - camPosCached) <= 0.0001f) {
            curDist = gCurDistForCam;
        } else {
            float step = std::min(gpCamColVars->m_f[5] *
                                      CTimer::ms_fTimeStep *
                                      (dist - gCurDistForCam),
                                  0.05f);
            curDist = gCurDistForCam + step;
            gCurDistForCam = curDist;
        }
        camPosCached = *source;
    } else {
        gCurDistForCam = dist;
        curDist = dist;
    }
    if (curDist > 1.0f) {
        curDist = 1.0f;
        gCurDistForCam = 1.0f;
    }
    *source = *target + delta * curDist;
    if (isBike && gCurDistForCam < 0.5f) {
        RwCameraSetNearClipPlane(Scene.camera, 0.05f);
    }
    return hit;
}
// --- Avoid the geometry ---

// 0x4B391C. `fov` is in degrees (TERAMATI tan use).
void CCamera::AvoidTheGeometry(const CVector& source,
                               const CVector& target, CVector& out,
                               float fov) {
    CVector delta = target - source;
    float distXY = std::sqrt(delta.x * delta.x + delta.y * delta.y);
    m_vecClearGeometryVec = CVector(0.0f, 0.0f, 0.0f);
    float beta = (delta.x == 0.0f && delta.y == 0.0f)
                     ? CGeneral::GetATanOfXY(m_cameraMatrix.xy,
                                             m_cameraMatrix.yy)
                     : CGeneral::GetATanOfXY(delta.x, delta.y);
    float dist = Magnitude(delta);
    float alpha = (delta.z == 0.0f && distXY == 0.0f)
                      ? 0.0f
                      : CGeneral::GetATanOfXY(distXY, delta.z);
    CVector front(std::cos(beta) * std::cos(alpha),
                  std::cos(alpha) * std::sin(beta), std::sin(alpha));
    out = target - front * dist;
    front.Normalise();
    CWorld::pIgnoreEntity = pTargetEntity;
    CColPoint colPoint;
    CEntity* entity = nullptr;
    if (CWorld::ProcessLineOfSight(target, out, colPoint, entity,
                                   true, false, false, true, false,
                                   false, true, false)) {
        CVector firstHit = colPoint.m_vecPosition;
        out = firstHit;
        if (bAvoidTest1 &&
            CWorld::ProcessLineOfSight(out, target, colPoint, entity,
                                       false, true, true, true, false,
                                       false, true, false)) {
            float nearClip = SceneNearClip();
            if (nearClip <=
                Magnitude(out - colPoint.m_vecPosition)) {
                if (Magnitude(out - firstHit) < nearClip) {
                    out = firstHit;
                }
            } else {
                out = colPoint.m_vecPosition;
            }
        }
    }
    CWorld::pIgnoreEntity = nullptr;
    if (FindPlayerPed(-1)) {
        float nearClip = Magnitude(target - out) -
                         fRangePlayerRadius;
        if (nearClip < SceneNearClip()) {
            if (nearClip <= fCloseNearClipLimit) {
                nearClip = fCloseNearClipLimit;
            }
            RwCameraSetNearClipPlane(Scene.camera, nearClip);
        }
    }
    float nearClip = SceneNearClip();
    CVector spherePos = out + front * nearClip;
    float sphereRadius = nearClip *
                         std::tan(fov * 3.1415927f / 180.0f * 0.5f) *
                         fAvoidTweakFOV * CDraw_ms_fAspectRatio;
    float fractionTarget = 0.0f;
    if (CWorld::TestSphereAgainstWorld(spherePos, sphereRadius,
                                       nullptr, true, false, false,
                                       true, false, true)) {
        CVector hitPos = gaTempSphereColPoints[0].m_vecPosition;
        CVector toHit = hitPos - spherePos;
        float along = DotProduct(hitPos - out, front);
        if (along > fCloseNearClipLimit && along < 0.9f) {
            if (along < SceneNearClip()) {
                RwCameraSetNearClipPlane(Scene.camera, along);
            }
        } else if (along < fCloseNearClipLimit) {
            RwCameraSetNearClipPlane(Scene.camera,
                                     fCloseNearClipLimit);
        }
        float penetration = sphereRadius - Magnitude(toHit);
        toHit.Normalise();
        CVector normal = gaTempSphereColPoints[0].m_vecNormal;
        normal.Normalise();
        if (DotProduct(toHit, normal) < 0.0f) {
            normal = normal * -1.0f;
        }
        float scale = -penetration * DotProduct(toHit, normal);
        m_vecClearGeometryVec = normal * scale;
        if (pTargetEntity && pTargetEntity->m_info.nType == 3 &&
            SceneNearClip() < fCloseNearClipLimit * 2.0f) {
            CMatrix* matrix = pTargetEntity->m_pMat;
            if (!matrix) {
                CPlaceable_AllocateMatrix(pTargetEntity);
                CSimpleTransform_UpdateMatrix(
                    reinterpret_cast<uint8*>(pTargetEntity) + 0x08,
                    pTargetEntity->m_pMat);
                matrix = pTargetEntity->m_pMat;
            }
            float facing = DotProduct(normal, MatrixAxisY(*matrix));
            if (facing >= 0.0f) {
                if (facing > 0.5f) {
                    if (m_fAvoidTheGeometryProbsTimer > 0.0f) {
                        m_fAvoidTheGeometryProbsTimer = 0.0f;
                    }
                    m_fAvoidTheGeometryProbsTimer -=
                        CTimer::ms_fTimeStep;
                }
            } else {
                if (m_fAvoidTheGeometryProbsTimer < 0.0f) {
                    m_fAvoidTheGeometryProbsTimer = 0.0f;
                }
                m_fAvoidTheGeometryProbsTimer += CTimer::ms_fTimeStep;
            }
            if (m_nAvoidTheGeometryProbsDirn == 0) {
                CVector toTarget = EntityPos(pTargetEntity) - out;
                CVector cross = CrossProduct(toTarget, normal);
                m_nAvoidTheGeometryProbsDirn =
                    cross.z <= 0.0f ? 1 : -1;
            }
        }
        fractionTarget = 1.0f;
    }
    m_fAvoidTheGeometryProbsTimer *=
        std::pow(fAvoidProbTimerDamp, CTimer::ms_fTimeStep);
    float wanted = (fractionTarget - AvoidTheWallsFraction) * 0.2f;
    float speedStep = CTimer::ms_fTimeStep *
                      std::fabs(wanted - AvoidTheWallsFractionSpeed) *
                      0.05f;
    if (wanted - AvoidTheWallsFractionSpeed <= 0.0f) {
        speedStep = -speedStep;
    }
    AvoidTheWallsFractionSpeed += speedStep;
    if ((wanted < 0.0f && AvoidTheWallsFractionSpeed < wanted) ||
        (wanted > 0.0f && AvoidTheWallsFractionSpeed > wanted)) {
        AvoidTheWallsFractionSpeed = wanted;
    }
    AvoidTheWallsFraction +=
        std::min(CTimer::ms_fTimeStep, 10.0f) *
        AvoidTheWallsFractionSpeed;
    m_vecClearGeometryVec =
        m_vecClearGeometryVec * AvoidTheWallsFraction;
    m_bMoveCamToAvoidGeom = true;
}
// --- Obbe cinema cameras ---

namespace {
void ProcessObbeCinemaCamera(CCamera& camera, const int32* sequence,
                             int32 length, int32& oldMode,
                             uint32& timeForNext) {
    if (!bDidWeProcessAnyCinemaCam) {
        oldMode = -1;
        if (gbCineyCamMessageDisplayed > 0 &&
            !camera.m_bForceCinemaCam) {
            --gbCineyCamMessageDisplayed;
            CHud_SetHelpMessage(CINCAM, CText_Get(TheText, CINCAM),
                                true, false, false, 0);
            if (!bDidWeProcessAnyCinemaCam) {
                goto start;
            }
        }
    }
    if (!camera.IsItTimeForNewcam(sequence[oldMode],
                                  static_cast<int32>(timeForNext))) {
        goto done;
    }
start:
    oldMode = (oldMode + gCinematicModeSwitchDir) % length;
    if (oldMode < 0) {
        oldMode = length - 1;
    }
    if (!camera.TryToStartNewCamMode(sequence[oldMode])) {
        int32 attempts = -1;
        bool started = false;
        do {
            ++attempts;
            oldMode = (oldMode + gCinematicModeSwitchDir) % length;
            if (oldMode < 0) {
                oldMode = length - 1;
            }
            started = camera.TryToStartNewCamMode(sequence[oldMode]);
        } while (attempts < length && !started);
        timeForNext = CTimer::m_snTimeInMilliseconds;
        if (attempts > length - 2) {
            oldMode = length;
            camera.TryToStartNewCamMode(sequence[length]);
        }
    } else {
        timeForNext = CTimer::m_snTimeInMilliseconds;
    }
done:
    camera.m_iModeObbeCamIsInForCar = oldMode;
    bDidWeProcessAnyCinemaCam = true;
}
} // namespace

// 0x4B8274
void CCamera::ProcessObbeCinemaCameraPlane() {
    static int32 oldMode = 0;
    static uint32 timeForNext = 0;
    ProcessObbeCinemaCamera(*this, SequenceOfPlaneCams, 6, oldMode,
                            timeForNext);
}

// 0x4B84C0
void CCamera::ProcessObbeCinemaCameraHeli() {
    static int32 oldMode = 0;
    static uint32 timeForNext = 0;
    ProcessObbeCinemaCamera(*this, SequenceOfHeliCams, 7, oldMode,
                            timeForNext);
}

// 0x4B8720
void CCamera::ProcessObbeCinemaCameraBoat() {
    static int32 oldMode = 0;
    static uint32 timeForNext = 0;
    ProcessObbeCinemaCamera(*this, SequenceOfBoatCams, 3, oldMode,
                            timeForNext);
}

// 0x4B891C
void CCamera::ProcessObbeCinemaCameraTrain() {
    static int32 oldMode = 0;
    static uint32 timeForNext = 0;
    ProcessObbeCinemaCamera(*this, SequenceOfTrainCams, 6, oldMode,
                            timeForNext);
}

// 0x4B8B0C
void CCamera::ProcessObbeCinemaCameraCar() {
    static int32 oldMode = 0;
    static uint32 timeForNext = 0;
    ProcessObbeCinemaCamera(*this, SequenceOfCarCams, 11, oldMode,
                            timeForNext);
}
// --- 3rd person target vector ---

// 0x4B9AD8
bool CCamera::Find3rdPersonCamTargetVector(float dist, CVector pos,
                                           CVector& outPos,
                                           CVector& outTarget) {
    CCam& cam = Cams[ActiveCam];
    float tanHalfFov =
        std::tan(cam.FOV * 0.5f * 3.1415927f / 180.0f);
    outPos = cam.Source;
    outTarget = cam.Front;
    if (cam.Mode == 49) {
        CCam_Get_TwoPlayer_AimVector(&cam, outTarget);
    } else {
        outTarget += cam.Up * (tanHalfFov *
                               (1.0f - 2.0f * m_f3rdPersonCHairMultY) /
                               CDraw_ms_fAspectRatio);
        CVector right = CrossProduct(cam.Front, cam.Up);
        outTarget +=
            right * (tanHalfFov * (2.0f * m_f3rdPersonCHairMultX - 1.0f));
        outTarget.Normalise();
    }
    float t = DotProduct(pos - outPos, outTarget);
    outPos += outTarget * t;
    outTarget = outPos + outTarget * dist;
    return true;
}
// --- Init / path splines ---

// 0x55BA30. Quirk: memset wipes everything from +0x20, and
// InitialiseScriptableComponents runs on TheCamera, not this.
void CCamera::Init() {
    std::memset(reinterpret_cast<uint8*>(this) + 0x20, 0, 0xD90);
    TheCamera.InitialiseScriptableComponents();
    m_bPlayerWasOnBike = false;
    m_1rstPersonRunCloseToAWall = false;
    m_fPositionAlongSpline = 0.0f;
    m_bCameraJustRestored = false;
    for (CCam& cam : Cams) {
        cam.Init();
    }
    m_bAllowShootingWith2PlayersInCar = true;
    Cams[0].Mode = MODE_FOLLOWPED;
    Cams[1].Mode = MODE_FOLLOWPED;
    m_bVehicleSuspenHigh = false;
    m_bHeadBob = false;
    // Cams[0] zoom defaults (raw offsets TERAMATI).
    Cams[0].m_fTargetZoomGroundOne = -0.55f;   // 0x22C
    // r10 A/B: byte 0x232 orig 0xc0 vs rev 0x40 -- INFERENSI
    // kuat nilai orig 1.5f (0x3FC00000), bukan 0.75f
    // (0x3F400000); dua byte rendah sama-sama nol.
    Cams[0].m_fTargetZoomGroundTwo = 1.5f;     // 0x230
    Cams[0].m_fTargetZoomGroundThree = 3.6f;   // 0x234
    // Z extras + close-in defaults (TERAMATI disasm
    // 0x55BAD4 q0 rodata 0x759630, 0x55BAE0, 0x55BA90 qword
    // at 0x24C; r11 Init first diff @568 orig=8f rev=00).
    Cams[0].m_fTargetZoomOneZExtra = 0.06f;    // 0x238
    Cams[0].m_fTargetZoomTwoZExtra = -0.1f;    // 0x23C
    Cams[0].m_fTargetZoomTwoInteriorZExtra = 0.0f; // 0x240
    Cams[0].m_fTargetZoomThreeZExtra = -0.07f; // 0x244
    Cams[0].m_fTargetZoomZCloseIn = 0.900407f; // 0x248, bits 0x3F668113
    Cams[0].m_fMinRealGroundDist = 1.85f;      // 0x24C
    Cams[0].m_fTargetCloseInDist = 0.23378003f; // 0x250, bits 0x3E6F6408
    m_bMoveCamToAvoidGeom = false;
    ClearPlayerWeaponMode();
    m_fFractionInterToStopMoving = 0.25f;
    m_fFractionInterToStopCatchUp = 0.75f;
    m_fGaitSwayBuffer = 0.85f;
    m_iModeObbeCamIsInForCar = 30;
    m_fNearClipScript = 0.9f;
    m_ModeForTwoPlayersSeparateCars = MODE_TWOPLAYER_SEPARATE_CARS;
    m_ModeForTwoPlayersSameCarShootingAllowed =
        MODE_TWOPLAYER_IN_CAR_AND_SHOOTING;
    m_ModeForTwoPlayersSameCarShootingNotAllowed = MODE_BEHINDCAR;
    m_ModeForTwoPlayersNotBothInCar = MODE_TWOPLAYER;
    m_bInATunnelAndABigVehicle = false;
    for (CCam& cam : Cams) {
        cam.CamTargetEntity = nullptr;
        cam.m_bCamLookingAtVector = false;
        cam.m_fCameraDistance = 0.0f;
    }
    m_bHeadBob = false;
    m_bScriptParametersSetForInterPol = false;
    m_uiCamShakeStart = 0;
    m_fCamShakeForce = 0.0f;
    m_bIgnoreFadingStuffForMusic = false;
    m_bFailedCullZoneTestPreviously = false;
    m_bWaitForInterpolToFinish = false;
    m_bPlayerIsInGarage = false;
    m_bRestoreByJumpCut = false;
    m_bUseTransitionBeta = false;
    m_vecDoingSpecialInterPolation = false;
    m_bAboveGroundTrainNodesLoaded = false;
    m_bBelowGroundTrainNodesLoaded = false;
    m_WideScreenOn = false;
    m_fFOV_Wide_Screen = 0.0f;
    m_fCarZoomTotal = 0.0f;
    m_fCarZoomSmoothed = 0.0f;
    m_fPedZoomBase = 0.0f;
    m_fPedZoomTotal = 0.0f;
    m_fPedZoomSmoothed = 0.0f;
    pToGarageWeAreInForHackAvoidFirstPerson = nullptr;
    pToGarageWeAreIn = nullptr;
    m_nCarZoom = 2;
    m_fCarZoomBase = 0.0f;
    m_nPedZoom = 2;
    pTargetEntity = nullptr;
    if (CVehicle* vehicle = FindPlayerVehicle(-1, false)) {
        pTargetEntity = reinterpret_cast<CEntity*>(vehicle);
    } else {
        pTargetEntity = reinterpret_cast<CEntity*>(
            CWorld::Players[CWorld::PlayerInFocus].pPed);
    }
    if (pTargetEntity) {
        pTargetEntity->RegisterReference(&pTargetEntity);
    }
    m_bInitialNodeFound = false;
    m_ScreenReductionPercentage = 0.0f;
    m_ScreenReductionSpeed = 0.0f;
    m_bWantsToSwitchWidescreenOff = false;
    WorldViewerBeingUsed = false;
    m_PedOrientForBehindOrInFront = 0.0f;
    PlayerExhaustion = 1.0f;
    if (gMobileMenu[0x6C] == 0) {
        m_bFading = false;
        CDraw_FadeValue = 0;
        m_fFloatingFade = 0.0f;
        m_fTimeToFadeOut = 0.0f;
        m_bMusicFading = false;
        m_fTimeToFadeMusic = 0.0f;
        m_fMouseAccelHorzntl = 0.0025f;
        m_fMouseAccelVertical = 0.0015f;
    }
    if (gMobileMenu[0x6C] == 1) {
        m_fTimeToFadeMusic = 0.0f;
    }
    m_bStartingSpline = 0;
    m_bUseScriptZoomValuePed = false;
    m_bUseScriptZoomValueCar = false;
    m_fPedZoomValueScript = 0.0f;
    m_fCarZoomValueScript = 0.0f;
    m_bUseSpecialFovTrain = false;
    m_bUseTransitionBeta = false;
    m_bJust_Switched = 0;
    m_iTypeOfSwitch = TRANS_INTERPOLATION;
    m_fFovForTrain = 70.0f;
    m_iModeToGoTo = MODE_FOLLOWPED;
    m_cameraMatrix.SetScale(1.0f);
    m_bTargetJustBeenOnTrain = false;
    m_bInitialNoNodeStaticsSet = false;
    m_bIdleOn = false;
    m_uiTimeWeLeftIdle_StillNoInput = 0;
    m_uiTimeWeEnteredIdle = 0;
    m_uiTimeLastChange = 0;
    m_bCamDirectlyBehind = false;
    m_bCamDirectlyInFront = false;
    m_motionBlur = 0;
    m_uiLongestTimeInMill = 5000;
    LODDistMultiplier = 1.0f;
    m_bGarageFixedCamPositionSet = false;
    SetMotionBlur(255, 255, 255, 0, 0);
    m_bCullZoneChecksOn = false;
    m_bFailedCullZoneTestPreviously = false;
    m_CameraAverageSpeed = 0.0f;
    m_CameraSpeedSoFar = 0.0f;
    m_PreviousCameraPosition = CVector(0.0f, 0.0f, 0.0f);
    m_iCheckCullZoneThisNumFrames = 6;
    m_iZoneCullFrameNumWereAt = 0;
    m_iWorkOutSpeedThisNumFrames = 4;
    m_iNumFramesSoFar = 0;
    m_bJustInitalised = true;
    m_uiTransitionState = 0;
    m_uiTimeTransitionStart = 0;
    m_bLookingAtPlayer = true;
    m_bLookingAtVector = false;
    m_f3rdPersonCHairMultX = 0.53f;
    m_f3rdPersonCHairMultY = 0.4f;
    m_fAvoidTheGeometryProbsTimer = 0.0f;
    m_nAvoidTheGeometryProbsDirn = 0;
    gPlayerPedVisible = true;
    m_bResetOldMatrix = true;
}

// 0x54DC14
unsigned long long CCamera::LoadPathSplines(unsigned long long file) {
    DeleteCutSceneCamDataMemory();
    int32 remaining = 0;
    char* line = CFileLoader_LoadLine(file);
    if (!line) {
        return 0;
    }
    float* out = nullptr;
    bool needCount = true;
    int32 index = -1;
    while (line) {
        while (line[0] != '#' && line[0] != '\0') {
            if (remaining != 0) {
                --remaining;
                char* token = std::strtok(line, " \t,");
                while (token) {
                    *out++ = static_cast<float>(std::atof(token));
                    token = std::strtok(nullptr, " \t,");
                }
                break;
            }
            if (!needCount) {
                needCount = line[0] == ';';
                break;
            }
            if (index > 2) {
                return 0;
            }
            ++index;
            std::sscanf(line, "%d", &remaining);
            int32 count = remaining;
            // batch57 TERAMATI disasm 0x54DD28-0x54DD3C:
            // cmp x27(new index),0 / ccmp w25(old),0,ne /
            // csel count*4 vs count*10 eq -- eq saat new
            // index 0 atau old 0 (new 1): index 0-1 ->
            // count*4, index>=2 -> count*10. Konsisten
            // A/B: batch55 index1 orig 20B, batch56
            // index2 orig 44B (count1: 10 float+1).
            int32 floats = count * (index < 2 ? 4 : 10);
            float* data = new float[floats + 1];
            m_arrPathArray[index].m_arr_PathData = data;
            data[0] = static_cast<float>(count);
            out = data + 1;
            line = CFileLoader_LoadLine(file);
            needCount = false;
            if (!line) {
                return 0;
            }
        }
        line = CFileLoader_LoadLine(file);
    }
    return 0;
}
// --- Transition ---

namespace {
bool ModeIn(uint32 mode, uint64 mask) {
    return mode < 64 && ((mask >> mode) & 1);
}
} // namespace

// 0x4B8D0C
void CCamera::StartTransition(int16 newMode) {
    CCam& cam = Cams[ActiveCam];
    uint32 oldMode = static_cast<uint16>(cam.Mode);
    m_bItsOkToLookJustAtThePlayer = false;
    m_bUseTransitionBeta = false;
    m_fFractionInterToStopMoving = 0.25f;
    m_fFractionInterToStopCatchUp = 0.75f;
    if (ModeIn(oldMode, 0x186F8400000180ULL) &&
        pTargetEntity->m_info.nType == 3) {
        float heading =
            CGeneral::GetATanOfXY(cam.Front.x, cam.Front.y) -
            1.5707964f;
        Field<float>(pTargetEntity, 0x6C4) = heading;
        Field<float>(pTargetEntity, 0x6C8) = heading;
    }
    cam.m_cvecCamFixedModeVector = m_vecFixedModeVector;
    if (cam.CamTargetEntity) {
        cam.CamTargetEntity->CleanUpOldReference(
            &cam.CamTargetEntity);
    }
    cam.CamTargetEntity = pTargetEntity;
    cam.CamTargetEntity->RegisterReference(&cam.CamTargetEntity);
    cam.m_cvecCamFixedModeSource = m_vecFixedModeSource;
    cam.m_cvecCamFixedModeUpOffSet = m_vecFixedModeUpOffSet;
    cam.m_bCamLookingAtVector = m_bLookingAtVector;
    switch (newMode) {
    case MODE_BEHINDCAR:
    case 22:
        cam.BetaSpeed = 0.0f;
        break;
    case MODE_FOLLOWPED:
        if (m_bPlayerIsInGarage) {
            cam.Beta = CGeneral::GetATanOfXY(cam.Front.x, cam.Front.y) +
                       3.1415927f;
            cam.m_fTransitionBeta = 0.0f;
        }
        if (m_bTargetJustCameOffTrain) {
            m_bCamDirectlyInFront = true;
        }
        if (oldMode == MODE_CAM_ON_A_STRING) {
            m_bUseTransitionBeta = true;
            cam.m_fTransitionBeta =
                CGeneral::GetATanOfXY(cam.Front.x, cam.Front.y) +
                3.1415927f + 0.9599311f;
        }
        break;
    case MODE_SNIPER:
    case 8:
    case MODE_M16_1STPERSON:
    case MODE_SNIPER_RUNABOUT:
    case MODE_ROCKETLAUNCHER_RUNABOUT:
    case MODE_1STPERSON_RUNABOUT:
    case MODE_M16_1STPERSON_RUNABOUT:
    case MODE_FIGHT_CAM_RUNABOUT:
    case MODE_HELICANNON_1STPERSON:
    case MODE_CAMERA:
    case MODE_ROCKETLAUNCHER_HS:
    case MODE_ROCKETLAUNCHER_RUNABOUT_HS: {
        const CMatrix* matrix;
        if (CVehicle* vehicle = FindPlayerVehicle(-1, false)) {
            matrix = Field<const CMatrix*>(vehicle, 0x18);
        } else {
            matrix = Field<const CMatrix*>(
                CWorld::Players[CWorld::PlayerInFocus].pPed, 0x18);
        }
        cam.Beta = std::atan2(matrix->xy, matrix->yy);
        cam.Alpha = 0.0f;
        break;
    }
    case MODE_CAM_ON_A_STRING:
        if (m_bLookingAtPlayer && !m_bPlayerIsInGarage) {
            m_bUseTransitionBeta = true;
            cam.m_fTransitionBeta =
                CGeneral::GetATanOfXY(cam.Front.x, cam.Front.y) +
                3.1415927f;
        }
        break;
    case 29:
        cam.Alpha = 0.26f;
        break;
    default:
        break;
    }
    float betaSaved = cam.Beta;
    if ((newMode == MODE_CAM_ON_A_STRING && oldMode == MODE_FOLLOWPED) ||
        (newMode == MODE_FOLLOWPED &&
         oldMode == MODE_CAM_ON_A_STRING)) {
        cam.Mode = newMode;
    } else {
        cam.Init();
        cam.Mode = newMode;
        cam.Beta = betaSaved;
    }
    cam.ResetKeyboardStatics = true;
    uint32 duration = 1350;
    uint32 targetDuration = 600;
    uint32 newModeU = static_cast<uint16>(newMode);
    if (newModeU == 11 && oldMode == 28) {
        duration = 1800;
    } else if (newModeU == MODE_CAM_ON_A_STRING &&
               ModeIn(oldMode, 0x20000810000810ULL)) {
        m_fFractionInterToStopMoving = 0.1f;
        m_fFractionInterToStopCatchUp = 0.9f;
        duration = 750;
    } else if (newModeU != MODE_CAM_ON_A_STRING && oldMode == 35) {
        m_fFractionInterToStopMoving = 0.2f;
        m_fFractionInterToStopCatchUp = 0.8f;
        duration = 1000;
    } else if (oldMode == MODE_FIXED) {
        // old fixed mode (both branches in the original)
        m_fFractionInterToStopMoving = 0.05f;
        m_fFractionInterToStopCatchUp = 0.95f;
    } else if (oldMode == MODE_CAM_ON_A_STRING &&
               newModeU == MODE_FOLLOWPED && m_bPlayerWasOnBike) {
        duration = 800;
        m_fFractionInterToStopMoving = 0.02f;
        m_fFractionInterToStopCatchUp = 0.98f;
    } else if (ModeIn(newModeU, 0x810000810ULL) &&
               ModeIn(oldMode, 0x20000010000810ULL)) {
        m_fFractionInterToStopMoving = 0.1f;
        m_fFractionInterToStopCatchUp = 0.9f;
        duration = 350;
        targetDuration = 350;
    } else if (ModeIn(newModeU, 0x440000ULL) &&
               ModeIn(oldMode, 0x104F8000000000ULL)) {
        m_fFractionInterToStopMoving = 0.0f;
        m_fFractionInterToStopCatchUp = 1.0f;
        duration = 1;
    } else if (newModeU == MODE_AIMWEAPON) {
        m_fFractionInterToStopMoving = 0.0f;
        m_fFractionInterToStopCatchUp = 1.0f;
        duration = 400;
        targetDuration = 350;
    }
    m_uiTransitionDuration = duration;
    m_uiTransitionState = 1;
    m_uiTransitionJUSTStarted = 1;
    m_uiTimeTransitionStart = CTimer::m_snTimeInMilliseconds;
    if (!m_vecDoingSpecialInterPolation) {
        m_cvecStartingSourceForInterPol = cam.Source;
        m_cvecStartingTargetForInterPol =
            cam.m_cvecTargetCoorsForFudgeInter;
        m_cvecStartingUpForInterPol = cam.Up;
        m_fStartingAlphaForInterPol = cam.Alpha;
        m_fStartingBetaForInterPol = cam.m_fTrueBeta;
    } else {
        m_cvecStartingSourceForInterPol = SourceDuringInter;
        m_cvecStartingTargetForInterPol = TargetDuringInter;
        m_cvecStartingUpForInterPol = UpDuringInter;
        m_fStartingAlphaForInterPol = m_fAlphaDuringInterPol;
        m_fStartingBetaForInterPol = m_fBetaDuringInterPol;
    }
    cam.m_bCamLookingAtVector = m_bLookingAtVector;
    cam.m_cvecCamFixedModeVector = m_vecFixedModeVector;
    cam.m_cvecCamFixedModeSource = m_vecFixedModeSource;
    cam.m_cvecCamFixedModeUpOffSet = m_vecFixedModeUpOffSet;
    cam.Mode = newMode;
    if (cam.CamTargetEntity) {
        cam.CamTargetEntity->CleanUpOldReference(
            &cam.CamTargetEntity);
    }
    cam.CamTargetEntity = pTargetEntity;
    cam.CamTargetEntity->RegisterReference(&cam.CamTargetEntity);
    m_uiTransitionState = 1;
    m_uiTransitionJUSTStarted = 1;
    m_uiTimeTransitionStart = CTimer::m_snTimeInMilliseconds;
    m_fStartingFOVForInterPol = cam.FOV;
    m_cvecSourceSpeedAtStartInter =
        cam.m_cvecSourceSpeedOverOneFrame;
    m_cvecTargetSpeedAtStartInter =
        cam.m_cvecTargetSpeedOverOneFrame;
    m_cvecUpSpeedAtStartInter = cam.m_cvecUpOverOneFrame;
    m_fAlphaSpeedAtStartInter = cam.m_fAlphaSpeedOverOneFrame;
    m_fBetaSpeedAtStartInter = cam.m_fBetaSpeedOverOneFrame;
    m_fFOVSpeedAtStartInter = cam.m_fFovSpeedOverOneFrame;
    if (!m_bLookingAtPlayer) {
        if (m_bScriptParametersSetForInterPol) {
            m_fFractionInterToStopMoving =
                m_fScriptPercentageInterToStopMoving;
            m_fFractionInterToStopCatchUp =
                m_fScriptPercentageInterToCatchUp;
            m_uiTransitionDuration = m_fScriptTimeForInterPolation;
        }
        m_uiTransitionDurationTargetCoors = m_uiTransitionDuration;
        m_fFractionInterToStopMovingTarget =
            m_fFractionInterToStopMoving;
        m_fFractionInterToStopCatchUpTarget =
            m_fFractionInterToStopCatchUp;
    } else {
        m_uiTransitionDurationTargetCoors = targetDuration;
        m_fFractionInterToStopMovingTarget = 0.0f;
        m_fFractionInterToStopCatchUpTarget = 1.0f;
    }
}
// --- Is it time for a new cinema cam ---

namespace {
bool VehicleType5Check(CCamera& camera) {
    CVehicle* vehicle = FindPlayerVehicle(-1, false);
    return vehicle && Field<int32>(vehicle, 0x734) == 5 &&
           camera.pTargetEntity->m_nModelIndex != 460;
}
bool FixedSourceLOSBlocked(CCamera& camera, CVector& deltaXY) {
    CVector coors = FindPlayerCoors(-1);
    if (!CWorld::GetIsLineOfSightClear(coors,
                                       camera.m_vecFixedModeSource,
                                       true, false, false, false,
                                       false, false, false)) {
        return true;
    }
    deltaXY = CVector(coors.x - camera.m_vecFixedModeSource.x,
                      coors.y - camera.m_vecFixedModeSource.y,
                      coors.z - camera.m_vecFixedModeSource.z);
    return false;
}
bool MovingAway(const CVector& deltaXY) {
    CVector speed = FindPlayerSpeed(-1);
    return deltaXY.x * speed.x + deltaXY.y * speed.y > 0.0f;
}
} // namespace

// 0x4B9E60
bool CCamera::IsItTimeForNewcam(int32 mode, int32 timeStarted) {
    static bool stickReturnedToZero = false;
    if (mode < 0) {
        return true;
    }
    float elapsed = static_cast<float>(CTimer::m_snTimeInMilliseconds) -
                    static_cast<float>(timeStarted);
    if (elapsed > 20000.0f) {
        return true;
    }
    CPad::GetPad(0);
    int16 cinema = CPad_CinemaCamera(CPad::GetPad(0));
    float stick = std::fabs(static_cast<float>(cinema));
    if (stick <= 32.0f) {
        stickReturnedToZero = false;
    } else if (stick > 96.0f && !stickReturnedToZero) {
        stickReturnedToZero = true;
        gCinematicModeSwitchDir = cinema > 0 ? 1 : -1;
        return true;
    }
    CVector delta;
    switch (mode) {
    case 0: {
        if (CVehicle* vehicle = FindPlayerVehicle(-1, false)) {
            if (Field<int32>(vehicle, 0x734) == 5 &&
                pTargetEntity->m_nModelIndex != 460) {
                return true;
            }
            if (Field<int16>(vehicle, 0x32) == 432) {
                return true;
            }
            if (!CWorld::GetIsLineOfSightClear(
                    EntityPos(pTargetEntity), Cams[ActiveCam].Source,
                    true, false, false, false, false, false, false)) {
                return true;
            }
        }
        if (static_cast<uint32>(timeStarted) + 5000 <
            CTimer::m_snTimeInMilliseconds) {
            return true;
        }
        RwCameraSetNearClipPlane(Scene.camera, 0.15f);
        return false;
    }
    case 1:
    case 15:
    case 17: {
        if (elapsed > 15000.0f) {
            return true;
        }
        if (mode == 1 && VehicleType5Check(*this)) {
            return true;
        }
        if ((mode == 15 || mode == 17) &&
            !FindPlayerVehicle(-1, false)) {
            return false;
        }
        if (FixedSourceLOSBlocked(*this, delta)) {
            return true;
        }
        float dist = std::sqrt(delta.x * delta.x + delta.y * delta.y);
        float farDist = mode == 1 ? 40.0f : (mode == 15 ? 44.0f : 50.0f);
        float nearDist = mode == 17 ? 2.0f : (mode == 15 ? 3.0f : 4.5f);
        if (dist > farDist) {
            if (dist < nearDist) {
                return true;
            }
            return MovingAway(delta);
        }
        return dist < nearDist;
    }
    case 2: {
        if (elapsed > 15000.0f || VehicleType5Check(*this)) {
            return true;
        }
        if (FixedSourceLOSBlocked(*this, delta)) {
            return true;
        }
        float dist = std::sqrt(delta.x * delta.x + delta.y * delta.y);
        if (dist < 2.0f) {
            m_fNearClipScript = dist * 0.5f;
            m_bUseNearClipScript = true;
            return true;
        }
        if (dist > 29.0f && MovingAway(delta)) {
            return true;
        }
        RwCameraSetNearClipPlane(Scene.camera, 0.15f);
        return false;
    }
    case 3:
    case 5: {
        if (elapsed > 15000.0f) {
            return true;
        }
        if (mode == 5 && VehicleType5Check(*this)) {
            return true;
        }
        if (FixedSourceLOSBlocked(*this, delta)) {
            return true;
        }
        float dist = std::sqrt(delta.x * delta.x + delta.y * delta.y);
        float limit = mode == 3 ? 48.0f : 38.0f;
        if (dist > limit && MovingAway(delta)) {
            return true;
        }
        if (mode == 3) {
            RwCameraSetNearClipPlane(Scene.camera, 0.15f);
        }
        return false;
    }
    case 4:
    case 6:
        return static_cast<uint32>(timeStarted) + 3000 <
               CTimer::m_snTimeInMilliseconds;
    case 7: {
        if (CTimer::m_snTimeInMilliseconds <=
            static_cast<uint32>(timeStarted) + 2000) {
            return false;
        }
        CVehicle* vehicle = FindPlayerVehicle(-1, false);
        return !CEntity_GetIsOnScreen(vehicle);
    }
    case 8: {
        if (elapsed > 15000.0f || VehicleType5Check(*this)) {
            return true;
        }
        if (!CWorld::GetIsLineOfSightClear(
                EntityPos(pTargetEntity), Cams[ActiveCam].Source,
                true, false, false, false, false, false, false)) {
            return true;
        }
        if (static_cast<uint32>(timeStarted) + 1000 <
            CTimer::m_snTimeInMilliseconds) {
            return true;
        }
        m_fNearClipScript = 0.6f;
        m_bUseNearClipScript = true;
        return false;
    }
    case 16:
    case 18:
    case 19: {
        if (elapsed > 15000.0f) {
            return true;
        }
        if (mode == 16 && !FindPlayerVehicle(-1, false)) {
            return false;
        }
        if (FixedSourceLOSBlocked(*this, delta)) {
            return true;
        }
        float dist = mode == 18
                         ? Magnitude(delta)
                         : std::sqrt(delta.x * delta.x +
                                     delta.y * delta.y);
        float farDist = mode == 16 ? 50.0f : (mode == 18 ? 57.0f : 36.0f);
        if (dist > farDist) {
            return true;
        }
        float nearDist = mode == 16 ? 3.0f : (mode == 18 ? 1.0f : 2.0f);
        return dist < nearDist;
    }
    case 20:
        return !CCam_Process_DW_HeliChaseCam(&Cams[ActiveCam], false);
    case 21:
        return !CCam_Process_DW_CamManCam(&Cams[ActiveCam], false);
    case 22:
        return !CCam_Process_DW_BirdyCam(&Cams[ActiveCam], false);
    case 23:
        return !CCam_Process_DW_PlaneSpotterCam(&Cams[ActiveCam],
                                                false);
    case 24:
    case 25:
        TheCamera.m_bUseNearClipScript = false;
        return true;
    case 26:
        return !CCam_Process_DW_PlaneCam1(&Cams[ActiveCam], false);
    case 27:
        return !CCam_Process_DW_PlaneCam2(&Cams[ActiveCam], false);
    case 28:
        return !CCam_Process_DW_PlaneCam3(&Cams[ActiveCam], false);
    case 29:
        return static_cast<uint32>(timeStarted) + 5000 <
               CTimer::m_snTimeInMilliseconds;
    default:
        return false;
    }
}
// --- Update target entity ---

// 0x4BBEC0 (RegisterReference inlined in the original)
void CCamera::UpdateTargetEntity() {
    m_bPlayerWasOnBike = false;
    if (pTargetEntity && pTargetEntity->m_info.nType == 2 &&
        MagnitudeSqr(Field<CVector>(pTargetEntity, 0x68)) > 0.3f) {
        m_bPlayerWasOnBike = true;
    }
    bool pedState63 = false;
    if (WhoIsInControlOfTheCamera == 2 &&
        (m_iModeObbeCamIsInForCar == 7 ||
         m_iModeObbeCamIsInForCar == 8)) {
        pedState63 =
            Field<int32>(FindPlayerPed(-1), 0x54C) == 63;
        if (!FindPlayerVehicle(-1, false)) {
            SetTargetEntity(
                *this,
                reinterpret_cast<CEntity*>(FindPlayerPed(-1)));
            return;
        }
    }
    if ((pedState63 || m_bLookingAtPlayer) &&
        m_uiTransitionState == 0) {
        // fall through to retarget
    } else if (pTargetEntity && !m_bTargetJustBeenOnTrain) {
        return;
    }
    CVehicle* vehicle = FindPlayerVehicle(-1, false);
    if (!vehicle) {
        SetTargetEntity(
            *this, reinterpret_cast<CEntity*>(FindPlayerPed(-1)));
        return;
    }
    if (!CGameLogic_IsCoopGameGoingOn()) {
        CPed* ped = FindPlayerPed(-1);
        void* task = CTaskManager_GetSimplestActiveTask(
            static_cast<uint8*>(Field<void*>(ped, 0x538)) + 8);
        if (task) {
            // CTask::GetTaskType via vtable +0x28.
            using GetTaskType = int32 (*)(void*);
            GetTaskType getTaskType = Field<GetTaskType>(
                Field<void*>(task, 0x00), 0x28);
            if (getTaskType(task) == 1022) {
                SetTargetEntity(
                    *this, reinterpret_cast<CEntity*>(ped));
                return;
            }
        }
    }
    SetTargetEntity(*this, reinterpret_cast<CEntity*>(vehicle));
}
// --- Try to start a new cinema cam mode ---

namespace {
bool Type5Blocked(CCamera& camera) {
    CVehicle* vehicle = FindPlayerVehicle(-1, false);
    return vehicle && Field<int32>(vehicle, 0x734) == 5 &&
           camera.pTargetEntity->m_nModelIndex != 460;
}
bool LOSClear(const CVector& from, const CVector& to) {
    return CWorld::GetIsLineOfSightClear(from, to, true, false, false,
                                         false, false, false, false);
}
CVector SpeedDirection() {
    CVector speed = FindPlayerSpeed(-1);
    speed.z = 0.0f;
    speed.Normalise();
    return speed;
}
// Fixed-mode start shared by most cases; returns false when the
// camera source ends up under water.
bool StartFixed(CCamera& camera, const CVector& source) {
    camera.m_vecFixedModeSource = source;
    camera.m_vecFixedModeUpOffSet = CVector(0.0f, 0.0f, 0.0f);
    camera.m_bGarageFixedCamPositionSet = false;
    camera.TakeControl(FindPlayerEntity(-1), MODE_FIXED,
                       CCamera::TRANS_JUMP_CUT, 2);
    CVector camSource = TheCamera.Cams[TheCamera.ActiveCam].Source;
    float waterZ = 0.0f;
    if (CWaterLevel_GetWaterLevel(camSource.x, camSource.y,
                                  camSource.z, &waterZ, true,
                                  nullptr) &&
        camSource.z <= waterZ) {
        return false;
    }
    return true;
}
bool WaterCheck() {
    CVector camSource = TheCamera.Cams[TheCamera.ActiveCam].Source;
    float waterZ = 0.0f;
    if (CWaterLevel_GetWaterLevel(camSource.x, camSource.y,
                                  camSource.z, &waterZ, true,
                                  nullptr) &&
        camSource.z <= waterZ) {
        return false;
    }
    return true;
}
float GroundOrRoofZ(CVector& source, float height) {
    bool found = false;
    float z = CWorld::FindGroundZFor3DCoord(source.x, source.y,
                                            source.z + 5.0f, &found,
                                            nullptr);
    if (!found) {
        z = CWorld::FindRoofZFor3DCoord(source.x, source.y,
                                        source.z - 5.0f, &found);
        if (!found) {
            return source.z;
        }
    }
    return z + height;
}
bool DistCheck(const CVector& source, float farDist, float nearDist,
               bool checkSpeed) {
    CVector coors = FindPlayerCoors(-1);
    float dx = coors.x - source.x;
    float dy = coors.y - source.y;
    float dist = std::sqrt(dx * dx + dy * dy);
    if (dist > farDist) {
        if (dist < nearDist) {
            return false;
        }
        if (checkSpeed) {
            CVector speed = FindPlayerSpeed(-1);
            if (dx * speed.x + dy * speed.y > 0.0f) {
                return false;
            }
        }
        return true;
    }
    return dist >= nearDist;
}
} // namespace

// 0x4BD64C
bool CCamera::TryToStartNewCamMode(int32 mode) {
    CVector coors = FindPlayerCoors(-1);
    CVector source;
    switch (mode) {
    case 0: {
        CVehicle* vehicle = FindPlayerVehicle(-1, false);
        if (!vehicle || Type5Blocked(*this) ||
            Field<int16>(vehicle, 0x32) == 432) {
            return false;
        }
        CVector offset = Multiply3x3(
            *Field<CMatrix*>(vehicle, 0x18),
            CVector(-0.7f, -2.3f, 0.3f));
        source = EntityPos(vehicle) + offset;
        if (!LOSClear(EntityPos(vehicle), source)) {
            return false;
        }
        TakeControl(reinterpret_cast<CEntity*>(vehicle), 14,
                    TRANS_JUMP_CUT, 2);
        return true;
    }
    case 1:
    case 2:
    case 3:
    case 5: {
        if (mode != 3 && Type5Blocked(*this)) {
            return false;
        }
        CVector dir = SpeedDirection();
        float forward = mode == 1 ? 20.0f : (mode == 2 ? 16.0f : 30.0f);
        float side = mode == 1 ? 3.0f : (mode == 2 ? 2.5f : (mode == 3 ? 8.0f : -6.0f));
        source = coors + dir * forward +
                 CVector(dir.y * side, -dir.x * side, 0.0f);
        if (mode == 3) {
            source.z = coors.z + 16.0f;
        } else {
            float height = mode == 1 ? 1.5f : (mode == 2 ? 0.5f : 3.5f);
            source.z = GroundOrRoofZ(source, height);
        }
        if (!LOSClear(coors, source)) {
            return false;
        }
        if (mode == 1 && !DistCheck(source, 40.0f, 4.5f, true)) {
            return false;
        }
        if (mode == 2) {
            float dx = coors.x - source.x;
            float dy = coors.y - source.y;
            float dist = std::sqrt(dx * dx + dy * dy);
            if (dist < 2.0f) {
                return false;
            }
            if (dist > 29.0f) {
                CVector speed = FindPlayerSpeed(-1);
                if (dx * speed.x + dy * speed.y > 0.0f) {
                    return false;
                }
            }
        }
        bool started = StartFixed(*this, source);
        if (mode == 2 || mode == 3) {
            RwCameraSetNearClipPlane(Scene.camera, 0.15f);
        }
        return started;
    }
    case 6:
        TakeControl(FindPlayerEntity(-1), MODE_1STPERSON,
                    TRANS_JUMP_CUT, 2);
        return true;
    case 7:
    case 8: {
        CPed* ped = FindPlayerPed(-1);
        if (Field<int32>(Field<void*>(ped, 0x540), 0x2C) < 1) {
            return false;
        }
        CVehicle* playerVehicle = FindPlayerVehicle(-1, false);
        if (!playerVehicle || Type5Blocked(*this)) {
            return false;
        }
        void* pool = CPools_ms_pVehiclePool;
        int32 poolSize = Field<int32>(pool, 0x10);
        for (int32 i = poolSize - 1; i >= 0; --i) {
            if (Field<int8>(Field<uint8*>(pool, 0x08), i) < 0) {
                continue;
            }
            uint8* vehicle = Field<uint8*>(pool, 0x00) + i * 0xC68;
            if (Field<int32>(vehicle, 0x734) != 0 ||
                vehicle == reinterpret_cast<uint8*>(playerVehicle) ||
                !(Field<uint8>(vehicle, 0x568) & 0x1)) {
                continue;
            }
            if (mode == 7 &&
                (Field<uint8>(vehicle, 0x5A) & 0xF8) != 0x18) {
                continue;
            }
            CVector vehiclePos =
                EntityPos(reinterpret_cast<CEntity*>(vehicle));
            if (Magnitude(coors - vehiclePos) >= 30.0f) {
                continue;
            }
            CMatrix* playerMatrix =
                Field<CMatrix*>(playerVehicle, 0x18);
            float dot = (vehiclePos.y - coors.y) * playerMatrix->yy +
                        playerMatrix->xy * (vehiclePos.x - coors.x);
            if (dot >= 0.0f) {
                continue;
            }
            CMatrix* vehicleMatrix = Field<CMatrix*>(vehicle, 0x18);
            float facing = vehicleMatrix->yy * playerMatrix->yy +
                           playerMatrix->xy * vehicleMatrix->xy;
            if (facing <= 0.8f) {
                continue;
            }
            if (mode == 8) {
                CVector offset = Multiply3x3(
                    *vehicleMatrix, CVector(-0.7f, -2.3f, 0.3f));
                source = vehiclePos + offset;
                if (!LOSClear(vehiclePos, source)) {
                    return false;
                }
                TakeControl(reinterpret_cast<CEntity*>(vehicle), 14,
                            TRANS_JUMP_CUT, 2);
            } else {
                TakeControl(reinterpret_cast<CEntity*>(vehicle),
                            MODE_CAM_ON_A_STRING, TRANS_JUMP_CUT, 2);
            }
            return WaterCheck();
        }
        return false;
    }
    case 15:
    case 16:
    case 17:
    case 18:
    case 19: {
        if (!FindPlayerVehicle(-1, false)) {
            return false;
        }
        CVector dir = SpeedDirection();
        if (mode == 15) {
            source = coors + dir * 34.0f;
            source.z = coors.z + 0.5f;
            if (Field<int32>(FindPlayerVehicle(-1, false), 0x734) ==
                5) {
                source.z += 1.0f;
            }
        } else {
            float angleOffset = mode == 16   ? 1.0471976f
                                : mode == 17 ? 3.3161259f
                                : mode == 18 ? 2.5307274f
                                             : 0.4886922f;
            float angle =
                CGeneral::GetATanOfXY(dir.x, dir.y) + angleOffset;
            CVector rotated(dir.x + std::cos(angle),
                            dir.y + std::sin(angle), 0.0f);
            rotated.Normalise();
            float forward = mode == 16 ? 30.0f
                            : mode == 17 ? 25.0f
                            : mode == 18 ? 15.0f
                                         : 12.5f;
            source = coors + rotated * forward;
            if (mode == 16) {
                source.z = coors.z - 5.5f;
            } else if (mode == 17) {
                source.z = coors.z - 1.0f;
            } else {
                bool seaplane =
                    Field<int32>(FindPlayerVehicle(-1, false),
                                 0x734) == 5;
                source.z = coors.z + (mode == 18
                                          ? (seaplane ? 23.0f : -23.0f)
                                          : (seaplane ? 4.0f : -1.0f));
            }
            if (mode == 16 || mode == 17) {
                bool found = false;
                float roofZ = CWorld::FindRoofZFor3DCoord(
                    source.x, source.y, source.z, &found);
                if (found) {
                    source.z = roofZ + 0.5f;
                } else {
                    float waterZ = 0.0f;
                    if (CWaterLevel_GetWaterLevelNoWaves(
                            source.x, source.y, source.z, &waterZ,
                            nullptr, nullptr)) {
                        float minHeight =
                            Field<int32>(FindPlayerVehicle(-1, false),
                                         0x734) == 5
                                ? fSeaplaneMinHeightAboveWater
                                : fHeliMinHeightAboveWater;
                        if (source.z < waterZ + minHeight) {
                            source.z = waterZ + minHeight;
                        }
                    }
                }
            } else {
                bool found = false;
                float groundZ = CWorld::FindGroundZFor3DCoord(
                    source.x, source.y, source.z, &found, nullptr);
                if (groundZ == 1.0f) {
                    if (source.z < 1.0f) {
                        source.z = 1.5f;
                    }
                } else {
                    float waterZ = 0.0f;
                    if (CWaterLevel_GetWaterLevelNoWaves(
                            source.x, source.y, source.z, &waterZ,
                            nullptr, nullptr)) {
                        float minHeight =
                            Field<int32>(FindPlayerVehicle(-1, false),
                                         0x734) == 5
                                ? fSeaplaneMinHeightAboveWater
                                : fHeliMinHeightAboveWater;
                        if (source.z < waterZ + minHeight) {
                            source.z = waterZ + minHeight;
                        }
                    }
                }
            }
        }
        if (!LOSClear(coors, source)) {
            return false;
        }
        float dist = Magnitude(coors - source);
        if (mode == 15) {
            if (dist > 44.0f) {
                if (dist < 3.0f) {
                    return false;
                }
                CVector speed = FindPlayerSpeed(-1);
                float dx = coors.x - source.x;
                float dy = coors.y - source.y;
                if (dx * speed.x + dy * speed.y > 0.0f) {
                    return false;
                }
            } else if (dist < 3.0f) {
                return false;
            }
        } else if (mode == 16) {
            if (dist > 50.0f || dist < 3.0f) {
                return false;
            }
        } else if (mode == 17) {
            if (dist > 50.0f) {
                if (dist < 2.0f) {
                    return false;
                }
                CVector speed = FindPlayerSpeed(-1);
                float dx = coors.x - source.x;
                float dy = coors.y - source.y;
                if (dx * speed.x + dy * speed.y > 0.0f) {
                    return false;
                }
            } else if (dist < 2.0f) {
                return false;
            }
        } else if (mode == 18) {
            if (dist > 57.0f || dist < 1.0f) {
                return false;
            }
        } else {
            if (dist > 36.0f || dist < 2.0f) {
                return false;
            }
        }
        return StartFixed(*this, source);
    }
    case 20:
    case 21:
    case 22:
    case 23:
    case 26:
    case 27:
    case 28: {
        bool ok = false;
        int16 camMode = 0;
        switch (mode) {
        case 20:
            ok = CCam_Process_DW_HeliChaseCam(&Cams[ActiveCam],
                                              false);
            camMode = MODE_DW_HELI_CHASE;
            break;
        case 21:
            ok = CCam_Process_DW_CamManCam(&Cams[ActiveCam], false);
            camMode = MODE_DW_CAM_MAN;
            break;
        case 22:
            ok = CCam_Process_DW_BirdyCam(&Cams[ActiveCam], false);
            camMode = MODE_DW_BIRDY;
            break;
        case 23:
            ok = CCam_Process_DW_PlaneSpotterCam(&Cams[ActiveCam],
                                                  false);
            camMode = MODE_DW_PLANE_SPOTTER;
            break;
        case 26:
            ok = CCam_Process_DW_PlaneCam1(&Cams[ActiveCam], false);
            camMode = MODE_DW_PLANECAM1;
            break;
        case 27:
            ok = CCam_Process_DW_PlaneCam2(&Cams[ActiveCam], false);
            camMode = MODE_DW_PLANECAM2;
            break;
        default:
            ok = CCam_Process_DW_PlaneCam3(&Cams[ActiveCam], false);
            camMode = MODE_DW_PLANECAM3;
            break;
        }
        if (!ok) {
            return false;
        }
        TakeControl(FindPlayerEntity(-1), camMode, TRANS_JUMP_CUT, 2);
        return WaterCheck();
    }
    case 24:
    case 25:
        TheCamera.m_bUseNearClipScript = false;
        return false;
    case 29:
        TakeControl(FindPlayerEntity(-1), MODE_CAM_ON_A_STRING,
                    TRANS_JUMP_CUT, 2);
        return true;
    default:
        return false;
    }
}
// --- Process ---

namespace {
float WrapAngle(float angle) {
    while (angle >= 3.1415927f) {
        angle -= 6.2831855f;
    }
    while (angle < -3.1415927f) {
        angle += 6.2831855f;
    }
    return angle;
}
float InterFactor(float t, float fraction) {
    float ratio = fraction == 0.0f ? 0.0f : (fraction - t) / fraction;
    return 0.5f - std::cos(ratio * 3.1415927f) * 0.5f;
}
float InterFactor2(float t, float fraction, float catchUp) {
    float ratio = catchUp == 0.0f ? 1.0f : (t - fraction) / catchUp;
    return 0.5f - std::cos(ratio * 3.1415927f) * 0.5f;
}
} // namespace

// 0x4BAB78
void CCamera::Process() {
    ResetMadeInvisibleObjects();
    float fov = 1.0f;
    m_bJust_Switched = 0;
    m_RealPreviousCameraPosition = PlaceablePos(*this);
    if (m_bLookingAtPlayer || m_bTargetJustBeenOnTrain ||
        WhoIsInControlOfTheCamera == 2) {
        UpdateTargetEntity();
    }
    if (!pTargetEntity) {
        pTargetEntity =
            reinterpret_cast<CEntity*>(FindPlayerPed(-1));
        pTargetEntity->RegisterReference(&pTargetEntity);
    }
    for (int32 i = 0; i < 2; ++i) {
        CCam& cam = Cams[(ActiveCam & 1) ^ i];
        if (!cam.CamTargetEntity) {
            cam.CamTargetEntity = pTargetEntity;
            cam.CamTargetEntity->RegisterReference(
                &cam.CamTargetEntity);
        }
    }
    CamControl();
    TheCamera.ProcessScriptedCommands();
    ProcessFade();
    if (m_bMusicFading) {
        ProcessMusicFade();
    }
    ProcessWideScreenOn();
    RwCameraSetNearClipPlane(Scene.camera, 0.3f);
    CCam& cam = Cams[ActiveCam];
    float betaBefore = 0.0f;
    if (cam.Front.x != 0.0f || cam.Front.y != 0.0f) {
        betaBefore = CGeneral::GetATanOfXY(cam.Front.x, cam.Front.y);
    }
    cam.Process();
    float betaAfter = 0.0f;
    if (cam.Front.x != 0.0f || cam.Front.y != 0.0f) {
        betaAfter = CGeneral::GetATanOfXY(cam.Front.x, cam.Front.y);
    }
    if (m_uiTransitionState != 0 &&
        m_uiTransitionDuration + m_uiTimeTransitionStart <
            CTimer::m_snTimeInMilliseconds) {
        m_uiTransitionState = 0;
        m_vecDoingSpecialInterPolation = false;
        m_bWaitForInterpolToFinish = false;
    }
    if (m_bUseNearClipScript) {
        RwCameraSetNearClipPlane(Scene.camera, m_fNearClipScript);
    }
    if (std::fabs(WrapAngle(betaAfter - betaBefore)) > 0.3f) {
        m_bJust_Switched = 1;
    }
    bool vehicleTarget = cam.DirectionWasLooking != 3 &&
                         pTargetEntity->m_info.nType == 2;
    if (static_cast<float>(CTimer::m_snTimeInMilliseconds) <=
        m_shakeEndTime) {
        ProcessShake(static_cast<float>(
            CTimer::m_snTimeInMilliseconds));
    }
    CVector source;
    CVector front;
    CVector up;
    if (vehicleTarget || m_uiTransitionState == 0) {
        source = cam.Source;
        up = cam.Up;
        if (!m_bMoveCamToAvoidGeom) {
            front = cam.Front;
        } else {
            source += m_vecClearGeometryVec;
            front = cam.m_cvecTargetCoorsForFudgeInter - source;
            front.Normalise();
            CVector right = CrossProduct(front, up);
            right.Normalise();
            up = CrossProduct(right, front);
            up.Normalise();
        }
        fov = cam.FOV;
    } else {
        uint32 elapsed = CTimer::m_snTimeInMilliseconds -
                         m_uiTimeTransitionStart;
        if (elapsed > m_uiTransitionDuration) {
            elapsed = m_uiTransitionDuration;
        }
        float tTarget = std::min(
            static_cast<float>(elapsed) /
                static_cast<float>(
                    m_uiTransitionDurationTargetCoors),
            1.0f);
        float tSource = static_cast<float>(elapsed) /
                        static_cast<float>(m_uiTransitionDuration);
        CVector target;
        if (tTarget <= m_fFractionInterToStopMovingTarget) {
            float factor = InterFactor(
                tTarget, m_fFractionInterToStopMovingTarget);
            m_vecTargetWhenInterPol =
                m_cvecStartingTargetForInterPol +
                m_cvecTargetSpeedAtStartInter * factor;
            target = m_vecTargetWhenInterPol;
        } else {
            float factor = InterFactor2(
                tTarget, m_fFractionInterToStopMovingTarget,
                m_fFractionInterToStopCatchUpTarget);
            if (m_fFractionInterToStopMovingTarget == 0.0f) {
                m_vecTargetWhenInterPol =
                    m_cvecStartingTargetForInterPol;
            }
            target = m_vecTargetWhenInterPol +
                     (cam.m_cvecTargetCoorsForFudgeInter -
                      m_vecTargetWhenInterPol) *
                         factor;
        }
        if (tSource <= m_fFractionInterToStopMoving) {
            float factor =
                InterFactor(tSource, m_fFractionInterToStopMoving);
            m_vecSourceWhenInterPol =
                m_cvecStartingSourceForInterPol +
                m_cvecSourceSpeedAtStartInter * factor;
            source = m_vecSourceWhenInterPol;
            if (m_bLookingAtPlayer) {
                float dx = source.x - target.x;
                float dy = source.y - target.y;
                if (std::sqrt(dx * dx + dy * dy) < 1.3f) {
                    float angle = CGeneral::GetATanOfXY(dx, dy);
                    source.x = target.x + 1.3f * std::cos(angle);
                    source.y = target.y + 1.3f * std::sin(angle);
                    m_vecSourceWhenInterPol = source;
                }
            }
            m_vecUpWhenInterPol = m_cvecStartingUpForInterPol +
                                  m_cvecUpSpeedAtStartInter * factor;
            up = m_vecUpWhenInterPol;
            float interFov = m_fStartingFOVForInterPol +
                             m_fFOVSpeedAtStartInter * factor;
            m_fFOVWhenInterPol = interFov != 0.0f ? interFov : 1.0f;
            fov = m_fFOVWhenInterPol;
        } else if (tSource <= 1.0f) {
            float factor = InterFactor2(
                tSource, m_fFractionInterToStopMoving,
                m_fFractionInterToStopCatchUp);
            source = m_vecSourceWhenInterPol +
                     (cam.Source - m_vecSourceWhenInterPol) * factor;
            if (m_bLookingAtPlayer) {
                float dx = source.x - target.x;
                float dy = source.y - target.y;
                if (std::sqrt(dx * dx + dy * dy) < 1.3f) {
                    float angle = CGeneral::GetATanOfXY(dx, dy);
                    source.x = target.x + 1.3f * std::cos(angle);
                    source.y = target.y + 1.3f * std::sin(angle);
                }
            }
            fov = m_fFOVWhenInterPol +
                  (cam.FOV - m_fFOVWhenInterPol) * factor;
            up = m_vecUpWhenInterPol +
                 (cam.Up - m_vecUpWhenInterPol) * factor;
            WrapAngle(cam.Beta - m_fBetaWhenInterPol);
        } else {
            source = cam.Source;
            up = cam.Up;
            fov = cam.FOV;
        }
        SourceDuringInter = source;
        TargetDuringInter = target;
        UpDuringInter = up;
        FOVDuringInter = fov;
        CVector delta = source - target;
        float distXY =
            std::sqrt(delta.x * delta.x + delta.y * delta.y);
        m_fBetaDuringInterPol =
            CGeneral::GetATanOfXY(delta.x, delta.y);
        m_fAlphaDuringInterPol =
            CGeneral::GetATanOfXY(distXY, delta.z);
        front = target - source;
        front.Normalise();
        if (m_bLookingAtPlayer) {
            up = CVector(0.0f, 0.0f, 1.0f);
        }
        up.Normalise();
        if (cam.Mode == 1 || cam.Mode == MODE_TOP_DOWN_PED) {
            front.Normalise();
            CVector right(-1.0f, 0.0f, 0.0f);
            up = CrossProduct(right, front);
        } else {
            front.Normalise();
            up.Normalise();
            CVector right = CrossProduct(front, up);
            right.Normalise();
            up = CrossProduct(right, front);
        }
        up.Normalise();
        float alpha = CGeneral::GetATanOfXY(
            std::sqrt((source.x - target.x) *
                          (source.x - target.x) +
                      (source.y - target.y) *
                          (source.y - target.y)),
            source.z - target.z);
        float beta = CGeneral::GetATanOfXY(source.x - target.x,
                                           source.y - target.y);
        CCam_KeepTrackOfTheSpeed(&cam, source, target, up, alpha,
                                 beta, fov);
    }
    if (m_uiTransitionState != 0 && !m_bLookingAtVector &&
        m_bLookingAtPlayer && !CCullZones_CamStairsForPlayer() &&
        !m_bPlayerIsInGarage) {
        CColPoint colPoint;
        CEntity* entity = nullptr;
        if (CWorld::ProcessLineOfSight(
                EntityPos(pTargetEntity), source, colPoint,
                entity, true, false, false, true, false, true,
                true, false)) {
            source = colPoint.m_vecPosition;
            RwCameraSetNearClipPlane(Scene.camera, 0.05f);
        }
    }
    if (CMBlur_Drunkness > 0.0f) {
        float amount = CMBlur_Drunkness * -0.02f;
        float angle = DrunkRotation * 3.1415927f / 180.0f;
        source.x += std::cos(angle) * amount;
        source.z += std::sin(angle) * amount;
        up.Normalise();
        up.x += CMBlur_Drunkness * 0.05f * std::cos(angle);
        up.y += CMBlur_Drunkness * 0.05f * std::sin(angle);
        up.Normalise();
        front.Normalise();
        front.x += CMBlur_Drunkness * -0.1f * std::cos(angle);
        front.y += CMBlur_Drunkness * -0.1f * std::sin(angle);
        front.Normalise();
        CVector right = CrossProduct(front, up);
        right.Normalise();
        up = CrossProduct(right, front);
        up.Normalise();
        DrunkRotation += 5.0f;
    }
    MatrixAxisX(m_cameraMatrix) = CrossProduct(up, front);
    MatrixAxisY(m_cameraMatrix) = front;
    MatrixAxisZ(m_cameraMatrix) = up;
    MatrixPos(m_cameraMatrix) = source;
    float shakeForce = std::min(
        m_fCamShakeForce +
            -0.00028f * static_cast<float>(
                            CTimer::m_snTimeInMilliseconds -
                            m_uiCamShakeStart),
        2.0f);
    if (shakeForce <= 0.0f) {
        shakeForce = 0.0f;
    }
    int32 random = std::rand();
    float shakeAmount = shakeForce * 0.1f;
    MatrixPos(m_cameraMatrix).x +=
        static_cast<float>((random & 0xF) - 7) * shakeAmount;
    MatrixPos(m_cameraMatrix).y +=
        static_cast<float>(((random >> 4) & 0xF) - 7) * shakeAmount;
    MatrixPos(m_cameraMatrix).z +=
        static_cast<float>(((random >> 8) & 0xF) - 7) * shakeAmount;
    if (shakeAmount > 0.0f && m_BlurType != 1) {
        int32 alpha = static_cast<int32>(shakeForce * 255.0f) + 25;
        m_imotionBlurAddAlpha = alpha > 149 ? 150 : alpha;
    }
    static bool blurSet = false;
    if (cam.Mode == MODE_1STPERSON &&
        FindPlayerVehicle(-1, false) &&
        Field<CMatrix*>(FindPlayerVehicle(-1, false), 0x18)->zz <
            0.2f) {
        m_motionBlur = 240;
        blurSet = true;
        m_BlurRed = 255;
        m_BlurGreen = 255;
        m_BlurBlue = 255;
        m_BlurType = 1;
    } else if (blurSet) {
        blurSet = false;
    }
    CDraw_SetFOV(fov, m_WideScreenOn);
    CalculateDerivedValues(false, true);
    CopyCameraMatrixToRWCam(false);
    m_vecGameCamPos = MatrixPos(m_cameraMatrix);
    UpdateSoundDistances();
    float lodFactor =
        (!CCutsceneMgr_ms_running || CCutsceneMgr_ms_useLodMultiplier)
            ? 70.0f / CDraw_ms_fFOV
            : 1.0f;
    LODDistMultiplier =
        lodFactor * CRenderer_ms_lodDistScale * 0.8f;
    GenerationDistMultiplier = lodFactor * 0.875f;
    RwCameraSetFarClipPlane(
        Scene.camera,
        static_cast<float>(static_cast<int32>(
            Field<float>(Scene.camera, 0xAC) * 100.0f)) /
            100.0f);
    CDraw_ms_fNearClipZ = Field<float>(m_pRwCamera, 0xA8);
    CDraw_ms_fFarClipZ = Field<float>(m_pRwCamera, 0xAC);
    CVector previous = m_PreviousCameraPosition;
    if (m_bJustInitalised || m_bJust_Switched == 1) {
        previous = MatrixPos(m_cameraMatrix);
        m_PreviousCameraPosition = previous;
        m_bJustInitalised = false;
    }
    m_CameraSpeedSoFar +=
        Magnitude(MatrixPos(m_cameraMatrix) - previous);
    ++m_iNumFramesSoFar;
    if (m_iNumFramesSoFar == m_iWorkOutSpeedThisNumFrames) {
        m_CameraAverageSpeed =
            m_CameraSpeedSoFar /
            static_cast<float>(m_iNumFramesSoFar);
        m_CameraSpeedSoFar = 0.0f;
        m_iNumFramesSoFar = 0;
    }
    m_PreviousCameraPosition = MatrixPos(m_cameraMatrix);
    float heading = Orientation + 3.1415927f;
    if (cam.DirectionWasLooking != 3 &&
        cam.Mode != MODE_TOP_DOWN_PED) {
        cam.SourceBeforeLookBehind = cam.Source;
        Orientation = heading;
    }
    if (m_uiTransitionState != 0) {
        CCam& other = Cams[(ActiveCam & 1) ^ 1];
        if (other.CamTargetEntity && pTargetEntity &&
            pTargetEntity->m_info.nType == 3 &&
            other.CamTargetEntity->m_info.nType != 2 &&
            cam.Mode != MODE_TOP_DOWN_PED &&
            other.DirectionWasLooking != 3) {
            other.SourceBeforeLookBehind = cam.SourceBeforeLookBehind;
            Orientation = heading;
        }
    }
    m_bCameraJustRestored = false;
    m_bMoveCamToAvoidGeom = false;
    CVector pos = PlaceablePos(*this);
    CVector forward;
    if (!m_pMat) {
        float headingAngle = Field<float>(this, 0x14);
        forward = CVector(-std::sin(headingAngle),
                          std::cos(headingAngle), 0.0f);
    } else {
        forward = CVector(m_pMat->xy, m_pMat->yy, m_pMat->zy * 0.4f);
    }
    float checkZ = pos.z + forward.z;
    float waterZ = 0.0f;
    float underWaterness = 0.0f;
    if (CWaterLevel_GetWaterLevel(pos.x + 0.4f * forward.x,
                                  pos.y + 0.4f * forward.y, checkZ,
                                  &waterZ, true, nullptr) &&
        checkZ - 0.6f <= waterZ) {
        float depth = waterZ - checkZ;
        if (depth <= 0.0f) {
            depth = 0.0f;
        }
        CWeather_WaterDepth = depth;
        underWaterness = waterZ <= checkZ + 0.6f
                             ? (checkZ - (waterZ - 0.6f)) / -1.2f + 1.0f
                             : 1.0f;
    }
    CWeather_UnderWaterness = underWaterness;
}

// 0x4BC898
void CCamera::StoreValuesDuringInterPol(CVector& source,
                                        CVector& target,
                                        CVector& up, float& fov) {
    SourceDuringInter = source;
    TargetDuringInter = target;
    UpDuringInter = up;
    FOVDuringInter = fov;
    float dx = source.x - target.x;
    float dy = source.y - target.y;
    m_fBetaDuringInterPol = CGeneral::GetATanOfXY(dx, dy);
    m_fAlphaDuringInterPol = CGeneral::GetATanOfXY(
        std::sqrt(dx * dx + dy * dy), source.z - target.z);
}
// --- CamControl ---
// Main flow TERAMATI from 0x4B4C48. Garage/stairs fixed-camera
// placement and pinch-zoom thresholds are simplified
// (BELUM TERBUKTI in detail); mode selection, zoom smoothing,
// arrest/coop/script overrides and the transition decision
// follow the original structure.

namespace {
float SmoothZoom(float current, float target) {
    // batch67: coefficient 0.12, not 0.05. A/B
    // batch65/66 camera #3 CamControl, step 0.5,
    // target 0: smoothed 2.0 -> orig 1.94 and
    // smoothed 4.0 -> orig 3.94 (constant delta
    // 0.06 = 0.12f*0.5f bit-exact, not proportional);
    // rev 0.05 gave 1.975/3.975.
    float step = CTimer::ms_fTimeStep;
    if (target <= current) {
        float next = current - 0.12f * step;
        return target <= next ? next : target;
    }
    float next = current + 0.12f * step;
    return next <= target ? next : target;
}
} // namespace

// 0x4B4C48
void CCamera::CamControl() {
    static int32 reqMode = MODE_FOLLOWPED;
    static int32 lastPedState = 0;
    static bool previouslyArrested = false;
    static bool pickedArrestMode = false;
    static float pedClicks = 0.0f;
    static float carClicks = 0.0f;

    m_bObbeCinematicPedCamOn = false;
    m_bObbeCinematicCarCamOn = false;
    m_bUseSpecialFovTrain = false;
    m_bUseTransitionBeta = false;
    m_bPlayerIsInGarage = false;
    m_bTargetJustCameOffTrain = false;
    m_bInATunnelAndABigVehicle = false;
    if (!Cams[ActiveCam].CamTargetEntity && !pTargetEntity) {
        pTargetEntity = reinterpret_cast<CEntity*>(
            CWorld::Players[CWorld::PlayerInFocus].pPed);
        pTargetEntity->RegisterReference(&pTargetEntity);
    }
    m_iZoneCullFrameNumWereAt =
        m_iZoneCullFrameNumWereAt < m_iCheckCullZoneThisNumFrames
            ? m_iZoneCullFrameNumWereAt + 1
            : 1;
    m_bCullZoneChecksOn =
        m_iZoneCullFrameNumWereAt == m_iCheckCullZoneThisNumFrames;
    if (m_bCullZoneChecksOn) {
        m_bFailedCullZoneTestPreviously =
            CCullZones_CamCloseInForPlayer();
    }
    void* pad = currentPad ? currentPad : CPad::GetPad(0);
    bool padDisabled = Field<uint8>(pad, 0x11E) != 0;
    if (!padDisabled && m_bLookingAtPlayer) {
        Field<uint16>(pad, 0x110) &= 0xFFFE;
        CPed* ped = FindPlayerPed(-1);
        Field<uint64>(ped, 0x28) |= 0x80;
    }
    bool paused = CTimer::m_CodePause || CTimer::m_UserPause ||
                  m_bIdleOn;
    if (paused) {
        return;
    }
    if (m_bTargetJustBeenOnTrain &&
        (pTargetEntity->m_info.nType != 2 ||
         Field<int32>(pTargetEntity, 0x734) != 6)) {
        Restore();
        m_bTargetJustBeenOnTrain = false;
        m_bTargetJustCameOffTrain = true;
        m_bWantsToSwitchWidescreenOff = m_WideScreenOn;
    }
    uint32 targetType = pTargetEntity->m_info.nType;
    bool fixedCam = false;
    if (targetType == 3) {
        CPed* ped = reinterpret_cast<CPed*>(pTargetEntity);
        if (!m_WideScreenOn && !m_bFailedCullZoneTestPreviously &&
            (m_bLookingAtPlayer ||
             WhoIsInControlOfTheCamera == 2) &&
            !CGameLogic_IsCoopGameGoingOn() && CPed_IsAlive(ped) &&
            !Using1stPersonWeaponMode()) {
            if (m_nPedZoom >= 4) {
                m_nPedZoom = 1;
            } else if (m_nPedZoom < 1) {
                m_nPedZoom = 3;
            }
            if (CHID_GetInputType() == 2) {
                if (CHID_IsReleased(9)) {
                    pedClicks += CHID_GetMappingWeight(9);
                    if (pedClicks >= 1.0f) {
                        --m_nPedZoom;
                        pedClicks = 0.0f;
                    }
                }
                if (CHID_IsReleased(10)) {
                    pedClicks -= CHID_GetMappingWeight(10);
                    if (pedClicks <= -1.0f) {
                        m_nPedZoom = std::min(m_nPedZoom + 1, 3);
                        pedClicks = 0.0f;
                    }
                }
            }
            if (CTouchInterface_IsPinchZooming(0xAF, nullptr, 1) &&
                CHID_Implements(9) && CHID_GetInputType() == 1) {
                m_nPedZoom = m_nPedZoom % 3 + 1;
            }
        }
        reqMode = MODE_FOLLOWPED;
        CCam& cam = Cams[ActiveCam];
        float zoomBase = m_nPedZoom == 3
                             ? cam.m_fTargetZoomGroundThree
                             : (m_nPedZoom == 1
                                    ? cam.m_fTargetZoomGroundOne
                                    : cam.m_fTargetZoomGroundTwo);
        m_fPedZoomBase = zoomBase;
        float target = m_bUseScriptZoomValuePed
                           ? m_fPedZoomValueScript
                           : (m_bFailedCullZoneTestPreviously
                                  ? 0.5f
                                  : zoomBase);
        m_fPedZoomSmoothed = SmoothZoom(m_fPedZoomSmoothed, target);
        // Buffered height smoothing (cam+0x38/0x3C in original).
        float wanted = (m_bFailedCullZoneTestPreviously ? -0.5f
                                                        : 0.0f);
        float buffered = cam.m_fCloseInPedHeightOffset;
        float speed = cam.m_fCloseInPedHeightOffsetSpeed;
        float delta = (wanted - buffered) * 0.1f - speed;
        speed += CTimer::ms_fTimeStep * std::fabs(delta) * 0.05f *
                 (delta <= 0.0f ? -1.0f : 1.0f);
        if ((wanted - buffered) * 0.1f < 0.0f &&
            speed < (wanted - buffered) * 0.1f) {
            speed = (wanted - buffered) * 0.1f;
        }
        cam.m_fCloseInPedHeightOffsetSpeed = speed;
        cam.m_fCloseInPedHeightOffset =
            buffered +
            std::min(CTimer::ms_fTimeStep, 10.0f) * speed;
        bool stairs = CCullZones_CamStairsForPlayer();
        bool garageZone =
            CGarages_IsPointInAGarageCameraZone(EntityPos(ped));
        if ((stairs || garageZone) && m_bLookingAtPlayer &&
            !m_bGarageFixedCamPositionSet &&
            !CGarages_CameraShouldBeOutside()) {
            // Simplified placement (BELUM TERBUKTI): fixed cam at
            // the garage centre or behind the ped.
            if (pToGarageWeAreIn) {
                m_vecFixedModeSource = CVector(
                    (Field<float>(pToGarageWeAreIn, 0x28) +
                     Field<float>(pToGarageWeAreIn, 0x2C)) *
                        0.5f,
                    (Field<float>(pToGarageWeAreIn, 0x30) +
                     Field<float>(pToGarageWeAreIn, 0x34)) *
                        0.5f,
                    EntityPos(ped).z + 2.0f);
            } else {
                m_vecFixedModeSource =
                    EntityPos(ped) + CVector(4.0f, 4.0f, 2.0f);
            }
            m_vecFixedModeUpOffSet = CVector(0.0f, 0.0f, 0.0f);
            reqMode = MODE_FIXED;
            fixedCam = true;
        }
    }
    // Weapon mode overrides (both HID instances in original).
    for (int32 instance = 0; instance < 2; ++instance) {
        CHID_currentInstanceIndex = instance;
        CPed* ped = FindPlayerPed(-1);
        int16 weaponMode = PlayerWeaponMode.Mode;
        if (weaponMode >= 45 && weaponMode <= 65 && ped &&
            !Field<void*>(ped, 0x150)) {
            PlayerWeaponMode.Mode = MODE_NONE;
            if (Field<int32>(ped, 0x54C) == 12) {
                CPed_SetPedState(ped, 1);
            }
        }
    }
    CHID_currentInstanceIndex = 0;
    if (m_PlayerMode.Mode != MODE_NONE) {
        reqMode = m_PlayerMode.Mode;
    }
    if (PlayerWeaponMode.Mode != MODE_NONE && !fixedCam) {
        uint32 weaponMode =
            static_cast<uint16>(PlayerWeaponMode.Mode);
        if (ModeIn(weaponMode, 0x8600400000180ULL)) {
            reqMode = PlayerWeaponMode.Mode;
        } else if (targetType == 3) {
            reqMode = PlayerWeaponMode.Mode;
            if (reqMode == MODE_FIGHT_CAM) {
                reqMode = MODE_FOLLOWPED;
            }
        }
    }
    if (targetType == 2) {
        CVehicle* vehicle =
            reinterpret_cast<CVehicle*>(pTargetEntity);
        int32 vehicleType = Field<int32>(vehicle, 0x734);
        if (vehicleType == 5 && Field<int16>(vehicle, 0x32) != 460) {
            vehicleType = 0;
        }
        if ((m_bLookingAtPlayer ||
             WhoIsInControlOfTheCamera == 2) &&
            !CGameLogic_IsCoopGameGoingOn()) {
            if (CHID_GetInputType() == 2) {
                if (CHID_IsReleased(9)) {
                    carClicks += CHID_GetMappingWeight(9);
                    if (carClicks >= 1.0f) {
                        --m_nCarZoom;
                        carClicks = 0.0f;
                    }
                }
                if (CHID_IsReleased(10)) {
                    carClicks -= CHID_GetMappingWeight(10);
                    if (carClicks <= -1.0f) {
                        ++m_nCarZoom;
                        carClicks = 0.0f;
                    }
                }
            }
            if (m_nCarZoom < 0) {
                m_nCarZoom = 3;
            } else if (m_nCarZoom > 3) {
                m_nCarZoom = 0;
            }
        }
        if (vehicleType == 0) {
            bool garageZone = CGarages_IsPointInAGarageCameraZone(
                EntityPos(vehicle));
            if (garageZone && m_bLookingAtPlayer &&
                !m_bGarageFixedCamPositionSet &&
                pToGarageWeAreIn) {
                m_vecFixedModeSource = CVector(
                    (Field<float>(pToGarageWeAreIn, 0x28) +
                     Field<float>(pToGarageWeAreIn, 0x2C)) *
                        0.5f,
                    (Field<float>(pToGarageWeAreIn, 0x30) +
                     Field<float>(pToGarageWeAreIn, 0x34)) *
                        0.5f,
                    EntityPos(vehicle).z + 2.0f);
                m_vecFixedModeUpOffSet = CVector(0.0f, 0.0f, 0.0f);
                reqMode = MODE_FIXED;
                fixedCam = true;
            } else {
                reqMode = MODE_CAM_ON_A_STRING;
            }
        } else if (vehicleType == 5) {
            reqMode = 22;
        } else if (vehicleType == 9) {
            reqMode = MODE_CAM_ON_A_STRING;
        } else if (vehicleType >= 1 && vehicleType <= 5) {
            reqMode = MODE_1STPERSON;
        } else {
            reqMode = MODE_CAM_ON_A_STRING;
        }
        if (m_nCarZoom == 0 && !fixedCam) {
            reqMode = MODE_1STPERSON;
        }
    }
    // Coop / arrest overrides.
    if (CGameLogic_IsCoopGameGoingOn()) {
        reqMode = m_ModeForTwoPlayersNotBothInCar;
    }
    CPed* playerPed = FindPlayerPed(-1);
    int32 pedState = playerPed ? Field<int32>(playerPed, 0x54C) : 0;
    if (pedState == 63) {
        if (lastPedState != 63) {
            pickedArrestMode = true;
        }
        reqMode = pickedArrestMode ? 32 : MODE_NONE;
        previouslyArrested = true;
    } else if (previouslyArrested) {
        previouslyArrested = false;
    }
    lastPedState = pedState;
    // Script control.
    if (WhoIsInControlOfTheCamera == 2 || m_bStartInterScript) {
        if (m_iTypeOfSwitch == TRANS_JUMP_CUT) {
            reqMode = m_iModeToGoTo;
            Cams[ActiveCam].Mode = static_cast<int16>(reqMode);
            if (Cams[ActiveCam].CamTargetEntity) {
                Cams[ActiveCam].CamTargetEntity->CleanUpOldReference(
                    &Cams[ActiveCam].CamTargetEntity);
            }
            Cams[ActiveCam].CamTargetEntity = pTargetEntity;
            Cams[ActiveCam].CamTargetEntity->RegisterReference(
                &Cams[ActiveCam].CamTargetEntity);
            m_bStartInterScript = false;
            return;
        }
        if (m_iTypeOfSwitch == TRANS_INTERPOLATION) {
            reqMode = m_iModeToGoTo;
        }
    }
    // Cinema (Obbe) cams when script asks for mode 29/30-ish.
    if (WhoIsInControlOfTheCamera == 2 && reqMode == 29) {
        int32 vehicleType =
            targetType == 2
                ? Field<int32>(pTargetEntity, 0x734)
                : -1;
        switch (vehicleType) {
        case 4:
            ProcessObbeCinemaCameraHeli();
            break;
        case 6:
            ProcessObbeCinemaCameraTrain();
            break;
        case 5:
            ProcessObbeCinemaCameraBoat();
            break;
        case 3:
            ProcessObbeCinemaCameraPlane();
            break;
        default:
            ProcessObbeCinemaCameraCar();
            break;
        }
        return;
    }
    int16 currentMode = Cams[ActiveCam].Mode;
    if (reqMode != currentMode) {
        if (m_bWaitForInterpolToFinish &&
            m_uiTransitionState != 0) {
            return;
        }
        // batch67 INFERENSI: A/B batch66 camera #3
        // CamControl log identical, only fab words
        // +0xd8 (SmoothZoom, fixed above) and
        // +0x370 = Cams[0].CamTargetEntity differed
        // (orig pointer, rev 0). StartTransition is
        // a recorded sink in that test, so the plain
        // assignment (no RegisterReference sink in
        // the log) is in CamControl itself on the
        // transition path.
        Cams[ActiveCam].CamTargetEntity = pTargetEntity;
        StartTransition(static_cast<int16>(reqMode));
    }
    if (m_bRestoreByJumpCut) {
        RestoreWithJumpCut();
        m_bRestoreByJumpCut = false;
    }
}
