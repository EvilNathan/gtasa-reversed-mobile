#pragma once

#include "../../core/Types.h"
#include "AETwinLoopSoundEntity.h" // CAEAudioEntity, CAESound, CVector

// CAEDoorAudioEntity — original Audio/AEDoorAudioEntity.cpp
// (decl Audio/AEDoorAudioEntity.h:35, size 0xA0; StaticInitialise
// in Audio/AudioEngineInit_overlay.cpp). All 6 ledger symbols are
// reimplemented in AEDoorAudioEntity.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...), 0x4702EC..0x47087C plus 0x55951C. Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI. gta-reversed PC was not used.
//
// Base CAEAudioEntity (size 0x90) comes from
// AETwinLoopSoundEntity.h; it is not reversed yet. Vtable
// _ZTV18CAEDoorAudioEntity @ 0x82F5B0 (size 0x18): one slot,
// UpdateParameters; the destructor is NOT virtual.
// Ctor/dtor have no out-of-line symbol (inlined, e.g. into the
// garage array init 0x233468 and CAudioEngine's global init
// 0x234854): the ctor only sets the vtable pointer,
// ScratchSound.m_pPhysicalEntity = nullptr, both event times
// = 0 and m_fDoorTurnSpeedLastFrame = 0, leaving m_pGameEntity
// uninitialised (quirk, TERAMATI). It is spelled inline below
// to match. Note the repo CVector zero-initialises its members,
// so ScratchSound's positions are zeroed where the original
// leaves them uninitialised (deviation inherited from
// Core/Vector.h).
//
// DWARF UInt32 is spelled uint32 here (same ABI and mangling).
// Parameter names are INFERENSI from use (volume is added to
// the event volume, frequency becomes the relative frequency);
// DWARF carries no parameter names. m_fDoorTurnSpeedLastFrame
// is written by the ctor but read/written by none of the 6
// ledger functions (TERAMATI); whether another TU touches it
// is BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Audio/AEScriptAudioEntity.h defines its own layout-true
//   CAEDoorAudioEntity (same layout; ctor/dtor defaulted there,
//   so it does not reproduce the ctor writes above). This header
//   cannot be included together with it. Dedupe: delete that
//   definition and include this header; AEScriptAudioEntity.h
//   reaches CAEAudioEntity via AEVehicleAudioEntity.h, whose
//   partial CAEAudioEntity/CAESound also clash with
//   AETwinLoopSoundEntity.h.
// - Audio/AudioEngine.h defines an opaque CAEDoorAudioEntity
//   (size 0xA0, agrees) with only AddAudioEvent(int, CPhysical*).
//   Replace it with this header.
// - Objects/Garage.h has its own CGarageDoorAudioEntity copy
//   (0xA0, agrees); Objects/Garage.cpp and Objects/Garages.cpp
//   asm-declare AddAudioEvent/Reset. Replace with this header.
// - tests/collision_stubs.cpp weak-stubs AddAudioEvent (both
//   overloads) and Reset; tests/test_audio_engine.cpp,
//   test_ae_script_audio_entity.cpp, test_garage.cpp and
//   test_garages.cpp stub some of them. The strong definitions
//   in AEDoorAudioEntity.cpp must replace those.

class CPhysical;

class CAEDoorAudioEntity : public CAEAudioEntity {
public:
    // AEDoorAudioEntity.h:39, inlined in the original.
    CAEDoorAudioEntity() {
        ScratchSound.m_pPhysicalEntity = nullptr;
        m_nLastGarageDoorEventTimeMs = 0;
        m_nLastEntryExitDoorEventTimeMs = 0;
        m_fDoorTurnSpeedLastFrame = 0.0f;
    }
    ~CAEDoorAudioEntity() = default; // inlined

    static void StaticInitialise(); // 0x55951C
    void Reset();                   // 0x4702EC
    void AddAudioEvent(int32 event, CVector& position, float volume,
                       float frequency); // 0x470308
    void AddAudioEvent(int32 event, CPhysical* physical); // 0x470670
    void UpdateParameters(CAESound* sound,
                          int16 playPosition) override; // 0x470704

    uint32 m_nLastGarageDoorEventTimeMs;    // 0x90
    uint32 m_nLastEntryExitDoorEventTimeMs; // 0x94
    float m_fDoorTurnSpeedLastFrame;        // 0x98
    uint8 m_pad9C[0x4];

private:
    // AEDoorAudioEntity.h:51; no DWARF accessibility, INFERENSI
    // private (the other methods are DWARF public).
    void PlayDoorSound(int16 sound, int32 event, CVector& position,
                       float volume, float frequency); // 0x470504
};
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(CAEDoorAudioEntity, 0xA0);
VALIDATE_OFFSET(CAEDoorAudioEntity, m_nLastGarageDoorEventTimeMs, 0x90);
VALIDATE_OFFSET(CAEDoorAudioEntity, m_nLastEntryExitDoorEventTimeMs,
                0x94);
VALIDATE_OFFSET(CAEDoorAudioEntity, m_fDoorTurnSpeedLastFrame, 0x98);
#pragma GCC diagnostic pop
