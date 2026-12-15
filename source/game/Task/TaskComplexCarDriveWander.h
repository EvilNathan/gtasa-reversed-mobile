#pragma once

#include "../../core/Types.h"
#include "TaskComplexCarDrive.h" // CTaskComplexCarDrive,
                                 // CTaskComplex (via
                                 // TaskComplexFollowNodeRoute.h),
                                 // CTask/CTaskSimple (via
                                 // TaskAttack.h)

// CTaskComplexCarDriveWander — original in Task/TaskCar.cpp
// (DWARF decl Task/TaskCar.h:1512, size 0x38, public base
// CTaskComplexCarDrive, no members of its own). All 11 ledger
// symbols reimplemented in TaskComplexCarDriveWander.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 711. Vtable (0x836708, relocations TERAMATI):
// slots 10-12 and 15 stay the CTaskComplexCarDrive
// CreateNextSubTask/CreateFirstSubTask/ControlSubTask/Drive
// bodies; this class overrides only the dtor (slot 0/1,
// D1/D2 ICF-shared with the CarDrive dtor at 0x6066BC),
// Clone (2), GetTaskType (5), Serialize (8), SetUpCar (13)
// and CreateSubTaskCannotGetInCar (14, which falls back to
// the on-foot wander task for the ped type). The ctor is
// the CarDrive ctor with desiredCarModel -1 (inlined in the
// original, TERAMATI): parameter names drivingStyle /
// cruiseSpeed are INFERENSI from the fields they land in
// (0x28 / 0x20) and from the call sites (vehicle, 0, speed).
//
// Quirks kept (TERAMATI): Clone() does not copy m_bAsDriver
// or m_iDesiredCarModel (the ctor resets them to true / -1)
// and leaves m_orig* uninitialised; Serialize() saves
// type, pool ref, m_iDrivingStyle, m_fCruiseSpeed (in that
// order) and calls GettPoolVehicleRef even for a null
// vehicle (that helper returns -1 for null, TERAMATI at
// 0x575CD8); CreateTask() loads the same three values but
// constructs with (vehicle, drivingStyle,
// (float)drivingStyle) — the loaded cruise-speed value is
// read from the stream and then ignored, so a loaded task
// cruises at its driving style as a float; SetUpCar() is
// const but writes through the const this and dereferences
// m_pVehicle without a null check, truncates the cruise
// speed through int32 into a byte (negative speeds wrap),
// and still saves m_orig*/sets m_bIsCarSetUp/updates the
// engine flag and last-setup time when
// CCarCtrl::bCarIsBeingCreated skips the road-system join.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Do not include TaskManager.h in the same TU as this
//   header (CTaskComplex comes from
//   TaskComplexFollowNodeRoute.h via TaskComplexCarDrive.h).
// - Core/GangWars.cpp and Vehicles/CarCtrl.cpp carry local
//   stand-ins deriving from CTask with only this ctor;
//   Events/EventHandler.cpp, Task/TaskCarUtils.cpp and
//   Task/TaskComplexMedicTreatInjuredPed.cpp reach the ctor
//   through asm labels, Task/Task.cpp reaches CreateTask
//   the same way, and Task/TaskSimpleCarDrive.cpp
//   inline-constructs this class from a weak reference to
//   its vtable. Switch them to this header at dedupe.
//   tests/collision_stubs.cpp has weak stubs of the ctor
//   and CreateTask that the real definitions supersede.
// - CPed/CVehicle are forward-declared only; the .cpp
//   reaches vehicle fields by raw offset (each offset
//   noted) and other externals via asm labels with the
//   original mangled names.

class CTaskComplexCarDriveWander
    : public CTaskComplexCarDrive {
public:
    CTaskComplexCarDriveWander(CVehicle* vehicle,
                               int32 drivingStyle,
                               float cruiseSpeed);
    // 0x6070E8 (C1/C2)
    ~CTaskComplexCarDriveWander() override;
    // 0x6066BC (D1/D2, ICF-shared with the CarDrive dtor),
    // D0 0x607170

    CTask* Clone() const override;      // 0x60BDC8
    int32 GetTaskType() const override; // 0x60BE58, returns 711
    // Public in the original (DWARF), unlike the protected
    // base slot. Falls back to the on-foot wander task.
    CTask* CreateSubTaskCannotGetInCar(CPed* ped) const
        override;                       // 0x6072B4, slot 14
    void Serialize() override;          // 0x60BE60

    static CTask* CreateTask(); // 0x5876FC

private:
    // No DWARF accessibility (private in the original,
    // INFERENSI); reached only through vtable slot 13.
    // Saves the vehicle's driving-mode/mission/cruise bytes
    // into the m_orig* fields, joins the car with the road
    // system (unless a car is being created), sets mission
    // 1, the cruise byte/actual speed and the driving mode,
    // then sets the engine-on flag unless the engine is
    // broken and stamps the last-setup time. Const in the
    // original; writes through the const this, no null
    // check on m_pVehicle.
    void SetUpCar() const override; // 0x6071E8, slot 13
};
VALIDATE_SIZE(CTaskComplexCarDriveWander, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
// Inherited CTaskComplexCarDrive layout (no own members).
VALIDATE_OFFSET(CTaskComplexCarDriveWander, m_pVehicle, 0x18);
VALIDATE_OFFSET(CTaskComplexCarDriveWander, m_fCruiseSpeed,
                0x20);
VALIDATE_OFFSET(CTaskComplexCarDriveWander,
                m_iDesiredCarModel, 0x24);
VALIDATE_OFFSET(CTaskComplexCarDriveWander, m_iDrivingStyle,
                0x28);
VALIDATE_OFFSET(CTaskComplexCarDriveWander, m_bAsDriver, 0x2C);
VALIDATE_OFFSET(CTaskComplexCarDriveWander, m_origDrivingMode,
                0x2D);
VALIDATE_OFFSET(CTaskComplexCarDriveWander, m_origMission,
                0x2E);
VALIDATE_OFFSET(CTaskComplexCarDriveWander, m_origCruiseSpeed,
                0x2F);
VALIDATE_OFFSET(CTaskComplexCarDriveWander, m_bIsCarSetUp,
                0x30);
#pragma GCC diagnostic pop
