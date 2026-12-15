#pragma once

#include "Event.h" // canonical CEvent

// CEventInWater — original Event/Events.h:2192 (DWARF,
// byte_size 0x18), bodies in Event/Events.cpp plus inline
// virtuals at 0x44E544..0x44E604. All 11 ledger
// CEventInWater symbols are reimplemented in EventInWater.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11). Status: reversed,
// NOT yet verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Direct CEvent subclass (DWARF inheritance), NOT
// CEventEditableResponse: no editable-response fields, Clone
// is its own slot-5 body and HasEditableResponse stays the
// inherited CEvent false.
//
// Vtable _ZTV13CEventInWater @ 0x82E0E8 (address point
// +0x10), 17 slots TERAMATI from relocations: 0 ~D1/D2
// (0x44C380, shared with CEvent), 1 ~D0 (0x44A6FC),
// 2 GetEventType (66), 3 GetEventPriority (62),
// 4 GetLifeTime (0), 5 Clone, 6 AffectsPed, 7..11 inherited
// CEvent bodies, 12 TakesPriorityOver, 13..16 inherited
// (CanBeInterruptedBySameEvent stays false). No new slots.
// Type 66 is EVENT_IN_WATER (INFERENSI name).
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here): Peds/Ped.cpp constructs/destructs
// this event through asm-labelled externals on a 0x20-byte
// stack buffer (oversized; real size is 0x18) and
// tests/test_ped.cpp + tests/collision_stubs.cpp stub the
// ctor/dtor; replace the externals with an include of this
// header and drop the stubs.

class CEventInWater : public CEvent {
public:
    // Private in the original (DWARF Events.h:2214, no
    // accessibility attribute); public here so VALIDATE_OFFSET
    // and host tests can name it. Access does not affect ABI.
    float m_fBuoyancyFraction; // 0x10

    // 0x44A6DC. Stores the fraction verbatim (no clamping).
    CEventInWater(float buoyancyFraction);
    ~CEventInWater() override; // D1/D2 0x44C380, D0 0x44A6FC

    int32 GetEventType() const override;     // 0x44E544, 66
    int32 GetEventPriority() const override; // 0x44E54C, 62
    int32 GetLifeTime() const override;      // 0x44E554, 0
    // 0x44E55C. Through the ctor, so m_iAccumulatedTime and
    // m_bIsPersistent reset instead of being copied (quirk
    // TERAMATI); only the buoyancy fraction carries over.
    CEvent* Clone() const override;
    // 0x44A74C. False only for a non-player ped whose active
    // task is type 268 (CTaskComplexInWater); otherwise
    // exactly ped->IsAlive() (TERAMATI).
    bool AffectsPed(CPed* ped) const override;
    // 0x44A7B4. True outright over event types 8
    // (CEventKnockOffBike) and 9 (CEventDamage), and over
    // type 93 (CEventStuckInAir) when the buoyancy fraction
    // exceeds 1.0f; otherwise priorities compare with >=
    // (TERAMATI).
    bool TakesPriorityOver(const CEvent& other) const override;

    // Inline getter declared in the original header
    // (Events.h:2211, DWARF, non-const); no ledger symbol.
    // Body INFERENSI (plain member return, inlined at every
    // call site in the locked build).
    float GetBuoyancyFraction() { return m_fBuoyancyFraction; }
};

VALIDATE_SIZE(CEventInWater, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventInWater, m_fBuoyancyFraction, 0x10);
#pragma GCC diagnostic pop
