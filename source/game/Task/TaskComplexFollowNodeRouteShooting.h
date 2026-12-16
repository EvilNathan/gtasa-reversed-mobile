#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // base, CTaskTimer

// CTaskComplexFollowNodeRouteShooting — original in
// Task/TaskGoTo.cpp (DWARF decl Task/TaskGoTo.h:1967, size
// 0x90, public base CTaskComplexFollowNodeRoute). All 7
// ledger symbols reimplemented here/in
// TaskComplexFollowNodeRouteShooting.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI. Member names are
// DWARF (TERAMATI); members are private in the original,
// public here like the sibling tasks so host tests can drive
// them.
//
// Task type 937 (0x3a9). It follows a node route like the
// base (blending always on: the ctor passes useBlending=true
// to the base, TERAMATI from the inlined Clone ctor) while
// driving the ped's secondary-0 gun task (1017
// CTaskSimpleUseGun) against m_pTargetPed. Quirks kept (all
// TERAMATI): the ctor/dtor/Clone/GetTaskType are inline in
// the original header (weak symbols, no D1 and no out-of-line
// ctor in the ledger), so they are inline here too; the gun
// timer starts zeroed except its padding bytes, which keep
// the allocation contents; CreateFirstSubTask arms the gun
// timer (active, start=now, duration=-1) without clearing
// m_bIsStopped; CreateNextSubTask returns the base result,
// and when that is null it aborts a 1017 secondary gun task
// (MakeAbortable(ped, 1, nullptr), result discarded) and
// still returns null; ControlSubTask does nothing of its own
// when m_pTargetPed is null or the secondary task is not a
// gun task, and always finishes by tail-calling the base
// ControlSubTask; its gun-timer expiry test is the unsigned
// (start+duration) <= now, so a stopped timer is restarted
// from now before the test; Clone clamps a move state >= 7
// to 6 and copies m_startNode over the fresh empty one, but
// the gun timer is zeroed by the ctor, not copied. The two
// statics are non-const int (DWARF + .data, TERAMATI), unlike
// the const ones in the flee-shooting siblings.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Base CTaskComplexFollowNodeRoute/CTaskComplex/CTaskTimer
//   come from TaskComplexFollowNodeRoute.h; the identical
//   CTaskComplex copy in TaskManager.h must not be included
//   in the same TU.
// - CPed is forward-declared only (via the base header); the
//   .cpp reaches ped fields by raw offset (each offset noted)
//   and other externals via asm labels with the original
//   mangled names. The inline ctor/dtor reach
//   CEntity::RegisterReference/CleanUpOldReference through
//   the asm-labelled declarations below.

namespace follow_node_route_shooting_detail {
extern "C" {
void RegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void CleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
} // extern "C"
} // namespace follow_node_route_shooting_detail

class CTaskComplexFollowNodeRouteShooting
    : public CTaskComplexFollowNodeRoute {
public:
    static int32 ms_iShootTime;        // 0x88CDDC, 6000
    static int32 ms_iShootRecoverTime; // 0x88CDE0, 1500

    // Inline in the original (TaskGoTo.h:1974); blending is
    // forced on. A non-null target ped is registered against
    // &m_pTargetPed; the gun timer padding stays untouched.
    CTaskComplexFollowNodeRouteShooting(
        int32 moveState, const CVector& target, CPed* targetPed,
        float targetRadius, float slowDownDistance,
        float followNodeThresholdHeightChange,
        bool keepNodesHeadingAwayFromTarget, int32 time)
        : CTaskComplexFollowNodeRoute(
              moveState, target, targetRadius, slowDownDistance,
              followNodeThresholdHeightChange,
              keepNodesHeadingAwayFromTarget, time, true),
          m_pTargetPed(targetPed) {
        m_gunTimer.m_iStartTime = 0;
        m_gunTimer.m_iDuration = 0;
        m_gunTimer.m_bIsActive = 0;
        m_gunTimer.m_bIsStopped = 0;
        if (m_pTargetPed)
            follow_node_route_shooting_detail::RegisterReference(
                m_pTargetPed,
                reinterpret_cast<void**>(&m_pTargetPed));
    }
    // Inline in the original (TaskGoTo.h:2000, weak D2/D0).
    ~CTaskComplexFollowNodeRouteShooting() override {
        if (m_pTargetPed)
            follow_node_route_shooting_detail::
                CleanUpOldReference(
                    m_pTargetPed,
                    reinterpret_cast<void**>(&m_pTargetPed));
    }

    CTask* Clone() const override { // 0x63E9AC, weak
        auto* task = new CTaskComplexFollowNodeRouteShooting(
            m_iMoveState, m_vTarget, m_pTargetPed,
            m_fTargetRadius, m_fSlowDownDistance,
            m_fFollowNodeThresholdHeightChange,
            m_bKeepNodesHeadingAwayFromTarget != 0, m_iTime);
        if (task->m_iMoveState >= 7)
            task->m_iMoveState = 6;
        task->m_startNode = m_startNode;
        return task;
    }
    int32 GetTaskType() const override { // 0x63EB04, weak
        return 937;
    }
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x63DE94
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x63DF18
    CTask* ControlSubTask(CPed* ped) override;     // 0x63DF38

public: // private in the original (DWARF)
    CPed* m_pTargetPed;   // 0x78
    CTaskTimer m_gunTimer; // 0x80
};
VALIDATE_SIZE(CTaskComplexFollowNodeRouteShooting, 0x90);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexFollowNodeRouteShooting,
                m_pTargetPed, 0x78);
VALIDATE_OFFSET(CTaskComplexFollowNodeRouteShooting, m_gunTimer,
                0x80);
#pragma GCC diagnostic pop
