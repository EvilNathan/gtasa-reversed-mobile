// Host tests for CTaskComplexEnterBoatAsDriver
// (source/game/Task/TaskComplexEnterBoatAsDriver.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the out-of-line definition), the rest are strong and live
// only here (base-class stubs are strong because
// tests/collision_stubs.cpp carries weak inert versions).
// No libc/libm/std:: stubs (malloc/free are the real ones);
// the base-class typeinfo placeholders follow the other
// task tests. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexEnterBoatAsDriver.h"

namespace {
struct Raw {
    alignas(8) char b[0x800];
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

// Fake current subtask: configurable type, byte at +0x30.
struct FakeSubTask : CTask {
    char pad[0x30]; // 0x10..0x3F, byte +0x30 is pad[0x20]
    int32 type = 0;
    CTask* Clone() const override { return nullptr; }
    CTask* GetSubTask() const override { return nullptr; }
    bool IsSimpleTask() const override { return false; }
    int32 GetTaskType() const override { return type; }
    bool MakeAbortable(CPed*, int32, const CEvent*) override {
        return false;
    }
};

Raw g_ped, g_vehicle, g_other;
FakeSubTask g_sub;
std::vector<std::size_t> g_allocSizes;
int g_registerCalls = 0, g_cleanupCalls = 0, g_deleteCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
int g_setInCalls = 0, g_getOnSeatCalls = 0, g_steeringCalls = 0;
void* g_ctorVehicle = nullptr;
void* g_ctorUtility = reinterpret_cast<void*>(1);
int g_vehicleRefCalls = 0;
int g_fenceCalls = 0;
int g_serializeErrors = 0, g_errorExpected = 0, g_errorActual = 0;
std::vector<uint8> g_saved;

void Reset() {
    for (Raw* r : {&g_ped, &g_vehicle, &g_other})
        std::memset(r->b, 0, sizeof(r->b));
    std::memset(g_sub.pad, 0, sizeof(g_sub.pad));
    g_sub.type = 0;
    g_allocSizes.clear();
    g_registerCalls = g_cleanupCalls = g_deleteCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_setInCalls = g_getOnSeatCalls = g_steeringCalls = 0;
    g_ctorVehicle = nullptr;
    g_ctorUtility = reinterpret_cast<void*>(1);
    g_vehicleRefCalls = 0;
    g_fenceCalls = 0;
    g_serializeErrors = g_errorExpected = g_errorActual = 0;
    g_saved.clear();
}

using Task = CTaskComplexEnterBoatAsDriver;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
Task* MakeTask(bool withVehicle = true) {
    Task* task = new Task(withVehicle ? Vehicle() : nullptr);
    task->m_pSubTask = &g_sub;
    return task;
}
int32 SavedInt(std::size_t index) {
    int32 value;
    std::memcpy(&value, g_saved.data() + index * 4, 4);
    return value;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskTypeInfo[32] asm("_ZTI5CTask");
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
__attribute__((weak)) void StubSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSaveData(void* data, int32 size) {
    const uint8* bytes = static_cast<const uint8*>(data);
    g_saved.insert(g_saved.end(), bytes, bytes + size);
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
void StubTaskCtor(void* self) asm("_ZN5CTaskC2Ev");
void StubTaskCtor(void* self) { Put<void*>(self, 0x8, nullptr); }
void StubTaskDtor(void*) asm("_ZN5CTaskD2Ev");
void StubTaskDtor(void*) {}
void* StubTaskClone(const void*) asm("_ZNK5CTask5CloneEv");
void* StubTaskClone(const void*) { return nullptr; }
void StubTaskSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubTaskSerialize(void*) {}
void* StubTaskGetSubTask(const void*)
    asm("_ZNK5CTask10GetSubTaskEv");
void* StubTaskGetSubTask(const void*) { return nullptr; }
bool StubTaskIsSimple(const void*)
    asm("_ZNK5CTask12IsSimpleTaskEv");
bool StubTaskIsSimple(const void*) { return true; }
bool StubTaskAbort(void*, void*, int32, const void*)
    asm("_ZN5CTask13MakeAbortableEP4CPediPK6CEvent");
bool StubTaskAbort(void*, void*, int32, const void*) {
    return true;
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
void StubSetPedInCtor(void* self, void* vehicle, void* utility)
    asm("_ZN30CTaskSimpleCarSetPedInAsDriverC1EP8CVehicleP28"
        "CTaskUtilityLineUpPedWithCar");
void StubSetPedInCtor(void* self, void* vehicle, void* utility) {
    std::memset(self, 0xAB, 0x38);
    ++g_setInCalls;
    g_ctorVehicle = vehicle;
    g_ctorUtility = utility;
}
void StubGetOnBoatSeatCtor(void* self, void* vehicle)
    asm("_ZN25CTaskComplexGetOnBoatSeatC1EP8CVehicle");
void StubGetOnBoatSeatCtor(void* self, void* vehicle) {
    std::memset(self, 0xAB, 0x20);
    ++g_getOnSeatCalls;
    g_ctorVehicle = vehicle;
}
void StubSteeringCtor(void* self, void* vehicle)
    asm("_ZN33CTaskComplexGoToBoatSteeringWheelC1EP8CVehicle");
void StubSteeringCtor(void* self, void* vehicle) {
    std::memset(self, 0xAB, 0x38);
    ++g_steeringCalls;
    g_ctorVehicle = vehicle;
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
    Derived() : Task(nullptr) {}
    int32 GetTaskType() const override { return 999; }
};
} // namespace

int main() {
    // Ctor / type / dtor, with and without a vehicle.
    Reset();
    useDataFence = 0;
    Task* task = MakeTask();
    assert(task->m_pTargetVehicle == Vehicle());
    assert(task->GetTaskType() == 715);
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_vehicle.b);
    assert(g_registerRef ==
           reinterpret_cast<void**>(&task->m_pTargetVehicle));
    delete task;
    assert(g_cleanupCalls == 1);
    assert(g_deleteCalls == 1);

    Reset();
    task = MakeTask(false);
    assert(g_registerCalls == 0);
    delete task;
    assert(g_cleanupCalls == 0);

    // Clone: 0x20 allocation, vehicle copied and registered
    // again; null vehicle registers nothing.
    Reset();
    task = MakeTask();
    g_registerCalls = 0;
    g_allocSizes.clear();
    CTask* clone = task->Clone();
    assert(g_allocSizes.back() == 0x20);
    assert(Get<void*>(clone, 0x18) == g_vehicle.b);
    assert(g_registerCalls == 1);
    std::free(clone);
    delete task;

    Reset();
    task = MakeTask(false);
    clone = task->Clone();
    assert(Get<void*>(clone, 0x18) == nullptr);
    assert(g_registerCalls == 0);
    std::free(clone);
    delete task;

    // CreateSubTask: 812/830/831 sizes and ctor arguments;
    // 1302 and anything else nullptr with no allocation.
    Reset();
    task = MakeTask();
    CTask* sub = task->CreateSubTask(812);
    assert(g_allocSizes.back() == 0x38);
    assert(g_setInCalls == 1);
    assert(g_ctorVehicle == g_vehicle.b);
    assert(g_ctorUtility == nullptr);
    std::free(sub);
    sub = task->CreateSubTask(830);
    assert(g_allocSizes.back() == 0x38);
    assert(g_steeringCalls == 1);
    assert(g_ctorVehicle == g_vehicle.b);
    std::free(sub);
    sub = task->CreateSubTask(831);
    assert(g_allocSizes.back() == 0x20);
    assert(g_getOnSeatCalls == 1);
    assert(g_ctorVehicle == g_vehicle.b);
    std::free(sub);
    const std::size_t allocs = g_allocSizes.size();
    assert(task->CreateSubTask(1302) == nullptr);
    assert(task->CreateSubTask(200) == nullptr);
    assert(g_allocSizes.size() == allocs);
    delete task;

    // Null vehicle is passed through to the subtask ctor.
    Reset();
    task = MakeTask(false);
    sub = task->CreateSubTask(830);
    assert(g_ctorVehicle == nullptr);
    std::free(sub);
    delete task;

    // CreateFirstSubTask: 830 only when ped +0x6F8 or +0x6D8
    // already equals the vehicle, else nullptr (quirk).
    Reset();
    task = MakeTask();
    Put<void*>(g_ped.b, 0x6F8, g_vehicle.b);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_steeringCalls == 1);
    assert(g_ctorVehicle == g_vehicle.b);
    std::free(sub);
    Put<void*>(g_ped.b, 0x6F8, g_other.b);
    Put<void*>(g_ped.b, 0x6D8, g_vehicle.b);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_steeringCalls == 2);
    std::free(sub);
    Put<void*>(g_ped.b, 0x6D8, g_other.b);
    const std::size_t allocs2 = g_allocSizes.size();
    assert(task->CreateFirstSubTask(Ped()) == nullptr);
    assert(g_allocSizes.size() == allocs2);
    delete task;

    // Null vehicle matches null ped fields (830, null), but
    // not set fields.
    Reset();
    task = MakeTask(false);
    sub = task->CreateFirstSubTask(Ped());
    assert(g_steeringCalls == 1);
    assert(g_ctorVehicle == nullptr);
    std::free(sub);
    Put<void*>(g_ped.b, 0x6F8, g_other.b);
    Put<void*>(g_ped.b, 0x6D8, g_other.b);
    assert(task->CreateFirstSubTask(Ped()) == nullptr);
    delete task;

    // CreateNextSubTask flow: 831 -> 812; 830 -> 831 only
    // when subtask byte +0x30 is non-zero, else nullptr;
    // 812 and other types -> nullptr.
    Reset();
    task = MakeTask();
    g_sub.type = 831;
    sub = task->CreateNextSubTask(Ped());
    assert(g_setInCalls == 1);
    assert(g_ctorUtility == nullptr);
    std::free(sub);
    g_sub.type = 830;
    g_sub.pad[0x20] = 2;
    sub = task->CreateNextSubTask(Ped());
    assert(g_getOnSeatCalls == 1);
    std::free(sub);
    g_sub.pad[0x20] = 0;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    g_sub.type = 812;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    g_sub.type = 200;
    assert(task->CreateNextSubTask(Ped()) == nullptr);

    // ControlSubTask returns the current subtask (even
    // null) unchanged.
    assert(task->ControlSubTask(Ped()) == &g_sub);
    task->m_pSubTask = nullptr;
    assert(task->ControlSubTask(Ped()) == nullptr);
    delete task;

    // Serialize: type + vehicle ref; -1 for null vehicle;
    // fence before each save when enabled.
    Reset();
    useDataFence = 1;
    task = MakeTask();
    task->Serialize();
    assert(g_saved.size() == 8);
    assert(SavedInt(0) == 715);
    assert(SavedInt(1) == 42);
    assert(g_vehicleRefCalls == 1);
    assert(g_fenceCalls == 2);
    delete task;

    Reset();
    useDataFence = 0;
    task = MakeTask(false);
    task->Serialize();
    assert(g_saved.size() == 8);
    assert(SavedInt(0) == 715);
    assert(SavedInt(1) == -1);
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
    assert(g_errorExpected == 715);
    assert(g_errorActual == 999);

    std::printf("all tests passed\n");
    return 0;
}
