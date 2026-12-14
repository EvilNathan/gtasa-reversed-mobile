#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer

// CTaskComplexInvestigateDeadPed — original in
// Task/TaskThreatResponse.cpp (DWARF decl
// Task/TaskThreatResponse.h:15, size 0x50). All 13 ledger
// symbols reimplemented in TaskComplexInvestigateDeadPed.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 600. Flow (TERAMATI): CreateFirstSubTask records
// the ped's start position, rolls m_iLookTime
// (5000 + rand fraction * 2000) and stands still (203) for
// 1000 ms while looking at the dead ped; then go to point
// and stand still (903) at m_vTargetPos (2 m beyond the dead
// ped, away from the ped — ComputeTargetPos), achieve
// heading toward the dead ped (902), look at it for
// m_iLookTime and signal at it (1210), run an animation
// (400, ped says 181 while it runs), go back to the start
// position (900), then 1302 (finished; CreateSubTask returns
// nullptr for it and for every unknown type). ControlSubTask
// keeps m_vTargetPos tracking the dead ped while 903 runs.
//
// Quirks kept (TERAMATI): no function of this class ever
// starts m_timer (m_bIsActive is only cleared by the ctor),
// so the seek-time expiry in ControlSubTask is dead unless
// something outside this class activates the timer —
// ms_iMaxSeekTime is likewise never read here, and the
// look-time roll uses inlined 5000/2000 constants, not
// ms_iMinLookTime/ms_iMaxLookTime. Clone resets every field
// except m_pDeadPed via the ctor. Serialize saves only the
// task type and the dead ped's pool ref. ControlSubTask
// returns nullptr (not the subtask) when m_pDeadPed is null,
// dereferences m_pSubTask unchecked otherwise, and calls
// GetTaskType twice on the non-903 path. The ctor leaves
// m_timer's pad bytes (0x2A..0x2B) and 0x4C..0x4F untouched.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CTaskTimer come from
//   TaskComplexFollowNodeRoute.h (the identical CTaskComplex
//   copy in TaskManager.h must not be included in the same
//   TU). CTask comes from TaskAttack.h via it.
// - Events/EventHandler.cpp reaches the ctor through an
//   asm-label extern; point it at this header.
//   tests/collision_stubs.cpp carries a weak inert stub of
//   the ctor that this definition supersedes.
//   TaskComplexWaitForBackup.h's comment still lists this
//   class as unmapped.
// - DWARF declares a static CreateTask (TaskThreatResponse.h
//   :43) but no such symbol exists in the locked binary
//   (checked with nm; only the vtable references Serialize),
//   so it is not declared here — BELUM TERBUKTI whether it
//   was dead-stripped or inlined into a registration site.

class CPed;

class CTaskComplexInvestigateDeadPed : public CTaskComplex {
public:
    static const int32 ms_iMaxSeekTime; // 0x760FC8, 10000
    static const int32 ms_iMinLookTime; // 0x760FCC, 5000
    static const int32 ms_iMaxLookTime; // 0x760FD0, 7000

    // Registers a reference on the dead ped when non-null;
    // timer/vectors/heading/look time start zeroed.
    explicit CTaskComplexInvestigateDeadPed(CPed* deadPed);
    // 0x6650B8 (C1/C2)
    // Cleans up the dead ped reference.
    ~CTaskComplexInvestigateDeadPed() override;
    // 0x66511C / D0 0x66515C

    CTask* Clone() const override;      // 0x666B68
    int32 GetTaskType() const override; // 0x666BD4, returns 600
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x665258
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x6655C8
    CTask* ControlSubTask(CPed* ped) override;     // 0x6656B8
    void Serialize() override;                     // 0x666BDC

    // 203 stand still / 400 run anim / 900 go to start pos /
    // 902 achieve heading / 903 go to target pos and stand
    // still / 1210 signal at ped; anything else nullptr
    // (TERAMATI).
    CTask* CreateSubTask(int32 type, CPed* ped); // 0x665390
    // out = dead ped position + 2 * normalised 2D direction
    // from the dead ped to ped (z from the dead ped).
    // m_pDeadPed dereferenced unchecked (quirk).
    void ComputeTargetPos(CPed* ped, CVector& out); // 0x6651A4

public: // protected in the original (DWARF)
    CPed* m_pDeadPed;       // 0x18
    CTaskTimer m_timer;     // 0x20
    CVector m_vTargetPos;   // 0x2C
    float m_fTargetHeading; // 0x38
    CVector m_vStartPos;    // 0x3C
    int32 m_iLookTime;      // 0x48
    uint8 m_pad4C[4];       // 0x4C, untouched by ctor (quirk)
};
VALIDATE_SIZE(CTaskComplexInvestigateDeadPed, 0x50);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexInvestigateDeadPed, m_pDeadPed, 0x18);
VALIDATE_OFFSET(CTaskComplexInvestigateDeadPed, m_timer, 0x20);
VALIDATE_OFFSET(CTaskComplexInvestigateDeadPed, m_vTargetPos, 0x2C);
VALIDATE_OFFSET(CTaskComplexInvestigateDeadPed, m_fTargetHeading,
                0x38);
VALIDATE_OFFSET(CTaskComplexInvestigateDeadPed, m_vStartPos, 0x3C);
VALIDATE_OFFSET(CTaskComplexInvestigateDeadPed, m_iLookTime, 0x48);
#pragma GCC diagnostic pop
