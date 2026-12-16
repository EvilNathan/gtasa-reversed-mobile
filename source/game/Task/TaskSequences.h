#pragma once

#include "../../core/Types.h"
#include "TaskComplexSequence.h" // CTaskComplexSequence[64] element

// CTaskSequences — original in Task/TaskBasic.cpp (DWARF decl
// Task/TaskBasic.h:2227, byte_size 1, all-static). All 5 ledger
// symbols reimplemented in TaskSequences.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Registry of the 64 script task sequences: slots 0..31 are the
// non-mission half, 32..63 the mission half (GetAvailableSlot
// picks the half from its argument, TERAMATI). Each slot is a
// CTaskComplexSequence prototype plus an "opened" flag; a slot
// counts as available only when it is not opened AND its first
// prototype subtask is null.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Local stand-ins named CTaskSequences exist in
//   Scripts/TheScripts.cpp (Init only), Scripts/RunningScript.cpp
//   (ms_iActiveSequence + ms_taskSequence as a byte array),
//   Core/Game.cpp / Core/Pools.cpp (asm-label externs for
//   CleanUpForShutdown/Save/Load), Events/EventHandler.cpp,
//   Peds/GroupEventHandler.cpp and Control/MissionCleanup.cpp
//   (asm-label externs for the statics, ms_bIsOpened typed uint8
//   there); replace them with this header at dedupe.
// - CTask here comes from TaskAttack.h (via
//   TaskComplexSequence.h), whose CTask lacks the static
//   CreateTask declared in Task/Task.h; TaskSequences.cpp
//   therefore reaches CTask::CreateTask through an asm label.
//   Including Task.h in the same TU is a class redefinition
//   until the coordinator dedupes the two CTask copies.

class CTaskSequences {
public:
    // DWARF decl TaskBasic.h:2236, no out-of-line symbol in the
    // locked build; declared only. Body BELUM TERBUKTI.
    CTaskSequences();

    // 0xC9CB50, 0x40 bytes BSS (TERAMATI). Element type bool vs
    // uint8 is BELUM TERBUKTI (same size/mangling either way;
    // MissionCleanup.cpp's stand-in uses uint8).
    static bool ms_bIsOpened[64];
    // 0xC9CB90, 64 * 0x70 = 0x1C00 bytes BSS (TERAMATI).
    static CTaskComplexSequence ms_taskSequence[64];
    // 0x88CD98, initial value -1 in .data (TERAMATI).
    static int32 ms_iActiveSequence;

    // 0x5F5154. Writes CTheScripts::ScriptSequenceTaskArray
    // (0x100 bytes, via a malloc'd copy), then ms_bIsOpened
    // (0x40 bytes), then for every sequence/slot either the
    // subtask's GetTaskType() + Serialize() or -1 for an empty
    // slot. See TaskSequences.cpp for the malloc-per-int quirk.
    static void Save();
    // 0x5F5268. Inverse of Save; a slot whose stored type is
    // -1 (or whose CTask::CreateTask() returns nullptr) keeps
    // whatever subtask it already had (quirk, TERAMATI).
    static void Load();
    // 0x5F5320. ms_iActiveSequence = -1, every ms_bIsOpened
    // cleared, every sequence Flush()ed.
    static void Init();
    // 0x5F5380. Like Init but ms_iActiveSequence is left alone
    // (quirk, TERAMATI).
    static void CleanUpForShutdown();
    // 0x5F53D0. First available slot in [0,32) when
    // bIsMission == 0, else in [32,64); -1 when the half is
    // full. Parameter name INFERENSI; the uint8 type is
    // TERAMATI from the mangling (...Eh, not ...Eb).
    static int32 GetAvailableSlot(uint8 bIsMission);
};
VALIDATE_SIZE(CTaskSequences, 0x1);
