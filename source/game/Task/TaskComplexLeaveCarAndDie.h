#pragma once

#include "../../core/Types.h"
#include "TaskComplexLeaveCar.h" // CTaskComplexLeaveCar
                                 // (+ CTaskComplex/CTask)

// CTaskComplexLeaveCarAndDie — original in Task/TaskCar.cpp
// (DWARF decl Task/TaskCar.h:915, size 0x50, public base
// CTaskComplexLeaveCar, no members of its own). All 6 ledger
// symbols reimplemented in TaskComplexLeaveCarAndDie.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from
// the binary/DWARF) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Task type 705 (0x2C1). The ctor (TaskCar.h:920, DWARF
// DW_INL_inlined, no ctor symbol in the locked build) is
// CTaskComplexLeaveCar(vehicle, targetDoor, delayTime,
// false, true) plus m_bDie = true (TERAMATI at every inline
// site: CreateTask 0x587154, Clone 0x609894, and the
// DieInCar subtask construction). MakeAbortable,
// CreateNextSubTask and ControlSubTask are inherited from
// CTaskComplexLeaveCar (vtable slots 7/10/12, TERAMATI from
// relocations at vtable 0x836A88). CreateFirstSubTask sets
// ped state 54, then tail-calls
// CTaskComplexLeaveCar::CreateFirstSubTask.
//
// Quirks kept (TERAMATI): Clone copies only vehicle, door
// and delay — sensible/force are hard-coded false/true,
// m_bDie is set, and dieAnim/blend/speed/counters/utility
// reset to the ctor defaults (15 / 4.0f / 1.0f / 0 /
// nullptr), whatever the source held; Serialize saves type,
// vehicle ref (or -1), door, delay — no bool bytes — and
// calls GetTaskType twice on the match path, three times
// on the mismatch path; CreateTask loads ref, door, delay
// in the same order Serialize wrote them (unlike
// CTaskComplexLeaveCar, whose load order swaps door/delay
// and sensible/force). There is no D1/D2 symbol in the
// locked build: vtable slot 0 is CTaskComplexLeaveCar D2
// and slot 1 the weak D0 0x609870 (calls LeaveCar D2, then
// CTask::operator delete); here the dtor is inline, so
// clang (arm64) emits only the weak D0 in the .cpp TU,
// matching the locked build, while host g++ also emits
// weak D1/D2 aliases at the same address. Clone,
// GetTaskType, Serialize and CreateTask are weak symbols
// in the locked build (header bodies originally,
// INFERENSI) and are defined weak in the .cpp;
// CreateFirstSubTask is strong. A typeinfo is emitted here
// that the locked build does not have (documented
// mismatch, same pattern as sibling headers; whether
// anything depends on it is BELUM TERBUKTI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h
//   via TaskComplexLeaveCar.h; the identical copy in
//   TaskManager.h must not be included in the same TU.
// - TaskComplexLeaveCar.cpp's ctor sets
//   m_fDieAnimBlendDelta to 0.0f, but the locked build's
//   LeaveCar ctor stores 4.0f at +0x40 (the stur qword at
//   +0x3C is dieAnim 15 plus blend 4.0f, TERAMATI at
//   0x602B24..0x602B48; same in the inlined Clone ctor).
//   The inline ctor below re-stores 4.0f so this class
//   matches the binary either way; fixing LeaveCar itself
//   is a separate change. TaskComplexDieInCar.cpp and
//   TaskComplexEnterCar.cpp still build this task inline
//   through a weak vtable reference, and
//   tests/collision_stubs.cpp carries a weak inert stub of
//   CreateTask; point them at this header / drop the stub
//   at dedupe.
// - CPed/CVehicle are forward-declared only; externals are
//   reached via asm labels with the original mangled names
//   in the .cpp.

class CPed;
class CVehicle;

class CTaskComplexLeaveCarAndDie : public CTaskComplexLeaveCar {
public:
    // Inline in the original (TaskCar.h:920); no ctor
    // symbol in the locked build (TERAMATI). Sensible is
    // false, force-get-out true, m_bDie true.
    CTaskComplexLeaveCarAndDie(CVehicle* vehicle,
                               int32 targetDoor,
                               int32 delayTime)
        : CTaskComplexLeaveCar(vehicle, targetDoor, delayTime,
                               false, true) {
        m_bDie = true;
        // 4.0f in the locked build (see header conflicts);
        // the repo LeaveCar ctor currently writes 0.0f.
        m_fDieAnimBlendDelta = 4.0f;
    }
    // Inline in the original; only the weak D0 0x609870 is
    // emitted. Slot 0 stays the base D2.
    ~CTaskComplexLeaveCarAndDie() override {}

    // Weak 0x609894. Copies vehicle/door/delay only.
    CTask* Clone() const override;
    // Weak 0x609940, returns 705.
    int32 GetTaskType() const override;
    // 0x603D58. SetPedState(ped, 54), then the base
    // CreateFirstSubTask.
    CTask* CreateFirstSubTask(CPed* ped) override;
    // Weak 0x609948. Saves type, vehicle ref, door, delay.
    void Serialize() override;

    // Weak 0x587154. Loads ref, door, delay — same order
    // as Serialize (quirk vs the base class, TERAMATI).
    static CTask* CreateTask();
};
VALIDATE_SIZE(CTaskComplexLeaveCarAndDie, 0x50);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexLeaveCarAndDie, m_pTargetVehicle,
                0x18);
VALIDATE_OFFSET(CTaskComplexLeaveCarAndDie, m_iTargetDoor, 0x20);
VALIDATE_OFFSET(CTaskComplexLeaveCarAndDie, m_iDelayTime, 0x24);
VALIDATE_OFFSET(CTaskComplexLeaveCarAndDie, m_bSensibleLeaveCar,
                0x28);
VALIDATE_OFFSET(CTaskComplexLeaveCarAndDie, m_bForceGetOut, 0x29);
VALIDATE_OFFSET(CTaskComplexLeaveCarAndDie, m_bDie, 0x2A);
#pragma GCC diagnostic pop
