#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, fwd decls

// CTaskSimpleCarSetPedOut — original in
// Task/TaskCarAccessories.cpp (DWARF decl
// Task/TaskCarAccessories.h:980, size 0x28). All 10 ledger
// symbols reimplemented in TaskSimpleCarSetPedOut.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd..., ProcessPed 0x610DC4,
// ctor/dtor 0x6125C0..0x6126BC, PositionPedOutOfCollision
// 0x6126BC, Clone/GetTaskType/MakeAbortable
// 0x616D84..0x616E3C). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
// Member names/types/offsets are DWARF
// (TaskCarAccessories.h:1026-1034).
//
// Task type 816 (0x330). Quirks kept as read (TERAMATI):
// - MakeAbortable always returns false, touches nothing.
// - Clone copies every field (unlike the dragged-out
//   sibling): the inline ctor runs first (zeroing
//   0x1D..0x21), then 0x1D..0x21 are overwritten from the
//   source.
// - ProcessPed always returns true. It calls the static
//   PositionPedOutOfCollision(ped, nullptr, door) — vehicle
//   argument null, so the ped's own vehicle pointer is
//   used — unless m_bKnockedOffBike. m_bWarpingOutOfCar is
//   never read here (only copied by Clone).
// - ProcessPed dereferences m_pTargetVehicle unchecked
//   when neither knocked-off nor falling (int at +0x738
//   compared to 5), and again for the door-flag /
//   getting-in clearing when the ped still has a vehicle.
// - The garage / law-enforcer / driver-removal block keys
//   off the ped's vehicle (ped+0x708), not
//   m_pTargetVehicle; RemoveDriver gets
//   !m_bSwitchOffEngine. The passenger path skips the
//   driver byte fixups but still runs the garage check.
// - The follow-up task (player-on-foot / stand-still
//   999999ms / wander) is installed at task-manager slot 4
//   in every path; stand-still is chosen by ped byte
//   +0x548 == 2 (name BELUM TERBUKTI).
// - PositionPedOutOfCollision is static (DWARF: no this).
//   Vehicle type int at +0x734 == 5 takes the boat path
//   (INFERENSI type 5 = boat): optional +0.5 * vehicle
//   matrix up-vector nudge, ped vtable slot 14
//   (INFERENSI TestCollision) probes with +/-0.3 offsets,
//   and on probe failure the ped inherits 0.9 * vehicle
//   velocity (z - 0.1) and registers the vehicle at
//   ped+0x6D8 if that slot is empty. Other types run two
//   sphere tests (r=0.4, z-/+0.2) plus a line-of-sight
//   test under CWorld::pIgnoreEntity = vehicle, and only
//   reposition via CPed::PositionPedOutOfCollision when
//   blocked or sight is not clear.
// - The DWARF inline setters below have no symbol in the
//   binary/ledger (inlined at every call site); bodies are
//   INFERENSI from the member names.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h; CPed/CVehicle/
//   CEvent are forward-declared there. The .cpp reaches
//   ped/vehicle fields by raw offset (each offset noted)
//   and externals via asm labels with the original mangled
//   names.
// - Other TUs reach this class via asm labels / local
//   stand-ins with the same mangled names (CarAI.cpp local
//   class, CutsceneMgr.cpp, PedGroup.cpp,
//   EventKnockOffBike.cpp, TaskSimpleCarDrive.cpp,
//   TaskComplexEnterCar.cpp, TaskComplexLeaveCar.cpp,
//   TaskComplexLeaveCarAsPassengerWait.cpp,
//   TaskComplexLeaveBoat.cpp, TaskComplexShuffleSeats.cpp,
//   TaskSimpleCarJumpOut.cpp, and the inline-constructed
//   0x28 subtask in TaskComplexCarSlowBeDraggedOut.cpp /
//   TaskComplexCarSlowBeDraggedOutAndStandUp.cpp whose
//   field writes match this layout); replace those with
//   this header at dedupe.

class CTaskSimpleCarSetPedOut : public CTaskSimple {
public:
    CVehicle* m_pTargetVehicle; // 0x10
    int32 m_iTargetDoor;        // 0x18
    bool m_bSwitchOffEngine;    // 0x1C
    bool m_bWarpingOutOfCar;    // 0x1D
    bool m_bFallingOutOfCar;    // 0x1E
    bool m_bKnockedOffBike;     // 0x1F
    uint8 m_nDoorFlagsToClear;  // 0x20
    uint8 m_nNumGettingInToClear; // 0x21
    uint8 m_pad22[6];           // 0x22

    // Registers a reference to the vehicle when non-null
    // (TERAMATI); 0x1D..0x21 start zeroed.
    CTaskSimpleCarSetPedOut(CVehicle* vehicle, int32 door,
                            bool switchOffEngine); // 0x6125C0
    ~CTaskSimpleCarSetPedOut() override; // 0x612634 / D0 0x612674

    CTask* Clone() const override;      // 0x616D84
    int32 GetTaskType() const override; // 0x616E2C, returns 816
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x616E34
    bool ProcessPed(CPed* ped) override;              // 0x610DC4

    // DWARF-declared inline setters, no binary symbol;
    // bodies INFERENSI from member names.
    void SetIsWarpingPedOutOfCar() { m_bWarpingOutOfCar = true; }
    void SetIsFallingOutOfCar() { m_bFallingOutOfCar = true; }
    void SetKnockedOffBike() { m_bKnockedOffBike = true; }
    void SetDoorFlagsToClear(uint8 flags) {
        m_nDoorFlagsToClear = flags;
    }
    void SetNumGettingInToClear(uint8 num) {
        m_nNumGettingInToClear = num;
    }

    // Static (TERAMATI). A null vehicle falls back to the
    // ped's vehicle; still null -> returns untouched.
    static void PositionPedOutOfCollision(CPed* ped,
                                          CVehicle* vehicle,
                                          int32 door); // 0x6126BC
};
VALIDATE_SIZE(CTaskSimpleCarSetPedOut, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleCarSetPedOut, m_pTargetVehicle, 0x10);
VALIDATE_OFFSET(CTaskSimpleCarSetPedOut, m_iTargetDoor, 0x18);
VALIDATE_OFFSET(CTaskSimpleCarSetPedOut, m_bSwitchOffEngine, 0x1C);
VALIDATE_OFFSET(CTaskSimpleCarSetPedOut, m_bWarpingOutOfCar, 0x1D);
VALIDATE_OFFSET(CTaskSimpleCarSetPedOut, m_bFallingOutOfCar, 0x1E);
VALIDATE_OFFSET(CTaskSimpleCarSetPedOut, m_bKnockedOffBike, 0x1F);
VALIDATE_OFFSET(CTaskSimpleCarSetPedOut, m_nDoorFlagsToClear, 0x20);
VALIDATE_OFFSET(CTaskSimpleCarSetPedOut, m_nNumGettingInToClear, 0x21);
#pragma GCC diagnostic pop
