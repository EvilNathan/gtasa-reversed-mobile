#pragma once

#include "EventEditableResponse.h" // canonical base (size 0x18)

// CEventHealthLow — original Event/Events.h:1841 (DWARF,
// byte_size 0x18), bodies in Event/Events.cpp (AffectsPed)
// plus inline virtuals at 0x5BF310 and 0x5BF54C..0x5BF5BC.
// All 6 ledger CEventHealthLow symbols are reimplemented in
// EventHealthLow.cpp from the arm64 disassembly of the locked
// target build (libGTASA.so SHA-256 12527bfd...c6af11,
// verified). Status: reversed, NOT yet verified on device.
// Claims TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// CEventEditableResponse subclass (TERAMATI: CloneEditable
// runs the CEventEditableResponse constructor, vtable has
// the 18 editable-response slots, size stays the base 0x18):
// no members of its own. The default constructor
// (Events.h:1844, DWARF) has no ledger symbol: it is inlined
// at every call site in the locked build (TERAMATI in
// CloneEditable and in PedIntelligence.cpp:3184), so it is
// defaulted inline here.
//
// Vtable _ZTV15CEventHealthLow @ 0x832B20 (address point
// +0x10), 18 slots TERAMATI from relocations: 0 ~D1/D2
// (0x44C380, shared empty body), 1 ~D0 (0x5BF54C),
// 2 GetEventType (53), 3 GetEventPriority (68),
// 4 GetLifeTime (0), 5 Clone and 10 HasEditableResponse
// (CEventEditableResponse bodies), 6 AffectsPed,
// 7..9/11..16 inherited CEvent bodies, 17 CloneEditable.
// Type 53 is EVENT_HEALTH_LOW (INFERENSI name).
//
// No integration conflict found: no other TU carries an
// asm-labelled external or local stand-in for this class
// (TERAMATI by grep over source/ and tests/).

class CEventHealthLow : public CEventEditableResponse {
public:
    CEventHealthLow() = default; // Events.h:1844, inlined,
                                 // no symbol
    ~CEventHealthLow() override; // D1/D2 0x44C380 (shared
                                 // empty body), D0 0x5BF54C

    int32 GetEventType() const override;     // 0x5BF570, 53
    int32 GetEventPriority() const override; // 0x5BF310, 68
    int32 GetLifeTime() const override;      // 0x5BF578, 0
    // 0x5BF580. Plain re-construction, so the accumulated
    // time, persistence and editable-response fields reset
    // instead of being copied (quirk TERAMATI); the inherited
    // Clone() then copies the editable fields back over.
    // A full event pool makes operator new return nullptr
    // and the constructor then writes through it.
    CEvent* CloneEditable() const override;
    // 0x449FC0. Exactly ped->IsAlive(), tail-called: the
    // event itself never checks the ped's health (that is
    // the caller's job, INFERENSI). ped is not null-checked
    // (TERAMATI).
    bool AffectsPed(CPed* ped) const override;
};

VALIDATE_SIZE(CEventHealthLow, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
// Inherited layout, re-validated through the derived class.
VALIDATE_OFFSET(CEventHealthLow, m_iAccumulatedTime, 0x8);
VALIDATE_OFFSET(CEventHealthLow, m_bIsPersistent, 0xC);
VALIDATE_OFFSET(CEventHealthLow, m_bWitnessedFirstHand, 0xD);
VALIDATE_OFFSET(CEventHealthLow, m_iTaskType, 0xE);
VALIDATE_OFFSET(CEventHealthLow, m_iFacialTaskType, 0x10);
#pragma GCC diagnostic pop
