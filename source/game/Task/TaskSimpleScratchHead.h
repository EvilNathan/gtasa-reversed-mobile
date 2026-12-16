#pragma once

#include "../../core/Types.h"
#include "TaskSimpleRunAnim.h" // CTaskSimpleRunAnim base (+ Anim)

// CTaskSimpleScratchHead — original decl Task/TaskAnims.h:412
// (DWARF size 0x30, no inheritance/member children in the
// locked build, TERAMATI; public CTaskSimpleRunAnim base and
// no own members INFERENSI from the size, the vtable below and
// the inline ctor's base call). All 4 ledger symbols
// reimplemented in TaskSimpleScratchHead.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// A fixed RunAnim task (TERAMATI): anim group 0, anim id 135,
// blend delta 4.0f, task type 421, name "ScratchHead"
// (0x743C84, ignored by the base ctor), bHoldLastFrame false.
// The ctor has no out-of-line symbol — DWARF marks
// _ZN22CTaskSimpleScratchHeadC2Ev DW_INL_inlined at every call
// site and Clone inlines it as the long RunAnim ctor plus a
// vptr store — so it is inline here and has no ledger row.
// No destructor is declared either (like CTaskSimpleRunAnim):
// the target has only the weak deleting D0 0x42505C, which
// calls CTaskSimpleAnim D2 then tail-jumps to
// CTask::operator delete; vtable slot 0 is that same Anim D2.
//
// Vtable _ZTV22CTaskSimpleScratchHead @ 0x82C170 (size 0x70,
// weak, address point +0x10), 12 slots TERAMATI from
// relocations: 0 CTaskSimpleAnim D2, 1 own D0, 2 Clone,
// 3 CTaskSimple::GetSubTask, 4 CTaskSimple::IsSimpleTask,
// 5 CTaskSimpleRunAnim::GetTaskType, 6 CTask::StopTimer,
// 7 CTaskSimpleAnim::MakeAbortable, 8 own Serialize,
// 9 CTaskSimpleRunAnim::ProcessPed,
// 10 CTaskSimple::SetPedPosition, 11 own IsInterruptable.
// IsInterruptable is a new virtual introduced at slot 11
// (INFERENSI: no base vtable carries it); it always returns
// false and never touches its ped. The target has no
// _ZTI/_ZTS for this class (TERAMATI from nm).
//
// Quirks kept (TERAMATI): Clone constructs a fresh task from
// the fixed ctor arguments instead of copying, so m_pParent,
// m_pAnim, the flag byte and even a mutated m_iTaskType /
// m_animID are not carried over; the allocation result is not
// null-checked before the base ctor writes through it.
// Serialize saves only the virtual GetTaskType() value (with
// the data fence when UseDataFence is set), then re-checks it
// against the hard-coded 421 — GetTaskType is called twice on
// the happy path and a third time to feed ClassSerializeError
// on mismatch, so a task whose m_iTaskType was changed after
// construction saves the wrong id first and only then errors.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskSimpleRunAnim/CTaskSimpleAnim come from
//   TaskSimpleRunAnim.h (which pulls the inline Anim copy in
//   TaskSimplePlayHandSignalAnim.h); do not include the
//   separate TaskSimpleAnim.h in the same TU (ODR clash on
//   CTaskSimpleAnim). CPed stays forward-declared and is
//   never dereferenced here.
// - Task.cpp, TaskComplexWander/WalkRoundBuildingAttempt/
//   PolicePursuit/InvestigateDisturbance/KillPedOnFootStealth
//   still construct this class inline by raw offset (RunAnim
//   long ctor + asm-label vtable store); their layout agrees
//   with this header. Replace them with this header at
//   dedupe. tests/collision_stubs.cpp carries a weak inert
//   stub for _ZTV22CTaskSimpleScratchHead; the real vtable
//   emitted here must win over it once this TU joins the
//   library.
// - The implicit dtor inlines the Anim cleanup from
//   TaskSimplePlayHandSignalAnim.h instead of calling
//   CTaskSimpleAnim D2 as the target D0 does; host GCC also
//   emits weak D1/D2 and puts D1 in vtable slot 0, while
//   clang arm64 folds slot 0 to a weak CTaskSimpleAnim D2
//   like the target (both TERAMATI from nm). This TU also
//   emits _ZTI/_ZTS and a strong vtable, absent/weak in the
//   target. Same known mismatch as the sibling anim tasks;
//   it resolves when CTaskSimpleAnim takes its out-of-line
//   form. BELUM TERBUKTI: whether any TU relies on the
//   folded slot-0 target specifically.

class CTaskSimpleScratchHead : public CTaskSimpleRunAnim {
public:
    // Inlined everywhere in the target (no C1/C2 symbol, no
    // ledger row); fixed RunAnim arguments (TERAMATI in
    // Clone). Group/anim enum names BELUM TERBUKTI — only
    // the numeric values 0 and 135 are read from the binary.
    CTaskSimpleScratchHead()
        : CTaskSimpleRunAnim(static_cast<AssocGroupId>(0),
                             static_cast<AnimationId>(135),
                             4.0f, 421, "ScratchHead", false) {}
    // No destructor declared: implicit, see header comment.
    // D0 0x42505C (weak; no D1/D2 in target, TERAMATI).

    // Fresh construction; nothing copied from `this`.
    CTask* Clone() const override; // 0x425080 (weak)
    // Saves GetTaskType() only; re-checks against 421.
    void Serialize() override;     // 0x4250D8 (weak)
    // New virtual, slot 11. Always false; ped unused.
    virtual bool IsInterruptable(const CPed* ped) const;
                                   // 0x425180 (weak)
};
VALIDATE_SIZE(CTaskSimpleScratchHead, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
// No own members; inherited layout only (m_pAnim at 0x10 is
// protected in the base and not validated here).
VALIDATE_OFFSET(CTaskSimpleScratchHead, m_pParent, 0x8);
VALIDATE_OFFSET(CTaskSimpleScratchHead, m_animGroup, 0x1C);
VALIDATE_OFFSET(CTaskSimpleScratchHead, m_animID, 0x20);
VALIDATE_OFFSET(CTaskSimpleScratchHead, m_fBlendDelta, 0x24);
VALIDATE_OFFSET(CTaskSimpleScratchHead, m_iTaskType, 0x28);
#pragma GCC diagnostic pop
