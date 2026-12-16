// Host tests for CTaskComplexOpenDriverDoor
// (source/game/Task/TaskComplexOpenDriverDoor.cpp).
// Recording fakes for every external; stubs for already-
// reversed symbols are weak (attribute in front of the
// out-of-line definition), the rest are strong and live
// only here. No libc/libm/std:: stubs (malloc/free are
// the real ones) and no vtable/typeinfo stubs (compile
// with -fno-rtti). Reversed != verified: these tests pin
// the behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexOpenDriverDoor.h"

namespace {
struct Raw {
    alignas(8) char b[0x100];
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

Raw g_vehicle;
std::vector<std::size_t> g_allocSizes;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void* g_cleanupEntity = nullptr;
int g_vehicleRefCalls = 0;
void* g_vehicleRefArg = nullptr;
int g_fenceCalls = 0;
int g_serializeErrors = 0, g_errorExpected = 0;
int g_errorActual = 0;
std::vector<uint8> g_saved;

void Reset() {
    std::memset(g_vehicle.b, 0, sizeof(g_vehicle.b));
    g_allocSizes.clear();
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = g_cleanupEntity = nullptr;
    g_vehicleRefCalls = 0;
    g_vehicleRefArg = nullptr;
    g_fenceCalls = 0;
    g_serializeErrors = g_errorExpected = g_errorActual = 0;
    g_saved.clear();
}

using Task = CTaskComplexOpenDriverDoor;
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
int32 SavedInt(std::size_t index) {
    int32 value;
    std::memcpy(&value, g_saved.data() + index * 4, 4);
    return value;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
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
__attribute__((weak)) bool StubEnterCarAbort(void*, void*,
                                             int32, const void*)
    asm("_ZN20CTaskComplexEnterCar13MakeAbortableEP4CPedi"
        "PK6CEvent");
__attribute__((weak)) bool StubEnterCarAbort(void*, void*,
                                             int32,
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
__attribute__((weak)) void StubSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSaveData(void* data, int32 size) {
    const uint8* bytes = static_cast<const uint8*>(data);
    g_saved.insert(g_saved.end(), bytes, bytes + size);
}
} // extern "C"

// --- strong stubs (not reversed yet) ----------------------------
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
int32 StubVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 StubVehicleRef(void* vehicle) {
    ++g_vehicleRefCalls;
    g_vehicleRefArg = vehicle;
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
// Mismatched GetTaskType for the Serialize error path.
struct BadTask : Task {
    using Task::Task;
    mutable int typeCalls = 0;
    int32 GetTaskType() const override {
        ++typeCalls;
        return 999;
    }
};
} // namespace

int main() {
    // Ctor: asDriver + quitAfterOpeningDoor, seat 10,
    // top flag nibble and pads untouched (0xAB alloc),
    // vehicle registered.
    Reset();
    useDataFence = 0;
    Task* task = new Task(Vehicle());
    assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x70);
    assert(task->m_pTargetVehicle == Vehicle());
    assert(task->GetTargetVehicle() == Vehicle());
    assert(task->m_iTargetSeat == 10);
    assert(task->m_bAsDriver);
    assert(task->m_bQuitAfterOpeningDoor);
    assert(!task->m_bQuitAfterDraggingPedOut);
    assert(!task->m_bCarryOnAfterFallingOff);
    assert(Get<uint8>(task, 0x20) == 0xA3);
    assert(task->m_iTargetDoor == 0);
    assert(task->m_iMoveState == 6);
    assert(task->m_fCruiseSpeed == -1.0f);
    assert(!task->m_pTaskUtilityLineUpPedWithCar);
    assert(!task->m_pDraggedPed);
    for (int i : {0x21, 0x3A, 0x47, 0x51, 0x61, 0x68, 0x6F})
        assert(Get<uint8>(task, i) == 0xAB);
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_vehicle.b);
    assert(task->GetTaskType() == 722);
    delete task;
    assert(g_cleanupCalls == 1);
    assert(g_cleanupEntity == g_vehicle.b);

    // Ctor/dtor with null vehicle.
    Reset();
    task = new Task(nullptr);
    assert(!task->m_pTargetVehicle);
    assert(task->m_iTargetSeat == 10);
    assert(Get<uint8>(task, 0x20) == 0xA3);
    assert(g_registerCalls == 0);
    delete task;
    assert(g_cleanupCalls == 0);

    // Clone: vehicle/move state copied, the rest reset
    // to ctor defaults (seat back to 10, flags 0x3).
    Reset();
    task = new Task(Vehicle());
    task->m_iMoveState = 4;
    task->m_iTargetSeat = 3;
    task->m_iTargetDoor = 9;
    task->m_iDraggedPedDownTime = 1234;
    task->m_fCruiseSpeed = 2.5f;
    g_registerCalls = 0;
    g_allocSizes.clear();
    CTask* clone = task->Clone();
    assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x70);
    assert(Get<void*>(clone, 0x18) == g_vehicle.b);
    assert(Get<int32>(clone, 0x2C) == 10);
    assert((Get<uint8>(clone, 0x20) & 0xF) == 3);
    assert(Get<int32>(clone, 0x34) == 4);
    assert(Get<int32>(clone, 0x24) == 0);
    assert(Get<int32>(clone, 0x30) == 0);
    assert(Get<float>(clone, 0x64) == -1.0f);
    assert(g_registerCalls == 1);
    delete clone;
    assert(g_cleanupCalls == 1);
    delete task;

    // Serialize with vehicle, fence on: type + ref only,
    // a fence before each of the two saves.
    Reset();
    useDataFence = 1;
    task = new Task(Vehicle());
    task->Serialize();
    assert(g_saved.size() == 8);
    assert(SavedInt(0) == 722);
    assert(SavedInt(1) == 42);
    assert(g_vehicleRefCalls == 1);
    assert(g_vehicleRefArg == g_vehicle.b);
    assert(g_fenceCalls == 2);
    assert(g_serializeErrors == 0);
    delete task;

    // Serialize without vehicle: ref -1,
    // GettPoolVehicleRef not called.
    Reset();
    useDataFence = 0;
    task = new Task(nullptr);
    task->Serialize();
    assert(g_saved.size() == 8);
    assert(SavedInt(0) == 722);
    assert(SavedInt(1) == -1);
    assert(g_vehicleRefCalls == 0);
    assert(g_fenceCalls == 0);
    delete task;

    // Serialize error path: only the (wrong) type is
    // saved, GetTaskType called three times.
    Reset();
    BadTask* bad = new BadTask(Vehicle());
    bad->Serialize();
    assert(g_saved.size() == 4);
    assert(SavedInt(0) == 999);
    assert(g_serializeErrors == 1);
    assert(g_errorExpected == 722 && g_errorActual == 999);
    assert(bad->typeCalls == 3);
    delete bad;

    std::printf("test_task_complex_open_driver_door OK\n");
    return 0;
}
