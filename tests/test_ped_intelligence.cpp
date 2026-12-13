// Host tests for CPedIntelligence (reversed, NOT verified
// on device). Externals not yet reversed are stubbed here
// (strong only in this test); stubs for already-reversed
// symbols are weak so the real definitions win when linked.
// No libc/std::/new/delete/vtable/typeinfo stubs (the
// scanner vtable symbols are plain data definitions, needed
// only because the ctor stores their addresses).
#include "../source/game/Peds/PedIntelligence.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
    failures++; } } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 1e-4f)

template <typename T>
static T& at(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

// ---- fake tasks ----
struct FakeTask {
    void** vtable;
    uint8 pad[0x60];
};
static int32 fakeTaskType(FakeTask* t) { return at<int32>(t, 0x40); }
static void* cloneResult = nullptr;
static int deleteCount = 0, abortableCount = 0, slot48Count = 0;
static int processPedCount = 0, saveCount = 0;
static bool abortableResult = true, processPedResult = true;
static void* vtDelete(FakeTask*) { deleteCount++; return nullptr; }
static void* vtClone(FakeTask*) { return cloneResult; }
static bool vtIsSimple(FakeTask*) { return true; }
static int32 vtType(FakeTask* t) { return fakeTaskType(t); }
static bool vtAbortable(FakeTask*, void*, int32, void*) {
    abortableCount++;
    return abortableResult;
}
static void* vtSave(FakeTask*) { saveCount++; return nullptr; }
static void vtSlot48(FakeTask*, void*) { slot48Count++; }
static bool vtProcessPed(FakeTask*, void*) {
    processPedCount++;
    return processPedResult;
}
static void* fakeVtable[16] = {};
static void initTask(FakeTask& t, int32 type) {
    std::memset(&t, 0, sizeof(t));
    fakeVtable[1] = reinterpret_cast<void*>(&vtDelete);
    fakeVtable[2] = reinterpret_cast<void*>(&vtClone);
    fakeVtable[4] = reinterpret_cast<void*>(&vtIsSimple);
    fakeVtable[5] = reinterpret_cast<void*>(&vtType);
    fakeVtable[7] = reinterpret_cast<void*>(&vtAbortable);
    fakeVtable[8] = reinterpret_cast<void*>(&vtSave);
    fakeVtable[9] = reinterpret_cast<void*>(&vtSlot48);
    fakeVtable[10] = reinterpret_cast<void*>(&vtProcessPed);
    t.vtable = fakeVtable;
    at<int32>(&t, 0x40) = type;
}

// ---- task manager / event stubs ----
static void* g_simplest = nullptr;
static void* g_secondary[6] = {};
static void* g_simplestTask4 = nullptr;
static void* g_active = nullptr;
static void* g_findByType[8] = {};
static void* g_findActive[0x400] = {};
static int setTaskCount = 0, setSecondaryCount = 0;
static void* lastSetTask = nullptr;
static int32 lastSetSlot = -1;
#define STUB(ret, name, mangled, args) \
    extern "C" ret name args __asm__(mangled); \
    extern "C" ret name args
#define WSTUB(ret, name, mangled, args) \
    extern "C" __attribute__((weak)) ret name args __asm__(mangled); \
    extern "C" __attribute__((weak)) ret name args

STUB(void*, stub_Simplest, "_ZNK12CTaskManager21GetSimplestActiveTaskEv",
     (const void*)) { return g_simplest; }
STUB(void*, stub_Secondary, "_ZNK12CTaskManager16GetTaskSecondaryEi",
     (const void*, int32 slot)) { return g_secondary[slot]; }
STUB(void*, stub_SimplestTask, "_ZNK12CTaskManager15GetSimplestTaskEi",
     (const void*, int32)) { return g_simplestTask4; }
STUB(void*, stub_Active, "_ZNK12CTaskManager13GetActiveTaskEv",
     (const void*)) { return g_active; }
STUB(void*, stub_FindByType, "_ZNK12CTaskManager14FindTaskByTypeEii",
     (const void*, int32 slot, int32)) { return g_findByType[slot]; }
STUB(void*, stub_FindActive, "_ZNK12CTaskManager20FindActiveTaskByTypeEi",
     (const void*, int32 type)) {
    return type < 0x400 ? g_findActive[type] : nullptr;
}
STUB(void, stub_SetTask, "_ZN12CTaskManager7SetTaskEP5CTaskib",
     (void*, void* task, int32 slot, bool)) {
    setTaskCount++;
    lastSetTask = task;
    lastSetSlot = slot;
}
STUB(void, stub_SetSecondary, "_ZN12CTaskManager16SetTaskSecondaryEP5CTaski",
     (void*, void* task, int32 slot)) {
    setSecondaryCount++;
    g_secondary[slot] = task;
    lastSetTask = task;
    lastSetSlot = slot;
}
static int flushCount = 0;
STUB(void, stub_TMFlush, "_ZN12CTaskManager5FlushEv", (void*)) {
    flushCount++;
}
STUB(void, stub_TMFlushImm, "_ZN12CTaskManager16FlushImmediatelyEv",
     (void*)) { flushCount++; }
STUB(void, stub_TMManage, "_ZN12CTaskManager11ManageTasksEv", (void*)) {}
STUB(void, stub_TMCtor, "_ZN12CTaskManagerC1EP4CPed", (void*, void*)) {}
STUB(void, stub_TMDtor, "_ZN12CTaskManagerD1Ev", (void*)) {}
static bool goToResult = false;
STUB(uint8, stub_IsGoTo, "_ZN5CTask10IsGoToTaskEPKS_", (const void*)) {
    return goToResult ? 1 : 0;
}
static FakeTask newTaskStorage;
STUB(void*, stub_TaskNew, "_ZN5CTasknwEm", (std::size_t)) {
    return &newTaskStorage;
}
static void* createTaskResult = nullptr;
STUB(void*, stub_CreateTask, "_ZN5CTask10CreateTaskEv", ()) {
    return createTaskResult;
}
STUB(void, stub_EHCtor, "_ZN13CEventHandlerC1EP4CPed", (void*, void*)) {}
STUB(void, stub_EHDtor, "_ZN13CEventHandlerD1Ev", (void*)) {}
STUB(void, stub_EHHandle, "_ZN13CEventHandler12HandleEventsEv", (void*)) {}
STUB(void, stub_EHFlushImm, "_ZN13CEventHandler16FlushImmediatelyEv",
     (void*)) {}
STUB(bool, stub_HistoryResponding,
     "_ZNK20CEventHandlerHistory19IsRespondingToEventEi",
     (const void*, int32 type)) { return type == 7; }
static void* currentEvent = nullptr;
STUB(void*, stub_HistoryCurrent,
     "_ZNK20CEventHandlerHistory15GetCurrentEventEv", (const void*)) {
    return currentEvent;
}
STUB(void, stub_HistoryClear, "_ZN20CEventHandlerHistory14ClearAllEventsEv",
     (void*)) {}
STUB(void, stub_EGCtor, "_ZN11CEventGroupC1EP4CPed", (void*, void*)) {}
STUB(void, stub_EGDtor, "_ZN11CEventGroupD1Ev", (void*)) {}
static int eventAddCount = 0;
STUB(void*, stub_EGAdd, "_ZN11CEventGroup3AddER6CEventb",
     (void*, void*, bool)) {
    eventAddCount++;
    return nullptr;
}
STUB(void, stub_EGFlush, "_ZN11CEventGroup5FlushEb", (void*, bool)) {}
static bool hasScriptCmd = false;
STUB(bool, stub_EGHasScript,
     "_ZNK11CEventGroup26HasScriptCommandOfTaskTypeEi",
     (const void*, int32)) { return hasScriptCmd; }
STUB(void, stub_ScriptCmdCtor, "_ZN19CEventScriptCommandC1EiP5CTaskb",
     (void*, int32, void*, bool)) {}
STUB(void, stub_ScriptCmdDtor, "_ZN19CEventScriptCommandD1Ev", (void*)) {}

// ---- ped/entity stubs (weak: already reversed) ----
static bool isPlayerResult = false, isAliveResult = true;
WSTUB(bool, stub_IsPlayer, "_ZNK4CPed8IsPlayerEv", (const void*)) {
    return isPlayerResult;
}
WSTUB(bool, stub_IsAlive, "_ZNK4CPed7IsAliveEv", (const void*)) {
    return isAliveResult;
}
static int32 lastMoveState = -1;
WSTUB(void, stub_SetMoveState, "_ZN4CPed12SetMoveStateE10eMoveState",
      (void*, int32 state)) { lastMoveState = state; }
static CVector bonePos = {0, 0, 10};
WSTUB(void, stub_GetBone, "_ZN4CPed15GetBonePositionER5RwV3djb",
      (void*, CVector& out, uint32, bool)) { out = bonePos; }
static float lightingResult = 0.0f;
WSTUB(float, stub_Lighting, "_ZNK9CPhysical16GetLightingTotalEv",
      (const void*)) { return lightingResult; }
static int cleanUpCount = 0, registerCount = 0;
WSTUB(void, stub_CleanUp, "_ZN7CEntity19CleanUpOldReferenceEPPS_",
      (void*, void**)) { cleanUpCount++; }
WSTUB(void, stub_Register, "_ZN7CEntity17RegisterReferenceEPPS_",
      (void*, void**)) { registerCount++; }
WSTUB(bool, stub_OnScreen, "_ZN7CEntity13GetIsOnScreenEv", (void*)) {
    return true;
}
WSTUB(void, stub_UpdateRwFrame, "_ZN7CEntity13UpdateRwFrameEv", (void*)) {}
WSTUB(void, stub_MatrixUpdateRw, "_ZNK7CMatrix14UpdateRwMatrixEP11RwMatrixTag",
      (const void*, void*)) {}
WSTUB(void, stub_TransformUpdateRw,
      "_ZNK16CSimpleTransform14UpdateRwMatrixEP11RwMatrixTag",
      (const void*, void*)) {}

// ---- misc stubs ----
STUB(int32, stub_Acquaintances, "_ZNK13CAcquaintance16GetAcquaintancesEi",
     (const void* self, int32 idx)) {
    return *reinterpret_cast<const int32*>(static_cast<const uint8*>(self) + idx * 4);
}
STUB(int32, stub_PedFlag, "_ZN8CPedType10GetPedFlagEi", (int32 type)) {
    return 1 << type;
}
static void* pedsGroup = nullptr;
STUB(void*, stub_GetPedsGroup, "_ZN10CPedGroups12GetPedsGroupEPK4CPed",
     (const void*)) { return pedsGroup; }
STUB(void, stub_GroupSetScript,
     "_ZN21CPedGroupIntelligence20SetScriptCommandTaskEP4CPedRK5CTask",
     (void*, void*, const void*)) {}
STUB(void, stub_GroupCompute,
     "_ZN21CPedGroupIntelligence19ComputeDefaultTasksEP4CPed",
     (void*, void*)) {}
STUB(void*, stub_RelRecorder, "_Z29GetPlayerRelationshipRecorderv", ()) {
    return nullptr;
}
STUB(void, stub_ClearRel,
     "_ZN27CPlayerRelationshipRecorder27ClearRelationshipWithPlayerEPK4CPed",
     (void*, const void*)) {}
STUB(void, stub_RecordRel,
     "_ZN27CPlayerRelationshipRecorder28RecordRelationshipWithPlayerEPK4CPed",
     (void*, const void*)) {}
STUB(void, stub_ScriptedProcess, "_ZN22CPedScriptedTaskRecord7ProcessEv",
     ()) {}
STUB(void, stub_DuckCtor, "_ZN15CTaskSimpleDuckC1Ehts",
     (void* self, uint8, uint16, int16)) { initTask(*(FakeTask*)self, 0x19F); }
static int clearAnimCount = 0;
STUB(void, stub_ClearAnim, "_ZN17CTaskSimpleUseGun9ClearAnimEP4CPed",
     (void*, void*)) { clearAnimCount++; }
STUB(void, stub_StandStillCtor, "_ZN21CTaskSimpleStandStillC1Eibbf",
     (void* self, int32, bool, bool, float)) {
    initTask(*(FakeTask*)self, 0xCB);
}
STUB(void, stub_CarDriveCtor,
     "_ZN19CTaskSimpleCarDriveC1EP8CVehicleP28CTaskUtilityLineUpPedWithCarb",
     (void* self, void*, void*, bool)) {
    initTask(*(FakeTask*)self, 0x2C5);
}
STUB(void, stub_PlayerOnFootCtor, "_ZN23CTaskSimplePlayerOnFootC1Ev",
     (void* self)) { initTask(*(FakeTask*)self, 0xF3); }
static FakeTask wanderTask;
STUB(void*, stub_Wander, "_ZN18CTaskComplexWander22GetWanderTaskByPedTypeERK4CPed",
     (const void*)) {
    initTask(wanderTask, 0x123);
    return &wanderTask;
}
static void* firstAssoc = nullptr;
STUB(void*, stub_FirstAssoc, "_Z35RpAnimBlendClumpGetFirstAssociationP7RpClumpj",
     (void*, uint32)) { return firstAssoc; }
STUB(void*, stub_NextAssoc, "_Z29RpAnimBlendGetNextAssociationP21CAnimBlendAssociation",
     (void*)) { return nullptr; }
STUB(void, stub_LoadStart, "_ZN12CLoadMonitor10StartTimerE9ELoadType",
     (void*, int32)) {}
STUB(void, stub_LoadEnd, "_ZN12CLoadMonitor8EndTimerE9ELoadType",
     (void*, int32)) {}
static bool stuckResult = false;
STUB(bool, stub_Stuck, "_ZN16CPedStuckChecker12TestPedStuckEP4CPedP11CEventGroup",
     (void*, void*, void*)) { return stuckResult; }
STUB(void, stub_CollisionScan,
     "_ZN22CCollisionEventScanner22ScanForCollisionEventsER4CPedP11CEventGroup",
     (void*, void*, void*)) {}
STUB(void, stub_VehicleScan, "_ZN15CVehicleScanner22ScanForVehiclesInRangeERK4CPed",
     (void*, const void*)) {}
STUB(void, stub_EntityScan, "_ZN14CEntityScanner22ScanForEntitiesInRangeEiRK4CPed",
     (void*, int32, const void*)) {}
STUB(void, stub_EventScan, "_ZN13CEventScanner13ScanForEventsER4CPed",
     (void*, void*)) {}
STUB(uint8, stub_IKIsLooking, "_ZN16IKChainManager_c9IsLookingEP4CPed",
     (void*, void*)) { return 0; }
static CEntity* objectsFound[4] = {};
static int16 objectsCount = 0;
STUB(void, stub_FindObjects,
     "_ZN6CWorld18FindObjectsInRangeERK7CVectorfbPssPP7CEntitybbbbb",
     (const CVector&, float, bool, int16* count, int16, CEntity** out,
      bool, bool, bool, bool, bool)) {
    *count = objectsCount;
    for (int i = 0; i < objectsCount; i++)
        out[i] = objectsFound[i];
}
static int lookAtCount = 0;
STUB(void, stub_IKLookAt, "_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih",
     (void*, char*, void*, void*, int32, int32, CVector*, uint8, float,
      int32, int32, uint8)) { lookAtCount++; }
static uint8 hierarchyStorage[0x40] = {};
STUB(void*, stub_AnimHierarchy, "_Z29GetAnimHierarchyFromSkinClumpP7RpClump",
     (void*)) { return hierarchyStorage; }
STUB(int32, stub_HAnimIndex, "_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi",
     (void*, int32)) { return 0; }
static uint8 matrixArray[0x40] = {};
STUB(void*, stub_HAnimMatrices, "_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy",
     (void*)) { return matrixArray; }
STUB(void*, stub_TransformPoint, "_Z19RwV3dTransformPointP5RwV3dPKS_PK11RwMatrixTag",
     (CVector* out, const CVector* in, const void*)) {
    *out = *in;
    return out;
}
STUB(void*, stub_RwMatrixUpdate, "_Z14RwMatrixUpdateP11RwMatrixTag",
     (void*)) { return nullptr; }
STUB(void, stub_FxSetMatrix, "_ZN10FxSystem_c9SetMatrixEP11RwMatrixTag",
     (void*, void*)) {}
STUB(void, stub_BikeFix, "_ZN5CBike14FixHandsToBarsEP4CPed",
     (void*, void*)) {}
static std::vector<int32> savedInts;
static std::vector<int32> loadInts;
static std::size_t loadPos = 0;
STUB(void, stub_SaveData, "_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi",
     (void* buf, int32 size)) {
    if (size == 4)
        savedInts.push_back(*static_cast<int32*>(buf));
}
STUB(void, stub_LoadData, "_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi",
     (void* buf, int32 size)) {
    if (size == 4 && loadPos < loadInts.size())
        *static_cast<int32*>(buf) = loadInts[loadPos++];
}
STUB(int32, stub_GetPedRef, "_ZN6CPools9GetPedRefEP4CPed", (void*)) {
    return 42;
}
static int giveTaskCount = 0;
STUB(void, stub_GiveTask, "_ZN14CRunningScript19GivePedScriptedTaskEiP5CTaski",
     (void*, int32, void*, int32)) { giveTaskCount++; }

// ---- external variables ----
extern "C" float stub_LIGHT_MAX __asm__("LIGHT_AI_LEVEL_MAX");
float stub_LIGHT_MAX = 0.3f;
extern "C" float stub_LIGHT_RANGE __asm__("LIGHT_AI_SCALE_RANGE");
float stub_LIGHT_RANGE = 30.0f;
extern "C" float stub_LIGHT_RANGE2 __asm__("LIGHT_AI_SCALE_RANGE2");
float stub_LIGHT_RANGE2 = 50.0f;
extern "C" float stub_STEALTH __asm__("STEALTH_KILL_RANGE");
float stub_STEALTH = 2.5f;
extern "C" uint8 stub_UseFence __asm__("UseDataFence");
uint8 stub_UseFence = 0;
extern "C" uint16 stub_DataFence __asm__("DataFence");
uint16 stub_DataFence = 16384;
extern "C" int32 stub_FenceCount __asm__("currentSaveFenceCount");
int32 stub_FenceCount = 0;
extern "C" void* stub_loadingPed __asm__("loadingPed");
void* stub_loadingPed = nullptr;
extern "C" void* stub_missionScript __asm__("missionScript");
void* stub_missionScript = nullptr;
extern "C" uint8 stub_LoadMonitor[16] __asm__("g_LoadMonitor");
uint8 stub_LoadMonitor[16] = {};
extern "C" void* stub_ikChainMan __asm__("g_ikChainMan");
void* stub_ikChainMan = nullptr;
extern "C" uint32 stub_TimeMs __asm__("_ZN6CTimer22m_snTimeInMillisecondsE");
uint32 stub_TimeMs = 1000;
extern "C" float stub_SearchDist
    __asm__("_ZN20CPedAttractorManager18ms_fSearchDistanceE");
float stub_SearchDist = 15.0f;
extern "C" int32 stub_AcqPeriod
    __asm__("_ZN23CPedAcquaintanceScanner26ms_iAcquaintanceScanPeriodE");
int32 stub_AcqPeriod = 500;
static uint8 colModel[0x40] = {};
static uint8 modelInfo[0x40] = {};
extern "C" void* stub_ModelInfos[256]
    __asm__("_ZN10CModelInfo16ms_modelInfoPtrsE");
void* stub_ModelInfos[256] = {};
extern "C" uint8 stub_AnimBlocks[0x100]
    __asm__("_ZN12CAnimManager14ms_aAnimBlocksE");
uint8 stub_AnimBlocks[0x100] = {};
struct FakePool {
    uint8* objects;
    uint8* flags;
    int32 size;
    int32 nextIndex;
};
static FakePool pedPool = {};
static FakePool intelPool = {};
extern "C" void* stub_PedPool __asm__("_ZN6CPools11ms_pPedPoolE");
void* stub_PedPool = &pedPool;
extern "C" void* stub_IntelPool
    __asm__("_ZN6CPools23ms_pPedIntelligencePoolE");
void* stub_IntelPool = &intelPool;
extern "C" void* stub_vtVehicle[4] __asm__("_ZTV15CVehicleScanner");
void* stub_vtVehicle[4] = {};
extern "C" void* stub_vtPed[4] __asm__("_ZTV11CPedScanner");
void* stub_vtPed[4] = {};
extern "C" void* stub_vtEntity[4] __asm__("_ZTV14CEntityScanner");
void* stub_vtEntity[4] = {};
extern "C" void* stub_vtCarDriveTimed[4]
    __asm__("_ZTV24CTaskSimpleCarDriveTimed");
void* stub_vtCarDriveTimed[4] = {};

// ---- fake ped ----
alignas(16) static uint8 pedStorage[0x988];
alignas(16) static uint8 ped2Storage[0x988];
alignas(16) static uint8 matrixStorage[0x50];
static CPed* fakePed(uint8* storage, int32 pedType) {
    std::memset(storage, 0, 0x988);
    at<void*>(storage, 0x18) = matrixStorage;
    std::memset(matrixStorage, 0, sizeof(matrixStorage));
    at<float>(matrixStorage, 0x14) = 1.0f; // forward y
    at<int32>(storage, 0x720) = pedType;
    return reinterpret_cast<CPed*>(storage);
}

int main() {
    std::srand(1234);
    CPed* ped = fakePed(pedStorage, 10); // gang type
    at<CVector>(matrixStorage, 0x30) = {0, 0, 0};

    // ctor
    alignas(16) static uint8 intelStorage[sizeof(CPedIntelligence)];
    std::memset(intelStorage, 0xAA, sizeof(intelStorage));
    CPedIntelligence* intel =
        reinterpret_cast<CPedIntelligence*>(intelStorage);
    extern void callCtor(CPedIntelligence*, CPed*)
        __asm__("_ZN16CPedIntelligenceC1EP4CPed");
    callCtor(intel, ped);
    CHECK(intel->m_pPed == ped);
    CHECK(intel->m_iDecisionMakerType == -1);
    CHECK_F(intel->m_fHearingRange, 40.0f); // gang ped
    CHECK_F(intel->m_fSeeingRange, 40.0f);
    CHECK(intel->m_iMaxNumFriendsToInform == 3);
    CHECK_F(intel->m_fMaxInformFriendDistance, 15.0f);
    CHECK(intel->m_iNextEventResponseSequence == -1);
    CHECK(at<int32>(intel->m_vehicleScanner, 0xC) == 16);
    CHECK(at<float>(intel->m_eventScanner, 0xE0) == 25.0f);
    CHECK_F(at<float>(intel->m_eventScanner, 0xF0), 225.0f);
    CHECK(intel->m_pInterestingEntities[0] == nullptr);
    at<void*>(pedStorage, 0x538) = intel;

    // decision maker
    intel->SetPedDecisionMakerType(5); // current -1: sets type
    CHECK(intel->m_iDecisionMakerType == 5);
    intel->SetPedDecisionMakerType(0);
    CHECK(intel->m_iDecisionMakerType == 0);
    CHECK(intel->m_iDecisionMakerTypeInGroup == 5);
    intel->RestorePedDecisionMakerType();
    CHECK(intel->m_iDecisionMakerType == 5);
    intel->SetPedDecisionMakerType(7);
    CHECK(intel->m_iMaxNumFriendsToInform == 15);
    intel->m_iDecisionMakerType = 0;
    intel->SetPedDecisionMakerType(9); // goes to in-group
    CHECK(intel->m_iDecisionMakerTypeInGroup == 9);
    CHECK(intel->m_iDecisionMakerType == 0);

    // ranges
    intel->SetHearingRange(10.0f);
    intel->SetSeeingRange(10.0f);
    CHECK(intel->IsInHearingRange({3, 4, 0}));
    CHECK(!intel->IsInHearingRange({30, 0, 0}));
    CHECK(intel->IsInSeeingRange(CVector{0, 5, 0}));   // in front (+y)
    CHECK(!intel->IsInSeeingRange(CVector{0, -5, 0})); // behind
    CHECK(!intel->IsInSeeingRange(CVector{0, 10, 0})); // strict <
    // entity version: radius 1, dist 10 -> 100-1 <= 100
    alignas(16) static uint8 entityStorage[0x100];
    std::memset(entityStorage, 0, sizeof(entityStorage));
    at<int16>(entityStorage, 0x32) = 5;
    at<void*>(modelInfo, 0x30) = colModel;
    at<float>(colModel, 0x24) = 1.0f;
    stub_ModelInfos[5] = modelInfo;
    at<CVector>(entityStorage, 0x8) = {0, 10, 0};
    CHECK(intel->IsInSeeingRange(
        reinterpret_cast<CEntity*>(entityStorage)));

    // task getters
    FakeTask swim, duck, gun, hold;
    initTask(swim, 0x518);
    g_simplest = &swim;
    CHECK(intel->GetTaskSwim() == (void*)&swim);
    initTask(swim, 0x517);
    isPlayerResult = false;
    CHECK(intel->GetTaskJetPack() == nullptr);
    isPlayerResult = true;
    CHECK(intel->GetTaskJetPack() == (void*)&swim);
    goToResult = true;
    at<int32>(&swim, 0x10) = 6;
    CHECK(intel->GetMoveStateFromGoToTask() == 6);
    goToResult = false;
    CHECK(intel->GetMoveStateFromGoToTask() == 1);
    CHECK(intel->IsPedGoingSomewhereOnFoot() == false);
    initTask(duck, 0x19F);
    g_secondary[1] = &duck;
    CHECK(intel->GetTaskDuck(true) == (void*)&duck);
    initTask(gun, 0x3F9);
    g_secondary[0] = &gun;
    CHECK(intel->GetTaskUseGun() == (void*)&gun);
    initTask(hold, 0x134);
    g_simplest = &hold;
    g_secondary[4] = nullptr;
    CHECK(intel->GetTaskHold(false) == (void*)&hold);
    CHECK(intel->GetTaskHold(true) == nullptr);
    FakeTask byType;
    initTask(byType, 0x999);
    g_findByType[1] = &byType;
    CHECK(intel->FindTaskByType(0x999) == (void*)&byType);
    g_findByType[1] = nullptr;

    // duck secondary: already ducking type 4 = no-op
    at<uint8>(&duck, 0x34) = 4;
    int before = setSecondaryCount;
    intel->SetTaskDuckSecondary(100);
    CHECK(setSecondaryCount == before);
    at<uint8>(&duck, 0x34) = 0;
    intel->SetTaskDuckSecondary(100);
    CHECK(g_secondary[1] == &newTaskStorage);
    CHECK(clearAnimCount == 1); // gun present
    CHECK(slot48Count == 1);
    intel->ClearTaskDuckSecondary();
    CHECK(abortableCount == 1);
    CHECK(lastMoveState == 1); // no player data

    // acquaintance
    at<int32>(pedStorage, 0x63C + 0) = 1 << 3; // respect type 3
    at<int32>(pedStorage, 0x63C + 4) = 1 << 4; // like type 4
    at<int32>(pedStorage, 0x63C + 12) = 1 << 5; // dislike type 5
    CPed* ped2 = fakePed(ped2Storage, 3);
    at<void*>(pedStorage, 0x538) = intel; // fakePed reset matrix only
    CHECK(intel->Respects(*ped2));
    CHECK(intel->IsFriendlyWith(*ped2));
    at<int32>(ped2Storage, 0x720) = 5;
    CHECK(intel->IsThreatenedBy(*ped2));
    CHECK(!intel->Respects(*ped2));
    // respected friend in scanner
    at<int32>(ped2Storage, 0x720) = 3;
    at<CVector>(ped2Storage, 0x8) = {1, 0, 0};
    at<void*>(ped2Storage, 0x18) = nullptr;
    at<void*>(intel, 0x228) = ped2Storage;
    intel->m_iMaxNumFriendsToInform = 1;
    CHECK(intel->FindRespectedFriendInInformRange());
    at<CVector>(ped2Storage, 0x8) = {100, 0, 0};
    CHECK(!intel->FindRespectedFriendInInformRange());
    at<void*>(intel, 0x228) = nullptr;

    // CanSeeEntityWithLights
    at<uint8>(ped2Storage, 0x5A) = 3;
    isPlayerResult = true;
    lightingResult = 0.25f;
    at<CVector>(ped2Storage, 0x8) = {0, 20, 0};
    float seen = intel->CanSeeEntityWithLights(
        reinterpret_cast<CEntity*>(ped2Storage), false);
    CHECK(seen < 0.0f); // close + dim: negative quirk value
    lightingResult = 1.0f;
    CHECK_F(intel->CanSeeEntityWithLights(
                reinterpret_cast<CEntity*>(ped2Storage), false),
            0.3f);
    at<uint8>(ped2Storage, 0x5A) = 2;
    CHECK_F(intel->CanSeeEntityWithLights(
                reinterpret_cast<CEntity*>(ped2Storage), false),
            0.3f);

    // interesting entities
    CEntity* e1 = reinterpret_cast<CEntity*>(entityStorage);
    CEntity* e2 = reinterpret_cast<CEntity*>(ped2Storage);
    intel->AddInterestingEntity(e1);
    intel->AddInterestingEntity(e2);
    CHECK(intel->HasInterestingEntites() == 1);
    CHECK(intel->IsInterestingEntity(e1) == 1);
    CHECK(intel->m_pInterestingEntities[0] == e2);
    CHECK(intel->m_pInterestingEntities[1] == e1);
    CHECK(intel->RemoveInterestingEntity(e1) == 1);
    CHECK(intel->m_pInterestingEntities[1] == nullptr);
    intel->RemoveAllInterestingEntities();
    CHECK(intel->HasInterestingEntites() == 0);

    // record event
    intel->RecordEventForScript(32, 100);
    CHECK(intel->m_iHighestPriorityEventType == 0);
    intel->RecordEventForScript(5, 10);
    CHECK(intel->m_iHighestPriorityEventType == 5);
    intel->RecordEventForScript(6, 5);
    CHECK(intel->m_iHighestPriorityEventType == 5);
    intel->RecordEventForScript(0, 1);
    CHECK(intel->m_iHighestPriorityEventType == 0);
    CHECK(intel->IsRespondingToEvent(7));

    // effect in use
    intel->SetEffectInUse(reinterpret_cast<C2dEffect*>(entityStorage));
    CHECK(intel->GetEffectInUse() ==
          reinterpret_cast<C2dEffect*>(entityStorage));

    // car door chain
    FakeTask door1, door2;
    initTask(door1, 0x111);
    initTask(door2, 0x320);
    at<void*>(&door1, 0x8) = &door2;
    g_simplest = &door1;
    CHECK(intel->IsPedGoingForCarDoor());
    at<void*>(&door1, 0x8) = nullptr;
    CHECK(!intel->IsPedGoingForCarDoor());

    // in a car
    FakeTask enter;
    initTask(enter, 0x2BC);
    at<void*>(&enter, 0x18) = entityStorage;
    g_findActive[0x2BC] = &enter;
    CHECK(intel->IsInACarOrEnteringOne() ==
          reinterpret_cast<CVehicle*>(entityStorage));
    g_findActive[0x2BC] = nullptr;
    CHECK(intel->IsInACarOrEnteringOne() == nullptr);

    // parachute
    at<int8>(pedStorage, 0x8DC) = 0;
    at<int32>(pedStorage, 0x730) = 46;
    alignas(16) static uint8 assocStorage[0x40];
    alignas(16) static uint8 hierStorage[0x40];
    std::memset(assocStorage, 0, sizeof(assocStorage));
    std::memset(hierStorage, 0, sizeof(hierStorage));
    at<void*>(assocStorage, 0x28) = hierStorage;
    at<int32>(hierStorage, 0x14) = 1;
    std::strcpy(reinterpret_cast<char*>(stub_AnimBlocks + 0x20),
                "parachute");
    firstAssoc = assocStorage;
    CHECK(intel->GetUsingParachute());
    at<uint8>(pedStorage, 0x584) = 1; // standing
    CHECK(!intel->GetUsingParachute());
    at<uint8>(pedStorage, 0x584) = 0;

    // stealth kill
    at<int32>(ped2Storage, 0x720) = 3;
    at<float>(ped2Storage, 0x6AC) = 100.0f;
    alignas(16) static uint8 matrix2Storage[0x50];
    std::memset(matrix2Storage, 0, sizeof(matrix2Storage));
    at<float>(matrix2Storage, 0x14) = 1.0f; // forward +y
    at<CVector>(matrix2Storage, 0x30) = {0, 2, 0};
    at<void*>(ped2Storage, 0x18) = matrix2Storage;
    at<CVector>(matrixStorage, 0x30) = {0, 0, 0};
    bonePos = {0, 2, 1};
    CHECK(intel->TestForStealthKill(ped2, false));
    at<CVector>(matrix2Storage, 0x30) = {0, 10, 0};
    CHECK(!intel->TestForStealthKill(ped2, false));
    CHECK(intel->TestForStealthKill(ped2, true)); // checkOnly early

    // static counter: not go-to resets
    goToResult = false;
    g_simplest = &door1;
    intel->m_iStaticCounter = 9;
    intel->m_iNumFramesWithoutCollision = 3;
    intel->ProcessStaticCounter();
    CHECK(intel->m_iStaticCounter == 0);
    CHECK(intel->m_iNumFramesWithoutCollision == 4);

    // ClearTasks secondary skips slot 3
    FakeTask sec;
    initTask(sec, 0x111);
    for (int i = 0; i < 6; i++)
        g_secondary[i] = &sec;
    abortableCount = 0;
    abortableResult = true;
    intel->ClearTasks(false, true);
    CHECK(abortableCount == 5);
    CHECK(g_secondary[3] == &sec);
    CHECK(g_secondary[0] == nullptr);

    // FlushImmediately default task (wander)
    isPlayerResult = false;
    at<uint8>(pedStorage, 0x548) = 1;
    for (int i = 0; i < 6; i++)
        g_secondary[i] = nullptr;
    at<void*>(intel, 0x20) = nullptr;
    setTaskCount = 0;
    intel->FlushImmediately(true);
    CHECK(setTaskCount == 1);
    CHECK(lastSetSlot == 4);
    CHECK(lastSetTask == &wanderTask);

    // Save: count quirk (slot +0x8 null adds 2)
    for (int i = 0; i < 5; i++)
        at<void*>(intel, 0x8 + i * 8) = nullptr;
    for (int i = 0; i < 16; i++)
        at<void*>(intel, 0xE0 + i * 8) = nullptr;
    savedInts.clear();
    intel->Save();
    CHECK(savedInts.size() == 1 + 5 + 16);
    CHECK(savedInts[0] == 2);
    CHECK(savedInts[1] == -1);
    // Load: only slots 3/4 installed
    FakeTask created;
    initTask(created, 0x222);
    createTaskResult = &created;
    loadInts = {5, 10, 11, 12, 13, 14};
    for (int i = 0; i < 16; i++)
        loadInts.push_back(-1);
    loadPos = 0;
    setTaskCount = 0;
    intel->Load();
    CHECK(setTaskCount == 2);
    CHECK(lastSetSlot == 4);

    // Process smoke
    intel->Process();
    intel->ProcessFirst();
    intel->ProcessAfterProcCol();
    intel->ProcessAfterPreRender();
    intel->ProcessEventHandler();
    intel->FlushIntelligence();
    CHECK(at<float>(intel->m_eventScanner, 0xE0) == 25.0f);

    // LookAtInterestingEntities
    intel->AddInterestingEntity(e1);
    objectsFound[0] = e1;
    objectsCount = 1;
    // rand gate == 50 is probabilistic; just exercise path
    for (int i = 0; i < 200 && lookAtCount == 0; i++)
        intel->LookAtInterestingEntities();
    CHECK(lookAtCount > 0);
    intel->RemoveAllInterestingEntities();

    // operator new/delete pool
    alignas(16) static uint8 poolObjects[0x440 * 4];
    static uint8 poolFlags[4] = {0x80, 0x80, 0x00, 0x80};
    intelPool = {poolObjects, poolFlags, 4, 0};
    void* p1 = CPedIntelligence::operator new(0x440);
    CHECK(p1 == poolObjects + 0x440);
    CHECK((poolFlags[1] & 0x80) == 0);
    void* p2 = CPedIntelligence::operator new(0x440, (3 << 8) | 5);
    CHECK(p2 == poolObjects + 3 * 0x440);
    CHECK((poolFlags[3] & 0x7F) == 5);
    CPedIntelligence::operator delete(p1);
    CHECK((poolFlags[1] & 0x80) != 0);
    CPedIntelligence::operator delete(p2, 0);
    CHECK((poolFlags[3] & 0x80) != 0);

    // SortAndStagger with one ped
    alignas(16) static uint8 poolPed[0x9C8];
    std::memset(poolPed, 0, sizeof(poolPed));
    at<void*>(poolPed, 0x538) = intel;
    static uint8 pedFlags[1] = {0};
    pedPool = {poolPed, pedFlags, 1, 0};
    intel->SortAndStaggerAllPedsEventScannerTimers();
    CHECK(at<uint32>(intel, 0x2D4) == 1000);
    CHECK(at<uint8>(intel, 0x2DC) == 1);

    // dtor cleans scanner refs
    at<void*>(intel, 0x228) = entityStorage;
    cleanUpCount = 0;
    intel->~CPedIntelligence();
    CHECK(cleanUpCount >= 1);

    if (failures == 0)
        std::printf("test_ped_intelligence: all checks passed\n");
    return failures ? 1 : 0;
}
