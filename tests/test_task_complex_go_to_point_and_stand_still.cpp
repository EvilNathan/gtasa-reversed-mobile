// Host tests for CTaskComplexGoToPointAndStandStill
// (source/game/Task/TaskComplexGoToPointAndStandStill.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front),
// the rest are strong and live only here. No
// libc/libm/std:: stubs and no vtable/typeinfo stub for
// this class; the base-class typeinfo is provided like
// the other task tests. Reversed != verified: these
// tests pin the behaviour read from the disassembly, not
// device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <new>
#include <vector>

#include "game/Task/TaskComplexGoToPointAndStandStill.h"

namespace {
using Task = CTaskComplexGoToPointAndStandStill;

struct Raw {
    alignas(8) char b[0x1000];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value,
                sizeof(T));
}
template <typename T>
T Get(const void* p, int offset) {
    T value;
    std::memcpy(&value, static_cast<const char*>(p) + offset,
                sizeof(T));
    return value;
}
bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }

Raw g_ped, g_matrix, g_sub;
void* g_subVtable[16];
int g_subType = 900;
bool g_subAbort = true;
int g_subAbortCalls = 0, g_subAbortPriority = -1;
const void* g_subAbortEvent = nullptr;
int32 FakeSubType(const void*) { return g_subType; }
bool FakeSubAbort(const void*, void*, int32 priority,
                  const void* event) {
    ++g_subAbortCalls;
    g_subAbortPriority = priority;
    g_subAbortEvent = event;
    return g_subAbort;
}

std::vector<std::size_t> g_allocSizes;
int g_taskDeletes = 0, g_simpleCtorCalls = 0;
int g_standStillCalls = 0, g_standStillTime = -1;
bool g_standStillFlags[2] = {};
float g_standStillRadius = 0;
int g_leaveCarCalls = 0;
void* g_leaveCarVehicle = nullptr;
int g_leaveCarA = -1;
bool g_leaveCarFlags[2] = {};
int g_fenceCalls = 0, g_serializeErrors = 0;
std::vector<uint8> g_save, g_load;
std::size_t g_loadPos = 0;

CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CTask* Sub() { return reinterpret_cast<CTask*>(g_sub.b); }

void ResetFakes() {
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_matrix.b, 0, sizeof(g_matrix.b));
    std::memset(g_sub.b, 0, sizeof(g_sub.b));
    for (auto& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
    g_subType = 900;
    g_subAbort = true;
    g_subAbortCalls = 0;
    g_subAbortPriority = -1;
    g_subAbortEvent = nullptr;
    g_allocSizes.clear();
    g_taskDeletes = 0;
    g_simpleCtorCalls = 0;
    g_standStillCalls = 0;
    g_leaveCarCalls = 0;
    g_fenceCalls = 0;
    g_serializeErrors = 0;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    // Ped at origin via inline position (no matrix).
    Put<CVector>(g_ped.b, 0x8, CVector(0, 0, 0));
}

void SetPedPos(float x, float y, float z) {
    Put<CVector>(g_ped.b, 0x8, CVector(x, y, z));
}
} // namespace

// Base-class typeinfo, like the other task tests.
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
extern uint8 useDataFenceStub asm("UseDataFence");
uint8 useDataFenceStub = 0;

// --- weak stubs (already reversed) -------------------------
extern "C" {
__attribute__((weak)) float timeStepStub
    asm("_ZN6CTimer12ms_fTimeStepE") = 1.0f;
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
__attribute__((weak)) void StubLoad(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoad(void* data, int32 size) {
    std::memcpy(data, g_load.data() + g_loadPos,
                static_cast<std::size_t>(size));
    g_loadPos += static_cast<std::size_t>(size);
}
} // extern "C"

// --- strong stubs (not yet reversed) -----------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) {
    ++g_taskDeletes;
    std::free(p);
}
void StubSimpleCtor(void*) asm("_ZN11CTaskSimpleC2Ev");
void StubSimpleCtor(void*) { ++g_simpleCtorCalls; }
void StubStandStill(void*, int32 time, bool a, bool b,
                    float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStill(void*, int32 time, bool a, bool b,
                    float radius) {
    ++g_standStillCalls;
    g_standStillTime = time;
    g_standStillFlags[0] = a;
    g_standStillFlags[1] = b;
    g_standStillRadius = radius;
}
void StubLeaveCar(void*, void* vehicle, int32 a, bool b,
                  bool c)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
void StubLeaveCar(void*, void* vehicle, int32 a, bool b,
                  bool c) {
    ++g_leaveCarCalls;
    g_leaveCarVehicle = vehicle;
    g_leaveCarA = a;
    g_leaveCarFlags[0] = b;
    g_leaveCarFlags[1] = c;
}
void StubAddFence() asm("_Z12AddDataFencev");
void StubAddFence() {
    ++g_fenceCalls;
    g_save.push_back(0x34);
    g_save.push_back(0x12);
}
void StubSerializeError(int32, int32)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32, int32) { ++g_serializeErrors; }
void StubComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) {}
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
} // extern "C"

namespace {

void TestCtorCloneDtor() {
    ResetFakes();
    assert(Near(Task::ms_fTargetRadius, 0.5f));
    assert(Near(Task::ms_fSlowDownDistance, 2.0f));
    alignas(8) char buf[sizeof(Task)];
    std::memset(buf, 0xFF, sizeof(buf));
    Task* task = ::new (buf) Task(4, CVector(1, 2, 3), 0.5f,
                                  2.0f, true, false);
    assert(task->GetTaskType() == 903);
    assert(task->m_iMoveState == 4);
    assert(Near(task->m_vTarget.x, 1));
    assert(Near(task->m_fTargetRadius, 0.5f));
    assert(Near(task->m_fSlowDownDistance, 2.0f));
    assert(task->m_bMustOverShootTarget);
    assert(!task->m_bStopExactly);
    assert(task->m_bNewTarget);
    // Untouched flag bits/pad keep the allocation bytes.
    assert(task->m_bTrackingEntity);
    assert(task->m_bWasSuccessful);
    assert(Get<uint8>(buf, 0x31) == 0xFF);

    // stopExactly: clears mustOverShoot, raises radius,
    // zeroes slow-down. Move state >= 5 floor is 1.0.
    Task exact(6, CVector(1, 0, 0), 0.25f, 3.0f, true, true);
    assert(!exact.m_bMustOverShootTarget);
    assert(exact.m_bStopExactly);
    assert(Near(exact.m_fTargetRadius, 1.0f));
    assert(Near(exact.m_fSlowDownDistance, 0.0f));
    Task exactSlow(4, CVector(1, 0, 0), 0.25f, 3.0f, false,
                   true);
    assert(Near(exactSlow.m_fTargetRadius, 0.5f));
    Task exactBig(7, CVector(1, 0, 0), 2.5f, 3.0f, false,
                  true);
    assert(Near(exactBig.m_fTargetRadius, 2.5f));

    // SetTarget drops a radius-only change (quirk).
    exact.SetTarget(exact.m_vTarget, 9.0f, 0.0f, false);
    assert(Near(exact.m_fTargetRadius, 1.0f));

    Task* cloned = static_cast<Task*>(task->Clone());
    assert(g_allocSizes.back() == 0x38);
    assert(cloned->m_iMoveState == 4);
    assert(Near(cloned->m_vTarget.z, 3));
    assert(cloned->m_bMustOverShootTarget);
    assert(!cloned->m_bStopExactly);
    delete cloned;
    assert(g_taskDeletes == 1);
    task->~Task();
}

void TestCreateSubTask() {
    ResetFakes();
    Task task(4, CVector(10, 0, 0), 0.5f, 2.0f, true, false);
    task.m_bTrackingEntity = true;

    // 202 pause, inline-constructed.
    CTask* pause = task.CreateSubTask(202, Ped());
    assert(g_allocSizes.back() == 0x20);
    assert(g_simpleCtorCalls == 1);
    assert(Get<void*>(pause, 0x10) == nullptr);
    assert(Get<uint16>(pause, 0x18) == 0);
    assert(Get<int32>(pause, 0x1C) == 1);
    std::free(pause);

    // 900 go to point, inline-constructed; flag bytes keep
    // the 0xAB allocation bits outside the written masks.
    CTask* go = task.CreateSubTask(900, Ped());
    assert(g_allocSizes.back() == 0x38);
    assert(Get<int32>(go, 0x10) == 4);
    assert(Near(Get<CVector>(go, 0x14).x, 10));
    assert(Near(Get<float>(go, 0x20), 0.5f));
    assert(Get<uint8>(go, 0x24) == (0xAB & 0xC0));
    assert(Get<uint8>(go, 0x25) ==
           ((0xAB & ~0x1F) | 0x08 | 0x10));
    std::free(go);

    // Move state 7 far away stays 7, inside 10m drops to
    // 6, inside the slow-down distance drops to 4.
    Task sprint(7, CVector(100, 0, 0), 0.5f, 2.0f, false,
                false);
    CTask* far = sprint.CreateSubTask(900, Ped());
    assert(Get<int32>(far, 0x10) == 7);
    std::free(far);
    SetPedPos(95, 0, 0);
    CTask* mid = sprint.CreateSubTask(900, Ped());
    assert(Get<int32>(mid, 0x10) == 6);
    std::free(mid);
    SetPedPos(99, 0, 0);
    CTask* nearTask = sprint.CreateSubTask(900, Ped());
    assert(Get<int32>(nearTask, 0x10) == 4);
    std::free(nearTask);
    // Move state 6: huge threshold, always 6 or 4.
    Task run(6, CVector(100, 0, 0), 0.5f, 2.0f, false,
             false);
    SetPedPos(0, 0, 0);
    CTask* runFar = run.CreateSubTask(900, Ped());
    assert(Get<int32>(runFar, 0x10) == 6);
    std::free(runFar);

    // 203 plain stand still.
    CTask* stand = task.CreateSubTask(203, Ped());
    assert(g_allocSizes.back() == 0x28);
    assert(g_standStillTime == 1);
    assert(!g_standStillFlags[0] && !g_standStillFlags[1]);
    assert(Near(g_standStillRadius, 8.0f));
    std::free(stand);

    // 704 leave car with the ped's vehicle.
    Put<void*>(g_ped.b, 0x708, g_matrix.b);
    CTask* leave = task.CreateSubTask(704, Ped());
    assert(g_allocSizes.back() == 0x50);
    assert(g_leaveCarVehicle == g_matrix.b);
    assert(g_leaveCarA == 0);
    assert(!g_leaveCarFlags[0] && g_leaveCarFlags[1]);
    std::free(leave);

    assert(task.CreateSubTask(1302, Ped()) == nullptr);
    assert(task.CreateSubTask(999, Ped()) == nullptr);
}

void TestStopExactlyStandStill() {
    ResetFakes();
    Task task(4, CVector(10, 0, 0), 0.5f, 2.0f, false, true);
    task.m_pSubTask = Sub();
    g_subType = 900;
    // Matrix present: forward +x, position at origin.
    Put<void*>(g_ped.b, 0x18, g_matrix.b);
    Put<CVector>(g_matrix.b, 0x10, CVector(1, 0, 0));
    Put<CVector>(g_matrix.b, 0x30, CVector(0, 0, 0));
    Put<float>(g_ped.b, 0x638, 10.0f);
    // dot=10, speed=10, timeStep=1: t = 1-2 = -1,
    // radius = -50 (not clamped above).
    CTask* stand = task.CreateSubTask(203, Ped());
    assert(g_standStillTime == 2000);
    assert(!g_standStillFlags[0] && g_standStillFlags[1]);
    assert(Near(g_standStillRadius, -50.0f));
    std::free(stand);
    // Small dot: radius = 50/(1-0.2) = 62.5 -> clamped 16.
    Put<CVector>(g_matrix.b, 0x30, CVector(9, 0, 0));
    stand = task.CreateSubTask(203, Ped());
    assert(Near(g_standStillRadius, 16.0f));
    std::free(stand);
    // Dot <= 0.01: radius 16.
    Put<CVector>(g_matrix.b, 0x30, CVector(10, 0, 0));
    stand = task.CreateSubTask(203, Ped());
    assert(Near(g_standStillRadius, 16.0f));
    std::free(stand);
    // Speed < 0.01: radius 8, still the long stand-still.
    Put<float>(g_ped.b, 0x638, 0.0f);
    stand = task.CreateSubTask(203, Ped());
    assert(g_standStillTime == 2000);
    assert(Near(g_standStillRadius, 8.0f));
    std::free(stand);
    // Subtask not 900: plain stand still.
    g_subType = 203;
    stand = task.CreateSubTask(203, Ped());
    assert(g_standStillTime == 1);
    std::free(stand);
}

void TestSelectMoveState() {
    ResetFakes();
    Task task(7, CVector(0, 0, 0), 0.5f, 2.0f, false, false);
    Put<CVector>(g_sub.b, 0x14, CVector(100, 0, 0));
    auto* sub = reinterpret_cast<CTaskSimpleGoToPoint*>(g_sub.b);
    task.SelectMoveState(sub, Ped(), 2.0f, 10.0f);
    assert(Get<int32>(g_sub.b, 0x10) == 7);
    SetPedPos(95, 0, 0);
    task.SelectMoveState(sub, Ped(), 2.0f, 10.0f);
    assert(Get<int32>(g_sub.b, 0x10) == 6);
    SetPedPos(99, 0, 0);
    task.SelectMoveState(sub, Ped(), 2.0f, 10.0f);
    assert(Get<int32>(g_sub.b, 0x10) == 4);
    // NaN distance selects 4 out-of-line (quirk).
    SetPedPos(std::numeric_limits<float>::quiet_NaN(), 0, 0);
    task.SelectMoveState(sub, Ped(), 2.0f, 10.0f);
    assert(Get<int32>(g_sub.b, 0x10) == 4);
}

void TestFirstNextControl() {
    ResetFakes();
    Task task(4, CVector(10, 0, 0), 0.5f, 2.0f, false, false);
    // On foot: first subtask is 900, newTarget cleared.
    CTask* first = task.CreateFirstSubTask(Ped());
    assert(!task.m_bNewTarget);
    assert(Get<int32>(first, 0x10) == 4);
    std::free(first);
    // In vehicle (flag bit 8): first subtask is 704.
    Put<uint64>(g_ped.b, 0x584, 0x100);
    Put<void*>(g_ped.b, 0x708, g_matrix.b);
    first = task.CreateFirstSubTask(Ped());
    assert(g_leaveCarCalls == 1);
    std::free(first);

    task.m_pSubTask = Sub();
    // After 704 while still in vehicle: 1302 -> nullptr.
    g_subType = 704;
    assert(task.CreateNextSubTask(Ped()) == nullptr);
    // After 704 on foot: 900.
    Put<uint64>(g_ped.b, 0x584, 0);
    CTask* next = task.CreateNextSubTask(Ped());
    assert(next != nullptr);
    std::free(next);
    // After 900: wasSuccessful from subtask flag bit 2,
    // then 203.
    g_subType = 900;
    Put<uint8>(g_sub.b, 0x25, 0x04);
    next = task.CreateNextSubTask(Ped());
    assert(task.m_bWasSuccessful);
    assert(g_standStillTime == 1);
    std::free(next);
    Put<uint8>(g_sub.b, 0x25, 0x00);
    next = task.CreateNextSubTask(Ped());
    assert(!task.m_bWasSuccessful);
    std::free(next);
    // After 203: 1302 -> nullptr. Unknown: nullptr.
    g_subType = 203;
    assert(task.CreateNextSubTask(Ped()) == nullptr);
    g_subType = 555;
    assert(task.CreateNextSubTask(Ped()) == nullptr);

    // Control: newTarget + abortable -> first subtask.
    task.m_bNewTarget = true;
    g_subAbort = true;
    CTask* controlled = task.ControlSubTask(Ped());
    assert(g_subAbortCalls == 1);
    assert(g_subAbortPriority == 1);
    assert(g_subAbortEvent == nullptr);
    assert(controlled != Sub());
    std::free(controlled);
    // newTarget + not abortable -> keep subtask.
    task.m_bNewTarget = true;
    g_subAbort = false;
    assert(task.ControlSubTask(Ped()) == Sub());
    // No new target: 900 subtask of a sprint gets its
    // move state reselected.
    task.m_bNewTarget = false;
    Task sprint(7, CVector(100, 0, 0), 0.5f, 2.0f, false,
                false);
    sprint.m_bNewTarget = false;
    sprint.m_pSubTask = Sub();
    g_subType = 900;
    Put<CVector>(g_sub.b, 0x14, CVector(100, 0, 0));
    SetPedPos(95, 0, 0);
    assert(sprint.ControlSubTask(Ped()) == Sub());
    assert(Get<int32>(g_sub.b, 0x10) == 6);
}

void TestSerializeCreateTask() {
    ResetFakes();
    Task task(4, CVector(1, 2, 3), 0.5f, 2.0f, false, false);
    task.Serialize();
    assert(g_save.size() == 4 + 4 + 12 + 4 + 4);
    assert(Get<int32>(g_save.data(), 0) == 903);
    assert(Get<int32>(g_save.data(), 4) == 4);
    assert(Near(Get<CVector>(g_save.data(), 8).z, 3));
    assert(Near(Get<float>(g_save.data(), 20), 0.5f));
    assert(Near(Get<float>(g_save.data(), 24), 2.0f));
    assert(g_serializeErrors == 0);

    // CreateTask loads radius/slow swapped (quirk): the
    // saved radius 0.5 becomes the slow-down distance and
    // the saved slow-down 2.0 becomes the radius.
    g_load = g_save;
    g_loadPos = 4; // type already consumed by the caller
    Task* loaded = static_cast<Task*>(Task::CreateTask());
    assert(loaded->m_iMoveState == 4);
    assert(Near(loaded->m_vTarget.y, 2));
    assert(Near(loaded->m_fTargetRadius, 2.0f));
    assert(Near(loaded->m_fSlowDownDistance, 0.5f));
    assert(!loaded->m_bMustOverShootTarget);
    assert(!loaded->m_bStopExactly);
    delete loaded;
}

} // namespace

int main() {
    TestCtorCloneDtor();
    TestCreateSubTask();
    TestStopExactlyStandStill();
    TestSelectMoveState();
    TestFirstNextControl();
    TestSerializeCreateTask();
    std::printf("all tests passed\n");
    return 0;
}
