// Host tests for CVehicle. External symbols stubbed weak at
// their real mangled names (generated from nm -u Vehicle.o);
// only Vehicle.cpp is linked. Pure-logic paths exercised.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#include "../source/game/Vehicles/Vehicle.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)


alignas(16) __attribute__((weak)) char stub_data_0[0x10000] asm("AudioEngine");
alignas(16) __attribute__((weak)) char stub_data_1[0x10000] asm("MI_HYDRAULICS");
alignas(16) __attribute__((weak)) char stub_data_2[0x10000] asm("MI_NITRO_BOTTLE_DOUBLE");
alignas(16) __attribute__((weak)) char stub_data_3[0x10000] asm("MI_NITRO_BOTTLE_LARGE");
alignas(16) __attribute__((weak)) char stub_data_4[0x10000] asm("MI_NITRO_BOTTLE_SMALL");
alignas(16) __attribute__((weak)) char stub_data_5[0x10000] asm("MI_OFFROAD_WHEEL");
alignas(16) __attribute__((weak)) char stub_data_6[0x10000] asm("MI_STEREO_UPGRADE");
alignas(16) __attribute__((weak)) char stub_data_7[0x10000] asm("Scene");
alignas(16) __attribute__((weak)) char stub_data_8[0x10000] asm("TheCamera");
alignas(16) __attribute__((weak)) char stub_data_9[0x10000] asm("WS_ALREADY_SPINNING_LOSS");
alignas(16) __attribute__((weak)) char stub_data_10[0x10000] asm("WS_TRAC_FRAC_LIMIT");
extern "C" __attribute__((weak)) void stub_fn_11() asm("_Z12CrossProductRK7CVectorS1_");
void stub_fn_11() {}
extern "C" __attribute__((weak)) void stub_fn_12() asm("_Z13CopyObjectsCBP8RwObjectPv");
void stub_fn_12() {}
extern "C" __attribute__((weak)) void stub_fn_13() asm("_Z13FindPlayerPedi");
void stub_fn_13() {}
extern "C" __attribute__((weak)) void stub_fn_14() asm("_Z13FindUpgradeCBP8RpAtomicPv");
void stub_fn_14() {}
extern "C" __attribute__((weak)) void stub_fn_15() asm("_Z13RwTextureReadPKcS0_");
void stub_fn_15() {}
extern "C" __attribute__((weak)) void stub_fn_16() asm("_Z14RwFrameDestroyP7RwFrame");
void stub_fn_16() {}
extern "C" __attribute__((weak)) void stub_fn_17() asm("_Z14RwMatrixUpdateP11RwMatrixTag");
void stub_fn_17() {}
extern "C" __attribute__((weak)) void stub_fn_18() asm("_Z14SetCompAlphaCBP10RpMaterialPv");
void stub_fn_18() {}
extern "C" __attribute__((weak)) void stub_fn_19() asm("_Z15RemoveObjectsCBP7RwFramePv");
void stub_fn_19() {}
extern "C" __attribute__((weak)) void stub_fn_20() asm("_Z15RemoveObjectsCBP8RwObjectPv");
void stub_fn_20() {}
extern "C" __attribute__((weak)) void stub_fn_21() asm("_Z15RemoveUpgradeCBP8RpAtomicPv");
void stub_fn_21() {}
extern "C" __attribute__((weak)) void stub_fn_22() asm("_Z15RwFrameAddChildP7RwFrameS0_");
void stub_fn_22() {}
extern "C" __attribute__((weak)) void stub_fn_23() asm("_Z16RpAtomicGetFrameP8RpAtomic");
void stub_fn_23() {}
extern "C" __attribute__((weak)) void stub_fn_24() asm("_Z16RpAtomicSetFrameP8RpAtomicP7RwFrame");
void stub_fn_24() {}
extern "C" __attribute__((weak)) void stub_fn_25() asm("_Z16RpClumpAddAtomicP7RpClumpP8RpAtomic");
void stub_fn_25() {}
extern "C" __attribute__((weak)) void stub_fn_26() asm("_Z16RwFrameGetMatrixP7RwFrame");
void stub_fn_26() {}
extern "C" __attribute__((weak)) void stub_fn_27() asm("_Z16RwRenderStateSet13RwRenderStatePv");
void stub_fn_27() {}
extern "C" __attribute__((weak)) void stub_fn_28() asm("_Z16RwTextureDestroyP9RwTexture");
void stub_fn_28() {}
static int g_findPlayerVehicleCalls = 0;
extern "C" __attribute__((weak)) void* stub_fn_29(int, bool)
    asm("_Z17FindPlayerVehicleib");
void* stub_fn_29(int, bool) { ++g_findPlayerVehicleCalls; return nullptr; }
extern "C" __attribute__((weak)) void stub_fn_30() asm("_Z17SetAmbientColoursv");
void stub_fn_30() {}
extern "C" __attribute__((weak)) void stub_fn_31() asm("_Z19ActivateDirectionalv");
void stub_fn_31() {}
extern "C" __attribute__((weak)) void stub_fn_32() asm("_Z19RemoveAllUpgradesCBP8RpAtomicPv");
void stub_fn_32() {}
extern "C" __attribute__((weak)) void stub_fn_33() asm("_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_");
void stub_fn_33() {}
extern "C" __attribute__((weak)) void stub_fn_34() asm("_Z20RwFrameForAllObjectsP7RwFramePFP8RwObjectS2_PvES3_");
void stub_fn_34() {}
extern "C" __attribute__((weak)) void stub_fn_35() asm("_Z21DeActivateDirectionalv");
void stub_fn_35() {}
extern "C" __attribute__((weak)) void stub_fn_36() asm("_Z21RwFrameForAllChildrenP7RwFramePFS0_S0_PvES1_");
void stub_fn_36() {}
extern "C" __attribute__((weak)) void stub_fn_37() asm("_Z24FindReplacementUpgradeCBP8RwObjectPv");
void stub_fn_37() {}
extern "C" __attribute__((weak)) void stub_fn_38() asm("_Z25RpGeometryForAllMaterialsP10RpGeometryPFP10RpMaterialS2_PvES3_");
void stub_fn_38() {}
extern "C" __attribute__((weak)) void stub_fn_39() asm("_Z28SetVehicleAtomicVisibilityCBP7RwFramePv");
void stub_fn_39() {}
extern "C" __attribute__((weak)) void stub_fn_40() asm("_Z28SetVehicleAtomicVisibilityCBP8RwObjectPv");
void stub_fn_40() {}
static void* g_assocResult = nullptr;
static unsigned g_assocAnims[8] = {};
static int g_assocCalls = 0;
extern "C" __attribute__((weak)) void* stub_fn_41(void*, unsigned)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
void* stub_fn_41(void*, unsigned anim) {
    if (g_assocCalls < 8) g_assocAnims[g_assocCalls] = anim;
    ++g_assocCalls;
    return g_assocResult;
}
extern "C" __attribute__((weak)) void stub_fn_42() asm("_Z36SetLightColoursForPedsCarsAndObjectsf");
void stub_fn_42() {}
extern "C" __attribute__((weak)) void stub_fn_43() asm("_Z36WorldReplaceNormalLightsWithScorchedP7RpWorldf");
void stub_fn_43() {}
extern "C" __attribute__((weak)) void stub_fn_44() asm("_Z6InvertRK7CMatrixRS_");
void stub_fn_44() {}
extern "C" __attribute__((weak)) void stub_fn_45() asm("_ZN10CCullZones9CamNoRainEv");
void stub_fn_45() {}
extern "C" __attribute__((weak)) void stub_fn_46() asm("_ZN10CGameLogic17IsCoopGameGoingOnEv");
void stub_fn_46() {}
alignas(16) __attribute__((weak)) char stub_data_47[0x10000] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern "C" __attribute__((weak)) void stub_fn_48() asm("_ZN10CPlayerPed20SetWantedLevelNoDropEi");
void stub_fn_48() {}
extern "C" __attribute__((weak)) void stub_fn_49() asm("_ZN10CPlayerPed23DoesPlayerWantNewWeaponE11eWeaponTypeb");
void stub_fn_49() {}
extern "C" __attribute__((weak)) void stub_fn_50() asm("_ZN10CStreaming12RequestModelEii");
void stub_fn_50() {}
alignas(16) __attribute__((weak)) char stub_data_51[0x10000] asm("_ZN10CStreaming16ms_aInfoForModelE");
extern "C" __attribute__((weak)) void stub_fn_52() asm("_ZN10CStreaming19SetModelIsDeletableEi");
void stub_fn_52() {}
extern "C" __attribute__((weak)) void stub_fn_53() asm("_ZN10FxSystem_c12SetConstTimeEhf");
void stub_fn_53() {}
extern "C" __attribute__((weak)) void stub_fn_54() asm("_ZN10FxSystem_c4KillEv");
void stub_fn_54() {}
extern "C" __attribute__((weak)) void stub_fn_55() asm("_ZN10FxSystem_c4PlayEv");
void stub_fn_55() {}
extern "C" __attribute__((weak)) void stub_fn_56() asm("_ZN10FxSystem_c9SetVelAddEP5RwV3d");
void stub_fn_56() {}
extern "C" __attribute__((weak)) void stub_fn_57() asm("_ZN11CAutomobile14NitrousControlEa");
void stub_fn_57() {}
extern "C" __attribute__((weak)) void stub_fn_58() asm("_ZN11CAutomobile33CustomCarPlate_AfterRenderingStopEP17CVehicleModelInfo");
void stub_fn_58() {}
extern "C" __attribute__((weak)) void stub_fn_59() asm("_ZN11CAutomobile35CustomCarPlate_BeforeRenderingStartEP17CVehicleModelInfo");
void stub_fn_59() {}
extern "C" __attribute__((weak)) void stub_fn_60() asm("_ZN11CEventGroup3AddER6CEventb");
void stub_fn_60() {}
extern "C" __attribute__((weak)) void stub_fn_61() asm("_ZN11CPlayerInfo9AddHealthEi");
void stub_fn_61() {}
extern "C" __attribute__((weak)) void stub_fn_62() asm("_ZN11CPopulation11AddPedInCarEP8CVehiclebiibb");
void stub_fn_62() {}
extern "C" __attribute__((weak)) void stub_fn_63() asm("_ZN11CPopulation6AddPedE8ePedTypejRK7CVectorb");
void stub_fn_63() {}
extern "C" __attribute__((weak)) void stub_fn_64() asm("_ZN11CPopulation9RemovePedEP4CPed");
void stub_fn_64() {}
alignas(16) __attribute__((weak)) char stub_data_65[0x10000] asm("_ZN11CTheScripts14pActiveScriptsE");
extern "C" __attribute__((weak)) void stub_fn_66() asm("_ZN11FxManager_c14CreateFxSystemEPcP5RwV3dP11RwMatrixTagh");
void stub_fn_66() {}
extern "C" __attribute__((weak)) void stub_fn_67() asm("_ZN11FxManager_c15DestroyFxSystemEP10FxSystem_c");
void stub_fn_67() {}
static void* g_blendResult = nullptr;
static int g_blendCalls = 0;
static int g_blendGroup = -1;
static unsigned g_blendAnim = 0;
extern "C" __attribute__((weak)) void* stub_fn_68(void*, int, unsigned, float)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
void* stub_fn_68(void*, int group, unsigned anim, float) {
    ++g_blendCalls; g_blendGroup = group; g_blendAnim = anim;
    return g_blendResult;
}
static int g_reportWeaponCalls = 0;
static void* g_reportSelf = nullptr;
static int g_reportEvent = -1;
static int g_reportType = -1;
extern "C" __attribute__((weak)) void stub_fn_69(void*, int, int, void*)
    asm("_ZN12CAudioEngine17ReportWeaponEventEi11eWeaponTypeP9CPhysical");
void stub_fn_69(void* self, int event, int type, void*) {
    ++g_reportWeaponCalls; g_reportSelf = self;
    g_reportEvent = event; g_reportType = type;
}
extern "C" __attribute__((weak)) void stub_fn_70() asm("_ZN12CAudioEngine19SetRadioBassSettingEa");
void stub_fn_70() {}
extern "C" __attribute__((weak)) void stub_fn_71() asm("_ZN12CEventDamageC1EP7CEntityj11eWeaponType14ePedPieceTypeshbb");
void stub_fn_71() {}
extern "C" __attribute__((weak)) void stub_fn_72() asm("_ZN12CEventDamageD1Ev");
void stub_fn_72() {}
extern "C" __attribute__((weak)) void stub_fn_73() asm("_ZN12CPointLights27RemoveLightsAffectingObjectEv");
void stub_fn_73() {}
extern "C" __attribute__((weak)) void stub_fn_74() asm("_ZN12CPointLights29GenerateLightsAffectingObjectEPK7CVectorPfP7CEntity");
void stub_fn_74() {}
extern "C" __attribute__((weak)) void stub_fn_75() asm("_ZN13CCarEnterExit17SetPedInCarDirectEP4CPedP8CVehicleib");
void stub_fn_75() {}
extern "C" __attribute__((weak)) void stub_fn_76() asm("_ZN13CCarEnterExit35ComputeTargetDoorToEnterAsPassengerERK8CVehiclei");
void stub_fn_76() {}
extern "C" __attribute__((weak)) void stub_fn_77() asm("_ZN14CBaseModelInfo6AddRefEv");
void stub_fn_77() {}
extern "C" __attribute__((weak)) void stub_fn_78() asm("_ZN14CCarFXRenderer20SetFxEnvMapLightMultEf");
void stub_fn_78() {}
extern "C" __attribute__((weak)) void stub_fn_79() asm("_ZN14CCarFXRenderer9RemapDirtEP17CVehicleModelInfoj");
void stub_fn_79() {}
extern "C" __attribute__((weak)) void stub_fn_80() asm("_ZN14CDamageManager15SetEngineStatusEj");
void stub_fn_80() {}
alignas(16) __attribute__((weak)) char stub_data_81[0x10000] asm("_ZN14MobileSettings8settingsE");
extern "C" __attribute__((weak)) void stub_fn_82() asm("_ZN14SurfaceInfos_c13MakesCarCleanEj");
void stub_fn_82() {}
extern "C" __attribute__((weak)) void stub_fn_83() asm("_ZN14SurfaceInfos_c13MakesCarDirtyEj");
void stub_fn_83() {}
extern "C" __attribute__((weak)) void stub_fn_84() asm("_ZN14SurfaceInfos_c15CreatesWheelMudEj");
void stub_fn_84() {}
extern "C" __attribute__((weak)) void stub_fn_85() asm("_ZN14SurfaceInfos_c16CreatesWheelDustEj");
void stub_fn_85() {}
extern "C" __attribute__((weak)) void stub_fn_86() asm("_ZN14SurfaceInfos_c16CreatesWheelSandEj");
void stub_fn_86() {}
extern "C" __attribute__((weak)) void stub_fn_87() asm("_ZN14SurfaceInfos_c17CreatesWheelGrassEj");
void stub_fn_87() {}
extern "C" __attribute__((weak)) void stub_fn_88() asm("_ZN14SurfaceInfos_c17CreatesWheelSprayEj");
void stub_fn_88() {}
extern "C" __attribute__((weak)) void stub_fn_89() asm("_ZN14SurfaceInfos_c18CreatesWheelGravelEj");
void stub_fn_89() {}
extern "C" __attribute__((weak)) void stub_fn_90() asm("_ZN14SurfaceInfos_c6IsSandEj");
void stub_fn_90() {}
extern "C" __attribute__((weak)) void stub_fn_91() asm("_ZN14SurfaceInfos_c7IsWaterEj");
void stub_fn_91() {}
extern "C" __attribute__((weak)) void stub_fn_92() asm("_ZN15CClumpModelInfo14GetFrameFromIdEP7RpClumpi");
void stub_fn_92() {}
extern "C" __attribute__((weak)) void stub_fn_93() asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih");
void stub_fn_93() {}
extern "C" __attribute__((weak)) void stub_fn_94() asm("_ZN17CEventVehicleDiedC1EP8CVehicle");
void stub_fn_94() {}
extern "C" __attribute__((weak)) void stub_fn_95() asm("_ZN17CEventVehicleDiedD1Ev");
void stub_fn_95() {}
extern "C" __attribute__((weak)) void stub_fn_96() asm("_ZN17CVehicleModelInfo12GetNumRemapsEv");
void stub_fn_96() {}
alignas(16) __attribute__((weak)) char stub_data_97[0x10000] asm("_ZN17CVehicleModelInfo12ms_compsUsedE");
extern "C" __attribute__((weak)) void stub_fn_98() asm("_ZN17CVehicleModelInfo14SetEnvMapCoeffEf");
void stub_fn_98() {}
extern "C" __attribute__((weak)) void stub_fn_99() asm("_ZN17CVehicleModelInfo15SetAtomicFlagCBEP8RwObjectPv");
void stub_fn_99() {}
extern "C" __attribute__((weak)) void stub_fn_100() asm("_ZN17CVehicleModelInfo15SetupLightFlagsEP8CVehicle");
void stub_fn_100() {}
extern "C" __attribute__((weak)) void stub_fn_101() asm("_ZN17CVehicleModelInfo16SetVehicleColourEhhhh");
void stub_fn_101() {}
alignas(16) __attribute__((weak)) char stub_data_102[0x10000] asm("_ZN17CVehicleModelInfo16ms_pRemapTextureE");
extern "C" __attribute__((weak)) void stub_fn_103() asm("_ZN17CVehicleModelInfo17ClearAtomicFlagCBEP8RwObjectPv");
void stub_fn_103() {}
alignas(16) __attribute__((weak)) char stub_data_104[0x10000] asm("_ZN17CVehicleModelInfo17ms_linkedUpgradesE");
extern "C" __attribute__((weak)) void stub_fn_105() asm("_ZN17CVehicleModelInfo18HasAlphaMaterialCBEP10RpMaterialPv");
void stub_fn_105() {}
extern "C" __attribute__((weak)) void stub_fn_106() asm("_ZN17CVehicleModelInfo20SetEditableMaterialsEP7RpClump");
void stub_fn_106() {}
extern "C" __attribute__((weak)) void stub_fn_107() asm("_ZN17CVehicleModelInfo20SetRenderPipelinesCBEP8RpAtomicPv");
void stub_fn_107() {}
extern "C" __attribute__((weak)) void stub_fn_108() asm("_ZN17CVehicleModelInfo21GetCustomCarPlateTextEv");
void stub_fn_108() {}
extern "C" __attribute__((weak)) void stub_fn_109() asm("_ZN17CVehicleModelInfo21SetCustomCarPlateTextEPc");
void stub_fn_109() {}
extern "C" __attribute__((weak)) void stub_fn_110() asm("_ZN17CVehicleModelInfo22ResetEditableMaterialsEP7RpClump");
void stub_fn_110() {}
extern "C" __attribute__((weak)) void stub_fn_111() asm("_ZN17CVehicleModelInfo45GetMaximumNumberOfPassengersFromNumberOfDoorsEi");
void stub_fn_111() {}
extern "C" __attribute__((weak)) void stub_fn_112() asm("_ZN18CCustomCarPlateMgr18CreatePlateTextureEPch");
void stub_fn_112() {}
extern "C" __attribute__((weak)) void stub_fn_113() asm("_ZN18CVisibilityPlugins11SetAtomicIdEP8RpAtomici");
void stub_fn_113() {}
extern "C" __attribute__((weak)) void stub_fn_114() asm("_ZN18CVisibilityPlugins13GetClumpAlphaEP7RpClump");
void stub_fn_114() {}
extern "C" __attribute__((weak)) void stub_fn_115() asm("_ZN18CVisibilityPlugins13SetAtomicFlagEP8RpAtomict");
void stub_fn_115() {}
extern "C" __attribute__((weak)) void stub_fn_116() asm("_ZN18CVisibilityPlugins13SetClumpAlphaEP7RpClumpi");
void stub_fn_116() {}
extern "C" __attribute__((weak)) void stub_fn_117() asm("_ZN18CVisibilityPlugins17GetModelInfoIndexEP8RpAtomic");
void stub_fn_117() {}
extern "C" __attribute__((weak)) void stub_fn_118() asm("_ZN18CVisibilityPlugins19SetFrameHierarchyIdEP7RwFramey");
void stub_fn_118() {}
extern "C" __attribute__((weak)) void stub_fn_119() asm("_ZN18CVisibilityPlugins23RenderVehicleHiDetailCBEP8RpAtomic");
void stub_fn_119() {}
extern "C" __attribute__((weak)) void stub_fn_120() asm("_ZN18CVisibilityPlugins23SetAtomicRenderCallbackEP8RpAtomicPFS1_S1_E");
void stub_fn_120() {}
extern "C" __attribute__((weak)) void stub_fn_121() asm("_ZN18CVisibilityPlugins28RenderVehicleHiDetailAlphaCBEP8RpAtomic");
void stub_fn_121() {}
extern "C" __attribute__((weak)) void stub_fn_122() asm("_ZN19CCustomCarPlateMgr229SetupClumpAfterVehicleUpgradeEP7RpClumpPva");
void stub_fn_122() {}
extern "C" __attribute__((weak)) void stub_fn_123() asm("_ZN19CEventVehicleDamageC1EP8CVehicleP7CEntity11eWeaponType");
void stub_fn_123() {}
extern "C" __attribute__((weak)) void stub_fn_124() asm("_ZN19CEventVehicleDamageD1Ev");
void stub_fn_124() {}
extern "C" __attribute__((weak)) void stub_fn_125() asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void stub_fn_125() {}
extern "C" __attribute__((weak)) void stub_fn_126() asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void stub_fn_126() {}
extern "C" __attribute__((weak)) void stub_fn_127() asm("_ZN21CAEVehicleAudioEntity9TerminateEv");
void stub_fn_127() {}
extern "C" __attribute__((weak)) void stub_fn_128() asm("_ZN21CAEVehicleAudioEntityC1Ev");
void stub_fn_128() {}
extern "C" __attribute__((weak)) void stub_fn_129() asm("_ZN22CAETwinLoopSoundEntityD1Ev");
void stub_fn_129() {}
alignas(16) __attribute__((weak)) char stub_data_130[0x10000] asm("_ZN22CDamageAtomicModelInfo23m_bCreateDamagedVersionE");
alignas(16) __attribute__((weak)) char stub_data_131[0x10000] asm("_ZN25CCustomBuildingDNPipeline17m_fDNBalanceParamE");
extern "C" __attribute__((weak)) void stub_fn_132() asm("_ZN28CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR18CPedDamageResponseb");
void stub_fn_132() {}
extern "C" __attribute__((weak)) void stub_fn_133() asm("_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf11eWeaponType14ePedPieceTypesb");
void stub_fn_133() {}
extern "C" __attribute__((weak)) void stub_fn_134() asm("_ZN28CPedDamageResponseCalculatorD1Ev");
void stub_fn_134() {}
extern "C" __attribute__((weak)) void stub_fn_135() asm("_ZN4CPad10StartShakeEshj");
void stub_fn_135() {}
extern "C" __attribute__((weak)) void stub_fn_136() asm("_ZN4CPad12HornJustDownEv");
void stub_fn_136() {}
extern "C" __attribute__((weak)) void stub_fn_137() asm("_ZN4CPad14CarGunJustDownEv");
void stub_fn_137() {}
static short g_carGunFired = 0;
static int g_carGunFiredCalls = 0;
extern "C" __attribute__((weak)) short stub_fn_138(void*, bool, bool)
    asm("_ZN4CPad14GetCarGunFiredEbb");
short stub_fn_138(void*, bool, bool) {
    ++g_carGunFiredCalls; return g_carGunFired;
}
static void* g_padResult = nullptr;
static int g_getPadCalls = 0;
static int g_getPadLast = -1;
extern "C" __attribute__((weak)) void* stub_fn_139(int)
    asm("_ZN4CPad6GetPadEi");
void* stub_fn_139(int pad) {
    ++g_getPadCalls; g_getPadLast = pad; return g_padResult;
}
extern "C" __attribute__((weak)) void stub_fn_140() asm("_ZN4CPad7GetHornEb");
void stub_fn_140() {}
extern "C" __attribute__((weak)) void stub_fn_141() asm("_ZN4CPed10GiveWeaponE11eWeaponTypejb");
void stub_fn_141() {}
extern "C" __attribute__((weak)) void stub_fn_142() asm("_ZN4CPed18PreRenderAfterTestEv");
void stub_fn_142() {}
extern "C" __attribute__((weak)) void stub_fn_143() asm("_ZN4CPed9GrantAmmoE11eWeaponTypej");
void stub_fn_143() {}
extern "C" __attribute__((weak)) void stub_fn_144() asm("_ZN4Fx_c11AddWheelMudEP8CVehicle7CVectorhf");
void stub_fn_144() {}
extern "C" __attribute__((weak)) void stub_fn_145() asm("_ZN4Fx_c12AddWheelDustEP8CVehicle7CVectorhf");
void stub_fn_145() {}
extern "C" __attribute__((weak)) void stub_fn_146() asm("_ZN4Fx_c12AddWheelSandEP8CVehicle7CVectorhf");
void stub_fn_146() {}
extern "C" __attribute__((weak)) void stub_fn_147() asm("_ZN4Fx_c12GetFxQualityEv");
void stub_fn_147() {}
extern "C" __attribute__((weak)) void stub_fn_148() asm("_ZN4Fx_c13AddWheelGrassEP8CVehicle7CVectorhf");
void stub_fn_148() {}
extern "C" __attribute__((weak)) void stub_fn_149() asm("_ZN4Fx_c13AddWheelSprayEP8CVehicle7CVectorhhf");
void stub_fn_149() {}
extern "C" __attribute__((weak)) void stub_fn_150() asm("_ZN4Fx_c14AddWheelGravelEP8CVehicle7CVectorhf");
void stub_fn_150() {}
extern "C" __attribute__((weak)) void stub_fn_151() asm("_ZN5CFire10ExtinguishEv");
void stub_fn_151() {}
extern "C" __attribute__((weak)) void stub_fn_152() asm("_ZN5CRope12PickUpObjectEP7CEntity");
void stub_fn_152() {}
alignas(16) __attribute__((weak)) char stub_data_153[0x10000] asm("_ZN5CRope21ReleasePickedUpObjectEv");
extern "C" __attribute__((weak)) void stub_fn_154() asm("_ZN5CRope6RemoveEv");
void stub_fn_154() {}
alignas(16) __attribute__((weak)) char stub_data_155[0x10000] asm("_ZN6CClock18ms_nGameClockHoursE");
alignas(16) __attribute__((weak)) char stub_data_156[0x10000] asm("_ZN6CClock20ms_nGameClockMinutesE");
extern "C" __attribute__((weak)) void stub_fn_157() asm("_ZN6CCrime11ReportCrimeE10eCrimeTypeP7CEntityP4CPed");
void stub_fn_157() {}
alignas(16) __attribute__((weak)) char stub_data_158[0x10000] asm("_ZN6CPools11ms_pPedPoolE");
alignas(16) __attribute__((weak)) char stub_data_159[0x10000] asm("_ZN6CPools15ms_pVehiclePoolE");
extern "C" __attribute__((weak)) void stub_fn_160() asm("_ZN6CRadar18ClearBlipForEntityE9eBlipTypei");
void stub_fn_160() {}
extern "C" __attribute__((weak)) void stub_fn_161() asm("_ZN6CRopes12RegisterRopeEyj7CVectorbhbP9CPhysicali");
void stub_fn_161() {}
alignas(16) __attribute__((weak)) char stub_data_162[0x10000] asm("_ZN6CRopes6aRopesE");
extern "C" __attribute__((weak)) void stub_fn_163() asm("_ZN6CRopes8FindRopeEy");
void stub_fn_163() {}
extern "C" __attribute__((weak)) void stub_fn_164() asm("_ZN6CStats12GetStatValueEt");
void stub_fn_164() {}
extern "C" __attribute__((weak)) void stub_fn_165() asm("_ZN6CStats12SetStatValueEtf");
void stub_fn_165() {}
extern "C" __attribute__((weak)) void stub_fn_166() asm("_ZN6CStats13IncrementStatEtf");
void stub_fn_166() {}
extern "C" __attribute__((weak)) void stub_fn_167() asm("_ZN6CStats21GetPercentageProgressEv");
void stub_fn_167() {}
alignas(16) __attribute__((weak)) char stub_data_168[0x10000] asm("_ZN6CTimer12ms_fTimeStepE");
alignas(16) __attribute__((weak)) char stub_data_169[0x10000] asm("_ZN6CTimer22m_snTimeInMillisecondsE");
alignas(16) __attribute__((weak)) char stub_data_170[0x10000] asm("_ZN6CWorld13PlayerInFocusE");
alignas(16) __attribute__((weak)) char stub_data_171[0x10000] asm("_ZN6CWorld7PlayersE");
extern "C" __attribute__((weak)) void stub_fn_172() asm("_ZN7CDarkel20RegisterKillByPlayerEPK4CPed11eWeaponTypebi");
void stub_fn_172() {}
extern "C" __attribute__((weak)) void stub_fn_173() asm("_ZN7CDarkel26RegisterCarBlownUpByPlayerEP8CVehiclei");
void stub_fn_173() {}
extern "C" __attribute__((weak)) void stub_fn_174() asm("_ZN7CEntity11GetColModelEv");
void stub_fn_174() {}
extern "C" __attribute__((weak)) void stub_fn_175() asm("_ZN7CEntity11SetIsStaticEb");
void stub_fn_175() {}
extern "C" __attribute__((weak)) void stub_fn_176() asm("_ZN7CEntity13SetModelIndexEj");
void stub_fn_176() {}
extern "C" __attribute__((weak)) void stub_fn_177() asm("_ZN7CEntity14CreateRwObjectEv");
void stub_fn_177() {}
extern "C" __attribute__((weak)) void stub_fn_178() asm("_ZN7CEntity14DeleteRwObjectEv");
void stub_fn_178() {}
extern "C" __attribute__((weak)) void stub_fn_179() asm("_ZN7CEntity17RegisterReferenceEPPS_");
void stub_fn_179() {}
extern "C" __attribute__((weak)) void stub_fn_180() asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void stub_fn_180() {}
extern "C" __attribute__((weak)) void stub_fn_181() asm("_ZN7CEntity21SetModelIndexNoCreateEj");
void stub_fn_181() {}
extern "C" __attribute__((weak)) void stub_fn_182() asm("_ZN7CEntity22ProcessLightsForEntityEv");
void stub_fn_182() {}
extern "C" __attribute__((weak)) void stub_fn_183() asm("_ZN7CEntity24DoesNotCollideWithFlyersEv");
void stub_fn_183() {}
extern "C" __attribute__((weak)) void stub_fn_184() asm("_ZN7CEntity3AddERK5CRect");
void stub_fn_184() {}
extern "C" __attribute__((weak)) void stub_fn_185() asm("_ZN7CEntity6RenderEv");
void stub_fn_185() {}
extern "C" __attribute__((weak)) void stub_fn_186() asm("_ZN7CEntity8TeleportE7CVectorh");
void stub_fn_186() {}
extern "C" __attribute__((weak)) void stub_fn_187() asm("_ZN7CMatrix10SetRotateXEf");
void stub_fn_187() {}
extern "C" __attribute__((weak)) void stub_fn_188() asm("_ZN7CMatrix14SetRotateXOnlyEf");
void stub_fn_188() {}
extern "C" __attribute__((weak)) void stub_fn_189() asm("_ZN7CMatrix14SetRotateYOnlyEf");
void stub_fn_189() {}
extern "C" __attribute__((weak)) void stub_fn_190() asm("_ZN7CMatrix14SetRotateZOnlyEf");
void stub_fn_190() {}
extern "C" __attribute__((weak)) void stub_fn_191() asm("_ZN7CMatrix6AttachEP11RwMatrixTagb");
void stub_fn_191() {}
extern "C" __attribute__((weak)) void stub_fn_192() asm("_ZN7CMatrix7RotateXEf");
void stub_fn_192() {}
extern "C" __attribute__((weak)) void stub_fn_193() asm("_ZN7CMatrix7RotateYEf");
void stub_fn_193() {}
extern "C" __attribute__((weak)) void stub_fn_194() asm("_ZN7CMatrix7RotateZEf");
void stub_fn_194() {}
extern "C" __attribute__((weak)) void stub_fn_195() asm("_ZN7CMatrixD1Ev");
void stub_fn_195() {}
extern "C" __attribute__((weak)) void stub_fn_196() asm("_ZN7CVector15NormaliseAndMagEv");
void stub_fn_196() {}
extern "C" __attribute__((weak)) void stub_fn_197() asm("_ZN7CWeapon11AddGunshellEP7CEntityRK7CVectorRK9CVector2Df");
void stub_fn_197() {}
extern "C" __attribute__((weak)) void stub_fn_198() asm("_ZN7CWeapon14FireInstantHitEP7CEntityP7CVectorS3_S1_S3_S3_bb");
void stub_fn_198() {}
extern "C" __attribute__((weak)) void stub_fn_199() asm("_ZN7CWeaponC1E11eWeaponTypei");
void stub_fn_199() {}
extern "C" __attribute__((weak)) void stub_fn_200() asm("_ZN7CWeaponD1Ev");
void stub_fn_200() {}
extern "C" __attribute__((weak)) void stub_fn_201() asm("_ZN8CAESoundD1Ev");
void stub_fn_201() {}
// Counting stub: records (VehicleCreatedBy at call time,
// AddOrSub) so SetVehicleCreatedBy sequencing is observable.
static int g_updateCarCountCalls = 0;
static int g_updateCarCountCreatedBy[4] = {};
static int g_updateCarCountAddOrSub[4] = {};
extern "C" __attribute__((weak)) void stub_fn_202(void*, unsigned char)
    asm("_ZN8CCarCtrl14UpdateCarCountEP8CVehicleh");
void stub_fn_202(void* veh, unsigned char addOrSub) {
    if (g_updateCarCountCalls < 4) {
        g_updateCarCountCreatedBy[g_updateCarCountCalls] =
            static_cast<const unsigned char*>(veh)[0x610];
        g_updateCarCountAddOrSub[g_updateCarCountCalls] = addOrSub;
    }
    ++g_updateCarCountCalls;
}
alignas(16) __attribute__((weak)) char stub_data_203[0x10000] asm("_ZN8CCarCtrl18NumLawEnforcerCarsE");
alignas(16) __attribute__((weak)) char stub_data_204[0x10000] asm("_ZN8CCarCtrl19NumAmbulancesOnDutyE");
alignas(16) __attribute__((weak)) char stub_data_205[0x10000] asm("_ZN8CCarCtrl19NumFireTrucksOnDutyE");
extern "C" __attribute__((weak)) void stub_fn_206() asm("_ZN8CClothes13RebuildPlayerEP10CPlayerPedb");
void stub_fn_206() {}
extern "C" __attribute__((weak)) void stub_fn_207() asm("_ZN8CGarages14TriggerMessageEPcsts");
void stub_fn_207() {}
alignas(16) __attribute__((weak)) char stub_data_208[0x10000] asm("_ZN8CMirrors12TypeOfMirrorE");
alignas(16) __attribute__((weak)) char stub_data_209[0x10000] asm("_ZN8CWeather4RainE");
alignas(16) __attribute__((weak)) char stub_data_210[0x10000] asm("_ZN8CWeather8WetRoadsE");
alignas(16) __attribute__((weak)) char stub_data_211[0x10000] asm("_ZN8CWeather9FoggynessE");
extern "C" __attribute__((weak)) void stub_fn_212() asm("_ZN9CColModel12AllocateDataEv");
void stub_fn_212() {}
extern "C" __attribute__((weak)) void stub_fn_213() asm("_ZN9CColModel22RemoveCollisionVolumesEv");
void stub_fn_213() {}
extern "C" __attribute__((weak)) void stub_fn_214() asm("_ZN9CColModelC1Ev");
void stub_fn_214() {}
extern "C" __attribute__((weak)) void stub_fn_215() asm("_ZN9CColModelD1Ev");
void stub_fn_215() {}
extern "C" __attribute__((weak)) void stub_fn_216() asm("_ZN9CColModelaSERKS_");
void stub_fn_216() {}
extern "C" __attribute__((weak)) void stub_fn_217() asm("_ZN9CPhysical12ProcessShiftEv");
void stub_fn_217() {}
extern "C" __attribute__((weak)) void stub_fn_218() asm("_ZN9CPhysical13TestCollisionEb");
void stub_fn_218() {}
extern "C" __attribute__((weak)) void stub_fn_219() asm("_ZN9CPhysical14ApplyMoveForceE7CVector");
void stub_fn_219() {}
extern "C" __attribute__((weak)) void stub_fn_220() asm("_ZN9CPhysical14ApplyTurnForceE7CVectorS0_");
void stub_fn_220() {}
extern "C" __attribute__((weak)) void stub_fn_221() asm("_ZN9CPhysical14ProcessControlEv");
void stub_fn_221() {}
extern "C" __attribute__((weak)) void stub_fn_222() asm("_ZN9CPhysical16ProcessCollisionEv");
void stub_fn_222() {}
extern "C" __attribute__((weak)) void stub_fn_223() asm("_ZN9CPhysical20CanPhysicalBeDamagedE11eWeaponTypePh");
void stub_fn_223() {}
extern "C" __attribute__((weak)) void stub_fn_224() asm("_ZN9CPhysical22ProcessEntityCollisionEP7CEntityP9CColPoint");
void stub_fn_224() {}
extern "C" __attribute__((weak)) void stub_fn_225() asm("_ZN9CPhysical3AddEv");
void stub_fn_225() {}
extern "C" __attribute__((weak)) void stub_fn_226() asm("_ZN9CPhysical6RemoveEv");
void stub_fn_226() {}
extern "C" __attribute__((weak)) void stub_fn_227() asm("_ZN9CPhysicalC2Ev");
void stub_fn_227() {}
extern "C" __attribute__((weak)) void stub_fn_228() asm("_ZN9CPhysicalD2Ev");
void stub_fn_228() {}
alignas(16) __attribute__((weak)) char stub_data_229[0x10000] asm("_ZN9CPopCycle24m_bCurrentZoneIsGangAreaE");
extern "C" __attribute__((weak)) void stub_fn_230() asm("_ZNK11CQuaternion3GetEP11RwMatrixTag");
void stub_fn_230() {}
extern "C" __attribute__((weak)) void stub_fn_231() asm("_ZNK12CEventDamage10AffectsPedEP4CPed");
void stub_fn_231() {}
extern "C" __attribute__((weak)) void stub_fn_232() asm("_ZNK14CDamageManager15GetEngineStatusEv");
void stub_fn_232() {}
extern "C" __attribute__((weak)) void stub_fn_233() asm("_ZNK17CVehicleModelInfo18CLinkedUpgradeList16FindOtherUpgradeEs");
void stub_fn_233() {}
extern "C" __attribute__((weak)) void stub_fn_234() asm("_ZNK4CPed8IsPlayerEv");
void stub_fn_234() {}
extern "C" __attribute__((weak)) void stub_fn_235() asm("_ZNK7CMatrix8UpdateRWEv");
void stub_fn_235() {}
extern "C" __attribute__((weak)) void stub_fn_236() asm("_ZNK9CPhysical12GetBoundRectEv");
void stub_fn_236() {}
extern "C" __attribute__((weak)) void stub_fn_237() asm("_ZNK9CPhysical18GetLightingFromColEb");
void stub_fn_237() {}
alignas(16) __attribute__((weak)) char stub_data_238[0x10000] asm("_ZTI9CPhysical");
alignas(16) __attribute__((weak)) char stub_data_239[0x10000] asm("_ZTVN10__cxxabiv120__si_class_type_infoE");
extern "C" __attribute__((weak)) CVector stub_fn_240(const CMatrix&,
                                                      const CVector&)
    asm("_ZmlRK7CMatrixRK7CVector");
CVector stub_fn_240(const CMatrix& m, const CVector& v) {
    return CVector(m.xx * v.x + m.xy * v.y + m.xz * v.z + m.tx,
                   m.yx * v.x + m.yy * v.y + m.yz * v.z + m.ty,
                   m.zx * v.x + m.zy * v.y + m.zz * v.z + m.tz);
}
alignas(16) __attribute__((weak)) char stub_data_241[0x10000] asm("carLodLerp");
alignas(16) __attribute__((weak)) char stub_data_242[0x10000] asm("fBurstBikeSpeedMax");
alignas(16) __attribute__((weak)) char stub_data_243[0x10000] asm("fBurstBikeTyreMod");
alignas(16) __attribute__((weak)) char stub_data_244[0x10000] asm("fBurstSpeedMax");
alignas(16) __attribute__((weak)) char stub_data_245[0x10000] asm("fBurstTyreMod");
alignas(16) __attribute__((weak)) char stub_data_246[0x10000] asm("fTweakBikeWheelTurnForce");
alignas(16) __attribute__((weak)) char stub_data_247[0x10000] asm("g_fx");
alignas(16) __attribute__((weak)) char stub_data_248[0x10000] asm("g_fxMan");
alignas(16) __attribute__((weak)) char stub_data_249[0x10000] asm("g_ikChainMan");
alignas(16) __attribute__((weak)) char stub_data_250[0x10000] asm("g_surfaceInfos");
alignas(16) __attribute__((weak)) char stub_data_251[0x10000] asm("mod_HandlingManager");

alignas(16) __attribute__((weak)) char stub_extra_0[0x100] asm("_ZN8CWeather8SunGlareE");
alignas(16) __attribute__((weak)) char stub_extra_1[0x100] asm("_ZN6CTimer14m_FrameCounterE");

// --- batch4 drive-by / fixed-gun recording stubs ---
static void* g_playerInfoResult = nullptr;
extern "C" __attribute__((weak)) void* stub_b4_info(void*)
    asm("_ZN10CPlayerPed29GetPlayerInfoForThisPlayerPedEv");
void* stub_b4_info(void*) { return g_playerInfoResult; }
static void* g_padFromPlayerResult = nullptr;
extern "C" __attribute__((weak)) void* stub_b4_pad(void*)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
void* stub_b4_pad(void*) { return g_padFromPlayerResult; }
alignas(16) static char g_weaponInfoBuf[0x40] = {};
extern "C" __attribute__((weak)) void* stub_b4_winfo(int, signed char)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
void* stub_b4_winfo(int, signed char) { return g_weaponInfoBuf; }
static int g_lookLeft = 0, g_lookRight = 0;
extern "C" __attribute__((weak)) bool stub_b4_ll(void*, bool)
    asm("_ZN4CPad11GetLookLeftEb");
bool stub_b4_ll(void*, bool) { return g_lookLeft != 0; }
extern "C" __attribute__((weak)) bool stub_b4_lr(void*, bool)
    asm("_ZN4CPad12GetLookRightEb");
bool stub_b4_lr(void*, bool) { return g_lookRight != 0; }
static int g_weaponUpdateCalls = 0;
extern "C" __attribute__((weak)) void stub_b4_wupd(void*, void*)
    asm("_ZN7CWeapon6UpdateEP4CPed");
void stub_b4_wupd(void*, void*) { ++g_weaponUpdateCalls; }
static int g_fireFromCarCalls = 0;
static bool g_fireLeft = false, g_fireRight = false;
extern "C" __attribute__((weak)) void stub_b4_ffc(void*, void*, bool, bool)
    asm("_ZN7CWeapon11FireFromCarEP8CVehiclebb");
void stub_b4_ffc(void*, void*, bool l, bool r) {
    ++g_fireFromCarCalls; g_fireLeft = l; g_fireRight = r;
}
static int g_gunFlashCalls = 0, g_gunFlashFrames = -1;
extern "C" __attribute__((weak)) void stub_b4_flash(void*, int, bool)
    asm("_ZN4CPed10DoGunFlashEib");
void stub_b4_flash(void*, int frames, bool) {
    ++g_gunFlashCalls; g_gunFlashFrames = frames;
}
static int g_tankCalls = 0;
static float g_tankStart[2][3] = {}, g_tankEnd[2][3] = {};
extern "C" __attribute__((weak)) void stub_b4_tank(void*, void*, float*,
                                                   float*)
    asm("_ZN7CWeapon16DoTankDoomAimingEP7CEntityS1_P7CVectorS3_");
void stub_b4_tank(void*, void*, float* s, float* e) {
    if (g_tankCalls < 2) {
        for (int i = 0; i < 3; ++i) {
            g_tankStart[g_tankCalls][i] = s[i];
            g_tankEnd[g_tankCalls][i] = e[i];
        }
    }
    ++g_tankCalls;
}
static int g_fireOneCalls = 0, g_fireOneType = -1;
extern "C" __attribute__((weak)) void stub_b4_fireone(float*, float*, int)
    asm("_Z22FireOneInstantHitRoundP7CVectorS0_i");
void stub_b4_fireone(float*, float*, int type) {
    ++g_fireOneCalls; g_fireOneType = type;
}

extern "C" __attribute__((weak)) void stub_b4_savec(void*, void*)
    asm("_ZN21CVehicleSaveStructure9ConstructEP8CVehicle");
void stub_b4_savec(void*, void*) {}
extern "C" __attribute__((weak)) void stub_b4_savee(void*, void*)
    asm("_ZN21CVehicleSaveStructure7ExtractEP8CVehicle");
void stub_b4_savee(void*, void*) {}
extern "C" __attribute__((weak)) void stub_b4_shadow()
    asm("_ZN8CShadows19StoreCarLightShadowEP8CVehicleiP9RwTextureP7CVectorffffhhhf");
void stub_b4_shadow() {}
alignas(16) __attribute__((weak)) char stub_b4_tex[0x100]
    asm("gpShadowHeadLightsTex");
extern unsigned int g_timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern char g_theCamera[] asm("TheCamera");
extern char g_audioEngine[] asm("AudioEngine");


int main() {
    alignas(16) static char buf[sizeof(CVehicle)];
    std::memset(buf, 0, sizeof(buf));
    CVehicle* v = ::new (static_cast<void*>(buf)) CVehicle(1);
    CHECK(v->m_nHealth == 1000.0f);
    CHECK(v->m_nCurrentGear == 1);
    CHECK(v->m_nMaxPassengers == 8);
    CHECK(v->pDriver == nullptr);
    CHECK(v->m_nVehicleFlags.bEngineOn);
    CHECK(v->m_nVehicleFlags.bIsHandbrakeOn);
    CHECK(v->m_nVehicleFlags.bCanBeDamaged);
    CHECK(!v->m_nVehicleFlags.bVehicleCanBeTargetted);
    CHECK(v->AutoPilot.CruiseSpeed == 10);
    CHECK(v->AutoPilot.RecordingNumber == -1);
    CHECK(v->m_upgrades[0] == -1 && v->m_upgrades[14] == -1);
    CHECK(v->m_wheelScale == 1.0f);
    // trivial virtuals (TERAMATI disasm ab39a4ce:
    // IsDoorClosed 0x68F1DC mov w0,wzr -> false;
    // GetNumContactWheels 0x68F25C orr w0,wzr,#4 -> 4)
    CHECK(!v->IsDoorClosed(FRONT_LEFT_DOOR));
    CHECK(!v->IsDoorMissing(FRONT_LEFT_DOOR));
    CHECK(v->GetDooorAngleOpenRatio(FRONT_LEFT_DOOR) == 0.0f);
    CHECK(!v->IsOpenTopCar());
    CHECK(v->GetNumContactWheels() == 4);
    // lighting
    v->StoredCollPolys[0].lighting = 0xAB;
    v->StoredCollPolys[1].lighting = 0xCD;
    v->UpdateLightingFromStoredPolys();
    CHECK(v->m_storedCollisionLighting[0] == 0xAB);
    CHECK(v->m_storedCollisionLighting[2] == 0xCD);
    v->SetCollisionLighting(0x11);
    CHECK(v->m_storedCollisionLighting[3] == 0x11);
    // remap pointer quirk
    const char* name = "remap1";
    v->SetRemapTexDictionary(name);
    CHECK(v->m_newRemapTxdName == name);
    CHECK(v->m_remapTxdName == nullptr);
    v->m_remapTxdName = name;
    v->m_newRemapTxdName = nullptr;
    v->SetRemapTexDictionary(name);
    CHECK(v->m_newRemapTxdName == nullptr);
    // flags
    v->SetGettingInFlags(3);
    CHECK(v->m_nGettingInFlags == 3);
    v->ClearGettingInFlags(1);
    CHECK(v->m_nGettingInFlags == 2);
    v->SetHasslePosId(2, true);
    CHECK(v->m_hassleStatus & 4);
    v->SetHasslePosId(2, false);
    CHECK(!(v->m_hassleStatus & 4));
    // queries
    v->m_nModelIndex = 596;
    CHECK(v->UsesSiren());
    CHECK(v->IsLawEnforcementVehicle());
    v->m_nModelIndex = 400;
    CHECK(!v->UsesSiren());
    CHECK(v->CanDoorsBeDamaged());
    v->m_eDoorLockState = static_cast<eCarLockState>(2);
    CHECK(!v->CanDoorsBeDamaged());
    v->m_eDoorLockState = static_cast<eCarLockState>(1);
    // wheel rotation (TERAMATI disasm ab39a4ce 0x6A6994:
    // fmadd x/y terms then fnmadd negates the WHOLE dot
    // product, incl. z; not z-only subtraction):
    // -(0*0 + 1*1 + 1*1) / 0.5 = -4
    CVector fwd(0, 1, 1), right(0, 1, 1);
    float rot = v->ProcessWheelRotation(WS_ROLLING, fwd, right,
                                        0.5f);
    CHECK(rot == -4.0f);
    CHECK(v->ProcessWheelRotation(WS_SPINNING, fwd, right, 1) ==
          -1.1f);
    CHECK(v->ProcessWheelRotation(WS_LOCKED, fwd, right, 1) ==
          0.0f);
    // height ceiling
    CHECK(v->HeightAboveCeiling(700.0f, FLIGHTMODEL_PLANE) ==
          -1.0f);
    CHECK(v->HeightAboveCeiling(900.0f, FLIGHTMODEL_PLANE) ==
          100.0f);
    // plane guns
    v->m_nModelIndex = 425;
    CHECK(v->GetPlaneNumGuns() == 1);
    CHECK(v->GetPlaneGunsAutoAimAngle() == 25.0f);
    v->m_nModelIndex = 476;
    CHECK(v->GetPlaneNumGuns() == 6);
    // passenger list
    CHECK(v->PickRandomPassenger() == nullptr);
    v->m_nNumPassengers = 3;
    v->UpdatePassengerList();
    CHECK(v->m_nNumPassengers == 0);
    CHECK(v->CanBeDeleted());
    // delayed explosion gate
    v->DelayedExplosion = 0;
    v->ProcessDelayedExplosion();
    CHECK(v->DelayedExplosion == 0);
    // alarm
    v->CarAlarmState = 0;
    v->ProcessCarAlarm();
    CHECK(v->CarAlarmState == 0);
    // SetVehicleCreatedBy (0x6B5DD4, TERAMATI disasm tbz w2,#0):
    // bool true stores directly, no UpdateCarCount; bool false
    // + different value subtracts old then adds new; bool false
    // + same value is a no-op.
    v->VehicleCreatedBy = 1;
    g_updateCarCountCalls = 0;
    v->SetVehicleCreatedBy(2, true);
    CHECK(v->VehicleCreatedBy == 2);
    CHECK(g_updateCarCountCalls == 0);
    v->SetVehicleCreatedBy(2, false);
    CHECK(v->VehicleCreatedBy == 2);
    CHECK(g_updateCarCountCalls == 0);
    v->SetVehicleCreatedBy(1, false);
    CHECK(v->VehicleCreatedBy == 1);
    CHECK(g_updateCarCountCalls == 2);
    CHECK(g_updateCarCountCreatedBy[0] == 2 &&
          g_updateCarCountAddOrSub[0] == 1);
    CHECK(g_updateCarCountCreatedBy[1] == 1 &&
          g_updateCarCountAddOrSub[1] == 0);

    // batch4 stub fix (disasm ab39a4ce 0x70801C/0x708394/
    // 0x708448): FireFixed gate is TimeOfLastShotFired+150,
    // not m_LastTimeGunFired+100.
    {
        alignas(16) static char matBuf[0x60];
        std::memset(matBuf, 0, sizeof(matBuf));
        CMatrix* mat = reinterpret_cast<CMatrix*>(matBuf);
        mat->xx = mat->yy = mat->zz = 1.0f;
        v->m_pMat = mat;
        v->pDriver = nullptr;
        v->TimeOfLastShotFired = 1000;
        v->AmmoInClip = 1;
        g_timerMs = 1150;
        g_tankCalls = g_fireOneCalls = g_reportWeaponCalls = 0;
        v->FireFixedMachineGuns();
        CHECK(g_tankCalls == 0 && v->AmmoInClip == 1);
        // Full fire: identity matrix, up=(0,1) -> dir (0,60);
        // starts (+-2,2.5,1), ends base (2,62.5,1)/(-2,62.5,1);
        // second z spread scales by first endBaseX=2 (quirk),
        // not 0.02. Ammo 1 -> reload 20, timer +1400.
        float spreadExp[6];
        std::srand(42);
        for (float& s : spreadExp)
            s = static_cast<float>((std::rand() & 0xFF) - 0x80);
        std::srand(42);
        g_timerMs = 1151;
        g_findPlayerVehicleCalls = 0;
        v->FireFixedMachineGuns();
        CHECK(g_tankCalls == 2 && g_fireOneCalls == 2);
        CHECK(g_fireOneType == 0xF);
        CHECK(g_tankStart[0][0] == 2.0f &&
              g_tankStart[0][1] == 2.5f &&
              g_tankStart[1][0] == -2.0f);
        CHECK(std::fabs(g_tankEnd[0][0] -
                        (2.0f + spreadExp[0] * 0.015f)) < 1e-4f);
        CHECK(std::fabs(g_tankEnd[0][2] -
                        (1.0f + spreadExp[2] * 0.02f)) < 1e-4f);
        CHECK(std::fabs(g_tankEnd[1][2] -
                        (1.0f + spreadExp[5] * 2.0f)) < 1e-4f);
        CHECK(g_reportWeaponCalls == 1 &&
              g_reportSelf == static_cast<void*>(g_audioEngine) &&
              g_reportEvent == 0x95 && g_reportType == 0x1F);
        CHECK(g_findPlayerVehicleCalls == 1);
        CHECK(v->AmmoInClip == 20);
        CHECK(v->TimeOfLastShotFired == 1151u + 1400u);
        // DoFixed: DirectionWasLooking (cam+0x198) must be 3;
        // no gun -> AmmoInClip reloads to 20 after +1400.
        std::memset(g_theCamera, 0, 0x400);
        g_padResult = matBuf; // any non-null pad
        g_carGunFired = 0;
        v->AmmoInClip = 3;
        v->TimeOfLastShotFired = 0;
        g_timerMs = 2000;
        v->DoFixedMachineGuns();
        CHECK(v->AmmoInClip == 3); // direction != 3: early out
        *reinterpret_cast<int*>(g_theCamera + 0x198) = 3;
        g_getPadCalls = 0;
        v->DoFixedMachineGuns();
        CHECK(g_getPadCalls == 1 && g_getPadLast == 0);
        CHECK(v->AmmoInClip == 20);
        // Gun fired + not switched off -> FireFixed tail.
        g_carGunFired = 1;
        v->m_nVehicleFlags.bGunSwitchedOff = 0;
        v->TimeOfLastShotFired = 0;
        v->AmmoInClip = 5;
        g_tankCalls = 0;
        v->DoFixedMachineGuns();
        CHECK(g_tankCalls == 2 && v->AmmoInClip == 4);
        // Switched off -> no fire, reload path instead.
        v->m_nVehicleFlags.bGunSwitchedOff = 1;
        v->TimeOfLastShotFired = 0;
        v->AmmoInClip = 5;
        g_tankCalls = 0;
        v->DoFixedMachineGuns();
        CHECK(g_tankCalls == 0 && v->AmmoInClip == 20);
        v->m_nVehicleFlags.bGunSwitchedOff = 0;
    }
    // DoDriveByShootings: fabricated driver/info/pad/weapon.
    {
        alignas(16) static char driverBuf[0x1000];
        alignas(16) static char infoBuf[0x200];
        alignas(16) static char assocBuf[0x60];
        std::memset(driverBuf, 0, sizeof(driverBuf));
        std::memset(infoBuf, 0, sizeof(infoBuf));
        std::memset(assocBuf, 0, sizeof(assocBuf));
        std::memset(g_weaponInfoBuf, 0, sizeof(g_weaponInfoBuf));
        infoBuf[0x18F] = 1;
        g_playerInfoResult = infoBuf;
        g_padFromPlayerResult = infoBuf; // any non-null pad
        *reinterpret_cast<int*>(g_weaponInfoBuf + 0x14) = 4;
        *reinterpret_cast<short*>(g_weaponInfoBuf + 0x20) = 5;
        char* weapon = driverBuf + 0x730; // slot 0
        *reinterpret_cast<int*>(weapon) = 22;
        *reinterpret_cast<int*>(weapon + 0xC) = 10;
        *reinterpret_cast<int*>(weapon + 0x10) = 0;
        v->pDriver = reinterpret_cast<CPed*>(driverBuf);
        v->m_vehicleType = 0;
        std::memset(g_theCamera, 0, 0x400);
        *reinterpret_cast<short*>(g_theCamera + 0x186) = 0x31;
        g_assocResult = assocBuf;
        *reinterpret_cast<float*>(assocBuf + 0x30) = 1.0f;
        *reinterpret_cast<float*>(assocBuf + 0x34) = 0.0f;
        // Look left + firing + blended assoc -> FireFromCar,
        // weapon timer = now+70, DoGunFlash(250).
        g_lookLeft = 1; g_lookRight = 0; g_carGunFired = 1;
        g_timerMs = 5000;
        g_fireFromCarCalls = g_gunFlashCalls = 0;
        g_weaponUpdateCalls = 0;
        v->DoDriveByShootings();
        CHECK(g_weaponUpdateCalls == 1);
        CHECK(g_fireFromCarCalls == 1 && g_fireLeft &&
              !g_fireRight);
        CHECK(*reinterpret_cast<int*>(weapon + 0x10) == 5070);
        CHECK(g_gunFlashCalls == 1 && g_gunFlashFrames == 250);
        // No look/fire -> ammo capped at m_nAmmo=5, assoc
        // blend delta set to -8 for left/right anims
        // (0x4A/0x4B without ride data or van flag).
        g_lookLeft = 0; g_carGunFired = 0;
        *reinterpret_cast<float*>(assocBuf + 0x34) = 0.0f;
        g_assocCalls = 0;
        v->DoDriveByShootings();
        CHECK(*reinterpret_cast<int*>(weapon + 0xC) == 5);
        CHECK(g_assocCalls >= 2 && g_assocAnims[0] == 0x4A &&
              g_assocAnims[1] == 0x4B);
        CHECK(*reinterpret_cast<float*>(assocBuf + 0x34) ==
              -8.0f);
        // Weapon slot != 4 -> early out, no Update.
        *reinterpret_cast<int*>(g_weaponInfoBuf + 0x14) = 3;
        g_weaponUpdateCalls = 0;
        v->DoDriveByShootings();
        CHECK(g_weaponUpdateCalls == 0);
        v->pDriver = nullptr;
    }
    v->~CVehicle();
    if (failures == 0)
        std::printf("test_vehicle: all checks passed\n");
    return failures ? 1 : 0;
}
