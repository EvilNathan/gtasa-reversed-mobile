#pragma once

#include "Event.h" // canonical CEvent

// CEventInAir — original Event/Events.h:1791 (DWARF,
// byte_size 0x10), bodies in Event/Events.cpp plus inline
// virtuals at 0x44E1D8..0x44E28C. All 10 ledger
// CEventInAir symbols are reimplemented in EventInAir.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11). Status: reversed,
// NOT yet verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Direct CEvent subclass, NOT CEventEditableResponse: no
// editable-response fields and no members of its own at all
// (DWARF byte_size 0x10 equals the base; the ctor writes
// only the base fields). Clone is its own slot-5 body and
// HasEditableResponse stays the inherited CEvent false.
//
// Vtable _ZTV11CEventInAir @ 0x82DE80 (address point +0x10),
// 17 slots TERAMATI from relocations: 0 ~D1/D2 (0x44C380,
// shared with CEvent), 1 ~D0 (0x449E18), 2 GetEventType
// (33), 3 GetEventPriority (61), 4 GetLifeTime (0), 5 Clone,
// 6 AffectsPed, 7..16 inherited CEvent bodies (including
// TakesPriorityOver and CanBeInterruptedBySameEvent). No new
// slots. Type 33 is EVENT_IN_AIR (INFERENSI name).
//
// No integration conflicts found: nothing else in source/ or
// tests/ declares or stubs CEventInAir.

class CEventInAir : public CEvent {
public:
    // 0x449DFC. Base fields only (accumulated time and
    // persistence cleared by the CEvent ctor).
    CEventInAir();
    ~CEventInAir() override; // D1/D2 0x44C380, D0 0x449E18

    int32 GetEventType() const override;     // 0x44E1D8, 33
    int32 GetEventPriority() const override; // 0x44E1E0, 61
    int32 GetLifeTime() const override;      // 0x44E1E8, 0
    // 0x44E1F0. Through the ctor, so m_iAccumulatedTime and
    // m_bIsPersistent reset instead of being copied (quirk
    // TERAMATI).
    CEvent* Clone() const override;
    // 0x449D28. False when the active task is type 108
    // (CTaskComplexUseSwatRope), 513
    // (CTaskComplexDiveFromAttachedEntityAndGetUp) or 240
    // (CTaskComplexInAirAndLand), when the simplest active
    // task is type 207 (CTaskComplexGetUpAndStandStill),
    // when the ped has a damage entity, does not use
    // collision, is attached to an entity, or is not in the
    // air; otherwise exactly ped->IsAlive() (TERAMATI; task
    // names INFERENSI from Task/Task.cpp CreateTask).
    bool AffectsPed(CPed* ped) const override;
};

VALIDATE_SIZE(CEventInAir, 0x10);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventInAir, m_iAccumulatedTime, 0x8);
VALIDATE_OFFSET(CEventInAir, m_bIsPersistent, 0xC);
#pragma GCC diagnostic pop
