// CPedIntelligence reimplementation from the arm64
// disassembly of the locked target build. Status: reversed,
// NOT verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI. Externals not yet reversed are
// asm-label free functions/variables carrying the original
// mangled name, so placeholder classes in other repo headers
// cannot collide with them. Fields of not-yet-reversed
// classes (CPed, CTask, CVehicle, ...) are reached by raw
// offset with the offset noted; names are from DWARF/Ped.h
// where those name them, otherwise BELUM TERBUKTI.
//
// CTask vtable slots used (TERAMATI): +0x8 deleting dtor,
// +0x10 Clone, +0x20 IsSimple (name INFERENSI), +0x28
// GetTaskType, +0x38 MakeAbortable(ped, priority, event)
// (name INFERENSI), +0x40 Save, +0x48 ProcessPed-ish called
// with (ped) after SetTaskSecondary (name BELUM TERBUKTI),
// +0x50 ProcessPed (name INFERENSI). CEvent slots: +0x10
// GetEventType, +0x58 GetSourceEntity (names INFERENSI).

#include "PedIntelligence.h"

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <strings.h>

#define EXT(ret, name, mangled, args) \
    extern ret name args __asm__(mangled)
#define EXTV(type, name, mangled) extern type name __asm__(mangled)

// ---- external functions ----
EXT(void*, ext_TaskMgrSimplest, "_ZNK12CTaskManager21GetSimplestActiveTaskEv",
    (const void*));
EXT(void*, ext_TaskMgrSecondary, "_ZNK12CTaskManager16GetTaskSecondaryEi",
    (const void*, int32));
EXT(void*, ext_TaskMgrSimplestTask, "_ZNK12CTaskManager15GetSimplestTaskEi",
    (const void*, int32));
EXT(void*, ext_TaskMgrActive, "_ZNK12CTaskManager13GetActiveTaskEv",
    (const void*));
EXT(void*, ext_TaskMgrFindByType, "_ZNK12CTaskManager14FindTaskByTypeEii",
    (const void*, int32, int32));
EXT(void*, ext_TaskMgrFindActiveByType,
    "_ZNK12CTaskManager20FindActiveTaskByTypeEi", (const void*, int32));
EXT(void, ext_TaskMgrSetTask, "_ZN12CTaskManager7SetTaskEP5CTaskib",
    (void*, void*, int32, bool));
EXT(void, ext_TaskMgrSetSecondary, "_ZN12CTaskManager16SetTaskSecondaryEP5CTaski",
    (void*, void*, int32));
EXT(void, ext_TaskMgrFlush, "_ZN12CTaskManager5FlushEv", (void*));
EXT(void, ext_TaskMgrFlushImm, "_ZN12CTaskManager16FlushImmediatelyEv",
    (void*));
EXT(void, ext_TaskMgrManage, "_ZN12CTaskManager11ManageTasksEv", (void*));
EXT(void, ext_TaskMgrCtor, "_ZN12CTaskManagerC1EP4CPed", (void*, CPed*));
EXT(void, ext_TaskMgrDtor, "_ZN12CTaskManagerD1Ev", (void*));
EXT(uint8, ext_TaskIsGoTo, "_ZN5CTask10IsGoToTaskEPKS_", (const void*));
EXT(void*, ext_TaskNew, "_ZN5CTasknwEm", (std::size_t));
EXT(void*, ext_TaskCreateTask, "_ZN5CTask10CreateTaskEv", ());
EXT(void, ext_EventHandlerCtor, "_ZN13CEventHandlerC1EP4CPed",
    (void*, CPed*));
EXT(void, ext_EventHandlerDtor, "_ZN13CEventHandlerD1Ev", (void*));
EXT(void, ext_EventHandlerHandle, "_ZN13CEventHandler12HandleEventsEv",
    (void*));
EXT(void, ext_EventHandlerFlushImm, "_ZN13CEventHandler16FlushImmediatelyEv",
    (void*));
EXT(bool, ext_HistoryIsResponding,
    "_ZNK20CEventHandlerHistory19IsRespondingToEventEi",
    (const void*, int32));
EXT(void*, ext_HistoryCurrentEvent,
    "_ZNK20CEventHandlerHistory15GetCurrentEventEv", (const void*));
EXT(void, ext_HistoryClearAll, "_ZN20CEventHandlerHistory14ClearAllEventsEv",
    (void*));
EXT(void, ext_EventGroupCtor, "_ZN11CEventGroupC1EP4CPed", (void*, CPed*));
EXT(void, ext_EventGroupDtor, "_ZN11CEventGroupD1Ev", (void*));
EXT(void*, ext_EventGroupAdd, "_ZN11CEventGroup3AddER6CEventb",
    (void*, void*, bool));
EXT(void, ext_EventGroupFlush, "_ZN11CEventGroup5FlushEb", (void*, bool));
EXT(bool, ext_EventGroupHasScriptCmd,
    "_ZNK11CEventGroup26HasScriptCommandOfTaskTypeEi", (const void*, int32));
EXT(void, ext_EventScriptCmdCtor, "_ZN19CEventScriptCommandC1EiP5CTaskb",
    (void*, int32, void*, bool));
EXT(void, ext_EventScriptCmdDtor, "_ZN19CEventScriptCommandD1Ev", (void*));
EXT(bool, ext_PedIsPlayer, "_ZNK4CPed8IsPlayerEv", (const CPed*));
EXT(bool, ext_PedIsAlive, "_ZNK4CPed7IsAliveEv", (const CPed*));
EXT(void, ext_PedSetMoveState, "_ZN4CPed12SetMoveStateE10eMoveState",
    (CPed*, int32));
EXT(void, ext_PedGetBonePosition, "_ZN4CPed15GetBonePositionER5RwV3djb",
    (CPed*, CVector&, uint32, uint8));
EXT(float, ext_PhysicalLighting, "_ZNK9CPhysical16GetLightingTotalEv",
    (const void*));
EXT(void, ext_EntityCleanUp, "_ZN7CEntity19CleanUpOldReferenceEPPS_",
    (CEntity*, CEntity**));
EXT(void, ext_EntityRegister, "_ZN7CEntity17RegisterReferenceEPPS_",
    (CEntity*, CEntity**));
EXT(bool, ext_EntityOnScreen, "_ZN7CEntity13GetIsOnScreenEv", (CEntity*));
EXT(void, ext_EntityUpdateRwFrame, "_ZN7CEntity13UpdateRwFrameEv", (CEntity*));
EXT(void, ext_MatrixUpdateRw, "_ZNK7CMatrix14UpdateRwMatrixEP11RwMatrixTag",
    (const void*, void*));
EXT(void, ext_TransformUpdateRw,
    "_ZNK16CSimpleTransform14UpdateRwMatrixEP11RwMatrixTag",
    (const void*, void*));
EXT(int32, ext_Acquaintances, "_ZNK13CAcquaintance16GetAcquaintancesEi",
    (const void*, int32));
EXT(int32, ext_PedFlag, "_ZN8CPedType10GetPedFlagEi", (int32));
EXT(void*, ext_GetPedsGroup, "_ZN10CPedGroups12GetPedsGroupEPK4CPed",
    (const CPed*));
EXT(void, ext_GroupSetScriptCmd,
    "_ZN21CPedGroupIntelligence20SetScriptCommandTaskEP4CPedRK5CTask",
    (void*, CPed*, const void*));
EXT(void, ext_GroupComputeDefault,
    "_ZN21CPedGroupIntelligence19ComputeDefaultTasksEP4CPed",
    (void*, CPed*));
EXT(void*, ext_RelationshipRecorder, "_Z29GetPlayerRelationshipRecorderv",
    ());
EXT(void, ext_ClearRelationship,
    "_ZN27CPlayerRelationshipRecorder27ClearRelationshipWithPlayerEPK4CPed",
    (void*, const CPed*));
EXT(void, ext_RecordRelationship,
    "_ZN27CPlayerRelationshipRecorder28RecordRelationshipWithPlayerEPK4CPed",
    (void*, const CPed*));
EXT(void, ext_ScriptedRecordProcess, "_ZN22CPedScriptedTaskRecord7ProcessEv",
    ());
EXT(void, ext_DuckCtor, "_ZN15CTaskSimpleDuckC1Ehts",
    (void*, uint8, uint16, int16));
EXT(void, ext_UseGunClearAnim, "_ZN17CTaskSimpleUseGun9ClearAnimEP4CPed",
    (void*, CPed*));
EXT(void, ext_StandStillCtor, "_ZN21CTaskSimpleStandStillC1Eibbf",
    (void*, int32, bool, bool, float));
EXT(void, ext_CarDriveCtor,
    "_ZN19CTaskSimpleCarDriveC1EP8CVehicleP28CTaskUtilityLineUpPedWithCarb",
    (void*, void*, void*, bool));
EXT(void, ext_PlayerOnFootCtor, "_ZN23CTaskSimplePlayerOnFootC1Ev", (void*));
EXT(void*, ext_WanderTask, "_ZN18CTaskComplexWander22GetWanderTaskByPedTypeERK4CPed",
    (const CPed&));
EXT(void*, ext_AnimFirstAssoc, "_Z35RpAnimBlendClumpGetFirstAssociationP7RpClumpj",
    (void*, uint32));
EXT(void*, ext_AnimNextAssoc, "_Z29RpAnimBlendGetNextAssociationP21CAnimBlendAssociation",
    (void*));
EXT(void, ext_LoadMonitorStart, "_ZN12CLoadMonitor10StartTimerE9ELoadType",
    (void*, int32));
EXT(void, ext_LoadMonitorEnd, "_ZN12CLoadMonitor8EndTimerE9ELoadType",
    (void*, int32));
EXT(bool, ext_StuckTest, "_ZN16CPedStuckChecker12TestPedStuckEP4CPedP11CEventGroup",
    (void*, CPed*, void*));
EXT(void, ext_CollisionScan,
    "_ZN22CCollisionEventScanner22ScanForCollisionEventsER4CPedP11CEventGroup",
    (void*, CPed&, void*));
EXT(void, ext_VehicleScan, "_ZN15CVehicleScanner22ScanForVehiclesInRangeERK4CPed",
    (void*, const CPed&));
EXT(void, ext_EntityScan, "_ZN14CEntityScanner22ScanForEntitiesInRangeEiRK4CPed",
    (void*, int32, const CPed&));
EXT(void, ext_EventScan, "_ZN13CEventScanner13ScanForEventsER4CPed",
    (void*, CPed&));
EXT(uint8, ext_IKIsLooking, "_ZN16IKChainManager_c9IsLookingEP4CPed",
    (void*, CPed*));
EXT(void, ext_FindObjectsInRange,
    "_ZN6CWorld18FindObjectsInRangeERK7CVectorfbPssPP7CEntitybbbbb",
    (const CVector&, float, bool, int16*, int16, CEntity**, bool, bool,
     bool, bool, bool));
EXT(void, ext_IKLookAt,
    "_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih",
    (void*, char*, CPed*, CEntity*, int32, int32, CVector*, uint8, float,
     int32, int32, uint8));
EXT(void*, ext_AnimHierarchy, "_Z29GetAnimHierarchyFromSkinClumpP7RpClump",
    (void*));
EXT(int32, ext_HAnimIDGetIndex, "_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi",
    (void*, int32));
EXT(void*, ext_HAnimMatrixArray, "_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy",
    (void*));
EXT(void*, ext_RwV3dTransformPoint, "_Z19RwV3dTransformPointP5RwV3dPKS_PK11RwMatrixTag",
    (CVector*, const CVector*, const void*));
EXT(void*, ext_RwMatrixUpdate, "_Z14RwMatrixUpdateP11RwMatrixTag", (void*));
EXT(void, ext_FxSetMatrix, "_ZN10FxSystem_c9SetMatrixEP11RwMatrixTag",
    (void*, void*));
EXT(void, ext_BikeFixHands, "_ZN5CBike14FixHandsToBarsEP4CPed",
    (void*, CPed*));
EXT(void, ext_SaveData, "_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi",
    (void*, int32));
EXT(void, ext_LoadData, "_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi",
    (void*, int32));
EXT(int32, ext_GetPedRef, "_ZN6CPools9GetPedRefEP4CPed", (CPed*));
EXT(void, ext_GivePedScriptedTask,
    "_ZN14CRunningScript19GivePedScriptedTaskEiP5CTaski",
    (void*, int32, void*, int32));

// ---- external variables ----
EXTV(float, ext_LIGHT_AI_LEVEL_MAX, "LIGHT_AI_LEVEL_MAX");
EXTV(float, ext_LIGHT_AI_SCALE_RANGE, "LIGHT_AI_SCALE_RANGE");
EXTV(float, ext_LIGHT_AI_SCALE_RANGE2, "LIGHT_AI_SCALE_RANGE2");
EXTV(float, ext_STEALTH_KILL_RANGE, "STEALTH_KILL_RANGE");
EXTV(uint8, ext_UseDataFence, "UseDataFence");
EXTV(uint16, ext_DataFence, "DataFence");
EXTV(int32, ext_currentSaveFenceCount, "currentSaveFenceCount");
EXTV(CPed*, ext_loadingPed, "loadingPed");
EXTV(void*, ext_missionScript, "missionScript");
EXTV(uint8, ext_g_LoadMonitor[], "g_LoadMonitor");
EXTV(void*, ext_g_ikChainMan, "g_ikChainMan");
EXTV(uint32, ext_TimeMs, "_ZN6CTimer22m_snTimeInMillisecondsE");
EXTV(float, ext_SearchDistance, "_ZN20CPedAttractorManager18ms_fSearchDistanceE");
EXTV(int32, ext_AcquaintanceScanPeriod,
     "_ZN23CPedAcquaintanceScanner26ms_iAcquaintanceScanPeriodE");
EXTV(void*, ext_ModelInfoPtrs[], "_ZN10CModelInfo16ms_modelInfoPtrsE");
EXTV(uint8, ext_AnimBlocks[], "_ZN12CAnimManager14ms_aAnimBlocksE");
EXTV(void*, ext_PedPool, "_ZN6CPools11ms_pPedPoolE");
EXTV(void*, ext_PedIntelligencePool, "_ZN6CPools23ms_pPedIntelligencePoolE");
EXTV(void*, ext_vtable_VehicleScanner[], "_ZTV15CVehicleScanner");
EXTV(void*, ext_vtable_PedScanner[], "_ZTV11CPedScanner");
EXTV(void*, ext_vtable_EntityScanner[], "_ZTV14CEntityScanner");
EXTV(void*, ext_vtable_CarDriveTimed[], "_ZTV24CTaskSimpleCarDriveTimed");

const float CPedIntelligence::ms_fSenseRange = 15.0f;
const float CPedIntelligence::ms_fSenseRangeOfMissionPeds = 30.0f;
const float CPedIntelligence::ms_fSenseRangeOfGangPeds = 40.0f;
const float CPedIntelligence::ms_fFollowNodeThresholdDistance = 30.0f;
int32 CPedIntelligence::ms_iDesiredMoveState = 6;
const int32 CPedIntelligence::ms_iStaticCounterStuckCount = 30;
const uint32 CPedIntelligence::ms_iNumCollisionFramesTolerance = 4;
const float CPedIntelligence::ms_iStaticCountColPosToleranceSqr = 0.0625f;

namespace {

template <typename T>
T& fieldAt(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + offset);
}
template <typename T>
const T& fieldAt(const void* base, std::size_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + offset);
}

// CPlaceable position (TERAMATI pattern): matrix (+0x18)
// translation at +0x30, else simple transform at +0x8.
CVector entityPos(const void* entity) {
    const void* mat = fieldAt<const void*>(entity, 0x18);
    const uint8* p = mat ? static_cast<const uint8*>(mat) + 0x30
                         : static_cast<const uint8*>(entity) + 0x8;
    return *reinterpret_cast<const CVector*>(p);
}
// Matrix forward column (xy, yy, zy) at +0x10; the original
// dereferences the matrix without a null check here.
CVector entityForward(const void* entity) {
    const uint8* mat = fieldAt<const uint8*>(entity, 0x18);
    return *reinterpret_cast<const CVector*>(mat + 0x10);
}
float distSqr(const CVector& a, const CVector& b) {
    float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}
float dot(const CVector& a, const CVector& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

using VFn = void* (*)(void*);
void* vcall(void* obj, std::size_t slot) {
    void** vtable = fieldAt<void**>(obj, 0);
    return reinterpret_cast<VFn>(vtable[slot / 8])(obj);
}
int32 taskType(void* task) {
    void** vtable = fieldAt<void**>(task, 0);
    return reinterpret_cast<int32 (*)(void*)>(vtable[0x28 / 8])(task);
}
bool taskIsSimple(void* task) {
    void** vtable = fieldAt<void**>(task, 0);
    return reinterpret_cast<bool (*)(void*)>(vtable[0x20 / 8])(task);
}
bool taskProcessPed(void* task, CPed* ped) {
    void** vtable = fieldAt<void**>(task, 0);
    return reinterpret_cast<bool (*)(void*, CPed*)>(vtable[0x50 / 8])(
        task, ped);
}
void taskSlot48(void* task, CPed* ped) {
    void** vtable = fieldAt<void**>(task, 0);
    reinterpret_cast<void (*)(void*, CPed*)>(vtable[0x48 / 8])(task, ped);
}
bool taskMakeAbortable(void* task, CPed* ped, int32 priority) {
    void** vtable = fieldAt<void**>(task, 0);
    return reinterpret_cast<bool (*)(void*, CPed*, int32, void*)>(
        vtable[0x38 / 8])(task, ped, priority, nullptr);
}

// Secondary-task getter pattern of the original: repeated
// GetTaskSecondary calls, type check via vtable +0x28.
void* secondaryOfType(const void* taskMgr, int32 slot, int32 type) {
    void* task = ext_TaskMgrSecondary(taskMgr, slot);
    if (!task)
        return nullptr;
    task = ext_TaskMgrSecondary(taskMgr, slot);
    if (taskType(task) != type)
        return nullptr;
    return ext_TaskMgrSecondary(taskMgr, slot);
}
void* simplestOfType(const void* taskMgr, int32 type) {
    void* task = ext_TaskMgrSimplest(taskMgr);
    if (!task || taskType(task) != type)
        return nullptr;
    return task;
}

void cleanUpRef(CEntity** slot) {
    if (*slot) {
        ext_EntityCleanUp(*slot, slot);
        *slot = nullptr;
    }
}
void clearScannerRefs(uint8* scanner) {
    // CEntityScanner dtor body inlined: entities[16] at +0x10,
    // one more reference at +0x90 (TERAMATI).
    for (int32 i = 0; i < 16; i++)
        cleanUpRef(reinterpret_cast<CEntity**>(scanner + 0x10 + i * 8));
    cleanUpRef(reinterpret_cast<CEntity**>(scanner + 0x90));
}

// Save/Load helpers: the original inlines a fenced
// SaveData<T>/LoadData<T> (malloc copy on save).
void saveFence() {
    if (!ext_UseDataFence)
        return;
    uint8 use = ext_UseDataFence;
    uint16 fence = static_cast<uint16>(ext_currentSaveFenceCount +
                                       ext_DataFence);
    ext_currentSaveFenceCount++;
    ext_UseDataFence = 0;
    void* buf = std::malloc(2);
    *static_cast<uint16*>(buf) = fence;
    ext_SaveData(buf, 2);
    std::free(buf);
    ext_UseDataFence = use;
}
void saveInt32(int32 value) {
    saveFence();
    void* buf = std::malloc(4);
    *static_cast<int32*>(buf) = value;
    ext_SaveData(buf, 4);
    std::free(buf);
}
int32 loadInt32() {
    if (ext_UseDataFence) {
        uint8 use = ext_UseDataFence;
        uint16 fence;
        ext_UseDataFence = 0;
        ext_LoadData(&fence, 2);
        ext_UseDataFence = use;
    }
    int32 value;
    ext_LoadData(&value, 4);
    return value;
}

} // namespace

// 0x577574 — primary tasks are the 5 slots at +0x8..+0x28
// (taskManager+0x0..+0x20); events the 16 slots at
// +0xE0..+0x158 (eventGroup+0x18..). Quirk TERAMATI: the
// saved count is non-null slots + 2 when slot +0x8 is null.
void CPedIntelligence::Save() {
    int32 count = 0;
    for (int32 i = 0; i < 5; i++)
        if (fieldAt<void*>(this, 0x8 + i * 8))
            count++;
    if (!fieldAt<void*>(this, 0x8))
        count += 2;
    saveInt32(count);
    if (count) {
        for (int32 i = 0; i < 5; i++) {
            void* task = fieldAt<void*>(this, 0x8 + i * 8);
            if (task) {
                saveInt32(taskType(task));
                vcall(task, 0x40); // CTask::Save
            } else {
                saveInt32(-1);
            }
        }
    }
    for (int32 i = 0; i < 16; i++) {
        void* event = fieldAt<void*>(this, 0xE0 + i * 8);
        if (event) {
            void** vtable = fieldAt<void**>(event, 0);
            int32 type = reinterpret_cast<int32 (*)(void*)>(
                vtable[0x10 / 8])(event);
            saveInt32(type);
            if (type == 0x20) // script command: save its task
                vcall(fieldAt<void*>(event, 0x18), 0x40);
        } else {
            saveInt32(-1);
        }
    }
}

// 0x5778B0 — quirk TERAMATI: created primary tasks are only
// installed for slots 3 and 4; slots 0-2 are created (and
// their data consumed) but never set.
void CPedIntelligence::Load() {
    int32 count = loadInt32();
    if (count) {
        for (int32 i = 0; i < 5; i++) {
            int32 type = loadInt32();
            if (type == -1)
                continue;
            void* task = ext_TaskCreateTask();
            ext_GetPedRef(ext_loadingPed); // result unused
            if (!task)
                continue;
            if (i == 3) {
                ext_TaskMgrSetTask(m_taskManager, task, 3, false);
                // Original then reads slot 4's type next.
                type = loadInt32();
                if (type == -1)
                    break;
                task = ext_TaskCreateTask();
                ext_GetPedRef(ext_loadingPed);
                if (!task)
                    break;
                ext_TaskMgrSetTask(m_taskManager, task, 4, false);
                break;
            }
            if (i == 4) {
                ext_TaskMgrSetTask(m_taskManager, task, 4, false);
                break;
            }
        }
    }
    for (int32 i = 0; i < 16; i++) {
        int32 type = loadInt32();
        if (type == 0x20) {
            void* task = ext_TaskCreateTask();
            int32 ref = ext_GetPedRef(ext_loadingPed);
            ext_GivePedScriptedTask(ext_missionScript, ref, task, 0x5CB);
        }
    }
}

// 0x5B5C4C
CTaskSimpleSwim* CPedIntelligence::GetTaskSwim() const {
    return static_cast<CTaskSimpleSwim*>(
        simplestOfType(m_taskManager, 0x518));
}
// 0x5B5C94 — player only.
CTaskSimpleJetPack* CPedIntelligence::GetTaskJetPack() const {
    if (!ext_PedIsPlayer(m_pPed))
        return nullptr;
    return static_cast<CTaskSimpleJetPack*>(
        simplestOfType(m_taskManager, 0x517));
}
// 0x5B5CEC
CTaskSimpleClimb* CPedIntelligence::GetTaskClimb() const {
    return static_cast<CTaskSimpleClimb*>(
        simplestOfType(m_taskManager, 0xFE));
}
// 0x5B779C — go-to task move state at task+0x10, else 1.
int32 CPedIntelligence::GetMoveStateFromGoToTask() const {
    void* task = ext_TaskMgrSimplest(m_taskManager);
    if (task && ext_TaskIsGoTo(task))
        return fieldAt<int32>(task, 0x10);
    return 1;
}

// 0x5B87DC — float "visibility" (name INFERENSI): the bool
// argument is unused (TERAMATI). Only a player ped gets the
// lighting falloff; everything else returns LIGHT_AI_LEVEL_MAX.
// The falloff can return a negative value (quirk).
float CPedIntelligence::CanSeeEntityWithLights(const CEntity* entity,
                                               bool) const {
    float max = ext_LIGHT_AI_LEVEL_MAX;
    if ((fieldAt<uint8>(entity, 0x5A) & 7) != 3 ||
        !ext_PedIsPlayer(reinterpret_cast<const CPed*>(entity)))
        return max;
    float light = ext_PhysicalLighting(entity);
    if (light > max)
        return max;
    float dist = std::sqrt(distSqr(entityPos(entity), entityPos(m_pPed)));
    float shifted = dist - 0.7f;
    float value = max * max * (shifted / ext_LIGHT_AI_SCALE_RANGE) -
                  light * light;
    if (value > 0.0f)
        return max;
    float value2 = max * max * (shifted / ext_LIGHT_AI_SCALE_RANGE2) -
                   value * value;
    if (value2 <= 0.0f)
        return 0.0f;
    return -value2;
}

// 0x5B8AE4 — pedScanner entities[16] at +0x228.
bool CPedIntelligence::FindRespectedFriendInInformRange() {
    int32 respect = ext_Acquaintances(
        static_cast<uint8*>(static_cast<void*>(m_pPed)) + 0x63C, 0);
    bool found = false;
    for (int32 i = 0; i < 16 && i < m_iMaxNumFriendsToInform; i++) {
        void* other = fieldAt<void*>(this, 0x228 + i * 8);
        if (!other)
            continue;
        if (!(ext_PedFlag(fieldAt<int32>(other, 0x720)) & respect))
            continue;
        if (distSqr(entityPos(m_pPed), entityPos(other)) <
            m_fMaxInformFriendDistance * m_fMaxInformFriendDistance)
            found = true;
    }
    return found;
}
// 0x5B8BEC
bool CPedIntelligence::Respects(const CPed& ped) const {
    int32 respect = ext_Acquaintances(
        static_cast<const uint8*>(static_cast<const void*>(m_pPed)) + 0x63C,
        0);
    return (ext_PedFlag(fieldAt<int32>(&ped, 0x720)) & respect) != 0;
}

// 0x5BA338 — type 7 also resets max-friends/inform distance
// to 15/15.0 (the 64-bit store at +0x170).
void CPedIntelligence::SetPedDecisionMakerType(int32 type) {
    if (!m_iDecisionMakerType) {
        m_iDecisionMakerTypeInGroup = type;
    } else if (!type) {
        m_iDecisionMakerTypeInGroup = m_iDecisionMakerType;
        m_iDecisionMakerType = 0;
    } else {
        m_iDecisionMakerType = type;
        if (type == 7) {
            m_iMaxNumFriendsToInform = 15;
            // TERAMATI 0x5BA350: qword 0x40A00000_0000000F at
            // +0x170 => friends=15, distance=5.0f (not 15).
            m_fMaxInformFriendDistance = 5.0f;
        }
    }
}
// 0x5BC444 — slot order 4, 3, 1, 2 (TERAMATI).
CTask* CPedIntelligence::FindTaskByType(int32 type) const {
    void* task = ext_TaskMgrFindByType(m_taskManager, 4, type);
    if (!task)
        task = ext_TaskMgrFindByType(m_taskManager, 3, type);
    if (!task)
        task = ext_TaskMgrFindByType(m_taskManager, 1, type);
    if (!task)
        task = ext_TaskMgrFindByType(m_taskManager, 2, type);
    return static_cast<CTask*>(task);
}

// 0x5BC510 — sub-object ctors are external; scanner/mental/
// event-scanner fields are written inline exactly as the
// original (some bytes stay uninitialised: mentalState
// +0x1..+0x3/+0xD..+0x17/+0x19..+0x1F, stuckChecker
// +0x0..+0xB, m_vPedPositionAtFirstCollision — quirk).
CPedIntelligence::CPedIntelligence(CPed* ped) {
    m_pPed = ped;
    ext_TaskMgrCtor(m_taskManager, ped);
    ext_EventHandlerCtor(m_eventHandler, ped);
    ext_EventGroupCtor(m_eventGroup, ped);
    m_iDecisionMakerType = -1;
    m_iDecisionMakerTypeInGroup = -1;
    m_fHearingRange = 15.0f;
    m_fSeeingRange = 15.0f;
    m_iMaxNumFriendsToInform = 3;
    m_fMaxInformFriendDistance = 15.0f;
    m_fFollowNodeThresholdDistance = 30.0f;
    m_iNextEventResponseSequence = -1;
    m_iHighestPriorityEventType = 0;
    m_iHighestPriorityEventPriority = 0;
    // CVehicleScanner: memset +0x8..+0x97, count-ish +0xC = 16.
    std::memset(m_vehicleScanner + 0x8, 0, 0x90);
    fieldAt<void**>(m_vehicleScanner, 0) = &ext_vtable_VehicleScanner[2];
    fieldAt<int32>(m_vehicleScanner, 0xC) = 16;
    // CPedScanner likewise.
    std::memset(m_pedScanner + 0x8, 0, 0x90);
    fieldAt<void**>(m_pedScanner, 0) = &ext_vtable_PedScanner[2];
    fieldAt<int32>(m_pedScanner, 0xC) = 16;
    // CMentalState.
    m_mentalState[0x0] = 0;
    fieldAt<uint32>(m_mentalState, 0x4) = ext_TimeMs;
    fieldAt<uint32>(m_mentalState, 0x8) = 0;
    fieldAt<uint16>(m_mentalState, 0xC) = 0;
    m_mentalState[0xC] = 1;
    m_mentalState[0x18] = 0;
    // CEventScanner (Clear() writes inlined, plus timers).
    std::memset(m_eventScanner + 0x30, 0, 0xB0);
    fieldAt<uint32>(m_eventScanner, 0x4) = 0;
    fieldAt<uint16>(m_eventScanner, 0xC) = 0;
    fieldAt<uint16>(m_eventScanner, 0x18) = 0;
    fieldAt<uint32>(m_eventScanner, 0x10) = 0;
    m_eventScanner[0x20] = 1;
    fieldAt<uint16>(m_eventScanner, 0x2C) = 0;
    fieldAt<uint32>(m_eventScanner, 0x24) = 0;
    float searchSqr = ext_SearchDistance * ext_SearchDistance;
    for (int32 i = 0; i < 4; i++)
        fieldAt<float>(m_eventScanner, 0xE0 + i * 4) = 25.0f;
    fieldAt<float>(m_eventScanner, 0xF0) = searchSqr;
    fieldAt<float>(m_eventScanner, 0xF4) = 25.0f;
    fieldAt<float>(m_eventScanner, 0xF8) = 25.0f;
    fieldAt<float>(m_eventScanner, 0xFC) = searchSqr;
    fieldAt<float>(m_eventScanner, 0x100) = 25.0f;
    fieldAt<float>(m_eventScanner, 0x104) = 25.0f;
    fieldAt<uint32>(m_eventScanner, 0x108) = 0;
    fieldAt<uint16>(m_eventScanner, 0x110) = 0;
    fieldAt<uint16>(m_eventScanner, 0x114) = 1;
    m_eventScanner[0x116] = 0;
    fieldAt<uint32>(m_eventScanner, 0x118) = 0;
    fieldAt<uint16>(m_eventScanner, 0x120) = 0;
    fieldAt<uint32>(m_eventScanner, 0x124) = 0;
    fieldAt<uint16>(m_eventScanner, 0x12C) = 0;
    fieldAt<int32>(m_eventScanner, 0) =
        static_cast<int32>(ext_TimeMs) +
        static_cast<int32>((std::rand() & 0xFFFF) * 1.52587890625e-05f *
                           3000.0f);
    m_collisionEventScanner[0] = 0;
    fieldAt<uint64>(m_stuckChecker, 0xC) = 0; // covers +0x414
    m_iNumFramesWithoutCollision = 0;
    // Gang ped types 7..16 hear/see further.
    int32 pedType = fieldAt<int32>(ped, 0x720);
    if (pedType >= 7 && pedType <= 16) {
        m_fHearingRange = 40.0f;
        m_fSeeingRange = 40.0f;
    }
    m_pInterestingEntities[0] = nullptr;
    m_pInterestingEntities[1] = nullptr;
    m_pInterestingEntities[2] = nullptr;
}

// 0x5BC714
CPedIntelligence::~CPedIntelligence() {
    ext_ClearRelationship(ext_RelationshipRecorder(), m_pPed);
    fieldAt<void**>(m_pedScanner, 0) = &ext_vtable_EntityScanner[2];
    clearScannerRefs(m_pedScanner);
    fieldAt<void**>(m_vehicleScanner, 0) = &ext_vtable_EntityScanner[2];
    clearScannerRefs(m_vehicleScanner);
    ext_EventGroupDtor(m_eventGroup);
    ext_EventHandlerDtor(m_eventHandler);
    ext_TaskMgrDtor(m_taskManager);
}

// 0x5BC874
void CPedIntelligence::SetPedDecisionMakerTypeInGroup(int32 type) {
    m_iDecisionMakerTypeInGroup = type;
}
// 0x5BC87C
void CPedIntelligence::RestorePedDecisionMakerType() {
    if (!m_iDecisionMakerType)
        m_iDecisionMakerType = m_iDecisionMakerTypeInGroup;
}
// 0x5BC894
void CPedIntelligence::SetHearingRange(float range) {
    m_fHearingRange = range;
}
// 0x5BC89C
void CPedIntelligence::SetSeeingRange(float range) {
    m_fSeeingRange = range;
}
// 0x5BC8A4
bool CPedIntelligence::IsInHearingRange(const CVector& pos) const {
    return distSqr(pos, entityPos(m_pPed)) <
           m_fHearingRange * m_fHearingRange;
}
// 0x5BC8F8 — within range (strict) and in front (dot > 0).
bool CPedIntelligence::IsInSeeingRange(const CVector& pos) const {
    CVector delta = {pos.x - entityPos(m_pPed).x,
                     pos.y - entityPos(m_pPed).y,
                     pos.z - entityPos(m_pPed).z};
    if (dot(delta, delta) >= m_fSeeingRange * m_fSeeingRange)
        return false;
    return dot(delta, entityForward(m_pPed)) > 0.0f;
}
// 0x5BC978 — model bounding radius at colModel+0x24
// (modelInfo+0x30); range test is <= here (quirk vs above).
bool CPedIntelligence::IsInSeeingRange(CEntity* entity) const {
    int16 modelIndex = fieldAt<int16>(entity, 0x32);
    void* modelInfo = ext_ModelInfoPtrs[modelIndex];
    void* colModel = fieldAt<void*>(modelInfo, 0x30);
    float radius = fieldAt<float>(colModel, 0x24);
    CVector pos = entityPos(entity);
    CVector pedPos = entityPos(m_pPed);
    if (distSqr(pos, pedPos) - radius * radius >
        m_fSeeingRange * m_fSeeingRange)
        return false;
    CVector forward = entityForward(m_pPed);
    CVector point = {pos.x + forward.x * radius,
                     pos.y + forward.y * radius,
                     pos.z + forward.z * radius};
    CVector delta = {point.x - pedPos.x, point.y - pedPos.y,
                     point.z - pedPos.z};
    return dot(forward, delta) > 0.0f;
}
// 0x5BCA38 — history sub-object at eventHandler+0x8.
bool CPedIntelligence::IsRespondingToEvent(int32 type) const {
    return ext_HistoryIsResponding(m_eventHandler + 0x8, type);
}
// 0x5BCA40
void CPedIntelligence::AddTaskPhysResponse(CTask* task, bool force) {
    ext_TaskMgrSetTask(m_taskManager, task, 0, force);
}
// 0x5BCA50
void CPedIntelligence::AddTaskEventResponseTemp(CTask* task, bool force) {
    ext_TaskMgrSetTask(m_taskManager, task, 1, force);
}
// 0x5BCA60
void CPedIntelligence::AddTaskEventResponseNonTemp(CTask* task, bool force) {
    ext_TaskMgrSetTask(m_taskManager, task, 2, force);
}
// 0x5BCA70 — grouped non-player: script command via group,
// then the task is deleted (vtable +0x8); else event added.
void CPedIntelligence::AddTaskPrimaryMaybeInGroup(CTask* task, bool force) {
    void* group = ext_GetPedsGroup(m_pPed);
    if (group && !ext_PedIsPlayer(m_pPed)) {
        ext_GroupSetScriptCmd(static_cast<uint8*>(group) + 0x60, m_pPed,
                              task);
        vcall(task, 0x8);
        return;
    }
    alignas(16) uint8 event[0x28];
    ext_EventScriptCmdCtor(event, 3, task, force);
    ext_EventGroupAdd(m_eventGroup, event, false);
    ext_EventScriptCmdDtor(event);
}
// 0x5BCB20
CTaskSimpleFight* CPedIntelligence::GetTaskFighting() const {
    return static_cast<CTaskSimpleFight*>(
        secondaryOfType(m_taskManager, 0, 0x3F8));
}
// 0x5BCB80
CTaskSimpleUseGun* CPedIntelligence::GetTaskUseGun() const {
    return static_cast<CTaskSimpleUseGun*>(
        secondaryOfType(m_taskManager, 0, 0x3F9));
}
// 0x5BCBE0
CTaskSimpleThrowProjectile* CPedIntelligence::GetTaskThrow() const {
    return static_cast<CTaskSimpleThrowProjectile*>(
        secondaryOfType(m_taskManager, 0, 0x3FA));
}
// 0x5BCC40 — secondary slot 4 type 0x133, else (unless the
// bool is set) simplest active type 0x134/0x135.
CTaskSimpleHoldEntity* CPedIntelligence::GetTaskHold(bool secondaryOnly) const {
    void* task = secondaryOfType(m_taskManager, 4, 0x133);
    if (task)
        return static_cast<CTaskSimpleHoldEntity*>(task);
    if (secondaryOnly)
        return nullptr;
    task = ext_TaskMgrSimplest(m_taskManager);
    if (!task)
        return nullptr;
    int32 type = taskType(task);
    if (type == 0x134 || type == 0x135)
        return static_cast<CTaskSimpleHoldEntity*>(task);
    return nullptr;
}
// 0x5BCCF4
CTaskSimpleDuck* CPedIntelligence::GetTaskDuck(bool secondaryOnly) const {
    void* task = secondaryOfType(m_taskManager, 1, 0x19F);
    if (task)
        return static_cast<CTaskSimpleDuck*>(task);
    if (secondaryOnly)
        return nullptr;
    return static_cast<CTaskSimpleDuck*>(
        simplestOfType(m_taskManager, 0x19F));
}
// 0x5BCD8C
CTaskSimpleInAir* CPedIntelligence::GetTaskInAir() const {
    return static_cast<CTaskSimpleInAir*>(
        simplestOfType(m_taskManager, 0xF1));
}
// 0x5BCDCC — parachute weapon (46), not standing, not in
// water, and a "parachute" anim block association present.
bool CPedIntelligence::GetUsingParachute() const {
    int8 currentWeapon = fieldAt<int8>(m_pPed, 0x8DC);
    int32 weaponType =
        fieldAt<int32>(m_pPed, 0x730 + currentWeapon * 0x20);
    if (weaponType != 46)
        return false;
    if (fieldAt<uint8>(m_pPed, 0x584) & 1) // bIsStanding
        return false;
    if (fieldAt<uint8>(m_pPed, 0x65) & 1) // bIsInWater (bit 8)
        return false;
    void* assoc = ext_AnimFirstAssoc(fieldAt<void*>(m_pPed, 0x20), 0x10);
    while (assoc) {
        void* hierarchy = fieldAt<void*>(assoc, 0x28);
        int32 block = fieldAt<int32>(hierarchy, 0x14);
        const char* name =
            reinterpret_cast<const char*>(ext_AnimBlocks + block * 0x20);
        if (strcasecmp(name, "parachute") == 0)
            return true;
        assoc = ext_AnimNextAssoc(assoc);
    }
    return false;
}

// 0x5BCE70 — already ducking with control type 4 (task+0x34)
// is a no-op.
void CPedIntelligence::SetTaskDuckSecondary(uint16 duration) {
    void* duck = secondaryOfType(m_taskManager, 1, 0x19F);
    if (duck && fieldAt<uint8>(duck, 0x34) == 4)
        return;
    void* task = ext_TaskNew(0x38);
    ext_DuckCtor(task, 2, duration, -1);
    ext_TaskMgrSetSecondary(m_taskManager, task, 1);
    void* gun = GetTaskUseGun();
    if (gun)
        ext_UseGunClearAnim(gun, m_pPed);
    taskSlot48(ext_TaskMgrSecondary(m_taskManager, 1), m_pPed);
}
// 0x5BCFF8
void CPedIntelligence::ClearTaskDuckSecondary() {
    void* duck = ext_TaskMgrSecondary(m_taskManager, 1);
    if (!duck)
        return;
    taskMakeAbortable(ext_TaskMgrSecondary(m_taskManager, 1), m_pPed, 0);
    void* playerData = fieldAt<void*>(m_pPed, 0x540);
    if (playerData)
        fieldAt<float>(playerData, 0x20) = 0.0f; // m_moveBlendRatio
    else
        ext_PedSetMoveState(m_pPed, 1);
    void* gun = GetTaskUseGun();
    if (gun)
        ext_UseGunClearAnim(gun, m_pPed);
}

// 0x5BD0FC
void CPedIntelligence::ClearTasks(bool primary, bool secondary) {
    if (primary) {
        bool inVehicle = (fieldAt<uint8>(m_pPed, 0x585) & 1) &&
                         fieldAt<void*>(m_pPed, 0x708);
        void* task = nullptr;
        if (inVehicle) {
            if (!ext_EventGroupHasScriptCmd(m_eventGroup, 0x2C5)) {
                void* primaryTask = fieldAt<void*>(this, 0x28);
                if (taskType(primaryTask) == 0x2C5) {
                    task = ext_TaskNew(0x88);
                    ext_CarDriveCtor(task, fieldAt<void*>(m_pPed, 0x708),
                                     nullptr, false);
                    fieldAt<void**>(task, 0) =
                        &ext_vtable_CarDriveTimed[2];
                    std::memset(static_cast<uint8*>(task) + 0x74, 0, 0xE);
                } else {
                    task = ext_TaskNew(0x78);
                    ext_CarDriveCtor(task, fieldAt<void*>(m_pPed, 0x708),
                                     nullptr, false);
                }
            }
        } else if (!ext_EventGroupHasScriptCmd(m_eventGroup, 0xCB)) {
            task = ext_TaskNew(0x28);
            ext_StandStillCtor(task, 0, false, false, 8.0f);
        }
        if (task) {
            alignas(16) uint8 event[0x28];
            ext_EventScriptCmdCtor(event, 3, task, false);
            ext_EventGroupAdd(m_eventGroup, event, false);
            ext_EventScriptCmdDtor(event);
        }
        ext_EventHandlerHandle(m_eventHandler);
        ext_TaskMgrManage(m_taskManager);
        ext_ScriptedRecordProcess();
    }
    if (secondary) {
        // Slot 3 is skipped (quirk TERAMATI).
        for (int32 i = 0; i < 6; i++) {
            if (i == 3)
                continue;
            void* task = ext_TaskMgrSecondary(m_taskManager, i);
            if (!task)
                continue;
            if (taskMakeAbortable(task, m_pPed, 1))
                ext_TaskMgrSetSecondary(m_taskManager, nullptr, i);
            else
                taskMakeAbortable(task, m_pPed, 0);
        }
    }
}

// 0x5BD2D0 — clones of the group/hold/secondary-3 tasks
// survive the flush and are reinstalled.
void CPedIntelligence::FlushImmediately(bool setDefaultTask) {
    void* savedPrimary = nullptr;
    void* primaryTask = fieldAt<void*>(this, 0x20);
    if (primaryTask && taskType(primaryTask) == 0xF3)
        savedPrimary = vcall(primaryTask, 0x10); // Clone
    void* holdClone = nullptr;
    int32 savedByte = -1;
    uint64 savedFlag = 0;
    void* hold = secondaryOfType(m_taskManager, 4, 0x133);
    if (hold) {
        void* held = fieldAt<void*>(hold, 0x10);
        if (held && (fieldAt<uint8>(held, 0x5A) & 7) == 4) {
            savedByte = fieldAt<uint8>(held, 0x1A0);
            savedFlag = fieldAt<uint64>(held, 0x28) & 0x80;
        }
        holdClone = vcall(hold, 0x10);
    }
    void* savedSecondary3 = nullptr;
    void* secondary3 = ext_TaskMgrSecondary(m_taskManager, 3);
    if (secondary3 && taskType(secondary3) == 0x131)
        savedSecondary3 = vcall(secondary3, 0x10);

    ext_EventGroupFlush(m_eventGroup, true);
    ext_EventHandlerFlushImm(m_eventHandler);
    ext_TaskMgrFlushImm(m_taskManager);
    ext_ScriptedRecordProcess();

    if (savedPrimary) {
        void* group = ext_GetPedsGroup(m_pPed);
        if (group && !ext_PedIsPlayer(m_pPed)) {
            ext_GroupComputeDefault(static_cast<uint8*>(group) + 0x60,
                                    m_pPed);
            ext_TaskMgrSetTask(m_taskManager, savedPrimary, 3, false);
        } else {
            vcall(savedPrimary, 0x8); // delete
        }
    }
    if (holdClone) {
        if (savedByte != -1) {
            void* held = fieldAt<void*>(holdClone, 0x10);
            fieldAt<uint8>(held, 0x1A0) = static_cast<uint8>(savedByte);
            uint64& flags = fieldAt<uint64>(held, 0x28);
            flags = (flags & ~uint64(0x80)) | savedFlag;
        }
        ext_TaskMgrSetSecondary(m_taskManager, holdClone, 4);
        taskSlot48(holdClone, m_pPed);
    }
    if (savedSecondary3)
        ext_TaskMgrSetSecondary(m_taskManager, savedSecondary3, 3);
    if (setDefaultTask) {
        void* task;
        if (ext_PedIsPlayer(m_pPed)) {
            task = ext_TaskNew(0x48);
            ext_PlayerOnFootCtor(task);
        } else if (fieldAt<uint8>(m_pPed, 0x548) == 2) {
            task = ext_TaskNew(0x28);
            ext_StandStillCtor(task, 0, true, false, 8.0f);
        } else {
            task = ext_WanderTask(*m_pPed);
        }
        ext_TaskMgrSetTask(m_taskManager, task, 4, false);
    }
}

// 0x5BD5C0 / 0x5BD5C8 — stored inside the event scanner
// block at +0x300.
C2dEffect* CPedIntelligence::GetEffectInUse() const {
    return fieldAt<C2dEffect*>(this, 0x300);
}
void CPedIntelligence::SetEffectInUse(C2dEffect* effect) {
    fieldAt<C2dEffect*>(this, 0x300) = effect;
}

// 0x5BD5D0
void CPedIntelligence::ProcessFirst() {
    ext_LoadMonitorStart(ext_g_LoadMonitor, 0);
    ProcessStaticCounter();
    if (!ext_StuckTest(m_stuckChecker, m_pPed, m_eventGroup))
        ext_CollisionScan(m_collisionEventScanner, *m_pPed, m_eventGroup);
    if (fieldAt<float>(m_pPed, 0x124) > 0.0f) { // damage impulse
        void* damageEntity = fieldAt<void*>(m_pPed, 0x128);
        if (damageEntity &&
            (fieldAt<uint8>(damageEntity, 0x5A) & 7) != 3) {
            CVector normal = fieldAt<CVector>(m_pPed, 0x130);
            if (dot(normal, entityForward(m_pPed)) < -0.5f)
                fieldAt<uint64>(m_pPed, 0x58C) |= uint64(1) << 46;
        }
    }
    if ((fieldAt<uint8>(m_pPed, 0x585) & 1) &&
        fieldAt<void*>(m_pPed, 0x708)) {
        void* vehicle = fieldAt<void*>(m_pPed, 0x708);
        if (fieldAt<int32>(vehicle, 0x734) == 9) {
            fieldAt<uint8>(vehicle, 0x9A4) = 0;
            fieldAt<uint8>(vehicle, 0x9A5) = 0;
        }
    }
    fieldAt<uint64>(m_pPed, 0x58C) &= ~(uint64(1) << 48);
    ext_LoadMonitorEnd(ext_g_LoadMonitor, 0);
}

// 0x5BD6E8 — stuck detection for go-to tasks in move states
// 4/6/7. The wrap-to-4 vs wrap-to-5 difference between the
// two increment sites is TERAMATI (quirk).
void CPedIntelligence::ProcessStaticCounter() {
    void* task = ext_TaskMgrSimplest(m_taskManager);
    bool goTo = task && ext_TaskIsGoTo(task);
    if (goTo) {
        // Original re-reads via m_pPed's intelligence.
        void* intel = fieldAt<void*>(m_pPed, 0x538);
        void* task2 = ext_TaskMgrSimplest(
            static_cast<uint8*>(intel) + 0x8);
        goTo = task2 && ext_TaskIsGoTo(task2) &&
               (static_cast<uint32>(fieldAt<int32>(task2, 0x10)) <= 7) &&
               ((1 << fieldAt<int32>(task2, 0x10)) & 0xD0);
        task = task2;
    }
    if (!goTo) {
        uint32 frames = m_iNumFramesWithoutCollision + 1;
        m_iNumFramesWithoutCollision =
            (frames == 0xFFFFFFFFu) ? 5 : frames;
        m_iStaticCounter = 0;
        return;
    }
    if (fieldAt<void*>(m_pPed, 0x128)) { // damage entity
        if (m_iNumFramesWithoutCollision < 5) {
            m_iNumFramesWithoutCollision = 0;
        } else {
            m_iNumFramesWithoutCollision = 0;
            m_vPedPositionAtFirstCollision = entityPos(m_pPed);
        }
    } else {
        uint32 frames = m_iNumFramesWithoutCollision + 1;
        if (frames == 0xFFFFFFFFu)
            frames = 4;
        m_iNumFramesWithoutCollision = frames;
        if (frames >= 5) {
            m_iStaticCounter = 0;
            return;
        }
    }
    if (distSqr(entityPos(m_pPed), m_vPedPositionAtFirstCollision) <
        ms_iStaticCountColPosToleranceSqr) {
        m_iStaticCounter++;
    } else {
        m_iStaticCounter = 0;
        m_vPedPositionAtFirstCollision = entityPos(m_pPed);
    }
}

// 0x5BD87C
void CPedIntelligence::Process() {
    ext_LoadMonitorStart(ext_g_LoadMonitor, 0);
    ext_VehicleScan(m_vehicleScanner, *m_pPed);
    if (ext_PedIsAlive(m_pPed))
        ext_EntityScan(m_pedScanner, 1, *m_pPed);
    ext_EventScan(m_eventScanner, *m_pPed);
    ext_EventHandlerHandle(m_eventHandler);
    ext_TaskMgrManage(m_taskManager);
    ext_RecordRelationship(ext_RelationshipRecorder(), m_pPed);
    LookAtInterestingEntities();
    ext_LoadMonitorEnd(ext_g_LoadMonitor, 0);
}

// 0x5BD914
void CPedIntelligence::LookAtInterestingEntities() {
    if (fieldAt<uint8>(m_pPed, 0x58E) & 0x40)
        return;
    if (!m_pInterestingEntities[0] && !m_pInterestingEntities[1] &&
        !m_pInterestingEntities[2])
        return;
    if (ext_IKIsLooking(ext_g_ikChainMan, m_pPed))
        return;
    if (!ext_EntityOnScreen(reinterpret_cast<CEntity*>(m_pPed)))
        return;
    if (static_cast<int32>((std::rand() & 0xFFFF) *
                           1.52587890625e-05f * 100.0f) != 50)
        return;
    int16 count = -1;
    CEntity* found[1024];
    CVector pos = entityPos(m_pPed);
    ext_FindObjectsInRange(pos, 15.0f, false, &count, 0x400, found,
                           false, true, true, true, false);
    if (count < 1)
        return;
    CEntity* matches[3];
    int32 numMatches = 0;
    for (int32 i = 0; i < count; i++) {
        if (found[i] == m_pInterestingEntities[0] ||
            found[i] == m_pInterestingEntities[1] ||
            found[i] == m_pInterestingEntities[2])
            matches[numMatches++] = found[i];
    }
    if (!numMatches)
        return;
    int32 index = static_cast<int32>(
        (std::rand() & 0xFFFF) * 1.52587890625e-05f * numMatches);
    int32 duration = 3000 + static_cast<int32>(
                                (std::rand() & 0xFFFF) *
                                1.52587890625e-05f * 2000.0f);
    CVector offset = {0.0f, 0.0f, 0.0f};
    char name[] = "InterestingEntities";
    ext_IKLookAt(ext_g_ikChainMan, name, m_pPed, matches[index], duration,
                 -1, &offset, 0, 0.25f, 500, 3, 0);
}

// 0x5BDB00
void CPedIntelligence::ProcessAfterProcCol() {
    ext_LoadMonitorStart(ext_g_LoadMonitor, 0);
    bool update = false;
    void* task = ext_TaskMgrSimplest(m_taskManager);
    if (task && taskIsSimple(task)) {
        if (taskProcessPed(task, m_pPed))
            update = true;
        else {
            void* task4 = ext_TaskMgrSimplestTask(m_taskManager, 4);
            if (task4 && taskIsSimple(task4) &&
                taskProcessPed(task4, m_pPed))
                update = true;
        }
    }
    if (update) {
        void* clump = fieldAt<void*>(m_pPed, 0x20);
        if (clump) {
            void* frame = fieldAt<void*>(clump, 0x8);
            void* rwMatrix = static_cast<uint8*>(frame) + 0x20;
            void* mat = fieldAt<void*>(m_pPed, 0x18);
            if (mat)
                ext_MatrixUpdateRw(mat, rwMatrix);
            else
                ext_TransformUpdateRw(
                    static_cast<uint8*>(static_cast<void*>(m_pPed)) + 0x8,
                    rwMatrix);
            ext_EntityUpdateRwFrame(
                reinterpret_cast<CEntity*>(m_pPed));
        }
    }
    fieldAt<uint64>(m_pPed, 0x58C) &= ~uint64(0x400);
    ext_LoadMonitorEnd(ext_g_LoadMonitor, 0);
}

// 0x5BDC18
void CPedIntelligence::ProcessAfterPreRender() {
    ext_LoadMonitorStart(ext_g_LoadMonitor, 0);
    void* secondary4 = ext_TaskMgrSecondary(m_taskManager, 4);
    if (secondary4 && taskIsSimple(secondary4) &&
        taskProcessPed(secondary4, m_pPed)) {
        void* hold = secondaryOfType(m_taskManager, 0, 0x133);
        if (hold)
            taskProcessPed(hold, m_pPed);
    }
    void* gun = GetTaskUseGun();
    if (gun)
        taskProcessPed(gun, m_pPed);
    int8 currentWeapon = fieldAt<int8>(m_pPed, 0x8DC);
    uint8* weapon = static_cast<uint8*>(static_cast<void*>(m_pPed)) +
                    0x730 + currentWeapon * 0x20;
    if (fieldAt<int32>(weapon, 0) == 18 &&
        fieldAt<void*>(weapon, 0x18)) {
        void* hierarchy =
            ext_AnimHierarchy(fieldAt<void*>(m_pPed, 0x20));
        int32 index = ext_HAnimIDGetIndex(hierarchy, 0x18);
        uint8* matrices =
            static_cast<uint8*>(ext_HAnimMatrixArray(hierarchy));
        CVector offset = {0.05f, 0.05f, 0.14f};
        CVector point;
        ext_RwV3dTransformPoint(&point, &offset,
                                matrices + index * 0x40);
        // Copy the clump frame matrix, replace translation.
        // (Original dereferences the clump without a check.)
        void* clump = fieldAt<void*>(m_pPed, 0x20);
        uint8* frameMatrix = clump ? static_cast<uint8*>(
                                         fieldAt<void*>(clump, 0x8)) +
                                         0x20
                                   : nullptr;
        alignas(16) uint8 matrix[0x40];
        std::memcpy(matrix, frameMatrix, 0x40);
        fieldAt<CVector>(matrix, 0x30) = point;
        ext_RwMatrixUpdate(matrix);
        ext_FxSetMatrix(fieldAt<void*>(weapon, 0x18), matrix);
    }
    if ((fieldAt<uint8>(m_pPed, 0x585) & 1) &&
        fieldAt<void*>(m_pPed, 0x708)) {
        void* vehicle = fieldAt<void*>(m_pPed, 0x708);
        if (fieldAt<int32>(vehicle, 0x734) == 9)
            ext_BikeFixHands(vehicle, m_pPed);
    }
    ext_LoadMonitorEnd(ext_g_LoadMonitor, 0);
}

// 0x5BDE6C
void CPedIntelligence::ProcessEventHandler() {
    ext_EventHandlerHandle(m_eventHandler);
}

// 0x5BDE74 — respect (0), like (1), or same ped type.
bool CPedIntelligence::IsFriendlyWith(const CPed& ped) const {
    const void* acquaintance =
        static_cast<const uint8*>(static_cast<const void*>(m_pPed)) + 0x63C;
    int32 respect = ext_Acquaintances(acquaintance, 0);
    int32 like = ext_Acquaintances(acquaintance, 1);
    int32 flag = ext_PedFlag(fieldAt<int32>(&ped, 0x720));
    if (flag & respect)
        return true;
    if (fieldAt<int32>(m_pPed, 0x720) == fieldAt<int32>(&ped, 0x720))
        return true;
    return (flag & like) != 0;
}
// 0x5BDF04 — dislike (3) or hate (4).
bool CPedIntelligence::IsThreatenedBy(const CPed& ped) const {
    const void* acquaintance =
        static_cast<const uint8*>(static_cast<const void*>(m_pPed)) + 0x63C;
    int32 dislike = ext_Acquaintances(acquaintance, 3);
    int32 hate = ext_Acquaintances(acquaintance, 4);
    int32 flag = ext_PedFlag(fieldAt<int32>(&ped, 0x720));
    return (flag & (dislike | hate)) != 0;
}
// 0x5BDF6C — vehicle pointer from the enter/drive task
// (+0x18 for 0x2BD/0x2BC, +0x10 for 0x2C5).
CVehicle* CPedIntelligence::IsInACarOrEnteringOne() {
    void* task = ext_TaskMgrFindActiveByType(m_taskManager, 0x2BD);
    if (!task)
        task = ext_TaskMgrFindActiveByType(m_taskManager, 0x2BC);
    if (task)
        return fieldAt<CVehicle*>(task, 0x18);
    task = ext_TaskMgrFindActiveByType(m_taskManager, 0x2C5);
    if (task)
        return fieldAt<CVehicle*>(task, 0x10);
    return nullptr;
}
// 0x5BDFC8 — static; both directions, via each ped's
// intelligence m_pPed (assumed to point back at the ped).
bool CPedIntelligence::AreFriends(const CPed& ped1, const CPed& ped2) {
    const CPedIntelligence* intel1 =
        fieldAt<const CPedIntelligence*>(&ped1, 0x538);
    if (intel1->IsFriendlyWith(ped2))
        return true;
    const CPedIntelligence* intel2 =
        fieldAt<const CPedIntelligence*>(&ped2, 0x538);
    return intel2->IsFriendlyWith(ped1);
}
// 0x5BE0B8
bool CPedIntelligence::IsPedGoingSomewhereOnFoot() const {
    void* task = ext_TaskMgrSimplest(m_taskManager);
    return task && ext_TaskIsGoTo(task);
}
// 0x5BE0E0
void CPedIntelligence::FlushIntelligence() {
    ext_TaskMgrFlush(m_taskManager);
    std::memset(m_eventHandler + 0x38, 0, 0x28);
    ext_HistoryClearAll(m_eventHandler + 0x8);
    ext_EventGroupFlush(m_eventGroup, false);
    clearScannerRefs(m_vehicleScanner);
    clearScannerRefs(m_pedScanner);
    // CEventScanner::Clear writes inlined (scanner+0x40..).
    std::memset(m_eventScanner + 0x40, 0, 0xA0);
    float searchSqr = ext_SearchDistance * ext_SearchDistance;
    for (int32 i = 0; i < 4; i++)
        fieldAt<float>(m_eventScanner, 0xE0 + i * 4) = 25.0f;
    fieldAt<float>(m_eventScanner, 0xF0) = searchSqr;
    fieldAt<float>(m_eventScanner, 0xF4) = 25.0f;
    fieldAt<float>(m_eventScanner, 0xF8) = 25.0f;
    fieldAt<float>(m_eventScanner, 0xFC) = searchSqr;
    fieldAt<float>(m_eventScanner, 0x100) = 25.0f;
    fieldAt<float>(m_eventScanner, 0x104) = 25.0f;
}

// 0x5BE214
bool CPedIntelligence::TestForStealthKill(CPed* target, bool checkOnly) {
    if (fieldAt<uint8>(target, 0x585) & 1) // in vehicle
        return false;
    CVector bone = {0.0f, 0.0f, 0.0f};
    ext_PedGetBonePosition(target, bone, 5, false);
    if (fieldAt<uint8>(target, 0x587) & 4) // bIsDucking
        return false;
    if (fieldAt<float>(target, 0x6AC) < 1.0f) // health
        return false;
    CVector targetPos = entityPos(target);
    if (bone.z < targetPos.z)
        return false;
    if (checkOnly)
        return true;
    if (fieldAt<int32>(target, 0x550) > 5) // move state
        return false;
    CVector delta = {targetPos.x - entityPos(m_pPed).x,
                     targetPos.y - entityPos(m_pPed).y,
                     targetPos.z - entityPos(m_pPed).z};
    if (dot(delta, delta) > ext_STEALTH_KILL_RANGE * ext_STEALTH_KILL_RANGE)
        return false;
    if (dot(delta, entityForward(target)) <= 0.0f)
        return false;
    void* targetIntel = fieldAt<void*>(target, 0x538);
    void* active = ext_TaskMgrActive(
        static_cast<uint8*>(targetIntel) + 0x8);
    if (active && taskType(active) == 0x3E8 &&
        fieldAt<void*>(active, 0x20) == m_pPed)
        return false;
    auto sourceIsMe = [this](void* event) {
        void** vtable = fieldAt<void**>(event, 0);
        void* source = reinterpret_cast<void* (*)(void*)>(
            vtable[0x58 / 8])(event);
        return source == m_pPed;
    };
    auto threatened = [this, target]() {
        const void* acquaintance =
            static_cast<const uint8*>(static_cast<const void*>(target)) +
            0x63C;
        int32 hate = ext_Acquaintances(acquaintance, 4);
        int32 flag = ext_PedFlag(fieldAt<int32>(m_pPed, 0x720));
        if (flag & hate)
            return true;
        int32 dislike = ext_Acquaintances(acquaintance, 3);
        flag = ext_PedFlag(fieldAt<int32>(m_pPed, 0x720));
        return (flag & dislike) != 0;
    };
    void* currentEvent = ext_HistoryCurrentEvent(
        static_cast<uint8*>(targetIntel) + 0x70);
    if (currentEvent && sourceIsMe(currentEvent) && threatened())
        return false;
    void* group = ext_GetPedsGroup(target);
    if (group) {
        void* groupEvent = fieldAt<void*>(group, 0x68);
        if (groupEvent && sourceIsMe(groupEvent) && threatened())
            return false;
    }
    return true;
}

// 0x5BE484 — type 32 ignored; type 0 always records, else
// only a strictly higher priority (signed byte compare).
void CPedIntelligence::RecordEventForScript(int32 type, int32 priority) {
    if (type == 32)
        return;
    if (type != 0 &&
        static_cast<int32>(m_iHighestPriorityEventPriority) >= priority) // TERAMATI 0x5BE490: ldrb + signed cmp, no sign-extension
        return;
    m_iHighestPriorityEventType = static_cast<uint8>(type);
    m_iHighestPriorityEventPriority = static_cast<uint8>(priority);
}
// 0x5BE4A8 (sic: Entites)
uint8 CPedIntelligence::HasInterestingEntites() {
    return (m_pInterestingEntities[0] || m_pInterestingEntities[1] ||
            m_pInterestingEntities[2])
               ? 1
               : 0;
}
// 0x5BE4D0
uint8 CPedIntelligence::IsInterestingEntity(CEntity* entity) {
    return (entity == m_pInterestingEntities[0] ||
            entity == m_pInterestingEntities[1] ||
            entity == m_pInterestingEntities[2])
               ? 1
               : 0;
}
// 0x5BE500 — shift register with reference bookkeeping.
void CPedIntelligence::AddInterestingEntity(CEntity* entity) {
    cleanUpRef(&m_pInterestingEntities[2]);
    m_pInterestingEntities[2] = m_pInterestingEntities[1];
    if (m_pInterestingEntities[2])
        ext_EntityRegister(m_pInterestingEntities[2],
                           &m_pInterestingEntities[2]);
    cleanUpRef(&m_pInterestingEntities[1]);
    m_pInterestingEntities[1] = m_pInterestingEntities[0];
    if (m_pInterestingEntities[1])
        ext_EntityRegister(m_pInterestingEntities[1],
                           &m_pInterestingEntities[1]);
    cleanUpRef(&m_pInterestingEntities[0]);
    m_pInterestingEntities[0] = entity;
    if (entity)
        ext_EntityRegister(entity, &m_pInterestingEntities[0]);
}
// 0x5BE5AC
uint8 CPedIntelligence::RemoveInterestingEntity(CEntity* entity) {
    int32 index = -1;
    for (int32 i = 0; i < 3; i++)
        if (m_pInterestingEntities[i] == entity) {
            index = i;
            break;
        }
    if (index < 0)
        return 0;
    for (int32 i = index; i < 2; i++) {
        cleanUpRef(&m_pInterestingEntities[i]);
        m_pInterestingEntities[i] = m_pInterestingEntities[i + 1];
        if (m_pInterestingEntities[i])
            ext_EntityRegister(m_pInterestingEntities[i],
                               &m_pInterestingEntities[i]);
    }
    cleanUpRef(&m_pInterestingEntities[2]);
    m_pInterestingEntities[2] = nullptr;
    return 1;
}
// 0x5BE664
void CPedIntelligence::RemoveAllInterestingEntities() {
    for (int32 i = 0; i < 3; i++) {
        cleanUpRef(&m_pInterestingEntities[i]);
        m_pInterestingEntities[i] = nullptr;
    }
}
// 0x5BE6C0 — simplest task chain (task+0x8 = sub-task),
// three levels, type 0x320.
bool CPedIntelligence::IsPedGoingForCarDoor() {
    void* task = ext_TaskMgrSimplest(m_taskManager);
    for (int32 i = 0; i < 3 && task; i++) {
        if (taskType(task) == 0x320)
            return true;
        task = fieldAt<void*>(task, 0x8);
    }
    return false;
}

// 0x5BE748 — static in effect (this unused): randomise every
// ped's scanner timers. Ped pool stride 0x9C8 (TERAMATI;
// conflicts with CPed size 0x988 in Ped.h — pool element is
// presumably CPlayerPed-sized, BELUM TERBUKTI).
void CPedIntelligence::SortAndStaggerAllPedsEventScannerTimers() {
    void* pool = ext_PedPool;
    int32 size = fieldAt<int32>(pool, 0x10);
    if (size < 1)
        return;
    auto randUnit = []() {
        return (std::rand() & 0xFFFF) * 1.52587890625e-05f;
    };
    for (int32 i = 0; i < size; i++) {
        uint8* flags = fieldAt<uint8*>(pool, 0x8);
        if (static_cast<int8>(flags[i]) < 0)
            continue;
        uint8* ped = fieldAt<uint8*>(pool, 0) + i * 0x9C8;
        if (!ped)
            continue;
        uint8* intel = fieldAt<uint8*>(ped, 0x538);
        fieldAt<int32>(intel, 0x188) =
            static_cast<int32>(randUnit() * 16.0f);
        fieldAt<int32>(intel, 0x220) =
            static_cast<int32>(randUnit() * 16.0f);
        struct Timer {
            std::size_t offset;
            float period;
        };
        const Timer timers[] = {
            {0x2D4, 500.0f},
            {0x2E0, 500.0f},
            {0x2F4, 1500.0f},
            {0x3D8, static_cast<float>(ext_AcquaintanceScanPeriod)},
            {0x3E8, 500.0f},
            {0x3F4, 100.0f},
        };
        for (const Timer& timer : timers) {
            fieldAt<uint32>(intel, timer.offset) = ext_TimeMs;
            fieldAt<int32>(intel, timer.offset + 4) =
                static_cast<int32>(randUnit() * timer.period);
            intel[timer.offset + 8] = 1;
        }
    }
}

namespace {
// CPool layout (TERAMATI from operator new/delete):
// objects +0x0, flags +0x8, size +0x10, next index +0x14.
// Flag bit 7 = free, low 7 bits = generation.
struct Pool {
    uint8* objects;
    uint8* flags;
    int32 size;
    int32 nextIndex;
};
Pool* intelPool() {
    return static_cast<Pool*>(ext_PedIntelligencePool);
}
} // namespace

// 0x5BF164 — size argument ignored.
void* CPedIntelligence::operator new(std::size_t) {
    Pool* pool = intelPool();
    int32 index = pool->nextIndex;
    bool wrapped = false;
    for (;;) {
        index++;
        pool->nextIndex = index;
        if (index == pool->size) {
            pool->nextIndex = 0;
            if (wrapped)
                return nullptr;
            index = 0;
            wrapped = true;
        }
        if (static_cast<int8>(pool->flags[index]) < 0)
            break;
    }
    pool->flags[index] &= 0x7F;
    uint8& flag = pool->flags[pool->nextIndex];
    flag = static_cast<uint8>((flag & 0x80) | ((flag + 1) & 0x7F));
    return pool->objects + pool->nextIndex * 0x440;
}
// 0x5BF1E8 — allocate the slot encoded in the handle
// (index in bits 8..31, generation in low 7 bits).
void* CPedIntelligence::operator new(std::size_t, int32 handle) {
    Pool* pool = intelPool();
    int32 index = handle >> 8;
    pool->flags[index] &= 0x7F;
    uint8& flag = pool->flags[index];
    flag = static_cast<uint8>((flag & 0x80) | (handle & 0x7F));
    for (int32 i = 0;; i++) {
        pool->nextIndex = i;
        if (static_cast<int8>(pool->flags[i]) < 0)
            break;
    }
    return pool->objects + index * 0x440;
}
// 0x5BF240 / 0x5BF288 — index by division (the original's
// magic-multiply is equivalent for in-pool pointers,
// INFERENSI).
void CPedIntelligence::operator delete(void* ptr) {
    Pool* pool = intelPool();
    int32 index = static_cast<int32>(
        (static_cast<uint8*>(ptr) - pool->objects) / 0x440);
    pool->flags[index] |= 0x80;
    if (pool->nextIndex > index)
        pool->nextIndex = index;
}
void CPedIntelligence::operator delete(void* ptr, int32) {
    operator delete(ptr);
}
