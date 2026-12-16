#pragma once

#include "../../core/Types.h"
#include "TaskComplexWanderCop.h" // CTaskComplexWanderCop

// CTaskComplexBeCop — original in Task/TaskPolice.cpp
// (DWARF decl Task/taskpolice.h:130, size 0x70, no members
// of its own). All 3 ledger symbols reimplemented in
// TaskComplexBeCop.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// A CTaskComplexWanderCop that reports task type 1104
// (0x450) instead of 912 and whose Clone also clones
// m_pTaskToPerform; every other vtable slot is inherited
// (17 slots TERAMATI from relocations at vtable
// _ZTV17CTaskComplexBeCop 0x82C2C8, address point +0x10:
// 0 WanderCop D2, 1 own D0, 2 Clone, 3 CTaskComplex::
// GetSubTask, 4 CTaskComplex::IsSimpleTask, 5 GetTaskType,
// 6 CTask::StopTimer, 7 CTaskComplex::MakeAbortable,
// 8 CTask::Serialize, 9 CTaskComplex::SetSubTask,
// 10..12 WanderCop CreateNext/CreateFirst/ControlSubTask,
// 13 WanderCop::GetWanderType, 14 WanderCop::ScanForStuff,
// 15 Wander::UpdateDir, 16 Wander::UpdatePathNodes).
//
// The ctor (taskpolice.h:136, (int32, int32, CTask*),
// DWARF linkage _ZN17CTaskComplexBeCopC2EiiP5CTask) and the
// dtor are inline in the original header (TERAMATI: ctor
// inlined at every call site, e.g. CSetPiece::Update
// 0x42D2FC, and in Clone 0x42DE74 per DWARF call line
// taskpolice.h:154; no C1/C2/D1/D2 symbol, vtable slot 0
// is WanderCop D2 and slot 1 the weak D0 0x42DDF0); both
// are inline here too. Clone/GetTaskType are weak symbols
// in the locked build (0x42DE3C/0x42DEC8) and are defined
// weak in the .cpp.
//
// Quirks kept (TERAMATI): unlike the WanderCop ctor as
// modelled in TaskComplexWanderCop.h, the inline ctor
// here zeroes both timer durations (0x44/0x64) along with
// the starts/flags, scan times and m_pLastPed; the
// padding at 0x4A..0x4B, 0x54..0x57, 0x6A..0x6B and
// 0x6C..0x6F is left as whatever the allocation
// contained. Clone clones m_pTaskToPerform BEFORE
// allocating (slot 2 call precedes CTask::operator new)
// and otherwise carries over only move state and dir
// (target radius back to ms_fTargetRadius, subtask,
// timers, scan times and m_pLastPed fresh). The deleting
// destructor inlines the WanderCop body (vptr reset to
// the WanderCop vtable, delete m_pTaskToPerform) and then
// calls CTaskComplexWander D2 directly, not WanderCop D2.
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating): none found — no other
// TU in source/ or tests/ mentions this class yet
// (TERAMATI, grep). CTaskComplexWanderCop/CTaskTimer come
// from TaskComplexWanderCop.h (via
// TaskComplexFollowNodeRoute.h; the identical CTaskComplex
// copy in TaskManager.h must not be included in the same
// TU).

class CTaskComplexBeCop : public CTaskComplexWanderCop {
public:
    // Inline in the original (taskpolice.h:136): wander
    // base with sensibly=true, radius ms_fTargetRadius
    // (via the WanderCop ctor), then the cop fields zeroed
    // including both timer durations, m_pTaskToPerform
    // set to the argument. dir is truncated to uint8 by
    // the Wander ctor (TERAMATI: w2 passed straight to
    // CTaskComplexWander C2's uint8 parameter).
    CTaskComplexBeCop(int32 moveState, int32 dir,
                      CTask* taskToPerform)
        : CTaskComplexWanderCop(moveState,
                                static_cast<uint8>(dir)) {
        m_pTaskToPerform = taskToPerform;
        m_timer.m_iDuration = 0;
        m_pursuitWaitTimer.m_iDuration = 0;
    }
    // Inline in the original; only the weak D0 0x42DDF0 is
    // emitted. Slot 0 stays the WanderCop D2.
    ~CTaskComplexBeCop() override {}

    // Weak 0x42DE3C. Clones m_pTaskToPerform first
    // (nullptr stays nullptr), then a fresh task with the
    // same move state/dir (see header quirks).
    CTask* Clone() const override;
    // Weak 0x42DEC8, returns 1104.
    int32 GetTaskType() const override;
};
VALIDATE_SIZE(CTaskComplexBeCop, 0x70);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexBeCop, m_iMoveState, 0x18);
VALIDATE_OFFSET(CTaskComplexBeCop, m_iDir, 0x1C);
VALIDATE_OFFSET(CTaskComplexBeCop, m_pTaskToPerform, 0x38);
VALIDATE_OFFSET(CTaskComplexBeCop, m_timer, 0x40);
VALIDATE_OFFSET(CTaskComplexBeCop,
                m_iMinNextCriminalScanTime, 0x4C);
VALIDATE_OFFSET(CTaskComplexBeCop, m_iMinNextCrimeScanTime,
                0x50);
VALIDATE_OFFSET(CTaskComplexBeCop, m_pLastPed, 0x58);
VALIDATE_OFFSET(CTaskComplexBeCop, m_pursuitWaitTimer, 0x60);
#pragma GCC diagnostic pop
