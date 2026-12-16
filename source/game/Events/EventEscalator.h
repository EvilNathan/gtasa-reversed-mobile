#pragma once

#include "Event.h" // canonical CEvent

// CEventEscalator — original Event/Events.h:3356 (DWARF,
// byte_size 0x10), bodies in Event/Events.cpp (AffectsPed,
// TakesPriorityOver) plus inline virtuals at 0x5BF2D0 and
// 0x5BF788..0x5BF7FC. All 7 ledger CEventEscalator symbols
// are reimplemented in EventEscalator.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11, verified). Status: reversed,
// NOT yet verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Direct CEvent subclass (DWARF containing type CEvent),
// NOT CEventEditableResponse: no own members at all, Clone
// is its own slot-5 body (calls CEvent::CEvent directly) and
// HasEditableResponse stays the inherited CEvent false.
//
// Vtable _ZTV15CEventEscalator @ 0x832E38 (address point
// +0x10), 17 slots TERAMATI from relocations: 0 ~D1/D2
// (0x44C380, CEvent::~CEvent shared empty body — no own
// D1/D2 symbol exists in the locked build; the implicit
// destructor folds onto the base body, INFERENSI
// mechanism), 1 ~D0 (0x5BF788), 2 GetEventType (74),
// 3 GetEventPriority (56), 4 GetLifeTime (0), 5 Clone,
// 6 AffectsPed, 7..11 inherited CEvent bodies,
// 12 TakesPriorityOver, 13..16 inherited CEvent bodies.
// No new slots. Type 74 is EVENT_ESCALATOR (INFERENSI name).
//
// The constructor has no ledger symbol: DWARF shows it
// artificial and inlined at every call site (e.g. Clone at
// Events.h:3363, PedIntelligence.cpp:3887). It is therefore
// defaulted inline here too, so no C1/C2 symbol is emitted
// by this header (same pattern as
// CEventLeaderExitedCarAsDriver).
//
// No integration conflicts found: nothing else in source/
// or tests/ declares or stubs CEventEscalator (TERAMATI by
// grep at reversal time).

class CEventEscalator : public CEvent {
public:
    // No own members: size stays the CEvent 0x10.

    CEventEscalator() = default; // inline only, see above
    // D0 0x5BF788 (weak, inline in the original); D1/D2
    // share the CEvent empty body 0x44C380.
    ~CEventEscalator() override {}

    int32 GetEventType() const override;     // 0x5BF7AC, 74
    int32 GetEventPriority() const override; // 0x5BF2D0, 56
    int32 GetLifeTime() const override;      // 0x5BF7B4, 0
    // 0x5BF7BC. Plain new + ctor, so m_iAccumulatedTime and
    // m_bIsPersistent reset instead of being copied (quirk
    // TERAMATI). A full event pool makes CEvent::operator
    // new return nullptr and the inlined ctor then writes
    // through it (same pattern as the other events).
    CEvent* Clone() const override;
    // 0x44BFB0. True only for a living non-player ped whose
    // entity-standing-on (ped+0x6F8) has model index
    // MI_ESCALATORSTEP or MI_ESCALATORSTEP8. The ped pointer
    // is dereferenced unchecked (quirk TERAMATI).
    bool AffectsPed(CPed* ped) const override;
    // 0x44C028. True iff the other event's type differs
    // from this event's type — priority is not consulted
    // at all (quirk TERAMATI). The other event is asked
    // first, then this one, both through the vtable.
    bool TakesPriorityOver(const CEvent& other) const override;
};

VALIDATE_SIZE(CEventEscalator, 0x10);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventEscalator, m_iAccumulatedTime, 0x8);
VALIDATE_OFFSET(CEventEscalator, m_bIsPersistent, 0xC);
#pragma GCC diagnostic pop
