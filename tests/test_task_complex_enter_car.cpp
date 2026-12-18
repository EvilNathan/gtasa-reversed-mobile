// Host tests for CTaskComplexEnterCar
// (source/game/Task/TaskComplexEnterCar.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols (CCarEnterExit, CEntity reference registration,
// CPed::IsPlayer) are weak (attribute in front), the rest
// are strong and live only here. No libc/libm/std:: or
// global new/delete stubs. The base-class typeinfo is
// provided like the other task tests. Reversed != verified:
// these tests pin the behaviour read from the disassembly,
// not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <string>
#include <vector>

#include "game/Task/TaskComplexEnterCar.h"

#define CHECK(cond) assert(cond)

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
bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }

Raw g_ped, g_vehicle, g_pedMatrix, g_vehMatrix, g_intel, g_group,
    g_dragged, g_driver, g_passenger, g_handling, g_colModel,
    g_sub, g_duck, g_taskBuf;
void* g_subVtable[16];
void* g_duckVtable[16];
void* g_pedVtable[32];
void* g_vehVtable[48];
int g_subType = 800;
bool g_subAbort = true;
int g_subAbortCalls = 0, g_subAbortPriority = -1;
int g_duckAbortCalls = 0;
int g_pedSlot24Calls = 0;
bool g_vehSlot39 = false;

int32 FakeSubType(const void*) { return g_subType; }
bool FakeSubAbort(const void*, void*, int32 priority,
                  const void*) {
    ++g_subAbortCalls;
    g_subAbortPriority = priority;
    return g_subAbort;
}
bool FakeDuckAbort(const void*, void*, int32, const void*) {
    ++g_duckAbortCalls;
    return true;
}
void FakePedSlot24(void*) { ++g_pedSlot24Calls; }
bool FakeVehSlot39(void*, int32) { return g_vehSlot39; }

struct State {
    std::vector<std::size_t> allocSizes;
    std::vector<std::string> calls;
    int registerCalls = 0, cleanupCalls = 0;
    bool isPlayer = false, isAlive = true;
    bool vehicleHealthy = true, pedHealthy = true;
    bool quitCarEnter = false;
    bool groupLeader = false, isLeader = false;
    bool sameGroup = false, friendly = false;
    bool doorToOpen = true, openableDoor = true;
    bool doorToClose = true, doorInUse = false, doorReady = true;
    bool partiallyOpen = false;
    bool slowJackRequired = false, quickJackPossible = false;
    bool lawEnforcement = false, isDriver = false;
    void* group = nullptr;
    void* slowJackedPed = nullptr;
    void* findPlayerPed = nullptr;
    void* duck = nullptr;
    int32 doorFlag = 0x11, doorFlag2 = 0x22;
    int doorFlagCalls = 0;
    int32 doorStatus = 0;
    int setDoorStatusCalls = 0;
    uint32 setDoorStatusValue = 0;
    int32 passengerIndex = 0;
    int32 exitDoor = 9;
    bool nearestDoor = false;
    int32 nearestDoorOut = 10;
    CVector nearestPos{1, 2, 3};
    CVector doorPos{10, 20, 30};
    float aimLeftRight = 0;
    int32 aimUpDown = 0, accelerate = 0, brake = 0;
    int accelerateCalls = 0, brakeCalls = 0;
    int32 padIndex = -1;
    int lookAtCalls = 0;
    int32 lookAtDuration = -1;
    int helpCalls = 0;
    std::string helpKey;
    int utilityDtorCalls = 0;
    CVector utilityVec;
    int32 utilityArgs[3] = {-1, -1, -1};
    // Last subtask ctor record.
    std::string lastCtor;
    int32 ctorArgs[6] = {};
    float ctorFloats[4] = {};
    void* ctorVehicle = nullptr;
    void* ctorUtility = nullptr;
    CVector ctorVec;
    int eventGroupAddCalls = 0, groupAddEventCalls = 0;
    int addTaskCalls = 0;
    void* lastAddedTask = nullptr;
    int setLastTargetCalls = 0;
    void* lastTargetVehicle = nullptr;
    int positionOutCalls = 0;
    int setGettingInCalls = 0, clearGettingInCalls = 0;
    uint8 setGettingInFlags = 0, clearGettingInFlags = 0;
    int standStillProcess = 0, setPedOutProcess = 0;
    int closeDoorAbort = 0;
    int setMoveStateCalls = 0, setRealMoveAnimCalls = 0;
    int undraggedCalls = 0;
};
State g;

void Reset() {
    g = State();
    g_subType = 800;
    g_subAbortCalls = 0;
    g_duckAbortCalls = 0;
    g_pedSlot24Calls = 0;
    g_vehSlot39 = false;
    for (Raw* r : {&g_ped, &g_vehicle, &g_pedMatrix, &g_vehMatrix,
                   &g_intel, &g_group, &g_dragged, &g_driver,
                   &g_passenger, &g_handling, &g_colModel, &g_sub,
                   &g_duck})
        std::memset(r->b, 0, sizeof(r->b));
    std::memset(g_subVtable, 0, sizeof(g_subVtable));
    std::memset(g_duckVtable, 0, sizeof(g_duckVtable));
    std::memset(g_pedVtable, 0, sizeof(g_pedVtable));
    std::memset(g_vehVtable, 0, sizeof(g_vehVtable));
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    g_duckVtable[7] = reinterpret_cast<void*>(&FakeDuckAbort);
    g_pedVtable[24] = reinterpret_cast<void*>(&FakePedSlot24);
    g_vehVtable[39] = reinterpret_cast<void*>(&FakeVehSlot39);
    Put<void*>(g_ped.b, 0, g_pedVtable);
    Put<void*>(g_vehicle.b, 0, g_vehVtable);
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<void*>(g_duck.b, 0, g_duckVtable);
    Put<void*>(g_ped.b, 0x18, g_pedMatrix.b);
    Put<void*>(g_vehicle.b, 0x18, g_vehMatrix.b);
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    Put<void*>(g_dragged.b, 0x538, g_intel.b);
    Put<void*>(g_driver.b, 0x538, g_intel.b);
    Put<void*>(g_passenger.b, 0x538, g_intel.b);
    Put<void*>(g_vehicle.b, 0x4A8, g_handling.b);
    // Matrix right/forwards/position.
    Put<CVector>(g_vehMatrix.b, 0, CVector(1, 0, 0));
    Put<CVector>(g_vehMatrix.b, 0x10, CVector(0, 1, 0));
    Put<CVector>(g_vehMatrix.b, 0x30, CVector(0, 0, 0));
    Put<CVector>(g_pedMatrix.b, 0x30, CVector(1, 0, 0));
}

// Concrete subclass: CTaskComplexEnterCar is abstract in
// the original (pure Clone/GetTaskType, D0 brk #1 trap);
// same size/layout, ctor forwarded.
class TestEnterCar : public CTaskComplexEnterCar {
public:
    using CTaskComplexEnterCar::CTaskComplexEnterCar;
    CTask* Clone() const override { return nullptr; }
    int32 GetTaskType() const override { return 0; }
};
using Self = TestEnterCar;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
Self* MakeTask(bool asDriver = true, bool quitOpen = false,
               bool quitDrag = false, bool carryOn = false,
               bool withVehicle = true) {
    std::memset(g_taskBuf.b, 0xFF, sizeof(g_taskBuf.b));
    Self* task = ::new (g_taskBuf.b)
        Self(withVehicle ? Vehicle() : nullptr, asDriver, quitOpen,
             quitDrag, carryOn);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    task->m_pParent = nullptr;
    return task;
}
void DestroyTask(Self* task) { task->~Self(); }
void FreeTask(CTask* task) { std::free(task); }

} // namespace

// --- globals ---------------------------------------------------
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
extern "C" {
char padsStorage[64] asm("Pads");
char theTextStorage[64] asm("TheText");
char ikChainManStorage[64] asm("g_ikChainMan");
char playersStorage[0x1D8 * 2] asm("_ZN6CWorld7PlayersE");
uint8 playerInFocusStorage asm("_ZN6CWorld13PlayerInFocusE");
int32 skipStateStorage asm("_ZN10CGameLogic9SkipStateE");
bool displayedQuitHelpStorage
    asm("_ZN10CPlayerPed39bHasDisplayedPlayerQuitEnterCarHelpTextE");
int32 timerStorage asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern const float movementRatesStorage[3] asm("_ZL14MOVEMENT_RATES") = {
    0.1f, 0.2f, 0.2f};
extern const float goToRadiusStorage
    asm("_ZN36CTaskComplexGoToCarDoorAndStandStill16ms_fTargetRadiusE") =
    0.5f;
extern const float goToSlowStorage
    asm("_ZN36CTaskComplexGoToCarDoorAndStandStill20ms_fSlowDownDistanceE") =
    3.0f;
extern const float goToSeekStorage
    asm("_ZN36CTaskComplexGoToCarDoorAndStandStill19ms_fMaxSeekDistanceE") =
    10.0f;
extern const int32 goToTimeStorage
    asm("_ZN36CTaskComplexGoToCarDoorAndStandStill15ms_iMaxSeekTimeE") =
    5000;
__attribute__((weak)) extern const float msCanDragStorage
    asm("_ZN13CCarEnterExit26ms_fMaxSpeed_CanDragPedOutE") = 0.1f;
__attribute__((weak)) extern const float msPlayerCanDragStorage
    asm("_ZN13CCarEnterExit32ms_fMaxSpeed_PlayerCanDragPedOutE") =
    0.2f;
}

// --- base class stubs ------------------------------------------
extern "C" {
void StubComplexCtor(void*) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void*) {}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) {}
void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*) asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
void StubSimpleCtor(void*) asm("_ZN11CTaskSimpleC2Ev");
void StubSimpleCtor(void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g.allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xFF, size);
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void* StubEventNew(std::size_t size) asm("_ZN6CEventnwEm");
void* StubEventNew(std::size_t size) {
    g.allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0, size);
    return p;
}
}

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void*, void**) {
    ++g.registerCalls;
}
__attribute__((weak)) void StubCleanup(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void*, void**) {
    ++g.cleanupCalls;
}
__attribute__((weak)) bool StubIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void*) {
    return g.isPlayer;
}
#define WEAK_BOOL(name, sym, field)                                \
    __attribute__((weak)) bool name(const void*) asm(sym);        \
    __attribute__((weak)) bool name(const void*) {                 \
        return g.field;                                            \
    }
#define WEAK_BOOL_DOOR(name, sym, field)                           \
    __attribute__((weak)) bool name(const void*, int32) asm(sym); \
    __attribute__((weak)) bool name(const void*, int32) {          \
        return g.field;                                            \
    }
WEAK_BOOL(StubVehicleHealthy,
          "_ZN13CCarEnterExit16IsVehicleHealthyERK8CVehicle",
          vehicleHealthy)
WEAK_BOOL(StubPedHealthy, "_ZN13CCarEnterExit12IsPedHealthyERK4CPed",
          pedHealthy)
WEAK_BOOL_DOOR(StubDoorToOpen,
               "_ZN13CCarEnterExit16CarHasDoorToOpenERK8CVehiclei",
               doorToOpen)
WEAK_BOOL_DOOR(StubDoorToClose,
               "_ZN13CCarEnterExit17CarHasDoorToCloseERK8CVehiclei",
               doorToClose)
WEAK_BOOL_DOOR(StubDoorReady,
               "_ZN13CCarEnterExit14IsCarDoorReadyERK8CVehiclei",
               doorReady)
WEAK_BOOL_DOOR(StubPartiallyOpen,
               "_ZN13CCarEnterExit23CarHasPartiallyOpenDoorERK8CVehiclei",
               partiallyOpen)
__attribute__((weak)) bool StubOpenableDoor(const void*, int32,
                                            const void*)
    asm("_ZN13CCarEnterExit18CarHasOpenableDoorERK8CVehicleiRK4CPed");
__attribute__((weak)) bool StubOpenableDoor(const void*, int32,
                                            const void*) {
    return g.openableDoor;
}
__attribute__((weak)) bool StubDoorInUse(const void*, int32, int32)
    asm("_ZN13CCarEnterExit14IsCarDoorInUseERK8CVehicleii");
__attribute__((weak)) bool StubDoorInUse(const void*, int32, int32) {
    return g.doorInUse;
}
__attribute__((weak)) bool StubSlowJackRequired(const void*, int32,
                                                const void*)
    asm("_ZN13CCarEnterExit21IsCarSlowJackRequiredERK8CVehicleiRK4CPed");
__attribute__((weak)) bool StubSlowJackRequired(const void*, int32,
                                                const void*) {
    return g.slowJackRequired;
}
__attribute__((weak)) bool StubQuickJack(const void*, int32,
                                         const void*)
    asm("_ZN13CCarEnterExit22IsCarQuickJackPossibleERK8CVehicleiRK4CPed");
__attribute__((weak)) bool StubQuickJack(const void*, int32,
                                         const void*) {
    return g.quickJackPossible;
}
__attribute__((weak)) int32 StubComputeDoorFlag(const void*, int32,
                                                 bool)
    asm("_ZN13CCarEnterExit15ComputeDoorFlagERK8CVehicleib");
__attribute__((weak)) int32 StubComputeDoorFlag(const void*, int32,
                                                 bool) {
    return g.doorFlagCalls++ == 0 ? g.doorFlag : g.doorFlag2;
}
__attribute__((weak)) bool StubQuitCarEnter(const void*, const void*,
                                            int32, const void*)
    asm("_ZN13CCarEnterExit22IsPlayerToQuitCarEnterERK4CPedRK8CVehicleiP5CTask");
__attribute__((weak)) bool StubQuitCarEnter(const void*, const void*,
                                            int32, const void*) {
    return g.quitCarEnter;
}
__attribute__((weak)) void* StubSlowJackedPed(const void*, int32)
    asm("_ZN13CCarEnterExit20ComputeSlowJackedPedERK8CVehiclei");
__attribute__((weak)) void* StubSlowJackedPed(const void*, int32) {
    return g.slowJackedPed;
}
__attribute__((weak)) bool StubNearestDoor(const void*, const void*,
                                           CVector& pos, int32& door)
    asm("_ZN13CCarEnterExit17GetNearestCarDoorERK4CPedRK8CVehicleR7CVectorRi");
__attribute__((weak)) bool StubNearestDoor(const void*, const void*,
                                           CVector& pos,
                                           int32& door) {
    pos = g.nearestPos;
    door = g.nearestDoorOut;
    return g.nearestDoor;
}
__attribute__((weak)) void StubUndragged(const void*, const void*,
                                         const void*)
    asm("_ZN13CCarEnterExit34MakeUndraggedPassengerPedsLeaveCarERK8CVehiclePK4CPedS5_");
__attribute__((weak)) void StubUndragged(const void*, const void*,
                                         const void*) {
    ++g.undraggedCalls;
}
__attribute__((weak)) int32 StubPassengerIndex(const void*, int32)
    asm("_ZN13CCarEnterExit32ComputePassengerIndexFromCarDoorERK8CVehiclei");
__attribute__((weak)) int32 StubPassengerIndex(const void*, int32) {
    return g.passengerIndex;
}
__attribute__((weak)) int32 StubExitDoor(const void*, const void*)
    asm("_ZN13CCarEnterExit23ComputeTargetDoorToExitERK8CVehicleRK4CPed");
__attribute__((weak)) int32 StubExitDoor(const void*, const void*) {
    return g.exitDoor;
}
}

__attribute__((weak)) CVector StubDoorPos(const void*, int32)
    asm("_ZN13CCarEnterExit24GetPositionToOpenCarDoorERK8CVehiclei");
CVector StubDoorPos(const void*, int32) { return g.doorPos; }

// --- strong stubs ------------------------------------------------
extern "C" {
void StubUtilityCtor(void*, const CVector& vec, int32 a, int32 b,
                     int32 door)
    asm("_ZN28CTaskUtilityLineUpPedWithCarC1ERK7CVectoriii");
void StubUtilityCtor(void*, const CVector& vec, int32 a, int32 b,
                     int32 door) {
    g.utilityVec = vec;
    g.utilityArgs[0] = a;
    g.utilityArgs[1] = b;
    g.utilityArgs[2] = door;
}
void StubUtilityDtor(void*)
    asm("_ZN28CTaskUtilityLineUpPedWithCarD1Ev");
void StubUtilityDtor(void*) { ++g.utilityDtorCalls; }
bool StubIsAlive(const void*) asm("_ZNK4CPed7IsAliveEv");
bool StubIsAlive(const void*) { return g.isAlive; }
void StubSetMoveState(void*, int32)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
void StubSetMoveState(void*, int32) { ++g.setMoveStateCalls; }
void StubSetRealMoveAnim(void*)
    asm("_ZN10CPlayerPed15SetRealMoveAnimEv");
void StubSetRealMoveAnim(void*) { ++g.setRealMoveAnimCalls; }
void* StubGetTaskDuck(const void*, bool)
    asm("_ZNK16CPedIntelligence11GetTaskDuckEb");
void* StubGetTaskDuck(const void*, bool) { return g.duck; }
void StubAddTask(void*, void* task, bool)
    asm("_ZN16CPedIntelligence26AddTaskPrimaryMaybeInGroupEP5CTaskb");
void StubAddTask(void*, void* task, bool) {
    ++g.addTaskCalls;
    g.lastAddedTask = task;
}
bool StubFriendly(const void*, const void*)
    asm("_ZNK16CPedIntelligence14IsFriendlyWithERK4CPed");
bool StubFriendly(const void*, const void*) { return g.friendly; }
bool StubGroupLeader(void*) asm("_ZN10CPedGroups13IsGroupLeaderEP4CPed");
bool StubGroupLeader(void*) { return g.groupLeader; }
void* StubGetPedsGroup(const void*)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
void* StubGetPedsGroup(const void*) { return g.group; }
bool StubSameGroup(const void*, const void*)
    asm("_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_");
bool StubSameGroup(const void*, const void*) { return g.sameGroup; }
bool StubIsLeader(const void*, const void*)
    asm("_ZNK19CPedGroupMembership8IsLeaderEPK4CPed");
bool StubIsLeader(const void*, const void*) { return g.isLeader; }
void StubGroupAddEvent(void*, void*)
    asm("_ZN21CPedGroupIntelligence8AddEventER6CEvent");
void StubGroupAddEvent(void*, void*) { ++g.groupAddEventCalls; }
void StubEventCtor(void*) asm("_ZN6CEventC2Ev");
void StubEventCtor(void*) {}
void StubEditableCtor(void*) asm("_ZN22CEventEditableResponseC2Ev");
void StubEditableCtor(void*) {}
void StubGroupEventCtor(void*, void*, void*)
    asm("_ZN16CEventGroupEventC1EP4CPedP6CEvent");
void StubGroupEventCtor(void*, void*, void*) {}
void StubGroupEventDtor(void*) asm("_ZN16CEventGroupEventD1Ev");
void StubGroupEventDtor(void*) {}
void StubCopCarCtor(void*, void*, void*)
    asm("_ZN23CEventCopCarBeingStolenC1EP4CPedP8CVehicle");
void StubCopCarCtor(void*, void*, void*) {}
void StubCopCarDtor(void*) asm("_ZN23CEventCopCarBeingStolenD1Ev");
void StubCopCarDtor(void*) {}
void StubDraggedOutCtor(void*, const void*, const void*, bool)
    asm("_ZN19CEventDraggedOutCarC1EPK8CVehiclePK4CPedb");
void StubDraggedOutCtor(void*, const void*, const void*, bool) {}
void StubDraggedOutDtor(void*) asm("_ZN19CEventDraggedOutCarD1Ev");
void StubDraggedOutDtor(void*) {}
void* StubGlobalGroup() asm("_Z19GetEventGlobalGroupv");
void* StubGlobalGroup() { return g_group.b; }
void StubEventGroupAdd(void*, void*, bool)
    asm("_ZN11CEventGroup3AddER6CEventb");
void StubEventGroupAdd(void*, void*, bool) {
    ++g.eventGroupAddCalls;
}
void StubClearGettingIn(void*, uint8 flags)
    asm("_ZN8CVehicle19ClearGettingInFlagsEh");
void StubClearGettingIn(void*, uint8 flags) {
    ++g.clearGettingInCalls;
    g.clearGettingInFlags = flags;
}
void StubSetGettingIn(void*, uint8 flags)
    asm("_ZN8CVehicle17SetGettingInFlagsEh");
void StubSetGettingIn(void*, uint8 flags) {
    ++g.setGettingInCalls;
    g.setGettingInFlags = flags;
}
bool StubLawEnforcement(const void*)
    asm("_ZNK8CVehicle23IsLawEnforcementVehicleEv");
bool StubLawEnforcement(const void*) { return g.lawEnforcement; }
bool StubIsDriver(const void*, const void*)
    asm("_ZNK8CVehicle8IsDriverEPK4CPed");
bool StubIsDriver(const void*, const void*) { return g.isDriver; }
int32 StubGetDoorStatus(const void*, int32)
    asm("_ZNK14CDamageManager13GetDoorStatusEi");
int32 StubGetDoorStatus(const void*, int32) { return g.doorStatus; }
void StubSetDoorStatus(void*, int32, uint32 status)
    asm("_ZN14CDamageManager13SetDoorStatusEij");
void StubSetDoorStatus(void*, int32, uint32 status) {
    ++g.setDoorStatusCalls;
    g.setDoorStatusValue = status;
}
void* StubFindPlayerPed(int32) asm("_Z13FindPlayerPedi");
void* StubFindPlayerPed(int32) { return g.findPlayerPed; }
void StubSetLastTarget(void*, void* vehicle)
    asm("_ZN11CPlayerInfo20SetLastTargetVehicleEP8CVehicle");
void StubSetLastTarget(void*, void* vehicle) {
    ++g.setLastTargetCalls;
    g.lastTargetVehicle = vehicle;
}
void* StubGetColModel(void*) asm("_ZN7CEntity11GetColModelEv");
void* StubGetColModel(void*) { return g_colModel.b; }
void* StubGetPad(int32 a) asm("_ZN4CPad6GetPadEi");
void* StubGetPad(int32 a) {
    g.padIndex = a;
    return padsStorage;
}
float StubAimLR(void*, void*, bool*)
    asm("_ZN4CPad18AimWeaponLeftRightEP4CPedPb");
float StubAimLR(void*, void*, bool*) { return g.aimLeftRight; }
int32 StubAimUD(void*, void*, bool*)
    asm("_ZN4CPad15AimWeaponUpDownEP4CPedPb");
int32 StubAimUD(void*, void*, bool*) { return g.aimUpDown; }
int32 StubAccelerate(void*) asm("_ZN4CPad13GetAccelerateEv");
int32 StubAccelerate(void*) {
    ++g.accelerateCalls;
    return g.accelerate;
}
int32 StubBrake(void*) asm("_ZN4CPad8GetBrakeEv");
int32 StubBrake(void*) {
    ++g.brakeCalls;
    return g.brake;
}
void StubHelp(const char* key, uint16*, bool, bool, bool, uint32)
    asm("_ZN4CHud14SetHelpMessageEPKcPtbbbj");
void StubHelp(const char* key, uint16*, bool, bool, bool, uint32) {
    ++g.helpCalls;
    g.helpKey = key;
}
uint16* StubTextGet(void*, const char*) asm("_ZN5CText3GetEPKc");
uint16* StubTextGet(void*, const char*) {
    static uint16 text[4] = {};
    return text;
}
void StubLookAt(void*, const char*, void*, void*, int32,
                int32 duration, void*, uint8, float, int32, int32,
                uint8)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih");
void StubLookAt(void*, const char*, void*, void*, int32,
                int32 duration, void*, uint8, float, int32, int32,
                uint8) {
    ++g.lookAtCalls;
    g.lookAtDuration = duration;
}

// Subtask ctor recorders.
#define CTOR_DOOR_UTIL(name, sym, label)                           \
    void name(void*, void* vehicle, int32 door, void* utility)     \
        asm(sym);                                                  \
    void name(void*, void* vehicle, int32 door, void* utility) {   \
        g.lastCtor = label;                                        \
        g.ctorVehicle = vehicle;                                   \
        g.ctorArgs[0] = door;                                      \
        g.ctorUtility = utility;                                   \
    }
CTOR_DOOR_UTIL(StubOpenLocked,
               "_ZN39CTaskSimpleCarOpenLockedDoorFromOutsideC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCar",
               "openLocked")
CTOR_DOOR_UTIL(StubPickUpBike,
               "_ZN21CTaskSimplePickUpBikeC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCar",
               "pickUpBike")
CTOR_DOOR_UTIL(StubCloseInside,
               "_ZN33CTaskSimpleCarCloseDoorFromInsideC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCar",
               "closeInside")
CTOR_DOOR_UTIL(StubCloseOutside,
               "_ZN34CTaskSimpleCarCloseDoorFromOutsideC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCar",
               "closeOutside")
CTOR_DOOR_UTIL(StubCarGetIn,
               "_ZN19CTaskSimpleCarGetInC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCar",
               "carGetIn")
CTOR_DOOR_UTIL(StubCarShuffle,
               "_ZN21CTaskSimpleCarShuffleC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCar",
               "carShuffle")
CTOR_DOOR_UTIL(StubSetInPassenger,
               "_ZN33CTaskSimpleCarSetPedInAsPassengerC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCar",
               "setInPassenger")
void StubStandStillCtor(void*, int32 time, bool a, bool b,
                        float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStillCtor(void*, int32 time, bool a, bool b,
                        float radius) {
    g.lastCtor = "standStill";
    g.ctorArgs[0] = time;
    g.ctorArgs[1] = a;
    g.ctorArgs[2] = b;
    g.ctorFloats[0] = radius;
}
void StubStandStillDtor(void*) asm("_ZN21CTaskSimpleStandStillD1Ev");
void StubStandStillDtor(void*) {}
bool StubStandStillProcess(void*, void*)
    asm("_ZN21CTaskSimpleStandStill10ProcessPedEP4CPed");
bool StubStandStillProcess(void*, void*) {
    ++g.standStillProcess;
    return true;
}
void StubSetPedOutCtor(void*, void* vehicle, int32 door, bool a)
    asm("_ZN23CTaskSimpleCarSetPedOutC1EP8CVehicleib");
void StubSetPedOutCtor(void*, void* vehicle, int32 door, bool a) {
    g.lastCtor = "setPedOut";
    g.ctorVehicle = vehicle;
    g.ctorArgs[0] = door;
    g.ctorArgs[1] = a;
}
void StubSetPedOutDtor(void*) asm("_ZN23CTaskSimpleCarSetPedOutD1Ev");
void StubSetPedOutDtor(void*) {}
bool StubSetPedOutProcess(void*, void*)
    asm("_ZN23CTaskSimpleCarSetPedOut10ProcessPedEP4CPed");
bool StubSetPedOutProcess(void*, void*) {
    ++g.setPedOutProcess;
    return true;
}
void StubPositionOut(void*, void*, int32)
    asm("_ZN23CTaskSimpleCarSetPedOut25PositionPedOutOfCollisionEP4CPedP8CVehiclei");
void StubPositionOut(void*, void*, int32) {
    ++g.positionOutCalls;
}
void StubCloseOutsideDtor(void*)
    asm("_ZN34CTaskSimpleCarCloseDoorFromOutsideD1Ev");
void StubCloseOutsideDtor(void*) {}
bool StubCloseOutsideAbort(void*, void*, int32, const void*)
    asm("_ZN34CTaskSimpleCarCloseDoorFromOutside13MakeAbortableEP4CPediPK6CEvent");
bool StubCloseOutsideAbort(void*, void*, int32, const void*) {
    ++g.closeDoorAbort;
    return true;
}
void StubGoToCtor(void*, void* vehicle, int32 moveState,
                  bool asDriver, int32 seat, float a, float b,
                  float c, int32 d)
    asm("_ZN36CTaskComplexGoToCarDoorAndStandStillC1EP8CVehicleibifffi");
void StubGoToCtor(void*, void* vehicle, int32 moveState,
                  bool asDriver, int32 seat, float a, float b,
                  float c, int32 d) {
    g.lastCtor = "goToCarDoor";
    g.ctorVehicle = vehicle;
    g.ctorArgs[0] = moveState;
    g.ctorArgs[1] = asDriver;
    g.ctorArgs[2] = seat;
    g.ctorArgs[3] = d;
    g.ctorFloats[0] = a;
    g.ctorFloats[1] = b;
    g.ctorFloats[2] = c;
}
void StubCarAlignCtor(void*, void* vehicle, const CVector& pos,
                      int32 door, void* utility)
    asm("_ZN19CTaskSimpleCarAlignC1EP8CVehicleRK7CVectoriP28CTaskUtilityLineUpPedWithCar");
void StubCarAlignCtor(void*, void* vehicle, const CVector& pos,
                      int32 door, void* utility) {
    g.lastCtor = "carAlign";
    g.ctorVehicle = vehicle;
    g.ctorVec = pos;
    g.ctorArgs[0] = door;
    g.ctorUtility = utility;
}
void StubOpenDoorCtor(void*, void* vehicle, int32 door,
                      void* utility, bool a)
    asm("_ZN33CTaskSimpleCarOpenDoorFromOutsideC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCarb");
void StubOpenDoorCtor(void*, void* vehicle, int32 door,
                      void* utility, bool a) {
    g.lastCtor = "openDoor";
    g.ctorVehicle = vehicle;
    g.ctorArgs[0] = door;
    g.ctorArgs[1] = a;
    g.ctorUtility = utility;
}
void StubWaitForDoorCtor(void*, void* vehicle, int32 door,
                         int32 opposite)
    asm("_ZN37CTaskSimpleCarWaitForDoorNotToBeInUseC1EP8CVehicleii");
void StubWaitForDoorCtor(void*, void* vehicle, int32 door,
                         int32 opposite) {
    g.lastCtor = "waitForDoor";
    g.ctorVehicle = vehicle;
    g.ctorArgs[0] = door;
    g.ctorArgs[1] = opposite;
}
void StubSetInDriverCtor(void*, void* vehicle, void* utility)
    asm("_ZN30CTaskSimpleCarSetPedInAsDriverC1EP8CVehicleP28CTaskUtilityLineUpPedWithCar");
void StubSetInDriverCtor(void*, void* vehicle, void* utility) {
    g.lastCtor = "setInDriver";
    g.ctorVehicle = vehicle;
    g.ctorUtility = utility;
}
void StubSlowDragCtor(void*, void* vehicle, int32 door,
                      void* utility, bool a)
    asm("_ZN28CTaskSimpleCarSlowDragPedOutC1EP8CVehicleiP28CTaskUtilityLineUpPedWithCarb");
void StubSlowDragCtor(void*, void* vehicle, int32 door,
                      void* utility, bool a) {
    g.lastCtor = "slowDrag";
    g.ctorVehicle = vehicle;
    g.ctorArgs[0] = door;
    g.ctorArgs[1] = a;
    g.ctorUtility = utility;
}
void StubWaitUntilCtor(void*, void* ped, const CVector& vec)
    asm("_ZN31CTaskSimpleWaitUntilPedIsOutCarC1EP4CPedRK7CVector");
void StubWaitUntilCtor(void*, void* ped, const CVector& vec) {
    g.lastCtor = "waitUntilOut";
    g.ctorVehicle = ped;
    g.ctorVec = vec;
}
void StubFallCtor(void*, int32 anim, int32 group, int32 time)
    asm("_ZN24CTaskComplexFallAndGetUpC1E11AnimationId12AssocGroupIdi");
void StubFallCtor(void*, int32 anim, int32 group, int32 time) {
    g.lastCtor = "fallAndGetUp";
    g.ctorArgs[0] = anim;
    g.ctorArgs[1] = group;
    g.ctorArgs[2] = time;
}
void StubSlowBeDraggedCtor(void*, void* vehicle, int32 door)
    asm("_ZN41CTaskComplexCarSlowBeDraggedOutAndStandUpC1EP8CVehiclei");
void StubSlowBeDraggedCtor(void*, void* vehicle, int32 door) {
    g.lastCtor = "slowBeDragged";
    g.ctorVehicle = vehicle;
    g.ctorArgs[0] = door;
}
void StubBikeJackedCtor(void*, void* vehicle, int32 a, int32 b,
                        void* ped, bool c)
    asm("_ZN21CTaskSimpleBikeJackedC1EP8CVehicleiiP4CPedb");
void StubBikeJackedCtor(void*, void* vehicle, int32 a, int32 b,
                        void* ped, bool c) {
    g.lastCtor = "bikeJacked";
    g.ctorVehicle = vehicle;
    g.ctorArgs[0] = a;
    g.ctorArgs[1] = b;
    g.ctorArgs[2] = c;
    g.ctorUtility = ped;
}
} // extern "C"

namespace {

void TestCtorDtor() {
    Reset();
    Self* task = MakeTask(true, false, true, false);
    CHECK(task->m_pTargetVehicle == Vehicle());
    CHECK(task->m_bAsDriver == 1);
    CHECK(task->m_bQuitAfterOpeningDoor == 0);
    CHECK(task->m_bQuitAfterDraggingPedOut == 1);
    CHECK(task->m_bCarryOnAfterFallingOff == 0);
    // Top nibble of the flag byte is preserved (0xFF fill).
    CHECK((Get<uint8>(task, 0x20) & 0xF0) == 0xF0);
    CHECK(task->m_iMoveState == 6);
    CHECK(task->m_fCruiseSpeed == -1.0f);
    CHECK(task->m_iTargetDoor == 0);
    CHECK(task->m_nNumGettingInSet == 0);
    CHECK(g.registerCalls == 1);
    // Utility deleted, counts adjusted on destruction.
    task->m_pTaskUtilityLineUpPedWithCar =
        static_cast<CTaskUtilityLineUpPedWithCar*>(
            ::operator new(0x1C));
    task->m_nNumGettingInSet = 1;
    task->m_nDoorFlagsSet = 0x33;
    Put<uint8>(g_vehicle.b, 0x5E9, 3);
    DestroyTask(task);
    CHECK(g.cleanupCalls == 1);
    CHECK(g.utilityDtorCalls == 1);
    CHECK(Get<uint8>(g_vehicle.b, 0x5E9) == 2);
    CHECK(g.clearGettingInCalls == 1);
    CHECK(g.clearGettingInFlags == 0x33);

    Reset();
    task = MakeTask(false, false, false, false, false);
    CHECK(g.registerCalls == 0);
    DestroyTask(task);
    CHECK(g.cleanupCalls == 0);
}

void TestSmall() {
    Reset();
    Self* task = MakeTask();
    task->m_iTargetDoor = 10;
    task->m_vTargetDoorPos = CVector(1, 2, 3);
    CVector pos = task->GetTargetPos();
    CHECK(pos.x == 1 && pos.y == 2 && pos.z == 3);
    task->m_iTargetDoor = 0;
    g_subType = 800;
    Put<CVector>(g_sub.b, 0x48, CVector(4, 5, 6));
    pos = task->GetTargetPos();
    CHECK(pos.x == 4 && pos.z == 6);
    g_subType = 801;
    pos = task->GetTargetPos();
    CHECK(pos.x == 0 && pos.y == 0 && pos.z == 0);

    for (int type : {203, 704, 801, 820}) {
        g_subType = type;
        CHECK(task->GetCameraAvoidVehicle() == Vehicle());
    }
    g_subType = 800;
    CHECK(task->GetCameraAvoidVehicle() == nullptr);
    task->m_pSubTask = nullptr;
    CHECK(task->GetCameraAvoidVehicle() == nullptr);

    task->m_iTargetDoor = 8;
    CHECK(task->ComputeTargetDoorOppositeToFlag() == 10);
    task->m_iTargetDoor = 10;
    CHECK(task->ComputeTargetDoorOppositeToFlag() == 0);
    DestroyTask(task);
    Reset();
    task = MakeTask(false);
    task->m_iTargetDoor = 8;
    CHECK(task->ComputeTargetDoorOppositeToFlag() == 0);
    DestroyTask(task);
}

void TestFlagsAndPrepare() {
    Reset();
    Self* task = MakeTask();
    task->m_iTargetDoor = 10;
    task->m_iTargetDoorOppositeToFlag = 8;
    Put<uint8>(g_vehicle.b, 0x5E9, 5);
    task->SetVehicleFlags(Ped());
    CHECK(task->m_nDoorFlagsSet == (0x11 | 0x22));
    CHECK(task->m_nNumGettingInSet == 1);
    CHECK(Get<uint8>(g_vehicle.b, 0x5E9) == 6);
    CHECK(g.setGettingInCalls == 2);

    // Same flag for the opposite door: no second set.
    Reset();
    task = MakeTask();
    task->m_iTargetDoor = 10;
    task->m_iTargetDoorOppositeToFlag = 8;
    g.doorFlag2 = g.doorFlag;
    task->SetVehicleFlags(Ped());
    CHECK(g.setGettingInCalls == 1);
    CHECK(task->m_nDoorFlagsSet == 0x11);

    // PrepareVehicle: cruise byte saved, then zeroed unless
    // player + door to open + not openable.
    Put<uint8>(g_vehicle.b, 0x500, 42);
    task->PrepareVehicleForPedEnter(Ped());
    CHECK(task->m_fCruiseSpeed == 42.0f);
    CHECK(Get<uint8>(g_vehicle.b, 0x500) == 0);
    g.isPlayer = true;
    g.openableDoor = false;
    Put<uint8>(g_vehicle.b, 0x500, 7);
    task->PrepareVehicleForPedEnter(Ped());
    CHECK(Get<uint8>(g_vehicle.b, 0x500) == 7);

    // PreparePed: flag bit cleared, duck aborted.
    Put<uint64>(g_ped.b, 0x28, 3);
    g.duck = g_duck.b;
    task->PreparePedForVehicleEnter(Ped());
    CHECK(Get<uint64>(g_ped.b, 0x28) == 2);
    CHECK(g_duckAbortCalls == 1);

    // Utility delta = door pos - ped pos.
    task->m_iTargetDoor = 10;
    task->CreateTaskUtilityLineUpPedWithCar(Ped());
    CHECK(task->m_pTaskUtilityLineUpPedWithCar != nullptr);
    CHECK(Near(g.utilityVec.x, 9) && Near(g.utilityVec.y, 20) &&
          Near(g.utilityVec.z, 30));
    CHECK(g.utilityArgs[0] == 600 && g.utilityArgs[1] == 0 &&
          g.utilityArgs[2] == 10);
    DestroyTask(task);
}

void TestMakeAbortable() {
    Reset();
    Self* task = MakeTask();
    task->m_iTargetDoor = 10;
    g.doorToClose = true;
    CHECK(task->MakeAbortable(Ped(), 2, nullptr));
    CHECK(g_subAbortCalls == 1 && g_subAbortPriority == 2);
    CHECK(g.standStillProcess == 1);
    CHECK(g.setPedOutProcess == 1);
    CHECK(g.closeDoorAbort == 1);

    g_subType = 800;
    g_subAbort = false;
    CHECK(!task->MakeAbortable(Ped(), 1, nullptr));
    g_subType = 801;
    CHECK(!task->MakeAbortable(Ped(), 1, nullptr));
    DestroyTask(task);

    Reset();
    task = MakeTask(true, false, false, false, false);
    CHECK(task->MakeAbortable(Ped(), 1, nullptr));
    DestroyTask(task);
}

void TestCreateFirst() {
    Reset();
    timerStorage = 12345;
    Self* task = MakeTask();
    g.vehicleHealthy = false;
    CHECK(task->CreateFirstSubTask(Ped()) == nullptr);
    CHECK(task->m_iEnterCarStartTime == 12345);
    DestroyTask(task);

    Reset();
    task = MakeTask();
    Put<int32>(g_vehicle.b, 0x734, 5);
    CTask* sub = task->CreateFirstSubTask(Ped());
    CHECK(sub != nullptr);
    CHECK(Get<void*>(sub, 0x18) == g_vehicle.b);
    CHECK(g.allocSizes.back() == 0x20);
    FreeTask(sub);
    DestroyTask(task);

    // Already in the target vehicle: drive timed inline.
    Reset();
    task = MakeTask();
    Put<uint8>(g_ped.b, 0x585, 1);
    Put<void*>(g_ped.b, 0x708, g_vehicle.b);
    sub = task->CreateFirstSubTask(Ped());
    CHECK(Get<void*>(sub, 0x10) == g_vehicle.b);
    CHECK(Get<int32>(sub, 0x34) == -1);
    CHECK(Get<int32>(sub, 0x74) == -1);
    // Flag byte: top bits kept, bit 3 set, bits 0-1 cleared.
    CHECK(Get<uint8>(sub, 0x70) == 0xC8);
    FreeTask(sub);
    DestroyTask(task);

    // In another vehicle: leave car inline.
    Reset();
    task = MakeTask();
    Put<uint8>(g_ped.b, 0x585, 1);
    Put<void*>(g_ped.b, 0x708, g_driver.b);
    sub = task->CreateFirstSubTask(Ped());
    CHECK(Get<void*>(sub, 0x18) == g_driver.b);
    CHECK(Get<uint16>(sub, 0x28) == 1);
    CHECK(Get<int32>(sub, 0x3C) == 15);
    CHECK(Get<float>(sub, 0x40) == 4.0f);
    CHECK(Get<float>(sub, 0x44) == 1.0f);
    FreeTask(sub);
    DestroyTask(task);

    // Go to door, with nearest-door override for model 539.
    Reset();
    task = MakeTask();
    task->m_iTargetSeat = 2;
    Put<uint8>(g_ped.b, 0x65, 1);
    Put<int16>(g_vehicle.b, 0x32, 539);
    g.nearestDoor = true;
    sub = task->CreateFirstSubTask(Ped());
    CHECK(g.lastCtor == "goToCarDoor");
    CHECK(g.ctorArgs[0] == 6 && g.ctorArgs[1] == 1 &&
          g.ctorArgs[2] == 2);
    CHECK(task->m_iTargetDoor == 10);
    CHECK(Get<int32>(sub, 0x44) == 10);
    CHECK(Get<uint8>(sub, 0x58) == 1);
    FreeTask(sub);
    DestroyTask(task);
}

void TestCreateSubTask() {
    Reset();
    Self* task = MakeTask();
    task->m_iTargetDoor = 10;
    struct Case {
        int32 type;
        const char* ctor;
        std::size_t size;
    };
    for (Case c : {Case{801, "carAlign", 0x40},
                   Case{802, "openDoor", 0x40},
                   Case{803, "openLocked", 0x38},
                   Case{804, "pickUpBike", 0x38},
                   Case{805, "closeInside", 0x38},
                   Case{806, "closeOutside", 0x38},
                   Case{807, "carGetIn", 0x48},
                   Case{808, "carShuffle", 0x38},
                   Case{810, "waitForDoor", 0x20},
                   Case{811, "setInPassenger", 0x40},
                   Case{812, "setInDriver", 0x38},
                   Case{816, "setPedOut", 0x28},
                   Case{820, "slowDrag", 0x40},
                   Case{800, "goToCarDoor", 0x68},
                   Case{203, "standStill", 0x28}}) {
        CTask* sub = task->CreateSubTask(c.type, Ped());
        CHECK(sub != nullptr);
        CHECK(g.lastCtor == c.ctor);
        CHECK(g.allocSizes.back() == c.size);
        FreeTask(sub);
    }
    CHECK(task->CreateSubTask(999, Ped()) == nullptr);

    // 820 help text shown once.
    displayedQuitHelpStorage = false;
    g.isPlayer = true;
    CTask* sub = task->CreateSubTask(820, Ped());
    CHECK(g.helpCalls == 1 && g.helpKey == "JCK_HLP");
    FreeTask(sub);
    sub = task->CreateSubTask(820, Ped());
    CHECK(g.helpCalls == 1);
    FreeTask(sub);
    g.isPlayer = false;

    // 208 fall: anim for door 10, door status bump.
    g.doorStatus = 2;
    sub = task->CreateSubTask(208, Ped());
    CHECK(g.lastCtor == "fallAndGetUp");
    CHECK(g.ctorArgs[0] == 0x1B && g.ctorArgs[2] == 2000);
    CHECK(g.positionOutCalls == 1);
    CHECK(g.setDoorStatusCalls == 1 && g.setDoorStatusValue == 3);
    FreeTask(sub);

    // 1302: cop car event + cruise restore for the player.
    Reset();
    task = MakeTask();
    task->m_iTargetDoor = 10;
    task->m_nDoorFlagsSet = 0x11;
    task->m_fCruiseSpeed = 33.0f;
    g.isPlayer = true;
    g.lawEnforcement = true;
    Put<void*>(g_vehicle.b, 0x5A0, g_driver.b);
    CHECK(task->CreateSubTask(1302, Ped()) == nullptr);
    CHECK(g.eventGroupAddCalls == 1);
    CHECK(Get<uint8>(g_vehicle.b, 0x500) == 33);
    DestroyTask(task);
}

void TestControl() {
    Reset();
    Self* task = MakeTask();
    g.isPlayer = true;
    g.quitCarEnter = true;
    task->m_iTargetDoor = 10;
    g.slowJackedPed = g_dragged.b;
    Put<uint8>(g_dragged.b, 0x587, 0x20);
    g_subType = 801;
    CHECK(task->ControlSubTask(Ped()) ==
          reinterpret_cast<CTask*>(g_sub.b));
    CHECK(task->m_bQuitAfterOpeningDoor == 1);
    CHECK(task->m_bQuitAfterDraggingPedOut == 0);
    DestroyTask(task);

    // Unhealthy vehicle: aborting, subtask aborted.
    Reset();
    task = MakeTask();
    g.vehicleHealthy = false;
    g_subType = 801;
    task->ControlSubTask(Ped());
    CHECK(task->m_bIsAborting);
    CHECK(g_subAbortCalls == 1 && g_subAbortPriority == 0);
    DestroyTask(task);

    // Type 800: target pos copied; player quit returns null.
    Reset();
    task = MakeTask();
    g_subType = 800;
    Put<int32>(g_sub.b, 0x44, 10);
    Put<CVector>(g_sub.b, 0x48, CVector(7, 8, 9));
    g.isPlayer = true;
    g.quitCarEnter = true;
    // First quit check needs quitAfterDragging clear; it
    // will set it. Second check still quits -> nullptr.
    CHECK(task->ControlSubTask(Ped()) == nullptr);
    CHECK(task->m_vTargetDoorPos.x == 7);
    DestroyTask(task);
}

void TestCreateNext() {
    // Aborting: 811 -> set ped out, others -> 1302/null.
    Reset();
    Self* task = MakeTask();
    task->m_bIsAborting = true;
    g_subType = 811;
    CTask* sub = task->CreateNextSubTask(Ped());
    CHECK(g.lastCtor == "setPedOut" && g.ctorArgs[1] == 1);
    FreeTask(sub);
    g_subType = 801;
    CHECK(task->CreateNextSubTask(Ped()) == nullptr);
    g_subType = 999;
    CHECK(task->CreateNextSubTask(Ped()) == nullptr);
    DestroyTask(task);

    // 800 door in use, player: wait for door.
    Reset();
    task = MakeTask();
    g_subType = 800;
    Put<uint8>(g_sub.b, 0x59, 1);
    Put<int32>(g_sub.b, 0x44, 8);
    Put<CVector>(g_sub.b, 0x48, CVector(1, 2, 3));
    g.doorInUse = true;
    g.isPlayer = true;
    Put<void*>(g_ped.b, 0x540, g_intel.b);
    sub = task->CreateNextSubTask(Ped());
    CHECK(g.lastCtor == "waitForDoor");
    CHECK(g.ctorArgs[0] == 8 && g.ctorArgs[1] == 10);
    CHECK(g.setMoveStateCalls == 1);
    CHECK(g.setRealMoveAnimCalls == 1);
    FreeTask(sub);
    DestroyTask(task);

    // 800 door ready: flags + utility + align.
    Reset();
    task = MakeTask();
    g_subType = 800;
    Put<uint8>(g_sub.b, 0x59, 1);
    Put<int32>(g_sub.b, 0x44, 10);
    sub = task->CreateNextSubTask(Ped());
    CHECK(g.lastCtor == "carAlign");
    CHECK(task->m_pTaskUtilityLineUpPedWithCar != nullptr);
    CHECK(task->m_nNumGettingInSet == 1);
    FreeTask(sub);
    DestroyTask(task);

    // 802 too fast for a non-player: fall and get up.
    Reset();
    task = MakeTask();
    g_subType = 802;
    Put<float>(g_vehicle.b, 0x68, 1.0f);
    sub = task->CreateNextSubTask(Ped());
    CHECK(g.lastCtor == "fallAndGetUp");
    CHECK((Get<uint64>(g_ped.b, 0x28) & 1) == 1);
    FreeTask(sub);
    DestroyTask(task);

    // 802 slow jack, same group, door to close: close it.
    Reset();
    task = MakeTask();
    g_subType = 802;
    task->m_iTargetDoor = 10;
    g.slowJackRequired = true;
    g.slowJackedPed = g_dragged.b;
    g.sameGroup = true;
    g.isDriver = true;
    sub = task->CreateNextSubTask(Ped());
    CHECK(g.lastCtor == "closeOutside");
    CHECK(task->m_pDraggedPed ==
          reinterpret_cast<CPed*>(g_dragged.b));
    FreeTask(sub);
    DestroyTask(task);

    // 820 quit after dragging: wait until ped out, vector
    // negated for door 10.
    Reset();
    task = MakeTask(true, false, true);
    g_subType = 820;
    task->m_iTargetDoor = 10;
    task->m_pDraggedPed = reinterpret_cast<CPed*>(g_dragged.b);
    sub = task->CreateNextSubTask(Ped());
    CHECK(g.lastCtor == "waitUntilOut");
    CHECK(g.ctorVec.x == -1.0f);
    CHECK(task->m_bQuitAfterDraggingPedOut == 0);
    FreeTask(sub);
    DestroyTask(task);

    // 208 with carry-on: back to CreateFirstSubTask (boat).
    Reset();
    task = MakeTask(true, false, false, true);
    g_subType = 208;
    Put<int32>(g_vehicle.b, 0x734, 5);
    sub = task->CreateNextSubTask(Ped());
    CHECK(sub != nullptr);
    CHECK(Get<void*>(sub, 0x18) == g_vehicle.b);
    FreeTask(sub);
    DestroyTask(task);
}

void TestAfterAlign() {
    // Openable door: open it, occupant LookAt.
    Reset();
    Self* task = MakeTask();
    task->m_iTargetDoor = 10;
    Put<void*>(g_vehicle.b, 0x5A8, g_passenger.b);
    CTask* sub = task->CreateNextSubTask_AfterSimpleCarAlign(Ped());
    CHECK(g.lastCtor == "openDoor");
    CHECK(g.lookAtCalls == 1);
    FreeTask(sub);
    DestroyTask(task);

    // Locked door.
    Reset();
    task = MakeTask();
    task->m_iTargetDoor = 10;
    g.openableDoor = false;
    sub = task->CreateNextSubTask_AfterSimpleCarAlign(Ped());
    CHECK(g.lastCtor == "openLocked");
    FreeTask(sub);
    DestroyTask(task);

    // Quick jack possible: nullptr.
    Reset();
    task = MakeTask();
    g.quickJackPossible = true;
    CHECK(task->CreateNextSubTask_AfterSimpleCarAlign(Ped()) ==
          nullptr);
    DestroyTask(task);

    // Bike slow jack: 820 + bike jacked for the driver.
    Reset();
    task = MakeTask();
    task->m_iTargetDoor = 10;
    Put<int32>(g_vehicle.b, 0x734, 9);
    g.slowJackRequired = true;
    g.slowJackedPed = g_dragged.b;
    Put<void*>(g_vehicle.b, 0x5A0, g_dragged.b);
    sub = task->CreateNextSubTask_AfterSimpleCarAlign(Ped());
    CHECK(g.lastCtor == "bikeJacked");
    CHECK(g.ctorArgs[0] == 10 && g.ctorArgs[2] == 1);
    CHECK(g.addTaskCalls == 1);
    FreeTask(sub);
    DestroyTask(task);

    // Normal slow jack, same group: close door.
    Reset();
    task = MakeTask();
    task->m_iTargetDoor = 10;
    g.doorToOpen = false;
    g.slowJackRequired = true;
    g.slowJackedPed = g_dragged.b;
    g.sameGroup = true;
    g.isDriver = true;
    sub = task->CreateNextSubTask_AfterSimpleCarAlign(Ped());
    CHECK(g.lastCtor == "closeOutside");
    FreeTask(sub);
    DestroyTask(task);
}

void TestCameraStick() {
    // Type 805: accelerate/brake polled, refs untouched.
    Reset();
    Self* task = MakeTask();
    g_subType = 805;
    float a = 1, b = 2, c = 3, d = 4;
    task->GetCameraStickModifier(Ped(), 1.0f, a, b, c, d);
    CHECK(g.accelerateCalls == 1 && g.brakeCalls == 1);
    CHECK(a == 1 && b == 2 && c == 3 && d == 4);
    DestroyTask(task);

    // Stick moved: choice 3, no modifier.
    Reset();
    task = MakeTask();
    g_subType = 802;
    g.aimLeftRight = 30.0f;
    task->GetCameraStickModifier(Ped(), 1.0f, a, b, c, d);
    CHECK(task->m_nCamMovementChoice == 3);
    DestroyTask(task);

    // Accelerate: choice 2, d/c adjusted by the rate.
    Reset();
    task = MakeTask();
    g_subType = 802;
    g.accelerate = 100;
    Put<float>(g_colModel.b, 0x4, -2.0f);
    a = 1; b = 0; c = 3; d = 4;
    task->GetCameraStickModifier(Ped(), 1.0f, a, b, c, d);
    CHECK(task->m_nCamMovementChoice == 2);
    CHECK(d != 4.0f);
    CHECK(Near(c, 3.0f - 0.04f));
    DestroyTask(task);
}

} // namespace

int main() {
    TestCtorDtor();
    TestSmall();
    TestFlagsAndPrepare();
    TestMakeAbortable();
    TestCreateFirst();
    TestCreateSubTask();
    TestControl();
    TestCreateNext();
    TestAfterAlign();
    TestCameraStick();
    std::printf("test_task_complex_enter_car: OK\n");
    return 0;
}
