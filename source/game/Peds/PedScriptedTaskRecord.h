#pragma once

#include "PedScriptedTaskRecordData.h" // canonical record data

// CPedScriptedTaskRecord — original decl Peds/PedTaskRecord.h:58
// (DWARF, byte_size 1, all-static), bodies in
// Peds/PedTaskRecord.cpp plus Save/Load in
// SaveLoad/savegame_overlay.cpp. All 8 ledger rows for this
// class are reimplemented in PedScriptedTaskRecord.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11). Status: reversed, NOT verified on
// device. Claims TERAMATI (DWARF/disassembly) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// ms_scriptedTasks is 5120 bytes (symbol size TERAMATI) =
// 128 records of 0x28. Record layout/status values live in
// PedScriptedTaskRecordData.h (already reversed); Process also
// writes status 1 (active primary task, INFERENSI), 2 (other
// primary slot, INFERENSI) and 6 (secondary task, INFERENSI).
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here): local stand-ins in Core/World.cpp
// (Process only), Scripts/RunningScript.cpp (ms_scriptedTasks
// as uint8[] + GetVacantSlot, records reached by stride 40),
// Peds/PedIntelligence.cpp / Events/EventHandler.cpp /
// Core/Pools.cpp (asm-labelled Process /
// GetRecordAssociatedWithEvent / Save / Load) and
// tests/collision_stubs.cpp weak stubs for Process,
// GetRecordAssociatedWithEvent, GetVacantSlot, Save, Load and
// ms_scriptedTasks (sized 0x1000 there, really 5120).

class CPedScriptedTaskRecord {
public:
    static CPedScriptedTaskRecordData ms_scriptedTasks[128];

    static void Save();    // 0x57B57C
    static void Load();    // 0x57C4E4
    // First record whose event/task/ped are all null (status
    // and script command ignored, quirk TERAMATI), else -1.
    static int32 GetVacantSlot(); // 0x5BFFD0
    // First record with a matching pointer; nullptr matches
    // the first empty slot (quirk TERAMATI).
    static CPedScriptedTaskRecordData*
    GetRecordAssociatedWithEvent(CEventScriptCommand* event); // 0x5C0018
    static CPedScriptedTaskRecordData*
    GetRecordAssociatedWithTask(CTask* task); // 0x5C004C
    static void Process();                    // 0x5C0080
    // Status of the first record for ped whose script command
    // matches (or any, when scriptCommand == -1), else -1.
    static int32 GetStatus(const CPed* ped,
                           int32 scriptCommand); // 0x5C0204
    // True when any record points at ped (return type bool
    // INFERENSI from the `and w0, w8, #1` epilogue).
    static bool GetStatus(const CPed* ped); // 0x5C0254

    // Declared in DWARF (h:67) but no symbol in the locked
    // build; declared only so the 8 ledger symbols stay exact.
    CPedScriptedTaskRecord();
};

VALIDATE_SIZE(CPedScriptedTaskRecord, 0x1);
