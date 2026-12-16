// CTaskSimpleNone — see TaskSimpleNone.h. Bodies
// reimplemented from the arm64 disassembly at 0x3F8864
// (MakeAbortable), 0x3F8914 (ProcessPed) and
// 0x5B42BC..0x5B4324 (D0/Clone/GetTaskType) of the locked
// target build. Reversed, NOT verified on device.
//
// No asm-label externals are needed in this TU: the only
// outside symbols reached are the CTaskSimple base ctor/dtor
// (inline ctor / defaulted dtor below) and CTask::operator
// new/delete (Clone's 0x10 allocation, the deleting D0),
// all declared by TaskAttack.h with the original mangled
// names (TERAMATI from the Clone/D0 PLT relocations:
// _ZN5CTasknwEm, _ZN11CTaskSimpleC2Ev,
// _ZN11CTaskSimpleD2Ev, _ZN5CTaskdlEPv).

#include "TaskSimpleNone.h"

using Self = CTaskSimpleNone;

// D0 0x5B42BC: CTaskSimple D2, then tail-jump to
// CTask::operator delete (TERAMATI). The target has no own
// D1/D2 (vtable slot 0 is CTaskSimple D2); this defaulted
// definition also emits them — see the header's conflict
// note.
Self::~CTaskSimpleNone() = default;

CTask* Self::Clone() const {
    // Original: CTask::operator new(0x10), CTaskSimple C2,
    // vptr store — exactly a default-constructed copy.
    // `this` is never read, so m_pParent is not copied
    // (quirk, TERAMATI), and the allocation is not
    // null-checked (quirk, TERAMATI).
    return new Self();
}

int32 Self::GetTaskType() const { return 200; }

bool Self::MakeAbortable(CPed* /*ped*/, int32 /*priority*/,
                         const CEvent* /*event*/) {
    // w0 = 1; ret — every argument ignored (TERAMATI).
    return true;
}

bool Self::ProcessPed(CPed* /*ped*/) {
    // w0 = 1; ret — finished on the first call, ped never
    // touched (TERAMATI).
    return true;
}
