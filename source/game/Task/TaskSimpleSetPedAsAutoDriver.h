#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CVehicle/CEvent fwd

// CTaskSimpleSetPedAsAutoDriver — original in
// Task/TaskCarAccessories.cpp (DWARF decl
// Task/TaskCarAccessories.h:1505, size 0x18). All 9 ledger
// symbols (7 unique addresses: C1/C2 and D1/D2 alias)
// reimplemented in TaskSimpleSetPedAsAutoDriver.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd..., ctor 0x61524C, dtor 0x61529C,
// D0 0x6152DC, ProcessPed 0x615324, Clone 0x6171F0,
// GetTaskType 0x617248, MakeAbortable 0x617250). Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// (read from the binary/DWARF) unless marked INFERENSI /
// BELUM TERBUKTI. The DWARF CU at hand carries no member DIEs
// for this class, so the member name below is INFERENSI from
// sibling tasks; its offset/type are TERAMATI.
//
// Task type 827 (0x33B). Vtable 0x837668 (TERAMATI
// relocations): D2, D0, Clone, CTaskSimple::GetSubTask,
// CTaskSimple::IsSimpleTask, GetTaskType, CTask::StopTimer,
// MakeAbortable, CTask::Serialize, ProcessPed,
// CTaskSimple::SetPedPosition.
//
// Quirks kept as read (TERAMATI):
// - ProcessPed never touches its CPed argument at all (not
//   even a null check): it only reconfigures the stored
//   vehicle as an auto-driven car and always returns true.
//   m_pTargetVehicle is dereferenced unchecked, so a null
//   vehicle crashes here even though the ctor accepts null.
// - ProcessPed order: CCarCtrl::JoinCarWithRoadSystem first,
//   then vehicle byte +0x5A := (old & 7) | 0x18 (bits 3-4
//   set, bits 5-7 cleared, low 3 bits kept), byte +0x4EA
//   := 1 (INFERENSI AutoPilot mission), byte +0x500 := 10
//   (INFERENSI cruise speed), and flags qword +0x568 bit 4
//   := NOT bit 41 (all other bits preserved; flag names
//   BELUM TERBUKTI). The vehicle pointer is reloaded from
//   the task before every write.
// - MakeAbortable always returns false, touches nothing.
// - Clone re-runs the ctor on the same vehicle, so the
//   clone registers its own reference; a null vehicle
//   clones fine (but see ProcessPed above).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h; CPed/CVehicle/
//   CEvent are forward-declared there. The .cpp reaches
//   vehicle fields by raw offset (noted there) and externals
//   via asm labels with the original mangled names.
// - TaskComplexStealCar.cpp reaches this ctor via an asm
//   label and tests/collision_stubs.cpp carries a weak inert
//   stub for it; replace those with this header at dedupe.

class CTaskSimpleSetPedAsAutoDriver : public CTaskSimple {
public:
    CVehicle* m_pTargetVehicle; // 0x10 (name INFERENSI)

    // Registers a reference on vehicle when non-null.
    explicit CTaskSimpleSetPedAsAutoDriver(CVehicle* vehicle);
    // 0x61524C (C1/C2)
    ~CTaskSimpleSetPedAsAutoDriver() override;
    // 0x61529C (D1/D2) / D0 0x6152DC

    CTask* Clone() const override;      // 0x6171F0
    int32 GetTaskType() const override; // 0x617248, returns 827
    // Always false; all arguments ignored (TERAMATI).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x617250
    // Ped ignored; vehicle joined to the road system and
    // set up as auto-driven (see header). Always true.
    bool ProcessPed(CPed* ped) override; // 0x615324
};
VALIDATE_SIZE(CTaskSimpleSetPedAsAutoDriver, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleSetPedAsAutoDriver, m_pTargetVehicle,
                0x10);
#pragma GCC diagnostic pop
