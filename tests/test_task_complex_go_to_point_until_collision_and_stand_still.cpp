// Host tests for
// CTaskComplexGoToPointUntilCollisionAndStandStill
// (source/game/Task/
// TaskComplexGoToPointUntilCollisionAndStandStill.cpp).
// Recording fakes for every external; every external is
// already reversed, so all stubs are weak (attribute in
// front of the out-of-line definition). No libc/libm/
// std:: stubs and no vtable/typeinfo stub for this
// class; the base-class typeinfo is weak like the other
// task tests. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#include "game/Task/TaskComplexGoToPointUntilCollisionAndStandStill.h"

#define CHECK(cond)                                            \
    do {                                                       \
        if (!(cond)) {                                         \
            std::printf("CHECK failed %s:%d: %s\n", __FILE__,  \
                        __LINE__, #cond);                      \
            std::fflush(stdout);                               \
            std::abort();                                      \
        }                                                      \
    } while (0)

namespace {
using Task =
    CTaskComplexGoToPointUntilCollisionAndStandStill;

struct Raw {
    alignas(8) char b[0x100];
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

Raw g_ped, g_sub, g_event;
void* g_subVtable[16];
void* g_eventVtable[16];
int32 g_eventType = 0;
int g_eventTypeCalls = 0;
int32 g_subAbortRaw = 1;
int g_subAbortCalls = 0, g_subAbortPriority = -1;
const void* g_subAbortPed = nullptr;
const void* g_subAbortEvent = nullptr;
int32 FakeEventType(const void*) {
    ++g_eventTypeCalls;
    return g_eventType;
}
int32 FakeSubAbort(const void*, void* ped, int32 priority,
                   const void* event) {
    ++g_subAbortCalls;
    g_subAbortPed = ped;
    g_subAbortPriority = priority;
    g_subAbortEvent = event;
    return g_subAbortRaw;
}

std::size_t g_allocSize = 0;
int g_taskDeletes = 0;
int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
bool g_baseCtorFlags[2] = {};

CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CTask* Sub() { return reinterpret_cast<CTask*>(g_sub.b); }
const CEvent* Event() {
    return reinterpret_cast<const CEvent*>(g_event.b);
}

void ResetFakes() {
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_sub.b, 0, sizeof(g_sub.b));
    std::memset(g_event.b, 0, sizeof(g_event.b));
    for (auto& slot : g_subVtable)
        slot = nullptr;
    for (auto& slot : g_eventVtable)
        slot = nullptr;
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    g_eventVtable[2] =
        reinterpret_cast<void*>(&FakeEventType);
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<void*>(g_event.b, 0, g_eventVtable);
    g_eventType = 0;
    g_eventTypeCalls = 0;
    g_subAbortRaw = 1;
    g_subAbortCalls = 0;
    g_subAbortPriority = -1;
    g_subAbortPed = nullptr;
    g_subAbortEvent = nullptr;
    g_allocSize = 0;
    g_taskDeletes = 0;
    g_baseCtorCalls = 0;
    g_baseDtorCalls = 0;
    g_baseCtorFlags[0] = g_baseCtorFlags[1] = true;
}
} // namespace

__attribute__((weak)) char baseTypeInfo[32]
    asm("_ZTI34CTaskComplexGoToPointAndStandStill");

// --- weak stubs (already reversed) -------------------------
extern "C" {
// Mimics the sibling base ctor's field writes, with the
// tracking/wasSuccessful bits and bits 5..7 left set so
// the derived ctor's 0xE4 mask effect is observable.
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
__attribute__((weak)) int32 StubBaseType(const void*)
    asm("_ZNK34CTaskComplexGoToPointAndStandStill11GetTask"
        "TypeEv");
__attribute__((weak)) int32 StubBaseType(const void*) {
    return 903;
}
__attribute__((weak)) void* StubBaseNext(void*, void*)
    asm("_ZN34CTaskComplexGoToPointAndStandStill17CreateNext"
        "SubTaskEP4CPed");
__attribute__((weak)) void* StubBaseNext(void*, void*) {
    return nullptr;
}
__attribute__((weak)) void* StubBaseFirst(void*, void*)
    asm("_ZN34CTaskComplexGoToPointAndStandStill18CreateFirst"
        "SubTaskEP4CPed");
__attribute__((weak)) void* StubBaseFirst(void*, void*) {
    return nullptr;
}
__attribute__((weak)) void* StubBaseControl(void* self, void*)
    asm("_ZN34CTaskComplexGoToPointAndStandStill14ControlSub"
        "TaskEP4CPed");
__attribute__((weak)) void* StubBaseControl(void* self,
                                            void*) {
    return Get<void*>(self, 0x10);
}
__attribute__((weak)) void StubBaseSerialize(void*)
    asm("_ZN34CTaskComplexGoToPointAndStandStill9SerializeEv");
__attribute__((weak)) void StubBaseSerialize(void*) {}
__attribute__((weak)) void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
__attribute__((weak)) void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
__attribute__((weak)) bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
__attribute__((weak)) bool StubIsSimple(const void*) {
    return false;
}
__attribute__((weak)) void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
__attribute__((weak)) void StubSetSubTask(void* self,
                                         void* sub) {
    Put<void*>(self, 0x10, sub);
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    g_allocSize = size;
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    return p;
}
__attribute__((weak)) void StubTaskDelete(void* p)
    asm("_ZN5CTaskdlEPv");
__attribute__((weak)) void StubTaskDelete(void* p) {
    ++g_taskDeletes;
    std::free(p);
}
} // extern "C"

namespace {

void TestCtorCloneDtor() {
    ResetFakes();
    alignas(8) char buf[sizeof(Task)];
    std::memset(buf, 0xFF, sizeof(buf));
    Task* task =
        ::new (buf) Task(4, CVector(1, 2, 3), 0.5f, 2.0f);
    CHECK(g_baseCtorCalls == 1);
    // mustOverShootTarget/stopExactly forced false.
    CHECK(!g_baseCtorFlags[0] && !g_baseCtorFlags[1]);
    // Task type inherited from the base.
    CHECK(task->GetTaskType() == 903);
    CHECK(task->m_iMoveState == 4);
    CHECK(Near(task->m_vTarget.x, 1));
    CHECK(Near(task->m_vTarget.z, 3));
    CHECK(Near(task->m_fTargetRadius, 0.5f));
    CHECK(Near(task->m_fSlowDownDistance, 2.0f));
    // 0xE4 mask: must/stop/tracking/was cleared,
    // newTarget and bits 5..7 kept (quirk).
    CHECK(Get<uint8>(buf, 0x30) == 0xE4);
    CHECK(!task->m_bMustOverShootTarget);
    CHECK(!task->m_bStopExactly);
    CHECK(!task->m_bTrackingEntity);
    CHECK(!task->m_bWasSuccessful);
    // Pad bytes at 0x31.. are untouched by the original
    // byte mask (quirk), but host compilers may widen
    // the bitfield stores, so they are not pinned here.

    // Tracking/was set on the source are dropped by
    // Clone (it goes through the ctor).
    task->m_bTrackingEntity = true;
    task->m_bWasSuccessful = true;
    Task* cloned = static_cast<Task*>(task->Clone());
    CHECK(g_allocSize == 0x38);
    CHECK(g_baseCtorCalls == 2);
    CHECK(!g_baseCtorFlags[0] && !g_baseCtorFlags[1]);
    CHECK(cloned->m_iMoveState == 4);
    CHECK(Near(cloned->m_vTarget.y, 2));
    CHECK(Near(cloned->m_fTargetRadius, 0.5f));
    CHECK(Near(cloned->m_fSlowDownDistance, 2.0f));
    CHECK(Get<uint8>(cloned, 0x30) == 0xE4);
    delete cloned;
    CHECK(g_taskDeletes == 1);
    CHECK(g_baseDtorCalls == 1);
    task->~Task();
    CHECK(g_baseDtorCalls == 2);
}

void TestMakeAbortable() {
    ResetFakes();
    Task task(4, CVector(0, 0, 0), 0.5f, 2.0f);
    task.m_pSubTask = Sub();

    // Null event: forward (ped, priority, nullptr), no
    // event-type call, subtask result returned.
    g_subAbortRaw = 1;
    CHECK(task.MakeAbortable(Ped(), 3, nullptr));
    CHECK(g_eventTypeCalls == 0);
    CHECK(g_subAbortCalls == 1);
    CHECK(g_subAbortPed == Ped());
    CHECK(g_subAbortPriority == 3);
    CHECK(g_subAbortEvent == nullptr);
    g_subAbortRaw = 0;
    CHECK(!task.MakeAbortable(Ped(), 3, nullptr));

    // Special types 1/5/6/60: subtask aborted with
    // priority forced to 0, result discarded, always
    // false — even when the subtask reports success.
    const int32 special[] = {1, 5, 6, 60};
    for (int32 type : special) {
        ResetFakes();
        task.m_pSubTask = Sub();
        g_eventType = type;
        g_subAbortRaw = 1;
        CHECK(!task.MakeAbortable(Ped(), 7, Event()));
        CHECK(g_eventTypeCalls == 1);
        CHECK(g_subAbortCalls == 1);
        CHECK(g_subAbortPed == Ped());
        CHECK(g_subAbortPriority == 0);
        CHECK(g_subAbortEvent == Event());
        // Also false when the subtask refuses.
        g_subAbortRaw = 0;
        CHECK(!task.MakeAbortable(Ped(), 7, Event()));
        CHECK(g_subAbortPriority == 0);
    }

    // Every other type forwards with the caller's
    // priority and returns the subtask result. 61 and
    // -1 exercise the unsigned > 60 bound (quirk).
    const int32 normal[] = {0, 2, 3, 4, 7, 59, 61, -1};
    for (int32 type : normal) {
        ResetFakes();
        task.m_pSubTask = Sub();
        g_eventType = type;
        g_subAbortRaw = 1;
        CHECK(task.MakeAbortable(Ped(), 7, Event()));
        CHECK(g_eventTypeCalls == 1);
        CHECK(g_subAbortCalls == 1);
        CHECK(g_subAbortPriority == 7);
        CHECK(g_subAbortEvent == Event());
        g_subAbortRaw = 0;
        CHECK(!task.MakeAbortable(Ped(), 7, Event()));
    }
}

} // namespace

int main() {
    TestCtorCloneDtor();
    TestMakeAbortable();
    std::printf("all tests passed\n");
    return 0;
}
