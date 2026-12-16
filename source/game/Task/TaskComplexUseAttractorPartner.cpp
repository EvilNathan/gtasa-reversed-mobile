#include "TaskComplexUseAttractorPartner.h"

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

CTaskComplexUseAttractorPartner::CTaskComplexUseAttractorPartner(
    bool isLeader, const CScriptedEffectPair* pair)
    : m_bIsLeader(isLeader), m_pCurrentPair(pair) {}

// Bare tail-call to the CTaskComplex dtor in the original
// (TERAMATI); nothing of its own to clean up.
CTaskComplexUseAttractorPartner::
    ~CTaskComplexUseAttractorPartner() = default;

CTask* CTaskComplexUseAttractorPartner::Clone() const {
    return new CTaskComplexUseAttractorPartner(m_bIsLeader,
                                               m_pCurrentPair);
}

int32 CTaskComplexUseAttractorPartner::GetTaskType() const {
    return 247;
}

CTask* CTaskComplexUseAttractorPartner::CreateNextSubTask(CPed*) {
    return nullptr;
}

CTask* CTaskComplexUseAttractorPartner::CreateFirstSubTask(
    CPed*) {
    // m_pCurrentPair dereferenced unchecked (quirk).
    // Leader takes m_iPartnerTask1, partner m_iPartnerTask2
    // (TERAMATI; crossed vs the waiting-task numbering).
    return new CTaskComplexUseSequence(
        m_bIsLeader ? m_pCurrentPair->m_iPartnerTask1
                    : m_pCurrentPair->m_iPartnerTask2);
}

CTask* CTaskComplexUseAttractorPartner::ControlSubTask(CPed*) {
    return m_pSubTask;
}
