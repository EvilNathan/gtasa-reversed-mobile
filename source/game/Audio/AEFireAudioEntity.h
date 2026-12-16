#pragma once

#include "../../core/Types.h"
#include "AETwinLoopSoundEntity.h" // CAEAudioEntity, CAESound, CVector

// CAEFireAudioEntity — original Audio/AEFireAudioEntity.cpp
// (decl Audio/AEFireAudioEntity.h:41, size 0xA8; StaticInitialise
// in Audio/AudioEngineInit_overlay.cpp). All 7 ledger symbols are
// reimplemented in AEFireAudioEntity.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...), 0x470B70..0x471018 plus 0x559530. Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI. gta-reversed PC was not used.
//
// Base CAEAudioEntity (size 0x90) comes from
// AETwinLoopSoundEntity.h; it is not reversed yet. Vtable
// _ZTV18CAEFireAudioEntity @ 0x82F5E0 (size 0x18): one slot,
// UpdateParameters; the destructor is NOT virtual.
// Ctor/dtor have no out-of-line symbol (inlined into
// FxSystem_c's ctor 0x43EFE4 / dtor): the ctor only sets the
// vtable pointer, ScratchSound.m_pPhysicalEntity = nullptr and
// m_pParentEffectSystem = nullptr, leaving m_pGameEntity,
// m_pFireSound and m_pFireSound2 uninitialised (quirk,
// TERAMATI). It is spelled inline below to match. Note the
// repo CVector zero-initialises its members, so ScratchSound's
// positions are zeroed where the original leaves them
// uninitialised (deviation inherited from Core/Vector.h).
//
// DWARF Int8 is spelled int8 here (same ABI and mangling).
// Member/method access levels are INFERENSI private in the
// original (no DWARF accessibility for the members); kept
// public here, layout unaffected.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Fx/FxSystem.h defines its own layout-true
//   CAEFireAudioEntity (same layout; ctor/dtor defaulted
//   there, so it does not reproduce the ctor writes above —
//   FxSystem.cpp open-codes them). This header cannot be
//   included together with it. Dedupe: delete that definition
//   and include this header; FxSystem.h reaches CAEAudioEntity
//   via AEVehicleAudioEntity.h, whose partial CAEAudioEntity/
//   CAESound also clash with AETwinLoopSoundEntity.h.
// - tests/test_fx_system.cpp and tests/test_fx_manager.cpp
//   define UpdateParameters (and test_fx_system also
//   Initialise/Terminate/AddAudioEvent) as stubs, and
//   tests/collision_stubs.cpp weak-stubs Initialise,
//   AddAudioEvent, Terminate and the vtable. The strong
//   definitions in AEFireAudioEntity.cpp must replace those.

class FxSystem_c;

class CAEFireAudioEntity : public CAEAudioEntity {
public:
    // AEFireAudioEntity.h:45, inlined in the original.
    CAEFireAudioEntity() {
        ScratchSound.m_pPhysicalEntity = nullptr;
        m_pParentEffectSystem = nullptr;
    }
    ~CAEFireAudioEntity() = default; // inlined

    static void StaticInitialise();             // 0x559530
    void Initialise(FxSystem_c* parentEffectSystem); // 0x470B70
    void Terminate();                           // 0x470B7C
    void AddAudioEvent(int32 event,
                       CVector& position);      // 0x470BB0
    void PlayWaterSounds(int32 event,
                         CVector& position);    // 0x470BFC
    void PlayFireSounds(int32 event,
                        CVector& position);     // 0x470D38
    void UpdateParameters(CAESound* sound,
                          int16 playPosition) override; // 0x470ECC

    static int8 m_snLastFireFrequencyIndex; // 0xBAAF98

    CAESound* m_pFireSound;              // 0x90
    CAESound* m_pFireSound2;             // 0x98
    FxSystem_c* m_pParentEffectSystem;   // 0xA0
};
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(CAEFireAudioEntity, 0xA8);
VALIDATE_OFFSET(CAEFireAudioEntity, m_pFireSound, 0x90);
VALIDATE_OFFSET(CAEFireAudioEntity, m_pFireSound2, 0x98);
VALIDATE_OFFSET(CAEFireAudioEntity, m_pParentEffectSystem, 0xA0);
#pragma GCC diagnostic pop
