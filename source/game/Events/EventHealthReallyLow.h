#pragma once

#include "EventEditableResponse.h" // canonical base (size 0x18)

// CEventHealthReallyLow — original Event/Events.h:1866 (DWARF,
// byte_size 0x18), inline virtuals at 0x449FC8 and
// 0x5BF300..0x5BF62C. All 6 ledger CEventHealthReallyLow
// symbols are reimplemented in EventHealthReallyLow.cpp from
// the arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11, verified). Status: reversed, NOT
// yet verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// CEventEditableResponse subclass (CloneEditable override,
// Clone/HasEditableResponse inherited from that base, size
// stays the base 0x18): no members of its own. The default
// constructor (Events.h:1869, DWARF) has no ledger symbol: it
// is inlined at every call site in the locked build (TERAMATI
// in CloneEditable and in PedIntelligence.cpp:3222), so it is
// defaulted inline here.
//
// Vtable _ZTV21CEventHealthReallyLow @ 0x832BC0 (address point
// +0x10), 18 slots TERAMATI from relocations: 0 ~D1/D2
// (0x44C380, shared empty CEventEditableResponse body),
// 1 ~D0 (0x5BF5BC), 2 GetEventType (52), 3 GetEventPriority
// (69), 4 GetLifeTime (0), 5 Clone (CEventEditableResponse),
// 6 AffectsPed, 7..9 inherited CEvent bodies,
// 10 HasEditableResponse (CEventEditableResponse), 11..16
// inherited CEvent bodies, 17 CloneEditable. Type 52 is
// EVENT_HEALTH_REALLY_LOW (INFERENSI name).
//
// No integration conflict found: nothing else in source/ or
// tests/ declares or stubs CEventHealthReallyLow (TERAMATI by
// grep).

class CEventHealthReallyLow : public CEventEditableResponse {
public:
    // No own members: size stays the base 0x18.

    CEventHealthReallyLow() = default; // Events.h:1869, inlined,
                                       // no symbol
    ~CEventHealthReallyLow() override; // D1/D2 0x44C380 (shared
                                       // empty body), D0 0x5BF5BC

    int32 GetEventType() const override;     // 0x5BF5E0, 52
    int32 GetEventPriority() const override; // 0x5BF300, 69
    int32 GetLifeTime() const override;      // 0x5BF5E8, 0
    // 0x5BF5F0. Plain re-construction, so the editable-response
    // fields (task 200, facial -1, witnessed-first-hand true)
    // and accumulated time/persistence reset instead of being
    // copied (quirk TERAMATI; the inherited Clone() then copies
    // the editable fields back over). A full event pool makes
    // CEvent::operator new return nullptr and the constructor
    // then writes through it.
    CEvent* CloneEditable() const override;
    // 0x449FC8. Exactly CPed::IsAlive(ped), tail-called: despite
    // the name there is no health test in this body at all
    // (quirk TERAMATI), and ped is passed unchecked, nullptr
    // included.
    bool AffectsPed(CPed* ped) const override;
};

VALIDATE_SIZE(CEventHealthReallyLow, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventHealthReallyLow, m_iAccumulatedTime, 0x8);
VALIDATE_OFFSET(CEventHealthReallyLow, m_bIsPersistent, 0xC);
VALIDATE_OFFSET(CEventHealthReallyLow, m_bWitnessedFirstHand, 0xD);
VALIDATE_OFFSET(CEventHealthReallyLow, m_iTaskType, 0xE);
VALIDATE_OFFSET(CEventHealthReallyLow, m_iFacialTaskType, 0x10);
#pragma GCC diagnostic pop
