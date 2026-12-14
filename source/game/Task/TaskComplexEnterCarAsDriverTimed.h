#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer

// CTaskComplexEnterCarAsDriverTimed — original in
// Task/TaskCar.cpp (DWARF decl Task/TaskCar.h:485, size
// 0x38). All 13 ledger symbols reimplemented in
// TaskComplexEnterCarAsDriverTimed.cpp from the arm64
// disassembly at 0x600DC8..0x60115C and
// 0x60A694..0x60A7F4 of the locked target build
// (libGTASA.so SHA-256 12527bfd..., verified before
// starting). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Task type 713. Direct CTaskComplex subclass (not an
// EnterCar): CreateFirstSubTask inline-constructs a
// CTaskComplexEnterCarAsDriver (0x70, EnterCar base writes
// with the asDriver flag bit 0 set, then the AsDriver
// vtable and move state copied over) and starts the timer
// for m_iTime ms when m_iTime >= 0 — with NO null-vehicle
// check, unlike the AsPassengerTimed sibling (quirk,
// TERAMATI). On expiry ControlSubTask aborts the subtask
// at priority 1 and, unless the ped is already in a
// vehicle (ped +0x585 bit 0) or the vehicle already has a
// driver (vehicle +0x5A0 non-null), replaces it with a
// CTaskSimpleCarSetPedInAsDriver (0x38) whose byte +0x30
// is set to 1. CreateNextSubTask always returns nullptr.
// Serialize saves only the task type and the vehicle pool
// ref (no null check, quirk); there is no CreateTask
// symbol for this class in the ledger, so how the type is
// rebuilt on load is BELUM TERBUKTI here. ms_iTime is
// 20000 (TERAMATI at 0x75FB34).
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

class CTaskComplexEnterCarAsDriverTimed : public CTaskComplex {
public:
    static const int32 ms_iTime; // 0x75FB34, 20000

    // m_iMoveState starts 6, the timer start/duration/
    // active/stopped start 0; the timer pad bytes at
    // 0x32..0x33 stay uninitialised (quirk, TERAMATI). The
    // vehicle reference is registered only when non-null.
    CTaskComplexEnterCarAsDriverTimed(CVehicle* vehicle,
                                      int32 time);
    // 0x600DC8 (C1/C2)
    ~CTaskComplexEnterCarAsDriverTimed() override;
    // 0x600E38 / D0 0x600E78

    // Declared in the original header (DWARF line 494) but
    // only ever inlined — no out-of-line symbol in the
    // ledger, so the body is inline here too (semantics
    // INFERENSI from the name/field).
    void SetMoveState(int32 moveState) { m_iMoveState = moveState; }

    // Forwards to the subtask (slot 7, no null check,
    // quirk) and returns its result masked to bit 0. When
    // the priority is 1 or 2, the subtask aborted, the
    // event is null or not temporary and the timer is
    // active, the timer is stopped: stopped flag set and
    // duration reduced by the elapsed time, without
    // checking whether it was already stopped (quirk,
    // TERAMATI).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x600EC0
    // Inline ctor with the stored fields, then the move
    // state is copied over; the timer resets (TERAMATI).
    CTask* Clone() const override;      // 0x60A694
    int32 GetTaskType() const override; // 0x60A710, returns 713
    CTask* CreateNextSubTask(CPed* ped) override; // 0x600F50
    // Starts the timer (when m_iTime >= 0, stopped flag not
    // cleared, quirk) and returns the inline
    // EnterCarAsDriver subtask; no vehicle null check.
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x600F58
    CTask* ControlSubTask(CPed* ped) override;     // 0x60102C
    // Stops the timer like MakeAbortable, unless the event
    // is temporary. The event is passed to IsTemporaryEvent
    // without a null check (quirk, TERAMATI).
    void StopTimer(const CEvent* event) override; // 0x601108
    void Serialize() override;                    // 0x60A718

public: // protected in the original (DWARF)
    CVehicle* m_pTargetVehicle; // 0x18
    int32 m_iTime;              // 0x20
    int32 m_iMoveState;         // 0x24
    CTaskTimer m_timer;         // 0x28
};
VALIDATE_SIZE(CTaskComplexEnterCarAsDriverTimed, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexEnterCarAsDriverTimed,
                m_pTargetVehicle, 0x18);
VALIDATE_OFFSET(CTaskComplexEnterCarAsDriverTimed, m_iTime,
                0x20);
VALIDATE_OFFSET(CTaskComplexEnterCarAsDriverTimed,
                m_iMoveState, 0x24);
VALIDATE_OFFSET(CTaskComplexEnterCarAsDriverTimed, m_timer,
                0x28);
#pragma GCC diagnostic pop
