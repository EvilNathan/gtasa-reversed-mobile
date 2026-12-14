// Host tests for CAEAmbienceTrackManager. Externals already
// reversed elsewhere are stubbed weak; not-yet-reversed
// externals (CAEAudioUtility, CAEAudioEnvironment,
// CAudioZones) are stubbed strong here only. No libc/std::
// new/delete or vtable/typeinfo stubs.
#include <cmath>
#include <cstdio>
#include <cstring>

#define private public // reach private helpers under test
#include "../source/game/Audio/AEAmbienceTrackManager.h"
#undef private
#include "../source/game/Audio/AEAudioHardware.h"
#include "../source/game/Core/Camera.h"
#include "../source/game/Core/Game.h"
#include "../source/game/Core/GameLogic.h"
#include "../source/game/Core/Stats.h"
#include "../source/game/Core/Timer.h"
#include "../source/game/Renderer/CullZones.h"
#include "../source/game/Renderer/Weather.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECKF(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

// --- recording / control state --------------------------------
static bool cutsceneActive = false, radioOn = false;
static bool vehicleRadioActive = false, postLoading = false;
static bool playerNoRain = false, camNoRain = false;
static bool riotsActive = false;
static int8 currentStation = -1;
static int startRadioCalls = 0, stopRadioCalls = 0;
static int8 lastStartStation = -99, lastStartArg = -99;
static int frontendEvent = -1;
static float frontendA = 0, frontendB = 0;
static int32 favoriteStation = -1;
static int randomValue = 12345;
static float attenuationValue = -10.0f;
static CVector relPosValue = {3.0f, 4.0f, 0.0f};

static int hwPlayTrackCalls = 0, hwStopTrackCalls = 0;
static int hwStopSoundCalls = 0, hwStartPlaybackCalls = 0;
static int hwDisableBassCalls = 0, hwSetVolumeCalls = 0;
static int hwSetFlagsCalls = 0, hwSetFreqCalls = 0;
static uint32 lastPlayTrackID = 0, lastPlayOffset = 0;
static int lastPlayNext = 0;
static char lastPlayFlags = 0;
static float lastVolume = 0, lastFreq = 0;
static int16 lastFlags = 0, lastChannel = -99;

// --- global storage (raw, no ctor runs) ------------------------
asm(".weak AEAudioHardware\n.data\n"
    "AEAudioHardware:\n.zero 8192\n"
    ".globl AudioEngine\nAudioEngine:\n.zero 8192\n"
    ".globl TheCamera\nTheCamera:\n.zero 8192\n"
    ".globl FrontEndMenuManager\nFrontEndMenuManager:\n.zero 8192\n"
    ".text");
extern uint8 FrontEndMenuManager[] asm("FrontEndMenuManager");

// --- weak stubs: already reversed ------------------------------
__attribute__((weak)) void CAEAudioHardware::PlayTrack(
    uint32 trackID, int nextTrackID, uint32 startOffsetMs,
    char trackFlags, bool, bool) {
    hwPlayTrackCalls++;
    lastPlayTrackID = trackID;
    lastPlayNext = nextTrackID;
    lastPlayOffset = startOffsetMs;
    lastPlayFlags = trackFlags;
}
__attribute__((weak)) void CAEAudioHardware::StopTrack() {
    hwStopTrackCalls++;
}
__attribute__((weak)) void CAEAudioHardware::StopSound(int16, uint16) {
    hwStopSoundCalls++;
}
__attribute__((weak)) void CAEAudioHardware::StartTrackPlayback() {
    hwStartPlaybackCalls++;
}
__attribute__((weak)) void CAEAudioHardware::DisableBassEq() {
    hwDisableBassCalls++;
}
__attribute__((weak)) void CAEAudioHardware::SetChannelVolume(
    int16 channel, uint16, float volume, uint8) {
    hwSetVolumeCalls++;
    lastChannel = channel;
    lastVolume = volume;
}
__attribute__((weak)) void CAEAudioHardware::SetChannelFlags(
    int16, uint16, int16 flags) {
    hwSetFlagsCalls++;
    lastFlags = flags;
}
__attribute__((weak)) void
CAEAudioHardware::SetChannelFrequencyScalingFactor(int16, uint16,
                                                   float factor) {
    hwSetFreqCalls++;
    lastFreq = factor;
}

#define WEAK_FN(name, mangled) \
    __attribute__((weak)) name asm(mangled); \
    __attribute__((weak)) name
WEAK_FN(uint8 AudioEngineIsCutsceneTrackActive(void*),
        "_ZN12CAudioEngine21IsCutsceneTrackActiveEv") {
    return cutsceneActive;
}
WEAK_FN(uint8 AudioEngineIsRadioOn(void*),
        "_ZN12CAudioEngine9IsRadioOnEv") {
    return radioOn;
}
WEAK_FN(void AudioEngineStartRadio(void*, int8 station, int8 a),
        "_ZN12CAudioEngine10StartRadioEaa") {
    startRadioCalls++;
    lastStartStation = station;
    lastStartArg = a;
}
WEAK_FN(void AudioEngineStopRadio(void*, void*, uint8),
        "_ZN12CAudioEngine9StopRadioEP21tVehicleAudioSettingsh") {
    stopRadioCalls++;
}
WEAK_FN(int8 AudioEngineGetCurrentRadioStationID(void*),
        "_ZN12CAudioEngine24GetCurrentRadioStationIDEv") {
    return currentStation;
}
WEAK_FN(uint8 AudioEngineIsVehicleRadioActive(void*),
        "_ZN12CAudioEngine20IsVehicleRadioActiveEv") {
    return vehicleRadioActive;
}
WEAK_FN(void AudioEngineReportFrontendAudioEvent(void*, int32 event,
                                                 float a, float b),
        "_ZN12CAudioEngine24ReportFrontendAudioEventEiff") {
    frontendEvent = event;
    frontendA = a;
    frontendB = b;
}
__attribute__((weak)) bool IsPostLoading() { return postLoading; }
__attribute__((weak)) bool CCullZones::PlayerNoRain() {
    return playerNoRain;
}
__attribute__((weak)) bool CCullZones::CamNoRain() { return camNoRain; }
__attribute__((weak)) int32 CStats::FindMostFavoriteRadioStation() {
    return favoriteStation;
}
__attribute__((weak)) bool CGameLogic::LaRiotsActiveHere() {
    return riotsActive;
}
__attribute__((weak)) bool CTimer::m_UserPause;
__attribute__((weak)) bool CTimer::m_CodePause;
__attribute__((weak)) uint32 CTimer::m_snTimeInMilliseconds;
__attribute__((weak)) float CWeather::Sandstorm;
__attribute__((weak)) float CWeather::UnderWaterness;
__attribute__((weak)) eVisibleArea CGame::currArea;
__attribute__((weak)) volatile bool loadingScreenActive
    asm("_ZN14CLoadingScreen9m_bActiveE") = false;

// --- strong stubs: not yet reversed ----------------------------
class CAEAudioUtility {
public:
    static int GetRandomNumberInRange(int, int);
};
int CAEAudioUtility::GetRandomNumberInRange(int, int) {
    return randomValue;
}

class CAEAudioEnvironment {
public:
    static void GetPositionRelativeToCamera(CVector* out, CVector* pos);
    static float GetDistanceAttenuation(float distance);
};
void CAEAudioEnvironment::GetPositionRelativeToCamera(CVector* out,
                                                      CVector*) {
    *out = relPosValue;
}
float CAEAudioEnvironment::GetDistanceAttenuation(float) {
    return attenuationValue;
}

class CAudioZoneData {
public:
    char m_Name[8];
    int16 m_Sound;
    int16 m_bActive;
};
class CAudioSphere : public CAudioZoneData {
public:
    CVector m_Coors;
    float m_Range;
};
class CAudioBox : public CAudioZoneData {
public:
    int16 m_iMinX, m_iMinY, m_iMinZ, m_iMaxX, m_iMaxY, m_iMaxZ;
};
class CAudioZones {
public:
    static CAudioSphere m_aSpheres[3];
    static CAudioBox m_aBoxes[158];
    static int32 m_NumActiveSpheres;
    static int32 m_NumActiveBoxes;
    static int32 m_aActiveSpheres[10];
    static int32 m_aActiveBoxes[10];
};
CAudioSphere CAudioZones::m_aSpheres[3];
CAudioBox CAudioZones::m_aBoxes[158];
int32 CAudioZones::m_NumActiveSpheres;
int32 CAudioZones::m_NumActiveBoxes;
int32 CAudioZones::m_aActiveSpheres[10];
int32 CAudioZones::m_aActiveBoxes[10];

// --- helpers ----------------------------------------------------
static CAEAmbienceTrackManager mgr;

static void ResetState() {
    std::memset(&mgr, 0, sizeof(mgr));
    mgr.m_nAmbienceRadioStation = -1;
    mgr.m_nHardwareClientHandle = 7;
    mgr.m_nAmbienceStatus = 8;
    mgr.m_nSpecialMissionAmbienceTrackID = -1;
    mgr.m_nPreviousAmbiencePlayTimeMs = -1;
    mgr.m_fAmbienceVolume = -34.0f;
    mgr.m_fAmbienceFrequencyScalingFactor = 1.0f;
    mgr.m_RequestedSettings.TrackID = -1;
    mgr.m_RequestedSettings.PlayingTrackID = -1;
    mgr.m_RequestedSettings.TrackFlags = 3;

    cutsceneActive = radioOn = vehicleRadioActive = false;
    postLoading = playerNoRain = camNoRain = riotsActive = false;
    currentStation = -1;
    startRadioCalls = stopRadioCalls = 0;
    frontendEvent = -1;
    favoriteStation = -1;
    attenuationValue = -10.0f;
    relPosValue = {3.0f, 4.0f, 0.0f};
    hwPlayTrackCalls = hwStopTrackCalls = hwStopSoundCalls = 0;
    hwStartPlaybackCalls = hwDisableBassCalls = 0;
    hwSetVolumeCalls = hwSetFlagsCalls = hwSetFreqCalls = 0;
    CTimer::m_UserPause = CTimer::m_CodePause = false;
    CTimer::m_snTimeInMilliseconds = 100000;
    CWeather::Sandstorm = 0.0f;
    CWeather::UnderWaterness = 0.0f;
    CGame::currArea = static_cast<eVisibleArea>(0);
    loadingScreenActive = false;
    FrontEndMenuManager[0xB9] = 0;
    CAudioZones::m_NumActiveSpheres = 0;
    CAudioZones::m_NumActiveBoxes = 0;
    CAudioZones::m_aActiveSpheres[0] = 0;
    CAudioZones::m_aActiveBoxes[0] = 0;
    CAudioZones::m_aSpheres[0].m_Sound = -1;
    CAudioZones::m_aSpheres[0].m_Coors = {0.0f, 0.0f, 0.0f};
    CAudioZones::m_aBoxes[0].m_Sound = -1;
    TheCamera.m_pMat = nullptr;
    TheCamera.m_transform.m_translate = {0.0f, 0.0f, 0.0f};
    TheCamera.DistanceToWater = 0.0f;
    TheCamera.HeightOfNearestWater = 0.0f;
}

static void SetZone(int16 sound) {
    CAudioZones::m_NumActiveSpheres = 1;
    CAudioZones::m_aSpheres[0].m_Sound = sound;
}

int main() {
    // Global .data initial values.
    CHECK(AEAmbienceTrackManager.m_nAmbienceRadioStation == -1);
    CHECK(AEAmbienceTrackManager.m_nHardwareClientHandle == -1);
    CHECK(AEAmbienceTrackManager.m_nSpecialMissionAmbienceTrackID == -1);
    CHECK(AEAmbienceTrackManager.m_nPreviousAmbiencePlayTimeMs == -1);
    CHECK(AEAmbienceTrackManager.m_nAmbienceStatus == 0);

    // Initialise: only the observed fields are written.
    ResetState();
    mgr.m_bOverrideRadio = 9;
    mgr.m_nAmbienceRadioStation = 4;
    mgr.m_ActiveSettings.TrackID = 55;
    CHECK(mgr.Initialise(42) == 1);
    CHECK(mgr.m_nHardwareClientHandle == 42);
    CHECK(mgr.m_nAmbienceStatus == 8);
    CHECKF(mgr.m_fAmbienceVolume, -100.0f);
    CHECKF(mgr.m_fAmbienceFrequencyScalingFactor, 1.0f);
    CHECK(mgr.m_RequestedSettings.TrackID == -1);
    CHECK(mgr.m_RequestedSettings.PlayingTrackID == -1);
    CHECK(mgr.m_RequestedSettings.TrackFlags == 3);
    CHECK(mgr.m_bOverrideRadio == 9);       // quirk: untouched
    CHECK(mgr.m_nAmbienceRadioStation == 4); // quirk: untouched
    CHECK(mgr.m_ActiveSettings.TrackID == 55);

    // Reset / Stop / status queries.
    ResetState();
    mgr.m_bOverrideRadio = mgr.m_bLastAmbienceOverrodeRadio = 1;
    mgr.m_bStartAmbienceAtBeginning = 1;
    mgr.m_nAmbienceRadioStation = 3;
    mgr.m_nSpecialMissionAmbienceTrackID = 99;
    mgr.m_nPreviousAmbiencePlayTimeMs = 5;
    mgr.m_nPreviousAmbienceStopTimeMs = 6;
    mgr.m_nAmbienceStatus = 3;
    mgr.Reset();
    CHECK(mgr.m_bOverrideRadio == 0 && mgr.m_bStartAmbienceAtBeginning == 0);
    CHECK(mgr.m_nAmbienceRadioStation == -1);
    CHECK(mgr.m_nSpecialMissionAmbienceTrackID == -1);
    CHECK(mgr.m_nPreviousAmbiencePlayTimeMs == -1);
    CHECK(mgr.m_nPreviousAmbienceStopTimeMs == 0);
    CHECK(mgr.m_nAmbienceStatus == 3); // quirk: untouched

    const int8 expectStatus[9] = {1, 1, 2, 3, 4, 4, 4, 4, 0};
    for (int s = 0; s <= 8; ++s) {
        mgr.m_nAmbienceStatus = s;
        CHECK(mgr.GetAmbienceTrackStatus() == expectStatus[s]);
        CHECK(mgr.IsAmbienceTrackActive() == (s != 8));
    }
    mgr.m_nAmbienceStatus = -1;
    CHECK(mgr.GetAmbienceTrackStatus() == 0);
    mgr.m_nAmbienceRadioStation = 0;
    CHECK(mgr.IsAmbienceRadioActive() == 1);
    mgr.m_nAmbienceRadioStation = -1;
    CHECK(mgr.IsAmbienceRadioActive() == 0);
    mgr.m_bOverrideRadio = 1;
    CHECK(mgr.DoesAmbienceTrackOverrideRadio() == 1);

    mgr.m_nAmbienceStatus = 2;
    mgr.StopAmbienceTrack();
    CHECK(mgr.m_nAmbienceStatus == 4 && mgr.m_bOverrideRadio == 0);
    mgr.m_nAmbienceStatus = 7;
    mgr.StopAmbienceTrack();
    CHECK(mgr.m_nAmbienceStatus == 7); // only <=3 becomes 4

    mgr.PlaySpecialMissionAmbienceTrack(77);
    CHECK(mgr.m_nSpecialMissionAmbienceTrackID == 77);
    mgr.m_nAmbienceStatus = 1;
    mgr.StopSpecialMissionAmbienceTrack();
    CHECK(mgr.m_nAmbienceStatus == 4);
    CHECK(mgr.m_nSpecialMissionAmbienceTrackID == -1);

    // StartTrackPlayback / CheckForPause.
    ResetState();
    mgr.m_fAmbienceVolume = -12.0f;
    mgr.StartTrackPlayback();
    CHECK(hwDisableBassCalls == 1 && hwStartPlaybackCalls == 1);
    CHECK(hwSetVolumeCalls == 1 && lastChannel == 7);
    CHECKF(lastVolume, -12.0f);
    CHECK(hwSetFlagsCalls == 1 && lastFlags == 33);
    mgr.m_fAmbienceFrequencyScalingFactor = 0.5f;
    mgr.CheckForPause();
    CHECK(hwSetFreqCalls == 2); // quirk: sent twice
    CHECKF(lastFreq, 0.5f);
    CTimer::m_UserPause = true;
    mgr.CheckForPause();
    CHECKF(lastFreq, 0.0f);
    CTimer::m_UserPause = false;
    FrontEndMenuManager[0xB9] = 1; // m_MainMenu
    mgr.CheckForPause();
    CHECKF(lastFreq, 0.0f);

    // Service status machine.
    ResetState();
    mgr.m_nAmbienceStatus = 0;
    mgr.m_RequestedSettings.TrackID = 140;
    mgr.m_bStartAmbienceAtBeginning = 1;
    CTimer::m_UserPause = true; // skip Update (it clears the flag)
    mgr.Service(-1);
    CTimer::m_UserPause = false;
    CHECK(hwPlayTrackCalls == 1 && lastPlayTrackID == 140);
    CHECK(lastPlayNext == -1 && lastPlayOffset == 0);
    CHECK(lastPlayFlags == 3 && mgr.m_nAmbienceStatus == 1);
    mgr.Service(-3);
    CHECK(mgr.m_nAmbienceStatus == 1);
    mgr.Service(-2);
    CHECK(mgr.m_nAmbienceStatus == 2);
    mgr.Service(0);
    CHECK(mgr.m_nAmbienceStatus == 3 && hwStartPlaybackCalls == 1);
    mgr.m_fAmbienceVolume = -9.0f;
    loadingScreenActive = true; // skip Update
    mgr.Service(0); // case 3: pause check + volume
    loadingScreenActive = false;
    CHECK(hwSetFreqCalls == 2 && hwSetVolumeCalls >= 1);
    CHECKF(lastVolume, -9.0f);

    // Case 0 resume offset: random when no previous play time.
    ResetState();
    mgr.m_nAmbienceStatus = 0;
    mgr.m_RequestedSettings.TrackID = 10;
    mgr.Service(-1);
    CHECK(lastPlayOffset == 12345);
    // Previous play/stop: max(prev - stop + now, prev + 7000).
    ResetState();
    mgr.m_nAmbienceStatus = 0;
    mgr.m_RequestedSettings.TrackID = 10;
    mgr.m_nPreviousAmbiencePlayTimeMs = 20000;
    mgr.m_nPreviousAmbienceStopTimeMs = 90000;
    mgr.Service(-1); // 20000-90000+100000=30000 > 27000
    CHECK(lastPlayOffset == 30000);
    ResetState();
    mgr.m_nAmbienceStatus = 0;
    mgr.m_RequestedSettings.TrackID = 10;
    mgr.m_nPreviousAmbiencePlayTimeMs = 20000;
    mgr.m_nPreviousAmbienceStopTimeMs = 0;
    mgr.Service(-1); // max(20000, 27000)
    CHECK(lastPlayOffset == 27000);
    // Post-loading blocks case 0.
    ResetState();
    mgr.m_nAmbienceStatus = 0;
    postLoading = true;
    CTimer::m_UserPause = true; // skip Update
    mgr.Service(-1);
    CHECK(hwPlayTrackCalls == 0 && mgr.m_nAmbienceStatus == 0);

    // Case 4/5/6/7.
    ResetState();
    mgr.m_nAmbienceStatus = 4;
    mgr.m_RequestedSettings.TrackID = 50;
    mgr.m_nSpecialMissionAmbienceTrackID = 50;
    mgr.m_nPreviousAmbiencePlayTimeMs = 111;
    mgr.m_nPreviousAmbienceStopTimeMs = 222;
    mgr.Service(333);
    CHECK(mgr.m_nPreviousAmbiencePlayTimeMs == -1);
    CHECK(mgr.m_nPreviousAmbienceStopTimeMs == 0);
    CHECKF(mgr.m_fAmbienceVolume, -100.0f);
    CHECK(hwStopTrackCalls == 1 && mgr.m_nAmbienceStatus == 7);
    ResetState();
    mgr.m_nAmbienceStatus = 4;
    mgr.m_RequestedSettings.TrackID = 50;
    mgr.Service(333);
    CHECK(mgr.m_nPreviousAmbiencePlayTimeMs == 333);
    CHECK(mgr.m_nPreviousAmbienceStopTimeMs == 100000);
    mgr.m_nAmbienceStatus = 5;
    mgr.Service(0);
    CHECK(hwStopSoundCalls == 1 && mgr.m_nAmbienceStatus == 6);
    mgr.Service(0);
    CHECK(mgr.m_nAmbienceStatus == 7);
    mgr.Service(-7);
    CHECK(mgr.m_nAmbienceStatus == 7 && hwStopTrackCalls >= 1);
    mgr.Service(-6);
    CHECK(mgr.m_nAmbienceStatus == 8);
    CTimer::m_UserPause = true; // skip Update (would start 174)
    mgr.Service(0); // status 8: no-op
    CHECK(mgr.m_nAmbienceStatus == 8);

    // Service skips Update when paused/loading/cutscene.
    ResetState();
    SetZone(8); // would start track 165
    CTimer::m_UserPause = true;
    mgr.Service(0);
    CHECK(mgr.m_RequestedSettings.TrackID == -1);
    ResetState();
    SetZone(8);
    loadingScreenActive = true;
    mgr.Service(0);
    CHECK(mgr.m_RequestedSettings.TrackID == -1);
    ResetState();
    SetZone(8);
    cutsceneActive = true;
    mgr.Service(0);
    CHECK(mgr.m_RequestedSettings.TrackID == -1);
    ResetState();
    SetZone(8);
    mgr.Service(0); // Update starts 165, case 0 plays it
    CHECK(mgr.m_RequestedSettings.TrackID == 165);
    CHECK(mgr.m_nAmbienceStatus == 1);
    CHECK(hwPlayTrackCalls == 1);
    CHECKF(mgr.m_fAmbienceVolume, -34.0f);

    // Update: zone track volume ramps toward -6.
    mgr.m_nAmbienceStatus = 3;
    mgr.m_fAmbienceVolume = -7.0f;
    mgr.UpdateAmbienceTrackAndVolume();
    CHECKF(mgr.m_fAmbienceVolume, -6.0f);
    // Zone gone (track -1, no fallback): fade via noRiot path
    // is covered below; a different zone track fades out.
    SetZone(12); // track 168 != requested 165
    mgr.m_fAmbienceVolume = -10.0f;
    mgr.UpdateAmbienceTrackAndVolume();
    CHECKF(mgr.m_fAmbienceVolume, -10.4f);
    CHECK(mgr.m_nAmbienceStatus == 3);
    mgr.m_fAmbienceVolume = -41.0f;
    mgr.UpdateAmbienceTrackAndVolume();
    CHECK(mgr.m_nAmbienceStatus == 4); // faded past -40: stop

    // Radio zones 52..62 -> stations 1..11.
    ResetState();
    SetZone(52);
    mgr.UpdateAmbienceTrackAndVolume();
    CHECK(mgr.m_nAmbienceRadioStation == 1);
    CHECK(startRadioCalls == 1 && lastStartStation == 1);
    CHECK(lastStartArg == 2);
    ResetState();
    SetZone(62);
    radioOn = true;
    currentStation = 11;
    mgr.UpdateAmbienceTrackAndVolume();
    CHECK(startRadioCalls == 0 && stopRadioCalls == 0);
    currentStation = 3;
    mgr.UpdateAmbienceTrackAndVolume();
    CHECK(stopRadioCalls == 1);
    // Zone 30: favourite station; negative falls through.
    ResetState();
    SetZone(30);
    favoriteStation = 5;
    mgr.UpdateAmbienceTrackAndVolume();
    CHECK(mgr.m_nAmbienceRadioStation == 5 && startRadioCalls == 1);
    ResetState();
    SetZone(30);
    favoriteStation = -1;
    attenuationValue = -30.0f; // no underwater fallback
    mgr.m_nAmbienceStatus = 8;
    mgr.UpdateAmbienceTrackAndVolume();
    CHECK(startRadioCalls == 0 && mgr.m_nAmbienceStatus == 8);

    // Special mission track.
    ResetState();
    mgr.PlaySpecialMissionAmbienceTrack(200);
    mgr.UpdateAmbienceTrackAndVolume();
    CHECK(mgr.m_RequestedSettings.TrackID == 200);
    CHECK(mgr.m_nAmbienceStatus == 0);
    CHECKF(mgr.m_fAmbienceVolume, -2.0f);
    CHECK(mgr.m_bOverrideRadio == 1);
    CHECK(mgr.m_bStartAmbienceAtBeginning == 1);
    // Radio on + override: stop radio + frontend event 35.
    ResetState();
    mgr.PlaySpecialMissionAmbienceTrack(200);
    mgr.m_nAmbienceStatus = 3;
    mgr.m_RequestedSettings.TrackID = 200;
    radioOn = true;
    mgr.UpdateAmbienceTrackAndVolume();
    CHECK(stopRadioCalls == 1 && frontendEvent == 35);
    CHECKF(frontendA, 0.0f);
    CHECKF(frontendB, 1.0f);
    CHECK(mgr.m_bLastAmbienceOverrodeRadio == 1);
    // Old station >=0 + radio on: stop only, no event.
    ResetState();
    mgr.m_nAmbienceRadioStation = 4;
    radioOn = true;
    SetZone(8);
    mgr.UpdateAmbienceTrackAndVolume();
    CHECK(stopRadioCalls == 1 && frontendEvent == -1);
    // Old station >=0 + radio off: return, track not started.
    ResetState();
    mgr.m_nAmbienceRadioStation = 4;
    SetZone(8);
    mgr.UpdateAmbienceTrackAndVolume();
    CHECK(mgr.m_RequestedSettings.TrackID == -1);

    // Sandstorm track 167, volume log10(10)*20-6 = 14 target.
    ResetState();
    CWeather::Sandstorm = 10.0f;
    mgr.UpdateAmbienceTrackAndVolume();
    CHECK(mgr.m_RequestedSettings.TrackID == 167);
    mgr.m_nAmbienceStatus = 3;
    mgr.m_fAmbienceVolume = 13.5f;
    mgr.UpdateAmbienceTrackAndVolume();
    CHECKF(mgr.m_fAmbienceVolume, 14.0f);
    // Suppressed by currArea: falls back to zones (none here,
    // status 8 stays idle in the no-track fallback).
    ResetState();
    CWeather::Sandstorm = 10.0f;
    attenuationValue = -30.0f; // no underwater fallback
    CGame::currArea = static_cast<eVisibleArea>(1);
    mgr.UpdateAmbienceTrackAndVolume();
    CHECK(mgr.m_RequestedSettings.TrackID == -1);
    CHECK(mgr.m_nAmbienceStatus == 8);

    // Camera-height zone 4 and distance zone 5.
    ResetState();
    SetZone(4);
    TheCamera.m_transform.m_translate.z = 1372.0f;
    mgr.UpdateAmbienceTrackAndVolume();
    CHECK(mgr.m_RequestedSettings.TrackID == 143);
    mgr.m_nAmbienceStatus = 3;
    mgr.m_fAmbienceVolume = -7.0f;
    mgr.UpdateAmbienceTrackAndVolume();
    CHECKF(mgr.m_fAmbienceVolume, -6.0f); // (1372-1372)*-9-6
    TheCamera.m_transform.m_translate.z = 1371.0f;
    mgr.m_fAmbienceVolume = -16.0f;
    mgr.UpdateAmbienceTrackAndVolume();
    CHECKF(mgr.m_fAmbienceVolume, -15.0f); // target -15
    ResetState();
    SetZone(5);
    mgr.UpdateAmbienceTrackAndVolume();
    CHECK(mgr.m_RequestedSettings.TrackID == 140);
    mgr.m_nAmbienceStatus = 3;
    mgr.m_fAmbienceVolume = -17.0f; // target attenuation-6=-16
    mgr.UpdateAmbienceTrackAndVolume();
    CHECKF(mgr.m_fAmbienceVolume, -16.0f);
    // Box path (non-distance zone).
    ResetState();
    CAudioZones::m_NumActiveBoxes = 1;
    CAudioZones::m_aBoxes[0].m_Sound = 20;
    mgr.UpdateAmbienceTrackAndVolume();
    CHECK(mgr.m_RequestedSettings.TrackID == 136);

    // Underwater: track 174, freq target 0.0625, volume to 14.
    ResetState();
    CWeather::UnderWaterness = 0.75f;
    mgr.UpdateAmbienceTrackAndVolume();
    CHECK(mgr.m_RequestedSettings.TrackID == 174);
    CHECK(mgr.m_nAmbienceStatus == 0);
    CHECKF(mgr.m_fAmbienceFrequencyScalingFactor, 0.0625f);
    mgr.m_nAmbienceStatus = 3;
    mgr.m_fAmbienceVolume = 13.5f;
    mgr.m_fAmbienceFrequencyScalingFactor = 0.5f;
    mgr.UpdateAmbienceTrackAndVolume();
    CHECKF(mgr.m_fAmbienceVolume, 14.0f);
    CHECKF(mgr.m_fAmbienceFrequencyScalingFactor, 0.25f);
    // Shallow: attenuation -12 target, freq target 1.
    ResetState();
    CWeather::UnderWaterness = 0.25f;
    attenuationValue = 0.0f; // underwaterVolume = -12
    mgr.UpdateAmbienceTrackAndVolume();
    CHECK(mgr.m_RequestedSettings.TrackID == 174);
    CHECKF(mgr.m_fAmbienceFrequencyScalingFactor, 1.0f);
    mgr.m_nAmbienceStatus = 3;
    mgr.m_fAmbienceVolume = -13.0f;
    mgr.UpdateAmbienceTrackAndVolume();
    CHECKF(mgr.m_fAmbienceVolume, -12.0f);
    // Too quiet (<= -34): riot fallback, idle stays idle.
    ResetState();
    attenuationValue = -30.0f; // underwaterVolume = -42
    mgr.UpdateAmbienceTrackAndVolume();
    CHECK(mgr.m_RequestedSettings.TrackID == -1);
    CHECK(mgr.m_nAmbienceStatus == 8);

    // Riot track 166.
    ResetState();
    attenuationValue = -30.0f;
    riotsActive = true;
    mgr.UpdateAmbienceTrackAndVolume();
    CHECK(mgr.m_RequestedSettings.TrackID == 166);
    CHECK(mgr.m_nAmbienceStatus == 0);
    mgr.m_nAmbienceStatus = 3;
    mgr.m_fAmbienceVolume = -13.0f;
    mgr.UpdateAmbienceTrackAndVolume();
    CHECKF(mgr.m_fAmbienceVolume, -12.0f);
    // Riot but indoors (currArea != 0): no riot track.
    ResetState();
    attenuationValue = -30.0f;
    riotsActive = true;
    CGame::currArea = static_cast<eVisibleArea>(2);
    mgr.UpdateAmbienceTrackAndVolume();
    CHECK(mgr.m_RequestedSettings.TrackID == -1);

    // No-track fallback: requested 174 outside water/riot is
    // silenced to -100 with freq reset to 1.
    ResetState();
    attenuationValue = -30.0f; // underwaterVolume -42 < -40
    mgr.m_nAmbienceStatus = 3;
    mgr.m_RequestedSettings.TrackID = 174;
    mgr.m_bOverrideRadio = 1;
    mgr.UpdateAmbienceTrackAndVolume();
    CHECKF(mgr.m_fAmbienceVolume, -100.0f);
    CHECKF(mgr.m_fAmbienceFrequencyScalingFactor, 1.0f);
    CHECK(mgr.m_nAmbienceStatus == 4);
    // Vehicle radio restarts when ambience gives up.
    ResetState();
    attenuationValue = -30.0f;
    mgr.m_nAmbienceStatus = 3;
    mgr.m_RequestedSettings.TrackID = 140;
    vehicleRadioActive = true;
    currentStation = 6;
    mgr.UpdateAmbienceTrackAndVolume();
    CHECK(mgr.m_nAmbienceStatus == 4);
    CHECK(startRadioCalls == 1 && lastStartStation == 6);
    CHECK(lastStartArg == 0);

    if (failures == 0)
        std::printf("all tests passed\n");
    return failures != 0;
}
