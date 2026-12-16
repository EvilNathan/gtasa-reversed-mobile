// Host tests for CAEFireAudioEntity. Weak stubs for symbols
// already reversed elsewhere come first; strong stubs for the
// rest follow. No libc/libm/std::/new/delete or
// vtable/typeinfo stubs (base typeinfo comes from defining its
// virtual below). The vptr is never asserted.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Audio/AEAudioHardware.h"
#include "../source/game/Audio/AEFireAudioEntity.h"
#include "../source/game/Audio/AESoundManager.h"
#include "../source/game/Maths/Quaternion.h"

// Minimal FxSystem_c, as in AEFireAudioEntity.cpp (the real
// header defines its own CAEFireAudioEntity).
class FxSystem_c {
public:
    void GetCompositeMatrix(RwMatrixTag* matrix);
    int32 GetPlayStatus();
};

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
static int cancelCount = 0;
static CAEAudioEntity* cancelledEntity = nullptr;
static int cancelledClearOwner = -1;
static int stopAndForgetCount = 0;
static CAESound* stoppedAndForgotten = nullptr;
static int setPositionCount = 0;
static CVector lastSetPosition;
static int soundDtorCount = 0;
static bool bankLoaded = true;
static int isBankCalls[16][2];
static int isBankCount = 0;
static int loadBankCalls[16][2];
static int loadBankCount = 0;
static int32 playStatus = 0;
static int getPlayStatusCount = 0;
static int getCompositeMatrixCount = 0;
static CVector compositePosition(10.0f, 20.0f, 30.0f);
static int8 eventVolumes[256];

// --- weak stubs: already reversed ------------------------------
// CAESound (AESound.cpp), CAEAudioHardware (AEAudioHardware.cpp),
// CAESoundManager (AESoundManager.cpp), FxSystem_c
// (Fx/FxSystem.cpp).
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
    m_AudioEvent = -1; // as the real Initialise does
    m_ClientVariable = -1.0f;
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
__attribute__((weak)) void CAESound::SetPosition(CVector position) {
    ++setPositionCount;
    lastSetPosition = position;
    m_Position = position;
}
__attribute__((weak)) void CAESound::StopSoundAndForget() {
    ++stopAndForgetCount;
    stoppedAndForgotten = this;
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
    CAESound* result =
        requestReturnsNull ? nullptr : &requestedPool[requestCount % 32];
    if (result)
        std::memcpy(static_cast<void*>(result),
                    static_cast<const void*>(sound), sizeof(CAESound));
    ++requestCount;
    return result;
}
__attribute__((weak)) void
CAESoundManager::CancelSoundsOwnedByAudioEntity(
    CAEAudioEntity* audioEntity, uint8 clearOwner) {
    ++cancelCount;
    cancelledEntity = audioEntity;
    cancelledClearOwner = clearOwner;
}

__attribute__((weak)) void FxSystem_c::GetCompositeMatrix(
    RwMatrixTag* matrix) {
    ++getCompositeMatrixCount;
    matrix->pos = {compositePosition.x, compositePosition.y,
                   compositePosition.z};
}
__attribute__((weak)) int32 FxSystem_c::GetPlayStatus() {
    ++getPlayStatusCount;
    return playStatus;
}

// --- strong stubs: not reversed yet -----------------------------
// Base CAEAudioEntity: strong inert definitions.
void CAEAudioEntity::UpdateParameters(CAESound*, int16) {}
CAEAudioEntity::~CAEAudioEntity() {}
int8* CAEAudioEntity::m_pAudioEventVolumes = eventVolumes;

// Owning TU BELUM TERBUKTI; values TERAMATI at 0x8688D8.
float gfFireFrequencyVariations[5] = {1.16f, 1.08f, 1.0f, 0.92f,
                                      0.84f};

// --- fixtures ----------------------------------------------------
alignas(16) static uint8 entityBuffer[sizeof(CAEFireAudioEntity)];
static CAEFireAudioEntity* ent = nullptr;
static FxSystem_c parent;

static void ResetCounters() {
    initCount = requestCount = cancelCount = stopAndForgetCount =
        setPositionCount = isBankCount = loadBankCount =
        getPlayStatusCount = getCompositeMatrixCount = 0;
    requestReturnsNull = false;
    bankLoaded = true;
    playStatus = 0;
    cancelledEntity = nullptr;
    cancelledClearOwner = -1;
    stoppedAndForgotten = nullptr;
}

static void ResetAll() {
    std::memset(entityBuffer, 0, sizeof(entityBuffer));
    ent = new (entityBuffer) CAEFireAudioEntity();
    std::memset(eventVolumes, 0, sizeof(eventVolumes));
    eventVolumes[137] = -10;
    eventVolumes[100] = -5;
    CAEFireAudioEntity::m_snLastFireFrequencyIndex = 0;
    ResetCounters();
}

int main() {
    // Ctor sets the parent and the scratch physical entity; the
    // sound pointers stay uninitialised (quirk, not asserted:
    // reading them would be UB).
    std::memset(entityBuffer, 0xAA, sizeof(entityBuffer));
    ent = new (entityBuffer) CAEFireAudioEntity();
    CHECK(ent->m_pParentEffectSystem == nullptr);
    CHECK(ent->ScratchSound.m_pPhysicalEntity == nullptr);
    ent->~CAEFireAudioEntity();

    ResetAll();
    // StaticInitialise loads bank 52 into slot 4.
    CAEFireAudioEntity::StaticInitialise();
    CHECK(loadBankCount == 1 && loadBankCalls[0][0] == 52 &&
          loadBankCalls[0][1] == 4);

    // Initialise stores the parent and clears both sounds.
    CAESound dummy;
    ent->m_pFireSound = &dummy;
    ent->m_pFireSound2 = &dummy;
    ent->Initialise(&parent);
    CHECK(ent->m_pParentEffectSystem == &parent);
    CHECK(ent->m_pFireSound == nullptr);
    CHECK(ent->m_pFireSound2 == nullptr);

    // Terminate cancels owned sounds with clearOwner=1, clears
    // the parent, keeps the sound pointers (quirk).
    ent->m_pFireSound = &dummy;
    ent->Terminate();
    CHECK(cancelCount == 1 && cancelledEntity == ent &&
          cancelledClearOwner == 1);
    CHECK(ent->m_pParentEffectSystem == nullptr);
    CHECK(ent->m_pFireSound == &dummy);
    ent->m_pFireSound = nullptr;

    // AddAudioEvent: no parent, nothing plays.
    ResetCounters();
    CVector pos(1.0f, 2.0f, 3.0f);
    ent->AddAudioEvent(100, pos);
    ent->AddAudioEvent(137, pos);
    CHECK(initCount == 0 && requestCount == 0);

    // Events 138..140 ignored even with a parent.
    ent->Initialise(&parent);
    ent->AddAudioEvent(138, pos);
    ent->AddAudioEvent(139, pos);
    ent->AddAudioEvent(140, pos);
    CHECK(initCount == 0 && requestCount == 0);

    // Water (137): two sounds, events 3/4, second +20 volume.
    ent->AddAudioEvent(137, pos);
    CHECK(initCount == 2 && requestCount == 2);
    CHECK(initCalls[0].bankSlot == 2 && initCalls[0].soundId == 3);
    CHECK(initCalls[0].entity == ent);
    CHECK_NEAR(initCalls[0].volume, -10.0f);
    CHECK_NEAR(initCalls[0].rollOff, 2.0f);
    CHECK_NEAR(initCalls[0].frequency, 0.75f);
    CHECK_NEAR(initCalls[0].doppler, 0.6f);
    CHECK(initCalls[0].frameDelay == 0 &&
          initCalls[0].environment == 4 &&
          initCalls[0].playTime == 0);
    CHECK_NEAR(initCalls[0].position.y, 2.0f);
    CHECK(requestedPool[0].m_AudioEvent == 3);
    CHECK_NEAR(requestedPool[0].m_FrequencyVariance, 0.06f);
    CHECK(initCalls[1].bankSlot == 0 && initCalls[1].soundId == 0);
    CHECK_NEAR(initCalls[1].volume, 10.0f);
    CHECK_NEAR(initCalls[1].frequency, 1.78f);
    CHECK(requestedPool[1].m_AudioEvent == 4);
    CHECK_NEAR(requestedPool[1].m_FrequencyVariance, 0.06f);
    CHECK(ent->m_pFireSound == &requestedPool[0]);
    CHECK(ent->m_pFireSound2 == &requestedPool[1]);

    // Already playing: both water and fire are refused.
    ResetCounters();
    ent->AddAudioEvent(137, pos);
    ent->AddAudioEvent(100, pos);
    CHECK(initCount == 0 && requestCount == 0);
    // Fire only checks m_pFireSound: with only m_pFireSound2
    // set, fire still plays; water does not.
    ent->m_pFireSound = nullptr;
    ent->m_pFireSound2 = &dummy;
    ent->AddAudioEvent(137, pos);
    CHECK(initCount == 0);
    ent->AddAudioEvent(100, pos);
    CHECK(initCount == 2 && requestCount == 2);

    // Fire: index advanced 0->1, frequency 1.08, second sound
    // requested but discarded (quirk), tagged event 1.
    CHECK(CAEFireAudioEntity::m_snLastFireFrequencyIndex == 1);
    CHECK(initCalls[0].bankSlot == 4 && initCalls[0].soundId == 0);
    CHECK_NEAR(initCalls[0].volume, -5.0f);
    CHECK_NEAR(initCalls[0].frequency, 1.08f);
    CHECK_NEAR(initCalls[0].doppler, 1.0f);
    CHECK(initCalls[0].environment == 4);
    CHECK(requestedPool[0].m_AudioEvent == -1);
    CHECK(ent->m_pFireSound == &requestedPool[0]);
    CHECK(isBankCount == 1 && isBankCalls[0][0] == 138 &&
          isBankCalls[0][1] == 19);
    CHECK(initCalls[1].bankSlot == 19 && initCalls[1].soundId == 26);
    CHECK_NEAR(initCalls[1].volume, -22.0f); // -5 + 3 - 20
    CHECK_NEAR(initCalls[1].frequency, 1.08f * 0.6f);
    CHECK(requestedPool[1].m_AudioEvent == 1);
    CHECK_NEAR(requestedPool[1].m_ClientVariable, -2.0f);
    CHECK(ent->m_pFireSound2 == &dummy); // discarded, not stored
    CHECK(loadBankCount == 0);

    // Fire with the bank not loaded: requests the load instead
    // of the second sound. Index wraps 4->0.
    ResetAll();
    ent->Initialise(&parent);
    CAEFireAudioEntity::m_snLastFireFrequencyIndex = 4;
    bankLoaded = false;
    ent->PlayFireSounds(100, pos);
    CHECK(CAEFireAudioEntity::m_snLastFireFrequencyIndex == 0);
    CHECK_NEAR(initCalls[0].frequency, 1.16f);
    CHECK(initCount == 1 && requestCount == 1);
    CHECK(loadBankCount == 1 && loadBankCalls[0][0] == 138 &&
          loadBankCalls[0][1] == 19);

    // Failed requests are stored as nullptr.
    ResetCounters();
    requestReturnsNull = true;
    ent->PlayWaterSounds(137, pos);
    CHECK(ent->m_pFireSound == nullptr);
    CHECK(ent->m_pFireSound2 == nullptr);

    // UpdateParameters, finished (-1): forgets the matching
    // slot; m_pFireSound wins when both match (quirk).
    CAESound a, b;
    ent->m_pFireSound = &a;
    ent->m_pFireSound2 = &b;
    ent->UpdateParameters(&b, -1);
    CHECK(ent->m_pFireSound == &a && ent->m_pFireSound2 == nullptr);
    ent->m_pFireSound2 = &a;
    ent->UpdateParameters(&a, -1);
    CHECK(ent->m_pFireSound == nullptr && ent->m_pFireSound2 == &a);
    ent->m_pFireSound2 = nullptr;
    // playPosition 0 and < -1 do nothing.
    ent->m_pFireSound = &a;
    ent->UpdateParameters(&a, 0);
    ent->UpdateParameters(&a, -2);
    CHECK(ent->m_pFireSound == &a);
    ent->m_pFireSound = nullptr;

    // Playing: follows the parent, then steps by m_AudioEvent.
    ResetCounters();
    CAESound s;
    s.m_AudioEvent = 1;
    s.m_ClientVariable = -2.0f;
    s.m_EmittedVolume = -5.0f;
    ent->UpdateParameters(&s, 1);
    CHECK(getCompositeMatrixCount == 1 && setPositionCount == 1);
    CHECK_NEAR(lastSetPosition.x, 10.0f);
    CHECK_NEAR(lastSetPosition.z, 30.0f);
    CHECK_NEAR(s.m_EmittedVolume, -3.0f); // fade in by 2
    ent->UpdateParameters(&s, 1);
    CHECK_NEAR(s.m_EmittedVolume, -2.0f); // clamped to client
    CHECK(s.m_AudioEvent == 1);
    ent->UpdateParameters(&s, 1);
    CHECK(s.m_AudioEvent == 2); // reached target
    CHECK_NEAR(s.m_EmittedVolume, -2.0f);
    // Event 2 fades out by 0.75, stops at -30.
    ent->UpdateParameters(&s, 1);
    CHECK_NEAR(s.m_EmittedVolume, -2.75f);
    s.m_EmittedVolume = -30.0f;
    ent->UpdateParameters(&s, 1);
    CHECK(stopAndForgetCount == 1 && stoppedAndForgotten == &s);
    s.m_EmittedVolume = -29.5f;
    ent->UpdateParameters(&s, 1);
    CHECK_NEAR(s.m_EmittedVolume, -30.25f);
    CHECK(stopAndForgetCount == 1);

    // Event 3 (water): fades by 1 only once parent stopped,
    // floored at -100.
    s.m_AudioEvent = 3;
    s.m_EmittedVolume = -50.0f;
    playStatus = 0;
    ent->UpdateParameters(&s, 1);
    CHECK_NEAR(s.m_EmittedVolume, -50.0f);
    playStatus = 1;
    ent->UpdateParameters(&s, 1);
    CHECK_NEAR(s.m_EmittedVolume, -51.0f);
    s.m_EmittedVolume = -100.0f;
    ent->UpdateParameters(&s, 1);
    CHECK_NEAR(s.m_EmittedVolume, -100.0f);

    // Event 4 (water): silenced once parent stopped.
    s.m_AudioEvent = 4;
    s.m_EmittedVolume = -10.0f;
    playStatus = 0;
    ent->UpdateParameters(&s, 1);
    CHECK_NEAR(s.m_EmittedVolume, -10.0f);
    playStatus = 1;
    ent->UpdateParameters(&s, 1);
    CHECK_NEAR(s.m_EmittedVolume, -100.0f);

    // Other events: follow only. Without a parent: no follow,
    // events 3/4 inert, event 2 still fades.
    ResetCounters();
    s.m_AudioEvent = -1;
    s.m_EmittedVolume = -10.0f;
    ent->UpdateParameters(&s, 1);
    CHECK(setPositionCount == 1);
    CHECK_NEAR(s.m_EmittedVolume, -10.0f);
    ent->m_pParentEffectSystem = nullptr;
    s.m_AudioEvent = 4;
    playStatus = 1;
    ent->UpdateParameters(&s, 1);
    CHECK(setPositionCount == 1 && getPlayStatusCount == 0);
    CHECK_NEAR(s.m_EmittedVolume, -10.0f);
    s.m_AudioEvent = 2;
    ent->UpdateParameters(&s, 1);
    CHECK_NEAR(s.m_EmittedVolume, -10.75f);

    ent->~CAEFireAudioEntity();
    if (failures == 0)
        std::printf("all CAEFireAudioEntity tests passed\n");
    return failures == 0 ? 0 : 1;
}
