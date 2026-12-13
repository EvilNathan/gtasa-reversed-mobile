// CFireManager — see FireManager.h for scope/status. Bodies
// from the arm64 disassembly of the locked target build;
// addresses in the header. Status: reversed, NOT verified.
// Claims TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Entity fields are reached by raw offset (the owning headers
// carry placeholders that cannot be included here):
//   +0x08 transform position, +0x18 matrix ptr (position at
//   matrix+0x30 when set), +0x28 flags qword (bit 16 tested in
//   Update), +0x5A entity type in low 3 bits (2 vehicle,
//   3 ped, 4 object), +0x66 flag byte (bit 3 blocks StartFire
//   on vehicle/ped), vehicle fire ptr +0x5F8, ped fire ptr
//   +0x900, object fire ptr +0x1CC (packed, unaligned),
//   vehicle +0x720 (== 6 picks crime 14 over 13), vehicle
//   +0x734 int and damage manager at +0x758. Field names for
//   these offsets are BELUM TERBUKTI unless noted.

#include "FireManager.h"

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>

// ---- external functions (mangled name = asm label) ----
#define EXT(ret, name, mangled, args) \
    extern ret name args __asm__(mangled)

EXT(void, ext_FireProcessFire, "_ZN5CFire11ProcessFireEv",
    (CFire*)); // 0x4D3AD4
EXT(void, ext_FxKill, "_ZN10FxSystem_c4KillEv", (void*)); // 0x43F2F0
EXT(void, ext_FxPlay, "_ZN10FxSystem_c4PlayEv", (void*)); // 0x43F08C
EXT(void, ext_FxPlayAndKill, "_ZN10FxSystem_c11PlayAndKillEv",
    (void*)); // 0x43F1F8
EXT(void*, ext_CreateFxSystem,
    "_ZN11FxManager_c14CreateFxSystemEPcP5RwV3dP11RwMatrixTagh",
    (void*, char*, CVector*, void*, uint8)); // 0x43E520
EXT(void, ext_FxPrtMultCtor, "_ZN11FxPrtMult_cC2Efffffff",
    (void*, float, float, float, float, float, float,
     float)); // 0x440764
EXT(void, ext_FxAddParticle,
    "_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_cfffh",
    (void*, CVector*, CVector*, float, void*, float, float, float,
     uint8)); // 0x43F3C0
EXT(void, ext_RegisterReference, "_ZN7CEntity17RegisterReferenceEPPS_",
    (CEntity*, CEntity**)); // 0x4F3B58
EXT(void, ext_CleanUpOldReference,
    "_ZN7CEntity19CleanUpOldReferenceEPPS_",
    (CEntity*, CEntity**)); // 0x4F3E0C
EXT(bool, ext_GetWaterLevelNoWaves,
    "_ZN11CWaterLevel20GetWaterLevelNoWavesEfffPfS0_S0_",
    (float, float, float, float*, float*, float*)); // 0x6BA8DC
EXT(bool, ext_LaRiotsActiveHere, "_ZN10CGameLogic17LaRiotsActiveHereEv",
    ()); // 0x3CF7C4
EXT(float, ext_FindGroundZFor3DCoord,
    "_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity",
    (float, float, float, bool*, CEntity**)); // 0x50F408
EXT(void, ext_VectorNormalise, "_ZN7CVector9NormaliseEv",
    (CVector*)); // 0x5390C8
EXT(bool, ext_StoreStaticShadow,
    "_ZN8CShadows17StoreStaticShadowEyhP9RwTextureP7CVectorffffshhhfffbf",
    (uint64, uint8, void*, CVector*, float, float, float, float,
     int16, uint8, uint8, uint8, float, float, float, bool,
     float)); // 0x6DD6A4
EXT(bool, ext_PedIsPedInControl, "_ZN4CPed14IsPedInControlEv",
    (CEntity*)); // 0x597A0C
EXT(bool, ext_PedIsPlayer, "_ZNK4CPed8IsPlayerEv",
    (const CEntity*)); // 0x595400
EXT(void*, ext_FindPlayerPed, "_Z13FindPlayerPedi", (int32)); // 0x4EFAE0
EXT(void, ext_ReportCrime,
    "_ZN6CCrime11ReportCrimeE10eCrimeTypeP7CEntityP4CPed",
    (int32, CEntity*, CEntity*)); // 0x4C9E00
EXT(uint32, ext_GetEngineStatus,
    "_ZNK14CDamageManager15GetEngineStatusEv",
    (const void*)); // 0x690A64
EXT(void, ext_SetEngineStatus, "_ZN14CDamageManager15SetEngineStatusEj",
    (void*, uint32)); // 0x690A50
EXT(int32, ext_GetNewUniqueScriptThingIndex,
    "_ZN11CTheScripts28GetNewUniqueScriptThingIndexEih",
    (int32, uint8)); // 0x4161A0

// ---- external globals (asm label = original symbol) ----
extern CFireManager gFireManager __asm__("gFireManager"); // 0xBC12D8
extern char g_fxMan[] __asm__("g_fxMan");                 // 0xA06380
extern char g_fx[] __asm__("g_fx");                       // 0xA062A8
extern void* gpShadowExplosionTex
    __asm__("gpShadowExplosionTex"); // 0xCEB1E8
extern char TheCamera[] __asm__("TheCamera"); // 0xBBA8D0
extern uint32 ext_TimeInMs
    __asm__("_ZN6CTimer22m_snTimeInMillisecondsE"); // 0xBDC558
extern uint32 ext_PrevTimeInMs
    __asm__("_ZN6CTimer30m_snPreviousTimeInMillisecondsE"); // 0xBDC564
extern float ext_TimeStep
    __asm__("_ZN6CTimer12ms_fTimeStepE"); // 0xBDC580
extern uint32 ext_FrameCounter
    __asm__("_ZN6CTimer14m_FrameCounterE"); // 0xBDC590
extern void* ext_pActiveScripts
    __asm__("_ZN11CTheScripts14pActiveScriptsE"); // 0x9A2028

namespace {

constexpr int32 kNumFires = 60;
// rand() scale, .rodata 0x70C0E0: 2^-31 as float.
constexpr float kRandScale = 4.656612873077393e-10f;

char* Raw(void* p) { return static_cast<char*>(p); }
const char* Raw(const void* p) {
    return static_cast<const char*>(p);
}

uint32 EntityType(const CEntity* entity) {
    return static_cast<uint8>(Raw(entity)[0x5A]) & 7u;
}

// Position via matrix+0x30 when a matrix is allocated, else the
// simple transform at +0x08 (TERAMATI in every StartFire).
CVector EntityPos(const CEntity* entity) {
    const char* mat = *reinterpret_cast<char* const*>(Raw(entity) + 0x18);
    const float* p = reinterpret_cast<const float*>(
        mat ? mat + 0x30 : Raw(entity) + 0x08);
    return CVector(p[0], p[1], p[2]);
}

// The entity's own fire back-pointer slot, or nullptr for types
// other than vehicle (2) / ped (3). Object (4) is handled only
// where the original does (StartFire entity overload).
CFire** EntityFireSlot(CEntity* entity) {
    switch (EntityType(entity)) {
    case 2:
        return reinterpret_cast<CFire**>(Raw(entity) + 0x5F8);
    case 3:
        return reinterpret_cast<CFire**>(Raw(entity) + 0x900);
    default:
        return nullptr;
    }
}

void KillFx(CFire* fire) {
    if (fire->m_fxSysPtr) {
        ext_FxKill(fire->m_fxSysPtr);
        fire->m_fxSysPtr = nullptr;
    }
}

// Fx name by strength: > 2 "fire_large", > 1 "fire_med", else
// "fire" (TERAMATI; NaN falls to "fire"). Create + Play.
void CreateFireFx(CFire* fire, CVector* pos) {
    const float strength = fire->m_Strength;
    char* name = const_cast<char*>(strength > 2.0f   ? "fire_large"
                                   : strength > 1.0f ? "fire_med"
                                                     : "fire");
    fire->m_fxSysPtr = static_cast<FxSystem_c*>(
        ext_CreateFxSystem(g_fxMan, name, pos, nullptr, 1));
    if (fire->m_fxSysPtr)
        ext_FxPlay(fire->m_fxSysPtr);
}

// Inlined CFire::Extinguish body. mask 0xE6 keeps the script
// flag (CFire::Extinguish itself, 0x4D31FC); mask 0xE4 also
// clears it (Shutdown/ExtinguishPoint/RemoveScriptFire paths).
// No-op when inactive. Clears the vehicle/ped back-pointer,
// cleans up the entity reference, nulls m_pEntityOnFire.
void ExtinguishInline(CFire* fire, uint8 mask) {
    if (!fire->m_bActive)
        return;
    fire->m_nFlags = static_cast<uint8>((fire->m_nFlags & mask) | 0x10);
    fire->m_nTimeToBurn = 0;
    KillFx(fire);
    CEntity* entity = fire->m_pEntityOnFire;
    if (!entity)
        return;
    if (CFire** slot = EntityFireSlot(entity))
        *slot = nullptr;
    entity = fire->m_pEntityOnFire; // reloaded in the original
    if (entity)
        ext_CleanUpOldReference(entity, &fire->m_pEntityOnFire);
    fire->m_pEntityOnFire = nullptr;
}

// Clean up the old reference in a slot, store, register new.
void SetEntityRef(CEntity** slot, CEntity* entity) {
    if (*slot)
        ext_CleanUpOldReference(*slot, slot);
    *slot = entity;
    if (entity)
        ext_RegisterReference(entity, slot);
}

void InitFire(CFire& fire) {
    // Top 3 flag bits survive; noise + first-generation set,
    // active/script/being-extinguished cleared.
    fire.m_nFlags = static_cast<uint8>((fire.m_nFlags & 0xE0) | 0x14);
    fire.ScriptReferenceIndex = 1;
    fire.m_vLocation = CVector(0.0f, 0.0f, 0.0f);
    fire.m_pEntityOnFire = nullptr;
    fire.m_pEntityStartedFire = nullptr;
    fire.m_nTimeToBurn = 0;
    fire.m_Strength = 1.0f;
    fire.m_nNumGenerationsAllowed = 100;
    fire.m_RemovalDist = 60;
    fire.m_fxSysPtr = nullptr;
}

// min(global max, generations) as a byte (TERAMATI: reads the
// global gFireManager, not `this`).
int8 ClampGenerations(int8 generations) {
    const int32 maxGen = gFireManager.m_nMaxGenerationsAllowed;
    return static_cast<int8>(maxGen > generations ? generations : maxGen);
}

float DistSq(const CVector& a, const CVector& b) {
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    const float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

} // namespace

// 0x4D302C. The array construction loop and the inlined Init()
// run the same per-fire initialisation twice (TERAMATI).
CFireManager::CFireManager() {
    for (CFire& fire : m_Fires)
        InitFire(fire);
    Init();
}

CFireManager::~CFireManager() {} // 0x4D313C, single ret

// 0x4D30DC.
void CFireManager::Init() {
    for (CFire& fire : m_Fires)
        InitFire(fire);
    m_nMaxGenerationsAllowed = 999999;
}

// 0x4D3140. Clears the script flag on every fire, then
// extinguishes the active ones.
void CFireManager::Shutdown() {
    for (CFire& fire : m_Fires) {
        fire.m_nFlags = static_cast<uint8>(fire.m_nFlags & 0xFD);
        ExtinguishInline(&fire, 0xE4);
    }
}

// 0x4D3288.
CFire* CFireManager::GetNextFreeFire(bool8 steal) {
    for (CFire& fire : m_Fires) {
        if ((fire.m_nFlags & 3) == 0)
            return &fire;
    }
    if (!steal)
        return nullptr;
    for (CFire& fire : m_Fires) {
        // Steal the first fire missing script or first-gen;
        // only script+first-generation fires are protected.
        if ((0x12 & ~fire.m_nFlags) != 0) {
            fire.m_nFlags = static_cast<uint8>(fire.m_nFlags & 0xFD);
            ExtinguishInline(&fire, 0xE4);
            return &fire;
        }
    }
    return nullptr;
}

// 0x4D3380 (vectorised in the original; same count).
uint16 CFireManager::GetNumOfNonScriptFires() {
    uint16 count = 0;
    for (const CFire& fire : m_Fires) {
        if ((fire.m_nFlags & 3) == 1)
            ++count;
    }
    return count;
}

// 0x4D47A4.
CFire* CFireManager::FindNearestFire(const CVector& pos,
                                     bool ignoreExtinguishing,
                                     bool ignoreScript) {
    CFire* nearest = nullptr;
    float bestDistSq = 3.4028234663852886e38f; // FLT_MAX, .rodata
    for (CFire& fire : m_Fires) {
        if (!fire.m_bActive)
            continue;
        if (fire.m_bCreatedByScript && ignoreScript)
            continue;
        if (fire.m_bBeingExtinguished && ignoreExtinguishing)
            continue;
        if (fire.m_pEntityOnFire &&
            EntityType(fire.m_pEntityOnFire) == 3)
            continue;
        const float dx = fire.m_vLocation.x - pos.x;
        const float dy = fire.m_vLocation.y - pos.y;
        const float distSq = dx * dx + dy * dy; // z ignored
        if (distSq < bestDistSq) {
            bestDistSq = distSq;
            nearest = &fire;
        }
    }
    return nearest;
}

// 0x4D45B0.
CFire* CFireManager::StartFire(CVector pos, float /*strength*/,
                               bool8 /*makesNoise*/,
                               CEntity* entityStartedFire,
                               uint32 timeToBurn, int8 numGenerations,
                               bool8 /*firstGeneration*/) {
    float waterLevel = 0.0f;
    if (ext_GetWaterLevelNoWaves(pos.x, pos.y, pos.z, &waterLevel,
                                 nullptr, nullptr) &&
        waterLevel > pos.z)
        return nullptr;
    CFire* fire = nullptr;
    for (CFire& candidate : m_Fires) {
        if ((candidate.m_nFlags & 3) == 0) {
            fire = &candidate;
            break;
        }
    }
    if (!fire)
        return nullptr;
    fire->m_vLocation = pos;
    fire->m_nFlags =
        static_cast<uint8>((fire->m_nFlags & 0xE8) | 0x15);
    // now + timeToBurn * (1 + rand * 2^-31 * 0.3), truncated
    // to uint32 (fcvtzu saturation/NaN semantics BELUM TERBUKTI
    // beyond the plain cast).
    const float burn = static_cast<float>(ext_TimeInMs) +
                       (1.0f + static_cast<float>(std::rand()) *
                                   kRandScale * 0.3f) *
                           static_cast<float>(timeToBurn);
    fire->m_nTimeToBurn = static_cast<uint32>(burn);
    if (fire->m_pEntityOnFire)
        ext_CleanUpOldReference(fire->m_pEntityOnFire,
                                &fire->m_pEntityOnFire);
    if (fire->m_pEntityStartedFire)
        ext_CleanUpOldReference(fire->m_pEntityStartedFire,
                                &fire->m_pEntityStartedFire);
    fire->m_pEntityOnFire = nullptr;
    fire->m_nFlags = static_cast<uint8>(fire->m_nFlags & 0xF7);
    fire->m_pEntityStartedFire = entityStartedFire;
    fire->m_Strength = 1.0f;
    fire->m_nNumGenerationsAllowed = ClampGenerations(numGenerations);
    if (entityStartedFire)
        ext_RegisterReference(entityStartedFire,
                              &fire->m_pEntityStartedFire);
    KillFx(fire);
    CreateFireFx(fire, &fire->m_vLocation);
    return fire;
}

// 0x4D48E0.
CFire* CFireManager::StartFire(CEntity* entityOnFire,
                               CEntity* entityStartedFire,
                               float /*strength*/,
                               bool8 /*makesNoise*/,
                               uint32 timeToBurn,
                               int8 numGenerations) {
    const uint32 type = EntityType(entityOnFire);
    if (type == 2) { // vehicle
        if (*EntityFireSlot(entityOnFire))
            return nullptr;
        if (*reinterpret_cast<int32*>(Raw(entityOnFire) + 0x734) == 0 &&
            ext_GetEngineStatus(Raw(entityOnFire) + 0x758) > 0xE0)
            return nullptr;
        if (Raw(entityOnFire)[0x66] & 8)
            return nullptr;
    } else if (type == 4) { // object, packed fire ptr at +0x1CC
        CFire* existing;
        std::memcpy(&existing, Raw(entityOnFire) + 0x1CC,
                    sizeof(existing));
        if (existing)
            return nullptr;
    } else if (type == 3) { // ped
        if (*EntityFireSlot(entityOnFire))
            return nullptr;
        if (!ext_PedIsPedInControl(entityOnFire))
            return nullptr;
        if (Raw(entityOnFire)[0x66] & 8)
            return nullptr;
    }
    CFire* fire = nullptr;
    for (CFire& candidate : m_Fires) {
        if ((candidate.m_nFlags & 3) == 0) {
            fire = &candidate;
            break;
        }
    }
    if (!fire)
        return nullptr;
    if (type == 2) {
        *EntityFireSlot(entityOnFire) = fire;
        if (entityStartedFire)
            ext_ReportCrime(15, entityOnFire, entityStartedFire);
    } else if (type == 4) {
        std::memcpy(Raw(entityOnFire) + 0x1CC, &fire, sizeof(fire));
    } else if (type == 3) {
        *EntityFireSlot(entityOnFire) = fire;
        ext_FindPlayerPed(-1); // result unused (TERAMATI)
        if (entityStartedFire) {
            const int32 crime =
                *reinterpret_cast<int32*>(Raw(entityOnFire) + 0x720) == 6
                    ? 14
                    : 13;
            ext_ReportCrime(crime, entityOnFire, entityStartedFire);
        }
    }
    fire->m_vLocation = EntityPos(entityOnFire);
    fire->m_nFlags =
        static_cast<uint8>((fire->m_nFlags & 0xE4) | 0x11);
    fire->m_Strength = 1.0f;
    if (type == 3 && ext_PedIsPlayer(entityOnFire)) {
        fire->m_nTimeToBurn = ext_TimeInMs + 2333;
    } else {
        // rand term: (rand & 0xFFFF) / 65536 * 1000, truncated.
        const int32 randTerm = static_cast<int32>(
            static_cast<float>(std::rand() & 0xFFFF) *
            (1.0f / 65536.0f) * 1000.0f);
        if (type == 2)
            fire->m_nTimeToBurn =
                ext_TimeInMs + static_cast<uint32>(randTerm) + 3000;
        else
            fire->m_nTimeToBurn = ext_TimeInMs + timeToBurn +
                                  static_cast<uint32>(randTerm);
    }
    SetEntityRef(&fire->m_pEntityOnFire, entityOnFire);
    SetEntityRef(&fire->m_pEntityStartedFire, entityStartedFire);
    fire->m_nFlags = static_cast<uint8>(fire->m_nFlags | 0x04);
    fire->m_nNumGenerationsAllowed = ClampGenerations(numGenerations);
    KillFx(fire);
    CreateFireFx(fire, &fire->m_vLocation);
    return fire;
}

// 0x4D5268.
int32 CFireManager::StartScriptFire(const CVector& pos,
                                    CEntity* entity,
                                    float /*strength*/,
                                    bool8 /*makesNoise*/,
                                    int8 numGenerations,
                                    int32 strengthInt) {
    if (entity) {
        const uint32 type = EntityType(entity);
        if (type == 2 || type == 3) {
            if (CFire* existing = *EntityFireSlot(entity)) {
                existing->m_nFlags =
                    static_cast<uint8>(existing->m_nFlags & 0xFD);
                ExtinguishInline(existing, 0xE6);
            }
            if (type == 2 &&
                *reinterpret_cast<int32*>(Raw(entity) + 0x734) == 0 &&
                ext_GetEngineStatus(Raw(entity) + 0x758) >= 0xE1)
                ext_SetEngineStatus(Raw(entity) + 0x758, 0xD7);
        }
    }
    CFire* fire = GetNextFreeFire(1);
    if (!fire)
        return -1;
    fire->m_nFlags = static_cast<uint8>(
        ((fire->m_nFlags | 0x07) & 0xE7) | 0x10);
    fire->m_vLocation = pos;
    fire->m_nNumGenerationsAllowed = ClampGenerations(numGenerations);
    SetEntityRef(&fire->m_pEntityOnFire, entity);
    SetEntityRef(&fire->m_pEntityStartedFire, nullptr);
    fire->m_Strength = static_cast<float>(strengthInt);
    if (!entity) {
        KillFx(fire);
        // Original passes the caller's pos pointer itself.
        CreateFireFx(fire, const_cast<CVector*>(&pos));
    } else if (EntityType(entity) == 2 || EntityType(entity) == 3) {
        *EntityFireSlot(entity) = fire;
        CVector fxPos = EntityPos(entity);
        KillFx(fire);
        CreateFireFx(fire, &fxPos);
    }
    // Other entity types get no fx at all (TERAMATI).
    const int32 index =
        static_cast<int32>(fire - m_Fires);
    return ext_GetNewUniqueScriptThingIndex(index, 5);
}

// 0x4D361C.
void CFireManager::Update() {
    for (CFire& fire : m_Fires) {
        if (fire.m_bActive)
            ext_FireProcessFire(&fire);
    }
    // Riot fires: once per second boundary while riots active.
    if (ext_LaRiotsActiveHere() &&
        ext_TimeInMs / 1000 != ext_PrevTimeInMs / 1000) {
        const float angle = static_cast<float>(std::rand()) *
                            kRandScale * 6.2831854820251465f;
        const float radius = 35.0f + static_cast<float>(std::rand()) *
                                         kRandScale * 25.0f;
        const float sinAngle = std::sin(angle);
        const float cosAngle = std::cos(angle);
        const char* camMat =
            *reinterpret_cast<char* const*>(TheCamera + 0x18);
        const float* camPos = reinterpret_cast<const float*>(
            camMat ? camMat + 0x30 : TheCamera + 0x08);
        CVector target(sinAngle * radius + camPos[0],
                       cosAngle * radius + camPos[1], 10.0f);
        bool found = false;
        CEntity* groundEntity = nullptr;
        target.z = ext_FindGroundZFor3DCoord(
            target.x, target.y, camPos[2] + 10.0f, &found,
            &groundEntity);
        CVector dir(target.x - camPos[0], target.y - camPos[1],
                    target.z - camPos[2]);
        ext_VectorNormalise(&dir);
        float forwardX, forwardY, forwardZ;
        if (camMat) {
            const float* mat =
                reinterpret_cast<const float*>(camMat);
            forwardX = mat[4]; // +0x10
            forwardY = mat[5]; // +0x14
            forwardZ = mat[6]; // +0x18
        } else {
            const float heading =
                *reinterpret_cast<const float*>(TheCamera + 0x14);
            forwardX = -std::sin(heading);
            forwardY = std::cos(heading);
            forwardZ = 0.0f;
        }
        if (groundEntity && found &&
            (*reinterpret_cast<const uint64*>(Raw(groundEntity) +
                                              0x28) >>
                 16) &
                1 &&
            target.z > 0.5f) {
            const double dot = static_cast<double>(
                (forwardY * dir.y + forwardX * dir.x) +
                forwardZ * dir.z);
            if (dot > 0.2 || (std::rand() & 1)) {
                void* fx = ext_CreateFxSystem(
                    g_fxMan, const_cast<char*>("riot_smoke"),
                    &target, nullptr, 1);
                if (fx)
                    ext_FxPlayAndKill(fx);
            } else {
                std::rand(); // consumed, result unused (TERAMATI)
                StartFire(target, 0.0f, 0, nullptr, 30000, 5, 0);
            }
        }
    }
    // Clustered static shadows: repeatedly take the strongest
    // unclustered active fire, absorb active fires within 6.0
    // (XY) of it, and stamp a shadow if the cluster is strong.
    int32 remaining = 0;
    for (const CFire& fire : m_Fires) {
        if (fire.m_bActive)
            ++remaining;
    }
    if (remaining < 1)
        return;
    bool clustered[kNumFires] = {};
    while (remaining > 0) {
        int32 strongest = -1;
        float bestStrength = -1.0f;
        for (int32 i = 0; i < kNumFires; ++i) {
            if (clustered[i] || !m_Fires[i].m_bActive)
                continue;
            if (m_Fires[i].m_Strength > bestStrength) {
                bestStrength = m_Fires[i].m_Strength;
                strongest = i;
            }
        }
        // strongest < 0 only if every remaining strength is
        // NaN or <= -1; the original then reads m_Fires[-1]
        // (BELUM TERBUKTI edge, not reproduced).
        if (strongest < 0)
            break;
        CFire& centre = m_Fires[strongest];
        float totalStrength = 0.0f;
        int32 intStrength = 0;
        for (int32 i = 0; i < kNumFires; ++i) {
            if (clustered[i] || !m_Fires[i].m_bActive)
                continue;
            const float dx =
                m_Fires[i].m_vLocation.x - centre.m_vLocation.x;
            const float dy =
                m_Fires[i].m_vLocation.y - centre.m_vLocation.y;
            if (std::sqrt(dx * dx + dy * dy) >= 6.0f)
                continue;
            clustered[i] = true;
            --remaining;
            totalStrength += m_Fires[i].m_Strength;
            // fcvtps: round toward +infinity.
            intStrength += static_cast<int32>(
                std::ceil(m_Fires[i].m_Strength));
        }
        if (intStrength == 0 || totalStrength <= 4.0f)
            continue;
        float intensity = totalStrength - 3.0f;
        if (intensity > 7.0f)
            intensity = 7.0f;
        const float scale = 0.6f + static_cast<float>(std::rand()) *
                                       kRandScale * 0.4f;
        CVector pos = centre.m_vLocation;
        pos.z += 5.0f;
        ext_StoreStaticShadow(
            static_cast<uint64>(
                reinterpret_cast<uintptr_t>(&centre)),
            2, gpShadowExplosionTex, &pos, intensity * 1.2f, 0.0f,
            0.0f, intensity * -1.2f, 0,
            static_cast<uint8>(static_cast<int32>(scale * 64.0f)),
            static_cast<uint8>(
                static_cast<int32>(scale * 50.0f)),
            static_cast<uint8>(static_cast<int32>(scale * 32.0f)),
            10.0f, 1.0f, 40.0f, false, 0.0f);
    }
}

// 0x4D4D8C.
void CFireManager::ExtinguishPoint(CVector pos, float radius) {
    const float radiusSq = radius * radius;
    for (CFire& fire : m_Fires) {
        if (fire.m_bActive &&
            DistSq(pos, fire.m_vLocation) < radiusSq)
            ExtinguishInline(&fire, 0xE4);
    }
}

// 0x4D4E80.
bool CFireManager::ExtinguishPointWithWater(CVector pos,
                                            float radius,
                                            float strengthLoss) {
    const float radiusSq = radius * radius;
    bool changed = false;
    for (CFire& fire : m_Fires) {
        if (!fire.m_bActive ||
            DistSq(pos, fire.m_vLocation) >= radiusSq)
            continue;
        float damage = strengthLoss / 50.0f * ext_TimeStep;
        if (ext_pActiveScripts) {
            const char* script =
                static_cast<const char*>(ext_pActiveScripts);
            const char* next =
                *reinterpret_cast<char* const*>(script);
            if (std::strcmp(script + 0x10, "firetru") == 0 ||
                std::strcmp(next + 0x10, "firetru") == 0)
                damage *= 24.0f;
        }
        const float oldStrength = fire.m_Strength;
        fire.m_Strength = oldStrength - damage;
        if ((ext_FrameCounter & 3) == 0) {
            // Steam particles at a jittered fire position.
            CVector steamPos = fire.m_vLocation;
            steamPos.x +=
                static_cast<float>((std::rand() & 0xFF) - 128) *
                0.01f;
            steamPos.y +=
                static_cast<float>((std::rand() & 0xFF) - 128) *
                0.01f;
            steamPos.z +=
                static_cast<float>(std::rand() & 0xFF) * 0.005f;
            alignas(8) char mult[0x1C];
            ext_FxPrtMultCtor(mult, 1.0f, 1.0f, 1.0f, 0.6f, 0.75f,
                              0.0f, 0.4f);
            void* smoke = *reinterpret_cast<void**>(g_fx + 0x48);
            CVector vel1(0.0f, 0.0f, 0.8f);
            CVector vel2(0.0f, 0.0f, 1.4f);
            ext_FxAddParticle(smoke, &steamPos, &vel1, 0.0f, mult,
                              -1.0f, 1.2f, 0.6f, 0);
            ext_FxAddParticle(smoke, &steamPos, &vel2, 0.0f, mult,
                              -1.0f, 1.2f, 0.6f, 0);
            fire.m_nFlags =
                static_cast<uint8>(fire.m_nFlags | 0x08);
        }
        if (fire.m_Strength < 0.0f) {
            ExtinguishInline(&fire, 0xE6);
            changed = true;
        } else if (static_cast<int32>(oldStrength) !=
                   static_cast<int32>(fire.m_Strength)) {
            KillFx(&fire);
            changed = true;
            CreateFireFx(&fire, &fire.m_vLocation);
        }
    }
    return changed;
}

// 0x4D55E8. No bounds check (TERAMATI).
bool8 CFireManager::IsScriptFireExtinguished(int16 index) {
    return static_cast<bool8>(~m_Fires[index].m_nFlags & 1);
}

// 0x4D5604.
void CFireManager::RemoveScriptFire(int16 index) {
    CFire& fire = m_Fires[index];
    if (!fire.m_bCreatedByScript)
        return;
    fire.m_nFlags = static_cast<uint8>(fire.m_nFlags & 0xFD);
    ExtinguishInline(&fire, 0xE4);
}

// 0x4D56C4.
void CFireManager::RemoveAllScriptFires() {
    for (CFire& fire : m_Fires) {
        if (!fire.m_bCreatedByScript)
            continue;
        fire.m_nFlags = static_cast<uint8>(fire.m_nFlags & 0xFD);
        ExtinguishInline(&fire, 0xE4);
    }
}

// 0x4D5784.
void CFireManager::ClearAllScriptFireFlags() {
    for (CFire& fire : m_Fires)
        fire.m_nFlags = static_cast<uint8>(fire.m_nFlags & 0xFD);
}

// 0x4D57A8.
void CFireManager::SetScriptFireAudio(int16 index, bool audio) {
    CFire& fire = m_Fires[index];
    fire.m_nFlags = static_cast<uint8>(
        audio ? (fire.m_nFlags | 0x04) : (fire.m_nFlags & 0xFB));
}

// 0x4D57D4.
CVector& CFireManager::GetScriptFireCoords(int16 index) {
    return m_Fires[index].m_vLocation;
}

// 0x4D57E8.
int32 CFireManager::GetNumFiresInRange(CVector* pos, float radius) {
    int32 count = 0;
    for (const CFire& fire : m_Fires) {
        if ((fire.m_nFlags & 3) != 1)
            continue;
        const float dx = fire.m_vLocation.x - pos->x;
        const float dy = fire.m_vLocation.y - pos->y;
        if (std::sqrt(dx * dx + dy * dy) <= radius)
            ++count;
    }
    return count;
}

// 0x4D583C.
int32 CFireManager::GetNumFiresInArea(float x1, float y1, float z1,
                                      float x2, float y2, float z2) {
    int32 count = 0;
    for (const CFire& fire : m_Fires) {
        if ((fire.m_nFlags & 3) != 1)
            continue;
        const CVector& loc = fire.m_vLocation;
        if (loc.x >= x1 && loc.x <= x2 && loc.y >= y1 &&
            loc.y <= y2 && loc.z >= z1 && loc.z <= z2)
            ++count;
    }
    return count;
}

// 0x4D4C30.
bool CFireManager::PlentyFiresAvailable() {
    int32 inactive = 0;
    for (const CFire& fire : m_Fires) {
        if (fire.m_bActive)
            continue;
        if (inactive > 4)
            return true;
        ++inactive;
    }
    return false;
}
