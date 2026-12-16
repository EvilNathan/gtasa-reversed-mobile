// CTaskSimpleAffectSecondaryBehaviour — see
// TaskSimpleAffectSecondaryBehaviour.h. Bodies reimplemented
// from the arm64 disassembly at 0x65E59C..0x65E724
// (ctor/dtor/ProcessPed) and 0x661B84..0x661C10
// (Clone/GetTaskType/MakeAbortable) of the locked target
// build. Reversed, NOT verified on device.

#include "TaskSimpleAffectSecondaryBehaviour.h"

#include <cstdint>

namespace {

// --- externals (asm labels, original mangled names) ------------
// CTaskManager lives at pedIntelligence + 8 (TERAMATI; ped
// intelligence pointer at CPed + 0x538, TERAMATI).
extern "C" {
// CTask* CTaskManager::GetTaskSecondary(int) const — 0x64E6D4
void* ExtGetTaskSecondary(const void* manager, int32 slot)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
// void CTaskManager::SetTaskSecondary(CTask*, int) — 0x64E5C8
void ExtSetTaskSecondary(void* manager, void* task, int32 slot)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
} // extern "C"

void* TaskManagerOf(CPed* ped) {
    void* intelligence = *reinterpret_cast<void**>(
        reinterpret_cast<char*>(ped) + 0x538);
    return static_cast<char*>(intelligence) + 8;
}

} // namespace

CTaskSimpleAffectSecondaryBehaviour::
    CTaskSimpleAffectSecondaryBehaviour(bool addTask, int32 slot,
                                       CTask* task)
    : m_bAddTask(addTask), m_nSecondarySlot(slot), m_pTask(task) {}

CTaskSimpleAffectSecondaryBehaviour::
    ~CTaskSimpleAffectSecondaryBehaviour() {
    // Original: if (m_pTask) m_pTask->~CTask() via vtable
    // slot 1 (deleting destructor), i.e. `delete m_pTask`
    // (TERAMATI).
    delete m_pTask;
}

CTask* CTaskSimpleAffectSecondaryBehaviour::Clone() const {
    // m_pTask is cloned first (nullptr stays nullptr, TERAMATI),
    // then the copy is allocated via CTask::operator new(0x20)
    // and constructed with the same flag/slot (TERAMATI).
    CTask* taskClone = m_pTask ? m_pTask->Clone() : nullptr;
    return new CTaskSimpleAffectSecondaryBehaviour(
        m_bAddTask, m_nSecondarySlot, taskClone);
}

int32 CTaskSimpleAffectSecondaryBehaviour::GetTaskType() const {
    return 306;
}

bool CTaskSimpleAffectSecondaryBehaviour::MakeAbortable(
    CPed*, int32, const CEvent*) {
    return false;
}

bool CTaskSimpleAffectSecondaryBehaviour::ProcessPed(CPed* ped) {
    void* manager = TaskManagerOf(ped);
    CTask* existing = static_cast<CTask*>(
        ExtGetTaskSecondary(manager, m_nSecondarySlot));
    if (m_bAddTask) {
        if (existing &&
            !existing->MakeAbortable(ped, 1, nullptr))
            return false;
        // Quirk TERAMATI: no null check on m_pTask here
        // (unlike Clone()); a null m_pTask dereferences null.
        // The task manager pointer is re-read from the ped
        // after the abort call (TERAMATI).
        CTask* taskClone = m_pTask->Clone();
        ExtSetTaskSecondary(TaskManagerOf(ped), taskClone,
                            m_nSecondarySlot);
        return true;
    }
    if (!existing)
        return true;
    existing->MakeAbortable(ped, 0, nullptr);
    return false;
}
