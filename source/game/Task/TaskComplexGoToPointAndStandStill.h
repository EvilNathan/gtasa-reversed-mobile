#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexGoToPointAndStandStill — original in
// Task/TaskGoTo.cpp (DWARF decl Task/TaskGoTo.h:383, size
// 0x38). All 14 ledger symbols reimplemented in
// TaskComplexGoToPointAndStandStill.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 903. Subtask types created here: 202 pause
// (inline ctor), 203 stand still, 704 leave car, 900 go to
// point (inline ctor); 1302 is requested by
// CreateNextSubTask but CreateSubTask returns nullptr for
// it (and for every unknown type).
//
// Quirks kept (TERAMATI): the ctor's inlined SetTarget
// compares the target and the slow-down distance but NOT
// the target radius, so a radius-only change is dropped;
// it compares against uninitialised members (here
// m_vTarget is zeroed by CVector's default member
// initialisers — a deviation, m_fSlowDownDistance stays
// uninitialised); stopExactly clears mustOverShootTarget,
// raises the radius to at least 1.0 (moveState >= 5) or
// 0.5 and zeroes the slow-down distance; Serialize saves
// radius then slow-down distance but CreateTask loads
// them swapped; Clone drops trackingEntity/wasSuccessful
// (newTarget is only re-derived by the ctor logic).
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h;
//   the identical copy in TaskManager.h must not be
//   included in the same TU. CTask/CTaskSimple come from
//   TaskAttack.h via it.
// - CPed/CEvent/CTaskSimpleGoToPoint are forward-declared
//   only; the .cpp reaches ped/subtask fields by raw
//   offset (each offset noted) and other externals via
//   asm labels with the original mangled names. The
//   inline-constructed subtasks (202/900) get their
//   vtable pointers from weak extern references to the
//   original vtable symbols, so host tests link without
//   stubbing them.
// - TaskComplexFollowNodeRoute.cpp,
//   TaskComplexFollowPointRoute.cpp,
//   TaskComplexFollowPatrolRoute.cpp and
//   TaskComplexGoToPointAnyMeans.cpp inline-construct
//   this class via its weak vtable;
//   TaskComplexMedicTreatInjuredPed.cpp,
//   TaskComplexWalkRoundObject.cpp and
//   TaskComplexPartner.cpp reference this ctor (and the
//   two statics) via asm labels. tests/collision_stubs.cpp
//   has weak stubs for the statics/ctor that the real
//   definitions here supersede.

class CPed;
class CEvent;
class CTaskSimpleGoToPoint;

class CTaskComplexGoToPointAndStandStill
    : public CTaskComplex {
public:
    static const float ms_fTargetRadius;     // 0x760A1C, 0.5
    static const float ms_fSlowDownDistance; // 0x760A20, 2

    CTaskComplexGoToPointAndStandStill(
        int32 moveState, const CVector& target,
        float targetRadius, float slowDownDistance,
        bool mustOverShootTarget,
        bool stopExactly); // 0x632400 (C1/C2)
    ~CTaskComplexGoToPointAndStandStill() override;
    // 0x63E10C / D0 0x632514

    CTask* Clone() const override;        // 0x63EF90
    int32 GetTaskType() const override;   // 0x63E3CC, 903
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x632538
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x632938
    CTask* ControlSubTask(CPed* ped) override;     // 0x63296C
    void Serialize() override;                     // 0x63E3D4

    static CTask* CreateTask(); // 0x588964

    // Declared in the original header (DWARF) but only
    // ever inlined — no out-of-line symbols in the ledger,
    // so the bodies are inline here too. The SetTarget
    // compare/assign logic is TERAMATI from the ctor; the
    // meaning of its bool (mustOverShootTarget) and the
    // trivial accessors are INFERENSI from the
    // names/fields.
    void SetTarget(const CVector& target, float targetRadius,
                   float slowDownDistance,
                   bool mustOverShootTarget) {
        if (m_vTarget.x != target.x ||
            m_vTarget.y != target.y ||
            m_vTarget.z != target.z ||
            m_fSlowDownDistance != slowDownDistance) {
            m_vTarget = target;
            m_fTargetRadius = targetRadius;
            m_fSlowDownDistance = slowDownDistance;
            m_bNewTarget = true;
        }
        m_bMustOverShootTarget = mustOverShootTarget;
    }
    const CVector& GetTarget() const { return m_vTarget; }
    void SetMoveState(int32 moveState) {
        m_iMoveState = moveState;
    }
    int32 GetMoveState() const { return m_iMoveState; }
    void SetMustOverShootTarget(bool mustOverShootTarget) {
        m_bMustOverShootTarget = mustOverShootTarget;
    }
    bool GetMustOverShootTarget() {
        return m_bMustOverShootTarget;
    }
    void SetTrackingEntity(bool trackingEntity) {
        m_bTrackingEntity = trackingEntity;
    }
    bool WasTaskSuccessful() { return m_bWasSuccessful; }

    // Writes the subtask move state (+0x10): 4 inside the
    // slow-down distance, 6 inside the threshold distance,
    // else 7 (2D distance, TERAMATI). Parameter names
    // INFERENSI.
    void SelectMoveState(CTaskSimpleGoToPoint* subTask,
                         CPed* ped, float slowDownDistance,
                         float thresholdDistance) const;
    // 0x6328D4

public: // protected in the original (DWARF)
    int32 m_iMoveState;        // 0x18
    CVector m_vTarget;         // 0x1C
    float m_fTargetRadius;     // 0x28
    float m_fSlowDownDistance; // 0x2C
    uint8 m_bMustOverShootTarget : 1; // 0x30 bit0
    uint8 m_bStopExactly : 1;         // bit1
    uint8 m_bNewTarget : 1;           // bit2
    uint8 m_bTrackingEntity : 1;      // bit3
    uint8 m_bWasSuccessful : 1;       // bit4
    uint8 m_pad31[7];                 // 0x31

    CTask* CreateSubTask(int32 type, CPed* ped) const;
    // 0x6325D4; unknown types return nullptr (TERAMATI)
};
VALIDATE_SIZE(CTaskComplexGoToPointAndStandStill, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexGoToPointAndStandStill,
                m_iMoveState, 0x18);
VALIDATE_OFFSET(CTaskComplexGoToPointAndStandStill, m_vTarget,
                0x1C);
VALIDATE_OFFSET(CTaskComplexGoToPointAndStandStill,
                m_fTargetRadius, 0x28);
VALIDATE_OFFSET(CTaskComplexGoToPointAndStandStill,
                m_fSlowDownDistance, 0x2C);
VALIDATE_OFFSET(CTaskComplexGoToPointAndStandStill, m_pad31,
                0x31);
#pragma GCC diagnostic pop
