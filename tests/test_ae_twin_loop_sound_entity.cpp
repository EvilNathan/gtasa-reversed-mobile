// Host tests for CAETwinLoopSoundEntity (reversed, not
// verified). Weak stubs for symbols already reversed elsewhere
// in the repo come first; strong stubs for not-yet-reversed
// externals follow.
#include "../source/game/Audio/AETwinLoopSoundEntity.h"
#include "../source/game/Core/Timer.h"

#include <cmath>
#include <cstdio>

static int g_failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %d: %s\n", __LINE__, #cond);              \
            ++g_failures;                                               \
        }                                                               \
    } while (0)
static bool Near(float a, float b) { return std::fabs(a - b) < 0.001f; }

// --- Controllable stub state ---
struct Request {
    int16 bankSlot, soundID, playTime;
    CAEAudioEntity* audioEntity;
    CVector position;
    float volume, rollOff, frequency, doppler, frequencyVariance;
    uint8 frameDelay;
    uint16 environment;
};
static Request g_requests[16];
static int g_requestCount = 0;
static CAESound g_pool[16];
static int g_poolIndex = 0;
static bool g_requestReturnsNull = false;
static int g_randomQueue[16];
static int g_randomCount = 0;
static int g_randomIndex = 0;
static int32 g_randomMin[16];
static int32 g_randomMax[16];
static int g_stopCount = 0;
static int g_stopForgetCount = 0;
static const CAESound* g_lastStopForget = nullptr;
static int g_setPositionCount = 0;
static int g_soundDtorCount = 0;
static int g_baseDtorCount = 0;

static void ResetState() {
    g_requestCount = 0;
    g_poolIndex = 0;
    g_requestReturnsNull = false;
    g_randomCount = 0;
    g_randomIndex = 0;
    g_stopCount = 0;
    g_stopForgetCount = 0;
    g_lastStopForget = nullptr;
    g_setPositionCount = 0;
    CTimer::m_snTimeInMillisecondsPauseMode = 1000;
}
static void QueueRandom(int value) {
    g_randomQueue[g_randomCount++] = value;
}

// --- Weak stubs: symbols already reversed elsewhere ---
// CAESound (Audio/AESound.cpp)
__attribute__((weak)) void CAESound::Initialise(
    int16 bankSlot, int16 sound, CAEAudioEntity* audioEntity,
    CVector position, float volume, float rollOff, float frequency,
    float doppler, uint8 frameDelay, uint16 environment,
    float frequencyVariance, int16 playTime) {
    m_BankSlotID = bankSlot;
    m_SoundID = sound;
    m_pAudioEntity = audioEntity;
    m_pPhysicalEntity = nullptr;
    m_Position = position;
    m_EmittedVolume = volume;
    m_RollOffFactor = rollOff;
    m_RelativeFrequency = frequency;
    m_Doppler = doppler;
    m_FrameDelay = frameDelay;
    m_Environment = environment;
    m_FrequencyVariance = frequencyVariance;
    m_nPlayTime = playTime;
}
__attribute__((weak)) void CAESound::StopSound() { ++g_stopCount; }
__attribute__((weak)) void CAESound::StopSoundAndForget() {
    ++g_stopForgetCount;
    g_lastStopForget = this;
}
__attribute__((weak)) void CAESound::SetPosition(CVector position) {
    ++g_setPositionCount;
    m_Position = position;
}
__attribute__((weak)) CAESound::~CAESound() { ++g_soundDtorCount; }

// CTimer (Core/Timer.cpp)
__attribute__((weak)) uint32
    CTimer::m_snTimeInMillisecondsPauseMode = 0;

// --- Strong stubs: not reversed yet ---
// CAEAudioEntity base (also emits its vtable/typeinfo here).
CAEAudioEntity::~CAEAudioEntity() { ++g_baseDtorCount; }
void CAEAudioEntity::UpdateParameters(CAESound*, int16) {}

// CAEAudioUtility::GetRandomNumberInRange(int, int)
int32 RandomStub(int32 min, int32 max)
    asm("_ZN15CAEAudioUtility22GetRandomNumberInRangeEii");
int32 RandomStub(int32 min, int32 max) {
    g_randomMin[g_randomIndex] = min;
    g_randomMax[g_randomIndex] = max;
    return g_randomQueue[g_randomIndex++];
}

// Global AESoundManager object + CAESoundManager::RequestNewSound
alignas(8) uint8 g_aesoundManagerStorage[64]
    asm("AESoundManager");
CAESound* RequestStub(void* self, CAESound* sound)
    asm("_ZN15CAESoundManager15RequestNewSoundEP8CAESound");
CAESound* RequestStub(void* self, CAESound* sound) {
    CHECK(self == g_aesoundManagerStorage);
    Request& r = g_requests[g_requestCount++];
    r.bankSlot = sound->m_BankSlotID;
    r.soundID = sound->m_SoundID;
    r.playTime = sound->m_nPlayTime;
    r.audioEntity = sound->m_pAudioEntity;
    r.position = sound->m_Position;
    r.volume = sound->m_EmittedVolume;
    r.rollOff = sound->m_RollOffFactor;
    r.frequency = sound->m_RelativeFrequency;
    r.doppler = sound->m_Doppler;
    r.frameDelay = sound->m_FrameDelay;
    r.environment = sound->m_Environment;
    r.frequencyVariance = sound->m_FrequencyVariance;
    if (g_requestReturnsNull)
        return nullptr;
    CAESound* slot = &g_pool[g_poolIndex++];
    slot->m_BankSlotID = sound->m_BankSlotID;
    slot->m_SoundID = sound->m_SoundID;
    slot->m_EmittedVolume = sound->m_EmittedVolume;
    slot->m_RelativeFrequency = sound->m_RelativeFrequency;
    slot->m_Position = sound->m_Position;
    return slot;
}

int main() {
    // Default ctor: only in-use/pointers/physical are set.
    {
        ResetState();
        CAETwinLoopSoundEntity e;
        CHECK(e.m_bCurrentlyInUse == 0);
        CHECK(e.m_pFirstSoundPtr == nullptr);
        CHECK(e.m_pSecondSoundPtr == nullptr);
        CHECK(e.ScratchSound.m_pPhysicalEntity == nullptr);
        CHECK(e.IsTwinLoopPlaying() == 0);
        CHECK(Near(e.GetEmittedVolume(), -100.0f));
        e.StopSound();
        e.SwapSounds();
        e.SetEmittedVolume(-5.0f);
        CHECK(g_stopCount == 0);
        e.m_SwapTime = 999; // uninitialised by the ctor; set it
        CHECK(e.DoSoundsSwitchThisFrame() == 1);
        e.m_SwapTime = 1000;
        CHECK(e.DoSoundsSwitchThisFrame() == 0); // strictly >
        e.m_SwapTime = 1001;
        CHECK(e.DoSoundsSwitchThisFrame() == 0);
    }

    // Parameter ctor + Initialise field sets (quirk: in-use=1,
    // lengths -1, playing-first=1; pointers dropped unstopped).
    {
        ResetState();
        CAEAudioEntity* owner = nullptr;
        CAETwinLoopSoundEntity e(7, 11, 12, owner, 200, 900, -1, 55);
        CHECK(e.m_BankSlotID == 7 && e.m_FirstSoundID == 11 &&
              e.m_SecondSoundID == 12);
        CHECK(e.m_pAudioEntity == owner);
        CHECK(e.m_MinSwapTime == 200 && e.m_MaxSwapTime == 900);
        CHECK(e.m_StartPercentFirst == -1 &&
              e.m_StartPercentSecond == 55);
        CHECK(e.m_bCurrentlyInUse == 1 && e.m_bPlayingFirst == 1);
        CHECK(e.m_nFirstLength == -1 && e.m_nSecondLength == -1);
        CHECK(e.m_pFirstSoundPtr == nullptr &&
              e.m_pSecondSoundPtr == nullptr);
        CHECK(e.ScratchSound.m_pPhysicalEntity == nullptr);

        CAESound a, b;
        e.m_pFirstSoundPtr = &a;
        e.m_pSecondSoundPtr = &b;
        e.Initialise(3, 4, 5, owner, 10, 20, 30, 40);
        CHECK(g_stopForgetCount == 0); // dropped, not stopped
        CHECK(e.m_pFirstSoundPtr == nullptr &&
              e.m_pSecondSoundPtr == nullptr);
        CHECK(e.m_BankSlotID == 3 && e.m_StartPercentSecond == 40);
        CHECK(e.m_bCurrentlyInUse == 1);
    }

    // PlayTwinLoopSound: random start percent for -1, second
    // silenced, environment gains 0x24, swap scheduled.
    {
        ResetState();
        CAETwinLoopSoundEntity e(7, 11, 12, nullptr, 200, 900, -1,
                                 55);
        QueueRandom(42);  // start percent first
        QueueRandom(300); // swap delay
        e.PlayTwinLoopSound(CVector(1.0f, 2.0f, 3.0f), -6.0f, 1.5f,
                            2.0f, 0.25f, 0x10);
        CHECK(g_requestCount == 2);
        CHECK(g_randomMin[0] == 0 && g_randomMax[0] == 99);
        CHECK(g_randomMin[1] == 200 && g_randomMax[1] == 900);
        const Request& r0 = g_requests[0];
        CHECK(r0.bankSlot == 7 && r0.soundID == 11);
        CHECK(r0.audioEntity == &e);
        CHECK(Near(r0.position.x, 1.0f) && Near(r0.position.z, 3.0f));
        CHECK(Near(r0.volume, -6.0f) && Near(r0.rollOff, 2.0f));
        CHECK(Near(r0.frequency, 1.5f) && Near(r0.doppler, 0.25f));
        CHECK(r0.frameDelay == 0 && r0.environment == 0x34);
        CHECK(Near(r0.frequencyVariance, 0.0f));
        CHECK(r0.playTime == 42);
        const Request& r1 = g_requests[1];
        CHECK(r1.soundID == 12 && Near(r1.volume, -100.0f));
        CHECK(r1.playTime == 55 && r1.environment == 0x34);
        CHECK(e.m_pFirstSoundPtr == &g_pool[0]);
        CHECK(e.m_pSecondSoundPtr == &g_pool[1]);
        CHECK(e.m_SwapTime == 1300 && e.m_bPlayingFirst == 1);
        CHECK(e.IsTwinLoopPlaying() == 1);
        CHECK(Near(e.GetEmittedVolume(), -6.0f));

        // Replay: previous pair stopped-and-forgotten first,
        // start percent second random when -1.
        e.m_StartPercentFirst = 10;
        e.m_StartPercentSecond = -1;
        QueueRandom(77);
        QueueRandom(100);
        e.PlayTwinLoopSound(CVector(0.0f, 0.0f, 0.0f), -3.0f, 1.0f,
                            1.0f, 0.0f, 0);
        CHECK(g_stopForgetCount == 2);
        CHECK(g_requests[2].playTime == 10);
        CHECK(g_requests[3].playTime == 77);
        CHECK(g_requests[2].environment == 0x24);
        CHECK(e.m_SwapTime == 1100);
    }

    // PlayTwinLoopSound with RequestNewSound failing: null
    // pointers stored, still schedules the swap (quirk).
    {
        ResetState();
        g_requestReturnsNull = true;
        CAETwinLoopSoundEntity e(1, 2, 3, nullptr, 10, 20, 0, 0);
        QueueRandom(15);
        e.PlayTwinLoopSound(CVector(0.0f, 0.0f, 0.0f), -6.0f, 1.0f,
                            1.0f, 0.0f, 0);
        CHECK(e.m_pFirstSoundPtr == nullptr &&
              e.m_pSecondSoundPtr == nullptr);
        CHECK(e.m_SwapTime == 1015 && e.IsTwinLoopPlaying() == 0);
    }

    // Update/Set/Get volume follow the active sound only.
    {
        ResetState();
        CAETwinLoopSoundEntity e(7, 11, 12, nullptr, 200, 900, 0, 0);
        CAESound a, b;
        a.m_EmittedVolume = -6.0f;
        b.m_EmittedVolume = -100.0f;
        e.m_pFirstSoundPtr = &a;
        e.m_pSecondSoundPtr = &b;
        e.UpdateTwinLoopSound(CVector(4.0f, 5.0f, 6.0f), -9.0f,
                              2.0f);
        CHECK(g_setPositionCount == 2);
        CHECK(Near(a.m_Position.y, 5.0f) &&
              Near(b.m_Position.y, 5.0f));
        CHECK(Near(a.m_EmittedVolume, -9.0f));
        CHECK(Near(b.m_EmittedVolume, -100.0f));
        CHECK(Near(a.m_RelativeFrequency, 2.0f) &&
              Near(b.m_RelativeFrequency, 2.0f));
        e.SetEmittedVolume(-12.0f);
        CHECK(Near(a.m_EmittedVolume, -12.0f) &&
              Near(e.GetEmittedVolume(), -12.0f));

        e.m_bPlayingFirst = 0;
        e.UpdateTwinLoopSound(CVector(0.0f, 0.0f, 0.0f), -4.0f,
                              0.5f);
        CHECK(Near(a.m_EmittedVolume, -12.0f));
        CHECK(Near(b.m_EmittedVolume, -4.0f));
        CHECK(Near(e.GetEmittedVolume(), -4.0f));
        e.SetEmittedVolume(-8.0f);
        CHECK(Near(b.m_EmittedVolume, -8.0f));

        // Active pointer null: falls back to -100, no crash.
        e.m_pSecondSoundPtr = nullptr;
        CHECK(Near(e.GetEmittedVolume(), -100.0f));
        CHECK(e.IsTwinLoopPlaying() == 1); // first still set
        e.m_pFirstSoundPtr = nullptr;
        CHECK(e.IsTwinLoopPlaying() == 0);
    }

    // SwapSounds flips, transfers volume, silences, reschedules;
    // no-op when either pointer is null.
    {
        ResetState();
        CAETwinLoopSoundEntity e(7, 11, 12, nullptr, 200, 900, 0, 0);
        CAESound a, b;
        a.m_EmittedVolume = -6.0f;
        b.m_EmittedVolume = -100.0f;
        e.m_pFirstSoundPtr = &a;
        e.m_pSecondSoundPtr = &b;
        QueueRandom(250);
        e.SwapSounds();
        CHECK(e.m_bPlayingFirst == 0);
        CHECK(Near(b.m_EmittedVolume, -6.0f));
        CHECK(Near(a.m_EmittedVolume, -100.0f));
        CHECK(e.m_SwapTime == 1250);
        QueueRandom(50);
        e.SwapSounds();
        CHECK(e.m_bPlayingFirst == 1);
        CHECK(Near(a.m_EmittedVolume, -6.0f));
        CHECK(Near(b.m_EmittedVolume, -100.0f));
        CHECK(e.m_SwapTime == 1050);

        e.m_pSecondSoundPtr = nullptr;
        e.SwapSounds();
        CHECK(e.m_bPlayingFirst == 1 && e.m_SwapTime == 1050);
    }

    // UpdateParameters: finished (-1) forgets, time gate, only
    // the first sound drives the swap.
    {
        ResetState();
        CAETwinLoopSoundEntity e(7, 11, 12, nullptr, 200, 900, 0, 0);
        CAESound a, b, other;
        a.m_EmittedVolume = -6.0f;
        b.m_EmittedVolume = -100.0f;
        e.m_pFirstSoundPtr = &a;
        e.m_pSecondSoundPtr = &b;
        e.m_SwapTime = 2000; // clock 1000: not yet
        e.UpdateParameters(&a, 500);
        CHECK(e.m_bPlayingFirst == 1);
        CTimer::m_snTimeInMillisecondsPauseMode = 2000; // equal: no
        e.UpdateParameters(&a, 500);
        CHECK(e.m_bPlayingFirst == 1);
        CTimer::m_snTimeInMillisecondsPauseMode = 2001;
        e.UpdateParameters(&b, 500); // second never drives
        e.UpdateParameters(&other, 500);
        e.UpdateParameters(nullptr, 500);
        CHECK(e.m_bPlayingFirst == 1);
        QueueRandom(400);
        e.UpdateParameters(&a, 500);
        CHECK(e.m_bPlayingFirst == 0);
        CHECK(Near(b.m_EmittedVolume, -6.0f));
        CHECK(Near(a.m_EmittedVolume, -100.0f));
        CHECK(e.m_SwapTime == 2401);

        // Finished: matching pointer forgotten, no swap even
        // past the swap time.
        CTimer::m_snTimeInMillisecondsPauseMode = 9999;
        e.UpdateParameters(&a, -1);
        CHECK(e.m_pFirstSoundPtr == nullptr);
        CHECK(e.m_pSecondSoundPtr == &b);
        CHECK(e.m_bPlayingFirst == 0);
        e.UpdateParameters(&b, -1);
        CHECK(e.m_pSecondSoundPtr == nullptr);
        // Both pointers equal: both forgotten.
        e.m_pFirstSoundPtr = &a;
        e.m_pSecondSoundPtr = &a;
        e.UpdateParameters(&a, -1);
        CHECK(e.m_pFirstSoundPtr == nullptr &&
              e.m_pSecondSoundPtr == nullptr);
        // Second null blocks the swap.
        e.m_pFirstSoundPtr = &a;
        e.m_bPlayingFirst = 1;
        e.UpdateParameters(&a, 0);
        CHECK(e.m_bPlayingFirst == 1);
    }

    // StopSound keeps pointers/in-use; StopSoundAndForget
    // clears both regardless of in-use.
    {
        ResetState();
        CAETwinLoopSoundEntity e(7, 11, 12, nullptr, 200, 900, 0, 0);
        CAESound a, b;
        e.m_pFirstSoundPtr = &a;
        e.m_pSecondSoundPtr = &b;
        e.StopSound();
        CHECK(g_stopCount == 2);
        CHECK(e.m_pFirstSoundPtr == &a && e.m_bCurrentlyInUse == 1);
        e.m_bCurrentlyInUse = 0;
        e.StopSoundAndForget();
        CHECK(g_stopForgetCount == 2);
        CHECK(g_lastStopForget == &b);
        CHECK(e.m_pFirstSoundPtr == nullptr &&
              e.m_pSecondSoundPtr == nullptr);
        CHECK(e.m_bCurrentlyInUse == 0);
    }

    // Destructor: stops only when in use (quirk).
    {
        ResetState();
        CAESound a, b;
        g_soundDtorCount = 0;
        g_baseDtorCount = 0;
        {
            CAETwinLoopSoundEntity e(7, 11, 12, nullptr, 200, 900, 0,
                                     0);
            e.m_pFirstSoundPtr = &a;
            e.m_pSecondSoundPtr = &b;
        }
        CHECK(g_stopForgetCount == 2);
        CHECK(g_baseDtorCount == 1);
        CHECK(g_soundDtorCount == 1); // ScratchSound
        {
            CAETwinLoopSoundEntity e;
            e.m_pFirstSoundPtr = &a;
            e.m_pSecondSoundPtr = &b;
            // m_bCurrentlyInUse == 0: pointers left unstopped
        }
        CHECK(g_stopForgetCount == 2);
    }

    if (g_failures == 0)
        std::printf("all CAETwinLoopSoundEntity tests passed\n");
    return g_failures ? 1 : 0;
}
