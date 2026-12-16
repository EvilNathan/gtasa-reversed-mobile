// Host tests for CTaskSimpleFinishBrain
// (source/game/Task/TaskSimpleFinishBrain.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the out-of-line
// definition), the not-yet-reversed AddDataFence /
// ClassSerializeError / UseDataFence (weak inert stubs in
// collision_stubs.cpp) are strong so the fakes win. No
// libc/libm/std:: or global new/delete stubs (malloc/free
// are the real ones) and no vtable/typeinfo stubs: compile
// standalone with -fno-rtti so no base typeinfo is needed
// (at integration the real base TUs provide it). The vptr
// is never asserted. Reversed != verified: these tests pin
// the behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG // CHECKs carry side effects; suite builds Release
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "game/Task/TaskSimpleFinishBrain.h"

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

using Task = CTaskSimpleFinishBrain;

struct Raw {
    alignas(8) char b[0x100];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
Raw g_ped;
Raw g_event;
Raw g_parent;

std::vector<std::size_t> g_allocSizes;
std::string g_order;
int g_deleteCalls = 0, g_simpleCtorCalls = 0;
int g_noneDtorCalls = 0, g_stopTimerCalls = 0;
int g_makeAbortableCalls = 0, g_processPedCalls = 0;
int g_fenceCalls = 0, g_saveCalls = 0, g_errorCalls = 0;
int32 g_savedValue = 0, g_savedSize = 0;
int32 g_errorExpected = 0, g_errorActual = 0;

void ResetFakes() {
    g_allocSizes.clear();
    g_order.clear();
    g_deleteCalls = g_simpleCtorCalls = 0;
    g_noneDtorCalls = g_stopTimerCalls = 0;
    g_makeAbortableCalls = g_processPedCalls = 0;
    g_fenceCalls = g_saveCalls = g_errorCalls = 0;
    g_savedValue = g_savedSize = 0;
    g_errorExpected = g_errorActual = 0;
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
const CEvent* Event() {
    return reinterpret_cast<const CEvent*>(g_event.b);
}
CTask* ParentSentinel() {
    return reinterpret_cast<CTask*>(g_parent.b);
}

// Subclass probing the virtual GetTaskType dispatch
// Serialize relies on (slot 5 in the original).
struct Probe : Task {
    int typeCalls = 0;
    int32 type = 1801;
    int32 GetTaskType() const override {
        ++const_cast<Probe*>(this)->typeCalls;
        return type;
    }
};
} // namespace

// --- weak stubs (already reversed) ------------------------------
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
__attribute__((weak)) void StubSimpleCtor(void* self)
    asm("_ZN11CTaskSimpleC2Ev");
__attribute__((weak)) void StubSimpleCtor(void* self) {
    ++g_simpleCtorCalls;
    Put<void*>(self, 0x8, nullptr); // m_pParent
}
__attribute__((weak)) void StubNoneDtor(void*)
    asm("_ZN15CTaskSimpleNoneD2Ev");
__attribute__((weak)) void StubNoneDtor(void*) {
    ++g_noneDtorCalls;
}
__attribute__((weak)) void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
__attribute__((weak)) void* StubGetSubTask(const void*) {
    return nullptr;
}
__attribute__((weak)) bool StubIsSimpleTask(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
__attribute__((weak)) bool StubIsSimpleTask(const void*) {
    return true;
}
__attribute__((weak)) bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
__attribute__((weak)) bool StubSetPedPosition(void*, void*) {
    return false;
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {
    ++g_stopTimerCalls;
}
__attribute__((weak)) bool StubMakeAbortable(void*, void*, int32,
                                             const void*)
    asm("_ZN15CTaskSimpleNone13MakeAbortableEP4CPediPK6CEvent");
__attribute__((weak)) bool StubMakeAbortable(void*, void*, int32,
                                             const void*) {
    ++g_makeAbortableCalls;
    return true;
}
__attribute__((weak)) bool StubProcessPed(void*, void*)
    asm("_ZN15CTaskSimpleNone10ProcessPedEP4CPed");
__attribute__((weak)) bool StubProcessPed(void*, void*) {
    ++g_processPedCalls;
    return true;
}
__attribute__((weak)) void StubSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSaveData(void* data, int32 size) {
    ++g_saveCalls;
    g_order += 'S';
    g_savedSize = size;
    std::memcpy(&g_savedValue, data, sizeof(g_savedValue));
}

// --- strong stubs (not yet reversed, weak inert in
// collision_stubs.cpp) ------------------------------------------
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() {
    ++g_fenceCalls;
    g_order += 'F';
}
void StubClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubClassSerializeError(int32 expected, int32 actual) {
    ++g_errorCalls;
    g_order += 'E';
    g_errorExpected = expected;
    g_errorActual = actual;
}
uint8 useDataFence asm("UseDataFence") = 0;

int main() {
    // Layout / ctor / type: 0x10, base ctor zeroes m_pParent
    // (poisoned allocation), type 1801 also through CTask*.
    // Inherited CTaskSimpleNone slots stay wired: always
    // abortable, ProcessPed finished at once, ped untouched.
    ResetFakes();
    useDataFence = 0;
    {
        Task* task = new Task();
        CHECK(sizeof(Task) == 0x10);
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x10);
        CHECK(g_simpleCtorCalls == 1);
        CHECK(task->m_pParent == nullptr);
        CHECK(task->GetTaskType() == 1801);
        CTask* asTask = task;
        CHECK(asTask->GetTaskType() == 1801);
        CHECK(asTask->GetSubTask() == nullptr);
        CHECK(asTask->IsSimpleTask());
        CHECK(!task->SetPedPosition(Ped()));
        asTask->StopTimer(Event());
        CHECK(g_stopTimerCalls == 1);
        CHECK(task->MakeAbortable(nullptr, -1, nullptr));
        CHECK(task->MakeAbortable(Ped(), 999, Event()));
        CHECK(g_makeAbortableCalls == 2);
        CHECK(task->ProcessPed(nullptr));
        CHECK(task->ProcessPed(Ped()));
        CHECK(g_processPedCalls == 2);
        // Deleting through CTask* runs the D0 path: base dtor
        // + CTask::operator delete, once each.
        delete asTask;
        CHECK(g_noneDtorCalls == 1);
        CHECK(g_deleteCalls == 1);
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
        CHECK(g_simpleCtorCalls == 2); // task + clone
        CHECK(clone->m_pParent == nullptr);
        CHECK(clone->GetTaskType() == 1801);
        Task* cloneTask = static_cast<Task*>(clone);
        CHECK(cloneTask->ProcessPed(nullptr));
        CHECK(cloneTask->MakeAbortable(nullptr, 0, nullptr));
        CHECK(task.m_pParent == ParentSentinel());
        delete clone;
        CHECK(g_deleteCalls == 1);
        CHECK(g_noneDtorCalls == 1); // clone only; task is stack
    }

    // Serialize, fence off: saves only int32 1801, size 4,
    // no fence, no error; object untouched.
    ResetFakes();
    useDataFence = 0;
    {
        Task task;
        task.m_pParent = ParentSentinel();
        task.Serialize();
        CHECK(g_fenceCalls == 0);
        CHECK(g_saveCalls == 1);
        CHECK(g_savedSize == 4);
        CHECK(g_savedValue == 1801);
        CHECK(g_errorCalls == 0);
        CHECK(g_order == "S");
        CHECK(task.m_pParent == ParentSentinel());
    }

    // Serialize, fence on: AddDataFence before the save.
    ResetFakes();
    useDataFence = 1;
    {
        Task task;
        task.Serialize();
        CHECK(g_fenceCalls == 1);
        CHECK(g_saveCalls == 1);
        CHECK(g_savedValue == 1801);
        CHECK(g_errorCalls == 0);
        CHECK(g_order == "FS");
    }
    useDataFence = 0;

    // Serialize dispatch: virtual GetTaskType twice on the
    // match path, three times on mismatch, and the saved
    // value / error actual are the virtual type (quirk).
    ResetFakes();
    {
        Probe probe;
        probe.Serialize();
        CHECK(probe.typeCalls == 2);
        CHECK(g_savedValue == 1801);
        CHECK(g_errorCalls == 0);
    }
    ResetFakes();
    useDataFence = 1;
    {
        Probe probe;
        probe.type = 999;
        probe.Serialize();
        CHECK(probe.typeCalls == 3);
        CHECK(g_savedValue == 999);
        CHECK(g_savedSize == 4);
        CHECK(g_errorCalls == 1);
        CHECK(g_errorExpected == 1801);
        CHECK(g_errorActual == 999);
        CHECK(g_order == "FSE");
    }
    useDataFence = 0;

    std::printf("test_task_simple_finish_brain: OK\n");
    return 0;
}
