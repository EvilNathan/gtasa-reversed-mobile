// Host tests for CAEAudioHardware. No device, no game
// process. Channel/loader/thread/OpenAL externals (none of
// them reversed yet) are recording stubs here.
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <new>

#include "../source/game/Audio/AEAudioHardware.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
static bool Near(float a, float b) { return std::fabs(a - b) < 1e-3f; }

// --- Stub state ---
struct ChanState {
    bool playing = false;
    long playTime = 0;
    long length = 0;
    int synchCalls = 0;
    int serviceCalls = 0;
    int stopCalls = 0;
    int playCalls = 0;
    int16 playStart = 0;
    int8 playFlags = 0;
    float playVolume = 0.0f;
    int setVolumeCalls = 0;
    float volume = 0.0f;
    int setFreqCalls = 0;
    float freqFactor = -1.0f;
    int setPositionCalls = 0;
    int setAudioBufferCalls = 0;
    uint16 bufferBank = 0;
    int16 bufferSound = 0;
    int16 bufferLoop = 0;
    uint16 bufferFreq = 0;
    bool setAudioBufferResult = true;
    int bassCalls = 0;
    int8 bassSetting = 0;
    float bassFactor = 0.0f;
    bool initialiseResult = true;
};
static std::map<void*, ChanState> g_chans;
static int g_staticCtorCalls = 0;
static int g_staticDtorCalls = 0;
static int g_streamingDtorCalls = 0;

struct Stub {
    int bankCtorCalls = 0;
    int bankDtorCalls = 0;
    uint8 bankInitialise = 1;
    int trackCtorCalls = 0;
    int trackDtorCalls = 0;
    bool trackInitialise = true;
    int loadSoundBankCalls = 0;
    int loadSoundCalls = 0;
    OALBuffer* soundBuffer = nullptr;
    int loopOffset = 0;
    uint16 soundFrequency = 0;
    int updateVirtualCalls = 0;
    const void* updateSettings = nullptr;
    const void* updateLengths = nullptr;
    const void* updateLoops = nullptr;
    int bankServiceCalls = 0;
    int streamCtorCalls = 0;
    int streamDtorCalls = 0;
    int streamInitialiseCalls = 0;
    int streamStartCalls = 0;
    int streamStopCalls = 0;
    int streamWaitCalls = 0;
    int streamCheckCalls = 0;
    int activeTrackID = -1;
    int playingTrackID = -1;
    long trackPlayTime = 0;
    int trackLengthMs = 0;
    int playTrackCalls = 0;
    uint32 playTrackID = 0;
    char playTrackFlags = 0;
    int smoothInitialiseCalls = 0;
    int smoothStartCalls = 0;
    int smoothStopCalls = 0;
    int smoothWaitCalls = 0;
    int oalServiceCalls = 0;
    int alcOpenCalls = 0;
    int alcCreateCalls = 0;
    int alcAttribs[3] = {0, 0, 0};
    int alcMakeCurrentCalls = 0;
    int alcDestroyCalls = 0;
    int alcCloseCalls = 0;
    int listenerfCalls = 0;
    int listener3fCalls = 0;
    int listenerfvCalls = 0;
    float orientation[6] = {};
    int distanceModel = -1;
    int mutexCreateCalls = 0;
    int setHRTFCalls = 0;
    int pauseOpenSLESCalls = 0;
};
static Stub g;
static int g_deviceSentinel;
static int g_contextSentinel;
static int g_mutexSentinel;
static int g_bufferSentinel;

#define DEVICE ((ALCdevice*)&g_deviceSentinel)
#define CONTEXT ((ALCcontext*)&g_contextSentinel)

// --- CAEAudioChannel / derived stubs ---
CAEAudioChannel::CAEAudioChannel(uint16, uint32, uint16) {}
CAEAudioChannel::~CAEAudioChannel() = default;
void CAEAudioChannel::SetVolume(float volume) {
    ChanState& s = g_chans[this];
    ++s.setVolumeCalls;
    s.volume = volume;
}
void CAEAudioChannel::SetPosition(CVector*) {
    ++g_chans[this].setPositionCalls;
}
void CAEAudioChannel::SetFrequencyScalingFactor(float factor) {
    ChanState& s = g_chans[this];
    ++s.setFreqCalls;
    s.freqFactor = factor;
}

CAEStaticChannel::CAEStaticChannel(uint16, uint32, uint16)
    : CAEAudioChannel(0, 0, 0) {
    ++g_staticCtorCalls;
    g_chans[this] = ChanState{};
}
CAEStaticChannel::~CAEStaticChannel() { ++g_staticDtorCalls; }
void CAEStaticChannel::Service() { ++g_chans[this].serviceCalls; }
uint8 CAEStaticChannel::IsSoundPlaying() {
    return g_chans[this].playing ? 1 : 0;
}
long CAEStaticChannel::GetPlayTime() {
    return g_chans[this].playTime;
}
long CAEStaticChannel::GetLength() { return g_chans[this].length; }
void CAEStaticChannel::Play(int16 start, int8 flags, float volume) {
    ChanState& s = g_chans[this];
    ++s.playCalls;
    s.playStart = start;
    s.playFlags = flags;
    s.playVolume = volume;
}
void CAEStaticChannel::SynchPlayback() {
    ++g_chans[this].synchCalls;
}
void CAEStaticChannel::Stop() { ++g_chans[this].stopCalls; }
uint8 CAEStaticChannel::SetAudioBuffer(OALBuffer*, uint16 bank,
                                       int16 sound, int16 loop,
                                       uint16 freq) {
    ChanState& s = g_chans[this];
    ++s.setAudioBufferCalls;
    s.bufferBank = bank;
    s.bufferSound = sound;
    s.bufferLoop = loop;
    s.bufferFreq = freq;
    return s.setAudioBufferResult ? 1 : 0;
}

CAEStreamingChannel::CAEStreamingChannel(uint16)
    : CAEAudioChannel(0, 0, 0) {
    g_chans[this] = ChanState{};
    m_pCurrentStream = nullptr;
}
CAEStreamingChannel::~CAEStreamingChannel() {
    ++g_streamingDtorCalls;
}
void CAEStreamingChannel::Service() { ++g_chans[this].serviceCalls; }
uint8 CAEStreamingChannel::IsSoundPlaying() {
    return g_chans[this].playing ? 1 : 0;
}
long CAEStreamingChannel::GetPlayTime() {
    return g_chans[this].playTime;
}
long CAEStreamingChannel::GetLength() {
    return g_chans[this].length;
}
void CAEStreamingChannel::Play(int16 start, int8 flags,
                               float volume) {
    ChanState& s = g_chans[this];
    ++s.playCalls;
    s.playStart = start;
    s.playFlags = flags;
    s.playVolume = volume;
}
void CAEStreamingChannel::SynchPlayback() {
    ++g_chans[this].synchCalls;
}
void CAEStreamingChannel::Stop() { ++g_chans[this].stopCalls; }
void CAEStreamingChannel::SetFrequencyScalingFactor(float factor) {
    ChanState& s = g_chans[this];
    ++s.setFreqCalls;
    s.freqFactor = factor;
}
bool CAEStreamingChannel::Initialise() {
    return g_chans[this].initialiseResult;
}
void CAEStreamingChannel::SetBassEQ(int8 setting, float factor) {
    ChanState& s = g_chans[this];
    ++s.bassCalls;
    s.bassSetting = setting;
    s.bassFactor = factor;
}

// --- Loader / thread stubs ---
CAEMP3BankLoader::CAEMP3BankLoader() { ++g.bankCtorCalls; }
CAEMP3BankLoader::~CAEMP3BankLoader() { ++g.bankDtorCalls; }
uint8 CAEMP3BankLoader::Initialise() { return g.bankInitialise; }
void CAEMP3BankLoader::LoadSoundBank(uint16, int16) {
    ++g.loadSoundBankCalls;
}
uint8 CAEMP3BankLoader::IsSoundBankLoaded(uint16, int16) {
    return 1;
}
uint8 CAEMP3BankLoader::GetSoundBankLoadingStatus(uint16, int16) {
    return 2;
}
float CAEMP3BankLoader::GetSoundHeadroom(uint16, int16) {
    return 0.25f;
}
void CAEMP3BankLoader::LoadSound(uint16, uint16, int16) {
    ++g.loadSoundCalls;
}
uint8 CAEMP3BankLoader::IsSoundLoaded(uint16, uint16, int16) {
    return 1;
}
uint8 CAEMP3BankLoader::GetSoundLoadingStatus(uint16, uint16,
                                               int16) {
    return 3;
}
OALBuffer* CAEMP3BankLoader::GetSoundBuffer(uint16, int16,
                                            uint16* frequency) {
    *frequency = g.soundFrequency;
    return g.soundBuffer;
}
int CAEMP3BankLoader::GetLoopOffset(uint16, int16) {
    return g.loopOffset;
}
void CAEMP3BankLoader::UpdateVirtualChannels(
    tVirtualChannelSettings* settings, int16* lengths,
    int16* loops) {
    ++g.updateVirtualCalls;
    g.updateSettings = settings;
    g.updateLengths = lengths;
    g.updateLoops = loops;
}
void CAEMP3BankLoader::Service() { ++g.bankServiceCalls; }

CAEMP3TrackLoader::CAEMP3TrackLoader() { ++g.trackCtorCalls; }
CAEMP3TrackLoader::~CAEMP3TrackLoader() { ++g.trackDtorCalls; }
bool CAEMP3TrackLoader::Initialise() { return g.trackInitialise; }

CAEStreamThread::CAEStreamThread() { ++g.streamCtorCalls; }
CAEStreamThread::~CAEStreamThread() { ++g.streamDtorCalls; }
bool CAEStreamThread::Initialise(CAEStreamingChannel*) {
    ++g.streamInitialiseCalls;
    return true;
}
void CAEStreamThread::Start() { ++g.streamStartCalls; }
void CAEStreamThread::Resume() {}
void CAEStreamThread::Pause() {}
void CAEStreamThread::Stop() { ++g.streamStopCalls; }
void CAEStreamThread::WaitForExit() { ++g.streamWaitCalls; }
void CAEStreamThread::PlayTrack(uint32 trackID, int, uint32,
                                char flags, bool, bool) {
    ++g.playTrackCalls;
    g.playTrackID = trackID;
    g.playTrackFlags = flags;
}
void CAEStreamThread::StopTrack() {}
long CAEStreamThread::GetTrackPlayTime() {
    return g.trackPlayTime;
}
int CAEStreamThread::GetTrackLengthMs() { return g.trackLengthMs; }
int CAEStreamThread::GetActiveTrackID() { return g.activeTrackID; }
int CAEStreamThread::GetPlayingTrackID() {
    return g.playingTrackID;
}
void CAEStreamThread::Check() { ++g.streamCheckCalls; }
bool CAEStreamThread::IsUserTrack() { return false; }
void CAEStreamThread::Service() {}

CAESmoothFadeThread::CAESmoothFadeThread() {}
CAESmoothFadeThread::~CAESmoothFadeThread() {}
bool CAESmoothFadeThread::Initialise() {
    ++g.smoothInitialiseCalls;
    return true;
}
void CAESmoothFadeThread::Start() { ++g.smoothStartCalls; }
void CAESmoothFadeThread::Stop() { ++g.smoothStopCalls; }
void CAESmoothFadeThread::WaitForExit() { ++g.smoothWaitCalls; }
CAESmoothFadeThread AESmoothFadeThread;

class CAEAudioUtility {
public:
    static float AudioLog10(float value);
};
float CAEAudioUtility::AudioLog10(float value) {
    return std::log10(value);
}

void OALService() { ++g.oalServiceCalls; }
OSMutex OS_MutexCreate(const char*) {
    ++g.mutexCreateCalls;
    return &g_mutexSentinel;
}
OSMutex trashMutex = nullptr;

extern "C" {
ALCdevice* alcOpenDevice(const char*) {
    ++g.alcOpenCalls;
    return DEVICE;
}
ALCcontext* alcCreateContext(ALCdevice*, const int* attribs) {
    ++g.alcCreateCalls;
    g.alcAttribs[0] = attribs[0];
    g.alcAttribs[1] = attribs[1];
    g.alcAttribs[2] = attribs[2];
    return CONTEXT;
}
int alcMakeContextCurrent(ALCcontext*) {
    ++g.alcMakeCurrentCalls;
    return 1;
}
void alcDestroyContext(ALCcontext*) { ++g.alcDestroyCalls; }
int alcCloseDevice(ALCdevice*) {
    ++g.alcCloseCalls;
    return 1;
}
void alListenerf(int, float) { ++g.listenerfCalls; }
void alListener3f(int, float, float, float) {
    ++g.listener3fCalls;
}
void alListenerfv(int, const float* values) {
    ++g.listenerfvCalls;
    std::memcpy(g.orientation, values, sizeof(g.orientation));
}
void alDistanceModel(int model) { g.distanceModel = model; }
void AudioSetHRTF(ALCdevice*, int) { ++g.setHRTFCalls; }
void PauseOpenSLES(ALCdevice*, int) { ++g.pauseOpenSLESCalls; }
}

// Fake beat decoder.
class FakeDecoder : public CAEStreamingDecoder {
public:
    bool Initialise() override { return true; }
    long FillBuffer(void*, unsigned long, int*) override {
        return 0;
    }
    long GetStreamLengthMs() override { return 0; }
    long GetStreamPlayTimeMs() override { return 0; }
    void SetCursor(unsigned long) override {}
    long GetSampleRate() override { return 0; }
    int GetStreamID() override { return 0; }
    void* GetHeader() override { return beats; }
    tBeatInfoBeat* beats = nullptr;
};
CAEStreamingDecoder::~CAEStreamingDecoder() = default;
void* CAEStreamingDecoder::GetHeader() { return nullptr; }

int main() {
    // --- Constructor (placement on 0xFF fill: untouched
    // fields must stay 0xFF, quirk) ---
    {
        alignas(CAEAudioHardware) static uint8 raw[sizeof(
            CAEAudioHardware)];
        std::memset(raw, 0xFF, sizeof(raw));
        CAEAudioHardware* hw = new (raw) CAEAudioHardware;
        CHECK(hw->m_bInitialised == 0);
        CHECK(hw->m_bEffectsLoadingDisabled == 0);
        CHECK(hw->m_nReverbEnvironment == -1);
        CHECK(hw->m_nReverbDepth == -10000);
        CHECK(hw->m_nAvailableChannels == 0);
        CHECK(hw->m_nRequestedChannelSoundFlagsList[29] == 0);
        CHECK(hw->m_ClientChannelAllocationList[29] == 0);
        CHECK(Near(hw->m_fRequestedChannelVolumeList[29],
                   -1000.0f));
        CHECK(Near(
            hw->m_fRequestedChannelFrequencyScalingFactors[29],
            1.0f));
        CHECK(Near(hw->m_fMusicMasterScalingFactor, 1.0f));
        CHECK(Near(hw->m_fNonStreamFaderScalingFactor, 1.0f));
        CHECK(hw->m_VirtualChannelSettings.BankSlotIDs[299] ==
              -1);
        CHECK(hw->m_VirtualChannelSettings.SoundIDs[0] == -1);
        // Untouched by the ctor:
        CHECK(hw->m_nNumAudioChannels == 0xFFFF);
        CHECK(hw->m_bHardwareMixing == 0xFF);
        CHECK(hw->m_pBankLoader ==
              (CAEMP3BankLoader*)(uintptr_t)-1);
        uint32 linearBits;
        std::memcpy(&linearBits,
                    &hw->m_fLinearChannelVolumeList[0], 4);
        CHECK(linearBits == 0xFFFFFFFFu);
        hw->~CAEAudioHardware();
    }

    CAEAudioHardware hw;

    // --- Small getters/setters ---
    CHECK(hw.GetActualNumberOfHardwareChannels() == 32);
    CHECK(hw.IsStreamingFromDVD() == 0);
    CHECK(hw.GetDVDDriveLetter() == 0);
    CHECK(hw.CheckDVD() == 0);
    hw.UpdateReverbEnvironment();
    hw.SetMusicMasterScalingFactor(0.5f);
    hw.SetEffectsMasterScalingFactor(0.6f);
    hw.SetMusicFaderScalingFactor(0.7f);
    hw.SetEffectsFaderScalingFactor(0.8f);
    hw.SetStreamFaderScalingFactor(0.9f);
    hw.SetNonStreamFaderScalingFactor(0.4f);
    CHECK(Near(hw.GetMusicMasterScalingFactor(), 0.5f));
    CHECK(Near(hw.GetEffectsMasterScalingFactor(), 0.6f));
    CHECK(Near(hw.GetEffectsFaderScalingFactor(), 0.8f));
    hw.SetMusicMasterScalingFactor(1.0f);
    hw.SetEffectsMasterScalingFactor(1.0f);
    hw.SetMusicFaderScalingFactor(1.0f);
    hw.SetEffectsFaderScalingFactor(1.0f);
    hw.SetStreamFaderScalingFactor(1.0f);
    hw.SetNonStreamFaderScalingFactor(1.0f);

    // --- AllocateChannels ---
    hw.m_nAvailableChannels = 25;
    CHECK(hw.AllocateChannels(5) == 0);
    CHECK(hw.GetNumAvailableChannels() == 20);
    CHECK(hw.AllocateChannels(3) == 5);
    CHECK(hw.AllocateChannels(21) == -1);
    CHECK(hw.AllocateChannels(0) == -1);
    CHECK(hw.AllocateChannels(17) == 8);
    CHECK(hw.GetNumAvailableChannels() == 0);
    CHECK(hw.AllocateChannels(1) == -1);

    // --- Channel guards (client 0 owns 5, client 5 owns 3) ---
    hw.SetChannelVolume(0, 4, -12.0f, 0);
    CHECK(Near(hw.m_fRequestedChannelVolumeList[4], -12.0f));
    hw.SetChannelVolume(0, 5, -1.0f, 0); // offset == alloc
    CHECK(Near(hw.m_fRequestedChannelVolumeList[5], -1000.0f));
    hw.SetChannelVolume(-1, 0, -1.0f, 0);
    hw.SetChannelFlags(5, 2, 0x123);
    CHECK(hw.m_nRequestedChannelSoundFlagsList[7] == 0x123);
    hw.SetChannelFrequencyScalingFactor(5, 2, 2.0f);
    CHECK(Near(
        hw.m_fRequestedChannelFrequencyScalingFactors[7], 2.0f));

    // --- Effects-loading gate ---
    hw.m_pBankLoader = new CAEMP3BankLoader;
    hw.LoadSoundBank(1, 2);
    CHECK(g.loadSoundBankCalls == 1);
    hw.DisableEffectsLoading();
    hw.LoadSoundBank(1, 2);
    hw.LoadSound(1, 2, 3);
    CHECK(g.loadSoundBankCalls == 1);
    CHECK(g.loadSoundCalls == 0);
    CHECK(hw.IsSoundBankLoaded(1, 2) == 1); // not gated
    CHECK(hw.GetSoundBankLoadingStatus(1, 2) == 2);
    CHECK(Near(hw.GetSoundHeadroom(1, 2), 0.25f));
    CHECK(hw.IsSoundLoaded(1, 2, 3) == 1);
    CHECK(hw.GetSoundLoadingStatus(1, 2, 3) == 3);
    hw.EnableEffectsLoading();
    hw.LoadSound(1, 2, 3);
    CHECK(g.loadSoundCalls == 1);

    // --- Virtual channel info ---
    hw.RequestVirtualChannelSoundInfo(299, 42, 7);
    CHECK(hw.m_VirtualChannelSettings.BankSlotIDs[299] == 7);
    CHECK(hw.m_VirtualChannelSettings.SoundIDs[299] == 42);
    hw.RequestVirtualChannelSoundInfo(300, 1, 1); // out of range
    hw.m_VirtualChannelSoundLengths[5] = 123;
    hw.m_VirtualChannelLoopTimes[5] = 45;
    int16 lengths[300] = {};
    int16 loops[300] = {};
    hw.GetVirtualChannelSoundLengths(lengths);
    hw.GetVirtualChannelSoundLoopStartTimes(loops);
    CHECK(lengths[5] == 123);
    CHECK(loops[5] == 45);

    // --- PlaySound / StopSound / position / play times ---
    CAEStaticChannel* chan1 = new CAEStaticChannel(1, 1, 16);
    CAEStaticChannel* chan2 = new CAEStaticChannel(2, 1, 16);
    hw.m_pPhysicalAudioChannels[1] = chan1;
    hw.m_pPhysicalAudioChannels[2] = chan2;
    g_chans[chan1].length = 1000;
    g_chans[chan1].playTime = 111;
    g_chans[chan2].playTime = 222;
    g.soundBuffer = (OALBuffer*)&g_bufferSentinel;
    g.loopOffset = 7;
    g.soundFrequency = 22050;
    hw.PlaySound(0, 1, 3, 4, 50, 8, -5.0f);
    CHECK(g_chans[chan1].setAudioBufferCalls == 1);
    CHECK(g_chans[chan1].bufferBank == 3);
    CHECK(g_chans[chan1].bufferSound == 4);
    CHECK(g_chans[chan1].bufferLoop == 7);
    CHECK(g_chans[chan1].bufferFreq == 22050);
    CHECK(g_chans[chan1].playCalls == 1);
    CHECK(g_chans[chan1].playStart == 500); // 50% of 1000
    CHECK(g_chans[chan1].playFlags == 8);
    CHECK(hw.m_nRequestedChannelSoundFlagsList[1] == 8);
    CHECK(chan1->m_dwFlags == 8);
    // Absolute start, clamped to length:
    hw.PlaySound(0, 1, 3, 4, 5000, 0, -5.0f);
    CHECK(g_chans[chan1].playStart == 1000);
    // Guards:
    hw.PlaySound(-1, 0, 3, 4, 0, 0, 0.0f);
    hw.PlaySound(0, 5, 3, 4, 0, 0, 0.0f);
    g.soundBuffer = nullptr;
    hw.PlaySound(0, 1, 3, 4, 0, 0, 0.0f);
    CHECK(g_chans[chan1].playCalls == 2);

    int16 times[4] = {-1, -1, -1, -1};
    hw.m_ClientChannelAllocationList[1] = 3;
    hw.GetChannelPlayTimes(1, times);
    CHECK(times[0] == 111);
    CHECK(times[1] == 222);
    CHECK(times[2] == -1); // only allocation-1 written
    hw.GetChannelPlayTimes(1, nullptr);

    CVector pos(1.0f, 2.0f, 3.0f);
    hw.SetChannelPosition(0, 1, &pos, 0);
    CHECK(g_chans[chan1].setPositionCalls == 1);
    hw.StopSound(0, 1);
    CHECK(g_chans[chan1].stopCalls == 1);
    hw.StopSound(0, 9);
    CHECK(g_chans[chan1].stopCalls == 1);

    // --- RescaleChannelVolumes: ducking ---
    {
        CAEAudioHardware h2;
        h2.m_nNumAudioChannels = 3;
        CAEStaticChannel* c[3];
        for (int i = 0; i < 3; ++i) {
            c[i] = new CAEStaticChannel(i, 1, 16);
            h2.m_pPhysicalAudioChannels[i] = c[i];
            g_chans[c[i]].playing = true;
        }
        h2.m_fLoudestOverallSoundVolumeLastFrame = -20.0f;
        h2.m_fLoudestFrontendSoundVolumeLastFrame = -20.0f;
        h2.m_nRequestedChannelSoundFlagsList[0] = 0x81;
        h2.m_fRequestedChannelVolumeList[0] = 10.0f;
        h2.m_nRequestedChannelSoundFlagsList[1] = 0;
        h2.m_fRequestedChannelVolumeList[1] = 0.0f;
        h2.m_nRequestedChannelSoundFlagsList[2] = 2;
        h2.m_fRequestedChannelVolumeList[2] = -10.0f;
        h2.RescaleChannelVolumes();
        // Requested volumes rewritten (ducking subtracted):
        CHECK(Near(h2.m_fRequestedChannelVolumeList[0], 0.0f));
        CHECK(Near(h2.m_fRequestedChannelVolumeList[1], -10.0f));
        CHECK(Near(h2.m_fRequestedChannelVolumeList[2], -20.0f));
        CHECK(Near(h2.m_fLoudestOverallSoundVolumeLastFrame,
                   10.0f));
        CHECK(h2.m_bLoudestOverallSoundWasSmoothDucking == 1);
        CHECK(h2.m_bLoudestFrontendSoundWasSmoothDucking == 1);
        CHECK(Near(g_chans[c[0]].volume, 0.0f));
        CHECK(Near(g_chans[c[1]].volume, -10.0f));
        CHECK(Near(g_chans[c[2]].volume, -20.0f));
        CHECK(g_chans[c[0]].setFreqCalls == 1);
        // Silent channel forced to -100:
        g_chans[c[2]].playing = false;
        h2.m_fRequestedChannelVolumeList[0] = 10.0f;
        h2.m_fRequestedChannelVolumeList[1] = 0.0f;
        h2.m_fRequestedChannelVolumeList[2] = -5.0f;
        h2.RescaleChannelVolumes();
        // Forced to -100, then ducking subtracts another 10:
        CHECK(Near(h2.m_fRequestedChannelVolumeList[2],
                   -110.0f));
        for (int i = 0; i < 3; ++i)
            delete c[i];
    }

    // --- RescaleChannelVolumes: flag 0x40 ratio in the sum ---
    {
        CAEAudioHardware h3;
        h3.m_nNumAudioChannels = 10;
        CAEStaticChannel* c[10];
        for (int i = 0; i < 10; ++i) {
            c[i] = new CAEStaticChannel(i, 1, 16);
            h3.m_pPhysicalAudioChannels[i] = c[i];
            g_chans[c[i]].playing = true;
            h3.m_fRequestedChannelVolumeList[i] = 10.0f;
            h3.m_nRequestedChannelSoundFlagsList[i] = 0;
        }
        h3.m_nRequestedChannelSoundFlagsList[0] = 0x40;
        g_chans[c[0]].length = 1000;
        g_chans[c[0]].playTime = 250;
        h3.m_fLoudestOverallSoundVolumeLastFrame = -20.0f;
        h3.m_fLoudestFrontendSoundVolumeLastFrame = -20.0f;
        h3.RescaleChannelVolumes();
        // sum = 0.75 + 9*1 = 9.75; scale = 3*16383/9.75
        CHECK(Near(h3.m_fLinearChannelVolumeList[0],
                   3.0f * 16383.0f / 9.75f));
        CHECK(Near(g_chans[c[0]].volume,
                   std::log10(3.0f / 9.75f) * 20.0f));
        for (int i = 0; i < 10; ++i)
            delete c[i];
    }

    // --- Pause/Resume ---
    {
        CAEAudioHardware h4;
        h4.m_nNumAudioChannels = 2;
        CAEStaticChannel* c0 = new CAEStaticChannel(0, 1, 16);
        CAEStaticChannel* c1 = new CAEStaticChannel(1, 1, 16);
        h4.m_pPhysicalAudioChannels[0] = c0;
        h4.m_pPhysicalAudioChannels[1] = c1;
        h4.PauseAllSounds(); // not initialised: no-op
        CHECK(g_chans[c0].setFreqCalls == 0);
        h4.m_bInitialised = 1;
        h4.PauseAllSounds();
        CHECK(g_chans[c0].setFreqCalls == 1);
        CHECK(Near(g_chans[c0].freqFactor, 0.0f));
        CHECK(g_chans[c1].setFreqCalls == 1);
        delete c0;
        delete c1;
    }

    // --- Bass / track forwarding ---
    {
        CAEAudioHardware h5;
        CAEStreamingChannel* streaming =
            new CAEStreamingChannel(0);
        h5.m_pStreamingChannel = streaming;
        h5.SetBassSetting(3, 1.5f);
        CHECK(h5.m_nBassSetting == 3);
        CHECK(Near(h5.m_fBassFactor, 1.5f));
        CHECK(g_chans[streaming].bassCalls == 1);
        CHECK(g_chans[streaming].bassSetting == 3);
        h5.DisableBassEq();
        CHECK(g_chans[streaming].bassSetting == 0);
        CHECK(Near(g_chans[streaming].bassFactor, 0.0f));
        h5.EnableBassEq();
        CHECK(g_chans[streaming].bassSetting == 3);
        CHECK(Near(g_chans[streaming].bassFactor, 1.5f));

        h5.PlayTrack(77, -1, 0, 5, true, false);
        CHECK(h5.m_cTrackFlags == 5);
        CHECK(g.playTrackID == 77);
        CHECK(g.playTrackFlags == 5);
        h5.StartTrackPlayback();
        CHECK(g_chans[streaming].playCalls == 1);
        CHECK(g_chans[streaming].playStart == 0);
        CHECK(g_chans[streaming].playFlags == 5);
        CHECK(Near(g_chans[streaming].playVolume, 1.0f));
        g.trackPlayTime = 1234;
        g.trackLengthMs = 5678;
        g.activeTrackID = 9;
        g.playingTrackID = 8;
        CHECK(h5.GetTrackPlayTime() == 1234);
        CHECK(h5.GetTrackLengthMs() == 5678);
        CHECK(h5.GetActiveTrackID() == 9);
        CHECK(h5.GetPlayingTrackID() == 8);
        delete streaming;
    }

    // --- GetBeatInfo ---
    {
        CAEAudioHardware h6;
        CAEStreamingChannel* streaming =
            new CAEStreamingChannel(0);
        h6.m_pStreamingChannel = streaming;
        static tBeatInfoBeat beats[1000];
        for (int i = 0; i < 100; ++i) {
            beats[i].Time = (i + 1) * 100;
            beats[i].Type = 1 + (i % 3);
        }
        beats[100].Time = 0;
        beats[100].Type = 0;
        FakeDecoder decoder;
        decoder.beats = beats;
        streaming->m_pCurrentStream = &decoder;
        g.activeTrackID = 5;
        g.trackPlayTime = 1050;
        h6.gBeatInfo.BeatNumber = -1;
        tBeatInfo info;
        h6.GetBeatInfo(&info);
        CHECK(info.bBeatInfoPresent == 1);
        CHECK(info.BeatNumber == 10);
        CHECK(info.BeatTypeThisFrame == 1);
        CHECK(info.BeatWindow[9].Time == -50);
        CHECK(info.BeatWindow[9].Type == 1);
        CHECK(info.BeatWindow[10].Time == 50);
        CHECK(info.BeatWindow[10].Type == 2);
        CHECK(info.BeatWindow[0].Time == -950);
        CHECK(info.BeatWindow[19].Time == 950);
        // Second call: 50 ms compensation applies.
        h6.GetBeatInfo(&info);
        CHECK(info.BeatNumber == 9);
        CHECK(info.BeatTypeThisFrame == 3);
        // No active track: window cleared, BeatNumber kept.
        g.activeTrackID = -1;
        h6.GetBeatInfo(&info);
        CHECK(info.bBeatInfoPresent == 0);
        CHECK(info.BeatWindow[10].Time == 0);
        CHECK(info.BeatNumber == 9);
        // Play time -7: gBeatInfo returned untouched.
        g.activeTrackID = 5;
        g.trackPlayTime = -7;
        h6.gBeatInfo.bBeatInfoPresent = 7;
        h6.GetBeatInfo(&info);
        CHECK(info.bBeatInfoPresent == 7);
        // Current beat Type < 1: BeatNumber stays -1.
        beats[10].Type = 0;
        g.trackPlayTime = 1050;
        h6.gBeatInfo.BeatNumber = -1;
        h6.GetBeatInfo(&info);
        CHECK(info.BeatNumber == -1);
        CHECK(info.BeatWindow[10].Time == 0);
        CHECK(info.BeatWindow[9].Time == -50);
        beats[10].Type = 2;
        delete streaming;
    }

    // --- Initialise / Service / Terminate ---
    {
        CAEAudioHardware h7;
        const int staticDtorsBefore = g_staticDtorCalls;
        CHECK(h7.Initialise() == 1);
        CHECK(h7.m_bInitialised == 1);
        CHECK(h7.m_nNumAudioChannels == 25);
        CHECK(h7.m_nAvailableChannels == 25);
        CHECK(h7.m_bHardwareMixing == 1);
        CHECK(h7.m_pPhysicalAudioChannels[0] ==
              (CAEAudioChannel*)h7.m_pStreamingChannel);
        CHECK(h7.m_pPhysicalAudioChannels[24] != nullptr);
        CHECK(h7.m_nRequestedChannelSoundFlagsList[0] == 55);
        CHECK(AESmoothFadeThread.m_nSmoothFades == 7);
        CHECK(Near(
            g_chans[h7.m_pStreamingChannel].volume, -100.0f));
        CHECK(g.alcAttribs[0] == 4103);
        CHECK(g.alcAttribs[1] == 22050);
        CHECK(g.alcAttribs[2] == 0);
        CHECK(Near(g.orientation[1], 1.0f));
        CHECK(Near(g.orientation[5], 1.0f));
        CHECK(g.distanceModel == 0);
        CHECK(trashMutex == (OSMutex)&g_mutexSentinel);
        CHECK(h7.alDevice == DEVICE);
        CHECK(h7.alContext == CONTEXT);

        const int synchBefore =
            g_chans[h7.m_pPhysicalAudioChannels[1]].synchCalls;
        h7.Service();
        CHECK(g.oalServiceCalls >= 1);
        CHECK(g_chans[h7.m_pPhysicalAudioChannels[1]]
                  .synchCalls == synchBefore + 1);
        CHECK(g_chans[h7.m_pPhysicalAudioChannels[1]]
                  .serviceCalls == 1);
        CHECK(g_chans[h7.m_pPhysicalAudioChannels[0]]
                  .serviceCalls == 0);
        CHECK(g.updateSettings ==
              (const void*)&h7.m_VirtualChannelSettings);
        CHECK(g.updateLengths ==
              (const void*)h7.m_VirtualChannelSoundLengths);
        CHECK(g.updateLoops ==
              (const void*)h7.m_VirtualChannelLoopTimes);
        CHECK(g.streamCheckCalls >= 1);

        CAEStreamingChannel* streaming = h7.m_pStreamingChannel;
        for (int i = 25; i < 30; ++i)
            h7.m_pPhysicalAudioChannels[i] = nullptr;
        h7.Terminate();
        CHECK(h7.m_bInitialised == 0);
        CHECK(h7.m_pPhysicalAudioChannels[0] == nullptr);
        CHECK(h7.m_pPhysicalAudioChannels[24] == nullptr);
        CHECK(h7.m_pBankLoader == nullptr);
        CHECK(h7.m_pTrackLoader == nullptr);
        CHECK(h7.m_pStreamingChannel == streaming); // quirk
        CHECK(g_staticDtorCalls == staticDtorsBefore + 24);
        CHECK(g.alcDestroyCalls >= 1);
        CHECK(g.alcCloseCalls >= 1);
    }

    // --- Initialise failure: loaders stay stored ---
    {
        CAEAudioHardware h8;
        g.bankInitialise = 0;
        CHECK(h8.Initialise() == 0);
        CHECK(h8.m_pBankLoader != nullptr);
        CHECK(h8.m_pTrackLoader != nullptr);
        CHECK(h8.m_bInitialised == 0);
        g.bankInitialise = 1;
        delete h8.m_pBankLoader;
        delete h8.m_pTrackLoader;
    }

    // --- SetHRTF / PauseOpenAL device gate ---
    {
        CAEAudioHardware h9;
        const int hrtfBefore = g.setHRTFCalls;
        h9.alDevice = nullptr;
        h9.SetHRTF(1);
        h9.PauseOpenAL(1);
        CHECK(g.setHRTFCalls == hrtfBefore);
        h9.alDevice = DEVICE;
        h9.SetHRTF(1);
        h9.PauseOpenAL(1);
        CHECK(g.setHRTFCalls == hrtfBefore + 1);
        CHECK(g.pauseOpenSLESCalls >= 1);
    }

    delete chan1;
    delete chan2;
    delete hw.m_pBankLoader;

    if (failures == 0)
        std::printf("test_ae_audio_hardware: all checks passed\n");
    return failures ? 1 : 0;
}
