// Host tests for CAEDoorAudioEntity. Weak stubs for symbols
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
#include "../source/game/Audio/AEDoorAudioEntity.h"
#include "../source/game/Audio/AESoundManager.h"
#include "../source/game/Core/Placeable.h"
#include "../source/game/Core/Timer.h"

// Minimal CPhysical, as in AEDoorAudioEntity.cpp (only the
// CPlaceable base is touched).
class CPhysical : public CPlaceable {};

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
};
static InitCall initCalls[32];
static int initCount = 0;
static int requestCount = 0;
static CAESound requestedPool[32];
static int cancelCount = 0;
static CAEAudioEntity* cancelledEntity = nullptr;
static int cancelledClearOwner = -1;
static int areCount = 0;
static int16 areEvents[32];
static bool playing[256];
static int stopAndForgetCount = 0;
static CAESound* stoppedAndForgotten = nullptr;
static int setEnvCount = 0;
static uint16 setEnvBit[32];
static uint16 setEnvOn[32];
static int soundDtorCount = 0;
static bool bankLoaded = true;
static int isBankCalls[16][2];
static int isBankCount = 0;
static int loadBankCalls[16][2];
static int loadBankCount = 0;
static int8 eventVolumes[256];

// --- weak stubs: already reversed ------------------------------
// CAESound (AESound.cpp), CAEAudioHardware (AEAudioHardware.cpp),
// CAESoundManager (AESoundManager.cpp), CTimer (Timer.cpp),
// CMatrix (Maths/Matrix.cpp).
asm(".weak AEAudioHardware\n.data\nAEAudioHardware:\n.zero 8192\n"
    ".text");
asm(".weak AESoundManager\n.data\nAESoundManager:\n.zero 65536\n"
    ".text");

__attribute__((weak)) uint32 CTimer::m_snTimeInMilliseconds = 0;
__attribute__((weak)) CMatrix::~CMatrix() {}

__attribute__((weak)) void CAESound::Initialise(
    int16 bankSlot, int16 sound, CAEAudioEntity* audioEntity,
    CVector position, float volume, float rollOff, float frequency,
    float doppler, uint8 frameDelay, uint16 environment,
    float frequencyVariance, int16 playTime) {
    if (initCount < 32)
        initCalls[initCount] = {bankSlot, sound, playTime, audioEntity,
                                position, volume, rollOff, frequency,
                                doppler, frequencyVariance, frameDelay,
                                environment};
    ++initCount;
    m_BankSlotID = bankSlot;
    m_SoundID = sound;
    m_pAudioEntity = audioEntity;
    m_AudioEvent = -1; // as the real Initialise does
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
__attribute__((weak)) void CAESound::SetIndividualEnvironment(
    uint16 environment, uint16 on) {
    if (setEnvCount < 32) {
        setEnvBit[setEnvCount] = environment;
        setEnvOn[setEnvCount] = on;
    }
    ++setEnvCount;
    if (on)
        m_Environment = static_cast<uint16>(m_Environment | environment);
    else
        m_Environment =
            static_cast<uint16>(m_Environment & ~environment);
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
    CAESound* result = &requestedPool[requestCount % 32];
    std::memcpy(static_cast<void*>(result),
                static_cast<const void*>(sound), sizeof(CAESound));
    ++requestCount;
    return result;
}
__attribute__((weak)) int16
CAESoundManager::AreSoundsOfThisEventPlayingForThisEntity(
    int16 event, CAEAudioEntity*) {
    if (areCount < 32)
        areEvents[areCount] = event;
    ++areCount;
    return playing[event & 0xff] ? 1 : 0;
}
__attribute__((weak)) void
CAESoundManager::CancelSoundsOwnedByAudioEntity(
    CAEAudioEntity* audioEntity, uint8 clearOwner) {
    ++cancelCount;
    cancelledEntity = audioEntity;
    cancelledClearOwner = clearOwner;
}

// --- strong stubs: not reversed yet -----------------------------
// Base CAEAudioEntity: strong inert definitions.
void CAEAudioEntity::UpdateParameters(CAESound*, int16) {}
CAEAudioEntity::~CAEAudioEntity() {}
int8* CAEAudioEntity::m_pAudioEventVolumes = eventVolumes;

// --- fixtures ----------------------------------------------------
alignas(16) static uint8 entityBuffer[sizeof(CAEDoorAudioEntity)];
static CAEDoorAudioEntity* ent = nullptr;

static void ResetCounters() {
    initCount = requestCount = cancelCount = areCount =
        stopAndForgetCount = setEnvCount = isBankCount =
        loadBankCount = 0;
    bankLoaded = true;
    std::memset(playing, 0, sizeof(playing));
    cancelledEntity = nullptr;
    cancelledClearOwner = -1;
    stoppedAndForgotten = nullptr;
}

static void ResetAll() {
    std::memset(entityBuffer, 0, sizeof(entityBuffer));
    ent = new (entityBuffer) CAEDoorAudioEntity();
    std::memset(eventVolumes, 0, sizeof(eventVolumes));
    eventVolumes[159] = -10;
    eventVolumes[160] = -11;
    eventVolumes[161] = -12;
    eventVolumes[162] = -13;
    eventVolumes[163] = -14;
    CTimer::m_snTimeInMilliseconds = 100000;
    ResetCounters();
}

int main() {
    // Ctor zeroes both times and the turn speed and clears the
    // scratch physical entity; m_pGameEntity stays uninitialised
    // (quirk, not asserted: reading it would be UB).
    std::memset(entityBuffer, 0xAA, sizeof(entityBuffer));
    ent = new (entityBuffer) CAEDoorAudioEntity();
    CHECK(ent->m_nLastGarageDoorEventTimeMs == 0);
    CHECK(ent->m_nLastEntryExitDoorEventTimeMs == 0);
    CHECK_NEAR(ent->m_fDoorTurnSpeedLastFrame, 0.0f);
    CHECK(ent->ScratchSound.m_pPhysicalEntity == nullptr);
    ent->~CAEDoorAudioEntity();

    ResetAll();
    // StaticInitialise loads bank 51 into slot 31.
    CAEDoorAudioEntity::StaticInitialise();
    CHECK(loadBankCount == 1 && loadBankCalls[0][0] == 51 &&
          loadBankCalls[0][1] == 31);

    // Reset zeroes both times, cancels owned sounds with
    // clearOwner=1, leaves the turn speed (quirk).
    ent->m_nLastGarageDoorEventTimeMs = 123;
    ent->m_nLastEntryExitDoorEventTimeMs = 456;
    ent->m_fDoorTurnSpeedLastFrame = 2.5f;
    ent->Reset();
    CHECK(ent->m_nLastGarageDoorEventTimeMs == 0);
    CHECK(ent->m_nLastEntryExitDoorEventTimeMs == 0);
    CHECK_NEAR(ent->m_fDoorTurnSpeedLastFrame, 2.5f);
    CHECK(cancelCount == 1 && cancelledEntity == ent &&
          cancelledClearOwner == 1);

    // Events outside 159..162 are ignored and do not stamp.
    ResetAll();
    CVector pos(1.0f, 2.0f, 3.0f);
    ent->AddAudioEvent(158, pos, 5.0f, 1.5f);
    ent->AddAudioEvent(163, pos, 5.0f, 1.5f);
    CHECK(initCount == 0 && areCount == 0);
    CHECK(ent->m_nLastGarageDoorEventTimeMs == 0);

    // 159 long after the last event: cancel, sound 2 at 0.79,
    // then sound 0 at the caller's volume/frequency; stamps now.
    ent->AddAudioEvent(159, pos, 5.0f, 1.5f);
    CHECK(cancelCount == 1 && cancelledClearOwner == 1);
    CHECK(initCount == 2 && requestCount == 2);
    CHECK(initCalls[0].bankSlot == 31 && initCalls[0].soundId == 2);
    CHECK(initCalls[0].entity == ent);
    CHECK_NEAR(initCalls[0].volume, -5.0f); // -10 + 5
    CHECK_NEAR(initCalls[0].rollOff, 2.0f);
    CHECK_NEAR(initCalls[0].frequency, 0.79f);
    CHECK_NEAR(initCalls[0].doppler, 1.0f);
    CHECK(initCalls[0].frameDelay == 0 &&
          initCalls[0].environment == 4 && initCalls[0].playTime == 0);
    CHECK_NEAR(initCalls[0].position.x, 1.0f);
    CHECK_NEAR(initCalls[0].position.z, 3.0f);
    CHECK(requestedPool[0].m_AudioEvent == 159);
    CHECK(requestedPool[0].m_pPhysicalEntity == nullptr);
    CHECK(setEnvCount == 2 && setEnvBit[0] == 1 && setEnvOn[0] == 0);
    CHECK(initCalls[1].soundId == 0);
    CHECK_NEAR(initCalls[1].volume, -5.0f);
    CHECK_NEAR(initCalls[1].frequency, 1.5f);
    CHECK(requestedPool[1].m_AudioEvent == 159);
    CHECK(ent->m_nLastGarageDoorEventTimeMs == 100000);
    CHECK(isBankCount == 2 && isBankCalls[0][0] == 51 &&
          isBankCalls[0][1] == 31);

    // 159 within 300 ms: no start sound, but still cancels,
    // plays the loop and re-stamps. At exactly +300 also no
    // start sound (strictly greater).
    ResetCounters();
    CTimer::m_snTimeInMilliseconds = 100300;
    ent->AddAudioEvent(159, pos, 0.0f, 1.0f);
    CHECK(initCount == 1 && initCalls[0].soundId == 0);
    CHECK(cancelCount == 1);
    CHECK(ent->m_nLastGarageDoorEventTimeMs == 100300);
    ResetCounters();
    CTimer::m_snTimeInMilliseconds = 100601;
    ent->AddAudioEvent(159, pos, 0.0f, 1.0f);
    CHECK(initCount == 2 && initCalls[0].soundId == 2);

    // 159 already playing: refused, no cancel, still stamps
    // (quirk).
    ResetCounters();
    playing[159] = true;
    CTimer::m_snTimeInMilliseconds = 200000;
    ent->AddAudioEvent(159, pos, 0.0f, 1.0f);
    CHECK(initCount == 0 && cancelCount == 0);
    CHECK(ent->m_nLastGarageDoorEventTimeMs == 200000);

    // 161: like 159 but no cancel (quirk) and start frequency
    // 1.0.
    ResetAll();
    ent->AddAudioEvent(161, pos, 2.0f, 0.5f);
    CHECK(cancelCount == 0);
    CHECK(initCount == 2);
    CHECK(initCalls[0].soundId == 2);
    CHECK_NEAR(initCalls[0].volume, -10.0f); // -12 + 2
    CHECK_NEAR(initCalls[0].frequency, 1.0f);
    CHECK(initCalls[1].soundId == 0);
    CHECK_NEAR(initCalls[1].frequency, 0.5f);
    CHECK(requestedPool[1].m_AudioEvent == 161);

    // 160 needs 159 playing and 160 not: cancel + sound 2 at
    // 1.0, volume from event 160.
    ResetCounters();
    ent->AddAudioEvent(160, pos, 1.0f, 9.0f);
    CHECK(initCount == 0 && cancelCount == 0); // 159 not playing
    CHECK(areCount == 2 && areEvents[0] == 160 && areEvents[1] == 159);
    ResetCounters();
    playing[159] = true;
    ent->AddAudioEvent(160, pos, 1.0f, 9.0f);
    CHECK(cancelCount == 1 && initCount == 1);
    CHECK(initCalls[0].soundId == 2);
    CHECK_NEAR(initCalls[0].volume, -10.0f); // -11 + 1
    CHECK_NEAR(initCalls[0].frequency, 1.0f);
    CHECK(requestedPool[0].m_AudioEvent == 160);
    // 160 already playing: refused before checking 159.
    ResetCounters();
    playing[160] = true;
    playing[159] = true;
    ent->AddAudioEvent(160, pos, 1.0f, 9.0f);
    CHECK(initCount == 0 && areCount == 1);

    // 162 needs 161 playing: sound 2 at 0.79.
    ResetCounters();
    playing[161] = true;
    ent->AddAudioEvent(162, pos, 3.0f, 9.0f);
    CHECK(cancelCount == 1 && initCount == 1);
    CHECK_NEAR(initCalls[0].volume, -10.0f); // -13 + 3
    CHECK_NEAR(initCalls[0].frequency, 0.79f);
    CHECK(requestedPool[0].m_AudioEvent == 162);

    // Bank not loaded: load requested, nothing plays (per
    // PlayDoorSound call, so 159 asks twice).
    ResetAll();
    bankLoaded = false;
    ent->AddAudioEvent(159, pos, 0.0f, 1.0f);
    CHECK(initCount == 0 && requestCount == 0);
    CHECK(loadBankCount == 2 && loadBankCalls[0][0] == 51 &&
          loadBankCalls[0][1] == 31);
    CHECK(ent->m_nLastGarageDoorEventTimeMs == 100000);

    // Sentinel positions (-1000s / zeroes) become (0,1,0) with
    // the front-end bit set; a mixed position is untouched.
    ResetAll();
    CVector sentinel(-1000.0f, -1000.0f, -1000.0f);
    ent->AddAudioEvent(161, sentinel, 0.0f, 1.0f);
    CHECK_NEAR(initCalls[0].position.x, 0.0f);
    CHECK_NEAR(initCalls[0].position.y, 1.0f);
    CHECK_NEAR(initCalls[0].position.z, 0.0f);
    CHECK(setEnvOn[0] == 1 && (requestedPool[0].m_Environment & 1));
    ResetCounters();
    ent->m_nLastGarageDoorEventTimeMs = 0;
    CVector zero(0.0f, 0.0f, 0.0f);
    ent->AddAudioEvent(161, zero, 0.0f, 1.0f);
    CHECK_NEAR(initCalls[0].position.y, 1.0f);
    CHECK(setEnvOn[0] == 1);
    ResetCounters();
    ent->m_nLastGarageDoorEventTimeMs = 0;
    CVector mixed(-1000.0f, 0.0f, 0.0f);
    ent->AddAudioEvent(161, mixed, 0.0f, 1.0f);
    CHECK_NEAR(initCalls[0].position.x, -1000.0f);
    CHECK_NEAR(initCalls[0].position.y, 0.0f);
    CHECK(setEnvOn[0] == 0);

    // Entry/exit 163 via CPhysical, simple-transform position.
    ResetAll();
    alignas(16) static uint8 physicalBuffer[sizeof(CPhysical)];
    std::memset(physicalBuffer, 0, sizeof(physicalBuffer));
    CPhysical* physical =
        reinterpret_cast<CPhysical*>(physicalBuffer);
    physical->m_transform.m_translate = CVector(7.0f, 8.0f, 9.0f);
    physical->m_pMat = nullptr;
    ent->AddAudioEvent(162, physical); // wrong event: ignored
    CHECK(initCount == 0 && areCount == 0);
    ent->AddAudioEvent(163, physical);
    CHECK(initCount == 1 && initCalls[0].soundId == 1);
    CHECK_NEAR(initCalls[0].volume, -14.0f);
    CHECK_NEAR(initCalls[0].frequency, 1.0f);
    CHECK_NEAR(initCalls[0].position.x, 7.0f);
    CHECK_NEAR(initCalls[0].position.z, 9.0f);
    CHECK(requestedPool[0].m_AudioEvent == 163);
    CHECK(ent->m_nLastEntryExitDoorEventTimeMs == 100000);
    CHECK(ent->m_nLastGarageDoorEventTimeMs == 0);

    // Within 4000 ms refused without stamping; at +4001 plays,
    // now from the matrix translation.
    ResetCounters();
    CTimer::m_snTimeInMilliseconds = 104000;
    ent->AddAudioEvent(163, physical);
    CHECK(initCount == 0);
    CHECK(ent->m_nLastEntryExitDoorEventTimeMs == 100000);
    CMatrix matrix;
    matrix.tx = 10.0f;
    matrix.ty = 20.0f;
    matrix.tz = 30.0f;
    physical->m_pMat = &matrix;
    CTimer::m_snTimeInMilliseconds = 104001;
    ent->AddAudioEvent(163, physical);
    CHECK(initCount == 1);
    CHECK_NEAR(initCalls[0].position.x, 10.0f);
    CHECK_NEAR(initCalls[0].position.y, 20.0f);
    CHECK_NEAR(initCalls[0].position.z, 30.0f);
    CHECK(ent->m_nLastEntryExitDoorEventTimeMs == 104001);
    // Already playing: refused, no stamp.
    ResetCounters();
    playing[163] = true;
    CTimer::m_snTimeInMilliseconds = 200000;
    ent->AddAudioEvent(163, physical);
    CHECK(initCount == 0);
    CHECK(ent->m_nLastEntryExitDoorEventTimeMs == 104001);

    // UpdateParameters: non-loop events and playPosition < 1
    // are ignored.
    ResetAll();
    CAESound sound;
    sound.m_AudioEvent = 160;
    sound.m_Position = CVector(4.0f, 5.0f, 6.0f);
    ent->UpdateParameters(&sound, 1);
    sound.m_AudioEvent = 159;
    ent->UpdateParameters(&sound, 0);
    ent->UpdateParameters(&sound, -1);
    CHECK(areCount == 0 && stopAndForgetCount == 0 && initCount == 0);

    // Within 10000 ms: survives while 160 is not playing, is
    // stopped once it is; no stamp either way.
    ent->m_nLastGarageDoorEventTimeMs = 100000;
    ent->UpdateParameters(&sound, 1);
    CHECK(stopAndForgetCount == 0 && initCount == 0);
    CHECK(areCount == 1 && areEvents[0] == 160);
    playing[160] = true;
    ent->UpdateParameters(&sound, 1);
    CHECK(stopAndForgetCount == 1 && stoppedAndForgotten == &sound);
    CHECK(ent->m_nLastGarageDoorEventTimeMs == 100000);

    // After 10000 ms with the loop still playing and no stopped
    // sound: cancel, play 160 sound 2 at the loop's position,
    // stamp, stop the loop.
    ResetCounters();
    playing[159] = true;
    CTimer::m_snTimeInMilliseconds = 110001;
    ent->UpdateParameters(&sound, 1);
    CHECK(cancelCount == 1 && initCount == 1);
    CHECK(initCalls[0].soundId == 2);
    CHECK_NEAR(initCalls[0].volume, -11.0f);
    CHECK_NEAR(initCalls[0].frequency, 1.0f);
    CHECK_NEAR(initCalls[0].position.x, 4.0f);
    CHECK(requestedPool[0].m_AudioEvent == 160);
    CHECK(ent->m_nLastGarageDoorEventTimeMs == 110001);
    CHECK(stopAndForgetCount == 1);

    // After 10000 ms but the loop no longer registered: just
    // stamp and stop. Same when 160 already plays (160 checked
    // first, 159 never queried).
    ResetCounters();
    ent->m_nLastGarageDoorEventTimeMs = 100000;
    ent->UpdateParameters(&sound, 1);
    CHECK(initCount == 0 && cancelCount == 0);
    CHECK(ent->m_nLastGarageDoorEventTimeMs == 110001);
    CHECK(stopAndForgetCount == 1);
    ResetCounters();
    ent->m_nLastGarageDoorEventTimeMs = 100000;
    playing[160] = true;
    playing[159] = true;
    ent->UpdateParameters(&sound, 1);
    CHECK(initCount == 0 && areCount == 1 && areEvents[0] == 160);
    CHECK(stopAndForgetCount == 1);

    // 161 loop: late path plays 162 at 0.79.
    ResetCounters();
    ent->m_nLastGarageDoorEventTimeMs = 100000;
    playing[161] = true;
    sound.m_AudioEvent = 161;
    ent->UpdateParameters(&sound, 1);
    CHECK(initCount == 1 && requestedPool[0].m_AudioEvent == 162);
    CHECK_NEAR(initCalls[0].frequency, 0.79f);
    CHECK_NEAR(initCalls[0].volume, -13.0f);
    CHECK(stopAndForgetCount == 1);

    // Unsigned wrap: last stamp near 2^32, deadline wraps to
    // 44; now=10 is still before it, so 159 gets no start
    // sound.
    ResetAll();
    ent->m_nLastGarageDoorEventTimeMs = 0xFFFFFF00u;
    CTimer::m_snTimeInMilliseconds = 10;
    ent->AddAudioEvent(159, pos, 0.0f, 1.0f);
    CHECK(initCount == 1 && initCalls[0].soundId == 0);
    CHECK(ent->m_nLastGarageDoorEventTimeMs == 10);

    ent->~CAEDoorAudioEntity();
    if (failures == 0)
        std::printf("all CAEDoorAudioEntity tests passed\n");
    return failures == 0 ? 0 : 1;
}
