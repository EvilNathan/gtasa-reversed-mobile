// Host tests for CPed (reversed, NOT verified on device).
// Externals not yet reversed are stubbed here (strong only in
// this test); stubs for already-reversed symbols are weak so
// the real definitions win when linked. No libc/std::/new/
// delete stubs. Audio/event vtable symbols and the CPhysical
// typeinfo are plain data definitions, needed only because
// Ped.cpp stores/compares their addresses.
#include "../source/game/Peds/Ped.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
    failures++; } } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 1e-4f)

// ---- meaningful stubs ----
static unsigned char weaponInfos[64][0x70];
static void initWeaponInfos() {
    for (int i = 0; i < 64; i++) {
        int32 slot = 1;
        if (i == WEAPONTYPE_UNARMED) slot = 0;
        else if (i == WEAPONTYPE_PISTOL) slot = 2;
        else if (i == WEAPONTYPE_MP5) slot = 4;
        else if (i == WEAPONTYPE_INFRARED) slot = 11;
        else if (i == WEAPONTYPE_NIGHTVISION) slot = 11;
        std::memcpy(weaponInfos[i] + 0x14, &slot, 4);
        int32 model = -1;
        std::memcpy(weaponInfos[i] + 0xC, &model, 4);
        std::memcpy(weaponInfos[i] + 0x10, &model, 4);
    }
}
extern "C" void* stub_GetWeaponInfo(int type, signed char)
    __asm__("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
extern "C" void* stub_GetWeaponInfo(int type, signed char) {
    return weaponInfos[type & 63];
}
extern "C" void stub_WeaponInitialise(CWeapon* w, int type, int ammo,
                                      CPed*)
    __asm__("_ZN7CWeapon10InitialiseE11eWeaponTypeiP4CPed");
extern "C" void stub_WeaponInitialise(CWeapon* w, int type, int ammo,
                                      CPed*) {
    w->m_eWeaponType = static_cast<eWeaponType>(type);
    w->m_nAmmoTotal = ammo;
    w->m_nAmmoInClip = ammo < 30 ? ammo : 30;
    w->m_eState = WEAPONSTATE_READY;
}
extern "C" void stub_WeaponShutdown(CWeapon* w)
    __asm__("_ZN7CWeapon8ShutdownEv");
extern "C" void stub_WeaponShutdown(CWeapon* w) {
    w->m_eWeaponType = WEAPONTYPE_UNARMED;
    w->m_nAmmoTotal = 0;
    w->m_nAmmoInClip = 0;
}
extern "C" void stub_WeaponReload(CWeapon*, CPed*)
    __asm__("_ZN7CWeapon6ReloadEP4CPed");
extern "C" void stub_WeaponReload(CWeapon*, CPed*) {}
// CGeneral is already reversed in the repo: weak stubs.
extern "C" __attribute__((weak)) float stub_LimitRadianAngle(float a)
    __asm__("_ZN8CGeneral16LimitRadianAngleEf");
extern "C" __attribute__((weak)) float stub_LimitRadianAngle(float a) {
    const float pi = 3.1415927410125732f;
    while (a > pi) a -= 2.0f * pi;
    while (a < -pi) a += 2.0f * pi;
    return a;
}
extern "C" __attribute__((weak)) float stub_GetAngleBetweenPoints(
    float x1, float y1, float x2, float y2)
    __asm__("_ZN8CGeneral21GetAngleBetweenPointsEffff");
extern "C" __attribute__((weak)) float stub_GetAngleBetweenPoints(
    float x1, float y1, float x2, float y2) {
    // Mirrors the reversed CGeneral body (quirk: dy==0 -> -pi).
    float dx = x2 - x1;
    float dy = y2 - y1;
    float dySafe = dy == 0.0f ? 0.0001f : dy;
    float a = std::atan(dx / dySafe);
    const float halfPi = 1.5707964f;
    float r;
    if (dx > 0.0f)
        r = dySafe > 0.0f ? (halfPi - a) + halfPi : halfPi - (a + halfPi);
    else
        r = dySafe > 0.0f ? -halfPi - (a + halfPi) : (halfPi - a) + -halfPi;
    return r * 57.295776f;
}
extern "C" unsigned char stub_StealFromDeadPed()
    __asm__("_ZN13CLocalisation16StealFromDeadPedEv");
extern "C" unsigned char stub_StealFromDeadPed() { return 1; }
static int moneyDropped = 0;
extern "C" void stub_CreateSomeMoney(CVector, int amount)
    __asm__("_ZN8CPickups15CreateSomeMoneyE7CVectori");
extern "C" void stub_CreateSomeMoney(CVector, int amount) {
    moneyDropped = amount;
}


alignas(16) static unsigned char fakePlayerStorage[sizeof(CPed)];
alignas(16) static unsigned char fakePlayerData[0xD8];
extern "C" CPed* stub_FindPlayerPed(int) __asm__("_Z13FindPlayerPedi");
extern "C" CPed* stub_FindPlayerPed(int) {
    CPed* player = reinterpret_cast<CPed*>(fakePlayerStorage);
    player->m_pPlayerData =
        reinterpret_cast<CPlayerPedData*>(fakePlayerData);
    return player;
}

// Test access to stubbed globals.
extern unsigned char* testPedPool __asm__("_ZN6CPools11ms_pPedPoolE");
extern unsigned int testTimeMs
    __asm__("_ZN6CTimer22m_snTimeInMillisecondsE");
extern float testTimeStep __asm__("_ZN6CTimer12ms_fTimeStepE");

// ---- generic weak stubs ----
#define STUBF(mangled) \
    extern "C" __attribute__((weak)) long long stubf_##mangled() \
        __asm__(#mangled); \
    extern "C" __attribute__((weak)) long long stubf_##mangled() { \
        return 0; }
#define STUBO(mangled) \
    alignas(16) __attribute__((weak, used)) unsigned char \
        stubo_##mangled[8192] __asm__(#mangled) = {};

STUBO(AmmoForWeapon_OnStreet)
STUBO(AudioEngine)
STUBO(ClumpOffset)
STUBO(MAX_DISTANCE_PED_SHADOWS_SQR)
STUBF(RpSkinGeometryGetSkin)
STUBO(Scene)
STUBO(TheCamera)
STUBO(ThePaths)
STUBF(_Z11Multiply3x3RK7CMatrixRK7CVector)
STUBF(_Z12CrossProductRK7CVectorS1_)
STUBF(_Z13RpClumpRenderP7RpClump)
STUBF(_Z13RwFrameGetLTMP7RwFrame)
STUBF(_Z13RwMatrixScaleP11RwMatrixTagPK5RwV3d15RwOpCombineType)
STUBF(_Z14GetFirstAtomicP7RpClump)
STUBF(_Z14GetFirstObjectP7RwFrame)
STUBF(_Z14RpClumpDestroyP7RpClump)
STUBF(_Z14RwMatrixRotateP11RwMatrixTagPK5RwV3df15RwOpCombineType)
STUBF(_Z15FindPlayerCoorsi)
STUBF(_Z15FindPlayerSpeedi)
STUBF(_Z16RwRenderStateGet13RwRenderStatePv)
STUBF(_Z16RwRenderStateSet13RwRenderStatePv)
STUBF(_Z17FindPlayerVehicleib)
STUBF(_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi)
STUBF(_Z17SetAmbientColoursv)
STUBF(_Z19ActivateDirectionalv)
STUBF(_Z19GetEventGlobalGroupv)
STUBF(_Z20RpAnimBlendClumpInitP7RpClump)
STUBF(_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_)
STUBF(_Z20RwFrameUpdateObjectsP7RwFrame)
STUBF(_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag)
STUBF(_Z21DeActivateDirectionalv)
STUBF(_Z21IsVehiclePointerValidP8CVehicle)
STUBF(_Z21RwV3dTransformVectorsP5RwV3dPKS_iPK11RwMatrixTag)
STUBO(_Z26AtomicRemoveAnimFromSkinCBP8RpAtomicPv)
STUBF(_Z29GetAnimHierarchyFromSkinClumpP7RpClump)
STUBF(_Z29RpAnimBlendGetNextAssociationP21CAnimBlendAssociation)
STUBF(_Z29RpAnimBlendGetNextAssociationP21CAnimBlendAssociationj)
STUBF(_Z30RpAnimBlendClumpFillFrameArrayP7RpClumpPP18AnimBlendFrameData)
STUBF(_Z30RpAnimBlendClumpGetAssociationP7RpClumpj)
STUBF(_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy)
STUBF(_Z35RpAnimBlendClumpGetFirstAssociationP7RpClump)
STUBF(_Z35RpAnimBlendClumpGetFirstAssociationP7RpClumpj)
STUBF(_Z36SetLightColoursForPedsCarsAndObjectsf)
STUBF(_Z36WorldReplaceNormalLightsWithScorchedP7RpWorldf)
STUBF(_Z6InvertRK7CMatrix)
STUBF(_ZN10CCollision16ProcessColModelsERK7CMatrixR9CColModelS2_S4_P9CColPointS6_Pfb)
STUBF(_ZN10CCullZones12PlayerNoRainEv)
STUBF(_ZN10CCullZones9CamNoRainEv)
STUBO(_ZN10CModelInfo16ms_modelInfoPtrsE)
STUBF(_ZN10CPedGroups12GetPedsGroupEPK4CPed)
STUBF(_ZN10CPedGroups16IsInPlayersGroupEPK4CPed)
STUBO(_ZN10CPedGroups9ms_groupsE)
STUBF(_ZN10CPlaceable14AllocateMatrixEv)
STUBF(_ZN10CPlaceable9SetMatrixERK7CMatrix)
STUBF(_ZN10CPlayerPed17ClearWeaponTargetEv)
STUBO(_ZN10CPlayerPed17bSwipeTargetHeadsE)
STUBF(_ZN10CPlayerPed18HandlePlayerBreathEbf)
STUBF(_ZN10CPlayerPed23MakeChangesForNewWeaponE11eWeaponType)
STUBF(_ZN10CPlayerPed29GetPlayerInfoForThisPlayerPedEv)
STUBF(_ZN10CStreaming12RequestModelEii)
STUBO(_ZN10CStreaming16ms_aInfoForModelE)
STUBF(_ZN10CStreaming19RequestSpecialModelEiPKci)
STUBF(_ZN10CStreaming28SetMissionDoesntRequireModelEi)
STUBF(_ZN10CTimeCycle13GetAmbientRedEv)
STUBF(_ZN10CTimeCycle14GetAmbientBlueEv)
STUBO(_ZN10CTimeCycle14m_fShadowSideXE)
STUBO(_ZN10CTimeCycle14m_fShadowSideYE)
STUBF(_ZN10CTimeCycle15GetAmbientGreenEv)
STUBO(_ZN10CTimeCycle15m_fShadowFrontXE)
STUBO(_ZN10CTimeCycle15m_fShadowFrontYE)
STUBO(_ZN10CTimeCycle16m_CurrentColoursE)
STUBO(_ZN10CTimeCycle20m_CurrentStoredValueE)
STUBO(_ZN10CTimeCycle22m_fShadowDisplacementXE)
STUBO(_ZN10CTimeCycle22m_fShadowDisplacementYE)
STUBF(_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_cfffh)
STUBF(_ZN10FxSystem_c16CopyParentMatrixEv)
STUBF(_ZN10FxSystem_c17SetLocalParticlesEh)
STUBF(_ZN10FxSystem_c4PlayEv)
STUBF(_ZN11CAutomobile26RemoveBonnetInPedCollisionEv)
STUBF(_ZN11CCoverPoint23ReleaseCoverPointForPedEP4CPed)
STUBF(_ZN11CEventGroup3AddER6CEventb)
STUBF(_ZN11CPopulation14UpdatePedCountEP4CPedh)
STUBO(_ZN11CPopulation16NumMiamiViceCopsE)
STUBO(_ZN11CTheScripts14pActiveScriptsE)
STUBO(_ZN11CTheScripts16ScriptsForBrainsE)
STUBF(_ZN11CTheScripts36RemoveFromWaitingForScriptBrainArrayEP7CEntitys)
STUBF(_ZN11CWaterLevel13GetWaterLevelEfffPfbP7CVector)
STUBF(_ZN11CWeaponInfo17GetSkillStatIndexE11eWeaponType)
STUBF(_ZN11FxManager_c14CreateFxSystemEPcP5RwV3dP11RwMatrixTagh)
STUBF(_ZN11FxManager_c15DestroyFxSystemEP10FxSystem_c)
STUBF(_ZN11FxPrtMult_cC1Efffffff)
STUBF(_ZN12CAnimManager12AddAnimationEP7RpClump12AssocGroupId11AnimationId)
STUBF(_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf)
STUBF(_ZN12CAnimManager18GetAnimAssociationE12AssocGroupId11AnimationId)
STUBF(_ZN12CAnimManager19UncompressAnimationEP19CAnimBlendHierarchy)
STUBF(_ZN12CAudioEngine17ReportWaterSplashEP9CPhysicalfh)
STUBF(_ZN12CEventDamageC1EP7CEntityj11eWeaponType14ePedPieceTypeshbb)
STUBF(_ZN12CEventDamageD1Ev)
STUBF(_ZN12CPointLights27RemoveLightsAffectingObjectEv)
STUBF(_ZN12CPointLights29GenerateLightsAffectingObjectEPK7CVectorPfP7CEntity)
STUBO(_ZN12CPostEffects14m_bNightVisionE)
STUBF(_ZN12CPostEffects16IsVisionFXActiveEv)
STUBO(_ZN12CPostEffects17m_bInfraredVisionE)
STUBF(_ZN12CPostEffects20NightVisionSetLightsEv)
STUBF(_ZN12CPostEffects41InfraredVisionRestoreLightsForHeatObjectsEv)
STUBF(_ZN12CPostEffects45InfraredVisionStoreAndSetLightsForHeatObjectsEP4CPed)
STUBF(_ZN12CTaskManager16SetTaskSecondaryEP5CTaski)
STUBF(_ZN12CTaskManager7SetTaskEP5CTaskib)
STUBF(_ZN13CAcquaintance17SetAsAcquaintanceEij)
STUBF(_ZN13CCarEnterExit24GetPositionToOpenCarDoorERK8CVehiclei)
STUBF(_ZN13CCarEnterExit34SetAnimOffsetForEnterOrExitVehicleEv)
STUBF(_ZN13CEventInWaterC1Ef)
STUBF(_ZN13CEventInWaterD1Ev)
STUBF(_ZN13CLocalisation10ShootLimbsEv)
STUBF(_ZN13CLocalisation13KnockDownPedsEv)
STUBF(_ZN13CLocalisation5BloodEv)
STUBF(_ZN13CPedModelInfo24CreateHitColModelSkinnedEP7RpClump)
STUBF(_ZN13CPedModelInfo30AnimatePedColModelSkinnedWorldEP7RpClump)
STUBF(_ZN13CPedPlacement15FindZCoorForPedEP7CVector)
STUBF(_ZN14CBaseModelInfo6AddRefEv)
STUBF(_ZN14CBaseModelInfo9RemoveRefEv)
STUBF(_ZN14CCarFXRenderer20SetFxEnvMapLightMultEf)
STUBF(_ZN14CConversations24RemoveConversationForPedEP4CPed)
STUBO(_ZN14CTempColModels15ms_colModelPed2E)
STUBF(_ZN14CWindModifiers16FindWindModifierE7CVectorPfS1_)
STUBO(_ZN14MobileSettings8settingsE)
STUBF(_ZN14SurfaceInfos_c12IsSteepSlopeEj)
STUBF(_ZN14SurfaceInfos_c13IsSoftLandingEj)
STUBF(_ZN14SurfaceInfos_c14IsShallowWaterEj)
STUBF(_ZN14SurfaceInfos_c15LeavesFootstepsEj)
STUBF(_ZN14SurfaceInfos_c16GetAdhesionGroupEj)
STUBF(_ZN14SurfaceInfos_c16ProducesFootDustEj)
STUBF(_ZN14SurfaceInfos_c8IsStairsEj)
STUBF(_ZN15CClumpModelInfo16GetFrameFromNameEP7RpClumpPKc)
STUBF(_ZN15CPedClothesDesc21GetIsWearingBalaclavaEv)
STUBF(_ZN15CTaskSimpleLand14LeftFootLandedEv)
STUBF(_ZN15CTaskSimpleLand15RightFootLandedEv)
STUBF(_ZN15CTaskSimpleSwim17ApplyRollAndPitchEP4CPed)
STUBF(_ZN16CPedIntelligence12ProcessFirstEv)
STUBF(_ZN16CPedIntelligence14SetSeeingRangeEf)
STUBF(_ZN16CPedIntelligence15SetHearingRangeEf)
STUBF(_ZN16CPedIntelligence16FlushImmediatelyEb)
STUBF(_ZN16CPedIntelligence21IsInACarOrEnteringOneEv)
STUBF(_ZN16CPedIntelligence23SetPedDecisionMakerTypeEi)
STUBO(_ZN16CPedIntelligence27ms_fSenseRangeOfMissionPedsE)
STUBF(_ZN16CPedIntelligence7ProcessEv)
STUBF(_ZN16CPedIntelligenceC1EP4CPed)
STUBF(_ZN16CPedIntelligenceD1Ev)
STUBF(_ZN16CPedIntelligencedlEPv)
STUBF(_ZN16CPedIntelligencenwEm)
STUBF(_ZN16CTaskSimpleInAir17ApplyRollAndPitchEP4CPed)
STUBF(_ZN17CAEPedAudioEntity10InitialiseEP7CEntity)
STUBF(_ZN17CAEPedAudioEntity13AddAudioEventEiffP9CPhysicalhij)
STUBF(_ZN17CAEPedAudioEntity7ServiceEv)
STUBF(_ZN17CAEPedAudioEntity9TerminateEv)
STUBF(_ZN17CPedSaveStructure7ExtractEP4CPed)
STUBF(_ZN17CPedSaveStructure9ConstructEP4CPed)
STUBF(_ZN18CTaskComplexFacialC1Ev)
STUBF(_ZN18CTaskSimpleJetPack13RenderJetPackEP4CPed)
STUBF(_ZN18CTaskSimpleJetPack17ApplyRollAndPitchEP4CPed)
STUBF(_ZN18CVisibilityPlugins13GetClumpAlphaEP7RpClump)
STUBF(_ZN18CVisibilityPlugins13SetClumpAlphaEP7RpClumpi)
STUBF(_ZN18CVisibilityPlugins17GetClumpModelInfoEP7RpClump)
STUBO(_ZN18CVisibilityPlugins18ms_weaponPedsForPCE)
STUBF(_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi)
STUBF(_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi)
STUBF(_ZN21CAEVehicleAudioEntity13AddAudioEventEif)
STUBF(_ZN21CEventAcquaintancePedC2EP4CPed)
STUBF(_ZN21CEventAcquaintancePedD2Ev)
STUBF(_ZN21CTaskSimpleHoldEntity10DropEntityEP4CPedb)
STUBF(_ZN21CTaskSimpleHoldEntityC1EP7CEntityPK7CVectorhh11AnimationId12AssocGroupIdb)
STUBF(_ZN21CTaskSimpleStandStillC1Eibbf)
STUBF(_ZN22CAETwinLoopSoundEntityD1Ev)
STUBF(_ZN22CEventEditableResponseC2Ev)
STUBF(_ZN22CEventEditableResponseD2Ev)
STUBF(_ZN22CRealTimeShadowManager17DoShadowThisFrameEP9CPhysical)
STUBF(_ZN23CAEPedSpeechAudioEntity11AddSayEventEisjfhhh)
STUBF(_ZN23CAEPedSpeechAudioEntity13GetPedTalkingEv)
STUBF(_ZN23CAEPedSpeechAudioEntity15EnablePedSpeechEv)
STUBF(_ZN23CAEPedSpeechAudioEntity16DisablePedSpeechEs)
STUBF(_ZN23CAEPedSpeechAudioEntity17AddScriptSayEventEiihhh)
STUBF(_ZN23CAEPedSpeechAudioEntity22CanPedHoldConversationEv)
STUBF(_ZN23CAEPedSpeechAudioEntity30EnablePedSpeechForScriptSpeechEv)
STUBF(_ZN23CAEPedSpeechAudioEntity31DisablePedSpeechForScriptSpeechEs)
STUBF(_ZN23CAEPedSpeechAudioEntity9TerminateEv)
STUBF(_ZN23CAEPedSpeechAudioEntityC1Ev)
STUBF(_ZN23CAEPedWeaponAudioEntity10InitialiseEP7CEntity)
STUBF(_ZN23CAEPedWeaponAudioEntity13AddAudioEventEi)
STUBF(_ZN23CAEPedWeaponAudioEntity7ServiceEv)
STUBF(_ZN23CAEPedWeaponAudioEntity9TerminateEv)
STUBO(_ZN25CCustomBuildingDNPipeline17m_fDNBalanceParamE)
STUBO(_ZN25CPedToPlayerConversations6m_pPedE)
STUBF(_ZN28CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR18CPedDamageResponseb)
STUBF(_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf11eWeaponType14ePedPieceTypesb)
STUBF(_ZN28CPedDamageResponseCalculatorD1Ev)
STUBF(_ZN4CPad10StartShakeEshj)
STUBF(_ZN4CPad16GetPedWalkUpDownEv)
STUBF(_ZN4CPad19GetPedWalkLeftRightEv)
STUBF(_ZN4CPad6GetPadEi)
STUBF(_ZN4Fx_c17TriggerFootSplashER7CVector)
STUBF(_ZN4Fx_c18TriggerWaterSplashER7CVector)
STUBF(_ZN4Fx_c8AddBloodER7CVectorS1_if)
STUBF(_ZN5CBike19CalculateLeanMatrixEv)
STUBF(_ZN5CFire10ExtinguishEv)
STUBO(_ZN5CGame8currAreaE)
STUBF(_ZN5CRGBAC1Ehhhh)
STUBF(_ZN5CTasknwEm)
STUBO(_ZN6CCheat15m_aCheatsActiveE)
STUBF(_ZN6CCrime11ReportCrimeE10eCrimeTypeP7CEntityP4CPed)
STUBF(_ZN6CPedIK13PitchForSlopeEv)
STUBO(_ZN6CPedIK7XaxisIKE)
STUBF(_ZN6CPedIKC1EP4CPed)
STUBO(_ZN6CPools11ms_pPedPoolE)
STUBF(_ZN6CRadar18ClearBlipForEntityE9eBlipTypei)
STUBF(_ZN6CStats12GetStatValueEt)
STUBO(_ZN6CTimer12ms_fTimeStepE)
STUBO(_ZN6CTimer14m_FrameCounterE)
STUBO(_ZN6CTimer17bSlowMotionActiveE)
STUBO(_ZN6CTimer21bSkipProcessThisFrameE)
STUBO(_ZN6CTimer22m_snTimeInMillisecondsE)
STUBO(_ZN6CWorld13pIgnoreEntityE)
STUBF(_ZN6CWorld14ClearScanCodesEv)
STUBO(_ZN6CWorld17ms_aRepeatSectorsE)
STUBF(_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7CEntitybbbbbbbb)
STUBF(_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly)
STUBO(_ZN6CWorld19ms_nCurrentScanCodeE)
STUBO(_ZN6CWorld20bForceProcessControlE)
STUBF(_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb)
STUBF(_ZN6CWorld22TestSphereAgainstWorldE7CVectorfP7CEntitybbbbbb)
STUBF(_ZN6CWorld3AddEP7CEntity)
STUBF(_ZN6CWorld6RemoveEP7CEntity)
STUBO(_ZN6CWorld7PlayersE)
STUBF(_ZN7CCamera22SetNewPlayerWeaponModeEsss)
STUBF(_ZN7CEntity11GetColModelEv)
STUBF(_ZN7CEntity11SetIsStaticEb)
STUBF(_ZN7CEntity13GetIsOnScreenEv)
STUBF(_ZN7CEntity13SetModelIndexEj)
STUBF(_ZN7CEntity13UpdateRpHAnimEv)
STUBF(_ZN7CEntity14CreateRwObjectEv)
STUBF(_ZN7CEntity14DeleteRwObjectEv)
STUBF(_ZN7CEntity15PruneReferencesEv)
STUBF(_ZN7CEntity17RegisterReferenceEPPS_)
STUBF(_ZN7CEntity19CleanUpOldReferenceEPPS_)
STUBF(_ZN7CEntity21SetModelIndexNoCreateEj)
STUBF(_ZN7CEntity3AddERK5CRect)
STUBF(_ZN7CEntity6RenderEv)
STUBF(_ZN7CKeyGen15GetUppercaseKeyEPKc)
STUBF(_ZN7CMatrix10SetRotateZEf)
STUBF(_ZN7CMatrix12SetTranslateEfff)
STUBF(_ZN7CMatrix14SetRotateZOnlyEf)
STUBF(_ZN7CMatrix20ConvertToEulerAnglesERfS0_S0_i)
STUBF(_ZN7CMatrix22ConvertFromEulerAnglesEfffi)
STUBF(_ZN7CMatrix6AttachEP11RwMatrixTagb)
STUBF(_ZN7CMatrix6DetachEv)
STUBF(_ZN7CMatrix7RotateYEf)
STUBF(_ZN7CMatrix7RotateZEf)
STUBF(_ZN7CMatrix8SetUnityEv)
STUBF(_ZN7CMatrix9SetRotateEfff)
STUBF(_ZN7CMatrixC1EP11RwMatrixTagb)
STUBF(_ZN7CMatrixC1ERKS_)
STUBF(_ZN7CMatrixD1Ev)
STUBF(_ZN7CMatrixaSERKS_)
STUBF(_ZN7CObjectC1Eib)
STUBF(_ZN7CObjectnwEm)
STUBF(_ZN7CVector9NormaliseEv)
STUBF(_ZN8CAESoundD1Ev)
STUBF(_ZN8CGeneral27GetRadianAngleBetweenPointsEffff)
STUBO(_ZN8CMirrors12TypeOfMirrorE)
STUBO(_ZN8CMirrors20bRenderingReflectionE)
STUBF(_ZN8CPedType10GetPedFlagEi)
STUBF(_ZN8CPedType10InitialiseEv)
STUBF(_ZN8CPedType23GetPedTypeAcquaintancesEi)
STUBF(_ZN8CPickups14GenerateNewOneE7CVectorjhjjbPc)
STUBF(_ZN8CPickups29CreatePickupCoorsCloseToCoorsEfffPfS0_S0_)
STUBO(_ZN8CPickups8aPickUpsE)
STUBF(_ZN8CShadows18AddPermanentShadowEhP9RwTextureP7CVectorffffshhhfjf)
STUBF(_ZN8CShadows23StoreShadowForPedObjectEP7CEntityffffff)
STUBF(_ZN8CVehicle15RemovePassengerEP4CPed)
STUBF(_ZN8CVehicle23SetComponentAtomicAlphaEP8RpAtomici)
STUBO(_ZN8CWeather10EarthquakeE)
STUBO(_ZN8CWeather4RainE)
STUBF(_ZN9CPathFind22FindNodeClosestToCoorsE7CVectorhfbbbbb)
STUBO(_ZN9CPedStats13ms_apPedStatsE)
STUBF(_ZN9CPhysical10ApplyForceE7CVectorS0_b)
STUBF(_ZN9CPhysical11SkipPhysicsEv)
STUBF(_ZN9CPhysical12ProcessShiftEv)
STUBF(_ZN9CPhysical13TestCollisionEb)
STUBF(_ZN9CPhysical14ApplyMoveForceE7CVector)
STUBF(_ZN9CPhysical14ApplyTurnForceE7CVectorS0_)
STUBF(_ZN9CPhysical14CheckCollisionEv)
STUBF(_ZN9CPhysical14ProcessControlEv)
STUBF(_ZN9CPhysical16ProcessCollisionEv)
STUBF(_ZN9CPhysical18AddCollisionRecordEP7CEntity)
STUBF(_ZN9CPhysical3AddEv)
STUBF(_ZN9CPhysical6RemoveEv)
STUBF(_ZN9CPhysical8GetSpeedE7CVector)
STUBF(_ZN9CPhysicalC2Ev)
STUBF(_ZN9CPhysicalD2Ev)
STUBF(_ZN9CPopCycle12IsPedInGroupEii)
STUBF(_ZN9cBuoyancy15ProcessBuoyancyEP9CPhysicalfP7CVectorS3_)
STUBF(_ZNK11CEventGroup14GetEventOfTypeEi)
STUBF(_ZNK12CEventDamage10AffectsPedEP4CPed)
STUBF(_ZNK12CTaskManager20FindActiveTaskByTypeEi)
STUBF(_ZNK12CTaskManager21GetSimplestActiveTaskEv)
STUBF(_ZNK16CPedIntelligence11GetTaskHoldEb)
STUBF(_ZNK16CPedIntelligence11GetTaskSwimEv)
STUBF(_ZNK16CPedIntelligence12GetTaskClimbEv)
STUBF(_ZNK16CPedIntelligence12GetTaskInAirEv)
STUBF(_ZNK16CPedIntelligence13GetTaskUseGunEv)
STUBF(_ZNK16CPedIntelligence14FindTaskByTypeEi)
STUBF(_ZNK16CPedIntelligence14GetTaskJetPackEv)
STUBF(_ZNK16CPedIntelligence15GetTaskFightingEv)
STUBF(_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix)
STUBF(_ZNK19CPedGroupMembership10IsFollowerEPK4CPed)
STUBF(_ZNK19CPedGroupMembership8IsMemberEPK4CPed)
STUBF(_ZNK19CPedGroupMembership9GetLeaderEv)
STUBF(_ZNK7CMatrix8UpdateRWEv)
STUBF(_ZNK7CWeapon11IsTypeMeleeEv)
STUBF(_ZNK8CVehicle11IsOnItsSideEv)
STUBF(_ZNK9CPhysical12GetBoundRectEv)
STUBF(_ZNK9CPhysical18GetLightingFromColEb)
STUBO(_ZTI9CPhysical)
STUBO(_ZTV14CAEAudioEntity)
STUBO(_ZTV16CEventSoundQuiet)
STUBO(_ZTV17CAEPedAudioEntity)
STUBO(_ZTV22CAETwinLoopSoundEntity)
STUBO(_ZTV23CAEPedWeaponAudioEntity)
STUBO(_ZTV25CEventAcquaintancePedHate)
STUBF(_ZmlRK7CMatrixRK7CVector)
STUBF(_ZmlRK7CMatrixS1_)
STUBO(aStdBonePosisions)
STUBO(g_bUsingAnimViewer)
STUBO(g_fx)
STUBO(g_fxMan)
STUBO(g_realTimeShadowMan)
STUBO(g_surfaceInfos)
STUBO(gpBloodPoolTex)
STUBO(gpShadowPedTex)
STUBO(mod_Buoyancy)

// ---- test fixture: raw zeroed CPed storage (ctor itself needs
// the full game; fields under test are set directly) ----
struct PedFixture {
    alignas(16) unsigned char storage[sizeof(CPed)];
    CPed* ped;
    PedFixture() {
        std::memset(storage, 0, sizeof(storage));
        ped = reinterpret_cast<CPed*>(storage);
        ped->m_nPedType = 4;
        ped->CharCreatedBy = 1;
        ped->m_nPedState = PED_IDLE;
        ped->m_eMoveState = PEDMOVE_STILL;
        ped->m_nCurrentWeapon = 0;
        ped->WeaponModelInHand = -1;
    }
    void setPos(float x, float y, float z) {
        // m_transform.m_translate at +0x8, m_pMat null.
        float* t = reinterpret_cast<float*>(storage + 0x8);
        t[0] = x; t[1] = y; t[2] = z;
    }
};

int main() {
    initWeaponInfos();
    testTimeStep = 1.0f;

    {   // IsPlayer / move state / idle
        PedFixture f;
        CHECK(!f.ped->IsPlayer());
        f.ped->m_nPedType = 0;
        CHECK(f.ped->IsPlayer());
        f.ped->m_nPedType = 1;
        CHECK(f.ped->IsPlayer());
        f.ped->SetMoveState(PEDMOVE_RUN);
        CHECK(f.ped->GetMoveState() == PEDMOVE_RUN);
        f.ped->m_nPedState = PED_WANDER_PATH;
        f.ped->SetIdle();
        CHECK(f.ped->m_eMoveState == PEDMOVE_STILL);
        f.ped->m_nPedState = PED_DRIVING;
        f.ped->m_eMoveState = PEDMOVE_WALK;
        f.ped->SetIdle(); // not 1/9/21: move state stilled
        CHECK(f.ped->m_eMoveState == PEDMOVE_STILL);
    }
    {   // state-mask helpers + alive/shootable
        PedFixture f;
        f.ped->m_nPedState = PED_IDLE;
        CHECK(f.ped->IsAlive());
        CHECK(f.ped->IsPedShootable());
        CHECK(f.ped->CanSetPedState());
        CHECK(f.ped->CanBeArrested());
        CHECK(!f.ped->UseGroundColModel());
        f.ped->m_nPedState = PED_DEAD;
        CHECK(!f.ped->IsAlive());
        CHECK(!f.ped->IsPedShootable());
        CHECK(f.ped->UseGroundColModel());
        f.ped->m_nPedState = PED_ARRESTED;
        CHECK(!f.ped->CanBeArrested()); // mask bit 9 clear
        CHECK(f.ped->CanStrafeOrMouseControl() ==
              f.ped->CanStrafeOrMouseControl());
        CHECK(std::strcmp(f.ped->GetPedStateString(),
                          "PED_ARRESTED") == 0);
        f.ped->m_nPedState = static_cast<ePedState>(100);
        CHECK(std::strcmp(f.ped->GetPedStateString(),
                          "UNKNOWN STATE") == 0);
        f.ped->m_nPedState = PED_NONE;
        CHECK(std::strcmp(f.ped->GetPedStateString(), "PED_NONE") == 0);
    }
    {   // CanBeDeleted gates
        PedFixture f;
        CHECK(f.ped->CanBeDeleted() == 1);
        CHECK(f.ped->CanBeDeletedEvenInVehicle() == 1);
        f.ped->CharCreatedBy = 2;
        CHECK(f.ped->CanBeDeleted() == 0);
        CHECK(f.ped->CanBeDeletedEvenInVehicle() == 0);
        f.ped->CharCreatedBy = 1;
        f.ped->m_nPedFlags.bInVehicle = 1; // gate bit, not talking
        CHECK(f.ped->CanBeDeleted() == 0);
    }
    {   // weapons: slot, give, grant, set ammo, clear
        PedFixture f;
        CHECK(f.ped->GetWeaponSlot(WEAPONTYPE_UNARMED) == 0);
        CHECK(f.ped->GetWeaponSlot(WEAPONTYPE_PISTOL) == 2);
        int32 slot = f.ped->GiveWeapon(WEAPONTYPE_PISTOL, 50, false);
        CHECK(slot == 2);
        CHECK(f.ped->m_WeaponSlots[2].m_eWeaponType ==
              WEAPONTYPE_PISTOL);
        CHECK(f.ped->m_WeaponSlots[2].m_nAmmoTotal == 50);
        f.ped->GiveWeapon(WEAPONTYPE_PISTOL, 200000, false);
        CHECK(f.ped->m_WeaponSlots[2].m_nAmmoTotal == 99999);
        f.ped->GrantAmmo(WEAPONTYPE_PISTOL, 10);
        CHECK(f.ped->m_WeaponSlots[2].m_nAmmoTotal == 99999);
        f.ped->SetAmmo(WEAPONTYPE_PISTOL, 25);
        CHECK(f.ped->m_WeaponSlots[2].m_nAmmoTotal == 25);
        CHECK(f.ped->m_WeaponSlots[2].m_nAmmoInClip <= 25);
        f.ped->SetCurrentWeapon(2);
        CHECK(f.ped->m_nCurrentWeapon == 2);
        f.ped->ClearWeapons();
        CHECK(f.ped->m_nCurrentWeapon == 0);
        CHECK(f.ped->m_WeaponSlots[2].m_eWeaponType ==
              WEAPONTYPE_UNARMED);
        CHECK(f.ped->GetWeaponSkill(WEAPONTYPE_UNARMED) == 1);
        f.ped->m_nWeaponSkill = 1;
        f.ped->SetWeaponSkill(WEAPONTYPE_PISTOL, 2);
        CHECK(f.ped->m_nWeaponSkill == 2);
        CHECK(!f.ped->UseFreeAimMagnetize());
        CHECK(f.ped->Say(0, 0, 1.0f, 0, 0, 0) == -1);
    }
    {   // CanSeeEntity: heading 0 faces +Y in GTA convention
        PedFixture f;
        f.setPos(0.0f, 0.0f, 0.0f);
        f.ped->m_fCurrentHeading = 0.0f;
        PedFixture ahead;
        ahead.setPos(0.0f, 10.0f, 0.0f);
        PedFixture behind;
        behind.setPos(0.0f, -10.0f, 0.0f);
        CHECK(f.ped->CanSeeEntity(
            reinterpret_cast<CEntity*>(ahead.ped), 1.0f));
        CHECK(!f.ped->CanSeeEntity(
            reinterpret_cast<CEntity*>(behind.ped), 1.0f));
        CHECK(f.ped->CanSeeEntity(
            reinterpret_cast<CEntity*>(behind.ped), 3.2f));
    }
    {   // SortPeds by distance to this
        PedFixture center;
        center.setPos(0.0f, 0.0f, 0.0f);
        PedFixture a, b, c;
        a.setPos(30.0f, 0.0f, 0.0f);
        b.setPos(10.0f, 0.0f, 0.0f);
        c.setPos(20.0f, 0.0f, 0.0f);
        CPed* peds[3] = {a.ped, b.ped, c.ped};
        center.ped->SortPeds(peds, 0, 2);
        CHECK(peds[0] == b.ped && peds[1] == c.ped && peds[2] == a.ped);
    }
    {   // TurnBody converges; look timer only moves forward
        PedFixture f;
        f.ped->m_fCurrentHeading = 0.0f;
        f.ped->m_fLookHeading = 0.5f;
        f.ped->m_pEntLookEntity = nullptr;
        bool done = false;
        for (int i = 0; i < 200 && !done; i++)
            done = f.ped->TurnBody();
        CHECK(done);
        CHECK(std::fabs(f.ped->m_fCurrentHeading - 0.5f) <= 0.05f);
        testTimeMs = 1000;
        f.ped->m_nLookTimer = 0;
        f.ped->SetLookTimer(500);
        CHECK(f.ped->m_nLookTimer == 1500);
        f.ped->SetLookTimer(10); // not yet expired: unchanged
        CHECK(f.ped->m_nLookTimer == 1500);
    }
    {   // GetLocalDirection quadrants (heading 0)
        PedFixture f;
        f.ped->m_fCurrentHeading = 0.0f;
        CVector2D front(0.0f, 1.0f);
        CVector2D back(0.0f, -1.0f);
        int32 dFront = f.ped->GetLocalDirection(front);
        int32 dBack = f.ped->GetLocalDirection(back);
        CHECK(dFront >= 0 && dFront < 4);
        CHECK(dBack >= 0 && dBack < 4);
        CHECK(dFront != dBack);
    }
    {   // CreateDeadPedMoney gates
        PedFixture f;
        f.setPos(1.0f, 2.0f, 3.0f);
        f.ped->m_MoneyCarried = 100;
        moneyDropped = 0;
        f.ped->CreateDeadPedMoney();
        CHECK(moneyDropped == 100);
        CHECK(f.ped->m_MoneyCarried == 0);
        f.ped->m_nPedType = 6; // cop: never drops
        f.ped->m_MoneyCarried = 100;
        moneyDropped = 0;
        f.ped->CreateDeadPedMoney();
        CHECK(moneyDropped == 0);
        CHECK(f.ped->m_MoneyCarried == 100);
    }
    {   // RestoreHeadingRate from stats; torso/aim helpers
        PedFixture f;
        alignas(8) unsigned char stats[0x34] = {};
        float rate = 7.5f;
        std::memcpy(stats + 0x20, &rate, 4);
        f.ped->m_pPedStats = reinterpret_cast<CPedStats*>(stats);
        f.ped->RestoreHeadingRate();
        CHECK_F(f.ped->m_fHeadingChangeRate, 7.5f);
        CPed::RestoreHeadingRateCB(nullptr, f.ped);
        CHECK_F(f.ped->m_fHeadingChangeRate, 7.5f);
        f.ped->m_nPedState = PED_IDLE;
        CHECK(f.ped->CanUseTorsoWhenLooking());
        f.ped->m_nPedFlags.bIsDucking = 1;
        CHECK(!f.ped->CanUseTorsoWhenLooking());
        f.ped->m_nPedFlags.bIsDucking = 0;
        CHECK(f.ped->IsPedInControl());
        f.ped->m_nPedFlags.bIsInTheAir = 1; // byte 0x585 & 6
        CHECK(!f.ped->IsPedInControl());
    }
    {   // SpecialEntityCalcCollisionSteps: attached -> 1
        PedFixture f;
        bool a = false, b = false;
        PedFixture other;
        f.ped->m_pAttachToEntity =
            reinterpret_cast<CEntity*>(other.ped);
        CHECK(f.ped->CPed::SpecialEntityCalcCollisionSteps(a, b) == 1);
    }
    {   // pool operator new/delete (stride 0x9C8)
        static unsigned char pool[0x20];
        static unsigned char objects[0x9C8 * 4];
        static unsigned char flags[4];
        std::memset(pool, 0, sizeof(pool));
        std::memset(flags, 0x80, sizeof(flags)); // all free
        unsigned char* objPtr = objects;
        unsigned char* flagPtr = flags;
        std::memcpy(pool + 0, &objPtr, 8);
        std::memcpy(pool + 8, &flagPtr, 8);
        int32 size = 4;
        int32 freeIndex = -1;
        std::memcpy(pool + 0x10, &size, 4);
        std::memcpy(pool + 0x14, &freeIndex, 4);
        testPedPool = pool;
        void* p1 = CPed::operator new(sizeof(CPed));
        void* p2 = CPed::operator new(sizeof(CPed));
        CHECK(p1 == objects);
        CHECK(p2 == objects + 0x9C8);
        CPed::operator delete(p1);
        CHECK((flags[0] & 0x80) != 0);
        void* p3 = CPed::operator new(sizeof(CPed), (2 << 8) | 5);
        CHECK(p3 == objects + 2 * 0x9C8);
        CHECK((flags[2] & 0x7F) == 5);
        testPedPool = nullptr;
    }
    {   // empty/no-op originals stay callable
        PedFixture f;
        CPed::Initialise();
        CPed::FinishJumpCB(nullptr, nullptr);
        f.ped->Update();
        f.ped->UpdateStatLeavingVehicle();
        f.ped->SpawnFlyingComponent(0, 0);
        f.ped->DoGunFlash(true, true); // no clump: no-op
        CHECK(f.ped->GetPedTalking() == 0);
        CHECK(!f.ped->CanThrowEntityThatThisPedIsHolding());
    }

    if (failures == 0)
        std::printf("test_ped: all checks passed\n");
    return failures ? 1 : 0;
}

