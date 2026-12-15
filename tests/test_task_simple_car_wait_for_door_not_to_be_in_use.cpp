// Host tests for CTaskSimpleCarWaitForDoorNotToBeInUse
// (source/game/Task/TaskSimpleCarWaitForDoorNotToBeInUse.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of the
// out-of-line definition), the rest are strong and live only
// here (base CTaskSimple/CTask stubs must beat the weak inert
// ones in tests/collision_stubs.cpp). No libc/libm/std:: stubs
// and no vtable/typeinfo stub for the class under test; the
// base-class typeinfo is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleCarWaitForDoorNotToBeInUse.h"

namespace {
struct Raw {
    alignas(8) char b[0x1000];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value, sizeof(T));
}

Raw g_vehicle, g_ped, g_otherVehicle;
std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0;
int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerVehicle = nullptr;
void** g_registerRef = nullptr;
void* g_cleanupVehicle = nullptr;
void** g_cleanupRef = nullptr;
int g_doorInUseCalls = 0;
const void* g_doorInUseVehicle = nullptr;
int32 g_doorInUseDoor = -99, g_doorInUseOpposite = -99;
bool g_doorInUseResult = false;
int g_setPosInCarCalls = 0;
void* g_setPosInCarPed = nullptr;

void ResetFakes() {
    for (Raw* r : {&g_vehicle, &g_ped, &g_otherVehicle})
        std::memset(r->b, 0, sizeof(r->b));
    g_allocSizes.clear();
    g_deleteCalls = 0;
    g_baseCtorCalls = g_baseDtorCalls = 0;
    g_registerCalls = g_cleanupCalls = 0;
    g_registerVehicle = g_cleanupVehicle = nullptr;
    g_registerRef = g_cleanupRef = nullptr;
    g_doorInUseCalls = 0;
    g_doorInUseVehicle = nullptr;
    g_doorInUseDoor = g_doorInUseOpposite = -99;
    g_doorInUseResult = false;
    g_setPosInCarCalls = 0;
    g_setPosInCarPed = nullptr;
}
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
using Self = CTaskSimpleCarWaitForDoorNotToBeInUse;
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
    return std::malloc(size);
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
    g_cleanupRef = ref;
}
__attribute__((weak)) bool FakeIsCarDoorInUse(const void* vehicle,
                                              int32 door,
                                              int32 opposite)
    asm("_ZN13CCarEnterExit14IsCarDoorInUseERK8CVehicleii");
__attribute__((weak)) bool FakeIsCarDoorInUse(const void* vehicle,
                                              int32 door,
                                              int32 opposite) {
    ++g_doorInUseCalls;
    g_doorInUseVehicle = vehicle;
    g_doorInUseDoor = door;
    g_doorInUseOpposite = opposite;
    return g_doorInUseResult;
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
    // Ctor / GetTaskType / MakeAbortable / Clone / dtor.
    ResetFakes();
    {
        Self task(Vehicle(), 8, 9);
        assert(g_baseCtorCalls == 1);
        assert(task.m_pTargetVehicle == Vehicle());
        assert(task.m_iTargetDoor == 8);
        assert(task.m_iTargetDoorOpposite == 9);
        assert(g_registerCalls == 1);
        assert(g_registerVehicle == g_vehicle.b);
        assert(g_registerRef ==
               reinterpret_cast<void**>(&task.m_pTargetVehicle));
        assert(task.GetTaskType() == 810);
        // Always abortable, whatever the arguments (quirk).
        assert(task.MakeAbortable(Ped(), 0, nullptr));
        assert(task.MakeAbortable(nullptr, -5, nullptr));
        assert(task.MakeAbortable(nullptr, 99, nullptr));

        CTask* clone = task.Clone();
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x20);
        Self* c = static_cast<Self*>(clone);
        assert(c->m_pTargetVehicle == Vehicle());
        assert(c->m_iTargetDoor == 8);
        assert(c->m_iTargetDoorOpposite == 9);
        assert(g_registerCalls == 2);
        assert(g_registerRef ==
               reinterpret_cast<void**>(&c->m_pTargetVehicle));
        delete clone;
        assert(g_deleteCalls == 1);
        assert(g_cleanupCalls == 1);
        assert(g_cleanupVehicle == g_vehicle.b);
    }
    assert(g_cleanupCalls == 2);
    assert(g_baseDtorCalls >= 2);

    // Null vehicle: no register/cleanup, ProcessPed finished
    // without asking, SetPedPosition true without touching ped.
    ResetFakes();
    {
        Self task(nullptr, 10, 0);
        assert(g_registerCalls == 0);
        assert(task.ProcessPed(Ped()));
        assert(task.ProcessPed(nullptr)); // ped unused (quirk)
        assert(g_doorInUseCalls == 0);
        assert(task.SetPedPosition(nullptr));
        assert(g_setPosInCarCalls == 0);
        CTask* clone = task.Clone();
        assert(g_registerCalls == 0);
        delete clone;
        assert(g_cleanupCalls == 0);
    }
    assert(g_cleanupCalls == 0);

    // ProcessPed negates IsCarDoorInUse(vehicle, door, opposite).
    ResetFakes();
    {
        Self task(Vehicle(), 11, 10);
        g_doorInUseResult = true;
        assert(!task.ProcessPed(Ped()));
        assert(g_doorInUseCalls == 1);
        assert(g_doorInUseVehicle == g_vehicle.b);
        assert(g_doorInUseDoor == 11 && g_doorInUseOpposite == 10);
        g_doorInUseResult = false;
        assert(task.ProcessPed(nullptr)); // ped unused (quirk)
        assert(g_doorInUseCalls == 2);
    }

    // SetPedPosition gates: same vehicle at ped+0x708 and bit 0
    // of ped+0x585; always true.
    ResetFakes();
    {
        Self task(Vehicle(), 8, 0);
        Put<void*>(g_ped.b, 0x708, g_vehicle.b);
        Put<uint8>(g_ped.b, 0x585, 1);
        assert(task.SetPedPosition(Ped()));
        assert(g_setPosInCarCalls == 1);
        assert(g_setPosInCarPed == g_ped.b);

        Put<uint8>(g_ped.b, 0x585, 0xFE); // bit 0 clear
        assert(task.SetPedPosition(Ped()));
        assert(g_setPosInCarCalls == 1);

        Put<uint8>(g_ped.b, 0x585, 1);
        Put<void*>(g_ped.b, 0x708, g_otherVehicle.b);
        assert(task.SetPedPosition(Ped()));
        assert(g_setPosInCarCalls == 1);

        Put<void*>(g_ped.b, 0x708, nullptr);
        assert(task.SetPedPosition(Ped()));
        assert(g_setPosInCarCalls == 1);
    }

    // IsValidTargetDoor: exactly 8, 9, 10, 11, 18.
    for (int32 door = -20; door <= 40; ++door) {
        const bool expected = door == 8 || door == 9 ||
                              door == 10 || door == 11 ||
                              door == 18;
        assert(Self::IsValidTargetDoor(door) == expected);
    }

    // CheckDoorsFreeOfPeds: door bits 8->2, 9->3, 10->0, 11->1;
    // bQuit from vehicle+0x5EA, bWait from vehicle+0x5EB.
    ResetFakes();
    {
        struct Case {
            int32 door;
            uint8 bit;
        };
        const Case cases[] = {{8, 1 << 2},
                              {9, 1 << 3},
                              {10, 1 << 0},
                              {11, 1 << 1}};
        for (const Case& c : cases) {
            bool bQuit = false, bWait = false;
            Put<uint8>(g_vehicle.b, 0x5EA, c.bit);
            Put<uint8>(g_vehicle.b, 0x5EB, 0);
            Self::CheckDoorsFreeOfPeds(*Vehicle(), c.door, bQuit,
                                       bWait);
            assert(bQuit && !bWait);

            bQuit = bWait = false;
            Put<uint8>(g_vehicle.b, 0x5EA, 0);
            Put<uint8>(g_vehicle.b, 0x5EB, c.bit);
            Self::CheckDoorsFreeOfPeds(*Vehicle(), c.door, bQuit,
                                       bWait);
            assert(!bQuit && bWait);

            // Other doors' bits do not leak in.
            bQuit = bWait = false;
            Put<uint8>(g_vehicle.b, 0x5EA,
                       static_cast<uint8>(~c.bit));
            Put<uint8>(g_vehicle.b, 0x5EB,
                       static_cast<uint8>(~c.bit));
            Self::CheckDoorsFreeOfPeds(*Vehicle(), c.door, bQuit,
                                       bWait);
            assert(!bQuit && !bWait);
        }

        // Outputs are only set, never cleared (quirk).
        bool bQuit = true, bWait = true;
        Put<uint8>(g_vehicle.b, 0x5EA, 0);
        Put<uint8>(g_vehicle.b, 0x5EB, 0);
        Self::CheckDoorsFreeOfPeds(*Vehicle(), 8, bQuit, bWait);
        assert(bQuit && bWait);

        // Doors outside 8..11 (incl. valid door 18) are no-ops.
        for (int32 door : {-1, 0, 7, 12, 18, 100}) {
            bQuit = bWait = false;
            Put<uint8>(g_vehicle.b, 0x5EA, 0xFF);
            Put<uint8>(g_vehicle.b, 0x5EB, 0xFF);
            Self::CheckDoorsFreeOfPeds(*Vehicle(), door, bQuit,
                                       bWait);
            assert(!bQuit && !bWait);
        }
    }

    std::printf(
        "test_task_simple_car_wait_for_door_not_to_be_in_use: "
        "OK\n");
    return 0;
}
