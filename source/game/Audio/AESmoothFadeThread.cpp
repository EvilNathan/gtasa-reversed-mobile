// CAESmoothFadeThread — see AESmoothFadeThread.h.
// Reimplemented from the arm64 disassembly of the locked
// target build (0x482C74..0x4831F8). Status: reversed, NOT
// verified on device. Quirks of the original are preserved
// and marked.

#include "AESmoothFadeThread.h"

#include <cmath>

// --- Externals (original mangled names; not reversed yet) ---

extern int g_numSoundChannelsUsed
    asm("g_numSoundChannelsUsed"); // 0xBA9638

void OS_ThreadWait(void* thread); // 0x321E58
void OS_ThreadSleep(int ms);      // 0x31FE08

class CAEAudioUtility {
public:
    // Only the low 32 bits are stored by Service (TERAMATI);
    // the uint64 return is INFERENSI (cf. the DWARF return
    // type of CAESmoothFadeThread::GetTimeInMilliseconds).
    static uint64 GetCurrentTimeInMilliseconds(); // 0x46DE80
};

extern "C" {
void alGetSourcei(uint32 source, int param, int* value);
void alSourceStop(uint32 source);
}

namespace {

constexpr int AL_SOURCE_STATE = 0x1010;
constexpr int AL_PLAYING = 0x1012;
constexpr int AL_STOPPED = 0x1014;

// The original compares with fcmp/fabs and branches to the
// "close" path unless |a-b| >= 0.01f, so NaN counts as
// close. Preserved exactly.
bool CloseEnough(float a, float b) {
    return !(std::fabs(a - b) >= 0.01f);
}

// The stop sequence duplicated in RequestFade and Service.
void StopSource(OALSource* source) {
    if (source->type == OST_Preloop)
        source->UnqueueBuffers();
    alSourceStop(source->sourceId);
    source->posOffset = 0;
    source->curState = AL_STOPPED;
    source->wasStopped = true;
}

// The slot teardown duplicated in Service (cancelled and
// finished requests). Quirk: g_numSoundChannelsUsed is
// decremented even when the slot holds no source.
void ReleaseSlot(FadeRequest& req) {
    --g_numSoundChannelsUsed;
    if (req.oalSource)
        req.oalSource->Release();
    req.oalSource = nullptr;
    req.state = AE_FADE_STATE_IDLE;
}

} // namespace

CAESmoothFadeThread AESmoothFadeThread; // 0xBAA3D8

// 0x482C74. Quirk: m_oldestRequest, m_bSmoothFadesDisabled
// and m_fadeRequests are not initialised.
CAESmoothFadeThread::CAESmoothFadeThread() {
    m_Thread = nullptr;
    m_currentTime = 0;
    m_nSmoothFades = 0;
    m_lastRequest = 0;
    m_bInitialised = false;
    m_bActive = false;
    m_numRequests = 0;
}

// 0x482C8C. Quirk: nothing is released.
CAESmoothFadeThread::~CAESmoothFadeThread() {}

// 0x482C90. Only state and oalSource are cleared; the
// volume/duration fields keep their old values.
void CAESmoothFadeThread::InitialiseRequestSlots() {
    for (FadeRequest& req : m_fadeRequests) {
        req.state = AE_FADE_STATE_IDLE;
        req.oalSource = nullptr;
    }
}

// 0x482CB0 (InitialiseRequestSlots inlined in the
// original). Quirk: smooth fades are left disabled, so
// RequestFade/CancelFade/SetBufferVolume do nothing until
// Enable() is called from elsewhere.
bool CAESmoothFadeThread::Initialise() {
    InitialiseRequestSlots();
    m_bSmoothFadesDisabled = true;
    m_bInitialised = true;
    return true;
}

// 0x482CE4. Quirk: no thread is launched here (or anywhere
// in this class); Start/Stop only flip m_bActive, which
// SmoothFadeProc polls.
void CAESmoothFadeThread::Start() { m_bActive = true; }

// 0x482CF0
void CAESmoothFadeThread::Stop() { m_bActive = false; }

// 0x482CF8
void CAESmoothFadeThread::WaitForExit() {
    if (m_Thread)
        OS_ThreadWait(m_Thread);
}

// 0x482D08. Quirks: the slot search is bounded by
// m_nSmoothFades with no clamp to 64 (a larger limit reads
// past m_fadeRequests); reusing a cancelled slot overwrites
// its source without releasing the old reference; an active
// fade for the same source whose remaining time is nearly
// up is not reused, so a second slot can fade the same
// source concurrently.
bool CAESmoothFadeThread::RequestFade(OALSource* source,
                                      float finishVol,
                                      int16 time, bool stop) {
    if (!m_bInitialised)
        return false;
    if (m_bSmoothFadesDisabled)
        return false;

    source->ObtainSource();
    if (source->curState == 0) {
        source->curState = AL_STOPPED;
        alGetSourcei(source->sourceId, AL_SOURCE_STATE,
                     &source->curState);
    }
    if (source->curState != AL_PLAYING)
        return false;

    const float startVol = source->GetVolume();
    if (CloseEnough(startVol, finishVol)) {
        if (stop)
            StopSource(source);
        return true;
    }

    if (m_nSmoothFades < 1)
        return false;

    int idx = -1;
    bool foundFree = false;
    for (int i = 0; i < m_nSmoothFades; ++i) {
        FadeRequest& req = m_fadeRequests[i];
        if (req.state == AE_FADE_STATE_ACTIVE) {
            if (req.oalSource == source &&
                static_cast<uint32>(time) - m_currentTime +
                        req.timeRequested >
                    1) {
                idx = i;
                goto haveSlot;
            }
        } else if (req.state == AE_FADE_STATE_IDLE &&
                   !foundFree) {
            idx = i;
            foundFree = true;
        }
    }
    if (!foundFree)
        return false;

haveSlot:
    FadeRequest& req = m_fadeRequests[idx];
    if (req.state != AE_FADE_STATE_ACTIVE) {
        ++g_numSoundChannelsUsed;
        ++source->refCount;
        req.oalSource = source;
    } else if (req.shouldStop) {
        // Already fading out to a stop: leave it alone.
        return true;
    }

    req.startVol = startVol;
    req.finishVol = finishVol;
    req.volDiff = finishVol - startVol;
    req.currentVol = startVol;
    req.shouldStop = stop;
    if (static_cast<uint16>(time) == 0xFFFE)
        req.duration = 28;
    else if (time == -1)
        req.duration = 30;
    else
        req.duration = static_cast<uint16>(time);
    req.timeRequested = m_currentTime;
    req.state = AE_FADE_STATE_ACTIVE;
    return true;
}

// 0x482F2C. Note: no m_bInitialised check here (or in
// SetBufferVolume), unlike RequestFade.
void CAESmoothFadeThread::CancelFade(OALSource* source) {
    if (m_bSmoothFadesDisabled)
        return;
    for (FadeRequest& req : m_fadeRequests) {
        if (req.state == AE_FADE_STATE_ACTIVE &&
            req.oalSource == source)
            req.state = AE_FADE_STATE_CANCELLED;
    }
}

// 0x482F6C. If an active fade for this source is heading
// somewhere else, it is cancelled and the volume is set
// immediately; if it is already heading to (nearly) this
// volume, or is a fade-to-stop, nothing happens at all —
// the requested volume is dropped (quirk).
void CAESmoothFadeThread::SetBufferVolume(OALSource* source,
                                          float volume) {
    if (!m_bSmoothFadesDisabled) {
        for (FadeRequest& req : m_fadeRequests) {
            if (req.state == AE_FADE_STATE_ACTIVE &&
                req.oalSource == source) {
                if (req.shouldStop)
                    return;
                if (CloseEnough(req.finishVol, volume))
                    return;
                req.state = AE_FADE_STATE_CANCELLED;
                break;
            }
        }
    }
    source->SetVolume(volume);
}

// 0x482FEC
uint32 CAESmoothFadeThread::SmoothFadeProc(void* arg) {
    CAESmoothFadeThread* self =
        static_cast<CAESmoothFadeThread*>(arg);
    while (self->m_bActive) {
        self->Service();
        OS_ThreadSleep(1000);
    }
    return 0;
}

// 0x48302C. Quirks: a finished fade whose volume was
// changed externally (current volume no longer matches
// currentVol) is dropped without applying finishVol,
// unless it is a fade-to-stop, which always applies; a
// request whose timeRequested is in the future is skipped
// until m_currentTime catches up.
void CAESmoothFadeThread::Service() {
    m_currentTime = static_cast<uint32>(
        CAEAudioUtility::GetCurrentTimeInMilliseconds());

    for (FadeRequest& req : m_fadeRequests) {
        if (req.state == AE_FADE_STATE_CANCELLED) {
            ReleaseSlot(req);
            continue;
        }
        if (req.state != AE_FADE_STATE_ACTIVE)
            continue;
        OALSource* source = req.oalSource;
        if (!source)
            continue;
        if (m_currentTime < req.timeRequested)
            continue;
        const uint32 elapsed =
            m_currentTime - req.timeRequested;

        if (elapsed >= req.duration) {
            const float curVol = source->GetVolume();
            if (req.shouldStop ||
                CloseEnough(curVol, req.currentVol)) {
                source->SetVolume(req.finishVol);
                if (req.shouldStop)
                    StopSource(source);
            }
            ReleaseSlot(req);
        } else {
            const float ratio =
                static_cast<float>(elapsed) /
                static_cast<float>(req.duration);
            req.currentVol =
                std::log10(1.0f +
                           ratio * (std::pow(10.0f,
                                             req.volDiff /
                                                 20.0f) -
                                    1.0f)) *
                    20.0f +
                req.startVol;
            source->SetVolume(req.currentVol);
        }
    }
}
