// Host tests for CTaskSimpleWaitUntilPedIsInCar
// (source/game/Task/TaskSimpleWaitUntilPedIsInCar.cpp).
// Fake peds are raw buffers: target +0x538 task-manager
// holder ptr, +0x585 flag byte (bit 0 in vehicle), +0x590
// flag byte (bit 3). Recording fakes for every external;
// stubs for already-reversed symbols are weak (attribute in
// front of the out-of-line definition), base/not-yet-
// reversed ones are strong and live only here (they must
// beat the weak inert stubs in tests/collision_stubs.cpp).
// No libc/libm/std:: or global new/delete stubs, and no
// stub for this class's own vtable/typeinfo; the base
// class CTaskSimple typeinfo storage is provided like the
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

#include "game/Task/TaskSimpleWaitUntilPedIsInCar.h"

namespace {
struct Raw {
    alignas(8) char b[0x600];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value,
                sizeof(T));
}

using Self = CTaskSimpleWaitUntilPedIsInCar;

Raw g_ped, g_target, g_holder, g_holder2;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CPed* Target() { return reinterpret_cast<CPed*>(g_target.b); }

int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
void* g_cleanupEntity = nullptr;
void** g_cleanupRef = nullptr;
int g_setMoveCalls = 0;
void* g_setMovePed = nullptr;
int32 g_setMoveState = -1;
std::vector<int32> g_findTypes;
std::vector<const void*> g_findManagers;
bool g_found800 = false, g_found807 = false;
bool g_swapHolderOnFind = false;
int g_isPlayerCalls = 0;
uint8 g_isPlayerResult = 0;
std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0;

void ResetRecords() {
    g_baseCtorCalls = g_baseDtorCalls = 0;
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = g_cleanupEntity = nullptr;
    g_registerRef = g_cleanupRef = nullptr;
    g_setMoveCalls = 0;
    g_setMovePed = nullptr;
    g_setMoveState = -1;
    g_findTypes.clear();
    g_findManagers.clear();
    g_found800 = g_found807 = false;
    g_swapHolderOnFind = false;
    g_isPlayerCalls = 0;
    g_isPlayerResult = 0;
    g_allocSizes.clear();
    g_deleteCalls = 0;
}

// Target with holder set and the two flag bytes as given.
CPed* MakeTarget(uint8 flags585, uint8 flags590) {
    std::memset(g_target.b, 0, sizeof(g_target.b));
    Put<void*>(g_target.b, 0x538, g_holder.b);
    Put<uint8>(g_target.b, 0x585, flags585);
    Put<uint8>(g_target.b, 0x590, flags590);
    return Target();
}
} // namespace

extern "C" {
// Base class typeinfo storage (not this class's).
char g_taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");

// --- strong stubs (base / not yet reversed) ---------------
void FakeBaseCtor(void*) asm("_ZN11CTaskSimpleC2Ev");
void FakeBaseCtor(void* self) {
    ++g_baseCtorCalls;
    Put<void*>(self, 8, nullptr); // m_pParent
}
void FakeBaseDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void FakeBaseDtor(void*) { ++g_baseDtorCalls; }
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimpleTask(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimpleTask(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }

// --- weak stubs (already reversed) ------------------------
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
__attribute__((weak)) void FakeSetMoveState(void* ped,
                                            int32 moveState)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
__attribute__((weak)) void FakeSetMoveState(void* ped,
                                            int32 moveState) {
    ++g_setMoveCalls;
    g_setMovePed = ped;
    g_setMoveState = moveState;
}
__attribute__((weak)) uint8 FakeIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) uint8 FakeIsPlayer(const void*) {
    ++g_isPlayerCalls;
    return g_isPlayerResult;
}
__attribute__((weak)) void* FakeFindActiveTaskByType(
    const void* taskManager, int32 type)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
__attribute__((weak)) void* FakeFindActiveTaskByType(
    const void* taskManager, int32 type) {
    g_findManagers.push_back(taskManager);
    g_findTypes.push_back(type);
    if (g_swapHolderOnFind && type == 800)
        Put<void*>(g_target.b, 0x538, g_holder2.b);
    if (type == 800)
        return g_found800 ? g_holder.b : nullptr;
    if (type == 807)
        return g_found807 ? g_holder.b : nullptr;
    return nullptr;
}
__attribute__((weak)) void* FakeTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* FakeTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // expose uninitialised fields
    return p;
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
} // extern "C"

int main() {
    ResetRecords();
    CPed* target = MakeTarget(0, 0);

    // Ctor with target: reference registered on
    // &m_pTargetPed, walking flag cleared, type 833.
    alignas(8) char raw[0x20];
    std::memset(raw, 0xAB, sizeof(raw));
    Self* task = ::new (raw) Self(target);
    assert(g_baseCtorCalls == 1);
    assert(task->m_pTargetPed == target);
    assert(!task->m_bIsWalkingToDoor);
    assert(g_registerCalls == 1 &&
           g_registerEntity == target &&
           g_registerRef ==
               reinterpret_cast<void**>(&task->m_pTargetPed));
    assert(task->GetTaskType() == 833);

    // MakeAbortable always true, arguments unused.
    assert(task->MakeAbortable(Ped(), 0, nullptr));
    assert(task->MakeAbortable(nullptr, -5, nullptr));

    // Type 800 found: walking set, result is bInVehicle
    // bit 0 only; no 807 lookup, no IsPlayer.
    ResetRecords();
    MakeTarget(0xFE, 0xFF); // every bit but bInVehicle
    g_found800 = true;
    assert(!task->ProcessPed(Ped()));
    assert(g_setMoveCalls == 1 && g_setMovePed == Ped() &&
           g_setMoveState == 1);
    assert(task->m_bIsWalkingToDoor);
    assert(g_findTypes == std::vector<int32>{800});
    assert(g_findManagers.size() == 1 &&
           g_findManagers[0] == g_holder.b + 8);
    assert(g_isPlayerCalls == 0);
    MakeTarget(0x01, 0);
    assert(task->ProcessPed(Ped()));

    // Type 800 absent but already walking: true at once,
    // even a raw nonzero byte counts (quirk).
    ResetRecords();
    MakeTarget(0, 0);
    assert(task->ProcessPed(Ped())); // walking still true
    assert(g_findTypes == std::vector<int32>{800});
    Put<uint8>(task, 0x18, 0x7F);
    assert(task->ProcessPed(Ped()));
    assert(g_findTypes == (std::vector<int32>{800, 800}));
    assert(g_isPlayerCalls == 0);
    task->m_bIsWalkingToDoor = false;

    // Type 807 found: true, walking stays false, holder
    // reloaded between the two lookups (quirk).
    ResetRecords();
    MakeTarget(0, 0);
    g_found807 = true;
    g_swapHolderOnFind = true;
    assert(task->ProcessPed(Ped()));
    assert(!task->m_bIsWalkingToDoor);
    assert(g_findTypes == (std::vector<int32>{800, 807}));
    assert(g_findManagers[0] == g_holder.b + 8);
    assert(g_findManagers[1] == g_holder2.b + 8);
    assert(g_isPlayerCalls == 0);

    // Neither task, player target (bit 0 of IsPlayer only):
    // result is bInVehicle even with bit 3 set, walking
    // stays false.
    ResetRecords();
    MakeTarget(0, 0x08);
    g_isPlayerResult = 0x03;
    assert(!task->ProcessPed(Ped()));
    assert(!task->m_bIsWalkingToDoor);
    MakeTarget(0x01, 0x08);
    assert(task->ProcessPed(Ped()));
    assert(g_isPlayerCalls == 2);

    // Neither task, non-player (IsPlayer 0xFE): bit 3
    // clear returns bInVehicle, bit 3 set returns true.
    ResetRecords();
    g_isPlayerResult = 0xFE;
    MakeTarget(0, 0xF7); // every bit but bit 3
    assert(!task->ProcessPed(Ped()));
    MakeTarget(0x01, 0);
    assert(task->ProcessPed(Ped()));
    MakeTarget(0, 0x08);
    assert(task->ProcessPed(Ped()));
    assert(!task->m_bIsWalkingToDoor);

    // Null holder: address 8 passed as task manager
    // (quirk), lookup still decides.
    ResetRecords();
    MakeTarget(0x01, 0);
    Put<void*>(g_target.b, 0x538, nullptr);
    g_found800 = true;
    assert(task->ProcessPed(Ped()));
    assert(g_findManagers.size() == 1 &&
           g_findManagers[0] ==
               reinterpret_cast<const void*>(
                   static_cast<std::uintptr_t>(8)));
    task->m_bIsWalkingToDoor = false;

    // Clone: 0x20 alloc, target copied and re-registered,
    // walking reset instead of copied (quirk); deleting it
    // cleans up + base dtor + operator delete.
    task->m_bIsWalkingToDoor = true;
    ResetRecords();
    CTask* clone = task->Clone();
    assert(clone != nullptr && clone != task);
    assert(g_allocSizes == std::vector<std::size_t>{0x20});
    Self* cloneSelf = static_cast<Self*>(clone);
    assert(cloneSelf->m_pTargetPed == target);
    assert(!cloneSelf->m_bIsWalkingToDoor);
    assert(g_registerCalls == 1 &&
           g_registerEntity == target &&
           g_registerRef ==
               reinterpret_cast<void**>(
                   &cloneSelf->m_pTargetPed));
    assert(clone->GetTaskType() == 833);
    delete clone;
    assert(g_cleanupCalls == 1 && g_cleanupEntity == target);
    assert(g_baseDtorCalls == 1 && g_deleteCalls == 1);

    // Explicit dtor cleans up the reference once and runs
    // the base dtor.
    ResetRecords();
    task->~Self();
    assert(g_cleanupCalls == 1 && g_cleanupEntity == target &&
           g_cleanupRef ==
               reinterpret_cast<void**>(&task->m_pTargetPed));
    assert(g_baseDtorCalls == 1);

    // Null target: no register/cleanup, ProcessPed still
    // calls SetMoveState(1) then returns true with no
    // lookups (quirk).
    ResetRecords();
    alignas(8) char nullRaw[0x20];
    Self* nullTask = ::new (nullRaw) Self(nullptr);
    assert(g_registerCalls == 0);
    assert(nullTask->m_pTargetPed == nullptr);
    assert(!nullTask->m_bIsWalkingToDoor);
    assert(nullTask->ProcessPed(Ped()));
    assert(g_setMoveCalls == 1 && g_setMoveState == 1);
    assert(g_findTypes.empty() && g_isPlayerCalls == 0);
    nullTask->~Self();
    assert(g_cleanupCalls == 0 && g_baseDtorCalls == 1);

    std::printf(
        "test_task_simple_wait_until_ped_is_in_car: OK\n");
    return 0;
}
