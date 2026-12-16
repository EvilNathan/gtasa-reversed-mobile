#pragma once

#include "../../core/Types.h"
#include "TaskSimpleRunAnim.h" // CTaskSimpleRunAnim base
                               // (+ CTaskSimpleAnim via
                               // TaskSimplePlayHandSignalAnim.h,
                               // CTask/CTaskSimple via
                               // TaskAttack.h)

// CTaskSimpleUseAtm — original in Task/TaskAnims.cpp
// (DWARF decl Task/TaskAnims.h:413, size 0x30, public base
// CTaskSimpleRunAnim, no members of its own). All 4 ledger
// symbols (D0, Clone, Serialize, IsInterruptable)
// reimplemented in TaskSimpleUseAtm.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 420. The ctor is inline in the original header
// (TaskAnims.h:413, DWARF DW_INL_inlined, no ctor symbol
// in the locked build): it builds the base as
// CTaskSimpleRunAnim(group 0, anim 151, blend 4.0f, type
// 420, "UseAtm", holdLastFrame false), so the ped runs
// anim 151 of group 0 and the task cannot be interrupted
// (IsInterruptable always returns false, ped ignored).
// Clone re-runs that ctor and copies nothing from the
// source (quirk): a mutated group/anim/blend/type/parent
// all reset. Serialize saves only the task type, no
// fields (quirk); GetTaskType is dispatched virtually up
// to three times and the error path (type != 420) is only
// reachable through a foreign vtable, since the inherited
// CTaskSimpleRunAnim::GetTaskType returns the uint16
// m_iTaskType the ctor set to 420. IsInterruptable is a
// new virtual (vtable slot 11; the RunAnim vtable has
// only slots 0..10, TERAMATI from the vtable sizes
// 0x70 vs 0x68 and the DWARF vtable_elem_location).
// Inherited slots: GetTaskType (5) and ProcessPed (9)
// from CTaskSimpleRunAnim, MakeAbortable (7) from
// CTaskSimpleAnim, SetPedPosition (10) from CTaskSimple.
// The destructor is implicit in the original (DWARF
// artificial, vtable D1 slot = CTaskSimpleAnim's D2, only
// the deleting D0 exists as a symbol and it calls
// CTaskSimpleAnim D2 directly, then CTask::operator
// delete), so none is declared here either; arm64 clang
// emits only the weak D0 in the Clone TU (host g++ also
// D1/D2) and the cleanup chain
// (RunAnim implicit -> Anim inline body -> CTaskSimple
// dtor) has the same effect. Clone/Serialize/
// IsInterruptable are weak in the locked build (inline
// in TaskAnims.h, INFERENSI) and strong here; the vtable
// is emitted in this TU either way, plus a typeinfo the
// locked build does not have (documented mismatches,
// same pattern as sibling headers; whether anything
// depends on the weakness/typeinfo difference is BELUM
// TERBUKTI). DWARF also declares a static CreateTask()
// but no such symbol exists in the locked build, so it
// is not declared here (whether it was inlined away or
// never defined is BELUM TERBUKTI).
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTaskSimpleRunAnim comes from TaskSimpleRunAnim.h and
//   CTaskSimpleAnim from TaskSimplePlayHandSignalAnim.h
//   via it; a standalone TaskSimpleAnim.h with the same
//   class is being added in parallel — including both
//   headers in one TU is an ODR clash, point RunAnim at
//   it when integrating. CTask/CTaskSimple are canonical
//   in TaskAttack.h.
// - Task.cpp's CreateTask case 420 and
//   TaskComplexUseAttractor.cpp's attractor type 0
//   construct this class by calling the RunAnim long
//   ctor and overwriting the vtable through an asm-label
//   extern; that vtable now resolves to the definition
//   emitted here, and the construction is equivalent to
//   the inline ctor above. tests/collision_stubs.cpp has
//   a weak inert stub for the vtable; the real vtable
//   here is strong and wins at link time.
// - CPed is forward-declared only (via TaskAttack.h).

class CTaskSimpleUseAtm : public CTaskSimpleRunAnim {
public:
    // Inline in the original (TaskAnims.h:413); no ctor
    // symbol is emitted in the locked build (TERAMATI).
    // Group/anim are plain numbers in the disassembly;
    // their enum names are BELUM TERBUKTI.
    CTaskSimpleUseAtm()
        : CTaskSimpleRunAnim(static_cast<AssocGroupId>(0),
                             static_cast<AnimationId>(151),
                             4.0f, 420, "UseAtm", false) {}
    // No destructor declared: implicit, see header
    // comment. D0 0x424F30, D1 slot inherited from
    // CTaskSimpleAnim.

    CTask* Clone() const override; // 0x424F54 (weak),
                                   // source ignored
    void Serialize() override;     // 0x424FAC (weak)
    // New virtual, slot 11; always false, ped ignored
    // (nullptr is fine, TERAMATI).
    virtual bool IsInterruptable(const CPed* ped) const;
                                   // 0x425054 (weak)
};
VALIDATE_SIZE(CTaskSimpleUseAtm, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleUseAtm, m_pParent, 0x8);
VALIDATE_OFFSET(CTaskSimpleUseAtm, m_animGroup, 0x1C);
VALIDATE_OFFSET(CTaskSimpleUseAtm, m_animID, 0x20);
VALIDATE_OFFSET(CTaskSimpleUseAtm, m_fBlendDelta, 0x24);
VALIDATE_OFFSET(CTaskSimpleUseAtm, m_iTaskType, 0x28);
#pragma GCC diagnostic pop
