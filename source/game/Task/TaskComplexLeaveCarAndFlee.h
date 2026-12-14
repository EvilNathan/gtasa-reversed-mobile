#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexLeaveCarAndFlee — original in Task/TaskCar.cpp
// (DWARF decl Task/TaskCar.h:1163, size 0x38). All 13 ledger
// symbols reimplemented in TaskComplexLeaveCarAndFlee.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 706. Subtask types created/seen here: 704 leave
// car, 900 simple go to point, 910 smart flee point; any
// other type yields nullptr. CreateFirstSubTask picks 704
// when the ped flag bit at +0x584 (bit 8, in-vehicle
// INFERENSI) is set, else 910. CreateNextSubTask maps
// 704 -> 900 (only for the ped's vehicle kind 5 at +0x734,
// after recomputing m_vFleePoint from that vehicle; boat
// INFERENSI) or 910, 900 -> 910, and 910 -> installs a
// wander task in slot 4 of the ped's task manager and
// returns nullptr. The 910 flee point is the target
// vehicle's position when m_bWaitUntilCarHasSlowedDown is
// set, else m_vFleePoint. No MakeAbortable override in the
// original (DWARF): the CTaskComplex one is inherited.
//
// Quirks kept (TERAMATI): Clone resets
// m_bWaitUntilCarHasSlowedDown to 0 instead of copying it;
// the inline 704 subtask gets m_fDieAnimBlendDelta 4.0
// (the CTaskComplexLeaveCar ctor default is 0) and its
// sensible byte is the raw wait byte; the wait vehicle is
// dereferenced with no null check for the 910 point; the
// 704->900 path dereferences the vehicle matrix for its
// basis even when the matrix pointer is null.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h;
//   the identical copy in TaskManager.h must not be included
//   in the same TU.
// - CPed/CVehicle are forward-declared only; the .cpp
//   reaches their fields by raw offset (each offset noted)
//   and other externals via asm labels with the original
//   mangled names. CTaskComplexLeaveCar and
//   CTaskComplexSmartFleePoint subtasks use their reversed
//   headers; CTaskSimpleGoToPoint has none yet, so its ctor
//   and CTaskSimpleGoTo::ms_fTargetRadius are asm labels.
// - Events/EventHandler.cpp reaches this ctor through an
//   asm label and tests/collision_stubs.cpp carries a weak
//   inert stub of it; point them at this header / drop the
//   stub at dedupe. TaskComplexScreamInCarThenLeave.cpp
//   still builds this task inline with a weak vtable ref.

class CPed;
class CVehicle;

class CTaskComplexLeaveCarAndFlee : public CTaskComplex {
public:
    // The bool is masked to one bit; the pad bytes at
    // 0x35..0x37 stay uninitialised (quirk, TERAMATI). The
    // vehicle reference is registered only when non-null.
    CTaskComplexLeaveCarAndFlee(CVehicle* vehicle,
                                const CVector& fleePoint,
                                int32 targetDoor,
                                int32 delayTime,
                                bool waitUntilCarHasSlowedDown);
    // 0x6040E8 (C1/C2)
    ~CTaskComplexLeaveCarAndFlee() override;
    // 0x60417C / D0 0x6041BC

    // Copies vehicle/door/flee point/delay but resets the
    // wait flag to 0 (quirk, TERAMATI).
    CTask* Clone() const override;      // 0x60B5F4
    int32 GetTaskType() const override; // 0x60B680, returns 706
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x604204
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x6044FC
    // Returns m_pSubTask unchanged; ped unused (TERAMATI).
    CTask* ControlSubTask(CPed* ped) override; // 0x604518
    void Serialize() override;                 // 0x60B688

    static CTask* CreateTask(); // 0x587260

public: // protected in the original (DWARF)
    CVehicle* m_pTargetVehicle; // 0x18
    int32 m_iTargetDoor;        // 0x20
    // Anonymous union: the repo CVector zero-initialises,
    // the original only copies the ctor argument in.
    union { CVector m_vFleePoint; }; // 0x24
    int32 m_iDelayTime;              // 0x30
    bool m_bWaitUntilCarHasSlowedDown; // 0x34
    uint8 m_pad35[3];                  // 0x35, untouched

    // Const in the original; no ped argument (TERAMATI).
    CTask* CreateSubTask(int32 type) const; // 0x604394
};
VALIDATE_SIZE(CTaskComplexLeaveCarAndFlee, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexLeaveCarAndFlee, m_pTargetVehicle,
                0x18);
VALIDATE_OFFSET(CTaskComplexLeaveCarAndFlee, m_iTargetDoor,
                0x20);
VALIDATE_OFFSET(CTaskComplexLeaveCarAndFlee, m_vFleePoint, 0x24);
VALIDATE_OFFSET(CTaskComplexLeaveCarAndFlee, m_iDelayTime, 0x30);
VALIDATE_OFFSET(CTaskComplexLeaveCarAndFlee,
                m_bWaitUntilCarHasSlowedDown, 0x34);
#pragma GCC diagnostic pop
