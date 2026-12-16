// Host tests for CScriptedBrainTaskStore
// (source/game/Task/ScriptedBrainTaskStore.cpp). Recording
// fakes for the two externals; both are already reversed
// (Core/Entity.cpp), so their stubs are weak (attribute in
// front of the out-of-line definition). No libc/libm/std::/
// new/delete/vtable/typeinfo stubs; no vptr asserted (fake
// tasks carry a hand-built vtable whose slot 1 is the
// deleting destructor). ms_entries comes from the real .cpp
// and is inspected through an asm-labelled mirror.
// Reversed != verified: these pin the disassembly behaviour,
// not device behaviour.
#undef NDEBUG
#include <cstddef>
#include <cstdio>
#include <cstring>

#include "game/Task/ScriptedBrainTaskStore.h"

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)

struct Raw {
    alignas(8) char b[0x40];
};
Raw g_peds[4];
Raw g_tasks[6];
void* g_taskVtable[4];

int g_deleteCalls = 0;
const void* g_deleted[8] = {};
// When set, the fake deleting destructor writes this ped
// into entry g_mutateEntry (pins the m_pPed re-read).
int g_mutateEntry = -1;
void* g_mutatePed = nullptr;

struct MirrorEntry {
    void* m_pPed;
    char m_name[8];
    void* m_pTask;
};
extern "C" {
extern MirrorEntry g_entries[48]
    asm("_ZN23CScriptedBrainTaskStore10ms_entriesE");
} // extern "C"

void FakeDelete(const void* task) {
    if (g_deleteCalls < 8)
        g_deleted[g_deleteCalls] = task;
    ++g_deleteCalls;
    if (g_mutateEntry >= 0)
        g_entries[g_mutateEntry].m_pPed = g_mutatePed;
}

int g_registerCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
void* g_registerRefValue = nullptr; // *ref at call time
int g_cleanupCalls = 0;
void* g_cleanupEntity = nullptr;
void** g_cleanupRef = nullptr;
} // namespace

// --- weak stubs (already reversed in Core/Entity.cpp) -------
extern "C" {
__attribute__((weak)) void StubRegister(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity,
                                        void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
    g_registerRefValue = *ref;
}
__attribute__((weak)) void StubCleanup(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void* entity,
                                       void** ref) {
    ++g_cleanupCalls;
    g_cleanupEntity = entity;
    g_cleanupRef = ref;
}
} // extern "C"

namespace {
using Store = CScriptedBrainTaskStore;

CPed* Ped(int i) {
    return reinterpret_cast<CPed*>(g_peds[i].b);
}
CTask* Task(int i) {
    return reinterpret_cast<CTask*>(g_tasks[i].b);
}
void SetEntry(int i, void* ped, void* task) {
    g_entries[i].m_pPed = ped;
    std::memcpy(g_entries[i].m_name, "BRAIN123", 8);
    g_entries[i].m_pTask = task;
}
bool NameKept(int i) {
    return std::memcmp(g_entries[i].m_name, "BRAIN123", 8) == 0;
}

void Reset() {
    std::memset(g_entries, 0, sizeof(g_entries));
    std::memset(g_taskVtable, 0, sizeof(g_taskVtable));
    g_taskVtable[1] = reinterpret_cast<void*>(&FakeDelete);
    void* vtable = g_taskVtable;
    for (Raw& t : g_tasks) {
        std::memset(t.b, 0, sizeof(t.b));
        std::memcpy(t.b, &vtable, sizeof(void*));
    }
    g_deleteCalls = 0;
    std::memset(g_deleted, 0, sizeof(g_deleted));
    g_mutateEntry = -1;
    g_mutatePed = nullptr;
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = g_cleanupEntity = nullptr;
    g_registerRef = g_cleanupRef = nullptr;
    g_registerRefValue = nullptr;
}

void TestSetAndGet() {
    Reset();
    // Empty store: first free entry, reference registered
    // after m_pPed is stored, task returned.
    CHECK(Store::SetTask(Ped(0), Task(0)) == Task(0));
    CHECK(g_entries[0].m_pPed == Ped(0));
    CHECK(g_entries[0].m_pTask == Task(0));
    CHECK(g_registerCalls == 1);
    CHECK(g_registerEntity == Ped(0));
    CHECK(g_registerRef == &g_entries[0].m_pPed);
    CHECK(g_registerRefValue == Ped(0));
    CHECK(g_deleteCalls == 0);
    CHECK(Store::GetTask(Ped(0)) == Task(0));
    CHECK(Store::GetTask(Ped(1)) == nullptr);

    // Same ped again: old task deleted, no re-register.
    CHECK(Store::SetTask(Ped(0), Task(1)) == Task(1));
    CHECK(g_deleteCalls == 1 && g_deleted[0] == Task(0));
    CHECK(g_registerCalls == 1);
    CHECK(g_entries[0].m_pTask == Task(1));

    // Second ped takes the next free entry; a null task is
    // stored and returned as-is, and GetTask finds the
    // entry anyway (first match wins over later entries).
    CHECK(Store::SetTask(Ped(1), nullptr) == nullptr);
    CHECK(g_entries[1].m_pPed == Ped(1));
    CHECK(g_entries[1].m_pTask == nullptr);
    SetEntry(2, Ped(1), Task(2));
    CHECK(Store::GetTask(Ped(1)) == nullptr);
    CHECK(g_deleteCalls == 1);

    // Re-setting the stored task deletes it and stores the
    // dangling pointer (quirk).
    CHECK(Store::SetTask(Ped(0), Task(1)) == Task(1));
    CHECK(g_deleteCalls == 2 && g_deleted[1] == Task(1));
    CHECK(g_entries[0].m_pTask == Task(1));
}

void TestSetFreeEntryStaleTaskAndGaps() {
    Reset();
    SetEntry(0, Ped(0), Task(0));
    SetEntry(1, nullptr, Task(1)); // free but stale task
    SetEntry(2, Ped(1), Task(2));
    // First free entry is 1 even though ped is also absent
    // later; its stale task is deleted, name untouched.
    CHECK(Store::SetTask(Ped(2), Task(3)) == Task(3));
    CHECK(g_entries[1].m_pPed == Ped(2));
    CHECK(g_entries[1].m_pTask == Task(3));
    CHECK(NameKept(1));
    CHECK(g_deleteCalls == 1 && g_deleted[0] == Task(1));
    CHECK(g_registerCalls == 1);
    CHECK(g_registerRef == &g_entries[1].m_pPed);

    // Existing ped later in the table beats an earlier
    // free entry: scan checks match before remembering
    // free slots only for the no-match path.
    Reset();
    SetEntry(0, nullptr, nullptr);
    SetEntry(5, Ped(0), Task(0));
    CHECK(Store::SetTask(Ped(0), Task(1)) == Task(1));
    CHECK(g_entries[5].m_pTask == Task(1));
    CHECK(g_entries[0].m_pPed == nullptr);
    CHECK(g_registerCalls == 0);
    CHECK(g_deleteCalls == 1 && g_deleted[0] == Task(0));
}

void TestSetFullAndNullPed() {
    Reset();
    for (int i = 0; i < 48; ++i)
        SetEntry(i, Ped(0), nullptr);
    // Full and ped absent: new task deleted, nullptr back.
    CHECK(Store::SetTask(Ped(1), Task(0)) == nullptr);
    CHECK(g_deleteCalls == 1 && g_deleted[0] == Task(0));
    CHECK(g_registerCalls == 0);
    // Full with a null task: nothing deleted.
    CHECK(Store::SetTask(Ped(1), nullptr) == nullptr);
    CHECK(g_deleteCalls == 1);
    // Full but ped present (entry 0): replaces in place.
    CHECK(Store::SetTask(Ped(0), Task(1)) == Task(1));
    CHECK(g_entries[0].m_pTask == Task(1));
    CHECK(g_deleteCalls == 1);

    // Null ped matches the first free entry as an existing
    // entry: no registration, stale task deleted.
    Reset();
    SetEntry(0, Ped(0), Task(0));
    SetEntry(1, nullptr, Task(1));
    CHECK(Store::SetTask(nullptr, Task(2)) == Task(2));
    CHECK(g_entries[1].m_pPed == nullptr);
    CHECK(g_entries[1].m_pTask == Task(2));
    CHECK(g_registerCalls == 0);
    CHECK(g_deleteCalls == 1 && g_deleted[0] == Task(1));
    CHECK(Store::GetTask(nullptr) == Task(2));
}

void TestClearByTask() {
    Reset();
    SetEntry(0, Ped(0), Task(0));
    SetEntry(1, Ped(1), Task(0)); // duplicate task
    SetEntry(2, Ped(2), Task(1));
    // Only the first entry holding the task is cleared.
    Store::Clear(Task(0));
    CHECK(g_deleteCalls == 1 && g_deleted[0] == Task(0));
    CHECK(g_entries[0].m_pPed == nullptr);
    CHECK(g_entries[0].m_pTask == nullptr);
    CHECK(NameKept(0));
    CHECK(g_cleanupCalls == 1);
    CHECK(g_cleanupEntity == Ped(0));
    CHECK(g_cleanupRef == &g_entries[0].m_pPed);
    CHECK(g_entries[1].m_pPed == Ped(1));
    CHECK(g_entries[1].m_pTask == Task(0));

    // Task not in the store: left alive, nothing touched.
    Store::Clear(Task(3));
    CHECK(g_deleteCalls == 1);
    CHECK(g_cleanupCalls == 1);

    // Clear(nullptr) clears the first task-less entry's
    // ped reference (quirk), deleting nothing.
    Reset();
    SetEntry(0, Ped(0), Task(0));
    SetEntry(1, Ped(1), nullptr);
    Store::Clear(static_cast<CTask*>(nullptr));
    CHECK(g_deleteCalls == 0);
    CHECK(g_cleanupCalls == 1 && g_cleanupEntity == Ped(1));
    CHECK(g_entries[1].m_pPed == nullptr);
    CHECK(g_entries[0].m_pPed == Ped(0));

    // Entry with no ped: task deleted, no cleanup call.
    Reset();
    SetEntry(3, nullptr, Task(0));
    Store::Clear(Task(0));
    CHECK(g_deleteCalls == 1);
    CHECK(g_cleanupCalls == 0);
    CHECK(g_entries[3].m_pTask == nullptr);

    // m_pPed is re-read after the delete: a destructor
    // that rewrites the entry changes who gets cleaned up.
    Reset();
    SetEntry(0, Ped(0), Task(0));
    g_mutateEntry = 0;
    g_mutatePed = Ped(1);
    Store::Clear(Task(0));
    CHECK(g_cleanupCalls == 1 && g_cleanupEntity == Ped(1));
    CHECK(g_entries[0].m_pPed == nullptr);
}

void TestClearByPed() {
    Reset();
    SetEntry(0, Ped(0), Task(0));
    SetEntry(1, Ped(0), Task(1)); // duplicate ped
    Store::Clear(Ped(0));
    CHECK(g_deleteCalls == 1 && g_deleted[0] == Task(0));
    CHECK(g_entries[0].m_pPed == nullptr);
    CHECK(g_entries[0].m_pTask == nullptr);
    CHECK(NameKept(0));
    CHECK(g_cleanupCalls == 1 && g_cleanupEntity == Ped(0));
    CHECK(g_cleanupRef == &g_entries[0].m_pPed);
    CHECK(g_entries[1].m_pPed == Ped(0));
    CHECK(g_entries[1].m_pTask == Task(1));

    // Ped not in the store: nothing happens.
    Store::Clear(Ped(3));
    CHECK(g_deleteCalls == 1 && g_cleanupCalls == 1);

    // Entry with a ped but no task: reference cleaned up,
    // nothing deleted.
    Reset();
    SetEntry(2, Ped(1), nullptr);
    Store::Clear(Ped(1));
    CHECK(g_deleteCalls == 0);
    CHECK(g_cleanupCalls == 1 && g_cleanupEntity == Ped(1));
    CHECK(g_entries[2].m_pPed == nullptr);

    // Clear(nullptr ped) matches the first free entry and
    // deletes its stale task, with no cleanup (quirk).
    Reset();
    SetEntry(0, Ped(0), Task(0));
    SetEntry(1, nullptr, Task(1));
    Store::Clear(static_cast<CPed*>(nullptr));
    CHECK(g_deleteCalls == 1 && g_deleted[0] == Task(1));
    CHECK(g_cleanupCalls == 0);
    CHECK(g_entries[1].m_pTask == nullptr);
    CHECK(g_entries[0].m_pTask == Task(0));
}
} // namespace

int main() {
    TestSetAndGet();
    TestSetFreeEntryStaleTaskAndGaps();
    TestSetFullAndNullPed();
    TestClearByTask();
    TestClearByPed();
    if (g_failures == 0)
        std::printf("test_scripted_brain_task_store: OK\n");
    return g_failures == 0 ? 0 : 1;
}
