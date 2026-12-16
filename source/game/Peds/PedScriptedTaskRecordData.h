#pragma once

#include "../../core/Types.h"
#include "../Task/Task.h" // canonical CTask

// CPedScriptedTaskRecordData — original decl
// Peds/PedTaskRecord.h:10, bodies in Peds/PedTaskRecord.cpp
// (DWARF). All 9 ledger rows (8 unique bodies; C1/C2 ctor share
// 0x5BFD58) are reimplemented in PedScriptedTaskRecordData.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11). Status: reversed,
// NOT yet verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// DWARF carries no member DIEs for this class; offsets/types
// below are TERAMATI from ctor/Flush/Set/Associate accesses
// (and, for context only, CPedScriptedTaskRecord::Process /
// GetStatus / GetVacantSlot, which are NOT in this TU).
// Member names are INFERENSI. Whether the pointer members are
// const-qualified in the original is BELUM TERBUKTI: Set takes
// const event/task pointers and stores them unchanged, so the
// const is dropped here (quirk kept).
//
// m_iStatus values TERAMATI: 0 = associated with event,
// 1 = associated with task, 3 = vacant (ctor/Flush),
// 4 = group task, 5 = attractor script task. Process also
// writes 2 and 6 (meaning BELUM TERBUKTI, not written here).
// Enumerator names, if any, are BELUM TERBUKTI, so the field
// stays a plain int32.
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here):
// - Scripts/RunningScript.cpp carries a local stand-in
//   CPedScriptedTaskRecordData (methods only, records reached
//   as ms_scriptedTasks + slot * 40); drop it for this header.
// - Events/EventScriptCommand.h defines its own duplicate
//   CTask, so it cannot be included together with Task/Task.h
//   (included above); CEventScriptCommand is therefore only
//   forward-declared here. Dedupe that CTask into Task.h.

class CPed;               // canonical definition in Peds/Ped.h
class CEventScriptCommand; // canonical in Events/EventScriptCommand.h

class CPedScriptedTaskRecordData {
public:
    int32 m_iScriptCommand;        // 0x00, -1 when vacant (name INFERENSI)
    // 0x04..0x07 padding (never written, quirk TERAMATI)
    CEventScriptCommand* m_pEvent; // 0x08
    CTask* m_pTask;                // 0x10
    CPed* m_pPed;                  // 0x18, reference-registered
    int32 m_iStatus;               // 0x20 (name INFERENSI)
    // 0x24..0x27 tail padding (never written, quirk TERAMATI)

    CPedScriptedTaskRecordData(); // C1/C2 0x5BFD58
    void Flush();                 // 0x5BFD74
    void Set(CPed* ped, int32 scriptCommand,
             const CEventScriptCommand* event); // 0x5BFDB8, status 0
    void Set(CPed* ped, int32 scriptCommand,
             const CTask* task);                // 0x5BFE34, status 1
    void SetAsAttractorScriptTask(CPed* ped, int32 scriptCommand,
                                  const CTask* task); // 0x5BFEB4, status 5
    void SetAsGroupTask(CPed* ped, int32 scriptCommand,
                        const CTask* task); // 0x5BFF34, status 4
    void AssociateWithEvent(CEventScriptCommand* event); // 0x5BFFB4
    void AssociateWithTask(CTask* task);                 // 0x5BFFC0
};

VALIDATE_SIZE(CPedScriptedTaskRecordData, 0x28);
VALIDATE_OFFSET(CPedScriptedTaskRecordData, m_iScriptCommand, 0x0);
VALIDATE_OFFSET(CPedScriptedTaskRecordData, m_pEvent, 0x8);
VALIDATE_OFFSET(CPedScriptedTaskRecordData, m_pTask, 0x10);
VALIDATE_OFFSET(CPedScriptedTaskRecordData, m_pPed, 0x18);
VALIDATE_OFFSET(CPedScriptedTaskRecordData, m_iStatus, 0x20);
