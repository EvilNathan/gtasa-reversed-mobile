// Host tests for CTaskManager (source/game/Task/TaskManager.cpp).
// Fakes are raw objects with a hand-built vtable in the exact
// CTask/CTaskSimple/CTaskComplex slot order, so no base-class
// ctor/dtor, operator new/delete, vtable or typeinfo stubs are
// needed; TaskManager.cpp has no undefined symbols of its own.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#include <cassert>
#include <cstdio>
#include <vector>

#include "game/Task/TaskManager.h"

namespace {

std::vector<int> g_deleted;
std::vector<int> g_abortPriorities;
std::vector<int> g_stopTimerIds;
int g_processCalls = 0;
int g_nextId = 1000;

struct Fake {
    void** vtbl;    // 0x00, as in CTask
    CTask* parent;  // 0x08, CTask::m_pParent
    int id;
    int type;
    bool simple;
    CTask* sub;
    CTask* first;      // CreateFirstSubTask result (consumed)
    CTask* next;       // CreateNextSubTask result (consumed)
    CTask* controlled; // ControlSubTask result if useControlled
    bool useControlled = false;
    bool nextFactory = false; // CreateNextSubTask makes a simple
    bool processResult = true;
    bool abortResult = true;
    int processCalls = 0;
    int abortCalls = 0;
    int getSubCalls = 0;
    int createFirstCalls = 0;
    int createNextCalls = 0;
    int controlCalls = 0;
};

CTask* AsTask(Fake* fake) { return reinterpret_cast<CTask*>(fake); }
Fake* AsFake(CTask* task) { return reinterpret_cast<Fake*>(task); }

void DeleteTask(CTask* task) {
    if (!task)
        return;
    auto* d0 = reinterpret_cast<void (*)(void*)>(AsFake(task)->vtbl[1]);
    d0(task);
}

void FakeD1(void*) {}
void FakeD0(void* self) {
    Fake* fake = static_cast<Fake*>(self);
    // Like CTaskComplex::~CTaskComplex: the subtask goes too.
    DeleteTask(fake->sub);
    g_deleted.push_back(fake->id);
    delete fake;
}
void* FakeClone(const void*) { return nullptr; }
void* FakeGetSubTask(const void* self) {
    Fake* fake = const_cast<Fake*>(static_cast<const Fake*>(self));
    fake->getSubCalls++;
    return fake->sub;
}
bool FakeIsSimple(const void* self) {
    return static_cast<const Fake*>(self)->simple;
}
int FakeGetType(const void* self) {
    return static_cast<const Fake*>(self)->type;
}
void FakeStopTimer(void* self, const void*) {
    g_stopTimerIds.push_back(static_cast<Fake*>(self)->id);
}
bool FakeMakeAbortable(void* self, void*, int priority, const void*) {
    Fake* fake = static_cast<Fake*>(self);
    fake->abortCalls++;
    g_abortPriorities.push_back(priority);
    return fake->abortResult;
}
void FakeSerialize(void*) {}
bool FakeProcessPed(void* self, void*) {
    Fake* fake = static_cast<Fake*>(self);
    fake->processCalls++;
    g_processCalls++;
    return fake->processResult;
}
bool FakeSetPedPosition(void*, void*) { return false; }
// Mirrors CTaskComplex::SetSubTask (0x5D7560): delete the old
// subtask, store the new one, set its parent.
void FakeSetSubTask(void* self, void* subTask) {
    Fake* fake = static_cast<Fake*>(self);
    if (fake->sub == subTask)
        return;
    DeleteTask(fake->sub);
    fake->sub = static_cast<CTask*>(subTask);
    if (subTask)
        AsFake(fake->sub)->parent = AsTask(fake);
}
Fake* NewFake(int id, int type, bool simple);
void* FakeCreateNext(void* self, void*) {
    Fake* fake = static_cast<Fake*>(self);
    fake->createNextCalls++;
    if (fake->nextFactory)
        return AsTask(NewFake(g_nextId++, 900, true));
    CTask* next = fake->next;
    fake->next = nullptr;
    return next;
}
void* FakeCreateFirst(void* self, void*) {
    Fake* fake = static_cast<Fake*>(self);
    fake->createFirstCalls++;
    CTask* first = fake->first;
    fake->first = nullptr;
    return first;
}
void* FakeControl(void* self, void*) {
    Fake* fake = static_cast<Fake*>(self);
    fake->controlCalls++;
    return fake->useControlled ? fake->controlled : fake->sub;
}

// Slot order TERAMATI from the original vtables: 0 D1, 1 D0,
// 2 Clone, 3 GetSubTask, 4 IsSimpleTask, 5 GetTaskType,
// 6 StopTimer, 7 MakeAbortable, 8 Serialize, then simple:
// 9 ProcessPed, 10 SetPedPosition; complex: 9 SetSubTask,
// 10 CreateNextSubTask, 11 CreateFirstSubTask, 12 ControlSubTask.
void* g_simpleVTable[] = {
    reinterpret_cast<void*>(&FakeD1),
    reinterpret_cast<void*>(&FakeD0),
    reinterpret_cast<void*>(&FakeClone),
    reinterpret_cast<void*>(&FakeGetSubTask),
    reinterpret_cast<void*>(&FakeIsSimple),
    reinterpret_cast<void*>(&FakeGetType),
    reinterpret_cast<void*>(&FakeStopTimer),
    reinterpret_cast<void*>(&FakeMakeAbortable),
    reinterpret_cast<void*>(&FakeSerialize),
    reinterpret_cast<void*>(&FakeProcessPed),
    reinterpret_cast<void*>(&FakeSetPedPosition),
};
void* g_complexVTable[] = {
    reinterpret_cast<void*>(&FakeD1),
    reinterpret_cast<void*>(&FakeD0),
    reinterpret_cast<void*>(&FakeClone),
    reinterpret_cast<void*>(&FakeGetSubTask),
    reinterpret_cast<void*>(&FakeIsSimple),
    reinterpret_cast<void*>(&FakeGetType),
    reinterpret_cast<void*>(&FakeStopTimer),
    reinterpret_cast<void*>(&FakeMakeAbortable),
    reinterpret_cast<void*>(&FakeSerialize),
    reinterpret_cast<void*>(&FakeSetSubTask),
    reinterpret_cast<void*>(&FakeCreateNext),
    reinterpret_cast<void*>(&FakeCreateFirst),
    reinterpret_cast<void*>(&FakeControl),
};

Fake* NewFake(int id, int type, bool simple) {
    Fake* fake = new Fake{};
    fake->vtbl = simple ? g_simpleVTable : g_complexVTable;
    fake->parent = nullptr;
    fake->id = id;
    fake->type = type;
    fake->simple = simple;
    fake->sub = fake->first = fake->next = fake->controlled = nullptr;
    return fake;
}

bool WasDeleted(int id) {
    for (int deleted : g_deleted) {
        if (deleted == id)
            return true;
    }
    return false;
}

void ResetGlobals() {
    g_deleted.clear();
    g_abortPriorities.clear();
    g_stopTimerIds.clear();
    g_processCalls = 0;
}

char g_pedStorage[16];
CPed* Ped() { return reinterpret_cast<CPed*>(g_pedStorage); }

} // namespace

int main() {
    // Ctor: all slots null, ped stored.
    {
        CTaskManager manager(Ped());
        assert(manager.m_pPed == Ped());
        assert(manager.GetActiveTask() == nullptr);
        assert(manager.GetSimplestActiveTask() == nullptr);
        assert(manager.GetSimplestTask(3) == nullptr);
        assert(CTaskManager::GetSimplestTask(nullptr) == nullptr);
        // Quirk: nullptr counts as a secondary task.
        assert(manager.HasTaskSecondary(nullptr));
    }

    // SetTask: simple task, same-pointer no-op, replace and
    // clear delete the old task. The bool is ignored.
    {
        ResetGlobals();
        CTaskManager manager(Ped());
        Fake* a = NewFake(1, 10, true);
        manager.SetTask(AsTask(a), 3, false);
        assert(manager.m_tasks[3] == AsTask(a));
        assert(manager.GetActiveTask() == AsTask(a));
        manager.SetTask(AsTask(a), 3, true);
        assert(!WasDeleted(1));
        Fake* b = NewFake(2, 11, true);
        manager.SetTask(AsTask(b), 3, false);
        assert(WasDeleted(1));
        assert(manager.m_tasks[3] == AsTask(b));
        manager.SetTask(nullptr, 3, false);
        assert(WasDeleted(2));
        assert(manager.m_tasks[3] == nullptr);
    }

    // SetTask builds the subtask chain complex -> complex ->
    // simple and sets parents.
    {
        ResetGlobals();
        CTaskManager manager(Ped());
        Fake* leaf = NewFake(3, 30, true);
        Fake* mid = NewFake(4, 31, false);
        mid->first = AsTask(leaf);
        Fake* top = NewFake(5, 32, false);
        top->first = AsTask(mid);
        manager.SetTask(AsTask(top), 4, false);
        assert(manager.m_tasks[4] == AsTask(top));
        assert(top->sub == AsTask(mid));
        assert(mid->sub == AsTask(leaf));
        assert(leaf->parent == AsTask(mid));
        assert(mid->parent == AsTask(top));
        assert(manager.GetSimplestTask(4) == AsTask(leaf));
        assert(manager.GetSimplestActiveTask() == AsTask(leaf));
        assert(top->createFirstCalls == 1 && mid->createFirstCalls == 1);
    }

    // SetTask: CreateFirstSubTask returns null and there is no
    // parent, so the leaf stays complex and the slot task is
    // deleted again.
    {
        ResetGlobals();
        CTaskManager manager(Ped());
        Fake* top = NewFake(6, 40, false); // first == nullptr
        manager.SetTask(AsTask(top), 4, false);
        assert(WasDeleted(6));
        assert(manager.m_tasks[4] == nullptr);
    }

    // FindActiveTaskByType: active chain first (GetSubTask is
    // called even on the match), then secondary chains.
    {
        ResetGlobals();
        CTaskManager manager(Ped());
        Fake* leaf = NewFake(7, 50, true);
        Fake* top = NewFake(8, 51, false);
        top->first = AsTask(leaf);
        manager.SetTask(AsTask(top), 3, false);
        Fake* secondary = NewFake(9, 52, true);
        manager.SetTaskSecondary(AsTask(secondary), 0);
        int getSubBefore = top->getSubCalls;
        assert(manager.FindActiveTaskByType(51) == AsTask(top));
        assert(top->getSubCalls == getSubBefore + 1);
        assert(manager.FindActiveTaskByType(50) == AsTask(leaf));
        assert(manager.FindActiveTaskByType(52) == AsTask(secondary));
        assert(manager.FindActiveTaskByType(99) == nullptr);
        assert(manager.FindTaskByType(3, 50) == AsTask(leaf));
        assert(manager.FindTaskByType(0, 50) == nullptr);
        assert(manager.GetTaskSecondary(0) == AsTask(secondary));
        assert(manager.HasTaskSecondary(AsTask(secondary)));
        assert(!manager.HasTaskSecondary(AsTask(top)));
    }

    // ClearTaskEventResponse clears only one slot per call,
    // TEMP before NONTEMP.
    {
        ResetGlobals();
        CTaskManager manager(Ped());
        manager.SetTask(AsTask(NewFake(10, 60, true)), 1, false);
        manager.SetTask(AsTask(NewFake(11, 61, true)), 2, false);
        manager.ClearTaskEventResponse();
        assert(WasDeleted(10) && !WasDeleted(11));
        assert(manager.m_tasks[1] == nullptr);
        assert(manager.m_tasks[2] != nullptr);
        manager.ClearTaskEventResponse();
        assert(WasDeleted(11));
        assert(manager.m_tasks[2] == nullptr);
        manager.ClearTaskEventResponse(); // no-op, no crash
    }

    // ManageTasks: primary simple task processes, finishes
    // (no parent for a next subtask), slot deleted; the
    // secondary task is processed and deleted the same way.
    {
        ResetGlobals();
        CTaskManager manager(Ped());
        Fake* primary = NewFake(12, 70, true);
        manager.SetTask(AsTask(primary), 3, false);
        Fake* secondary = NewFake(13, 71, true);
        manager.SetTaskSecondary(AsTask(secondary), 2);
        manager.ManageTasks();
        assert(g_processCalls == 2);
        assert(WasDeleted(12) && WasDeleted(13));
        assert(manager.m_tasks[3] == nullptr);
        assert(manager.m_tasksSecondary[2] == nullptr);
    }

    // ManageTasks: ProcessPed false keeps both tasks.
    {
        ResetGlobals();
        CTaskManager manager(Ped());
        Fake* primary = NewFake(14, 72, true);
        primary->processResult = false;
        manager.SetTask(AsTask(primary), 3, false);
        Fake* secondary = NewFake(15, 73, true);
        secondary->processResult = false;
        manager.SetTaskSecondary(AsTask(secondary), 0);
        manager.ManageTasks();
        assert(g_processCalls == 2);
        assert(manager.m_tasks[3] == AsTask(primary));
        assert(manager.m_tasksSecondary[0] == AsTask(secondary));
    }

    // ManageTasks quirk: a non-simple primary leaf deletes the
    // primary slot and skips secondary processing entirely.
    {
        ResetGlobals();
        CTaskManager manager(Ped());
        Fake* top = NewFake(16, 80, false);
        Fake* leaf = NewFake(17, 81, true);
        top->first = AsTask(leaf);
        manager.SetTask(AsTask(top), 3, false);
        // Break the chain by hand so the leaf is complex.
        Fake* complexLeaf = NewFake(18, 82, false);
        DeleteTask(top->sub);
        top->sub = AsTask(complexLeaf);
        complexLeaf->parent = AsTask(top);
        Fake* secondary = NewFake(19, 83, true);
        manager.SetTaskSecondary(AsTask(secondary), 0);
        manager.ManageTasks();
        assert(WasDeleted(16) && WasDeleted(18));
        assert(manager.m_tasks[3] == nullptr);
        assert(g_processCalls == 0);
        assert(manager.m_tasksSecondary[0] == AsTask(secondary));
        assert(!WasDeleted(19));
    }

    // ManageTasks primary cap: 11 ProcessPed cycles, then it
    // gives up with the slot still occupied.
    {
        ResetGlobals();
        CTaskManager manager(Ped());
        Fake* top = NewFake(20, 90, false);
        top->first = AsTask(NewFake(21, 91, true));
        top->nextFactory = true; // always a fresh simple subtask
        manager.SetTask(AsTask(top), 3, false);
        manager.ManageTasks();
        assert(g_processCalls == 11);
        assert(manager.m_tasks[3] == AsTask(top));
        assert(!WasDeleted(20));
    }

    // ManageTasks: SetNextSubTask climbs from a finished
    // subtask to the grandparent's next subtask.
    {
        ResetGlobals();
        CTaskManager manager(Ped());
        Fake* leaf = NewFake(22, 100, true);
        Fake* mid = NewFake(23, 101, false);
        mid->first = AsTask(leaf); // next == nullptr
        Fake* top = NewFake(24, 102, false);
        top->first = AsTask(mid);
        Fake* nextLeaf = NewFake(25, 103, true);
        nextLeaf->processResult = false; // stop on second cycle
        top->next = AsTask(nextLeaf);
        manager.SetTask(AsTask(top), 3, false);
        manager.ManageTasks();
        assert(WasDeleted(22) && WasDeleted(23));
        assert(top->sub == AsTask(nextLeaf));
        assert(nextLeaf->parent == AsTask(top));
        assert(g_processCalls == 2);
        assert(manager.m_tasks[3] == AsTask(top));
    }

    // ParentsControlChildren (via ManageTasks): a changed
    // controlled subtask aborts the old one with priority 1
    // and replaces it.
    {
        ResetGlobals();
        CTaskManager manager(Ped());
        Fake* oldLeaf = NewFake(26, 110, true);
        Fake* top = NewFake(27, 111, false);
        top->first = AsTask(oldLeaf);
        manager.SetTask(AsTask(top), 3, false);
        Fake* newLeaf = NewFake(28, 112, true);
        newLeaf->processResult = false;
        top->useControlled = true;
        top->controlled = AsTask(newLeaf);
        manager.ManageTasks();
        assert(g_abortPriorities.size() == 1);
        assert(g_abortPriorities[0] == 1);
        assert(WasDeleted(26));
        assert(top->sub == AsTask(newLeaf));
        assert(g_processCalls == 1); // only the new leaf
    }

    // ManageTasks secondary: non-simple leaf deletes the
    // secondary task without processing it.
    {
        ResetGlobals();
        CTaskManager manager(Ped());
        Fake* top = NewFake(29, 120, false);
        top->first = AsTask(NewFake(30, 121, true));
        manager.SetTaskSecondary(AsTask(top), 1);
        Fake* complexLeaf = NewFake(31, 122, false);
        DeleteTask(top->sub);
        top->sub = AsTask(complexLeaf);
        complexLeaf->parent = AsTask(top);
        manager.ManageTasks();
        assert(WasDeleted(29) && WasDeleted(31));
        assert(manager.m_tasksSecondary[1] == nullptr);
        assert(g_processCalls == 0);
    }

    // FlushImmediately: priority 2; false keeps, true deletes.
    {
        ResetGlobals();
        CTaskManager manager(Ped());
        Fake* keep = NewFake(32, 130, true);
        keep->abortResult = false;
        manager.SetTask(AsTask(keep), 3, false);
        Fake* drop = NewFake(33, 131, true);
        manager.SetTaskSecondary(AsTask(drop), 0);
        manager.FlushImmediately();
        assert(g_abortPriorities.size() == 2);
        assert(g_abortPriorities[0] == 2 && g_abortPriorities[1] == 2);
        assert(manager.m_tasks[3] == AsTask(keep));
        assert(WasDeleted(33));
        assert(manager.m_tasksSecondary[0] == nullptr);
    }

    // StopTimers touches primary slots only.
    {
        ResetGlobals();
        CTaskManager manager(Ped());
        manager.SetTask(AsTask(NewFake(34, 140, true)), 0, false);
        manager.SetTask(AsTask(NewFake(35, 141, true)), 4, false);
        manager.SetTaskSecondary(AsTask(NewFake(36, 142, true)), 0);
        manager.StopTimers(nullptr);
        assert(g_stopTimerIds.size() == 2);
        assert(g_stopTimerIds[0] == 34 && g_stopTimerIds[1] == 35);
    }

    // Flush and the destructor delete every slot task.
    {
        ResetGlobals();
        CTaskManager manager(Ped());
        manager.SetTask(AsTask(NewFake(37, 150, true)), 3, false);
        manager.SetTaskSecondary(AsTask(NewFake(38, 151, true)), 5);
        manager.Flush();
        assert(WasDeleted(37) && WasDeleted(38));
        assert(manager.GetActiveTask() == nullptr);
        manager.SetTask(AsTask(NewFake(39, 152, true)), 4, false);
    } // ~CTaskManager deletes 39
    assert(WasDeleted(39));

    std::printf("test_task_manager: all tests passed\n");
    return 0;
}
