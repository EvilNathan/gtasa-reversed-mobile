#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, fwd decls

// CTaskSimpleCarSetPedSlowDraggedOut — original in
// Task/TaskCarAccessories.cpp (DWARF decl
// Task/TaskCarAccessories.h:1263, size 0x20). All 9 ledger
// symbols reimplemented in
// TaskSimpleCarSetPedSlowDraggedOut.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd..., 0x613840..0x613C3C plus
// Clone/GetTaskType/MakeAbortable at 0x616F50..0x616FC8).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI. Member names/types/offsets
// are DWARF (TaskCarAccessories.h:1289-1290). No
// SetPedPosition override (DWARF vtable: ProcessPed slot 9
// only, SetPedPosition inherited).
//
// Task type 822 (0x336). Quirks kept as read (TERAMATI):
// - MakeAbortable always returns false, touches nothing.
// - ProcessPed always returns true. It returns early
//   (true, nothing touched) when the ped's vehicle
//   (ped+0x708, INFERENSI) is null OR m_pTargetVehicle is
//   null, in that order; the ped itself is dereferenced
//   unchecked.
// - ComputeDoorFlag(vehicle, door, true) result is
//   discarded. Driver (vehicle+0x5A0 == ped, INFERENSI):
//   RemoveDriver(vehicle, true), door-lock int at
//   vehicle+0x684 (INFERENSI m_eDoorLockState) 5 -> 1, and
//   ped int +0x720 == 6 (name BELUM TERBUKTI) plus a law-
//   enforcement vehicle -> ChangeLawEnforcerState(vehicle,
//   0). Otherwise the passenger array (vehicle+0x5A8,
//   count byte +0x5EC, INFERENSI) is scanned in full:
//   every entry equal to the ped gets RemovePassenger,
//   no break after a removal, and the count byte is
//   re-read every iteration.
// - Follow-up task installed at task-manager slot 4
//   (intelligence ped+0x538 + 8, INFERENSI): player ->
//   CTaskSimplePlayerOnFoot (alloc 0x48), ped byte +0x548
//   == 2 (name BELUM TERBUKTI) -> CTaskSimpleStandStill
//   (alloc 0x28, 999999, true, false, 8.0f), else wander.
// - Door offset: anim-group byte (vehicle+0x4A8 -> +0xDE,
//   names INFERENSI) indexes m_vehicleAnimGroups (stride
//   0x94); ComputeAnimDoorOffsets index is 6 for doors
//   8/9 ((door & ~1) == 8), 5 for every other door.
//   ms_vecPedGetUpAnimOffset x/y are subtracted, the
//   returned z is discarded and replaced with 0 before
//   Multiply3x3(ped matrix, offset) — the ped matrix
//   pointer (ped+0x18) is passed unchecked even though
//   the position write-back falls back to ped+0x8 when it
//   is null. FindZCoorForPed then adjusts the summed
//   position, ped velocity (+0x68, 12 bytes) is zeroed,
//   and the position is written back.
// - Heading is atan2f(-v.x, v.y) for the vehicle matrix
//   vector at +0x10, or the vehicle float at +0x14 when
//   it has no matrix (names INFERENSI); stored to both
//   ped+0x6C8 and ped+0x6C4, then
//   CalculateNewOrientation. IsRoomForPedToLeaveCar gets
//   the pre-rotation offset (z = 0); only when it returns
//   false does CPed::PositionPedOutOfCollision(ped, door,
//   vehicle, true) run.
// - Tail order: ped flag qword +0x58C bit 3 set,
//   SetPedState(ped, 1), int at ped+0x6A4 = 1 (name
//   BELUM TERBUKTI, stored after SetPedState), then ped
//   vtable slot 24 (INFERENSI SetMoveAnim) with no args.
//   Earlier: ped+0x584 bit 8 cleared before the task
//   install, ped+0x28 bit 0 set after
//   RestartNonPartialAnims (flag names BELUM TERBUKTI).
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h; CPed/
//   CVehicle/CEvent are forward-declared there. The .cpp
//   reaches ped/vehicle fields by raw offset (each offset
//   noted) and externals via asm labels with the original
//   mangled names.
// - TaskComplexCarSlowBeDraggedOut.cpp reaches ProcessPed
//   and the vtable via asm labels and constructs this
//   class inline on the stack (field writes match this
//   layout); replace with this header at dedupe.
//   tests/collision_stubs.cpp carries a weak stub for
//   ProcessPed; the real symbol wins at link.

class CTaskSimpleCarSetPedSlowDraggedOut : public CTaskSimple {
public:
    CVehicle* m_pTargetVehicle; // 0x10
    int32 m_iTargetDoor;        // 0x18
    uint8 m_pad1C[4];           // 0x1C

    // Registers a reference to the vehicle when non-null
    // (TERAMATI).
    CTaskSimpleCarSetPedSlowDraggedOut(CVehicle* vehicle,
                                       int32 door);
    // 0x613840 (C1/C2)
    ~CTaskSimpleCarSetPedSlowDraggedOut() override;
    // 0x6138A4 / D0 0x6138E4

    // Inline in the original header (weak symbols
    // TERAMATI); Clone fields are read before the inline
    // ctor runs (TERAMATI load order).
    CTask* Clone() const override { // 0x616F50
        CVehicle* vehicle = m_pTargetVehicle;
        const int32 door = m_iTargetDoor;
        return new CTaskSimpleCarSetPedSlowDraggedOut(vehicle,
                                                      door);
    }
    int32 GetTaskType() const override { // 0x616FB8
        return 822;
    }
    bool MakeAbortable(CPed*, int32,
                       const CEvent*) override { // 0x616FC0
        return false;
    }
    bool ProcessPed(CPed* ped) override; // 0x61392C
};
VALIDATE_SIZE(CTaskSimpleCarSetPedSlowDraggedOut, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleCarSetPedSlowDraggedOut,
                m_pTargetVehicle, 0x10);
VALIDATE_OFFSET(CTaskSimpleCarSetPedSlowDraggedOut,
                m_iTargetDoor, 0x18);
#pragma GCC diagnostic pop
