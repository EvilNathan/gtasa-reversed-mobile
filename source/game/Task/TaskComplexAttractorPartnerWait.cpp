#include "TaskComplexAttractorPartnerWait.h"

#include "TaskComplexUseSequence.h" // CTaskComplexUseSequence

// See header. All offsets/addresses TERAMATI from the
// arm64 disassembly unless marked otherwise.
//
// CreateFirstSubTask in the original inline-constructs the
// CTaskComplexUseSequence (alloc 0x28, CTaskComplex base
// ctor, vtable _ZTV23CTaskComplexUseSequence, m_id at
// +0x18, m_iProgress1 = 0, m_iProgress2 = -1,
// m_iRepeatProgress = 0, then
// ++CTaskSequences::ms_taskSequence[m_id].m_iRefCount at
// stride 0x70 / +0x6C). That is exactly the already-
// reversed CTaskComplexUseSequence ctor, so it is called
// directly here instead of duplicating the inline body
// (no behavioural deviation; INFERENSI only in that the
// original source presumably wrote the same `new`).

CTaskComplexAttractorPartnerWait::
    CTaskComplexAttractorPartnerWait(
        bool isLeader, const CScriptedEffectPair* pair)
    : m_bIsLeader(isLeader), m_pCurrentPair(pair) {}

// Bare tail-call to the CTaskComplex dtor in the original
// (TERAMATI); nothing of its own to clean up.
CTaskComplexAttractorPartnerWait::
    ~CTaskComplexAttractorPartnerWait() = default;

CTask* CTaskComplexAttractorPartnerWait::Clone() const {
    return new CTaskComplexAttractorPartnerWait(m_bIsLeader,
                                                m_pCurrentPair);
}

int32 CTaskComplexAttractorPartnerWait::GetTaskType() const {
    return 248;
}

CTask* CTaskComplexAttractorPartnerWait::CreateNextSubTask(CPed*) {
    return nullptr;
}

CTask* CTaskComplexAttractorPartnerWait::CreateFirstSubTask(
    CPed*) {
    // m_pCurrentPair dereferenced unchecked (quirk).
    return new CTaskComplexUseSequence(
        m_bIsLeader ? m_pCurrentPair->m_iWaitingTask2
                    : m_pCurrentPair->m_iWaitingTask1);
}

CTask* CTaskComplexAttractorPartnerWait::ControlSubTask(CPed*) {
    return m_pSubTask;
}
