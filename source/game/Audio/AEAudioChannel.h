#pragma once

#include "../../core/Types.h"
#include "OALSource.h"

// CAEAudioChannel -- original Audio/AEAudioChannel.cpp
// (class decl Audio/AEAudioChannel.h:21, size 0x38). All 15
// ledger symbols are reimplemented in AEAudioChannel.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...), 0x46BCB8..0x46C204.
// Status: reversed, NOT verified on device. Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// This header is the canonical owner of CAEAudioChannel.
// Integration conflicts (do not edit those files from here;
// dedupe when integrating): Audio/AEStreamingChannel.h and
// Audio/AEAudioHardware.h each define their own stand-in
// CAEAudioChannel (the latter with a tail pad at 0x33 that
// blocks derived members packing there -- TERAMATI in
// CAEStreamingChannel, whose first member is at 0x33), and
// AEStreamingChannel.h also stand-ins OALBase/OALSource/
// OALBuffer/CAESmoothFadeThread, which OALSource.h (included
// here) and the stand-in below own. Do not include this
// header together with either until their stand-ins are
// replaced by an include of this file. The strong
// CAEAudioChannel stubs in tests/test_ae_streaming_channel
// .cpp, tests/test_ae_audio_hardware.cpp and
// tests/test_ae_stream_thread.cpp will duplicate
// AEAudioChannel.cpp once it joins the library target.
//
// Access is widened to public throughout (DWARF: members
// and UpdateStatus/ConvertFrom*/GetCurrentPlaybackPosition
// protected). Access does not affect layout or mangling,
// and the existing stand-in users access members directly.
//
// Declared in DWARF but with no out-of-line symbol in the
// locked build: GetFlags/SetFlags (defined inline below,
// INFERENSI -- the only plausible bodies) and RestoreBuffer
// (bool, protected; body unknown, BELUM TERBUKTI, so not
// declared here).

class CVector;

// CAESmoothFadeThread (size 0xA20). Not reversed yet; only
// the two methods this class calls are declared.
class CAESmoothFadeThread {
public:
    bool RequestFade(OALSource* source, float volume,
                     int16 time, bool stop); // 0x482D08
    void SetBufferVolume(OALSource* source,
                         float volume);      // 0x482F6C

    uint8 m_pad[0xA20];
};
VALIDATE_SIZE(CAESmoothFadeThread, 0xA20);

extern CAESmoothFadeThread AESmoothFadeThread; // 0xBAA3D8

// Virtual order TERAMATI from _ZTV15CAEAudioChannel
// @ 0x82F520 (address point +0x10): destructor (D2/D0),
// seven pure virtuals, SetFrequencyScalingFactor. No tail
// pad is declared: derived classes pack their first member
// at 0x33 (TERAMATI).
class CAEAudioChannel {
public:
    CAEAudioChannel(uint16 channelID, uint32 samplesPerSec,
                    uint16 bitsPerSample); // 0x46BCB8 (C2 only)
    virtual ~CAEAudioChannel();            // 0x46BCE8
    virtual void Service() = 0;
    virtual uint8 IsSoundPlaying() = 0;
    virtual long GetPlayTime() = 0;
    virtual long GetLength() = 0;
    virtual void Play(int16 startTime, int8 flags,
                      float volume) = 0;
    virtual void SynchPlayback() = 0;
    virtual void Stop() = 0;
    virtual void SetFrequencyScalingFactor(float factor); // 0x46BFFC

    uint8 IsBufferPlaying();               // 0x46BED0
    void SetVolume(float volume);          // 0x46BDF8
    float GetVolume();                     // 0x46BF78
    void SetPosition(CVector* position);   // 0x46BF30
    void SetFrequency(uint32 frequency);   // 0x46C17C
    void SetOriginalFrequency(uint32 frequency); // 0x46C1E8

    uint32 GetFlags() { return m_dwFlags; }
    void SetFlags(uint32 flags) { m_dwFlags = flags; }

    void UpdateStatus();                   // 0x46C200 (empty)
    int16 ConvertFromBytesToMS(uint32 bytes);   // 0x46BFC4
    int32 ConvertFromMsToBytes(uint32 ms);      // 0x46BFE8
    uint32 GetCurrentPlaybackPosition();        // 0x46BF80

    OALSource* oalSource;        // 0x08
    uint32 m_dwTotalBufferBytes; // 0x10
    uint32 m_dwFlags;            // 0x14
    uint32 m_dwBufSize;          // 0x18
    uint32 m_dwStopTime;         // 0x1C
    float m_fVol;                // 0x20
    uint8 m_bPaused;             // 0x24 (Bool8)
    uint8 m_pad25;               // 0x25
    uint16 m_channelID;          // 0x26
    uint32 m_frequency;          // 0x28
    uint32 m_originalFrequency;  // 0x2C
    uint8 m_bLooping;            // 0x30 (Bool8)
    uint8 m_bShouldStop;         // 0x31 (Bool8)
    uint8 m_bShouldPlay;         // 0x32 (Bool8)
};
VALIDATE_SIZE(CAEAudioChannel, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CAEAudioChannel, oalSource, 0x8);
VALIDATE_OFFSET(CAEAudioChannel, m_dwTotalBufferBytes, 0x10);
VALIDATE_OFFSET(CAEAudioChannel, m_dwFlags, 0x14);
VALIDATE_OFFSET(CAEAudioChannel, m_dwBufSize, 0x18);
VALIDATE_OFFSET(CAEAudioChannel, m_dwStopTime, 0x1C);
VALIDATE_OFFSET(CAEAudioChannel, m_fVol, 0x20);
VALIDATE_OFFSET(CAEAudioChannel, m_bPaused, 0x24);
VALIDATE_OFFSET(CAEAudioChannel, m_channelID, 0x26);
VALIDATE_OFFSET(CAEAudioChannel, m_frequency, 0x28);
VALIDATE_OFFSET(CAEAudioChannel, m_originalFrequency, 0x2C);
VALIDATE_OFFSET(CAEAudioChannel, m_bLooping, 0x30);
VALIDATE_OFFSET(CAEAudioChannel, m_bShouldStop, 0x31);
VALIDATE_OFFSET(CAEAudioChannel, m_bShouldPlay, 0x32);
#pragma GCC diagnostic pop
