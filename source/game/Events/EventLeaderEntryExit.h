#pragma once

#include "EventAreaCodes.h" // canonical CEventAreaCodes (+ CEvent)

// CEventLeaderEntryExit — original Event/Events.h:3243
// (DWARF, byte_size 0x18), bodies in Event/Events.cpp
// (0x44BD1C..0x44BD64) plus inline virtuals at
// 0x44C568..0x44C6E8. All 7 ledger CEventLeaderEntryExit
// symbols are reimplemented in EventLeaderEntryExit.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11, verified).
// Status: reversed, NOT yet verified on device. Claims
// TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Base is CEventAreaCodes (DWARF inheritance, public), NOT
// CEventEditableResponse: there is no CloneEditable slot
// and HasEditableResponse stays the CEvent body (false).
// The class adds no members of its own; the leader ped is
// the inherited CEventAreaCodes::m_pTargetPed at 0x10.
//
// Vtable _ZTV21CEventLeaderEntryExit @ 0x82EA20 (address
// point +0x10), 17 slots TERAMATI from relocations:
// 0 ~D1/D2 (folded onto CEventAreaCodes::~CEventAreaCodes
// 0x44C330 in the locked build — identical body, so no own
// D1/D2 ledger symbol), 1 ~D0 (0x44C568), 2 GetEventType
// (77), 3 CEventAreaCodes::GetEventPriority (55, inherited),
// 4 GetLifeTime (0), 5 Clone, 6 CEventAreaCodes::AffectsPed
// (inherited), 7 AffectsPedGroup, 8 CEvent::IsCriminalEvent,
// 9 CEvent::ReportCriminalEvent, 10 CEvent::HasEditableResponse,
// 11 CEvent::GetSourceEntity (inherited, returns nullptr —
// the leader ped is NOT the source entity, quirk),
// 12 TakesPriorityOver, 13 CEvent::GetLocalSoundLevel,
// 14 CEvent::DoInformVehicleOccupants, 15 CEvent::IsValid
// (all inherited), 16 CanBeInterruptedBySameEvent.
// Declaration order below (via the bases) reproduces that
// slot order.
//
// The constructor (Events.h:3247, DWARF) has no ledger
// symbol: it is inlined at every call site in the locked
// build (TERAMATI inline instances inside Clone at
// 0x44C698 and in Control/entryexits.cpp). It is therefore
// defined inline here too, so no C1/C2 symbol is emitted;
// it only forwards the ped to CEventAreaCodes, which
// registers a reference on a non-null ped.
//
// Integration conflicts (dedupe when integrating, do not
// edit those files from here): the weak vtable reference
// ext_vtableEventLeaderEntryExit in Control/EntryExit.cpp
// (which hand-constructs this event by overwriting a
// CEventAreaCodes vtable) and the matching stub in
// tests/test_entry_exit.cpp must give way to this header
// and the real vtable once this TU is linked in.

class CEventLeaderEntryExit : public CEventAreaCodes {
public:
    // Inline in the original (see header note). Param name
    // INFERENSI (DWARF leaves it unnamed).
    __attribute__((always_inline))
    CEventLeaderEntryExit(CPed* pTargetPed)
        : CEventAreaCodes(pTargetPed) {}
    ~CEventLeaderEntryExit() override; // D1/D2 folded onto
        // CEventAreaCodes D2 0x44C330, D0 0x44C568

    int32 GetEventType() const override; // 0x44C5F0, 77
    int32 GetLifeTime() const override;  // 0x44C600, 0
    // 0x44C608. Through the plain (inlined) ctor, so
    // accumulated time / persistence reset instead of being
    // copied; a full event pool makes CEvent::operator new
    // return nullptr and the inlined ctor then writes
    // through it (quirk TERAMATI, same pattern as the base).
    CEvent* Clone() const override;
    // 0x44BD24. True iff m_pTargetPed is non-null and is
    // the group's leader (CPedGroupMembership::GetLeader
    // on group +0x10). See EventLeaderEntryExit.cpp.
    bool AffectsPedGroup(CPedGroup* group) const override;
    // 0x44BD1C. Always true, whatever the other event is
    // (quirk TERAMATI).
    bool TakesPriorityOver(const CEvent& other) const override;
    // 0x44C6E0. Always true (TERAMATI).
    bool CanBeInterruptedBySameEvent() const override;
};

VALIDATE_SIZE(CEventLeaderEntryExit, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
// No own members: the only field is the inherited one.
VALIDATE_OFFSET(CEventLeaderEntryExit, m_pTargetPed, 0x10);
#pragma GCC diagnostic pop
