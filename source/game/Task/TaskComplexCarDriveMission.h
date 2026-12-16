#pragma once

#include "../../core/Types.h"
#include "TaskComplexCarDrive.h" // CTaskComplexCarDrive,
                                 // CTaskComplex (via
                                 // TaskComplexFollowNodeRoute.h),
                                 // CTask/CTaskSimple (via
                                 // TaskAttack.h)

// CTaskComplexCarDriveMission — original in Task/TaskCar.cpp
// (DWARF decl Task/TaskCar.h:1556, size 0x48, public base
// CTaskComplexCarDrive). All 10 ledger symbols reimplemented
// in TaskComplexCarDriveMission.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 724. Vtable (0x836798, relocations TERAMATI):
// slots 10-12 and 14-15 stay the CTaskComplexCarDrive
// CreateNextSubTask/CreateFirstSubTask/ControlSubTask/
// CreateSubTaskCannotGetInCar/Drive bodies; this class
// overrides only the dtor (slot 0/1), Clone (2),
// GetTaskType (5), Serialize (8) and SetUpCar (13). The
// ctor is the CarDrive ctor with desiredCarModel -1
// (inlined in the original, TERAMATI) plus the target
// entity and mission; parameter names mission /
// drivingStyle / cruiseSpeed are INFERENSI from the fields
// they land in (0x40 / 0x28 / 0x20).
//
// Quirks kept (TERAMATI): Clone() does not copy m_bAsDriver
// or m_iDesiredCarModel (the ctor resets them to true / -1)
// and leaves m_orig* and the tail padding uninitialised;
// Serialize() saves type, vehicle pool ref (calling
// GettPoolVehicleRef even for a null vehicle), the target
// entity type (byte at target+0x5A, low 3 bits; 0 when no
// target), the target pool ref only for types 2 (vehicle),
// 3 (ped) and 4 (object) — any other type saves no ref at
// all — and m_iMission; cruise speed, driving style and
// m_bAsDriver are not saved. CreateTask() mirrors that
// stream but constructs with drivingStyle 0 and cruise
// speed 10.0f, so a loaded task always drives at 10.
// SetUpCar() is const but writes through the const this
// and dereferences m_pVehicle without a null check; unlike
// the Wander sibling it always joins the car with the road
// system (no bCarIsBeingCreated check), truncates mission,
// cruise speed and driving style through bytes, stores
// m_pTargetEntity into the vehicle's autopilot target slot
// (+0x550, registering that reference) and stamps the
// last-setup time before the engine flag update.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Do not include TaskManager.h in the same TU as this
//   header (CTaskComplex comes from
//   TaskComplexFollowNodeRoute.h via TaskComplexCarDrive.h).
// - Events/EventHandler.cpp, Task/TaskComplexKillCriminal.cpp
//   and Task/TaskComplexFleeAnyMeans.cpp reach the ctor
//   through asm labels, Task/Task.cpp reaches CreateTask
//   the same way, and Task/TaskComplexCopInCar.cpp
//   inline-constructs this class. Switch them to this
//   header at dedupe. tests/collision_stubs.cpp has weak
//   stubs of the ctor and CreateTask that the real
//   definitions supersede.
// - CPed/CVehicle/CEntity are forward-declared only; the
//   .cpp reaches their fields by raw offset (each offset
//   noted) and other externals via asm labels with the
//   original mangled names.

class CTaskComplexCarDriveMission
    : public CTaskComplexCarDrive {
public:
    CTaskComplexCarDriveMission(CVehicle* vehicle,
                                CEntity* targetEntity,
                                int32 mission,
                                int32 drivingStyle,
                                float cruiseSpeed);
    // 0x6072BC (C1/C2)
    ~CTaskComplexCarDriveMission() override;
    // 0x6087D8 (D1/D2) / D0 0x607380

    CTask* Clone() const override;      // 0x60BF9C
    int32 GetTaskType() const override; // 0x60C054, 724
    void Serialize() override;          // 0x60C05C

    static CTask* CreateTask(); // 0x587ECC

protected:
    // Saves the vehicle's driving-mode/mission/cruise bytes
    // into the m_orig* fields, joins the car with the road
    // system, sets info status 3, mission, cruise
    // byte/actual speed and driving mode from this task,
    // stores the target entity in the autopilot target
    // slot, stamps the last-setup time, registers the
    // target reference there, then sets the engine-on flag
    // unless the engine is broken. Const in the original;
    // writes through the const this, no null check on
    // m_pVehicle.
    void SetUpCar() const override; // 0x607418, slot 13

public: // protected in the original (DWARF)
    CEntity* m_pTargetEntity; // 0x38
    int32 m_iMission;         // 0x40
    uint8 m_pad44[4];         // 0x44, uninitialised
};
VALIDATE_SIZE(CTaskComplexCarDriveMission, 0x48);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
// Inherited CTaskComplexCarDrive layout.
VALIDATE_OFFSET(CTaskComplexCarDriveMission, m_pVehicle, 0x18);
VALIDATE_OFFSET(CTaskComplexCarDriveMission, m_fCruiseSpeed,
                0x20);
VALIDATE_OFFSET(CTaskComplexCarDriveMission,
                m_iDesiredCarModel, 0x24);
VALIDATE_OFFSET(CTaskComplexCarDriveMission, m_iDrivingStyle,
                0x28);
VALIDATE_OFFSET(CTaskComplexCarDriveMission, m_bAsDriver, 0x2C);
VALIDATE_OFFSET(CTaskComplexCarDriveMission, m_origDrivingMode,
                0x2D);
VALIDATE_OFFSET(CTaskComplexCarDriveMission, m_origMission,
                0x2E);
VALIDATE_OFFSET(CTaskComplexCarDriveMission,
                m_origCruiseSpeed, 0x2F);
VALIDATE_OFFSET(CTaskComplexCarDriveMission, m_bIsCarSetUp,
                0x30);
VALIDATE_OFFSET(CTaskComplexCarDriveMission, m_pTargetEntity,
                0x38);
VALIDATE_OFFSET(CTaskComplexCarDriveMission, m_iMission, 0x40);
#pragma GCC diagnostic pop
