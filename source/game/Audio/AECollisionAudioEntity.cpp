// CAECollisionAudioEntity — see AECollisionAudioEntity.h for
// layout, provenance and integration conflicts. Reimplemented
// from the arm64 disassembly of the locked target build; address
// of each function is noted at its definition. Status: reversed,
// NOT yet verified on device.
//
// Quirks kept (TERAMATI): AddCollisionSoundToList and the
// UpdateParameters search scan 301 entries (one past the list);
// GetCollisionSoundStatus ignores the surfaces; PlayOneShot's
// volume stays multiplied by 5 for the second side after a
// 192/192 pair; Service/Reset/UpdateParameters clear an entry
// without clearing LoopStopTimeMs; looping volume caps at 0.3
// when starting but 1.0 when updating; a single surface-63 side
// uses entity A's speed even when B is the 63 side.

#include "AECollisionAudioEntity.h"

#include <cmath>
#include <cstring>

namespace {

// Raw-offset field access for classes whose layout is not
// reversed yet in this repo (offsets TERAMATI; names where noted
// come from the reversed Entity/Physical/Vehicle headers).
template <typename T>
T& Field(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + offset);
}
template <typename T>
const T& Field(const void* base, int offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + offset);
}

int32 EntityType(const CEntity* e) { // CEntityInfo @0x5A, low 3 bits
    return Field<uint8>(e, 0x5A) & 7;
}
int16 ModelIndex(const CEntity* e) { return Field<int16>(e, 0x32); }
// CPlaceable position: m_pMat->t (@0x18 -> +0x30) else
// m_transform.m_translate (@0x08). No null-matrix position check
// beyond this, as in the original.
CVector EntityPosition(const CEntity* e) {
    const uint8* mat = Field<const uint8*>(e, 0x18);
    return Field<CVector>(mat ? mat + 0x30
                              : reinterpret_cast<const uint8*>(e) + 0x08,
                          0);
}
float EventVolume(int32 event) {
    return static_cast<float>(
        CAEAudioEntity::m_pAudioEventVolumes[event]);
}
float MinF(float a, float b) { return std::fmin(a, b); }
float MaxF(float a, float b) { return std::fmax(a, b); }

// Clear an entry to the free state (status 0, surfaces 195);
// LoopStopTimeMs is only cleared by Initialise (TERAMATI).
void ClearEntry(tCollisionSound& e, bool clearLoopStop) {
    e.pEntityA = nullptr;
    e.pEntityB = nullptr;
    e.pSound = nullptr;
    if (clearLoopStop)
        e.LoopStopTimeMs = 0;
    e.SoundStatus = 0;
    e.SurfaceA = 195;
    e.SurfaceB = 195;
}

} // namespace

// --- Externals (original mangled names via asm labels) --------
// Globals whose owning headers conflict with this TU (see .h).
extern uint8 AEAudioHardware[] asm("AEAudioHardware"); // 0xBA9640
extern uint8 AESoundManager[] asm("AESoundManager");   // 0xBAC900
extern uint8 AudioEngine[] asm("AudioEngine");         // 0xBB65F8
extern uint8 g_surfaceInfos[] asm("g_surfaceInfos");   // 0xBD6B6C
extern uint32 g_timeInMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE"); // 0xBDC558
// int[195][4] @0x867C4C: {minSound, maxSound, threshold,
// hardness} per surface (TERAMATI from use).
extern int32 gCollisionLookup[195][4] asm("gCollisionLookup");
extern void* ms_modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE"); // 0xB666E0
extern int16 MI_BASKETBALL asm("MI_BASKETBALL");       // 0x886312
extern int16 MI_PUNCHBAG asm("MI_PUNCHBAG");           // 0x886316
extern int16 MI_GRASSHOUSE asm("MI_GRASSHOUSE");       // 0x8862D0
extern int16 MI_IMY_GRAY_CRATE asm("MI_IMY_GRAY_CRATE"); // 0x886318

uint8 IsSoundBankLoaded(void* self, uint16 bank, int16 slot)
    asm("_ZN16CAEAudioHardware17IsSoundBankLoadedEts"); // 0x46D248
void LoadSoundBank(void* self, uint16 bank, int16 slot)
    asm("_ZN16CAEAudioHardware13LoadSoundBankEts"); // 0x46D234
CAESound* RequestNewSound(void* self, CAESound* sound)
    asm("_ZN15CAESoundManager15RequestNewSoundEP8CAESound"); // 0x484A2C
int16 AreSoundsOfThisEventPlaying(void* self, int16 event,
                                  CAEAudioEntity* entity,
                                  CPhysical* physical)
    asm("_ZN15CAESoundManager51AreSoundsOfThisEventPlayingForThisEntityAndPhysicalEsP14CAEAudioEntityP9CPhysical"); // 0x484BDC
uint8 IsLoadingTuneActive(void* self)
    asm("_ZN12CAudioEngine19IsLoadingTuneActiveEv"); // 0x49AB6C
int32 GetRandomNumberInRange(int32 min, int32 max)
    asm("_ZN15CAEAudioUtility22GetRandomNumberInRangeEii"); // 0x46DBD0
uint8 ResolveProbability(float probability)
    asm("_ZN15CAEAudioUtility18ResolveProbabilityEf"); // 0x46DC60
int32 GetFrictionEffect(void* self, uint32 surface)
    asm("_ZN14SurfaceInfos_c17GetFrictionEffectEj"); // 0x501B14
uint8 IsAudioGrass(void* self, uint32 surface)
    asm("_ZN14SurfaceInfos_c12IsAudioGrassEj"); // 0x501D94
uint8 IsAudioWater(void* self, uint32 surface)
    asm("_ZN14SurfaceInfos_c12IsAudioWaterEj"); // 0x501DE4
uint8 IsAudioWood(void* self, uint32 surface)
    asm("_ZN14SurfaceInfos_c11IsAudioWoodEj"); // 0x501DD0
uint8 IsAudioMetal(void* self, uint32 surface)
    asm("_ZN14SurfaceInfos_c12IsAudioMetalEj"); // 0x501DF8
uint8 IsAudioConcrete(void* self, uint32 surface)
    asm("_ZN14SurfaceInfos_c15IsAudioConcreteEj"); // 0x501D80
uint8 IsAudioGravel(void* self, uint32 surface)
    asm("_ZN14SurfaceInfos_c13IsAudioGravelEj"); // 0x501DBC
uint8 IsAudioTile(void* self, uint32 surface)
    asm("_ZN14SurfaceInfos_c11IsAudioTileEj"); // 0x501E20
void* GetTaskSwim(const void* self)
    asm("_ZNK16CPedIntelligence11GetTaskSwimEv"); // 0x5B5C4C

namespace {
bool BankLoaded(uint16 bank, int16 slot) {
    return (IsSoundBankLoaded(AEAudioHardware, bank, slot) & 0xFF) != 0;
}
// WaterSplash bank gate: load bank 39/slot 2 unless the loading
// tune is active; true when the splash may play.
bool EnsureSplashBank() {
    if (BankLoaded(39, 2))
        return true;
    if ((IsLoadingTuneActive(AudioEngine) & 0xFF) == 0)
        LoadSoundBank(AEAudioHardware, 39, 2);
    return false;
}
} // namespace

// 0x559604
void CAECollisionAudioEntity::Initialise() {
    m_nActiveCollisionSounds = 0;
    for (auto& e : m_CollisionSoundList)
        ClearEntry(e, true);
    // 0x188 bytes: history[195] plus m_nLastBulletHitSoundID.
    std::memset(m_CollisionSoundIDHistory, 0xFF, 0x188);
}

// 0x46DEF8
void CAECollisionAudioEntity::InitialisePostLoading() {
    LoadSoundBank(AEAudioHardware, 39, 2);
    LoadSoundBank(AEAudioHardware, 27, 3);
}

// 0x46F9C8
void CAECollisionAudioEntity::Service() {
    const uint32 now = g_timeInMs;
    for (auto& e : m_CollisionSoundList) {
        if (e.SoundStatus == 2 && now >= e.LoopStopTimeMs) {
            if (e.pSound)
                e.pSound->StopSoundAndForget();
            ClearEntry(e, false);
            --m_nActiveCollisionSounds;
        }
    }
}

// 0x46FA5C
void CAECollisionAudioEntity::Reset() {
    for (auto& e : m_CollisionSoundList) {
        if (e.SoundStatus == 2) {
            if (e.pSound)
                e.pSound->StopSoundAndForget();
            ClearEntry(e, false);
            --m_nActiveCollisionSounds;
        }
    }
}

// 0x46FBFC (static)
float CAECollisionAudioEntity::GetSurfaceHardnessVolumeOffset(
    uint8 surface) {
    const float hardness =
        static_cast<float>(gCollisionLookup[surface][3]);
    return std::log10(hardness / 100.0f) * 20.0f;
}

// 0x46FC3C
int16 CAECollisionAudioEntity::ChooseCollisionSoundID(uint8 surface) {
    const int32 minId = gCollisionLookup[surface][0];
    const int32 maxId = gCollisionLookup[surface][1];
    if (minId == maxId)
        return static_cast<int16>(minId);
    int32 id;
    do {
        id = GetRandomNumberInRange(minId, maxId);
    } while (static_cast<int16>(id) ==
             m_CollisionSoundIDHistory[surface]);
    return static_cast<int16>(id);
}

// 0x46FCB8
void CAECollisionAudioEntity::AddCollisionSoundIDToHistory(
    uint8 surface, int16 soundId) {
    m_CollisionSoundIDHistory[surface] = soundId;
}

// 0x46FCC8. Quirk: scans 301 entries (one past the list).
void CAECollisionAudioEntity::AddCollisionSoundToList(
    CEntity* entityA, CEntity* entityB, uint8 surfaceA,
    uint8 surfaceB, CAESound* sound, int32 status) {
    for (int32 i = 0; i <= 300; ++i) {
        tCollisionSound& e = m_CollisionSoundList[i];
        if (e.pSound)
            continue;
        e.pEntityA = entityA;
        e.pEntityB = entityB;
        e.SurfaceA = surfaceA;
        e.SurfaceB = surfaceB;
        e.pSound = sound;
        e.SoundStatus = static_cast<int8>(status);
        e.LoopStopTimeMs =
            status == 2 ? g_timeInMs + 100 : 0;
        ++m_nActiveCollisionSounds;
        return;
    }
}

// 0x46E700. Surfaces ignored (quirk); a status-2 match stops
// the search, other matches keep scanning and the last matched
// status is returned with index 300.
int8 CAECollisionAudioEntity::GetCollisionSoundStatus(
    CEntity* entityA, CEntity* entityB, uint8, uint8,
    int32* index) {
    int8 status = 0;
    for (int32 i = 0; i < 300; ++i) {
        const tCollisionSound& e = m_CollisionSoundList[i];
        if ((e.pEntityA == entityA && e.pEntityB == entityB) ||
            (e.pEntityA == entityB && e.pEntityB == entityA)) {
            status = e.SoundStatus;
            if (status == 2) {
                *index = i;
                return status;
            }
        }
    }
    *index = 300;
    return status;
}

// 0x46DF34
void CAECollisionAudioEntity::ReportCollision(
    CEntity* entityA, CEntity* entityB, uint8 surfaceA,
    uint8 surfaceB, CVector& position, CVector* normal,
    float volume, float factor, uint8 a, uint8 b) {
    if (!BankLoaded(39, 2))
        return;
    if (factor <= 0.0f)
        return;
    if (m_nActiveCollisionSounds == 300)
        return;

    CEntity* entities[2] = {entityA, entityB};
    int32 surfaces[2] = {surfaceA, surfaceB};
    for (int32 i = 0; i < 2; ++i) {
        CEntity* entity = entities[i];
        CEntity* other = entities[1 - i];
        if (EntityType(entity) == 2) { // vehicle (INFERENSI name)
            // m_vehicleType @0x738 (Vehicle.h).
            const int32 vehicleType = Field<int32>(entity, 0x738);
            if (other && normal && EntityType(other) == 1 &&
                vehicleType != 10) {
                // Matrix up vector @m_pMat+0x20; no null check
                // in the original.
                const CVector& up =
                    Field<CVector>(Field<uint8*>(entity, 0x18), 0x20);
                const float dot = normal->x * up.x +
                                  normal->y * up.y +
                                  normal->z * up.z;
                if (dot > 0.6f &&
                    GetFrictionEffect(
                        g_surfaceInfos,
                        static_cast<uint8>(surfaces[1 - i])) != 1) {
                    surfaces[i] = 67;
                    if (i == 1)
                        break;
                    continue;
                }
            }
            surfaces[i] = vehicleType == 10 ? -68 : 63;
            continue;
        }
        const int16 model = ModelIndex(entity);
        if (model == 342 || model == 343 || model == 364)
            surfaces[i] = -65;
        else if (model == 344)
            surfaces[i] = 45;
        else if (model == 363)
            surfaces[i] = -66;
        else if (model == MI_BASKETBALL)
            surfaces[i] = -63;
        else if (model == MI_PUNCHBAG)
            surfaces[i] = -62;
        else if (model == MI_GRASSHOUSE)
            surfaces[i] = -81;
        else if (model == MI_IMY_GRAY_CRATE)
            surfaces[i] = 43;
        else if ((EntityType(entity) == 3 ||
                  EntityType(entity) == 4) &&
                 (Field<uint8>(entity, 0x64) & 0x80)) {
            // CPhysicalFlags byte @0x64 bit 7; flag name
            // BELUM TERBUKTI.
            surfaces[i] = -64;
        }
    }

    const uint8 surfA = static_cast<uint8>(surfaces[0]);
    const uint8 surfB = static_cast<uint8>(surfaces[1]);
    if (a) {
        PlayOneShotCollisionSound(entityA, entityB, surfA, surfB,
                                  volume, position);
        return;
    }
    int32 index = 0;
    const int8 status = GetCollisionSoundStatus(
        entityA, entityB, surfA, surfB, &index);
    if (status == 2) {
        tCollisionSound& e = m_CollisionSoundList[index];
        e.LoopStopTimeMs = g_timeInMs + 100;
        if (e.pSound)
            UpdateLoopingCollisionSound(e.pSound, e.pEntityA,
                                        e.pEntityB, e.SurfaceA,
                                        e.SurfaceB, volume,
                                        position, b);
        return;
    }
    if (b || status == 1) {
        PlayLoopingCollisionSound(entityA, entityB, surfA, surfB,
                                  volume, position, b);
        return;
    }
    PlayOneShotCollisionSound(entityA, entityB, surfA, surfB, volume,
                              position);
}

// 0x46E370
void CAECollisionAudioEntity::PlayOneShotCollisionSound(
    CEntity* entityA, CEntity* entityB, uint8 surfaceA,
    uint8 surfaceB, float volume, CVector& position) {
    CAESound sound;
    sound.m_pPhysicalEntity = nullptr;
    CEntity* entities[2] = {entityA, entityB};
    const uint8 surfaces[2] = {surfaceA, surfaceB};
    for (int32 i = 0; i < 2; ++i) {
        const uint8 surface = surfaces[i];
        const uint8 otherSurface = surfaces[1 - i];
        if (surface > 194)
            continue;
        int16 bankSlot;
        if (surface == 192 && otherSurface == 192) {
            if (!BankLoaded(296, 29))
                return;
            volume *= 5.0f; // persists into the next side (quirk)
            bankSlot = 29;
        } else if (surface == 192 || otherSurface == 192) {
            return;
        } else if (surface == 194 || surface == 193) {
            if (!BankLoaded(surface == 194 ? 226 : 160, 29))
                return;
            bankSlot = 29;
        } else {
            bankSlot = 2;
        }
        const int16 soundId = ChooseCollisionSoundID(surface);
        if (soundId == -1)
            continue;
        float scaled = volume *
                       static_cast<float>(
                           gCollisionLookup[otherSurface][3]) /
                       100.0f;
        if (otherSurface == 62 && surface == 188)
            scaled *= 10.0f;
        scaled *= 500.0f;
        int32 playTime = 100 - static_cast<int32>(
                                   MinF(std::floor(scaled), 100.0f));
        if (playTime > 99)
            continue;
        const int32 threshold = gCollisionLookup[surface][2];
        float volDb = EventVolume(116) - 3.0f;
        if (static_cast<int16>(playTime) > threshold) {
            volDb += 20.0f *
                     std::log10(static_cast<float>(
                                    100 - static_cast<int16>(playTime)) /
                                static_cast<float>(100 - threshold));
            playTime = threshold;
        }
        if (volDb <= -100.0f)
            continue;
        sound.Initialise(bankSlot, soundId, this, position, volDb,
                         2.0f, 1.0f, 1.0f, 0, 0x424, 0.02f,
                         static_cast<int16>(playTime));
        CAESound* requested =
            RequestNewSound(AESoundManager, &sound);
        AddCollisionSoundIDToHistory(surface, soundId);
        if (requested)
            AddCollisionSoundToList(entities[0], entities[1],
                                    surfaceA, surfaceB, requested,
                                    1);
    }
}

namespace {
// Looping speed (TERAMATI, shared by Play/Update): both surfaces
// 63 -> larger of |moveSpeed diff|, |turnSpeed diff|; exactly one
// 63 and neither 62 -> larger of entity A's own move/turn speed;
// otherwise not computed. Move @0x68, turn @0x74 (Physical.h).
float LoopingSpeed(CEntity* entityA, CEntity* entityB, uint8 surfaceA,
                   uint8 surfaceB, bool& computed) {
    computed = false;
    if (surfaceA == 62 || surfaceB == 62)
        return 0.0f;
    if (surfaceA != 63 && surfaceB != 63)
        return 0.0f;
    computed = true;
    const CVector& moveA = Field<CVector>(entityA, 0x68);
    const CVector& turnA = Field<CVector>(entityA, 0x74);
    CVector move = moveA;
    CVector turn = turnA;
    if (surfaceA == 63 && surfaceB == 63) {
        const CVector& moveB = Field<CVector>(entityB, 0x68);
        const CVector& turnB = Field<CVector>(entityB, 0x74);
        move = CVector(moveA.x - moveB.x, moveA.y - moveB.y,
                       moveA.z - moveB.z);
        turn = CVector(turnA.x - turnB.x, turnA.y - turnB.y,
                       turnA.z - turnB.z);
    }
    const float moveSq = move.x * move.x + move.y * move.y +
                         move.z * move.z;
    const float turnSq = turn.x * turn.x + turn.y * turn.y +
                         turn.z * turn.z;
    return std::sqrt(moveSq > turnSq ? moveSq : turnSq);
}

// Capped looping level (batch67 disasm Play 0x46E9E4 /
// Update 0x46E764): Play takes sqrt(speed * hardnessA *
// hardnessB / 10000) * 3 capped 0.3; Update has NO sqrt
// (quirk) and caps 1.0. Both divide by 6 when the flag is
// SET (fcsel eq = full level), not when clear.
float LoopingLevel(float speed, uint8 surfaceA, uint8 surfaceB,
                   float cap, uint8 flag, bool takeSqrt) {
    float level = speed *
                  static_cast<float>(gCollisionLookup[surfaceA][3]) *
                  static_cast<float>(gCollisionLookup[surfaceB][3]) /
                  10000.0f;
    if (takeSqrt)
        level = std::sqrt(level);
    level = MinF(level * 3.0f, cap);
    return flag ? level / 6.0f : level;
}
float LoopingVolume(float level) {
    return EventVolume(116) +
           20.0f * std::log10(MinF(level / 0.75f, 1.0f));
}
float LoopingFrequency(float level) {
    return MaxF(level, 0.75f) * 0.8f;
}
} // namespace

// 0x46E9E4. Float argument unused in the original.
void CAECollisionAudioEntity::PlayLoopingCollisionSound(
    CEntity* entityA, CEntity* entityB, uint8 surfaceA,
    uint8 surfaceB, float, CVector& position, uint8 a) {
    CAESound sound;
    sound.m_pPhysicalEntity = nullptr;
    bool computed = false;
    const float speed =
        LoopingSpeed(entityA, entityB, surfaceA, surfaceB, computed);
    float volume = -100.0f;
    float level = 0.0f;
    if (computed && speed != 0.0f) {
        level = LoopingLevel(speed, surfaceA, surfaceB, 0.3f, a, true);
        volume = LoopingVolume(level);
    }
    int16 soundId;
    if ((IsAudioGrass(g_surfaceInfos, surfaceA) & 0xFF) ||
        (IsAudioGrass(g_surfaceInfos, surfaceB) & 0xFF))
        soundId = 0;
    else if ((IsAudioWater(g_surfaceInfos, surfaceA) & 0xFF) ||
             (IsAudioWater(g_surfaceInfos, surfaceB) & 0xFF))
        soundId = 3;
    else if ((IsAudioMetal(g_surfaceInfos, surfaceA) & 0xFF) ||
             (IsAudioMetal(g_surfaceInfos, surfaceB) & 0xFF))
        soundId = 2;
    else
        soundId = 1;
    sound.Initialise(2, soundId, this, position, volume, 2.0f,
                     LoopingFrequency(level), 1.0f, 0, 4, 0.0f, 0);
    CAESound* requested = RequestNewSound(AESoundManager, &sound);
    if (requested)
        AddCollisionSoundToList(entityA, entityB, surfaceA, surfaceB,
                                requested, 2);
}

// 0x46E764. Float argument and `this` unused in the original.
void CAECollisionAudioEntity::UpdateLoopingCollisionSound(
    CAESound* sound, CEntity* entityA, CEntity* entityB,
    uint8 surfaceA, uint8 surfaceB, float, CVector& position,
    uint8 a) {
    bool computed = false;
    const float speed =
        LoopingSpeed(entityA, entityB, surfaceA, surfaceB, computed);
    (void)computed; // speed is 0 when not computed
    const float level =
        LoopingLevel(speed, surfaceA, surfaceB, 1.0f, a, false);
    const float volume = LoopingVolume(level);
    const float frequency = LoopingFrequency(level);
    if (volume > sound->m_EmittedVolume)
        sound->m_EmittedVolume =
            MinF(sound->m_EmittedVolume + 1.0f, volume);
    else if (volume < sound->m_EmittedVolume)
        sound->m_EmittedVolume =
            MaxF(sound->m_EmittedVolume - 1.0f, volume);
    if (frequency > sound->m_RelativeFrequency)
        sound->m_RelativeFrequency =
            MinF(sound->m_RelativeFrequency + 0.1f, frequency);
    else if (frequency < sound->m_RelativeFrequency)
        sound->m_RelativeFrequency =
            MaxF(sound->m_RelativeFrequency - 0.1f, frequency);
    sound->SetPosition(position);
}

// 0x46EDB8
void CAECollisionAudioEntity::ReportBulletHit(CEntity* entity,
                                              uint8 surface,
                                              CVector& position,
                                              float volume) {
    if (!BankLoaded(27, 3))
        return;
    if (entity && EntityType(entity) == 2)
        surface = Field<int32>(entity, 0x738) == 10
                      ? static_cast<uint8>(-68)
                      : 63;
    PlayBulletHitCollisionSound(surface, position, volume);
}

// 0x46EE5C. Volume only feeds the metal probability; roll-off
// replaces it in every branch (TERAMATI).
void CAECollisionAudioEntity::PlayBulletHitCollisionSound(
    uint8 surface, CVector& position, float volume) {
    CAESound sound;
    sound.m_pPhysicalEntity = nullptr;
    if (surface > 194)
        return;
    float volDb = EventVolume(117);
    float rollOff;
    int32 minId, maxId;
    if (surface == 62) {
        rollOff = 1.5f;
        minId = 7;
        maxId = 9;
    } else if (IsAudioWater(g_surfaceInfos, surface) & 0xFF) {
        rollOff = 2.0f;
        volDb += 6.0f;
        minId = 16;
        maxId = 18;
    } else if (IsAudioWood(g_surfaceInfos, surface) & 0xFF) {
        rollOff = 1.5f;
        minId = 19;
        maxId = 21;
    } else if (IsAudioMetal(g_surfaceInfos, surface) & 0xFF) {
        rollOff = 1.5f;
        if (ResolveProbability((90.0f - volume) / 180.0f) & 0xFF) {
            minId = 10;
            maxId = 12;
        } else {
            minId = 4;
            maxId = 6;
        }
    } else if ((IsAudioConcrete(g_surfaceInfos, surface) & 0xFF) ||
               (IsAudioGravel(g_surfaceInfos, surface) & 0xFF) ||
               (IsAudioTile(g_surfaceInfos, surface) & 0xFF)) {
        rollOff = 1.5f;
        minId = 13;
        maxId = 15;
    } else {
        rollOff = 1.5f;
        minId = 1;
        maxId = 3;
    }
    int32 soundId;
    do {
        soundId = GetRandomNumberInRange(minId, maxId);
    } while (static_cast<int16>(soundId) ==
             m_nLastBulletHitSoundID);
    if (static_cast<int16>(soundId) < 0)
        return;
    sound.Initialise(3, static_cast<int16>(soundId), this, position,
                     volDb, rollOff, 1.0f, 1.0f, 0, 0, 0.02f, 0);
    RequestNewSound(AESoundManager, &sound);
    m_nLastBulletHitSoundID = static_cast<int16>(soundId);
}

// 0x46F0FC. Uses the ScratchSound member, unlike the local
// CAESound in the Play* functions (TERAMATI).
void CAECollisionAudioEntity::ReportObjectDestruction(
    CEntity* entity) {
    if (!entity)
        return;
    const int16 model = ModelIndex(entity);
    int16 soundId;
    if (model == 344) {
        soundId = 11;
    } else if (model == MI_GRASSHOUSE) {
        const CVector position = EntityPosition(entity);
        ScratchSound.Initialise(2, 56, this, position,
                                EventVolume(125), 1.5f, 0.75f, 1.0f,
                                0, 0, 0.0f, 0);
        RequestNewSound(AESoundManager, &ScratchSound);
        const int32 randomId = GetRandomNumberInRange(15, 18);
        ScratchSound.Initialise(2, static_cast<int16>(randomId),
                                this, position, EventVolume(128),
                                1.5f, 0.56f, 1.0f, 0, 0, 0.0f, 0);
        // Poked after Initialise (TERAMATI): frequency zeroed,
        // request-updates environment, expiry in ClientVariable.
        ScratchSound.m_RelativeFrequency = 0.0f;
        ScratchSound.m_AudioEvent = 128;
        ScratchSound.m_Environment = 4;
        ScratchSound.m_ClientVariable =
            static_cast<float>(g_timeInMs + 600);
        RequestNewSound(AESoundManager, &ScratchSound);
        return;
    } else {
        // ModelInfo -> +0x30 -> +0x30 (col model, INFERENSI);
        // first non-empty primitive array's first surface byte.
        const uint8* col = Field<const uint8*>(
            Field<const uint8*>(ms_modelInfoPtrs[model], 0x30),
            0x30);
        if (!col)
            return;
        const uint8* surfaceByte;
        if (Field<int16>(col, 0) >= 1)
            surfaceByte = Field<const uint8*>(col, 0x08) + 0x10;
        else if (Field<int16>(col, 2) >= 1)
            surfaceByte = Field<const uint8*>(col, 0x10) + 0x18;
        else if (Field<int16>(col, 4) >= 1)
            surfaceByte = Field<const uint8*>(col, 0x28) + 0x0C;
        else
            return;
        const uint8 surface = *surfaceByte;
        if (surface == 45) {
            soundId = 11;
        } else if (surface == 42 || surface == 70 ||
                   (surface >= 172 && surface <= 174)) {
            const int32 randomId = GetRandomNumberInRange(41, 44);
            if (static_cast<int16>(randomId) < 0)
                return;
            soundId = static_cast<int16>(randomId);
        } else {
            return;
        }
    }
    ScratchSound.Initialise(2, soundId, this, EntityPosition(entity),
                            EventVolume(116), 2.0f, 1.0f, 1.0f, 0, 0,
                            0.0588f, 0);
    RequestNewSound(AESoundManager, &ScratchSound);
}

// 0x46F3A4
void CAECollisionAudioEntity::ReportGlassCollisionEvent(
    int32 event, CVector& position, uint32 durationMs) {
    int16 soundId;
    float frequency;
    switch (event) {
    case 123:
        soundId = 51;
        frequency = 1.0f;
        break;
    case 124:
        soundId = 68;
        frequency = 1.0f;
        break;
    case 125:
        soundId = 56;
        frequency = 0.75f;
        break;
    case 126:
        soundId = 56;
        frequency = 1.0f;
        break;
    case 127:
        soundId = static_cast<int16>(GetRandomNumberInRange(15, 18));
        frequency = 1.0f;
        break;
    case 128:
        soundId = static_cast<int16>(GetRandomNumberInRange(15, 18));
        frequency = 0.56f;
        break;
    default:
        return;
    }
    ScratchSound.Initialise(2, soundId, this, position,
                            EventVolume(event), 1.5f, frequency, 1.0f,
                            0, 0, 0.0f, 0);
    if (durationMs != 0) {
        ScratchSound.m_RelativeFrequency = 0.0f;
        ScratchSound.m_AudioEvent = event;
        ScratchSound.m_Environment = 4;
        ScratchSound.m_ClientVariable =
            static_cast<float>(g_timeInMs + durationMs);
    }
    RequestNewSound(AESoundManager, &ScratchSound);
}

// 0x46F4E0
void CAECollisionAudioEntity::ReportWaterSplash(CPhysical* physical,
                                                float volume,
                                                uint8 a) {
    if (!a && volume == -100.0f &&
        Field<float>(physical, 0x70) > -0.1f)
        return; // moveSpeed.z
    if (!a) {
        for (int16 event = 1; event <= 3; ++event) {
            if (AreSoundsOfThisEventPlaying(AESoundManager, event,
                                            this, physical) != 0)
                return;
        }
    }
    if (!EnsureSplashBank())
        return;
    float volDb = EventVolume(118);
    float frequency;
    uint32 expiry;
    int32 secondEvent;
    const int32 type = EntityType(
        reinterpret_cast<const CEntity*>(physical));
    if (type == 2) {
        frequency = 0.94f;
        expiry = g_timeInMs + 248;
        secondEvent = 3;
    } else if (type == 3) {
        if (!a)
            return;
        // CPed intelligence @0x538 (name INFERENSI).
        if (GetTaskSwim(Field<const void*>(physical, 0x538)))
            return;
        frequency = 1.26f;
        expiry = g_timeInMs + 166;
        secondEvent = 2;
        volDb -= 6.0f;
    } else {
        frequency = 1.26f;
        expiry = g_timeInMs + 166;
        secondEvent = 2;
        volDb -= 12.0f;
    }
    if (volume <= -100.0f) {
        const CVector& move = Field<CVector>(physical, 0x68);
        const float speed = std::sqrt(move.x * move.x +
                                      move.y * move.y +
                                      move.z * move.z);
        const float scaled =
            20.0f * std::log10(MinF(speed, 0.6f) / 0.6f);
        volume = scaled > -18.0f ? scaled : -18.0f;
    }
    volDb += volume;
    const CVector position = EntityPosition(
        reinterpret_cast<const CEntity*>(physical));
    ScratchSound.Initialise(2, 67, this, position, volDb, 2.5f,
                            frequency, 1.0f, 0, 0x84, 0.0f, 0);
    ScratchSound.RegisterWithPhysicalEntity(
        reinterpret_cast<CEntity*>(physical));
    ScratchSound.m_AudioEvent = 1;
    RequestNewSound(AESoundManager, &ScratchSound);
    ScratchSound.Initialise(2, 66, this, position, volDb, 2.5f, 0.0f,
                            1.0f, 0, 0x84, 0.0f, 0);
    ScratchSound.RegisterWithPhysicalEntity(
        reinterpret_cast<CEntity*>(physical));
    ScratchSound.m_AudioEvent = secondEvent;
    ScratchSound.m_ClientVariable = static_cast<float>(expiry);
    RequestNewSound(AESoundManager, &ScratchSound);
}

// 0x46F818
void CAECollisionAudioEntity::ReportWaterSplash(CVector position,
                                                float volume) {
    if (!EnsureSplashBank())
        return;
    const float volDb = EventVolume(118) + volume;
    ScratchSound.Initialise(2, 67, this, position, volDb, 2.5f,
                            1.26f, 1.0f, 0, 4, 0.0f, 0);
    ScratchSound.m_AudioEvent = 1;
    RequestNewSound(AESoundManager, &ScratchSound);
    ScratchSound.Initialise(2, 66, this, position, volDb, 2.5f, 0.0f,
                            1.0f, 0, 4, 0.0f, 0);
    ScratchSound.m_AudioEvent = 2;
    ScratchSound.m_ClientVariable =
        static_cast<float>(g_timeInMs + 166);
    RequestNewSound(AESoundManager, &ScratchSound);
}

// 0x46FAD8. Events 2/3/128 restore the frequency once the
// ClientVariable expiry passes; any other event frees its list
// entry when playback ends (playPosition == -1). Event 1 and
// negative play positions do nothing.
void CAECollisionAudioEntity::UpdateParameters(CAESound* sound,
                                               int16 playPosition) {
    const int32 event = sound->m_AudioEvent;
    if (event == 1)
        return;
    if (event == 2 || event == 3 || event == 128) {
        if (playPosition < 0)
            return;
        if (g_timeInMs <
            static_cast<uint32>(sound->m_ClientVariable))
            return;
        sound->m_RelativeFrequency =
            event == 2 ? 1.26f : event == 3 ? 0.94f : 0.56f;
        return;
    }
    if (playPosition != -1)
        return;
    // Quirk: scans 301 entries (one past the list).
    for (int32 i = 0; i <= 300; ++i) {
        tCollisionSound& e = m_CollisionSoundList[i];
        if (e.pSound != sound)
            continue;
        ClearEntry(e, false);
        --m_nActiveCollisionSounds;
        return;
    }
}
