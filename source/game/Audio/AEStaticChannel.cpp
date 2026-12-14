// CAEStaticChannel -- see AEStaticChannel.h. Reimplemented
// from the arm64 disassembly of the locked target build
// (0x484F34..0x4857AC). Status: reversed, NOT verified on
// device. Quirks of the original are preserved and marked
// as such; deviations are noted where they occur.

#include "AEStaticChannel.h"

#include "../Core/Timer.h" // CTimer::m_snTimeInMilliseconds

#include <cstdlib>
#include <cstring>

// --- Externals (original mangled names; not reversed yet) ---

extern CAESmoothFadeThread AESmoothFadeThread
    asm("AESmoothFadeThread"); // 0xBAA3D8
extern int g_numSoundChannelsUsed
    asm("g_numSoundChannelsUsed"); // 0xBA9638

extern "C" {
void alSourcei(uint32 source, int param, int value);
void alGetSourcei(uint32 source, int param, int* value);
void alSourceStop(uint32 source);
}

namespace {
constexpr int AL_LOOPING = 0x1007;
constexpr int AL_SOURCE_STATE = 0x1010;
constexpr int AL_PLAYING = 0x1012;
constexpr int AL_STOPPED = 0x1014;
constexpr int AL_SAMPLE_OFFSET = 0x1026;

// The state refresh inlined in Service / IsSoundPlaying /
// Stop (same shape as CAEAudioChannel's): obtain the
// source, and only if curState is still 0 read it back from
// OpenAL (pre-seeded with AL_STOPPED in case the read
// fails).
void RefreshState(OALSource* source) {
    source->ObtainSource();
    if (!source->curState) {
        source->curState = AL_STOPPED;
        alGetSourcei(source->sourceId, AL_SOURCE_STATE,
                     &source->curState);
    }
}

// The release sequence inlined everywhere the channel drops
// its source: the used-channel count is decremented first,
// outside OALBase::Release.
void ReleaseSource(OALSource* source) {
    --g_numSoundChannelsUsed;
    source->Release();
}

// arm64 udiv by zero yields 0; mirror that instead of
// trapping on the host (deviation only in that the host
// would otherwise crash where the original does not).
uint32 UDiv(uint32 a, uint32 b) { return b ? a / b : 0; }
} // namespace

// 0x484F34. Quirks: only m_bNeedData and the derived
// m_bShouldPlay are initialised; m_bNeedFade and every
// other derived member are left uninitialised (on top of
// the base ctor's own uninitialised fields).
CAEStaticChannel::CAEStaticChannel(uint16 channelID,
                                   uint32 samplesPerSec,
                                   uint16 bitsPerSample)
    : CAEAudioChannel(channelID, samplesPerSec,
                      bitsPerSample),
      m_bNeedData(0), m_bShouldPlay(0) {}

// 0x484F6C. The base destructor then runs with oalSource
// already null, so its own release does not repeat.
CAEStaticChannel::~CAEStaticChannel() {
    if (oalSource)
        ReleaseSource(oalSource);
    oalSource = nullptr;
}

// 0x48501C. Seeks only when startTime is non-zero and the
// channel is not already looping from a non-zero loop
// start; a seek marks m_bNeedFade so SynchPlayback fades
// the volume in. Quirks: flags is ignored, the seek path
// dereferences oalSource with no null check, and a volume
// of exactly 0 pauses instead of setting the volume (the
// volume itself is applied elsewhere; m_fVol is untouched).
void CAEStaticChannel::Play(int16 startTime, int8 /*flags*/,
                            float volume) {
    uint8 needFade = 0;
    if (startTime && !(m_bLooping && m_dwLoopStart)) {
        const int32 bytes = ConvertFromMsToBytes(
            static_cast<uint32>(
                static_cast<int32>(startTime)));
        oalSource->ObtainSource();
        alSourcei(oalSource->sourceId, AL_SAMPLE_OFFSET,
                  bytes);
        needFade = 1;
        oalSource->posOffset = static_cast<uint32>(bytes);
    }
    m_bNeedFade = needFade;
    m_bPaused = volume == 0.0f ? 1 : 0;
    m_bShouldPlay = 1;
}

// 0x4850C0. Copies the sound into a fresh OpenAL buffer,
// expanding a looped sound into pre-loop + repeated loop
// slots (at least 24000 bytes of loop, TERAMATI) so the
// hardware loop point lands inside the buffer; playback
// then starts at the pre-loop copy near the end. Quirks:
// bankSlotID/soundID are stored swapped (see header), a
// loopOffset of 0 leaves m_dwLoopLength stale, the
// zero-fill past size in the non-loop path can never run
// (m_dwBufSize was just set to size), and neither data nor
// the malloc result is checked.
uint8 CAEStaticChannel::SetAudioData(void* data, uint32 size,
                                     uint16 bankSlotID,
                                     int16 soundID,
                                     int16 loopOffset,
                                     uint16 frequency) {
    if (!size || !frequency)
        return 0;
    if (oalSource)
        ReleaseSource(oalSource);
    oalSource = nullptr;
    m_dwLoopStart = 0;
    m_dwLoopEnd = 0;
    m_bLooping = 0;
    m_bNeedData = 0;
    m_bPaused = 0;
    m_dwLoopSlots = 0;
    m_pAudioData = data;
    m_dwBufSize = size;
    m_soundID = bankSlotID;
    m_bankSlotID = soundID;

    uint32 total = size;
    const uint32 loopStartSamples =
        static_cast<uint16>(loopOffset);
    if (loopStartSamples != 0xFFFF) {
        m_bLooping = 1;
        m_dwLoopStart = loopStartSamples * 2;
        m_dwLoopEnd = size;
        if (loopStartSamples) {
            m_dwLoopLength = size - m_dwLoopStart;
            const uint32 wanted =
                size > 24000 ? size : 24000;
            m_dwLoopSlots =
                UDiv(wanted, m_dwLoopLength) + 1;
            total = m_dwLoopSlots * m_dwLoopLength;
        }
    }
    m_dwTotalBufferBytes = total;
    m_frequency = frequency;
    m_originalFrequency = frequency;

    oalSource = new OALSource();
    uint8* buffer = static_cast<uint8*>(std::malloc(total));
    std::memset(buffer, 0, total);
    ++g_numSoundChannelsUsed;

    uint32 seekOffset;
    uint8 needData;
    if (m_dwLoopStart) {
        seekOffset = total - m_dwLoopStart;
        std::memcpy(buffer + seekOffset, data, m_dwLoopStart);
        m_preLoopSlots = static_cast<uint16>(
            UDiv(m_dwLoopStart, m_dwLoopLength) + 1);
        m_plOffset =
            total - m_dwLoopLength * m_preLoopSlots;
        if (m_dwLoopSlots != m_preLoopSlots) {
            const uint8* loopData =
                static_cast<const uint8*>(data) +
                m_dwLoopStart;
            std::memcpy(buffer, loopData, m_dwLoopLength);
            // Original loop counter is 16-bit and wraps.
            for (uint16 i = 1;
                 m_dwLoopSlots - m_preLoopSlots > i;
                 i = static_cast<uint16>(i + 1))
                std::memcpy(buffer + m_dwLoopLength * i,
                            loopData, m_dwLoopLength);
        }
        m_dwPreLoopTime = static_cast<uint32>(
            static_cast<int16>(
                ConvertFromBytesToMS(m_dwLoopStart)));
        needData = 1;
    } else {
        std::memcpy(buffer, data, size);
        seekOffset = 0;
        if (m_dwBufSize > size)
            std::memset(buffer + size, 0,
                        m_dwBufSize - size);
        needData = 0;
    }

    m_bNeedData = needData;
    oalSource->SetData(buffer, total, frequency, 1);
    oalSource->ObtainSource();
    alSourcei(oalSource->sourceId, AL_SAMPLE_OFFSET,
              static_cast<int32>(seekOffset));
    oalSource->posOffset = seekOffset;
    std::free(buffer);
    m_fVol = -100.0f;
    oalSource->SetVolume(-100.0f);
    return 1;
}

// 0x485360. Same setup as SetAudioData but the sound
// already lives in an OALBuffer, so no copy/expansion:
// m_bNeedData stays 0 and the pre-loop members stay stale.
// Quirks: buffer is dereferenced with no null check, and
// bankSlotID/soundID are stored swapped (see header).
uint8 CAEStaticChannel::SetAudioBuffer(OALBuffer* buffer,
                                       uint16 bankSlotID,
                                       int16 soundID,
                                       int16 loopOffset,
                                       uint16 frequency) {
    if (!frequency)
        return 0;
    if (oalSource)
        ReleaseSource(oalSource);
    oalSource = nullptr;
    m_dwLoopStart = 0;
    m_dwLoopEnd = 0;
    m_bLooping = 0;
    m_bNeedData = 0;
    m_bPaused = 0;
    m_dwLoopSlots = 0;
    m_pAudioData = buffer;
    const uint32 size = buffer->bufferSize;
    m_soundID = bankSlotID;
    m_dwBufSize = size;
    m_bankSlotID = soundID;

    const uint32 loopStartSamples =
        static_cast<uint16>(loopOffset);
    if (loopStartSamples != 0xFFFF) {
        m_bLooping = 1;
        m_dwLoopStart = loopStartSamples * 2;
        m_dwLoopEnd = size;
    }
    m_dwTotalBufferBytes = size;
    m_frequency = frequency;
    m_originalFrequency = frequency;

    oalSource = new OALSource();
    ++g_numSoundChannelsUsed;
    oalSource->SetBuffer(buffer);
    oalSource->ObtainSource();
    alSourcei(oalSource->sourceId, AL_SAMPLE_OFFSET, 0);
    oalSource->posOffset = 0;
    m_fVol = -100.0f;
    oalSource->SetVolume(-100.0f);
    return 1;
}

// 0x485494. Starts playback queued by Play: fades in from
// silence after a seek (m_bNeedFade; time -2, INFERENSI:
// fade-step count as in CAEAudioChannel::SetVolume),
// re-applies AL_LOOPING except for preloop sources, and
// stamps m_dwPlayStartTime. Quirk: m_bNeedFade is not
// cleared, so a later SynchPlayback fades again.
void CAEStaticChannel::SynchPlayback() {
    if (!oalSource || !m_bShouldPlay || m_bPaused)
        return;
    if (m_bNeedFade) {
        oalSource->SetVolume(0.0f);
        if (!AESmoothFadeThread.RequestFade(oalSource, m_fVol,
                                            -2, false))
            oalSource->SetVolume(m_fVol);
    }
    oalSource->ObtainSource();
    if (oalSource->type != OST_Preloop)
        alSourcei(oalSource->sourceId, AL_LOOPING,
                  m_bLooping ? 1 : 0);
    oalSource->Play();
    m_bShouldPlay = 0;
    m_dwPlayStartTime = CTimer::m_snTimeInMilliseconds;
}

// 0x485558. Frees the source once it is no longer playing.
// Quirk: a queued-but-not-started sound (m_bShouldPlay)
// whose source is not yet playing is freed here too.
void CAEStaticChannel::Service() {
    if (!oalSource)
        return;
    UpdateStatus();
    if (m_bPaused)
        return;
    RefreshState(oalSource);
    if (oalSource->curState != AL_PLAYING) {
        ReleaseSource(oalSource);
        oalSource = nullptr;
    }
}

// 0x4855EC. Paused or queued counts as playing.
uint8 CAEStaticChannel::IsSoundPlaying() {
    if (!oalSource)
        return 0;
    if (m_bPaused || m_bShouldPlay)
        return 1;
    RefreshState(oalSource);
    return oalSource->curState == AL_PLAYING ? 1 : 0;
}

// 0x485664. Virtual IsSoundPlaying dispatch, TERAMATI
// (vtable +0x18). Result truncated to int16.
long CAEStaticChannel::GetPlayTime() {
    if (!IsSoundPlaying())
        return -1;
    return static_cast<int16>(ConvertFromBytesToMS(
        GetCurrentPlaybackPosition()));
}

// 0x4856B4. Result truncated to int16; m_dwBufSize is
// whatever the last SetAudioData/SetAudioBuffer left (or
// uninitialised before either).
long CAEStaticChannel::GetLength() {
    return static_cast<int16>(
        ConvertFromBytesToMS(m_dwBufSize));
}

// 0x4856D0. Fades a playing source out (time -1, stop);
// on refusal stops it directly. The source is released
// either way. Quirks: m_bShouldPlay and m_bNeedFade are
// not cleared.
void CAEStaticChannel::Stop() {
    if (oalSource) {
        RefreshState(oalSource);
        if (oalSource->curState == AL_PLAYING &&
            !AESmoothFadeThread.RequestFade(oalSource,
                                            -100.0f, -1,
                                            true)) {
            if (oalSource->type == OST_Preloop)
                oalSource->UnqueueBuffers();
            alSourceStop(oalSource->sourceId);
            oalSource->posOffset = 0;
            oalSource->curState = AL_STOPPED;
            oalSource->wasStopped = true;
        }
        ReleaseSource(oalSource);
        oalSource = nullptr;
    }
    m_bPaused = 0;
}
