#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer

// CTaskComplexEnterCarAsPassengerTimed — original in
// Task/TaskCar.cpp (DWARF decl Task/TaskCar.h:549, size
// 0x40). All 14 ledger symbols reimplemented in
// TaskComplexEnterCarAsPassengerTimed.cpp from the arm64
// disassembly at 0x60115C..0x601558, 0x5877E8 (CreateTask)
// and 0x60A7F4..0x60A968 (Clone/GetTaskType/Serialize) of
// the locked target build (libGTASA.so SHA-256 12527bfd...,
// verified before starting). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 712. Direct CTaskComplex subclass (not an
// EnterCar): CreateFirstSubTask inline-constructs a
// CTaskComplexEnterCarAsPassenger (0x70, EnterCar base
// writes then the AsPassenger vtable, seat and move state
// copied over) and starts the timer for m_iTime ms when
// m_iTime >= 0. On expiry ControlSubTask aborts the subtask
// at priority 1 and, unless the ped is already in a vehicle
// (ped +0x585 bit 0) or the target seat is taken, replaces
// it with a CTaskSimpleCarSetPedInAsPassenger (0x40) whose
// byte +0x38 is set to 1. CreateNextSubTask always returns
// nullptr. Serialize saves only the task type and the
// vehicle pool ref; CreateTask rebuilds with seat 0,
// ms_iTime (20000, TERAMATI at 0x75FB38) and carry flag
// clear, so seat/time/carry/move state are lost across a
// save (quirk, TERAMATI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CTaskTimer come from
//   TaskComplexFollowNodeRoute.h; the identical CTaskComplex
//   copy in TaskManager.h must not be included in the same
//   TU. TaskSimpleCarDrive.h carries its own CTaskTimer.
// - CPed/CVehicle/CEvent are forward-declared only; the .cpp
//   reaches their fields by raw offset (each offset noted)
//   and other externals via asm labels with the original
//   mangled names. The inline-constructed subtask gets its
//   vtable pointers from weak extern references to the
//   original vtable symbols, so host tests link without
//   stubbing them.

class CPed;
class CVehicle;
class CEvent;

class CTaskComplexEnterCarAsPassengerTimed : public CTaskComplex {
public:
    static const int32 ms_iTime; // 0x75FB38, 20000

    // Argument order is (vehicle, targetSeat, time, carry)
    // even though m_iTime is declared before m_iTargetSeat
    // (TERAMATI: CreateTask passes seat 0, time ms_iTime).
    // m_iMoveState starts 6, the timer start/duration/
    // active/stopped start 0; the timer pad bytes at
    // 0x3A..0x3B and the bool pad at 0x29..0x2B stay
    // uninitialised (quirk, TERAMATI). The vehicle reference
    // is registered only when non-null.
    CTaskComplexEnterCarAsPassengerTimed(
        CVehicle* vehicle, int32 targetSeat, int32 time,
        bool carryOnAfterFallingOff); // 0x60115C (C1/C2)
    ~CTaskComplexEnterCarAsPassengerTimed() override;
    // 0x6011E8 / D0 0x601228

    // Declared in the original header (DWARF lines 558/582)
    // but only ever inlined — no out-of-line symbol in the
    // ledger, so the bodies are inline here too (semantics
    // INFERENSI from the names/fields).
    void SetMoveState(int32 moveState) { m_iMoveState = moveState; }
    CVehicle* GetTargetVehicle() const { return m_pTargetVehicle; }

    // Forwards to the subtask (slot 7, no null check,
    // quirk) and returns its result masked to bit 0. When
    // the priority is 1 or 2, the subtask aborted, the
    // event is null or not temporary and the timer is
    // active, the timer is stopped: stopped flag set and
    // duration reduced by the elapsed time, without
    // checking whether it was already stopped (quirk,
    // TERAMATI).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x601270
    // Inline ctor with the stored fields, then the move
    // state is copied over; the timer resets (TERAMATI).
    CTask* Clone() const override;      // 0x60A7F4
    int32 GetTaskType() const override; // 0x60A884, returns 712
    CTask* CreateNextSubTask(CPed* ped) override; // 0x601300
    // Nullptr without a vehicle; otherwise starts the timer
    // (when m_iTime >= 0, stopped flag not cleared, quirk)
    // and returns the inline EnterCarAsPassenger subtask.
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x601308
    CTask* ControlSubTask(CPed* ped) override;     // 0x601400
    // Stops the timer like MakeAbortable, unless the event
    // is temporary. The event is passed to IsTemporaryEvent
    // without a null check (quirk, TERAMATI).
    void StopTimer(const CEvent* event) override; // 0x601504
    void Serialize() override;                    // 0x60A88C

    static CTask* CreateTask(); // 0x5877E8

public: // protected in the original (DWARF)
    CVehicle* m_pTargetVehicle;       // 0x18
    int32 m_iTime;                    // 0x20
    int32 m_iTargetSeat;              // 0x24
    bool m_bCarryOnAfterFallingOff;   // 0x28
    uint8 m_pad29[3];                 // 0x29
    int32 m_iMoveState;               // 0x2C
    CTaskTimer m_timer;               // 0x30
};
VALIDATE_SIZE(CTaskComplexEnterCarAsPassengerTimed, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexEnterCarAsPassengerTimed,
                m_pTargetVehicle, 0x18);
VALIDATE_OFFSET(CTaskComplexEnterCarAsPassengerTimed, m_iTime,
                0x20);
VALIDATE_OFFSET(CTaskComplexEnterCarAsPassengerTimed,
                m_iTargetSeat, 0x24);
VALIDATE_OFFSET(CTaskComplexEnterCarAsPassengerTimed,
                m_bCarryOnAfterFallingOff, 0x28);
VALIDATE_OFFSET(CTaskComplexEnterCarAsPassengerTimed,
                m_iMoveState, 0x2C);
VALIDATE_OFFSET(CTaskComplexEnterCarAsPassengerTimed, m_timer,
                0x30);
#pragma GCC diagnostic pop
