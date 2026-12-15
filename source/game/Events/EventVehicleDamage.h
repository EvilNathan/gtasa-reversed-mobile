#pragma once

#include "EventEditableResponse.h" // canonical base (size 0x18)

// CEventVehicleDamage — original Event/Events.h:2732 (DWARF,
// byte_size 0x30, inherits CEventEditableResponse), bodies in
// Event/Events.cpp plus inline virtuals at 0x44E7E0..0x44E7FC.
// All 11 ledger CEventVehicleDamage symbols are reimplemented
// in EventVehicleDamage.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...c6af11,
// verified). Status: reversed, NOT yet verified on device.
// Claims TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// The class is abstract: GetEventType (slot 2) and
// CloneEditable (slot 17) stay __cxa_pure_virtual in its
// vtable _ZTV19CEventVehicleDamage @ 0x82E2B0 (address point
// +0x10, 18 slots TERAMATI from relocations), to be filled by
// CEventVehicleDamageWeapon / CEventVehicleDamageCollision.
// Overrides here: 0/1 ~D1/D2/D0, 3 GetEventPriority,
// 4 GetLifeTime, 6 AffectsPed, 8 IsCriminalEvent,
// 9 ReportCriminalEvent, 11 GetSourceEntity,
// 13 GetLocalSoundLevel; slot 5 Clone and 10
// HasEditableResponse are the CEventEditableResponse bodies,
// the rest inherited CEvent bodies.
//
// The destructor is pure virtual (INFERENSI from D0 @ 0x44AE08
// being a bare `brk #1` trap while D1/D2 @ 0x44ADB4 have a real
// body, the same pattern as CEvent/CEventEditableResponse);
// the definition is still provided out of line, as the
// original does. Only the C2 constructor exists in the locked
// build (no C1 ledger symbol), so the declaration carries an
// asm label pinning it to C2; derived constructors in the
// original call C2 directly (TERAMATI).
//
// DWARF also declares inline getters GetVehicle (Events.h:2756),
// GetInflictor (:2757) and GetWeaponUsed (:2758) with no ledger
// symbols (inlined everywhere, INFERENSI); not declared here.
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here):
// - Vehicles/Vehicle.cpp carries a local stand-in class
//   (pad 0x38, larger than the real 0x30) constructing a stack
//   event; it references the C1 constructor, which does not
//   exist in the locked build. Replace with this header (the
//   class is abstract, so that stack use needs the concrete
//   derived class the original used there, BELUM TERBUKTI
//   which one).
// - Asm-labelled C1/D1 externals in Vehicles/Automobile.cpp
//   (which also names the collision vtable with a wrong length
//   prefix, _ZTV30... for _ZTV28...) and their test stubs must
//   be dropped in favour of this header; the C2/D1/D2 externals
//   in Weapons/Weapon.cpp, Task/TaskAttack.cpp and
//   Task/TaskComplexFleeAnyMeans.cpp are satisfied by the
//   definitions here but should likewise move to this header.
// - tests/collision_stubs.cpp carries weak stubs for the
//   C1/D1 and C2/D2 symbols; the strong definitions here win
//   for C2/D1/D2, the C1 stub stays inert.

class CVehicle;
class CEntity;
enum eWeaponType : int32; // full enum in Weapons/Weapon.h

class CEventVehicleDamage : public CEventEditableResponse {
public:
    // Protected in the original (DWARF Events.h:2761-2763);
    // public here so VALIDATE_OFFSET and host tests can name
    // them. Access does not affect ABI.
    CVehicle* m_pVehicle;      // 0x18
    CEntity* m_pInflictor;     // 0x20
    eWeaponType m_eWeaponUsed; // 0x28
    // 0x2C..0x2F tail padding

    // 0x44AD3C. Registers references on both non-null
    // entities, vehicle first; m_pInflictor is re-read after
    // the vehicle registration (quirk TERAMATI).
    CEventVehicleDamage(CVehicle* vehicle, CEntity* inflictor,
                        const eWeaponType weaponUsed)
        asm("_ZN19CEventVehicleDamageC2EP8CVehicleP7CEntity11eWeaponType");
    ~CEventVehicleDamage() override = 0; // D1/D2 0x44ADB4,
                                          // D0 trap 0x44AE08

    int32 GetEventPriority() const override; // 0x44E7E0, 49
    int32 GetLifeTime() const override;      // 0x44E7E8, 0
    // 0x44AE0C. False for a dead ped or no inflictor. A ped
    // riding as passenger (bInVehicle byte +0x585 bit 0, in a
    // vehicle with a driver at +0x5A0) is unaffected even in
    // the damaged vehicle (quirk TERAMATI); otherwise affected
    // iff the ped's vehicle (+0x708) is m_pVehicle (which must
    // be non-null).
    bool AffectsPed(CPed* ped) const override;
    float GetLocalSoundLevel() const override; // 0x44E7F0, 55
    // 0x44AE84. A vehicle inflictor (entity type byte +0x5A
    // & 7 == 2) with a driver (+0x5A0) reports the driver as
    // the source; anything else reports the inflictor itself
    // (possibly null).
    CEntity* GetSourceEntity() const override;
    // 0x44AEAC. True when the inflictor is a player ped
    // (type 3 + IsPlayer) or a vehicle driven by the player.
    bool IsCriminalEvent() const override;
    // 0x44AF1C. Only for a ped type 6 victim (INFERENSI: cop)
    // does it register crime type 8 at the inflictor's
    // position; the ped type is re-read after the
    // PoliceDontCare query (quirk TERAMATI).
    void ReportCriminalEvent(CPed* ped) const override;
};

VALIDATE_SIZE(CEventVehicleDamage, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventVehicleDamage, m_pVehicle, 0x18);
VALIDATE_OFFSET(CEventVehicleDamage, m_pInflictor, 0x20);
VALIDATE_OFFSET(CEventVehicleDamage, m_eWeaponUsed, 0x28);
#pragma GCC diagnostic pop
