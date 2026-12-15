#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, fwd decls

// CTaskSimpleCarWaitForDoorNotToBeInUse — original in
// Task/TaskCarAccessories.cpp (DWARF decl
// Task/TaskCarAccessories.h:553, size 0x20). All 12 ledger
// symbols reimplemented in
// TaskSimpleCarWaitForDoorNotToBeInUse.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd..., 0x61034C..0x61056C plus Clone/GetTaskType/
// MakeAbortable at 0x616A10/0x616A78/0x616A80). Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// (read from the binary/DWARF) unless marked INFERENSI /
// BELUM TERBUKTI. Member names/types/offsets are DWARF
// (TaskCarAccessories.h:592-594); members are public here for
// host tests, their original access is BELUM TERBUKTI (DWARF
// carries no accessibility on them or on the ctor).
//
// Task type 810 (0x32A). Quirks kept as read (TERAMATI):
// - MakeAbortable always returns true; ped/priority/event are
//   all unused.
// - ProcessPed never touches the ped; with no target vehicle
//   it returns true (finished), otherwise it returns the
//   negation of CCarEnterExit::IsCarDoorInUse(vehicle, door,
//   oppositeDoor).
// - SetPedPosition always returns true. It calls
//   CPed::SetPedPositionInCar only when the vehicle is set,
//   equals the ped vehicle pointer at ped+0x708 (name
//   INFERENSI m_pMyVehicle from Peds/Ped.h) and bit 0 of the
//   byte at ped+0x585 is set (INFERENSI bInVehicle). The ped
//   is dereferenced unchecked once the vehicle is non-null.
// - IsValidTargetDoor accepts exactly doors 8, 9, 10, 11 and
//   18 (mask 0x40F over door-8); everything else is false.
// - CheckDoorsFreeOfPeds only handles doors 8..11 (door 18,
//   valid above, is a no-op here) and only ever sets its
//   outputs to true, never clears them: bQuit when the door
//   bit is in the byte at vehicle+0x5EA, bWait when it is in
//   vehicle+0x5EB (names INFERENSI m_nGettingInFlags /
//   m_nGettingOutFlags from Vehicles/Vehicle.h; parameter
//   names bQuit/bWait are DWARF). Door bits TERAMATI from the
//   jump table at 0x75FBDC: 8->bit2, 9->bit3, 10->bit0,
//   11->bit1.
// - DWARF also declares GetTargetVehicle/GetTargetDoor
//   (lines 585-586) but the locked build has no symbols for
//   them (inlined, INFERENSI); declared only below, bodies
//   BELUM TERBUKTI (INFERENSI plain member getters).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h; CPed/CVehicle/
//   CEvent are forward-declared there. The .cpp reaches
//   ped/vehicle fields by raw offset (each offset noted) and
//   externals via asm labels with the original mangled names.
// - TaskComplexEnterCar.cpp, TaskComplexLeaveCar.cpp and
//   TaskComplexGoToCarDoorAndStandStill.cpp reach the ctor /
//   CheckDoorsFreeOfPeds / vtable via asm labels or an inline
//   copy of the ctor; replace those with this header at
//   dedupe. tests/collision_stubs.cpp carries weak inert
//   stubs for the ctor and CheckDoorsFreeOfPeds.

class CTaskSimpleCarWaitForDoorNotToBeInUse : public CTaskSimple {
public:
    CVehicle* m_pTargetVehicle;  // 0x10
    int32 m_iTargetDoor;         // 0x18
    int32 m_iTargetDoorOpposite; // 0x1C

    // Registers a reference to the vehicle when non-null
    // (TERAMATI).
    CTaskSimpleCarWaitForDoorNotToBeInUse(CVehicle* vehicle,
                                          int32 door,
                                          int32 doorOpposite);
    // 0x61034C (C1/C2)
    ~CTaskSimpleCarWaitForDoorNotToBeInUse() override;
    // 0x6103B4 (D1/D2), D0 0x6103F4

    CTask* Clone() const override;      // 0x616A10
    int32 GetTaskType() const override; // 0x616A78, returns 810
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x616A80
    bool ProcessPed(CPed* ped) override;              // 0x610464
    bool SetPedPosition(CPed* ped) override;          // 0x61049C

    // Static in the original (no this in DWARF/disassembly).
    static void CheckDoorsFreeOfPeds(const CVehicle& vehicle,
                                     int32 door, bool& bQuit,
                                     bool& bWait); // 0x6104D4
    static bool IsValidTargetDoor(int32 door);     // 0x61043C

    // Declared in DWARF, no symbols in the locked build.
    CVehicle* GetTargetVehicle() const;
    int32 GetTargetDoor() const;
};
VALIDATE_SIZE(CTaskSimpleCarWaitForDoorNotToBeInUse, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleCarWaitForDoorNotToBeInUse,
                m_pTargetVehicle, 0x10);
VALIDATE_OFFSET(CTaskSimpleCarWaitForDoorNotToBeInUse,
                m_iTargetDoor, 0x18);
VALIDATE_OFFSET(CTaskSimpleCarWaitForDoorNotToBeInUse,
                m_iTargetDoorOpposite, 0x1C);
#pragma GCC diagnostic pop
