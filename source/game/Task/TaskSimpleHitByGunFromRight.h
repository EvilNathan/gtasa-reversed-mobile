#pragma once

#include "../../core/Types.h"
#include "TaskSimpleRunAnim.h" // CTaskSimpleRunAnim base

// CTaskSimpleHitByGunFromRight — original decl
// Task/TaskAnims.h:408 (DWARF size 0x30, CTaskSimpleRunAnim
// base at 0x00, no members of its own). All 4 ledger symbols
// are reimplemented in TaskSimpleHitByGunFromRight.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfdb63889c02d24366629e808cb446d
// 354a2b380348bd661da4edc6af11). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// The hit-by-gun-from-right anim task: the inline ctor
// (DWARF DW_INL_inlined at every call site, no C1/C2 symbol,
// no ledger row) forwards group 0, anim 31, blend 4.0f, task
// type 410 (0x19A), name "HitByGunFromRight", holdLastFrame
// false to the CTaskSimpleRunAnim long ctor (TERAMATI in
// Clone). Clone therefore rebuilds a fresh default task:
// `this` is never read, so a mutated group/anim/blend/
// type/parent is not carried over (quirk TERAMATI).
// IsInterruptable (new virtual, vtable slot 11) always
// returns false, ped ignored. Serialize writes only the
// virtual task type and then re-checks it against the
// hard-coded 410 (ClassSerializeError on mismatch; a
// mutated m_iTaskType is what gets written, quirk
// TERAMATI). In this TU AddDataFence/ClassSerializeError
// are inlined into Serialize (296 bytes; the fence body
// and the sprintf into a discarded stack buffer are
// TERAMATI) — the .cpp calls the out-of-line originals,
// whose bodies are instruction-for-instruction the same
// sequences, so behaviour is identical (INFERENSI from
// comparing 0x575BC0/0x575C78 with the inlined copies).
// GetTaskType/ProcessPed/MakeAbortable are inherited from
// CTaskSimpleRunAnim/CTaskSimpleAnim (TERAMATI vtable);
// the destructor is implicit/artificial in the original
// (vtable slot 0 = CTaskSimpleAnim D2, only the deleting
// D0 0x58C4F8 exists), so none is declared here either.
//
// Ledger symbols (4/4, all weak, TERAMATI):
// - ~CTaskSimpleHitByGunFromRight D0 0x58C4F8 (36 bytes):
//   calls CTaskSimpleAnim D2, then tail-jumps to
//   CTask::operator delete.
// - Clone 0x58C51C (88 bytes): CTask::operator new(0x30),
//   inlined ctor above, vptr store. The allocation result
//   is not null-checked before the base ctor writes
//   through it (quirk TERAMATI; the pool operator new can
//   return nullptr, see Task.h).
// - Serialize 0x58C574 (296 bytes): see above; GetTaskType
//   is called through vtable slot 5 up to three times.
// - IsInterruptable 0x58C69C (8 bytes): w0 = 0; ret.
// Vtable _ZTV28CTaskSimpleHitByGunFromRight @ 0x831610
// (size 0x70, address point +0x10), 12 slots TERAMATI from
// relocations: 0 CTaskSimpleAnim D2, 1 own D0, 2 Clone,
// 3 CTaskSimple::GetSubTask, 4 CTaskSimple::IsSimpleTask,
// 5 CTaskSimpleRunAnim::GetTaskType, 6 CTask::StopTimer,
// 7 CTaskSimpleAnim::MakeAbortable, 8 Serialize,
// 9 CTaskSimpleRunAnim::ProcessPed,
// 10 CTaskSimple::SetPedPosition, 11 IsInterruptable.
// The target has no _ZTI/_ZTS for this class (TERAMATI
// from nm).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskSimpleRunAnim/CTaskSimpleAnim come via
//   TaskSimpleRunAnim.h -> TaskSimplePlayHandSignalAnim.h
//   (its inline CTaskSimpleAnim copy); do not include
//   TaskSimpleAnim.h in the same TU (ODR clash, see that
//   header's conflict note). CTask/CTaskSimple from
//   TaskAttack.h via the same chain.
// - Task/Task.cpp (save-load factory case 410) and
//   TaskComplexHitByGunResponse.cpp still build this task
//   by raw RunAnim ctor + asm-labelled vtable overwrite;
//   their constants agree with the ctor below. Point them
//   at this header at dedupe. tests/collision_stubs.cpp
//   carries a weak inert stub for
//   _ZTV28CTaskSimpleHitByGunFromRight; the real vtable
//   emitted here must win over it once this TU joins the
//   library.
// - Defining Clone/Serialize/IsInterruptable out-of-line
//   here also emits _ZTI/_ZTS and D1/D2 for this class,
//   none of which exist in the target (TERAMATI). Same
//   known mismatch as the other inline task classes from
//   the non-pure TaskAttack.h base. BELUM TERBUKTI:
//   whether any TU relies on slot 0 being CTaskSimpleAnim's
//   D2 specifically, and whether DWARF declares a
//   CreateTask for this class (not checked; no such symbol
//   or ledger row exists, TERAMATI from nm/ledger).

class CTaskSimpleHitByGunFromRight : public CTaskSimpleRunAnim {
public:
    // Inlined everywhere in the target (no C1/C2 symbol, no
    // ledger row): group 0, anim 31, blend 4.0f, type 410,
    // name "HitByGunFromRight" (never read by the base
    // ctor), no hold.
    CTaskSimpleHitByGunFromRight()
        : CTaskSimpleRunAnim(static_cast<AssocGroupId>(0),
                             static_cast<AnimationId>(31),
                             4.0f, 410, "HitByGunFromRight",
                             false) {}
    // No destructor declared: implicit, see header comment.
    // D0 0x58C4F8, D1 slot inherited from CTaskSimpleAnim.

    // Fresh default-constructed copy; `this` never read.
    CTask* Clone() const override; // 0x58C51C
    void Serialize() override;     // 0x58C574
    // New virtual (slot 11): always false, ped ignored.
    virtual bool IsInterruptable(const CPed* ped) const; // 0x58C69C
};
VALIDATE_SIZE(CTaskSimpleHitByGunFromRight, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
// No own members; inherited layout (see TaskSimpleRunAnim.h).
VALIDATE_OFFSET(CTaskSimpleHitByGunFromRight, m_pParent, 0x8);
VALIDATE_OFFSET(CTaskSimpleHitByGunFromRight, m_animGroup, 0x1C);
VALIDATE_OFFSET(CTaskSimpleHitByGunFromRight, m_animID, 0x20);
VALIDATE_OFFSET(CTaskSimpleHitByGunFromRight, m_fBlendDelta, 0x24);
VALIDATE_OFFSET(CTaskSimpleHitByGunFromRight, m_iTaskType, 0x28);
#pragma GCC diagnostic pop
