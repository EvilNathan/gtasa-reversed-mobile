#pragma once

#include "../../core/Types.h"

// CAEAmbienceTrackManager — original
// Audio/AEAmbienceTrackManager.cpp (decl
// Audio/AEAmbienceTrackManager.h:69, size 0x38), plus
// Initialise (Audio/AudioEngineInit_overlay.cpp, 0x558F44).
// All 12 ledger symbols are reimplemented in
// AEAmbienceTrackManager.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256 12527bfd...),
// main body 0x46B02C..0x46BCB8. Status: reversed, NOT yet
// verified on device (verified only after Farhan tests on
// real hardware). Claims are TERAMATI (DWARF/disassembly of
// the locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// DWARF Bool8/Int8/Int32/UInt32 are spelled
// uint8/int8/int32/uint32 here (same ABI and mangling).
// Ctor/dtor are declared in DWARF (header:73/77) but have no
// out-of-line symbol in the locked build; the global
// AEAmbienceTrackManager @ 0x86797C (.data) is statically
// initialised, so neither is declared here. Member access
// is kept public (layout unaffected; DWARF members carry no
// accessibility, the private helpers do).
//
// m_nAmbienceStatus values (TERAMATI transitions, names
// INFERENSI): 0 start requested, 1 playing/not started,
// 2 start playback, 3 playing, 4 stop requested,
// 5 stopping, 6 stopped, 7 waiting, 8 idle/no track.
// GetAmbienceTrackStatus maps 0..7 to 1,1,2,3,4,4,4,4 and
// anything else to 0 (TERAMATI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Audio/AudioEngine.h defines an opaque
//   CAEAmbienceTrackManager (size 0x38, agrees, only
//   m_bOverrideRadio named) plus the AEAmbienceTrackManager
//   extern; it cannot be included together with this header.
//   The definitions here supersede it.
// - Audio/AEScriptAudioEntity.cpp declares a minimal local
//   CAEAmbienceTrackManager (Play/StopSpecial...); replace
//   with this header.

// tAmbienceSettings (AEAmbienceTrackManager.h:58, size 0xC).
struct tAmbienceSettings {
    int32 TrackID;        // 0x00
    int32 PlayingTrackID; // 0x04
    char TrackFlags;      // 0x08
    uint8 m_pad09[0x3];
};
VALIDATE_SIZE(tAmbienceSettings, 0xC);
VALIDATE_OFFSET(tAmbienceSettings, PlayingTrackID, 0x04);
VALIDATE_OFFSET(tAmbienceSettings, TrackFlags, 0x08);

class CAEAmbienceTrackManager {
public:
    uint8 Initialise(int hardwareClientHandle); // 0x558F44
    void Service(int playTime);                 // 0x46B02C
    void Reset();                               // 0x46BC00
    void StopAmbienceTrack();                   // 0x46BC18
    uint8 IsAmbienceTrackActive();              // 0x46BC38
    int8 GetAmbienceTrackStatus();              // 0x46BC48
    // Declared in DWARF (header:85) but no out-of-line
    // symbol in the locked build; inlined here reading
    // m_bOverrideRadio (INFERENSI, cf. CAudioEngine::
    // DoesAmbienceTrackOverrideRadio @ 0x49BA10).
    uint8 DoesAmbienceTrackOverrideRadio() {
        return m_bOverrideRadio;
    }
    uint8 IsAmbienceRadioActive();              // 0x46BC74
    void PlaySpecialMissionAmbienceTrack(int trackID); // 0x46BC84
    void StopSpecialMissionAmbienceTrack();     // 0x46BC8C

private:
    void UpdateAmbienceTrackAndVolume(); // 0x46B2FC
    void StartTrackPlayback();           // 0x46BB18
    void CheckForPause();                // 0x46BB74

public:
    uint8 m_bOverrideRadio;              // 0x00
    uint8 m_bLastAmbienceOverrodeRadio;  // 0x01
    uint8 m_bStartAmbienceAtBeginning;   // 0x02
    int8 m_nAmbienceRadioStation;        // 0x03
    int m_nHardwareClientHandle;         // 0x04
    int m_nAmbienceStatus;               // 0x08
    int m_nSpecialMissionAmbienceTrackID; // 0x0C
    int m_nPreviousAmbiencePlayTimeMs;   // 0x10
    uint32 m_nPreviousAmbienceStopTimeMs; // 0x14
    float m_fAmbienceVolume;             // 0x18
    float m_fAmbienceFrequencyScalingFactor; // 0x1C
    tAmbienceSettings m_RequestedSettings;   // 0x20
    // Never read or written by any of the 12 functions
    // (TERAMATI; quirk preserved).
    tAmbienceSettings m_ActiveSettings;      // 0x2C
};
VALIDATE_SIZE(CAEAmbienceTrackManager, 0x38);
VALIDATE_OFFSET(CAEAmbienceTrackManager, m_bOverrideRadio, 0x00);
VALIDATE_OFFSET(CAEAmbienceTrackManager, m_nAmbienceRadioStation, 0x03);
VALIDATE_OFFSET(CAEAmbienceTrackManager, m_nHardwareClientHandle, 0x04);
VALIDATE_OFFSET(CAEAmbienceTrackManager, m_nAmbienceStatus, 0x08);
VALIDATE_OFFSET(CAEAmbienceTrackManager,
                m_nSpecialMissionAmbienceTrackID, 0x0C);
VALIDATE_OFFSET(CAEAmbienceTrackManager,
                m_nPreviousAmbiencePlayTimeMs, 0x10);
VALIDATE_OFFSET(CAEAmbienceTrackManager,
                m_nPreviousAmbienceStopTimeMs, 0x14);
VALIDATE_OFFSET(CAEAmbienceTrackManager, m_fAmbienceVolume, 0x18);
VALIDATE_OFFSET(CAEAmbienceTrackManager,
                m_fAmbienceFrequencyScalingFactor, 0x1C);
VALIDATE_OFFSET(CAEAmbienceTrackManager, m_RequestedSettings, 0x20);
VALIDATE_OFFSET(CAEAmbienceTrackManager, m_ActiveSettings, 0x2C);

extern CAEAmbienceTrackManager AEAmbienceTrackManager; // 0x86797C
