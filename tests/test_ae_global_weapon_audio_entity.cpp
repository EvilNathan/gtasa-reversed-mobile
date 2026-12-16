// Host tests for CAEGlobalWeaponAudioEntity (reversed, not
// verified). Weak stubs for symbols already reversed elsewhere
// come first; strong stubs for the not-yet-reversed base and
// other externals follow. No libc/libm/std::/new/delete or
// vtable/typeinfo stubs; the vptr is never asserted.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../source/game/Audio/AEGlobalWeaponAudioEntity.h"
#include "../source/game/Core/Timer.h"

static int g_failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %d: %s\n", __LINE__, #cond);              \
            ++g_failures;                                               \
        }                                                               \
    } while (0)
static bool Near(float a, float b) {
    return std::fabs(a - b) < 0.001f;
}
template <typename T>
static T& Field(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) +
                                 offset);
}

// --- Controllable stub state ---
struct InitCall {
    int16 slot, sound, playTime;
    CAEAudioEntity* entity;
    CVector position;
    float volume, rollOff, frequency, doppler, variance;
    uint8 frameDelay;
    uint16 environment;
};
static InitCall g_inits[64];
static int g_initCount = 0;
static int g_registerCount = 0;
static void* g_registered = nullptr;
static CAESound g_pool[64];
static int g_poolIndex = 0;
static int g_requestCount = 0;
static float g_reqRoll[64], g_reqFreq[64];
static uint16 g_reqEnv[64];
static CAESound* g_stopped[64];
static int g_stopCount = 0;
static bool g_loaded[256][64];
static int g_loadCount = 0, g_lastLoadBank = -1,
           g_lastLoadSlot = -1;
static uint8 g_loadingTune = 0;
static int g_fireCount = 0, g_reloadCount = 0;
static int g_lastFireEvent = -1, g_lastReloadEvent = -1;
static int g_reportCount = 0, g_lastReportEvent = -1;
static int g_lastReportWeapon = -1;
static void* g_lastReportPhysical = nullptr;
static int g_randomQueue[64];
static int g_randomHead = 0, g_randomTail = 0;
static int g_randomRanges[64][2];
static CVector g_playerCoors(1000.0f, 0.0f, 0.0f);
static int8 g_volumes[256];
static void QueueRandom(int v) {
    g_randomQueue[g_randomTail++] = v;
}

// --- Weak stubs: symbols already reversed elsewhere ---
// CAEWeaponAudioEntity (Audio/AEWeaponAudioEntity.cpp)
__attribute__((weak)) void CAEWeaponAudioEntity::UpdateParameters(
    CAESound*, int16) {}
__attribute__((weak)) void CAEWeaponAudioEntity::WeaponFire(
    eWeaponType, CPhysical*, int32 event) {
    ++g_fireCount;
    g_lastFireEvent = event;
}
__attribute__((weak)) void CAEWeaponAudioEntity::WeaponReload(
    eWeaponType, CPhysical*, int32 event) {
    ++g_reloadCount;
    g_lastReloadEvent = event;
}

// CAESound (Audio/AESound.cpp)
__attribute__((weak)) void CAESound::Initialise(
    int16 bankSlot, int16 sound, CAEAudioEntity* audioEntity,
    CVector position, float volume, float rollOff, float frequency,
    float doppler, uint8 frameDelay, uint16 environment,
    float frequencyVariance, int16 playTime) {
    InitCall& c = g_inits[g_initCount++];
    c = {bankSlot, sound,    playTime, audioEntity, position,
         volume,   rollOff,  frequency, doppler,    frequencyVariance,
         frameDelay, environment};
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
}
__attribute__((weak)) void CAESound::RegisterWithPhysicalEntity(
    CEntity* entity) {
    ++g_registerCount;
    g_registered = entity;
    m_pPhysicalEntity = entity;
}
__attribute__((weak)) void CAESound::StopSound() {
    g_stopped[g_stopCount++] = this;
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
    void ReportWeaponEvent(int32 event, eWeaponType weapon,
                           CPhysical* physical);
};
__attribute__((weak)) CAudioEngine AudioEngine;
__attribute__((weak)) uint8 CAudioEngine::IsLoadingTuneActive() {
    return g_loadingTune;
}
__attribute__((weak)) void CAudioEngine::ReportWeaponEvent(
    int32 event, eWeaponType weapon, CPhysical* physical) {
    ++g_reportCount;
    g_lastReportEvent = event;
    g_lastReportWeapon = weapon;
    g_lastReportPhysical = physical;
}

// CAESoundManager (Audio/AESoundManager.cpp)
class CAESoundManager {
public:
    CAESound* RequestNewSound(CAESound* sound);
};
__attribute__((weak)) CAESoundManager AESoundManager;
__attribute__((weak)) CAESound* CAESoundManager::RequestNewSound(
    CAESound* sound) {
    g_reqRoll[g_requestCount] = sound->m_RollOffFactor;
    g_reqFreq[g_requestCount] = sound->m_RelativeFrequency;
    g_reqEnv[g_requestCount] = sound->m_Environment;
    ++g_requestCount;
    return &g_pool[g_poolIndex++];
}

// CAEAudioUtility (Audio/AEAudioUtility.cpp)
class CAEAudioUtility {
public:
    static int32 GetRandomNumberInRange(int32 min, int32 max);
};
__attribute__((weak)) int32
CAEAudioUtility::GetRandomNumberInRange(int32 min, int32 max) {
    g_randomRanges[g_randomHead][0] = min;
    g_randomRanges[g_randomHead][1] = max;
    assert(g_randomHead < g_randomTail);
    return g_randomQueue[g_randomHead++];
}

// CTimer (Core/Timer.cpp), CWeather (Renderer/Weather.cpp),
// TheCamera (Core/Camera.cpp)
__attribute__((weak)) uint32 CTimer::m_snTimeInMilliseconds = 0;
__attribute__((weak)) uint32 CTimer::m_FrameCounter = 0;
class CWeather {
public:
    static int16 WeatherRegion asm("_ZN8CWeather13WeatherRegionE");
    static float Foggyness_SF asm("_ZN8CWeather12Foggyness_SFE");
};
__attribute__((weak)) int16 CWeather::WeatherRegion = 0;
__attribute__((weak)) float CWeather::Foggyness_SF = 0.0f;
__attribute__((weak)) alignas(16) uint8 TheCamera[0x1000]
    asm("TheCamera");

// --- Strong stubs: not-yet-reversed base / externals ---
// CAEAudioEntity base (inert; only its storage is used here).
int8* CAEAudioEntity::m_pAudioEventVolumes = g_volumes;
CAEAudioEntity::~CAEAudioEntity() {}
void CAEAudioEntity::UpdateParameters(CAESound*, int16) {}

// FindPlayerCoors (Core/player.cpp, not reversed yet).
CVector FindPlayerCoors(int32) asm("_Z15FindPlayerCoorsi");
CVector FindPlayerCoors(int32) { return g_playerCoors; }

// Globals only this class touches in the repo so far.
float gfRocketFrequencyVariations[3] = {1.08f, 1.0f, 0.92f};
CAESound* pFogHorn = nullptr;
CAESound* pWaterfall[3] = {nullptr, nullptr, nullptr};

static void SetPos(void* entity, float x, float y, float z) {
    Field<void*>(entity, 0x18) = nullptr;
    Field<CVector>(entity, 0x08) = CVector(x, y, z);
}

int main() {
    std::srand(1);
    CAEGlobalWeaponAudioEntity entity;
    alignas(16) static uint8 gunBuffer[0x198];
    alignas(16) static uint8 physBuffer[0x198];
    std::memset(gunBuffer, 0, sizeof(gunBuffer));
    std::memset(physBuffer, 0, sizeof(physBuffer));
    std::memset(TheCamera, 0, sizeof(TheCamera));
    entity.m_pGunFirePhysical =
        reinterpret_cast<CPhysical*>(gunBuffer);
    entity.m_nLastMissileFrequencyIndex = 0;
    CPhysical* physical =
        reinterpret_cast<CPhysical*>(physBuffer);
    SetPos(physical, 10.0f, 20.0f, 30.0f);
    g_volumes[148] = 20;

    // AddAudioEvent dispatch.
    entity.AddAudioEvent(145, static_cast<eWeaponType>(22),
                         physical);
    entity.AddAudioEvent(149, static_cast<eWeaponType>(22),
                         physical);
    entity.AddAudioEvent(146, static_cast<eWeaponType>(22),
                         physical);
    entity.AddAudioEvent(147, static_cast<eWeaponType>(22),
                         physical);
    entity.AddAudioEvent(144, static_cast<eWeaponType>(22),
                         physical);
    entity.AddAudioEvent(145, static_cast<eWeaponType>(22),
                         nullptr);
    CHECK(g_fireCount == 2 && g_lastFireEvent == 149);
    CHECK(g_reloadCount == 2 && g_lastReloadEvent == 147);

    // ProjectileFire: other weapons are silent, index untouched.
    entity.ProjectileFire(static_cast<eWeaponType>(22), physical,
                          148);
    CHECK(g_initCount == 0);
    CHECK(entity.m_nLastMissileFrequencyIndex == 0);

    // Both banks loaded: two sounds, index 0 -> 1 (freq 1.0).
    g_loaded[143][5] = true;
    g_loaded[138][19] = true;
    entity.ProjectileFire(static_cast<eWeaponType>(19), physical,
                          148);
    CHECK(entity.m_nLastMissileFrequencyIndex == 1);
    CHECK(g_initCount == 2 && g_registerCount == 2 &&
          g_requestCount == 2);
    CHECK(g_inits[0].slot == 5 && g_inits[0].sound == 68);
    CHECK(Near(g_inits[0].volume, 12.0f)); // 20 - 8
    CHECK(Near(g_inits[0].rollOff, 3.0f));
    CHECK(Near(g_inits[0].frequency, 1.0f));
    CHECK(Near(g_inits[0].doppler, 1.0f));
    CHECK(g_inits[0].frameDelay == 0 &&
          g_inits[0].environment == 0x80 &&
          Near(g_inits[0].variance, 0.02f) &&
          g_inits[0].playTime == 0);
    CHECK(Near(g_inits[0].position.x, 10.0f) &&
          Near(g_inits[0].position.z, 30.0f));
    CHECK(g_inits[1].slot == 19 && g_inits[1].sound == 26);
    CHECK(Near(g_inits[1].frequency, 1.25f));

    // Index wraps 2 -> 0 after weapon 20 (freq 0.92 then 1.08).
    entity.ProjectileFire(static_cast<eWeaponType>(20), physical,
                          148);
    CHECK(entity.m_nLastMissileFrequencyIndex == 2);
    CHECK(Near(g_inits[2].frequency, 0.92f));
    entity.ProjectileFire(static_cast<eWeaponType>(20), physical,
                          148);
    CHECK(entity.m_nLastMissileFrequencyIndex == 0);
    CHECK(Near(g_inits[4].frequency, 1.08f));

    // First bank missing: index still advances; load only when
    // no loading tune is active.
    g_loaded[143][5] = false;
    g_loadingTune = 1;
    int loads = g_loadCount, inits = g_initCount;
    entity.ProjectileFire(static_cast<eWeaponType>(19), physical,
                          148);
    CHECK(entity.m_nLastMissileFrequencyIndex == 1);
    CHECK(g_loadCount == loads && g_initCount == inits);
    g_loadingTune = 0;
    entity.ProjectileFire(static_cast<eWeaponType>(19), physical,
                          148);
    CHECK(g_loadCount == loads + 1 && g_lastLoadBank == 143 &&
          g_lastLoadSlot == 5);

    // Second bank missing: loaded unconditionally (quirk).
    g_loaded[143][5] = true;
    g_loaded[138][19] = false;
    g_loadingTune = 1;
    inits = g_initCount;
    entity.ProjectileFire(static_cast<eWeaponType>(19), physical,
                          148);
    CHECK(g_initCount == inits + 1);
    CHECK(g_lastLoadBank == 138 && g_lastLoadSlot == 19);
    g_loadingTune = 0;

    // UpdateParameters clears only on playPosition == -1.
    CAESound dummy;
    pFogHorn = &dummy;
    pWaterfall[1] = &dummy;
    entity.UpdateParameters(&dummy, 0);
    CHECK(pFogHorn == &dummy && pWaterfall[1] == &dummy);
    entity.UpdateParameters(&dummy, -1);
    CHECK(pFogHorn == nullptr && pWaterfall[1] == &dummy);
    entity.UpdateParameters(&dummy, -1);
    CHECK(pWaterfall[1] == nullptr);
    entity.UpdateParameters(&dummy, -1); // no match: harmless

    // PickAmbientGunFire.
    int32 shots = -1, delay = -1;
    eWeaponType weapon = static_cast<eWeaponType>(0);
    QueueRandom(0);
    QueueRandom(10);
    QueueRandom(200);
    entity.PickAmbientGunFire(shots, weapon, delay);
    CHECK(shots == 10 && weapon == 30 && delay == 200);
    QueueRandom(1);
    QueueRandom(3);
    QueueRandom(700);
    entity.PickAmbientGunFire(shots, weapon, delay);
    CHECK(shots == 3 && weapon == 22 && delay == 700);
    QueueRandom(2); // other pick: outputs unchanged (quirk)
    entity.PickAmbientGunFire(shots, weapon, delay);
    CHECK(shots == 3 && weapon == 22 && delay == 700);

    // ServiceAmbientGunFire: state 0, region 1, frame gate.
    CTimer::m_snTimeInMilliseconds = 1000;
    CTimer::m_FrameCounter = 1;
    CWeather::WeatherRegion = 1;
    SetPos(TheCamera, 0.0f, 0.0f, 50.0f);
    int randomHead = g_randomHead;
    entity.ServiceAmbientGunFire();
    CHECK(g_randomHead == randomHead); // gated, nothing picked

    // Frame gate open: dummy placed 40..80 from camera, z
    // capped at 20, pick AK x2 delay 100. LastTime stays 1000.
    CTimer::m_FrameCounter = 0;
    QueueRandom(0);
    QueueRandom(2);
    QueueRandom(100);
    entity.ServiceAmbientGunFire();
    CVector gunPos = Field<CVector>(gunBuffer, 0x08);
    float flat = std::sqrt(gunPos.x * gunPos.x +
                           gunPos.y * gunPos.y);
    CHECK(flat >= 39.9f && flat <= 80.1f);
    CHECK(Near(gunPos.z, 20.0f));

    // State 1: delay not elapsed yet.
    CTimer::m_snTimeInMilliseconds = 1050;
    entity.ServiceAmbientGunFire();
    CHECK(g_reportCount == 0);

    // Shot 1 at t=1100, player far: report, flags, AK delay.
    gunBuffer[0x5A] = 0xFF;
    CTimer::m_snTimeInMilliseconds = 1100;
    QueueRandom(200);
    entity.ServiceAmbientGunFire();
    CHECK(g_reportCount == 1 && g_lastReportEvent == 145 &&
          g_lastReportWeapon == 30 &&
          g_lastReportPhysical == gunBuffer);
    CHECK(gunBuffer[0x5A] == 0xFE); // (0xFF & 0xF8) | 6
    CHECK(g_randomRanges[g_randomHead - 1][0] == 90 &&
          g_randomRanges[g_randomHead - 1][1] == 450);

    // Shot 2 at t=1300: GunShots hits 0, percent roll (srand(1)
    // third rand) is 59 > 39, so back to state 0.
    CTimer::m_snTimeInMilliseconds = 1300;
    entity.ServiceAmbientGunFire();
    CHECK(g_reportCount == 2);

    // State 0 again: pistol pick, then player close -> state 0
    // without a report.
    QueueRandom(1);
    QueueRandom(2);
    QueueRandom(500);
    entity.ServiceAmbientGunFire();
    gunPos = Field<CVector>(gunBuffer, 0x08);
    g_playerCoors = gunPos;
    CTimer::m_snTimeInMilliseconds = 2000;
    entity.ServiceAmbientGunFire();
    CHECK(g_reportCount == 2);
    g_playerCoors = CVector(1000.0f, 0.0f, 0.0f);

    // Fog horn (region 0, foggy, camera at vFogHornPosition).
    CWeather::WeatherRegion = 0;
    CWeather::Foggyness_SF = 1.0f;
    SetPos(TheCamera, -2683.0f, 1445.0f, 37.0f);
    g_loaded[59][0] = true;
    inits = g_initCount;
    int requests = g_requestCount;
    CTimer::m_snTimeInMilliseconds = 3000;
    entity.ServiceAmbientGunFire();
    CHECK(g_initCount == inits + 1);
    CHECK(g_inits[inits].slot == 17 && g_inits[inits].sound == 13);
    CHECK(Near(g_inits[inits].volume, 12.0f));
    CHECK(Near(g_reqRoll[requests], 60.0f));
    CHECK(Near(g_reqFreq[requests], 1.0f));
    CHECK(g_reqEnv[requests] == 4);
    CHECK(pFogHorn != nullptr);

    // State 2: stops only after LastTime + 5000.
    int stops = g_stopCount;
    CTimer::m_snTimeInMilliseconds = 8000;
    entity.ServiceAmbientGunFire();
    CHECK(g_stopCount == stops);
    CTimer::m_snTimeInMilliseconds = 8001;
    entity.ServiceAmbientGunFire();
    CHECK(g_stopCount == stops + 1 &&
          g_stopped[stops] == pFogHorn);

    // State 3: second fog horn after LastTime + 6500, freq 1.2.
    pFogHorn = nullptr; // simulate finished sound
    CTimer::m_snTimeInMilliseconds = 9500;
    inits = g_initCount;
    entity.ServiceAmbientGunFire();
    CHECK(g_initCount == inits);
    CTimer::m_snTimeInMilliseconds = 9501;
    requests = g_requestCount;
    entity.ServiceAmbientGunFire();
    CHECK(g_initCount == inits + 1);
    CHECK(Near(g_inits[inits].position.y, 1804.0f));
    CHECK(Near(g_reqFreq[requests], 1.2f));
    CHECK(pFogHorn != nullptr);

    // State 4: stop after 5000, back to state 0.
    stops = g_stopCount;
    CTimer::m_snTimeInMilliseconds = 14502;
    entity.ServiceAmbientGunFire();
    CHECK(g_stopCount == stops + 1);

    // Waterfall (region 3, camera at vWaterfallPosition2).
    CWeather::WeatherRegion = 3;
    SetPos(TheCamera, 2085.8f, 1905.5f, 11.3f);
    g_loaded[39][2] = true;
    inits = g_initCount;
    requests = g_requestCount;
    entity.ServiceAmbientGunFire();
    CHECK(g_initCount == inits + 3);
    for (int i = 0; i < 3; ++i) {
        CHECK(g_inits[inits + i].slot == 2 &&
              g_inits[inits + i].sound == 3);
        CHECK(Near(g_inits[inits + i].volume, -3.0f));
        CHECK(Near(g_reqRoll[requests + i], 2.5f));
        CHECK(g_reqEnv[requests + i] == 4);
        CHECK(pWaterfall[i] != nullptr);
    }
    CHECK(Near(g_reqFreq[requests], 1.0f));
    CHECK(Near(g_reqFreq[requests + 1], 1.01f));
    CHECK(Near(g_reqFreq[requests + 2], 0.99f));
    CHECK(Near(g_inits[inits].position.x, 2075.3f));

    // State 5: keeps playing while near, stops when far.
    stops = g_stopCount;
    entity.ServiceAmbientGunFire();
    CHECK(g_stopCount == stops);
    SetPos(TheCamera, 0.0f, 0.0f, 0.0f);
    entity.ServiceAmbientGunFire();
    CHECK(g_stopCount == stops + 3);

    // Region 4 and low foggyness: nothing starts.
    CWeather::WeatherRegion = 4;
    inits = g_initCount;
    entity.ServiceAmbientGunFire();
    CWeather::WeatherRegion = 0;
    CWeather::Foggyness_SF = 0.4f;
    SetPos(TheCamera, -2683.0f, 1445.0f, 37.0f);
    entity.ServiceAmbientGunFire();
    CHECK(g_initCount == inits);

    if (g_failures == 0)
        std::printf("all checks passed\n");
    return g_failures ? 1 : 0;
}
