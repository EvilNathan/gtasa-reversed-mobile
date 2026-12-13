// CAEStreamingChannel — see AEStreamingChannel.h.
// Reimplemented from the arm64 disassembly of the locked
// target build (0x4857AC..0x4869E8). Status: reversed, NOT
// yet verified on device. Quirks of the original are
// preserved and marked as such.

#include "AEStreamingChannel.h"

#include <cstdlib>
#include <cstring>

// --- Externals (original mangled names; not reversed yet) ---

extern CAESmoothFadeThread AESmoothFadeThread
    asm("AESmoothFadeThread"); // 0xBAA3D8
extern bool wasPlaylistPlaying asm("wasPlaylistPlaying"); // 0xBB63E8

class CAEAudioUtility {
public:
    static uint64 GetCurrentTimeInMilliseconds(); // 0x46DE80
};

extern "C" {
void alSourceStop(uint32 source);
void alGetSourcei(uint32 source, int param, int* value);
void alSourcei(uint32 source, int param, int value);
}

// File-static scratch buffer, allocated by the TU static
// initialiser (_GLOBAL__sub_I_AEStreamingChannel.cpp:
// writeBuf = malloc(0x90000)). PrepareStream fills/queues
// from it, NOT from m_ReadBuffer (quirk, TERAMATI).
static void* writeBuf = std::malloc(0x90000);

namespace {

// The stop sequence inlined all over the original TU:
// unqueue streaming buffers, stop, reset playback fields.
void StopSourceNow(OALSource* source) {
    if (source->type == 2)
        source->UnqueueBuffers();
    alSourceStop(source->sourceId);
    source->posOffset = 0;
    source->curState = 0x1014; // AL_STOPPED
    source->wasStopped = true;
}

// RequestFade(source, -100.0f, 0x23, true); on refusal the
// caller stops the source itself, re-reading oalSource.
void FadeOrStop(CAEStreamingChannel* channel) {
    if (!AESmoothFadeThread.RequestFade(channel->oalSource,
                                        -100.0f, 0x23, true))
        StopSourceNow(channel->oalSource);
}

// MP3 frame-sync-looking 16-bit word, as tested by the
// backward/forward scans in FillBuffer.
bool IsSyncWord(uint16 word) {
    const uint32 hi = word & 0xFF00;
    return hi >= 0x800 && hi <= 0xF800 &&
           static_cast<uint32>((word & 0xFF) - 8) < 0xF1;
}

} // namespace

// 0x4857AC. Quirk: m_lPlayTime, m_lLastTimer,
// m_timeLastUpdate, m_isSmallStream and m_ReadBuffer are
// left uninitialised.
CAEStreamingChannel::CAEStreamingChannel(uint16 channelID)
    : CAEAudioChannel(channelID, 48000, 16) {
    m_pReadBuffer = nullptr;
    numBuffered = 0;
    m_bInitialised = false;
    m_bLoopTrack = false;
    m_bNeedSwitch = false;
    m_bSilenced = false;
    m_bNeedToFinish = false;
    m_bEQEnabled = false;
    m_lastSlot = 0;
    m_lastWrittenSlot = 0;
    m_pCurrentStream = nullptr;
    m_pNextStream = nullptr;
    m_trackStatus = -6;
    m_lStreamTime = 0;
    m_lStoppingFrameCount = 0;
    m_fEQScaleFactor = 1.0f;
}

// 0x485838
CAEStreamingChannel::~CAEStreamingChannel() {
    FadeOrStop(this);
    m_trackStatus = -5;
    m_lStoppingFrameCount = 0;
    if (oalSource)
        oalSource->Release();
    oalSource = nullptr;
    delete m_pCurrentStream;
    m_pCurrentStream = nullptr;
    delete m_pNextStream;
    m_pNextStream = nullptr;
}

// 0x485958
long CAEStreamingChannel::GetLength() {
    if (m_pCurrentStream)
        return m_pCurrentStream->GetStreamLengthMs();
    return -1;
}

namespace {

// Shared body of UpdatePlayTime/GetPlayTime (duplicated in
// the original). Only UpdatePlayTime stores the status into
// m_lPlayTime on the not-playing path.
long PlayTime(CAEStreamingChannel* channel, bool storeStatus) {
    if (channel->m_trackStatus == -1 ||
        channel->m_trackStatus == -3) {
        int sampleOffset;
        alGetSourcei(channel->oalSource->sourceId, 0x1026,
                     &sampleOffset); // AL_SAMPLE_OFFSET
        const uint32 bytes = channel->oalSource->posOffset +
                             static_cast<uint32>(sampleOffset);
        // ARM udiv by zero yields 0; keep that instead of UB.
        channel->m_lPlayTime =
            channel->m_frequency
                ? static_cast<long>(
                      (static_cast<uint64>(bytes) * 500) /
                      channel->m_frequency)
                : 0;
        channel->m_timeLastUpdate =
            CAEAudioUtility::GetCurrentTimeInMilliseconds();
        return channel->m_lPlayTime < 0 ? 0
                                        : channel->m_lPlayTime;
    }
    if (storeStatus)
        channel->m_lPlayTime = channel->m_trackStatus;
    return channel->m_trackStatus;
}

} // namespace

// 0x48597C
long CAEStreamingChannel::UpdatePlayTime() {
    return PlayTime(this, true);
}

// 0x485A1C
long CAEStreamingChannel::GetPlayTime() {
    return PlayTime(this, false);
}

// 0x485AAC
int CAEStreamingChannel::GetActiveTrackID() {
    if (m_pCurrentStream)
        return m_pCurrentStream->GetStreamID();
    return -1;
}

// 0x485AD0. Only statuses -5, -4, -2, -1 count as playing.
int CAEStreamingChannel::GetPlayingTrackID() {
    if (m_pCurrentStream &&
        (m_trackStatus == -5 || m_trackStatus == -4 ||
         m_trackStatus == -2 || m_trackStatus == -1))
        return m_pCurrentStream->GetStreamID();
    return -1;
}

// 0x485B18
void CAEStreamingChannel::Stop(bool stop) {
    FadeOrStop(this);
    if (stop) {
        m_trackStatus = -5;
        m_lStoppingFrameCount = 0;
    }
}

// 0x486958 (weak/inline in the original header)
void CAEStreamingChannel::Stop() {
    FadeOrStop(this);
    m_trackStatus = -5;
    m_lStoppingFrameCount = 0;
}

// 0x485BBC. Quirk: returns false on success.
bool CAEStreamingChannel::Initialise() {
    SetOriginalFrequency(22050);
    m_pReadBuffer = m_ReadBuffer;
    m_bLooping = 0;
    OALSource* source = new OALSource();
    oalSource = source;
    source->SetStream();
    return false;
}

// 0x485C0C (empty)
void CAEStreamingChannel::InitialiseSilence() {}

// 0x485C10
int CAEStreamingChannel::PrepareStream(
    CAEStreamingDecoder* decoder, int8 flags, bool stopFirst) {
    if (!decoder || !oalSource)
        return -1;
    if (stopFirst) {
        // Fade/stop only from statuses -4, -3, -1.
        if (m_trackStatus == -4 || m_trackStatus == -3 ||
            m_trackStatus == -1)
            FadeOrStop(this);
        m_trackStatus = -6;
    }
    delete m_pCurrentStream;
    m_pCurrentStream = decoder;
    m_bLoopTrack = flags & 1;
    m_isSmallStream =
        decoder->m_pStream->m_size < 0x24000;
    const unsigned long filled = FillBuffer(writeBuf, 0x24000);
    if (filled != 0x24000)
        std::memset(static_cast<char*>(writeBuf) + filled, 0,
                    static_cast<uint32>(0x24000 - filled));
    m_bNeedToFinish = false;
    OALBuffer* buffer = new OALBuffer(
        writeBuf, 0x24000,
        static_cast<uint32>(decoder->GetSampleRate()), 1);
    oalSource->QueueBuffer(buffer);
    buffer->Release();
    // Keep statuses -7, -3, -1; anything else becomes -2.
    if (m_trackStatus != -7 && m_trackStatus != -3 &&
        m_trackStatus != -1)
        m_trackStatus = -2;
    m_lastSlot = 0;
    numBuffered = 1;
    SetOriginalFrequency(
        static_cast<uint32>(decoder->GetSampleRate()));
    m_bSilenced = false;
    m_bNeedSwitch = false;
    m_bShouldStop = 0;
    oalSource->ObtainSource();
    alSourcei(oalSource->sourceId, 0x1026, 0);
    oalSource->posOffset = 0;
    return 0;
}

// 0x485E58. Dereferences m_pCurrentStream unchecked.
unsigned long CAEStreamingChannel::FillBuffer(
    void* buffer, unsigned long size) {
    int flag = 0; // uninitialised in the original
    unsigned long filled =
        static_cast<unsigned long>(m_pCurrentStream->FillBuffer(
            buffer, size, &flag));
    if (flag == 0)
        goto done;
    if (m_bLoopTrack) {
        while (filled < size) {
            flag = 0;
            m_pCurrentStream->SetCursor(1);
            filled += static_cast<unsigned long>(
                m_pCurrentStream->FillBuffer(
                    static_cast<char*>(buffer) + filled,
                    size - filled, &flag));
            if (flag != 0)
                break;
        }
        goto done;
    }
    if (!m_pNextStream) {
        oalSource->ObtainSource();
        oalSource->curState = 0x1014;
        alGetSourcei(oalSource->sourceId, 0x1010,
                     &oalSource->curState); // AL_SOURCE_STATE
        if (oalSource->curState != 0x1012) // AL_PLAYING
            m_trackStatus = -4;
        goto done;
    }
    if (m_pCurrentStream->GetSampleRate() !=
        m_pNextStream->GetSampleRate()) {
        std::memset(static_cast<char*>(buffer) + filled, 0,
                    size - filled);
        m_bSilenced = true;
        filled = size;
        goto done;
    }
    delete m_pCurrentStream;
    m_pCurrentStream = m_pNextStream;
    m_pNextStream = nullptr;
    // Trim trailing words until one looks like a frame sync.
    while (filled > 1) {
        const uint16 word = *reinterpret_cast<const uint16*>(
            static_cast<const char*>(buffer) + filled - 2);
        if (IsSyncWord(word))
            break;
        filled -= 2;
    }
    {
        const uint32 remaining =
            static_cast<uint32>(size - filled);
        if (remaining < 0x480)
            goto done;
        // Whole 1152-byte frames that fit, via the original
        // magic-number division.
        const uint32 frames = static_cast<uint32>(
            (static_cast<uint64>(remaining) * 0x38E38E39ULL) >>
            40);
        const uint32 amount = (frames + (frames << 3)) << 7;
        const unsigned long nextFilled =
            static_cast<unsigned long>(
                m_pCurrentStream->FillBuffer(
                    static_cast<char*>(buffer) + filled, amount,
                    &flag));
        if (nextFilled == 0)
            goto done;
        // Skip to the first sync-looking word; if there is
        // none the freshly read data is discarded (quirk).
        for (unsigned long i = 0; i < nextFilled; i += 2) {
            const uint16 word =
                *reinterpret_cast<const uint16*>(
                    static_cast<const char*>(buffer) + filled +
                    i);
            if (IsSyncWord(word)) {
                std::memmove(
                    static_cast<char*>(buffer) + filled,
                    static_cast<char*>(buffer) + filled + i,
                    nextFilled - i);
                filled += nextFilled - i;
                break;
            }
        }
    }
done:
    if (m_pCurrentStream)
        m_lStreamTime = m_pCurrentStream->GetStreamPlayTimeMs();
    return filled;
}

// 0x486104. startTime and volume are ignored (quirk: the
// volume used is m_fVol); m_bLoopTrack is not updated from
// status -7.
void CAEStreamingChannel::Play(int16, int8 flags, float) {
    if (!m_pCurrentStream || !oalSource)
        return;
    SetOriginalFrequency(
        static_cast<uint32>(m_pCurrentStream->GetSampleRate()));
    if (m_trackStatus != -7) {
        m_bLoopTrack = flags & 1;
        if (m_trackStatus == -5) {
            AESmoothFadeThread.CancelFade(oalSource);
            StopSourceNow(oalSource);
            m_trackStatus = -6;
        }
    }
    m_trackStatus = -1;
    oalSource->SetVolume(m_fVol);
    oalSource->Play();
}

// 0x4861F8
int CAEStreamingChannel::SetNextStream(
    CAEStreamingDecoder* decoder) {
    delete m_pNextStream;
    m_pNextStream = decoder;
    return 0;
}

// 0x486240
void CAEStreamingChannel::Service() {
    UpdateStatus();
    bool playing = false;
    if (oalSource) {
        oalSource->ObtainSource();
        oalSource->curState = 0x1014;
        alGetSourcei(oalSource->sourceId, 0x1010,
                     &oalSource->curState);
        playing = oalSource->curState == 0x1012;
    }
    if (playing) {
        if (m_trackStatus == -4 || m_trackStatus == -3) {
            // fall through to the -3 check below
        } else if (m_trackStatus == -1) {
            m_trackStatus = -3;
        } else if (m_trackStatus == -5) {
            const long count = m_lStoppingFrameCount;
            m_lStoppingFrameCount = count + 1;
            if (count >= 6)
                StopSourceNow(oalSource);
        } else {
            m_lStoppingFrameCount = 0;
            if (m_trackStatus == -6)
                StopSourceNow(oalSource);
        }
    } else if (m_trackStatus == -5) {
        m_trackStatus = -6;
        return;
    }
    if (m_trackStatus == -3) {
        oalSource->ObtainSource();
        int state = oalSource->curState;
        if (state == 0) {
            oalSource->curState = 0x1014;
            alGetSourcei(oalSource->sourceId, 0x1010,
                         &oalSource->curState);
            state = oalSource->curState;
        }
        if (state != 0x1012)
            m_trackStatus = oalSource->wasStopped ? -7 : -6;
    }
    // Buffer refill only from statuses -7, -4, -3.
    if (m_trackStatus != -7 && m_trackStatus != -4 &&
        m_trackStatus != -3)
        return;
    if (!m_pCurrentStream)
        return;
    if (m_pCurrentStream->GetSampleRate() !=
        static_cast<long>(m_originalFrequency))
        SetOriginalFrequency(static_cast<uint32>(
            m_pCurrentStream->GetSampleRate()));
    int sampleOffset;
    alGetSourcei(oalSource->sourceId, 0x1026, &sampleOffset);
    const uint32 bytes = oalSource->posOffset +
                         static_cast<uint32>(sampleOffset);
    // 0x24000-byte slot index, magic-number division.
    const uint64 slot =
        (static_cast<uint64>(bytes) * 0x38E38E39ULL) >> 47;
    uint8 savedNumBuffered;
    if (numBuffered == 7) {
        savedNumBuffered = 6;
    } else {
        const unsigned long filled =
            FillBuffer(m_pReadBuffer, 0x24000);
        m_lastWrittenSlot = m_lastSlot;
        if (filled != 0x24000)
            std::memset(static_cast<char*>(m_pReadBuffer) +
                            filled,
                        0, 0x24000 - filled);
        OALBuffer* buffer = new OALBuffer(
            m_pReadBuffer, 0x24000,
            static_cast<uint32>(
                m_pCurrentStream->GetSampleRate()),
            1);
        oalSource->QueueBuffer(buffer);
        buffer->Release();
        savedNumBuffered = static_cast<uint8>(numBuffered);
        numBuffered = static_cast<char>(numBuffered + 1);
    }
    if (static_cast<uint8>(m_lastSlot) ==
        static_cast<uint8>(slot))
        return;
    if (m_trackStatus == -4) {
        if (m_bShouldStop) {
            StopSourceNow(oalSource);
            m_trackStatus = -6;
            m_bShouldStop = 0;
            return;
        }
        m_bShouldStop = 1;
        m_lastSlot = static_cast<char>(slot);
        return;
    }
    if (m_bSilenced) {
        m_bNeedSwitch = true;
        m_bSilenced = false;
        m_lastSlot = static_cast<char>(slot);
        return;
    }
    if (m_bNeedSwitch) {
        CAEStreamingDecoder* next = m_pNextStream;
        m_pNextStream = nullptr;
        m_trackStatus = -7;
        FadeOrStop(this);
        PrepareStream(next, 0, false);
        Play(0, 0, 1.0f);
        return;
    }
    if (m_bNeedToFinish) {
        oalSource->ObtainSource();
        oalSource->curState = 0x1014;
        alGetSourcei(oalSource->sourceId, 0x1010,
                     &oalSource->curState);
        if (oalSource->curState == 0x1012)
            return;
        m_trackStatus = -4;
        return;
    }
    // Quirk: restores the pre-increment count (or 6 when the
    // queue was full); on the same-slot early return above
    // the increment stands.
    numBuffered = static_cast<char>(savedNumBuffered);
    m_lastSlot = static_cast<char>(slot);
}

// 0x4866B0 (empty)
void CAEStreamingChannel::SetBassEQ(int8, float) {}

// 0x4866B4
void CAEStreamingChannel::SetReady() {
    if (m_trackStatus == -5) {
        AESmoothFadeThread.CancelFade(oalSource);
        StopSourceNow(oalSource);
        m_trackStatus = -6;
    } else if (m_trackStatus != -6) {
        return;
    }
    if (m_pCurrentStream)
        m_trackStatus = -2;
}

// 0x48675C. Statuses -7, -5, -4, -3, -1 count as playing.
uint8 CAEStreamingChannel::IsSoundPlaying() {
    return (m_trackStatus == -7 || m_trackStatus == -5 ||
            m_trackStatus == -4 || m_trackStatus == -3 ||
            m_trackStatus == -1)
               ? 1
               : 0;
}

// 0x486798
void CAEStreamingChannel::SetFrequencyScalingFactor(
    float factor) {
    if (factor == 0.0f) {
        if (!oalSource || m_trackStatus == -7 ||
            !IsBufferPlaying())
            return;
        if (!AESmoothFadeThread.RequestFade(oalSource, -100.0f,
                                            0x23, true))
            oalSource->Pause();
        m_trackStatus = -7;
        return;
    }
    SetFrequency(static_cast<uint32>(static_cast<int32>(
        static_cast<float>(m_originalFrequency) * factor)));
    if (m_trackStatus != -7)
        return;
    if (oalSource) {
        oalSource->SetVolume(m_fVol);
        const uint8 looping = m_bLooping;
        oalSource->ObtainSource();
        if (oalSource->type != 2)
            alSourcei(oalSource->sourceId, 0x1007,
                      looping ? 1 : 0); // AL_LOOPING
        oalSource->Play();
    }
    wasPlaylistPlaying = false;
    m_trackStatus = -1;
}

// 0x4868B8
void CAEStreamingChannel::Pause() {
    if (!oalSource || !IsBufferPlaying())
        return;
    FadeOrStop(this);
    m_trackStatus = -7;
}

// 0x486954 (empty, weak/inline in the original header)
void CAEStreamingChannel::SynchPlayback() {}
