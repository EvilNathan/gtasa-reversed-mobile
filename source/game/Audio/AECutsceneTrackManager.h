#pragma once

#include "../../core/Types.h"

// CAECutsceneTrackManager — original
// Audio/AECutsceneTrackManager.cpp (decl
// Audio/AECutsceneTrackManager.h:71, size 0x34), plus
// Initialise (Audio/AudioEngineInit_overlay.cpp, 0x558F1C).
// All 11 ledger symbols are reimplemented in
// AECutsceneTrackManager.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256 12527bfd...),
// main body 0x46FD30..0x4700C0. Status: reversed, NOT yet
// verified on device (verified only after Farhan tests on
// real hardware). Claims are TERAMATI (DWARF/disassembly of
// the locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// DWARF Bool8/Int8/Int16/Int32 are spelled
// uint8/int8/int16/int32 here (same ABI and mangling).
// Ctor/dtor are declared in DWARF (header:75/76) but have no
// out-of-line symbol in the locked build; the global
// AECutsceneTrackManager @ 0x868898 (.data) is statically
// initialised, so neither is declared here. Member access
// is kept public (layout unaffected; DWARF members carry no
// accessibility, the private helpers do).
//
// m_nCutsceneStatus values (TERAMATI transitions, names
// INFERENSI): 0 start requested, 1 playing/not started,
// 2 start playback, 3 playing, 4 stop requested,
// 5 stopping, 6 stopped, 7 waiting, 8 idle/no track.
// GetCutsceneTrackStatus maps 0..7 to 1,1,2,3,4,4,4,4 and
// anything else to 0 (TERAMATI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Audio/AudioEngine.h defines an opaque
//   CAECutsceneTrackManager (size 0x34, agrees) plus the
//   AECutsceneTrackManager extern; it cannot be included
//   together with this header. The definitions here
//   supersede it. AudioEngine.cpp also open-codes the
//   Initialise field writes by offset (agrees).
// - tests/test_audio_engine.cpp defines the global and
//   stub methods against the opaque declaration; tests/
//   collision_stubs.cpp has weak inert stubs for 8 of the
//   11 symbols. Both collide once this TU is linked in.

// tCutsceneSettings (AECutsceneTrackManager.h:58, size 0x14;
// member names/offsets TERAMATI from DWARF).
struct tCutsceneSettings {
    int32 TrackID;        // 0x00
    int32 PlayingTrackID; // 0x04
    int PlayTime;         // 0x08
    int32 TrackLengthMs;  // 0x0C
    char TrackFlags;      // 0x10
    uint8 m_pad11[0x3];
};
VALIDATE_SIZE(tCutsceneSettings, 0x14);
VALIDATE_OFFSET(tCutsceneSettings, PlayingTrackID, 0x04);
VALIDATE_OFFSET(tCutsceneSettings, PlayTime, 0x08);
VALIDATE_OFFSET(tCutsceneSettings, TrackLengthMs, 0x0C);
VALIDATE_OFFSET(tCutsceneSettings, TrackFlags, 0x10);

class CAECutsceneTrackManager {
public:
    uint8 Initialise(int hardwareClientHandle); // 0x558F1C
    void Service(int playTime);                 // 0x46FD30
    void PreloadCutsceneTrack(int16 trackID,
                              uint8 waitForLoad); // 0x46FFA0
    void PlayPreloadedCutsceneTrack();            // 0x470040
    void StopCutsceneTrack();                     // 0x47004C
    uint8 IsCutsceneTrackActive();                // 0x470068
    int8 GetCutsceneTrackStatus();                // 0x470078
    void PreloadBeatTrack(int16 beatTrackID,
                          uint8 waitForLoad); // 0x4700A4
    void PauseTrack(uint8 pause);             // 0x4700B8

private:
    void StartTrackPlayback(); // 0x46FEF4
    void CheckForPause();      // 0x46FF50

public:
    uint8 m_bStartCutscenePlayback; // 0x00
    uint8 m_bManuallyPauseTrack;    // 0x01
    uint8 m_pad02[0x2];
    int m_nHardwareClientHandle;         // 0x04
    int m_nCutsceneStatus;               // 0x08
    tCutsceneSettings m_RequestedSettings; // 0x0C
    tCutsceneSettings m_ActiveSettings;    // 0x20
};
VALIDATE_SIZE(CAECutsceneTrackManager, 0x34);
VALIDATE_OFFSET(CAECutsceneTrackManager,
                m_bStartCutscenePlayback, 0x00);
VALIDATE_OFFSET(CAECutsceneTrackManager, m_bManuallyPauseTrack,
                0x01);
VALIDATE_OFFSET(CAECutsceneTrackManager, m_nHardwareClientHandle,
                0x04);
VALIDATE_OFFSET(CAECutsceneTrackManager, m_nCutsceneStatus, 0x08);
VALIDATE_OFFSET(CAECutsceneTrackManager, m_RequestedSettings,
                0x0C);
VALIDATE_OFFSET(CAECutsceneTrackManager, m_ActiveSettings, 0x20);

extern CAECutsceneTrackManager AECutsceneTrackManager; // 0x868898
