#pragma once

#include "../../core/Types.h"
#include "Event.h"

// CEventGroup — original Event/EventGroup.h:14 (DWARF byte_size
// 0x98), bodies in Event/EventGroup.cpp at 0x44078C..0x441028.
// All 16 ledger CEventGroup symbols are reimplemented in
// EventGroup.cpp from the arm64 disassembly of the locked target
// build (libGTASA.so SHA-256 12527bfd...c6af11).
// Status: reversed, NOT yet verified on device.
// Claims TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Vtable _ZTV11CEventGroup @ 0x82CB58 (address point +0x10) has
// only the destructor pair (D2 0x4407BC, D0 0x440930); no other
// virtuals. CEventGlobalGroup shares the D2 body (ICF) but is a
// different class, not reversed here.
//
// DWARF also declares inline-only GetNumEventsInQueue (h:41),
// CountTasks (h:45), CountEvents (h:46) and GetEvent (h:50);
// they have no ledger symbols (inlined everywhere, INFERENSI)
// and are not declared here.
//
// Integration conflict: local CEventGroup stand-ins elsewhere in
// the repo must be dropped in favour of this header (dedupe when
// integrating; not edited from here).

class CPed;

class CEventGroup {
public:
    enum { MAX_NUM_EVENTS = 16 }; // DWARF EventGroup.h:23

    explicit CEventGroup(CPed* pPed); // 0x44078C
    virtual ~CEventGroup();           // D2 0x4407BC, D0 0x440930

    // 0x4409A4. Returns the stored clone, or nullptr when the
    // event is rejected / the queue already holds 16 events.
    CEvent* Add(CEvent& event, const bool bPersistent);
    void Remove(CEvent* event); // 0x440BC4
    bool HasEventOfType(const CEvent* event) const; // 0x440C10
    CEvent* GetEventOfType(const int type) const;   // 0x440CA4
    bool HasEvent(const CEvent* event) const;       // 0x440D18
    void TickEvents();                              // 0x440D5C
    void Reorganise();                              // 0x440D94
    // 0x440E20. Deletes an event when it is invalid, or when
    // bKeepScriptCommandOnly is set and its type is not 32
    // (script command, INFERENSI); see .cpp truth table.
    void RemoveInvalidEvents(bool bKeepScriptCommandOnly);
    CEvent* GetHighestPriorityEvent() const; // 0x440EC4
    // 0x440830. Deletes every event; with bKeepScriptCommand,
    // the first type-32 event whose task type is 243 survives
    // as the sole remaining event (INFERENSI naming).
    void Flush(const bool bKeepScriptCommand);
    bool HasScriptCommandOfTaskType(const int taskType) const; // 0x440F94

    // DWARF access is protected; public here so VALIDATE_OFFSET
    // and host tests can name the members (layout unchanged).
    CPed* m_pPed;                  // 0x08 (h:53)
    int32 m_iNoOfEvents;           // 0x10 (h:55)
    CEvent* m_events[MAX_NUM_EVENTS]; // 0x18 (h:56)
};

VALIDATE_SIZE(CEventGroup, 0x98);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventGroup, m_pPed, 0x8);
VALIDATE_OFFSET(CEventGroup, m_iNoOfEvents, 0x10);
VALIDATE_OFFSET(CEventGroup, m_events, 0x18);
#pragma GCC diagnostic pop
