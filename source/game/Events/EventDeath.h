#pragma once

#include "Event.h" // canonical CEvent

// CEventDeath — original Event/Events.h:758 (DWARF, byte_size
// 0x18), bodies in Event/Events.cpp plus inline virtuals at
// 0x44CDE8..0x44CEAC. All 12 ledger CEventDeath symbols are
// reimplemented in EventDeath.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11). Status: reversed, NOT yet verified on
// device. Claims TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Direct CEvent subclass (DWARF inheritance), NOT
// CEventEditableResponse: no editable-response fields, Clone is
// its own slot-5 body and HasEditableResponse stays the
// inherited CEvent false.
//
// Vtable _ZTV11CEventDeath @ 0x82D110 (address point +0x10), 17
// slots TERAMATI from relocations: 0 ~D1/D2 (0x44C380, shared
// empty body), 1 ~D0 (0x446390), 2 GetEventType (10),
// 3 GetEventPriority (73), 4 GetLifeTime (0), 5 Clone,
// 6 AffectsPed, 7..16 inherited CEvent bodies. No new slots.
//
// DWARF also declares inline getters GetTimeOfDeath (h:771) and
// HasDrowned (h:772) with no ledger symbols; not declared here,
// members are public.
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here): asm-labelled externals for the ctor /
// dtor in Task/TaskSimpleDie.cpp and weak inert stubs in
// tests/collision_stubs.cpp and tests/test_task_simple_die.cpp
// must be dropped in favour of this header.

class CEventDeath : public CEvent {
public:
    bool m_bHasDrowned;  // 0x0D (DWARF h:784)
    int32 m_iTimeOfDeath; // 0x10 (DWARF h:785)
    // 0x0E..0x0F padding, 0x14..0x17 tail padding

    // 0x44632C. Param name bHasDrowned TERAMATI (DWARF);
    // m_iTimeOfDeath is stamped from
    // CTimer::m_snTimeInMilliseconds (uint32 read into the
    // int32 member, bit pattern preserved).
    CEventDeath(const bool bHasDrowned);
    // 0x446360. Second param name INFERENSI from the member.
    CEventDeath(const bool bHasDrowned, const int32 iTimeOfDeath);
    ~CEventDeath() override; // D1/D2 0x44C380, D0 0x446390

    int32 GetEventType() const override;     // 0x44CDE8, 10
    int32 GetEventPriority() const override; // 0x44CDF0, 73
    int32 GetLifeTime() const override;      // 0x44CDF8, 0
    // 0x44CE00. Through the two-arg ctor, so m_iAccumulatedTime
    // and m_bIsPersistent reset instead of being copied (quirk
    // TERAMATI).
    CEvent* Clone() const override;
    // 0x446388. Always true; the ped argument is not even read,
    // nullptr included (quirk TERAMATI).
    bool AffectsPed(CPed* ped) const override;
};

VALIDATE_SIZE(CEventDeath, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventDeath, m_bHasDrowned, 0xD);
VALIDATE_OFFSET(CEventDeath, m_iTimeOfDeath, 0x10);
#pragma GCC diagnostic pop
