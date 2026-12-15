// Host tests for CTaskComplexUseScriptedBrain
// (source/game/Task/TaskComplexUseScriptedBrain.cpp).
// Recording fakes for every external; stubs for already-
// reversed symbols are weak (attribute in front of the
// out-of-line definition), the rest are strong and live only
// here. No libc/libm/std:: stubs (malloc/free/strcpy are the
// real ones). The base-class typeinfo and the scripted-brain
// store entries are provided like the other task tests; this
// class's own vtable/typeinfo come from the real .cpp, and
// the pause vtable is a weak extern there (null here, so the
// pause vtable pointer reads as 0x10).
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexUseScriptedBrain.h"

namespace {
struct Raw {
    alignas(8) char b[0x100];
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

Raw g_ped, g_otherPed, g_sub, g_stored, g_stored2, g_cloneResult,
    g_event, g_eventTask;
void* g_subVtable[16];
void* g_storedVtable[16];
void* g_eventVtable[16];
void* g_eventTaskVtable[16];
int g_subType = 202;
bool g_subAbort = true;
int g_subTypeCalls = 0, g_subAbortCalls = 0;
int g_subAbortPriority = -1;
const void* g_subAbortPed = nullptr;
const void* g_subAbortEvent = nullptr;
int g_deleteCalls = 0;
const void* g_deletedTask = nullptr;
int g_cloneCalls = 0;
const void* g_clonedTask = nullptr;
int g_eventType = 32;
int g_eventTypeCalls = 0;
int g_eventTaskType = 233;

int32 FakeSubType(const void*) {
    ++g_subTypeCalls;
    return g_subType;
}
bool FakeSubAbort(const void*, void* ped, int32 priority,
                  const void* event) {
    ++g_subAbortCalls;
    g_subAbortPed = ped;
    g_subAbortPriority = priority;
    g_subAbortEvent = event;
    return g_subAbort;
}
void FakeDelete(const void* task) {
    ++g_deleteCalls;
    g_deletedTask = task;
}
void* FakeClone(const void* task) {
    ++g_cloneCalls;
    g_clonedTask = task;
    return g_cloneResult.b;
}
int32 FakeEventType(const void*) {
    ++g_eventTypeCalls;
    return g_eventType;
}
int32 FakeEventTaskType(const void*) { return g_eventTaskType; }

std::vector<std::size_t> g_allocSizes;
int g_taskDeleteCalls = 0;
int g_simpleCtorCalls = 0;
int g_cleanupCalls = 0;
void* g_cleanupEntity = nullptr;
void** g_cleanupRef = nullptr;
int g_fenceCalls = 0;
std::vector<char> g_save;
int g_saveCalls = 0;
int g_serializeErrors = 0;
int g_serializeErrorArgs[2] = {-1, -1};
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
alignas(8) char storeEntries[48 * 0x18]
    asm("_ZN23CScriptedBrainTaskStore10ms_entriesE");
} // extern "C"

namespace {
// Store entry i: m_pPed +0x00, m_name[8] +0x08, m_pTask +0x10.
char* Entry(int i) { return storeEntries + i * 0x18; }
void SetEntry(int i, void* ped, void* task) {
    Put<void*>(Entry(i), 0x00, ped);
    Put<void*>(Entry(i), 0x10, task);
}
void* EntryPed(int i) { return Get<void*>(Entry(i), 0x00); }
void* EntryTask(int i) { return Get<void*>(Entry(i), 0x10); }

void ResetFakes() {
    for (Raw* r : {&g_ped, &g_otherPed, &g_sub, &g_stored,
                   &g_stored2, &g_cloneResult, &g_event,
                   &g_eventTask})
        std::memset(r->b, 0, sizeof(r->b));
    std::memset(storeEntries, 0, sizeof(storeEntries));
    for (void** vt : {g_subVtable, g_storedVtable, g_eventVtable,
                      g_eventTaskVtable})
        std::memset(vt, 0, 16 * sizeof(void*));
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
    g_storedVtable[1] = reinterpret_cast<void*>(&FakeDelete);
    g_storedVtable[2] = reinterpret_cast<void*>(&FakeClone);
    Put<void*>(g_stored.b, 0, g_storedVtable);
    Put<void*>(g_stored2.b, 0, g_storedVtable);
    g_eventVtable[2] = reinterpret_cast<void*>(&FakeEventType);
    Put<void*>(g_event.b, 0, g_eventVtable);
    Put<void*>(g_event.b, 0x18, g_eventTask.b);
    g_eventTaskVtable[5] =
        reinterpret_cast<void*>(&FakeEventTaskType);
    Put<void*>(g_eventTask.b, 0, g_eventTaskVtable);
    g_subType = 202;
    g_subAbort = true;
    g_subTypeCalls = g_subAbortCalls = 0;
    g_subAbortPriority = -1;
    g_subAbortPed = g_subAbortEvent = nullptr;
    g_deleteCalls = g_cloneCalls = 0;
    g_deletedTask = g_clonedTask = nullptr;
    g_eventType = 32;
    g_eventTypeCalls = 0;
    g_eventTaskType = 233;
    g_allocSizes.clear();
    g_taskDeleteCalls = g_simpleCtorCalls = 0;
    g_cleanupCalls = 0;
    g_cleanupEntity = nullptr;
    g_cleanupRef = nullptr;
    g_fenceCalls = 0;
    g_save.clear();
    g_saveCalls = 0;
    g_serializeErrors = 0;
    g_serializeErrorArgs[0] = g_serializeErrorArgs[1] = -1;
    useDataFence = 0;
}

using Task = CTaskComplexUseScriptedBrain;
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
Task* MakeTask(const char* name = "BRAIN") {
    Task* task = new Task(name);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    g_allocSizes.clear();
    return task;
}
// The allocator stub below is malloc-backed; noinline keeps
// -Wmismatched-new-delete quiet at the call sites.
__attribute__((noinline)) void FreeRaw(void* p) { std::free(p); }
void CheckPause(CTask* sub) {
    assert(sub != nullptr);
    assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x20);
    assert(g_simpleCtorCalls == 1);
    // Weak pause vtable is null on host: pointer reads 0x10.
    assert(Get<void*>(sub, 0) ==
           reinterpret_cast<void*>(std::uintptr_t{0x10}));
    assert(Get<void*>(sub, 0x10) == nullptr);
    assert(Get<uint16>(sub, 0x18) == 0);
    assert(Get<uint8>(sub, 0x1A) == 0xAB); // untouched
    assert(Get<uint8>(sub, 0x1B) == 0xAB); // untouched
    assert(Get<int32>(sub, 0x1C) == 2000);
    FreeRaw(sub);
}
} // namespace

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubCleanup(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void* entity, void** ref) {
    ++g_cleanupCalls;
    g_cleanupEntity = entity;
    g_cleanupRef = ref;
}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
    ++g_saveCalls;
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
    ++g_taskDeleteCalls;
    std::free(p);
}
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
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    ++g_simpleCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
void StubFence() asm("_Z12AddDataFencev");
void StubFence() { ++g_fenceCalls; }
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrors;
    g_serializeErrorArgs[0] = expected;
    g_serializeErrorArgs[1] = actual;
}
} // extern "C"

namespace {

void TestCtorCloneDtor() {
    ResetFakes();
    Task* task = new Task("BRAIN");
    assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x30);
    assert(task->GetTaskType() == 1800);
    assert(!task->m_bIsAborting);
    assert(std::strcmp(task->m_name, "BRAIN") == 0);
    // Bytes past the NUL and the 0x21..0x27 padding are the
    // allocation garbage, untouched (quirk).
    assert(static_cast<uint8>(task->m_name[6]) == 0xAB);
    assert(static_cast<uint8>(task->m_name[7]) == 0xAB);
    for (int off = 0x21; off < 0x28; ++off)
        assert(Get<uint8>(task, off) == 0xAB);
    assert(task->m_pTaskBeingPerformed == nullptr);
    assert(task->m_pParent == nullptr);
    assert(task->m_pSubTask == nullptr);

    task->m_bIsAborting = true;
    task->m_pTaskBeingPerformed =
        reinterpret_cast<CTask*>(g_stored.b);
    Task* clone = static_cast<Task*>(task->Clone());
    assert(clone != task);
    assert(std::strcmp(clone->m_name, "BRAIN") == 0);
    assert(!clone->m_bIsAborting); // reset, not copied
    assert(clone->m_pTaskBeingPerformed == nullptr);
    task->m_pTaskBeingPerformed = nullptr;
    delete clone; // D0: no stored task, just operator delete
    assert(g_deleteCalls == 0 && g_taskDeleteCalls == 1);
    delete task;
    assert(g_taskDeleteCalls == 2);

    ResetFakes();
    Task* seven = new Task("1234567"); // longest fitting name
    assert(std::strcmp(seven->m_name, "1234567") == 0);
    delete seven;
    Task* empty = new Task("");
    assert(empty->m_name[0] == '\0');
    delete empty;
}

void TestMakeAbortable() {
    ResetFakes();
    Task* task = MakeTask();
    const CEvent* event =
        reinterpret_cast<const CEvent*>(g_event.b);
    // Script command carrying task type 233: abort flag set,
    // subtask never asked.
    assert(!task->MakeAbortable(Ped(), 3, event));
    assert(task->m_bIsAborting);
    assert(g_subAbortCalls == 0);
    task->m_bIsAborting = false;
    // Other script task type: forwards.
    g_eventTaskType = 234;
    assert(task->MakeAbortable(Ped(), 3, event));
    assert(!task->m_bIsAborting);
    assert(g_subAbortCalls == 1 && g_subAbortPed == g_ped.b);
    assert(g_subAbortPriority == 3 && g_subAbortEvent == event);
    // Null script task: forwards.
    g_eventTaskType = 233;
    Put<void*>(g_event.b, 0x18, nullptr);
    assert(task->MakeAbortable(Ped(), 1, event));
    assert(g_subAbortCalls == 2);
    Put<void*>(g_event.b, 0x18, g_eventTask.b);
    // Other event type: forwards without reading the task.
    g_eventType = 31;
    assert(task->MakeAbortable(Ped(), 2, event));
    assert(g_subAbortCalls == 3 && !task->m_bIsAborting);
    // Null event: forwards, result passes through.
    g_subAbort = false;
    assert(!task->MakeAbortable(Ped(), 0, nullptr));
    assert(g_subAbortCalls == 4 && g_subAbortEvent == nullptr);
    FreeRaw(task);
}

void TestCreateFirst() {
    // No entry for the ped: pause fallback.
    ResetFakes();
    Task* task = MakeTask();
    CheckPause(task->CreateFirstSubTask(Ped()));
    assert(task->m_pTaskBeingPerformed == nullptr);
    // Entry at the last slot: stored task cloned.
    SetEntry(47, g_ped.b, g_stored.b);
    assert(task->CreateFirstSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_cloneResult.b));
    assert(g_cloneCalls == 1 && g_clonedTask == g_stored.b);
    assert(task->m_pTaskBeingPerformed ==
           reinterpret_cast<CTask*>(g_stored.b));
    // First matching entry wins, even with a null task: the
    // later duplicate for the same ped is never reached.
    ResetFakes();
    task = MakeTask();
    SetEntry(0, g_ped.b, nullptr);
    SetEntry(1, g_ped.b, g_stored.b);
    CheckPause(task->CreateFirstSubTask(Ped()));
    assert(task->m_pTaskBeingPerformed == nullptr);
    assert(g_cloneCalls == 0);
    // A previous performed task is overwritten, not cleared:
    // its store entry and the task itself stay untouched.
    ResetFakes();
    task = MakeTask();
    task->m_pTaskBeingPerformed =
        reinterpret_cast<CTask*>(g_stored2.b);
    SetEntry(0, g_otherPed.b, g_stored2.b);
    SetEntry(1, g_ped.b, g_stored.b);
    assert(task->CreateFirstSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_cloneResult.b));
    assert(task->m_pTaskBeingPerformed ==
           reinterpret_cast<CTask*>(g_stored.b));
    assert(EntryTask(0) == g_stored2.b);
    assert(g_deleteCalls == 0 && g_cleanupCalls == 0);
    FreeRaw(task);
}

void TestCreateNext() {
    // Subtask type 1801: finished, nullptr. The old performed
    // task is cleared from the store first: deleted, entry
    // task/ped nulled, ped reference cleaned up.
    ResetFakes();
    Task* task = MakeTask();
    task->m_pTaskBeingPerformed =
        reinterpret_cast<CTask*>(g_stored.b);
    SetEntry(3, g_otherPed.b, g_stored.b);
    g_subType = 1801;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(g_deleteCalls == 1 && g_deletedTask == g_stored.b);
    assert(EntryTask(3) == nullptr && EntryPed(3) == nullptr);
    assert(g_cleanupCalls == 1);
    assert(g_cleanupEntity == g_otherPed.b);
    assert(g_cleanupRef ==
           reinterpret_cast<void**>(Entry(3)));
    assert(task->m_pTaskBeingPerformed == nullptr);
    assert(g_cloneCalls == 0);
    // Not finished, entry for the ped: clone the stored task.
    ResetFakes();
    task = MakeTask();
    SetEntry(0, g_ped.b, g_stored.b);
    assert(task->CreateNextSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_cloneResult.b));
    assert(task->m_pTaskBeingPerformed ==
           reinterpret_cast<CTask*>(g_stored.b));
    // Not finished, no entry: pause.
    ResetFakes();
    task = MakeTask();
    CheckPause(task->CreateNextSubTask(Ped()));
    // Old task missing from the store: forgotten, not deleted.
    ResetFakes();
    task = MakeTask();
    task->m_pTaskBeingPerformed =
        reinterpret_cast<CTask*>(g_stored.b);
    CheckPause(task->CreateNextSubTask(Ped()));
    assert(g_deleteCalls == 0 && g_cleanupCalls == 0);
    assert(task->m_pTaskBeingPerformed == nullptr);
    // Duplicate entries for the old task: only the first is
    // cleared.
    ResetFakes();
    task = MakeTask();
    task->m_pTaskBeingPerformed =
        reinterpret_cast<CTask*>(g_stored.b);
    SetEntry(0, nullptr, g_stored.b); // ped already null
    SetEntry(1, g_otherPed.b, g_stored.b);
    g_subType = 1801;
    assert(task->CreateNextSubTask(Ped()) == nullptr);
    assert(g_deleteCalls == 1);
    assert(EntryTask(0) == nullptr);
    assert(EntryTask(1) == g_stored.b);
    assert(g_cleanupCalls == 0); // first entry had no ped
    FreeRaw(task);
}

void TestControl() {
    // Stored task is already the performed one: keep subtask.
    ResetFakes();
    Task* task = MakeTask();
    task->m_pTaskBeingPerformed =
        reinterpret_cast<CTask*>(g_stored.b);
    SetEntry(0, g_ped.b, g_stored.b);
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_subAbortCalls == 0 && g_cloneCalls == 0);
    // A different stored task, subtask abortable: adopt+clone.
    SetEntry(0, g_ped.b, g_stored2.b);
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_cloneResult.b));
    assert(g_subAbortCalls == 1 && g_subAbortPriority == 1);
    assert(g_subAbortPed == g_ped.b && g_subAbortEvent == nullptr);
    assert(task->m_pTaskBeingPerformed ==
           reinterpret_cast<CTask*>(g_stored2.b));
    assert(g_clonedTask == g_stored2.b);
    // Subtask refuses to abort: keep it, performed unchanged.
    SetEntry(0, g_ped.b, g_stored.b);
    g_subAbort = false;
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(task->m_pTaskBeingPerformed ==
           reinterpret_cast<CTask*>(g_stored2.b));
    // Stored task gone, abortable: performed cleared, nullptr.
    ResetFakes();
    task = MakeTask();
    task->m_pTaskBeingPerformed =
        reinterpret_cast<CTask*>(g_stored.b);
    assert(task->ControlSubTask(Ped()) == nullptr);
    assert(task->m_pTaskBeingPerformed == nullptr);
    assert(g_subAbortCalls == 1);
    // Nothing stored, nothing performed: keep subtask, the
    // abort check is not even made.
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_sub.b));
    assert(g_subAbortCalls == 1);
    // Last entry slot is searched too.
    SetEntry(47, g_ped.b, g_stored.b);
    assert(task->ControlSubTask(Ped()) ==
           reinterpret_cast<CTask*>(g_cloneResult.b));
    assert(task->m_pTaskBeingPerformed ==
           reinterpret_cast<CTask*>(g_stored.b));
    FreeRaw(task);
}

void TestDtorClear() {
    // Performed task in the store: deleted, entry cleared,
    // ped reference cleaned up.
    ResetFakes();
    Task* task = MakeTask();
    task->m_pTaskBeingPerformed =
        reinterpret_cast<CTask*>(g_stored.b);
    SetEntry(5, g_ped.b, g_stored.b);
    delete task;
    assert(g_deleteCalls == 1 && g_deletedTask == g_stored.b);
    assert(EntryTask(5) == nullptr && EntryPed(5) == nullptr);
    assert(g_cleanupCalls == 1 && g_cleanupEntity == g_ped.b);
    assert(g_taskDeleteCalls == 1);
    // Performed task not in the store: not deleted (quirk).
    ResetFakes();
    task = MakeTask();
    task->m_pTaskBeingPerformed =
        reinterpret_cast<CTask*>(g_stored.b);
    delete task;
    assert(g_deleteCalls == 0 && g_cleanupCalls == 0);
    assert(g_taskDeleteCalls == 1);
}

int g_weirdTypeCalls = 0;
int g_weirdTypes[3] = {1800, 1800, 1800};
struct WeirdTask : Task {
    explicit WeirdTask(const char* name) : Task(name) {}
    int32 GetTaskType() const override {
        return g_weirdTypes[g_weirdTypeCalls++];
    }
};

void TestSerialize() {
    ResetFakes();
    Task* task = MakeTask("BRAIN");
    task->Serialize();
    assert(g_fenceCalls == 0);
    assert(g_saveCalls == 2);
    assert(g_save.size() == 4 + 8);
    int32 savedType;
    std::memcpy(&savedType, g_save.data(), 4);
    assert(savedType == 1800);
    // All 8 name bytes saved in place, garbage included.
    assert(std::memcmp(g_save.data() + 4, task->m_name, 8) == 0);
    assert(g_serializeErrors == 0);
    // With the data fence on: one fence per save.
    useDataFence = 1;
    task->Serialize();
    assert(g_fenceCalls == 2);
    FreeRaw(task);
    // Wrong type: value still saved, error reported with the
    // third GetTaskType call, name not saved.
    ResetFakes();
    g_weirdTypeCalls = 0;
    g_weirdTypes[0] = 1800;
    g_weirdTypes[1] = 1801;
    g_weirdTypes[2] = 1802;
    WeirdTask* weird = new WeirdTask("BRAIN");
    weird->Serialize();
    assert(g_weirdTypeCalls == 3);
    assert(g_saveCalls == 1 && g_save.size() == 4);
    std::memcpy(&savedType, g_save.data(), 4);
    assert(savedType == 1800);
    assert(g_serializeErrors == 1);
    assert(g_serializeErrorArgs[0] == 1800);
    assert(g_serializeErrorArgs[1] == 1802);
    FreeRaw(weird);
}

} // namespace

int main() {
    TestCtorCloneDtor();
    TestMakeAbortable();
    TestCreateFirst();
    TestCreateNext();
    TestControl();
    TestDtorClear();
    TestSerialize();
    std::printf("test_task_complex_use_scripted_brain: OK\n");
    return 0;
}
