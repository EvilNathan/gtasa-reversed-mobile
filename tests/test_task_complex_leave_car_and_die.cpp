// Host tests for CTaskComplexLeaveCarAndDie
// (source/game/Task/TaskComplexLeaveCarAndDie.cpp).
// Recording fakes for every external; stubs for already-
// reversed symbols are weak (attribute in front of the
// out-of-line definition), the not-yet-reversed ones with
// weak inert stubs in tests/collision_stubs.cpp
// (AddDataFence, GettPoolVehicleRef, ClassSerializeError)
// are strong and live only here. No libc/libm/std:: or
// global new/delete stubs (malloc/free are the real ones;
// CTask::operator new/delete are class-specific reversed
// symbols, stubbed weak to record allocation sizes). The
// base-class typeinfo storage is provided like the other
// task tests; no vptr is asserted.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexLeaveCarAndDie.h"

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

Raw g_ped, g_vehicle, g_sub;
std::vector<std::size_t> g_allocSizes;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
int g_leaveCtorCalls = 0, g_leaveDtorCalls = 0;
void* g_leaveVehicle = nullptr;
int32 g_leaveDoor = -1, g_leaveDelay = -1;
bool g_leaveSensible = true, g_leaveForce = false;
int g_setPedStateCalls = 0;
void* g_setPedStatePed = nullptr;
int32 g_setPedStateValue = -1;
int g_baseFirstCalls = 0;
void* g_baseFirstSelf = nullptr;
void* g_baseFirstPed = nullptr;
int g_getVehicleCalls = 0, g_getVehicleRefArg = 0;
int g_vehicleRefCalls = 0;
void* g_vehicleRefArg = nullptr;
int g_fenceCalls = 0;
int g_serializeErrors = 0;
int32 g_errorExpected = 0, g_errorActual = 0;
std::vector<uint8> g_saved, g_load;
std::size_t g_loadPos = 0;
std::vector<int> g_loadSizes, g_loadFenceStates, g_saveSizes;

void Reset() {
    for (Raw* r : {&g_ped, &g_vehicle, &g_sub})
        std::memset(r->b, 0, sizeof(r->b));
    g_allocSizes.clear();
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_leaveCtorCalls = g_leaveDtorCalls = 0;
    g_leaveVehicle = nullptr;
    g_leaveDoor = g_leaveDelay = -1;
    g_leaveSensible = true;
    g_leaveForce = false;
    g_setPedStateCalls = 0;
    g_setPedStatePed = nullptr;
    g_setPedStateValue = -1;
    g_baseFirstCalls = 0;
    g_baseFirstSelf = g_baseFirstPed = nullptr;
    g_getVehicleCalls = g_getVehicleRefArg = 0;
    g_vehicleRefCalls = 0;
    g_vehicleRefArg = nullptr;
    g_fenceCalls = 0;
    g_serializeErrors = 0;
    g_errorExpected = g_errorActual = 0;
    g_saved.clear();
    g_load.clear();
    g_loadPos = 0;
    g_loadSizes.clear();
    g_loadFenceStates.clear();
    g_saveSizes.clear();
}

using Task = CTaskComplexLeaveCarAndDie;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
template <typename T>
void Queue(T value) {
    const std::size_t at = g_load.size();
    g_load.resize(at + sizeof(T));
    std::memcpy(g_load.data() + at, &value, sizeof(T));
}

// Counts virtual GetTaskType calls through Serialize; the
// returned type can be forced off 705 for the error path.
struct CountingTask : Task {
    mutable int typeCalls = 0;
    int32 forcedType = 705;
    CountingTask() : Task(nullptr, 8, 250) {}
    int32 GetTaskType() const override {
        ++typeCalls;
        return forcedType;
    }
};
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char leaveCarTypeInfo[32] asm("_ZTI20CTaskComplexLeaveCar");
uint8 useDataFence asm("UseDataFence") = 0;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
}
__attribute__((weak)) void StubCleanup(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void*, void**) {
    ++g_cleanupCalls;
}
// Emulates the reversed LeaveCar ctor defaults as read from
// the locked build (blend 4.0f at +0x40; the repo ctor
// writes 0.0f — see the header conflict note — so the class
// under test re-stores 4.0f either way).
__attribute__((weak)) void StubLeaveCtor(void* self, void* vehicle,
                                         int32 door, int32 delay,
                                         bool sensible, bool force)
    asm("_ZN20CTaskComplexLeaveCarC2EP8CVehicleiibb");
__attribute__((weak)) void StubLeaveCtor(void* self, void* vehicle,
                                         int32 door, int32 delay,
                                         bool sensible, bool force) {
    ++g_leaveCtorCalls;
    g_leaveVehicle = vehicle;
    g_leaveDoor = door;
    g_leaveDelay = delay;
    g_leaveSensible = sensible;
    g_leaveForce = force;
    Put<void*>(self, 0x8, nullptr);  // m_pParent
    Put<void*>(self, 0x10, nullptr); // m_pSubTask
    Put<void*>(self, 0x18, vehicle);
    Put<int32>(self, 0x20, door);
    Put<int32>(self, 0x24, delay);
    Put<uint8>(self, 0x28, sensible ? 1 : 0);
    Put<uint8>(self, 0x29, force ? 1 : 0);
    Put<uint8>(self, 0x2A, 0); // m_bDie
    Put<void*>(self, 0x30, nullptr);
    Put<uint16>(self, 0x38, 0);
    Put<int32>(self, 0x3C, 15);
    Put<float>(self, 0x40, 4.0f);
    Put<float>(self, 0x44, 1.0f);
    Put<uint8>(self, 0x48, 0);
    if (vehicle)
        StubRegister(vehicle,
                     reinterpret_cast<void**>(
                         static_cast<char*>(self) + 0x18));
}
__attribute__((weak)) void StubLeaveDtor(void* self)
    asm("_ZN20CTaskComplexLeaveCarD2Ev");
__attribute__((weak)) void StubLeaveDtor(void* self) {
    ++g_leaveDtorCalls;
    if (Get<void*>(self, 0x18))
        StubCleanup(Get<void*>(self, 0x18),
                    reinterpret_cast<void**>(
                        static_cast<char*>(self) + 0x18));
}
__attribute__((weak)) void* StubBaseFirst(void* self, void* ped)
    asm("_ZN20CTaskComplexLeaveCar18CreateFirstSubTaskEP4CPed");
__attribute__((weak)) void* StubBaseFirst(void* self, void* ped) {
    ++g_baseFirstCalls;
    g_baseFirstSelf = self;
    g_baseFirstPed = ped;
    // The ped state must already be set when the base runs.
    assert(g_setPedStateCalls == 1);
    return g_sub.b;
}
__attribute__((weak)) bool StubLeaveAbortable(void*, void*, int32,
                                              const void*)
    asm("_ZN20CTaskComplexLeaveCar13MakeAbortableEP4CPediPK6CEvent");
__attribute__((weak)) bool StubLeaveAbortable(void*, void*, int32,
                                              const void*) {
    return false;
}
__attribute__((weak)) void* StubLeaveNext(void*, void*)
    asm("_ZN20CTaskComplexLeaveCar17CreateNextSubTaskEP4CPed");
__attribute__((weak)) void* StubLeaveNext(void*, void*) {
    return nullptr;
}
__attribute__((weak)) void* StubLeaveControl(void*, void*)
    asm("_ZN20CTaskComplexLeaveCar14ControlSubTaskEP4CPed");
__attribute__((weak)) void* StubLeaveControl(void*, void*) {
    return nullptr;
}
__attribute__((weak)) void StubSetPedState(void* ped, int32 state)
    asm("_ZN4CPed11SetPedStateE9ePedState");
__attribute__((weak)) void StubSetPedState(void* ped, int32 state) {
    ++g_setPedStateCalls;
    g_setPedStatePed = ped;
    g_setPedStateValue = state;
}
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // expose uninitialised fields
    return p;
}
__attribute__((weak)) void StubTaskDelete(void* p)
    asm("_ZN5CTaskdlEPv");
__attribute__((weak)) void StubTaskDelete(void* p) { std::free(p); }
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
__attribute__((weak)) void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
__attribute__((weak)) bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
__attribute__((weak)) bool StubIsSimple(const void*) {
    return false;
}
__attribute__((weak)) void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
__attribute__((weak)) void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
__attribute__((weak)) void* StubGetVehicle(int32 ref)
    asm("_ZN6CPools10GetVehicleEi");
__attribute__((weak)) void* StubGetVehicle(int32 ref) {
    ++g_getVehicleCalls;
    g_getVehicleRefArg = ref;
    return g_vehicle.b;
}
__attribute__((weak)) void StubSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSaveData(void* data, int32 size) {
    g_saveSizes.push_back(size);
    const uint8* bytes = static_cast<const uint8*>(data);
    g_saved.insert(g_saved.end(), bytes, bytes + size);
}
__attribute__((weak)) void StubLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoadData(void* data, int32 size) {
    g_loadSizes.push_back(size);
    g_loadFenceStates.push_back(useDataFence);
    std::memcpy(data, g_load.data() + g_loadPos,
                static_cast<std::size_t>(size));
    g_loadPos += static_cast<std::size_t>(size);
}
} // extern "C"

// --- strong stubs (not reversed yet) ----------------------------
extern "C" {
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() { ++g_fenceCalls; }
int32 StubVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 StubVehicleRef(void* vehicle) {
    ++g_vehicleRefCalls;
    g_vehicleRefArg = vehicle;
    return 42;
}
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrors;
    g_errorExpected = expected;
    g_errorActual = actual;
}
} // extern "C"

int main() {
    // Ctor: base gets (vehicle, door, delay, false, true),
    // m_bDie set, defaults as in the locked build.
    Reset();
    useDataFence = 0;
    Task* task = new Task(Vehicle(), 8, 250);
    assert(g_allocSizes.back() == 0x50);
    assert(g_leaveCtorCalls == 1);
    assert(g_leaveVehicle == g_vehicle.b);
    assert(g_leaveDoor == 8 && g_leaveDelay == 250);
    assert(!g_leaveSensible && g_leaveForce);
    assert(task->m_pTargetVehicle == Vehicle());
    assert(task->m_iTargetDoor == 8);
    assert(task->m_iDelayTime == 250);
    assert(!task->m_bSensibleLeaveCar && task->m_bForceGetOut);
    assert(task->m_bDie);
    assert(task->m_pTaskUtilityLineUpPedWithCar == nullptr);
    assert(task->m_nDoorFlagsSet == 0 &&
           task->m_nNumGettingInSet == 0);
    assert(task->m_dieAnim == 15);
    assert(task->m_fDieAnimBlendDelta == 4.0f);
    assert(task->m_fDieAnimSpeed == 1.0f);
    assert(task->m_bIsInAir == 0);
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_vehicle.b);
    assert(g_registerRef ==
           reinterpret_cast<void**>(&task->m_pTargetVehicle));
    assert(task->GetTaskType() == 705);
    delete task;
    assert(g_leaveDtorCalls == 1);
    assert(g_cleanupCalls == 1);

    // Ctor/dtor with null vehicle: no register/cleanup.
    Reset();
    task = new Task(nullptr, 0, 0);
    assert(g_registerCalls == 0);
    assert(task->m_bDie && !task->m_bSensibleLeaveCar &&
           task->m_bForceGetOut);
    delete task;
    assert(g_leaveDtorCalls == 1 && g_cleanupCalls == 0);

    // Clone: only vehicle/door/delay copied; sensible/force
    // hard-coded, die fields reset (quirk).
    Reset();
    task = new Task(Vehicle(), 10, 99);
    Put<uint8>(task, 0x28, 3); // poked sensible byte
    Put<uint8>(task, 0x29, 0); // poked force byte
    task->m_bDie = false;
    task->m_dieAnim = 36;
    task->m_fDieAnimBlendDelta = 1000.0f;
    task->m_fDieAnimSpeed = 0.5f;
    task->m_nDoorFlagsSet = 7;
    g_registerCalls = 0;
    CTask* clone = task->Clone();
    assert(g_allocSizes.back() == 0x50);
    assert(Get<void*>(clone, 0x18) == g_vehicle.b);
    assert(Get<int32>(clone, 0x20) == 10);
    assert(Get<int32>(clone, 0x24) == 99);
    assert(Get<uint8>(clone, 0x28) == 0); // sensible reset
    assert(Get<uint8>(clone, 0x29) == 1); // force reset
    assert(Get<uint8>(clone, 0x2A) == 1); // m_bDie set
    assert(Get<void*>(clone, 0x30) == nullptr);
    assert(Get<uint16>(clone, 0x38) == 0);
    assert(Get<int32>(clone, 0x3C) == 15);
    assert(Get<float>(clone, 0x40) == 4.0f);
    assert(Get<float>(clone, 0x44) == 1.0f);
    assert(Get<uint8>(clone, 0x48) == 0);
    assert(g_registerCalls == 1);
    delete static_cast<Task*>(clone);
    delete task;

    // CreateFirstSubTask: ped state 54, then base, whose
    // result is returned unchanged.
    Reset();
    task = new Task(Vehicle(), 8, 250);
    CTask* sub = task->CreateFirstSubTask(Ped());
    assert(g_setPedStateCalls == 1);
    assert(g_setPedStatePed == g_ped.b);
    assert(g_setPedStateValue == 54);
    assert(g_baseFirstCalls == 1);
    assert(g_baseFirstSelf == task);
    assert(g_baseFirstPed == g_ped.b);
    assert(sub == reinterpret_cast<CTask*>(g_sub.b));
    delete task;

    // Serialize: type, vehicle ref, door, delay; no bools.
    Reset();
    useDataFence = 1;
    task = new Task(Vehicle(), 8, 250);
    task->Serialize();
    assert(g_vehicleRefCalls == 1);
    assert(g_vehicleRefArg == g_vehicle.b);
    assert(g_fenceCalls == 4);
    assert((g_saveSizes == std::vector<int>{4, 4, 4, 4}));
    assert(g_saved.size() == 16);
    assert(Get<int32>(g_saved.data(), 0) == 705);
    assert(Get<int32>(g_saved.data(), 4) == 42);
    assert(Get<int32>(g_saved.data(), 8) == 8);    // door
    assert(Get<int32>(g_saved.data(), 12) == 250); // delay
    assert(g_serializeErrors == 0);
    delete task;

    // Serialize, null vehicle: ref -1, no fence when off,
    // GettPoolVehicleRef not called.
    Reset();
    useDataFence = 0;
    task = new Task(nullptr, 11, 5);
    task->Serialize();
    assert(g_vehicleRefCalls == 0);
    assert(g_fenceCalls == 0);
    assert(Get<int32>(g_saved.data(), 4) == -1);
    assert(Get<int32>(g_saved.data(), 8) == 11);
    assert(Get<int32>(g_saved.data(), 12) == 5);
    delete task;

    // Serialize call counts: twice on match, three times on
    // mismatch; mismatch saves only the type, then errors.
    Reset();
    useDataFence = 0;
    CountingTask* counting = new CountingTask;
    counting->Serialize();
    assert(counting->typeCalls == 2);
    assert(g_serializeErrors == 0);
    assert(g_saved.size() == 16);
    delete counting;
    Reset();
    counting = new CountingTask;
    counting->forcedType = 999;
    counting->Serialize();
    assert(counting->typeCalls == 3);
    assert(g_serializeErrors == 1);
    assert(g_errorExpected == 705 && g_errorActual == 999);
    assert(g_saved.size() == 4);
    assert(Get<int32>(g_saved.data(), 0) == 999);
    assert(g_vehicleRefCalls == 0);
    delete counting;

    // CreateTask: ref, door, delay in Serialize order (no
    // swap, unlike the base class).
    Reset();
    useDataFence = 1;
    Queue<uint16>(0xBEEF);
    Queue<int32>(42);
    Queue<uint16>(0xBEEF);
    Queue<int32>(8); // door first on the wire
    Queue<uint16>(0xBEEF);
    Queue<int32>(250); // delay second
    CTask* created = Task::CreateTask();
    assert(g_getVehicleCalls == 1 && g_getVehicleRefArg == 42);
    assert(g_allocSizes.back() == 0x50);
    assert(Get<void*>(created, 0x18) == g_vehicle.b);
    assert(Get<int32>(created, 0x20) == 8);
    assert(Get<int32>(created, 0x24) == 250);
    assert(Get<uint8>(created, 0x28) == 0);
    assert(Get<uint8>(created, 0x29) == 1);
    assert(Get<uint8>(created, 0x2A) == 1);
    assert(Get<float>(created, 0x40) == 4.0f);
    assert((g_loadSizes == std::vector<int>{2, 4, 2, 4, 2, 4}));
    for (std::size_t i = 0; i < g_loadFenceStates.size(); ++i)
        assert(g_loadFenceStates[i] == (i % 2 == 0 ? 0 : 1));
    assert(useDataFence == 1); // restored
    assert(g_registerCalls == 1);
    delete static_cast<Task*>(created);

    // CreateTask, ref -1: null vehicle, no pool lookup.
    Reset();
    useDataFence = 0;
    Queue<int32>(-1);
    Queue<int32>(9);
    Queue<int32>(7);
    created = Task::CreateTask();
    assert(g_getVehicleCalls == 0);
    assert(Get<void*>(created, 0x18) == nullptr);
    assert(Get<int32>(created, 0x20) == 9);
    assert(Get<int32>(created, 0x24) == 7);
    assert(g_registerCalls == 0);
    delete static_cast<Task*>(created);

    std::printf("all tests passed\n");
    return 0;
}
