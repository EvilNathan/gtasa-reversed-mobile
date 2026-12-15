// Host tests for CTaskComplexDragPedFromCar
// (source/game/Task/TaskComplexDragPedFromCar.cpp). Recording
// fakes for every external; stubs for already-reversed symbols
// are weak (attribute in front of the out-of-line definition),
// the rest are strong and live only here. No libc/libm/std::
// or global new/delete/vtable stubs; the base-class typeinfo
// is provided like the other task tests. The weak
// CTaskComplexEnterCar ctor/dtor stubs replicate the reversed
// base field init/cleanup so ctor/dtor behaviour is pinned.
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

#include "game/Task/TaskComplexDragPedFromCar.h"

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

Raw g_ped, g_target, g_vehicle, g_oldVehicle, g_handling, g_sub,
    g_other;
void* g_subVtable[16];
uint8 g_subAbortResult = 1;
int g_subAbortCalls = 0, g_subAbortPriority = -1;
const void* g_subAbortPed = nullptr;
const void* g_subAbortEvent = nullptr;
uint8 FakeSubAbort(const void*, void* ped, int32 priority,
                   const void* event) {
    ++g_subAbortCalls;
    g_subAbortPed = ped;
    g_subAbortPriority = priority;
    g_subAbortEvent = event;
    return g_subAbortResult;
}

std::vector<std::size_t> g_allocSizes;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
void* g_cleanupEntity = nullptr;
bool g_isPassenger = false, g_isDriver = false;
int g_isPassengerCalls = 0, g_isDriverCalls = 0;
int32 g_doorToExit = 11;
int g_doorCalls = 0;
const void* g_doorVehicle = nullptr;
const void* g_doorPed = nullptr;
int g_baseFirstCalls = 0, g_baseControlCalls = 0;
const void* g_basePed = nullptr;
void* g_baseResult = nullptr;
int g_simpleCtorCalls = 0;
int g_getPedCalls = 0, g_getPedRefArg = 0;
int g_pedRefCalls = 0;
void* g_pedRefArg = nullptr;
int g_fenceCalls = 0;
int g_serializeErrors = 0;
std::vector<uint8> g_saved, g_load;
std::size_t g_loadPos = 0;
std::vector<int> g_loadSizes;
std::vector<int> g_loadFenceStates;

void Reset() {
    for (Raw* r : {&g_ped, &g_target, &g_vehicle, &g_oldVehicle,
                   &g_handling, &g_sub, &g_other})
        std::memset(r->b, 0, sizeof(r->b));
    for (int i = 0; i < 16; ++i)
        g_subVtable[i] = nullptr;
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
    g_subAbortResult = 1;
    g_subAbortCalls = 0;
    g_subAbortPriority = -1;
    g_subAbortPed = g_subAbortEvent = nullptr;
    g_allocSizes.clear();
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = g_cleanupEntity = nullptr;
    g_registerRef = nullptr;
    g_isPassenger = g_isDriver = false;
    g_isPassengerCalls = g_isDriverCalls = 0;
    g_doorToExit = 11;
    g_doorCalls = 0;
    g_doorVehicle = g_doorPed = nullptr;
    g_baseFirstCalls = g_baseControlCalls = 0;
    g_basePed = nullptr;
    g_baseResult = g_sub.b;
    g_simpleCtorCalls = 0;
    g_getPedCalls = 0;
    g_getPedRefArg = 0;
    g_pedRefCalls = 0;
    g_pedRefArg = nullptr;
    g_fenceCalls = 0;
    g_serializeErrors = 0;
    g_saved.clear();
    g_load.clear();
    g_loadPos = 0;
    g_loadSizes.clear();
    g_loadFenceStates.clear();
}

using Task = CTaskComplexDragPedFromCar;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CPed* Target() { return reinterpret_cast<CPed*>(g_target.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
Task* MakeTask(bool withTarget = true, int32 time = 5000) {
    Task* task = new Task(withTarget ? Target() : nullptr, time);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    return task;
}
// Target ped in the vehicle, passenger by default.
void TargetInVehicle() {
    Put<void*>(g_target.b, 0x708, g_vehicle.b);
    Put<uint8>(g_target.b, 0x585, 1);
    Put<void*>(g_vehicle.b, 0x4A8, g_handling.b);
    Put<void*>(g_vehicle.b, 0x5A0, g_other.b); // driver: other
    g_isPassenger = true;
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
__attribute__((weak)) void* StubEnterCarFirst(void*, void* ped)
    asm("_ZN20CTaskComplexEnterCar18CreateFirstSubTaskEP4CPed");
__attribute__((weak)) void* StubEnterCarFirst(void*, void* ped) {
    ++g_baseFirstCalls;
    g_basePed = ped;
    return g_baseResult;
}
__attribute__((weak)) void* StubEnterCarControl(void*, void* ped)
    asm("_ZN20CTaskComplexEnterCar14ControlSubTaskEP4CPed");
__attribute__((weak)) void* StubEnterCarControl(void*, void* ped) {
    ++g_baseControlCalls;
    g_basePed = ped;
    return g_baseResult;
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
__attribute__((weak)) void StubRegister(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
}
__attribute__((weak)) void StubCleanup(void* entity, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void* entity, void**) {
    ++g_cleanupCalls;
    g_cleanupEntity = entity;
}
__attribute__((weak)) bool StubIsPassenger(const void*,
                                           const void*)
    asm("_ZNK8CVehicle11IsPassengerEPK4CPed");
__attribute__((weak)) bool StubIsPassenger(const void*,
                                           const void*) {
    ++g_isPassengerCalls;
    return g_isPassenger;
}
__attribute__((weak)) bool StubIsDriver(const void*, const void*)
    asm("_ZNK8CVehicle8IsDriverEPK4CPed");
__attribute__((weak)) bool StubIsDriver(const void*, const void*) {
    ++g_isDriverCalls;
    return g_isDriver;
}
__attribute__((weak)) int32 StubDoorToExit(const CVehicle& vehicle,
                                           const CPed& ped)
    asm("_ZN13CCarEnterExit23ComputeTargetDoorToExit"
        "ERK8CVehicleRK4CPed");
__attribute__((weak)) int32 StubDoorToExit(const CVehicle& vehicle,
                                           const CPed& ped) {
    ++g_doorCalls;
    g_doorVehicle = &vehicle;
    g_doorPed = &ped;
    return g_doorToExit;
}
__attribute__((weak)) void* StubGetPed(int32 ref)
    asm("_ZN6CPools6GetPedEi");
__attribute__((weak)) void* StubGetPed(int32 ref) {
    ++g_getPedCalls;
    g_getPedRefArg = ref;
    return g_target.b;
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

// --- strong stubs (not reversed yet) ----------------------------
extern "C" {
void StubSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubSimpleCtor(void* self) {
    ++g_simpleCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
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
int32 StubPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
int32 StubPedRef(void* ped) {
    ++g_pedRefCalls;
    g_pedRefArg = ped;
    return 42;
}
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() { ++g_fenceCalls; }
void StubSerializeError(int32, int32)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32, int32) { ++g_serializeErrors; }
} // extern "C"

int main() {
    // Ctor: base defaults, quitAfterDraggingPedOut set, top
    // flag nibble untouched (0xAB alloc), target registered.
    Reset();
    useDataFence = 0;
    Task* task = MakeTask(true, 5000);
    assert(task->m_pTargetPed == Target());
    assert(task->GetTargetPed() == Target());
    assert(!task->m_pTargetVehicle);
    assert(task->m_iDraggedPedDownTime == 5000);
    assert(task->m_iMoveState == 6);
    assert(task->m_fCruiseSpeed == -1.0f);
    assert(task->m_iTargetSeat == 0);
    assert(Get<uint8>(task, 0x20) == 0xA4);
    assert(task->m_bQuitAfterDraggingPedOut);
    assert(!task->m_bAsDriver);
    assert(!task->AchievedDragPedFromCar());
    task->m_bQuitAfterDraggingPedOut = false;
    assert(task->AchievedDragPedFromCar());
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_target.b);
    assert(g_registerRef ==
           reinterpret_cast<void**>(&task->m_pTargetPed));
    assert(task->GetTaskType() == 703);
    delete task;
    assert(g_cleanupCalls == 1); // target only, no vehicle
    assert(g_cleanupEntity == g_target.b);

    // Ctor/dtor with null target: no register/cleanup.
    Reset();
    task = MakeTask(false, -7);
    assert(g_registerCalls == 0);
    assert(task->m_iDraggedPedDownTime == -7);
    delete task;
    assert(g_cleanupCalls == 0);

    // Clone: target + down time copied, the rest reset.
    Reset();
    task = MakeTask(true, 7000);
    task->m_iMoveState = 3;
    task->m_iTargetSeat = 7;
    task->m_bAsDriver = true;
    g_registerCalls = 0;
    g_allocSizes.clear();
    CTask* clone = task->Clone();
    assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x78);
    assert(Get<void*>(clone, 0x70) == g_target.b);
    assert(Get<int32>(clone, 0x30) == 7000);
    assert(Get<int32>(clone, 0x34) == 6);
    assert(Get<int32>(clone, 0x2C) == 0);
    assert((Get<uint8>(clone, 0x20) & 0xF) == 4);
    assert(g_registerCalls == 1);
    delete clone;
    delete task;

    // CreateFirstSubTask: CTaskSimpleNone paths.
    Reset();
    task = MakeTask(false);
    CTask* sub = task->CreateFirstSubTask(Ped());
    assert(g_allocSizes.back() == 0x10);
    assert(Get<void*>(sub, 0) ==
           reinterpret_cast<void*>(static_cast<uintptr_t>(0x10)));
    assert(g_simpleCtorCalls == 1);
    assert(g_baseFirstCalls == 0);
    std::free(sub);
    delete task;

    Reset();
    task = MakeTask(); // target without vehicle
    sub = task->CreateFirstSubTask(Ped());
    assert(g_allocSizes.back() == 0x10);
    assert(g_isPassengerCalls == 0);
    std::free(sub);
    delete task;

    Reset();
    task = MakeTask();
    Put<void*>(g_target.b, 0x708, g_vehicle.b); // not in vehicle
    sub = task->CreateFirstSubTask(Ped());
    assert(g_allocSizes.back() == 0x10);
    assert(g_isPassengerCalls == 0);
    std::free(sub);
    delete task;

    Reset();
    task = MakeTask();
    TargetInVehicle();
    g_isPassenger = false;
    g_isDriver = false; // neither occupant
    sub = task->CreateFirstSubTask(Ped());
    assert(g_allocSizes.back() == 0x10);
    assert(g_isPassengerCalls == 1 && g_isDriverCalls == 1);
    assert(!task->m_pTargetVehicle);
    std::free(sub);
    delete task;

    // CreateFirstSubTask success, passenger: vehicle adopted,
    // old vehicle cleaned up, asDriver clear, flag bits
    // rewritten (carryOn + top nibble preserved), handling
    // bit forces seat 0, then base delegation.
    Reset();
    task = MakeTask();
    TargetInVehicle();
    task->m_pTargetVehicle =
        reinterpret_cast<CVehicle*>(g_oldVehicle.b);
    Put<uint8>(task, 0x20, 0xFF);
    Put<uint8>(g_handling.b, 0xCD, 2);
    task->m_iTargetSeat = 9;
    g_registerCalls = 0;
    sub = task->CreateFirstSubTask(Ped());
    assert(sub == reinterpret_cast<CTask*>(g_sub.b));
    assert(g_baseFirstCalls == 1 && g_basePed == g_ped.b);
    assert(g_isDriverCalls == 0); // passenger short-circuits
    assert(g_cleanupCalls == 1);
    assert(g_cleanupEntity == g_oldVehicle.b);
    assert(task->m_pTargetVehicle == Vehicle());
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_vehicle.b);
    assert(g_registerRef ==
           reinterpret_cast<void**>(&task->m_pTargetVehicle));
    assert(Get<uint8>(task, 0x20) == 0xFC);
    assert(task->m_iTargetSeat == 0);
    assert(g_doorCalls == 0);
    delete task;
    assert(g_cleanupCalls == 3); // + target + vehicle in dtor

    // Driver target: asDriver set; vehicle types 9 / 2 take
    // seat 0 without ComputeTargetDoorToExit.
    for (int variant = 0; variant < 2; ++variant) {
        Reset();
        task = MakeTask();
        TargetInVehicle();
        g_isPassenger = false;
        g_isDriver = true;
        Put<void*>(g_vehicle.b, 0x5A0, g_target.b);
        Put<int32>(g_vehicle.b, variant == 0 ? 0x734 : 0x738,
                   variant == 0 ? 9 : 2);
        task->m_iTargetSeat = 9;
        sub = task->CreateFirstSubTask(Ped());
        assert(task->m_bAsDriver);
        assert(task->m_iTargetSeat == 0);
        assert(g_doorCalls == 0);
        delete task;
    }

    // Otherwise the seat comes from ComputeTargetDoorToExit.
    Reset();
    task = MakeTask();
    TargetInVehicle();
    sub = task->CreateFirstSubTask(Ped());
    assert(g_doorCalls == 1);
    assert(g_doorVehicle == g_vehicle.b);
    assert(g_doorPed == g_target.b);
    assert(task->m_iTargetSeat == 11);
    delete task;

    // ControlSubTask: delegate while getting-in flags set,
    // no target, or target still in vehicle.
    Reset();
    task = MakeTask();
    TargetInVehicle();
    Put<uint8>(g_target.b, 0x585, 0); // out of vehicle
    task->m_nNumGettingInSet = 1;
    sub = task->ControlSubTask(Ped());
    assert(sub == reinterpret_cast<CTask*>(g_sub.b));
    assert(g_baseControlCalls == 1);
    assert(g_subAbortCalls == 0);
    delete task;

    Reset();
    task = MakeTask(false);
    sub = task->ControlSubTask(Ped());
    assert(g_baseControlCalls == 1);
    assert(g_subAbortCalls == 0);
    delete task;

    Reset();
    task = MakeTask();
    TargetInVehicle(); // still in vehicle
    sub = task->ControlSubTask(Ped());
    assert(g_baseControlCalls == 1);
    assert(g_subAbortCalls == 0);
    delete task;

    // Target out: abort subtask (priority 1, no event) and
    // finish with CTaskSimpleNone; abort refused delegates.
    Reset();
    task = MakeTask();
    TargetInVehicle();
    Put<uint8>(g_target.b, 0x585, 0);
    sub = task->ControlSubTask(Ped());
    assert(g_subAbortCalls == 1);
    assert(g_subAbortPed == g_ped.b);
    assert(g_subAbortPriority == 1);
    assert(g_subAbortEvent == nullptr);
    assert(g_allocSizes.back() == 0x10);
    assert(g_baseControlCalls == 0);
    std::free(sub);
    delete task;

    Reset();
    task = MakeTask();
    TargetInVehicle();
    Put<uint8>(g_target.b, 0x585, 0);
    g_subAbortResult = 0;
    sub = task->ControlSubTask(Ped());
    assert(g_subAbortCalls == 1);
    assert(g_baseControlCalls == 1);
    delete task;

    // Serialize: type, ped ref, down time; null target is -1
    // without calling GettPoolPedRef. (The serialize-error
    // path cannot trigger: GetTaskType always returns 703.)
    Reset();
    task = MakeTask(true, 5000);
    task->Serialize();
    assert(g_saved.size() == 12);
    assert(SavedInt(0) == 703);
    assert(SavedInt(1) == 42);
    assert(SavedInt(2) == 5000);
    assert(g_pedRefCalls == 1 && g_pedRefArg == g_target.b);
    assert(g_fenceCalls == 0);
    delete task;

    Reset();
    task = MakeTask(false, -3);
    task->Serialize();
    assert(SavedInt(0) == 703);
    assert(SavedInt(1) == -1);
    assert(SavedInt(2) == -3);
    assert(g_pedRefCalls == 0);
    delete task;

    Reset();
    useDataFence = 1;
    task = MakeTask(true, 5000);
    task->Serialize();
    assert(g_fenceCalls == 3);
    useDataFence = 0;
    delete task;

    // CreateTask: ped ref then down time; -1 means no ped.
    Reset();
    QueueInt(7);
    QueueInt(1234);
    CTask* created = Task::CreateTask();
    assert(g_getPedCalls == 1 && g_getPedRefArg == 7);
    assert(Get<void*>(created, 0x70) == g_target.b);
    assert(Get<int32>(created, 0x30) == 1234);
    assert(g_allocSizes.back() == 0x78);
    delete created;

    Reset();
    QueueInt(-1);
    QueueInt(-5);
    created = Task::CreateTask();
    assert(g_getPedCalls == 0);
    assert(Get<void*>(created, 0x70) == nullptr);
    assert(Get<int32>(created, 0x30) == -5);
    delete created;

    // CreateTask with data fence: 2-byte fence before each
    // value, fence flag cleared during the fence load.
    Reset();
    useDataFence = 1;
    QueueFence();
    QueueInt(7);
    QueueFence();
    QueueInt(99);
    created = Task::CreateTask();
    assert((g_loadSizes == std::vector<int>{2, 4, 2, 4}));
    assert((g_loadFenceStates == std::vector<int>{0, 1, 0, 1}));
    assert(useDataFence == 1);
    assert(Get<int32>(created, 0x30) == 99);
    useDataFence = 0;
    delete created;

    std::printf("test_task_complex_drag_ped_from_car: OK\n");
    return 0;
}
