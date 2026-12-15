// CExplosion — see Explosion.h for scope/status. Bodies from
// the arm64 disassembly of the locked target build; addresses
// in the header. Status: reversed, NOT verified. Claims are
// TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Entity fields are reached by raw offset: +0x08 transform
// position, +0x18 matrix ptr (position at matrix+0x30 when
// set), +0x20 RwObject ptr (fx matrix at
// *(RwObject+0x08)+0x20), +0x32 model index (int16), +0x5A
// entity type in low 3 bits, +0x720 int (vehicle field, name
// BELUM TERBUKTI). CPlayerInfo stride 0x1D8, fields +0x17C
// (int, += 5) and +0x184 (float, += 7) when the owner is the
// player ped (names BELUM TERBUKTI).

#include "Explosion.h"

#include "../Audio/AEScriptAudioEntity.h" // CAEExplosionAudioEntity

#include <cmath>
#include <cstdint>
#include <cstdlib>

// ---- external functions (mangled name = asm label) ----
#define EXT(ret, name, mangled, args) \
    extern ret name args __asm__(mangled)

struct CRGBABytes {
    uint8 r, g, b, a;
};
EXT(void, ext_CRGBACtor, "_ZN5CRGBAC1Ehhhh",
    (CRGBABytes*, uint8, uint8, uint8, uint8)); // 0x6C5998
EXT(void*, ext_FindPlayerPed, "_Z13FindPlayerPedi",
    (int32)); // not reversed yet
EXT(void, ext_RegisterReference, "_ZN7CEntity17RegisterReferenceEPPS_",
    (CEntity*, CEntity**));
EXT(void, ext_CleanUpOldReference,
    "_ZN7CEntity19CleanUpOldReferenceEPPS_", (CEntity*, CEntity**));
EXT(void, ext_TriggerExplosion,
    "_ZN6CWorld16TriggerExplosionERK7CVectorffP7CEntityS4_bf",
    (const CVector&, float, float, CEntity*, CEntity*, bool,
     float));
EXT(float, ext_FindGroundZFor3DCoord,
    "_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity",
    (float, float, float, bool*, CEntity**));
EXT(bool, ext_GetWaterLevelNoWaves,
    "_ZN11CWaterLevel20GetWaterLevelNoWavesEfffPfS0_S0_",
    (float, float, float, float*, float*, float*));
EXT(void, ext_ReportCrime,
    "_ZN6CCrime11ReportCrimeE10eCrimeTypeP7CEntityP4CPed",
    (int32, CEntity*, CEntity*)); // not reversed yet
EXT(void*, ext_CreateFxSystem,
    "_ZN11FxManager_c14CreateFxSystemEPcP5RwV3dP11RwMatrixTagh",
    (void*, char*, CVector*, void*, uint8));
EXT(void, ext_FxPlayAndKill, "_ZN10FxSystem_c11PlayAndKillEv",
    (void*));
EXT(void*, ext_StartFire,
    "_ZN12CFireManager9StartFireE7CVectorfhP7CEntityjah",
    (void*, CVector, float, uint8, CEntity*, uint32, int8, uint8));
EXT(void, ext_CamShake, "_ZN7CCamera8CamShakeEffff",
    (void*, float, float, float, float));
EXT(void*, ext_GetPad, "_ZN4CPad6GetPadEi", (int32));
EXT(void, ext_StartShakeDistance,
    "_ZN4CPad19StartShake_DistanceEshfff",
    (void*, int16, uint8, float, float, float));
EXT(bool, ext_IsCoopGameGoingOn,
    "_ZN10CGameLogic17IsCoopGameGoingOnEv", ());
EXT(void, ext_IncrementStat, "_ZN6CStats13IncrementStatEtf",
    (uint16, float));
EXT(void, ext_AddPermanentShadow,
    "_ZN8CShadows18AddPermanentShadowEhP9RwTextureP7CVectorffffshhhfjf",
    (uint8, void*, CVector*, float, float, float, float, int16,
     uint8, uint8, uint8, float, uint32, float));
EXT(void, ext_AddLight,
    "_ZN12CPointLights8AddLightEh7CVectorS0_ffffhbP7CEntity",
    (uint8, CVector, CVector, float, float, float, float, uint8,
     bool, CEntity*)); // not reversed yet
EXT(void, ext_TryToStartFireAtCoors,
    "_ZN13CCreepingFire21TryToStartFireAtCoorsE7CVectorabbf",
    (CVector, int8, bool, bool, float)); // not reversed yet
EXT(void, ext_InterestingEventsAdd,
    "_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity",
    (void*, int32, CEntity*)); // not reversed yet
EXT(void, ext_SetPedsOnFire, "_ZN6CWorld13SetPedsOnFireEffffP7CEntity",
    (float, float, float, float, CEntity*));
EXT(void, ext_SetCarsOnFire, "_ZN6CWorld13SetCarsOnFireEffffP7CEntity",
    (float, float, float, float, CEntity*));
EXT(void, ext_SetWorldOnFire,
    "_ZN6CWorld14SetWorldOnFireEffffP7CEntity",
    (float, float, float, float, CEntity*));
EXT(bool, ext_ProcessVerticalLine,
    "_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly",
    (const CVector&, float, void*, CEntity**, bool, bool, bool,
     bool, bool, bool, void*));

// ---- external globals (asm label = original symbol) ----
extern char ext_Players[] __asm__("_ZN6CWorld7PlayersE"); // 0xBDC738
extern uint8 ext_PlayerInFocus
    __asm__("_ZN6CWorld13PlayerInFocusE"); // 0xBDCAE8
extern uint32 ext_TimeInMs
    __asm__("_ZN6CTimer22m_snTimeInMillisecondsE");
extern float ext_TimeStep __asm__("_ZN6CTimer12ms_fTimeStepE");
extern uint32 ext_FrameCounter
    __asm__("_ZN6CTimer14m_FrameCounterE");
extern void* ext_ModelInfoPtrs[]
    __asm__("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern char g_fxMan[] __asm__("g_fxMan");
extern char g_InterestingEvents[] __asm__("g_InterestingEvents");
extern char TheCamera[] __asm__("TheCamera");
extern char gFireManager[] __asm__("gFireManager");
extern void* gpShadowExplosionTex __asm__("gpShadowExplosionTex");

// File-local slot array (0xD28C78, size 0x880 = 16 * 0x88).
static CExplosion gaExplosion[16];

CAEExplosionAudioEntity CExplosion::m_ExplosionAudioEntity;

namespace {

constexpr int32 kNumExplosions = 16;
// rand() scale, .rodata 0x70C0E0: 2^-31 as float (TERAMATI).
constexpr float kRandScale = 4.656612873077393e-10f;

char* Raw(void* p) { return static_cast<char*>(p); }
const char* Raw(const void* p) {
    return static_cast<const char*>(p);
}
template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(Raw(base) + off);
}

// Position via matrix+0x30 when a matrix is allocated, else the
// simple transform at +0x08 (TERAMATI).
CVector EntityPos(const CEntity* entity) {
    const char* mat = At<char* const>(const_cast<CEntity*>(entity),
                                      0x18);
    const float* p = reinterpret_cast<const float*>(
        mat ? mat + 0x30 : Raw(entity) + 0x08);
    return CVector(p[0], p[1], p[2]);
}

// Fx matrix from the entity's RwObject: *(rw+0x08)+0x20, or
// nullptr when the entity has no RwObject (TERAMATI; the
// caller then skips the fx entirely).
void* EntityFxMatrix(const CEntity* entity) {
    char* rw = At<char* const>(const_cast<CEntity*>(entity), 0x20);
    if (!rw)
        return nullptr;
    return At<char*>(rw, 0x08) + 0x20;
}

float RandUnit() { return static_cast<float>(std::rand()) *
                          kRandScale; }

// One fuel entry (TERAMATI fmadd shapes): dir x/y in [-1,1),
// z in [0.2,1), offset in [0.5,2), speed in [20,30).
void FillFuel(CExplosion& slot, int32 j) {
    slot.m_fuelDir[j].x = std::fma(RandUnit(), 2.0f, -1.0f);
    slot.m_fuelDir[j].y = std::fma(RandUnit(), 2.0f, -1.0f);
    slot.m_fuelDir[j].z = std::fma(RandUnit(), 0.8f, 0.2f);
    slot.m_fuelOffsetDist[j] = std::fma(RandUnit(), 1.5f, 0.5f);
    slot.m_fuelSpeed[j] = std::fma(RandUnit(), 10.0f, 20.0f);
}

// The audio position pointer in the original is &m_fuelSpeed[0]
// (slot+0x78), not the explosion position (TERAMATI quirk).
CVector& AudioPos(CExplosion& slot) {
    return *reinterpret_cast<CVector*>(slot.m_fuelSpeed);
}

void PlayAudio(CExplosion& slot, float volume) {
    if (slot.m_bMakeSound)
        CExplosion::m_ExplosionAudioEntity.AddAudioEvent(
            0x81, AudioPos(slot), volume);
}

} // namespace

// Initialise and ClearAllExplosions have identical bodies in
// the locked build (TERAMATI); duplicated here rather than
// factored so no extra local symbol appears. Neither resets
// m_nTriggerExplosionSfx (0x31) or m_ActivationTime (0x38),
// and the fuel arrays are only zeroed on the diagonal
// gaExplosion[j].m_fuel*[j] for j = 0..2, inside the slot
// loop (TERAMATI quirk: every other fuel entry keeps its old
// value).
#define EXPLOSION_CLEAR_ALL()                                           \
    do {                                                                \
        for (int32 i = 0; i < kNumExplosions; ++i) {                    \
            CExplosion& slot = gaExplosion[i];                          \
            slot.m_eExplosionType = EXP_TYPE_GRENADE;                   \
            slot.m_vecExplosionPosition = CVector(0.0f, 0.0f, 0.0f);    \
            slot.m_fExplosionRadius = 1.0f;                             \
            slot.m_fExplosionPropagationRate = 0.0f;                    \
            slot.m_pEntExplosionOwner = nullptr;                        \
            slot.m_pExplodingEntity = nullptr;                          \
            slot.m_TimeExpires = 0.0f;                                  \
            slot.m_DamagePercentage = 0.0f;                             \
            slot.m_cExplosionActive = 0;                                \
            slot.m_bMakeSound = 1;                                      \
            slot.m_ParticleTimer = 0.0f;                                \
            slot.m_fExplosionForce = 0.0f;                              \
            slot.m_fGroundZ = 0.0f;                                     \
            slot.m_fuelTime = 0;                                        \
            for (int32 j = 0; j < 3; ++j) {                             \
                gaExplosion[j].m_fuelDir[j] =                           \
                    CVector(0.0f, 0.0f, 0.0f);                          \
                gaExplosion[j].m_fuelOffsetDist[j] = 0.0f;              \
                gaExplosion[j].m_fuelSpeed[j] = 0.0f;                   \
            }                                                           \
        }                                                               \
    } while (0)

void CExplosion::Initialise() { EXPLOSION_CLEAR_ALL(); }

void CExplosion::ClearAllExplosions() { EXPLOSION_CLEAR_ALL(); }

void CExplosion::Shutdown() {}

uint8 CExplosion::GetExplosionActiveCounter(uint8 index) {
    return gaExplosion[index].m_nTriggerExplosionSfx;
}

void CExplosion::ResetExplosionActiveCounter(uint8 index) {
    gaExplosion[index].m_nTriggerExplosionSfx = 0;
}

bool8 CExplosion::DoesExplosionMakeSound(uint8 index) {
    return gaExplosion[index].m_bMakeSound;
}

eExplosionType CExplosion::GetExplosionType(uint8 index) {
    return gaExplosion[index].m_eExplosionType;
}

CVector& CExplosion::GetExplosionPosition(uint8 index) {
    return gaExplosion[index].m_vecExplosionPosition;
}

bool CExplosion::AddExplosion(CEntity* explodingEntity,
                              CEntity* owner, eExplosionType type,
                              CVector pos, uint32 time,
                              bool8 makeSound, float camShakeForce,
                              bool8 damageActive) {
    // Two colours are constructed and never used (TERAMATI).
    CRGBABytes colour1, colour2;
    ext_CRGBACtor(&colour1, 0, 0, 0, 0);
    ext_CRGBACtor(&colour2, 160, 160, 160, 255);
    (void)colour1;
    (void)colour2;

    if (ext_FindPlayerPed(-1) == owner) {
        char* player = ext_Players + ext_PlayerInFocus * 0x1D8;
        At<int32>(player, 0x17C) += 5;
        At<float>(player, 0x184) += 7.0f;
    }

    int32 index = 0;
    while (index < kNumExplosions &&
           gaExplosion[index].m_cExplosionActive)
        ++index;
    if (index >= kNumExplosions)
        return false;
    CExplosion& slot = gaExplosion[index];

    slot.m_eExplosionType = type;
    slot.m_vecExplosionPosition = pos;
    slot.m_fExplosionRadius = 1.0f;
    slot.m_DamagePercentage = 1.0f;
    slot.m_fExplosionForce = 0.0f;
    slot.m_fGroundZ = 0.0f;

    if (slot.m_pEntExplosionOwner)
        ext_CleanUpOldReference(slot.m_pEntExplosionOwner,
                                &slot.m_pEntExplosionOwner);
    slot.m_pEntExplosionOwner = owner;
    if (owner)
        ext_RegisterReference(owner, &slot.m_pEntExplosionOwner);
    if (slot.m_pExplodingEntity)
        ext_CleanUpOldReference(slot.m_pExplodingEntity,
                                &slot.m_pExplodingEntity);
    slot.m_pExplodingEntity = explodingEntity;
    if (explodingEntity)
        ext_RegisterReference(explodingEntity,
                              &slot.m_pExplodingEntity);

    slot.m_cExplosionActive = 1;
    slot.m_nTriggerExplosionSfx = 1;
    slot.m_bMakeSound = makeSound;
    slot.m_ParticleTimer = 0.0f;
    slot.m_fuelTime = 0;

    // Fuel entry 0 always; 1 and 2 only when a rand() gate is
    // odd, otherwise only the offset is zeroed and dir/speed
    // keep their old values (TERAMATI quirk).
    FillFuel(slot, 0);
    if (std::rand() & 1)
        FillFuel(slot, 1);
    else
        slot.m_fuelOffsetDist[1] = 0.0f;
    if (std::rand() & 1)
        FillFuel(slot, 2);
    else
        slot.m_fuelOffsetDist[2] = 0.0f;

    const uint32 timer = ext_TimeInMs;
    slot.m_ActivationTime = time == 0 ? 0 : timer + time;

    // Per-type setup (TERAMATI). radius/force are zeroed when
    // damageActive == 0, except EXP_TYPE_ROCKET_WEAK's force,
    // which is overwritten with 200 unconditionally.
    enum class Fx { None, AtPos, CreatorRelative, CarMedium, AudioOnly };
    Fx fx = Fx::None;
    const char* fxName = nullptr;
    float audioVolume = 0.0f;
    bool inWater = false;
    CVector carFxOffset(0.0f, 0.0f, 0.0f);

    auto setup = [&](float radius, float force, uint32 duration) {
        slot.m_fExplosionRadius = damageActive ? radius : 0.0f;
        slot.m_fExplosionForce = damageActive ? force : 0.0f;
        slot.m_TimeExpires =
            static_cast<float>(timer + time + duration);
        slot.m_fExplosionPropagationRate = 0.5f;
    };
    auto creatorFx = [&](const char* name) {
        fxName = name;
        fx = explodingEntity ? Fx::CreatorRelative : Fx::AtPos;
    };

    switch (type) {
    case EXP_TYPE_GRENADE:
        setup(9.0f, 90.0f, 750);
        creatorFx("explosion_small");
        break;
    case EXP_TYPE_SMALL:
        setup(3.0f, 90.0f, 750);
        creatorFx("explosion_small");
        break;
    case EXP_TYPE_ROCKET:
    case EXP_TYPE_ROCKET_WEAK:
        setup(10.0f, 300.0f, 750);
        if (type == EXP_TYPE_ROCKET_WEAK) {
            slot.m_fExplosionForce = 200.0f;
            slot.m_DamagePercentage = 0.2f;
        }
        creatorFx("explosion_small");
        break;
    case EXP_TYPE_CAR:
    case EXP_TYPE_CAR_QUICK:
        setup(9.0f, 300.0f, 4250);
        slot.m_ParticleTimer = static_cast<float>(
            static_cast<int32>(timer));
        if (slot.m_pEntExplosionOwner) {
            ext_ReportCrime(0x11, slot.m_pEntExplosionOwner,
                            nullptr);
            if (slot.m_pEntExplosionOwner) {
                // Model-info vec at *(modelInfo+0x90)+0x54
                // (field names BELUM TERBUKTI). explodingEntity
                // is dereferenced without a null check below,
                // as in the original (TERAMATI).
                char* modelInfo = static_cast<char*>(
                    ext_ModelInfoPtrs[At<int16>(
                        slot.m_pEntExplosionOwner, 0x32)]);
                char* sub = At<char*>(modelInfo, 0x90);
                const float* v =
                    reinterpret_cast<const float*>(sub + 0x54);
                carFxOffset = CVector(v[0], v[1], v[2]);
                if (At<void*>(explodingEntity, 0x20)) {
                    fx = Fx::CarMedium;
                    fxName = "explosion_medium";
                }
            }
        }
        break;
    case EXP_TYPE_BOAT:
    case EXP_TYPE_HELI:
        setup(25.0f, 600.0f, 3000);
        slot.m_ParticleTimer = static_cast<float>(
            static_cast<int32>(timer));
        creatorFx("explosion_large");
        break;
    case EXP_TYPE_TANK_GRENADE:
        setup(10.0f, 150.0f, 750);
        creatorFx("explosion_large");
        break;
    case EXP_TYPE_MINE:
        setup(10.0f, 150.0f, 750);
        ext_FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 4.0f,
                                  nullptr, nullptr);
        fx = Fx::AudioOnly;
        break;
    case EXP_TYPE_OBJECT:
        setup(10.0f, 150.0f, 750);
        fx = Fx::AudioOnly;
        break;
    case EXP_TYPE_MOLOTOV: {
        setup(6.0f, 0.0f, 3000);
        bool foundGround = false;
        // Return value is unused; when ground is found the
        // original stores the pos.z+3 argument back into
        // pos.z (TERAMATI register quirk; whether the callee
        // preserves that register is BELUM TERBUKTI).
        ext_FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 3.0f,
                                  &foundGround, nullptr);
        if (foundGround)
            pos.z += 3.0f;
        float waterLevel = 0.0f;
        if (ext_GetWaterLevelNoWaves(pos.x, pos.y, pos.z,
                                     &waterLevel, nullptr,
                                     nullptr) &&
            pos.z < waterLevel) {
            inWater = true;
        } else {
            audioVolume = -36.0f;
            creatorFx("explosion_molotov");
        }
        break;
    }
    case EXP_TYPE_TINY:
        setup(3.0f, 90.0f, 750);
        creatorFx("explosion_tiny");
        break;
    default:
        // Radius stays 1, force 0; propagation rate and
        // TimeExpires keep their old values (TERAMATI).
        break;
    }

    if (fx == Fx::AudioOnly) {
        PlayAudio(slot, 0.0f);
    } else if (fx != Fx::None) {
        CVector fxPos = pos;
        void* matrix = nullptr;
        bool skipFx = false;
        if (fx == Fx::CreatorRelative) {
            matrix = EntityFxMatrix(explodingEntity);
            if (!matrix) {
                skipFx = true; // no RwObject: no fx, no audio
            } else {
                CVector creatorPos = EntityPos(explodingEntity);
                fxPos = CVector(pos.x - creatorPos.x,
                                pos.y - creatorPos.y,
                                pos.z - creatorPos.z);
            }
        } else if (fx == Fx::CarMedium) {
            matrix = EntityFxMatrix(explodingEntity);
            fxPos = carFxOffset;
        }
        if (!skipFx) {
            void* fxSystem = ext_CreateFxSystem(
                g_fxMan, const_cast<char*>(fxName), &fxPos, matrix,
                0);
            if (fxSystem) {
                PlayAudio(slot, audioVolume);
                ext_FxPlayAndKill(fxSystem);
            }
        }
    }

    if (explodingEntity)
        ext_InterestingEventsAdd(g_InterestingEvents, 0x1B,
                                 explodingEntity);
    if (inWater) {
        slot.m_cExplosionActive = 0;
        return false;
    }

    // Creeping fires for molotov/rocket/rocket-weak/object
    // (TERAMATI type set and per-type table at 0x765010).
    if (type == EXP_TYPE_MOLOTOV || type == EXP_TYPE_ROCKET ||
        type == EXP_TYPE_ROCKET_WEAK || type == EXP_TYPE_OBJECT) {
        static const int32 kFireTable[9] = {2, 1, 1, 2, 2,
                                            2, 2, 2, 1};
        const int32 count =
            (std::rand() + kFireTable[type - 1]) & 3;
        for (int32 i = 0; i < count; ++i) {
            CVector firePos = slot.m_vecExplosionPosition;
            if (i != 0) {
                firePos.x = std::fma(RandUnit(), 8.0f, -4.0f) +
                            firePos.x;
                firePos.y = std::fma(RandUnit(), 8.0f, -4.0f) +
                            firePos.y;
            }
            bool foundGround = false;
            const float groundZ = ext_FindGroundZFor3DCoord(
                firePos.x, firePos.y,
                slot.m_vecExplosionPosition.z + 3.0f, &foundGround,
                nullptr);
            if (foundGround &&
                std::fabs(groundZ -
                          slot.m_vecExplosionPosition.z) < 10.0f) {
                firePos.z = groundZ + 2.0f;
                const float burn = std::fma(RandUnit(), 0.4f, 0.8f);
                ext_StartFire(
                    gFireManager, firePos, 0.8f,
                    static_cast<uint8>(i != 0),
                    slot.m_pEntExplosionOwner,
                    static_cast<uint32>(burn * 7000.0f), 3, 1);
            }
        }
    }

    if (owner && (At<uint8>(owner, 0x5A) & 7) == 3 &&
        At<int32>(owner, 0x720) == 0)
        ext_IncrementStat(0xD8, 1.0f);

    {
        CVector shadowPos(pos.x, pos.y, pos.z + 5.0f);
        ext_AddPermanentShadow(1, gpShadowExplosionTex, &shadowPos,
                               8.0f, 0.0f, 0.0f, -8.0f, 200, 0, 0,
                               0, 10.0f, 30000, 1.0f);
    }

    if (slot.m_fExplosionForce != 0.0f &&
        slot.m_ActivationTime == 0) {
        const bool flag = type == EXP_TYPE_ROCKET ||
                          type == EXP_TYPE_CAR_QUICK ||
                          type == EXP_TYPE_MINE ||
                          type == EXP_TYPE_OBJECT ||
                          type == EXP_TYPE_TANK_GRENADE;
        ext_TriggerExplosion(pos, slot.m_fExplosionRadius,
                             slot.m_fExplosionForce, explodingEntity,
                             owner, flag, slot.m_DamagePercentage);
    }

    if (type == EXP_TYPE_MOLOTOV) {
        ext_CamShake(TheCamera,
                     camShakeForce == -1.0f ? 5.0f : camShakeForce,
                     pos.x, pos.y, pos.z);
        return true;
    }
    ext_CamShake(TheCamera,
                 camShakeForce == -1.0f ? 0.6f : camShakeForce,
                 pos.x, pos.y, pos.z);
    ext_StartShakeDistance(ext_GetPad(0), 300, 128, pos.x, pos.y,
                           pos.z);
    if (ext_IsCoopGameGoingOn())
        ext_StartShakeDistance(ext_GetPad(1), 300, 128, pos.x,
                               pos.y, pos.z);
    return true;
}

void CExplosion::Update() {
    CRGBABytes colour;
    ext_CRGBACtor(&colour, 0, 0, 0, 0);
    (void)colour;

    for (int32 i = 0; i < kNumExplosions; ++i) {
        CExplosion& slot = gaExplosion[i];
        if (!slot.m_cExplosionActive)
            continue;

        if (slot.m_ActivationTime != 0) {
            if (ext_TimeInMs <= slot.m_ActivationTime)
                continue;
            slot.m_ActivationTime = 0;
            if (slot.m_fExplosionForce == 0.0f)
                continue;
            const eExplosionType type = slot.m_eExplosionType;
            const bool flag = type == EXP_TYPE_ROCKET ||
                              type == EXP_TYPE_CAR_QUICK ||
                              type == EXP_TYPE_MINE ||
                              type == EXP_TYPE_OBJECT ||
                              type == EXP_TYPE_TANK_GRENADE;
            ext_TriggerExplosion(slot.m_vecExplosionPosition,
                                 slot.m_fExplosionRadius,
                                 slot.m_fExplosionForce,
                                 slot.m_pEntExplosionOwner,
                                 slot.m_pExplodingEntity, flag,
                                 slot.m_DamagePercentage);
            continue;
        }

        slot.m_fExplosionRadius = std::fma(
            slot.m_fExplosionPropagationRate, ext_TimeStep,
            slot.m_fExplosionRadius);
        const int32 remaining = static_cast<int32>(
            slot.m_TimeExpires -
            static_cast<float>(ext_TimeInMs));
        const eExplosionType type = slot.m_eExplosionType;
        const CVector pos = slot.m_vecExplosionPosition;

        auto addLight = [&](float radius, float stack0) {
            if (ext_FrameCounter & 1)
                ext_AddLight(0, pos, CVector(0.0f, 0.0f, 0.0f),
                             radius, 1.0f, stack0, 0.5f, 0, true,
                             nullptr);
        };

        if (type == EXP_TYPE_GRENADE || type == EXP_TYPE_ROCKET ||
            type == EXP_TYPE_ROCKET_WEAK || type == EXP_TYPE_HELI ||
            type == EXP_TYPE_MINE || type == EXP_TYPE_OBJECT) {
            addLight(20.0f, 1.0f);
            if (type == EXP_TYPE_HELI) {
                const int32 roll = static_cast<int32>(
                    static_cast<float>(std::rand() & 0xFFFF) *
                    1.52587890625e-05f * 100.0f);
                if (roll <= 4 && slot.m_pExplodingEntity) {
                    AddExplosion(slot.m_pExplodingEntity,
                                 slot.m_pEntExplosionOwner,
                                 EXP_TYPE_ROCKET,
                                 EntityPos(slot.m_pExplodingEntity),
                                 0, 1, -1.0f, 0);
                }
            }
        } else if (type == EXP_TYPE_CAR ||
                   type == EXP_TYPE_CAR_QUICK ||
                   type == EXP_TYPE_BOAT) {
            if (slot.m_pExplodingEntity && (std::rand() & 0x1F) == 0) {
                CVector dir(std::fma(RandUnit(), 1.0f, -0.5f),
                            std::fma(RandUnit(), 1.0f, -0.5f),
                            0.0f);
                dir.Normalise();
                const float scale = std::fma(RandUnit(), 1.0f, 1.0f);
                CVector entityPos =
                    EntityPos(slot.m_pExplodingEntity);
                CVector firePos(
                    std::fma(dir.x, scale, entityPos.x),
                    std::fma(dir.y, scale, entityPos.y),
                    entityPos.z + dir.z * scale + 2.0f);
                ext_TryToStartFireAtCoors(firePos, 0, true, false,
                                          10.0f);
            }
            addLight(15.0f, 0.7f);
        } else {
            // Molotov and any out-of-range type (TERAMATI).
            ext_SetPedsOnFire(pos.x, pos.y, pos.z, 6.0f,
                              slot.m_pEntExplosionOwner);
            ext_SetCarsOnFire(pos.x, pos.y, pos.z, 6.0f,
                              slot.m_pEntExplosionOwner);
            ext_SetWorldOnFire(pos.x, pos.y, pos.z, 0.1f,
                               slot.m_pEntExplosionOwner);
            if (slot.m_cExplosionActive == 1) {
                alignas(16) char colPoint[0x40] = {};
                CEntity* hitEntity = nullptr;
                const CVector start(pos.x, pos.y, pos.z + 5.0f);
                const bool hit = ext_ProcessVerticalLine(
                    start, -1000.0f, colPoint, &hitEntity, true,
                    false, false, false, true, false, nullptr);
                slot.m_fGroundZ =
                    hit ? At<float>(colPoint, 0x08) : pos.z;
            }
        }

        slot.m_cExplosionActive =
            remaining >= 1
                ? static_cast<uint8>(slot.m_cExplosionActive + 1)
                : 0;
        slot.m_fuelTime += static_cast<uint32>(
            ext_TimeStep / 50.0f * 1000.0f);

        if ((type & ~3) == 4 && slot.m_fuelTime <= 200) {
            for (int32 j = 0; j < 3; ++j) {
                if (slot.m_fuelOffsetDist[j] <= 0.0f)
                    continue;
                const float dist = std::fma(
                    slot.m_fuelSpeed[j],
                    static_cast<float>(slot.m_fuelTime) * 0.001f,
                    slot.m_fuelOffsetDist[j]);
                CVector fxPos(
                    std::fma(slot.m_fuelDir[j].x, dist, pos.x),
                    std::fma(slot.m_fuelDir[j].y, dist, pos.y),
                    std::fma(slot.m_fuelDir[j].z, dist, pos.z));
                void* fxSystem = ext_CreateFxSystem(
                    g_fxMan,
                    const_cast<char*>("explosion_fuel_car"), &fxPos,
                    nullptr, 0);
                if (fxSystem)
                    ext_FxPlayAndKill(fxSystem);
            }
        }
    }
}

bool CExplosion::TestForExplosionInArea(int32 type, float x1,
                                        float x2, float y1, float y2,
                                        float z1, float z2) {
    for (int32 i = 0; i < kNumExplosions; ++i) {
        const CExplosion& slot = gaExplosion[i];
        if (!slot.m_cExplosionActive)
            continue;
        if (type != -1 && slot.m_eExplosionType != type)
            continue;
        const CVector& pos = slot.m_vecExplosionPosition;
        if (pos.x < x1 || pos.x > x2 || pos.y < y1 || pos.y > y2 ||
            pos.z < z1 || pos.z > z2)
            continue;
        return true;
    }
    return false;
}

void CExplosion::RemoveAllExplosionsInArea(CVector pos,
                                           float radius) {
    const float radiusSq = radius * radius;
    for (int32 i = 0; i < kNumExplosions; ++i) {
        CExplosion& slot = gaExplosion[i];
        if (!slot.m_cExplosionActive)
            continue;
        const float dx = pos.x - slot.m_vecExplosionPosition.x;
        const float dy = pos.y - slot.m_vecExplosionPosition.y;
        const float dz = pos.z - slot.m_vecExplosionPosition.z;
        const float distSq =
            std::fma(dz, dz, std::fma(dx, dx, dy * dy));
        if (distSq < radiusSq)
            slot.m_cExplosionActive = 0;
    }
}
