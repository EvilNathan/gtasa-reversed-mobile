// Host tests for CTaskSimpleNone
// (source/game/Task/TaskSimpleNone.cpp). Recording fakes for
// every external; stubs for already-reversed symbols are weak
// (attribute in front of the out-of-line definition), base /
// not-yet-reversed ones with weak inert stubs in
// collision_stubs.cpp are strong. No libc/libm/std:: or
// global new/delete stubs (malloc/free are the real ones)
// and no stub for this class's own vtable/typeinfo (only the
// base CTaskSimple typeinfo storage, like the other task
// tests). The vptr is never asserted. Reversed != verified:
// these tests pin the behaviour read from the disassembly,
// not device behaviour.
#undef NDEBUG // CHECKs carry side effects; suite builds Release
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskSimpleNone.h"

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::fprintf(stderr, "CHECK failed %s:%d: %s\n", __FILE__,  \
                         __LINE__, #cond);                              \
            std::abort();                                               \
        }                                                               \
    } while (0)

namespace {
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value,
                sizeof(T));
}

using Task = CTaskSimpleNone;

struct Raw {
    alignas(8) char b[0x100];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
Raw g_ped;
Raw g_event;
Raw g_parent;

std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0, g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int g_stopTimerCalls = 0, g_serializeCalls = 0;

void ResetFakes() {
    g_allocSizes.clear();
    g_deleteCalls = g_baseCtorCalls = g_baseDtorCalls = 0;
    g_stopTimerCalls = g_serializeCalls = 0;
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
const CEvent* Event() {
    return reinterpret_cast<const CEvent*>(g_event.b);
}
CTask* ParentSentinel() {
    return reinterpret_cast<CTask*>(g_parent.b);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {
    ++g_stopTimerCalls;
}
__attribute__((weak)) void StubSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
__attribute__((weak)) void StubSerialize(void*) {
    ++g_serializeCalls;
}
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes visible
    return p;
}
__attribute__((weak)) void StubTaskDelete(void* p)
    asm("_ZN5CTaskdlEPv");
__attribute__((weak)) void StubTaskDelete(void* p) {
    ++g_deleteCalls;
    std::free(p);
}
} // extern "C"

// --- strong stubs (base / not yet reversed) ---------------------
extern "C" {
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    ++g_baseCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) { ++g_baseDtorCalls; }
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimpleTask(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimpleTask(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
} // extern "C"

int main() {
    // Layout / ctor / type: 0x10, base ctor zeroes m_pParent
    // (poisoned allocation), type 200 also through CTask*.
    ResetFakes();
    {
        Task* task = new Task();
        CHECK(sizeof(Task) == 0x10);
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x10);
        CHECK(g_baseCtorCalls == 1);
        CHECK(task->m_pParent == nullptr);
        CHECK(task->GetTaskType() == 200);
        CTask* asTask = task;
        CHECK(asTask->GetTaskType() == 200);
        // Inherited slots stay wired to the base bodies.
        CHECK(asTask->GetSubTask() == nullptr);
        CHECK(asTask->IsSimpleTask());
        CHECK(!task->SetPedPosition(Ped()));
        asTask->StopTimer(Event());
        CHECK(g_stopTimerCalls == 1);
        asTask->Serialize();
        CHECK(g_serializeCalls == 1);
        // Deleting through CTask* runs the D0 path: base dtor
        // + CTask::operator delete, once each.
        delete asTask;
        CHECK(g_baseDtorCalls == 1);
        CHECK(g_deleteCalls == 1);
    }

    // MakeAbortable: always true, every argument ignored,
    // object untouched (m_pParent sentinel preserved).
    ResetFakes();
    {
        Task task;
        task.m_pParent = ParentSentinel();
        for (int32 priority : {-1, 0, 1, 2, 999}) {
            CHECK(task.MakeAbortable(nullptr, priority, nullptr));
            CHECK(task.MakeAbortable(Ped(), priority, Event()));
        }
        CHECK(task.m_pParent == ParentSentinel());
    }

    // ProcessPed: always true (finished at once), ped never
    // touched — null is fine — and repeatable.
    ResetFakes();
    {
        Task task;
        task.m_pParent = ParentSentinel();
        CHECK(task.ProcessPed(nullptr));
        CHECK(task.ProcessPed(Ped()));
        CHECK(task.ProcessPed(Ped()));
        CHECK(task.m_pParent == ParentSentinel());
    }

    // Clone: fresh 0x10 allocation via CTask::operator new,
    // `this` never read so m_pParent is NOT copied (quirk),
    // source untouched, clone behaves the same.
    ResetFakes();
    {
        Task task;
        task.m_pParent = ParentSentinel();
        const Task& constTask = task;
        CTask* clone = constTask.Clone();
        CHECK(clone != nullptr);
        CHECK(clone != static_cast<CTask*>(&task));
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x10);
        CHECK(g_baseCtorCalls == 2); // task + clone
        CHECK(clone->m_pParent == nullptr);
        CHECK(clone->GetTaskType() == 200);
        Task* cloneTask = static_cast<Task*>(clone);
        CHECK(cloneTask->ProcessPed(nullptr));
        CHECK(cloneTask->MakeAbortable(nullptr, 0, nullptr));
        CHECK(task.m_pParent == ParentSentinel());
        delete clone;
        CHECK(g_deleteCalls == 1);
        CHECK(g_baseDtorCalls == 1); // clone only; task is stack
    }

    std::printf("test_task_simple_none: OK\n");
    return 0;
}
