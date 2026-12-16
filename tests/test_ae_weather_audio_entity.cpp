// Host tests for CAEWeatherAudioEntity. Weak stubs for symbols
// already reversed elsewhere come first; strong inert stubs for
// the not-yet-reversed base and other externals follow. No
// libc/libm/std::/new/delete or vtable/typeinfo stubs (base
// typeinfo comes from defining its virtual below). The vptr is
// never asserted.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "../source/game/Audio/AEAudioHardware.h"
#include "../source/game/Audio/AEAudioUtility.h"
#include "../source/game/Audio/AESoundManager.h"
#include "../source/game/Audio/AEWeatherAudioEntity.h"
#include "../source/game/Core/Camera.h"
#include "../source/game/Core/World.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 0.01f)

// Minimal declarations matching AEWeatherAudioEntity.cpp.
class CGame {
public:
    static int32 currArea;
};
class CWeather {
public:
    static float Rain;
    static float WindClipped;
    static int32 LightningDuration;
};
class CCullZones {
public:
    static bool CamNoRain();
    static bool PlayerNoRain();
};
class CPed;
CPed* FindPlayerPed(int32 player);

// --- recording / control state ---------------------------------
struct InitCall {
    int16 bankSlot, soundId, playTime;
    CAEAudioEntity* entity;
    CVector position;
    float volume, rollOff, frequency, doppler, variance;
    uint8 frameDelay;
    uint16 environment;
    int32 audioEvent; // patched after Initialise, read at request
    uint16 envAtRequest;
};
static InitCall initCalls[32];
static int initCount = 0;
static int requestCount = 0;
static bool bankLoaded = true;
static int isBankCalls[16][2];
static int isBankCount = 0;
static int loadBankCalls[16][2];
static int loadBankCount = 0;
static bool eventPlaying[8] = {};
static int arePlayingCount = 0;
static int soundStopCount = 0;
static int twinStopCount = 0;
static CAETwinLoopSoundEntity* twinStopped[4];
static int twinInitCount = 0;
static int16 twinInitArgs[4][4];
static int twinPlayCount = 0;
static float twinPlayVolume[4];
static uint16 twinPlayEnv[4];
static int twinUpdateCount = 0;
static bool twinSwitch = false;
static uint8 resolveResult = 0;
static float randomResult = 0.0f;
static int8 eventVolumes[256];
static CEntity* losHit = nullptr;
static bool losColAtStart = false;
static int losCount = 0;
static CVector losStart, losEnd;
static uint8 playerBuffer[0x720];
static bool playerPresent = false;

// --- weak stubs: already reversed ------------------------------
// CAESound, CAEAudioHardware, CAESoundManager,
// CAETwinLoopSoundEntity, CAEAudioUtility, CWorld, CVector,
// TheCamera.
asm(".weak AEAudioHardware\n.data\nAEAudioHardware:\n.zero 8192\n"
    ".text");
asm(".weak AESoundManager\n.data\nAESoundManager:\n.zero 65536\n"
    ".text");
asm(".weak TheCamera\n.data\nTheCamera:\n.zero 8192\n"
    ".text");

__attribute__((weak)) void CAESound::Initialise(
    int16 bankSlot, int16 sound, CAEAudioEntity* audioEntity,
    CVector position, float volume, float rollOff, float frequency,
    float doppler, uint8 frameDelay, uint16 environment,
    float frequencyVariance, int16 playTime) {
    if (initCount < 32)
        initCalls[initCount] = {bankSlot, sound, playTime, audioEntity,
                                position, volume, rollOff, frequency,
                                doppler, frequencyVariance, frameDelay,
                                environment, -999, 0};
    ++initCount;
    m_BankSlotID = bankSlot;
    m_SoundID = sound;
    m_pAudioEntity = audioEntity;
    m_AudioEvent = -1; // as the real Initialise does
    m_Position = position;
    m_EmittedVolume = volume;
    m_RelativeFrequency = frequency;
    m_Environment = environment;
    m_nPlayTime = playTime;
}
__attribute__((weak)) CAESound::~CAESound() {}
__attribute__((weak)) void CAESound::StopSoundAndForget() {
    ++soundStopCount;
}
__attribute__((weak)) CAESound* CAESoundManager::RequestNewSound(
    CAESound* sound) {
    if (requestCount < 32 && initCount > 0) {
        initCalls[requestCount].audioEvent = sound->m_AudioEvent;
        initCalls[requestCount].envAtRequest = sound->m_Environment;
    }
    ++requestCount;
    return sound;
}
__attribute__((weak)) int16
CAESoundManager::AreSoundsOfThisEventPlayingForThisEntity(
    int16 event, CAEAudioEntity*) {
    ++arePlayingCount;
    return (event >= 0 && event < 8 && eventPlaying[event]) ? 1 : 0;
}
__attribute__((weak)) uint8 CAEAudioHardware::IsSoundBankLoaded(
    uint16 bank, int16 slot) {
    if (isBankCount < 16) {
        isBankCalls[isBankCount][0] = bank;
        isBankCalls[isBankCount][1] = slot;
    }
    ++isBankCount;
    return bankLoaded ? 1 : 0;
}
__attribute__((weak)) void CAEAudioHardware::LoadSoundBank(uint16 bank,
                                                            int16 slot) {
    if (loadBankCount < 16) {
        loadBankCalls[loadBankCount][0] = bank;
        loadBankCalls[loadBankCount][1] = slot;
    }
    ++loadBankCount;
}
__attribute__((weak)) void CAETwinLoopSoundEntity::UpdateParameters(
    CAESound*, int16) {}
__attribute__((weak)) CAETwinLoopSoundEntity::~CAETwinLoopSoundEntity() {}
__attribute__((weak)) void CAETwinLoopSoundEntity::StopSoundAndForget() {
    if (twinStopCount < 4)
        twinStopped[twinStopCount] = this;
    ++twinStopCount;
    m_bCurrentlyInUse = 0;
}
__attribute__((weak)) void CAETwinLoopSoundEntity::Initialise(
    int16 bankSlot, int16 firstSound, int16 secondSound,
    CAEAudioEntity*, uint16 minSwapTime, uint16 maxSwapTime,
    int16 startPercentFirst, int16) {
    if (twinInitCount < 4) {
        twinInitArgs[twinInitCount][0] = bankSlot;
        twinInitArgs[twinInitCount][1] = firstSound;
        twinInitArgs[twinInitCount][2] = secondSound;
        twinInitArgs[twinInitCount][3] = startPercentFirst;
    }
    ++twinInitCount;
    CHECK(minSwapTime == 65 && maxSwapTime == 350);
    m_bCurrentlyInUse = 1;
}
__attribute__((weak)) void CAETwinLoopSoundEntity::PlayTwinLoopSound(
    CVector, float volume, float, float, float, uint16 environment) {
    if (twinPlayCount < 4) {
        twinPlayVolume[twinPlayCount] = volume;
        twinPlayEnv[twinPlayCount] = environment;
    }
    ++twinPlayCount;
}
__attribute__((weak)) void CAETwinLoopSoundEntity::UpdateTwinLoopSound(
    CVector, float, float) {
    ++twinUpdateCount;
}
__attribute__((weak)) uint8
CAETwinLoopSoundEntity::DoSoundsSwitchThisFrame() {
    return twinSwitch ? 1 : 0;
}
__attribute__((weak)) float CAEAudioUtility::GetPiecewiseLinear(
    float x, int16 numPoints, float (*points)[2]) {
    // Real semantics are reversed elsewhere; simple lerp enough.
    if (x <= points[0][0])
        return points[0][1];
    for (int16 i = 1; i < numPoints; ++i) {
        if (x <= points[i][0]) {
            const float t = (x - points[i - 1][0]) /
                            (points[i][0] - points[i - 1][0]);
            return points[i - 1][1] + t * (points[i][1] - points[i - 1][1]);
        }
    }
    return points[numPoints - 1][1];
}
__attribute__((weak)) uint8 CAEAudioUtility::ResolveProbability(float) {
    return resolveResult;
}
__attribute__((weak)) float CAEAudioUtility::GetRandomNumberInRange(float,
                                                                     float) {
    return randomResult;
}
__attribute__((weak)) bool CWorld::ProcessLineOfSight(
    const CVector& start, const CVector& end, CColPoint& colPoint,
    CEntity*& entity, bool, bool, bool, bool, bool, bool, bool, bool) {
    ++losCount;
    losStart = start;
    losEnd = end;
    entity = losHit;
    if (losColAtStart)
        colPoint.m_vecPosition = start;
    return losHit != nullptr;
}
__attribute__((weak)) void CVector::Normalise() {
    const float mag = std::sqrt(x * x + y * y + z * z);
    if (mag > 0.0f) {
        x /= mag;
        y /= mag;
        z /= mag;
    } else {
        x = 1.0f;
    }
}

// --- strong inert stubs: base not reversed yet -----------------
void CAEAudioEntity::UpdateParameters(CAESound*, int16) {}
CAEAudioEntity::~CAEAudioEntity() {}
int8* CAEAudioEntity::m_pAudioEventVolumes = eventVolumes;

// --- strong stubs: other externals -----------------------------
int32 CGame::currArea = 0;
float CWeather::Rain = 0.0f;
float CWeather::WindClipped = 0.0f;
int32 CWeather::LightningDuration = 0;
static bool camNoRain = false;
static bool playerNoRain = false;
bool CCullZones::CamNoRain() { return camNoRain; }
bool CCullZones::PlayerNoRain() { return playerNoRain; }
CPed* FindPlayerPed(int32) {
    return playerPresent ? reinterpret_cast<CPed*>(playerBuffer) : nullptr;
}
float gfThunderFrequencyVariations[3] = {1.15f, 1.0f, 0.85f};

static void Reset() {
    initCount = requestCount = isBankCount = loadBankCount = 0;
    arePlayingCount = soundStopCount = twinStopCount = 0;
    twinInitCount = twinPlayCount = twinUpdateCount = losCount = 0;
    bankLoaded = true;
    twinSwitch = false;
    resolveResult = 0;
    randomResult = 0.0f;
    camNoRain = playerNoRain = false;
    playerPresent = false;
    losHit = nullptr;
    losColAtStart = false;
    CGame::currArea = 0;
    CWeather::Rain = 0.0f;
    CWeather::WindClipped = 0.0f;
    CWeather::LightningDuration = 0;
    std::memset(eventPlaying, 0, sizeof(eventPlaying));
    std::memset(eventVolumes, 0, sizeof(eventVolumes));
    CAEWeatherAudioEntity::m_sfRainVolume = -100.0f;
    CAEWeatherAudioEntity::m_sRainSoundL.m_bCurrentlyInUse = 0;
    CAEWeatherAudioEntity::m_sRainSoundR.m_bCurrentlyInUse = 0;
}

int main() {
    CAEWeatherAudioEntity entity;
    CHECK(entity.m_nLastThunderFrequencyIndex == 0);
    CHECK(entity.ScratchSound.m_pPhysicalEntity == nullptr);
    CHECK(CAEWeatherAudioEntity::m_sfRainVolume == -100.0f);
    CHECK(CAEWeatherAudioEntity::m_snLastRainDropSoundID == 2);

    // StaticInitialise / StaticReset.
    Reset();
    CAEWeatherAudioEntity::StaticInitialise();
    CHECK(loadBankCount == 1 && loadBankCalls[0][0] == 105 &&
          loadBankCalls[0][1] == 6);
    CAEWeatherAudioEntity::m_sfRainVolume = -20.0f;
    CAEWeatherAudioEntity::m_sRainSoundL.m_bCurrentlyInUse = 1;
    CAEWeatherAudioEntity::StaticReset();
    CHECK(CAEWeatherAudioEntity::m_sfRainVolume == -100.0f);
    CHECK(twinStopCount == 1 &&
          twinStopped[0] == &CAEWeatherAudioEntity::m_sRainSoundL);

    // AddAudioEvent: ignored cases.
    Reset();
    entity.AddAudioEvent(140);
    CGame::currArea = 1;
    entity.AddAudioEvent(141);
    CGame::currArea = 0;
    playerNoRain = true;
    entity.AddAudioEvent(141);
    CHECK(initCount == 0 && loadBankCount == 0);
    // Bank not loaded: load requested, nothing plays.
    Reset();
    bankLoaded = false;
    entity.AddAudioEvent(141);
    CHECK(initCount == 0 && loadBankCount == 1 &&
          loadBankCalls[0][0] == 52 && loadBankCalls[0][1] == 4);
    // Loaded: four sounds, index cycles, left freq scaled.
    Reset();
    CWeather::LightningDuration = 20; // log10(1)*20 + 0 = 0
    entity.m_nLastThunderFrequencyIndex = 2;
    entity.AddAudioEvent(141);
    CHECK(entity.m_nLastThunderFrequencyIndex == 0);
    CHECK(initCount == 4 && requestCount == 4);
    CHECK(initCalls[0].bankSlot == 4 && initCalls[0].soundId == 4);
    CHECK(initCalls[0].volume == -100.0f);
    CHECK_NEAR(initCalls[0].frequency, 1.15f * 0.4f * 0.8909f);
    CHECK(initCalls[0].environment == 7 && initCalls[0].audioEvent == 1);
    CHECK_NEAR(initCalls[1].frequency, 1.15f * 0.4f);
    CHECK(initCalls[2].soundId == 1 && initCalls[2].volume == 0.0f);
    CHECK(initCalls[2].environment == 0x407 &&
          initCalls[2].audioEvent == 2);
    CHECK(initCalls[0].position.x == -0.906f &&
          initCalls[1].position.x == 0.906f);

    // Service: city/wind requests outdoors, rain idle stops loops.
    Reset();
    CAEWeatherAudioEntity::m_sRainSoundL.m_bCurrentlyInUse = 1;
    entity.Service();
    CHECK(initCount == 4 && requestCount == 4);
    CHECK(initCalls[0].audioEvent == 3 && initCalls[0].environment == 0x1005);
    CHECK(initCalls[1].audioEvent == 3 && initCalls[1].environment == 0x1025);
    CHECK(initCalls[1].playTime == 50);
    CHECK(initCalls[2].audioEvent == 4 && initCalls[2].soundId == 29);
    CHECK(initCalls[3].audioEvent == 5 && initCalls[3].soundId == 30);
    CHECK(initCalls[0].volume == -50.0f && initCalls[0].bankSlot == 0);
    CHECK(twinStopCount == 1); // rain target -100, volume -100
    // Already playing: no requests. Bank missing: three loads.
    Reset();
    eventPlaying[3] = eventPlaying[4] = eventPlaying[5] = true;
    entity.Service();
    CHECK(initCount == 0 && loadBankCount == 0);
    Reset();
    bankLoaded = false;
    entity.Service();
    CHECK(initCount == 0 && loadBankCount == 3);
    CHECK(loadBankCalls[0][0] == 59 && loadBankCalls[0][1] == 0);

    // Service rain: start both twin loops, slew up by 0.5.
    Reset();
    eventPlaying[3] = eventPlaying[4] = eventPlaying[5] = true;
    CWeather::Rain = 1.0f; // target log10(0.8)*20 = -1.94
    entity.Service();
    CHECK_NEAR(CAEWeatherAudioEntity::m_sfRainVolume, -49.5f);
    CHECK(twinInitCount == 2 && twinPlayCount == 2);
    CHECK(twinInitArgs[0][0] == 6 && twinInitArgs[0][1] == 1 &&
          twinInitArgs[0][2] == 0 && twinInitArgs[0][3] == 0);
    CHECK(twinInitArgs[1][1] == 0 && twinInitArgs[1][2] == 1 &&
          twinInitArgs[1][3] == 50);
    CHECK_NEAR(twinPlayVolume[0], -49.5f);
    CHECK(twinPlayEnv[0] == 35);
    // Next call: update loops; swap frame drops a raindrop.
    twinSwitch = true;
    resolveResult = 1;
    randomResult = 3.0f;
    CAEWeatherAudioEntity::m_snLastRainDropSoundID = 11;
    entity.Service();
    CHECK_NEAR(CAEWeatherAudioEntity::m_sfRainVolume, -49.0f);
    CHECK(twinUpdateCount == 2);
    CHECK(initCount == 2); // one drop per side
    CHECK(initCalls[0].bankSlot == 6 && initCalls[0].soundId == 3);
    CHECK(initCalls[1].soundId == 4);
    CHECK(CAEWeatherAudioEntity::m_snLastRainDropSoundID == 4);
    CHECK_NEAR(initCalls[0].volume, -49.0f - 15.0f + 3.0f);
    CHECK(initCalls[0].position.y == 0.423f);
    CHECK(initCalls[0].envAtRequest == 3);
    CHECK(initCalls[0].audioEvent == -1); // quirk: never tagged
    // Rain bank missing on the left: load + return, right untouched.
    Reset();
    eventPlaying[3] = eventPlaying[4] = eventPlaying[5] = true;
    CWeather::Rain = 1.0f;
    bankLoaded = false;
    entity.Service();
    CHECK(loadBankCount == 1 && loadBankCalls[0][0] == 105);
    CHECK(twinInitCount == 0);
    // Fade-out stop.
    Reset();
    eventPlaying[3] = eventPlaying[4] = eventPlaying[5] = true;
    CAEWeatherAudioEntity::m_sfRainVolume = -49.8f;
    CAEWeatherAudioEntity::m_sRainSoundL.m_bCurrentlyInUse = 1;
    CAEWeatherAudioEntity::m_sRainSoundR.m_bCurrentlyInUse = 1;
    entity.Service();
    CHECK(CAEWeatherAudioEntity::m_sfRainVolume == -100.0f);
    CHECK(twinStopCount == 2);

    // UpdateParameters: guards.
    Reset();
    CAESound sound;
    sound.m_AudioEvent = 1;
    sound.m_EmittedVolume = -33.0f;
    entity.UpdateParameters(&sound, 0);
    sound.m_AudioEvent = 99;
    entity.UpdateParameters(&sound, 100);
    CHECK(sound.m_EmittedVolume == -33.0f);
    // Thunder envelope.
    sound.m_AudioEvent = 1;
    CWeather::LightningDuration = 0; // peak -12.04, rampEnd 600
    entity.UpdateParameters(&sound, 300);
    CHECK_NEAR(sound.m_EmittedVolume, -18.06f);
    entity.UpdateParameters(&sound, 700); // peak <= 0
    CHECK_NEAR(sound.m_EmittedVolume, -12.04f);
    CWeather::LightningDuration = 20;
    eventVolumes[141] = 10; // peak 10, rampEnd 100
    entity.UpdateParameters(&sound, 200);
    CHECK_NEAR(sound.m_EmittedVolume, 6.36f);

    // Wind envelope (camera at origin: ratio 0, windRatio 0.5).
    Reset();
    CWeather::WindClipped = 1.0f;
    sound.m_AudioEvent = 4;
    sound.m_EmittedVolume = -50.0f;
    entity.UpdateParameters(&sound, 100);
    CHECK_NEAR(sound.m_EmittedVolume, -49.4f); // towards -22.5
    CHECK_NEAR(sound.m_RelativeFrequency, 1.0f); // floored slew down
    resolveResult = 1; // toggle sbWindOffset off
    entity.UpdateParameters(&sound, 100);
    CHECK_NEAR(sound.m_EmittedVolume, -48.8f); // towards -33
    CHECK_NEAR(sound.m_RelativeFrequency, 1.0f);
    // Indoors: fade then stop.
    CGame::currArea = 1;
    sound.m_EmittedVolume = -49.8f;
    entity.UpdateParameters(&sound, 100);
    CHECK_NEAR(sound.m_EmittedVolume, -50.0f);
    entity.UpdateParameters(&sound, 100);
    CHECK(soundStopCount == 1);

    // City noise: no LOS hit, slew towards base volume.
    Reset();
    eventVolumes[144] = -20;
    sound.m_AudioEvent = 3;
    sound.m_Position = CVector(-0.906f, 0.423f, 0.0f);
    sound.m_EmittedVolume = -50.0f;
    entity.UpdateParameters(&sound, 100);
    CHECK(losCount == 1);
    CHECK_NEAR(losStart.x, 1.0f); // camera + side (heading 0)
    CHECK_NEAR(losEnd.x, 4.0f);
    CHECK_NEAR(sound.m_EmittedVolume, -49.7f);
    CHECK_NEAR(sound.m_RelativeFrequency, 1.0f);
    sound.m_EmittedVolume = -10.0f;
    entity.UpdateParameters(&sound, 100);
    CHECK_NEAR(sound.m_EmittedVolume, -10.3f);

    // City noise LOS boost: player in a fast vehicle, hit entity
    // stationary; boost applies once, then pLastEntity suppresses
    // it and the residue decays.
    Reset();
    eventVolumes[144] = -20;
    static uint8 vehicleBuffer[0x80];
    static uint8 hitBuffer[0x80];
    std::memset(playerBuffer, 0, sizeof(playerBuffer));
    std::memset(vehicleBuffer, 0, sizeof(vehicleBuffer));
    std::memset(hitBuffer, 0, sizeof(hitBuffer));
    playerBuffer[0x585] = 1;
    *reinterpret_cast<uint8**>(playerBuffer + 0x708) = vehicleBuffer;
    *reinterpret_cast<CVector*>(vehicleBuffer + 0x68) =
        CVector(0.0f, 10.0f, 0.0f);
    hitBuffer[0x5A] = 2; // entity type 2: velocity read (zero)
    playerPresent = true;
    losHit = reinterpret_cast<CEntity*>(hitBuffer);
    losColAtStart = true;
    sound.m_EmittedVolume = -50.0f;
    entity.UpdateParameters(&sound, 100);
    CHECK_NEAR(sound.m_EmittedVolume, 0.43f);
    CHECK_NEAR(sound.m_RelativeFrequency, 19.53f);
    entity.UpdateParameters(&sound, 100); // same hit: no boost
    CHECK_NEAR(sound.m_EmittedVolume, -1.17f);
    CHECK_NEAR(sound.m_RelativeFrequency, 1.0f);

    if (failures == 0)
        std::printf("all checks passed\n");
    return failures ? 1 : 0;
}
