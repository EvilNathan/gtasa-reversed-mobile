#pragma once

#include "Event.h" // canonical CEvent

// CEventVehicleToSteal — original Event/Events.h:1399 (DWARF,
// byte_size 0x18), bodies in Event/Events.cpp plus inline
// virtuals at 0x44DDAC..0x44DE8C. All 10 ledger
// CEventVehicleToSteal symbols are reimplemented in
// EventVehicleToSteal.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11, verified). Status: reversed, NOT yet
// verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Derives directly from CEvent, not CEventEditableResponse
// (DWARF inheritance and the ctor, which only writes the
// CEvent fields at +0x08/+0x0C before m_pVehicle at +0x10,
// TERAMATI): no editable-response fields, Clone is overridden
// directly and there is no CloneEditable slot.
//
// Vtable _ZTV20CEventVehicleToSteal @ 0x82DAD0 (address point
// +0x10), 17 slots TERAMATI from relocations: 0 ~D1/D2,
// 1 ~D0, 2 GetEventType (28), 3 GetEventPriority (7),
// 4 GetLifeTime (0), 5 Clone, 6 AffectsPed,
// 7 CEvent::AffectsPedGroup, 8 CEvent::IsCriminalEvent,
// 9 CEvent::ReportCriminalEvent, 10 CEvent::HasEditableResponse
// (inherited, so false), 11 CEvent::GetSourceEntity (inherited,
// returns nullptr — the vehicle is NOT the source entity),
// 12 CEvent::TakesPriorityOver, 13 CEvent::GetLocalSoundLevel,
// 14 CEvent::DoInformVehicleOccupants, 15 CEvent::IsValid,
// 16 CEvent::CanBeInterruptedBySameEvent. Declaration order
// below (via the base) reproduces that slot order.
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here): asm-labelled externals for the
// ctor/dtor in Task/TaskComplexPolicePursuit.cpp and weak
// stubs for them in tests/collision_stubs.cpp and
// tests/test_task_complex_police_pursuit.cpp must give way
// to this header / the real definitions.

class CVehicle;

class CEventVehicleToSteal : public CEvent {
public:
    CVehicle* m_pVehicle; // 0x10 (DWARF Events.h:1423)

    // 0x447F60. Registers a reference on pVehicle when
    // non-null. Param name INFERENSI (DWARF leaves it unnamed).
    CEventVehicleToSteal(CVehicle* pVehicle);
    ~CEventVehicleToSteal() override; // D1/D2 0x447F94, D0 0x447FBC

    int32 GetEventType() const override;     // 0x44DDAC, 28
    int32 GetEventPriority() const override; // 0x44DDB4, 7
    int32 GetLifeTime() const override;      // 0x44DDBC, 0
    // 0x44DDC4. Through the plain ctor, so the accumulated
    // time / persistent flag reset instead of being copied.
    // A full event pool makes CEvent::operator new return
    // nullptr and the inlined ctor then writes through it
    // (quirk TERAMATI, same pattern as the sibling events).
    CEvent* Clone() const override;
    // 0x448044. See EventVehicleToSteal.cpp for the full gate
    // chain; ped itself is never null-checked (TERAMATI).
    bool AffectsPed(CPed* ped) const override;

    // Inline getter declared in the original header
    // (Events.h:1415, DWARF); no ledger symbol.
    CVehicle* GetVehicle() const { return m_pVehicle; }
};

VALIDATE_SIZE(CEventVehicleToSteal, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventVehicleToSteal, m_pVehicle, 0x10);
#pragma GCC diagnostic pop
