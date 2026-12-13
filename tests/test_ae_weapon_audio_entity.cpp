// Host tests for CAEWeaponAudioEntity (reversed, not verified).
// Weak stubs for symbols already reversed elsewhere in the repo
// come first; strong stubs for not-yet-reversed externals follow.
#include "../source/game/Audio/AEWeaponAudioEntity.h"
#include "../source/game/Core/Timer.h"

#include <cmath>
#include <cstdio>
#include <cstring>

static int g_failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %d: %s\n", __LINE__, #cond);           \
            ++g_failures;                                               \
        }                                                               \
    } while (0)
static bool Near(float a, float b) { return std::fabs(a - b) < 0.001f; }

template <typename T>
static T& Field(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + offset);
}

// --- Controllable stub state ---
struct Request {
    int16 slot, sound;
    float volume, rollOff, frequency, doppler, frequencyVariance;
    uint16 environment;
    int32 audioEvent;
    float clientVariable;
    CVector position;
    void* physical;
};
static Request g_requests[64];
static int g_requestCount = 0;
static CAESound g_pool[16];
static int g_poolIndex = 0;
static bool g_loaded[256][64];
static int g_loadCount = 0;
static int g_lastLoadBank = -1, g_lastLoadSlot = -1;
static uint8 g_loadingTune = 0;
static int8 g_volumes[256];
static int g_stopForgetCount = 0;
static int g_cancelOwnedCount = 0;
static int16 g_playingInSlot = 0;
static int g_cancelSlotCount = 0;
static int16 g_playingEvent = 0;
static float g_randomInRange = 0.0f;
static uint8 g_resolve = 0;
static CVector g_relative(0.0f, 0.0f, 0.0f);
static float g_attenuation = 0.0f;
static void* g_player = nullptr;
static void* g_holdingTask = nullptr;
static int g_findPlayerCalls = 0;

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
    m_AudioEvent = 0;
    m_ClientVariable = 0.0f;
}
__attribute__((weak)) void CAESound::RegisterWithPhysicalEntity(
    CEntity* entity) {
    m_pPhysicalEntity = entity;
}
__attribute__((weak)) void CAESound::StopSoundAndForget() {
    ++g_stopForgetCount;
}
__attribute__((weak)) CAESound::~CAESound() {}

// CAEAudioHardware (Audio/AEAudioHardware.cpp)
class CAEAudioHardware {
public:
    uint8 IsSoundBankLoaded(uint16 bank, int16 slot);
    void LoadSoundBank(uint16 bank, int16 slot);
};
__attribute__((weak)) CAEAudioHardware AEAudioHardware;
__attribute__((weak)) uint8 CAEAudioHardware::IsSoundBankLoaded(
    uint16 bank, int16 slot) {
    return g_loaded[bank & 0xFF][slot & 0x3F] ? 1 : 0;
}
__attribute__((weak)) void CAEAudioHardware::LoadSoundBank(
    uint16 bank, int16 slot) {
    ++g_loadCount;
    g_lastLoadBank = bank;
    g_lastLoadSlot = slot;
}

// CAudioEngine (Audio/AudioEngine.cpp)
class CAudioEngine {
public:
    uint8 IsLoadingTuneActive();
};
__attribute__((weak)) CAudioEngine AudioEngine;
__attribute__((weak)) uint8 CAudioEngine::IsLoadingTuneActive() {
    return g_loadingTune;
}

// CTimer (Core/Timer.cpp), CGame (Core/Game.cpp), CPed (Peds/)
__attribute__((weak)) uint32 CTimer::m_snTimeInMilliseconds = 0;
class CGame {
public:
    static int32 currArea;
};
__attribute__((weak)) int32 CGame::currArea = 0;
class CPed {
public:
    void* GetHoldingTask();
};
__attribute__((weak)) void* CPed::GetHoldingTask() {
    return g_holdingTask;
}
__attribute__((weak)) CPed* FindPlayerPed(int32) {
    ++g_findPlayerCalls;
    return static_cast<CPed*>(g_player);
}

// --- Strong stubs: not reversed yet ---
int8* CAEAudioEntity::m_pAudioEventVolumes = g_volumes;
CAEAudioEntity::~CAEAudioEntity() {}
void CAEAudioEntity::UpdateParameters(CAESound*, int16) {}

class CAESoundManager {
public:
    CAESound* RequestNewSound(CAESound* sound);
    int16 AreSoundsPlayingInBankSlot(int16 slot);
    void CancelSoundsInBankSlot(int16 slot, uint8 a);
    int16 AreSoundsOfThisEventPlayingForThisEntity(
        int16 event, CAEAudioEntity* entity);
    void CancelSoundsOwnedByAudioEntity(CAEAudioEntity* entity,
                                        uint8 a);
};
CAESoundManager AESoundManager;
CAESound* CAESoundManager::RequestNewSound(CAESound* sound) {
    Request& r = g_requests[g_requestCount++];
    r.slot = sound->m_BankSlotID;
    r.sound = sound->m_SoundID;
    r.volume = sound->m_EmittedVolume;
    r.rollOff = sound->m_RollOffFactor;
    r.frequency = sound->m_RelativeFrequency;
    r.doppler = sound->m_Doppler;
    r.frequencyVariance = sound->m_FrequencyVariance;
    r.environment = sound->m_Environment;
    r.audioEvent = sound->m_AudioEvent;
    r.clientVariable = sound->m_ClientVariable;
    r.position = sound->m_Position;
    r.physical = sound->m_pPhysicalEntity;
    return &g_pool[g_poolIndex++ & 15];
}
int16 CAESoundManager::AreSoundsPlayingInBankSlot(int16) {
    return g_playingInSlot;
}
void CAESoundManager::CancelSoundsInBankSlot(int16, uint8) {
    ++g_cancelSlotCount;
}
int16 CAESoundManager::AreSoundsOfThisEventPlayingForThisEntity(
    int16, CAEAudioEntity*) {
    return g_playingEvent;
}
void CAESoundManager::CancelSoundsOwnedByAudioEntity(
    CAEAudioEntity*, uint8) {
    ++g_cancelOwnedCount;
}

class CAEAudioUtility {
public:
    static float GetRandomNumberInRange(float min, float max);
    static uint8 ResolveProbability(float probability);
};
float CAEAudioUtility::GetRandomNumberInRange(float, float) {
    return g_randomInRange;
}
uint8 CAEAudioUtility::ResolveProbability(float) { return g_resolve; }

class CPlaceable;
class CAEAudioEnvironment {
public:
    static void GetPositionRelativeToCamera(CVector* position,
                                            CPlaceable* placeable);
    static float GetDistanceAttenuation(float distance);
};
void CAEAudioEnvironment::GetPositionRelativeToCamera(
    CVector* position, CPlaceable*) {
    *position = g_relative;
}
float CAEAudioEnvironment::GetDistanceAttenuation(float) {
    return g_attenuation;
}

// Original array has 2 entries; index 2 is read by the original
// quirk, so the test provides a sentinel third entry.
float gfWeaponPlaneFrequencyVariations[4] = {1.08f, 1.0f, 2.0f,
                                             0.0f};

namespace {

alignas(8) uint8 g_physicalBuffer[0x800];
CPhysical* Physical() {
    return reinterpret_cast<CPhysical*>(g_physicalBuffer);
}

void ResetState() {
    g_requestCount = 0;
    g_poolIndex = 0;
    g_loadCount = 0;
    g_lastLoadBank = g_lastLoadSlot = -1;
    g_loadingTune = 0;
    g_stopForgetCount = 0;
    g_cancelOwnedCount = 0;
    g_playingInSlot = 0;
    g_cancelSlotCount = 0;
    g_playingEvent = 0;
    g_randomInRange = 0.0f;
    g_resolve = 0;
    g_relative = CVector(0.0f, 0.0f, 0.0f);
    g_attenuation = 0.0f;
    g_player = nullptr;
    g_holdingTask = nullptr;
    g_findPlayerCalls = 0;
    CGame::currArea = 0;
    CTimer::m_snTimeInMilliseconds = 100000;
    std::memset(g_loaded, 0, sizeof(g_loaded));
    g_loaded[143][5] = true;
    g_loaded[36][40] = true;
    g_loaded[138][19] = true;
    g_loaded[39][2] = true;
    for (int i = 0; i < 256; ++i)
        g_volumes[i] = static_cast<int8>(-i % 50);
    std::memset(g_physicalBuffer, 0, sizeof(g_physicalBuffer));
    Field<CVector>(g_physicalBuffer, 0x08) =
        CVector(10.0f, 20.0f, 30.0f);
}

CAEWeaponAudioEntity MakeEntity() {
    CAEWeaponAudioEntity entity;
    std::memset(static_cast<uint8*>(static_cast<void*>(&entity)) +
                    0x90,
                0, 0x28);
    entity.m_pFlameThrowerIdleGasLoopSound = nullptr;
    return entity;
}

} // namespace

int main() {
    // Initialise / Terminate / Reset
    {
        ResetState();
        CAEWeaponAudioEntity e = MakeEntity();
        e.m_nMiniGunState = 9;
        e.Initialise();
        CHECK(e.m_nMiniGunState == 3 && e.m_nChainsawState == 4);
        CHECK(g_loadCount == 1 && g_lastLoadBank == 143 &&
              g_lastLoadSlot == 5);
        g_loadingTune = 1;
        e.Initialise();
        CHECK(g_loadCount == 1);
        e.Terminate();
        CHECK(g_cancelOwnedCount == 1);
        e.m_bMiniGunSpinActive = 1;
        e.m_nLastGunFireTimeMs = 5;
        e.m_pFlameThrowerIdleGasLoopSound = &g_pool[0];
        e.Reset();
        CHECK(g_cancelOwnedCount == 2);
        CHECK(e.m_bMiniGunSpinActive == 0 &&
              e.m_nLastGunFireTimeMs == 0);
        CHECK(e.m_nMiniGunState == 3); // quirk: not reset
        CHECK(e.m_pFlameThrowerIdleGasLoopSound == &g_pool[0]);
    }

    // WeaponFire dispatch + PlayGunSounds near path
    {
        ResetState();
        CAEWeaponAudioEntity e = MakeEntity();
        e.WeaponFire(static_cast<eWeaponType>(22), Physical(), 100);
        // a, b, c-echo, d-echo, c, d, e-left, e-right
        CHECK(g_requestCount == 8);
        CHECK(g_requests[0].sound == 52 &&
              g_requests[1].sound == 53);
        CHECK(Near(g_requests[0].frequency, 1.41421f));
        CHECK(Near(g_requests[0].rollOff, 0.66f));
        CHECK(g_requests[2].sound == 6 &&
              g_requests[2].environment == 0x1005 &&
              Near(g_requests[2].position.x, -1.0f) &&
              g_requests[2].physical == nullptr);
        CHECK(g_requests[4].sound == 6 &&
              g_requests[4].physical == Physical());
        // near: local = volume-3, echo = local + attenuation(0)
        CHECK(Near(g_requests[4].volume,
                   g_volumes[100] - 3.0f));
        CHECK(Near(g_requests[2].volume,
                   g_volumes[100] - 3.0f));
        CHECK(g_requests[6].sound == 8 &&
              g_requests[6].environment == 0x1405 &&
              g_requests[6].audioEvent == 0); // quirk
        // 25 ms throttle
        e.WeaponFire(static_cast<eWeaponType>(22), Physical(), 100);
        CHECK(g_requestCount == 8);
        CTimer::m_snTimeInMilliseconds += 25;
        e.WeaponFire(static_cast<eWeaponType>(35), Physical(), 100);
        CHECK(g_requestCount == 8); // rocket launcher: nothing
        e.WeaponFire(static_cast<eWeaponType>(22), nullptr, 100);
        CHECK(g_requestCount == 8);
    }

    // PlayGunSounds far / mid distance and event 149/152
    {
        ResetState();
        CAEWeaponAudioEntity e = MakeEntity();
        g_relative = CVector(100.0f, 0.0f, 0.0f); // far
        e.PlayGunSounds(Physical(), 1, -1, 2, -1, -1, 100, 0.0f,
                        1.0f, 1.0f);
        CHECK(g_requestCount == 3);
        CHECK(Near(g_requests[1].volume, -100.0f)); // c echo
        CHECK(Near(g_requests[2].volume, g_volumes[100]));
        CTimer::m_snTimeInMilliseconds += 100;
        g_relative = CVector(10.0f, 0.0f, 0.0f); // mid (8/1.25)
        e.PlayGunSounds(Physical(), -1, -1, 2, -1, -1, 100, 0.0f,
                        1.0f, 1.0f);
        CHECK(g_requestCount == 5);
        CHECK(g_requests[3].volume < g_volumes[100]);
        CHECK(g_requests[4].volume < g_volumes[100]);
        // event 152: rollOffScale 1.8, frequency scaled, no e
        CTimer::m_snTimeInMilliseconds += 100;
        e.PlayGunSounds(Physical(), 15, -1, -1, -1, 13, 152, 0.0f,
                        1.0f, 1.0f);
        CHECK(g_requestCount == 6);
        CHECK(Near(g_requests[5].rollOff, 1.8f * 0.66f));
        CHECK(Near(g_requests[5].frequency, 0.7937f));
        CHECK(g_requests[5].audioEvent == 6);
        // event 149: plane index cycles 1 then 2 (quirk sentinel)
        CTimer::m_snTimeInMilliseconds += 100;
        e.PlayGunSounds(Physical(), 15, -1, -1, -1, -1, 149, 0.0f,
                        1.0f, 1.0f);
        CHECK(e.m_nLastWeaponPlaneFrequencyIndex == 1);
        CHECK(Near(g_requests[6].frequency, 1.0f * 0.7937f));
        CTimer::m_snTimeInMilliseconds += 100;
        e.PlayGunSounds(Physical(), 15, -1, -1, -1, -1, 149, 0.0f,
                        1.0f, 1.0f);
        CHECK(e.m_nLastWeaponPlaneFrequencyIndex == 2);
        CHECK(Near(g_requests[7].frequency, 2.0f * 0.7937f));
    }

    // Flame / spray / extinguisher / camera / goggles via WeaponFire
    {
        ResetState();
        CAEWeaponAudioEntity e = MakeEntity();
        e.WeaponFire(static_cast<eWeaponType>(37), Physical(), 101);
        CHECK(g_requestCount == 2);
        CHECK(g_requests[0].slot == 5 && g_requests[0].sound == 83);
        CHECK(Near(g_requests[0].volume, g_volumes[101] - 20.0f));
        CHECK(Near(g_requests[0].frequencyVariance, 0.02f));
        CHECK(g_requests[1].slot == 19 &&
              g_requests[1].sound == 26 &&
              g_requests[1].audioEvent == 2);
        CHECK(e.m_nLastFlameThrowerFireTimeMs ==
              CTimer::m_snTimeInMilliseconds);
        e.WeaponFire(static_cast<eWeaponType>(37), Physical(), 101);
        CHECK(g_requestCount == 2); // loop already running
        e.WeaponFire(static_cast<eWeaponType>(41), Physical(), 102);
        CHECK(g_requests[2].sound == 28 &&
              g_requests[2].audioEvent == 3 &&
              g_requests[2].environment == 0xA4);
        e.WeaponFire(static_cast<eWeaponType>(42), Physical(), 103);
        CHECK(g_requests[3].sound == 9 &&
              g_requests[3].audioEvent == 4);
        e.WeaponFire(static_cast<eWeaponType>(43), Physical(), 104);
        CHECK(g_requests[4].sound == 45 &&
              g_requests[4].environment == 0x90);
        e.WeaponFire(static_cast<eWeaponType>(44), Physical(), 105);
        CHECK(g_requestCount == 7);
        CHECK(g_requests[5].sound == 64 &&
              g_requests[5].environment == 0x1001 &&
              Near(g_requests[5].position.x, -1.0f));
        CHECK(Near(g_requests[5].frequency, 1.0f));
        CHECK(Near(g_requests[6].frequency, 1.18921f));
    }

    // Mini gun fire / spin / stop
    {
        ResetState();
        CAEWeaponAudioEntity e = MakeEntity();
        e.PlayMiniGunFireSounds(Physical(), 151); // spin-up
        CHECK(g_requestCount == 1 && g_requests[0].sound == 14 &&
              g_requests[0].audioEvent == 5 &&
              Near(g_requests[0].doppler, 0.0f));
        CHECK(e.m_bMiniGunSpinActive == 1 &&
              e.m_nMiniGunState == 0);
        e.PlayMiniGunFireSounds(Physical(), 151);
        CHECK(g_requestCount == 1);
        CTimer::m_snTimeInMilliseconds += 100;
        e.PlayMiniGunFireSounds(Physical(), 145);
        CHECK(e.m_bMiniGunFireActive == 1 &&
              e.m_nMiniGunState == 1);
        const int afterFire = g_requestCount;
        e.PlayMiniGunFireSounds(Physical(), 150);
        CHECK(g_requestCount == afterFire); // already firing
        e.PlayMiniGunFireSounds(Physical(), 146); // default: time
        CHECK(g_requestCount == afterFire);
        // stop sound, non-ped physical
        e.m_nMiniGunState = 1;
        e.PlayMiniGunStopSound(Physical());
        CHECK(g_requests[g_requestCount - 1].sound == 63 &&
              g_requests[g_requestCount - 1].audioEvent == 8);
        CHECK(e.m_nMiniGunState == 2);
        e.PlayMiniGunStopSound(Physical());
        CHECK(e.m_nMiniGunState == 2);
        e.PlayMiniGunStopSound(nullptr);
        CHECK(e.m_nMiniGunState == 3);
        // ped physical with +0x738 == 4
        Field<uint8>(g_physicalBuffer, 0x5A) = 2;
        Field<int32>(g_physicalBuffer, 0x738) = 4;
        e.m_nMiniGunState = 1;
        e.PlayMiniGunStopSound(Physical());
        CHECK(Near(g_requests[g_requestCount - 1].rollOff, 1.188f));
        CHECK(Near(g_requests[g_requestCount - 1].frequency,
                   0.7937f));
    }

    // Chainsaw stop / report events
    {
        ResetState();
        CAEWeaponAudioEntity e = MakeEntity();
        e.m_nChainsawState = 1;
        e.PlayChainsawStopSound(Physical());
        CHECK(g_requests[0].slot == 40 && g_requests[0].sound == 2 &&
              g_requests[0].audioEvent == 12);
        CHECK(e.m_nChainsawState == 3);
        g_loaded[36][40] = false;
        e.PlayChainsawStopSound(Physical());
        CHECK(e.m_nChainsawState == 4);
        CHECK(g_loadCount == 0); // never loads (quirk)
        // ReportChainsawEvent bank-missing path
        g_playingInSlot = 1;
        e.ReportChainsawEvent(Physical(), 153);
        CHECK(g_cancelSlotCount == 1 && g_loadCount == 1 &&
              g_lastLoadBank == 36 && g_lastLoadSlot == 40);
        g_loaded[36][40] = true;
        e.m_nChainsawState = 4;
        e.ReportChainsawEvent(Physical(), 153);
        CHECK(g_requests[g_requestCount - 1].sound == 1 &&
              g_requests[g_requestCount - 1].audioEvent == 9);
        CHECK(e.m_nChainsawState == 0);
        CHECK(g_findPlayerCalls == 1); // null player: one call
        e.ReportChainsawEvent(Physical(), 154);
        CHECK(g_requests[g_requestCount - 1].sound == 0 &&
              g_requests[g_requestCount - 1].audioEvent == 10);
        CHECK(e.m_nChainsawState == 1);
        e.ReportChainsawEvent(Physical(), 155);
        CHECK(e.m_nChainsawState == 2);
        e.ReportChainsawEvent(Physical(), 154); // state 2: bail
        CHECK(e.m_nChainsawState == 2);
        // holding task blocks everything, FindPlayerPed twice
        g_player = g_physicalBuffer;
        g_holdingTask = g_physicalBuffer;
        const int callsBefore = g_findPlayerCalls;
        e.m_nChainsawState = 0;
        e.ReportChainsawEvent(Physical(), 153);
        CHECK(g_findPlayerCalls == callsBefore + 2);
        CHECK(e.m_nChainsawState == 0);
    }

    // WeaponReload table
    {
        ResetState();
        CAEWeaponAudioEntity e = MakeEntity();
        e.WeaponReload(static_cast<eWeaponType>(22), Physical(),
                       146);
        CHECK(g_requests[0].sound == 55);
        e.WeaponReload(static_cast<eWeaponType>(22), Physical(),
                       147);
        CHECK(g_requests[1].sound == 66);
        e.WeaponReload(static_cast<eWeaponType>(25), Physical(),
                       146);
        CHECK(g_requests[2].sound == 71);
        e.WeaponReload(static_cast<eWeaponType>(25), Physical(),
                       147);
        CHECK(g_requests[3].sound == 72);
        e.WeaponReload(static_cast<eWeaponType>(33), Physical(),
                       147);
        CHECK(g_requestCount == 4); // country rifle: player only
        e.WeaponReload(static_cast<eWeaponType>(33), Physical(),
                       146);
        CHECK(g_requests[4].sound == 32 &&
              Near(g_requests[4].volume, g_volumes[146] - 6.0f));
        e.WeaponReload(static_cast<eWeaponType>(37), Physical(),
                       146);
        CHECK(g_requestCount == 5);
    }

    // Flame idle gas loop + stealth kill
    {
        ResetState();
        CAEWeaponAudioEntity e = MakeEntity();
        e.PlayFlameThrowerIdleGasLoop(Physical());
        CHECK(g_requestCount == 1 && g_requests[0].sound == 10);
        CHECK(e.m_pFlameThrowerIdleGasLoopSound == &g_pool[0]);
        e.PlayFlameThrowerIdleGasLoop(Physical());
        CHECK(g_requestCount == 1);
        e.StopFlameThrowerIdleGasLoop();
        CHECK(g_stopForgetCount == 1 &&
              e.m_pFlameThrowerIdleGasLoopSound == nullptr);
        e.ReportStealthKill(static_cast<eWeaponType>(8), Physical(),
                            106);
        CHECK(g_requestCount == 1); // katana: nothing
        e.ReportStealthKill(static_cast<eWeaponType>(4), Physical(),
                            106);
        CHECK(g_requestCount == 3);
        CHECK(g_requests[1].sound == 81 &&
              g_requests[1].audioEvent == 13 &&
              Near(g_requests[1].clientVariable, 100000.0f));
        CHECK(g_requests[2].slot == 2 &&
              g_requests[2].sound == 47 &&
              g_requests[2].audioEvent == 14);
    }

    // UpdateParameters
    {
        ResetState();
        CAEWeaponAudioEntity e = MakeEntity();
        CAESound sound;
        std::memset(static_cast<void*>(&sound), 0, sizeof(sound));
        // negative playPosition
        e.m_pFlameThrowerIdleGasLoopSound = &sound;
        e.UpdateParameters(&sound, -2);
        CHECK(e.m_pFlameThrowerIdleGasLoopSound == &sound);
        e.UpdateParameters(&sound, -1);
        CHECK(e.m_pFlameThrowerIdleGasLoopSound == nullptr);
        sound.m_AudioEvent = 8;
        e.m_nMiniGunState = 2;
        e.UpdateParameters(&sound, -1);
        CHECK(e.m_nMiniGunState == 3);
        // event 1 area fade
        sound.m_AudioEvent = 1;
        sound.m_EmittedVolume = 5.0f;
        e.UpdateParameters(&sound, 0);
        CHECK(Near(sound.m_EmittedVolume, 5.0f)); // currArea 0
        CGame::currArea = 1;
        e.UpdateParameters(&sound, 0);
        CHECK(Near(sound.m_EmittedVolume, 4.0f));
        // default fade
        sound.m_AudioEvent = 99;
        sound.m_EmittedVolume = 2.0f;
        e.UpdateParameters(&sound, 0);
        CHECK(Near(sound.m_EmittedVolume, 0.0f));
        // flame loop fade up / timeout stop
        sound.m_AudioEvent = 2;
        e.m_nLastFlameThrowerFireTimeMs =
            CTimer::m_snTimeInMilliseconds;
        sound.m_EmittedVolume = g_volumes[0x91] - 20.0f;
        e.UpdateParameters(&sound, 0);
        CHECK(Near(sound.m_EmittedVolume,
                   g_volumes[0x91] - 18.0f));
        e.m_nLastFlameThrowerFireTimeMs =
            CTimer::m_snTimeInMilliseconds - 301;
        e.UpdateParameters(&sound, 0);
        CHECK(g_stopForgetCount == 1 &&
              e.m_nLastFlameThrowerFireTimeMs == 0);
        // mini gun fire loop timeout plays stop sound
        sound.m_AudioEvent = 6;
        sound.m_pPhysicalEntity =
            reinterpret_cast<CEntity*>(Physical());
        e.m_nLastMiniGunFireTimeMs =
            CTimer::m_snTimeInMilliseconds - 301;
        e.m_nMiniGunState = 0;
        e.m_bMiniGunFireActive = 1;
        e.UpdateParameters(&sound, 0);
        CHECK(g_requests[g_requestCount - 1].sound == 63);
        CHECK(e.m_bMiniGunFireActive == 0);
        // chainsaw rev: state 2 -> 1 after 400 ms
        sound.m_AudioEvent = 10;
        e.m_nChainsawState = 2;
        e.m_nLastChainsawEventTimeMs =
            CTimer::m_snTimeInMilliseconds - 401;
        e.UpdateParameters(&sound, 0);
        CHECK(e.m_nChainsawState == 1);
        // state 1 frequency ramp, then stop sound after 300 ms
        sound.m_RelativeFrequency = 0.5f;
        e.m_nLastChainsawEventTimeMs =
            CTimer::m_snTimeInMilliseconds - 301;
        e.UpdateParameters(&sound, 0);
        CHECK(Near(sound.m_RelativeFrequency, 0.53f));
        CHECK(g_requests[g_requestCount - 1].sound == 2);
        // event 12 playPosition gate
        sound.m_AudioEvent = 12;
        e.m_nChainsawState = 3;
        e.UpdateParameters(&sound, 1000);
        CHECK(e.m_nChainsawState == 3);
        e.UpdateParameters(&sound, 1001);
        CHECK(e.m_nChainsawState == 0);
        // stealth frequency steps
        sound.m_AudioEvent = 13;
        sound.m_ClientVariable =
            static_cast<float>(CTimer::m_snTimeInMilliseconds -
                               821);
        sound.m_RelativeFrequency = 0.0f;
        e.UpdateParameters(&sound, 0);
        CHECK(Near(sound.m_RelativeFrequency, 0.84f));
        sound.m_AudioEvent = 14;
        sound.m_ClientVariable =
            static_cast<float>(CTimer::m_snTimeInMilliseconds -
                               2201);
        e.UpdateParameters(&sound, 0);
        CHECK(Near(sound.m_RelativeFrequency, 1.0f));
    }

    // Bank gate: load requested, nothing played
    {
        ResetState();
        g_loaded[143][5] = false;
        CAEWeaponAudioEntity e = MakeEntity();
        e.PlayCameraSound(Physical(), 104, -14.0f);
        CHECK(g_requestCount == 0 && g_loadCount == 1);
        g_loadingTune = 1;
        e.PlayCameraSound(Physical(), 104, -14.0f);
        CHECK(g_loadCount == 1);
    }

    if (g_failures == 0)
        std::printf("all CAEWeaponAudioEntity tests passed\n");
    return g_failures ? 1 : 0;
}
