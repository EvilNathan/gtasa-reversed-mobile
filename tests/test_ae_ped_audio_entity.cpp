// Host tests for CAEPedAudioEntity (reversed, not verified).
// Weak stubs for symbols already reversed elsewhere in the repo
// come first; strong stubs for not-yet-reversed externals follow.
#include "../source/game/Audio/AEPedAudioEntity.h"
#include "../source/game/Core/Timer.h"

#include <cmath>
#include <cstdio>
#include <cstring>

static int g_failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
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
    float volume, rollOff, frequency, frequencyVariance;
    uint16 environment;
    int16 playTime;
    int32 audioEvent;
    float clientVariable;
    CVector position;
};
static Request g_requests[32];
static int g_requestCount = 0;
static CAESound g_pool[8];
static int g_poolIndex = 0;
static bool g_loaded[256][64];
static int g_loadCount = 0;
static int g_lastLoadBank = -1, g_lastLoadSlot = -1;
static int32 g_randQueue[64];
static int g_randCount = 0, g_randIndex = 0;
static void* g_player = nullptr;
static int g_surfaceKind = 0; // 1 water 2 concrete 3 grass 4 sand
                              // 5 gravel 6 wood 7 tile 8 metal 9 longgrass
static int16 g_playingInSlot = 0;
static int g_cancelSlotCount = 0, g_cancelOwnedCount = 0;
static int16 g_playing119 = 0, g_playing121 = 0, g_wakePlaying = 0;
static uint8 g_loadingTune = 0;
static int g_reportCount = 0;
static float g_hardness = 0.0f;
static int g_stopForgetCount = 0, g_twinStopCount = 0;
static int g_setPositionCount = 0, g_setEnvCount = 0;
static int g_twinInitCount = 0, g_twinPlayCount = 0, g_twinUpdateCount = 0;
static float g_twinVolume = 0, g_twinFrequency = 0;
static float g_assocAccel = 0, g_assocDecel = 0;
static int8 g_volumes[256];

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
__attribute__((weak)) void CAESound::SetPosition(CVector position) {
    m_Position = position;
    ++g_setPositionCount;
}
__attribute__((weak)) void CAESound::StopSoundAndForget() {
    ++g_stopForgetCount;
}
__attribute__((weak)) void CAESound::SetIndividualEnvironment(
    uint16 environment, uint16 on) {
    if (on)
        m_Environment |= environment;
    ++g_setEnvCount;
}
__attribute__((weak)) void CAESound::RegisterWithPhysicalEntity(
    CEntity* entity) {
    m_pPhysicalEntity = entity;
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
__attribute__((weak)) void CAEAudioHardware::LoadSoundBank(uint16 bank,
                                                            int16 slot) {
    ++g_loadCount;
    g_lastLoadBank = bank;
    g_lastLoadSlot = slot;
}

// CAudioEngine (Audio/AudioEngine.cpp)
class CAudioEngine {
public:
    uint8 IsLoadingTuneActive();
    void ReportCollision(CEntity* entityA, CEntity* entityB,
                         uint8 surfaceA, uint8 surfaceB,
                         CVector& position, CVector* normal,
                         float volume, float factor, uint8 a, uint8 b);
};
__attribute__((weak)) uint8 CAudioEngine::IsLoadingTuneActive() {
    return g_loadingTune;
}
__attribute__((weak)) void CAudioEngine::ReportCollision(
    CEntity*, CEntity*, uint8, uint8, CVector&, CVector*, float,
    float, uint8, uint8) {
    ++g_reportCount;
}

// SurfaceInfos_c (Core/SurfaceInfos.cpp)
class SurfaceInfos_c {
public:
    uint8 IsAudioWater(uint32 s);
    uint8 IsAudioConcrete(uint32 s);
    uint8 IsAudioGrass(uint32 s);
    uint8 IsAudioLongGrass(uint32 s);
    uint8 IsAudioSand(uint32 s);
    uint8 IsAudioGravel(uint32 s);
    uint8 IsAudioWood(uint32 s);
    uint8 IsAudioTile(uint32 s);
    uint8 IsAudioMetal(uint32 s);
};
__attribute__((weak)) uint8 SurfaceInfos_c::IsAudioWater(uint32 s) {
    return (s == 200 || g_surfaceKind == 1) ? 1 : 0;
}
__attribute__((weak)) uint8 SurfaceInfos_c::IsAudioConcrete(uint32) {
    return g_surfaceKind == 2 ? 1 : 0;
}
__attribute__((weak)) uint8 SurfaceInfos_c::IsAudioGrass(uint32) {
    return g_surfaceKind == 3 ? 1 : 0;
}
__attribute__((weak)) uint8 SurfaceInfos_c::IsAudioLongGrass(uint32) {
    return g_surfaceKind == 9 ? 1 : 0;
}
__attribute__((weak)) uint8 SurfaceInfos_c::IsAudioSand(uint32) {
    return g_surfaceKind == 4 ? 1 : 0;
}
__attribute__((weak)) uint8 SurfaceInfos_c::IsAudioGravel(uint32) {
    return g_surfaceKind == 5 ? 1 : 0;
}
__attribute__((weak)) uint8 SurfaceInfos_c::IsAudioWood(uint32) {
    return g_surfaceKind == 6 ? 1 : 0;
}
__attribute__((weak)) uint8 SurfaceInfos_c::IsAudioTile(uint32) {
    return g_surfaceKind == 7 ? 1 : 0;
}
__attribute__((weak)) uint8 SurfaceInfos_c::IsAudioMetal(uint32) {
    return g_surfaceKind == 8 ? 1 : 0;
}

// CTimer (Core/Timer.cpp)
__attribute__((weak)) uint32 CTimer::m_snTimeInMilliseconds = 0;

// CAECollisionAudioEntity (Audio/AECollisionAudioEntity.cpp)
class CAECollisionAudioEntity {
public:
    static float GetSurfaceHardnessVolumeOffset(uint8 surface);
};
__attribute__((weak)) float
CAECollisionAudioEntity::GetSurfaceHardnessVolumeOffset(uint8) {
    return g_hardness;
}

// CPed / CPedIntelligence / RpAnimBlend (Peds/, Animation/)
class CPed {
public:
    uint8 IsPlayer() const;
};
__attribute__((weak)) uint8 CPed::IsPlayer() const {
    return Field<uint8>(const_cast<CPed*>(this), 0x600);
}
class CPedIntelligence {
public:
    uint8 GetUsingParachute() const;
};
__attribute__((weak)) uint8 CPedIntelligence::GetUsingParachute() const {
    return Field<uint8>(const_cast<CPedIntelligence*>(this), 0);
}
struct RpClump;
__attribute__((weak)) void* RpAnimBlendClumpGetAssociation(
    RpClump*, const char* name) {
    static uint8 accel[0x40], decel[0x40];
    void* assoc = std::strcmp(name, "Para_decel") == 0
                      ? static_cast<void*>(decel)
                      : static_cast<void*>(accel);
    Field<float>(assoc, 0x30) =
        assoc == static_cast<void*>(decel) ? g_assocDecel : g_assocAccel;
    return assoc;
}

// --- Strong stubs: not reversed yet ---
int8* CAEAudioEntity::m_pAudioEventVolumes = g_volumes;
CAEAudioEntity::~CAEAudioEntity() {}
void CAEAudioEntity::UpdateParameters(CAESound*, int16) {}
CAETwinLoopSoundEntity::~CAETwinLoopSoundEntity() {}
void CAETwinLoopSoundEntity::Initialise(int16, int16, int16,
                                        CAEAudioEntity*, uint16, uint16,
                                        int16, int16) {
    ++g_twinInitCount;
    m_bCurrentlyInUse = 1;
}
void CAETwinLoopSoundEntity::PlayTwinLoopSound(CVector, float volume,
                                               float frequency, float,
                                               float, uint16) {
    ++g_twinPlayCount;
    g_twinVolume = volume;
    g_twinFrequency = frequency;
}
void CAETwinLoopSoundEntity::UpdateTwinLoopSound(CVector, float volume,
                                                 float frequency) {
    ++g_twinUpdateCount;
    g_twinVolume = volume;
    g_twinFrequency = frequency;
}
void CAETwinLoopSoundEntity::StopSoundAndForget() { ++g_twinStopCount; }

class CAEAudioUtility {
public:
    static int32 GetRandomNumberInRange(int32 min, int32 max);
    static float AudioLog10(float value);
};
int32 CAEAudioUtility::GetRandomNumberInRange(int32 min, int32) {
    return g_randIndex < g_randCount ? g_randQueue[g_randIndex++] : min;
}
float CAEAudioUtility::AudioLog10(float value) {
    return value > 0.0f ? std::log10(value) : -3.0f;
}

class CAESoundManager {
public:
    CAESound* RequestNewSound(CAESound* sound);
    int16 AreSoundsOfThisEventPlayingForThisEntity(int16 event,
                                                   CAEAudioEntity* e);
    int16 AreSoundsOfThisEventPlayingForThisEntityAndPhysical(
        int16 event, CAEAudioEntity* e, CPhysical* p);
    int16 AreSoundsPlayingInBankSlot(int16 slot);
    void CancelSoundsInBankSlot(int16 slot, uint8 a);
    void CancelSoundsOwnedByAudioEntity(CAEAudioEntity* e, uint8 a);
};
CAESoundManager AESoundManager;
CAESound* CAESoundManager::RequestNewSound(CAESound* sound) {
    Request& r = g_requests[g_requestCount++];
    r.slot = sound->m_BankSlotID;
    r.sound = sound->m_SoundID;
    r.volume = sound->m_EmittedVolume;
    r.rollOff = sound->m_RollOffFactor;
    r.frequency = sound->m_RelativeFrequency;
    r.frequencyVariance = sound->m_FrequencyVariance;
    r.environment = sound->m_Environment;
    r.playTime = sound->m_nPlayTime;
    r.audioEvent = sound->m_AudioEvent;
    r.clientVariable = sound->m_ClientVariable;
    r.position = sound->m_Position;
    return &g_pool[g_poolIndex++ & 7];
}
int16 CAESoundManager::AreSoundsOfThisEventPlayingForThisEntity(
    int16 event, CAEAudioEntity*) {
    return event == 119 ? g_playing119 : g_playing121;
}
int16 CAESoundManager::
    AreSoundsOfThisEventPlayingForThisEntityAndPhysical(int16,
                                                        CAEAudioEntity*,
                                                        CPhysical*) {
    return g_wakePlaying;
}
int16 CAESoundManager::AreSoundsPlayingInBankSlot(int16) {
    return g_playingInSlot;
}
void CAESoundManager::CancelSoundsInBankSlot(int16, uint8) {
    ++g_cancelSlotCount;
}
void CAESoundManager::CancelSoundsOwnedByAudioEntity(CAEAudioEntity*,
                                                     uint8) {
    ++g_cancelOwnedCount;
}

CAudioEngine AudioEngine;
SurfaceInfos_c g_surfaceInfos;
CPed* FindPlayerPed(int32) {
    return static_cast<CPed*>(g_player);
}

// --- Fixture ---
alignas(8) static uint8 g_ped[0x1000];
alignas(8) static uint8 g_other[0x1000];
static CAEPedAudioEntity g_entity;

static void Reset() {
    std::memset(g_ped, 0, sizeof(g_ped));
    std::memset(g_other, 0, sizeof(g_other));
    std::memset(g_volumes, 0, sizeof(g_volumes));
    for (auto& bank : g_loaded)
        for (bool& slot : bank)
            slot = true;
    g_requestCount = 0;
    g_poolIndex = 0;
    g_loadCount = 0;
    g_randCount = g_randIndex = 0;
    g_player = g_ped;
    g_surfaceKind = 2;
    g_playingInSlot = 0;
    g_cancelSlotCount = g_cancelOwnedCount = 0;
    g_playing119 = g_playing121 = g_wakePlaying = 0;
    g_loadingTune = 0;
    g_reportCount = 0;
    g_hardness = 0.0f;
    g_stopForgetCount = g_twinStopCount = 0;
    g_setPositionCount = g_setEnvCount = 0;
    g_twinInitCount = g_twinPlayCount = g_twinUpdateCount = 0;
    CTimer::m_snTimeInMilliseconds = 1000;
    Field<CVector>(g_ped, 0x08) = CVector{1.0f, 2.0f, 3.0f};
    g_entity.m_pJetPackRoarSound = nullptr;
    g_entity.m_ShirtFlapTwinLoopSound.m_bCurrentlyInUse = 0;
    g_entity.Initialise(reinterpret_cast<CEntity*>(g_ped));
}
static void SetWeapon(int32 weapon) {
    Field<int8>(g_ped, 0x8DC) = 0;
    Field<int32>(g_ped, 0x730) = weapon;
}
static void QueueRand(int32 a, int32 b = 0, int32 c = 0) {
    g_randQueue[0] = a;
    g_randQueue[1] = b;
    g_randQueue[2] = c;
    g_randCount = 3;
    g_randIndex = 0;
}

int main() {
    // Initialise quirks: roar state survives.
    Reset();
    g_entity.m_pJetPackRoarSound = &g_pool[0];
    g_entity.m_fCurrentJetPackRoarVolume = 7.0f;
    g_entity.Initialise(reinterpret_cast<CEntity*>(g_ped));
    CHECK(g_entity.m_bInitialised == 1);
    CHECK(g_entity.m_pJetPackRoarSound == &g_pool[0]);
    CHECK(Near(g_entity.m_fCurrentJetPackRoarVolume, 7.0f));
    CHECK(Near(g_entity.m_fCurrentJetPackThrustVolume, -100.0f));
    CHECK(Near(g_entity.m_fCurrentShirtFlapVolume, -100.0f));

    // AddAudioEvent gates + dispatch.
    Reset();
    g_entity.m_bInitialised = 0;
    g_entity.AddAudioEvent(76, 0, 1, nullptr, 0, 0, 0);
    CHECK(g_requestCount == 0);
    Reset();
    g_volumes[76] = -10;
    g_entity.AddAudioEvent(76, 0, 1, nullptr, 0, 0, 0);
    CHECK(g_requestCount == 1 && g_requests[0].slot == 2 &&
          g_requests[0].sound == 3 && Near(g_requests[0].volume, -30.0f));
    CHECK(g_entity.m_nLastSwimWakeTriggerTimeMs == 1000);

    // Event 119: two sounds with field overrides.
    Reset();
    g_volumes[119] = 5;
    QueueRand(48);
    Field<CVector>(g_other, 0x08) = CVector{4.0f, 5.0f, 6.0f};
    g_entity.AddAudioEvent(119, 1.0f, 1.25f,
                           reinterpret_cast<CPhysical*>(g_other), 0, 0, 0);
    CHECK(g_requestCount == 2);
    CHECK(g_requests[0].sound == 29 && g_requests[0].audioEvent == 119);
    CHECK(Near(g_requests[0].volume, 6.0f));
    CHECK(Near(g_requests[0].rollOff, 0.75f));
    CHECK(Near(g_requests[0].frequency, 1.25f));
    CHECK(Near(g_requests[0].frequencyVariance, 0.06f));
    CHECK(g_requests[1].sound == 48 && g_requests[1].audioEvent == 121);
    CHECK(Near(g_requests[1].position.z, 6.0f));
    Reset();
    g_playing121 = 1;
    g_entity.AddAudioEvent(119, 0, 1, nullptr, 0, 0, 0);
    CHECK(g_requestCount == 1);

    // Footstep: non-player -3 dB, player water, grass fallthrough.
    Reset();
    g_player = g_other;
    g_volumes[54] = 10;
    QueueRand(2, 3);
    g_entity.HandleFootstepEvent(54, 1.0f, 1.0f, 0);
    CHECK(g_requestCount == 1 && g_requests[0].slot == 41 &&
          g_requests[0].sound == 3 && Near(g_requests[0].volume, 10.0f));
    Reset();
    g_surfaceKind = 1;
    QueueRand(0, 2);
    g_entity.HandleFootstepEvent(54, 0, 1, 0);
    CHECK(g_requests[0].slot == 32 && g_requests[0].playTime == 50);
    Reset();
    g_surfaceKind = 3;
    g_loaded[1][30] = false;
    g_playingInSlot = 2;
    QueueRand(0, 4);
    g_entity.HandleFootstepEvent(54, 0, 1, 0);
    CHECK(g_cancelSlotCount == 1 && g_lastLoadBank == 1);
    CHECK(g_requestCount == 1 && g_requests[0].slot == 41); // fallthrough
    Reset();
    Field<uint8>(g_ped, 0x585) = 0x2;
    g_entity.HandleFootstepEvent(54, 0, 1, 0);
    CHECK(g_requestCount == 0);

    // Skate / landing.
    Reset();
    QueueRand(1);
    g_entity.HandleSkateEvent(57, 2.0f, 1.0f);
    CHECK(g_requests[0].sound == 8 && Near(g_requests[0].volume, 3.0f));
    Reset();
    g_surfaceKind = 1;
    g_volumes[58] = -5;
    QueueRand(2);
    g_entity.HandleLandingEvent(58);
    CHECK(g_requests[0].slot == 32 && Near(g_requests[0].volume, 0.0f));
    Reset();
    g_entity.HandleLandingEvent(59);
    CHECK(g_requests[0].slot == 41 && g_requests[0].sound == 0);

    // Swing: weapon groups, override, silent weapon.
    Reset();
    SetWeapon(5);
    g_entity.HandlePedSwing(60, 0, 0);
    CHECK(g_requests[0].sound == 86 && Near(g_requests[0].frequency, 0.67f));
    Reset();
    SetWeapon(19);
    g_entity.HandlePedSwing(60, 0, 0);
    CHECK(g_requestCount == 0);
    g_entity.HandlePedSwing(60, 67, 500);
    CHECK(g_requestCount == 1 && g_requests[0].sound == 87);
    CHECK(g_requests[0].audioEvent == 60);
    CHECK(Near(g_requests[0].clientVariable, 1500.0f));
    CHECK(Near(g_requests[0].frequency, 0.0f)); // delay zeroes it

    // Hit: ped physical weapon 4 = silence, weapon 9 = slot 3 only,
    // non-ped = collision report.
    Reset();
    SetWeapon(4);
    Field<uint8>(g_other, 0x5A) = 3;
    g_entity.HandlePedHit(61, reinterpret_cast<CPhysical*>(g_other), 0,
                          0, 0);
    CHECK(g_requestCount == 0);
    Reset();
    SetWeapon(9);
    Field<uint8>(g_other, 0x5A) = 3;
    QueueRand(8);
    g_entity.HandlePedHit(62, reinterpret_cast<CPhysical*>(g_other), 0,
                          0, 0);
    CHECK(g_requestCount == 1 && g_requests[0].slot == 3 &&
          g_requests[0].sound == 8);
    Reset();
    SetWeapon(0);
    g_hardness = -2.0f;
    g_entity.HandlePedHit(65, reinterpret_cast<CPhysical*>(g_other), 7,
                          1.0f, 0);
    CHECK(g_reportCount == 1 && g_requestCount == 1);
    CHECK(g_requests[0].sound == 58 && Near(g_requests[0].volume, -1.0f));
    Reset();
    SetWeapon(1);
    Field<uint8>(g_other, 0x5A) = 3;
    QueueRand(41);
    g_entity.HandlePedHit(61, reinterpret_cast<CPhysical*>(g_other), 0,
                          0, 0);
    CHECK(g_requestCount == 2 && g_requests[0].sound == 44 &&
          Near(g_requests[0].volume, 1.0f) && g_requests[1].sound == 41 &&
          Near(g_requests[1].volume, -9.0f));

    // Jacked 69: three sounds with client times.
    Reset();
    QueueRand(42);
    g_entity.HandlePedJacked(69);
    CHECK(g_requestCount == 3);
    CHECK(g_requests[0].sound == 58 &&
          Near(g_requests[0].clientVariable, 1500.0f));
    CHECK(g_requests[1].sound == 42 &&
          Near(g_requests[1].clientVariable, 1500.0f));
    CHECK(g_requests[2].slot == 41 && g_requests[2].sound == 0 &&
          Near(g_requests[2].clientVariable, 3133.0f));
    CHECK(Near(g_requests[0].rollOff, 2.0f));

    // Swim splash cycle 1,2,3,4,0,1.
    Reset();
    for (int i = 0; i < 6; ++i)
        g_entity.HandleSwimSplash(74);
    CHECK(g_requests[0].sound == 1 && g_requests[3].sound == 4 &&
          g_requests[4].sound == 0 && g_requests[5].sound == 1);
    CHECK(Near(g_requests[0].frequencyVariance, 0.0588f));

    // Swim wake: loading tune leaves trigger time alone.
    Reset();
    g_loaded[39][2] = false;
    g_loadingTune = 1;
    g_entity.HandleSwimWake(76);
    CHECK(g_requestCount == 0 && g_loadCount == 0);
    CHECK(g_entity.m_nLastSwimWakeTriggerTimeMs == 0);
    g_wakePlaying = 1;
    g_entity.HandleSwimWake(76);
    CHECK(g_entity.m_nLastSwimWakeTriggerTimeMs == 1000);

    // UpdateParameters: jetpack clear/setpos, expiry, swim fade.
    Reset();
    CAESound sound;
    g_entity.m_pJetPackThrustSound = &sound;
    g_entity.UpdateParameters(&sound, 10);
    CHECK(g_setPositionCount == 1);
    g_entity.UpdateParameters(&sound, -1);
    CHECK(g_entity.m_pJetPackThrustSound == nullptr);
    sound.m_AudioEvent = 69;
    sound.m_ClientVariable = 900.0f;
    sound.m_RelativeFrequency = 0.0f;
    g_entity.UpdateParameters(&sound, 10);
    CHECK(Near(sound.m_RelativeFrequency, 1.0f));
    g_volumes[76] = -10;
    sound.m_AudioEvent = 76;
    sound.m_EmittedVolume = -20.0f;
    g_entity.m_nLastSwimWakeTriggerTimeMs = 1000;
    g_entity.UpdateParameters(&sound, 10); // within 100 ms: fade up
    CHECK(Near(sound.m_EmittedVolume, -19.4f));
    CTimer::m_snTimeInMilliseconds = 2000;
    sound.m_EmittedVolume = -29.0f;
    g_entity.UpdateParameters(&sound, 10); // late: fade down
    CHECK(Near(sound.m_EmittedVolume, -29.6f));
    sound.m_EmittedVolume = -30.0f;
    g_entity.UpdateParameters(&sound, 10); // at floor: stop
    CHECK(g_stopForgetCount == 1);
    CHECK(g_entity.m_nLastSwimWakeTriggerTimeMs == 0);

    // Jetpack on/update/off.
    Reset();
    g_entity.TurnOnJetPack();
    CHECK(g_entity.m_bJetPackOn == 1 && g_requestCount == 3);
    CHECK(g_requests[0].slot == 19 && g_requests[0].sound == 26);
    CHECK(g_requests[1].slot == 5 && g_requests[1].sound == 10);
    CHECK(g_requests[2].slot == 0 && g_requests[2].sound == 0);
    CHECK(g_entity.m_pJetPackThrustSound !=
          g_entity.m_pJetPackGasSound);
    g_entity.TurnOnJetPack(); // already on: no-op
    CHECK(g_requestCount == 3);
    g_entity.UpdateJetPack(1.0f, 0.0f);
    CHECK(Near(g_entity.m_fCurrentJetPackThrustVolume, -85.0f));
    CHECK(Near(g_entity.m_fCurrentJetPackGasVolume, -100.0f));
    CHECK(Near(g_entity.m_fCurrentJetPackRoarVolume, 2.3f));
    CHECK(Near(g_entity.m_pJetPackGasSound->m_RelativeFrequency, 0.56f));
    g_entity.UpdateJetPack(0.0f, 0.0f);
    CHECK(Near(g_entity.m_fCurrentJetPackThrustVolume, -90.0f));
    CHECK(Near(g_entity.m_fCurrentJetPackGasVolume, -94.0f));
    g_entity.TurnOffJetPack();
    CHECK(g_entity.m_bJetPackOn == 0);
    CHECK(g_entity.m_pJetPackThrustSound == nullptr);
    CHECK(g_stopForgetCount == 3);

    // Terminate + StaticInitialise.
    Reset();
    g_entity.m_pJetPackGasSound = &g_pool[1];
    g_entity.m_ShirtFlapTwinLoopSound.m_bCurrentlyInUse = 1;
    g_entity.Terminate();
    CHECK(g_entity.m_bInitialised == 0 && g_entity.m_pParentPed == nullptr);
    CHECK(g_cancelOwnedCount == 1 && g_twinStopCount == 1);
    Reset();
    CAEPedAudioEntity::StaticInitialise();
    CHECK(g_loadCount == 2 && g_lastLoadBank == 128 &&
          g_lastLoadSlot == 32);

    // Service: non-player, running player, parachute, idle stop.
    Reset();
    g_entity.Service();
    CHECK(g_twinPlayCount == 0 && g_twinStopCount == 0);
    Reset();
    Field<uint8>(g_ped, 0x600) = 1;
    Field<CVector>(g_ped, 0x68) = CVector{0.7f, 0, 0};
    g_entity.Service();
    CHECK(Near(g_entity.m_fCurrentShirtFlapVolume, -95.0f));
    CHECK(g_twinInitCount == 1 && g_twinPlayCount == 1);
    CHECK(Near(g_twinFrequency, 1.6f));
    g_entity.Service(); // twin loop now in use: update path
    CHECK(g_twinUpdateCount == 1);
    Reset();
    Field<uint8>(g_ped, 0x600) = 1;
    Field<uint8>(g_ped, 0x585) = 0x1; // inactive
    g_entity.Service();
    CHECK(g_twinStopCount == 1);
    Reset();
    Field<uint8>(g_ped, 0x600) = 1;
    alignas(8) static uint8 intelligence[16];
    intelligence[0] = 1;
    Field<void*>(g_ped, 0x538) = intelligence;
    g_assocAccel = 0.5f;
    g_assocDecel = 0.25f;
    g_entity.m_fCurrentShirtFlapVolume = -10.0f;
    g_entity.Service();
    CHECK(Near(g_entity.m_fCurrentShirtFlapVolume, -6.5f));
    CHECK(Near(g_twinFrequency, 2.0f));

    // PlayWindRush is empty.
    Reset();
    g_entity.PlayWindRush(0, 1);
    CHECK(g_requestCount == 0);

    if (g_failures == 0)
        std::printf("all tests passed\n");
    return g_failures ? 1 : 0;
}
