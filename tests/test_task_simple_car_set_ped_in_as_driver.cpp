// Host tests for CTaskSimpleCarSetPedInAsDriver
// (source/game/Task/TaskSimpleCarSetPedInAsDriver.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front,
// out-of-line), unreversed base/storage stubs are strong
// so they beat the weak inert ones in
// tests/collision_stubs.cpp. No libc/libm/std:: stubs;
// base typeinfo / leader-event vtable stand-ins follow
// the other task tests (foreign classes, not this one).
// Reversed != verified: these tests pin the behaviour
// read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleCarSetPedInAsDriver.h"
#include "game/Task/TaskSimpleCarSetPedOut.h"

namespace {
struct Raw {
    alignas(8) char b[0x1000];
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

Raw g_vehicle, g_ped, g_driver, g_oldVehicle, g_intel,
    g_driverIntel, g_group, g_playerInfo, g_pedMatrix,
    g_vehicleMatrix, g_utility, g_foundTask, g_playerPed,
    g_eventGroup;
void* g_pedVtable[32];

std::vector<std::size_t> g_taskAllocs, g_eventAllocs;
int g_deleteCalls = 0, g_baseCtor = 0, g_baseDtor = 0;
int g_register = 0, g_cleanup = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
std::vector<int32> g_findTypes;
void* g_findManager = nullptr;
int32 g_findHitType = -1;
int g_doorCalls = 0;
int32 g_doorResult = 7;
int g_outCtor = 0, g_outProcess = 0, g_outDtor = 0;
void* g_outVehicle = nullptr;
int32 g_outDoor = -1;
bool g_outSwitch = false, g_outWarping = false;
void* g_outPed = nullptr;
bool g_groupResult = false, g_leaderResult = false;
int g_editableCtor = 0, g_groupEventCtor = 0, g_groupAdd = 0,
    g_groupEventDtor = 0;
void* g_groupEventPed = nullptr;
void* g_groupEventInner = nullptr;
void* g_groupAddThis = nullptr;
int g_setDriver = 0;
bool g_isPlayer = false;
int g_isPlayerCalls = 0, g_clearAdrenaline = 0;
int g_findPlayerCalls = 0;
int32 g_findPlayerArg = 0;
int g_reportCrime = 0;
int32 g_crimeType = -1;
void* g_crimeEntity = nullptr;
void* g_crimePed = nullptr;
int g_updateStat = 0, g_setMove = 0, g_setPedState = 0;
int32 g_moveArg = -1, g_pedStateArg = -1;
int g_slot24 = 0;
int g_clearGettingIn = 0;
uint8 g_clearGettingInArg = 0;
int g_removeGetIn = 0, g_addInCar = 0, g_removeWeapon = 0;
bool g_addInCarArg = false;
int32 g_removeWeaponArg = -1;
int g_carDriveCtor = 0;
void* g_carDriveVehicle = nullptr;
void* g_carDriveUtility = nullptr;
bool g_carDriveArg = true;
int g_setTask = 0;
void* g_setTaskManager = nullptr;
void* g_setTaskTask = nullptr;
int32 g_setTaskSlot = -1;
bool g_setTaskArg = true;
bool g_isLaw = false;
int g_copCtor = 0, g_copDtor = 0, g_eventGroupAdd = 0;
bool g_eventGroupAddArg = true;

void Slot24(void*) { ++g_slot24; }

void Reset() {
    for (Raw* r : {&g_vehicle, &g_ped, &g_driver, &g_oldVehicle,
                   &g_intel, &g_driverIntel, &g_group,
                   &g_playerInfo, &g_pedMatrix, &g_vehicleMatrix,
                   &g_utility, &g_foundTask, &g_playerPed,
                   &g_eventGroup})
        std::memset(r->b, 0, sizeof(r->b));
    std::memset(g_pedVtable, 0, sizeof(g_pedVtable));
    g_pedVtable[24] = reinterpret_cast<void*>(&Slot24);
    Put<void*>(g_ped.b, 0, g_pedVtable);
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    Put<void*>(g_ped.b, 0x540, g_playerInfo.b);
    Put<void*>(g_driver.b, 0x538, g_driverIntel.b);
    g_taskAllocs.clear();
    g_eventAllocs.clear();
    g_deleteCalls = g_baseCtor = g_baseDtor = 0;
    g_register = g_cleanup = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_findTypes.clear();
    g_findManager = nullptr;
    g_findHitType = -1;
    g_doorCalls = 0;
    g_doorResult = 7;
    g_outCtor = g_outProcess = g_outDtor = 0;
    g_outVehicle = nullptr;
    g_outDoor = -1;
    g_outSwitch = g_outWarping = false;
    g_outPed = nullptr;
    g_groupResult = g_leaderResult = false;
    g_editableCtor = g_groupEventCtor = g_groupAdd = 0;
    g_groupEventDtor = 0;
    g_groupEventPed = g_groupEventInner = g_groupAddThis = nullptr;
    g_setDriver = 0;
    g_isPlayer = false;
    g_isPlayerCalls = g_clearAdrenaline = 0;
    g_findPlayerCalls = 0;
    g_findPlayerArg = 0;
    g_reportCrime = 0;
    g_crimeType = -1;
    g_crimeEntity = g_crimePed = nullptr;
    g_updateStat = g_setMove = g_setPedState = 0;
    g_moveArg = g_pedStateArg = -1;
    g_slot24 = 0;
    g_clearGettingIn = 0;
    g_clearGettingInArg = 0;
    g_removeGetIn = g_addInCar = g_removeWeapon = 0;
    g_addInCarArg = false;
    g_removeWeaponArg = -1;
    g_carDriveCtor = 0;
    g_carDriveVehicle = g_carDriveUtility = nullptr;
    g_carDriveArg = true;
    g_setTask = 0;
    g_setTaskManager = g_setTaskTask = nullptr;
    g_setTaskSlot = -1;
    g_setTaskArg = true;
    g_isLaw = false;
    g_copCtor = g_copDtor = g_eventGroupAdd = 0;
    g_eventGroupAddArg = true;
}
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
using Self = CTaskSimpleCarSetPedInAsDriver;
} // namespace

extern "C" {
// Strong: base not reversed yet / storage observed here,
// weak inert stubs exist in tests/collision_stubs.cpp.
void FakeBaseCtor(void*) asm("_ZN11CTaskSimpleC2Ev");
void FakeBaseCtor(void* self) {
    ++g_baseCtor;
    Put<void*>(self, 8, nullptr);
}
void FakeBaseDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void FakeBaseDtor(void*) { ++g_baseDtor; }
void* FakeTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* FakeTaskNew(std::size_t size) {
    g_taskAllocs.push_back(size);
    return std::malloc(size);
}
void FakeTaskDelete(void* ptr) asm("_ZN5CTaskdlEPv");
void FakeTaskDelete(void* ptr) {
    ++g_deleteCalls;
    std::free(ptr);
}
void* FakeFindPlayerPed(int32 index) asm("_Z13FindPlayerPedi");
void* FakeFindPlayerPed(int32 index) {
    ++g_findPlayerCalls;
    g_findPlayerArg = index;
    return g_playerPed.b;
}
void FakeReportCrime(int32 type, void* entity, void* ped)
    asm("_ZN6CCrime11ReportCrimeE10eCrimeTypeP7CEntityP4CPed");
void FakeReportCrime(int32 type, void* entity, void* ped) {
    ++g_reportCrime;
    g_crimeType = type;
    g_crimeEntity = entity;
    g_crimePed = ped;
}
void* FakeGetEventGlobalGroup() asm("_Z19GetEventGlobalGroupv");
void* FakeGetEventGlobalGroup() { return g_eventGroup.b; }
// Inherited vtable slots (base not reversed yet).
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimpleTask(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimpleTask(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return true; }
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
// Foreign stand-ins, like the other task tests.
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
char leaderVtable[0x100] asm("_ZTV30CEventLeaderEnteredCarAsDriver");

// Weak: already reversed.
__attribute__((weak)) void FakeRegister(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void FakeRegister(void* entity, void** ref) {
    ++g_register;
    g_registerEntity = entity;
    g_registerRef = ref;
}
__attribute__((weak)) void FakeCleanup(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void FakeCleanup(void*, void**) {
    ++g_cleanup;
}
__attribute__((weak)) void* FakeFindActive(const void* manager,
                                           int32 type)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
__attribute__((weak)) void* FakeFindActive(const void* manager,
                                           int32 type) {
    g_findManager = const_cast<void*>(manager);
    g_findTypes.push_back(type);
    return type == g_findHitType ? g_foundTask.b : nullptr;
}
__attribute__((weak)) int32 FakeDoor(const void*, const void*)
    asm("_ZN13CCarEnterExit23ComputeTargetDoorToExitERK8CVehicle"
        "RK4CPed");
__attribute__((weak)) int32 FakeDoor(const void*, const void*) {
    ++g_doorCalls;
    return g_doorResult;
}
__attribute__((weak)) void* FakeOutCtor(void* mem, void* vehicle,
                                        int32 door, bool sw)
    asm("_ZN23CTaskSimpleCarSetPedOutC1EP8CVehicleib");
__attribute__((weak)) void* FakeOutCtor(void* mem, void* vehicle,
                                        int32 door, bool sw) {
    ++g_outCtor;
    g_outVehicle = vehicle;
    g_outDoor = door;
    g_outSwitch = sw;
    // Mirror the real ctor's field writes so the warping
    // byte can be observed at ProcessPed time.
    Put<void*>(mem, 0x10, vehicle);
    Put<int32>(mem, 0x18, door);
    Put<uint8>(mem, 0x1C, sw ? 1 : 0);
    Put<uint8>(mem, 0x1D, 0);
    return mem;
}
__attribute__((weak)) bool FakeOutProcess(void* self, void* ped)
    asm("_ZN23CTaskSimpleCarSetPedOut10ProcessPedEP4CPed");
__attribute__((weak)) bool FakeOutProcess(void* self, void* ped) {
    ++g_outProcess;
    g_outPed = ped;
    g_outWarping = Get<uint8>(self, 0x1D) != 0;
    return true;
}
__attribute__((weak)) void FakeOutDtor(void*)
    asm("_ZN23CTaskSimpleCarSetPedOutD1Ev");
__attribute__((weak)) void FakeOutDtor(void*) { ++g_outDtor; }
__attribute__((weak)) void* FakeGetGroup(const void*)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
__attribute__((weak)) void* FakeGetGroup(const void*) {
    return g_groupResult ? g_group.b : nullptr;
}
__attribute__((weak)) bool FakeIsLeader(const void*, const void*)
    asm("_ZNK19CPedGroupMembership8IsLeaderEPK4CPed");
__attribute__((weak)) bool FakeIsLeader(const void*, const void*) {
    return g_leaderResult;
}
__attribute__((weak)) void* FakeEventNew(std::size_t size)
    asm("_ZN6CEventnwEm");
__attribute__((weak)) void* FakeEventNew(std::size_t size) {
    g_eventAllocs.push_back(size);
    return std::malloc(size);
}
__attribute__((weak)) void* FakeEditableCtor(void* mem)
    asm("_ZN22CEventEditableResponseC2Ev");
__attribute__((weak)) void* FakeEditableCtor(void* mem) {
    ++g_editableCtor;
    return mem;
}
__attribute__((weak)) void* FakeGroupEventCtor(void* mem, void* ped,
                                               void* event)
    asm("_ZN16CEventGroupEventC1EP4CPedP6CEvent");
__attribute__((weak)) void* FakeGroupEventCtor(void* mem, void* ped,
                                               void* event) {
    ++g_groupEventCtor;
    g_groupEventPed = ped;
    g_groupEventInner = event;
    return mem;
}
__attribute__((weak)) void FakeGroupAdd(void* self, void*)
    asm("_ZN21CPedGroupIntelligence8AddEventER6CEvent");
__attribute__((weak)) void FakeGroupAdd(void* self, void*) {
    ++g_groupAdd;
    g_groupAddThis = self;
}
__attribute__((weak)) void FakeGroupEventDtor(void*)
    asm("_ZN16CEventGroupEventD1Ev");
__attribute__((weak)) void FakeGroupEventDtor(void*) {
    ++g_groupEventDtor;
}
__attribute__((weak)) void FakeSetDriver(void*, void*)
    asm("_ZN8CVehicle9SetDriverEP4CPed");
__attribute__((weak)) void FakeSetDriver(void*, void*) {
    ++g_setDriver;
}
__attribute__((weak)) bool FakeIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool FakeIsPlayer(const void*) {
    ++g_isPlayerCalls;
    return g_isPlayer;
}
__attribute__((weak)) void FakeClearAdrenaline(void*)
    asm("_ZN10CPlayerPed15ClearAdrenalineEv");
__attribute__((weak)) void FakeClearAdrenaline(void*) {
    ++g_clearAdrenaline;
}
__attribute__((weak)) void FakeUpdateStat(void*)
    asm("_ZN4CPed25UpdateStatEnteringVehicleEv");
__attribute__((weak)) void FakeUpdateStat(void*) { ++g_updateStat; }
__attribute__((weak)) void FakeSetMove(void*, int32 state)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
__attribute__((weak)) void FakeSetMove(void*, int32 state) {
    ++g_setMove;
    g_moveArg = state;
}
__attribute__((weak)) void FakeSetPedState(void*, int32 state)
    asm("_ZN4CPed11SetPedStateE9ePedState");
__attribute__((weak)) void FakeSetPedState(void*, int32 state) {
    ++g_setPedState;
    g_pedStateArg = state;
}
__attribute__((weak)) void FakeClearGettingIn(void*, uint8 flags)
    asm("_ZN8CVehicle19ClearGettingInFlagsEh");
__attribute__((weak)) void FakeClearGettingIn(void*, uint8 flags) {
    ++g_clearGettingIn;
    g_clearGettingInArg = flags;
}
__attribute__((weak)) void FakeRemoveGetIn(const void*)
    asm("_ZN13CCarEnterExit16RemoveGetInAnimsERK4CPed");
__attribute__((weak)) void FakeRemoveGetIn(const void*) {
    ++g_removeGetIn;
}
__attribute__((weak)) void FakeAddInCar(const void*, void*, bool arg)
    asm("_ZN13CCarEnterExit12AddInCarAnimERK8CVehicleP4CPedb");
__attribute__((weak)) void FakeAddInCar(const void*, void*,
                                        bool arg) {
    ++g_addInCar;
    g_addInCarArg = arg;
}
__attribute__((weak)) void FakeRemoveWeapon(void*, int32 arg)
    asm("_ZN4CPed31RemoveWeaponWhenEnteringVehicleEi");
__attribute__((weak)) void FakeRemoveWeapon(void*, int32 arg) {
    ++g_removeWeapon;
    g_removeWeaponArg = arg;
}
__attribute__((weak)) void* FakeCarDriveCtor(void* mem, void* vehicle,
                                             void* utility, bool arg)
    asm("_ZN19CTaskSimpleCarDriveC1EP8CVehicleP28"
        "CTaskUtilityLineUpPedWithCarb");
__attribute__((weak)) void* FakeCarDriveCtor(void* mem, void* vehicle,
                                             void* utility,
                                             bool arg) {
    ++g_carDriveCtor;
    g_carDriveVehicle = vehicle;
    g_carDriveUtility = utility;
    g_carDriveArg = arg;
    return mem;
}
__attribute__((weak)) void FakeSetTask(void* manager, void* task,
                                       int32 slot, bool arg)
    asm("_ZN12CTaskManager7SetTaskEP5CTaskib");
__attribute__((weak)) void FakeSetTask(void* manager, void* task,
                                       int32 slot, bool arg) {
    ++g_setTask;
    g_setTaskManager = manager;
    g_setTaskTask = task;
    g_setTaskSlot = slot;
    g_setTaskArg = arg;
}
__attribute__((weak)) bool FakeIsLaw(const void*)
    asm("_ZNK8CVehicle23IsLawEnforcementVehicleEv");
__attribute__((weak)) bool FakeIsLaw(const void*) { return g_isLaw; }
__attribute__((weak)) void* FakeCopCtor(void* mem, void*, void*)
    asm("_ZN23CEventCopCarBeingStolenC1EP4CPedP8CVehicle");
__attribute__((weak)) void* FakeCopCtor(void* mem, void*, void*) {
    ++g_copCtor;
    return mem;
}
__attribute__((weak)) void FakeEventGroupAdd(void*, void*, bool arg)
    asm("_ZN11CEventGroup3AddER6CEventb");
__attribute__((weak)) void FakeEventGroupAdd(void*, void*,
                                             bool arg) {
    ++g_eventGroupAdd;
    g_eventGroupAddArg = arg;
}
__attribute__((weak)) void FakeCopDtor(void*)
    asm("_ZN23CEventCopCarBeingStolenD1Ev");
__attribute__((weak)) void FakeCopDtor(void*) { ++g_copDtor; }
} // extern "C"

int main() {
    // Ctor/dtor, type, MakeAbortable, inline setters.
    Reset();
    {
        Self task(Vehicle(),
                  reinterpret_cast<CTaskUtilityLineUpPedWithCar*>(
                      g_utility.b));
        assert(!task.m_bIsFinished && !task.m_pAnim);
        assert(task.m_pTargetVehicle == Vehicle());
        assert(task.m_pUtility ==
               reinterpret_cast<CTaskUtilityLineUpPedWithCar*>(
                   g_utility.b));
        assert(!task.m_bWarpingInToCar && !task.m_nDoorFlagsToClear &&
               !task.m_nNumGettingInToClear);
        assert(g_register == 1 && g_registerEntity == g_vehicle.b);
        assert(g_registerRef ==
               reinterpret_cast<void**>(&task.m_pTargetVehicle));
        assert(task.GetTaskType() == 812);
        assert(!task.MakeAbortable(Ped(), 3, nullptr));
        task.SetIsWarpingPedIntoCar();
        task.SetDoorFlagsToClear(0x5A);
        task.SetNumGettingInToClear(3);
        assert(task.m_bWarpingInToCar &&
               task.m_nDoorFlagsToClear == 0x5A &&
               task.m_nNumGettingInToClear == 3);
    }
    assert(g_cleanup == 1 && g_baseDtor == 1);
    Reset();
    {
        Self task(nullptr, nullptr); // no register/cleanup
        assert(g_register == 0);
    }
    assert(g_cleanup == 0);

    // Clone copies only 0x30..0x32.
    Reset();
    {
        Self task(Vehicle(), nullptr);
        task.m_bIsFinished = true;
        task.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(g_utility.b);
        task.m_bWarpingInToCar = true;
        task.m_nDoorFlagsToClear = 9;
        task.m_nNumGettingInToClear = 4;
        CTask* raw = task.Clone();
        Self* clone = static_cast<Self*>(raw);
        assert(g_taskAllocs.size() == 1 && g_taskAllocs[0] == 0x38);
        assert(!clone->m_bIsFinished && !clone->m_pAnim);
        assert(clone->m_pTargetVehicle == Vehicle());
        assert(clone->m_bWarpingInToCar &&
               clone->m_nDoorFlagsToClear == 9 &&
               clone->m_nNumGettingInToClear == 4);
        delete clone;
        assert(g_deleteCalls == 1);
    }

    // Plain NPC path, empty driver seat.
    Reset();
    Put<void*>(g_ped.b, 0x708, g_oldVehicle.b);
    Put<float>(g_ped.b, 0x6C4, 1.25f);
    Put<uint64>(g_ped.b, 0x28, 0xFF);
    Put<int16>(g_vehicle.b, 0x59C, -1);
    Put<uint8>(g_vehicle.b, 0x5A, 0xE5);
    Put<uint8>(g_vehicle.b, 0x5E9, 10);
    {
        Self task(Vehicle(),
                  reinterpret_cast<CTaskUtilityLineUpPedWithCar*>(
                      g_utility.b));
        task.m_nDoorFlagsToClear = 0x33;
        task.m_nNumGettingInToClear = 4;
        g_register = 0;
        assert(task.ProcessPed(Ped()));
    }
    assert(g_cleanup >= 1); // old ped vehicle released
    assert(Get<void*>(g_ped.b, 0x708) == g_vehicle.b);
    assert(Get<float>(g_ped.b, 0x6C8) == 1.25f);
    assert(g_findTypes.empty() && g_outCtor == 0);
    assert(g_setDriver == 1);
    assert(Get<uint64>(g_ped.b, 0x584) & 0x100);
    assert(Get<uint64>(g_ped.b, 0x584) & 0x2000);
    assert(g_isPlayerCalls == 4 && g_clearAdrenaline == 0);
    assert(g_reportCrime == 0 && g_copCtor == 0);
    assert(g_updateStat == 1 && g_setMove == 1 && g_moveArg == 0);
    assert(g_slot24 == 1);
    assert(Get<uint64>(g_ped.b, 0x28) == 0xFE);
    assert(Get<int16>(g_vehicle.b, 0x59C) == 15000);
    assert(Get<uint64>(g_vehicle.b, 0x568) & 0x10);
    assert(g_setPedState == 1 && g_pedStateArg == 50);
    assert(Get<uint8>(g_vehicle.b, 0x5A) == (0x05 | 0x18));
    assert(g_clearGettingIn == 1 && g_clearGettingInArg == 0x33);
    assert(Get<uint8>(g_vehicle.b, 0x5E9) == 6);
    assert(g_removeGetIn == 1 && g_addInCar == 1 && g_addInCarArg);
    assert(g_removeWeapon == 1 && g_removeWeaponArg == 0);
    assert(g_taskAllocs.size() == 1 && g_taskAllocs[0] == 0x78);
    assert(g_carDriveCtor == 1 &&
           g_carDriveVehicle == g_vehicle.b &&
           g_carDriveUtility == g_utility.b && !g_carDriveArg);
    assert(g_setTask == 1 &&
           g_setTaskManager == g_intel.b + 8 && g_setTaskSlot == 4 &&
           !g_setTaskArg && g_setTaskTask != nullptr);
    std::free(g_setTaskTask);

    // Different driver, no active guard task: warped out.
    Reset();
    Put<void*>(g_vehicle.b, 0x5A0, g_driver.b);
    {
        Self task(Vehicle(), nullptr);
        assert(task.ProcessPed(Ped()));
    }
    assert(g_findTypes.size() == 4 && g_findTypes[0] == 704 &&
           g_findTypes[1] == 824 && g_findTypes[2] == 705 &&
           g_findTypes[3] == 826);
    assert(g_findManager == g_driverIntel.b + 8);
    assert(g_doorCalls == 1 && g_outCtor == 1 &&
           g_outVehicle == g_vehicle.b && g_outDoor == 7 &&
           g_outSwitch && g_outWarping && g_outProcess == 1 &&
           g_outPed == g_driver.b && g_outDtor == 1);
    std::free(g_setTaskTask);

    // Guard task active (705): short-circuit, no eviction.
    Reset();
    Put<void*>(g_vehicle.b, 0x5A0, g_driver.b);
    g_findHitType = 705;
    {
        Self task(Vehicle(), nullptr);
        assert(task.ProcessPed(Ped()));
    }
    assert(g_findTypes.size() == 3 && g_outCtor == 0);
    std::free(g_setTaskTask);

    // Driver is the ped itself: no checks at all.
    Reset();
    Put<void*>(g_vehicle.b, 0x5A0, g_ped.b);
    {
        Self task(Vehicle(), nullptr);
        assert(task.ProcessPed(Ped()));
    }
    assert(g_findTypes.empty() && g_outCtor == 0);
    std::free(g_setTaskTask);

    // Warping: position copied, utility nulled for drive.
    Reset();
    Put<void*>(g_vehicle.b, 0x18, g_vehicleMatrix.b);
    Put<float>(g_vehicleMatrix.b, 0x30, 1.0f);
    Put<float>(g_vehicleMatrix.b, 0x34, 2.0f);
    Put<float>(g_vehicleMatrix.b, 0x38, 3.0f);
    {
        Self task(Vehicle(),
                  reinterpret_cast<CTaskUtilityLineUpPedWithCar*>(
                      g_utility.b));
        task.m_bWarpingInToCar = true;
        assert(task.ProcessPed(Ped()));
    }
    assert(Get<float>(g_ped.b, 0x8) == 1.0f &&
           Get<float>(g_ped.b, 0xC) == 2.0f &&
           Get<float>(g_ped.b, 0x10) == 3.0f);
    assert(g_carDriveUtility == nullptr);
    std::free(g_setTaskTask);

    // Group leader: leader event posted to group intel.
    Reset();
    g_groupResult = true;
    g_leaderResult = true;
    {
        Self task(Vehicle(), nullptr);
        assert(task.ProcessPed(Ped()));
    }
    assert(g_eventAllocs.size() == 1 && g_eventAllocs[0] == 0x20);
    assert(g_editableCtor == 1 && g_groupEventCtor == 1 &&
           g_groupEventPed == g_ped.b &&
           g_groupEventInner != nullptr);
    assert(Get<void*>(g_groupEventInner, 0x18) == g_vehicle.b);
    assert(g_groupAdd == 1 && g_groupAddThis == g_group.b + 0x60);
    assert(g_groupEventDtor == 1);
    std::free(g_groupEventInner);
    std::free(g_setTaskTask);

    // Group present but +0x68 occupied: no event.
    Reset();
    g_groupResult = true;
    g_leaderResult = true;
    Put<void*>(g_group.b, 0x68, g_utility.b);
    {
        Self task(Vehicle(), nullptr);
        assert(task.ProcessPed(Ped()));
    }
    assert(g_eventAllocs.empty() && g_groupAdd == 0);
    std::free(g_setTaskTask);

    // Player in a law vehicle: adrenaline, crime, cop
    // event, byte +0x5A masked to low bits.
    Reset();
    g_isPlayer = true;
    g_isLaw = true;
    Put<uint8>(g_vehicle.b, 0x5A, 0xE5);
    {
        Self task(Vehicle(), nullptr);
        assert(task.ProcessPed(Ped()));
    }
    assert(Get<uint8>(g_playerInfo.b, 0xA9) == 1);
    assert(g_clearAdrenaline == 1);
    assert(Get<uint64>(g_vehicle.b, 0x568) & 0x20000);
    assert(g_findPlayerCalls == 1 && g_findPlayerArg == -1);
    assert(g_reportCrime == 1 && g_crimeType == 6 &&
           g_crimeEntity == g_vehicle.b &&
           g_crimePed == g_playerPed.b);
    assert(Get<uint8>(g_vehicle.b, 0x5A) == 0x05);
    assert(g_copCtor == 1 && g_eventGroupAdd == 1 &&
           !g_eventGroupAddArg && g_copDtor == 1);
    std::free(g_setTaskTask);

    // Player again with bit 17 already set: no crime.
    Reset();
    g_isPlayer = true;
    Put<uint64>(g_vehicle.b, 0x568, 0x20000);
    {
        Self task(Vehicle(), nullptr);
        assert(task.ProcessPed(Ped()));
    }
    assert(g_reportCrime == 0 && g_findPlayerCalls == 0);
    std::free(g_setTaskTask);

    // Non-player byte quirk: (byte&0xF8)==0x10 and ped
    // byte +0x548 != 2 leaves the byte untouched; ==2
    // rewrites it; vehicle type 6 picks 0x38.
    Reset();
    Put<uint8>(g_vehicle.b, 0x5A, 0x15);
    Put<uint8>(g_ped.b, 0x548, 1);
    {
        Self task(Vehicle(), nullptr);
        assert(task.ProcessPed(Ped()));
    }
    assert(Get<uint8>(g_vehicle.b, 0x5A) == 0x15);
    std::free(g_setTaskTask);
    Reset();
    Put<uint8>(g_vehicle.b, 0x5A, 0x15);
    Put<uint8>(g_ped.b, 0x548, 2);
    Put<int32>(g_vehicle.b, 0x738, 6);
    {
        Self task(Vehicle(), nullptr);
        assert(task.ProcessPed(Ped()));
    }
    assert(Get<uint8>(g_vehicle.b, 0x5A) == (0x05 | 0x38));
    std::free(g_setTaskTask);

    // Flag bit 4 inverts bit 41; bit 13 cleared only for
    // byte +0x569 bit 1 with model != 0x1AF.
    Reset();
    Put<uint64>(g_vehicle.b, 0x568, uint64(0x20000000000) | 0x10);
    Put<uint8>(g_vehicle.b, 0x569, 2);
    Put<uint16>(g_vehicle.b, 0x32, 0x123);
    Put<uint64>(g_ped.b, 0x584, 0x2000);
    {
        Self task(Vehicle(), nullptr);
        assert(task.ProcessPed(Ped()));
    }
    assert(!(Get<uint64>(g_vehicle.b, 0x568) & 0x10));
    assert(!(Get<uint64>(g_ped.b, 0x584) & 0x2000));
    std::free(g_setTaskTask);
    Reset();
    Put<uint8>(g_vehicle.b, 0x569, 2);
    Put<uint16>(g_vehicle.b, 0x32, 0x1AF);
    {
        Self task(Vehicle(), nullptr);
        assert(task.ProcessPed(Ped()));
    }
    assert(Get<uint64>(g_ped.b, 0x584) & 0x2000);
    std::free(g_setTaskTask);

    std::printf("test_task_simple_car_set_ped_in_as_driver OK\n");
    return 0;
}
