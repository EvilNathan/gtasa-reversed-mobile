#pragma once

#include "Event.h" // canonical CEvent

// CEventSexyVehicle — original Event/Events.h:1176 (DWARF,
// byte_size 0x18), bodies in Event/Events.cpp plus inline
// virtuals at 0x44DA14..0x44DAF4. All 10 ledger
// CEventSexyVehicle symbols are reimplemented in
// EventSexyVehicle.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11, verified). Status: reversed, NOT yet
// verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Unlike sibling CEventSexyPed this derives directly from
// CEvent, not CEventEditableResponse (DWARF inheritance and
// the ctor, which only writes the CEvent fields at
// +0x08/+0x0C before m_pSexyVehicle at +0x10, TERAMATI): no
// editable-response fields, Clone is overridden directly and
// there is no CloneEditable slot.
//
// Vtable _ZTV17CEventSexyVehicle @ 0x82D868 (address point
// +0x10), 17 slots TERAMATI from relocations: 0 ~D1/D2,
// 1 ~D0, 2 GetEventType (21), 3 GetEventPriority (3),
// 4 GetLifeTime (0), 5 Clone, 6 AffectsPed,
// 7 CEvent::AffectsPedGroup, 8 CEvent::IsCriminalEvent,
// 9 CEvent::ReportCriminalEvent,
// 10 CEvent::HasEditableResponse (inherited, so false),
// 11 CEvent::GetSourceEntity (inherited, returns nullptr —
// the vehicle is NOT the source entity),
// 12 CEvent::TakesPriorityOver, 13 CEvent::GetLocalSoundLevel,
// 14 CEvent::DoInformVehicleOccupants, 15 CEvent::IsValid,
// 16 CEvent::CanBeInterruptedBySameEvent. Declaration order
// below (via the base) reproduces that slot order.
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here): asm-labelled externals for the
// ctor/dtor in Task/TaskComplexWanderStandard.cpp and weak
// stubs for them in tests/collision_stubs.cpp and
// tests/test_task_complex_wander_standard.cpp must give way
// to this header / the real definitions.

class CVehicle;

class CEventSexyVehicle : public CEvent {
public:
    CVehicle* m_pSexyVehicle; // 0x10 (DWARF Events.h:1200)

    // 0x447818. Registers a reference on pSexyVehicle when
    // non-null. Param name INFERENSI (DWARF leaves it unnamed).
    CEventSexyVehicle(CVehicle* pSexyVehicle);
    ~CEventSexyVehicle() override; // D1/D2 0x44784C, D0 0x447874

    int32 GetEventType() const override;     // 0x44DA14, 21
    int32 GetEventPriority() const override; // 0x44DA1C, 3
    int32 GetLifeTime() const override;      // 0x44DA24, 0
    // 0x44DA2C. Through the plain ctor, so the accumulated
    // time / persistent flag reset instead of being copied.
    // A full event pool makes CEvent::operator new return
    // nullptr and the inlined ctor then writes through it
    // (quirk TERAMATI, same pattern as the sibling events).
    CEvent* Clone() const override;
    // 0x4478FC. True iff ped is alive (IsAlive bit 0) and
    // m_pSexyVehicle is non-null; ped itself is never
    // null-checked, and the vehicle is not examined for a
    // dead ped (TERAMATI).
    bool AffectsPed(CPed* ped) const override;

    // Inline getter declared in the original header
    // (Events.h:1192, DWARF); no ledger symbol.
    CVehicle* GetSexyVehicle() const { return m_pSexyVehicle; }
};

VALIDATE_SIZE(CEventSexyVehicle, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventSexyVehicle, m_pSexyVehicle, 0x10);
#pragma GCC diagnostic pop
