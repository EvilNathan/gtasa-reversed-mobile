#pragma once

#include "../../core/Types.h"
#include "TaskSimpleStandStill.h" // CTaskSimpleStandStill
                                  // (+ CTask/CTaskSimple via
                                  // TaskAttack.h, CTaskTimer
                                  // via TaskComplexFollowNodeRoute.h)

// CTaskSimpleOnEscalator — original in Task/TaskBasic.cpp
// (DWARF decl Task/TaskBasic.h:364, size 0x28, public base
// CTaskSimpleStandStill, no members of its own). All 5
// ledger rows (ProcessPed, D0, Clone, GetTaskType,
// Serialize) reimplemented in TaskSimpleOnEscalator.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from
// the binary/DWARF) unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Task type 1308 (0x51C). The ctor is inline in the
// original header (TaskBasic.h:368, DWARF DW_INL_inlined,
// no ctor symbol in the locked build): it builds the base
// as CTaskSimpleStandStill(0, true, false, 8.0f) —
// m_iDuration 0, timer zeroed, m_bForever/m_bTillStopped
// as one u16 0x0001, m_fIdleBlendDelta 8.0f — so the ped
// stands still forever until ProcessPed ends the task.
// ProcessPed first runs CTaskSimpleStandStill::ProcessPed
// and discards its result, then finishes (true) unless
// the ped is standing on an escalator-step model
// (MI_ESCALATORSTEP / MI_ESCALATORSTEP8); while on a step
// it points the ped's desired heading (ped +0x6C8) along
// the step's move speed and returns false (keep standing).
//
// Quirks kept (TERAMATI): the base ProcessPed result is
// ignored, so even a finished/expired stand-still does not
// end this task while the ped is on a step, and the task
// ends the first frame the ped is not on a step whatever
// the base said; the standing-on model index is loaded
// sign-extended (ldrsh, CEntity +0x32) while the MI_*
// globals are uint16 loaded zero-extended, so a model
// index with bit 15 set can never match; Clone re-runs
// the ctor and copies nothing from the source (base fields
// reset to (0, true, false, 8.0f), timer zeroed, pad bytes
// 0x1E..0x1F and 0x22..0x23 untouched); Serialize saves
// only the task type, no fields; the ped pointer is
// dereferenced without a null check. MakeAbortable is not
// overridden: vtable slot 7 is
// CTaskSimpleStandStill::MakeAbortable (always true,
// priority 0 re-arms the timer). There is no D1/D2 symbol
// in the locked build (vtable slot 0 is
// CTaskSimpleStandStill D2, 0x5F9A78) and D0 (0x5F9B18)
// calls CTaskSimple D2 directly, then CTask::operator
// delete; here the dtor is inline-defaulted, so the
// compiler emits only a weak D0 in the Clone TU (no
// D1/D2, matching the locked build) but that D0 reaches
// operator delete through the inlined StandStill D2
// instead of CTaskSimple D2. Clone/GetTaskType/Serialize
// are weak in the locked build (inline in TaskBasic.h,
// INFERENSI) and strong here; the vtable is emitted in
// this TU either way, plus a typeinfo the locked build
// does not have (documented mismatches, same pattern as
// sibling headers; whether anything depends on the
// weakness/typeinfo difference is BELUM TERBUKTI).
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h and
//   CTaskTimer from TaskComplexFollowNodeRoute.h, both
//   pulled in by TaskSimpleStandStill.h; the identical
//   copies elsewhere must not be included in the same TU,
//   and TaskManager.h must not join this TU.
// - Task.cpp's CreateTask case 1308 constructs this class
//   by calling the StandStill ctor and overwriting the
//   vtable through an asm-label extern; that vtable now
//   resolves to the definition emitted here, and the
//   construction is equivalent to the inline ctor above.
// - Events/EventHandler.cpp (ComputeOnEscalatorResponse)
//   constructs it the same inline way in the original.
// - CPed/CEntity are forward-declared only; the .cpp
//   reaches their fields by raw offset. MI_ESCALATORSTEP /
//   MI_ESCALATORSTEP8 are declared extern in the .cpp
//   (uint16 globals at 0x886290/0x886292, 0xFFFF in the
//   file image, assigned at runtime INFERENSI), matching
//   Events/EventEscalator.cpp's declarations.

class CPed;

class CTaskSimpleOnEscalator : public CTaskSimpleStandStill {
public:
    // Inline in the original (TaskBasic.h:368); no ctor
    // symbol is emitted in the locked build (TERAMATI).
    CTaskSimpleOnEscalator()
        : CTaskSimpleStandStill(0, true, false, 8.0f) {}
    ~CTaskSimpleOnEscalator() override = default;
                          // D0 0x5F9B18 (weak)

    CTask* Clone() const override;      // 0x5F9B3C (weak)
    int32 GetTaskType() const override; // 0x5F9B90 (weak),
                                        // returns 1308
    void Serialize() override;          // 0x5F9BC8 (weak)
    bool ProcessPed(CPed* ped) override; // 0x5EF894
};
VALIDATE_SIZE(CTaskSimpleOnEscalator, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleOnEscalator, m_pParent, 0x8);
VALIDATE_OFFSET(CTaskSimpleOnEscalator, m_iDuration, 0x10);
VALIDATE_OFFSET(CTaskSimpleOnEscalator, m_timer, 0x14);
VALIDATE_OFFSET(CTaskSimpleOnEscalator, m_bForever, 0x20);
VALIDATE_OFFSET(CTaskSimpleOnEscalator, m_bTillStopped, 0x21);
VALIDATE_OFFSET(CTaskSimpleOnEscalator, m_fIdleBlendDelta, 0x24);
#pragma GCC diagnostic pop
