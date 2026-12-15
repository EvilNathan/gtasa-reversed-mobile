#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex (via TaskAttack.h: CTask)

// CTaskComplexUseScriptedBrain — original in Task/TaskBasic.cpp
// (DWARF decl Task/TaskBasic.h:3411, size 0x30). All 12 ledger
// symbols (10 unique addresses; C1/C2 and D1/D2 share)
// reimplemented in TaskComplexUseScriptedBrain.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1800. The scripted-brain task for a ped lives in
// CScriptedBrainTaskStore::ms_entries (48 entries of 0x18:
// m_pPed +0x00, m_name[8] +0x08, m_pTask +0x10; DWARF
// TaskBasic.h:3361/3384); the store's Clear(CTask*)/GetTask
// were inlined at every use here, so this file reads/writes
// ms_entries directly and never calls them. CreateFirst/
// CreateNext clone the stored task, or fall back to an inline
// CTaskSimplePause of 2000 when there is none; CreateNext
// returns nullptr instead when the current subtask type is
// 1801. CreateTask is declared in DWARF (TaskBasic.h:3439)
// but has no ledger symbol in the locked build (TERAMATI);
// it is not defined here.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h; the
//   identical copy in TaskManager.h must not be included in
//   the same TU.
// - CScriptedBrainTaskStore/Entry have no header of their own
//   yet; the .cpp carries a minimal DWARF layout for the entry
//   and reaches ms_entries via an asm label. RunningScript.cpp
//   declares the store class locally for SetTask.
// - CPed/CEvent are forward-declared only; the .cpp reaches
//   the event by raw offset/vtable slot (each noted) and other
//   externals via asm labels with the original mangled names.
//   The inline-constructed pause gets its vtable pointer from
//   a weak extern reference to the original vtable symbol, so
//   host tests link without stubbing it.

class CPed;
class CEvent;

class CTaskComplexUseScriptedBrain : public CTaskComplex {
public:
    // strcpy into m_name[8] with no length check (quirk,
    // TERAMATI); padding at 0x21..0x27 is left untouched.
    CTaskComplexUseScriptedBrain(const char* name);
    // 0x5F9604 (C1/C2)
    ~CTaskComplexUseScriptedBrain() override; // 0x5F9648 / D0 0x5F96D4

    // New task with the same name; m_bIsAborting reset and
    // m_pTaskBeingPerformed null (TERAMATI).
    CTask* Clone() const override;     // 0x5FD494
    int32 GetTaskType() const override; // 0x5FD4EC, returns 1800
    // A script-command event (type 32) carrying a task of
    // type 233 sets m_bIsAborting and returns false; anything
    // else forwards to the subtask with no null check on it
    // (quirk, TERAMATI). m_bIsAborting is never read by any
    // of the 12 symbols (TERAMATI).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5F9768
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x5F9804
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x5F9934
    CTask* ControlSubTask(CPed* ped) override;     // 0x5F99D0
    void Serialize() override;                     // 0x5FD4F4

    // Declared in DWARF but no ledger symbol (see header
    // note); declaration only, never defined here.
    static CTask* CreateTask();

public: // protected in the original (DWARF)
    bool m_bIsAborting;              // 0x18
    char m_name[8];                  // 0x19
    // 0x21..0x27 padding
    CTask* m_pTaskBeingPerformed;    // 0x28
};
VALIDATE_SIZE(CTaskComplexUseScriptedBrain, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexUseScriptedBrain, m_bIsAborting, 0x18);
VALIDATE_OFFSET(CTaskComplexUseScriptedBrain, m_name, 0x19);
VALIDATE_OFFSET(CTaskComplexUseScriptedBrain,
                m_pTaskBeingPerformed, 0x28);
#pragma GCC diagnostic pop
