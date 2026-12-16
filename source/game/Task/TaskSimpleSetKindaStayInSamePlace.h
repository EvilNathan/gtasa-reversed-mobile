#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CEvent fwd

// CTaskSimpleSetKindaStayInSamePlace — original in
// Task/TaskBasic.cpp (DWARF decl Task/TaskBasic.h:234, size
// 0x18). All 10 ledger symbols reimplemented in
// TaskSimpleSetKindaStayInSamePlace.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Task type 276 (0x114). Vtable _ZTV... @ 0x8344C8, 11 slots
// TERAMATI from relocations: 0 ~D1/D2, 1 ~D0, 2 Clone,
// 3 CTaskSimple::GetSubTask, 4 CTaskSimple::IsSimpleTask,
// 5 GetTaskType, 6 CTask::StopTimer, 7 MakeAbortable,
// 8 Serialize, 9 ProcessPed, 10 CTaskSimple::SetPedPosition.
// No typeinfo symbol in the locked build (TERAMATI).
// DWARF also declares a static CreateTask (TaskBasic.h:260)
// but no such symbol is emitted in the target or listed in
// the ledger, so it is not defined here (why it is absent:
// BELUM TERBUKTI).
//
// Quirks kept (TERAMATI): the ctor masks its bool argument
// with &1 and leaves the padding at 0x11..0x17 untouched;
// Clone copies the raw byte at 0x10 without re-masking (the
// inlined ctor's &1 is optimised out there); ProcessPed
// shifts the raw byte at 0x10 left by 22 into the ped flags
// word, so a corrupted byte >1 would also set bits above 22,
// and it loads and stores back unchanged the qword at
// ped+0x58C; MakeAbortable always returns true, ignoring
// ped/priority/event; Serialize calls GetTaskType virtually
// up to three times and saves the byte at 0x10 straight from
// the object.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h (its minimal
//   canonical copy); Task/Task.h carries a second, pure-
//   virtual CTask definition — including both is a class
//   redefinition. CPed/CEvent are forward-declared in
//   TaskAttack.h; the .cpp reaches the ped flags by raw
//   offset (noted there). Externals are reached via asm
//   labels with the original mangled names. Members are
//   public here, matching the other task headers in this
//   tree (original access of the member BELUM TERBUKTI;
//   DWARF shows the member after the public methods).

class CTaskSimpleSetKindaStayInSamePlace : public CTaskSimple {
public:
    bool m_bKindaStayInSamePlace; // 0x10 (DWARF bool)
    uint8 m_pad11[7];             // 0x11, untouched by ctor

    CTaskSimpleSetKindaStayInSamePlace(bool kindaStay);
    // 0x5EF998 (C1/C2)
    ~CTaskSimpleSetKindaStayInSamePlace() override;
    // 0x5EF9D0 (D1/D2), D0 0x5EF9D4; only the base dtor runs

    CTask* Clone() const override;      // 0x5FA56C
    int32 GetTaskType() const override; // 0x5FA5B4, returns 276
    // Always true (TERAMATI; all arguments unused).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5FA5BC
    // Sets CPedFlags bit 22 (bKindaStayInSamePlace, word at
    // ped+0x584) from the raw byte at 0x10 and returns true;
    // ped is not null-checked (TERAMATI).
    bool ProcessPed(CPed* ped) override; // 0x5EF9F8
    void Serialize() override;           // 0x5FA5C4
};
VALIDATE_SIZE(CTaskSimpleSetKindaStayInSamePlace, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleSetKindaStayInSamePlace,
                m_bKindaStayInSamePlace, 0x10);
VALIDATE_OFFSET(CTaskSimpleSetKindaStayInSamePlace, m_pad11, 0x11);
#pragma GCC diagnostic pop
