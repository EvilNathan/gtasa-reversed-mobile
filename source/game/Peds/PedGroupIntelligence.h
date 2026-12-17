#pragma once

#include "../../core/Types.h"

// CPedGroupIntelligence — original in Peds/PedGroup.cpp, decl
// Peds/PedGroup.h:266 (DWARF, size 0x438). All 36 ledger rows
// (34 unique bodies; C1/C2 ctor and D1/D2 dtor share bodies)
// reimplemented in PedGroupIntelligence.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (dedupe when integrating; do not edit
// those files from here):
// - CPedTaskPair (DWARF PedAttractor.h:13, size 0x20) is
//   defined here because the four pair arrays are members by
//   value. Its Flush() is external (not yet reversed).
// - CPed/CPedGroup/CTask/CEvent/CEventGroupEvent/CTaskAllocator/
//   CPedGroupDefaultTaskAllocator are forward-declared only;
//   fields reached by raw offset in the .cpp (CPedGroup
//   m_membership.m_pMembers at +0x18, CEventGroupEvent m_pEvent
//   at +0x18, CEntity type byte at +0x5A) and virtuals by
//   vtable slot. Placeholder definitions of some of these in
//   other repo headers must be merged with real ones later.

class CPed;
class CPedGroup;
class CTask;
class CEvent;
class CEventGroupEvent;
class CTaskAllocator;
class CPedGroupDefaultTaskAllocator;

class CPedTaskPair {
public:
    CPed* m_pPed;     // 0x00
    CTask* m_pTask;   // 0x08
    int32 m_iSlot;    // 0x10
    int32 m_matchID;  // 0x14
    bool m_bUsedTask; // 0x18

    CPedTaskPair()
        : m_pPed(nullptr), m_pTask(nullptr), m_iSlot(-1),
          m_matchID(0), m_bUsedTask(false) {} // TERAMATI 0x5AC8C0: mov w8,-1; str x8,[pair+0x10] => slot=-1, matchID=0
    void Flush(); // external, 0x59F838, not yet reversed
};

VALIDATE_SIZE(CPedTaskPair, 0x20);
VALIDATE_OFFSET(CPedTaskPair, m_pPed, 0x0);
VALIDATE_OFFSET(CPedTaskPair, m_pTask, 0x8);
VALIDATE_OFFSET(CPedTaskPair, m_iSlot, 0x10);
VALIDATE_OFFSET(CPedTaskPair, m_matchID, 0x14);
VALIDATE_OFFSET(CPedTaskPair, m_bUsedTask, 0x18);

class CPedGroupIntelligence {
public:
    CPedGroup* m_pPedGroup;                              // 0x000
    CEventGroupEvent* m_pCurrentEvent;                   // 0x008
    CEventGroupEvent* m_pHighestPriorityEvent;           // 0x010
    CPedTaskPair m_pedTaskPairs[8];                      // 0x018
    CPedTaskPair m_secondaryPedTaskPairs[8];             // 0x118
    CPedTaskPair m_scriptCommandPedTaskPairs[8];         // 0x218
    CPedTaskPair m_defaultPedTaskPairs[8];               // 0x318
    const CPedGroupDefaultTaskAllocator* m_pDefaultTaskAllocator; // 0x418
    CTaskAllocator* m_pPrimaryTaskAllocator;             // 0x420
    CTaskAllocator* m_pEventResponseTaskAllocator;       // 0x428
    int32 m_iDecisionMaker;                              // 0x430
    int32 m_iSequenceTaskID;                             // 0x434

    // Ledger symbols in address order.
    CPedGroupIntelligence();                             // 0x5AC824 C1/C2
    ~CPedGroupIntelligence();                            // 0x5ACAC8 D1/D2
    void Flush();                                        // 0x5ACACC
    void SetGroupDecisionMakerType(int32);               // 0x5ACC8C
    void SetDefaultTaskAllocatorType(int32);             // 0x5ACC94
    void SetDefaultTaskAllocator(const CPedGroupDefaultTaskAllocator*); // 0x5ACD00
    void ComputeDefaultTasks(CPed*);                     // 0x5ACD50
    void SetPrimaryTaskAllocator(CTaskAllocator*);       // 0x5ACDA0
    void SetEventResponseTaskAllocator(CTaskAllocator*); // 0x5ACDD8
    bool AddEvent(CEvent&);                              // 0x5ACE10
    void SetEventResponseTask(CPed*, bool, const CTask&, bool, const CTask&, int32); // 0x5ACF80
    void SetTask(CPed*, const CTask&, CPedTaskPair*, int32, bool); // 0x5AD008
    void SetScriptCommandTask(CPed*, const CTask&);      // 0x5AD188
    void SetDefaultTask(CPed*, const CTask&);            // 0x5AD27C
    void SetTask(int32, const CTask&, CPedTaskPair*, int32, bool); // 0x5AD28C
    CTask* GetTaskMain(CPed*) const;                     // 0x5AD374
    CTask* GetTask(CPed*, const CPedTaskPair*) const;    // 0x5AD584
    CTask* GetTaskSecondary(CPed*) const;                // 0x5AD634
    int32 GetTaskSecondarySlot(CPed*) const;             // 0x5AD6E4
    int32 GetTaskSlot(CPed*, const CPedTaskPair*) const; // 0x5AD794
    CTask* GetTaskScriptCommand(CPed*) const;            // 0x5AD844
    CTask* GetTaskDefault(CPed*) const;                  // 0x5AD8F4
    bool ReportFinishedTask(const CPed*, const CTask&);  // 0x5AD9A4
    bool ReportFinishedTask(const CPed*, const CTask&, CPedTaskPair*); // 0x5ADBA4
    void ReportAllTasksFinished();                       // 0x5ADC54
    void ReportAllTasksFinished(CPedTaskPair*);          // 0x5ADC84
    void ReportAllBarScriptTasksFinished();              // 0x5ADD60
    bool IsGroupResponding() const;                      // 0x5ADD88
    bool IsCurrentEventValid() const;                    // 0x5ADE98
    void ComputeScriptCommandTasks();                    // 0x5ADF94
    void ProcessIgnorePlayerGroup();                     // 0x5AE264
    void FlushTasks(CPedTaskPair*, CPed*);               // 0x5AE4BC
    void Process();                                      // 0x5AE61C
    void ComputeEventResponseTasks();                    // 0x5AEA78
};

VALIDATE_SIZE(CPedGroupIntelligence, 0x438);
VALIDATE_OFFSET(CPedGroupIntelligence, m_pPedGroup, 0x0);
VALIDATE_OFFSET(CPedGroupIntelligence, m_pCurrentEvent, 0x8);
VALIDATE_OFFSET(CPedGroupIntelligence, m_pHighestPriorityEvent, 0x10);
VALIDATE_OFFSET(CPedGroupIntelligence, m_pedTaskPairs, 0x18);
VALIDATE_OFFSET(CPedGroupIntelligence, m_secondaryPedTaskPairs, 0x118);
VALIDATE_OFFSET(CPedGroupIntelligence, m_scriptCommandPedTaskPairs, 0x218);
VALIDATE_OFFSET(CPedGroupIntelligence, m_defaultPedTaskPairs, 0x318);
VALIDATE_OFFSET(CPedGroupIntelligence, m_pDefaultTaskAllocator, 0x418);
VALIDATE_OFFSET(CPedGroupIntelligence, m_pPrimaryTaskAllocator, 0x420);
VALIDATE_OFFSET(CPedGroupIntelligence, m_pEventResponseTaskAllocator, 0x428);
VALIDATE_OFFSET(CPedGroupIntelligence, m_iDecisionMaker, 0x430);
VALIDATE_OFFSET(CPedGroupIntelligence, m_iSequenceTaskID, 0x434);
