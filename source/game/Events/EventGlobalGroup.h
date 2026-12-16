#pragma once

#include "EventGroup.h" // canonical CEventGroup (+ CEvent)

// CEventGlobalGroup — original Event/EventGroup.h:59 (DWARF
// byte_size 0x98, same as the base: no extra members), bodies
// in Event/EventGroup.cpp at 0x4407BC (shared D1/D2) and
// 0x441028..0x441304. All 9 ledger rows (7 unique bodies;
// C1/C2 ctor and D1/D2 dtor share bodies) are reimplemented
// in EventGlobalGroup.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11). Status: reversed, NOT yet verified on
// device. Claims TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Vtable _ZTV17CEventGlobalGroup @ 0x82CB78 (address point
// +0x10) has only the destructor pair (D1/D2 0x4407BC, the
// very body CEventGroup's D2 uses; D0 0x4410CC); no other
// virtuals. The base is public (INFERENSI: callers use the
// inherited Add/Flush through the global group).
//
// Integration conflicts (dedupe when integrating; not edited
// from here): the local CEventGlobalGroup stand-in in
// Core/World.cpp and the CEventGroup*-returning
// GetEventGlobalGroup() declarations in Vehicles/Automobile.h
// and Vehicles/Bike.h must be dropped in favour of this
// header.

class CPed;
class CPedGroup;
class CEntity;
class CVector;

class CEventGlobalGroup : public CEventGroup {
public:
    CEventGlobalGroup();            // 0x441088 C1/C2
    ~CEventGlobalGroup() override;  // D1/D2 0x4407BC, D0 0x4410CC

    // 0x441140. Clones every queued event into the ped's own
    // event group (persistent=false) and deletes the clone;
    // the originals stay queued. Empty queue: ped is never
    // dereferenced (quirk TERAMATI).
    void AddEventsToPed(CPed* ped);
    // 0x4411CC. Same, into the group's intelligence via
    // CPedGroupIntelligence::AddEvent; its bool result is
    // ignored (quirk TERAMATI).
    void AddEventsToGroup(CPedGroup* group);
    // 0x441250. Non-const, entity/pos non-const (mangled
    // signature TERAMATI). Sums CalcSoundLevelIncrement
    // deltas for events whose source is `entity` (or any
    // source when entity is null) and whose level is > 0.
    float GetSoundLevel(CEntity* entity, CVector& pos);
};

// 0x441028. Lazily allocates the singleton on first call and
// never frees it; no guard variable / synchronisation in the
// original (quirk TERAMATI).
CEventGlobalGroup* GetEventGlobalGroup();

VALIDATE_SIZE(CEventGlobalGroup, 0x98);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventGlobalGroup, m_pPed, 0x8);
VALIDATE_OFFSET(CEventGlobalGroup, m_iNoOfEvents, 0x10);
VALIDATE_OFFSET(CEventGlobalGroup, m_events, 0x18);
#pragma GCC diagnostic pop
