#pragma once

#include "Event.h" // canonical CEvent

// CEventStuckInAir — original Event/Events.h:2218 (DWARF,
// byte_size 0x18), bodies in Event/Events.cpp plus inline
// virtuals at 0x44E604..0x44E6E4. All 12 ledger
// CEventStuckInAir symbols are reimplemented in
// EventStuckInAir.cpp from the arm64 disassembly of the locked
// target build (libGTASA.so SHA-256 12527bfd...c6af11).
// Status: reversed, NOT yet verified on device. Claims
// TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Direct CEvent subclass (DWARF inheritance), NOT
// CEventEditableResponse: no editable-response fields, Clone is
// its own slot-5 body and HasEditableResponse stays the
// inherited CEvent false.
//
// Vtable _ZTV16CEventStuckInAir @ 0x82E180 (address point
// +0x10), 17 slots TERAMATI from relocations: 0 ~D1/D2
// (0x44A894), 1 ~D0 (0x44A8BC), 2 GetEventType (93),
// 3 GetEventPriority, 4 GetLifeTime (0), 5 Clone, 6 AffectsPed,
// 7..11 inherited CEvent bodies, 12 TakesPriorityOver,
// 13..15 inherited, 16 CanBeInterruptedBySameEvent (true).
// No new slots. Type 93 is EVENT_STUCK_IN_AIR (INFERENSI name).
//
// No integration conflicts found: nothing else in source/ or
// tests/ declares or stubs CEventStuckInAir (the
// CTaskComplexStuckInAir references are a different class).

class CEventStuckInAir : public CEvent {
public:
    // Private in the original (DWARF Events.h:2249, no
    // accessibility attribute); public here so VALIDATE_OFFSET
    // and host tests can name it. Access does not affect ABI.
    CPed* m_pPed; // 0x10

    // 0x44A860. Unlike some sibling events the ped IS
    // null-checked before RegisterReference (TERAMATI).
    CEventStuckInAir(CPed* ped);
    ~CEventStuckInAir() override; // D1/D2 0x44A894, D0 0x44A8BC

    int32 GetEventType() const override; // 0x44E604, 93
    // 0x44A9EC. 75 only when m_pPed is set, its current event
    // type is not 93 and its event group holds > 1 events;
    // 63 otherwise (TERAMATI).
    int32 GetEventPriority() const override;
    int32 GetLifeTime() const override; // 0x44E60C, 0
    // 0x44E614. Through the ctor, so m_iAccumulatedTime and
    // m_bIsPersistent reset instead of being copied (quirk
    // TERAMATI).
    CEvent* Clone() const override;
    // 0x44A944. Reads the ARGUMENT ped, not m_pPed: false when
    // it is standing (CPedFlags bit 0), else whether its stuck
    // checker's m_nStuck is non-zero (TERAMATI).
    bool AffectsPed(CPed* ped) const override;
    // 0x44A968. True outright unless the other event's
    // priority exceeds 73 or it is itself type 93, in which
    // case priorities are compared with >= (TERAMATI).
    bool TakesPriorityOver(const CEvent& other) const override;
    bool CanBeInterruptedBySameEvent() const override; // 0x44E6DC, true
};

VALIDATE_SIZE(CEventStuckInAir, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventStuckInAir, m_pPed, 0x10);
#pragma GCC diagnostic pop
