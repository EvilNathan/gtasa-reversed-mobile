#pragma once

#include "../../core/Types.h"
#include "Task.h" // CTask (canonical), CPed forward-declared

// CScriptedBrainTaskStore + CScriptedBrainTaskStoreEntry —
// original in Task/TaskBasic.cpp (DWARF decl TaskBasic.h:3384
// size 0x01, entry TaskBasic.h:3361 size 0x18). All 4 ledger
// symbols reimplemented in ScriptedBrainTaskStore.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Static store of 48 entries (enum
// MAX_SCRIPTED_BRAIN_STORE_SIZE = 48, DWARF TaskBasic.h:3388;
// ms_entries at 0xC9E790). Every method scans from entry 0
// and acts on the FIRST match only. SetTask returns the task
// stored, or nullptr when the store is full (the task is
// deleted then) — DWARF return type CTask* (TaskBasic.h:3398),
// TERAMATI; it is not bool. Declared in DWARF but with no
// ledger symbol in the locked build (TERAMATI): the store
// ctor/dtor (3393/3394), CountTasks (3402) and the entry
// ctor/dtor (3367/3373); only CountTasks/ctor/dtor are
// declared here, never defined, and the entry is left
// trivial so ms_entries stays zero-initialised BSS like the
// original (entry ctor body BELUM TERBUKTI).
//
// Member/enum/ms_entries accessibility: DWARF carries no
// DW_AT_accessibility for them while the methods are marked
// public, i.e. private under clang's DWARF emission
// (TERAMATI). They are public here (repo convention) so
// VALIDATE_OFFSET and the dedupe above can reach them; the
// original must have had a friend or equivalent for the
// store to reach the entry fields (INFERENSI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - RunningScript.cpp declares SetTask locally returning
//   bool (same mangling, so it links, but the declaration is
//   wrong); tests/test_running_script.cpp mirrors it and
//   tests/collision_stubs.cpp weak-stubs SetTask/GetTask/
//   ms_entries — the strong definitions here win.
// - TaskComplexUseScriptedBrain.cpp and
//   TaskComplexUseAttractor.cpp carry a local StoreEntry
//   layout and reach ms_entries via an asm label;
//   PedScriptedTaskRecord.cpp reaches GetTask the same way.
//   Replace those with this header at dedupe.
// - CEntity::RegisterReference/CleanUpOldReference are
//   reached via asm labels in the .cpp (CPed is only
//   forward-declared here; including Core/Entity.h would
//   pull its include web for two calls).

template <typename T>
class SArray;

class CScriptedBrainTaskStoreEntry {
public: // private in the original (see header note)
    CPed* m_pPed;   // 0x00
    char m_name[8]; // 0x08, never touched by the 4 symbols
    CTask* m_pTask; // 0x10
};
VALIDATE_SIZE(CScriptedBrainTaskStoreEntry, 0x18);
VALIDATE_OFFSET(CScriptedBrainTaskStoreEntry, m_pPed, 0x0);
VALIDATE_OFFSET(CScriptedBrainTaskStoreEntry, m_name, 0x8);
VALIDATE_OFFSET(CScriptedBrainTaskStoreEntry, m_pTask, 0x10);

class CScriptedBrainTaskStore {
public: // enum/ms_entries private in the original
    enum { MAX_SCRIPTED_BRAIN_STORE_SIZE = 48 };

    static CScriptedBrainTaskStoreEntry
        ms_entries[MAX_SCRIPTED_BRAIN_STORE_SIZE]; // 0xC9E790

    CScriptedBrainTaskStore();  // DWARF only, no symbol
    ~CScriptedBrainTaskStore(); // DWARF only, no symbol

    // First entry holding task: delete it, clear the entry
    // and clean up the ped reference. A task not in the
    // store is left alive (quirk, TERAMATI). Clear(nullptr)
    // matches the first entry with no task and clears its
    // ped reference (quirk, TERAMATI).
    static void Clear(CTask* task); // 0x5F9598
    // First entry for ped, same clearing. Clear(nullptr)
    // matches the first free entry and deletes its (stale)
    // task (quirk, TERAMATI).
    static void Clear(CPed* ped); // 0x5F4870
    // Replace ped's task (old one deleted), or take the
    // first free entry (ped reference registered; a stale
    // task there is deleted). Full store: the new task is
    // deleted and nullptr returned. Re-setting the task
    // already stored deletes it and stores the dangling
    // pointer (quirks, TERAMATI).
    static CTask* SetTask(CPed* ped, CTask* task); // 0x5F94A0
    // First entry for ped wins, even with a null task;
    // nullptr also when no entry matches (TERAMATI).
    static CTask* GetTask(const CPed* ped); // 0x5F955C

    // DWARF only, no ledger symbol; never defined here.
    static int32 CountTasks(SArray<CTask*>& tasks);
};
VALIDATE_SIZE(CScriptedBrainTaskStore, 0x1);
