// Host tests for CAEStreamThread. No device, no game
// process. Stubs for already-reversed symbols
// (CAEStreamingChannel) are weak and come first; stubs for
// not-yet-reversed externals (OSWrapper, CAEMP3*,
// CAEAudioChannel, CAEStreamingDecoder, CAEAudioUtility,
// IsRemovedTrack) are strong. No libc/std:: new/delete/
// vtable/typeinfo symbols are stubbed.
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Audio/AEStreamThread.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

struct Stub {
    // CAEStreamingChannel (weak stubs below)
    long chanPlayTime = 111;
    long chanLength = 2222;
    int chanPlayingID = 7;
    int chanActiveID = 8;
    int chanCtorCalls = 0;
    int chanDtorCalls = 0;
    int updatePlayTimeCalls = 0;
    int chanServiceCalls = 0;
    int chanStopCalls = 0;
    int setReadyCalls = 0;
    std::vector<CAEStreamingDecoder*> setNextArgs;
    std::vector<CAEStreamingDecoder*> prepareArgs;
    std::vector<int> prepareFlags;
    std::vector<bool> prepareStopFirst;
    CAEStreamThread* deactivateOnService = nullptr;
    // OSWrapper
    int mutexCreateCalls = 0;
    std::vector<std::string> mutexNames;
    int mutexDeleteCalls = 0;
    int mutexObtainCalls = 0;
    int mutexReleaseCalls = 0;
    void* lastObtain = nullptr;
    void* lastRelease = nullptr;
    int semCreateCalls = 0;
    int semDeleteCalls = 0;
    int semPostCalls = 0;
    int semWaitCalls = 0;
    int threadLaunchCalls = 0;
    uint32 (*threadFunc)(void*) = nullptr;
    void* threadArg = nullptr;
    uint32 threadStack = 0;
    std::string threadName;
    int threadPriority = -1;
    int threadCloseCalls = 0;
    void* lastThreadClose = nullptr;
    int threadWaitCalls = 0;
    std::vector<int> sleepArgs;
    std::vector<uint32> timeSeq;
    std::size_t timeIdx = 0;
    // Track loader / decoder
    int loaderCtorCalls = 0;
    int loaderDtorCalls = 0;
    int loaderInitCalls = 0;
    std::vector<uint32> getDataStreamArgs;
    std::vector<CAEDataStream*> streams;
    int decoderCtorCalls = 0;
    int decoderDtorCalls = 0;
    int lastDecoderDtorID = -999;
    std::vector<int> decoderFailIDs;
    long decoderLengthMs = 1000;
    std::vector<unsigned long> setCursorArgs;
    bool removedTrack = false;
    int removedTrackArg = -999;
};
static Stub g;
static int fakeMutex1, fakeMutex2, fakeSem, fakeThread;

static void ResetStub() {
    for (CAEDataStream* s : g.streams)
        delete s;
    g = Stub();
}

// --- weak stubs: already reversed (CAEStreamingChannel) ---
__attribute__((weak)) CAEStreamingChannel::CAEStreamingChannel(
    uint16 channelID)
    : CAEAudioChannel(channelID, 44100, 16) {
    ++g.chanCtorCalls;
    m_bInitialised = false;
    m_bLoopTrack = false;
    m_isSmallStream = false;
    m_pCurrentStream = nullptr;
    m_pNextStream = nullptr;
}
__attribute__((weak)) CAEStreamingChannel::~CAEStreamingChannel() {
    ++g.chanDtorCalls;
}
__attribute__((weak)) void CAEStreamingChannel::Service() {
    ++g.chanServiceCalls;
    if (g.deactivateOnService)
        g.deactivateOnService->m_bActive = false;
}
__attribute__((weak)) uint8 CAEStreamingChannel::IsSoundPlaying() {
    return 0;
}
__attribute__((weak)) long CAEStreamingChannel::GetPlayTime() {
    return g.chanPlayTime;
}
__attribute__((weak)) long CAEStreamingChannel::GetLength() {
    return g.chanLength;
}
__attribute__((weak)) void CAEStreamingChannel::Play(int16, int8,
                                                     float) {}
__attribute__((weak)) void CAEStreamingChannel::SynchPlayback() {}
__attribute__((weak)) void CAEStreamingChannel::Stop() {
    ++g.chanStopCalls;
}
__attribute__((weak)) void
CAEStreamingChannel::SetFrequencyScalingFactor(float) {}
__attribute__((weak)) long CAEStreamingChannel::UpdatePlayTime() {
    ++g.updatePlayTimeCalls;
    return g.chanPlayTime;
}
__attribute__((weak)) int CAEStreamingChannel::GetActiveTrackID() {
    return g.chanActiveID;
}
__attribute__((weak)) int CAEStreamingChannel::GetPlayingTrackID() {
    return g.chanPlayingID;
}
__attribute__((weak)) void CAEStreamingChannel::SetReady() {
    ++g.setReadyCalls;
}
__attribute__((weak)) int CAEStreamingChannel::SetNextStream(
    CAEStreamingDecoder* decoder) {
    g.setNextArgs.push_back(decoder);
    return 0;
}
__attribute__((weak)) int CAEStreamingChannel::PrepareStream(
    CAEStreamingDecoder* decoder, int8 flags, bool stopFirst) {
    g.prepareArgs.push_back(decoder);
    g.prepareFlags.push_back(flags);
    g.prepareStopFirst.push_back(stopFirst);
    return 0;
}

// --- strong stubs: not reversed yet ---
CAEAudioChannel::CAEAudioChannel(uint16 channelID, uint32 samplesPerSec,
                                 uint16 bitsPerSample)
    : oalSource(nullptr), m_dwTotalBufferBytes(0), m_dwFlags(0),
      m_dwBufSize(0), m_dwStopTime(0), m_fVol(0.0f), m_bPaused(0),
      m_pad25(0), m_channelID(channelID), m_frequency(samplesPerSec),
      m_originalFrequency(samplesPerSec), m_bLooping(0),
      m_bShouldStop(0), m_bShouldPlay(0) {
    (void)bitsPerSample;
}
CAEAudioChannel::~CAEAudioChannel() {}
void CAEAudioChannel::SetFrequencyScalingFactor(float) {}

CAEStreamingDecoder::~CAEStreamingDecoder() {}
void* CAEStreamingDecoder::GetHeader() { return nullptr; }

CAEMP3TrackLoader::CAEMP3TrackLoader() { ++g.loaderCtorCalls; }
CAEMP3TrackLoader::~CAEMP3TrackLoader() { ++g.loaderDtorCalls; }
bool CAEMP3TrackLoader::Initialise() {
    ++g.loaderInitCalls;
    return true;
}
CAEDataStream* CAEMP3TrackLoader::GetDataStream(uint32 trackID) {
    g.getDataStreamArgs.push_back(trackID);
    CAEDataStream* stream = new CAEDataStream();
    std::memset(stream, 0, sizeof(*stream));
    stream->m_ID = static_cast<int>(trackID);
    g.streams.push_back(stream);
    return stream;
}

CAEMP3Decoder::CAEMP3Decoder(CAEDataStream* stream, bool) {
    ++g.decoderCtorCalls;
    m_pStream = stream;
}
CAEMP3Decoder::~CAEMP3Decoder() {
    ++g.decoderDtorCalls;
    if (m_pStream)
        g.lastDecoderDtorID = m_pStream->m_ID;
}
bool CAEMP3Decoder::Initialise() {
    for (int id : g.decoderFailIDs)
        if (m_pStream && m_pStream->m_ID == id)
            return false;
    return true;
}
long CAEMP3Decoder::FillBuffer(void*, unsigned long, int*) { return 0; }
long CAEMP3Decoder::GetStreamLengthMs() { return g.decoderLengthMs; }
long CAEMP3Decoder::GetStreamPlayTimeMs() { return 0; }
void CAEMP3Decoder::SetCursor(unsigned long position) {
    g.setCursorArgs.push_back(position);
}
long CAEMP3Decoder::GetSampleRate() { return 44100; }
int CAEMP3Decoder::GetStreamID() {
    return m_pStream ? m_pStream->m_ID : -1;
}

enum OSThreadPriority { OSTP_LOW = 0, OSTP_NORMAL = 1,
                        OSTP_HIGH = 2, OSTP_MAX = 3 };
OSThreadHandle OS_ThreadLaunch(uint32 (*func)(void*), void* arg,
                               uint32 stackSize, const char* name,
                               int, OSThreadPriority priority) {
    ++g.threadLaunchCalls;
    g.threadFunc = func;
    g.threadArg = arg;
    g.threadStack = stackSize;
    g.threadName = name;
    g.threadPriority = priority;
    return &fakeThread;
}
void OS_ThreadClose(void* thread) {
    ++g.threadCloseCalls;
    g.lastThreadClose = thread;
}
void OS_ThreadWait(void*) { ++g.threadWaitCalls; }
void OS_ThreadSleep(int ms) { g.sleepArgs.push_back(ms); }
OSMutex OS_MutexCreate(const char* name) {
    ++g.mutexCreateCalls;
    g.mutexNames.emplace_back(name);
    return g.mutexCreateCalls == 1 ? &fakeMutex1 : &fakeMutex2;
}
void OS_MutexDelete(void*) { ++g.mutexDeleteCalls; }
void OS_MutexObtain(void* mutex) {
    ++g.mutexObtainCalls;
    g.lastObtain = mutex;
}
void OS_MutexRelease(void* mutex) {
    ++g.mutexReleaseCalls;
    g.lastRelease = mutex;
}
OSSemaphore OS_SemaphoreCreate() {
    ++g.semCreateCalls;
    return &fakeSem;
}
void OS_SemaphoreDelete(void*) { ++g.semDeleteCalls; }
void OS_SemaphorePost(void*) { ++g.semPostCalls; }
void OS_SemaphoreWait(void*) { ++g.semWaitCalls; }

bool IsRemovedTrack(int trackID) {
    g.removedTrackArg = trackID;
    return g.removedTrack;
}

class CAEAudioUtility {
public:
    static uint32 GetCurrentTimeInMilliseconds();
};
uint32 CAEAudioUtility::GetCurrentTimeInMilliseconds() {
    if (g.timeIdx < g.timeSeq.size())
        return g.timeSeq[g.timeIdx++];
    return g.timeSeq.empty() ? 0 : g.timeSeq.back();
}

// --- helpers ---
static CAEStreamThread* MakeThread(CAEStreamingChannel* channel) {
    CAEStreamThread* t = new CAEStreamThread();
    std::memset(static_cast<void*>(t), 0, sizeof(*t));
    t->m_pStreamingChannel = channel;
    t->m_mutex = &fakeMutex1;
    t->m_pauseMutex = &fakeMutex2;
    t->m_sem = &fakeSem;
    t->m_thread = &fakeThread;
    t->m_pTrackLoader = new CAEMP3TrackLoader();
    return t;
}

int main() {
    // Ctor quirk: leaves memory untouched.
    {
        alignas(CAEStreamThread) unsigned char buf[sizeof(CAEStreamThread)];
        std::memset(buf, 0xA5, sizeof(buf));
        CAEStreamThread* t = new (buf) CAEStreamThread();
        CHECK(buf[0] == 0xA5 && buf[sizeof(buf) - 1] == 0xA5);
        t->~CAEStreamThread(); // deletes fake handles via stubs
        CHECK(g.mutexDeleteCalls == 2);
        CHECK(g.semDeleteCalls == 1); // 0xA5.. non-null sem
    }
    ResetStub();
    CAEStreamingChannel* channel = new CAEStreamingChannel(0);
    CHECK(g.chanCtorCalls == 1);

    // Initialise(nullptr): quirk, true + initialised, no OS calls.
    {
        CAEStreamThread* t = MakeThread(nullptr);
        t->m_bActive = true;
        CHECK(t->Initialise(nullptr));
        CHECK(t->m_bInitialised && !t->m_bActive);
        CHECK(g.threadLaunchCalls == 0 && g.semCreateCalls == 0);
        delete t->m_pTrackLoader;
        delete t;
    }
    // Initialise(channel).
    ResetStub();
    {
        CAEStreamThread* t = MakeThread(nullptr);
        delete t->m_pTrackLoader;
        t->m_pTrackLoader = nullptr;
        ResetStub();
        g.chanPlayingID = 7;
        g.chanPlayTime = 111;
        g.chanActiveID = 8;
        g.chanLength = 2222;
        CHECK(t->Initialise(channel));
        CHECK(t->m_playingTrackID == 7 && t->m_playTime == 111);
        CHECK(t->m_activeTrackID == 8 && t->m_trackLengthMs == 2222);
        CHECK(t->m_bInitialised && t->m_bActive);
        CHECK(t->m_pStreamingChannel == channel);
        CHECK(t->m_sem == &fakeSem && t->m_thread == &fakeThread);
        CHECK(g.mutexNames.size() == 2 &&
              g.mutexNames[0] == "StreamMutex" &&
              g.mutexNames[1] == "StreamPauseMutex");
        CHECK(g.threadFunc == &CAEStreamThread::MainLoop);
        CHECK(g.threadArg == t && g.threadStack == 3);
        CHECK(g.threadName == "StreamThread" && g.threadPriority == 1);
        CHECK(g.loaderCtorCalls == 1 && g.loaderInitCalls == 1);
        // Start / Pause / Resume / WaitForExit / Check.
        t->Start();
        CHECK(t->m_bActive && g.semPostCalls == 1);
        t->Pause();
        CHECK(g.lastObtain == &fakeMutex2);
        t->Resume();
        CHECK(g.lastRelease == &fakeMutex2);
        t->WaitForExit();
        CHECK(g.threadWaitCalls == 1);
        t->m_bNeedService = false;
        t->m_bInvalidTrack = true; // Service returns after update
        t->Check();
        CHECK(g.updatePlayTimeCalls == 1 && g.chanServiceCalls == 1);
        // Stop deletes loader once, closes thread, clears state.
        t->Stop();
        CHECK(!t->m_bActive && !t->m_bInitialised);
        CHECK(t->m_thread == nullptr);
        CHECK(g.loaderDtorCalls == 1 && g.threadCloseCalls == 1);
        CHECK(g.lastThreadClose == &fakeThread);
        t->WaitForExit(); // null thread: no wait
        CHECK(g.threadWaitCalls == 1);
        t->Stop(); // not initialised: no second loader delete
        CHECK(g.loaderDtorCalls == 1 && g.threadCloseCalls == 2);
        delete t; // dtor: mutex x2 + sem
        CHECK(g.mutexDeleteCalls == 2 && g.semDeleteCalls == 1);
    }

    // PlayTrack: removed dropped; normal stores + stops at -2.
    ResetStub();
    {
        CAEStreamThread* t = MakeThread(channel);
        g.removedTrack = true;
        t->PlayTrack(42, 43, 500, 1, true, false);
        CHECK(g.removedTrackArg == 42);
        CHECK(!t->m_bNeedService && g.mutexObtainCalls == 0);
        g.removedTrack = false;
        g.chanPlayTime = -2;
        t->PlayTrack(42, 43, 500, 3, true, false);
        CHECK(g.chanStopCalls == 1);
        CHECK(t->m_trackID == 42 && t->m_nextTrackID == 43);
        CHECK(t->m_startOffsetMs == 500 && t->m_trackFlags == 3);
        CHECK(t->m_bUserTrack && !t->m_bUserNextTrack);
        CHECK(t->m_bNeedService && t->IsUserTrack());
        CHECK(g.mutexObtainCalls == 1 && g.mutexReleaseCalls == 1);
        // Getters.
        t->m_trackLengthMs = 999;
        t->m_activeTrackID = 5;
        t->m_playingTrackID = 6;
        CHECK(t->GetTrackLengthMs() == 999);
        CHECK(t->GetActiveTrackID() == 5);
        CHECK(t->GetPlayingTrackID() == 6);
        g.chanPlayTime = 321;
        CHECK(t->GetTrackPlayTime() == 321);
        t->m_bInvalidTrack = true;
        CHECK(t->GetTrackPlayTime() == -8);
        t->m_bInvalidTrack = false;
        t->m_pStreamingChannel = nullptr;
        CHECK(t->GetTrackPlayTime() == -8);
        delete t->m_pTrackLoader;
        delete t;
    }

    // Service, need-service, next=-1, decoder ok: modulo cursor.
    ResetStub();
    {
        CAEStreamThread* t = MakeThread(channel);
        t->PlayTrack(10, -1, 2500, 1, false, false);
        g.decoderLengthMs = 1000;
        t->Service();
        CHECK(!t->m_bNeedService && !t->m_bInvalidTrack);
        CHECK(g.getDataStreamArgs.size() == 1 &&
              g.getDataStreamArgs[0] == 10);
        CHECK(g.setCursorArgs.size() == 1 && g.setCursorArgs[0] == 500);
        CHECK(g.setNextArgs.size() == 2 && g.setNextArgs[0] == nullptr &&
              g.setNextArgs[1] == nullptr);
        CHECK(g.prepareArgs.size() == 1 && g.prepareArgs[0] != nullptr);
        CHECK(g.prepareFlags[0] == 1 && g.prepareStopFirst[0]);
        CHECK(t->m_playingTrackID == g.chanPlayingID);
        CHECK(t->m_activeTrackID == g.chanActiveID);
        delete t->m_pTrackLoader;
        delete t;
    }
    // Service, next ok and playing == track: SetNext + SetReady.
    ResetStub();
    {
        CAEStreamThread* t = MakeThread(channel);
        g.chanPlayingID = 10;
        t->PlayTrack(10, 11, 0, 0, false, true);
        t->Service();
        CHECK(g.getDataStreamArgs.size() == 1 &&
              g.getDataStreamArgs[0] == 11);
        CHECK(g.setNextArgs.size() == 1 && g.setNextArgs[0] != nullptr);
        CHECK(g.setReadyCalls == 1 && g.prepareArgs.empty());
        delete t->m_pTrackLoader;
        delete t;
    }
    // Service, next ok, playing != track, main ok.
    ResetStub();
    {
        CAEStreamThread* t = MakeThread(channel);
        g.chanPlayingID = 99;
        t->PlayTrack(10, 11, 0, 2, false, false);
        t->Service();
        CHECK(g.getDataStreamArgs.size() == 2);
        CHECK(g.setNextArgs.size() == 1 && g.setNextArgs[0] != nullptr);
        CHECK(g.prepareArgs.size() == 1 && g.prepareFlags[0] == 2);
        CHECK(g.setNextArgs[0] != g.prepareArgs[0]);
        delete t->m_pTrackLoader;
        delete t;
    }
    // Service, main fails, next ok: prepare next.
    ResetStub();
    {
        CAEStreamThread* t = MakeThread(channel);
        g.chanPlayingID = 99;
        g.decoderFailIDs = {10};
        t->PlayTrack(10, 11, 0, 0, false, false);
        t->Service();
        CHECK(g.decoderDtorCalls == 1 && g.lastDecoderDtorID == 10);
        CHECK(g.setNextArgs.size() == 1 && g.setNextArgs[0] == nullptr);
        CHECK(g.prepareArgs.size() == 1 && g.prepareArgs[0] != nullptr);
        CHECK(!t->m_bInvalidTrack);
        delete t->m_pTrackLoader;
        delete t;
    }
    // Service, main fails, next=-1: invalid, ids = track.
    ResetStub();
    {
        CAEStreamThread* t = MakeThread(channel);
        g.decoderFailIDs = {10};
        t->PlayTrack(10, -1, 0, 0, false, false);
        t->Service();
        CHECK(t->m_bInvalidTrack);
        CHECK(t->m_activeTrackID == 10 && t->m_playingTrackID == 10);
        CHECK(t->GetTrackPlayTime() == -8);
        CHECK(g.prepareArgs.empty());
        delete t->m_pTrackLoader;
        delete t;
    }
    // Service, next fails (dtor, leaked), main ok.
    ResetStub();
    {
        CAEStreamThread* t = MakeThread(channel);
        g.chanPlayingID = 99;
        g.decoderFailIDs = {11};
        t->PlayTrack(10, 11, 0, 0, false, false);
        t->Service();
        CHECK(g.decoderDtorCalls == 1 && g.lastDecoderDtorID == 11);
        CHECK(g.setNextArgs.size() == 1 && g.setNextArgs[0] == nullptr);
        CHECK(g.prepareArgs.size() == 1);
        delete t->m_pTrackLoader;
        delete t;
    }
    // Service, no need-service: refresh + small-stream stop.
    ResetStub();
    {
        CAEStreamThread* t = MakeThread(channel);
        t->m_bNeedService = false;
        t->m_bUserTrack = false;
        g.chanPlayTime = 5000;
        g.chanLength = 4000;
        channel->m_isSmallStream = true;
        t->Service();
        CHECK(t->m_playTime == 5000 && t->m_trackLengthMs == 4000);
        CHECK(t->m_bShouldStop);
        // Next Service consumes should-stop via channel Stop.
        t->m_bInvalidTrack = true;
        t->Service();
        CHECK(g.chanStopCalls == 1 && !t->m_bShouldStop);
        // Not small: no stop request.
        t->m_bInvalidTrack = false;
        channel->m_isSmallStream = false;
        t->Service();
        CHECK(!t->m_bShouldStop);
        // User track: no stop request even if small.
        channel->m_isSmallStream = true;
        t->m_bUserTrack = true;
        t->Service();
        CHECK(!t->m_bShouldStop);
        // StopTrack sets the flag directly.
        t->StopTrack();
        CHECK(t->m_bShouldStop);
        channel->m_isSmallStream = false;
        delete t->m_pTrackLoader;
        delete t;
    }
    // MainLoop: inactive exits; fast iteration sleeps 5000.
    ResetStub();
    {
        CAEStreamThread* t = MakeThread(channel);
        t->m_bActive = false;
        CHECK(CAEStreamThread::MainLoop(t) == 0);
        CHECK(g.semWaitCalls == 1 && g.chanServiceCalls == 0);
        t->m_bActive = true;
        t->m_bInvalidTrack = true;
        g.deactivateOnService = t;
        g.timeSeq = {100, 103};
        CHECK(CAEStreamThread::MainLoop(t) == 0);
        CHECK(g.chanServiceCalls == 1);
        CHECK(g.sleepArgs.size() == 1 && g.sleepArgs[0] == 5000);
        // Slow iteration: no sleep.
        ResetStub();
        t->m_bActive = true;
        g.deactivateOnService = t;
        g.timeSeq = {100, 200};
        CHECK(CAEStreamThread::MainLoop(t) == 0);
        CHECK(g.sleepArgs.empty());
        delete t->m_pTrackLoader;
        delete t;
    }

    delete channel;
    ResetStub();
    if (failures == 0)
        std::printf("test_ae_stream_thread: OK\n");
    return failures ? 1 : 0;
}
