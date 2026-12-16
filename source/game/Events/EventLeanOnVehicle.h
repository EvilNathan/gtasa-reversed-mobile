#pragma once

#include "Event.h" // canonical CEvent

// CEventLeanOnVehicle — original Event/Events.h:2375 (DWARF,
// byte_size 0x20, inherits CEvent directly, NOT
// CEventEditableResponse), IsValid body in Event/Events.cpp
// (0x44AADC) plus inline virtuals at 0x630EB0..0x631008. All
// 8 ledger CEventLeanOnVehicle symbols are reimplemented in
// EventLeanOnVehicle.cpp (ctor/dtor inline below) from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11, verified). Status: reversed, NOT
// yet verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Vtable _ZTV19CEventLeanOnVehicle @ 0x838DD8 (address point
// +0x10), 17 slots TERAMATI from relocations: 0 ~D2 (no D1
// symbol exists in the locked build, quirk TERAMATI — the
// destructor is inline in the original header and only D2/D0
// were emitted for the vtable), 1 ~D0, 2 GetEventType (92),
// 3 GetEventPriority (12), 4 GetLifeTime (0), 5 Clone,
// 6 AffectsPed (always true), 7 CEvent::AffectsPedGroup,
// 8 CEvent::IsCriminalEvent, 9 CEvent::ReportCriminalEvent,
// 10 CEvent::HasEditableResponse (inherited, so false),
// 11 CEvent::GetSourceEntity (inherited, returns nullptr —
// the vehicle is NOT the source entity),
// 12 CEvent::TakesPriorityOver, 13 CEvent::GetLocalSoundLevel,
// 14 CEvent::DoInformVehicleOccupants, 15 IsValid,
// 16 CEvent::CanBeInterruptedBySameEvent. Declaration order
// below (via the base) reproduces that slot order; there is
// no slot 17 CloneEditable.
//
// The constructor (Events.h:2378, DWARF) has no ledger
// symbol: it is inlined at every call site in the locked
// build (TERAMATI inline instances at 0x629500 in
// CTaskComplexGangLeader::ScanForStuff and 0x630FC0 inside
// Clone). It is therefore defined inline here too, so no
// C1/C2 symbol is emitted. The destructor (Events.h:2390)
// is likewise inline here so only D2/D0 are emitted, as in
// the original. DWARF declares no getter subprograms for
// this class (TERAMATI); none are declared here.
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here): the weak vtable reference
// vtEventLeanOnVehicle in Task/TaskComplexGangLeader.cpp
// (which hand-constructs this event) must give way to this
// header and the real vtable once this TU is linked in. No
// other local declaration or stub of this class was found in
// source/ or tests/ (TERAMATI by grep).

class CVehicle;

namespace event_lean_on_vehicle_detail {
// Asm-labelled externals for the inline ctor/dtor below,
// original mangled names (CEntity reference bookkeeping,
// 0x4F3B58 / 0x4F3E0C). CVehicle stays opaque in this header.
void* RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void* CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
} // namespace event_lean_on_vehicle_detail

class CEventLeanOnVehicle : public CEvent {
public:
    CVehicle* m_pVehicle; // 0x10 (DWARF Events.h:2408)
    int32 m_time;         // 0x18 (DWARF Events.h:2409)
    // 0x1C..0x1F tail padding

    // Inline in the original (see header note). Registers a
    // reference on a non-null vehicle (TERAMATI at the Clone
    // inline site, which null-checks; the gang-leader site
    // passes a vehicle already proven non-null and the check
    // is optimised away there). Param names INFERENSI (DWARF
    // leaves them unnamed).
    __attribute__((always_inline))
    CEventLeanOnVehicle(CVehicle* pVehicle, int32 time)
        : m_pVehicle(pVehicle), m_time(time) {
        if (m_pVehicle)
            event_lean_on_vehicle_detail::RegisterReference(
                m_pVehicle, &m_pVehicle);
    }
    // Inline in the original; D2 0x630F00, D0 0x630F40, no
    // D1 symbol (see header note). Cleans up the vehicle
    // reference only when non-null (TERAMATI).
    __attribute__((always_inline)) ~CEventLeanOnVehicle()
        override {
        if (m_pVehicle)
            event_lean_on_vehicle_detail::CleanUpOldReference(
                m_pVehicle, &m_pVehicle);
    }

    int32 GetEventType() const override;     // 0x630F88, 92
    int32 GetEventPriority() const override; // 0x630EB0, 12
    int32 GetLifeTime() const override;      // 0x630F90, 0
    // 0x630F98. Through the plain ctor, so m_pVehicle/m_time
    // are copied (reference re-registered) but the
    // accumulated time / persistent flag reset instead of
    // being copied (quirk TERAMATI). A full event pool makes
    // CEvent::operator new return nullptr and the inlined
    // ctor then writes through it (quirk TERAMATI, same
    // pattern as the sibling events).
    CEvent* Clone() const override;
    // 0x631000. Always true; ped is never examined, not even
    // for null (quirk TERAMATI).
    bool AffectsPed(CPed* ped) const override;
    // 0x44AADC. With a ped, validity is exactly
    // ped->IsAlive(), ignoring the accumulated time and the
    // persistent flag entirely (quirk TERAMATI). Only for a
    // null ped does the CEvent-style check run: persistent,
    // or accumulated time <= GetLifeTime() (virtual slot 4;
    // here lifetime 0, so accumulated <= 0).
    bool IsValid(CPed* ped) const override;
};

VALIDATE_SIZE(CEventLeanOnVehicle, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventLeanOnVehicle, m_pVehicle, 0x10);
VALIDATE_OFFSET(CEventLeanOnVehicle, m_time, 0x18);
#pragma GCC diagnostic pop
