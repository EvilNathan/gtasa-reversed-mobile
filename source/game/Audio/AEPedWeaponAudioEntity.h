#pragma once

#include "../../core/Types.h"
#include "AEWeaponAudioEntity.h" // CAEWeaponAudioEntity (0xB8) base,
                                 // CAEAudioEntity, CAESound, CVector

// CAEPedWeaponAudioEntity — original
// Audio/AEPedWeaponAudioEntity.cpp (decl
// Audio/AEPedWeaponAudioEntity.h:41, size 0xC8). All 4 ledger
// symbols are reimplemented in AEPedWeaponAudioEntity.cpp from
// the arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...), 0x4798B8..0x4799C8. Status: reversed,
// NOT yet verified on device. Claims are TERAMATI (DWARF/
// disassembly of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI. gta-reversed PC was not used.
//
// Inheritance (DWARF): CAEWeaponAudioEntity (0xB8) <-
// CAEAudioEntity (0x90, layout-true in AETwinLoopSoundEntity.h).
// The base chain comes from AEWeaponAudioEntity.h (via
// AEVehicleAudioEntity.h's partial CAESound/CAEAudioEntity);
// AETwinLoopSoundEntity.h's canonical CAEAudioEntity/CAESound
// cannot be included together with it (duplicate definitions,
// layouts agree) — dedupe at integration by deleting the
// partials in AEVehicleAudioEntity.h. No UpdateParameters
// override: vtable _ZTV23CAEPedWeaponAudioEntity @ 0x8322B8
// (weak/COMDAT, size 0x18) carries the inherited
// CAEWeaponAudioEntity slot. Ctor/dtor have no out-of-line
// symbol (inlined; DWARF decl lines 45/46). The inlined ctor
// as observed at the CPed embedding site only installs the
// vptr and zeroes ScratchSound.m_pPhysicalEntity (+0x20),
// leaving m_bInitialised/m_pParentPed uninitialised (quirk,
// TERAMATI in Peds/Ped.cpp); spelled inline below to match.
// DWARF Bool8 is spelled uint8; tAudioEvent is spelled int32
// (same ABI/mangling).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Peds/Ped.h defines an opaque CAEPedWeaponAudioEntity
//   (size 0xC8, m_bInitialised 0xB8, m_pParentPed 0xC0 — layout
//   agrees, embedded in CPed at +0x470); Ped.cpp,
//   PlayerPed.cpp, Weapons/Weapon.cpp, Task/TaskAttack.cpp,
//   Task/TaskSimplePlayerOnFoot.cpp and
//   Task/TaskComplexUseGoggles.cpp asm-declare methods below.
//   Replace with this header.
// - tests/collision_stubs.cpp weak-stubs all 4 symbols and the
//   vtable; tests/test_ped.cpp stubs all 4 plus the vtable;
//   tests/test_player_ped.cpp, test_weapon.cpp,
//   test_task_simple_fight.cpp,
//   test_task_simple_player_on_foot.cpp and
//   test_task_complex_use_goggles.cpp stub AddAudioEvent;
//   tests/test_bike.cpp stubs the vtable. The strong
//   definitions here must replace those.

class CAEPedWeaponAudioEntity : public CAEWeaponAudioEntity {
public:
    // AEPedWeaponAudioEntity.h:45, inlined in the original.
    CAEPedWeaponAudioEntity() {
        ScratchSound.m_pPhysicalEntity = nullptr;
    }
    ~CAEPedWeaponAudioEntity() = default; // inlined in original

    void AddAudioEvent(int32 event);     // 0x4798B8
    void Initialise(CEntity* entity);    // 0x47992C
    void Terminate();                    // 0x479958
    void Service();                      // 0x479964

    uint8 m_bInitialised; // 0xB8 (Bool8)
    uint8 m_padB9[0x7];
    CPed* m_pParentPed;   // 0xC0
};
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(CAEPedWeaponAudioEntity, 0xC8);
VALIDATE_OFFSET(CAEPedWeaponAudioEntity, m_bInitialised, 0xB8);
VALIDATE_OFFSET(CAEPedWeaponAudioEntity, m_pParentPed, 0xC0);
#pragma GCC diagnostic pop
