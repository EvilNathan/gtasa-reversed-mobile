// Host tests for CTaskComplexLeaveCarAsPassengerWait
// (source/game/Task/TaskComplexLeaveCarAsPassengerWait.cpp).
// Recording fakes for every external; stubs for already-
// reversed symbols are weak (attribute in front of the
// out-of-line definition), the rest are strong and live
// only here (base-class stubs are strong because
// tests/collision_stubs.cpp carries weak inert versions).
// No libc/libm/std:: stubs (malloc/free/rand/srand and the
// global new/delete are the real ones); the base-class
// typeinfo placeholder follows the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "game/Task/TaskComplexLeaveCarAsPassengerWait.h"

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

Raw g_ped, g_vehicle, g_sub, g_matrix, g_pedMatrix, g_other;
void* g_subVtable[16];
int g_subType = 709;
uint8 g_subAbortResult = 1;
int g_subAbortCalls = 0, g_subAbortPriority = -1;
const void* g_subAbortEvent = nullptr;
int32 FakeSubType(const void*) { return g_subType; }
uint8 FakeSubAbort(const void*, void*, int32 priority,
                   const void* event) {
    ++g_subAbortCalls;
    g_subAbortPriority = priority;
    g_subAbortEvent = event;
    return g_subAbortResult;
}

std::vector<std::size_t> g_allocSizes;
int g_registerCalls = 0, g_cleanupCalls = 0, g_deleteCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
int g_complexCtorCalls = 0, g_simpleCtorCalls = 0;
std::vector<std::string> g_events;
void* g_setOutVehicle = nullptr;
int32 g_setOutDoor = -1;
bool g_setOutSensible = false;
uint8 g_setOutFlag = 0, g_setInFlag = 0;
void* g_setInVehicle = nullptr;
int32 g_setInDoor = -1;
void* g_setInLineUp = reinterpret_cast<void*>(1);
const void* g_processPed = nullptr;
int g_goToCalls = 0;
int32 g_goToMoveState = -1;
float g_goToTarget[3] = {0, 0, 0};
float g_goToRadius = 0;
bool g_goToA = true, g_goToB = true;
int g_vehicleRefCalls = 0;
int g_fenceCalls = 0;
int g_serializeErrors = 0, g_errorExpected = 0, g_errorActual = 0;
std::vector<uint8> g_saved;

void Reset() {
    for (Raw* r : {&g_ped, &g_vehicle, &g_sub, &g_matrix,
                   &g_pedMatrix, &g_other})
        std::memset(r->b, 0, sizeof(r->b));
    for (int i = 0; i < 16; ++i)
        g_subVtable[i] = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
    g_subType = 709;
    g_subAbortResult = 1;
    g_subAbortCalls = 0;
    g_subAbortPriority = -1;
    g_subAbortEvent = nullptr;
    g_allocSizes.clear();
    g_registerCalls = g_cleanupCalls = g_deleteCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_complexCtorCalls = g_simpleCtorCalls = 0;
    g_events.clear();
    g_setOutVehicle = nullptr;
    g_setOutDoor = -1;
    g_setOutSensible = false;
    g_setOutFlag = g_setInFlag = 0;
    g_setInVehicle = nullptr;
    g_setInDoor = -1;
    g_setInLineUp = reinterpret_cast<void*>(1);
    g_processPed = nullptr;
    g_goToCalls = 0;
    g_goToMoveState = -1;
    g_goToRadius = 0;
    g_goToA = g_goToB = true;
    g_vehicleRefCalls = 0;
    g_fenceCalls = 0;
    g_serializeErrors = g_errorExpected = g_errorActual = 0;
    g_saved.clear();
}

using Task = CTaskComplexLeaveCarAsPassengerWait;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
Task* MakeTask(bool withVehicle = true) {
    Task* task = new Task(withVehicle ? Vehicle() : nullptr);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    return task;
}
void SetPassengers(std::vector<void*> passengers) {
    Put<uint8>(g_vehicle.b, 0x5EC,
               static_cast<uint8>(passengers.size()));
    for (std::size_t i = 0; i < passengers.size(); ++i)
        Put<void*>(g_vehicle.b, 0x5A8 + static_cast<int>(i) * 8,
                   passengers[i]);
}
int32 SavedInt(std::size_t index) {
    int32 value;
    std::memcpy(&value, g_saved.data() + index * 4, 4);
    return value;
}
void SetupBasis() {
    // right (1,2,3) at +0, up (4,5,6) at +0x10.
    const float basis[7] = {1, 2, 3, 99, 4, 5, 6};
    std::memcpy(g_matrix.b, basis, sizeof(basis));
    Put<void*>(g_vehicle.b, 0x18, g_matrix.b);
    Put<void*>(g_ped.b, 0x18, g_pedMatrix.b);
    const float pos[3] = {10, 20, 30};
    std::memcpy(g_pedMatrix.b + 0x30, pos, sizeof(pos));
}
void CheckGoToTarget() {
    std::srand(12345);
    const float scale = 1.0f / 2147483648.0f;
    float side = static_cast<float>(std::rand()) * scale;
    const float sign =
        static_cast<float>(std::rand()) * scale > 0.5f ? 1.0f
                                                        : -1.0f;
    side = side * sign + sign;
    const float along =
        static_cast<float>(std::rand()) * scale + 1.0f;
    const float pos[3] = {10, 20, 30};
    const float right[3] = {1, 2, 3};
    const float up[3] = {4, 5, 6};
    for (int i = 0; i < 3; ++i) {
        const float expected =
            pos[i] + right[i] * along + up[i] * side;
        assert(std::fabs(g_goToTarget[i] - expected) < 1e-5f);
    }
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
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
void StubTaskDelete(void* p) {
    ++g_deleteCalls;
    std::free(p);
}
void StubComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* self) {
    ++g_complexCtorCalls;
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) {}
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
bool StubComplexAbort(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubComplexAbort(void*, void*, int32, const void*) {
    return true;
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSetPedOutCtor(void* self, void* vehicle, int32 door,
                       bool sensible)
    asm("_ZN23CTaskSimpleCarSetPedOutC1EP8CVehicleib");
void StubSetPedOutCtor(void* self, void* vehicle, int32 door,
                       bool sensible) {
    g_events.push_back("SetPedOutCtor");
    std::memset(self, 0xAB, 0x28);
    g_setOutVehicle = vehicle;
    g_setOutDoor = door;
    g_setOutSensible = sensible;
}
bool StubSetPedOutProcess(void* self, void* ped)
    asm("_ZN23CTaskSimpleCarSetPedOut10ProcessPedEP4CPed");
bool StubSetPedOutProcess(void* self, void* ped) {
    g_events.push_back("SetPedOutProcess");
    g_setOutFlag = Get<uint8>(self, 0x1D);
    g_processPed = ped;
    return true;
}
void StubSetPedOutDtor(void*)
    asm("_ZN23CTaskSimpleCarSetPedOutD1Ev");
void StubSetPedOutDtor(void*) {
    g_events.push_back("SetPedOutDtor");
}
void StubSetPedInCtor(void* self, void* vehicle, int32 door,
                      void* lineUp)
    asm("_ZN33CTaskSimpleCarSetPedInAsPassengerC1EP8CVehiclei"
        "P28CTaskUtilityLineUpPedWithCar");
void StubSetPedInCtor(void* self, void* vehicle, int32 door,
                      void* lineUp) {
    g_events.push_back("SetPedInCtor");
    std::memset(self, 0xAB, 0x40);
    g_setInVehicle = vehicle;
    g_setInDoor = door;
    g_setInLineUp = lineUp;
}
bool StubSetPedInProcess(void* self, void* ped)
    asm("_ZN33CTaskSimpleCarSetPedInAsPassenger10ProcessPedEP4CPed");
bool StubSetPedInProcess(void* self, void* ped) {
    g_events.push_back("SetPedInProcess");
    g_setInFlag = Get<uint8>(self, 0x38);
    g_processPed = ped;
    return true;
}
void StubSetPedInDtor(void*)
    asm("_ZN33CTaskSimpleCarSetPedInAsPassengerD1Ev");
void StubSetPedInDtor(void*) {
    g_events.push_back("SetPedInDtor");
}
void StubGoToPointCtor(void*, int32 moveState, const float* target,
                       float radius, bool a, bool b)
    asm("_ZN20CTaskSimpleGoToPointC1EiRK7CVectorfbb");
void StubGoToPointCtor(void*, int32 moveState, const float* target,
                       float radius, bool a, bool b) {
    ++g_goToCalls;
    g_goToMoveState = moveState;
    std::memcpy(g_goToTarget, target, sizeof(g_goToTarget));
    g_goToRadius = radius;
    g_goToA = a;
    g_goToB = b;
}
int32 StubVehicleRef(void*) asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 StubVehicleRef(void*) {
    ++g_vehicleRefCalls;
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

namespace {
struct Derived : Task {
    Derived() : Task(nullptr) {}
    int32 GetTaskType() const override { return 999; }
};
void CheckSetPedSequence() {
    const std::vector<std::string> expected = {
        "SetPedOutCtor", "SetPedOutProcess", "SetPedInCtor",
        "SetPedInProcess", "SetPedInDtor", "SetPedOutDtor"};
    assert(g_events == expected);
    assert(g_setOutVehicle == g_vehicle.b);
    assert(g_setOutDoor == 8);
    assert(g_setOutSensible);
    assert(g_setOutFlag == 1);
    assert(g_setInVehicle == g_vehicle.b);
    assert(g_setInDoor == 8);
    assert(g_setInLineUp == nullptr);
    assert(g_setInFlag == 1);
    assert(g_processPed == g_ped.b);
}
} // namespace

int main() {
    // Ctor / type / dtor, with and without a vehicle.
    Reset();
    useDataFence = 0;
    Task* task = MakeTask();
    assert(task->m_pTargetVehicle == Vehicle());
    assert(task->GetTaskType() == 730);
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_vehicle.b);
    assert(g_registerRef ==
           reinterpret_cast<void**>(&task->m_pTargetVehicle));
    delete task;
    assert(g_cleanupCalls == 1);
    assert(g_deleteCalls == 1);

    Reset();
    task = MakeTask(false);
    assert(g_registerCalls == 0);
    delete task;
    assert(g_cleanupCalls == 0);

    // Clone: 0x20 allocation, vehicle copied and registered.
    Reset();
    task = MakeTask();
    g_registerCalls = 0;
    g_allocSizes.clear();
    CTask* clone = task->Clone();
    assert(g_allocSizes.back() == 0x20);
    assert(Get<void*>(clone, 0x18) == g_vehicle.b);
    assert(g_registerCalls == 1);
    std::free(clone);
    delete task;

    // GetNextPassengerToLeave: skips nulls, honours count.
    Reset();
    task = MakeTask();
    SetPassengers({nullptr, g_other.b, g_ped.b});
    assert(task->GetNextPassengerToLeave() ==
           reinterpret_cast<CPed*>(g_other.b));
    SetPassengers({nullptr, nullptr});
    assert(task->GetNextPassengerToLeave() == nullptr);
    SetPassengers({});
    Put<void*>(g_vehicle.b, 0x5A8, g_ped.b); // beyond count
    assert(task->GetNextPassengerToLeave() == nullptr);
    delete task;

    // SetPedInZerothPassengerSeat sequence and arguments.
    Reset();
    task = MakeTask();
    task->SetPedInZerothPassengerSeat(Ped());
    CheckSetPedSequence();
    delete task;

    // CreateSubTask 704: reseat sequence, then inline
    // leave-car layout (blend delta 4.0f quirk).
    Reset();
    task = MakeTask();
    g_registerCalls = 0;
    CTask* sub = task->CreateSubTask(704, Ped());
    CheckSetPedSequence();
    assert(g_allocSizes.back() == 0x50);
    assert(Get<void*>(sub, 0x18) == g_vehicle.b);
    assert(Get<uint64>(sub, 0x20) == 0);
    assert(Get<uint16>(sub, 0x28) == 1);
    assert(Get<uint8>(sub, 0x2A) == 0);
    assert(Get<void*>(sub, 0x30) == nullptr);
    assert(Get<uint16>(sub, 0x38) == 0);
    assert(Get<int32>(sub, 0x3C) == 15);
    assert(Get<float>(sub, 0x40) == 4.0f);
    assert(Get<float>(sub, 0x44) == 1.0f);
    assert(Get<uint8>(sub, 0x48) == 0);
    assert(Get<uint8>(sub, 0x2B) == 0xAB); // untouched
    assert(Get<uint8>(sub, 0x49) == 0xAB); // untouched
    assert(g_registerCalls == 1);
    assert(g_registerRef ==
           reinterpret_cast<void**>(
               static_cast<char*>(static_cast<void*>(sub)) + 0x18));
    std::free(sub);
    delete task;

    // CreateSubTask 709: inline simple-car-drive layout.
    Reset();
    task = MakeTask();
    g_registerCalls = 0;
    sub = task->CreateSubTask(709, Ped());
    assert(g_allocSizes.back() == 0x78);
    assert(g_simpleCtorCalls == 1);
    assert(Get<void*>(sub, 0x10) == g_vehicle.b);
    assert(Get<void*>(sub, 0x18) == nullptr);
    assert(Get<void*>(sub, 0x20) == nullptr);
    assert(Get<void*>(sub, 0x28) == nullptr);
    assert(Get<uint16>(sub, 0x30) == 0);
    assert(Get<int32>(sub, 0x34) == -1);
    assert(Get<uint64>(sub, 0x50) == 0);
    assert(Get<int32>(sub, 0x58) == 0);
    for (int i = 0x60; i <= 0x6D; ++i)
        assert(Get<uint8>(sub, i) == 0);
    assert(Get<uint8>(sub, 0x70) == 0x88); // 0xAB & 0xC3 | 8 & ~3
    for (int i : {0x38, 0x4F, 0x5C, 0x6E, 0x77})
        assert(Get<uint8>(sub, i) == 0xAB);
    assert(g_registerCalls == 1);
    std::free(sub);
    delete task;

    // 709 with null vehicle: no register, flags still masked.
    Reset();
    task = MakeTask(false);
    sub = task->CreateSubTask(709, Ped());
    assert(g_registerCalls == 0);
    assert(Get<void*>(sub, 0x10) == nullptr);
    assert(Get<uint8>(sub, 0x70) == 0x88);
    std::free(sub);
    delete task;

    // CreateSubTask 900: random target from the vehicle
    // basis and the ped matrix position; ped +0x8 fallback
    // when the ped has no matrix.
    Reset();
    task = MakeTask();
    SetupBasis();
    std::srand(12345);
    sub = task->CreateSubTask(900, Ped());
    assert(g_allocSizes.back() == 0x38);
    assert(g_goToCalls == 1);
    assert(g_goToMoveState == 4);
    assert(g_goToRadius == 1.5f);
    assert(!g_goToA && !g_goToB);
    CheckGoToTarget();
    std::free(sub);
    Put<void*>(g_ped.b, 0x18, nullptr);
    const float fallback[3] = {10, 20, 30};
    std::memcpy(g_ped.b + 0x8, fallback, sizeof(fallback));
    std::srand(12345);
    sub = task->CreateSubTask(900, Ped());
    CheckGoToTarget();
    std::free(sub);
    delete task;

    // Unknown types (including 1302) yield nullptr.
    Reset();
    task = MakeTask();
    assert(task->CreateSubTask(1302, Ped()) == nullptr);
    assert(task->CreateSubTask(123, Ped()) == nullptr);
    delete task;

    // CreateFirstSubTask: null vehicle, next-is-ped (704),
    // next-is-other / none (709).
    Reset();
    task = MakeTask(false);
    assert(task->CreateFirstSubTask(Ped()) == nullptr);
    delete task;

    Reset();
    task = MakeTask();
    SetPassengers({nullptr, g_ped.b});
    sub = task->CreateFirstSubTask(Ped());
    assert(g_allocSizes.back() == 0x50);
    std::free(sub);
    SetPassengers({g_other.b});
    sub = task->CreateFirstSubTask(Ped());
    assert(g_allocSizes.back() == 0x78);
    std::free(sub);
    SetPassengers({});
    sub = task->CreateFirstSubTask(Ped());
    assert(g_allocSizes.back() == 0x78);
    std::free(sub);
    delete task;

    // CreateNextSubTask transitions.
    Reset();
    task = MakeTask();
    SetupBasis();
    g_subType = 900;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    g_subType = 709;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    g_subType = 123;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    g_subType = 704;
    std::srand(12345);
    sub = task->CreateNextSubTask(Ped()); // 900
    assert(sub != nullptr);
    assert(g_allocSizes.back() == 0x38);
    std::free(sub);
    delete task;

    Reset();
    task = MakeTask(false);
    g_subType = 704; // no vehicle: 1302, nullptr
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    delete task;

    // ControlSubTask: only 709 + next-is-ped + abortable
    // (bit 0) advances to 704; otherwise returns the subtask.
    Reset();
    task = MakeTask();
    SetPassengers({g_ped.b});
    g_subType = 704;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_subAbortCalls == 0);
    g_subType = 709;
    SetPassengers({g_other.b});
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_subAbortCalls == 0);
    SetPassengers({g_ped.b});
    g_subAbortResult = 2; // bit 0 clear: not abortable
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_subAbortCalls == 1);
    assert(g_subAbortPriority == 1);
    assert(g_subAbortEvent == nullptr);
    g_subAbortResult = 3; // bit 0 set: advance
    sub = task->ControlSubTask(Ped());
    assert(g_allocSizes.back() == 0x50);
    CheckSetPedSequence();
    std::free(sub);
    delete task;

    // Serialize: type + vehicle ref; -1 for null vehicle;
    // fence before each save when enabled.
    Reset();
    useDataFence = 1;
    task = MakeTask();
    task->Serialize();
    assert(g_saved.size() == 8);
    assert(SavedInt(0) == 730);
    assert(SavedInt(1) == 42);
    assert(g_vehicleRefCalls == 1);
    assert(g_fenceCalls == 2);
    delete task;

    Reset();
    useDataFence = 0;
    task = MakeTask(false);
    task->Serialize();
    assert(g_saved.size() == 8);
    assert(SavedInt(0) == 730);
    assert(SavedInt(1) == -1);
    assert(g_vehicleRefCalls == 0);
    assert(g_fenceCalls == 0);
    delete task;

    // Serialize with a foreign task type: saves the type,
    // then reports the error and stops.
    Reset();
    Derived derived;
    derived.Serialize();
    assert(g_saved.size() == 4);
    assert(SavedInt(0) == 999);
    assert(g_serializeErrors == 1);
    assert(g_errorExpected == 730);
    assert(g_errorActual == 999);

    std::printf("all tests passed\n");
    return 0;
}
