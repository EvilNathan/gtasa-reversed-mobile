// Host tests for Boat.cpp (CBoat, 25 ledger symbols).
// Externals are weak inert stubs at the front (real reversed
// classes win when linked); only pure-logic paths are
// exercised. Boats are raw zeroed storage with the real
// CBoat vtable installed, so no ctor externals run (except
// the explicit ctor test, whose externals are stubbed).
#include <cmath>
#include <cstdio>
#include <cstring>

#include "../source/game/Vehicles/Boat.h"

#define WEAK __attribute__((weak))

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

extern char BoatVtable[] asm("_ZTV5CBoat");
extern char VehiclePoolPtr[] asm("_ZN6CPools15ms_pVehiclePoolE");
extern void* gpWaterTex asm("gpWaterTex");
extern float PlaneMinPropSpeed asm("_ZN6CPlane20PLANE_MIN_PROP_SPEEDE");
extern float PlaneStdPropSpeed asm("_ZN6CPlane20PLANE_STD_PROP_SPEEDE");
extern float PlaneMaxPropSpeed asm("_ZN6CPlane20PLANE_MAX_PROP_SPEEDE");
extern float PlaneRocPropSpeed asm("_ZN6CPlane20PLANE_ROC_PROP_SPEEDE");

template <typename T>
T& At(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

// Recording / behavioural stubs.
static int32 renderStates[32];
static intptr_t renderValues[32];
static int32 renderStateCount = 0;
WEAK long boat_stub_render_state(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
WEAK long boat_stub_render_state(int32 state, void* value) {
    if (renderStateCount < 32) {
        renderStates[renderStateCount] = state;
        renderValues[renderStateCount] =
            reinterpret_cast<intptr_t>(value);
        ++renderStateCount;
    }
    return 0;
}
alignas(16) static char padStorage[4096];
static int16 padBrake = 0, padAccel = 0, padSteer = 0;
WEAK void* boat_stub_get_pad(int32) asm("_ZN4CPad6GetPadEi");
WEAK void* boat_stub_get_pad(int32) { return padStorage; }
WEAK int32 boat_stub_brake(void*) asm("_ZN4CPad8GetBrakeEv");
WEAK int32 boat_stub_brake(void*) { return padBrake; }
WEAK int32 boat_stub_accel(void*) asm("_ZN4CPad13GetAccelerateEv");
WEAK int32 boat_stub_accel(void*) { return padAccel; }
WEAK int32 boat_stub_steer(void*)
    asm("_ZN4CPad20GetSteeringLeftRightEv");
WEAK int32 boat_stub_steer(void*) { return padSteer; }
WEAK float boat_stub_new_steering(void* self)
    asm("_ZN8CVehicle17GetNewSteeringAmtEv");
WEAK float boat_stub_new_steering(void* self) {
    return At<float>(self, 0x730); // fSteer, as the real body
}
alignas(16) static char playerPedStorage[8192];
alignas(16) static char talkChainStorage[256];
WEAK void* boat_stub_find_ped(int32) asm("_Z13FindPlayerPedi");
WEAK void* boat_stub_find_ped(int32) { return playerPedStorage; }
static void* playerVehicle = nullptr;
WEAK void* boat_stub_find_vehicle(int32, bool)
    asm("_Z17FindPlayerVehicleib");
WEAK void* boat_stub_find_vehicle(int32, bool) {
    return playerVehicle;
}
WEAK void* boat_stub_im3d_transform(void*, uint32, void*, uint32)
    asm("_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj");
WEAK void* boat_stub_im3d_transform(void* v, uint32, void*, uint32) {
    return v;
}
static int32 worldAddCount = 0, worldRemoveCount = 0;
WEAK void boat_stub_world_add(void*) asm("_ZN6CWorld3AddEP7CEntity");
WEAK void boat_stub_world_add(void*) { ++worldAddCount; }
WEAK void boat_stub_world_remove(void*)
    asm("_ZN6CWorld6RemoveEP7CEntity");
WEAK void boat_stub_world_remove(void*) { ++worldRemoveCount; }
static int32 fxKillCount = 0;
WEAK void boat_stub_fx_kill(void*) asm("_ZN10FxSystem_c4KillEv");
WEAK void boat_stub_fx_kill(void*) { ++fxKillCount; }
WEAK int32 boat_stub_fx_status(void*)
    asm("_ZN10FxSystem_c13GetPlayStatusEv");
WEAK int32 boat_stub_fx_status(void*) { return 1; }
static tBoatHandlingData boatHandlingStub;
static tFlyingHandlingData flyingHandlingStub;
WEAK void* boat_stub_boat_ptr(void*, uint8)
    asm("_ZN16cHandlingDataMgr14GetBoatPointerEh");
WEAK void* boat_stub_boat_ptr(void*, uint8) {
    return &boatHandlingStub;
}
WEAK void* boat_stub_flying_ptr(void*, uint8)
    asm("_ZN16cHandlingDataMgr16GetFlyingPointerEh");
WEAK void* boat_stub_flying_ptr(void*, uint8) {
    return &flyingHandlingStub;
}
WEAK void boat_stub_set_model(void* self, uint32 index)
    asm("_ZN8CVehicle13SetModelIndexEj");
WEAK void boat_stub_set_model(void* self, uint32 index) {
    At<int16>(self, 0x32) = static_cast<int16>(index);
}
WEAK void boat_stub_vehicle_ctor(void*, uint8)
    asm("_ZN8CVehicleC2Eh");
WEAK void boat_stub_vehicle_ctor(void*, uint8) {}
WEAK void boat_stub_vehicle_dtor(void*) asm("_ZN8CVehicleD2Ev");
WEAK void boat_stub_vehicle_dtor(void*) {}
static int32 explosionCount = 0;
WEAK long boat_stub_explosion() asm(
    "_ZN10CExplosion12AddExplosionEP7CEntityS1_14eExplosionType"
    "7CVectorjhfh");
WEAK long boat_stub_explosion() { ++explosionCount; return 0; }
static int32 componentRotationCount = 0;
WEAK long boat_stub_component_rotation()
    asm("_ZN8CVehicle20SetComponentRotationEP7RwFrameifb");
WEAK long boat_stub_component_rotation() {
    ++componentRotationCount;
    return 0;
}

WEAK alignas(16) char boat_stub_1[16384] asm("TheCamera");
WEAK long boat_stub_2() asm("_Z11Multiply3x3RK7CMatrixRK7CVector");
WEAK long boat_stub_2() { return 0; }
WEAK long boat_stub_3() asm("_Z13RpAtomicCloneP8RpAtomic");
WEAK long boat_stub_3() { return 0; }
WEAK long boat_stub_4() asm("_Z13RwFrameCreatev");
WEAK long boat_stub_4() { return 0; }
WEAK long boat_stub_5() asm("_Z13RwFrameGetLTMP7RwFrame");
WEAK long boat_stub_5() { return 0; }
WEAK long boat_stub_6() asm("_Z14GetFirstObjectP7RwFrame");
WEAK long boat_stub_6() { return 0; }
WEAK long boat_stub_7() asm("_Z14RwMatrixUpdateP11RwMatrixTag");
WEAK long boat_stub_7() { return 0; }
WEAK long boat_stub_8() asm("_Z16RpAtomicSetFrameP8RpAtomicP7RwFrame");
WEAK long boat_stub_8() { return 0; }
WEAK long boat_stub_9() asm("_Z19GetEventGlobalGroupv");
WEAK long boat_stub_9() { return 0; }
WEAK long boat_stub_10() asm("_Z20RwFrameForAllObjectsP7RwFramePFP8RwObjectS2_PvES3_");
WEAK long boat_stub_10() { return 0; }
WEAK long boat_stub_11() asm("_Z21GetBoatAtomicObjectCBP8RwObjectPv");
WEAK long boat_stub_11() { return 0; }
WEAK long boat_stub_12() asm("_Z24GetCurrentAtomicObjectCBP8RwObjectPv");
WEAK long boat_stub_12() { return 0; }
WEAK long boat_stub_13() asm("_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti");
WEAK long boat_stub_13() { return 0; }
WEAK long boat_stub_14() asm("_Z37FindPlayerCentreOfWorld_NoSniperShifti");
WEAK long boat_stub_14() { return 0; }
WEAK long boat_stub_15() asm("_Z9RwIm3DEndv");
WEAK long boat_stub_15() { return 0; }
WEAK alignas(16) char boat_stub_16[16384] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
WEAK long boat_stub_17() asm("_ZN10FxSystem_c12SetConstTimeEhf");
WEAK long boat_stub_17() { return 0; }
WEAK long boat_stub_18() asm("_ZN10FxSystem_c16CopyParentMatrixEv");
WEAK long boat_stub_18() { return 0; }
WEAK long boat_stub_19() asm("_ZN10FxSystem_c17SetLocalParticlesEh");
WEAK long boat_stub_19() { return 0; }
WEAK long boat_stub_20() asm("_ZN10FxSystem_c4PlayEv");
WEAK long boat_stub_20() { return 0; }
WEAK long boat_stub_21() asm("_ZN10FxSystem_c4StopEv");
WEAK long boat_stub_21() { return 0; }
WEAK long boat_stub_22() asm("_ZN10FxSystem_c9SetMatrixEP11RwMatrixTag");
WEAK long boat_stub_22() { return 0; }
WEAK long boat_stub_23() asm("_ZN11CEventGroup3AddER6CEventb");
WEAK long boat_stub_23() { return 0; }
WEAK long boat_stub_24() asm("_ZN11FxManager_c14CreateFxSystemEPcP5RwV3dP11RwMatrixTagh");
WEAK long boat_stub_24() { return 0; }
WEAK long boat_stub_25() asm("_ZN15CClumpModelInfo14FillFrameArrayEP7RpClumpPP7RwFrame");
WEAK long boat_stub_25() { return 0; }
WEAK long boat_stub_26() asm("_ZN17CVehicleModelInfo19ChooseVehicleColourERhS0_S0_S0_i");
WEAK long boat_stub_26() { return 0; }
WEAK long boat_stub_27() asm("_ZN18CVisibilityPlugins23SetAtomicRenderCallbackEP8RpAtomicPFS1_S1_E");
WEAK long boat_stub_27() { return 0; }
WEAK long boat_stub_28() asm("_ZN18CVisibilityPlugins25SetClumpForAllAtomicsFlagEP7RpClumpi");
WEAK long boat_stub_28() { return 0; }
WEAK long boat_stub_29() asm("_ZN19CEventVehicleOnFireC1EP8CVehicle");
WEAK long boat_stub_29() { return 0; }
WEAK long boat_stub_30() asm("_ZN19CEventVehicleOnFireD1Ev");
WEAK long boat_stub_30() { return 0; }
WEAK long boat_stub_31() asm("_ZN21CAEVehicleAudioEntity10InitialiseEP7CEntity");
WEAK long boat_stub_31() { return 0; }
WEAK long boat_stub_32() asm("_ZN21CAEVehicleAudioEntity7ServiceEv");
WEAK long boat_stub_32() { return 0; }
WEAK long boat_stub_33() asm("_ZN21CAEVehicleAudioEntity9TerminateEv");
WEAK long boat_stub_33() { return 0; }
WEAK long boat_stub_34() asm("_ZN4CPed3SayEtjfhhh");
WEAK long boat_stub_34() { return 0; }
WEAK long boat_stub_35() asm("_ZN5CDoor7ProcessEP8CVehicleR7CVectorS3_S3_");
WEAK long boat_stub_35() { return 0; }
WEAK long boat_stub_36() asm("_ZN6CCarAI11UpdateCarAIEP8CVehicle");
WEAK long boat_stub_36() { return 0; }
WEAK alignas(16) char boat_stub_37[1024] asm("_ZN6CCheat15m_aCheatsActiveE");
WEAK alignas(16) char boat_stub_38[64] asm("_ZN6CPlane20PLANE_MAX_PROP_SPEEDE");
WEAK alignas(16) char boat_stub_39[64] asm("_ZN6CPlane20PLANE_MIN_PROP_SPEEDE");
WEAK alignas(16) char boat_stub_40[64] asm("_ZN6CPlane20PLANE_ROC_PROP_SPEEDE");
WEAK alignas(16) char boat_stub_41[64] asm("_ZN6CPlane20PLANE_STD_PROP_SPEEDE");
WEAK alignas(16) char boat_stub_42[64] asm("_ZN6CPools15ms_pVehiclePoolE");
WEAK alignas(16) char boat_stub_43[64] asm("_ZN6CTimer12ms_fTimeStepE");
WEAK alignas(16) char boat_stub_44[64] asm("_ZN6CTimer22m_snTimeInMillisecondsE");
WEAK long boat_stub_45() asm("_ZN7CCamera8CamShakeEffff");
WEAK long boat_stub_45() { return 0; }
WEAK long boat_stub_46() asm("_ZN7CDarkel26RegisterCarBlownUpByPlayerEP8CVehiclei");
WEAK long boat_stub_46() { return 0; }
WEAK long boat_stub_47() asm("_ZN7CEntity11SetIsStaticEb");
WEAK long boat_stub_47() { return 0; }
WEAK long boat_stub_48() asm("_ZN7CEntity14CreateRwObjectEv");
WEAK long boat_stub_48() { return 0; }
WEAK long boat_stub_49() asm("_ZN7CEntity16AttachToRwObjectEP8RwObjectb");
WEAK long boat_stub_49() { return 0; }
WEAK long boat_stub_50() asm("_ZN7CEntity21SetModelIndexNoCreateEj");
WEAK long boat_stub_50() { return 0; }
WEAK long boat_stub_51() asm("_ZN7CEntity3AddERK5CRect");
WEAK long boat_stub_51() { return 0; }
WEAK long boat_stub_52() asm("_ZN7CMatrix6AttachEP11RwMatrixTagb");
WEAK long boat_stub_52() { return 0; }
WEAK long boat_stub_53() asm("_ZN7CMatrix7RotateZEf");
WEAK long boat_stub_53() { return 0; }
WEAK long boat_stub_54() asm("_ZN7CMatrix9SetRotateEfff");
WEAK long boat_stub_54() { return 0; }
WEAK long boat_stub_55() asm("_ZN7CMatrixD1Ev");
WEAK long boat_stub_55() { return 0; }
WEAK long boat_stub_56() asm("_ZN7CObject12RefModelInfoEi");
WEAK long boat_stub_56() { return 0; }
WEAK alignas(16) char boat_stub_57[64] asm("_ZN7CObject14nNoTempObjectsE");
WEAK long boat_stub_58() asm("_ZN7CObjectC1Ev");
WEAK long boat_stub_58() { return 0; }
WEAK long boat_stub_59() asm("_ZN7CObjectnwEm");
WEAK long boat_stub_59() { return 0; }
WEAK long boat_stub_60() asm("_ZN7CVector9NormaliseEv");
WEAK long boat_stub_60() { return 0; }
WEAK long boat_stub_61() asm("_ZN8CCarCtrl21SteerAICarWithPhysicsEP8CVehicle");
WEAK long boat_stub_61() { return 0; }
WEAK long boat_stub_62() asm("_ZN8CVehicle10SetTowLinkEPS_b");
WEAK long boat_stub_62() { return 0; }
WEAK long boat_stub_63() asm("_ZN8CVehicle11PlayCarHornEv");
WEAK long boat_stub_63() { return 0; }
WEAK long boat_stub_64() asm("_ZN8CVehicle12BreakTowLinkEv");
WEAK long boat_stub_64() { return 0; }
WEAK long boat_stub_65() asm("_ZN8CVehicle12GetTowBarPosER7CVectorbPS_");
WEAK long boat_stub_65() { return 0; }
WEAK long boat_stub_66() asm("_ZN8CVehicle13FlyingControlE12eFlightModelffff");
WEAK long boat_stub_66() { return 0; }
WEAK long boat_stub_67() asm("_ZN8CVehicle13SetupLightingEv");
WEAK long boat_stub_67() { return 0; }
WEAK long boat_stub_68() asm("_ZN8CVehicle13VehicleDamageEftP7CEntityP7CVectorS3_11eWeaponType");
WEAK long boat_stub_68() { return 0; }
WEAK long boat_stub_69() asm("_ZN8CVehicle14DeleteRwObjectEv");
WEAK long boat_stub_69() { return 0; }
WEAK long boat_stub_70() asm("_ZN8CVehicle14DoBoatSplashesEf");
WEAK long boat_stub_70() { return 0; }
WEAK long boat_stub_71() asm("_ZN8CVehicle14FindWheelWidthEb");
WEAK long boat_stub_71() { return 0; }
WEAK long boat_stub_72() asm("_ZN8CVehicle14GetTowHitchPosER7CVectorbPS_");
WEAK long boat_stub_72() { return 0; }
WEAK long boat_stub_73() asm("_ZN8CVehicle14RemoveLightingEb");
WEAK long boat_stub_73() { return 0; }
WEAK long boat_stub_74() asm("_ZN8CVehicle15GetRideAnimDataEv");
WEAK long boat_stub_74() { return 0; }
WEAK long boat_stub_75() asm("_ZN8CVehicle15ProcessCarAlarmEv");
WEAK long boat_stub_75() { return 0; }
WEAK long boat_stub_76() asm("_ZN8CVehicle16UpdateClumpAlphaEv");
WEAK long boat_stub_76() { return 0; }
WEAK long boat_stub_77() asm("_ZN8CVehicle17KillPedsInVehicleEv");
WEAK long boat_stub_77() { return 0; }
WEAK long boat_stub_78() asm("_ZN8CVehicle18DoDriveByShootingsEv");
WEAK long boat_stub_78() { return 0; }
WEAK long boat_stub_79() asm("_ZN8CVehicle18DoFixedMachineGunsEv");
WEAK long boat_stub_79() { return 0; }
WEAK long boat_stub_80() asm("_ZN8CVehicle18ProcessBoatControlEP17tBoatHandlingDataRfbb");
WEAK long boat_stub_80() { return 0; }
WEAK long boat_stub_81() asm("_ZN8CVehicle18SetUpWheelColModelEP9CColModel");
WEAK long boat_stub_81() { return 0; }
WEAK long boat_stub_82() asm("_ZN8CVehicle19GetNumContactWheelsEv");
WEAK long boat_stub_82() { return 0; }
WEAK long boat_stub_83() asm("_ZN8CVehicle19ProcessDrivingAnimsEP4CPedh");
WEAK long boat_stub_83() { return 0; }
WEAK long boat_stub_84() asm("_ZN8CVehicle19ReduceVehicleDamageERf");
WEAK long boat_stub_84() { return 0; }
WEAK long boat_stub_85() asm("_ZN8CVehicle19RemoveRefsToVehicleEP7CEntity");
WEAK long boat_stub_85() { return 0; }
WEAK long boat_stub_86() asm("_ZN8CVehicle20SetupDamageAfterLoadEv");
WEAK long boat_stub_86() { return 0; }
WEAK long boat_stub_87() asm("_ZN8CVehicle20SetupSuspensionLinesEv");
WEAK long boat_stub_87() { return 0; }
WEAK long boat_stub_88() asm("_ZN8CVehicle22ChangeLawEnforcerStateEh");
WEAK long boat_stub_88() { return 0; }
WEAK long boat_stub_89() asm("_ZN8CVehicle22IsRoomForPedToLeaveCarEjP7CVector");
WEAK long boat_stub_89() { return 0; }
WEAK long boat_stub_90() asm("_ZN8CVehicle23AddMovingCollisionSpeedER7CVector");
WEAK long boat_stub_90() { return 0; }
WEAK long boat_stub_91() asm("_ZN8CVehicle23ProcessDelayedExplosionEv");
WEAK long boat_stub_91() { return 0; }
WEAK long boat_stub_92() asm("_ZN8CVehicle23SetComponentAtomicAlphaEP8RpAtomici");
WEAK long boat_stub_92() { return 0; }
WEAK long boat_stub_93() asm("_ZN8CVehicle25BlowUpCarCutSceneNoExtrasEbbbb");
WEAK long boat_stub_93() { return 0; }
WEAK long boat_stub_94() asm("_ZN8CVehicle26DoBurstAndSoftGroundRatiosEv");
WEAK long boat_stub_94() { return 0; }
WEAK long boat_stub_95() asm("_ZN8CVehicle28ProcessControlCollisionCheckEb");
WEAK long boat_stub_95() { return 0; }
WEAK long boat_stub_96() asm("_ZN8CVehicle30FlagToDestroyWhenNextProcessedEv");
WEAK long boat_stub_96() { return 0; }
WEAK long boat_stub_97() asm("_ZN8CVehicle30SpecialEntityPreCollisionStuffEP9CPhysicalbRbS2_S2_S2_");
WEAK long boat_stub_97() { return 0; }
WEAK long boat_stub_98() asm("_ZN8CVehicle31SpecialEntityCalcCollisionStepsERbS0_");
WEAK long boat_stub_98() { return 0; }
WEAK long boat_stub_99() asm("_ZN8CVehicle3FixEv");
WEAK long boat_stub_99() { return 0; }
WEAK long boat_stub_100() asm("_ZN8CVehicle4LoadEv");
WEAK long boat_stub_100() { return 0; }
WEAK long boat_stub_101() asm("_ZN8CVehicle4SaveEv");
WEAK long boat_stub_101() { return 0; }
WEAK long boat_stub_102() asm("_ZN8CVehicle6RenderEv");
WEAK long boat_stub_102() { return 0; }
WEAK long boat_stub_103() asm("_ZN8CVehicle8OpenDoorEP4CPedi6eDoorsfb");
WEAK long boat_stub_103() { return 0; }
WEAK long boat_stub_104() asm("_ZN8CVehicle9BurstTyreEhb");
WEAK long boat_stub_104() { return 0; }
WEAK long boat_stub_105() asm("_ZN8CVehicle9PreRenderEv");
WEAK long boat_stub_105() { return 0; }
WEAK long boat_stub_106() asm("_ZN8CVehicledlEPv");
WEAK long boat_stub_106() { return 0; }
WEAK long boat_stub_107() asm("_ZN9CPhysical12ProcessShiftEv");
WEAK long boat_stub_107() { return 0; }
WEAK long boat_stub_108() asm("_ZN9CPhysical13TestCollisionEb");
WEAK long boat_stub_108() { return 0; }
WEAK long boat_stub_109() asm("_ZN9CPhysical14ProcessControlEv");
WEAK long boat_stub_109() { return 0; }
WEAK long boat_stub_110() asm("_ZN9CPhysical16ProcessCollisionEv");
WEAK long boat_stub_110() { return 0; }
WEAK long boat_stub_111() asm("_ZN9CPhysical22ProcessEntityCollisionEP7CEntityP9CColPoint");
WEAK long boat_stub_111() { return 0; }
WEAK long boat_stub_112() asm("_ZN9CPhysical3AddEv");
WEAK long boat_stub_112() { return 0; }
WEAK long boat_stub_113() asm("_ZN9CPhysical6RemoveEv");
WEAK long boat_stub_113() { return 0; }
WEAK long boat_stub_114() asm("_ZNK7CMatrix14UpdateRwMatrixEP11RwMatrixTag");
WEAK long boat_stub_114() { return 0; }
WEAK long boat_stub_115() asm("_ZNK7CMatrix8UpdateRWEv");
WEAK long boat_stub_115() { return 0; }
WEAK long boat_stub_116() asm("_ZNK8CVehicle11IsDoorReadyE6eDoors");
WEAK long boat_stub_116() { return 0; }
WEAK long boat_stub_117() asm("_ZNK8CVehicle11IsDoorReadyEj");
WEAK long boat_stub_117() { return 0; }
WEAK long boat_stub_118() asm("_ZNK8CVehicle12IsDoorClosedE6eDoors");
WEAK long boat_stub_118() { return 0; }
WEAK long boat_stub_119() asm("_ZNK8CVehicle12IsDoorClosedEj");
WEAK long boat_stub_119() { return 0; }
WEAK long boat_stub_120() asm("_ZNK8CVehicle12IsOpenTopCarEv");
WEAK long boat_stub_120() { return 0; }
WEAK long boat_stub_121() asm("_ZNK8CVehicle13IsDoorMissingE6eDoors");
WEAK long boat_stub_121() { return 0; }
WEAK long boat_stub_122() asm("_ZNK8CVehicle13IsDoorMissingEj");
WEAK long boat_stub_122() { return 0; }
WEAK long boat_stub_123() asm("_ZNK8CVehicle15IsDoorFullyOpenE6eDoors");
WEAK long boat_stub_123() { return 0; }
WEAK long boat_stub_124() asm("_ZNK8CVehicle15IsDoorFullyOpenEj");
WEAK long boat_stub_124() { return 0; }
WEAK long boat_stub_125() asm("_ZNK8CVehicle16CanPedJumpOutCarEP4CPed");
WEAK long boat_stub_125() { return 0; }
WEAK long boat_stub_126() asm("_ZNK8CVehicle16CanPedStepOutCarEb");
WEAK long boat_stub_126() { return 0; }
WEAK long boat_stub_127() asm("_ZNK8CVehicle18GetHeightAboveRoadEv");
WEAK long boat_stub_127() { return 0; }
WEAK long boat_stub_128() asm("_ZNK8CVehicle20GetVehicleAppearanceEv");
WEAK long boat_stub_128() { return 0; }
WEAK long boat_stub_129() asm("_ZNK8CVehicle22GetDooorAngleOpenRatioE6eDoors");
WEAK long boat_stub_129() { return 0; }
WEAK long boat_stub_130() asm("_ZNK8CVehicle22GetDooorAngleOpenRatioEj");
WEAK long boat_stub_130() { return 0; }
WEAK long boat_stub_131() asm("_ZNK9CPhysical12GetBoundRectEv");
WEAK long boat_stub_131() { return 0; }
WEAK alignas(16) char boat_stub_132[64] asm("_ZTI8CVehicle");
WEAK alignas(16) char boat_stub_133[64] asm("fRangeMult");
WEAK alignas(16) char boat_stub_134[64] asm("fShapeLength");
WEAK alignas(16) char boat_stub_135[64] asm("fShapeTime");
WEAK alignas(16) char boat_stub_136[64] asm("fTimeMult");
WEAK alignas(16) char boat_stub_137[1024] asm("g_fxMan");
WEAK alignas(16) char boat_stub_138[64] asm("gpWaterTex");
WEAK alignas(16) char boat_stub_139[16384] asm("mod_HandlingManager");

alignas(16) static char boatStorage[sizeof(CBoat)];
static CBoat* MakeBoat() {
    std::memset(boatStorage, 0, sizeof(boatStorage));
    At<void*>(boatStorage, 0) = BoatVtable + 0x10;
    return reinterpret_cast<CBoat*>(boatStorage);
}

int main() {
    // Talk chain: player ped +0x540 -> +0x0 -> int +0x2C = 0.
    At<void*>(playerPedStorage, 0x540) = talkChainStorage;
    At<void*>(talkChainStorage, 0) = talkChainStorage;
    At<int32>(talkChainStorage, 0x2C) = 0;
    CTimer::ms_fTimeStep = 1.0f;
    CTimer::m_snTimeInMilliseconds = 1000;

    CBoat* boat = MakeBoat();
    CHECK(boat->IsComponentPresent(7));
    boat->ProcessOpenDoor(nullptr, 0, 0, 0, 0.0f); // no-op

    // ModifyHandlingValue: only field 4 (steering lock).
    tHandlingData handling{};
    boat->pHandling = &handling;
    boat->nCurrentField = 3;
    boat->ModifyHandlingValue(true);
    CHECK_NEAR(handling.fSteeringLock, 0.0f);
    boat->nCurrentField = 4;
    boat->ModifyHandlingValue(true);
    boat->ModifyHandlingValue(false);
    boat->ModifyHandlingValue(false);
    CHECK_NEAR(handling.fSteeringLock, -1.0f);

    // PruneWakeTrail.
    boat = MakeBoat();
    boat->m_fWakePtCounters[0] = 5.0f;
    boat->m_fWakePtCounters[1] = 0.5f;
    boat->m_fWakePtCounters[2] = 5.0f;
    boat->m_nNumWakeCoords = 3;
    boat->PruneWakeTrail();
    CHECK(boat->m_nNumWakeCoords == 1);
    CHECK_NEAR(boat->m_fWakePtCounters[0], 4.0f);
    CHECK_NEAR(boat->m_fWakePtCounters[1], 0.0f);

    // AddWakePoint: first point, too-close, shift.
    boat = MakeBoat();
    boat->m_vecMoveSpeed = CVector(0.3f, 0.4f, 0.0f);
    boat->AddWakePoint(CVector(10.0f, 20.0f, 0.0f));
    CHECK(boat->m_nNumWakeCoords == 1);
    CHECK(boat->m_fWakeBoatSpeed[0] == 50);
    CHECK_NEAR(boat->m_fWakePtCounters[0], CBoat::WAKE_LIFETIME);
    boat->AddWakePoint(CVector(11.0f, 20.0f, 0.0f)); // boat at 0,0
    CHECK(boat->m_nNumWakeCoords == 2);
    CHECK_NEAR(boat->m_vecWakeCoords[1].x, 10.0f);
    CHECK_NEAR(boat->m_vecWakeCoords[0].x, 11.0f);
    // Boat within MIN_WAKE_INTERVAL of wake[0]: no add.
    boat->m_transform.m_translate = CVector(11.5f, 20.0f, 0.0f);
    boat->AddWakePoint(CVector(30.0f, 20.0f, 0.0f));
    CHECK(boat->m_nNumWakeCoords == 2);

    // IsSectorAffectedByWake / IsVertexAffectedByWake.
    fShapeLength = 1.0f;
    fShapeTime = 0.1f;
    fRangeMult = 1.0f;
    fTimeMult = 0.0f;
    boat = MakeBoat();
    boat->m_nNumWakeCoords = 1;
    boat->m_vecWakeCoords[0] = CVector2D(0.0f, 0.0f);
    boat->m_fWakePtCounters[0] = CBoat::WAKE_LIFETIME;
    CBoat::apFrameWakeGeneratingBoats[0] = boat;
    CBoat::apFrameWakeGeneratingBoats[1] = nullptr;
    CBoat* found[4] = {};
    CHECK(CBoat::IsSectorAffectedByWake(CVector2D(0.5f, 0.0f),
                                        1.0f, found));
    CHECK(found[0] == boat);
    CHECK(!CBoat::IsSectorAffectedByWake(CVector2D(50.0f, 0.0f),
                                         1.0f, found));
    boat->m_fWakePtCounters[0] = CBoat::WAKE_LIFETIME - 10.0f;
    float v = CBoat::IsVertexAffectedByWake(
        CVector(0.0f, 0.0f, 0.0f), boat, 0, true);
    CHECK_NEAR(v, 1.0f);
    // Far vertex: skip counter vertex capped at 3 (diff > 20).
    boat->m_vecWakeCoords[0] = CVector2D(100.0f, 0.0f);
    v = CBoat::IsVertexAffectedByWake(CVector(0.0f, 0.0f, 0.0f),
                                      boat, 0, true);
    CHECK_NEAR(v, 0.0f);
    // CheckForSkippingCalculations: vertex 3 -> counter 3,
    // vertex reset to 8.
    CBoat::CheckForSkippingCalculations();
    v = CBoat::IsVertexAffectedByWake(CVector(0.0f, 0.0f, 0.0f),
                                      boat, 0, false);
    CHECK_NEAR(v, 0.0f); // skip counter > 0

    // FillBoatList with a fake vehicle pool (stride 0xC68).
    alignas(16) static char poolStorage[0xC68 * 3 + 64];
    static char poolFlags[8] = {};
    std::memset(poolStorage, 0, sizeof(poolStorage));
    At<void*>(poolStorage, 0) = poolStorage + 64;
    At<void*>(poolStorage, 0x8) = poolFlags;
    At<int32>(poolStorage, 0x10) = 2;
    At<void*>(VehiclePoolPtr, 0) = poolStorage;
    CBoat* poolBoat = reinterpret_cast<CBoat*>(poolStorage + 64);
    poolBoat->m_baseVehicleType = 5;
    poolBoat->m_nNumWakeCoords = 1;
    poolBoat->m_transform.m_translate = CVector(10.0f, 0.0f, 0.0f);
    At<float>(&TheCamera, 0x980) = 1.0f;
    At<float>(&TheCamera, 0x984) = 0.0f;
    At<void*>(&TheCamera, 0x18) = nullptr;
    At<CVector>(&TheCamera, 0x8) = CVector(0.0f, 0.0f, 0.0f);
    CBoat::FillBoatList();
    CHECK(CBoat::apFrameWakeGeneratingBoats[0] == poolBoat);
    CHECK(CBoat::apFrameWakeGeneratingBoats[1] == nullptr);

    // ProcessControlInputs: brake then accelerate, steering.
    boat = MakeBoat();
    boat->pHandling = &handling;
    handling.fSteeringLock = 30.0f;
    padBrake = 255;
    padAccel = 0;
    padSteer = 0;
    for (int32 i = 0; i < 200; ++i)
        boat->ProcessControlInputs(0);
    CHECK_NEAR(boat->m_fBrakePedal, 1.0f);
    CHECK_NEAR(boat->m_fGasPedal, -0.3f);
    padBrake = 0;
    padAccel = 255;
    for (int32 i = 0; i < 200; ++i)
        boat->ProcessControlInputs(5); // nPadNum clamps to 3
    CHECK(boat->nPadNum == 3);
    CHECK_NEAR(boat->m_fBrakePedal, 0.0f);
    CHECK_NEAR(boat->m_fGasPedal, 1.0f);

    // Teleport without matrix.
    boat = MakeBoat();
    boat->m_transform.m_heading = 1.0f;
    boat->m_vecMoveSpeed = CVector(1.0f, 2.0f, 3.0f);
    worldAddCount = worldRemoveCount = 0;
    boat->Teleport(CVector(5.0f, 6.0f, 7.0f), 1);
    CHECK(worldRemoveCount == 1 && worldAddCount == 1);
    CHECK_NEAR(boat->m_transform.m_translate.x, 5.0f);
    CHECK_NEAR(boat->m_transform.m_heading, 0.0f);
    CHECK_NEAR(boat->m_vecMoveSpeed.x, 0.0f);

    // BlowUpCar: blocked, then full (no node 1).
    boat = MakeBoat();
    explosionCount = 0;
    boat->BlowUpCar(nullptr, 0);
    CHECK(explosionCount == 0);
    boat->m_nVehicleFlags.bCanBeDamaged = true;
    boat->m_nHealth = 1000.0f;
    boat->BlowUpCar(nullptr, 0);
    CHECK(explosionCount == 1);
    CHECK_NEAR(boat->m_nHealth, 0.0f);
    CHECK(boat->GetStatus() == 5);
    CHECK_NEAR(boat->m_vecMoveSpeed.z, 0.13f);

    // Render: model 460 early-out, unknown model, quad model.
    boat = MakeBoat();
    boat->m_nModelIndex = 460;
    renderStateCount = 0;
    boat->Render();
    CHECK(renderStateCount == 0);
    CHECK(boat->DontUseSmallerRemovalRange == 4000);
    boat->m_nModelIndex = 999;
    boat->Render();
    CHECK(renderStateCount == 0);
    alignas(16) static char matrixStorage[sizeof(CMatrix)];
    std::memset(matrixStorage, 0, sizeof(matrixStorage));
    boat->m_pMat = reinterpret_cast<CMatrix*>(matrixStorage);
    boat->m_nModelIndex = 430;
    static char waterTexStorage[64];
    gpWaterTex = waterTexStorage;
    boat->Render();
    CHECK(renderStateCount == 8);
    CHECK(renderStates[0] == 1 && renderStates[5] == 14);

    // PreRender: no nodes, propeller wrap, old speeds.
    boat = MakeBoat();
    boat->m_fEngineSpeed = 1.0f;
    boat->m_fPropellerAngle = 6.0f;
    boat->m_vecMoveSpeed = CVector(1.0f, 0.0f, 0.0f);
    componentRotationCount = 0;
    boat->PreRender();
    CHECK(componentRotationCount == 3);
    CHECK(boat->m_fPropellerAngle < 6.2831855f);
    CHECK_NEAR(boat->m_vecOldMoveSpeed.x, 1.0f);
    CHECK_NEAR(boat->m_lightingFromCollision, 0.5f);

    // ProcessControl status 2 (AI, early return).
    boat = MakeBoat();
    boat->SetStatus(2);
    boat->m_nHealth = 1000.0f;
    boat->ProcessControl();
    CHECK(boat->m_nBoatFlags.bBoatInWater);
    CHECK(boat->m_nPhysicalFlags.bIsInWater);
    CHECK_NEAR(boat->fLockedHeading, -9999.99f);

    // ProcessControl status 0: engine spool + boat control.
    boat = MakeBoat();
    boat->SetStatus(0);
    boat->m_nModelIndex = 430;
    boat->m_nHealth = 1000.0f;
    boat->m_fGasPedal = 1.0f;
    boat->pBoatHandling = &boatHandlingStub;
    boat->pHandling = &handling;
    PlaneMinPropSpeed = 0.05f;
    PlaneStdPropSpeed = 0.18f;
    PlaneMaxPropSpeed = 0.34f;
    PlaneRocPropSpeed = 0.01f;
    boat->ProcessControl();
    CHECK(boat->m_fEngineSpeed > 0.0f);

    // Ctor + dtor with stubbed externals.
    alignas(16) static char modelInfoStorage[4096];
    std::memset(modelInfoStorage, 0, sizeof(modelInfoStorage));
    At<uint8>(modelInfoStorage, 0x7A) = 1; // handlingId
    At<void*>(CModelInfo::ms_modelInfoPtrs, 430 * 8) =
        modelInfoStorage;
    tHandlingData* mgrHandling = reinterpret_cast<tHandlingData*>(
        reinterpret_cast<char*>(&mod_HandlingManager) + 0x14 +
        sizeof(tHandlingData));
    mgrHandling->fMass = 1000.0f;
    mgrHandling->fTurnMass = 2000.0f;
    mgrHandling->fDragCoeff = 5.0f;
    mgrHandling->fBuoyancyConstant = 10.0f;
    std::memset(boatStorage, 0, sizeof(boatStorage));
    CBoat* constructed = new (boatStorage) CBoat(430, 1);
    CHECK(constructed->m_baseVehicleType == 5);
    CHECK(constructed->m_vehicleType == 5);
    CHECK_NEAR(constructed->m_fMass, 1000.0f);
    CHECK_NEAR(constructed->m_fTurnMass, 1000.0f);
    CHECK_NEAR(constructed->m_fAirResistance, 0.0025f);
    CHECK_NEAR(constructed->fPrevVolume, 7.0f);
    CHECK(constructed->AmmoInClip == 20);
    CHECK(constructed->pBoatHandling == &boatHandlingStub);
    CHECK_NEAR(constructed->BoatDoor.m_fOpenAngle, 0.62831855f);
    fxKillCount = 0;
    constructed->~CBoat();
    CHECK(fxKillCount == 0); // no fx systems set

    if (failures == 0)
        std::printf("test_boat: all checks passed\n");
    return failures ? 1 : 0;
}
