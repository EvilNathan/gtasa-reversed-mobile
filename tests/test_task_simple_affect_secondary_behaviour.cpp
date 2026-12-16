// Host tests for CTaskSimpleAffectSecondaryBehaviour
// (source/game/Task/TaskSimpleAffectSecondaryBehaviour.cpp).
// Recording fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the out-of-line
// definition), the rest are strong and live only here. The
// CTaskSimple base and CTask::operator new/delete are strong
// (collision_stubs.cpp only carries weak inert versions).
// No libc/libm/std::/global new/delete/vtable stubs; the
// base class typeinfo is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG // asserts carry side effects; suite builds Release
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

#include "game/Task/TaskSimpleAffectSecondaryBehaviour.h"

namespace {
struct Raw {
    alignas(8) char b[0x600];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
Raw g_ped;
Raw g_intelligence;

int g_getCalls = 0;
const void* g_getManager = nullptr;
int32 g_getSlot = -1;
void* g_existing = nullptr;
int g_setCalls = 0;
void* g_setManager = nullptr;
void* g_setTask = nullptr;
int32 g_setSlot = -1;

int g_newCalls = 0;
std::size_t g_newSize = 0;
int g_deleteCalls = 0;

void ResetCounts() {
    g_getCalls = g_setCalls = 0;
    g_getManager = nullptr;
    g_getSlot = -1;
    g_existing = nullptr;
    g_setManager = g_setTask = nullptr;
    g_setSlot = -1;
    g_newCalls = g_deleteCalls = 0;
    g_newSize = 0;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    *reinterpret_cast<void**>(g_ped.b + 0x538) = g_intelligence.b;
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
void* Manager() { return g_intelligence.b + 8; }

// Recording task used both as the existing secondary task and
// as the owned m_pTask.
struct FakeTask : CTaskSimple {
    bool abortResult = true;
    int abortCalls = 0;
    CPed* abortPed = nullptr;
    int32 abortPriority = -1;
    const CEvent* abortEvent = nullptr;
    int cloneCalls = 0;
    FakeTask* cloneToReturn = nullptr;
    static int s_dtorCalls;

    ~FakeTask() override { ++s_dtorCalls; }
    CTask* Clone() const override {
        ++const_cast<FakeTask*>(this)->cloneCalls;
        return cloneToReturn;
    }
    int32 GetTaskType() const override { return 999; }
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override {
        ++abortCalls;
        abortPed = ped;
        abortPriority = priority;
        abortEvent = event;
        return abortResult;
    }
    bool ProcessPed(CPed*) override { return true; }
};
int FakeTask::s_dtorCalls = 0;
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"

// --- strong stubs (base / not reversed yet) ---------------------
extern "C" {
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    *reinterpret_cast<void**>(static_cast<char*>(self) + 0x8) =
        nullptr; // m_pParent
}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) {}
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimpleTask(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimpleTask(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    ++g_newCalls;
    g_newSize = size;
    return std::malloc(size);
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) {
    ++g_deleteCalls;
    std::free(p);
}
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void StubSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
__attribute__((weak)) void StubSerialize(void*) {}
__attribute__((weak)) void* StubGetTaskSecondary(
    const void* manager, int32 slot)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
__attribute__((weak)) void* StubGetTaskSecondary(
    const void* manager, int32 slot) {
    ++g_getCalls;
    g_getManager = manager;
    g_getSlot = slot;
    return g_existing;
}
__attribute__((weak)) void StubSetTaskSecondary(void* manager,
                                                void* task,
                                                int32 slot)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
__attribute__((weak)) void StubSetTaskSecondary(void* manager,
                                                void* task,
                                                int32 slot) {
    ++g_setCalls;
    g_setManager = manager;
    g_setTask = task;
    g_setSlot = slot;
}
} // extern "C"

int main() {
    // Ctor stores flag/slot/task; type 306; MakeAbortable
    // always false; dtor deletes the owned task.
    {
        ResetCounts();
        FakeTask::s_dtorCalls = 0;
        auto* owned = new FakeTask();
        {
            CTaskSimpleAffectSecondaryBehaviour task(true, 4,
                                                     owned);
            assert(task.m_bAddTask);
            assert(task.m_nSecondarySlot == 4);
            assert(task.m_pTask == owned);
            assert(task.m_pParent == nullptr);
            assert(sizeof(task) == 0x20);
            assert(task.GetTaskType() == 306);
            assert(!task.MakeAbortable(nullptr, 0, nullptr));
            assert(!task.MakeAbortable(Ped(), 2, nullptr));
        }
        assert(FakeTask::s_dtorCalls == 1);
    }
    // Dtor with null task is fine.
    {
        CTaskSimpleAffectSecondaryBehaviour task(false, 0,
                                                 nullptr);
    }

    // Add mode, no existing secondary: clone installed, true.
    {
        ResetCounts();
        FakeTask owned;
        FakeTask cloned;
        owned.cloneToReturn = &cloned;
        CTaskSimpleAffectSecondaryBehaviour task(true, 4, &owned);
        // Prevent the dtor from deleting the stack fake.
        assert(task.ProcessPed(Ped()));
        task.m_pTask = nullptr;
        assert(g_getCalls == 1);
        assert(g_getManager == Manager());
        assert(g_getSlot == 4);
        assert(owned.cloneCalls == 1);
        assert(g_setCalls == 1);
        assert(g_setManager == Manager());
        assert(g_setTask == &cloned);
        assert(g_setSlot == 4);
    }
    // Add mode, existing aborts (priority 1): clone installed.
    {
        ResetCounts();
        FakeTask existing;
        existing.abortResult = true;
        g_existing = &existing;
        FakeTask owned;
        FakeTask cloned;
        owned.cloneToReturn = &cloned;
        CTaskSimpleAffectSecondaryBehaviour task(true, 2, &owned);
        assert(task.ProcessPed(Ped()));
        task.m_pTask = nullptr;
        assert(existing.abortCalls == 1);
        assert(existing.abortPed == Ped());
        assert(existing.abortPriority == 1);
        assert(existing.abortEvent == nullptr);
        assert(g_setCalls == 1);
        assert(g_setTask == &cloned);
        assert(g_setSlot == 2);
    }
    // Add mode, existing refuses abort: false, nothing set,
    // owned task not cloned.
    {
        ResetCounts();
        FakeTask existing;
        existing.abortResult = false;
        g_existing = &existing;
        FakeTask owned;
        CTaskSimpleAffectSecondaryBehaviour task(true, 2, &owned);
        assert(!task.ProcessPed(Ped()));
        task.m_pTask = nullptr;
        assert(existing.abortCalls == 1);
        assert(existing.abortPriority == 1);
        assert(owned.cloneCalls == 0);
        assert(g_setCalls == 0);
    }
    // Remove mode, existing present: abort priority 0, false
    // regardless of the abort result; nothing set/cloned.
    for (bool abortResult : {true, false}) {
        ResetCounts();
        FakeTask existing;
        existing.abortResult = abortResult;
        g_existing = &existing;
        FakeTask owned;
        CTaskSimpleAffectSecondaryBehaviour task(false, 3,
                                                 &owned);
        assert(!task.ProcessPed(Ped()));
        task.m_pTask = nullptr;
        assert(existing.abortCalls == 1);
        assert(existing.abortPed == Ped());
        assert(existing.abortPriority == 0);
        assert(existing.abortEvent == nullptr);
        assert(owned.cloneCalls == 0);
        assert(g_setCalls == 0);
    }
    // Remove mode, no existing: true immediately.
    {
        ResetCounts();
        CTaskSimpleAffectSecondaryBehaviour task(false, 3,
                                                 nullptr);
        assert(task.ProcessPed(Ped()));
        assert(g_getCalls == 1);
        assert(g_getSlot == 3);
        assert(g_setCalls == 0);
    }

    // Clone: owned task cloned first, copy allocated 0x20 via
    // CTask::operator new with same flag/slot; deleting the
    // copy deletes its task clone.
    {
        FakeTask::s_dtorCalls = 0;
        auto* taskClone = new FakeTask();
        ResetCounts(); // after FakeTask's CTask::operator new
        FakeTask owned;
        owned.cloneToReturn = taskClone;
        CTaskSimpleAffectSecondaryBehaviour task(true, 5, &owned);
        CTask* copy = task.Clone();
        task.m_pTask = nullptr;
        assert(copy != nullptr);
        assert(copy != static_cast<CTask*>(&task));
        assert(owned.cloneCalls == 1);
        assert(g_newCalls == 1);
        assert(g_newSize == 0x20);
        auto* typed =
            static_cast<CTaskSimpleAffectSecondaryBehaviour*>(
                copy);
        assert(typed->m_bAddTask);
        assert(typed->m_nSecondarySlot == 5);
        assert(typed->m_pTask == taskClone);
        assert(typed->GetTaskType() == 306);
        delete copy;
        assert(FakeTask::s_dtorCalls == 1);
        assert(g_deleteCalls == 2); // taskClone + copy
    }
    // Clone with null owned task: copy's task stays null
    // (Clone null-checks, unlike ProcessPed add mode).
    {
        ResetCounts();
        CTaskSimpleAffectSecondaryBehaviour task(false, 1,
                                                 nullptr);
        CTask* copy = task.Clone();
        assert(copy != nullptr);
        auto* typed =
            static_cast<CTaskSimpleAffectSecondaryBehaviour*>(
                copy);
        assert(!typed->m_bAddTask);
        assert(typed->m_nSecondarySlot == 1);
        assert(typed->m_pTask == nullptr);
        delete copy;
        assert(g_deleteCalls == 1);
    }

    std::printf(
        "test_task_simple_affect_secondary_behaviour: OK\n");
    return 0;
}
