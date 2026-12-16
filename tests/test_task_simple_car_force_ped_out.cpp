// Host tests for CTaskSimpleCarForcePedOut
// (source/game/Task/TaskSimpleCarForcePedOut.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front,
// out-of-line), base CTaskSimple stubs are strong so they
// beat the weak inert ones in tests/collision_stubs.cpp.
// No libc/libm/std:: or global new/delete stubs, and no
// vtable/typeinfo stub for this class (the compiler emits
// those); the base-class typeinfo stand-in follows the
// other task tests (foreign base, not this class).
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "game/Task/TaskSimpleCarForcePedOut.h"

namespace {
struct Raw {
    alignas(8) char b[0x800];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value, sizeof(T));
}

Raw g_vehicle, g_ped, g_other;
std::string g_calls;
std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0;
int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
void* g_cleanupEntity = nullptr;
void** g_cleanupRef = nullptr;
bool g_isDriverResult = false;
void* g_isDriverVehicle = nullptr;
const void* g_isDriverPed = nullptr;
int32 g_oppositeFlag = 0;
int32 g_oppositeDoor = -1;
bool g_oppositeAlt = true;
int32 g_passengerIndex = 0;
int32 g_passengerDoor = -1;
int g_positionCalls = 0;
void* g_positionPed = nullptr;
int32 g_positionDoor = -1;
void* g_positionVehicle = nullptr;
bool g_positionUnk = false;

void ResetFakes() {
    for (Raw* r : {&g_vehicle, &g_ped, &g_other})
        std::memset(r->b, 0, sizeof(r->b));
    g_calls.clear();
    g_allocSizes.clear();
    g_deleteCalls = 0;
    g_baseCtorCalls = g_baseDtorCalls = 0;
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = g_cleanupEntity = nullptr;
    g_registerRef = g_cleanupRef = nullptr;
    g_isDriverResult = false;
    g_isDriverVehicle = nullptr;
    g_isDriverPed = nullptr;
    g_oppositeFlag = 0;
    g_oppositeDoor = -1;
    g_oppositeAlt = true;
    g_passengerIndex = 0;
    g_passengerDoor = -1;
    g_positionCalls = 0;
    g_positionPed = nullptr;
    g_positionDoor = -1;
    g_positionVehicle = nullptr;
    g_positionUnk = false;
}
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
using Self = CTaskSimpleCarForcePedOut;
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
// Inherited vtable slots (base not reversed yet).
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimpleTask(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimpleTask(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return true; }
// Base typeinfo stand-in, like the other task tests.
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");

// Weak: already reversed.
__attribute__((weak)) void* FakeTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* FakeTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    return std::malloc(size);
}
__attribute__((weak)) void FakeTaskDelete(void* ptr)
    asm("_ZN5CTaskdlEPv");
__attribute__((weak)) void FakeTaskDelete(void* ptr) {
    ++g_deleteCalls;
    std::free(ptr);
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void StubSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
__attribute__((weak)) void StubSerialize(void*) {}
__attribute__((weak)) void FakeRegisterReference(void* entity,
                                                 void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void FakeRegisterReference(void* entity,
                                                 void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
}
__attribute__((weak)) void FakeCleanUpOldReference(void* entity,
                                                   void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void FakeCleanUpOldReference(void* entity,
                                                   void** ref) {
    ++g_cleanupCalls;
    g_cleanupEntity = entity;
    g_cleanupRef = ref;
}
__attribute__((weak)) bool FakeIsDriver(const void* vehicle,
                                        const void* ped)
    asm("_ZNK8CVehicle8IsDriverEPK4CPed");
__attribute__((weak)) bool FakeIsDriver(const void* vehicle,
                                        const void* ped) {
    g_calls += 'D';
    g_isDriverVehicle = const_cast<void*>(vehicle);
    g_isDriverPed = ped;
    return g_isDriverResult;
}
__attribute__((weak)) int32 FakeOppositeFlag(const void*,
                                             int32 door, bool alt)
    asm("_ZN13CCarEnterExit23ComputeOppositeDoorFlagERK8CVehicleib");
__attribute__((weak)) int32 FakeOppositeFlag(const void*,
                                             int32 door, bool alt) {
    g_calls += 'O';
    g_oppositeDoor = door;
    g_oppositeAlt = alt;
    return g_oppositeFlag;
}
__attribute__((weak)) int32 FakePassengerIndex(const void*,
                                               int32 door)
    asm("_ZN13CCarEnterExit32ComputePassengerIndexFromCarDoor"
        "ERK8CVehiclei");
__attribute__((weak)) int32 FakePassengerIndex(const void*,
                                               int32 door) {
    g_calls += 'I';
    g_passengerDoor = door;
    return g_passengerIndex;
}
__attribute__((weak)) bool FakePosition(void* ped, int32 door,
                                        void* vehicle, bool unk)
    asm("_ZN4CPed25PositionPedOutOfCollisionEiP8CVehicleb");
__attribute__((weak)) bool FakePosition(void* ped, int32 door,
                                        void* vehicle, bool unk) {
    g_calls += 'P';
    ++g_positionCalls;
    g_positionPed = ped;
    g_positionDoor = door;
    g_positionVehicle = vehicle;
    g_positionUnk = unk;
    return true;
}
} // extern "C"

int main() {
    // Ctor/dtor with vehicle, type, MakeAbortable.
    ResetFakes();
    {
        Self task(Vehicle(), 11);
        assert(g_baseCtorCalls == 1);
        assert(task.m_pTargetVehicle == Vehicle());
        assert(task.m_iTargetDoor == 11);
        assert(task.m_pParent == nullptr);
        assert(g_registerCalls == 1);
        assert(g_registerEntity == g_vehicle.b);
        assert(g_registerRef ==
               reinterpret_cast<void**>(&task.m_pTargetVehicle));
        assert(task.GetTaskType() == 815);
        assert(!task.MakeAbortable(Ped(), 0, nullptr));
        assert(!task.MakeAbortable(nullptr, 2, nullptr));
        assert(g_calls.empty());
    }
    assert(g_cleanupCalls == 1);
    assert(g_cleanupEntity == g_vehicle.b);
    assert(g_baseDtorCalls == 1);

    // Ctor/dtor without vehicle: no register/cleanup.
    ResetFakes();
    {
        Self task(nullptr, -3);
        assert(task.m_pTargetVehicle == nullptr);
        assert(task.m_iTargetDoor == -3);
        assert(g_registerCalls == 0);
    }
    assert(g_cleanupCalls == 0);
    assert(g_baseDtorCalls == 1);

    // Clone: 0x20 alloc, fields copied, fresh reference,
    // deleting clone runs cleanup + operator delete (D0).
    ResetFakes();
    {
        Self task(Vehicle(), 18);
        CTask* clone = task.Clone();
        assert(clone != nullptr);
        assert(g_allocSizes.size() == 1);
        assert(g_allocSizes[0] == 0x20);
        Self* copy = static_cast<Self*>(clone);
        assert(copy->m_pTargetVehicle == Vehicle());
        assert(copy->m_iTargetDoor == 18);
        assert(g_registerCalls == 2);
        assert(g_registerRef ==
               reinterpret_cast<void**>(&copy->m_pTargetVehicle));
        delete clone;
        assert(g_cleanupCalls == 1);
        assert(g_deleteCalls == 1);
    }
    assert(g_cleanupCalls == 2);

    // ProcessPed, no vehicle: true, nothing called.
    ResetFakes();
    {
        Self task(nullptr, 10);
        assert(task.ProcessPed(Ped()));
        assert(g_calls.empty());
        assert(g_positionCalls == 0);
    }

    // Driver: repositioned at once, no flag/index queries.
    ResetFakes();
    g_isDriverResult = true;
    {
        Self task(Vehicle(), 10);
        assert(task.ProcessPed(Ped()));
        assert(g_calls == "DP");
        assert(g_isDriverVehicle == g_vehicle.b);
        assert(g_isDriverPed == g_ped.b);
        assert(g_positionPed == g_ped.b);
        assert(g_positionDoor == 10);
        assert(g_positionVehicle == g_vehicle.b);
        assert(g_positionUnk);
    }

    // Non-driver, opposite flag clear of getting-out byte:
    // repositioned, index never queried.
    ResetFakes();
    g_oppositeFlag = 0x04;
    Put<uint8>(g_vehicle.b, 0x5EB, 0x08);
    {
        Self task(Vehicle(), 11);
        assert(task.ProcessPed(Ped()));
        assert(g_calls == "DOP");
        assert(g_oppositeDoor == 11);
        assert(!g_oppositeAlt);
        assert(g_positionDoor == 11);
    }

    // Flag intersects, driver present: waits, no index
    // query, no reposition.
    ResetFakes();
    g_oppositeFlag = 0x08;
    Put<uint8>(g_vehicle.b, 0x5EB, 0x0C);
    Put<void*>(g_vehicle.b, 0x5A0, g_other.b);
    {
        Self task(Vehicle(), 11);
        assert(!task.ProcessPed(Ped()));
        assert(g_calls == "DO");
        assert(g_positionCalls == 0);
    }

    // Flag intersects, no driver, index below 1: scan
    // skipped (occupied slot 0 ignored), repositioned.
    for (int32 index : {0, -2}) {
        ResetFakes();
        g_oppositeFlag = 0x08;
        g_passengerIndex = index;
        Put<uint8>(g_vehicle.b, 0x5EB, 0x08);
        Put<void*>(g_vehicle.b, 0x5A8, g_other.b);
        Self task(Vehicle(), 11);
        assert(task.ProcessPed(Ped()));
        assert(g_calls == "DOIP");
        assert(g_passengerDoor == 11);
    }

    // Index 2, second passenger slot occupied: waits.
    ResetFakes();
    g_oppositeFlag = 0x08;
    g_passengerIndex = 2;
    Put<uint8>(g_vehicle.b, 0x5EB, 0x08);
    Put<void*>(g_vehicle.b, 0x5B0, g_other.b);
    {
        Self task(Vehicle(), 11);
        assert(!task.ProcessPed(Ped()));
        assert(g_calls == "DOI");
        assert(g_positionCalls == 0);
    }

    // Index 2, only slot 2 (past the scanned range)
    // occupied: repositioned.
    ResetFakes();
    g_oppositeFlag = 0x08;
    g_passengerIndex = 2;
    Put<uint8>(g_vehicle.b, 0x5EB, 0x08);
    Put<void*>(g_vehicle.b, 0x5B8, g_other.b);
    {
        Self task(Vehicle(), 11);
        assert(task.ProcessPed(Ped()));
        assert(g_calls == "DOIP");
        assert(g_positionCalls == 1);
    }

    std::printf("test_task_simple_car_force_ped_out OK\n");
    return 0;
}
