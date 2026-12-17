#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskGoToVehicleAndLean — original in Task/TaskGangs.cpp
// (DWARF decl Task/TaskGangs.h:560, size 0x38). All 13 ledger
// symbols reimplemented in TaskGoToVehicleAndLean.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1216. The ped walks to a point beside the vehicle
// (subtask 903 go to point and stand still), turns to face
// along it (902 achieve heading), stands still (203) while the
// "gangs" anim block streams in, then leans on the vehicle
// (inline-constructed CTaskLeanOnVehicle, type BELUM TERBUKTI
// here). Vehicle flag bit 48 (bHasGangLeaningOn, INFERENSI
// from Vehicles/Vehicle.h) marks the vehicle as claimed.
//
// Quirks kept (TERAMATI): the ctor/Clone leave m_onRHS and the
// pad bytes uninitialised (m_targetPos is zeroed only because
// CVector has default member initialisers — a deviation, the
// original leaves it untouched); Clone drops m_animsReferenced,
// m_onRHS and m_targetPos; MakeAbortable dereferences
// m_pSubTask with no null check and, when priority == 2,
// reports success even if the subtask refused; CreateNextSubTask
// queries GetTaskType up to three times and dereferences a null
// subtask when the vehicle is non-null; CreateFirstSubTask
// returns nullptr with the vehicle flag left set when already
// within 1.0 of the target; ControlSubTask never updates
// m_targetPos after CalcTargetPos, so a moved vehicle keeps
// re-triggering the abort attempt; CalcTargetPos dereferences
// the vehicle matrix for the final transform even when it used
// the heading fallback for the side test.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h; the
//   identical copy in TaskManager.h must not be included in the
//   same TU. CTask/CTaskSimple come from TaskAttack.h via it.
// - CPed/CVehicle/CEvent are forward-declared only; the .cpp
//   reaches their fields by raw offset (each offset noted) and
//   other externals via asm labels with the original mangled
//   names. The inline-constructed CTaskLeanOnVehicle gets its
//   vtable pointer from a weak extern reference to the original
//   vtable symbol, so host tests link without stubbing it.
// - Peds/GroupEventHandler.cpp reaches the ctor/dtor through
//   asm-label externs; point it at this header.
//   tests/collision_stubs.cpp carries weak inert stubs of the
//   ctor/dtor that the real definitions here supersede.

class CPed;
class CVehicle;
class CEvent;

class CTaskGoToVehicleAndLean : public CTaskComplex {
public:
    // Registers the vehicle reference only when non-null;
    // m_animsReferenced starts false, m_onRHS/m_targetPos are
    // not written (TERAMATI).
    CTaskGoToVehicleAndLean(CVehicle* vehicle, int32 time);
    // 0x62E584 (C1/C2)
    // Drops the "gangs" anim block reference when held, then
    // cleans up the vehicle reference (both only when set,
    // TERAMATI).
    ~CTaskGoToVehicleAndLean() override; // 0x62E5EC / D0 0x62E648

    CTask* Clone() const override;        // 0x6312D4
    int32 GetTaskType() const override;   // 0x631340, 1216
    // Forwards to the subtask (no null check); on success or
    // priority == 2 clears the vehicle claim flag and aborts
    // the subtask again at priority 2, always returning true
    // (TERAMATI).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x62E6AC
    CTask* CreateNextSubTask(CPed* ped) override;     // 0x62E768
    CTask* CreateFirstSubTask(CPed* ped) override;    // 0x62E920
    CTask* ControlSubTask(CPed* ped) override;        // 0x62EB28

    // Side point beside the vehicle: bounding-box x extent
    // +/- 0.5 on the side the ped is on (sets m_onRHS),
    // transformed by the vehicle matrix (TERAMATI).
    CVector CalcTargetPos(CPed* ped); // 0x62EA10
    // Clears the vehicle claim flag and aborts the subtask at
    // priority 2 when present (TERAMATI).
    void DoTidyUp(CPed* ped); // 0x62E734

public: // protected in the original (DWARF)
    CVehicle* m_pVehicle;   // 0x18
    int32 m_time;           // 0x20
    bool m_animsReferenced; // 0x24 (bool8)
    bool m_onRHS;           // 0x25 (bool8)
    uint8 m_pad26[2];       // 0x26
    // Union so the ctor does not default-initialise (zero)
    // the vector: r7 device A/B diff @0x28 showed the
    // original leaves m_targetPos untouched.
    union {
        CVector m_targetPos;    // 0x28
    };
};
VALIDATE_SIZE(CTaskGoToVehicleAndLean, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskGoToVehicleAndLean, m_pVehicle, 0x18);
VALIDATE_OFFSET(CTaskGoToVehicleAndLean, m_time, 0x20);
VALIDATE_OFFSET(CTaskGoToVehicleAndLean, m_animsReferenced,
                0x24);
VALIDATE_OFFSET(CTaskGoToVehicleAndLean, m_onRHS, 0x25);
VALIDATE_OFFSET(CTaskGoToVehicleAndLean, m_targetPos, 0x28);
#pragma GCC diagnostic pop
