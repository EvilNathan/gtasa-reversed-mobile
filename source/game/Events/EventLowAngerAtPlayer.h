#pragma once

#include "EventEditableResponse.h" // canonical base (size 0x18)

// CEventLowAngerAtPlayer — original Event/Events.h:1892 (DWARF,
// byte_size 0x18, inherits CEventEditableResponse), ctor decl
// h:1895, inline virtuals at 0x449FD0, 0x5BF318 and
// 0x5BF62C..0x5BF698. All 6 ledger CEventLowAngerAtPlayer
// symbols are reimplemented in EventLowAngerAtPlayer.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11, verified). Status:
// reversed, NOT yet verified on device. Claims TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// The class has no data members of its own: DWARF byte_size
// equals the 0x18-byte base, CloneEditable allocates 0x18 and
// only runs the base constructor plus the vptr store, and the
// inlined ctor at CMentalState::Process (0x5BB170, call line
// PedIntelligence.cpp:3240) does exactly the same. Layout is
// therefore entirely the inherited CEvent /
// CEventEditableResponse fields, validated below.
//
// Vtable _ZTV22CEventLowAngerAtPlayer @ 0x832C60 (address
// point +0x10), 18 slots TERAMATI from relocations: slot 0
// ~D1/D2 is the shared CEventEditableResponse D2 body
// (0x44C380, empty), 1 ~D0 (0x5BF62C), 2 GetEventType (50),
// 3 GetEventPriority (33), 4 GetLifeTime (0), 5 Clone and
// 10 HasEditableResponse are the CEventEditableResponse
// bodies, 6 AffectsPed, 17 CloneEditable, the rest inherited
// CEvent bodies (incl. slot 11 GetSourceEntity, which
// therefore returns nullptr — there is no source entity).
// Declaration order below (via the bases) reproduces that
// slot order.
//
// The constructor (Events.h:1895, DWARF) has no ledger
// symbol: it is inlined at every call site in the locked
// build (TERAMATI DW_INL_inlined, e.g. CloneEditable at
// 0x5BF678 and CMentalState::Process at 0x5BB170). It is
// therefore defined inline here too, so no C1/C2 symbol is
// emitted. Likewise D1/D2 have no ledger rows of their own:
// slot 0 points at the shared base D2 body; the out-of-line
// defaulted destructor below still emits D1/D2 alongside the
// ledger D0, which is behaviourally identical (empty body
// over the base destructor).
//
// No integration conflict found: no other TU carries an
// asm-labelled external or local stand-in for this class
// (TERAMATI by grep over source/ and tests/; CEventHandler
// only dispatches on event type 50).

class CEventLowAngerAtPlayer : public CEventEditableResponse {
public:
    // Inline in the original (see header note); no arguments,
    // no state of its own beyond the base defaults
    // (accumulated time 0, not persistent, witnessed first
    // hand, task 200, facial -1).
    __attribute__((always_inline)) CEventLowAngerAtPlayer() {}
    ~CEventLowAngerAtPlayer() override; // D1/D2 shared empty
                                         // 0x44C380, D0 0x5BF62C

    int32 GetEventType() const override;     // 0x5BF650, 50
    int32 GetEventPriority() const override; // 0x5BF318, 33
    int32 GetLifeTime() const override;      // 0x5BF658, 0
    // 0x5BF660. Plain re-construction: the editable-response
    // fields reset instead of being copied (quirk TERAMATI).
    CEvent* CloneEditable() const override;
    // 0x449FD0. Bare tail call to CPed::IsAlive(ped): `this`
    // is never consulted and ped is never null-checked
    // (quirks TERAMATI).
    bool AffectsPed(CPed* ped) const override;
};

VALIDATE_SIZE(CEventLowAngerAtPlayer, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventLowAngerAtPlayer, m_iAccumulatedTime, 0x8);
VALIDATE_OFFSET(CEventLowAngerAtPlayer, m_bIsPersistent, 0xC);
VALIDATE_OFFSET(CEventLowAngerAtPlayer, m_bWitnessedFirstHand, 0xD);
VALIDATE_OFFSET(CEventLowAngerAtPlayer, m_iTaskType, 0xE);
VALIDATE_OFFSET(CEventLowAngerAtPlayer, m_iFacialTaskType, 0x10);
#pragma GCC diagnostic pop
