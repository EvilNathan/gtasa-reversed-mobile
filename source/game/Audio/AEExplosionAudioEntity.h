#pragma once

#include "../../core/Types.h"
#include "AETwinLoopSoundEntity.h" // CAEAudioEntity, CAESound, CVector

// CAEExplosionAudioEntity — original
// Audio/AEExplosionAudioEntity.cpp (decl
// Audio/AEExplosionAudioEntity.h:34, size 0x98; StaticInitialise
// in Audio/AudioEngineInit_overlay.cpp). All 3 ledger symbols
// are reimplemented in AEExplosionAudioEntity.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...), 0x47087C..0x470B70 plus 0x5594F4.
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI. gta-reversed PC was not
// used.
//
// Base CAEAudioEntity (size 0x90) comes from
// AETwinLoopSoundEntity.h; it is not reversed yet. Vtable
// _ZTV23CAEExplosionAudioEntity @ 0x82F5C8 (size 0x18): one
// slot, UpdateParameters; the destructor is NOT virtual.
// Ctor/dtor have no out-of-line symbol (inlined, e.g. the
// CExplosion::m_ExplosionAudioEntity global in
// _GLOBAL__sub_I_Explosion.cpp 0x239D90): the ctor only sets
// the vtable pointer, ScratchSound.m_pPhysicalEntity = nullptr
// and m_nLastExplosionFrequencyIndex = 0, leaving m_pGameEntity
// uninitialised (quirk, TERAMATI). It is spelled inline below
// to match. Note the repo CVector zero-initialises its
// members, so ScratchSound's positions are zeroed where the
// original leaves them uninitialised (deviation inherited from
// Core/Vector.h).
//
// DWARF Int8 is spelled int8 here (same ABI and mangling).
// Member/method access levels are INFERENSI private in the
// original (no DWARF accessibility for the member); kept
// public here, layout unaffected.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Audio/AEScriptAudioEntity.h defines a layout-true partial
//   CAEExplosionAudioEntity (size 0x98, agrees; ctor/dtor
//   defaulted there, so it does not reproduce the ctor writes
//   above) on top of AEVehicleAudioEntity.h's partial
//   CAEAudioEntity/CAESound. This header cannot be included
//   together with it. Dedupe: delete the partial definition
//   there and include this header; Weapons/Explosion.cpp
//   currently reaches the class through AEScriptAudioEntity.h.
// - Audio/AudioEngine.h embeds an opaque
//   CAEExplosionAudioEntity-sized member; replace with this
//   header when deduping.
// - tests/test_ae_script_audio_entity.cpp defines
//   AddAudioEvent as a stub, tests/test_explosion.cpp
//   asm-stubs it and tests/collision_stubs.cpp weak-stubs it.
//   The strong definition in AEExplosionAudioEntity.cpp must
//   replace those.

class CAEExplosionAudioEntity : public CAEAudioEntity {
public:
    // AEExplosionAudioEntity.h:38, inlined in the original.
    CAEExplosionAudioEntity() {
        ScratchSound.m_pPhysicalEntity = nullptr;
        m_nLastExplosionFrequencyIndex = 0;
    }
    ~CAEExplosionAudioEntity() = default; // inlined

    static void StaticInitialise(); // 0x5594F4
    void AddAudioEvent(int32 event, CVector& position,
                       float volume); // 0x47087C
    void UpdateParameters(CAESound* sound,
                          int16 playPosition) override; // 0x470B40

    int8 m_nLastExplosionFrequencyIndex; // 0x90
    uint8 m_pad91[0x7];
};
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(CAEExplosionAudioEntity, 0x98);
VALIDATE_OFFSET(CAEExplosionAudioEntity,
                m_nLastExplosionFrequencyIndex, 0x90);
#pragma GCC diagnostic pop
