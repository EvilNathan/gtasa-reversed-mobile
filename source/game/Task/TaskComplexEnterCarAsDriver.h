#pragma once

#include "../../core/Types.h"
#include "TaskComplexEnterCar.h" // CTaskComplexEnterCar (0x70)

// CTaskComplexEnterCarAsDriver — original in
// Task/TaskCar.cpp (DWARF decl Task/TaskCar.h:285, size
// 0x70, public base CTaskComplexEnterCar, no new members;
// ctor :289, dtor :290, Clone :292, GetTaskType :299,
// Serialize :305, CreateTask :309). All 8 ledger symbols
// (6 bodies; C1/C2 share 0x6007E0, D1/D2 share 0x5FD860)
// reimplemented in TaskComplexEnterCarAsDriver.cpp from
// the arm64 disassembly at 0x5FD860, 0x6007E0..0x600898
// and 0x609CB8..0x609E84 of the locked target build
// (libGTASA.so SHA-256 12527bfd..., verified before
// starting). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/
// DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 701. The ctor is EnterCar(vehicle, true,
// false, false, false) inlined: flag byte low nibble
// becomes 0x1 (asDriver only), m_iMoveState 6,
// m_fCruiseSpeed -1, door/seat/dragged-time 0, utility
// and dragged ped null; the top flag nibble,
// m_vTargetDoorPos and m_iEnterCarStartTime stay
// uninitialised (quirk, TERAMATI, via the base ctor).
// MakeAbortable/CreateNextSubTask/CreateFirstSubTask/
// ControlSubTask/CreateNextSubTask_AfterSimpleCarAlign
// are inherited from CTaskComplexEnterCar (TERAMATI:
// no ledger symbols, vtable slots point at the base).
// Clone copies vehicle and m_iMoveState only; everything
// else resets to ctor defaults (TERAMATI). Serialize
// saves only the task type and the vehicle pool ref
// (-1 when null). DWARF declares a static CreateTask
// (:309) but it has no out-of-line symbol in the
// ledger/binary (TERAMATI), so it is not defined here;
// the load path (vehicle ref, then ctor) appears
// inlined into CTask::CreateTask case 701 (INFERENSI
// from the reversed Task.cpp), and its exact original
// body is BELUM TERBUKTI here.
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTaskComplexEnterCar comes from
//   TaskComplexEnterCar.h; CTaskComplex/CTask from
//   TaskComplexFollowNodeRoute.h / TaskAttack.h via it.
//   Do not include TaskManager.h in the same TU
//   (duplicate CTaskComplex).
// - TaskComplexEnterCarAsDriverTimed.cpp,
//   TaskComplexEnterAnyCarAsDriver.cpp,
//   TaskComplexStealCar.cpp and TaskComplexCarDrive.cpp
//   still inline-construct this class (weak vtable
//   extern + raw writes); EventHandler.cpp,
//   TaskComplexMedicTreatInjuredPed.cpp,
//   TaskComplexGoToPointAnyMeans.cpp,
//   TaskComplexKillCriminal.cpp, TaskComplexRoadRage.cpp,
//   TaskComplexCopInCar.cpp, Task.cpp and the local
//   stand-ins in Train.h/PlayerInfo.cpp/CarAI.cpp reach
//   the ctor through asm-label declarations. Those
//   resolve to the definitions here; switch them to
//   this header at dedupe.
// - CVehicle is forward-declared only (via the base
//   header); the .cpp reaches externals via asm labels
//   with the original mangled names.

class CTaskComplexEnterCarAsDriver
    : public CTaskComplexEnterCar {
public:
    CTaskComplexEnterCarAsDriver(
        CVehicle* vehicle); // 0x6007E0 (C1/C2)
    // Identical to the base dtor in the original (D1/D2
    // folded onto 0x5FD860); D0 then frees via
    // CTask::operator delete (TERAMATI).
    ~CTaskComplexEnterCarAsDriver() override;
    // 0x5FD860 (D1/D2) / D0 0x600874

    CTask* Clone() const override;      // 0x609CB8
    int32 GetTaskType() const override; // 0x609D6C, 701
    void Serialize() override;          // 0x609D74
};
VALIDATE_SIZE(CTaskComplexEnterCarAsDriver, 0x70);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexEnterCarAsDriver,
                m_pTargetVehicle, 0x18);
VALIDATE_OFFSET(CTaskComplexEnterCarAsDriver, m_iTargetDoor,
                0x24);
VALIDATE_OFFSET(CTaskComplexEnterCarAsDriver, m_iTargetSeat,
                0x2C);
VALIDATE_OFFSET(CTaskComplexEnterCarAsDriver, m_iMoveState,
                0x34);
VALIDATE_OFFSET(CTaskComplexEnterCarAsDriver,
                m_pTaskUtilityLineUpPedWithCar, 0x48);
VALIDATE_OFFSET(CTaskComplexEnterCarAsDriver, m_pDraggedPed,
                0x58);
VALIDATE_OFFSET(CTaskComplexEnterCarAsDriver, m_fCruiseSpeed,
                0x64);
VALIDATE_OFFSET(CTaskComplexEnterCarAsDriver,
                m_iEnterCarStartTime, 0x68);
#pragma GCC diagnostic pop
