#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTask

// CTaskComplexDriveFireTruck — original in
// Task/TaskEmergencyServices.cpp (DWARF decl
// Task/TaskEmergencyServices.h:298, size 0x38). All 11 ledger
// symbols reimplemented in TaskComplexDriveFireTruck.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 107. The driver (m_bIsDriver) drives the fire
// truck to the nearest fire (CTaskComplexDriveToPoint, type
// 710, cruise 30, mode 0, desired model -1, target radius
// 25, driving style 2), then works the water cannon
// (CTaskComplexUseWaterCannon, type 109); with no fire it
// wanders (CTaskComplexCarDriveWander, type 711, style 0,
// cruise 10). A non-driver just sits in the car
// (CTaskSimpleCarDrive, type 709, no line-up utility,
// driveAnyCar false). CreateFirstSubTask/ControlSubTask end
// (via CreateSubTask(1302) == nullptr, or a fresh
// CreateFirstSubTask) when the ped is not in a vehicle.
// Nearest-fire searches pass ignoreExtinguishing=true,
// ignoreScript=true (parameter names INFERENSI from
// CFireManager, see Core/FireManager.h).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CTask come from
//   TaskComplexFollowNodeRoute.h (which also defines
//   CTaskTimer/CPointRoute); do not include TaskManager.h
//   or another header defining them in one TU.
// - CPed/CVehicle/CFire are forward-declared only here; the
//   .cpp reaches ped/vehicle/fire fields by raw offset
//   (each offset noted) and other externals via asm labels
//   with the original mangled names. The 109 subtask is
//   inline-constructed exactly as in the original (base
//   ctor + weak reference to its vtable + m_pFire store),
//   so no UseWaterCannon header is needed.
// - tests/collision_stubs.cpp has a weak stub of the ctor
//   that the real definition supersedes.
// - No Serialize override (vtable slot 8 stays
//   CTask::Serialize, TERAMATI) and no CreateTask in DWARF.

class CPed;
class CVehicle;
class CFire;

class CTaskComplexDriveFireTruck : public CTaskComplex {
public:
    // Parameter names INFERENSI from the members they land
    // in; the bool is const in DWARF.
    CTaskComplexDriveFireTruck(CVehicle* vehicle,
                               CPed* colleague,
                               const bool isDriver);
    // 0x6238EC (C1/C2)
    ~CTaskComplexDriveFireTruck() override;
    // 0x623980 (D1/D2), D0 0x6239D0

    CTask* Clone() const override;      // 0x624D4C, weak
    int32 GetTaskType() const override; // 0x624DE0, 107, weak
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x623A28
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x623BB0
    CTask* ControlSubTask(CPed* ped) override;     // 0x623C34

    // Private in the original (DWARF: no accessibility
    // attribute); public here so host tests can call it.
    // Non-virtual, const; ped is unused (TERAMATI). Builds
    // 109/709/710/711, nullptr for anything else (incl.
    // 1302, the finished marker CreateFirstSubTask uses).
    CTask* CreateSubTask(const int32 type, CPed* ped) const;
    // 0x623AC8

public: // private in the original (DWARF)
    CVehicle* m_pVehicle;   // 0x18
    bool m_bIsDriver;       // 0x20
    uint8 m_pad21[7];       // 0x21, uninitialised by the ctor
    CPed* m_pColleague;     // 0x28
    CFire* m_pNearestFire;  // 0x30
};
VALIDATE_SIZE(CTaskComplexDriveFireTruck, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexDriveFireTruck, m_pVehicle, 0x18);
VALIDATE_OFFSET(CTaskComplexDriveFireTruck, m_bIsDriver, 0x20);
VALIDATE_OFFSET(CTaskComplexDriveFireTruck, m_pColleague, 0x28);
VALIDATE_OFFSET(CTaskComplexDriveFireTruck, m_pNearestFire,
                0x30);
#pragma GCC diagnostic pop
