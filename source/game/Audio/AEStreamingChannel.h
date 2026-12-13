#pragma once

#include "../../core/Types.h"

// CAEStreamingChannel — original Audio/AEStreamingChannel.cpp
// (class decl Audio/AEStreamingChannel.h:55, size 0x24090).
// All 25 ledger symbols (23 unique addresses; C1/C2 ctor alias
// 0x4857AC, D1/D2 dtor alias 0x485838) are reimplemented in
// AEStreamingChannel.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...),
// 0x4857AC..0x4869E8. Status: reversed, NOT verified on
// device. Claims are TERAMATI (DWARF/disassembly of the
// locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Declared in DWARF but with no out-of-line symbol in the
// locked build (presumably inline/absent, BELUM TERBUKTI):
// GetActiveTrackHeader, IsSmallStream, GetDataSize,
// InitialiseEQ, RemoveEQ. They are not declared here.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating): Audio/AEAudioHardware.h defines
// its own CAEAudioChannel (with a tail pad that blocks the
// 0x33 member packing below), CAEStreamingDecoder,
// CAEStreamingChannel (opaque, m_pCurrentStream at 0x24048
// agrees), CAESmoothFadeThread + AESmoothFadeThread, and
// forward-declares OALSource/OALBuffer/CAEDataStream. The
// layout-true definitions below supersede them.

// OALBase (size 0x10, DWARF OALManagement.h). Not reversed
// yet; only Release (called here) is declared.
class OALBase {
public:
    virtual ~OALBase();
    void Release(); // 0x33A974 (weak in original)

    uint32 refCount; // 0x08
    // 0x0C..0x0F tail padding, reused by derived members.
};
VALIDATE_SIZE(OALBase, 0x10);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(OALBase, refCount, 0x8);
#pragma GCC diagnostic pop

// OALSource (size 0x40). Not reversed yet; layout-true for
// the members this class touches, rest is exact-size pad.
class OALSource : public OALBase {
public:
    OALSource(); // 0x33A0F0
    void UnqueueBuffers();
    void ObtainSource();
    void SetStream();
    void QueueBuffer(class OALBuffer* buffer);
    void SetVolume(float volume);
    void Play();
    void Pause();

    uint32 sourceId;    // 0x0C
    int32 type;         // 0x10
    uint8 m_pad14[0x1C]; // 0x14 (oalBuffer/queuedBuffers)
    uint32 posOffset;   // 0x30
    float curVolume;    // 0x34
    int32 curState;     // 0x38
    bool wasStopped;    // 0x3C
    uint8 m_pad3D[0x3]; // 0x3D
};
VALIDATE_SIZE(OALSource, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(OALSource, sourceId, 0xC);
VALIDATE_OFFSET(OALSource, type, 0x10);
VALIDATE_OFFSET(OALSource, posOffset, 0x30);
VALIDATE_OFFSET(OALSource, curState, 0x38);
VALIDATE_OFFSET(OALSource, wasStopped, 0x3C);
#pragma GCC diagnostic pop

// OALBuffer (size 0x18, from the operator new in
// PrepareStream/Service). Not reversed yet.
class OALBuffer : public OALBase {
public:
    OALBuffer(void* data, uint32 size, uint32 frequency,
              uint32 channels); // 0x339DE8

    uint8 m_pad[0x18 - 0xC];
};
VALIDATE_SIZE(OALBuffer, 0x18);

// CAEDataStream (size 0x38). Not reversed yet; only m_size
// (read by PrepareStream) is named with confidence, the
// rest follows DWARF offsets with opaque types.
struct tTrackHeader;
class CAEDataStream {
public:
    tTrackHeader* m_pHeader; // 0x00
    uint8 m_File[0x8];       // 0x08 (OSFile, opaque)
    char* m_pFileName;       // 0x10
    bool m_bInitialised;     // 0x18
    uint8 m_pad19[0x3];      // 0x19
    uint32 m_cur;            // 0x1C
    uint32 m_start;          // 0x20
    uint32 m_size;           // 0x24
    int32 m_ID;              // 0x28
    bool m_bEncrypted;       // 0x2C
    uint8 m_pad2D[0x3];      // 0x2D
    long m_cRefs;            // 0x30
};
VALIDATE_SIZE(CAEDataStream, 0x38);
VALIDATE_OFFSET(CAEDataStream, m_size, 0x24);
VALIDATE_OFFSET(CAEDataStream, m_cRefs, 0x30);

// CAEStreamingDecoder (size 0x10). Virtual order TERAMATI
// from _ZTV19CAEStreamingDecoder @ 0x82F7D0 and the vtable
// offsets used in this TU: six pure virtuals, destructor
// (D1/D0), GetStreamID (pure), GetHeader. Not reversed yet.
class CAEStreamingDecoder {
public:
    virtual bool Initialise() = 0;
    virtual long FillBuffer(void* buffer, unsigned long size,
                            int* flag) = 0;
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
// _ZTV15CAEAudioChannel @ 0x82F520 / DWARF vtable slots:
// destructor, Service..Stop, SetFrequencyScalingFactor.
// No tail pad is declared: the derived class packs its
// first members at 0x33 (TERAMATI). Not reversed yet; only
// the methods this class calls are declared.
class CAEAudioChannel {
public:
    CAEAudioChannel(uint16 channelID, uint32 samplesPerSec,
                    uint16 bitsPerSample); // 0x46BCB8
    virtual ~CAEAudioChannel();            // 0x46BCE8
    virtual void Service() = 0;
    virtual uint8 IsSoundPlaying() = 0;
    virtual long GetPlayTime() = 0;
    virtual long GetLength() = 0;
    virtual void Play(int16 startTime, int8 flags,
                      float volume) = 0;
    virtual void SynchPlayback() = 0;
    virtual void Stop() = 0;
    virtual void SetFrequencyScalingFactor(float factor);

    void UpdateStatus();                  // 0x46C200
    uint8 IsBufferPlaying();              // 0x46BED0
    void SetFrequency(uint32 frequency);  // 0x46C17C
    void SetOriginalFrequency(uint32 frequency); // 0x46C1E8

    OALSource* oalSource;       // 0x08
    uint32 m_dwTotalBufferBytes; // 0x10
    uint32 m_dwFlags;           // 0x14
    uint32 m_dwBufSize;         // 0x18
    uint32 m_dwStopTime;        // 0x1C
    float m_fVol;               // 0x20
    uint8 m_bPaused;            // 0x24
    uint8 m_pad25;              // 0x25
    uint16 m_channelID;         // 0x26
    uint32 m_frequency;         // 0x28
    uint32 m_originalFrequency; // 0x2C
    uint8 m_bLooping;           // 0x30
    uint8 m_bShouldStop;        // 0x31
    uint8 m_bShouldPlay;        // 0x32
};
VALIDATE_SIZE(CAEAudioChannel, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CAEAudioChannel, oalSource, 0x8);
VALIDATE_OFFSET(CAEAudioChannel, m_fVol, 0x20);
VALIDATE_OFFSET(CAEAudioChannel, m_channelID, 0x26);
VALIDATE_OFFSET(CAEAudioChannel, m_frequency, 0x28);
VALIDATE_OFFSET(CAEAudioChannel, m_originalFrequency, 0x2C);
VALIDATE_OFFSET(CAEAudioChannel, m_bShouldPlay, 0x32);
#pragma GCC diagnostic pop

// CAESmoothFadeThread (size 0xA20). Not reversed yet; only
// the two methods this class calls are declared.
class CAESmoothFadeThread {
public:
    bool RequestFade(OALSource* source, float volume,
                     int16 time, bool stop); // 0x482D08
    void CancelFade(OALSource* source);      // 0x482F2C

    uint8 m_pad[0xA20];
};
VALIDATE_SIZE(CAESmoothFadeThread, 0xA20);

class CAEStreamingChannel : public CAEAudioChannel {
public:
    CAEStreamingChannel(uint16 channelID); // 0x4857AC
    ~CAEStreamingChannel() override;       // 0x485838
    void Service() override;               // 0x486240
    uint8 IsSoundPlaying() override;       // 0x48675C
    long GetPlayTime() override;           // 0x485A1C
    long GetLength() override;             // 0x485958
    void Play(int16 startTime, int8 flags,
              float volume) override;      // 0x486104
    void SynchPlayback() override;         // 0x486954 (empty)
    void Stop() override;                  // 0x486958
    void SetFrequencyScalingFactor(float factor) override; // 0x486798

    long UpdatePlayTime();                 // 0x48597C
    int GetActiveTrackID();                // 0x485AAC
    int GetPlayingTrackID();               // 0x485AD0
    void Stop(bool stop);                  // 0x485B18
    void Pause();                          // 0x4868B8
    bool Initialise();                     // 0x485BBC
    int PrepareStream(CAEStreamingDecoder* decoder,
                      int8 flags, bool stopFirst); // 0x485C10
    int SetNextStream(CAEStreamingDecoder* decoder); // 0x4861F8
    void SetReady();                       // 0x4866B4
    void SetBassEQ(int8 setting, float factor); // 0x4866B0 (empty)
    unsigned long FillBuffer(void* buffer,
                             unsigned long size); // 0x485E58
    void InitialiseSilence();              // 0x485C0C (empty)

    bool m_bInitialised;   // 0x33
    bool m_bLoopTrack;     // 0x34
    bool m_bNeedSwitch;    // 0x35
    bool m_bSilenced;      // 0x36
    bool m_bNeedToFinish;  // 0x37
    bool m_bEQEnabled;     // 0x38
    char m_lastSlot;       // 0x39
    char m_lastWrittenSlot; // 0x3A
    char numBuffered;      // 0x3B
    uint8 m_pad3C[0x4];    // 0x3C
    void* m_pReadBuffer;   // 0x40
    char m_ReadBuffer[147456]; // 0x48 (0x24000)
    CAEStreamingDecoder* m_pCurrentStream; // 0x24048
    CAEStreamingDecoder* m_pNextStream;    // 0x24050
    int32 m_trackStatus;   // 0x24058
    uint8 m_pad2405C[0x4]; // 0x2405C
    long m_lStreamTime;    // 0x24060
    long m_lPlayTime;      // 0x24068
    long m_lLastTimer;     // 0x24070
    long m_lStoppingFrameCount; // 0x24078
    uint64 m_timeLastUpdate;    // 0x24080
    bool m_isSmallStream;  // 0x24088
    uint8 m_pad24089[0x3]; // 0x24089
    float m_fEQScaleFactor; // 0x2408C
};
VALIDATE_SIZE(CAEStreamingChannel, 0x24090);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CAEStreamingChannel, m_bInitialised, 0x33);
VALIDATE_OFFSET(CAEStreamingChannel, m_bLoopTrack, 0x34);
VALIDATE_OFFSET(CAEStreamingChannel, m_lastSlot, 0x39);
VALIDATE_OFFSET(CAEStreamingChannel, numBuffered, 0x3B);
VALIDATE_OFFSET(CAEStreamingChannel, m_pReadBuffer, 0x40);
VALIDATE_OFFSET(CAEStreamingChannel, m_ReadBuffer, 0x48);
VALIDATE_OFFSET(CAEStreamingChannel, m_pCurrentStream, 0x24048);
VALIDATE_OFFSET(CAEStreamingChannel, m_pNextStream, 0x24050);
VALIDATE_OFFSET(CAEStreamingChannel, m_trackStatus, 0x24058);
VALIDATE_OFFSET(CAEStreamingChannel, m_lStreamTime, 0x24060);
VALIDATE_OFFSET(CAEStreamingChannel, m_lPlayTime, 0x24068);
VALIDATE_OFFSET(CAEStreamingChannel, m_lStoppingFrameCount, 0x24078);
VALIDATE_OFFSET(CAEStreamingChannel, m_timeLastUpdate, 0x24080);
VALIDATE_OFFSET(CAEStreamingChannel, m_isSmallStream, 0x24088);
VALIDATE_OFFSET(CAEStreamingChannel, m_fEQScaleFactor, 0x2408C);
#pragma GCC diagnostic pop
