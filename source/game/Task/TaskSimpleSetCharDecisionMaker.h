#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CEvent fwd

// CTaskSimpleSetCharDecisionMaker — original in
// Task/TaskBasic.cpp (DWARF decl Task/TaskBasic.h:3178, size
// 0x18). All 6 ledger symbols reimplemented in
// TaskSimpleSetCharDecisionMaker.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// The only member is m_iDM (int, TaskBasic.h:3217): a decision
// maker type/index handed verbatim to
// CPedIntelligence::SetPedDecisionMakerType — no CDecision /
// CDecisionMaker object is held by value (TERAMATI, DWARF).
// Task type 271 (0x10F). Vtable _ZTV... @ 0x835C28 (0x68
// bytes), 11 slots TERAMATI from relocations: 0
// CTaskSimple::~CTaskSimple (D2), 1 ~D0, 2 Clone,
// 3 CTaskSimple::GetSubTask, 4 CTaskSimple::IsSimpleTask,
// 5 GetTaskType, 6 CTask::StopTimer, 7 MakeAbortable,
// 8 Serialize, 9 ProcessPed, 10 CTaskSimple::SetPedPosition.
// No typeinfo symbol in the locked build (TERAMATI). The
// destructor is implicit in the original (DWARF artificial,
// vtable D1 slot = CTaskSimple's D2, only the deleting D0
// exists as a symbol), so none is declared here either —
// declaring one would change that. The ctor (DWARF
// TaskBasic.h:3182, const int) and CreateTask (TaskBasic.h:
// 3208) have no out-of-line symbol in the target and are not
// in the ledger (only inlined instances, e.g. the ctor inside
// Clone at TaskBasic.h:3188); the ctor is defined inline here
// to match, CreateTask is not declared (its inlined body is
// the deserialize case 271 already open-coded in Task.cpp —
// INFERENSI from that shape).
//
// Quirks kept (TERAMATI): ctor/Clone store m_iDM raw and
// leave the padding at 0x14..0x17 untouched; ProcessPed does
// not null-check ped or ped+0x538 (the intelligence pointer,
// CPed::GetPedIntelligence inlined) and always returns true;
// MakeAbortable always returns false, ignoring
// ped/priority/event (so this task can never be aborted);
// Serialize calls GetTaskType() virtually up to three times
// (save, compare against 271, and again for the
// ClassSerializeError argument), so an overriding subclass
// can make the saved type, the compared type and the error
// type all differ.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h (its minimal
//   canonical copy); Task/Task.h carries a second CTask
//   definition — including both is a class redefinition.
//   CPed/CEvent are forward-declared in TaskAttack.h; the
//   .cpp reaches ped+0x538 by raw offset (noted there).
// - Task/Task.cpp open-codes this class in deserialize case
//   271 (operator new(0x18), CTaskSimple ctor, store32 at
//   0x10, external vtable) instead of using this header;
//   replace with the inline ctor at dedupe. tests/test_task
//   .cpp and tests/collision_stubs.cpp carry the external
//   vtable symbol for that.
// - Member is public here, matching the other task headers
//   in this tree (DWARF shows m_iDM at TaskBasic.h:3217,
//   after the public methods; its original access specifier
//   is BELUM TERBUKTI).

class CTaskSimpleSetCharDecisionMaker : public CTaskSimple {
public:
    int32 m_iDM;       // 0x10 (DWARF int)
    uint8 m_pad14[4];  // 0x14, untouched by ctor/Clone

    // Inline only in the original (see header comment); the
    // argument is stored raw, padding untouched (TERAMATI).
    CTaskSimpleSetCharDecisionMaker(int32 dm) : m_iDM(dm) {}
    // No destructor declared: implicit, see header comment.
    // D0 0x5FA000, D1 slot inherited from CTaskSimple.

    CTask* Clone() const override;      // 0x5FA024
    int32 GetTaskType() const override; // 0x5FA06C, returns 271
    // Always false (TERAMATI; all arguments unused).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5FA074
    // Saves GetTaskType() then m_iDM as int32s (fence +
    // work-buffer per value); on a type != 271 saves only the
    // type and reports ClassSerializeError(271, type) instead
    // (TERAMATI).
    void Serialize() override; // 0x5FA07C
    // ped->GetPedIntelligence()->SetPedDecisionMakerType
    // (m_iDM), then returns true; neither pointer is
    // null-checked (TERAMATI).
    bool ProcessPed(CPed* ped) override; // 0x5F8F10
};
VALIDATE_SIZE(CTaskSimpleSetCharDecisionMaker, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleSetCharDecisionMaker, m_iDM, 0x10);
VALIDATE_OFFSET(CTaskSimpleSetCharDecisionMaker, m_pad14, 0x14);
#pragma GCC diagnostic pop
