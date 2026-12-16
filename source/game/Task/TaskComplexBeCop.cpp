#include "TaskComplexBeCop.h"

// See header. All offsets/addresses TERAMATI from the
// arm64 disassembly unless marked otherwise.

// 0x42DE3C (weak in the locked build): m_pTaskToPerform
// is cloned first (virtual slot 2, skipped when null),
// then CTask::operator new(0x70) and the inline ctor
// (CTaskComplexWander C2 with sensibly=true and
// ms_fTargetRadius, cop fields zeroed). Only move state
// and dir carry over (quirk, TERAMATI).
__attribute__((weak)) CTask* CTaskComplexBeCop::Clone()
    const {
    CTask* taskToPerform =
        m_pTaskToPerform ? m_pTaskToPerform->Clone()
                         : nullptr;
    return new CTaskComplexBeCop(m_iMoveState, m_iDir,
                                 taskToPerform);
}

// 0x42DEC8 (weak).
__attribute__((weak)) int32 CTaskComplexBeCop::GetTaskType()
    const {
    return 1104;
}
