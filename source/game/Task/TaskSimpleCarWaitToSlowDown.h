#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, fwd decls

// CTaskSimpleCarWaitToSlowDown — original in
// Task/TaskCarAccessories.cpp (DWARF decl
// Task/TaskCarAccessories.h:509, size 0x20). All 10 ledger
// symbols (ctor C1/C2, dtor D1/D2/D0, MakeAbortable,
// SetPedPosition, ProcessPed, Clone, GetTaskType)
// reimplemented in TaskSimpleCarWaitToSlowDown.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd..., 0x610100..0x61034C plus Clone/
// GetTaskType at 0x6169A0/0x616A08). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
// Member names/types/offsets and the slow-type enumerators
// are DWARF (TaskCarAccessories.h:513-546); members are
// public here for host tests, their original access is
// BELUM TERBUKTI (DWARF carries no accessibility on them or
// on the ctor).
//
// Task type 809 (0x329). Quirks kept as read (TERAMATI):
// - The ctor never writes m_iTargetDoor; it keeps whatever
//   the allocation contained, and Clone does not copy it
//   either (the clone's door is likewise uninitialised).
// - MakeAbortable: priority 2 always aborts; priority 1
//   aborts only for a damage event (GetEventType()==9,
//   INFERENSI CEventDamage) whose byte at +0x48 (INFERENSI
//   m_pedDamageResponse.m_bKilled) and byte at +0xD
//   (INFERENSI m_bWitnessedFirstHand) are both non-zero.
//   Every refusal sets m_iSlowType = DONT_WAIT, so the task
//   finishes on the next ProcessPed anyway. The ped argument
//   is unused.
// - ProcessPed finishes at once with no vehicle or
//   DONT_WAIT. Otherwise, when the vehicle driver
//   (vehicle+0x5A0, INFERENSI pDriver) is this ped and not
//   a player (CPed::IsPlayer low bit clear), it zeroes the
//   bytes at vehicle+0x500 and vehicle+0x4EA (INFERENSI
//   AutoPilot.CruiseSpeed / AutoPilot.Mission). Then:
//   SLOW_ENOUGH_TO_STEP returns vehicle vtable slot 58
//   (INFERENSI CanPedStepOutCar(false)); STEP_OR_JUMP
//   returns true when that call's low bit is set, else
//   returns slot 59 (INFERENSI CanPedJumpOutCar(ped));
//   any other slow type returns false (never finishes).
// - SetPedPosition calls CPed::SetPedPositionInCar whenever
//   the vehicle is set — no check that the ped is in that
//   vehicle (unlike the WaitForDoor sibling) — and always
//   returns true. The ped is dereferenced unchecked once
//   the vehicle is non-null.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h; CPed/CVehicle/
//   CEvent are forward-declared there. The .cpp reaches
//   vehicle/event fields by raw offset (each offset noted)
//   and externals via asm labels with the original mangled
//   names.
// - TaskComplexLeaveCar.cpp reaches the ctor via an asm
//   label; replace that with this header at dedupe.
//   tests/collision_stubs.cpp carries a weak inert stub for
//   the ctor.

class CTaskSimpleCarWaitToSlowDown : public CTaskSimple {
public:
    // Anonymous enum in the original (DWARF, decl line 513).
    enum {
        SLOW_ENOUGH_TO_STEP_OR_JUMP = 0,
        SLOW_ENOUGH_TO_STEP = 1,
        DONT_WAIT = 2,
    };

    CVehicle* m_pTargetVehicle; // 0x10
    int32 m_iTargetDoor;        // 0x18, never written (quirk)
    int32 m_iSlowType;          // 0x1C

    // Registers a reference to the vehicle when non-null
    // (TERAMATI); m_iTargetDoor is left uninitialised.
    CTaskSimpleCarWaitToSlowDown(CVehicle* vehicle,
                                 int32 slowType);
    // 0x610100 (C1/C2)
    ~CTaskSimpleCarWaitToSlowDown() override;
    // 0x610164 (D1/D2), D0 0x6101A4

    CTask* Clone() const override;      // 0x6169A0
    int32 GetTaskType() const override; // 0x616A08, returns 809
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x6101EC
    bool ProcessPed(CPed* ped) override;              // 0x610280
    bool SetPedPosition(CPed* ped) override;          // 0x61025C
};
VALIDATE_SIZE(CTaskSimpleCarWaitToSlowDown, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleCarWaitToSlowDown, m_pTargetVehicle,
                0x10);
VALIDATE_OFFSET(CTaskSimpleCarWaitToSlowDown, m_iTargetDoor,
                0x18);
VALIDATE_OFFSET(CTaskSimpleCarWaitToSlowDown, m_iSlowType, 0x1C);
#pragma GCC diagnostic pop
