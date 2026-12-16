#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CEvent fwd

// CTaskSimpleDrownInCar — original in Task/TaskBasic.cpp
// (DWARF decl Task/TaskBasic.h:647, size 0x10). All 10 ledger
// rows (8 unique addresses) reimplemented in
// TaskSimpleDrownInCar.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// The class adds no members over CTaskSimple (TERAMATI: same
// 0x10 size, ctor only calls CTaskSimple::CTaskSimple and
// installs the vtable, D1/D2 tail-call CTaskSimple::~CTaskSimple).
// It overrides Clone, GetTaskType (216, 0xD8), MakeAbortable
// (always false, arguments unread), Serialize (task type only)
// and ProcessPed. Vtable _ZTV21CTaskSimpleDrownInCar @
// 0x834748, address point +0x10, slots TERAMATI from
// relocations: D2, D0, Clone, CTaskSimple::GetSubTask,
// CTaskSimple::IsSimpleTask, GetTaskType, CTask::StopTimer,
// MakeAbortable, Serialize, ProcessPed,
// CTaskSimple::SetPedPosition.
//
// ProcessPed (TERAMATI): SetPedState(54); clears bit 9
// (0x200) of the ped flag qword at +0x584 (bit name BELUM
// TERBUKTI); if FindPlayerPed(-1) == ped, CStats::
// IncrementStat(170, 1.0f); FindPlayerPed(-1) is called a
// second time (quirk kept) and if it again equals ped, the
// byte at vehicle+0x5A (ped+0x708 vehicle ptr, byte is
// CVehicle m_info INFERENSI from sibling tasks) becomes
// 0x48 | (old & 7) — low 3 bits preserved, bit 7 cleared,
// bits 3 and 6 set (meaning BELUM TERBUKTI); then a stack
// CEventDeath(true) is added to the ped intelligence event
// group (ped+0x538 ptr, group at +0xC8) with persistent=false
// and destroyed; always returns true. The vehicle and
// intelligence pointers are dereferenced unchecked (quirk).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h; including
//   TaskManager.h (duplicate CTaskComplex) in the same TU as
//   TaskComplexFollowNodeRoute.h stays forbidden, this header
//   includes neither.
// - TaskComplexDie.cpp still constructs this task inline by
//   raw offset (CTaskSimple ctor + vtable store); it can
//   switch to this ctor at dedupe.

class CTaskSimpleDrownInCar : public CTaskSimple {
public:
    CTaskSimpleDrownInCar();  // 0x5F0920
    ~CTaskSimpleDrownInCar() override; // D1/D2 0x5F0950,
                                       // D0 0x5F0954

    CTask* Clone() const override;      // 0x5FAC48, fresh task
    int32 GetTaskType() const override; // 0x5FAC84, returns 216
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5FAC8C,
                                                      // always false
    bool ProcessPed(CPed* ped) override; // 0x5F0978, always true
    void Serialize() override;           // 0x5FAC94, type only
};
VALIDATE_SIZE(CTaskSimpleDrownInCar, 0x10);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleDrownInCar, m_pParent, 0x8);
#pragma GCC diagnostic pop
