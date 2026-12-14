#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer

// CTaskComplexScreamInCarThenLeave — original in
// Task/TaskCar.cpp (DWARF decl Task/TaskCar.h:1216, size
// 0x30). All 14 ledger symbols reimplemented in
// TaskComplexScreamInCarThenLeave.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 708. Subtask types created here: 706 leave car
// and flee (inline-constructed), 709 simple car drive
// (inline-constructed), 1302 finished (installs a wander
// task in slot 4 of the ped's task manager and returns
// nullptr); any other type yields nullptr. On a mission the
// ped leaves and flees at once; otherwise it screams in the
// car (709 + CPed::Say 227) for the 5000 ms timer, then
// leaves (706), saying 347 instead when it can neither step
// nor jump out (vehicle vtable slots 58/59 =
// CanPedStepOutCar/CanPedJumpOutCar, TERAMATI from the
// CVehicle vtable relocations).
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
//   mangled names. The inline-constructed subtasks get their
//   vtable pointers from weak extern references to the
//   original vtable symbols, so host tests link without
//   stubbing them. Events/EventHandler.cpp already reaches
//   this ctor through an asm label; switch it to this header
//   at dedupe.

class CPed;
class CVehicle;
class CEvent;

class CTaskComplexScreamInCarThenLeave : public CTaskComplex {
public:
    // Timer start/duration/active/stopped start 0; the two
    // timer pad bytes at 0x2E..0x2F stay uninitialised
    // (quirk, TERAMATI). The vehicle reference is registered
    // only when non-null.
    CTaskComplexScreamInCarThenLeave(CVehicle* vehicle,
                                     int32 targetDoor);
    // 0x604520 (C1/C2)
    ~CTaskComplexScreamInCarThenLeave() override;
    // 0x60458C / D0 0x6045CC

    // Inline ctor with the stored fields; the timer resets.
    CTask* Clone() const override;      // 0x60B848
    int32 GetTaskType() const override; // 0x60B8B8, returns 708
    // Only priority 2 aborts: tail-forwards to the subtask
    // (slot 7, no null check, quirk) and returns its result.
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x604614
    CTask* CreateNextSubTask(CPed* ped) override;     // 0x604634
    CTask* CreateFirstSubTask(CPed* ped) override;    // 0x604890
    CTask* ControlSubTask(CPed* ped) override;        // 0x6048CC
    void Serialize() override;                        // 0x60B8C0

    static CTask* CreateTask(); // 0x5874B4

public: // protected in the original (DWARF)
    CVehicle* m_pTargetVehicle; // 0x18
    int32 m_iTargetDoor;        // 0x20
    CTaskTimer m_timer;         // 0x24

    CTask* CreateSubTask(int32 type, CPed* ped); // 0x604698
};
VALIDATE_SIZE(CTaskComplexScreamInCarThenLeave, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexScreamInCarThenLeave,
                m_pTargetVehicle, 0x18);
VALIDATE_OFFSET(CTaskComplexScreamInCarThenLeave, m_iTargetDoor,
                0x20);
VALIDATE_OFFSET(CTaskComplexScreamInCarThenLeave, m_timer, 0x24);
#pragma GCC diagnostic pop
