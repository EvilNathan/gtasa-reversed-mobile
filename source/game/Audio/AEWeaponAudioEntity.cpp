// CAEWeaponAudioEntity — see AEWeaponAudioEntity.h for layout,
// provenance and integration conflicts. Reimplemented from the
// arm64 disassembly of the locked target build; address of each
// function is noted at its definition. Status: reversed, NOT yet
// verified on device.
//
// Quirks kept as observed (TERAMATI):
// - Initialise only sets m_nMiniGunState=3 / m_nChainsawState=4
//   and loads bank 143 slot 5 (no loaded check); Reset does not
//   clear the two states or m_pFlameThrowerIdleGasLoopSound.
// - PlayChainsawStopSound never loads its bank; a missing bank
//   just sets m_nChainsawState=4. ReportChainsawEvent calls
//   FindPlayerPed(-1) twice.
// - PlayGunSounds event 149 plane-frequency index cycles 1,2,1,2
//   (exact original arithmetic), reading gfWeaponPlaneFrequency-
//   Variations[2] although that array has 2 entries in the
//   original (nm size 8). The e-sound audio event is 8 for event
//   150 and 0 otherwise.
// - UpdateParameters event 12 only acts at playPosition >= 1001;
//   playPosition -1 is the only negative value handled.

#include "AEWeaponAudioEntity.h"
#include "../Core/Timer.h" // CTimer::m_snTimeInMilliseconds

#include <cmath>

namespace {

template <typename T>
T& Field(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + offset);
}

// CPlaceable position: matrix at +0x18, translation at matrix+0x30,
// or the inline vector at +0x08 when there is no matrix (TERAMATI).
CVector PositionOf(const void* entity) {
    const void* matrix =
        Field<const void*>(const_cast<void*>(entity), 0x18);
    const uint8* base = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : static_cast<const uint8*>(entity) + 0x08;
    return *reinterpret_cast<const CVector*>(base);
}

float EventVolume(int32 event) {
    return static_cast<float>(
        CAEAudioEntity::m_pAudioEventVolumes[event]);
}

uint32 NowMs() { return CTimer::m_snTimeInMilliseconds; }

// eWeaponType values (DWARF; full enum in Weapons/Weapon.h).
enum : int32 {
    WEAPONTYPE_KNIFE = 4,
    WEAPONTYPE_PISTOL = 22,
    WEAPONTYPE_PISTOL_SILENCED = 23,
    WEAPONTYPE_DESERT_EAGLE = 24,
    WEAPONTYPE_SHOTGUN = 25,
    WEAPONTYPE_SAWNOFF_SHOTGUN = 26,
    WEAPONTYPE_SPAS12_SHOTGUN = 27,
    WEAPONTYPE_MICRO_UZI = 28,
    WEAPONTYPE_MP5 = 29,
    WEAPONTYPE_AK47 = 30,
    WEAPONTYPE_M4 = 31,
    WEAPONTYPE_TEC9 = 32,
    WEAPONTYPE_COUNTRYRIFLE = 33,
    WEAPONTYPE_SNIPERRIFLE = 34,
    WEAPONTYPE_FLAMETHROWER = 37,
    WEAPONTYPE_MINIGUN = 38,
    WEAPONTYPE_DETONATOR = 40,
    WEAPONTYPE_SPRAYCAN = 41,
    WEAPONTYPE_EXTINGUISHER = 42,
    WEAPONTYPE_CAMERA = 43,
    WEAPONTYPE_NIGHTVISION = 44,
    WEAPONTYPE_INFRARED = 45,
};

} // namespace

// --- Externals (original mangled names via asm label) ---

class CAEAudioHardware {
public:
    uint8 IsSoundBankLoaded(uint16 bank, int16 slot)
        asm("_ZN16CAEAudioHardware17IsSoundBankLoadedEts");
    void LoadSoundBank(uint16 bank, int16 slot)
        asm("_ZN16CAEAudioHardware13LoadSoundBankEts");
};
extern CAEAudioHardware AEAudioHardware asm("AEAudioHardware");

class CAudioEngine {
public:
    uint8 IsLoadingTuneActive()
        asm("_ZN12CAudioEngine19IsLoadingTuneActiveEv");
};
extern CAudioEngine AudioEngine asm("AudioEngine");

class CAESoundManager {
public:
    CAESound* RequestNewSound(CAESound* sound)
        asm("_ZN15CAESoundManager15RequestNewSoundEP8CAESound");
    int16 AreSoundsPlayingInBankSlot(int16 slot)
        asm("_ZN15CAESoundManager26AreSoundsPlayingInBankSlotEs");
    void CancelSoundsInBankSlot(int16 slot, uint8 a)
        asm("_ZN15CAESoundManager22CancelSoundsInBankSlotEsh");
    int16 AreSoundsOfThisEventPlayingForThisEntity(
        int16 event, CAEAudioEntity* entity)
        asm("_ZN15CAESoundManager40AreSoundsOfThisEventPlayingForThisEntityEsP14CAEAudioEntity");
    void CancelSoundsOwnedByAudioEntity(CAEAudioEntity* entity,
                                        uint8 a)
        asm("_ZN15CAESoundManager30CancelSoundsOwnedByAudioEntityEP14CAEAudioEntityh");
};
extern CAESoundManager AESoundManager asm("AESoundManager");

class CAEAudioUtility {
public:
    static float GetRandomNumberInRange(float min, float max)
        asm("_ZN15CAEAudioUtility22GetRandomNumberInRangeEff");
    static uint8 ResolveProbability(float probability)
        asm("_ZN15CAEAudioUtility18ResolveProbabilityEf");
};

class CPlaceable;
class CAEAudioEnvironment {
public:
    static void GetPositionRelativeToCamera(CVector* position,
                                            CPlaceable* placeable)
        asm("_ZN19CAEAudioEnvironment27GetPositionRelativeToCameraEP7CVectorP10CPlaceable");
    static float GetDistanceAttenuation(float distance)
        asm("_ZN19CAEAudioEnvironment22GetDistanceAttenuationEf");
};

class CPed {
public:
    void* GetHoldingTask() asm("_ZN4CPed14GetHoldingTaskEv");
};
CPed* FindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");

class CGame {
public:
    static int32 currArea asm("_ZN5CGame8currAreaE");
};

// {1.08f, 1.0f} in the original .data @ 0x8853BC (TERAMATI).
extern float gfWeaponPlaneFrequencyVariations[2]
    asm("gfWeaponPlaneFrequencyVariations");

namespace {

// Bank gate shared by most entry points: when the bank is not
// loaded, request it unless a loading tune is active, and bail.
bool BankReady(uint16 bank, int16 slot) {
    if ((AEAudioHardware.IsSoundBankLoaded(bank, slot) & 0xFF) != 0)
        return true;
    if ((AudioEngine.IsLoadingTuneActive() & 0xFF) == 0)
        AEAudioHardware.LoadSoundBank(bank, slot);
    return false;
}

// ScratchSound request in the original order: Initialise,
// RegisterWithPhysicalEntity (when physical != nullptr), then the
// optional audio-event / environment / client-variable stores,
// then RequestNewSound. Returns the manager's sound.
CAESound* RequestScratch(CAEWeaponAudioEntity* entity, int16 slot,
                         int16 sound, CVector position,
                         float volume, float rollOff,
                         float frequency, float doppler,
                         uint16 environment,
                         float frequencyVariance,
                         CPhysical* physical,
                         int32 audioEvent = -1,
                         int32 environmentAfter = -1,
                         bool setClientVariable = false) {
    CAESound& scratch = entity->ScratchSound;
    scratch.Initialise(slot, sound, entity, position, volume,
                       rollOff, frequency, doppler, 0, environment,
                       frequencyVariance, 0);
    if (physical)
        scratch.RegisterWithPhysicalEntity(
            reinterpret_cast<CEntity*>(physical));
    if (audioEvent >= 0)
        scratch.m_AudioEvent = audioEvent;
    if (environmentAfter >= 0)
        scratch.m_Environment =
            static_cast<uint16>(environmentAfter);
    if (setClientVariable)
        scratch.m_ClientVariable =
            static_cast<float>(NowMs());
    return AESoundManager.RequestNewSound(&scratch);
}

float Distance(CVector v) {
    return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}

} // namespace

// 0x497534
void CAEWeaponAudioEntity::UpdateParameters(CAESound* sound,
                                            int16 playPosition) {
    if (playPosition < 0) {
        if (playPosition != -1)
            return;
        if (m_pFlameThrowerIdleGasLoopSound == sound) {
            m_pFlameThrowerIdleGasLoopSound = nullptr;
            return;
        }
        if (sound->m_AudioEvent == 8 && m_nMiniGunState == 2)
            m_nMiniGunState = 3;
        return;
    }
    const uint32 now = NowMs();
    switch (sound->m_AudioEvent) {
    case 1:
        if (CGame::currArea == 0)
            return;
        sound->m_EmittedVolume += -1.0f;
        return;
    case 2: // flame thrower loop
        if (m_nLastFlameThrowerFireTimeMs + 300 >= now) {
            const float target = EventVolume(0x91) - 14.0f;
            if (sound->m_EmittedVolume < target) {
                float volume = sound->m_EmittedVolume + 2.0f;
                sound->m_EmittedVolume =
                    volume < target ? volume : target;
            }
            return;
        }
        sound->StopSoundAndForget();
        m_nLastFlameThrowerFireTimeMs = 0;
        return;
    case 3: // spray can loop
        if (m_nLastSprayCanFireTimeMs + 300 >= now)
            return;
        sound->StopSoundAndForget();
        m_nLastSprayCanFireTimeMs = 0;
        return;
    case 4: // fire extinguisher loop
        if (m_nLastFireExtFireTimeMs + 300 >= now) {
            if (sound->m_RelativeFrequency < 0.85f) {
                float frequency =
                    sound->m_RelativeFrequency + 0.01f;
                sound->m_RelativeFrequency =
                    frequency < 0.85f ? frequency : 0.85f;
            }
            return;
        }
        sound->StopSoundAndForget();
        m_nLastFireExtFireTimeMs = 0;
        return;
    case 5: // mini gun spin loop
        if (m_nLastMiniGunFireTimeMs + 300 < now)
            PlayMiniGunStopSound(reinterpret_cast<CPhysical*>(
                sound->m_pPhysicalEntity));
        if (static_cast<uint8>(m_nMiniGunState) < 2)
            return;
        sound->StopSoundAndForget();
        m_bMiniGunSpinActive = 0;
        return;
    case 6: // mini gun fire loop
        if (m_nLastMiniGunFireTimeMs + 300 < now)
            PlayMiniGunStopSound(reinterpret_cast<CPhysical*>(
                sound->m_pPhysicalEntity));
        if (m_nMiniGunState == 1)
            return;
        sound->StopSoundAndForget();
        m_bMiniGunFireActive = 0;
        return;
    case 7: // mini gun stop sound fade
        if (m_nMiniGunState == 1)
            return;
        if (sound->m_EmittedVolume > -30.0f) {
            sound->m_EmittedVolume += -1.5f;
            return;
        }
        sound->StopSoundAndForget();
        return;
    case 9: // chainsaw idle loop
        if (m_nLastChainsawEventTimeMs + 300 >= now) {
            if (m_nChainsawState != 0)
                sound->StopSoundAndForget();
            return;
        }
        m_nChainsawState = 4;
        sound->StopSoundAndForget();
        return;
    case 10: // chainsaw rev loop
        if (m_nChainsawState == 1) {
            if (sound->m_RelativeFrequency < 1.0f) {
                float frequency =
                    sound->m_RelativeFrequency + 0.03f;
                sound->m_RelativeFrequency =
                    frequency < 1.0f ? frequency : 1.0f;
            }
            if (m_nLastChainsawEventTimeMs + 300 >= now)
                return;
            PlayChainsawStopSound(reinterpret_cast<CPhysical*>(
                sound->m_pPhysicalEntity));
            return;
        }
        if (m_nChainsawState != 2) {
            sound->StopSoundAndForget();
            return;
        }
        if (m_nLastChainsawEventTimeMs + 400 >= now) {
            if (sound->m_RelativeFrequency > 0.85f) {
                float frequency =
                    sound->m_RelativeFrequency - 0.15f;
                sound->m_RelativeFrequency =
                    frequency > 0.85f ? frequency : 0.85f;
            }
            return;
        }
        m_nChainsawState = 1;
        m_nLastChainsawEventTimeMs = now;
        return;
    case 12: // chainsaw stop sound finished
        if (playPosition >= 1001 && m_nChainsawState == 3)
            m_nChainsawState = 0;
        return;
    case 13: // stealth kill first sound
        if (static_cast<int32>(sound->m_ClientVariable) + 820 >=
            static_cast<int32>(now))
            return;
        sound->m_RelativeFrequency = 0.84f;
        return;
    case 14: // stealth kill second sound
        if (static_cast<int32>(sound->m_ClientVariable) + 2200 >=
            static_cast<int32>(now))
            return;
        sound->m_RelativeFrequency = 1.0f;
        return;
    default: // events 8, 11 and everything else: fade out
        if (sound->m_EmittedVolume > 0.0f) {
            float volume = sound->m_EmittedVolume - 2.5f;
            sound->m_EmittedVolume = volume > 0.0f ? volume : 0.0f;
        }
        return;
    }
}

// 0x4978B0
void CAEWeaponAudioEntity::PlayMiniGunStopSound(
    CPhysical* physical) {
    if (!physical) {
        m_nMiniGunState = 3;
        return;
    }
    if (m_nMiniGunState == 2)
        return; // state store of 2 below is a no-op here
    if (!BankReady(143, 5))
        return;
    float rollOff = 0.66f;
    float frequency = 1.0f;
    // Ped physical (type bits at +0x5A, TERAMATI; field names
    // BELUM TERBUKTI): +0x738 == 4 selects the other pair.
    if ((Field<uint8>(physical, 0x5A) & 7) == 2) {
        if (Field<int32>(physical, 0x738) == 4) {
            rollOff = 1.188f;
            frequency = 0.7937f;
        }
    }
    RequestScratch(this, 5, 63, PositionOf(physical),
                   EventVolume(0x9D), rollOff, frequency, 1.0f,
                   0x84, 0.0f, physical, 8);
    m_nMiniGunState = 2;
}

// 0x497A10
void CAEWeaponAudioEntity::PlayChainsawStopSound(
    CPhysical* physical) {
    if (!physical ||
        (AEAudioHardware.IsSoundBankLoaded(36, 40) & 0xFF) == 0) {
        m_nChainsawState = 4;
        return;
    }
    if (m_nChainsawState == 3)
        return;
    RequestScratch(this, 40, 2, PositionOf(physical),
                   EventVolume(0x9A), 0.66f, 1.0f, 1.0f, 0x84,
                   0.0f, physical, 12);
    m_nChainsawState = 3;
}

// 0x497B00
void CAEWeaponAudioEntity::Initialise() {
    m_nMiniGunState = 3;
    m_nChainsawState = 4;
    if ((AudioEngine.IsLoadingTuneActive() & 0xFF) == 0)
        AEAudioHardware.LoadSoundBank(143, 5);
}

// 0x497B44
void CAEWeaponAudioEntity::Terminate() {
    AESoundManager.CancelSoundsOwnedByAudioEntity(this, 1);
}

// 0x497B60
void CAEWeaponAudioEntity::Reset() {
    AESoundManager.CancelSoundsOwnedByAudioEntity(this, 1);
    m_bMiniGunSpinActive = 0;
    m_bMiniGunFireActive = 0;
    m_nLastWeaponPlaneFrequencyIndex = 0;
    m_nLastFlameThrowerFireTimeMs = 0;
    m_nLastSprayCanFireTimeMs = 0;
    m_nLastFireExtFireTimeMs = 0;
    m_nLastMiniGunFireTimeMs = 0;
    m_nLastChainsawEventTimeMs = 0;
    m_nLastGunFireTimeMs = 0;
}

// 0x497BA4
void CAEWeaponAudioEntity::WeaponFire(eWeaponType weapon,
                                      CPhysical* physical,
                                      int32 event) {
    if (!physical)
        return;
    switch (static_cast<int32>(weapon)) {
    case WEAPONTYPE_PISTOL:
        PlayGunSounds(physical, 52, 53, 6, 7, 8, event, 0.0f,
                      1.41421f, 1.0f);
        break;
    case WEAPONTYPE_PISTOL_SILENCED:
        PlayGunSounds(physical, 76, 77, 24, 24, -1, event, -7.0f,
                      1.0f, 1.0f);
        break;
    case WEAPONTYPE_DESERT_EAGLE:
        PlayGunSounds(physical, 52, 53, 6, 7, 8, event, 0.0f,
                      0.94387f, 1.0f);
        break;
    case WEAPONTYPE_SHOTGUN:
    case WEAPONTYPE_SPAS12_SHOTGUN:
        PlayGunSounds(physical, 73, 74, 21, 22, 23, event, 0.0f,
                      1.0f, 1.0f);
        break;
    case WEAPONTYPE_SAWNOFF_SHOTGUN:
        PlayGunSounds(physical, 73, 74, 21, 22, 23, event, 0.0f,
                      0.7937f, 0.93f);
        break;
    case WEAPONTYPE_MICRO_UZI:
        PlayGunSounds(physical, 29, 30, 0, 1, 2, event, 0.0f,
                      1.0f, 1.0f);
        break;
    case WEAPONTYPE_MP5:
        PlayGunSounds(physical, 29, 30, 17, 18, 2, event, 0.0f,
                      1.0f, 1.0f);
        break;
    case WEAPONTYPE_AK47:
    case WEAPONTYPE_M4:
        PlayGunSounds(physical, 33, 53, 3, 4, 5, event, 0.0f,
                      1.0f, 1.0f);
        break;
    case WEAPONTYPE_TEC9:
        PlayGunSounds(physical, 29, 30, 0, 1, 2, event, 0.0f,
                      1.25992f, 1.0f);
        break;
    case WEAPONTYPE_COUNTRYRIFLE:
        PlayGunSounds(physical, 52, 53, 26, 27, 23, event, 0.0f,
                      0.89f, 1.0f);
        break;
    case WEAPONTYPE_SNIPERRIFLE:
        PlayGunSounds(physical, 52, 53, 26, 27, 23, event, 0.0f,
                      1.0f, 1.0f);
        break;
    case WEAPONTYPE_FLAMETHROWER:
        if (m_nLastFlameThrowerFireTimeMs == 0)
            PlayFlameThrowerSounds(physical, 83, 26, event, -14.0f,
                                   1.0f);
        m_nLastFlameThrowerFireTimeMs = NowMs();
        break;
    case WEAPONTYPE_MINIGUN:
        PlayMiniGunFireSounds(physical, event);
        break;
    case WEAPONTYPE_DETONATOR:
        PlayGunSounds(physical, 49, -1, -1, -1, -1, event, -14.0f,
                      1.0f, 1.0f);
        break;
    case WEAPONTYPE_SPRAYCAN:
        if (m_nLastSprayCanFireTimeMs == 0)
            PlayWeaponLoopSound(physical, 28, event, -20.0f, 1.0f,
                                3);
        m_nLastSprayCanFireTimeMs = NowMs();
        break;
    case WEAPONTYPE_EXTINGUISHER:
        if (m_nLastFireExtFireTimeMs == 0)
            PlayWeaponLoopSound(physical, 9, event, -20.0f,
                                0.7937f, 4);
        m_nLastFireExtFireTimeMs = NowMs();
        break;
    case WEAPONTYPE_CAMERA:
        PlayCameraSound(physical, event, -14.0f);
        break;
    case WEAPONTYPE_NIGHTVISION:
    case WEAPONTYPE_INFRARED:
        PlayGoggleSound(64, event);
        break;
    default:
        break;
    }
}

// 0x497E98
void CAEWeaponAudioEntity::PlayGunSounds(
    CPhysical* physical, int16 soundA, int16 soundB, int16 soundC,
    int16 soundD, int16 soundE, int32 event, float volumeOffset,
    float frequency, float frequency2) {
    if (!BankReady(143, 5))
        return;
    const uint32 now = NowMs();
    if (now < m_nLastGunFireTimeMs + 25)
        return;
    m_nLastGunFireTimeMs = now;
    float volume = EventVolume(event) + volumeOffset;
    float rollOffScale;
    if (event == 149) { // weapon plane (INFERENSI name)
        // Exact original index arithmetic (see header quirk):
        // cycles 1, 2, 1, 2 from the reset value 0.
        const int32 index = m_nLastWeaponPlaneFrequencyIndex;
        int32 masked = index + 1 < 0 ? index + 3 : index;
        masked &= ~1;
        const int8 next = static_cast<int8>(index + 1 - masked);
        m_nLastWeaponPlaneFrequencyIndex = next;
        frequency = gfWeaponPlaneFrequencyVariations[next] *
                    0.7937f * frequency;
        rollOffScale = 1.6f;
    } else if (event == 152) {
        frequency *= 0.7937f;
        rollOffScale = 1.8f;
    } else {
        rollOffScale = 1.0f;
    }
    const int32 gunEvent =
        (event == 152 || event == 150) ? 6 : -1;
    if (soundA != -1)
        RequestScratch(this, 5, soundA, PositionOf(physical),
                       volume, rollOffScale * 0.66f, frequency,
                       1.0f, 0x84, 0.0f, physical, gunEvent);
    if (soundB != -1)
        RequestScratch(this, 5, soundB, PositionOf(physical),
                       volume, rollOffScale * 0.9f, frequency,
                       1.0f, 0x84, 0.0f, physical, gunEvent);
    float echoVolume;  // s12: unregistered c/d sounds
    float localVolume; // s11: registered c/d sounds
    if (event == 149 || event == 152) {
        localVolume = volume;
        echoVolume = -100.0f;
    } else {
        CVector relative;
        CAEAudioEnvironment::GetPositionRelativeToCamera(
            &relative,
            reinterpret_cast<CPlaceable*>(physical));
        const float scaledDistance =
            Distance(relative) / (rollOffScale * 1.25f);
        const float nearDistance = 5.0f / rollOffScale;
        if (scaledDistance <= nearDistance) {
            localVolume = volume - 3.0f;
            echoVolume = localVolume +
                CAEAudioEnvironment::GetDistanceAttenuation(
                    scaledDistance);
        } else {
            const float farDistance = 12.0f / rollOffScale;
            if (scaledDistance >= farDistance) {
                localVolume = volume;
                echoVolume = -100.0f;
            } else {
                const float t = (farDistance - scaledDistance) /
                                (farDistance - nearDistance);
                echoVolume = std::log10(t * 0.7071f) * 20.0f +
                             volume +
                             CAEAudioEnvironment::
                                 GetDistanceAttenuation(
                                     scaledDistance);
                localVolume =
                    std::log10((1.0f - t) * 0.2929f + 0.7071f) *
                        20.0f +
                    volume;
            }
        }
    }
    frequency += CAEAudioUtility::GetRandomNumberInRange(-0.02f,
                                                         0.02f) *
                 frequency;
    if (soundC != -1)
        RequestScratch(this, 5, soundC, CVector(-1.0f, 0.0f, 0.0f),
                       echoVolume, rollOffScale * 1.25f,
                       frequency, 1.0f, 0x1005, 0.0f, nullptr,
                       gunEvent);
    if (soundD != -1)
        RequestScratch(this, 5, soundD, CVector(1.0f, 0.0f, 0.0f),
                       echoVolume, rollOffScale * 1.25f,
                       frequency, 1.0f, 0x1005, 0.0f, nullptr,
                       gunEvent);
    if (soundC != -1)
        RequestScratch(this, 5, soundC, PositionOf(physical),
                       localVolume, rollOffScale * 1.25f,
                       frequency, 1.0f, 0x84, 0.0f, physical,
                       gunEvent);
    if (soundD != -1)
        RequestScratch(this, 5, soundD, PositionOf(physical),
                       localVolume, rollOffScale * 1.25f,
                       frequency, 1.0f, 0x84, 0.0f, physical,
                       gunEvent);
    if (soundE == -1 || event == 149 || event == 152)
        return;
    float echoFrequency;
    if ((CAEAudioUtility::ResolveProbability(0.5f) & 0xFF) == 0) {
        echoFrequency = frequency2 * 1.18921f;
    } else {
        echoFrequency = frequency2;
        frequency2 *= 1.18921f;
    }
    CVector relative;
    CAEAudioEnvironment::GetPositionRelativeToCamera(
        &relative, reinterpret_cast<CPlaceable*>(physical));
    const float rollOff = rollOffScale * 3.5f;
    float echoVol = volume - 20.0f +
                    CAEAudioEnvironment::GetDistanceAttenuation(
                        Distance(relative) / rollOff);
    if (echoVol > 0.0f)
        echoVol = 0.0f;
    const int32 echoEvent = event == 150 ? 8 : 0;
    RequestScratch(this, 5, soundE, CVector(-1.0f, 0.0f, 0.0f),
                   echoVol, rollOff, frequency2, 1.0f, 0x1405,
                   0.0f, nullptr, echoEvent);
    RequestScratch(this, 5, soundE, CVector(1.0f, 0.0f, 0.0f),
                   echoVol, rollOff, echoFrequency, 1.0f, 0x1405,
                   0.0f, nullptr, echoEvent);
}

// 0x4985B0
void CAEWeaponAudioEntity::PlayFlameThrowerSounds(
    CPhysical* physical, int16 soundA, int16 soundB, int32 event,
    float volumeOffset, float frequency) {
    if (!BankReady(143, 5))
        return;
    const float volume = EventVolume(event) + volumeOffset;
    if (soundA != -1)
        RequestScratch(this, 5, soundA, PositionOf(physical),
                       volume - 6.0f, 0.66f, frequency, 1.0f,
                       0x84, 0.02f, physical);
    if ((AEAudioHardware.IsSoundBankLoaded(138, 19) & 0xFF) == 0) {
        AEAudioHardware.LoadSoundBank(138, 19);
        return;
    }
    if (soundB == -1)
        return;
    RequestScratch(this, 19, soundB, PositionOf(physical),
                   volume - 20.0f, 2.0f, frequency * 0.7937f,
                   1.0f, 0x84, 0.0f, physical, 2);
}

// 0x4987C8
void CAEWeaponAudioEntity::PlayWeaponLoopSound(
    CPhysical* physical, int16 sound, int32 event,
    float volumeOffset, float frequency, int32 loopEvent) {
    if (!BankReady(143, 5))
        return;
    RequestScratch(this, 5, sound, PositionOf(physical),
                   EventVolume(event) + volumeOffset, 1.0f,
                   frequency, 1.0f, 0xA4, 0.0f, physical,
                   loopEvent);
}

// 0x498908
void CAEWeaponAudioEntity::PlayCameraSound(CPhysical* physical,
                                           int32 event,
                                           float volumeOffset) {
    if (!BankReady(143, 5))
        return;
    RequestScratch(this, 5, 45, PositionOf(physical),
                   EventVolume(event) + volumeOffset, 0.66f, 1.0f,
                   1.0f, 0x90, 0.0f, physical);
}

// 0x498A2C
void CAEWeaponAudioEntity::PlayMiniGunFireSounds(
    CPhysical* physical, int32 event) {
    if (event == 145 || event == 150 || event == 149) {
        if (!m_bMiniGunFireActive) {
            PlayGunSounds(physical, 15, 16, 11, 12, 13,
                          event == 149 ? 152 : 150, 0.0f, 1.0f,
                          1.0f);
            m_bMiniGunFireActive = 1;
        }
        m_nMiniGunState = 1;
    } else if (event == 151) { // spin-up
        if (m_bMiniGunSpinActive) {
            m_nMiniGunState = 0;
        } else {
            if (!BankReady(143, 5))
                return; // no state/time update on this path
            RequestScratch(this, 5, 14, PositionOf(physical),
                           EventVolume(151), 0.66f, 1.0f, 0.0f,
                           0x84, 0.0f, physical, 5);
            m_bMiniGunSpinActive = 1;
            m_nMiniGunState = 0;
        }
    }
    m_nLastMiniGunFireTimeMs = NowMs();
}

// 0x498BF0
void CAEWeaponAudioEntity::PlayGoggleSound(int16 sound,
                                           int32 event) {
    const float volume = EventVolume(event) - 9.0f;
    if (!BankReady(143, 5))
        return;
    float leftFrequency, rightFrequency;
    if ((CAEAudioUtility::ResolveProbability(0.5f) & 0xFF) == 0) {
        leftFrequency = 1.0f;
        rightFrequency = 1.18921f;
    } else {
        leftFrequency = 1.18921f;
        rightFrequency = 1.0f;
    }
    RequestScratch(this, 5, sound, CVector(-1.0f, 0.0f, 0.0f),
                   volume, 1.0f, leftFrequency, 1.0f, 0, 0.0f,
                   nullptr, -1, 0x1001);
    RequestScratch(this, 5, sound, CVector(1.0f, 0.0f, 0.0f),
                   volume, 1.0f, rightFrequency, 1.0f, 0, 0.0f,
                   nullptr, -1, 0x1001);
}

// 0x498D90
void CAEWeaponAudioEntity::WeaponReload(eWeaponType weapon,
                                        CPhysical* physical,
                                        int32 event) {
    if (!physical)
        return;
    if (!BankReady(143, 5))
        return;
    int16 sound;
    float volumeOffset = 0.0f;
    const bool playerEvent = event == 146;
    switch (static_cast<int32>(weapon)) {
    case WEAPONTYPE_PISTOL:
    case WEAPONTYPE_PISTOL_SILENCED:
        sound = playerEvent ? 55 : 66;
        break;
    case WEAPONTYPE_DESERT_EAGLE:
        sound = playerEvent ? 55 : 51;
        break;
    case WEAPONTYPE_SHOTGUN:
    case WEAPONTYPE_SPAS12_SHOTGUN:
        sound = playerEvent ? 71 : 72;
        break;
    case WEAPONTYPE_SAWNOFF_SHOTGUN:
        sound = playerEvent ? 69 : 70;
        break;
    case WEAPONTYPE_MICRO_UZI:
    case WEAPONTYPE_MP5:
    case WEAPONTYPE_TEC9:
        sound = playerEvent ? 84 : 85;
        break;
    case WEAPONTYPE_AK47:
    case WEAPONTYPE_M4:
        sound = playerEvent ? 31 : 32;
        break;
    case WEAPONTYPE_COUNTRYRIFLE:
        if (!playerEvent)
            return;
        sound = 32;
        volumeOffset = -6.0f;
        break;
    case WEAPONTYPE_SNIPERRIFLE:
        sound = playerEvent ? 55 : 32;
        break;
    default:
        return;
    }
    RequestScratch(this, 5, sound, PositionOf(physical),
                   EventVolume(event) + volumeOffset, 0.66f, 1.0f,
                   1.0f, 0x80, 0.0f, physical);
}

// 0x498F38
void CAEWeaponAudioEntity::PlayFlameThrowerIdleGasLoop(
    CPhysical* physical) {
    if (m_pFlameThrowerIdleGasLoopSound)
        return;
    m_pFlameThrowerIdleGasLoopSound =
        RequestScratch(this, 5, 10, PositionOf(physical),
                       EventVolume(158), 0.66f, 1.0f, 1.0f, 0x84,
                       0.0f, physical);
}

// 0x498FF0
void CAEWeaponAudioEntity::StopFlameThrowerIdleGasLoop() {
    if (m_pFlameThrowerIdleGasLoopSound) {
        m_pFlameThrowerIdleGasLoopSound->StopSoundAndForget();
        m_pFlameThrowerIdleGasLoopSound = nullptr;
    }
}

// 0x49901C
void CAEWeaponAudioEntity::ReportChainsawEvent(
    CPhysical* physical, int32 event) {
    if ((AEAudioHardware.IsSoundBankLoaded(36, 40) & 0xFF) == 0) {
        if (AESoundManager.AreSoundsPlayingInBankSlot(40) != 0)
            AESoundManager.CancelSoundsInBankSlot(40, 0);
        AEAudioHardware.LoadSoundBank(36, 40);
        return;
    }
    // Original calls FindPlayerPed(-1) twice (quirk).
    if (FindPlayerPed(-1) && FindPlayerPed(-1)->GetHoldingTask())
        return;
    if (event == 155) {
        if (static_cast<uint8>(m_nChainsawState - 1) > 1)
            return;
        m_nChainsawState = 2;
        m_nLastChainsawEventTimeMs = NowMs();
        return;
    }
    const float volume = EventVolume(event);
    if (event == 154) {
        if (static_cast<uint8>(m_nChainsawState) > 3 ||
            m_nChainsawState == 2)
            return;
        if (AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(
                10, this) == 0)
            RequestScratch(this, 40, 0, PositionOf(physical),
                           volume, 1.25f, 1.0f, 0.0f, 0x84, 0.0f,
                           physical, 10);
        m_nChainsawState = 1;
        m_nLastChainsawEventTimeMs = NowMs();
        return;
    }
    if (event != 153)
        return;
    if ((m_nChainsawState | 4) != 4)
        return;
    if (AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(
            9, this) == 0)
        RequestScratch(this, 40, 1, PositionOf(physical), volume,
                       0.66f, 1.0f, 0.0f, 0x84, 0.0f, physical,
                       9);
    m_nChainsawState = 0;
    m_nLastChainsawEventTimeMs = NowMs();
}

// 0x49928C
void CAEWeaponAudioEntity::ReportStealthKill(eWeaponType weapon,
                                             CPhysical* physical,
                                             int32 event) {
    if (static_cast<int32>(weapon) != WEAPONTYPE_KNIFE)
        return;
    if (!BankReady(143, 5))
        return;
    const float volume = EventVolume(event);
    RequestScratch(this, 5, 81, PositionOf(physical), volume - 6.0f,
                   1.0f, 0.0f, 1.0f, 0x84, 0.0f, physical, 13, -1,
                   true);
    if (!BankReady(39, 2))
        return;
    RequestScratch(this, 2, 47, PositionOf(physical), volume, 1.0f,
                   0.0f, 1.0f, 0x84, 0.0f, physical, 14, -1,
                   true);
}
