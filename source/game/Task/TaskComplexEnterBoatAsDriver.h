#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex (via TaskAttack.h: CTask)

// CTaskComplexEnterBoatAsDriver — original in Task/TaskCar.cpp
// (DWARF decl Task/TaskCar.h:741, size 0x20, sole member
// m_pTargetVehicle at 0x18 decl :777). All 12 ledger symbols
// (9 bodies; C1/C2 and D1/D2 share addresses) reimplemented
// in TaskComplexEnterBoatAsDriver.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 715. Subtask flow (TERAMATI): CreateFirstSubTask
// creates 830 (CTaskComplexGoToBoatSteeringWheel, 0x38) only
// when the ped fields at +0x6F8 or +0x6D8 already equal the
// target vehicle, else CreateSubTask(1302) which is nullptr
// (finished) — so a ped not already linked to the boat gets
// no subtask at all (quirk). CreateNextSubTask: 830 -> 831
// (CTaskComplexGetOnBoatSeat, 0x20) when the subtask byte at
// +0x30 is non-zero, else 1302/nullptr; 831 -> 812
// (CTaskSimpleCarSetPedInAsDriver, 0x38, utility nullptr);
// 812 -> 1302/nullptr; any other type -> nullptr. The ped
// argument of CreateNextSubTask/ControlSubTask is unused and
// a null m_pSubTask is dereferenced in CreateNextSubTask
// (quirks, TERAMATI). ControlSubTask returns m_pSubTask
// unchanged. There is no MakeAbortable override (not in the
// ledger), so the CTaskComplex slot is inherited (TERAMATI).
// DWARF also declares GetTargetVehicle (:761) and the static
// CreateTask (:767) but neither has an out-of-line symbol in
// the ledger/binary (TERAMATI), so neither is defined here;
// CreateTask's load-side body is BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h;
//   the identical copy in TaskManager.h must not be
//   included in the same TU.
// - CPed/CVehicle are forward-declared only; the .cpp
//   reaches ped/subtask fields by raw offset (each offset
//   noted) and other externals via asm labels with the
//   original mangled names. TaskComplexEnterCar.cpp
//   inline-constructs this class (weak vtable reference +
//   raw field writes); switch it to this header/ctor at
//   dedupe.

class CPed;
class CVehicle;

class CTaskComplexEnterBoatAsDriver : public CTaskComplex {
public:
    // The vehicle reference is registered only when
    // non-null (TERAMATI).
    CTaskComplexEnterBoatAsDriver(CVehicle* vehicle);
    // 0x602318 (C1/C2)
    ~CTaskComplexEnterBoatAsDriver() override;
    // 0x602368 (D1/D2) / D0 0x6023A8

    CTask* Clone() const override;      // 0x60AD40
    int32 GetTaskType() const override; // 0x60AD98, returns 715
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x6023F0
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x6024F8
    CTask* ControlSubTask(CPed* ped) override;     // 0x602524
    void Serialize() override;                     // 0x60ADA0

public: // protected in the original (DWARF, INFERENSI)
    CVehicle* m_pTargetVehicle; // 0x18

    // 812/830/831 only; any other type (incl. 1302) nullptr.
    // No ped argument in the original (TERAMATI).
    // 0x602470, const.
    CTask* CreateSubTask(int32 type) const;
};
VALIDATE_SIZE(CTaskComplexEnterBoatAsDriver, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexEnterBoatAsDriver, m_pTargetVehicle,
                0x18);
#pragma GCC diagnostic pop
