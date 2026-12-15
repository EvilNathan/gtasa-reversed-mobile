#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer
                                        // (via TaskAttack.h: CTask)

// CTaskComplexWaitForPed — original in Task/TaskPartner.cpp
// (DWARF decl Task/TaskPartner.h, size 0x40 TERAMATI from the
// Clone allocation). All 11 ledger symbols reimplemented in
// TaskComplexWaitForPed.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary) unless marked INFERENSI /
// BELUM TERBUKTI. Member names are INFERENSI (offsets and
// types TERAMATI; DWARF member names not extracted).
//
// Task type 1213 (0x4BD). The ped stands still (subtask
// CTaskSimpleStandStill, 999999 ms, radius 8.0) until the
// partner ped comes within m_fRadius (3D), the m_timer
// (duration m_iTime) runs out, or the partner dies — the
// last case posts a CEventDeadPed with response task type
// 600 to this ped's event group. While the partner is far
// and m_bFacePed is set, the ped's desired heading
// (+0x6C8, name INFERENSI) is pointed at the partner, but
// only on the first far ControlSubTask: m_iCounter then
// increments (wrapping >9 back to 1, never to 0), so the
// heading is never refreshed again (quirk, TERAMATI). If
// the partner runs a CTaskComplexWalkAlongsidePed (1208),
// the distance is measured to pedMatrix * its m_Offset
// (+0x24) instead of to this ped's position.
//
// Quirks kept (TERAMATI): ctor registers the reference
// unconditionally (even for a null partner) and leaves
// m_iCounter and the padding +0x29..+0x2B/+0x36..+0x3F
// untouched; Clone re-runs the ctor, so the timer resets
// and the counter is whatever the allocation held;
// CreateFirstSubTask returns nullptr for a null partner
// without starting the timer, and does not clear
// m_timer.m_bIsStopped; MakeAbortable always returns true
// and CreateNextSubTask always nullptr; ControlSubTask
// returns nullptr (ending the task) when the partner is
// null, dead, close enough (NaN distance included), or the
// timer has expired (unsigned start+duration <= now);
// a stopped timer is restarted in ControlSubTask, so a
// zero duration then ends the task immediately.
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTaskComplex/CTaskTimer come from
//   TaskComplexFollowNodeRoute.h (the identical CTaskComplex
//   copy in TaskManager.h must not be included in the same
//   TU). CTask/CTaskSimple come from TaskAttack.h via it.
// - TaskComplexBeInCouple.cpp already inline-constructs
//   this class by raw stores; it keeps working against the
//   symbols defined here and can switch to this header.
// - CPed/CEvent are forward-declared only; the .cpp reaches
//   ped fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled
//   names.

class CPed;
class CEvent;

class CTaskComplexWaitForPed : public CTaskComplex {
public:
    CTaskComplexWaitForPed(CPed* ped, float radius, int32 time,
                           uint8 facePed); // 0x65193C (C1/C2)
    ~CTaskComplexWaitForPed() override; // 0x6519AC / D0
                                        // 0x6519EC

    CTask* Clone() const override;      // 0x652D80
    int32 GetTaskType() const override; // 0x652DFC, 1213
    // Always true; arguments unused (TERAMATI).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x651A34
    // Always nullptr (TERAMATI).
    CTask* CreateNextSubTask(CPed* ped) override;     // 0x651A3C
    CTask* CreateFirstSubTask(CPed* ped) override;    // 0x651A44
    CTask* ControlSubTask(CPed* ped) override;        // 0x651AB4

public: // accessibility in the original BELUM TERBUKTI;
        // public here for the host tests.
    CPed* m_pPed;      // 0x18, partner to wait for
    float m_fRadius;   // 0x20
    int32 m_iTime;     // 0x24, timer duration (ms)
    uint8 m_bFacePed;  // 0x28 (bool8, name INFERENSI)
    uint8 m_pad29[3];  // 0x29, untouched (quirk)
    CTaskTimer m_timer; // 0x2C (start/duration/active/stopped)
    int32 m_iCounter;  // 0x38, untouched by ctor (quirk)
    uint8 m_pad3C[4];  // 0x3C, untouched (quirk)
};
VALIDATE_SIZE(CTaskComplexWaitForPed, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexWaitForPed, m_pPed, 0x18);
VALIDATE_OFFSET(CTaskComplexWaitForPed, m_fRadius, 0x20);
VALIDATE_OFFSET(CTaskComplexWaitForPed, m_iTime, 0x24);
VALIDATE_OFFSET(CTaskComplexWaitForPed, m_bFacePed, 0x28);
VALIDATE_OFFSET(CTaskComplexWaitForPed, m_timer, 0x2C);
VALIDATE_OFFSET(CTaskComplexWaitForPed, m_iCounter, 0x38);
#pragma GCC diagnostic pop
