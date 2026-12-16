#pragma once

#include "../../core/Types.h"
#include "TaskComplexCarDriveMission.h" // CTaskComplexCarDriveMission,
                                        // CTaskComplexCarDrive,
                                        // CTaskComplex (via
                                        // TaskComplexFollowNodeRoute.h),
                                        // CTask/CTaskSimple (via
                                        // TaskAttack.h)

// CTaskComplexCarDriveMissionFleeScene — original in
// Task/TaskCar.h (DWARF decl TaskCar.h:1600, size 0x48,
// public base CTaskComplexCarDriveMission, no members of its
// own). All 5 ledger symbols reimplemented in
// TaskComplexCarDriveMissionFleeScene.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Task type 726 (0x2D6). The ctor (TaskCar.h:1604) and dtor
// (TaskCar.h:1608) were inline in the original header
// (TERAMATI: no C1/C2/D1/D2 symbol in the locked build, only
// the weak D0 0x45A42C; vtable slot 0 is
// CTaskComplexCarDriveMission::~CTaskComplexCarDriveMission
// D2 and slot 1 the own D0, which calls that D2 then
// CTask::operator delete); both are inline here too. The
// ctor is the Mission ctor with target nullptr, mission 1,
// driving style 2 and cruise speed 40.0f (TERAMATI from the
// inlined call sites in Clone/CreateTask and in
// CEventHandler/CTaskComplexStealCar). Clone (0x45A450),
// GetTaskType (0x45A4A8) and Serialize (0x45A4B0) are weak
// symbols in the locked build (header bodies originally,
// INFERENSI) and are defined weak in the .cpp; CreateTask
// (0x5881B4) is weak there too.
//
// Vtable _ZTV36CTaskComplexCarDriveMissionFleeScene @
// 0x82EB58 (address point +0x10), 16 slots TERAMATI from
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
// with the Mission SetUpCar storing the (always null here,
// unless mutated) target entity into the autopilot slot.
//
// Quirks kept (TERAMATI): Clone() copies only m_pVehicle —
// target, mission, driving style, cruise speed,
// m_iDesiredCarModel, m_bAsDriver and m_bIsCarSetUp all
// reset through the ctor (nullptr / 1 / 2 / 40.0f / -1 /
// true / false) and m_orig*/padding stay uninitialised;
// Serialize() saves only the (virtual) task type and the
// vehicle pool ref — unlike the Mission sibling it saves
// -1 for a null vehicle WITHOUT calling GettPoolVehicleRef,
// and saves no target/mission/style/cruise at all — and
// reports a type mismatch against the hard-coded 726 via
// ClassSerializeError after saving the type (GetTaskType is
// called twice on the match path, three times on the
// mismatch path, and the mismatch path saves no vehicle
// ref); CreateTask() mirrors that stream (vehicle ref
// only, -1 = no vehicle) and constructs through the same
// fixed ctor arguments.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Do not include TaskManager.h in the same TU as this
//   header (CTaskComplex comes from
//   TaskComplexFollowNodeRoute.h via
//   TaskComplexCarDriveMission.h, CTask from TaskAttack.h);
//   do not redefine those bases.
// - Events/EventHandler.cpp and Task/TaskComplexStealCar.cpp
//   inline-construct this class through the vtable symbol,
//   and both disagree with the binary on the ctor fields:
//   EventHandler passes the float at vehicle+0xB4 as cruise
//   speed where the inlined ctor loads the 40.0f constant
//   (0x7390B4), and StealCar writes 0 at +0x24 where the
//   fully inlined ctor stores m_iDesiredCarModel -1 (the
//   8-byte store at +0x20 is cruise 40.0f / desired -1).
//   Switch both to this header at dedupe. Task/Task.cpp
//   reaches CreateTask through an asm label; switch it too.
//   tests/collision_stubs.cpp has weak stubs of CreateTask
//   and the vtable that the real definitions supersede.
// - CPed/CVehicle/CEntity are forward-declared only (via
//   TaskAttack.h); the .cpp needs no field access of its
//   own and reaches externals via asm labels with the
//   original mangled names.

class CTaskComplexCarDriveMissionFleeScene
    : public CTaskComplexCarDriveMission {
public:
    // Inline in the original (TaskCar.h:1604); no ctor
    // symbol in the locked build (TERAMATI). Fixed Mission
    // arguments: no target, mission 1, driving style 2,
    // cruise speed 40.0f.
    explicit CTaskComplexCarDriveMissionFleeScene(
        CVehicle* vehicle)
        : CTaskComplexCarDriveMission(vehicle, nullptr, 1, 2,
                                      40.0f) {}
    // Inline in the original (TaskCar.h:1608); only the
    // weak D0 0x45A42C is emitted (Mission D2, then CTask
    // operator delete — TERAMATI). Slot 0 stays the base D2.
    ~CTaskComplexCarDriveMissionFleeScene() override {}

    CTask* Clone() const override;      // 0x45A450 (weak)
    int32 GetTaskType() const override; // 0x45A4A8 (weak), 726
    void Serialize() override;          // 0x45A4B0 (weak)

    static CTask* CreateTask(); // 0x5881B4 (weak)
};
VALIDATE_SIZE(CTaskComplexCarDriveMissionFleeScene, 0x48);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
// Inherited CTaskComplexCarDriveMission/CarDrive layout; this
// class adds no members (DWARF, TERAMATI).
VALIDATE_OFFSET(CTaskComplexCarDriveMissionFleeScene, m_pSubTask,
                0x10);
VALIDATE_OFFSET(CTaskComplexCarDriveMissionFleeScene, m_pVehicle,
                0x18);
VALIDATE_OFFSET(CTaskComplexCarDriveMissionFleeScene,
                m_fCruiseSpeed, 0x20);
VALIDATE_OFFSET(CTaskComplexCarDriveMissionFleeScene,
                m_iDesiredCarModel, 0x24);
VALIDATE_OFFSET(CTaskComplexCarDriveMissionFleeScene,
                m_iDrivingStyle, 0x28);
VALIDATE_OFFSET(CTaskComplexCarDriveMissionFleeScene, m_bAsDriver,
                0x2C);
VALIDATE_OFFSET(CTaskComplexCarDriveMissionFleeScene,
                m_origDrivingMode, 0x2D);
VALIDATE_OFFSET(CTaskComplexCarDriveMissionFleeScene, m_origMission,
                0x2E);
VALIDATE_OFFSET(CTaskComplexCarDriveMissionFleeScene,
                m_origCruiseSpeed, 0x2F);
VALIDATE_OFFSET(CTaskComplexCarDriveMissionFleeScene, m_bIsCarSetUp,
                0x30);
VALIDATE_OFFSET(CTaskComplexCarDriveMissionFleeScene,
                m_pTargetEntity, 0x38);
VALIDATE_OFFSET(CTaskComplexCarDriveMissionFleeScene, m_iMission,
                0x40);
#pragma GCC diagnostic pop
