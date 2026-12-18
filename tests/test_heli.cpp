// Host tests for Heli.cpp (CHeli, 27 ledger symbols).
// Externals are weak inert stubs at the front (real reversed
// classes win when linked); only pure-logic paths are
// exercised. Helis are raw zeroed storage with the real
// CHeli vtable installed, so no ctor externals run.
#include <cmath>
#include <cstdio>
#include <cstring>

#include "../source/game/Vehicles/Heli.h"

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

extern char HeliVtable[] asm("_ZTV5CHeli");

// RwRenderStateSet recording stub for Pre/Post tests.
static int32 renderStates[32];
static intptr_t renderValues[32];
static int32 renderStateCount = 0;
WEAK long heli_stub_render_state(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
WEAK long heli_stub_render_state(int32 state, void* value) {
    if (renderStateCount < 32) {
        renderStates[renderStateCount] = state;
        renderValues[renderStateCount] =
            reinterpret_cast<intptr_t>(value);
        ++renderStateCount;
    }
    return 0;
}

WEAK alignas(16) char heli_stub_1[16384] asm("AudioEngine");
WEAK alignas(16) char heli_stub_2[16384] asm("TempBufferIndicesStored");
WEAK alignas(16) char heli_stub_3[16384] asm("TempBufferRenderIndexList");
WEAK alignas(16) char heli_stub_4[16384] asm("TempBufferVerticesStored");
WEAK alignas(16) char heli_stub_5[16384] asm("TempVertexBuffer");
WEAK alignas(16) char heli_stub_6[16384] asm("TheCamera");
WEAK long heli_stub_7() asm("_Z11Multiply3x3RK7CMatrixRK7CVector");
WEAK long heli_stub_7() { return 0; }
WEAK long heli_stub_8() asm("_Z12CrossProductRK7CVectorS1_");
WEAK long heli_stub_8() { return 0; }
WEAK long heli_stub_9() asm("_Z13FindPlayerPedi");
WEAK long heli_stub_9() { return 0; }
WEAK long heli_stub_10() asm("_Z15FindPlayerCoorsi");
WEAK long heli_stub_10() { return 0; }
WEAK long heli_stub_11() asm("_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj");
WEAK long heli_stub_11() { return 0; }
WEAK long heli_stub_12() asm("_Z16FindPlayerEntityi");
WEAK long heli_stub_12() { return 0; }
WEAK long heli_stub_13() asm("_Z16FindPlayerWantedi");
WEAK long heli_stub_13() { return 0; }
WEAK long heli_stub_14() asm("_Z17FindPlayerVehicleib");
WEAK long heli_stub_14() { return 0; }
WEAK long heli_stub_15() asm("_Z20RwFrameForAllObjectsP7RwFramePFP8RwObjectS2_PvES3_");
WEAK long heli_stub_15() { return 0; }
WEAK long heli_stub_16() asm("_Z22FireOneInstantHitRoundP7CVectorS0_i");
WEAK long heli_stub_16() { return 0; }
WEAK long heli_stub_17() asm("_Z24GetCurrentAtomicObjectCBP8RwObjectPv");
WEAK long heli_stub_17() { return 0; }
WEAK long heli_stub_18() asm("_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti");
WEAK long heli_stub_18() { return 0; }
WEAK long heli_stub_19() asm("_Z33_rpAtomicResyncInterpolatedSphereP8RpAtomic");
WEAK long heli_stub_19() { return 0; }
WEAK long heli_stub_20() asm("_Z9RwIm3DEndv");
WEAK long heli_stub_20() { return 0; }
WEAK long heli_stub_21() asm("_ZN10CCollision10DistToLineEPK7CVectorS2_S2_");
WEAK long heli_stub_21() { return 0; }
WEAK long heli_stub_22() asm("_ZN10CCullZones12PlayerNoRainEv");
WEAK long heli_stub_22() { return 0; }
WEAK long heli_stub_23() asm("_ZN10CCullZones8NoPoliceEv");
WEAK long heli_stub_23() { return 0; }
WEAK long heli_stub_24() asm("_ZN10CExplosion12AddExplosionEP7CEntityS1_14eExplosionType7CVectorjhfh");
WEAK long heli_stub_24() { return 0; }
WEAK alignas(16) char heli_stub_25[16384] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
WEAK long heli_stub_26() asm("_ZN10CPlaceable14AllocateMatrixEv");
WEAK long heli_stub_26() { return 0; }
WEAK long heli_stub_27() asm("_ZN10CPlayerPed25KeepAreaAroundPlayerClearEv");
WEAK long heli_stub_27() { return 0; }
WEAK alignas(16) char heli_stub_28[16384] asm("_ZN10CStreaming16ms_aInfoForModelE");
WEAK long heli_stub_29() asm("_ZN10FxSystem_c4KillEv");
WEAK long heli_stub_29() { return 0; }
WEAK long heli_stub_30() asm("_ZN11CAutomobile10SetTowLinkEP8CVehicleb");
WEAK long heli_stub_30() { return 0; }
WEAK long heli_stub_31() asm("_ZN11CAutomobile11PlayCarHornEv");
WEAK long heli_stub_31() { return 0; }
WEAK long heli_stub_32() asm("_ZN11CAutomobile12BreakTowLinkEv");
WEAK long heli_stub_32() { return 0; }
WEAK long heli_stub_33() asm("_ZN11CAutomobile12GetTowBarPosER7CVectorbP8CVehicle");
WEAK long heli_stub_33() { return 0; }
WEAK long heli_stub_34() asm("_ZN11CAutomobile13SetDoorDamageE6eDoorsb");
WEAK long heli_stub_34() { return 0; }
WEAK long heli_stub_35() asm("_ZN11CAutomobile13SetModelIndexEj");
WEAK long heli_stub_35() { return 0; }
WEAK long heli_stub_36() asm("_ZN11CAutomobile13VehicleDamageEftP7CEntityP7CVectorS3_11eWeaponType");
WEAK long heli_stub_36() { return 0; }
WEAK long heli_stub_37() asm("_ZN11CAutomobile14FindWheelWidthEb");
WEAK long heli_stub_37() { return 0; }
WEAK long heli_stub_38() asm("_ZN11CAutomobile14GetTowHitchPosER7CVectorbP8CVehicle");
WEAK long heli_stub_38() { return 0; }
WEAK long heli_stub_39() asm("_ZN11CAutomobile14ProcessControlEv");
WEAK long heli_stub_39() { return 0; }
WEAK long heli_stub_40() asm("_ZN11CAutomobile15ResetSuspensionEv");
WEAK long heli_stub_40() { return 0; }
WEAK long heli_stub_41() asm("_ZN11CAutomobile15SetBumperDamageE7ePanelsb");
WEAK long heli_stub_41() { return 0; }
WEAK long heli_stub_42() asm("_ZN11CAutomobile16DoHeliDustEffectEff");
WEAK long heli_stub_42() { return 0; }
WEAK long heli_stub_43() asm("_ZN11CAutomobile17ProcessSuspensionEv");
WEAK long heli_stub_43() { return 0; }
WEAK long heli_stub_44() asm("_ZN11CAutomobile17UpdateWheelMatrixEii");
WEAK long heli_stub_44() { return 0; }
WEAK long heli_stub_45() asm("_ZN11CAutomobile19GetNumContactWheelsEv");
WEAK long heli_stub_45() { return 0; }
WEAK long heli_stub_46() asm("_ZN11CAutomobile19RemoveRefsToVehicleEP7CEntity");
WEAK long heli_stub_46() { return 0; }
WEAK long heli_stub_47() asm("_ZN11CAutomobile20SetupSuspensionLinesEv");
WEAK long heli_stub_47() { return 0; }
WEAK long heli_stub_48() asm("_ZN11CAutomobile20SpawnFlyingComponentEij");
WEAK long heli_stub_48() { return 0; }
WEAK long heli_stub_49() asm("_ZN11CAutomobile22IsRoomForPedToLeaveCarEjP7CVector");
WEAK long heli_stub_49() { return 0; }
WEAK long heli_stub_50() asm("_ZN11CAutomobile22ProcessEntityCollisionEP7CEntityP9CColPoint");
WEAK long heli_stub_50() { return 0; }
WEAK long heli_stub_51() asm("_ZN11CAutomobile23AddMovingCollisionSpeedER7CVector");
WEAK long heli_stub_51() { return 0; }
WEAK long heli_stub_52() asm("_ZN11CAutomobile23DoHoverSuspensionRatiosEv");
WEAK long heli_stub_52() { return 0; }
WEAK long heli_stub_53() asm("_ZN11CAutomobile25BlowUpCarCutSceneNoExtrasEbbbb");
WEAK long heli_stub_53() { return 0; }
WEAK long heli_stub_54() asm("_ZN11CAutomobile25GetComponentWorldPositionEiR7CVector");
WEAK long heli_stub_54() { return 0; }
WEAK long heli_stub_55() asm("_ZN11CAutomobile26DoBurstAndSoftGroundRatiosEv");
WEAK long heli_stub_55() { return 0; }
WEAK long heli_stub_56() asm("_ZN11CAutomobile28ProcessControlCollisionCheckEb");
WEAK long heli_stub_56() { return 0; }
WEAK long heli_stub_57() asm("_ZN11CAutomobile4LoadEv");
WEAK long heli_stub_57() { return 0; }
WEAK long heli_stub_58() asm("_ZN11CAutomobile4SaveEv");
WEAK long heli_stub_58() { return 0; }
WEAK long heli_stub_59() asm("_ZN11CAutomobile8OpenDoorEP4CPedi6eDoorsfb");
WEAK long heli_stub_59() { return 0; }
WEAK long heli_stub_60() asm("_ZN11CAutomobile8TeleportE7CVectorh");
WEAK long heli_stub_60() { return 0; }
WEAK long heli_stub_61() asm("_ZN11CAutomobile9ProcessAIERj");
WEAK long heli_stub_61() { return 0; }
WEAK long heli_stub_62() asm("_ZN11CAutomobileC2Eihh");
WEAK long heli_stub_62() { return 0; }
WEAK long heli_stub_63() asm("_ZN11CAutomobileD2Ev");
WEAK long heli_stub_63() { return 0; }
WEAK long heli_stub_64() asm("_ZN11CPopulation6AddPedE8ePedTypejRK7CVectorb");
WEAK long heli_stub_64() { return 0; }
WEAK long heli_stub_65() asm("_ZN11CWaterLevel20GetWaterLevelNoWavesEfffPfS0_S0_");
WEAK long heli_stub_65() { return 0; }
WEAK long heli_stub_66() asm("_ZN11FxManager_c15DestroyFxSystemEP10FxSystem_c");
WEAK long heli_stub_66() { return 0; }
WEAK long heli_stub_67() asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
WEAK long heli_stub_67() { return 0; }
WEAK long heli_stub_68() asm("_ZN12CAudioEngine10SayPedlessEisP7CEntityjfhhh");
WEAK long heli_stub_68() { return 0; }
WEAK long heli_stub_69() asm("_ZN12CAudioEngine17ReportWeaponEventEi11eWeaponTypeP9CPhysical");
WEAK long heli_stub_69() { return 0; }
WEAK long heli_stub_70() asm("_ZN12CFireManager9StartFireEP7CEntityS1_fhja");
WEAK long heli_stub_70() { return 0; }
WEAK long heli_stub_71() asm("_ZN12CTaskManager7SetTaskEP5CTaskib");
WEAK long heli_stub_71() { return 0; }
WEAK long heli_stub_72() asm("_ZN14CDamageManager13SetDoorStatusE6eDoorsj");
WEAK long heli_stub_72() { return 0; }
WEAK long heli_stub_73() asm("_ZN14CDamageManager17FuckCarCompletelyEb");
WEAK long heli_stub_73() { return 0; }
WEAK long heli_stub_74() asm("_ZN14CDamageManager17ResetDamageStatusEv");
WEAK long heli_stub_74() { return 0; }
WEAK long heli_stub_75() asm("_ZN14CWindModifiers11RegisterOneE7CVectorif");
WEAK long heli_stub_75() { return 0; }
WEAK alignas(16) char heli_stub_76[16384] asm("_ZN14MobileSettings8settingsE");
WEAK long heli_stub_77() asm("_ZN17CVehicleModelInfo12GetWheelPosnEiR7CVectorb");
WEAK long heli_stub_77() { return 0; }
WEAK long heli_stub_78() asm("_ZN17CVehicleModelInfo16SetVehicleColourEhhhh");
WEAK long heli_stub_78() { return 0; }
WEAK long heli_stub_79() asm("_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity");
WEAK long heli_stub_79() { return 0; }
WEAK alignas(16) char heli_stub_80[16384] asm("_ZN18CTaskComplexWander16ms_fTargetRadiusE");
WEAK long heli_stub_81() asm("_ZN18CTaskComplexWanderC1Eihbf");
WEAK long heli_stub_81() { return 0; }
WEAK long heli_stub_82() asm("_ZN18CVisibilityPlugins25SetClumpForAllAtomicsFlagEP7RpClumpi");
WEAK long heli_stub_82() { return 0; }
WEAK long heli_stub_83() asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
WEAK long heli_stub_83() { return 0; }
WEAK long heli_stub_84() asm("_ZN20CTaskComplexSequenceC1Ev");
WEAK long heli_stub_84() { return 0; }
WEAK long heli_stub_85() asm("_ZN21CAEVehicleAudioEntity13AddAudioEventEif");
WEAK long heli_stub_85() { return 0; }
WEAK long heli_stub_86() asm("_ZN21CAEVehicleAudioEntity9TerminateEv");
WEAK long heli_stub_86() { return 0; }
WEAK long heli_stub_87() asm("_ZN23CTaskComplexUseSwatRopeC1EiP5CHeli");
WEAK long heli_stub_87() { return 0; }
WEAK alignas(16) char heli_stub_88[16384] asm("_ZN25CCustomBuildingDNPipeline17m_fDNBalanceParamE");
WEAK long heli_stub_89() asm("_ZN4CHID12GetInputTypeEv");
WEAK long heli_stub_89() { return 0; }
WEAK long heli_stub_90() asm("_ZN4CHID9IsPressedE10HIDMappingPf");
WEAK long heli_stub_90() { return 0; }
WEAK long heli_stub_91() asm("_ZN4CPad12HornJustDownEv");
WEAK long heli_stub_91() { return 0; }
WEAK long heli_stub_92() asm("_ZN4CPad13GetAccelerateEv");
WEAK long heli_stub_92() { return 0; }
WEAK long heli_stub_93() asm("_ZN4CPad13GetTurretLeftEv");
WEAK long heli_stub_93() { return 0; }
WEAK long heli_stub_94() asm("_ZN4CPad14GetTurretRightEv");
WEAK long heli_stub_94() { return 0; }
WEAK long heli_stub_95() asm("_ZN4CPad17GetSteeringUpDownEv");
WEAK long heli_stub_95() { return 0; }
WEAK long heli_stub_96() asm("_ZN4CPad20GetSteeringLeftRightEv");
WEAK long heli_stub_96() { return 0; }
WEAK alignas(16) char heli_stub_97[16384] asm("_ZN4CPad23NewMouseControllerStateE");
WEAK long heli_stub_98() asm("_ZN4CPad6GetPadEi");
WEAK long heli_stub_98() { return 0; }
WEAK long heli_stub_99() asm("_ZN4CPad7GetHornEb");
WEAK long heli_stub_99() { return 0; }
WEAK long heli_stub_100() asm("_ZN4CPad8GetBrakeEv");
WEAK long heli_stub_100() { return 0; }
WEAK alignas(16) char heli_stub_101[16384] asm("_ZN5CGame8currAreaE");
WEAK long heli_stub_102() asm("_ZN6CClock16GetIsTimeInRangeEhh");
WEAK long heli_stub_102() { return 0; }
WEAK long heli_stub_103() asm("_ZN6CRopes12RegisterRopeEyj7CVectorbhbP9CPhysicali");
WEAK long heli_stub_103() { return 0; }
WEAK long heli_stub_104() asm("_ZN6CRopes17SetSpeedOfTopNodeEj7CVector");
WEAK long heli_stub_104() { return 0; }
WEAK long heli_stub_105() asm("_ZN6CStats13IncrementStatEtf");
WEAK long heli_stub_105() { return 0; }
WEAK alignas(16) char heli_stub_106[16384] asm("_ZN6CTimer12ms_fTimeStepE");
WEAK alignas(16) char heli_stub_107[16384] asm("_ZN6CTimer22m_snTimeInMillisecondsE");
WEAK alignas(16) char heli_stub_108[16384] asm("_ZN6CTimer30m_snPreviousTimeInMillisecondsE");
WEAK alignas(16) char heli_stub_109[16384] asm("_ZN6CWorld13PlayerInFocusE");
WEAK long heli_stub_110() asm("_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7CEntitybbbbbbbb");
WEAK long heli_stub_110() { return 0; }
WEAK long heli_stub_111() asm("_ZN6CWorld19FindGroundZForCoordEff");
WEAK long heli_stub_111() { return 0; }
WEAK long heli_stub_112() asm("_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity");
WEAK long heli_stub_112() { return 0; }
WEAK long heli_stub_113() asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
WEAK long heli_stub_113() { return 0; }
WEAK long heli_stub_114() asm("_ZN6CWorld3AddEP7CEntity");
WEAK long heli_stub_114() { return 0; }
WEAK long heli_stub_115() asm("_ZN6CWorld6RemoveEP7CEntity");
WEAK long heli_stub_115() { return 0; }
WEAK alignas(16) char heli_stub_116[16384] asm("_ZN6CWorld7PlayersE");
WEAK long heli_stub_117() asm("_ZN7CCamera8CamShakeEffff");
WEAK long heli_stub_117() { return 0; }
WEAK long heli_stub_118() asm("_ZN7CDarkel26RegisterCarBlownUpByPlayerEP8CVehiclei");
WEAK long heli_stub_118() { return 0; }
WEAK long heli_stub_119() asm("_ZN7CEntity11GetColModelEv");
WEAK long heli_stub_119() { return 0; }
WEAK long heli_stub_120() asm("_ZN7CEntity11SetIsStaticEb");
WEAK long heli_stub_120() { return 0; }
WEAK long heli_stub_121() asm("_ZN7CEntity14CreateRwObjectEv");
WEAK long heli_stub_121() { return 0; }
WEAK long heli_stub_122() asm("_ZN7CEntity17RegisterReferenceEPPS_");
WEAK long heli_stub_122() { return 0; }
WEAK long heli_stub_123() asm("_ZN7CEntity21SetModelIndexNoCreateEj");
WEAK long heli_stub_123() { return 0; }
WEAK long heli_stub_124() asm("_ZN7CEntity3AddERK5CRect");
WEAK long heli_stub_124() { return 0; }
WEAK long heli_stub_125() asm("_ZN7CEntity6RenderEv");
WEAK long heli_stub_125() { return 0; }
WEAK long heli_stub_126() asm("_ZN7CMatrix10SetRotateXEf");
WEAK long heli_stub_126() { return 0; }
WEAK long heli_stub_127() asm("_ZN7CMatrix10SetRotateZEf");
WEAK long heli_stub_127() { return 0; }
WEAK long heli_stub_128() asm("_ZN7CMatrix12SetTranslateEfff");
WEAK long heli_stub_128() { return 0; }
WEAK long heli_stub_129() asm("_ZN7CMatrix6AttachEP11RwMatrixTagb");
WEAK long heli_stub_129() { return 0; }
WEAK long heli_stub_130() asm("_ZN7CMatrixC1ERKS_");
WEAK long heli_stub_130() { return 0; }
WEAK long heli_stub_131() asm("_ZN7CMatrixD1Ev");
WEAK long heli_stub_131() { return 0; }
WEAK long heli_stub_132() asm("_ZN7CVector9NormaliseEv");
WEAK long heli_stub_132() { return 0; }
WEAK long heli_stub_133() asm("_ZN7CWanted18NumOfHelisRequiredEv");
WEAK long heli_stub_133() { return 0; }
WEAK alignas(16) char heli_stub_134[16384] asm("_ZN7CWanted30bUseNewsHeliInAdditionToPoliceE");
WEAK alignas(16) char heli_stub_135[16384] asm("_ZN8CCarCtrl19NumAmbulancesOnDutyE");
WEAK alignas(16) char heli_stub_136[16384] asm("_ZN8CCarCtrl19NumFireTrucksOnDutyE");
WEAK long heli_stub_137() asm("_ZN8CCoronas14RegisterCoronaEyP7CEntityhhhhRK7CVectorffhhhhhfbfbfbb");
WEAK long heli_stub_137() { return 0; }
WEAK long heli_stub_138() asm("_ZN8CShadows21StoreShadowForVehicleEP8CVehicle12VEH_SHD_TYPE");
WEAK long heli_stub_138() { return 0; }
WEAK long heli_stub_139() asm("_ZN8CShadows23StoreShadowToBeRenderedEhP9RwTextureP7CVectorffffshhhfbfP15CRealTimeShadowb");
WEAK long heli_stub_139() { return 0; }
WEAK long heli_stub_140() asm("_ZN8CVehicle11SetUpDriverEibb");
WEAK long heli_stub_140() { return 0; }
WEAK long heli_stub_141() asm("_ZN8CVehicle11UpdateWinchEv");
WEAK long heli_stub_141() { return 0; }
WEAK long heli_stub_142() asm("_ZN8CVehicle13FlyingControlE12eFlightModelffff");
WEAK long heli_stub_142() { return 0; }
WEAK long heli_stub_143() asm("_ZN8CVehicle13SetupLightingEv");
WEAK long heli_stub_143() { return 0; }
WEAK long heli_stub_144() asm("_ZN8CVehicle14DeleteRwObjectEv");
WEAK long heli_stub_144() { return 0; }
WEAK long heli_stub_145() asm("_ZN8CVehicle14ProcessWeaponsEv");
WEAK long heli_stub_145() { return 0; }
WEAK long heli_stub_146() asm("_ZN8CVehicle14RemoveLightingEb");
WEAK long heli_stub_146() { return 0; }
WEAK long heli_stub_147() asm("_ZN8CVehicle15GetPlaneNumGunsEv");
WEAK long heli_stub_147() { return 0; }
WEAK long heli_stub_148() asm("_ZN8CVehicle15GetRideAnimDataEv");
WEAK long heli_stub_148() { return 0; }
WEAK long heli_stub_149() asm("_ZN8CVehicle15ProcessOpenDoorEP4CPedjjjf");
WEAK long heli_stub_149() { return 0; }
WEAK long heli_stub_150() asm("_ZN8CVehicle16DoBladeCollisionE7CVectorR7CMatrixsff");
WEAK long heli_stub_150() { return 0; }
WEAK long heli_stub_151() asm("_ZN8CVehicle17KillPedsInVehicleEv");
WEAK long heli_stub_151() { return 0; }
WEAK long heli_stub_152() asm("_ZN8CVehicle19ProcessDrivingAnimsEP4CPedh");
WEAK long heli_stub_152() { return 0; }
WEAK long heli_stub_153() asm("_ZN8CVehicle22ChangeLawEnforcerStateEh");
WEAK long heli_stub_153() { return 0; }
WEAK long heli_stub_154() asm("_ZN8CVehicle23SetComponentAtomicAlphaEP8RpAtomici");
WEAK long heli_stub_154() { return 0; }
WEAK long heli_stub_155() asm("_ZN8CVehicle30FlagToDestroyWhenNextProcessedEv");
WEAK long heli_stub_155() { return 0; }
WEAK long heli_stub_156() asm("_ZN8CVehicle30SpecialEntityPreCollisionStuffEP9CPhysicalbRbS2_S2_S2_");
WEAK long heli_stub_156() { return 0; }
WEAK long heli_stub_157() asm("_ZN8CVehicle31SpecialEntityCalcCollisionStepsERbS0_");
WEAK long heli_stub_157() { return 0; }
WEAK long heli_stub_158() asm("_ZN8CVehicle9PreRenderEv");
WEAK long heli_stub_158() { return 0; }
WEAK alignas(16) char heli_stub_159[16384] asm("_ZN8CWeather14NewWeatherTypeE");
WEAK alignas(16) char heli_stub_160[16384] asm("_ZN8CWeather14OldWeatherTypeE");
WEAK long heli_stub_161() asm("_ZN9CPhysical12ProcessShiftEv");
WEAK long heli_stub_161() { return 0; }
WEAK long heli_stub_162() asm("_ZN9CPhysical13TestCollisionEb");
WEAK long heli_stub_162() { return 0; }
WEAK long heli_stub_163() asm("_ZN9CPhysical16ProcessCollisionEv");
WEAK long heli_stub_163() { return 0; }
WEAK long heli_stub_164() asm("_ZN9CPhysical3AddEv");
WEAK long heli_stub_164() { return 0; }
WEAK long heli_stub_165() asm("_ZN9CPhysical6RemoveEv");
WEAK long heli_stub_165() { return 0; }
WEAK long heli_stub_166() asm("_ZNK11CAutomobile11IsDoorReadyE6eDoors");
WEAK long heli_stub_166() { return 0; }
WEAK long heli_stub_167() asm("_ZNK11CAutomobile11IsDoorReadyEj");
WEAK long heli_stub_167() { return 0; }
WEAK long heli_stub_168() asm("_ZNK11CAutomobile12IsDoorClosedE6eDoors");
WEAK long heli_stub_168() { return 0; }
WEAK long heli_stub_169() asm("_ZNK11CAutomobile12IsDoorClosedEj");
WEAK long heli_stub_169() { return 0; }
WEAK long heli_stub_170() asm("_ZNK11CAutomobile12IsOpenTopCarEv");
WEAK long heli_stub_170() { return 0; }
WEAK long heli_stub_171() asm("_ZNK11CAutomobile13IsDoorMissingE6eDoors");
WEAK long heli_stub_171() { return 0; }
WEAK long heli_stub_172() asm("_ZNK11CAutomobile13IsDoorMissingEj");
WEAK long heli_stub_172() { return 0; }
WEAK long heli_stub_173() asm("_ZNK11CAutomobile15IsDoorFullyOpenE6eDoors");
WEAK long heli_stub_173() { return 0; }
WEAK long heli_stub_174() asm("_ZNK11CAutomobile15IsDoorFullyOpenEj");
WEAK long heli_stub_174() { return 0; }
WEAK long heli_stub_175() asm("_ZNK11CAutomobile18GetHeightAboveRoadEv");
WEAK long heli_stub_175() { return 0; }
WEAK long heli_stub_176() asm("_ZNK11CAutomobile18IsComponentPresentEi");
WEAK long heli_stub_176() { return 0; }
WEAK long heli_stub_177() asm("_ZNK11CAutomobile22GetDooorAngleOpenRatioE6eDoors");
WEAK long heli_stub_177() { return 0; }
WEAK long heli_stub_178() asm("_ZNK11CAutomobile22GetDooorAngleOpenRatioEj");
WEAK long heli_stub_178() { return 0; }
WEAK long heli_stub_179() asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
WEAK long heli_stub_179() { return 0; }
WEAK long heli_stub_180() asm("_ZNK7CMatrix8UpdateRWEv");
WEAK long heli_stub_180() { return 0; }
WEAK long heli_stub_181() asm("_ZNK8CVehicle16CanPedJumpOutCarEP4CPed");
WEAK long heli_stub_181() { return 0; }
WEAK long heli_stub_182() asm("_ZNK8CVehicle16CanPedStepOutCarEb");
WEAK long heli_stub_182() { return 0; }
WEAK long heli_stub_183() asm("_ZNK9CPhysical12GetBoundRectEv");
WEAK long heli_stub_183() { return 0; }
WEAK long heli_stub_184() asm("_ZmlRK7CMatrixRK7CVector");
WEAK long heli_stub_184() { return 0; }
WEAK alignas(16) char heli_stub_185[16384] asm("gFireManager");
WEAK alignas(16) char heli_stub_186[16384] asm("gVehicleDistanceFromCamera");
WEAK alignas(16) char heli_stub_187[16384] asm("g_InterestingEvents");
WEAK alignas(16) char heli_stub_188[16384] asm("g_fxMan");
WEAK alignas(16) char heli_stub_189[16384] asm("gpShadowExplosionTex");

// Class-specific allocation + base typeinfo/vtable stubs
// (weak; real reversed definitions win when linked).
#include <cstdlib>
WEAK void* heli_stub_task_new(std::size_t size)
    asm("_ZN5CTasknwEm");
WEAK void* heli_stub_task_new(std::size_t size) {
    return std::malloc(size);
}
WEAK void* heli_stub_vehicle_new(std::size_t size)
    asm("_ZN8CVehiclenwEm");
WEAK void* heli_stub_vehicle_new(std::size_t size) {
    return std::malloc(size);
}
WEAK void heli_stub_vehicle_delete(void* ptr)
    asm("_ZN8CVehicledlEPv");
WEAK void heli_stub_vehicle_delete(void* ptr) { std::free(ptr); }
WEAK alignas(16) char heli_stub_automobile_typeinfo[8192]
    asm("_ZTI11CAutomobile");
WEAK alignas(16) char heli_stub_wander_cop_vtable[8192]
    asm("_ZTV21CTaskComplexWanderCop");

struct RawHeli {
    alignas(16) uint8 storage[sizeof(CHeli)];
    CHeli* heli;
    RawHeli() {
        std::memset(storage, 0, sizeof(storage));
        *reinterpret_cast<void**>(storage) = HeliVtable + 0x10;
        heli = reinterpret_cast<CHeli*>(storage);
    }
};

int main() {
    CHECK(sizeof(CHeli) == 0xC60);
    CHECK(sizeof(HeliSearchLight) == 0x4C);

    // FindSwatPositionRelativeToHeli table + out of range.
    RawHeli raw;
    const float expectX[4] = {-1.2f, 1.2f, -1.2f, 1.2f};
    const float expectY[4] = {-1.0f, -1.0f, 1.0f, 1.0f};
    for (int32 i = 0; i < 4; ++i) {
        CVector pos = raw.heli->FindSwatPositionRelativeToHeli(i);
        CHECK_NEAR(pos.x, expectX[i]);
        CHECK_NEAR(pos.y, expectY[i]);
        CHECK_NEAR(pos.z, -0.5f);
    }
    CVector out = raw.heli->FindSwatPositionRelativeToHeli(4);
    CHECK(out.x == 0.0f && out.y == 0.0f && out.z == 0.0f);
    out = raw.heli->FindSwatPositionRelativeToHeli(-1);
    CHECK(out.x == 0.0f && out.y == 0.0f && out.z == 0.0f);

    // InitHelis clears slots/counter, allows police helis,
    // and only zeroes the first 0x6C bytes of the lights
    // array (quirk: light[1] tail survives).
    CHeli::pHelis[0] = raw.heli;
    CHeli::pHelis[1] = raw.heli;
    CHeli::NumberOfSearchLights = 3;
    CHeli::HeliSearchLights[0].radius = 9.0f;
    CHeli::HeliSearchLights[1].vecEllipseSide.x = 7.0f;
    CHeli::bPoliceHelisAllowed = false;
    CHeli::InitHelis();
    CHECK(CHeli::pHelis[0] == nullptr);
    CHECK(CHeli::pHelis[1] == nullptr);
    CHECK(CHeli::NumberOfSearchLights == 0);
    CHECK(CHeli::bPoliceHelisAllowed);
    CHECK(CHeli::HeliSearchLights[0].radius == 0.0f);
    CHECK_NEAR(CHeli::HeliSearchLights[1].vecEllipseSide.x, 7.0f);

    // AddHeliSearchLight appends without bounds check.
    CHeli::AddHeliSearchLight(CVector(1, 2, 3), CVector(4, 5, 6),
                              20.0f, 0.5f, 42, 1, 0);
    CHECK(CHeli::NumberOfSearchLights == 1);
    CHECK(CHeli::GetNumberOfHeliSearchLights() == 1);
    CHECK_NEAR(CHeli::HeliSearchLights[0].vecSourcePosition.y, 2.0f);
    CHECK_NEAR(CHeli::HeliSearchLights[0].vecTargetPosition.z, 6.0f);
    CHECK_NEAR(CHeli::HeliSearchLights[0].brightness, 0.5f);
    CHECK(CHeli::HeliSearchLights[0].UniqueID == 42);
    CHECK(CHeli::HeliSearchLights[0].ClipIfColliding == 1);
    CHECK(CHeli::HeliSearchLights[0].bRenderGroundLight == 0);

    // SwitchPoliceHelis stores the flag.
    CHeli::SwitchPoliceHelis(false);
    CHECK(!CHeli::bPoliceHelisAllowed);
    CHeli::SwitchPoliceHelis(true);
    CHECK(CHeli::bPoliceHelisAllowed);

    // Fix / SetupDamageAfterLoad clear bIsDamaged.
    raw.heli->m_nVehicleFlags.bIsDamaged = true;
    raw.heli->Fix();
    CHECK(!raw.heli->m_nVehicleFlags.bIsDamaged);
    raw.heli->m_nVehicleFlags.bIsDamaged = true;
    raw.heli->SetupDamageAfterLoad();
    CHECK(!raw.heli->m_nVehicleFlags.bIsDamaged);

    // Wheel stubs always false.
    CHECK(!raw.heli->SetUpWheelColModel(nullptr));
    CHECK(!raw.heli->BurstTyre(0, true));

    // BlowUpCar early-out when damage is disabled.
    raw.heli->m_nVehicleFlags.bCanBeDamaged = false;
    raw.heli->m_nHealth = 500.0f;
    raw.heli->BlowUpCar(nullptr, 0);
    CHECK_NEAR(raw.heli->m_nHealth, 500.0f);

    // TestSniperCollision rejects shallow shots.
    CVector start(0, 0, 0), end(0, 0, 100);
    CHECK(!CHeli::TestSniperCollision(&start, &end));

    // RenderAllHeliSearchLights with no lights is a no-op.
    CHeli::NumberOfSearchLights = 0;
    CHeli::RenderAllHeliSearchLights();

    // Pre/Post render-state sequences (TERAMATI pairs).
    renderStateCount = 0;
    CHeli::Pre_SearchLightCone();
    CHECK(renderStateCount == 10);
    CHECK(renderStates[0] == 8 && renderValues[0] == 0);
    CHECK(renderStates[8] == 29 && renderValues[8] == 7);
    renderStateCount = 0;
    CHeli::Post_SearchLightCone();
    CHECK(renderStateCount == 8);
    CHECK(renderStates[0] == 8 && renderValues[0] == 1);
    CHECK(renderStates[7] == 30 && renderValues[7] == 2);

    if (failures == 0)
        std::printf("test_heli: all checks passed\n");
    return failures ? 1 : 0;
}

