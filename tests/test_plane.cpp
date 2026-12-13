// Host tests for Plane.cpp (CPlane 27 ledger symbols).
// Externals are weak inert stubs first (real reversed
// classes win when linked); only pure-logic paths are
// exercised. Planes are raw zeroed storage with the real
// CPlane vtable installed, so no ctor externals run except
// in the explicit ctor test.
#include <cmath>
#include <cstdio>
#include <cstring>

#include "../source/game/Vehicles/Plane.h"

#define WEAK __attribute__((weak))

WEAK alignas(16) char stub_0[8192] asm("TheCamera");
WEAK long stub_1() asm("_Z11Multiply3x3RK7CVectorRK7CMatrix");
WEAK long stub_1() { return 0; }
WEAK long stub_2() asm("_Z13FindPlayerPedi");
WEAK long stub_2() { return 0; }
WEAK long stub_3() asm("_Z14GetFirstObjectP7RwFrame");
WEAK long stub_3() { return 0; }
WEAK long stub_4() asm("_Z15FindPlayerCoorsi");
WEAK long stub_4() { return 0; }
WEAK long stub_5() asm("_Z17FindPlayerVehicleib");
WEAK long stub_5() { return 0; }
WEAK long stub_6() asm("_Z20RwFrameForAllObjectsP7RwFramePFP8RwObjectS2_PvES3_");
WEAK long stub_6() { return 0; }
WEAK long stub_7() asm("_Z24GetCurrentAtomicObjectCBP8RwObjectPv");
WEAK long stub_7() { return 0; }
WEAK long stub_8() asm("_ZN10CColSphere3SetEfRK7CVectorhhh");
WEAK long stub_8() { return 0; }
WEAK long stub_9() asm("_ZN10CCollision29CheckCameraCollisionBuildingsEiiP7CColBoxP10CColSphereS3_S3_");
WEAK long stub_9() { return 0; }
WEAK long stub_10() asm("_ZN10CExplosion12AddExplosionEP7CEntityS1_14eExplosionType7CVectorjhfh");
WEAK long stub_10() { return 0; }
WEAK long stub_11() asm("_ZN10CGameLogic17LaRiotsActiveHereEv");
WEAK long stub_11() { return 0; }
WEAK alignas(16) char stub_12[8192] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
WEAK long stub_13() asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
WEAK long stub_13() { return 0; }
WEAK long stub_14() asm("_ZN10CPlayerPed25KeepAreaAroundPlayerClearEv");
WEAK long stub_14() { return 0; }
WEAK long stub_15() asm("_ZN10CStreaming12RequestModelEii");
WEAK long stub_15() { return 0; }
WEAK alignas(16) char stub_16[8192] asm("_ZN10CStreaming16ms_aInfoForModelE");
WEAK long stub_17() asm("_ZN10CStreaming19SetModelIsDeletableEi");
WEAK long stub_17() { return 0; }
WEAK long stub_18() asm("_ZN10CStreaming22SetModelTxdIsDeletableEi");
WEAK long stub_18() { return 0; }
WEAK long stub_19() asm("_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_cfffh");
WEAK long stub_19() { return 0; }
WEAK long stub_20() asm("_ZN10FxSystem_c12SetConstTimeEhf");
WEAK long stub_20() { return 0; }
WEAK long stub_21() asm("_ZN10FxSystem_c12SetOffsetPosEP5RwV3d");
WEAK long stub_21() { return 0; }
WEAK long stub_22() asm("_ZN10FxSystem_c16CopyParentMatrixEv");
WEAK long stub_22() { return 0; }
WEAK long stub_23() asm("_ZN10FxSystem_c17SetLocalParticlesEh");
WEAK long stub_23() { return 0; }
WEAK long stub_24() asm("_ZN10FxSystem_c18GetCompositeMatrixEP11RwMatrixTag");
WEAK long stub_24() { return 0; }
WEAK long stub_25() asm("_ZN10FxSystem_c4KillEv");
WEAK long stub_25() { return 0; }
WEAK long stub_26() asm("_ZN10FxSystem_c4PlayEv");
WEAK long stub_26() { return 0; }
WEAK long stub_27() asm("_ZN10FxSystem_c9SetMatrixEP11RwMatrixTag");
WEAK long stub_27() { return 0; }
WEAK long stub_28() asm("_ZN10FxSystem_c9SetVelAddEP5RwV3d");
WEAK long stub_28() { return 0; }
WEAK long stub_29() asm("_ZN11CAutomobile10SetTowLinkEP8CVehicleb");
WEAK long stub_29() { return 0; }
WEAK long stub_30() asm("_ZN11CAutomobile11PlayCarHornEv");
WEAK long stub_30() { return 0; }
WEAK long stub_31() asm("_ZN11CAutomobile12BreakTowLinkEv");
WEAK long stub_31() { return 0; }
WEAK long stub_32() asm("_ZN11CAutomobile12GetTowBarPosER7CVectorbP8CVehicle");
WEAK long stub_32() { return 0; }
WEAK long stub_33() asm("_ZN11CAutomobile13SetDoorDamageE6eDoorsb");
WEAK long stub_33() { return 0; }
WEAK long stub_34() asm("_ZN11CAutomobile13SetModelIndexEj");
WEAK long stub_34() { return 0; }
WEAK long stub_35() asm("_ZN11CAutomobile13VehicleDamageEftP7CEntityP7CVectorS3_11eWeaponType");
WEAK long stub_35() { return 0; }
WEAK long stub_36() asm("_ZN11CAutomobile14FindWheelWidthEb");
WEAK long stub_36() { return 0; }
WEAK long stub_37() asm("_ZN11CAutomobile14GetTowHitchPosER7CVectorbP8CVehicle");
WEAK long stub_37() { return 0; }
WEAK long stub_38() asm("_ZN11CAutomobile14ProcessControlEv");
WEAK long stub_38() { return 0; }
WEAK long stub_39() asm("_ZN11CAutomobile15ResetSuspensionEv");
WEAK long stub_39() { return 0; }
WEAK long stub_40() asm("_ZN11CAutomobile15SetBumperDamageE7ePanelsb");
WEAK long stub_40() { return 0; }
WEAK long stub_41() asm("_ZN11CAutomobile16DoHeliDustEffectEff");
WEAK long stub_41() { return 0; }
WEAK long stub_42() asm("_ZN11CAutomobile17ProcessSuspensionEv");
WEAK long stub_42() { return 0; }
WEAK long stub_43() asm("_ZN11CAutomobile17UpdateWheelMatrixEii");
WEAK long stub_43() { return 0; }
WEAK long stub_44() asm("_ZN11CAutomobile19GetNumContactWheelsEv");
WEAK long stub_44() { return 0; }
WEAK long stub_45() asm("_ZN11CAutomobile19RemoveRefsToVehicleEP7CEntity");
WEAK long stub_45() { return 0; }
WEAK long stub_46() asm("_ZN11CAutomobile20SetupSuspensionLinesEv");
WEAK long stub_46() { return 0; }
WEAK long stub_47() asm("_ZN11CAutomobile20SpawnFlyingComponentEij");
WEAK long stub_47() { return 0; }
WEAK long stub_48() asm("_ZN11CAutomobile22IsRoomForPedToLeaveCarEjP7CVector");
WEAK long stub_48() { return 0; }
WEAK long stub_49() asm("_ZN11CAutomobile22ProcessEntityCollisionEP7CEntityP9CColPoint");
WEAK long stub_49() { return 0; }
WEAK long stub_50() asm("_ZN11CAutomobile23AddMovingCollisionSpeedER7CVector");
WEAK long stub_50() { return 0; }
WEAK long stub_51() asm("_ZN11CAutomobile23DoHoverSuspensionRatiosEv");
WEAK long stub_51() { return 0; }
WEAK long stub_52() asm("_ZN11CAutomobile25BlowUpCarCutSceneNoExtrasEbbbb");
WEAK long stub_52() { return 0; }
WEAK long stub_53() asm("_ZN11CAutomobile25GetComponentWorldPositionEiR7CVector");
WEAK long stub_53() { return 0; }
WEAK long stub_54() asm("_ZN11CAutomobile26DoBurstAndSoftGroundRatiosEv");
WEAK long stub_54() { return 0; }
WEAK long stub_55() asm("_ZN11CAutomobile28ProcessControlCollisionCheckEb");
WEAK long stub_55() { return 0; }
WEAK long stub_56() asm("_ZN11CAutomobile28dmgDrawCarCollidingParticlesERK7CVectorf11eWeaponType");
WEAK long stub_56() { return 0; }
WEAK long stub_57() asm("_ZN11CAutomobile4LoadEv");
WEAK long stub_57() { return 0; }
WEAK long stub_58() asm("_ZN11CAutomobile4SaveEv");
WEAK long stub_58() { return 0; }
WEAK long stub_59() asm("_ZN11CAutomobile8OpenDoorEP4CPedi6eDoorsfb");
WEAK long stub_59() { return 0; }
WEAK long stub_60() asm("_ZN11CAutomobile8TeleportE7CVectorh");
WEAK long stub_60() { return 0; }
WEAK long stub_61() asm("_ZN11CAutomobile9ProcessAIERj");
WEAK long stub_61() { return 0; }
WEAK long stub_62() asm("_ZN11CAutomobileC2Eihh");
WEAK long stub_62() { return 0; }
WEAK long stub_63() asm("_ZN11CAutomobileD2Ev");
WEAK long stub_63() { return 0; }
WEAK long stub_64() asm("_ZN11CEventGroup3AddER6CEventb");
WEAK long stub_64() { return 0; }
WEAK long stub_65() asm("_ZN11CQuaternion3SetEP5RwV3df");
WEAK long stub_65() { return 0; }
WEAK long stub_66() asm("_ZN11CTheScripts18IsPlayerOnAMissionEv");
WEAK long stub_66() { return 0; }
WEAK long stub_67() asm("_ZN11FxManager_c14CreateFxSystemEPcP5RwV3dP11RwMatrixTagh");
WEAK long stub_67() { return 0; }
WEAK long stub_68() asm("_ZN11FxManager_c15DestroyFxSystemEP10FxSystem_c");
WEAK long stub_68() { return 0; }
WEAK long stub_69() asm("_ZN11FxPrtMult_cC1Efffffff");
WEAK long stub_69() { return 0; }
WEAK alignas(16) char stub_70[8192] asm("_ZN12CCutsceneMgr21ms_cutsceneProcessingE");
WEAK long stub_71() asm("_ZN12CEventDangerC1EP7CEntityf");
WEAK long stub_71() { return 0; }
WEAK long stub_72() asm("_ZN12CEventDangerD1Ev");
WEAK long stub_72() { return 0; }
WEAK long stub_73() asm("_ZN12CFireManager9StartFireEP7CEntityS1_fhja");
WEAK long stub_73() { return 0; }
WEAK long stub_74() asm("_ZN14CBouncingPanel12ProcessPanelEP8CVehicleP7RwFrame7CVectorS4_ff");
WEAK long stub_74() { return 0; }
WEAK long stub_75() asm("_ZN14CBouncingPanel8SetPanelEssf");
WEAK long stub_75() { return 0; }
WEAK long stub_76() asm("_ZN14CDamageManager13SetDoorStatusE6eDoorsj");
WEAK long stub_76() { return 0; }
WEAK long stub_77() asm("_ZN14CDamageManager13SetDoorStatusEij");
WEAK long stub_77() { return 0; }
WEAK long stub_78() asm("_ZN14CDamageManager14SetWheelStatusEij");
WEAK long stub_78() { return 0; }
WEAK long stub_79() asm("_ZN14CDamageManager17FuckCarCompletelyEb");
WEAK long stub_79() { return 0; }
WEAK long stub_80() asm("_ZN14CDamageManager17ResetDamageStatusEv");
WEAK long stub_80() { return 0; }
WEAK long stub_81() asm("_ZN14CDamageManager22SetAeroplaneCompStatusEij");
WEAK long stub_81() { return 0; }
WEAK long stub_82() asm("_ZN14CDamageManager23ProgressAeroplaneDamageEh");
WEAK long stub_82() { return 0; }
WEAK alignas(16) char stub_83[8192] asm("_ZN14MobileSettings8settingsE");
WEAK long stub_84() asm("_ZN16cHandlingDataMgr16GetFlyingPointerEh");
WEAK long stub_84() { return 0; }
WEAK long stub_85() asm("_ZN17CVehicleModelInfo12GetWheelPosnEiR7CVectorb");
WEAK long stub_85() { return 0; }
WEAK long stub_86() asm("_ZN17CVehicleModelInfo23GetOriginalCompPositionER7CVectori");
WEAK long stub_86() { return 0; }
WEAK long stub_87() asm("_ZN18CMotionBlurStreaks14RegisterStreakEyhhhh7CVectorS0_");
WEAK long stub_87() { return 0; }
WEAK long stub_88() asm("_ZN18CVisibilityPlugins25SetClumpForAllAtomicsFlagEP7RpClumpi");
WEAK long stub_88() { return 0; }
WEAK long stub_89() asm("_ZN21CAEVehicleAudioEntity9TerminateEv");
WEAK long stub_89() { return 0; }
WEAK long stub_90() asm("_ZN21CPedGroupIntelligence8AddEventER6CEvent");
WEAK long stub_90() { return 0; }
WEAK long stub_93() asm("_ZN4CHID9IsPressedE10HIDMappingPf");
WEAK long stub_93() { return 0; }
WEAK alignas(16) char stub_98[8192] asm("_ZN4CPad23NewMouseControllerStateE");
WEAK alignas(16) char stub_101[8192] asm("_ZN5CGame8currAreaE");
WEAK long stub_102() asm("_ZN5CHeliC1Eih");
WEAK long stub_102() { return 0; }
WEAK alignas(16) char stub_103[8192] asm("_ZN6CPools15ms_pVehiclePoolE");
WEAK long stub_104() asm("_ZN6CStats13IncrementStatEtf");
WEAK long stub_104() { return 0; }
WEAK alignas(16) char stub_105[8192] asm("_ZN6CTimer12ms_fTimeStepE");
WEAK alignas(16) char stub_106[8192] asm("_ZN6CTimer14m_FrameCounterE");
WEAK alignas(16) char stub_107[8192] asm("_ZN6CTimer22m_snTimeInMillisecondsE");
WEAK alignas(16) char stub_108[8192] asm("_ZN6CWorld13PlayerInFocusE");
WEAK long stub_109() asm("_ZN6CWorld14ClearScanCodesEv");
WEAK long stub_109() { return 0; }
WEAK alignas(16) char stub_110[8192] asm("_ZN6CWorld19ms_nCurrentScanCodeE");
WEAK long stub_112() asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
WEAK long stub_112() { return 0; }
WEAK long stub_113() asm("_ZN6CWorld25FindUnsuspectingTargetCarE7CVectorS0_");
WEAK long stub_113() { return 0; }
WEAK long stub_114() asm("_ZN6CWorld25FindUnsuspectingTargetPedE7CVectorS0_");
WEAK long stub_114() { return 0; }
WEAK long stub_115() asm("_ZN6CWorld3AddEP7CEntity");
WEAK long stub_115() { return 0; }
WEAK long stub_116() asm("_ZN6CWorld6RemoveEP7CEntity");
WEAK long stub_116() { return 0; }
WEAK alignas(16) char stub_117[8192] asm("_ZN6CWorld7PlayersE");
WEAK long stub_118() asm("_ZN7CCamera8CamShakeEffff");
WEAK long stub_118() { return 0; }
WEAK long stub_119() asm("_ZN7CDarkel26RegisterCarBlownUpByPlayerEP8CVehiclei");
WEAK long stub_119() { return 0; }
WEAK long stub_120() asm("_ZN7CEntity11GetColModelEv");
WEAK long stub_120() { return 0; }
WEAK long stub_121() asm("_ZN7CEntity11SetIsStaticEb");
WEAK long stub_121() { return 0; }
WEAK long stub_122() asm("_ZN7CEntity14CreateRwObjectEv");
WEAK long stub_122() { return 0; }
WEAK long stub_123() asm("_ZN7CEntity17RegisterReferenceEPPS_");
WEAK long stub_123() { return 0; }
WEAK long stub_124() asm("_ZN7CEntity21SetModelIndexNoCreateEj");
WEAK long stub_124() { return 0; }
WEAK long stub_125() asm("_ZN7CEntity3AddERK5CRect");
WEAK long stub_125() { return 0; }
WEAK long stub_126() asm("_ZN7CMatrix16SetTranslateOnlyEfff");
WEAK long stub_126() { return 0; }
WEAK long stub_127() asm("_ZN7CMatrix6AttachEP11RwMatrixTagb");
WEAK long stub_127() { return 0; }
WEAK long stub_128() asm("_ZN7CMatrix6UpdateEv");
WEAK long stub_128() { return 0; }
WEAK long stub_129() asm("_ZN7CMatrixD1Ev");
WEAK long stub_129() { return 0; }
WEAK long stub_130() asm("_ZN7CVector9NormaliseEv");
WEAK long stub_130() { return 0; }
WEAK alignas(16) char stub_131[8192] asm("_ZN8CCarCtrl19NumAmbulancesOnDutyE");
WEAK alignas(16) char stub_132[8192] asm("_ZN8CCarCtrl19NumFireTrucksOnDutyE");
WEAK long stub_133() asm("_ZN8CCarCtrl21JoinCarWithRoadSystemEP8CVehicle");
WEAK long stub_133() { return 0; }
WEAK long stub_134() asm("_ZN8CGeneral11GetATanOfXYEff");
WEAK long stub_134() { return 0; }
WEAK long stub_135() asm("_ZN8CShadows21StoreShadowForVehicleEP8CVehicle12VEH_SHD_TYPE");
WEAK long stub_135() { return 0; }
WEAK long stub_136() asm("_ZN8CVehicle13FlyingControlE12eFlightModelffff");
WEAK long stub_136() { return 0; }
WEAK long stub_137() asm("_ZN8CVehicle13SetupLightingEv");
WEAK long stub_137() { return 0; }
WEAK long stub_138() asm("_ZN8CVehicle14DeleteRwObjectEv");
WEAK long stub_138() { return 0; }
WEAK long stub_139() asm("_ZN8CVehicle14DoBoatSplashesEf");
WEAK long stub_139() { return 0; }
WEAK long stub_140() asm("_ZN8CVehicle14ProcessWeaponsEv");
WEAK long stub_140() { return 0; }
WEAK long stub_141() asm("_ZN8CVehicle14RemoveLightingEb");
WEAK long stub_141() { return 0; }
WEAK long stub_142() asm("_ZN8CVehicle15GetPlaneNumGunsEv");
WEAK long stub_142() { return 0; }
WEAK long stub_143() asm("_ZN8CVehicle15GetRideAnimDataEv");
WEAK long stub_143() { return 0; }
WEAK long stub_144() asm("_ZN8CVehicle15ProcessOpenDoorEP4CPedjjjf");
WEAK long stub_144() { return 0; }
WEAK long stub_145() asm("_ZN8CVehicle17KillPedsInVehicleEv");
WEAK long stub_145() { return 0; }
WEAK long stub_146() asm("_ZN8CVehicle18HeightAboveCeilingEf12eFlightModel");
WEAK long stub_146() { return 0; }
WEAK long stub_148() asm("_ZN8CVehicle19ProcessDrivingAnimsEP4CPedh");
WEAK long stub_148() { return 0; }
WEAK long stub_149() asm("_ZN8CVehicle20SetComponentRotationEP7RwFrameifb");
WEAK long stub_149() { return 0; }
WEAK long stub_150() asm("_ZN8CVehicle22ChangeLawEnforcerStateEh");
WEAK long stub_150() { return 0; }
WEAK long stub_151() asm("_ZN8CVehicle22SetComponentVisibilityEP7RwFramej");
WEAK long stub_151() { return 0; }
WEAK long stub_152() asm("_ZN8CVehicle30FlagToDestroyWhenNextProcessedEv");
WEAK long stub_152() { return 0; }
WEAK long stub_153() asm("_ZN8CVehicle30SpecialEntityPreCollisionStuffEP9CPhysicalbRbS2_S2_S2_");
WEAK long stub_153() { return 0; }
WEAK long stub_154() asm("_ZN8CVehicle31SpecialEntityCalcCollisionStepsERbS0_");
WEAK long stub_154() { return 0; }
WEAK long stub_155() asm("_ZN8CVehicle6RenderEv");
WEAK long stub_155() { return 0; }
WEAK long stub_156() asm("_ZN8CVehicle9PreRenderEv");
WEAK long stub_156() { return 0; }
WEAK long stub_157() asm("_ZN8CVehicledlEPv");
WEAK long stub_157() { return 0; }
WEAK long stub_158() asm("_ZN8CVehiclenwEm");
WEAK long stub_158() { return 0; }
WEAK alignas(16) char stub_159[8192] asm("_ZN8CWeather13WeatherRegionE");
WEAK alignas(16) char stub_160[8192] asm("_ZN8CWeather14NewWeatherTypeE");
WEAK alignas(16) char stub_161[8192] asm("_ZN8CWeather14OldWeatherTypeE");
WEAK long stub_162() asm("_ZN9CPhysical12ProcessShiftEv");
WEAK long stub_162() { return 0; }
WEAK long stub_163() asm("_ZN9CPhysical13TestCollisionEb");
WEAK long stub_163() { return 0; }
WEAK long stub_164() asm("_ZN9CPhysical16ProcessCollisionEv");
WEAK long stub_164() { return 0; }
WEAK long stub_165() asm("_ZN9CPhysical3AddEv");
WEAK long stub_165() { return 0; }
WEAK long stub_166() asm("_ZN9CPhysical6RemoveEv");
WEAK long stub_166() { return 0; }
WEAK alignas(16) char stub_167[8192] asm("_ZN9CPopCycle24m_bCurrentZoneIsGangAreaE");
WEAK long stub_168() asm("_ZNK11CAutomobile11IsDoorReadyE6eDoors");
WEAK long stub_168() { return 0; }
WEAK long stub_169() asm("_ZNK11CAutomobile11IsDoorReadyEj");
WEAK long stub_169() { return 0; }
WEAK long stub_170() asm("_ZNK11CAutomobile12IsDoorClosedE6eDoors");
WEAK long stub_170() { return 0; }
WEAK long stub_171() asm("_ZNK11CAutomobile12IsDoorClosedEj");
WEAK long stub_171() { return 0; }
WEAK long stub_172() asm("_ZNK11CAutomobile12IsOpenTopCarEv");
WEAK long stub_172() { return 0; }
WEAK long stub_173() asm("_ZNK11CAutomobile13IsDoorMissingE6eDoors");
WEAK long stub_173() { return 0; }
WEAK long stub_174() asm("_ZNK11CAutomobile13IsDoorMissingEj");
WEAK long stub_174() { return 0; }
WEAK long stub_175() asm("_ZNK11CAutomobile15IsDoorFullyOpenE6eDoors");
WEAK long stub_175() { return 0; }
WEAK long stub_176() asm("_ZNK11CAutomobile15IsDoorFullyOpenEj");
WEAK long stub_176() { return 0; }
WEAK long stub_177() asm("_ZNK11CAutomobile18GetHeightAboveRoadEv");
WEAK long stub_177() { return 0; }
WEAK long stub_178() asm("_ZNK11CAutomobile18IsComponentPresentEi");
WEAK long stub_178() { return 0; }
WEAK long stub_179() asm("_ZNK11CAutomobile22GetDooorAngleOpenRatioE6eDoors");
WEAK long stub_179() { return 0; }
WEAK long stub_180() asm("_ZNK11CAutomobile22GetDooorAngleOpenRatioEj");
WEAK long stub_180() { return 0; }
WEAK long stub_181() asm("_ZNK11CQuaternion3GetEP11RwMatrixTag");
WEAK long stub_181() { return 0; }
WEAK long stub_182() asm("_ZNK14CDamageManager22GetAeroplaneCompStatusEi");
WEAK long stub_182() { return 0; }
WEAK long stub_183() asm("_ZNK4CPed8IsPlayerEv");
WEAK long stub_183() { return 0; }
WEAK long stub_184() asm("_ZNK7CMatrix8UpdateRWEv");
WEAK long stub_184() { return 0; }
WEAK long stub_185() asm("_ZNK8CVehicle16CanPedJumpOutCarEP4CPed");
WEAK long stub_185() { return 0; }
WEAK long stub_186() asm("_ZNK8CVehicle16CanPedStepOutCarEb");
WEAK long stub_186() { return 0; }
WEAK long stub_187() asm("_ZNK8CVehicle20GetVehicleAppearanceEv");
WEAK long stub_187() { return 0; }
WEAK long stub_188() asm("_ZNK9CPhysical12GetBoundRectEv");
WEAK long stub_188() { return 0; }
WEAK alignas(16) char stub_189[8192] asm("_ZTI11CAutomobile");
WEAK long stub_190() asm("_ZmlRK7CMatrixRK7CVector");
WEAK long stub_190() { return 0; }
WEAK long stub_191() asm("_ZmlRK7CMatrixS1_");
WEAK long stub_191() { return 0; }
WEAK alignas(16) char stub_192[8192] asm("gFireManager");
WEAK alignas(16) char stub_193[8192] asm("g_fx");
WEAK alignas(16) char stub_194[8192] asm("g_fxMan");
WEAK alignas(16) char stub_195[8192] asm("mod_HandlingManager");

// Strong fakes for the input path (win over the weak stubs).
static int16 fakeSteerLR = 0, fakeSteerUD = 0;
static int16 fakeAccelerate = 0, fakeBrake = 0, fakeHandBrake = 0;
alignas(16) static char fakePadStorage[8192];
CPad* CPad::GetPad(int32) {
    return reinterpret_cast<CPad*>(fakePadStorage);
}
int16 CPad::GetSteeringLeftRight() { return fakeSteerLR; }
int16 CPad::GetSteeringUpDown() { return fakeSteerUD; }
int16 CPad::GetAccelerate() { return fakeAccelerate; }
int16 CPad::GetBrake() { return fakeBrake; }
int16 CPad::GetHandBrake() { return fakeHandBrake; }
int32 CHID::GetInputType() { return 0; }
bool FakeHidIsReleased(int32) asm("_ZN4CHID10IsReleasedE10HIDMapping");
bool FakeHidIsReleased(int32) { return false; }
float FakeFindGroundZ(float, float, float, bool* found,
                      CEntity**)
    asm("_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity");
float FakeFindGroundZ(float, float, float, bool* found,
                      CEntity**) {
    *found = false;
    return 0.0f;
}
bool CVehicle::CanVehicleBeDamaged(CEntity*, eWeaponType,
                                   uint8*) {
    return true;
}

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

extern char PlaneVtable[] asm("_ZTV6CPlane");
extern char VehiclePoolPtrStorage[]
    asm("_ZN6CPools15ms_pVehiclePoolE");
extern char TheCameraTestStorage[] asm("TheCamera");

struct RawPlane {
    alignas(16) uint8 storage[sizeof(CPlane)];
    CPlane* plane;
    RawPlane() {
        std::memset(storage, 0, sizeof(storage));
        *reinterpret_cast<void**>(storage) = PlaneVtable + 0x10;
        plane = reinterpret_cast<CPlane*>(storage);
    }
};

int main() {
    CHECK(sizeof(CPlane) == 0xC68);

    RawPlane raw;
    CPlane* plane = raw.plane;
    static tHandlingData handling;
    static tFlyingHandlingData flying;
    std::memset(static_cast<void*>(&handling), 0, sizeof(handling));
    std::memset(static_cast<void*>(&flying), 0, sizeof(flying));
    handling.fDragCoeff = 2.0f;
    handling.fSteeringLock = 30.0f;
    flying.fGearUpResMult = 0.5f;
    plane->pHandling = &handling;
    plane->pFlyingHandling = &flying;

    // Gear up/down.
    plane->SetGearUp();
    CHECK_NEAR(plane->m_fLGearAngle, 1.0f);
    CHECK_NEAR(plane->m_fAirResistance, 0.0005f);
    CHECK(plane->Damage.m_Wheel[0] == 2 &&
          plane->Damage.m_Wheel[3] == 2);
    plane->SetGearDown();
    CHECK_NEAR(plane->m_fLGearAngle, 0.0f);
    CHECK_NEAR(plane->m_fAirResistance, 0.001f);
    CHECK(plane->Damage.m_Wheel[0] == 0);

    // Fix / SetupDamageAfterLoad clear bIsDamaged.
    plane->m_nVehicleFlags.bIsDamaged = 1;
    handling.mFlags = 0x100;
    plane->Fix();
    CHECK(!plane->m_nVehicleFlags.bIsDamaged);
    plane->m_nVehicleFlags.bIsDamaged = 1;
    plane->SetupDamageAfterLoad();
    CHECK(!plane->m_nVehicleFlags.bIsDamaged);

    // Timer paths.
    CTimer::m_snTimeInMilliseconds = 100000;
    plane->IsAlreadyFlying();
    CHECK(plane->m_OnGroundTimer == 80000);
    plane->Render();
    CHECK(plane->DontUseSmallerRemovalRange == 103000);

    CHECK(!plane->SetUpWheelColModel(nullptr));
    CHECK(!plane->BurstTyre(0, false));
    plane->OpenDoor(nullptr, 2, FRONT_LEFT_DOOR, 0.5f, true);

    // Delayed blow-up: status >= 1, mission != 57.
    plane->m_nModelIndex = 512;
    plane->m_info.nStatus = 3;
    plane->m_nVehicleFlags.bCanBeDamaged = 1;
    plane->m_nHealth = 500.0f;
    plane->BlowUpCar(nullptr, 0);
    CHECK(plane->AutoPilot.Mission == 57);
    CHECK_NEAR(plane->m_nHealth, 0.0f);
    plane->m_info.nStatus = 0;
    plane->AutoPilot.Mission = 0;

    // Weapon damage: impulse zeroed, health unchanged.
    plane->m_nHealth = 1000.0f;
    plane->m_fMass = 5000.0f;
    static CMatrix identity;
    std::memset(static_cast<void*>(&identity), 0, sizeof(identity));
    identity.xx = identity.yy = identity.zz = 1.0f;
    plane->m_pMat = &identity;
    CVector hitPos(0.0f, 0.0f, 0.0f);
    plane->VehicleDamage(100.0f, 0, nullptr, &hitPos, nullptr,
                         static_cast<eWeaponType>(19));
    CHECK_NEAR(plane->m_nHealth, 1000.0f);
    // Non-listed weapon returns early too.
    plane->VehicleDamage(100.0f, 0, nullptr, &hitPos, nullptr,
                         static_cast<eWeaponType>(1));
    CHECK_NEAR(plane->m_nHealth, 1000.0f);

    // ProcessControlInputs: Hydra nozzle snap (quirk) and
    // gear instant toggle.
    CTimer::ms_fTimeStep = 1.0f;
    plane->m_nModelIndex = 520;
    plane->m_vecMoveSpeed = CVector(0.0f, 0.5f, 0.0f);
    plane->m_nSuspensionHydraulics = 5000;
    plane->m_fLGearAngle = 0.0f;
    for (int i = 0; i < 4; ++i)
        plane->m_aWheelRatios[i] = 1.0f;
    fakeAccelerate = 100;
    fakeBrake = 0;
    plane->ProcessControlInputs(0);
    CHECK(plane->m_nSuspensionHydraulics == 0);
    CHECK_NEAR(plane->m_fLGearAngle, 0.02f);
    CHECK(plane->Damage.m_Wheel[0] == 2);
    CHECK_NEAR(plane->m_fThrottleControl, 100.0f / 255.0f);

    // Zones from camera position (transform at +0x8).
    std::memset(TheCameraTestStorage, 0, 0x100);
    float* camPos =
        reinterpret_cast<float*>(TheCameraTestStorage + 0x8);
    camPos[0] = -1073.0f;
    camPos[1] = -675.0f;
    camPos[2] = 50.0f;
    CHECK(CPlane::AreWeInNoPlaneZone());
    camPos[0] = 0.0f;
    camPos[1] = 0.0f;
    camPos[2] = 0.0f;
    CHECK(!CPlane::AreWeInNoPlaneZone());
    CHECK(!CPlane::AreWeInNoBigPlaneZone());
    camPos[0] = 1522.0f;
    camPos[1] = -1237.0f;
    CHECK(CPlane::AreWeInNoBigPlaneZone());

    // CountPlanesAndHelis over a fake pool (stride 0xC68).
    alignas(16) static char poolObjects[4 * 0xC68];
    static int8 poolFlags[4];
    static char poolStorage[0x18];
    std::memset(poolObjects, 0, sizeof(poolObjects));
    poolFlags[0] = 0;
    poolFlags[1] = -1;
    poolFlags[2] = 0;
    poolFlags[3] = 0;
    *reinterpret_cast<char**>(poolStorage) = poolObjects;
    *reinterpret_cast<int8**>(poolStorage + 0x8) = poolFlags;
    *reinterpret_cast<int32*>(poolStorage + 0x10) = 4;
    *reinterpret_cast<char**>(VehiclePoolPtrStorage) =
        poolStorage;
    auto setType = [](int i, int32 type) {
        *reinterpret_cast<int32*>(poolObjects + i * 0xC68 +
                                  0x738) = type;
    };
    setType(0, 4);
    setType(1, 4);
    setType(2, 3);
    setType(3, 0);
    CHECK(CPlane::CountPlanesAndHelis() == 2);

    // Generation statics.
    CPlane::InitPlaneGenerationAndRemoval();
    CHECK(CPlane::GenPlane_Status == 0);
    CHECK(CPlane::GenPlane_Active);
    CPlane::SwitchAmbientPlanes(true);
    CHECK(CPlane::GenPlane_Active);

    // Ctor (base ctor and model-info calls are stubs).
    alignas(16) static uint8 ctorStorage[sizeof(CPlane)];
    std::memset(ctorStorage, 0, sizeof(ctorStorage));
    CPlane* built = new (ctorStorage) CPlane(520, 1);
    CHECK(built->m_vehicleType == 4);
    CHECK_NEAR(built->m_fScriptThrottleControl, 1.0f);
    CHECK_NEAR(built->m_LowestFlightHeight, 15.0f);
    CHECK(built->ExtendedRemovalRange == 255);
    CHECK(built->m_nSuspensionHydraulics == 5000);
    CHECK(!built->m_fxActive);
    CHECK(built->m_FiringRateMultiplier == 16);
    built->~CPlane();

    if (failures == 0)
        std::printf("test_plane: all checks passed\n");
    return failures ? 1 : 0;
}
