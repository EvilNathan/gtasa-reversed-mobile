#pragma once

#include "EventEditableResponse.h" // canonical CEventEditableResponse

// CEventHighAngerAtPlayer — original Event/Events.h:1918
// (DWARF, byte_size 0x18), ctor decl h:1921, CloneEditable
// inlined-ctor call site h:1932. All 6 ledger
// CEventHighAngerAtPlayer symbols are reimplemented in
// EventHighAngerAtPlayer.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11, verified). Status: reversed, NOT yet
// verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Direct CEventEditableResponse subclass (vtable slot 5 is
// CEventEditableResponse::Clone, slot 10 its
// HasEditableResponse, slot 17 CloneEditable; CloneEditable
// calls the CEventEditableResponse ctor). No own members:
// size equals the base 0x18 and CloneEditable allocates
// exactly 0x18. The ctor has no ledger symbol: in the
// original it is inline-only (DWARF DW_INL_inlined, seen
// inlined in CloneEditable at 0x5BF6E8 and in
// Peds/PedIntelligence.cpp:3249 at 0x5BB198); it is defined
// out-of-line here so CloneEditable and callers can use it.
//
// Vtable _ZTV23CEventHighAngerAtPlayer @ 0x832D00 (address
// point +0x10), 18 slots TERAMATI from relocations: 0 ~D1/D2
// (shared empty CEventEditableResponse D2 body 0x44C380),
// 1 ~D0 (0x5BF69C), 2 GetEventType (51), 3 GetEventPriority
// (34), 4 GetLifeTime (0), 5 CEventEditableResponse::Clone,
// 6 AffectsPed, 7..16 inherited bodies (10 =
// CEventEditableResponse::HasEditableResponse), 17
// CloneEditable. No new slots. Type 51 name
// EVENT_HIGH_ANGER_AT_PLAYER is INFERENSI.
//
// Integration conflicts: none found in source/tests for
// this class name outside EventHandler's
// ComputeHighAngerAtPlayerResponse (TERAMATI grep).

class CEventHighAngerAtPlayer : public CEventEditableResponse {
public:
    // Inline in the original (h:1921, no ledger symbol);
    // only the base ctor runs, no own fields to set.
    CEventHighAngerAtPlayer();
    ~CEventHighAngerAtPlayer() override; // D1/D2 shared empty
                                         // 0x44C380, D0 0x5BF69C

    int32 GetEventType() const override;     // 0x5BF6C0, 51
    int32 GetEventPriority() const override; // 0x5BF308, 34
    int32 GetLifeTime() const override;      // 0x5BF6C8, 0
    // 0x449FD8. Tail-calls CPed::IsAlive(ped) with ped never
    // null-checked and `this` never read (quirks TERAMATI):
    // a null ped crashes inside IsAlive, and the result is
    // whatever IsAlive returns for that ped.
    bool AffectsPed(CPed* ped) const override;
    // 0x5BF6D0. Plain re-construction: accumulated time,
    // persistence and the editable-response fields reset via
    // the base ctor instead of being copied (quirk TERAMATI;
    // CEventEditableResponse::Clone then copies the editable
    // fields over the clone). A full event pool makes
    // CEvent::operator new return nullptr and the inlined
    // ctor then writes through it (same pattern as sibling
    // events).
    CEvent* CloneEditable() const override;
};

VALIDATE_SIZE(CEventHighAngerAtPlayer, 0x18);
