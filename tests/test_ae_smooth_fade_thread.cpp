// Host tests for CAESmoothFadeThread. No device, no game
// process. Stubs for already-reversed symbols (OALSource)
// are weak and come first; stubs for not-yet-reversed
// externals (OALBase::Release, OSWrapper, CAEAudioUtility,
// OpenAL, g_numSoundChannelsUsed) are strong. No
// libc/std:: new/delete/vtable/typeinfo symbols are
// stubbed.
#include <cmath>
#include <cstdio>
#include <cstring>
#include <new>
#include <vector>

#include "../source/game/Audio/AESmoothFadeThread.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

struct Stub {
    uint64 now = 1000;
    int alState = 0x1012; // AL_PLAYING
    std::vector<uint32> alStopIds;
    int obtainCalls = 0;
    int unqueueCalls = 0;
    int releaseCalls = 0;
    std::vector<float> setVolumes;
    std::vector<void*> threadWaits;
    std::vector<int> sleeps;
    CAESmoothFadeThread* deactivateAfterSleeps = nullptr;
    int deactivateCountdown = 0;
};
static Stub g;

// --- weak stubs: already reversed (OALSource) ---
__attribute__((weak)) void OALSource::ObtainSource() {
    ++g.obtainCalls;
}
__attribute__((weak)) void OALSource::UnqueueBuffers() {
    ++g.unqueueCalls;
}
__attribute__((weak)) float OALSource::GetVolume() {
    return curVolume;
}
__attribute__((weak)) void OALSource::SetVolume(float volume) {
    curVolume = volume;
    g.setVolumes.push_back(volume);
}

// --- strong stubs: not yet reversed externals ---
void OALBase::Release() {
    ++g.releaseCalls;
    --refCount;
}

int g_numSoundChannelsUsed asm("g_numSoundChannelsUsed") = 0;

void OS_ThreadWait(void* thread) { g.threadWaits.push_back(thread); }
void OS_ThreadSleep(int ms) {
    g.sleeps.push_back(ms);
    if (g.deactivateAfterSleeps &&
        --g.deactivateCountdown <= 0)
        g.deactivateAfterSleeps->m_bActive = false;
}

class CAEAudioUtility {
public:
    static uint64 GetCurrentTimeInMilliseconds();
};
uint64 CAEAudioUtility::GetCurrentTimeInMilliseconds() {
    return g.now;
}

extern "C" {
void alGetSourcei(uint32, int, int* value) { *value = g.alState; }
void alSourceStop(uint32 source) { g.alStopIds.push_back(source); }
}

// OALSource fixture without running its ctor/dtor (the
// fields this class touches are set directly).
struct FakeSource {
    alignas(OALSource) unsigned char buf[sizeof(OALSource)];
    OALSource* p;
    explicit FakeSource(float volume = -20.0f) {
        std::memset(buf, 0, sizeof(buf));
        p = reinterpret_cast<OALSource*>(buf);
        p->refCount = 1;
        p->sourceId = 42;
        p->type = OST_Static;
        p->posOffset = 123;
        p->curVolume = volume;
        p->curState = 0x1012; // AL_PLAYING
        p->wasStopped = false;
    }
};

// CAESmoothFadeThread fixture: poison the storage first so
// the fields the original ctor leaves uninitialised are
// observable, then placement-new the ctor.
struct Fixture {
    alignas(CAESmoothFadeThread)
        unsigned char buf[sizeof(CAESmoothFadeThread)];
    CAESmoothFadeThread* t;
    Fixture() {
        std::memset(buf, 0xCD, sizeof(buf));
        t = new (buf) CAESmoothFadeThread;
    }
    // Initialise + Enable + a fade limit, as a caller that
    // wants fades to actually happen must arrange.
    void Ready(int limit = 7) {
        t->m_nSmoothFades = limit;
        CHECK(t->Initialise());
        t->Enable();
        t->m_currentTime = 1000;
    }
};

static void Reset() {
    g = Stub();
    g_numSoundChannelsUsed = 0;
}

int main() {
    // Ctor: only some fields are initialised (quirk).
    {
        Reset();
        Fixture f;
        CHECK(f.t->m_Thread == nullptr);
        CHECK(f.t->m_currentTime == 0);
        CHECK(f.t->m_nSmoothFades == 0);
        CHECK(f.t->m_lastRequest == 0);
        CHECK(!f.t->m_bInitialised);
        CHECK(!f.t->m_bActive);
        CHECK(f.t->m_numRequests == 0);
        CHECK(f.t->m_oldestRequest == 0xCDCD);
        CHECK(reinterpret_cast<unsigned char*>(
                  &f.t->m_bSmoothFadesDisabled)[0] == 0xCD);
        f.t->~CAESmoothFadeThread();
    }

    // Initialise clears slots but leaves fades disabled.
    {
        Reset();
        Fixture f;
        FakeSource src;
        f.t->m_fadeRequests[3].state = AE_FADE_STATE_ACTIVE;
        f.t->m_fadeRequests[3].oalSource = src.p;
        f.t->m_fadeRequests[3].finishVol = -5.0f;
        CHECK(f.t->Initialise());
        CHECK(f.t->m_bInitialised);
        CHECK(f.t->m_bSmoothFadesDisabled);
        CHECK(f.t->m_fadeRequests[3].state ==
              AE_FADE_STATE_IDLE);
        CHECK(f.t->m_fadeRequests[3].oalSource == nullptr);
        // Volume fields are not cleared (quirk).
        CHECK(f.t->m_fadeRequests[3].finishVol == -5.0f);
        f.t->m_nSmoothFades = 7;
        CHECK(!f.t->RequestFade(src.p, 0.0f, 100, false));
        f.t->Enable();
        CHECK(f.t->RequestFade(src.p, 0.0f, 100, false));
    }

    // Start/Stop/WaitForExit.
    {
        Reset();
        Fixture f;
        f.t->Start();
        CHECK(f.t->m_bActive);
        f.t->Stop();
        CHECK(!f.t->m_bActive);
        f.t->WaitForExit();
        CHECK(g.threadWaits.empty());
        int dummy;
        f.t->m_Thread = &dummy;
        f.t->WaitForExit();
        CHECK(g.threadWaits.size() == 1 &&
              g.threadWaits[0] == &dummy);
    }

    // RequestFade gates: not initialised, not playing.
    {
        Reset();
        Fixture f;
        FakeSource src;
        f.t->m_bSmoothFadesDisabled = false;
        f.t->m_nSmoothFades = 7;
        CHECK(!f.t->RequestFade(src.p, 0.0f, 100, false));
        f.Ready();
        src.p->curState = 0x1014; // AL_STOPPED
        CHECK(!f.t->RequestFade(src.p, 0.0f, 100, false));
        // curState 0 is refreshed from OpenAL.
        src.p->curState = 0;
        g.alState = 0x1014;
        CHECK(!f.t->RequestFade(src.p, 0.0f, 100, false));
        CHECK(src.p->curState == 0x1014);
        src.p->curState = 0;
        g.alState = 0x1012;
        CHECK(f.t->RequestFade(src.p, 0.0f, 100, false));
        CHECK(g.obtainCalls == 3);
    }

    // Already at (nearly) the target volume.
    {
        Reset();
        Fixture f;
        f.Ready();
        FakeSource src(-10.0f);
        CHECK(f.t->RequestFade(src.p, -10.005f, 100, false));
        CHECK(f.t->m_fadeRequests[0].state ==
              AE_FADE_STATE_IDLE);
        CHECK(g.alStopIds.empty());
        // With stop: preloop sources are unqueued first.
        src.p->type = OST_Preloop;
        CHECK(f.t->RequestFade(src.p, -10.0f, 100, true));
        CHECK(g.unqueueCalls == 1);
        CHECK(g.alStopIds.size() == 1 && g.alStopIds[0] == 42);
        CHECK(src.p->posOffset == 0);
        CHECK(src.p->curState == 0x1014);
        CHECK(src.p->wasStopped);
    }

    // Creating a fade; duration mapping -2/-1/other.
    {
        Reset();
        Fixture f;
        f.Ready();
        FakeSource a, b, c;
        CHECK(f.t->RequestFade(a.p, 0.0f, -2, false));
        const FadeRequest& r = f.t->m_fadeRequests[0];
        CHECK(r.state == AE_FADE_STATE_ACTIVE);
        CHECK(r.oalSource == a.p);
        CHECK(r.startVol == -20.0f && r.finishVol == 0.0f);
        CHECK(r.volDiff == 20.0f && r.currentVol == -20.0f);
        CHECK(!r.shouldStop);
        CHECK(r.duration == 28);
        CHECK(r.timeRequested == 1000);
        CHECK(a.p->refCount == 2);
        CHECK(g_numSoundChannelsUsed == 1);
        CHECK(f.t->RequestFade(b.p, 0.0f, -1, true));
        CHECK(f.t->m_fadeRequests[1].duration == 30);
        CHECK(f.t->m_fadeRequests[1].shouldStop);
        CHECK(f.t->RequestFade(c.p, 0.0f, 500, false));
        CHECK(f.t->m_fadeRequests[2].duration == 500);
        CHECK(g_numSoundChannelsUsed == 3);
    }

    // No fade limit, no free slot within the limit.
    {
        Reset();
        Fixture f;
        f.Ready(0);
        FakeSource a, b;
        CHECK(!f.t->RequestFade(a.p, 0.0f, 100, false));
        f.t->m_nSmoothFades = 1;
        CHECK(f.t->RequestFade(a.p, 0.0f, 100, false));
        CHECK(!f.t->RequestFade(b.p, 0.0f, 100, false));
    }

    // Reusing an active fade for the same source.
    {
        Reset();
        Fixture f;
        f.Ready();
        FakeSource a;
        CHECK(f.t->RequestFade(a.p, 0.0f, 500, false));
        f.t->m_currentTime = 1100;
        CHECK(f.t->RequestFade(a.p, -5.0f, 300, false));
        CHECK(f.t->m_fadeRequests[0].finishVol == -5.0f);
        CHECK(f.t->m_fadeRequests[0].duration == 300);
        CHECK(f.t->m_fadeRequests[0].timeRequested == 1100);
        CHECK(f.t->m_fadeRequests[1].state ==
              AE_FADE_STATE_IDLE);
        CHECK(a.p->refCount == 2); // not re-referenced
        CHECK(g_numSoundChannelsUsed == 1);
        // A fade-to-stop is left alone.
        f.t->m_fadeRequests[0].shouldStop = true;
        CHECK(f.t->RequestFade(a.p, -1.0f, 300, false));
        CHECK(f.t->m_fadeRequests[0].finishVol == -5.0f);
    }

    // Nearly-expired active fade is not reused: a second
    // slot fades the same source (quirk).
    {
        Reset();
        Fixture f;
        f.Ready();
        FakeSource a;
        CHECK(f.t->RequestFade(a.p, 0.0f, 100, false));
        f.t->m_currentTime = 1099; // 100-1099+1000 = 1, not > 1
        CHECK(f.t->RequestFade(a.p, -5.0f, 100, false));
        CHECK(f.t->m_fadeRequests[1].state ==
              AE_FADE_STATE_ACTIVE);
        CHECK(f.t->m_fadeRequests[1].oalSource == a.p);
        CHECK(a.p->refCount == 3);
        CHECK(g_numSoundChannelsUsed == 2);
    }

    // CancelFade + Service teardown of a cancelled slot.
    {
        Reset();
        Fixture f;
        f.Ready();
        FakeSource a;
        CHECK(f.t->RequestFade(a.p, 0.0f, 500, false));
        f.t->Disable();
        f.t->CancelFade(a.p);
        CHECK(f.t->m_fadeRequests[0].state ==
              AE_FADE_STATE_ACTIVE);
        f.t->Enable();
        f.t->CancelFade(a.p);
        CHECK(f.t->m_fadeRequests[0].state ==
              AE_FADE_STATE_CANCELLED);
        g.now = 1010;
        f.t->Service();
        CHECK(f.t->m_currentTime == 1010);
        CHECK(f.t->m_fadeRequests[0].state ==
              AE_FADE_STATE_IDLE);
        CHECK(f.t->m_fadeRequests[0].oalSource == nullptr);
        CHECK(g.releaseCalls == 1);
        CHECK(a.p->refCount == 1);
        CHECK(g_numSoundChannelsUsed == 0);
        // Cancelled slot with no source still decrements
        // the counter (quirk).
        f.t->m_fadeRequests[5].state = AE_FADE_STATE_CANCELLED;
        f.t->m_fadeRequests[5].oalSource = nullptr;
        f.t->Service();
        CHECK(g_numSoundChannelsUsed == -1);
        CHECK(f.t->m_fadeRequests[5].state ==
              AE_FADE_STATE_IDLE);
    }

    // SetBufferVolume.
    {
        Reset();
        Fixture f;
        f.Ready();
        FakeSource a;
        f.t->SetBufferVolume(a.p, -3.0f); // no fade: direct
        CHECK(a.p->curVolume == -3.0f);
        a.p->curVolume = -20.0f;
        CHECK(f.t->RequestFade(a.p, 0.0f, 500, false));
        g.setVolumes.clear();
        f.t->SetBufferVolume(a.p, 0.005f); // heading there
        CHECK(g.setVolumes.empty());
        CHECK(f.t->m_fadeRequests[0].state ==
              AE_FADE_STATE_ACTIVE);
        f.t->SetBufferVolume(a.p, -8.0f); // elsewhere: cancel
        CHECK(f.t->m_fadeRequests[0].state ==
              AE_FADE_STATE_CANCELLED);
        CHECK(a.p->curVolume == -8.0f);
        // Fade-to-stop drops the request entirely.
        f.t->m_fadeRequests[0].state = AE_FADE_STATE_ACTIVE;
        f.t->m_fadeRequests[0].shouldStop = true;
        g.setVolumes.clear();
        f.t->SetBufferVolume(a.p, -2.0f);
        CHECK(g.setVolumes.empty());
        CHECK(f.t->m_fadeRequests[0].state ==
              AE_FADE_STATE_ACTIVE);
        // Disabled: direct set, fade untouched.
        f.t->Disable();
        f.t->SetBufferVolume(a.p, -2.0f);
        CHECK(a.p->curVolume == -2.0f);
        CHECK(f.t->m_fadeRequests[0].state ==
              AE_FADE_STATE_ACTIVE);
    }

    // Service interpolation (log-scale midpoint).
    {
        Reset();
        Fixture f;
        f.Ready();
        FakeSource a(-20.0f);
        CHECK(f.t->RequestFade(a.p, 0.0f, 100, false));
        g.now = 1050;
        g.setVolumes.clear();
        f.t->Service();
        const float expected =
            std::log10(1.0f + 0.5f * (10.0f - 1.0f)) * 20.0f -
            20.0f;
        CHECK_NEAR(f.t->m_fadeRequests[0].currentVol, expected);
        CHECK(g.setVolumes.size() == 1);
        CHECK_NEAR(g.setVolumes[0], expected);
        CHECK(f.t->m_fadeRequests[0].state ==
              AE_FADE_STATE_ACTIVE);
        // Future timeRequested is skipped.
        f.t->m_fadeRequests[0].timeRequested = 2000;
        g.setVolumes.clear();
        f.t->Service();
        CHECK(g.setVolumes.empty());
        CHECK(f.t->m_fadeRequests[0].state ==
              AE_FADE_STATE_ACTIVE);
    }

    // Service finish: normal, externally changed, stop.
    {
        Reset();
        Fixture f;
        f.Ready();
        FakeSource a(-20.0f);
        CHECK(f.t->RequestFade(a.p, 0.0f, 100, false));
        g.now = 1100; // elapsed == duration
        f.t->Service();
        CHECK(a.p->curVolume == 0.0f);
        CHECK(f.t->m_fadeRequests[0].state ==
              AE_FADE_STATE_IDLE);
        CHECK(g.releaseCalls == 1);
        CHECK(g_numSoundChannelsUsed == 0);

        Reset();
        Fixture f2;
        f2.Ready();
        FakeSource b(-20.0f);
        CHECK(f2.t->RequestFade(b.p, 0.0f, 100, false));
        b.p->curVolume = -7.0f; // changed externally
        g.now = 1200;
        g.setVolumes.clear();
        f2.t->Service();
        CHECK(g.setVolumes.empty()); // finishVol not applied
        CHECK(b.p->curVolume == -7.0f);
        CHECK(f2.t->m_fadeRequests[0].state ==
              AE_FADE_STATE_IDLE);
        CHECK(g.releaseCalls == 1);

        Reset();
        Fixture f3;
        f3.Ready();
        FakeSource c(-20.0f);
        c.p->type = OST_Preloop;
        CHECK(f3.t->RequestFade(c.p, -100.0f, 100, true));
        c.p->curVolume = -7.0f; // stop applies anyway
        g.now = 1200;
        f3.t->Service();
        CHECK(c.p->curVolume == -100.0f);
        CHECK(g.unqueueCalls == 1);
        CHECK(g.alStopIds.size() == 1);
        CHECK(c.p->curState == 0x1014 && c.p->wasStopped);
        CHECK(c.p->posOffset == 0);
        CHECK(f3.t->m_fadeRequests[0].state ==
              AE_FADE_STATE_IDLE);
    }

    // SmoothFadeProc loop.
    {
        Reset();
        Fixture f;
        f.Ready();
        CHECK(CAESmoothFadeThread::SmoothFadeProc(f.t) == 0);
        CHECK(g.sleeps.empty());
        f.t->Start();
        g.deactivateAfterSleeps = f.t;
        g.deactivateCountdown = 2;
        g.now = 5000;
        CHECK(CAESmoothFadeThread::SmoothFadeProc(f.t) == 0);
        CHECK(g.sleeps.size() == 2);
        CHECK(g.sleeps[0] == 1000 && g.sleeps[1] == 1000);
        CHECK(f.t->m_currentTime == 5000); // Service ran
        CHECK(!f.t->m_bActive);
    }

    // The global exists and is the canonical object.
    AESmoothFadeThread.m_nSmoothFades = 7;
    CHECK(AESmoothFadeThread.m_nSmoothFades == 7);

    if (failures == 0)
        std::printf("all checks passed\n");
    return failures ? 1 : 0;
}
