#pragma once

#include "../../core/Types.h"
#include "Weapon.h" // eWeaponType, CVector, CEntity/CPed fwd

// CBulletInfo — original in Weapons/BulletInfo.cpp (DWARF decl
// Weapons/BulletInfo.h:18, size 0x38; DWARF carries no member
// list for this class in the locked build, TERAMATI). All 4
// ledger CBulletInfo rows are reimplemented in BulletInfo.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device (verified only after Farhan's real-device
// test). Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI; member names
// are INFERENSI from use (no DWARF members to copy).
//
// The 8 bullet slots live in the file-scope gaBulletInfo array
// (0xD28A08..0xD28BC8, immediately before
// PlayerSniperBulletStart, TERAMATI); there is no static member
// array in this build. All four methods are static (TERAMATI:
// no this in the disassembly, no ctor/dtor symbol).
//
// Quirks preserved (TERAMATI, see BulletInfo.cpp): AddBullet
// never uses slot 7 (its end-pointer check also fires when only
// the last slot is free), Initialise leaves position/velocity/
// damage untouched, and an expired bullet still runs the rest
// of its Update for that frame.
//
// Integration conflicts: Weapon.cpp reaches the four methods
// through asm-label externals and declares AddBullet as void
// (the real return is bool, ignored there); the declarations
// below supersede those. No other repo file declares
// CBulletInfo/gaBulletInfo (TERAMATI, grep).

class CBulletInfo {
public:
    eWeaponType m_eBulletType;      // 0x00
    uint32 m_pad04;                 // 0x04, never touched (TERAMATI)
    CEntity* m_pEntBulletOwner;     // 0x08
    float m_fBulletTimeExpires;     // 0x10 (ms timestamp as float)
    bool m_bBulletActive;           // 0x14
    // 0x15..0x17 padding
    CVector m_vecBulletPosition;    // 0x18
    CVector m_vecBulletVelocity;    // 0x24
    int16 m_nBulletDamage;          // 0x30
    // 0x32..0x37 padding (never touched, TERAMATI)

    static void Initialise(); // 0x6FC4C8
    static void Shutdown();   // 0x6FC558 (empty, TERAMATI)
    // position/velocity names INFERENSI: Update advances
    // position by velocity * ms_fTimeStep * 0.5. Returns
    // false when slots 0..6 are all active (slot 7 is never
    // handed out, quirk TERAMATI 0x6FC5C0).
    static bool AddBullet(CEntity* owner, eWeaponType type,
                          CVector position,
                          CVector velocity); // 0x6FC55C
    static void Update();                    // 0x6FC638
};

VALIDATE_SIZE(CBulletInfo, 0x38);
VALIDATE_OFFSET(CBulletInfo, m_eBulletType, 0x0);
VALIDATE_OFFSET(CBulletInfo, m_pEntBulletOwner, 0x8);
VALIDATE_OFFSET(CBulletInfo, m_fBulletTimeExpires, 0x10);
VALIDATE_OFFSET(CBulletInfo, m_bBulletActive, 0x14);
VALIDATE_OFFSET(CBulletInfo, m_vecBulletPosition, 0x18);
VALIDATE_OFFSET(CBulletInfo, m_vecBulletVelocity, 0x24);
VALIDATE_OFFSET(CBulletInfo, m_nBulletDamage, 0x30);

// File-scope slot array, 0xD28A08 (TERAMATI, nm; internal
// linkage in the original, exposed here like gaShotInfo).
extern CBulletInfo gaBulletInfo[8];
