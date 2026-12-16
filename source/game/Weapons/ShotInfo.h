#pragma once

#include "../../core/Types.h"
#include "Weapon.h" // eWeaponType, CVector, CEntity fwd

// CShotInfo — original in Weapons/ShotInfo.cpp (DWARF decl
// Weapons/ShotInfo.h:19, size 0x30). All 5 ledger CShotInfo
// rows are reimplemented in ShotInfo.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device
// (verified only after Farhan's real-device test). Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// The 100 shot slots live in the file-scope gaShotInfo array
// (0xD29D08..0xD2AFC8, immediately before ms_afRandTable,
// TERAMATI); there is no ms_aShotInfo static in this build.
// All five methods are static (TERAMATI: no this in the
// disassembly, DWARF declares no ctor/dtor).
//
// Integration conflicts: none found — no other repo file
// declares CShotInfo/gaShotInfo (TERAMATI, grep). ShotInfo.cpp
// reaches CPed/CWorld/CFireManager/CAudioEngine through
// asm-label externals because Peds/Ped.h carries its own
// eWeaponType copy and cannot be included with Weapon.h.

class CShotInfo {
public:
    eWeaponType m_eShotType;    // 0x00
    CVector m_vecShotPosition;  // 0x04
    CVector m_vecShotVelocity;  // 0x10
    float m_fShotRadius;        // 0x1C
    CEntity* m_pEntShotOwner;   // 0x20
    float m_fTimeExpires;       // 0x28 (ms timestamp as float)
    bool m_bShotActive;         // 0x2C
    bool m_bSprayPaintDone;     // 0x2D
    // 0x2E..0x2F padding

    static float ms_afRandTable[20]; // 0xD2AFC8

    static void Initialise(); // 0x70020C
    static void Shutdown();   // 0x700290 (empty, TERAMATI)
    // origin/target names INFERENSI: position = origin,
    // velocity = Normalise(target - origin) * weapon speed.
    // Returns false when all 100 slots are active.
    static bool AddShot(CEntity* owner, eWeaponType type,
                        CVector origin, CVector target); // 0x700294
    static void Update();                                 // 0x7004A8
    // DWARF return Bool8 / param UInt8 (= uint8, mangled h).
    // No bounds check on index (TERAMATI 0x700954, quirk):
    // out is zeroed, then set to the slot position and 1
    // returned only for an active WEAPONTYPE_FLAMETHROWER.
    static uint8 GetPositionOfPossibleFlame(uint8 index,
                                            CVector& out); // 0x700954
};

VALIDATE_SIZE(CShotInfo, 0x30);
VALIDATE_OFFSET(CShotInfo, m_eShotType, 0x0);
VALIDATE_OFFSET(CShotInfo, m_vecShotPosition, 0x4);
VALIDATE_OFFSET(CShotInfo, m_vecShotVelocity, 0x10);
VALIDATE_OFFSET(CShotInfo, m_fShotRadius, 0x1C);
VALIDATE_OFFSET(CShotInfo, m_pEntShotOwner, 0x20);
VALIDATE_OFFSET(CShotInfo, m_fTimeExpires, 0x28);
VALIDATE_OFFSET(CShotInfo, m_bShotActive, 0x2C);
VALIDATE_OFFSET(CShotInfo, m_bSprayPaintDone, 0x2D);

// File-scope slot array, 0xD29D08 (TERAMATI, nm).
extern CShotInfo gaShotInfo[100];
