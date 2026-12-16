#include "TaskSimpleUninterruptable.h"

// See header. All addresses TERAMATI from the arm64
// disassembly of the locked target build. Externals
// reached: CTask::operator new (Clone's 0x10 allocation)
// and CTaskSimple C2 (inlined ctor's base call in
// Clone); the deleting D0 reaches CTaskSimple D2 +
// CTask::operator delete. No other external is touched:
// MakeAbortable and ProcessPed are pure constants.

using Self = CTaskSimpleUninterruptable;

CTask* Self::Clone() const {
    // Fresh construction, not a copy: the base ctor
    // resets m_pParent instead of carrying it over
    // (quirk, TERAMATI: operator new(0x10), CTaskSimple
    // C2, vptr store, nothing read from `this`).
    return new Self;
}

int32 Self::GetTaskType() const { return 201; }

bool Self::MakeAbortable(CPed* /*ped*/, int32 priority,
                         const CEvent* /*event*/) {
    // Only priority exactly 2 may abort it; ped and
    // event are never dereferenced (TERAMATI: cmp w2,#2
    // / cset eq).
    return priority == 2;
}

bool Self::ProcessPed(CPed* /*ped*/) {
    // Never finishes on its own; ped unused (TERAMATI).
    return false;
}
