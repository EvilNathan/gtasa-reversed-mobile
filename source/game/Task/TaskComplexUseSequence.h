#pragma once

#include "../../core/Types.h"
#include "TaskComplexSequence.h" // CTaskComplex, CTaskComplexSequence

// CTaskComplexUseSequence — original in Task/TaskBasic.cpp
// (DWARF decl Task/TaskBasic.h:3224, size 0x28). All 13 ledger
// symbols reimplemented in TaskComplexUseSequence.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 275 (0x113). A lightweight handle on one of the 64
// CTaskSequences::ms_taskSequence prototypes (stride 0x70,
// array size 0x1C00 TERAMATI): the ctor bumps that sequence's
// m_iRefCount, the dtor drops it and Flush()es the sequence
// when the count reaches 0 and m_bCanBeEmptied is set.
// CreateFirst/CreateNextSubTask clone prototypes out of the
// referenced sequence using this task's own progress counters
// (m_iProgress1/m_iRepeatProgress), mirroring the inlined
// CTaskComplexSequence logic. m_iProgress2 is handed down to a
// nested CTaskComplexUseSequence subtask (type 275) by
// CreateFirstSubTask, which then resets the child's
// m_iProgress2 to -1.
//
// Quirks kept (TERAMATI): the ctor/Clone increment
// ms_taskSequence[m_id].m_iRefCount with no m_id == -1 check
// (index -1); MakeAbortable's damage path likewise releases
// without the -1 check the dtor has; Clone does not copy
// m_iRepeatProgress; CreateTask does not restore it either.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h via
//   TaskComplexSequence.h (the identical copy in TaskManager.h
//   must not be included in the same TU).
// - Peds/GroupEventHandler.cpp and Events/EventHandler.cpp
//   reach the ctor through asm-label externs; point them at
//   this header. tests/collision_stubs.cpp carries a weak
//   inert stub of the ctor that this definition supersedes.
// - DWARF also declares inline-only GetProgress1/GetProgress2/
//   SetProgress with no ledger symbol; not declared here —
//   BELUM TERBUKTI bodies, add when a caller needs them.

class CPed;
class CEvent;

class CTaskComplexUseSequence : public CTaskComplex {
public:
    explicit CTaskComplexUseSequence(int32 id); // 0x5F8F34 (C1/C2)
    ~CTaskComplexUseSequence() override; // 0x5F8F98 / D0 0x5F900C

    CTask* Clone() const override;      // 0x5FD134
    int32 GetTaskType() const override; // 0x5FD1BC, returns 275
    // Forwards to m_pSubTask with no null check; on a
    // successful abort by a damage event (type 9, bytes at
    // +0x48 and +0x0D set — CEventDamage fields, INFERENSI)
    // releases the sequence and sets m_id = -1.
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5F9088
    CTask* CreateNextSubTask(CPed* ped) override;     // 0x5F913C
    CTask* CreateFirstSubTask(CPed* ped) override;    // 0x5F9208
    // Returns m_pSubTask unchanged; ped unused (TERAMATI).
    CTask* ControlSubTask(CPed* ped) override;        // 0x5F92A0
    void Serialize() override;                        // 0x5FD1C4

    static CTask* CreateTask(); // 0x585788

public: // protected in the original (INFERENSI)
    int32 m_id;              // 0x18, index into ms_taskSequence
    int32 m_iProgress1;      // 0x1C
    int32 m_iProgress2;      // 0x20, -1 = none
    int32 m_iRepeatProgress; // 0x24
};
VALIDATE_SIZE(CTaskComplexUseSequence, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexUseSequence, m_id, 0x18);
VALIDATE_OFFSET(CTaskComplexUseSequence, m_iProgress1, 0x1C);
VALIDATE_OFFSET(CTaskComplexUseSequence, m_iProgress2, 0x20);
VALIDATE_OFFSET(CTaskComplexUseSequence, m_iRepeatProgress, 0x24);
#pragma GCC diagnostic pop
