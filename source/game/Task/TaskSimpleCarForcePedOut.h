#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, fwd decls

// CTaskSimpleCarForcePedOut — original in
// Task/TaskCarAccessories.cpp (DWARF decl
// Task/TaskCarAccessories.h:945, size 0x20). All 9 ledger
// symbols reimplemented in TaskSimpleCarForcePedOut.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd..., ctor/dtor/ProcessPed
// 0x61240C..0x6125C0, Clone/GetTaskType/MakeAbortable
// 0x616D0C..0x616D84). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
// Member names/types/offsets are DWARF
// (TaskCarAccessories.h:972-973).
//
// Task type 815 (0x32F). Quirks kept as read (TERAMATI):
// - MakeAbortable always returns false, touches nothing.
// - ProcessPed with no vehicle returns true and calls
//   nothing. The ped pointer is never checked here; it is
//   only passed through to IsDriver /
//   PositionPedOutOfCollision.
// - A driver ped is repositioned at once
//   (PositionPedOutOfCollision(ped, door, vehicle, true))
//   and ProcessPed returns true.
// - Otherwise, when the opposite-door flag does not
//   intersect the vehicle getting-out flags byte
//   (vehicle+0x5EB, name INFERENSI from Vehicles/Vehicle.h)
//   the ped is likewise repositioned and true returned.
//   When it does intersect, the task waits (returns
//   false, no reposition) while a driver is present
//   (vehicle+0x5A0) or while any of the first
//   ComputePassengerIndexFromCarDoor passenger slots
//   (vehicle+0x5A8 + i*8) is occupied; the index is not
//   clamped, so a value above the passenger count reads
//   past the array (kept). An index below 1 skips the
//   scan entirely.
// - Clone reads both fields before the inline ctor runs
//   and registers a fresh reference to the vehicle.
// - The padding at 0x1C is never written by the ctor.
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h; CPed/
//   CVehicle/CEvent are forward-declared there. The .cpp
//   reaches vehicle fields by raw offset (each offset
//   noted) and externals via asm labels with the original
//   mangled names.
// - TaskComplexLeaveCar.cpp reaches the ctor via an asm
//   label with the same mangled name, and
//   tests/collision_stubs.cpp carries a weak stub for it;
//   replace the former with this header at dedupe, the
//   real symbol wins over the latter at link.

class CTaskSimpleCarForcePedOut : public CTaskSimple {
public:
    CVehicle* m_pTargetVehicle; // 0x10
    int32 m_iTargetDoor;        // 0x18
    uint8 m_pad1C[4];           // 0x1C

    // Registers a reference to the vehicle when non-null
    // (TERAMATI).
    CTaskSimpleCarForcePedOut(CVehicle* vehicle,
                              int32 door); // 0x61240C (C1/C2)
    ~CTaskSimpleCarForcePedOut() override; // 0x612470 / D0 0x6124B0

    CTask* Clone() const override;      // 0x616D0C
    int32 GetTaskType() const override; // 0x616D74, returns 815
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x616D7C
    bool ProcessPed(CPed* ped) override;              // 0x6124F8
};
VALIDATE_SIZE(CTaskSimpleCarForcePedOut, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleCarForcePedOut, m_pTargetVehicle, 0x10);
VALIDATE_OFFSET(CTaskSimpleCarForcePedOut, m_iTargetDoor, 0x18);
#pragma GCC diagnostic pop
