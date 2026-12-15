// CAECutsceneTrackManager — see AECutsceneTrackManager.h.
// Reversed from the arm64 disassembly of the locked build;
// NOT verified on device. Quirks of the original are
// preserved and marked "quirk" where they look like bugs.
#include "AECutsceneTrackManager.h"

#include "../Core/Timer.h"    // CTimer::m_UserPause/m_CodePause
#include "AEAudioHardware.h"  // AEAudioHardware

// --- externals not yet reversed / conflicting headers --------
// Minimal local declarations (cpp only) so this TU does not
// pull in AudioEngine.h, which defines an opaque
// CAECutsceneTrackManager. Mangling checked against nm /
// relocations (TERAMATI).

void SetPostLoadingTimer(int ms); // 0x49ABF8
void OS_ThreadSleep(int ms);      // 0x31FE08

// Beat-track index -> streamed track ID (0x86887C, .data;
// TERAMATI initial values 180,175,178,179,178,175,...).
// Element type uint16 TERAMATI (ldrh); the table length is
// BELUM TERBUKTI and no bounds check exists (quirk).
extern uint16 gBeatTrackLookup[] asm("gBeatTrackLookup");

namespace {

bool UserOrCodePause() {
    return (CTimer::m_CodePause | CTimer::m_UserPause) & 0xFF;
}

} // namespace

// .data initial values TERAMATI from the locked build:
// handle -1, everything else 0.
CAECutsceneTrackManager AECutsceneTrackManager = {
    0, 0, {}, -1, 0, {0, 0, 0, 0, 0, {}}, {0, 0, 0, 0, 0, {}}};

// 0x558F1C. Quirk: m_ActiveSettings and the pad bytes at
// +0x02..0x03 keep whatever they held.
uint8 CAECutsceneTrackManager::Initialise(
    int hardwareClientHandle) {
    m_nHardwareClientHandle = hardwareClientHandle;
    m_bStartCutscenePlayback = 0;
    m_bManuallyPauseTrack = 0;
    m_RequestedSettings.TrackFlags = 0;
    m_nCutsceneStatus = 8;
    m_RequestedSettings.TrackID = -1;
    m_RequestedSettings.PlayingTrackID = -1;
    m_RequestedSettings.PlayTime = 0;
    m_RequestedSettings.TrackLengthMs = 0;
    return 1;
}

// 0x46FD30. StartTrackPlayback (case 2) and CheckForPause
// (case 3) are inlined in the original; calling the
// out-of-line helpers is behaviour-identical. The header
// writes happen for every status, including idle/invalid.
void CAECutsceneTrackManager::Service(int playTime) {
    m_ActiveSettings.PlayTime = playTime;
    m_ActiveSettings.TrackLengthMs =
        static_cast<int32>(AEAudioHardware.GetTrackLengthMs());
    m_ActiveSettings.PlayingTrackID =
        AEAudioHardware.GetPlayingTrackID();

    switch (m_nCutsceneStatus) {
    case 0: // start requested
        AEAudioHardware.PlayTrack(
            static_cast<uint32>(m_RequestedSettings.TrackID), -1,
            static_cast<uint32>(m_RequestedSettings.PlayTime),
            m_RequestedSettings.TrackFlags, false, false);
        m_nCutsceneStatus = 1;
        break;
    case 1:
        if (playTime == -2)
            m_nCutsceneStatus = 2;
        break;
    case 2: // wait for PlayPreloadedCutsceneTrack
        if (m_bStartCutscenePlayback) {
            StartTrackPlayback();
            m_nCutsceneStatus = 3;
            m_bStartCutscenePlayback = 0;
        }
        break;
    case 3: // playing
        CheckForPause();
        if (playTime == -6)
            m_nCutsceneStatus = 8;
        break;
    case 4: // stop requested
    case 6: // stopped
        AEAudioHardware.StopTrack();
        m_nCutsceneStatus = 7;
        break;
    case 5: // stopping
        AEAudioHardware.StopSound(
            static_cast<int16>(m_nHardwareClientHandle), 0);
        m_nCutsceneStatus = 6;
        break;
    case 7: // waiting
        if (playTime == -7 || playTime == -2)
            AEAudioHardware.StopTrack();
        else if (playTime == -6)
            m_nCutsceneStatus = 8;
        break;
    default:
        break;
    }
}

// 0x46FEF4. Quirk: flags (39) are sent before volume (-3),
// the reverse of CAEAmbienceTrackManager.
void CAECutsceneTrackManager::StartTrackPlayback() {
    AEAudioHardware.DisableBassEq();
    AEAudioHardware.SetChannelFlags(
        static_cast<int16>(m_nHardwareClientHandle), 0, 39);
    AEAudioHardware.SetChannelVolume(
        static_cast<int16>(m_nHardwareClientHandle), 0, -3.0f, 0);
    AEAudioHardware.StartTrackPlayback();
}

// 0x46FF50
void CAECutsceneTrackManager::CheckForPause() {
    float factor = 0.0f;
    if (!UserOrCodePause())
        factor = m_bManuallyPauseTrack ? 0.0f : 1.0f;
    AEAudioHardware.SetChannelFrequencyScalingFactor(
        static_cast<int16>(m_nHardwareClientHandle), 0, factor);
}

// 0x46FFA0. Quirks: RequestedSettings.TrackFlags,
// PlayingTrackID and TrackLengthMs are left untouched; the
// wait loop has no timeout and sleeps a full second between
// Service calls; SetPostLoadingTimer(30000) brackets both
// ends.
void CAECutsceneTrackManager::PreloadCutsceneTrack(
    int16 trackID, uint8 waitForLoad) {
    SetPostLoadingTimer(30000);
    m_RequestedSettings.PlayTime = 0;
    m_nCutsceneStatus = 0;
    m_RequestedSettings.TrackID = trackID;
    AEAudioHardware.StopTrack();
    AEAudioHardware.Service();
    if (waitForLoad && m_nCutsceneStatus != 2) {
        do {
            Service(static_cast<int>(
                AEAudioHardware.GetTrackPlayTime()));
            AEAudioHardware.Service();
            OS_ThreadSleep(1000);
        } while (m_nCutsceneStatus != 2);
    }
    SetPostLoadingTimer(30000);
}

// 0x470040. Quirk: one 16-bit store, so this also clears
// m_bManuallyPauseTrack.
void CAECutsceneTrackManager::PlayPreloadedCutsceneTrack() {
    m_bStartCutscenePlayback = 1;
    m_bManuallyPauseTrack = 0;
}

// 0x47004C. Quirk: one 16-bit store clears both flag bytes
// even when the status is left alone.
void CAECutsceneTrackManager::StopCutsceneTrack() {
    if (static_cast<uint32>(m_nCutsceneStatus) <= 3)
        m_nCutsceneStatus = 4;
    m_bStartCutscenePlayback = 0;
    m_bManuallyPauseTrack = 0;
}

// 0x470068
uint8 CAECutsceneTrackManager::IsCutsceneTrackActive() {
    return m_nCutsceneStatus != 8;
}

// 0x470078
int8 CAECutsceneTrackManager::GetCutsceneTrackStatus() {
    // Original: byte table {1,1,2,3,4,4,4,4} for 0..7.
    if (static_cast<uint32>(m_nCutsceneStatus) > 7)
        return 0;
    if (m_nCutsceneStatus <= 1)
        return 1;
    if (m_nCutsceneStatus == 2)
        return 2;
    if (m_nCutsceneStatus == 3)
        return 3;
    return 4;
}

// 0x4700A4. Quirk: no bounds check on the lookup index.
void CAECutsceneTrackManager::PreloadBeatTrack(
    int16 beatTrackID, uint8 waitForLoad) {
    PreloadCutsceneTrack(
        static_cast<int16>(gBeatTrackLookup[beatTrackID]),
        waitForLoad);
}

// 0x4700B8
void CAECutsceneTrackManager::PauseTrack(uint8 pause) {
    m_bManuallyPauseTrack = pause;
}
