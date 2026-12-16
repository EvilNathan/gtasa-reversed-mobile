#pragma once

#include "../../core/Types.h"
#include "TaskComplexEnterCar.h" // CTaskComplexEnterCar (0x70)

// CTaskComplexOpenDriverDoor — original in Task/TaskCar.cpp
// (DWARF decl Task/TaskCar.h:365, size 0x70, public base
// CTaskComplexEnterCar, no new members — TERAMATI from
// DWARF size + vtable relocations). All 8 ledger symbols
// reimplemented in TaskComplexOpenDriverDoor.cpp from the
// arm64 disassembly at 0x5FD860 (D1/D2, folded with the
// base dtor), 0x600964..0x600A24 (C1/C2, D0) and
// 0x60A0CC..0x60A2A0 (Clone/GetTaskType/Serialize) of the
// locked target build (libGTASA.so SHA-256 12527bfd...,
// verified before starting). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 722. The ctor is EnterCar(vehicle, true, true,
// false, false) inlined (asDriver + quitAfterOpeningDoor)
// plus m_iTargetSeat = 10 stored after the vehicle
// reference is registered (TERAMATI). MakeAbortable/
// CreateNextSubTask/CreateFirstSubTask/ControlSubTask/
// CreateNextSubTask_AfterSimpleCarAlign are inherited from
// CTaskComplexEnterCar (vtable slots TERAMATI); there is
// no CreateTask symbol for this class. Clone copies only
// the vehicle and m_iMoveState; seat/flags/door/time/
// cruise speed reset to ctor defaults (TERAMATI).
// Serialize saves task type and the vehicle pool ref
// (-1 when null) only — no seat/flags (TERAMATI).
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTaskComplexEnterCar comes from TaskComplexEnterCar.h;
//   CTaskComplex/CTask from TaskComplexFollowNodeRoute.h /
//   TaskAttack.h via it. Do not include TaskManager.h in
//   the same TU (duplicate CTaskComplex).
// - TaskComplexArrestPed.cpp and Task.cpp reach the ctor
//   through local asm-label stand-ins, and
//   tests/collision_stubs.cpp has a weak stub for it;
//   those resolve to the definition here.
// - CVehicle is forward-declared only (via the base
//   header); the .cpp reaches externals via asm labels
//   with the original mangled names.

class CTaskComplexOpenDriverDoor
    : public CTaskComplexEnterCar {
public:
    // asDriver/quitAfterOpeningDoor set, m_iTargetSeat 10,
    // m_iMoveState 6, m_fCruiseSpeed -1; the top nibble of
    // the flag byte, m_vTargetDoorPos and
    // m_iEnterCarStartTime stay uninitialised (quirk,
    // TERAMATI, via the base ctor).
    explicit CTaskComplexOpenDriverDoor(CVehicle* vehicle);
    // 0x600964 (C1/C2)
    // Identical to the base dtor in the original (D1/D2
    // folded onto 0x5FD860); D0 then frees via
    // CTask::operator delete (TERAMATI).
    ~CTaskComplexOpenDriverDoor() override;
    // 0x5FD860 (D1/D2) / D0 0x600A00

    CTask* Clone() const override;      // 0x60A0CC
    int32 GetTaskType() const override; // 0x60A188, 722
    void Serialize() override;          // 0x60A190
};
VALIDATE_SIZE(CTaskComplexOpenDriverDoor, 0x70);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexOpenDriverDoor,
                m_pTargetVehicle, 0x18);
VALIDATE_OFFSET(CTaskComplexOpenDriverDoor, m_iTargetSeat,
                0x2C);
VALIDATE_OFFSET(CTaskComplexOpenDriverDoor, m_iMoveState,
                0x34);
#pragma GCC diagnostic pop
