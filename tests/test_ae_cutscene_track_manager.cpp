// Host tests for CAECutsceneTrackManager. Externals already
// reversed elsewhere are stubbed weak; not-yet-reversed
// externals with a weak inert stub in collision_stubs.cpp
// (OS_ThreadSleep) and the gBeatTrackLookup table are
// stubbed strong here only. No libc/std:: new/delete or
// vtable/typeinfo stubs.
#include <cstdio>
#include <cstring>

#define private public // reach private helpers under test
#include "../source/game/Audio/AECutsceneTrackManager.h"
#undef private
#include "../source/game/Audio/AEAudioHardware.h"
#include "../source/game/Core/Timer.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// --- recording / control state --------------------------------
static int playTrackCalls = 0, stopTrackCalls = 0;
static int stopSoundCalls = 0, hwServiceCalls = 0;
static int disableBassCalls = 0, setFlagsCalls = 0;
static int setVolumeCalls = 0, startPlaybackCalls = 0;
static int setFreqCalls = 0, postLoadingCalls = 0;
static int sleepCalls = 0, lastSleepMs = 0;
static uint32 lastPlayTrackID = 0, lastPlayOffset = 0;
static int lastPlayNext = 0, lastPostLoadingMs = 0;
static char lastPlayFlags = 0;
static bool lastPlayUser = true, lastPlayUserNext = true;
static int16 lastChannel = -99, lastFlags = 0;
static float lastVolume = 0, lastFreq = 0;
static long trackLengthValue = 123456;
static int playingTrackValue = 77;
static long playTimeQueue[4] = {0, 0, 0, 0};
static int playTimeQueueLen = 0, playTimeQueuePos = 0;
static char orderLog[16] = {0};
static int orderLen = 0;

static void LogOrder(char c) {
    if (orderLen < 15) {
        orderLog[orderLen++] = c;
        orderLog[orderLen] = 0;
    }
}

// --- global storage (raw, no ctor runs) ------------------------
asm(".weak AEAudioHardware\n.data\n"
    "AEAudioHardware:\n.zero 8192\n"
    ".text");

// --- weak stubs: already reversed ------------------------------
__attribute__((weak)) void CAEAudioHardware::PlayTrack(
    uint32 trackID, int nextTrackID, uint32 startOffsetMs,
    char trackFlags, bool userTrack, bool userNextTrack) {
    playTrackCalls++;
    lastPlayTrackID = trackID;
    lastPlayNext = nextTrackID;
    lastPlayOffset = startOffsetMs;
    lastPlayFlags = trackFlags;
    lastPlayUser = userTrack;
    lastPlayUserNext = userNextTrack;
}
__attribute__((weak)) void CAEAudioHardware::StopTrack() {
    stopTrackCalls++;
}
__attribute__((weak)) void CAEAudioHardware::StopSound(
    int16 clientChannel, uint16) {
    stopSoundCalls++;
    lastChannel = clientChannel;
}
__attribute__((weak)) void CAEAudioHardware::Service() {
    hwServiceCalls++;
}
__attribute__((weak)) long CAEAudioHardware::GetTrackLengthMs() {
    return trackLengthValue;
}
__attribute__((weak)) int CAEAudioHardware::GetPlayingTrackID() {
    return playingTrackValue;
}
__attribute__((weak)) long CAEAudioHardware::GetTrackPlayTime() {
    if (playTimeQueuePos < playTimeQueueLen)
        return playTimeQueue[playTimeQueuePos++];
    return -2;
}
__attribute__((weak)) void CAEAudioHardware::DisableBassEq() {
    disableBassCalls++;
    LogOrder('B');
}
__attribute__((weak)) void CAEAudioHardware::SetChannelFlags(
    int16 clientChannel, uint16, int16 flags) {
    setFlagsCalls++;
    lastChannel = clientChannel;
    lastFlags = flags;
    LogOrder('F');
}
__attribute__((weak)) void CAEAudioHardware::SetChannelVolume(
    int16 clientChannel, uint16, float volume, uint8) {
    setVolumeCalls++;
    lastChannel = clientChannel;
    lastVolume = volume;
    LogOrder('V');
}
__attribute__((weak)) void CAEAudioHardware::StartTrackPlayback() {
    startPlaybackCalls++;
    LogOrder('S');
}
__attribute__((weak)) void
CAEAudioHardware::SetChannelFrequencyScalingFactor(int16, uint16,
                                                   float factor) {
    setFreqCalls++;
    lastFreq = factor;
}
__attribute__((weak)) void SetPostLoadingTimer(int ms) {
    postLoadingCalls++;
    lastPostLoadingMs = ms;
}
__attribute__((weak)) bool CTimer::m_UserPause;
__attribute__((weak)) bool CTimer::m_CodePause;

// --- strong stubs: not yet reversed ----------------------------
void OS_ThreadSleep(int ms) {
    sleepCalls++;
    lastSleepMs = ms;
}
// Initial values TERAMATI from the locked build's .data.
uint16 gBeatTrackLookup[] = {180, 175, 178, 179, 178, 175, 175,
                             175, 175, 176, 184, 183, 182, 181};

static CAECutsceneTrackManager mgr;

static void ResetState() {
    std::memset(&mgr, 0, sizeof(mgr));
    mgr.m_nHardwareClientHandle = 5;
    mgr.m_nCutsceneStatus = 8;
    CTimer::m_UserPause = CTimer::m_CodePause = false;
    playTrackCalls = stopTrackCalls = stopSoundCalls = 0;
    hwServiceCalls = disableBassCalls = setFlagsCalls = 0;
    setVolumeCalls = startPlaybackCalls = setFreqCalls = 0;
    postLoadingCalls = sleepCalls = 0;
    playTimeQueueLen = playTimeQueuePos = 0;
    orderLen = 0;
    orderLog[0] = 0;
    trackLengthValue = 123456;
    playingTrackValue = 77;
}

int main() {
    // Global .data initial values: handle -1, rest 0.
    CHECK(AECutsceneTrackManager.m_nHardwareClientHandle == -1);
    CHECK(AECutsceneTrackManager.m_nCutsceneStatus == 0);

    // Initialise: exact field set, ActiveSettings untouched.
    ResetState();
    mgr.m_bStartCutscenePlayback = 9;
    mgr.m_bManuallyPauseTrack = 9;
    mgr.m_RequestedSettings = {1, 2, 3, 4, 5, {}};
    mgr.m_ActiveSettings = {6, 7, 8, 9, 10, {}};
    CHECK(mgr.Initialise(42) == 1);
    CHECK(mgr.m_nHardwareClientHandle == 42);
    CHECK(mgr.m_bStartCutscenePlayback == 0);
    CHECK(mgr.m_bManuallyPauseTrack == 0);
    CHECK(mgr.m_nCutsceneStatus == 8);
    CHECK(mgr.m_RequestedSettings.TrackID == -1);
    CHECK(mgr.m_RequestedSettings.PlayingTrackID == -1);
    CHECK(mgr.m_RequestedSettings.PlayTime == 0);
    CHECK(mgr.m_RequestedSettings.TrackLengthMs == 0);
    CHECK(mgr.m_RequestedSettings.TrackFlags == 0);
    CHECK(mgr.m_ActiveSettings.TrackID == 6);
    CHECK(mgr.m_ActiveSettings.TrackFlags == 10);

    // Service header writes happen even when idle.
    ResetState();
    mgr.Service(555);
    CHECK(mgr.m_ActiveSettings.PlayTime == 555);
    CHECK(mgr.m_ActiveSettings.TrackLengthMs == 123456);
    CHECK(mgr.m_ActiveSettings.PlayingTrackID == 77);
    CHECK(mgr.m_nCutsceneStatus == 8);
    CHECK(playTrackCalls == 0 && stopTrackCalls == 0);

    // Case 0: PlayTrack(requested, -1, playTime, flags).
    ResetState();
    mgr.m_nCutsceneStatus = 0;
    mgr.m_RequestedSettings = {33, -1, 250, 0, 7, {}};
    mgr.Service(0);
    CHECK(playTrackCalls == 1);
    CHECK(lastPlayTrackID == 33 && lastPlayNext == -1);
    CHECK(lastPlayOffset == 250 && lastPlayFlags == 7);
    CHECK(!lastPlayUser && !lastPlayUserNext);
    CHECK(mgr.m_nCutsceneStatus == 1);

    // Case 1: only -2 advances.
    mgr.Service(100);
    CHECK(mgr.m_nCutsceneStatus == 1);
    mgr.Service(-2);
    CHECK(mgr.m_nCutsceneStatus == 2);

    // Case 2: waits for the start flag, then inlined
    // StartTrackPlayback (flags before volume: quirk).
    mgr.Service(0);
    CHECK(mgr.m_nCutsceneStatus == 2);
    CHECK(startPlaybackCalls == 0);
    mgr.m_bManuallyPauseTrack = 1;
    mgr.PlayPreloadedCutsceneTrack();
    CHECK(mgr.m_bStartCutscenePlayback == 1);
    CHECK(mgr.m_bManuallyPauseTrack == 0); // 16-bit store quirk
    mgr.Service(0);
    CHECK(mgr.m_nCutsceneStatus == 3);
    CHECK(mgr.m_bStartCutscenePlayback == 0);
    CHECK(disableBassCalls == 1 && setFlagsCalls == 1);
    CHECK(setVolumeCalls == 1 && startPlaybackCalls == 1);
    CHECK(lastChannel == 5 && lastFlags == 39);
    CHECK(lastVolume == -3.0f);
    CHECK(std::strcmp(orderLog, "BFVS") == 0);

    // Case 3: CheckForPause factor + -6 ends.
    ResetState();
    mgr.m_nCutsceneStatus = 3;
    mgr.Service(10);
    CHECK(setFreqCalls == 1 && lastFreq == 1.0f);
    CHECK(mgr.m_nCutsceneStatus == 3);
    mgr.PauseTrack(1);
    CHECK(mgr.m_bManuallyPauseTrack == 1);
    mgr.Service(10);
    CHECK(lastFreq == 0.0f);
    mgr.PauseTrack(0);
    CTimer::m_UserPause = true;
    mgr.Service(10);
    CHECK(lastFreq == 0.0f);
    CTimer::m_UserPause = false;
    CTimer::m_CodePause = true;
    mgr.Service(10);
    CHECK(lastFreq == 0.0f);
    CTimer::m_CodePause = false;
    mgr.Service(-6);
    CHECK(mgr.m_nCutsceneStatus == 8);

    // Cases 4/6: StopTrack -> 7. Case 5: StopSound -> 6.
    ResetState();
    mgr.m_nCutsceneStatus = 4;
    mgr.Service(0);
    CHECK(stopTrackCalls == 1 && mgr.m_nCutsceneStatus == 7);
    mgr.m_nCutsceneStatus = 5;
    mgr.Service(0);
    CHECK(stopSoundCalls == 1 && lastChannel == 5);
    CHECK(mgr.m_nCutsceneStatus == 6);
    mgr.Service(0);
    CHECK(stopTrackCalls == 2 && mgr.m_nCutsceneStatus == 7);

    // Case 7: -7/-2 StopTrack (stay), -6 -> 8, else nothing.
    mgr.Service(0);
    CHECK(stopTrackCalls == 2 && mgr.m_nCutsceneStatus == 7);
    mgr.Service(-7);
    CHECK(stopTrackCalls == 3 && mgr.m_nCutsceneStatus == 7);
    mgr.Service(-2);
    CHECK(stopTrackCalls == 4 && mgr.m_nCutsceneStatus == 7);
    mgr.Service(-6);
    CHECK(mgr.m_nCutsceneStatus == 8);

    // Invalid status: header only.
    ResetState();
    mgr.m_nCutsceneStatus = 99;
    mgr.Service(1);
    CHECK(mgr.m_nCutsceneStatus == 99);
    CHECK(mgr.m_ActiveSettings.PlayTime == 1);
    mgr.m_nCutsceneStatus = -1;
    mgr.Service(1);
    CHECK(mgr.m_nCutsceneStatus == -1);

    // StopCutsceneTrack: <=3 -> 4, flags always cleared.
    ResetState();
    mgr.m_nCutsceneStatus = 3;
    mgr.m_bStartCutscenePlayback = 1;
    mgr.m_bManuallyPauseTrack = 1;
    mgr.StopCutsceneTrack();
    CHECK(mgr.m_nCutsceneStatus == 4);
    CHECK(mgr.m_bStartCutscenePlayback == 0);
    CHECK(mgr.m_bManuallyPauseTrack == 0);
    mgr.m_nCutsceneStatus = 8;
    mgr.m_bManuallyPauseTrack = 1;
    mgr.StopCutsceneTrack();
    CHECK(mgr.m_nCutsceneStatus == 8);
    CHECK(mgr.m_bManuallyPauseTrack == 0);

    // Is/Get status mapping.
    ResetState();
    const int8 expect[8] = {1, 1, 2, 3, 4, 4, 4, 4};
    for (int s = 0; s < 8; s++) {
        mgr.m_nCutsceneStatus = s;
        CHECK(mgr.IsCutsceneTrackActive() == 1);
        CHECK(mgr.GetCutsceneTrackStatus() == expect[s]);
    }
    mgr.m_nCutsceneStatus = 8;
    CHECK(mgr.IsCutsceneTrackActive() == 0);
    CHECK(mgr.GetCutsceneTrackStatus() == 0);
    mgr.m_nCutsceneStatus = -3;
    CHECK(mgr.IsCutsceneTrackActive() == 1);
    CHECK(mgr.GetCutsceneTrackStatus() == 0);

    // Preload without wait: flags/playing/length untouched.
    ResetState();
    mgr.m_RequestedSettings = {1, 44, 999, 888, 6, {}};
    mgr.PreloadCutsceneTrack(21, 0);
    CHECK(postLoadingCalls == 2 && lastPostLoadingMs == 30000);
    CHECK(mgr.m_nCutsceneStatus == 0);
    CHECK(mgr.m_RequestedSettings.TrackID == 21);
    CHECK(mgr.m_RequestedSettings.PlayTime == 0);
    CHECK(mgr.m_RequestedSettings.PlayingTrackID == 44);
    CHECK(mgr.m_RequestedSettings.TrackLengthMs == 888);
    CHECK(mgr.m_RequestedSettings.TrackFlags == 6);
    CHECK(stopTrackCalls == 1 && hwServiceCalls == 1);
    CHECK(sleepCalls == 0);

    // Preload with wait: Service(0) -> 1, sleep, Service(-2)
    // -> 2, exit. Negative track sign-extends.
    ResetState();
    playTimeQueue[0] = 0;
    playTimeQueue[1] = -2;
    playTimeQueueLen = 2;
    mgr.PreloadCutsceneTrack(-5, 1);
    CHECK(mgr.m_RequestedSettings.TrackID == -5);
    CHECK(mgr.m_nCutsceneStatus == 2);
    CHECK(playTrackCalls == 1);
    CHECK(lastPlayTrackID == static_cast<uint32>(-5));
    CHECK(hwServiceCalls == 3); // 1 + one per loop iteration
    CHECK(sleepCalls == 2 && lastSleepMs == 1000);
    CHECK(postLoadingCalls == 2);

    // PreloadBeatTrack goes through the lookup table.
    ResetState();
    mgr.PreloadBeatTrack(2, 0);
    CHECK(mgr.m_RequestedSettings.TrackID == 178);
    CHECK(mgr.m_nCutsceneStatus == 0);
    ResetState();
    mgr.PreloadBeatTrack(0, 0);
    CHECK(mgr.m_RequestedSettings.TrackID == 180);

    // StartTrackPlayback / CheckForPause direct.
    ResetState();
    mgr.StartTrackPlayback();
    CHECK(std::strcmp(orderLog, "BFVS") == 0);
    mgr.CheckForPause();
    CHECK(lastFreq == 1.0f);

    if (failures == 0)
        std::printf("all tests passed\n");
    return failures != 0;
}
