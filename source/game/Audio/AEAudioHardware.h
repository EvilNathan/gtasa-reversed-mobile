#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector

// CAEAudioHardware — original Audio/AEAudioHardwarePC.cpp
// (class decl Audio/AEAudioHardware.h:246, size 0xD98), plus
// ~CAEAudioHardware (header, 0x46DBC8) and AllocateChannels
// (Audio/AudioEngineInit_overlay.cpp, 0x558B70). All 58 ledger
// symbols (57 unique addresses; C1/C2 ctor alias at 0x46C680)
// are reimplemented in AEAudioHardware.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...), main body 0x46C680..0x46DBD0. Status: reversed,
// NOT yet verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI. No other class shares the
// AEAudioHardwarePC.cpp TU in the ledger.
//
// DWARF Bool8/Int16/UInt32 etc. are spelled uint8/int16/uint32
// here (same ABI and mangling). Member access levels are
// BELUM TERBUKTI (kept public; layout unaffected).
// IsInitialised / InitialiseReverb / ApplyChannelPositions are
// declared in DWARF but have no out-of-line symbol in the
// locked build (presumably inlined/empty); they are not
// declared here.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Audio/AudioEngine.h defines an opaque CAEAudioHardware
//   (size 0xD98, agrees) plus tBeatInfo/tBeatInfoBeat with an
//   opaque beat entry; the layout-true definitions below
//   supersede them. AudioEngine.h's return types for
//   GetTrackPlayTime (int32) also disagree with DWARF
//   (long int) below.
// - Audio/AEVehicleAudioEntity.cpp and AEPedSpeechAudioEntity.cpp
//   reach AEAudioHardware through AudioEngine.h / an asm extern;
//   Core/Camera.cpp asm-declares the global and writes offset
//   0x1FC (= m_fEffectsFaderScalingFactor, agrees).

// tBeatInfoBeat / tBeatInfo (DWARF Audio/IOPAudioRPC.h:78/91).
struct tBeatInfoBeat {
    int32 Time; // 0x00
    int32 Type; // 0x04
};
VALIDATE_SIZE(tBeatInfoBeat, 0x8);
VALIDATE_OFFSET(tBeatInfoBeat, Type, 0x4);

struct tBeatInfo {
    tBeatInfoBeat BeatWindow[20]; // 0x00
    int32 bBeatInfoPresent;       // 0xA0
    int32 BeatTypeThisFrame;      // 0xA4
    int32 BeatNumber;             // 0xA8
};
VALIDATE_SIZE(tBeatInfo, 0xAC);
VALIDATE_OFFSET(tBeatInfo, bBeatInfoPresent, 0xA0);
VALIDATE_OFFSET(tBeatInfo, BeatTypeThisFrame, 0xA4);
VALIDATE_OFFSET(tBeatInfo, BeatNumber, 0xA8);

// tVirtualChannelSettings (DWARF Audio/IOPAudioRPC.h:72).
struct tVirtualChannelSettings {
    int16 BankSlotIDs[300]; // 0x00
    int16 SoundIDs[300];    // 0x258
};
VALIDATE_SIZE(tVirtualChannelSettings, 0x4B0);
VALIDATE_OFFSET(tVirtualChannelSettings, SoundIDs, 0x258);

class OALBuffer;
class OALSource;
struct ALCdevice;
struct ALCcontext;
class CAEDataStream;

// OSWrapper handles are 8 bytes in DWARF; the pointee types
// are BELUM TERBUKTI and never dereferenced here.
using OSThreadHandle = void*;
using OSMutex = void*;
using OSSemaphore = void*;

// CAEStreamingDecoder (size 0x10). Virtual order TERAMATI from
// _ZTV19CAEStreamingDecoder @ 0x82F7D0: six pure virtuals,
// destructor, GetStreamID (pure), GetHeader at vtable +0x48 —
// the slot CAEAudioHardware::GetBeatInfo calls.
class CAEStreamingDecoder {
public:
    virtual bool Initialise() = 0;
    virtual long FillBuffer(void* buffer, unsigned long size,
                            int* a) = 0;
    virtual long GetStreamLengthMs() = 0;
    virtual long GetStreamPlayTimeMs() = 0;
    virtual void SetCursor(unsigned long position) = 0;
    virtual long GetSampleRate() = 0;
    virtual ~CAEStreamingDecoder();
    virtual int GetStreamID() = 0;
    virtual void* GetHeader(); // 0x3395D0 (weak)

    CAEDataStream* m_pStream; // 0x08
};
VALIDATE_SIZE(CAEStreamingDecoder, 0x10);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CAEStreamingDecoder, m_pStream, 0x8);
#pragma GCC diagnostic pop

// CAEAudioChannel (size 0x38). Virtual order TERAMATI from
// _ZTV15CAEAudioChannel @ 0x82F520: destructor, seven pure
// virtuals (Service..Stop), then SetFrequencyScalingFactor
// at vtable +0x48. Not reversed yet; layout-true declaration
// with only the methods CAEAudioHardware calls.
class CAEAudioChannel {
public:
    CAEAudioChannel(uint16 channelID, uint32 samplesPerSec,
                    uint16 bitsPerSample);
    virtual ~CAEAudioChannel();
    virtual void Service() = 0;
    virtual uint8 IsSoundPlaying() = 0;
    virtual long GetPlayTime() = 0;
    virtual long GetLength() = 0;
    virtual void Play(int16 startTime, int8 flags, float volume) = 0;
    virtual void SynchPlayback() = 0;
    virtual void Stop() = 0;
    virtual void SetFrequencyScalingFactor(float factor);

    void SetVolume(float volume);       // non-virtual
    void SetPosition(CVector* position); // non-virtual

    OALSource* oalSource;          // 0x08
    uint32 m_dwTotalBufferBytes;   // 0x10
    uint32 m_dwFlags;              // 0x14
    uint32 m_dwBufSize;            // 0x18
    uint32 m_dwStopTime;           // 0x1C
    float m_fVol;                  // 0x20
    uint8 m_bPaused;               // 0x24
    uint8 m_pad25;                 // 0x25
    uint16 m_channelID;            // 0x26
    uint32 m_frequency;            // 0x28
    uint32 m_originalFrequency;    // 0x2C
    uint8 m_bLooping;              // 0x30
    uint8 m_bShouldStop;          // 0x31
    uint8 m_bShouldPlay;           // 0x32
    uint8 m_pad33[0x5];            // 0x33
};
VALIDATE_SIZE(CAEAudioChannel, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CAEAudioChannel, oalSource, 0x8);
VALIDATE_OFFSET(CAEAudioChannel, m_dwFlags, 0x14);
VALIDATE_OFFSET(CAEAudioChannel, m_fVol, 0x20);
VALIDATE_OFFSET(CAEAudioChannel, m_channelID, 0x26);
#pragma GCC diagnostic pop

// CAEStaticChannel (size 0x68). Not reversed yet.
class CAEStaticChannel : public CAEAudioChannel {
public:
    CAEStaticChannel(uint16 channelID, uint32 samplesPerSec,
                     uint16 bitsPerSample);
    ~CAEStaticChannel() override;
    void Service() override;
    uint8 IsSoundPlaying() override;
    long GetPlayTime() override;
    long GetLength() override;
    void Play(int16 startTime, int8 flags, float volume) override;
    void SynchPlayback() override;
    void Stop() override;

    uint8 SetAudioBuffer(OALBuffer* buffer, uint16 bankSlotID,
                         int16 soundID, int16 loopOffset,
                         uint16 frequency);

public:
    uint8 m_pad[0x68 - 0x38];
};
VALIDATE_SIZE(CAEStaticChannel, 0x68);

// CAEStreamingChannel (size 0x24090). Not reversed yet; only
// m_pCurrentStream (read by GetBeatInfo) is named, the rest
// is an exact-size pad.
class CAEStreamingChannel : public CAEAudioChannel {
public:
    CAEStreamingChannel(uint16 channelID);
    ~CAEStreamingChannel() override;
    void Service() override;
    uint8 IsSoundPlaying() override;
    long GetPlayTime() override;
    long GetLength() override;
    void Play(int16 startTime, int8 flags, float volume) override;
    void SynchPlayback() override;
    void Stop() override;
    void SetFrequencyScalingFactor(float factor) override;

    bool Initialise();
    void SetBassEQ(int8 setting, float factor);

public:
    uint8 m_pad38[0x24048 - 0x38];

public:
    CAEStreamingDecoder* m_pCurrentStream; // 0x24048

public:
    uint8 m_padEnd[0x24090 - 0x24050];
};
VALIDATE_SIZE(CAEStreamingChannel, 0x24090);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CAEStreamingChannel, m_pCurrentStream, 0x24048);
#pragma GCC diagnostic pop

// CAEMP3BankLoader (size 0x50, virtual destructor only —
// _ZTV16CAEMP3BankLoader @ 0x824DC0). Not reversed yet.
class CAEMP3BankLoader {
public:
    CAEMP3BankLoader();
    virtual ~CAEMP3BankLoader();

    uint8 Initialise();
    void LoadSoundBank(uint16 bank, int16 slot);
    uint8 IsSoundBankLoaded(uint16 bank, int16 slot);
    uint8 GetSoundBankLoadingStatus(uint16 bank, int16 slot);
    float GetSoundHeadroom(uint16 bank, int16 slot);
    void LoadSound(uint16 bank, uint16 sound, int16 slot);
    uint8 IsSoundLoaded(uint16 bank, uint16 sound, int16 slot);
    uint8 GetSoundLoadingStatus(uint16 bank, uint16 sound,
                                int16 slot);
    OALBuffer* GetSoundBuffer(uint16 bank, int16 slot,
                              uint16* frequency);
    int GetLoopOffset(uint16 bank, int16 slot);
    void UpdateVirtualChannels(tVirtualChannelSettings* settings,
                               int16* soundLengths,
                               int16* loopTimes);
    void Service();

public:
    uint8 m_pad[0x50 - sizeof(void*)];
};
VALIDATE_SIZE(CAEMP3BankLoader, 0x50);

// CAEMP3TrackLoader (size 0x38, non-virtual destructor).
// Not reversed yet.
class CAEMP3TrackLoader {
public:
    CAEMP3TrackLoader();
    ~CAEMP3TrackLoader();
    bool Initialise();

public:
    uint8 m_pad[0x38];
};
VALIDATE_SIZE(CAEMP3TrackLoader, 0x38);

// CAEStreamThread (size 0x58, embedded at +0xBA0).
// Not reversed yet.
class CAEStreamThread {
public:
    CAEStreamThread();
    ~CAEStreamThread();

    bool Initialise(CAEStreamingChannel* streamingChannel);
    void Start();
    void Resume();
    void Pause();
    void Stop();
    void WaitForExit();
    void PlayTrack(uint32 trackID, int nextTrackID,
                   uint32 startOffsetMs, char trackFlags,
                   bool userTrack, bool userNextTrack);
    void StopTrack();
    long GetTrackPlayTime();
    int GetTrackLengthMs();
    int GetActiveTrackID();
    int GetPlayingTrackID();
    void Check();
    bool IsUserTrack();
    void Service();

    OSThreadHandle m_thread;                  // 0x00
    OSMutex m_mutex;                          // 0x08
    OSSemaphore m_sem;                        // 0x10
    OSMutex m_pauseMutex;                     // 0x18
    CAEStreamingChannel* m_pStreamingChannel; // 0x20
    CAEMP3TrackLoader* m_pTrackLoader;        // 0x28
    bool m_bInitialised;                      // 0x30
    bool m_bActive;                           // 0x31
    bool m_bNeedService;                      // 0x32
    bool m_bUserTrack;                        // 0x33
    bool m_bUserNextTrack;                    // 0x34
    bool m_bInvalidTrack;                     // 0x35
    bool m_bShouldStop;                       // 0x36
    uint8 m_pad37;                            // 0x37
    uint32 m_trackID;                         // 0x38
    uint32 m_startOffsetMs;                   // 0x3C
    int m_nextTrackID;                        // 0x40
    char m_trackFlags;                        // 0x44
    uint8 m_pad45[0x3];                       // 0x45
    int m_playTime;                           // 0x48
    int m_trackLengthMs;                      // 0x4C
    int m_activeTrackID;                      // 0x50
    int m_playingTrackID;                     // 0x54
};
VALIDATE_SIZE(CAEStreamThread, 0x58);
VALIDATE_OFFSET(CAEStreamThread, m_pStreamingChannel, 0x20);
VALIDATE_OFFSET(CAEStreamThread, m_bInitialised, 0x30);
VALIDATE_OFFSET(CAEStreamThread, m_trackID, 0x38);
VALIDATE_OFFSET(CAEStreamThread, m_playingTrackID, 0x54);

// CAESmoothFadeThread (size 0xA20; global AESmoothFadeThread
// @ 0xBAA3D8). Not reversed yet; only m_nSmoothFades (written
// by Initialise) is named.
class CAESmoothFadeThread {
public:
    CAESmoothFadeThread();
    ~CAESmoothFadeThread();
    bool Initialise();
    void Start();
    void Stop();
    void WaitForExit();

public:
    uint8 m_pad00[0xA18];

public:
    int m_nSmoothFades; // 0xA18

public:
    uint8 m_padEnd[0xA20 - 0xA1C];
};
VALIDATE_SIZE(CAESmoothFadeThread, 0xA20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CAESmoothFadeThread, m_nSmoothFades, 0xA18);
#pragma GCC diagnostic pop
extern CAESmoothFadeThread AESmoothFadeThread; // 0xBAA3D8

class CAEAudioHardware {
public:
    uint8 m_bInitialised;                              // 0x00
    uint8 m_bEffectsLoadingDisabled;                   // 0x01
    uint8 m_bLoudestFrontendSoundWasSmoothDucking;     // 0x02
    uint8 m_bLoudestOverallSoundWasSmoothDucking;      // 0x03
    uint8 m_bHardwareMixing;                           // 0x04
    int8 m_nReverbEnvironment;                         // 0x05
    int16 m_nRequestedChannelSoundFlagsList[30];       // 0x06
    int32 m_nReverbDepth;                              // 0x44
    uint16 m_nAvailableChannels;                       // 0x48
    uint16 m_nNumAudioChannels;                        // 0x4A
    uint16 m_ClientChannelAllocationList[30];          // 0x4C
    float m_fRequestedChannelVolumeList[30];           // 0x88
    float m_fLinearChannelVolumeList[30];              // 0x100
    float m_fRequestedChannelFrequencyScalingFactors[30]; // 0x178
    float m_fMusicMasterScalingFactor;                 // 0x1F0
    float m_fEffectsMasterScalingFactor;               // 0x1F4
    float m_fMusicFaderScalingFactor;                  // 0x1F8
    float m_fEffectsFaderScalingFactor;                // 0x1FC
    float m_fStreamFaderScalingFactor;                 // 0x200
    float m_fNonStreamFaderScalingFactor;              // 0x204
    float m_fLoudestFrontendSoundVolumeLastFrame;      // 0x208
    float m_fLoudestOverallSoundVolumeLastFrame;       // 0x20C
    tVirtualChannelSettings m_VirtualChannelSettings;  // 0x210
    int16 m_VirtualChannelLoopTimes[300];              // 0x6C0
    int16 m_VirtualChannelSoundLengths[300];           // 0x918
    int m_nBassSetting;                                // 0xB70
    float m_fBassFactor;                               // 0xB74
    CAEMP3BankLoader* m_pBankLoader;                   // 0xB78
    CAEMP3TrackLoader* m_pTrackLoader;                 // 0xB80
    ALCdevice* alDevice;                               // 0xB88
    ALCcontext* alContext;                             // 0xB90
    CAEStreamingChannel* m_pStreamingChannel;          // 0xB98
    CAEStreamThread m_streamThread;                    // 0xBA0
    CAEAudioChannel* m_pPhysicalAudioChannels[30];     // 0xBF8
    tBeatInfo gBeatInfo;                               // 0xCE8
    int8 m_cTrackFlags;                                // 0xD94
    uint8 m_padD95[0x3];                               // 0xD95

    CAEAudioHardware();  // 0x46C680 (C1/C2 alias)
    ~CAEAudioHardware(); // 0x46DBC8 (only D2 in original)

    int GetActualNumberOfHardwareChannels(); // 0x46C888
    uint8 Initialise();                      // 0x46C890
    void InitOpenALListener();               // 0x46C9F8
    void SetHRTF(int hrtf);                  // 0x46CAB4
    void PauseOpenAL(int pause);             // 0x46CAC4
    void Terminate();                        // 0x46CAD4
    void Service();                          // 0x46CB9C
    void RescaleChannelVolumes();            // 0x46CC48
    // Parameter names INFERENSI; types/ABI TERAMATI (DWARF).
    void PlaySound(int16 clientChannel, uint16 channelOffset,
                   uint16 bankSlotID, uint16 soundID,
                   int16 startOffset, int16 soundFlags,
                   float volume);            // 0x46D040
    uint16 GetNumAvailableChannels();        // 0x46D190
    void GetChannelPlayTimes(int16 clientChannel,
                             int16* playTimes); // 0x46D198
    void SetChannelVolume(int16 clientChannel,
                          uint16 channelOffset, float volume,
                          uint8 a);          // 0x46D204
    void LoadSoundBank(uint16 bank, int16 slot); // 0x46D234
    uint8 IsSoundBankLoaded(uint16 bank, int16 slot); // 0x46D248
    uint8 GetSoundBankLoadingStatus(uint16 bank,
                                    int16 slot); // 0x46D250
    void StopSound(int16 clientChannel,
                   uint16 channelOffset);    // 0x46D258
    void SetChannelPosition(int16 clientChannel,
                            uint16 channelOffset,
                            CVector* position,
                            uint8 a);        // 0x46D298
    void SetChannelFrequencyScalingFactor(
        int16 clientChannel, uint16 channelOffset,
        float factor);                       // 0x46D2D4
    void UpdateReverbEnvironment();          // 0x46D304 (empty)
    float GetSoundHeadroom(uint16 bank, int16 slot); // 0x46D308
    void EnableEffectsLoading();             // 0x46D310
    void DisableEffectsLoading();            // 0x46D318
    void RequestVirtualChannelSoundInfo(uint16 virtualChannel,
                                        uint16 soundID,
                                        uint16 bankSlotID); // 0x46D324
    void GetVirtualChannelSoundLengths(int16* lengths); // 0x46D340
    void GetVirtualChannelSoundLoopStartTimes(
        int16* loopTimes);                   // 0x46D354
    void LoadSound(uint16 bank, uint16 sound,
                   int16 slot);              // 0x46D368
    uint8 IsSoundLoaded(uint16 bank, uint16 sound,
                        int16 slot);         // 0x46D37C
    uint8 GetSoundLoadingStatus(uint16 bank, uint16 sound,
                                int16 slot); // 0x46D384
    void PlayTrack(uint32 trackID, int nextTrackID,
                   uint32 startOffsetMs, char trackFlags,
                   bool userTrack, bool userNextTrack); // 0x46D38C
    void StartTrackPlayback();               // 0x46D3A4
    void StopTrack();                        // 0x46D3C4
    long GetTrackPlayTime();                 // 0x46D3CC
    long GetTrackLengthMs();                 // 0x46D3D4
    int GetActiveTrackID();                  // 0x46D3F0
    int GetPlayingTrackID();                 // 0x46D3F8
    void GetBeatInfo(tBeatInfo* beatInfo);   // 0x46D400
    void SetBassSetting(int8 setting, float factor); // 0x46DA8C
    void DisableBassEq();                    // 0x46DAA4
    void EnableBassEq();                     // 0x46DAB4
    void SetChannelFlags(int16 clientChannel,
                         uint16 channelOffset,
                         int16 flags);       // 0x46DAC8
    void SetMusicMasterScalingFactor(float factor);   // 0x46DAF8
    void SetEffectsMasterScalingFactor(float factor); // 0x46DB00
    void SetMusicFaderScalingFactor(float factor);    // 0x46DB08
    void SetEffectsFaderScalingFactor(float factor);  // 0x46DB10
    float GetEffectsMasterScalingFactor();   // 0x46DB18
    float GetMusicMasterScalingFactor();     // 0x46DB20
    float GetEffectsFaderScalingFactor();    // 0x46DB28
    void SetStreamFaderScalingFactor(float factor);   // 0x46DB30
    void SetNonStreamFaderScalingFactor(float factor); // 0x46DB38
    uint8 IsStreamingFromDVD();              // 0x46DB40
    char GetDVDDriveLetter();                // 0x46DB48
    uint8 CheckDVD();                        // 0x46DB50
    void PauseAllSounds();                   // 0x46DB58
    void ResumeAllSounds();                  // 0x46DBB8
    int16 AllocateChannels(uint16 numChannels); // 0x558B70
};

VALIDATE_SIZE(CAEAudioHardware, 0xD98);
VALIDATE_OFFSET(CAEAudioHardware, m_bInitialised, 0x0);
VALIDATE_OFFSET(CAEAudioHardware, m_nRequestedChannelSoundFlagsList, 0x6);
VALIDATE_OFFSET(CAEAudioHardware, m_nReverbDepth, 0x44);
VALIDATE_OFFSET(CAEAudioHardware, m_nAvailableChannels, 0x48);
VALIDATE_OFFSET(CAEAudioHardware, m_nNumAudioChannels, 0x4A);
VALIDATE_OFFSET(CAEAudioHardware, m_ClientChannelAllocationList, 0x4C);
VALIDATE_OFFSET(CAEAudioHardware, m_fRequestedChannelVolumeList, 0x88);
VALIDATE_OFFSET(CAEAudioHardware, m_fLinearChannelVolumeList, 0x100);
VALIDATE_OFFSET(CAEAudioHardware,
                m_fRequestedChannelFrequencyScalingFactors, 0x178);
VALIDATE_OFFSET(CAEAudioHardware, m_fMusicMasterScalingFactor, 0x1F0);
VALIDATE_OFFSET(CAEAudioHardware, m_fEffectsFaderScalingFactor, 0x1FC);
VALIDATE_OFFSET(CAEAudioHardware, m_fStreamFaderScalingFactor, 0x200);
VALIDATE_OFFSET(CAEAudioHardware,
                m_fLoudestFrontendSoundVolumeLastFrame, 0x208);
VALIDATE_OFFSET(CAEAudioHardware, m_VirtualChannelSettings, 0x210);
VALIDATE_OFFSET(CAEAudioHardware, m_VirtualChannelLoopTimes, 0x6C0);
VALIDATE_OFFSET(CAEAudioHardware, m_VirtualChannelSoundLengths, 0x918);
VALIDATE_OFFSET(CAEAudioHardware, m_nBassSetting, 0xB70);
VALIDATE_OFFSET(CAEAudioHardware, m_pBankLoader, 0xB78);
VALIDATE_OFFSET(CAEAudioHardware, alDevice, 0xB88);
VALIDATE_OFFSET(CAEAudioHardware, alContext, 0xB90);
VALIDATE_OFFSET(CAEAudioHardware, m_pStreamingChannel, 0xB98);
VALIDATE_OFFSET(CAEAudioHardware, m_streamThread, 0xBA0);
VALIDATE_OFFSET(CAEAudioHardware, m_pPhysicalAudioChannels, 0xBF8);
VALIDATE_OFFSET(CAEAudioHardware, gBeatInfo, 0xCE8);
VALIDATE_OFFSET(CAEAudioHardware, m_cTrackFlags, 0xD94);

extern CAEAudioHardware AEAudioHardware; // 0xBA9640
