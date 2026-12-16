#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CEvent fwd

// CTaskSimpleUninterruptable — original decl
// Task/TaskBasic.h:102 (DWARF size 0x10, public base
// CTaskSimple INFERENSI from the vtable/Clone base call;
// the DWARF class DIE carries no inheritance/member
// children in the locked build, TERAMATI), bodies
// weak/header-inline in TaskBasic.h. All 5 ledger symbols
// reimplemented in TaskSimpleUninterruptable.cpp from the
// arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed,
// NOT yet verified on device. Claims are TERAMATI (read
// from the binary/DWARF) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Task type 201 (0xC9). No members beyond the base
// (size 0x10 = CTaskSimple, TERAMATI). The ctor
// (TaskBasic.h:106) has no out-of-line symbol in the
// target — DWARF marks _ZN26CTaskSimpleUninterruptableC2Ev
// DW_INL_inlined and Clone inlines it (base C2 call +
// vptr store only, TERAMATI) — so it is defaulted here.
//
// Quirks kept (TERAMATI): Clone constructs a fresh object
// instead of copying, so m_pParent is reset by the base
// ctor rather than carried over; MakeAbortable ignores
// ped and event entirely and returns true only at
// priority exactly 2 (the task is otherwise
// uninterruptable); ProcessPed ignores its ped argument
// and always returns false, so the task never finishes
// on its own. Serialize is not overridden (vtable slot 8
// is CTask::Serialize, TERAMATI from relocations), so
// only the task type id is saved.
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h; the
//   identical copies elsewhere (e.g. TaskManager.h) must
//   not be included in the same TU. CPed/CEvent are
//   forward-declared in TaskAttack.h and never
//   dereferenced here.
// - Control/EntryExit.cpp constructs this class inline
//   by raw offset with an asm-label reference to
//   _ZTV26CTaskSimpleUninterruptable; its layout agrees
//   with this header (size 0x10, no members). Replace it
//   with this header at dedupe.
// - The target vtable (0x82B7F8, weak) has CTaskSimple's
//   D2 in slot 0 and only a deleting D0 for this class
//   (no D1/D2 symbol in the ledger, TERAMATI); the
//   defaulted dtor here reproduces that exactly (only
//   weak D0 emitted, slot 0 = CTaskSimple D2, TERAMATI
//   from the arm64 object). Remaining mismatch: this
//   TU emits _ZTI/_ZTS for the class and a strong
//   vtable, both absent/weak in the target (TERAMATI
//   from nm), as in the sibling task TUs.

class CTaskSimpleUninterruptable : public CTaskSimple {
public:
    // Inlined everywhere in the target (no C1/C2 symbol,
    // no ledger row).
    CTaskSimpleUninterruptable() = default;
    ~CTaskSimpleUninterruptable() override = default;
    // D0 0x3CCEBC (weak; no D1/D2 in target, TERAMATI)

    // Fresh construction; m_pParent not copied (quirk).
    CTask* Clone() const override;      // 0x3CCEE0
    int32 GetTaskType() const override; // 0x3CCF2C, 201
    // True only at priority exactly 2; ped/event unused.
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override;
                                        // 0x3CCF38
    // Always false; ped unused.
    bool ProcessPed(CPed* ped) override; // 0x3CCF44
};
VALIDATE_SIZE(CTaskSimpleUninterruptable, 0x10);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleUninterruptable, m_pParent, 0x8);
#pragma GCC diagnostic pop
