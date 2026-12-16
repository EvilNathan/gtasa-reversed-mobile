// Host tests for CTaskSimpleTriggerEvent
// (source/game/Task/TaskSimpleTriggerEvent.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the out-of-line
// definition). No libc/libm/std::, global new/delete or
// vtable/typeinfo stubs: malloc/free are real, the owned
// event is a raw object with a hand-built vtable (slots 1
// and 5 only, exactly what the target calls), and the
// standalone build uses -fno-rtti (collision_stubs.cpp
// provides the weak _ZTI11CTaskSimple when linked through
// CMake). The task vptr is never asserted. Reversed !=
// verified: these tests pin the behaviour read from the
// disassembly, not device behaviour.
#undef NDEBUG // CHECKs carry side effects; suite builds Release
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "game/Task/TaskSimpleTriggerEvent.h"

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

using Task = CTaskSimpleTriggerEvent;

struct Raw {
    alignas(8) char b[0x600];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
Raw g_ped;
Raw g_intelligence;
Raw g_parent;

std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0, g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int g_stopTimerCalls = 0, g_serializeCalls = 0;
int g_addCalls = 0;
void* g_addGroup = nullptr;
void* g_addEvent = nullptr;
bool g_addPersistent = true;
void* g_addReturn = nullptr; // nullptr = Add rejects (quirk case)
std::string g_seq; // A alloc, C event Clone, B base ctor,
                   // D event delete, b base dtor, x task delete,
                   // G event-group Add

// Raw fake CEvent: vptr + id, hand-built vtable with only
// slot 1 (deleting dtor) and slot 5 (Clone) populated, the
// two slots the target calls (TERAMATI).
struct FakeEvent {
    void** vptr;
    int id;
};
int g_eventCloneCalls = 0, g_eventDeleteCalls = 0;
int g_lastClonedId = -1, g_lastDeletedId = -1;
void* g_fakeVtable[6] = {};

void FakeEventDelete(void* self) {
    ++g_eventDeleteCalls;
    g_lastDeletedId = static_cast<FakeEvent*>(self)->id;
    g_seq += 'D';
    std::free(self);
}
void* FakeEventClone(const void* self) {
    ++g_eventCloneCalls;
    g_lastClonedId = static_cast<const FakeEvent*>(self)->id;
    g_seq += 'C';
    auto* copy = static_cast<FakeEvent*>(
        std::malloc(sizeof(FakeEvent)));
    copy->vptr = g_fakeVtable;
    copy->id = g_lastClonedId + 100;
    return copy;
}
CEvent* MakeEvent(int id) {
    g_fakeVtable[1] = reinterpret_cast<void*>(&FakeEventDelete);
    g_fakeVtable[5] = reinterpret_cast<void*>(&FakeEventClone);
    auto* event = static_cast<FakeEvent*>(
        std::malloc(sizeof(FakeEvent)));
    event->vptr = g_fakeVtable;
    event->id = id;
    return reinterpret_cast<CEvent*>(event);
}
int EventId(const CEvent* event) {
    return reinterpret_cast<const FakeEvent*>(event)->id;
}

void ResetFakes() {
    g_allocSizes.clear();
    g_deleteCalls = g_baseCtorCalls = g_baseDtorCalls = 0;
    g_stopTimerCalls = g_serializeCalls = 0;
    g_addCalls = 0;
    g_addGroup = g_addEvent = nullptr;
    g_addPersistent = true;
    g_addReturn = nullptr;
    g_eventCloneCalls = g_eventDeleteCalls = 0;
    g_lastClonedId = g_lastDeletedId = -1;
    g_seq.clear();
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_intelligence.b, 0, sizeof(g_intelligence.b));
    // CPed::m_pPedIntelligence at ped+0x538 (TERAMATI).
    Put<void*>(g_ped.b, 0x538, g_intelligence.b);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CTask* ParentSentinel() {
    return reinterpret_cast<CTask*>(g_parent.b);
}
} // namespace

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    g_seq += 'A';
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes visible
    return p;
}
__attribute__((weak)) void StubTaskDelete(void* p)
    asm("_ZN5CTaskdlEPv");
__attribute__((weak)) void StubTaskDelete(void* p) {
    ++g_deleteCalls;
    g_seq += 'x';
    std::free(p);
}
__attribute__((weak)) void StubTaskSimpleCtor(void* self)
    asm("_ZN11CTaskSimpleC2Ev");
__attribute__((weak)) void StubTaskSimpleCtor(void* self) {
    ++g_baseCtorCalls;
    g_seq += 'B';
    Put<void*>(self, 0x8, nullptr); // m_pParent, as CTask ctor
}
__attribute__((weak)) void StubTaskSimpleDtor(void*)
    asm("_ZN11CTaskSimpleD2Ev");
__attribute__((weak)) void StubTaskSimpleDtor(void*) {
    ++g_baseDtorCalls;
    g_seq += 'b';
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
__attribute__((weak)) void StubSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
__attribute__((weak)) void StubSerialize(void*) {
    ++g_serializeCalls;
}
__attribute__((weak)) void* StubEventGroupAdd(void* group,
                                              void* event,
                                              bool persistent)
    asm("_ZN11CEventGroup3AddER6CEventb");
__attribute__((weak)) void* StubEventGroupAdd(void* group,
                                              void* event,
                                              bool persistent) {
    ++g_addCalls;
    g_addGroup = group;
    g_addEvent = event;
    g_addPersistent = persistent;
    g_seq += 'G';
    return g_addReturn;
}
} // extern "C"

int main() {
    // Layout / ctor / type / inherited slots / D0 order:
    // event deleted before base dtor before operator delete.
    ResetFakes();
    {
        CEvent* event = MakeEvent(7);
        Task* task = new Task(event);
        CHECK(sizeof(Task) == 0x18);
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x18);
        CHECK(g_baseCtorCalls == 1);
        CHECK(task->m_pParent == nullptr);
        CHECK(task->m_pEvent == event);
        CHECK(task->GetTaskType() == 252);
        CTask* asTask = task;
        CHECK(asTask->GetTaskType() == 252);
        CHECK(asTask->GetSubTask() == nullptr);
        CHECK(asTask->IsSimpleTask());
        CHECK(!task->SetPedPosition(Ped()));
        asTask->StopTimer(nullptr);
        CHECK(g_stopTimerCalls == 1);
        asTask->Serialize(); // inherited CTask::Serialize
        CHECK(g_serializeCalls == 1);
        g_seq.clear();
        delete asTask; // D0 path
        CHECK(g_seq == "Dbx");
        CHECK(g_eventDeleteCalls == 1 && g_lastDeletedId == 7);
        CHECK(g_baseDtorCalls == 1 && g_deleteCalls == 1);
    }

    // Null event: ctor stores it, dtor tolerates it (cbz
    // TERAMATI). Clone/ProcessPed would crash on it (quirk),
    // so they are not called here.
    ResetFakes();
    {
        Task task(nullptr);
        CHECK(task.m_pEvent == nullptr);
        CHECK(task.GetTaskType() == 252);
    } // stack dtor: base dtor only, no event delete
    CHECK(g_eventDeleteCalls == 0);
    CHECK(g_baseDtorCalls == 1 && g_deleteCalls == 0);

    // MakeAbortable: always false, every argument ignored,
    // event untouched (quirk, TERAMATI).
    ResetFakes();
    {
        Task task(MakeEvent(3));
        task.m_pParent = ParentSentinel();
        for (int32 priority : {-1, 0, 1, 2, 999}) {
            CHECK(!task.MakeAbortable(nullptr, priority, nullptr));
            CHECK(!task.MakeAbortable(Ped(), priority,
                                      task.m_pEvent));
        }
        CHECK(task.m_pParent == ParentSentinel());
        CHECK(g_eventDeleteCalls == 0 && g_addCalls == 0);
    }
    CHECK(g_eventDeleteCalls == 1 && g_lastDeletedId == 3);

    // ProcessPed: Add(*m_pEvent, false) on the event group
    // at intelligence+0xC8, return ignored (true even when
    // Add rejects with nullptr), ownership kept so a second
    // call adds again (quirks, TERAMATI).
    ResetFakes();
    {
        Task task(MakeEvent(11));
        CEvent* event = task.m_pEvent;
        CHECK(task.ProcessPed(Ped()));
        CHECK(g_addCalls == 1);
        CHECK(g_addGroup == g_intelligence.b + 0xC8);
        CHECK(g_addEvent == static_cast<void*>(event));
        CHECK(!g_addPersistent);
        CHECK(task.m_pEvent == event);
        CHECK(g_eventDeleteCalls == 0);
        g_addReturn = event; // accepted this time; same result
        CHECK(task.ProcessPed(Ped()));
        CHECK(g_addCalls == 2);
        CHECK(task.m_pEvent == event);
    } // dtor still owns and deletes the original event
    CHECK(g_eventDeleteCalls == 1 && g_lastDeletedId == 11);

    // Clone: alloc(0x18) -> event Clone -> base ctor order
    // (TERAMATI), clone holds the cloned event, m_pParent
    // not copied, source untouched; each dtor deletes only
    // its own event.
    ResetFakes();
    {
        Task task(MakeEvent(20));
        task.m_pParent = ParentSentinel();
        g_seq.clear();
        const Task& constTask = task;
        CTask* cloneBase = constTask.Clone();
        CHECK(g_seq == "ACB");
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x18);
        CHECK(g_eventCloneCalls == 1 && g_lastClonedId == 20);
        CHECK(cloneBase != static_cast<CTask*>(&task));
        CHECK(cloneBase->m_pParent == nullptr);
        CHECK(cloneBase->GetTaskType() == 252);
        Task* clone = static_cast<Task*>(cloneBase);
        CHECK(clone->m_pEvent != task.m_pEvent);
        CHECK(EventId(clone->m_pEvent) == 120);
        CHECK(EventId(task.m_pEvent) == 20);
        CHECK(!clone->MakeAbortable(nullptr, 2, nullptr));
        g_seq.clear();
        delete cloneBase;
        CHECK(g_seq == "Dbx");
        CHECK(g_eventDeleteCalls == 1 && g_lastDeletedId == 120);
        CHECK(task.m_pParent == ParentSentinel());
    } // source dtor deletes the original event only
    CHECK(g_eventDeleteCalls == 2 && g_lastDeletedId == 20);

    std::printf("test_task_simple_trigger_event: OK\n");
    return 0;
}
