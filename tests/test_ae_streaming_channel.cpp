// Host tests for CAEStreamingChannel. No device, no game
// process. None of the externals (CAEAudioChannel, OAL*,
// CAESmoothFadeThread, CAEAudioUtility) are reversed yet, so
// their recording stubs below are strong; no libc/std::
// new/delete/vtable/typeinfo symbols are stubbed.
#include <cstdio>
#include <cstring>
#include <utility>
#include <vector>

#include "../source/game/Audio/AEStreamingChannel.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// --- Stub state ---
struct Stub {
    int baseCtorCalls = 0;
    uint16 baseChannelID = 0;
    uint32 baseRate = 0;
    uint16 baseBits = 0;
    int baseDtorCalls = 0;
    int updateStatusCalls = 0;
    uint8 bufferPlaying = 1;
    int setFrequencyCalls = 0;
    uint32 lastFrequency = 0;
    int setOriginalCalls = 0;
    uint32 lastOriginal = 0;
    int sourceCtorCalls = 0;
    int setStreamCalls = 0;
    int unqueueCalls = 0;
    int obtainCalls = 0;
    int queueCalls = 0;
    int sourceVolumeCalls = 0;
    float sourceVolume = 0.0f;
    int sourcePlayCalls = 0;
    int sourcePauseCalls = 0;
    int bufferCtorCalls = 0;
    void* bufferData = nullptr;
    uint32 bufferSize = 0;
    uint32 bufferFreq = 0;
    uint32 bufferChannels = 0;
    int releaseCalls = 0;
    int fadeCalls = 0;
    float fadeVolume = 0.0f;
    int16 fadeTime = 0;
    bool fadeStop = false;
    bool fadeResult = true;
    int cancelFadeCalls = 0;
    int alStopCalls = 0;
    uint32 alStopSource = 0;
    int alState = 0x1012; // AL_PLAYING
    int sampleOffset = 0;
    int alSourceiCalls = 0;
    int alSourceiParam = 0;
    int alSourceiValue = 0;
    uint64 nowMs = 12345;
    int decoderDtorCalls = 0;
    int lastDeletedDecoder = -1;
};
static Stub g;

static void ResetStub() {
    const int decoderDtors = g.decoderDtorCalls;
    g = Stub();
    g.decoderDtorCalls = decoderDtors;
}

// --- CAEAudioChannel stubs ---
CAEAudioChannel::CAEAudioChannel(uint16 channelID,
                                 uint32 samplesPerSec,
                                 uint16 bitsPerSample)
    : oalSource(nullptr), m_dwTotalBufferBytes(0), m_dwFlags(0),
      m_dwBufSize(0), m_dwStopTime(0), m_fVol(0.5f),
      m_bPaused(0), m_pad25(0), m_channelID(channelID),
      m_frequency(samplesPerSec),
      m_originalFrequency(samplesPerSec), m_bLooping(0),
      m_bShouldStop(0), m_bShouldPlay(0) {
    ++g.baseCtorCalls;
    g.baseChannelID = channelID;
    g.baseRate = samplesPerSec;
    g.baseBits = bitsPerSample;
}
CAEAudioChannel::~CAEAudioChannel() { ++g.baseDtorCalls; }
void CAEAudioChannel::SetFrequencyScalingFactor(float) {}
void CAEAudioChannel::UpdateStatus() { ++g.updateStatusCalls; }
uint8 CAEAudioChannel::IsBufferPlaying() {
    return g.bufferPlaying;
}
void CAEAudioChannel::SetFrequency(uint32 frequency) {
    ++g.setFrequencyCalls;
    g.lastFrequency = frequency;
    m_frequency = frequency;
}
void CAEAudioChannel::SetOriginalFrequency(uint32 frequency) {
    ++g.setOriginalCalls;
    g.lastOriginal = frequency;
    m_originalFrequency = frequency;
}

// --- OAL stubs ---
OALBase::~OALBase() = default;
void OALBase::Release() { ++g.releaseCalls; }

OALSource::OALSource()
    : sourceId(7), type(0), posOffset(0), curVolume(0.0f),
      curState(0), wasStopped(false) {
    refCount = 1;
    ++g.sourceCtorCalls;
}
void OALSource::UnqueueBuffers() { ++g.unqueueCalls; }
void OALSource::ObtainSource() { ++g.obtainCalls; }
void OALSource::SetStream() { ++g.setStreamCalls; }
void OALSource::QueueBuffer(OALBuffer*) { ++g.queueCalls; }
void OALSource::SetVolume(float volume) {
    ++g.sourceVolumeCalls;
    g.sourceVolume = volume;
}
void OALSource::Play() { ++g.sourcePlayCalls; }
void OALSource::Pause() { ++g.sourcePauseCalls; }

OALBuffer::OALBuffer(void* data, uint32 size, uint32 frequency,
                     uint32 channels) {
    refCount = 1;
    ++g.bufferCtorCalls;
    g.bufferData = data;
    g.bufferSize = size;
    g.bufferFreq = frequency;
    g.bufferChannels = channels;
}

// --- Smooth fade / utility / OpenAL stubs ---
CAESmoothFadeThread AESmoothFadeThread asm("AESmoothFadeThread");
bool wasPlaylistPlaying asm("wasPlaylistPlaying") = true;

bool CAESmoothFadeThread::RequestFade(OALSource*, float volume,
                                      int16 time, bool stop) {
    ++g.fadeCalls;
    g.fadeVolume = volume;
    g.fadeTime = time;
    g.fadeStop = stop;
    return g.fadeResult;
}
void CAESmoothFadeThread::CancelFade(OALSource*) {
    ++g.cancelFadeCalls;
}

class CAEAudioUtility {
public:
    static uint64 GetCurrentTimeInMilliseconds();
};
uint64 CAEAudioUtility::GetCurrentTimeInMilliseconds() {
    return g.nowMs;
}

extern "C" {
void alSourceStop(uint32 source) {
    ++g.alStopCalls;
    g.alStopSource = source;
}
void alGetSourcei(uint32, int param, int* value) {
    if (param == 0x1010)
        *value = g.alState;
    else if (param == 0x1026)
        *value = g.sampleOffset;
}
void alSourcei(uint32, int param, int value) {
    ++g.alSourceiCalls;
    g.alSourceiParam = param;
    g.alSourceiValue = value;
}
} // extern "C"

// --- Decoder stub ---
CAEStreamingDecoder::~CAEStreamingDecoder() = default;
void* CAEStreamingDecoder::GetHeader() { return nullptr; }

struct TestDecoder : CAEStreamingDecoder {
    int id;
    long sampleRate = 44100;
    int streamID = 42;
    long lengthMs = 60000;
    long playTimeMs = 777;
    long fillReturn = 0;
    int fillFlag = 0;
    uint8 fillByte = 0x11;
    const uint8* fillData = nullptr;
    unsigned long fillDataSize = 0;
    std::vector<std::pair<long, int>> fillSeq;
    unsigned long fillSeqPos = 0;
    int fillCalls = 0;
    unsigned long lastFillSize = 0;
    int cursorCalls = 0;
    unsigned long lastCursor = 0;
    CAEDataStream stream{};

    explicit TestDecoder(int decoderID) : id(decoderID) {
        m_pStream = &stream;
        stream.m_size = 1000;
    }
    ~TestDecoder() override {
        ++g.decoderDtorCalls;
        g.lastDeletedDecoder = id;
    }
    bool Initialise() override { return true; }
    long FillBuffer(void* buffer, unsigned long size,
                    int* flag) override {
        ++fillCalls;
        lastFillSize = size;
        long ret = fillReturn;
        int f = fillFlag;
        if (fillSeqPos < fillSeq.size()) {
            ret = fillSeq[fillSeqPos].first;
            f = fillSeq[fillSeqPos].second;
            ++fillSeqPos;
        }
        *flag = f;
        unsigned long n = ret > 0
                              ? static_cast<unsigned long>(ret)
                              : 0;
        if (n > size)
            n = size;
        if (fillData) {
            unsigned long m = fillDataSize < n ? fillDataSize : n;
            std::memcpy(buffer, fillData, m);
            if (n > m)
                std::memset(static_cast<char*>(buffer) + m,
                            fillByte, n - m);
        } else if (n) {
            std::memset(buffer, fillByte, n);
        }
        return ret;
    }
    long GetStreamLengthMs() override { return lengthMs; }
    long GetStreamPlayTimeMs() override { return playTimeMs; }
    void SetCursor(unsigned long position) override {
        ++cursorCalls;
        lastCursor = position;
    }
    long GetSampleRate() override { return sampleRate; }
    int GetStreamID() override { return streamID; }
};

static CAEStreamingChannel* MakeChannel() {
    CAEStreamingChannel* ch = new CAEStreamingChannel(3);
    ch->Initialise();
    return ch;
}

int main() {
    // Ctor + Initialise (returns false: quirk).
    ResetStub();
    CAEStreamingChannel* ch = new CAEStreamingChannel(3);
    CHECK(g.baseCtorCalls == 1 && g.baseChannelID == 3 &&
          g.baseRate == 48000 && g.baseBits == 16);
    CHECK(ch->m_trackStatus == -6);
    CHECK(ch->m_fEQScaleFactor == 1.0f);
    CHECK(ch->m_pCurrentStream == nullptr &&
          ch->m_pNextStream == nullptr);
    CHECK(ch->numBuffered == 0 && !ch->m_bLoopTrack);
    CHECK(ch->Initialise() == false);
    CHECK(g.lastOriginal == 22050);
    CHECK(ch->m_pReadBuffer == ch->m_ReadBuffer);
    CHECK(ch->oalSource != nullptr && g.setStreamCalls == 1);
    ch->InitialiseSilence();
    ch->SynchPlayback();
    ch->SetBassEQ(1, 2.0f);

    // Length / track IDs / IsSoundPlaying table.
    CHECK(ch->GetLength() == -1);
    CHECK(ch->GetActiveTrackID() == -1);
    CHECK(ch->GetPlayingTrackID() == -1);
    TestDecoder* dec = new TestDecoder(1);
    ch->m_pCurrentStream = dec;
    CHECK(ch->GetLength() == 60000);
    CHECK(ch->GetActiveTrackID() == 42);
    const struct {
        int status;
        int playingID;
        int soundPlaying;
    } table[] = {{-7, -1, 1}, {-6, -1, 0}, {-5, 42, 1},
                 {-4, 42, 1}, {-3, -1, 1}, {-2, 42, 0},
                 {-1, 42, 1}, {0, -1, 0},  {1, -1, 0}};
    for (const auto& row : table) {
        ch->m_trackStatus = row.status;
        CHECK(ch->GetPlayingTrackID() == row.playingID);
        CHECK(ch->IsSoundPlaying() == row.soundPlaying);
    }

    // Play time from sample offset.
    ch->m_trackStatus = -1;
    ch->m_frequency = 48000;
    ch->oalSource->posOffset = 48000;
    g.sampleOffset = 48000;
    CHECK(ch->UpdatePlayTime() == 1000);
    CHECK(ch->m_lPlayTime == 1000);
    CHECK(ch->m_timeLastUpdate == 12345);
    ch->m_trackStatus = -2;
    ch->m_lPlayTime = 99;
    CHECK(ch->GetPlayTime() == -2);
    CHECK(ch->m_lPlayTime == 99); // Get does not store
    CHECK(ch->UpdatePlayTime() == -2);
    CHECK(ch->m_lPlayTime == -2); // Update stores

    // PrepareStream: small stream, full fill.
    ResetStub();
    dec->fillReturn = 0x24000;
    dec->fillFlag = 0;
    dec->stream.m_size = 1000;
    ch->m_trackStatus = -6;
    ch->oalSource->posOffset = 55;
    TestDecoder* dec2 = new TestDecoder(2);
    dec2->fillReturn = 0x24000;
    CHECK(ch->PrepareStream(dec2, 1, false) == 0);
    CHECK(g.lastDeletedDecoder == 1);
    CHECK(ch->m_pCurrentStream == dec2);
    CHECK(ch->m_bLoopTrack && ch->m_isSmallStream);
    CHECK(ch->m_trackStatus == -2);
    CHECK(ch->numBuffered == 1 && ch->m_lastSlot == 0);
    CHECK(g.bufferSize == 0x24000 && g.bufferFreq == 44100 &&
          g.bufferChannels == 1 && g.queueCalls == 1);
    CHECK(g.alSourceiParam == 0x1026 && g.alSourceiValue == 0);
    CHECK(ch->oalSource->posOffset == 0);
    CHECK(ch->PrepareStream(nullptr, 0, false) == -1);
    // stopFirst from status -1 with fade refused stops source.
    g.fadeResult = false;
    ch->oalSource->type = 2;
    ch->m_trackStatus = -1;
    TestDecoder* dec3 = new TestDecoder(3);
    dec3->fillReturn = 0x24000;
    dec3->stream.m_size = 0x30000;
    CHECK(ch->PrepareStream(dec3, 0, true) == 0);
    CHECK(g.fadeCalls == 1 && g.fadeVolume == -100.0f &&
          g.fadeTime == 0x23 && g.fadeStop);
    CHECK(g.unqueueCalls == 1 && g.alStopCalls == 1 &&
          g.alStopSource == 7);
    CHECK(ch->oalSource->curState == 0x1014 &&
          ch->oalSource->wasStopped);
    CHECK(!ch->m_isSmallStream && !ch->m_bLoopTrack);
    delete ch;

    // FillBuffer looping.
    ResetStub();
    ch = MakeChannel();
    dec = new TestDecoder(4);
    dec->fillSeq = {{100, 1}, {150, 0}};
    ch->m_pCurrentStream = dec;
    ch->m_bLoopTrack = true;
    static char buf[0x10000];
    CHECK(ch->FillBuffer(buf, 250) == 250);
    CHECK(dec->cursorCalls == 1 && dec->lastCursor == 1);
    CHECK(ch->m_lStreamTime == 777);

    // FillBuffer switch to next stream (same rate): trim to
    // sync word, skip to next sync word.
    ResetStub();
    static uint8 curData[0x800];
    std::memset(curData, 0x00, sizeof(curData)); // non-sync
    curData[0x7FC] = 0x08; // word 0xF008 at 0x7FC
    curData[0x7FD] = 0xF0;
    curData[0x7FE] = 0x00;
    curData[0x7FF] = 0x00;
    dec->fillSeq.clear();
    dec->fillSeqPos = 0;
    dec->fillReturn = 0x800;
    dec->fillFlag = 1;
    dec->fillData = curData;
    dec->fillDataSize = sizeof(curData);
    TestDecoder* next = new TestDecoder(5);
    static uint8 nextData[100];
    std::memset(nextData, 0x00, sizeof(nextData)); // non-sync
    nextData[4] = 0x08;
    nextData[5] = 0xF0;
    next->fillReturn = 100;
    next->fillFlag = 0;
    next->fillData = nextData;
    next->fillDataSize = sizeof(nextData);
    ch->m_bLoopTrack = false;
    ch->m_pNextStream = next;
    const unsigned long filled = ch->FillBuffer(buf, 0x1000);
    CHECK(filled == 0x7FE + 96);
    CHECK(static_cast<uint8>(buf[0x7FE]) == 0x08);
    CHECK(ch->m_pCurrentStream == next);
    CHECK(ch->m_pNextStream == nullptr);
    CHECK(g.lastDeletedDecoder == 4);
    CHECK(next->lastFillSize == 1152); // whole frames only

    // FillBuffer switch with different rate: silence rest.
    TestDecoder* next2 = new TestDecoder(6);
    next2->sampleRate = 22050;
    next->fillReturn = 10;
    next->fillFlag = 1;
    next->fillData = nullptr;
    ch->m_pNextStream = next2;
    std::memset(buf, 0x55, 0x100);
    CHECK(ch->FillBuffer(buf, 0x100) == 0x100);
    CHECK(ch->m_bSilenced);
    CHECK(buf[10] == 0 && buf[0xFF] == 0);
    CHECK(ch->m_pCurrentStream == next); // not switched
    delete next2;
    ch->m_pNextStream = nullptr;

    // FillBuffer with no next stream: status -4 unless the
    // source is still playing.
    ch->m_bSilenced = false;
    ch->m_trackStatus = -3;
    g.alState = 0x1014;
    next->fillReturn = 10;
    next->fillFlag = 1;
    CHECK(ch->FillBuffer(buf, 0x100) == 10);
    CHECK(ch->m_trackStatus == -4);
    ch->m_trackStatus = -3;
    g.alState = 0x1012;
    CHECK(ch->FillBuffer(buf, 0x100) == 10);
    CHECK(ch->m_trackStatus == -3);

    // Play from status -5 and -7.
    ResetStub();
    ch->m_trackStatus = -5;
    ch->oalSource->type = 0;
    ch->Play(0, 1, 0.25f);
    CHECK(g.cancelFadeCalls == 1 && g.alStopCalls == 1);
    CHECK(ch->m_bLoopTrack && ch->m_trackStatus == -1);
    CHECK(g.sourceVolume == 0.5f); // m_fVol, not the argument
    CHECK(g.sourcePlayCalls == 1);
    ch->m_trackStatus = -7;
    ch->m_bLoopTrack = true;
    ch->Play(0, 0, 1.0f);
    CHECK(ch->m_bLoopTrack); // untouched from -7
    CHECK(ch->m_trackStatus == -1);

    // Stop / Pause / SetReady.
    ResetStub();
    g.fadeResult = true;
    ch->m_trackStatus = -1;
    ch->m_lStoppingFrameCount = 9;
    ch->Stop(false);
    CHECK(g.fadeCalls == 1 && ch->m_trackStatus == -1);
    ch->Stop(true);
    CHECK(ch->m_trackStatus == -5 &&
          ch->m_lStoppingFrameCount == 0);
    ch->Stop();
    CHECK(ch->m_trackStatus == -5);
    g.bufferPlaying = 1;
    g.fadeResult = false;
    ch->Pause();
    CHECK(g.sourcePauseCalls == 0); // stop sequence, not Pause
    CHECK(ch->m_trackStatus == -7);
    g.bufferPlaying = 0;
    ch->m_trackStatus = -1;
    ch->Pause();
    CHECK(ch->m_trackStatus == -1); // not playing: no-op
    ch->m_trackStatus = -5;
    ch->SetReady();
    CHECK(g.cancelFadeCalls == 1);
    CHECK(ch->m_trackStatus == -2); // current stream present
    ch->m_trackStatus = -1;
    ch->SetReady();
    CHECK(ch->m_trackStatus == -1);
    ch->m_trackStatus = -6;
    ch->SetReady();
    CHECK(ch->m_trackStatus == -2);

    // SetFrequencyScalingFactor zero / resume.
    ResetStub();
    ch->m_trackStatus = -1;
    g.bufferPlaying = 1;
    g.fadeResult = false;
    ch->SetFrequencyScalingFactor(0.0f);
    CHECK(g.sourcePauseCalls == 1);
    CHECK(ch->m_trackStatus == -7);
    ch->m_originalFrequency = 44100;
    ch->m_bLooping = 1;
    ch->oalSource->type = 0;
    wasPlaylistPlaying = true;
    ch->SetFrequencyScalingFactor(0.5f);
    CHECK(g.lastFrequency == 22050);
    CHECK(g.alSourceiParam == 0x1007 && g.alSourceiValue == 1);
    CHECK(g.sourcePlayCalls == 1);
    CHECK(!wasPlaylistPlaying);
    CHECK(ch->m_trackStatus == -1);
    ch->SetFrequencyScalingFactor(2.0f);
    CHECK(g.lastFrequency == 88200);
    CHECK(g.sourcePlayCalls == 1); // not -7: no resume

    // SetNextStream deletes the old one.
    TestDecoder* n1 = new TestDecoder(7);
    TestDecoder* n2 = new TestDecoder(8);
    CHECK(ch->SetNextStream(n1) == 0);
    CHECK(ch->SetNextStream(n2) == 0);
    CHECK(g.lastDeletedDecoder == 7);
    CHECK(ch->m_pNextStream == n2);
    delete ch; // dtor deletes current (5) and next (8)
    CHECK(g.lastDeletedDecoder == 8);
    CHECK(g.releaseCalls >= 1);

    // Service refill, slot change, silenced -> need switch.
    ResetStub();
    ch = MakeChannel();
    dec = new TestDecoder(9);
    dec->fillReturn = 0x24000;
    dec->fillFlag = 0;
    ch->m_pCurrentStream = dec;
    ch->m_originalFrequency = 44100;
    ch->m_trackStatus = -1;
    ch->numBuffered = 1;
    ch->m_lastSlot = 0;
    g.alState = 0x1012;
    g.sampleOffset = 0;
    ch->oalSource->posOffset = 0;
    ch->Service();
    CHECK(g.updateStatusCalls == 1);
    CHECK(ch->m_trackStatus == -3); // -1 -> -3 while playing
    CHECK(g.queueCalls == 1);
    CHECK(ch->numBuffered == 2); // same slot: stays incremented
    CHECK(ch->m_lastWrittenSlot == 0);
    ch->oalSource->posOffset = 0x24000; // slot 1
    ch->m_bSilenced = true;
    ch->Service();
    CHECK(ch->m_lastSlot == 1);
    CHECK(ch->m_bNeedSwitch && !ch->m_bSilenced);
    // Need switch: prepare next stream and play it.
    TestDecoder* decNext = new TestDecoder(10);
    decNext->fillReturn = 0x24000;
    ch->m_pNextStream = decNext;
    ch->oalSource->posOffset = 0x48000; // slot 2
    g.fadeResult = true;
    ch->Service();
    CHECK(ch->m_pCurrentStream == decNext);
    CHECK(ch->m_trackStatus == -1); // Play() ran
    CHECK(g.lastDeletedDecoder == 9);
    // Not playing from status -5 -> -6, no refill.
    ch->m_trackStatus = -5;
    g.alState = 0x1014;
    const int queues = g.queueCalls;
    ch->Service();
    CHECK(ch->m_trackStatus == -6);
    CHECK(g.queueCalls == queues);
    // Playing from -5: stopping counter, stop at >= 6.
    g.alState = 0x1012;
    ch->m_trackStatus = -5;
    ch->m_lStoppingFrameCount = 6;
    ch->oalSource->type = 0;
    const int stops = g.alStopCalls;
    ch->Service();
    CHECK(ch->m_lStoppingFrameCount == 7);
    CHECK(g.alStopCalls == stops + 1);
    delete ch;

    if (failures == 0)
        std::printf("test_ae_streaming_channel: OK\n");
    return failures ? 1 : 0;
}
