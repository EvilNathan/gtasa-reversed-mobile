#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CEvent fwd

// CTaskSimpleSetStayInSamePlace — original in Task/TaskBasic.cpp
// (DWARF decl Task/TaskBasic.h:191, size 0x18). All 10 ledger
// symbols (8 unique addresses: C1/C2 and D1/D2 alias)
// reimplemented in TaskSimpleSetStayInSamePlace.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 204 (0xCC). Vtable 0x834460 (TERAMATI relocations):
// D2, D0, Clone, CTaskSimple::GetSubTask,
// CTaskSimple::IsSimpleTask, GetTaskType, CTask::StopTimer,
// MakeAbortable, Serialize, ProcessPed,
// CTaskSimple::SetPedPosition.
//
// Quirks kept (TERAMATI): the ctor leaves padding 0x11..0x17
// untouched; Clone copies the raw byte at 0x10 without the
// ctor's &1 masking, so a corrupted >1 byte survives cloning;
// ProcessPed likewise shifts the raw byte left 21 into the ped
// flags qword (bits above 21 can be set by a >1 byte) and
// rewrites ped+0x58C with its own loaded value; MakeAbortable
// always returns true, ignoring ped/priority/event. DWARF also
// declares a static CreateTask (TaskBasic.h:217) but no such
// symbol is emitted in the target or listed in the ledger, so
// it is not defined here (why it is absent: BELUM TERBUKTI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h. CPed/CEvent are
//   forward-declared there; the .cpp reaches ped fields by raw
//   offset (noted there). Externals are reached via asm labels
//   with the original mangled names. Members are public here,
//   matching the other task headers in this tree (original
//   access BELUM TERBUKTI; DWARF shows the methods public).

class CTaskSimpleSetStayInSamePlace : public CTaskSimple {
public:
    bool m_bStayInSamePlace; // 0x10 (DWARF TaskBasic.h:226)
    uint8 m_pad11[7];        // 0x11, untouched by ctor/Clone

    CTaskSimpleSetStayInSamePlace(const bool stayInSamePlace);
    // 0x5EF90C (C1/C2)
    ~CTaskSimpleSetStayInSamePlace() override;
    // 0x5EF944 (D1/D2) / D0 0x5EF948

    CTask* Clone() const override;      // 0x5FA458
    int32 GetTaskType() const override; // 0x5FA4A0, returns 204
    // Always true; all arguments ignored (TERAMATI).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5FA4A8
    // ped flags (CPed+0x584, bStayInSamePlace bit 21) :=
    // m_bStayInSamePlace; always returns true (TERAMATI).
    bool ProcessPed(CPed* ped) override; // 0x5EF96C
    void Serialize() override;           // 0x5FA4B0
};
VALIDATE_SIZE(CTaskSimpleSetStayInSamePlace, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleSetStayInSamePlace,
                m_bStayInSamePlace, 0x10);
#pragma GCC diagnostic pop
