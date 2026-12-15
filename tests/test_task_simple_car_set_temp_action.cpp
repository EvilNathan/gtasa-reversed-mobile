// Host tests for CTaskSimpleCarSetTempAction
// (source/game/Task/TaskSimpleCarSetTempAction.cpp). Recording
// fakes for every external; stubs for already-reversed symbols
// are weak (attribute in front of the out-of-line definition),
// the not-yet-reversed CTask/CTaskSimple base (weak inert
// stubs in tests/collision_stubs.cpp) and the remaining
// externals are strong and live only here. The weak
// CTaskSimpleCarDrive ctor/dtor stubs replicate the reversed
// base field init/cleanup (the original derived ctor/dtor
// inline those bodies) so ctor/dtor behaviour is pinned. No
// libc/libm/std::/global new/delete stubs; the base class
// typeinfo is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG // asserts carry side effects; suite builds Release
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleCarSetTempAction.h"

using Task = CTaskSimpleCarSetTempAction;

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

Raw g_ped, g_vehicle;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
int32 ActionOf(const Task* task) {
    return Get<int32>(task, 0x74); // m_iAction, base tail pad
}
uint8 TempAction() { return Get<uint8>(g_vehicle.b, 0x4EB); }
int32 TempFinish() { return Get<int32>(g_vehicle.b, 0x4EC); }
void SetTemp(uint8 action, int32 finish) {
    Put<uint8>(g_vehicle.b, 0x4EB, action);
    Put<int32>(g_vehicle.b, 0x4EC, finish);
}

std::vector<std::size_t> g_allocSizes;
int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
void* g_baseCtorVehicle = nullptr;
void* g_baseCtorUtility = nullptr;
bool g_baseCtorDriveAny = true;
int g_baseRegisterCalls = 0; // simulated inside base ctor stub
int g_baseCleanupCalls = 0;  // simulated inside base dtor stub
int g_registerCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
bool g_baseProcessResult = false;
int g_baseProcessCalls = 0;
void* g_baseProcessSelf = nullptr;
void* g_baseProcessPed = nullptr;
bool g_baseProcessClearsVehicle = false;
bool g_baseAbortResult = false;
int g_baseAbortCalls = 0;
void* g_baseAbortPed = nullptr;
int32 g_baseAbortPriority = -999;
const void* g_baseAbortEvent = nullptr;
int32 g_vehicleRef = 77;
int g_vehicleRefCalls = 0;
void* g_vehicleRefArg = nullptr;
int g_getVehicleCalls = 0;
int32 g_getVehicleArg = -999;
int g_fenceCalls = 0;
int g_errorCalls = 0;
int32 g_errorArgs[2] = {};
std::vector<uint8> g_saved;
std::vector<uint8> g_loadStream;
std::size_t g_loadPos = 0;

void ResetFakes() {
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_vehicle.b, 0, sizeof(g_vehicle.b));
    g_allocSizes.clear();
    g_baseCtorCalls = g_baseDtorCalls = 0;
    g_baseCtorVehicle = g_baseCtorUtility = nullptr;
    g_baseCtorDriveAny = true;
    g_baseRegisterCalls = g_baseCleanupCalls = 0;
    g_registerCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_baseProcessResult = false;
    g_baseProcessCalls = 0;
    g_baseProcessSelf = g_baseProcessPed = nullptr;
    g_baseProcessClearsVehicle = false;
    g_baseAbortResult = false;
    g_baseAbortCalls = 0;
    g_baseAbortPed = nullptr;
    g_baseAbortPriority = -999;
    g_baseAbortEvent = nullptr;
    g_vehicleRef = 77;
    g_vehicleRefCalls = 0;
    g_vehicleRefArg = nullptr;
    g_getVehicleCalls = 0;
    g_getVehicleArg = -999;
    g_fenceCalls = 0;
    g_errorCalls = 0;
    g_errorArgs[0] = g_errorArgs[1] = 0;
    g_saved.clear();
    g_loadStream.clear();
    g_loadPos = 0;
}
template <typename T>
T SavedAt(std::size_t off) {
    T value;
    std::memcpy(&value, g_saved.data() + off, sizeof(T));
    return value;
}
template <typename T>
void PushLoad(T value) {
    const uint8* p = reinterpret_cast<const uint8*>(&value);
    g_loadStream.insert(g_loadStream.end(), p, p + sizeof(T));
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char carDriveTypeInfo[32] asm("_ZTI19CTaskSimpleCarDrive");
uint8 useDataFence asm("UseDataFence") = 0;
// Weak: CTimer is already reversed, its strong definition
// wins in the full suite; this copy serves standalone runs.
__attribute__((weak)) uint32 timeData
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 100000;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
// Replicates the reversed CTaskSimpleCarDrive ctor field init
// for utility=nullptr (zero ranges and untouched poison bytes
// exactly as in the disassembly).
__attribute__((weak)) void StubCarDriveCtor(void* self,
                                            void* vehicle,
                                            void* utility,
                                            bool driveAnyCar)
    asm("_ZN19CTaskSimpleCarDriveC2EP8CVehicle"
        "P28CTaskUtilityLineUpPedWithCarb");
__attribute__((weak)) void StubCarDriveCtor(void* self,
                                            void* vehicle,
                                            void* utility,
                                            bool driveAnyCar) {
    ++g_baseCtorCalls;
    g_baseCtorVehicle = vehicle;
    g_baseCtorUtility = utility;
    g_baseCtorDriveAny = driveAnyCar;
    Put<void*>(self, 0x08, nullptr); // m_pParent (CTaskSimple)
    Put<void*>(self, 0x10, vehicle);
    Put<void*>(self, 0x18, nullptr);
    std::memset(static_cast<char*>(self) + 0x20, 0, 0x10);
    Put<uint16>(self, 0x30, 0);
    uint8 flags = Get<uint8>(self, 0x70);
    flags = static_cast<uint8>((flags & ~0x3C) | 0x08);
    if (driveAnyCar)
        flags = static_cast<uint8>(flags | 0x04);
    Put<uint8>(self, 0x70, flags);
    std::memset(static_cast<char*>(self) + 0x60, 0, 0x0E);
    if (vehicle)
        ++g_baseRegisterCalls;
    Put<float>(self, 0x58, 0.0f);
    std::memset(static_cast<char*>(self) + 0x50, 0, 0x08);
    flags = static_cast<uint8>(Get<uint8>(self, 0x70) & 0xFC);
    Put<uint8>(self, 0x70, flags);
    Put<int32>(self, 0x34, -1);
}
__attribute__((weak)) void StubCarDriveDtor(void* self)
    asm("_ZN19CTaskSimpleCarDriveD2Ev");
__attribute__((weak)) void StubCarDriveDtor(void* self) {
    ++g_baseDtorCalls;
    if (Get<void*>(self, 0x10))
        ++g_baseCleanupCalls;
}
__attribute__((weak)) bool StubCarDriveAbort(void*, void* ped,
                                             int32 priority,
                                             const void* event)
    asm("_ZN19CTaskSimpleCarDrive13MakeAbortableEP4CPedi"
        "PK6CEvent");
__attribute__((weak)) bool StubCarDriveAbort(void*, void* ped,
                                             int32 priority,
                                             const void* event) {
    ++g_baseAbortCalls;
    g_baseAbortPed = ped;
    g_baseAbortPriority = priority;
    g_baseAbortEvent = event;
    return g_baseAbortResult;
}
__attribute__((weak)) bool StubCarDriveProcess(void* self,
                                               void* ped)
    asm("_ZN19CTaskSimpleCarDrive10ProcessPedEP4CPed");
__attribute__((weak)) bool StubCarDriveProcess(void* self,
                                               void* ped) {
    ++g_baseProcessCalls;
    g_baseProcessSelf = self;
    g_baseProcessPed = ped;
    if (g_baseProcessClearsVehicle)
        Put<void*>(self, 0x10, nullptr);
    return g_baseProcessResult;
}
__attribute__((weak)) bool StubCarDriveSetPedPosition(void*,
                                                       void*)
    asm("_ZN19CTaskSimpleCarDrive14SetPedPositionEP4CPed");
__attribute__((weak)) bool StubCarDriveSetPedPosition(void*,
                                                       void*) {
    return false;
}
__attribute__((weak)) void StubRegister(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
}
__attribute__((weak)) void* StubGetVehicle(int32 ref)
    asm("_ZN6CPools10GetVehicleEi");
__attribute__((weak)) void* StubGetVehicle(int32 ref) {
    ++g_getVehicleCalls;
    g_getVehicleArg = ref;
    return g_vehicle.b;
}
__attribute__((weak)) void StubSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSaveData(void* data, int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
    g_saved.insert(g_saved.end(), p, p + size);
}
__attribute__((weak)) void StubLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoadData(void* data, int32 size) {
    std::memcpy(data, g_loadStream.data() + g_loadPos,
                static_cast<std::size_t>(size));
    g_loadPos += static_cast<std::size_t>(size);
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
} // extern "C"

// --- strong stubs (not yet reversed / base) ---------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes visible
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) {}
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimple(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return true; }
int32 StubGetVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 StubGetVehicleRef(void* vehicle) {
    ++g_vehicleRefCalls;
    g_vehicleRefArg = vehicle;
    return g_vehicleRef;
}
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() { ++g_fenceCalls; }
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_errorCalls;
    g_errorArgs[0] = expected;
    g_errorArgs[1] = actual;
}
} // extern "C"

namespace {
struct WrongTask : Task {
    WrongTask() : Task(nullptr, 1, 2) {}
    int32 GetTaskType() const override { return 999; }
};
} // namespace

int main() {
    // Ctor / dtor / Clone / GetTaskType.
    ResetFakes();
    Task* task = new Task(Vehicle(), 5, 3000);
    assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x80);
    assert(g_baseCtorCalls == 1);
    assert(g_baseCtorVehicle == g_vehicle.b);
    assert(g_baseCtorUtility == nullptr); // quirk: no utility
    assert(!g_baseCtorDriveAny);          // quirk: driveAnyCar off
    assert(g_baseRegisterCalls == 1);
    assert(task->m_pTargetVehicle == Vehicle());
    assert(task->m_pAnimCloseDoor == nullptr);
    assert(task->m_pUtility == nullptr);
    assert(task->m_passengerTimer.m_iStartTime == 0);
    assert(task->m_passengerTimer.m_iDuration == 0);
    assert(task->m_passengerTimer.m_bIsActive == 0);
    assert(task->m_passengerTimer.m_bIsStopped == 0);
    assert(task->m_bopStartTime == -1);
    assert(task->m_currHeadBop == 0.0f);
    assert(task->m_headBopDepth == 0.0f);
    assert(task->m_headBopBlend == 0.0f);
    assert(task->m_nUpsideDownCounter == 0);
    assert(task->m_broadcastStolenCarTimer.m_iStartTime == 0);
    assert(task->m_broadcastStolenCarTimer.m_iDuration == 0);
    assert(task->m_broadcastStolenCarTimer.m_bIsActive == 0);
    assert(task->m_broadcastStolenCarTimer.m_bIsStopped == 0);
    assert(!task->m_isHeadBopActive && !task->m_isArmBopActive);
    assert(!task->m_bDriveAnyCar && task->m_bFirstTime);
    assert(!task->m_bAddedPassengerAnim);
    assert(!task->m_bSetGettingInFlag);
    // Poison survives where the original never writes (quirk):
    // flag bits 6-7, bop fields, timer pads, tail padding.
    assert(Get<uint8>(task, 0x70) == 0x88);
    assert(Get<uint8>(task, 0x32) == 0xAB);
    assert(Get<uint8>(task, 0x38) == 0xAB); // m_currBopTime
    assert(Get<uint8>(task, 0x3C) == 0xAB); // m_bopPhase
    assert(Get<uint8>(task, 0x5C) == 0xAB); // m_armBopStartTime
    assert(Get<uint8>(task, 0x6E) == 0xAB);
    assert(Get<uint8>(task, 0x71) == 0xAB);
    assert(Get<uint8>(task, 0x7C) == 0xAB);
    assert(ActionOf(task) == 5 && task->m_iTime == 3000);
    assert(task->GetTaskType() == 723);

    Task* clone = static_cast<Task*>(task->Clone());
    assert(g_allocSizes.size() == 2 && g_allocSizes[1] == 0x80);
    assert(clone->m_pTargetVehicle == Vehicle());
    assert(ActionOf(clone) == 5 && clone->m_iTime == 3000);
    assert(g_baseCtorCalls == 2 && g_baseRegisterCalls == 2);
    delete clone;
    assert(g_baseDtorCalls == 1 && g_baseCleanupCalls == 1);
    delete task;
    assert(g_baseDtorCalls == 2 && g_baseCleanupCalls == 2);

    // Null vehicle: no register/cleanup.
    ResetFakes();
    Task* nullTask = new Task(nullptr, -7, -1);
    assert(g_baseRegisterCalls == 0);
    assert(ActionOf(nullTask) == -7 && nullTask->m_iTime == -1);
    delete nullTask;
    assert(g_baseCleanupCalls == 0);

    // MakeAbortable: base true clears temp action, stamps now
    // (not now+m_iTime, quirk), keeps m_iAction (quirk).
    ResetFakes();
    SetTemp(9, 4242);
    task = new Task(Vehicle(), 5, 3000);
    g_baseAbortResult = true;
    const CEvent* event =
        reinterpret_cast<const CEvent*>(g_ped.b);
    assert(task->MakeAbortable(Ped(), 3, event));
    assert(g_baseAbortCalls == 1 && g_baseAbortPed == g_ped.b);
    assert(g_baseAbortPriority == 3 && g_baseAbortEvent == event);
    assert(TempAction() == 0 && TempFinish() == 100000);
    assert(ActionOf(task) == 5);
    // Base false: temp action untouched.
    SetTemp(9, 4242);
    g_baseAbortResult = false;
    assert(!task->MakeAbortable(Ped(), 0, nullptr));
    assert(TempAction() == 9 && TempFinish() == 4242);
    delete task;
    // Base true but no vehicle: still returns true.
    ResetFakes();
    task = new Task(nullptr, 5, 3000);
    g_baseAbortResult = true;
    assert(task->MakeAbortable(Ped(), 0, nullptr));
    delete task;

    // ProcessPed, base finished: clear + stamp now, return true.
    ResetFakes();
    SetTemp(9, 4242);
    task = new Task(Vehicle(), 5, 3000);
    g_baseProcessResult = true;
    assert(task->ProcessPed(Ped()));
    assert(g_baseProcessCalls == 1);
    assert(g_baseProcessSelf == task);
    assert(g_baseProcessPed == g_ped.b);
    assert(g_registerCalls == 0); // vehicle already set
    assert(TempAction() == 0 && TempFinish() == 100000);
    assert(ActionOf(task) == 5); // not fired, not cleared
    delete task;

    // ProcessPed, base finished but vehicle gone by then:
    // returns false, temp action untouched (quirk).
    ResetFakes();
    SetTemp(9, 4242);
    task = new Task(Vehicle(), 5, 3000);
    g_baseProcessResult = true;
    g_baseProcessClearsVehicle = true;
    assert(!task->ProcessPed(Ped()));
    assert(TempAction() == 9 && TempFinish() == 4242);
    delete task;

    // ProcessPed, base not finished, pending action: byte
    // truncation, finish=now+m_iTime, action cleared, time
    // kept, return false; then action 0 gates on TempAction.
    ResetFakes();
    SetTemp(0, 0);
    task = new Task(Vehicle(), 0x123, 3000);
    g_baseProcessResult = false;
    assert(!task->ProcessPed(Ped()));
    assert(TempAction() == 0x23); // truncated (quirk)
    assert(TempFinish() == 103000);
    assert(ActionOf(task) == 0 && task->m_iTime == 3000);
    assert(!task->ProcessPed(Ped())); // TempAction still set
    assert(TempFinish() == 103000);   // not re-stamped
    SetTemp(0, 103000);
    assert(task->ProcessPed(Ped())); // TempAction expired/clear
    delete task;

    // Negative action truncates to 0xFF; negative time wraps
    // into the past.
    ResetFakes();
    task = new Task(Vehicle(), -1, -5000);
    g_baseProcessResult = false;
    assert(!task->ProcessPed(Ped()));
    assert(TempAction() == 0xFF && TempFinish() == 95000);
    delete task;

    // ProcessPed adopts the ped's vehicle when none is set.
    ResetFakes();
    Put<void*>(g_ped.b, 0x708, g_vehicle.b);
    SetTemp(9, 4242);
    task = new Task(nullptr, 5, 3000);
    g_baseProcessResult = true;
    assert(task->ProcessPed(Ped()));
    assert(task->m_pTargetVehicle == Vehicle());
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_vehicle.b);
    assert(g_registerRef ==
           reinterpret_cast<void**>(&task->m_pTargetVehicle));
    assert(TempAction() == 0 && TempFinish() == 100000);
    delete task;

    // No vehicle anywhere: base still runs, returns false in
    // both base outcomes, nothing registered.
    ResetFakes();
    task = new Task(nullptr, 5, 3000);
    g_baseProcessResult = false;
    assert(!task->ProcessPed(Ped()));
    g_baseProcessResult = true;
    assert(!task->ProcessPed(Ped()));
    assert(g_baseProcessCalls == 2 && g_registerCalls == 0);
    assert(ActionOf(task) == 5); // never fired without vehicle
    delete task;

    // Serialize: type, vehicle ref, action, time.
    ResetFakes();
    useDataFence = 0;
    task = new Task(Vehicle(), 5, 3000);
    task->Serialize();
    assert(g_saved.size() == 16);
    assert(SavedAt<int32>(0) == 723);
    assert(SavedAt<int32>(4) == 77);
    assert(SavedAt<int32>(8) == 5);
    assert(SavedAt<int32>(12) == 3000);
    assert(g_vehicleRefCalls == 1);
    assert(g_vehicleRefArg == g_vehicle.b);
    assert(g_fenceCalls == 0 && g_errorCalls == 0);
    delete task;

    // Serialize null vehicle + fence: ref helper still called
    // with nullptr, no -1 substitution (quirk).
    ResetFakes();
    useDataFence = 1;
    task = new Task(nullptr, -2, -3);
    task->Serialize();
    assert(g_saved.size() == 16);
    assert(SavedAt<int32>(0) == 723);
    assert(SavedAt<int32>(4) == 77); // stub value, not -1
    assert(SavedAt<int32>(8) == -2);
    assert(SavedAt<int32>(12) == -3);
    assert(g_vehicleRefCalls == 1 && g_vehicleRefArg == nullptr);
    assert(g_fenceCalls == 4);
    delete task;
    useDataFence = 0;

    // Serialize wrong type: only the type is written.
    ResetFakes();
    WrongTask wrong;
    wrong.Serialize();
    assert(g_saved.size() == 4);
    assert(SavedAt<int32>(0) == 999);
    assert(g_errorCalls == 1 && g_errorArgs[0] == 723 &&
           g_errorArgs[1] == 999);
    assert(g_vehicleRefCalls == 0);

    // CreateTask: ref, action, time.
    ResetFakes();
    PushLoad<int32>(42);
    PushLoad<int32>(7);
    PushLoad<int32>(8000);
    Task* created = static_cast<Task*>(Task::CreateTask());
    assert(g_getVehicleCalls == 1 && g_getVehicleArg == 42);
    assert(created->m_pTargetVehicle == Vehicle());
    assert(ActionOf(created) == 7 && created->m_iTime == 8000);
    assert(g_baseRegisterCalls == 1);
    delete created;

    // CreateTask null ref + data fence load path.
    ResetFakes();
    useDataFence = 1;
    PushLoad<uint16>(0xBEEF);
    PushLoad<int32>(-1);
    PushLoad<uint16>(0xBEEF);
    PushLoad<int32>(3);
    PushLoad<uint16>(0xBEEF);
    PushLoad<int32>(4000);
    created = static_cast<Task*>(Task::CreateTask());
    assert(g_getVehicleCalls == 0);
    assert(created->m_pTargetVehicle == nullptr);
    assert(ActionOf(created) == 3 && created->m_iTime == 4000);
    assert(g_baseRegisterCalls == 0);
    delete created;
    useDataFence = 0;

    std::printf("test_task_simple_car_set_temp_action: OK\n");
    return 0;
}
