// CProjectileInfo reimplementation from the arm64 disassembly of
// the locked target build. Status: reversed, NOT verified on
// device. Claims TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI. Externals whose canonical header conflicts with
// Objects/Object.h (CWorld, CPools, CModelInfo, Fx, Audio,
// Radar, CExplosion, CPed, CWeaponInfo) are asm-label free
// functions/variables carrying the original mangled name, so
// placeholder classes in other repo headers cannot collide.

#include "ProjectileInfo.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

#include "../Core/General.h"   // CGeneral::LimitRadianAngle
#include "../Core/MemoryMgr.h" // CMemoryMgr::Malloc
#include "../Core/Streaming.h" // CStreaming::RequestModel
#include "../Core/Timer.h"     // CTimer statics
#include "../Maths/Maths.h"    // CrossProduct, Multiply3x3

CProjectileInfo gaProjectileInfo[32];
CProjectile* CProjectileInfo::ms_apProjectile[32];

// ---- external functions/variables (mangled name = asm label) ----
#define EXT(ret, name, mangled, args) \
    extern ret name args __asm__(mangled)
#define EXTV(type, name, mangled) extern type name __asm__(mangled)

struct FxManager_c;
struct Fx_c;
struct CAudioEngine;
struct FxPrtMult_c { float v[7]; }; // size 0x1C, layout BELUM TERBUKTI
struct RwMatrixTag;

EXTV(FxManager_c, g_fxMan, "g_fxMan"); // 0xA06380
EXTV(Fx_c, g_fx, "g_fx");              // 0xA062A8
EXTV(CAudioEngine, AudioEngine, "AudioEngine"); // 0xBB65F8
EXTV(uint16, ext_MI_FLARE, "MI_FLARE");         // 0x886306
extern char ext_TheCamera[] __asm__("TheCamera"); // 0xBBA8D0
// CModelInfo::ms_modelInfoPtrs @ 0xB666E0
extern CBaseModelInfo* ext_ms_modelInfoPtrs[]
    __asm__("_ZN10CModelInfo16ms_modelInfoPtrsE");
// CObjectData::ms_aObjectInfo @ 0xC32F18 (element size BELUM
// TERBUKTI here; only base+0x160 is taken, TERAMATI 0x6FED08).
extern char ext_ms_aObjectInfo[]
    __asm__("_ZN11CObjectData14ms_aObjectInfoE");
// CWorld::pIgnoreEntity @ 0xBDCAF8
EXTV(CEntity*, ext_pIgnoreEntity, "_ZN6CWorld13pIgnoreEntityE");

struct CObjectPoolLayout {
    char* m_aStorage;   // 0x00, stride 0x220 (CCutsceneObject)
    uint8* m_aFlags;    // 0x08
};
// CPools::ms_pObjectPool @ 0xBC3BD0
EXTV(CObjectPoolLayout*, ext_ms_pObjectPool,
     "_ZN6CPools14ms_pObjectPoolE");

EXT(void, ext_DestroyFxSystem,
    "_ZN11FxManager_c15DestroyFxSystemEP10FxSystem_c",
    (FxManager_c*, FxSystem_c*)); // 0x43E090
EXT(FxSystem_c*, ext_CreateFxSystem,
    "_ZN11FxManager_c14CreateFxSystemEPcP5RwV3dP11RwMatrixTagh",
    (FxManager_c*, const char*, CVector*, RwMatrixTag*,
     uint8)); // 0x43E520
EXT(void, ext_FxKill, "_ZN10FxSystem_c4KillEv", (FxSystem_c*));
EXT(void, ext_FxPlay, "_ZN10FxSystem_c4PlayEv", (FxSystem_c*));
EXT(void, ext_FxAddParticle,
    "_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_cfffh",
    (FxSystem_c*, CVector*, CVector*, float, FxPrtMult_c*, float,
     float, float, uint8)); // 0x43F3C0
EXT(void, ext_FxPrtMultCtor, "_ZN11FxPrtMult_cC1Efffffff",
    (FxPrtMult_c*, float, float, float, float, float, float,
     float)); // 0x440764

EXT(void, ext_AddExplosion,
    "_ZN10CExplosion12AddExplosionEP7CEntityS1_14eExplosionType"
    "7CVectorjhfh",
    (CEntity*, CEntity*, int32, CVector, uint32, uint8, float,
     uint8)); // 0x6FCFAC
EXT(void, ext_WorldAdd, "_ZN6CWorld3AddEP7CEntity", (CEntity*));
EXT(void, ext_WorldRemove, "_ZN6CWorld6RemoveEP7CEntity",
    (CEntity*));
EXT(bool, ext_GetIsLineOfSightClear,
    "_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb",
    (const CVector&, const CVector&, bool, bool, bool, bool, bool,
     bool, bool)); // 0x5075A4
EXT(void, ext_SetPedsChoking,
    "_ZN6CWorld14SetPedsChokingEffffP7CEntity",
    (float, float, float, float, CEntity*)); // 0x50F8E0

EXT(int32, ext_SetEntityBlip,
    "_ZN6CRadar13SetEntityBlipE9eBlipTypeij12eBlipDisplayPc",
    (int32, int32, uint32, int32, const char*)); // 0x527B68
EXT(void, ext_ChangeBlipScale, "_ZN6CRadar15ChangeBlipScaleEii",
    (int32, int32));
EXT(void, ext_ChangeBlipColour, "_ZN6CRadar16ChangeBlipColourEij",
    (int32, uint32));
EXT(void, ext_ClearBlipForEntity,
    "_ZN6CRadar18ClearBlipForEntityE9eBlipTypei", (int32, int32));

EXT(CEntity*, ext_FindPlayerPed, "_Z13FindPlayerPedi", (int32));
EXT(CEntity*, ext_FindPlayerVehicle, "_Z17FindPlayerVehicleib",
    (int32, bool));
EXT(bool, ext_PedIsPlayer, "_ZNK4CPed8IsPlayerEv",
    (const CEntity*));
EXT(bool, ext_PedIsPointerValid, "_ZN4CPed14IsPointerValidEv",
    (CEntity*));
EXT(int32, ext_PedGetWeaponSlot, "_ZN4CPed13GetWeaponSlotE11eWeaponType",
    (CEntity*, eWeaponType));

// CWeaponInfo layout stand-in (only m_modelId at +0x0C is read;
// full layout in Weapon.cpp). Dedupe when CWeaponInfo lands.
struct CWeaponInfoLayout {
    char pad00[0x0C];
    int32 m_modelId; // 0x0C
};
EXT(CWeaponInfoLayout*, ext_GetWeaponInfo,
    "_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea",
    (eWeaponType, int8)); // 0x709BA8

EXT(void, ext_ReportWeaponEvent,
    "_ZN12CAudioEngine17ReportWeaponEventEi11eWeaponTypeP9CPhysical",
    (CAudioEngine*, int32, eWeaponType, CPhysical*)); // 0x49B394
EXT(void, ext_ReportObjectDestruction,
    "_ZN12CAudioEngine23ReportObjectDestructionEP7CEntity",
    (CAudioEngine*, CEntity*)); // 0x49B370
EXT(void, ext_ReportFrontendAudioEvent,
    "_ZN12CAudioEngine24ReportFrontendAudioEventEiff",
    (CAudioEngine*, int32, float, float)); // 0x49AADC

namespace {

template <typename T>
T& Field(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
const T& Field(const void* base, std::size_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

int32 EntType(const CEntity* entity) {
    return entity->m_info.nType;
}

// Position: matrix translation when allocated, else the simple
// transform (the pattern inlined throughout the original).
CVector Pos(const CEntity* entity) {
    if (entity->m_pMat)
        return CVector(entity->m_pMat->tx, entity->m_pMat->ty,
                       entity->m_pMat->tz);
    return entity->m_transform.m_translate;
}

CPhysical* Phys(CEntity* entity) {
    return static_cast<CPhysical*>(entity);
}

// Object-pool handle: index | generation flag (TERAMATI, the
// magic-multiply divide by the 0x220 pool stride).
int32 PoolHandle(const CProjectile* projectile) {
    CObjectPoolLayout* pool = ext_ms_pObjectPool;
    int32 index = static_cast<int32>(
        (reinterpret_cast<const char*>(projectile) -
         pool->m_aStorage) /
        0x220);
    return pool->m_aFlags[index] | (index << 8);
}

void KillFx(CProjectileInfo* info) {
    if (info->m_fxSystem) {
        ext_FxKill(info->m_fxSystem);
        info->m_fxSystem = nullptr;
    }
}

void DestroyFx(CProjectileInfo* info) {
    if (info->m_fxSystem) {
        ext_DestroyFxSystem(&g_fxMan, info->m_fxSystem);
        info->m_fxSystem = nullptr;
    }
}

// The explosion call shape used by every removal path:
// (nullptr, culprit, type, pos, 0, 1, -1.0f, 0) TERAMATI.
void Explode(CEntity* culprit, int32 explosionType, CVector pos) {
    ext_AddExplosion(nullptr, culprit, explosionType, pos, 0, 1,
                     -1.0f, 0);
}

// Shared tail of RemoveProjectile / IsProjectileInRange /
// RemoveAllProjectiles / RemoveIfThisIsAProjectile (each inlined
// in the original with the fx-kill flavour noted at the call
// site): clear blip, remove from world, delete via vtable D0.
// ms_apProjectile[slot] is NOT cleared except by
// RemoveIfThisIsAProjectile (quirk TERAMATI).
void DeleteProjectile(CProjectile* projectile) {
    ext_ClearBlipForEntity(3, PoolHandle(projectile));
    ext_WorldRemove(projectile);
    delete projectile;
}

CMatrix* EnsureMatrix(CEntity* entity) {
    if (!entity->m_pMat) {
        entity->AllocateMatrix();
        entity->m_transform.UpdateMatrix(entity->m_pMat);
    }
    return entity->m_pMat;
}

// Heading from the matrix up column, else the simple transform
// (atan2f(-xy, yy), TERAMATI).
float Heading(const CEntity* entity) {
    if (entity->m_pMat)
        return std::atan2(-entity->m_pMat->xy, entity->m_pMat->yy);
    return entity->m_transform.m_heading;
}

bool LineOfSightClear(const CVector& start, const CVector& end) {
    return ext_GetIsLineOfSightClear(start, end, true, true, true,
                                     true, false, false, false);
}

} // namespace

// 0x6FE410
void CProjectileInfo::Initialise() {
    std::memset(ms_apProjectile, 0, sizeof(ms_apProjectile));
    for (auto& info : gaProjectileInfo) {
        info.m_eProjectileType = WEAPONTYPE_GRENADE;
        info.m_pEntProjectileOwner = nullptr;
        // Quirk TERAMATI: m_pTargetEntity and OldCoors are NOT
        // cleared here.
        info.m_fTimeExpires = 0;
        info.m_bProjectileActive = false;
        info.m_fxSystem = nullptr;
    }
}

// 0x6FE468
void CProjectileInfo::RemoveFXSystem(uint8 destroy) {
    if (!m_fxSystem)
        return;
    if (destroy)
        ext_DestroyFxSystem(&g_fxMan, m_fxSystem);
    else
        ext_FxKill(m_fxSystem);
    m_fxSystem = nullptr;
}

// 0x6FE4B4
void CProjectileInfo::Shutdown() {
    for (auto& info : gaProjectileInfo)
        DestroyFx(&info);
}

// 0x6FE508
CProjectileInfo* CProjectileInfo::GetProjectileInfo(int32 index) {
    return &gaProjectileInfo[index];
}

// 0x6FE51C
bool CProjectileInfo::AddProjectile(CEntity* creator,
                                    eWeaponType type,
                                    CVector origin, float force,
                                    CVector* targetPos,
                                    CEntity* target) {
    CMatrix matrix;
    CVector velocity(0.0f, 0.0f, 0.0f);
    uint32 timeExpires = 0;
    float elasticity = 0.75f;
    uint32 gravityFlag = 2; // physical flags bit 1 (bDoGravity)
    bool useDefaultObjectInfo = false;
    const uint32 now = CTimer::m_snTimeInMilliseconds;

    switch (type) {
    case WEAPONTYPE_GRENADE:
    case WEAPONTYPE_REMOTE_SATCHEL_CHARGE: {
        float speed = force == 0.0f ? 0.0f : 0.15f + force * 0.22f;
        elasticity = 0.5f;
        if (type == WEAPONTYPE_REMOTE_SATCHEL_CHARGE)
            speed *= 0.5f;
        float angle = Heading(creator);
        if (EntType(creator) == 2) // vehicle
            angle = CGeneral::LimitRadianAngle(angle + 3.1415927f);
        matrix.SetTranslate(0.0f, 0.0f, 0.0f);
        matrix.RotateZ(angle);
        matrix.tx += origin.x;
        matrix.ty += origin.y;
        matrix.tz += origin.z;
        velocity.x = speed * std::sin(angle);
        velocity.y = speed * std::cos(angle);
        velocity.z = (0.4f + force * 0.4f) * speed;
        float creatorSpeedX = -0.0f;
        if (creator->m_nModelIndex == 0x195) {
            const CVector& move = Phys(creator)->m_vecMoveSpeed;
            creatorSpeedX = move.x;
            velocity.y += move.y;
            velocity.z += move.z;
        }
        velocity.x = creatorSpeedX - velocity.x;
        if (type == WEAPONTYPE_REMOTE_SATCHEL_CHARGE)
            elasticity = 0.03f;
        useDefaultObjectInfo = true;
        timeExpires = now + 2000;
        break;
    }
    case WEAPONTYPE_TEARGAS: {
        float speed = force == 0.0f ? 0.0f : 0.15f + force * 0.22f;
        float angle = Heading(creator);
        matrix.SetTranslate(0.0f, 0.0f, 0.0f);
        matrix.RotateZ(angle);
        matrix.tx += origin.x;
        matrix.ty += origin.y;
        matrix.tz += origin.z;
        velocity.x = -speed * std::sin(angle);
        velocity.y = speed * std::cos(angle);
        velocity.z = (0.4f + force * 0.4f) * speed;
        elasticity = 0.5f;
        useDefaultObjectInfo = true;
        timeExpires = now + 20000;
        break;
    }
    case WEAPONTYPE_MOLOTOV: {
        // No force==0 special case here (quirk TERAMATI), and the
        // speed is floored at 0.2 via fmaxnm.
        float speed = 0.15f + force * 0.22f;
        if (speed < 0.2f)
            speed = 0.2f;
        float angle = Heading(creator);
        matrix.SetTranslate(0.0f, 0.0f, 0.0f);
        matrix.RotateZ(angle);
        matrix.tx += origin.x;
        matrix.ty += origin.y;
        matrix.tz += origin.z;
        velocity.x = -speed * std::sin(angle);
        velocity.y = speed * std::cos(angle);
        velocity.z = (0.4f + force * 0.2f) * speed;
        elasticity = 0.75f;
        timeExpires = now + 2000;
        break;
    }
    case WEAPONTYPE_ROCKET:
    case WEAPONTYPE_ROCKET_HS: {
        float speed = type == WEAPONTYPE_ROCKET ? 0.4f : 0.2f;
        timeExpires = now + (type == WEAPONTYPE_ROCKET ? 3000
                                                        : 10000);
        if (EntType(creator) == 3 && ext_PedIsPlayer(creator)) {
            // Basis from the active camera (field names BELUM
            // TERBUKTI): up = cam+0x2E0, at = cam+0x304,
            // right = at x up.
            const char* cam = ext_TheCamera +
                              Field<uint8>(ext_TheCamera, 0x5F) *
                                  0x228;
            CVector up = Field<CVector>(cam, 0x2E0);
            CVector at = Field<CVector>(cam, 0x304);
            CVector right = CrossProduct(at, up);
            matrix.xx = right.x; matrix.yx = right.y;
            matrix.zx = right.z;
            matrix.xy = up.x; matrix.yy = up.y; matrix.zy = up.z;
            matrix.xz = at.x; matrix.yz = at.y; matrix.zz = at.z;
            matrix.tx = origin.x; matrix.ty = origin.y;
            matrix.tz = origin.z;
        } else if (EntType(creator) == 2) { // vehicle
            matrix = *EnsureMatrix(creator);
            matrix.tx = origin.x; matrix.ty = origin.y;
            matrix.tz = origin.z;
            const CVector& move = Phys(creator)->m_vecMoveSpeed;
            speed += std::sqrt(move.x * move.x + move.y * move.y +
                               move.z * move.z);
        } else if (targetPos) {
            // Right from the creator, up = *targetPos (a direction
            // in practice, INFERENSI), at = right x up.
            const CMatrix* creatorMat = EnsureMatrix(creator);
            CVector right(creatorMat->xx, creatorMat->yx,
                          creatorMat->zx);
            CVector at = CrossProduct(right, *targetPos);
            matrix.xx = right.x; matrix.yx = right.y;
            matrix.zx = right.z;
            matrix.xy = targetPos->x; matrix.yy = targetPos->y;
            matrix.zy = targetPos->z;
            matrix.xz = at.x; matrix.yz = at.y; matrix.zz = at.z;
            matrix.tx = origin.x; matrix.ty = origin.y;
            matrix.tz = origin.z;
        } else {
            // Quirk TERAMATI: the creator matrix is copied
            // without overwriting its translation with origin.
            matrix = *EnsureMatrix(creator);
        }
        velocity = Multiply3x3(matrix, CVector(0.0f, speed, 0.0f));
        gravityFlag = 0;
        break;
    }
    case WEAPONTYPE_FREEFALL_BOMB:
    case WEAPONTYPE_FLARE: {
        if (type == WEAPONTYPE_FLARE)
            CStreaming::RequestModel(ext_MI_FLARE, 0);
        timeExpires = now + (type == WEAPONTYPE_FLARE ? 10000
                                                       : 2000000);
        int32 creatorType = EntType(creator);
        if (creatorType >= 2 && creatorType <= 4)
            velocity = Phys(creator)->m_vecMoveSpeed;
        matrix = *EnsureMatrix(creator);
        matrix.tx = origin.x; matrix.ty = origin.y;
        matrix.tz = origin.z;
        break;
    }
    default:
        // No setup at all in the original: velocity/expiry/matrix
        // keep whatever the registers/stack held (BELUM
        // TERBUKTI). Creation below then finds ms_apProjectile
        // [slot] normally null and returns false; the zeroed
        // values here only matter for a stale non-null slot.
        break;
    }

    int32 slot = 0;
    while (slot < 32 && gaProjectileInfo[slot].m_bProjectileActive)
        slot++;
    if (slot == 32)
        return false;
    CProjectileInfo* info = &gaProjectileInfo[slot];

    CProjectile* projectile = nullptr;
    switch (type) {
    case WEAPONTYPE_GRENADE:
    case WEAPONTYPE_TEARGAS:
    case WEAPONTYPE_MOLOTOV:
    case WEAPONTYPE_REMOTE_SATCHEL_CHARGE: {
        projectile = new CProjectile(
            ext_GetWeaponInfo(type, 1)->m_modelId);
        ms_apProjectile[slot] = projectile;
        if (!projectile)
            return false;
        // Give the model a single collision sphere if it has
        // none (mutates the shared model info, TERAMATI).
        CColModel* colModel =
            ext_ms_modelInfoPtrs[projectile->m_nModelIndex]
                ->m_pColModel;
        CCollisionData* data = colModel->m_pColData;
        CColSphere* sphere = nullptr;
        if (!data) {
            colModel->AllocateData(1, 0, 0, 0, 0, false);
            sphere = colModel->m_pColData->m_pSphereArray;
        } else if (data->m_nNoOfSpheres == 0 &&
                   !data->m_pSphereArray) {
            data->m_nNoOfSpheres = 1;
            data->m_pSphereArray = static_cast<CColSphere*>(
                CMemoryMgr::Malloc(20));
            sphere = data->m_pSphereArray;
        }
        if (sphere)
            sphere->Set(colModel->m_sphereBound.m_fRadius * 0.75f,
                        colModel->m_sphereBound.m_vecCentre, 0x38,
                        0, 0xFF);
        break;
    }
    case WEAPONTYPE_ROCKET:
    case WEAPONTYPE_ROCKET_HS:
    case WEAPONTYPE_FREEFALL_BOMB:
        projectile = new CProjectile(
            ext_GetWeaponInfo(type, 1)->m_modelId);
        ms_apProjectile[slot] = projectile;
        if (!projectile)
            return false;
        break;
    case WEAPONTYPE_FLARE:
        projectile = new CProjectile(ext_MI_FLARE);
        ms_apProjectile[slot] = projectile;
        if (!projectile)
            return false;
        projectile->m_fAirResistance = 0.9f;
        break;
    default:
        projectile = ms_apProjectile[slot];
        if (!projectile)
            return false;
        break;
    }

    info->m_eProjectileType = type;
    info->m_pEntProjectileOwner = creator;
    creator->RegisterReference(&info->m_pEntProjectileOwner);
    projectile->SetMatrix(matrix);
    projectile->m_vecMoveSpeed = velocity;
    projectile->m_nPhysicalFlags.bDoGravity = gravityFlag != 0;
    info->m_fTimeExpires = timeExpires;
    projectile->m_fElasticity = elasticity;
    if (useDefaultObjectInfo)
        projectile->m_pObjectInfo = reinterpret_cast<CObjectInfo*>(
            ext_ms_aObjectInfo + 0x160);
    info->m_pTargetEntity = target;
    if (target)
        target->RegisterReference(&info->m_pTargetEntity);
    info->m_bProjectileActive = true;
    ext_WorldAdd(projectile);
    projectile->RegisterReference(
        reinterpret_cast<CEntity**>(&ms_apProjectile[slot]));
    info->OldCoors = Pos(projectile);

    if (type == WEAPONTYPE_TEARGAS && projectile->m_pRwObject) {
        // Frame matrix at rwObject->parent(+0x08) + 0x20
        // (INFERENSI field names, offsets TERAMATI).
        void* frame = Field<void*>(projectile->m_pRwObject, 0x08);
        CVector zero(0.0f, 0.0f, 0.0f);
        info->m_fxSystem = ext_CreateFxSystem(
            &g_fxMan, "teargasAD", &zero,
            reinterpret_cast<RwMatrixTag*>(
                static_cast<char*>(frame) + 0x20),
            0);
        if (info->m_fxSystem)
            ext_FxPlay(info->m_fxSystem);
    }

    projectile->m_pNOCollisionVehicle = creator;
    projectile->m_nPhysicalFlags.bUsesCollisionRecords = true;
    if (creator) {
        int32 creatorType = EntType(creator);
        if (creatorType >= 2 && creatorType <= 4 &&
            !Phys(creator)->m_pNOCollisionVehicle)
            // Quirk TERAMATI: the creator points at itself.
            Phys(creator)->m_pNOCollisionVehicle = creator;
    }

    if (type == WEAPONTYPE_ROCKET_HS) {
        int32 blip = ext_SetEntityBlip(3, PoolHandle(projectile),
                                       0xFF0000FFu, 2, "CODEPRJ");
        ext_ChangeBlipScale(blip, 1);
        uint32 colour = 0xFF0000FFu;
        if (ext_FindPlayerPed(-1) == creator ||
            ext_FindPlayerVehicle(-1, false) == creator)
            colour = 0xFFFFFFFFu;
        ext_ChangeBlipColour(blip, colour);
    }

    ext_ReportWeaponEvent(&AudioEngine, 148, type, projectile);
    return true;
}

// 0x6FEEF4
void CProjectileInfo::RemoveDetonatorProjectiles() {
    for (int32 i = 0; i < 32; i++) {
        CProjectileInfo* info = &gaProjectileInfo[i];
        if (!info->m_bProjectileActive ||
            info->m_eProjectileType !=
                WEAPONTYPE_REMOTE_SATCHEL_CHARGE)
            continue;
        CProjectile* projectile = ms_apProjectile[i];
        Explode(info->m_pEntProjectileOwner, 0, Pos(projectile));
        info->m_bProjectileActive = false;
        KillFx(info);
        // Quirk TERAMATI: the projectile is neither deleted nor
        // removed from the world here, only flagged
        // bRemoveFromWorld (entity flags bit 11).
        projectile->m_nFlags.bRemoveFromWorld = true;
    }
}

// 0x6FEFC8
void CProjectileInfo::RemoveProjectile(CProjectileInfo* info,
                                       CProjectile* projectile) {
    switch (info->m_eProjectileType) {
    case WEAPONTYPE_GRENADE:
    case WEAPONTYPE_FREEFALL_BOMB:
        Explode(info->m_pEntProjectileOwner, 0, Pos(projectile));
        break;
    case WEAPONTYPE_MOLOTOV:
        Explode(info->m_pEntProjectileOwner, 1, Pos(projectile));
        if (projectile)
            ext_ReportObjectDestruction(&AudioEngine, projectile);
        break;
    case WEAPONTYPE_ROCKET: {
        CEntity* culprit = info->m_pEntProjectileOwner;
        if (culprit && EntType(culprit) == 2) // vehicle: driver
            culprit = Field<CEntity*>(culprit, 0x5A0);
        Explode(culprit, 2, Pos(projectile));
        break;
    }
    case WEAPONTYPE_ROCKET_HS:
        Explode(info->m_pEntProjectileOwner,
                info->m_pEntProjectileOwner ==
                        ext_FindPlayerPed(-1)
                    ? 2
                    : 3,
                Pos(projectile));
        break;
    default:
        break;
    }
    info->m_bProjectileActive = false;
    KillFx(info);
    DeleteProjectile(projectile);
}

// 0x6FF1A8
void CProjectileInfo::RemoveNotAdd(CEntity* creator,
                                   eWeaponType type,
                                   CVector origin) {
    switch (type) {
    case WEAPONTYPE_GRENADE:
    case WEAPONTYPE_REMOTE_SATCHEL_CHARGE:
        Explode(creator, 0, origin);
        break;
    case WEAPONTYPE_MOLOTOV:
        Explode(creator, 1, origin);
        break;
    case WEAPONTYPE_ROCKET:
    case WEAPONTYPE_ROCKET_HS:
        Explode(creator, 2, origin);
        break;
    default:
        break;
    }
}

namespace {

// Collision-record gate shared by the rocket/HS tails
// (0x6FFE54): remove unless the first collision record is the
// owner or model 0x159.
void CollisionRemoveCheck(CProjectileInfo* info,
                          CProjectile* projectile) {
    if (projectile->m_nNoOfCollisionRecords == 0 ||
        !projectile->m_aCollisionRecordPtrs[0]) {
        CProjectileInfo::RemoveProjectile(info, projectile);
        return;
    }
    CEntity* record = projectile->m_aCollisionRecordPtrs[0];
    if (record == info->m_pEntProjectileOwner ||
        record->m_nModelIndex == 0x159)
        return;
    CProjectileInfo::RemoveProjectile(info, projectile);
}

// Rocket/HS line-of-sight tail (0x6FFDD4..): ignore the owner,
// clear bUsesCollision for the test, restore both, remember the
// owner as the no-collision vehicle, and fall into the
// collision-record gate when the line is blocked.
void RocketLineOfSightTail(CProjectileInfo* info,
                           CProjectile* projectile) {
    ext_pIgnoreEntity = info->m_pEntProjectileOwner;
    projectile->m_nFlags.bUsesCollision = false;
    bool clear = LineOfSightClear(info->OldCoors, Pos(projectile));
    ext_pIgnoreEntity = nullptr;
    projectile->m_nFlags.bUsesCollision = true;
    projectile->m_pNOCollisionVehicle = info->m_pEntProjectileOwner;
    if (!clear)
        CollisionRemoveCheck(info, projectile);
}

float Magnitude(const CVector& v) {
    return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}

void ClampSpeed(CProjectile* projectile, float maxSpeed) {
    CVector& velocity = projectile->m_vecMoveSpeed;
    float speed = Magnitude(velocity);
    if (speed > maxSpeed) {
        float scale = maxSpeed / speed;
        velocity.x *= scale;
        velocity.y *= scale;
        velocity.z *= scale;
    }
}

bool OwnerIsPlayer(CEntity* owner) {
    return ext_FindPlayerPed(-1) == owner ||
           ext_FindPlayerVehicle(-1, false) == owner;
}

} // namespace

// 0x6FF218
void CProjectileInfo::Update() {
    for (int32 i = 0; i < 32; i++) {
        CProjectileInfo* info = &gaProjectileInfo[i];
        if (!info->m_bProjectileActive)
            continue;
        CProjectile* projectile = ms_apProjectile[i];

        // In water: kill the FX system (physical flags bit 8).
        if (projectile->m_nPhysicalFlags.bIsInWater)
            KillFx(info);

        CEntity* owner = info->m_pEntProjectileOwner;
        if (owner && EntType(owner) == 3 &&
            !ext_PedIsPointerValid(owner)) {
            info->m_pEntProjectileOwner = nullptr;
            owner = nullptr;
        }

        eWeaponType type = info->m_eProjectileType;
        if ((type == WEAPONTYPE_GRENADE ||
             type == WEAPONTYPE_TEARGAS ||
             type == WEAPONTYPE_REMOTE_SATCHEL_CHARGE) &&
            projectile->m_fElasticity > 0.1f &&
            std::fabs(projectile->m_vecMoveSpeed.x) < 0.05f &&
            std::fabs(projectile->m_vecMoveSpeed.y) < 0.05f &&
            std::fabs(projectile->m_vecMoveSpeed.z) < 0.05f)
            projectile->m_fElasticity = 0.03f;

        if (type == WEAPONTYPE_TEARGAS &&
            CTimer::m_snTimeInMilliseconds >
                info->m_fTimeExpires - 17500 &&
            static_cast<int32>((std::rand() & 0xFFFF) *
                               (1.0f / 65536.0f) * 100.0f) <= 9) {
            CVector pos = Pos(projectile);
            ext_SetPedsChoking(pos.x, pos.y, pos.z, 6.0f, owner);
        }

        if (type == WEAPONTYPE_ROCKET ||
            type == WEAPONTYPE_ROCKET_HS) {
            // Smoke trail particles along the last step.
            FxPrtMult_c prtMult;
            ext_FxPrtMultCtor(&prtMult, 0.3f, 0.3f, 0.3f, 0.3f,
                              0.5f, 1.0f, 0.08f);
            CVector step(
                projectile->m_vecMoveSpeed.x *
                    CTimer::ms_fTimeStep,
                projectile->m_vecMoveSpeed.y *
                    CTimer::ms_fTimeStep,
                projectile->m_vecMoveSpeed.z *
                    CTimer::ms_fTimeStep);
            int32 count = static_cast<int32>(Magnitude(step));
            count = count > 1 ? count + 1 : 1;
            // g_fx + 0x40: the smoke FX system (field name
            // INFERENSI, offset TERAMATI).
            FxSystem_c* smokeFx =
                Field<FxSystem_c*>(&g_fx, 0x40);
            for (int32 j = 0; j < count; j++) {
                float shade = std::rand() * 4.6566129e-10f * 0.25f +
                              0.25f;
                prtMult.v[0] = shade;
                prtMult.v[1] = shade;
                prtMult.v[2] = shade;
                prtMult.v[6] =
                    std::rand() * 4.6566129e-10f * 0.04f + 0.08f;
                CVector pos = Pos(projectile);
                float back = 1.0f - static_cast<float>(j) /
                                        static_cast<float>(count);
                CVector particlePos(pos.x - step.x * back,
                                    pos.y - step.y * back,
                                    pos.z - step.z * back);
                CVector randomVec(
                    std::rand() * 4.6566129e-10f * 2.0f - 1.0f,
                    std::rand() * 4.6566129e-10f * 2.0f - 1.0f,
                    std::rand() * 4.6566129e-10f * 2.0f - 1.0f);
                randomVec.Normalise();
                CVector velocityNorm = projectile->m_vecMoveSpeed;
                velocityNorm.Normalise();
                CVector particleVel =
                    CrossProduct(velocityNorm, randomVec);
                particleVel.x *= 1.5f;
                particleVel.y *= 1.5f;
                particleVel.z *= 1.5f;
                ext_FxAddParticle(smokeFx, &particlePos,
                                  &particleVel, 0.0f, &prtMult,
                                  -1.0f, 0.6f, 1.2f, 0);
            }
        }

        if (CTimer::m_snTimeInMilliseconds > info->m_fTimeExpires &&
            info->m_fTimeExpires != 0) {
            if (type != WEAPONTYPE_REMOTE_SATCHEL_CHARGE) {
                RemoveProjectile(info, projectile);
            } else if (owner && EntType(owner) == 3 &&
                       ext_PedIsPlayer(owner)) {
                // Satchel stays live while the player still has
                // detonator ammo; otherwise the expiry is zeroed
                // (which disables this branch forever, quirk).
                int32 slot =
                    ext_PedGetWeaponSlot(owner, WEAPONTYPE_DETONATOR);
                CWeapon* weapon = reinterpret_cast<CWeapon*>(
                    static_cast<char*>(static_cast<void*>(owner)) +
                    0x730 + slot * 0x20);
                if (weapon->m_eWeaponType != WEAPONTYPE_DETONATOR ||
                    weapon->m_nAmmoTotal == 0)
                    info->m_fTimeExpires = 0;
            }
        } else {
            switch (type) {
            case WEAPONTYPE_MOLOTOV:
            case WEAPONTYPE_FREEFALL_BOMB: {
                CVector pos = Pos(projectile);
                ext_pIgnoreEntity = owner;
                projectile->m_nFlags.bUsesCollision = false;
                bool nearOwner = false;
                if (owner) {
                    CVector ownerPos = Pos(owner);
                    CVector diff(info->OldCoors.x - ownerPos.x,
                                 info->OldCoors.y - ownerPos.y,
                                 info->OldCoors.z - ownerPos.z);
                    nearOwner = diff.x * diff.x + diff.y * diff.y +
                                    diff.z * diff.z <
                                2.0f;
                }
                if (!nearOwner &&
                    (projectile->m_nPhysicalFlags
                         .bCollidedThisFrame ||
                     !LineOfSightClear(info->OldCoors, pos)))
                    RemoveProjectile(info, projectile);
                ext_pIgnoreEntity = nullptr;
                // Touches the deleted projectile (quirk).
                projectile->m_nFlags.bUsesCollision = true;
                break;
            }
            case WEAPONTYPE_ROCKET: {
                float thrust = CTimer::ms_fTimeStep * 0.008f;
                CMatrix* mat = projectile->m_pMat;
                projectile->m_vecMoveSpeed.x += mat->xy * thrust;
                projectile->m_vecMoveSpeed.y += mat->yy * thrust;
                projectile->m_vecMoveSpeed.z += mat->zy * thrust;
                ClampSpeed(projectile, 9.9f);
                if (projectile->m_nPhysicalFlags
                        .bCollidedThisFrame)
                    CollisionRemoveCheck(info, projectile);
                else
                    RocketLineOfSightTail(info, projectile);
                break;
            }
            case WEAPONTYPE_ROCKET_HS: {
                CEntity* target = info->m_pTargetEntity;
                if (!target) {
                    if (projectile->m_nPhysicalFlags
                            .bCollidedThisFrame)
                        CollisionRemoveCheck(info, projectile);
                    else
                        RocketLineOfSightTail(info, projectile);
                    break;
                }
                if (target == ext_FindPlayerVehicle(-1, false))
                    ext_ReportFrontendAudioEvent(&AudioEngine, 101,
                                                 0.0f, 1.0f);
                CMatrix* mat = projectile->m_pMat;
                CVector up(mat->xy, mat->yy, mat->zy);
                CVector aim = Pos(projectile);
                aim.x += up.x; aim.y += up.y; aim.z += up.z;
                float targetScore =
                    CWeapon::EvaluateTargetForHeatSeekingMissile(
                        target, aim, up, 1.2f, true, nullptr);
                // Flares can steal the lock. Quirk TERAMATI: the
                // running score is a max, a flare is kept when
                // its score is below that max, and it wins when
                // the max beats the target score.
                CEntity* bestFlare = nullptr;
                float bestScore = 0.0f;
                for (int32 j = 0; j < 32; j++) {
                    if (gaProjectileInfo[j].m_eProjectileType !=
                            WEAPONTYPE_FLARE ||
                        !gaProjectileInfo[j].m_bProjectileActive)
                        continue;
                    float score =
                        CWeapon::
                            EvaluateTargetForHeatSeekingMissile(
                                ms_apProjectile[j], aim, up, 1.2f,
                                true, nullptr);
                    if (score < bestScore)
                        bestFlare = ms_apProjectile[j];
                    bestScore = std::fmax(score, bestScore);
                }
                CEntity* chosen =
                    bestFlare && bestScore > targetScore
                        ? bestFlare
                        : target;

                bool playerTargetVehicle = false;
                if (EntType(chosen) == 2) {
                    if (ext_FindPlayerVehicle(-1, false) == chosen) {
                        CVector diff = Pos(projectile);
                        CVector chosenPos = Pos(chosen);
                        diff.x -= chosenPos.x;
                        diff.y -= chosenPos.y;
                        diff.z -= chosenPos.z;
                        if (Magnitude(diff) < 42.0f)
                            Field<uint8>(chosen, 0x648) = 1;
                    }
                    if (OwnerIsPlayer(owner))
                        playerTargetVehicle =
                            Field<int32>(chosen, 0x738) == 4;
                }

                CVector projPos = Pos(projectile);
                CVector chosenPos = Pos(chosen);
                CVector velocity = projectile->m_vecMoveSpeed;
                CVector predicted = projPos;
                if (!playerTargetVehicle) {
                    predicted.x += velocity.x * 100.0f;
                    predicted.y += velocity.y * 100.0f;
                    predicted.z += velocity.z * 100.0f;
                }
                CVector toChosen(chosenPos.x - projPos.x,
                                 chosenPos.y - projPos.y,
                                 chosenPos.z - projPos.z);
                float dist = Magnitude(toChosen);
                float lead = playerTargetVehicle
                                 ? std::fmin(dist, 1.5f)
                                 : std::fmin(dist, 50.0f);
                const CVector& chosenVel =
                    Phys(chosen)->m_vecMoveSpeed;
                CVector desired(
                    chosenPos.x + chosenVel.x * lead - predicted.x,
                    chosenPos.y + chosenVel.y * lead - predicted.y,
                    chosenPos.z + chosenVel.z * lead - predicted.z);
                CVector currentNorm = velocity;
                currentNorm.Normalise();
                float dot = currentNorm.x * desired.x +
                            currentNorm.y * desired.y +
                            currentNorm.z * desired.z;
                if (dot < 0.0f) {
                    desired.x -= currentNorm.x * dot;
                    desired.y -= currentNorm.y * dot;
                    desired.z -= currentNorm.z * dot;
                }
                desired.Normalise();

                float damp = 1.0f;
                float gain;
                if (playerTargetVehicle) {
                    damp = std::pow(0.95f, CTimer::ms_fTimeStep);
                    gain = 0.15f;
                } else {
                    float rate =
                        OwnerIsPlayer(owner) ? 0.0117f : 0.009f;
                    gain = Magnitude(chosenVel) > 0.8f
                               ? rate * 1.2f
                               : rate;
                }
                float stepGain = gain * CTimer::ms_fTimeStep;
                projectile->m_vecMoveSpeed.x =
                    velocity.x * damp + desired.x * stepGain;
                projectile->m_vecMoveSpeed.y =
                    velocity.y * damp + desired.y * stepGain;
                projectile->m_vecMoveSpeed.z =
                    velocity.z * damp + desired.z * stepGain;
                ClampSpeed(projectile, 9.9f);
                mat->xy = currentNorm.x;
                mat->yy = currentNorm.y;
                mat->zy = currentNorm.z;
                if (projectile->m_nPhysicalFlags
                        .bCollidedThisFrame)
                    CollisionRemoveCheck(info, projectile);
                else
                    RocketLineOfSightTail(info, projectile);
                break;
            }
            case WEAPONTYPE_REMOTE_SATCHEL_CHARGE:
                if (projectile->m_fDamageImpulseMagnitude > 0.0f &&
                    projectile->m_pDamageEntity &&
                    !projectile->m_pAttachToEntity) {
                    projectile->AttachEntityToEntity(
                        projectile->m_pDamageEntity, nullptr,
                        nullptr);
                    projectile->m_nFlags.bUsesCollision = false;
                    projectile->m_nFlags.bUsesCollision = true;
                }
                break;
            case WEAPONTYPE_FLARE: {
                projectile->m_nFlags.bUsesCollision = false;
                ext_pIgnoreEntity = owner;
                bool clear = LineOfSightClear(info->OldCoors,
                                              Pos(projectile));
                projectile->m_nFlags.bUsesCollision = true;
                ext_pIgnoreEntity = nullptr;
                if (!clear) {
                    projectile->m_vecMoveSpeed =
                        CVector(0.0f, 0.0f, 0.0f);
                    if (projectile->m_pMat) {
                        projectile->m_pMat->tx = info->OldCoors.x;
                        projectile->m_pMat->ty = info->OldCoors.y;
                        projectile->m_pMat->tz = info->OldCoors.z;
                    } else {
                        projectile->m_transform.m_translate =
                            info->OldCoors;
                    }
                }
                break;
            }
            default:
                break;
            }
        }

        // Quirk TERAMATI: OldCoors is refreshed even when the
        // projectile was just deleted above.
        info->OldCoors = Pos(projectile);
    }
}

// 0x6FFEF0
bool CProjectileInfo::IsProjectileInRange(float x1, float x2,
                                          float y1, float y2,
                                          float z1, float z2,
                                          bool remove) {
    bool found = false;
    for (int32 i = 0; i < 32; i++) {
        CProjectileInfo* info = &gaProjectileInfo[i];
        if (!info->m_bProjectileActive)
            continue;
        uint32 typeOffset =
            static_cast<uint32>(info->m_eProjectileType) - 16;
        if (typeOffset > 4) // only grenade..rocket HS
            continue;
        CProjectile* projectile = ms_apProjectile[i];
        CVector pos = Pos(projectile);
        if (pos.x < x1 || pos.x > x2 || pos.y < y1 ||
            pos.y > y2 || pos.z < z1)
            continue;
        if (pos.z <= z2 && remove) {
            info->m_bProjectileActive = false;
            KillFx(info);
            DeleteProjectile(projectile);
            found = true;
        } else if (pos.z <= z2) {
            found = true;
        }
    }
    return found;
}

// 0x700068
void CProjectileInfo::RemoveAllProjectiles() {
    for (int32 i = 0; i < 32; i++) {
        CProjectileInfo* info = &gaProjectileInfo[i];
        if (!info->m_bProjectileActive)
            continue;
        info->m_bProjectileActive = false;
        DestroyFx(info);
        DeleteProjectile(ms_apProjectile[i]);
    }
}

// 0x70013C
bool CProjectileInfo::RemoveIfThisIsAProjectile(CObject* object) {
    for (int32 i = 0; i < 32; i++) {
        if (ms_apProjectile[i] != object ||
            !gaProjectileInfo[i].m_bProjectileActive)
            continue;
        gaProjectileInfo[i].m_bProjectileActive = false;
        KillFx(&gaProjectileInfo[i]);
        DeleteProjectile(ms_apProjectile[i]);
        ms_apProjectile[i] = nullptr;
        return true;
    }
    return false;
}
