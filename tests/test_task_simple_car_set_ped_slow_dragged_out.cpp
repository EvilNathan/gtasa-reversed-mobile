// Host tests for CTaskSimpleCarSetPedSlowDraggedOut
// (source/game/Task/TaskSimpleCarSetPedSlowDraggedOut.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the definition), the not-yet-reversed base
// CTaskSimple/CTask and ComputeAnimDoorOffsets /
// FindZCoorForPed / m_vehicleAnimGroups stubs are strong
// and live only here (base stubs must beat the weak inert
// ones in tests/collision_stubs.cpp). No
// libc/libm/std::/global new/delete or vtable/typeinfo
// stubs (compile with -fno-rtti). Reversed != verified:
// these tests pin the behaviour read from the disassembly,
// not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleCarSetPedSlowDraggedOut.h"

namespace {
struct Vec {
    float x, y, z;
};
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

Raw g_vehicle, g_ped, g_handling, g_intelligence, g_pedMatrix,
    g_vehicleMatrix, g_other;
void* g_pedVtable[32];
std::vector<std::size_t> g_allocSizes;
std::vector<void*> g_allocs;
int g_deleteCalls = 0;
int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerVehicle = nullptr;
void** g_registerRef = nullptr;
int g_doorFlagCalls = 0;
void* g_doorFlagVehicle = nullptr;
int32 g_doorFlagDoor = -99;
bool g_doorFlagArg = false;
int g_removePassengerCalls = 0;
bool g_shrinkCountOnRemove = false;
int g_removeDriverCalls = 0;
bool g_removeDriverArg = false;
int g_isLawCalls = 0;
bool g_isLawResult = false;
int g_changeLawCalls = 0;
uint8 g_changeLawState = 99;
bool g_isPlayerResult = false;
int g_playerOnFootCalls = 0;
int g_standStillCalls = 0;
int32 g_standStillDuration = 0;
bool g_standStillForever = false, g_standStillTillStopped = true;
float g_standStillBlend = 0.0f;
int g_wanderCalls = 0;
void* g_wanderResult = nullptr;
int g_setTaskCalls = 0;
void* g_setTaskManager = nullptr;
void* g_setTaskTask = nullptr;
int32 g_setTaskSlot = -99;
bool g_setTaskArg = true;
int g_restartCalls = 0, g_updateStatCalls = 0,
    g_replaceWeaponCalls = 0;
int g_offsetsCalls = 0;
const void* g_offsetsGroup = nullptr;
int32 g_offsetsIndex = -99;
Vec g_offsetsResult{0, 0, 0};
int g_multiplyCalls = 0;
const void* g_multiplyMatrix = nullptr;
Vec g_multiplyVec{0, 0, 0};
Vec g_multiplyResult{0, 0, 0};
int g_findZCalls = 0;
Vec g_findZSeen{0, 0, 0};
float g_findZZ = 0.0f;
int g_calcOrientCalls = 0;
int g_isRoomCalls = 0;
void* g_isRoomVehicle = nullptr;
int32 g_isRoomDoor = -99;
Vec g_isRoomOffset{0, 0, 0};
bool g_isRoomResult = true;
int g_posOutCalls = 0;
int32 g_posOutDoor = -99;
void* g_posOutVehicle = nullptr;
bool g_posOutArg = false;
int g_setPedStateCalls = 0;
int32 g_setPedStateState = -99;
int32 g_setPedStateSeen6A4 = -99;
int g_slot24Calls = 0;
int32 g_slot24Seen6A4 = -99;

void FakeSlot24(void* ped) {
    ++g_slot24Calls;
    g_slot24Seen6A4 = Get<int32>(ped, 0x6A4);
}

void ResetFakes() {
    for (Raw* r : {&g_vehicle, &g_ped, &g_handling,
                   &g_intelligence, &g_pedMatrix,
                   &g_vehicleMatrix, &g_other})
        std::memset(r->b, 0, sizeof(r->b));
    std::memset(g_pedVtable, 0, sizeof(g_pedVtable));
    g_pedVtable[24] = reinterpret_cast<void*>(&FakeSlot24);
    Put<void*>(g_ped.b, 0, g_pedVtable);
    Put<void*>(g_vehicle.b, 0x4A8, g_handling.b);
    Put<uint8>(g_handling.b, 0xDE, 3);
    Put<void*>(g_ped.b, 0x538, g_intelligence.b);
    Put<void*>(g_ped.b, 0x708, g_vehicle.b);
    for (void* p : g_allocs)
        std::free(p);
    g_allocs.clear();
    g_allocSizes.clear();
    g_deleteCalls = 0;
    g_baseCtorCalls = g_baseDtorCalls = 0;
    g_registerCalls = g_cleanupCalls = 0;
    g_registerVehicle = nullptr;
    g_registerRef = nullptr;
    g_doorFlagCalls = 0;
    g_doorFlagVehicle = nullptr;
    g_doorFlagDoor = -99;
    g_doorFlagArg = false;
    g_removePassengerCalls = 0;
    g_shrinkCountOnRemove = false;
    g_removeDriverCalls = 0;
    g_removeDriverArg = false;
    g_isLawCalls = 0;
    g_isLawResult = false;
    g_changeLawCalls = 0;
    g_changeLawState = 99;
    g_isPlayerResult = false;
    g_playerOnFootCalls = 0;
    g_standStillCalls = 0;
    g_standStillDuration = 0;
    g_standStillForever = false;
    g_standStillTillStopped = true;
    g_standStillBlend = 0.0f;
    g_wanderCalls = 0;
    g_wanderResult = g_other.b;
    g_setTaskCalls = 0;
    g_setTaskManager = g_setTaskTask = nullptr;
    g_setTaskSlot = -99;
    g_setTaskArg = true;
    g_restartCalls = g_updateStatCalls = g_replaceWeaponCalls = 0;
    g_offsetsCalls = 0;
    g_offsetsGroup = nullptr;
    g_offsetsIndex = -99;
    g_offsetsResult = {0, 0, 0};
    g_multiplyCalls = 0;
    g_multiplyMatrix = nullptr;
    g_multiplyVec = {0, 0, 0};
    g_multiplyResult = {0, 0, 0};
    g_findZCalls = 0;
    g_findZSeen = {0, 0, 0};
    g_findZZ = 0.0f;
    g_calcOrientCalls = 0;
    g_isRoomCalls = 0;
    g_isRoomVehicle = nullptr;
    g_isRoomDoor = -99;
    g_isRoomOffset = {0, 0, 0};
    g_isRoomResult = true;
    g_posOutCalls = 0;
    g_posOutDoor = -99;
    g_posOutVehicle = nullptr;
    g_posOutArg = false;
    g_setPedStateCalls = 0;
    g_setPedStateState = -99;
    g_setPedStateSeen6A4 = -99;
    g_slot24Calls = 0;
    g_slot24Seen6A4 = -99;
}
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
using Self = CTaskSimpleCarSetPedSlowDraggedOut;
} // namespace

extern "C" {
// Strong: not defined by any reversed TU yet.
char vehicleAnimGroupsStorage[0x94 * 256]
    asm("_ZN21CVehicleAnimGroupData19m_vehicleAnimGroupsE");

// Strong: base not reversed yet, weak inert stubs exist in
// tests/collision_stubs.cpp.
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
    void* mem = std::malloc(size);
    g_allocs.push_back(mem);
    return mem;
}
void FakeTaskDelete(void* ptr) asm("_ZN5CTaskdlEPv");
void FakeTaskDelete(void* ptr) {
    ++g_deleteCalls;
    for (auto it = g_allocs.begin(); it != g_allocs.end(); ++it)
        if (*it == ptr) {
            g_allocs.erase(it);
            break;
        }
    std::free(ptr);
}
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
// Strong: not reversed yet.
Vec FakeComputeAnimDoorOffsets(const void* group, int32 index)
    asm("_ZN17CVehicleAnimGroup22ComputeAnimDoorOffsetsEi");
Vec FakeComputeAnimDoorOffsets(const void* group, int32 index) {
    ++g_offsetsCalls;
    g_offsetsGroup = group;
    g_offsetsIndex = index;
    return g_offsetsResult;
}
void FakeFindZCoorForPed(Vec* pos)
    asm("_ZN13CPedPlacement15FindZCoorForPedEP7CVector");
void FakeFindZCoorForPed(Vec* pos) {
    ++g_findZCalls;
    g_findZSeen = *pos;
    pos->z = g_findZZ;
}

// Weak: already reversed.
__attribute__((weak)) Vec msVecStorage
    asm("_ZN13CCarEnterExit24ms_vecPedGetUpAnimOffsetE");
__attribute__((weak)) void FakeRegisterReference(void* entity,
                                                 void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void FakeRegisterReference(void* entity,
                                                 void** ref) {
    ++g_registerCalls;
    g_registerVehicle = entity;
    g_registerRef = ref;
}
__attribute__((weak)) void FakeCleanUpOldReference(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void FakeCleanUpOldReference(void*, void**) {
    ++g_cleanupCalls;
}
__attribute__((weak)) int32 FakeComputeDoorFlag(const void* vehicle,
                                                int32 door, bool arg)
    asm("_ZN13CCarEnterExit15ComputeDoorFlagERK8CVehicleib");
__attribute__((weak)) int32 FakeComputeDoorFlag(const void* vehicle,
                                                int32 door,
                                                bool arg) {
    ++g_doorFlagCalls;
    g_doorFlagVehicle = const_cast<void*>(vehicle);
    g_doorFlagDoor = door;
    g_doorFlagArg = arg;
    return 123; // must be discarded
}
__attribute__((weak)) void FakeRemovePassenger(void* vehicle,
                                               void*)
    asm("_ZN8CVehicle15RemovePassengerEP4CPed");
__attribute__((weak)) void FakeRemovePassenger(void* vehicle,
                                               void*) {
    ++g_removePassengerCalls;
    if (g_shrinkCountOnRemove)
        Put<uint8>(vehicle, 0x5EC, 1);
}
__attribute__((weak)) void FakeRemoveDriver(void*, bool arg)
    asm("_ZN8CVehicle12RemoveDriverEb");
__attribute__((weak)) void FakeRemoveDriver(void*, bool arg) {
    ++g_removeDriverCalls;
    g_removeDriverArg = arg;
}
__attribute__((weak)) bool FakeIsLaw(const void*)
    asm("_ZNK8CVehicle23IsLawEnforcementVehicleEv");
__attribute__((weak)) bool FakeIsLaw(const void*) {
    ++g_isLawCalls;
    return g_isLawResult;
}
__attribute__((weak)) void FakeChangeLaw(void*, uint8 state)
    asm("_ZN8CVehicle22ChangeLawEnforcerStateEh");
__attribute__((weak)) void FakeChangeLaw(void*, uint8 state) {
    ++g_changeLawCalls;
    g_changeLawState = state;
}
__attribute__((weak)) bool FakeIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool FakeIsPlayer(const void*) {
    return g_isPlayerResult;
}
__attribute__((weak)) void* FakePlayerOnFootCtor(void* mem)
    asm("_ZN23CTaskSimplePlayerOnFootC1Ev");
__attribute__((weak)) void* FakePlayerOnFootCtor(void* mem) {
    ++g_playerOnFootCalls;
    return mem;
}
__attribute__((weak)) void* FakeStandStillCtor(void* mem,
                                               int32 duration,
                                               bool forever,
                                               bool tillStopped,
                                               float blend)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
__attribute__((weak)) void* FakeStandStillCtor(void* mem,
                                               int32 duration,
                                               bool forever,
                                               bool tillStopped,
                                               float blend) {
    ++g_standStillCalls;
    g_standStillDuration = duration;
    g_standStillForever = forever;
    g_standStillTillStopped = tillStopped;
    g_standStillBlend = blend;
    return mem;
}
__attribute__((weak)) void* FakeWander(const void*)
    asm("_ZN18CTaskComplexWander22GetWanderTaskByPedTypeERK4CPed");
__attribute__((weak)) void* FakeWander(const void*) {
    ++g_wanderCalls;
    return g_wanderResult;
}
__attribute__((weak)) void FakeSetTask(void* manager, void* task,
                                       int32 slot, bool arg)
    asm("_ZN12CTaskManager7SetTaskEP5CTaskib");
__attribute__((weak)) void FakeSetTask(void* manager, void* task,
                                       int32 slot, bool arg) {
    ++g_setTaskCalls;
    g_setTaskManager = manager;
    g_setTaskTask = task;
    g_setTaskSlot = slot;
    g_setTaskArg = arg;
}
__attribute__((weak)) void FakeRestartAnims(void*)
    asm("_ZN4CPed22RestartNonPartialAnimsEv");
__attribute__((weak)) void FakeRestartAnims(void*) {
    ++g_restartCalls;
}
__attribute__((weak)) void FakeUpdateStat(void*)
    asm("_ZN4CPed24UpdateStatLeavingVehicleEv");
__attribute__((weak)) void FakeUpdateStat(void*) {
    ++g_updateStatCalls;
}
__attribute__((weak)) void FakeReplaceWeapon(void*)
    asm("_ZN4CPed31ReplaceWeaponWhenExitingVehicleEv");
__attribute__((weak)) void FakeReplaceWeapon(void*) {
    ++g_replaceWeaponCalls;
}
__attribute__((weak)) Vec FakeMultiply3x3(const void* matrix,
                                          const Vec& vec)
    asm("_Z11Multiply3x3RK7CMatrixRK7CVector");
__attribute__((weak)) Vec FakeMultiply3x3(const void* matrix,
                                          const Vec& vec) {
    ++g_multiplyCalls;
    g_multiplyMatrix = matrix;
    g_multiplyVec = vec;
    return g_multiplyResult;
}
__attribute__((weak)) void FakeCalcOrient(void*)
    asm("_ZN4CPed23CalculateNewOrientationEv");
__attribute__((weak)) void FakeCalcOrient(void*) {
    ++g_calcOrientCalls;
}
__attribute__((weak)) bool FakeIsRoom(const void* vehicle,
                                      int32 door, Vec* offset)
    asm("_ZN13CCarEnterExit22IsRoomForPedToLeaveCarERK8CVehiclei"
        "P7CVector");
__attribute__((weak)) bool FakeIsRoom(const void* vehicle,
                                      int32 door, Vec* offset) {
    ++g_isRoomCalls;
    g_isRoomVehicle = const_cast<void*>(vehicle);
    g_isRoomDoor = door;
    g_isRoomOffset = *offset;
    return g_isRoomResult;
}
__attribute__((weak)) void FakePedPosOut(void*, int32 door,
                                         void* vehicle, bool arg)
    asm("_ZN4CPed25PositionPedOutOfCollisionEiP8CVehicleb");
__attribute__((weak)) void FakePedPosOut(void*, int32 door,
                                         void* vehicle, bool arg) {
    ++g_posOutCalls;
    g_posOutDoor = door;
    g_posOutVehicle = vehicle;
    g_posOutArg = arg;
}
__attribute__((weak)) void FakeSetPedState(void* ped, int32 state)
    asm("_ZN4CPed11SetPedStateE9ePedState");
__attribute__((weak)) void FakeSetPedState(void* ped, int32 state) {
    ++g_setPedStateCalls;
    g_setPedStateState = state;
    g_setPedStateSeen6A4 = Get<int32>(ped, 0x6A4);
}
} // extern "C"

int main() {
    // Ctor / GetTaskType / MakeAbortable / Clone / dtor.
    ResetFakes();
    {
        Self task(Vehicle(), 11);
        assert(g_baseCtorCalls == 1);
        assert(task.m_pTargetVehicle == Vehicle());
        assert(task.m_iTargetDoor == 11);
        assert(g_registerCalls == 1);
        assert(g_registerVehicle == g_vehicle.b);
        assert(g_registerRef ==
               reinterpret_cast<void**>(&task.m_pTargetVehicle));
        assert(task.GetTaskType() == 822);
        assert(!task.MakeAbortable(Ped(), 0, nullptr));
        assert(!task.MakeAbortable(Ped(), 2, nullptr));

        CTask* cloneBase = task.Clone();
        Self* clone = static_cast<Self*>(cloneBase);
        assert(g_allocSizes.size() == 1);
        assert(g_allocSizes[0] == 0x20);
        assert(clone->m_pTargetVehicle == Vehicle());
        assert(clone->m_iTargetDoor == 11);
        assert(g_registerCalls == 2);
        delete cloneBase; // D0 -> CTask::operator delete
        assert(g_deleteCalls == 1);
        assert(g_cleanupCalls == 1);
    }
    assert(g_cleanupCalls == 2);
    assert(g_baseDtorCalls == 2);

    // Null vehicle: no register/cleanup; ProcessPed early.
    ResetFakes();
    {
        Self task(nullptr, 8);
        assert(g_registerCalls == 0);
        assert(task.ProcessPed(Ped()));
        assert(g_doorFlagCalls == 0);
        assert(g_setTaskCalls == 0);
    }
    assert(g_cleanupCalls == 0);

    // Ped without a vehicle: early even with a target.
    ResetFakes();
    Put<void*>(g_ped.b, 0x708, nullptr);
    {
        Self task(Vehicle(), 8);
        assert(task.ProcessPed(Ped()));
        assert(g_doorFlagCalls == 0);
        assert(g_setTaskCalls == 0);
    }

    // Driver + player + matrices + no room: full path.
    ResetFakes();
    msVecStorage = {0.5f, 0.25f, 9.0f};
    g_isPlayerResult = true;
    g_isLawResult = true;
    g_isRoomResult = false;
    g_offsetsResult = {2.0f, 3.0f, 7.0f}; // z discarded
    g_multiplyResult = {1.0f, -1.0f, 0.5f};
    g_findZZ = 42.0f;
    Put<void*>(g_vehicle.b, 0x5A0, g_ped.b); // driver
    Put<int32>(g_vehicle.b, 0x684, 5);
    Put<int32>(g_ped.b, 0x720, 6);
    Put<void*>(g_ped.b, 0x18, g_pedMatrix.b);
    Put<Vec>(g_pedMatrix.b, 0x30, {10.0f, 20.0f, 30.0f});
    Put<void*>(g_vehicle.b, 0x18, g_vehicleMatrix.b);
    Put<float>(g_vehicleMatrix.b, 0x10, 1.0f);
    Put<float>(g_vehicleMatrix.b, 0x14, 2.0f);
    Put<uint64>(g_ped.b, 0x584, ~uint64(0));
    Put<uint64>(g_ped.b, 0x28, 0);
    Put<Vec>(g_ped.b, 0x68, {1.0f, 2.0f, 3.0f});
    {
        Self task(Vehicle(), 9); // door 9 -> offset index 6
        assert(task.ProcessPed(Ped()));
    }
    assert(g_doorFlagCalls == 1);
    assert(g_doorFlagVehicle == g_vehicle.b);
    assert(g_doorFlagDoor == 9 && g_doorFlagArg);
    assert(g_removeDriverCalls == 1 && g_removeDriverArg);
    assert(g_removePassengerCalls == 0);
    assert(Get<int32>(g_vehicle.b, 0x684) == 1);
    assert(g_isLawCalls == 1);
    assert(g_changeLawCalls == 1 && g_changeLawState == 0);
    assert(g_playerOnFootCalls == 1);
    assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x48);
    assert(g_setTaskCalls == 1);
    assert(g_setTaskManager == g_intelligence.b + 8);
    assert(g_setTaskTask == g_allocs[0]);
    assert(g_setTaskSlot == 4 && !g_setTaskArg);
    assert(g_restartCalls == 1 && g_updateStatCalls == 1);
    assert(g_replaceWeaponCalls == 1);
    assert((Get<uint64>(g_ped.b, 0x584) & 0x100) == 0);
    assert((Get<uint64>(g_ped.b, 0x28) & 1) == 1);
    assert(g_offsetsCalls == 1);
    assert(g_offsetsGroup == vehicleAnimGroupsStorage + 3 * 0x94);
    assert(g_offsetsIndex == 6);
    assert(g_multiplyCalls == 1);
    assert(g_multiplyMatrix == g_pedMatrix.b);
    assert(g_multiplyVec.x == 1.5f && g_multiplyVec.y == 2.75f);
    assert(g_multiplyVec.z == 0.0f); // returned 7 discarded
    assert(g_findZCalls == 1);
    assert(g_findZSeen.x == 11.0f && g_findZSeen.y == 19.0f);
    assert(g_findZSeen.z == 30.5f);
    const Vec pos = Get<Vec>(g_pedMatrix.b, 0x30);
    assert(pos.x == 11.0f && pos.y == 19.0f && pos.z == 42.0f);
    const Vec vel = Get<Vec>(g_ped.b, 0x68);
    assert(vel.x == 0.0f && vel.y == 0.0f && vel.z == 0.0f);
    const float heading = std::atan2(-1.0f, 2.0f);
    assert(Get<float>(g_ped.b, 0x6C8) == heading);
    assert(Get<float>(g_ped.b, 0x6C4) == heading);
    assert(g_calcOrientCalls == 1);
    assert(g_isRoomCalls == 1 && g_isRoomDoor == 9);
    assert(g_isRoomOffset.x == 1.5f && g_isRoomOffset.y == 2.75f);
    assert(g_isRoomOffset.z == 0.0f);
    assert(g_posOutCalls == 1 && g_posOutDoor == 9);
    assert(g_posOutVehicle == g_vehicle.b && g_posOutArg);
    assert((Get<uint64>(g_ped.b, 0x58C) & 8) == 8);
    assert(g_setPedStateCalls == 1 && g_setPedStateState == 1);
    assert(g_setPedStateSeen6A4 == 0); // stored after the call
    assert(Get<int32>(g_ped.b, 0x6A4) == 1);
    assert(g_slot24Calls == 1 && g_slot24Seen6A4 == 1);

    // Passenger duplicates: full scan, stand-still task,
    // no matrices (Multiply gets null, pos at ped+0x8,
    // heading from vehicle+0x14), room -> no pos-out.
    ResetFakes();
    msVecStorage = {0.0f, 0.0f, 0.0f};
    g_offsetsResult = {1.0f, 1.0f, 1.0f};
    g_multiplyResult = {0.0f, 0.0f, 0.0f};
    g_findZZ = 3.0f;
    Put<void*>(g_vehicle.b, 0x5A0, g_other.b); // not driver
    Put<uint8>(g_vehicle.b, 0x5EC, 3);
    Put<void*>(g_vehicle.b, 0x5A8, g_ped.b);
    Put<void*>(g_vehicle.b, 0x5B0, g_other.b);
    Put<void*>(g_vehicle.b, 0x5B8, g_ped.b); // duplicate
    Put<uint8>(g_ped.b, 0x548, 2);
    Put<Vec>(g_ped.b, 0x8, {4.0f, 5.0f, 6.0f});
    Put<float>(g_vehicle.b, 0x14, 1.25f);
    {
        Self task(Vehicle(), 10); // door 10 -> index 5
        assert(task.ProcessPed(Ped()));
    }
    assert(g_removePassengerCalls == 2); // no break
    assert(g_removeDriverCalls == 0);
    assert(g_standStillCalls == 1);
    assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x28);
    assert(g_standStillDuration == 999999);
    assert(g_standStillForever && !g_standStillTillStopped);
    assert(g_standStillBlend == 8.0f);
    assert(g_offsetsIndex == 5);
    assert(g_multiplyMatrix == nullptr); // unchecked quirk
    const Vec pos2 = Get<Vec>(g_ped.b, 0x8);
    assert(pos2.x == 4.0f && pos2.y == 5.0f && pos2.z == 3.0f);
    assert(Get<float>(g_ped.b, 0x6C4) == 1.25f);
    assert(g_isRoomCalls == 1 && g_posOutCalls == 0);

    // Count byte re-read: shrinking it stops the scan.
    ResetFakes();
    g_shrinkCountOnRemove = true;
    Put<void*>(g_vehicle.b, 0x5A0, g_other.b);
    Put<uint8>(g_vehicle.b, 0x5EC, 3);
    Put<void*>(g_vehicle.b, 0x5A8, g_ped.b);
    Put<void*>(g_vehicle.b, 0x5B0, g_ped.b);
    Put<void*>(g_vehicle.b, 0x5B8, g_ped.b);
    {
        Self task(Vehicle(), 8);
        assert(task.ProcessPed(Ped()));
    }
    assert(g_removePassengerCalls == 1);
    assert(g_wanderCalls == 1); // not player, byte != 2
    assert(g_setTaskTask == g_other.b);

    // Driver but lock != 5 and ped int != 6: no law call
    // at all (short-circuit), lock untouched.
    ResetFakes();
    Put<void*>(g_vehicle.b, 0x5A0, g_ped.b);
    Put<int32>(g_vehicle.b, 0x684, 4);
    Put<int32>(g_ped.b, 0x720, 5);
    g_isLawResult = true;
    {
        Self task(Vehicle(), 8);
        assert(task.ProcessPed(Ped()));
    }
    assert(Get<int32>(g_vehicle.b, 0x684) == 4);
    assert(g_isLawCalls == 0);
    assert(g_changeLawCalls == 0);

    // Driver, ped int == 6 but not law enforcement.
    ResetFakes();
    Put<void*>(g_vehicle.b, 0x5A0, g_ped.b);
    Put<int32>(g_ped.b, 0x720, 6);
    g_isLawResult = false;
    {
        Self task(Vehicle(), 18);
        assert(task.ProcessPed(Ped()));
    }
    assert(g_isLawCalls == 1);
    assert(g_changeLawCalls == 0);
    assert(g_offsetsIndex == 5); // door 18

    std::printf("all CTaskSimpleCarSetPedSlowDraggedOut "
                "tests passed\n");
    return 0;
}
