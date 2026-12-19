// CBulletInfo reimplementation from the arm64 disassembly of
// the locked target build. Status: reversed, NOT verified on
// device. Claims TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI. Canonical headers are reused where they compose
// (CWeapon, CWeaponInfo, CTimer, CWorld, CCamera,
// CLocalisation, CFireManager, Fx_c, CAudioEngine,
// CCustomBuildingDNPipeline, CAnimManager); CPed/CVehicle/
// CObject/CCrime/CGlass/CHeli fields and methods are reached
// by raw offset / asm-label externals because their owning
// headers carry duplicate eWeaponType/CCamera definitions and
// cannot be included with Weapon.h/Camera.h (TERAMATI).

#include "BulletInfo.h"

#include <cmath>

#include "../Animation/AnimManager.h"   // CAnimManager, AnimationId
#include "../Animation/RpAnimBlend.h"   // RpAnimBlendClumpGetFirstAssociation
#include "../Audio/AudioEngine.h"       // CAudioEngine, AudioEngine
#include "../Core/Camera.h"             // CCamera, TheCamera
#include "../Core/FireManager.h"        // CFireManager
#include "../Core/Localisation.h"       // CLocalisation
#include "../Core/Range.h"              // CVector2D
#include "../Core/Timer.h"              // CTimer statics
#include "../Core/World.h"              // CWorld, CEntity, CColPoint
#include "../Fx/Fx.h"                   // Fx_c, g_fx
#include "../Renderer/CustomBuildingDNPipeline.h" // m_fDNBalanceParam
#include "WeaponInfo.h"                 // CWeaponInfo::GetWeaponInfo

CBulletInfo gaBulletInfo[8];

// ---- external functions/variables (mangled name = asm label) ----
#define EXT(ret, name, mangled, args) \
    extern ret name args __asm__(mangled)
#define EXTV(type, name, mangled) extern type name __asm__(mangled)

EXTV(CFireManager, gFireManager, "gFireManager"); // 0xBC12D8
EXTV(CVector, PlayerSniperBulletStart,
     "PlayerSniperBulletStart"); // 0xD28BC8
EXTV(CVector, PlayerSniperBulletEnd,
     "PlayerSniperBulletEnd"); // 0xD28BD4

EXT(bool, ext_PedIsPointerValid, "_ZN4CPed14IsPointerValidEv",
    (CEntity*)); // 0x59DF64
EXT(int32, ext_PedGetLocalDirection,
    "_ZN4CPed17GetLocalDirectionERK9CVector2D",
    (CEntity*, const CVector2D&)); // 0x59A714
// eCrimeType 4 = CRIME_SHOOT_PED, 5 = CRIME_SHOOT_COP (DWARF
// values in Core/Wanted.h, TERAMATI; that header cannot be
// included with AudioEngine.h).
EXT(void, ext_ReportCrime,
    "_ZN6CCrime11ReportCrimeE10eCrimeTypeP7CEntityP4CPed",
    (int32, CEntity*, CEntity*));
// Member CVehicle: (this, damager, weapon, intensity, coords).
EXT(void, ext_VehicleInflictDamage,
    "_ZN8CVehicle13InflictDamageEP7CEntity11eWeaponTypef7CVector",
    (CEntity*, CEntity*, eWeaponType, float, CVector));
EXT(void, ext_ObjectDamage,
    "_ZN7CObject12ObjectDamageEfP7CVectorS1_P7CEntity11eWeaponType",
    (CEntity*, float, CVector*, CVector*, CEntity*, eWeaponType));
EXT(void, ext_PhysicalAddToMovingList,
    "_ZN9CPhysical15AddToMovingListEv", (CEntity*));
EXT(void, ext_PhysicalApplyMoveForce,
    "_ZN9CPhysical14ApplyMoveForceE7CVector", (CEntity*, CVector));
EXT(void, ext_WasGlassHitByBullet,
    "_ZN6CGlass19WasGlassHitByBulletEP7CEntity7CVector",
    (CEntity*, CVector));
EXT(bool, ext_TestSniperCollision,
    "_ZN5CHeli19TestSniperCollisionEP7CVectorS1_",
    (CVector*, CVector*)); // return ignored (TERAMATI)

namespace {

template <typename T>
T& Field(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

// CEntityInfo type (low 3 bits of byte +0x5A, TERAMATI):
// 1 building, 2 vehicle, 3 ped, 4 object (names INFERENSI
// from the branch behaviour, matching Entity.h).
uint8 EntityType(CEntity* entity) {
    return Field<uint8>(entity, 0x5A) & 0x7;
}

// CEntity::GetPosition inlined in the original (TERAMATI
// 0x6FC850): matrix translation at m_pMat+0x30 when a matrix
// is allocated (CPlaceable+0x18), else the simple transform
// position at +0x08.
const CVector& EntityPosition(CEntity* entity) {
    char* matrix = Field<char*>(entity, 0x18);
    if (matrix)
        return *reinterpret_cast<CVector*>(matrix + 0x30);
    return Field<CVector>(entity, 0x08);
}

// CVehicle::BurstTyre virtual call, vtable slot 45
// (offset 0x168, TERAMATI 0x6FC904; slot name from
// Vehicles/Vehicle.h). Return ignored in the original.
void BurstTyre(CEntity* vehicle, uint8 piece) {
    using Fn = bool (*)(CEntity*, uint8, bool);
    void** vtable = Field<void**>(vehicle, 0);
    reinterpret_cast<Fn>(vtable[45])(vehicle, piece, true);
}

} // namespace

// 0x6FC4C8. Every slot: type PISTOL, owner null, expiry 0,
// active false. Position/velocity/damage and the pad fields
// are NOT written (TERAMATI, quirk kept).
void CBulletInfo::Initialise() {
    for (auto& bullet : gaBulletInfo) {
        bullet.m_eBulletType = WEAPONTYPE_PISTOL;
        bullet.m_pEntBulletOwner = nullptr;
        bullet.m_fBulletTimeExpires = 0.0f;
        bullet.m_bBulletActive = false;
    }
}

// 0x6FC558: single ret (TERAMATI).
void CBulletInfo::Shutdown() {}

// 0x6FC55C.
bool CBulletInfo::AddBullet(CEntity* owner, eWeaponType type,
                            CVector position, CVector velocity) {
    // TERAMATI 0x6FC5A0..0x6FC5C8: x12 = offset+0x38 is
    // computed before the i>7 branch, so the 0x1F8 check
    // fires only after all 8 slots were active; a free
    // slot 7 (x12=0x1C0) IS handed out. Wave-2 A/B:
    // 8th AddBullet returns true on the original.
    CBulletInfo* bullet = nullptr;
    for (int32 i = 0; i < 8; i++) {
        if (!gaBulletInfo[i].m_bBulletActive) {
            bullet = &gaBulletInfo[i];
            break;
        }
    }
    if (!bullet)
        return false;

    bullet->m_pEntBulletOwner = owner;
    bullet->m_eBulletType = type;
    bullet->m_vecBulletPosition = position;
    bullet->m_vecBulletVelocity = velocity;
    bullet->m_bBulletActive = true;
    CWeaponInfo* info = CWeaponInfo::GetWeaponInfo(type, 1);
    bullet->m_nBulletDamage = info->m_nDamage;
    // (float)((int32)timerMs + 1000) with 32-bit wrap: the
    // signed add + scvtf pair is TERAMATI 0x6FC610.
    bullet->m_fBulletTimeExpires = static_cast<float>(
        static_cast<int32>(CTimer::m_snTimeInMilliseconds + 1000u));
    return true;
}

// 0x6FC638.
void CBulletInfo::Update() {
    // entity/colPoint live outside the loop in the original:
    // entity is zeroed once before the loop and NOT reset per
    // slot (TERAMATI 0x6FC674), so a stale hit entity can
    // deactivate a later bullet whose line-of-sight test
    // missed without clearing it (callee clearing behaviour
    // BELUM TERBUKTI). colPoint is likewise reused.
    CEntity* entity = nullptr;
    CColPoint colPoint;

    for (auto& bullet : gaBulletInfo) {
        // Owner sanity: a ped owner that no longer points at
        // a valid ped is dropped (TERAMATI 0x6FC704). This
        // runs even for inactive slots.
        if (bullet.m_pEntBulletOwner &&
            EntityType(bullet.m_pEntBulletOwner) == 3 &&
            !ext_PedIsPointerValid(bullet.m_pEntBulletOwner))
            bullet.m_pEntBulletOwner = nullptr;

        if (!bullet.m_bBulletActive)
            continue;

        // Quirk TERAMATI 0x6FC738: expiry only clears the
        // active flag; the rest of this frame's update still
        // runs. The timer is converted as uint32 here
        // (ucvtf), unlike AddBullet's signed conversion.
        if (bullet.m_fBulletTimeExpires <
            static_cast<float>(CTimer::m_snTimeInMilliseconds))
            bullet.m_bBulletActive = false;

        const CVector oldPos = bullet.m_vecBulletPosition;
        const float step = CTimer::ms_fTimeStep * 0.5f;
        CVector newPos(oldPos.x + bullet.m_vecBulletVelocity.x * step,
                       oldPos.y + bullet.m_vecBulletVelocity.y * step,
                       oldPos.z + bullet.m_vecBulletVelocity.z * step);

        // World bounds on x/y only; z is unchecked and NaN
        // passes both comparisons (TERAMATI 0x6FC778). The
        // position is not updated on this path.
        if (newPos.x <= -3000.0f || newPos.x >= 3000.0f ||
            newPos.y <= -3000.0f || newPos.y >= 3000.0f) {
            bullet.m_bBulletActive = false;
            continue;
        }

        CWorld::bIncludeDeadPeds = 1;
        CWorld::bIncludeCarTyres = 1;
        CWorld::bIncludeBikers = 1;
        CWorld::pIgnoreEntity = bullet.m_pEntBulletOwner;
        const bool hit = CWorld::ProcessLineOfSight(
            oldPos, newPos, colPoint, entity, true, true, true,
            true, true, false, false, true);

        if (hit) {
            CWeapon::CheckForShootingVehicleOccupant(
                &entity, &colPoint, bullet.m_eBulletType, oldPos,
                newPos);
            const uint8 hitType = EntityType(entity);

            if (hitType == 2) {
                // Vehicle. Skipped entirely when the owner
                // ped is attached to this vehicle
                // (m_pAttachToEntity at owner+0x150, name
                // from Core/Physical.h; TERAMATI 0x6FC8C0).
                CEntity* owner = bullet.m_pEntBulletOwner;
                const bool ownerAttached =
                    owner && EntityType(owner) == 3 &&
                    Field<CEntity*>(owner, 0x150) == entity;
                if (!ownerAttached) {
                    const uint8 piece =
                        colPoint.m_dataB.m_nPieceType;
                    if (static_cast<uint32>(piece - 13) <= 3) {
                        // Tyre piece 13..16 (TERAMATI).
                        BurstTyre(entity, piece);
                        g_fx.AddTyreBurst(colPoint.m_vecPosition,
                                          colPoint.m_vecNormal);
                    } else {
                        ext_VehicleInflictDamage(
                            entity, bullet.m_pEntBulletOwner,
                            bullet.m_eBulletType,
                            static_cast<float>(bullet.m_nBulletDamage),
                            colPoint.m_vecPosition);
                        if (bullet.m_eBulletType ==
                            WEAPONTYPE_FLAMETHROWER) {
                            gFireManager.StartFire(
                                entity, bullet.m_pEntBulletOwner,
                                0.8f, 1, 7000, 100);
                        } else if (TheCamera.IsSphereVisible(
                                       colPoint.m_vecPosition,
                                       1.0f)) {
                            const uint8 lighting =
                                colPoint.m_dataB.m_lighting;
                            const float dn =
                                CCustomBuildingDNPipeline::
                                    m_fDNBalanceParam;
                            const float low =
                                static_cast<float>(lighting & 0xF) *
                                0.5f / 15.0f;
                            const float high =
                                static_cast<float>(lighting >> 4) *
                                0.5f / 15.0f;
                            const float blend =
                                (low - dn * low) + dn * high;
                            g_fx.AddBulletImpact(
                                colPoint.m_vecPosition,
                                colPoint.m_vecNormal,
                                colPoint.m_dataB.m_nSurfaceType, 8,
                                blend);
                        }
                    }
                }
            } else if (hitType == 3) {
                // Ped. m_nPedState at +0x54C (name/values
                // from Peds/Ped.h): (state & ~1) == 54 means
                // PED_DIE/PED_DEAD and skips damage + crime,
                // as does shooting yourself (TERAMATI
                // 0x6FC834). Both still reach the blood path.
                const int32 pedState = Field<int32>(entity, 0x54C);
                if ((pedState & ~1) != 54 &&
                    entity != bullet.m_pEntBulletOwner) {
                    const CVector& pedPos = EntityPosition(entity);
                    CVector2D dir(pedPos.x - colPoint.m_vecPosition.x,
                                  pedPos.y - colPoint.m_vecPosition.y);
                    const int32 localDir =
                        ext_PedGetLocalDirection(entity, dir) & 0xFF;
                    CWeapon::GenerateDamageEvent(
                        reinterpret_cast<CPed*>(entity),
                        bullet.m_pEntBulletOwner,
                        bullet.m_eBulletType, bullet.m_nBulletDamage,
                        static_cast<ePedPieceTypes>(
                            colPoint.m_dataB.m_nPieceType),
                        localDir);
                    // m_nPedType at +0x720 == 6 reports
                    // CRIME_SHOOT_COP, else CRIME_SHOOT_PED
                    // (TERAMATI 0x6FC8A4; ped type name for 6
                    // BELUM TERBUKTI).
                    ext_ReportCrime(
                        Field<int32>(entity, 0x720) == 6 ? 5 : 4,
                        entity, bullet.m_pEntBulletOwner);
                    newPos = colPoint.m_vecPosition;
                }
                if (CLocalisation::Blood()) {
                    // m_lightingFromCollision at +0x188
                    // (name from Core/Physical.h).
                    g_fx.AddBlood(colPoint.m_vecPosition,
                                  colPoint.m_vecNormal, 8,
                                  Field<float>(entity, 0x188));
                    if (Field<int32>(entity, 0x54C) == 55) {
                        // PED_DEAD: blend the floor anim on
                        // the ped clump (m_pRwObject +0x20).
                        // ANIM_STD_HIT_FLOOR_FRONT when a
                        // 0x800-flagged association exists,
                        // else ANIM_STD_HIT_FLOOR (TERAMATI
                        // 0x6FCB7C; enumerator names from
                        // Animation/AnimManager.h).
                        auto* clump = reinterpret_cast<RpClump*>(
                            Field<void*>(entity, 0x20));
                        const bool hasAssoc =
                            RpAnimBlendClumpGetFirstAssociation(
                                clump, 0x800) != nullptr;
                        CAnimBlendAssociation* assoc =
                            CAnimManager::BlendAnimation(
                                clump, ANIM_STD_PED,
                                hasAssoc ? ANIM_STD_HIT_FLOOR_FRONT
                                         : ANIM_STD_HIT_FLOOR,
                                8.0f);
                        if (assoc) {
                            assoc->SetCurrentTime(0.0f);
                            // m_bitsFlag +0x46: clear bits
                            // 1..3, set bit 0 (TERAMATI).
                            assoc->m_bitsFlag = static_cast<uint16>(
                                (assoc->m_bitsFlag & 0xFFF6) | 1);
                        }
                    }
                    newPos = colPoint.m_vecPosition;
                }
            } else {
                // Building/object/other: bullet impact FX
                // first (TERAMATI 0x6FC924), same blend math
                // as the vehicle path.
                if (TheCamera.IsSphereVisible(
                        colPoint.m_vecPosition, 1.0f)) {
                    const uint8 lighting =
                        colPoint.m_dataB.m_lighting;
                    const float dn =
                        CCustomBuildingDNPipeline::m_fDNBalanceParam;
                    const float low =
                        static_cast<float>(lighting & 0xF) * 0.5f /
                        15.0f;
                    const float high =
                        static_cast<float>(lighting >> 4) * 0.5f /
                        15.0f;
                    const float blend = (low - dn * low) + dn * high;
                    g_fx.AddBulletImpact(
                        colPoint.m_vecPosition, colPoint.m_vecNormal,
                        colPoint.m_dataB.m_nSurfaceType, 8, blend);
                }
                CEntity* owner = bullet.m_pEntBulletOwner;
                const bool ownerAttached =
                    owner && EntityType(owner) == 3 &&
                    Field<CEntity*>(owner, 0x150) == entity;
                if (!ownerAttached && hitType == 1) {
                    // Building: record its model index in
                    // the owner player's data
                    // (m_pPlayerData +0x540, field +0xC0;
                    // field name BELUM TERBUKTI).
                    if (owner && EntityType(owner) == 3) {
                        void* playerData =
                            Field<void*>(owner, 0x540);
                        if (playerData)
                            Field<int32>(playerData, 0xC0) =
                                Field<int16>(entity, 0x32);
                    }
                } else if (!ownerAttached && hitType == 4) {
                    // Object. m_nCollisionDamageEffect +0x1A8
                    // and packed m_pObjectInfo +0x1C4 (names
                    // from Objects/Object.h).
                    void* objectInfo = Field<void*>(entity, 0x1C4);
                    if (Field<uint8>(entity, 0x1A8) >= 200) {
                        const int32 infoField4C =
                            Field<int32>(objectInfo, 0x4C);
                        if (infoField4C == 2) {
                            // fBreakThreshold +0x38 * 151,
                            // then ObjectDamage(50) again
                            // below (double call, TERAMATI
                            // 0x6FCC7C, quirk kept).
                            ext_ObjectDamage(
                                entity,
                                Field<float>(objectInfo, 0x38) *
                                    151.0f,
                                &colPoint.m_vecPosition,
                                &colPoint.m_vecNormal,
                                bullet.m_pEntBulletOwner,
                                bullet.m_eBulletType);
                        } else if (infoField4C == 1) {
                            // Also followed by ObjectDamage(50)
                            // below (TERAMATI 0x6FCA04).
                            ext_ObjectDamage(
                                entity, 151.0f,
                                &colPoint.m_vecPosition,
                                &colPoint.m_vecNormal,
                                bullet.m_pEntBulletOwner,
                                bullet.m_eBulletType);
                        }
                    } else if (!(Field<uint8>(entity, 0x64) & 0x4) &&
                               Field<float>(objectInfo, 0x18) <
                                   99.9f) {
                        // fDamageMultiplier +0x18 < 99.9 and
                        // byte +0x64 bit 2 clear (field name
                        // BELUM TERBUKTI).
                        if ((Field<uint64>(entity, 0x28) &
                             0x40004) != 0 &&
                            Field<float>(objectInfo, 0x14) <= 0.0f) {
                            // CFlags bits 2+18 (bIsStatic /
                            // bIsInSafePosition, Entity.h):
                            // SetIsStatic(false) is vtable
                            // slot 5 (TERAMATI 0x6FCC28).
                            entity->SetIsStatic(false);
                            ext_PhysicalAddToMovingList(entity);
                        }
                        if ((Field<uint64>(entity, 0x28) &
                             0x40004) == 0) {
                            ext_PhysicalApplyMoveForce(
                                entity,
                                CVector(colPoint.m_vecNormal.x *
                                            -7.5f,
                                        colPoint.m_vecNormal.y *
                                            -7.5f,
                                        colPoint.m_vecNormal.z *
                                            -7.5f));
                        }
                    }
                    ext_ObjectDamage(entity, 50.0f,
                                     &colPoint.m_vecPosition,
                                     &colPoint.m_vecNormal,
                                     bullet.m_pEntBulletOwner,
                                     bullet.m_eBulletType);
                }
            }

            if (bullet.m_eBulletType == WEAPONTYPE_SNIPERRIFLE) {
                CVector dir(newPos.x - oldPos.x, newPos.y - oldPos.y,
                            newPos.z - oldPos.z);
                dir.Normalise();
                const float dot = dir.x * colPoint.m_vecNormal.x +
                                  dir.y * colPoint.m_vecNormal.y +
                                  dir.z * colPoint.m_vecNormal.z;
                if (dot < 0.0f) {
                    const float angle =
                        asinf(-dot) * 180.0f / 3.1415927f;
                    AudioEngine.ReportBulletHit(
                        entity, colPoint.m_dataB.m_nSurfaceType,
                        colPoint.m_vecPosition, angle);
                }
            }
            ext_WasGlassHitByBullet(entity, colPoint.m_vecPosition);
        }

        CWorld::bIncludeDeadPeds = 0;
        CWorld::bIncludeCarTyres = 0;
        CWorld::bIncludeBikers = 0;
        CWorld::pIgnoreEntity = nullptr;

        if (bullet.m_eBulletType == WEAPONTYPE_SNIPERRIFLE) {
            PlayerSniperBulletStart = oldPos;
            PlayerSniperBulletEnd = newPos;
            ext_TestSniperCollision(&PlayerSniperBulletStart,
                                    &PlayerSniperBulletEnd);
        }
        bullet.m_vecBulletPosition = newPos;
        if (entity)
            bullet.m_bBulletActive = false;
    }
}
