// CAEAudioChannel -- see AEAudioChannel.h. Reimplemented
// from the arm64 disassembly of the locked target build
// (0x46BCB8..0x46C204). Status: reversed, NOT verified on
// device. Quirks of the original are preserved and marked
// as such; deviations are noted where they occur.

#include "AEAudioChannel.h"

#include "../Core/Vector.h"

#include <cmath>

// --- Externals (original mangled names; not reversed yet) ---

extern CAESmoothFadeThread AESmoothFadeThread
    asm("AESmoothFadeThread"); // 0xBAA3D8
extern int g_numSoundChannelsUsed
    asm("g_numSoundChannelsUsed"); // 0xBA9638
extern void* trashMutex asm("trashMutex"); // 0x8BE390

// Both are 4-byte no-op stubs in the locked build.
void OS_MutexObtain(void* mutex);  // 0x31B5A0
void OS_MutexRelease(void* mutex); // 0x31B5B4

class CAEAudioUtility {
public:
    // Return types INFERENSI from the callers here (the
    // results are returned as Int16 / Int32 unchanged).
    static int16 ConvertFromBytesToMS(uint32 bytes,
                                      uint32 samplesPerSec,
                                      uint16 bitsPerSample); // 0x46DE98
    static int32 ConvertFromMSToBytes(uint32 ms,
                                      uint32 samplesPerSec,
                                      uint16 bitsPerSample); // 0x46DEC0
};

extern "C" {
void alSourcei(uint32 source, int param, int value);
void alSourcef(uint32 source, int param, float value);
void alSource3f(uint32 source, int param, float v1, float v2,
                float v3);
void alGetSourcei(uint32 source, int param, int* value);
void alSourceStop(uint32 source);
}

namespace {
constexpr int AL_POSITION = 0x1004;
constexpr int AL_PITCH = 0x1003;
constexpr int AL_LOOPING = 0x1007;
constexpr int AL_SOURCE_STATE = 0x1010;
constexpr int AL_PLAYING = 0x1012;
constexpr int AL_STOPPED = 0x1014;
constexpr int AL_SAMPLE_OFFSET = 0x1026;

// The state refresh inlined in SetVolume / IsBufferPlaying /
// SetFrequencyScalingFactor: obtain the source, and only if
// curState is still 0 read it back from OpenAL (pre-seeded
// with AL_STOPPED in case the read fails).
void RefreshState(OALSource* source) {
    source->ObtainSource();
    if (!source->curState) {
        source->curState = AL_STOPPED;
        alGetSourcei(source->sourceId, AL_SOURCE_STATE,
                     &source->curState);
    }
}
} // namespace

// 0x46BCB8. Only the base (C2) ctor exists in the locked
// build; clang arm64 likewise emits only C2 for this
// abstract class (host g++ also emits a C1 alias).
// Quirks: bitsPerSample is ignored, and m_dwTotalBufferBytes,
// m_dwBufSize, m_dwStopTime and m_bShouldPlay are left
// uninitialised.
CAEAudioChannel::CAEAudioChannel(uint16 channelID,
                                 uint32 samplesPerSec,
                                 uint16 /*bitsPerSample*/)
    : oalSource(nullptr), m_dwFlags(0), m_fVol(-100.0f),
      m_bPaused(0), m_channelID(channelID),
      m_frequency(samplesPerSec),
      m_originalFrequency(samplesPerSec), m_bLooping(0),
      m_bShouldStop(0) {}

// 0x46BCE8. The deleting dtor (D0) in the locked build is a
// bare brk #1 trap (abstract class, never deleted through
// the base); ours is a real deleting destructor (deviation).
// The refcount drop below is OALBase::Release inlined, but
// with g_numSoundChannelsUsed decremented first, outside
// the trash mutex.
CAEAudioChannel::~CAEAudioChannel() {
    if (oalSource) {
        --g_numSoundChannelsUsed;
        if (--oalSource->refCount == 0) {
            OS_MutexObtain(trashMutex);
            OALBase::trashCan.Add(oalSource);
            OS_MutexRelease(trashMutex);
        }
        oalSource = nullptr;
    }
}

// 0x46BDF8. A jump of more than 60 dB while playing is
// handed to the smooth-fade thread (time -2 when getting
// louder, -1 when getting quieter, INFERENSI: fade-step
// counts); if it refuses, or for any smaller change, the
// volume is set immediately. Quirk: m_fVol is updated at
// once even when a fade was accepted.
void CAEAudioChannel::SetVolume(float volume) {
    if (!oalSource || m_fVol == volume)
        return;
    RefreshState(oalSource);
    if (oalSource->curState == AL_PLAYING &&
        std::fabs(volume - m_fVol) > 60.0f &&
        AESmoothFadeThread.RequestFade(
            oalSource, volume, m_fVol < volume ? -2 : -1,
            false)) {
        m_fVol = volume;
        return;
    }
    AESmoothFadeThread.SetBufferVolume(oalSource, volume);
    m_fVol = volume;
}

// 0x46BED0.
uint8 CAEAudioChannel::IsBufferPlaying() {
    if (!oalSource)
        return 0;
    RefreshState(oalSource);
    return oalSource->curState == AL_PLAYING;
}

// 0x46BF30. No null check on position.
void CAEAudioChannel::SetPosition(CVector* position) {
    if (!oalSource)
        return;
    oalSource->ObtainSource();
    alSource3f(oalSource->sourceId, AL_POSITION, position->x,
               position->y, position->z);
}

// 0x46BF78.
float CAEAudioChannel::GetVolume() { return m_fVol; }

// 0x46BF80. Quirk: the sample offset is read into an
// uninitialised local, so a failed alGetSourcei returns
// garbage added to posOffset.
uint32 CAEAudioChannel::GetCurrentPlaybackPosition() {
    if (!oalSource)
        return 0;
    int32 offset;
    alGetSourcei(oalSource->sourceId, AL_SAMPLE_OFFSET,
                 &offset);
    return oalSource->posOffset + static_cast<uint32>(offset);
}

// 0x46BFC4. Always 16-bit samples (the literal 1 is the
// utility's bitsPerSample argument as passed, TERAMATI;
// its meaning there is INFERENSI).
int16 CAEAudioChannel::ConvertFromBytesToMS(uint32 bytes) {
    return CAEAudioUtility::ConvertFromBytesToMS(
        bytes, m_originalFrequency, 1);
}

// 0x46BFE8.
int32 CAEAudioChannel::ConvertFromMsToBytes(uint32 ms) {
    return CAEAudioUtility::ConvertFromMSToBytes(
        ms, m_originalFrequency, 1);
}

// 0x46BFFC. A zero factor pauses: fade to -100 dB (time -1,
// stop) if playing, stopping the source directly on
// refusal; m_bPaused is set either way. A non-zero factor
// retunes the pitch and, if paused, restarts playback
// (re-applying AL_LOOPING except for preloop sources).
// Deviation: when paused with no oalSource and an unchanged
// frequency, the original stores an indeterminate byte into
// m_bPaused (a callee-saved register it never set on that
// path, TERAMATI); we store 0, the value on every other
// resume path.
void CAEAudioChannel::SetFrequencyScalingFactor(float factor) {
    if (factor == 0.0f) {
        if (oalSource && !m_bPaused) {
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
        }
        m_bPaused = 1;
        return;
    }
    // fcvtzu in the original: truncates and saturates.
    const float scaled =
        static_cast<float>(m_originalFrequency) * factor;
    const uint32 frequency =
        scaled <= 0.0f ? 0
        : scaled >= 4294967296.0f
            ? 0xFFFFFFFFu
            : static_cast<uint32>(scaled);
    if (m_frequency != frequency) {
        m_frequency = frequency;
        if (oalSource) {
            const float pitch =
                static_cast<float>(frequency) /
                static_cast<float>(m_originalFrequency);
            oalSource->ObtainSource();
            alSourcef(oalSource->sourceId, AL_PITCH, pitch);
        }
    }
    if (m_bPaused) {
        if (oalSource) {
            const uint8 looping = m_bLooping;
            oalSource->ObtainSource();
            if (oalSource->type != OST_Preloop)
                alSourcei(oalSource->sourceId, AL_LOOPING,
                          looping ? 1 : 0);
            oalSource->Play();
        }
        m_bPaused = 0;
    }
}

// 0x46C17C.
void CAEAudioChannel::SetFrequency(uint32 frequency) {
    if (m_frequency == frequency)
        return;
    m_frequency = frequency;
    if (!oalSource)
        return;
    const float pitch = static_cast<float>(frequency) /
                        static_cast<float>(m_originalFrequency);
    oalSource->ObtainSource();
    alSourcef(oalSource->sourceId, AL_PITCH, pitch);
}

// 0x46C1E8. Quirk: no pitch update reaches OpenAL, and
// m_frequency only follows when it differed from the new
// original frequency (so a scaled frequency is silently
// reset to unscaled).
void CAEAudioChannel::SetOriginalFrequency(uint32 frequency) {
    if (m_frequency != frequency)
        m_frequency = frequency;
    m_originalFrequency = frequency;
}

// 0x46C200. Empty in the original.
void CAEAudioChannel::UpdateStatus() {}
