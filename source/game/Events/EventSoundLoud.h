#pragma once

#include "EventEditableResponse.h" // canonical base (size 0x18)

// CEventSoundLoud — original Event/Events.h:3086 (DWARF,
// byte_size 0x28, inherits CEventEditableResponse). Only ONE
// ledger symbol exists for this class in the locked target
// build (libGTASA.so SHA-256 12527bfd...c6af11, verified):
// AffectsPed at 0x44B8C0, reimplemented in EventSoundLoud.cpp
// from the arm64 disassembly. Status: reversed, NOT yet
// verified on device. Claims TERAMATI unless marked INFERENSI
// / BELUM TERBUKTI.
//
// DWARF also declares a constructor (Events.h:3090, CEntity&,
// float), a virtual destructor (3099, slot 0), GetEventType
// (3105, slot 2), GetEventPriority (3106, slot 3), GetLifeTime
// (3107, slot 4), CloneEditable (3108, slot 17),
// GetSourceEntity (3110, slot 11), GetLocalSoundLevel (3111,
// slot 13) and a non-virtual GetVolume (3120, returns
// const float). None of those has a ledger/nm symbol in the
// locked build — they are inlined at every use site or never
// emitted (TERAMATI absence; which of the two per function is
// BELUM TERBUKTI), and no _ZTV15CEventSoundLoud symbol exists
// either. They are declared below without definitions so the
// vtable slot order stays documented and the (undefined)
// destructor remains the key function: this TU therefore
// emits no vtable/typeinfo for the class, matching the locked
// build's symbol set. Their bodies/return values (event type,
// priority, life time) are BELUM TERBUKTI and deliberately not
// guessed here; the constructor is not declared at all, so
// the implicit default constructor remains (deviation from
// the original, INFERENSI harmless while nothing constructs
// this class through this header).
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here): none found — no other TU in source/
// or tests/ mentions CEventSoundLoud yet (TERAMATI grep).

class CEventSoundLoud : public CEventEditableResponse {
public:
    // DWARF Events.h:3124-3125; public here so VALIDATE_OFFSET
    // and host tests can name them (original access BELUM
    // TERBUKTI, no DW_AT_accessibility on the member DIEs).
    // Access does not affect ABI.
    CEntity* m_pEntityMakingSound; // 0x18
    float m_Volume;                // 0x20
    // 0x24..0x27 tail padding

    // Declared, not defined: no ledger symbol (see header
    // note). Defining any of these is future work once an
    // inline instance is located and read.
    ~CEventSoundLoud() override;              // slot 0
    int32 GetEventType() const override;      // slot 2
    int32 GetEventPriority() const override;  // slot 3
    int32 GetLifeTime() const override;       // slot 4
    CEvent* CloneEditable() const override;   // slot 17
    CEntity* GetSourceEntity() const override;   // slot 11
    float GetLocalSoundLevel() const override;   // slot 13

    // 0x44B8C0, slot 6 — the one reversed function. False for
    // a player ped, a dead ped, or (unlike CEventSoundQuiet)
    // when GetSourceEntity() is null; otherwise the sound
    // level at the ped's position must be >= 70.0f. See
    // EventSoundLoud.cpp for the exact gate order and quirks.
    bool AffectsPed(CPed* ped) const override;

    // Events.h:3120, inline in the original (no ledger
    // symbol); DWARF return type is const float (top-level
    // const dropped here, mangling unchanged); body INFERENSI
    // plain member return.
    float GetVolume() const { return m_Volume; }
};

VALIDATE_SIZE(CEventSoundLoud, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventSoundLoud, m_pEntityMakingSound, 0x18);
VALIDATE_OFFSET(CEventSoundLoud, m_Volume, 0x20);
#pragma GCC diagnostic pop
