#pragma once

#include "Event.h" // canonical CEvent

// CEventEditableResponse — original Event/Events.h:218 (DWARF,
// byte_size 0x18), bodies in Event/Events.cpp plus inline
// virtuals at 0x3C115C (Clone) and 0x3C11A8
// (HasEditableResponse). All 14 ledger CEventEditableResponse
// symbols are reimplemented in EventEditableResponse.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11). Status: reversed,
// NOT yet verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// This header is the canonical owner of CEventEditableResponse.
// Integration conflicts (dedupe when integrating, do not edit
// those files from here):
// - Events/EventDamage.h and Events/EventGunShot.h each carry
//   their own external CEventEditableResponse declaration (the
//   former also a non-canonical CEvent); replace both with an
//   include of this header. Their derived destructors declared
//   `override` stay valid against the pure-virtual destructor
//   below, and their CloneEditable overrides stay valid.
// - Events/EventGunAimedAt.h reuses the EventGunShot.h copy.
// - Asm-label externals for this class in Events/EventGroup.cpp,
//   Events/EventHandler.cpp, Peds/GroupEventHandler.cpp,
//   Peds/PedGroupIntelligence.cpp, Peds/PlayerPed.cpp and the
//   test stubs for it must be dropped in favour of this header.
//
// Vtable _ZTV22CEventEditableResponse @ 0x82CC30 (address point
// +0x10), 18 slots TERAMATI from relocations: the 17 CEvent
// slots (0 ~D1/D2 shared empty body 0x44C380, 1 ~D0 trap
// 0x44222C, 2..4 __cxa_pure_virtual, 5 Clone 0x3C115C,
// 10 HasEditableResponse 0x3C11A8, the rest inherited CEvent
// bodies) plus slot 17 CloneEditable (__cxa_pure_virtual).
// Declaration order below reproduces that slot order.
//
// The destructor is pure virtual: D1/D2 @ 0x44C380 are an empty
// ret while D0 @ 0x44222C is a bare `brk #1` trap, which is
// what clang emits for the deleting destructor of a
// pure-virtual destructor (TERAMATI pattern; the pure-ness
// itself is INFERENSI from that trap, as for CEvent).

class CPed;
class CPedGroup;

class CEventEditableResponse : public CEvent {
public:
    // m_iTaskType/m_iFacialTaskType are protected in the
    // original (DWARF Events.h:252-253); public here so
    // VALIDATE_OFFSET and host tests can name them.
    bool m_bWitnessedFirstHand; // 0x0D
    int16 m_iTaskType;          // 0x0E (200 = no response)
    int16 m_iFacialTaskType;    // 0x10
    // 0x12..0x17 tail padding (derived classes start at 0x18)

    CEventEditableResponse();                    // 0x442208
    ~CEventEditableResponse() override = 0;      // D1/D2 0x44C380,
                                                 // D0 trap 0x44222C

    // Slot 5, 0x3C115C. CloneEditable() result is dereferenced
    // with no null check (quirk TERAMATI); the three editable
    // fields are then copied over whatever the clone set.
    CEvent* Clone() const override;
    // Slot 10, 0x3C11A8.
    bool HasEditableResponse() const override;
    // Slot 17, pure virtual.
    virtual CEvent* CloneEditable() const = 0;

    // 0x442230. No-op unless m_iTaskType is still 200; then the
    // decision maker writes m_iTaskType/m_iFacialTaskType.
    // The 1700/1200/300 constants are the inform-friends /
    // inform-group / look-at task types (INFERENSI names from
    // CEventGroup::Add); note the group overload below passes
    // 1200/1700 swapped (quirk TERAMATI).
    void ComputeResponseTaskType(CPed* ped, bool b);
    // 0x441FEC. Group variant: first non-player leader, else
    // first member 0..6, decides; if that yields 200 (or there
    // was nobody), a player leader is asked again (GetLeader
    // is called up to three times, quirk TERAMATI).
    void ComputeResponseTaskType(CPedGroup* group);
    // 0x442318. Asks the decision maker with -1 constants and
    // reports whether the resulting task type equals taskType.
    // m_iTaskType itself is not consulted or written.
    bool ComputeResponseTaskOfType(CPed* ped, int32 taskType) const;
    // 0x4423EC.
    bool WillRespond() const;

    // 0x4423FC. Always returns true, even with no group
    // (quirk TERAMATI). Queues a reset clone for the group.
    bool InformGroup(CPed* ped) const;
    // 0x442488. Returns true iff at least one respected friend
    // was queued a reset clone.
    bool InformRespectedFriends(CPed* ped) const;
    // 0x442668. Always returns true (quirk TERAMATI); gives a
    // reset clone directly to the driver/passengers' event
    // groups and deletes the clone again.
    bool InformVehicleOccupants(CPed* ped) const;
    // 0x44279C. Always returns true (quirk TERAMATI), also
    // when there is no source entity.
    bool TriggerLookAt(CPed* ped) const;
};

VALIDATE_SIZE(CEventEditableResponse, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventEditableResponse, m_bWitnessedFirstHand, 0xD);
VALIDATE_OFFSET(CEventEditableResponse, m_iTaskType, 0xE);
VALIDATE_OFFSET(CEventEditableResponse, m_iFacialTaskType, 0x10);
#pragma GCC diagnostic pop
