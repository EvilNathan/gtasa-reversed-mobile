#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexGangJoinRespond — original in Task/TaskGangs.cpp
// (DWARF decl Task/TaskGangs.h:731, size 0x20). All 12 ledger
// symbols reimplemented in TaskComplexGangJoinRespond.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1219. Subtask types handled/created: 400 (ends
// the task: CreateNextSubTask returns nullptr), 306/307 run
// anim (group 52) once the "gangs" anim block is referenced,
// otherwise a 250 ms stand-still, at most 10 times. The
// "gangs" anim block is referenced while the player is
// far/slow (same inlined gate as the gang leader/follower)
// and released otherwise and in the destructor.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h
//   (the identical CTaskComplex copy in TaskManager.h must
//   not be included in the same TU).
// - CPed is forward-declared only; the .cpp reaches its
//   fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled
//   names.
// - DWARF declares a static CreateTask() (TaskGangs.h:763)
//   but the locked binary emits no such symbol and the
//   ledger has no row for it (TERAMATI); it is declared
//   only below, not defined, so this TU adds no symbol
//   beyond the 12 ledger rows. Whether a factory inlines
//   it is BELUM TERBUKTI.

class CPed;

class CTaskComplexGangJoinRespond : public CTaskComplex {
public:
    // Quirks (TERAMATI): m_attempts and the padding bytes at
    // 0x1A..0x1B are left as whatever the allocation
    // contained; m_response is stored as the full byte.
    explicit CTaskComplexGangJoinRespond(uint8 response);
    // 0x62F724
    ~CTaskComplexGangJoinRespond() override;
    // 0x62F760 / D0 0x62F7AC

    // Clone re-runs the constructor with m_response only, so
    // the clone's m_attempts is uninitialized too (TERAMATI).
    CTask* Clone() const override;      // 0x6313C8
    int32 GetTaskType() const override; // 0x631414, returns 1219
    // Always returns true; ped/priority/event and the
    // subtask are never touched (TERAMATI).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x62F800
    // ped argument is never read; m_pSubTask is dereferenced
    // unconditionally (TERAMATI).
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x62F808
    // ped argument is never read; faces FindPlayerPed(0).
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x62F8C0
    CTask* ControlSubTask(CPed* ped) override;     // 0x62F918
    // Saves GetTaskType() (virtual, called again for the
    // check and a third time on mismatch), then the single
    // m_response byte (TERAMATI).
    void Serialize() override; // 0x63141C
    static CTask* CreateTask(); // declared only, see above

public: // protected in the original (DWARF)
    uint8 m_response;       // 0x18 (bool8)
    uint8 m_animsReferenced; // 0x19 (bool8)
    uint8 m_pad1A[2];       // 0x1A
    int32 m_attempts;       // 0x1C
};
VALIDATE_SIZE(CTaskComplexGangJoinRespond, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexGangJoinRespond, m_response, 0x18);
VALIDATE_OFFSET(CTaskComplexGangJoinRespond, m_animsReferenced,
                0x19);
VALIDATE_OFFSET(CTaskComplexGangJoinRespond, m_attempts, 0x1C);
#pragma GCC diagnostic pop
