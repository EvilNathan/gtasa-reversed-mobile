#pragma once

#include "../../core/Types.h"
#include "TaskComplexUseClosestFreeScriptedAttractor.h"

// CTaskComplexUseClosestFreeScriptedAttractorRun -- original
// in Task/TaskBasic.h (DWARF decl line 2989, size 0x20, no
// members of its own; the only member is the inherited
// m_iMoveState at 0x18). All 4 ledger symbols reimplemented
// in TaskComplexUseClosestFreeScriptedAttractorRun.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from
// the binary/DWARF) unless marked INFERENSI / BELUM
// TERBUKTI.
//
// The running variant of the closest-free-scripted-attractor
// task: task type 261 (parent 258). It differs from the
// parent only in the m_iMoveState its ctor writes (6, so
// the inherited CreateFirstSubTask builds the running
// UseEffect subtask) and in GetTaskType/Serialize. The ctor
// (TaskBasic.h:2993) has no out-of-line symbol in the
// target -- DWARF marks it DW_INL_inlined at every call
// site and Clone inlines it as parent C2(false) +
// m_iMoveState = 6 + vptr store (TERAMATI) -- so it is
// inline here and has no ledger row. Note the parent ctor
// ignores its bool and starts m_iMoveState at 4; the 6 is
// written after it (quirk kept, TERAMATI in Clone).
//
// Ledger symbols (4/4, all weak in the target, TERAMATI):
// - ~Run D0 0x45A5C0 (36 bytes): parent D2, then tail-jump
//   to CTask::operator delete. No own D1/D2 symbol exists;
//   vtable slot 0 points at the parent D2 (0x5F8100) -- the
//   empty derived dtor was folded into the parent one
//   (INFERENSI: identical-body ICF; the slot target itself
//   is TERAMATI).
// - Clone 0x45A5E4 (72 bytes): CTask::operator new(0x20),
//   parent C2(false), m_iMoveState = 6, vptr store, return.
//   `this` is never read (quirk, TERAMATI): m_pSubTask and
//   the current m_iMoveState are not copied, and the
//   allocation is not null-checked before the parent ctor
//   writes through it.
// - GetTaskType 0x45A62C (8 bytes): returns 261.
// - Serialize 0x45A634 (168 bytes): saves the virtual
//   GetTaskType() as int32 (data fence honoured), then
//   re-calls it and reports ClassSerializeError(261, type)
//   when it differs; a third virtual call supplies the
//   actual value on the error path (TERAMATI).
//
// Vtable _ZTV46...Run @ 0x82EBE8 (size 0x78, address point
// +0x10), 13 slots TERAMATI from relocations: 0 parent D2,
// 1 own D0, 2 Clone, 3 CTaskComplex::GetSubTask,
// 4 CTaskComplex::IsSimpleTask, 5 GetTaskType,
// 6 CTask::StopTimer, 7 CTaskComplex::MakeAbortable,
// 8 Serialize, 9 CTaskComplex::SetSubTask,
// 10 parent CreateNextSubTask, 11 parent
// CreateFirstSubTask, 12 parent ControlSubTask. The target
// has no _ZTI/_ZTS for this class (TERAMATI from nm).
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - Parent class and CTaskComplex come from
//   TaskComplexUseClosestFreeScriptedAttractor.h /
//   TaskComplexFollowNodeRoute.h (the identical CTaskComplex
//   copy in TaskManager.h must not be included in the same
//   TU).
// - Events/EventHandler.cpp and Task/Task.cpp construct
//   this class inline by raw offset with an asm-label
//   reference to its vtable; their layout agrees with this
//   header (size 0x20, m_iMoveState at 0x18). Replace them
//   with this header at dedupe. tests/collision_stubs.cpp
//   carries a weak inert stub for the vtable; the real
//   vtable emitted here must win over it once this TU joins
//   the library.
// - Defining the dtor out-of-line here also emits D1/D2
//   and a Run D1 in vtable slot 0, plus _ZTI/_ZTS for this
//   class, none of which exist in the target (TERAMATI).
//   Same known mismatch as TaskSimpleNone, from the
//   non-pure base; BELUM TERBUKTI whether any TU relies on
//   the folded slot-0 target being the parent's D2.

class CTaskComplexUseClosestFreeScriptedAttractorRun
    : public CTaskComplexUseClosestFreeScriptedAttractor {
public:
    // Inlined everywhere in the target (no C1/C2 symbol, no
    // ledger row): parent C2(false), then m_iMoveState = 6
    // (TERAMATI in Clone).
    CTaskComplexUseClosestFreeScriptedAttractorRun()
        : CTaskComplexUseClosestFreeScriptedAttractor(false) {
        m_iMoveState = 6;
    } // TaskBasic.h:2993
    ~CTaskComplexUseClosestFreeScriptedAttractorRun()
        override; // D0 0x45A5C0

    // Fresh copy; `this` never read, subtask not copied.
    CTask* Clone() const override;      // 0x45A5E4
    int32 GetTaskType() const override; // 0x45A62C, 261
    void Serialize() override;          // 0x45A634
};
VALIDATE_SIZE(CTaskComplexUseClosestFreeScriptedAttractorRun,
              0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
// No own members; inherited m_iMoveState / m_pSubTask.
VALIDATE_OFFSET(CTaskComplexUseClosestFreeScriptedAttractorRun,
                m_iMoveState, 0x18);
VALIDATE_OFFSET(CTaskComplexUseClosestFreeScriptedAttractorRun,
                m_pSubTask, 0x10);
#pragma GCC diagnostic pop
