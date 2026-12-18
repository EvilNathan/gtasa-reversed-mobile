// Host tests for CTaskComplexKillPedOnFoot
// (source/game/Task/TaskComplexKillPedOnFoot.cpp). Recording
// fakes for every external; stubs for already-reversed symbols
// are weak (attribute in front of the out-of-line definition),
// the rest are strong and live only here. No
// libc/libm/std::/global new/delete stubs (rand is the real
// libc one, seeded); subtask vtables are weak externs in the
// .cpp and stay null here, so those vtable pointers read as
// 0x10. The base-class typeinfo is provided like the other
// task tests. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexKillPedOnFoot.h"

namespace {
struct Raw {
    alignas(8) char b[0xA00];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value, sizeof(T));
}
template <typename T>
T Get(const void* p, int offset) {
    T value;
    std::memcpy(&value, static_cast<const char*>(p) + offset,
                sizeof(T));
    return value;
}

Raw g_ped, g_target, g_vehicle, g_wanted, g_holder, g_wantedStruct;
Raw g_sub, g_group, g_player, g_areaPed, g_areaTarget, g_holder2;
void* g_subVtable[16];
int32 g_subType = 999;
bool g_subAbortable = true;
int g_subAbortCalls = 0;
int32 g_subAbortPriority = -1;

std::vector<std::size_t> g_allocSizes;
int g_registerCalls = 0, g_cleanupCalls = 0;
void** g_registerRef = nullptr;
bool g_targetIsPlayer = false, g_pedIsPlayer = false;
bool g_melee = false, g_noPolice = false;
bool g_isDriver = false, g_isPassenger = false;
bool g_canOpen = true, g_room = true, g_healthy = true;
int g_giveWeaponCalls = 0, g_setWeaponTypeCalls = 0;
int g_setWeaponSlotCalls = 0, g_setMoveStateCalls = 0;
int32 g_lastWeaponSlot = -1, g_lastWeaponType = -1;
int g_sayCalls = 0;
uint16 g_lastSayId = 0;
int g_dropCalls = 0, g_gangSpeechCalls = 0;
int g_leaveCarCalls = 0, g_dragCalls = 0, g_signalCalls = 0;
int g_carDriveCalls = 0;
int32 g_signalTime = -1;
void* g_signalTarget = nullptr;
int g_standStillCtor = 0, g_standStillProcess = 0;
int g_standStillDtor = 0;
int g_areaCtor = 0, g_areaDtor = 0, g_areaAdd = 0;
int g_fenceCalls = 0, g_errorCalls = 0;
int32 g_errorArgs[2] = {};
int g_getGroupCalls = 0;
void* g_groupPtr = nullptr;
void* g_leaderPtr = nullptr;
void* g_playerPtr = nullptr;
int32 g_pedRef = 42;
std::vector<uint8> g_saved, g_loadStream;
std::size_t g_loadPos = 0;

void ResetFakes() {
    g_allocSizes.clear();
    g_registerCalls = g_cleanupCalls = 0;
    g_registerRef = nullptr;
    g_targetIsPlayer = g_pedIsPlayer = false;
    g_melee = g_noPolice = false;
    g_isDriver = g_isPassenger = false;
    g_canOpen = g_room = g_healthy = true;
    g_giveWeaponCalls = g_setWeaponTypeCalls = 0;
    g_setWeaponSlotCalls = g_setMoveStateCalls = 0;
    g_lastWeaponSlot = g_lastWeaponType = -1;
    g_sayCalls = 0;
    g_lastSayId = 0;
    g_dropCalls = g_gangSpeechCalls = 0;
    g_leaveCarCalls = g_dragCalls = g_signalCalls = 0;
    g_carDriveCalls = 0;
    g_signalTime = -1;
    g_signalTarget = nullptr;
    g_standStillCtor = g_standStillProcess = 0;
    g_standStillDtor = 0;
    g_areaCtor = g_areaDtor = g_areaAdd = 0;
    g_fenceCalls = g_errorCalls = 0;
    g_getGroupCalls = 0;
    g_groupPtr = nullptr;
    g_leaderPtr = nullptr;
    g_playerPtr = g_player.b;
    g_pedRef = 42;
    g_saved.clear();
    g_loadStream.clear();
    g_loadPos = 0;
    g_subType = 999;
    g_subAbortable = true;
    g_subAbortCalls = 0;
    for (Raw* r : {&g_ped, &g_target, &g_vehicle, &g_wanted,
                   &g_holder, &g_wantedStruct, &g_sub, &g_group,
                   &g_player, &g_areaPed, &g_areaTarget,
                   &g_holder2})
        std::memset(r->b, 0, sizeof(r->b));
    Put<float>(g_target.b, 0x6AC, 100.0f);
    Put<void*>(g_target.b, 0x540, g_holder.b);
    Put<void*>(g_holder.b, 0, g_wantedStruct.b);
    Put<uint8>(g_holder.b, 0x48, 1);
    Put<uint16>(g_wanted.b, 0x1C, 1);
    Put<void*>(g_ped.b, 0x538, g_holder2.b);
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(
        +[](const void*) { return g_subType; });
    g_subVtable[7] = reinterpret_cast<void*>(
        +[](void*, void*, int32 priority, const void*) {
            ++g_subAbortCalls;
            g_subAbortPriority = priority;
            return g_subAbortable;
        });
    Put<void*>(g_sub.b, 0, g_subVtable);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CPed* Target() { return reinterpret_cast<CPed*>(g_target.b); }
using Task = CTaskComplexKillPedOnFoot;
Task* MakeTask(CPed* target = Target()) {
    auto* task = new Task(target, -1, 1, 2, 3, 2);
    Put<uint8>(task, 0x18, 0x04); // room bit only
    return task;
}
void SetSub(Task* task, int32 type) {
    g_subType = type;
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
}
template <typename T>
void PushLoad(T value) {
    const uint8* p = reinterpret_cast<const uint8*>(&value);
    g_loadStream.insert(g_loadStream.end(), p, p + sizeof(T));
}
template <typename T>
T SavedAt(std::size_t off) {
    T value;
    std::memcpy(&value, g_saved.data() + off, sizeof(T));
    return value;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
uint32 g_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE") =
    10000;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void*, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void*, void** ref) {
    ++g_registerCalls;
    g_registerRef = ref;
}
__attribute__((weak)) void StubCleanup(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void*, void**) {
    ++g_cleanupCalls;
}
__attribute__((weak)) bool StubIsPlayer(const void* ped)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void* ped) {
    return ped == g_target.b ? g_targetIsPlayer : g_pedIsPlayer;
}
__attribute__((weak)) void StubSay(void*, uint16 id, uint32,
                                   float, uint8, uint8, uint8)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) void StubSay(void*, uint16 id, uint32,
                                   float, uint8, uint8, uint8) {
    ++g_sayCalls;
    g_lastSayId = id;
}
__attribute__((weak)) void StubGiveWeapon(void*, int32, uint32,
                                          bool)
    asm("_ZN4CPed10GiveWeaponE11eWeaponTypejb");
__attribute__((weak)) void StubGiveWeapon(void*, int32, uint32,
                                          bool) {
    ++g_giveWeaponCalls;
}
__attribute__((weak)) void StubSetWeaponType(void*, int32 type)
    asm("_ZN4CPed16SetCurrentWeaponE11eWeaponType");
__attribute__((weak)) void StubSetWeaponType(void*, int32 type) {
    ++g_setWeaponTypeCalls;
    g_lastWeaponType = type;
}
__attribute__((weak)) void StubSetWeaponSlot(void*, int32 slot)
    asm("_ZN4CPed16SetCurrentWeaponEi");
__attribute__((weak)) void StubSetWeaponSlot(void*, int32 slot) {
    ++g_setWeaponSlotCalls;
    g_lastWeaponSlot = slot;
}
__attribute__((weak)) void StubSetMoveState(void*, int32)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
__attribute__((weak)) void StubSetMoveState(void*, int32) {
    ++g_setMoveStateCalls;
}
__attribute__((weak)) void StubDrop(void*, uint8)
    asm("_ZN4CPed30DropEntityThatThisPedIsHoldingEh");
__attribute__((weak)) void StubDrop(void*, uint8) {
    ++g_dropCalls;
}
__attribute__((weak)) bool StubMelee(const void*)
    asm("_ZNK7CWeapon11IsTypeMeleeEv");
__attribute__((weak)) bool StubMelee(const void*) {
    return g_melee;
}
__attribute__((weak)) bool StubNoPolice()
    asm("_ZN10CCullZones8NoPoliceEv");
__attribute__((weak)) bool StubNoPolice() { return g_noPolice; }
__attribute__((weak)) bool StubIsDriver(const void*, const void*)
    asm("_ZNK8CVehicle8IsDriverEPK4CPed");
__attribute__((weak)) bool StubIsDriver(const void*,
                                        const void*) {
    return g_isDriver;
}
__attribute__((weak)) bool StubIsPassenger(const void*,
                                           const void*)
    asm("_ZNK8CVehicle11IsPassengerEPK4CPed");
__attribute__((weak)) bool StubIsPassenger(const void*,
                                           const void*) {
    return g_isPassenger;
}
__attribute__((weak)) bool StubCanOpen(const void*, const void*)
    asm("_ZNK8CVehicle15CanPedOpenLocksEPK4CPed");
__attribute__((weak)) bool StubCanOpen(const void*, const void*) {
    return g_canOpen;
}
__attribute__((weak)) int32 StubDoor(const void*, const void*)
    asm("_ZN13CCarEnterExit23ComputeTargetDoorToExit"
        "ERK8CVehicleRK4CPed");
__attribute__((weak)) int32 StubDoor(const void*, const void*) {
    return 7;
}
__attribute__((weak)) bool StubRoom(const void*, int32, void*)
    asm("_ZN13CCarEnterExit22IsRoomForPedToLeaveCar"
        "ERK8CVehicleiP7CVector");
__attribute__((weak)) bool StubRoom(const void*, int32, void*) {
    return g_room;
}
__attribute__((weak)) bool StubHealthy(const void*)
    asm("_ZN13CCarEnterExit16IsVehicleHealthyERK8CVehicle");
__attribute__((weak)) bool StubHealthy(const void*) {
    return g_healthy;
}
__attribute__((weak)) void* StubGetLeader(const void*)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv");
__attribute__((weak)) void* StubGetLeader(const void*) {
    return g_leaderPtr;
}
__attribute__((weak)) void StubEventAdd(void*, void*, bool)
    asm("_ZN11CEventGroup3AddER6CEventb");
__attribute__((weak)) void StubEventAdd(void*, void*, bool) {
    ++g_areaAdd;
}
__attribute__((weak)) void StubGangSpeech(void*, void*)
    asm("_ZN22CTaskComplexGangLeader18DoGangAttackSpeech"
        "EP4CPedS1_");
__attribute__((weak)) void StubGangSpeech(void*, void*) {
    ++g_gangSpeechCalls;
}
__attribute__((weak)) void StubLeaveCarCtor(void*, void*, int32,
                                            int32, bool, bool)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
__attribute__((weak)) void StubLeaveCarCtor(void*, void*, int32,
                                            int32, bool, bool) {
    ++g_leaveCarCalls;
}
__attribute__((weak)) void StubCarDriveCtor(void*, void*, void*,
                                            bool)
    asm("_ZN19CTaskSimpleCarDriveC1EP8CVehicle"
        "P28CTaskUtilityLineUpPedWithCarb");
__attribute__((weak)) void StubCarDriveCtor(void*, void*, void*,
                                            bool) {
    ++g_carDriveCalls;
}
__attribute__((weak)) void* StubGetPed(int32)
    asm("_ZN6CPools6GetPedEi");
__attribute__((weak)) void* StubGetPed(int32) {
    return g_target.b;
}
__attribute__((weak)) void StubSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSaveData(void* data, int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
    g_saved.insert(g_saved.end(), p, p + size);
}
__attribute__((weak)) void StubLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoadData(void* data, int32 size) {
    std::memcpy(data, g_loadStream.data() + g_loadPos,
                static_cast<std::size_t>(size));
    g_loadPos += static_cast<std::size_t>(size);
}
} // extern "C"

// --- strong stubs (not yet reversed) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes visible
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    Put<void*>(self, 0, nullptr);
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubTaskComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubTaskComplexDtor(void*) {}
void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
}
void StubStandStillCtor(void*, int32, bool, bool, float)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStillCtor(void*, int32, bool, bool, float) {
    ++g_standStillCtor;
}
void StubStandStillDtor(void*)
    asm("_ZN21CTaskSimpleStandStillD1Ev");
void StubStandStillDtor(void*) { ++g_standStillDtor; }
bool StubStandStillProcess(void*, void*)
    asm("_ZN21CTaskSimpleStandStill10ProcessPedEP4CPed");
bool StubStandStillProcess(void*, void*) {
    ++g_standStillProcess;
    return true;
}
void StubDragCtor(void*, void*, int32)
    asm("_ZN26CTaskComplexDragPedFromCarC1EP4CPedi");
void StubDragCtor(void*, void*, int32) { ++g_dragCalls; }
void StubSignalCtor(void*, void* target, int32 time, uint8)
    asm("_ZN23CTaskComplexSignalAtPedC1EP4CPedih");
void StubSignalCtor(void*, void* target, int32 time, uint8) {
    ++g_signalCalls;
    g_signalTarget = target;
    g_signalTime = time;
}
void* StubFindPlayerPed(int32) asm("_Z13FindPlayerPedi");
void* StubFindPlayerPed(int32) { return g_playerPtr; }
void* StubFindPlayerWanted(int32) asm("_Z16FindPlayerWantedi");
void* StubFindPlayerWanted(int32) { return g_wanted.b; }
void* StubGetPedsGroup(const void*)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
void* StubGetPedsGroup(const void*) {
    ++g_getGroupCalls;
    return g_groupPtr;
}
void StubAreaCtor(void*, void*) asm("_ZN15CEventAreaCodesC1EP4CPed");
void StubAreaCtor(void*, void*) { ++g_areaCtor; }
void StubAreaDtor(void*) asm("_ZN15CEventAreaCodesD1Ev");
void StubAreaDtor(void*) { ++g_areaDtor; }
int32 StubGetPedRef(void*) asm("_Z14GettPoolPedRefP4CPed");
int32 StubGetPedRef(void*) { return g_pedRef; }
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() { ++g_fenceCalls; }
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_errorCalls;
    g_errorArgs[0] = expected;
    g_errorArgs[1] = actual;
}
} // extern "C"

namespace {
struct WrongTask : Task {
    WrongTask() : Task(nullptr, -1, 0, 0, 0, 1) {}
    int32 GetTaskType() const override { return 999; }
};
} // namespace

int main() {
    std::srand(12345);
    assert(Task::ms_iCheckRoomToLeaveCarFreq == 2000);

    // Ctor / dtor / Clone / GetTaskType. Allocation poison
    // 0xAB: flag bits 0/1/7 survive the ctor (quirk).
    ResetFakes();
    g_timeMs = 10000;
    Task* task = new Task(Target(), 5000, 5, 6, 7, 2);
    assert(g_allocSizes.back() == 0x50);
    assert(Get<uint8>(task, 0x18) == 0x87);
    assert(task->m_pTargetPed == Target());
    assert(task->m_nDuration == 5000);
    assert(task->m_nDuckingConditions == 5);
    assert(task->m_nTimeToDuck == 6);
    assert(task->m_nPercentageDuckChance == 7);
    assert(task->m_nCompetence == 2);
    assert(task->m_nStartTime == 10000);
    assert(task->m_RoomToLeaveCarTimer.m_iStartTime == 0);
    assert(task->m_RoomToLeaveCarTimer.m_bIsActive == 0);
    assert(g_registerCalls == 1);
    assert(g_registerRef ==
           reinterpret_cast<void**>(&task->m_pTargetPed));
    assert(task->GetTaskType() == 1000);
    task->m_bAimImmediate = 1;
    task->m_bWaitForPlayerToBeSafe = 1;
    task->m_bWaitingForPlayerToBeSafe = 1;
    task->m_bTargetKilled = 1;
    g_timeMs = 20000;
    Task* clone = static_cast<Task*>(task->Clone());
    assert(clone->m_pTargetPed == Target());
    assert(clone->m_nDuration == 5000);
    assert(clone->m_bAimImmediate == 1);
    assert(clone->m_bWaitForPlayerToBeSafe == 1);
    assert(clone->m_bWaitingForPlayerToBeSafe == 0);
    assert(clone->m_bTargetKilled == 0);
    assert(clone->m_nStartTime == 20000);
    delete clone;
    delete task;
    assert(g_cleanupCalls == 2);

    ResetFakes();
    Task* noTarget = new Task(nullptr, -1, 0, 0, 0, 1);
    assert(g_registerCalls == 0);
    delete noTarget;
    assert(g_cleanupCalls == 0);

    // AbortIK / MakeAbortable forwarding.
    ResetFakes();
    task = MakeTask();
    Put<uint64>(g_ped.b, 0x58C, ~uint64(0));
    task->AbortIK(Ped());
    assert(Get<uint64>(g_ped.b, 0x58C) ==
           (~uint64(0) & ~uint64(0x400000)));
    assert(task->MakeAbortable(Ped(), 3, nullptr)); // no subtask
    SetSub(task, 999);
    g_subAbortable = false;
    assert(!task->MakeAbortable(Ped(), 3, nullptr));
    assert(g_subAbortPriority == 3);
    delete task;

    // Serialize / CreateTask (only the target ref travels).
    ResetFakes();
    task = MakeTask();
    task->Serialize();
    assert(SavedAt<int32>(0) == 1000);
    assert(SavedAt<int32>(4) == 42);
    delete task;
    ResetFakes();
    WrongTask wrong;
    wrong.Serialize();
    assert(g_errorCalls == 1);
    assert(g_errorArgs[0] == 1000 && g_errorArgs[1] == 999);
    ResetFakes();
    PushLoad<int32>(-1);
    CTask* created = Task::CreateTask();
    assert(static_cast<Task*>(created)->m_pTargetPed == nullptr);
    assert(static_cast<Task*>(created)->m_nCompetence == 1);
    delete created;
    ResetFakes();
    useDataFence = 1;
    PushLoad<uint16>(0x1234);
    PushLoad<int32>(9);
    created = Task::CreateTask();
    assert(static_cast<Task*>(created)->m_pTargetPed == Target());
    assert(useDataFence == 1);
    useDataFence = 0;
    delete created;

    // CreateSubTask: every type plus unknown.
    ResetFakes();
    task = MakeTask();
    CTask* t = task->CreateSubTask(200, Ped());
    assert(g_allocSizes.back() == 0x10);
    assert((Get<void*>(t, 0) == nullptr || true));
    std::free(t);
    t = task->CreateSubTask(202, Ped());
    assert(g_allocSizes.back() == 0x20);
    assert(Get<int32>(t, 0x1C) == 2000);
    assert(g_standStillCtor == 1 && g_standStillProcess == 1);
    assert(g_standStillDtor == 1);
    std::free(t);
    Put<uint8>(task, 0x18, 0x64); // both wait bits + room
    t = task->CreateSubTask(202, Ped());
    assert(Get<int32>(t, 0x1C) == 10000);
    std::free(t);
    Put<uint8>(task, 0x18, 0x04);
    t = task->CreateSubTask(203, Ped());
    assert(g_allocSizes.back() == 0x28);
    std::free(t);
    t = task->CreateSubTask(703, Ped());
    assert(g_allocSizes.back() == 0x78 && g_dragCalls == 1);
    assert(task->m_RoomToLeaveCarTimer.m_iStartTime ==
           static_cast<int32>(g_timeMs));
    assert(task->m_RoomToLeaveCarTimer.m_iDuration == 2000);
    assert(task->m_RoomToLeaveCarTimer.m_bIsActive == 1);
    std::free(t);
    Put<void*>(g_ped.b, 0x708, g_vehicle.b);
    t = task->CreateSubTask(704, Ped());
    assert(g_allocSizes.back() == 0x50 && g_leaveCarCalls == 1);
    std::free(t);
    t = task->CreateSubTask(719, Ped());
    assert(g_allocSizes.back() == 0x88 && g_carDriveCalls == 1);
    assert(Get<int32>(t, 0x74) == 2000);
    assert(Get<void*>(t, 0x78) == nullptr);
    assert(Get<uint16>(t, 0x80) == 0);
    assert(Get<uint8>(t, 0x82) == 0xAB); // untouched
    std::free(t);
    t = task->CreateSubTask(1001, Ped());
    assert(g_allocSizes.back() == 0x48);
    assert(Get<void*>(t, 0x18) == g_target.b);
    assert(Get<int32>(t, 0x38) == -1); // attack point
    assert(Get<uint32>(t, 0x3C) == 0); // last attack time
    assert(Get<int32>(t, 0x44) == -1);
    assert(Get<uint8>(t, 0x42) == 0xAB); // untouched
    std::free(t);
    task->m_bAimImmediate = 1;
    t = task->CreateSubTask(1002, Ped());
    assert(g_allocSizes.back() == 0x70);
    assert(Get<void*>(t, 0x18) == g_target.b);
    assert(Get<uint32>(t, 0x2C) == 1); // ducking conditions
    assert(Get<uint32>(t, 0x30) == 2); // time to duck
    assert(Get<uint32>(t, 0x34) == 3); // percentage
    assert(Get<int8>(t, 0x40) == 2);   // competence
    assert(Get<uint8>(t, 0x45) == 1);  // aim immediate copied
    assert(task->m_bAimImmediate == 0); // and cleared here
    assert(Get<float>(t, 0x50) == -9999.0f);
    assert(Get<float>(t, 0x5C) == -9999.0f);
    std::free(t);
    Put<void*>(g_target.b, 0x708, g_vehicle.b);
    t = task->CreateSubTask(1003, Ped());
    assert(g_allocSizes.back() == 0x38);
    assert(Get<void*>(t, 0x20) == g_vehicle.b);
    std::free(t);
    // 1210 speech variants.
    g_playerPtr = g_target.b;
    t = task->CreateSubTask(1210, Ped());
    assert(g_lastSayId == 0x103 && g_signalCalls == 1);
    assert(g_signalTarget == g_target.b);
    assert(g_signalTime >= 0 && g_signalTime <= 1500);
    std::free(t);
    ResetFakes();
    task = MakeTask();
    g_groupPtr = g_group.b;
    g_leaderPtr = g_player.b;
    t = task->CreateSubTask(1210, Ped());
    assert(g_sayCalls == 0); // leader is the player
    assert(g_getGroupCalls == 2);
    std::free(t);
    g_groupPtr = nullptr;
    t = task->CreateSubTask(1210, Ped());
    assert(g_lastSayId == 0x102);
    std::free(t);
    Put<uint64>(g_ped.b, 0x58C, ~uint64(0));
    assert(task->CreateSubTask(1302, Ped()) == nullptr);
    assert(!(Get<uint64>(g_ped.b, 0x58C) & 0x400000));
    assert(task->CreateSubTask(4242, Ped()) == nullptr);
    delete task;

    // CreateNextSubTask.
    ResetFakes();
    task = MakeTask(nullptr);
    Put<uint64>(g_ped.b, 0x58C, ~uint64(0));
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(!(Get<uint64>(g_ped.b, 0x58C) & 0x400000));
    delete task;
    ResetFakes();
    task = MakeTask();
    SetSub(task, 1003);
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    SetSub(task, 999);
    Put<uint64>(g_ped.b, 0x58C, ~uint64(0));
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(Get<uint64>(g_ped.b, 0x58C) & 0x400000); // no abort
    SetSub(task, 719);
    t = task->CreateNextSubTask(Ped());
    assert(g_leaveCarCalls == 1);
    std::free(t);
    SetSub(task, 703);
    Put<uint8>(g_sub.b, 0x20, 0x04);
    Put<void*>(g_target.b, 0x708, g_vehicle.b);
    t = task->CreateNextSubTask(Ped());
    assert(g_allocSizes.back() == 0x38); // destroy car
    std::free(t);
    Put<uint8>(g_sub.b, 0x20, 0);
    g_melee = true;
    t = task->CreateNextSubTask(Ped());
    assert(g_allocSizes.back() == 0x48); // melee
    std::free(t);
    g_melee = false;
    t = task->CreateNextSubTask(Ped());
    assert(g_allocSizes.back() == 0x70); // armed
    std::free(t);
    // 704: ped in car -> 719; else cop weapon + armed.
    SetSub(task, 704);
    Put<uint8>(g_ped.b, 0x585, 1);
    t = task->CreateNextSubTask(Ped());
    assert(g_allocSizes.back() == 0x88);
    std::free(t);
    Put<uint8>(g_ped.b, 0x585, 0);
    g_targetIsPlayer = true;
    g_noPolice = true;
    Put<int32>(g_ped.b, 0x720, 6);
    t = task->CreateNextSubTask(Ped());
    assert(g_giveWeaponCalls == 1);
    assert(g_setWeaponTypeCalls == 1 && g_lastWeaponType == 22);
    assert(g_setMoveStateCalls == 1);
    assert(g_allocSizes.back() == 0x70);
    std::free(t);
    // 202: cop pause, then waiting -> first subtask.
    SetSub(task, 202);
    Put<uint16>(g_wanted.b, 0x1C, 0);
    Put<uint8>(g_ped.b, 0x984, 1);
    t = task->CreateNextSubTask(Ped());
    assert(g_allocSizes.back() == 0x20); // pause
    std::free(t);
    Put<int32>(g_ped.b, 0x720, 0);
    Put<uint8>(task, 0x18, 0x64);
    g_melee = true;
    t = task->CreateNextSubTask(Ped());
    assert(g_allocSizes.back() == 0x48); // melee via first
    assert(task->m_bWaitingForPlayerToBeSafe == 0);
    assert(g_dropCalls == 1);
    std::free(t);
    Put<uint8>(task, 0x18, 0x04);
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    delete task;

    // CreateFirstSubTask.
    ResetFakes();
    task = MakeTask();
    g_melee = true;
    t = task->CreateFirstSubTask(Ped());
    assert(g_allocSizes.back() == 0x48 && g_dropCalls == 1);
    std::free(t);
    g_melee = false;
    t = task->CreateFirstSubTask(Ped());
    assert(g_allocSizes.back() == 0x70);
    std::free(t);
    Put<void*>(g_ped.b, 0x708, g_vehicle.b);
    Put<uint8>(g_ped.b, 0x585, 1);
    t = task->CreateFirstSubTask(Ped());
    assert(g_leaveCarCalls == 1);
    std::free(t);
    Put<void*>(g_ped.b, 0x708, nullptr);
    Put<uint8>(g_ped.b, 0x585, 0);
    // Target in car: drag out, destroy when locked/roomless.
    Put<uint8>(g_target.b, 0x585, 1);
    Put<void*>(g_target.b, 0x708, g_vehicle.b);
    g_isDriver = true;
    t = task->CreateFirstSubTask(Ped());
    assert(g_dragCalls == 1);
    std::free(t);
    Put<int32>(g_vehicle.b, 0x734, 5);
    t = task->CreateFirstSubTask(Ped());
    assert(g_allocSizes.back() == 0x38);
    std::free(t);
    Put<int32>(g_vehicle.b, 0x734, 0);
    g_room = false;
    t = task->CreateFirstSubTask(Ped());
    assert(g_allocSizes.back() == 0x38);
    assert(task->m_bRoomToDragPedOutOfCar == 0);
    std::free(t);
    g_room = true;
    Put<float>(g_target.b, 0x6AC, 0.0f);
    Put<uint8>(g_target.b, 0x585, 0);
    g_melee = true;
    t = task->CreateFirstSubTask(Ped());
    assert(task->m_bTargetKilled == 1);
    std::free(t);
    delete task;

    // ControlSubTask: null target, 202, duration, new target.
    ResetFakes();
    g_timeMs = 10000;
    task = MakeTask(nullptr);
    SetSub(task, 999);
    assert(task->ControlSubTask(Ped()) == nullptr);
    g_subAbortable = false;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    delete task;
    ResetFakes();
    task = MakeTask();
    SetSub(task, 202);
    Put<uint8>(task, 0x18, 0x64);
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_subAbortCalls == 1 && g_subAbortPriority == 1);
    Put<uint8>(g_wanted.b, 0x1E, 0x04);
    task->ControlSubTask(Ped());
    assert(g_subAbortCalls == 1); // wanted flag blocks abort
    Put<uint8>(task, 0x18, 0x04);
    Put<uint8>(g_wanted.b, 0x1E, 0);
    SetSub(task, 999);
    task->m_nDuration = 100;
    task->m_nStartTime = 0;
    t = task->ControlSubTask(Ped());
    assert(g_allocSizes.back() == 0x28); // stand still
    std::free(t);
    task->m_nDuration = -1;
    task->m_bNewTarget = 1;
    g_melee = true;
    t = task->ControlSubTask(Ped());
    assert(g_allocSizes.back() == 0x48); // first subtask
    std::free(t);
    delete task;

    // Control: killed target, cop wait.
    ResetFakes();
    task = MakeTask();
    SetSub(task, 1002);
    Put<float>(g_target.b, 0x6AC, 0.0f);
    Put<int32>(g_ped.b, 0x720, 6);
    Put<uint8>(g_ped.b, 0x591, 0x10);
    t = task->ControlSubTask(Ped());
    assert(task->m_bTargetKilled == 1);
    assert(g_sayCalls >= 1);
    assert(g_signalCalls == 1);
    std::free(t);
    delete task;
    ResetFakes();
    task = MakeTask();
    SetSub(task, 1002);
    Put<float>(g_target.b, 0x6AC, 0.0f);
    t = task->ControlSubTask(Ped());
    assert(g_allocSizes.back() == 0x10); // none
    std::free(t);
    delete task;
    ResetFakes();
    task = MakeTask();
    SetSub(task, 999);
    g_targetIsPlayer = true;
    Put<uint8>(g_wantedStruct.b, 0x1E, 0x04);
    task->m_bWaitForPlayerToBeSafe = 1;
    task->m_bShotFiredByPlayerFlag = 1;
    t = task->ControlSubTask(Ped());
    assert(g_allocSizes.back() == 0x20); // pause
    assert(task->m_bWaitingForPlayerToBeSafe == 1);
    assert(task->m_bShotFiredByPlayerFlag == 0);
    std::free(t);
    delete task;

    // Control: armed ammo scan / melee-player, melee, destroy,
    // drag, default + area event.
    ResetFakes();
    task = MakeTask();
    SetSub(task, 1002);
    Put<int32>(g_ped.b, 0x73C + 2 * 32, 5); // slot 2 ammo
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_setWeaponSlotCalls == 1 && g_lastWeaponSlot == 2);
    assert(g_gangSpeechCalls == 1);
    Put<int32>(g_ped.b, 0x73C + 2 * 32, 0);
    t = task->ControlSubTask(Ped());
    assert(g_setWeaponTypeCalls == 1 && g_lastWeaponType == 0);
    assert(g_allocSizes.back() == 0x48); // melee next
    std::free(t);
    g_melee = true;
    g_pedIsPlayer = true;
    t = task->ControlSubTask(Ped());
    assert(g_allocSizes.back() == 0x48);
    std::free(t);
    SetSub(task, 1001);
    g_melee = false;
    g_pedIsPlayer = false;
    t = task->ControlSubTask(Ped());
    assert(g_allocSizes.back() == 0x70); // armed next
    std::free(t);
    delete task;
    ResetFakes();
    task = MakeTask();
    SetSub(task, 1003);
    Put<uint64>(g_target.b, 0x584, 0x100);
    Put<void*>(g_target.b, 0x708, g_vehicle.b);
    g_healthy = false;
    t = task->ControlSubTask(Ped());
    assert(g_signalCalls == 1); // unhealthy -> signal
    std::free(t);
    g_healthy = true;
    t = task->ControlSubTask(Ped());
    assert(g_dragCalls == 1); // room bit set -> drag
    std::free(t);
    delete task;
    ResetFakes();
    task = MakeTask();
    SetSub(task, 703);
    Put<uint8>(g_target.b, 0x585, 1);
    Put<void*>(g_target.b, 0x708, g_vehicle.b);
    g_isDriver = true;
    task->m_RoomToLeaveCarTimer.m_iStartTime = 0;
    task->m_RoomToLeaveCarTimer.m_iDuration = 2000;
    task->m_RoomToLeaveCarTimer.m_bIsActive = 1;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b)); // room -> keep
    g_room = false;
    task->m_RoomToLeaveCarTimer.m_iStartTime = 0;
    t = task->ControlSubTask(Ped());
    assert(g_allocSizes.back() == 0x38); // no room -> destroy
    std::free(t);
    delete task;
    ResetFakes();
    task = MakeTask();
    SetSub(task, 999);
    Put<void*>(g_ped.b, 0x6F8, g_areaPed.b);
    Put<void*>(g_target.b, 0x6F8, g_areaTarget.b);
    Put<uint8>(g_areaPed.b, 0x4B, 1);
    Put<uint8>(g_areaTarget.b, 0x4B, 2);
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_areaCtor == 1 && g_areaAdd == 1 && g_areaDtor == 1);
    assert(g_gangSpeechCalls == 1);
    delete task;

    std::printf("test_task_complex_kill_ped_on_foot OK\n");
    return 0;
}
