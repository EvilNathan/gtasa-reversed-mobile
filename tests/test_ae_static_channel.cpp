// Host tests for CAEStaticChannel. No device, no game
// process. Stubs for already-reversed symbols
// (CAEAudioChannel, OALSource, CTimer) are weak so this
// file can later link against the real .cpp files; the
// not-yet-reversed externals (OALBase, CAESmoothFadeThread,
// g_numSoundChannelsUsed, OpenAL) get strong recording
// stubs. No libc/std:: new/delete/vtable/typeinfo symbols
// are stubbed.
#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>

#include "../source/game/Audio/AEStaticChannel.h"
#include "../source/game/Core/Timer.h"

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
    uint32 convertBytesArg = 0;
    uint32 convertMsArg = 0;
    uint32 playbackPosition = 0;
    int sourceCtorCalls = 0;
    int obtainCalls = 0;
    int unqueueCalls = 0;
    int sourcePlayCalls = 0;
    int setDataCalls = 0;
    uint32 setDataSize = 0;
    uint32 setDataFreq = 0;
    uint32 setDataChannels = 0;
    std::vector<uint8> setDataBytes;
    int setBufferCalls = 0;
    OALBuffer* setBufferArg = nullptr;
    int sourceVolumeCalls = 0;
    float sourceVolume = 0.0f;
    float firstSourceVolume = 0.0f;
    int releaseCalls = 0;
    int fadeCalls = 0;
    float fadeVolume = 0.0f;
    int16 fadeTime = 0;
    bool fadeStop = false;
    bool fadeResult = true;
    int alState = 0x1012; // AL_PLAYING
    int alSourceiCalls = 0;
    int alSourceiParam = 0;
    int alSourceiValue = 0;
    int alStopCalls = 0;
};
static Stub g;
static void ResetStub() { g = Stub(); }

// --- CAEAudioChannel stubs (reversed class: weak) ---
// The stub initialises every field deterministically; the
// real ctor leaves several uninitialised (see
// AEAudioChannel.cpp), so tests must not rely on those.
__attribute__((weak)) CAEAudioChannel::CAEAudioChannel(
    uint16 channelID, uint32 samplesPerSec, uint16 bitsPerSample)
    : oalSource(nullptr), m_dwTotalBufferBytes(0), m_dwFlags(0),
      m_dwBufSize(0), m_dwStopTime(0), m_fVol(-100.0f),
      m_bPaused(0), m_pad25(0), m_channelID(channelID),
      m_frequency(samplesPerSec),
      m_originalFrequency(samplesPerSec), m_bLooping(0),
      m_bShouldStop(0), m_bShouldPlay(0) {
    ++g.baseCtorCalls;
    g.baseChannelID = channelID;
    g.baseRate = samplesPerSec;
    g.baseBits = bitsPerSample;
}
__attribute__((weak)) CAEAudioChannel::~CAEAudioChannel() {
    ++g.baseDtorCalls;
}
__attribute__((weak)) void
CAEAudioChannel::SetFrequencyScalingFactor(float) {}
__attribute__((weak)) void CAEAudioChannel::UpdateStatus() {
    ++g.updateStatusCalls;
}
__attribute__((weak)) int16
CAEAudioChannel::ConvertFromBytesToMS(uint32 bytes) {
    g.convertBytesArg = bytes;
    return static_cast<int16>(bytes / 2);
}
__attribute__((weak)) int32
CAEAudioChannel::ConvertFromMsToBytes(uint32 ms) {
    g.convertMsArg = ms;
    return static_cast<int32>(ms * 2);
}
__attribute__((weak)) uint32
CAEAudioChannel::GetCurrentPlaybackPosition() {
    return g.playbackPosition;
}

// --- OALSource stubs (reversed class: weak) ---
__attribute__((weak)) OALSource::OALSource()
    : sourceId(7), type(OST_Static), oalBuffer(nullptr),
      queuedBuffers(), posOffset(0), curVolume(1.0f),
      curState(0), wasStopped(false) {
    ++g.sourceCtorCalls;
}
__attribute__((weak)) OALSource::~OALSource() {}
__attribute__((weak)) void OALSource::ObtainSource() {
    ++g.obtainCalls;
}
__attribute__((weak)) void OALSource::UnqueueBuffers() {
    ++g.unqueueCalls;
}
__attribute__((weak)) void OALSource::Play() {
    ++g.sourcePlayCalls;
}
__attribute__((weak)) void OALSource::SetData(void* data,
                                              uint32 size,
                                              uint32 frequency,
                                              uint32 channels) {
    ++g.setDataCalls;
    g.setDataSize = size;
    g.setDataFreq = frequency;
    g.setDataChannels = channels;
    const uint8* p = static_cast<const uint8*>(data);
    g.setDataBytes.assign(p, p + size);
}
__attribute__((weak)) void OALSource::SetBuffer(
    OALBuffer* buffer) {
    ++g.setBufferCalls;
    g.setBufferArg = buffer;
}
__attribute__((weak)) void OALSource::SetVolume(float volume) {
    if (!g.sourceVolumeCalls)
        g.firstSourceVolume = volume;
    ++g.sourceVolumeCalls;
    g.sourceVolume = volume;
}

// --- CTimer stub (reversed class: weak) ---
__attribute__((weak)) uint32 CTimer::m_snTimeInMilliseconds =
    424242;

// --- OALBase (not reversed yet: strong) ---
OSArray<OALBase*> OALBase::trashCan;
uint32 OALBase::livingCount = 0;
OALBase::~OALBase() = default;
void OALBase::Release() { ++g.releaseCalls; }

// --- CAESmoothFadeThread / globals (not reversed: strong) ---
CAESmoothFadeThread AESmoothFadeThread asm("AESmoothFadeThread");
int g_numSoundChannelsUsed asm("g_numSoundChannelsUsed") = 0;

bool CAESmoothFadeThread::RequestFade(OALSource*, float volume,
                                      int16 time, bool stop) {
    ++g.fadeCalls;
    g.fadeVolume = volume;
    g.fadeTime = time;
    g.fadeStop = stop;
    return g.fadeResult;
}

extern "C" {
void alSourcei(uint32, int param, int value) {
    ++g.alSourceiCalls;
    g.alSourceiParam = param;
    g.alSourceiValue = value;
}
void alGetSourcei(uint32, int param, int* value) {
    if (param == 0x1010)
        *value = g.alState;
}
void alSourceStop(uint32) { ++g.alStopCalls; }
} // extern "C"

// The real ctor leaves m_bNeedFade and the other derived
// members uninitialised; pin them before each use.
static CAEStaticChannel* MakeChannel() {
    CAEStaticChannel* ch = new CAEStaticChannel(3, 22050, 16);
    ch->m_bNeedFade = 0;
    ch->m_dwLoopStart = 0;
    ch->m_dwLoopEnd = 0;
    ch->m_dwLoopSlots = 0;
    ch->m_dwPlayStartTime = 0;
    ch->m_dwPreLoopTime = 0;
    ch->m_plOffset = 0;
    ch->m_dwLoopLength = 0;
    ch->m_preLoopSlots = 0;
    ch->m_pAudioData = nullptr;
    ch->m_soundID = 0;
    ch->m_bHardwareMixing = 0;
    ch->m_bankSlotID = 0;
    return ch;
}

int main() {
    // Ctor forwards to base, clears needData/shouldPlay.
    ResetStub();
    CAEStaticChannel* ch = MakeChannel();
    CHECK(g.baseCtorCalls == 1 && g.baseChannelID == 3 &&
          g.baseRate == 22050 && g.baseBits == 16);
    CHECK(ch->m_bNeedData == 0 && ch->m_bShouldPlay == 0);
    CHECK(ch->oalSource == nullptr);

    // SetAudioData rejects zero size / zero frequency.
    uint8 data[100];
    for (int i = 0; i < 100; ++i)
        data[i] = static_cast<uint8>(i);
    CHECK(ch->SetAudioData(data, 0, 5, 9, -1, 22050) == 0);
    CHECK(ch->SetAudioData(data, 100, 5, 9, -1, 0) == 0);
    CHECK(g.sourceCtorCalls == 0 && g_numSoundChannelsUsed == 0);

    // Non-looping SetAudioData: plain copy, swapped IDs.
    CHECK(ch->SetAudioData(data, 100, 5, 9, -1, 22050) == 1);
    CHECK(ch->m_bLooping == 0 && ch->m_bNeedData == 0);
    CHECK(ch->m_dwBufSize == 100 &&
          ch->m_dwTotalBufferBytes == 100);
    CHECK(ch->m_soundID == 5 && ch->m_bankSlotID == 9);
    CHECK(ch->m_frequency == 22050 &&
          ch->m_originalFrequency == 22050);
    CHECK(ch->m_pAudioData == data);
    CHECK(g.setDataCalls == 1 && g.setDataSize == 100 &&
          g.setDataFreq == 22050 && g.setDataChannels == 1);
    CHECK(g.setDataBytes.size() == 100 &&
          std::memcmp(g.setDataBytes.data(), data, 100) == 0);
    CHECK(g.alSourceiParam == 0x1026 && g.alSourceiValue == 0);
    CHECK(ch->oalSource->posOffset == 0);
    CHECK(ch->m_fVol == -100.0f && g.sourceVolume == -100.0f);
    CHECK(g_numSoundChannelsUsed == 1);

    // Play with startTime 0: no seek; volume 0 pauses.
    ResetStub();
    ch->Play(0, 0, 0.0f);
    CHECK(g.alSourceiCalls == 0 && ch->m_bNeedFade == 0);
    CHECK(ch->m_bPaused == 1 && ch->m_bShouldPlay == 1);

    // Play with startTime: seek, needFade, unpaused.
    ResetStub();
    ch->Play(100, 0, -10.0f);
    CHECK(g.convertMsArg == 100);
    CHECK(g.alSourceiParam == 0x1026 && g.alSourceiValue == 200);
    CHECK(ch->oalSource->posOffset == 200);
    CHECK(ch->m_bNeedFade == 1 && ch->m_bPaused == 0 &&
          ch->m_bShouldPlay == 1);

    // SynchPlayback, fade accepted.
    ResetStub();
    ch->m_fVol = -10.0f;
    ch->SynchPlayback();
    CHECK(g.firstSourceVolume == 0.0f);
    CHECK(g.fadeCalls == 1 && g.fadeVolume == -10.0f &&
          g.fadeTime == -2 && !g.fadeStop);
    CHECK(g.sourceVolumeCalls == 1);
    CHECK(g.alSourceiParam == 0x1007 && g.alSourceiValue == 0);
    CHECK(g.sourcePlayCalls == 1 && ch->m_bShouldPlay == 0);
    CHECK(ch->m_dwPlayStartTime == 424242);
    CHECK(ch->m_bNeedFade == 1); // quirk: not cleared

    // SynchPlayback, fade refused: volume restored.
    ResetStub();
    g.fadeResult = false;
    ch->m_bShouldPlay = 1;
    ch->SynchPlayback();
    CHECK(g.sourceVolumeCalls == 2 && g.sourceVolume == -10.0f);
    CHECK(g.sourcePlayCalls == 1);

    // SynchPlayback while paused: nothing.
    ResetStub();
    ch->m_bShouldPlay = 1;
    ch->m_bPaused = 1;
    ch->SynchPlayback();
    CHECK(g.sourcePlayCalls == 0 && ch->m_bShouldPlay == 1);
    ch->m_bPaused = 0;
    ch->m_bShouldPlay = 0;

    // IsSoundPlaying / GetPlayTime / GetLength.
    ResetStub();
    g.alState = 0x1012;
    ch->oalSource->curState = 0;
    CHECK(ch->IsSoundPlaying() == 1);
    g.playbackPosition = 300;
    CHECK(ch->GetPlayTime() == 150);
    CHECK(ch->GetLength() == 50);
    g.alState = 0x1014;
    ch->oalSource->curState = 0;
    CHECK(ch->IsSoundPlaying() == 0);
    CHECK(ch->GetPlayTime() == -1);
    ch->m_bPaused = 1;
    CHECK(ch->IsSoundPlaying() == 1); // paused counts
    ch->m_bPaused = 0;

    // Service keeps a playing source, frees a stopped one.
    ResetStub();
    g.alState = 0x1012;
    ch->oalSource->curState = 0;
    ch->Service();
    CHECK(g.updateStatusCalls == 1 && ch->oalSource != nullptr);
    g.alState = 0x1014;
    ch->oalSource->curState = 0;
    ch->Service();
    CHECK(ch->oalSource == nullptr && g.releaseCalls == 1);
    CHECK(g_numSoundChannelsUsed == 0);
    CHECK(ch->IsSoundPlaying() == 0);

    // Looping SetAudioData expands into loop slots.
    ResetStub();
    CHECK(ch->SetAudioData(data, 100, 5, 9, 10, 22050) == 1);
    CHECK(ch->m_bLooping == 1 && ch->m_bNeedData == 1);
    CHECK(ch->m_dwLoopStart == 20 && ch->m_dwLoopEnd == 100);
    CHECK(ch->m_dwLoopLength == 80);
    CHECK(ch->m_dwLoopSlots == 301); // 24000/80 + 1
    CHECK(ch->m_dwTotalBufferBytes == 24080);
    CHECK(ch->m_preLoopSlots == 1 && ch->m_plOffset == 24000);
    CHECK(ch->m_dwPreLoopTime == 10);
    CHECK(g.setDataBytes.size() == 24080);
    CHECK(std::memcmp(g.setDataBytes.data(), data + 20, 80) == 0);
    CHECK(std::memcmp(g.setDataBytes.data() + 80, data + 20,
                      80) == 0);
    CHECK(std::memcmp(g.setDataBytes.data() + 24060, data,
                      20) == 0);
    CHECK(g.alSourceiValue == 24060);
    CHECK(ch->oalSource->posOffset == 24060);
    CHECK(g_numSoundChannelsUsed == 1);

    // Play while looping from a loop start: no seek.
    ResetStub();
    ch->Play(100, 0, -10.0f);
    CHECK(g.alSourceiCalls == 0 && ch->m_bNeedFade == 0);
    CHECK(ch->m_bShouldPlay == 1);
    ch->m_bShouldPlay = 0;

    // Stop, fade accepted: released, no direct stop.
    ResetStub();
    g.alState = 0x1012;
    ch->oalSource->curState = 0;
    ch->m_bPaused = 1;
    ch->m_bShouldPlay = 1;
    ch->Stop();
    CHECK(g.fadeCalls == 1 && g.fadeVolume == -100.0f &&
          g.fadeTime == -1 && g.fadeStop);
    CHECK(g.alStopCalls == 0 && g.releaseCalls == 1);
    CHECK(ch->oalSource == nullptr && ch->m_bPaused == 0);
    CHECK(ch->m_bShouldPlay == 1); // quirk: not cleared
    CHECK(g_numSoundChannelsUsed == 0);
    ch->m_bShouldPlay = 0;

    // SetAudioBuffer over a fake OALBuffer (only bufferSize
    // is read; no ctor stub needed).
    ResetStub();
    alignas(OALBuffer) uint8 raw[sizeof(OALBuffer)] = {};
    OALBuffer* buffer = reinterpret_cast<OALBuffer*>(raw);
    buffer->bufferSize = 500;
    CHECK(ch->SetAudioBuffer(buffer, 7, 11, -1, 0) == 0);
    CHECK(ch->SetAudioBuffer(buffer, 7, 11, 25, 11025) == 1);
    CHECK(ch->m_bLooping == 1 && ch->m_dwLoopStart == 50 &&
          ch->m_dwLoopEnd == 500);
    CHECK(ch->m_bNeedData == 0 && ch->m_dwBufSize == 500 &&
          ch->m_dwTotalBufferBytes == 500);
    CHECK(ch->m_soundID == 7 && ch->m_bankSlotID == 11);
    CHECK(ch->m_pAudioData == buffer);
    CHECK(g.setBufferCalls == 1 && g.setBufferArg == buffer);
    CHECK(g.alSourceiValue == 0 && ch->m_fVol == -100.0f);
    CHECK(g_numSoundChannelsUsed == 1);

    // Stop, fade refused on a preloop source: direct stop.
    ResetStub();
    g.fadeResult = false;
    g.alState = 0x1012;
    ch->oalSource->type = OST_Preloop;
    ch->oalSource->curState = 0;
    ch->oalSource->posOffset = 99;
    OALSource* src = ch->oalSource;
    ch->Stop();
    CHECK(g.unqueueCalls == 1 && g.alStopCalls == 1);
    CHECK(src->posOffset == 0 && src->curState == 0x1014 &&
          src->wasStopped);
    CHECK(g.releaseCalls == 1 && ch->oalSource == nullptr);
    CHECK(g_numSoundChannelsUsed == 0);

    // Destructor releases a live source exactly once.
    ResetStub();
    CHECK(ch->SetAudioData(data, 100, 5, 9, -1, 22050) == 1);
    CHECK(g_numSoundChannelsUsed == 1);
    delete ch;
    CHECK(g.releaseCalls == 1 && g.baseDtorCalls == 1);
    CHECK(g_numSoundChannelsUsed == 0);

    if (failures)
        std::printf("%d failures\n", failures);
    else
        std::printf("all ok\n");
    return failures ? 1 : 0;
}
