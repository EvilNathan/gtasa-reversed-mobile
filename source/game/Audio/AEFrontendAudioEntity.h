#pragma once

#include "../../core/Types.h"
#include "AETwinLoopSoundEntity.h" // CAEAudioEntity (0x90), CAESound, CVector

// CAEFrontendAudioEntity — original
// Audio/AEFrontendAudioEntity.cpp (decl
// Audio/AEFrontendAudioEntity.h:41, size 0x248; Initialise in
// Audio/AudioEngineInit_overlay.cpp). All 7 ledger symbols are
// reimplemented in AEFrontendAudioEntity.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...), 0x47101C..0x47262C plus 0x5590F8. Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI. gta-reversed PC was not used.
//
// Base CAEAudioEntity (size 0x90) comes from
// AETwinLoopSoundEntity.h; it is not reversed yet. Vtable
// _ZTV22CAEFrontendAudioEntity @ 0x82F5F8 (size 0x18): one
// slot, UpdateParameters; the destructor is NOT virtual.
// Ctor/dtor have no out-of-line symbol (inlined into
// _GLOBAL__sub_I_AudioEngine.cpp 0x234774, where the entity is
// embedded in the AudioEngine global at +0xB8): the ctor only
// sets the three vtable pointers, the three
// ScratchSound.m_pPhysicalEntity fields, both twin loops'
// m_bCurrentlyInUse = 0 and their four sound pointers =
// nullptr, leaving every field below uninitialised (quirk,
// TERAMATI). It is spelled inline below to match (the twin
// loops' own inline ctors do their part). Note the repo
// CVector zero-initialises its members, so the scratch
// sounds' positions are zeroed where the original leaves
// them uninitialised (deviation inherited from Core/Vector.h).
//
// DWARF Bool8/Int8/Int16/UInt32 are spelled
// uint8/int8/int16/uint32 here (same ABI and mangling);
// tAudioEvent is spelled int32 (INFERENSI, mangling i).
// AddAudioEvent's float parameters are named volumeOffset /
// frequencyScaling from use (INFERENSI): the first is added
// to the per-event volume, the second is patched into most
// sounds' m_RelativeFrequency after Initialise.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Audio/AudioEngine.h defines an opaque stand-in
//   CAEFrontendAudioEntity (size 0x248, agrees) with only
//   AddAudioEvent/IsLoadingTuneActive/IsRadioTuneSoundActive/
//   Reset declared; it cannot be included together with this
//   header. The definition below supersedes the stand-in.
// - Audio/AudioEngine.cpp asm-declares the vtable with a
//   wrong length prefix (_ZTV23CAEFrontendAudioEntity, also
//   _ZTV13CAEAudioEntity / _ZN23CAETwinLoopSoundEntityD2Ev);
//   the real symbols are _ZTV22... / _ZTV14... / _ZN22... .
// - Audio/AEVehicleAudioEntity.h defines its own partial
//   CAEAudioEntity/CAESound; it cannot be included together
//   with this header (via AETwinLoopSoundEntity.h).
// - tests/collision_stubs.cpp weak-stubs AddAudioEvent,
//   IsLoadingTuneActive, IsRadioTuneSoundActive and Reset
//   (plus the wrong-23 vtable label); tests/test_audio_engine.cpp
//   defines four methods strong against the opaque stand-in
//   and tests/test_bike.cpp weak-stubs the wrong-23 vtable.
//   The strong definitions in AEFrontendAudioEntity.cpp must
//   replace those.

class CAEFrontendAudioEntity : public CAEAudioEntity {
public:
    // AEFrontendAudioEntity.h:45, inlined in the original.
    CAEFrontendAudioEntity() {
        ScratchSound.m_pPhysicalEntity = nullptr;
    }
    ~CAEFrontendAudioEntity() = default; // inlined

    void Initialise();                  // 0x5590F8
    void Terminate();                   // 0x47101C
    void Reset();                       // 0x471038
    uint8 IsLoadingTuneActive();        // 0x471060 (Bool8)
    void AddAudioEvent(int32 event, float volumeOffset,
                       float frequencyScaling); // 0x471088
    void UpdateParameters(CAESound* sound,
                          int16 playPosition) override; // 0x4724A0
    uint8 IsRadioTuneSoundActive();     // 0x4725F8 (Bool8)

    uint8 m_bWakeupAmplifierEventTriggered;   // 0x90 (Bool8)
    int8 m_nLoadingTrackIndex;                // 0x91
    int16 m_nLastRetuneSoundID;               // 0x92
    int16 m_BulletPassCount;                  // 0x94
    int16 m_BulletPassBank;                   // 0x96
    uint32 m_LastPickupEventFrame;            // 0x98
    uint32 m_LastPartMissionCompleteEventFrame; // 0x9C
    uint32 m_LastBulletPassEventFrame;        // 0xA0
    uint32 m_nResprayStartTimeMs;             // 0xA4
    uint32 m_nLastFrontendTimerCountTimeMs;   // 0xA8
    uint8 m_padAC[0x4];
    CAESound* m_pWakeupAmplifierSound;        // 0xB0
    CAETwinLoopSoundEntity m_RadioTuneSound;        // 0xB8
    CAETwinLoopSoundEntity m_RadioTuneSoundInPause; // 0x180
};
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(CAEFrontendAudioEntity, 0x248);
VALIDATE_OFFSET(CAEFrontendAudioEntity,
                m_bWakeupAmplifierEventTriggered, 0x90);
VALIDATE_OFFSET(CAEFrontendAudioEntity, m_nLoadingTrackIndex, 0x91);
VALIDATE_OFFSET(CAEFrontendAudioEntity, m_nLastRetuneSoundID, 0x92);
VALIDATE_OFFSET(CAEFrontendAudioEntity, m_BulletPassCount, 0x94);
VALIDATE_OFFSET(CAEFrontendAudioEntity, m_BulletPassBank, 0x96);
VALIDATE_OFFSET(CAEFrontendAudioEntity, m_LastPickupEventFrame, 0x98);
VALIDATE_OFFSET(CAEFrontendAudioEntity,
                m_LastPartMissionCompleteEventFrame, 0x9C);
VALIDATE_OFFSET(CAEFrontendAudioEntity, m_LastBulletPassEventFrame,
                0xA0);
VALIDATE_OFFSET(CAEFrontendAudioEntity, m_nResprayStartTimeMs, 0xA4);
VALIDATE_OFFSET(CAEFrontendAudioEntity,
                m_nLastFrontendTimerCountTimeMs, 0xA8);
VALIDATE_OFFSET(CAEFrontendAudioEntity, m_pWakeupAmplifierSound, 0xB0);
VALIDATE_OFFSET(CAEFrontendAudioEntity, m_RadioTuneSound, 0xB8);
VALIDATE_OFFSET(CAEFrontendAudioEntity, m_RadioTuneSoundInPause,
                0x180);
#pragma GCC diagnostic pop
