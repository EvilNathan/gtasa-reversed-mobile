// Host tests for CTaskSimpleCarWaitToSlowDown
// (source/game/Task/TaskSimpleCarWaitToSlowDown.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the out-of-line definition), the rest are strong and live
// only here (base CTaskSimple/CTask stubs must beat the weak
// inert ones in tests/collision_stubs.cpp). No libc/libm/
// std:: stubs and no vtable/typeinfo stub for the class
// under test; the base-class typeinfo is provided like the
// other task tests. Reversed != verified: these tests pin
// the behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskSimpleCarWaitToSlowDown.h"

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

Raw g_vehicle, g_ped, g_driver, g_event;
void* g_vehicleVTable[0x40];
void* g_eventVTable[0x10];
std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0;
int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerVehicle = nullptr;
void** g_registerRef = nullptr;
void* g_cleanupVehicle = nullptr;
int g_isPlayerCalls = 0;
const void* g_isPlayerPed = nullptr;
uint8 g_isPlayerResult = 0;
int g_setPosInCarCalls = 0;
void* g_setPosInCarPed = nullptr;
int g_stepOutCalls = 0, g_jumpOutCalls = 0;
void* g_stepOutVehicle = nullptr;
bool g_stepOutArg = true;
void* g_jumpOutVehicle = nullptr;
void* g_jumpOutPed = nullptr;
uint8 g_stepOutResult = 0, g_jumpOutResult = 0;
int g_eventTypeCalls = 0;
int32 g_eventType = 9;

uint8 FakeStepOut(void* vehicle, bool arg) {
    ++g_stepOutCalls;
    g_stepOutVehicle = vehicle;
    g_stepOutArg = arg;
    return g_stepOutResult;
}
uint8 FakeJumpOut(void* vehicle, void* ped) {
    ++g_jumpOutCalls;
    g_jumpOutVehicle = vehicle;
    g_jumpOutPed = ped;
    return g_jumpOutResult;
}
int32 FakeEventType(const void*) {
    ++g_eventTypeCalls;
    return g_eventType;
}

void ResetFakes() {
    for (Raw* r : {&g_vehicle, &g_ped, &g_driver, &g_event})
        std::memset(r->b, 0, sizeof(r->b));
    std::memset(g_vehicleVTable, 0, sizeof(g_vehicleVTable));
    g_vehicleVTable[0x1D0 / 8] =
        reinterpret_cast<void*>(&FakeStepOut);
    g_vehicleVTable[0x1D8 / 8] =
        reinterpret_cast<void*>(&FakeJumpOut);
    Put<void*>(g_vehicle.b, 0, g_vehicleVTable);
    std::memset(g_eventVTable, 0, sizeof(g_eventVTable));
    g_eventVTable[0x10 / 8] =
        reinterpret_cast<void*>(&FakeEventType);
    Put<void*>(g_event.b, 0, g_eventVTable);
    g_allocSizes.clear();
    g_deleteCalls = 0;
    g_baseCtorCalls = g_baseDtorCalls = 0;
    g_registerCalls = g_cleanupCalls = 0;
    g_registerVehicle = g_cleanupVehicle = nullptr;
    g_registerRef = nullptr;
    g_isPlayerCalls = 0;
    g_isPlayerPed = nullptr;
    g_isPlayerResult = 0;
    g_setPosInCarCalls = 0;
    g_setPosInCarPed = nullptr;
    g_stepOutCalls = g_jumpOutCalls = 0;
    g_stepOutVehicle = g_jumpOutVehicle = nullptr;
    g_stepOutArg = true;
    g_jumpOutPed = nullptr;
    g_stepOutResult = g_jumpOutResult = 0;
    g_eventTypeCalls = 0;
    g_eventType = 9;
}
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
const CEvent* Event() {
    return reinterpret_cast<const CEvent*>(g_event.b);
}
using Self = CTaskSimpleCarWaitToSlowDown;
} // namespace

extern "C" {
// Strong: base not reversed yet, weak inert stubs exist in
// tests/collision_stubs.cpp.
void FakeBaseCtor(void*) asm("_ZN11CTaskSimpleC2Ev");
void FakeBaseCtor(void* self) {
    ++g_baseCtorCalls;
    Put<void*>(self, 8, nullptr); // m_pParent
}
void FakeBaseDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void FakeBaseDtor(void*) { ++g_baseDtorCalls; }
void* FakeTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* FakeTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: uninitialised fields
    return p;
}
void FakeTaskDelete(void* ptr) asm("_ZN5CTaskdlEPv");
void FakeTaskDelete(void* ptr) {
    ++g_deleteCalls;
    std::free(ptr);
}
// Inherited vtable slots (base not reversed yet).
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimpleTask(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimpleTask(const void*) { return true; }
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}

// Weak: already reversed.
__attribute__((weak)) void FakeRegisterReference(void* vehicle,
                                                 void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void FakeRegisterReference(void* vehicle,
                                                 void** ref) {
    ++g_registerCalls;
    g_registerVehicle = vehicle;
    g_registerRef = ref;
}
__attribute__((weak)) void FakeCleanUpOldReference(void* vehicle,
                                                   void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void FakeCleanUpOldReference(void* vehicle,
                                                   void** ref) {
    ++g_cleanupCalls;
    g_cleanupVehicle = vehicle;
    (void)ref;
}
__attribute__((weak)) uint8 FakeIsPlayer(const void* ped)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) uint8 FakeIsPlayer(const void* ped) {
    ++g_isPlayerCalls;
    g_isPlayerPed = ped;
    return g_isPlayerResult;
}
__attribute__((weak)) void FakeSetPedPositionInCar(void* ped)
    asm("_ZN4CPed19SetPedPositionInCarEv");
__attribute__((weak)) void FakeSetPedPositionInCar(void* ped) {
    ++g_setPosInCarCalls;
    g_setPosInCarPed = ped;
}
} // extern "C"

// Base typeinfo, like the other task tests.
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");

int main() {
    // Ctor / GetTaskType / Clone / dtor; m_iTargetDoor is
    // never written (poison survives ctor and Clone).
    ResetFakes();
    {
        alignas(8) char buf[0x20];
        std::memset(buf, 0xAB, sizeof(buf));
        Self* task = ::new (buf) Self(Vehicle(), 1);
        assert(g_baseCtorCalls == 1);
        assert(task->m_pTargetVehicle == Vehicle());
        assert(task->m_iSlowType == 1);
        assert(Get<uint32>(buf, 0x18) == 0xABABABABu);
        assert(g_registerCalls == 1);
        assert(g_registerVehicle == g_vehicle.b);
        assert(g_registerRef == reinterpret_cast<void**>(
                                    &task->m_pTargetVehicle));
        assert(task->GetTaskType() == 809);
        assert(Self::SLOW_ENOUGH_TO_STEP_OR_JUMP == 0);
        assert(Self::SLOW_ENOUGH_TO_STEP == 1);
        assert(Self::DONT_WAIT == 2);

        CTask* clone = task->Clone();
        assert(g_allocSizes.size() == 1 &&
               g_allocSizes[0] == 0x20);
        Self* c = static_cast<Self*>(clone);
        assert(c->m_pTargetVehicle == Vehicle());
        assert(c->m_iSlowType == 1);
        assert(Get<uint32>(c, 0x18) == 0xABABABABu);
        assert(g_registerCalls == 2);
        delete clone;
        assert(g_deleteCalls == 1);
        assert(g_cleanupCalls == 1);
        assert(g_cleanupVehicle == g_vehicle.b);
        task->~Self();
    }
    assert(g_cleanupCalls == 2);
    assert(g_baseDtorCalls >= 2);

    // Null vehicle: no register/cleanup, ProcessPed finished,
    // SetPedPosition true without touching the ped.
    ResetFakes();
    {
        Self task(nullptr, 0);
        assert(g_registerCalls == 0);
        assert(task.ProcessPed(Ped()));
        assert(g_stepOutCalls == 0 && g_isPlayerCalls == 0);
        assert(task.SetPedPosition(Ped()));
        assert(g_setPosInCarCalls == 0);
    }
    assert(g_cleanupCalls == 0);

    // DONT_WAIT finishes without asking the vehicle.
    ResetFakes();
    {
        Self task(Vehicle(), Self::DONT_WAIT);
        Put<void*>(g_vehicle.b, 0x5A0, g_ped.b);
        assert(task.ProcessPed(Ped()));
        assert(g_stepOutCalls == 0 && g_isPlayerCalls == 0);
    }

    // SLOW_ENOUGH_TO_STEP returns slot 58's byte as bool
    // (2 is true: only the STEP_OR_JUMP path tests bit 0).
    ResetFakes();
    {
        Self task(Vehicle(), Self::SLOW_ENOUGH_TO_STEP);
        g_stepOutResult = 0;
        assert(!task.ProcessPed(Ped()));
        assert(g_stepOutCalls == 1);
        assert(g_stepOutVehicle == g_vehicle.b);
        assert(g_stepOutArg == false);
        g_stepOutResult = 1;
        assert(task.ProcessPed(Ped()));
        g_stepOutResult = 2;
        assert(task.ProcessPed(Ped()));
        assert(g_jumpOutCalls == 0);
        assert(g_isPlayerCalls == 0); // no driver
    }

    // STEP_OR_JUMP: step bit 0 set finishes; otherwise the
    // jump-out byte decides.
    ResetFakes();
    {
        Self task(Vehicle(), Self::SLOW_ENOUGH_TO_STEP_OR_JUMP);
        g_stepOutResult = 3;
        assert(task.ProcessPed(Ped()));
        assert(g_jumpOutCalls == 0);
        g_stepOutResult = 2; // bit 0 clear
        g_jumpOutResult = 0;
        assert(!task.ProcessPed(Ped()));
        assert(g_jumpOutCalls == 1);
        assert(g_jumpOutVehicle == g_vehicle.b);
        assert(g_jumpOutPed == g_ped.b);
        g_jumpOutResult = 5;
        assert(task.ProcessPed(Ped()));
    }

    // Unknown slow types never finish, but the driver
    // slow-down below still runs first.
    ResetFakes();
    {
        Self task(Vehicle(), 3);
        Put<void*>(g_vehicle.b, 0x5A0, g_ped.b);
        Put<uint8>(g_vehicle.b, 0x500, 7);
        Put<uint8>(g_vehicle.b, 0x4EA, 9);
        assert(!task.ProcessPed(Ped()));
        assert(g_stepOutCalls == 0);
        assert(Get<uint8>(g_vehicle.b, 0x500) == 0);
        assert(Get<uint8>(g_vehicle.b, 0x4EA) == 0);
        task.m_iSlowType = -1;
        assert(!task.ProcessPed(Ped()));
    }

    // Driver slow-down gates: driver must be this ped and
    // not a player (low bit); IsPlayer is asked whenever a
    // driver exists, even a different ped.
    ResetFakes();
    {
        Self task(Vehicle(), Self::SLOW_ENOUGH_TO_STEP);
        g_stepOutResult = 1;
        Put<void*>(g_vehicle.b, 0x5A0, g_driver.b);
        Put<uint8>(g_vehicle.b, 0x500, 7);
        Put<uint8>(g_vehicle.b, 0x4EA, 9);
        assert(task.ProcessPed(Ped()));
        assert(g_isPlayerCalls == 1);
        assert(g_isPlayerPed == g_driver.b);
        assert(Get<uint8>(g_vehicle.b, 0x500) == 7);
        assert(Get<uint8>(g_vehicle.b, 0x4EA) == 9);

        Put<void*>(g_vehicle.b, 0x5A0, g_ped.b);
        g_isPlayerResult = 1; // player driver: untouched
        assert(task.ProcessPed(Ped()));
        assert(Get<uint8>(g_vehicle.b, 0x500) == 7);
        g_isPlayerResult = 2; // low bit clear: not a player
        assert(task.ProcessPed(Ped()));
        assert(Get<uint8>(g_vehicle.b, 0x500) == 0);
        assert(Get<uint8>(g_vehicle.b, 0x4EA) == 0);
    }

    // SetPedPosition: vehicle set => call, no ped checks.
    ResetFakes();
    {
        Self task(Vehicle(), 0);
        assert(task.SetPedPosition(Ped()));
        assert(g_setPosInCarCalls == 1);
        assert(g_setPosInCarPed == g_ped.b);
    }

    // MakeAbortable matrix.
    ResetFakes();
    {
        Self task(Vehicle(), 0);
        // Priority 2 always aborts, slow type untouched.
        assert(task.MakeAbortable(nullptr, 2, nullptr));
        assert(task.m_iSlowType == 0);
        // Priority 1 + killed + witnessed damage event.
        Put<uint8>(g_event.b, 0x48, 1);
        Put<uint8>(g_event.b, 0xD, 1);
        assert(task.MakeAbortable(Ped(), 1, Event()));
        assert(g_eventTypeCalls == 1);
        assert(task.m_iSlowType == 0);
        // Each missing piece refuses and forces DONT_WAIT.
        Put<uint8>(g_event.b, 0xD, 0);
        assert(!task.MakeAbortable(Ped(), 1, Event()));
        assert(task.m_iSlowType == Self::DONT_WAIT);
        task.m_iSlowType = 0;
        Put<uint8>(g_event.b, 0xD, 1);
        Put<uint8>(g_event.b, 0x48, 0);
        assert(!task.MakeAbortable(Ped(), 1, Event()));
        assert(task.m_iSlowType == Self::DONT_WAIT);
        task.m_iSlowType = 0;
        Put<uint8>(g_event.b, 0x48, 1);
        g_eventType = 8; // not a damage event
        assert(!task.MakeAbortable(Ped(), 1, Event()));
        assert(task.m_iSlowType == Self::DONT_WAIT);
        task.m_iSlowType = 0;
        assert(!task.MakeAbortable(Ped(), 1, nullptr));
        assert(task.m_iSlowType == Self::DONT_WAIT);
        task.m_iSlowType = 1;
        assert(!task.MakeAbortable(Ped(), 0, Event()));
        assert(task.m_iSlowType == Self::DONT_WAIT);
        task.m_iSlowType = 1;
        assert(!task.MakeAbortable(Ped(), 3, Event()));
        assert(task.m_iSlowType == Self::DONT_WAIT);
        // Refused abort still finishes on next ProcessPed.
        assert(task.ProcessPed(Ped()));
        assert(g_stepOutCalls == 0);
    }

    std::printf("test_task_simple_car_wait_to_slow_down: OK\n");
    return 0;
}
