// CFire — see Fire.h for scope/status/conflict note. Bodies
// from the arm64 disassembly of the locked target build;
// addresses in the header. Status: reversed, NOT verified.
// Claims TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Entity/pool fields are reached by raw offset (the owning
// headers carry placeholders that cannot be included here):
// entity +0x08 transform position, +0x18 matrix ptr (position
// at matrix+0x30), +0x32 model index (int16), +0x5A type in
// low 3 bits (2 vehicle, 3 ped, 4 object), +0x66 flag byte
// (bit 3), +0x68 velocity; vehicle fire ptr +0x5F8, ped fire
// ptr +0x900, ped +0x54C / +0x585 / +0x64 / +0x708 (vehicle
// ptr) / +0x150, vehicle +0x634 float / +0x734 int / +0x738
// int, vtable slot +0x168. Pool: +0x00 objects, +0x08 flag
// bytes (signed, < 0 = free), +0x10 count. Field names for
// these offsets are BELUM TERBUKTI unless noted.

#include "Fire.h"

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>

// ---- external functions (mangled name = asm label) ----
#define EXT(ret, name, mangled, args) \
    extern ret name args __asm__(mangled)

EXT(void, ext_FxKill, "_ZN10FxSystem_c4KillEv", (void*)); // 0x43F2F0
EXT(void, ext_FxPlay, "_ZN10FxSystem_c4PlayEv", (void*)); // 0x43F08C
EXT(void*, ext_CreateFxSystem,
    "_ZN11FxManager_c14CreateFxSystemEPcP5RwV3dP11RwMatrixTagh",
    (void*, char*, void*, void*, uint8)); // 0x43E520
EXT(void, ext_FxSetOffsetPos, "_ZN10FxSystem_c12SetOffsetPosEP5RwV3d",
    (void*, CVector*));
EXT(void, ext_FxSetConstTime, "_ZN10FxSystem_c12SetConstTimeEhf",
    (void*, uint8, float));
EXT(void, ext_CleanUpOldReference,
    "_ZN7CEntity19CleanUpOldReferenceEPPS_",
    (CEntity*, CEntity**)); // 0x4F3E0C
EXT(void, ext_InflictDamage,
    "_ZN8CVehicle13InflictDamageEP7CEntity11eWeaponTypef7CVector",
    (CEntity*, CEntity*, int32, float, CVector));
EXT(void, ext_AllocateMatrix, "_ZN10CPlaceable14AllocateMatrixEv",
    (CEntity*));
EXT(void, ext_UpdateMatrix,
    "_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix",
    (const void*, void*));
EXT(CVector, ext_MatrixTimesVector, "_ZmlRK7CMatrixRK7CVector",
    (const void*, const CVector&));
EXT(bool, ext_PedIsPlayer, "_ZNK4CPed8IsPlayerEv",
    (const CEntity*)); // 0x595400
EXT(bool, ext_PedIsAlive, "_ZNK4CPed7IsAliveEv", (const CEntity*));
EXT(void*, ext_FindPlayerVehicle, "_Z17FindPlayerVehicleib",
    (int32, bool));
EXT(void*, ext_FindPlayerPed, "_Z13FindPlayerPedi", (int32)); // 0x4EFAE0
EXT(void, ext_DoStuffToGoOnFire,
    "_ZN10CPlayerPed17DoStuffToGoOnFireEv", (void*));
EXT(void*, ext_StartFireEntity,
    "_ZN12CFireManager9StartFireEP7CEntityS1_fhja",
    (CFireManager*, CEntity*, CEntity*, float, uint8, uint32,
     int8)); // 0x4D48E0, reversed in FireManager.cpp
EXT(int32, ext_FindTyreNearestPoint,
    "_ZN8CVehicle20FindTyreNearestPointEff", (CEntity*, float, float));
EXT(void, ext_ObjectFireDamage,
    "_ZN7CObject16ObjectFireDamageEfP7CEntity",
    (CEntity*, float, CEntity*));
EXT(void, ext_TryToStartFireAtCoors,
    "_ZN13CCreepingFire21TryToStartFireAtCoorsE7CVectorabbf",
    (CVector, int8, bool, bool, float)); // 0x4D4C6C, not reversed
EXT(void, ext_VectorNormalise, "_ZN7CVector9NormaliseEv",
    (CVector*)); // 0x5390C8, reversed in Vector.cpp
EXT(void, ext_AddLight,
    "_ZN12CPointLights8AddLightEh7CVectorS0_ffffhbP7CEntity",
    (uint8, CVector, CVector, float, float, float, float, uint8,
     bool, CEntity*));

// ---- external globals (asm label = original symbol) ----
extern CFireManager gFireManager __asm__("gFireManager"); // 0xBC12D8
extern char g_fxMan[] __asm__("g_fxMan");                 // 0xA06380
extern char TheCamera[] __asm__("TheCamera");             // 0xBBA8D0
extern float ext_TimeStep
    __asm__("_ZN6CTimer12ms_fTimeStepE"); // 0xBDC580
extern uint32 ext_TimeInMs
    __asm__("_ZN6CTimer22m_snTimeInMillisecondsE"); // 0xBDC558
extern void** ext_ModelInfoPtrs
    __asm__("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern void* ext_VehiclePool __asm__("_ZN6CPools15ms_pVehiclePoolE");
extern void* ext_ObjectPool __asm__("_ZN6CPools14ms_pObjectPoolE");

namespace {

// rand() scale, .rodata 0x70C0E0: 2^-31 as float.
constexpr float kRandScale = 4.656612873077393e-10f;

char* Raw(void* p) { return static_cast<char*>(p); }
const char* Raw(const void* p) {
    return static_cast<const char*>(p);
}

uint32 EntityType(const CEntity* entity) {
    return static_cast<uint8>(Raw(entity)[0x5A]) & 7u;
}

// Position via matrix+0x30 when a matrix is allocated, else
// the simple transform at +0x08 (TERAMATI throughout).
CVector EntityPos(const CEntity* entity) {
    const char* mat = *reinterpret_cast<char* const*>(Raw(entity) + 0x18);
    const float* p = reinterpret_cast<const float*>(
        mat ? mat + 0x30 : Raw(entity) + 0x08);
    return CVector(p[0], p[1], p[2]);
}

float DistSq(const CVector& a, const CVector& b) {
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    const float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

void KillFx(CFire* fire) {
    if (fire->m_fxSysPtr) {
        ext_FxKill(fire->m_fxSysPtr);
        fire->m_fxSysPtr = nullptr;
    }
}

// Fx name by strength: > 2 "fire_large", > 1 "fire_med", else
// "fire" (TERAMATI; NaN falls to "fire"). Create + Play.
void CreateFireFx(CFire* fire, void* pos, void* matrix) {
    const float strength = fire->m_Strength;
    char* name = const_cast<char*>(strength > 2.0f   ? "fire_large"
                                   : strength > 1.0f ? "fire_med"
                                                     : "fire");
    fire->m_fxSysPtr = static_cast<FxSystem_c*>(
        ext_CreateFxSystem(g_fxMan, name, pos, matrix, 1));
    if (fire->m_fxSysPtr)
        ext_FxPlay(fire->m_fxSysPtr);
}

// Inlined CFire::Extinguish body (mask 0xE6). No-op when
// inactive. Clears the vehicle/ped back-pointer slot,
// cleans up the entity reference, nulls m_pEntityOnFire.
void ExtinguishInline(CFire* fire) {
    if (!fire->m_bActive)
        return;
    fire->m_nFlags = static_cast<uint8>((fire->m_nFlags & 0xE6) | 0x10);
    fire->m_nTimeToBurn = 0;
    KillFx(fire);
    CEntity* entity = fire->m_pEntityOnFire;
    if (!entity)
        return;
    const uint32 type = EntityType(entity);
    if (type == 2 || type == 3) {
        *reinterpret_cast<CFire**>(Raw(entity) +
                                   (type == 2 ? 0x5F8 : 0x900)) =
            nullptr;
        entity = fire->m_pEntityOnFire; // reloaded in the original
        if (!entity) {
            fire->m_pEntityOnFire = nullptr;
            return;
        }
    }
    ext_CleanUpOldReference(entity, &fire->m_pEntityOnFire);
    fire->m_pEntityOnFire = nullptr;
}

void InitFire(CFire* fire) {
    // Top 3 flag bits survive; noise + first-generation set,
    // active/script/being-extinguished cleared. Pad bytes at
    // 0x01 and 0x2A..0x2F are untouched (TERAMATI).
    fire->m_nFlags = static_cast<uint8>((fire->m_nFlags & 0xE0) | 0x14);
    fire->ScriptReferenceIndex = 1;
    fire->m_vLocation = CVector(0.0f, 0.0f, 0.0f);
    fire->m_pEntityOnFire = nullptr;
    fire->m_pEntityStartedFire = nullptr;
    fire->m_nTimeToBurn = 0;
    fire->m_Strength = 1.0f;
    fire->m_nNumGenerationsAllowed = 100;
    fire->m_RemovalDist = 60;
    fire->m_fxSysPtr = nullptr;
}

// Pool iteration, highest index first (TERAMATI): objects at
// pool+0x00, signed flag bytes at pool+0x08 (< 0 = free),
// count at pool+0x10. Returns each live object or nullptr.
struct PoolIter {
    char* objects;
    const int8* flags;
    int32 index; // next index + 1
    std::size_t stride;
    CEntity* Next() {
        while (index > 0) {
            --index;
            if (flags[index] < 0)
                continue;
            char* obj = objects + index * stride;
            if (obj)
                return reinterpret_cast<CEntity*>(obj);
        }
        return nullptr;
    }
};

PoolIter MakePool(void* pool, std::size_t stride) {
    char* p = Raw(pool);
    return {*reinterpret_cast<char**>(p),
            *reinterpret_cast<const int8**>(p + 0x08),
            *reinterpret_cast<int32*>(p + 0x10), stride};
}

} // namespace

extern "C" {

// 0x4D2FA8. Byte-identical to Initialise in the original.
void CFire_Ctor(CFire* fire) { InitFire(fire); }
void CFire_CtorComplete(CFire* fire) { InitFire(fire); }

// 0x4D3028.
void CFire_Dtor(CFire*) {}
void CFire_DtorComplete(CFire*) {}

// 0x4D2FE8.
void CFire_Initialise(CFire* fire) { InitFire(fire); }

// 0x4D31FC.
void CFire_Extinguish(CFire* fire) { ExtinguishInline(fire); }

// 0x4D4840.
void CFire_CreateFxSysForStrength(CFire* fire, RwV3d* pos,
                                  RwMatrixTag* matrix) {
    KillFx(fire);
    CreateFireFx(fire, pos, matrix);
}

// 0x4D3AD4.
void CFire_ProcessFire(CFire* fire) {
    const float timeStep = ext_TimeStep;
    // Strength grows by timeStep * 0.002 capped at 3.
    // batch57 TERAMATI disasm 0x4D3B2C-0x4D3B3C:
    // fcvtzs int old/grown, cmp, fcsel s1,s1(grown),
    // s2(old),eq -- grown ditulis hanya bila bagian
    // int SAMA; bila int berubah nilai lama dipertahankan
    // (quirk; rev lama terbalik, batch56 firerope
    // F22+0x424 orig 0.001 vs rev 0).
    {
        const float old = fire->m_Strength;
        const float grown =
            std::fmin(timeStep * 0.002f + old, 3.0f);
        fire->m_Strength =
            static_cast<int32>(grown) == static_cast<int32>(old)
                ? grown
                : old;
    }

    CEntity* entity = fire->m_pEntityOnFire;
    if (entity) {
        fire->m_vLocation = EntityPos(entity);
        const uint32 type = EntityType(entity);
        if (type == 3) { // ped
            if (*reinterpret_cast<CFire**>(Raw(entity) + 0x900) !=
                fire) {
                ExtinguishInline(fire);
                return;
            }
            if ((*reinterpret_cast<uint32*>(Raw(entity) + 0x54C) &
                 ~1u) == 0x36)
                fire->m_vLocation.z -= 1.0f;
            char* vehicle =
                (Raw(entity)[0x585] & 1)
                    ? *reinterpret_cast<char**>(Raw(entity) + 0x708)
                    : nullptr;
            if (vehicle) {
                if (*reinterpret_cast<uint16*>(vehicle + 0x32) !=
                        0x197 &&
                    *reinterpret_cast<int32*>(vehicle + 0x734) == 0)
                    *reinterpret_cast<float*>(vehicle + 0x634) = 75.0f;
            } else if (!ext_PedIsPlayer(entity) &&
                       !ext_PedIsAlive(entity)) {
                // Dead, non-player ped not in a vehicle.
                *reinterpret_cast<uint32*>(Raw(entity) + 0x64) |=
                    0x20000000u;
            }
            if (fire->m_fxSysPtr) {
                const float* vel = reinterpret_cast<const float*>(
                    Raw(fire->m_pEntityOnFire) + 0x68);
                CVector pos(fire->m_vLocation.x +
                                vel[0] * (timeStep + timeStep),
                            fire->m_vLocation.y +
                                vel[1] * (timeStep + timeStep),
                            fire->m_vLocation.z +
                                vel[2] * (timeStep + timeStep));
                ext_FxSetOffsetPos(fire->m_fxSysPtr, &pos);
            }
        } else if (type == 2) { // vehicle
            if (*reinterpret_cast<CFire**>(Raw(entity) + 0x5F8) !=
                fire) {
                ExtinguishInline(fire);
                return;
            }
            if (!fire->m_bCreatedByScript) {
                ext_InflictDamage(
                    entity, fire->m_pEntityStartedFire, 0x25,
                    timeStep * 1.2f, CVector(0.0f, 0.0f, 0.0f));
                entity = fire->m_pEntityOnFire; // reloaded
            }
            if (*reinterpret_cast<int32*>(Raw(entity) + 0x734) == 0) {
                // Fire sits at a model-info offset point
                // (ptr at modelInfo+0x90, z + 0.15), transformed
                // by the vehicle matrix (allocated on demand).
                const int16 model =
                    *reinterpret_cast<int16*>(Raw(entity) + 0x32);
                const char* info =
                    Raw(ext_ModelInfoPtrs[model]);
                const float* point = reinterpret_cast<const float*>(
                    *reinterpret_cast<char* const*>(info + 0x90));
                CVector local(point[0], point[1], point[2] + 0.15f);
                void* matrix =
                    *reinterpret_cast<void**>(Raw(entity) + 0x18);
                if (!matrix) {
                    ext_AllocateMatrix(entity);
                    matrix =
                        *reinterpret_cast<void**>(Raw(entity) + 0x18);
                    ext_UpdateMatrix(Raw(entity) + 0x08, matrix);
                    matrix =
                        *reinterpret_cast<void**>(Raw(entity) + 0x18);
                }
                fire->m_vLocation =
                    ext_MatrixTimesVector(matrix, local);
            }
            if (fire->m_fxSysPtr) {
                const float* vel = reinterpret_cast<const float*>(
                    Raw(fire->m_pEntityOnFire) + 0x68);
                CVector pos(fire->m_vLocation.x +
                                vel[0] * (timeStep + timeStep),
                            fire->m_vLocation.y +
                                vel[1] * (timeStep + timeStep),
                            fire->m_vLocation.z +
                                vel[2] * (timeStep + timeStep));
                ext_FxSetOffsetPos(fire->m_fxSysPtr, &pos);
            }
        } else if (fire->m_fxSysPtr) {
            const float* vel = reinterpret_cast<const float*>(
                Raw(fire->m_pEntityOnFire) + 0x68);
            CVector pos(fire->m_vLocation.x +
                            vel[0] * (timeStep + timeStep),
                        fire->m_vLocation.y +
                            vel[1] * (timeStep + timeStep),
                        fire->m_vLocation.z +
                            vel[2] * (timeStep + timeStep));
            ext_FxSetOffsetPos(fire->m_fxSysPtr, &pos);
        }
    }

    // Ignite the player on foot near the fire. Skipped when
    // the fire is on a vehicle. FindPlayerPed is called again
    // for every test (TERAMATI). The strength argument is the
    // squared distance and makesNoise is unset in the
    // original; both are unused by StartFire (BELUM TERBUKTI
    // beyond that).
    entity = fire->m_pEntityOnFire;
    if (!entity || EntityType(entity) != 2) {
        if (!ext_FindPlayerVehicle(-1, false)) {
            char* player = Raw(ext_FindPlayerPed(-1));
            if (!*reinterpret_cast<CFire**>(player + 0x900) &&
                !(Raw(ext_FindPlayerPed(-1))[0x66] & 8) &&
                !*reinterpret_cast<void**>(
                    Raw(ext_FindPlayerPed(-1)) + 0x150)) {
                const CVector playerPos = EntityPos(
                    static_cast<CEntity*>(ext_FindPlayerPed(-1)));
                const float distSq =
                    DistSq(playerPos, fire->m_vLocation);
                if (distSq < 1.2f) {
                    ext_DoStuffToGoOnFire(ext_FindPlayerPed(-1));
                    ext_StartFireEntity(
                        &gFireManager,
                        static_cast<CEntity*>(ext_FindPlayerPed(-1)),
                        fire->m_pEntityStartedFire, distSq, 0, 7000,
                        100);
                }
            }
        }
    }

    // Spread to nearby vehicles, 1 frame in 32.
    if ((std::rand() & 0x1F) == 0) {
        PoolIter pool = MakePool(ext_VehiclePool, 0xC68);
        while (CEntity* vehicle = pool.Next()) {
            if (*reinterpret_cast<CFire**>(Raw(vehicle) + 0x5F8))
                continue;
            if (*reinterpret_cast<uint16*>(Raw(vehicle) + 0x32) ==
                0x197)
                continue;
            const float dist = std::sqrt(
                DistSq(EntityPos(vehicle), fire->m_vLocation));
            if (dist >= 2.0f)
                continue;
            if (*reinterpret_cast<int32*>(Raw(vehicle) + 0x738) ==
                10) {
                // Player vehicle: ignite the player instead,
                // then burst the nearest tyre (vtable +0x168,
                // name INFERENSI).
                ext_DoStuffToGoOnFire(ext_FindPlayerPed(-1));
                ext_StartFireEntity(
                    &gFireManager,
                    static_cast<CEntity*>(ext_FindPlayerPed(-1)),
                    fire->m_pEntityStartedFire, dist, 0, 7000, 100);
                const int32 tyre = ext_FindTyreNearestPoint(
                    vehicle, fire->m_vLocation.x,
                    fire->m_vLocation.y);
                void** vtable =
                    *reinterpret_cast<void***>(vehicle);
                using BurstFn = void (*)(CEntity*, int32, int32);
                reinterpret_cast<BurstFn>(vtable[0x168 / 8])(
                    vehicle, tyre + 13, 0);
            } else {
                ext_StartFireEntity(&gFireManager, vehicle,
                                    fire->m_pEntityStartedFire,
                                    dist, 0, 7000, 0);
            }
        }
    }

    // Damage nearby objects, 1 frame in 4.
    if ((std::rand() & 3) == 0) {
        PoolIter pool = MakePool(ext_ObjectPool, 0x220);
        while (CEntity* object = pool.Next()) {
            const float dist = std::sqrt(
                DistSq(EntityPos(object), fire->m_vLocation));
            if (dist < 3.0f)
                ext_ObjectFireDamage(object, timeStep * 24.0f,
                                     fire->m_pEntityStartedFire);
        }
    }

    // Creeping fire: 1 frame in 128, only with generations
    // left and fewer than 25 active fires in the manager.
    if (fire->m_nNumGenerationsAllowed >= 1 &&
        (std::rand() & 0x7F) == 0) {
        int32 active = 0;
        for (const CFire& other : gFireManager.m_Fires)
            active += other.m_nFlags & 1;
        if (active < 25) {
            CVector dir(
                static_cast<float>(std::rand()) * kRandScale * 2.0f -
                    1.0f,
                static_cast<float>(std::rand()) * kRandScale * 2.0f -
                    1.0f,
                0.0f);
            ext_VectorNormalise(&dir);
            const float scale =
                static_cast<float>(std::rand()) * kRandScale * 2.0f +
                2.0f;
            CVector target(fire->m_vLocation.x + dir.x * scale,
                           fire->m_vLocation.y + dir.y * scale,
                           fire->m_vLocation.z + dir.z * scale + 2.0f);
            ext_TryToStartFireAtCoors(
                target,
                static_cast<int8>(fire->m_nNumGenerationsAllowed - 1),
                false, fire->m_bCreatedByScript != 0, 10.0f);
        }
    }

    // Merge with a random weaker fire: 1 frame in 16, only
    // when strength <= 2 and generations byte is non-zero.
    if (fire->m_Strength <= 2.0f &&
        static_cast<uint8>(fire->m_nNumGenerationsAllowed) != 0 &&
        (std::rand() & 0xF) == 0) {
        const int32 index = static_cast<int32>(
            static_cast<float>(std::rand() & 0xFFFF) *
            1.52587890625e-05f * 60.0f);
        CFire* other = &gFireManager.m_Fires[index];
        if (other != fire && (other->m_nFlags & 3) == 1 &&
            other->m_Strength <= 1.0f &&
            std::sqrt(DistSq(other->m_vLocation,
                             fire->m_vLocation)) < 3.5f) {
            fire->m_vLocation = CVector(
                fire->m_vLocation.x * 0.7f +
                    other->m_vLocation.x * 0.3f,
                fire->m_vLocation.y * 0.7f +
                    other->m_vLocation.y * 0.3f,
                fire->m_vLocation.z * 0.7f +
                    other->m_vLocation.z * 0.3f);
            fire->m_Strength += 1.0f;
            const uint32 until = ext_TimeInMs + 7000;
            if (fire->m_nTimeToBurn <= until)
                fire->m_nTimeToBurn = until;
            KillFx(fire);
            CreateFireFx(fire, &fire->m_vLocation, nullptr);
            // Generations become the signed minimum of the two.
            fire->m_nNumGenerationsAllowed =
                fire->m_nNumGenerationsAllowed <
                        other->m_nNumGenerationsAllowed
                    ? fire->m_nNumGenerationsAllowed
                    : other->m_nNumGenerationsAllowed;
            ExtinguishInline(other);
        }
    }

    if (fire->m_fxSysPtr) {
        // Fx const-time: min(fractional strength, remaining
        // burn time / 3500) (TERAMATI).
        const float frac =
            fire->m_Strength -
            static_cast<float>(static_cast<int32>(fire->m_Strength));
        const float remain =
            static_cast<float>(fire->m_nTimeToBurn - ext_TimeInMs) /
            3500.0f;
        ext_FxSetConstTime(fire->m_fxSysPtr, 1,
                           std::fmin(frac, remain));
    }

    const uint32 now = ext_TimeInMs;
    bool pointLight = false;
    if (now >= fire->m_nTimeToBurn) {
        // Expired: script fires and fires within removal
        // distance (XY) of the camera only shed light.
        const CVector camPos = EntityPos(
            reinterpret_cast<const CEntity*>(TheCamera));
        const float dx = camPos.x - fire->m_vLocation.x;
        const float dy = camPos.y - fire->m_vLocation.y;
        if (std::sqrt(dx * dx + dy * dy) <
                static_cast<float>(fire->m_RemovalDist) ||
            fire->m_bCreatedByScript) {
            pointLight = true;
        }
    } else if (fire->m_bCreatedByScript) {
        pointLight = true;
    }
    if (pointLight) {
        const float intensity =
            static_cast<float>((std::rand() & 0xF) | 0x40) *
            0.001953125f;
        ext_AddLight(0, fire->m_vLocation, CVector(0.0f, 0.0f, 0.0f),
                     8.0f, intensity, intensity, 0.0f, 0, false,
                     nullptr);
        return;
    }
    if (fire->m_Strength > 1.0f) {
        // Burn down one strength step, extend 7 s, recreate fx
        // (even when there was none).
        fire->m_Strength -= 1.0f;
        fire->m_nTimeToBurn = now + 7000;
        KillFx(fire);
        CreateFireFx(fire, &fire->m_vLocation, nullptr);
        return;
    }
    ExtinguishInline(fire);
}

} // extern "C"
