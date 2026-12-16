// Host tests for
// CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse
// (source/game/Task/
// TaskSimpleCarGoToPointNearDoorUntilDoorNotInUse.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of the
// out-of-line definition), the rest are strong and live only
// here (base CTaskSimple/CTask and unmapped GoToPoint stubs
// must beat the weak inert ones in tests/collision_stubs.cpp).
// No libc/libm/std:: stubs and no vtable/typeinfo stub for the
// class under test; the base-class typeinfo is provided like
// the other task tests. Reversed != verified: these tests pin
// the behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleCarGoToPointNearDoorUntilDoorNotInUse.h"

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

Raw g_vehicle, g_matrix, g_ped;
std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0;
int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
// GoToPoint fake (unmapped external).
int g_goToCtorCalls = 0;
void* g_goToSelf = nullptr;
int32 g_goToMoveState = -99;
CVector g_goToTarget;
float g_goToRadius = -1.0f;
bool g_goToA = true, g_goToB = true;
int g_goToProcessCalls = 0;
void* g_goToProcessSelf = nullptr;
void* g_goToProcessPed = nullptr;
bool g_goToProcessResult = false;
int g_goToDeleteCalls = 0;
// Wait fake (already reversed).
int g_waitCtorCalls = 0;
void* g_waitSelf = nullptr;
void* g_waitVehicle = nullptr;
int32 g_waitDoor = -99, g_waitOpposite = -99;
int g_waitProcessCalls = 0;
void* g_waitProcessSelf = nullptr;
void* g_waitProcessPed = nullptr;
bool g_waitProcessResult = false;
int g_waitDeleteCalls = 0;
// GetPositionToOpenCarDoor fake (already reversed).
int g_doorPosCalls = 0;
const void* g_doorPosVehicle = nullptr;
int32 g_doorPosDoor = -99;
CVector g_doorPos;
// StandStill fakes (already reversed), order via sequence.
int g_seq = 0;
int g_standCtorSeq = 0, g_standProcessSeq = 0, g_standDtorSeq = 0;
void* g_standSelf = nullptr;
int32 g_standDuration = 0;
bool g_standForever = true, g_standTillStopped = true;
float g_standDelta = -1.0f;
void* g_standProcessPed = nullptr;

bool FakeGoToProcess(void* self, void* ped) {
    ++g_goToProcessCalls;
    g_goToProcessSelf = self;
    g_goToProcessPed = ped;
    return g_goToProcessResult;
}
void FakeGoToDelete(void* self) {
    ++g_goToDeleteCalls;
    std::free(self);
}
bool FakeWaitProcess(void* self, void* ped) {
    ++g_waitProcessCalls;
    g_waitProcessSelf = self;
    g_waitProcessPed = ped;
    return g_waitProcessResult;
}
void FakeWaitDelete(void* self) {
    ++g_waitDeleteCalls;
    std::free(self);
}
// Fake subtask vtables: slot 1 deleting dtor, slot 9
// ProcessPed (TERAMATI slots in the original).
void* g_goToVtable[11] = {};
void* g_waitVtable[11] = {};

void ResetFakes() {
    for (Raw* r : {&g_vehicle, &g_matrix, &g_ped})
        std::memset(r->b, 0, sizeof(r->b));
    g_allocSizes.clear();
    g_deleteCalls = 0;
    g_baseCtorCalls = g_baseDtorCalls = 0;
    g_goToCtorCalls = g_goToProcessCalls = g_goToDeleteCalls = 0;
    g_goToSelf = g_goToProcessSelf = g_goToProcessPed = nullptr;
    g_goToMoveState = -99;
    g_goToTarget = CVector();
    g_goToRadius = -1.0f;
    g_goToA = g_goToB = true;
    g_goToProcessResult = false;
    g_waitCtorCalls = g_waitProcessCalls = g_waitDeleteCalls = 0;
    g_waitSelf = g_waitVehicle = nullptr;
    g_waitProcessSelf = g_waitProcessPed = nullptr;
    g_waitDoor = g_waitOpposite = -99;
    g_waitProcessResult = false;
    g_doorPosCalls = 0;
    g_doorPosVehicle = nullptr;
    g_doorPosDoor = -99;
    g_doorPos = CVector();
    g_seq = 0;
    g_standCtorSeq = g_standProcessSeq = g_standDtorSeq = 0;
    g_standSelf = g_standProcessPed = nullptr;
    g_standDuration = 0;
    g_standForever = g_standTillStopped = true;
    g_standDelta = -1.0f;
    g_goToVtable[1] = reinterpret_cast<void*>(&FakeGoToDelete);
    g_goToVtable[9] = reinterpret_cast<void*>(&FakeGoToProcess);
    g_waitVtable[1] = reinterpret_cast<void*>(&FakeWaitDelete);
    g_waitVtable[9] = reinterpret_cast<void*>(&FakeWaitProcess);
    // Vehicle with matrix: pos at matrix+0x30.
    Put<void*>(g_vehicle.b, 0x18, g_matrix.b);
    Put<CVector>(g_matrix.b, 0x30, CVector(10.0f, 20.0f, 30.0f));
    Put<CVector>(g_vehicle.b, 0x8, CVector(1.0f, 2.0f, 3.0f));
}
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
using Self = CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse;
} // namespace

extern "C" {
// Strong: base not reversed yet / weak inert stubs exist in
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
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return true; }
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
// Strong: CTaskSimpleGoToPoint not reversed yet.
void FakeGoToCtor(void* self, int32 moveState,
                  const CVector& target, float radius, bool a,
                  bool b)
    asm("_ZN20CTaskSimpleGoToPointC1EiRK7CVectorfbb");
void FakeGoToCtor(void* self, int32 moveState,
                  const CVector& target, float radius, bool a,
                  bool b) {
    ++g_goToCtorCalls;
    g_goToSelf = self;
    g_goToMoveState = moveState;
    g_goToTarget = target;
    g_goToRadius = radius;
    g_goToA = a;
    g_goToB = b;
    Put<void*>(self, 0, g_goToVtable);
    Put<void*>(self, 8, nullptr);
    Put<int32>(self, 0x10, moveState);
    Put<CVector>(self, 0x14, target);
    Put<float>(self, 0x20, radius);
    Put<uint8>(self, 0x24, 0);
}

// Weak: already reversed.
__attribute__((weak)) void FakeWaitCtor(void* self, void* vehicle,
                                        int32 door,
                                        int32 opposite)
    asm("_ZN37CTaskSimpleCarWaitForDoorNotToBeInUseC1EP8CVehicleii");
__attribute__((weak)) void FakeWaitCtor(void* self, void* vehicle,
                                        int32 door,
                                        int32 opposite) {
    ++g_waitCtorCalls;
    g_waitSelf = self;
    g_waitVehicle = vehicle;
    g_waitDoor = door;
    g_waitOpposite = opposite;
    Put<void*>(self, 0, g_waitVtable);
    Put<void*>(self, 8, nullptr);
    Put<void*>(self, 0x10, vehicle);
    Put<int32>(self, 0x18, door);
    Put<int32>(self, 0x1C, opposite);
}
__attribute__((weak)) CVector FakeDoorPos(const void* vehicle,
                                           int32 door)
    asm("_ZN13CCarEnterExit24GetPositionToOpenCarDoorERK8CVehiclei");
__attribute__((weak)) CVector FakeDoorPos(const void* vehicle,
                                           int32 door) {
    ++g_doorPosCalls;
    g_doorPosVehicle = vehicle;
    g_doorPosDoor = door;
    return g_doorPos;
}
__attribute__((weak)) void FakeStandCtor(void* self,
                                         int32 duration,
                                         bool forever,
                                         bool tillStopped,
                                         float delta)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
__attribute__((weak)) void FakeStandCtor(void* self,
                                         int32 duration,
                                         bool forever,
                                         bool tillStopped,
                                         float delta) {
    g_standCtorSeq = ++g_seq;
    g_standSelf = self;
    g_standDuration = duration;
    g_standForever = forever;
    g_standTillStopped = tillStopped;
    g_standDelta = delta;
}
__attribute__((weak)) bool FakeStandProcess(void* self, void* ped)
    asm("_ZN21CTaskSimpleStandStill10ProcessPedEP4CPed");
__attribute__((weak)) bool FakeStandProcess(void* self, void* ped) {
    g_standProcessSeq = ++g_seq;
    assert(self == g_standSelf);
    g_standProcessPed = ped;
    return false; // result must be ignored by the caller
}
__attribute__((weak)) void FakeStandDtor(void* self)
    asm("_ZN21CTaskSimpleStandStillD1Ev");
__attribute__((weak)) void FakeStandDtor(void* self) {
    g_standDtorSeq = ++g_seq;
    assert(self == g_standSelf);
}
} // extern "C"

// Strong data: CTaskSimpleGoTo not reversed yet, weak inert
// stub in tests/collision_stubs.cpp. Value 0.5 TERAMATI.
float CTaskSimpleGoTo::ms_fTargetRadius = 0.5f;

// Base typeinfo, like the other task tests.
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");

int main() {
    // Ctor / GetTaskType / MakeAbortable / Clone / dtor.
    ResetFakes();
    {
        Self task(Vehicle(), 10, CVector(4.0f, 5.0f, 6.0f), 7);
        assert(g_baseCtorCalls == 1);
        assert((g_allocSizes ==
                std::vector<std::size_t>{0x38, 0x20}));
        assert(g_goToCtorCalls == 1);
        assert(g_goToSelf == task.m_pTaskGoToPoint);
        assert(g_goToMoveState == 7);
        assert(g_goToTarget.x == 4.0f && g_goToTarget.y == 5.0f &&
               g_goToTarget.z == 6.0f);
        assert(g_goToRadius == 0.5f);
        assert(!g_goToA && !g_goToB);
        assert(g_waitCtorCalls == 1);
        assert(g_waitSelf == task.m_pTaskWaitForDoor);
        assert(g_waitVehicle == g_vehicle.b);
        assert(g_waitDoor == 10);
        assert(g_waitOpposite == 0);
        assert(task.GetTaskType() == 828);
        assert(task.MakeAbortable(Ped(), 0, nullptr));
        assert(task.MakeAbortable(nullptr, 99, nullptr));

        g_allocSizes.clear();
        CTask* cloneBase = task.Clone();
        assert((g_allocSizes ==
                std::vector<std::size_t>{0x20, 0x38, 0x20}));
        Self* clone = static_cast<Self*>(cloneBase);
        assert(clone != &task);
        assert(clone->m_pTaskWaitForDoor->m_pTargetVehicle ==
               Vehicle());
        assert(clone->m_pTaskWaitForDoor->m_iTargetDoor == 10);
        assert(clone->m_pTaskGoToPoint->m_nMoveState == 7);
        assert(clone->m_pTaskGoToPoint->m_vecTarget.x == 4.0f);
        assert(clone->m_pTaskGoToPoint->m_vecTarget.y == 5.0f);
        assert(clone->m_pTaskGoToPoint->m_vecTarget.z == 6.0f);
        delete cloneBase; // D0 + operator delete
        assert(g_goToDeleteCalls == 1);
        assert(g_waitDeleteCalls == 1);
        assert(g_deleteCalls == 1);
    }
    assert(g_goToDeleteCalls == 2);
    assert(g_waitDeleteCalls == 2);
    assert(g_baseDtorCalls == 2);

    // Dtor with null subtasks deletes nothing.
    ResetFakes();
    {
        Self task(Vehicle(), 8, CVector(), 4);
        void* goTo = task.m_pTaskGoToPoint;
        void* wait = task.m_pTaskWaitForDoor;
        task.m_pTaskGoToPoint = nullptr;
        task.m_pTaskWaitForDoor = nullptr;
        // (dtor runs at scope end)
        std::free(goTo);
        std::free(wait);
    }
    assert(g_goToDeleteCalls == 0);
    assert(g_waitDeleteCalls == 0);

    // ComputeTarget with matrix: veh (10,20,30), door
    // (12,18,33) -> reflected (14,16,36).
    ResetFakes();
    {
        Self task(Vehicle(), 9, CVector(), 4);
        g_doorPos = CVector(12.0f, 18.0f, 33.0f);
        CVector out;
        task.ComputeTarget(out);
        assert(g_doorPosCalls == 1);
        assert(g_doorPosVehicle == g_vehicle.b);
        assert(g_doorPosDoor == 9);
        assert(out.x == 14.0f && out.y == 16.0f && out.z == 36.0f);
        // Without matrix the position at vehicle+0x8 is used:
        // veh (1,2,3), door (12,18,33) -> (23,34,63).
        Put<void*>(g_vehicle.b, 0x18, nullptr);
        task.ComputeTarget(out);
        assert(out.x == 23.0f && out.y == 34.0f && out.z == 63.0f);
    }

    // ProcessPed: stale target rewritten (flags masked),
    // go-to unfinished -> wait result returned.
    ResetFakes();
    {
        Self task(Vehicle(), 11, CVector(0.0f, 0.0f, 0.0f), 4);
        task.m_pTaskGoToPoint->m_nFlags = 0xFF;
        task.m_pTaskGoToPoint->m_fRadius = 9.0f;
        g_doorPos = CVector(12.0f, 18.0f, 33.0f);
        g_goToProcessResult = false;
        g_waitProcessResult = true;
        const bool done = task.ProcessPed(Ped());
        assert(done);
        assert(task.m_pTaskGoToPoint->m_vecTarget.x == 14.0f);
        assert(task.m_pTaskGoToPoint->m_vecTarget.y == 16.0f);
        assert(task.m_pTaskGoToPoint->m_vecTarget.z == 36.0f);
        assert(task.m_pTaskGoToPoint->m_fRadius == 0.5f);
        assert(task.m_pTaskGoToPoint->m_nFlags == 0xF0);
        assert(g_goToProcessCalls == 1);
        assert(g_goToProcessSelf == task.m_pTaskGoToPoint);
        assert(g_goToProcessPed == g_ped.b);
        assert(g_waitProcessCalls == 1);
        assert(g_waitProcessSelf == task.m_pTaskWaitForDoor);
        assert(g_waitProcessPed == g_ped.b);
        assert(g_standCtorSeq == 0);

        // Radius-only mismatch also rewrites and re-masks.
        task.m_pTaskGoToPoint->m_fRadius = 0.25f;
        task.m_pTaskGoToPoint->m_nFlags = 0x0F;
        g_waitProcessResult = false;
        const bool done2 = task.ProcessPed(Ped());
        assert(!done2);
        assert(task.m_pTaskGoToPoint->m_fRadius == 0.5f);
        assert(task.m_pTaskGoToPoint->m_nFlags == 0x20);
    }

    // ProcessPed: target already exact -> no rewrite; go-to
    // finished -> stack stand-still processed once, true
    // returned, wait not consulted.
    ResetFakes();
    {
        Self task(Vehicle(), 8, CVector(14.0f, 16.0f, 36.0f), 4);
        task.m_pTaskGoToPoint->m_nFlags = 0xAB;
        g_doorPos = CVector(12.0f, 18.0f, 33.0f);
        g_goToProcessResult = true;
        const bool done = task.ProcessPed(Ped());
        assert(done);
        assert(task.m_pTaskGoToPoint->m_nFlags == 0xAB);
        assert(g_waitProcessCalls == 0);
        assert(g_standCtorSeq == 1);
        assert(g_standProcessSeq == 2);
        assert(g_standDtorSeq == 3);
        assert(g_standDuration == -1);
        assert(!g_standForever && !g_standTillStopped);
        assert(g_standDelta == 8.0f);
        assert(g_standProcessPed == g_ped.b);
    }

    std::printf("all tests passed\n");
    return 0;
}
