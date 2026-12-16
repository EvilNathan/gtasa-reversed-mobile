// Host tests for CTaskSimpleCarSetPedInAsPassenger
// (source/game/Task/TaskSimpleCarSetPedInAsPassenger.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front,
// out-of-line declaration), the not-yet-reversed base
// CTaskSimple/CTask stubs are strong so they beat the
// weak inert ones in tests/collision_stubs.cpp, and the
// three unmapped externals (FindPlayerPed, ReportCrime,
// utility ProcessPed) are strong for the same reason.
// No libc/libm/std::/new/delete/vtable/typeinfo stubs
// beyond the base-class typeinfo stand-in the other task
// tests use (foreign base, not this class); the vptr is
// never asserted. Reversed != verified: these tests pin
// the behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "game/Task/TaskSimpleCarSetPedInAsPassenger.h"

namespace {
struct Raw {
    alignas(8) char b[0x1000];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value,
                sizeof(T));
}
template <typename T>
T Get(const void* p, int offset) {
    T value;
    std::memcpy(&value, static_cast<const char*>(p) + offset,
                sizeof(T));
    return value;
}

Raw g_vehicle, g_ped, g_occupant, g_intelligence,
    g_occIntelligence, g_extra, g_pedMatrix, g_vehicleMatrix,
    g_otherVehicle, g_foundPed, g_parent;
void* g_pedVtable[32];
void* g_parentVtable[8];
char g_utilityStorage[64];

std::vector<std::string> g_events;
std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0, g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
void* g_cleanupEntity = nullptr;
bool g_isPlayer = false;
int g_isPlayerCalls = 0, g_clearAdrenalineCalls = 0;
int g_findPlayerCalls = 0;
int32 g_findPlayerArg = 0;
int g_reportCrimeCalls = 0;
int32 g_reportCrimeType = 0;
void* g_reportCrimeEntity = nullptr;
void* g_reportCrimePed = nullptr;
int32 g_passengerIndex = 1;
int g_computeIndexCalls = 0;
int32 g_computeIndexDoor = 0;
std::vector<int32> g_findActiveTypes;
void* g_findActiveManager = nullptr;
int32 g_busyType = -1;
int g_computeDoorCalls = 0;
int32 g_exitDoor = 7;
int g_setPedOutCtorCalls = 0, g_setPedOutDtorCalls = 0;
int g_setPedOutProcessCalls = 0;
void* g_setPedOutVehicle = nullptr;
int32 g_setPedOutDoor = 0;
bool g_setPedOutSwitch = false, g_setPedOutWarping = false;
uint8 g_setPedOutTail[4] = {};
void* g_setPedOutPed = nullptr;
int g_addPassengerAtCalls = 0, g_addPassengerCalls = 0;
uint8 g_addPassengerIndex = 0;
int g_updateStatCalls = 0, g_setMoveStateCalls = 0;
int32 g_setMoveStateArg = -1;
int g_slot24Calls = 0, g_parentTypeCalls = 0;
int g_setPedStateCalls = 0;
int32 g_setPedStateArg = -1;
int g_clearGettingInCalls = 0;
uint8 g_clearGettingInArg = 0;
int g_removeWeaponCalls = 0;
int32 g_removeWeaponArg = -1;
int g_removeGetInCalls = 0, g_addInCarCalls = 0;
bool g_addInCarArg = true;
int g_utilityCalls = 0;
void* g_utilitySelf = nullptr;
void* g_utilityPed = nullptr;
void* g_utilityVehicle = nullptr;
void* g_utilityAnim = reinterpret_cast<void*>(1);
int g_carDriveCtorCalls = 0;
void* g_carDriveVehicle = nullptr;
void* g_carDriveUtility = nullptr;
bool g_carDriveAnyCar = true;
int g_setTaskCalls = 0;
void* g_setTaskManager = nullptr;
void* g_setTaskTask = nullptr;
int32 g_setTaskSlot = -1;
bool g_setTaskUnk = true;

void FakeSlot24(void*) {
    ++g_slot24Calls;
    g_events.push_back("slot24");
}
int32 FakeParentType(void*) {
    ++g_parentTypeCalls;
    g_events.push_back("parentType");
    return 999;
}

void Reset() {
    for (Raw* r :
         {&g_vehicle, &g_ped, &g_occupant, &g_intelligence,
          &g_occIntelligence, &g_extra, &g_pedMatrix,
          &g_vehicleMatrix, &g_otherVehicle, &g_foundPed,
          &g_parent})
        std::memset(r->b, 0, sizeof(r->b));
    std::memset(g_pedVtable, 0, sizeof(g_pedVtable));
    std::memset(g_parentVtable, 0, sizeof(g_parentVtable));
    g_pedVtable[24] =
        reinterpret_cast<void*>(&FakeSlot24);
    g_parentVtable[5] =
        reinterpret_cast<void*>(&FakeParentType);
    Put<void*>(g_ped.b, 0, g_pedVtable);
    Put<void*>(g_parent.b, 0, g_parentVtable);
    Put<void*>(g_ped.b, 0x538, g_intelligence.b);
    Put<void*>(g_ped.b, 0x540, g_extra.b);
    Put<void*>(g_occupant.b, 0x538, g_occIntelligence.b);
    Put<int16>(g_vehicle.b, 0x59C, -1);
    Put<uint8>(g_vehicle.b, 0x5E9, 10);
    Put<float>(g_ped.b, 0x6C4, 1.25f);
    Put<uint64>(g_ped.b, 0x28, 0xFF);
    g_events.clear();
    g_allocSizes.clear();
    g_findActiveTypes.clear();
    g_deleteCalls = g_baseCtorCalls = g_baseDtorCalls = 0;
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = g_cleanupEntity = nullptr;
    g_registerRef = nullptr;
    g_isPlayer = false;
    g_isPlayerCalls = g_clearAdrenalineCalls = 0;
    g_findPlayerCalls = g_reportCrimeCalls = 0;
    g_passengerIndex = 1;
    g_computeIndexCalls = 0;
    g_busyType = -1;
    g_computeDoorCalls = 0;
    g_exitDoor = 7;
    g_setPedOutCtorCalls = g_setPedOutDtorCalls = 0;
    g_setPedOutProcessCalls = 0;
    g_addPassengerAtCalls = g_addPassengerCalls = 0;
    g_updateStatCalls = g_setMoveStateCalls = 0;
    g_slot24Calls = g_parentTypeCalls = 0;
    g_setPedStateCalls = g_clearGettingInCalls = 0;
    g_removeWeaponCalls = g_removeGetInCalls = 0;
    g_addInCarCalls = g_utilityCalls = 0;
    g_addInCarArg = true;
    g_utilityAnim = reinterpret_cast<void*>(1);
    g_carDriveCtorCalls = g_setTaskCalls = 0;
    g_carDriveAnyCar = true;
    g_setTaskTask = nullptr;
}
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CTaskUtilityLineUpPedWithCar* Utility() {
    return reinterpret_cast<CTaskUtilityLineUpPedWithCar*>(
        g_utilityStorage);
}
using Self = CTaskSimpleCarSetPedInAsPassenger;
void FreeDriveTask() {
    std::free(g_setTaskTask);
    g_setTaskTask = nullptr;
}
} // namespace

extern "C" {
// Strong: base not reversed yet, weak inert stubs exist
// in tests/collision_stubs.cpp.
void FakeBaseCtor(void*) asm("_ZN11CTaskSimpleC2Ev");
void FakeBaseCtor(void* self) {
    ++g_baseCtorCalls;
    Put<void*>(self, 8, nullptr); // m_pParent
}
void FakeBaseDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void FakeBaseDtor(void*) { ++g_baseDtorCalls; }
void* FakeTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* FakeTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    return std::malloc(size);
}
void FakeTaskDelete(void* ptr) asm("_ZN5CTaskdlEPv");
void FakeTaskDelete(void* ptr) {
    ++g_deleteCalls;
    std::free(ptr);
}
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
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");

// Strong: unmapped, weak inert stubs in collision_stubs.
void* FakeFindPlayerPed(int32 index) asm("_Z13FindPlayerPedi");
void* FakeFindPlayerPed(int32 index) {
    ++g_findPlayerCalls;
    g_findPlayerArg = index;
    g_events.push_back("findPlayerPed");
    return g_foundPed.b;
}
void FakeReportCrime(int32 type, void* entity, void* ped)
    asm("_ZN6CCrime11ReportCrimeE10eCrimeTypeP7CEntityP4CPed");
void FakeReportCrime(int32 type, void* entity, void* ped) {
    ++g_reportCrimeCalls;
    g_reportCrimeType = type;
    g_reportCrimeEntity = entity;
    g_reportCrimePed = ped;
    g_events.push_back("reportCrime");
}
void FakeUtilityProcessPed(void* utility, void* ped,
                           void* vehicle, void* anim)
    asm("_ZN28CTaskUtilityLineUpPedWithCar10ProcessPedEP4CPed"
        "P8CVehicleP21CAnimBlendAssociation");
void FakeUtilityProcessPed(void* utility, void* ped,
                           void* vehicle, void* anim) {
    ++g_utilityCalls;
    g_utilitySelf = utility;
    g_utilityPed = ped;
    g_utilityVehicle = vehicle;
    g_utilityAnim = anim;
    g_events.push_back("utility");
}

// Weak: already reversed.
__attribute__((weak)) void FakeRegisterReference(void* entity,
                                                 void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void FakeRegisterReference(void* entity,
                                                 void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
    g_events.push_back("register");
}
__attribute__((weak)) void FakeCleanUpOldReference(void* entity,
                                                   void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void FakeCleanUpOldReference(void* entity,
                                                   void**) {
    ++g_cleanupCalls;
    g_cleanupEntity = entity;
    g_events.push_back("cleanup");
}
__attribute__((weak)) bool FakeIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool FakeIsPlayer(const void*) {
    ++g_isPlayerCalls;
    g_events.push_back("isPlayer");
    return g_isPlayer;
}
__attribute__((weak)) void FakeClearAdrenaline(void*)
    asm("_ZN10CPlayerPed15ClearAdrenalineEv");
__attribute__((weak)) void FakeClearAdrenaline(void*) {
    ++g_clearAdrenalineCalls;
    g_events.push_back("clearAdrenaline");
}
__attribute__((weak)) int32 FakeComputePassengerIndex(
    const void*, int32 door)
    asm("_ZN13CCarEnterExit32ComputePassengerIndexFromCarDoor"
        "ERK8CVehiclei");
__attribute__((weak)) int32 FakeComputePassengerIndex(
    const void*, int32 door) {
    ++g_computeIndexCalls;
    g_computeIndexDoor = door;
    g_events.push_back("computeIndex");
    return g_passengerIndex;
}
__attribute__((weak)) void* FakeFindActiveTaskByType(
    const void* manager, int32 type)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
__attribute__((weak)) void* FakeFindActiveTaskByType(
    const void* manager, int32 type) {
    g_findActiveManager = const_cast<void*>(manager);
    g_findActiveTypes.push_back(type);
    g_events.push_back("findActive");
    return type == g_busyType
               ? static_cast<void*>(g_occupant.b)
               : nullptr;
}
__attribute__((weak)) int32 FakeComputeTargetDoorToExit(
    const void*, const void*)
    asm("_ZN13CCarEnterExit23ComputeTargetDoorToExitERK8CVehicle"
        "RK4CPed");
__attribute__((weak)) int32 FakeComputeTargetDoorToExit(
    const void*, const void*) {
    ++g_computeDoorCalls;
    g_events.push_back("computeDoor");
    return g_exitDoor;
}
__attribute__((weak)) void FakeSetPedOutCtor(void* self,
                                             void* vehicle,
                                             int32 door,
                                             bool switchOff)
    asm("_ZN23CTaskSimpleCarSetPedOutC1EP8CVehicleib");
__attribute__((weak)) void FakeSetPedOutCtor(void* self,
                                             void* vehicle,
                                             int32 door,
                                             bool switchOff) {
    ++g_setPedOutCtorCalls;
    g_setPedOutVehicle = vehicle;
    g_setPedOutDoor = door;
    g_setPedOutSwitch = switchOff;
    Put<void*>(self, 0x10, vehicle);
    Put<int32>(self, 0x18, door);
    Put<uint8>(self, 0x1C, switchOff ? 1 : 0);
    for (int i = 0; i < 5; ++i)
        Put<uint8>(self, 0x1D + i, 0);
    g_events.push_back("setPedOutCtor");
}
__attribute__((weak)) void FakeSetPedOutDtor(void*)
    asm("_ZN23CTaskSimpleCarSetPedOutD1Ev");
__attribute__((weak)) void FakeSetPedOutDtor(void*) {
    ++g_setPedOutDtorCalls;
    g_events.push_back("setPedOutDtor");
}
__attribute__((weak)) bool FakeSetPedOutProcessPed(void* self,
                                                   void* ped)
    asm("_ZN23CTaskSimpleCarSetPedOut10ProcessPedEP4CPed");
__attribute__((weak)) bool FakeSetPedOutProcessPed(void* self,
                                                   void* ped) {
    ++g_setPedOutProcessCalls;
    g_setPedOutPed = ped;
    g_setPedOutWarping = Get<uint8>(self, 0x1D) != 0;
    for (int i = 0; i < 4; ++i)
        g_setPedOutTail[i] = Get<uint8>(self, 0x1E + i);
    g_events.push_back("setPedOutProcess");
    return true;
}
__attribute__((weak)) void FakeAddPassengerAt(void*, void*,
                                              uint8 index)
    asm("_ZN8CVehicle12AddPassengerEP4CPedh");
__attribute__((weak)) void FakeAddPassengerAt(void*, void*,
                                              uint8 index) {
    ++g_addPassengerAtCalls;
    g_addPassengerIndex = index;
    g_events.push_back("addPassengerAt");
}
__attribute__((weak)) void FakeAddPassenger(void*, void*)
    asm("_ZN8CVehicle12AddPassengerEP4CPed");
__attribute__((weak)) void FakeAddPassenger(void*, void*) {
    ++g_addPassengerCalls;
    g_events.push_back("addPassenger");
}
__attribute__((weak)) void FakeUpdateStat(void*)
    asm("_ZN4CPed25UpdateStatEnteringVehicleEv");
__attribute__((weak)) void FakeUpdateStat(void*) {
    ++g_updateStatCalls;
    g_events.push_back("updateStat");
}
__attribute__((weak)) void FakeSetMoveState(void*, int32 state)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
__attribute__((weak)) void FakeSetMoveState(void*, int32 state) {
    ++g_setMoveStateCalls;
    g_setMoveStateArg = state;
    g_events.push_back("setMoveState");
}
__attribute__((weak)) void FakeSetPedState(void*, int32 state)
    asm("_ZN4CPed11SetPedStateE9ePedState");
__attribute__((weak)) void FakeSetPedState(void*, int32 state) {
    ++g_setPedStateCalls;
    g_setPedStateArg = state;
    g_events.push_back("setPedState");
}
__attribute__((weak)) void FakeClearGettingIn(void*,
                                              uint8 flags)
    asm("_ZN8CVehicle19ClearGettingInFlagsEh");
__attribute__((weak)) void FakeClearGettingIn(void*,
                                              uint8 flags) {
    ++g_clearGettingInCalls;
    g_clearGettingInArg = flags;
    g_events.push_back("clearGettingIn");
}
__attribute__((weak)) void FakeRemoveWeapon(void*, int32 arg)
    asm("_ZN4CPed31RemoveWeaponWhenEnteringVehicleEi");
__attribute__((weak)) void FakeRemoveWeapon(void*, int32 arg) {
    ++g_removeWeaponCalls;
    g_removeWeaponArg = arg;
    g_events.push_back("removeWeapon");
}
__attribute__((weak)) void FakeRemoveGetIn(const void*)
    asm("_ZN13CCarEnterExit16RemoveGetInAnimsERK4CPed");
__attribute__((weak)) void FakeRemoveGetIn(const void*) {
    ++g_removeGetInCalls;
    g_events.push_back("removeGetIn");
}
__attribute__((weak)) void FakeAddInCar(const void*, void*,
                                        bool arg)
    asm("_ZN13CCarEnterExit12AddInCarAnimERK8CVehicleP4CPedb");
__attribute__((weak)) void FakeAddInCar(const void*, void*,
                                        bool arg) {
    ++g_addInCarCalls;
    g_addInCarArg = arg;
    g_events.push_back("addInCar");
}
__attribute__((weak)) void FakeCarDriveCtor(void*, void* vehicle,
                                            void* utility,
                                            bool driveAnyCar)
    asm("_ZN19CTaskSimpleCarDriveC1EP8CVehicle"
        "P28CTaskUtilityLineUpPedWithCarb");
__attribute__((weak)) void FakeCarDriveCtor(void*, void* vehicle,
                                            void* utility,
                                            bool driveAnyCar) {
    ++g_carDriveCtorCalls;
    g_carDriveVehicle = vehicle;
    g_carDriveUtility = utility;
    g_carDriveAnyCar = driveAnyCar;
    g_events.push_back("carDriveCtor");
}
__attribute__((weak)) void FakeSetTask(void* manager, void* task,
                                       int32 slot, bool unk)
    asm("_ZN12CTaskManager7SetTaskEP5CTaskib");
__attribute__((weak)) void FakeSetTask(void* manager, void* task,
                                       int32 slot, bool unk) {
    ++g_setTaskCalls;
    g_setTaskManager = manager;
    g_setTaskTask = task;
    g_setTaskSlot = slot;
    g_setTaskUnk = unk;
    g_events.push_back("setTask");
}
} // extern "C"

int main() {
    // Ctor / dtor / Clone / type / abortable / setters.
    Reset();
    {
        Self task(nullptr, 8, Utility());
        assert(g_registerCalls == 0);
        assert(!task.m_bIsFinished && !task.m_pAnim);
        assert(!task.m_pTargetVehicle && task.m_iTargetDoor == 8);
        assert(task.m_pUtility == Utility());
        assert(!task.m_bWarpingInToCar);
        assert(task.m_nDoorFlagsToClear == 0);
        assert(task.m_nNumGettingInToClear == 0);
        assert(task.GetTaskType() == 811);
        const int eventsBefore = g_events.size();
        assert(!task.MakeAbortable(Ped(), 1, nullptr));
        assert(static_cast<int>(g_events.size()) == eventsBefore);
        task.SetIsWarpingPedIntoCar();
        task.SetDoorFlagsToClear(0xA5);
        task.SetNumGettingInToClear(3);
        task.m_bIsFinished = true;
        task.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(g_extra.b);
        CTask* cloneBase = task.Clone();
        Self* clone = static_cast<Self*>(cloneBase);
        assert(g_allocSizes.size() == 1 &&
               g_allocSizes[0] == 0x40);
        assert(clone->m_bWarpingInToCar);
        assert(clone->m_nDoorFlagsToClear == 0xA5);
        assert(clone->m_nNumGettingInToClear == 3);
        assert(!clone->m_bIsFinished && !clone->m_pAnim);
        assert(clone->m_iTargetDoor == 8);
        delete cloneBase; // D0: cleanup skipped (null vehicle)
        assert(g_deleteCalls == 1 && g_cleanupCalls == 0);
    }
    assert(g_cleanupCalls == 0); // null vehicle dtor
    Reset();
    {
        Self task(Vehicle(), 10, Utility());
        assert(g_registerCalls == 1);
        assert(g_registerEntity == g_vehicle.b);
        assert(g_registerRef ==
               reinterpret_cast<void**>(&task.m_pTargetVehicle));
    }
    assert(g_cleanupCalls == 1);
    assert(g_cleanupEntity == g_vehicle.b);

    // Basic ProcessPed: old vehicle, parent slot 5, free
    // seat, flag/num clearing, utility + drive task.
    Reset();
    g_passengerIndex = 2;
    Put<void*>(g_ped.b, 0x708, g_otherVehicle.b);
    Put<uint8>(g_ped.b, 0x585, 1);
    {
        Self task(Vehicle(), 8, Utility());
        task.m_pParent =
            reinterpret_cast<CTask*>(g_parent.b);
        task.SetDoorFlagsToClear(0x05);
        task.SetNumGettingInToClear(3);
        g_events.clear();
        assert(task.ProcessPed(Ped()));
        const std::vector<std::string> expected = {
            "parentType", "cleanup",   "register",
            "isPlayer",   "isPlayer",  "computeIndex",
            "addPassengerAt", "updateStat", "setMoveState",
            "slot24",     "setPedState", "clearGettingIn",
            "removeWeapon", "removeGetIn", "addInCar",
            "utility",    "carDriveCtor", "setTask"};
        assert(g_events == expected);
        assert(g_parentTypeCalls == 1);
        assert(Get<void*>(g_ped.b, 0x708) == g_vehicle.b);
        assert(g_registerRef ==
               reinterpret_cast<void**>(
                   static_cast<char*>(g_ped.b) + 0x708));
        assert((Get<uint64>(g_ped.b, 0x584) & 0x100) != 0);
        assert((Get<uint64>(g_ped.b, 0x584) & 0x2000) != 0);
        assert(Get<float>(g_ped.b, 0x6C8) == 1.25f);
        assert(g_computeIndexDoor == 8);
        assert(g_addPassengerAtCalls == 1 &&
               g_addPassengerIndex == 2);
        assert(g_addPassengerCalls == 0);
        assert(g_setMoveStateArg == 0 && g_slot24Calls == 1);
        assert(Get<uint64>(g_ped.b, 0x28) == 0xFE);
        assert(Get<int16>(g_vehicle.b, 0x59C) == 15000);
        assert(g_setPedStateArg == 50);
        assert(g_clearGettingInArg == 0x05);
        assert(Get<uint8>(g_vehicle.b, 0x5E9) == 7);
        assert(g_removeWeaponArg == 0);
        assert(!g_addInCarArg);
        assert(g_utilitySelf == g_utilityStorage);
        assert(g_utilityPed == g_ped.b);
        assert(g_utilityVehicle == g_vehicle.b);
        assert(g_utilityAnim == nullptr);
        assert(g_allocSizes.back() == 0x78);
        assert(g_carDriveVehicle == g_vehicle.b);
        assert(g_carDriveUtility == g_utilityStorage);
        assert(!g_carDriveAnyCar);
        assert(g_setTaskManager ==
               static_cast<char*>(g_intelligence.b) + 8);
        assert(g_setTaskSlot == 4 && !g_setTaskUnk);
        FreeDriveTask();
    }

    // Player: adrenaline + one-shot crime report.
    Reset();
    g_isPlayer = true;
    {
        Self task(Vehicle(), 8, Utility());
        assert(task.ProcessPed(Ped()));
        FreeDriveTask();
        assert(Get<uint8>(g_extra.b, 0xA9) == 1);
        assert(g_clearAdrenalineCalls == 1);
        assert(g_findPlayerCalls == 1 && g_findPlayerArg == -1);
        assert(g_reportCrimeCalls == 1);
        assert(g_reportCrimeType == 6);
        assert(g_reportCrimeEntity == g_vehicle.b);
        assert(g_reportCrimePed == g_foundPed.b);
        assert((Get<uint64>(g_vehicle.b, 0x568) & 0x20000) != 0);
        assert(task.ProcessPed(Ped()));
        FreeDriveTask();
        assert(g_clearAdrenalineCalls == 2);
        assert(g_reportCrimeCalls == 1); // bit 17 now set
        assert(g_isPlayerCalls == 4);    // twice per call
    }

    // Index -1: plain AddPassenger, no occupant checks.
    Reset();
    g_passengerIndex = -1;
    Put<void*>(g_vehicle.b, 0x5A8, g_occupant.b);
    {
        Self task(Vehicle(), 8, Utility());
        assert(task.ProcessPed(Ped()));
        FreeDriveTask();
        assert(g_addPassengerCalls == 1);
        assert(g_addPassengerAtCalls == 0);
        assert(g_findActiveTypes.empty());
        assert(g_setPedOutCtorCalls == 0);
    }

    // Vehicle bit 9: index not computed, plain add, ped
    // bit 13 cleared.
    Reset();
    Put<uint64>(g_vehicle.b, 0x568, 0x200);
    Put<uint64>(g_ped.b, 0x584, 0x2000);
    Put<void*>(g_vehicle.b, 0x5A8, g_occupant.b);
    {
        Self task(Vehicle(), 8, Utility());
        assert(task.ProcessPed(Ped()));
        FreeDriveTask();
        assert(g_computeIndexCalls == 0);
        assert(g_addPassengerCalls == 1);
        assert(g_setPedOutCtorCalls == 0);
        assert((Get<uint64>(g_ped.b, 0x584) & 0x2000) == 0);
    }

    // Eviction of a non-busy occupant.
    Reset();
    g_passengerIndex = 1;
    Put<void*>(g_vehicle.b, 0x5A8 + 8, g_occupant.b);
    {
        Self task(Vehicle(), 9, Utility());
        assert(task.ProcessPed(Ped()));
        FreeDriveTask();
        const std::vector<int32> types = {704, 824, 705, 826};
        assert(g_findActiveTypes == types);
        assert(g_findActiveManager ==
               static_cast<char*>(g_occIntelligence.b) + 8);
        assert(g_computeDoorCalls == 1);
        assert(g_setPedOutCtorCalls == 1);
        assert(g_setPedOutVehicle == g_vehicle.b);
        assert(g_setPedOutDoor == 7 && g_setPedOutSwitch);
        assert(g_setPedOutProcessCalls == 1);
        assert(g_setPedOutPed == g_occupant.b);
        assert(g_setPedOutWarping);
        for (uint8 tail : g_setPedOutTail)
            assert(tail == 0);
        assert(g_setPedOutDtorCalls == 1);
        assert(g_addPassengerAtCalls == 1 &&
               g_addPassengerIndex == 1);
    }

    // Busy occupant (type 824) and occupant == ped: no
    // eviction.
    Reset();
    g_passengerIndex = 0;
    g_busyType = 824;
    Put<void*>(g_vehicle.b, 0x5A8, g_occupant.b);
    {
        Self task(Vehicle(), 8, Utility());
        assert(task.ProcessPed(Ped()));
        FreeDriveTask();
        assert(g_findActiveTypes.size() == 2);
        assert(g_setPedOutCtorCalls == 0);
    }
    Reset();
    g_passengerIndex = 0;
    Put<void*>(g_vehicle.b, 0x5A8, g_ped.b);
    {
        Self task(Vehicle(), 8, Utility());
        assert(task.ProcessPed(Ped()));
        FreeDriveTask();
        assert(g_findActiveTypes.empty());
        assert(g_setPedOutCtorCalls == 0);
    }

    // Warping: position copied (matrix, then placement),
    // utility skipped, null utility tolerated.
    Reset();
    Put<void*>(g_vehicle.b, 0x18, g_vehicleMatrix.b);
    Put<void*>(g_ped.b, 0x18, g_pedMatrix.b);
    Put<float>(g_vehicleMatrix.b, 0x30, 1.0f);
    Put<float>(g_vehicleMatrix.b, 0x34, 2.0f);
    Put<float>(g_vehicleMatrix.b, 0x38, 3.0f);
    {
        Self task(Vehicle(), 8, nullptr);
        task.SetIsWarpingPedIntoCar();
        assert(task.ProcessPed(Ped()));
        FreeDriveTask();
        assert(g_utilityCalls == 0);
        assert(g_carDriveUtility == nullptr);
        assert(Get<float>(g_pedMatrix.b, 0x30) == 1.0f);
        assert(Get<float>(g_pedMatrix.b, 0x34) == 2.0f);
        assert(Get<float>(g_pedMatrix.b, 0x38) == 3.0f);
    }
    Reset();
    Put<float>(g_vehicle.b, 0x8, 4.0f);
    Put<float>(g_vehicle.b, 0xC, 5.0f);
    Put<float>(g_vehicle.b, 0x10, 6.0f);
    {
        Self task(Vehicle(), 8, Utility());
        task.SetIsWarpingPedIntoCar();
        assert(task.ProcessPed(Ped()));
        FreeDriveTask();
        assert(g_utilityCalls == 0);
        assert(Get<float>(g_ped.b, 0x8) == 4.0f);
        assert(Get<float>(g_ped.b, 0xC) == 5.0f);
        assert(Get<float>(g_ped.b, 0x10) == 6.0f);
    }

    std::printf("test_task_simple_car_set_ped_in_as_passenger: "
                "all tests passed\n");
    return 0;
}
