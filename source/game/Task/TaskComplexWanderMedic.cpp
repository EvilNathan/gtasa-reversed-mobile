#include "TaskComplexWanderMedic.h"

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly. Clone allocates 0x38 via CTask::operator new,
// then constructs with m_iMoveState (+0x18), m_iDir (+0x1C)
// and the m_bWanderSensibly bit (+0x30 bit0) read after the
// allocation, radius from CTaskComplexWander::
// ms_fTargetRadius (GOT load, not the source radius), and
// swaps in this class's vtable. The original D0 calls
// CTaskComplexWander::~CTaskComplexWander directly, then
// tail-calls CTask::operator delete; the defaulted
// destructor chain here is equivalent.

// The original D0 calls CTaskComplexWander::
// ~CTaskComplexWander directly; the chain here is equivalent.
CTaskComplexWanderMedic::~CTaskComplexWanderMedic() = default;

CTask* CTaskComplexWanderMedic::Clone() const {
    return new CTaskComplexWanderMedic(m_iMoveState, m_iDir,
                                       m_bWanderSensibly != 0);
}

int32 CTaskComplexWanderMedic::GetWanderType() const {
    return WANDER_TYPE_MEDIC;
}

// Bare ret in the original (0x6250C0): ped is not even read.
void CTaskComplexWanderMedic::ScanForStuff(CPed* ped) {
    (void)ped;
}
