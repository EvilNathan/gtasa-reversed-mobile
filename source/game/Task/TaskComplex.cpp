// CTaskComplex bodies — see TaskComplex.h. Addresses are the
// locked arm64 build (SHA-256 12527bfd...c6af11); status
// reversed, not verified. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI. GetSubTask/IsSimpleTask/
// MakeAbortable are the weak inline bodies in the header;
// the vtable/typeinfo are emitted in this TU (key function
// ~CTaskComplex, INFERENSI from the strong D vtable symbol).

#include "TaskComplex.h"

// C2 0x5D7500: the locked build inlines CTask's constructor
// (stp xzr, xzr at +0x8: m_pParent and m_pSubTask both
// nullptr) and stores _ZTV12CTaskComplex + 0x10 as vptr.
CTaskComplex::CTaskComplex() : m_pSubTask(nullptr) {}

// D1/D2 0x5D7518: vptr reset to CTaskComplex's, subtask
// deleted through its deleting destructor (vtable slot 1)
// when non-null, then m_pSubTask nulled (even when it was
// already null). D0 0x5D755C is the abstract-class trap the
// compiler emits for this.
CTaskComplex::~CTaskComplex() {
    delete m_pSubTask;
    m_pSubTask = nullptr;
}

// 0x5D7560 — same-pointer assignment is a complete no-op:
// the old subtask is not deleted and its m_pParent is not
// re-set (quirk TERAMATI).
void CTaskComplex::SetSubTask(CTask* subTask) {
    if (m_pSubTask == subTask)
        return;
    delete m_pSubTask;
    m_pSubTask = subTask;
    if (subTask)
        subTask->m_pParent = this;
}
