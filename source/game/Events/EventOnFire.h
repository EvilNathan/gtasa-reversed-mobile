#pragma once

#include "Event.h" // canonical CEvent

// CEventOnFire — original Event/Events.h:2081 (DWARF,
// byte_size 0x10), bodies in Event/Events.cpp (AffectsPed)
// plus inline virtuals at 0x5BF2D8 and 0x5BF70C..0x5BF788.
// All 7 ledger CEventOnFire symbols are reimplemented in
// EventOnFire.cpp from the arm64 disassembly of the locked
// target build (libGTASA.so SHA-256 12527bfd...c6af11,
// verified). Status: reversed, NOT yet verified on device.
// Claims TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Direct CEvent subclass (DWARF containing type CEvent,
// vtable shape), NOT CEventEditableResponse: no members of
// its own (size stays the base 0x10, Clone allocates 0x10
// and runs only the CEvent constructor), Clone is its own
// slot-5 body and HasEditableResponse stays the inherited
// CEvent false. The default constructor (Events.h:2084,
// DWARF) has no ledger symbol: it is inlined at every call
// site in the locked build (TERAMATI in Clone and in
// PedIntelligence.cpp:3841), so it is defaulted inline here.
//
// Vtable _ZTV12CEventOnFire @ 0x832DA0 (address point
// +0x10), 17 slots TERAMATI from relocations: 0 ~D1/D2
// (0x44C380, shared with CEvent), 1 ~D0 (0x5BF70C),
// 2 GetEventType (58), 3 GetEventPriority (66),
// 4 GetLifeTime (0), 5 Clone, 6 AffectsPed, 7..12 inherited
// CEvent bodies, 13 GetLocalSoundLevel (60.0f), 14..16
// inherited. No new slots. Type 58 is EVENT_ON_FIRE
// (INFERENSI name).
//
// No integration conflict found: no other TU carries an
// asm-labelled external or local stand-in for this class
// (TERAMATI by grep over source/ and tests/).

class CEventOnFire : public CEvent {
public:
    CEventOnFire() = default; // Events.h:2084, inlined, no symbol
    ~CEventOnFire() override; // D1/D2 0x44C380 (shared empty
                              // body), D0 0x5BF70C

    int32 GetEventType() const override;     // 0x5BF730, 58
    int32 GetEventPriority() const override; // 0x5BF2D8, 66
    int32 GetLifeTime() const override;      // 0x5BF738, 0
    // 0x5BF740. Plain re-construction, so m_iAccumulatedTime
    // and m_bIsPersistent reset instead of being copied
    // (quirk TERAMATI); a full event pool makes operator new
    // return nullptr and the constructor then writes
    // through it.
    CEvent* Clone() const override;
    // 0x44A2AC. False unless the ped is actually on fire
    // (m_pFire at +0x900 non-null) and not flame-proof
    // (CPhysicalFlags bNotDamagedByFlames, byte +0x66 bit 3,
    // INFERENSI name from Core/Physical.h); false again when
    // the active task is type 250 (CTaskComplexOnFire) or
    // the secondary task in slot 4 is type 255
    // (CTaskSimplePlayerOnFire), i.e. the ped is already
    // reacting to being on fire. Otherwise exactly
    // ped->IsAlive(). Neither ped nor its intelligence
    // pointer is null-checked (TERAMATI).
    bool AffectsPed(CPed* ped) const override;
    float GetLocalSoundLevel() const override; // 0x5BF77C, 60.0f
};

VALIDATE_SIZE(CEventOnFire, 0x10);
