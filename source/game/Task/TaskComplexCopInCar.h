#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer

// CTaskComplexCopInCar — original in Task/TaskPolice.cpp
// (DWARF decl Task/TaskPolice.h:202, size 0x50). All 12
// ledger symbols reimplemented in TaskComplexCopInCar.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from
// the binary/DWARF) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Task type 1106. A cop ped riding in a police car with an
// optional colleague, chasing m_pTargetPed. Subtask types
// created here: 203 stand still, 700 enter car as
// passenger, 701 enter car as driver, 704 leave car, 709
// car drive, 724 car drive mission, 912 wander cop
// (inline-constructed), 1103 police pursuit
// (inline-constructed). CreateNextSubTask/ControlSubTask
// finish (nullptr) when the target is gone or its state
// word at +0x54C is 55. GetTargetPed/GetCopVehicle/
// SetArrivedAtDestination (DWARF :223-:225) have no
// out-of-line symbol in the target (not in the ledger), so
// they are inline here; their bodies are INFERENSI (plain
// getter / set m_bArrivedAtDestination).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CTaskTimer come from
//   TaskComplexFollowNodeRoute.h (the identical copy in
//   TaskManager.h must not be included in the same TU).
// - Vehicles/CarAI.cpp carries a local stand-in class of
//   the same name and tests/collision_stubs.cpp a
//   weak-inert ctor stub; replace/drop them when this
//   file is linked in.
// - CPed/CVehicle/CEvent are forward-declared only (via
//   TaskAttack.h); the .cpp reaches their fields by raw
//   offset (each offset noted) and other externals via asm
//   labels with the original mangled names. The inline
//   WanderCop/PolicePursuit subtasks get their vtable
//   pointers from weak extern references to the original
//   vtable symbols, so host tests link without stubbing
//   them.

class CTaskComplexCopInCar : public CTaskComplex {
public:
    // Registers each non-null entity as a reference, in
    // vehicle/colleague/target order, reloading the next
    // member after each call (TERAMATI). Only the
    // m_bIsDriver and m_bFirstTimeStoppedVehicle flag bits
    // are written (the latter set); the other flag bits
    // keep whatever the allocation contained (quirk).
    CTaskComplexCopInCar(CVehicle* copVehicle,
                         CPed* colleague, CPed* targetPed,
                         bool isDriver);
    // 0x65CAD8 (C1/C2)
    ~CTaskComplexCopInCar() override;
    // 0x65CBB4 (D1/D2) / D0 0x65CC14

    CTask* Clone() const override;      // 0x65DB9C
    int32 GetTaskType() const override; // 0x65DC70, 1106
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override;
    // 0x65CC7C
    CTask* CreateNextSubTask(CPed* ped) override;
    // 0x65D068
    CTask* CreateFirstSubTask(CPed* ped) override;
    // 0x65CD50
    CTask* ControlSubTask(CPed* ped) override; // 0x65D36C

    CPed* GetTargetPed() { return m_pTargetPed; }
    CVehicle* GetCopVehicle() { return m_pCopVehicle; }
    void SetArrivedAtDestination() {
        m_bArrivedAtDestination = 1;
    }

public: // protected/private in the original (BELUM TERBUKTI)
    CVehicle* m_pCopVehicle; // 0x18
    CPed* m_pColleague;      // 0x20
    CPed* m_pTargetPed;      // 0x28
    CTaskTimer m_DriverGetOutTimer;       // 0x30
    CTaskTimer m_NextPursuitAttemptTimer; // 0x3C
    uint8 m_bIsDriver : 1;                // 0x48 bit0
    uint8 m_bArrivedAtDestination : 1;    // bit1
    uint8 m_bFirstTimeStoppedVehicle : 1; // bit2
    uint8 m_bTargetInVehicleAtDriveMissionStart : 1; // bit3

    // Only 203/700/701/704/709/724/912/1103 are built;
    // anything else is nullptr.
    CTask* CreateSubTask(int32 type,
                         CPed* ped) const; // 0x65CDB0
};
VALIDATE_SIZE(CTaskComplexCopInCar, 0x50);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexCopInCar, m_pCopVehicle, 0x18);
VALIDATE_OFFSET(CTaskComplexCopInCar, m_pColleague, 0x20);
VALIDATE_OFFSET(CTaskComplexCopInCar, m_pTargetPed, 0x28);
VALIDATE_OFFSET(CTaskComplexCopInCar, m_DriverGetOutTimer,
                0x30);
VALIDATE_OFFSET(CTaskComplexCopInCar,
                m_NextPursuitAttemptTimer, 0x3C);
#pragma GCC diagnostic pop
