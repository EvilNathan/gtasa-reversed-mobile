#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, fwd decls

// CTaskSimpleWaitUntilPedIsInCar — original in
// Task/TaskCarAccessories.cpp (DWARF decl
// Task/TaskCarAccessories.h:1688, size 0x20). All 9 ledger
// symbols reimplemented in TaskSimpleWaitUntilPedIsInCar.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd..., ctor/dtor/ProcessPed at
// 0x616114..0x616298, Clone/GetTaskType/MakeAbortable at
// 0x617424..0x617490). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI. Member
// names/types/offsets are DWARF (TaskCarAccessories.h:
// 1712-1713); members are public here for host tests, their
// original access is BELUM TERBUKTI.
//
// Task type 833 (0x341). Quirks kept as read (TERAMATI):
// - MakeAbortable always returns true; ped/priority/event are
//   all unused.
// - Clone copies only m_pTargetPed through the ctor, so
//   m_bIsWalkingToDoor is reset to false, never copied.
// - ProcessPed first calls ped->SetMoveState(1)
//   (INFERENSI PEDMOVE_STILL from Peds/Ped.h) unconditionally,
//   even when m_pTargetPed is null (then it returns true).
//   The ped argument is never null-checked here.
// - Otherwise it asks the target's task manager
//   (pointer at target+0x538, INFERENSI m_pPedIntelligence,
//   FindActiveTaskByType called on holder+8; the holder is
//   dereferenced unchecked, a null holder passes address 8)
//   for task type 800 (INFERENSI
//   CTaskComplexGoToCarDoorAndStandStill). If found,
//   m_bIsWalkingToDoor is set true and the result is bit 0
//   of the byte at target+0x585 (INFERENSI bInVehicle).
// - If type 800 is absent but m_bIsWalkingToDoor is already
//   nonzero (any nonzero byte counts), it returns true
//   without further checks.
// - Else it looks for task type 807 (INFERENSI
//   CTaskSimpleCarGetIn); found returns true. Absent, a
//   player target (CPed::IsPlayer, bit 0 only) or a target
//   without bit 3 of the byte at target+0x590 (INFERENSI
//   bStuckUnderCar from the CPedFlags order in Peds/Ped.h)
//   returns bInVehicle WITHOUT setting m_bIsWalkingToDoor;
//   bit 3 set on a non-player returns true.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h; CPed/CEvent are
//   forward-declared there. The .cpp reaches ped fields by
//   raw offset (each offset noted) and externals via asm
//   labels with the original mangled names.
// - TaskComplexEnterCarAsPassengerWait.cpp reaches the ctor
//   via an asm label; replace that with this header at
//   dedupe. tests/collision_stubs.cpp carries a weak inert
//   stub for the ctor.

class CTaskSimpleWaitUntilPedIsInCar : public CTaskSimple {
public:
    CPed* m_pTargetPed;       // 0x10
    bool m_bIsWalkingToDoor;  // 0x18
    uint8 m_pad19[7];         // 0x19

    // Registers a reference to the target when non-null
    // (TERAMATI).
    explicit CTaskSimpleWaitUntilPedIsInCar(CPed* targetPed);
    // 0x616114 (C1/C2)
    ~CTaskSimpleWaitUntilPedIsInCar() override;
    // 0x616168 (D1/D2), D0 0x6161A8

    CTask* Clone() const override;      // 0x617424
    int32 GetTaskType() const override; // 0x617480, returns 833
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x617488
    bool ProcessPed(CPed* ped) override;              // 0x6161F0
};
VALIDATE_SIZE(CTaskSimpleWaitUntilPedIsInCar, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleWaitUntilPedIsInCar, m_pTargetPed,
                0x10);
VALIDATE_OFFSET(CTaskSimpleWaitUntilPedIsInCar,
                m_bIsWalkingToDoor, 0x18);
#pragma GCC diagnostic pop
