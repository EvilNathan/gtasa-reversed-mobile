// CTaskSimple bodies — see TaskSimple.h. Addresses are the
// locked arm64 build (SHA-256 12527bfd...c6af11); status
// reversed, not verified. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// The class definition is the canonical one in TaskAttack.h
// (included via TaskSimple.h); it is not redefined here, and
// TaskManager.h is not included in this TU. Because that
// definition declares the pure slots non-pure, this TU also
// emits C1, a real deleting D0, RTTI, and vtable references
// to the bodiless pure slots — documented in TaskSimple.h as
// an integration conflict, not hidden here.

#include "TaskSimple.h"

// C2 0x5D74E8: vptr = _ZTV11CTaskSimple + 0x10 and
// m_pParent = nullptr in one stp, CTask ctor inlined. Here
// the base ctor (CTask::CTask, reversed in Task.cpp) does
// the m_pParent store; the observable result is the same.
CTaskSimple::CTaskSimple() {}

// D1/D2 0x5D7348: a bare ret shared with CTask's D1/D2 —
// nothing is touched, the vptr is not reset, m_pParent is
// left as-is. The empty body below plus the base dtor call
// is the closest expressible form against the canonical
// definition (the compiler-generated vptr reset differs;
// see TaskSimple.h). D0 in the locked build is a `brk #1`
// trap (0x5D74FC, abstract class); the D0 emitted here is
// a real deleting destructor for the same documented
// reason.
CTaskSimple::~CTaskSimple() {}

// 0x3CCF1C (weak in the locked build, inline in the
// original Task.h:284): always nullptr, whatever
// m_pParent holds (quirk TERAMATI).
__attribute__((weak)) CTask* CTaskSimple::GetSubTask() const {
    return nullptr;
}

// 0x3CCF24 (weak, Task.h:286): always true.
__attribute__((weak)) bool CTaskSimple::IsSimpleTask() const {
    return true;
}

// 0x3CCF4C (weak, Task.h:298): always false; the ped is
// not dereferenced and nothing is written, so a null ped
// is accepted exactly like a real one (quirk TERAMATI).
__attribute__((weak)) bool CTaskSimple::SetPedPosition(CPed* /*ped*/) {
    return false;
}
