#include "TaskComplexSequence.h"

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly of the locked build. The only externals are the
// CTaskComplex base ctor/dtor (implicit) and CTask::operator
// new/delete (inherited, used by Clone and the D0 destructor);
// both are declared in TaskAttack.h/TaskComplexFollowNodeRoute.h
// with their original mangled names, so no asm labels are needed
// here. Virtual calls on subtasks go through the vtable slots
// the original used: D0 delete (slot 1), Clone (slot 2),
// GetTaskType (slot 5), MakeAbortable (slot 7).

namespace {

// Shared body of both CreateNextSubTask overloads; the member
// version passes m_iProgress/m_iRepeatProgress. progress is
// incremented and stored before any check, and the array index
// is never bounds-checked beyond == MAX_SEQUENCE_SIZE (quirks,
// TERAMATI). In the repeat paths the cloned slot is dereferenced
// without a null check, exactly like the original.
CTask* CreateNext(CTaskComplexSequence* self, int32& progress,
                  int32& repeatProgress) {
    const int32 repeatMode = self->m_iRepeatMode;
    ++progress;
    if (repeatMode == CTaskComplexSequence::REPEAT_NOT) {
        if (progress == CTaskComplexSequence::MAX_SEQUENCE_SIZE)
            return nullptr;
        CTask* task = self->m_tasks[progress];
        return task ? task->Clone() : nullptr;
    }
    if (progress == CTaskComplexSequence::MAX_SEQUENCE_SIZE ||
        !self->m_tasks[progress]) {
        progress = 0;
        ++repeatProgress;
    }
    if (repeatMode != CTaskComplexSequence::REPEAT_FOREVER &&
        repeatProgress == repeatMode)
        return nullptr;
    return self->m_tasks[progress]->Clone();
}

} // namespace

CTaskComplexSequence::CTaskComplexSequence() {
    // Original: m_iProgress = 0, memset(m_tasks, 0, 0x49) (the
    // slots, both repeat counters and the m_bCanBeEmptied byte),
    // m_iRefCount = 0. The padding at 0x1C and 0x69..0x6B keeps
    // whatever the allocation contained (quirk, TERAMATI).
    m_iProgress = 0;
    for (CTask*& task : m_tasks)
        task = nullptr;
    m_iRepeatMode = REPEAT_NOT;
    m_iRepeatProgress = 0;
    m_bCanBeEmptied = false;
    m_iRefCount = 0;
}

CTaskComplexSequence::~CTaskComplexSequence() { Flush(); }

void CTaskComplexSequence::Flush() {
    for (CTask*& task : m_tasks) {
        delete task; // deleting destructor, slot 1; null-safe
        task = nullptr;
    }
    m_iProgress = 0;
    m_iRepeatMode = REPEAT_NOT;
    m_iRepeatProgress = 0;
}

CTask* CTaskComplexSequence::Clone() const {
    auto* clone = new CTaskComplexSequence();
    for (int32 i = 0; i < MAX_SEQUENCE_SIZE; ++i)
        clone->m_tasks[i] = m_tasks[i] ? m_tasks[i]->Clone() : nullptr;
    clone->m_iRepeatMode = m_iRepeatMode;
    clone->m_iProgress = m_iProgress;
    // m_iRepeatProgress/m_bCanBeEmptied/m_iRefCount stay at the
    // ctor's zeroes, not copied (quirk, TERAMATI).
    return clone;
}

int32 CTaskComplexSequence::GetTaskType() const { return 244; }

bool CTaskComplexSequence::MakeAbortable(CPed* ped, int32 priority,
                                         const CEvent* event) {
    return m_pSubTask->MakeAbortable(ped, priority, event);
}

CTask* CTaskComplexSequence::CreateNextSubTask(CPed* /*ped*/) {
    return CreateNext(this, m_iProgress, m_iRepeatProgress);
}

CTask* CTaskComplexSequence::CreateNextSubTask(
    CPed* /*ped*/, int32& progress, int32& repeatProgress) {
    return CreateNext(this, progress, repeatProgress);
}

CTask* CTaskComplexSequence::CreateFirstSubTask(CPed* /*ped*/) {
    CTask* task = m_tasks[m_iProgress];
    return task ? task->Clone() : nullptr;
}

CTask* CTaskComplexSequence::CreateFirstSubTask(
    CPed* /*ped*/, int32& progress, int32& /*repeatProgress*/) {
    CTask* task = m_tasks[progress];
    return task ? task->Clone() : nullptr;
}

CTask* CTaskComplexSequence::ControlSubTask(CPed* /*ped*/) {
    return m_pSubTask;
}

bool CTaskComplexSequence::AddTask(CTask* task) {
    for (CTask*& slot : m_tasks) {
        if (!slot) {
            slot = task;
            return true;
        }
    }
    delete task;
    return false;
}

void CTaskComplexSequence::AddTask(int32 index, CTask* task) {
    if (index <= MAX_SEQUENCE_SIZE - 1) {
        delete m_tasks[index];
        m_tasks[index] = task;
    } else {
        delete task;
    }
}

bool CTaskComplexSequence::Contains(int32 taskType) {
    for (CTask* task : m_tasks) {
        if (task && task->GetTaskType() == taskType)
            return true;
    }
    return false;
}
