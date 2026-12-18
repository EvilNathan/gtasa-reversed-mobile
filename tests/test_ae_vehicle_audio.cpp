// Host tests for CAEVehicleAudioEntity. Externals not yet
// reversed are stubbed strong here only; symbols already
// reversed elsewhere are stubbed weak. No libc/std::/new/delete
// or vtable/typeinfo stubs: the base-class typeinfo comes from
// defining its (unreversed) virtual below.
#include <cmath>
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Audio/AEVehicleAudioEntity.h"
#include "../source/game/Audio/AudioEngine.h"
#include "../source/game/Core/Camera.h"
#include "../source/game/Core/Pad.h"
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

// --- global storage -------------------------------------------------
// The real globals, as raw storage (no ctor/dtor runs).
asm(".globl AEAudioHardware\n.data\nAEAudioHardware:\n"
    ".zero 8192\n.globl AESoundManager\nAESoundManager:\n"
    ".zero 65536\n.globl AudioEngine\nAudioEngine:\n"
    ".zero 8192\n.globl TheCamera\nTheCamera:\n"
    ".zero 8192\n.globl g_surfaceInfos\ng_surfaceInfos:\n"
    ".zero 8192\n.text");

// --- strong stubs: not yet reversed --------------------------------
static int8 eventVolumes[256];
int8* CAEAudioEntity::m_pAudioEventVolumes = eventVolumes;

void CAEAudioEntity::UpdateParameters(CAESound*, int16) {}
CAEAudioEntity::~CAEAudioEntity() {}
CAETwinLoopSoundEntity::~CAETwinLoopSoundEntity() {}

float CAEAudioUtilityAudioLog10(float v) asm(
    "_ZN15CAEAudioUtility10AudioLog10Ef");
float CAEAudioUtilityAudioLog10(float v) {
    return v > 0.0f ? std::log10(v) : -100.0f;
}
float CAEAudioUtilityGetPiecewiseLinear(float x, int16 n,
                                        float (*points)[2]) asm(
    "_ZN15CAEAudioUtility18GetPiecewiseLinearEfsPA2_f");
float CAEAudioUtilityGetPiecewiseLinear(float x, int16 n,
                                        float (*points)[2]) {
    if (x <= points[0][0])
        return points[0][1];
    for (int i = 1; i < n; ++i) {
        if (x <= points[i][0]) {
            const float t = (x - points[i - 1][0]) /
                            (points[i][0] - points[i - 1][0]);
            return points[i - 1][1] +
                   t * (points[i][1] - points[i - 1][1]);
        }
    }
    return points[n - 1][1];
}
uint8 CAEAudioUtilityResolveProbability(float) asm(
    "_ZN15CAEAudioUtility18ResolveProbabilityEf");
uint8 CAEAudioUtilityResolveProbability(float) { return 1; }
void* CAEAudioUtilityFindVehicleOfPlayer() asm(
    "_ZN15CAEAudioUtility19FindVehicleOfPlayerEv");
void* CAEAudioUtilityFindVehicleOfPlayer() { return nullptr; }
float CAEAudioUtilityRandomFloat(float lo, float) asm(
    "_ZN15CAEAudioUtility22GetRandomNumberInRangeEff");
float CAEAudioUtilityRandomFloat(float lo, float) { return lo; }
int32 CAEAudioUtilityRandomInt(int32 lo, int32) asm(
    "_ZN15CAEAudioUtility22GetRandomNumberInRangeEii");
int32 CAEAudioUtilityRandomInt(int32 lo, int32) { return lo; }

static CAESound requestedSoundStorage;
CAESound* SoundManagerRequestNewSound(void*, CAESound*) asm(
    "_ZN15CAESoundManager15RequestNewSoundEP8CAESound");
CAESound* SoundManagerRequestNewSound(void*, CAESound*) {
    return &requestedSoundStorage;
}
void SoundManagerCancelSoundsInBankSlot(void*, int16, uint8) asm(
    "_ZN15CAESoundManager22CancelSoundsInBankSlotEsh");
void SoundManagerCancelSoundsInBankSlot(void*, int16, uint8) {}
uint8 SoundManagerAreSoundsPlayingInBankSlot(void*, int16) asm(
    "_ZN15CAESoundManager26AreSoundsPlayingInBankSlotEs");
uint8 SoundManagerAreSoundsPlayingInBankSlot(void*, int16) {
    return 0;
}
uint8 SoundManagerAreSoundsOfThisEvent(void*, int16, void*) asm(
    "_ZN15CAESoundManager40AreSoundsOfThisEventPlayingForThisEntityEsP14CAEAudioEntity");
uint8 SoundManagerAreSoundsOfThisEvent(void*, int16, void*) {
    return 0;
}

static int loadedBank = -1;
static int loadedSlot = -1;
static int bankCheckMask = -1; // -1: perilaku lama
static int bankChecks[8][2] = {};
static int bankCheckCount = 0;
void CAEAudioHardware::LoadSoundBank(uint16 bank, int16 slot) {
    loadedBank = bank;
    loadedSlot = slot;
}
uint8 CAEAudioHardware::IsSoundBankLoaded(uint16 bank,
                                          int16 slot) {
    if (bankCheckCount < 8) {
        bankChecks[bankCheckCount][0] = bank;
        bankChecks[bankCheckCount][1] = slot;
    }
    ++bankCheckCount;
    if (bankCheckMask >= 0)
        return (bankCheckMask >> (bankCheckCount - 1)) & 1;
    return bank == loadedBank && slot == loadedSlot;
}

asm(".globl _ZN21CAEWeatherAudioEntity14m_sfRainVolumeE\n"
    ".data\n"
    "_ZN21CAEWeatherAudioEntity14m_sfRainVolumeE:\n"
    ".float -100.0\n"
    ".text");

void CAETwinLoopSoundEntity::Initialise(int16, int16, int16,
                                        CAEAudioEntity*, uint16,
                                        uint16, int16, int16) {}
void CAETwinLoopSoundEntity::PlayTwinLoopSound(CVector, float,
                                               float, float,
                                               float, uint16) {}
void CAETwinLoopSoundEntity::StopSoundAndForget() {}
void CAETwinLoopSoundEntity::UpdateTwinLoopSound(CVector, float,
                                                 float) {}

uint32 CTimer::m_snTimeInMilliseconds = 0;
float CTimer::ms_fTimeScale = 1.0f;
asm(".globl _ZN8CWeather14UnderWaternessE\n"
    ".data\n"
    "_ZN8CWeather14UnderWaternessE:\n"
    ".float 0.0\n"
    ".text");

void CAESound::Initialise(int16 slot, int16 sound,
                          CAEAudioEntity* entity, CVector position,
                          float volume, float rollOff,
                          float frequency, float doppler,
                          uint8 frameDelay, uint16 environment,
                          float frequencyVariance, int16) {
    m_BankSlotID = slot;
    m_SoundID = sound;
    m_pAudioEntity = entity;
    m_Position = position;
    m_EmittedVolume = volume;
    m_RollOffFactor = rollOff;
    m_RelativeFrequency = frequency;
    m_Doppler = doppler;
    m_FrameDelay = frameDelay;
    m_Environment = environment;
    m_FrequencyVariance = frequencyVariance;
}
void CAESound::SetPosition(CVector position) { m_Position = position; }
void CAESound::StopSound() {}
void CAESound::StopSoundAndForget() {}
void CAESound::SetIndividualEnvironment(uint16, uint16) {}
void CAESound::RegisterWithPhysicalEntity(CEntity* entity) {
    m_pPhysicalEntity = entity;
}
CAESound::~CAESound() {}

uint8 DamageManagerGetWheelStatus(const void*, int32) asm(
    "_ZNK14CDamageManager14GetWheelStatusEi");
uint8 DamageManagerGetWheelStatus(const void*, int32) { return 0; }

void* GetPadFromPlayerStub(void*) asm(
    "_ZN10CPlayerPed16GetPadFromPlayerEv");
void* GetPadFromPlayerStub(void*) { return nullptr; }

// --- weak stubs: already reversed elsewhere -------------------------
__attribute__((weak)) void CAudioEngine::StartRadio(
    tVehicleAudioSettings*) {}
__attribute__((weak)) void CAudioEngine::StopRadio(
    tVehicleAudioSettings*, uint8) {}
__attribute__((weak)) uint8 SurfaceInfos_c::IsAudioSand(uint32) {
    return 0;
}
__attribute__((weak)) uint8 SurfaceInfos_c::IsAudioGrass(uint32) {
    return 0;
}
__attribute__((weak)) uint8 SurfaceInfos_c::IsAudioWater(uint32) {
    return 0;
}
__attribute__((weak)) uint8 SurfaceInfos_c::IsAudioGravel(uint32) {
    return 0;
}
__attribute__((weak)) uint8 SurfaceInfos_c::IsAudioLongGrass(
    uint32) {
    return 0;
}
__attribute__((weak)) CPad* CPad::GetPad(int32) { return nullptr; }
__attribute__((weak)) int16 CPad::GetAccelerate() { return 0; }
__attribute__((weak)) int16 CPad::GetBrake() { return 0; }
__attribute__((weak)) void CVector::Normalise() {
    const float len = std::sqrt(x * x + y * y + z * z);
    if (len > 0.0f) {
        x /= len;
        y /= len;
        z /= len;
    }
}
__attribute__((weak)) uint8 PedIsAliveStub(const void*) asm(
    "_ZNK4CPed7IsAliveEv");
__attribute__((weak)) uint8 PedIsAliveStub(const void*) {
    return 1;
}
__attribute__((weak)) uint8 PedIsPlayerStub(const void*) asm(
    "_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) uint8 PedIsPlayerStub(const void*) {
    return 0;
}
__attribute__((weak)) uint8 VehicleUsesSirenStub(const void*) asm(
    "_ZNK8CVehicle9UsesSirenEv");
__attribute__((weak)) uint8 VehicleUsesSirenStub(const void*) {
    return 0;
}

int main() {
    // Ctor quirk: only a few fields are zeroed.
    alignas(16) static char storage[sizeof(CAEVehicleAudioEntity)];
    std::memset(storage, 0x5A, sizeof(storage));
    CAEVehicleAudioEntity* entity =
        new (storage) CAEVehicleAudioEntity();
    CHECK(entity->m_bInitialised == 0);
    CHECK(entity->m_pGameEntity == nullptr);
    CHECK(entity->ScratchSound.m_pPhysicalEntity == nullptr);
    CHECK(entity->m_SkidSound.m_bCurrentlyInUse == 0);
    CHECK(entity->m_SkidSound.m_pFirstSoundPtr == nullptr);
    CHECK(entity->m_SkidSound.m_pSecondSoundPtr == nullptr);
    // Untouched field keeps the poison pattern (quirk).
    CHECK(At<uint8>(entity, 0xBD) == 0x5A);

    // StaticInitialise + bank slots.
    CAEVehicleAudioEntity::StaticInitialise();
    for (int i = 0; i < 10; ++i) {
        CHECK(CAEVehicleAudioEntity::s_DummyEngineSlots[i].BankId ==
              -1);
        CHECK(CAEVehicleAudioEntity::s_DummyEngineSlots[i]
                  .NumberOfUsers == 0);
    }
    CHECK(loadedBank == 0x4A && loadedSlot == 0x11);
    const int16 slot = entity->RequestBankSlot(0x30);
    CHECK(slot >= 7 && slot <= 16);
    CHECK(entity->DoesBankSlotContainThisBank(slot, 0x30));
    CHECK(entity->RequestBankSlot(0x30) == slot);
    CHECK(CAEVehicleAudioEntity::s_DummyEngineSlots[slot - 7]
              .NumberOfUsers == 2);
    entity->StoppedUsingBankSlot(slot);
    CHECK(CAEVehicleAudioEntity::s_DummyEngineSlots[slot - 7]
              .NumberOfUsers == 1);
    entity->StoppedUsingBankSlot(slot);
    entity->StoppedUsingBankSlot(slot); // quirk: clamps at 0
    CHECK(CAEVehicleAudioEntity::s_DummyEngineSlots[slot - 7]
              .NumberOfUsers == 0);
    CHECK(!entity->DoesBankSlotContainThisBank(6, 0x30));
    CHECK(entity->DemandBankSlot(0x31) >= 7);

    // Settings table lookup (no bounds check in the original).
    const tVehicleAudioSettings settings =
        entity->GetVehicleAudioSettings(400);
    CHECK(settings.VehicleAudioType >= 0);

    // Dummy idle/rev helpers.
    alignas(16) static char vehicleStorage[8192];
    std::memset(vehicleStorage, 0, sizeof(vehicleStorage));
    At<int16>(vehicleStorage, 0x32) = 411;
    entity->m_pGameEntity =
        reinterpret_cast<CEntity*>(vehicleStorage);
    entity->m_VehicleAudioSetting.EngineVolumeOffset = 0.0f;
    CHECK_NEAR(entity->GetFrequencyForDummyIdle(0.0f, 0.0f),
               0.85f);
    CHECK_NEAR(entity->GetFreqForIdle(-1.0f), 0.0f);
    CHECK_NEAR(entity->GetFreqForIdle(2.0f), 1.7f);
    CHECK_NEAR(entity->GetBaseVolumeForBicycleTyre(-1.0f), 1.0f);
    At<int16>(vehicleStorage, 0x32) = 0x1C9;
    CHECK_NEAR(entity->GetVolumeForDummyIdle(0.5f, 0.5f), -33.0f);
    CHECK_NEAR(entity->GetFrequencyForDummyIdle(0.5f, 0.5f), 1.0f);

    // AddAudioEvent(int,float) entry gates (disasm 0x487734):
    // bank (0x8A,0x13), (0x27,2), (0x1B,3) berurutan, gagal
    // pertama berhenti; lulus semua lanjut ke switch event.
    bankCheckMask = 0;
    bankCheckCount = 0;
    entity->AddAudioEvent(0x5A, 0.0f);
    CHECK(bankCheckCount == 1);
    CHECK(bankChecks[0][0] == 0x8A && bankChecks[0][1] == 0x13);
    bankCheckMask = 1;
    bankCheckCount = 0;
    entity->AddAudioEvent(0x5A, 0.0f);
    CHECK(bankCheckCount == 2);
    CHECK(bankChecks[1][0] == 0x27 && bankChecks[1][1] == 2);
    bankCheckMask = 3;
    bankCheckCount = 0;
    entity->AddAudioEvent(0x5A, 0.0f);
    CHECK(bankCheckCount == 3);
    CHECK(bankChecks[2][0] == 0x1B && bankChecks[2][1] == 3);
    bankCheckMask = 7;
    bankCheckCount = 0;
    entity->AddAudioEvent(0x4D, 0.0f); // di luar switch: tetap gate
    CHECK(bankCheckCount == 3);
    bankCheckMask = -1;

    // Helicopter disable/enable statics.
    CAEVehicleAudioEntity::DisableHelicoptors();
    CAEVehicleAudioEntity::EnableHelicoptors();

    entity->~CAEVehicleAudioEntity();
    if (failures == 0)
        std::printf("all tests passed\n");
    return failures ? 1 : 0;
}
