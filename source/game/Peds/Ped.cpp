// CPed reimplementation from the arm64 disassembly of the
// locked target build. Status: reversed, NOT verified on
// device. Claims TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI. Externals not yet reversed are asm-label free
// functions / variables carrying the original mangled name
// (original address in the trailing comment), so placeholder
// classes in other repo headers cannot collide with them.
// Fields of not-yet-reversed classes (CVehicle, CTask, ...)
// are reached by raw offset with the offset noted; their
// names are BELUM TERBUKTI unless DWARF in the Ped.cpp CU
// names them.

#include "Ped.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <new>

#include "../Core/General.h" // CGeneral::LimitRadianAngle etc.
#include "../Core/Timer.h"   // CTimer statics (repo storage)
#include "../Maths/Maths.h"  // CrossProduct, Multiply3x3, operator*

// ---- external functions (mangled name = asm label) ----
#define EXT(ret, name, mangled, args) \
    extern ret name args __asm__(mangled)

struct RpWorld;
struct CWeaponInfo; // layout touched by offset only

EXT(void*, ext_FindTaskByType, "_ZNK16CPedIntelligence14FindTaskByTypeEi",
    (const CPedIntelligence*, int32)); // 0x5BC9E0
EXT(void*, ext_GetTaskFighting, "_ZNK16CPedIntelligence15GetTaskFightingEv",
    (const CPedIntelligence*)); // dedupe
EXT(CPed*, ext_FindPlayerPed, "_Z13FindPlayerPedi", (int32)); // 0x4EFAE0
EXT(CVehicle*, ext_FindPlayerVehicle, "_Z17FindPlayerVehicleib",
    (int32, bool)); // 0x4EFDEC
EXT(uint8, ext_StealFromDeadPed, "_ZN13CLocalisation16StealFromDeadPedEv",
    ()); // dedupe, Bool8
EXT(void, ext_CreateSomeMoney, "_ZN8CPickups15CreateSomeMoneyE7CVectori",
    (CVector, int32)); // 0x3E8AA8
EXT(void, ext_CreatePickupCoorsCloseToCoors,
    "_ZN8CPickups29CreatePickupCoorsCloseToCoorsEfffPfS0_S0_",
    (float, float, float, float*, float*, float*)); // 0x3E8E4C
EXT(bool, ext_WeaponIsTypeMelee, "_ZNK7CWeapon11IsTypeMeleeEv",
    (const CWeapon*)); // dedupe
EXT(CWeaponInfo*, ext_GetWeaponInfo,
    "_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea",
    (eWeaponType, int8)); // dedupe
EXT(int32, ext_GenerateNewOne,
    "_ZN8CPickups14GenerateNewOneE7CVectorjhjjbPc",
    (CVector, uint32, uint8, uint32, uint32, bool, char*)); // 0x3E6488
EXT(void, ext_ActivateDirectional, "_Z19ActivateDirectionalv", ()); // 0x6F6678
EXT(void, ext_DeActivateDirectional, "_Z21DeActivateDirectionalv", ()); // 0x6F6664
EXT(void, ext_SetAmbientColours, "_Z17SetAmbientColoursv", ()); // 0x6F6738
EXT(void, ext_SetLightColours, "_Z36SetLightColoursForPedsCarsAndObjectsf",
    (float)); // 0x6F6788
EXT(void, ext_WorldReplaceScorched,
    "_Z36WorldReplaceNormalLightsWithScorchedP7RpWorldf",
    (RpWorld*, float)); // 0x6F6150
EXT(void, ext_SetFxEnvMapLightMult,
    "_ZN14CCarFXRenderer20SetFxEnvMapLightMultEf", (float)); // 0x38B25C
EXT(float, ext_GenerateLights,
    "_ZN12CPointLights29GenerateLightsAffectingObjectEPK7CVectorPfP7CEntity",
    (const CVector*, float*, CEntity*)); // 0x6D5CF8
EXT(void, ext_RemoveLights,
    "_ZN12CPointLights27RemoveLightsAffectingObjectEv", ()); // 0x6D6058
EXT(void, ext_PedSaveConstruct, "_ZN17CPedSaveStructure9ConstructEP4CPed",
    (void*, CPed*)); // 0x576758, this = stack CPedSaveStructure (0x1A4)
EXT(void, ext_PedSaveExtract, "_ZN17CPedSaveStructure7ExtractEP4CPed",
    (void*, CPed*)); // 0x576960
EXT(void, ext_SaveDataToWorkBuffer,
    "_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi",
    (void*, int32)); // 0x575490
EXT(void, ext_LoadDataFromWorkBuffer,
    "_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi",
    (void*, int32)); // 0x575588
EXT(void*, ext_EventGroupGetEventOfType,
    "_ZNK11CEventGroup14GetEventOfTypeEi",
    (const void*, int32)); // dedupe, this = &m_eventGroup
EXT(void, ext_PedSpeechCtor, "_ZN23CAEPedSpeechAudioEntityC1Ev",
    (void*)); // 0x475778
EXT(void, ext_PedIKCtor, "_ZN6CPedIKC1EP4CPed", (void*, CPed*)); // 0x5B4324
EXT(void, ext_PedWeaponAudioInitialise,
    "_ZN23CAEPedWeaponAudioEntity10InitialiseEP7CEntity",
    (void*, CEntity*)); // 0x47992C
EXT(void, ext_PedAudioInitialise,
    "_ZN17CAEPedAudioEntity10InitialiseEP7CEntity",
    (void*, CEntity*)); // 0x474EBC
EXT(const CAcquaintance*, ext_GetPedTypeAcquaintances,
    "_ZN8CPedType23GetPedTypeAcquaintancesEi", (int32)); // dedupe
EXT(void*, ext_PedIntelligenceNew, "_ZN16CPedIntelligencenwEm",
    (std::size_t)); // dedupe
EXT(void, ext_PedIntelligenceCtor, "_ZN16CPedIntelligenceC1EP4CPed",
    (void*, CPed*)); // 0x5BC510
EXT(void*, ext_TaskNew, "_ZN5CTasknwEm", (std::size_t)); // dedupe
EXT(void, ext_TaskComplexFacialCtor, "_ZN18CTaskComplexFacialC1Ev",
    (void*)); // 0x65E12C
EXT(void, ext_TaskSimpleStandStillCtor,
    "_ZN21CTaskSimpleStandStillC1Eibbf",
    (void*, int32, bool, bool, float)); // 0x5EF660
EXT(void, ext_TaskManagerSetTaskSecondary,
    "_ZN12CTaskManager16SetTaskSecondaryEP5CTaski",
    (void*, void*, int32)); // dedupe, this = &m_taskManager
EXT(void, ext_TaskManagerSetTask, "_ZN12CTaskManager7SetTaskEP5CTaskib",
    (void*, void*, int32, bool)); // dedupe
EXT(void, ext_UpdatePedCount, "_ZN11CPopulation14UpdatePedCountEP4CPedh",
    (CPed*, uint8)); // dedupe
EXT(uint32, ext_GetPedFlag, "_ZN8CPedType10GetPedFlagEi", (int32));
EXT(void, ext_AcquaintanceSetAs,
    "_ZN13CAcquaintance17SetAsAcquaintanceEij",
    (CAcquaintance*, int32, uint32)); // dedupe
EXT(void, ext_EventAcquaintancePedCtor,
    "_ZN21CEventAcquaintancePedC2EP4CPed", (void*, CPed*)); // 0x448124
EXT(void, ext_EventAcquaintancePedDtor,
    "_ZN21CEventAcquaintancePedD2Ev", (void*)); // dedupe
EXT(void, ext_EventGroupAdd, "_ZN11CEventGroup3AddER6CEventb",
    (void*, void*, bool)); // dedupe, this = &m_eventGroup
EXT(void, ext_WeaponReload, "_ZN7CWeapon6ReloadEP4CPed",
    (CWeapon*, CPed*)); // dedupe
EXT(void, ext_WeaponShutdown, "_ZN7CWeapon8ShutdownEv", (CWeapon*));
EXT(void, ext_WeaponInitialise, "_ZN7CWeapon10InitialiseE11eWeaponTypeiP4CPed",
    (CWeapon*, eWeaponType, int32, CPed*)); // dedupe
EXT(void, ext_SetMissionDoesntRequireModel,
    "_ZN10CStreaming28SetMissionDoesntRequireModelEi", (int32)); // 0x391ED0
EXT(void, ext_RemoveFromWaitingBrain,
    "_ZN11CTheScripts36RemoveFromWaitingForScriptBrainArrayEP7CEntitys",
    (CEntity*, int16)); // 0x3F98B8
EXT(void, ext_WorldRemove, "_ZN6CWorld6RemoveEP7CEntity", (CEntity*));
EXT(void, ext_ClearBlipForEntity, "_ZN6CRadar18ClearBlipForEntityE9eBlipTypei",
    (int32, int32)); // 0x527C00
EXT(void, ext_RemoveConversationForPed,
    "_ZN14CConversations24RemoveConversationForPedEP4CPed", (CPed*));
EXT(void, ext_FireExtinguish, "_ZN5CFire10ExtinguishEv", (void*));
EXT(void, ext_ReleaseCoverPointForPed,
    "_ZN11CCoverPoint23ReleaseCoverPointForPedEP4CPed",
    (void*, CPed*)); // dedupe
EXT(void, ext_PedSpeechTerminate,
    "_ZN23CAEPedSpeechAudioEntity9TerminateEv", (void*)); // 0x4788BC
EXT(void, ext_PedWeaponAudioTerminate,
    "_ZN23CAEPedWeaponAudioEntity9TerminateEv", (void*)); // 0x479958
EXT(void, ext_PedAudioTerminate, "_ZN17CAEPedAudioEntity9TerminateEv",
    (void*)); // 0x474EF4
EXT(void, ext_PedIntelligenceDtor, "_ZN16CPedIntelligenceD1Ev", (void*));
EXT(void, ext_PedIntelligenceDelete, "_ZN16CPedIntelligencedlEPv",
    (void*)); // dedupe
EXT(void, ext_AESoundDtor, "_ZN8CAESoundD1Ev", (void*)); // dedupe
EXT(void, ext_TwinLoopDtor, "_ZN22CAETwinLoopSoundEntityD1Ev", (void*));
EXT(void, ext_PedTypeInitialise, "_ZN8CPedType10InitialiseEv", ());
EXT(void, ext_SetAnimOffsetForEnterOrExitVehicle,
    "_ZN13CCarEnterExit34SetAnimOffsetForEnterOrExitVehicleEv", ());
EXT(void, ext_SetPedDecisionMakerType,
    "_ZN16CPedIntelligence23SetPedDecisionMakerTypeEi",
    (CPedIntelligence*, int32)); // dedupe
EXT(void, ext_SetSeeingRange, "_ZN16CPedIntelligence14SetSeeingRangeEf",
    (CPedIntelligence*, float)); // dedupe
EXT(void, ext_SetHearingRange, "_ZN16CPedIntelligence15SetHearingRangeEf",
    (CPedIntelligence*, float)); // dedupe
EXT(void, ext_RpAnimBlendClumpInit, "_Z20RpAnimBlendClumpInitP7RpClump",
    (RpClump*)); // dedupe
EXT(void, ext_RpAnimBlendClumpFillFrameArray,
    "_Z30RpAnimBlendClumpFillFrameArrayP7RpClumpPP18AnimBlendFrameData",
    (RpClump*, AnimBlendFrameData**)); // dedupe
EXT(bool, ext_IsPedInGroup, "_ZN9CPopCycle12IsPedInGroupEii",
    (int32, int32)); // dedupe
EXT(CAnimBlendAssociation*, ext_AddAnimation,
    "_ZN12CAnimManager12AddAnimationEP7RpClump12AssocGroupId11AnimationId",
    (RpClump*, AssocGroupId, AnimationId)); // dedupe
EXT(void, ext_CreateHitColModelSkinned,
    "_ZN13CPedModelInfo24CreateHitColModelSkinnedEP7RpClump",
    (void*, RpClump*)); // 0x45D578, this = CPedModelInfo
EXT(void*, ext_GetColModel, "_ZN7CEntity11GetColModelEv", (CEntity*));
EXT(bool, ext_VehicleIsOnItsSide, "_ZNK8CVehicle11IsOnItsSideEv",
    (const CVehicle*)); // dedupe
EXT(CVector, ext_GetPositionToOpenCarDoor,
    "_ZN13CCarEnterExit24GetPositionToOpenCarDoorERK8CVehiclei",
    (const CVehicle*, int32)); // dedupe
EXT(bool, ext_GetIsLineOfSightClear,
    "_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb",
    (const CVector&, const CVector&, bool, bool, bool, bool, bool,
     bool, bool)); // dedupe
EXT(int32, ext_FindNodeClosestToCoors,
    "_ZN9CPathFind22FindNodeClosestToCoorsE7CVectorhfbbbbb",
    (void*, CVector, uint8, float, bool, bool, bool, bool, bool));
EXT(void, ext_FindZCoorForPed, "_ZN13CPedPlacement15FindZCoorForPedEP7CVector",
    (CVector*)); // dedupe
EXT(CEntity*, ext_TestSphereAgainstWorld,
    "_ZN6CWorld22TestSphereAgainstWorldE7CVectorfP7CEntitybbbbbb",
    (CVector, float, CEntity*, bool, bool, bool, bool, bool, bool));
EXT(bool, ext_ProcessLineOfSight,
    "_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7CEntitybbbbbbbb",
    (const CVector&, const CVector&, void*, CEntity**, bool, bool,
     bool, bool, bool, bool, bool, bool)); // dedupe
EXT(CAnimBlendAssociation*, ext_RpAnimBlendClumpGetAssociation,
    "_Z30RpAnimBlendClumpGetAssociationP7RpClumpj", (void*, uint32));
EXT(CAnimBlendAssociation*, ext_RpAnimBlendClumpGetFirstAssociationMask,
    "_Z35RpAnimBlendClumpGetFirstAssociationP7RpClumpj",
    (void*, uint32));
EXT(CAnimBlendAssociation*, ext_RpAnimBlendGetNextAssociationMask,
    "_Z29RpAnimBlendGetNextAssociationP21CAnimBlendAssociationj",
    (CAnimBlendAssociation*, uint32));
EXT(CAnimBlendAssociation*, ext_BlendAnimation,
    "_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf",
    (void*, int32, int32, float)); // dedupe
EXT(bool, ext_IsInPlayersGroup, "_ZN10CPedGroups16IsInPlayersGroupEPK4CPed",
    (const CPed*));
EXT(void*, ext_GetPedsGroup, "_ZN10CPedGroups12GetPedsGroupEPK4CPed",
    (const CPed*));
EXT(CPed*, ext_GroupGetLeader, "_ZNK19CPedGroupMembership9GetLeaderEv",
    (const void*));
EXT(CAnimBlendAssociation*, ext_RpAnimBlendClumpGetFirstAssociation,
    "_Z35RpAnimBlendClumpGetFirstAssociationP7RpClump", (void*));
EXT(CAnimBlendAssociation*, ext_RpAnimBlendGetNextAssociation,
    "_Z29RpAnimBlendGetNextAssociationP21CAnimBlendAssociation",
    (CAnimBlendAssociation*));
EXT(void, ext_CleanUpOldReference,
    "_ZN7CEntity19CleanUpOldReferenceEPPS_", (CEntity*, CEntity**));
EXT(void, ext_RegisterReference, "_ZN7CEntity17RegisterReferenceEPPS_",
    (CEntity*, CEntity**));
EXT(void*, ext_GetTaskUseGun, "_ZNK16CPedIntelligence13GetTaskUseGunEv",
    (const void*));
EXT(void*, ext_GetTaskFighting,
    "_ZNK16CPedIntelligence15GetTaskFightingEv", (const void*));
EXT(bool, ext_IsStairs, "_ZN14SurfaceInfos_c8IsStairsEj",
    (void*, uint32));
EXT(bool, ext_IsSteepSlope, "_ZN14SurfaceInfos_c12IsSteepSlopeEj",
    (void*, uint32));
EXT(void*, ext_GetPad, "_ZN4CPad6GetPadEi", (int32));
EXT(int32, ext_GetPedWalkLeftRight, "_ZN4CPad19GetPedWalkLeftRightEv",
    (void*));
EXT(int32, ext_GetPedWalkUpDown, "_ZN4CPad16GetPedWalkUpDownEv",
    (void*));
EXT(float, ext_GetRadianAngleBetweenPoints,
    "_ZN8CGeneral27GetRadianAngleBetweenPointsEffff",
    (float, float, float, float));
EXT(void*, ext_GetTaskSwim, "_ZNK16CPedIntelligence11GetTaskSwimEv",
    (const void*));
EXT(void*, ext_GetTaskJetPack,
    "_ZNK16CPedIntelligence14GetTaskJetPackEv", (const void*));
EXT(CVector, ext_CrossProduct, "_Z12CrossProductRK7CVectorS1_",
    (const CVector&, const CVector&));
EXT(void, ext_ReleaseCoverPointForPed,
    "_ZN11CCoverPoint23ReleaseCoverPointForPedEP4CPed",
    (void*, CPed*));
EXT(bool, ext_BuoyancyProcess,
    "_ZN9cBuoyancy15ProcessBuoyancyEP9CPhysicalfP7CVectorS3_",
    (void*, CPhysical*, float, CVector*, CVector*));
EXT(void*, ext_GetSimplestActiveTask,
    "_ZNK12CTaskManager21GetSimplestActiveTaskEv", (const void*));
EXT(bool, ext_ProcessVerticalLine,
    "_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly",
    (const CVector&, float, void*, CEntity**, bool, bool, bool,
     bool, bool, bool, void*));
EXT(void, ext_AllocateMatrix, "_ZN10CPlaceable14AllocateMatrixEv",
    (void*));
EXT(void, ext_UpdateMatrix,
    "_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix",
    (const void*, CMatrix*));
EXT(float, ext_GetAmbientRed, "_ZN10CTimeCycle13GetAmbientRedEv", ());
EXT(float, ext_GetAmbientGreen, "_ZN10CTimeCycle15GetAmbientGreenEv",
    ());
EXT(float, ext_GetAmbientBlue, "_ZN10CTimeCycle14GetAmbientBlueEv",
    ());
EXT(void, ext_RGBAConstruct, "_ZN5CRGBAC1Ehhhh",
    (void*, uint8, uint8, uint8, uint8));
EXT(bool, ext_GetWaterLevel,
    "_ZN11CWaterLevel13GetWaterLevelEfffPfbP7CVector",
    (float, float, float, float*, bool, CVector*));
EXT(void, ext_TriggerWaterSplash, "_ZN4Fx_c18TriggerWaterSplashER7CVector",
    (void*, CVector*));
EXT(void, ext_ReportWaterSplash,
    "_ZN12CAudioEngine17ReportWaterSplashEP9CPhysicalfh",
    (void*, CPhysical*, float, uint8));
EXT(void*, ext_GetAnimHierarchyFromSkinClump,
    "_Z29GetAnimHierarchyFromSkinClumpP7RpClump", (void*));
EXT(int32, ext_RpHAnimIDGetIndex, "_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi",
    (void*, int32));
EXT(void*, ext_RpHAnimHierarchyGetMatrixArray,
    "_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy", (void*));
EXT(void, ext_RwV3dTransformPoints,
    "_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag",
    (CVector*, const CVector*, int32, const void*));
EXT(CVector, ext_MatrixTimesVector, "_ZmlRK7CMatrixRK7CVector",
    (const CMatrix*, const CVector&));
EXT(void, ext_HandlePlayerBreath,
    "_ZN10CPlayerPed18HandlePlayerBreathEbf", (CPed*, bool, float));
EXT(void, ext_EventInWaterConstruct, "_ZN13CEventInWaterC1Ef",
    (void*, float));
EXT(void, ext_EventInWaterDestruct, "_ZN13CEventInWaterD1Ev",
    (void*));
EXT(void, ext_EventGroupAdd, "_ZN11CEventGroup3AddER6CEventb",
    (void*, void*, bool));
EXT(void, ext_PedAudioService, "_ZN17CAEPedAudioEntity7ServiceEv",
    (void*));
EXT(void*, ext_CreateFxSystem,
    "_ZN11FxManager_c14CreateFxSystemEPcP5RwV3dP11RwMatrixTagh",
    (void*, const char*, CVector*, void*, uint8));
EXT(void, ext_FxSetLocalParticles,
    "_ZN10FxSystem_c17SetLocalParticlesEh", (void*, uint8));
EXT(void, ext_FxCopyParentMatrix, "_ZN10FxSystem_c16CopyParentMatrixEv",
    (void*));
EXT(void, ext_FxPlay, "_ZN10FxSystem_c4PlayEv", (void*));
EXT(void, ext_DestroyFxSystem,
    "_ZN11FxManager_c15DestroyFxSystemEP10FxSystem_c", (void*, void*));
EXT(CVector, ext_FindPlayerCoors, "_Z15FindPlayerCoorsi", (int32));
EXT(void, ext_PruneReferences, "_ZN7CEntity15PruneReferencesEv",
    (CEntity*));
EXT(int32, ext_GetClumpAlpha,
    "_ZN18CVisibilityPlugins13GetClumpAlphaEP7RpClump", (void*));
EXT(void, ext_SetClumpAlpha,
    "_ZN18CVisibilityPlugins13SetClumpAlphaEP7RpClumpi",
    (void*, int32));
EXT(int32, ext_ProcessColModels,
    "_ZN10CCollision16ProcessColModelsERK7CMatrixR9CColModelS2_S4_P9CColPointS6_Pfb",
    (const CMatrix*, void*, const CMatrix*, void*, void*, void*,
     float*, bool));
EXT(bool, ext_GroupIsMember,
    "_ZNK19CPedGroupMembership8IsMemberEPK4CPed",
    (const void*, const CPed*));
EXT(void, ext_IntelligenceProcessFirst,
    "_ZN16CPedIntelligence12ProcessFirstEv", (void*));
EXT(void, ext_IntelligenceProcess, "_ZN16CPedIntelligence7ProcessEv",
    (void*));
EXT(bool, ext_LocalisationBlood, "_ZN13CLocalisation5BloodEv", ());
EXT(void, ext_AddPermanentShadow,
    "_ZN8CShadows18AddPermanentShadowEhP9RwTextureP7CVectorffffshhhfjf",
    (uint8, void*, CVector*, float, float, float, float, int16,
     uint8, uint8, uint8, float, uint32, float));
EXT(void, ext_UpdatePedCount, "_ZN11CPopulation14UpdatePedCountEP4CPedh",
    (CPed*, uint8));
EXT(void, ext_WeaponAudioAddEvent,
    "_ZN23CAEPedWeaponAudioEntity13AddAudioEventEi", (void*, int32));
EXT(void, ext_WeaponAudioService,
    "_ZN23CAEPedWeaponAudioEntity7ServiceEv", (void*));
EXT(void, ext_RequestModel, "_ZN10CStreaming12RequestModelEii",
    (int32, int32));
EXT(void, ext_UpdateRpHAnim, "_ZN7CEntity13UpdateRpHAnimEv",
    (CEntity*));
EXT(bool, ext_RightFootLanded, "_ZN15CTaskSimpleLand15RightFootLandedEv",
    (void*));
EXT(bool, ext_LeftFootLanded, "_ZN15CTaskSimpleLand14LeftFootLandedEv",
    (void*));
EXT(uint32, ext_GetAdhesionGroup,
    "_ZN14SurfaceInfos_c16GetAdhesionGroupEj", (void*, uint32));
EXT(void, ext_PedAudioAddEvent,
    "_ZN17CAEPedAudioEntity13AddAudioEventEiffP9CPhysicalhij",
    (void*, int32, float, float, CPhysical*, uint8, int32, uint32));
EXT(bool, ext_GetIsWearingBalaclava,
    "_ZN15CPedClothesDesc21GetIsWearingBalaclavaEv", (void*));
EXT(void, ext_EventEditableResponseConstruct,
    "_ZN22CEventEditableResponseC2Ev", (void*));
EXT(void, ext_EventEditableResponseDestruct,
    "_ZN22CEventEditableResponseD2Ev", (void*));
EXT(void*, ext_GetEventGlobalGroup, "_Z19GetEventGlobalGroupv", ());
EXT(bool, ext_GroupIsFollower,
    "_ZNK19CPedGroupMembership10IsFollowerEPK4CPed",
    (const void*, const CPed*));
EXT(void*, ext_GetFrameFromName,
    "_ZN15CClumpModelInfo16GetFrameFromNameEP7RpClumpPKc",
    (void*, const char*));
EXT(void, ext_ModelInfoAddRef, "_ZN14CBaseModelInfo6AddRefEv",
    (void*));
EXT(void, ext_ModelInfoRemoveRef, "_ZN14CBaseModelInfo9RemoveRefEv",
    (void*));
EXT(void*, ext_GetClumpModelInfo,
    "_ZN18CVisibilityPlugins17GetClumpModelInfoEP7RpClump", (void*));
EXT(void*, ext_GetFirstAtomic, "_Z14GetFirstAtomicP7RpClump",
    (void*));
EXT(void*, ext_RpSkinGeometryGetSkin, "RpSkinGeometryGetSkin",
    (void*));
EXT(void*, ext_RpClumpForAllAtomics,
    "_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_",
    (void*, void*, void*));
EXT(void, ext_RpClumpDestroy, "_Z14RpClumpDestroyP7RpClump",
    (void*));
EXT(void*, ext_GetTaskHold, "_ZNK16CPedIntelligence11GetTaskHoldEb",
    (const void*, bool));
EXT(void*, ext_FindActiveTaskByType,
    "_ZNK12CTaskManager20FindActiveTaskByTypeEi", (const void*,
                                                   int32));
EXT(void, ext_DropEntity, "_ZN21CTaskSimpleHoldEntity10DropEntityEP4CPedb",
    (void*, CPed*, bool));
EXT(void, ext_WeaponShutdown, "_ZN7CWeapon8ShutdownEv", (void*));
EXT(void*, ext_GetPlayerInfoForThisPlayerPed,
    "_ZN10CPlayerPed29GetPlayerInfoForThisPlayerPedEv", (CPed*));
EXT(void, ext_RwMatrixRotate,
    "_Z14RwMatrixRotateP11RwMatrixTagPK5RwV3df15RwOpCombineType",
    (void*, const void*, float, int32));
EXT(void*, ext_GetFirstObject, "_Z14GetFirstObjectP7RwFrame",
    (void*));
EXT(void, ext_SetComponentAtomicAlpha,
    "_ZN8CVehicle23SetComponentAtomicAlphaEP8RpAtomici",
    (void*, int32));
EXT(uint16, ext_GetSkillStatIndex,
    "_ZN11CWeaponInfo17GetSkillStatIndexE11eWeaponType",
    (eWeaponType));
EXT(float, ext_GetStatValue, "_ZN6CStats12GetStatValueEt", (uint16));
EXT(CMatrix, ext_MatrixMultiply, "_ZmlRK7CMatrixS1_",
    (const CMatrix&, const CMatrix&));
EXT(void*, ext_GetTaskClimb, "_ZNK16CPedIntelligence12GetTaskClimbEv",
    (const void*));
EXT(void, ext_FlushImmediately,
    "_ZN16CPedIntelligence16FlushImmediatelyEb", (void*, bool));
EXT(void, ext_WorldAdd, "_ZN6CWorld3AddEP7CEntity", (CEntity*));
EXT(void, ext_RemovePassenger, "_ZN8CVehicle15RemovePassengerEP4CPed",
    (void*, CPed*));
EXT(bool, ext_IsVehiclePointerValid, "_Z21IsVehiclePointerValidP8CVehicle",
    (void*));
EXT(void, ext_MakeChangesForNewWeapon,
    "_ZN10CPlayerPed23MakeChangesForNewWeaponE11eWeaponType",
    (CPed*, eWeaponType));
EXT(void, ext_SetNewPlayerWeaponMode,
    "_ZN7CCamera22SetNewPlayerWeaponModeEsss", (void*, int16, int16, int16));
EXT(void*, ext_RwFrameGetLTM, "_Z13RwFrameGetLTMP7RwFrame", (void*));
EXT(void, ext_SetMatrix, "_ZN10CPlaceable9SetMatrixERK7CMatrix",
    (CEntity*, const CMatrix&));
EXT(void, ext_ClearWeaponTarget, "_ZN10CPlayerPed17ClearWeaponTargetEv",
    (CPed*));
EXT(void, ext_RequestSpecialModel,
    "_ZN10CStreaming19RequestSpecialModelEiPKci",
    (int32, const char*, int32));
EXT(void*, ext_ObjectNew, "_ZN7CObjectnwEm", (uint64));
EXT(void, ext_ObjectCtor, "_ZN7CObjectC1Eib", (void*, int32, bool));
EXT(void*, ext_TaskNew, "_ZN5CTasknwEm", (uint64));
EXT(void, ext_HoldEntityCtor,
    "_ZN21CTaskSimpleHoldEntityC1EP7CEntityPK7CVectorhh11AnimationId12AssocGroupIdb",
    (void*, CEntity*, const CVector*, uint8, uint8, AnimationId,
     AssocGroupId, bool));
EXT(void, ext_SetTaskSecondary, "_ZN12CTaskManager16SetTaskSecondaryEP5CTaski",
    (void*, void*, int32));
EXT(void*, ext_GetTaskHold, "_ZNK16CPedIntelligence11GetTaskHoldEb",
    (const void*, bool));
EXT(void*, ext_GetAnimAssociation,
    "_ZN12CAnimManager18GetAnimAssociationE12AssocGroupId11AnimationId",
    (AssocGroupId, AnimationId));
EXT(void, ext_UncompressAnimation,
    "_ZN12CAnimManager19UncompressAnimationEP19CAnimBlendHierarchy",
    (void*));
EXT(bool, ext_IsInACarOrEnteringOne,
    "_ZN16CPedIntelligence21IsInACarOrEnteringOneEv", (void*));
EXT(void, ext_RwV3dTransformVectors,
    "_Z21RwV3dTransformVectorsP5RwV3dPKS_iPK11RwMatrixTag",
    (RwV3d*, const RwV3d*, int32, const void*));
EXT(void, ext_RwV3dTransformPoints,
    "_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag",
    (RwV3d*, const RwV3d*, int32, const void*));
EXT(uint8, ext_SpeechGetPedTalking,
    "_ZN23CAEPedSpeechAudioEntity13GetPedTalkingEv", (void*));
EXT(void, ext_SpeechDisable,
    "_ZN23CAEPedSpeechAudioEntity16DisablePedSpeechEs", (void*, int16));
EXT(void, ext_SpeechEnable,
    "_ZN23CAEPedSpeechAudioEntity15EnablePedSpeechEv", (void*));
EXT(void, ext_SpeechDisableScript,
    "_ZN23CAEPedSpeechAudioEntity31DisablePedSpeechForScriptSpeechEs",
    (void*, int16));
EXT(void, ext_SpeechEnableScript,
    "_ZN23CAEPedSpeechAudioEntity30EnablePedSpeechForScriptSpeechEv",
    (void*));
EXT(uint8, ext_SpeechCanHoldConversation,
    "_ZN23CAEPedSpeechAudioEntity22CanPedHoldConversationEv", (void*));
EXT(void, ext_AddScriptSayEvent,
    "_ZN23CAEPedSpeechAudioEntity17AddScriptSayEventEiihhh",
    (void*, int32, int32, uint8, uint8, uint8));
EXT(int16, ext_AddSayEvent,
    "_ZN23CAEPedSpeechAudioEntity11AddSayEventEisjfhhh",
    (void*, int32, int16, uint32, float, uint8, uint8, uint8));
EXT(bool, ext_ShootLimbs, "_ZN13CLocalisation10ShootLimbsEv", ());
EXT(void, ext_CalculateLeanMatrix, "_ZN5CBike19CalculateLeanMatrixEv",
    (void*));
EXT(void, ext_ClearScanCodes, "_ZN6CWorld14ClearScanCodesEv", ());
EXT(void, ext_RwRenderStateGet, "_Z16RwRenderStateGet13RwRenderStatePv",
    (int32, void*));
EXT(void, ext_RwRenderStateSet, "_Z16RwRenderStateSet13RwRenderStatePv",
    (int32, void*));
EXT(bool, ext_IsVisionFXActive, "_ZN12CPostEffects16IsVisionFXActiveEv",
    ());
EXT(void, ext_InfraredStoreLights,
    "_ZN12CPostEffects45InfraredVisionStoreAndSetLightsForHeatObjectsEP4CPed",
    (CPed*));
EXT(void, ext_NightVisionSetLights,
    "_ZN12CPostEffects20NightVisionSetLightsEv", ());
EXT(void, ext_EntityRender, "_ZN7CEntity6RenderEv", (CEntity*));
EXT(void, ext_InfraredRestoreLights,
    "_ZN12CPostEffects41InfraredVisionRestoreLightsForHeatObjectsEv",
    ());
EXT(void*, ext_GetTaskSwim, "_ZNK16CPedIntelligence11GetTaskSwimEv",
    (const void*));
EXT(void*, ext_GetFirstObject, "_Z14GetFirstObjectP7RwFrame", (void*));
EXT(void, ext_SetComponentAtomicAlpha,
    "_ZN8CVehicle23SetComponentAtomicAlphaEP8RpAtomici", (void*, int32));
EXT(void, ext_RwFrameUpdateObjects, "_Z20RwFrameUpdateObjectsP7RwFrame",
    (void*));
EXT(void, ext_RpClumpRender, "_Z13RpClumpRenderP7RpClump", (void*));
EXT(void*, ext_GetTaskJetPack, "_ZNK16CPedIntelligence14GetTaskJetPackEv",
    (const void*));
EXT(void, ext_RenderJetPack, "_ZN18CTaskSimpleJetPack13RenderJetPackEP4CPed",
    (void*, CPed*));
EXT(CVector, ext_MatrixTimesVector, "_ZmlRK7CMatrixRK7CVector",
    (const CMatrix&, const CVector&));
EXT(bool, ext_Blood, "_ZN13CLocalisation5BloodEv", ());
EXT(void, ext_VehicleAudioEvent,
    "_ZN21CAEVehicleAudioEntity13AddAudioEventEif",
    (void*, int32, float));
EXT(void*, ext_GetPad, "_ZN4CPad6GetPadEi", (int32));
EXT(void, ext_StartShake, "_ZN4CPad10StartShakeEshj",
    (void*, int16, uint8, uint32));
EXT(void, ext_AddPermanentShadow,
    "_ZN8CShadows18AddPermanentShadowEhP9RwTextureP7CVectorffffshhhfjf",
    (uint8, void*, CVector*, float, float, float, float, int16, uint8,
     uint8, uint8, float, uint32, float));
EXT(bool, ext_LeavesFootsteps, "_ZN14SurfaceInfos_c15LeavesFootstepsEj",
    (void*, uint32));
EXT(bool, ext_ProducesFootDust, "_ZN14SurfaceInfos_c16ProducesFootDustEj",
    (void*, uint32));
EXT(bool, ext_IsShallowWater, "_ZN14SurfaceInfos_c14IsShallowWaterEj",
    (void*, uint32));
EXT(bool, ext_CamNoRain, "_ZN10CCullZones9CamNoRainEv", ());
EXT(bool, ext_PlayerNoRain, "_ZN10CCullZones12PlayerNoRainEv", ());
EXT(bool, ext_GetIsOnScreen, "_ZN7CEntity13GetIsOnScreenEv", (CEntity*));
EXT(void, ext_FxPrtMultCtor, "_ZN11FxPrtMult_cC1Efffffff",
    (void*, float, float, float, float, float, float, float));
EXT(void, ext_AddParticle,
    "_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_cfffh",
    (void*, RwV3d*, RwV3d*, float, void*, float, float, float, uint8));
EXT(bool, ext_GetWaterLevel, "_ZN11CWaterLevel13GetWaterLevelEfffPfbP7CVector",
    (float, float, float, float*, bool, CVector*));
EXT(void, ext_TriggerFootSplash, "_ZN4Fx_c17TriggerFootSplashER7CVector",
    (void*, CVector&));
EXT(void, ext_PedAudioEvent,
    "_ZN17CAEPedAudioEntity13AddAudioEventEiffP9CPhysicalhij",
    (void*, int32, float, float, void*, uint8, int32, uint32));
EXT(void*, ext_GetSimplestActiveTask,
    "_ZNK12CTaskManager21GetSimplestActiveTaskEv", (const void*));
EXT(void, ext_DamageCalculatorCtor,
    "_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf11eWeaponType14ePedPieceTypesb",
    (void*, const CEntity*, float, eWeaponType, int32, bool));
EXT(void, ext_DamageCalculatorDtor,
    "_ZN28CPedDamageResponseCalculatorD1Ev", (void*));
EXT(void, ext_EventDamageCtor,
    "_ZN12CEventDamageC1EP7CEntityj11eWeaponType14ePedPieceTypeshbb",
    (void*, CEntity*, uint32, eWeaponType, int32, uint8, bool, bool));
EXT(void, ext_EventDamageDtor, "_ZN12CEventDamageD1Ev", (void*));
EXT(bool, ext_EventDamageAffectsPed,
    "_ZNK12CEventDamage10AffectsPedEP4CPed", (const void*, CPed*));
EXT(void, ext_ComputeDamageResponse,
    "_ZN28CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR18CPedDamageResponseb",
    (void*, CPed*, void*, bool));
EXT(void, ext_EventGroupAdd, "_ZN11CEventGroup3AddER6CEventb",
    (void*, void*, bool));
EXT(bool, ext_KnockDownPeds, "_ZN13CLocalisation13KnockDownPedsEv", ());
EXT(void, ext_VectorNormalise, "_ZN7CVector9NormaliseEv", (CVector*));
EXT(void*, ext_GetColModel, "_ZN7CEntity11GetColModelEv", (CEntity*));
EXT(void*, ext_RemoveBonnet,
    "_ZN11CAutomobile26RemoveBonnetInPedCollisionEv", (void*));
EXT(void, ext_ReportCrime, "_ZN6CCrime11ReportCrimeE10eCrimeTypeP7CEntityP4CPed",
    (int32, CEntity*, CPed*));
EXT(void*, ext_GetTaskUseGun, "_ZNK16CPedIntelligence13GetTaskUseGunEv",
    (const void*));
EXT(bool, ext_IsSteepSlope, "_ZN14SurfaceInfos_c12IsSteepSlopeEj",
    (void*, uint32));
EXT(bool, ext_IsSoftLanding, "_ZN14SurfaceInfos_c13IsSoftLandingEj",
    (void*, uint32));

EXT(void*, ext_GetTaskInAir, "_ZNK16CPedIntelligence12GetTaskInAirEv",
    (const void*));
EXT(void, ext_SwimApplyRollAndPitch,
    "_ZN15CTaskSimpleSwim17ApplyRollAndPitchEP4CPed", (void*, CPed*));
EXT(void, ext_JetPackApplyRollAndPitch,
    "_ZN18CTaskSimpleJetPack17ApplyRollAndPitchEP4CPed", (void*, CPed*));
EXT(void, ext_InAirApplyRollAndPitch,
    "_ZN16CTaskSimpleInAir17ApplyRollAndPitchEP4CPed", (void*, CPed*));
EXT(void, ext_PitchForSlope, "_ZN6CPedIK13PitchForSlopeEv", (void*));
EXT(void, ext_StoreShadowForPedObject,
    "_ZN8CShadows23StoreShadowForPedObjectEP7CEntityffffff",
    (CEntity*, float, float, float, float, float, float));
EXT(void, ext_DoShadowThisFrame,
    "_ZN22CRealTimeShadowManager17DoShadowThisFrameEP9CPhysical",
    (void*, CPhysical*));
EXT(void, ext_RwMatrixScale,
    "_Z13RwMatrixScaleP11RwMatrixTagPK5RwV3d15RwOpCombineType",
    (void*, const void*, int32));
EXT(bool, ext_FindWindModifier,
    "_ZN14CWindModifiers16FindWindModifierE7CVectorPfS1_",
    (CVector, float*, float*));
EXT(uint32, ext_GetUppercaseKey, "_ZN7CKeyGen15GetUppercaseKeyEPKc",
    (const char*));
EXT(void, ext_AddBlood, "_ZN4Fx_c8AddBloodER7CVectorS1_if",
    (void*, CVector&, CVector&, int32, float));
EXT(void, ext_AnimatePedColModelSkinnedWorld,
    "_ZN13CPedModelInfo30AnimatePedColModelSkinnedWorldEP7RpClump",
    (void*, void*));
EXT(CVector*, ext_FindPlayerSpeed, "_Z15FindPlayerSpeedi", (int32));
// EXT-INSERT-POINT

#undef EXT

// ---- external globals (mangled name = asm label) ----
#define EXTV(type, name, mangled) extern type name __asm__(mangled)

// CWorld::Players, stride 0x1D8, first field is the player ped
// (TERAMATI); layout otherwise BELUM TERBUKTI.
EXTV(uint8, ext_Players[], "_ZN6CWorld7PlayersE"); // 0xBDC738
EXTV(uint16, ext_AmmoForWeapon_OnStreet[], "AmmoForWeapon_OnStreet");
EXTV(uint8, ext_aPickUps[], "_ZN8CPickups8aPickUpsE"); // stride 0x24
EXTV(RpWorld*, ext_SceneWorld, "Scene"); // 0xC9B370, first field RpWorld*
EXTV(CPed*, ext_ConversationsPed, "_ZN25CPedToPlayerConversations6m_pPedE");
EXTV(void*, ext_vtable_PedAudio[], "_ZTV17CAEPedAudioEntity");
EXTV(void*, ext_vtable_TwinLoop[], "_ZTV22CAETwinLoopSoundEntity");
EXTV(void*, ext_vtable_PedWeaponAudio[], "_ZTV23CAEPedWeaponAudioEntity");
EXTV(void*, ext_vtable_AEAudio[], "_ZTV14CAEAudioEntity");
EXTV(void*, ext_vtable_EventAcqPedHate[], "_ZTV25CEventAcquaintancePedHate");
EXTV(uint8, ext_CheatsActive[], "_ZN6CCheat15m_aCheatsActiveE");
EXTV(uint8*, ext_PedPool, "_ZN6CPools11ms_pPedPoolE");
EXTV(uint8, ext_ScriptsForBrains[], "_ZN11CTheScripts16ScriptsForBrainsE");
EXTV(int32, ext_NumMiamiViceCops, "_ZN11CPopulation16NumMiamiViceCopsE");
EXTV(float, ext_SenseRangeOfMissionPeds,
     "_ZN16CPedIntelligence27ms_fSenseRangeOfMissionPedsE");
EXTV(void*, ext_ModelInfoPtrs[], "_ZN10CModelInfo16ms_modelInfoPtrsE");
EXTV(CPedStats*, ext_PedStatsArray, "_ZN9CPedStats13ms_apPedStatsE");
EXTV(int32, ext_ClumpOffset, "ClumpOffset");
EXTV(CEntity*, ext_pIgnoreEntity, "_ZN6CWorld13pIgnoreEntityE");
EXTV(uint8, ext_ThePaths[], "ThePaths");
EXTV(uint8, ext_g_surfaceInfos[], "g_surfaceInfos");
EXTV(bool, ext_bSlowMotionActive, "_ZN6CTimer17bSlowMotionActiveE");
EXTV(uint8, ext_mod_Buoyancy[], "mod_Buoyancy");
EXTV(uint8, ext_CurrentColours[],
     "_ZN10CTimeCycle16m_CurrentColoursE");
EXTV(uint8, ext_g_fx[], "g_fx");
EXTV(uint8, ext_AudioEngine[], "AudioEngine");
EXTV(uint8, ext_aStdBonePosisions[], "aStdBonePosisions");
EXTV(uint8, ext_g_fxMan[], "g_fxMan");
EXTV(int32, ext_currArea, "_ZN5CGame8currAreaE");
EXTV(uint32, ext_FrameCounter, "_ZN6CTimer14m_FrameCounterE");
EXTV(void*, ext_ms_modelInfoPtrs[],
     "_ZN10CModelInfo16ms_modelInfoPtrsE");
EXTV(uint8, ext_ms_groups[], "_ZN10CPedGroups9ms_groupsE");
EXTV(bool, ext_bForceProcessControl,
     "_ZN6CWorld20bForceProcessControlE");
EXTV(uint8, ext_TheCamera[], "TheCamera");
EXTV(void*, ext_gpBloodPoolTex, "gpBloodPoolTex");
EXTV(uint8, ext_ms_aInfoForModel[],
     "_ZN10CStreaming16ms_aInfoForModelE");
EXTV(uint8, ext_ms_apPedStats[], "_ZN9CPedStats13ms_apPedStatsE");
EXTV(uint8, ext_EventSoundQuietVTable[], "_ZTV16CEventSoundQuiet");
EXTV(bool, ext_bInfraredVision,
     "_ZN12CPostEffects17m_bInfraredVisionE");
EXTV(bool, ext_bNightVision, "_ZN12CPostEffects14m_bNightVisionE");
EXTV(void*, ext_AtomicRemoveAnimFromSkinCB,
     "_Z26AtomicRemoveAnimFromSkinCBP8RpAtomicPv");
EXTV(uint8, ext_XaxisIK[], "_ZN6CPedIK7XaxisIKE");
EXTV(void*, ext_pActiveScripts, "_ZN11CTheScripts14pActiveScriptsE");
EXTV(uint8, ext_CheatsActive[], "_ZN6CCheat15m_aCheatsActiveE");
EXTV(bool, ext_bSwipeTargetHeads, "_ZN10CPlayerPed17bSwipeTargetHeadsE");
EXTV(uint16, ext_CurrentScanCode, "_ZN6CWorld19ms_nCurrentScanCodeE");
EXTV(uint8, ext_RepeatSectors[], "_ZN6CWorld17ms_aRepeatSectorsE");
EXTV(int32, ext_TypeOfMirror, "_ZN8CMirrors12TypeOfMirrorE");
EXTV(bool, ext_bRenderingReflection, "_ZN8CMirrors20bRenderingReflectionE");
EXTV(uint8, ext_MobileSettings[], "_ZN14MobileSettings8settingsE");
EXTV(uint8, ext_WeaponPedsForPC[],
     "_ZN18CVisibilityPlugins18ms_weaponPedsForPCE");
EXTV(void*, ext_BloodPoolTex, "gpBloodPoolTex");
EXTV(void*, ext_ShadowPedTex, "gpShadowPedTex");
EXTV(void*, ext_SurfaceInfos, "g_surfaceInfos");
EXTV(float, ext_Rain, "_ZN8CWeather4RainE");
EXTV(int32, ext_currArea, "_ZN5CGame8currAreaE");
EXTV(uint8, ext_Fx[], "g_fx");
EXTV(bool, ext_bUsingAnimViewer, "g_bUsingAnimViewer");
EXTV(uint8, ext_ColModelPed2[], "_ZN14CTempColModels15ms_colModelPed2E");
EXTV(float, ext_DNBalanceParam,
     "_ZN25CCustomBuildingDNPipeline17m_fDNBalanceParamE");

EXTV(bool, ext_bSkipProcessThisFrame,
     "_ZN6CTimer21bSkipProcessThisFrameE");
EXTV(int32, ext_CurrentStoredValue,
     "_ZN10CTimeCycle20m_CurrentStoredValueE");
EXTV(float, ext_ShadowDisplacementX[],
     "_ZN10CTimeCycle22m_fShadowDisplacementXE");
EXTV(float, ext_ShadowDisplacementY[],
     "_ZN10CTimeCycle22m_fShadowDisplacementYE");
EXTV(float, ext_ShadowFrontX[], "_ZN10CTimeCycle15m_fShadowFrontXE");
EXTV(float, ext_ShadowFrontY[], "_ZN10CTimeCycle15m_fShadowFrontYE");
EXTV(float, ext_ShadowSideX[], "_ZN10CTimeCycle14m_fShadowSideXE");
EXTV(float, ext_ShadowSideY[], "_ZN10CTimeCycle14m_fShadowSideYE");
EXTV(float, ext_MaxDistancePedShadowsSqr, "MAX_DISTANCE_PED_SHADOWS_SQR");
EXTV(uint8, ext_RealTimeShadowMan[], "g_realTimeShadowMan");
EXTV(float, ext_Earthquake, "_ZN8CWeather10EarthquakeE");
// EXTV-INSERT-POINT

#undef EXTV

namespace {

// Raw field access into not-yet-reversed classes.
template <typename T>
T& fieldAt(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + offset);
}
template <typename T>
const T& fieldAt(const void* base, std::size_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + offset);
}

// IEEE half -> float (the original uses fcvt from half).
// Pool handle (generation | index << 8) for this ped; the
// original computes the index with a magic-multiply divide by
// the 0x9C8 pool stride (TERAMATI).
int32 pedPoolHandle(const CPed* ped) {
    uint8* pool = ext_PedPool;
    uint8* objects = fieldAt<uint8*>(pool, 0);
    uint8* poolFlags = fieldAt<uint8*>(pool, 8);
    int32 index = static_cast<int32>(
        (reinterpret_cast<const uint8*>(ped) - objects) / 0x9C8);
    return poolFlags[index] | (index << 8);
}

float halfToFloat(uint16 h) {
    uint32 sign = (h & 0x8000u) << 16;
    uint32 exp = (h >> 10) & 0x1F;
    uint32 frac = h & 0x3FF;
    uint32 bits;
    if (exp == 0) {
        if (frac == 0) {
            bits = sign;
        } else {
            // subnormal half -> normal float
            exp = 1;
            while (!(frac & 0x400)) { frac <<= 1; exp--; }
            frac &= 0x3FF;
            bits = sign | ((exp + 112) << 23) | (frac << 13);
        }
    } else if (exp == 31) {
        bits = sign | 0x7F800000u | (frac << 13);
    } else {
        bits = sign | ((exp + 112) << 23) | (frac << 13);
    }
    float f;
    std::memcpy(&f, &bits, 4);
    return f;
}

// Position the way the original inlines GetPosition():
// matrix translation when allocated, else simple transform.
CVector positionOf(const CEntity& e) {
    return e.m_pMat ? CVector(e.m_pMat->tx, e.m_pMat->ty, e.m_pMat->tz)
                    : e.m_transform.m_translate;
}

} // namespace

// CPed statics (.data initial values TERAMATI).
uint16 CPed::m_sGunFlashBlendStart = 10000; // 0x88BDF8
uint16 CPed::m_sGunFlashBlendOutRate = 10;  // 0x88BDFA
int32 CPed::nCloseBlockedLosWaitTime = 1500; // 0x88BDF0
int32 CPed::nFarBlockedLosWaitTime = 3000;   // 0x88BDF4

// ---- CPed ----

// 0x3C5E2C
bool CPed::PedIsReadyForConversation(bool checkPlayer) {
    // byte 0x585 bit0 = flags word0 bit8 bInVehicle
    if (m_nPedFlags.bInVehicle)
        return false;
    if (ext_GetTaskFighting(m_pPedIntelligence))
        return false;
    if (checkPlayer) {
        CPed* player = ext_FindPlayerPed(-1);
        // player->m_pPlayerData->m_Wanted->m_WantedLevel (+0x2C
        // in CWanted, DWARF eWantedLevel) must be 0
        if (fieldAt<int32>(player->m_pPlayerData->m_Wanted, 0x2C))
            return false;
    }
    if (m_eMoveState >= PEDMOVE_WALK && m_eMoveState <= PEDMOVE_SPRINT)
        return false;
    if (CharCreatedBy == 2)
        return true;
    if (ext_FindTaskByType(m_pPedIntelligence, 0x4B4))
        return false;
    // m_pPedIntelligence->m_eventGroup.GetEventOfType(0x13)
    if (ext_EventGroupGetEventOfType(m_pPedIntelligence->m_eventGroup,
                                     0x13))
        return false;
    return true;
}

// 0x3C7F24
bool CPed::PedIsInvolvedInConversation() {
    return ext_ConversationsPed == this;
}

// 0x3E4A60. Quirk TERAMATI: ignores `this`, always checks the
// player ped (CWorld::Players[0]).
bool CPed::PedCanPickUpPickUp() {
    CPed* player = *reinterpret_cast<CPed**>(ext_Players);
    if (ext_FindTaskByType(player->m_pPedIntelligence, 0x2BD))
        return false;
    return ext_FindTaskByType(player->m_pPedIntelligence, 0x640) ==
           nullptr;
}

// 0x3E8A00
void CPed::CreateDeadPedMoney() {
    if (!ext_StealFromDeadPed())
        return;
    // Ped types 6, 18, 19 never drop money (bitmask 0xC0040).
    if (m_nPedType >= 0 && m_nPedType <= 0x13 &&
        ((0xC0040u >> m_nPedType) & 1u))
        return;
    if (CharCreatedBy == 2 && !m_nPedFlags.bHasAlreadyBeenRecorded)
        return;
    if (m_nPedFlags.bInVehicle)
        return;
    if (m_MoneyCarried < 10)
        return;
    ext_CreateSomeMoney(positionOf(*this), m_MoneyCarried);
    m_MoneyCarried = 0;
}

// 0x3E8BD8
void CPed::CreateDeadPedWeaponPickups() {
    if (m_nPedFlags.bInVehicle ||
        m_nPedFlags.bDoesntDropWeaponsWhenDead)
        return;
    for (int32 i = 0; i < 13; i++) {
        CWeapon& weapon = m_WeaponSlots[i];
        if (weapon.m_eWeaponType == WEAPONTYPE_UNARMED ||
            weapon.m_eWeaponType == WEAPONTYPE_DETONATOR)
            continue;
        if (weapon.m_nAmmoTotal == 0 && !ext_WeaponIsTypeMelee(&weapon))
            continue;
        CVector pos = positionOf(*this);
        float x, y, z;
        ext_CreatePickupCoorsCloseToCoors(pos.x, pos.y, pos.z, &x, &y,
                                          &z);
        z += 0.3f;
        int32 ammo = weapon.m_nAmmoTotal;
        int32 streetAmmo =
            ext_AmmoForWeapon_OnStreet[weapon.m_eWeaponType] >> 1;
        if (ammo >= streetAmmo)
            ammo = streetAmmo;
        // modelId at CWeaponInfo+0xC (DWARF m_modelId)
        int32 modelId = fieldAt<int32>(
            ext_GetWeaponInfo(weapon.m_eWeaponType, 1), 0xC);
        bool merged = false;
        for (int32 j = 0; j < 0x26B; j++) {
            uint8* pickup = ext_aPickUps + j * 0x24;
            // +0x20 pickup type, +0x1C modelId (names BELUM
            // TERBUKTI); only type 4 with same model merges.
            if (pickup[0x20] != 4)
                continue;
            if (fieldAt<uint16>(pickup, 0x1C) != modelId)
                continue;
            // Compressed coors at +0x14/+0x16 (int16) and +0x18
            // (half), scaled by 0.125 (TERAMATI).
            float dx = 0.125f * fieldAt<int16>(pickup, 0x14) - x;
            float dy = 0.125f * fieldAt<int16>(pickup, 0x16) - y;
            float dz = z - 0.125f * halfToFloat(fieldAt<uint16>(pickup, 0x18));
            if (std::sqrt(dx * dx + dy * dy + dz * dz) < 5.5f) {
                fieldAt<int32>(pickup, 0xC) += ammo;
                merged = true;
                break;
            }
        }
        if (merged)
            continue;
        // The original recomputes ammo/modelId (second
        // GetWeaponInfo call TERAMATI) before generating.
        ammo = weapon.m_nAmmoTotal;
        streetAmmo = ext_AmmoForWeapon_OnStreet[weapon.m_eWeaponType] >> 1;
        if (ammo >= streetAmmo)
            ammo = streetAmmo;
        modelId = fieldAt<int32>(
            ext_GetWeaponInfo(weapon.m_eWeaponType, 1), 0xC);
        ext_GenerateNewOne(CVector(x, y, z), modelId,
                           m_nPedFlags.bDeathPickupsPersist ? 0x16 : 4,
                           ammo, 0, false, nullptr);
    }
    ClearWeapons();
}

// 0x3E8E20
void CPed::CreateDeadPedPickupCoors(float* x, float* y, float* z) {
    CVector pos = positionOf(*this);
    ext_CreatePickupCoorsCloseToCoors(pos.x, pos.y, pos.z, x, y, z);
}

// 0x4F5B14
bool CPed::SetupLighting() {
    ext_ActivateDirectional();
    ext_SetFxEnvMapLightMult(1.0f);
    if (m_nPhysicalFlags.bRenderScorched) {
        ext_WorldReplaceScorched(ext_SceneWorld, 0.18f);
        return false;
    }
    CVector pos = positionOf(*this);
    m_lightingFromPointLights = 0.0f;
    float mult = ext_GenerateLights(&pos, &m_lightingFromPointLights,
                                    this);
    mult *= 0.05f + 0.95f * GetLightingFromCol(true);
    ext_SetFxEnvMapLightMult(mult);
    ext_SetLightColours(mult);
    return true;
}

// 0x4F5BEC. The bool argument is ignored (TERAMATI).
void CPed::RemoveLighting(bool) {
    if (!m_nPhysicalFlags.bRenderScorched)
        ext_RemoveLights();
    ext_SetAmbientColours();
    ext_DeActivateDirectional();
}

// 0x5392F4, empty in the original.
void CPed::FinishJumpCB(CAnimBlendAssociation*, void*) {}

// 0x5772C0. The malloc/memcpy/free dance is the original's
// (TERAMATI), reproduced as-is.
bool CPed::Save() {
    alignas(8) uint8 saveStruct[0x1A4]; // CPedSaveStructure
    ext_PedSaveConstruct(saveStruct, this);
    int32* size = static_cast<int32*>(std::malloc(4));
    *size = 0x1A4;
    ext_SaveDataToWorkBuffer(size, 4);
    std::free(size);
    uint8* buffer = static_cast<uint8*>(std::malloc(0x1A4));
    std::memcpy(buffer, saveStruct, 0x1A4);
    ext_SaveDataToWorkBuffer(buffer, 0x1A4);
    std::free(buffer);
    return true;
}

// 0x577344. The stored size is read and ignored (TERAMATI).
bool CPed::Load() {
    int32 size;
    ext_LoadDataFromWorkBuffer(&size, 4);
    alignas(8) uint8 saveStruct[0x1A4];
    ext_LoadDataFromWorkBuffer(saveStruct, 0x1A4);
    ext_PedSaveExtract(saveStruct, this);
    return true;
}

// 0x594D1C (C1/C2). Sub-object construction order and the
// flag-mask operations are the original's (TERAMATI): the
// audio entities' ctors are inlined (vptr stores + field
// zeroes), CPedFlags is only masked, never zeroed.
CPed::CPed(uint32 pedType) {
    // m_PedAudioEntity inlined ctor (+ twin-loop subobject at
    // +0xD0 with its own vptr).
    m_PedAudioEntity.vptr = &ext_vtable_PedAudio[2];
    fieldAt<void*>(m_PedAudioEntity.bytes, 0xD0 - 0x8) =
        &ext_vtable_TwinLoop[2];
    std::memset(m_PedAudioEntity.bytes + (0x90 - 0x8), 0, 1);
    fieldAt<void*>(m_PedAudioEntity.bytes, 0xA8 - 0x8) = nullptr;
    fieldAt<void*>(m_PedAudioEntity.bytes, 0xB8 - 0x8) = nullptr;
    fieldAt<void*>(m_PedAudioEntity.bytes, 0xC8 - 0x8) = nullptr;
    fieldAt<void*>(m_PedAudioEntity.bytes, 0xF0 - 0x8) = nullptr;
    fieldAt<uint16>(m_PedAudioEntity.bytes, 0x170 - 0x8) = 0;
    fieldAt<uint64>(m_PedAudioEntity.bytes, 0x188 - 0x8) = 0;
    fieldAt<void*>(m_PedAudioEntity.bytes, 0x20 - 0x8) = nullptr;
    // m_PedSpeechAudioEntity ctor (out of line).
    ext_PedSpeechCtor(&m_PedSpeechAudioEntity);
    // m_PedWeaponAudioEntity inlined ctor.
    m_PedWeaponAudioEntity.vptr = &ext_vtable_PedWeaponAudio[2];
    fieldAt<void*>(m_PedWeaponAudioEntity.bytes, 0x20 - 0x8) = nullptr;
    fieldAt<uint8>(m_PedWeaponAudioEntity.bytes, 0x90 - 0x8) = 0;
    fieldAt<uint16>(m_PedWeaponAudioEntity.bytes, 0x91 - 0x8) = 0;
    fieldAt<uint64>(m_PedWeaponAudioEntity.bytes, 0x98 - 0x8) = 0;
    fieldAt<uint64>(m_PedWeaponAudioEntity.bytes, 0xA8 - 0x8) = 0;
    m_PedWeaponAudioEntity.m_bInitialised = 0;
    m_PedWeaponAudioEntity.m_pParentPed = nullptr;

    m_extractedVelocity = CVector2D(0.0f, 0.0f);
    m_acquaintances.m_nAcquaintances[3] = 0;
    m_acquaintances.m_nAcquaintances[4] = 0;
    ext_PedIKCtor(&m_ik, this);

    m_nHealth = 100.0f;
    m_nMaxHealth = 100.0f;
    CharCreatedBy = 1;
    // bPedPhysics | bUsesCollisionRecords
    fieldAt<uint32>(this, 0x64) |= 0x10000010u;
    m_info.nType = 3; // ped
    m_nPedType = static_cast<int32>(pedType);
    m_nArmour = 0.0f;
    m_pMyVehicle = nullptr;
    m_nAntiSpazTimer = 0;
    m_eMoveStateAnim = PEDMOVE_NONE;
    m_vecCurrentVelocity = CVector2D(0.0f, 0.0f);
    m_fCurrentHeading = 0.0f;
    m_fDesiredHeading = 0.0f;
    m_fHeadingChangeRate = 15.0f;
    m_fHeadingChangeRateAccel = 0.1f;
    m_nUnconsciousTimer = 0;
    m_nLookTimer = 0;
    m_vecGroundNormal = CVector(0.0f, 0.0f, 1.0f);
    m_vecGroundOffset = CVector(0.0f, 0.0f, 0.0f);
    m_pGroundPhysical = nullptr;
    m_nShootRate = 40;
    m_pAccident = nullptr;
    m_pAttachToEntity = nullptr;
    m_nPedState = PED_IDLE;
    m_eMoveState = PEDMOVE_STILL;
    m_fHitHeadHeight = 99999.9921875f; // bits 0x47C34FFF
    m_fMass = 70.0f;
    m_fTurnMass = 100.0f;
    m_fAirResistance = 0.0057142856530845165f; // bits 0x3BBB3EE7
    m_fElasticity = 0.05f;
    m_nLimbRemoveIndex = -1;
    m_pFire = nullptr;
    FireDamageMultiplier = 1.0f;
    m_pEntLookEntity = nullptr;
    m_fLookHeading = 0.0f;
    m_pEntityStandingOn = nullptr;
    m_pEntLockOnTarget = nullptr;
    m_pEntMagnetizeTarget = nullptr;

    // CPedFlags: exact mask operations of the original on the
    // uninitialised words (TERAMATI). Net assignments:
    // bRenderPedInCar=1, bUpdateAnimHeading=(rand()&3)==0,
    // bAllowMedicsToReviveMe=1, word1 bits 4/9/10 set,
    // bCanExitCar=1, bHasBulletProofVest=1, word3 bit17 set;
    // most other low bits cleared, some preserved.
    uint32* flags = reinterpret_cast<uint32*>(&m_nPedFlags);
    uint64 w01 = (static_cast<uint64>(flags[1]) << 32) | flags[0];
    w01 = (w01 & 0xFFFFFFFFFFFE0000ull) | 0x2000ull;
    flags[0] = static_cast<uint32>(w01);
    flags[1] = static_cast<uint32>(w01 >> 32);
    int32 r = std::rand();
    w01 = (static_cast<uint64>(flags[1]) << 32) | flags[0];
    uint64 w23 = (static_cast<uint64>(flags[3]) << 32) | flags[2];
    w01 = (w01 & 0x1FFFFull) | ((r & 3) == 0 ? (1ull << 17) : 0) |
          0x0610000080000000ull;
    w23 = (w23 & 0xFFE0002020000000ull) | 0x0002000104000000ull;
    flags[0] = static_cast<uint32>(w01);
    flags[1] = static_cast<uint32>(w01 >> 32);
    flags[2] = static_cast<uint32>(w23);
    flags[3] = static_cast<uint32>(w23 >> 32);

    ext_PedWeaponAudioInitialise(&m_PedWeaponAudioEntity, this);
    ext_PedAudioInitialise(&m_PedAudioEntity, this);

    const CAcquaintance* acquaintances =
        ext_GetPedTypeAcquaintances(m_nPedType);
    m_acquaintances = *acquaintances;

    m_eStoredWeapon = WEAPONTYPE_UNIDENTIFIED;
    m_eDelayedWeapon = WEAPONTYPE_UNIDENTIFIED;
    m_nCurrentWeapon = 0;
    std::memset(m_WeaponSlots, 0, sizeof(m_WeaponSlots));
    m_nWeaponSkill = 1;
    m_nExtraMeleeCombo = 4;
    m_nExtraMeleeComboFlags = 0;
    GiveWeapon(WEAPONTYPE_UNARMED, 0, false);

    m_nShootingAccuracy = 60;
    LastDamagedWeaponType = -1;
    pLastDamageEntity = nullptr;
    LastDamagedTime = 0;
    m_pAttachToEntity = nullptr;
    m_nOriginalWeaponAmmo = 0;
    m_storedCollPoly.bValidPolyStored = false;
    m_distTravelledSinceLastHeightCheck = 0.0f;
    m_MoneyCarried = 0;
    BleedingFrames = 0;
    DontUseSmallerRemovalRange = 0;
    m_pMyAccidentVehicle = nullptr;
    m_nGunFlashBlendAmount = 0;
    m_nGunFlashBlendOutRate = 0;
    m_nGunFlashBlendAmount2 = 0;
    m_nGunFlashBlendOutRate2 = 0;
    m_pGogglesClump = nullptr;
    m_pbGogglesEffect = nullptr;
    m_pWeaponClump = nullptr;
    m_pWeaponFlashFrame = nullptr;
    WeaponModelInHand = -1;
    m_pCoverPoint = nullptr;
    m_pLastEntryExit = nullptr;
    LastTalkSfx = static_cast<uint32>(-1);

    m_pPedIntelligence = static_cast<CPedIntelligence*>(
        ext_PedIntelligenceNew(0x440));
    ext_PedIntelligenceCtor(m_pPedIntelligence, this);
    m_pPlayerData = nullptr;

    if (m_nPedType >= 2) {
        void* task = ext_TaskNew(0x30);
        ext_TaskComplexFacialCtor(task);
        ext_TaskManagerSetTaskSecondary(
            m_pPedIntelligence->m_taskManager, task, 3);
    }
    {
        void* task = ext_TaskNew(0x28);
        ext_TaskSimpleStandStillCtor(task, 0, false, false, 8.0f);
        ext_TaskManagerSetTask(m_pPedIntelligence->m_taskManager,
                               task, 4, false);
    }

    m_wobble = 0.0f;
    fRemoveRangeMultiplier = 1.0f;
    StreamedScriptBrainToLoad = -1;
    ext_UpdatePedCount(this, 0);

    // bHasBeenRendered=0, bWantedByPolice=0 (exact masks).
    w23 = (static_cast<uint64>(flags[3]) << 32) | flags[2];
    w23 &= 0xFFDFFFFFDFFFFFFFull;
    flags[2] = static_cast<uint32>(w23);
    flags[3] = static_cast<uint32>(w23 >> 32);

    if (ext_CheatsActive[0x16] && m_nPedType >= 2) {
        ext_AcquaintanceSetAs(&m_acquaintances, 4, ext_GetPedFlag(0));
        alignas(8) uint8 event[0x20]; // CEventAcquaintancePedHate
        ext_EventAcquaintancePedCtor(event, ext_FindPlayerPed(-1));
        fieldAt<void*>(event, 0) = &ext_vtable_EventAcqPedHate[2];
        fieldAt<int16>(event, 0xE) = 1000;
        ext_EventGroupAdd(m_pPedIntelligence->m_eventGroup, event,
                          false);
        ext_EventAcquaintancePedDtor(event);
    }
}

// 0x59525C. The bool argument is ignored (TERAMATI).
int32 CPed::GiveWeapon(eWeaponType weaponType, uint32 ammo, bool) {
    int32 slot = fieldAt<int32>(ext_GetWeaponInfo(weaponType, 1),
                                0x14); // m_nWeaponSlot
    if (slot == -1)
        return 0;
    CWeapon& weapon = m_WeaponSlots[slot];
    if (weapon.m_eWeaponType == weaponType) {
        if (slot == 10)
            return 10;
        int32 total = weapon.m_nAmmoTotal + static_cast<int32>(ammo);
        weapon.m_nAmmoTotal = total < 99999 ? total : 99999;
        ext_WeaponReload(&weapon, this);
        if (weapon.m_eState == WEAPONSTATE_OUT_OF_AMMO &&
            weapon.m_nAmmoTotal >= 1)
            weapon.m_eState = WEAPONSTATE_READY;
    } else {
        if (weapon.m_eWeaponType != WEAPONTYPE_UNARMED) {
            if (slot >= 3 && slot <= 5)
                ammo += static_cast<uint32>(weapon.m_nAmmoTotal);
            RemoveWeaponModel(fieldAt<int32>(
                ext_GetWeaponInfo(weapon.m_eWeaponType, 1), 0xC));
            int32 newSlot = fieldAt<int32>(
                ext_GetWeaponInfo(weaponType, 1), 0x14);
            int32 gogglesSlot = fieldAt<int32>(
                ext_GetWeaponInfo(WEAPONTYPE_INFRARED, 1), 0x14);
            if (newSlot == gogglesSlot)
                RemoveGogglesModel();
            ext_WeaponShutdown(&weapon);
        }
        ext_WeaponInitialise(&weapon, weaponType,
                             static_cast<int32>(ammo), this);
        if (slot == m_nCurrentWeapon && !m_nPedFlags.bInVehicle) {
            AddWeaponModel(fieldAt<int32>(
                ext_GetWeaponInfo(
                    m_WeaponSlots[m_nCurrentWeapon].m_eWeaponType, 1),
                0xC));
        }
    }
    if (weapon.m_eState != WEAPONSTATE_OUT_OF_AMMO)
        weapon.m_eState = WEAPONSTATE_READY;
    return slot;
}

// 0x595400
bool CPed::IsPlayer() const {
    return m_nPedType == 0 || m_nPedType == 1;
}

// 0x59541C (D1/D2; D0 0x5956B0 is compiler-generated).
CPed::~CPed() {
    if (m_nPedFlags.bWaitingForScriptBrainToLoad) {
        int32 index = StreamedScriptBrainToLoad;
        int32 model = fieldAt<int16>(ext_ScriptsForBrains,
                                     index * 0x14) +
                      0x6676;
        ext_SetMissionDoesntRequireModel(model);
        m_nPedFlags.bWaitingForScriptBrainToLoad = 0;
        ext_RemoveFromWaitingBrain(
            this, static_cast<int16>(StreamedScriptBrainToLoad));
        StreamedScriptBrainToLoad = -1;
    }
    ext_WorldRemove(this);
    // Pool handle: flags[index] | index<<8 (pool layout +0
    // objects, +8 flags; element stride 0x9C8 TERAMATI).
    {
        uint8* pool = ext_PedPool;
        uint8* objects = fieldAt<uint8*>(pool, 0);
        uint8* poolFlags = fieldAt<uint8*>(pool, 8);
        int32 index = static_cast<int32>(
            (reinterpret_cast<uint8*>(this) - objects) / 0x9C8);
        int32 handle = poolFlags[index] | (index << 8);
        ext_ClearBlipForEntity(2, handle);
    }
    ext_RemoveConversationForPed(this);
    if (m_pMyVehicle)
        reinterpret_cast<CEntity*>(m_pMyVehicle)->CleanUpOldReference(
            reinterpret_cast<CEntity**>(&m_pMyVehicle));
    m_pMyVehicle = nullptr;
    if (m_pFire)
        ext_FireExtinguish(m_pFire);
    if (m_pCoverPoint) {
        ext_ReleaseCoverPointForPed(m_pCoverPoint, this);
        m_pCoverPoint = nullptr;
    }
    ClearWeapons();
    if (m_nPedFlags.bMiamiViceCop)
        ext_NumMiamiViceCops--;
    ext_UpdatePedCount(this, 1);
    ext_PedSpeechTerminate(&m_PedSpeechAudioEntity);
    ext_PedWeaponAudioTerminate(&m_PedWeaponAudioEntity);
    ext_PedAudioTerminate(&m_PedAudioEntity);
    if (m_pPedIntelligence) {
        ext_PedIntelligenceDtor(m_pPedIntelligence);
        ext_PedIntelligenceDelete(m_pPedIntelligence);
    }
    if (m_pEntLookEntity)
        m_pEntLookEntity->CleanUpOldReference(&m_pEntLookEntity);
    // Inlined audio sub-object dtors (vptr downgrades +
    // CAESound dtors at +0x10 in each, twin-loop at +0xD0 in
    // m_PedAudioEntity), TERAMATI.
    m_PedWeaponAudioEntity.vptr = &ext_vtable_AEAudio[2];
    ext_AESoundDtor(reinterpret_cast<uint8*>(&m_PedWeaponAudioEntity) +
                    0x10);
    m_PedSpeechAudioEntity.vptr = &ext_vtable_AEAudio[2];
    ext_AESoundDtor(reinterpret_cast<uint8*>(&m_PedSpeechAudioEntity) +
                    0x10);
    m_PedAudioEntity.vptr = &ext_vtable_PedAudio[2];
    ext_TwinLoopDtor(reinterpret_cast<uint8*>(&m_PedAudioEntity) +
                     0xD0);
    m_PedAudioEntity.vptr = &ext_vtable_AEAudio[2];
    ext_AESoundDtor(reinterpret_cast<uint8*>(&m_PedAudioEntity) +
                    0x10);
    // ~CPhysical runs implicitly.
}

// 0x5955D4
void CPed::ReleaseCoverPoint() {
    if (m_pCoverPoint) {
        ext_ReleaseCoverPointForPed(m_pCoverPoint, this);
        m_pCoverPoint = nullptr;
    }
}

// 0x595604
void CPed::ClearWeapons() {
    RemoveWeaponModel(-1);
    RemoveGogglesModel();
    for (int32 i = 0; i < 13; i++)
        ext_WeaponShutdown(&m_WeaponSlots[i]);
    int32 slot = fieldAt<int32>(
        ext_GetWeaponInfo(WEAPONTYPE_UNARMED, 1), 0x14);
    SetCurrentWeapon(slot);
}

// 0x5956AC, empty in the original.
void CPed::UpdateStatLeavingVehicle() {}

namespace {
// CPool<CPed> layout touched here: +0 objects, +8 flags
// (uint8 per slot, 0x80 = free), +0x10 size, +0x14 free
// index; element stride 0x9C8 (all TERAMATI).
uint8* pedPool() { return ext_PedPool; }
int32 pedPoolIndex(void* ptr) {
    uint8* objects = fieldAt<uint8*>(pedPool(), 0);
    return static_cast<int32>(
        (static_cast<uint8*>(ptr) - objects) / 0x9C8);
}
} // namespace

// 0x59571C. Size argument ignored; pool slot freed.
void CPed::operator delete(void* ptr) {
    int32 index = pedPoolIndex(ptr);
    fieldAt<uint8*>(pedPool(), 8)[index] |= 0x80;
    int32& freeIndex = fieldAt<int32>(pedPool(), 0x14);
    if (freeIndex > index)
        freeIndex = index;
}

// 0x59576C. Size ignored; first free pool slot from the free
// index, wrapping once; nullptr when the pool is full. The
// slot's flag low bits are bumped as a generation counter
// (TERAMATI).
void* CPed::operator new(std::size_t) {
    uint8* pool = pedPool();
    int32 size = fieldAt<int32>(pool, 0x10);
    int32& freeIndex = fieldAt<int32>(pool, 0x14);
    uint8* poolFlags = fieldAt<uint8*>(pool, 8);
    bool wrapped = false;
    for (;;) {
        int32 index = freeIndex + 1;
        if (index == size) {
            index = 0;
            if (wrapped)
                return nullptr;
            wrapped = true;
        }
        freeIndex = index;
        int8 flag = static_cast<int8>(poolFlags[index]);
        if (flag < 0) {
            poolFlags[index] = static_cast<uint8>(flag & 0x7F);
            uint8 generation = poolFlags[freeIndex];
            poolFlags[freeIndex] = static_cast<uint8>(
                (generation & 0x80) | ((generation + 1) & 0x7F));
            uint8* objects = fieldAt<uint8*>(pool, 0);
            return objects + freeIndex * 0x9C8;
        }
    }
}

// 0x5957F0. Placement at a pool handle (index<<8 | generation).
void* CPed::operator new(std::size_t, int handle) {
    uint8* pool = pedPool();
    int32 index = (handle >> 8) & 0xFFFFFF;
    uint8* poolFlags = fieldAt<uint8*>(pool, 8);
    poolFlags[index] &= 0x7F;
    poolFlags[index] = static_cast<uint8>(
        (poolFlags[index] & 0x80) | (handle & 0x7F));
    int32& freeIndex = fieldAt<int32>(pool, 0x14);
    int32 scan = 0;
    for (;;) {
        freeIndex = scan;
        int8 flag = static_cast<int8>(poolFlags[scan]);
        scan++;
        if (flag < 0)
            break;
    }
    uint8* objects = fieldAt<uint8*>(pool, 0);
    return objects + index * 0x9C8;
}

// 0x595848, identical to operator delete(void*) (TERAMATI).
void CPed::operator delete(void* ptr, int) {
    int32 index = pedPoolIndex(ptr);
    fieldAt<uint8*>(pedPool(), 8)[index] |= 0x80;
    int32& freeIndex = fieldAt<int32>(pedPool(), 0x14);
    if (freeIndex > index)
        freeIndex = index;
}

// 0x595898
void CPed::Initialise() {
    ext_PedTypeInitialise();
    ext_SetAnimOffsetForEnterOrExitVehicle();
}

namespace {
// Decision-maker choice shared by SetCharCreatedBy /
// SetPedDefaultDecisionMaker / SetModelIndex (inlined in the
// original at each site, TERAMATI).
void setDefaultDecisionMaker(CPed* ped) {
    int32 type;
    if (ped->m_nPedType <= 1)
        type = -2;
    else if (ped->CharCreatedBy == 2)
        type = -1;
    else
        type = ped->m_pPedStats->m_iDefaultDecisionMaker;
    ext_SetPedDecisionMakerType(ped->m_pPedIntelligence, type);
}
} // namespace

// 0x5958AC
void CPed::SetCharCreatedBy(uint8 createdBy) {
    CharCreatedBy = createdBy;
    setDefaultDecisionMaker(this);
    if (CharCreatedBy == 2) {
        float range = ext_SenseRangeOfMissionPeds;
        ext_SetSeeingRange(m_pPedIntelligence, range);
        ext_SetHearingRange(m_pPedIntelligence, range);
        if (m_nPedType >= 2)
            fieldAt<void*>(m_pPedIntelligence, 0x170) = nullptr;
    }
}

// 0x595954
void CPed::SetPedDefaultDecisionMaker() {
    setDefaultDecisionMaker(this);
}

// 0x595998
void CPed::SetModelIndex(uint32 index) {
    m_nFlags.bIsVisible = 1;
    CEntity::SetModelIndex(index);
    RpClump* clump = reinterpret_cast<RpClump*>(m_pRwObject);
    ext_RpAnimBlendClumpInit(clump);
    ext_RpAnimBlendClumpFillFrameArray(clump, m_aPedFrames);
    void* modelInfo = ext_ModelInfoPtrs[m_nModelIndex];
    int32 statsIndex = fieldAt<int32>(modelInfo, 0x58);
    m_pPedStats = ext_PedStatsArray + statsIndex;
    m_fHeadingChangeRate = m_pPedStats->m_fMaxHeadingChange;
    setDefaultDecisionMaker(this);
    if (ext_IsPedInGroup(m_nModelIndex, 1) ||
        ext_IsPedInGroup(m_nModelIndex, 6))
        m_MoneyCarried = static_cast<uint16>(std::rand() % 50 + 20);
    else
        m_MoneyCarried = static_cast<uint16>(std::rand() % 25);
    if (static_cast<int32>((std::rand() & 0xFFFF) *
                           1.52587890625e-05f * 100.0f) <= 2)
        m_MoneyCarried = 400;
    m_motionAnimGroup =
        static_cast<AssocGroupId>(fieldAt<int32>(modelInfo, 0x50));
    ext_AddAnimation(clump, m_motionAnimGroup,
                     static_cast<AnimationId>(3)); // ANIM_STD_IDLE
    if ((m_nPedState | 8) == 0x3A || m_nPedFlags.bIsDucking)
        m_ik.m_flags |= 2;
    void* clumpData = fieldAt<void*>(
        reinterpret_cast<uint8*>(m_pRwObject), ext_ClumpOffset);
    fieldAt<void*>(clumpData, 0x18) = &m_extractedVelocity;
    if (!fieldAt<void*>(modelInfo, 0x60))
        ext_CreateHitColModelSkinned(modelInfo, clump);
    UpdateRpHAnim();
}

// 0x595B68
void CPed::SetPedStats(ePedStats stats) {
    m_pPedStats = ext_PedStatsArray + stats;
}

// 0x595B88
bool CPed::CanUseTorsoWhenLooking() {
    if ((m_nPedState | 8) == 0x3A)
        return false;
    return !m_nPedFlags.bIsDucking;
}

// 0x595BB0, empty in the original.
void CPed::Update() {}

// 0x595BB4
void CPed::DeleteRwObject() { CEntity::DeleteRwObject(); }

// 0x595BB8
bool CPed::CanSeeEntity(CEntity* entity, float fov) {
    CVector entPos = positionOf(*entity);
    CVector pos = positionOf(*this);
    float angle = CGeneral::GetAngleBetweenPoints(entPos.x, entPos.y,
                                                  pos.x, pos.y) *
                  3.1415927410125732f / 180.0f;
    const float twoPi = 6.2831854820251465f;
    if (angle > twoPi)
        angle -= twoPi;
    else if (angle < 0.0f)
        angle += twoPi;
    float heading = m_fCurrentHeading;
    if (heading > twoPi)
        heading -= twoPi;
    else if (heading < 0.0f)
        heading += twoPi;
    float diff = std::fabs(angle - heading);
    return diff < fov || diff > twoPi - fov;
}

// 0x595CA4
bool CPed::PositionPedOutOfCollision(int32 door, CVehicle* vehicle,
                                     bool usePathNode) {
    if (!vehicle)
        vehicle = m_pMyVehicle;
    if (!vehicle)
        return false;
    if (m_nPedFlags.bDonePositionOutOfCollision)
        return true;
    CEntity* vehEntity = reinterpret_cast<CEntity*>(vehicle);
    void* colModel = ext_GetColModel(vehEntity);
    CVector vehPos = positionOf(*vehEntity);
    CVector pedPos = positionOf(*this);
    CVector pos = pedPos;
    uint64 savedFlags = fieldAt<uint64>(this, 0x28);
    ext_pIgnoreEntity = vehEntity;
    m_nFlags.bUsesCollision = 0;
    m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
    m_vecTurnSpeed.x = 0.0f;
    m_nPhysicalFlags.bHalfSpeedCollision = 1;

    auto setPos = [this](const CVector& p) {
        if (m_pMat) {
            m_pMat->tx = p.x;
            m_pMat->ty = p.y;
            m_pMat->tz = p.z;
        } else {
            m_transform.m_translate = p;
        }
    };
    auto tryPos = [&](const CVector& p) {
        pos = p;
        setPos(pos);
        if (CheckCollision())
            return false;
        return ext_GetIsLineOfSightClear(vehPos, pos, true, false,
                                         false, false, true, false,
                                         false);
    };
    // Vehicle type field at +0x734 (name BELUM TERBUKTI).
    int32 vehType = fieldAt<int32>(vehicle, 0x734);

    bool ok = false;
    if (ext_VehicleIsOnItsSide(vehicle) && vehType != 9) {
        // On the roof: z = vehZ + colMax.x + 1 (TERAMATI,
        // max.x not max.z).
        ok = tryPos(CVector(vehPos.x, vehPos.y,
                            vehPos.z + fieldAt<float>(colModel, 0xC) +
                                1.0f));
    } else if (door != 0) {
        ok = tryPos(ext_GetPositionToOpenCarDoor(vehicle, door));
        if (!ok && (door | 1) == 11 && vehType == 9)
            ok = tryPos(ext_GetPositionToOpenCarDoor(
                vehicle, door == 11 ? 9 : 8));
    }

    // Side offset from the vehicle bounding box (min at +0,
    // max at +0xC in CColModel). Vehicle matrix is dereferenced
    // unchecked, as in the original.
    const CMatrix& vehMat = *vehEntity->m_pMat;
    float colMinX = fieldAt<float>(colModel, 0x0);
    float colMinY = fieldAt<float>(colModel, 0x4);
    float colMinZ = fieldAt<float>(colModel, 0x8);
    float colMaxX = fieldAt<float>(colModel, 0xC);
    float colMaxY = fieldAt<float>(colModel, 0x10);
    float colMaxZ = fieldAt<float>(colModel, 0x14);
    (void)colMaxX; // dibaca asli, tak dipakai (dummy nol-codegen)
    float sideA = colMinX - 0.35499998927116394f +
                  std::fmax(colMaxZ, -colMinZ) * std::fabs(vehMat.zx);
    float sideB = colMaxY + 0.35499998927116394f;
    float side = (door | 1) == 9 ? sideB : sideA;
    CVector right(vehMat.xx, vehMat.yx, vehMat.zx);
    CVector up(vehMat.xy, vehMat.yy, vehMat.zy);
    CVector at(vehMat.xz, vehMat.yz, vehMat.zz);

    if (!ok) {
        CVector delta(pedPos.x - vehPos.x, pedPos.y - vehPos.y,
                      pedPos.z - vehPos.z);
        float proj = delta.x * right.x + delta.y * right.y +
                     delta.z * right.z;
        float push = side - proj;
        ok = tryPos(CVector(pedPos.x + right.x * push,
                            pedPos.y + right.y * push,
                            pedPos.z + right.z * push));
    }
    if (!ok) {
        float step = (colMaxY - colMinY) / 3.0f;
        for (int32 i = -1; i < 3 && !ok; i++) {
            float yOff = colMinY + step * static_cast<float>(i + 1);
            ok = tryPos(CVector(
                vehPos.x + right.x * side + up.x * yOff,
                vehPos.y + right.y * side + up.y * yOff,
                vehPos.z + right.z * side + up.z * yOff));
        }
    }
    if (!ok)
        ok = tryPos(CVector(vehPos.x + up.x * (colMinY - 0.35499998927116394f),
                            vehPos.y + up.y * (colMinY - 0.35499998927116394f),
                            vehPos.z + up.z * (colMinY - 0.35499998927116394f)));
    if (!ok)
        ok = tryPos(CVector(vehPos.x + up.x * (colMaxY + 0.35499998927116394f),
                            vehPos.y + up.y * (colMaxY + 0.35499998927116394f),
                            vehPos.z + up.z * (colMaxY + 0.35499998927116394f)));
    if (!ok)
        ok = tryPos(CVector(vehPos.x - right.x * side + up.x * colMinY,
                            vehPos.y - right.y * side + up.y * colMinY,
                            vehPos.z - right.z * side + up.z * colMinY));
    if (!ok)
        ok = tryPos(CVector(vehPos.x - right.x * side + up.x * colMaxY,
                            vehPos.y - right.y * side + up.y * colMaxY,
                            vehPos.z - right.z * side + up.z * colMaxY));
    if (!ok && vehType == 0) {
        pos = CVector(vehPos.x + at.x * colMaxZ,
                      vehPos.y + at.y * colMaxZ,
                      vehPos.z + at.z * colMaxZ + 1.0f);
        setPos(pos);
        if (!CheckCollision())
            ok = ext_GetIsLineOfSightClear(vehPos, pos, true, false,
                                           false, false, true, false,
                                           false);
    }

    ext_pIgnoreEntity = nullptr;
    m_nFlags.bUsesCollision = savedFlags & 1;
    m_nPhysicalFlags.bHalfSpeedCollision = 0;

    if (ok) {
        m_nPedFlags.bDonePositionOutOfCollision = 1;
        m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
        m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
        if (vehType == 9 && !usePathNode)
            return true;
        // Vehicle speeds zeroed, moveSpeed.z = -0.05 (TERAMATI).
        fieldAt<CVector>(vehicle, 0x68) = CVector(0.0f, 0.0f, -0.05f);
        fieldAt<CVector>(vehicle, 0x74) = CVector(0.0f, 0.0f, 0.0f);
        return true;
    }
    if (!usePathNode)
        return false;

    // Fall back to the closest path node.
    int32 nodeA = ext_FindNodeClosestToCoors(ext_ThePaths, vehPos, 1, 999999.875f,
                                             false, false, false,
                                             false, false);
    int32 nodeB = ext_FindNodeClosestToCoors(ext_ThePaths, vehPos, 0, 999999.875f,
                                             false, false, false,
                                             false, false);
    auto nodeCoors = [](int32 node) {
        uint8* table = fieldAt<uint8*>(ext_ThePaths,
                                       (node & 0xFFFF) * 8 + 0x1008);
        uint8* entry = table + ((node >> 16) & 0xFFFF) * 0x28;
        return CVector(fieldAt<int16>(entry, 0x10) * 0.125f,
                       fieldAt<int16>(entry, 0x12) * 0.125f,
                       fieldAt<int16>(entry, 0x14) * 0.125f);
    };
    bool haveNode = false;
    if ((~nodeA & 0xFFFF) != 0) {
        pos = nodeCoors(nodeA);
        haveNode = true;
    }
    if ((~nodeB & 0xFFFF) != 0) {
        CVector nodePos = nodeCoors(nodeB);
        float distCurrent = std::sqrt(
            (pos.x - vehPos.x) * (pos.x - vehPos.x) +
            (pos.y - vehPos.y) * (pos.y - vehPos.y));
        float distNode = std::sqrt(
            (nodePos.x - vehPos.x) * (nodePos.x - vehPos.x) +
            (nodePos.y - vehPos.y) * (nodePos.y - vehPos.y));
        if (distNode < distCurrent)
            pos = nodePos;
        haveNode = true;
    }
    if (!haveNode)
        return false;
    ext_FindZCoorForPed(&pos);
    setPos(pos);
    float heading;
    if (vehEntity->m_pMat)
        heading = std::atan2(-vehEntity->m_pMat->xy,
                             vehEntity->m_pMat->yy);
    else
        heading = vehEntity->m_transform.m_heading;
    if (m_pMat)
        m_pMat->SetRotateZOnly(heading);
    else
        m_transform.m_heading = heading;
    m_nPedFlags.bDonePositionOutOfCollision = 1;
    m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
    m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
    // Vehicle moveSpeed = (0,0,0.02), turnSpeed = 0 (TERAMATI).
    fieldAt<CVector>(vehicle, 0x68) = CVector(0.0f, 0.0f, 0.02f);
    fieldAt<CVector>(vehicle, 0x74) = CVector(0.0f, 0.0f, 0.0f);
    return true;
}

// 0x5966FC
bool CPed::PositionAnyPedOutOfCollision() {
    CVector pedPos = positionOf(*this);
    CVector candidate(pedPos.x - 3.5f, pedPos.y - 3.5f, pedPos.z);
    CVector bestClear = pedPos;
    CVector bestBlocked = pedPos;
    int32 bestClearDist = 999;
    int32 bestBlockedDist = 999;
    bool foundClear = false;
    bool foundBlocked = false;
    CEntity* blockingEntity = nullptr;
    for (int32 row = 0; row < 15; row++) {
        candidate.x = positionOf(*this).x - 3.5f;
        for (int32 col = 0; col < 15; col++) {
            ext_FindZCoorForPed(&candidate);
            if (!ext_TestSphereAgainstWorld(candidate, 0.6f, this,
                                            true, false, false, true,
                                            false, false)) {
                CEntity* hit = ext_TestSphereAgainstWorld(
                    candidate, 0.6f, this, false, true, false, false,
                    false, false);
                CVector now = positionOf(*this);
                float dx = candidate.x - now.x;
                float dy = candidate.y - now.y;
                float dz = candidate.z - now.z;
                float distSq = dx * dx + dy * dy + dz * dz;
                if (hit) {
                    blockingEntity = hit;
                    if (distSq < static_cast<float>(bestBlockedDist)) {
                        bestBlocked = candidate;
                        bestBlockedDist = static_cast<int32>(distSq);
                        foundBlocked = true;
                    }
                } else if (distSq <
                           static_cast<float>(bestClearDist)) {
                    bestClear = candidate;
                    bestClearDist = static_cast<int32>(distSq);
                    foundClear = true;
                }
            }
            candidate.x += 0.5f;
        }
        candidate.y += 0.5f;
    }
    if (!foundClear && !foundBlocked)
        return false;
    CVector target;
    if (foundClear) {
        target = bestClear;
    } else {
        void* colModel = ext_GetColModel(blockingEntity);
        target = CVector(bestBlocked.x, bestBlocked.y,
                         bestBlocked.z +
                             fieldAt<float>(colModel, 0x14));
    }
    if (m_pMat) {
        m_pMat->tx = target.x;
        m_pMat->ty = target.y;
        m_pMat->tz = target.z;
    } else {
        m_transform.m_translate = target;
    }
    return true;
}

// 0x59699C
bool CPed::OurPedCanSeeThisEntity(CEntity* entity, bool checkAll) {
    CVector entPos = positionOf(*entity);
    CVector pos = positionOf(*this);
    if (!checkAll) {
        float dx = entPos.x - pos.x;
        float dy = entPos.y - pos.y;
        // Forward vector from the matrix, dereferenced
        // unchecked as in the original.
        float dot = dx * m_pMat->xy + dy * m_pMat->yy;
        if (dot < 0.0f)
            return false;
        if (std::sqrt(dx * dx + dy * dy) >= 40.0f)
            return false;
    }
    CVector from(pos.x, pos.y, pos.z + 1.0f);
    CVector to(entPos.x, entPos.y,
               entPos.z + (entity->m_info.nType == 3 ? 1.0f : 0.0f));
    alignas(8) uint8 colPoint[0x2C]; // CColPoint
    CEntity* hitEntity = nullptr;
    bool hit = ext_ProcessLineOfSight(
        from, to, colPoint, &hitEntity, true, false, false, checkAll,
        false, false, false, checkAll);
    return !hit;
}

// 0x596CAC
void CPed::SetMoveState(eMoveState state) { m_eMoveState = state; }

// 0x596AFC
void CPed::SortPeds(CPed** peds, int32 lo, int32 hi) {
    auto distTo = [this](CPed* ped) {
        CVector pos = positionOf(*this);
        CVector other = positionOf(*ped);
        float dx = pos.x - other.x;
        float dy = pos.y - other.y;
        float dz = pos.z - other.z;
        return std::sqrt(dx * dx + dy * dy + dz * dz);
    };
    while (lo < hi) {
        float pivot = distTo(peds[(lo + hi) / 2]);
        int32 i = lo;
        int32 j = hi;
        for (;;) {
            while (distTo(peds[i]) < pivot)
                i++;
            while (pivot < distTo(peds[j]))
                j--;
            if (i - 1 > j + 1) {
                i--;
                j++;
                if (i <= j)
                    continue;
                break;
            }
            CPed* tmp = peds[i];
            peds[i] = peds[j];
            peds[j] = tmp;
            i++;
            j--;
            if (i > j)
                break;
        }
        SortPeds(peds, lo, j);
        lo = i;
    }
}

// 0x596CB4
void CPed::SetMoveAnim() {
    // (state & ~1) == PED_DIE (0x36) TERAMATI orig
    // SetMoveAnim 0x596CD4 cmp #0x36; PED_DEAD=55 can
    // never match after masking bit 0.
    if ((m_nPedState & ~1) == PED_DIE)
        return;
    if (m_nPedFlags.bIsDucking)
        return;
    if (m_pAttachToEntity)
        return;
    auto applySlopeSpeed = [this](CAnimBlendAssociation* assoc) {
        if (!m_nPedFlags.bMoveAnimSpeedHasBeenSetByTask)
            SetMoveAnimSpeed(assoc);
    };
    if (m_eMoveStateAnim == m_eMoveState) {
        if (m_eMoveStateAnim < PEDMOVE_WALK)
            return;
        float slope = fieldAt<float>(&m_ik, 0x10);
        if (slope <= 0.009999999776482582f &&
            slope >= -0.009999999776482582f)
            return;
        uint32 animId = m_eMoveStateAnim == PEDMOVE_SPRINT ? 3 : 1;
        CAnimBlendAssociation* assoc =
            ext_RpAnimBlendClumpGetAssociation(m_pRwObject, animId);
        if (!assoc)
            return;
        applySlopeSpeed(assoc);
        return;
    }
    if (m_eMoveState == PEDMOVE_NONE) {
        m_eMoveStateAnim = PEDMOVE_NONE;
        return;
    }
    int32 group = m_motionAnimGroup;
    m_eMoveStateAnim = m_eMoveState;
    if (m_eMoveState == PEDMOVE_WALK || m_eMoveState == PEDMOVE_RUN ||
        m_eMoveState == PEDMOVE_SPRINT) {
        // Fade out partial (upper-body) associations.
        for (CAnimBlendAssociation* assoc =
                 ext_RpAnimBlendClumpGetFirstAssociationMask(
                     m_pRwObject, 0x10);
             assoc;
             assoc = ext_RpAnimBlendGetNextAssociationMask(assoc,
                                                           0x10)) {
            if (!(assoc->m_bitsFlag & 0x408)) {
                assoc->m_bitsFlag |= 4;
                assoc->m_fBlendDelta = -2.0f;
            }
        }
        ClearAimFlag();
        ClearLookFlag();
    }
    CAnimBlendAssociation* assoc = nullptr;
    switch (m_eMoveState) {
    case PEDMOVE_STILL:
        assoc = ext_BlendAnimation(m_pRwObject, group, 3, 4.0f);
        break;
    case PEDMOVE_TURN_L:
        assoc = ext_BlendAnimation(m_pRwObject, 0, 0x89, 16.0f);
        break;
    case PEDMOVE_TURN_R:
        assoc = ext_BlendAnimation(m_pRwObject, 0, 0x8A, 16.0f);
        break;
    case PEDMOVE_WALK:
        assoc = ext_BlendAnimation(m_pRwObject, group, 0, 1.0f);
        break;
    case PEDMOVE_RUN:
        assoc = ext_BlendAnimation(m_pRwObject, group, 1,
                                   m_nPedState == 9 ? 3.0f : 1.0f);
        break;
    case PEDMOVE_SPRINT: {
        bool leaderSprinting = false;
        if (ext_IsInPlayersGroup(this)) {
            void* pedGroup = ext_GetPedsGroup(this);
            CPed* leader = ext_GroupGetLeader(
                static_cast<uint8*>(pedGroup) + 0x10);
            if (leader) {
                pedGroup = ext_GetPedsGroup(this);
                leader = ext_GroupGetLeader(
                    static_cast<uint8*>(pedGroup) + 0x10);
                leaderSprinting = leader->m_eMoveState >= PEDMOVE_RUN;
            }
        }
        assoc = leaderSprinting
                    ? ext_BlendAnimation(m_pRwObject, 0x36, 2, 1.0f)
                    : ext_BlendAnimation(m_pRwObject, group, 2, 1.0f);
        break;
    }
    default:
        return;
    }
    if (assoc)
        applySlopeSpeed(assoc);
}

// 0x59714C
void CPed::ClearAimFlag() {
    if (m_nPedFlags.bIsAimingGun) {
        m_nPedFlags.bIsAimingGun = 0;
        m_nPedFlags.bIsRestoringGun = 1;
        m_nLookTimer = 0;
        m_ik.m_flags &= ~4u;
    }
    if (m_pPlayerData)
        fieldAt<float>(m_pPlayerData, 0x68) = 0.0f;
}

// 0x59718C
void CPed::ClearLookFlag() {
    while (m_nPedFlags.bIsLooking) {
        m_nPedFlags.bIsLooking = 0;
        m_nPedFlags.bIsRestoringLook = 1;
        m_nPedFlags.bTryingToReachDryLand = 0;
        if ((m_nPedState | 8) != 0x3A && !m_nPedFlags.bIsDucking)
            m_ik.m_flags &= ~2u;
        m_nLookTimer = CTimer::m_snTimeInMilliseconds +
                       (m_nPedType < 2 ? 2000 : 4000);
        if ((m_nPedState & ~1) != 2)
            break;
    }
}

// 0x59721C
void CPed::StopNonPartialAnims() {
    for (CAnimBlendAssociation* assoc =
             ext_RpAnimBlendClumpGetFirstAssociation(m_pRwObject);
         assoc; assoc = ext_RpAnimBlendGetNextAssociation(assoc)) {
        if (!(assoc->m_bitsFlag & 0x10))
            assoc->m_bitsFlag &= ~1u;
    }
}

// 0x597250
void CPed::RestartNonPartialAnims() {
    for (CAnimBlendAssociation* assoc =
             ext_RpAnimBlendClumpGetFirstAssociation(m_pRwObject);
         assoc; assoc = ext_RpAnimBlendGetNextAssociation(assoc)) {
        if (!(assoc->m_bitsFlag & 0x10))
            assoc->m_bitsFlag |= 1;
    }
}

// 0x597464
int8 CPed::GetWeaponSkill() {
    return GetWeaponSkill(m_WeaponSlots[m_nCurrentWeapon].m_eWeaponType);
}

// 0x5974D8
bool CPed::CanWeRunAndFireWithWeapon() {
    eWeaponType type = m_WeaponSlots[m_nCurrentWeapon].m_eWeaponType;
    void* info = ext_GetWeaponInfo(type, GetWeaponSkill(type));
    return (fieldAt<uint8>(info, 0x18) >> 1) & 1;
}

// 0x59708C
void CPed::SetMoveAnimSpeed(CAnimBlendAssociation* assoc) {
    float slope = fieldAt<float>(&m_ik, 0x10);
    bool steepDown = slope <= 0.30000001192092896f &&
                     slope < -0.30000001192092896f;
    if (CharCreatedBy == 2) {
        if (steepDown)
            assoc->m_fSpeed = 0.699999988079071f;
        else if (slope > 0.30000001192092896f)
            assoc->m_fSpeed = 1.2999999523162842f;
        else
            assoc->m_fSpeed = slope + 1.0f;
        return;
    }
    float adj = static_cast<float>(fieldAt<uint16>(this, 0x30)) *
                -0.4000000059604645f / 65535.0f;
    float speed;
    if (steepDown)
        speed = 0.9000000357627869f;
    else if (slope > 0.30000001192092896f)
        speed = 1.5f;
    else
        speed = slope + 1.2000000476837158f;
    assoc->m_fSpeed = speed + adj;
}

// 0x597284
void CPed::SetLookFlag(float heading, bool, bool force) {
    if (m_nLookTimer >= CTimer::m_snTimeInMilliseconds && !force)
        return;
    m_nPedFlags.bIsLooking = 1;
    m_nPedFlags.bIsRestoringLook = 0;
    m_fLookHeading = heading;
    if (m_pEntLookEntity)
        ext_CleanUpOldReference(m_pEntLookEntity, &m_pEntLookEntity);
    m_pEntLookEntity = nullptr;
    m_nLookTimer = 0;
    if ((m_nPedState | 8) != 0x3A && !m_nPedFlags.bIsDucking)
        m_ik.m_flags &= ~2u;
}

// 0x597310
void CPed::SetLookFlag(CEntity* entity, bool, bool force) {
    if (m_nLookTimer >= CTimer::m_snTimeInMilliseconds && !force)
        return;
    m_nPedFlags.bIsLooking = 1;
    m_nPedFlags.bIsRestoringLook = 0;
    if (m_pEntLookEntity)
        ext_CleanUpOldReference(m_pEntLookEntity, &m_pEntLookEntity);
    m_pEntLookEntity = entity;
    ext_RegisterReference(entity, &m_pEntLookEntity);
    // Sentinel heading (bits 0x497423F0, TERAMATI).
    m_fLookHeading = 999999.0f;
    m_nLookTimer = 0;
    if ((m_nPedState | 8) != 0x3A && !m_nPedFlags.bIsDucking)
        m_ik.m_flags &= ~2u;
}

// 0x5973C0
void CPed::ClearLook() { ClearLookFlag(); }

// 0x5973C4
void CPed::SetAimFlag(float heading) {
    m_nPedFlags.bIsAimingGun = 1;
    m_nPedFlags.bIsRestoringGun = 0;
    m_fLookHeading = heading;
    m_nLookTimer = 0;
    if (m_pEntLookEntity)
        ext_CleanUpOldReference(m_pEntLookEntity, &m_pEntLookEntity);
    m_pEntLookEntity = nullptr;
    if (m_nPedFlags.bIsDucking)
        m_ik.m_flags &= ~4u;
    eWeaponType type = m_WeaponSlots[m_nCurrentWeapon].m_eWeaponType;
    void* info = ext_GetWeaponInfo(type, GetWeaponSkill(type));
    if (fieldAt<uint32>(info, 0x18) & 2)
        m_ik.m_flags |= 4;
    else
        m_ik.m_flags &= ~4u;
}

// 0x597474
void CPed::SetAimFlag(CEntity* entity) {
    m_nPedFlags.bIsAimingGun = 1;
    m_nPedFlags.bIsRestoringGun = 0;
    if (m_pEntLookEntity)
        ext_CleanUpOldReference(m_pEntLookEntity, &m_pEntLookEntity);
    m_pEntLookEntity = entity;
    ext_RegisterReference(entity, &m_pEntLookEntity);
    m_nLookTimer = 0;
}

// 0x597518
void CPed::CalculateNewVelocity() {
    if (!m_nPedFlags.bIsLooking && !m_nPedFlags.bIsRestoringLook &&
        !((m_nPedState == 54 || m_nPedState == 55) &&
          m_nPedState <= 0x3F)) {
        float rate = m_fHeadingChangeRate * 3.1415927410125732f /
                     180.0f;
        m_fCurrentHeading =
            CGeneral::LimitRadianAngle(m_fCurrentHeading);
        float desired = CGeneral::LimitRadianAngle(m_fDesiredHeading);
        if (m_fCurrentHeading + 3.1415927410125732f < desired)
            desired -= 6.2831854820251465f;
        else if (m_fCurrentHeading - 3.1415927410125732f > desired)
            desired += 6.2831854820251465f;
        float diff = desired - m_fCurrentHeading;
        float maxTurn = CTimer::ms_fTimeStep * rate;
        float accel = m_fHeadingChangeRateAccel;
        if (m_nPedType <= 1) {
            accel = 1.0f;
            m_fHeadingChangeRateAccel = 1.0f;
        } else if (diff >= 0.0f && accel < 0.0f) {
            accel = 0.10000000149011612f;
            m_fHeadingChangeRateAccel = accel;
        } else if (diff < 0.0f && accel > 0.0f) {
            accel = -0.10000000149011612f;
            m_fHeadingChangeRateAccel = accel;
        }
        float step = maxTurn * std::fabs(accel);
        bool turning;
        if (diff > step) {
            m_fCurrentHeading += step;
            accel = std::fmin(accel + CTimer::ms_fTimeStep *
                                          0.10000000149011612f,
                              1.0f);
            turning = true;
        } else if (diff < -step) {
            m_fCurrentHeading -= step;
            accel = std::fmax(accel - CTimer::ms_fTimeStep *
                                          0.10000000149011612f,
                              -1.0f);
            turning = true;
        } else if (std::fabs(diff) >
                       maxTurn * 0.10000000149011612f &&
                   m_nPedType >= 2) {
            m_fCurrentHeading += diff * 0.5f;
            accel *= 0.5f;
            turning = false;
            m_fHeadingChangeRateAccel = accel;
            goto moveStateDone;
        } else {
            m_fCurrentHeading = desired;
            accel = std::fmax(std::fabs(diff) / maxTurn,
                              0.10000000149011612f);
            turning = false;
        }
        m_fHeadingChangeRateAccel = accel;
        if (m_nPedType > 1) {
            bool checkTasks =
                (m_eMoveState == PEDMOVE_TURN_L && turning) ||
                (m_eMoveState == PEDMOVE_NONE && !turning);
            if (checkTasks &&
                !ext_GetTaskUseGun(m_pPedIntelligence) &&
                !ext_GetTaskFighting(m_pPedIntelligence)) {
                m_eMoveState =
                    diff > 0.0f ? PEDMOVE_TURN_L : PEDMOVE_TURN_R;
                goto moveStateDone;
            }
            if ((m_eMoveState & ~1) == 2)
                m_eMoveState = PEDMOVE_STILL;
        }
    moveStateDone:
        fieldAt<float>(&m_ik, 0x1C) = 0.0f;
    }

    // Slope angles from the ground normal in ped space. The
    // matrix is dereferenced unchecked, as in the original.
    const CMatrix& mat = *m_pMat;
    float atComp = m_vecGroundNormal.x * mat.xz +
                   m_vecGroundNormal.y * mat.yz +
                   m_vecGroundNormal.z * mat.zz;
    float rightComp = m_vecGroundNormal.x * mat.xx +
                      m_vecGroundNormal.y * mat.yx +
                      m_vecGroundNormal.z * mat.zx;
    float& slopeRoll = fieldAt<float>(&m_ik, 0x10);
    float& slopePitch = fieldAt<float>(&m_ik, 0x18);
    if (m_ik.m_flags & 8) {
        bool updatePitch;
        if (m_nPedState == 54 || m_nPedFlags.bFallenDown) {
            updatePitch = true;
        } else if (m_eMoveState >= PEDMOVE_WALK &&
                   !ext_IsStairs(ext_g_surfaceInfos, m_LastMaterialToHaveBeenStandingOn) &&
                   !m_nPedFlags.bNeverLeavesGroup) {
            slopePitch = 0.0f;
            updatePitch = false;
        } else if (m_eMoveState < PEDMOVE_WALK ||
                   ext_IsStairs(ext_g_surfaceInfos, m_LastMaterialToHaveBeenStandingOn) ||
                   m_nPedFlags.bNeverLeavesGroup) {
            // Decay both slope angles.
            float decay = 0.0f;
            if (slopePitch != 0.0f || slopeRoll != 0.0f)
                decay = std::pow(0.8999999761581421f,
                                 CTimer::ms_fTimeStep);
            slopeRoll = std::fabs(slopeRoll) > 0.009999999776482582f
                            ? decay * slopeRoll
                            : 0.0f;
            if (std::fabs(slopePitch) > 0.019999999552965164f)
                slopePitch = decay * slopePitch;
            else
                slopePitch = 0.0f;
            goto velocity;
        } else {
            updatePitch = true;
        }
        if (updatePitch)
            slopePitch =
                std::asin(std::fmin(std::fmax(rightComp, -1.0f),
                                    1.0f));
        slopeRoll = slopeRoll * 0.75f +
                    std::asin(std::fmin(std::fmax(atComp, -1.0f),
                                        1.0f)) *
                        0.25f;
    } else if (m_eMoveState >= PEDMOVE_WALK && m_nPedType >= 2) {
        if (std::fabs(slopePitch) > 0.019999999552965164f)
            slopePitch *= std::pow(0.8999999761581421f,
                                   CTimer::ms_fTimeStep);
        else
            slopePitch = 0.0f;
    } else {
        slopePitch = 0.0f;
    }

velocity:
    m_vecCurrentVelocity = CVector2D(0.0f, 0.0f);
    {
        float upScale = std::sqrt(std::fmax(1.0f - atComp * atComp,
                                            0.0f)) *
                        m_extractedVelocity.y;
        float rightScale =
            std::sqrt(std::fmax(1.0f - rightComp * rightComp, 0.0f)) *
            m_extractedVelocity.x;
        float velX = upScale * mat.xy + rightScale * mat.xx;
        float velY = upScale * mat.yy + rightScale * mat.yx;
        if (CTimer::ms_fTimeStep < 0.009999999776482582f &&
            !ext_bSlowMotionActive) {
            // Quirk: scaled by 0.01 instead of divided.
            m_vecCurrentVelocity.x = velX * 0.009999999776482582f;
            m_vecCurrentVelocity.y = 0.009999999776482582f * velY;
        } else {
            m_vecCurrentVelocity.x = velX / CTimer::ms_fTimeStep;
            m_vecCurrentVelocity.y = velY / CTimer::ms_fTimeStep;
        }
    }
}

// 0x597A0C
bool CPed::IsPedInControl() {
    // TERAMATI disasm 0x597A0C: ldrb [this,#0x585] & 6 (bukan
    // byte flag pertama di 0x584 tempat bIsLooking/bIsRestoringLook
    // menurut layout header; byte mentah dipakai agar persis).
    if (fieldAt<uint8>(this, 0x585) & 6)
        return false;
    if ((m_nPedState & ~1) == 54)
        return false;
    return m_nPedState != 63;
}

// 0x597A3C
float CPed::WorkOutHeadingForMovingFirstPerson(float heading) {
    if (m_nPedType > 1 || !m_pPlayerData)
        return 0.0f;
    void* pad = ext_GetPad(0);
    int16 leftRight = static_cast<int16>(ext_GetPedWalkLeftRight(pad));
    pad = ext_GetPad(0);
    int16 upDown = static_cast<int16>(ext_GetPedWalkUpDown(pad));
    float& stored = fieldAt<float>(m_pPlayerData, 0x64);
    if (upDown != 0) {
        stored = ext_GetRadianAngleBetweenPoints(
            0.0f, 0.0f, -static_cast<float>(leftRight),
            static_cast<float>(upDown));
    } else if (leftRight > 0) {
        stored = -1.5707963705062866f;
    } else if (leftRight < 0) {
        stored = 1.5707963705062866f;
    } else {
        return CGeneral::LimitRadianAngle(stored + heading);
    }
    return CGeneral::LimitRadianAngle(stored + heading);
}

// 0x597B04
void CPed::UpdatePosition() {
    if (!m_nPedFlags.bIsStanding) {
        bool rotate = ext_GetTaskSwim(m_pPedIntelligence) ||
                      ext_GetTaskJetPack(m_pPedIntelligence);
        if (!rotate) {
            void* task = fieldAt<void*>(m_pPedIntelligence, 0x20);
            if (task) {
                using GetTypeFn = int32 (*)(void*);
                auto getType = reinterpret_cast<GetTypeFn>(
                    fieldAt<void*>(*static_cast<void***>(task),
                                   0x28));
                rotate = getType(task) == 0x6C;
            }
        }
        if (rotate) {
            if (m_pMat)
                m_pMat->SetRotateZOnly(m_fCurrentHeading);
            else
                m_transform.m_heading = m_fCurrentHeading;
        }
        return;
    }
    if (m_pAttachToEntity)
        return;
    if (m_pMat)
        m_pMat->SetRotateZOnly(m_fCurrentHeading);
    else
        m_transform.m_heading = m_fCurrentHeading;

    CPhysical* ground = m_pGroundPhysical;
    float deltaX, deltaY;
    float baseX = m_vecMoveSpeed.x;
    float baseY = m_vecMoveSpeed.y;
    if (ground) {
        CVector speed;
        if (m_nPedType >= 2 &&
            (fieldAt<uint8>(ground, 0x5A) & 7) == 2 &&
            fieldAt<int32>(ground, 0x734) == 5) {
            CVector rel = positionOf(*this);
            CVector groundPos = positionOf(*ground);
            rel.x -= groundPos.x;
            rel.y -= groundPos.y;
            rel.z -= groundPos.z + 1.0f;
            CVector cross = ext_CrossProduct(ground->m_vecTurnSpeed,
                                             rel);
            speed = CVector(cross.x + ground->m_vecMoveSpeed.x,
                            cross.y + ground->m_vecMoveSpeed.y,
                            cross.z + ground->m_vecMoveSpeed.z);
            float turnSq = ground->m_vecTurnSpeed.x *
                               ground->m_vecTurnSpeed.x +
                           ground->m_vecTurnSpeed.y *
                               ground->m_vecTurnSpeed.y +
                           ground->m_vecTurnSpeed.z *
                               ground->m_vecTurnSpeed.z;
            m_vecMoveSpeed.z =
                speed.z - rel.z * turnSq * CTimer::ms_fTimeStep;
            speed.x -= rel.x * turnSq * CTimer::ms_fTimeStep;
            speed.y -= rel.y * turnSq * CTimer::ms_fTimeStep;
        } else {
            speed = ground->GetSpeed(m_vecGroundOffset);
        }
        float headingDelta =
            ground->m_vecTurnSpeed.z * CTimer::ms_fTimeStep;
        m_fCurrentHeading += headingDelta;
        m_fDesiredHeading += headingDelta;
        deltaX = speed.x + m_vecCurrentVelocity.x - baseX;
        deltaY = speed.y + m_vecCurrentVelocity.y - baseY;
    } else if (ext_IsSteepSlope(ext_g_surfaceInfos, m_LastMaterialToHaveBeenStandingOn) &&
               (m_vecGroundNormal.y != 0.0f ||
                m_vecGroundNormal.x != 0.0f)) {
        float lenSq = m_vecGroundNormal.x * m_vecGroundNormal.x +
                      m_vecGroundNormal.y * m_vecGroundNormal.y;
        float nx, ny;
        if (lenSq > 0.0f) {
            float inv = 1.0f / std::sqrt(lenSq);
            nx = m_vecGroundNormal.x * inv;
            ny = m_vecGroundNormal.y * inv;
        } else {
            nx = 1.0f;
            ny = 0.0f;
        }
        deltaX = m_vecCurrentVelocity.x + nx * 0.019999999552965164f;
        deltaY = m_vecCurrentVelocity.y + ny * 0.019999999552965164f;
        float dot = nx * deltaX + ny * deltaY;
        m_vecMoveSpeed = CVector(0.0f, 0.0f, -0.0005f);
        baseX = 0.0f;
        baseY = 0.0f;
        if (dot < 0.0f) {
            deltaX -= nx * dot;
            deltaY -= ny * dot;
        }
    } else {
        deltaX = m_vecCurrentVelocity.x - baseX;
        deltaY = m_vecCurrentVelocity.y - baseY;
    }

    if (ground && !ground->m_pAttachToEntity &&
        (fieldAt<uint32>(ground, 0x64) & 0xC) != 4) {
        float dist = std::sqrt(deltaX * deltaX + deltaY * deltaY);
        float limit = 0.009999999776482582f;
        if ((fieldAt<uint8>(ground, 0x5A) & 7) == 2) {
            if (m_nPedState == 54) {
                limit = 0.0020000000949949026f;
            } else if (fieldAt<int32>(ground, 0x734) == 9) {
                float groundSpeedSq =
                    ground->m_vecMoveSpeed.x * ground->m_vecMoveSpeed.x +
                    ground->m_vecMoveSpeed.y * ground->m_vecMoveSpeed.y +
                    ground->m_vecMoveSpeed.z * ground->m_vecMoveSpeed.z;
                limit = groundSpeedSq > 0.04000000283122063f
                            ? 0.00020000000949949026f
                            : dist;
            } else if (fieldAt<int32>(ground, 0x734) != 0) {
                limit = dist;
            }
        }
        float maxDelta = CTimer::ms_fTimeStep * limit;
        if (dist > maxDelta) {
            float scale = maxDelta / dist;
            deltaX *= scale;
            deltaY *= scale;
        }
    } else if (m_nPedFlags.bFallenDown && !ground) {
        float dist = std::sqrt(deltaX * deltaX + deltaY * deltaY);
        float maxDelta =
            CTimer::ms_fTimeStep * 0.009999999776482582f;
        if (dist > maxDelta) {
            float scale = maxDelta / dist;
            deltaX *= scale;
            deltaY *= scale;
        }
    }
    m_vecMoveSpeed.x = baseX + deltaX;
    m_vecMoveSpeed.y = baseY + deltaY;
}

// 0x597EEC
void CPed::CalculateNewOrientation() {
    if (m_nPedFlags.bIsLooking || m_nPedFlags.bIsRestoringLook)
        return;
    if ((m_nPedState == 54 || m_nPedState == 55) &&
        m_nPedState <= 0x3F)
        return;
    if (m_pMat) {
        CVector translation(m_pMat->tx, m_pMat->ty, m_pMat->tz);
        m_pMat->SetRotate(0.0f, 0.0f, m_fCurrentHeading);
        m_pMat->tx += translation.x;
        m_pMat->ty += translation.y;
        m_pMat->tz += translation.z;
    } else {
        m_transform.m_heading = m_fCurrentHeading;
    }
}

// 0x597F90
void CPed::ClearAll() {
    // Raw flag words (r5 A/B: guard is word0 & 0x600, not the
    // bInVehicle/bIsInTheAir bitfields at bits 8/9; TERAMATI
    // 0x597F90 word0 bic bit13 then orr #0x2000 = net SET
    // bit13, word1 clears bits 4/31; r6 diff @1413 61 vs 41).
    uint32* flagWords = reinterpret_cast<uint32*>(&m_nPedFlags);
    if (flagWords[0] & 0x600u) {
        if (m_nPedState != 55)
            return;
    } else if (m_nPedState == 54 || m_nPedState == 63) {
        return;
    }
    flagWords[0] |= (1u << 13);
    flagWords[1] &= ~((1u << 4) | (1u << 31));
    m_nPedState = PED_NONE;
    // TERAMATI 0x597FE0: str xzr,[this+0x54C] zeroes pedState
    // AND moveState (r4 ClearAll diff @1360 orig=00 rev=ff).
    m_eMoveState = PEDMOVE_NONE;
    m_pNOCollisionVehicle = nullptr;
}

// 0x597FF0
void CPed::SetPedState(ePedState state) {
    if ((state | 1) == 55) {
        if (m_pCoverPoint) {
            ext_ReleaseCoverPointForPed(m_pCoverPoint, this);
            m_pCoverPoint = nullptr;
        }
        if (m_nPedFlags.bClearRadarBlipOnDeath)
            ext_ClearBlipForEntity(2, pedPoolHandle(this));
    }
    m_nPedState = state;
}

// 0x598078
void CPed::ProcessBuoyancy() {
    if (m_nPedFlags.bIsLooking)
        return;
    bool dead = (m_nPedState & ~1) == 54;
    float buoyancy = m_fMass * 0.00800000037997961f *
                     (dead ? 0.8999999761581421f : 1.100000023841858f);
    CVector force, point;
    bool inWater = ext_BuoyancyProcess(ext_mod_Buoyancy, this,
                                       buoyancy, &force, &point);
    if (!inWater) {
        m_nPhysicalFlags.bForceFullWaterCheck = 0;
        if (ext_GetTaskSwim(m_pPedIntelligence)) {
            void* task = ext_GetSimplestActiveTask(
                static_cast<uint8*>(static_cast<void*>(
                                     m_pPedIntelligence)) +
                0x8);
            fieldAt<float>(task, 0x68) = 1000.0f;
        }
        return;
    }
    auto standingOnTrain = [this](CEntity* entity) {
        return entity && (fieldAt<uint8>(entity, 0x5A) & 7) == 2 &&
               fieldAt<int32>(entity, 0x734) == 5 &&
               !(fieldAt<uint8>(entity, 0x67) & 0x20);
    };
    if (m_nPedFlags.bIsStanding &&
        standingOnTrain(m_pEntityStandingOn)) {
        m_nPhysicalFlags.bIsInWater = 0;
        if (ext_GetTaskSwim(m_pPedIntelligence)) {
            void* task = ext_GetSimplestActiveTask(
                static_cast<uint8*>(static_cast<void*>(
                                     m_pPedIntelligence)) +
                0x8);
            fieldAt<float>(task, 0x68) += CTimer::ms_fTimeStep;
        }
        return;
    }
    if (m_pPlayerData) {
        CVector pos = positionOf(*this);
        alignas(8) uint8 colPoint[0x2C];
        CEntity* hitEntity = nullptr;
        if (ext_ProcessVerticalLine(pos, pos.z - 3.0f, colPoint,
                                    &hitEntity, true, false, false,
                                    false, false, false, nullptr) &&
            standingOnTrain(hitEntity)) {
            if (!hitEntity->m_pMat) {
                ext_AllocateMatrix(hitEntity);
                ext_UpdateMatrix(&hitEntity->m_transform,
                                 hitEntity->m_pMat);
            }
            if (hitEntity->m_pMat->zz > 0.0f) {
                m_nPhysicalFlags.bIsInWater = 0;
                return;
            }
        }
    }
    // Splash colour: computed (and rand() consumed) but unused
    // by the splash call, as in the original (TERAMATI).
    {
        float ambientScale =
            fieldAt<float>(ext_CurrentColours, 0xA4) * 255.0f *
            0.00390625f;
        auto channel = [ambientScale](float ambient) {
            return static_cast<int32>(
                (ambient + ambientScale * 0.5f) * 127.5f);
        };
        int32 red = channel(ext_GetAmbientRed());
        int32 green = channel(ext_GetAmbientGreen());
        int32 blue = channel(ext_GetAmbientBlue());
        int32 alpha = static_cast<int32>(
                          static_cast<float>(std::rand() & 0xFFFF) *
                          1.52587890625e-05f * 48.0f) +
                      48;
        alignas(4) uint8 colour[4];
        ext_RGBAConstruct(colour, static_cast<uint8>(red),
                          static_cast<uint8>(green),
                          static_cast<uint8>(blue),
                          static_cast<uint8>(alpha));
    }
    if (!m_nPhysicalFlags.bForceFullWaterCheck &&
        m_vecMoveSpeed.z < -0.009999999776482582f) {
        CVector pos = positionOf(*this);
        CVector splashPos(
            pos.x + m_vecMoveSpeed.x * CTimer::ms_fTimeStep * 4.0f,
            pos.y + m_vecMoveSpeed.y * CTimer::ms_fTimeStep * 4.0f,
            pos.z + m_vecMoveSpeed.z * CTimer::ms_fTimeStep * 4.0f);
        float waterLevel;
        if (ext_GetWaterLevel(splashPos.x, splashPos.y, splashPos.z,
                              &waterLevel, true, nullptr)) {
            splashPos.z = waterLevel;
            ext_TriggerWaterSplash(ext_g_fx, &splashPos);
            ext_ReportWaterSplash(ext_AudioEngine, this, -100.0f, 1);
        }
    }
    m_nPhysicalFlags.bIsInWater = 1;
    m_nPhysicalFlags.bForceFullWaterCheck = 1;
    ApplyMoveForce(force);

    float waterHeight = fieldAt<float>(ext_mod_Buoyancy, 0x74);
    CVector pos = positionOf(*this);
    bool deepWater =
        force.z / m_fMass >
            CTimer::ms_fTimeStep * 0.00800000037997961f ||
        waterHeight > pos.z + 0.6000000238418579f;
    if (!deepWater) {
        if (m_nPedFlags.bIsStanding &&
            ext_GetTaskSwim(m_pPedIntelligence)) {
            void* task = ext_GetSimplestActiveTask(
                static_cast<uint8*>(static_cast<void*>(
                                     m_pPedIntelligence)) +
                0x8);
            fieldAt<float>(task, 0x68) += CTimer::ms_fTimeStep;
            return;
        }
        if (m_pPlayerData) {
            CVector headPos(0.0f, 0.0f, 0.10000000149011612f);
            if (m_nPedFlags.bCalledPreRender) {
                void* hierarchy =
                    ext_GetAnimHierarchyFromSkinClump(m_pRwObject);
                int32 index = ext_RpHAnimIDGetIndex(hierarchy, 5);
                void* matrices =
                    ext_RpHAnimHierarchyGetMatrixArray(hierarchy);
                ext_RwV3dTransformPoints(
                    &headPos, &headPos, 1,
                    static_cast<uint8*>(matrices) + index * 0x40);
            } else {
                headPos = ext_MatrixTimesVector(
                    m_pMat, fieldAt<CVector>(ext_aStdBonePosisions,
                                             0x3C));
            }
            if (headPos.z < waterHeight)
                ext_HandlePlayerBreath(this, true, 1.0f);
        }
        return;
    }

    auto clearStandingFlags = [this]() {
        m_nPedFlags.bIsStanding = 0;
        m_nPedFlags.bFleeWhenStanding = 0;
        m_nPedFlags.bUpdateMatricesRequired = 1;
    };
    auto addInWaterEvent = [this](float value) {
        alignas(8) uint8 event[0x20]; // CEventInWater
        ext_EventInWaterConstruct(event, value);
        ext_EventGroupAdd(
            static_cast<uint8*>(static_cast<void*>(
                                    m_pPedIntelligence)) +
                0xC8,
            event, false);
        ext_EventInWaterDestruct(event);
    };
    if (m_nPedType <= 1) {
        void* swim = ext_GetTaskSwim(m_pPedIntelligence);
        void* task = ext_GetSimplestActiveTask(
            static_cast<uint8*>(static_cast<void*>(
                                     m_pPedIntelligence)) +
            0x8);
        if (swim) {
            fieldAt<float>(task, 0x68) = 0.0f;
            clearStandingFlags();
            return;
        }
        if (task) {
            using GetTypeFn = int32 (*)(void*);
            auto getType = reinterpret_cast<GetTypeFn>(
                fieldAt<void*>(*static_cast<void***>(task), 0x28));
            if (getType(task) == 0xFE) {
                clearStandingFlags();
                return;
            }
        }
        addInWaterEvent(force.z / (m_fMass * 0.00800000037997961f *
                                   CTimer::ms_fTimeStep));
        clearStandingFlags();
    } else {
        clearStandingFlags();
        addInWaterEvent(0.75f);
    }
    float drag = std::pow(0.8999999761581421f, CTimer::ms_fTimeStep);
    m_vecMoveSpeed.x *= drag;
    m_vecMoveSpeed.y *= drag;
    if (m_vecMoveSpeed.z < 0.0f)
        m_vecMoveSpeed.z *= drag;
}

// 0x598670
void CPed::GetTransformedBonePosition(RwV3d& pos, uint32 bone,
                                      bool update) {
    if (update && !m_nPedFlags.bCalledPreRender) {
        ext_UpdateRpHAnim(this);
        m_nPedFlags.bCalledPreRender = 1;
    }
    if (m_nPedFlags.bCalledPreRender) {
        void* hierarchy = ext_GetAnimHierarchyFromSkinClump(m_pRwObject);
        int32 index = ext_RpHAnimIDGetIndex(
            hierarchy, static_cast<int32>(bone));
        void* matrices = ext_RpHAnimHierarchyGetMatrixArray(hierarchy);
        ext_RwV3dTransformPoints(
            reinterpret_cast<CVector*>(&pos),
            reinterpret_cast<const CVector*>(&pos), 1,
            static_cast<uint8*>(matrices) + index * 0x40);
    } else {
        CVector result = ext_MatrixTimesVector(
            m_pMat,
            fieldAt<CVector>(ext_aStdBonePosisions, bone * 0xC));
        pos.x = result.x;
        pos.y = result.y;
        pos.z = result.z;
    }
}

// 0x598730
void CPed::ProcessControl() {
    ext_PedAudioService(&m_PedAudioEntity);
    // Molotov flame effect for the player.
    if (m_nPedType <= 1 &&
        m_WeaponSlots[m_nCurrentWeapon].m_eWeaponType ==
            WEAPONTYPE_MOLOTOV) {
        void*& fxSys = reinterpret_cast<void*&>(
            m_WeaponSlots[m_nCurrentWeapon].m_pWeaponFxSys);
        bool showFlame =
            !m_nPedFlags.bDontRender &&
            (fieldAt<uint8>(this, 0x28) & 0x80) &&
            !(m_nPhysicalFlags.bIsInWater &&
              ext_GetTaskSwim(m_pPedIntelligence)) &&
            m_pWeaponClump;
        if (showFlame) {
            if (!fxSys) {
                void* hierarchy =
                    ext_GetAnimHierarchyFromSkinClump(m_pRwObject);
                int32 index = ext_RpHAnimIDGetIndex(hierarchy, 0x18);
                void* matrices =
                    ext_RpHAnimHierarchyGetMatrixArray(hierarchy);
                CVector zero(0.0f, 0.0f, 0.0f);
                fxSys = ext_CreateFxSystem(
                    ext_g_fxMan, "molotov_flame", &zero,
                    static_cast<uint8*>(matrices) + index * 0x40, 0);
                if (fxSys) {
                    ext_FxSetLocalParticles(fxSys, 1);
                    ext_FxCopyParentMatrix(fxSys);
                    ext_FxPlay(fxSys);
                }
            }
        } else if (fxSys) {
            ext_DestroyFxSystem(ext_g_fxMan, fxSys);
            fxSys = nullptr;
        }
    }
    if (m_nPedFlags.bBloodPuddleCreated) {
        if (ext_currArea != 0)
            return;
        if (ext_FindPlayerCoors(-1).z > 950.0f)
            return;
    }
    if (((ext_FrameCounter + fieldAt<uint16>(this, 0x30)) & 0x1F) ==
        0)
        ext_PruneReferences(this);
    {
        int32 alpha = ext_GetClumpAlpha(m_pRwObject);
        if (m_nPedFlags.bFadeOut) {
            alpha -= 8;
            if (alpha < 0)
                alpha = 0;
        } else if (alpha <= 254) {
            alpha += 16;
            if (alpha >= 255)
                alpha = 255;
        }
        ext_SetClumpAlpha(m_pRwObject, alpha);
    }
    uint64& flags0 = fieldAt<uint64>(&m_nPedFlags, 0);
    uint64& flags1 = fieldAt<uint64>(&m_nPedFlags, 8);
    // Head-stuck-in-collision release check (raw flag bits
    // TERAMATI: word0 bits 63/51/53).
    if ((flags0 >> 63) && (flags0 & 0x0008000000000000ull) &&
        !m_pGroundPhysical && !(flags0 & 0x0020000000000000ull) &&
        m_fHitHeadHeight == 99999.9921875f &&
        m_vecMoveSpeed.x * m_vecMoveSpeed.x +
                m_vecMoveSpeed.y * m_vecMoveSpeed.y +
                m_vecMoveSpeed.z * m_vecMoveSpeed.z <
            0.009999999776482582f) {
        if (m_pMyVehicle) {
            void* pedModelInfo =
                ext_ms_modelInfoPtrs[fieldAt<int16>(this, 0x32)];
            void* vehModelInfo = ext_ms_modelInfoPtrs[fieldAt<int16>(
                m_pMyVehicle, 0x32)];
            int32 hits = ext_ProcessColModels(
                m_pMat, fieldAt<void*>(pedModelInfo, 0x30),
                reinterpret_cast<CEntity*>(m_pMyVehicle)->m_pMat,
                fieldAt<void*>(vehModelInfo, 0x30), nullptr, nullptr,
                nullptr, false);
            if (hits == 0) {
                flags0 &= 0x7FFFFFFFFFFFFFFFull;
                m_pNOCollisionVehicle = nullptr;
            }
        } else {
            flags0 &= 0x7FFFFFFFFFFFFFFFull;
        }
    }
    if ((flags0 & 0x0020000000000000ull) &&
        (flags1 & 0x0000010000000000ull) &&
        m_fHitHeadHeight > positionOf(*this).z + 1.5f)
        flags0 &= 0xFFDFFFFFFFFFFFFFull;
    // Per-frame flag reset (raw masks TERAMATI).
    flags0 &= 0xFFF7FFFEFFFFFFFDull;
    flags1 &= 0xFFEFBEFF7FFFFFFEull;
    m_nPhysicalFlags.bIsInWater = 0;
    m_fHitHeadHeight = 99999.9921875f;
    auto decayGunFlash = [](int16& value, int16 rate) {
        if (value >= 1) {
            uint32 dec = static_cast<uint32>(
                             CTimer::ms_fTimeStep / 50.0f * 1000.0f) *
                         static_cast<uint32>(rate);
            value = dec < static_cast<uint32>(value)
                        ? static_cast<int16>(value - dec)
                        : 0;
        }
    };
    decayGunFlash(fieldAt<int16>(this, 0x670),
                  fieldAt<int16>(this, 0x672));
    decayGunFlash(fieldAt<int16>(this, 0x674),
                  fieldAt<int16>(this, 0x676));
    if (!m_nPedFlags.bIsStanding) {
        flags0 &= 0xFFD7FFFEFFFFFFFDull;
        flags1 &= 0xFFEFBEFF7FFFFFFEull;
    }
    if (CharCreatedBy == 2 && ext_FindPlayerPed(-1) != this) {
        CPed* player = ext_FindPlayerPed(-1);
        int32 groupIndex =
            fieldAt<int32>(player->m_pPlayerData, 0x4C);
        void* membership = ext_ms_groups + groupIndex * 0x4A0 + 0x10;
        if (ext_GroupIsMember(membership, this))
            flags1 &= ~0x0000010000000000ull;
    }
    ProcessBuoyancy();
    if (m_pPlayerData) {
        int8& counter = fieldAt<int8>(m_pPlayerData, 0xA8);
        if (m_nPhysicalFlags.bIsInWater &&
            fieldAt<uint8>(m_pPlayerData, 0xAA) >= 0x33) {
            if (counter <= 99)
                counter++;
        } else if (counter - 1 >= 0) {
            counter--;
        }
    }
    if (!ext_bForceProcessControl && m_nPedFlags.bIsStanding &&
        m_pGroundPhysical &&
        ((fieldAt<uint8>(m_pGroundPhysical, 0x28) & 0x20) ||
         ((fieldAt<uint8>(m_pGroundPhysical, 0x5A) & 7) == 2 &&
          fieldAt<int32>(m_pGroundPhysical, 0x738) == 6))) {
        fieldAt<uint64>(this, 0x28) |= 0x40;
        return;
    }
    ext_IntelligenceProcessFirst(m_pPedIntelligence);
    if (!m_nPedFlags.bIsStanding && m_vecMoveSpeed.z > 0.25f) {
        if (m_pPlayerData) {
            m_vecMoveSpeed.z = 0.25f;
        } else {
            float drag = std::pow(0.949999988079071f,
                                  CTimer::ms_fTimeStep);
            m_vecMoveSpeed.x *= drag;
            m_vecMoveSpeed.y *= drag;
            m_vecMoveSpeed.z *= drag;
        }
    }
    bool idleSkip = m_nPedType >= 2 && m_nPedFlags.bIsStanding &&
                    m_vecMoveSpeed.x == 0.0f &&
                    m_vecMoveSpeed.y == 0.0f &&
                    m_vecMoveSpeed.z == 0.0f &&
                    m_eMoveState <= PEDMOVE_STILL &&
                    m_extractedVelocity.x == 0.0f &&
                    m_extractedVelocity.y == 0.0f &&
                    m_nPedState != 41 && !m_nPedFlags.bInVehicle &&
                    !m_pGroundPhysical;
    if (idleSkip)
        SkipPhysics();
    else
        CPhysical::ProcessControl();
    RequestDelayedWeapon();
    PlayFootSteps();
    flags1 &= 0xFFEFFFFFFFFF7FFFull;
    ext_IntelligenceProcess(m_pPedIntelligence);
    if (m_nPedState != 55)
        CalculateNewVelocity();
    UpdatePosition();
    SetMoveAnim();
    flags1 &= ~0xF0000ull;
    if ((m_nPedFlags.bPedIsBleeding || BleedingFrames != 0) &&
        ext_LocalisationBlood() && !m_nPedFlags.bIsTalking) {
        if (BleedingFrames > 0)
            BleedingFrames--;
        if ((ext_FrameCounter & 3) == 0) {
            CVector pos = positionOf(*this);
            CVector camPos = positionOf(
                *reinterpret_cast<CEntity*>(ext_TheCamera));
            float dx = pos.x - camPos.x;
            float dy = pos.y - camPos.y;
            float dz = pos.z - camPos.z;
            if (dx * dx + dy * dy + dz * dz < 2500.0f &&
                m_pMat) {
                float size = 0.15000000596046448f +
                             static_cast<float>(std::rand() & 0x7F) *
                                 0.001500000013038516f;
                CVector shadowPos(
                    m_pMat->tx +
                        static_cast<float>((std::rand() & 0x7F) - 64) *
                            0.007000000216066837f,
                    m_pMat->ty +
                        static_cast<float>((std::rand() & 0x7F) - 64) *
                            0.007000000216066837f,
                    m_pMat->tz + 1.0f);
                ext_AddPermanentShadow(
                    1, ext_gpBloodPoolTex, &shadowPos, size, 0.0f,
                    0.0f, -size, 255, 200, 0, 0, 4.0f,
                    static_cast<uint32>((std::rand() & 0xFFF) + 2000),
                    1.0f);
            }
        }
    }
    if (m_nPedFlags.bInVehicle && !m_pMyVehicle) {
        m_nPedFlags.bInVehicle = 0;
        ext_UpdatePedCount(this, 0);
    } else {
        ext_UpdatePedCount(this, m_nPedFlags.bInVehicle ? 1 : 0);
    }
    if (((ext_FrameCounter + fieldAt<uint16>(this, 0x30)) &
         0x3FFF) == 0 &&
        m_nPedFlags.bCanExitCar)
        Say(0x51, 0, 1.0f, 0, 0, 0);
    if (m_WeaponSlots[m_nCurrentWeapon].m_eWeaponType ==
            WEAPONTYPE_CHAINSAW &&
        m_nPedState != 16 && !m_nPedFlags.bIsTalking &&
        !ext_GetTaskSwim(m_pPedIntelligence))
        ext_WeaponAudioAddEvent(&m_PedWeaponAudioEntity, 0x99);
    ext_WeaponAudioService(&m_PedWeaponAudioEntity);
}

// 0x598FA0
void CPed::RequestDelayedWeapon() {
    if (m_eDelayedWeapon == WEAPONTYPE_UNIDENTIFIED)
        return;
    void* info = ext_GetWeaponInfo(m_eDelayedWeapon, 1);
    int32 modelId = fieldAt<int32>(info, 0xC);
    info = ext_GetWeaponInfo(m_eDelayedWeapon, 1);
    int32 modelId2 = fieldAt<int32>(info, 0x10);
    if (modelId != -1)
        ext_RequestModel(modelId, 8);
    if (modelId2 != -1)
        ext_RequestModel(modelId2, 8);
    auto loaded = [](int32 model) {
        return model == -1 ||
               fieldAt<uint8>(ext_ms_aInfoForModel + model * 0x14,
                              0x10) == 1;
    };
    if (!loaded(modelId) || !loaded(modelId2))
        return;
    GiveWeapon(m_eDelayedWeapon, m_delayedAmmo, false);
    m_eDelayedWeapon = WEAPONTYPE_UNIDENTIFIED;
}

// 0x599078
void CPed::PlayFootSteps() {
    CAnimBlendAssociation* first =
        ext_RpAnimBlendClumpGetFirstAssociation(m_pRwObject);
    bool firstAnimIsMove = first->m_animId < 3;
    if (m_nPedFlags.bDoBloodyFootprints) {
        uint32 timer = fieldAt<uint32>(this, 0x92C) - 1;
        if (timer <= 0x12A) {
            fieldAt<uint32>(this, 0x92C) = timer;
            if (timer == 0)
                m_nPedFlags.bDoBloodyFootprints = 0;
        }
    }
    auto landCheck = [this]() {
        if (!m_nPedFlags.bIsLooking)
            return;
        void* task = ext_GetSimplestActiveTask(
            static_cast<uint8*>(static_cast<void*>(
                                     m_pPedIntelligence)) +
            0x8);
        using GetTypeFn = int32 (*)(void*);
        auto getType = reinterpret_cast<GetTypeFn>(
            fieldAt<void*>(*static_cast<void***>(task), 0x28));
        if (getType(task) != 0xF2)
            return;
        if (ext_RightFootLanded(task))
            DoFootLanded(false, 1);
        else if (ext_LeftFootLanded(task))
            DoFootLanded(true, 1);
    };
    if (!m_nPedFlags.bIsStanding)
        return;
    if (!first) {
        landCheck();
        return;
    }
    float otherBlend = 0.0f;
    float moveBlend = 0.0f;
    CAnimBlendAssociation* moveAssoc = nullptr;
    for (CAnimBlendAssociation* assoc = first; assoc;
         assoc = ext_RpAnimBlendGetNextAssociation(assoc)) {
        if (assoc->m_bitsFlag & 0x100) {
            moveAssoc = assoc;
            moveBlend += assoc->m_fBlendAmount;
        } else if (assoc->m_bitsFlag & 0x400) {
            continue;
        } else if (assoc->m_animId == 0xDF) {
            continue;
        } else if ((assoc->m_bitsFlag & 0x10) ||
                   !m_nPedFlags.bIsDucking) {
            otherBlend += assoc->m_fBlendAmount;
        }
    }
    if (otherBlend >= 1.0f || moveBlend <= 0.5f || !moveAssoc) {
        landCheck();
        return;
    }
    float totalTime =
        fieldAt<float>(moveAssoc->m_pAnimBlendHierarchy, 0x18);
    float t1 = totalTime * 0.06666667014360428f;
    float t2 = totalTime * 0.5f + t1;
    if (!m_nPedFlags.bIsDucking) {
        t1 += 0.20000000298023224f;
        t2 += 0.20000000298023224f;
    }
    uint8 audioByte = fieldAt<uint8>(this, 0x228);
    auto footstepVolumePitch = [this](float& volume, float& pitch) {
        if (m_nPedFlags.bIsDucking) {
            volume = -18.0f;
            pitch = 0.800000011920929f;
            return;
        }
        if (m_eMoveState == PEDMOVE_RUN) {
            volume = -6.0f;
            pitch = 1.100000023841858f;
        } else if (m_eMoveState == PEDMOVE_SPRINT) {
            volume = 0.0f;
            pitch = 1.2000000476837158f;
        } else {
            volume = -12.0f;
            pitch = 0.8999999761581421f;
        }
        if (m_motionAnimGroup == 0x45) {
            volume -= 6.0f;
            pitch -= 0.10000000149011612f;
        }
    };
    auto normalFootstep = [&](int32 event, bool left) {
        float volume, pitch;
        footstepVolumePitch(volume, pitch);
        if (audioByte)
            ext_PedAudioAddEvent(&m_PedAudioEntity, event, volume,
                                 pitch, nullptr, 0, 0, 0);
        DoFootLanded(left, firstAnimIsMove ? 1 : 0);
    };

    // Player-stats peds use surface adhesion instead.
    if (reinterpret_cast<uint8*>(m_pPedStats) ==
        ext_ms_apPedStats + 0x820) {
        alignas(4) uint8 colour[4];
        ext_RGBAConstruct(colour, 0xAA, 0xA5, 0x8C, 255);
        bool animIdZero = moveAssoc->m_animId == 0;
        uint32 group = ext_GetAdhesionGroup(
            ext_g_surfaceInfos, m_LastMaterialToHaveBeenStandingOn);
        bool scaled = false;
        if (group == 5) {
            m_extractedVelocity.x *= 0.30000001192092896f;
            m_extractedVelocity.y *= 0.30000001192092896f;
            scaled = true;
        } else if (group == 4) {
            if ((std::rand() & 0x3F) == 0) {
                landCheck();
                return;
            }
            m_extractedVelocity.x *= 0.20000000298023224f;
            m_extractedVelocity.y *= 0.20000000298023224f;
            scaled = true;
        } else if (group == 3 && (std::rand() & 0x7F) != 0) {
            m_extractedVelocity.x *= 0.5f;
            m_extractedVelocity.y *= 0.5f;
        }
        if (scaled) {
            if (m_nPedFlags.bIsLooking)
                landCheck();
            return;
        }
        float currentTime = moveAssoc->m_fCurrentTime;
        float timeStep = moveAssoc->m_fTimeStep;
        int32 event;
        if (currentTime > 0.0f && currentTime - timeStep <= 0.0f) {
            event = 0x38;
        } else {
            float threshold = animIdZero ? 0.5f : 0.3333333432674408f;
            if (currentTime <= threshold ||
                currentTime - timeStep > threshold) {
                landCheck();
                return;
            }
            event = 0x39;
        }
        if (!audioByte) {
            landCheck();
            return;
        }
        float volume = std::log10(0.5f) * 20.0f;
        float pitch = animIdZero ? 0.75f : 1.0f;
        ext_PedAudioAddEvent(&m_PedAudioEntity, event, volume, pitch,
                             nullptr, 0, 0, 0);
        if (m_nPedFlags.bIsLooking)
            landCheck();
        return;
    }

    float currentTime = moveAssoc->m_fCurrentTime;
    float timeStep = moveAssoc->m_fTimeStep;
    if (currentTime >= t1 && currentTime - timeStep < t1) {
        // Quiet-sound event for the sneaking player.
        float soundRadius = -1.0f;
        if (m_nPedType <= 1 && m_pPlayerData) {
            bool balaclava = ext_GetIsWearingBalaclava(
                fieldAt<void*>(m_pPlayerData, 0x8));
            if (m_eMoveState == 5 || m_eMoveState == PEDMOVE_RUN) {
                float blendRatio =
                    fieldAt<float>(m_pPlayerData, 0x20);
                if (blendRatio >= 2.0f) {
                    soundRadius = balaclava ? 55.0f : 45.0f;
                } else if (blendRatio > 1.100000023841858f &&
                           balaclava) {
                    soundRadius = (blendRatio - 1.0f) * 20.0f + 30.0f;
                } else if (blendRatio > 1.5f) {
                    soundRadius = (blendRatio - 1.0f) * 15.0f + 30.0f;
                }
            } else if (m_eMoveState == PEDMOVE_SPRINT) {
                soundRadius = balaclava ? 65.0f : 55.0f;
            }
        }
        if (soundRadius > 0.0f) {
            alignas(8) uint8 event[0x40]; // CEventSoundQuiet
            ext_EventEditableResponseConstruct(event);
            *reinterpret_cast<void**>(event) =
                ext_EventSoundQuietVTable + 0x10;
            CEntity*& eventEntity =
                fieldAt<CEntity*>(event, 0x18);
            eventEntity = this;
            fieldAt<float>(event, 0x20) = soundRadius;
            fieldAt<int32>(event, 0x24) = -1;
            fieldAt<uint64>(event, 0x2C) = 0;
            ext_RegisterReference(this, &eventEntity);
            if (fieldAt<int32>(event, 0x24) == -1) {
                fieldAt<uint32>(event, 0x24) =
                    CTimer::m_snTimeInMilliseconds;
                fieldAt<CVector>(event, 0x28) = positionOf(*this);
            }
            ext_EventGroupAdd(ext_GetEventGlobalGroup(), event,
                              false);
            *reinterpret_cast<void**>(event) =
                ext_EventSoundQuietVTable + 0x10;
            if (eventEntity)
                ext_CleanUpOldReference(eventEntity, &eventEntity);
            ext_EventEditableResponseDestruct(event);
        }
        normalFootstep(0x36, true);
    } else if (currentTime >= t2 && currentTime - timeStep < t2) {
        normalFootstep(0x37, false);
    } else {
        landCheck();
    }
}

// 0x59A714
int32 CPed::GetLocalDirection(const CVector2D& dir) {
    float angle = std::atan2(-dir.x, dir.y) - m_fCurrentHeading +
                  0.7853981852531433f;
    while (angle < 0.0f)
        angle += 6.2831854820251465f;
    int32 quadrant =
        static_cast<int32>(angle / 1.5707963705062866f);
    return quadrant % 4;
}

// 0x59AEE4
void CPed::GetBonePosition(RwV3d& pos, uint32 bone, bool update) {
    if (update && !m_nPedFlags.bCalledPreRender) {
        ext_UpdateRpHAnim(this);
        m_nPedFlags.bCalledPreRender = 1;
    }
    if (m_nPedFlags.bCalledPreRender) {
        void* hierarchy = ext_GetAnimHierarchyFromSkinClump(m_pRwObject);
        if (hierarchy) {
            int32 index = ext_RpHAnimIDGetIndex(
                hierarchy, static_cast<int32>(bone));
            void* matrices =
                ext_RpHAnimHierarchyGetMatrixArray(hierarchy);
            uint8* matrix =
                static_cast<uint8*>(matrices) + index * 0x40;
            pos.x = fieldAt<float>(matrix, 0x30);
            pos.y = fieldAt<float>(matrix, 0x34);
            pos.z = fieldAt<float>(matrix, 0x38);
        } else {
            CVector pedPos = positionOf(*this);
            pos.x = pedPos.x;
            pos.y = pedPos.y;
            pos.z = pedPos.z;
        }
    } else {
        CVector result = ext_MatrixTimesVector(
            m_pMat,
            fieldAt<CVector>(ext_aStdBonePosisions, bone * 0xC));
        pos.x = result.x;
        pos.y = result.y;
        pos.z = result.z;
    }
}

// 0x59AFC8
bool CPed::IsAlive() const { return (m_nPedState & ~1) != 54; }

// 0x59AFDC
bool CPed::IsPedShootable() { return m_nPedState < 47; }

// 0x59AFEC
bool CPed::UseGroundColModel() {
    uint32 state = static_cast<uint32>(m_nPedState) - 42;
    if (state > 13)
        return false;
    return (0x3009u >> state) & 1;
}

// 0x59B018
bool CPed::CanSetPedState() {
    uint32 state = static_cast<uint32>(m_nPedState) - 54;
    if (state > 9)
        return true;
    return (0x194u >> state) & 1;
}

// 0x59B044
bool CPed::CanBeArrested() {
    uint32 state = static_cast<uint32>(m_nPedState) - 54;
    if (state > 9)
        return true;
    return (0x15Cu >> state) & 1;
}

// 0x59B070
bool CPed::CanStrafeOrMouseControl() {
    if (static_cast<uint32>(m_nPedState) > 41)
        return false;
    return (0x021000430303ull >> m_nPedState) & 1;
}

// 0x59B0D8
uint8 CPed::CanBeDeleted() {
    // Gate is flags word bit 8 (bInVehicle), TERAMATI
    // disasm 0x59B0E8 ldrb [this+0x585]/tbnz #0 + r13 A/B
    // fail orig=0 rev=1 with fixture byte 0x585=1; the
    // bIsTalking (bit 7) reading was wrong.
    if (m_nPedFlags.bInVehicle)
        return 0;
    CPed* player = ext_FindPlayerPed(-1);
    int32 groupIndex = fieldAt<int32>(player->m_pPlayerData, 0x4C);
    void* membership = ext_ms_groups + groupIndex * 0x4A0 + 0x10;
    if (ext_GroupIsFollower(membership, this))
        return 0;
    if (CharCreatedBy == 3 || CharCreatedBy == 2)
        return 0;
    return 1;
}

// 0x59B150
uint8 CPed::CanBeDeletedEvenInVehicle() {
    return CharCreatedBy != 3 && CharCreatedBy != 2;
}

namespace {
// Create a clump from a model info via its virtual
// CreateInstance (vtable +0x58, TERAMATI).
void* createModelInstance(void* modelInfo) {
    using Fn = void* (*)(void*);
    auto fn = reinterpret_cast<Fn>(
        fieldAt<void*>(*static_cast<void***>(modelInfo), 0x58));
    return fn(modelInfo);
}
void destroyClump(void* clump) {
    void* atomic = ext_GetFirstAtomic(clump);
    if (atomic &&
        ext_RpSkinGeometryGetSkin(fieldAt<void*>(atomic, 0x30)))
        ext_RpClumpForAllAtomics(clump, ext_AtomicRemoveAnimFromSkinCB,
                                 nullptr);
    ext_RpClumpDestroy(clump);
}
} // namespace

// 0x59B174
void CPed::AddWeaponModel(int32 modelId) {
    if (modelId == -1)
        return;
    if (m_WeaponSlots[m_nCurrentWeapon].m_bDontPlaceInHand)
        return;
    void* modelInfo = ext_ms_modelInfoPtrs[modelId];
    if (m_pWeaponClump)
        RemoveWeaponModel(-1);
    m_pWeaponClump = static_cast<RpClump*>(
        createModelInstance(modelInfo));
    m_pWeaponFlashFrame = static_cast<RwFrame*>(
        m_pWeaponClump
            ? ext_GetFrameFromName(m_pWeaponClump, "gunflash")
            : nullptr);
    ext_ModelInfoAddRef(modelInfo);
    WeaponModelInHand = modelId;
    if (m_nPedType <= 1 && modelId == 0x158 &&
        m_WeaponSlots[m_nCurrentWeapon].m_eWeaponType ==
            WEAPONTYPE_MOLOTOV &&
        !m_WeaponSlots[m_nCurrentWeapon].m_pWeaponFxSys) {
        void* hierarchy = ext_GetAnimHierarchyFromSkinClump(m_pRwObject);
        int32 index = ext_RpHAnimIDGetIndex(hierarchy, 0x18);
        void* matrices = ext_RpHAnimHierarchyGetMatrixArray(hierarchy);
        CVector zero(0.0f, 0.0f, 0.0f);
        void* fxSys = ext_CreateFxSystem(
            ext_g_fxMan, "molotov_flame", &zero,
            static_cast<uint8*>(matrices) + index * 0x40, 0);
        m_WeaponSlots[m_nCurrentWeapon].m_pWeaponFxSys =
            static_cast<FxSystem_c*>(fxSys);
        if (fxSys) {
            ext_FxSetLocalParticles(fxSys, 1);
            ext_FxCopyParentMatrix(fxSys);
            ext_FxPlay(fxSys);
        }
    }
}

// 0x59B2B4
void CPed::RemoveWeaponModel(int32 modelId) {
    if (m_nPedType <= 1) {
        void*& fxSys = reinterpret_cast<void*&>(
            m_WeaponSlots[m_nCurrentWeapon].m_pWeaponFxSys);
        if (fxSys) {
            ext_DestroyFxSystem(ext_g_fxMan, fxSys);
            fxSys = nullptr;
        }
    }
    if (m_pWeaponClump &&
        (modelId == -1 ||
         ext_GetClumpModelInfo(m_pWeaponClump) ==
             ext_ms_modelInfoPtrs[modelId])) {
        ext_ModelInfoRemoveRef(ext_GetClumpModelInfo(m_pWeaponClump));
        destroyClump(m_pWeaponClump);
        m_pWeaponClump = nullptr;
        m_pWeaponFlashFrame = nullptr;
    }
    fieldAt<int16>(this, 0x670) = 0;
    WeaponModelInHand = -1;
    fieldAt<int16>(this, 0x674) = 0;
}

// 0x59B38C
void CPed::AddGogglesModel(int32 modelId, bool* effectFlag) {
    if (modelId == -1)
        return;
    void* modelInfo = ext_ms_modelInfoPtrs[modelId];
    if (m_pGogglesClump)
        RemoveGogglesModel();
    m_pGogglesClump = static_cast<RpClump*>(
        createModelInstance(modelInfo));
    ext_ModelInfoAddRef(modelInfo);
    m_pbGogglesEffect = effectFlag;
    *effectFlag = true;
}

// 0x59B400
void CPed::RemoveGogglesModel() {
    if (!m_pGogglesClump)
        return;
    ext_ModelInfoRemoveRef(ext_GetClumpModelInfo(m_pGogglesClump));
    destroyClump(m_pGogglesClump);
    m_pGogglesClump = nullptr;
    if (m_pbGogglesEffect) {
        *m_pbGogglesEffect = false;
        m_pbGogglesEffect = nullptr;
    }
}

// 0x59B474
void CPed::PutOnGoggles() {
    int32 slot = fieldAt<int32>(
        ext_GetWeaponInfo(WEAPONTYPE_INFRARED, 1), 0x14);
    eWeaponType type = m_WeaponSlots[slot].m_eWeaponType;
    if ((type & ~1) != WEAPONTYPE_NIGHTVISION)
        return;
    int32 modelId =
        fieldAt<int32>(ext_GetWeaponInfo(type, 1), 0xC);
    if (modelId != -1) {
        bool* effect = type == WEAPONTYPE_INFRARED
                           ? &ext_bInfraredVision
                           : &ext_bNightVision;
        AddGogglesModel(modelId, effect);
    }
    m_WeaponSlots[slot].m_bDontPlaceInHand = true;
    if (slot == m_nCurrentWeapon)
        RemoveWeaponModel(modelId);
}

// 0x59B5A8
void CPed::TakeOffGoggles() {
    int32 slot = fieldAt<int32>(
        ext_GetWeaponInfo(WEAPONTYPE_INFRARED, 1), 0x14);
    eWeaponType type = m_WeaponSlots[slot].m_eWeaponType;
    if ((type & ~1) != WEAPONTYPE_NIGHTVISION)
        return;
    int32 modelId =
        fieldAt<int32>(ext_GetWeaponInfo(type, 1), 0xC);
    RemoveGogglesModel();
    m_WeaponSlots[slot].m_bDontPlaceInHand = false;
    if (slot == m_nCurrentWeapon)
        AddWeaponModel(modelId);
}

// 0x59B62C
void CPed::GiveDelayedWeapon(eWeaponType type, uint32 ammo) {
    if (m_nPedType >= 2) {
        void* task = ext_GetTaskHold(m_pPedIntelligence, false);
        if (task && fieldAt<void*>(task, 0x10) &&
            fieldAt<uint8>(task, 0x24) == 6)
            DropEntityThatThisPedIsHolding(1);
    }
    if (m_eDelayedWeapon == WEAPONTYPE_UNIDENTIFIED) {
        m_eDelayedWeapon = type;
        m_delayedAmmo = ammo;
        RequestDelayedWeapon();
    }
}

// 0x59B6BC
void CPed::DropEntityThatThisPedIsHolding(uint8 deleteEntity) {
    void* taskManager =
        static_cast<uint8*>(static_cast<void*>(m_pPedIntelligence)) +
        0x8;
    void* task = ext_FindActiveTaskByType(taskManager, 0x133);
    if (!task)
        task = ext_FindActiveTaskByType(taskManager, 0x134);
    if (!task)
        task = ext_FindActiveTaskByType(taskManager, 0x135);
    if (!task)
        return;
    CEntity* held = fieldAt<CEntity*>(task, 0x10);
    ext_DropEntity(task, this, true);
    if (!deleteEntity || !held)
        return;
    if ((fieldAt<uint8>(held, 0x5A) & 7) == 4 &&
        fieldAt<uint8>(held, 0x1A0) == 2)
        return;
    // Virtual slot 9 (DeleteRwObject) then CWorld::Remove then
    // the deleting destructor (vtable +0x8), TERAMATI.
    using Fn = void (*)(CEntity*);
    auto deleteRw = reinterpret_cast<Fn>(
        fieldAt<void*>(*reinterpret_cast<void***>(held), 0x48));
    deleteRw(held);
    ext_WorldRemove(held);
    auto deletingDtor = reinterpret_cast<Fn>(
        fieldAt<void*>(*reinterpret_cast<void***>(held), 0x8));
    deletingDtor(held);
}

// 0x59B78C
int32 CPed::GetWeaponSlot(eWeaponType type) {
    return fieldAt<int32>(ext_GetWeaponInfo(type, 1), 0x14);
}

// 0x59B7B0
void CPed::SetCurrentWeapon(int32 slot) {
    if (slot == -1)
        return;
    eWeaponType currentType =
        m_WeaponSlots[m_nCurrentWeapon].m_eWeaponType;
    if (m_nCurrentWeapon != 0 && currentType == WEAPONTYPE_UNARMED) {
        RemoveWeaponModel(fieldAt<int32>(
            ext_GetWeaponInfo(currentType, 1), 0xC));
        currentType = m_WeaponSlots[m_nCurrentWeapon].m_eWeaponType;
    }
    if (currentType != WEAPONTYPE_UNARMED)
        RemoveWeaponModel(fieldAt<int32>(
            ext_GetWeaponInfo(currentType, 1), 0xC));
    m_nCurrentWeapon = static_cast<int8>(slot);
    if (m_pPlayerData)
        fieldAt<int8>(m_pPlayerData, 0x2C) =
            static_cast<int8>(slot);
    if (m_WeaponSlots[slot].m_eWeaponType != WEAPONTYPE_UNARMED)
        AddWeaponModel(fieldAt<int32>(
            ext_GetWeaponInfo(
                m_WeaponSlots[m_nCurrentWeapon].m_eWeaponType, 1),
            0xC));
}

// 0x59B86C
void CPed::SetCurrentWeapon(eWeaponType type) {
    SetCurrentWeapon(GetWeaponSlot(type));
}

// 0x59B8A0
void CPed::GrantAmmo(eWeaponType type, uint32 ammo) {
    int32 slot = GetWeaponSlot(type);
    if (slot == -1)
        return;
    CWeapon& weapon = m_WeaponSlots[slot];
    int32 total = weapon.m_nAmmoTotal + static_cast<int32>(ammo);
    weapon.m_nAmmoTotal = total < 99999 ? total : 99999;
    if (total >= 1 && weapon.m_eState == WEAPONSTATE_OUT_OF_AMMO)
        weapon.m_eState = WEAPONSTATE_READY;
}

// 0x59B918
void CPed::SetAmmo(eWeaponType type, uint32 ammo) {
    int32 slot = GetWeaponSlot(type);
    if (slot == -1)
        return;
    CWeapon& weapon = m_WeaponSlots[slot];
    int32 total = static_cast<int32>(ammo) < 99999
                      ? static_cast<int32>(ammo)
                      : 99999;
    weapon.m_nAmmoTotal = total;
    if (total < weapon.m_nAmmoInClip)
        weapon.m_nAmmoInClip = total;
    if (weapon.m_eState == WEAPONSTATE_OUT_OF_AMMO && ammo >= 1)
        weapon.m_eState = WEAPONSTATE_READY;
}

// 0x59B998
void CPed::ClearWeapon(eWeaponType type) {
    int32 slot = GetWeaponSlot(type);
    if (slot == -1 || m_WeaponSlots[slot].m_eWeaponType != type)
        return;
    if (slot == m_nCurrentWeapon)
        SetCurrentWeapon(GetWeaponSlot(WEAPONTYPE_UNARMED));
    ext_WeaponShutdown(&m_WeaponSlots[slot]);
    if ((type | 1) == WEAPONTYPE_INFRARED)
        RemoveGogglesModel();
}

// 0x59BA38
bool CPed::DoWeHaveWeaponAvailable(eWeaponType type) {
    int32 slot = GetWeaponSlot(type);
    return slot != -1 && m_WeaponSlots[slot].m_eWeaponType == type;
}

// 0x59BA8C
void CPed::RemoveWeaponWhenEnteringVehicle(int32 vehicleType) {
    if (m_pPlayerData)
        fieldAt<uint16>(m_pPlayerData, 0x48) |= 0x800;
    if (m_eStoredWeapon != WEAPONTYPE_UNIDENTIFIED)
        return;
    if (m_nPedType <= 1) {
        void* playerInfo = ext_GetPlayerInfoForThisPlayerPed(this);
        if (fieldAt<uint8>(playerInfo, 0x18F)) {
            eWeaponType slot4 = m_WeaponSlots[4].m_eWeaponType;
            bool switchToSlot4 =
                slot4 == 28 || slot4 == 32 ||
                (vehicleType != 1 && slot4 == 29);
            if (switchToSlot4 && m_WeaponSlots[4].m_nAmmoTotal > 0) {
                m_eStoredWeapon =
                    m_WeaponSlots[m_nCurrentWeapon].m_eWeaponType;
                SetCurrentWeapon(
                    GetWeaponSlot(m_WeaponSlots[4].m_eWeaponType));
                return;
            }
            if (vehicleType == 1) {
                bool switchToSlot2 =
                    (m_WeaponSlots[3].m_eWeaponType == 26 &&
                     m_WeaponSlots[3].m_nAmmoTotal > 0) ||
                    (m_WeaponSlots[2].m_eWeaponType == 22 &&
                     m_WeaponSlots[2].m_nAmmoTotal >= 1);
                if (switchToSlot2) {
                    m_eStoredWeapon =
                        m_WeaponSlots[m_nCurrentWeapon].m_eWeaponType;
                    SetCurrentWeapon(GetWeaponSlot(
                        m_WeaponSlots[2].m_eWeaponType));
                    return;
                }
            }
        }
    }
    RemoveWeaponModel(fieldAt<int32>(
        ext_GetWeaponInfo(
            m_WeaponSlots[m_nCurrentWeapon].m_eWeaponType, 1),
        0xC));
}

// 0x59BBC4
void CPed::ReplaceWeaponWhenExitingVehicle() {
    if (m_pPlayerData)
        fieldAt<uint16>(m_pPlayerData, 0x48) &= ~0x800u;
    if (m_nPedType <= 1 &&
        m_eStoredWeapon != WEAPONTYPE_UNIDENTIFIED) {
        SetCurrentWeapon(GetWeaponSlot(m_eStoredWeapon));
        m_eStoredWeapon = WEAPONTYPE_UNIDENTIFIED;
        return;
    }
    AddWeaponModel(fieldAt<int32>(
        ext_GetWeaponInfo(
            m_WeaponSlots[m_nCurrentWeapon].m_eWeaponType, 1),
        0xC));
}

// 0x59BC54
void CPed::RemoveWeaponForScriptedCutscene() {
    m_eStoredWeapon = m_WeaponSlots[m_nCurrentWeapon].m_eWeaponType;
    SetCurrentWeapon(0);
}

// 0x59BC6C
void CPed::ReplaceWeaponForScriptedCutscene() {
    if (m_eStoredWeapon == WEAPONTYPE_UNIDENTIFIED)
        return;
    SetCurrentWeapon(GetWeaponSlot(m_eStoredWeapon));
    m_eStoredWeapon = WEAPONTYPE_UNIDENTIFIED;
}

// 0x59BCB0
bool CPed::DoGunFlash(int32 duration, bool second) {
    if (!m_pWeaponClump || !m_pWeaponFlashFrame)
        return false;
    int16 start = static_cast<int16>(m_sGunFlashBlendStart);
    if (second) {
        fieldAt<int16>(this, 0x674) = start;
        fieldAt<int16>(this, 0x676) =
            static_cast<int16>(start / duration);
    } else {
        fieldAt<int16>(this, 0x670) = start;
        fieldAt<int16>(this, 0x672) =
            static_cast<int16>(start / duration);
    }
    float angle = static_cast<float>(std::rand()) *
                      4.656612873077393e-10f * 720.0f -
                  360.0f;
    ext_RwMatrixRotate(
        reinterpret_cast<uint8*>(m_pWeaponFlashFrame) + 0x20,
        ext_XaxisIK, angle, 1);
    return true;
}

// 0x59BD58
void CPed::SetGunFlashAlpha(bool second) {
    if (!m_pWeaponFlashFrame)
        return;
    int16& value = fieldAt<int16>(this, second ? 0x674 : 0x670);
    if (fieldAt<int16>(this, 0x670) < 0 &&
        fieldAt<int16>(this, 0x674) < 0)
        return;
    void* object = ext_GetFirstObject(m_pWeaponFlashFrame);
    if (object) {
        int32 alpha = value * 0x15E / m_sGunFlashBlendStart;
        if (value < 1)
            alpha = 0;
        else if (alpha > 255)
            alpha = 255;
        ext_SetComponentAtomicAlpha(object, alpha);
        fieldAt<uint8>(object, 0x2) = 4;
    }
    if (value == 0)
        value = -1;
}

// 0x59BE2C
void CPed::ResetGunFlashAlpha() {
    if (!m_pWeaponFlashFrame)
        return;
    void* object = ext_GetFirstObject(m_pWeaponFlashFrame);
    if (!object)
        return;
    fieldAt<uint8>(object, 0x2) = 0;
    ext_SetComponentAtomicAlpha(object, 0);
}

// 0x59BE58
int8 CPed::GetWeaponSkill(eWeaponType type) {
    if (type < 22 || type > 32)
        return 1;
    if (m_nPedType <= 1) {
        uint16 statIndex = ext_GetSkillStatIndex(type);
        float stat = ext_GetStatValue(statIndex);
        float req = static_cast<float>(fieldAt<int32>(
            ext_GetWeaponInfo(type, 2), 0x34));
        if (stat >= req)
            return 2;
        stat = ext_GetStatValue(statIndex);
        req = static_cast<float>(fieldAt<int32>(
            ext_GetWeaponInfo(type, 1), 0x34));
        return stat >= req ? 1 : 0;
    }
    if (type == 22 && m_nPedType == 6)
        return 3;
    return static_cast<int8>(m_nWeaponSkill);
}

// 0x59BF24
void CPed::SetWeaponSkill(eWeaponType, int8 skill) {
    if (m_nPedType >= 2)
        m_nWeaponSkill = static_cast<uint8>(skill);
}

// 0x59BF38
float CPed::GetBikeRidingSkill() {
    if (m_pPlayerData) {
        float skill = ext_GetStatValue(0xE5) / 1000.0f;
        return skill < 1.0f ? skill : 1.0f;
    }
    return CharCreatedBy == 2 ? 1.0f : 0.0f;
}

// 0x59BF84
void CPed::ShoulderBoneRotation(RpClump* clump) {
    void* hierarchy = ext_GetAnimHierarchyFromSkinClump(clump);
    auto boneMatrix = [hierarchy](int32 bone) {
        int32 index = ext_RpHAnimIDGetIndex(hierarchy, bone);
        void* matrices = ext_RpHAnimHierarchyGetMatrixArray(hierarchy);
        return static_cast<uint8*>(matrices) + index * 0x40;
    };
    auto rotateShoulder = [&](int32 shoulderBone, int32 sourceBone,
                              int32 parentBone) {
        uint8* shoulder = boneMatrix(shoulderBone);
        uint8* source = boneMatrix(sourceBone);
        std::memcpy(shoulder, source, 0x40);
        CMatrix shoulderMat(
            reinterpret_cast<RwMatrixTag*>(shoulder), false);
        CMatrix parentMat(
            reinterpret_cast<RwMatrixTag*>(boneMatrix(parentBone)),
            false);
        shoulderMat = ext_MatrixMultiply(Invert(parentMat),
                                         shoulderMat);
        float a, b, c;
        shoulderMat.ConvertToEulerAngles(a, b, c, 0x15);
        shoulderMat.ConvertFromEulerAngles(a * 0.5f, b, c, 0x15);
        shoulderMat = ext_MatrixMultiply(parentMat, shoulderMat);
        shoulderMat.UpdateRW();
    };
    rotateShoulder(0x12E, 0x20, 0x1F);
    rotateShoulder(0x12D, 0x16, 0x15);
}

// 0x59C240
void CPed::PreRender() {
    if (m_nPedState != 50)
        PreRenderAfterTest();
}

// 0x59D75C
void CPed::SpecialEntityPreCollisionStuff(CPhysical* entity,
                                          bool arg,
                                          bool& flagA, bool& flagB,
                                          bool& flagC, bool& flagD) {
    auto climbCheck = [this]() {
        if (m_nPedType <= 1 && ext_GetTaskClimb(m_pPedIntelligence))
            m_nPhysicalFlags.bDontProcessCollisionOurSelves = 1;
    };
    uint64 flags0 = fieldAt<uint64>(&m_nPedFlags, 0);
    if ((fieldAt<uint8>(entity, 0x5A) & 7) == 2 &&
        (flags0 >> 63) && reinterpret_cast<CPhysical*>(m_pMyVehicle) == entity) {
        flagA = true;
        climbCheck();
        return;
    }
    if (m_pNOCollisionVehicle == entity ||
        entity->m_pNOCollisionVehicle == this) {
        flagB = true;
        if (!(flags0 & 0x1000000000ull) || (flags0 >> 63))
            m_nPhysicalFlags.bDontProcessCollisionOurSelves = 1;
        climbCheck();
        return;
    }
    if (m_pAttachToEntity == entity ||
        entity->m_pAttachToEntity == this ||
        (m_pAttachToEntity && entity->m_pAttachToEntity)) {
        flagA = true;
        climbCheck();
        return;
    }
    uint32 entityFlags = fieldAt<uint32>(entity, 0x64);
    bool pedFlag4 = fieldAt<uint8>(this, 0x28) & 0x10;
    bool entityFlag4 = fieldAt<uint8>(entity, 0x28) & 0x10;
    if (entityFlags & 0x20) { // bHangingPhysics
        if (entityFlags & 0x40000004u) {
            if (entityFlags & 0x40000000u)
                flagC = true;
            else
                flagA = true;
        } else if (arg || pedFlag4 || entityFlag4) {
            flagD = true;
        }
        m_nPhysicalFlags.bDontProcessCollisionOurSelves = 1;
        climbCheck();
        return;
    }
    if (entityFlags & 0xC0) {
        if (arg || entityFlag4)
            flagB = true;
        else if (pedFlag4)
            flagD = true;
        m_nPhysicalFlags.bDontProcessCollisionOurSelves = 1;
        climbCheck();
        return;
    }
    if ((fieldAt<uint8>(entity, 0x5A) & 7) == 4) {
        if ((fieldAt<uint8>(entity, 0x1A5) & 1) &&
            entity->m_pMat->zz < 0.6600000262260437f) {
            flagB = true;
        } else if (fieldAt<uint16>(entity, 0x32) == 0x156 &&
                   positionOf(*entity).z < positionOf(*this).z) {
            flagB = true;
        } else {
            void* ptr = fieldAt<void*>(entity, 0x1C4);
            bool slow = false;
            if (fieldAt<float>(ptr, 0x14) > 0.0f ||
                (entityFlags & 4)) {
                slow = std::fabs(entity->m_vecMoveSpeed.x) <
                           0.0010000000474974513f &&
                       std::fabs(entity->m_vecMoveSpeed.y) <
                           0.0010000000474974513f &&
                       std::fabs(entity->m_vecMoveSpeed.z) <
                           0.0010000000474974513f;
            }
            if (slow || entityFlag4)
                flagC = true;
            else {
                climbCheck();
                return;
            }
        }
        m_nPhysicalFlags.bDontProcessCollisionOurSelves = 1;
        climbCheck();
        return;
    }
    int16 model = fieldAt<int16>(entity, 0x32);
    if (model == 0x1B9 || model == 0x252 || model == 0x234) {
        flagB = true;
        m_nPhysicalFlags.bDontProcessCollisionOurSelves = 1;
    } else if (entityFlag4) {
        flagC = true;
        m_nPhysicalFlags.bDontProcessCollisionOurSelves = 1;
    }
    climbCheck();
}

// 0x59D97C
uint8 CPed::SpecialEntityCalcCollisionSteps(bool&, bool&) {
    if (m_pAttachToEntity)
        return 1;
    float speedSq = m_vecMoveSpeed.x * m_vecMoveSpeed.x +
                    m_vecMoveSpeed.y * m_vecMoveSpeed.y +
                    m_vecMoveSpeed.z * m_vecMoveSpeed.z;
    if (!m_pPlayerData &&
        CTimer::ms_fTimeStep * CTimer::ms_fTimeStep * speedSq <
            0.09000000357627869f)
        return 1;
    float dist = CTimer::ms_fTimeStep * std::sqrt(speedSq);
    if (m_pPlayerData) {
        if (m_pGroundPhysical) {
            float steps = std::ceil(2.0f * dist / 0.30000001192092896f);
            return static_cast<uint8>(steps < 4.0f ? 4.0f : steps);
        }
        float steps = std::ceil(dist / 0.30000001192092896f);
        return static_cast<uint8>(steps < 2.0f ? 2.0f : steps);
    }
    m_fElasticity *= 2.0f;
    return static_cast<uint8>(
        std::ceil(1.5f * dist / 0.30000001192092896f));
}

// 0x59DA8C
void CPed::SetIdle() {
    if (m_nPedState == 1 || m_nPedState == 9 || m_nPedState == 21)
        return;
    if (m_nPedState == 22)
        m_nPedState = PED_IDLE;
    m_eMoveState = PEDMOVE_STILL;
}

// 0x59DAC8
void CPed::SetLook(float heading) {
    // Gate mask 0x600 = flags bits 9|10 (TERAMATI disasm
    // 0x59DAE0/0x59DBB8 + r13 SetLook A/B fail: fixture
    // bit 8 set, orig still sets m_nPedState, rev returned).
    if (m_nPedFlags.bIsInTheAir || m_nPedFlags.bIsLanding)
        return;
    if ((m_nPedState == 54 || m_nPedState == 55) &&
        m_nPedState <= 0x3F)
        return;
    m_nPedState = static_cast<ePedState>(3);
    if (m_nLookTimer >= CTimer::m_snTimeInMilliseconds)
        return;
    m_nPedFlags.bIsLooking = 1;
    m_nPedFlags.bIsRestoringLook = 0;
    m_fLookHeading = heading;
    if (m_pEntLookEntity)
        ext_CleanUpOldReference(m_pEntLookEntity, &m_pEntLookEntity);
    m_pEntLookEntity = nullptr;
    m_nLookTimer = 0;
    if ((m_nPedState | 8) != 0x3A && !m_nPedFlags.bIsDucking)
        m_ik.m_flags &= ~2u;
}

// 0x59DB98
void CPed::SetLook(CEntity* entity) {
    // Gate mask 0x600 = flags bits 9|10 (TERAMATI disasm
    // 0x59DAE0/0x59DBB8 + r13 SetLook A/B fail: fixture
    // bit 8 set, orig still sets m_nPedState, rev returned).
    if (m_nPedFlags.bIsInTheAir || m_nPedFlags.bIsLanding)
        return;
    if ((m_nPedState == 54 || m_nPedState == 55) &&
        m_nPedState <= 0x3F)
        return;
    m_nPedState = static_cast<ePedState>(2);
    if (m_nLookTimer >= CTimer::m_snTimeInMilliseconds)
        return;
    m_nPedFlags.bIsLooking = 1;
    m_nPedFlags.bIsRestoringLook = 0;
    if (m_pEntLookEntity)
        ext_CleanUpOldReference(m_pEntLookEntity, &m_pEntLookEntity);
    m_pEntLookEntity = entity;
    ext_RegisterReference(entity, &m_pEntLookEntity);
    m_fLookHeading = 999999.0f;
    m_nLookTimer = 0;
    if ((m_nPedState | 8) != 0x3A && !m_nPedFlags.bIsDucking)
        m_ik.m_flags &= ~2u;
}

// 0x59DC80
void CPed::SetLookTimer(uint32 duration) {
    if (CTimer::m_snTimeInMilliseconds > m_nLookTimer)
        m_nLookTimer = CTimer::m_snTimeInMilliseconds + duration;
}

// 0x59DCA4
void CPed::Look() { TurnBody(); }

// 0x59DCA8
bool CPed::TurnBody() {
    if (m_pEntLookEntity) {
        CVector entPos = positionOf(*m_pEntLookEntity);
        CVector pos = positionOf(*this);
        m_fLookHeading = ext_GetRadianAngleBetweenPoints(
            entPos.x, entPos.y, pos.x, pos.y);
    }
    float target = CGeneral::LimitRadianAngle(m_fLookHeading);
    if (m_fCurrentHeading + 3.1415927410125732f < target)
        target -= 6.2831854820251465f;
    else if (m_fCurrentHeading - 3.1415927410125732f > target)
        target += 6.2831854820251465f;
    m_fDesiredHeading = target;
    float diff = m_fCurrentHeading - target;
    bool done = std::fabs(diff) <= 0.05000000074505806f;
    if (!done)
        m_fCurrentHeading += diff / -5.0f;
    m_fLookHeading = target;
    return done;
}

// 0x59DD90
void CPed::Teleport(CVector pos, uint8) {
    if (m_nPedType <= 1) {
        ext_FlushImmediately(m_pPedIntelligence, true);
    } else {
        void* task = ext_FindActiveTaskByType(
            static_cast<uint8*>(static_cast<void*>(
                                     m_pPedIntelligence)) +
                0x8,
            0x2C0);
        if (task)
            ext_FlushImmediately(m_pPedIntelligence, true);
    }
    ext_WorldRemove(this);
    if (m_pMat) {
        m_pMat->tx = pos.x;
        m_pMat->ty = pos.y;
        m_pMat->tz = pos.z;
    } else {
        m_transform.m_translate = pos;
    }
    m_nPedFlags.bIsStanding = 0;
    if (m_pDamageEntity)
        ext_CleanUpOldReference(m_pDamageEntity, &m_pDamageEntity);
    m_pDamageEntity = nullptr;
    ext_WorldAdd(this);
    m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
    m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
}

// 0x59DF64
bool CPed::IsPointerValid() {
    uint8* objects = fieldAt<uint8*>(ext_PedPool, 0);
    int32 index = static_cast<int32>(
        (reinterpret_cast<uint8*>(this) - objects) / 0x9C8);
    if (static_cast<uint32>(index) > 0x8B)
        return false;
    if (fieldAt<void*>(this, 0xD8))
        return true;
    return ext_FindPlayerPed(-1) == this;
}

// 0x59E464
void CPed::RestoreHeadingRate() {
    m_fHeadingChangeRate = m_pPedStats->m_fMaxHeadingChange;
}

// 0x59E474
void CPed::RestoreHeadingRateCB(CAnimBlendAssociation*, void* ped) {
    static_cast<CPed*>(ped)->RestoreHeadingRate();
}

// 0x59E484
void CPed::FlagToDestroyWhenNextProcessed() {
    fieldAt<uint64>(this, 0x28) |= 0x800;
    if (m_nPedFlags.bInVehicle && m_pMyVehicle) {
        if (fieldAt<void*>(m_pMyVehicle, 0x5A0) != this) {
            ext_RemovePassenger(m_pMyVehicle, this);
        } else {
            ext_CleanUpOldReference(
                this,
                reinterpret_cast<CEntity**>(
                    static_cast<uint8*>(
                        static_cast<void*>(m_pMyVehicle)) +
                    0x5A0));
            fieldAt<void*>(m_pMyVehicle, 0x5A0) = nullptr;
            if (m_nPedType <= 1 &&
                (fieldAt<uint8>(m_pMyVehicle, 0x5A) & 0xF8) !=
                    0x28) {
                uint8 b = fieldAt<uint8>(m_pMyVehicle, 0x5A);
                fieldAt<uint8>(m_pMyVehicle, 0x5A) =
                    static_cast<uint8>(0x20 | (b & 7));
            }
        }
        m_nPedFlags.bInVehicle = 0;
        if (ext_IsVehiclePointerValid(m_pMyVehicle) && m_pMyVehicle)
            ext_CleanUpOldReference(
                reinterpret_cast<CEntity*>(m_pMyVehicle),
                reinterpret_cast<CEntity**>(&m_pMyVehicle));
        m_pMyVehicle = nullptr;
        if (CharCreatedBy == 2) {
            if (m_pCoverPoint) {
                ext_ReleaseCoverPointForPed(m_pCoverPoint, this);
                m_pCoverPoint = nullptr;
            }
            if (m_nPedFlags.bClearRadarBlipOnDeath)
                ext_ClearBlipForEntity(2, pedPoolHandle(this));
            m_nPedState = static_cast<ePedState>(55);
        } else {
            m_nPedState = PED_NONE;
        }
    }
}

// 0x59E5C4
void CPed::SetRadioStation() {
    if (m_nPedType < 2 || !m_pMyVehicle ||
        fieldAt<void*>(m_pMyVehicle, 0x5A0) != this)
        return;
    void* modelInfo = ext_ModelInfoPtrs[m_nModelIndex];
    uint8 station = fieldAt<uint8>(
        modelInfo, (std::rand() & 1) ? 0x69 : 0x68);
    fieldAt<uint8>(m_pMyVehicle, 0x246) = station;
}

// 0x59E630
CEntity* CPed::AttachPedToEntity(CEntity* entity, CVector offset,
                                 uint16 lookDirn, float headingLimit,
                                 eWeaponType weapon) {
    if (!entity)
        return nullptr;
    if (m_nPedFlags.bInVehicle)
        return nullptr;
    m_pAttachToEntity = entity;
    ext_RegisterReference(entity, &m_pAttachToEntity);
    m_vecAttachOffset = offset;
    m_nAttachLookDirn = lookDirn;
    m_fAttachHeadingLimit = headingLimit;
    if (m_nPedType <= 1) {
        fieldAt<uint64>(this, 0x28) &= ~1ull;
    } else if ((fieldAt<uint8>(entity, 0x5A) & 7) == 2) {
        m_pNOCollisionVehicle = entity;
    }
    if (m_eStoredWeapon == WEAPONTYPE_UNIDENTIFIED) {
        m_eStoredWeapon =
            m_WeaponSlots[m_nCurrentWeapon].m_eWeaponType;
        m_nOriginalWeaponAmmo =
            m_WeaponSlots[m_nCurrentWeapon].m_nAmmoTotal;
        void* script = *static_cast<void**>(ext_pActiveScripts);
        if (script &&
            std::strcmp(static_cast<char*>(script) + 0x10,
                        "heist5") == 0) {
            m_eStoredWeapon = static_cast<eWeaponType>(38);
            m_nOriginalWeaponAmmo = 400;
        }
    }
    if (m_nPedType <= 1) {
        if (weapon != WEAPONTYPE_UNARMED)
            GiveWeapon(weapon, 30000, false);
        fieldAt<uint8>(m_pPlayerData, 0x2C) =
            static_cast<uint8>(weapon);
        ext_MakeChangesForNewWeapon(this, weapon);
        if (weapon == 43) {
            ext_SetNewPlayerWeaponMode(ext_TheCamera, 0x2E, 0, 0);
        } else if (fieldAt<uint16>(entity, 0x32) == 0x152 &&
                   !(fieldAt<uint32>(ext_GetWeaponInfo(weapon, 1), 0x18) & 4)) {
            ext_SetNewPlayerWeaponMode(ext_TheCamera, 0x41, 0, 0);
            fieldAt<uint16>(m_pPlayerData, 0x48) |= 8;
        } else {
            ext_SetNewPlayerWeaponMode(ext_TheCamera, 0x2D, 0, 0);
        }
        m_nPedState = static_cast<ePedState>(12);
    } else {
        GiveWeapon(weapon, 30000, false);
        SetCurrentWeapon(
            fieldAt<int32>(ext_GetWeaponInfo(weapon, 1), 0x14));
    }
    PositionAttachedPed();
    return entity;
}

// 0x59E844
void CPed::PositionAttachedPed() {
    CEntity* attach = m_pAttachToEntity;
    if (!attach)
        return;
    CMatrix attachMat;
    CVector offset = m_vecAttachOffset;
    if (fieldAt<uint16>(attach, 0x32) == 0x220 &&
        fieldAt<void*>(attach, 0x8A8) &&
        offset.z < -900.0f) {
        void* ltm = ext_RwFrameGetLTM(
            fieldAt<void*>(attach, 0x8A8));
        attachMat.Attach(static_cast<RwMatrixTag*>(ltm), false);
        attachMat.Detach();
        offset.z += 1000.0f;
    } else {
        if (!attach->m_pMat) {
            ext_AllocateMatrix(attach);
            ext_UpdateMatrix(&attach->m_transform, attach->m_pMat);
        }
        attachMat = *attach->m_pMat;
    }
    CVector rotated = Multiply3x3(attachMat, offset);
    attachMat.tx += rotated.x;
    attachMat.ty += rotated.y;
    attachMat.tz += rotated.z;
    float baseHeading =
        std::atan2(-attachMat.xy, attachMat.yy);
    if (m_nPedType > 1) {
        float target = baseHeading;
        if (m_nAttachLookDirn == 1)
            target += 1.5707963705062866f;
        else if (m_nAttachLookDirn == 2)
            target += 3.1415927410125732f;
        else if (m_nAttachLookDirn == 3)
            target += -1.5707963705062866f;
        target = CGeneral::LimitRadianAngle(target);
        m_fCurrentHeading =
            CGeneral::LimitRadianAngle(m_fCurrentHeading);
        float diff = m_fCurrentHeading - target;
        if (diff > 3.1415927410125732f)
            diff -= 6.2831854820251465f;
        else if (diff < -3.1415927410125732f)
            diff += 6.2831854820251465f;
        if (diff > m_fAttachHeadingLimit)
            m_fCurrentHeading = target + m_fAttachHeadingLimit;
        else if (diff < -m_fAttachHeadingLimit)
            m_fCurrentHeading = target - m_fAttachHeadingLimit;
        m_fCurrentHeading =
            CGeneral::LimitRadianAngle(m_fCurrentHeading);
    }
    CMatrix rotZ;
    rotZ.SetRotateZ(m_fCurrentHeading - baseHeading);
    attachMat = ext_MatrixMultiply(attachMat, rotZ);
    ext_SetMatrix(this, attachMat);
    uint8 attachType = fieldAt<uint8>(attach, 0x5A) & 7;
    if (attachType == 2 || attachType == 4) {
        auto* other = static_cast<CPhysical*>(
            static_cast<void*>(attach));
        m_vecMoveSpeed = other->m_vecMoveSpeed;
        m_vecTurnSpeed = other->m_vecTurnSpeed;
    }
    m_pGroundPhysical = nullptr;
    m_nPedFlags.bIsStanding = 1;
}

// 0x59EAEC
CEntity* CPed::AttachPedToBike(CEntity* entity, CVector offset,
                               uint16 lookDirn, float headingLimit,
                               float verticalLimit,
                               eWeaponType weapon) {
    CEntity* result = AttachPedToEntity(entity, offset, lookDirn,
                                        headingLimit, weapon);
    if (result)
        m_fAttachVerticalLimit = verticalLimit;
    return result;
}

// 0x59EB30
void CPed::DettachPedFromEntity() {
    CEntity* attach = m_pAttachToEntity;
    m_pAttachToEntity = nullptr;
    if (m_nPedState == 55)
        return;
    if (m_nPedState == 54) {
        m_pNOCollisionVehicle = attach;
        if (!attach->m_pMat) {
            ext_AllocateMatrix(attach);
            ext_UpdateMatrix(&attach->m_transform, attach->m_pMat);
        }
        CMatrix* mat = attach->m_pMat;
        ApplyMoveForce(CVector(-4.0f * mat->xz, -4.0f * mat->yz,
                               -4.0f * mat->zz + 4.0f));
        m_nPedFlags.bIsStanding = 0;
        return;
    }
    ext_BlendAnimation(reinterpret_cast<RpClump*>(m_pRwObject), m_motionAnimGroup,
                       static_cast<AnimationId>(3), 1000.0f);
    fieldAt<uint64>(this, 0x28) |= 1;
    if (m_eStoredWeapon != WEAPONTYPE_UNIDENTIFIED) {
        m_WeaponSlots[m_nCurrentWeapon].m_nAmmoInClip = 0;
        m_WeaponSlots[m_nCurrentWeapon].m_nAmmoTotal = 0;
        SetCurrentWeapon(
            fieldAt<int32>(ext_GetWeaponInfo(m_eStoredWeapon, 1), 0x14));
        m_WeaponSlots[m_nCurrentWeapon].m_nAmmoTotal =
            m_nOriginalWeaponAmmo;
        m_eStoredWeapon = WEAPONTYPE_UNIDENTIFIED;
    }
    if (m_nPedType <= 1)
        ext_ClearWeaponTarget(this);
}

// 0x59EC4C
void CPed::Undress(char* modelName) {
    int16 model = m_nModelIndex;
    DeleteRwObject();
    ext_RequestSpecialModel(m_nPedType < 2 ? 0 : model, modelName,
                            12);
    ext_WorldRemove(this);
}

// 0x59ECA0
void CPed::Dress() {
    int16 model = m_nModelIndex;
    m_nModelIndex = -1;
    SetModelIndex(static_cast<uint32>(model));
    if (m_nPedState != 50)
        m_nPedState = PED_IDLE;
    ext_WorldAdd(this);
    RestoreHeadingRate();
}

// 0x59ECFC
void CPed::UpdateStatEnteringVehicle() {}

// 0x59ED00
CTaskSimpleHoldEntity* CPed::GetHoldingTask() {
    void* taskManager =
        static_cast<uint8*>(static_cast<void*>(m_pPedIntelligence)) +
        0x8;
    void* task = ext_FindActiveTaskByType(taskManager, 0x133);
    if (!task)
        task = ext_FindActiveTaskByType(taskManager, 0x134);
    if (!task)
        task = ext_FindActiveTaskByType(taskManager, 0x135);
    return static_cast<CTaskSimpleHoldEntity*>(task);
}

// 0x59ED54
CEntity* CPed::GetEntityThatThisPedIsHolding() {
    void* task = GetHoldingTask();
    if (task)
        return fieldAt<CEntity*>(task, 0x10);
    task = ext_FindActiveTaskByType(
        static_cast<uint8*>(static_cast<void*>(m_pPedIntelligence)) +
            0x8,
        0x136);
    if (task)
        return fieldAt<CEntity*>(task, 0x10);
    return nullptr;
}

// 0x59EDD0
uint8 CPed::CanThrowEntityThatThisPedIsHolding() {
    return GetHoldingTask() != nullptr;
}

// 0x59EE30
CEntity* CPed::GiveObjectToPedToHold(int32 modelId, uint8 dropOld) {
    void* taskManager =
        static_cast<uint8*>(static_cast<void*>(m_pPedIntelligence)) +
        0x8;
    void* task133 = ext_FindActiveTaskByType(taskManager, 0x133);
    void* holdTask = task133;
    if (!holdTask)
        holdTask = ext_FindActiveTaskByType(taskManager, 0x134);
    if (!holdTask)
        holdTask = ext_FindActiveTaskByType(taskManager, 0x135);
    CEntity* held = nullptr;
    bool hasHold = holdTask != nullptr;
    if (holdTask) {
        held = fieldAt<CEntity*>(holdTask, 0x10);
    } else {
        void* task136 = ext_FindActiveTaskByType(taskManager, 0x136);
        if (task136) {
            hasHold = true;
            held = fieldAt<CEntity*>(task136, 0x18);
        }
    }
    if (hasHold && held && dropOld) {
        DropEntityThatThisPedIsHolding(true);
    } else if (task133) {
        return nullptr;
    }
    void* object = ext_ObjectNew(0x1F8);
    ext_ObjectCtor(object, modelId, false);
    CVector pos = positionOf(*this);
    auto* objEntity = static_cast<CEntity*>(object);
    if (objEntity->m_pMat) {
        objEntity->m_pMat->tx = pos.x;
        objEntity->m_pMat->ty = pos.y;
        objEntity->m_pMat->tz = pos.z;
    } else {
        objEntity->m_transform.m_translate = pos;
    }
    ext_WorldAdd(objEntity);
    CVector zero(0.0f, 0.0f, 0.0f);
    void* task = ext_TaskNew(0x58);
    ext_HoldEntityCtor(task, objEntity, &zero, 6, 0x10,
                       static_cast<AnimationId>(0xBF),
                       static_cast<AssocGroupId>(0), true);
    ext_SetTaskSecondary(taskManager, task, 4);
    return objEntity;
}

namespace {
// Shared tail of GiveWeaponAtStartOfFight / GiveWeaponWhenJoiningGang:
// drop a held entity (bone 6) before the delayed weapon is set.
void dropHeldForWeapon(CPed* ped) {
    void* task = ext_GetTaskHold(ped->m_pPedIntelligence, false);
    if (task && fieldAt<void*>(task, 0x10) &&
        fieldAt<uint8>(task, 0x24) == 6)
        ped->DropEntityThatThisPedIsHolding(true);
}
} // namespace

// 0x59EFB4
void CPed::GiveWeaponAtStartOfFight() {
    if (CharCreatedBy == 2)
        return;
    if (m_WeaponSlots[m_nCurrentWeapon].m_eWeaponType !=
        WEAPONTYPE_UNARMED)
        return;
    if (m_nPedType > 0x16)
        return;
    uint32 typeBit = 1u << m_nPedType;
    if (typeBit & 0x1FF80u) {
        if ((m_nModelIndex & 0x3F0) > 0x18F)
            return;
        if (m_eDelayedWeapon != WEAPONTYPE_UNIDENTIFIED)
            return;
        dropHeldForWeapon(this);
        goto give22;
    }
    if (typeBit & 0x520000u) {
        if ((m_nModelIndex & 0x3F8) <= 0xC7 &&
            m_eDelayedWeapon == WEAPONTYPE_UNIDENTIFIED) {
            dropHeldForWeapon(this);
            if (m_eDelayedWeapon == WEAPONTYPE_UNIDENTIFIED) {
                m_eDelayedWeapon = static_cast<eWeaponType>(4);
                m_delayedAmmo = 50;
                RequestDelayedWeapon();
            }
            SetCurrentWeapon(fieldAt<int32>(
                ext_GetWeaponInfo(static_cast<eWeaponType>(4), 1),
                0x14));
        }
        if ((m_nModelIndex & 0x3F0) > 0x18F)
            return;
        if (m_eDelayedWeapon != WEAPONTYPE_UNIDENTIFIED)
            return;
        if (m_nPedType >= 2)
            dropHeldForWeapon(this);
        goto give22;
    }
    return;
give22:
    if (m_eDelayedWeapon == WEAPONTYPE_UNIDENTIFIED) {
        m_eDelayedWeapon = static_cast<eWeaponType>(22);
        m_delayedAmmo = 50;
        RequestDelayedWeapon();
    }
    SetCurrentWeapon(fieldAt<int32>(
        ext_GetWeaponInfo(static_cast<eWeaponType>(22), 1), 0x14));
}

// 0x59F158
void CPed::GiveWeaponWhenJoiningGang() {
    if (m_WeaponSlots[m_nCurrentWeapon].m_eWeaponType !=
            WEAPONTYPE_UNARMED ||
        m_eDelayedWeapon != WEAPONTYPE_UNIDENTIFIED)
        return;
    eWeaponType weapon = static_cast<eWeaponType>(22);
    if (ext_CheatsActive[0x55])
        weapon = static_cast<eWeaponType>(30);
    else if (ext_CheatsActive[0x56])
        weapon = static_cast<eWeaponType>(35);
    if (m_nPedType >= 2)
        dropHeldForWeapon(this);
    if (m_eDelayedWeapon == WEAPONTYPE_UNIDENTIFIED) {
        m_eDelayedWeapon = weapon;
        m_delayedAmmo = 200;
        RequestDelayedWeapon();
    }
    SetCurrentWeapon(
        fieldAt<int32>(ext_GetWeaponInfo(weapon, 1), 0x14));
}

// 0x59F2F0
uint8 CPed::IsPlayingHandSignal() {
    void* taskManager =
        static_cast<uint8*>(static_cast<void*>(m_pPedIntelligence)) +
        0x8;
    return ext_FindActiveTaskByType(taskManager, 0x1AA) != nullptr;
}

// 0x59F318
void CPed::StopPlayingHandSignal() {
    void* taskManager =
        static_cast<uint8*>(static_cast<void*>(m_pPedIntelligence)) +
        0x8;
    void* task = ext_FindActiveTaskByType(taskManager, 0x1AA);
    if (!task)
        return;
    // Virtual slot at vtable+0x38: (ped, true, nullptr).
    auto* vtable = fieldAt<void**>(task, 0);
    auto fn = reinterpret_cast<void (*)(void*, CPed*, bool, void*)>(
        vtable[0x38 / 8]);
    fn(task, this, true, nullptr);
}

// 0x59F368
float CPed::GetWalkAnimSpeed() {
    void* assoc = ext_GetAnimAssociation(
        m_motionAnimGroup, static_cast<AnimationId>(0));
    void* hierarchy = fieldAt<void*>(assoc, 0x18);
    void* sequence = fieldAt<void*>(hierarchy, 0x8);
    ext_UncompressAnimation(hierarchy);
    int32 last = fieldAt<int16>(sequence, 0x6) - 1;
    if (last < 0)
        return 0.0f;
    uint8* frames = fieldAt<uint8*>(sequence, 0x8);
    int32 stride = (fieldAt<uint8>(sequence, 0x4) & 2) ? 0x20
                                                         : 0x14;
    float end = fieldAt<float>(frames + last * stride, 0x18);
    float start = fieldAt<float>(frames, 0x18);
    return (end - start) / fieldAt<float>(hierarchy, 0x18);
}

// 0x59F3E4
bool CPed::UseFreeAimMagnetize() { return false; }

// 0x59F3EC
void CPed::SetWeaponLockOnTarget(CEntity* target) {
    if (m_pEntLockOnTarget) {
        ext_bSwipeTargetHeads = (std::rand() % 10) == 0;
        if (m_pEntLockOnTarget)
            ext_CleanUpOldReference(m_pEntLockOnTarget,
                                    &m_pEntLockOnTarget);
    } else {
        ext_bSwipeTargetHeads = false;
    }
    if (m_pEntMagnetizeTarget)
        ext_CleanUpOldReference(m_pEntMagnetizeTarget,
                                &m_pEntMagnetizeTarget);
    m_pEntLockOnTarget = nullptr;
    m_pEntMagnetizeTarget = nullptr;
    if (!target ||
        ext_IsInACarOrEnteringOne(m_pPedIntelligence))
        return;
    m_pEntLockOnTarget = target;
    ext_RegisterReference(target, &m_pEntLockOnTarget);
}

// 0x59F4C4
void CPed::GetHeadAndFootPositions(CVector& head, CVector& foot,
                                   bool cameraOffset) {
    void* hierarchy = ext_GetAnimHierarchyFromSkinClump(
        reinterpret_cast<RpClump*>(m_pRwObject));
    auto bonePos = [hierarchy](void* frame) {
        int32 index = ext_RpHAnimIDGetIndex(
            hierarchy, fieldAt<int32>(frame, 0x18));
        uint8* matrices = static_cast<uint8*>(
            ext_RpHAnimHierarchyGetMatrixArray(hierarchy));
        uint8* mat = matrices + index * 0x40;
        return CVector(fieldAt<float>(mat, 0x30),
                       fieldAt<float>(mat, 0x34),
                       fieldAt<float>(mat, 0x38));
    };
    head = bonePos(m_aPedFrames[2]);
    CVector footA = bonePos(m_aPedFrames[9]);
    CVector footB = bonePos(m_aPedFrames[10]);
    foot = CVector((footA.x + footB.x) * 0.5f,
                   (footA.y + footB.y) * 0.5f,
                   (footA.z + footB.z) * 0.5f);
    if (cameraOffset) {
        RwV3d headOff{0.5f, 0.0f, 0.20000000298023224f};
        RwV3d footOff{-0.5f, 0.0f, -0.20000000298023224f};
        RwV3d out;
        void* camMat = ext_TheCamera + 0x970;
        ext_RwV3dTransformVectors(&out, &headOff, 1, camMat);
        head.x += out.x; head.y += out.y; head.z += out.z;
        ext_RwV3dTransformVectors(&out, &footOff, 1, camMat);
        foot.x += out.x; foot.y += out.y; foot.z += out.z;
    }
}

// 0x59F690
const char* CPed::GetPedStateString() {
    static const char* const names[] = {
        "PED_NONE", "PED_IDLE", "PED_LOOK_ENTITY",
        "PED_LOOK_HEADING", "PED_WANDER_RANGE", "PED_WANDER_PATH",
        "PED_SEEK_POSITION", "PED_SEEK_ENTITY", "PED_FLEE_POSITION",
        "PED_FLEE_ENTITY", "PED_PURSUE", "PED_FOLLOW_PATH",
        "PED_SNIPER_MODE", "PED_ROCKETLAUNCHER_MODE", "PED_DUMMY",
        "PED_PAUSE", "PED_ATTACK", "PED_FIGHT", "PED_FACE_PHONE",
        "PED_MAKE_PHONECALL", "PED_CHAT", "PED_MUG", "PED_AIMGUN",
        "PED_AI_CONTROL", "PED_SEEK_CAR", "PED_SEEK_BOAT_POSITION:",
        "PED_FOLLOW_ROUTE", "PED_CPR", "PED_SOLICIT",
        "PED_BUY_ICE_CREAM", "PED_INVESTIGATE_EVENT",
        "PED_EVADE_STEP", "PED_ON_FIRE", "PED_SUNBATHE", "PED_FLASH",
        "PED_JOG", "PED_ANSWER_MOBILE", "PED_HANG_OUT",
        "PED_STATES_NO_AI", "PED_ABSEIL_FROM_HELI", "PED_SIT",
        "PED_JUMP", "PED_FALL", "PED_GETUP", "PED_STAGGER",
        "PED_EVADE_DIVE", "PED_STATES_CAN_SHOOT", "PED_ENTER_TRAIN",
        "PED_EXIT_TRAIN", "PED_ARREST_PLAYER", "PED_DRIVING",
        "PED_PASSENGER", "PED_TAXI_PASSENGER", "PED_OPEN_DOOR",
        "PED_DIE", "PED_DEAD", "PED_DIE_BY_STEALTH", "PED_CARJACK",
        "PED_DRAGGED_FROM_CAR", "PED_ENTER_CAR", "PED_STEAL_CAR",
        "PED_EXIT_CAR", "PED_HANDS_UP", "PED_ARRESTED",
        "PED_DEPLOY_STINGER",
    };
    if (static_cast<uint32>(m_nPedState) > 0x40)
        return "UNKNOWN STATE";
    return names[m_nPedState];
}

// Speech forwards (CAEPedSpeechAudioEntity at +0x340).
uint8 CPed::GetPedTalking() { // 0x5A5768
    return ext_SpeechGetPedTalking(&m_PedSpeechAudioEntity);
}
void CPed::DisablePedSpeech(int16 arg) { // 0x5A5770
    ext_SpeechDisable(&m_PedSpeechAudioEntity, arg);
}
void CPed::EnablePedSpeech() { // 0x5A5778
    ext_SpeechEnable(&m_PedSpeechAudioEntity);
}
void CPed::DisablePedSpeechForScriptSpeech(int16 arg) { // 0x5A5780
    ext_SpeechDisableScript(&m_PedSpeechAudioEntity, arg);
}
void CPed::EnablePedSpeechForScriptSpeech() { // 0x5A5788
    ext_SpeechEnableScript(&m_PedSpeechAudioEntity);
}
uint8 CPed::CanPedHoldConversation() { // 0x5A5790
    return ext_SpeechCanHoldConversation(&m_PedSpeechAudioEntity);
}

// 0x5A5798
void CPed::SayScript(int32 scriptId, uint8 a, uint8 b, uint8 c) {
    ext_AddScriptSayEvent(&m_PedSpeechAudioEntity, 0x35,
                                 scriptId, a, b, c);
}

// 0x5A57C4
int16 CPed::Say(uint16 event, uint32 arg, float volume, uint8 a,
                uint8 b, uint8 c) {
    if (!event)
        return -1;
    return ext_AddSayEvent(&m_PedSpeechAudioEntity, 0x34,
                           static_cast<int16>(event), arg, volume,
                           a, b, c);
}

// 0x5A5FE4
void CPed::RemoveBodyPart(int32 frame, int8) {
    void* f = m_aPedFrames[frame];
    if (f && fieldAt<void*>(f, 0x10) && ext_ShootLimbs()) {
        m_nPedFlags.bRemoveHead = 1;
        m_nLimbRemoveIndex = static_cast<int8>(frame);
    }
}

// 0x5A6034
void CPed::SpawnFlyingComponent(int32, int8) {}

// 0x5A6038
uint8 CPed::DoesLOSBulletHitPed(CColPoint& colPoint) {
    void* hierarchy = ext_GetAnimHierarchyFromSkinClump(
        reinterpret_cast<RpClump*>(m_pRwObject));
    int32 index = ext_RpHAnimIDGetIndex(
        hierarchy, fieldAt<int32>(m_aPedFrames[2], 0x18));
    uint8* matrices = static_cast<uint8*>(
        ext_RpHAnimHierarchyGetMatrixArray(hierarchy));
    RwV3d point{0.0f, 0.0f, 0.0f};
    ext_RwV3dTransformPoints(&point, &point, 1,
                             matrices + index * 0x40);
    if (m_nPedState == 42)
        return 1;
    float hitZ = fieldAt<float>(&colPoint, 0x8);
    if (hitZ < point.z)
        return 1;
    return hitZ < point.z + 0.20000000298023224f ? 2 : 0;
}

// 0x5A60F0
uint8 CPed::IsPedHeadAbovePos(float pos) {
    void* hierarchy = ext_GetAnimHierarchyFromSkinClump(
        reinterpret_cast<RpClump*>(m_pRwObject));
    int32 index = ext_RpHAnimIDGetIndex(
        hierarchy, fieldAt<int32>(m_aPedFrames[2], 0x18));
    uint8* matrices = static_cast<uint8*>(
        ext_RpHAnimHierarchyGetMatrixArray(hierarchy));
    RwV3d point{0.0f, 0.0f, 0.0f};
    ext_RwV3dTransformPoints(&point, &point, 1,
                             matrices + index * 0x40);
    return point.z > positionOf(*this).z + pos;
}

// 0x59DFD8
void CPed::SetPedPositionInCar() {
    void* vehicle = m_pMyVehicle;
    void* modelInfo =
        ext_ModelInfoPtrs[fieldAt<int16>(vehicle, 0x32)];
    CMatrix mat = *fieldAt<CMatrix*>(vehicle, 0x18);
    CVector offset(0.0f, 0.0f, 0.0f);
    auto dummyOffset = [modelInfo]() {
        uint8* base = fieldAt<uint8*>(modelInfo, 0x90);
        if (fieldAt<int32>(modelInfo, 0x6C) != 5)
            base += 0x30;
        return *reinterpret_cast<CVector*>(base);
    };
    auto rearOffset = [modelInfo]() {
        uint8* base = fieldAt<uint8*>(modelInfo, 0x90);
        return *reinterpret_cast<CVector*>(base + 0x3C);
    };
    int32 vehicleType = fieldAt<int32>(vehicle, 0x734);
    if (fieldAt<void*>(vehicle, 0x5A0) == this) {
        offset = dummyOffset();
        if (vehicleType != 5 && vehicleType != 9)
            offset.x = -offset.x;
        if (fieldAt<int32>(vehicle, 0x738) == 10)
            offset.z += std::fabs(fieldAt<float>(vehicle, 0xA18)) *
                        -0.0010000000474974513f;
    } else if (fieldAt<void*>(vehicle, 0x5A8) == this) {
        if (vehicleType == 9 ||
            fieldAt<int32>(vehicle, 0x738) == 2)
            offset = rearOffset();
        else
            offset = dummyOffset();
    } else if (fieldAt<void*>(vehicle, 0x5B0) == this) {
        offset = rearOffset();
        offset.x = -offset.x;
    } else if (fieldAt<void*>(vehicle, 0x5B8) == this) {
        offset = rearOffset();
    } else {
        offset = dummyOffset();
    }
    if (vehicleType == 9) {
        ext_CalculateLeanMatrix(vehicle);
        mat = *reinterpret_cast<CMatrix*>(
            static_cast<uint8*>(vehicle) + 0x7B0);
    } else if (fieldAt<uint16>(vehicle, 0x32) == 0x214) {
        float z = 0.0f;
        void* frame = fieldAt<void*>(vehicle, 0x808);
        if (frame) {
            CMatrix frameMat;
            frameMat.Attach(reinterpret_cast<RwMatrixTag*>(
                                static_cast<uint8*>(frame) + 0x20),
                            false);
            z = frameMat.tz;
            frameMat.Detach();
        }
        CMatrix tmp;
        tmp.SetTranslate(0.0f, 0.0f, -z);
        tmp.RotateY(fieldAt<float>(vehicle, 0xB80));
        tmp.tz += z;
        mat = ext_MatrixMultiply(mat, tmp);
    }
    CVector rotated = Multiply3x3(mat, offset);
    mat.tx += rotated.x;
    mat.ty += rotated.y;
    mat.tz += rotated.z;
    CMatrix tmp;
    tmp.SetUnity();
    CMatrix* vehMat = fieldAt<CMatrix*>(vehicle, 0x18);
    float heading = vehMat ? std::atan2(-vehMat->xy, vehMat->yy)
                           : fieldAt<float>(vehicle, 0x14);
    uint8 handlingByte =
        fieldAt<uint8>(fieldAt<void*>(vehicle, 0x4A8), 0xDE);
    if (handlingByte == 0xD &&
        fieldAt<void*>(vehicle, 0x5B0) == this) {
        m_fCurrentHeading = heading - 1.5707963705062866f;
        tmp.SetTranslate(0.0f, 0.0f, 0.0f);
        tmp.RotateZ(-1.5707963705062866f);
        tmp.ty += 0.6000000238418579f;
        mat = ext_MatrixMultiply(mat, tmp);
    } else if (handlingByte == 0xD &&
               fieldAt<void*>(vehicle, 0x5B8) == this) {
        m_fCurrentHeading = heading + 1.5707963705062866f;
        tmp.SetTranslate(0.0f, 0.0f, 0.0f);
        tmp.RotateZ(1.5707963705062866f);
        mat = ext_MatrixMultiply(mat, tmp);
    } else {
        m_fCurrentHeading = heading;
    }
    m_fDesiredHeading = m_fCurrentHeading;
    ext_SetMatrix(this, mat);
}

// 0x5A6E7C. Quirk TERAMATI: the int argument is ignored; the same
// association (0xE0) is fetched 34 times.
void CPed::RemoveWeaponAnims(int32, float blendDelta) {
    bool foundNonPartial = false;
    for (int32 i = 0; i < 0x22; i++) {
        void* assoc = ext_RpAnimBlendClumpGetAssociation(
            reinterpret_cast<RpClump*>(m_pRwObject), 0xE0);
        if (!assoc)
            continue;
        uint16 bits = fieldAt<uint16>(assoc, 0x46);
        fieldAt<uint16>(assoc, 0x46) = bits | 4;
        if (bits & 0x10)
            fieldAt<float>(assoc, 0x34) = blendDelta;
        else
            foundNonPartial = true;
    }
    if (foundNonPartial)
        ext_BlendAnimation(reinterpret_cast<RpClump*>(m_pRwObject),
                           m_motionAnimGroup,
                           static_cast<AnimationId>(3),
                           -blendDelta);
}

// 0x67E79C
void CPed::DeadPedMakesTyresBloody() {
    CVector pos = positionOf(*this);
    auto sector = [](float v, float delta) {
        int32 s = static_cast<int32>((v + delta) / 50.0f + 60.0f);
        return s < 0x77 ? s : 0x77;
    };
    int32 xHi = sector(pos.x, 2.0f);
    int32 yHi = sector(pos.y, 2.0f);
    int32 yLo = sector(pos.y, -2.0f);
    if (yLo < 0)
        yLo = 0;
    if (ext_CurrentScanCode == 0xFFFF) {
        ext_ClearScanCodes();
        ext_CurrentScanCode = 1;
    } else {
        ext_CurrentScanCode++;
    }
    if (yLo > yHi)
        return;
    int32 xLo = sector(pos.x, -2.0f);
    if (xLo < 0)
        xLo = 0;
    for (int32 y = yLo; y <= yHi; y++) {
        for (int32 x = xLo; x <= xHi; x++) {
            int32 index = ((y & 0xF) << 4) | (x & 0xF);
            MakeTyresMuddySectorList(
                *reinterpret_cast<CPtrList*>(ext_RepeatSectors +
                                             index * 0x18));
        }
    }
}

// 0x59D3B8
void CPed::Render() {
    if (ext_TypeOfMirror == 3)
        return;
    int32 savedState = 1;
    if (m_nPedType <= 1) {
        ext_RwRenderStateGet(0x1E, &savedState);
        ext_RwRenderStateSet(0x1E, reinterpret_cast<void*>(1));
    }
    auto restoreState = [this, &savedState]() {
        if (m_nPedType <= 1)
            ext_RwRenderStateSet(
                0x1E, reinterpret_cast<void*>(
                          static_cast<int64>(savedState)));
    };
    if (m_nPedFlags.bDontRender)
        return;
    if (!(fieldAt<uint8>(this, 0x28) & 0x80)) {
        if (!ext_bRenderingReflection || ext_TypeOfMirror == 2)
            return;
    }
    if (m_nPedFlags.bInVehicle && m_pMyVehicle) {
        void* taskManager =
            static_cast<uint8*>(
                static_cast<void*>(m_pPedIntelligence)) +
            0x8;
        if (!ext_FindActiveTaskByType(taskManager, 0x2C0) &&
            !ext_FindActiveTaskByType(taskManager, 0x338)) {
            if (!m_nPedFlags.bRenderPedInCar)
                return;
            int32 vehicleType =
                fieldAt<int32>(m_pMyVehicle, 0x734);
            if (vehicleType != 9 &&
                fieldAt<int32>(m_pMyVehicle, 0x738) != 2 &&
                m_nPedType >= 2) {
                CVector camPos = positionOf(
                    *reinterpret_cast<CEntity*>(ext_TheCamera));
                CVector pos = positionOf(*this);
                float dx = camPos.x - pos.x;
                float dy = camPos.y - pos.y;
                float dz = camPos.z - pos.z;
                float distSq = dx * dx + dy * dy + dz * dz;
                int32 setting = fieldAt<int32>(
                    ext_MobileSettings, 0x10);
                float scale = 0.8299999833106995f;
                if (setting == 1)
                    scale = 1.0f;
                if (setting == 0)
                    scale = 0.6499999761581421f;
                float range = scale *
                              (vehicleType == 5 ? 40.0f : 25.0f) *
                              fieldAt<float>(ext_TheCamera, 0xF4);
                if (distSq > range * range)
                    return;
            }
        }
    }
    if (ext_IsVisionFXActive()) {
        ext_InfraredStoreLights(this);
        ext_NightVisionSetLights();
        ext_EntityRender(this);
        ext_InfraredRestoreLights();
    } else {
        ext_EntityRender(this);
    }
    bool showWeapon;
    if (!m_pPlayerData) {
        showWeapon = true;
    } else {
        showWeapon =
            (fieldAt<uint8>(m_pPlayerData, 0x49) >> 4) & 1;
    }
    if (showWeapon && m_pWeaponClump &&
        !(fieldAt<uint8>(this, 0x65) & 1 &&
          ext_GetTaskSwim(m_pPedIntelligence)) &&
        !ext_GetTaskHold(m_pPedIntelligence, false)) {
        // Insert into CVisibilityPlugins::ms_weaponPedsForPC list
        // (pointer surgery transcribed TERAMATI).
        uint8* base = ext_WeaponPedsForPC;
        uint8* node = fieldAt<uint8*>(base, 0x40);
        if (node != base + 0x48) {
            uint8* next = fieldAt<uint8*>(node, 0x8);
            uint8* prev = fieldAt<uint8*>(node, 0x10);
            fieldAt<void*>(node, 0) = this;
            fieldAt<uint8*>(prev, 0x8) = next;
            next = fieldAt<uint8*>(node, 0x8);
            prev = fieldAt<uint8*>(node, 0x10);
            fieldAt<uint8*>(next, 0x10) = prev;
            fieldAt<uint8*>(node, 0x10) =
                fieldAt<uint8*>(base, 0x10);
            fieldAt<uint8*>(fieldAt<uint8*>(base, 0x10), 0x8) =
                node;
            fieldAt<uint8*>(node, 0x8) = base;
            fieldAt<uint8*>(base, 0x10) = node;
        }
        if (fieldAt<int16>(this, 0x670) > 0 ||
            fieldAt<int16>(this, 0x674) >= 1) {
            void* object = m_pWeaponFlashFrame
                               ? ext_GetFirstObject(
                                     m_pWeaponFlashFrame)
                               : nullptr;
            if (object) {
                fieldAt<uint8>(object, 0x2) = 0;
                ext_SetComponentAtomicAlpha(object, 0);
            }
        }
    }
    if (m_pGogglesClump) {
        void* hierarchy = ext_GetAnimHierarchyFromSkinClump(
            reinterpret_cast<RpClump*>(m_pRwObject));
        uint8* matrices = static_cast<uint8*>(
            ext_RpHAnimHierarchyGetMatrixArray(hierarchy));
        int32 index = ext_RpHAnimIDGetIndex(hierarchy, 5);
        uint8* bone = matrices + index * 0x40;
        void* frame = fieldAt<void*>(m_pGogglesClump, 0x8);
        std::memcpy(static_cast<uint8*>(frame) + 0x20, bone, 0x40);
        RwV3d point{0.0f, 0.0f, 0.0f};
        fieldAt<uint64>(&point, 0) = 0x3DAC000008310000ull;
        ext_RwV3dTransformPoints(&point, &point, 1, bone);
        fieldAt<RwV3d>(frame, 0x50) = point;
        ext_RwFrameUpdateObjects(frame);
        ext_RpClumpRender(m_pGogglesClump);
    }
    void* jetPack = ext_GetTaskJetPack(m_pPedIntelligence);
    if (jetPack) {
        jetPack = ext_GetTaskJetPack(m_pPedIntelligence);
        ext_RenderJetPack(jetPack, this);
    }
    m_nPedFlags.bHasBeenRendered = 1;
    restoreState();
}

// 0x67E8F4
void CPed::MakeTyresMuddySectorList(CPtrList& list) {
    CVector pedPos = positionOf(*this);
    for (uint8* node = fieldAt<uint8*>(&list, 0); node;
         node = fieldAt<uint8*>(node, 0x8)) {
        void* vehicle = fieldAt<void*>(node, 0);
        if (fieldAt<uint16>(vehicle, 0x48) == ext_CurrentScanCode)
            continue;
        fieldAt<uint16>(vehicle, 0x48) = ext_CurrentScanCode;
        CVector vehPos = positionOf(
            *static_cast<CEntity*>(vehicle));
        if (std::fabs(pedPos.x - vehPos.x) >= 10.0f ||
            std::fabs(pedPos.y - vehPos.y) >= 10.0f)
            continue;
        int32 vehicleType = fieldAt<int32>(vehicle, 0x734);
        void* car = vehicleType == 0 ? vehicle : nullptr;
        void* bike = vehicleType == 9 ? vehicle : nullptr;
        auto* physical =
            static_cast<CPhysical*>(vehicle);
        float speedSq = physical->m_vecMoveSpeed.x *
                            physical->m_vecMoveSpeed.x +
                        physical->m_vecMoveSpeed.y *
                            physical->m_vecMoveSpeed.y;
        if (speedSq <= 0.05000000074505806f)
            continue;
        auto wheelCheck = [&](void* veh, int32 wheels,
                              int32 bloodyBase, int32 suspBase,
                              int32 suspStride, float massGate,
                              bool isBike) {
            void* modelInfo = ext_ModelInfoPtrs[fieldAt<int16>(
                veh, 0x32)];
            uint8* col = fieldAt<uint8*>(modelInfo, 0x30);
            float minY = fieldAt<float>(col, 0x4);
            float maxX = fieldAt<float>(col, 0xC);
            float maxY = fieldAt<float>(col, 0x10);
            for (int32 i = 0; i < wheels; i++) {
                if (fieldAt<uint8>(veh, bloodyBase + i))
                    continue;
                if (fieldAt<float>(veh, suspBase + i * suspStride) >=
                    1.0f)
                    continue;
                CVector offset(0.0f, 0.0f, 0.0f);
                if (isBike) {
                    offset.y = (i == 0 ? maxY : minY) *
                               0.800000011920929f;
                } else {
                    offset.x = (i < 2) ? -maxX : maxX;
                    offset.y = (i == 0 || i == 2) ? maxY : minY;
                }
                CVector wheel = ext_MatrixTimesVector(
                    *fieldAt<CMatrix*>(veh, 0x18), offset);
                if (std::fabs(wheel.z - pedPos.z) >= 2.0f)
                    continue;
                float dx = wheel.x - pedPos.x;
                float dy = wheel.y - pedPos.y;
                if (dx * dx + dy * dy >= 1.0f)
                    continue;
                if (ext_Blood()) {
                    fieldAt<uint8>(veh, bloodyBase + i) = 1;
                    ext_VehicleAudioEvent(
                        static_cast<uint8*>(veh) + 0x198, 0x78,
                        0.0f);
                }
                if (fieldAt<float>(veh, 0xB0) <= massGate)
                    continue;
                float forceZ;
                if (isBike) {
                    forceZ = 10.0f;
                } else {
                    float ratio = m_fMass / 1000.0f;
                    forceZ = (ratio < 1.0f ? ratio : 1.0f) * 50.0f;
                }
                auto* vehPhysical =
                    static_cast<CPhysical*>(veh);
                vehPhysical->ApplyMoveForce(
                    CVector(0.0f, 0.0f, forceZ));
                float turnZ = forceZ;
                if (!isBike) {
                    float ratio = m_fTurnMass / 2000.0f;
                    turnZ = (ratio < 1.0f ? ratio : 1.0f) * 50.0f;
                }
                CVector vehP = positionOf(
                    *static_cast<CEntity*>(veh));
                vehPhysical->ApplyTurnForce(
                    CVector(0.0f, 0.0f, turnZ),
                    CVector(wheel.x - vehP.x, wheel.y - vehP.y,
                            wheel.z - vehP.z));
                if (veh == static_cast<void*>(ext_FindPlayerVehicle(-1, false))) {
                    void* pad = ext_GetPad(0);
                    ext_StartShake(pad, 300, 70, 0);
                }
            }
        };
        if (car)
            wheelCheck(car, 4, 0xA3C, 0x9F0, 4, 500.0f, false);
        else if (bike)
            wheelCheck(bike, 2, 0x93C, 0x900, 8, 100.0f, true);
    }
}

// 0x59A79C
void CPed::DoFootLanded(bool leftFoot, uint8 wobble) {
    if (!m_nPedFlags.bBloodPuddleCreated)
        return;
    if (fieldAt<uint8>(this, 0x2A) & 0x80)
        return;
    void* hierarchy = ext_GetAnimHierarchyFromSkinClump(
        reinterpret_cast<RpClump*>(m_pRwObject));
    CVector foot;
    if (hierarchy) {
        int32 index = ext_RpHAnimIDGetIndex(
            hierarchy, leftFoot ? 0x2B : 0x35);
        uint8* matrices = static_cast<uint8*>(
            ext_RpHAnimHierarchyGetMatrixArray(hierarchy));
        uint8* bone = matrices + index * 0x40;
        foot = CVector(fieldAt<float>(bone, 0x30),
                       fieldAt<float>(bone, 0x34),
                       fieldAt<float>(bone, 0x38));
    } else {
        foot = positionOf(*this);
    }
    // m_pMat dereferenced unchecked (TERAMATI).
    float upX = m_pMat->xy, upY = m_pMat->yy, upZ = m_pMat->zy;
    float rightX = m_pMat->xx, rightY = m_pMat->yx;
    foot.x += upX * 0.20000000298023224f;
    foot.y += upY * 0.20000000298023224f;
    foot.z += upZ * 0.20000000298023224f - 0.10000000149011612f;
    if (m_nPedFlags.bDoBloodyFootprints && ext_Blood()) {
        ext_AddPermanentShadow(
            1, ext_BloodPoolTex, &foot, upX * 0.25999999046325684f,
            upY * 0.25999999046325684f,
            rightX * 0.14000000059604645f,
            rightY * 0.14000000059604645f, 255, 200, 0, 0, 4.0f,
            3000, 1.0f);
        if (fieldAt<uint32>(this, 0x92C) >= 0x15) {
            fieldAt<uint32>(this, 0x92C) -= 0x14;
        } else {
            fieldAt<uint32>(this, 0x92C) = 0;
            m_nPedFlags.bDoBloodyFootprints = 0;
        }
    }
    uint8 surface = m_LastMaterialToHaveBeenStandingOn;
    if (ext_LeavesFootsteps(ext_SurfaceInfos, surface)) {
        CVector camPos = positionOf(
            *reinterpret_cast<CEntity*>(ext_TheCamera));
        CVector pos = positionOf(*this);
        float dx = camPos.x - pos.x, dy = camPos.y - pos.y;
        if (std::sqrt(dx * dx + dy * dy) < 10.0f) {
            ext_AddPermanentShadow(
                1, ext_ShadowPedTex, &foot,
                upX * -0.25999999046325684f,
                upY * -0.25999999046325684f,
                rightX * -0.10000000149011612f,
                rightY * -0.10000000149011612f, 0x78, 250, 250, 50,
                4.0f, m_nPedType < 2 ? 5000 : 2000, 1.0f);
        }
    }
    auto camDistSq2D = [this, &foot]() {
        CVector camPos = positionOf(
            *reinterpret_cast<CEntity*>(ext_TheCamera));
        float dx = foot.x - camPos.x, dy = foot.y - camPos.y;
        return dx * dx + dy * dy;
    };
    if (ext_Rain > 0.10000000149011612f && !ext_CamNoRain() &&
        ext_currArea == 0 && !ext_PlayerNoRain() &&
        ext_GetIsOnScreen(this) && camDistSq2D() <= 100.0f) {
        uint8 mult[0x40];
        // FxPrtMult_c args partially register-leftover in the
        // original; values below INFERENSI.
        ext_FxPrtMultCtor(mult, 1.0f, 1.0f, 1.0f,
                          0.10000000149011612f, 0.0f, 0.0f,
                          0.15000000596046448f);
        for (int32 i = 0; i < 4; i++) {
            RwV3d pos{foot.x, foot.y, foot.z};
            pos.x += static_cast<float>(std::rand()) *
                         4.656612873077393e-10f *
                         0.20000000298023224f -
                     0.10000000149011612f;
            pos.y += static_cast<float>(std::rand()) *
                         4.656612873077393e-10f *
                         0.20000000298023224f -
                     0.10000000149011612f;
            RwV3d zero{0.0f, 0.0f, 0.0f};
            void* system = fieldAt<void*>(ext_Fx, 0x60);
            ext_AddParticle(system, &pos, &zero, 0.0f, mult, -1.0f,
                            1.2000000476837158f,
                            0.6000000238418579f, 0);
            RwV3d vel{upX * 1.5f, upY * 1.5f, upZ * 1.5f};
            ext_AddParticle(system, &pos, &vel, 0.0f, mult, -1.0f,
                            1.2000000476837158f,
                            0.6000000238418579f, 0);
        }
    }
    if (ext_GetIsOnScreen(this) && camDistSq2D() <= 100.0f) {
        uint8 mult[0x40];
        ext_FxPrtMultCtor(mult, 1.0f, 1.0f, 1.0f,
                          0.10000000149011612f, 0.0f, 0.0f,
                          0.15000000596046448f);
        if (ext_ProducesFootDust(ext_SurfaceInfos, surface)) {
            for (int32 i = 0; i < 4; i++) {
                RwV3d pos{foot.x, foot.y, foot.z};
                pos.x += static_cast<float>(std::rand()) *
                             4.656612873077393e-10f *
                             0.20000000298023224f -
                         0.10000000149011612f;
                pos.y += static_cast<float>(std::rand()) *
                             4.656612873077393e-10f *
                             0.20000000298023224f -
                         0.10000000149011612f;
                RwV3d vel;
                vel.x = static_cast<float>(std::rand()) *
                            4.656612873077393e-10f *
                            0.30000001192092896f -
                        0.15000000596046448f;
                vel.y = static_cast<float>(std::rand()) *
                            4.656612873077393e-10f *
                            0.30000001192092896f -
                        0.15000000596046448f;
                vel.z = 0.0f;
                if (!ext_bUsingAnimViewer) {
                    void* system = fieldAt<void*>(ext_Fx, 0x48);
                    ext_AddParticle(system, &pos, &vel, 0.0f, mult,
                                    -1.0f, 1.2000000476837158f,
                                    0.6000000238418579f, 0);
                }
            }
        }
    }
    if (wobble) {
        float speedSq = m_vecCurrentVelocity.x *
                            m_vecCurrentVelocity.x +
                        m_vecCurrentVelocity.y *
                            m_vecCurrentVelocity.y;
        fieldAt<uint32>(this, 0x934) = 0x40C90FDB;
        m_wobbleSpeed = speedSq * 20.0f + 0.4000000059604645f;
    }
    bool inWater = fieldAt<uint8>(this, 0x65) & 1;
    if (!inWater &&
        !ext_IsShallowWater(ext_SurfaceInfos, surface))
        return;
    CVector splash = foot;
    splash.z += 0.30000001192092896f;
    if (inWater) {
        CVector pos = positionOf(*this);
        float waterLevel = 0.0f;
        ext_GetWaterLevel(pos.x, pos.y, pos.z + 1.5f, &waterLevel,
                          true, nullptr);
        splash.x = pos.x + m_vecMoveSpeed.x *
                               CTimer::ms_fTimeStep * 2.0f;
        splash.y = pos.y + m_vecMoveSpeed.y *
                               CTimer::ms_fTimeStep * 2.0f;
        splash.z = waterLevel;
        if (pos.z - 0.4000000059604645f > waterLevel)
            return;
    } else if (m_pMat) {
        splash.x -= m_pMat->xy * 0.20000000298023224f;
        splash.y -= m_pMat->yy * 0.20000000298023224f;
        splash.z = foot.z + 0.30000001192092896f;
    } else {
        float heading = m_transform.m_heading;
        splash.x -= -std::sin(heading) * 0.20000000298023224f;
        splash.y -= std::cos(heading) * 0.20000000298023224f;
        splash.z = foot.z + 0.30000001192092896f;
    }
    ext_TriggerFootSplash(ext_Fx, splash);
    ext_PedAudioEvent(&m_PedAudioEntity, 0x36, 0.0f, 1.0f, nullptr,
                      0x27, 0, 0);
}

// 0x5A6194
void CPed::KillPedWithCar(CVehicle* vehicle, float speed,
                          bool blendAnim) {
    void* taskManager =
        static_cast<uint8*>(static_cast<void*>(m_pPedIntelligence)) +
        0x8;
    void* simplest = ext_GetSimplestActiveTask(taskManager);
    if (simplest) {
        simplest = ext_GetSimplestActiveTask(taskManager);
        auto* vtable = fieldAt<void**>(simplest, 0);
        auto getType =
            reinterpret_cast<int32 (*)(void*)>(vtable[0x28 / 8]);
        int32 type = getType(simplest);
        if (type == 0xDA)
            return;
        if (type == 0xCF || type == 0xD4) {
            if (m_pNOCollisionVehicle &&
                fieldAt<uint8>(vehicle, 0x5A) > 7)
                return;
            m_pNOCollisionVehicle =
                reinterpret_cast<CEntity*>(vehicle);
            return;
        }
    }
    if (m_pEntityStandingOn &&
        (fieldAt<uint8>(m_pEntityStandingOn, 0x5A) & 7) == 2) {
        if (fieldAt<int32>(m_pEntityStandingOn, 0x734) == 5)
            return;
        if (IsPlayer())
            return;
    } else if (m_pMyVehicle == vehicle) {
        if (fieldAt<int32>(vehicle, 0x734) == 5 ||
            fieldAt<int32>(vehicle, 0x738) == 4)
            return;
    }
    void* task = ext_FindActiveTaskByType(taskManager, 0x3EC);
    auto* vehPhysical = reinterpret_cast<CPhysical*>(vehicle);
    if (task && fieldAt<void*>(task, 0x20) == vehicle) {
        float vehSpeedSq =
            vehPhysical->m_vecMoveSpeed.x *
                vehPhysical->m_vecMoveSpeed.x +
            vehPhysical->m_vecMoveSpeed.y *
                vehPhysical->m_vecMoveSpeed.y +
            vehPhysical->m_vecMoveSpeed.z *
                vehPhysical->m_vecMoveSpeed.z;
        if (vehSpeedSq < 0.02250000089406967f)
            return;
    }
    CVector pedPos = positionOf(*this);
    CVector vehPos = positionOf(
        *reinterpret_cast<CEntity*>(vehicle));
    CVector diff(pedPos.x - vehPos.x, pedPos.y - vehPos.y,
                 pedPos.z - vehPos.z);
    bool bigHit = speed > 12.0f && !IsPlayer();
    if (!bigHit) {
        bool smallHit = speed > 3.0f &&
                        fieldAt<float>(this, 0x138) <
                            -0.800000011920929f;
        if (!smallHit) {
            if (speed <= 6.0f)
                return;
            if (speed <= 10.0f && IsPlayer())
                return;
        }
        // Small/medium hit: damage event only.
        m_nPedFlags.bIsStanding = 0;
        CVector2D negVel(-vehPhysical->m_vecMoveSpeed.x,
                         -vehPhysical->m_vecMoveSpeed.y);
        int32 dir = GetLocalDirection(negVel);
        float damage = 30.0f;
        if (IsPlayer() && fieldAt<int32>(vehicle, 0x738) == 6)
            damage = 150.0f;
        uint8 calculator[0x40];
        ext_DamageCalculatorCtor(
            calculator, reinterpret_cast<CEntity*>(vehicle),
            damage, static_cast<eWeaponType>(0x31), 3, false);
        uint8 event[0x80];
        ext_EventDamageCtor(
            event, reinterpret_cast<CEntity*>(vehicle),
            CTimer::m_snTimeInMilliseconds,
            static_cast<eWeaponType>(0x31), 3,
            static_cast<uint8>(dir), false,
            m_nPedFlags.bInVehicle);
        if (ext_EventDamageAffectsPed(event, this)) {
            ext_ComputeDamageResponse(calculator, this, event + 0x40,
                                      true);
            fieldAt<int32>(event, 0x48) = 0;
            fieldAt<int32>(event, 0x4C) = dir + 0x18;
            fieldAt<float>(event, 0x50) = 1.0f;
            fieldAt<float>(event, 0x54) = 1.0f;
            fieldAt<float>(event, 0x58) = 8.0f;
            if (blendAnim) {
                void* assoc = ext_BlendAnimation(
                    reinterpret_cast<RpClump*>(m_pRwObject),
                    static_cast<AssocGroupId>(0),
                    static_cast<AnimationId>(dir + 0x18), 8.0f);
                fieldAt<float>(assoc, 0x3C) = 1.0f;
                fieldAt<uint8>(event, 0x45) |= 4;
            }
            ext_EventGroupAdd(
                static_cast<uint8*>(
                    static_cast<void*>(m_pPedIntelligence)) +
                    0xC8,
                event, false);
            if (!IsPlayer() ||
                (fieldAt<uint8>(this, 0x29) & 0x10) ||
                fieldAt<int32>(vehicle, 0x738) == 6 ||
                fieldAt<float>(this, 0x138) >=
                    -0.800000011920929f)
                m_pNOCollisionVehicle =
                    reinterpret_cast<CEntity*>(vehicle);
            fieldAt<uint8>(m_pPedIntelligence, 0x400) = 1;
        }
        m_nPedFlags.bHitSomethingLastFrame = 0;
        bool flag12 = fieldAt<uint32>(this, 0x28) & 0x1000;
        if (fieldAt<int32>(vehicle, 0x738) == 6) {
            if (flag12) {
                m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
            } else {
                CVector normal = vehPhysical->m_vecMoveSpeed;
                ext_VectorNormalise(&normal);
                float dot = m_vecMoveSpeed.x * normal.x +
                            m_vecMoveSpeed.y * normal.y +
                            m_vecMoveSpeed.z * normal.z;
                m_vecMoveSpeed.x =
                    m_vecMoveSpeed.x - normal.x * dot +
                    vehPhysical->m_vecMoveSpeed.x *
                        0.30000001192092896f;
                m_vecMoveSpeed.y =
                    m_vecMoveSpeed.y - normal.y * dot +
                    vehPhysical->m_vecMoveSpeed.y *
                        0.30000001192092896f;
                m_vecMoveSpeed.z =
                    m_vecMoveSpeed.z - normal.z * dot +
                    vehPhysical->m_vecMoveSpeed.z *
                        0.30000001192092896f;
            }
        } else if (flag12) {
            m_vecMoveSpeed.z = 0.0f;
        } else {
            m_vecMoveSpeed = CVector(
                vehPhysical->m_vecMoveSpeed.x * 0.75f,
                vehPhysical->m_vecMoveSpeed.y * 0.75f, 0.0f);
        }
        if (ext_KnockDownPeds())
            ext_VehicleAudioEvent(
                static_cast<uint8*>(static_cast<void*>(vehicle)) +
                    0x198,
                0x79, 0.0f);
        Say(0x159, 0, 1.0f, 0, 0, 0);
        ext_EventDamageDtor(event);
        ext_DamageCalculatorDtor(calculator);
        return;
    }
    // Big hit.
    int32 randSaved = std::rand();
    if (ext_FindPlayerVehicle(-1, false) == vehicle) {
        float vehSpeed = std::sqrt(
            vehPhysical->m_vecMoveSpeed.x *
                vehPhysical->m_vecMoveSpeed.x +
            vehPhysical->m_vecMoveSpeed.y *
                vehPhysical->m_vecMoveSpeed.y +
            vehPhysical->m_vecMoveSpeed.z *
                vehPhysical->m_vecMoveSpeed.z);
        int32 shake = static_cast<int32>(
            std::min(vehSpeed * 100.0f * 2000.0f /
                             fieldAt<float>(vehicle, 0xB0) +
                         80.0f,
                     250.0f));
        void* pad = ext_GetPad(0);
        ext_StartShake(pad, static_cast<int16>(40000 / shake),
                       static_cast<uint8>(shake), 0);
    }
    m_nPedFlags.bIsStanding = 0;
    CVector2D negVel(-vehPhysical->m_vecMoveSpeed.x,
                     -vehPhysical->m_vecMoveSpeed.y);
    int32 dir = GetLocalDirection(negVel);
    void* colModel = ext_GetColModel(
        reinterpret_cast<CEntity*>(vehicle));
    int32 mode = 0;
    int32 weapon = 0x31;
    auto knockAudio = [this, vehicle](int32 eventId) {
        if (ext_KnockDownPeds())
            ext_VehicleAudioEvent(
                static_cast<uint8*>(static_cast<void*>(vehicle)) +
                    0x198,
                eventId, 0.0f);
    };
    auto trainBranch = [&]() {
        m_vecMoveSpeed = CVector(
            vehPhysical->m_vecMoveSpeed.x * 0.8999999761581421f,
            vehPhysical->m_vecMoveSpeed.y * 0.8999999761581421f,
            0.0f);
        if ((dir | 2) == 3)
            dir = 2;
        knockAudio(0x77);
        mode = 2;
        weapon = 0x32;
    };
    CMatrix* vehMat = fieldAt<CMatrix*>(vehicle, 0x18);
    if (fieldAt<int32>(vehicle, 0x738) == 6) {
        trainBranch();
    } else {
        float upDot = vehPhysical->m_vecMoveSpeed.x * vehMat->xy +
                      vehPhysical->m_vecMoveSpeed.y * vehMat->yy +
                      vehPhysical->m_vecMoveSpeed.z * vehMat->zy;
        if (upDot < 0.0f) {
            knockAudio(0x77);
            mode = 0;
            weapon = 0x31;
        } else {
            float rightRel = diff.x * vehMat->xx +
                             diff.y * vehMat->yx +
                             diff.z * vehMat->zx;
            float colMaxX = fieldAt<float>(colModel, 0xC);
            if (std::fabs(rightRel) > colMaxX * 0.9900000095367432f) {
                mode = rightRel > 0.0f ? 4 : 3;
                float upRel = diff.x * vehMat->xy +
                              diff.y * vehMat->yy +
                              diff.z * vehMat->zy;
                if (std::fabs(upRel) <
                    fieldAt<float>(colModel, 0x10) *
                        0.8500000238418579f) {
                    m_vecMoveSpeed = CVector(
                        vehPhysical->m_vecMoveSpeed.x *
                            0.8999999761581421f,
                        vehPhysical->m_vecMoveSpeed.y *
                            0.8999999761581421f,
                        0.0f);
                    if ((dir | 2) == 3)
                        dir = 2;
                    weapon = 0x32;
                } else {
                    weapon = 0x31;
                }
                knockAudio(0x77);
            } else if ((randSaved & 3) == 1 ||
                       ((randSaved & 3) != 0 &&
                        diff.x * vehMat->xz + diff.y * vehMat->yz +
                                diff.z * vehMat->zz <=
                            0.10000000149011612f) ||
                       (fieldAt<uint8>(
                            fieldAt<void*>(vehicle, 0x4A8), 0xCC) &
                        8)) {
                trainBranch();
            } else {
                // Fly over the bonnet.
                float colMaxY = fieldAt<float>(colModel, 0x10);
                float colMinY = fieldAt<float>(colModel, 0x4);
                float colMaxZ = fieldAt<float>(colModel, 0x14);
                float width = colMaxY;
                float topZ = vehPos.z + colMaxZ * vehMat->zz;
                if (vehMat->zz < -0.20000000298023224f) {
                    topZ += colMinY * vehMat->zz;
                    width = colMaxY - colMinY;
                } else if (vehMat->zz >
                           0.10000000149011612f) {
                    if (topZ > pedPos.z) {
                        m_pMat->tz += (topZ - pedPos.z) * 0.5f;
                        topZ += (topZ - pedPos.z) * 0.25f;
                    }
                }
                float vehSpeed = std::sqrt(
                    vehPhysical->m_vecMoveSpeed.x *
                        vehPhysical->m_vecMoveSpeed.x +
                    vehPhysical->m_vecMoveSpeed.y *
                        vehPhysical->m_vecMoveSpeed.y +
                    vehPhysical->m_vecMoveSpeed.z *
                        vehPhysical->m_vecMoveSpeed.z);
                float fly = (topZ - pedPos.z) / (width / vehSpeed);
                fly *= static_cast<float>(
                    1.5 + (std::rand() & 0xFF) * 0.002);
                CVector vel = vehPhysical->m_vecMoveSpeed;
                ext_VectorNormalise(&vel);
                float scale = fly * 0.20000000298023224f;
                m_vecMoveSpeed = CVector(
                    vel.x * scale, vel.y * scale,
                    vel.z * scale + fly);
                dir += dir <= 1 ? 2 : -2;
                if (fieldAt<int32>(vehicle, 0x734) == 0) {
                    void* part = ext_RemoveBonnet(vehicle);
                    if (part) {
                        auto* partPhysical =
                            static_cast<CPhysical*>(part);
                        float sign = (std::rand() & 1) ? 1.0f
                                                       : -1.0f;
                        partPhysical->m_vecMoveSpeed = CVector(
                            m_vecMoveSpeed.x +
                                sign * vehMat->xx * 0.1f +
                                vehMat->xz * 0.5f,
                            m_vecMoveSpeed.y +
                                sign * vehMat->yx * 0.1f +
                                vehMat->yz * 0.5f,
                            m_vecMoveSpeed.z +
                                sign * vehMat->zx * 0.1f +
                                vehMat->zz * 0.5f);
                        partPhysical->ApplyTurnForce(
                            CVector(vehMat->xz * 10.0f,
                                    vehMat->yz * 10.0f,
                                    vehMat->zz * 10.0f),
                            CVector(vehMat->xy * 10.0f,
                                    vehMat->yy * 10.0f,
                                    vehMat->zy * 10.0f));
                    }
                }
                pedPos = positionOf(*this);
                diff = CVector(pedPos.x - vehPos.x,
                               pedPos.y - vehPos.y,
                               pedPos.z - vehPos.z);
                knockAudio(0x7A);
                mode = 1;
                weapon = 0x31;
            }
        }
    }
    void* driver = fieldAt<void*>(vehicle, 0x5A0);
    if (driver)
        ext_ReportCrime(m_nPedType == 6 ? 11 : 10,
                        reinterpret_cast<CEntity*>(this),
                        static_cast<CPed*>(driver));
    uint8 calculator[0x40];
    ext_DamageCalculatorCtor(
        calculator, reinterpret_cast<CEntity*>(vehicle), 1000.0f,
        static_cast<eWeaponType>(weapon), 3, false);
    uint8 event[0x80];
    ext_EventDamageCtor(event, reinterpret_cast<CEntity*>(vehicle),
                        CTimer::m_snTimeInMilliseconds,
                        static_cast<eWeaponType>(weapon), 3,
                        static_cast<uint8>(dir), false,
                        m_nPedFlags.bInVehicle);
    int32 r = std::rand() & 3;
    int32 anim;
    if (dir > 3) {
        anim = 0xBF;
    } else if (dir == 0) {
        anim = (mode == 3 && r > 1) ? 0x19
               : (r > 1 && mode > 4) ? 0x1B
                                     : 0x18;
    } else if (dir == 1) {
        anim = 0x16;
    } else if (dir == 2) {
        anim = (mode == 3 && r > 1) ? 0x16
               : (r > 1 && mode > 4) ? 0x17
                                     : 0x1A;
    } else {
        anim = 0x17;
    }
    if (ext_EventDamageAffectsPed(event, this)) {
        float vehSpeed = std::sqrt(
            vehPhysical->m_vecMoveSpeed.x *
                vehPhysical->m_vecMoveSpeed.x +
            vehPhysical->m_vecMoveSpeed.y *
                vehPhysical->m_vecMoveSpeed.y +
            vehPhysical->m_vecMoveSpeed.z *
                vehPhysical->m_vecMoveSpeed.z);
        float respA, respB;
        if (weapon == 0x31) {
            respA = vehSpeed * 8.0f;
            respB = 1.0f;
        } else {
            respA = vehSpeed * speed;
            respB = vehSpeed * 16.0f + 1.0f;
        }
        ext_ComputeDamageResponse(calculator, this, event + 0x40,
                                  true);
        fieldAt<int32>(event, 0x48) = 0;
        fieldAt<int32>(event, 0x4C) = anim;
        fieldAt<float>(event, 0x50) = respA + 4.0f;
        fieldAt<float>(event, 0x54) = respB;
        if (blendAnim) {
            void* assoc = ext_BlendAnimation(
                reinterpret_cast<RpClump*>(m_pRwObject),
                static_cast<AssocGroupId>(0),
                static_cast<AnimationId>(anim), speed);
            fieldAt<float>(assoc, 0x3C) = respB;
            fieldAt<uint8>(event, 0x45) |= 4;
        }
        ext_EventGroupAdd(
            static_cast<uint8*>(
                static_cast<void*>(m_pPedIntelligence)) +
                0xC8,
            event, false);
        if (!m_pNOCollisionVehicle)
            m_pNOCollisionVehicle =
                reinterpret_cast<CEntity*>(vehicle);
        m_nPedFlags.bHitSomethingLastFrame = mode != 1;
        fieldAt<uint8>(m_pPedIntelligence, 0x400) = 1;
    } else {
        m_nPedFlags.bHitSomethingLastFrame = 0;
    }
    Say(0x156, 0, 1.0f, 0, 0, 0);
    ext_EventDamageDtor(event);
    ext_DamageCalculatorDtor(calculator);
    // Push the vehicle away.
    CVector rel = diff;
    float atDot = rel.x * vehMat->xz + rel.y * vehMat->yz +
                  rel.z * vehMat->zz;
    rel.x -= vehMat->xz * atDot;
    rel.y -= vehMat->yz * atDot;
    rel.z -= vehMat->zz * atDot;
    CVector relNormal = rel;
    ext_VectorNormalise(&relNormal);
    float dot = relNormal.x * vehPhysical->m_vecMoveSpeed.x +
                relNormal.y * vehPhysical->m_vecMoveSpeed.y +
                relNormal.z * vehPhysical->m_vecMoveSpeed.z;
    if (!m_nPedFlags.bKnockedUpIntoAir)
        relNormal.z -= 0.20000000298023224f;
    float vehMass = fieldAt<float>(vehicle, 0xB0);
    float factor = std::min(vehMass, 1600.0f) * dot *
                   (fieldAt<int32>(vehicle, 0x734) == 9 ? -0.75f
                                                        : -0.5f) *
                   std::min(vehMass / 1600.0f, 1.0f);
    vehPhysical->ApplyForce(
        CVector(relNormal.x * factor, relNormal.y * factor,
                relNormal.z * factor),
        CVector(diff.x * 0.25f, diff.y * 0.25f, diff.z * 0.25f),
        true);
}

// 0x5996DC
int32 CPed::ProcessEntityCollision(CEntity* entity,
                                   CColPoint* colPoints) {
    float scale[2] = {1.0f, 1.0f};
    void* modelInfo = ext_ModelInfoPtrs[m_nModelIndex];
    void* colModel = fieldAt<void*>(modelInfo, 0x30);
    float heading = -1001.0f;
    // First-person aiming: face the camera direction.
    if (m_nPedFlags.bTestForBlockedPositions &&
        (fieldAt<uint8>(this, 0x28) & 1) && m_nPedType <= 1) {
        uint8 camIndex = fieldAt<uint8>(ext_TheCamera, 0x5F);
        uint8* camMode = ext_TheCamera + camIndex * 0x228;
        if (fieldAt<uint16>(camMode, 0x186) == 0x35) {
            void* task = ext_GetTaskUseGun(m_pPedIntelligence);
            if (task && fieldAt<void*>(task, 0x48) &&
                (fieldAt<uint8>(fieldAt<void*>(task, 0x48), 0x18) &
                 2)) {
                heading = m_pMat
                              ? std::atan2(-m_pMat->xy, m_pMat->yy)
                              : m_transform.m_heading;
                float camHeading = std::atan2(
                    -fieldAt<float>(camMode, 0x2E0),
                    fieldAt<float>(camMode, 0x2E4));
                if (m_pMat)
                    m_pMat->SetRotateZOnly(camHeading);
                else
                    m_transform.m_heading = camHeading;
            }
        }
    }
    if (m_nPedType <= 1)
        colModel = ext_ColModelPed2;
    if (!(fieldAt<uint8>(this, 0x28) & 1) &&
        !(fieldAt<uint8>(this, 0x66) & 1))
        return 0;
    uint8 entityType = fieldAt<uint8>(entity, 0x5A) & 7;
    bool isTrain = entityType == 2 &&
                   fieldAt<int32>(entity, 0x734) == 5;
    uint8* colData = fieldAt<uint8*>(colModel, 0x30);
    bool simplePath =
        (fieldAt<uint32>(this, 0x64) & 0x19000) ||
        m_pAttachToEntity || entityType == 3;
    // Two per-disc points: ProcessColModels writes aColPoints2[i]
    // per line/disc (up to 2 here) and the head check reads
    // point[1].m_vecPosition.z at +0x34 (batch11 triage).
    uint8 groundPoint[2 * 0x2C];
    std::memset(groundPoint, 0, sizeof(groundPoint));
    int32 count = 0;
    bool secondPass = false;
    if (!simplePath) {
        // Full ped collision model setup (sphere tweaks TERAMATI;
        // branch compression INFERENSI).
        if (!(fieldAt<uint8>(this, 0x28) & 2))
            fieldAt<uint64>(this, 0x28) |= 2;
        void* spheres = fieldAt<void*>(colData, 0x18);
        fieldAt<float>(spheres, 0x8) = 0.0f;
        fieldAt<float>(spheres, 0x18) = -4.0f;
        if (m_nPedFlags.bWasStanding)
            fieldAt<float>(spheres, 0x18) -=
                CTimer::ms_fTimeStep * 0.15000000596046448f;
        uint8* lines = fieldAt<uint8*>(colData, 0x8);
        float lineZ = fieldAt<float>(lines, 0x30) +
                      fieldAt<float>(lines, 0x34);
        if (fieldAt<uint64>(&m_nPedFlags, 0x8) & (1ull << 40)) {
            fieldAt<float>(spheres, 0x28) = lineZ;
            float v = fieldAt<float>(lines, 0x8) -
                      fieldAt<float>(lines, 0xC) + 1.0f;
            fieldAt<float>(spheres, 0x28) -= v;
            fieldAt<float>(spheres, 0x38) = lineZ + v;
            fieldAt<uint8>(colData, 0x6) = 2;
            secondPass = true;
            fieldAt<float>(colModel, 0x24) =
                fieldAt<float>(spheres, 0x38);
            fieldAt<float>(colModel, 0x14) =
                fieldAt<float>(spheres, 0x38);
        } else {
            fieldAt<uint8>(colData, 0x6) = 1;
            secondPass = true;
            fieldAt<float>(colModel, 0x14) = 0.949999988079071f;
            fieldAt<float>(colModel, 0x24) =
                std::fabs(fieldAt<float>(spheres, 0x18));
        }
        fieldAt<float>(colModel, 0x8) =
            fieldAt<float>(spheres, 0x18);
    } else {
        fieldAt<uint8>(colData, 0x6) = 0;
        fieldAt<float>(colModel, 0x24) = 1.0f;
        fieldAt<float>(colModel, 0x14) = 0.949999988079071f;
        fieldAt<float>(colModel, 0x8) = -1.0f;
    }
    bool boolArg = false;
    if (fieldAt<uint8>(this, 0x28) & 0x10) {
        if (entityType == 1 ||
            (fieldAt<uint8>(entity, 0x64) & 4))
            boolArg = true;
    }
    if (!entity->m_pMat) {
        ext_AllocateMatrix(entity);
        ext_UpdateMatrix(&entity->m_transform, entity->m_pMat);
    }
    count = ext_ProcessColModels(m_pMat, colModel, entity->m_pMat,
                                 ext_GetColModel(entity), colPoints,
                                 groundPoint, scale, boolArg);
    float groundZ = fieldAt<float>(groundPoint, 0x8);
    if (secondPass) {
        fieldAt<uint8>(colData, 0x6) = 0;
        fieldAt<float>(colModel, 0x24) = 1.0f;
        fieldAt<float>(colModel, 0x8) = -4.0f;
        fieldAt<float>(colModel, 0x14) = 0.949999988079071f;
        if (scale[0] < 1.0f) {
            // Standing candidate: check head height / train roof.
            bool standing = m_nPedFlags.bIsStanding;
            if (standing && m_pMat->tz >= groundZ + 1.0f &&
                m_pMat->tz < groundZ + 3.0f && isTrain)
                goto filterPoints;
            if (count >= 1)
                goto standingLogic;
            goto tail;
        }
        if ((fieldAt<uint64>(&m_nPedFlags, 0x8) & (1ull << 40)) &&
            scale[1] < 1.0f) {
            float headZ = fieldAt<float>(groundPoint, 0x34);
            if (headZ < m_fHitHeadHeight &&
                !(entityType >= 2 && entityType <= 4 &&
                  !(fieldAt<uint8>(entity, 0x64) & 8))) {
                m_fHitHeadHeight = headZ;
                if (m_nPedFlags.bIsStanding) {
                    CVector pos = positionOf(*this);
                    if (headZ < pos.z + CTimer::ms_fTimeStep &&
                        m_pMat)
                        m_pMat->tz = headZ - CTimer::ms_fTimeStep;
                }
            }
        }
        m_nPedFlags.bWasStanding = 0;
        if (count >= 1)
            goto filterPoints;
        goto tail;
    }
    if (count < 1)
        goto tail;
standingLogic : {
    // Any steep normal?
    bool steep = false;
    for (int32 i = 0; i < count; i++) {
        uint8* point =
            reinterpret_cast<uint8*>(colPoints) + i * 0x2C;
        if (fieldAt<float>(point, 0x18) <
            -0.8669999837875366f)
            steep = true;
    }
    // Lighting balance from ground surface nibbles.
    uint8 surfaceByte = fieldAt<uint8>(groundPoint, 0x23);
    float lo = (surfaceByte & 0xF) * 0.5f / 15.0f;
    float hi = (surfaceByte >> 4) * 0.5f / 15.0f;
    float balance = lo + ext_DNBalanceParam * (hi - lo);
    if (m_nPedType < 2) {
        float blend = CTimer::ms_fTimeStep * 0.1f;
        fieldAt<float>(this, 0x188) =
            fieldAt<float>(this, 0x188) * (1.0f - blend) +
            blend * balance;
    } else {
        fieldAt<float>(this, 0x188) = balance;
    }
    if (!m_nPedFlags.bIsStanding &&
        (entityType == 4 || entityType == 2)) {
        m_pGroundPhysical =
            reinterpret_cast<CPhysical*>(entity);
        ext_RegisterReference(
            entity, reinterpret_cast<CEntity**>(&m_pGroundPhysical));
        CVector entityPos = positionOf(*entity);
        m_vecGroundOffset = CVector(
            fieldAt<float>(groundPoint, 0) - entityPos.x,
            fieldAt<float>(groundPoint, 0x4) - entityPos.y,
            groundZ - entityPos.z);
        m_pEntityStandingOn = entity;
        ext_RegisterReference(entity, &m_pEntityStandingOn);
        if (isTrain)
            m_nPedFlags.bOnBoat = 1;
        else
            m_nPedFlags.bOnBoat = 0;
        if (entityType == 2)
            fieldAt<float>(this, 0x188) =
                fieldAt<float>(m_pGroundPhysical, 0x188);
    } else {
        m_pEntityStandingOn = entity;
        ext_RegisterReference(entity, &m_pEntityStandingOn);
        fieldAt<uint64>(&m_nPedFlags, 0) &= ~0x8200000001ull;
        if (fieldAt<uint64>(&m_nPedFlags, 0x8) & (1ull << 40)) {
            if (scale[1] < 1.0f) {
                float headZ = fieldAt<float>(groundPoint, 0x34);
                if (headZ < m_fHitHeadHeight &&
                    !(entityType >= 2 && entityType <= 4 &&
                      !(fieldAt<uint8>(entity, 0x64) & 8)))
                    m_fHitHeadHeight = headZ;
            }
        }
    }
    // Ground height snap.
    bool headStuck = fieldAt<uint64>(&m_nPedFlags, 0) &
                     (1ull << 53);
    if (headStuck && m_pMat && groundZ + 1.0f < m_pMat->tz) {
        if (entityType == 1) {
            float dot = fieldAt<float>(groundPoint, 0x10) *
                            m_vecMoveSpeed.x +
                        fieldAt<float>(groundPoint, 0x14) *
                            m_vecMoveSpeed.y +
                        fieldAt<float>(groundPoint, 0x18) *
                            m_vecMoveSpeed.z;
            if (dot > 0.0f || steep)
                goto snapDone;
        } else if (entityType == 2) {
            goto snapDone;
        }
    }
    if (!steep && !headStuck) {
        float target = groundZ + 1.0f;
        if (m_fHitHeadHeight < 99999.9921875f &&
            m_fHitHeadHeight < target + CTimer::ms_fTimeStep) {
            float clamped =
                std::min(m_fHitHeadHeight - CTimer::ms_fTimeStep,
                         target);
            if (m_pMat)
                m_pMat->tz = clamped;
        } else if (m_pMat) {
            m_pMat->tz = target;
        }
        if (headStuck)
            fieldAt<uint64>(&m_nPedFlags, 0) &= ~(1ull << 53);
    }
snapDone:
    m_LastMaterialToHaveBeenStandingOn =
        fieldAt<uint8>(groundPoint, 0x23);
    m_vecGroundNormal = CVector(
        fieldAt<float>(groundPoint, 0x10),
        fieldAt<float>(groundPoint, 0x14),
        fieldAt<float>(groundPoint, 0x18));
    if (ext_IsSteepSlope(ext_SurfaceInfos,
                         m_LastMaterialToHaveBeenStandingOn))
        m_nPedFlags.bHitSteepSlope = 1;
    // Fall damage.
    void* assoc = ext_RpAnimBlendClumpGetAssociation(
        reinterpret_cast<RpClump*>(m_pRwObject), 0x78);
    CVector relSpeed = m_vecMoveSpeed;
    if (entityType >= 2 && entityType <= 4) {
        auto* other = reinterpret_cast<CPhysical*>(entity);
        relSpeed.x -= other->m_vecMoveSpeed.x;
        relSpeed.y -= other->m_vecMoveSpeed.y;
        relSpeed.z -= other->m_vecMoveSpeed.z;
    }
    if (!m_nPedFlags.bWasStanding) {
        float thresh = m_nPedState == PED_IDLE ? 0.16500000655651093f
                                               : 0.33000001311302185f;
        float fallThresh = m_nPedState == PED_IDLE ? -0.375f
                                                   : -0.25f;
        float horiz = std::sqrt(relSpeed.x * relSpeed.x +
                                relSpeed.y * relSpeed.y);
        bool hard = horiz > thresh &&
                    !(fieldAt<uint64>(&m_nPedFlags, 0) &
                      (1ull << 59));
        if (relSpeed.z < fallThresh || hard) {
            if (m_pNOCollisionVehicle !=
                    reinterpret_cast<CEntity*>(entity) &&
                m_pMyVehicle !=
                    reinterpret_cast<CVehicle*>(entity)) {
                bool soft = ext_IsSoftLanding(
                    ext_SurfaceInfos,
                    m_LastMaterialToHaveBeenStandingOn);
                float damage;
                if (relSpeed.z < -0.6000000238418579f) {
                    damage = 500.0f;
                } else {
                    float a = std::max(
                        horiz - (soft ? 0.25f : 0.375f), 0.0f);
                    float b = std::max(
                        (soft ? -0.375f : -0.25f) - relSpeed.z,
                        0.0f);
                    damage = a * 100.0f + b * 400.0f;
                }
                int32 dir;
                if (std::fabs(relSpeed.x) <=
                        0.009999999776482582f &&
                    std::fabs(relSpeed.y) <=
                        0.009999999776482582f) {
                    dir = 2;
                } else {
                    float angle = std::atan2(relSpeed.x,
                                             -relSpeed.y) -
                                  m_fCurrentHeading +
                                  0.7853981852531433f;
                    while (angle < 0.0f)
                        angle += 6.2831854820251465f;
                    dir = static_cast<int32>(
                              angle / 1.5707963705062866f) &
                          3;
                }
                uint8 event[0x80];
                ext_EventDamageCtor(event, entity,
                                    CTimer::m_snTimeInMilliseconds,
                                    static_cast<eWeaponType>(0x36),
                                    3, static_cast<uint8>(dir),
                                    false, false);
                if (ext_EventDamageAffectsPed(event, this)) {
                    uint8 calculator[0x40];
                    ext_DamageCalculatorCtor(
                        calculator, entity, damage,
                        static_cast<eWeaponType>(0x36), 3, false);
                    ext_ComputeDamageResponse(calculator, this,
                                              event + 0x40, true);
                    ext_EventGroupAdd(
                        static_cast<uint8*>(static_cast<void*>(
                            m_pPedIntelligence)) +
                            0xC8,
                        event, false);
                    ext_DamageCalculatorDtor(calculator);
                }
                ext_EventDamageDtor(event);
            }
        } else if (assoc && !m_nPedFlags.bWasStanding &&
                   relSpeed.z <
                       CTimer::ms_fTimeStep *
                           -0.01600000075995922f &&
                   m_pMyVehicle !=
                       reinterpret_cast<CVehicle*>(entity)) {
            uint8 event[0x80];
            ext_EventDamageCtor(event, entity,
                                CTimer::m_snTimeInMilliseconds,
                                static_cast<eWeaponType>(0x36), 3,
                                2, false, false);
            if (ext_EventDamageAffectsPed(event, this)) {
                uint8 calculator[0x40];
                ext_DamageCalculatorCtor(
                    calculator, entity, 15.0f,
                    static_cast<eWeaponType>(0x36), 3, false);
                ext_ComputeDamageResponse(calculator, this,
                                          event + 0x40, true);
                ext_EventGroupAdd(
                    static_cast<uint8*>(
                        static_cast<void*>(m_pPedIntelligence)) +
                        0xC8,
                    event, false);
                ext_DamageCalculatorDtor(calculator);
            }
            ext_EventDamageDtor(event);
        }
    }
    m_vecMoveSpeed.z = 0.0f;
    m_nPedFlags.bIsStanding = 1;
    // Re-run collision for player peds still above ground.
    if (m_pMat && m_pMat->tz > groundZ + 0.1f &&
        fieldAt<uint8>(colData, 0x6) == 0 && m_nPedType <= 1) {
        count = ext_ProcessColModels(
            m_pMat, colModel, entity->m_pMat,
            ext_GetColModel(entity), colPoints, nullptr, nullptr,
            false);
    }
}
filterPoints:
    // Remove points that should not push the ped; set blocked
    // flags from surface types (compressed INFERENSI).
    for (int32 i = 0; i < count; i++) {
        uint8* point =
            reinterpret_cast<uint8*>(colPoints) + i * 0x2C;
        bool remove = false;
        if (m_nPedFlags.bTestForBlockedPositions &&
            (fieldAt<uint8>(this, 0x28) & 1) &&
            fieldAt<uint8>(point, 0x21) >= 3) {
            uint8 surface = fieldAt<uint8>(point, 0x21);
            if (entityType == 3) {
                void* otherFlags =
                    static_cast<uint8*>(static_cast<void*>(entity)) +
                    0x584;
                if (fieldAt<uint64>(otherFlags, 0x8) &
                    (1ull << 20))
                    remove = true;
                else if (!(fieldAt<uint64>(otherFlags, 0) &
                           0x4000000ull))
                    remove = surface == 6 || surface == 5 ||
                             surface == 8 || surface == 4;
            } else {
                remove = surface == 6 || surface == 5 ||
                         surface == 8 || surface == 4;
            }
            if (surface == 6)
                fieldAt<uint64>(&m_nPedFlags, 0x8) |=
                    0x10000ull;
            else if (surface == 8)
                fieldAt<uint64>(&m_nPedFlags, 0x8) |=
                    0x40000ull;
            else if (surface == 5 || surface == 4)
                fieldAt<uint64>(&m_nPedFlags, 0x8) |=
                    0x20000ull;
            else
                fieldAt<uint64>(&m_nPedFlags, 0x8) |=
                    0x80000ull;
        } else if (entityType == 2 &&
                   fieldAt<int32>(entity, 0x738) == 6 &&
                   (fieldAt<uint8>(entity, 0x64) & 4) &&
                   fieldAt<float>(point, 0x18) < 0.0f) {
            fieldAt<float>(point, 0x18) = 0.0f;
            CVector* normal =
                reinterpret_cast<CVector*>(point + 0x10);
            ext_VectorNormalise(normal);
        }
        if (remove) {
            for (int32 j = i; j + 1 < count; j++) {
                std::memcpy(
                    reinterpret_cast<uint8*>(colPoints) + j * 0x2C,
                    reinterpret_cast<uint8*>(colPoints) +
                        (j + 1) * 0x2C,
                    0x2C);
            }
            count--;
            i--;
        }
    }
tail:
    if (heading > -1000.0f) {
        if (m_pMat)
            m_pMat->SetRotateZOnly(heading);
        else
            m_transform.m_heading = heading;
    }
    // Steep-slope normal fixups.
    if ((entityType == 1 ||
         (fieldAt<uint64>(entity, 0x28) & 0x40004ull)) &&
        m_nPedFlags.bWasStanding && count >= 1) {
        for (int32 i = 0; i < count; i++) {
            uint8* point =
                reinterpret_cast<uint8*>(colPoints) + i * 0x2C;
            CVector normal(fieldAt<float>(point, 0x10),
                           fieldAt<float>(point, 0x14),
                           fieldAt<float>(point, 0x18));
            if (normal.z < -0.9900000095367432f &&
                fieldAt<uint8>(point, 0x21) == 2 &&
                m_nPedType <= 1) {
                float horiz = std::max(
                    std::sqrt(m_vecMoveSpeed.x * m_vecMoveSpeed.x +
                              m_vecMoveSpeed.y * m_vecMoveSpeed.y),
                    0.0010000000474974513f);
                normal.x = -m_vecMoveSpeed.x / horiz;
                normal.y = -m_vecMoveSpeed.y / horiz;
                if (m_pMat)
                    m_pMat->tz -= 0.05000000074505806f;
                fieldAt<uint64>(&m_nPedFlags, 0) |=
                    0x20002000200020ull;
            } else {
                float len = std::sqrt(normal.x * normal.x +
                                      normal.y * normal.y);
                if (len != 0.0f) {
                    normal.x /= len;
                    normal.y /= len;
                }
            }
            ext_VectorNormalise(&normal);
            fieldAt<float>(point, 0x10) = normal.x;
            fieldAt<float>(point, 0x14) = normal.y;
            fieldAt<float>(point, 0x18) = normal.z;
            if (ext_IsSteepSlope(ext_SurfaceInfos,
                                 fieldAt<uint8>(point, 0x23)))
                m_nPedFlags.bHitSteepSlope = 1;
        }
    }
    if (scale[1] < 1.0f) {
        // Extra head collision point.
        uint8* point =
            reinterpret_cast<uint8*>(colPoints) + count * 0x2C;
        fieldAt<float>(point, 0x10) =
            fieldAt<float>(groundPoint, 0x24);
        fieldAt<float>(point, 0x14) =
            fieldAt<float>(groundPoint, 0x20);
        fieldAt<float>(point, 0x18) = 0.0f;
        CVector* normal = reinterpret_cast<CVector*>(point + 0x10);
        ext_VectorNormalise(normal);
        CVector pos = positionOf(*this);
        fieldAt<float>(point, 0) =
            pos.x - normal->x * 0.3499999940395355f;
        fieldAt<float>(point, 0x4) =
            pos.y - normal->y * 0.3499999940395355f;
        fieldAt<float>(point, 0x8) =
            pos.z - normal->z * 0.3499999940395355f;
        count++;
        m_nPedFlags.bHitSteepSlope = 1;
    }
    if (count > 0 || scale[0] < 1.0f) {
        AddCollisionRecord(entity);
        if (entityType != 1)
            reinterpret_cast<CPhysical*>(entity)
                ->AddCollisionRecord(this);
        if (count >= 1 &&
            (entityType == 1 ||
             (fieldAt<uint64>(entity, 0x28) & 0x40004ull)))
            fieldAt<uint64>(this, 0x28) |= 0x1000;
    }
    return count;
}

// 0x59C254. Branch structure compressed (labels instead of the
// original basic blocks); every condition/effect TERAMATI,
// the label layout itself INFERENSI.
void CPed::PreRenderAfterTest() {
    void* taskManager =
        static_cast<uint8*>(static_cast<void*>(m_pPedIntelligence)) + 0x8;
    if (ext_GetTaskSwim(m_pPedIntelligence)) {
        ext_SwimApplyRollAndPitch(ext_GetTaskSwim(m_pPedIntelligence),
                                  this);
        m_ik.m_flags &= ~8u;
    } else if (ext_GetTaskJetPack(m_pPedIntelligence)) {
        ext_JetPackApplyRollAndPitch(
            ext_GetTaskJetPack(m_pPedIntelligence), this);
        m_ik.m_flags &= ~8u;
    }
    if (ext_GetTaskInAir(m_pPedIntelligence)) {
        ext_InAirApplyRollAndPitch(ext_GetTaskInAir(m_pPedIntelligence),
                                   this);
        m_ik.m_flags &= ~8u;
    } else if ((m_ik.m_flags & 8u) ||
               (m_nPedType >= 2 && m_ik.m_fSlopePitch != 0.0f)) {
        ext_PitchForSlope(&m_ik);
    }
    m_nPedFlags.bCalledPreRender = 1;
    ext_UpdateRpHAnim(this);

    if (!ext_bSkipProcessThisFrame && m_pWeaponClump && m_pPlayerData &&
        m_WeaponSlots[m_nCurrentWeapon].m_eWeaponType ==
            WEAPONTYPE_MINIGUN) {
        void* frame = ext_GetFrameFromName(m_pWeaponClump, "minigun2");
        if (frame) {
            float angle = fieldAt<float>(m_pPlayerData, 0x80) *
                          CTimer::ms_fTimeStep * 180.0f /
                          3.1415927410125732f;
            ext_RwMatrixRotate(
                static_cast<uint8*>(frame) + 0x20, ext_XaxisIK, angle, 1);
        }
    }

    void* enterTask = nullptr; // task 0x2BD when on foot
    bool inCarTask = false;    // w24
    bool hasEnterTask = false; // w26
    bool doRealtime = false;
    if ((fieldAt<uint8>(this, 0x28) & 0x80) &&
        (fieldAt<uint16>(ext_CurrentColours, 0x48) != 0 ||
         ext_IsVisionFXActive())) {
        if (!m_nPedFlags.bInVehicle) {
            enterTask = ext_FindActiveTaskByType(taskManager, 0x2BD);
            hasEnterTask = enterTask != nullptr;
        } else if (ext_FindActiveTaskByType(taskManager, 0x2C0)) {
            inCarTask = true;
        } else {
            inCarTask =
                ext_FindActiveTaskByType(taskManager, 0x2BF) != nullptr;
        }
        int32 mobile = fieldAt<int32>(ext_MobileSettings, 0xD8);
        if ((mobile == 2 || m_nPedType == 0) &&
            fieldAt<uint8>(this, 0x4B) == 0)
            doRealtime = true;
    }
    if (doRealtime) {
        float px, py;
        if (m_nPedFlags.bCalledPreRender) {
            void* hier = ext_GetAnimHierarchyFromSkinClump(m_pRwObject);
            if (hier) {
                int32 idx = ext_RpHAnimIDGetIndex(hier, 0);
                uint8* mats = static_cast<uint8*>(
                    ext_RpHAnimHierarchyGetMatrixArray(hier));
                px = fieldAt<float>(mats + idx * 0x40, 0x30);
                py = fieldAt<float>(mats + idx * 0x40, 0x34);
            } else {
                CVector pos = positionOf(*this);
                px = pos.x;
                py = pos.y;
            }
        } else {
            CVector v = ext_MatrixTimesVector(
                *m_pMat,
                *reinterpret_cast<CVector*>(ext_aStdBonePosisions));
            px = v.x;
            py = v.y;
        }
        CVector camPos;
        {
            void* camMat = fieldAt<void*>(ext_TheCamera, 0x18);
            if (camMat) {
                camPos.x = fieldAt<float>(camMat, 0x30);
                camPos.y = fieldAt<float>(camMat, 0x34);
            } else {
                camPos.x = fieldAt<float>(ext_TheCamera, 0x8);
                camPos.y = fieldAt<float>(ext_TheCamera, 0xC);
            }
        }
        float dx = px - camPos.x;
        float dy = py - camPos.y;
        int32 mobile = fieldAt<int32>(ext_MobileSettings, 0xD8);
        if (dx * dx + dy * dy <= ext_MaxDistancePedShadowsSqr &&
            !(fieldAt<uint8>(this, 0x65) & 1)) {
            bool shadow = true; // w22
            bool headFromBone = false;
            if (!m_nPedFlags.bInVehicle) {
                if (hasEnterTask && mobile != 2) {
                    void* veh = fieldAt<void*>(enterTask, 0x18);
                    if (!veh) {
                        shadow = false;
                    } else {
                        int32 sub = fieldAt<int32>(veh, 0x738);
                        shadow = sub <= 10 && ((1u << sub) & 0x604u);
                        headFromBone = shadow;
                    }
                }
            } else if (inCarTask && mobile == 2) {
                headFromBone = true;
            } else if (m_pMyVehicle) {
                int32 sub = fieldAt<int32>(m_pMyVehicle, 0x738);
                if (!(sub <= 10 && ((1u << sub) & 0x604u)) &&
                    hasEnterTask && mobile != 2) {
                    void* veh = fieldAt<void*>(enterTask, 0x18);
                    if (!veh) {
                        shadow = false;
                    } else {
                        int32 sub2 = fieldAt<int32>(veh, 0x738);
                        shadow = sub2 <= 10 && ((1u << sub2) & 0x604u);
                        headFromBone = shadow;
                    }
                }
            } else if (hasEnterTask && mobile != 2) {
                void* veh = fieldAt<void*>(enterTask, 0x18);
                if (!veh) {
                    shadow = false;
                } else {
                    int32 sub = fieldAt<int32>(veh, 0x738);
                    shadow = sub <= 10 && ((1u << sub) & 0x604u);
                    headFromBone = shadow;
                }
            }
            float headZ;
            if (headFromBone || m_nPedFlags.bCalledPreRender) {
                void* hier =
                    ext_GetAnimHierarchyFromSkinClump(m_pRwObject);
                if (hier) {
                    int32 idx = ext_RpHAnimIDGetIndex(hier, 3);
                    uint8* mats = static_cast<uint8*>(
                        ext_RpHAnimHierarchyGetMatrixArray(hier));
                    headZ = fieldAt<float>(mats + idx * 0x40, 0x38);
                } else {
                    headZ = positionOf(*this).z;
                }
            } else {
                headZ = ext_MatrixTimesVector(
                            *m_pMat,
                            *reinterpret_cast<CVector*>(
                                ext_aStdBonePosisions + 0x24))
                            .z;
            }
            if (mobile != 2 &&
                ((static_cast<int32>(m_nPedState) & ~1) == 54 ||
                 headZ < positionOf(*this).z - 0.20000000298023224f))
                shadow = m_nPedFlags.bGetUpAnimStarted;
            if (shadow) {
                ext_DoShadowThisFrame(ext_RealTimeShadowMan,
                                      static_cast<CPhysical*>(this));
                if (fieldAt<void*>(this, 0x190))
                    goto shoulder;
                goto storeShadow;
            }
        }
        goto shoulder;
    }
    if ((fieldAt<uint8>(this, 0x28) & 0x80) &&
        (fieldAt<uint16>(ext_CurrentColours, 0x48) != 0 ||
         ext_IsVisionFXActive())) {
    storeShadow:
        if (!inCarTask && m_nPedFlags.bInVehicle)
            goto shoulder;
        {
            int32 i = ext_CurrentStoredValue;
            ext_StoreShadowForPedObject(
                this, ext_ShadowDisplacementX[i],
                ext_ShadowDisplacementY[i], ext_ShadowFrontX[i],
                ext_ShadowFrontY[i], ext_ShadowSideX[i],
                ext_ShadowSideY[i]);
        }
        if (static_cast<uint16>(m_nModelIndex) != 0)
            goto hierarchy;
        goto shoulderBody;
    }
shoulder:
    if (static_cast<uint16>(m_nModelIndex) != 0)
        goto hierarchy;
shoulderBody:
    ShoulderBoneRotation(
        reinterpret_cast<RpClump*>(m_pRwObject));
    fieldAt<uint64>(this, 0x28) |= 0x800000ull;
hierarchy: {
    void* hier = ext_GetAnimHierarchyFromSkinClump(m_pRwObject);
    float wind = 1.0f;
    bool windy = false;
    if (m_nPedType <= 1 &&
        ext_FindWindModifier(positionOf(*this), &wind, &wind))
        windy = !ext_PlayerNoRain();
    bool driving = false;
    if (static_cast<int32>(m_nPedState) == 50 && m_pMyVehicle) {
        int32 vehType = fieldAt<int32>(m_pMyVehicle, 0x734);
        if (vehType == 9) {
            driving = true;
        } else if (vehType == 0) {
            using Fn = bool (*)(void*);
            Fn fn = fieldAt<Fn>(fieldAt<void*>(m_pMyVehicle, 0), 0x140);
            driving = fn(m_pMyVehicle);
        }
    }
    if (m_pPlayerData) {
        void* clothes = fieldAt<void*>(m_pPlayerData, 0x8);
        uint32 key = fieldAt<uint32>(clothes, 0);
        if (key == ext_GetUppercaseKey("vest") ||
            key == ext_GetUppercaseKey("torso")) {
            driving = false;
            windy = false;
        }
    }
    auto boneMatrix = [hier](int32 bone) -> uint8* {
        int32 idx = ext_RpHAnimIDGetIndex(hier, bone);
        uint8* mats = static_cast<uint8*>(
            ext_RpHAnimHierarchyGetMatrixArray(hier));
        return mats + idx * 0x40;
    };
    if (driving || windy) {
        float amount = 0.0f;
        if (driving) {
            void* vehMat = fieldAt<void*>(m_pMyVehicle, 0x18);
            amount = fieldAt<float>(m_pMyVehicle, 0x68) *
                         fieldAt<float>(vehMat, 0x10) +
                     fieldAt<float>(m_pMyVehicle, 0x6C) *
                         fieldAt<float>(vehMat, 0x14) +
                     fieldAt<float>(m_pMyVehicle, 0x70) *
                         fieldAt<float>(vehMat, 0x18);
        }
        if (windy) {
            float w = std::fabs(wind - 1.0f);
            if (w > amount)
                amount = w;
        }
        auto randVec = [](float lo, float hi, RwV3d& v) {
            float range = hi - lo;
            v.x = lo + range * (static_cast<float>(std::rand()) *
                                4.656612873077393e-10f);
            v.y = lo + range * (static_cast<float>(std::rand()) *
                                4.656612873077393e-10f);
            v.z = lo + range * (static_cast<float>(std::rand()) *
                                4.656612873077393e-10f);
        };
        RwV3d vec;
        float lo = 1.0f - amount * 0.20000000298023224f;
        float hi = 1.0f + amount * 0.20000000298023224f;
        randVec(lo, hi, vec);
        ext_RwMatrixScale(boneMatrix(4), &vec, 1);
        float lo2 = 1.0f - amount * 0.10000000149011612f;
        float hi2 = 1.0f + amount * 0.10000000149011612f;
        randVec(lo2, hi2, vec);
        ext_RwMatrixScale(boneMatrix(0x1F), &vec, 1);
        ext_RwMatrixScale(boneMatrix(0x15), &vec, 1);
        if (driving || !ext_GetTaskJetPack(m_pPedIntelligence))
            ext_RwMatrixScale(boneMatrix(3), &vec, 1);
        randVec(lo, hi, vec);
        ext_RwMatrixScale(boneMatrix(0x20), &vec, 1);
        ext_RwMatrixScale(boneMatrix(0x16), &vec, 1);
    }
    if (m_nPedFlags.bRemoveHead &&
        static_cast<uint8>(m_nLimbRemoveIndex) == 2) {
        RwV3d zero = {0.0f, 0.0f, 0.0f};
        ext_RwMatrixScale(boneMatrix(5), &zero, 1);
        ext_RwMatrixScale(boneMatrix(8), &zero, 1);
        ext_RwMatrixScale(boneMatrix(6), &zero, 1);
        ext_RwMatrixScale(boneMatrix(7), &zero, 1);
    }
    RwV3d axis = {0.0f, 0.0f, 1.0f};
    if (m_wobble > 0.0f) {
        float angle = std::sin(m_wobble) * -5.0f;
        m_wobble = m_wobble - m_wobbleSpeed * CTimer::ms_fTimeStep;
        if (m_nPedType >= 2) {
            ext_RwMatrixRotate(boneMatrix(0x12E), &axis, angle, 1);
            ext_RwMatrixRotate(boneMatrix(0x12D), &axis, angle, 1);
        }
        ext_RwMatrixRotate(boneMatrix(0xC9), &axis, angle, 1);
    }
    if (ext_Earthquake > 0.0f) {
        float r = static_cast<float>(std::rand()) *
                  4.656612873077393e-10f;
        float angle = (ext_Earthquake - 2.0f * ext_Earthquake * r) *
                      0.0024999999441206455f;
        static const int32 bones[] = {0x2A, 0x34, 0x21, 0x17, 0x20,
                                      0x16, 0x2B, 0x35, 0x22, 0x18, 5};
        for (int32 bone : bones)
            ext_RwMatrixRotate(boneMatrix(bone), &axis, angle, 2);
    }
    if (m_nPedFlags.bRemoveHead &&
        static_cast<uint8>(m_nLimbRemoveIndex) == 2 &&
        !m_nPedFlags.bIsDyingStuck &&
        static_cast<int32>(m_nPedState) != 55 &&
        (ext_FrameCounter & 4u)) {
        void* hier2 = ext_GetAnimHierarchyFromSkinClump(m_pRwObject);
        int32 idx = ext_RpHAnimIDGetIndex(hier2, 5);
        uint8* mats = static_cast<uint8*>(
            ext_RpHAnimHierarchyGetMatrixArray(hier2));
        CVector pos(fieldAt<float>(mats + idx * 0x40, 0x30),
                    fieldAt<float>(mats + idx * 0x40, 0x34),
                    fieldAt<float>(mats + idx * 0x40, 0x38));
        CVector dir(fieldAt<float>(m_pMat, 0x20) * 0.6000000238418579f,
                    fieldAt<float>(m_pMat, 0x24) * 0.6000000238418579f,
                    fieldAt<float>(m_pMat, 0x28) * 0.6000000238418579f);
        ext_AddBlood(ext_g_fx, pos, dir, 0x10,
                     fieldAt<float>(this, 0x188));
    }
    // Rain: animate the ped col model and splash on its spheres,
    // else splash on the player (original falls into the player
    // splash from every gate failure).
    bool colSplash = false;
    void* colData = nullptr;
    CVector playerSpeed(0.0f, 0.0f, 0.0f);
    if (ext_Rain > 0.30000001192092896f &&
        fieldAt<float>(ext_TheCamera, 0x15C) > 15.0f &&
        !m_nPedFlags.bInVehicle && ext_currArea == 0 &&
        positionOf(*this).z < 900.0f && !ext_CamNoRain()) {
        CVector pos = positionOf(*this);
        void* camMat = fieldAt<void*>(ext_TheCamera, 0x18);
        CVector camPos = camMat
            ? CVector(fieldAt<float>(camMat, 0x30),
                      fieldAt<float>(camMat, 0x34),
                      fieldAt<float>(camMat, 0x38))
            : CVector(fieldAt<float>(ext_TheCamera, 0x8),
                      fieldAt<float>(ext_TheCamera, 0xC),
                      fieldAt<float>(ext_TheCamera, 0x10));
        float ddx = camPos.x - pos.x;
        float ddy = camPos.y - pos.y;
        float ddz = camPos.z - pos.z;
        if (std::sqrt(ddx * ddx + ddy * ddy + ddz * ddz) < 25.0f) {
            void* mi = ext_ms_modelInfoPtrs[static_cast<int16>(
                m_nModelIndex)];
            ext_AnimatePedColModelSkinnedWorld(mi, m_pRwObject);
            colData = fieldAt<void*>(fieldAt<void*>(mi, 0x60), 0x30);
            playerSpeed = *ext_FindPlayerSpeed(-1);
            if (std::fabs(playerSpeed.x) <= 0.05000000074505806f &&
                std::fabs(playerSpeed.y) <= 0.05000000074505806f) {
                int32 state = static_cast<int32>(m_nPedState);
                uint64 mask = 0xC000400000030000ull;
                colSplash = !(state <= 55 && ((mask >> state) & 1ull));
            }
        }
    }
    if (colSplash && IsPedHeadAbovePos(0.30000001192092896f) &&
        !ext_RpAnimBlendClumpGetAssociation(m_pRwObject, 10) &&
        fieldAt<int16>(colData, 0) >= 1) {
        int32 count = fieldAt<int16>(colData, 0);
        uint8* spheres = fieldAt<uint8*>(colData, 0x8);
        CVector vel(playerSpeed.x * 50.0f, playerSpeed.y * 50.0f,
                    playerSpeed.z * 50.0f);
        for (int32 i = 0; i < count; i++) {
            uint8* sphere = spheres + i * 0x14;
            uint8 type = fieldAt<uint8>(sphere, 0x11);
            if (type > 9 || !((1u << type) & 0x260u))
                continue;
            alignas(8) uint8 mult[0x20];
            ext_FxPrtMultCtor(mult, 1.0f, 1.0f, 1.0f,
                              0.3499999940395355f, 0.009999999776482582f,
                              0.0f, 0.029999999329447746f);
            RwV3d pos = {fieldAt<float>(sphere, 0),
                         fieldAt<float>(sphere, 0x4),
                         fieldAt<float>(sphere, 0x8)};
            pos.x += static_cast<float>(std::rand()) *
                         4.656612873077393e-10f * 0.1599999964237213f -
                     0.07999999821186066f;
            pos.y += static_cast<float>(std::rand()) *
                         4.656612873077393e-10f * 0.1599999964237213f -
                     0.07999999821186066f;
            pos.z += fieldAt<float>(sphere, 0xC) * 0.75f;
            RwV3d v = {vel.x, vel.y, vel.z};
            ext_AddParticle(ext_g_fx + 0x60, &pos, &v, 0.0f, mult,
                            -1.0f, 1.2000000476837158f,
                            0.6000000238418579f, 0);
        }
    }
    if (m_pPlayerData &&
        fieldAt<int8>(m_pPlayerData, 0xA8) >= 1 &&
        fieldAt<uint8>(m_pPlayerData, 0xAA) <= 0x1D) {
        alignas(8) uint8 mult[0x20];
        ext_FxPrtMultCtor(mult, 1.0f, 1.0f, 1.0f,
                          0.20000000298023224f, 0.15000000596046448f,
                          0.0f, 0.10000000149011612f);
        CVector pedPos = positionOf(*this);
        RwV3d pos = {pedPos.x, pedPos.y, pedPos.z};
        pos.x += static_cast<float>(std::rand()) *
                     4.656612873077393e-10f * 0.6000000238418579f -
                 0.30000001192092896f;
        pos.y += static_cast<float>(std::rand()) *
                     4.656612873077393e-10f * 0.6000000238418579f -
                 0.30000001192092896f;
        pos.z += static_cast<float>(std::rand()) *
                     4.656612873077393e-10f -
                 0.800000011920929f;
        fieldAt<float>(mult, 0xC) *=
            static_cast<float>(fieldAt<int8>(m_pPlayerData, 0xA8)) /
            100.0f;
        RwV3d zero = {0.0f, 0.0f, 0.0f};
        ext_AddParticle(ext_g_fx + 0x70, &pos, &zero, 0.0f, mult, -1.0f,
                        1.2000000476837158f, 0.6000000238418579f, 0);
    }
    if (m_nPedFlags.bInVehicle && m_pMyVehicle)
        fieldAt<float>(this, 0x188) =
            fieldAt<float>(m_pMyVehicle, 0x188);
}
}
