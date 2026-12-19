// CAEWeatherAudioEntity — see AEWeatherAudioEntity.h.
// Reimplemented from the arm64 disassembly of the locked target
// build, 0x4994A0..0x49A910 plus 0x559508. Status: reversed,
// NOT verified.
#include "AEWeatherAudioEntity.h"

#include <algorithm> // std::min/std::max (fminnm/fmaxnm in the original)
#include <cmath>     // log10f/powf/sinf/cosf/fabs (PLT in the original)

#include "../Core/Camera.h" // TheCamera, CMatrix, CEntity
#include "../Core/World.h"  // CWorld::ProcessLineOfSight, CColPoint
#include "AEAudioHardware.h" // CAEAudioHardware, AEAudioHardware
#include "AEAudioUtility.h"  // CAEAudioUtility
#include "AESoundManager.h"  // CAESoundManager, AESoundManager

// Minimal declarations for TUs whose headers cannot be included
// here (Renderer/Weather.h defines a placeholder
// CAEWeatherAudioEntity; see the header note). Mangled names
// TERAMATI via PLT/GOT relocations in the locked build.
class CGame {
public:
    static int32 currArea; // 0xBC2418
};

class CWeather {
public:
    static float Rain;              // 0xD21720
    static float WindClipped;       // 0xD21738
    static int32 LightningDuration; // 0xD21764, read as uint32 below
};

class CCullZones {
public:
    static bool CamNoRain();    // 0x6F4568
    static bool PlayerNoRain(); // 0x6F457C
};

class CPed;
CPed* FindPlayerPed(int32 player); // 0x4EFAE0

// 0x8853C4, 3 floats {1.15, 1.0, 0.85} (TERAMATI). Owning TU
// BELUM TERBUKTI; declared extern, not defined here.
extern float gfThunderFrequencyVariations[];

// File-scope statics of the original TU (TERAMATI addresses and
// initial values; .data, writable in the original).
static float fWindRatioLowerRange[3][2] = { // 0x8853D8
    {0.0f, 0.0f}, {0.3f, 0.4f}, {1.0001f, 0.5f}};
static float fWindRatioUpperRange[3][2] = { // 0x8853F0
    {0.0f, 0.5f}, {0.3f, 1.0f}, {1.0001f, 1.0f}};
static bool sbWindOffset = true;   // 0x885408, init 1
static float sfOldFreqLeft = 1.0f; // 0x88540C, init 1
static float sfWindOffset;         // 0xBB65F0, BSS
static float sfWindFreq;           // 0xBB65F4, BSS

float CAEWeatherAudioEntity::m_sfRainVolume = -100.0f; // 0x8853D0
int16 CAEWeatherAudioEntity::m_snLastRainDropSoundID = 2; // 0x8853D4
CAETwinLoopSoundEntity CAEWeatherAudioEntity::m_sRainSoundL; // 0xBB6448
CAETwinLoopSoundEntity CAEWeatherAudioEntity::m_sRainSoundR; // 0xBB6510

namespace {
// Stereo pair used by every looping weather sound (TERAMATI
// constants; left is -0.906 in the original).
// constexpr: constant-initialized, tidak bergantung dynamic
// init (init_array di-neuter di device-test; batch35 wave89).
constexpr CVector kLeftPos(-0.906f, 0.423f, 0.0f);
constexpr CVector kRightPos(0.906f, 0.423f, 0.0f);
} // namespace

// 0x559508.
void CAEWeatherAudioEntity::StaticInitialise() {
    AEAudioHardware.LoadSoundBank(105, 6);
}

// 0x4994A0. The in-use flags are read before the volume store in
// the original; the observable order is the same.
void CAEWeatherAudioEntity::StaticReset() {
    m_sfRainVolume = -100.0f;
    if (m_sRainSoundL.m_bCurrentlyInUse)
        m_sRainSoundL.StopSoundAndForget();
    if (m_sRainSoundR.m_bCurrentlyInUse)
        m_sRainSoundR.StopSoundAndForget();
}

// 0x4994F8. City noise (event 3), wind (events 4/5) looping
// sounds are (re)requested while outdoors; then the rain twin
// loops slew m_sfRainVolume towards its target by 0.5 per call
// and are stopped once it has faded to -50 with no rain target.
// Raindrop one-shots ride on the twin-loop swap frame; their
// m_AudioEvent is left at Initialise's -1 and m_Environment is
// patched to 3 after Initialise (quirks, TERAMATI). If the left
// rain bank is not loaded yet, Service returns after requesting
// the load without touching the right loop (quirk).
void CAEWeatherAudioEntity::Service() {
    CAESound sound;
    sound.m_pPhysicalEntity = nullptr;

    if (CGame::currArea == 0) {
        if (!AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(3,
                                                                     this)) {
            if (AEAudioHardware.IsSoundBankLoaded(59, 0)) {
                sound.Initialise(0, 0, this, kLeftPos, -50.0f, 1.0f, 1.0f,
                                 1.0f, 0, 0x1005, 0.0f, 0);
                sound.m_AudioEvent = 3;
                AESoundManager.RequestNewSound(&sound);
                sound.Initialise(0, 0, this, kRightPos, -50.0f, 1.0f, 1.0f,
                                 1.0f, 0, 0x1025, 0.0f, 50);
                sound.m_AudioEvent = 3;
                AESoundManager.RequestNewSound(&sound);
            } else {
                AEAudioHardware.LoadSoundBank(59, 0);
            }
        }
        if (!AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(4,
                                                                     this)) {
            if (AEAudioHardware.IsSoundBankLoaded(59, 0)) {
                sound.Initialise(0, 29, this, kLeftPos, -50.0f, 1.0f, 1.0f,
                                 1.0f, 0, 0x1005, 0.0f, 0);
                sound.m_AudioEvent = 4;
                AESoundManager.RequestNewSound(&sound);
            } else {
                AEAudioHardware.LoadSoundBank(59, 0);
            }
        }
        if (!AESoundManager.AreSoundsOfThisEventPlayingForThisEntity(5,
                                                                     this)) {
            if (AEAudioHardware.IsSoundBankLoaded(59, 0)) {
                sound.Initialise(0, 30, this, kRightPos, -50.0f, 1.0f, 1.0f,
                                 1.0f, 0, 0x1025, 0.0f, 50);
                sound.m_AudioEvent = 5;
                AESoundManager.RequestNewSound(&sound);
            } else {
                AEAudioHardware.LoadSoundBank(59, 0);
            }
        }
    }

    float rainTarget = -100.0f;
    if (CWeather::Rain > 0.0f && !CCullZones::PlayerNoRain() &&
        !CCullZones::CamNoRain() && CGame::currArea == 0) {
        m_sfRainVolume = std::max(m_sfRainVolume, -50.0f);
        rainTarget =
            log10f(std::max(CWeather::Rain - 0.2f, 0.0f) / 0.8f) * 20.0f +
            static_cast<float>(m_pAudioEventVolumes[143]);
    }
    if (rainTarget < m_sfRainVolume)
        m_sfRainVolume = std::max(m_sfRainVolume - 0.5f, rainTarget);
    else if (rainTarget > m_sfRainVolume)
        m_sfRainVolume = std::min(m_sfRainVolume + 0.5f, rainTarget);

    if (rainTarget == -100.0f && m_sfRainVolume <= -50.0f) {
        m_sfRainVolume = -100.0f;
        if (m_sRainSoundL.m_bCurrentlyInUse)
            m_sRainSoundL.StopSoundAndForget();
        if (m_sRainSoundR.m_bCurrentlyInUse)
            m_sRainSoundR.StopSoundAndForget();
        return;
    }

    // One rain side: update or start the twin loop, plus the
    // raindrop one-shot on swap frames. Returns false when the
    // bank load was requested instead (original returns then).
    auto serviceRainSide = [this, &sound](CAETwinLoopSoundEntity& loop,
                                          const CVector& position,
                                          int16 firstSound,
                                          int16 secondSound,
                                          int16 startPercent) {
        if (loop.m_bCurrentlyInUse) {
            loop.UpdateTwinLoopSound(position, m_sfRainVolume, 1.0f);
            if (loop.DoSoundsSwitchThisFrame()) {
                // IDs cycle 3..11 (TERAMATI arithmetic).
                const int32 nextID =
                    ((m_snLastRainDropSoundID + 1) << 16) > 0xB0000
                        ? 3
                        : m_snLastRainDropSoundID + 1;
                const float volume =
                    m_sfRainVolume - 15.0f +
                    CAEAudioUtility::GetRandomNumberInRange(-6.0f, 6.0f);
                CVector dropPos = position;
                dropPos.y = CAEAudioUtility::ResolveProbability(0.5f)
                                ? 0.423f
                                : -0.423f;
                sound.Initialise(6, static_cast<int16>(nextID), this, dropPos,
                                 volume, 1.0f, 1.0f, 1.0f, 0, 0, 0.0f, 0);
                sound.m_Environment = 3;
                AESoundManager.RequestNewSound(&sound);
                m_snLastRainDropSoundID = static_cast<int16>(nextID);
            }
            return true;
        }
        if (!AEAudioHardware.IsSoundBankLoaded(105, 6)) {
            AEAudioHardware.LoadSoundBank(105, 6);
            return false;
        }
        loop.Initialise(6, firstSound, secondSound, this, 65, 350,
                        startPercent, startPercent);
        loop.PlayTwinLoopSound(position, m_sfRainVolume, 1.0f, 1.0f, 1.0f,
                               35);
        return true;
    };

    if (!serviceRainSide(m_sRainSoundL, kLeftPos, 1, 0, 0))
        return;
    serviceRainSide(m_sRainSoundR, kRightPos, 0, 1, 50);
}

// 0x49A624. Only event 141 (thunder, INFERENSI) does anything,
// and only outdoors with rain audible. Four sounds: a quiet
// (-100) pair tagged m_AudioEvent 1 whose volume UpdateParameters
// envelopes, and an audible pair tagged 2; the left frequency is
// scaled by an extra 0.8909 (quirk). Without the bank loaded the
// load is requested and nothing plays.
void CAEWeatherAudioEntity::AddAudioEvent(int32 event) {
    CAESound sound;
    sound.m_pPhysicalEntity = nullptr;

    if (event != 141 || CGame::currArea != 0 || CCullZones::PlayerNoRain() ||
        CCullZones::CamNoRain())
        return;
    if (!AEAudioHardware.IsSoundBankLoaded(52, 4)) {
        AEAudioHardware.LoadSoundBank(52, 4);
        return;
    }

    const float logTerm =
        log10f(static_cast<float>(
                   static_cast<uint32>(CWeather::LightningDuration)) *
                   0.75f / 20.0f +
               0.25f);
    const float volume =
        logTerm * 20.0f + static_cast<float>(m_pAudioEventVolumes[141]);
    m_nLastThunderFrequencyIndex =
        static_cast<int8>((m_nLastThunderFrequencyIndex + 1) % 3);
    const float frequency =
        gfThunderFrequencyVariations[m_nLastThunderFrequencyIndex] * 0.4f;

    sound.Initialise(4, 4, this, kLeftPos, -100.0f, 1.0f, frequency * 0.8909f,
                     1.0f, 0, 7, 0.0f, 0);
    sound.m_AudioEvent = 1;
    AESoundManager.RequestNewSound(&sound);
    sound.Initialise(4, 4, this, kRightPos, -100.0f, 1.0f, frequency, 1.0f, 0,
                     7, 0.0f, 0);
    sound.m_AudioEvent = 1;
    AESoundManager.RequestNewSound(&sound);
    sound.Initialise(4, 1, this, kLeftPos, std::min(volume, 0.0f), 1.0f,
                     frequency * 0.8909f, 1.0f, 0, 0x407, 0.0f, 0);
    sound.m_AudioEvent = 2;
    AESoundManager.RequestNewSound(&sound);
    sound.Initialise(4, 1, this, kRightPos, std::min(volume, 0.0f), 1.0f,
                     frequency, 1.0f, 0, 0x407, 0.0f, 0);
    sound.m_AudioEvent = 2;
    AESoundManager.RequestNewSound(&sound);
}

namespace {
// Function statics of UpdateParameters in the original (BSS,
// TERAMATI addresses).
float fCityNoiseVolumeBoostResidueLeft;  // 0xBB65D8
float fCityNoiseVolumeBoostResidueRight; // 0xBB65DC
CEntity* pLastEntityLeft;                // 0xBB65E0
CEntity* pLastEntityRight;               // 0xBB65E8

// CPlaceable position: m_pMat->t when allocated, else the simple
// transform (TERAMATI inline in the original).
CVector PlaceablePosition(const CPlaceable& placeable) {
    if (placeable.m_pMat)
        return CVector(placeable.m_pMat->tx, placeable.m_pMat->ty,
                       placeable.m_pMat->tz);
    return placeable.m_transform.m_translate;
}

// Velocity of a CPhysical at +0x68 (m_vecMoveSpeed); the caller
// has already checked the entity type. Offset TERAMATI.
CVector PhysicalVelocity(const CEntity* entity) {
    return *reinterpret_cast<const CVector*>(
        reinterpret_cast<const uint8*>(entity) + 0x68);
}
} // namespace

// 0x499C20. Per-event volume/frequency envelopes keyed on
// sound->m_AudioEvent: 1 thunder tail, 3 city noise with a
// line-of-sight boost, 4/5 wind. Anything else (and playPosition
// < 1) is ignored. Indoors (currArea != 0) city/wind fade out by
// 0.6 per call and stop themselves at -50.
void CAEWeatherAudioEntity::UpdateParameters(CAESound* sound,
                                             int16 playPosition) {
    if (playPosition < 1)
        return;
    const int32 event = sound->m_AudioEvent;

    if (event == 1) {
        // Thunder tail. LightningDuration is converted unsigned
        // (ucvtf, TERAMATI).
        const uint32 duration =
            static_cast<uint32>(CWeather::LightningDuration);
        const float peak =
            log10f(static_cast<float>(duration) * 0.75f / 20.0f + 0.25f) *
                20.0f +
            static_cast<float>(m_pAudioEventVolumes[141]);
        const int32 ramp = (1 - static_cast<int32>(duration / 20)) * 500;
        const int32 rampEnd = ramp + 100;
        if (static_cast<uint32>(rampEnd) >=
            static_cast<uint32>(playPosition)) {
            sound->m_EmittedVolume =
                log10f(static_cast<float>(playPosition) /
                       static_cast<float>(rampEnd)) *
                    20.0f +
                peak;
        } else if (peak <= 0.0f ||
                   static_cast<uint32>(ramp + 300) <
                       static_cast<uint32>(playPosition)) {
            sound->m_EmittedVolume = std::min(peak, 0.0f);
        } else {
            const float linear = powf(10.0f, peak / 20.0f);
            const float past = static_cast<float>(
                static_cast<uint32>(playPosition - rampEnd));
            sound->m_EmittedVolume =
                log10f(linear + (past - linear * past) / 200.0f) * 20.0f;
        }
        return;
    }

    if (event == 4 || event == 5) {
        // Wind. Both sides share sfOldFreqLeft (quirk, TERAMATI);
        // the frequency slew down is floored at 1.0, not at the
        // target (quirk, TERAMATI).
        float ratio = PlaceablePosition(TheCamera).z / 500.0f;
        if (ratio > 1.0f)
            ratio = 1.0f;
        else if (ratio < 0.0f)
            ratio = 0.0f;
        const float lower = CAEAudioUtility::GetPiecewiseLinear(
            ratio, 3, fWindRatioLowerRange);
        const float upper = CAEAudioUtility::GetPiecewiseLinear(
            ratio, 3, fWindRatioUpperRange);
        const float windRatio =
            lower + std::max(std::min(CWeather::WindClipped, 1.0f), 0.0f) *
                        (upper - lower);
        if (CAEAudioUtility::ResolveProbability(0.07f))
            sbWindOffset = !sbWindOffset;
        const float offset = sbWindOffset ? 1.0f : 0.0f;
        sfWindOffset = windRatio * 21.0f * offset;
        sfWindFreq = windRatio * 1.2f * offset;

        if (CGame::currArea != 0) {
            if (sound->m_EmittedVolume > -50.0f)
                sound->m_EmittedVolume =
                    std::max(sound->m_EmittedVolume - 0.6f, -50.0f);
            else
                sound->StopSoundAndForget();
            return;
        }
        const float target = sfWindOffset - 33.0f;
        if (sound->m_EmittedVolume < target)
            sound->m_EmittedVolume =
                std::min(sound->m_EmittedVolume + 0.6f, target);
        else if (sound->m_EmittedVolume > target)
            sound->m_EmittedVolume =
                std::max(sound->m_EmittedVolume - 0.6f, target);

        if (sfOldFreqLeft < sfWindFreq)
            sfOldFreqLeft = std::min(sfOldFreqLeft + 0.1f, sfWindFreq);
        else if (sfOldFreqLeft > sfWindFreq)
            sfOldFreqLeft = std::max(sfOldFreqLeft - 0.1f, 1.0f);
        sound->m_RelativeFrequency = sfOldFreqLeft;
        return;
    }

    if (event != 3)
        return;

    // City noise.
    if (CGame::currArea != 0) {
        if (sound->m_EmittedVolume > -50.0f)
            sound->m_EmittedVolume =
                std::max(sound->m_EmittedVolume - 0.6f, -50.0f);
        else
            sound->StopSoundAndForget();
        return;
    }

    const float baseVolume =
        static_cast<float>(m_pAudioEventVolumes[144]);
    const CVector cameraPos = PlaceablePosition(TheCamera);
    float playerZ = cameraPos.z;
    CPed* player = FindPlayerPed(-1);
    if (player)
        playerZ = PlaceablePosition(
                      *reinterpret_cast<const CPlaceable*>(player))
                      .z;

    // Side/forward axes (INFERENSI names): matrix columns when a
    // matrix is allocated, else from the simple-transform heading
    // at TheCamera+0x14 (TERAMATI offsets).
    CVector side, forward;
    if (TheCamera.m_pMat) {
        side = CVector(TheCamera.m_pMat->xx, TheCamera.m_pMat->yx,
                       TheCamera.m_pMat->zx);
        forward = CVector(TheCamera.m_pMat->xy, TheCamera.m_pMat->yy,
                          TheCamera.m_pMat->zy);
    } else {
        const float heading = TheCamera.m_transform.m_heading;
        side = CVector(cosf(heading), sinf(heading), 0.0f);
        forward = CVector(-sinf(heading), cosf(heading), 0.0f);
    }
    side.Normalise();

    const bool left = sound->m_Position.x == -0.906f &&
                      sound->m_Position.y == 0.423f &&
                      sound->m_Position.z == 0.0f;
    const float sign = left ? 1.0f : -1.0f;
    CVector start(cameraPos.x + side.x * sign, cameraPos.y + side.y * sign,
                  playerZ + side.z * sign);
    CVector end(cameraPos.x + side.x * 4.0f * sign,
                cameraPos.y + side.y * 4.0f * sign,
                playerZ + side.z * 4.0f * sign);
    CColPoint colPoint;
    CEntity* hitEntity = nullptr;
    CWorld::ProcessLineOfSight(start, end, colPoint, hitEntity, true, true,
                               false, true, true, false, false, false);

    float boost = 0.0f;
    float frequency = 1.0f;
    CEntity*& lastEntity = left ? pLastEntityLeft : pLastEntityRight;
    if (hitEntity && hitEntity != lastEntity &&
        std::fabs(cameraPos.z - playerZ) < 6.0f) {
        // Player velocity only when in a vehicle: ped flag byte
        // +0x585 bit 0 and m_pMyVehicle +0x708 (TERAMATI offsets;
        // field names INFERENSI from Ped.h layout).
        CVector playerVel(0.0f, 0.0f, 0.0f);
        if (player) {
            const uint8* pedBytes =
                reinterpret_cast<const uint8*>(player);
            if (pedBytes[0x585] & 1) {
                const CEntity* vehicle =
                    *reinterpret_cast<CEntity* const*>(pedBytes + 0x708);
                if (vehicle)
                    playerVel = PhysicalVelocity(vehicle);
            }
        }
        // Hit velocity only for entity types 2..4 (nType at +0x5A,
        // TERAMATI).
        CVector hitVel(0.0f, 0.0f, 0.0f);
        const uint32 hitType =
            (reinterpret_cast<const uint8*>(hitEntity)[0x5A] & 7) - 2;
        if (hitType <= 2)
            hitVel = PhysicalVelocity(hitEntity);

        forward.Normalise();
        // Arithmetic TERAMATI; the geometric meaning of mixing the
        // hit x-projection with the player y/z projection is
        // BELUM TERBUKTI (possibly an original bug, preserved).
        const float dotHit = hitVel.x * forward.x + hitVel.y * forward.y +
                             hitVel.z * forward.z;
        const float dotPlayer = playerVel.x * forward.x +
                                playerVel.y * forward.y +
                                playerVel.z * forward.z;
        const float projPlayerYZ = dotPlayer - playerVel.z * forward.z;
        const CVector rel(forward.x * (dotHit - dotPlayer),
                          forward.y * projPlayerYZ,
                          forward.z * projPlayerYZ);
        const float magnitude =
            sqrtf(rel.x * rel.x + rel.y * rel.y + rel.z * rel.z);
        if (magnitude > 0.35f) {
            const float scaled = (magnitude - 0.35f) / 0.95f;
            const CVector toCol(start.x - colPoint.m_vecPosition.x,
                                start.y - colPoint.m_vecPosition.y,
                                start.z - colPoint.m_vecPosition.z);
            const float distance = sqrtf(toCol.x * toCol.x +
                                         toCol.y * toCol.y +
                                         toCol.z * toCol.z);
            boost = log10f(scaled * (1.0f - distance / 6.0f)) * 20.0f +
                    30.0f;
            frequency = 1.75f * scaled + 1.75f;
        }
    }

    float& residue = left ? fCityNoiseVolumeBoostResidueLeft
                          : fCityNoiseVolumeBoostResidueRight;
    const float target = baseVolume + boost;
    if (sound->m_EmittedVolume < target) {
        sound->m_EmittedVolume =
            std::min(sound->m_EmittedVolume + 0.3f + boost, target);
        residue = boost;
    } else if (sound->m_EmittedVolume > target) {
        if (residue > 0.0f) {
            const float step = std::min(residue, 1.3f);
            const float faded = sound->m_EmittedVolume - 0.3f;
            sound->m_EmittedVolume =
                ((faded - step > baseVolume - step) ? faded : baseVolume) -
                step;
            residue -= step;
        } else {
            sound->m_EmittedVolume =
                std::max(sound->m_EmittedVolume - 0.3f, baseVolume);
        }
    }
    lastEntity = hitEntity;
    sound->m_RelativeFrequency = frequency;
}
