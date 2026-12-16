#pragma once

#include "Event.h" // canonical CEvent

// CEventRevived — original Event/Events.h:1091 (DWARF,
// byte_size 0x10), bodies in Event/Events.cpp (ctor decl
// h:1094, Clone inline at h:1100) plus inline virtuals at
// 0x44D788..0x44D838. All 10 ledger CEventRevived symbols are
// reimplemented in EventRevived.cpp from the arm64 disassembly
// of the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11). Status: reversed, NOT yet verified on
// device. Claims TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Direct CEvent subclass (DWARF containing type CEvent), NOT
// CEventEditableResponse: no own members at all, Clone is its
// own slot-5 body and HasEditableResponse stays the inherited
// CEvent false.
//
// Vtable _ZTV13CEventRevived @ 0x82D698 (address point +0x10),
// 17 slots TERAMATI from relocations: 0 ~D1/D2 (0x44C380,
// shared empty body), 1 ~D0 (0x447430), 2 GetEventType (18),
// 3 GetEventPriority (74), 4 GetLifeTime (0), 5 Clone,
// 6 AffectsPed, 7..16 inherited CEvent bodies. No new slots.
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here): asm-labelled externals for the ctor /
// dtor in Task/TaskSimpleGiveCPR.cpp, weak inert stubs for
// C1/D1 in tests/collision_stubs.cpp, and the weak stubs in
// tests/test_task_simple_give_cpr.cpp must be dropped in favour
// of this header.

class CEventRevived : public CEvent {
public:
    // No own members: size stays the CEvent 0x10.

    // 0x447414. Only zeroes m_iAccumulatedTime/m_bIsPersistent
    // and installs the vtable (base ctor inlined).
    CEventRevived();
    ~CEventRevived() override; // D1/D2 0x44C380, D0 0x447430

    int32 GetEventType() const override;     // 0x44D788, 18
    int32 GetEventPriority() const override; // 0x44D790, 74
    int32 GetLifeTime() const override;      // 0x44D798, 0
    // 0x44D7A0. Plain new + ctor, so m_iAccumulatedTime and
    // m_bIsPersistent reset instead of being copied (quirk
    // TERAMATI). A full event pool makes CEvent::operator new
    // return nullptr and the inlined ctor then writes through
    // it (same pattern as CEventDeath::Clone).
    CEvent* Clone() const override;
    // 0x447480. Mission-created peds (CharCreatedBy byte at
    // ped+0x548 == 2) are never affected, without even asking
    // IsAlive; everyone else is affected iff not alive. The
    // ped pointer is dereferenced unchecked, nullptr included
    // (quirk TERAMATI).
    bool AffectsPed(CPed* ped) const override;
};

VALIDATE_SIZE(CEventRevived, 0x10);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventRevived, m_iAccumulatedTime, 0x8);
VALIDATE_OFFSET(CEventRevived, m_bIsPersistent, 0xC);
#pragma GCC diagnostic pop
