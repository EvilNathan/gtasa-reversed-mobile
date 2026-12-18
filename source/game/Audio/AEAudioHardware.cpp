// CAEAudioHardware — see AEAudioHardware.h. Reimplemented
// from the arm64 disassembly of the locked target build
// (0x46C680..0x46DBD0, 0x558B70). Status: reversed, NOT yet
// verified on device. Quirks of the original are preserved
// and marked as such.

#include "AEAudioHardware.h"

#include <cmath>
#include <cstring>

// --- Externals (original mangled names; not reversed yet) ---

class CAEAudioUtility {
public:
    static float AudioLog10(float value); // 0x46DE64
};

void OALService(); // 0x339C5C
OSMutex OS_MutexCreate(const char* name); // 0x31B4C0
extern OSMutex trashMutex; // 0x8BE390 (Audio/OALManagement.cpp)

// OpenAL / platform audio (unmangled symbols; signatures
// INFERENSI from the call sites in this TU).
extern "C" {
ALCdevice* alcOpenDevice(const char* deviceName);
ALCcontext* alcCreateContext(ALCdevice* device,
                             const int* attributes);
int alcMakeContextCurrent(ALCcontext* context);
void alcDestroyContext(ALCcontext* context);
int alcCloseDevice(ALCdevice* device);
void alListenerf(int param, float value);
void alListener3f(int param, float x, float y, float z);
void alListenerfv(int param, const float* values);
void alDistanceModel(int model);
void AudioSetHRTF(ALCdevice* device, int hrtf);   // 0x2F8FE8
void PauseOpenSLES(ALCdevice* device, int pause); // 0x2F9228
}

// The global (0xBA9640); constructed by static init in the
// original TU (_GLOBAL__sub_I_AEAudioHardwarePC.cpp).
CAEAudioHardware AEAudioHardware;

// 0x46C680. Quirk: m_fLinearChannelVolumeList, the loudest-
// volume fields/flags, m_bHardwareMixing, m_nNumAudioChannels,
// bass, loader/device/channel pointers, gBeatInfo and
// m_cTrackFlags are left uninitialised (zero only because the
// global lives in BSS).
CAEAudioHardware::CAEAudioHardware() {
    for (int i = 0; i < 30; ++i) {
        m_nRequestedChannelSoundFlagsList[i] = 0;
        m_ClientChannelAllocationList[i] = 0;
        m_fRequestedChannelVolumeList[i] = -1000.0f;
        m_fRequestedChannelFrequencyScalingFactors[i] = 1.0f;
    }
    for (int i = 0; i < 300; ++i) {
        m_VirtualChannelSettings.BankSlotIDs[i] = -1;
        m_VirtualChannelSettings.SoundIDs[i] = -1;
    }
    m_fMusicMasterScalingFactor = 1.0f;
    m_fEffectsMasterScalingFactor = 1.0f;
    m_fMusicFaderScalingFactor = 1.0f;
    m_fEffectsFaderScalingFactor = 1.0f;
    m_fStreamFaderScalingFactor = 1.0f;
    m_fNonStreamFaderScalingFactor = 1.0f;
    m_nReverbEnvironment = -1;
    m_nAvailableChannels = 0;
    m_nReverbDepth = -10000;
    m_bInitialised = 0;
    m_bEffectsLoadingDisabled = 0;
}

// 0x46DBC8. Only the embedded stream thread is destroyed;
// loaders/channels/device are Terminate's job.
CAEAudioHardware::~CAEAudioHardware() = default;

// 0x46C888
int CAEAudioHardware::GetActualNumberOfHardwareChannels() {
    return 32;
}

// 0x46C890. Quirk: on loader-initialise failure the loaders
// stay allocated and stored; nothing is rolled back.
uint8 CAEAudioHardware::Initialise() {
    m_pBankLoader = new CAEMP3BankLoader;
    m_pTrackLoader = new CAEMP3TrackLoader;
    if (!m_pBankLoader->Initialise())
        return 0;
    if (!m_pTrackLoader->Initialise())
        return 0;

    InitOpenALListener();

    m_pStreamingChannel = new CAEStreamingChannel(0);
    m_pStreamingChannel->Initialise();

    AESmoothFadeThread.m_nSmoothFades = 7;
    m_nNumAudioChannels = 25;
    m_bHardwareMixing = 1;
    for (uint16 i = 1; i < m_nNumAudioChannels; ++i)
        m_pPhysicalAudioChannels[i] =
            new CAEStaticChannel(i, m_bHardwareMixing, 16);
    m_pPhysicalAudioChannels[0] = m_pStreamingChannel;
    m_pStreamingChannel->SetVolume(-100.0f);
    m_nRequestedChannelSoundFlagsList[0] = 55;

    AESmoothFadeThread.Initialise();
    AESmoothFadeThread.Start();
    m_streamThread.Initialise(m_pStreamingChannel);
    m_streamThread.Start();

    m_bInitialised = 1;
    m_nAvailableChannels = m_nNumAudioChannels;
    return 1;
}

// 0x46C9F8. context_attribs @ 0x749AA0 = {4103, 22050, 0}
// (ALC_FREQUENCY, 22050 Hz); orientation @ 0x749AAC =
// {0,1,0, 0,0,1} (at = +Y, up = +Z).
void CAEAudioHardware::InitOpenALListener() {
    static const int context_attribs[] = {4103, 22050, 0};
    static const float orientation[] = {0.0f, 1.0f, 0.0f,
                                        0.0f, 0.0f, 1.0f};
    alDevice = alcOpenDevice(nullptr);
    alContext = alcCreateContext(alDevice, context_attribs);
    alcMakeContextCurrent(alContext);
    alListenerf(0x100A, 0.5f); // AL_GAIN
    alListener3f(0x1004, 0.0f, 0.0f, 0.0f); // AL_POSITION
    alListener3f(0x1006, 0.0f, 0.0f, 0.0f); // AL_VELOCITY
    alListenerfv(0x100F, orientation);       // AL_ORIENTATION
    alDistanceModel(0);                      // AL_NONE
    trashMutex = OS_MutexCreate("OALTrash");
}

// 0x46CAB4
void CAEAudioHardware::SetHRTF(int hrtf) {
    if (alDevice)
        AudioSetHRTF(alDevice, hrtf);
}

// 0x46CAC4
void CAEAudioHardware::PauseOpenAL(int pause) {
    if (alDevice)
        PauseOpenSLES(alDevice, pause);
}

// 0x46CAD4. Quirks: m_pStreamingChannel (also deleted via
// m_pPhysicalAudioChannels[0]), alContext and alDevice are
// not nulled.
void CAEAudioHardware::Terminate() {
    m_bInitialised = 0;
    m_streamThread.Stop();
    AESmoothFadeThread.Stop();
    m_streamThread.WaitForExit();
    AESmoothFadeThread.WaitForExit();
    for (int i = 0; i < 30; ++i) {
        if (m_pPhysicalAudioChannels[i]) {
            delete m_pPhysicalAudioChannels[i];
            m_pPhysicalAudioChannels[i] = nullptr;
        }
    }
    if (m_pBankLoader) {
        delete m_pBankLoader;
        m_pBankLoader = nullptr;
    }
    if (m_pTrackLoader) {
        delete m_pTrackLoader;
        m_pTrackLoader = nullptr;
    }
    alcMakeContextCurrent(nullptr);
    alcDestroyContext(alContext);
    alcCloseDevice(alDevice);
}

// 0x46CB9C. No null checks on the static channels (1..num-1).
void CAEAudioHardware::Service() {
    OALService();
    RescaleChannelVolumes();
    for (uint16 i = 1; i < m_nNumAudioChannels; ++i)
        m_pPhysicalAudioChannels[i]->SynchPlayback();
    for (uint16 i = 1; i < m_nNumAudioChannels; ++i)
        m_pPhysicalAudioChannels[i]->Service();
    m_pBankLoader->UpdateVirtualChannels(
        &m_VirtualChannelSettings, m_VirtualChannelSoundLengths,
        m_VirtualChannelLoopTimes);
    m_pBankLoader->Service();
    m_streamThread.Check();
}

// 0x46CC48. Ducking/rescaling. Quirks: requested volumes are
// rewritten in place (ducking subtracted, flag-4 channels
// capped at 0, silent channels forced to -100), so callers
// must re-request volumes every frame.
void CAEAudioHardware::RescaleChannelVolumes() {
    float loudestOverall = 0.0f;
    float loudestFrontend = 0.0f;
    uint8 overallSmoothDucking = 0;
    uint8 frontendSmoothDucking = 0;

    for (uint32 i = 0; i < m_nNumAudioChannels; ++i) {
        CAEAudioChannel* channel = m_pPhysicalAudioChannels[i];
        if (!channel || !channel->IsSoundPlaying()) {
            m_fRequestedChannelVolumeList[i] = -100.0f;
            continue;
        }
        const int16 flags = m_nRequestedChannelSoundFlagsList[i];
        const float volume = m_fRequestedChannelVolumeList[i];
        const uint8 smoothDucking = (flags >> 7) & 1;
        if (volume > loudestOverall)
            overallSmoothDucking = smoothDucking;
        loudestOverall = std::fmax(volume, loudestOverall);
        if ((flags & 1) && volume > loudestFrontend) {
            frontendSmoothDucking = smoothDucking;
            loudestFrontend = volume;
        }
    }

    if (loudestOverall < m_fLoudestOverallSoundVolumeLastFrame) {
        if (m_bLoudestOverallSoundWasSmoothDucking) {
            const float decayed =
                m_fLoudestOverallSoundVolumeLastFrame - 0.5f;
            if (decayed > loudestOverall) {
                overallSmoothDucking = 1;
                loudestOverall = decayed;
            }
        } else {
            loudestOverall = std::fmax(
                m_fLoudestOverallSoundVolumeLastFrame - 1.2f,
                loudestOverall);
        }
    }
    if (loudestFrontend <
        m_fLoudestFrontendSoundVolumeLastFrame) {
        if (m_bLoudestFrontendSoundWasSmoothDucking) {
            const float decayed =
                m_fLoudestFrontendSoundVolumeLastFrame - 0.5f;
            if (decayed > loudestFrontend) {
                frontendSmoothDucking = 1;
                loudestFrontend = decayed;
            }
        } else {
            loudestFrontend = std::fmax(
                m_fLoudestFrontendSoundVolumeLastFrame - 1.2f,
                loudestFrontend);
        }
    }

    float sumDucked = 0.0f;   // flag 2 channels
    float sumRescaled = 0.0f; // everything else
    for (uint32 i = 0; i < m_nNumAudioChannels; ++i) {
        const int16 flags = m_nRequestedChannelSoundFlagsList[i];
        float volume;
        if (flags & 4) {
            volume = std::fmin(m_fRequestedChannelVolumeList[i],
                               0.0f);
        } else {
            volume = m_fRequestedChannelVolumeList[i] -
                     ((flags & 1) ? loudestFrontend
                                  : loudestOverall);
        }
        m_fRequestedChannelVolumeList[i] = volume;
        const float linear = std::pow(10.0f, volume / 20.0f);
        m_fLinearChannelVolumeList[i] = linear;

        if (flags & 2) {
            sumDucked += linear;
        } else if ((flags & 0x40) && m_pPhysicalAudioChannels[i] &&
                   m_pPhysicalAudioChannels[i]->GetPlayTime() >=
                       0) {
            CAEAudioChannel* channel =
                m_pPhysicalAudioChannels[i];
            const int16 length = (int16)channel->GetLength();
            const long playTime = channel->GetPlayTime();
            const float ratio = linear *
                                (float)(length - playTime) /
                                (float)length;
            if (ratio < 0.0f)
                sumRescaled += 0.0f;
            else if (ratio <= linear)
                sumRescaled += ratio;
            else
                sumRescaled += linear;
        } else {
            sumRescaled += linear;
        }
    }

    m_fLoudestFrontendSoundVolumeLastFrame = loudestFrontend;
    m_fLoudestOverallSoundVolumeLastFrame = loudestOverall;
    m_bLoudestFrontendSoundWasSmoothDucking =
        frontendSmoothDucking;
    m_bLoudestOverallSoundWasSmoothDucking = overallSmoothDucking;

    float scale = 0.0f;
    if (sumRescaled != 0.0f)
        scale = (sumDucked * -0.8f + 3.0f) * 16383.0f /
                sumRescaled;
    const float cappedScale = std::fmin(scale, 16383.0f);

    for (uint32 i = 0; i < m_nNumAudioChannels; ++i) {
        const uint16 flags =
            (uint16)m_nRequestedChannelSoundFlagsList[i];
        float linear = m_fLinearChannelVolumeList[i];
        linear *= (flags & 2) ? 16383.0f : cappedScale;
        m_fLinearChannelVolumeList[i] = linear;
        if (flags & 0x10)
            linear *= m_fMusicMasterScalingFactor *
                      m_fMusicFaderScalingFactor;
        else
            linear *= m_fEffectsMasterScalingFactor *
                      m_fEffectsFaderScalingFactor;
        m_fLinearChannelVolumeList[i] = linear;
        linear *= (flags & 0x20)
                      ? m_fNonStreamFaderScalingFactor
                      : m_fStreamFaderScalingFactor;
        m_fLinearChannelVolumeList[i] = linear;

        CAEAudioChannel* channel = m_pPhysicalAudioChannels[i];
        if (channel) {
            if (linear == 0.0f)
                channel->SetVolume(-100.0f);
            else
                channel->SetVolume(
                    CAEAudioUtility::AudioLog10(linear / 16383.0f) *
                    20.0f);
            channel->SetFrequencyScalingFactor(
                m_fRequestedChannelFrequencyScalingFactors[i]);
        }
    }
}

// 0x46D040. Quirks: physical index 30 passes the bound check
// (reads one past m_pPhysicalAudioChannels, into gBeatInfo);
// startOffset is a percentage of the sound length when
// soundFlags & 8.
void CAEAudioHardware::PlaySound(int16 clientChannel,
                                 uint16 channelOffset,
                                 uint16 bankSlotID,
                                 uint16 soundID,
                                 int16 startOffset,
                                 int16 soundFlags, float volume) {
    if (clientChannel < 0)
        return;
    if (m_ClientChannelAllocationList[clientChannel] <=
        channelOffset)
        return;
    uint16 frequency;
    OALBuffer* buffer = m_pBankLoader->GetSoundBuffer(
        bankSlotID, (int16)soundID, &frequency);
    if (!buffer)
        return;
    const int loopOffset =
        m_pBankLoader->GetLoopOffset(bankSlotID, (int16)soundID);
    const int32 physicalChannel = channelOffset + clientChannel;
    if ((uint16)physicalChannel > 30)
        return;
    CAEAudioChannel* channel =
        m_pPhysicalAudioChannels[physicalChannel];
    if (!static_cast<CAEStaticChannel*>(channel)
             ->SetAudioBuffer(buffer, bankSlotID, (int16)soundID,
                              (int16)loopOffset, frequency))
        return;
    const long length = channel->GetLength();
    int32 startTime = startOffset < 0 ? 0 : startOffset;
    if (startOffset >= 1 && (soundFlags & 8))
        startTime = (int32)((float)(int16)startTime / 100.0f *
                            (float)length);
    const int16 playStart =
        length < (int16)startTime ? (int16)length
                                  : (int16)startTime;
    channel->Play(playStart, (int8)soundFlags, volume);
    m_nRequestedChannelSoundFlagsList[physicalChannel] =
        soundFlags;
    channel->m_dwFlags = (uint32)(int32)soundFlags;
}

// 0x46D190
uint16 CAEAudioHardware::GetNumAvailableChannels() {
    return m_nAvailableChannels;
}

// 0x46D198. Quirks: no clientChannel sign check, writes
// allocation-1 entries, no channel null checks.
void CAEAudioHardware::GetChannelPlayTimes(int16 clientChannel,
                                           int16* playTimes) {
    if (!playTimes)
        return;
    const uint16 allocated =
        m_ClientChannelAllocationList[clientChannel];
    if ((uint32)(clientChannel + allocated - 1) <=
        (uint32)clientChannel)
        return;
    for (uint32 i = 0; i < (uint32)(allocated - 1); ++i)
        playTimes[i] = (int16)m_pPhysicalAudioChannels
                           [clientChannel + i]
                               ->GetPlayTime();
}

// 0x46D204 (fourth parameter unused)
void CAEAudioHardware::SetChannelVolume(int16 clientChannel,
                                        uint16 channelOffset,
                                        float volume, uint8) {
    if (clientChannel < 0)
        return;
    if (m_ClientChannelAllocationList[clientChannel] <=
        channelOffset)
        return;
    m_fRequestedChannelVolumeList[clientChannel + channelOffset] =
        volume;
}

// 0x46D234
void CAEAudioHardware::LoadSoundBank(uint16 bank, int16 slot) {
    if (m_bEffectsLoadingDisabled)
        return;
    m_pBankLoader->LoadSoundBank(bank, slot);
}

// 0x46D248
uint8 CAEAudioHardware::IsSoundBankLoaded(uint16 bank,
                                          int16 slot) {
    return m_pBankLoader->IsSoundBankLoaded(bank, slot);
}

// 0x46D250
uint8 CAEAudioHardware::GetSoundBankLoadingStatus(uint16 bank,
                                                  int16 slot) {
    return m_pBankLoader->GetSoundBankLoadingStatus(bank, slot);
}

// 0x46D258
void CAEAudioHardware::StopSound(int16 clientChannel,
                                 uint16 channelOffset) {
    if (clientChannel < 0)
        return;
    if (m_ClientChannelAllocationList[clientChannel] <=
        channelOffset)
        return;
    CAEAudioChannel* channel =
        m_pPhysicalAudioChannels[clientChannel + channelOffset];
    if (channel)
        channel->Stop();
}

// 0x46D298 (fourth parameter unused)
void CAEAudioHardware::SetChannelPosition(int16 clientChannel,
                                          uint16 channelOffset,
                                          CVector* position,
                                          uint8) {
    if (clientChannel < 0)
        return;
    if (m_ClientChannelAllocationList[clientChannel] <=
        channelOffset)
        return;
    CAEAudioChannel* channel =
        m_pPhysicalAudioChannels[clientChannel + channelOffset];
    if (channel)
        channel->SetPosition(position);
}

// 0x46D2D4
void CAEAudioHardware::SetChannelFrequencyScalingFactor(
    int16 clientChannel, uint16 channelOffset, float factor) {
    if (clientChannel < 0)
        return;
    if (m_ClientChannelAllocationList[clientChannel] <=
        channelOffset)
        return;
    m_fRequestedChannelFrequencyScalingFactors[clientChannel +
                                               channelOffset] =
        factor;
}

// 0x46D304
void CAEAudioHardware::UpdateReverbEnvironment() {}

// 0x46D308
float CAEAudioHardware::GetSoundHeadroom(uint16 bank,
                                         int16 slot) {
    return m_pBankLoader->GetSoundHeadroom(bank, slot);
}

// 0x46D310
void CAEAudioHardware::EnableEffectsLoading() {
    m_bEffectsLoadingDisabled = 0;
}

// 0x46D318
void CAEAudioHardware::DisableEffectsLoading() {
    m_bEffectsLoadingDisabled = 1;
}

// 0x46D324. Note the stored order: bankSlotID from the third
// parameter, soundID from the second.
void CAEAudioHardware::RequestVirtualChannelSoundInfo(
    uint16 virtualChannel, uint16 soundID, uint16 bankSlotID) {
    if (virtualChannel > 299)
        return;
    m_VirtualChannelSettings.BankSlotIDs[virtualChannel] =
        (int16)bankSlotID;
    m_VirtualChannelSettings.SoundIDs[virtualChannel] =
        (int16)soundID;
}

// 0x46D340
void CAEAudioHardware::GetVirtualChannelSoundLengths(
    int16* lengths) {
    std::memcpy(lengths, m_VirtualChannelSoundLengths, 0x258);
}

// 0x46D354
void CAEAudioHardware::GetVirtualChannelSoundLoopStartTimes(
    int16* loopTimes) {
    std::memcpy(loopTimes, m_VirtualChannelLoopTimes, 0x258);
}

// 0x46D368
void CAEAudioHardware::LoadSound(uint16 bank, uint16 sound,
                                 int16 slot) {
    if (m_bEffectsLoadingDisabled)
        return;
    m_pBankLoader->LoadSound(bank, sound, slot);
}

// 0x46D37C
uint8 CAEAudioHardware::IsSoundLoaded(uint16 bank, uint16 sound,
                                      int16 slot) {
    return m_pBankLoader->IsSoundLoaded(bank, sound, slot);
}

// 0x46D384
uint8 CAEAudioHardware::GetSoundLoadingStatus(uint16 bank,
                                              uint16 sound,
                                              int16 slot) {
    return m_pBankLoader->GetSoundLoadingStatus(bank, sound,
                                                slot);
}

// 0x46D38C. Original ANDs both bool args with 1 before the tail
// call (w5/w6 #1, TERAMATI disasm); a plain bool pass-through
// compiles without the AND, diverging for bool values > 1.
void CAEAudioHardware::PlayTrack(uint32 trackID, int nextTrackID,
                                 uint32 startOffsetMs,
                                 char trackFlags, bool userTrack,
                                 bool userNextTrack) {
    m_cTrackFlags = (int8)trackFlags;
    // Inline asm: the compiler otherwise proves bool is 0/1 and
    // drops the AND the original performs.
    unsigned ut = reinterpret_cast<unsigned char&>(userTrack);
    unsigned unt = reinterpret_cast<unsigned char&>(userNextTrack);
#if defined(__aarch64__)
    asm volatile("and %w0, %w0, #1" : "+r"(ut));
    asm volatile("and %w0, %w0, #1" : "+r"(unt));
#else
    ut &= 1;
    unt &= 1;
#endif
    m_streamThread.PlayTrack(trackID, nextTrackID, startOffsetMs,
                             trackFlags, ut != 0, unt != 0);
}

// 0x46D3A4. No null check on the streaming channel.
void CAEAudioHardware::StartTrackPlayback() {
    m_pStreamingChannel->Play(0, m_cTrackFlags, 1.0f);
}

// 0x46D3C4
void CAEAudioHardware::StopTrack() {
    m_streamThread.StopTrack();
}

// 0x46D3CC
long CAEAudioHardware::GetTrackPlayTime() {
    return m_streamThread.GetTrackPlayTime();
}

// 0x46D3D4
long CAEAudioHardware::GetTrackLengthMs() {
    return m_streamThread.GetTrackLengthMs();
}

// 0x46D3F0
int CAEAudioHardware::GetActiveTrackID() {
    return m_streamThread.GetActiveTrackID();
}

// 0x46D3F8
int CAEAudioHardware::GetPlayingTrackID() {
    return m_streamThread.GetPlayingTrackID();
}

// 0x46D400. Beat window around the current beat: entries
// 0..9 are past beats, 10..19 upcoming, times relative to
// the (50 ms compensated) play time. Quirks: the no-beat
// paths clear only 0xA4 bytes (BeatNumber survives), a play
// time of exactly -7 returns gBeatInfo untouched, the beat
// header is fetched twice through the decoder, and
// BeatNumber stays -1 when the current beat's Type < 1.
void CAEAudioHardware::GetBeatInfo(tBeatInfo* beatInfo) {
    if (m_streamThread.GetActiveTrackID() == -1 ||
        !m_pStreamingChannel->m_pCurrentStream ||
        !m_pStreamingChannel->m_pCurrentStream->GetHeader()) {
        std::memset(&gBeatInfo, 0, 0xA4);
        std::memcpy(beatInfo, &gBeatInfo, sizeof(tBeatInfo));
        return;
    }
    CAEStreamingDecoder* decoder =
        m_pStreamingChannel->m_pCurrentStream;
    const tBeatInfoBeat* beats =
        decoder ? (const tBeatInfoBeat*)decoder->GetHeader()
                : nullptr;

    int32 playTime = (int32)m_streamThread.GetTrackPlayTime();
    if (playTime < 0) {
        if (playTime != -7)
            std::memset(&gBeatInfo, 0, 0xA4);
        std::memcpy(beatInfo, &gBeatInfo, sizeof(tBeatInfo));
        return;
    }
    if (beats[0].Time < 0) {
        std::memset(&gBeatInfo, 0, 0xA4);
        std::memcpy(beatInfo, &gBeatInfo, sizeof(tBeatInfo));
        return;
    }

    const int32 previousBeatNumber = gBeatInfo.BeatNumber;
    if (previousBeatNumber >= 0)
        playTime = (int32)std::fmax((float)(playTime - 50), 0.0f);

    gBeatInfo.bBeatInfoPresent = 1;
    gBeatInfo.BeatTypeThisFrame = 0;
    gBeatInfo.BeatNumber = -1;
    std::memset(gBeatInfo.BeatWindow, 0,
                sizeof(gBeatInfo.BeatWindow));

    int32 index;
    if (beats[0].Time >= playTime) {
        index = 0;
    } else {
        index = 0;
        while (beats[index].Time >= 1) {
            ++index;
            if (beats[index].Time >= playTime)
                break;
        }
    }

    const bool currentBeatValid = beats[index].Type >= 1;
    if (currentBeatValid && index != previousBeatNumber &&
        index >= 1)
        gBeatInfo.BeatTypeThisFrame = beats[index - 1].Type;

    for (int32 k = 1; k <= 10 && k <= index; ++k) {
        gBeatInfo.BeatWindow[10 - k].Time =
            beats[index - k].Time - playTime;
        gBeatInfo.BeatWindow[10 - k].Type = beats[index - k].Type;
    }

    if (currentBeatValid) {
        if (index < 1000) {
            for (int32 j = 0; j < 10; ++j) {
                if (j >= 1 && index > 999 - j)
                    break;
                if (beats[index + j].Type >= 1) {
                    gBeatInfo.BeatWindow[10 + j].Time =
                        beats[index + j].Time - playTime;
                    gBeatInfo.BeatWindow[10 + j].Type =
                        beats[index + j].Type;
                }
            }
        }
        gBeatInfo.BeatNumber = index;
    }
    std::memcpy(beatInfo, &gBeatInfo, sizeof(tBeatInfo));
}

// 0x46DA8C. No null check on the streaming channel.
void CAEAudioHardware::SetBassSetting(int8 setting,
                                      float factor) {
    m_nBassSetting = setting;
    m_fBassFactor = factor;
    m_pStreamingChannel->SetBassEQ(setting, factor);
}

// 0x46DAA4
void CAEAudioHardware::DisableBassEq() {
    m_pStreamingChannel->SetBassEQ(0, 0.0f);
}

// 0x46DAB4
void CAEAudioHardware::EnableBassEq() {
    m_pStreamingChannel->SetBassEQ((int8)m_nBassSetting,
                                   m_fBassFactor);
}

// 0x46DAC8
void CAEAudioHardware::SetChannelFlags(int16 clientChannel,
                                       uint16 channelOffset,
                                       int16 flags) {
    if (clientChannel < 0)
        return;
    if (m_ClientChannelAllocationList[clientChannel] <=
        channelOffset)
        return;
    m_nRequestedChannelSoundFlagsList[clientChannel +
                                      channelOffset] = flags;
}

// 0x46DAF8
void CAEAudioHardware::SetMusicMasterScalingFactor(float factor) {
    m_fMusicMasterScalingFactor = factor;
}

// 0x46DB00
void CAEAudioHardware::SetEffectsMasterScalingFactor(
    float factor) {
    m_fEffectsMasterScalingFactor = factor;
}

// 0x46DB08
void CAEAudioHardware::SetMusicFaderScalingFactor(float factor) {
    m_fMusicFaderScalingFactor = factor;
}

// 0x46DB10
void CAEAudioHardware::SetEffectsFaderScalingFactor(
    float factor) {
    m_fEffectsFaderScalingFactor = factor;
}

// 0x46DB18
float CAEAudioHardware::GetEffectsMasterScalingFactor() {
    return m_fEffectsMasterScalingFactor;
}

// 0x46DB20
float CAEAudioHardware::GetMusicMasterScalingFactor() {
    return m_fMusicMasterScalingFactor;
}

// 0x46DB28
float CAEAudioHardware::GetEffectsFaderScalingFactor() {
    return m_fEffectsFaderScalingFactor;
}

// 0x46DB30
void CAEAudioHardware::SetStreamFaderScalingFactor(float factor) {
    m_fStreamFaderScalingFactor = factor;
}

// 0x46DB38
void CAEAudioHardware::SetNonStreamFaderScalingFactor(
    float factor) {
    m_fNonStreamFaderScalingFactor = factor;
}

// 0x46DB40
uint8 CAEAudioHardware::IsStreamingFromDVD() { return 0; }

// 0x46DB48
char CAEAudioHardware::GetDVDDriveLetter() { return 0; }

// 0x46DB50
uint8 CAEAudioHardware::CheckDVD() { return 0; }

// 0x46DB58. Quirk: "pause" zeroes every channel's frequency
// scaling factor (vtable +0x48), with no null checks.
void CAEAudioHardware::PauseAllSounds() {
    if (!m_bInitialised)
        return;
    for (uint32 i = 0; i < m_nNumAudioChannels; ++i)
        m_pPhysicalAudioChannels[i]->SetFrequencyScalingFactor(
            0.0f);
}

// 0x46DBB8
void CAEAudioHardware::ResumeAllSounds() {
    if (m_bInitialised)
        RescaleChannelVolumes();
}

// 0x558B70 (Audio/AudioEngineInit_overlay.cpp). First-fit
// over the client allocation list; -1 when the request
// exceeds the available channels or no gap is found.
int16 CAEAudioHardware::AllocateChannels(uint16 numChannels) {
    if ((uint16)(numChannels - 1) >= m_nAvailableChannels)
        return -1;
    int32 index = 0;
    while (m_ClientChannelAllocationList[index] != 0) {
        index += m_ClientChannelAllocationList[index];
        if (index > 29)
            return -1;
    }
    m_ClientChannelAllocationList[index] = numChannels;
    m_nAvailableChannels -= numChannels;
    return (int16)index;
}
