#pragma once

#include "EventAcquaintancePed.h" // canonical base; pulls in
                                  // EventEditableResponse.h and
                                  // Event.h transitively

// CEventSeenCop — original Event/Events.h:1603 (DWARF,
// byte_size 0x20), AffectsPed in Event/Events.cpp, the rest
// inline in the header. All 5 ledger CEventSeenCop symbols
// are reimplemented in EventSeenCop.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11, verified). Status: reversed,
// NOT yet verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// The base is CEventAcquaintancePed (TERAMATI: DWARF
// inheritance at Events.h:1603, vtable slots, the
// acquaintance ped at +0x18), NOT CEventEditableResponse
// directly, so Event.h / EventEditableResponse.h are reused
// through EventAcquaintancePed.h and nothing is redefined
// here. No members of its own: the size stays the base 0x20.
//
// Vtable _ZTV13CEventSeenCop @ 0x82E980 (address point
// +0x10), 18 slots TERAMATI from relocations: 0 ~D1/D2
// (folded with CEventAcquaintancePed's at 0x44C2E0, hence
// no D1/D2 ledger symbols), 1 ~D0 (0x44C3C8), 2
// GetEventType (72), 3 GetEventPriority (21), 4
// CEventAcquaintancePed::GetLifeTime (0), 5
// CEventEditableResponse::Clone, 6 AffectsPed (own), 7
// CEventAcquaintancePed::AffectsPedGroup, 8
// CEvent::IsCriminalEvent (inherited false, so seeing a cop
// is not itself a criminal event, quirk TERAMATI), 9
// CEvent::ReportCriminalEvent, 10
// CEventEditableResponse::HasEditableResponse, 11
// CEventAcquaintancePed::GetSourceEntity (the cop ped), 12
// CEventAcquaintancePed::TakesPriorityOver, 13
// CEvent::GetLocalSoundLevel, 14
// CEvent::DoInformVehicleOccupants, 15 CEvent::IsValid, 16
// CEventAcquaintancePed::CanBeInterruptedBySameEvent (true),
// 17 CloneEditable. Type 72 is EVENT_SEEN_COP (INFERENSI
// name).
//
// The constructor (Events.h:1607, DWARF DW_INL_inlined at
// both call sites — CloneEditable here and
// PedIntelligence.cpp:2034 — hence no C1/C2 ledger symbols)
// is kept inline here; it only forwards the cop ped to the
// acquaintance base, which registers the reference.
//
// Integration conflicts (dedupe when integrating, do not
// edit those files from here): Peds/PedAcquaintanceScanner
// .cpp carries a weak asm-labelled vtable external for this
// class and constructs it by hand (base ctor + vptr);
// replace with this header and the real constructor.

class CEventSeenCop : public CEventAcquaintancePed {
public:
    // Inline, Events.h:1607. Param name INFERENSI (DWARF
    // leaves it unnamed); the ped is the seen cop
    // (INFERENSI from the class name and call sites).
    CEventSeenCop(CPed* pAcquaintancePed)
        : CEventAcquaintancePed(pAcquaintancePed) {}
    // D0 0x44C3C8; D1/D2 folded with the base's at 0x44C2E0.
    ~CEventSeenCop() override;

    int32 GetEventType() const override;     // 0x44C450, 72
    int32 GetEventPriority() const override; // 0x44C458, 21
    // 0x44C460. Through the plain ctor, so the accumulated
    // time, persistence and editable-response fields reset
    // instead of being copied (quirk TERAMATI); the
    // inherited Clone() copies the editable fields back
    // over. A full event pool makes operator new return
    // nullptr and the inlined ctor then writes through it.
    CEvent* CloneEditable() const override;
    // 0x4484A8. Gate-for-gate the base acquaintance
    // AffectsPed, duplicated rather than called (TERAMATI):
    // null cop ped, ped on fire (ped+0x900), either ped dead
    // or same group all mean it does not affect. No cop-ness
    // of the acquaintance ped is checked here (quirk
    // TERAMATI; that is the caller's job, INFERENSI).
    bool AffectsPed(CPed* ped) const override;
};

VALIDATE_SIZE(CEventSeenCop, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
// Inherited layout, re-validated through the derived class.
VALIDATE_OFFSET(CEventSeenCop, m_iAccumulatedTime, 0x8);
VALIDATE_OFFSET(CEventSeenCop, m_bIsPersistent, 0xC);
VALIDATE_OFFSET(CEventSeenCop, m_bWitnessedFirstHand, 0xD);
VALIDATE_OFFSET(CEventSeenCop, m_iTaskType, 0xE);
VALIDATE_OFFSET(CEventSeenCop, m_iFacialTaskType, 0x10);
VALIDATE_OFFSET(CEventSeenCop, m_pAcquaintancePed, 0x18);
#pragma GCC diagnostic pop
