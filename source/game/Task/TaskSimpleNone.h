#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CEvent fwd

// CTaskSimpleNone — original decl Task/TaskBasic.h:29 (DWARF
// size 0x10, public CTaskSimple base at 0x00, no members of
// its own; the only member is the inherited CTask::m_pParent
// at 0x08). All 5 ledger symbols are reimplemented in
// TaskSimpleNone.cpp from the arm64 disassembly of the locked
// target build (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// The do-nothing task (TERAMATI): task type 200 (0xC8),
// ProcessPed returns true at once (finished on the first
// call, ped never touched, not even null-checked) and
// MakeAbortable returns true for every ped/priority/event
// (all three arguments ignored). There is no Serialize,
// SetPedPosition, GetSubTask, IsSimpleTask or StopTimer
// override — those vtable slots keep the CTask/CTaskSimple
// bodies (TERAMATI from the vtable relocations below), so
// Serialize writes only the inherited type id and
// SetPedPosition keeps the base false.
//
// Ledger symbols (5/5, all weak, TERAMATI):
// - MakeAbortable 0x3F8864 (8 bytes, TaskBasic.h:44):
//   w0 = 1; ret. Return type bool (DWARF), priority is a
//   plain int (mangled ...EP4CPediPK6CEvent).
// - ProcessPed 0x3F8914 (8 bytes, TaskBasic.h:54):
//   w0 = 1; ret. Return type bool (DWARF).
// - ~CTaskSimpleNone D0 0x5B42BC (36 bytes, decl
//   TaskBasic.h:37): calls CTaskSimple D2, then tail-jumps
//   to CTask::operator delete. No own D1/D2 symbol exists;
//   vtable slot 0 points at CTaskSimple D2 (0x5D7348, a bare
//   ret) — the empty derived dtor was folded into the base
//   one (INFERENSI: identical-body ICF; the slot target
//   itself is TERAMATI).
// - Clone 0x5B42E0 (60 bytes, TaskBasic.h:41):
//   CTask::operator new(0x10), CTaskSimple C2 on the result,
//   vptr store, return. `this` is never read (quirk
//   TERAMATI): m_pParent is not copied, the clone's parent
//   is the nullptr the base ctor writes. The allocation
//   result is not null-checked before the base ctor and the
//   vptr store write through it (quirk TERAMATI; the pool
//   operator new can return nullptr, see Task.h).
// - GetTaskType 0x5B431C (8 bytes, TaskBasic.h:43):
//   returns 200.
// All five bodies were inline in TaskBasic.h (INFERENSI from
// weakness + DWARF declaration lines inside the header); here
// they are out-of-line definitions in TaskSimpleNone.cpp.
// The ctor (TaskBasic.h:33) has no out-of-line symbol in the
// target — DWARF marks _ZN15CTaskSimpleNoneC2Ev
// DW_INL_inlined at every call site and Clone inlines it as
// base-ctor + vptr store (TERAMATI) — so it is defaulted
// inline here and has no ledger row.
//
// Vtable _ZTV15CTaskSimpleNone @ 0x832820 (size 0x68, address
// point +0x10), 11 slots TERAMATI from relocations:
// 0 CTaskSimple D2 (0x5D7348), 1 own D0 (0x5B42BC),
// 2 Clone, 3 CTaskSimple::GetSubTask, 4
// CTaskSimple::IsSimpleTask, 5 GetTaskType,
// 6 CTask::StopTimer, 7 MakeAbortable, 8 CTask::Serialize,
// 9 ProcessPed, 10 CTaskSimple::SetPedPosition. The target
// has no _ZTI/_ZTS for this class (TERAMATI from nm).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h (non-pure
//   form); do not include TaskManager.h in the same TU.
//   CPed/CEvent stay forward-declared and are never
//   dereferenced here.
// - Many TUs construct this class inline by raw offset with
//   an asm-label reference to _ZTV15CTaskSimpleNone
//   (Peds/PedGroup.cpp, Peds/GroupEventHandler.cpp,
//   TaskAllocatorKillOnFoot/KillThreatsBasic/
//   KillThreatsDriveby, and ~13 TaskComplex*.cpp); their
//   layout agrees with this header (size 0x10, m_pParent at
//   0x08). Replace them with this header at dedupe.
//   tests/collision_stubs.cpp carries a weak inert stub for
//   _ZTV15CTaskSimpleNone; the real vtable emitted here must
//   win over it once this TU joins the library.
// - Defining the dtor out-of-line here also emits D1/D2 and
//   a CTaskSimpleNone D1 in vtable slot 0, plus _ZTI/_ZTS
//   for this class, none of which exist in the target
//   (TERAMATI). Same known mismatch as TaskSimplePause,
//   from the non-pure TaskAttack.h base; it resolves when
//   that base takes the pure-virtual form (see Task.h).
//   BELUM TERBUKTI: whether any TU relies on the folded
//   slot-0 target being CTaskSimple's D2 specifically.

class CTaskSimpleNone : public CTaskSimple {
public:
    // Inlined everywhere in the target (no C1/C2 symbol, no
    // ledger row); only the CTaskSimple base ctor + vptr
    // store (TERAMATI in Clone).
    CTaskSimpleNone() = default; // TaskBasic.h:33
    ~CTaskSimpleNone() override; // D0 0x5B42BC, TaskBasic.h:37

    // Fresh default-constructed copy; m_pParent not copied.
    CTask* Clone() const override;      // 0x5B42E0
    int32 GetTaskType() const override; // 0x5B431C, returns 200
    // Always true; ped/priority/event ignored. 0x3F8864
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override;
    // Always true (finished at once); ped ignored. 0x3F8914
    bool ProcessPed(CPed* ped) override;
};
VALIDATE_SIZE(CTaskSimpleNone, 0x10);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
// No own members; the only member is the inherited m_pParent.
VALIDATE_OFFSET(CTaskSimpleNone, m_pParent, 0x8);
#pragma GCC diagnostic pop
