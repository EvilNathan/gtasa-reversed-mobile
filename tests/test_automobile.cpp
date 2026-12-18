// Host tests for Automobile.cpp (CAutomobile, 117 ledger symbols).
// Externals are weak inert stubs (strong definitions in a future
// test or the real reversed classes win). Vtable/typeinfo symbols
// of not-yet-reversed event/base classes get weak zero storage so
// the TU links standalone; they are never dereferenced here.
#include <cstdio>
#include <cstring>

#include "../source/game/Vehicles/Automobile.h"

#define WEAK __attribute__((weak))

WEAK alignas(16) char stub_0[8192] asm("AudioEngine");
WEAK alignas(16) char stub_1[8192] asm("CAR_BALANCE_MULT");
WEAK alignas(16) char stub_2[8192] asm("DEFAULT_COLLISION_EXTENDLIMIT");
WEAK alignas(16) char stub_3[8192] asm("MI_GRASSHOUSE");
WEAK alignas(16) char stub_4[8192] asm("MI_GRASSPLANT");
WEAK alignas(16) char stub_5[8192] asm("MI_HARVESTERBODYPART1");
WEAK alignas(16) char stub_6[8192] asm("MI_HARVESTERBODYPART2");
WEAK alignas(16) char stub_7[8192] asm("MI_HYDRAULICS");
WEAK alignas(16) char stub_8[8192] asm("PACKER_COL_PIVOT");
WEAK alignas(16) char stub_9[8192] asm("ROLL_ONTO_WHEELS_FORCE");
WEAK alignas(16) char stub_10[8192] asm("TIGER_GUNFIRE_RATE");
WEAK alignas(16) char stub_11[8192] asm("TIGER_GUN_POS");
WEAK alignas(16) char stub_12[8192] asm("TOWTRUCK_HOIST_DOWN_LIMIT");
WEAK alignas(16) char stub_13[8192] asm("TOWTRUCK_HOIST_UP_LIMIT");
WEAK alignas(16) char stub_14[8192] asm("TheCamera");
WEAK alignas(16) char stub_15[8192] asm("ThePaths");
WEAK alignas(16) char stub_16[8192] asm("_Unwind_Resume");
WEAK long stub_17() asm("_Z11Multiply3x3RK7CMatrixRK7CVector");
WEAK long stub_17() { return 0; }
WEAK long stub_18() asm("_Z12CrossProductRK7CVectorS1_");
WEAK long stub_18() { return 0; }
WEAK long stub_19() asm("_Z13FindPlayerPedi");
WEAK long stub_19() { return 0; }
WEAK long stub_20() asm("_Z13RpAtomicCloneP8RpAtomic");
WEAK long stub_20() { return 0; }
WEAK long stub_21() asm("_Z13RwFrameCreatev");
WEAK long stub_21() { return 0; }
WEAK long stub_22() asm("_Z13RwFrameGetLTMP7RwFrame");
WEAK long stub_22() { return 0; }
WEAK long stub_23() asm("_Z14GetFirstObjectP7RwFrame");
WEAK long stub_23() { return 0; }
WEAK long stub_24() asm("_Z15FindPlayerCoorsi");
WEAK long stub_24() { return 0; }
WEAK long stub_25() asm("_Z15FindPlayerSpeedi");
WEAK long stub_25() { return 0; }
WEAK long stub_26() asm("_Z16RpAtomicSetFrameP8RpAtomicP7RwFrame");
WEAK long stub_26() { return 0; }
WEAK long stub_27() asm("_Z16RwRenderStateGetiPv");
WEAK long stub_27() { return 0; }
WEAK long stub_28() asm("_Z16RwRenderStateSetiPv");
WEAK long stub_28() { return 0; }
WEAK long stub_29() asm("_Z16RwTextureDestroyP9RwTexture");
WEAK long stub_29() { return 0; }
WEAK long stub_30() asm("_Z17FindPlayerVehicleib");
WEAK long stub_30() { return 0; }
WEAK long stub_31() asm("_Z17RwMatrixTranslateP11RwMatrixTagPK5RwV3di");
WEAK long stub_31() { return 0; }
WEAK long stub_32() asm("_Z19GetEventGlobalGroupv");
WEAK long stub_32() { return 0; }
WEAK long stub_33() asm("_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_");
WEAK long stub_33() { return 0; }
WEAK long stub_34() asm("_Z20RpMaterialSetTextureP10RpMaterialP9RwTexture");
WEAK long stub_34() { return 0; }
WEAK long stub_35() asm("_Z20RwFrameForAllObjectsP7RwFramePFP8RwObjectS2_PvES3_");
WEAK long stub_35() { return 0; }
WEAK long stub_36() asm("_Z20RwFrameUpdateObjectsP7RwFrame");
WEAK long stub_36() { return 0; }
WEAK long stub_37() asm("_Z24GetCurrentAtomicObjectCBP8RwObjectPv");
WEAK long stub_37() { return 0; }
WEAK long stub_38() asm("_Z6InvertRK7CMatrixRS_");
WEAK long stub_38() { return 0; }
WEAK long stub_39() asm("_ZN10CColSphere3SetEfRK7CVectorhhh");
WEAK long stub_39() { return 0; }
WEAK long stub_40() asm("_ZN10CCollision13TestSphereBoxERK7CSphereRK4CBox");
WEAK long stub_40() { return 0; }
WEAK long stub_41() asm("_ZN10CCollision16ProcessColModelsERK7CMatrixR9CColModelS2_S4_P9CColPointS6_Pfb");
WEAK long stub_41() { return 0; }
WEAK long stub_42() asm("_ZN10CCullZones12PlayerNoRainEv");
WEAK long stub_42() { return 0; }
WEAK long stub_43() asm("_ZN10CCullZones9CamNoRainEv");
WEAK long stub_43() { return 0; }
WEAK long stub_44() asm("_ZN10CExplosion12AddExplosionEP7CEntityS1_14eExplosionType7CVectorjhfh");
WEAK long stub_44() { return 0; }
WEAK long stub_45() asm("_ZN10CGameLogic34IsPlayerAllowedToGoInThisDirectionEP10CPlayerPed7CVectorf");
WEAK long stub_45() { return 0; }
WEAK alignas(16) char stub_46[8192] asm("_ZN10CGameLogic9GameStateE");
WEAK alignas(16) char stub_47[8192] asm("_ZN10CGameLogic9SkipStateE");
WEAK long stub_48() asm("_ZN10CMemoryMgr6MallocEm");
WEAK long stub_48() { return 0; }
WEAK alignas(16) char stub_49[8192] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
WEAK long stub_50() asm("_ZN10CPlaceable14AllocateMatrixEv");
WEAK long stub_50() { return 0; }
WEAK long stub_51() asm("_ZN10CPlaceable9SetMatrixERK7CMatrix");
WEAK long stub_51() { return 0; }
WEAK long stub_52() asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
WEAK long stub_52() { return 0; }
WEAK long stub_53() asm("_ZN10CPlayerPed17ResetPlayerBreathEv");
WEAK long stub_53() { return 0; }
WEAK long stub_54() asm("_ZN10CPlayerPed18HandlePlayerBreathEbf");
WEAK long stub_54() { return 0; }
WEAK long stub_55() asm("_ZN10CPlayerPed20SetWantedLevelNoDropEi");
WEAK long stub_55() { return 0; }
WEAK long stub_56() asm("_ZN10CPlayerPed25KeepAreaAroundPlayerClearEv");
WEAK long stub_56() { return 0; }
WEAK alignas(16) char stub_57[8192] asm("_ZN10CStreaming33m_bStreamHarvesterModelsThisFrameE");
WEAK long stub_58() asm("_ZN10CTimeCycle17GetAmbientRed_ObjEv");
WEAK long stub_58() { return 0; }
WEAK long stub_59() asm("_ZN10CTimeCycle18GetAmbientBlue_ObjEv");
WEAK long stub_59() { return 0; }
WEAK long stub_60() asm("_ZN10CTimeCycle19GetAmbientGreen_ObjEv");
WEAK long stub_60() { return 0; }
WEAK long stub_61() asm("_ZN10FxSystem_c10EnablePrimEih");
WEAK long stub_61() { return 0; }
WEAK long stub_62() asm("_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_cfffh");
WEAK long stub_62() { return 0; }
WEAK long stub_63() asm("_ZN10FxSystem_c12SetConstTimeEhf");
WEAK long stub_63() { return 0; }
WEAK long stub_64() asm("_ZN10FxSystem_c12SetOffsetPosEP5RwV3d");
WEAK long stub_64() { return 0; }
WEAK long stub_65() asm("_ZN10FxSystem_c13GetPlayStatusEv");
WEAK long stub_65() { return 0; }
WEAK long stub_66() asm("_ZN10FxSystem_c17SetLocalParticlesEh");
WEAK long stub_66() { return 0; }
WEAK long stub_67() asm("_ZN10FxSystem_c4KillEv");
WEAK long stub_67() { return 0; }
WEAK long stub_68() asm("_ZN10FxSystem_c4PlayEv");
WEAK long stub_68() { return 0; }
WEAK long stub_69() asm("_ZN10FxSystem_c4StopEv");
WEAK long stub_69() { return 0; }
WEAK long stub_70() asm("_ZN10FxSystem_c9SetVelAddEP5RwV3d");
WEAK long stub_70() { return 0; }
WEAK alignas(16) char stub_71[8192] asm("_ZN11CAutomobile16m_sAllTaxiLightsE");
WEAK long stub_72() asm("_ZN11CEventGroup3AddER6CEventb");
WEAK long stub_72() { return 0; }
WEAK long stub_73() asm("_ZN11CWaterLevel13GetWaterLevelEfffPfbP7CVector");
WEAK long stub_73() { return 0; }
WEAK long stub_74() asm("_ZN11FxManager_c14CreateFxSystemEPcP5RwV3dP11RwMatrixTagh");
WEAK long stub_74() { return 0; }
WEAK long stub_75() asm("_ZN11FxPrtMult_cC1Efffffff");
WEAK long stub_75() { return 0; }
WEAK long stub_76() asm("_ZN12CAudioEngine17ReportWeaponEventEi11eWeaponTypeP9CPhysical");
WEAK long stub_76() { return 0; }
WEAK long stub_77() asm("_ZN12CEventDamageC1EP7CEntityj11eWeaponType14ePedPieceTypeshbb");
WEAK long stub_77() { return 0; }
WEAK long stub_78() asm("_ZN12CEventDamageD1Ev");
WEAK long stub_78() { return 0; }
WEAK long stub_79() asm("_ZN12CEventDangerC1EP7CEntityf");
WEAK long stub_79() { return 0; }
WEAK long stub_80() asm("_ZN12CEventDangerD1Ev");
WEAK long stub_80() { return 0; }
WEAK long stub_81() asm("_ZN12CFireManager9StartFireEP7CEntityS1_fhja");
WEAK long stub_81() { return 0; }
WEAK long stub_82() asm("_ZN13CLocalisation10ShootLimbsEv");
WEAK long stub_82() { return 0; }
WEAK long stub_83() asm("_ZN13CLocalisation5BloodEv");
WEAK long stub_83() { return 0; }
WEAK alignas(16) char stub_84[8192] asm("_ZN13CMonsterTruck19DUMPER_COL_ANGLEMULTE");
WEAK long stub_85() asm("_ZN13CWaterCannons9UpdateOneEjP7CVectorS1_");
WEAK long stub_85() { return 0; }
WEAK long stub_86() asm("_ZN13cTransmission25CalculateGearForSimpleCarEfRh");
WEAK long stub_86() { return 0; }
WEAK long stub_87() asm("_ZN13cTransmission26CalculateDriveAccelerationERKfRhRfS1_PfS4_hh");
WEAK long stub_87() { return 0; }
WEAK long stub_88() asm("_ZN14CBouncingPanel10ResetPanelEv");
WEAK long stub_88() { return 0; }
WEAK long stub_89() asm("_ZN14CBouncingPanel12ProcessPanelEP8CVehicleP7RwFrame7CVectorS4_ff");
WEAK long stub_89() { return 0; }
WEAK long stub_90() asm("_ZN14CBouncingPanel8SetPanelEssf");
WEAK long stub_90() { return 0; }
WEAK long stub_91() asm("_ZN14CDamageManager11ApplyDamageEP11CAutomobile10tComponentff");
WEAK long stub_91() { return 0; }
WEAK long stub_92() asm("_ZN14CDamageManager13SetDoorStatusE6eDoorsj");
WEAK long stub_92() { return 0; }
WEAK long stub_93() asm("_ZN14CDamageManager14SetPanelStatusEij");
WEAK long stub_93() { return 0; }
WEAK long stub_94() asm("_ZN14CDamageManager14SetWheelStatusEij");
WEAK long stub_94() { return 0; }
WEAK long stub_95() asm("_ZN14CDamageManager15SetEngineStatusEj");
WEAK long stub_95() { return 0; }
WEAK long stub_96() asm("_ZN14CDamageManager17FuckCarCompletelyEb");
WEAK long stub_96() { return 0; }
WEAK long stub_97() asm("_ZN14CDamageManager17ResetDamageStatusEv");
WEAK long stub_97() { return 0; }
WEAK long stub_98() asm("_ZN14CDamageManager23GetCarNodeIndexFromDoorE6eDoors");
WEAK long stub_98() { return 0; }
WEAK long stub_99() asm("_ZN14CDamageManager24GetCarNodeIndexFromPanelE7ePanels");
WEAK long stub_99() { return 0; }
WEAK long stub_100() asm("_ZN14SurfaceInfos_c12GetRoughnessEj");
WEAK long stub_100() { return 0; }
WEAK long stub_101() asm("_ZN14SurfaceInfos_c15GetSkidmarkTypeEj");
WEAK long stub_101() { return 0; }
WEAK long stub_102() asm("_ZN14SurfaceInfos_c16GetAdhesionGroupEj");
WEAK long stub_102() { return 0; }
WEAK long stub_103() asm("_ZN14SurfaceInfos_c16GetAdhesiveLimitER9CColPoint");
WEAK long stub_103() { return 0; }
WEAK long stub_104() asm("_ZN14SurfaceInfos_c16GetWetMultiplierEj");
WEAK long stub_104() { return 0; }
WEAK long stub_105() asm("_ZN14SurfaceInfos_c6IsSandEj");
WEAK long stub_105() { return 0; }
WEAK long stub_106() asm("_ZN14SurfaceInfos_c7IsWaterEj");
WEAK long stub_106() { return 0; }
WEAK long stub_107() asm("_ZN15CClumpModelInfo14FillFrameArrayEP7RpClumpPP7RwFrame");
WEAK long stub_107() { return 0; }
WEAK long stub_108() asm("_ZN16cHandlingDataMgr14GetBoatPointerEh");
WEAK long stub_108() { return 0; }
WEAK long stub_109() asm("_ZN16cHandlingDataMgr16GetFlyingPointerEh");
WEAK long stub_109() { return 0; }
WEAK long stub_110() asm("_ZN17CColTrianglePlane3SetEPK7CVectorR12CColTriangle");
WEAK long stub_110() { return 0; }
WEAK long stub_111() asm("_ZN17CVehicleModelInfo12GetWheelPosnEiR7CVectorb");
WEAK long stub_111() { return 0; }
WEAK long stub_112() asm("_ZN17CVehicleModelInfo15SetAtomicFlagCBEP8RwObjectPv");
WEAK long stub_112() { return 0; }
WEAK long stub_113() asm("_ZN17CVehicleModelInfo17ClearAtomicFlagCBEP8RwObjectPv");
WEAK long stub_113() { return 0; }
WEAK long stub_114() asm("_ZN17CVehicleModelInfo19ChooseVehicleColourERhS0_S0_S0_i");
WEAK long stub_114() { return 0; }
WEAK alignas(16) char stub_115[8192] asm("_ZN17CVehicleModelInfo21ms_vehicleColourTableE");
WEAK long stub_116() asm("_ZN17CVehicleModelInfo25HideAllComponentsAtomicCBEP8RpAtomicPv");
WEAK long stub_116() { return 0; }
WEAK alignas(16) char stub_117[8192] asm("_ZN17CVehicleRecording10bUseCarAIE");
WEAK long stub_118() asm("_ZN18CEventKnockOffBikeC1EP8CVehicleRK7CVectorS4_ff11eWeaponTypeaiP4CPedbb");
WEAK long stub_118() { return 0; }
WEAK long stub_119() asm("_ZN18CEventKnockOffBikeD1Ev");
WEAK long stub_119() { return 0; }
WEAK long stub_120() asm("_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity");
WEAK long stub_120() { return 0; }
WEAK long stub_121() asm("_ZN18CVisibilityPlugins23SetAtomicRenderCallbackEP8RpAtomicPFS1_S1_E");
WEAK long stub_121() { return 0; }
WEAK long stub_122() asm("_ZN18CVisibilityPlugins25SetClumpForAllAtomicsFlagEP7RpClumpi");
WEAK long stub_122() { return 0; }
WEAK long stub_123() asm("_ZN19CEventVehicleDamageC1EP8CVehicleP7CEntity11eWeaponType");
WEAK long stub_123() { return 0; }
WEAK long stub_124() asm("_ZN19CEventVehicleDamageD1Ev");
WEAK long stub_124() { return 0; }
WEAK long stub_125() asm("_ZN19CEventVehicleOnFireC1EP8CVehicle");
WEAK long stub_125() { return 0; }
WEAK long stub_126() asm("_ZN19CEventVehicleOnFireD1Ev");
WEAK long stub_126() { return 0; }
WEAK long stub_127() asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
WEAK long stub_127() { return 0; }
WEAK long stub_128() asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
WEAK long stub_128() { return 0; }
WEAK long stub_129() asm("_ZN21CAEVehicleAudioEntity10InitialiseEP7CEntity");
WEAK long stub_129() { return 0; }
WEAK long stub_130() asm("_ZN21CAEVehicleAudioEntity13AddAudioEventEiP7CEntity");
WEAK long stub_130() { return 0; }
WEAK long stub_131() asm("_ZN21CAEVehicleAudioEntity13AddAudioEventEif");
WEAK long stub_131() { return 0; }
WEAK long stub_132() asm("_ZN21CAEVehicleAudioEntity22GetVehicleTypeForAudioEv");
WEAK long stub_132() { return 0; }
WEAK long stub_133() asm("_ZN21CAEVehicleAudioEntity7ServiceEv");
WEAK long stub_133() { return 0; }
WEAK long stub_134() asm("_ZN21CAEVehicleAudioEntity9TerminateEv");
WEAK long stub_134() { return 0; }
WEAK long stub_135() asm("_ZN22CEventEditableResponseC2Ev");
WEAK long stub_135() { return 0; }
WEAK long stub_136() asm("_ZN22CEventEditableResponseD2Ev");
WEAK long stub_136() { return 0; }
WEAK alignas(16) char stub_137[8192] asm("_ZN30CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR19CPedDamageResponseb");
WEAK long stub_138() asm("_ZN30CPedDamageResponseCalculatorC1EPK7CEntityf11eWeaponType14ePedPieceTypesb");
WEAK long stub_138() { return 0; }
WEAK long stub_139() asm("_ZN30CPedDamageResponseCalculatorD1Ev");
WEAK long stub_139() { return 0; }
WEAK long stub_140() asm("_ZN4CPad10StartShakeEshj");
WEAK long stub_140() { return 0; }
WEAK long stub_141() asm("_ZN4CPad11GetLookLeftEb");
WEAK long stub_141() { return 0; }
WEAK long stub_142() asm("_ZN4CPad12GetHandBrakeEv");
WEAK long stub_142() { return 0; }
WEAK long stub_143() asm("_ZN4CPad12GetLookRightEb");
WEAK long stub_143() { return 0; }
WEAK long stub_144() asm("_ZN4CPad12HornJustDownEv");
WEAK long stub_144() { return 0; }
WEAK long stub_145() asm("_ZN4CPad13GetAccelerateEv");
WEAK long stub_145() { return 0; }
WEAK long stub_146() asm("_ZN4CPad13GetNitroFiredEv");
WEAK long stub_146() { return 0; }
WEAK long stub_147() asm("_ZN4CPad14CarGunJustDownEv");
WEAK long stub_147() { return 0; }
WEAK long stub_148() asm("_ZN4CPad14GetCarGunFiredEbb");
WEAK long stub_148() { return 0; }
WEAK long stub_149() asm("_ZN4CPad14GetExitVehicleEv");
WEAK long stub_149() { return 0; }
WEAK long stub_150() asm("_ZN4CPad15GetCarGunUpDownEbP11CAutomobilefb");
WEAK long stub_150() { return 0; }
WEAK long stub_151() asm("_ZN4CPad16GetHydraulicJumpEv");
WEAK long stub_151() { return 0; }
WEAK long stub_152() asm("_ZN4CPad17GetSteeringUpDownEv");
WEAK long stub_152() { return 0; }
WEAK long stub_153() asm("_ZN4CPad18GetCarGunLeftRightEbb");
WEAK long stub_153() { return 0; }
WEAK long stub_154() asm("_ZN4CPad19GetLookBehindForCarEv");
WEAK long stub_154() { return 0; }
WEAK long stub_155() asm("_ZN4CPad20GetSteeringLeftRightEv");
WEAK long stub_155() { return 0; }
WEAK long stub_156() asm("_ZN4CPad6GetPadEi");
WEAK long stub_156() { return 0; }
WEAK long stub_157() asm("_ZN4CPad7GetJumpEv");
WEAK long stub_157() { return 0; }
WEAK long stub_158() asm("_ZN4CPad7UseBombEv");
WEAK long stub_158() { return 0; }
WEAK long stub_159() asm("_ZN4CPad8GetBrakeEv");
WEAK long stub_159() { return 0; }
WEAK long stub_160() asm("_ZN4CPed3SayEtjfhhh");
WEAK long stub_160() { return 0; }
WEAK long stub_161() asm("_ZN4Fx_c15TriggerTankFireER7CVectorS1_");
WEAK long stub_161() { return 0; }
WEAK long stub_162() asm("_ZN4Fx_c9AddDebrisER7CVectorR6RwRGBAfi");
WEAK long stub_162() { return 0; }
WEAK long stub_163() asm("_ZN4Fx_c9AddSparksER7CVectorS1_fiS0_hff");
WEAK long stub_163() { return 0; }
WEAK alignas(16) char stub_164[8192] asm("_ZN5CBike20DamageKnockOffRiderEP8CVehicleftP7CEntityR7CVectorS6_");
WEAK long stub_165() asm("_ZN5CDoor13ProcessImpactEP8CVehicleR7CVectorS3_S3_");
WEAK long stub_165() { return 0; }
WEAK long stub_166() asm("_ZN5CDoor4OpenEf");
WEAK long stub_166() { return 0; }
WEAK long stub_167() asm("_ZN5CDoor7ProcessEP8CVehicleR7CVectorS3_S3_");
WEAK long stub_167() { return 0; }
WEAK alignas(16) char stub_168[8192] asm("_ZN5CGame8currAreaE");
WEAK long stub_169() asm("_ZN6CCarAI11UpdateCarAIEP8CVehicle");
WEAK long stub_169() { return 0; }
WEAK long stub_170() asm("_ZN6CCarAI19GetCarToParkAtCoorsEP8CVehicleP7CVector");
WEAK long stub_170() { return 0; }
WEAK long stub_171() asm("_ZN6CCarAI22MakeWayForCarWithSirenEP8CVehicle");
WEAK long stub_171() { return 0; }
WEAK alignas(16) char stub_172[8192] asm("_ZN6CCheat15m_aCheatsActiveE");
WEAK long stub_173() asm("_ZN6CCrime11ReportCrimeE10eCrimeTypeP7CEntityP4CPed");
WEAK long stub_173() { return 0; }
WEAK long stub_174() asm("_ZN6CGlass21CarWindscreenShattersEP8CVehicleb");
WEAK long stub_174() { return 0; }
WEAK alignas(16) char stub_175[8192] asm("_ZN6CPlane20ANDROM_COL_ANGLE_MULTE");
WEAK alignas(16) char stub_176[8192] asm("_ZN6CPools11ms_pPedPoolE");
WEAK alignas(16) char stub_177[8192] asm("_ZN6CPools14ms_pObjectPoolE");
WEAK long stub_178() asm("_ZN6CStats13IncrementStatEtf");
WEAK long stub_178() { return 0; }
WEAK long stub_179() asm("_ZN6CStats23GetFatAndMuscleModifierE16eStatModAbilities");
WEAK long stub_179() { return 0; }
WEAK alignas(16) char stub_180[8192] asm("_ZN6CTimer12ms_fTimeStepE");
WEAK alignas(16) char stub_181[8192] asm("_ZN6CTimer14m_FrameCounterE");
WEAK alignas(16) char stub_182[8192] asm("_ZN6CTimer22m_snTimeInMillisecondsE");
WEAK alignas(16) char stub_183[8192] asm("_ZN6CWorld13PlayerInFocusE");
WEAK alignas(16) char stub_184[8192] asm("_ZN6CWorld13m_aTempColPtsE");
WEAK alignas(16) char stub_185[8192] asm("_ZN6CWorld13pIgnoreEntityE");
WEAK long stub_186() asm("_ZN6CWorld14ClearScanCodesEv");
WEAK long stub_186() { return 0; }
WEAK alignas(16) char stub_187[8192] asm("_ZN6CWorld17ms_aRepeatSectorsE");
WEAK long stub_188() asm("_ZN6CWorld18FindObjectsInRangeERK7CVectorfbPssPP7CEntitybbbbb");
WEAK long stub_188() { return 0; }
WEAK long stub_189() asm("_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7CEntitybbbbbbbb");
WEAK long stub_189() { return 0; }
WEAK long stub_190() asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly");
WEAK long stub_190() { return 0; }
WEAK alignas(16) char stub_191[8192] asm("_ZN6CWorld19ms_nCurrentScanCodeE");
WEAK alignas(16) char stub_192[8192] asm("_ZN6CWorld20bForceProcessControlE");
WEAK long stub_193() asm("_ZN6CWorld38FindPlayerSlotWithRemoteVehiclePointerEPv");
WEAK long stub_193() { return 0; }
WEAK long stub_194() asm("_ZN6CWorld3AddEP7CEntity");
WEAK long stub_194() { return 0; }
WEAK long stub_195() asm("_ZN6CWorld6RemoveEP7CEntity");
WEAK long stub_195() { return 0; }
WEAK alignas(16) char stub_196[8192] asm("_ZN6CWorld7PlayersE");
WEAK long stub_197() asm("_ZN7CCamera28GetLookingForwardFirstPersonEv");
WEAK long stub_197() { return 0; }
WEAK long stub_198() asm("_ZN7CCamera8CamShakeEffff");
WEAK long stub_198() { return 0; }
WEAK long stub_199() asm("_ZN7CDarkel26RegisterCarBlownUpByPlayerEP8CVehiclei");
WEAK long stub_199() { return 0; }
WEAK long stub_200() asm("_ZN7CEntity11GetColModelEv");
WEAK long stub_200() { return 0; }
WEAK long stub_201() asm("_ZN7CEntity11SetIsStaticEb");
WEAK long stub_201() { return 0; }
WEAK long stub_202() asm("_ZN7CEntity13GetIsOnScreenEv");
WEAK long stub_202() { return 0; }
WEAK long stub_203() asm("_ZN7CEntity13UpdateRwFrameEv");
WEAK long stub_203() { return 0; }
WEAK long stub_204() asm("_ZN7CEntity14CreateRwObjectEv");
WEAK long stub_204() { return 0; }
WEAK long stub_205() asm("_ZN7CEntity15PruneReferencesEv");
WEAK long stub_205() { return 0; }
WEAK long stub_206() asm("_ZN7CEntity16AttachToRwObjectEP8RwObjectb");
WEAK long stub_206() { return 0; }
WEAK long stub_207() asm("_ZN7CEntity17RegisterReferenceEPPS_");
WEAK long stub_207() { return 0; }
WEAK long stub_208() asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
WEAK long stub_208() { return 0; }
WEAK long stub_209() asm("_ZN7CEntity21SetModelIndexNoCreateEj");
WEAK long stub_209() { return 0; }
WEAK long stub_210() asm("_ZN7CEntity3AddERK5CRect");
WEAK long stub_210() { return 0; }
WEAK long stub_211() asm("_ZN7CEntity9IsVisibleEv");
WEAK long stub_211() { return 0; }
WEAK long stub_212() asm("_ZN7CMatrix10SetRotateXEf");
WEAK long stub_212() { return 0; }
WEAK long stub_213() asm("_ZN7CMatrix12SetTranslateEfff");
WEAK long stub_213() { return 0; }
WEAK long stub_214() asm("_ZN7CMatrix14SetRotateZOnlyEf");
WEAK long stub_214() { return 0; }
WEAK long stub_215() asm("_ZN7CMatrix6AttachEP11RwMatrixTagb");
WEAK long stub_215() { return 0; }
WEAK long stub_216() asm("_ZN7CMatrix6RotateEfff");
WEAK long stub_216() { return 0; }
WEAK long stub_217() asm("_ZN7CMatrix8SetScaleEfff");
WEAK long stub_217() { return 0; }
WEAK long stub_218() asm("_ZN7CMatrix9SetRotateEfff");
WEAK long stub_218() { return 0; }
WEAK long stub_219() asm("_ZN7CMatrixC1EP11RwMatrixTagb");
WEAK long stub_219() { return 0; }
WEAK long stub_220() asm("_ZN7CMatrixC1ERKS_");
WEAK long stub_220() { return 0; }
WEAK long stub_221() asm("_ZN7CMatrixD1Ev");
WEAK long stub_221() { return 0; }
WEAK long stub_222() asm("_ZN7CMatrixaSERKS_");
WEAK long stub_222() { return 0; }
WEAK long stub_223() asm("_ZN7CObject12ObjectDamageEfP7CVectorS1_P7CEntity11eWeaponType");
WEAK long stub_223() { return 0; }
WEAK long stub_224() asm("_ZN7CObject12RefModelInfoEi");
WEAK long stub_224() { return 0; }
WEAK alignas(16) char stub_225[8192] asm("_ZN7CObject14nNoTempObjectsE");
WEAK long stub_226() asm("_ZN7CObject15SetRemapTextureEP9RwTexturePKc");
WEAK long stub_226() { return 0; }
WEAK long stub_227() asm("_ZN7CObjectC1Eib");
WEAK long stub_227() { return 0; }
WEAK long stub_228() asm("_ZN7CObjectC1Ev");
WEAK long stub_228() { return 0; }
WEAK long stub_229() asm("_ZN7CObjectnwEm");
WEAK long stub_229() { return 0; }
WEAK alignas(16) char stub_230[8192] asm("_ZN7CRemote32TakeRemoteControlledCarFromPlayerEb");
WEAK long stub_231() asm("_ZN7CVector15NormaliseAndMagEv");
WEAK long stub_231() { return 0; }
WEAK long stub_232() asm("_ZN7CVector9NormaliseEv");
WEAK long stub_232() { return 0; }
WEAK alignas(16) char stub_233[8192] asm("_ZN7CWanted33bUseNewsHeliInAdditionToPoliceE");
WEAK long stub_234() asm("_ZN7CWeapon11AddGunshellEP7CEntityRK7CVectorRK9CVector2Df");
WEAK long stub_234() { return 0; }
WEAK long stub_235() asm("_ZN7CWeapon14FireInstantHitEP7CEntityP7CVectorS3_S1_S3_S3_bb");
WEAK long stub_235() { return 0; }
WEAK long stub_236() asm("_ZN7CWeapon16DoTankDoomAimingEP7CEntityS1_P7CVectorS3_");
WEAK long stub_236() { return 0; }
WEAK long stub_237() asm("_ZN7CWeaponC1E11eWeaponTypei");
WEAK long stub_237() { return 0; }
WEAK long stub_238() asm("_ZN8CCarCtrl15ReconsiderRouteEP8CVehicle");
WEAK long stub_238() { return 0; }
WEAK long stub_239() asm("_ZN8CCarCtrl16ScanForPedDangerEP8CVehicle");
WEAK long stub_239() { return 0; }
WEAK long stub_240() asm("_ZN8CCarCtrl16UpdateCarOnRailsEP8CVehicle");
WEAK long stub_240() { return 0; }
WEAK alignas(16) char stub_241[8192] asm("_ZN8CCarCtrl19NumAmbulancesOnDutyE");
WEAK alignas(16) char stub_242[8192] asm("_ZN8CCarCtrl19NumFireTrucksOnDutyE");
WEAK long stub_243() asm("_ZN8CCarCtrl21SteerAICarWithPhysicsEP8CVehicle");
WEAK long stub_243() { return 0; }
WEAK long stub_244() asm("_ZN8CCarCtrl26SwitchVehicleToRealPhysicsEP8CVehicle");
WEAK long stub_244() { return 0; }
WEAK long stub_245() asm("_ZN8CGeneral11GetATanOfXYEff");
WEAK long stub_245() { return 0; }
WEAK long stub_246() asm("_ZN8CShadows21StoreShadowForVehicleEP8CVehiclei");
WEAK long stub_246() { return 0; }
WEAK long stub_247() asm("_ZN8CVehicle12ActivateBombEv");
WEAK long stub_247() { return 0; }
WEAK long stub_248() asm("_ZN8CVehicle12ProcessWheelER7CVectorS1_S1_S1_ifffcPfP11tWheelStatet");
WEAK long stub_248() { return 0; }
WEAK long stub_249() asm("_ZN8CVehicle13FlyingControlE12eFlightModelffff");
WEAK long stub_249() { return 0; }
WEAK long stub_250() asm("_ZN8CVehicle13RemoveUpgradeEi");
WEAK long stub_250() { return 0; }
WEAK long stub_251() asm("_ZN8CVehicle13SetModelIndexEj");
WEAK long stub_251() { return 0; }
WEAK long stub_252() asm("_ZN8CVehicle13SetupLightingEv");
WEAK long stub_252() { return 0; }
WEAK long stub_253() asm("_ZN8CVehicle14DeleteRwObjectEv");
WEAK long stub_253() { return 0; }
WEAK long stub_254() asm("_ZN8CVehicle14RemoveLightingEb");
WEAK long stub_254() { return 0; }
WEAK long stub_255() asm("_ZN8CVehicle15DoHeadLightBeamEiR7CMatrixh");
WEAK long stub_255() { return 0; }
WEAK long stub_256() asm("_ZN8CVehicle15DoVehicleLightsER7CMatrixj");
WEAK long stub_256() { return 0; }
WEAK long stub_257() asm("_ZN8CVehicle15GetRideAnimDataEv");
WEAK long stub_257() { return 0; }
WEAK long stub_258() asm("_ZN8CVehicle15ProcessCarAlarmEv");
WEAK long stub_258() { return 0; }
WEAK long stub_259() asm("_ZN8CVehicle15ProcessOpenDoorEP4CPedjjjf");
WEAK long stub_259() { return 0; }
WEAK long stub_260() asm("_ZN8CVehicle16UpdateClumpAlphaEv");
WEAK long stub_260() { return 0; }
WEAK long stub_261() asm("_ZN8CVehicle17AddVehicleUpgradeEi");
WEAK long stub_261() { return 0; }
WEAK long stub_262() asm("_ZN8CVehicle17KillPedsInVehicleEv");
WEAK long stub_262() { return 0; }
WEAK long stub_263() asm("_ZN8CVehicle17UpdateTractorLinkEbb");
WEAK long stub_263() { return 0; }
WEAK long stub_264() asm("_ZN8CVehicle17UpdateTrailerLinkEbb");
WEAK long stub_264() { return 0; }
WEAK long stub_265() asm("_ZN8CVehicle18DoDriveByShootingsEv");
WEAK long stub_265() { return 0; }
WEAK long stub_266() asm("_ZN8CVehicle18GetHasDualExhaustsEv");
WEAK long stub_266() { return 0; }
WEAK long stub_267() asm("_ZN8CVehicle18GetSpecialColModelEv");
WEAK long stub_267() { return 0; }
WEAK long stub_268() asm("_ZN8CVehicle18ProcessBoatControlEP17tBoatHandlingDataRfbb");
WEAK long stub_268() { return 0; }
WEAK alignas(16) char stub_269[8192] asm("_ZN8CVehicle18m_aSpecialColModelE");
WEAK long stub_270() asm("_ZN8CVehicle19AddExhaustParticlesEv");
WEAK long stub_270() { return 0; }
WEAK long stub_271() asm("_ZN8CVehicle19CanVehicleBeDamagedEP7CEntity11eWeaponTypePh");
WEAK long stub_271() { return 0; }
WEAK long stub_272() asm("_ZN8CVehicle19PickRandomPassengerEv");
WEAK long stub_272() { return 0; }
WEAK long stub_273() asm("_ZN8CVehicle19ProcessDrivingAnimsEP4CPedh");
WEAK long stub_273() { return 0; }
WEAK long stub_274() asm("_ZN8CVehicle19ProcessSirenAndHornEb");
WEAK long stub_274() { return 0; }
WEAK long stub_275() asm("_ZN8CVehicle19ReduceVehicleDamageERf");
WEAK long stub_275() { return 0; }
WEAK long stub_276() asm("_ZN8CVehicle19UpdatePassengerListEv");
WEAK long stub_276() { return 0; }
WEAK alignas(16) char stub_277[8192] asm("_ZN8CVehicle19WHEELSPIN_FALL_RATEE");
WEAK alignas(16) char stub_278[8192] asm("_ZN8CVehicle19WHEELSPIN_RISE_RATEE");
WEAK long stub_279() asm("_ZN8CVehicle20ProcessWheelRotationE11tWheelStateRK7CVectorS3_f");
WEAK long stub_279() { return 0; }
WEAK long stub_280() asm("_ZN8CVehicle20ReactToVehicleDamageEP4CPed");
WEAK long stub_280() { return 0; }
WEAK long stub_281() asm("_ZN8CVehicle20SetComponentRotationEP7RwFrameifb");
WEAK long stub_281() { return 0; }
WEAK alignas(16) char stub_282[8192] asm("_ZN8CVehicle21WHEELSPIN_TARGET_RATEE");
WEAK long stub_283() asm("_ZN8CVehicle22ChangeLawEnforcerStateEh");
WEAK long stub_283() { return 0; }
WEAK long stub_284() asm("_ZN8CVehicle22SetComponentVisibilityEP7RwFramej");
WEAK long stub_284() { return 0; }
WEAK long stub_285() asm("_ZN8CVehicle23AddSingleWheelParticlesE11tWheelStatejffP9CColPointP7CVectorfijPbj");
WEAK long stub_285() { return 0; }
WEAK long stub_286() asm("_ZN8CVehicle23AddWaterSplashParticlesEv");
WEAK long stub_286() { return 0; }
WEAK long stub_287() asm("_ZN8CVehicle23ProcessDelayedExplosionEv");
WEAK long stub_287() { return 0; }
WEAK alignas(16) char stub_288[8192] asm("_ZN8CVehicle23m_aSpecialHydraulicDataE");
WEAK alignas(16) char stub_289[8192] asm("_ZN8CVehicle23ms_fRailTrackResistanceE");
WEAK long stub_290() asm("_ZN8CVehicle24KillPedsGettingInVehicleEv");
WEAK long stub_290() { return 0; }
WEAK alignas(16) char stub_291[8192] asm("_ZN8CVehicle25bDisableRemoteDetonationE");
WEAK long stub_292() asm("_ZN8CVehicle26AddDamagedVehicleParticlesEv");
WEAK long stub_292() { return 0; }
WEAK alignas(16) char stub_293[8192] asm("_ZN8CVehicle27WHEELSPIN_INAIR_TARGET_RATEE");
WEAK long stub_294() asm("_ZN8CVehicle30FlagToDestroyWhenNextProcessedEv");
WEAK long stub_294() { return 0; }
WEAK long stub_295() asm("_ZN8CVehicle30SpecialEntityPreCollisionStuffEP9CPhysicalbRbS2_S2_S2_");
WEAK long stub_295() { return 0; }
WEAK long stub_296() asm("_ZN8CVehicle31SpecialEntityCalcCollisionStepsERbS0_");
WEAK long stub_296() { return 0; }
WEAK alignas(16) char stub_297[8192] asm("_ZN8CVehicle34bDisableRemoteDetonationOnContactE");
WEAK long stub_298() asm("_ZN8CVehicle4LoadEv");
WEAK long stub_298() { return 0; }
WEAK long stub_299() asm("_ZN8CVehicle4SaveEv");
WEAK long stub_299() { return 0; }
WEAK long stub_300() asm("_ZN8CVehicle6RenderEv");
WEAK long stub_300() { return 0; }
WEAK long stub_301() asm("_ZN8CVehicle9PreRenderEv");
WEAK long stub_301() { return 0; }
WEAK long stub_302() asm("_ZN8CVehicleC2Eh");
WEAK long stub_302() { return 0; }
WEAK long stub_303() asm("_ZN8CVehicleD2Ev");
WEAK long stub_303() { return 0; }
WEAK long stub_304() asm("_ZN8CVehicledlEPv");
WEAK long stub_304() { return 0; }
WEAK alignas(16) char stub_305[8192] asm("_ZN8CWeather10EarthquakeE");
WEAK alignas(16) char stub_306[8192] asm("_ZN8CWeather8WetRoadsE");
WEAK long stub_307() asm("_ZN9CColPointaSERKS_");
WEAK long stub_307() { return 0; }
WEAK long stub_308() asm("_ZN9CPhysical10ApplyForceE7CVectorS0_b");
WEAK long stub_308() { return 0; }
WEAK long stub_309() asm("_ZN9CPhysical11SkipPhysicsEv");
WEAK long stub_309() { return 0; }
WEAK long stub_310() asm("_ZN9CPhysical12ProcessShiftEv");
WEAK long stub_310() { return 0; }
WEAK long stub_311() asm("_ZN9CPhysical13TestCollisionEb");
WEAK long stub_311() { return 0; }
WEAK long stub_312() asm("_ZN9CPhysical14ApplyMoveForceE7CVector");
WEAK long stub_312() { return 0; }
WEAK long stub_313() asm("_ZN9CPhysical14ApplyMoveSpeedEv");
WEAK long stub_313() { return 0; }
WEAK long stub_314() asm("_ZN9CPhysical14ApplyTurnForceE7CVectorS0_");
WEAK long stub_314() { return 0; }
WEAK long stub_315() asm("_ZN9CPhysical14ApplyTurnSpeedEv");
WEAK long stub_315() { return 0; }
WEAK long stub_316() asm("_ZN9CPhysical14CheckCollisionEv");
WEAK long stub_316() { return 0; }
WEAK long stub_317() asm("_ZN9CPhysical14ProcessControlEv");
WEAK long stub_317() { return 0; }
WEAK alignas(16) char stub_318[8192] asm("_ZN9CPhysical16AddToMovingListEv");
WEAK long stub_319() asm("_ZN9CPhysical16ProcessCollisionEv");
WEAK long stub_319() { return 0; }
WEAK long stub_320() asm("_ZN9CPhysical18AddCollisionRecordEP7CEntity");
WEAK long stub_320() { return 0; }
WEAK long stub_321() asm("_ZN9CPhysical20ApplySpringCollisionEfR7CVectorS1_ffRf");
WEAK long stub_321() { return 0; }
WEAK long stub_322() asm("_ZN9CPhysical20ApplySpringDampeningEffR7CVectorS1_S1_");
WEAK long stub_322() { return 0; }
WEAK long stub_323() asm("_ZN9CPhysical20RemoveFromMovingListEv");
WEAK long stub_323() { return 0; }
WEAK long stub_324() asm("_ZN9CPhysical23ApplySpringCollisionAltEfR7CVectorS1_ffS1_Rf");
WEAK long stub_324() { return 0; }
WEAK long stub_325() asm("_ZN9CPhysical3AddEv");
WEAK long stub_325() { return 0; }
WEAK long stub_326() asm("_ZN9CPhysical6RemoveEv");
WEAK long stub_326() { return 0; }
WEAK long stub_327() asm("_ZN9CPhysical8GetSpeedE7CVector");
WEAK long stub_327() { return 0; }
WEAK long stub_328() asm("_ZN9cBuoyancy15ProcessBuoyancyEP9CPhysicalfP7CVectorS3_");
WEAK long stub_328() { return 0; }
WEAK long stub_329() asm("_ZNK12CEventDamage10AffectsPedEP4CPed");
WEAK long stub_329() { return 0; }
WEAK long stub_330() asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
WEAK long stub_330() { return 0; }
WEAK long stub_331() asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
WEAK long stub_331() { return 0; }
WEAK long stub_332() asm("_ZNK14CDamageManager13GetDoorStatusE6eDoors");
WEAK long stub_332() { return 0; }
WEAK long stub_333() asm("_ZNK14CDamageManager14GetLightStatusE7eLights");
WEAK long stub_333() { return 0; }
WEAK long stub_334() asm("_ZNK14CDamageManager14GetPanelStatusEi");
WEAK long stub_334() { return 0; }
WEAK long stub_335() asm("_ZNK14CDamageManager14GetWheelStatusEi");
WEAK long stub_335() { return 0; }
WEAK long stub_336() asm("_ZNK14CDamageManager15GetEngineStatusEv");
WEAK long stub_336() { return 0; }
WEAK long stub_337() asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
WEAK long stub_337() { return 0; }
WEAK long stub_338() asm("_ZNK4CPed8IsPlayerEv");
WEAK long stub_338() { return 0; }
WEAK long stub_339() asm("_ZNK5CDoor11IsFullyOpenEv");
WEAK long stub_339() { return 0; }
WEAK long stub_340() asm("_ZNK5CDoor17GetAngleOpenRatioEv");
WEAK long stub_340() { return 0; }
WEAK long stub_341() asm("_ZNK5CDoor8IsClosedEv");
WEAK long stub_341() { return 0; }
WEAK long stub_342() asm("_ZNK5CPoolI4CPedE5GetAtEi");
WEAK long stub_342() { return 0; }
WEAK long stub_343() asm("_ZNK5CPoolI7CObjectE5GetAtEi");
WEAK long stub_343() { return 0; }
WEAK long stub_344() asm("_ZNK7CMatrix8UpdateRWEv");
WEAK long stub_344() { return 0; }
WEAK long stub_345() asm("_ZNK8CVehicle12IsUpsideDownEv");
WEAK long stub_345() { return 0; }
WEAK long stub_346() asm("_ZNK8CVehicle14CanPedEnterCarEv");
WEAK long stub_346() { return 0; }
WEAK long stub_347() asm("_ZNK8CVehicle16CanPedJumpOutCarEP4CPed");
WEAK long stub_347() { return 0; }
WEAK long stub_348() asm("_ZNK8CVehicle16CanPedStepOutCarEb");
WEAK long stub_348() { return 0; }
WEAK long stub_349() asm("_ZNK8CVehicle17CanDoorsBeDamagedEv");
WEAK long stub_349() { return 0; }
WEAK long stub_350() asm("_ZNK8CVehicle20GetVehicleAppearanceEv");
WEAK long stub_350() { return 0; }
WEAK long stub_351() asm("_ZNK8CVehicle23IsLawEnforcementVehicleEv");
WEAK long stub_351() { return 0; }
WEAK long stub_352() asm("_ZNK8CVehicle9UsesSirenEv");
WEAK long stub_352() { return 0; }
WEAK long stub_353() asm("_ZNK9CPhysical12GetBoundRectEv");
WEAK long stub_353() { return 0; }
WEAK alignas(16) char stub_354[8192] asm("_ZTI8CVehicle");
WEAK alignas(16) char stub_355[8192] asm("_ZTV16CEventSoundQuiet");
WEAK alignas(16) char stub_356[8192] asm("_ZTV30CEventVehicleDamageCollision");
WEAK alignas(16) char stub_357[8192] asm("_ZTVN10__cxxabiv120__si_class_type_infoE");
WEAK long stub_358() asm("_ZmlRK7CMatrixRK7CVector");
WEAK long stub_358() { return 0; }
WEAK alignas(16) char stub_359[8192] asm("aAutomobileColPoints");
WEAK alignas(16) char stub_360[8192] asm("fBurstForceMult");
WEAK alignas(16) char stub_361[8192] asm("gFireManager");
WEAK alignas(16) char stub_362[8192] asm("g_InterestingEvents");
WEAK alignas(16) char stub_363[8192] asm("g_fx");
WEAK alignas(16) char stub_364[8192] asm("g_fxMan");
WEAK alignas(16) char stub_365[8192] asm("g_surfaceInfos");
WEAK alignas(16) char stub_366[8192] asm("mod_Buoyancy");
WEAK alignas(16) char stub_367[8192] asm("mod_HandlingManager");
WEAK alignas(16) char stub_368[8192] asm("pOldMatTexture");
WEAK alignas(16) char stub_369[8192] asm("sincosf");

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

int main() {
    CHECK(sizeof(CAutomobile) == 0xBC8);
    CHECK(sizeof(CDamageManager) == 0x18);
    CHECK(sizeof(CDoor) == 0x18);
    CHECK(sizeof(CBouncingPanel) == 0x20);
    CHECK(sizeof(cTransmission) == 0x68);

    alignas(16) static char storage[sizeof(CAutomobile)];
    std::memset(storage, 0, sizeof(storage));
    extern char automobileVtable[] asm("_ZTV11CAutomobile");
    *reinterpret_cast<void**>(storage) = automobileVtable + 0x10;
    CAutomobile* car = reinterpret_cast<CAutomobile*>(storage);

    // Door queries needing CDamageManager (weak stub) are not
    // exercised here; the uint32 component-18 path is self-contained.
    CHECK(car->IsDoorMissing(18u));
    CHECK(car->IsDoorReady(18u));
    CHECK(!car->IsDoorMissing(99u));

    // Taxi light flag round-trip.
    car->SetTaxiLight(true);
    CHECK(car->m_nAutomobileFlags.bTaxiLight);
    car->SetTaxiLight(false);
    CHECK(!car->m_nAutomobileFlags.bTaxiLight);

    // Suspension reset: ratios 1, history untouched (quirk).
    car->m_aRatioHistory[0] = 0.25f;
    car->ResetSuspension();
    CHECK(car->m_aWheelRatios[0] == 1.0f);
    CHECK(car->m_aRatioHistory[0] == 0.25f);
    CHECK(car->GetAllWheelsOffGround());

    car->m_fHeightAboveRoad = 0.5f;
    CHECK(car->GetHeightAboveRoad() == 0.5f);
    car->nNoOfContactWheels = 3;
    CHECK(car->GetNumContactWheels() == 3);
    CHECK(car->GetJackedCounter() == 500);
    // CAutomobile override bare true (disasm ab39a4ce 0x67E570:
    // orr w0,wzr,#1; ret), unlike CVehicle base false.
    CHECK(car->IsRoomForPedToLeaveCar(0, nullptr));
    CHECK(car->KnockPedOutCar(static_cast<eWeaponType>(0), 0, nullptr) == nullptr);

    // Bus door timer minimum duration.
    car->SetBusDoorTimer(10, false);
    CHECK(car->m_nBusDoorTimer - car->m_nBusDoorStart >= 1000);

    // Heli orientation clear.
    car->HeliRequestedOrientation = 1.0f;
    car->ClearHeliOrientation();
    CHECK(car->HeliRequestedOrientation == -1.0f);

    if (failures == 0)
        std::printf("test_automobile: all checks passed\n");
    return failures ? 1 : 0;
}
