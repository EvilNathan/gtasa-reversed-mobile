#pragma once

#include "../../core/Types.h"
#include "TaskSimpleRunAnim.h" // CTaskSimpleRunAnim base

// CTaskSimpleAbseil — original decl Task/TaskAnims.h:414
// (DWARF size 0x30; the class DIE in the locked build has
// no inheritance/member children, TERAMATI, so the public
// CTaskSimpleRunAnim base and no own members are INFERENSI
// from the size, the vtable below and the inline ctor's
// base call). All 4 ledger symbols are reimplemented in
// TaskSimpleAbseil.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// The SWAT-rope abseil anim task: the inline ctor (DWARF
// DW_INL_inlined at every call site, no C1/C2 symbol, no
// ledger row) forwards group 0, anim 152, blend 4.0f, task
// type 423 (0x1A7), name "Abseil" (0x75CAEB, ignored by
// the base ctor), holdLastFrame false to the
// CTaskSimpleRunAnim long ctor (TERAMATI in Clone and at
// the inlined call sites). Clone therefore rebuilds a
// fresh default task: `this` is never read, so a mutated
// group/anim/blend/type/parent is not carried over (quirk
// TERAMATI). IsInterruptable (new virtual, vtable slot
// 11) always returns false, ped ignored. Serialize writes
// only the virtual task type and then re-checks it
// against the hard-coded 423; in this copy AddDataFence
// and ClassSerializeError are inlined (TERAMATI, unlike
// CTaskSimpleScratchHead's): the fence writes
// (uint16)(currentSaveFenceCount + DataFence), increments
// the counter before saving, zeroes UseDataFence during
// the fence write and restores the old byte afterwards;
// on type mismatch it sprintf's "ERROR - class %d is not
// type %d serialize is not this class expected" (actual,
// 423) into a 128-byte stack buffer and discards it —
// nothing is shown or saved (quirk TERAMATI). A mutated
// m_iTaskType is what gets written (quirk TERAMATI).
// GetTaskType/ProcessPed/MakeAbortable are inherited from
// CTaskSimpleRunAnim/CTaskSimpleAnim (TERAMATI vtable);
// the destructor is implicit/artificial in the original
// (vtable slot 0 = CTaskSimpleAnim D2 0x5D8E6C, only the
// deleting D0 0x58CE64 exists), so none is declared here
// either.
//
// Ledger symbols (4/4, all weak, TERAMATI):
// - ~CTaskSimpleAbseil D0 0x58CE64 (36 bytes): calls
//   CTaskSimpleAnim D2, then tail-jumps to
//   CTask::operator delete.
// - Clone 0x58CE88 (88 bytes): CTask::operator new(0x30),
//   inlined ctor above, vptr store. The allocation result
//   is not null-checked before the base ctor writes
//   through it (quirk TERAMATI; the pool operator new can
//   return nullptr, see Task.h).
// - Serialize 0x58CEE0 (296 bytes): see above;
//   GetTaskType is called through vtable slot 5 up to
//   three times.
// - IsInterruptable 0x58D008 (8 bytes): mov w0, wzr; ret.
// Vtable _ZTV17CTaskSimpleAbseil @ 0x831840 (size 0x70,
// weak, address point +0x10), 12 slots TERAMATI from
// relocations: 0 CTaskSimpleAnim D2, 1 own D0, 2 Clone,
// 3 CTaskSimple::GetSubTask, 4 CTaskSimple::IsSimpleTask,
// 5 CTaskSimpleRunAnim::GetTaskType, 6 CTask::StopTimer,
// 7 CTaskSimpleAnim::MakeAbortable, 8 own Serialize,
// 9 CTaskSimpleRunAnim::ProcessPed,
// 10 CTaskSimple::SetPedPosition, 11 own IsInterruptable.
// The target has no _ZTI/_ZTS for this class (TERAMATI
// from nm). Whether the original header also declares a
// CreateTask (as some siblings do) is BELUM TERBUKTI: no
// such symbol, DWARF entry or ledger row exists, so none
// is declared.
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTaskSimpleRunAnim/CTaskSimpleAnim come via
//   TaskSimpleRunAnim.h -> TaskSimplePlayHandSignalAnim.h
//   (its inline CTaskSimpleAnim copy); do not include the
//   separate TaskSimpleAnim.h in the same TU (ODR clash,
//   see that header's conflict note). CTask/CTaskSimple
//   from TaskAttack.h via the same chain.
// - Task/Task.cpp (save-load factory case 423) and
//   Task/TaskComplexUseSwatRope.cpp (MakeAbseil) still
//   build this task by raw RunAnim ctor + asm-labelled
//   vtable overwrite; their constants agree with the ctor
//   below. Point them at this header at dedupe.
//   tests/collision_stubs.cpp carries a weak inert stub
//   for _ZTV17CTaskSimpleAbseil (and tests/test_task.cpp
//   its own vtable storage); the real vtable emitted here
//   must win over the weak stub once this TU joins the
//   library.
// - Defining Clone/Serialize/IsInterruptable out-of-line
//   here also emits _ZTI/_ZTS and D1/D2 for this class,
//   none of which exist in the target (TERAMATI). Same
//   known mismatch as the other inline task classes from
//   the non-pure TaskAttack.h base. BELUM TERBUKTI:
//   whether any TU relies on slot 0 being
//   CTaskSimpleAnim's D2 specifically.
// - UseDataFence is read/written as a raw byte here
//   (TERAMATI ldrb/strb, old byte restored verbatim);
//   GenericGameStorage.cpp declares it bool.

class CTaskSimpleAbseil : public CTaskSimpleRunAnim {
public:
    // Inlined everywhere in the target (no C1/C2 symbol,
    // no ledger row): group 0, anim 152, blend 4.0f, type
    // 423, name "Abseil" (never read by the base ctor), no
    // hold. Group/anim enum names BELUM TERBUKTI — only
    // the numeric values are read from the binary.
    CTaskSimpleAbseil()
        : CTaskSimpleRunAnim(static_cast<AssocGroupId>(0),
                             static_cast<AnimationId>(152),
                             4.0f, 423, "Abseil", false) {}
    // No destructor declared: implicit, see header
    // comment. D0 0x58CE64, D1 slot inherited from
    // CTaskSimpleAnim.

    // Fresh default-constructed copy; `this` never read.
    CTask* Clone() const override; // 0x58CE88
    void Serialize() override;     // 0x58CEE0
    // New virtual (slot 11): always false, ped unused.
    virtual bool IsInterruptable(const CPed* ped) const;
                                   // 0x58D008
};
VALIDATE_SIZE(CTaskSimpleAbseil, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
// No own members; inherited layout (see
// TaskSimpleRunAnim.h; m_pAnim at 0x10 is protected in
// the base and not validated here).
VALIDATE_OFFSET(CTaskSimpleAbseil, m_pParent, 0x8);
VALIDATE_OFFSET(CTaskSimpleAbseil, m_animGroup, 0x1C);
VALIDATE_OFFSET(CTaskSimpleAbseil, m_animID, 0x20);
VALIDATE_OFFSET(CTaskSimpleAbseil, m_fBlendDelta, 0x24);
VALIDATE_OFFSET(CTaskSimpleAbseil, m_iTaskType, 0x28);
#pragma GCC diagnostic pop
