// CTaskSimpleIKManager — see TaskSimpleIKManager.h for layout,
// quirks and provenance. All bodies TERAMATI from the arm64
// disassembly of the locked build; slot loops were unrolled x4
// in the original and are written as loops here (same order,
// same reload-after-call behaviour where the original reloads).
#include "TaskSimpleIKManager.h"

// 0x5F6AC4: base ctor, zero the 4 slots, m_aborting = false.
CTaskSimpleIKManager::CTaskSimpleIKManager()
    : m_pIKChainTasks{nullptr, nullptr, nullptr, nullptr},
      m_aborting(0) {}

// 0x5F6B00 (D0 0x5F6B80 adds CTask::operator delete): deleting
// destructor per non-null slot (vtable+8), slots NOT nulled,
// then CTaskSimple::~CTaskSimple.
CTaskSimpleIKManager::~CTaskSimpleIKManager() {
    for (auto* task : m_pIKChainTasks)
        delete task;
}

// 0x5F6C08: fresh manager (m_aborting false, m_pParent from base
// ctor), each occupied slot replaced by its virtual Clone()
// (vtable+0x10). Empty slots stay empty.
CTask* CTaskSimpleIKManager::Clone() const {
    auto* clone = new CTaskSimpleIKManager();
    for (int32 i = 0; i < 4; ++i) {
        if (m_pIKChainTasks[i])
            clone->m_pIKChainTasks[i] = static_cast<CTaskSimpleIKChain*>(
                m_pIKChainTasks[i]->Clone());
    }
    return clone;
}

// 0x5FC9EC
int32 CTaskSimpleIKManager::GetTaskType() const {
    return 265;
}

// 0x5F6D34: priority == 2 deletes and nulls every slot and
// returns true; otherwise sets m_aborting and returns false.
// ped/event unused (TERAMATI).
bool CTaskSimpleIKManager::MakeAbortable(CPed*, int32 priority,
                                         const CEvent*) {
    if (priority == 2) {
        for (int32 i = 0; i < 4; ++i) {
            delete m_pIKChainTasks[i];
            m_pIKChainTasks[i] = nullptr;
        }
        return true;
    }
    m_aborting = 1;
    return false;
}

// 0x5F6DCC: while aborting, report finished at once and leave
// the slots alone. Otherwise run each slot's ProcessPed
// (vtable+0x48); a slot reporting finished is deleted (pointer
// reloaded from the array first, as in the original) and nulled.
// Returns true iff no slot is still running.
bool CTaskSimpleIKManager::ProcessPed(CPed* ped) {
    if (m_aborting)
        return true;
    bool finished = true;
    for (int32 i = 0; i < 4; ++i) {
        CTaskSimpleIKChain* task = m_pIKChainTasks[i];
        if (task && task->ProcessPed(ped)) {
            delete m_pIKChainTasks[i];
            m_pIKChainTasks[i] = nullptr;
        } else if (task) {
            finished = false;
        }
    }
    return finished;
}

// 0x5F6CB4: slot >= 0 stores unchecked (no bounds check, no
// delete of the previous occupant) and returns slot. slot < 0
// stores into the first empty slot and returns its index; if
// none is empty, returns 0 without storing (quirks, TERAMATI).
int32 CTaskSimpleIKManager::AddIKChainTask(CTaskSimpleIKChain* task,
                                           int32 slot) {
    if (slot >= 0) {
        m_pIKChainTasks[slot] = task;
        return slot;
    }
    for (int32 i = 0; i < 4; ++i) {
        if (!m_pIKChainTasks[i]) {
            m_pIKChainTasks[i] = task;
            return i;
        }
    }
    return 0;
}

// 0x5F6F28: unchecked index, delete + null.
void CTaskSimpleIKManager::RemoveIKChainTask(int32 slot) {
    delete m_pIKChainTasks[slot];
    m_pIKChainTasks[slot] = nullptr;
}

// 0x5F6F5C: unchecked index, no null check; the original inlines
// CTaskSimpleIKChain::BlendOut here (identical body at 0x5F6FA0:
// early-out if task+0x68 != 0, clear task+0x10 if it is -1, set
// task+0x68 = 1, task+0x5C = CTimer::m_snTimeInMilliseconds +
// time; field names BELUM TERBUKTI, owned by that class).
void CTaskSimpleIKManager::BlendOut(int32 slot, int32 time) {
    m_pIKChainTasks[slot]->BlendOut(time);
}

// 0x5F6FDC: unchecked index.
uint8 CTaskSimpleIKManager::IsSlotEmpty(int32 slot) {
    return m_pIKChainTasks[slot] == nullptr;
}

// 0x5F6FF0: unchecked index.
CTaskSimpleIKChain* CTaskSimpleIKManager::GetTaskAtSlot(int32 slot) {
    return m_pIKChainTasks[slot];
}
