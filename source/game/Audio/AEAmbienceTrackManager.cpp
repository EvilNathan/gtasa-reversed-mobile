// CAEAmbienceTrackManager — see AEAmbienceTrackManager.h.
// Reversed from the arm64 disassembly of the locked build;
// NOT verified on device. Quirks of the original are
// preserved and marked "quirk" where they look like bugs.
#include "AEAmbienceTrackManager.h"

#include <cmath>

#include "../Core/Camera.h"    // TheCamera
#include "../Core/Game.h"      // CGame::currArea
#include "../Core/GameLogic.h" // CGameLogic::LaRiotsActiveHere
#include "../Core/Stats.h"     // CStats::FindMostFavoriteRadioStation
#include "../Core/Timer.h"     // CTimer
#include "../Renderer/CullZones.h" // CCullZones::Cam/PlayerNoRain
#include "../Renderer/Weather.h"   // CWeather::Sandstorm/UnderWaterness
#include "AEAudioHardware.h"       // AEAudioHardware

// --- externals not yet reversed / conflicting headers --------
// Minimal local declarations (cpp only) so this TU does not
// pull in AudioEngine.h, which defines an opaque
// CAEAmbienceTrackManager. Mangling checked against nm /
// relocations (TERAMATI).

struct tVehicleAudioSettings;

class CAudioEngine {
public:
    uint8 IsCutsceneTrackActive(); // 0x49B7D4
    uint8 IsRadioOn();             // 0x49B024
    void StartRadio(int8 station, int8 a); // 0x49B3B4
    void StopRadio(tVehicleAudioSettings* settings,
                   uint8 a);           // 0x49B46C
    int8 GetCurrentRadioStationID();   // 0x49B538
    uint8 IsVehicleRadioActive();      // 0x49AAE4
    void ReportFrontendAudioEvent(int32 event, float a,
                                  float b); // 0x49AADC
};
extern CAudioEngine AudioEngine; // 0xBB65F8

bool IsPostLoading(); // 0x49AB74

class CAEAudioUtility {
public:
    static int GetRandomNumberInRange(int min, int max); // 0x46DBD0
};

class CAEAudioEnvironment {
public:
    static void GetPositionRelativeToCamera(CVector* out,
                                            CVector* pos); // 0x46C2E0
    static float GetDistanceAttenuation(float distance);    // 0x46C4D8
};

// CAudioZones (Audio/audiozones.h, not reversed yet; layout
// TERAMATI from DWARF). Only the statics read here.
class CAudioZoneData {
public:
    char m_Name[8];   // 0x00
    int16 m_Sound;    // 0x08
    int16 m_bActive;  // 0x0A
};
VALIDATE_SIZE(CAudioZoneData, 0xC);
VALIDATE_OFFSET(CAudioZoneData, m_Sound, 0x08);

class CAudioSphere : public CAudioZoneData {
public:
    CVector m_Coors; // 0x0C
    float m_Range;   // 0x18
};
VALIDATE_SIZE(CAudioSphere, 0x1C);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CAudioSphere, m_Coors, 0x0C);
#pragma GCC diagnostic pop

class CAudioBox : public CAudioZoneData {
public:
    int16 m_iMinX; // 0x0C
    int16 m_iMinY; // 0x0E
    int16 m_iMinZ; // 0x10
    int16 m_iMaxX; // 0x12
    int16 m_iMaxY; // 0x14
    int16 m_iMaxZ; // 0x16
};
VALIDATE_SIZE(CAudioBox, 0x18);

class CAudioZones {
public:
    static CAudioSphere m_aSpheres[3];   // 0xBB9550
    static CAudioBox m_aBoxes[158];      // 0xBB95A4
    static int32 m_NumActiveSpheres;     // 0xBBA47C
    static int32 m_NumActiveBoxes;       // 0xBBA480
    static int32 m_aActiveSpheres[10];   // 0xBBA484
    static int32 m_aActiveBoxes[10];     // 0xBBA4AC
};

// CMenuManager::m_MainMenu is at +0xB9 (TERAMATI,
// HUD/MenuManager.h); that header cannot be included here
// (CRGBA/CRect redefinitions), so reach it by offset like
// AERadioTrackManager.cpp does.
extern uint8 FrontEndMenuManager[] asm("FrontEndMenuManager"); // 0xC1DE40
extern volatile bool CLoadingScreen_m_bActive
    asm("_ZN14CLoadingScreen9m_bActiveE"); // 0xC20ED8

namespace {

bool MainMenuOrCodePause() {
    return (FrontEndMenuManager[0xB9] | CTimer::m_CodePause) & 0xFF;
}

// Inlined CPlaceable position read (TERAMATI at both sites):
// m_pMat->tz when a matrix is allocated, else the simple
// transform's z.
float CameraZ() {
    const CVector* pos =
        TheCamera.m_pMat
            ? reinterpret_cast<const CVector*>(&TheCamera.m_pMat->tx)
            : &TheCamera.m_transform.m_translate;
    return pos->z;
}

} // namespace

// .data initial values TERAMATI from the locked build:
// station/handle/special/previous-play -1, the rest 0.
CAEAmbienceTrackManager AEAmbienceTrackManager = {
    0, 0, 0, -1, -1, 0, -1, -1, 0, 0.0f, 0.0f,
    {0, 0, 0, {}}, {0, 0, 0, {}}};

// 0x558F44. Quirk: only the fields below are written;
// override/last/start/station, status, previous times,
// ActiveSettings and PlayingTrackID's neighbours keep
// whatever they held.
uint8 CAEAmbienceTrackManager::Initialise(int hardwareClientHandle) {
    m_nHardwareClientHandle = hardwareClientHandle;
    m_nAmbienceStatus = 8;
    m_RequestedSettings.TrackFlags = 3;
    m_fAmbienceVolume = -100.0f;
    m_fAmbienceFrequencyScalingFactor = 1.0f;
    m_RequestedSettings.TrackID = -1;
    m_RequestedSettings.PlayingTrackID = -1;
    return 1;
}

// 0x46B02C
void CAEAmbienceTrackManager::Service(int playTime) {
    if (!((AudioEngine.IsCutsceneTrackActive() |
           CTimer::m_UserPause) &
          0xFF) &&
        !MainMenuOrCodePause() && !CLoadingScreen_m_bActive)
        UpdateAmbienceTrackAndVolume();

    switch (m_nAmbienceStatus) {
    case 0: { // start requested
        if (IsPostLoading())
            break;
        int startOffsetMs = 0;
        if (!m_bStartAmbienceAtBeginning) {
            if (m_nPreviousAmbiencePlayTimeMs < 0) {
                startOffsetMs =
                    CAEAudioUtility::GetRandomNumberInRange(0, 600000);
            } else {
                int resumed = m_nPreviousAmbienceStopTimeMs == 0
                                  ? m_nPreviousAmbiencePlayTimeMs
                                  : m_nPreviousAmbiencePlayTimeMs -
                                        static_cast<int>(
                                            m_nPreviousAmbienceStopTimeMs) +
                                        static_cast<int>(
                                            CTimer::m_snTimeInMilliseconds);
                int floor = m_nPreviousAmbiencePlayTimeMs + 7000;
                startOffsetMs = resumed > floor ? resumed : floor;
            }
        }
        AEAudioHardware.PlayTrack(
            static_cast<uint32>(m_RequestedSettings.TrackID), -1,
            static_cast<uint32>(startOffsetMs),
            m_RequestedSettings.TrackFlags, false, false);
        m_nAmbienceStatus = 1;
        break;
    }
    case 1:
        if (playTime == -2)
            m_nAmbienceStatus = 2;
        break;
    case 2: // StartTrackPlayback inlined, then status 3
        StartTrackPlayback();
        m_nAmbienceStatus = 3;
        break;
    case 3: { // CheckForPause inlined, plus channel volume
        CheckForPause();
        AEAudioHardware.SetChannelVolume(
            static_cast<int16>(m_nHardwareClientHandle), 0,
            m_fAmbienceVolume, 0);
        break;
    }
    case 4: // stop requested
        if (m_RequestedSettings.TrackID ==
            m_nSpecialMissionAmbienceTrackID) {
            m_nPreviousAmbiencePlayTimeMs = -1;
            m_nPreviousAmbienceStopTimeMs = 0;
        } else {
            m_nPreviousAmbiencePlayTimeMs = playTime;
            m_nPreviousAmbienceStopTimeMs =
                CTimer::m_snTimeInMilliseconds;
        }
        m_fAmbienceVolume = -100.0f;
        AEAudioHardware.StopTrack();
        m_nAmbienceStatus = 7;
        break;
    case 5:
        AEAudioHardware.StopSound(
            static_cast<int16>(m_nHardwareClientHandle), 0);
        m_nAmbienceStatus = 6;
        break;
    case 6:
        AEAudioHardware.StopTrack();
        m_nAmbienceStatus = 7;
        break;
    case 7:
        if (playTime == -7 || playTime == -2)
            AEAudioHardware.StopTrack();
        else if (playTime == -6)
            m_nAmbienceStatus = 8;
        break;
    default:
        break;
    }
}

// 0x46B2FC. The goto labels mirror the original's shared
// tails (stationCheck/radioStation/noStation and the
// underwater/riot fallbacks) so no branch is re-derived.
void CAEAmbienceTrackManager::UpdateAmbienceTrackAndVolume() {
    m_bOverrideRadio = 0;
    m_bStartAmbienceAtBeginning = 0;
    int trackID = m_nSpecialMissionAmbienceTrackID;
    int8 oldStation = m_nAmbienceRadioStation;
    m_nAmbienceRadioStation = -1;
    float volume = -6.0f;       // target ambience volume
    float freqTarget = 1.0f;    // underwater freq target
    float underwaterVolume = 0; // underwater volume target
    bool bSandstorm = false;    // INFERENSI name
    // Quirk: only the sphere path fills zonePos; a distance
    // zone reached via an active box reads it uninitialised
    // in the original (TERAMATI), so it is left raw here.
    float zonePos[3];
    CVector relPos;

    if (trackID >= 0) { // special mission track
        m_bStartAmbienceAtBeginning = 1;
        m_bOverrideRadio = 1;
        volume = -6.0f;
        goto stationCheck;
    }

    if (CWeather::Sandstorm > 0.0f) {
        bSandstorm = true;
        if (CGame::currArea == 0 && !CCullZones::PlayerNoRain() &&
            !CCullZones::CamNoRain()) {
            volume = log10f(CWeather::Sandstorm) * 20.0f - 6.0f;
            trackID = 167;
            goto stationCheck;
        }
    }

    {
        int16 zoneSound;
        if (CAudioZones::m_NumActiveSpheres >= 1) {
            const CAudioSphere& sphere =
                CAudioZones::m_aSpheres[CAudioZones::m_aActiveSpheres[0]];
            zonePos[0] = sphere.m_Coors.x;
            zonePos[1] = sphere.m_Coors.y;
            zonePos[2] = sphere.m_Coors.z;
            zoneSound = sphere.m_Sound;
        } else if (CAudioZones::m_NumActiveBoxes >= 1) {
            zoneSound =
                CAudioZones::m_aBoxes[CAudioZones::m_aActiveBoxes[0]]
                    .m_Sound;
        } else {
            volume = -6.0f;
            trackID = -1;
            goto stationCheck;
        }
        volume = -6.0f;
        trackID = -1;
        if (zoneSound < 0)
            goto stationCheck;
        // Zone sound IDs 4..67 (TERAMATI jump table); every
        // other ID keeps trackID -1. Track IDs are the
        // streamed-track indices the original assigns.
        switch (zoneSound) {
        case 4: { // camera height
            float camZ = CameraZ();
            if (camZ <= 1372.0f)
                volume = (1372.0f - camZ) * -9.0f - 6.0f;
            trackID = 143;
            break;
        }
        case 5:
        case 10:
        case 13: { // distance-attenuated
            CAEAudioEnvironment::GetPositionRelativeToCamera(
                &relPos, reinterpret_cast<CVector*>(zonePos));
            float dist = sqrtf(relPos.y * relPos.y +
                               relPos.x * relPos.x +
                               relPos.z * relPos.z);
            volume = CAEAudioEnvironment::GetDistanceAttenuation(
                         dist / 5.0f) -
                     6.0f;
            if (zoneSound == 5)
                trackID = 140;
            else if (zoneSound == 10)
                trackID = 139;
            else {
                m_bOverrideRadio = 1;
                trackID = 157;
            }
            break;
        }
        case 8: trackID = 165; break;
        case 12: trackID = 168; break;
        case 15: trackID = 164; break;
        case 17: trackID = 146; break;
        case 19: trackID = 138; break;
        case 20: trackID = 136; break;
        case 21: trackID = 135; break;
        case 23: trackID = 148; break;
        case 24: trackID = 159; break;
        case 25: trackID = 158; break;
        case 26: trackID = 154; break;
        case 28:
        case 29: trackID = 147; break;
        case 30: // favourite radio station
            m_nAmbienceRadioStation = static_cast<int8>(
                CStats::FindMostFavoriteRadioStation());
            volume = -6.0f;
            trackID = -1;
            break;
        case 34: trackID = 162; break;
        case 36: trackID = 155; break;
        case 37:
            m_bStartAmbienceAtBeginning = 1;
            trackID = 144;
            break;
        case 39: trackID = 163; break;
        case 41:
            m_bOverrideRadio = 1;
            trackID = 169;
            break;
        case 44: trackID = 152; break;
        case 48: trackID = 137; break;
        case 50: trackID = 173; break;
        case 51: trackID = 156; break;
        case 52:
        case 53:
        case 54:
        case 55:
        case 56:
        case 57:
        case 58:
        case 59:
        case 60:
        case 61:
        case 62: // radio stations 1..11
            m_nAmbienceRadioStation =
                static_cast<int8>(zoneSound - 51);
            goto radioStation;
        case 64: trackID = 151; break;
        case 66: trackID = 170; break;
        case 67: trackID = 171; break;
        default:
            break;
        }
    }

stationCheck:
    if (m_nAmbienceRadioStation >= 0)
        goto radioStation;
    goto noStation;

radioStation: // ambience wants a radio station
    if (!AudioEngine.IsRadioOn())
        AudioEngine.StartRadio(m_nAmbienceRadioStation, 2);
    else if (static_cast<uint8>(AudioEngine.GetCurrentRadioStationID()) !=
             static_cast<uint8>(m_nAmbienceRadioStation))
        AudioEngine.StopRadio(nullptr, 0);
    return;

noStation: {
    uint8 radioOn = AudioEngine.IsRadioOn();
    if (oldStation >= 0) {
        if (radioOn)
            AudioEngine.StopRadio(nullptr, 0);
        return;
    }
    if (radioOn) {
        if (m_bOverrideRadio) {
            AudioEngine.StopRadio(nullptr, 0);
            AudioEngine.ReportFrontendAudioEvent(35, 0.0f, 1.0f);
        }
        m_bLastAmbienceOverrodeRadio = m_bOverrideRadio;
        return;
    }
}

    if (trackID < 0)
        goto underwater;

    if (trackID == m_nSpecialMissionAmbienceTrackID) {
        if (m_nAmbienceStatus == 8) {
            m_RequestedSettings.TrackID = trackID;
            m_nAmbienceStatus = 0;
            m_fAmbienceVolume = -2.0f;
            m_fAmbienceFrequencyScalingFactor = 1.0f;
            return;
        }
        if (m_RequestedSettings.TrackID == trackID)
            return;
        goto fadeOutStop;
    }
    if (m_nAmbienceStatus == 8) {
        m_RequestedSettings.TrackID = trackID;
        m_nAmbienceStatus = 0;
        m_fAmbienceVolume = -34.0f;
        m_fAmbienceFrequencyScalingFactor = 1.0f;
        return;
    }
    if (m_RequestedSettings.TrackID != trackID)
        goto fadeOut;
    m_fAmbienceVolume = fminf(m_fAmbienceVolume + 1.0f, volume);
    return;

fadeOut: // requested track differs: fade, then stop
    if (m_fAmbienceVolume > -40.0f) {
        m_fAmbienceVolume += -0.4f;
        return;
    }
fadeOutStop:
    if (static_cast<uint32>(m_nAmbienceStatus) <= 3)
        m_nAmbienceStatus = 4;
    m_bOverrideRadio = 0;
    m_bLastAmbienceOverrodeRadio = 0;
    m_bStartAmbienceAtBeginning = 0;
    return;

underwater: // no track chosen: underwater / riot fallbacks
    if (CWeather::UnderWaterness >= 0.5f) {
        freqTarget = 0.0625f;
        underwaterVolume = 14.0f;
        if (!IsPostLoading())
            goto underwaterTrack;
        goto riot;
    }
    {
        float dz = CameraZ() - TheCamera.HeightOfNearestWater;
        float dist = sqrtf(dz * dz + TheCamera.DistanceToWater *
                                         TheCamera.DistanceToWater);
        underwaterVolume =
            CAEAudioEnvironment::GetDistanceAttenuation(dist / 1.75f) -
            12.0f;
        if (underwaterVolume <= -34.0f)
            goto riot;
        freqTarget = 1.0f;
        if (IsPostLoading())
            goto riot;
    }
underwaterTrack:
    if (m_nAmbienceStatus != 8)
        goto underwaterPlaying;
    m_nAmbienceStatus = 0;
    m_RequestedSettings.TrackID = 174;
    m_fAmbienceVolume = -34.0f;
    m_fAmbienceFrequencyScalingFactor =
        CWeather::UnderWaterness >= 0.5f ? 0.0625f : 1.0f;
    goto freqRamp;
underwaterPlaying:
    if (m_RequestedSettings.TrackID != 174)
        goto underwaterFade;
    if (underwaterVolume > m_fAmbienceVolume)
        m_fAmbienceVolume =
            fminf(m_fAmbienceVolume + 1.0f, underwaterVolume);
    else if (underwaterVolume < m_fAmbienceVolume)
        m_fAmbienceVolume =
            fmaxf(m_fAmbienceVolume - 1.0f, underwaterVolume);
    goto freqRamp;
underwaterFade:
    if (m_fAmbienceVolume > -40.0f) {
        m_fAmbienceVolume += -0.4f;
        goto freqRamp;
    }
    if (static_cast<uint32>(m_nAmbienceStatus) <= 3)
        m_nAmbienceStatus = 4;
    m_bOverrideRadio = 0;
    m_bLastAmbienceOverrodeRadio = 0;
    m_bStartAmbienceAtBeginning = 0;
freqRamp:
    if (freqTarget > m_fAmbienceFrequencyScalingFactor)
        m_fAmbienceFrequencyScalingFactor = fminf(
            m_fAmbienceFrequencyScalingFactor + 0.25f, freqTarget);
    else if (freqTarget < m_fAmbienceFrequencyScalingFactor)
        m_fAmbienceFrequencyScalingFactor = fmaxf(
            m_fAmbienceFrequencyScalingFactor - 0.25f, freqTarget);
    return;

riot:
    if (!CGameLogic::LaRiotsActiveHere() || CGame::currArea != 0)
        goto noRiot;
    if (m_nAmbienceStatus == 8) {
        m_nAmbienceStatus = 0;
        m_RequestedSettings.TrackID = 166;
        m_fAmbienceVolume = -34.0f;
        m_fAmbienceFrequencyScalingFactor = 1.0f;
        return;
    }
    if (m_RequestedSettings.TrackID != 166)
        goto fadeOut;
    m_fAmbienceVolume = fminf(m_fAmbienceVolume + 1.0f, -12.0f);
    return;

noRiot:
    if (m_nAmbienceStatus == 8)
        return;
    if (m_RequestedSettings.TrackID == 174) {
        if (underwaterVolume < -40.0f) {
            if (static_cast<uint32>(m_nAmbienceStatus) <= 3)
                m_nAmbienceStatus = 4;
            m_bOverrideRadio = 0;
            m_bLastAmbienceOverrodeRadio = 0;
            m_bStartAmbienceAtBeginning = 0;
        }
        m_fAmbienceVolume = -100.0f;
        m_fAmbienceFrequencyScalingFactor = 1.0f;
        return;
    }
    if (bSandstorm && m_fAmbienceVolume > -40.0f) {
        m_fAmbienceVolume += -0.4f;
        m_fAmbienceFrequencyScalingFactor = 1.0f;
        return;
    }
    if (static_cast<uint32>(m_nAmbienceStatus) <= 3)
        m_nAmbienceStatus = 4;
    m_bOverrideRadio = 0;
    m_bLastAmbienceOverrodeRadio = 0;
    m_bStartAmbienceAtBeginning = 0;
    if (AudioEngine.IsVehicleRadioActive())
        AudioEngine.StartRadio(AudioEngine.GetCurrentRadioStationID(), 0);
    m_fAmbienceFrequencyScalingFactor = 1.0f;
}

// 0x46BB18
void CAEAmbienceTrackManager::StartTrackPlayback() {
    AEAudioHardware.DisableBassEq();
    AEAudioHardware.SetChannelVolume(
        static_cast<int16>(m_nHardwareClientHandle), 0,
        m_fAmbienceVolume, 0);
    AEAudioHardware.SetChannelFlags(
        static_cast<int16>(m_nHardwareClientHandle), 0, 33);
    AEAudioHardware.StartTrackPlayback();
}

// 0x46BB74. Quirk: the frequency factor is sent twice.
void CAEAmbienceTrackManager::CheckForPause() {
    float factor = 0.0f;
    if (!CTimer::m_UserPause && !MainMenuOrCodePause())
        factor = m_fAmbienceFrequencyScalingFactor;
    AEAudioHardware.SetChannelFrequencyScalingFactor(
        static_cast<int16>(m_nHardwareClientHandle), 0, factor);
    AEAudioHardware.SetChannelFrequencyScalingFactor(
        static_cast<int16>(m_nHardwareClientHandle), 0, factor);
}

// 0x46BC00. Quirk: status/handle/volume/frequency/settings
// are left untouched.
void CAEAmbienceTrackManager::Reset() {
    m_bOverrideRadio = 0;
    m_bLastAmbienceOverrodeRadio = 0;
    m_bStartAmbienceAtBeginning = 0;
    m_nAmbienceRadioStation = -1;
    m_nSpecialMissionAmbienceTrackID = -1;
    m_nPreviousAmbiencePlayTimeMs = -1;
    m_nPreviousAmbienceStopTimeMs = 0;
}

// 0x46BC18
void CAEAmbienceTrackManager::StopAmbienceTrack() {
    if (static_cast<uint32>(m_nAmbienceStatus) <= 3)
        m_nAmbienceStatus = 4;
    m_bOverrideRadio = 0;
    m_bLastAmbienceOverrodeRadio = 0;
    m_bStartAmbienceAtBeginning = 0;
}

// 0x46BC38
uint8 CAEAmbienceTrackManager::IsAmbienceTrackActive() {
    return m_nAmbienceStatus != 8;
}

// 0x46BC48
int8 CAEAmbienceTrackManager::GetAmbienceTrackStatus() {
    // Original: byte table {1,1,2,3,4,4,4,4} for 0..7.
    if (static_cast<uint32>(m_nAmbienceStatus) > 7)
        return 0;
    if (m_nAmbienceStatus <= 1)
        return 1;
    if (m_nAmbienceStatus == 2)
        return 2;
    if (m_nAmbienceStatus == 3)
        return 3;
    return 4;
}

// 0x46BC74
uint8 CAEAmbienceTrackManager::IsAmbienceRadioActive() {
    return m_nAmbienceRadioStation >= 0;
}

// 0x46BC84
void CAEAmbienceTrackManager::PlaySpecialMissionAmbienceTrack(
    int trackID) {
    m_nSpecialMissionAmbienceTrackID = trackID;
}

// 0x46BC8C
void CAEAmbienceTrackManager::StopSpecialMissionAmbienceTrack() {
    if (static_cast<uint32>(m_nAmbienceStatus) <= 3)
        m_nAmbienceStatus = 4;
    Reset();
}
