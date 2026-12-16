// Host tests for CTaskComplexOpenPassengerDoor
// (source/game/Task/TaskComplexOpenPassengerDoor.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the out-of-line definition), the not-yet-reversed
// CTaskComplex base virtuals are strong and inert, living
// only here. No libc/libm/std:: or global new/delete/vtable
// stubs; the base-class typeinfo is provided like the other
// task tests. The weak CTaskComplexEnterCar ctor/dtor stubs
// replicate the reversed base field init/cleanup so
// ctor/dtor behaviour is pinned. Reversed != verified: these
// tests pin the behaviour read from the disassembly, not
// device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexOpenPassengerDoor.h"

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

Raw g_vehicle;
std::vector<std::size_t> g_allocSizes;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void* g_cleanupEntity = nullptr;
int g_getVehicleCalls = 0, g_getVehicleRefArg = 0;
int g_vehicleRefCalls = 0;
void* g_vehicleRefArg = nullptr;
int g_fenceCalls = 0;
int g_serializeErrors = 0;
std::vector<uint8> g_saved, g_load;
std::size_t g_loadPos = 0;
std::vector<int> g_loadSizes;
std::vector<int> g_loadFenceStates;

void Reset() {
    std::memset(g_vehicle.b, 0, sizeof(g_vehicle.b));
    g_allocSizes.clear();
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = g_cleanupEntity = nullptr;
    g_getVehicleCalls = g_getVehicleRefArg = 0;
    g_vehicleRefCalls = 0;
    g_vehicleRefArg = nullptr;
    g_fenceCalls = 0;
    g_serializeErrors = 0;
    g_saved.clear();
    g_load.clear();
    g_loadPos = 0;
    g_loadSizes.clear();
    g_loadFenceStates.clear();
}

using Task = CTaskComplexOpenPassengerDoor;
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
void QueueInt(int32 value) {
    const std::size_t at = g_load.size();
    g_load.resize(at + 4);
    std::memcpy(g_load.data() + at, &value, 4);
}
void QueueFence() {
    const std::size_t at = g_load.size();
    g_load.resize(at + 2);
    const uint16 fence = 0x1234;
    std::memcpy(g_load.data() + at, &fence, 2);
}
int32 SavedInt(std::size_t index) {
    int32 value;
    std::memcpy(&value, g_saved.data() + index * 4, 4);
    return value;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char enterCarTypeInfo[32] asm("_ZTI20CTaskComplexEnterCar");
uint8 useDataFence asm("UseDataFence") = 0;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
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
__attribute__((weak)) void StubTaskDelete(void* p) {
    std::free(p);
}
__attribute__((weak)) void StubEnterCarCtor(void* self,
                                            void* vehicle,
                                            bool asDriver,
                                            bool quitOpen,
                                            bool quitDrag,
                                            bool carryOn)
    asm("_ZN20CTaskComplexEnterCarC2EP8CVehiclebbbb");
__attribute__((weak)) void StubEnterCarCtor(void* self,
                                            void* vehicle,
                                            bool asDriver,
                                            bool quitOpen,
                                            bool quitDrag,
                                            bool carryOn) {
    // Replicates the reversed base ctor field init.
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
    Put<void*>(self, 0x18, vehicle);
    const uint8 flags = static_cast<uint8>(
        (Get<uint8>(self, 0x20) & 0xF0) | (asDriver ? 1 : 0) |
        (quitOpen ? 2 : 0) | (quitDrag ? 4 : 0) |
        (carryOn ? 8 : 0));
    Put<uint8>(self, 0x20, flags);
    Put<int32>(self, 0x24, 0);
    Put<int32>(self, 0x28, 0);
    Put<int32>(self, 0x2C, 0);
    Put<int32>(self, 0x30, 0);
    Put<int32>(self, 0x34, 6);
    Put<uint16>(self, 0x38, 0);
    Put<void*>(self, 0x48, nullptr);
    Put<uint8>(self, 0x50, 0);
    Put<void*>(self, 0x58, nullptr);
    Put<uint8>(self, 0x60, 0);
    Put<float>(self, 0x64, -1.0f);
    if (vehicle) {
        ++g_registerCalls;
        g_registerEntity = vehicle;
    }
}
__attribute__((weak)) void StubEnterCarDtor(void* self)
    asm("_ZN20CTaskComplexEnterCarD2Ev");
__attribute__((weak)) void StubEnterCarDtor(void* self) {
    if (void* vehicle = Get<void*>(self, 0x18)) {
        ++g_cleanupCalls;
        g_cleanupEntity = vehicle;
    }
}
__attribute__((weak)) bool StubEnterCarAbort(void*, void*, int32,
                                             const void*)
    asm("_ZN20CTaskComplexEnterCar13MakeAbortableEP4CPediPK6CEvent");
__attribute__((weak)) bool StubEnterCarAbort(void*, void*, int32,
                                             const void*) {
    return false;
}
__attribute__((weak)) void* StubEnterCarNext(void*, void*)
    asm("_ZN20CTaskComplexEnterCar17CreateNextSubTaskEP4CPed");
__attribute__((weak)) void* StubEnterCarNext(void*, void*) {
    return nullptr;
}
__attribute__((weak)) void* StubEnterCarFirst(void*, void*)
    asm("_ZN20CTaskComplexEnterCar18CreateFirstSubTaskEP4CPed");
__attribute__((weak)) void* StubEnterCarFirst(void*, void*) {
    return nullptr;
}
__attribute__((weak)) void* StubEnterCarControl(void*, void*)
    asm("_ZN20CTaskComplexEnterCar14ControlSubTaskEP4CPed");
__attribute__((weak)) void* StubEnterCarControl(void*, void*) {
    return nullptr;
}
__attribute__((weak)) void* StubEnterCarAlign(void*, void*)
    asm("_ZN20CTaskComplexEnterCar37CreateNextSubTask_"
        "AfterSimpleCarAlignEP4CPed");
__attribute__((weak)) void* StubEnterCarAlign(void*, void*) {
    return nullptr;
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void* StubGetVehicle(int32 ref)
    asm("_ZN6CPools10GetVehicleEi");
__attribute__((weak)) void* StubGetVehicle(int32 ref) {
    ++g_getVehicleCalls;
    g_getVehicleRefArg = ref;
    return g_vehicle.b;
}
__attribute__((weak)) int32 StubVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
__attribute__((weak)) int32 StubVehicleRef(void* vehicle) {
    ++g_vehicleRefCalls;
    g_vehicleRefArg = vehicle;
    return 42;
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
    g_loadFenceStates.push_back(useDataFence);
    std::memcpy(data, g_load.data() + g_loadPos,
                static_cast<std::size_t>(size));
    g_loadPos += static_cast<std::size_t>(size);
}
} // extern "C"

// --- strong stubs (base not reversed yet) -----------------------
extern "C" {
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
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() { ++g_fenceCalls; }
void StubSerializeError(int32, int32)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32, int32) { ++g_serializeErrors; }
} // extern "C"

int main() {
    // Ctor: base defaults, quitAfterOpeningDoor set, top flag
    // nibble untouched (0xAB alloc), seat stored, vehicle
    // registered.
    Reset();
    useDataFence = 0;
    Task* task = new Task(Vehicle(), 3);
    assert(task->m_pTargetVehicle == Vehicle());
    assert(task->m_iTargetSeat == 3);
    assert(task->m_iMoveState == 6);
    assert(task->m_fCruiseSpeed == -1.0f);
    assert(Get<uint8>(task, 0x20) == 0xA2);
    assert(task->m_bQuitAfterOpeningDoor);
    assert(!task->m_bAsDriver);
    assert(!task->m_bQuitAfterDraggingPedOut);
    assert(!task->m_bCarryOnAfterFallingOff);
    assert(!task->AchievedOpenPassengerDoor());
    task->m_bQuitAfterOpeningDoor = false;
    assert(task->AchievedOpenPassengerDoor());
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_vehicle.b);
    assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x70);
    assert(task->GetTaskType() == 728);
    delete task;
    assert(g_cleanupCalls == 1);
    assert(g_cleanupEntity == g_vehicle.b);

    // Ctor/dtor with null vehicle: no register/cleanup, seat
    // stored raw.
    Reset();
    task = new Task(nullptr, -7);
    assert(g_registerCalls == 0);
    assert(task->m_iTargetSeat == -7);
    delete task;
    assert(g_cleanupCalls == 0);

    // Clone: vehicle + seat copied through the ctor and the
    // move state copied over the default (quirk); the rest
    // resets.
    Reset();
    task = new Task(Vehicle(), 5);
    task->m_iMoveState = 3;
    task->m_bAsDriver = true;
    task->m_iTargetDoor = 9;
    g_registerCalls = 0;
    g_allocSizes.clear();
    CTask* clone = task->Clone();
    assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x70);
    assert(Get<void*>(clone, 0x18) == g_vehicle.b);
    assert(Get<int32>(clone, 0x2C) == 5);
    assert(Get<int32>(clone, 0x34) == 3);
    assert(Get<int32>(clone, 0x24) == 0);
    assert((Get<uint8>(clone, 0x20) & 0xF) == 2);
    assert(g_registerCalls == 1);
    delete clone;
    delete task;

    // Serialize: type, vehicle ref, seat; null vehicle is -1
    // without calling GettPoolVehicleRef. (The
    // serialize-error path cannot trigger: GetTaskType
    // always returns 728.)
    Reset();
    task = new Task(Vehicle(), 5);
    task->Serialize();
    assert(g_saved.size() == 12);
    assert(SavedInt(0) == 728);
    assert(SavedInt(1) == 42);
    assert(SavedInt(2) == 5);
    assert(g_vehicleRefCalls == 1);
    assert(g_vehicleRefArg == g_vehicle.b);
    assert(g_fenceCalls == 0);
    assert(g_serializeErrors == 0);
    delete task;

    Reset();
    task = new Task(nullptr, -3);
    task->Serialize();
    assert(SavedInt(0) == 728);
    assert(SavedInt(1) == -1);
    assert(SavedInt(2) == -3);
    assert(g_vehicleRefCalls == 0);
    delete task;

    Reset();
    useDataFence = 1;
    task = new Task(Vehicle(), 5);
    task->Serialize();
    assert(g_fenceCalls == 3);
    useDataFence = 0;
    delete task;

    // CreateTask: vehicle ref then seat; -1 means no vehicle.
    Reset();
    QueueInt(7);
    QueueInt(2);
    CTask* created = Task::CreateTask();
    assert(g_getVehicleCalls == 1 && g_getVehicleRefArg == 7);
    assert(Get<void*>(created, 0x18) == g_vehicle.b);
    assert(Get<int32>(created, 0x2C) == 2);
    assert(g_allocSizes.back() == 0x70);
    delete created;

    Reset();
    QueueInt(-1);
    QueueInt(-5);
    created = Task::CreateTask();
    assert(g_getVehicleCalls == 0);
    assert(Get<void*>(created, 0x18) == nullptr);
    assert(Get<int32>(created, 0x2C) == -5);
    delete created;

    // CreateTask with data fence: 2-byte fence before each
    // value, fence flag cleared during the fence load.
    Reset();
    useDataFence = 1;
    QueueFence();
    QueueInt(7);
    QueueFence();
    QueueInt(4);
    created = Task::CreateTask();
    assert((g_loadSizes == std::vector<int>{2, 4, 2, 4}));
    assert((g_loadFenceStates == std::vector<int>{0, 1, 0, 1}));
    assert(useDataFence == 1);
    assert(Get<int32>(created, 0x2C) == 4);
    useDataFence = 0;
    delete created;

    std::printf("test_task_complex_open_passenger_door: OK\n");
    return 0;
}
