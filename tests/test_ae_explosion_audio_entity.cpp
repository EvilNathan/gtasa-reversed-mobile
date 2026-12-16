// Host tests for CAEExplosionAudioEntity. Weak stubs for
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

#include "../source/game/Audio/AEAudioEnvironment.h"
#include "../source/game/Audio/AEAudioHardware.h"
#include "../source/game/Audio/AEAudioUtility.h"
#include "../source/game/Audio/AEExplosionAudioEntity.h"
#include "../source/game/Audio/AESoundManager.h"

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
static CAESound requestedPool[32];
static int soundDtorCount = 0;
static bool bankLoaded = true;
static int isBankCalls[16][2];
static int isBankCount = 0;
static int loadBankCalls[16][2];
static int loadBankCount = 0;
static CVector relativePosition(3.0f, 4.0f, 0.0f);
static int relativeCount = 0;
static float attenuationArg = 0.0f;
static float attenuationValue = -6.0f;
static int attenuationCount = 0;
static float probabilityArg = 0.0f;
static uint8 probabilityValue = 1;
static int probabilityCount = 0;
static int8 eventVolumes[256];

// --- weak stubs: already reversed ------------------------------
// CAESound (AESound.cpp), CAEAudioHardware (AEAudioHardware.cpp),
// CAESoundManager (AESoundManager.cpp), CAEAudioEnvironment
// (AEAudioEnvironment.cpp), CAEAudioUtility (AEAudioUtility.cpp).
asm(".weak AEAudioHardware\n.data\nAEAudioHardware:\n.zero 8192\n"
    ".text");
asm(".weak AESoundManager\n.data\nAESoundManager:\n.zero 65536\n"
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
__attribute__((weak)) CAESound::~CAESound() { ++soundDtorCount; }

__attribute__((weak)) uint8 CAEAudioHardware::IsSoundBankLoaded(
    uint16 bank, int16 slot) {
    if (isBankCount < 16) {
        isBankCalls[isBankCount][0] = bank;
        isBankCalls[isBankCount][1] = slot;
    }
    ++isBankCount;
    return bankLoaded ? 1 : 0;
}
__attribute__((weak)) void CAEAudioHardware::LoadSoundBank(
    uint16 bank, int16 slot) {
    if (loadBankCount < 16) {
        loadBankCalls[loadBankCount][0] = bank;
        loadBankCalls[loadBankCount][1] = slot;
    }
    ++loadBankCount;
}

__attribute__((weak)) CAESound* CAESoundManager::RequestNewSound(
    CAESound* sound) {
    CAESound* result = &requestedPool[requestCount % 32];
    std::memcpy(static_cast<void*>(result),
                static_cast<const void*>(sound), sizeof(CAESound));
    ++requestCount;
    return result;
}

__attribute__((weak)) void
CAEAudioEnvironment::GetPositionRelativeToCamera(CVector* out,
                                                 CVector*) {
    ++relativeCount;
    *out = relativePosition;
}
__attribute__((weak)) float CAEAudioEnvironment::GetDistanceAttenuation(
    float distance) {
    ++attenuationCount;
    attenuationArg = distance;
    return attenuationValue;
}
__attribute__((weak)) uint8 CAEAudioUtility::ResolveProbability(
    float probability) {
    ++probabilityCount;
    probabilityArg = probability;
    return probabilityValue;
}

// --- strong stubs: not reversed yet -----------------------------
// Base CAEAudioEntity: strong inert definitions.
void CAEAudioEntity::UpdateParameters(CAESound*, int16) {}
CAEAudioEntity::~CAEAudioEntity() {}
int8* CAEAudioEntity::m_pAudioEventVolumes = eventVolumes;

// --- fixtures ----------------------------------------------------
alignas(16) static uint8 entityBuffer[sizeof(CAEExplosionAudioEntity)];
static CAEExplosionAudioEntity* ent = nullptr;

static void ResetCounters() {
    initCount = requestCount = isBankCount = loadBankCount =
        relativeCount = attenuationCount = probabilityCount = 0;
    bankLoaded = true;
    probabilityValue = 1;
    relativePosition = CVector(3.0f, 4.0f, 0.0f);
    attenuationValue = -6.0f;
}

static void ResetAll() {
    std::memset(entityBuffer, 0, sizeof(entityBuffer));
    ent = new (entityBuffer) CAEExplosionAudioEntity();
    std::memset(eventVolumes, 0, sizeof(eventVolumes));
    eventVolumes[129] = 10;
    ResetCounters();
}

int main() {
    // Ctor zeroes the frequency index and the scratch physical
    // entity; the rest stays uninitialised (quirk, not asserted:
    // reading it would be UB).
    std::memset(entityBuffer, 0xAA, sizeof(entityBuffer));
    ent = new (entityBuffer) CAEExplosionAudioEntity();
    CHECK(ent->m_nLastExplosionFrequencyIndex == 0);
    CHECK(ent->ScratchSound.m_pPhysicalEntity == nullptr);
    ent->~CAEExplosionAudioEntity();

    ResetAll();
    // StaticInitialise loads bank 52 into slot 4.
    CAEExplosionAudioEntity::StaticInitialise();
    CHECK(loadBankCount == 1 && loadBankCalls[0][0] == 52 &&
          loadBankCalls[0][1] == 4);

    // Only event 129 plays; others do not even check the bank.
    CVector pos(10.0f, 20.0f, 30.0f);
    const int dtorsBefore = soundDtorCount;
    ent->AddAudioEvent(128, pos, 2.5f);
    ent->AddAudioEvent(130, pos, 2.5f);
    ent->AddAudioEvent(-1, pos, 2.5f);
    CHECK(isBankCount == 0 && initCount == 0 && requestCount == 0);
    CHECK(ent->m_nLastExplosionFrequencyIndex == 0);
    CHECK(soundDtorCount == dtorsBefore + 3); // local sound each time

    // Bank not loaded: the load is requested, nothing plays and
    // the frequency index does not advance.
    ResetCounters();
    bankLoaded = false;
    ent->AddAudioEvent(129, pos, 2.5f);
    CHECK(isBankCount == 1 && isBankCalls[0][0] == 52 &&
          isBankCalls[0][1] == 4);
    CHECK(loadBankCount == 1 && loadBankCalls[0][0] == 52 &&
          loadBankCalls[0][1] == 4);
    CHECK(initCount == 0 && requestCount == 0);
    CHECK(ent->m_nLastExplosionFrequencyIndex == 0);

    // Full explosion, coin flip true: index 0 -> 1 (frequency
    // 1.0), volume 10 + 2.5, stereo volume 12.5 - 6 - 3 = 3.5
    // at distance 5/12. Left gets the scaled frequency, right
    // the plain one.
    ResetCounters();
    ent->AddAudioEvent(129, pos, 2.5f);
    CHECK(ent->m_nLastExplosionFrequencyIndex == 1);
    CHECK(initCount == 5 && requestCount == 5);
    CHECK(relativeCount == 1 && attenuationCount == 1);
    CHECK_NEAR(attenuationArg, 5.0f / 12.0f);
    CHECK(probabilityCount == 1);
    CHECK_NEAR(probabilityArg, 0.5f);
    const int16 wantSounds[5] = {4, 3, 2, 1, 1};
    const float wantRollOff[5] = {2.0f, 4.0f, 7.5f, 0.06f, 0.06f};
    for (int i = 0; i < 5; ++i) {
        CHECK(initCalls[i].bankSlot == 4);
        CHECK(initCalls[i].soundId == wantSounds[i]);
        CHECK(initCalls[i].entity == ent);
        CHECK(initCalls[i].self == initCalls[0].self);
        CHECK(initCalls[i].self != &ent->ScratchSound);
        CHECK_NEAR(initCalls[i].doppler, 1.0f);
        CHECK(initCalls[i].frameDelay == 0 &&
              initCalls[i].playTime == 0);
        CHECK_NEAR(initCalls[i].rollOff, wantRollOff[i]);
        CHECK(requestedPool[i].m_SoundID == wantSounds[i]);
    }
    for (int i = 0; i < 3; ++i) {
        CHECK_NEAR(initCalls[i].position.x, 10.0f);
        CHECK_NEAR(initCalls[i].position.y, 20.0f);
        CHECK_NEAR(initCalls[i].position.z, 30.0f);
        CHECK_NEAR(initCalls[i].volume, 12.5f);
        CHECK_NEAR(initCalls[i].frequency, 1.0f);
        CHECK_NEAR(initCalls[i].variance, 0.06f);
        CHECK(initCalls[i].environment == 4);
    }
    CHECK_NEAR(initCalls[3].position.x, -1.0f);
    CHECK_NEAR(initCalls[4].position.x, 1.0f);
    for (int i = 3; i < 5; ++i) {
        CHECK_NEAR(initCalls[i].position.y, 0.0f);
        CHECK_NEAR(initCalls[i].position.z, 0.0f);
        CHECK_NEAR(initCalls[i].volume, 3.5f);
        CHECK_NEAR(initCalls[i].variance, 0.0f);
        CHECK(initCalls[i].environment == 0x1405);
    }
    CHECK_NEAR(initCalls[3].frequency, 1.18921f);
    CHECK_NEAR(initCalls[4].frequency, 1.0f);

    // Coin flip false swaps the stereo frequencies; the index
    // cycles 1 -> 2 (frequency 0.88).
    ResetCounters();
    probabilityValue = 0;
    ent->AddAudioEvent(129, pos, 0.0f);
    CHECK(ent->m_nLastExplosionFrequencyIndex == 2);
    CHECK(initCount == 5 && requestCount == 5);
    CHECK_NEAR(initCalls[0].frequency, 0.88f);
    CHECK_NEAR(initCalls[0].volume, 10.0f);
    CHECK_NEAR(initCalls[3].frequency, 0.88f);
    CHECK_NEAR(initCalls[4].frequency, 0.88f * 1.18921f);

    // Index wraps 2 -> 0 (frequency 1.12).
    ResetCounters();
    ent->AddAudioEvent(129, pos, 0.0f);
    CHECK(ent->m_nLastExplosionFrequencyIndex == 0);
    CHECK_NEAR(initCalls[0].frequency, 1.12f);
    CHECK_NEAR(initCalls[3].frequency, 1.12f * 1.18921f);
    CHECK_NEAR(initCalls[4].frequency, 1.12f);

    // UpdateParameters decays a positive volume by 1 per update
    // while playing, clamped at 0; everything else is untouched.
    CAESound sound;
    sound.m_EmittedVolume = 2.5f;
    ent->UpdateParameters(&sound, -1);
    CHECK_NEAR(sound.m_EmittedVolume, 2.5f);
    ent->UpdateParameters(&sound, 0);
    CHECK_NEAR(sound.m_EmittedVolume, 2.5f);
    ent->UpdateParameters(&sound, 1);
    CHECK_NEAR(sound.m_EmittedVolume, 1.5f);
    ent->UpdateParameters(&sound, 100);
    CHECK_NEAR(sound.m_EmittedVolume, 0.5f);
    ent->UpdateParameters(&sound, 1);
    CHECK_NEAR(sound.m_EmittedVolume, 0.0f);
    ent->UpdateParameters(&sound, 1);
    CHECK_NEAR(sound.m_EmittedVolume, 0.0f);
    sound.m_EmittedVolume = -3.0f;
    ent->UpdateParameters(&sound, 1);
    CHECK_NEAR(sound.m_EmittedVolume, -3.0f);

    if (failures == 0)
        std::printf("all CAEExplosionAudioEntity tests passed\n");
    return failures ? 1 : 0;
}
