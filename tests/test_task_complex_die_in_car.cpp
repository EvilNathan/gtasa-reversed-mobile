// Host tests for CTaskComplexDieInCar
// (source/game/Task/TaskComplexDieInCar.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front), the rest are strong
// and live only here. No libc/libm/std:: stubs (malloc/free
// are the real ones); inline subtask vtables are weak
// externs in the .cpp and stay null here, so those vtable
// pointers read as 0x10. Reversed != verified: these tests
// pin the behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexDieInCar.h"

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

Raw g_ped, g_vehicle, g_sub, g_intel, g_event, g_clone;
Raw g_driver, g_pass1, g_pass2;
Raw g_driverIntel, g_pass1Intel, g_pass2Intel;
void* g_subVtable[16];
void* g_vehicleVtable[64];
void* g_eventVtable[16];
int g_subType = 709;
bool g_subAbort = true;
int g_subAbortCalls = 0;
uint8 g_stepOutByte = 0;
int g_stepOutCalls = 0;
int g_eventType = 9;
int g_cloneCalls = 0, g_cloneDtorCalls = 0;
uint8 g_cloneByteDAtAdd = 0xFF;

int32 FakeSubType(const void*) { return g_subType; }
bool FakeSubAbort(const void*, void*, int32, const void*) {
    ++g_subAbortCalls;
    return g_subAbort;
}
uint8 FakeStepOut(void* vehicle, bool arg) {
    assert(vehicle == g_vehicle.b && !arg);
    ++g_stepOutCalls;
    return g_stepOutByte;
}
int32 FakeEventType(const void*) { return g_eventType; }
void* FakeEventClone(const void* self) {
    assert(self == g_event.b);
    ++g_cloneCalls;
    Put<uint8>(g_clone.b, 0xD, 0xAB);
    Put<void*>(g_clone.b, 0, g_eventVtable);
    return g_clone.b;
}
void FakeEventDtor(void* self) {
    assert(self == g_clone.b);
    ++g_cloneDtorCalls;
}

std::vector<std::size_t> g_allocSizes;
int g_taskSimpleCtorCalls = 0, g_taskComplexCtorCalls = 0;
int g_pedStateCalls = 0;
int32 g_pedState = -1;
void* g_currentEvent = nullptr;
void* g_historyThis = nullptr;
std::vector<void*> g_addGroups;
int g_switchCalls = 0;
int32 g_appearance = 1;
bool g_isDriver = false;
int g_leaveCarCalls = 0, g_carDriveCalls = 0;
void* g_leaveCarVehicle = nullptr;
void* g_carDriveVehicle = nullptr;
int g_fenceCalls = 0, g_serializeErrors = 0;
std::vector<char> g_save;

using Task = CTaskComplexDieInCar;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
Task* MakeTask(int32 weapon = 22) {
    return new Task(static_cast<eWeaponType>(weapon));
}
void SetSub(Task* task) {
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
}
bool WeakVtable(const void* task) {
    return Get<void*>(task, 0) ==
           reinterpret_cast<void*>(std::size_t(0x10));
}
void ResetFakes() {
    for (Raw* r : {&g_ped, &g_vehicle, &g_sub, &g_intel,
                   &g_event, &g_clone, &g_driver, &g_pass1,
                   &g_pass2, &g_driverIntel, &g_pass1Intel,
                   &g_pass2Intel})
        std::memset(r->b, 0, sizeof(r->b));
    std::memset(g_subVtable, 0, sizeof(g_subVtable));
    std::memset(g_vehicleVtable, 0, sizeof(g_vehicleVtable));
    std::memset(g_eventVtable, 0, sizeof(g_eventVtable));
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    g_vehicleVtable[58] =
        reinterpret_cast<void*>(&FakeStepOut);
    g_eventVtable[1] = reinterpret_cast<void*>(&FakeEventDtor);
    g_eventVtable[2] = reinterpret_cast<void*>(&FakeEventType);
    g_eventVtable[5] =
        reinterpret_cast<void*>(&FakeEventClone);
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<void*>(g_vehicle.b, 0, g_vehicleVtable);
    Put<void*>(g_event.b, 0, g_eventVtable);
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    Put<void*>(g_ped.b, 0x708, g_vehicle.b);
    Put<void*>(g_driver.b, 0x538, g_driverIntel.b);
    Put<void*>(g_pass1.b, 0x538, g_pass1Intel.b);
    Put<void*>(g_pass2.b, 0x538, g_pass2Intel.b);
    g_subType = 709;
    g_subAbort = true;
    g_subAbortCalls = 0;
    g_stepOutByte = 0;
    g_stepOutCalls = 0;
    g_eventType = 9;
    g_cloneCalls = g_cloneDtorCalls = 0;
    g_cloneByteDAtAdd = 0xFF;
    g_allocSizes.clear();
    g_taskSimpleCtorCalls = g_taskComplexCtorCalls = 0;
    g_pedStateCalls = 0;
    g_pedState = -1;
    g_currentEvent = nullptr;
    g_historyThis = nullptr;
    g_addGroups.clear();
    g_switchCalls = 0;
    g_appearance = 1;
    g_isDriver = false;
    g_leaveCarCalls = g_carDriveCalls = 0;
    g_leaveCarVehicle = g_carDriveVehicle = nullptr;
    g_fenceCalls = g_serializeErrors = 0;
    g_save.clear();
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
__attribute__((weak)) void StubSetPedState(void*, int32)
    asm("_ZN4CPed11SetPedStateE9ePedState");
__attribute__((weak)) void StubSetPedState(void* ped,
                                           int32 state) {
    assert(ped == g_ped.b);
    ++g_pedStateCalls;
    g_pedState = state;
}
__attribute__((weak)) void* StubGetCurrentEvent(const void*)
    asm("_ZNK20CEventHandlerHistory15GetCurrentEventEv");
__attribute__((weak)) void*
StubGetCurrentEvent(const void* history) {
    g_historyThis = const_cast<void*>(history);
    return g_currentEvent;
}
__attribute__((weak)) void StubEventGroupAdd(void*, void*, bool)
    asm("_ZN11CEventGroup3AddER6CEventb");
__attribute__((weak)) void StubEventGroupAdd(void* group,
                                             void* event,
                                             bool persistent) {
    assert(event == g_clone.b && !persistent);
    g_cloneByteDAtAdd = Get<uint8>(event, 0xD);
    g_addGroups.push_back(group);
}
__attribute__((weak)) void StubSwitch(void*)
    asm("_ZN8CCarCtrl26SwitchVehicleToRealPhysicsEP8CVehicle");
__attribute__((weak)) void StubSwitch(void* vehicle) {
    assert(vehicle == g_vehicle.b);
    ++g_switchCalls;
}
__attribute__((weak)) int32 StubAppearance(const void*)
    asm("_ZNK8CVehicle20GetVehicleAppearanceEv");
__attribute__((weak)) int32 StubAppearance(const void* vehicle) {
    assert(vehicle == g_vehicle.b);
    return g_appearance;
}
__attribute__((weak)) bool StubIsDriver(const void*, const void*)
    asm("_ZNK8CVehicle8IsDriverEPK4CPed");
__attribute__((weak)) bool StubIsDriver(const void* vehicle,
                                        const void* ped) {
    assert(vehicle == g_vehicle.b && ped == g_ped.b);
    return g_isDriver;
}
__attribute__((weak)) void StubLeaveCar(void*, void*, int32,
                                        int32, bool, bool)
    asm("_ZN20CTaskComplexLeaveCarC2EP8CVehicleiibb");
__attribute__((weak)) void StubLeaveCar(void*, void* vehicle,
                                        int32 door, int32 delay,
                                        bool sensible, bool force) {
    ++g_leaveCarCalls;
    g_leaveCarVehicle = vehicle;
    assert(door == 0 && delay == 0 && !sensible && force);
}
__attribute__((weak)) void StubCarDrive(void*, void*, void*, bool)
    asm("_ZN19CTaskSimpleCarDriveC1EP8CVehicleP28CTaskUtilityLineUpPedWithCarb");
__attribute__((weak)) void StubCarDrive(void*, void* vehicle,
                                        void* lineUp, bool arg) {
    ++g_carDriveCalls;
    g_carDriveVehicle = vehicle;
    assert(lineUp == nullptr && !arg);
}
__attribute__((weak)) void StubSave(void*, int32)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
} // extern "C"

// --- strong stubs (not yet reversed) ----------------------------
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
void StubTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    ++g_taskComplexCtorCalls;
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubTaskComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubTaskComplexDtor(void*) {}
void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*) asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    ++g_taskSimpleCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
void StubFence() asm("_Z12AddDataFencev");
void StubFence() { ++g_fenceCalls; }
void StubSerializeError(int32, int32)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    assert(expected == 215 && actual != 215);
    ++g_serializeErrors;
}
} // extern "C"

int main() {
    // Ctor / Clone / GetTaskType; pad bytes stay poisoned.
    ResetFakes();
    timerNow = 12345;
    {
        Task* task = MakeTask(51);
        assert(task->GetTaskType() == 215);
        assert(task->m_eMeansOfDeath == 51);
        assert(task->m_nStartTime == 0 && task->m_nDuration == 0);
        assert(task->m_bTimerArmed == 0);
        assert(task->m_bRestartTimer == 0);
        assert(Get<uint8>(task, 0x26) == 0xAB);
        assert(Get<uint8>(task, 0x27) == 0xAB);
        task->m_nStartTime = 999;
        task->m_bTimerArmed = 1;
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_eMeansOfDeath == 51);
        assert(clone->m_nStartTime == 0); // not copied
        assert(clone->m_bTimerArmed == 0);
        delete clone;
        delete task;
    }

    // MakeAbortable: only priorities 1/2 delegate.
    ResetFakes();
    {
        Task* task = MakeTask();
        SetSub(task);
        for (int32 p : {0, 3, -1})
            assert(!task->MakeAbortable(Ped(), p, nullptr));
        assert(g_subAbortCalls == 0);
        assert(task->MakeAbortable(Ped(), 1, nullptr));
        g_subAbort = false;
        assert(!task->MakeAbortable(Ped(), 2, nullptr));
        assert(g_subAbortCalls == 2);
        delete task;
    }

    // PreparePedVehicleForPedDeath, both status branches.
    ResetFakes();
    timerNow = 10000;
    {
        Task* task = MakeTask();
        Put<uint8>(g_vehicle.b, 0x5A, 0x12); // &0xF8 == 0x10
        Put<uint8>(g_vehicle.b, 0x500, 77);
        task->PreparePedVehicleForPedDeath(Vehicle());
        assert(g_switchCalls == 1);
        assert(Get<uint8>(g_vehicle.b, 0x500) == 0);
        assert(Get<uint16>(g_vehicle.b, 0x4EA) == 0x600);
        assert(Get<uint32>(g_vehicle.b, 0x4EC) == 12000);
        Put<uint8>(g_vehicle.b, 0x5A, 0x0A); // status 1
        task->PreparePedVehicleForPedDeath(Vehicle());
        assert(g_switchCalls == 1); // not again
        delete task;
    }

    // CreateSubTask: 214 / 705 / 709 / finished / unknown.
    ResetFakes();
    {
        Task* task = MakeTask();
        g_isDriver = true;
        CTask* sub = task->CreateSubTask(214, Ped());
        assert(g_allocSizes.back() == 0x38 && WeakVtable(sub));
        assert(Get<int32>(sub, 0x10) == 0);
        assert(Get<int32>(sub, 0x14) == 187);
        assert(Get<uint64>(sub, 0x18) == 0);
        assert(Get<int32>(sub, 0x20) == 0);
        assert(Get<float>(sub, 0x24) == 4.0f);
        assert(Get<int32>(sub, 0x28) == 0);
        assert(Get<uint8>(sub, 0x2C) == 0xA8); // 0xAB & 0xFC
        assert(Get<void*>(sub, 0x30) == nullptr);
        std::free(sub);
        g_isDriver = false;
        sub = task->CreateSubTask(214, Ped());
        assert(Get<int32>(sub, 0x14) == 188);
        std::free(sub);

        sub = task->CreateSubTask(705, Ped());
        assert(g_allocSizes.back() == 0x50 && WeakVtable(sub));
        assert(g_leaveCarCalls == 1);
        assert(g_leaveCarVehicle == g_vehicle.b);
        assert(Get<uint8>(sub, 0x2A) == 1);
        std::free(sub);

        sub = task->CreateSubTask(709, Ped());
        assert(g_allocSizes.back() == 0x78);
        assert(g_carDriveCalls == 1);
        assert(g_carDriveVehicle == g_vehicle.b);
        std::free(sub);

        assert(task->CreateSubTask(1302, Ped()) == nullptr);
        assert(task->CreateSubTask(999, Ped()) == nullptr);
        delete task;
    }

    // CreateFirstSubTask: event 9 forwarded to driver and
    // passengers (self/null skipped), then 709 path arms the
    // timer and prepares the vehicle.
    ResetFakes();
    timerNow = 5000;
    {
        Task* task = MakeTask(22);
        g_currentEvent = g_event.b;
        Put<void*>(g_vehicle.b, 0x5A0, g_driver.b);
        Put<void*>(g_vehicle.b, 0x5A8, g_pass1.b);
        Put<void*>(g_vehicle.b, 0x5B0, g_ped.b); // self, skip
        Put<void*>(g_vehicle.b, 0x5B8, g_pass2.b);
        Put<uint8>(g_vehicle.b, 0x5EC, 3);
        Put<int32>(g_vehicle.b, 0x738, 0);
        g_appearance = 1;
        // Driver is not the dying ped here, so 214 results;
        // forwarding is what this block pins.
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(g_pedStateCalls == 1 && g_pedState == 54);
        assert(g_historyThis ==
               static_cast<char*>(g_intel.b) + 0x70);
        assert(g_cloneCalls == 3 && g_cloneDtorCalls == 3);
        assert(g_cloneByteDAtAdd == 0);
        assert(g_addGroups.size() == 3);
        assert(g_addGroups[0] ==
               static_cast<char*>(g_driverIntel.b) + 0xC8);
        assert(g_addGroups[1] ==
               static_cast<char*>(g_pass1Intel.b) + 0xC8);
        assert(g_addGroups[2] ==
               static_cast<char*>(g_pass2Intel.b) + 0xC8);
        assert(g_allocSizes.back() == 0x38); // 214
        std::free(sub);
        delete task;
    }
    // No event / wrong type: no forwarding. Driver == ped and
    // appearance 1: 709 with timer armed.
    for (int mode = 0; mode < 2; ++mode) {
        ResetFakes();
        timerNow = 7000;
        Task* task = MakeTask(22);
        g_currentEvent = mode == 0 ? nullptr : g_event.b;
        g_eventType = 8;
        Put<void*>(g_vehicle.b, 0x5A0, g_ped.b);
        Put<uint8>(g_vehicle.b, 0x5A, 0x12);
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(g_cloneCalls == 0);
        assert(g_allocSizes.back() == 0x78); // 709
        assert(g_switchCalls == 1);
        assert(task->m_nStartTime == 7000);
        assert(task->m_nDuration == 2000);
        assert(task->m_bTimerArmed == 1);
        assert(Get<uint32>(g_vehicle.b, 0x4EC) == 9000);
        std::free(sub);
        delete task;
    }
    // 214 shortcuts: bForceDieInCar, weapon 51, vehicle
    // type 3/4 — none consults CanPedStepOutCar.
    for (int mode = 0; mode < 4; ++mode) {
        ResetFakes();
        Task* task = MakeTask(mode == 1 ? 51 : 22);
        if (mode == 0)
            Put<uint8>(g_ped.b, 0x590, 0x80);
        if (mode >= 2)
            Put<int32>(g_vehicle.b, 0x738, mode + 1); // 3, 4
        g_stepOutByte = 1;
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(g_allocSizes.back() == 0x38);
        assert(g_stepOutCalls == 0);
        std::free(sub);
        delete task;
    }
    // Step-out possible: 705 (bit0 only; 0xFE is false).
    ResetFakes();
    {
        Task* task = MakeTask(22);
        g_stepOutByte = 0xFF;
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(g_allocSizes.back() == 0x50);
        std::free(sub);
        g_stepOutByte = 0xFE;
        g_appearance = 2; // not a car: falls through to 214
        Put<void*>(g_vehicle.b, 0x5A0, g_ped.b);
        sub = task->CreateFirstSubTask(Ped());
        assert(g_allocSizes.back() == 0x38);
        std::free(sub);
        delete task;
    }

    // ControlSubTask.
    ResetFakes();
    {
        Task* task = MakeTask();
        SetSub(task);
        g_subType = 214;
        assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
        g_subType = 709;
        assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
        task->m_bTimerArmed = 1;
        task->m_nStartTime = 1000;
        task->m_nDuration = 2000;
        timerNow = 2999;
        assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
        // Restart byte: clears itself and re-arms from now.
        task->m_bRestartTimer = 1;
        timerNow = 100000;
        assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
        assert(task->m_bRestartTimer == 0);
        assert(task->m_nStartTime == 100000);
        // Expired, CharCreatedBy 2: 705 without step-out check.
        timerNow = 102000;
        Put<uint8>(g_ped.b, 0x548, 2);
        CTask* sub = task->ControlSubTask(Ped());
        assert(g_allocSizes.back() == 0x50);
        assert(g_stepOutCalls == 0);
        std::free(sub);
        // Expired, created by other, can step out: 705.
        Put<uint8>(g_ped.b, 0x548, 1);
        g_stepOutByte = 1;
        sub = task->ControlSubTask(Ped());
        assert(g_allocSizes.back() == 0x50);
        std::free(sub);
        // Expired, cannot step out: 214.
        g_stepOutByte = 0;
        sub = task->ControlSubTask(Ped());
        assert(g_allocSizes.back() == 0x38);
        std::free(sub);
        // Unsigned deadline: a negative duration is a huge
        // unsigned span, so it has not expired (a signed
        // compare would say it has).
        task->m_nStartTime = 1000;
        task->m_nDuration = -2000;
        timerNow = 5000;
        assert(task->ControlSubTask(Ped()) == task->m_pSubTask);
        delete task;
    }

    // CreateNextSubTask.
    ResetFakes();
    {
        Task* task = MakeTask();
        SetSub(task);
        g_subType = 214;
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        g_subType = 709;
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        g_subType = 705;
        Put<void*>(g_ped.b, 0x708, nullptr);
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        Put<void*>(g_ped.b, 0x708, g_vehicle.b);
        Put<uint8>(g_ped.b, 0x585, 0); // out of vehicle
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        Put<uint8>(g_ped.b, 0x585, 1); // still in vehicle
        CTask* sub = task->CreateNextSubTask(Ped());
        assert(sub != nullptr && g_allocSizes.back() == 0x38);
        std::free(sub);
        delete task;
    }

    // Serialize: type + weapon only, fence honoured.
    ResetFakes();
    {
        Task* task = MakeTask(38);
        task->m_nStartTime = 4242; // never saved
        useDataFence = 1;
        task->Serialize();
        assert(g_fenceCalls == 2);
        assert(g_save.size() == 8);
        assert(Get<int32>(g_save.data(), 0) == 215);
        assert(Get<int32>(g_save.data(), 4) == 38);
        assert(g_serializeErrors == 0);
        useDataFence = 0;
        delete task;
    }

    std::printf("test_task_complex_die_in_car: OK\n");
    return 0;
}
