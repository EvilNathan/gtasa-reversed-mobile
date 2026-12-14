// Host tests for CTaskComplexEnterCarAsPassengerTimed
// (source/game/Task/TaskComplexEnterCarAsPassengerTimed.cpp).
// Recording fakes for every external; stubs for already-
// reversed symbols are weak (attribute in front of the
// out-of-line definition), the rest are strong and live only
// here. No libc/libm/std:: stubs (malloc/free and the global
// new/delete are the real ones). The base-class typeinfo is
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

#include "game/Task/TaskComplexEnterCarAsPassengerTimed.h"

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

Raw g_ped, g_vehicle, g_sub, g_event, g_occupant;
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
int32 g_passengerIndex = 0;
int g_passengerIndexCalls = 0, g_passengerIndexDoor = -1;
const void* g_passengerIndexVehicle = nullptr;
int g_setPedInCalls = 0, g_setPedInSeat = -1;
void* g_setPedInSelf = nullptr;
void* g_setPedInVehicle = nullptr;
void* g_setPedInUtility = nullptr;
int g_getVehicleCalls = 0, g_getVehicleRefArg = 0;
int g_vehicleRefCalls = 0;
void* g_vehicleRefArg = nullptr;
int g_fenceCalls = 0;
int g_serializeErrors = 0, g_errorExpected = 0, g_errorActual = 0;
std::vector<uint8> g_saved, g_load;
std::size_t g_loadPos = 0;
std::vector<int> g_loadSizes;
std::vector<int> g_loadFenceStates;
int g_complexCtorCalls = 0;

void Reset() {
    for (Raw* r : {&g_ped, &g_vehicle, &g_sub, &g_event,
                   &g_occupant})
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
    g_passengerIndex = 0;
    g_passengerIndexCalls = 0;
    g_passengerIndexDoor = -1;
    g_passengerIndexVehicle = nullptr;
    g_setPedInCalls = 0;
    g_setPedInSeat = -1;
    g_setPedInSelf = g_setPedInVehicle = g_setPedInUtility =
        nullptr;
    g_getVehicleCalls = g_getVehicleRefArg = 0;
    g_vehicleRefCalls = 0;
    g_vehicleRefArg = nullptr;
    g_fenceCalls = 0;
    g_serializeErrors = g_errorExpected = g_errorActual = 0;
    g_saved.clear();
    g_load.clear();
    g_loadPos = 0;
    g_loadSizes.clear();
    g_loadFenceStates.clear();
    g_complexCtorCalls = 0;
}

using Task = CTaskComplexEnterCarAsPassengerTimed;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
const CEvent* Event() {
    return reinterpret_cast<const CEvent*>(g_event.b);
}
Task* MakeTask(int32 seat = 2, int32 time = 5000, bool carry = true,
               bool withVehicle = true) {
    Task* task = new Task(withVehicle ? Vehicle() : nullptr, seat,
                          time, carry);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    return task;
}
void QueueInt(int32 value) {
    const std::size_t at = g_load.size();
    g_load.resize(at + 4);
    std::memcpy(g_load.data() + at, &value, 4);
}
int32 SavedInt(std::size_t index) {
    int32 value;
    std::memcpy(&value, g_saved.data() + index * 4, 4);
    return value;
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
__attribute__((weak)) int32 StubPassengerIndex(const void* vehicle,
                                               int32 door)
    asm("_ZN13CCarEnterExit32ComputePassengerIndexFromCarDoor"
        "ERK8CVehiclei");
__attribute__((weak)) int32 StubPassengerIndex(const void* vehicle,
                                               int32 door) {
    ++g_passengerIndexCalls;
    g_passengerIndexVehicle = vehicle;
    g_passengerIndexDoor = door;
    return g_passengerIndex;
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
void StubSetPedIn(void* self, void* vehicle, int32 seat,
                  void* utility)
    asm("_ZN33CTaskSimpleCarSetPedInAsPassengerC1EP8CVehiclei"
        "P28CTaskUtilityLineUpPedWithCar");
void StubSetPedIn(void* self, void* vehicle, int32 seat,
                  void* utility) {
    ++g_setPedInCalls;
    g_setPedInSelf = self;
    g_setPedInVehicle = vehicle;
    g_setPedInSeat = seat;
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
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrors;
    g_errorExpected = expected;
    g_errorActual = actual;
}
} // extern "C"

int main() {
    // Ctor / type / pad quirks. Argument order seat, time.
    Reset();
    timerNow = 0;
    useDataFence = 0;
    Task* task = MakeTask(2, 5000, true);
    assert(task->m_pTargetVehicle == Vehicle());
    assert(task->GetTargetVehicle() == Vehicle());
    assert(task->m_iTime == 5000);
    assert(task->m_iTargetSeat == 2);
    assert(task->m_bCarryOnAfterFallingOff);
    assert(task->m_iMoveState == 6);
    assert(task->m_timer.m_iStartTime == 0);
    assert(task->m_timer.m_iDuration == 0);
    assert(task->m_timer.m_bIsActive == 0);
    assert(task->m_timer.m_bIsStopped == 0);
    for (int i : {0x29, 0x2A, 0x2B, 0x3A, 0x3B})
        assert(Get<uint8>(task, i) == 0xAB); // pads untouched
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_vehicle.b);
    assert(g_registerRef ==
           reinterpret_cast<void**>(&task->m_pTargetVehicle));
    assert(task->GetTaskType() == 712);
    assert(Task::ms_iTime == 20000);
    task->SetMoveState(4);
    assert(task->m_iMoveState == 4);
    delete task;
    assert(g_cleanupCalls == 1);

    // Ctor/dtor with null vehicle: no register/cleanup.
    Reset();
    task = MakeTask(3, -1, false, false);
    assert(g_registerCalls == 0);
    assert(!task->m_bCarryOnAfterFallingOff);
    delete task;
    assert(g_cleanupCalls == 0);

    // Clone: fields + move state copied, timer reset.
    Reset();
    task = MakeTask(3, 7000, false);
    task->m_iMoveState = 5;
    task->m_timer.m_iStartTime = 111;
    task->m_timer.m_bIsActive = 1;
    g_registerCalls = 0;
    CTask* clone = task->Clone();
    assert(Get<void*>(clone, 0x18) == g_vehicle.b);
    assert(Get<int32>(clone, 0x20) == 7000);
    assert(Get<int32>(clone, 0x24) == 3);
    assert(Get<uint8>(clone, 0x28) == 0);
    assert(Get<int32>(clone, 0x2C) == 5);
    assert(Get<int32>(clone, 0x30) == 0);
    assert(Get<uint8>(clone, 0x38) == 0);
    assert(Get<uint8>(clone, 0x3A) == 0xAB);
    assert(g_registerCalls == 1);
    std::free(clone);
    delete task;

    // CreateNextSubTask always nullptr.
    Reset();
    task = MakeTask();
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    delete task;

    // CreateFirstSubTask: timer starts (stopped byte kept),
    // inline EnterCarAsPassenger layout.
    Reset();
    timerNow = 123456;
    task = MakeTask(2, 5000, true);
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
    assert(Get<uint8>(sub, 0x20) == 0xA8); // 0xAB & 0xF0 | carry<<3
    assert(Get<uint64>(sub, 0x24) == 0);
    assert(Get<int32>(sub, 0x2C) == 2); // seat over the zero
    assert(Get<int32>(sub, 0x30) == 0);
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

    // CreateFirstSubTask with carry clear and negative time:
    // flag bit 3 clear, timer not started.
    Reset();
    timerNow = 999;
    task = MakeTask(0, -1, false);
    sub = task->CreateFirstSubTask(Ped());
    assert(task->m_timer.m_bIsActive == 0);
    assert(task->m_timer.m_iStartTime == 0);
    assert(Get<uint8>(sub, 0x20) == 0xA0);
    assert(Get<int32>(sub, 0x2C) == 0);
    assert(Get<int32>(sub, 0x34) == 6);
    std::free(sub);
    delete task;

    // CreateFirstSubTask without a vehicle: nullptr, no timer.
    Reset();
    task = MakeTask(2, 5000, true, false);
    assert(task->CreateFirstSubTask(Ped()) == nullptr);
    assert(task->m_timer.m_bIsActive == 0);
    assert(g_allocSizes.size() == 1); // only the task itself
    delete task;

    // MakeAbortable: forwards always, stops the timer only
    // for priority 1/2 + aborted + non-temporary + active.
    Reset();
    timerNow = 1400;
    task = MakeTask();
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_iStartTime = 1000;
    task->m_timer.m_iDuration = 5000;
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
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_iStartTime = 1000;
    task->m_timer.m_iDuration = 5000;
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
    task = MakeTask(2, 5000, true, false);
    assert(task->ControlSubTask(Ped()) == nullptr);
    delete task;
    Reset();
    timerNow = 1000;
    task = MakeTask();
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_iStartTime = 1000;
    task->m_timer.m_iDuration = 5000;
    timerNow = 5999;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_subAbortCalls == 0);
    delete task;

    // ControlSubTask expiry, seat taken: subtask kept.
    Reset();
    task = MakeTask(2);
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_iStartTime = 1000;
    task->m_timer.m_iDuration = 5000;
    timerNow = 6000; // start + duration <= now
    g_passengerIndex = 1;
    Put<void*>(g_vehicle.b, 0x5A8 + 8, g_occupant.b);
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_subAbortCalls == 1);
    assert(g_subAbortPriority == 1);
    assert(g_subAbortEvent == nullptr);
    assert(g_passengerIndexCalls == 1);
    assert(g_passengerIndexVehicle == g_vehicle.b);
    assert(g_passengerIndexDoor == 2); // seat passed as door
    assert(g_setPedInCalls == 0);
    delete task;

    // ControlSubTask expiry, seat free: SetPedInAsPassenger.
    Reset();
    task = MakeTask(2);
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_iStartTime = 1000;
    task->m_timer.m_iDuration = 5000;
    timerNow = 6001;
    g_passengerIndex = 1;
    sub = task->ControlSubTask(Ped());
    assert(g_allocSizes.back() == 0x40);
    assert(g_setPedInCalls == 1);
    assert(g_setPedInSelf == sub);
    assert(g_setPedInVehicle == g_vehicle.b);
    assert(g_setPedInSeat == 2);
    assert(g_setPedInUtility == nullptr);
    assert(Get<uint8>(sub, 0x38) == 1);
    std::free(sub);
    delete task;

    // Expiry but subtask refuses / ped already in vehicle.
    Reset();
    task = MakeTask(2);
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_iStartTime = 0;
    task->m_timer.m_iDuration = 10;
    timerNow = 100;
    g_subAbortResult = 0;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_passengerIndexCalls == 0);
    g_subAbortResult = 1;
    Put<uint8>(g_ped.b, 0x585, 1);
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_passengerIndexCalls == 0);
    assert(g_setPedInCalls == 0);
    delete task;

    // Seat 0 with room: occupancy check skipped entirely.
    Reset();
    task = MakeTask(0);
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_iStartTime = 0;
    task->m_timer.m_iDuration = 10;
    timerNow = 100;
    Put<uint8>(g_vehicle.b, 0x5E8, 1); // num passengers
    Put<uint8>(g_vehicle.b, 0x5EC, 3); // max passengers
    Put<void*>(g_vehicle.b, 0x5A8, g_occupant.b);
    sub = task->ControlSubTask(Ped());
    assert(g_passengerIndexCalls == 0);
    assert(g_setPedInCalls == 1);
    assert(g_setPedInSeat == 0);
    std::free(sub);
    delete task;

    // Seat 0 full: falls through to the occupancy check.
    Reset();
    task = MakeTask(0);
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_iStartTime = 0;
    task->m_timer.m_iDuration = 10;
    timerNow = 100;
    Put<uint8>(g_vehicle.b, 0x5E8, 3);
    Put<uint8>(g_vehicle.b, 0x5EC, 3);
    g_passengerIndex = 0;
    Put<void*>(g_vehicle.b, 0x5A8, g_occupant.b);
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_passengerIndexCalls == 1);
    assert(g_passengerIndexDoor == 0);
    assert(g_setPedInCalls == 0);
    delete task;

    // Stopped timer restarts from now on ControlSubTask, so
    // a long pause does not expire it (quirk, TERAMATI).
    Reset();
    task = MakeTask(2);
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
    assert(SavedInt(0) == 712);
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
    task = MakeTask(2, 5000, true, false);
    task->Serialize();
    assert(g_vehicleRefCalls == 1);
    assert(g_vehicleRefArg == nullptr);
    assert(SavedInt(1) == 42);
    delete task;

    // CreateTask: vehicle ref loaded, seat 0 / ms_iTime /
    // carry clear regardless of what was serialised.
    Reset();
    useDataFence = 0;
    QueueInt(7);
    CTask* created = Task::CreateTask();
    assert(g_getVehicleCalls == 1);
    assert(g_getVehicleRefArg == 7);
    assert(Get<void*>(created, 0x18) == g_vehicle.b);
    assert(Get<int32>(created, 0x20) == 20000);
    assert(Get<int32>(created, 0x24) == 0);
    assert(Get<uint8>(created, 0x28) == 0);
    assert(Get<int32>(created, 0x2C) == 6);
    assert(g_loadSizes.size() == 1);
    assert(g_loadSizes[0] == 4);
    std::free(created);

    // CreateTask with ref -1: null vehicle, fence skipped
    // over with the flag temporarily cleared (TERAMATI).
    Reset();
    useDataFence = 1;
    g_load.push_back(0x34); // fence halfword
    g_load.push_back(0x12);
    QueueInt(-1);
    created = Task::CreateTask();
    assert(g_getVehicleCalls == 0);
    assert(Get<void*>(created, 0x18) == nullptr);
    assert(g_loadSizes.size() == 2);
    assert(g_loadSizes[0] == 2);
    assert(g_loadFenceStates[0] == 0);
    assert(g_loadFenceStates[1] == 1);
    assert(useDataFence == 1);
    std::free(created);
    useDataFence = 0;

    std::printf("test_task_complex_enter_car_as_passenger_timed "
                "OK\n");
    return 0;
}
