#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexGoToPointAndStandStillAndAchieveHeading —
// original in Task/TaskGoTo.cpp (DWARF decl
// Task/TaskGoTo.h:532, size 0x40). All 13 ledger symbols
// reimplemented in
// TaskComplexGoToPointAndStandStillAndAchieveHeading.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed,
// NOT yet verified on device. Claims are TERAMATI (read
// from the binary/DWARF) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Task type 904. Subtask chain (TERAMATI): CreateFirst
// makes 900 go-to-point (inline ctor); CreateNext maps
// 900 -> 203 stand still, 203 -> 902 achieve heading
// (inline ctor), 902 -> 1302, which CreateSubTask
// returns nullptr for (as for every unknown type).
//
// Quirks kept (TERAMATI): the ctor's inlined
// SetTargetAndHeading(..., bForce=true) stores everything
// and sets m_bNewTarget, leaving the other bits of the
// flag byte as the allocation contained them; Clone goes
// through the ctor, so the clone always has m_bNewTarget
// set; Serialize saves only type/moveState/target/
// desiredHeading — targetRadius, headingChangeRateFrac
// and headingTolerance are NOT saved, CreateTask restores
// them from CTaskSimpleGoTo::ms_fTargetRadius (0.5f) and
// CTaskSimpleAchieveHeading::ms_fHeadingChangeRateFrac /
// ms_fHeadingTolerance (0.5f / 0.2f); CreateFirstSubTask
// ignores the ped and always goes to the point (no
// leave-car branch, unlike the 903 sibling);
// ControlSubTask with m_bNewTarget tail-calls the virtual
// CreateFirstSubTask without aborting the old subtask,
// otherwise it only rewrites a 900 subtask's move state
// from m_iMoveState; CreateNextSubTask/ControlSubTask
// dereference m_pSubTask even when null.
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h;
//   the identical copy in TaskManager.h must not be
//   included in the same TU. CTask/CTaskSimple come from
//   TaskAttack.h via it.
// - CPed/CEvent are forward-declared only; the .cpp
//   reaches subtask fields by raw offset (each offset
//   noted) and other externals via asm labels with the
//   original mangled names. The inline-constructed
//   subtasks (900/902) get their vtable pointers from
//   weak extern references to the original vtable
//   symbols, so host tests link without stubbing them.
// - CTaskSimpleAchieveHeading.h declares
//   ms_fHeadingChangeRateFrac/ms_fHeadingTolerance but
//   does not define them, and TaskSimpleGoToPointFine.h
//   declares CTaskSimpleGoTo::ms_fTargetRadius likewise;
//   the .cpp reads all three via asm labels.
//   tests/collision_stubs.cpp has weak inert stubs for
//   the externals used here that the real definitions /
//   strong test stubs supersede.

class CPed;
class CEvent;

class CTaskComplexGoToPointAndStandStillAndAchieveHeading
    : public CTaskComplex {
public:
    CTaskComplexGoToPointAndStandStillAndAchieveHeading(
        int32 moveState, const CVector& target,
        float desiredHeading, float targetRadius,
        float headingChangeRateFrac,
        float headingTolerance); // 0x633618 (C1/C2)
    ~CTaskComplexGoToPointAndStandStillAndAchieveHeading()
        override; // 0x6336A0 / D0 0x6336A4

    CTask* Clone() const override;        // 0x63F4D0
    int32 GetTaskType() const override;   // 0x63F554, 904
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x6336C8
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x633848
    CTask* ControlSubTask(CPed* ped) override;     // 0x6338E4
    void Serialize() override;                     // 0x63F55C

    static CTask* CreateTask(); // 0x588A54

    // Declared in the original header (DWARF
    // TaskGoTo.h:558) but only ever inlined with
    // bForce=true (ctor/Clone, TERAMATI: unconditional
    // store of every field + m_bNewTarget = true), so the
    // body is inline here too. The bForce=false compare
    // set is BELUM TERBUKTI — no call site in the locked
    // build inlines it; the compare-all-fields form below
    // is INFERENSI from the parameter list.
    void SetTargetAndHeading(const CVector& target,
                             float targetRadius,
                             float desiredHeading,
                             float headingChangeRateFrac,
                             float headingTolerance,
                             bool force) {
        if (force || m_vTarget.x != target.x ||
            m_vTarget.y != target.y ||
            m_vTarget.z != target.z ||
            m_fTargetRadius != targetRadius ||
            m_fDesiredHeading != desiredHeading ||
            m_fHeadingChangeRateFrac !=
                headingChangeRateFrac ||
            m_fHeadingTolerance != headingTolerance) {
            m_vTarget = target;
            m_fTargetRadius = targetRadius;
            m_fDesiredHeading = desiredHeading;
            m_fHeadingChangeRateFrac =
                headingChangeRateFrac;
            m_fHeadingTolerance = headingTolerance;
            m_bNewTarget = true;
        }
    }
    // DWARF TaskGoTo.h:581, only inlined; trivial store
    // INFERENSI from the name/field.
    void SetMoveState(int32 moveState) {
        m_iMoveState = moveState;
    }

public: // protected in the original (DWARF)
    int32 m_iMoveState;              // 0x18
    CVector m_vTarget;               // 0x1C
    float m_fTargetRadius;           // 0x28
    float m_fDesiredHeading;         // 0x2C
    float m_fHeadingChangeRateFrac;  // 0x30
    float m_fHeadingTolerance;       // 0x34
    uint8 m_bNewTarget : 1;          // 0x38 bit0
    uint8 m_pad39[7];                // 0x39

    CTask* CreateSubTask(int32 type);
    // 0x633734; unknown types return nullptr (TERAMATI)
};
VALIDATE_SIZE(
    CTaskComplexGoToPointAndStandStillAndAchieveHeading,
    0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(
    CTaskComplexGoToPointAndStandStillAndAchieveHeading,
    m_iMoveState, 0x18);
VALIDATE_OFFSET(
    CTaskComplexGoToPointAndStandStillAndAchieveHeading,
    m_vTarget, 0x1C);
VALIDATE_OFFSET(
    CTaskComplexGoToPointAndStandStillAndAchieveHeading,
    m_fTargetRadius, 0x28);
VALIDATE_OFFSET(
    CTaskComplexGoToPointAndStandStillAndAchieveHeading,
    m_fDesiredHeading, 0x2C);
VALIDATE_OFFSET(
    CTaskComplexGoToPointAndStandStillAndAchieveHeading,
    m_fHeadingChangeRateFrac, 0x30);
VALIDATE_OFFSET(
    CTaskComplexGoToPointAndStandStillAndAchieveHeading,
    m_fHeadingTolerance, 0x34);
VALIDATE_OFFSET(
    CTaskComplexGoToPointAndStandStillAndAchieveHeading,
    m_pad39, 0x39);
#pragma GCC diagnostic pop
