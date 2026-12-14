// Host tests for CTaskComplexBeInGroup
// (source/game/Task/TaskComplexBeInGroup.cpp). Recording fakes
// for every external; stubs for already-reversed symbols are
// weak (attribute in front), the rest are strong and live only
// here. No libc/libm/std:: stubs (malloc/free are the real
// ones). The base-class typeinfo is provided like the other
// task tests. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "game/Task/TaskComplexBeInGroup.h"

extern "C" char pedGroupsData[4 * 0x4A0]
    asm("_ZN10CPedGroups9ms_groupsE");

namespace {
struct Raw {
    alignas(8) char b[0x1000];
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

// Fake CTask: vtable first, then recording state.
struct FakeTask {
    void** vt;
    int32 type = 0;
    int typeCalls = 0;
    bool abortResult = true;
    int abortCalls = 0;
    int32 lastPriority = -99;
    void* lastPed = nullptr;
    const void* lastEvent = nullptr;
    void* cloneResult = nullptr;
    int cloneCalls = 0;
};
void* g_vtables[8][16];
FakeTask g_tasks[8];
int g_taskCount = 0;

int32 FakeType(const void* self) {
    auto* t = const_cast<FakeTask*>(
        static_cast<const FakeTask*>(self));
    ++t->typeCalls;
    return t->type;
}
bool FakeAbort(void* self, void* ped, int32 priority,
               const void* event) {
    auto* t = static_cast<FakeTask*>(self);
    ++t->abortCalls;
    t->lastPriority = priority;
    t->lastPed = ped;
    t->lastEvent = event;
    return t->abortResult;
}
void* FakeClone(const void* self) {
    auto* t = const_cast<FakeTask*>(
        static_cast<const FakeTask*>(self));
    ++t->cloneCalls;
    return t->cloneResult;
}
FakeTask* MakeFake(int32 type) {
    assert(g_taskCount < 8);
    FakeTask* t = &g_tasks[g_taskCount];
    void** vt = g_vtables[g_taskCount];
    ++g_taskCount;
    *t = FakeTask{};
    t->type = type;
    for (int i = 0; i < 16; ++i)
        vt[i] = nullptr;
    vt[2] = reinterpret_cast<void*>(&FakeClone);
    vt[5] = reinterpret_cast<void*>(&FakeType);
    vt[7] = reinterpret_cast<void*>(&FakeAbort);
    t->vt = vt;
    return t;
}
CTask* AsTask(FakeTask* t) {
    return reinterpret_cast<CTask*>(t);
}

Raw g_ped, g_pedIntel;
std::vector<std::size_t> g_allocSizes;
std::vector<std::string> g_log;
void* g_groupMain = nullptr;
void* g_groupSecondary = nullptr;
int32 g_groupSlot = -1;
void* g_lastIntel = nullptr;
struct Report {
    void* intel;
    const void* ped;
    const void* task;
};
std::vector<Report> g_reports;
void* g_invalidTaskPtr = nullptr;
int g_isTaskPtrCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
void* g_mgrBySlot[8] = {}; // index slot + 2
std::vector<int32> g_mgrGetSlots;
void* g_lastMgr = nullptr;
void* g_setTask = nullptr;
int32 g_setSlot = -99;
int g_setCalls = 0;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_serializeErrorArgs[2] = {};
int32 g_pedRef = 777;
void* g_pedRefArg = nullptr;
std::vector<char> g_save, g_load;
std::size_t g_loadPos = 0;
const void* g_lastSavePtr = nullptr;

void* ExpectedIntel(int32 groupID) {
    return pedGroupsData + groupID * 0x4A0 + 0x60;
}

void ResetFakes() {
    g_taskCount = 0;
    g_allocSizes.clear();
    g_log.clear();
    g_groupMain = g_groupSecondary = nullptr;
    g_groupSlot = -1;
    g_lastIntel = nullptr;
    g_reports.clear();
    g_invalidTaskPtr = nullptr;
    g_isTaskPtrCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    for (void*& p : g_mgrBySlot)
        p = nullptr;
    g_mgrGetSlots.clear();
    g_lastMgr = nullptr;
    g_setTask = nullptr;
    g_setSlot = -99;
    g_setCalls = 0;
    g_fenceCalls = g_serializeErrors = 0;
    g_pedRef = 777;
    g_pedRefArg = nullptr;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    g_lastSavePtr = nullptr;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_pedIntel.b, 0, sizeof(g_pedIntel.b));
    Put<void*>(g_ped.b, 0x538, g_pedIntel.b);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
using Task = CTaskComplexBeInGroup;
template <typename T>
void PushLoad(T value) {
    const char* p = reinterpret_cast<const char*>(&value);
    g_load.insert(g_load.end(), p, p + sizeof(T));
}
template <typename T>
T ReadSave(std::size_t pos) {
    T value;
    std::memcpy(&value, g_save.data() + pos, sizeof(T));
    return value;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
char pedGroupsData[4 * 0x4A0] asm("_ZN10CPedGroups9ms_groupsE");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) const void* StubGetTaskMain(
    const void* intel, void* ped)
    asm("_ZNK21CPedGroupIntelligence11GetTaskMainEP4CPed");
__attribute__((weak)) const void* StubGetTaskMain(
    const void* intel, void* ped) {
    g_lastIntel = const_cast<void*>(intel);
    assert(ped == Ped());
    g_log.push_back("main");
    return g_groupMain;
}
__attribute__((weak)) const void* StubGetTaskSecondary(
    const void* intel, void* ped)
    asm("_ZNK21CPedGroupIntelligence16GetTaskSecondaryEP4CPed");
__attribute__((weak)) const void* StubGetTaskSecondary(
    const void* intel, void* ped) {
    g_lastIntel = const_cast<void*>(intel);
    assert(ped == Ped());
    g_log.push_back("secondary");
    return g_groupSecondary;
}
__attribute__((weak)) int32 StubGetTaskSecondarySlot(
    const void* intel, void* ped)
    asm("_ZNK21CPedGroupIntelligence20GetTaskSecondarySlotEP4CPed");
__attribute__((weak)) int32 StubGetTaskSecondarySlot(
    const void* intel, void* ped) {
    assert(intel == g_lastIntel && ped == Ped());
    return g_groupSlot;
}
__attribute__((weak)) void StubReportFinishedTask(
    void* intel, const void* ped, const void* task)
    asm("_ZN21CPedGroupIntelligence18ReportFinishedTaskEPK4CPedRK5CTask");
__attribute__((weak)) void StubReportFinishedTask(
    void* intel, const void* ped, const void* task) {
    g_reports.push_back({intel, ped, task});
}
__attribute__((weak)) void StubRegisterReference(void* entity,
                                                 void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegisterReference(void* entity,
                                                 void** ref) {
    g_registerEntity = entity;
    g_registerRef = ref;
}
__attribute__((weak)) void* StubGetTaskSecondaryMgr(
    const void* mgr, int32 slot)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
__attribute__((weak)) void* StubGetTaskSecondaryMgr(
    const void* mgr, int32 slot) {
    g_lastMgr = const_cast<void*>(mgr);
    g_mgrGetSlots.push_back(slot);
    assert(slot >= -2 && slot < 6);
    return g_mgrBySlot[slot + 2];
}
__attribute__((weak)) void StubSetTaskSecondaryMgr(void* mgr,
                                                   void* task,
                                                   int32 slot)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
__attribute__((weak)) void StubSetTaskSecondaryMgr(void* mgr,
                                                   void* task,
                                                   int32 slot) {
    g_lastMgr = mgr;
    g_setTask = task;
    g_setSlot = slot;
    ++g_setCalls;
}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    g_lastSavePtr = data;
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
__attribute__((weak)) void StubLoad(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoad(void* data, int32 size) {
    assert(g_loadPos + static_cast<std::size_t>(size) <=
           g_load.size());
    std::memcpy(data, g_load.data() + g_loadPos, size);
    g_loadPos += size;
}
} // extern "C"

// --- strong stubs (not yet reversed) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes visible
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubTaskComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubTaskComplexDtor(void*) {}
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
bool StubIsTaskPtr(void* ptr) asm("_ZN5CTask9IsTaskPtrEPv");
bool StubIsTaskPtr(void* ptr) {
    ++g_isTaskPtrCalls;
    return ptr != g_invalidTaskPtr;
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
int32 StubGettPoolPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
int32 StubGettPoolPedRef(void* ped) {
    g_pedRefArg = ped;
    return g_pedRef;
}
} // extern "C"

namespace {
// GetTaskType override to reach the Serialize error path.
struct BadTask : Task {
    using Task::Task;
    mutable int typeCalls = 0;
    int32 GetTaskType() const override {
        ++typeCalls;
        return 999;
    }
};
} // namespace

int main() {
    // Ctor / Clone / GetTaskType / inline getters / padding.
    ResetFakes();
    {
        Task* task = new Task(2, true);
        assert(task->GetTaskType() == 243);
        assert(task->GetGroupID() == 2 && task->IsLeader());
        assert(task->m_pPed == nullptr);
        assert(task->m_pTaskMainGroup == nullptr);
        assert(task->m_iTaskMainGroupType == 200);
        assert(task->m_pTaskSecondaryGroup == nullptr);
        assert(task->m_iTaskSecondaryGroupSlot == -1);
        assert(task->m_pSubTask == nullptr &&
               task->m_pParent == nullptr);
        // Padding untouched by the ctor (quirk).
        assert(Get<uint8>(task, 0x1D) == 0xAB);
        assert(Get<uint8>(task, 0x34) == 0xAB);
        assert(Get<uint8>(task, 0x44) == 0xAB);
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_iGroupID == 2 && clone->m_bIsLeader);
        assert(clone->m_pPed == nullptr &&
               clone->m_iTaskMainGroupType == 200 &&
               clone->m_iTaskSecondaryGroupSlot == -1);
        delete clone;
        delete task;
        assert(g_allocSizes.size() == 2 &&
               g_allocSizes[0] == 0x48 && g_allocSizes[1] == 0x48);
    }

    // MakeAbortable: priority != 2 forwards only.
    ResetFakes();
    {
        FakeTask* sub = MakeFake(203);
        FakeTask* mainTask = MakeFake(300);
        Task* task = new Task(1, false);
        task->m_pSubTask = AsTask(sub);
        task->m_pTaskMainGroup = AsTask(mainTask);
        task->m_pTaskSecondaryGroup = AsTask(mainTask);
        const CEvent* event =
            reinterpret_cast<const CEvent*>(std::size_t(0x1234));
        sub->abortResult = false;
        assert(!task->MakeAbortable(Ped(), 1, event));
        assert(sub->abortCalls == 1 && sub->lastPriority == 1 &&
               sub->lastPed == Ped() && sub->lastEvent == event);
        assert(g_reports.empty() && g_isTaskPtrCalls == 0);
        assert(task->m_pTaskMainGroup == AsTask(mainTask));
        delete task;
    }
    // MakeAbortable priority 2: report valid, clear both.
    ResetFakes();
    {
        FakeTask* sub = MakeFake(203);
        FakeTask* mainTask = MakeFake(300);
        FakeTask* secTask = MakeFake(301);
        Task* task = new Task(1, false);
        task->m_pSubTask = AsTask(sub);
        task->m_pTaskMainGroup = AsTask(mainTask);
        task->m_pTaskSecondaryGroup = AsTask(secTask);
        g_invalidTaskPtr = secTask; // secondary not a task ptr
        assert(task->MakeAbortable(Ped(), 2, nullptr));
        assert(g_isTaskPtrCalls == 2);
        assert(g_reports.size() == 1);
        assert(g_reports[0].intel == ExpectedIntel(1));
        assert(g_reports[0].ped == Ped());
        assert(g_reports[0].task == mainTask);
        assert(task->m_pTaskMainGroup == nullptr);
        assert(task->m_pTaskSecondaryGroup == nullptr);
        assert(sub->abortCalls == 1 && sub->lastPriority == 2);
        // Again with both null: no IsTaskPtr, still forwards.
        assert(task->MakeAbortable(Ped(), 2, nullptr));
        assert(g_isTaskPtrCalls == 2 && g_reports.size() == 1);
        assert(sub->abortCalls == 2);
        delete task;
    }

    // CreateFirstSubTask / CreateNextSubTask.
    ResetFakes();
    {
        FakeTask* mainTask = MakeFake(300);
        FakeTask* clone = MakeFake(300);
        mainTask->cloneResult = clone;
        g_groupMain = mainTask;
        Task* task = new Task(3, true);
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(sub == AsTask(clone));
        assert(task->m_pPed == Ped());
        assert(g_registerEntity == Ped());
        assert(g_registerRef ==
               reinterpret_cast<void**>(&task->m_pPed));
        assert(g_lastIntel == ExpectedIntel(3));
        assert(task->m_pTaskMainGroup == AsTask(mainTask));
        assert(task->m_iTaskMainGroupType == 300);
        assert(mainTask->typeCalls == 1 &&
               mainTask->cloneCalls == 1);
        assert(g_reports.empty());
        // CreateNext reports the current subtask finished.
        FakeTask* cur = MakeFake(203);
        task->m_pSubTask = AsTask(cur);
        assert(task->CreateNextSubTask(Ped()) == AsTask(clone));
        assert(g_reports.size() == 1 &&
               g_reports[0].task == cur &&
               g_reports[0].intel == ExpectedIntel(3));
        // No group main task: cleared to 200, nullptr returned,
        // subtask still reported (even nullptr, quirk).
        g_groupMain = nullptr;
        task->m_pSubTask = nullptr;
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        assert(task->m_pTaskMainGroup == nullptr);
        assert(task->m_iTaskMainGroupType == 200);
        assert(g_reports.size() == 2 &&
               g_reports[1].task == nullptr);
        assert(task->CreateFirstSubTask(Ped()) == nullptr);
        delete task;
    }

    // MonitorMainGroupTask.
    ResetFakes();
    {
        FakeTask* sub = MakeFake(203);
        FakeTask* mainTask = MakeFake(300);
        FakeTask* clone = MakeFake(300);
        mainTask->cloneResult = clone;
        Task* task = new Task(0, false);
        task->m_pSubTask = AsTask(sub);
        task->m_pTaskMainGroup = AsTask(mainTask);
        task->m_iTaskMainGroupType = 300;
        g_groupMain = mainTask;
        // Same task, same type: keep subtask, no abort.
        assert(task->MonitorMainGroupTask(Ped()) == AsTask(sub));
        assert(sub->abortCalls == 0);
        // Same task, type changed, abort refused: keep all.
        mainTask->type = 301;
        sub->abortResult = false;
        assert(task->MonitorMainGroupTask(Ped()) == AsTask(sub));
        assert(sub->abortCalls == 1 && sub->lastPriority == 1 &&
               sub->lastEvent == nullptr);
        assert(task->m_iTaskMainGroupType == 300);
        // Abort accepted: adopt + clone.
        sub->abortResult = true;
        assert(task->MonitorMainGroupTask(Ped()) == AsTask(clone));
        assert(task->m_iTaskMainGroupType == 301);
        // Group task gone, abort refused: keep subtask + stored.
        g_groupMain = nullptr;
        sub->abortResult = false;
        assert(task->MonitorMainGroupTask(Ped()) == AsTask(sub));
        assert(task->m_pTaskMainGroup == AsTask(mainTask));
        // Abort accepted: cleared to 200, nullptr.
        sub->abortResult = true;
        assert(task->MonitorMainGroupTask(Ped()) == nullptr);
        assert(task->m_pTaskMainGroup == nullptr);
        assert(task->m_iTaskMainGroupType == 200);
        delete task;
    }

    // MonitorSecondaryGroupTask: finished secondary reported.
    ResetFakes();
    {
        FakeTask* secTask = MakeFake(301);
        Task* task = new Task(0, false);
        task->m_pTaskSecondaryGroup = AsTask(secTask);
        task->m_iTaskSecondaryGroupSlot = 4;
        g_groupSecondary = secTask;
        g_groupSlot = 4;
        // Slot occupied by something: not finished, no-op.
        FakeTask* occupant = MakeFake(302);
        g_mgrBySlot[4 + 2] = occupant;
        task->MonitorSecondaryGroupTask(Ped());
        assert(g_reports.empty());
        assert(task->m_pTaskSecondaryGroup == AsTask(secTask));
        assert(g_mgrGetSlots == std::vector<int32>{4});
        // Slot empty: reported finished and cleared.
        g_mgrBySlot[4 + 2] = nullptr;
        task->MonitorSecondaryGroupTask(Ped());
        assert(g_reports.size() == 1 &&
               g_reports[0].task == secTask &&
               g_reports[0].intel == ExpectedIntel(0));
        assert(task->m_pTaskSecondaryGroup == nullptr);
        assert(task->m_iTaskSecondaryGroupSlot == -1);
        // Negative slot, stored == group secondary: same path.
        task->m_pTaskSecondaryGroup = AsTask(secTask);
        task->m_iTaskSecondaryGroupSlot = 4;
        g_groupSlot = -1;
        g_mgrGetSlots.clear();
        task->MonitorSecondaryGroupTask(Ped());
        assert(g_reports.size() == 2);
        assert(task->m_pTaskSecondaryGroup == nullptr);
        assert(g_mgrGetSlots.empty()); // no slot query
        // Negative slot, nothing stored, nothing offered: no-op.
        g_groupSecondary = nullptr;
        task->MonitorSecondaryGroupTask(Ped());
        assert(g_reports.size() == 2 && g_setCalls == 0);
        delete task;
    }
    // MonitorSecondaryGroupTask: adopt a new secondary task.
    ResetFakes();
    {
        FakeTask* oldSlotTask = MakeFake(302);
        FakeTask* current = MakeFake(303);
        FakeTask* secTask = MakeFake(301);
        FakeTask* clone = MakeFake(301);
        secTask->cloneResult = clone;
        Task* task = new Task(0, false);
        task->m_pTaskSecondaryGroup = AsTask(oldSlotTask);
        task->m_iTaskSecondaryGroupSlot = 2;
        g_groupSecondary = secTask;
        g_groupSlot = 5;
        g_mgrBySlot[2 + 2] = oldSlotTask;
        g_mgrBySlot[5 + 2] = current;
        // Current slot task refuses abort: old slot aborted
        // (queried twice, quirk), nothing else changes.
        current->abortResult = false;
        task->MonitorSecondaryGroupTask(Ped());
        assert(g_mgrGetSlots ==
               (std::vector<int32>{5, 2, 2}));
        assert(g_lastMgr ==
               static_cast<void*>(g_pedIntel.b + 8));
        assert(oldSlotTask->abortCalls == 1 &&
               oldSlotTask->lastPriority == 0);
        assert(current->abortCalls == 1 &&
               current->lastPriority == 1);
        assert(task->m_pTaskSecondaryGroup ==
               AsTask(oldSlotTask));
        assert(task->m_iTaskSecondaryGroupSlot == 2);
        assert(g_setCalls == 0 && secTask->cloneCalls == 0);
        // Abort accepted: stored/slot updated, clone installed.
        current->abortResult = true;
        g_mgrGetSlots.clear();
        task->MonitorSecondaryGroupTask(Ped());
        assert(task->m_pTaskSecondaryGroup == AsTask(secTask));
        assert(task->m_iTaskSecondaryGroupSlot == 5);
        assert(secTask->cloneCalls == 1);
        assert(g_setCalls == 1 && g_setTask == clone &&
               g_setSlot == 5);
        // Secondary withdrawn: stored cleared to the new slot,
        // no clone installed. Old slot now empty: queried once.
        g_groupSecondary = nullptr;
        g_groupSlot = 3;
        g_mgrBySlot[5 + 2] = nullptr;
        g_mgrGetSlots.clear();
        task->MonitorSecondaryGroupTask(Ped());
        assert(g_mgrGetSlots == (std::vector<int32>{3, 5}));
        assert(task->m_pTaskSecondaryGroup == nullptr);
        assert(task->m_iTaskSecondaryGroupSlot == 3);
        assert(g_setCalls == 1);
        delete task;
    }

    // ControlSubTask: secondary monitored before main.
    ResetFakes();
    {
        FakeTask* sub = MakeFake(203);
        Task* task = new Task(0, false);
        task->m_pSubTask = AsTask(sub);
        assert(task->ControlSubTask(Ped()) == nullptr);
        assert(g_log ==
               (std::vector<std::string>{"secondary", "main"}));
        delete task;
    }

    // Serialize: type, ped ref, group id, leader byte in place.
    ResetFakes();
    {
        Task* task = new Task(7, true);
        task->m_pPed = Ped();
        useDataFence = 1;
        task->Serialize();
        useDataFence = 0;
        assert(g_save.size() == 13);
        assert(ReadSave<int32>(0) == 243);
        assert(ReadSave<int32>(4) == 777);
        assert(g_pedRefArg == Ped());
        assert(ReadSave<int32>(8) == 7);
        assert(ReadSave<uint8>(12) == 1);
        assert(g_fenceCalls == 4);
        // Leader byte saved from the member itself (TERAMATI).
        assert(g_lastSavePtr == &task->m_bIsLeader);
        assert(g_serializeErrors == 0);
        delete task;
    }
    // Serialize error path: type saved, error, nothing else.
    ResetFakes();
    {
        BadTask* task = new BadTask(7, false);
        task->Serialize();
        assert(g_save.size() == 4 && ReadSave<int32>(0) == 999);
        assert(g_serializeErrors == 1);
        assert(g_serializeErrorArgs[0] == 243 &&
               g_serializeErrorArgs[1] == 999);
        assert(task->typeCalls == 3);
        delete task;
    }

    // CreateTask: ped ref loaded and discarded (quirk).
    ResetFakes();
    {
        useDataFence = 1;
        PushLoad<uint16>(0xBEEF);
        PushLoad<int32>(555); // ped ref
        PushLoad<uint16>(0xBEEF);
        PushLoad<int32>(2); // group id
        PushLoad<uint16>(0xBEEF);
        PushLoad<uint8>(1); // leader
        Task* task = static_cast<Task*>(Task::CreateTask());
        assert(useDataFence == 1); // restored after each load
        useDataFence = 0;
        assert(g_loadPos == g_load.size());
        assert(task->m_iGroupID == 2 && task->m_bIsLeader);
        assert(task->m_pPed == nullptr);
        assert(task->m_iTaskMainGroupType == 200);
        assert(task->m_iTaskSecondaryGroupSlot == -1);
        delete task;
        // Without fence: plain values.
        ResetFakes();
        PushLoad<int32>(-1);
        PushLoad<int32>(9);
        PushLoad<uint8>(0);
        task = static_cast<Task*>(Task::CreateTask());
        assert(task->m_iGroupID == 9 && !task->m_bIsLeader);
        delete task;
    }

    std::printf("test_task_complex_be_in_group: OK\n");
    return 0;
}
