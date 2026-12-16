// Host tests for
// CTaskComplexGoToPointAndStandStillTimed
// (source/game/Task/
// TaskComplexGoToPointAndStandStillTimed.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the out-of-line definition), the rest are strong (they
// have weak inert stubs in tests/collision_stubs.cpp). No
// libc/libm/std:: stubs and no vtable/typeinfo stub for
// this class; the base-class typeinfo is weak like the
// other task tests. Reversed != verified: these tests pin
// the behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#include "game/Task/TaskComplexGoToPointAndStandStillTimed.h"

namespace {
using Task = CTaskComplexGoToPointAndStandStillTimed;
using Tail = CTaskComplexGoToPointAndStandStillTimedTail;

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

Raw g_ped, g_matrix, g_sub, g_event;
void* g_subVtable[16];
int32 g_subType = 900;
int32 g_subAbortRaw = 1;
int g_subAbortCalls = 0, g_subAbortPriority = -1;
const void* g_subAbortEvent = nullptr;
int32 FakeSubType(const void*) { return g_subType; }
int32 FakeSubAbort(const void*, void*, int32 priority,
                   const void* event) {
    ++g_subAbortCalls;
    g_subAbortPriority = priority;
    g_subAbortEvent = event;
    return g_subAbortRaw;
}

std::size_t g_allocSize = 0;
int g_taskDeletes = 0;
int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
bool g_baseCtorFlags[2] = {};
int g_createSubTaskCalls = 0, g_createSubTaskType = -1;
int g_baseControlCalls = 0;
int g_tempCalls = 0;
const void* g_tempEvent = nullptr;
bool g_isTemporary = false;
int g_findZCalls = 0;
const void* g_findZPtr = nullptr;
bool g_findZResult = true;
bool g_findZWritesZ = false;

CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CTask* Sub() { return reinterpret_cast<CTask*>(g_sub.b); }
const CEvent* Event() {
    return reinterpret_cast<const CEvent*>(g_event.b);
}
Tail& TailOf(Task& task) {
    return *reinterpret_cast<Tail*>(&task);
}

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
    g_subAbortRaw = 1;
    g_subAbortCalls = 0;
    g_subAbortPriority = -1;
    g_subAbortEvent = nullptr;
    g_allocSize = 0;
    g_taskDeletes = 0;
    g_baseCtorCalls = 0;
    g_baseDtorCalls = 0;
    g_createSubTaskCalls = 0;
    g_createSubTaskType = -1;
    g_baseControlCalls = 0;
    g_tempCalls = 0;
    g_tempEvent = nullptr;
    g_isTemporary = false;
    g_findZCalls = 0;
    g_findZPtr = nullptr;
    g_findZResult = true;
    g_findZWritesZ = false;
    Put<CVector>(g_ped.b, 0x8, CVector(0, 0, 0));
}

void ArmTimer(Task& task, int32 start, int32 duration,
              uint8 active, uint8 stopped) {
    CTaskTimer& timer = TailOf(task).m_timer;
    timer.m_iStartTime = start;
    timer.m_iDuration = duration;
    timer.m_bIsActive = active;
    timer.m_bIsStopped = stopped;
}
} // namespace

extern int32 timerNow
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
__attribute__((weak)) int32 timerNow
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
__attribute__((weak)) char baseTypeInfo[32]
    asm("_ZTI34CTaskComplexGoToPointAndStandStill");

// --- weak stubs (already reversed) -------------------------
extern "C" {
// Mimics the sibling base ctor's field writes, with the
// tracking/wasSuccessful bits and bits 5..7 left set so the
// Timed ctor's 0xE4 mask effect is observable.
__attribute__((weak)) void StubBaseCtor(
    void* self, int32 moveState, const CVector& target,
    float radius, float slow, bool must, bool stop)
    asm("_ZN34CTaskComplexGoToPointAndStandStillC2EiRK7CVector"
        "ffbb");
__attribute__((weak)) void StubBaseCtor(
    void* self, int32 moveState, const CVector& target,
    float radius, float slow, bool must, bool stop) {
    ++g_baseCtorCalls;
    g_baseCtorFlags[0] = must;
    g_baseCtorFlags[1] = stop;
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
    Put<int32>(self, 0x18, moveState);
    Put<CVector>(self, 0x1C, target);
    Put<float>(self, 0x28, radius);
    Put<float>(self, 0x2C, slow);
    Put<uint8>(self, 0x30,
               static_cast<uint8>(0xFC | (must ? 1 : 0) |
                                  (stop ? 2 : 0)));
}
__attribute__((weak)) void StubBaseDtor(void*)
    asm("_ZN34CTaskComplexGoToPointAndStandStillD2Ev");
__attribute__((weak)) void StubBaseDtor(void*) {
    ++g_baseDtorCalls;
}
__attribute__((weak)) void* StubCreateSubTask(const void*,
                                              int32 type,
                                              void*)
    asm("_ZNK34CTaskComplexGoToPointAndStandStill13CreateSub"
        "TaskEiP4CPed");
__attribute__((weak)) void* StubCreateSubTask(const void*,
                                              int32 type,
                                              void*) {
    ++g_createSubTaskCalls;
    g_createSubTaskType = type;
    return g_sub.b;
}
__attribute__((weak)) void* StubBaseControl(void* self, void*)
    asm("_ZN34CTaskComplexGoToPointAndStandStill14ControlSub"
        "TaskEP4CPed");
__attribute__((weak)) void* StubBaseControl(void* self,
                                            void*) {
    ++g_baseControlCalls;
    return Get<void*>(self, 0x10);
}
__attribute__((weak)) void* StubBaseNext(void*, void*)
    asm("_ZN34CTaskComplexGoToPointAndStandStill17CreateNext"
        "SubTaskEP4CPed");
__attribute__((weak)) void* StubBaseNext(void*, void*) {
    return nullptr;
}
__attribute__((weak)) int32 StubBaseType(const void*)
    asm("_ZNK34CTaskComplexGoToPointAndStandStill11GetTask"
        "TypeEv");
__attribute__((weak)) int32 StubBaseType(const void*) {
    return 903;
}
__attribute__((weak)) void StubBaseSerialize(void*)
    asm("_ZN34CTaskComplexGoToPointAndStandStill9SerializeEv");
__attribute__((weak)) void StubBaseSerialize(void*) {}
__attribute__((weak)) bool StubIsTemporary(const void* event)
    asm("_ZN13CEventHandler16IsTemporaryEventERK6CEvent");
__attribute__((weak)) bool StubIsTemporary(
    const void* event) {
    ++g_tempCalls;
    g_tempEvent = event;
    return g_isTemporary;
}
} // extern "C"

// --- strong stubs (not yet reversed) -----------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSize = size;
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) {
    ++g_taskDeletes;
    std::free(p);
}
bool StubFindZ(CVector* pos)
    asm("_ZN13CPedPlacement15FindZCoorForPedEP7CVector");
bool StubFindZ(CVector* pos) {
    ++g_findZCalls;
    g_findZPtr = pos;
    if (g_findZWritesZ)
        pos->z = 99.0f;
    return g_findZResult;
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
} // extern "C"

namespace {

void TestCtorCloneDtor() {
    ResetFakes();
    assert(Task::ms_iTime == 20000);
    alignas(8) char buf[sizeof(Task)];
    std::memset(buf, 0xFF, sizeof(buf));
    Task* task = ::new (buf)
        Task(4, CVector(1, 2, 3), 0.5f, 2.0f, 12345);
    assert(g_baseCtorCalls == 1);
    assert(!g_baseCtorFlags[0] && !g_baseCtorFlags[1]);
    assert(task->GetTaskType() == 903);
    assert(task->m_iMoveState == 4);
    assert(Near(task->m_vTarget.z, 3));
    assert(Near(task->m_fTargetRadius, 0.5f));
    assert(Near(task->m_fSlowDownDistance, 2.0f));
    // 0xE4 mask: must/stop/tracking/was cleared, newTarget
    // and bits 5..7 kept.
    assert(Get<uint8>(buf, 0x30) == 0xE4);
    assert(Get<int32>(buf, 0x34) == 12345);
    assert(TailOf(*task).m_iTime == 12345);
    assert(TailOf(*task).m_timer.m_iStartTime == 0);
    assert(TailOf(*task).m_timer.m_iDuration == 0);
    assert(TailOf(*task).m_timer.m_bIsActive == 0);
    assert(TailOf(*task).m_timer.m_bIsStopped == 0);
    // Timer pad bytes untouched (quirk).
    assert(Get<uint8>(buf, 0x42) == 0xFF);
    assert(Get<uint8>(buf, 0x47) == 0xFF);

    ArmTimer(*task, 100, 500, 1, 1);
    Task* cloned = static_cast<Task*>(task->Clone());
    assert(g_allocSize == 0x48);
    assert(cloned->m_iMoveState == 4);
    assert(Near(cloned->m_vTarget.y, 2));
    assert(TailOf(*cloned).m_iTime == 12345);
    // Clone resets the timer (quirk).
    assert(TailOf(*cloned).m_timer.m_bIsActive == 0);
    assert(TailOf(*cloned).m_timer.m_iDuration == 0);
    delete cloned;
    assert(g_taskDeletes == 1);
    assert(g_baseDtorCalls == 1);
    task->~Task();
    assert(g_baseDtorCalls == 2);
}

void TestCreateFirst() {
    ResetFakes();
    timerNow = 1000;
    Task task(4, CVector(10, 0, 0), 0.5f, 2.0f, 5000);
    ArmTimer(task, 7, 8, 0, 1); // stopped preset
    task.m_bNewTarget = true;
    CTask* first = task.CreateFirstSubTask(Ped());
    assert(first == Sub());
    assert(g_createSubTaskType == 900);
    assert(!task.m_bNewTarget);
    assert(TailOf(task).m_timer.m_bIsActive == 1);
    assert(TailOf(task).m_timer.m_iStartTime == 1000);
    assert(TailOf(task).m_timer.m_iDuration == 5000);
    // Stopped flag not cleared by Start (quirk).
    assert(TailOf(task).m_timer.m_bIsStopped == 1);

    // In vehicle: 704.
    Put<uint64>(g_ped.b, 0x584, 0x100);
    first = task.CreateFirstSubTask(Ped());
    assert(first == Sub());
    assert(g_createSubTaskType == 704);

    // Negative time: timer untouched.
    Task noTimer(4, CVector(0, 0, 0), 0.5f, 2.0f, -1);
    ArmTimer(noTimer, 7, 8, 0, 0);
    first = noTimer.CreateFirstSubTask(Ped());
    assert(first == Sub());
    assert(TailOf(noTimer).m_timer.m_bIsActive == 0);
    assert(TailOf(noTimer).m_timer.m_iStartTime == 7);
    assert(TailOf(noTimer).m_timer.m_iDuration == 8);

    // Zero time still starts (m_iTime >= 0).
    Task zero(4, CVector(0, 0, 0), 0.5f, 2.0f, 0);
    first = zero.CreateFirstSubTask(Ped());
    assert(first == Sub());
    assert(TailOf(zero).m_timer.m_bIsActive == 1);
    assert(TailOf(zero).m_timer.m_iDuration == 0);
}

void TestMakeAbortableStopTimer() {
    ResetFakes();
    Task task(4, CVector(0, 0, 0), 0.5f, 2.0f, 5000);
    task.m_pSubTask = Sub();

    // Priority != 1: forwards, never stops.
    ArmTimer(task, 1000, 5000, 1, 0);
    timerNow = 2000;
    bool aborted = task.MakeAbortable(Ped(), 2, Event());
    assert(aborted);
    assert(g_subAbortCalls == 1);
    assert(g_subAbortPriority == 2);
    assert(g_subAbortEvent == Event());
    assert(g_tempCalls == 0);
    assert(TailOf(task).m_timer.m_bIsStopped == 0);
    assert(TailOf(task).m_timer.m_iDuration == 5000);

    // Priority 1, null event: stops, duration = remaining.
    aborted = task.MakeAbortable(Ped(), 1, nullptr);
    assert(aborted);
    assert(g_tempCalls == 0); // null event not checked
    assert(TailOf(task).m_timer.m_bIsStopped == 1);
    assert(TailOf(task).m_timer.m_iDuration == 4000);

    // Temporary event: no stop.
    ArmTimer(task, 1000, 5000, 1, 0);
    g_isTemporary = true;
    aborted = task.MakeAbortable(Ped(), 1, Event());
    assert(aborted);
    assert(g_tempCalls == 1);
    assert(TailOf(task).m_timer.m_bIsStopped == 0);

    // Non-temporary event: stops.
    g_isTemporary = false;
    aborted = task.MakeAbortable(Ped(), 1, Event());
    assert(aborted);
    assert(TailOf(task).m_timer.m_bIsStopped == 1);
    assert(TailOf(task).m_timer.m_iDuration == 4000);

    // Subtask refuses (raw 2 masks to false): no stop.
    ArmTimer(task, 1000, 5000, 1, 0);
    g_subAbortRaw = 2;
    aborted = task.MakeAbortable(Ped(), 1, nullptr);
    assert(!aborted);
    assert(TailOf(task).m_timer.m_bIsStopped == 0);
    // Raw 3 masks to true (quirk).
    g_subAbortRaw = 3;
    aborted = task.MakeAbortable(Ped(), 1, nullptr);
    assert(aborted);
    assert(TailOf(task).m_timer.m_bIsStopped == 1);
    g_subAbortRaw = 1;

    // Inactive timer: no stop write.
    ArmTimer(task, 1000, 5000, 0, 0);
    aborted = task.MakeAbortable(Ped(), 1, nullptr);
    assert(aborted);
    assert(TailOf(task).m_timer.m_iDuration == 5000);

    // StopTimer: temporary event keeps it running.
    ArmTimer(task, 1000, 5000, 1, 0);
    g_isTemporary = true;
    task.StopTimer(Event());
    assert(TailOf(task).m_timer.m_bIsStopped == 0);
    // Non-temporary stops; a second stop recomputes the
    // remaining duration again (quirk).
    g_isTemporary = false;
    timerNow = 2000;
    task.StopTimer(Event());
    assert(TailOf(task).m_timer.m_bIsStopped == 1);
    assert(TailOf(task).m_timer.m_iDuration == 4000);
    timerNow = 3000;
    task.StopTimer(Event());
    assert(TailOf(task).m_timer.m_iDuration == 2000);
    // Inactive: untouched.
    ArmTimer(task, 1000, 5000, 0, 0);
    task.StopTimer(Event());
    assert(TailOf(task).m_timer.m_iDuration == 5000);
}

void TestControl() {
    ResetFakes();
    Task task(4, CVector(10, 20, 30), 0.5f, 2.0f, 5000);
    task.m_pSubTask = Sub();

    // Inactive: straight to base control.
    ArmTimer(task, 0, 0, 0, 0);
    timerNow = 999999;
    CTask* result = task.ControlSubTask(Ped());
    assert(result == Sub());
    assert(g_baseControlCalls == 1);
    assert(g_findZCalls == 0);

    // Active, not expired: base control only.
    ArmTimer(task, 1000, 5000, 1, 0);
    timerNow = 5999;
    result = task.ControlSubTask(Ped());
    assert(result == Sub());
    assert(g_findZCalls == 0);
    assert(Near(Get<CVector>(g_ped.b, 0x8).x, 0));

    // Expired exactly at start+duration, subtask 900,
    // FindZ succeeds and rewrites z: ped snaps to target.
    timerNow = 6000;
    g_findZWritesZ = true;
    result = task.ControlSubTask(Ped());
    assert(result == Sub());
    assert(g_findZCalls == 1);
    assert(g_findZPtr == &task.m_vTarget);
    assert(Near(task.m_vTarget.z, 99.0f));
    CVector pos = Get<CVector>(g_ped.b, 0x8);
    assert(Near(pos.x, 10) && Near(pos.y, 20) &&
           Near(pos.z, 99));
    assert(g_baseControlCalls == 3);

    // Matrix present: position written at matrix + 0x30.
    ResetFakes();
    Task task2(4, CVector(1, 2, 3), 0.5f, 2.0f, 100);
    task2.m_pSubTask = Sub();
    Put<void*>(g_ped.b, 0x18, g_matrix.b);
    ArmTimer(task2, 0, 100, 1, 0);
    timerNow = 100;
    result = task2.ControlSubTask(Ped());
    assert(result == Sub());
    pos = Get<CVector>(g_matrix.b, 0x30);
    assert(Near(pos.x, 1) && Near(pos.z, 3));

    // Expired but already stand-still (203): no teleport.
    g_subType = 203;
    Put<CVector>(g_matrix.b, 0x30, CVector(0, 0, 0));
    result = task2.ControlSubTask(Ped());
    assert(result == Sub());
    assert(g_findZCalls == 1);
    pos = Get<CVector>(g_matrix.b, 0x30);
    assert(Near(pos.x, 0));
    g_subType = 900;

    // Expired, FindZ fails: no teleport.
    g_findZResult = false;
    result = task2.ControlSubTask(Ped());
    assert(result == Sub());
    assert(g_findZCalls == 2);
    pos = Get<CVector>(g_matrix.b, 0x30);
    assert(Near(pos.x, 0));
    g_findZResult = true;

    // Stopped timer resumes: start = now, stopped cleared,
    // remaining duration kept, so not yet expired.
    ArmTimer(task2, 0, 5000, 1, 1);
    timerNow = 10000;
    result = task2.ControlSubTask(Ped());
    assert(result == Sub());
    assert(TailOf(task2).m_timer.m_bIsStopped == 0);
    assert(TailOf(task2).m_timer.m_iStartTime == 10000);
    assert(TailOf(task2).m_timer.m_iDuration == 5000);
    assert(g_findZCalls == 2);
    // ...and expires 5000 ms after the resume.
    timerNow = 15000;
    result = task2.ControlSubTask(Ped());
    assert(result == Sub());
    assert(g_findZCalls == 3);

    // Unsigned expiry across the 32-bit wrap.
    ArmTimer(task2, -100, 50, 1, 0); // expiry = -50 unsigned
    timerNow = -60;                   // before expiry
    result = task2.ControlSubTask(Ped());
    assert(result == Sub());
    assert(g_findZCalls == 3);
    timerNow = -50; // at expiry
    result = task2.ControlSubTask(Ped());
    assert(result == Sub());
    assert(g_findZCalls == 4);
}

} // namespace

int main() {
    TestCtorCloneDtor();
    TestCreateFirst();
    TestMakeAbortableStopTimer();
    TestControl();
    std::printf("all tests passed\n");
    return 0;
}
