#include "TaskComplexWanderFlee.h"

// See header. All addresses/offsets TERAMATI from the arm64
// disassembly of the locked build unless marked otherwise.

CTaskComplexWanderFlee::CTaskComplexWanderFlee(int32 moveState,
                                               uint8 dir)
    : CTaskComplexWander(moveState, dir, false,
                         ms_fTargetRadius) {}

CTaskComplexWanderFlee::~CTaskComplexWanderFlee() = default;

// Fresh ctor from move state + dir only: sensibly, target
// radius, nodes and flags are reset, not copied (quirk).
CTask* CTaskComplexWanderFlee::Clone() const {
    return new CTaskComplexWanderFlee(m_iMoveState, m_iDir);
}

int32 CTaskComplexWanderFlee::GetWanderType() const {
    return WANDER_TYPE_FLEE;
}

void CTaskComplexWanderFlee::ScanForStuff(CPed* /*ped*/) {}

CTask* CTaskComplexWanderFlee::ControlSubTask(CPed* ped) {
    return CTaskComplexWander::ControlSubTask(ped);
}
