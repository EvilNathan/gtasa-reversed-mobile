// Host tests for CTaskComplexLeaveAnyCar
// (source/game/Task/TaskComplexLeaveAnyCar.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the out-of-line
// definition), the not-yet-reversed base symbols are strong
// (tests/collision_stubs.cpp carries weak inert versions of
// them). No libc/libm/std:: stubs and no vtable/typeinfo
// stubs for the class under test; the base-class typeinfo
// data is provided like the other task tests. Reversed !=
// verified: these tests pin the behaviour read from the
// disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexLeaveAnyCar.h"

namespace {
struct Raw {
    alignas(8) char b[0x800];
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

Raw g_ped, g_vehicle, g_vehicle2, g_event;
std::vector<std::size_t> g_allocSizes;
int g_complexCtorCalls = 0, g_complexDtorCalls = 0;
int g_simpleCtorCalls = 0, g_deleteCalls = 0;
int g_registerCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
int g_stopTimerCalls = 0, g_abortCalls = 0;
bool g_abortResult = true;
std::vector<uint8> g_save;
std::vector<uint8> g_load;
std::size_t g_loadPos = 0;
std::vector<int32> g_loadSizes;
std::vector<uint8> g_loadFenceSeen;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_errorExpected = -1, g_errorActual = -1;
// When set, the allocation fake swaps the ped's vehicle and
// the task's delay, proving CreateFirstSubTask reloads both
// after allocating (quirk).
void* g_swapVehicleOnAlloc = nullptr;
void* g_swapTask = nullptr;
int32 g_swapDelayOnAlloc = 0;

void Reset() {
    for (Raw* r : {&g_ped, &g_vehicle, &g_vehicle2, &g_event})
        std::memset(r->b, 0, sizeof(r->b));
    g_allocSizes.clear();
    g_complexCtorCalls = g_complexDtorCalls = 0;
    g_simpleCtorCalls = g_deleteCalls = 0;
    g_registerCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_stopTimerCalls = g_abortCalls = 0;
    g_abortResult = true;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    g_loadSizes.clear();
    g_loadFenceSeen.clear();
    g_fenceCalls = g_serializeErrors = 0;
    g_errorExpected = g_errorActual = -1;
    g_swapVehicleOnAlloc = nullptr;
    g_swapTask = nullptr;
    g_swapDelayOnAlloc = 0;
}

using Task = CTaskComplexLeaveAnyCar;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }

void SetPedVehicle(void* vehicle, uint8 inVehicleByte) {
    Put<void*>(g_ped.b, 0x708, vehicle);
    Put<uint8>(g_ped.b, 0x585, inVehicleByte);
}

// The inline-constructed CTaskComplexLeaveCar (0x50): every
// written field, and the bytes the original leaves
// untouched (0xAB from the allocation fake).
void CheckLeaveCarSubTask(CTask* sub, void* vehicle, int32 delay,
                          uint16 bools) {
    assert(sub != nullptr);
    assert(g_allocSizes.back() == 0x50);
    assert(Get<void*>(sub, 0x18) == vehicle);
    assert(Get<int32>(sub, 0x20) == 0); // door
    assert(Get<int32>(sub, 0x24) == delay);
    assert(Get<uint16>(sub, 0x28) == bools);
    assert(Get<uint8>(sub, 0x2A) == 0);
    assert(Get<uint8>(sub, 0x2B) == 0xAB);
    assert(Get<void*>(sub, 0x30) == nullptr);
    assert(Get<uint16>(sub, 0x38) == 0);
    assert(Get<uint8>(sub, 0x3A) == 0xAB);
    assert(Get<uint8>(sub, 0x3B) == 0xAB);
    assert(Get<int32>(sub, 0x3C) == 15);
    assert(Get<float>(sub, 0x40) == 4.0f);
    assert(Get<float>(sub, 0x44) == 1.0f);
    assert(Get<uint8>(sub, 0x48) == 0);
    for (int off = 0x49; off <= 0x4F; ++off)
        assert(Get<uint8>(sub, off) == 0xAB);
    assert(g_registerCalls == 1);
    assert(g_registerEntity == vehicle);
    assert(g_registerRef ==
           reinterpret_cast<void**>(
               static_cast<char*>(static_cast<void*>(sub)) +
               0x18));
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void* entity,
                                        void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity,
                                        void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
}
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    if (g_swapVehicleOnAlloc) {
        Put<void*>(g_ped.b, 0x708, g_swapVehicleOnAlloc);
        Put<int32>(g_swapTask, 0x18, g_swapDelayOnAlloc);
        g_swapVehicleOnAlloc = nullptr;
    }
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // expose uninitialised fields
    return p;
}
__attribute__((weak)) void StubTaskDelete(void* p)
    asm("_ZN5CTaskdlEPv");
__attribute__((weak)) void StubTaskDelete(void* p) {
    ++g_deleteCalls;
    std::free(p);
}
__attribute__((weak)) void StubStopTimer(void*,
                                         const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*,
                                         const void*) {
    ++g_stopTimerCalls;
}
__attribute__((weak)) void StubSave(void*, int32)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
__attribute__((weak)) void StubLoad(void*, int32)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoad(void* data, int32 size) {
    g_loadSizes.push_back(size);
    g_loadFenceSeen.push_back(useDataFence);
    assert(g_loadPos + static_cast<std::size_t>(size) <=
           g_load.size());
    std::memcpy(data, g_load.data() + g_loadPos, size);
    g_loadPos += static_cast<std::size_t>(size);
}
} // extern "C"

// --- strong stubs (not reversed yet) ----------------------------
extern "C" {
void StubComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* self) {
    ++g_complexCtorCalls;
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) { ++g_complexDtorCalls; }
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
    ++g_abortCalls;
    return g_abortResult;
}
void StubSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubSimpleCtor(void* self) {
    ++g_simpleCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
void StubAddFence() asm("_Z12AddDataFencev");
void StubAddFence() {
    ++g_fenceCalls;
    g_save.push_back(0x34);
    g_save.push_back(0x12);
}
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrors;
    g_errorExpected = expected;
    g_errorActual = actual;
}
} // extern "C"

namespace {
// Serialize dispatches GetTaskType virtually (vtable slot
// 5): a subclass returning another type is saved as-is and
// then reported to ClassSerializeError (quirk).
struct CountingTask : Task {
    CountingTask() : Task(7, true, false) {}
    mutable int typeCalls = 0;
    int32 type = 714;
    int32 GetTaskType() const override {
        ++typeCalls;
        return type;
    }
};

void PushLoad(const void* data, std::size_t size) {
    const uint8* p = static_cast<const uint8*>(data);
    g_load.insert(g_load.end(), p, p + size);
}
template <typename T>
void PushLoadValue(T value) {
    PushLoad(&value, sizeof(T));
}
} // namespace

int main() {
    // Ctor / type / inherited slots / dtor.
    Reset();
    Task* task = new Task(250, true, false);
    assert(g_allocSizes.back() == 0x20);
    assert(g_complexCtorCalls == 1);
    assert(task->m_pParent == nullptr);
    assert(task->m_pSubTask == nullptr);
    assert(task->m_iDelayTime == 250);
    assert(task->m_bSensibleLeaveCar);
    assert(!task->m_bForcePedOut);
    assert(task->GetTaskType() == 714);
    assert(task->GetSubTask() == nullptr);
    assert(!task->IsSimpleTask());
    CTask* sentinel = reinterpret_cast<CTask*>(g_event.b);
    task->SetSubTask(sentinel);
    assert(task->m_pSubTask == sentinel);
    assert(task->GetSubTask() == sentinel);
    // No MakeAbortable override: the CTaskComplex slot runs.
    assert(task->MakeAbortable(
        Ped(), 1, reinterpret_cast<const CEvent*>(g_event.b)));
    assert(g_abortCalls == 1);
    task->StopTimer(
        reinterpret_cast<const CEvent*>(g_event.b));
    assert(g_stopTimerCalls == 1);
    delete task;
    assert(g_complexDtorCalls == 1);
    assert(g_deleteCalls == 1);

    // Deleting through the base pointer runs D0.
    Reset();
    CTask* base = new Task(0, false, true);
    delete base;
    assert(g_complexDtorCalls == 1);
    assert(g_deleteCalls == 1);

    // Clone: fresh 0x20 task, fields copied, parent/subtask
    // reset; the bool bytes travel as a halfword, so values
    // > 1 survive (quirk).
    Reset();
    task = new Task(-5, true, true);
    task->m_pParent = sentinel;
    task->m_pSubTask = sentinel;
    Put<uint8>(task, 0x1C, 0xAB);
    Put<uint8>(task, 0x1D, 0xCD);
    g_allocSizes.clear();
    CTask* clone = task->Clone();
    assert(clone != static_cast<CTask*>(task));
    assert(g_allocSizes.back() == 0x20);
    assert(clone->GetTaskType() == 714);
    assert(clone->m_pParent == nullptr);
    assert(Get<void*>(clone, 0x10) == nullptr);
    assert(Get<int32>(clone, 0x18) == -5);
    assert(Get<uint16>(clone, 0x1C) == 0xCDAB);
    delete clone;
    delete task;

    // CreateNextSubTask always nullptr; ControlSubTask
    // returns the current subtask unchanged. Both ignore
    // the ped (nullptr is fine).
    Reset();
    task = new Task(0, false, false);
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(task->CreateNextSubTask(nullptr) == nullptr);
    assert(task->ControlSubTask(Ped()) == nullptr);
    assert(task->ControlSubTask(nullptr) == nullptr);
    task->m_pSubTask = sentinel;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(task->ControlSubTask(nullptr) == sentinel);
    delete task;

    // In a vehicle: inline LeaveCar subtask with door 0,
    // this delay and the raw bool halfword.
    Reset();
    task = new Task(300, true, false);
    Put<uint8>(task, 0x1C, 0xAB);
    Put<uint8>(task, 0x1D, 0xCD);
    SetPedVehicle(g_vehicle.b, 0x01);
    CTask* sub = task->CreateFirstSubTask(Ped());
    CheckLeaveCarSubTask(sub, g_vehicle.b, 300, 0xCDAB);
    std::free(sub);
    delete task;

    // Other bits of the in-vehicle byte do not matter, only
    // bit 0.
    Reset();
    task = new Task(1, false, true);
    SetPedVehicle(g_vehicle.b, 0xFF);
    sub = task->CreateFirstSubTask(Ped());
    CheckLeaveCarSubTask(sub, g_vehicle.b, 1, 0x0100);
    std::free(sub);
    delete task;

    // Vehicle and delay are reloaded after the allocation
    // (quirk): swapping both inside the allocation fake is
    // honoured.
    Reset();
    task = new Task(10, true, true);
    SetPedVehicle(g_vehicle.b, 0x01);
    g_swapVehicleOnAlloc = g_vehicle2.b;
    g_swapTask = task;
    g_swapDelayOnAlloc = 99;
    sub = task->CreateFirstSubTask(Ped());
    CheckLeaveCarSubTask(sub, g_vehicle2.b, 99, 0x0101);
    std::free(sub);
    delete task;

    // No vehicle (even with the in-vehicle bit set), or a
    // vehicle without bit 0: CTaskSimpleNone (0x10).
    for (int i = 0; i < 3; ++i) {
        Reset();
        task = new Task(0, false, false);
        if (i == 0)
            SetPedVehicle(nullptr, 0x01);
        else if (i == 1)
            SetPedVehicle(g_vehicle.b, 0x00);
        else
            SetPedVehicle(g_vehicle.b, 0xFE);
        sub = task->CreateFirstSubTask(Ped());
        assert(sub != nullptr);
        assert(g_allocSizes.back() == 0x10);
        assert(g_simpleCtorCalls == 1);
        assert(sub->m_pParent == nullptr);
        assert(g_registerCalls == 0);
        std::free(sub);
        delete task;
    }

    // Serialize: type, delay, sensible, force; fence before
    // each value when UseDataFence is any nonzero byte; the
    // bool bytes are saved raw (quirk).
    Reset();
    task = new Task(1234, true, false);
    Put<uint8>(task, 0x1C, 0xAB);
    Put<uint8>(task, 0x1D, 0xCD);
    useDataFence = 0;
    task->Serialize();
    assert(g_fenceCalls == 0);
    assert(g_serializeErrors == 0);
    assert(g_save.size() == 10);
    assert(Get<int32>(g_save.data(), 0) == 714);
    assert(Get<int32>(g_save.data(), 4) == 1234);
    assert(g_save[8] == 0xAB);
    assert(g_save[9] == 0xCD);
    g_save.clear();
    useDataFence = 0x80;
    task->Serialize();
    assert(g_fenceCalls == 4);
    assert(g_save.size() == 18);
    assert(g_save[0] == 0x34 && g_save[1] == 0x12);
    assert(Get<int32>(g_save.data(), 2) == 714);
    assert(g_save[6] == 0x34 && g_save[7] == 0x12);
    assert(Get<int32>(g_save.data(), 8) == 1234);
    assert(g_save[12] == 0x34 && g_save[13] == 0x12);
    assert(g_save[14] == 0xAB);
    assert(g_save[15] == 0x34 && g_save[16] == 0x12);
    assert(g_save[17] == 0xCD);
    useDataFence = 0;
    delete task;

    // Serialize GetTaskType call count: twice when it
    // matches 714, three times (error argument) when not,
    // and nothing past the type is saved on error.
    Reset();
    CountingTask* counting = new CountingTask();
    counting->Serialize();
    assert(counting->typeCalls == 2);
    assert(g_serializeErrors == 0);
    assert(Get<int32>(g_save.data(), 0) == 714);
    assert(Get<int32>(g_save.data(), 4) == 7);
    g_save.clear();
    counting->type = 999;
    counting->typeCalls = 0;
    counting->Serialize();
    assert(counting->typeCalls == 3);
    assert(g_save.size() == 4);
    assert(Get<int32>(g_save.data(), 0) == 999);
    assert(g_serializeErrors == 1);
    assert(g_errorExpected == 714);
    assert(g_errorActual == 999);
    delete counting;

    // CreateTask: loads delay, sensible, force (same order
    // as Serialize); the bool bytes are stored raw (quirk).
    Reset();
    PushLoadValue<int32>(-42);
    PushLoadValue<uint8>(0xAB);
    PushLoadValue<uint8>(0xCD);
    useDataFence = 0;
    CTask* created = Task::CreateTask();
    assert(created != nullptr);
    assert(g_allocSizes.back() == 0x20);
    assert(created->GetTaskType() == 714);
    assert(created->m_pParent == nullptr);
    assert(Get<void*>(created, 0x10) == nullptr);
    assert(Get<int32>(created, 0x18) == -42);
    assert(Get<uint16>(created, 0x1C) == 0xCDAB);
    assert((g_loadSizes == std::vector<int32>{4, 1, 1}));
    delete created;

    // CreateTask with the fence on: a 2-byte fence load
    // (with UseDataFence cleared for that load only)
    // precedes each value, and UseDataFence is restored.
    Reset();
    const uint16 fence = 0x1234;
    PushLoadValue<uint16>(fence);
    PushLoadValue<int32>(77);
    PushLoadValue<uint16>(fence);
    PushLoadValue<uint8>(1);
    PushLoadValue<uint16>(fence);
    PushLoadValue<uint8>(0);
    useDataFence = 0x80;
    created = Task::CreateTask();
    assert(useDataFence == 0x80);
    assert((g_loadSizes ==
            std::vector<int32>{2, 4, 2, 1, 2, 1}));
    assert((g_loadFenceSeen ==
            std::vector<uint8>{0, 0x80, 0, 0x80, 0, 0x80}));
    assert(Get<int32>(created, 0x18) == 77);
    assert(Get<uint16>(created, 0x1C) == 0x0001);
    useDataFence = 0;
    delete created;

    std::printf("test_task_complex_leave_any_car: OK\n");
    return 0;
}
