#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask/CTaskSimple (canonical)

// CTaskSimpleAffectSecondaryBehaviour — original in
// Task/TaskSecondary.cpp (DWARF decl Task/TaskSecondary.h:303,
// size 0x20, public CTaskSimple base). All 9 ledger symbols
// (7 distinct bodies; C1=C2, D1=D2) reimplemented in
// TaskSimpleAffectSecondaryBehaviour.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked INFERENSI /
// BELUM TERBUKTI. Member names are INFERENSI from behaviour
// (DWARF member names BELUM TERBUKTI); offsets/types TERAMATI.
//
// One-shot task (TERAMATI): ProcessPed looks up the ped's
// secondary task in slot m_nSecondarySlot via
// CTaskManager::GetTaskSecondary on (ped intelligence + 8).
//  - m_bAddTask true: an existing secondary task is first
//    MakeAbortable(ped, 1, nullptr); if that returns false the
//    task stays unfinished (returns false) and nothing is set.
//    Otherwise a Clone() of m_pTask is installed with
//    SetTaskSecondary(clone, slot) and true is returned.
//    Quirk TERAMATI: m_pTask is cloned with NO null check here
//    (Clone() itself does null-check), so add-mode with a null
//    m_pTask dereferences null.
//  - m_bAddTask false: an existing secondary task gets
//    MakeAbortable(ped, 0, nullptr) and false is returned
//    regardless of its result; with no existing task true is
//    returned immediately.
// Task type 306 (0x132). MakeAbortable always returns false.
// No Serialize override (inherits CTask::Serialize, TERAMATI:
// no ledger row). The destructor deletes the owned m_pTask.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Scripts/RunningScript.cpp carries a local stand-in deriving
//   from CTask (wrong base, only the ctor declared) and
//   tests/test_running_script.cpp an inert copy;
//   tests/collision_stubs.cpp carries a weak inert ctor stub.
//   Replace the stand-ins with this header at dedupe.
// - CPed/CEvent stay forward-declared (via TaskAttack.h);
//   CTaskManager externals are reached through asm labels in
//   the .cpp.

class CTaskSimpleAffectSecondaryBehaviour : public CTaskSimple {
public:
    bool m_bAddTask;         // 0x10
    int32 m_nSecondarySlot;  // 0x14 (0x11..0x13 padding)
    CTask* m_pTask;          // 0x18, owned (deleted in dtor)

    // 0x65E59C (C1/C2)
    CTaskSimpleAffectSecondaryBehaviour(bool addTask, int32 slot,
                                       CTask* task);
    // Deletes m_pTask if non-null. 0x65E5EC (D1/D2) /
    // D0 0x65E630 (+ CTask::operator delete)
    ~CTaskSimpleAffectSecondaryBehaviour() override;

    // Clone of m_pTask (nullptr stays nullptr) wrapped in a
    // fresh copy of this task. 0x661B84
    CTask* Clone() const override;
    int32 GetTaskType() const override; // 0x661C00, returns 306
    // Always returns false, ignores everything. 0x661C08
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override;
    // See header comment. 0x65E67C
    bool ProcessPed(CPed* ped) override;
};
VALIDATE_SIZE(CTaskSimpleAffectSecondaryBehaviour, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleAffectSecondaryBehaviour, m_pParent, 0x8);
VALIDATE_OFFSET(CTaskSimpleAffectSecondaryBehaviour, m_bAddTask, 0x10);
VALIDATE_OFFSET(CTaskSimpleAffectSecondaryBehaviour, m_nSecondarySlot, 0x14);
VALIDATE_OFFSET(CTaskSimpleAffectSecondaryBehaviour, m_pTask, 0x18);
#pragma GCC diagnostic pop
