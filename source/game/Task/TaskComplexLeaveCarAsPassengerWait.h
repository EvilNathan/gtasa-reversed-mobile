#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexLeaveCarAsPassengerWait — original in
// Task/TaskCar.cpp (DWARF decl Task/TaskCar.h:660, size
// 0x20). All 14 ledger symbols (12 bodies; C1/C2 and D1/D2
// share addresses) reimplemented in
// TaskComplexLeaveCarAsPassengerWait.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 730. A passenger waits (709 simple car drive)
// until it is the next passenger to leave, then leaves
// (704 leave car, after reseating itself in the zeroth
// passenger seat); after 704 it walks to a random point
// beside/above the vehicle basis (900 go to point), then
// finishes (1302, nullptr). Any other subtask type in
// CreateNextSubTask / CreateSubTask yields nullptr.
// There is no MakeAbortable override (not in the ledger),
// so the CTaskComplex slot is inherited (TERAMATI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h;
//   the identical copy in TaskManager.h must not be
//   included in the same TU.
// - CPed/CVehicle are forward-declared only; the .cpp
//   reaches their fields by raw offset (each offset noted)
//   and other externals via asm labels with the original
//   mangled names. The inline-constructed subtasks (704 /
//   709) get their vtable pointers from weak extern
//   references to the original vtable symbols, so host
//   tests link without stubbing them.
// - Events/GroupEventHandler.cpp already reaches this ctor
//   and dtor through asm labels; switch it to this header
//   at dedupe. tests/collision_stubs.cpp carries weak inert
//   stubs for this ctor/dtor (integration must drop them).

class CPed;
class CVehicle;

class CTaskComplexLeaveCarAsPassengerWait : public CTaskComplex {
public:
    // The vehicle reference is registered only when
    // non-null (TERAMATI).
    CTaskComplexLeaveCarAsPassengerWait(CVehicle* vehicle);
    // 0x601D4C (C1/C2)
    ~CTaskComplexLeaveCarAsPassengerWait() override;
    // 0x601D9C / D0 0x601DDC

    // Inline ctor with the stored vehicle (TERAMATI).
    CTask* Clone() const override;      // 0x60ABD0
    int32 GetTaskType() const override; // 0x60AC28, returns 730
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x601E24
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x602130
    CTask* ControlSubTask(CPed* ped) override;     // 0x6021C0
    void Serialize() override;                     // 0x60AC30

public: // protected in the original (DWARF, INFERENSI)
    CVehicle* m_pTargetVehicle; // 0x18

    // 704 / 709 / 900 as above; other types nullptr.
    // 0x601E9C, const in the original.
    CTask* CreateSubTask(int32 type, CPed* ped) const;
    // First non-null passenger in vehicle+0x5A8[0..count),
    // count = byte vehicle+0x5EC; nullptr when none. The
    // vehicle is dereferenced without a null check (quirk,
    // TERAMATI). 0x602184, const in the original.
    CPed* GetNextPassengerToLeave() const;
    // SetPedOut(vehicle, 8, true) + ProcessPed, then
    // SetPedInAsPassenger(vehicle, 8, nullptr) +
    // ProcessPed, both stack tasks with a flag byte set to
    // 1 after construction (field names BELUM TERBUKTI).
    // 0x602288, const in the original.
    void SetPedInZerothPassengerSeat(CPed* ped) const;
};
VALIDATE_SIZE(CTaskComplexLeaveCarAsPassengerWait, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexLeaveCarAsPassengerWait,
                m_pTargetVehicle, 0x18);
#pragma GCC diagnostic pop
