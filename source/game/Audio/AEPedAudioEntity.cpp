// CAEPedAudioEntity — see AEPedAudioEntity.h for layout,
// provenance and integration conflicts. Reimplemented from the
// arm64 disassembly of the locked target build; address of each
// function is noted at its definition. Status: reversed, NOT yet
// verified on device.
//
// Quirks kept as observed (TERAMATI):
// - Initialise does not clear m_pJetPackRoarSound,
//   m_fCurrentJetPackRoarVolume/Frequency or m_pGameEntity.
// - HandleFootstepEvent: after loading a not-yet-loaded surface
//   bank it falls through and still tries the concrete footstep.
// - AddAudioEvent event 119 second sound: z is an uninitialised
//   register when physical is null (x/y are zeroed).
// - HandlePedHit: weapon 4/8 with a ped physical and event
//   61..63 returns without playing anything; weapon 9 plays only
//   the second sound (bank slot 3).
// - Service calls m_ShirtFlapTwinLoopSound.StopSoundAndForget()
//   unconditionally when the flap volume is at/below -100.
// - PlayWindRush is an empty function (single ret).

#include "AEPedAudioEntity.h"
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
    const void* matrix = Field<const void*>(const_cast<void*>(entity), 0x18);
    const uint8* base = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : static_cast<const uint8*>(entity) + 0x08;
    return *reinterpret_cast<const CVector*>(base);
}

float EventVolume(int32 event) {
    return static_cast<float>(
        CAEAudioEntity::m_pAudioEventVolumes[event]);
}

// Current weapon type: int8 slot index at ped+0x8DC, 32-byte
// weapon slots from ped+0x730, type is the first int32 (TERAMATI).
int32 WeaponType(void* ped) {
    const int32 slot = Field<int8>(ped, 0x8DC);
    return Field<int32>(ped, slot * 32 + 0x730);
}

} // namespace

// --- Externals (original mangled names; not reversed yet) ---

class CAEAudioUtility {
public:
    static int32 GetRandomNumberInRange(int32 min, int32 max);
    static float AudioLog10(float value);
};

class CAEAudioHardware {
public:
    uint8 IsSoundBankLoaded(uint16 bank, int16 slot);
    void LoadSoundBank(uint16 bank, int16 slot);
};
extern CAEAudioHardware AEAudioHardware asm("AEAudioHardware");

class CAESoundManager {
public:
    CAESound* RequestNewSound(CAESound* sound);
    int16 AreSoundsOfThisEventPlayingForThisEntity(
        int16 event, CAEAudioEntity* entity);
    int16 AreSoundsOfThisEventPlayingForThisEntityAndPhysical(
        int16 event, CAEAudioEntity* entity, CPhysical* physical);
    int16 AreSoundsPlayingInBankSlot(int16 slot);
    void CancelSoundsInBankSlot(int16 slot, uint8 a);
    void CancelSoundsOwnedByAudioEntity(CAEAudioEntity* entity,
                                        uint8 a);
};
extern CAESoundManager AESoundManager asm("AESoundManager");

class CAudioEngine {
public:
    uint8 IsLoadingTuneActive();
    void ReportCollision(CEntity* entityA, CEntity* entityB,
                         uint8 surfaceA, uint8 surfaceB,
                         CVector& position, CVector* normal,
                         float volume, float factor, uint8 a,
                         uint8 b);
};
extern CAudioEngine AudioEngine asm("AudioEngine");

class SurfaceInfos_c {
public:
    uint8 IsAudioWater(uint32 surface);
    uint8 IsAudioConcrete(uint32 surface);
    uint8 IsAudioGrass(uint32 surface);
    uint8 IsAudioLongGrass(uint32 surface);
    uint8 IsAudioSand(uint32 surface);
    uint8 IsAudioGravel(uint32 surface);
    uint8 IsAudioWood(uint32 surface);
    uint8 IsAudioTile(uint32 surface);
    uint8 IsAudioMetal(uint32 surface);
};
extern SurfaceInfos_c g_surfaceInfos asm("g_surfaceInfos");

// Static in the original; the class itself is another worker's.
class CAECollisionAudioEntity {
public:
    static float GetSurfaceHardnessVolumeOffset(uint8 surface);
};

class CPed {
public:
    uint8 IsPlayer() const;
};

class CPedIntelligence {
public:
    uint8 GetUsingParachute() const;
};

struct RpClump;
void* RpAnimBlendClumpGetAssociation(RpClump* clump, const char* name);
CPed* FindPlayerPed(int32 player);

namespace {

// ScratchSound request shared by most handlers. When delay != 0
// the sound is tied to the audio event and expires after delay ms
// (TERAMATI in HandlePedSwing/HandlePedHit).
void RequestScratch(CAEPedAudioEntity* entity, int16 slot,
                    int16 sound, float volume, float frequency,
                    uint16 environment, float frequencyVariance,
                    int16 playTime, int32 delayEvent = 0,
                    uint32 delay = 0) {
    CAESound& scratch = entity->ScratchSound;
    scratch.Initialise(slot, sound, entity,
                       PositionOf(entity->m_pParentPed), volume,
                       1.0f, frequency, 1.0f, 0, environment,
                       frequencyVariance, playTime);
    scratch.RegisterWithPhysicalEntity(
        reinterpret_cast<CEntity*>(entity->m_pParentPed));
    if (delay != 0) {
        scratch.m_RelativeFrequency = 0.0f;
        scratch.m_FrequencyVariance = 0.0f;
        scratch.m_AudioEvent = delayEvent;
        scratch.m_ClientVariable = static_cast<float>(
            CTimer::m_snTimeInMilliseconds + delay);
        scratch.SetIndividualEnvironment(4, 1);
    }
    AESoundManager.RequestNewSound(&scratch);
}

bool BankLoaded(uint16 bank, int16 slot) {
    return (AEAudioHardware.IsSoundBankLoaded(bank, slot) & 0xFF) != 0;
}

// Bank 143 / slot 5 gate shared by swing/hit/jacked: load and
// bail out unless a loading tune is active.
bool WeaponsBankReady() {
    if (BankLoaded(143, 5))
        return true;
    if ((AudioEngine.IsLoadingTuneActive() & 0xFF) == 0)
        AEAudioHardware.LoadSoundBank(143, 5);
    return false;
}

void StopAndClear(CAESound*& sound) {
    if (sound) {
        sound->StopSoundAndForget();
        sound = nullptr;
    }
}

} // namespace

// 0x473428
void CAEPedAudioEntity::AddAudioEvent(int32 event, float volume,
                                      float frequency,
                                      CPhysical* physical,
                                      uint8 surface, int32 event2,
                                      uint32 delay) {
    if (!m_bInitialised || !m_pParentPed)
        return;
    switch (event) {
    case 54:
    case 55:
        HandleFootstepEvent(event, volume, frequency, surface);
        break;
    case 56:
    case 57:
        HandleSkateEvent(event, volume, frequency);
        break;
    case 58:
    case 59:
        HandleLandingEvent(event);
        break;
    case 60:
        HandlePedSwing(60, event2, delay);
        break;
    case 61:
    case 62:
    case 63:
    case 64:
    case 65:
    case 66:
    case 67:
    case 68:
        HandlePedHit(event, physical, surface, volume, delay);
        break;
    case 69:
    case 70:
    case 71:
    case 72:
    case 73:
        HandlePedJacked(event);
        break;
    case 74:
    case 75:
        HandleSwimSplash(event);
        break;
    case 76:
        HandleSwimWake(76);
        break;
    case 119: {
        if (!BankLoaded(39, 2))
            return;
        if (AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(
                119, this) != 0)
            return;
        volume += EventVolume(119);
        CAESound sound;
        CVector position = physical ? PositionOf(physical)
                                    : CVector{0.0f, 0.0f, 0.0f};
        sound.Initialise(2, 29, this, position, volume, 1.0f, 1.0f,
                         1.0f, 0, 0, 0.0f, 0);
        sound.m_RollOffFactor = 0.75f;
        sound.m_RelativeFrequency = frequency;
        sound.m_FrequencyVariance = 0.06f;
        sound.m_AudioEvent = 119;
        AESoundManager.RequestNewSound(&sound);
        if (AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(
                121, this) != 0)
            return;
        const int16 secondSound =
            static_cast<int16>(CAEAudioUtility::GetRandomNumberInRange(47, 49));
        // Quirk: z stays uninitialised when physical is null.
#pragma GCC diagnostic push
#if defined(__clang__)
#pragma clang diagnostic ignored "-Wuninitialized"
#else
#pragma GCC diagnostic ignored "-Wmaybe-uninitialized"
#endif
        float z;
        position = CVector{0.0f, 0.0f, z};
#pragma GCC diagnostic pop
        if (physical)
            position = PositionOf(physical);
        sound.Initialise(2, secondSound, this, position, volume,
                         1.0f, 1.0f, 1.0f, 0, 0, 0.0f, 0);
        sound.m_RollOffFactor = 0.75f;
        sound.m_RelativeFrequency = frequency;
        sound.m_FrequencyVariance = 0.06f;
        sound.m_AudioEvent = 121;
        AESoundManager.RequestNewSound(&sound);
        break;
    }
    default:
        break;
    }
}

// 0x4736DC
void CAEPedAudioEntity::HandleFootstepEvent(int32 event, float volume,
                                            float frequency,
                                            uint8 surface) {
    if (Field<uint8>(m_pParentPed, 0x585) & 0x2)
        return;
    volume += EventVolume(event) +
              static_cast<float>(
                  CAEAudioUtility::GetRandomNumberInRange(-3, 3));
    auto playConcrete = [this, volume, frequency]() {
        if (BankLoaded(0, 41)) {
            RequestScratch(
                this, 41,
                static_cast<int16>(
                    CAEAudioUtility::GetRandomNumberInRange(1, 5)),
                volume, frequency, 0xA0, 0.0588f, 0);
        } else {
            AEAudioHardware.LoadSoundBank(0, 41);
        }
    };
    if (FindPlayerPed(-1) != m_pParentPed) {
        if (!BankLoaded(0, 41)) {
            AEAudioHardware.LoadSoundBank(0, 41);
            return;
        }
        volume -= 3.0f;
        RequestScratch(
            this, 41,
            static_cast<int16>(
                CAEAudioUtility::GetRandomNumberInRange(1, 5)),
            volume, frequency, 0xA0, 0.0588f, 0);
        return;
    }
    const uint8 parentSurface = Field<uint8>(m_pParentPed, 0xEA);
    if ((g_surfaceInfos.IsAudioWater(surface) & 0xFF) != 0 ||
        (g_surfaceInfos.IsAudioWater(parentSurface) & 0xFF) != 0) {
        if (BankLoaded(128, 32)) {
            RequestScratch(
                this, 32,
                static_cast<int16>(
                    CAEAudioUtility::GetRandomNumberInRange(0, 4)),
                volume, frequency, 0xA0, 0.0588f, 50);
        } else {
            AEAudioHardware.LoadSoundBank(128, 32);
            playConcrete(); // fallthrough quirk
        }
        return;
    }
    if ((g_surfaceInfos.IsAudioConcrete(parentSurface) & 0xFF) != 0) {
        playConcrete();
        return;
    }
    // Surface banks in slot 30; a missing bank is loaded (after
    // cancelling a nearly-finished slot) and the concrete
    // footstep is still attempted (fallthrough quirk).
    auto surfaceBank = [this, volume, frequency, &playConcrete](
                           uint16 bank, int32 maxSound) {
        if (BankLoaded(bank, 30)) {
            RequestScratch(
                this, 30,
                static_cast<int16>(
                    CAEAudioUtility::GetRandomNumberInRange(0, maxSound)),
                volume, frequency, 0xA0, 0.0588f, 0);
        } else {
            const int16 playing =
                AESoundManager.AreSoundsPlayingInBankSlot(30);
            if (static_cast<uint16>(playing - 1) <= 1)
                AESoundManager.CancelSoundsInBankSlot(30, 0);
            AEAudioHardware.LoadSoundBank(bank, 30);
            playConcrete();
        }
    };
    if ((g_surfaceInfos.IsAudioGrass(parentSurface) & 0xFF) != 0 ||
        (g_surfaceInfos.IsAudioLongGrass(parentSurface) & 0xFF) != 0)
        surfaceBank(1, 4);
    else if ((g_surfaceInfos.IsAudioSand(parentSurface) & 0xFF) != 0)
        surfaceBank(4, 3);
    else if ((g_surfaceInfos.IsAudioGravel(parentSurface) & 0xFF) != 0)
        surfaceBank(2, 4);
    else if ((g_surfaceInfos.IsAudioWood(parentSurface) & 0xFF) != 0)
        surfaceBank(6, 4);
    else if ((g_surfaceInfos.IsAudioTile(parentSurface) & 0xFF) != 0)
        surfaceBank(5, 4);
    else if ((g_surfaceInfos.IsAudioMetal(parentSurface) & 0xFF) != 0)
        surfaceBank(3, 4);
    else
        playConcrete();
}

// 0x473C34
void CAEPedAudioEntity::HandleSkateEvent(int32 event, float volume,
                                         float frequency) {
    if (Field<uint8>(m_pParentPed, 0x585) & 0x2)
        return;
    const int32 random = CAEAudioUtility::GetRandomNumberInRange(-3, 3);
    if (!BankLoaded(0, 41)) {
        AEAudioHardware.LoadSoundBank(0, 41);
        return;
    }
    volume += EventVolume(event) + static_cast<float>(random);
    RequestScratch(this, 41, event == 56 ? 7 : 8, volume, frequency,
                   0x80, 0.0588f, 0);
}

// 0x473D78
void CAEPedAudioEntity::HandleLandingEvent(int32 event) {
    if (Field<uint8>(m_pParentPed, 0x585) & 0x2)
        return;
    float volume = EventVolume(event);
    const uint8 parentSurface = Field<uint8>(m_pParentPed, 0xEA);
    if ((g_surfaceInfos.IsAudioWater(parentSurface) & 0xFF) != 0) {
        if (!BankLoaded(128, 32)) {
            AEAudioHardware.LoadSoundBank(128, 32);
            return;
        }
        RequestScratch(
            this, 32,
            static_cast<int16>(
                CAEAudioUtility::GetRandomNumberInRange(0, 4)),
            fmaxf(volume, 0.0f), 1.0f, 0xA0, 0.0588f, 50);
    } else {
        if (!BankLoaded(0, 41)) {
            AEAudioHardware.LoadSoundBank(0, 41);
            return;
        }
        RequestScratch(this, 41, event == 58 ? 6 : 0, volume, 1.0f,
                       0xA0, 0.0588f, 0);
    }
}

// 0x473EF4
void CAEPedAudioEntity::HandlePedSwing(int32 event, int32 weaponEvent,
                                       uint32 delay) {
    const int32 weapon = WeaponType(m_pParentPed);
    if (!WeaponsBankReady())
        return;
    int16 sound = -1;
    float volumeOffset = 0.0f;
    float frequency = 1.0f;
    switch (weapon) {
    case 0: case 1: case 9: case 14: case 16: case 17: case 18:
    case 22: case 23: case 24: case 25: case 26: case 27: case 28:
    case 29: case 30: case 31: case 32: case 33: case 34:
    case 37: case 38: case 39: case 40: case 41: case 42: case 43:
    case 44: case 45:
        frequency = 0.84f;
        sound = 87;
        volumeOffset = -6.0f;
        break;
    case 2:
    case 15:
        sound = 47;
        break;
    case 3:
    case 7:
        frequency = 0.84f;
        sound = 86;
        break;
    case 4:
    case 8:
        sound = 88;
        volumeOffset = -3.0f;
        break;
    case 5:
    case 6:
        frequency = 0.67f;
        sound = 86;
        break;
    case 10:
    case 11:
    case 12:
    case 13:
        frequency = 0.84f;
        sound = 86;
        volumeOffset = -6.0f;
        break;
    default:
        break;
    }
    if (weaponEvent >= 64 && weaponEvent < 67) {
        volumeOffset = -6.0f;
        sound = 87;
        frequency = 0.84f;
    } else if (weaponEvent >= 67 && weaponEvent < 69) {
        volumeOffset = -2.0f;
        sound = 87;
        frequency = 0.84f;
    } else if (sound < 0) {
        return;
    }
    RequestScratch(this, 5, sound, volumeOffset + EventVolume(event),
                   frequency, 0x80, 0.04f, 0, event, delay);
}

// 0x474114
void CAEPedAudioEntity::HandlePedHit(int32 event, CPhysical* physical,
                                     uint8 surface, float volume,
                                     uint32 delay) {
    const int32 weapon = WeaponType(m_pParentPed);
    if (!WeaponsBankReady())
        return;
    const float baseVolume = EventVolume(event) + volume;
    float frequencyVariance = 0.0588f;
    int16 sound1;
    switch (weapon) {
    case 0: case 44: case 45: sound1 = 58; break;
    case 2: sound1 = 48; break;
    case 3: sound1 = 35; break;
    case 4: sound1 = 57; frequencyVariance = 0.03f; break;
    case 5: sound1 = 34; break;
    case 6: sound1 = 75; break;
    case 7: sound1 = 67; break;
    case 8: sound1 = 56; break;
    case 10: case 11: case 12: case 13: sound1 = 50; break;
    case 14: sound1 = 54; frequencyVariance = 0.07f; break;
    case 15: sound1 = 46; break;
    case 9: case 19: case 20: case 21: case 35: case 36:
        sound1 = -1;
        break;
    default:
        sound1 = (weapon >= 1 && weapon <= 43) ? 44 : -1;
        break;
    }
    int16 sound2 = surface;
    int16 slot2 = 5;
    float volumeOffset1 = 0.0f;
    float volumeOffset2 = -3.0f;
    bool playFirst = true;
    if (physical && (Field<uint8>(physical, 0x5A) & 0x7) == 3) {
        switch (event) {
        case 61:
        case 62:
        case 63:
            volumeOffset2 = -9.0f;
            if (weapon == 4 || weapon == 8)
                return; // quirk: nothing plays
            if (weapon == 9) {
                if (!BankLoaded(27, 3))
                    return;
                sound2 = static_cast<int16>(
                    CAEAudioUtility::GetRandomNumberInRange(7, 9));
                slot2 = 3;
                playFirst = false;
            } else if (weapon == 14) {
                sound2 = -1;
            } else if (event == 63) {
                sound2 = 82;
                volumeOffset1 = weapon == 5 ? -10.0f : -15.0f;
                volumeOffset2 = -6.0f;
            } else {
                sound2 = static_cast<int16>(
                    CAEAudioUtility::GetRandomNumberInRange(
                        event == 61 ? 40 : 36, event == 61 ? 43 : 39));
                volumeOffset1 = weapon == 1 ? 1.0f
                                : weapon == 5 ? -10.0f : -15.0f;
            }
            break;
        case 64:
            playFirst = false;
            volumeOffset2 = -9.0f; // sound2 stays = surface
            break;
        case 65:
        case 67:
            sound2 = static_cast<int16>(
                CAEAudioUtility::GetRandomNumberInRange(40, 43));
            sound1 = 58;
            break;
        case 66:
            sound2 = static_cast<int16>(
                CAEAudioUtility::GetRandomNumberInRange(36, 39));
            sound1 = 58;
            break;
        case 68:
            sound2 = static_cast<int16>(
                CAEAudioUtility::GetRandomNumberInRange(59, 62));
            playFirst = false;
            break;
        default:
            sound2 = -1;
            break;
        }
    } else if (event >= 61 && event <= 68) {
        CVector position = PositionOf(m_pParentPed);
        if (event <= 67) {
            volumeOffset1 =
                CAECollisionAudioEntity::GetSurfaceHardnessVolumeOffset(
                    surface);
            AudioEngine.ReportCollision(
                reinterpret_cast<CEntity*>(m_pParentPed),
                reinterpret_cast<CEntity*>(physical), 62, surface,
                position, nullptr, 1.0f, 1.0f, 1, 0);
            sound2 = -1;
            if (event >= 65)
                sound1 = 58;
        } else {
            AudioEngine.ReportCollision(
                reinterpret_cast<CEntity*>(m_pParentPed),
                reinterpret_cast<CEntity*>(physical), 62, surface,
                position, nullptr, 1.0f, 1.0f, 1, 0);
            return;
        }
    } else {
        sound2 = -1;
    }
    if (playFirst && sound1 >= 0)
        RequestScratch(this, 5, sound1, baseVolume + volumeOffset1,
                       1.0f, 0x80, frequencyVariance, 0, event, delay);
    if (sound2 >= 0)
        RequestScratch(this, slot2, sound2, baseVolume + volumeOffset2,
                       1.0f, 0x80, 0.0588f, 0, event, delay);
}

// 0x47477C
void CAEPedAudioEntity::HandlePedJacked(int32 event) {
    if (!WeaponsBankReady())
        return;
    const float volume = EventVolume(event);
    const uint32 now = CTimer::m_snTimeInMilliseconds;
    int16 firstSound = -1;
    int16 secondSound = -1;
    uint32 firstTime = now;
    uint32 secondTime = now;
    uint32 thirdTime = now;
    switch (event) {
    case 69:
        secondSound = static_cast<int16>(
            CAEAudioUtility::GetRandomNumberInRange(40, 43));
        firstSound = 58;
        firstTime = now + 500;
        secondTime = firstTime;
        thirdTime = now + 2133;
        break;
    case 70:
        secondSound = static_cast<int16>(
            CAEAudioUtility::GetRandomNumberInRange(36, 39));
        firstSound = 50;
        firstTime = now + 933;
        secondTime = firstTime;
        thirdTime = now + 2633;
        break;
    case 71:
        secondSound = static_cast<int16>(
            CAEAudioUtility::GetRandomNumberInRange(40, 43));
        secondTime = now + 900;
        thirdTime = now + 2800;
        break;
    case 72:
        secondSound = static_cast<int16>(
            CAEAudioUtility::GetRandomNumberInRange(40, 43));
        firstSound = 58;
        firstTime = now + 33;
        secondTime = firstTime;
        thirdTime = now + 366;
        break;
    case 73:
        secondSound = static_cast<int16>(
            CAEAudioUtility::GetRandomNumberInRange(36, 39));
        secondTime = now + 266;
        thirdTime = now + 833;
        break;
    default:
        break;
    }
    auto play = [this, event, volume](int16 slot, int16 sound,
                                      uint32 clientTime) {
        CAESound& scratch = ScratchSound;
        scratch.Initialise(slot, sound, this,
                           PositionOf(m_pParentPed), volume, 2.0f,
                           0.0f, 1.0f, 0, 0x84, 0.0f, 0);
        scratch.RegisterWithPhysicalEntity(
            reinterpret_cast<CEntity*>(m_pParentPed));
        scratch.m_AudioEvent = event;
        scratch.m_ClientVariable = static_cast<float>(clientTime);
        AESoundManager.RequestNewSound(&scratch);
    };
    if (firstSound >= 0)
        play(5, firstSound, firstTime);
    if (secondSound >= 0)
        play(5, secondSound, secondTime);
    if (BankLoaded(0, 41))
        play(41, 0, thirdTime);
    else
        AEAudioHardware.LoadSoundBank(0, 41);
}

// 0x474AC0
void CAEPedAudioEntity::HandleSwimSplash(int32 event) {
    if (!BankLoaded(128, 32)) {
        AEAudioHardware.LoadSoundBank(128, 32);
        return;
    }
    const uint16 last = static_cast<uint16>(m_nLastSwimSplashSoundID);
    const int16 sound = last + 1 > 4 ? 0 : static_cast<int16>(last + 1);
    m_nLastSwimSplashSoundID = sound;
    ScratchSound.Initialise(32, sound, this, PositionOf(m_pParentPed),
                            EventVolume(event), 1.0f, 1.0f, 1.0f, 0,
                            0, 0.0f, 0);
    ScratchSound.m_FrequencyVariance = 0.0588f;
    ScratchSound.SetIndividualEnvironment(128, 1);
    ScratchSound.RegisterWithPhysicalEntity(
        reinterpret_cast<CEntity*>(m_pParentPed));
    AESoundManager.RequestNewSound(&ScratchSound);
}

// 0x474BC8
void CAEPedAudioEntity::HandleSwimWake(int32 event) {
    if (AESoundManager
            .AreSoundsOfThisEventPlayingForThisEntityAndPhysical(
                static_cast<int16>(event), this,
                reinterpret_cast<CPhysical*>(m_pParentPed)) == 0) {
        if (!BankLoaded(39, 2)) {
            if ((AudioEngine.IsLoadingTuneActive() & 0xFF) == 0)
                AEAudioHardware.LoadSoundBank(39, 2);
            return; // trigger time not updated
        }
        ScratchSound.Initialise(2, 3, this, PositionOf(m_pParentPed),
                                EventVolume(event) - 20.0f, 1.0f,
                                1.0f, 1.0f, 0, 0, 0.0f, 0);
        ScratchSound.m_RelativeFrequency = 0.75f;
        ScratchSound.m_Environment = 0x84;
        ScratchSound.m_AudioEvent = event;
        ScratchSound.RegisterWithPhysicalEntity(
            reinterpret_cast<CEntity*>(m_pParentPed));
        AESoundManager.RequestNewSound(&ScratchSound);
    }
    m_nLastSwimWakeTriggerTimeMs = CTimer::m_snTimeInMilliseconds;
}

// 0x474D0C
void CAEPedAudioEntity::UpdateParameters(CAESound* sound,
                                         int16 playPosition) {
    if (sound == m_pJetPackGasSound || sound == m_pJetPackThrustSound ||
        sound == m_pJetPackRoarSound) {
        if (playPosition == -1) {
            if (sound == m_pJetPackGasSound)
                m_pJetPackGasSound = nullptr;
            else if (sound == m_pJetPackThrustSound)
                m_pJetPackThrustSound = nullptr;
            else
                m_pJetPackRoarSound = nullptr;
        } else if (m_pParentPed) {
            sound->SetPosition(PositionOf(m_pParentPed));
        }
        return;
    }
    if (sound == m_pWindRushSound) {
        if (playPosition == -1)
            m_pWindRushSound = nullptr;
        return;
    }
    if (playPosition < 0)
        return;
    const int32 event = sound->m_AudioEvent;
    if ((event >= 60 && event < 69) || (event >= 69 && event < 74)) {
        if (CTimer::m_snTimeInMilliseconds >=
            static_cast<uint32>(sound->m_ClientVariable))
            sound->m_RelativeFrequency = 1.0f;
    } else if (event == 76) {
        const float target = EventVolume(76);
        if (CTimer::m_snTimeInMilliseconds >
            m_nLastSwimWakeTriggerTimeMs + 100) {
            if (sound->m_EmittedVolume > target - 20.0f)
                sound->m_EmittedVolume =
                    fmaxf(sound->m_EmittedVolume - 0.6f, target - 20.0f);
            else {
                sound->StopSoundAndForget();
                m_nLastSwimWakeTriggerTimeMs = 0;
            }
        } else if (sound->m_EmittedVolume < target) {
            sound->m_EmittedVolume =
                fminf(sound->m_EmittedVolume + 0.6f, target);
        }
    }
}

// 0x474EBC
void CAEPedAudioEntity::Initialise(CEntity* entity) {
    m_nLastSwimWakeTriggerTimeMs = 0;
    m_fCurrentJetPackThrustVolume = -100.0f;
    m_fCurrentJetPackGasVolume = -100.0f;
    m_pWindRushSound = nullptr;
    m_fCurrentWindRushVolume = -100.0f;
    m_fCurrentShirtFlapVolume = -100.0f;
    m_pParentPed = reinterpret_cast<CPed*>(entity);
    m_nLastSwimSplashSoundID = 0;
    m_bJetPackOn = 0;
    m_pJetPackThrustSound = nullptr;
    m_pJetPackGasSound = nullptr;
    m_bInitialised = 1;
    // Quirk: roar sound/volume/frequency are not reset.
}

// 0x474EF4
void CAEPedAudioEntity::Terminate() {
    m_bInitialised = 0;
    m_pParentPed = nullptr;
    StopAndClear(m_pJetPackThrustSound);
    StopAndClear(m_pJetPackGasSound);
    StopAndClear(m_pJetPackRoarSound);
    AESoundManager.CancelSoundsOwnedByAudioEntity(this, 1);
    if (m_ShirtFlapTwinLoopSound.m_bCurrentlyInUse)
        m_ShirtFlapTwinLoopSound.StopSoundAndForget();
}

// 0x474F74
void CAEPedAudioEntity::StopJetPackSound() {
    StopAndClear(m_pJetPackThrustSound);
    StopAndClear(m_pJetPackGasSound);
    StopAndClear(m_pJetPackRoarSound);
}

// 0x474FC0
void CAEPedAudioEntity::Service() {
    if ((m_pParentPed->IsPlayer() & 0x1) == 0)
        return;
    void* ped = m_pParentPed;
    void* attached = Field<void*>(ped, 0x150);
    const bool active =
        !((attached && (Field<uint8>(attached, 0x5A) & 0x7) == 2) ||
          (Field<uint8>(ped, 0x585) & 0x1));
    float volume = -100.0f;
    float frequency = 1.0f;
    if (Field<int32>(ped, 0x54C) == 50) {
        void* vehicle = Field<void*>(ped, 0x708);
        if (vehicle &&
            (Field<int32>(vehicle, 0x734) == 9 ||
             (Field<int32>(vehicle, 0x734) == 0 &&
              (Field<uint8 (*)(void*)>(Field<void*>(vehicle, 0), 0x140)(
                   vehicle) &
               0x1)))) {
            const CVector& velocity = Field<CVector>(vehicle, 0x68);
            const float speed = sqrtf(velocity.x * velocity.x +
                                      velocity.y * velocity.y +
                                      velocity.z * velocity.z);
            if (speed > 0.0f) {
                frequency = fminf(speed, 1.0f);
                volume = (Field<uint8>(vehicle, 0x22C) == 2 ? -17.0f
                                                             : -10.0f) +
                         20.0f * CAEAudioUtility::AudioLog10(frequency);
                frequency = 0.8f + frequency * 0.4f;
            }
        }
    }
    void* intelligence = Field<void*>(ped, 0x538);
    const bool usingParachute =
        intelligence &&
        (reinterpret_cast<CPedIntelligence*>(intelligence)
             ->GetUsingParachute() &
         0x1);
    float accel = 0.0f;
    float decel = 0.0f;
    if (active) {
        const CVector& velocity = Field<CVector>(ped, 0x68);
        const float speed = sqrtf(velocity.x * velocity.x +
                                  velocity.y * velocity.y +
                                  velocity.z * velocity.z) /
                            0.7f;
        if (usingParachute) {
            volume = -7.0f;
            void* clump = Field<void*>(ped, 0x20);
            void* assoc = RpAnimBlendClumpGetAssociation(
                static_cast<RpClump*>(clump), "FALL_SkyDive_accel");
            accel = fmaxf(
                fminf(assoc ? Field<float>(assoc, 0x30) : 0.0f, 1.0f),
                0.0f);
            assoc = RpAnimBlendClumpGetAssociation(
                static_cast<RpClump*>(clump), "Para_decel");
            decel = fmaxf(
                fminf(assoc ? Field<float>(assoc, 0x30) : 0.0f, 1.0f),
                0.0f);
        } else {
            volume = -16.0f;
            frequency = speed < 0.5f ? 0.0f : 2.0f * (speed - 0.5f);
        }
        frequency = fmaxf(fminf(frequency, 1.0f), 0.0f);
        volume += 20.0f * CAEAudioUtility::AudioLog10(frequency);
        frequency = frequency * 0.8f + 0.8f;
    }
    const float target = volume + 4.0f * accel - 6.0f * decel;
    float current = m_fCurrentShirtFlapVolume;
    if (target > current)
        current = fminf(current + 5.0f, target);
    else if (target < current)
        current = fmaxf(current - 2.0f, target);
    if (target < -20.0f && current < -20.0f)
        current = target;
    m_fCurrentShirtFlapVolume = current;
    if (current > -100.0f)
        PlayShirtFlap(current, frequency + accel * 0.5f * frequency);
    else
        m_ShirtFlapTwinLoopSound.StopSoundAndForget();
}

// 0x475294
void CAEPedAudioEntity::PlayShirtFlap(float volume, float frequency) {
    CAESound unused; // local in the original, only destructed
    (void)unused;
    if (m_ShirtFlapTwinLoopSound.m_bCurrentlyInUse) {
        m_ShirtFlapTwinLoopSound.UpdateTwinLoopSound(
            PositionOf(m_pParentPed), volume, frequency);
    } else {
        m_ShirtFlapTwinLoopSound.Initialise(5, 19, 20, this, 200, 1000,
                                           -1, -1);
        m_ShirtFlapTwinLoopSound.PlayTwinLoopSound(
            PositionOf(m_pParentPed), volume, frequency, 2.0f, 1.0f,
            0);
    }
}

// 0x47537C
void CAEPedAudioEntity::TurnOnJetPack() {
    if (!m_pParentPed || m_bJetPackOn || m_pJetPackGasSound ||
        m_pJetPackThrustSound || m_pJetPackRoarSound)
        return;
    m_bJetPackOn = 1;
    m_fCurrentJetPackThrustVolume = -100.0f;
    m_fCurrentJetPackGasVolume = -100.0f;
    m_fCurrentJetPackRoarVolume = 2.0f;
    m_fCurrentJetPackRoarFrequency = 0.4f;
    auto play = [this](int16 slot, int16 sound) {
        ScratchSound.Initialise(slot, sound, this,
                                PositionOf(m_pParentPed), -100.0f,
                                1.0f, 1.0f, 1.0f, 0, 0, 0.0f, 0);
        ScratchSound.m_RelativeFrequency = 1.0f;
        ScratchSound.m_Environment = 4;
        return AESoundManager.RequestNewSound(&ScratchSound);
    };
    m_pJetPackThrustSound = play(19, 26);
    m_pJetPackGasSound = play(5, 10);
    m_pJetPackRoarSound = play(0, 0);
}

// 0x47554C
void CAEPedAudioEntity::TurnOffJetPack() {
    StopJetPackSound();
    m_bJetPackOn = 0;
}

// 0x47559C
void CAEPedAudioEntity::UpdateJetPack(float thrust, float time) {
    if (!m_bJetPackOn || !m_pJetPackGasSound || !m_pJetPackThrustSound ||
        !m_pJetPackRoarSound)
        return;
    if (thrust > 0.5f) {
        m_fCurrentJetPackThrustVolume =
            fminf(m_fCurrentJetPackThrustVolume + 15.0f, -15.0f);
        m_fCurrentJetPackGasVolume =
            fmaxf(m_fCurrentJetPackGasVolume - 7.1f, -100.0f);
        m_fCurrentJetPackRoarVolume =
            fminf(m_fCurrentJetPackRoarVolume + 0.3f, 11.0f);
        m_fCurrentJetPackRoarFrequency =
            fminf(m_fCurrentJetPackRoarFrequency + 0.031f, 0.71f);
    } else {
        m_fCurrentJetPackThrustVolume =
            fmaxf(m_fCurrentJetPackThrustVolume - 5.0f, -100.0f);
        m_fCurrentJetPackGasVolume =
            fminf(m_fCurrentJetPackGasVolume + 6.0f, -17.0f);
        m_fCurrentJetPackRoarVolume =
            fmaxf(m_fCurrentJetPackRoarVolume - 0.3f, 2.0f);
        m_fCurrentJetPackRoarFrequency =
            fmaxf(m_fCurrentJetPackRoarFrequency - 0.031f, 0.4f);
    }
    const float sine = fabsf(sinf(time));
    m_pJetPackThrustSound->m_EmittedVolume =
        m_fCurrentJetPackThrustVolume;
    m_pJetPackThrustSound->m_RelativeFrequency = 1.0f - 0.07f * sine;
    m_pJetPackGasSound->m_EmittedVolume = m_fCurrentJetPackGasVolume;
    m_pJetPackGasSound->m_RelativeFrequency = 0.56f;
    m_pJetPackRoarSound->m_EmittedVolume = m_fCurrentJetPackRoarVolume;
    m_pJetPackRoarSound->m_RelativeFrequency =
        m_fCurrentJetPackRoarFrequency * (1.0f + 0.2f * sine);
}

// 0x475774 — empty in the original.
void CAEPedAudioEntity::PlayWindRush(float, float) {}

// 0x559228
void CAEPedAudioEntity::StaticInitialise() {
    AEAudioHardware.LoadSoundBank(0, 41);
    AEAudioHardware.LoadSoundBank(128, 32);
}
