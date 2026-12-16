#pragma once

#include "../../core/Types.h"
#include "AEWeaponAudioEntity.h" // CAEWeaponAudioEntity (0xB8) base,
                                 // CAEAudioEntity, CAESound, CVector

// CAEGlobalWeaponAudioEntity — original
// Audio/AEGlobalWeaponAudioEntity.cpp (decl
// Audio/AEGlobalWeaponAudioEntity.h:45, size 0xC8). All 5 ledger
// symbols are reimplemented in AEGlobalWeaponAudioEntity.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...), 0x47262C..0x473428.
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI. gta-reversed PC was not
// used.
//
// Inheritance (DWARF): CAEWeaponAudioEntity (0xB8) <-
// CAEAudioEntity (0x90). The base chain therefore comes from
// AEWeaponAudioEntity.h (via AEVehicleAudioEntity.h's partial
// CAESound/CAEAudioEntity); AETwinLoopSoundEntity.h's canonical
// CAEAudioEntity/CAESound cannot be included together with it
// (duplicate definitions, layouts agree) — dedupe at
// integration by deleting the partials in
// AEVehicleAudioEntity.h. Vtable
// _ZTV26CAEGlobalWeaponAudioEntity @ 0x82F610 (size 0x18), one
// slot: UpdateParameters. Ctor/dtor have no out-of-line symbol
// (inlined; DWARF decl lines 49/50), so both are defaulted
// here; the allocation site in CAudioEngine::InitialisePost-
// Loading zeroes the weapon fields, sets
// m_nLastMissileFrequencyIndex = 0 and allocates
// m_pGunFirePhysical (TERAMATI there; which stores belong to
// the inlined ctor vs the caller is BELUM TERBUKTI).
// DWARF int8 is spelled int8; tAudioEvent is spelled int32
// (same ABI/mangling).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Audio/AudioEngine.h defines an opaque
//   CAEGlobalWeaponAudioEntity (0xC8, AddAudioEvent/
//   ServiceAmbientGunFire only) plus its own CAEWeaponAudio-
//   Entity/CAudioEngine; it cannot be included together with
//   this header. Signatures match; the .cpp reaches AudioEngine
//   by asm label instead.
// - tests/collision_stubs.cpp weak-stubs AddAudioEvent/
//   ServiceAmbientGunFire and the vtable; tests/test_audio_
//   engine.cpp defines AddAudioEvent/ServiceAmbientGunFire and
//   the vtable; tests/test_bike.cpp stubs the vtable. The
//   strong definitions here must replace those.

class CAEGlobalWeaponAudioEntity : public CAEWeaponAudioEntity {
public:
    CAEGlobalWeaponAudioEntity() = default;  // inlined in original
    ~CAEGlobalWeaponAudioEntity() = default; // inlined in original

    void AddAudioEvent(int32 event, eWeaponType weapon,
                       CPhysical* physical);          // 0x47262C
    void UpdateParameters(CAESound* sound,
                          int16 playPosition) override; // 0x4728A4
    void ServiceAmbientGunFire();                     // 0x472904
    void PickAmbientGunFire(int32& gunShots,
                            eWeaponType& weapon,
                            int32& delay);            // 0x473398
    void ProjectileFire(eWeaponType weapon,
                        CPhysical* physical,
                        int32 event);                 // 0x47268C

    CPhysical* m_pGunFirePhysical;     // 0xB8
    int8 m_nLastMissileFrequencyIndex; // 0xC0
    uint8 m_padC1[0x7];
};
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(CAEGlobalWeaponAudioEntity, 0xC8);
VALIDATE_OFFSET(CAEGlobalWeaponAudioEntity, m_pGunFirePhysical,
                0xB8);
VALIDATE_OFFSET(CAEGlobalWeaponAudioEntity,
                m_nLastMissileFrequencyIndex, 0xC0);
#pragma GCC diagnostic pop
