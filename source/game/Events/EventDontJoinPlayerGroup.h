#pragma once

#include "Event.h" // canonical CEvent

// CEventDontJoinPlayerGroup — original Event/events.h:2507
// (DWARF, byte_size 0x18), ctor decl h:2510, dtor h:2521,
// inline virtuals h:2529-2533, member h:2538. All 7 ledger
// CEventDontJoinPlayerGroup symbols are reimplemented in
// EventDontJoinPlayerGroup.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11). Status: reversed, NOT yet verified on
// device. Claims TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Direct CEvent subclass (DWARF inheritance), NOT
// CEventEditableResponse: no editable-response fields, Clone
// is its own slot-5 body and HasEditableResponse stays the
// inherited CEvent false. The ctor has no ledger symbol: in
// the original it is inline-only (DWARF DW_INL_inlined, seen
// inlined in CEventDontJoinPlayerGroup::Clone at 0x5C9B64 and
// in CPlayerPed::MakeThisPedJoinOurGroup at 0x5C8258, where
// m_pPed is the player ped itself); it is defined out-of-line
// here so Clone and callers can use it.
//
// Vtable _ZTV25CEventDontJoinPlayerGroup @ 0x833268 (address
// point +0x10), 17 slots TERAMATI from relocations: 0 ~D1/D2
// (0x5C99B4), 1 ~D0 (0x5C9AEC), 2 GetEventType (94),
// 3 GetEventPriority (43), 4 GetLifeTime (0), 5 Clone,
// 6 AffectsPed, 7..16 inherited CEvent bodies. No new slots.
// Note GetSourceEntity is NOT overridden, so it stays the
// base body (nullptr) despite m_pPed (quirk TERAMATI).
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here): Peds/PlayerPed.cpp builds this
// event by hand through an asm-labelled vtable external
// (ext_EventDontJoinPlayerGroupVtable) plus CEvent ctor/dtor
// externals; the weak inert vtable stubs in
// tests/collision_stubs.cpp, tests/test_player_ped.cpp and
// tests/test_bike.cpp must be dropped in favour of this
// header.

class CEventDontJoinPlayerGroup : public CEvent {
public:
    CPed* m_pPed; // 0x10 (DWARF events.h:2538)

    // Inline in the original (h:2510, no ledger symbol).
    // Registers a reference on pPed when non-null (TERAMATI
    // from the Clone inlining; at the PlayerPed call site the
    // null check is elided because the player ped is known
    // non-null there). Param name INFERENSI from the member
    // (DWARF leaves it unnamed).
    CEventDontJoinPlayerGroup(CPed* pPed);
    ~CEventDontJoinPlayerGroup() override; // D1/D2 0x5C99B4,
                                           // D0 0x5C9AEC

    int32 GetEventType() const override;     // 0x5C9B34, 94
    int32 GetEventPriority() const override; // 0x5C99A4, 43
    int32 GetLifeTime() const override;      // 0x5C9B3C, 0
    // 0x5C9B44. Through the plain ctor, so m_iAccumulatedTime
    // and m_bIsPersistent reset instead of being copied
    // (quirk TERAMATI); m_pPed carries over and a fresh
    // reference is registered on it.
    CEvent* Clone() const override;
    // 0x5C9B9C. Always true: ped is never examined, nullptr
    // included, and m_pPed is never consulted (quirk
    // TERAMATI).
    bool AffectsPed(CPed* ped) const override;
};

VALIDATE_SIZE(CEventDontJoinPlayerGroup, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventDontJoinPlayerGroup, m_pPed, 0x10);
#pragma GCC diagnostic pop
