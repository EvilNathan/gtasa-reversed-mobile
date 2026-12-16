#pragma once

#include "../../core/Types.h"
#include "Weapon.h" // eWeaponType, CVector

// CWeaponInfo — original in Weapons/WeaponInfo.cpp (DWARF decl
// Weapons/WeaponInfo.h:220, size 0x70). All 9 ledger CWeaponInfo
// rows are reimplemented in WeaponInfo.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device
// (verified only after Farhan's real-device test). Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// The 80 info slots live in the file-scope aWeaponInfo array
// (0xD2B0FC..0xD2D3FC, TERAMATI): STD entries for weapon types
// 0..46, then POOR/PRO/SPECIAL blocks for the 11 skill weapons
// (types 22..32) at +25/+36/+47 offsets (see GetWeaponInfo).
// ms_aWeaponAimOffsets (0xD2D3FC, 21 entries) immediately
// follows it. ms_aWeaponNames (0x88F6C8) has 49 entries
// (types 0..48; index 47 is "" and 48 is "ARMOUR", TERAMATI
// from the .data relocations). DWARF types it char*[]; const
// here (same mangled name, ponytail).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Weapons/Weapon.cpp carries a local CWeaponInfoLayout
//   stand-in plus asm-label externals for GetWeaponInfo /
//   GetWeaponReloadTime / Initialise / Shutdown and its own
//   tAnimAimOffsets copy; the real declarations below
//   supersede them (same mangled names, no link conflict).
// - Core/Pad.cpp, Core/Cam.cpp, Core/Shopping.cpp,
//   Core/GameLogic.cpp, Animation/CutsceneMgr.cpp,
//   Objects/{Garage,Garages,Pickup,Pickups}.cpp,
//   Renderer/VisibilityPlugins.cpp, Peds/{Ped,PlayerPed,
//   Population}.cpp reach this class through asm aliases /
//   minimal local declarations; same deal.
// - The DWARF-declared ctor/dtor (WeaponInfo.h:288-289) and
//   the other declared getters (GetRequiredSkillStat,
//   GetWeaponFireType, GetTargetRange, ..., GetNumMeleeCombos,
//   lines 300-370) have no symbol in this build (TERAMATI, nm;
//   only GetTargetHeadRange/GetWeaponReloadTime are emitted)
//   and are not declared here; the implicit default ctor is
//   trivial apart from CVector.

enum AssocGroupId : int32; // full enum in Animation/AnimManager.h

// eFireType (DWARF WeaponInfo.h:161, TERAMATI).
enum eFireType : int32 {
    FIRETYPE_MELEE = 0,
    FIRETYPE_INSTANT_HIT = 1,
    FIRETYPE_PROJECTILE = 2,
    FIRETYPE_AREA_EFFECT = 3,
    FIRETYPE_CAMERA = 4,
    FIRETYPE_USE = 5,
    FIRETYPE_LAST_FIRETYPE = 6,
};

// eWeaponSkill (DWARF WeaponInfo.h:134, TERAMATI).
enum eWeaponSkill : int32 {
    WEAPONSKILL_POOR = 0,
    WEAPONSKILL_STD = 1,
    WEAPONSKILL_PRO = 2,
    WEAPONSKILL_SPECIAL = 3,
    WEAPONSKILL_MAX_NUMBER = 4,
};

// tAnimAimOffsets (DWARF WeaponInfo.h:206-217, size 0x18).
struct tAnimAimOffsets {
    float fAimFromX;              // 0x00
    float fAimFromZ;              // 0x04
    float fDuckAimX;              // 0x08
    float fDuckAimZ;              // 0x0C
    uint16 nReloadSampleA;        // 0x10
    uint16 nReloadSampleB;        // 0x12
    uint16 nReloadSampleCrouchedA; // 0x14
    uint16 nReloadSampleCrouchedB; // 0x16
};

VALIDATE_SIZE(tAnimAimOffsets, 0x18);
VALIDATE_OFFSET(tAnimAimOffsets, fAimFromX, 0x0);
VALIDATE_OFFSET(tAnimAimOffsets, fAimFromZ, 0x4);
VALIDATE_OFFSET(tAnimAimOffsets, fDuckAimX, 0x8);
VALIDATE_OFFSET(tAnimAimOffsets, fDuckAimZ, 0xC);
VALIDATE_OFFSET(tAnimAimOffsets, nReloadSampleA, 0x10);
VALIDATE_OFFSET(tAnimAimOffsets, nReloadSampleB, 0x12);
VALIDATE_OFFSET(tAnimAimOffsets, nReloadSampleCrouchedA, 0x14);
VALIDATE_OFFSET(tAnimAimOffsets, nReloadSampleCrouchedB, 0x16);

class CWeaponInfo {
public:
    eFireType m_eFireType;      // 0x00
    float m_fTargetRange;       // 0x04
    float m_fWeaponRange;       // 0x08
    int32 m_modelId;            // 0x0C
    int32 m_modelId2;           // 0x10
    int32 m_nWeaponSlot;        // 0x14
    int32 m_nFlags;             // 0x18
    AssocGroupId m_animGroup;   // 0x1C
    int16 m_nAmmo;              // 0x20
    int16 m_nDamage;            // 0x22
    CVector m_vecFireOffset;    // 0x24
    eWeaponSkill m_SkillLevel;  // 0x30
    int32 m_nReqStatLevel;      // 0x34
    float m_fAccuracy;          // 0x38
    float m_fMoveSpeed;         // 0x3C
    float m_animLoopStart;      // 0x40
    float m_animLoopEnd;        // 0x44
    float m_animFireTime;       // 0x48
    float m_anim2LoopStart;     // 0x4C
    float m_anim2LoopEnd;       // 0x50
    float m_anim2FireTime;      // 0x54
    float m_animBreakoutTime;   // 0x58
    float m_fSpeed;             // 0x5C
    float m_fRadius;            // 0x60
    float m_fLifeSpan;          // 0x64
    float m_fSpread;            // 0x68
    int16 m_nAimOffsetIndex;    // 0x6C
    int8 m_defaultCombo;        // 0x6E
    int8 m_nCombosAvailable;    // 0x6F

    static const char* ms_aWeaponNames[49]; // 0x88F6C8
    static tAnimAimOffsets ms_aWeaponAimOffsets[21]; // 0xD2D3FC

    static void Initialise();     // 0x560E20
    static void Shutdown();       // 0x709BA4 (empty, TERAMATI)
    static void LoadWeaponData(); // 0x560EA8
    // strcasecmp over ms_aWeaponNames[0..48]; not found -> 0
    // (WEAPONTYPE_UNARMED), TERAMATI 0x709C24.
    static eWeaponType FindWeaponType(const char* name);
    // strcmp chain; "USE" returns 6 (FIRETYPE_LAST_FIRETYPE)
    // and unknown names return 0 — quirk TERAMATI 0x5615BC.
    static eFireType FindWeaponFireType(const char* name);
    // skill is read as an unsigned byte; skill > 3 returns
    // &aWeaponInfo[47] regardless of type, and the final index
    // is truncated to int16 — quirks TERAMATI 0x709BA8.
    static CWeaponInfo* GetWeaponInfo(eWeaponType type,
                                      int8 skill);
    static int32 GetSkillStatIndex(eWeaponType type); // 0x709BFC
    float GetTargetHeadRange();     // 0x709C78
    int32 GetWeaponReloadTime();    // 0x709C9C
};

VALIDATE_SIZE(CWeaponInfo, 0x70);
VALIDATE_OFFSET(CWeaponInfo, m_eFireType, 0x0);
VALIDATE_OFFSET(CWeaponInfo, m_fTargetRange, 0x4);
VALIDATE_OFFSET(CWeaponInfo, m_fWeaponRange, 0x8);
VALIDATE_OFFSET(CWeaponInfo, m_modelId, 0xC);
VALIDATE_OFFSET(CWeaponInfo, m_modelId2, 0x10);
VALIDATE_OFFSET(CWeaponInfo, m_nWeaponSlot, 0x14);
VALIDATE_OFFSET(CWeaponInfo, m_nFlags, 0x18);
VALIDATE_OFFSET(CWeaponInfo, m_animGroup, 0x1C);
VALIDATE_OFFSET(CWeaponInfo, m_nAmmo, 0x20);
VALIDATE_OFFSET(CWeaponInfo, m_nDamage, 0x22);
VALIDATE_OFFSET(CWeaponInfo, m_vecFireOffset, 0x24);
VALIDATE_OFFSET(CWeaponInfo, m_SkillLevel, 0x30);
VALIDATE_OFFSET(CWeaponInfo, m_nReqStatLevel, 0x34);
VALIDATE_OFFSET(CWeaponInfo, m_fAccuracy, 0x38);
VALIDATE_OFFSET(CWeaponInfo, m_fMoveSpeed, 0x3C);
VALIDATE_OFFSET(CWeaponInfo, m_animLoopStart, 0x40);
VALIDATE_OFFSET(CWeaponInfo, m_animLoopEnd, 0x44);
VALIDATE_OFFSET(CWeaponInfo, m_animFireTime, 0x48);
VALIDATE_OFFSET(CWeaponInfo, m_anim2LoopStart, 0x4C);
VALIDATE_OFFSET(CWeaponInfo, m_anim2LoopEnd, 0x50);
VALIDATE_OFFSET(CWeaponInfo, m_anim2FireTime, 0x54);
VALIDATE_OFFSET(CWeaponInfo, m_animBreakoutTime, 0x58);
VALIDATE_OFFSET(CWeaponInfo, m_fSpeed, 0x5C);
VALIDATE_OFFSET(CWeaponInfo, m_fRadius, 0x60);
VALIDATE_OFFSET(CWeaponInfo, m_fLifeSpan, 0x64);
VALIDATE_OFFSET(CWeaponInfo, m_fSpread, 0x68);
VALIDATE_OFFSET(CWeaponInfo, m_nAimOffsetIndex, 0x6C);
VALIDATE_OFFSET(CWeaponInfo, m_defaultCombo, 0x6E);
VALIDATE_OFFSET(CWeaponInfo, m_nCombosAvailable, 0x6F);

// File-scope slot array, 0xD2B0FC (TERAMATI, nm).
extern CWeaponInfo aWeaponInfo[80];
