// Host tests for CTaskComplexLeaveBoat
// (source/game/Task/TaskComplexLeaveBoat.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the out-of-line
// definition), the rest are strong and live only here
// (base-class stubs are strong because
// tests/collision_stubs.cpp carries weak inert versions).
// No libc/libm/std:: stubs (malloc/free and the global
// new/delete are the real ones); the base-class typeinfo
// placeholder follows the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexLeaveBoat.h"

namespace {
struct Raw {
    alignas(8) char b[0x100];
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
int g_registerCalls = 0, g_cleanupCalls = 0, g_deleteCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
int g_complexCtorCalls = 0;
void* g_setOutVehicle = nullptr;
int32 g_setOutDoor = -1;
bool g_setOutSensible = false;
int g_vehicleRefCalls = 0, g_getVehicleCalls = 0;
int32 g_getVehicleRef = -99;
int g_fenceCalls = 0;
int g_serializeErrors = 0, g_errorExpected = 0, g_errorActual = 0;
std::vector<uint8> g_saved;
std::vector<uint8> g_loadQueue;
std::vector<int32> g_loadSizes;

void Reset() {
    for (Raw* r : {&g_ped, &g_vehicle, &g_sub})
        std::memset(r->b, 0, sizeof(r->b));
    g_allocSizes.clear();
    g_registerCalls = g_cleanupCalls = g_deleteCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_complexCtorCalls = 0;
    g_setOutVehicle = nullptr;
    g_setOutDoor = -1;
    g_setOutSensible = false;
    g_vehicleRefCalls = g_getVehicleCalls = 0;
    g_getVehicleRef = -99;
    g_fenceCalls = 0;
    g_serializeErrors = g_errorExpected = g_errorActual = 0;
    g_saved.clear();
    g_loadQueue.clear();
    g_loadSizes.clear();
}

using Task = CTaskComplexLeaveBoat;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
Task* MakeTask(bool withVehicle = true, int32 door = 7) {
    Task* task =
        new Task(withVehicle ? Vehicle() : nullptr, door);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    return task;
}
int32 SavedInt(std::size_t index) {
    int32 value;
    std::memcpy(&value, g_saved.data() + index * 4, 4);
    return value;
}
void QueueLoadInt(int32 value) {
    const uint8* bytes = reinterpret_cast<const uint8*>(&value);
    g_loadQueue.insert(g_loadQueue.end(), bytes, bytes + 4);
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
__attribute__((weak)) void* StubGetVehicle(int32 ref)
    asm("_ZN6CPools10GetVehicleEi");
__attribute__((weak)) void* StubGetVehicle(int32 ref) {
    ++g_getVehicleCalls;
    g_getVehicleRef = ref;
    return g_vehicle.b;
}
__attribute__((weak)) void StubSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSaveData(void* data, int32 size) {
    const uint8* bytes = static_cast<const uint8*>(data);
    g_saved.insert(g_saved.end(), bytes, bytes + size);
}
__attribute__((weak)) void StubLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoadData(void* data, int32 size) {
    g_loadSizes.push_back(size);
    if (size == 2) { // data fence, consumed and discarded
        std::memset(data, 0, 2);
        return;
    }
    assert(g_loadQueue.size() >= static_cast<std::size_t>(size));
    std::memcpy(data, g_loadQueue.data(), size);
    g_loadQueue.erase(g_loadQueue.begin(),
                      g_loadQueue.begin() + size);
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
void StubTaskDelete(void* p) {
    ++g_deleteCalls;
    std::free(p);
}
void StubComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* self) {
    ++g_complexCtorCalls;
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
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
bool StubComplexAbort(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubComplexAbort(void*, void*, int32, const void*) {
    return true;
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSetPedOutCtor(void* self, void* vehicle, int32 door,
                       bool sensible)
    asm("_ZN23CTaskSimpleCarSetPedOutC1EP8CVehicleib");
void StubSetPedOutCtor(void* self, void* vehicle, int32 door,
                       bool sensible) {
    std::memset(self, 0xAB, 0x28);
    g_setOutVehicle = vehicle;
    g_setOutDoor = door;
    g_setOutSensible = sensible;
}
int32 StubVehicleRef(void*) asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 StubVehicleRef(void*) {
    ++g_vehicleRefCalls;
    return 42;
}
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() { ++g_fenceCalls; }
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrors;
    g_errorExpected = expected;
    g_errorActual = actual;
}
} // extern "C"

namespace {
struct Derived : Task {
    Derived() : Task(nullptr, 3) {}
    int32 GetTaskType() const override { return 999; }
};
void CheckSetPedOut() {
    assert(g_allocSizes.back() == 0x28);
    assert(g_setOutVehicle == g_vehicle.b);
    // Stored door (7) is ignored; always 0 (quirk).
    assert(g_setOutDoor == 0);
    assert(g_setOutSensible);
}
} // namespace

int main() {
    // Ctor / type / dtor, with and without a vehicle.
    Reset();
    useDataFence = 0;
    Task* task = MakeTask();
    assert(task->m_pTargetVehicle == Vehicle());
    assert(task->m_iTargetDoor == 7);
    assert(task->GetTaskType() == 716);
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_vehicle.b);
    assert(g_registerRef ==
           reinterpret_cast<void**>(&task->m_pTargetVehicle));
    delete task;
    assert(g_cleanupCalls == 1);
    assert(g_deleteCalls == 1);

    Reset();
    task = MakeTask(false, -2);
    assert(g_registerCalls == 0);
    assert(task->m_iTargetDoor == -2);
    delete task;
    assert(g_cleanupCalls == 0);

    // Clone: 0x28 allocation, vehicle + door copied and
    // the vehicle registered again.
    Reset();
    task = MakeTask(true, 5);
    g_registerCalls = 0;
    g_allocSizes.clear();
    CTask* clone = task->Clone();
    assert(g_allocSizes.back() == 0x28);
    assert(Get<void*>(clone, 0x18) == g_vehicle.b);
    assert(Get<int32>(clone, 0x20) == 5);
    assert(g_registerCalls == 1);
    std::free(clone);
    delete task;

    // Clone with null vehicle: no register.
    Reset();
    task = MakeTask(false, 5);
    clone = task->Clone();
    assert(Get<void*>(clone, 0x18) == nullptr);
    assert(g_registerCalls == 0);
    std::free(clone);
    delete task;

    // CreateFirstSubTask / CreateSubTask(816): SetPedOut
    // with door 0 regardless of the stored door; other
    // types nullptr. Null vehicle is passed through.
    Reset();
    task = MakeTask();
    CTask* sub = task->CreateFirstSubTask(Ped());
    CheckSetPedOut();
    std::free(sub);
    sub = task->CreateSubTask(816);
    CheckSetPedOut();
    std::free(sub);
    assert(task->CreateSubTask(815) == nullptr);
    assert(task->CreateSubTask(1302) == nullptr);
    delete task;

    Reset();
    task = MakeTask(false);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_setOutVehicle == nullptr);
    assert(g_setOutDoor == 0);
    std::free(sub);
    delete task;

    // CreateNextSubTask always nullptr; ControlSubTask
    // returns the current subtask (even null) unchanged.
    Reset();
    task = MakeTask();
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    task->m_pSubTask = nullptr;
    assert(task->ControlSubTask(Ped()) == nullptr);
    delete task;

    // Serialize: type + vehicle ref + door; -1 for null
    // vehicle; fence before each save when enabled.
    Reset();
    useDataFence = 1;
    task = MakeTask(true, 9);
    task->Serialize();
    assert(g_saved.size() == 12);
    assert(SavedInt(0) == 716);
    assert(SavedInt(1) == 42);
    assert(SavedInt(2) == 9);
    assert(g_vehicleRefCalls == 1);
    assert(g_fenceCalls == 3);
    delete task;

    Reset();
    useDataFence = 0;
    task = MakeTask(false, 9);
    task->Serialize();
    assert(g_saved.size() == 12);
    assert(SavedInt(0) == 716);
    assert(SavedInt(1) == -1);
    assert(SavedInt(2) == 9);
    assert(g_vehicleRefCalls == 0);
    assert(g_fenceCalls == 0);
    delete task;

    // Serialize with a foreign task type: saves the type,
    // then reports the error and stops.
    Reset();
    Derived derived;
    derived.Serialize();
    assert(g_saved.size() == 4);
    assert(SavedInt(0) == 999);
    assert(g_serializeErrors == 1);
    assert(g_errorExpected == 716);
    assert(g_errorActual == 999);

    // CreateTask: vehicle ref + door, fence consumed
    // before each load when enabled.
    Reset();
    useDataFence = 1;
    QueueLoadInt(42);
    QueueLoadInt(11);
    CTask* created = Task::CreateTask();
    assert(g_getVehicleCalls == 1);
    assert(g_getVehicleRef == 42);
    assert(g_allocSizes.back() == 0x28);
    assert(Get<void*>(created, 0x18) == g_vehicle.b);
    assert(Get<int32>(created, 0x20) == 11);
    assert(g_registerCalls == 1);
    assert((g_loadSizes == std::vector<int32>{2, 4, 2, 4}));
    assert(useDataFence == 1); // restored after each fence
    delete created;

    // CreateTask with ref -1: null vehicle, no pool lookup,
    // no register, no fence loads when disabled.
    Reset();
    useDataFence = 0;
    QueueLoadInt(-1);
    QueueLoadInt(0);
    created = Task::CreateTask();
    assert(g_getVehicleCalls == 0);
    assert(Get<void*>(created, 0x18) == nullptr);
    assert(Get<int32>(created, 0x20) == 0);
    assert(g_registerCalls == 0);
    assert((g_loadSizes == std::vector<int32>{4, 4}));
    delete created;

    std::printf("all tests passed\n");
    return 0;
}
