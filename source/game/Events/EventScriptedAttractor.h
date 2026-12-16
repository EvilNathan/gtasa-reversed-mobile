#pragma once

#include "EventAttractor.h" // canonical base (size 0x30)

// CEventScriptedAttractor — original Event/Events.h:1382
// (DWARF, byte_size 0x30), inline virtuals at
// 0x5BF7FC..0x5BF870. All 3 ledger
// CEventScriptedAttractor symbols are reimplemented in
// EventScriptedAttractor.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11, verified). Status: reversed, NOT yet
// verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// CEventAttractor subclass with no own members: same 0x30
// layout (m_pEffect 0x18, m_pEntity 0x20, m_forceUse 0x28).
// It differs from the base only in GetEventType (48, not
// 27) and CloneEditable. Because the inherited
// CEventAttractor::AffectsPed gates on GetEventType()==27,
// those gates (null-entity, IsEffectActive, player wanted/
// subtype checks) are all skipped for this event (TERAMATI
// from the two bodies; see EventAttractor.cpp).
//
// Vtable _ZTV23CEventScriptedAttractor @ 0x832ED0 (address
// point +0x10), 18 slots TERAMATI from relocations: 0
// ~D1/D2 (0x447B50, CEventAttractor's D2 — no own D1/D2
// symbol exists in the locked build), 1 ~D0 (0x5BF7FC),
// 2 GetEventType (48), 3 GetEventPriority / 4 GetLifeTime /
// 6 AffectsPed (CEventAttractor bodies), 5 Clone /
// 10 HasEditableResponse (CEventEditableResponse bodies),
// 17 CloneEditable (0x5BF828), the rest inherited CEvent
// bodies. No new slots. Type 48's enum name is BELUM
// TERBUKTI (EVENT_SCRIPTED_ATTRACTOR is only a guess).
//
// The constructor (Events.h:1385, DWARF
// _ZN23CEventScriptedAttractorC2EP9C2dEffectP7CEntity) has
// no ledger symbol: it is inlined at both call sites in
// the locked build (PedIntelligence.cpp:717 at 0x5B6B34
// and inside CloneEditable, Events.h:1390), each time as
// CEventAttractor(effect, entity, 0) plus the vtable
// store, so m_forceUse is always 0 from construction
// (TERAMATI). It is therefore defined inline here too.
// There is likewise no user-declared destructor in the
// original (INFERENSI from the vtable: slot 0 is the
// base D2 and only the implicit D0 has a ledger symbol),
// so none is declared here either; the implicit
// destructor overrides the base one.
//
// Integration conflicts (dedupe when integrating, do not
// edit those files from here): Peds/AttractorScanner.cpp
// hand-constructs this event through a weak vtable
// reference (kVTableEventScriptedAttractor) and
// tests/test_attractor_scanner.cpp weak-stubs that vtable;
// both must give way to this header and the real vtable
// once this TU is linked in. No other local declaration
// or stub of this class was found in source/ or tests/
// (TERAMATI by grep at reversal time).

class CEventScriptedAttractor : public CEventAttractor {
public:
    // No own members: size stays the CEventAttractor 0x30.

    // Inline in the original (see header note): forceUse
    // is hard-wired to 0.
    __attribute__((always_inline))
    CEventScriptedAttractor(C2dEffect* effect, CEntity* entity)
        : CEventAttractor(effect, entity, 0) {}

    int32 GetEventType() const override; // 0x5BF820, 48
    // 0x5BF828. Plain re-construction through the inline
    // ctor above, so m_forceUse resets to 0 instead of
    // being copied as CEventAttractor::CloneEditable does,
    // and the editable-response fields reset too (quirks
    // TERAMATI). A full event pool makes CEvent::operator
    // new return nullptr and the ctor then writes through
    // it (same pattern as the other events).
    CEvent* CloneEditable() const override;
};

VALIDATE_SIZE(CEventScriptedAttractor, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventScriptedAttractor, m_pEffect, 0x18);
VALIDATE_OFFSET(CEventScriptedAttractor, m_pEntity, 0x20);
VALIDATE_OFFSET(CEventScriptedAttractor, m_forceUse, 0x28);
#pragma GCC diagnostic pop
