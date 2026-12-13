// CAEStreamThread — see AEStreamThread.h. Reimplemented
// from the arm64 disassembly of the locked target build
// (0x486A54..0x4870F8). Status: reversed, NOT verified on
// device. Quirks of the original are preserved and marked.

#include "AEStreamThread.h"

// --- Externals (original mangled names; not reversed yet) ---

// DWARF OS_BASE/OS/OSThread.h:14.
enum OSThreadPriority { OSTP_LOW = 0, OSTP_NORMAL = 1,
                        OSTP_HIGH = 2, OSTP_MAX = 3 };

OSThreadHandle OS_ThreadLaunch(uint32 (*func)(void*), void* arg,
                               uint32 stackSize, const char* name,
                               int a, OSThreadPriority priority); // 0x321B78
void OS_ThreadClose(void* thread);   // 0x321E6C
void OS_ThreadWait(void* thread);    // 0x321E58
void OS_ThreadSleep(int ms);         // 0x31FE08
OSMutex OS_MutexCreate(const char* name); // 0x31B4C0
void OS_MutexDelete(void* mutex);    // 0x31B550
void OS_MutexObtain(void* mutex);    // 0x31B5A0
void OS_MutexRelease(void* mutex);   // 0x31B5B4
OSSemaphore OS_SemaphoreCreate();    // 0x321EC0
void OS_SemaphoreDelete(void* sem);  // 0x321EF8
void OS_SemaphorePost(void* sem);    // 0x321EFC
void OS_SemaphoreWait(void* sem);    // 0x321F00

bool IsRemovedTrack(int trackID); // 0x47B0EC (AERadioTrackManager.cpp)

class CAEAudioUtility {
public:
    // Return truncated to 32 bits in the original (w0);
    // AEStreamingChannel.cpp declares it uint64 — dedupe
    // when integrating.
    static uint32 GetCurrentTimeInMilliseconds(); // 0x46DE80
};

namespace {

// The status refresh duplicated in Service (both paths).
void RefreshTrackStatus(CAEStreamThread* self) {
    CAEStreamingChannel* channel = self->m_pStreamingChannel;
    self->m_playingTrackID = channel->GetPlayingTrackID();
    self->m_playTime = static_cast<int>(channel->GetPlayTime());
    self->m_activeTrackID = channel->GetActiveTrackID();
    self->m_trackLengthMs = static_cast<int>(channel->GetLength());
}

// new CAEMP3Decoder(loader->GetDataStream(id), false), then
// Initialise; on failure only the destructor runs — the
// allocation is leaked (quirk, TERAMATI: no operator delete).
CAEMP3Decoder* MakeDecoder(CAEStreamThread* self, uint32 trackID) {
    CAEMP3Decoder* decoder = new CAEMP3Decoder(
        self->m_pTrackLoader->GetDataStream(trackID), false);
    if (!decoder->Initialise()) {
        decoder->~CAEMP3Decoder();
        return nullptr;
    }
    return decoder;
}

} // namespace

// 0x486A54. Quirk: nothing is initialised.
CAEStreamThread::CAEStreamThread() {}

// 0x486A58. Quirk: thread handle and track loader are not
// released here; only the mutexes and (if set) semaphore.
CAEStreamThread::~CAEStreamThread() {
    OS_MutexDelete(m_mutex);
    OS_MutexDelete(m_pauseMutex);
    if (m_sem)
        OS_SemaphoreDelete(m_sem);
}

// 0x486A98. Quirk: a null channel still sets m_bInitialised
// and returns true, creating nothing. m_pStreamingChannel
// is stored only after the thread is launched.
bool CAEStreamThread::Initialise(CAEStreamingChannel* streamingChannel) {
    m_bNeedService = false;
    m_bInvalidTrack = false;
    m_bInitialised = true;
    m_bActive = false;
    m_bShouldStop = false;
    if (!streamingChannel)
        return true;
    m_playingTrackID = streamingChannel->GetPlayingTrackID();
    m_playTime = static_cast<int>(streamingChannel->GetPlayTime());
    m_activeTrackID = streamingChannel->GetActiveTrackID();
    m_trackLengthMs = static_cast<int>(streamingChannel->GetLength());
    m_bActive = true;
    m_sem = OS_SemaphoreCreate();
    m_mutex = OS_MutexCreate("StreamMutex");
    m_pauseMutex = OS_MutexCreate("StreamPauseMutex");
    m_thread = OS_ThreadLaunch(&CAEStreamThread::MainLoop, this, 3,
                               "StreamThread", 0, OSTP_NORMAL);
    m_pStreamingChannel = streamingChannel;
    m_pTrackLoader = new CAEMP3TrackLoader;
    m_pTrackLoader->Initialise();
    return m_bInitialised;
}

// 0x486B9C. First iteration skips the pause mutex. Quirk:
// a fast iteration (<= 4 ms) sleeps 5000 (units as passed
// to OS_ThreadSleep), a slow one loops immediately.
uint32 CAEStreamThread::MainLoop(void* arg) {
    CAEStreamThread* self = static_cast<CAEStreamThread*>(arg);
    OS_SemaphoreWait(self->m_sem);
    if (!self->m_bActive)
        return 0;
    for (;;) {
        const uint32 start =
            CAEAudioUtility::GetCurrentTimeInMilliseconds();
        OS_MutexObtain(self->m_mutex);
        self->Service();
        self->m_pStreamingChannel->Service();
        OS_MutexRelease(self->m_mutex);
        const uint32 elapsed =
            CAEAudioUtility::GetCurrentTimeInMilliseconds() - start;
        if (elapsed <= 4)
            OS_ThreadSleep(5000);
        OS_MutexObtain(self->m_pauseMutex);
        OS_MutexRelease(self->m_pauseMutex);
        if (!self->m_bActive)
            return 0;
    }
}

// 0x486C38
void CAEStreamThread::Start() {
    m_bActive = true;
    OS_SemaphorePost(m_sem);
}

// 0x486C4C. Quirk: the thread handle is closed even when
// never initialised, and m_pTrackLoader is not nulled.
void CAEStreamThread::Stop() {
    const bool wasInitialised = m_bInitialised;
    m_bActive = false;
    if (wasInitialised && m_pTrackLoader)
        delete m_pTrackLoader;
    OS_ThreadClose(m_thread);
    m_bInitialised = false;
    m_thread = nullptr;
}

// 0x486C9C
void CAEStreamThread::Pause() { OS_MutexObtain(m_pauseMutex); }

// 0x486CA4
void CAEStreamThread::Resume() { OS_MutexRelease(m_pauseMutex); }

// 0x486CAC
void CAEStreamThread::WaitForExit() {
    if (m_thread)
        OS_ThreadWait(m_thread);
}

// 0x486CBC
void CAEStreamThread::Check() {
    OS_MutexObtain(m_mutex);
    Service();
    m_pStreamingChannel->Service();
    OS_MutexRelease(m_mutex);
}

// 0x486CFC
void CAEStreamThread::Service() {
    CAEStreamingChannel* channel = m_pStreamingChannel;
    channel->UpdatePlayTime();
    if (m_bShouldStop) {
        m_bShouldStop = false;
        channel->Stop();
    }
    if (!m_bNeedService) {
        if (m_bInvalidTrack)
            return;
        RefreshTrackStatus(this);
        if (m_bUserTrack)
            return;
        // Quirk: only a small stream past its length asks
        // to stop (byte at channel+0x24088 = m_isSmallStream).
        if (channel->GetLength() < m_playTime &&
            channel->m_isSmallStream)
            m_bShouldStop = true;
        return;
    }
    const uint32 startOffsetMs = m_startOffsetMs;
    const int nextTrackID = m_nextTrackID;
    const char trackFlags = m_trackFlags;
    const uint32 trackID = m_trackID;
    m_bNeedService = false;

    CAEMP3Decoder* nextDecoder = nullptr;
    if (nextTrackID != -1) {
        nextDecoder = MakeDecoder(
            this, static_cast<uint32>(nextTrackID));
        if (channel->GetPlayingTrackID() ==
            static_cast<int>(trackID)) {
            if (nextDecoder)
                channel->SetNextStream(nextDecoder);
            channel->SetReady();
            if (!m_bInvalidTrack) {
                RefreshTrackStatus(this);
                return;
            }
            m_activeTrackID = nextTrackID;
            m_playingTrackID = nextTrackID;
            return;
        }
    } else {
        channel->SetNextStream(nullptr);
    }

    CAEMP3Decoder* decoder = MakeDecoder(this, trackID);
    const int8 flags =
        static_cast<int8>(static_cast<uint8>(trackFlags));
    if (decoder) {
        const long lengthMs = decoder->GetStreamLengthMs();
        // ARM sdiv by zero yields 0, leaving startOffsetMs.
        decoder->SetCursor(static_cast<unsigned long>(
            lengthMs ? static_cast<long>(startOffsetMs) % lengthMs
                     : static_cast<long>(startOffsetMs)));
        channel->SetNextStream(nextDecoder);
        channel->PrepareStream(decoder, flags, true);
        m_bInvalidTrack = false;
        RefreshTrackStatus(this);
        return;
    }
    channel->SetNextStream(nullptr);
    if (!nextDecoder) {
        m_bInvalidTrack = true;
        const int id = nextTrackID == -1
                           ? static_cast<int>(trackID)
                           : nextTrackID;
        m_activeTrackID = id;
        m_playingTrackID = id;
        return;
    }
    channel->PrepareStream(nextDecoder, flags, true);
    m_bInvalidTrack = false;
    RefreshTrackStatus(this);
}

// 0x486FE0. Removed tracks are dropped before the mutex.
void CAEStreamThread::PlayTrack(uint32 trackID, int nextTrackID,
                                uint32 startOffsetMs, char trackFlags,
                                bool userTrack, bool userNextTrack) {
    if (IsRemovedTrack(static_cast<int>(trackID)))
        return;
    OS_MutexObtain(m_mutex);
    if (m_pStreamingChannel->GetPlayTime() == -2)
        m_pStreamingChannel->Stop();
    m_startOffsetMs = startOffsetMs;
    m_nextTrackID = nextTrackID;
    m_trackID = trackID;
    m_trackFlags = trackFlags;
    m_bUserTrack = userTrack;
    m_bUserNextTrack = userNextTrack;
    m_bNeedService = true;
    OS_MutexRelease(m_mutex);
}

// 0x4870A8
bool CAEStreamThread::IsUserTrack() { return m_bUserTrack; }

// 0x4870B0
long CAEStreamThread::GetTrackPlayTime() {
    if (m_bInvalidTrack || !m_pStreamingChannel)
        return -8;
    return m_pStreamingChannel->GetPlayTime();
}

// 0x4870D4
int CAEStreamThread::GetTrackLengthMs() { return m_trackLengthMs; }

// 0x4870DC
int CAEStreamThread::GetActiveTrackID() { return m_activeTrackID; }

// 0x4870E4
int CAEStreamThread::GetPlayingTrackID() { return m_playingTrackID; }

// 0x4870EC
void CAEStreamThread::StopTrack() { m_bShouldStop = true; }
