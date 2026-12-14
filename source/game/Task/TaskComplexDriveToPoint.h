#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexDriveToPoint — original in Task/TaskCar.cpp
// (DWARF decl Task/TaskCar.h:1673, size 0x50). All 14 ledger
// symbols reimplemented in TaskComplexDriveToPoint.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 710. In the original this derives from
// CTaskComplexCarDrive (725) and overrides SetUpCar (vtable
// slot 13), CreateSubTaskCannotGetInCar (14) and Drive (15);
// slots 10-12 stay the CarDrive CreateNextSubTask /
// CreateFirstSubTask / ControlSubTask (vtable relocations
// TERAMATI at 0x836828). Drive() steers m_pVehicle to
// m_vTarget through CCarAI::GetCarToGoToCoors* (m_iMode
// 0 normal, 1 accurate, 2 straight line, 3 racing; any other
// mode does nothing) and sets m_bAchievedTarget + returns
// nullptr once the vehicle is within m_fTargetRadius, or
// within ms_fSlowDownDistance with the vehicle mission byte
// clear, or the target is blocked (IsTargetBlocked).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - This class does NOT derive from the repo
//   CTaskComplexCarDrive: that header's explicit m_pad31[7]
//   makes its non-virtual size 0x38, which would push
//   m_vTarget to 0x38 instead of the original 0x34 (the
//   original reuses the base tail padding). Instead the
//   CarDrive fields (0x18..0x30) are replicated below and
//   the class derives from CTaskComplex directly, with
//   CreateNextSubTask/CreateFirstSubTask/ControlSubTask
//   overridden only to delegate to the CarDrive bodies via
//   asm labels. Those three delegating symbols
//   (_ZN24CTaskComplexDriveToPoint17CreateNextSubTaskEP4CPed
//   and the CreateFirstSubTask/ControlSubTask analogues) do
//   not exist in the original; neither does the typeinfo
//   base match (CTaskComplex here, CTaskComplexCarDrive in
//   the original). Dedupe: drop m_pad31 from
//   TaskComplexCarDrive.h, derive from CTaskComplexCarDrive,
//   delete the replicated fields and the three delegating
//   overrides. Do not include TaskManager.h in the same TU
//   as this header (CTaskComplex comes from
//   TaskComplexFollowNodeRoute.h).
// - TaskComplexGoToPointAnyMeans.cpp and
//   TaskComplexMedicTreatInjuredPed.cpp reach the ctor
//   through asm labels; switch them to this header at
//   dedupe. tests/collision_stubs.cpp has a weak stub of
//   the ctor that the real definition supersedes.
// - CPed/CVehicle/CEntity are forward-declared only; the
//   .cpp reaches their fields by raw offset (each offset
//   noted) and other externals via asm labels with the
//   original mangled names.
//
// Quirks kept (TERAMATI): the ctor leaves m_orig* and the
// padding bytes uninitialised and always sets m_bAsDriver
// true; Clone() therefore resets m_bAsDriver,
// m_bIsCarSetUp and m_bAchievedTarget instead of copying
// them; Serialize() does not save m_bAsDriver or
// m_bAchievedTarget and calls GettPoolVehicleRef even for a
// null vehicle (that helper returns -1 for null); Drive(),
// SetUpCar() and the dtor dereference m_pVehicle without a
// null check in Drive/SetUpCar; Drive() never clears
// m_bAchievedTarget and returns nullptr (not m_pSubTask) on
// every achieved path.

class CEntity;

class CTaskComplexDriveToPoint : public CTaskComplex {
public:
    static const float ms_fSlowDownDistance;    // 0x75FB64, 3
    static const float ms_fBlockedTargetDistance; // 0x75FB68, 6

    CTaskComplexDriveToPoint(CVehicle* vehicle,
                             const CVector& target,
                             float cruiseSpeed, int32 mode,
                             int32 desiredCarModel,
                             float targetRadius,
                             int32 drivingStyle);
    // 0x6074F8 (C1/C2)
    ~CTaskComplexDriveToPoint() override;
    // 0x6066BC (D1/D2, ICF-shared with the CarDrive dtor),
    // D0 0x6075B0

    CTask* Clone() const override;      // 0x60C238
    int32 GetTaskType() const override; // 0x60C2F0, returns 710
    void Serialize() override;          // 0x60C2F8

    static CTask* CreateTask(); // 0x587574

    // Declared in DWARF (TaskCar.h:1708/1710) with no
    // out-of-line symbol in the locked build (inlined in
    // the original, INFERENSI); inline here so no extra
    // symbol is emitted.
    bool HasAchievedTarget() const { return m_bAchievedTarget; }
    void SetTarget(const CVector& target) { m_vTarget = target; }

    // Delegating overrides, see the integration note above;
    // the original vtable slots 10-12 point straight at the
    // CTaskComplexCarDrive bodies.
    CTask* CreateNextSubTask(CPed* ped) override;
    CTask* CreateFirstSubTask(CPed* ped) override;
    CTask* ControlSubTask(CPed* ped) override;

protected:
    // Saves the vehicle's driving-mode/mission/cruise bytes
    // into the m_orig* fields, then writes m_iDrivingStyle,
    // the cruise speed (when > 0) and the current time into
    // the vehicle. Const in the original; writes through
    // the const this, no null check on m_pVehicle.
    virtual void SetUpCar() const; // 0x607670, vtable slot 13
    // Go to the target on foot instead (move state 6).
    virtual CTask* CreateSubTaskCannotGetInCar(
        CPed* ped) const; // 0x607628, slot 14
    virtual CTask* Drive(CPed* ped); // 0x6076CC, slot 15

    bool IsTargetBlocked(CPed* ped) const; // 0x607898
    bool IsTargetBlocked(CPed* ped, CEntity** entities,
                         int32 count) const; // 0x607954

public: // protected in the original (DWARF)
    // CTaskComplexCarDrive fields, replicated (see above).
    CVehicle* m_pVehicle;     // 0x18
    float m_fCruiseSpeed;     // 0x20
    int32 m_iDesiredCarModel; // 0x24, -1 = none
    int32 m_iDrivingStyle;    // 0x28
    bool m_bAsDriver;         // 0x2C
    int8 m_origDrivingMode;   // 0x2D, uninitialised by the ctor
    int8 m_origMission;       // 0x2E, uninitialised by the ctor
    uint8 m_origCruiseSpeed;  // 0x2F, uninitialised by the ctor
    bool m_bIsCarSetUp;       // 0x30
    uint8 m_pad31[3];         // 0x31, uninitialised
    CVector m_vTarget;        // 0x34
    int32 m_iMode;            // 0x40
    float m_fTargetRadius;    // 0x44
    bool m_bAchievedTarget;   // 0x48
    uint8 m_pad49[7];         // 0x49, uninitialised
};
VALIDATE_SIZE(CTaskComplexDriveToPoint, 0x50);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexDriveToPoint, m_pVehicle, 0x18);
VALIDATE_OFFSET(CTaskComplexDriveToPoint, m_fCruiseSpeed, 0x20);
VALIDATE_OFFSET(CTaskComplexDriveToPoint, m_iDesiredCarModel,
                0x24);
VALIDATE_OFFSET(CTaskComplexDriveToPoint, m_iDrivingStyle, 0x28);
VALIDATE_OFFSET(CTaskComplexDriveToPoint, m_bAsDriver, 0x2C);
VALIDATE_OFFSET(CTaskComplexDriveToPoint, m_origDrivingMode,
                0x2D);
VALIDATE_OFFSET(CTaskComplexDriveToPoint, m_origMission, 0x2E);
VALIDATE_OFFSET(CTaskComplexDriveToPoint, m_origCruiseSpeed,
                0x2F);
VALIDATE_OFFSET(CTaskComplexDriveToPoint, m_bIsCarSetUp, 0x30);
VALIDATE_OFFSET(CTaskComplexDriveToPoint, m_vTarget, 0x34);
VALIDATE_OFFSET(CTaskComplexDriveToPoint, m_iMode, 0x40);
VALIDATE_OFFSET(CTaskComplexDriveToPoint, m_fTargetRadius, 0x44);
VALIDATE_OFFSET(CTaskComplexDriveToPoint, m_bAchievedTarget,
                0x48);
#pragma GCC diagnostic pop
