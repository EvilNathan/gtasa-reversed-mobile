#pragma once

#include "../../core/Types.h"
#include "TaskComplexEnterCar.h" // CTaskComplexEnterCar (0x70)

// CTaskComplexEnterCarAsPassenger — original in
// Task/TaskCar.cpp (DWARF decl Task/TaskCar.h:322, size
// 0x70, public base CTaskComplexEnterCar, no new members).
// All 9 ledger symbols reimplemented in
// TaskComplexEnterCarAsPassenger.cpp from the arm64
// disassembly at 0x586E60 (CreateTask), 0x5FD860 (D1/D2,
// folded with the base dtor), 0x600898..0x600964
// (C1/C2, D0) and 0x609E84..0x60A0CC (Clone/GetTaskType/
// Serialize) of the locked target build (libGTASA.so
// SHA-256 12527bfd..., verified before starting). Status:
// reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Task type 700. The ctor is EnterCar(vehicle, false,
// false, false, carryOnAfterFallingOff) inlined plus
// m_iTargetSeat stored after the vehicle reference is
// registered (TERAMATI). MakeAbortable/CreateNextSubTask/
// CreateFirstSubTask/ControlSubTask/
// CreateNextSubTask_AfterSimpleCarAlign are inherited
// from CTaskComplexEnterCar. Clone copies vehicle, seat,
// carry flag and m_iMoveState only; door, dragged-ped
// time, cruise speed etc. reset to ctor defaults
// (TERAMATI). Serialize saves task type, vehicle pool
// ref (-1 when null), seat and the carry flag as a
// 0/1 byte; CreateTask reads them back in that order,
// any nonzero carry byte meaning true (TERAMATI).
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTaskComplexEnterCar comes from
//   TaskComplexEnterCar.h; CTaskComplex/CTask from
//   TaskComplexFollowNodeRoute.h / TaskAttack.h via it.
//   Do not include TaskManager.h in the same TU
//   (duplicate CTaskComplex).
// - TaskComplexEnterCarAsPassengerTimed.cpp still
//   inline-constructs this class (weak vtable extern);
//   EventHandler.cpp, TaskComplexMedicTreatInjuredPed.cpp,
//   TaskComplexProstituteSolicit.cpp,
//   TaskComplexKillCriminal.cpp,
//   TaskComplexFollowLeaderInFormation.cpp,
//   TaskComplexCopInCar.cpp, TaskComplexWaitForBus.cpp
//   and Train.cpp/PlayerInfo.cpp/CarDrive.cpp reach the
//   ctor/vtable through local asm-label stand-ins, and
//   Task.cpp does the same for CreateTask. Those resolve
//   to the definitions here.
// - CVehicle is forward-declared only (via the base
//   header); the .cpp reaches externals via asm labels
//   with the original mangled names.

class CTaskComplexEnterCarAsPassenger
    : public CTaskComplexEnterCar {
public:
    // asDriver/quit flags start clear, m_iMoveState 6,
    // m_fCruiseSpeed -1; the top nibble of the flag byte,
    // m_vTargetDoorPos and m_iEnterCarStartTime stay
    // uninitialised (quirk, TERAMATI, via the base ctor).
    CTaskComplexEnterCarAsPassenger(
        CVehicle* vehicle, int32 targetSeat,
        bool carryOnAfterFallingOff); // 0x600898 (C1/C2)
    // Identical to the base dtor in the original (D1/D2
    // folded onto 0x5FD860); D0 then frees via
    // CTask::operator delete (TERAMATI).
    ~CTaskComplexEnterCarAsPassenger() override;
    // 0x5FD860 (D1/D2) / D0 0x600940

    CTask* Clone() const override;      // 0x609E84
    int32 GetTaskType() const override; // 0x609F50, 700
    void Serialize() override;          // 0x609F58

    static CTask* CreateTask(); // 0x586E60
};
VALIDATE_SIZE(CTaskComplexEnterCarAsPassenger, 0x70);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexEnterCarAsPassenger,
                m_pTargetVehicle, 0x18);
VALIDATE_OFFSET(CTaskComplexEnterCarAsPassenger,
                m_iTargetSeat, 0x2C);
VALIDATE_OFFSET(CTaskComplexEnterCarAsPassenger,
                m_iMoveState, 0x34);
#pragma GCC diagnostic pop
