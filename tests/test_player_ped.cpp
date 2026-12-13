// Host tests for CPlayerPed (reversed, NOT verified on device).
// Externals not yet reversed are stubbed weak here (strong only
// in this test would also be allowed; weak is the safe pattern
// so real definitions win at integration). No libc/std::/new/
// delete stubs. Event vtable symbols and the CPed typeinfo are
// plain data definitions, needed only because PlayerPed.cpp
// stores their addresses / emits CPlayerPed typeinfo (same
// pattern as tests/test_ped.cpp).
#include "../source/game/Peds/PlayerPed.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
    failures++; } } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 1e-4f)

template <typename T>
static T& field(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) +
                                 offset);
}

// ---- meaningful data stubs ----
extern "C" alignas(16) unsigned char testTheCamera[0x1000]
    __asm__("TheCamera");
alignas(16) unsigned char testTheCamera[0x1000] = {};
extern "C" alignas(16) unsigned char testPlayers[0x1D8 * 2]
    __asm__("_ZN6CWorld7PlayersE");
alignas(16) unsigned char testPlayers[0x1D8 * 2] = {};
extern "C" alignas(16) unsigned char testMsGroups[0x4A0 * 4]
    __asm__("_ZN10CPedGroups9ms_groupsE");
alignas(16) unsigned char testMsGroups[0x4A0 * 4] = {};
extern "C" float testSprintSet[64] __asm__("PLAYER_SPRINT_SET");
float testSprintSet[64] = {};
extern "C" float testSprintThreshold
    __asm__("PLAYER_SPRINT_THRESHOLD");
float testSprintThreshold = 2.0f;
extern "C" float testTimeStep __asm__("_ZN6CTimer12ms_fTimeStepE");
float testTimeStep = 1.0f;
extern "C" float testTimeScale __asm__("_ZN6CTimer13ms_fTimeScaleE");
float testTimeScale = 1.0f;
extern "C" unsigned int testTimeMs
    __asm__("_ZN6CTimer22m_snTimeInMillisecondsE");
unsigned int testTimeMs = 1000;
extern "C" float testTimeStepNonClipped
    __asm__("_ZN6CTimer22ms_fTimeStepNonClippedE");
float testTimeStepNonClipped = 1.0f;

// ---- meaningful function stubs ----
extern "C" float stub_Modifier(int arg)
    __asm__("_ZN6CStats23GetFatAndMuscleModifierE17eStatModAbilities");
extern "C" float stub_Modifier(int arg) { return 100.0f + arg; }

alignas(16) static unsigned char fakePad[0x200];
static bool padSprintJustDown = false;
static bool padSprint = false;
static short padWalkLR = 0;
static short padWalkUD = 0;
extern "C" void* stub_GetPad(int) __asm__("_ZN4CPad6GetPadEi");
extern "C" void* stub_GetPad(int) { return fakePad; }
extern "C" bool stub_SprintJustDown(void*)
    __asm__("_ZN4CPad14SprintJustDownEv");
extern "C" bool stub_SprintJustDown(void*) {
    return padSprintJustDown;
}
extern "C" bool stub_GetSprint(void*, int)
    __asm__("_ZN4CPad9GetSprintEi");
extern "C" bool stub_GetSprint(void*, int) { return padSprint; }
extern "C" short stub_WalkLR(void*)
    __asm__("_ZN4CPad19GetPedWalkLeftRightEv");
extern "C" short stub_WalkLR(void*) { return padWalkLR; }
extern "C" short stub_WalkUD(void*)
    __asm__("_ZN4CPad16GetPedWalkUpDownEv");
extern "C" short stub_WalkUD(void*) { return padWalkUD; }

static void* playerVehicle = nullptr;
extern "C" void* stub_FindPlayerVehicle(int, bool)
    __asm__("_Z17FindPlayerVehicleib");
extern "C" void* stub_FindPlayerVehicle(int, bool) {
    return playerVehicle;
}

alignas(16) static unsigned char fakeWeaponInfo[0x80];
extern "C" void* stub_GetWeaponInfo(int, signed char)
    __asm__("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
extern "C" void* stub_GetWeaponInfo(int, signed char) {
    return fakeWeaponInfo;
}

extern "C" bool stub_IsAlive(const CPed* ped)
    __asm__("_ZNK4CPed7IsAliveEv");
extern "C" bool stub_IsAlive(const CPed* ped) {
    return ped->m_nHealth > 0.0f;
}

static float lightingTotal = 1.0f;
extern "C" float stub_GetLightingTotal(const void*)
    __asm__("_ZNK9CPhysical16GetLightingTotalEv");
extern "C" float stub_GetLightingTotal(const void*) {
    return lightingTotal;
}

// Fake animation associations with a fake vtable (slot 1 =
// deleting destructor, called by deleteAssoc) and hierarchy.
static void fakeAssocDelete(void*) {}
static void* fakeAssocVtable[4] = {nullptr,
                                   (void*)&fakeAssocDelete,
                                   nullptr, nullptr};
alignas(16) static unsigned char fakeHierarchy[0x40];
alignas(16) static unsigned char fakeAssocs[16][0x60];
static int assocIndex = 0;
static void* makeAssoc() {
    unsigned char* assoc = fakeAssocs[assocIndex++ & 15];
    std::memset(assoc, 0, 0x60);
    field<void*>(assoc, 0) = fakeAssocVtable;
    field<void*>(assoc, 0x28) = fakeHierarchy;
    field<float>(fakeHierarchy, 0x18) = 1.0f;
    return assoc;
}
extern "C" void* stub_BlendAnimation(void*, int, int, float)
    __asm__("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
extern "C" void* stub_BlendAnimation(void*, int, int, float) {
    return makeAssoc();
}
extern "C" void* stub_AddAnimation(void*, int, int)
    __asm__("_ZN12CAnimManager12AddAnimationEP7RpClump12AssocGroupId11AnimationId");
extern "C" void* stub_AddAnimation(void*, int, int) {
    return makeAssoc();
}

// Save/Load capture.
static unsigned char saveCapture[0x400];
static int saveCaptureSize = 0;
static int saveReadPos = 0;
extern "C" void stub_SaveData(void* src, int size)
    __asm__("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
extern "C" void stub_SaveData(void* src, int size) {
    std::memcpy(saveCapture + saveCaptureSize, src, size);
    saveCaptureSize += size;
}
extern "C" void stub_LoadData(void* dst, int size)
    __asm__("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
extern "C" void stub_LoadData(void* dst, int size) {
    std::memcpy(dst, saveCapture + saveReadPos, size);
    saveReadPos += size;
}
extern "C" void stub_ClothesCtor(void* self)
    __asm__("_ZN15CPedClothesDescC1Ev");
extern "C" void stub_ClothesCtor(void* self) {
    std::memset(self, 0, 0x78);
}
extern "C" void stub_SaveConstruct(void* self, CPed*)
    __asm__("_ZN17CPedSaveStructure9ConstructEP4CPed");
extern "C" void stub_SaveConstruct(void* self, CPed*) {
    std::memset(self, 0x5A, 0x1A4);
}
extern "C" void stub_SaveExtract(void*, CPed*)
    __asm__("_ZN17CPedSaveStructure7ExtractEP4CPed");
extern "C" void stub_SaveExtract(void*, CPed*) {}

// ---- generic weak stubs ----
extern "C" __attribute__((weak)) alignas(16) unsigned char stubd_0[16384] __asm__("AudioEngine");
__attribute__((weak)) alignas(16) unsigned char stubd_0[16384] = {};
extern "C" __attribute__((weak)) alignas(16) unsigned char stubd_3[16384] __asm__("RsGlobal");
__attribute__((weak)) alignas(16) unsigned char stubd_3[16384] = {};
extern "C" __attribute__((weak)) alignas(16) unsigned char stubd_4[16384] __asm__("TempBufferRenderIndexList");
__attribute__((weak)) alignas(16) unsigned char stubd_4[16384] = {};
extern "C" __attribute__((weak)) alignas(16) unsigned char stubd_5[16384] __asm__("TempVertexBuffer");
__attribute__((weak)) alignas(16) unsigned char stubd_5[16384] = {};
extern "C" __attribute__((weak)) long long stubf_8() __asm__("_Z13FindPlayerPedi");
extern "C" __attribute__((weak)) long long stubf_8() { return 0; }
extern "C" __attribute__((weak)) long long stubf_9() __asm__("_Z14AsciiToGxtCharPKcPt");
extern "C" __attribute__((weak)) long long stubf_9() { return 0; }
extern "C" __attribute__((weak)) long long stubf_10() __asm__("_Z15FindPlayerCoorsi");
extern "C" __attribute__((weak)) long long stubf_10() { return 0; }
extern "C" __attribute__((weak)) long long stubf_11() __asm__("_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj");
extern "C" __attribute__((weak)) long long stubf_11() { return 0; }
extern "C" __attribute__((weak)) long long stubf_12() __asm__("_Z16RwRenderStateSet13RwRenderStatePv");
extern "C" __attribute__((weak)) long long stubf_12() { return 0; }
extern "C" __attribute__((weak)) long long stubf_14() __asm__("_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti");
extern "C" __attribute__((weak)) long long stubf_14() { return 0; }
extern "C" __attribute__((weak)) long long stubf_15() __asm__("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
extern "C" __attribute__((weak)) long long stubf_15() { return 0; }
extern "C" __attribute__((weak)) long long stubf_16() __asm__("_Z37RpAnimBlendClumpRemoveAllAssociationsP7RpClump");
extern "C" __attribute__((weak)) long long stubf_16() { return 0; }
extern "C" __attribute__((weak)) long long stubf_17() __asm__("_Z9RwIm3DEndv");
extern "C" __attribute__((weak)) long long stubf_17() { return 0; }
extern "C" __attribute__((weak)) long long stubf_18() __asm__("_ZN10CCollision10DistToLineEPK7CVectorS2_S2_");
extern "C" __attribute__((weak)) long long stubf_18() { return 0; }
extern "C" __attribute__((weak)) long long stubf_19() __asm__("_ZN10CGameLogic17IsCoopGameGoingOnEv");
extern "C" __attribute__((weak)) long long stubf_19() { return 0; }
extern "C" __attribute__((weak)) alignas(16) unsigned char stubd_20[16384] __asm__("_ZN10CGameLogic29bPlayersCannotTargetEachotherE");
__attribute__((weak)) alignas(16) unsigned char stubd_20[16384] = {};
extern "C" __attribute__((weak)) alignas(16) unsigned char stubd_21[16384] __asm__("_ZN10CGameLogic9GameStateE");
__attribute__((weak)) alignas(16) unsigned char stubd_21[16384] = {};
extern "C" __attribute__((weak)) alignas(16) unsigned char stubd_22[16384] __asm__("_ZN10CModelInfo16ms_modelInfoPtrsE");
__attribute__((weak)) alignas(16) unsigned char stubd_22[16384] = {};
extern "C" __attribute__((weak)) long long stubf_23() __asm__("_ZN10CPedGroups11RemoveGroupEi");
extern "C" __attribute__((weak)) long long stubf_23() { return 0; }
extern "C" __attribute__((weak)) long long stubf_24() __asm__("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
extern "C" __attribute__((weak)) long long stubf_24() { return 0; }
extern "C" __attribute__((weak)) long long stubf_25() __asm__("_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_");
extern "C" __attribute__((weak)) long long stubf_25() { return 0; }
extern "C" __attribute__((weak)) long long stubf_26() __asm__("_ZN10CPedGroups8AddGroupEv");
extern "C" __attribute__((weak)) long long stubf_26() { return 0; }
extern "C" __attribute__((weak)) long long stubf_28() __asm__("_ZN10CStreaming12RequestModelEii");
extern "C" __attribute__((weak)) long long stubf_28() { return 0; }
extern "C" __attribute__((weak)) long long stubf_29() __asm__("_ZN11CEventGroup3AddER6CEventb");
extern "C" __attribute__((weak)) long long stubf_29() { return 0; }
extern "C" __attribute__((weak)) long long stubf_30() __asm__("_ZN11CTagManager5IsTagEPK7CEntity");
extern "C" __attribute__((weak)) long long stubf_30() { return 0; }
extern "C" __attribute__((weak)) long long stubf_31() __asm__("_ZN11CTagManager8GetAlphaEP7CEntity");
extern "C" __attribute__((weak)) long long stubf_31() { return 0; }
extern "C" __attribute__((weak)) long long stubf_32() __asm__("_ZN11CWaterLevel13GetWaterLevelEfffPfbP7CVector");
extern "C" __attribute__((weak)) long long stubf_32() { return 0; }
extern "C" __attribute__((weak)) long long stubf_34() __asm__("_ZN11CWeaponInfo18GetTargetHeadRangeEv");
extern "C" __attribute__((weak)) long long stubf_34() { return 0; }
extern "C" __attribute__((weak)) alignas(16) unsigned char stubd_37[16384] __asm__("_ZN12CAnimManager14ms_aAnimBlocksE");
__attribute__((weak)) alignas(16) unsigned char stubd_37[16384] = {};
extern "C" __attribute__((weak)) long long stubf_38() __asm__("_ZN12CAnimManager15AddAnimBlockRefEi");
extern "C" __attribute__((weak)) long long stubf_38() { return 0; }
extern "C" __attribute__((weak)) long long stubf_39() __asm__("_ZN12CAnimManager16GetAnimBlockNameE12AssocGroupId");
extern "C" __attribute__((weak)) long long stubf_39() { return 0; }
extern "C" __attribute__((weak)) long long stubf_40() __asm__("_ZN12CAnimManager17GetAnimationBlockEPKc");
extern "C" __attribute__((weak)) long long stubf_40() { return 0; }
extern "C" __attribute__((weak)) long long stubf_41() __asm__("_ZN12CAnimManager18GetAnimAssociationE12AssocGroupId11AnimationId");
extern "C" __attribute__((weak)) long long stubf_41() { return 0; }
extern "C" __attribute__((weak)) long long stubf_42() __asm__("_ZN12CAnimManager18RemoveAnimBlockRefEi");
extern "C" __attribute__((weak)) long long stubf_42() { return 0; }
extern "C" __attribute__((weak)) alignas(16) unsigned char stubd_43[16384] __asm__("_ZN12CAnimManager19ms_aAnimAssocGroupsE");
__attribute__((weak)) alignas(16) unsigned char stubd_43[16384] = {};
extern "C" __attribute__((weak)) long long stubf_44() __asm__("_ZN12CAnimManager22GetAnimationBlockIndexEPKc");
extern "C" __attribute__((weak)) long long stubf_44() { return 0; }
extern "C" __attribute__((weak)) long long stubf_45() __asm__("_ZN12CAudioEngine24ReportFrontendAudioEventEiff");
extern "C" __attribute__((weak)) long long stubf_45() { return 0; }
extern "C" __attribute__((weak)) long long stubf_46() __asm__("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
extern "C" __attribute__((weak)) long long stubf_46() { return 0; }
extern "C" __attribute__((weak)) long long stubf_47() __asm__("_ZN12CTaskManager7SetTaskEP5CTaskib");
extern "C" __attribute__((weak)) long long stubf_47() { return 0; }
extern "C" __attribute__((weak)) long long stubf_48() __asm__("_ZN13CAcquaintance17SetAsAcquaintanceEij");
extern "C" __attribute__((weak)) long long stubf_48() { return 0; }
extern "C" __attribute__((weak)) long long stubf_49() __asm__("_ZN13CAcquaintance19ClearAsAcquaintanceEij");
extern "C" __attribute__((weak)) long long stubf_49() { return 0; }
extern "C" __attribute__((weak)) long long stubf_50() __asm__("_ZN14CPlayerPedData12AllocateDataEv");
extern "C" __attribute__((weak)) long long stubf_50() { return 0; }
extern "C" __attribute__((weak)) long long stubf_51() __asm__("_ZN14CPlayerPedData15SetInitialStateEv");
extern "C" __attribute__((weak)) long long stubf_51() { return 0; }
extern "C" __attribute__((weak)) long long stubf_52() __asm__("_ZN14CWeaponEffects10MarkTargetEi7CVectorhhhhfh");
extern "C" __attribute__((weak)) long long stubf_52() { return 0; }
extern "C" __attribute__((weak)) long long stubf_53() __asm__("_ZN14CWeaponEffects14ClearCrossHairEi");
extern "C" __attribute__((weak)) long long stubf_53() { return 0; }
extern "C" __attribute__((weak)) long long stubf_54() __asm__("_ZN14MobileSettings12IsLockOnModeEv");
extern "C" __attribute__((weak)) long long stubf_54() { return 0; }
extern "C" __attribute__((weak)) long long stubf_55() __asm__("_ZN14MobileSettings13IsFreeAimModeEv");
extern "C" __attribute__((weak)) long long stubf_55() { return 0; }
extern "C" __attribute__((weak)) long long stubf_56() __asm__("_ZN15CPedClothesDesc21GetIsWearingBalaclavaEv");
extern "C" __attribute__((weak)) long long stubf_56() { return 0; }
extern "C" __attribute__((weak)) long long stubf_58() __asm__("_ZN15CTouchInterface10IsReleasedENS_9WidgetIDsEP9CVector2Di");
extern "C" __attribute__((weak)) long long stubf_58() { return 0; }
extern "C" __attribute__((weak)) long long stubf_59() __asm__("_ZN16CEventGroupEventC1EP4CPedP6CEvent");
extern "C" __attribute__((weak)) long long stubf_59() { return 0; }
extern "C" __attribute__((weak)) long long stubf_60() __asm__("_ZN16CEventGroupEventD1Ev");
extern "C" __attribute__((weak)) long long stubf_60() { return 0; }
extern "C" __attribute__((weak)) long long stubf_61() __asm__("_ZN16CEventGunAimedAtC1EP4CPed");
extern "C" __attribute__((weak)) long long stubf_61() { return 0; }
extern "C" __attribute__((weak)) long long stubf_62() __asm__("_ZN16CEventGunAimedAtD1Ev");
extern "C" __attribute__((weak)) long long stubf_62() { return 0; }
extern "C" __attribute__((weak)) long long stubf_63() __asm__("_ZN16CPedIntelligence17FlushIntelligenceEv");
extern "C" __attribute__((weak)) long long stubf_63() { return 0; }
extern "C" __attribute__((weak)) alignas(16) unsigned char stubd_64[16384] __asm__("_ZN16CTaskSimpleFight12m_aComboDataE");
__attribute__((weak)) alignas(16) unsigned char stubd_64[16384] = {};
extern "C" __attribute__((weak)) long long stubf_65() __asm__("_ZN17CEntryExitManager25WeAreInInteriorTransitionEv");
extern "C" __attribute__((weak)) long long stubf_65() { return 0; }
extern "C" __attribute__((weak)) long long stubf_68() __asm__("_ZN18CTaskComplexFacialC1Ev");
extern "C" __attribute__((weak)) long long stubf_68() { return 0; }
extern "C" __attribute__((weak)) long long stubf_69() __asm__("_ZN18CVisibilityPlugins17GetClumpModelInfoEP7RpClump");
extern "C" __attribute__((weak)) long long stubf_69() { return 0; }
extern "C" __attribute__((weak)) long long stubf_70() __asm__("_ZN19CEventScriptCommandC1EiP5CTaskb");
extern "C" __attribute__((weak)) long long stubf_70() { return 0; }
extern "C" __attribute__((weak)) long long stubf_71() __asm__("_ZN19CEventScriptCommandD1Ev");
extern "C" __attribute__((weak)) long long stubf_71() { return 0; }
extern "C" __attribute__((weak)) long long stubf_74() __asm__("_ZN19CPedGroupMembership11AddFollowerEP4CPed");
extern "C" __attribute__((weak)) long long stubf_74() { return 0; }
extern "C" __attribute__((weak)) long long stubf_75() __asm__("_ZN19CPedGroupMembership12RemoveMemberEP4CPed");
extern "C" __attribute__((weak)) long long stubf_75() { return 0; }
extern "C" __attribute__((weak)) long long stubf_76() __asm__("_ZN19CPedGroupMembership18RemoveAllFollowersEb");
extern "C" __attribute__((weak)) long long stubf_76() { return 0; }
extern "C" __attribute__((weak)) alignas(16) unsigned char stubd_77[16384] __asm__("_ZN19CPedGroupMembership28ms_fPlayerGroupMaxSeparationE");
__attribute__((weak)) alignas(16) unsigned char stubd_77[16384] = {};
extern "C" __attribute__((weak)) long long stubf_78() __asm__("_ZN19CPedGroupMembership9SetLeaderEP4CPed");
extern "C" __attribute__((weak)) long long stubf_78() { return 0; }
extern "C" __attribute__((weak)) long long stubf_79() __asm__("_ZN21CAnimBlendAssociation14SetCurrentTimeEf");
extern "C" __attribute__((weak)) long long stubf_79() { return 0; }
extern "C" __attribute__((weak)) long long stubf_80() __asm__("_ZN21CAnimBlendAssociation17SetDeleteCallbackEPFvPS_PvES1_");
extern "C" __attribute__((weak)) long long stubf_80() { return 0; }
extern "C" __attribute__((weak)) long long stubf_81() __asm__("_ZN21CPedGroupIntelligence27SetDefaultTaskAllocatorTypeEi");
extern "C" __attribute__((weak)) long long stubf_81() { return 0; }
extern "C" __attribute__((weak)) long long stubf_82() __asm__("_ZN21CPedGroupIntelligence31ReportAllBarScriptTasksFinishedEv");
extern "C" __attribute__((weak)) long long stubf_82() { return 0; }
extern "C" __attribute__((weak)) long long stubf_83() __asm__("_ZN21CPedGroupIntelligence8AddEventER6CEvent");
extern "C" __attribute__((weak)) long long stubf_83() { return 0; }
extern "C" __attribute__((weak)) long long stubf_84() __asm__("_ZN21CTaskComplexBeInGroupC1Eib");
extern "C" __attribute__((weak)) long long stubf_84() { return 0; }
extern "C" __attribute__((weak)) long long stubf_85() __asm__("_ZN22CEventEditableResponse23ComputeResponseTaskTypeEP9CPedGroup");
extern "C" __attribute__((weak)) long long stubf_85() { return 0; }
extern "C" __attribute__((weak)) long long stubf_86() __asm__("_ZN23CAEPedSpeechAudioEntity10InitialiseEP7CEntity");
extern "C" __attribute__((weak)) long long stubf_86() { return 0; }
extern "C" __attribute__((weak)) long long stubf_87() __asm__("_ZN23CAEPedSpeechAudioEntity9SetCJMoodEsjsss");
extern "C" __attribute__((weak)) long long stubf_87() { return 0; }
extern "C" __attribute__((weak)) long long stubf_88() __asm__("_ZN23CAEPedWeaponAudioEntity13AddAudioEventEi");
extern "C" __attribute__((weak)) long long stubf_88() { return 0; }
extern "C" __attribute__((weak)) long long stubf_89() __asm__("_ZN23CTaskSimplePlayerOnFootC1Ev");
extern "C" __attribute__((weak)) long long stubf_89() { return 0; }
extern "C" __attribute__((weak)) long long stubf_90() __asm__("_ZN26CEventPlayerCommandToGroupC2EiP4CPed");
extern "C" __attribute__((weak)) long long stubf_90() { return 0; }
extern "C" __attribute__((weak)) long long stubf_91() __asm__("_ZN26CEventPlayerCommandToGroupD1Ev");
extern "C" __attribute__((weak)) long long stubf_91() { return 0; }
extern "C" __attribute__((weak)) alignas(16) unsigned char stubd_92[16384] __asm__("_ZN27CTaskComplexSmartFleeEntity24ms_iEntityPosCheckPeriodE");
__attribute__((weak)) alignas(16) unsigned char stubd_92[16384] = {};
extern "C" __attribute__((weak)) alignas(16) unsigned char stubd_93[16384] __asm__("_ZN27CTaskComplexSmartFleeEntity28ms_fEntityPosChangeThresholdE");
__attribute__((weak)) alignas(16) unsigned char stubd_93[16384] = {};
extern "C" __attribute__((weak)) long long stubf_94() __asm__("_ZN27CTaskComplexSmartFleeEntityC1EP7CEntitybfiif");
extern "C" __attribute__((weak)) long long stubf_94() { return 0; }
extern "C" __attribute__((weak)) long long stubf_95() __asm__("_ZN4CCam22Using3rdPersonMouseCamEv");
extern "C" __attribute__((weak)) long long stubf_95() { return 0; }
extern "C" __attribute__((weak)) long long stubf_96() __asm__("_ZN4CHID12GetInputTypeEv");
extern "C" __attribute__((weak)) long long stubf_96() { return 0; }
extern "C" __attribute__((weak)) alignas(16) unsigned char stubd_97[16384] __asm__("_ZN4CHID20currentInstanceIndexE");
__attribute__((weak)) alignas(16) unsigned char stubd_97[16384] = {};
extern "C" __attribute__((weak)) long long stubf_99() __asm__("_ZN4CPad14WeaponJustDownEP4CPedbb");
extern "C" __attribute__((weak)) long long stubf_99() { return 0; }
extern "C" __attribute__((weak)) long long stubf_101() __asm__("_ZN4CPad18AimWeaponLeftRightEP4CPedPb");
extern "C" __attribute__((weak)) long long stubf_101() { return 0; }
extern "C" __attribute__((weak)) long long stubf_102() __asm__("_ZN4CPad19GetGroupControlBackEbb");
extern "C" __attribute__((weak)) long long stubf_102() { return 0; }
extern "C" __attribute__((weak)) long long stubf_104() __asm__("_ZN4CPad22GetGroupControlForwardEbb");
extern "C" __attribute__((weak)) long long stubf_104() { return 0; }
extern "C" __attribute__((weak)) long long stubf_105() __asm__("_ZN4CPad23CycleWeaponLeftJustDownEv");
extern "C" __attribute__((weak)) long long stubf_105() { return 0; }
extern "C" __attribute__((weak)) long long stubf_106() __asm__("_ZN4CPad24CycleWeaponRightJustDownEv");
extern "C" __attribute__((weak)) long long stubf_106() { return 0; }
extern "C" __attribute__((weak)) long long stubf_107() __asm__("_ZN4CPad24GroupControlBackJustDownEb");
extern "C" __attribute__((weak)) long long stubf_107() { return 0; }
extern "C" __attribute__((weak)) long long stubf_108() __asm__("_ZN4CPad25WeaponUsesTargetingButtonEv");
extern "C" __attribute__((weak)) long long stubf_108() { return 0; }
extern "C" __attribute__((weak)) long long stubf_109() __asm__("_ZN4CPad26GetForceCameraBehindPlayerEv");
extern "C" __attribute__((weak)) long long stubf_109() { return 0; }
extern "C" __attribute__((weak)) long long stubf_110() __asm__("_ZN4CPad27GroupControlForwardJustDownEb");
extern "C" __attribute__((weak)) long long stubf_110() { return 0; }
extern "C" __attribute__((weak)) long long stubf_112() __asm__("_ZN4CPad8GetBlockEv");
extern "C" __attribute__((weak)) long long stubf_112() { return 0; }
extern "C" __attribute__((weak)) long long stubf_114() __asm__("_ZN4CPad9GetTargetEb");
extern "C" __attribute__((weak)) long long stubf_114() { return 0; }
extern "C" __attribute__((weak)) long long stubf_115() __asm__("_ZN4CPad9GetWeaponEP4CPedb");
extern "C" __attribute__((weak)) long long stubf_115() { return 0; }
extern "C" __attribute__((weak)) long long stubf_116() __asm__("_ZN4CPed11SetLookFlagEfbb");
extern "C" __attribute__((weak)) long long stubf_116() { return 0; }
extern "C" __attribute__((weak)) long long stubf_117() __asm__("_ZN4CPed11SetPedStateE9ePedState");
extern "C" __attribute__((weak)) long long stubf_117() { return 0; }
extern "C" __attribute__((weak)) long long stubf_118() __asm__("_ZN4CPed12ClearAimFlagEv");
extern "C" __attribute__((weak)) long long stubf_118() { return 0; }
extern "C" __attribute__((weak)) long long stubf_119() __asm__("_ZN4CPed12SetLookTimerEj");
extern "C" __attribute__((weak)) long long stubf_119() { return 0; }
extern "C" __attribute__((weak)) long long stubf_120() __asm__("_ZN4CPed12SetMoveStateE10eMoveState");
extern "C" __attribute__((weak)) long long stubf_120() { return 0; }
extern "C" __attribute__((weak)) long long stubf_121() __asm__("_ZN4CPed13ClearLookFlagEv");
extern "C" __attribute__((weak)) long long stubf_121() { return 0; }
extern "C" __attribute__((weak)) long long stubf_122() __asm__("_ZN4CPed13SetModelIndexEj");
extern "C" __attribute__((weak)) long long stubf_122() { return 0; }
extern "C" __attribute__((weak)) long long stubf_123() __asm__("_ZN4CPed13SetupLightingEv");
extern "C" __attribute__((weak)) long long stubf_123() { return 0; }
extern "C" __attribute__((weak)) long long stubf_124() __asm__("_ZN4CPed14DeleteRwObjectEv");
extern "C" __attribute__((weak)) long long stubf_124() { return 0; }
extern "C" __attribute__((weak)) long long stubf_125() __asm__("_ZN4CPed14GetWeaponSkillE11eWeaponType");
extern "C" __attribute__((weak)) long long stubf_125() { return 0; }
extern "C" __attribute__((weak)) long long stubf_126() __asm__("_ZN4CPed14GetWeaponSkillEv");
extern "C" __attribute__((weak)) long long stubf_126() { return 0; }
extern "C" __attribute__((weak)) long long stubf_127() __asm__("_ZN4CPed14IsPedInControlEv");
extern "C" __attribute__((weak)) long long stubf_127() { return 0; }
extern "C" __attribute__((weak)) long long stubf_128() __asm__("_ZN4CPed14IsPedShootableEv");
extern "C" __attribute__((weak)) long long stubf_128() { return 0; }
extern "C" __attribute__((weak)) long long stubf_129() __asm__("_ZN4CPed14ProcessControlEv");
extern "C" __attribute__((weak)) long long stubf_129() { return 0; }
extern "C" __attribute__((weak)) long long stubf_130() __asm__("_ZN4CPed14RemoveLightingEb");
extern "C" __attribute__((weak)) long long stubf_130() { return 0; }
extern "C" __attribute__((weak)) long long stubf_131() __asm__("_ZN4CPed15GetBonePositionER5RwV3djb");
extern "C" __attribute__((weak)) long long stubf_131() { return 0; }
extern "C" __attribute__((weak)) long long stubf_132() __asm__("_ZN4CPed16SetCurrentWeaponE11eWeaponType");
extern "C" __attribute__((weak)) long long stubf_132() { return 0; }
extern "C" __attribute__((weak)) long long stubf_133() __asm__("_ZN4CPed17GetPedStateStringEv");
extern "C" __attribute__((weak)) long long stubf_133() { return 0; }
extern "C" __attribute__((weak)) long long stubf_134() __asm__("_ZN4CPed17RemoveWeaponAnimsEif");
extern "C" __attribute__((weak)) long long stubf_134() { return 0; }
extern "C" __attribute__((weak)) long long stubf_135() __asm__("_ZN4CPed18RestoreHeadingRateEv");
extern "C" __attribute__((weak)) long long stubf_135() { return 0; }
extern "C" __attribute__((weak)) long long stubf_136() __asm__("_ZN4CPed19UseFreeAimMagnetizeEv");
extern "C" __attribute__((weak)) long long stubf_136() { return 0; }
extern "C" __attribute__((weak)) long long stubf_137() __asm__("_ZN4CPed20RestoreHeadingRateCBEP21CAnimBlendAssociationPv");
extern "C" __attribute__((weak)) long long stubf_137() { return 0; }
extern "C" __attribute__((weak)) long long stubf_138() __asm__("_ZN4CPed21SetWeaponLockOnTargetEP7CEntity");
extern "C" __attribute__((weak)) long long stubf_138() { return 0; }
extern "C" __attribute__((weak)) long long stubf_139() __asm__("_ZN4CPed22ProcessEntityCollisionEP7CEntityP9CColPoint");
extern "C" __attribute__((weak)) long long stubf_139() { return 0; }
extern "C" __attribute__((weak)) long long stubf_140() __asm__("_ZN4CPed23CanStrafeOrMouseControlEv");
extern "C" __attribute__((weak)) long long stubf_140() { return 0; }
extern "C" __attribute__((weak)) long long stubf_141() __asm__("_ZN4CPed23GetHeadAndFootPositionsER7CVectorS1_b");
extern "C" __attribute__((weak)) long long stubf_141() { return 0; }
extern "C" __attribute__((weak)) long long stubf_142() __asm__("_ZN4CPed25GiveWeaponWhenJoiningGangEv");
extern "C" __attribute__((weak)) long long stubf_142() { return 0; }
extern "C" __attribute__((weak)) long long stubf_143() __asm__("_ZN4CPed26GetTransformedBonePositionER5RwV3djb");
extern "C" __attribute__((weak)) long long stubf_143() { return 0; }
extern "C" __attribute__((weak)) long long stubf_144() __asm__("_ZN4CPed30FlagToDestroyWhenNextProcessedEv");
extern "C" __attribute__((weak)) long long stubf_144() { return 0; }
extern "C" __attribute__((weak)) long long stubf_145() __asm__("_ZN4CPed30SpecialEntityPreCollisionStuffEP9CPhysicalbRbS2_S2_S2_");
extern "C" __attribute__((weak)) long long stubf_145() { return 0; }
extern "C" __attribute__((weak)) long long stubf_146() __asm__("_ZN4CPed31SpecialEntityCalcCollisionStepsERbS0_");
extern "C" __attribute__((weak)) long long stubf_146() { return 0; }
extern "C" __attribute__((weak)) long long stubf_147() __asm__("_ZN4CPed3SayEtjfhhh");
extern "C" __attribute__((weak)) long long stubf_147() { return 0; }
extern "C" __attribute__((weak)) long long stubf_148() __asm__("_ZN4CPed6RenderEv");
extern "C" __attribute__((weak)) long long stubf_148() { return 0; }
extern "C" __attribute__((weak)) long long stubf_149() __asm__("_ZN4CPed8TeleportE7CVectorh");
extern "C" __attribute__((weak)) long long stubf_149() { return 0; }
extern "C" __attribute__((weak)) long long stubf_150() __asm__("_ZN4CPed9PreRenderEv");
extern "C" __attribute__((weak)) long long stubf_150() { return 0; }
extern "C" __attribute__((weak)) long long stubf_151() __asm__("_ZN4CPedC2Ej");
extern "C" __attribute__((weak)) long long stubf_151() { return 0; }
extern "C" __attribute__((weak)) long long stubf_152() __asm__("_ZN4CPedD2Ev");
extern "C" __attribute__((weak)) long long stubf_152() { return 0; }
extern "C" __attribute__((weak)) long long stubf_153() __asm__("_ZN4CPeddlEPv");
extern "C" __attribute__((weak)) long long stubf_153() { return 0; }
extern "C" __attribute__((weak)) long long stubf_154() __asm__("_ZN4CPednwEmi");
extern "C" __attribute__((weak)) long long stubf_154() { return 0; }
extern "C" __attribute__((weak)) long long stubf_155() __asm__("_ZN5CFire10ExtinguishEv");
extern "C" __attribute__((weak)) long long stubf_155() { return 0; }
extern "C" __attribute__((weak)) long long stubf_156() __asm__("_ZN5CFont11PrintStringEffPt");
extern "C" __attribute__((weak)) long long stubf_156() { return 0; }
extern "C" __attribute__((weak)) long long stubf_157() __asm__("_ZN5CFont12SetDropColorE5CRGBA");
extern "C" __attribute__((weak)) long long stubf_157() { return 0; }
extern "C" __attribute__((weak)) long long stubf_158() __asm__("_ZN5CFont12SetFontStyleEh");
extern "C" __attribute__((weak)) long long stubf_158() { return 0; }
extern "C" __attribute__((weak)) long long stubf_159() __asm__("_ZN5CFont13SetBackgroundEhh");
extern "C" __attribute__((weak)) long long stubf_159() { return 0; }
extern "C" __attribute__((weak)) long long stubf_160() __asm__("_ZN5CFont13SetCentreSizeEf");
extern "C" __attribute__((weak)) long long stubf_160() { return 0; }
extern "C" __attribute__((weak)) long long stubf_161() __asm__("_ZN5CFont14SetOrientationEh");
extern "C" __attribute__((weak)) long long stubf_161() { return 0; }
extern "C" __attribute__((weak)) long long stubf_162() __asm__("_ZN5CFont15SetProportionalEh");
extern "C" __attribute__((weak)) long long stubf_162() { return 0; }
extern "C" __attribute__((weak)) long long stubf_163() __asm__("_ZN5CFont7SetEdgeEa");
extern "C" __attribute__((weak)) long long stubf_163() { return 0; }
extern "C" __attribute__((weak)) long long stubf_164() __asm__("_ZN5CFont8SetColorE5CRGBA");
extern "C" __attribute__((weak)) long long stubf_164() { return 0; }
extern "C" __attribute__((weak)) long long stubf_165() __asm__("_ZN5CFont8SetScaleEf");
extern "C" __attribute__((weak)) long long stubf_165() { return 0; }
extern "C" __attribute__((weak)) alignas(16) unsigned char stubd_166[16384] __asm__("_ZN5CGame8currAreaE");
__attribute__((weak)) alignas(16) unsigned char stubd_166[16384] = {};
extern "C" __attribute__((weak)) long long stubf_167() __asm__("_ZN5CRGBAC1Ehhhh");
extern "C" __attribute__((weak)) long long stubf_167() { return 0; }
extern "C" __attribute__((weak)) long long stubf_168() __asm__("_ZN5CTasknwEm");
extern "C" __attribute__((weak)) long long stubf_168() { return 0; }
extern "C" __attribute__((weak)) alignas(16) unsigned char stubd_169[16384] __asm__("_ZN6CCheat15m_aCheatsActiveE");
__attribute__((weak)) alignas(16) unsigned char stubd_169[16384] = {};
extern "C" __attribute__((weak)) long long stubf_170() __asm__("_ZN6CEventC2Ev");
extern "C" __attribute__((weak)) long long stubf_170() { return 0; }
extern "C" __attribute__((weak)) long long stubf_171() __asm__("_ZN6CEventD1Ev");
extern "C" __attribute__((weak)) long long stubf_171() { return 0; }
extern "C" __attribute__((weak)) long long stubf_172() __asm__("_ZN6CEventnwEm");
extern "C" __attribute__((weak)) long long stubf_172() { return 0; }
extern "C" __attribute__((weak)) long long stubf_173() __asm__("_ZN6CMBlur12SetDrunkBlurEf");
extern "C" __attribute__((weak)) long long stubf_173() { return 0; }
extern "C" __attribute__((weak)) long long stubf_174() __asm__("_ZN6CMBlur14ClearDrunkBlurEv");
extern "C" __attribute__((weak)) long long stubf_174() { return 0; }
extern "C" __attribute__((weak)) alignas(16) unsigned char stubd_175[16384] __asm__("_ZN6CPools11ms_pPedPoolE");
__attribute__((weak)) alignas(16) unsigned char stubd_175[16384] = {};
extern "C" __attribute__((weak)) alignas(16) unsigned char stubd_176[16384] __asm__("_ZN6CPools14ms_pObjectPoolE");
__attribute__((weak)) alignas(16) unsigned char stubd_176[16384] = {};
extern "C" __attribute__((weak)) alignas(16) unsigned char stubd_177[16384] __asm__("_ZN6CPools15ms_pVehiclePoolE");
__attribute__((weak)) alignas(16) unsigned char stubd_177[16384] = {};
extern "C" __attribute__((weak)) long long stubf_178() __asm__("_ZN6CRadar13SetEntityBlipE9eBlipTypeij12eBlipDisplayPc");
extern "C" __attribute__((weak)) long long stubf_178() { return 0; }
extern "C" __attribute__((weak)) long long stubf_179() __asm__("_ZN6CRadar15ChangeBlipScaleEii");
extern "C" __attribute__((weak)) long long stubf_179() { return 0; }
extern "C" __attribute__((weak)) long long stubf_180() __asm__("_ZN6CRadar15SetBlipFriendlyEih");
extern "C" __attribute__((weak)) long long stubf_180() { return 0; }
extern "C" __attribute__((weak)) long long stubf_181() __asm__("_ZN6CRadar16ChangeBlipColourEij");
extern "C" __attribute__((weak)) long long stubf_181() { return 0; }
extern "C" __attribute__((weak)) alignas(16) unsigned char stubd_182[16384] __asm__("_ZN6CRopes19PlayerControlsCraneE");
__attribute__((weak)) alignas(16) unsigned char stubd_182[16384] = {};
extern "C" __attribute__((weak)) long long stubf_183() __asm__("_ZN6CStats12GetStatValueEt");
extern "C" __attribute__((weak)) long long stubf_183() { return 0; }
extern "C" __attribute__((weak)) long long stubf_184() __asm__("_ZN6CStats13IncrementStatEtf");
extern "C" __attribute__((weak)) long long stubf_184() { return 0; }
extern "C" __attribute__((weak)) long long stubf_185() __asm__("_ZN6CStats22UpdateStatsWhenRunningEv");
extern "C" __attribute__((weak)) long long stubf_185() { return 0; }
extern "C" __attribute__((weak)) long long stubf_187() __asm__("_ZN6CStats24UpdateStatsWhenSprintingEv");
extern "C" __attribute__((weak)) long long stubf_187() { return 0; }
extern "C" __attribute__((weak)) long long stubf_188() __asm__("_ZN6CStats27FindMaxNumberOfGroupMembersEv");
extern "C" __attribute__((weak)) long long stubf_188() { return 0; }
extern "C" __attribute__((weak)) long long stubf_189() __asm__("_ZN6CStats30DisplayScriptStatUpdateMessageEhjf");
extern "C" __attribute__((weak)) long long stubf_189() { return 0; }
extern "C" __attribute__((weak)) alignas(16) unsigned char stubd_192[16384] __asm__("_ZN6CTimer14m_FrameCounterE");
__attribute__((weak)) alignas(16) unsigned char stubd_192[16384] = {};
extern "C" __attribute__((weak)) alignas(16) unsigned char stubd_195[16384] __asm__("_ZN6CWorld13PlayerInFocusE");
__attribute__((weak)) alignas(16) unsigned char stubd_195[16384] = {};
extern "C" __attribute__((weak)) alignas(16) unsigned char stubd_196[16384] __asm__("_ZN6CWorld13pIgnoreEntityE");
__attribute__((weak)) alignas(16) unsigned char stubd_196[16384] = {};
extern "C" __attribute__((weak)) alignas(16) unsigned char stubd_197[16384] __asm__("_ZN6CWorld14bIncludeBikersE");
__attribute__((weak)) alignas(16) unsigned char stubd_197[16384] = {};
extern "C" __attribute__((weak)) long long stubf_198() __asm__("_ZN6CWorld18FindObjectsInRangeERK7CVectorfbPssPP7CEntitybbbbb");
extern "C" __attribute__((weak)) long long stubf_198() { return 0; }
extern "C" __attribute__((weak)) long long stubf_199() __asm__("_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7CEntitybbbbbbbb");
extern "C" __attribute__((weak)) long long stubf_199() { return 0; }
extern "C" __attribute__((weak)) long long stubf_200() __asm__("_ZN6CWorld20ResetLineTestOptionsEv");
extern "C" __attribute__((weak)) long long stubf_200() { return 0; }
extern "C" __attribute__((weak)) long long stubf_201() __asm__("_ZN6CWorld22TestSphereAgainstWorldE7CVectorfP7CEntitybbbbbb");
extern "C" __attribute__((weak)) long long stubf_201() { return 0; }
extern "C" __attribute__((weak)) long long stubf_202() __asm__("_ZN6CWorld28FindPlayerSlotWithPedPointerEPv");
extern "C" __attribute__((weak)) long long stubf_202() { return 0; }
extern "C" __attribute__((weak)) long long stubf_203() __asm__("_ZN6CWorld3AddEP7CEntity");
extern "C" __attribute__((weak)) long long stubf_203() { return 0; }
extern "C" __attribute__((weak)) long long stubf_204() __asm__("_ZN6CWorld6RemoveEP7CEntity");
extern "C" __attribute__((weak)) long long stubf_204() { return 0; }
extern "C" __attribute__((weak)) long long stubf_206() __asm__("_ZN7CCamera21ClearPlayerWeaponModeEv");
extern "C" __attribute__((weak)) long long stubf_206() { return 0; }
extern "C" __attribute__((weak)) long long stubf_207() __asm__("_ZN7CCamera22SetNewPlayerWeaponModeEsss");
extern "C" __attribute__((weak)) long long stubf_207() { return 0; }
extern "C" __attribute__((weak)) long long stubf_208() __asm__("_ZN7CCamera24Using1stPersonWeaponModeEv");
extern "C" __attribute__((weak)) long long stubf_208() { return 0; }
extern "C" __attribute__((weak)) long long stubf_209() __asm__("_ZN7CCamera28Find3rdPersonCamTargetVectorEf7CVectorRS0_S1_");
extern "C" __attribute__((weak)) long long stubf_209() { return 0; }
extern "C" __attribute__((weak)) long long stubf_210() __asm__("_ZN7CDarkel13FrenzyOnGoingEv");
extern "C" __attribute__((weak)) long long stubf_210() { return 0; }
extern "C" __attribute__((weak)) long long stubf_211() __asm__("_ZN7CEntity11GetColModelEv");
extern "C" __attribute__((weak)) long long stubf_211() { return 0; }
extern "C" __attribute__((weak)) long long stubf_212() __asm__("_ZN7CEntity11SetIsStaticEb");
extern "C" __attribute__((weak)) long long stubf_212() { return 0; }
extern "C" __attribute__((weak)) long long stubf_213() __asm__("_ZN7CEntity13GetIsOnScreenEv");
extern "C" __attribute__((weak)) long long stubf_213() { return 0; }
extern "C" __attribute__((weak)) long long stubf_214() __asm__("_ZN7CEntity13UpdateRpHAnimEv");
extern "C" __attribute__((weak)) long long stubf_214() { return 0; }
extern "C" __attribute__((weak)) long long stubf_215() __asm__("_ZN7CEntity14CreateRwObjectEv");
extern "C" __attribute__((weak)) long long stubf_215() { return 0; }
extern "C" __attribute__((weak)) long long stubf_216() __asm__("_ZN7CEntity15PruneReferencesEv");
extern "C" __attribute__((weak)) long long stubf_216() { return 0; }
extern "C" __attribute__((weak)) long long stubf_217() __asm__("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) long long stubf_217() { return 0; }
extern "C" __attribute__((weak)) long long stubf_218() __asm__("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) long long stubf_218() { return 0; }
extern "C" __attribute__((weak)) long long stubf_219() __asm__("_ZN7CEntity21SetModelIndexNoCreateEj");
extern "C" __attribute__((weak)) long long stubf_219() { return 0; }
extern "C" __attribute__((weak)) long long stubf_220() __asm__("_ZN7CEntity3AddERK5CRect");
extern "C" __attribute__((weak)) long long stubf_220() { return 0; }
extern "C" __attribute__((weak)) long long stubf_221() __asm__("_ZN7CMatrix9SetRotateEfff");
extern "C" __attribute__((weak)) long long stubf_221() { return 0; }
extern "C" __attribute__((weak)) long long stubf_222() __asm__("_ZN7CObject14CanBeTargettedEv");
extern "C" __attribute__((weak)) long long stubf_222() { return 0; }
extern "C" __attribute__((weak)) long long stubf_223() __asm__("_ZN7CSprite15CalcScreenCoorsERK5RwV3dPS0_PfS4_bb");
extern "C" __attribute__((weak)) long long stubf_223() { return 0; }
extern "C" __attribute__((weak)) long long stubf_224() __asm__("_ZN7CVector9NormaliseEv");
extern "C" __attribute__((weak)) long long stubf_224() { return 0; }
extern "C" __attribute__((weak)) long long stubf_225() __asm__("_ZN7CWanted14SetWantedLevelEi");
extern "C" __attribute__((weak)) long long stubf_225() { return 0; }
extern "C" __attribute__((weak)) long long stubf_226() __asm__("_ZN7CWanted16CheatWantedLevelEi");
extern "C" __attribute__((weak)) long long stubf_226() { return 0; }
extern "C" __attribute__((weak)) long long stubf_227() __asm__("_ZN7CWanted20SetWantedLevelNoDropEi");
extern "C" __attribute__((weak)) long long stubf_227() { return 0; }
extern "C" __attribute__((weak)) long long stubf_228() __asm__("_ZN7CWanted6UpdateEv");
extern "C" __attribute__((weak)) long long stubf_228() { return 0; }
extern "C" __attribute__((weak)) long long stubf_229() __asm__("_ZN7CWeapon12StaticUpdateEv");
extern "C" __attribute__((weak)) long long stubf_229() { return 0; }
extern "C" __attribute__((weak)) long long stubf_230() __asm__("_ZN7CWeapon16StopWeaponEffectEv");
extern "C" __attribute__((weak)) long long stubf_230() { return 0; }
extern "C" __attribute__((weak)) long long stubf_231() __asm__("_ZN7CWeapon19CanBeUsedFor2PlayerEv");
extern "C" __attribute__((weak)) long long stubf_231() { return 0; }
extern "C" __attribute__((weak)) long long stubf_232() __asm__("_ZN7CWeapon19GenerateDamageEventEP4CPedP7CEntity11eWeaponTypei14ePedPieceTypesi");
extern "C" __attribute__((weak)) long long stubf_232() { return 0; }
extern "C" __attribute__((weak)) long long stubf_233() __asm__("_ZN7CWeapon21HasWeaponAmmoToBeUsedEv");
extern "C" __attribute__((weak)) long long stubf_233() { return 0; }
extern "C" __attribute__((weak)) long long stubf_234() __asm__("_ZN7CWeapon27TargetWeaponRangeMultiplierEP7CEntityS1_");
extern "C" __attribute__((weak)) long long stubf_234() { return 0; }
extern "C" __attribute__((weak)) long long stubf_235() __asm__("_ZN7CWeapon6UpdateEP4CPed");
extern "C" __attribute__((weak)) long long stubf_235() { return 0; }
extern "C" __attribute__((weak)) long long stubf_236() __asm__("_ZN8CCarCtrl21PossiblyRemoveVehicleEP8CVehicle");
extern "C" __attribute__((weak)) long long stubf_236() { return 0; }
extern "C" __attribute__((weak)) long long stubf_237() __asm__("_ZN8CCarCtrl25RegisterVehicleOfInterestEP8CVehicle");
extern "C" __attribute__((weak)) long long stubf_237() { return 0; }
extern "C" __attribute__((weak)) long long stubf_238() __asm__("_ZN8CClothes27GetDefaultPlayerMotionGroupEv");
extern "C" __attribute__((weak)) long long stubf_238() { return 0; }
extern "C" __attribute__((weak)) long long stubf_239() __asm__("_ZN8CGeneral11GetATanOfXYEff");
extern "C" __attribute__((weak)) long long stubf_239() { return 0; }
extern "C" __attribute__((weak)) long long stubf_240() __asm__("_ZN8CGeneral16LimitRadianAngleEf");
extern "C" __attribute__((weak)) long long stubf_240() { return 0; }
extern "C" __attribute__((weak)) long long stubf_241() __asm__("_ZN8CPedType10GetPedFlagEi");
extern "C" __attribute__((weak)) long long stubf_241() { return 0; }
extern "C" __attribute__((weak)) long long stubf_242() __asm__("_ZN8CVehicle18GetGasTankPositionEv");
extern "C" __attribute__((weak)) long long stubf_242() { return 0; }
extern "C" __attribute__((weak)) long long stubf_243() __asm__("_ZN8CVehicle23SetTappedGasTankVehicleEP7CEntity");
extern "C" __attribute__((weak)) long long stubf_243() { return 0; }
extern "C" __attribute__((weak)) alignas(16) unsigned char stubd_244[16384] __asm__("_ZN8CVehicle23m_pTappedGasTankVehicleE");
__attribute__((weak)) alignas(16) unsigned char stubd_244[16384] = {};
extern "C" __attribute__((weak)) long long stubf_245() __asm__("_ZN9CPedGroup24PlayerGaveCommand_AttackEP4CPedS1_");
extern "C" __attribute__((weak)) long long stubf_245() { return 0; }
extern "C" __attribute__((weak)) long long stubf_246() __asm__("_ZN9CPedGroup27FindDistanceToNearestMemberEPP4CPed");
extern "C" __attribute__((weak)) long long stubf_246() { return 0; }
extern "C" __attribute__((weak)) long long stubf_247() __asm__("_ZN9CPedGroup28FindDistanceToFurthestMemberEv");
extern "C" __attribute__((weak)) long long stubf_247() { return 0; }
extern "C" __attribute__((weak)) long long stubf_248() __asm__("_ZN9CPedGroup7ProcessEv");
extern "C" __attribute__((weak)) long long stubf_248() { return 0; }
extern "C" __attribute__((weak)) long long stubf_249() __asm__("_ZN9CPhysical12ProcessShiftEv");
extern "C" __attribute__((weak)) long long stubf_249() { return 0; }
extern "C" __attribute__((weak)) long long stubf_250() __asm__("_ZN9CPhysical13TestCollisionEb");
extern "C" __attribute__((weak)) long long stubf_250() { return 0; }
extern "C" __attribute__((weak)) long long stubf_251() __asm__("_ZN9CPhysical16ProcessCollisionEv");
extern "C" __attribute__((weak)) long long stubf_251() { return 0; }
extern "C" __attribute__((weak)) long long stubf_252() __asm__("_ZN9CPhysical3AddEv");
extern "C" __attribute__((weak)) long long stubf_252() { return 0; }
extern "C" __attribute__((weak)) long long stubf_253() __asm__("_ZN9CPhysical6RemoveEv");
extern "C" __attribute__((weak)) long long stubf_253() { return 0; }
extern "C" __attribute__((weak)) long long stubf_254() __asm__("_ZN9CSprite2d12DrawBarChartEffthfahh5CRGBAS0_");
extern "C" __attribute__((weak)) long long stubf_254() { return 0; }
extern "C" __attribute__((weak)) long long stubf_255() __asm__("_ZNK11CEventGroup14GetEventOfTypeEi");
extern "C" __attribute__((weak)) long long stubf_255() { return 0; }
extern "C" __attribute__((weak)) long long stubf_256() __asm__("_ZNK12CTaskManager16GetTaskSecondaryEi");
extern "C" __attribute__((weak)) long long stubf_256() { return 0; }
extern "C" __attribute__((weak)) long long stubf_257() __asm__("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
extern "C" __attribute__((weak)) long long stubf_257() { return 0; }
extern "C" __attribute__((weak)) long long stubf_258() __asm__("_ZNK16CPedIntelligence11GetTaskDuckEb");
extern "C" __attribute__((weak)) long long stubf_258() { return 0; }
extern "C" __attribute__((weak)) long long stubf_259() __asm__("_ZNK16CPedIntelligence11GetTaskHoldEb");
extern "C" __attribute__((weak)) long long stubf_259() { return 0; }
extern "C" __attribute__((weak)) long long stubf_260() __asm__("_ZNK16CPedIntelligence11GetTaskSwimEv");
extern "C" __attribute__((weak)) long long stubf_260() { return 0; }
extern "C" __attribute__((weak)) long long stubf_261() __asm__("_ZNK16CPedIntelligence12GetTaskThrowEv");
extern "C" __attribute__((weak)) long long stubf_261() { return 0; }
extern "C" __attribute__((weak)) long long stubf_262() __asm__("_ZNK16CPedIntelligence13GetTaskUseGunEv");
extern "C" __attribute__((weak)) long long stubf_262() { return 0; }
extern "C" __attribute__((weak)) long long stubf_263() __asm__("_ZNK16CPedIntelligence14FindTaskByTypeEi");
extern "C" __attribute__((weak)) long long stubf_263() { return 0; }
extern "C" __attribute__((weak)) long long stubf_264() __asm__("_ZNK16CPedIntelligence14GetTaskJetPackEv");
extern "C" __attribute__((weak)) long long stubf_264() { return 0; }
extern "C" __attribute__((weak)) long long stubf_265() __asm__("_ZNK16CPedIntelligence15GetTaskFightingEv");
extern "C" __attribute__((weak)) long long stubf_265() { return 0; }
extern "C" __attribute__((weak)) long long stubf_266() __asm__("_ZNK16CPedIntelligence15IsInSeeingRangeERK7CVector");
extern "C" __attribute__((weak)) long long stubf_266() { return 0; }
extern "C" __attribute__((weak)) long long stubf_267() __asm__("_ZNK16CPedIntelligence17GetUsingParachuteEv");
extern "C" __attribute__((weak)) long long stubf_267() { return 0; }
extern "C" __attribute__((weak)) long long stubf_268() __asm__("_ZNK19CPedGroupMembership27CountMembersExcludingLeaderEv");
extern "C" __attribute__((weak)) long long stubf_268() { return 0; }
extern "C" __attribute__((weak)) long long stubf_269() __asm__("_ZNK19CPedGroupMembership8IsMemberEPK4CPed");
extern "C" __attribute__((weak)) long long stubf_269() { return 0; }
extern "C" __attribute__((weak)) long long stubf_270() __asm__("_ZNK19CPedGroupMembership9GetMemberEi");
extern "C" __attribute__((weak)) long long stubf_270() { return 0; }
extern "C" __attribute__((weak)) long long stubf_271() __asm__("_ZNK22CEventEditableResponse11WillRespondEv");
extern "C" __attribute__((weak)) long long stubf_271() { return 0; }
extern "C" __attribute__((weak)) long long stubf_273() __asm__("_ZNK4CPed8IsPlayerEv");
extern "C" __attribute__((weak)) long long stubf_273() { return 0; }
extern "C" __attribute__((weak)) long long stubf_274() __asm__("_ZNK9CPhysical12GetBoundRectEv");
extern "C" __attribute__((weak)) long long stubf_274() { return 0; }
extern "C" __attribute__((weak)) alignas(16) unsigned char stubd_276[16384] __asm__("_ZTI4CPed");
__attribute__((weak)) alignas(16) unsigned char stubd_276[16384] = {};
extern "C" __attribute__((weak)) alignas(16) unsigned char stubd_277[16384] __asm__("_ZTV19CEventNewGangMember");
__attribute__((weak)) alignas(16) unsigned char stubd_277[16384] = {};
extern "C" __attribute__((weak)) alignas(16) unsigned char stubd_278[16384] __asm__("_ZTV25CEventDontJoinPlayerGroup");
__attribute__((weak)) alignas(16) unsigned char stubd_278[16384] = {};
extern "C" __attribute__((weak)) alignas(16) unsigned char stubd_279[16384] __asm__("_ZTV32CEventPlayerCommandToGroupAttack");
__attribute__((weak)) alignas(16) unsigned char stubd_279[16384] = {};
extern "C" __attribute__((weak)) alignas(16) unsigned char stubd_280[16384] __asm__("_ZTV32CEventPlayerCommandToGroupGather");
__attribute__((weak)) alignas(16) unsigned char stubd_280[16384] = {};
extern "C" __attribute__((weak)) alignas(16) unsigned char stubd_284[16384] __asm__("abTempNeverLeavesGroup");
__attribute__((weak)) alignas(16) unsigned char stubd_284[16384] = {};
extern "C" __attribute__((weak)) alignas(16) unsigned char stubd_287[16384] __asm__("gaGangColoursB");
__attribute__((weak)) alignas(16) unsigned char stubd_287[16384] = {};
extern "C" __attribute__((weak)) alignas(16) unsigned char stubd_288[16384] __asm__("gaGangColoursG");
__attribute__((weak)) alignas(16) unsigned char stubd_288[16384] = {};
extern "C" __attribute__((weak)) alignas(16) unsigned char stubd_289[16384] __asm__("gaGangColoursR");
__attribute__((weak)) alignas(16) unsigned char stubd_289[16384] = {};

// ---- fixtures ----
alignas(16) static unsigned char pedStorage[sizeof(CPlayerPed)];
alignas(16) static unsigned char dataStorage[0xD8];
alignas(16) static unsigned char wantedStorage[0x3A0];
alignas(16) static unsigned char clothesStorage[0x78];
alignas(16) static unsigned char intelligenceStorage[0x400];
alignas(16) static unsigned char statsStorage[0x40];

static CPlayerPed* makePed() {
    std::memset(pedStorage, 0, sizeof(pedStorage));
    std::memset(dataStorage, 0, sizeof(dataStorage));
    std::memset(wantedStorage, 0, sizeof(wantedStorage));
    std::memset(clothesStorage, 0, sizeof(clothesStorage));
    std::memset(intelligenceStorage, 0, sizeof(intelligenceStorage));
    std::memset(statsStorage, 0, sizeof(statsStorage));
    std::memset(testPlayers, 0, sizeof(testPlayers));
    std::memset(testMsGroups, 0, sizeof(testMsGroups));
    CPlayerPed* ped = reinterpret_cast<CPlayerPed*>(pedStorage);
    ped->m_pPlayerData =
        reinterpret_cast<CPlayerPedData*>(dataStorage);
    ped->m_pPedIntelligence =
        reinterpret_cast<CPedIntelligence*>(intelligenceStorage);
    ped->m_nHealth = 100.0f;
    ped->m_nMaxHealth = 100.0f;
    field<void*>(dataStorage, 0) = wantedStorage;   // m_Wanted
    field<void*>(dataStorage, 8) = clothesStorage;  // m_pClothes
    field<void*>(pedStorage, 0x728) = statsStorage; // ped stats
    return ped;
}
static float& sprintEnergy() { return field<float>(dataStorage, 0x24); }
static float& sprintCounter() {
    return field<float>(dataStorage, 0x28);
}
static float& breath() { return field<float>(dataStorage, 0x58); }
static unsigned int& dataFlags() {
    return field<unsigned int>(dataStorage, 0x48);
}

int main() {
    // Layout (DWARF TERAMATI).
    CHECK(sizeof(CPlayerPed) == 0x998);
    CHECK(sizeof(CPed) == 0x988);

    CPlayerPed* ped = makePed();

    // Busted clears wanted level int at wanted+0.
    field<int>(wantedStorage, 0) = 5;
    ped->Busted();
    CHECK(field<int>(wantedStorage, 0) == 0);

    // ClearAdrenaline: end time cleared, flag NOT cleared (quirk).
    dataFlags() |= (1u << 1);
    field<unsigned int>(dataStorage, 0x50) = 12345;
    testTimeScale = 0.5f;
    ped->ClearAdrenaline();
    CHECK(field<unsigned int>(dataStorage, 0x50) == 0);
    CHECK_F(testTimeScale, 1.0f);
    CHECK(dataFlags() & (1u << 1));
    dataFlags() = 0;

    // ResetSprintEnergy / ResetPlayerBreath via modifier stub.
    ped->ResetSprintEnergy();
    CHECK_F(sprintEnergy(), 107.0f);
    dataFlags() |= (1u << 7);
    ped->ResetPlayerBreath();
    CHECK_F(breath(), 108.0f);
    CHECK(!(dataFlags() & (1u << 7)));
    dataFlags() = 0;

    // HandleSprintEnergy drain / exhausted / regen.
    sprintEnergy() = 10.0f;
    CHECK(ped->HandleSprintEnergy(true, 2.0f));
    CHECK_F(sprintEnergy(), 8.0f);
    sprintEnergy() = -150.0f;
    CHECK(!ped->HandleSprintEnergy(true, 2.0f));
    sprintEnergy() = 0.0f;
    CHECK(!ped->HandleSprintEnergy(false, 2.0f));
    CHECK_F(sprintEnergy(), 1.0f); // +timestep*amount*0.5

    // HandlePlayerBreath regen and drowning decrease.
    breath() = 10.0f;
    ped->HandlePlayerBreath(false, 1.0f);
    CHECK_F(breath(), 12.0f);
    field<unsigned char>(pedStorage, 0x58A) |= 0x10; // bIsDrowning
    ped->HandlePlayerBreath(true, 1.0f);
    CHECK_F(breath(), 11.0f);
    field<unsigned char>(pedStorage, 0x58A) = 0;

    // SetPlayerMoveBlendRatio: table {1,0,1.8,2.5} by move
    // state-4, then SetRealMoveAnim (assoc stubs); point form
    // caps at 2.
    field<int>(pedStorage, 0x550) = 6; // move state
    sprintEnergy() = 10.0f;
    ped->SetPlayerMoveBlendRatio(nullptr);
    CHECK_F(field<float>(dataStorage, 0x20), 1.8f);
    field<int>(pedStorage, 0x550) = 99;
    ped->SetPlayerMoveBlendRatio(nullptr);
    CHECK_F(field<float>(dataStorage, 0x20), 0.0f);
    CVector point(3.0f, 4.0f, 0.0f); // ped at origin: dist 5
    ped->SetPlayerMoveBlendRatio(&point);
    CHECK_F(field<float>(dataStorage, 0x20), 2.0f);
    CVector nearPoint(0.25f, 0.0f, 0.0f);
    ped->SetPlayerMoveBlendRatio(&nearPoint);
    CHECK_F(field<float>(dataStorage, 0x20), 0.5f);

    // GetButtonSprintResults.
    testSprintThreshold = 2.0f;
    testSprintSet[7] = 0.5f;
    sprintCounter() = 4.0f;
    CHECK_F(ped->GetButtonSprintResults(SPRINT_ON_FOOT), 1.5f);
    sprintCounter() = 1.0f;
    CHECK_F(ped->GetButtonSprintResults(SPRINT_ON_FOOT), 1.0f);
    sprintCounter() = 0.0f;
    CHECK_F(ped->GetButtonSprintResults(SPRINT_ON_FOOT), 0.0f);

    // IsHidden: flag byte 0x585 bit0 forces visible.
    lightingTotal = 0.01f;
    CHECK(ped->IsHidden());
    field<unsigned char>(pedStorage, 0x585) |= 1;
    CHECK(!ped->IsHidden());
    field<unsigned char>(pedStorage, 0x585) = 0;
    lightingTotal = 1.0f;
    CHECK(!ped->IsHidden());

    // AnnoyPlayerPed temper byte at stats+0x25.
    field<signed char>(statsStorage, 0x25) = 0x33;
    ped->AnnoyPlayerPed(false);
    CHECK(field<signed char>(statsStorage, 0x25) == 0x34);
    ped->AnnoyPlayerPed(false);
    CHECK(field<signed char>(statsStorage, 0x25) == 0x34);
    ped->AnnoyPlayerPed(true);
    CHECK(field<signed char>(statsStorage, 0x25) == 0x35);
    field<signed char>(statsStorage, 0x25) = 0x40;
    ped->AnnoyPlayerPed(true);
    CHECK(field<signed char>(statsStorage, 0x25) == 0x2F);

    // Group follow flags.
    ped->ForceGroupToAlwaysFollow(false);
    CHECK(!(dataFlags() & (1u << 9)));
    ped->ForceGroupToNeverFollow(true);
    CHECK(dataFlags() & (1u << 10));
    CHECK(testMsGroups[8] == 0);
    ped->ForceGroupToNeverFollow(false);
    CHECK(!(dataFlags() & (1u << 10)));

    // GetPlayerInfoForThisPlayerPed via Players stride 0x1D8.
    CHECK(ped->GetPlayerInfoForThisPlayerPed() == nullptr);
    field<void*>(testPlayers, 0x1D8) = ped;
    CHECK(reinterpret_cast<unsigned char*>(
              ped->GetPlayerInfoForThisPlayerPed()) ==
          testPlayers + 0x1D8);
    field<void*>(testPlayers, 0) = ped;
    CHECK(reinterpret_cast<unsigned char*>(
              ped->GetPlayerInfoForThisPlayerPed()) == testPlayers);

    // Trivial bodies.
    CHECK(CPlayerPed::PedCanBeTargettedVehicleWise(ped));
    CHECK(!ped->CPlayerPed::MovementDisabledBecauseOfTargeting());
    ped->CPlayerPed::ProcessPlayerWeapon(nullptr);
    ped->CPlayerPed::RotatePlayerToTrackTarget();
    ped->CPlayerPed::SetMoveAnim();
    ped->Clear3rdPersonMouseTarget();
    ped->ClearWeaponTarget();

    // FindTargetPriority branches.
    alignas(16) static unsigned char entityStorage[0x800];
    std::memset(entityStorage, 0, sizeof(entityStorage));
    CEntity* entity = reinterpret_cast<CEntity*>(entityStorage);
    field<unsigned char>(entityStorage, 0x5A) = 2; // vehicle
    CHECK_F(ped->FindTargetPriority(entity), 0.03f);
    field<unsigned char>(entityStorage, 0x5A) = 4; // object
    field<unsigned char>(entityStorage, 0x1A0) = 2;
    CHECK_F(ped->FindTargetPriority(entity), 0.1f);
    field<unsigned char>(entityStorage, 0x1A0) = 0;
    CHECK_F(ped->FindTargetPriority(entity), 0.03f);
    field<unsigned char>(entityStorage, 0x5A) = 3; // ped
    field<unsigned char>(entityStorage, 0x548) = 2;
    CHECK_F(ped->FindTargetPriority(entity), 0.25f);

    // ControlButtonSprint: just-down bumps counter, walking.
    for (int i = 0; i < 8; i++) testSprintSet[i] = 1.0f;
    testSprintSet[3] = 2.0f;  // threshold field
    testSprintSet[4] = 10.0f; // counter cap
    testSprintSet[7] = 0.5f;
    sprintEnergy() = 50.0f;
    sprintCounter() = 0.0f;
    padSprintJustDown = true;
    padWalkLR = 1;
    float result = ped->ControlButtonSprint(SPRINT_ON_FOOT);
    CHECK_F(sprintCounter(), 1.0f);
    CHECK_F(result, 1.0f);
    // Decay path when sprint disabled.
    field<unsigned char>(dataStorage, 0xA0) = 1;
    sprintCounter() = 0.5f;
    result = ped->ControlButtonSprint(SPRINT_ON_FOOT);
    CHECK_F(sprintCounter(), 0.0f);
    CHECK_F(result, 0.0f);
    field<unsigned char>(dataStorage, 0xA0) = 0;
    padSprintJustDown = false;
    padWalkLR = 0;

    // Save/Load round trip of the 0x88 block.
    field<int>(wantedStorage, 0) = 3;
    field<unsigned char>(wantedStorage, 0x2C) = 3;
    field<float>(wantedStorage, 0x14) = 2.5f;
    field<signed char>(dataStorage, 0x2C) = 4; // chosen weapon
    clothesStorage[0] = 0x77;
    saveCaptureSize = 0;
    CHECK(ped->CPlayerPed::Save());
    CHECK(saveCaptureSize == 4 + 0x1A4 + 4 + 0x88);
    field<int>(wantedStorage, 0) = 0;
    field<unsigned char>(wantedStorage, 0x2C) = 0;
    field<float>(wantedStorage, 0x14) = 0.0f;
    field<signed char>(dataStorage, 0x2C) = 0;
    clothesStorage[0] = 0;
    saveReadPos = 0;
    CHECK(ped->CPlayerPed::Load());
    CHECK(field<int>(wantedStorage, 0) == 3);
    CHECK(field<unsigned char>(wantedStorage, 0x2C) == 3);
    CHECK_F(field<float>(wantedStorage, 0x14), 2.5f);
    CHECK(field<signed char>(dataStorage, 0x2C) == 4);
    CHECK(clothesStorage[0] == 0x77);

    if (failures == 0)
        std::printf("test_player_ped: all checks passed\n");
    return failures ? 1 : 0;
}
