// Host tests for Bike.cpp (CBike, 58 ledger symbols).
// Externals are weak inert stubs; vtable/typeinfo of base
// classes are NOT stubbed (link with the real TUs or accept
// the weak storage below for _ZTI8CVehicle only when building
// standalone -- coordinator links the real Vehicle TU).
// CBike is exercised via a zeroed placement buffer: the ctor
// needs model/handling/audio externals, so pure functions are
// tested on manually-set fields. Reversed, NOT verified.
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Vehicles/Bike.h"

#define WEAK __attribute__((weak))

WEAK alignas(16) char stub_0[65536] asm("TheCamera");
WEAK long stub_1() asm("_Z10TestMatrixP11RwMatrixTag");
WEAK long stub_1() { return 0; }
WEAK long stub_2() asm("_Z11Multiply3x3RK7CMatrixRK7CVector");
WEAK long stub_2() { return 0; }
WEAK long stub_3() asm("_Z11Multiply3x3RK7CVectorRK7CMatrix");
WEAK long stub_3() { return 0; }
WEAK long stub_4() asm("_Z12CrossProductRK7CVectorS1_");
WEAK long stub_4() { return 0; }
WEAK long stub_5() asm("_Z12RtQuatRotateP6RtQuatPK5RwV3df15RwOpCombineType");
WEAK long stub_5() { return 0; }
WEAK long stub_6() asm("_Z13FindPlayerPedi");
WEAK long stub_6() { return 0; }
WEAK long stub_7() asm("_Z13RwFrameGetLTMP7RwFrame");
WEAK long stub_7() { return 0; }
WEAK long stub_8() asm("_Z16RwRenderStateGet13RwRenderStatePv");
WEAK long stub_8() { return 0; }
WEAK long stub_9() asm("_Z16RwRenderStateSet13RwRenderStatePv");
WEAK long stub_9() { return 0; }
WEAK long stub_10() asm("_Z17FindPlayerVehicleib");
WEAK long stub_10() { return 0; }
WEAK long stub_11() asm("_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi");
WEAK long stub_11() { return 0; }
WEAK long stub_12() asm("_Z17RwMatrixTransformP11RwMatrixTagPKS_15RwOpCombineType");
WEAK long stub_12() { return 0; }
WEAK long stub_13() asm("_Z19GetEventGlobalGroupv");
WEAK long stub_13() { return 0; }
WEAK long stub_14() asm("_Z29GetAnimHierarchyFromSkinClumpP7RpClump");
WEAK long stub_14() { return 0; }
WEAK long stub_15() asm("_Z29RpAnimBlendGetNextAssociationP21CAnimBlendAssociationj");
WEAK long stub_15() { return 0; }
WEAK long stub_16() asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
WEAK long stub_16() { return 0; }
WEAK long stub_17() asm("_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy");
WEAK long stub_17() { return 0; }
WEAK long stub_18() asm("_Z35RpAnimBlendClumpGetFirstAssociationP7RpClumpj");
WEAK long stub_18() { return 0; }
WEAK long stub_19() asm("_ZN10CColSphere3SetEfRK7CVectorhhh");
WEAK long stub_19() { return 0; }
WEAK long stub_20() asm("_ZN10CCollision16ProcessColModelsERK7CMatrixR9CColModelS2_S4_P9CColPointS6_Pfb");
WEAK long stub_20() { return 0; }
WEAK long stub_21() asm("_ZN10CCullZones18CamStairsForPlayerEv");
WEAK long stub_21() { return 0; }
WEAK long stub_22() asm("_ZN10CCullZones29DoExtraAirResistanceForPlayerEv");
WEAK long stub_22() { return 0; }
WEAK long stub_23() asm("_ZN10CCullZones36FindZoneWithStairsAttributeForPlayerEv");
WEAK long stub_23() { return 0; }
WEAK long stub_24() asm("_ZN10CExplosion12AddExplosionEP7CEntityS1_14eExplosionType7CVectorjhfh");
WEAK long stub_24() { return 0; }
WEAK alignas(16) char stub_25[65536] asm("_ZN10CGameLogic9SkipStateE");
WEAK long stub_26() asm("_ZN10CMemoryMgr6MallocEm");
WEAK long stub_26() { return 0; }
WEAK alignas(16) char stub_27[65536] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
WEAK long stub_28() asm("_ZN10CPlaceable14AllocateMatrixEv");
WEAK long stub_28() { return 0; }
WEAK long stub_29() asm("_ZN10CPlayerPed17ResetPlayerBreathEv");
WEAK long stub_29() { return 0; }
WEAK long stub_30() asm("_ZN10CPlayerPed18HandlePlayerBreathEbf");
WEAK long stub_30() { return 0; }
WEAK long stub_31() asm("_ZN10CPlayerPed20SetWantedLevelNoDropEi");
WEAK long stub_31() { return 0; }
WEAK long stub_32() asm("_ZN10CPlayerPed25KeepAreaAroundPlayerClearEv");
WEAK long stub_32() { return 0; }
WEAK alignas(16) char stub_33[65536] asm("_ZN10CTimeCycle16m_CurrentColoursE");
WEAK long stub_34() asm("_ZN10FxSystem_c4KillEv");
WEAK long stub_34() { return 0; }
WEAK long stub_35() asm("_ZN10FxSystem_c4PlayEv");
WEAK long stub_35() { return 0; }
WEAK long stub_36() asm("_ZN11CEventGroup3AddER6CEventb");
WEAK long stub_36() { return 0; }
WEAK long stub_37() asm("_ZN11CQuaternion3SetEP5RwV3df");
WEAK long stub_37() { return 0; }
WEAK long stub_38() asm("_ZN11FxManager_c14CreateFxSystemEPcP5RwV3dP11RwMatrixTagh");
WEAK long stub_38() { return 0; }
WEAK long stub_39() asm("_ZN12CAnimManager12AddAnimationEP7RpClump12AssocGroupId11AnimationId");
WEAK long stub_39() { return 0; }
WEAK long stub_40() asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
WEAK long stub_40() { return 0; }
WEAK alignas(16) char stub_41[65536] asm("_ZN12CAnimManager14ms_aAnimBlocksE");
WEAK long stub_42() asm("_ZN12CEventDamageC1EP7CEntityj11eWeaponType14ePedPieceTypeshbb");
WEAK long stub_42() { return 0; }
WEAK long stub_43() asm("_ZN12CEventDamageD1Ev");
WEAK long stub_43() { return 0; }
WEAK long stub_44() asm("_ZN12CPointLights8AddLightEh7CVectorS0_ffffhbP7CEntity");
WEAK long stub_44() { return 0; }
WEAK long stub_45() asm("_ZN13CRideAnimDataC1Ev");
WEAK long stub_45() { return 0; }
WEAK long stub_46() asm("_ZN13CRideAnimDataD1Ev");
WEAK long stub_46() { return 0; }
WEAK long stub_47() asm("_ZN13cTransmission25CalculateGearForSimpleCarEfRh");
WEAK long stub_47() { return 0; }
WEAK long stub_48() asm("_ZN13cTransmission29CalculateDriveAccelerationERKfRhRfS2_PfS3_hhb");
WEAK long stub_48() { return 0; }
WEAK long stub_49() asm("_ZN14SurfaceInfos_c12GetRoughnessEj");
WEAK long stub_49() { return 0; }
WEAK long stub_50() asm("_ZN14SurfaceInfos_c15GetSkidmarkTypeEj");
WEAK long stub_50() { return 0; }
WEAK long stub_51() asm("_ZN14SurfaceInfos_c16GetAdhesionGroupEj");
WEAK long stub_51() { return 0; }
WEAK long stub_52() asm("_ZN14SurfaceInfos_c16GetAdhesiveLimitER9CColPoint");
WEAK long stub_52() { return 0; }
WEAK long stub_53() asm("_ZN14SurfaceInfos_c16GetWetMultiplierEj");
WEAK long stub_53() { return 0; }
WEAK long stub_54() asm("_ZN15CClumpModelInfo14FillFrameArrayEP7RpClumpPP7RwFrame");
WEAK long stub_54() { return 0; }
WEAK long stub_55() asm("_ZN16cHandlingDataMgr16GetFlyingPointerEh");
WEAK long stub_55() { return 0; }
WEAK long stub_56() asm("_ZN17CVehicleModelInfo19ChooseVehicleColourERhS0_S0_S0_i");
WEAK long stub_56() { return 0; }
WEAK alignas(16) char stub_57[65536] asm("_ZN17CVehicleRecording9bUseCarAIE");
WEAK long stub_58() asm("_ZN18CEventKnockOffBikeC1EP8CVehicleRK7CVectorS4_ff11eWeaponTypeaiP4CPedbb");
WEAK long stub_58() { return 0; }
WEAK long stub_59() asm("_ZN18CEventKnockOffBikeD1Ev");
WEAK long stub_59() { return 0; }
WEAK long stub_60() asm("_ZN18CVisibilityPlugins25SetClumpForAllAtomicsFlagEP7RpClumpi");
WEAK long stub_60() { return 0; }
WEAK long stub_61() asm("_ZN19CEventVehicleOnFireC1EP8CVehicle");
WEAK long stub_61() { return 0; }
WEAK long stub_62() asm("_ZN19CEventVehicleOnFireD1Ev");
WEAK long stub_62() { return 0; }
WEAK long stub_63() asm("_ZN21CAEVehicleAudioEntity10InitialiseEP7CEntity");
WEAK long stub_63() { return 0; }
WEAK long stub_64() asm("_ZN21CAEVehicleAudioEntity13AddAudioEventEif");
WEAK long stub_64() { return 0; }
WEAK long stub_65() asm("_ZN21CAEVehicleAudioEntity7ServiceEv");
WEAK long stub_65() { return 0; }
WEAK long stub_66() asm("_ZN21CAEVehicleAudioEntity9TerminateEv");
WEAK long stub_66() { return 0; }
WEAK long stub_67() asm("_ZN21CAnimBlendAssociation14SetCurrentTimeEf");
WEAK long stub_67() { return 0; }
// Correct-symbol weak stubs kept ONLY in this test: pulling the real
// PedDamageResponseCalculator TU (and its dependency chain) into the
// test_bike fixture segfaults in an exit handler after main passes
// (TERAMATI 2026-12-19; which dependency TU is BELUM TERBUKTI).
// test_automobile links the real definitions (nm T) and exits clean.
WEAK long stub_68() asm("_ZN28CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR18CPedDamageResponseb");
WEAK long stub_68() { return 0; }
WEAK long stub_69() asm("_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf11eWeaponType14ePedPieceTypesb");
WEAK long stub_69() { return 0; }
WEAK long stub_70() asm("_ZN28CPedDamageResponseCalculatorD1Ev");
WEAK long stub_70() { return 0; }
WEAK long stub_71() asm("_ZN4CPad10StartShakeEshj");
WEAK long stub_71() { return 0; }
WEAK long stub_72() asm("_ZN4CPad12GetHandBrakeEv");
WEAK long stub_72() { return 0; }
WEAK long stub_73() asm("_ZN4CPad13GetAccelerateEv");
WEAK long stub_73() { return 0; }
WEAK long stub_74() asm("_ZN4CPad14GetExitVehicleEv");
WEAK long stub_74() { return 0; }
WEAK long stub_75() asm("_ZN4CPad17GetSteeringUpDownEv");
WEAK long stub_75() { return 0; }
WEAK long stub_76() asm("_ZN4CPad20GetSteeringLeftRightEv");
WEAK long stub_76() { return 0; }
WEAK long stub_77() asm("_ZN4CPad6GetPadEi");
WEAK long stub_77() { return 0; }
WEAK long stub_78() asm("_ZN4CPad7UseBombEv");
WEAK long stub_78() { return 0; }
WEAK long stub_79() asm("_ZN4CPad8GetBrakeEv");
WEAK long stub_79() { return 0; }
WEAK long stub_80() asm("_ZN4CPed17GetLocalDirectionERK9CVector2D");
WEAK long stub_80() { return 0; }
WEAK long stub_81() asm("_ZN4CPed18GetBikeRidingSkillEv");
WEAK long stub_81() { return 0; }
WEAK long stub_82() asm("_ZN4CPed3SayEtjfhhh");
WEAK long stub_82() { return 0; }
WEAK long stub_83() asm("_ZN6CCarAI11UpdateCarAIEP8CVehicle");
WEAK long stub_83() { return 0; }
WEAK alignas(16) char stub_84[65536] asm("_ZN6CCheat15m_aCheatsActiveE");
WEAK alignas(16) char stub_85[65536] asm("_ZN6CPedIK7XaxisIKE");
WEAK alignas(16) char stub_86[65536] asm("_ZN6CPedIK7YaxisIKE");
WEAK alignas(16) char stub_88[65536] asm("_ZN6CTimer12ms_fTimeStepE");
WEAK alignas(16) char stub_89[65536] asm("_ZN6CTimer22m_snTimeInMillisecondsE");
WEAK alignas(16) char stub_90[65536] asm("_ZN6CTimer22ms_fTimeStepNonClippedE");
WEAK long stub_91() asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly");
WEAK long stub_91() { return 0; }
WEAK alignas(16) char stub_92[65536] asm("_ZN6CWorld20bForceProcessControlE");
WEAK long stub_93() asm("_ZN6CWorld3AddEP7CEntity");
WEAK long stub_93() { return 0; }
WEAK long stub_94() asm("_ZN6CWorld6RemoveEP7CEntity");
WEAK long stub_94() { return 0; }
WEAK long stub_95() asm("_ZN7CCamera8CamShakeEffff");
WEAK long stub_95() { return 0; }
WEAK long stub_96() asm("_ZN7CDarkel26RegisterCarBlownUpByPlayerEP8CVehiclei");
WEAK long stub_96() { return 0; }
WEAK long stub_97() asm("_ZN7CEntity11GetColModelEv");
WEAK long stub_97() { return 0; }
WEAK long stub_98() asm("_ZN7CEntity11SetIsStaticEb");
WEAK long stub_98() { return 0; }
WEAK long stub_99() asm("_ZN7CEntity14CreateRwObjectEv");
WEAK long stub_99() { return 0; }
WEAK long stub_100() asm("_ZN7CEntity15PruneReferencesEv");
WEAK long stub_100() { return 0; }
WEAK long stub_101() asm("_ZN7CEntity17RegisterReferenceEPPS_");
WEAK long stub_101() { return 0; }
WEAK long stub_102() asm("_ZN7CEntity21SetModelIndexNoCreateEj");
WEAK long stub_102() { return 0; }
WEAK long stub_103() asm("_ZN7CEntity3AddERK5CRect");
WEAK long stub_103() { return 0; }
WEAK long stub_104() asm("_ZN7CMatrix10SetRotateXEf");
WEAK long stub_104() { return 0; }
WEAK long stub_105() asm("_ZN7CMatrix12SetTranslateEfff");
WEAK long stub_105() { return 0; }
WEAK long stub_106() asm("_ZN7CMatrix6AttachEP11RwMatrixTagb");
WEAK long stub_106() { return 0; }
WEAK long stub_107() asm("_ZN7CMatrix6UpdateEv");
WEAK long stub_107() { return 0; }
WEAK long stub_108() asm("_ZN7CMatrix7RotateYEf");
WEAK long stub_108() { return 0; }
WEAK long stub_109() asm("_ZN7CMatrix8SetUnityEv");
WEAK long stub_109() { return 0; }
WEAK long stub_110() asm("_ZN7CMatrix9SetRotateEfff");
WEAK long stub_110() { return 0; }
WEAK long stub_111() asm("_ZN7CMatrixC1EP11RwMatrixTagb");
WEAK long stub_111() { return 0; }
WEAK long stub_112() asm("_ZN7CMatrixC1ERKS_");
WEAK long stub_112() { return 0; }
WEAK long stub_113() asm("_ZN7CMatrixD1Ev");
WEAK long stub_113() { return 0; }
WEAK long stub_114() asm("_ZN7CMatrixaSERKS_");
WEAK long stub_114() { return 0; }
WEAK long stub_115() asm("_ZN7CVector9NormaliseEv");
WEAK long stub_115() { return 0; }
WEAK long stub_116() asm("_ZN8CCarCtrl16ScanForPedDangerEP8CVehicle");
WEAK long stub_116() { return 0; }
WEAK long stub_117() asm("_ZN8CCarCtrl16UpdateCarOnRailsEP8CVehicle");
WEAK long stub_117() { return 0; }
WEAK long stub_118() asm("_ZN8CCarCtrl21SteerAICarWithPhysicsEP8CVehicle");
WEAK long stub_118() { return 0; }
WEAK long stub_119() asm("_ZN8CCarCtrl22MapCouldMoveInThisAreaEff");
WEAK long stub_119() { return 0; }
WEAK long stub_120() asm("_ZN8CCarCtrl26SwitchVehicleToRealPhysicsEP8CVehicle");
WEAK long stub_120() { return 0; }
WEAK long stub_121() asm("_ZN8CCoronas14RegisterCoronaEmP7CEntityhhhhRK7CVectorffhhhhhfbfbfbb");
WEAK long stub_121() { return 0; }
WEAK long stub_122() asm("_ZN8CShadows21StoreShadowForVehicleEP8CVehicle11eVehShdType");
WEAK long stub_122() { return 0; }
WEAK long stub_123() asm("_ZN8CVehicle10SetTowLinkEPS_b");
WEAK long stub_123() { return 0; }
WEAK long stub_124() asm("_ZN8CVehicle12ActivateBombEv");
WEAK long stub_124() { return 0; }
WEAK long stub_125() asm("_ZN8CVehicle12BreakTowLinkEv");
WEAK long stub_125() { return 0; }
WEAK long stub_126() asm("_ZN8CVehicle12GetTowBarPosER7CVectorbPS_");
WEAK long stub_126() { return 0; }
WEAK long stub_127() asm("_ZN8CVehicle13SetModelIndexEj");
WEAK long stub_127() { return 0; }
WEAK long stub_128() asm("_ZN8CVehicle13SetupLightingEv");
WEAK long stub_128() { return 0; }
WEAK long stub_129() asm("_ZN8CVehicle14DeleteRwObjectEv");
WEAK long stub_129() { return 0; }
WEAK long stub_130() asm("_ZN8CVehicle14GetTowHitchPosER7CVectorbPS_");
WEAK long stub_130() { return 0; }
WEAK long stub_131() asm("_ZN8CVehicle14RemoveLightingEb");
WEAK long stub_131() { return 0; }
WEAK long stub_132() asm("_ZN8CVehicle15DoHeadLightBeamEiR7CMatrixh");
WEAK long stub_132() { return 0; }
WEAK long stub_133() asm("_ZN8CVehicle15DoVehicleLightsER7CMatrixj");
WEAK long stub_133() { return 0; }
WEAK long stub_134() asm("_ZN8CVehicle15ProcessCarAlarmEv");
WEAK long stub_134() { return 0; }
WEAK long stub_135() asm("_ZN8CVehicle16ProcessBikeWheelER7CVectorS1_S1_S1_iffffcPfP11tWheelState17eBikeWheelSpecialt");
WEAK long stub_135() { return 0; }
WEAK long stub_136() asm("_ZN8CVehicle16UpdateClumpAlphaEv");
WEAK long stub_136() { return 0; }
WEAK long stub_137() asm("_ZN8CVehicle17GetNewSteeringAmtEv");
WEAK long stub_137() { return 0; }
WEAK long stub_138() asm("_ZN8CVehicle17KillPedsInVehicleEv");
WEAK long stub_138() { return 0; }
WEAK long stub_139() asm("_ZN8CVehicle18DoDriveByShootingsEv");
WEAK long stub_139() { return 0; }
WEAK long stub_140() asm("_ZN8CVehicle19AddExhaustParticlesEv");
WEAK long stub_140() { return 0; }
WEAK long stub_141() asm("_ZN8CVehicle19ProcessSirenAndHornEb");
WEAK long stub_141() { return 0; }
WEAK long stub_142() asm("_ZN8CVehicle19ReduceVehicleDamageERf");
WEAK long stub_142() { return 0; }
WEAK long stub_143() asm("_ZN8CVehicle20ProcessWheelRotationE11tWheelStateRK7CVectorS3_f");
WEAK long stub_143() { return 0; }
WEAK long stub_144() asm("_ZN8CVehicle22ChangeLawEnforcerStateEh");
WEAK long stub_144() { return 0; }
WEAK long stub_145() asm("_ZN8CVehicle23ActivateBombWhenEnteredEv");
WEAK long stub_145() { return 0; }
WEAK long stub_146() asm("_ZN8CVehicle23AddMovingCollisionSpeedER7CVector");
WEAK long stub_146() { return 0; }
WEAK long stub_147() asm("_ZN8CVehicle23AddSingleWheelParticlesE11tWheelStatejffP9CColPointP7CVectorfijPbj");
WEAK long stub_147() { return 0; }
WEAK long stub_148() asm("_ZN8CVehicle23ProcessDelayedExplosionEv");
WEAK long stub_148() { return 0; }
WEAK alignas(16) char stub_149[65536] asm("_ZN8CVehicle23ms_fRailTrackResistanceE");
WEAK long stub_150() asm("_ZN8CVehicle25BlowUpCarCutSceneNoExtrasEbbbb");
WEAK long stub_150() { return 0; }
WEAK long stub_151() asm("_ZN8CVehicle26AddDamagedVehicleParticlesEv");
WEAK long stub_151() { return 0; }
WEAK long stub_152() asm("_ZN8CVehicle30FlagToDestroyWhenNextProcessedEv");
WEAK long stub_152() { return 0; }
WEAK long stub_153() asm("_ZN8CVehicle30SpecialEntityPreCollisionStuffEP9CPhysicalbRbS2_S2_S2_");
WEAK long stub_153() { return 0; }
WEAK long stub_154() asm("_ZN8CVehicle31SpecialEntityCalcCollisionStepsERbS0_");
WEAK long stub_154() { return 0; }
WEAK long stub_155() asm("_ZN8CVehicle4LoadEv");
WEAK long stub_155() { return 0; }
WEAK long stub_156() asm("_ZN8CVehicle4SaveEv");
WEAK long stub_156() { return 0; }
WEAK long stub_157() asm("_ZN8CVehicle6RenderEv");
WEAK long stub_157() { return 0; }
WEAK long stub_158() asm("_ZN8CVehicle8OpenDoorEP4CPedi6eDoorsfb");
WEAK long stub_158() { return 0; }
WEAK long stub_159() asm("_ZN8CVehicle9PreRenderEv");
WEAK long stub_159() { return 0; }
WEAK long stub_160() asm("_ZN8CVehicleC2Eh");
WEAK long stub_160() { return 0; }
WEAK long stub_161() asm("_ZN8CVehicleD2Ev");
WEAK long stub_161() { return 0; }
WEAK long stub_162() asm("_ZN8CVehicledlEPv");
WEAK long stub_162() { return 0; }
WEAK alignas(16) char stub_163[65536] asm("_ZN8CWeather8WetRoadsE");
WEAK long stub_164() asm("_ZN9CColPointaSERKS_");
WEAK long stub_164() { return 0; }
WEAK long stub_165() asm("_ZN9CPhysical11SkipPhysicsEv");
WEAK long stub_165() { return 0; }
WEAK long stub_166() asm("_ZN9CPhysical12ProcessShiftEv");
WEAK long stub_166() { return 0; }
WEAK long stub_167() asm("_ZN9CPhysical13TestCollisionEb");
WEAK long stub_167() { return 0; }
WEAK long stub_168() asm("_ZN9CPhysical14ApplyMoveForceE7CVector");
WEAK long stub_168() { return 0; }
WEAK long stub_169() asm("_ZN9CPhysical14ApplyMoveSpeedEv");
WEAK long stub_169() { return 0; }
WEAK long stub_170() asm("_ZN9CPhysical14ApplyTurnForceE7CVectorS0_");
WEAK long stub_170() { return 0; }
WEAK long stub_171() asm("_ZN9CPhysical14ApplyTurnSpeedEv");
WEAK long stub_171() { return 0; }
WEAK long stub_172() asm("_ZN9CPhysical14CheckCollisionEv");
WEAK long stub_172() { return 0; }
WEAK long stub_173() asm("_ZN9CPhysical14ProcessControlEv");
WEAK long stub_173() { return 0; }
WEAK long stub_174() asm("_ZN9CPhysical16ProcessCollisionEv");
WEAK long stub_174() { return 0; }
WEAK long stub_175() asm("_ZN9CPhysical18AddCollisionRecordEP7CEntity");
WEAK long stub_175() { return 0; }
WEAK long stub_176() asm("_ZN9CPhysical20ApplySpringCollisionEfR7CVectorS1_ffRf");
WEAK long stub_176() { return 0; }
WEAK long stub_177() asm("_ZN9CPhysical20ApplySpringDampeningEffR7CVectorS1_S1_");
WEAK long stub_177() { return 0; }
WEAK long stub_178() asm("_ZN9CPhysical23ApplySpringCollisionAltEfR7CVectorS1_ffS1_Rf");
WEAK long stub_178() { return 0; }
WEAK long stub_179() asm("_ZN9CPhysical3AddEv");
WEAK long stub_179() { return 0; }
WEAK long stub_180() asm("_ZN9CPhysical6RemoveEv");
WEAK long stub_180() { return 0; }
WEAK long stub_181() asm("_ZN9CPhysical8GetSpeedE7CVector");
WEAK long stub_181() { return 0; }
WEAK long stub_182() asm("_ZN9cBuoyancy15ProcessBuoyancyEP9CPhysicalfP7CVectorS3_");
WEAK long stub_182() { return 0; }
WEAK long stub_183() asm("_ZNK11CQuaternion3GetEP11RwMatrixTag");
WEAK long stub_183() { return 0; }
WEAK long stub_184() asm("_ZNK12CEventDamage10AffectsPedEP4CPed");
WEAK long stub_184() { return 0; }
WEAK long stub_185() asm("_ZNK12CTaskManager13GetActiveTaskEv");
WEAK long stub_185() { return 0; }
WEAK long stub_186() asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
WEAK long stub_186() { return 0; }
WEAK long stub_187() asm("_ZNK4CPed8IsPlayerEv");
WEAK long stub_187() { return 0; }
WEAK long stub_188() asm("_ZNK5CTask11GetTaskTypeEv");
WEAK long stub_188() { return 0; }
WEAK long stub_189() asm("_ZNK7CMatrix8UpdateRWEv");
WEAK long stub_189() { return 0; }
WEAK long stub_190() asm("_ZNK8CVehicle12IsOpenTopCarEv");
WEAK long stub_190() { return 0; }
WEAK long stub_191() asm("_ZNK8CVehicle16CanPedJumpOutCarEP4CPed");
WEAK long stub_191() { return 0; }
WEAK long stub_192() asm("_ZNK8CVehicle16CanPedStepOutCarEb");
WEAK long stub_192() { return 0; }
WEAK long stub_193() asm("_ZNK8CVehicle22GetDooorAngleOpenRatioE6eDoors");
WEAK long stub_193() { return 0; }
WEAK long stub_194() asm("_ZNK8CVehicle22GetDooorAngleOpenRatioEj");
WEAK long stub_194() { return 0; }
WEAK long stub_195() asm("_ZNK9CPhysical12GetBoundRectEv");
WEAK long stub_195() { return 0; }
WEAK long stub_196() asm("_ZmlRK7CMatrixRK7CVector");
WEAK long stub_196() { return 0; }
WEAK long stub_197() asm("_ZmlRK7CMatrixS1_");
WEAK long stub_197() { return 0; }
WEAK long stub_198() asm("__gxx_personality_v0");
WEAK long stub_198() { return 0; }
WEAK alignas(16) char stub_199[65536] asm("fBikeBurstFallSpeed");
WEAK alignas(16) char stub_200[65536] asm("fBikeBurstFallSpeedPlayer");
WEAK alignas(16) char stub_201[65536] asm("fBikeBurstForceMult");
WEAK alignas(16) char stub_202[65536] asm("g_fxMan");
WEAK alignas(16) char stub_203[65536] asm("g_surfaceInfos");
WEAK alignas(16) char stub_204[65536] asm("mod_Buoyancy");
WEAK alignas(16) char stub_205[65536] asm("mod_HandlingManager");
WEAK long stub_206() asm("sincosf");
WEAK long stub_206() { return 0; }
WEAK alignas(16) char stub_207[65536] asm("vecBmxHandleBarPos");
WEAK alignas(16) char stub_208[65536] asm("vecChopperHandleBarPos");
WEAK alignas(16) char stub_209[65536] asm("vecMtbHandleBarPos");
WEAK alignas(16) char stub_210[65536] asm("vecTestResistance");
WEAK alignas(16) char stub_211[65536] asm("vecTweakHandleBarPos2");

WEAK alignas(16) char stub_212[65536] asm("AEAmbienceTrackManager");
WEAK alignas(16) char stub_213[65536] asm("AECutsceneTrackManager");
WEAK alignas(16) char stub_214[65536] asm("AERadioTrackManager");
WEAK alignas(16) char stub_215[65536] asm("AESmoothFadeThread");
WEAK alignas(16) char stub_216[65536] asm("AESoundManager");
WEAK alignas(16) char stub_217[65536] asm("AmmoForWeapon_OnStreet");
WEAK alignas(16) char stub_218[65536] asm("AudioSetHRTF");
WEAK alignas(16) char stub_219[65536] asm("CAR_BALANCE_MULT");
WEAK alignas(16) char stub_220[65536] asm("COLMISSIONMARKER");
WEAK alignas(16) char stub_221[65536] asm("COLMISSIONTORUS");
WEAK alignas(16) char stub_222[65536] asm("COLMISSIONTUBE");
WEAK alignas(16) char stub_223[65536] asm("CloudColor");
WEAK alignas(16) char stub_224[65536] asm("CurrentScriptName");
WEAK alignas(16) char stub_225[65536] asm("DEFAULT_COLLISION_EXTENDLIMIT");
WEAK alignas(16) char stub_226[65536] asm("DataFence");
WEAK alignas(16) char stub_227[65536] asm("DoingCheckpointLoad");
WEAK alignas(16) char stub_228[65536] asm("FrontEndFilenames");
WEAK alignas(16) char stub_229[65536] asm("HudColour");
WEAK alignas(16) char stub_230[65536] asm("IsMissionLoad");
WEAK alignas(16) char stub_231[65536] asm("IsMissionSave");
WEAK alignas(16) char stub_232[65536] asm("IsOddJob");
WEAK alignas(16) char stub_233[65536] asm("LIGHT_AI_LEVEL_MAX");
WEAK alignas(16) char stub_234[65536] asm("LIGHT_AI_SCALE_RANGE");
WEAK alignas(16) char stub_235[65536] asm("LIGHT_AI_SCALE_RANGE2");
WEAK alignas(16) char stub_236[65536] asm("MAX_DISTANCE_PED_SHADOWS_SQR");
WEAK alignas(16) char stub_237[65536] asm("MI_BEACHTOWEL01");
WEAK alignas(16) char stub_238[65536] asm("MI_BEACHTOWEL04");
WEAK alignas(16) char stub_239[65536] asm("MI_GANG_SMOKE");
WEAK alignas(16) char stub_240[65536] asm("MI_GASSTATION");
WEAK alignas(16) char stub_241[65536] asm("MI_HYDRAULICS");
WEAK alignas(16) char stub_242[65536] asm("MI_NITRO_BOTTLE_DOUBLE");
WEAK alignas(16) char stub_243[65536] asm("MI_NITRO_BOTTLE_LARGE");
WEAK alignas(16) char stub_244[65536] asm("MI_NITRO_BOTTLE_SMALL");
WEAK alignas(16) char stub_245[65536] asm("MI_OFFROAD_WHEEL");
WEAK alignas(16) char stub_246[65536] asm("MI_STEREO_UPGRADE");
WEAK alignas(16) char stub_247[65536] asm("MI_TELLY");
WEAK alignas(16) char stub_248[65536] asm("PACKER_COL_PIVOT");
WEAK alignas(16) char stub_249[65536] asm("PLAYER_SPRINT_SET");
WEAK alignas(16) char stub_250[65536] asm("PLAYER_SPRINT_THRESHOLD");
WEAK alignas(16) char stub_251[65536] asm("PauseOpenSLES");
WEAK alignas(16) char stub_252[65536] asm("PcSaveHelper");
WEAK alignas(16) char stub_253[65536] asm("PostLoadingTimer");
WEAK alignas(16) char stub_254[65536] asm("ROLL_ONTO_WHEELS_FORCE");
WEAK alignas(16) char stub_255[65536] asm("RadarBlipSpriteFilenames");
WEAK alignas(16) char stub_256[65536] asm("RwIm2DGetFarScreenZ");
WEAK alignas(16) char stub_257[65536] asm("RwIm2DRenderIndexedPrimitive_BUGFIX");
WEAK alignas(16) char stub_258[65536] asm("RwIm2DRenderPrimitive_BUGFIX");
WEAK alignas(16) char stub_259[65536] asm("RwRenderStateSet");
WEAK alignas(16) char stub_260[65536] asm("RwTextureDestroy");
WEAK alignas(16) char stub_261[65536] asm("STEALTH_KILL_RANGE");
WEAK alignas(16) char stub_262[65536] asm("SaveGameFromMenu");
WEAK alignas(16) char stub_263[65536] asm("SaveGameStateType");
WEAK alignas(16) char stub_264[65536] asm("SaveStreamedScripts");
WEAK alignas(16) char stub_265[65536] asm("ScriptParams");
WEAK alignas(16) char stub_266[65536] asm("TIGER_GUNFIRE_RATE");
WEAK alignas(16) char stub_267[65536] asm("TIGER_GUN_POS");
WEAK alignas(16) char stub_268[65536] asm("TOWTRUCK_HOIST_DOWN_LIMIT");
WEAK alignas(16) char stub_269[65536] asm("TOWTRUCK_HOIST_UP_LIMIT");
WEAK alignas(16) char stub_270[65536] asm("TempBufferRenderIndexList");
WEAK alignas(16) char stub_271[65536] asm("TempVertexBuffer");
WEAK alignas(16) char stub_272[65536] asm("UseDataFence");
WEAK alignas(16) char stub_273[65536] asm("WS_ALREADY_SPINNING_LOSS");
WEAK alignas(16) char stub_274[65536] asm("WS_TRAC_FRAC_LIMIT");
WEAK alignas(16) char stub_275[65536] asm("WasDoingResumeBeforeRate");
WEAK alignas(16) char stub_276[65536] asm("aAutomobileColPoints");
WEAK alignas(16) char stub_277[65536] asm("aScreens");
WEAK alignas(16) char stub_278[65536] asm("aStdBonePosisions");
WEAK alignas(16) char stub_279[65536] asm("abTempNeverLeavesGroup");
WEAK alignas(16) char stub_280[65536] asm("airstrip_table");
WEAK alignas(16) char stub_281[65536] asm("alDistanceModel");
WEAK alignas(16) char stub_282[65536] asm("alListener3f");
WEAK alignas(16) char stub_283[65536] asm("alListenerf");
WEAK alignas(16) char stub_284[65536] asm("alListenerfv");
WEAK alignas(16) char stub_285[65536] asm("alcCloseDevice");
WEAK alignas(16) char stub_286[65536] asm("alcCreateContext");
WEAK alignas(16) char stub_287[65536] asm("alcDestroyContext");
WEAK alignas(16) char stub_288[65536] asm("alcMakeContextCurrent");
WEAK alignas(16) char stub_289[65536] asm("alcOpenDevice");
WEAK alignas(16) char stub_290[65536] asm("anytimeMissionScript");
WEAK alignas(16) char stub_291[65536] asm("bSaveSettings");
WEAK alignas(16) char stub_292[65536] asm("carLodLerp");
WEAK alignas(16) char stub_293[65536] asm("circleTex");
WEAK alignas(16) char stub_294[65536] asm("currentSaveFenceCount");
WEAK alignas(16) char stub_295[65536] asm("fBurstBikeSpeedMax");
WEAK alignas(16) char stub_296[65536] asm("fBurstBikeTyreMod");
WEAK alignas(16) char stub_297[65536] asm("fBurstForceMult");
WEAK alignas(16) char stub_298[65536] asm("fBurstSpeedMax");
WEAK alignas(16) char stub_299[65536] asm("fBurstTyreMod");
WEAK alignas(16) char stub_300[65536] asm("fTweakBikeWheelTurnForce");
WEAK alignas(16) char stub_301[65536] asm("fanIndices");
WEAK alignas(16) char stub_302[65536] asm("gEmgSpeechLookup");
WEAK alignas(16) char stub_303[65536] asm("gEmgSpeechVoiceLookup");
WEAK alignas(16) char stub_304[65536] asm("gEmgSpeechVoiceToBankLookup");
WEAK alignas(16) char stub_305[65536] asm("gGenSpeechLookup");
WEAK alignas(16) char stub_306[65536] asm("gGenSpeechVoiceLookup");
WEAK alignas(16) char stub_307[65536] asm("gGenSpeechVoiceToBankLookup");
WEAK alignas(16) char stub_308[65536] asm("gGfdSpeechLookup");
WEAK alignas(16) char stub_309[65536] asm("gGfdSpeechVoiceLookup");
WEAK alignas(16) char stub_310[65536] asm("gGfdSpeechVoiceToBankLookup");
WEAK alignas(16) char stub_311[65536] asm("gGngSpeechLookup");
WEAK alignas(16) char stub_312[65536] asm("gGngSpeechVoiceLookup");
WEAK alignas(16) char stub_313[65536] asm("gGngSpeechVoiceToBankLookup");
WEAK alignas(16) char stub_314[65536] asm("gPainLookup");
WEAK alignas(16) char stub_315[65536] asm("gPainVoiceToBankLookup");
WEAK alignas(16) char stub_316[65536] asm("gPlySpeechLookup");
WEAK alignas(16) char stub_317[65536] asm("gPlySpeechVoiceLookup");
WEAK alignas(16) char stub_318[65536] asm("gPlySpeechVoiceToBankLookup");
WEAK alignas(16) char stub_319[65536] asm("gRadarTextures");
WEAK alignas(16) char stub_320[65536] asm("gSpecialPedVoiceLookup");
WEAK alignas(16) char stub_321[65536] asm("gSpecialPedVoiceNameLookup");
WEAK alignas(16) char stub_322[65536] asm("gSpeechContextLookup");
WEAK alignas(16) char stub_323[65536] asm("gVehicleDistanceFromCamera");
WEAK alignas(16) char stub_324[65536] asm("g_InterestingEvents");
WEAK alignas(16) char stub_325[65536] asm("g_bUsingAnimViewer");
WEAK alignas(16) char stub_326[65536] asm("gaGangColoursB");
WEAK alignas(16) char stub_327[65536] asm("gaGangColoursG");
WEAK alignas(16) char stub_328[65536] asm("gaGangColoursR");
WEAK alignas(16) char stub_329[65536] asm("gpBloodPoolTex");
WEAK alignas(16) char stub_330[65536] asm("isPostLoading");
WEAK alignas(16) char stub_331[65536] asm("loadingPed");
WEAK alignas(16) char stub_332[65536] asm("maVertices");
WEAK alignas(16) char stub_333[65536] asm("missionScript");
WEAK alignas(16) char stub_334[65536] asm("pOldMatTexture");
WEAK alignas(16) char stub_335[65536] asm("skipFrame");
WEAK alignas(16) char stub_336[65536] asm("skipMissionStartCount");
WEAK alignas(16) char stub_337[65536] asm("tempTimeOffset");
WEAK alignas(16) char stub_338[65536] asm("trashMutex");
WEAK alignas(16) char stub_344[65536] asm("CTask");
WEAK alignas(16) char stub_350[65536] asm("CAEGlobalWeaponAudioEntity");
WEAK alignas(16) char stub_353[65536] asm("CAEPedAudioEntity");
WEAK alignas(16) char stub_356[65536] asm("CAEPedWeaponAudioEntity");
WEAK alignas(16) char stub_359[65536] asm("CEntityScanner");
WEAK alignas(16) char stub_362[65536] asm("CEntitySeekPosCalculatorStandard");
WEAK alignas(16) char stub_365[65536] asm("CEventAcquaintancePedHate");
WEAK alignas(16) char stub_368[65536] asm("CEventDontJoinPlayerGroup");
WEAK alignas(16) char stub_371[65536] asm("CEventLeaderExitedCarAsDriver");
WEAK alignas(16) char stub_374[65536] asm("CEventNewGangMember");
WEAK alignas(16) char stub_377[65536] asm("CEventPlayerCommandToGroupAttack");
WEAK alignas(16) char stub_380[65536] asm("CEventPlayerCommandToGroupGather");
WEAK alignas(16) char stub_383[65536] asm("CEventSoundQuiet");
WEAK alignas(16) char stub_386[65536] asm("CPedScanner");
WEAK alignas(16) char stub_389[65536] asm("CTaskComplexCarDriveMissionFleeScene");
WEAK alignas(16) char stub_392[65536] asm("CTaskComplexCarDriveMissionKillPed");
WEAK alignas(16) char stub_395[65536] asm("CTaskComplexDiveFromAttachedEntityAndGetUp");
WEAK alignas(16) char stub_398[65536] asm("CTaskComplexLeaveAnyCar");
WEAK alignas(16) char stub_404[65536] asm("CTaskComplexUseClosestFreeScriptedAttractorRun");
WEAK alignas(16) char stub_407[65536] asm("CTaskComplexUseClosestFreeScriptedAttractorSprint");
WEAK alignas(16) char stub_410[65536] asm("CTaskComplexWanderCop");
WEAK alignas(16) char stub_413[65536] asm("CTaskComplexWanderCriminal");
WEAK alignas(16) char stub_416[65536] asm("CTaskSimpleCarDriveTimed");
WEAK alignas(16) char stub_419[65536] asm("CTaskSimpleCower");
WEAK alignas(16) char stub_422[65536] asm("CTaskSimpleHandsUp");
WEAK alignas(16) char stub_425[65536] asm("CTaskSimpleOnEscalator");
WEAK alignas(16) char stub_428[65536] asm("CTaskSimplePause");
WEAK alignas(16) char stub_431[65536] asm("CTaskSimpleSay");
WEAK alignas(16) char stub_434[65536] asm("CVehicleScanner");











// Weak zero storage for vtables of not-yet-reversed classes
// (same pattern as test_automobile.cpp; never dereferenced).
WEAK alignas(16) char vtable_stub_0[4096] asm("_ZTV13CAEAudioEntity");
WEAK alignas(16) char vtable_stub_1[4096] asm("_ZTV21CAEScriptAudioEntity");
WEAK alignas(16) char vtable_stub_2[4096] asm("_ZTV23CAEFrontendAudioEntity");
WEAK alignas(16) char vtable_stub_3[4096] asm("_ZTV24CTaskComplexLeaveAnyCar");
WEAK alignas(16) char vtable_stub_4[4096] asm("_ZTV27CEventAcquaintancePedHate");
WEAK alignas(16) char vtable_stub_5[4096] asm("_ZTV30CEventVehicleDamageCollision");

WEAK alignas(16) char vtable_stub_x0[4096] asm("_ZTI10CPlaceable");
WEAK alignas(16) char vtable_stub_x1[4096] asm("_ZTI14CAEAudioEntity");
WEAK alignas(16) char vtable_stub_x2[4096] asm("_ZTI14CBaseModelInfo");
WEAK alignas(16) char vtable_stub_x3[4096] asm("_ZTI15CClumpModelInfo");
WEAK alignas(16) char vtable_stub_x4[4096] asm("_ZTI16CAtomicModelInfo");
WEAK alignas(16) char vtable_stub_x5[4096] asm("_ZTI19CLodAtomicModelInfo");
WEAK alignas(16) char vtable_stub_x6[4096] asm("_ZTI4CPed");
WEAK alignas(16) char vtable_stub_x7[4096] asm("_ZTI5CTask");
WEAK alignas(16) char vtable_stub_x8[4096] asm("_ZTI6CDummy");
WEAK alignas(16) char vtable_stub_x9[4096] asm("_ZTI7CEntity");
WEAK alignas(16) char vtable_stub_x10[4096] asm("_ZTI7CObject");
WEAK alignas(16) char vtable_stub_x11[4096] asm("_ZTI8CVehicle");
WEAK alignas(16) char vtable_stub_x12[4096] asm("_ZTI9CPhysical");
WEAK alignas(16) char vtable_stub_x13[4096] asm("_ZTV11CPedScanner");
WEAK alignas(16) char vtable_stub_x15[4096] asm("_ZTV13CPedModelInfo");
WEAK alignas(16) char vtable_stub_x16[4096] asm("_ZTV14CAEAudioEntity");
WEAK alignas(16) char vtable_stub_x17[4096] asm("_ZTV14CEntityScanner");
WEAK alignas(16) char vtable_stub_x18[4096] asm("_ZTV14CTaskSimpleSay");
WEAK alignas(16) char vtable_stub_x19[4096] asm("_ZTV14CTimeModelInfo");
WEAK alignas(16) char vtable_stub_x20[4096] asm("_ZTV15CClumpModelInfo");
WEAK alignas(16) char vtable_stub_x21[4096] asm("_ZTV15CVehicleScanner");
WEAK alignas(16) char vtable_stub_x22[4096] asm("_ZTV16CAtomicModelInfo");
WEAK alignas(16) char vtable_stub_x23[4096] asm("_ZTV16CEventSoundQuiet");
WEAK alignas(16) char vtable_stub_x24[4096] asm("_ZTV16CTaskSimpleCower");
WEAK alignas(16) char vtable_stub_x25[4096] asm("_ZTV16CTaskSimplePause");
WEAK alignas(16) char vtable_stub_x26[4096] asm("_ZTV16CWeaponModelInfo");
WEAK alignas(16) char vtable_stub_x27[4096] asm("_ZTV17CAEPedAudioEntity");
WEAK alignas(16) char vtable_stub_x28[4096] asm("_ZTV17CAnimatedBuilding");
WEAK alignas(16) char vtable_stub_x29[4096] asm("_ZTV17CLodTimeModelInfo");
WEAK alignas(16) char vtable_stub_x30[4096] asm("_ZTV18CTaskSimpleHandsUp");
WEAK alignas(16) char vtable_stub_x31[4096] asm("_ZTV19CEventNewGangMember");
WEAK alignas(16) char vtable_stub_x32[4096] asm("_ZTV19CLodAtomicModelInfo");
WEAK alignas(16) char vtable_stub_x34[4096] asm("_ZTV21CTaskComplexWanderCop");
WEAK alignas(16) char vtable_stub_x35[4096] asm("_ZTV22CAETwinLoopSoundEntity");
WEAK alignas(16) char vtable_stub_x36[4096] asm("_ZTV22CDamageAtomicModelInfo");
WEAK alignas(16) char vtable_stub_x37[4096] asm("_ZTV22CTaskComplexSeekEntityI32CEntitySeekPosCalculatorStandardE");
WEAK alignas(16) char vtable_stub_x38[4096] asm("_ZTV22CTaskSimpleOnEscalator");
WEAK alignas(16) char vtable_stub_x40[4096] asm("_ZTV23CAEPedWeaponAudioEntity");
WEAK alignas(16) char vtable_stub_x41[4096] asm("_ZTV23CTaskComplexLeaveAnyCar");
WEAK alignas(16) char vtable_stub_x43[4096] asm("_ZTV24CTaskSimpleCarDriveTimed");
WEAK alignas(16) char vtable_stub_x44[4096] asm("_ZTV25CEventAcquaintancePedHate");
WEAK alignas(16) char vtable_stub_x45[4096] asm("_ZTV25CEventDontJoinPlayerGroup");
WEAK alignas(16) char vtable_stub_x46[4096] asm("_ZTV26CAEGlobalWeaponAudioEntity");
WEAK alignas(16) char vtable_stub_x47[4096] asm("_ZTV26CTaskComplexWanderCriminal");
WEAK alignas(16) char vtable_stub_x49[4096] asm("_ZTV29CEventLeaderExitedCarAsDriver");
WEAK alignas(16) char vtable_stub_x51[4096] asm("_ZTV32CEntitySeekPosCalculatorStandard");
WEAK alignas(16) char vtable_stub_x52[4096] asm("_ZTV32CEventPlayerCommandToGroupAttack");
WEAK alignas(16) char vtable_stub_x53[4096] asm("_ZTV32CEventPlayerCommandToGroupGather");
WEAK alignas(16) char vtable_stub_x54[4096] asm("_ZTV34CTaskComplexCarDriveMissionKillPed");
WEAK alignas(16) char vtable_stub_x55[4096] asm("_ZTV36CTaskComplexCarDriveMissionFleeScene");
WEAK alignas(16) char vtable_stub_x56[4096] asm("_ZTV42CTaskComplexDiveFromAttachedEntityAndGetUp");
WEAK alignas(16) char vtable_stub_x57[4096] asm("_ZTV46CTaskComplexUseClosestFreeScriptedAttractorRun");
WEAK alignas(16) char vtable_stub_x58[4096] asm("_ZTV49CTaskComplexUseClosestFreeScriptedAttractorSprint");

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)

int main() {
    alignas(16) static char buffer[sizeof(CBike)];
    std::memset(buffer, 0, sizeof(buffer));
    CBike* bike = reinterpret_cast<CBike*>(buffer);

    // Layout (VALIDATE_* in Bike.h already compile-time).
    CHECK(sizeof(CBike) == 0xA18);
    CHECK(sizeof(tBikeHandlingData) == 0x40);
    CHECK(sizeof(CRideAnimData) == 0x1C);

    // Pure / small functions.
    CHECK(bike->CBike::FindWheelWidth(false) == 0.15f);
    CHECK(bike->CBike::FindWheelWidth(true) == 0.15f);
    CHECK(bike->CBike::IsRoomForPedToLeaveCar(0, nullptr));
    CHECK(bike->CBike::KnockOffRider(static_cast<eWeaponType>(0), 0, nullptr, false) == nullptr);
    bike->CBike::dmgDrawCarCollidingParticles(CVector(0.0f, 0.0f, 0.0f), 0.0f, static_cast<eWeaponType>(0));
    bike->CBike::DebugCode();
    bike->CBike::SetupDamageAfterLoad();

    bike->m_cHorn = 3;
    bike->ReduceHornCounter();
    CHECK(bike->m_cHorn == 2);

    // Quirk: reads drive wheels, not contact wheels.
    bike->nNoOfContactWheels = 2;
    bike->m_nDriveWheelsOnGround = 0;
    CHECK(bike->CBike::GetAllWheelsOffGround());
    bike->m_nDriveWheelsOnGround = 1;
    CHECK(!bike->CBike::GetAllWheelsOffGround());
    CHECK(bike->CBike::GetNumContactWheels() == 2);

    bike->m_fHeightAboveRoad = 0.42f;
    CHECK(bike->CBike::GetHeightAboveRoad() == 0.42f);
    CHECK(bike->CBike::GetRideAnimData() == &bike->RideAnimData);

    // Door queries (weak originals).
    CHECK(bike->CBike::IsDoorReady(static_cast<eDoors>(0)));
    CHECK(!bike->CBike::IsDoorFullyOpen(static_cast<eDoors>(0)));
    CHECK(!bike->CBike::IsDoorClosed(static_cast<eDoors>(0)));
    CHECK(bike->CBike::IsDoorMissing(static_cast<eDoors>(0)));
    CHECK(bike->CBike::IsDoorReady(0u));
    CHECK(!bike->CBike::IsDoorFullyOpen(0u));
    CHECK(!bike->CBike::IsDoorClosed(0u));
    CHECK(bike->CBike::IsDoorMissing(0u));

    // Fix clears damaged/engine-on-fire/wheel status.
    bike->m_nVehicleFlags.bIsDamaged = true;
    bike->m_nBikeFlags.bEngineOnFire = true;
    bike->m_nWheelStatus[0] = 1;
    bike->m_nWheelStatus[1] = 1;
    bike->CBike::Fix();
    CHECK(!bike->m_nVehicleFlags.bIsDamaged);
    CHECK(!bike->m_nBikeFlags.bEngineOnFire);
    CHECK(bike->m_nWheelStatus[0] == 0);
    CHECK(bike->m_nWheelStatus[1] == 0);

    // ResetSuspension only touches pitch/state/ratios/counts.
    bike->m_aWheelPitchAngles[0] = 1.0f;
    bike->m_aWheelState[0] = WS_SKIDDING;
    bike->m_aWheelRatios[0] = 0.5f;
    bike->m_aWheelCounts[0] = 3.0f;
    bike->m_aWheelAngularVelocity[0] = 7.0f;
    bike->ResetSuspension();
    CHECK(bike->m_aWheelPitchAngles[0] == 0.0f);
    CHECK(bike->m_aWheelState[0] == WS_ROLLING);
    CHECK(bike->m_aWheelRatios[0] == 1.0f);
    CHECK(bike->m_aWheelCounts[0] == 0.0f);
    CHECK(bike->m_aWheelAngularVelocity[0] == 7.0f);

    // IsComponentPresent has no bounds check in the original;
    // only in-range indices are exercised here.
    CHECK(!bike->CBike::IsComponentPresent(1));
    static RwFrame frame;
    bike->m_aBikeNodes[1] = &frame;
    CHECK(bike->CBike::IsComponentPresent(1));

    // DamageKnockOffRider early-out: no driver, status 0.
    CVector pos(0.0f, 0.0f, 0.0f);
    CVector normal(0.0f, 1.0f, 0.0f);
    bike->m_fMass = 200.0f;
    CHECK(!CBike::DamageKnockOffRider(bike, 1000.0f, 0, nullptr,
                                      pos, normal));

    // SetRemoveAnimFlags with no ped is a no-op path (type
    // check happens on the entity; nullptr would crash in the
    // original too, so it is not exercised).

    if (failures == 0)
        std::printf("test_bike: all checks passed\n");
    return failures ? 1 : 0;
}

