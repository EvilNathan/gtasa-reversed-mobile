// Host tests for CTaskSimpleCarDriveTimed
// (source/game/Task/TaskSimpleCarDriveTimed.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the out-of-line
// definition), the not-yet-reversed CTask/CTaskSimple base
// (weak inert stubs in tests/collision_stubs.cpp) and the
// remaining externals are strong and live only here. The
// weak CTaskSimpleCarDrive ctor/dtor/ProcessPed stubs
// replicate the reversed base field init/cleanup (the
// original derived ctor/dtor inline those bodies) so
// ctor/dtor behaviour is pinned. No libc/libm/std::/global
// new/delete stubs; the base class typeinfo is provided
// like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG // asserts carry side effects; suite builds Release
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleCarDriveTimed.h"

using Task = CTaskSimpleCarDriveTimed;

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
int32 TimeOf(const Task* task) {
    return Get<int32>(task, 0x74); // m_iTime, base tail pad
}

std::vector<std::size_t> g_allocSizes;
int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
void* g_baseCtorVehicle = nullptr;
void* g_baseCtorUtility = nullptr;
bool g_baseCtorDriveAny = true;
int g_baseRegisterCalls = 0; // simulated inside base ctor stub
int g_baseCleanupCalls = 0;  // simulated inside base dtor stub
bool g_baseProcessResult = false;
int g_baseProcessCalls = 0;
void* g_baseProcessSelf = nullptr;
void* g_baseProcessPed = nullptr;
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
    g_baseProcessResult = false;
    g_baseProcessCalls = 0;
    g_baseProcessSelf = g_baseProcessPed = nullptr;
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
__attribute__((weak)) bool StubCarDriveAbort(void*, void*,
                                             int32, const void*)
    asm("_ZN19CTaskSimpleCarDrive13MakeAbortableEP4CPedi"
        "PK6CEvent");
__attribute__((weak)) bool StubCarDriveAbort(void*, void*,
                                             int32, const void*) {
    return false;
}
__attribute__((weak)) bool StubCarDriveProcess(void* self,
                                               void* ped)
    asm("_ZN19CTaskSimpleCarDrive10ProcessPedEP4CPed");
__attribute__((weak)) bool StubCarDriveProcess(void* self,
                                               void* ped) {
    ++g_baseProcessCalls;
    g_baseProcessSelf = self;
    g_baseProcessPed = ped;
    return g_baseProcessResult;
}
__attribute__((weak)) bool StubCarDriveSetPedPosition(void*,
                                                       void*)
    asm("_ZN19CTaskSimpleCarDrive14SetPedPositionEP4CPed");
__attribute__((weak)) bool StubCarDriveSetPedPosition(void*,
                                                       void*) {
    return false;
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
    WrongTask() : Task(nullptr, 2) {}
    int32 GetTaskType() const override { return 999; }
};
} // namespace

int main() {
    // Ctor / dtor / Clone / GetTaskType.
    ResetFakes();
    timeData = 100000;
    Task* task = new Task(Vehicle(), 3000);
    assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x88);
    assert(g_baseCtorCalls == 1);
    assert(g_baseCtorVehicle == g_vehicle.b);
    assert(g_baseCtorUtility == nullptr); // quirk: no utility
    assert(!g_baseCtorDriveAny);          // quirk: driveAnyCar off
    assert(g_baseRegisterCalls == 1);
    assert(task->m_pTargetVehicle == Vehicle());
    assert(task->m_pAnimCloseDoor == nullptr);
    assert(task->m_pUtility == nullptr);
    assert(task->m_bopStartTime == -1);
    assert(!task->m_isHeadBopActive && !task->m_isArmBopActive);
    assert(!task->m_bDriveAnyCar && task->m_bFirstTime);
    assert(TimeOf(task) == 3000);
    assert(task->m_timer.m_iStartTime == 0);
    assert(task->m_timer.m_iDuration == 0);
    assert(task->m_timer.m_bIsActive == 0);
    assert(task->m_timer.m_bIsStopped == 0);
    // Poison survives where the original never writes (quirk):
    // flag bits 6-7, bop fields, timer pad/tail bytes 0x82..0x87.
    assert(Get<uint8>(task, 0x70) == 0x88);
    assert(Get<uint8>(task, 0x38) == 0xAB); // m_currBopTime
    assert(Get<uint8>(task, 0x71) == 0xAB);
    assert(Get<uint8>(task, 0x82) == 0xAB);
    assert(Get<uint8>(task, 0x87) == 0xAB);
    assert(task->GetTaskType() == 719);

    // Clone: vehicle + m_iTime only; timer and base state
    // reset even after the timer ran (quirk).
    task->m_timer.m_iStartTime = 100000;
    task->m_timer.m_iDuration = 3000;
    task->m_timer.m_bIsActive = 1;
    Task* clone = static_cast<Task*>(task->Clone());
    assert(g_allocSizes.size() == 2 && g_allocSizes[1] == 0x88);
    assert(clone->m_pTargetVehicle == Vehicle());
    assert(TimeOf(clone) == 3000);
    assert(clone->m_timer.m_iStartTime == 0);
    assert(clone->m_timer.m_iDuration == 0);
    assert(clone->m_timer.m_bIsActive == 0);
    assert(clone->m_timer.m_bIsStopped == 0);
    assert(g_baseCtorCalls == 2 && g_baseRegisterCalls == 2);
    delete clone;
    assert(g_baseDtorCalls == 1 && g_baseCleanupCalls == 1);
    delete task;
    assert(g_baseDtorCalls == 2 && g_baseCleanupCalls == 2);

    // Null vehicle: no register/cleanup.
    ResetFakes();
    Task* nullTask = new Task(nullptr, -1);
    assert(g_baseRegisterCalls == 0);
    assert(TimeOf(nullTask) == -1);
    delete nullTask;
    assert(g_baseCleanupCalls == 0);

    // ProcessPed: first call starts the timer and delegates;
    // expiry at start+duration returns true, base not called.
    ResetFakes();
    timeData = 100000;
    task = new Task(Vehicle(), 3000);
    g_baseProcessResult = false;
    assert(!task->ProcessPed(Ped()));
    assert(g_baseProcessCalls == 1);
    assert(g_baseProcessSelf == task);
    assert(g_baseProcessPed == g_ped.b);
    assert(task->m_timer.m_bIsActive == 1);
    assert(task->m_timer.m_bIsStopped == 0);
    assert(task->m_timer.m_iStartTime == 100000);
    assert(task->m_timer.m_iDuration == 3000);
    timeData = 102999;
    g_baseProcessResult = true; // base result passes through
    assert(task->ProcessPed(Ped()));
    assert(g_baseProcessCalls == 2);
    timeData = 103000; // start+duration <= now: expired
    assert(task->ProcessPed(Ped()));
    assert(g_baseProcessCalls == 2); // base not called
    delete task;

    // Stopped active timer resumes: start=now, full duration.
    ResetFakes();
    timeData = 200000;
    task = new Task(Vehicle(), 3000);
    task->m_timer.m_iStartTime = 100000;
    task->m_timer.m_iDuration = 3000;
    task->m_timer.m_bIsActive = 1;
    task->m_timer.m_bIsStopped = 1;
    g_baseProcessResult = false;
    assert(!task->ProcessPed(Ped()));
    assert(task->m_timer.m_bIsStopped == 0);
    assert(task->m_timer.m_iStartTime == 200000);
    assert(task->m_timer.m_iDuration == 3000);
    assert(g_baseProcessCalls == 1);
    delete task;

    // Inactive but stopped (quirk): Start does not clear the
    // stopped flag, so the fresh timer immediately resumes.
    ResetFakes();
    timeData = 200000;
    task = new Task(Vehicle(), 3000);
    task->m_timer.m_bIsStopped = 1;
    g_baseProcessResult = false;
    assert(!task->ProcessPed(Ped()));
    assert(task->m_timer.m_bIsActive == 1);
    assert(task->m_timer.m_bIsStopped == 0);
    assert(task->m_timer.m_iStartTime == 200000);
    assert(task->m_timer.m_iDuration == 3000);
    assert(g_baseProcessCalls == 1);
    delete task;

    // Zero/negative budget expires on the first call.
    ResetFakes();
    timeData = 100000;
    task = new Task(Vehicle(), 0);
    assert(task->ProcessPed(Ped()));
    assert(g_baseProcessCalls == 0);
    assert(task->m_timer.m_bIsActive == 1);
    delete task;
    task = new Task(Vehicle(), -1);
    assert(task->ProcessPed(Ped()));
    assert(g_baseProcessCalls == 0);
    delete task;

    // Unsigned wraparound: start+duration wraps past 2^32.
    ResetFakes();
    task = new Task(Vehicle(), 0x20);
    task->m_timer.m_iStartTime = static_cast<int32>(0xFFFFFFF0u);
    task->m_timer.m_iDuration = 0x20;
    task->m_timer.m_bIsActive = 1;
    timeData = 0x05; // wrapped expiry 0x10 still ahead
    g_baseProcessResult = false;
    assert(!task->ProcessPed(Ped()));
    assert(g_baseProcessCalls == 1);
    timeData = 0x10;
    assert(task->ProcessPed(Ped()));
    assert(g_baseProcessCalls == 1);
    delete task;

    // Serialize: type, vehicle ref, m_iTime (timer not saved).
    ResetFakes();
    useDataFence = 0;
    task = new Task(Vehicle(), 3000);
    task->Serialize();
    assert(g_saved.size() == 12);
    assert(SavedAt<int32>(0) == 719);
    assert(SavedAt<int32>(4) == 77);
    assert(SavedAt<int32>(8) == 3000);
    assert(g_vehicleRefCalls == 1);
    assert(g_vehicleRefArg == g_vehicle.b);
    assert(g_fenceCalls == 0 && g_errorCalls == 0);
    delete task;

    // Serialize null vehicle + fence: -1 saved, ref helper
    // not called (quirk vs the SetTempAction sibling).
    ResetFakes();
    useDataFence = 1;
    task = new Task(nullptr, -3);
    task->Serialize();
    assert(g_saved.size() == 12);
    assert(SavedAt<int32>(0) == 719);
    assert(SavedAt<int32>(4) == -1);
    assert(SavedAt<int32>(8) == -3);
    assert(g_vehicleRefCalls == 0);
    assert(g_fenceCalls == 3);
    delete task;
    useDataFence = 0;

    // Serialize wrong type: only the type is written.
    ResetFakes();
    WrongTask wrong;
    wrong.Serialize();
    assert(g_saved.size() == 4);
    assert(SavedAt<int32>(0) == 999);
    assert(g_errorCalls == 1 && g_errorArgs[0] == 719 &&
           g_errorArgs[1] == 999);
    assert(g_vehicleRefCalls == 0);

    // CreateTask: vehicle ref, then m_iTime.
    ResetFakes();
    PushLoad<int32>(42);
    PushLoad<int32>(8000);
    Task* created = static_cast<Task*>(Task::CreateTask());
    assert(g_getVehicleCalls == 1 && g_getVehicleArg == 42);
    assert(created->m_pTargetVehicle == Vehicle());
    assert(TimeOf(created) == 8000);
    assert(created->m_timer.m_bIsActive == 0);
    assert(g_baseRegisterCalls == 1);
    delete created;

    // CreateTask null ref + data fence load path.
    ResetFakes();
    useDataFence = 1;
    PushLoad<uint16>(0xBEEF);
    PushLoad<int32>(-1);
    PushLoad<uint16>(0xBEEF);
    PushLoad<int32>(4000);
    created = static_cast<Task*>(Task::CreateTask());
    assert(g_getVehicleCalls == 0);
    assert(created->m_pTargetVehicle == nullptr);
    assert(TimeOf(created) == 4000);
    assert(g_baseRegisterCalls == 0);
    delete created;
    useDataFence = 0;

    std::printf("test_task_simple_car_drive_timed: OK\n");
    return 0;
}
