// Host tests for CAEAudioChannel. No device, no game
// process. Stubs for already-reversed symbols (OALSource)
// are weak so this file can later link against the real
// OALSource.cpp; the not-yet-reversed externals
// (CAESmoothFadeThread, CAEAudioUtility, OpenAL, OS mutexes)
// get strong recording stubs. No libc/std:: new/delete/
// vtable/typeinfo symbols are stubbed.
#include <cstddef>
#include <cstdio>

#include "../source/game/Audio/AEAudioChannel.h"
#include "../source/game/Core/Vector.h"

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
    int obtainCalls = 0;
    int unqueueCalls = 0;
    int playCalls = 0;
    int fadeCalls = 0;
    float fadeVolume = 0.0f;
    int16 fadeTime = 0;
    bool fadeStop = false;
    bool fadeResult = true;
    int setBufferVolumeCalls = 0;
    float setBufferVolume = 0.0f;
    int alState = 0x1012; // AL_PLAYING
    int sampleOffset = 0;
    int alGetCalls = 0;
    int alSourceiCalls = 0;
    int alSourceiParam = 0;
    int alSourceiValue = 0;
    int alSourcefCalls = 0;
    int alSourcefParam = 0;
    float alSourcefValue = 0.0f;
    int alSource3fCalls = 0;
    float alPos[3] = {0.0f, 0.0f, 0.0f};
    int alStopCalls = 0;
    int mutexObtainCalls = 0;
    int mutexReleaseCalls = 0;
    uint32 utilBytes = 0;
    uint32 utilRate = 0;
    uint16 utilBits = 0;
};
static Stub g;

// --- OALSource stubs (reversed class: weak) ---
__attribute__((weak)) OALSource::OALSource()
    : sourceId(7), type(OST_Static), oalBuffer(nullptr),
      queuedBuffers(), posOffset(0), curVolume(1.0f),
      curState(0), wasStopped(false) {}
__attribute__((weak)) OALSource::~OALSource() {}
__attribute__((weak)) void OALSource::ObtainSource() {
    ++g.obtainCalls;
}
__attribute__((weak)) void OALSource::UnqueueBuffers() {
    ++g.unqueueCalls;
}
__attribute__((weak)) void OALSource::Play() { ++g.playCalls; }

// --- OALBase (not reversed yet: strong) ---
OSArray<OALBase*> OALBase::trashCan;
uint32 OALBase::livingCount = 0;
OALBase::~OALBase() = default;

// --- CAESmoothFadeThread stubs (not reversed: strong) ---
CAESmoothFadeThread AESmoothFadeThread;
bool CAESmoothFadeThread::RequestFade(OALSource*, float volume,
                                      int16 time, bool stop) {
    ++g.fadeCalls;
    g.fadeVolume = volume;
    g.fadeTime = time;
    g.fadeStop = stop;
    return g.fadeResult;
}
void CAESmoothFadeThread::SetBufferVolume(OALSource*,
                                          float volume) {
    ++g.setBufferVolumeCalls;
    g.setBufferVolume = volume;
}

// --- CAEAudioUtility stubs (not reversed: strong) ---
class CAEAudioUtility {
public:
    static int16 ConvertFromBytesToMS(uint32 bytes,
                                      uint32 samplesPerSec,
                                      uint16 bitsPerSample);
    static int32 ConvertFromMSToBytes(uint32 ms,
                                      uint32 samplesPerSec,
                                      uint16 bitsPerSample);
};
int16 CAEAudioUtility::ConvertFromBytesToMS(uint32 bytes,
                                            uint32 samplesPerSec,
                                            uint16 bitsPerSample) {
    g.utilBytes = bytes;
    g.utilRate = samplesPerSec;
    g.utilBits = bitsPerSample;
    return 1234;
}
int32 CAEAudioUtility::ConvertFromMSToBytes(uint32 ms,
                                            uint32 samplesPerSec,
                                            uint16 bitsPerSample) {
    g.utilBytes = ms;
    g.utilRate = samplesPerSec;
    g.utilBits = bitsPerSample;
    return 5678;
}

// --- OpenAL / OS stubs (not reversed: strong) ---
extern "C" {
void alSourcei(uint32, int param, int value) {
    ++g.alSourceiCalls;
    g.alSourceiParam = param;
    g.alSourceiValue = value;
}
void alSourcef(uint32, int param, float value) {
    ++g.alSourcefCalls;
    g.alSourcefParam = param;
    g.alSourcefValue = value;
}
void alSource3f(uint32, int, float v1, float v2, float v3) {
    ++g.alSource3fCalls;
    g.alPos[0] = v1;
    g.alPos[1] = v2;
    g.alPos[2] = v3;
}
void alGetSourcei(uint32, int param, int* value) {
    ++g.alGetCalls;
    *value = param == 0x1026 ? g.sampleOffset : g.alState;
}
void alSourceStop(uint32) { ++g.alStopCalls; }
}

int g_numSoundChannelsUsed asm("g_numSoundChannelsUsed") = 0;
void* trashMutex asm("trashMutex") = nullptr;
void OS_MutexObtain(void*) { ++g.mutexObtainCalls; }
void OS_MutexRelease(void*) { ++g.mutexReleaseCalls; }

// Concrete channel; the first derived member must pack at
// 0x33, right after the base's last byte.
struct TestChannel : CAEAudioChannel {
    bool derivedFlag;
    TestChannel(uint16 id, uint32 rate, uint16 bits)
        : CAEAudioChannel(id, rate, bits), derivedFlag(false) {}
    void Service() override {}
    uint8 IsSoundPlaying() override { return 0; }
    long GetPlayTime() override { return 0; }
    long GetLength() override { return 0; }
    void Play(int16, int8, float) override {}
    void SynchPlayback() override {}
    void Stop() override {}
};

int main() {
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
    CHECK(offsetof(TestChannel, derivedFlag) == 0x33);
#pragma GCC diagnostic pop

    // The original ctor leaves m_dwTotalBufferBytes,
    // m_dwBufSize, m_dwStopTime and m_bShouldPlay
    // uninitialised (TERAMATI); the fixture sets them
    // explicitly instead of reading indeterminate values.
    TestChannel* ch = new TestChannel(5, 44100, 16);
    ch->m_dwTotalBufferBytes = 0;
    ch->m_dwBufSize = 0;
    ch->m_dwStopTime = 0;
    ch->m_bShouldPlay = 0;
    CHECK(ch->oalSource == nullptr);
    CHECK(ch->m_dwFlags == 0);
    CHECK(ch->m_fVol == -100.0f);
    CHECK(ch->m_bPaused == 0);
    CHECK(ch->m_channelID == 5);
    CHECK(ch->m_frequency == 44100);
    CHECK(ch->m_originalFrequency == 44100);
    CHECK(ch->m_bLooping == 0);
    CHECK(ch->m_bShouldStop == 0);
    CHECK(ch->GetVolume() == -100.0f);
    ch->SetFlags(0x1234);
    CHECK(ch->GetFlags() == 0x1234);
    ch->UpdateStatus(); // empty, must not crash

    // No source: most entry points are no-ops.
    g = Stub();
    ch->SetVolume(0.0f);
    CHECK(g.setBufferVolumeCalls == 0 && g.fadeCalls == 0);
    CHECK(ch->m_fVol == -100.0f);
    CHECK(ch->IsBufferPlaying() == 0);
    CVector pos(1.0f, 2.0f, 3.0f);
    ch->SetPosition(&pos);
    CHECK(g.alSource3fCalls == 0);
    CHECK(ch->GetCurrentPlaybackPosition() == 0);
    ch->SetFrequency(22050);
    CHECK(ch->m_frequency == 22050 && g.alSourcefCalls == 0);
    ch->SetFrequency(44100);

    // Conversions forward (value, originalFrequency, 1).
    CHECK(ch->ConvertFromBytesToMS(88200) == 1234);
    CHECK(g.utilBytes == 88200 && g.utilRate == 44100 &&
          g.utilBits == 1);
    CHECK(ch->ConvertFromMsToBytes(1000) == 5678);
    CHECK(g.utilBytes == 1000 && g.utilRate == 44100 &&
          g.utilBits == 1);

    OALSource src;
    src.curState = 0x1012; // AL_PLAYING, no refresh read
    ch->oalSource = &src;

    // SetVolume: same value is a no-op.
    g = Stub();
    ch->SetVolume(-100.0f);
    CHECK(g.obtainCalls == 0 && g.setBufferVolumeCalls == 0);

    // Small jump while playing: immediate set.
    ch->SetVolume(-50.0f);
    CHECK(g.fadeCalls == 0 && g.setBufferVolumeCalls == 1);
    CHECK(g.setBufferVolume == -50.0f && ch->m_fVol == -50.0f);

    // Jump > 60 dB louder while playing: fade, time -2,
    // m_fVol updated at once, no immediate set.
    g = Stub();
    g.fadeResult = true;
    ch->SetVolume(20.0f);
    CHECK(g.fadeCalls == 1 && g.fadeVolume == 20.0f &&
          g.fadeTime == -2 && !g.fadeStop);
    CHECK(g.setBufferVolumeCalls == 0 && ch->m_fVol == 20.0f);

    // Jump > 60 dB quieter, fade refused: immediate set.
    g = Stub();
    g.fadeResult = false;
    ch->SetVolume(-50.0f);
    CHECK(g.fadeCalls == 1 && g.fadeTime == -1);
    CHECK(g.setBufferVolumeCalls == 1 && ch->m_fVol == -50.0f);

    // Exactly 60 dB is not a fade (strict >).
    g = Stub();
    ch->SetVolume(10.0f);
    CHECK(g.fadeCalls == 0 && g.setBufferVolumeCalls == 1);

    // Not playing: no fade even for a big jump. curState 0
    // forces the refresh read.
    g = Stub();
    g.alState = 0x1014; // AL_STOPPED
    src.curState = 0;
    ch->SetVolume(-100.0f);
    CHECK(g.alGetCalls == 1 && src.curState == 0x1014);
    CHECK(g.fadeCalls == 0 && g.setBufferVolumeCalls == 1);

    // IsBufferPlaying via refresh and via cached state.
    g = Stub();
    g.alState = 0x1012;
    src.curState = 0;
    CHECK(ch->IsBufferPlaying() == 1);
    CHECK(g.alGetCalls == 1);
    src.curState = 0x1014;
    CHECK(ch->IsBufferPlaying() == 0);
    CHECK(g.alGetCalls == 1); // cached, no second read

    // SetPosition forwards the vector.
    g = Stub();
    ch->SetPosition(&pos);
    CHECK(g.alSource3fCalls == 1 && g.alPos[0] == 1.0f &&
          g.alPos[1] == 2.0f && g.alPos[2] == 3.0f);

    // Playback position = posOffset + sample offset.
    g = Stub();
    g.sampleOffset = 100;
    src.posOffset = 1000;
    CHECK(ch->GetCurrentPlaybackPosition() == 1100);

    // SetFrequency: pitch = frequency / originalFrequency.
    g = Stub();
    ch->SetFrequency(44100); // unchanged: no-op
    CHECK(g.alSourcefCalls == 0);
    ch->SetFrequency(22050);
    CHECK(ch->m_frequency == 22050);
    CHECK(g.alSourcefCalls == 1 && g.alSourcefParam == 0x1003 &&
          g.alSourcefValue == 0.5f);

    // SetOriginalFrequency resets a scaled m_frequency and
    // never touches OpenAL.
    g = Stub();
    ch->SetOriginalFrequency(48000);
    CHECK(ch->m_frequency == 48000 &&
          ch->m_originalFrequency == 48000);
    CHECK(g.alSourcefCalls == 0);
    ch->SetOriginalFrequency(48000); // already equal
    CHECK(ch->m_frequency == 48000);

    // Scaling factor: retune + pitch.
    g = Stub();
    ch->SetFrequencyScalingFactor(0.5f);
    CHECK(ch->m_frequency == 24000);
    CHECK(g.alSourcefCalls == 1 && g.alSourcefValue == 0.5f);
    CHECK(ch->m_bPaused == 0 && g.playCalls == 0);
    // Negative factor saturates to frequency 0 (fcvtzu).
    ch->SetFrequencyScalingFactor(-1.0f);
    CHECK(ch->m_frequency == 0);
    ch->SetFrequencyScalingFactor(1.0f);
    CHECK(ch->m_frequency == 48000);

    // Zero factor while playing, fade accepted: paused, no
    // direct stop.
    g = Stub();
    g.fadeResult = true;
    src.curState = 0x1012;
    ch->SetFrequencyScalingFactor(0.0f);
    CHECK(g.fadeCalls == 1 && g.fadeVolume == -100.0f &&
          g.fadeTime == -1 && g.fadeStop);
    CHECK(g.alStopCalls == 0 && ch->m_bPaused == 1);

    // Zero factor again while paused: no fade, stays paused.
    g = Stub();
    ch->SetFrequencyScalingFactor(0.0f);
    CHECK(g.fadeCalls == 0 && ch->m_bPaused == 1);

    // Resume: looping re-applied (static source), Play,
    // unpaused.
    g = Stub();
    ch->m_bLooping = 1;
    src.type = OST_Static;
    ch->SetFrequencyScalingFactor(1.0f);
    CHECK(g.alSourceiCalls == 1 && g.alSourceiParam == 0x1007 &&
          g.alSourceiValue == 1);
    CHECK(g.playCalls == 1 && ch->m_bPaused == 0);

    // Zero factor, fade refused, preloop source: unqueue,
    // stop, reset playback fields.
    g = Stub();
    g.fadeResult = false;
    src.type = OST_Preloop;
    src.curState = 0x1012;
    src.posOffset = 999;
    src.wasStopped = false;
    ch->SetFrequencyScalingFactor(0.0f);
    CHECK(g.unqueueCalls == 1 && g.alStopCalls == 1);
    CHECK(src.posOffset == 0 && src.curState == 0x1014 &&
          src.wasStopped);
    CHECK(ch->m_bPaused == 1);

    // Resume of a preloop source skips AL_LOOPING.
    g = Stub();
    ch->SetFrequencyScalingFactor(1.0f);
    CHECK(g.alSourceiCalls == 0 && g.playCalls == 1);
    CHECK(ch->m_bPaused == 0);

    // Zero factor with no source still pauses; resume with
    // no source unpauses (see deviation note in the .cpp).
    ch->oalSource = nullptr;
    ch->SetFrequencyScalingFactor(0.0f);
    CHECK(ch->m_bPaused == 1);
    ch->SetFrequencyScalingFactor(1.0f);
    CHECK(ch->m_bPaused == 0);

    // Destructor: refcount drop, trash can, counter.
    OALSource* heapSrc = new OALSource();
    heapSrc->refCount = 2;
    ch->oalSource = heapSrc;
    g_numSoundChannelsUsed = 3;
    g = Stub();
    ch->~TestChannel();
    CHECK(g_numSoundChannelsUsed == 2);
    CHECK(heapSrc->refCount == 1);
    CHECK(OALBase::trashCan.numEntries == 0);
    CHECK(g.mutexObtainCalls == 0);

    // refCount 1 -> trashed under the mutex.
    g = Stub();
    TestChannel* ch2 = new TestChannel(6, 22050, 8);
    ch2->m_bShouldPlay = 0;
    ch2->oalSource = heapSrc;
    delete ch2;
    CHECK(g_numSoundChannelsUsed == 1);
    CHECK(heapSrc->refCount == 0);
    CHECK(OALBase::trashCan.numEntries == 1);
    CHECK(OALBase::trashCan.dataPtr[0] == heapSrc);
    CHECK(g.mutexObtainCalls == 1 && g.mutexReleaseCalls == 1);
    delete heapSrc;

    if (failures == 0)
        std::printf("test_ae_audio_channel: OK\n");
    return failures ? 1 : 0;
}
