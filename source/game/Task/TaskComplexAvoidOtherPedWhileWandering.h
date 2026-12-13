#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer,
                                        // CColSphere (via TaskAttack.h)

// CTaskComplexAvoidOtherPedWhileWandering — original in
// Task/TaskGoTo.cpp (DWARF decl Task/TaskGoTo.h:979, size 0x70).
// All 20 ledger symbols reimplemented in
// TaskComplexAvoidOtherPedWhileWandering.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 917. The subtask is a CTaskSimpleGoToPoint (900,
// built inline) towards m_vDetourTarget, or a stand-still (203)
// when stuck. CreateNextSubTask restarts via CreateFirstSubTask
// after a 203, otherwise finishes. Ped flag bit 38 at ped+0x58C
// is set while avoiding and cleared on abort/finish (field name
// BELUM TERBUKTI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CTaskTimer come from
//   TaskComplexFollowNodeRoute.h (the identical CTaskComplex
//   copy in TaskManager.h must not be included in the same TU);
//   CTask/CColSphere come from TaskAttack.h via it.
// - CPed is forward-declared only; the .cpp reaches its fields
//   by raw offset (each offset noted) and other externals via
//   asm labels with the original mangled names. The inline
//   GoToPoint subtask gets its vtable pointers from weak extern
//   references to the original vtable symbols, so host tests
//   link without stubbing them.

class CPed;

class CTaskComplexAvoidOtherPedWhileWandering : public CTaskComplex {
public:
    static const float ms_fPedAvoidRadius; // 0x760A58, 1.05
    static const int32 ms_iPeriod;         // 0x760A5C, 200

    // m_vStartPoint/m_vNewTarget and the top five flag bits are
    // left as whatever the allocation contained (quirk,
    // TERAMATI). Registers a reference on otherPed when non-null.
    CTaskComplexAvoidOtherPedWhileWandering(CPed* otherPed,
                                            const CVector& target,
                                            int32 moveState);
    // 0x637E54 (C1/C2)
    ~CTaskComplexAvoidOtherPedWhileWandering() override;
    // 0x637EF8 / D0 0x637F38

    // Inline ctor with the stored fields; only m_bMovingTarget
    // is carried over, the other flags/timers reset (quirk).
    CTask* Clone() const override;      // 0x63FA34
    int32 GetTaskType() const override; // 0x63FAEC, returns 917
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x637FD8
    CTask* CreateNextSubTask(CPed* ped) override;     // 0x63805C
    CTask* CreateFirstSubTask(CPed* ped) override;    // 0x6380F8
    CTask* ControlSubTask(CPed* ped) override;        // 0x638964
    void Serialize() override;                        // 0x63FAF4

    static CTask* CreateTask(); // 0x589D7C

    // Declared in DWARF (TaskGoTo.h:1016-1018) but inlined at
    // every call site in the locked build; bodies INFERENSI.
    CPed* GetOtherPed() const { return m_pOtherPed; }
    void SetMovingTarget() { m_bMovingTarget = 1; }
    void SetQuitFlag() { m_bWantsToQuit = 1; }

public: // private in the original (DWARF)
    CPed* m_pOtherPed; // 0x18
    // Anonymous unions: the repo CVector zero-initialises, the
    // original leaves m_vStartPoint/m_vNewTarget untouched in
    // the ctor (quirk above), so no member may be defaulted.
    union { CVector m_vStartPoint; };   // 0x20
    union { CVector m_vTarget; };       // 0x2C
    union { CVector m_vDetourTarget; }; // 0x38
    union { CVector m_vNewTarget; };    // 0x44
    CTaskTimer m_Timer;            // 0x50
    CTaskTimer m_DontQuitYetTimer; // 0x5C
    int32 m_iMoveState;            // 0x68
    uint8 m_bDoingIK : 1;          // 0x6C bit0
    uint8 m_bWantsToQuit : 1;      // bit1
    uint8 m_bMovingTarget : 1;     // bit2
    uint8 m_pad6D[3];              // 0x6D

    void SetUpIK(CPed* ped); // 0x63878C
    void QuitIK(CPed* ped);  // 0x637F80
    void ComputeAvoidSphere(const CPed& ped,
                            CColSphere& sphere); // 0x638628
    bool ComputeDetourTarget(const CPed& ped);   // 0x63829C
    // Mutates sphere.m_vecCentre.z to the ped's z (quirk).
    bool ComputeDetourTarget(const CPed& ped,
                             CColSphere& sphere); // 0x63871C
    // this and ped are unused in the original (TERAMATI).
    bool NearbyPedsInSphere(const CPed& ped,
                            const CColSphere& sphere, CPed** nearby,
                            CPed** out); // 0x638320
    // this is unused; radius ignores z (quirk, TERAMATI).
    void ComputeSphere(CColSphere& sphere,
                       CPed** peds); // 0x63850C
};
VALIDATE_SIZE(CTaskComplexAvoidOtherPedWhileWandering, 0x70);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexAvoidOtherPedWhileWandering, m_pOtherPed,
                0x18);
VALIDATE_OFFSET(CTaskComplexAvoidOtherPedWhileWandering,
                m_vStartPoint, 0x20);
VALIDATE_OFFSET(CTaskComplexAvoidOtherPedWhileWandering, m_vTarget,
                0x2C);
VALIDATE_OFFSET(CTaskComplexAvoidOtherPedWhileWandering,
                m_vDetourTarget, 0x38);
VALIDATE_OFFSET(CTaskComplexAvoidOtherPedWhileWandering, m_vNewTarget,
                0x44);
VALIDATE_OFFSET(CTaskComplexAvoidOtherPedWhileWandering, m_Timer,
                0x50);
VALIDATE_OFFSET(CTaskComplexAvoidOtherPedWhileWandering,
                m_DontQuitYetTimer, 0x5C);
VALIDATE_OFFSET(CTaskComplexAvoidOtherPedWhileWandering, m_iMoveState,
                0x68);
#pragma GCC diagnostic pop
