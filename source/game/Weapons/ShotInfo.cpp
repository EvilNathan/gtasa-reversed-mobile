// CShotInfo reimplementation from the arm64 disassembly of
// the locked target build. Status: reversed, NOT verified on
// device. Claims TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI. Externals whose canonical header conflicts with
// Weapons/Weapon.h (CPed, CWorld, CFireManager, CAudioEngine)
// are asm-label free functions/variables carrying the
// original mangled name.

#include "ShotInfo.h"

#include <cmath>
#include <cstdlib>

#include "../Core/Range.h"  // CVector2D
#include "../Core/Timer.h"  // CTimer statics
#include "WeaponInfo.h"     // CWeaponInfo::GetWeaponInfo

CShotInfo gaShotInfo[100];
float CShotInfo::ms_afRandTable[20];

// ---- external functions/variables (mangled name = asm label) ----
#define EXT(ret, name, mangled, args) \
    extern ret name args __asm__(mangled)
#define EXTV(type, name, mangled) extern type name __asm__(mangled)

struct CFireManager;
struct CAudioEngine;

EXTV(CFireManager, gFireManager, "gFireManager"); // 0xBC12D8
EXTV(CAudioEngine, AudioEngine, "AudioEngine");   // 0xBB65F8

EXT(bool, ext_PedIsPointerValid, "_ZN4CPed14IsPointerValidEv",
    (CEntity*)); // 0x59DF64
EXT(bool, ext_PedIsPedInControl, "_ZN4CPed14IsPedInControlEv",
    (CEntity*)); // 0x597A0C
EXT(int32, ext_PedGetLocalDirection,
    "_ZN4CPed17GetLocalDirectionERK9CVector2D",
    (CEntity*, const CVector2D&)); // 0x59A714
EXT(CEntity*, ext_FindPlayerPed, "_Z13FindPlayerPedi",
    (int32)); // 0x4EFAE0
// Return CFire* in the original; unused here (TERAMATI).
EXT(void*, ext_StartFire,
    "_ZN12CFireManager9StartFireEP7CEntityS1_fhja",
    (CFireManager*, CEntity*, CEntity*, float, uint8, uint32,
     int8)); // 0x4D48E0
EXT(bool, ext_ExtinguishPointWithWater,
    "_ZN12CFireManager24ExtinguishPointWithWaterE7CVectorff",
    (CFireManager*, CVector, float, float)); // 0x4D4E80
EXT(int32, ext_SprayPaintWorld,
    "_ZN6CWorld15SprayPaintWorldER7CVectorS1_fb",
    (CVector&, CVector&, float, bool)); // 0x50FEA4
EXT(void, ext_SetCarsOnFire, "_ZN6CWorld13SetCarsOnFireEffffP7CEntity",
    (float, float, float, float, CEntity*)); // 0x50FA40
EXT(void, ext_SetWorldOnFire,
    "_ZN6CWorld14SetWorldOnFireEffffP7CEntity",
    (float, float, float, float, CEntity*)); // 0x50FB8C
EXT(void, ext_ReportFrontendAudioEvent,
    "_ZN12CAudioEngine24ReportFrontendAudioEventEiff",
    (CAudioEngine*, int32, float, float)); // 0x49AADC

namespace {

template <typename T>
T& Field(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

// CEntity::GetPosition inlined in the original (TERAMATI
// 0x700680/0x700708): matrix translation at m_pMat+0x30 when
// a matrix is allocated (CPlaceable+0x18), else the simple
// transform position at +0x08.
const CVector& EntityPosition(CEntity* entity) {
    char* matrix = Field<char*>(entity, 0x18);
    if (matrix)
        return *reinterpret_cast<CVector*>(matrix + 0x30);
    return Field<CVector>(entity, 0x08);
}

} // namespace

// 0x70020C. Every slot: type PISTOL, pos/vel zero, radius
// 1.0f, owner null, expiry 0, both bools false; then the
// rand table is copied from .rodata 0x7652E0 (TERAMATI:
// -0.05f .. +0.045f in 0.005f steps, middle entry ~0).
void CShotInfo::Initialise() {
    for (auto& shot : gaShotInfo) {
        shot.m_eShotType = WEAPONTYPE_PISTOL;
        shot.m_vecShotPosition = CVector(0.0f, 0.0f, 0.0f);
        shot.m_vecShotVelocity = CVector(0.0f, 0.0f, 0.0f);
        shot.m_fShotRadius = 1.0f;
        shot.m_pEntShotOwner = nullptr;
        shot.m_fTimeExpires = 0.0f;
        shot.m_bShotActive = false;
        shot.m_bSprayPaintDone = false;
    }
    static const float kRandTable[20] = {
        -0.05f, -0.045f, -0.04f, -0.035f, -0.03f,
        -0.025f, -0.02f, -0.015f, -0.01f, -0.005f,
        0.0f, 0.005f, 0.01f, 0.015f, 0.02f,
        0.025f, 0.03f, 0.035f, 0.04f, 0.045f,
    };
    for (int32 i = 0; i < 20; i++)
        ms_afRandTable[i] = kRandTable[i];
}

// 0x700290: single ret (TERAMATI).
void CShotInfo::Shutdown() {}

// 0x700294.
bool CShotInfo::AddShot(CEntity* owner, eWeaponType type,
                        CVector origin, CVector target) {
    CWeaponInfo* info = CWeaponInfo::GetWeaponInfo(type, 1);

    CShotInfo* shot = nullptr;
    for (auto& slot : gaShotInfo) {
        if (!slot.m_bShotActive) {
            shot = &slot;
            break;
        }
    }
    if (!shot)
        return false;

    shot->m_eShotType = type;
    shot->m_vecShotPosition = origin;
    shot->m_bShotActive = true;
    shot->m_bSprayPaintDone = false;
    shot->m_vecShotVelocity = CVector(target.x - origin.x,
                                      target.y - origin.y,
                                      target.z - origin.z);
    shot->m_fShotRadius = info->m_fRadius;

    if (info->m_fSpread != 0.0f) {
        // Quirk TERAMATI 0x700384..0x7003E8: x/y jitter is
        // scaled by m_fSpread, z jitter is NOT.
        shot->m_vecShotVelocity.x +=
            ms_afRandTable[std::rand() % 20] * info->m_fSpread;
        shot->m_vecShotVelocity.y +=
            ms_afRandTable[std::rand() % 20] * info->m_fSpread;
        shot->m_vecShotVelocity.z += ms_afRandTable[std::rand() % 20];
    }
    shot->m_vecShotVelocity.Normalise();

    // m_nFlags bit 17 (byte +0x1A bit 1, TERAMATI 0x7003F4):
    // speed gets a rand-table offset. Flag name BELUM
    // TERBUKTI.
    float speed = info->m_fSpeed;
    if (info->m_nFlags & 0x20000)
        speed += ms_afRandTable[std::rand() % 20];

    shot->m_vecShotVelocity.x *= speed;
    shot->m_vecShotVelocity.y *= speed;
    shot->m_vecShotVelocity.z *= speed;
    shot->m_pEntShotOwner = owner;
    // (float)(int32)(m_fLifeSpan + (float)timerMs): the
    // truncating fcvtzs/scvtf pair is TERAMATI 0x700478.
    shot->m_fTimeExpires = static_cast<float>(static_cast<int32>(
        info->m_fLifeSpan +
        static_cast<float>(CTimer::m_snTimeInMilliseconds)));
    return true;
}

// 0x7004A8.
void CShotInfo::Update() {
    for (int32 i = 0; i < 100; i++) {
        CShotInfo& shot = gaShotInfo[i];

        // Owner sanity: a ped owner (m_info.nType == 3 at
        // +0x5A, low 3 bits) that no longer points at a
        // valid ped is dropped (TERAMATI 0x700514). This
        // runs even for inactive slots.
        if (shot.m_pEntShotOwner &&
            (Field<uint8>(shot.m_pEntShotOwner, 0x5A) & 0x7) == 3 &&
            !ext_PedIsPointerValid(shot.m_pEntShotOwner))
            shot.m_pEntShotOwner = nullptr;

        if (!shot.m_bShotActive)
            continue;

        CWeaponInfo* info =
            CWeaponInfo::GetWeaponInfo(shot.m_eShotType, 1);
        // Quirk TERAMATI 0x700564: expiry only clears the
        // active flag; the rest of this frame's update
        // still runs for the expired shot.
        if (shot.m_fTimeExpires <
            static_cast<float>(CTimer::m_snTimeInMilliseconds))
            shot.m_bShotActive = false;

        const float timeStep = CTimer::ms_fTimeStep;
        // m_nFlags bit 16: velocity decays by 0.96^timeStep.
        // Flag name BELUM TERBUKTI.
        if (info->m_nFlags & 0x10000) {
            const float decay = std::pow(0.96f, timeStep);
            shot.m_vecShotVelocity.x *= decay;
            shot.m_vecShotVelocity.y *= decay;
            shot.m_vecShotVelocity.z *= decay;
        }
        // m_nFlags bit 19: radius grows 0.075 per timeStep.
        if (info->m_nFlags & 0x80000)
            shot.m_fShotRadius += timeStep * 0.075f;

        shot.m_vecShotPosition.x +=
            timeStep * shot.m_vecShotVelocity.x;
        shot.m_vecShotPosition.y +=
            timeStep * shot.m_vecShotVelocity.y;
        shot.m_vecShotPosition.z +=
            timeStep * shot.m_vecShotVelocity.z;

        if (shot.m_pEntShotOwner) {
            // Quirk TERAMATI 0x700658/0x7006D0: squared
            // distance is compared against max(radius, 1),
            // NOT radius squared.
            const float range = shot.m_fShotRadius > 1.0f
                                    ? shot.m_fShotRadius
                                    : 1.0f;
            // Owner ped-intelligence near-ped array at
            // m_pPedIntelligence+0x2B0.. (indices 85 down
            // to 70, TERAMATI 0x700664/0x700798); the array
            // member name is INFERENSI, its exact bounds
            // BELUM TERBUKTI.
            CEntity** nearPeds =
                Field<CEntity**>(shot.m_pEntShotOwner, 0x538);
            for (int32 j = 85; j >= 70; j--) {
                CEntity* ped = nearPeds[j];
                if (!ped || !ext_PedIsPointerValid(ped))
                    continue;
                // Byte +0x585 bit 0 and byte +0x66 bit 3
                // both skip the ped; field names BELUM
                // TERBUKTI (TERAMATI 0x700678/0x700698).
                if (Field<uint8>(ped, 0x585) & 0x1)
                    continue;
                if (Field<uint8>(ped, 0x66) & 0x8)
                    continue;
                const CVector& pedPos = EntityPosition(ped);
                if (!ext_PedIsPedInControl(ped))
                    continue;
                const float dx = pedPos.x - shot.m_vecShotPosition.x;
                const float dy = pedPos.y - shot.m_vecShotPosition.y;
                const float dz = pedPos.z - shot.m_vecShotPosition.z;
                if (dx * dx + dy * dy + dz * dz >= range)
                    continue;

                if (shot.m_eShotType == WEAPONTYPE_SPRAYCAN ||
                    shot.m_eShotType == WEAPONTYPE_EXTINGUISHER) {
                    if (!shot.m_bSprayPaintDone) {
                        const CVector& ownerPos =
                            EntityPosition(shot.m_pEntShotOwner);
                        CVector2D dir(ownerPos.x - pedPos.x,
                                      ownerPos.y - pedPos.y);
                        const int32 localDir =
                            ext_PedGetLocalDirection(ped, dir);
                        // Piece type 3 is a hard-coded
                        // literal (TERAMATI 0x70074C); its
                        // enumerator name BELUM TERBUKTI.
                        CWeapon::GenerateDamageEvent(
                            reinterpret_cast<CPed*>(ped),
                            shot.m_pEntShotOwner, shot.m_eShotType,
                            info->m_nDamage,
                            static_cast<ePedPieceTypes>(3), localDir);
                        shot.m_bSprayPaintDone = true;
                    }
                } else {
                    ext_StartFire(&gFireManager, ped,
                                  shot.m_pEntShotOwner, 0.8f, 1,
                                  7000, 100);
                }
            }
        }

        if (shot.m_eShotType == WEAPONTYPE_EXTINGUISHER) {
            if (!shot.m_bSprayPaintDone &&
                ext_ExtinguishPointWithWater(&gFireManager,
                                             shot.m_vecShotPosition,
                                             shot.m_fShotRadius, 2.0f))
                shot.m_bSprayPaintDone = true;
        } else if (shot.m_eShotType == WEAPONTYPE_SPRAYCAN) {
            if (!shot.m_bSprayPaintDone) {
                CVector up;
                const int32 result = ext_SprayPaintWorld(
                    shot.m_vecShotPosition, up,
                    shot.m_fShotRadius * 1.5f, true);
                if (result != 0) {
                    shot.m_bSprayPaintDone = true;
                    // Quirk TERAMATI 0x70082C: velocity
                    // becomes 2*(vel - up*(vel.up)), not a
                    // true reflection vel - 2*up*(vel.up).
                    const CVector vel = shot.m_vecShotVelocity;
                    const float dot =
                        vel.x * up.x + vel.y * up.y + vel.z * up.z;
                    shot.m_vecShotVelocity.x =
                        2.0f * (vel.x - up.x * dot);
                    shot.m_vecShotVelocity.y =
                        2.0f * (vel.y - up.y * dot);
                    shot.m_vecShotVelocity.z =
                        2.0f * (vel.z - up.z * dot);
                    if (result == 2 &&
                        shot.m_pEntShotOwner ==
                            ext_FindPlayerPed(-1))
                        ext_ReportFrontendAudioEvent(&AudioEngine, 43,
                                                     0.0f, 1.0f);
                }
            }
        } else {
            if (((CTimer::m_FrameCounter + static_cast<uint32>(i)) &
                 0x3) == 0)
                ext_SetCarsOnFire(shot.m_vecShotPosition.x,
                                  shot.m_vecShotPosition.y,
                                  shot.m_vecShotPosition.z, 4.0f,
                                  shot.m_pEntShotOwner);
            ext_SetWorldOnFire(shot.m_vecShotPosition.x,
                               shot.m_vecShotPosition.y,
                               shot.m_vecShotPosition.z, 0.1f,
                               shot.m_pEntShotOwner);
        }
    }
}

// 0x700954.
uint8 CShotInfo::GetPositionOfPossibleFlame(uint8 index,
                                            CVector& out) {
    out = CVector(0.0f, 0.0f, 0.0f);
    const CShotInfo& shot = gaShotInfo[index];
    if (!shot.m_bShotActive)
        return 0;
    if (shot.m_eShotType != WEAPONTYPE_FLAMETHROWER)
        return 0;
    out = shot.m_vecShotPosition;
    return 1;
}
