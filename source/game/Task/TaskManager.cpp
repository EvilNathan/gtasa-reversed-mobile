// CTaskManager — see TaskManager.h. Bodies reimplemented from
// the arm64 disassembly of the locked target build
// (0x64DF40..0x64F09C). No external symbols beyond the CTask
// vtable calls: every call goes through the task's vtable
// (delete = slot 1, GetSubTask 3, IsSimpleTask 4,
// GetTaskType 5, StopTimer 6, MakeAbortable 7; slot 9 is
// ProcessPed on simple tasks and SetSubTask on complex ones,
// CreateNextSubTask 10, CreateFirstSubTask 11,
// ControlSubTask 12 — TERAMATI).

#include "TaskManager.h"

namespace {

// Chain walk shared by FindActiveTaskByType/FindTaskByType:
// GetSubTask is called even when the type already matches
// (TERAMATI at 0x64E388 and each unrolled copy).
CTask* FindInChain(CTask* task, int32 type) {
    while (task) {
        CTask* found = task->GetTaskType() == type ? task : nullptr;
        task = task->GetSubTask();
        if (found)
            return found;
    }
    return nullptr;
}

// After SetTask/SetTaskSecondary built the chain: if the leaf
// is not a simple task, delete the whole slot task and null
// the slot (TERAMATI at 0x64E14C / 0x64E664).
void DropSlotIfLeafNotSimple(CTask*& slot) {
    if (!slot)
        return;
    if (!CTaskManager::GetSimplestTask(slot)->IsSimpleTask()) {
        delete slot;
        slot = nullptr;
    }
}

} // namespace

CTaskManager::CTaskManager(CPed* ped) : m_pPed(ped) {
    for (CTask*& task : m_tasks)
        task = nullptr;
    for (CTask*& task : m_tasksSecondary)
        task = nullptr;
}

CTaskManager::~CTaskManager() { Flush(); }

void CTaskManager::SetTask(CTask* task, int32 slot, bool /*keep*/) {
    if (m_tasks[slot] == task)
        return;
    delete m_tasks[slot];
    m_tasks[slot] = task;
    if (!task)
        return;
    AddSubTasks(task);
    DropSlotIfLeafNotSimple(m_tasks[slot]);
}

void CTaskManager::AddSubTasks(CTask* task) {
    while (task && !task->IsSimpleTask()) {
        CTask* subTask =
            static_cast<CTaskComplex*>(task)->CreateFirstSubTask(m_pPed);
        if (!subTask) {
            SetNextSubTask(task->m_pParent);
            return;
        }
        static_cast<CTaskComplex*>(task)->SetSubTask(subTask);
        task = subTask;
    }
}

CTask* CTaskManager::GetSimplestTask(CTask* task) {
    if (!task)
        return nullptr;
    while (CTask* subTask = task->GetSubTask())
        task = subTask;
    return task;
}

CTask* CTaskManager::GetActiveTask() const {
    for (CTask* task : m_tasks) {
        if (task)
            return task;
    }
    return nullptr;
}

CTask* CTaskManager::GetSimplestActiveTask() const {
    return GetSimplestTask(GetActiveTask());
}

CTask* CTaskManager::GetSimplestTask(int32 slot) const {
    return GetSimplestTask(m_tasks[slot]);
}

CTask* CTaskManager::FindActiveTaskByType(int32 type) const {
    if (CTask* found = FindInChain(GetActiveTask(), type))
        return found;
    for (CTask* task : m_tasksSecondary) {
        if (CTask* found = FindInChain(task, type))
            return found;
    }
    return nullptr;
}

CTask* CTaskManager::FindTaskByType(int32 slot, int32 type) const {
    return FindInChain(m_tasks[slot], type);
}

void CTaskManager::SetTaskSecondary(CTask* task, int32 slot) {
    if (m_tasksSecondary[slot] == task)
        return;
    delete m_tasksSecondary[slot];
    m_tasksSecondary[slot] = task;
    if (!task)
        return;
    AddSubTasks(task);
    DropSlotIfLeafNotSimple(m_tasksSecondary[slot]);
}

CTask* CTaskManager::GetTaskSecondary(int32 slot) const {
    return m_tasksSecondary[slot];
}

bool CTaskManager::HasTaskSecondary(const CTask* task) const {
    for (const CTask* secondary : m_tasksSecondary) {
        if (secondary == task)
            return true;
    }
    return false;
}

void CTaskManager::ClearTaskEventResponse() {
    // Only one of the two slots is cleared per call: TEMP
    // wins over NONTEMP (TERAMATI at 0x64E734).
    if (m_tasks[TASK_PRIORITY_EVENT_RESPONSE_TEMP]) {
        delete m_tasks[TASK_PRIORITY_EVENT_RESPONSE_TEMP];
        m_tasks[TASK_PRIORITY_EVENT_RESPONSE_TEMP] = nullptr;
    } else if (m_tasks[TASK_PRIORITY_EVENT_RESPONSE_NONTEMP]) {
        delete m_tasks[TASK_PRIORITY_EVENT_RESPONSE_NONTEMP];
        m_tasks[TASK_PRIORITY_EVENT_RESPONSE_NONTEMP] = nullptr;
    }
}

void CTaskManager::SetNextSubTask(CTask* task) {
    while (task) {
        CTask* nextTask =
            static_cast<CTaskComplex*>(task)->CreateNextSubTask(m_pPed);
        if (!nextTask) {
            static_cast<CTaskComplex*>(task)->SetSubTask(nullptr);
            task = task->m_pParent;
            continue;
        }
        static_cast<CTaskComplex*>(task)->SetSubTask(nextTask);
        AddSubTasks(nextTask);
        return;
    }
}

void CTaskManager::ManageTasks() {
    int32 slot = TASK_PRIORITY_MAX;
    for (int32 i = 0; i < TASK_PRIORITY_MAX; i++) {
        if (m_tasks[i]) {
            slot = i;
            break;
        }
    }
    if (slot != TASK_PRIORITY_MAX) {
        if (!GetSimplestTask(m_tasks[slot])->IsSimpleTask()) {
            // Non-simple leaf before the loop: delete the slot
            // and return without touching secondary tasks
            // (TERAMATI at 0x64E8F8 -> 0x64E9EC -> return).
            delete m_tasks[slot];
            m_tasks[slot] = nullptr;
            return;
        }
        // At most 11 cycles: the counter is compared against
        // 9 before incrementing (TERAMATI at 0x64E9DC).
        for (int32 count = 0;; count++) {
            ParentsControlChildren(m_tasks[slot]);
            CTask* simplest = GetSimplestTask(m_tasks[slot]);
            if (!simplest->IsSimpleTask()) {
                SetNextSubTask(simplest->m_pParent);
                if (!GetSimplestTask(m_tasks[slot])->IsSimpleTask()) {
                    delete m_tasks[slot];
                    m_tasks[slot] = nullptr;
                    break;
                }
            }
            simplest = GetSimplestTask(m_tasks[slot]);
            if (!static_cast<CTaskSimple*>(simplest)->ProcessPed(m_pPed))
                break;
            SetNextSubTask(simplest->m_pParent);
            if (!m_tasks[slot]->GetSubTask()) {
                delete m_tasks[slot];
                m_tasks[slot] = nullptr;
                break;
            }
            if (count > 9)
                break;
        }
    }
    for (int32 i = 0; i < TASK_SECONDARY_MAX; i++) {
        CTask* task = m_tasksSecondary[i];
        if (!task)
            continue;
        for (;;) {
            ParentsControlChildren(task);
            CTask* simplest = GetSimplestTask(task);
            if (!simplest->IsSimpleTask())
                break;
            simplest = GetSimplestTask(task);
            if (!static_cast<CTaskSimple*>(simplest)->ProcessPed(m_pPed))
                goto nextSecondary;
            SetNextSubTask(simplest->m_pParent);
            if (!task->GetSubTask())
                break;
        }
        delete task;
        m_tasksSecondary[i] = nullptr;
    nextSecondary:;
    }
}

void CTaskManager::ParentsControlChildren(CTask* task) {
    while (task && !task->IsSimpleTask()) {
        CTask* subTask = task->GetSubTask();
        CTask* controlled =
            static_cast<CTaskComplex*>(task)->ControlSubTask(m_pPed);
        if (controlled == subTask) {
            // GetSubTask is called a second time here
            // (TERAMATI at 0x64EB54).
            task = task->GetSubTask();
            continue;
        }
        // subTask is dereferenced unconditionally here; a null
        // subtask with a changed control crashes (TERAMATI).
        subTask->MakeAbortable(m_pPed, 1, nullptr);
        static_cast<CTaskComplex*>(task)->SetSubTask(controlled);
        if (controlled)
            AddSubTasks(controlled);
        return;
    }
}

void CTaskManager::Flush() {
    for (CTask*& task : m_tasks) {
        delete task;
        task = nullptr;
    }
    for (CTask*& task : m_tasksSecondary) {
        delete task;
        task = nullptr;
    }
}

void CTaskManager::FlushImmediately() {
    for (CTask*& task : m_tasks) {
        if (task && task->MakeAbortable(m_pPed, 2, nullptr)) {
            delete task;
            task = nullptr;
        }
    }
    for (CTask*& task : m_tasksSecondary) {
        if (task && task->MakeAbortable(m_pPed, 2, nullptr)) {
            delete task;
            task = nullptr;
        }
    }
}

void CTaskManager::StopTimers(const CEvent* event) {
    for (CTask* task : m_tasks) {
        if (task)
            task->StopTimer(event);
    }
}
