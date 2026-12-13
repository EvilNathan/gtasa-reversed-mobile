// Host tests for CAEScriptAudioEntity. Weak stubs for symbols
// already reversed elsewhere come first; strong stubs for the
// rest follow. No libc/libm/std::/new/delete or vtable/typeinfo
// stubs for this class (base typeinfo comes from defining its
// virtual below).
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "../source/game/Audio/AEScriptAudioEntity.h"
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
    int16 bankSlot, soundId;
    CAEAudioEntity* entity;
    CVector position;
    float volume, rollOff, frequency, doppler;
    CAESound* self;
};
static InitCall initCalls[64];
static int initCount = 0;
static int envCalls[64][2];
static int envCount = 0;
static int requestCount = 0;
static CAESound requestedPool[64];
static int stopForgetCount = 0;
static int setPositionCount = 0;
static CVector lastSetPosition;
static int registerCount = 0;
static int soundDtorCount = 0;
static bool bankLoaded = true;
static int failBank = -1;
static int loadBankCount = 0, loadSoundCount = 0;
static int loadingStatus = 1, bankLoadingStatus = 1;
static int arePlayingResult = 0, arePlayingPhysResult = 0;
static int areInSlotResult = 0;
static int cancelSlotCalls[16][2];
static int cancelSlotCount = 0;
static int cancelEventCalls[16];
static int cancelEventCount = 0;
static int cancelEventPhysCalls[16];
static int cancelEventPhysCount = 0;
static int ambiencePlay[16];
static int ambiencePlayCount = 0, ambienceStopCount = 0;
static int frontendCalls[16][1];
static float frontendFreq[16];
static int frontendCount = 0;
static int weaponCalls[8][2];
static int weaponCount = 0;
static int splashPhysCount = 0, splashVecCount = 0;
static int heliDisableCount = 0, heliEnableCount = 0;
static int doorCalls = 0, explosionCalls = 0;
static void* lastDoorThis = nullptr;
static void* lastExplosionThis = nullptr;
static int32 lastDoorEvent = 0, lastExplosionEvent = 0;
static float lastDoorFreq = 0;
static int pedCalls = 0;
static void* lastPedThis = nullptr;
static uint8 bloodResult = 1;
static int32 randomResult = -1; // -1: return min
static uint8 getBankResult = 1;
static int32 getBankBank = 77, getBankSound = 9;

static void ResetCounts() {
    initCount = envCount = requestCount = stopForgetCount = 0;
    setPositionCount = registerCount = soundDtorCount = 0;
    loadBankCount = loadSoundCount = 0;
    cancelSlotCount = cancelEventCount = cancelEventPhysCount = 0;
    ambiencePlayCount = ambienceStopCount = frontendCount = 0;
    weaponCount = splashPhysCount = splashVecCount = 0;
    heliDisableCount = heliEnableCount = 0;
    doorCalls = explosionCalls = pedCalls = 0;
    bankLoaded = true;
    failBank = -1;
    arePlayingResult = arePlayingPhysResult = areInSlotResult = 0;
    loadingStatus = bankLoadingStatus = 1;
    bloodResult = 1;
    randomResult = -1;
    getBankResult = 1;
    getBankBank = 77;
    getBankSound = 9;
}

// --- weak stubs: already reversed ------------------------------
// CAESound (AESound.cpp), CAEAudioHardware, CAudioEngine
// reports, CAEVehicleAudioEntity helicoptor toggles, CTimer.
asm(".weak AEAudioHardware\n.data\nAEAudioHardware:\n.zero 8192\n"
    ".weak AudioEngine\nAudioEngine:\n.zero 8192\n.text");

__attribute__((weak)) void CAESound::Initialise(
    int16 bankSlot, int16 sound, CAEAudioEntity* audioEntity,
    CVector position, float volume, float rollOff, float frequency,
    float doppler, uint8, uint16, float, int16) {
    initCalls[initCount++] = {bankSlot, sound, audioEntity, position,
                              volume, rollOff, frequency, doppler,
                              this};
    m_BankSlotID = bankSlot;
    m_SoundID = sound;
    m_pAudioEntity = audioEntity;
    m_Position = position;
    m_EmittedVolume = volume;
}
__attribute__((weak)) CAESound::~CAESound() { ++soundDtorCount; }
__attribute__((weak)) void CAESound::SetPosition(CVector position) {
    ++setPositionCount;
    lastSetPosition = position;
    m_Position = position;
}
__attribute__((weak)) void CAESound::StopSoundAndForget() {
    ++stopForgetCount;
}
__attribute__((weak)) void CAESound::SetIndividualEnvironment(
    uint16 environment, uint16 on) {
    envCalls[envCount][0] = environment;
    envCalls[envCount][1] = on;
    ++envCount;
}
__attribute__((weak)) void CAESound::RegisterWithPhysicalEntity(
    CEntity*) {
    ++registerCount;
}

class CAEAudioHardware {
public:
    uint8 IsSoundBankLoaded(uint16 bank, int16 slot);
    void LoadSoundBank(uint16 bank, int16 slot);
    void LoadSound(uint16 bank, uint16 sound, int16 slot);
    uint8 GetSoundLoadingStatus(uint16 bank, uint16 sound,
                                int16 slot);
    uint8 GetSoundBankLoadingStatus(uint16 bank, int16 slot);
};
__attribute__((weak)) uint8 CAEAudioHardware::IsSoundBankLoaded(
    uint16 bank, int16) {
    return bankLoaded && static_cast<int>(bank) != failBank;
}
__attribute__((weak)) void CAEAudioHardware::LoadSoundBank(uint16,
                                                           int16) {
    ++loadBankCount;
}
__attribute__((weak)) void CAEAudioHardware::LoadSound(uint16, uint16,
                                                       int16) {
    ++loadSoundCount;
}
__attribute__((weak)) uint8 CAEAudioHardware::GetSoundLoadingStatus(
    uint16, uint16, int16) {
    return static_cast<uint8>(loadingStatus);
}
__attribute__((weak)) uint8
CAEAudioHardware::GetSoundBankLoadingStatus(uint16, int16) {
    return static_cast<uint8>(bankLoadingStatus);
}

enum eWeaponType : int32;
class CAudioEngine {
public:
    void ReportFrontendAudioEvent(int32 event, float a, float b);
    void ReportWeaponEvent(int32 event, eWeaponType weapon,
                           CPhysical* physical);
    void ReportWaterSplash(CPhysical* physical, float volume,
                           uint8 a);
    void ReportWaterSplash(CVector position, float volume);
};
__attribute__((weak)) void CAudioEngine::ReportFrontendAudioEvent(
    int32 event, float, float b) {
    frontendCalls[frontendCount][0] = event;
    frontendFreq[frontendCount] = b;
    ++frontendCount;
}
__attribute__((weak)) void CAudioEngine::ReportWeaponEvent(
    int32 event, eWeaponType weapon, CPhysical*) {
    weaponCalls[weaponCount][0] = event;
    weaponCalls[weaponCount][1] = weapon;
    ++weaponCount;
}
__attribute__((weak)) void CAudioEngine::ReportWaterSplash(
    CPhysical*, float, uint8) {
    ++splashPhysCount;
}
__attribute__((weak)) void CAudioEngine::ReportWaterSplash(CVector,
                                                           float) {
    ++splashVecCount;
}

__attribute__((weak)) void
CAEVehicleAudioEntity::DisableHelicoptors() {
    ++heliDisableCount;
}
__attribute__((weak)) void CAEVehicleAudioEntity::EnableHelicoptors() {
    ++heliEnableCount;
}

__attribute__((weak)) uint32 CTimer::m_snTimeInMilliseconds = 0;

// --- strong stubs: not reversed yet ----------------------------
asm(".globl AESoundManager\n.globl AEAmbienceTrackManager\n.data\nAESoundManager:\n.zero 8192\n"
    "AEAmbienceTrackManager:\n.zero 8192\n.text");

class CAESoundManager {
public:
    CAESound* RequestNewSound(CAESound* sound);
    int16 AreSoundsOfThisEventPlayingForThisEntity(
        int16 event, CAEAudioEntity* entity);
    int16 AreSoundsOfThisEventPlayingForThisEntityAndPhysical(
        int16 event, CAEAudioEntity* entity, CPhysical* physical);
    int16 AreSoundsPlayingInBankSlot(int16 slot);
    void CancelSoundsInBankSlot(int16 slot, uint8 a);
    void CancelSoundsOfThisEventPlayingForThisEntity(
        int16 event, CAEAudioEntity* entity);
    void CancelSoundsOfThisEventPlayingForThisEntityAndPhysical(
        int16 event, CAEAudioEntity* entity, CPhysical* physical);
};
CAESound* CAESoundManager::RequestNewSound(CAESound*) {
    return &requestedPool[requestCount++];
}
int16 CAESoundManager::AreSoundsOfThisEventPlayingForThisEntity(
    int16, CAEAudioEntity*) {
    return static_cast<int16>(arePlayingResult);
}
int16 CAESoundManager::
    AreSoundsOfThisEventPlayingForThisEntityAndPhysical(
        int16, CAEAudioEntity*, CPhysical*) {
    return static_cast<int16>(arePlayingPhysResult);
}
int16 CAESoundManager::AreSoundsPlayingInBankSlot(int16) {
    return static_cast<int16>(areInSlotResult);
}
void CAESoundManager::CancelSoundsInBankSlot(int16 slot, uint8 a) {
    cancelSlotCalls[cancelSlotCount][0] = slot;
    cancelSlotCalls[cancelSlotCount][1] = a;
    ++cancelSlotCount;
}
void CAESoundManager::CancelSoundsOfThisEventPlayingForThisEntity(
    int16 event, CAEAudioEntity*) {
    cancelEventCalls[cancelEventCount++] = event;
}
void CAESoundManager::
    CancelSoundsOfThisEventPlayingForThisEntityAndPhysical(
        int16 event, CAEAudioEntity*, CPhysical*) {
    cancelEventPhysCalls[cancelEventPhysCount++] = event;
}

class CAEAudioUtility {
public:
    static int32 GetRandomNumberInRange(int32 min, int32 max);
    static uint8 GetBankAndSoundFromScriptSlotAudioEvent(
        int32* event, int32* bank, int32* sound, int32 slot);
};
int32 CAEAudioUtility::GetRandomNumberInRange(int32 min, int32) {
    return randomResult >= 0 ? randomResult : min;
}
uint8 CAEAudioUtility::GetBankAndSoundFromScriptSlotAudioEvent(
    int32*, int32* bank, int32* sound, int32) {
    *bank = getBankBank;
    *sound = getBankSound;
    return getBankResult;
}

class CAEAmbienceTrackManager {
public:
    void PlaySpecialMissionAmbienceTrack(int32 track);
    void StopSpecialMissionAmbienceTrack();
};
void CAEAmbienceTrackManager::PlaySpecialMissionAmbienceTrack(
    int32 track) {
    ambiencePlay[ambiencePlayCount++] = track;
}
void CAEAmbienceTrackManager::StopSpecialMissionAmbienceTrack() {
    ++ambienceStopCount;
}

class CLocalisation {
public:
    static uint8 Blood();
};
uint8 CLocalisation::Blood() { return bloodResult; }

class CAEPedAudioEntity {
public:
    void AddAudioEvent(int32 event, float a, float b,
                       CPhysical* physical, uint8 c, int32 d,
                       uint32 e);
};
void CAEPedAudioEntity::AddAudioEvent(int32, float, float, CPhysical*,
                                      uint8, int32, uint32) {
    ++pedCalls;
    lastPedThis = this;
}

void CAEDoorAudioEntity::AddAudioEvent(int32 event, CVector&, float,
                                       float b) {
    ++doorCalls;
    lastDoorThis = this;
    lastDoorEvent = event;
    lastDoorFreq = b;
}
void CAEExplosionAudioEntity::AddAudioEvent(int32 event, CVector&,
                                            float) {
    ++explosionCalls;
    lastExplosionThis = this;
    lastExplosionEvent = event;
}

// Base class (not reversed yet): defining its virtual + dtor
// gives the base vtable/typeinfo.
void CAEAudioEntity::UpdateParameters(CAESound*, int16) {}
CAEAudioEntity::~CAEAudioEntity() {}
static int8 volumes[0x600];
int8* CAEAudioEntity::m_pAudioEventVolumes = volumes;

// Fake physical: matrix ptr at +0x18, inline position at +0x08.
struct FakePhysical {
    uint8 bytes[0x400];
    FakePhysical() { std::memset(bytes, 0, sizeof(bytes)); }
    CPhysical* get() {
        return reinterpret_cast<CPhysical*>(bytes);
    }
    void SetInlinePos(float x, float y, float z) {
        At<CVector>(bytes, 0x08) = CVector(x, y, z);
    }
};

int main() {
    volumes[0x68] = -10;
    volumes[0x3FB] = 5;
    volumes[0x100] = -128; // raw 0x80
    volumes[0x459] = 0;
    volumes[0x45E] = 0;

    CAEScriptAudioEntity e;
    FakePhysical phys;
    phys.SetInlinePos(10.0f, 20.0f, 30.0f);
    CVector pos(1.0f, 2.0f, 3.0f);
    CVector marker(-1000.0f, -1000.0f, -1000.0f);

    // Initialise / Reset / ClearMissionAudio
    e.Initialise();
    for (int i = 0; i < 4; ++i) {
        CHECK(e.m_MissionSlotSettings[i].AudioEvent == -1);
        CHECK(e.m_MissionSlotSettings[i].BankID == -1);
        CHECK(e.m_MissionSlotSettings[i].SoundID == -1);
        CHECK(e.m_MissionSlotSettings[i].vAudioPosition.x ==
              -1000.0f);
        CHECK(e.m_MissionSlotSettings[i].pSound == nullptr);
    }
    e.m_MissionSlotSettings[1].AudioEvent = 42;
    e.m_bInACrane = 1;
    ResetCounts();
    e.Reset();
    CHECK(cancelSlotCount == 4);
    CHECK(cancelSlotCalls[0][0] == 0x1A &&
          cancelSlotCalls[3][0] == 0x1D);
    CHECK(e.m_bInACrane == 0 && e.m_pCrane == nullptr);
    CHECK_NEAR(e.m_fMissionSoundEnvelopePhase, 2.0f);
    CHECK(e.m_MissionSlotSettings[1].AudioEvent == 42); // quirk
    ResetCounts();
    e.ClearMissionAudio(4); // out of range: nothing
    CHECK(cancelSlotCount == 0);
    e.ClearMissionAudio(2);
    CHECK(cancelSlotCount == 1 && cancelSlotCalls[0][0] == 0x1C);

    // Service: crane loop restart
    ResetCounts();
    e.Service(); // no crane
    CHECK(initCount == 0);
    e.m_pCrane = phys.get();
    e.Service();
    CHECK(initCount == 1 && initCalls[0].bankSlot == 0x28 &&
          initCalls[0].soundId == 0);
    CHECK_NEAR(initCalls[0].volume, 5.0f);
    CHECK_NEAR(initCalls[0].position.x, 10.0f); // physical pos
    CHECK(registerCount == 1);
    CHECK(e.ScratchSound.m_AudioEvent == 0x3FB);
    CHECK(e.ScratchSound.m_Environment == 0x26);
    ResetCounts();
    arePlayingResult = 1;
    e.Service();
    CHECK(initCount == 0);
    e.m_pCrane = nullptr;

    // PlayResidentSoundEvent: front-end marker + bank gate
    ResetCounts();
    e.PlayResidentSoundEvent(2, 0x27, 0x13, 0x403, marker, nullptr,
                            1.0f, 1.0f, 0x46, 1.0f);
    CHECK(initCount == 1);
    CHECK_NEAR(initCalls[0].position.y, 1.0f);
    CHECK(envCount == 1 && envCalls[0][0] == 1 &&
          envCalls[0][1] == 1);
    CHECK(e.ScratchSound.m_nPlayTime == 0x46);
    ResetCounts();
    bankLoaded = false;
    e.PlayResidentSoundEvent(2, 0x27, 0x13, 0x403, pos, nullptr,
                            0.0f, 1.0f, 0, 1.0f);
    CHECK(initCount == 0);

    // PlayMissionBankSound: slot gate + (-1,0,0) marker
    ResetCounts();
    e.m_MissionSlotSettings[2].BankID = 55;
    e.m_MissionSlotSettings[3].BankID = 56;
    e.PlayMissionBankSound(0x401, pos, nullptr, 1, 1, 0, 0.0f, 2.0f,
                           1.0f);
    CHECK(initCount == 0); // slot 1 never plays
    CVector left(-1.0f, 0.0f, 0.0f);
    e.PlayMissionBankSound(0x48C, left, nullptr, 0, 3, 0, 0.0f,
                           2.0f, 1.0f);
    CHECK(initCount == 1 && initCalls[0].bankSlot == 0x1D);
    CHECK_NEAR(initCalls[0].position.x, -1.0f);
    CHECK(envCalls[0][1] == 1); // front-end
    CHECK(e.ScratchSound.m_Environment == 6);
    ResetCounts();
    arePlayingResult = 1;
    e.PlayMissionBankSound(0x401, pos, nullptr, 1, 3, 1, 0.0f, 2.0f,
                           1.0f);
    CHECK(initCount == 0); // checkPlaying gate

    // Preload / finished / loading status
    ResetCounts();
    e.Initialise();
    e.PreloadMissionAudio(0, 0x500);
    CHECK(loadSoundCount == 1);
    CHECK(e.m_MissionSlotSettings[0].BankID == 77);
    CHECK(e.m_MissionSlotSettings[0].AudioEvent == 0x500);
    CHECK(e.IsMissionAudioSampleFinished(0) == 1); // pSound null
    e.m_MissionSlotSettings[0].pSound = &requestedPool[0];
    CHECK(e.IsMissionAudioSampleFinished(0) == 0);
    CHECK(e.IsMissionAudioSampleFinished(9) == 1);
    areInSlotResult = 1;
    CHECK(e.IsMissionAudioSampleFinished(2) == 0);
    areInSlotResult = 0;
    CHECK(e.GetMissionAudioLoadingStatus(0) == 1);
    e.m_MissionSlotSettings[0].SoundID = -1;
    bankLoadingStatus = 0;
    CHECK(e.GetMissionAudioLoadingStatus(0) == 0);
    e.m_MissionSlotSettings[0].BankID = -1;
    CHECK(e.GetMissionAudioLoadingStatus(0) == 1);
    ResetCounts();
    e.PreloadMissionAudio(0, 0x501); // pSound set: refused
    CHECK(loadSoundCount == 0);
    getBankSound = -1;
    e.m_MissionSlotSettings[1].pSound = nullptr;
    e.PreloadMissionAudio(1, 0x502);
    CHECK(loadBankCount == 1); // whole bank when SoundID < 0

    // PlayLoadedMissionAudio
    ResetCounts();
    e.Initialise();
    auto& s0 = e.m_MissionSlotSettings[0];
    s0.BankID = 10;
    s0.SoundID = 3;
    s0.AudioEvent = 0x100; // raw volume byte 0x80
    e.PlayLoadedMissionAudio(0);
    CHECK(initCount == 1 && initCalls[0].bankSlot == 0x1A &&
          initCalls[0].soundId == 3);
    CHECK_NEAR(initCalls[0].volume, 6.0f); // slot<=1 special case
    CHECK(s0.pSound == &requestedPool[0]);
    CHECK(envCount == 4 && envCalls[1][0] == 0x100 &&
          envCalls[1][1] == 1);
    CHECK(soundDtorCount == 1);
    ResetCounts();
    auto& s3 = e.m_MissionSlotSettings[3];
    s3.BankID = 10;
    s3.SoundID = 3;
    s3.AudioEvent = 0xFFFF;
    e.PlayLoadedMissionAudio(3);
    CHECK_NEAR(initCalls[0].volume, -100.0f);
    CHECK(envCalls[1][1] == 0);
    ResetCounts();
    loadingStatus = 0;
    e.PlayLoadedMissionAudio(3);
    CHECK(initCount == 0);

    // Position accessors
    e.SetMissionAudioPosition(1, pos);
    CHECK(e.GetMissionAudioPosition(1)->x == 1.0f);
    CHECK(e.m_MissionSlotSettings[1].pAttachedPhysical == nullptr);
    e.AttachMissionAudioToPhysical(1, phys.get());
    CHECK(e.GetMissionAudioPosition(1)->x == 10.0f);
    e.m_MissionSlotSettings[1].pAttachedPhysical = nullptr;
    e.m_MissionSlotSettings[1].vAudioPosition = marker;
    CHECK(e.GetMissionAudioPosition(1) == nullptr);
    e.m_MissionSlotSettings[1].AudioEvent = 123;
    CHECK(e.GetMissionAudioEvent(1) == 123);

    // UpdateParameters: match handling
    ResetCounts();
    CAESound snd;
    // CAESound ctor leaves m_pPhysicalEntity uninitialised
    // (original quirk); the crane-timeout branch forwards it to
    // PlayResidentSoundEvent, which dereferences non-null values.
    snd.m_pPhysicalEntity = nullptr;
    snd.m_AudioEvent = 0x401;
    e.m_MissionSlotSettings[2].pSound = &snd;
    e.m_MissionSlotSettings[2].pAttachedPhysical = phys.get();
    e.UpdateParameters(&snd, 5);
    CHECK(setPositionCount == 1);
    CHECK_NEAR(lastSetPosition.x, 10.0f);
    e.UpdateParameters(&snd, -1);
    CHECK(e.m_MissionSlotSettings[2].pSound == nullptr);
    e.UpdateParameters(nullptr, 0); // no crash


    // UpdateParameters runs its event switch once per
    // non-matching slot (original quirk); isolate one slot so
    // the switch runs exactly once.
    auto isolate = [&]() {
        for (auto& slot : e.m_MissionSlotSettings) {
            slot.pSound = &snd;
            slot.pAttachedPhysical = nullptr;
        }
        e.m_MissionSlotSettings[3].pSound = nullptr;
    };
    // UpdateParameters: crane envelope of the loop sound
    isolate();
    ResetCounts();
    e.m_fCraneVolume = -7.0f;
    e.m_fCraneFrequencyScaling = 0.5f;
    e.m_nLastMiniGameLoopTriggerTimeMs = 1000;
    CTimer::m_snTimeInMilliseconds = 1100;
    snd.m_AudioEvent = 0x68;
    e.UpdateParameters(&snd, 5);
    CHECK_NEAR(snd.m_EmittedVolume, -7.0f);
    CHECK_NEAR(snd.m_RelativeFrequency, 0.5f);
    CTimer::m_snTimeInMilliseconds = 2000; // past +300
    e.UpdateParameters(&snd, 5);
    CHECK(stopForgetCount == 1);
    CHECK(e.m_nLastMiniGameLoopTriggerTimeMs == 0);
    CHECK(initCount == 1 && initCalls[0].soundId == 2);
    CHECK_NEAR(initCalls[0].volume, volumes[0x3FD] - 12.0f);

    // UpdateParameters: mission envelope up/down
    ResetCounts();
    isolate();
    snd.m_AudioEvent = 0x45E;
    snd.m_EmittedVolume = -0.05f;
    e.m_fMissionSoundEnvelopePhase = 1.0f;
    e.UpdateParameters(&snd, 5);
    CHECK_NEAR(snd.m_EmittedVolume, 0.0f); // clamped at target
    e.m_fMissionSoundEnvelopePhase = 2.0f;
    snd.m_EmittedVolume = -17.95f;
    e.UpdateParameters(&snd, 5);
    CHECK_NEAR(snd.m_EmittedVolume, -18.0f); // clamped at floor
    e.UpdateParameters(&snd, 5);
    CHECK(stopForgetCount == 1); // at floor: stop

    // UpdateParameters: mini-game one-shot
    ResetCounts();
    isolate();
    snd.m_AudioEvent = 0x43E;
    snd.m_EmittedVolume = -50.0f;
    snd.m_RelativeFrequency = 0.5f;
    e.m_nLastMiniGameLoopTriggerTimeMs = 0;
    e.m_bMiniGameOneShotTriggered = 0;
    CTimer::m_snTimeInMilliseconds = 5000;
    randomResult = 2;
    e.UpdateParameters(&snd, 5);
    CHECK(stopForgetCount == 1);
    CHECK(initCount == 1 && initCalls[0].soundId == 2 &&
          initCalls[0].bankSlot == 0x1D);
    CHECK(e.m_bMiniGameOneShotTriggered == 1);

    // ProcessMissionAudioEvent: representative cases
    ResetCounts();
    e.ProcessMissionAudioEvent(0x427, pos, nullptr, 0.0f, 1.0f);
    CHECK(ambienceStopCount == 1);
    e.ProcessMissionAudioEvent(0x426, pos, nullptr, 0.0f, 1.0f);
    CHECK(ambiencePlayCount == 1 && ambiencePlay[0] == 0x99);
    e.ProcessMissionAudioEvent(0x43B, pos, nullptr, 0.0f, 1.0f);
    CHECK(frontendCount == 1 && frontendCalls[0][0] == 1);
    e.ProcessMissionAudioEvent(0x471, pos, nullptr, 0.0f, 1.0f);
    CHECK_NEAR(frontendFreq[1], 1.12f);
    e.ProcessMissionAudioEvent(0x3E8, pos, nullptr, 0.0f, 1.0f);
    e.ProcessMissionAudioEvent(0x3E9, pos, nullptr, 0.0f, 1.0f);
    CHECK(heliDisableCount == 1 && heliEnableCount == 1);
    e.ProcessMissionAudioEvent(0x40B, pos, phys.get(), 0.0f, 1.0f);
    CHECK(doorCalls == 1 && lastDoorEvent == 0x9F);
    CHECK(lastDoorThis ==
          static_cast<void*>(&e.m_DoorAudioEntity));
    e.ProcessMissionAudioEvent(0x487, pos, nullptr, 0.0f, 1.0f);
    CHECK(explosionCalls == 1 && lastExplosionEvent == 0x81);
    CHECK(lastExplosionThis ==
          static_cast<void*>(&e.m_ExplosionAudioEntity));
    e.ProcessMissionAudioEvent(0x123, pos, nullptr, 0.0f, 1.0f);
    CHECK(initCount == 0); // unhandled event: no-op

    // Crane enter / loop / leave
    ResetCounts();
    e.m_bInACrane = 0;
    e.ProcessMissionAudioEvent(0x68, pos, phys.get(), 1.0f, 0.9f);
    CHECK(initCount == 0); // not in a crane yet
    bankLoaded = false;
    e.ProcessMissionAudioEvent(0x3FB, pos, phys.get(), 0.0f, 1.0f);
    CHECK(loadBankCount == 1);
    CHECK(e.m_bInACrane == 1 && e.m_pCrane == phys.get());
    bankLoaded = true;
    CTimer::m_snTimeInMilliseconds = 777;
    e.ProcessMissionAudioEvent(0x68, pos, phys.get(), 1.0f, 0.9f);
    CHECK(initCount == 1 && initCalls[0].soundId == 1);
    CHECK_NEAR(e.m_fCraneVolume, -9.0f); // -10 + 1
    CHECK_NEAR(e.m_fCraneFrequencyScaling, 0.9f);
    CHECK(e.m_nLastMiniGameLoopTriggerTimeMs == 777);
    e.ProcessMissionAudioEvent(0x3FE, pos, phys.get(), 0.0f, 1.0f);
    CHECK(e.m_bInACrane == 0 && e.m_pCrane == nullptr);
    CHECK(cancelSlotCount == 1 && cancelSlotCalls[0][0] == 0x28 &&
          cancelSlotCalls[0][1] == 1);

    // Double-play + cancel-pair + stereo markers + mesh gate
    ResetCounts();
    e.m_MissionSlotSettings[2].BankID = 55;
    e.m_MissionSlotSettings[3].BankID = 56;
    e.ProcessMissionAudioEvent(0x439, pos, nullptr, 0.0f, 1.0f);
    CHECK(initCount == 2 && initCalls[0].soundId == 3 &&
          initCalls[1].soundId == 0);
    CHECK_NEAR(initCalls[0].rollOff, 3.0f);
    ResetCounts();
    e.ProcessMissionAudioEvent(0x440, pos, phys.get(), 0.0f, 1.0f);
    CHECK(cancelEventPhysCount == 1 &&
          cancelEventPhysCalls[0] == 0x441);
    CHECK(initCount == 1 && initCalls[0].soundId == 2);
    ResetCounts();
    e.ProcessMissionAudioEvent(0x48C, pos, nullptr, 0.0f, 1.0f);
    CHECK(initCount == 2);
    CHECK_NEAR(initCalls[0].position.x, -1.0f);
    CHECK_NEAR(initCalls[1].position.x, 1.0f);
    ResetCounts();
    e.m_nMeshGateTriggerCount = 0;
    e.ProcessMissionAudioEvent(0x44C, pos, nullptr, 0.0f, 1.0f);
    CHECK(initCalls[0].soundId == 0x46);
    CHECK(e.m_nMeshGateTriggerCount == 1);
    e.ProcessMissionAudioEvent(0x44C, pos, nullptr, 0.0f, 1.0f);
    CHECK(initCalls[1].soundId == 0x45);
    CHECK(e.m_nMeshGateTriggerCount == 0);

    // 0x404 bank fallback, 0x459 envelope phase, 0x4A5 ped hit
    ResetCounts();
    failBank = 0xF2;
    e.ProcessMissionAudioEvent(0x404, pos, nullptr, 0.0f, 1.0f);
    CHECK(initCount == 1 && initCalls[0].soundId == 3);
    ResetCounts();
    e.ProcessMissionAudioEvent(0x459, pos, nullptr, 0.0f, 1.0f);
    CHECK_NEAR(e.m_fMissionSoundEnvelopePhase, 1.0f);
    CHECK_NEAR(initCalls[0].volume, -18.0f);
    e.ProcessMissionAudioEvent(0x45A, pos, nullptr, 0.0f, 1.0f);
    CHECK_NEAR(e.m_fMissionSoundEnvelopePhase, 2.0f);
    ResetCounts();
    At<uint8>(phys.bytes, 0x5A) = 3;
    e.ProcessMissionAudioEvent(0x4A5, pos, phys.get(), 0.0f, 1.0f);
    CHECK(pedCalls == 1);
    CHECK(lastPedThis ==
          static_cast<void*>(phys.bytes + 0x198));
    At<uint8>(phys.bytes, 0x5A) = 1;
    e.ProcessMissionAudioEvent(0x4A5, pos, phys.get(), 0.0f, 1.0f);
    CHECK(pedCalls == 1);
    ResetCounts();
    e.ProcessMissionAudioEvent(0x478, pos, nullptr, 0.0f, 1.0f);
    CHECK(splashVecCount == 1);
    e.ProcessMissionAudioEvent(0x478, pos, phys.get(), 0.0f, 1.0f);
    CHECK(splashPhysCount == 1);
    e.ProcessMissionAudioEvent(0x485, pos, phys.get(), 0.0f, 1.0f);
    CHECK(weaponCount == 1 && weaponCalls[0][1] == 0x1F);

    // Report wrappers
    ResetCounts();
    e.ReportMissionAudioEvent(0x43B, pos);
    CHECK(frontendCount == 1);
    e.ReportMissionAudioEvent(0x485, phys.get(), 0.0f, 1.0f);
    CHECK(weaponCount == 1);
    e.AddAudioEvent(0x401); // empty

    if (failures == 0)
        std::printf("all CAEScriptAudioEntity tests passed\n");
    return failures ? 1 : 0;
}
