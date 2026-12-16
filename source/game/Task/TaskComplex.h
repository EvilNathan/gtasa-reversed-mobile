#pragma once

#include "../../core/Types.h"
#include "Task.h" // CTask (canonical, pure-virtual form)

// CTaskComplex — original decl Task/Task.h:311 (DWARF size
// 0x18), bodies Task/Task.cpp. All 8 ledger CTaskComplex
// symbols reimplemented here/in TaskComplex.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Vtable _ZTV12CTaskComplex @ 0x833498 (size 0x78, address
// point +0x10), 13 slots TERAMATI from relocations: 0 ~D2
// (0x5D7518), 1 ~D0 (0x5D755C, a bare `brk #1` trap — the
// class is abstract), 2 Clone (pure), 3 GetSubTask
// (0x3FDDF4, weak), 4 IsSimpleTask (0x3FDDFC, weak),
// 5 GetTaskType (pure), 6 CTask::StopTimer, 7 MakeAbortable
// (0x42DED0, weak), 8 CTask::Serialize, 9 SetSubTask
// (0x5D7560), 10 CreateNextSubTask (pure), 11
// CreateFirstSubTask (pure), 12 ControlSubTask (pure). Slot
// names 10..12 TERAMATI from DWARF vtable_elem_location
// 0xa/0xb/0xc on derived classes. The three weak bodies were
// inline in the original header (INFERENSI from weakness);
// they are defined inline below so the same weak symbols are
// emitted. No C1 symbol exists in the locked build (only C2
// 0x5D7500), matching an abstract class.
//
// Quirks preserved (TERAMATI): MakeAbortable forwards to the
// subtask with no null check; SetSubTask is a no-op when the
// new subtask equals the current one (the parent pointer is
// not re-set either); the destructor deletes the subtask
// through its deleting destructor and then nulls m_pSubTask.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - TaskComplexFollowNodeRoute.h and TaskManager.h each carry
//   an identical minimal CTaskComplex (same layout, member,
//   and virtual order as below). Differences vs this header:
//   they include TaskAttack.h's non-pure CTask, declare
//   GetSubTask/IsSimpleTask/MakeAbortable non-inline, and
//   declare CreateNextSubTask/CreateFirstSubTask/
//   ControlSubTask non-pure. Including this header together
//   with either is a class redefinition. Dedupe: replace
//   those minimal blocks with an include of this header;
//   derived `override` declarations stay valid (the pure
//   slots were already pure in the locked vtable).
// - DWARF marks m_pSubTask protected (Task.h:356); it is
//   public here to stay identical to the minimal copies.
//   Access does not affect layout/ABI. BELUM TERBUKTI:
//   whether any TU relies on the public access.
// - Other TUs forward-declare CTaskComplex or carry local
//   stand-ins; replace those with this header at dedupe.

class CPed;
class CEvent;

class CTaskComplex : public CTask {
public:
    CTask* m_pSubTask; // 0x10

    CTaskComplex();           // C2 0x5D7500 (no C1 in locked build)
    ~CTaskComplex() override; // D1/D2 0x5D7518, D0 trap 0x5D755C

    // 0x3FDDF4 (weak)
    CTask* GetSubTask() const override { return m_pSubTask; }
    // 0x3FDDFC (weak)
    bool IsSimpleTask() const override { return false; }
    // 0x42DED0 (weak) — tail-forwards to the subtask, no
    // null check (quirk TERAMATI).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override {
        return m_pSubTask->MakeAbortable(ped, priority, event);
    }
    // Slot 9, 0x5D7560. Deletes the old subtask (unless it is
    // the same pointer), adopts the new one and sets its
    // m_pParent to this.
    virtual void SetSubTask(CTask* subTask);
    virtual CTask* CreateNextSubTask(CPed* ped) = 0;  // slot 10, pure
    virtual CTask* CreateFirstSubTask(CPed* ped) = 0; // slot 11, pure
    virtual CTask* ControlSubTask(CPed* ped) = 0;     // slot 12, pure
};
VALIDATE_SIZE(CTaskComplex, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplex, m_pSubTask, 0x10);
#pragma GCC diagnostic pop
