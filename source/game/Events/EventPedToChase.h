#pragma once

#include "Event.h" // canonical CEvent

// CEventPedToChase — original Event/Events.h:1294 (DWARF,
// byte_size 0x18), bodies in Event/Events.cpp plus inline
// virtuals at 0x44DAF4..0x44DBD4. All 10 ledger
// CEventPedToChase symbols are reimplemented in
// EventPedToChase.cpp from the arm64 disassembly of the locked
// target build (libGTASA.so SHA-256 12527bfd...c6af11).
// Status: reversed, NOT yet verified on device. Claims
// TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Direct CEvent subclass (NOT CEventEditableResponse): the
// member sits at 0x10, right after the 0x10-byte base, and
// Clone (not CloneEditable) is overridden (TERAMATI).
//
// Vtable _ZTV16CEventPedToChase @ 0x82D900 (address point
// +0x10), 17 slots TERAMATI from relocations: 0 ~D1/D2,
// 1 ~D0, 2 GetEventType (25), 3 GetEventPriority (1),
// 4 GetLifeTime (0), 5 Clone, 6 AffectsPed,
// 7 CEvent::AffectsPedGroup, 8 CEvent::IsCriminalEvent,
// 9 CEvent::ReportCriminalEvent, 10 CEvent::HasEditableResponse,
// 11 CEvent::GetSourceEntity (NOT overridden, so it returns
// nullptr even though a ped is stored — quirk TERAMATI),
// 12 CEvent::TakesPriorityOver, 13 CEvent::GetLocalSoundLevel,
// 14 CEvent::DoInformVehicleOccupants, 15 CEvent::IsValid,
// 16 CEvent::CanBeInterruptedBySameEvent.
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here): Task/TaskComplexWanderCop.cpp
// carries asm-label externals for the ctor/dtor,
// tests/test_task_complex_wander_cop.cpp stubs them, and
// tests/collision_stubs.cpp has weak inert ctor/dtor stubs;
// replace/drop those in favour of this header and the real
// definitions.

class CEventPedToChase : public CEvent {
public:
    // Private in the original (INFERENSI: DWARF Events.h:1318
    // omits DW_AT_accessibility); public here so
    // VALIDATE_OFFSET and host tests can name it.
    CPed* m_pPedToChase; // 0x10 (DWARF Events.h:1318)

    // 0x447938. Registers a reference on pPedToChase when
    // non-null (param name TERAMATI from DWARF).
    CEventPedToChase(CPed* pPedToChase);
    ~CEventPedToChase() override; // D1/D2 0x44796C, D0 0x447994

    int32 GetEventType() const override;     // 0x44DAF4, 25
    int32 GetEventPriority() const override; // 0x44DAFC, 1
    int32 GetLifeTime() const override;      // 0x44DB04, 0
    // 0x44DB0C. Through the plain ctor, so accumulated time
    // and persistence reset instead of being copied (quirk
    // TERAMATI); the clone registers its own reference.
    CEvent* Clone() const override;
    // 0x447A1C. Tail-calls CPed::IsAlive(ped) and ignores
    // this/m_pPedToChase entirely (quirk TERAMATI): any live
    // ped is affected, the chased ped itself included, and a
    // null m_pPedToChase changes nothing. ped is never
    // null-checked here.
    bool AffectsPed(CPed* ped) const override;

    // Inline getter declared in the original header
    // (Events.h:1310, DWARF); no ledger symbol.
    CPed* GetPedToChase() const { return m_pPedToChase; }
};

VALIDATE_SIZE(CEventPedToChase, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventPedToChase, m_pPedToChase, 0x10);
#pragma GCC diagnostic pop
