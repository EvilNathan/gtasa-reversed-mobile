#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer

// CTaskComplexWaitForBackup — original in
// Task/TaskThreatResponse.cpp (DWARF decl
// Task/TaskThreatResponse.h:108, size 0x40). All 13 ledger
// symbols reimplemented in TaskComplexWaitForBackup.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 602. The ped pauses (202) while waiting for the
// backup ped, leaves its car first if it is in one (704),
// turns to face the aggressor (902 achieve heading), then
// gun-controls the aggressor (1020) until the backup ped is
// within m_fWaitDistance (2D) or the 20 s timer expires;
// either way the next subtask requested is 1302 (finished) —
// or 902 again while the backup is still far away.
// CreateSubTask also builds 202/704/902/1020 directly; any
// other type (incl. 1302) returns nullptr.
//
// Quirks kept (TERAMATI): CreateFirstSubTask sets
// m_timer.m_bIsActive but never clears m_bIsStopped, so a
// stopped timer is restarted (start = now, stopped cleared)
// by the first 1020 CreateNextSubTask instead of expiring;
// an inactive timer skips the expiry check entirely; the
// expiry compare is unsigned (start + duration <= now);
// Clone/CreateTask reset the timer via the ctor; the ctor
// leaves the padding at 0x1C and 0x3A..0x3F untouched;
// CreateNextSubTask dereferences m_pSubTask and (on the
// 202/704/902 paths) m_pAggressorPed without null checks.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CTaskTimer come from
//   TaskComplexFollowNodeRoute.h (the identical CTaskComplex
//   copy in TaskManager.h must not be included in the same
//   TU). CTask comes from TaskAttack.h via it.
// - No other TU references this class yet. The remaining
//   TaskThreatResponse classes (ExtinguishFires,
//   InvestigateDeadPed, ReactToGunAimedAt) are still
//   unmapped; they will share the original header when done.

class CPed;

class CTaskComplexWaitForBackup : public CTaskComplex {
public:
    static const int32 ms_iTimer; // 0x760FD4, 20000

    // Registers a reference on each non-null ped (aggressor
    // first); the timer starts zeroed (inactive).
    CTaskComplexWaitForBackup(CPed* aggressorPed,
                              CPed* backupPed,
                              float waitDistance);
    // 0x665F64 (C1/C2)
    // Cleans up both ped references (aggressor first).
    ~CTaskComplexWaitForBackup() override; // 0x665FFC / D0 0x66604C

    CTask* Clone() const override;      // 0x666E64
    int32 GetTaskType() const override; // 0x666EF0, returns 602
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x6660A4
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x6664A4
    // Returns m_pSubTask unchanged; ped unused (TERAMATI).
    CTask* ControlSubTask(CPed* ped) override;     // 0x66654C
    void Serialize() override;                     // 0x666EF8

    static CTask* CreateTask(); // 0x586D50

    // 202 pause / 704 leave car / 902 achieve heading /
    // 1020 gun control; anything else nullptr (TERAMATI).
    CTask* CreateSubTask(int32 type, CPed* ped); // 0x6662FC

public: // protected in the original (DWARF)
    const float m_fWaitDistance; // 0x18
    uint8 m_pad1C[4];            // 0x1C, untouched by ctor (quirk)
    CPed* m_pAggressorPed;       // 0x20
    CPed* m_pBackupPed;          // 0x28
    CTaskTimer m_timer;          // 0x30
    uint8 m_pad3C[4];            // 0x3C, untouched by ctor (quirk)
};
VALIDATE_SIZE(CTaskComplexWaitForBackup, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexWaitForBackup, m_fWaitDistance, 0x18);
VALIDATE_OFFSET(CTaskComplexWaitForBackup, m_pAggressorPed, 0x20);
VALIDATE_OFFSET(CTaskComplexWaitForBackup, m_pBackupPed, 0x28);
VALIDATE_OFFSET(CTaskComplexWaitForBackup, m_timer, 0x30);
#pragma GCC diagnostic pop
