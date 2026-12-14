// Host tests for CTaskComplexEnterCarAsDriverTimed
// (source/game/Task/TaskComplexEnterCarAsDriverTimed.cpp).
// Recording fakes for every external; stubs for already-
// reversed symbols are weak (attribute in front of the
// out-of-line definition), the rest are strong and live only
// here (CTask::operator new/delete and CTaskComplex have
// weak inert stubs in tests/collision_stubs.cpp, so the
// recording versions here must be strong). No
// libc/libm/std:: stubs. The base-class typeinfo is
// provided like the other task tests.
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

#include "game/Task/TaskComplexEnterCarAsDriverTimed.h"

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

Raw g_ped, g_vehicle, g_sub, g_event, g_driver;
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
uint8 g_temporary = 0;
int g_temporaryCalls = 0;
const void* g_temporaryArg = nullptr;
int g_setPedInCalls = 0;
void* g_setPedInSelf = nullptr;
void* g_setPedInVehicle = nullptr;
void* g_setPedInUtility = nullptr;
int g_vehicleRefCalls = 0;
void* g_vehicleRefArg = nullptr;
int g_fenceCalls = 0;
int g_serializeErrors = 0;
std::vector<uint8> g_saved;
int g_complexCtorCalls = 0;

void Reset() {
    for (Raw* r : {&g_ped, &g_vehicle, &g_sub, &g_event, &g_driver})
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
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_temporary = 0;
    g_temporaryCalls = 0;
    g_temporaryArg = nullptr;
    g_setPedInCalls = 0;
    g_setPedInSelf = g_setPedInVehicle = g_setPedInUtility =
        nullptr;
    g_vehicleRefCalls = 0;
    g_vehicleRefArg = nullptr;
    g_fenceCalls = 0;
    g_serializeErrors = 0;
    g_saved.clear();
    g_complexCtorCalls = 0;
}

using Task = CTaskComplexEnterCarAsDriverTimed;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
const CEvent* Event() {
    return reinterpret_cast<const CEvent*>(g_event.b);
}
Task* MakeTask(int32 time = 5000, bool withVehicle = true) {
    Task* task = new Task(withVehicle ? Vehicle() : nullptr, time);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    return task;
}
int32 SavedInt(std::size_t index) {
    int32 value;
    std::memcpy(&value, g_saved.data() + index * 4, 4);
    return value;
}
void ArmExpired(Task* task) {
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_iStartTime = 1000;
    task->m_timer.m_iDuration = 5000;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
uint32 timerNow asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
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
__attribute__((weak)) uint8 StubTemporary(const void* event)
    asm("_ZN13CEventHandler16IsTemporaryEventERK6CEvent");
__attribute__((weak)) uint8 StubTemporary(const void* event) {
    ++g_temporaryCalls;
    g_temporaryArg = event;
    return g_temporary;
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
void StubTaskDelete(void* p) { std::free(p); }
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
void StubSetPedIn(void* self, void* vehicle, void* utility)
    asm("_ZN30CTaskSimpleCarSetPedInAsDriverC1EP8CVehicle"
        "P28CTaskUtilityLineUpPedWithCar");
void StubSetPedIn(void* self, void* vehicle, void* utility) {
    ++g_setPedInCalls;
    g_setPedInSelf = self;
    g_setPedInVehicle = vehicle;
    g_setPedInUtility = utility;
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
void StubSerializeError(int32, int32)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32, int32) { ++g_serializeErrors; }
} // extern "C"

int main() {
    // Ctor / type / pad quirks.
    Reset();
    timerNow = 0;
    useDataFence = 0;
    Task* task = MakeTask(5000);
    assert(task->m_pTargetVehicle == Vehicle());
    assert(task->m_iTime == 5000);
    assert(task->m_iMoveState == 6);
    assert(task->m_timer.m_iStartTime == 0);
    assert(task->m_timer.m_iDuration == 0);
    assert(task->m_timer.m_bIsActive == 0);
    assert(task->m_timer.m_bIsStopped == 0);
    assert(Get<uint8>(task, 0x32) == 0xAB); // timer pad untouched
    assert(Get<uint8>(task, 0x33) == 0xAB);
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_vehicle.b);
    assert(g_registerRef ==
           reinterpret_cast<void**>(&task->m_pTargetVehicle));
    assert(task->GetTaskType() == 713);
    assert(Task::ms_iTime == 20000);
    task->SetMoveState(4);
    assert(task->m_iMoveState == 4);
    delete task;
    assert(g_cleanupCalls == 1);

    // Ctor/dtor with null vehicle: no register/cleanup.
    Reset();
    task = MakeTask(-1, false);
    assert(g_registerCalls == 0);
    delete task;
    assert(g_cleanupCalls == 0);

    // Clone: fields + move state copied, timer reset.
    Reset();
    task = MakeTask(7000);
    task->m_iMoveState = 5;
    task->m_timer.m_iStartTime = 111;
    task->m_timer.m_bIsActive = 1;
    g_registerCalls = 0;
    CTask* clone = task->Clone();
    assert(g_allocSizes.back() == 0x38);
    assert(Get<void*>(clone, 0x18) == g_vehicle.b);
    assert(Get<int32>(clone, 0x20) == 7000);
    assert(Get<int32>(clone, 0x24) == 5);
    assert(Get<int32>(clone, 0x28) == 0);
    assert(Get<uint8>(clone, 0x30) == 0);
    assert(Get<uint8>(clone, 0x32) == 0xAB);
    assert(g_registerCalls == 1);
    std::free(clone);
    delete task;

    // CreateNextSubTask always nullptr.
    Reset();
    task = MakeTask();
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    delete task;

    // CreateFirstSubTask: timer starts (stopped byte kept),
    // inline EnterCarAsDriver layout.
    Reset();
    timerNow = 123456;
    task = MakeTask(5000);
    task->m_iMoveState = 4;
    task->m_timer.m_bIsStopped = 1;
    g_registerCalls = 0;
    g_complexCtorCalls = 0;
    CTask* sub = task->CreateFirstSubTask(Ped());
    assert(g_allocSizes.back() == 0x70);
    assert(g_complexCtorCalls == 1);
    assert(task->m_timer.m_bIsActive == 1);
    assert(task->m_timer.m_bIsStopped == 1); // quirk
    assert(task->m_timer.m_iStartTime == 123456);
    assert(task->m_timer.m_iDuration == 5000);
    assert(Get<void*>(sub, 0x18) == g_vehicle.b);
    assert(Get<uint8>(sub, 0x20) == 0xA1); // 0xAB & 0xF0 | asDriver
    assert(Get<uint64>(sub, 0x24) == 0);
    assert(Get<uint64>(sub, 0x2C) == 0);
    assert(Get<int32>(sub, 0x34) == 4); // move state copied
    assert(Get<uint16>(sub, 0x38) == 0);
    assert(Get<void*>(sub, 0x48) == nullptr);
    assert(Get<uint8>(sub, 0x50) == 0);
    assert(Get<void*>(sub, 0x58) == nullptr);
    assert(Get<uint8>(sub, 0x60) == 0);
    assert(Get<float>(sub, 0x64) == -1.0f);
    for (int i : {0x21, 0x3A, 0x47, 0x51, 0x61, 0x68, 0x6F})
        assert(Get<uint8>(sub, i) == 0xAB);
    assert(g_registerCalls == 1);
    assert(g_registerRef ==
           reinterpret_cast<void**>(
               static_cast<char*>(static_cast<void*>(sub)) + 0x18));
    std::free(sub);
    delete task;

    // Negative time: timer not started. Null vehicle: subtask
    // still built with a null vehicle (quirk, TERAMATI).
    Reset();
    timerNow = 999;
    task = MakeTask(-1, false);
    sub = task->CreateFirstSubTask(Ped());
    assert(sub != nullptr);
    assert(task->m_timer.m_bIsActive == 0);
    assert(task->m_timer.m_iStartTime == 0);
    assert(Get<void*>(sub, 0x18) == nullptr);
    assert(Get<uint8>(sub, 0x20) == 0xA1);
    assert(Get<int32>(sub, 0x34) == 6);
    assert(g_registerCalls == 0);
    std::free(sub);
    delete task;

    // MakeAbortable: forwards always, stops the timer only
    // for priority 1/2 + aborted + non-temporary + active.
    Reset();
    timerNow = 1400;
    task = MakeTask();
    ArmExpired(task);
    assert(task->MakeAbortable(Ped(), 2, Event()));
    assert(g_subAbortCalls == 1);
    assert(g_subAbortPed == g_ped.b);
    assert(g_subAbortPriority == 2);
    assert(g_subAbortEvent == Event());
    assert(g_temporaryCalls == 1);
    assert(task->m_timer.m_bIsStopped == 1);
    assert(task->m_timer.m_iDuration == 4600); // 5000+1000-1400
    // Already stopped: duration shrinks again (quirk).
    timerNow = 1500;
    assert(task->MakeAbortable(Ped(), 1, nullptr));
    assert(g_temporaryCalls == 1); // null event not checked
    assert(task->m_timer.m_iDuration == 4100); // 4600+1000-1500
    // Priority 0/3: no stop.
    assert(task->MakeAbortable(Ped(), 0, Event()));
    assert(task->MakeAbortable(Ped(), 3, Event()));
    assert(task->m_timer.m_iDuration == 4100);
    // Temporary event: no stop.
    g_temporary = 1;
    assert(task->MakeAbortable(Ped(), 2, Event()));
    assert(task->m_timer.m_iDuration == 4100);
    g_temporary = 0;
    // Subtask did not abort: no stop, result masked to bit 0.
    g_subAbortResult = 0xFE;
    assert(!task->MakeAbortable(Ped(), 2, Event()));
    assert(task->m_timer.m_iDuration == 4100);
    g_subAbortResult = 0xFF;
    assert(task->MakeAbortable(Ped(), 2, Event()));
    assert(task->m_timer.m_iDuration == 3600);
    // Inactive timer: no stop.
    task->m_timer.m_bIsActive = 0;
    assert(task->MakeAbortable(Ped(), 2, Event()));
    assert(task->m_timer.m_iDuration == 3600);
    delete task;

    // StopTimer: temporary event keeps it running, otherwise
    // the same stop arithmetic; inactive timer untouched.
    Reset();
    timerNow = 2000;
    task = MakeTask();
    ArmExpired(task);
    g_temporary = 1;
    task->StopTimer(Event());
    assert(g_temporaryArg == Event());
    assert(task->m_timer.m_bIsStopped == 0);
    assert(task->m_timer.m_iDuration == 5000);
    g_temporary = 0;
    task->StopTimer(Event());
    assert(task->m_timer.m_bIsStopped == 1);
    assert(task->m_timer.m_iDuration == 4000);
    task->m_timer.m_bIsActive = 0;
    task->StopTimer(Event());
    assert(task->m_timer.m_iDuration == 4000);
    delete task;

    // ControlSubTask: no vehicle / inactive / not expired.
    Reset();
    task = MakeTask(5000, false);
    assert(task->ControlSubTask(Ped()) == nullptr);
    delete task;
    Reset();
    timerNow = 1000;
    task = MakeTask();
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    ArmExpired(task);
    timerNow = 5999;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_subAbortCalls == 0);
    delete task;

    // ControlSubTask expiry, driver seat free:
    // SetPedInAsDriver replaces the subtask.
    Reset();
    task = MakeTask();
    ArmExpired(task);
    timerNow = 6000; // start + duration <= now
    sub = task->ControlSubTask(Ped());
    assert(g_subAbortCalls == 1);
    assert(g_subAbortPriority == 1);
    assert(g_subAbortEvent == nullptr);
    assert(g_allocSizes.back() == 0x38);
    assert(g_setPedInCalls == 1);
    assert(g_setPedInSelf == sub);
    assert(g_setPedInVehicle == g_vehicle.b);
    assert(g_setPedInUtility == nullptr);
    assert(Get<uint8>(sub, 0x30) == 1);
    std::free(sub);
    delete task;

    // Expiry but subtask refuses / ped in vehicle / driver
    // already present: subtask kept.
    Reset();
    task = MakeTask();
    ArmExpired(task);
    timerNow = 6001;
    g_subAbortResult = 0;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_setPedInCalls == 0);
    g_subAbortResult = 1;
    Put<uint8>(g_ped.b, 0x585, 1);
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_setPedInCalls == 0);
    Put<uint8>(g_ped.b, 0x585, 0);
    Put<void*>(g_vehicle.b, 0x5A0, g_driver.b);
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_setPedInCalls == 0);
    delete task;

    // Stopped timer restarts from now on ControlSubTask, so
    // a long pause does not expire it (quirk, TERAMATI).
    Reset();
    task = MakeTask();
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_bIsStopped = 1;
    task->m_timer.m_iStartTime = 0;
    task->m_timer.m_iDuration = 10;
    timerNow = 100000;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(task->m_timer.m_bIsStopped == 0);
    assert(task->m_timer.m_iStartTime == 100000);
    assert(g_subAbortCalls == 0);
    // Zero remaining duration expires on the restart tick.
    task->m_timer.m_bIsStopped = 1;
    task->m_timer.m_iDuration = 0;
    sub = task->ControlSubTask(Ped());
    assert(g_subAbortCalls == 1);
    assert(g_setPedInCalls == 1);
    std::free(sub);
    delete task;

    // Serialize: type + vehicle ref only, fence honoured.
    Reset();
    useDataFence = 1;
    task = MakeTask();
    task->Serialize();
    assert(g_saved.size() == 8);
    assert(SavedInt(0) == 713);
    assert(SavedInt(1) == 42);
    assert(g_vehicleRefCalls == 1);
    assert(g_vehicleRefArg == g_vehicle.b);
    assert(g_fenceCalls == 2);
    assert(g_serializeErrors == 0);
    delete task;

    // Serialize with null vehicle still asks for the ref
    // (quirk, TERAMATI).
    Reset();
    useDataFence = 0;
    task = MakeTask(5000, false);
    task->Serialize();
    assert(g_vehicleRefCalls == 1);
    assert(g_vehicleRefArg == nullptr);
    assert(SavedInt(1) == 42);
    delete task;

    std::printf("test_task_complex_enter_car_as_driver_timed OK\n");
    return 0;
}
