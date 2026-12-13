// Host tests for CAECollisionAudioEntity. Weak stubs for symbols
// already reversed elsewhere come first; strong stubs for the
// rest follow. No libc/libm/std::/new/delete or vtable/typeinfo
// stubs (base typeinfo comes from defining its virtual below).
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Audio/AECollisionAudioEntity.h"
#include "../source/game/Audio/AEAudioHardware.h"
#include "../source/game/Core/SurfaceInfos.h"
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

template <typename T>
static T& At(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + offset);
}

// --- recording / control state ---------------------------------
struct InitCall {
    int16 bankSlot, soundId, playTime;
    CAEAudioEntity* entity;
    CVector position;
    float volume, rollOff, frequency, doppler, variance;
    uint8 frameDelay;
    uint16 environment;
    CAESound* self;
};
static InitCall initCalls[32];
static int initCount = 0;
static int requestCount = 0;
static bool requestReturnsNull = false;
static CAESound requestedPool[32];
static int stopForgetCount = 0;
static CAESound* lastStopForget = nullptr;
static int setPositionCount = 0;
static CVector lastSetPosition;
static int registerCount = 0;
static CEntity* lastRegisterEntity = nullptr;
static int soundDtorCount = 0;
static bool bankLoaded = true;
static int bankFailBank = -1;
static int loadBankCalls[8][2];
static int loadBankCount = 0;
static int isBankCalls[16][2];
static int isBankCount = 0;
static bool loadingTune = false;
static bool surfGrass[256], surfWater[256], surfWood[256],
    surfMetal[256], surfConcrete[256], surfGravel[256],
    surfTile[256];
static int32 frictionEffect = 0;
static void* taskSwim = nullptr;
static int32 randomQueue[32];
static int randomCount = 0, randomIndex = 0;
static int randomCalls = 0;
static uint8 resolveProbability = 1;
static float resolveArg = 0.0f;
static int16 areSoundsResult[4] = {0, 0, 0, 0};
static int areSoundsCount = 0;

// --- weak stubs: already reversed ------------------------------
// CAESound (AESound.cpp), CAEAudioHardware, SurfaceInfos_c,
// CAudioEngine::IsLoadingTuneActive, CTimer, CPedIntelligence.
asm(".weak AEAudioHardware\n.data\nAEAudioHardware:\n.zero 8192\n"
    ".weak AudioEngine\nAudioEngine:\n.zero 8192\n"
    ".weak g_surfaceInfos\ng_surfaceInfos:\n.zero 8192\n.text");

__attribute__((weak)) uint32 CTimer::m_snTimeInMilliseconds = 0;

__attribute__((weak)) void CAESound::Initialise(
    int16 bankSlot, int16 sound, CAEAudioEntity* audioEntity,
    CVector position, float volume, float rollOff, float frequency,
    float doppler, uint8 frameDelay, uint16 environment,
    float frequencyVariance, int16 playTime) {
    if (initCount < 32)
        initCalls[initCount] = {bankSlot, sound, playTime, audioEntity,
                                position, volume, rollOff, frequency,
                                doppler, frequencyVariance, frameDelay,
                                environment, this};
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
__attribute__((weak)) void CAESound::RegisterWithPhysicalEntity(
    CEntity* entity) {
    ++registerCount;
    lastRegisterEntity = entity;
    m_pPhysicalEntity = entity;
}
__attribute__((weak)) CAESound::~CAESound() { ++soundDtorCount; }

__attribute__((weak)) uint8 CAEAudioHardware::IsSoundBankLoaded(
    uint16 bank, int16 slot) {
    if (isBankCount < 16) {
        isBankCalls[isBankCount][0] = bank;
        isBankCalls[isBankCount][1] = slot;
    }
    ++isBankCount;
    return bankLoaded && bank != bankFailBank ? 1 : 0;
}
__attribute__((weak)) void CAEAudioHardware::LoadSoundBank(
    uint16 bank, int16 slot) {
    if (loadBankCount < 8) {
        loadBankCalls[loadBankCount][0] = bank;
        loadBankCalls[loadBankCount][1] = slot;
    }
    ++loadBankCount;
}

__attribute__((weak)) int32 SurfaceInfos_c::GetFrictionEffect(
    uint32) {
    return frictionEffect;
}
__attribute__((weak)) bool8 SurfaceInfos_c::IsAudioGrass(uint32 s) {
    return surfGrass[s & 0xFF];
}
__attribute__((weak)) bool8 SurfaceInfos_c::IsAudioWater(uint32 s) {
    return surfWater[s & 0xFF];
}
__attribute__((weak)) bool8 SurfaceInfos_c::IsAudioWood(uint32 s) {
    return surfWood[s & 0xFF];
}
__attribute__((weak)) bool8 SurfaceInfos_c::IsAudioMetal(uint32 s) {
    return surfMetal[s & 0xFF];
}
__attribute__((weak)) bool8 SurfaceInfos_c::IsAudioConcrete(
    uint32 s) {
    return surfConcrete[s & 0xFF];
}
__attribute__((weak)) bool8 SurfaceInfos_c::IsAudioGravel(uint32 s) {
    return surfGravel[s & 0xFF];
}
__attribute__((weak)) bool8 SurfaceInfos_c::IsAudioTile(uint32 s) {
    return surfTile[s & 0xFF];
}

__attribute__((weak)) uint8 StubIsLoadingTuneActive(void*)
    asm("_ZN12CAudioEngine19IsLoadingTuneActiveEv");
__attribute__((weak)) uint8 StubIsLoadingTuneActive(void*) {
    return loadingTune ? 1 : 0;
}
__attribute__((weak)) void* StubGetTaskSwim(const void*)
    asm("_ZNK16CPedIntelligence11GetTaskSwimEv");
__attribute__((weak)) void* StubGetTaskSwim(const void*) {
    return taskSwim;
}

// --- strong stubs: not reversed yet -----------------------------
asm(".globl AESoundManager\n.data\nAESoundManager:\n.zero 65536\n.text");

static int8 eventVolumes[256];
int8* CAEAudioEntity::m_pAudioEventVolumes = eventVolumes;
void CAEAudioEntity::UpdateParameters(CAESound*, int16) {}
CAEAudioEntity::~CAEAudioEntity() {}

int32 gCollisionLookup[195][4];
int16 MI_BASKETBALL = 1000;
int16 MI_PUNCHBAG = 1001;
int16 MI_GRASSHOUSE = 1002;
int16 MI_IMY_GRAY_CRATE = 1003;
void* StubModelInfoPtrs[20000]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");

int32 StubRandom(int32 min, int32) asm(
    "_ZN15CAEAudioUtility22GetRandomNumberInRangeEii");
int32 StubRandom(int32 min, int32) {
    ++randomCalls;
    if (randomIndex < randomCount)
        return randomQueue[randomIndex++];
    return min;
}
uint8 StubResolve(float p) asm(
    "_ZN15CAEAudioUtility18ResolveProbabilityEf");
uint8 StubResolve(float p) {
    resolveArg = p;
    return resolveProbability;
}
CAESound* StubRequest(void*, CAESound*) asm(
    "_ZN15CAESoundManager15RequestNewSoundEP8CAESound");
CAESound* StubRequest(void*, CAESound*) {
    CAESound* result =
        requestReturnsNull ? nullptr : &requestedPool[requestCount % 32];
    ++requestCount;
    return result;
}
int16 StubAreSounds(void*, int16 event, CAEAudioEntity*, CPhysical*)
    asm("_ZN15CAESoundManager51AreSoundsOfThisEventPlayingForThisEntityAndPhysicalEsP14CAEAudioEntityP9CPhysical");
int16 StubAreSounds(void*, int16 event, CAEAudioEntity*, CPhysical*) {
    ++areSoundsCount;
    return areSoundsResult[event & 3];
}

// --- fixtures ----------------------------------------------------
alignas(16) static uint8 entityBuffer[sizeof(CAECollisionAudioEntity) +
                                      256];
static CAECollisionAudioEntity* ent = nullptr;
alignas(16) static uint8 fakeA[0x800], fakeB[0x800], fakeMat[0x40];

static void ResetAll() {
    std::memset(entityBuffer, 0, sizeof(entityBuffer));
    ent = new (entityBuffer) CAECollisionAudioEntity();
    std::memset(fakeA, 0, sizeof(fakeA));
    std::memset(fakeB, 0, sizeof(fakeB));
    std::memset(fakeMat, 0, sizeof(fakeMat));
    std::memset(eventVolumes, 0, sizeof(eventVolumes));
    eventVolumes[116] = -10;
    eventVolumes[117] = -20;
    eventVolumes[118] = -15;
    eventVolumes[123] = -21;
    eventVolumes[125] = -22;
    eventVolumes[128] = -23;
    for (int i = 0; i < 195; ++i) {
        gCollisionLookup[i][0] = 5;
        gCollisionLookup[i][1] = 5;
        gCollisionLookup[i][2] = 100;
        gCollisionLookup[i][3] = 100;
    }
    std::memset(surfGrass, 0, sizeof(surfGrass));
    std::memset(surfWater, 0, sizeof(surfWater));
    std::memset(surfWood, 0, sizeof(surfWood));
    std::memset(surfMetal, 0, sizeof(surfMetal));
    std::memset(surfConcrete, 0, sizeof(surfConcrete));
    std::memset(surfGravel, 0, sizeof(surfGravel));
    std::memset(surfTile, 0, sizeof(surfTile));
    initCount = requestCount = stopForgetCount = setPositionCount =
        registerCount = loadBankCount = isBankCount = randomCalls =
            areSoundsCount = 0;
    randomCount = randomIndex = 0;
    bankLoaded = true;
    bankFailBank = -1;
    loadingTune = false;
    requestReturnsNull = false;
    frictionEffect = 0;
    taskSwim = nullptr;
    resolveProbability = 1;
    areSoundsResult[1] = areSoundsResult[2] = areSoundsResult[3] = 0;
    CTimer::m_snTimeInMilliseconds = 1000;
    ent->Initialise();
    initCount = requestCount = 0;
}
static CEntity* EntA() { return reinterpret_cast<CEntity*>(fakeA); }
static CEntity* EntB() { return reinterpret_cast<CEntity*>(fakeB); }
static void SetType(uint8* fake, int type) {
    At<uint8>(fake, 0x5A) = static_cast<uint8>(type);
}
static void SetModel(uint8* fake, int16 model) {
    At<int16>(fake, 0x32) = model;
}
static void SetSpeed(uint8* fake, CVector move, CVector turn) {
    At<CVector>(fake, 0x68) = move;
    At<CVector>(fake, 0x74) = turn;
}

int main() {
    CVector pos(1.0f, 2.0f, 3.0f);

    // Initialise / InitialisePostLoading / hardness / choose.
    ResetAll();
    CHECK(ent->m_nActiveCollisionSounds == 0);
    CHECK(ent->m_CollisionSoundIDHistory[0] == -1);
    CHECK(ent->m_CollisionSoundIDHistory[194] == -1);
    CHECK(ent->m_nLastBulletHitSoundID == -1);
    CHECK(ent->m_CollisionSoundList[299].SoundStatus == 0);
    CHECK(ent->m_CollisionSoundList[299].SurfaceA == 195);
    CHECK(ent->m_CollisionSoundList[299].SurfaceB == 195);
    ent->InitialisePostLoading();
    CHECK(loadBankCount == 2);
    CHECK(loadBankCalls[0][0] == 39 && loadBankCalls[0][1] == 2);
    CHECK(loadBankCalls[1][0] == 27 && loadBankCalls[1][1] == 3);
    gCollisionLookup[7][3] = 10;
    CHECK_NEAR(CAECollisionAudioEntity::
                   GetSurfaceHardnessVolumeOffset(7),
               -20.0f);
    CHECK_NEAR(CAECollisionAudioEntity::
                   GetSurfaceHardnessVolumeOffset(8),
               0.0f);
    CHECK(ent->ChooseCollisionSoundID(9) == 5);
    gCollisionLookup[9][0] = 10;
    gCollisionLookup[9][1] = 20;
    ent->AddCollisionSoundIDToHistory(9, 12);
    randomQueue[0] = 12;
    randomQueue[1] = 13;
    randomCount = 2;
    CHECK(ent->ChooseCollisionSoundID(9) == 13);
    CHECK(ent->m_CollisionSoundIDHistory[9] == 12);

    // AddToList / GetStatus (surfaces ignored, quirk).
    ResetAll();
    CAESound fakeSound;
    ent->AddCollisionSoundToList(EntA(), EntB(), 10, 11, &fakeSound,
                                 1);
    CHECK(ent->m_nActiveCollisionSounds == 1);
    CHECK(ent->m_CollisionSoundList[0].LoopStopTimeMs == 0);
    int32 index = -1;
    CHECK(ent->GetCollisionSoundStatus(EntB(), EntA(), 99, 98,
                                       &index) == 1);
    CHECK(index == 300); // non-looping match keeps scanning
    ent->AddCollisionSoundToList(EntA(), EntB(), 10, 11, &fakeSound,
                                 2);
    CHECK(ent->m_CollisionSoundList[1].LoopStopTimeMs == 1100);
    CHECK(ent->GetCollisionSoundStatus(EntA(), EntB(), 0, 0,
                                       &index) == 2);
    CHECK(index == 1);
    CHECK(ent->GetCollisionSoundStatus(EntA(), nullptr, 0, 0,
                                       &index) == 0);
    CHECK(index == 300);

    // AddToList 301st entry quirk (sentinel past the object).
    ResetAll();
    for (int i = 0; i < 300; ++i)
        ent->m_CollisionSoundList[i].pSound = &fakeSound;
    ent->AddCollisionSoundToList(EntA(), EntB(), 1, 2, &fakeSound, 2);
    tCollisionSound* past = &ent->m_CollisionSoundList[300];
    CHECK(past->pSound == &fakeSound);
    CHECK(past->SoundStatus == 2);
    CHECK(ent->m_nActiveCollisionSounds == 1);

    // Service / Reset.
    ResetAll();
    ent->AddCollisionSoundToList(EntA(), EntB(), 1, 2, &fakeSound, 2);
    ent->AddCollisionSoundToList(EntA(), EntB(), 1, 2, &fakeSound, 1);
    CTimer::m_snTimeInMilliseconds = 1099;
    ent->Service();
    CHECK(stopForgetCount == 0);
    CTimer::m_snTimeInMilliseconds = 1100;
    ent->Service();
    CHECK(stopForgetCount == 1);
    CHECK(lastStopForget == &fakeSound);
    CHECK(ent->m_CollisionSoundList[0].SoundStatus == 0);
    CHECK(ent->m_CollisionSoundList[0].LoopStopTimeMs == 1100);
    CHECK(ent->m_nActiveCollisionSounds == 1);
    ent->Reset(); // status 1 entry survives
    CHECK(ent->m_CollisionSoundList[1].SoundStatus == 1);
    CHECK(ent->m_nActiveCollisionSounds == 1);

    // UpdateParameters.
    ResetAll();
    CAESound sound;
    sound.m_AudioEvent = 1;
    sound.m_RelativeFrequency = 9.0f;
    ent->UpdateParameters(&sound, 0);
    CHECK_NEAR(sound.m_RelativeFrequency, 9.0f);
    sound.m_AudioEvent = 2;
    sound.m_ClientVariable = 1500.0f;
    ent->UpdateParameters(&sound, 0);
    CHECK_NEAR(sound.m_RelativeFrequency, 9.0f);
    CTimer::m_snTimeInMilliseconds = 1500;
    ent->UpdateParameters(&sound, -1);
    CHECK_NEAR(sound.m_RelativeFrequency, 9.0f);
    ent->UpdateParameters(&sound, 0);
    CHECK_NEAR(sound.m_RelativeFrequency, 1.26f);
    sound.m_AudioEvent = 128;
    ent->UpdateParameters(&sound, 0);
    CHECK_NEAR(sound.m_RelativeFrequency, 0.56f);
    sound.m_AudioEvent = 7;
    ent->AddCollisionSoundToList(EntA(), EntB(), 1, 2, &sound, 1);
    ent->UpdateParameters(&sound, 0);
    CHECK(ent->m_nActiveCollisionSounds == 1);
    ent->UpdateParameters(&sound, -1);
    CHECK(ent->m_nActiveCollisionSounds == 0);
    CHECK(ent->m_CollisionSoundList[0].pSound == nullptr);

    // PlayOneShot: both sides, history, list status 1.
    ResetAll();
    ent->PlayOneShotCollisionSound(EntA(), EntB(), 10, 11, 0.1f, pos);
    CHECK(initCount == 2 && requestCount == 2);
    CHECK(initCalls[0].bankSlot == 2 && initCalls[0].soundId == 5);
    CHECK(initCalls[0].environment == 0x424);
    CHECK_NEAR(initCalls[0].volume, -13.0f);
    CHECK(initCalls[0].playTime == 50);
    CHECK(ent->m_CollisionSoundIDHistory[10] == 5);
    CHECK(ent->m_nActiveCollisionSounds == 2);
    CHECK(ent->m_CollisionSoundList[0].SoundStatus == 1);
    CHECK(ent->m_CollisionSoundList[0].SurfaceA == 10);
    // Surface > 194 skipped; 192 vs other returns immediately.
    ResetAll();
    ent->PlayOneShotCollisionSound(EntA(), EntB(), 200, 201, 0.1f,
                                   pos);
    CHECK(initCount == 0);
    ResetAll();
    ent->PlayOneShotCollisionSound(EntA(), EntB(), 192, 11, 0.1f,
                                   pos);
    CHECK(initCount == 0 && requestCount == 0);
    // 192/192: bank 296, volume x5 each side.
    ResetAll();
    ent->PlayOneShotCollisionSound(EntA(), EntB(), 192, 192, 0.03125f,
                                   pos);
    CHECK(initCount == 2);
    CHECK(initCalls[0].bankSlot == 29);
    CHECK(isBankCalls[0][0] == 296 && isBankCalls[0][1] == 29);
    CHECK(initCalls[0].playTime == 22);  // 0.03125*5*500 = 78.125
    CHECK(initCalls[1].playTime == 0);   // volume now 0.5
    ResetAll();
    bankFailBank = 296;
    ent->PlayOneShotCollisionSound(EntA(), EntB(), 192, 192, 0.1f,
                                   pos);
    CHECK(initCount == 0);
    // 194: bank 226; sound id -1 skips the side.
    ResetAll();
    gCollisionLookup[194][0] = gCollisionLookup[194][1] = -1;
    ent->PlayOneShotCollisionSound(EntA(), EntB(), 194, 11, 0.1f,
                                   pos);
    CHECK(isBankCalls[0][0] == 226);
    CHECK(initCount == 1); // only side B
    // Threshold raises volume and clamps playTime.
    ResetAll();
    gCollisionLookup[10][2] = 80;
    ent->PlayOneShotCollisionSound(EntA(), EntB(), 10, 11, 0.02f,
                                   pos);
    CHECK(initCalls[0].playTime == 80);
    CHECK_NEAR(initCalls[0].volume,
               -13.0f + 20.0f * std::log10(10.0f / 20.0f));

    // PlayLooping: neither 63 -> volume -100, freq 0.6, grass id 0.
    ResetAll();
    surfGrass[10] = true;
    ent->PlayLoopingCollisionSound(EntA(), EntB(), 10, 11, 5.0f, pos,
                                   0);
    CHECK(initCount == 1);
    CHECK(initCalls[0].soundId == 0);
    CHECK_NEAR(initCalls[0].volume, -100.0f);
    CHECK_NEAR(initCalls[0].frequency, 0.6f);
    CHECK(initCalls[0].environment == 4);
    CHECK(ent->m_CollisionSoundList[0].SoundStatus == 2);
    // Both 63: relative move speed 1, level capped 0.3, flag on.
    ResetAll();
    SetSpeed(fakeA, CVector(1, 0, 0), CVector(0, 0, 0));
    SetSpeed(fakeB, CVector(0, 0, 0), CVector(0, 0, 0));
    ent->PlayLoopingCollisionSound(EntA(), EntB(), 63, 63, 0.0f, pos,
                                   1);
    CHECK_NEAR(initCalls[0].frequency, 0.6f); // max(0.3,.75)*.8
    CHECK_NEAR(initCalls[0].volume,
               -10.0f + 20.0f * std::log10(0.3f / 0.75f));
    CHECK(initCalls[0].soundId == 1);
    // Single 63 on B still uses A's speed (quirk); flag off /6.
    ResetAll();
    SetSpeed(fakeA, CVector(0.01f, 0, 0), CVector(0, 0, 0));
    SetSpeed(fakeB, CVector(9, 0, 0), CVector(0, 0, 0));
    ent->PlayLoopingCollisionSound(EntA(), EntB(), 10, 63, 0.0f, pos,
                                   0);
    // level = sqrt(0.01)*3/6 = 0.05
    CHECK_NEAR(initCalls[0].volume,
               -10.0f + 20.0f * std::log10(0.05f / 0.75f));
    // Water id 3, metal id 2.
    ResetAll();
    surfWater[11] = true;
    ent->PlayLoopingCollisionSound(EntA(), EntB(), 10, 11, 0.0f, pos,
                                   0);
    CHECK(initCalls[0].soundId == 3);
    ResetAll();
    surfMetal[10] = true;
    ent->PlayLoopingCollisionSound(EntA(), EntB(), 10, 11, 0.0f, pos,
                                   0);
    CHECK(initCalls[0].soundId == 2);

    // UpdateLooping smoothing.
    ResetAll();
    SetSpeed(fakeA, CVector(1, 0, 0), CVector(0, 0, 0));
    CAESound loopSound;
    loopSound.m_EmittedVolume = -50.0f;
    loopSound.m_RelativeFrequency = 0.5f;
    ent->UpdateLoopingCollisionSound(&loopSound, EntA(), EntB(), 63,
                                     10, 0.0f, pos, 1);
    CHECK_NEAR(loopSound.m_EmittedVolume, -49.0f); // +1 step
    CHECK_NEAR(loopSound.m_RelativeFrequency, 0.6f); // +0.1 step
    CHECK(setPositionCount == 1);
    loopSound.m_EmittedVolume = 0.0f;
    loopSound.m_RelativeFrequency = 2.0f;
    ent->UpdateLoopingCollisionSound(&loopSound, EntA(), EntB(), 63,
                                     10, 0.0f, pos, 1);
    CHECK_NEAR(loopSound.m_EmittedVolume, -1.0f);
    CHECK_NEAR(loopSound.m_RelativeFrequency, 1.9f);

    // ReportCollision gates and surface replacement.
    ResetAll();
    bankLoaded = false;
    ent->ReportCollision(EntA(), EntB(), 10, 11, pos, nullptr, 0.1f,
                         1.0f, 1, 0);
    CHECK(initCount == 0);
    ResetAll();
    ent->ReportCollision(EntA(), EntB(), 10, 11, pos, nullptr, 0.1f,
                         0.0f, 1, 0);
    CHECK(initCount == 0);
    ResetAll();
    SetModel(fakeA, 344); // surface A -> 45
    SetType(fakeB, 2);    // vehicle B -> 63
    At<int32>(fakeB, 0x738) = 3;
    ent->ReportCollision(EntA(), EntB(), 10, 11, pos, nullptr, 0.1f,
                         1.0f, 1, 0);
    CHECK(ent->m_CollisionSoundList[0].SurfaceA == 45);
    CHECK(ent->m_CollisionSoundList[0].SurfaceB == 63);
    // Vehicle vs building, normal up, friction != 1 -> surface 67.
    ResetAll();
    SetType(fakeA, 2);
    At<int32>(fakeA, 0x738) = 3;
    At<void*>(fakeA, 0x18) = fakeMat;
    At<CVector>(fakeMat, 0x20) = CVector(0, 0, 1);
    SetType(fakeB, 1);
    frictionEffect = 2;
    CVector normal(0, 0, 1);
    ent->ReportCollision(EntA(), EntB(), 10, 11, pos, &normal, 0.1f,
                         1.0f, 1, 0);
    CHECK(ent->m_CollisionSoundList[0].SurfaceA == 67);
    // Looping update path: existing status-2 entry refreshed.
    ResetAll();
    CAESound existing;
    existing.m_EmittedVolume = -20.0f;
    existing.m_RelativeFrequency = 0.6f;
    ent->AddCollisionSoundToList(EntA(), EntB(), 63, 63, &existing,
                                 2);
    CTimer::m_snTimeInMilliseconds = 5000;
    ent->ReportCollision(EntA(), EntB(), 63, 63, pos, nullptr, 0.1f,
                         1.0f, 0, 1);
    CHECK(ent->m_CollisionSoundList[0].LoopStopTimeMs == 5100);
    CHECK(setPositionCount == 1);
    CHECK(requestCount == 0);
    // Status 1 + no force flags -> PlayLooping.
    ResetAll();
    ent->AddCollisionSoundToList(EntA(), EntB(), 10, 11, &existing,
                                 1);
    ent->ReportCollision(EntA(), EntB(), 10, 11, pos, nullptr, 0.1f,
                         1.0f, 0, 0);
    CHECK(ent->m_CollisionSoundList[1].SoundStatus == 2);

    // Bullet hit.
    ResetAll();
    bankLoaded = false;
    ent->ReportBulletHit(EntA(), 10, pos, 0.0f);
    CHECK(initCount == 0);
    ResetAll();
    SetType(fakeA, 2);
    At<int32>(fakeA, 0x738) = 3;
    randomQueue[0] = 2;
    randomCount = 1;
    ent->ReportBulletHit(EntA(), 10, pos, 0.0f); // surface -> 63
    CHECK(initCount == 1 && initCalls[0].bankSlot == 3);
    CHECK(initCalls[0].soundId == 2); // default range 1..3
    ResetAll();
    surfWater[10] = true;
    randomQueue[0] = 17;
    randomCount = 1;
    ent->PlayBulletHitCollisionSound(10, pos, 0.0f);
    CHECK(initCalls[0].soundId == 17);
    CHECK_NEAR(initCalls[0].volume, -14.0f);
    CHECK_NEAR(initCalls[0].rollOff, 2.0f);
    CHECK(ent->m_nLastBulletHitSoundID == 17);
    // Repeat of last id is re-rolled.
    randomQueue[0] = 17;
    randomQueue[1] = 16;
    randomCount = 2;
    randomIndex = 0;
    ent->PlayBulletHitCollisionSound(10, pos, 0.0f);
    CHECK(initCalls[1].soundId == 16);
    ResetAll();
    surfMetal[10] = true;
    resolveProbability = 1;
    randomQueue[0] = 11;
    randomCount = 1;
    ent->PlayBulletHitCollisionSound(10, pos, 90.0f);
    CHECK(initCalls[0].soundId == 11);
    CHECK_NEAR(resolveArg, 0.0f);
    ResetAll();
    ent->PlayBulletHitCollisionSound(200, pos, 0.0f);
    CHECK(initCount == 0);

    // Object destruction.
    ResetAll();
    ent->ReportObjectDestruction(nullptr);
    CHECK(initCount == 0);
    SetModel(fakeA, 344);
    At<CVector>(fakeA, 0x08) = CVector(4, 5, 6);
    ent->ReportObjectDestruction(EntA());
    CHECK(initCount == 1 && initCalls[0].soundId == 11);
    CHECK_NEAR(initCalls[0].position.x, 4.0f);
    CHECK_NEAR(initCalls[0].variance, 0.0588f);
    ResetAll();
    SetModel(fakeA, MI_GRASSHOUSE);
    randomQueue[0] = 16;
    randomCount = 1;
    ent->ReportObjectDestruction(EntA());
    CHECK(initCount == 2 && requestCount == 2);
    CHECK(initCalls[0].soundId == 56);
    CHECK(initCalls[1].soundId == 16);
    CHECK(ent->ScratchSound.m_AudioEvent == 128);
    CHECK(ent->ScratchSound.m_Environment == 4);
    CHECK_NEAR(ent->ScratchSound.m_RelativeFrequency, 0.0f);
    CHECK_NEAR(ent->ScratchSound.m_ClientVariable, 1600.0f);
    // Col-model surface byte 45 -> id 11; 42 -> random 41..44.
    ResetAll();
    alignas(16) static uint8 modelInfo[0x40], colHolder[0x40],
        col[0x40], prim[0x40];
    std::memset(modelInfo, 0, sizeof(modelInfo));
    std::memset(colHolder, 0, sizeof(colHolder));
    std::memset(col, 0, sizeof(col));
    std::memset(prim, 0, sizeof(prim));
    SetModel(fakeA, 500);
    StubModelInfoPtrs[500] = modelInfo;
    At<void*>(modelInfo, 0x30) = colHolder;
    At<void*>(colHolder, 0x30) = col;
    At<int16>(col, 0) = 1;
    At<void*>(col, 0x08) = prim;
    prim[0x10] = 45;
    ent->ReportObjectDestruction(EntA());
    CHECK(initCount == 1 && initCalls[0].soundId == 11);
    prim[0x10] = 99;
    ent->ReportObjectDestruction(EntA());
    CHECK(initCount == 1);
    prim[0x10] = 172;
    randomQueue[0] = 43;
    randomCount = 1;
    ent->ReportObjectDestruction(EntA());
    CHECK(initCount == 2 && initCalls[1].soundId == 43);

    // Glass.
    ResetAll();
    ent->ReportGlassCollisionEvent(122, pos, 0);
    CHECK(initCount == 0);
    ent->ReportGlassCollisionEvent(123, pos, 0);
    CHECK(initCalls[0].soundId == 51);
    CHECK_NEAR(initCalls[0].volume, -21.0f);
    ent->ReportGlassCollisionEvent(125, pos, 250);
    CHECK(initCalls[1].soundId == 56);
    CHECK_NEAR(initCalls[1].frequency, 0.75f);
    CHECK(ent->ScratchSound.m_AudioEvent == 125);
    CHECK_NEAR(ent->ScratchSound.m_ClientVariable, 1250.0f);
    CHECK_NEAR(ent->ScratchSound.m_RelativeFrequency, 0.0f);

    // Water splash (physical).
    ResetAll();
    ent->ReportWaterSplash(
        reinterpret_cast<CPhysical*>(fakeA), -100.0f, 0);
    CHECK(initCount == 0); // moveSpeed.z 0 > -0.1
    At<float>(fakeA, 0x70) = -1.0f;
    areSoundsResult[2] = 1;
    ent->ReportWaterSplash(
        reinterpret_cast<CPhysical*>(fakeA), -100.0f, 0);
    CHECK(initCount == 0); // already playing
    areSoundsResult[2] = 0;
    SetType(fakeA, 2);
    ent->ReportWaterSplash(
        reinterpret_cast<CPhysical*>(fakeA), -5.0f, 0);
    CHECK(initCount == 2 && requestCount == 2);
    CHECK(initCalls[0].soundId == 67);
    CHECK(initCalls[0].environment == 0x84);
    CHECK_NEAR(initCalls[0].volume, -20.0f);
    CHECK_NEAR(initCalls[0].frequency, 0.94f);
    CHECK(initCalls[1].soundId == 66);
    CHECK(ent->ScratchSound.m_AudioEvent == 3);
    CHECK_NEAR(ent->ScratchSound.m_ClientVariable, 1248.0f);
    CHECK(registerCount == 2);
    // Ped swimming / not forced.
    ResetAll();
    SetType(fakeA, 3);
    ent->ReportWaterSplash(
        reinterpret_cast<CPhysical*>(fakeA), -5.0f, 0);
    CHECK(initCount == 0);
    taskSwim = fakeB;
    ent->ReportWaterSplash(
        reinterpret_cast<CPhysical*>(fakeA), -5.0f, 1);
    CHECK(initCount == 0);
    taskSwim = nullptr;
    ent->ReportWaterSplash(
        reinterpret_cast<CPhysical*>(fakeA), -5.0f, 1);
    CHECK(initCount == 2);
    CHECK_NEAR(initCalls[0].volume, -26.0f);
    // Bank not loaded: load unless loading tune.
    ResetAll();
    bankLoaded = false;
    ent->ReportWaterSplash(pos, -5.0f);
    CHECK(initCount == 0 && loadBankCount == 1);
    loadingTune = true;
    ent->ReportWaterSplash(pos, -5.0f);
    CHECK(loadBankCount == 1);
    // Water splash (position).
    ResetAll();
    ent->ReportWaterSplash(pos, -5.0f);
    CHECK(initCount == 2);
    CHECK(initCalls[0].environment == 4);
    CHECK_NEAR(initCalls[0].volume, -20.0f);
    CHECK_NEAR(initCalls[0].frequency, 1.26f);
    CHECK(ent->ScratchSound.m_AudioEvent == 2);
    CHECK_NEAR(ent->ScratchSound.m_ClientVariable, 1166.0f);

    if (failures == 0)
        std::printf("all ae_collision_audio_entity tests passed\n");
    return failures ? 1 : 0;
}
