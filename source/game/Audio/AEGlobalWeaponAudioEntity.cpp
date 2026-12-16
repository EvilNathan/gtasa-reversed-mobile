// CAEGlobalWeaponAudioEntity — see AEGlobalWeaponAudioEntity.h
// for layout, provenance and integration conflicts.
// Reimplemented from the arm64 disassembly of the locked target
// build; address of each function is noted at its definition.
// Status: reversed, NOT yet verified on device.
//
// Quirks kept as observed (TERAMATI):
// - ProjectileFire advances m_nLastMissileFrequencyIndex before
//   the bank check, and a missing second bank is loaded
//   unconditionally while a missing first bank is skipped when
//   a loading tune is active. Weapons other than 19/20 return
//   silently. AddAudioEvent passes the literal 148 as the
//   ProjectileFire event.
// - UpdateParameters only acts on playPosition == -1 and only
//   clears the fog-horn/waterfall pointers; `this` is unused.
// - ServiceAmbientGunFire is a 6-state machine over function-
//   local statics (State/GunShots/Weapon/Delay/LastTime plus
//   five fixed positions). Starting ambient gunfire (state 0,
//   WeatherRegion 1) does not refresh LastTime; the re-pick
//   after the last shot does. The waterfall start check uses
//   distSq >= 10000 to bail, the stop check distSq <= 10000 to
//   keep playing (asymmetric at exactly 10000). Ambient sounds
//   are Initialise()d with rollOff/frequency 1.0 and then have
//   m_RollOffFactor/m_RelativeFrequency/m_Environment
//   overwritten before RequestNewSound. The local scratch
//   CAESound only has m_pPhysicalEntity cleared.

#include "AEGlobalWeaponAudioEntity.h"
#include "../Core/Timer.h" // CTimer::m_snTimeInMilliseconds,
                           // m_FrameCounter

#include <cmath>
#include <cstdlib>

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
    void ReportWeaponEvent(int32 event, eWeaponType weapon,
                           CPhysical* physical)
        asm("_ZN12CAudioEngine17ReportWeaponEventEi11eWeaponType"
            "P9CPhysical");
};
extern CAudioEngine AudioEngine asm("AudioEngine");

class CAESoundManager {
public:
    CAESound* RequestNewSound(CAESound* sound)
        asm("_ZN15CAESoundManager15RequestNewSoundEP8CAESound");
};
extern CAESoundManager AESoundManager asm("AESoundManager");

class CAEAudioUtility {
public:
    static int32 GetRandomNumberInRange(int32 min, int32 max)
        asm("_ZN15CAEAudioUtility22GetRandomNumberInRangeEii");
};

class CWeather {
public:
    static int16 WeatherRegion
        asm("_ZN8CWeather13WeatherRegionE");
    static float Foggyness_SF asm("_ZN8CWeather12Foggyness_SFE");
};

CVector FindPlayerCoors(int32 player) asm("_Z15FindPlayerCoorsi");

// CCamera (Core/Camera.h); only its CPlaceable position is read.
extern uint8 TheCamera[] asm("TheCamera");

// {1.08f, 1.0f, 0.92f} in the original .data @ 0x8688EC
// (TERAMATI).
extern float gfRocketFrequencyVariations[3]
    asm("gfRocketFrequencyVariations");

// Ambient loop sounds owned by ServiceAmbientGunFire; cleared
// by UpdateParameters on playPosition == -1 (TERAMATI).
extern CAESound* pFogHorn asm("pFogHorn");
extern CAESound* pWaterfall[3] asm("pWaterfall");

namespace {

template <typename T>
T& Field(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) +
                                 offset);
}

// CPlaceable position: matrix at +0x18, translation at
// matrix+0x30, or the inline vector at +0x08 when there is no
// matrix (TERAMATI).
CVector& PositionRef(void* entity) {
    void* matrix = Field<void*>(entity, 0x18);
    uint8* base = matrix ? static_cast<uint8*>(matrix) + 0x30
                         : static_cast<uint8*>(entity) + 0x08;
    return *reinterpret_cast<CVector*>(base);
}

float DistSq(CVector a, CVector b) {
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    const float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

// Ambient loop request in the original order: Initialise with
// rollOff/frequency/doppler 1.0, overwrite roll-off, frequency
// and environment (= 4, request-updates), then RequestNewSound.
CAESound* RequestAmbient(CAESound& scratch,
                         CAEGlobalWeaponAudioEntity* entity,
                         int16 slot, int16 sound, CVector position,
                         float volume, float rollOff,
                         float frequency) {
    scratch.Initialise(slot, sound, entity, position, volume,
                       1.0f, 1.0f, 1.0f, 0, 0, 0.0f, 0);
    scratch.m_RollOffFactor = rollOff;
    scratch.m_RelativeFrequency = frequency;
    scratch.m_Environment = 4;
    return AESoundManager.RequestNewSound(&scratch);
}

} // namespace

// 0x47262C
void CAEGlobalWeaponAudioEntity::AddAudioEvent(
    int32 event, eWeaponType weapon, CPhysical* physical) {
    if (!physical)
        return;
    switch (event) {
    case 145:
    case 149:
        WeaponFire(weapon, physical, event);
        break;
    case 146:
    case 147:
        WeaponReload(weapon, physical, event);
        break;
    case 148:
        ProjectileFire(weapon, physical, 148);
        break;
    default:
        break;
    }
}

// 0x47268C
void CAEGlobalWeaponAudioEntity::ProjectileFire(
    eWeaponType weapon, CPhysical* physical, int32 event) {
    if (static_cast<uint32>(weapon - 19) > 1)
        return;
    m_nLastMissileFrequencyIndex = static_cast<int8>(
        (m_nLastMissileFrequencyIndex + 1) % 3);
    const float volume =
        static_cast<float>(m_pAudioEventVolumes[event]) - 8.0f;
    const float frequency =
        gfRocketFrequencyVariations[m_nLastMissileFrequencyIndex];
    if ((AEAudioHardware.IsSoundBankLoaded(143, 5) & 0xFF) == 0) {
        if ((AudioEngine.IsLoadingTuneActive() & 0xFF) == 0)
            AEAudioHardware.LoadSoundBank(143, 5);
        return;
    }
    ScratchSound.Initialise(5, 68, this, PositionRef(physical),
                            volume, 3.0f, frequency, 1.0f, 0,
                            0x80, 0.02f, 0);
    ScratchSound.RegisterWithPhysicalEntity(
        reinterpret_cast<CEntity*>(physical));
    AESoundManager.RequestNewSound(&ScratchSound);
    if ((AEAudioHardware.IsSoundBankLoaded(138, 19) & 0xFF) ==
        0) {
        AEAudioHardware.LoadSoundBank(138, 19);
        return;
    }
    ScratchSound.Initialise(19, 26, this, PositionRef(physical),
                            volume, 3.0f, frequency * 1.25f,
                            1.0f, 0, 0x80, 0.02f, 0);
    ScratchSound.RegisterWithPhysicalEntity(
        reinterpret_cast<CEntity*>(physical));
    AESoundManager.RequestNewSound(&ScratchSound);
}

// 0x4728A4
void CAEGlobalWeaponAudioEntity::UpdateParameters(
    CAESound* sound, int16 playPosition) {
    if (playPosition != -1)
        return;
    if (pFogHorn == sound) {
        pFogHorn = nullptr;
        return;
    }
    for (int32 i = 0; i < 3; ++i) {
        if (pWaterfall[i] == sound) {
            pWaterfall[i] = nullptr;
            return;
        }
    }
}

// 0x473398
void CAEGlobalWeaponAudioEntity::PickAmbientGunFire(
    int32& gunShots, eWeaponType& weapon, int32& delay) {
    const int32 pick =
        CAEAudioUtility::GetRandomNumberInRange(0, 1);
    if (pick == 0) {
        gunShots = CAEAudioUtility::GetRandomNumberInRange(4, 14);
        weapon = static_cast<eWeaponType>(30);
        delay = CAEAudioUtility::GetRandomNumberInRange(90, 350);
    } else if (pick == 1) {
        gunShots = CAEAudioUtility::GetRandomNumberInRange(2, 4);
        weapon = static_cast<eWeaponType>(22);
        delay =
            CAEAudioUtility::GetRandomNumberInRange(500, 1200);
    }
    // Any other pick leaves all three outputs unchanged (quirk).
}

// 0x472904
void CAEGlobalWeaponAudioEntity::ServiceAmbientGunFire() {
    // Function-local statics, guard-initialised in this order
    // (TERAMATI); State/GunShots/Weapon/Delay are BSS zero.
    static uint32 LastTime = CTimer::m_snTimeInMilliseconds;
    static CVector vFogHornPosition(-2683.0f, 1445.0f, 37.0f);
    static CVector vFogHornPosition2(-2683.0f, 1804.0f, 69.0f);
    static CVector vWaterfallPosition1(2075.3f, 1925.9f, 13.0f);
    static CVector vWaterfallPosition2(2085.8f, 1905.5f, 11.3f);
    static CVector vWaterfallPosition3(2091.5f, 1888.9f, 11.1f);
    static int32 State;
    static int32 GunShots;
    static eWeaponType Weapon;
    static int32 Delay;

    CAESound scratch;
    scratch.m_pPhysicalEntity = nullptr;

    const uint32 now = CTimer::m_snTimeInMilliseconds;
    switch (State) {
    case 0: {
        if (CWeather::WeatherRegion == 3) {
            // Waterfall loops near vWaterfallPosition2.
            if (DistSq(PositionRef(TheCamera),
                       vWaterfallPosition2) >= 10000.0f)
                return;
            if ((AEAudioHardware.IsSoundBankLoaded(39, 2) &
                 0xFF) == 0)
                return;
            if (pWaterfall[0] || pWaterfall[1] || pWaterfall[2])
                return;
            pWaterfall[0] = RequestAmbient(
                scratch, this, 2, 3, vWaterfallPosition1, -3.0f,
                2.5f, 1.0f);
            pWaterfall[1] = RequestAmbient(
                scratch, this, 2, 3, vWaterfallPosition2, -3.0f,
                2.5f, 1.01f);
            pWaterfall[2] = RequestAmbient(
                scratch, this, 2, 3, vWaterfallPosition3, -3.0f,
                2.5f, 0.99f);
            State = 5;
            return;
        }
        if (CWeather::WeatherRegion != 1) {
            // Fog horn near vFogHornPosition.
            if (CWeather::WeatherRegion == 4)
                return;
            if (CWeather::Foggyness_SF < 0.5f)
                return;
            if ((static_cast<uint16>(CTimer::m_FrameCounter) &
                 0x3FF) != 0)
                return;
            if (DistSq(PositionRef(TheCamera),
                       vFogHornPosition) >= 4000000.0f)
                return;
            if ((AEAudioHardware.IsSoundBankLoaded(59, 0) &
                 0xFF) == 0)
                return;
            if (pFogHorn)
                return;
            pFogHorn = RequestAmbient(scratch, this, 17, 13,
                                      vFogHornPosition, 12.0f,
                                      60.0f, 1.0f);
            State = 2;
            LastTime = now;
            return;
        }
        // Ambient gunfire: place the dummy physical around the
        // camera and pick a weapon. LastTime is not refreshed.
        if ((static_cast<uint16>(CTimer::m_FrameCounter) &
             0x3FF) != 0)
            return;
        PositionRef(m_pGunFirePhysical) = PositionRef(TheCamera);
        const float angle =
            static_cast<float>(std::rand()) * 4.6566129e-10f *
            6.2831855f;
        const float radius =
            static_cast<float>(std::rand()) * 4.6566129e-10f *
                40.0f +
            40.0f;
        CVector& gunPosition = PositionRef(m_pGunFirePhysical);
        gunPosition.x += std::cos(angle) * radius;
        gunPosition.y += std::sin(angle) * radius;
        if (gunPosition.z > 20.0f)
            gunPosition.z = 20.0f;
        State = 1;
        PickAmbientGunFire(GunShots, Weapon, Delay);
        return;
    }
    case 1: {
        if (LastTime + static_cast<uint32>(Delay) > now)
            return;
        const CVector player = FindPlayerCoors(-1);
        if (std::sqrt(DistSq(player,
                             PositionRef(m_pGunFirePhysical))) <=
            24.0f) {
            State = 0;
            LastTime = now;
            return;
        }
        uint8& flags = Field<uint8>(m_pGunFirePhysical, 0x5A);
        flags = static_cast<uint8>((flags & 0xF8) | 6);
        AudioEngine.ReportWeaponEvent(145, Weapon,
                                      m_pGunFirePhysical);
        if (--GunShots == 0) {
            const int32 percent = static_cast<int32>(
                static_cast<float>(std::rand() & 0xFFFF) *
                1.5258789e-05f * 100.0f);
            if (percent > 39) {
                State = 0;
            } else {
                PickAmbientGunFire(GunShots, Weapon, Delay);
            }
            LastTime = now;
            return;
        }
        if (Weapon == static_cast<eWeaponType>(22)) {
            Delay = CAEAudioUtility::GetRandomNumberInRange(
                500, 1200);
        } else if (Weapon == static_cast<eWeaponType>(30)) {
            Delay =
                CAEAudioUtility::GetRandomNumberInRange(90, 450);
        }
        LastTime = now;
        return;
    }
    case 2:
        if (now <= LastTime + 5000)
            return;
        if (pFogHorn)
            pFogHorn->StopSound();
        State = 3;
        return;
    case 3:
        if (now <= LastTime + 6500)
            return;
        if ((AEAudioHardware.IsSoundBankLoaded(59, 0) & 0xFF) ==
            0)
            return;
        if (pFogHorn)
            return;
        pFogHorn = RequestAmbient(scratch, this, 17, 13,
                                  vFogHornPosition2, 12.0f, 60.0f,
                                  1.2f);
        State = 4;
        LastTime = now;
        return;
    case 4:
        if (now <= LastTime + 5000)
            return;
        if (pFogHorn)
            pFogHorn->StopSound();
        State = 0;
        return;
    case 5: {
        if (CWeather::WeatherRegion == 3 &&
            DistSq(PositionRef(TheCamera),
                   vWaterfallPosition2) <= 10000.0f)
            return;
        for (int32 i = 0; i < 3; ++i) {
            if (pWaterfall[i])
                pWaterfall[i]->StopSound();
        }
        State = 0;
        return;
    }
    default:
        return;
    }
}
