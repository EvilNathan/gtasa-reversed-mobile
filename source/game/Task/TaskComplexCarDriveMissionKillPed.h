#pragma once

#include "../../core/Types.h"
#include "TaskComplexCarDriveMission.h" // CTaskComplexCarDriveMission,
                                        // CTaskComplexCarDrive,
                                        // CTaskComplex (via
                                        // TaskComplexFollowNodeRoute.h),
                                        // CTask/CTaskSimple (via
                                        // TaskAttack.h)

// CTaskComplexCarDriveMissionKillPed — original in
// Task/TaskCar.h (DWARF decl TaskCar.h:1635, size 0x48,
// public base CTaskComplexCarDriveMission, no members of its
// own). All 5 ledger symbols reimplemented in
// TaskComplexCarDriveMissionKillPed.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Task type 729 (0x2D9). The ctor
// C2EP8CVehicleP7CEntity (TaskCar.h:1639, DWARF
// DW_INL_inlined) and the dtor were inline in the original
// header (TERAMATI: no C1/C2/D1/D2 symbol in the locked
// build, only the weak D0 0x45A7F8; vtable slot 0 is
// CTaskComplexCarDriveMission::~CTaskComplexCarDriveMission
// D2 and slot 1 the own D0, which calls that D2 then
// CTask::operator delete); both are inline here too. The
// ctor is the Mission ctor with the caller's vehicle and
// target entity, mission 54 (0x36), driving style 3 and
// cruise speed 40.0f (float constant at 0x7390B4, TERAMATI
// from the inlined call sites in Clone/CreateTask).
// Clone (0x45A81C), GetTaskType (0x45A874) and Serialize
// (0x45A87C) are weak symbols in the locked build (header
// bodies originally, INFERENSI) and are defined weak in
// the .cpp; CreateTask (0x58831C) is weak there too.
//
// Vtable _ZTV34CTaskComplexCarDriveMissionKillPed @
// 0x82ECD8 (address point +0x10), 16 slots TERAMATI from
// relocations: 0 Mission D2, 1 own D0, 2 Clone,
// 3 CTaskComplex::GetSubTask, 4 CTaskComplex::IsSimpleTask,
// 5 GetTaskType, 6 CTask::StopTimer,
// 7 CTaskComplex::MakeAbortable, 8 Serialize,
// 9 CTaskComplex::SetSubTask,
// 10 CTaskComplexCarDrive::CreateNextSubTask,
// 11 CTaskComplexCarDrive::CreateFirstSubTask,
// 12 CTaskComplexCarDrive::ControlSubTask,
// 13 CTaskComplexCarDriveMission::SetUpCar,
// 14 CTaskComplexCarDrive::CreateSubTaskCannotGetInCar,
// 15 CTaskComplexCarDrive::Drive. So this class overrides
// only Clone/GetTaskType/Serialize (plus the inline dtor);
// driving itself is entirely the CarDrive/Mission bodies,
// with the Mission SetUpCar storing m_pTargetEntity into
// the autopilot slot.
//
// Quirks kept (TERAMATI): Clone() copies only m_pVehicle
// and m_pTargetEntity — mission, driving style, cruise
// speed, m_iDesiredCarModel, m_bAsDriver and m_bIsCarSetUp
// all reset through the ctor (54 / 3 / 40.0f / -1 / true /
// false) and m_orig*/padding stay uninitialised;
// Serialize() saves the (virtual) task type, the vehicle
// pool ref (-1 for a null vehicle WITHOUT calling
// GettPoolVehicleRef, unlike the Mission sibling), the
// target entity type (byte at target+0x5A, low 3 bits; 0
// when no target) and the target pool ref only for types
// 2 (vehicle), 3 (ped) and 4 (object) — any other type
// saves no ref at all, and mission/style/cruise are not
// saved — and reports a type mismatch against the
// hard-coded 729 via ClassSerializeError after saving the
// type (GetTaskType is called twice on the match path,
// three times on the mismatch path, and the mismatch path
// saves nothing more; the target type byte is re-read for
// the ref switch after the type is saved). CreateTask()
// mirrors that stream (vehicle ref, target type, target
// ref only for types 2/3/4, -1 = none) and constructs
// through the same fixed ctor arguments.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Do not include TaskManager.h in the same TU as this
//   header (CTaskComplex comes from
//   TaskComplexFollowNodeRoute.h via
//   TaskComplexCarDriveMission.h, CTask from TaskAttack.h);
//   do not redefine those bases.
// - Events/EventHandler.cpp inline-constructs this class
//   through the vtable symbol (MakeDriveMission) and
//   disagrees with the binary on the ctor fields: it passes
//   its style argument as the Mission mission, 2 as the
//   driving style and the float at vehicle+0xB4 as cruise
//   speed, where the inlined ctor fixes mission 54, style
//   3 and the 40.0f constant. Switch it to this header at
//   dedupe. Task/Task.cpp reaches CreateTask through an
//   asm label; switch it too. tests/collision_stubs.cpp
//   has weak stubs of CreateTask and the vtable that the
//   real definitions supersede.
// - CPed/CVehicle/CEntity/CObject are forward-declared
//   only (via TaskAttack.h); the .cpp reaches the target
//   type byte by raw offset and other externals via asm
//   labels with the original mangled names.

class CTaskComplexCarDriveMissionKillPed
    : public CTaskComplexCarDriveMission {
public:
    // Inline in the original (TaskCar.h:1639); no ctor
    // symbol in the locked build (TERAMATI). Fixed Mission
    // arguments: mission 54, driving style 3, cruise
    // speed 40.0f.
    CTaskComplexCarDriveMissionKillPed(CVehicle* vehicle,
                                       CEntity* targetEntity)
        : CTaskComplexCarDriveMission(vehicle, targetEntity,
                                      54, 3, 40.0f) {}
    // Inline in the original; only the weak D0 0x45A7F8 is
    // emitted (Mission D2, then CTask operator delete —
    // TERAMATI). Slot 0 stays the base D2.
    ~CTaskComplexCarDriveMissionKillPed() override {}

    CTask* Clone() const override;      // 0x45A81C (weak)
    int32 GetTaskType() const override; // 0x45A874 (weak), 729
    void Serialize() override;          // 0x45A87C (weak)

    static CTask* CreateTask(); // 0x58831C (weak)
};
VALIDATE_SIZE(CTaskComplexCarDriveMissionKillPed, 0x48);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
// Inherited CTaskComplexCarDriveMission/CarDrive layout; this
// class adds no members (DWARF, TERAMATI).
VALIDATE_OFFSET(CTaskComplexCarDriveMissionKillPed, m_pSubTask,
                0x10);
VALIDATE_OFFSET(CTaskComplexCarDriveMissionKillPed, m_pVehicle,
                0x18);
VALIDATE_OFFSET(CTaskComplexCarDriveMissionKillPed,
                m_fCruiseSpeed, 0x20);
VALIDATE_OFFSET(CTaskComplexCarDriveMissionKillPed,
                m_iDesiredCarModel, 0x24);
VALIDATE_OFFSET(CTaskComplexCarDriveMissionKillPed,
                m_iDrivingStyle, 0x28);
VALIDATE_OFFSET(CTaskComplexCarDriveMissionKillPed, m_bAsDriver,
                0x2C);
VALIDATE_OFFSET(CTaskComplexCarDriveMissionKillPed,
                m_origDrivingMode, 0x2D);
VALIDATE_OFFSET(CTaskComplexCarDriveMissionKillPed,
                m_origMission, 0x2E);
VALIDATE_OFFSET(CTaskComplexCarDriveMissionKillPed,
                m_origCruiseSpeed, 0x2F);
VALIDATE_OFFSET(CTaskComplexCarDriveMissionKillPed,
                m_bIsCarSetUp, 0x30);
VALIDATE_OFFSET(CTaskComplexCarDriveMissionKillPed,
                m_pTargetEntity, 0x38);
VALIDATE_OFFSET(CTaskComplexCarDriveMissionKillPed, m_iMission,
                0x40);
#pragma GCC diagnostic pop
