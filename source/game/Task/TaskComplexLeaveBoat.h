#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex (via TaskAttack.h: CTask)

// CTaskComplexLeaveBoat — original in Task/TaskCar.cpp
// (DWARF decl Task/TaskCar.h, size 0x28). All 13 ledger
// symbols (11 bodies; C1/C2 and D1/D2 share addresses)
// reimplemented in TaskComplexLeaveBoat.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 716. The only subtask is 816
// (CTaskSimpleCarSetPedOut, size 0x28), created by both
// CreateFirstSubTask and CreateSubTask(816) as
// SetPedOut(m_pTargetVehicle, 0, true): the stored
// m_iTargetDoor is NOT passed on (quirk, TERAMATI — it is
// only cloned and serialized). CreateNextSubTask always
// returns nullptr and ControlSubTask returns m_pSubTask
// unchanged, so the task ends when the 816 subtask does.
// There is no MakeAbortable override (not in the ledger),
// so the CTaskComplex slot is inherited (TERAMATI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h;
//   the identical copy in TaskManager.h must not be
//   included in the same TU.
// - CPed/CVehicle are forward-declared only; externals are
//   reached via asm labels with the original mangled
//   names. TaskComplexLeaveCar.cpp inline-constructs this
//   class (weak vtable reference + raw field writes);
//   switch it to this header/ctor at dedupe.

class CPed;
class CVehicle;

class CTaskComplexLeaveBoat : public CTaskComplex {
public:
    // The vehicle reference is registered only when
    // non-null (TERAMATI). Member name m_iTargetDoor is
    // INFERENSI (matches CTaskComplexLeaveCar at the same
    // offset; the value is never read by this class).
    CTaskComplexLeaveBoat(CVehicle* vehicle, int32 targetDoor);
    // 0x603BD4 (C1/C2)
    ~CTaskComplexLeaveBoat() override; // 0x603C38 / D0 0x603C78

    CTask* Clone() const override;      // 0x60B23C
    int32 GetTaskType() const override; // 0x60B2A4, returns 716
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x603CC0
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x603CC8
    CTask* ControlSubTask(CPed* ped) override;     // 0x603D50
    void Serialize() override;                     // 0x60B2AC

    static CTask* CreateTask(); // 0x587964

public: // protected in the original (DWARF, INFERENSI)
    CVehicle* m_pTargetVehicle; // 0x18
    int32 m_iTargetDoor;        // 0x20
    uint8 m_pad24[4];           // 0x24

    // 816 only; any other type nullptr. No ped argument in
    // the original (TERAMATI). 0x603D04, const.
    CTask* CreateSubTask(int32 type) const;
};
VALIDATE_SIZE(CTaskComplexLeaveBoat, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexLeaveBoat, m_pTargetVehicle, 0x18);
VALIDATE_OFFSET(CTaskComplexLeaveBoat, m_iTargetDoor, 0x20);
#pragma GCC diagnostic pop
