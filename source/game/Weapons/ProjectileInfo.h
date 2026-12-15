#pragma once

#include "../../core/Types.h"
#include "../Objects/Object.h" // CObject (CProjectile base), CEntity
#include "Weapon.h"            // eWeaponType, CVector

// CProjectileInfo — original in Weapons/ProjectileInfo.cpp (DWARF
// decl Weapons/ProjectileInfo.h:22, size 0x38). All 12 ledger
// CProjectileInfo rows are reimplemented in ProjectileInfo.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device (verified only after Farhan's real-device
// test). Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// The 32 info slots live in the file-scope gaProjectileInfo
// array (0xD29508, immediately before ms_apProjectile at
// 0xD29C08 = gaProjectileInfo + 32*0x38, TERAMATI); there is no
// ms_aProjectileInfo static in this build.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Objects/Object.h carries its own CPhysical stand-in (the
//   canonical Core/Physical.h defines a minimal CObject instead
//   and cannot be included with it); CProjectile below derives
//   from Object.h's CObject. Core/World.h also cannot be
//   included with Object.h (CPtrNodeDoubleLink redefinition),
//   so ProjectileInfo.cpp reaches CWorld through asm-label
//   externals carrying the original mangled names.
// - Core/World.cpp and Core/PlayerInfo.cpp carry minimal local
//   CProjectileInfo declarations (RemoveAllProjectiles /
//   RemoveDetonatorProjectiles only); the real declaration
//   below supersedes them. Weapons/Weapon.cpp, Objects/
//   Object.cpp and Core/Pools.cpp reach this class through
//   asm-label aliases; same mangled names, no conflict.
// - CProjectile (Objects/Projectile.h:11 in the original, size
//   0x1F8 = sizeof(CObject), no extra members) is declared here
//   only because its own batch has not landed; its ctor/dtor
//   are external (0x54093C / 0x5409D4). Move it to
//   Objects/Projectile.h when that batch lands.
// - The DWARF-declared GetProjectileMessage_Server/Client,
//   TellClientsAboutProjectilesOff and
//   ProcessProjectilesOffMessage have no symbol in this build
//   (TERAMATI, nm) and are not declared here.

class CProjectile : public CObject {
public:
    CProjectile(int32 modelIndex); // C1/C2 0x54093C, external
    ~CProjectile() override;       // D1/D2 0x5409D4, external
};

VALIDATE_SIZE(CProjectile, 0x1F8);

class CProjectileInfo {
public:
    eWeaponType m_eProjectileType;   // 0x00
    // 0x04..0x07 padding
    CEntity* m_pEntProjectileOwner;  // 0x08
    CEntity* m_pTargetEntity;        // 0x10
    uint32 m_fTimeExpires;           // 0x18 (UInt32 in DWARF)
    bool m_bProjectileActive;        // 0x1C
    // 0x1D..0x1F padding
    CVector OldCoors;                // 0x20
    // 0x2C..0x2F padding
    FxSystem_c* m_fxSystem;          // 0x30

    static CProjectile* ms_apProjectile[32]; // 0xD29C08

    static void Initialise(); // 0x6FE410
    static void Shutdown();   // 0x6FE4B4
    // No bounds check in the original (TERAMATI 0x6FE508).
    static CProjectileInfo* GetProjectileInfo(int32 index);
    // destroy != 0: g_fxMan.DestroyFxSystem; == 0: fx->Kill().
    // Parameter name INFERENSI; DWARF type bool8 (= uint8).
    void RemoveFXSystem(uint8 destroy); // 0x6FE468
    static bool AddProjectile(CEntity* creator, eWeaponType type,
                              CVector origin, float force,
                              CVector* targetPos,
                              CEntity* target); // 0x6FE51C
    static void RemoveProjectile(CProjectileInfo* info,
                                 CProjectile* projectile); // 0x6FEFC8
    static void RemoveNotAdd(CEntity* creator, eWeaponType type,
                             CVector origin); // 0x6FF1A8
    static void Update();                     // 0x6FF218
    // remove != false also deletes in-range projectiles
    // (INFERENSI from 0x6FFEF0; parameter name BELUM TERBUKTI).
    static bool IsProjectileInRange(float x1, float x2, float y1,
                                    float y2, float z1, float z2,
                                    bool remove);
    static void RemoveDetonatorProjectiles(); // 0x6FEEF4
    static void RemoveAllProjectiles();       // 0x700068
    static bool RemoveIfThisIsAProjectile(CObject* object); // 0x70013C
};

VALIDATE_SIZE(CProjectileInfo, 0x38);
VALIDATE_OFFSET(CProjectileInfo, m_eProjectileType, 0x0);
VALIDATE_OFFSET(CProjectileInfo, m_pEntProjectileOwner, 0x8);
VALIDATE_OFFSET(CProjectileInfo, m_pTargetEntity, 0x10);
VALIDATE_OFFSET(CProjectileInfo, m_fTimeExpires, 0x18);
VALIDATE_OFFSET(CProjectileInfo, m_bProjectileActive, 0x1C);
VALIDATE_OFFSET(CProjectileInfo, OldCoors, 0x20);
VALIDATE_OFFSET(CProjectileInfo, m_fxSystem, 0x30);

// File-scope slot array, 0xD29508 (TERAMATI, nm).
extern CProjectileInfo gaProjectileInfo[32];
