// Host tests for CAEWaterCannonAudioEntity. Weak stubs for
// symbols already reversed elsewhere come first; strong stubs
// for the rest follow. No libc/libm/std::/new/delete or
// vtable/typeinfo stubs (base typeinfo comes from defining its
// virtual below). The vptr is never asserted.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Audio/AEAudioHardware.h"
#include "../source/game/Audio/AEWaterCannonAudioEntity.h"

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
static int stopCount = 0;
static CAESound* stopped[32];
static int setPositionCount = 0;
static CVector lastSetPosition;
static int soundDtorCount = 0;
static int bankFailBank = -1;
static int isBankCalls[16][2];
static int isBankCount = 0;

// --- weak stubs: already reversed ------------------------------
// CAESound (AESound.cpp), CAEAudioHardware (AEAudioHardware.cpp).
asm(".weak AEAudioHardware\n.data\nAEAudioHardware:\n.zero 8192\n"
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
__attribute__((weak)) void CAESound::StopSound() {
    if (stopCount < 32)
        stopped[stopCount] = this;
    ++stopCount;
}
__attribute__((weak)) void CAESound::SetPosition(CVector position) {
    ++setPositionCount;
    lastSetPosition = position;
    m_Position = position;
}
__attribute__((weak)) CAESound::~CAESound() { ++soundDtorCount; }

__attribute__((weak)) uint8 CAEAudioHardware::IsSoundBankLoaded(
    uint16 bank, int16 slot) {
    if (isBankCount < 16) {
        isBankCalls[isBankCount][0] = bank;
        isBankCalls[isBankCount][1] = slot;
    }
    ++isBankCount;
    return bank != bankFailBank ? 1 : 0;
}

// --- strong stubs: not reversed yet -----------------------------
asm(".globl AESoundManager\n.data\nAESoundManager:\n.zero 65536\n"
    ".text");

// Base CAEAudioEntity: strong inert definitions.
void CAEAudioEntity::UpdateParameters(CAESound*, int16) {}
CAEAudioEntity::~CAEAudioEntity() {}

CAESound* StubRequest(void*, CAESound* sound) asm(
    "_ZN15CAESoundManager15RequestNewSoundEP8CAESound");
CAESound* StubRequest(void*, CAESound* sound) {
    CAESound* result =
        requestReturnsNull ? nullptr : &requestedPool[requestCount % 32];
    if (result)
        std::memcpy(static_cast<void*>(result),
                    static_cast<const void*>(sound), sizeof(CAESound));
    ++requestCount;
    return result;
}

// --- fixtures ----------------------------------------------------
alignas(16) static uint8 entityBuffer[sizeof(CAEWaterCannonAudioEntity)];
alignas(16) static uint8 cannonBuffer[sizeof(CWaterCannon)];
static CAEWaterCannonAudioEntity* ent = nullptr;
static CWaterCannon* cannon = nullptr;

static void ResetCounters() {
    initCount = requestCount = stopCount = setPositionCount =
        isBankCount = 0;
    requestReturnsNull = false;
    bankFailBank = -1;
}

static void ResetAll() {
    std::memset(entityBuffer, 0, sizeof(entityBuffer));
    ent = new (entityBuffer) CAEWaterCannonAudioEntity();
    std::memset(cannonBuffer, 0, sizeof(cannonBuffer));
    cannon = new (cannonBuffer) CWaterCannon();
    ResetCounters();
}

int main() {
    // Ctor sets m_bInitialised and the scratch physical entity;
    // the rest stays uninitialised (quirk, not asserted: reading
    // it would be UB).
    std::memset(entityBuffer, 0xAA, sizeof(entityBuffer));
    ent = new (entityBuffer) CAEWaterCannonAudioEntity();
    CHECK(ent->m_bInitialised == 0);
    CHECK(ent->ScratchSound.m_pPhysicalEntity == nullptr);
    ent->~CAEWaterCannonAudioEntity();

    ResetAll();
    // Initialise stores the cannon, zeroes splash, sets flags,
    // and does not clear the sound pointers.
    CAESound dummy;
    ent->m_WaterCannonSounds[1].SoundPtr = &dummy;
    ent->m_vSplashPosition = CVector(1.0f, 2.0f, 3.0f);
    ent->m_fSplashStrength = 9.0f;
    ent->m_bCurrentlySplashing = 1;
    ent->Initialise(cannon);
    CHECK(ent->m_pGameEntity ==
          reinterpret_cast<CEntity*>(cannon));
    CHECK(ent->m_bInitialised == 1);
    CHECK(ent->m_bCurrentlySplashing == 0);
    CHECK_NEAR(ent->m_vSplashPosition.x, 0.0f);
    CHECK_NEAR(ent->m_fSplashStrength, 0.0f);
    CHECK(ent->m_WaterCannonSounds[1].SoundPtr == &dummy);
    ent->m_WaterCannonSounds[1].SoundPtr = nullptr;

    // Set/Clear splash info.
    ent->SetSplashInfo(CVector(4.0f, 5.0f, 6.0f), 7.5f);
    CHECK(ent->m_bCurrentlySplashing == 1);
    CHECK_NEAR(ent->m_vSplashPosition.y, 5.0f);
    CHECK_NEAR(ent->m_fSplashStrength, 7.5f);
    ent->ClearSplashInfo();
    CHECK(ent->m_bCurrentlySplashing == 0);
    CHECK_NEAR(ent->m_vSplashPosition.z, 0.0f);
    CHECK_NEAR(ent->m_fSplashStrength, 0.0f);

    // Empty functions change nothing.
    CAEWaterCannonAudioEntity::StaticInitialise();
    CVector pos(1.0f, 1.0f, 1.0f);
    ent->AddAudioEvent(123, pos);
    CHECK(ent->m_bInitialised == 1 && initCount == 0 &&
          requestCount == 0 && stopCount == 0);

    // Terminate stops live sounds, keeps pointers and flag.
    CAESound a, b;
    ent->m_WaterCannonSounds[0].SoundPtr = &a;
    ent->m_WaterCannonSounds[2].SoundPtr = &b;
    ent->Terminate();
    CHECK(stopCount == 2 && stopped[0] == &a && stopped[1] == &b);
    CHECK(ent->m_WaterCannonSounds[0].SoundPtr == &a);
    CHECK(ent->m_bInitialised == 1);

    // UpdateParameters only forgets on playPosition == -1,
    // including duplicate pointers.
    ent->m_WaterCannonSounds[1].SoundPtr = &a;
    ent->UpdateParameters(&a, 0);
    CHECK(ent->m_WaterCannonSounds[0].SoundPtr == &a);
    ent->UpdateParameters(&a, -1);
    CHECK(ent->m_WaterCannonSounds[0].SoundPtr == nullptr);
    CHECK(ent->m_WaterCannonSounds[1].SoundPtr == nullptr);
    CHECK(ent->m_WaterCannonSounds[2].SoundPtr == &b);
    ent->m_WaterCannonSounds[2].SoundPtr = nullptr;

    // UpdateGeneric: inactive without a sound is a no-op;
    // inactive with one stops it without nulling.
    ResetCounters();
    ent->UpdateGenericWaterCannonSound(0, 0, 0, 0, 1.0f, 1.0f, pos,
                                      2.0f);
    CHECK(stopCount == 0 && initCount == 0);
    ent->m_WaterCannonSounds[0].SoundPtr = &a;
    ent->UpdateGenericWaterCannonSound(0, 0, 0, 0, 1.0f, 1.0f, pos,
                                      2.0f);
    CHECK(stopCount == 1 && stopped[0] == &a);
    CHECK(ent->m_WaterCannonSounds[0].SoundPtr == &a);

    // Active with a live sound only retunes it.
    ResetCounters();
    ent->UpdateGenericWaterCannonSound(1, 0, 9, 9, 0.25f, -4.0f,
                                      CVector(7.0f, 8.0f, 9.0f),
                                      3.0f);
    CHECK(initCount == 0 && requestCount == 0);
    CHECK_NEAR(a.m_EmittedVolume, -4.0f);
    CHECK_NEAR(a.m_RelativeFrequency, 0.25f);
    CHECK(setPositionCount == 1);
    CHECK_NEAR(lastSetPosition.z, 9.0f);
    ent->m_WaterCannonSounds[0].SoundPtr = nullptr;

    // Active without one requests through ScratchSound with
    // 1.0f placeholders patched afterwards, environment = 4.
    ResetCounters();
    ent->UpdateGenericWaterCannonSound(1, 3, 2, 5, 0.5f, -9.0f,
                                      CVector(1.0f, 2.0f, 3.0f),
                                      2.5f);
    CHECK(initCount == 1 && requestCount == 1);
    CHECK(initCalls[0].bankSlot == 2 && initCalls[0].soundId == 5);
    CHECK(initCalls[0].entity == ent);
    CHECK(initCalls[0].self == &ent->ScratchSound);
    CHECK_NEAR(initCalls[0].volume, -9.0f);
    CHECK_NEAR(initCalls[0].rollOff, 1.0f);
    CHECK_NEAR(initCalls[0].frequency, 1.0f);
    CHECK_NEAR(initCalls[0].doppler, 1.0f);
    CHECK(initCalls[0].frameDelay == 0 &&
          initCalls[0].environment == 0 &&
          initCalls[0].playTime == 0);
    CHECK_NEAR(initCalls[0].variance, 0.0f);
    CHECK_NEAR(ent->ScratchSound.m_RollOffFactor, 2.5f);
    CHECK_NEAR(ent->ScratchSound.m_RelativeFrequency, 0.5f);
    CHECK(ent->ScratchSound.m_Environment == 4);
    CHECK(ent->m_WaterCannonSounds[3].SoundPtr ==
          &requestedPool[0]);
    CHECK_NEAR(requestedPool[0].m_EmittedVolume, -9.0f);

    // A failed request is stored as nullptr.
    ResetCounters();
    requestReturnsNull = true;
    ent->m_WaterCannonSounds[3].SoundPtr = nullptr;
    ent->UpdateGenericWaterCannonSound(1, 3, 2, 5, 0.5f, -9.0f, pos,
                                      2.0f);
    CHECK(requestCount == 1);
    CHECK(ent->m_WaterCannonSounds[3].SoundPtr == nullptr);

    // Service gates: uninitialised, then each bank check.
    ResetAll();
    ent->Service();
    CHECK(isBankCount == 0 && initCount == 0);
    ent->Initialise(cannon);
    bankFailBank = 59;
    ent->Service();
    CHECK(isBankCount == 1 && isBankCalls[0][0] == 59 &&
          isBankCalls[0][1] == 0 && initCount == 0);
    ResetCounters();
    bankFailBank = 39;
    ent->Service();
    CHECK(isBankCount == 2 && isBankCalls[1][0] == 39 &&
          isBankCalls[1][1] == 2 && initCount == 0);

    // Service creates all four sounds: cannon slots from the
    // closest point, splash slots from the splash position.
    // Splash strength is ignored (constant volumes).
    ResetCounters();
    cannon->ID = 3;
    cannon->PointClosestToOrigin = 5;
    cannon->aPointsUsed[5] = true;
    cannon->aPoints[5] = CVector(10.0f, 11.0f, 12.0f);
    ent->SetSplashInfo(CVector(20.0f, 21.0f, 22.0f), 99.0f);
    ent->Service();
    CHECK(initCount == 4 && requestCount == 4 && stopCount == 0);
    CHECK(initCalls[0].bankSlot == 0 && initCalls[0].soundId == 0);
    CHECK_NEAR(initCalls[0].position.x, 10.0f);
    CHECK_NEAR(requestedPool[0].m_EmittedVolume, 6.0f);
    CHECK_NEAR(requestedPool[0].m_RelativeFrequency, 1.78f);
    CHECK_NEAR(requestedPool[0].m_RollOffFactor, 2.0f);
    CHECK(initCalls[1].bankSlot == 2 && initCalls[1].soundId == 3);
    CHECK_NEAR(requestedPool[1].m_EmittedVolume, -9.0f);
    CHECK_NEAR(requestedPool[1].m_RelativeFrequency, 0.5f);
    CHECK(initCalls[2].bankSlot == 2 && initCalls[2].soundId == 3);
    CHECK_NEAR(initCalls[2].position.x, 20.0f);
    CHECK_NEAR(requestedPool[2].m_EmittedVolume, -3.0f);
    CHECK_NEAR(requestedPool[2].m_RelativeFrequency, 1.0f);
    CHECK_NEAR(requestedPool[3].m_EmittedVolume, -9.0f);
    CHECK_NEAR(requestedPool[3].m_RelativeFrequency, 0.5f);
    for (int i = 0; i < 4; ++i)
        CHECK(ent->m_WaterCannonSounds[i].SoundPtr ==
              &requestedPool[i]);

    // Second Service retunes the live sounds in place.
    ResetCounters();
    cannon->aPoints[5] = CVector(13.0f, 11.0f, 12.0f);
    ent->Service();
    CHECK(initCount == 0 && requestCount == 0 && stopCount == 0);
    CHECK(setPositionCount == 4);
    CHECK_NEAR(requestedPool[0].m_Position.x, 13.0f);
    CHECK_NEAR(requestedPool[3].m_Position.x, 20.0f);

    // Cannon ID 0 stops the cannon sounds (quirk) while the
    // splash sounds keep playing; pointers are kept.
    ResetCounters();
    cannon->ID = 0;
    ent->Service();
    CHECK(stopCount == 2 && stopped[0] == &requestedPool[0] &&
          stopped[1] == &requestedPool[1]);
    CHECK(setPositionCount == 2);
    CHECK(ent->m_WaterCannonSounds[0].SoundPtr ==
          &requestedPool[0]);

    // Unused closest point also stops the cannon sounds, and
    // clearing the splash stops the splash sounds.
    ResetCounters();
    cannon->ID = 3;
    cannon->aPointsUsed[5] = false;
    ent->ClearSplashInfo();
    ent->Service();
    CHECK(stopCount == 4);
    CHECK(setPositionCount == 0);

    if (failures == 0)
        std::printf("all CAEWaterCannonAudioEntity tests passed\n");
    return failures ? 1 : 0;
}
