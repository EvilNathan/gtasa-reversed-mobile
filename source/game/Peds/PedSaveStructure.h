#pragma once

#include "Ped.h" // CPed, CWeapon, CPedFlags, eWeaponType/State

// CPedSaveStructure — original declared in Peds/Ped.h:1142
// (DWARF, byte_size 0x1A4, no member list in the locked
// build's DWARF), bodies in SaveLoad/savegame_overlay.cpp.
// Both ledger rows (Construct 0x576758, 520 bytes; Extract
// 0x576960, 408 bytes) are reimplemented in
// PedSaveStructure.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...c6af11).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Member offsets/types below are TERAMATI from the two
// bodies; member names are INFERENSI from the CPed fields
// they mirror (the DWARF carries no member names for this
// class). The struct is trivial in the original (no ctor
// symbol; CPed::Save fills a raw 0x1A4 stack buffer), so
// bytes neither body touches (0x187, 0x18E..0x18F and the
// trailing word at 0x1A0) keep whatever the buffer held —
// quirk TERAMATI, preserved by the explicit padding members
// and the anonymous union around m_vecPos (CVector's NSDMIs
// would otherwise zero it on default construction).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Peds/Ped.cpp reaches Construct/Extract through asm-label
//   externals over a raw uint8[0x1A4] buffer; this header
//   supersedes them.
// - tests/collision_stubs.cpp weak-stubs both symbols
//   (stub_ped_48/49) and tests/test_ped.cpp weak-stubs them
//   too; the strong definitions here win at link time.
// - Weapons/WeaponInfo.h and Control/EntryExitManager.h
//   cannot be included alongside Ped.h (duplicate
//   eWeaponType/CWeapon and CRect definitions), so the .cpp
//   reaches CWeaponInfo::GetWeaponInfo and
//   CEntryExitManager::mp_poolEntryExits through asm labels
//   with the canonical field offsets noted there.

class CPedSaveStructure {
public:
    // One saved weapon slot: the first 0x1C bytes of CWeapon
    // (size 0x20) copied verbatim, TERAMATI. That includes
    // the padding at +0x16 and the low half of
    // CWeapon::m_pWeaponFxSys at +0x18, which is written to
    // the save and never read back on Extract (quirk
    // TERAMATI; the original member name/type at +0x18 is
    // BELUM TERBUKTI).
    struct WeaponSave {
        eWeaponType m_eWeaponType;              // 0x00
        eWeaponState m_eState;                  // 0x04
        int32 m_nAmmoInClip;                    // 0x08
        int32 m_nAmmoTotal;                     // 0x0C
        uint32 m_nTimer;                        // 0x10
        bool m_bFirstPersonWeaponModeSelected;  // 0x14
        bool m_bDontPlaceInHand;                // 0x15
        uint8 m_pad16[2];                       // 0x16, copied raw
        uint32 m_nField18;                      // 0x18, see above
    };

    union { CVector m_vecPos; };    // 0x00
    float m_fHeading;               // 0x0C
    float m_fHealth;                // 0x10
    float m_fArmour;                // 0x14
    WeaponSave m_aWeapons[13];      // 0x18
    uint8 m_nCharCreatedBy;         // 0x184
    int8 m_nCurrentWeapon;          // 0x185
    uint8 m_nAreaCode;              // 0x186
    uint8 m_pad187;                 // 0x187, untouched
    int32 m_nLastEntryExitIndex;    // 0x188, -1 = none
    uint8 m_nExtraMeleeCombo;       // 0x18C
    uint8 m_nExtraMeleeComboFlags;  // 0x18D
    uint8 m_pad18E[2];              // 0x18E, untouched
    CPedFlags m_nPedFlags;          // 0x190
    uint32 m_nField1A0;             // 0x1A0, untouched,
                                    // purpose BELUM TERBUKTI

    // No ctor symbol in the original; this inline default
    // ctor exists only so the union member compiles, and
    // deliberately leaves every byte uninitialised.
    CPedSaveStructure() {}

    // 0x576758. Snapshots pos/heading (matrix if allocated,
    // else simple transform; heading = atan2f(-xy, yy) from
    // the matrix), health/armour, all 13 weapon slots (raw
    // 0x1C each), created-by/current-weapon/area-code/melee
    // bytes, ped flags, and the pool index of
    // m_pLastEntryExit — but only when the entry exit (or
    // its pLink, if set) has a non-zero area code; otherwise
    // -1 (quirks TERAMATI).
    void Construct(CPed* ped);

    // 0x576960. Writes pos/heading (desired then current)/
    // health/armour back, restores the byte fields (current
    // weapon both directly and via SetCurrentWeapon, quirk
    // TERAMATI), copies ped flags only on a mission save
    // but always clears bUsingMobilePhone, re-gives every
    // non-unarmed weapon (streaming its models first, skill
    // level 1 info, model load after each request), then
    // resolves the entry-exit index through the pool
    // (free slot or -1 -> nullptr).
    void Extract(CPed* ped);
};

VALIDATE_SIZE(CPedSaveStructure::WeaponSave, 0x1C);
VALIDATE_OFFSET(CPedSaveStructure::WeaponSave, m_nAmmoInClip, 0x8);
VALIDATE_OFFSET(CPedSaveStructure::WeaponSave, m_nAmmoTotal, 0xC);
VALIDATE_OFFSET(CPedSaveStructure::WeaponSave, m_nField18, 0x18);
VALIDATE_SIZE(CPedSaveStructure, 0x1A4);
VALIDATE_OFFSET(CPedSaveStructure, m_vecPos, 0x0);
VALIDATE_OFFSET(CPedSaveStructure, m_fHeading, 0xC);
VALIDATE_OFFSET(CPedSaveStructure, m_fHealth, 0x10);
VALIDATE_OFFSET(CPedSaveStructure, m_fArmour, 0x14);
VALIDATE_OFFSET(CPedSaveStructure, m_aWeapons, 0x18);
VALIDATE_OFFSET(CPedSaveStructure, m_nCharCreatedBy, 0x184);
VALIDATE_OFFSET(CPedSaveStructure, m_nCurrentWeapon, 0x185);
VALIDATE_OFFSET(CPedSaveStructure, m_nAreaCode, 0x186);
VALIDATE_OFFSET(CPedSaveStructure, m_nLastEntryExitIndex, 0x188);
VALIDATE_OFFSET(CPedSaveStructure, m_nExtraMeleeCombo, 0x18C);
VALIDATE_OFFSET(CPedSaveStructure, m_nExtraMeleeComboFlags, 0x18D);
VALIDATE_OFFSET(CPedSaveStructure, m_nPedFlags, 0x190);
VALIDATE_OFFSET(CPedSaveStructure, m_nField1A0, 0x1A0);
