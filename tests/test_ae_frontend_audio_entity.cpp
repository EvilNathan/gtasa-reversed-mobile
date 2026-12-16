// Host tests for CAEFrontendAudioEntity. Weak stubs for
// symbols already reversed elsewhere come first; strong
// inert stubs for the not-yet-reversed base follow. No
// libc/libm/std::/new/delete or vtable/typeinfo stubs (base
// typeinfo comes from defining its virtual below). The vptr
// is never asserted.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Audio/AEAudioHardware.h"
#include "../source/game/Audio/AEAudioUtility.h"
#include "../source/game/Audio/AEFrontendAudioEntity.h"
#include "../source/game/Audio/AESoundManager.h"
#include "../source/game/Core/Timer.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

// --- recording / control state ---------------------------------
static CAESound requestedPool[64];
static int requestCount = 0;
static bool requestReturnsNull = false;
static int initCount = 0;
static int stopForgetCount = 0;
static CAESound* lastStopForget = nullptr;
static int setPositionCount = 0;
static CVector lastSetPosition;
static int soundDtorCount = 0;
static int twinDtorCount = 0;

static int bankCheckCount = 0;
static int bankChecks[64][2];
static int bankFailBank = -1;
static int bankFailSlot = -1;
static int loadBankCount = 0;
static int loadBanks[16][2];
static int loadSoundCount = 0;
static int loadSounds[16][3];
static bool soundLoadedResult = true;
static int isSoundLoadedCount = 0;

static int arePlaying[128];
static int cancelCount = 0;
static int cancelled[16];
static int cancelOwnedCount = 0;
static int arePlayingBankSlotResult = 0;

static int randomQueue[16];
static int randomCount = 0;
static int randomIndex = 0;
static int randomRanges[16][2];
static int probabilityQueue[16];
static int probabilityCount = 0;
static int probabilityIndex = 0;

struct TwinCall {
    CAETwinLoopSoundEntity* self;
    int16 bankSlot, first, second, startFirst, startSecond;
    CAEAudioEntity* entity;
    uint16 minSwap, maxSwap, environment;
    CVector position;
    float volume, frequency, rollOff, doppler;
};
static TwinCall twinInitCalls[8];
static int twinInitCount = 0;
static TwinCall twinPlayCalls[8];
static int twinPlayCount = 0;
static int twinStopCount = 0;
static CAETwinLoopSoundEntity* lastTwinStop = nullptr;

// --- weak stubs: already reversed ------------------------------
// CAESound / CAETwinLoopSoundEntity / CAESoundManager /
// CAEAudioHardware / CAEAudioUtility / CTimer.
asm(".weak AEAudioHardware\n.data\nAEAudioHardware:\n.zero 8192\n"
    ".text");
asm(".weak AESoundManager\n.data\nAESoundManager:\n.zero 65536\n"
    ".text");
asm(".weak _ZN6CTimer22m_snTimeInMillisecondsE\n"
    ".data\n_ZN6CTimer22m_snTimeInMillisecondsE:\n.long 0\n.text");
asm(".weak _ZN6CTimer14m_FrameCounterE\n"
    ".data\n_ZN6CTimer14m_FrameCounterE:\n.long 0\n.text");
asm(".weak _ZN6CTimer11m_UserPauseE\n"
    ".data\n_ZN6CTimer11m_UserPauseE:\n.byte 0\n.text");
asm(".weak _ZN6CTimer11m_CodePauseE\n"
    ".data\n_ZN6CTimer11m_CodePauseE:\n.byte 0\n.text");

__attribute__((weak)) void CAESound::Initialise(
    int16 bankSlot, int16 sound, CAEAudioEntity* audioEntity,
    CVector position, float volume, float rollOff, float frequency,
    float doppler, uint8 frameDelay, uint16 environment,
    float frequencyVariance, int16 playTime) {
    ++initCount;
    m_BankSlotID = bankSlot;
    m_SoundID = sound;
    m_pAudioEntity = audioEntity;
    m_Position = position;
    m_EmittedVolume = volume;
    m_RollOffFactor = rollOff;
    m_RelativeFrequency = frequency;
    m_Doppler = doppler;
    m_FrameDelay = frameDelay;
    m_Environment = environment;
    m_FrequencyVariance = frequencyVariance;
    m_nPlayTime = playTime;
    m_AudioEvent = -1;
}
__attribute__((weak)) void CAESound::StopSoundAndForget() {
    ++stopForgetCount;
    lastStopForget = this;
}
__attribute__((weak)) void CAESound::SetPosition(CVector position) {
    ++setPositionCount;
    lastSetPosition = position;
    m_Position = position;
}
__attribute__((weak)) CAESound::~CAESound() { ++soundDtorCount; }

// Key function: emits the twin loop's vtable/typeinfo.
__attribute__((weak)) void CAETwinLoopSoundEntity::UpdateParameters(
    CAESound*, int16) {}
__attribute__((weak)) CAETwinLoopSoundEntity::
    ~CAETwinLoopSoundEntity() {
    ++twinDtorCount;
}
__attribute__((weak)) void CAETwinLoopSoundEntity::Initialise(
    int16 bankSlot, int16 firstSound, int16 secondSound,
    CAEAudioEntity* audioEntity, uint16 minSwapTime,
    uint16 maxSwapTime, int16 startPercentFirst,
    int16 startPercentSecond) {
    if (twinInitCount < 8)
        twinInitCalls[twinInitCount] = {this,
                                        bankSlot,
                                        firstSound,
                                        secondSound,
                                        startPercentFirst,
                                        startPercentSecond,
                                        audioEntity,
                                        minSwapTime,
                                        maxSwapTime,
                                        0,
                                        CVector(),
                                        0.0f,
                                        0.0f,
                                        0.0f,
                                        0.0f};
    ++twinInitCount;
    m_bCurrentlyInUse = 1;
}
__attribute__((weak)) void CAETwinLoopSoundEntity::PlayTwinLoopSound(
    CVector position, float volume, float frequency, float rollOff,
    float doppler, uint16 environment) {
    if (twinPlayCount < 8)
        twinPlayCalls[twinPlayCount] = {this, 0, 0, 0, 0, 0, nullptr,
                                        0, 0, environment, position,
                                        volume, frequency, rollOff,
                                        doppler};
    ++twinPlayCount;
}
__attribute__((weak)) void
CAETwinLoopSoundEntity::StopSoundAndForget() {
    ++twinStopCount;
    lastTwinStop = this;
    m_bCurrentlyInUse = 0;
}

__attribute__((weak)) CAESound* CAESoundManager::RequestNewSound(
    CAESound* sound) {
    CAESound* result =
        requestReturnsNull ? nullptr
                           : &requestedPool[requestCount % 64];
    if (result)
        std::memcpy(static_cast<void*>(result),
                    static_cast<const void*>(sound), sizeof(CAESound));
    ++requestCount;
    return result;
}
__attribute__((weak)) int16
CAESoundManager::AreSoundsOfThisEventPlayingForThisEntity(
    int16 event, CAEAudioEntity*) {
    return static_cast<int16>(
        (event >= 0 && event < 128) ? arePlaying[event] : 0);
}
__attribute__((weak)) void CAESoundManager::
    CancelSoundsOfThisEventPlayingForThisEntity(int16 event,
                                                CAEAudioEntity*) {
    if (cancelCount < 16)
        cancelled[cancelCount] = event;
    ++cancelCount;
}
__attribute__((weak)) void
CAESoundManager::CancelSoundsOwnedByAudioEntity(CAEAudioEntity*,
                                                uint8) {
    ++cancelOwnedCount;
}
__attribute__((weak)) int16
CAESoundManager::AreSoundsPlayingInBankSlot(int16) {
    return static_cast<int16>(arePlayingBankSlotResult);
}

__attribute__((weak)) uint8 CAEAudioHardware::IsSoundBankLoaded(
    uint16 bank, int16 slot) {
    if (bankCheckCount < 64) {
        bankChecks[bankCheckCount][0] = bank;
        bankChecks[bankCheckCount][1] = slot;
    }
    ++bankCheckCount;
    return (bank == bankFailBank && slot == bankFailSlot) ? 0 : 1;
}
__attribute__((weak)) void CAEAudioHardware::LoadSoundBank(
    uint16 bank, int16 slot) {
    if (loadBankCount < 16) {
        loadBanks[loadBankCount][0] = bank;
        loadBanks[loadBankCount][1] = slot;
    }
    ++loadBankCount;
}
__attribute__((weak)) void CAEAudioHardware::LoadSound(uint16 bank,
                                                       uint16 sound,
                                                       int16 slot) {
    if (loadSoundCount < 16) {
        loadSounds[loadSoundCount][0] = bank;
        loadSounds[loadSoundCount][1] = sound;
        loadSounds[loadSoundCount][2] = slot;
    }
    ++loadSoundCount;
}
__attribute__((weak)) uint8 CAEAudioHardware::IsSoundLoaded(
    uint16, uint16, int16) {
    ++isSoundLoadedCount;
    return soundLoadedResult ? 1 : 0;
}

__attribute__((weak)) int32 CAEAudioUtility::GetRandomNumberInRange(
    int32 min, int32 max) {
    if (randomIndex < 16) {
        randomRanges[randomIndex][0] = min;
        randomRanges[randomIndex][1] = max;
    }
    return randomIndex < randomCount ? randomQueue[randomIndex++]
                                     : min;
}
__attribute__((weak)) uint8 CAEAudioUtility::ResolveProbability(
    float) {
    return probabilityIndex < probabilityCount
               ? static_cast<uint8>(
                     probabilityQueue[probabilityIndex++])
               : 0;
}

// --- strong stubs: base not reversed yet ------------------------
static int8 eventVolumes[128];
int8* CAEAudioEntity::m_pAudioEventVolumes = eventVolumes;
void CAEAudioEntity::UpdateParameters(CAESound*, int16) {}
CAEAudioEntity::~CAEAudioEntity() {}

// --- fixtures ----------------------------------------------------
alignas(16) static uint8 entityBuffer[sizeof(CAEFrontendAudioEntity)];
static CAEFrontendAudioEntity* ent = nullptr;

static void ResetCounters() {
    requestCount = initCount = stopForgetCount = setPositionCount =
        bankCheckCount = loadBankCount = loadSoundCount =
            isSoundLoadedCount = cancelCount = cancelOwnedCount =
                twinInitCount = twinPlayCount = twinStopCount = 0;
    requestReturnsNull = false;
    bankFailBank = bankFailSlot = -1;
    soundLoadedResult = true;
    arePlayingBankSlotResult = 0;
    std::memset(arePlaying, 0, sizeof(arePlaying));
    randomCount = randomIndex = 0;
    probabilityCount = probabilityIndex = 0;
    lastStopForget = nullptr;
    lastTwinStop = nullptr;
    CTimer::m_snTimeInMilliseconds = 100000;
    CTimer::m_FrameCounter = 1000;
    CTimer::m_UserPause = false;
    CTimer::m_CodePause = false;
}

static void ResetAll() {
    std::memset(entityBuffer, 0, sizeof(entityBuffer));
    ent = new (entityBuffer) CAEFrontendAudioEntity();
    for (int i = 0; i < 128; ++i)
        eventVolumes[i] = static_cast<int8>(-i);
    ResetCounters();
}

int main() {
    // Ctor only clears the scratch physical entities and the
    // twin loops' in-use flags / sound pointers (quirk: the
    // frontend fields stay uninitialised, not asserted).
    std::memset(entityBuffer, 0xAA, sizeof(entityBuffer));
    ent = new (entityBuffer) CAEFrontendAudioEntity();
    CHECK(ent->ScratchSound.m_pPhysicalEntity == nullptr);
    CHECK(ent->m_RadioTuneSound.ScratchSound.m_pPhysicalEntity ==
          nullptr);
    CHECK(ent->m_RadioTuneSound.m_bCurrentlyInUse == 0);
    CHECK(ent->m_RadioTuneSound.m_pFirstSoundPtr == nullptr);
    CHECK(ent->m_RadioTuneSoundInPause.m_bCurrentlyInUse == 0);
    CHECK(ent->m_RadioTuneSoundInPause.m_pSecondSoundPtr == nullptr);
    ent->~CAEFrontendAudioEntity();
    CHECK(twinDtorCount == 2);

    // Initialise stamps fields, loads banks, picks a loading
    // track and loads both halves.
    ResetAll();
    ent->m_bWakeupAmplifierEventTriggered = 1;
    randomQueue[randomCount++] = 2;
    ent->Initialise();
    CHECK(ent->m_LastPickupEventFrame == 0);
    CHECK(ent->m_BulletPassBank == 28);
    CHECK(ent->m_nLastRetuneSoundID == -1);
    CHECK(ent->m_BulletPassCount == -1);
    CHECK(ent->m_bWakeupAmplifierEventTriggered == 0);
    CHECK(ent->m_pWakeupAmplifierSound == nullptr);
    CHECK(ent->m_nLoadingTrackIndex == 2);
    CHECK(loadBankCount == 3);
    CHECK(loadBanks[0][0] == 60 && loadBanks[0][1] == 1);
    CHECK(loadBanks[1][0] == 59 && loadBanks[1][1] == 0);
    CHECK(loadBanks[2][0] == 28 && loadBanks[2][1] == 42);
    CHECK(loadSoundCount == 2);
    CHECK(loadSounds[0][0] == 82 && loadSounds[0][1] == 4 &&
          loadSounds[0][2] == 2);
    CHECK(loadSounds[1][0] == 82 && loadSounds[1][1] == 5 &&
          loadSounds[1][2] == 5);
    CHECK(randomRanges[0][0] == 0 && randomRanges[0][1] == 3);

    // Terminate / Reset / IsLoadingTuneActive.
    ResetCounters();
    ent->m_LastPickupEventFrame = 7;
    ent->m_BulletPassBank = 30;
    ent->Terminate();
    CHECK(cancelOwnedCount == 1);
    ent->Reset();
    CHECK(ent->m_LastPickupEventFrame == 0);
    CHECK(ent->m_BulletPassCount == -1);
    CHECK(ent->m_BulletPassBank == 30); // untouched (quirk)
    CHECK(cancelCount == 1 && cancelled[0] == 47);
    arePlaying[50] = 3;
    CHECK(ent->IsLoadingTuneActive() == 3);

    // IsRadioTuneSoundActive follows the pause state.
    ent->m_RadioTuneSound.m_bCurrentlyInUse = 1;
    ent->m_RadioTuneSoundInPause.m_bCurrentlyInUse = 0;
    CHECK(ent->IsRadioTuneSoundActive() == 1);
    CTimer::m_CodePause = true;
    CHECK(ent->IsRadioTuneSoundActive() == 0);
    CTimer::m_CodePause = false;
    ent->m_RadioTuneSound.m_bCurrentlyInUse = 0;

    // Out-of-range and unhandled events request nothing.
    ResetCounters();
    ent->AddAudioEvent(102, 0.0f, 1.0f);
    ent->AddAudioEvent(-1, 0.0f, 1.0f);
    ent->AddAudioEvent(21, 0.0f, 1.0f);
    ent->AddAudioEvent(100, 0.0f, 1.0f);
    CHECK(requestCount == 0 && bankCheckCount == 0);

    // Stereo pair (event 0): volume = table byte + offset,
    // frequency patched, environment stamped, audio event -1.
    ResetCounters();
    ent->AddAudioEvent(0, 2.5f, 0.5f);
    CHECK(requestCount == 2);
    CHECK(requestedPool[0].m_BankSlotID == 0);
    CHECK(requestedPool[0].m_SoundID == 25);
    CHECK(requestedPool[1].m_SoundID == 26);
    CHECK_NEAR(requestedPool[0].m_Position.x, -1.0f);
    CHECK_NEAR(requestedPool[1].m_Position.x, 1.0f);
    CHECK_NEAR(requestedPool[0].m_EmittedVolume, 2.5f); // vol[0]=0
    CHECK_NEAR(requestedPool[0].m_RelativeFrequency, 0.5f);
    CHECK(requestedPool[0].m_Environment == 0x151B);
    CHECK(requestedPool[0].m_AudioEvent == -1);
    CHECK(requestedPool[0].m_pAudioEntity == ent);

    // Missing bank suppresses the pair.
    ResetCounters();
    bankFailBank = 59;
    bankFailSlot = 0;
    ent->AddAudioEvent(0, 0.0f, 1.0f);
    CHECK(requestCount == 0);

    // Bank-60 events and a centre single.
    ResetCounters();
    ent->AddAudioEvent(1, 0.0f, 1.0f);
    ent->AddAudioEvent(5, 0.0f, 2.0f);
    CHECK(bankChecks[0][0] == 60 && bankChecks[0][1] == 1);
    CHECK(requestCount == 3);
    CHECK(requestedPool[0].m_BankSlotID == 1);
    CHECK(requestedPool[2].m_SoundID == 8);
    CHECK_NEAR(requestedPool[2].m_Position.y, 1.0f);
    CHECK_NEAR(requestedPool[2].m_RelativeFrequency, 2.0f);
    CHECK(requestedPool[2].m_Environment == 0x11B);

    // Pickup throttle: one per 5 frames, stamp stored.
    ResetCounters();
    ent->m_LastPickupEventFrame = 0;
    CTimer::m_FrameCounter = 100;
    ent->AddAudioEvent(6, 0.0f, 1.0f);
    CHECK(requestCount == 2);
    CHECK(ent->m_LastPickupEventFrame == 100);
    ent->AddAudioEvent(7, 0.0f, 1.0f);
    CHECK(requestCount == 2); // throttled
    CTimer::m_FrameCounter = 105;
    ent->AddAudioEvent(7, 0.0f, 1.0f);
    CHECK(requestCount == 4);
    CHECK(requestedPool[2].m_SoundID == 16);

    // Cases 14/15/17 ignore frequencyScaling (quirk).
    ResetCounters();
    CTimer::m_FrameCounter = 200;
    ent->AddAudioEvent(14, 0.0f, 9.0f);
    CHECK(requestCount == 2);
    CHECK_NEAR(requestedPool[0].m_RelativeFrequency, 0.841f);
    CHECK_NEAR(requestedPool[1].m_RelativeFrequency, 0.841f);

    // Respray (16): coin flip pitches one side; stamp set.
    ResetCounters();
    probabilityQueue[probabilityCount++] = 0;
    ent->AddAudioEvent(16, 0.0f, 9.0f);
    CHECK(requestCount == 2);
    CHECK(requestedPool[0].m_BankSlotID == 5);
    CHECK(requestedPool[0].m_SoundID == 28);
    CHECK_NEAR(requestedPool[0].m_RelativeFrequency, 1.0f);
    CHECK_NEAR(requestedPool[1].m_RelativeFrequency, 1.18921f);
    CHECK(requestedPool[0].m_AudioEvent == 16);
    CHECK(requestedPool[0].m_Environment == 0x110F);
    CHECK(ent->m_nResprayStartTimeMs == 100000);
    ResetCounters();
    probabilityQueue[probabilityCount++] = 1;
    ent->AddAudioEvent(16, 0.0f, 1.0f);
    CHECK_NEAR(requestedPool[0].m_RelativeFrequency, 1.18921f);
    CHECK_NEAR(requestedPool[1].m_RelativeFrequency, 1.0f);

    // Bullet pass (27): random sound, pan position, variance,
    // count increments; throttled inside 5 frames.
    ResetCounters();
    ent->m_BulletPassBank = 28;
    ent->m_BulletPassCount = 0;
    ent->m_LastBulletPassEventFrame = 0;
    CTimer::m_FrameCounter = 300;
    randomQueue[randomCount++] = 2;
    ent->AddAudioEvent(27, 0.0f, 9.0f);
    CHECK(bankChecks[0][0] == 28 && bankChecks[0][1] == 42);
    CHECK(requestCount == 1);
    CHECK(requestedPool[0].m_BankSlotID == 42);
    CHECK(requestedPool[0].m_SoundID == 2);
    CHECK_NEAR(requestedPool[0].m_Position.x, -0.1f);
    CHECK_NEAR(requestedPool[0].m_Position.y, -1.0f);
    CHECK_NEAR(requestedPool[0].m_RelativeFrequency, 1.0f);
    CHECK_NEAR(requestedPool[0].m_FrequencyVariance, 0.03125f);
    CHECK(requestedPool[0].m_Environment == 0x7);
    CHECK(requestedPool[0].m_AudioEvent == 27);
    CHECK(ent->m_BulletPassCount == 1);
    ent->AddAudioEvent(30, 0.0f, 1.0f);
    CHECK(requestCount == 1); // throttled

    // Bullet bank advance after 11, wrapping 31 -> 28, and
    // only once slot 42 is quiet.
    ResetCounters();
    ent->m_BulletPassCount = 11;
    ent->m_BulletPassBank = 31;
    CTimer::m_FrameCounter = 400;
    arePlayingBankSlotResult = 1;
    ent->AddAudioEvent(28, 0.0f, 1.0f);
    CHECK(loadBankCount == 0 && ent->m_BulletPassBank == 31);
    arePlayingBankSlotResult = 0;
    ent->AddAudioEvent(28, 0.0f, 1.0f);
    CHECK(requestCount == 0);
    CHECK(ent->m_BulletPassBank == 28);
    CHECK(ent->m_BulletPassCount == 0);
    CHECK(loadBankCount == 1 && loadBanks[0][0] == 28 &&
          loadBanks[0][1] == 42);

    // Wakeup amplifier (31): single instance, flag follows
    // request success.
    ResetCounters();
    ent->m_bWakeupAmplifierEventTriggered = 0;
    ent->m_pWakeupAmplifierSound = nullptr;
    ent->AddAudioEvent(31, 0.0f, 1.0f);
    CHECK(requestCount == 1);
    CHECK(ent->m_pWakeupAmplifierSound == &requestedPool[0]);
    CHECK(ent->m_bWakeupAmplifierEventTriggered == 1);
    CHECK(requestedPool[0].m_Environment == 0x11F);
    ent->AddAudioEvent(31, 0.0f, 1.0f);
    CHECK(requestCount == 1); // already triggered
    ent->m_bWakeupAmplifierEventTriggered = 0;
    requestReturnsNull = true;
    ent->AddAudioEvent(31, 0.0f, 1.0f);
    CHECK(ent->m_pWakeupAmplifierSound == nullptr);
    CHECK(ent->m_bWakeupAmplifierEventTriggered == 0);

    // Frontend timer (33): pair + stamp; already playing
    // still refreshes the stamp; missing bank does not.
    ResetCounters();
    ent->m_nLastFrontendTimerCountTimeMs = 0;
    ent->AddAudioEvent(33, 0.0f, 1.0f);
    CHECK(requestCount == 2);
    CHECK(requestedPool[0].m_AudioEvent == 33);
    CHECK(ent->m_nLastFrontendTimerCountTimeMs == 100000);
    ResetCounters();
    arePlaying[33] = 1;
    CTimer::m_snTimeInMilliseconds = 200000;
    ent->AddAudioEvent(33, 0.0f, 1.0f);
    CHECK(requestCount == 0);
    CHECK(ent->m_nLastFrontendTimerCountTimeMs == 200000);
    ResetCounters();
    bankFailBank = 59;
    bankFailSlot = 0;
    ent->AddAudioEvent(33, 0.0f, 1.0f);
    CHECK(ent->m_nLastFrontendTimerCountTimeMs == 200000);

    // Radio retune start/stop (34/35), normal and in-pause.
    ResetCounters();
    ent->m_RadioTuneSound.m_bCurrentlyInUse = 0;
    ent->AddAudioEvent(34, 0.0f, 1.0f);
    CHECK(twinInitCount == 1 && twinPlayCount == 1);
    CHECK(twinInitCalls[0].self == &ent->m_RadioTuneSound);
    CHECK(twinInitCalls[0].bankSlot == 0);
    CHECK(twinInitCalls[0].first == 2 && twinInitCalls[0].second == 1);
    CHECK(twinInitCalls[0].entity == ent);
    CHECK(twinInitCalls[0].minSwap == 200);
    CHECK(twinInitCalls[0].maxSwap == 650);
    CHECK(twinInitCalls[0].startFirst == -1);
    CHECK(twinInitCalls[0].startSecond == -1);
    CHECK(twinPlayCalls[0].environment == 0x14B);
    CHECK_NEAR(twinPlayCalls[0].position.y, 1.0f);
    ent->AddAudioEvent(34, 0.0f, 1.0f);
    CHECK(twinInitCount == 1); // already in use
    ent->AddAudioEvent(35, 0.0f, 1.0f);
    CHECK(twinStopCount == 1);
    CHECK(lastTwinStop == &ent->m_RadioTuneSound);
    ent->AddAudioEvent(35, 0.0f, 1.0f);
    CHECK(twinStopCount == 1); // not in use any more
    ResetCounters();
    CTimer::m_UserPause = true;
    ent->m_RadioTuneSoundInPause.m_bCurrentlyInUse = 0;
    ent->AddAudioEvent(34, 0.0f, 1.0f);
    CHECK(twinInitCalls[0].self == &ent->m_RadioTuneSoundInPause);
    CHECK(twinPlayCalls[0].environment == 0x15B);
    ent->AddAudioEvent(35, 0.0f, 1.0f);
    CHECK(lastTwinStop == &ent->m_RadioTuneSoundInPause);
    CTimer::m_UserPause = false;

    // Singles 37/38/41/42/46.
    ResetCounters();
    ent->AddAudioEvent(37, 0.0f, 9.0f);
    ent->AddAudioEvent(38, 0.0f, 9.0f);
    ent->AddAudioEvent(41, 0.0f, 0.25f);
    ent->AddAudioEvent(46, 0.0f, 9.0f);
    CHECK(requestCount == 4);
    CHECK(requestedPool[0].m_SoundID == 23);
    CHECK_NEAR(requestedPool[0].m_RelativeFrequency, 1.0f);
    CHECK_NEAR(requestedPool[1].m_RelativeFrequency, 0.8909f);
    CHECK(requestedPool[2].m_SoundID == 10);
    CHECK(requestedPool[2].m_Environment == 0x3);
    CHECK_NEAR(requestedPool[2].m_RelativeFrequency, 0.25f);
    CHECK(requestedPool[3].m_SoundID == 9);
    CHECK_NEAR(requestedPool[3].m_FrequencyVariance, 0.0588f);
    CHECK_NEAR(requestedPool[3].m_RelativeFrequency, 1.0f);

    // Guarded singles 47/49/101 and cancels 48/51.
    ResetCounters();
    ent->AddAudioEvent(47, 0.0f, 1.0f);
    arePlaying[47] = 1;
    ent->AddAudioEvent(47, 0.0f, 1.0f);
    ent->AddAudioEvent(48, 0.0f, 1.0f);
    ent->AddAudioEvent(49, 0.0f, 1.0f);
    ent->AddAudioEvent(51, 0.0f, 1.0f);
    ent->AddAudioEvent(101, 0.0f, 1.0f);
    CHECK(requestCount == 3);
    CHECK(requestedPool[0].m_SoundID == 3);
    CHECK(requestedPool[0].m_AudioEvent == 47);
    CHECK(requestedPool[0].m_Environment == 0x103);
    CHECK(requestedPool[1].m_SoundID == 24);
    CHECK(requestedPool[2].m_SoundID == 13);
    CHECK(requestedPool[2].m_Environment == 0x101);
    CHECK(cancelCount == 2 && cancelled[0] == 47 &&
          cancelled[1] == 50);

    // Loading tune (50): both halves loaded, not playing.
    ResetCounters();
    ent->m_nLoadingTrackIndex = 1;
    ent->AddAudioEvent(50, 0.0f, 1.0f);
    CHECK(isSoundLoadedCount == 2);
    CHECK(requestCount == 2);
    CHECK(requestedPool[0].m_BankSlotID == 2);
    CHECK(requestedPool[0].m_SoundID == 2);
    CHECK(requestedPool[1].m_BankSlotID == 5);
    CHECK(requestedPool[1].m_SoundID == 3);
    CHECK(requestedPool[0].m_AudioEvent == 50);
    ResetCounters();
    soundLoadedResult = false;
    ent->AddAudioEvent(50, 0.0f, 1.0f);
    CHECK(requestCount == 0 && isSoundLoadedCount == 1);
    ResetCounters();
    arePlaying[50] = 1;
    ent->AddAudioEvent(50, 0.0f, 1.0f);
    CHECK(requestCount == 0);

    // UpdateParameters: respray stop after 1900 ms.
    ResetCounters();
    CAESound sound;
    sound.m_AudioEvent = 16;
    ent->m_nResprayStartTimeMs = 1000;
    CTimer::m_snTimeInMilliseconds = 2900;
    ent->UpdateParameters(&sound, 10);
    CHECK(stopForgetCount == 0); // not yet (strictly greater)
    CTimer::m_snTimeInMilliseconds = 2901;
    ent->UpdateParameters(&sound, 10);
    CHECK(stopForgetCount == 1 && lastStopForget == &sound);
    ent->UpdateParameters(&sound, 0);
    CHECK(stopForgetCount == 1); // playPosition < 1: no stop
    ent->UpdateParameters(nullptr, 10);
    CHECK(stopForgetCount == 1);

    // UpdateParameters: bullet-pass pan.
    ResetCounters();
    sound.m_AudioEvent = 27;
    ent->UpdateParameters(&sound, 175);
    CHECK(setPositionCount == 1);
    CHECK_NEAR(lastSetPosition.x, -0.1f);
    CHECK_NEAR(lastSetPosition.y, 0.0f);
    CHECK_NEAR(lastSetPosition.z, 0.0f);
    sound.m_AudioEvent = 30;
    ent->UpdateParameters(&sound, 0);
    CHECK_NEAR(lastSetPosition.x, 0.1f);
    CHECK_NEAR(lastSetPosition.z, 1.0f);
    ent->UpdateParameters(&sound, 351);
    CHECK(setPositionCount == 2); // out of range: no pan
    ent->UpdateParameters(&sound, -1);
    CHECK(setPositionCount == 2);

    // UpdateParameters: frontend-timer stop after 100 ms.
    ResetCounters();
    sound.m_AudioEvent = 33;
    ent->m_nLastFrontendTimerCountTimeMs = 5000;
    CTimer::m_snTimeInMilliseconds = 5101;
    ent->UpdateParameters(&sound, 1);
    CHECK(stopForgetCount == 1);

    // UpdateParameters: wakeup forget on finish, including
    // fall-through from a failed respray check (quirk).
    ResetCounters();
    ent->m_pWakeupAmplifierSound = &sound;
    ent->m_bWakeupAmplifierEventTriggered = 1;
    sound.m_AudioEvent = 16;
    ent->UpdateParameters(&sound, -1);
    CHECK(ent->m_pWakeupAmplifierSound == nullptr);
    CHECK(ent->m_bWakeupAmplifierEventTriggered == 0);
    ent->m_pWakeupAmplifierSound = &sound;
    ent->m_bWakeupAmplifierEventTriggered = 1;
    sound.m_AudioEvent = 99;
    ent->UpdateParameters(&sound, 5);
    CHECK(ent->m_pWakeupAmplifierSound == &sound); // not finished
    CAESound other;
    ent->UpdateParameters(&other, -1);
    CHECK(ent->m_pWakeupAmplifierSound == &sound); // wrong sound

    if (failures == 0)
        std::printf("all CAEFrontendAudioEntity tests passed\n");
    return failures ? 1 : 0;
}
