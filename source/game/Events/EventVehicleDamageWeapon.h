#pragma once

#include "EventVehicleDamage.h" // canonical base (size 0x30)

// CEventVehicleDamageWeapon — original Event/Events.h:2782
// (DWARF, byte_size 0x30). All 3 ledger symbols are
// reimplemented in EventVehicleDamageWeapon.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11, verified). Status: reversed,
// NOT yet verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// No members of its own: byte_size equals the base size
// (0x30) and CloneEditable allocates 0x30, calls only the
// CEventVehicleDamage constructor and stores the vptr
// (TERAMATI). Everything else is inherited from
// CEventVehicleDamage.
//
// Vtable _ZTV25CEventVehicleDamageWeapon @ 0x834358 (address
// point +0x10), 18 slots TERAMATI from relocations: 0
// CEventVehicleDamage::~D1/D2 (0x44ADB4, folded, hence no
// D1/D2 ledger symbols), 1 ~D0 (own, 0x5EF5EC), 2
// GetEventType (own, 41), 3 CEventVehicleDamage::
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
// The constructor is inline in the original (Events.h:2786,
// DWARF DW_INL_inlined at the call sites, hence no C1/C2
// ledger symbols) and is kept inline here; it only forwards
// to the base, which registers references on the non-null
// vehicle and inflictor. Param names INFERENSI (DWARF leaves
// them unnamed; order/types TERAMATI from the linkage name).
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here): the asm-labelled vtable externals
// in Weapons/Weapon.cpp, Task/TaskAttack.cpp and
// Task/TaskComplexFleeAnyMeans.cpp, the weak vtable stub in
// tests/collision_stubs.cpp and the vtable arrays in
// tests/test_weapon.cpp / tests/test_task_simple_fight.cpp
// must be dropped in favour of this header and the real
// constructor.

class CEventVehicleDamageWeapon : public CEventVehicleDamage {
public:
    // Inline, Events.h:2786.
    CEventVehicleDamageWeapon(CVehicle* vehicle,
                              CEntity* inflictor,
                              const eWeaponType weaponUsed)
        : CEventVehicleDamage(vehicle, inflictor, weaponUsed) {}
    // D0 0x5EF5EC; D1/D2 folded with the base's at 0x44ADB4.
    ~CEventVehicleDamageWeapon() override;

    int32 GetEventType() const override; // 0x5EF610, 41
    // 0x5EF618 (Events.h:2795 per DWARF inline site). Through
    // the plain ctor, so the editable fields (and accumulated
    // time) reset instead of being copied; Clone() copies the
    // editable fields over afterwards (quirk TERAMATI).
    CEvent* CloneEditable() const override;
};

VALIDATE_SIZE(CEventVehicleDamageWeapon, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventVehicleDamageWeapon, m_pVehicle, 0x18);
VALIDATE_OFFSET(CEventVehicleDamageWeapon, m_pInflictor, 0x20);
VALIDATE_OFFSET(CEventVehicleDamageWeapon, m_eWeaponUsed, 0x28);
#pragma GCC diagnostic pop
