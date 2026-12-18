#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskAttack.h" // CTask, CTaskSimple, fwd decls
#include "TaskSimpleCarWaitForDoorNotToBeInUse.h"
#include "TaskSimpleGoToPointFine.h" // CTaskSimpleGoTo

// CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse — original
// in Task/TaskCarAccessories.cpp (DWARF decl
// Task/TaskCarAccessories.h:601, size 0x20). All 10 ledger
// symbols reimplemented in
// TaskSimpleCarGoToPointNearDoorUntilDoorNotInUse.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd..., 0x61056C..0x6108DC plus
// GetTaskType/MakeAbortable at 0x616A88/0x616A90). Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// (read from the binary/DWARF) unless marked INFERENSI /
// BELUM TERBUKTI. Member names/types/offsets are DWARF
// (TaskCarAccessories.h:625-626).
//
// Task type 828 (0x33C). The task owns two subtasks created in
// the ctor: a CTaskSimpleGoToPoint (moveState, target,
// CTaskSimpleGoTo::ms_fTargetRadius, false, false) and a
// CTaskSimpleCarWaitForDoorNotToBeInUse (vehicle, door, 0 —
// the opposite door is hard-wired to 0, TERAMATI; the wait
// ctor is inlined in the original, here the already-reversed
// ctor is called, same observable behaviour).
//
// Quirks kept as read (TERAMATI):
// - MakeAbortable always returns true; arguments unused.
// - Clone dereferences both subtasks unchecked and rebuilds
//   from wait vehicle/door + go-to target/moveState, so any
//   later go-to radius/flags state is lost.
// - ProcessPed/ComputeTarget dereference the wait subtask and
//   its vehicle unchecked. The target is the door position
//   reflected through the vehicle position:
//   vehPos + 2 * (doorPos - vehPos), where vehPos is
//   matrix+0x30 when the matrix pointer at vehicle+0x18 is
//   set, else vehicle+0x8 (field names INFERENSI).
// - ProcessPed only rewrites the go-to target/radius (and
//   sets flags = (flags & 0xD0) | 0x20 at go-to+0x24) when
//   one of the four floats differs exactly; then it runs the
//   go-to subtask. If that finishes, a stack
//   CTaskSimpleStandStill(-1, false, false, 8.0f) is processed
//   once (result ignored) and true is returned; otherwise the
//   wait subtask's ProcessPed result is returned.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h, CTaskSimpleGoTo
//   from TaskSimpleGoToPointFine.h, the wait subtask from its
//   own header. CTaskSimpleGoToPoint is not reversed yet
//   (unmapped in the ledger); the minimal declaration below
//   (size 0x38 TERAMATI from the ctor allocation, fields
//   inherited from CTaskSimpleGoTo) must be replaced by its
//   real header at dedupe. Other TUs forward-declare it
//   (TaskComplexGoToPointAndStandStill.h) or reach this ctor
//   via asm labels (TaskComplexGoToCarDoorAndStandStill.cpp,
//   whose test fake and the weak stub in
//   tests/collision_stubs.cpp are superseded by the real
//   definition here).
// - CCarEnterExit::GetPositionToOpenCarDoor comes from
//   TaskCarUtils.h (already reversed). CTaskSimpleStandStill
//   is already reversed too; the .cpp reaches it via asm
//   labels to avoid its include web (its header pulls in
//   TaskComplexFollowNodeRoute).
// - Members are public here, matching the other task headers
//   in this tree (original access BELUM TERBUKTI).

// Minimal stand-in, see above. The 0x10 bytes at 0x28 are the
// class's own members, BELUM TERBUKTI here (never touched by
// this class).
class CTaskSimpleGoToPoint : public CTaskSimpleGoTo {
public:
    uint8 m_pad28[0x10]; // 0x28

    CTaskSimpleGoToPoint(int32 moveState, const CVector& target,
                         float radius, bool a, bool b);
    // 0x6319C4 (C1/C2), external
    ~CTaskSimpleGoToPoint() override; // external
    CTask* Clone() const override;    // external, 0x63ED40
    int32 GetTaskType() const override; // external, 900
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // external
    bool ProcessPed(CPed* ped) override; // external
};
VALIDATE_SIZE(CTaskSimpleGoToPoint, 0x38);

class CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse
    : public CTaskSimple {
public:
    CTaskSimpleGoToPoint* m_pTaskGoToPoint; // 0x10
    CTaskSimpleCarWaitForDoorNotToBeInUse*
        m_pTaskWaitForDoor; // 0x18

    // Parameter names INFERENSI from use; DWARF gives only
    // (CVehicle*, const int, const CVector&, const int).
    CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse(
        CVehicle* vehicle, int32 door, const CVector& target,
        int32 moveState); // 0x61056C (C1/C2)
    ~CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse()
        override; // 0x610628 (D1/D2), D0 0x610680

    CTask* Clone() const override;       // 0x6106E0
    int32 GetTaskType() const override;  // 0x616A88, 828
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x616A90
    bool ProcessPed(CPed* ped) override;              // 0x610724

    // Writes vehPos + 2 * (doorPos - vehPos) to target
    // (TERAMATI, see header comment).
    void ComputeTarget(CVector& target) const; // 0x610860
};
VALIDATE_SIZE(CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse,
              0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse,
                m_pTaskGoToPoint, 0x10);
VALIDATE_OFFSET(CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse,
                m_pTaskWaitForDoor, 0x18);
#pragma GCC diagnostic pop
