#pragma once

#include "Event.h" // canonical CEvent (size 0x10, dtor pure virtual)

// CEventPedToFlee — original Event/Events.h:1322 (DWARF,
// byte_size 0x18), bodies in Event/Events.cpp (ctor decl_line
// 4547) plus inline virtuals at 0x44DBD4..0x44DCB0. All 10
// ledger CEventPedToFlee symbols are reimplemented in
// EventPedToFlee.cpp from the arm64 disassembly of the locked
// target build (libGTASA.so SHA-256 12527bfd...c6af11,
// verified). Status: reversed, NOT yet verified on device.
// Claims TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Direct CEvent subclass (DWARF inheritance, TERAMATI): NOT a
// CEventEditableResponse, so there is no CloneEditable slot and
// no editable-response fields; Clone() is its own slot-5 body.
// Vtable _ZTV15CEventPedToFlee @ 0x82D998 (address point
// +0x10), 17 slots TERAMATI from relocations: 0 ~D1/D2, 1 ~D0,
// 2 GetEventType (26), 3 GetEventPriority (2), 4 GetLifeTime
// (0), 5 Clone, 6 AffectsPed, 7..16 inherited CEvent bodies
// (incl. slot 11 GetSourceEntity, which therefore returns
// nullptr despite m_pPedToFlee being set — quirk TERAMATI).
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here): Task/TaskComplexWanderCop.cpp
// carries asm-label externals for the ctor/dtor,
// tests/test_task_complex_wander_cop.cpp stubs them, and
// tests/collision_stubs.cpp has weak inert ctor/dtor stubs;
// replace/drop those in favour of this header and the real
// definitions.

class CEventPedToFlee : public CEvent {
public:
    CPed* m_pPedToFlee; // 0x10 (DWARF Events.h:1346)

    // 0x447A24. Registers a reference on pPedToFlee when
    // non-null. Param name INFERENSI (DWARF leaves it unnamed).
    CEventPedToFlee(CPed* pPedToFlee);
    ~CEventPedToFlee() override; // D1/D2 0x447A58, D0 0x447A80

    int32 GetEventType() const override;     // 0x44DBD4, 26
    int32 GetEventPriority() const override; // 0x44DBDC, 2
    int32 GetLifeTime() const override;      // 0x44DBE4, 0
    // 0x44DBEC. Through the plain ctor, so m_iAccumulatedTime /
    // m_bIsPersistent reset instead of being copied (quirk
    // TERAMATI).
    CEvent* Clone() const override;
    // 0x447B08. Tail-calls CPed::IsAlive on the argument ped:
    // `this` and m_pPedToFlee are never consulted, and ped is
    // never null-checked (quirks TERAMATI).
    bool AffectsPed(CPed* ped) const override;
};

VALIDATE_SIZE(CEventPedToFlee, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventPedToFlee, m_pPedToFlee, 0x10);
#pragma GCC diagnostic pop
