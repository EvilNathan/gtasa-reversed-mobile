// Host tests for CTaskComplexLeaveCarAndWander
// (source/game/Task/TaskComplexLeaveCarAndWander.cpp).
// Recording fakes for every external; stubs for already-
// reversed symbols are weak (attribute in front of the
// out-of-line definition), the rest are strong and live only
// here — including CTaskSimple's ctor, a not-yet-reversed
// base that also has a weak inert stub in
// tests/collision_stubs.cpp. No libc/libm/std:: stubs
// (malloc/free and the global new/delete are the real
// ones). The base-class typeinfo is provided like the other
// task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskComplexLeaveCarAndWander.h"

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

Raw g_ped, g_vehicle, g_sub, g_intel, g_wander, g_slot4;
void* g_subVtable[16];
void* g_slot4Vtable[16];
int g_subType = 704;
int g_slot4Type = 912;

int32 FakeSubType(const void*) { return g_subType; }
int32 FakeSlot4Type(const void*) { return g_slot4Type; }

std::vector<std::size_t> g_allocSizes;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
int g_wanderCalls = 0;
const void* g_wanderArg = nullptr;
int g_setTaskCalls = 0, g_setTaskSlot = -1;
void* g_setTaskManager = nullptr;
void* g_setTaskTask = nullptr;
bool g_setTaskKeep = true;
int g_getVehicleCalls = 0, g_getVehicleRefArg = 0;
int g_vehicleRefCalls = 0;
int g_fenceCalls = 0;
int g_serializeErrors = 0;
int g_simpleCtorCalls = 0;
void* g_simpleCtorSelf = nullptr;
std::vector<uint8> g_saved, g_load;
std::size_t g_loadPos = 0;
std::vector<int> g_loadSizes;
std::vector<int> g_loadFenceStates;
std::vector<int> g_saveSizes;

int g_leaveCalls = 0;
void* g_leaveVehicle = nullptr;
int32 g_leaveDoor = -1, g_leaveDelay = -1;
bool g_leaveSensible = false, g_leaveForce = true;

void Reset() {
    for (Raw* r : {&g_ped, &g_vehicle, &g_sub, &g_intel,
                   &g_wander, &g_slot4})
        std::memset(r->b, 0, sizeof(r->b));
    for (int i = 0; i < 16; ++i)
        g_subVtable[i] = g_slot4Vtable[i] = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_slot4Vtable[5] = reinterpret_cast<void*>(&FakeSlot4Type);
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<void*>(g_slot4.b, 0, g_slot4Vtable);
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    g_subType = 704;
    g_slot4Type = 912;
    g_allocSizes.clear();
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_wanderCalls = 0;
    g_wanderArg = nullptr;
    g_setTaskCalls = 0;
    g_setTaskSlot = -1;
    g_setTaskManager = g_setTaskTask = nullptr;
    g_setTaskKeep = true;
    g_getVehicleCalls = g_getVehicleRefArg = 0;
    g_vehicleRefCalls = 0;
    g_fenceCalls = 0;
    g_serializeErrors = 0;
    g_simpleCtorCalls = 0;
    g_simpleCtorSelf = nullptr;
    g_saved.clear();
    g_load.clear();
    g_loadPos = 0;
    g_loadSizes.clear();
    g_loadFenceStates.clear();
    g_saveSizes.clear();
    g_leaveCalls = 0;
    g_leaveVehicle = nullptr;
    g_leaveDoor = g_leaveDelay = -1;
    g_leaveSensible = false;
    g_leaveForce = true;
}

using Task = CTaskComplexLeaveCarAndWander;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
Task* MakeTask(bool sensible = true, bool withVehicle = true) {
    Task* task =
        new Task(withVehicle ? Vehicle() : nullptr, 8, 250,
                 sensible);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    return task;
}
template <typename T>
void Queue(T value) {
    const std::size_t at = g_load.size();
    g_load.resize(at + sizeof(T));
    std::memcpy(g_load.data() + at, &value, sizeof(T));
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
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
__attribute__((weak)) void* StubWander(const void* ped)
    asm("_ZN18CTaskComplexWander22GetWanderTaskByPedTypeERK4CPed");
__attribute__((weak)) void* StubWander(const void* ped) {
    ++g_wanderCalls;
    g_wanderArg = ped;
    return g_wander.b;
}
__attribute__((weak)) void StubSetTask(void* manager, void* task,
                                       int32 slot, bool keep)
    asm("_ZN12CTaskManager7SetTaskEP5CTaskib");
__attribute__((weak)) void StubSetTask(void* manager, void* task,
                                       int32 slot, bool keep) {
    ++g_setTaskCalls;
    g_setTaskManager = manager;
    g_setTaskTask = task;
    g_setTaskSlot = slot;
    g_setTaskKeep = keep;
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
__attribute__((weak)) void StubLeaveCtor(void* self, void* vehicle,
                                         int32 door, int32 delay,
                                         bool sensible, bool force)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
__attribute__((weak)) void StubLeaveCtor(void* self, void* vehicle,
                                         int32 door, int32 delay,
                                         bool sensible, bool force) {
    ++g_leaveCalls;
    g_leaveVehicle = vehicle;
    g_leaveDoor = door;
    g_leaveDelay = delay;
    g_leaveSensible = sensible;
    g_leaveForce = force;
    // Emulate the reversed ctor's field defaults.
    Put<void*>(self, 0x18, vehicle);
    Put<int32>(self, 0x20, door);
    Put<int32>(self, 0x24, delay);
    Put<uint8>(self, 0x28, sensible ? 1 : 0);
    Put<uint8>(self, 0x29, force ? 1 : 0);
    Put<uint8>(self, 0x2A, 0);
    Put<void*>(self, 0x30, nullptr);
    Put<uint16>(self, 0x38, 0);
    Put<int32>(self, 0x3C, 15);
    Put<float>(self, 0x40, 0.0f);
    Put<float>(self, 0x44, 1.0f);
    Put<uint8>(self, 0x48, 0);
    if (vehicle)
        StubRegister(vehicle,
                     reinterpret_cast<void**>(
                         static_cast<char*>(self) + 0x18));
}
} // extern "C"

// --- strong stubs (not reversed yet) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // expose uninitialised fields
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubSimpleCtor(void* self) {
    ++g_simpleCtorCalls;
    g_simpleCtorSelf = self;
    Put<void*>(self, 0x8, nullptr);
}
void StubComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) {}
void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
bool StubMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubMakeAbortable(void*, void*, int32, const void*) {
    return false;
}
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
int32 StubVehicleRef(void*) asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 StubVehicleRef(void*) {
    ++g_vehicleRefCalls;
    return 42;
}
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() { ++g_fenceCalls; }
void StubSerializeError(int32, int32)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32, int32) { ++g_serializeErrors; }
} // extern "C"

int main() {
    // Ctor / type / pad quirk.
    Reset();
    useDataFence = 0;
    Task* task = MakeTask();
    assert(task->m_pTargetVehicle == Vehicle());
    assert(task->m_iTargetDoor == 8);
    assert(task->m_iDelayTime == 250);
    assert(task->m_bSensibleLeaveCar);
    assert(Get<uint8>(task, 0x29) == 0xAB); // pad untouched
    assert(Get<uint8>(task, 0x2F) == 0xAB);
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_vehicle.b);
    assert(g_registerRef ==
           reinterpret_cast<void**>(&task->m_pTargetVehicle));
    assert(g_allocSizes.back() == 0x30);
    assert(task->GetTaskType() == 707);
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    delete task;
    assert(g_cleanupCalls == 1);

    // Ctor/dtor with null vehicle: no register/cleanup.
    Reset();
    task = MakeTask(false, false);
    assert(!task->m_bSensibleLeaveCar);
    assert(g_registerCalls == 0);
    delete task;
    assert(g_cleanupCalls == 0);

    // Clone: fields copied, sensible byte raw (quirk).
    Reset();
    task = MakeTask(true);
    Put<uint8>(task, 0x28, 3); // poked raw byte
    g_registerCalls = 0;
    CTask* clone = task->Clone();
    assert(Get<void*>(clone, 0x18) == g_vehicle.b);
    assert(Get<int32>(clone, 0x20) == 8);
    assert(Get<int32>(clone, 0x24) == 250);
    assert(Get<uint8>(clone, 0x28) == 3); // not masked
    assert(g_registerCalls == 1);
    std::free(clone);
    delete task;

    // CreateSubTask 704: inline leave-car quirks.
    Reset();
    task = MakeTask(true);
    Put<uint8>(task, 0x28, 3);
    g_registerCalls = 0;
    CTask* sub = task->CreateSubTask(704);
    assert(g_allocSizes.back() == 0x50);
    assert(g_leaveCalls == 1);
    assert(g_leaveVehicle == g_vehicle.b);
    assert(g_leaveDoor == 8 && g_leaveDelay == 250);
    assert(g_leaveSensible && !g_leaveForce);
    assert(Get<uint8>(sub, 0x28) == 3); // raw byte survives
    assert(Get<uint8>(sub, 0x29) == 0);
    assert(Get<uint8>(sub, 0x2A) == 0);
    assert(Get<void*>(sub, 0x30) == nullptr);
    assert(Get<int32>(sub, 0x3C) == 15);
    assert(Get<float>(sub, 0x40) == 4.0f); // quirk vs ctor 0
    assert(Get<float>(sub, 0x44) == 1.0f);
    assert(Get<uint8>(sub, 0x48) == 0);
    assert(g_registerCalls == 1);
    std::free(sub);
    delete task;

    // CreateSubTask 200: inline CTaskSimpleNone, size 0x10,
    // vtable from the weak extern (null on host + 0x10).
    Reset();
    task = MakeTask();
    sub = task->CreateSubTask(200);
    assert(g_allocSizes.back() == 0x10);
    assert(g_simpleCtorCalls == 1);
    assert(g_simpleCtorSelf == sub);
    assert(Get<void*>(sub, 0) ==
           reinterpret_cast<void*>(static_cast<std::uintptr_t>(
               0x10)));
    assert(Get<void*>(sub, 0x8) == nullptr);
    std::free(sub);
    assert(task->CreateSubTask(707) == nullptr);
    assert(task->CreateSubTask(912) == nullptr);
    assert(task->CreateSubTask(-1) == nullptr);
    delete task;

    // CreateFirstSubTask: ped flag bit 8 picks 704 vs 200.
    Reset();
    task = MakeTask(false);
    Put<uint64>(g_ped.b, 0x584, 0x100);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_leaveCalls == 1 && g_simpleCtorCalls == 0);
    std::free(sub);
    Put<uint64>(g_ped.b, 0x584, 0x200); // other bit only
    sub = task->CreateFirstSubTask(Ped());
    assert(g_simpleCtorCalls == 1 && g_leaveCalls == 1);
    std::free(sub);
    delete task;

    // CreateNextSubTask 704, slot 4 empty: wander installed,
    // nullptr returned.
    Reset();
    task = MakeTask();
    g_subType = 704;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(g_wanderCalls == 1 && g_wanderArg == g_ped.b);
    assert(g_setTaskCalls == 1);
    assert(g_setTaskManager == g_intel.b + 8);
    assert(g_setTaskTask == g_wander.b);
    assert(g_setTaskSlot == 4 && !g_setTaskKeep);
    delete task;

    // CreateNextSubTask 200: same wander install.
    Reset();
    task = MakeTask();
    g_subType = 200;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(g_wanderCalls == 1 && g_setTaskCalls == 1);
    delete task;

    // Slot 4 already wander (912): nothing installed.
    Reset();
    task = MakeTask();
    g_subType = 704;
    Put<void*>(g_intel.b, 0x28, g_slot4.b);
    g_slot4Type = 912;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(g_wanderCalls == 0 && g_setTaskCalls == 0);
    delete task;

    // Slot 4 occupied by another type: wander overwrites.
    Reset();
    task = MakeTask();
    g_subType = 200;
    Put<void*>(g_intel.b, 0x28, g_slot4.b);
    g_slot4Type = 900;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(g_wanderCalls == 1 && g_setTaskCalls == 1);
    assert(g_setTaskManager == g_intel.b + 8);
    delete task;

    // CreateNextSubTask, other subtask type: nothing happens.
    Reset();
    task = MakeTask();
    g_subType = 707;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(g_wanderCalls == 0 && g_setTaskCalls == 0);
    delete task;

    // Serialize: type, vehicle ref, door, delay, sensible.
    Reset();
    useDataFence = 1;
    task = MakeTask(true);
    Put<uint8>(task, 0x28, 3); // raw byte saved as-is
    task->Serialize();
    assert(g_vehicleRefCalls == 1);
    assert(g_fenceCalls == 5);
    assert((g_saveSizes == std::vector<int>{4, 4, 4, 4, 1}));
    assert(g_saved.size() == 17);
    assert(Get<int32>(g_saved.data(), 0) == 707);
    assert(Get<int32>(g_saved.data(), 4) == 42);
    assert(Get<int32>(g_saved.data(), 8) == 8);   // door
    assert(Get<int32>(g_saved.data(), 12) == 250); // delay
    assert(g_saved[16] == 3);
    assert(g_serializeErrors == 0);
    delete task;

    // Serialize, null vehicle: ref -1, no fence when off.
    Reset();
    useDataFence = 0;
    task = MakeTask(false, false);
    task->Serialize();
    assert(g_vehicleRefCalls == 0);
    assert(g_fenceCalls == 0);
    assert(Get<int32>(g_saved.data(), 4) == -1);
    assert(g_saved[16] == 0);
    delete task;

    // CreateTask: ints swapped vs Serialize (quirk) — first
    // int read is the delay, second the door; sensible byte
    // masked to one bit.
    Reset();
    useDataFence = 1;
    Queue<uint16>(0xBEEF);
    Queue<int32>(42);
    Queue<uint16>(0xBEEF);
    Queue<int32>(250); // delay first on the wire
    Queue<uint16>(0xBEEF);
    Queue<int32>(8); // door second
    Queue<uint16>(0xBEEF);
    Queue<uint8>(3);
    CTask* created = Task::CreateTask();
    assert(g_getVehicleCalls == 1 && g_getVehicleRefArg == 42);
    assert(Get<void*>(created, 0x18) == g_vehicle.b);
    assert(Get<int32>(created, 0x20) == 8);
    assert(Get<int32>(created, 0x24) == 250);
    assert(Get<uint8>(created, 0x28) == 1); // 3 & 1
    assert((g_loadSizes ==
            std::vector<int>{2, 4, 2, 4, 2, 4, 2, 1}));
    for (std::size_t i = 0; i < g_loadFenceStates.size(); ++i)
        assert(g_loadFenceStates[i] == (i % 2 == 0 ? 0 : 1));
    assert(useDataFence == 1); // restored
    assert(g_registerCalls == 1);
    delete static_cast<Task*>(created);

    // CreateTask, ref -1: null vehicle, no pool lookup.
    Reset();
    useDataFence = 0;
    Queue<int32>(-1);
    Queue<int32>(0);
    Queue<int32>(0);
    Queue<uint8>(2); // 2 & 1 == 0
    created = Task::CreateTask();
    assert(g_getVehicleCalls == 0);
    assert(Get<void*>(created, 0x18) == nullptr);
    assert(Get<uint8>(created, 0x28) == 0);
    assert(g_registerCalls == 0);
    delete static_cast<Task*>(created);

    std::printf("all tests passed\n");
    return 0;
}
