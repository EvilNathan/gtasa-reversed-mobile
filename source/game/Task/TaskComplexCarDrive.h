#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexCarDrive — original in Task/TaskCar.cpp (DWARF
// decl Task/TaskCar.h:1436, size 0x38). All 18 ledger symbols
// reimplemented in TaskComplexCarDrive.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Task type 725. It is the base of the car-drive mission
// tasks: it gets the ped into m_pVehicle (or any car when
// m_iDesiredCarModel >= 0 and no vehicle is set) and then
// hands over to the simple car-drive subtask (709). Subtask
// types handled here (names INFERENSI from the vtables the
// inline constructors install): 700 enter car as passenger,
// 701 enter car as driver, 709 simple car drive, 714 leave
// any car, 717 enter any car as driver, 832 create car and
// get in, 912 wander (CreateSubTask only), 918 (name BELUM
// TERBUKTI; ControlSubTask replaces it with 709).
//
// Quirks kept (TERAMATI): neither ctor initialises
// m_origDrivingMode/m_origMission/m_origCruiseSpeed or the
// tail padding; the one-arg ctor leaves m_fCruiseSpeed at
// 0.0f with m_iDesiredCarModel -1 (one 8-byte store);
// SetUpCar() is const but writes through the const this and
// dereferences m_pVehicle without a null check; the dtor
// restores the saved vehicle bytes only when m_bIsCarSetUp;
// Clone() resets m_bIsCarSetUp and re-reads m_bAsDriver over
// the ctor's true; Serialize() does not save m_bAsDriver, so
// a loaded task is always a driver; several paths assign
// m_pVehicle without cleaning up the old reference first.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h
//   (minimal DWARF layout there); do not include TaskManager.h
//   in the same TU. CPed/CVehicle are forward-declared only;
//   the .cpp reaches their fields by raw offset (each offset
//   noted) and other externals via asm labels with the
//   original mangled names. The inline-constructed subtasks
//   get their vtable pointers from weak extern references to
//   the original vtable symbols, so host tests link without
//   stubbing them.
// - TaskCarUtils.cpp reaches the one-arg ctor through an asm
//   label; switch it to this header at dedupe.

class CTaskComplexCarDrive : public CTaskComplex {
public:
    explicit CTaskComplexCarDrive(CVehicle* vehicle);
    // 0x606654 (C1/C2)
    ~CTaskComplexCarDrive() override; // 0x6066BC / D0 0x60672C

    CTask* Clone() const override;      // 0x60BB98
    int32 GetTaskType() const override; // 0x60BC20, returns 725
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x6067A4
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x606D10
    CTask* ControlSubTask(CPed* ped) override;     // 0x606F84
    void Serialize() override;                     // 0x60BC28

    static CTask* CreateTask(); // 0x5880A0

    // Declared in DWARF (TaskCar.h:1466) with no out-of-line
    // symbol in the locked build (inlined in the original,
    // INFERENSI); inline here so no extra symbol is emitted.
    void SetAsDriver(bool asDriver) { m_bAsDriver = asDriver; }

protected:
    CTaskComplexCarDrive(CVehicle* vehicle, float cruiseSpeed,
                         int32 desiredCarModel,
                         int32 drivingStyle); // 0x6065CC (C1/C2)
    CTask* CreateSubTask(int32 type, CPed* ped) const; // 0x606AA0
    // Saves the vehicle's driving-mode/mission/cruise bytes
    // into the m_orig* fields and sets m_bIsCarSetUp. Const
    // in the original; writes through the const this.
    virtual void SetUpCar() const; // 0x6070C0, vtable slot 13
    virtual CTask* CreateSubTaskCannotGetInCar(
        CPed* ped) const; // 0x6070B0, slot 14, returns nullptr
    virtual CTask* Drive(CPed* ped); // 0x6070B8, slot 15,
                                     // returns m_pSubTask

public: // protected in the original (DWARF)
    CVehicle* m_pVehicle;   // 0x18
    float m_fCruiseSpeed;   // 0x20
    int32 m_iDesiredCarModel; // 0x24, -1 = none
    int32 m_iDrivingStyle;  // 0x28
    bool m_bAsDriver;       // 0x2C
    int8 m_origDrivingMode; // 0x2D, uninitialised by the ctors
    int8 m_origMission;     // 0x2E, uninitialised by the ctors
    uint8 m_origCruiseSpeed; // 0x2F, uninitialised by the ctors
    bool m_bIsCarSetUp;     // 0x30
    uint8 m_pad31[7];       // 0x31, uninitialised
};
VALIDATE_SIZE(CTaskComplexCarDrive, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexCarDrive, m_pVehicle, 0x18);
VALIDATE_OFFSET(CTaskComplexCarDrive, m_fCruiseSpeed, 0x20);
VALIDATE_OFFSET(CTaskComplexCarDrive, m_iDesiredCarModel, 0x24);
VALIDATE_OFFSET(CTaskComplexCarDrive, m_iDrivingStyle, 0x28);
VALIDATE_OFFSET(CTaskComplexCarDrive, m_bAsDriver, 0x2C);
VALIDATE_OFFSET(CTaskComplexCarDrive, m_origDrivingMode, 0x2D);
VALIDATE_OFFSET(CTaskComplexCarDrive, m_origMission, 0x2E);
VALIDATE_OFFSET(CTaskComplexCarDrive, m_origCruiseSpeed, 0x2F);
VALIDATE_OFFSET(CTaskComplexCarDrive, m_bIsCarSetUp, 0x30);
#pragma GCC diagnostic pop
