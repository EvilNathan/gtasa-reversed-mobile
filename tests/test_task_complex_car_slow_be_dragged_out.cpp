// Host tests for CTaskComplexCarSlowBeDraggedOut
// (source/game/Task/TaskComplexCarSlowBeDraggedOut.cpp).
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

#include "game/Task/TaskComplexCarSlowBeDraggedOut.h"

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

Raw g_ped, g_vehicle, g_sub, g_matrix, g_driver;
void* g_subVtable[16];
int g_subType = 821;
int g_subAbortCalls = 0, g_subAbortPriority = -1;
const void* g_subAbortEvent = nullptr;
int32 FakeSubType(const void*) { return g_subType; }
bool FakeSubAbort(const void*, void*, int32 priority,
                  const void* event) {
    ++g_subAbortCalls;
    g_subAbortPriority = priority;
    g_subAbortEvent = event;
    return false; // result must be ignored by MakeAbortable
}

std::vector<std::size_t> g_allocSizes;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
bool g_isPlayer = false;
int g_isPlayerCalls = 0;
const void* g_isPlayerArg = nullptr;
int g_setPedStateCalls = 0, g_setPedStateArg = -1;
int g_setRotateCalls = 0;
float g_rotateArgs[3] = {};
int g_processPedCalls = 0;
void* g_processVehicle = nullptr;
int32 g_processDoor = -1;
int g_lineUpCtorCalls = 0, g_lineUpDtorCalls = 0;
float g_lineUpVec[3] = {};
int32 g_lineUpArgs[3] = {};
int g_simpleCtorCalls = 0, g_simpleDtorCalls = 0;

void Reset() {
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_vehicle.b, 0, sizeof(g_vehicle.b));
    std::memset(g_sub.b, 0, sizeof(g_sub.b));
    std::memset(g_matrix.b, 0, sizeof(g_matrix.b));
    for (int i = 0; i < 16; ++i)
        g_subVtable[i] = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
    g_subType = 821;
    g_subAbortCalls = 0;
    g_subAbortPriority = -1;
    g_subAbortEvent = nullptr;
    g_allocSizes.clear();
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_isPlayer = false;
    g_isPlayerCalls = 0;
    g_isPlayerArg = nullptr;
    g_setPedStateCalls = 0;
    g_setPedStateArg = -1;
    g_setRotateCalls = 0;
    g_rotateArgs[0] = g_rotateArgs[1] = g_rotateArgs[2] = 0;
    g_processPedCalls = 0;
    g_processVehicle = nullptr;
    g_processDoor = -1;
    g_lineUpCtorCalls = g_lineUpDtorCalls = 0;
    g_lineUpVec[0] = g_lineUpVec[1] = g_lineUpVec[2] = 0;
    g_lineUpArgs[0] = g_lineUpArgs[1] = g_lineUpArgs[2] = 0;
    g_simpleCtorCalls = g_simpleDtorCalls = 0;
}

using Task = CTaskComplexCarSlowBeDraggedOut;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
Task* MakeTask(int32 door = 8, bool dragged = false,
               bool withVehicle = true) {
    Task* task =
        new Task(withVehicle ? Vehicle() : nullptr, door, dragged);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    return task;
}
void PedInVehicle() {
    Put<uint8>(g_ped.b, 0x585, 1);
    Put<void*>(g_ped.b, 0x708, g_vehicle.b);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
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
__attribute__((weak)) bool StubIsPlayer(const void* ped)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void* ped) {
    ++g_isPlayerCalls;
    g_isPlayerArg = ped;
    return g_isPlayer;
}
__attribute__((weak)) void StubSetPedState(void*, int32 state)
    asm("_ZN4CPed11SetPedStateE9ePedState");
__attribute__((weak)) void StubSetPedState(void*, int32 state) {
    ++g_setPedStateCalls;
    g_setPedStateArg = state;
}
__attribute__((weak)) void StubSetRotate(void* matrix, float x,
                                         float y, float z)
    asm("_ZN7CMatrix9SetRotateEfff");
__attribute__((weak)) void StubSetRotate(void* matrix, float x,
                                         float y, float z) {
    ++g_setRotateCalls;
    g_rotateArgs[0] = x;
    g_rotateArgs[1] = y;
    g_rotateArgs[2] = z;
    // Simulate SetRotate clobbering the position.
    Put<float>(matrix, 0x30, 100.0f);
    Put<float>(matrix, 0x34, 200.0f);
    Put<float>(matrix, 0x38, 300.0f);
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
void StubSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubSimpleDtor(void*) { ++g_simpleDtorCalls; }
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
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
void StubLineUpCtor(void*, const void* vec, int32 a, int32 b,
                    int32 door)
    asm("_ZN28CTaskUtilityLineUpPedWithCarC1ERK7CVectoriii");
void StubLineUpCtor(void*, const void* vec, int32 a, int32 b,
                    int32 door) {
    ++g_lineUpCtorCalls;
    std::memcpy(g_lineUpVec, vec, sizeof(g_lineUpVec));
    g_lineUpArgs[0] = a;
    g_lineUpArgs[1] = b;
    g_lineUpArgs[2] = door;
}
void StubLineUpDtor(void*)
    asm("_ZN28CTaskUtilityLineUpPedWithCarD1Ev");
void StubLineUpDtor(void*) { ++g_lineUpDtorCalls; }
bool StubProcessPed(void* self, void*)
    asm("_ZN34CTaskSimpleCarSetPedSlowDraggedOut10ProcessPedEP4CPed");
bool StubProcessPed(void* self, void*) {
    ++g_processPedCalls;
    g_processVehicle = Get<void*>(self, 0x10);
    g_processDoor = Get<int32>(self, 0x18);
    return false; // result must be ignored by MakeAbortable
}
} // extern "C"

int main() {
    // Ctor / type / control.
    Reset();
    Task* task = MakeTask(8, true);
    assert(task->m_pTargetVehicle == Vehicle());
    assert(task->m_iTargetDoor == 8);
    assert(task->m_bDraggedBySelf);
    assert(task->m_pTaskUtilityLineUpPedWithCar == nullptr);
    assert(g_registerCalls == 1);
    assert(g_registerEntity == g_vehicle.b);
    assert(g_registerRef ==
           reinterpret_cast<void**>(&task->m_pTargetVehicle));
    assert(task->GetTaskType() == 823);
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    delete task;
    assert(g_cleanupCalls == 1);
    assert(g_lineUpDtorCalls == 0);

    // Ctor/dtor with null vehicle: no register/cleanup.
    Reset();
    task = MakeTask(3, false, false);
    assert(g_registerCalls == 0);
    delete task;
    assert(g_cleanupCalls == 0);

    // Dtor deletes the line-up utility.
    Reset();
    task = MakeTask();
    task->m_pTaskUtilityLineUpPedWithCar =
        static_cast<CTaskUtilityLineUpPedWithCar*>(
            ::operator new(0x1C));
    delete task;
    assert(g_cleanupCalls == 1);
    assert(g_lineUpDtorCalls == 1);

    // Clone: raw bool byte survives, utility resets.
    Reset();
    task = MakeTask(9, false);
    Put<uint8>(task, 0x24, 0xAB);
    task->m_pTaskUtilityLineUpPedWithCar =
        reinterpret_cast<CTaskUtilityLineUpPedWithCar*>(g_sub.b);
    g_registerCalls = 0;
    CTask* clone = task->Clone();
    assert(Get<void*>(clone, 0x18) == g_vehicle.b);
    assert(Get<int32>(clone, 0x20) == 9);
    assert(Get<uint8>(clone, 0x24) == 0xAB);
    assert(Get<void*>(clone, 0x28) == nullptr);
    assert(g_registerCalls == 1);
    std::free(clone);
    task->m_pTaskUtilityLineUpPedWithCar = nullptr;
    delete task;

    // CreateSubTask 816: inverted raw byte, zeroed run,
    // uninitialised tail stays 0xAB.
    Reset();
    task = MakeTask(8, false);
    Put<uint8>(task, 0x24, 0xAB);
    g_registerCalls = 0;
    CTask* sub = task->CreateSubTask(816);
    assert(g_allocSizes.back() == 0x28);
    assert(Get<void*>(sub, 0x10) == g_vehicle.b);
    assert(Get<int32>(sub, 0x18) == 8);
    assert(Get<uint8>(sub, 0x1C) == 0xAA);
    for (int i = 0x1D; i <= 0x21; ++i)
        assert(Get<uint8>(sub, i) == 0);
    for (int i = 0x22; i < 0x28; ++i)
        assert(Get<uint8>(sub, i) == 0xAB);
    assert(g_registerCalls == 1);
    assert(g_registerRef ==
           reinterpret_cast<void**>(
               static_cast<char*>(static_cast<void*>(sub)) + 0x10));
    std::free(sub);
    delete task;

    // CreateSubTask 821 / 834 / 822 / other.
    Reset();
    task = MakeTask(10, true);
    task->m_pTaskUtilityLineUpPedWithCar =
        reinterpret_cast<CTaskUtilityLineUpPedWithCar*>(g_sub.b);
    sub = task->CreateSubTask(821);
    assert(g_allocSizes.back() == 0x38);
    assert(Get<uint8>(sub, 0x10) == 0);
    assert(Get<void*>(sub, 0x18) == nullptr);
    assert(Get<void*>(sub, 0x20) == g_vehicle.b);
    assert(Get<int32>(sub, 0x28) == 10);
    assert(Get<uint8>(sub, 0x2C) == 1);
    assert(Get<uint8>(sub, 0x2D) == 0);
    assert(Get<uint8>(sub, 0x2E) == 0xAB);
    assert(Get<void*>(sub, 0x30) == g_sub.b);
    std::free(sub);
    sub = task->CreateSubTask(834);
    assert(g_allocSizes.back() == 0x38);
    assert(Get<void*>(sub, 0x20) == g_vehicle.b);
    assert(Get<uint8>(sub, 0x2C) == 0xAB); // bool bytes untouched
    assert(Get<uint8>(sub, 0x2D) == 0xAB);
    assert(Get<void*>(sub, 0x30) == g_sub.b);
    std::free(sub);
    sub = task->CreateSubTask(822);
    assert(g_allocSizes.back() == 0x20);
    assert(Get<void*>(sub, 0x10) == g_vehicle.b);
    assert(Get<int32>(sub, 0x18) == 10);
    assert(Get<uint8>(sub, 0x1C) == 0xAB);
    std::free(sub);
    const std::size_t allocs = g_allocSizes.size();
    assert(task->CreateSubTask(823) == nullptr);
    assert(task->CreateSubTask(0) == nullptr);
    assert(g_allocSizes.size() == allocs);
    task->m_pTaskUtilityLineUpPedWithCar = nullptr;
    delete task;

    // CreateSubTask with null vehicle: no register.
    Reset();
    task = MakeTask(8, false, false);
    sub = task->CreateSubTask(821);
    assert(Get<void*>(sub, 0x20) == nullptr);
    assert(g_registerCalls == 0);
    std::free(sub);
    delete task;

    // CreateNextSubTask gates and transitions.
    Reset();
    task = MakeTask(8, false);
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    Put<uint8>(g_ped.b, 0x585, 1); // in vehicle but no vehicle ptr
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    PedInVehicle();
    g_subType = 821;
    sub = task->CreateNextSubTask(Ped());
    assert(sub != nullptr && g_allocSizes.back() == 0x20); // 822
    std::free(sub);
    g_subType = 834;
    sub = task->CreateNextSubTask(Ped());
    assert(sub != nullptr && g_allocSizes.back() == 0x28); // 816
    assert(Get<uint8>(sub, 0x1C) == 1); // !draggedBySelf
    std::free(sub);
    g_subType = 816;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    delete task;

    // PrepareVehicleForPedExit: door gate and flag values.
    Reset();
    task = MakeTask(8, false);
    Put<uint8>(g_vehicle.b, 0x5A, 0xFF);
    task->PrepareVehicleForPedExit(Ped());
    assert(Get<uint8>(g_vehicle.b, 0x5A) == 0xFF);
    assert(g_isPlayerCalls == 0);
    delete task;
    Reset();
    task = MakeTask(10, false);
    Put<uint8>(g_vehicle.b, 0x5A, 0xFF);
    task->PrepareVehicleForPedExit(Ped()); // no driver
    assert(Get<uint8>(g_vehicle.b, 0x5A) == (0x7 | 0x20));
    assert(g_isPlayerCalls == 0);
    Put<void*>(g_vehicle.b, 0x5A0, g_driver.b);
    Put<uint8>(g_vehicle.b, 0x5A, 0x05);
    task->PrepareVehicleForPedExit(Ped()); // driver, not player
    assert(Get<uint8>(g_vehicle.b, 0x5A) == (0x5 | 0x20));
    assert(g_isPlayerArg == g_driver.b);
    g_isPlayer = true;
    Put<uint8>(g_vehicle.b, 0x5A, 0x02);
    task->PrepareVehicleForPedExit(Ped()); // driver is player
    assert(Get<uint8>(g_vehicle.b, 0x5A) == (0x2 | 0x48));
    delete task;

    // PreparePedForVehicleExit without matrix.
    Reset();
    task = MakeTask();
    Put<float>(g_ped.b, 0x6C4, 1.5f);
    task->PreparePedForVehicleExit(Ped());
    assert(Get<float>(g_ped.b, 0x14) == 1.5f);
    assert(g_setRotateCalls == 0);
    assert(g_setPedStateCalls == 1 && g_setPedStateArg == 0);
    delete task;

    // PreparePedForVehicleExit with matrix: position is
    // added back onto whatever SetRotate left.
    Reset();
    task = MakeTask();
    Put<void*>(g_ped.b, 0x18, g_matrix.b);
    Put<float>(g_matrix.b, 0x30, 1.0f);
    Put<float>(g_matrix.b, 0x34, 2.0f);
    Put<float>(g_matrix.b, 0x38, 3.0f);
    Put<float>(g_ped.b, 0x6C4, 0.25f);
    task->PreparePedForVehicleExit(Ped());
    assert(g_setRotateCalls == 1);
    assert(g_rotateArgs[0] == 0.0f && g_rotateArgs[1] == 0.0f);
    assert(g_rotateArgs[2] == 0.25f);
    assert(Get<float>(g_matrix.b, 0x30) == 101.0f);
    assert(Get<float>(g_matrix.b, 0x34) == 202.0f);
    assert(Get<float>(g_matrix.b, 0x38) == 303.0f);
    assert(g_setPedStateCalls == 1);
    delete task;

    // CreateTaskUtilityLineUpPedWithCar: zero vec, door arg,
    // previous utility leaked (overwritten).
    Reset();
    task = MakeTask(7, false);
    task->CreateTaskUtilityLineUpPedWithCar(Ped());
    assert(g_lineUpCtorCalls == 1);
    assert(g_lineUpVec[0] == 0.0f && g_lineUpVec[1] == 0.0f &&
           g_lineUpVec[2] == 0.0f);
    assert(g_lineUpArgs[0] == 0 && g_lineUpArgs[1] == 0);
    assert(g_lineUpArgs[2] == 7);
    void* first = task->m_pTaskUtilityLineUpPedWithCar;
    assert(first != nullptr);
    task->CreateTaskUtilityLineUpPedWithCar(Ped());
    assert(task->m_pTaskUtilityLineUpPedWithCar != first);
    assert(g_lineUpDtorCalls == 0);
    std::free(first); // leaked by the original; free for ASan-less tidiness
    delete task;
    assert(g_lineUpDtorCalls == 1);

    // CreateFirstSubTask: gate, then slow (821) path with all
    // side effects.
    Reset();
    task = MakeTask(10, false);
    assert(task->CreateFirstSubTask(Ped()) == nullptr);
    assert(g_lineUpCtorCalls == 0 && g_setPedStateCalls == 0);
    PedInVehicle();
    Put<uint8>(g_vehicle.b, 0x5A, 0x01);
    Put<float>(g_ped.b, 0x6C4, 2.0f);
    sub = task->CreateFirstSubTask(Ped());
    assert(sub != nullptr && g_allocSizes.back() == 0x38);
    assert(Get<uint8>(g_vehicle.b, 0x5A) == (0x1 | 0x20));
    assert(Get<float>(g_ped.b, 0x14) == 2.0f);
    assert(g_setPedStateCalls == 1);
    assert(g_lineUpCtorCalls == 1 && g_lineUpArgs[2] == 10);
    assert(Get<void*>(sub, 0x30) ==
           task->m_pTaskUtilityLineUpPedWithCar);
    assert(Get<uint8>(sub, 0x2C) == 0); // slow, not fall out
    std::free(sub);
    delete task;

    // CreateFirstSubTask: draggedBySelf -> fall out (834).
    Reset();
    task = MakeTask(8, true);
    PedInVehicle();
    sub = task->CreateFirstSubTask(Ped());
    assert(sub != nullptr && g_allocSizes.back() == 0x38);
    assert(Get<uint8>(sub, 0x2C) == 0xAB); // fall-out layout
    assert(Get<void*>(sub, 0x30) ==
           task->m_pTaskUtilityLineUpPedWithCar);
    std::free(sub);
    delete task;

    // MakeAbortable: priority gate.
    Reset();
    task = MakeTask(8, false);
    const char eventByte = 0;
    assert(!task->MakeAbortable(
        Ped(), 1, reinterpret_cast<const CEvent*>(&eventByte)));
    assert(g_subAbortCalls == 0 && g_processPedCalls == 0);

    // MakeAbortable priority 2: forwards, runs stack task,
    // ignores both false results.
    g_registerCalls = 0;
    assert(task->MakeAbortable(
        Ped(), 2, reinterpret_cast<const CEvent*>(&eventByte)));
    assert(g_subAbortCalls == 1 && g_subAbortPriority == 2);
    assert(g_subAbortEvent == &eventByte);
    assert(g_processPedCalls == 1);
    assert(g_processVehicle == g_vehicle.b);
    assert(g_processDoor == 8);
    assert(g_simpleCtorCalls == 1 && g_simpleDtorCalls == 1);
    assert(g_registerCalls == 1); // stack task's vehicle ref
    assert(g_cleanupCalls == 1);  // ... cleaned up in its dtor
    delete task;
    assert(g_cleanupCalls == 2);

    // MakeAbortable with null vehicle: no register/cleanup
    // for the stack task.
    Reset();
    task = MakeTask(8, false, false);
    assert(task->MakeAbortable(Ped(), 2, nullptr));
    assert(g_processPedCalls == 1);
    assert(g_processVehicle == nullptr);
    assert(g_registerCalls == 0 && g_cleanupCalls == 0);
    delete task;

    std::printf("test_task_complex_car_slow_be_dragged_out: ok\n");
    return 0;
}
