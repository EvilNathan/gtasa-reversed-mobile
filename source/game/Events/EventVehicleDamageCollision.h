#pragma once

#include "EventVehicleDamage.h" // canonical base (size 0x30)

// CEventVehicleDamageCollision — original Event/Events.h:2766
// (DWARF, byte_size 0x30, public CEventVehicleDamage at +0x00,
// no members of its own). All 3 ledger symbols are
// reimplemented in EventVehicleDamageCollision.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11, verified). Status: reversed,
// NOT yet verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Vtable _ZTV28CEventVehicleDamageCollision @ 0x83BD90
// (address point +0x10), 18 slots TERAMATI from relocations:
// 0 CEventVehicleDamage::~D2 (0x44ADB4, folded, hence no
// D1/D2 ledger symbols), 1 ~D0 (own, 0x681380), 2
// GetEventType (own, 73), 3 CEventVehicleDamage::
// GetEventPriority (49), 4 CEventVehicleDamage::GetLifeTime
// (0), 5 CEventEditableResponse::Clone, 6
// CEventVehicleDamage::AffectsPed, 7 CEvent::AffectsPedGroup,
// 8 CEventVehicleDamage::IsCriminalEvent, 9
// CEventVehicleDamage::ReportCriminalEvent, 10
// CEventEditableResponse::HasEditableResponse, 11
// CEventVehicleDamage::GetSourceEntity, 12
// CEvent::TakesPriorityOver, 13 CEventVehicleDamage::
// GetLocalSoundLevel (55), 14 CEvent::DoInformVehicleOccupants,
// 15 CEvent::IsValid, 16 CEvent::CanBeInterruptedBySameEvent,
// 17 CloneEditable (own).
//
// The constructor is inline in the original (Events.h:2770,
// DWARF DW_INL_inlined, e.g. at Automobile.cpp:3163, hence no
// C1/C2 ledger symbols) and is kept inline here; it only
// forwards to the base, which registers references on the
// non-null vehicle and inflictor. Param names pVehicle /
// pInflictor / weaponUsed are DWARF (Events.h:2770).
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here): Vehicles/Automobile.cpp constructs
// this event by hand through asm-labelled C1/D1 externals for
// CEventVehicleDamage (C1 does not exist in the locked build)
// plus a vtable external with a wrong length prefix
// (_ZTV30CEventVehicleDamageCollision for the real
// _ZTV28...); the matching weak vtable stubs under that wrong
// name in tests/collision_stubs.cpp, tests/test_automobile.cpp
// and tests/test_bike.cpp must likewise be dropped in favour
// of this header and the real constructor.

class CEventVehicleDamageCollision : public CEventVehicleDamage {
public:
    // Inline, Events.h:2770.
    CEventVehicleDamageCollision(CVehicle* pVehicle,
                                 CEntity* pInflictor,
                                 const eWeaponType weaponUsed)
        : CEventVehicleDamage(pVehicle, pInflictor, weaponUsed) {}
    // Events.h:2776. D0 0x681380; D1/D2 folded with the
    // base's at 0x44ADB4.
    ~CEventVehicleDamageCollision() override;

    int32 GetEventType() const override; // 0x6813A4, 73
    // 0x6813AC (Events.h:2779). Through the plain ctor, so
    // the editable fields (and accumulated time) reset
    // instead of being copied; Clone() copies the editable
    // fields over afterwards (quirk TERAMATI).
    CEvent* CloneEditable() const override;
};

VALIDATE_SIZE(CEventVehicleDamageCollision, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventVehicleDamageCollision, m_pVehicle, 0x18);
VALIDATE_OFFSET(CEventVehicleDamageCollision, m_pInflictor, 0x20);
VALIDATE_OFFSET(CEventVehicleDamageCollision, m_eWeaponUsed, 0x28);
#pragma GCC diagnostic pop
