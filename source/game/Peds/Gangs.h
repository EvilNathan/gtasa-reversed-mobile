#pragma once

#include "../../core/Types.h"
#include "PedType.h" // ePedType

// CGangInfo / CGangs — original decl Peds/Gangs.h:20 (CGangInfo,
// size 0x10) and :43 (CGangs, size 0x1, all-static); bodies in
// Peds/Gangs.cpp plus Save/Load in SaveLoad/savegame_overlay.cpp.
// All 8 ledger rows for CGangs are reimplemented in Gangs.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11); the CGangInfo
// ctor/dtor (its own 4 ledger rows, C1/C2 at 0x594B14 and
// D1/D2 at 0x594B28) are defined there too because the static
// Gang[10] array needs them. Status: reversed, NOT verified on
// device. Claims TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here):
// - Peds/Population.cpp carries a local stand-in `class CGangs`
//   (Gang as char[], ChooseGangPedModel returning int32 instead
//   of the DWARF uint32; mangling is unaffected) and
//   Control/RoadBlocks.cpp, Core/Game.cpp and
//   Core/GenericGameStorage.cpp reach CGangs through asm
//   aliases; including this header next to the Population.cpp
//   stand-in redefines CGangs until it is dropped.
// - eWeaponType is only forward-declared here (full enum in
//   Weapons/Weapon.h, which Gangs.cpp includes); headers that
//   carry their own full eWeaponType copy (Peds/Ped.h) conflict
//   with Weapon.h, not with this header.

enum eWeaponType : int32;

// One gang's loadout. Padding at +0x01..+0x03 is never written
// by the ctor or Initialise (TERAMATI), so it keeps whatever
// the static storage / a loaded savegame put there.
class CGangInfo {
public:
    int8 PedModelOverride;    // 0x00, -1 = no override
    uint8 _pad01[3];          // 0x01 (INFERENSI name)
    eWeaponType FirstWeapon;  // 0x04
    eWeaponType SecondWeapon; // 0x08
    eWeaponType ThirdWeapon;  // 0x0C

    CGangInfo();  // 0x594B14
    ~CGangInfo(); // 0x594B28 (empty)
};

VALIDATE_SIZE(CGangInfo, 0x10);
VALIDATE_OFFSET(CGangInfo, PedModelOverride, 0x0);
VALIDATE_OFFSET(CGangInfo, FirstWeapon, 0x4);
VALIDATE_OFFSET(CGangInfo, SecondWeapon, 0x8);
VALIDATE_OFFSET(CGangInfo, ThirdWeapon, 0xC);

class CGangs {
public:
    // Statics (DWARF Gangs.h:46/:59; addresses TERAMATI).
    // Gang occupies 0xC88744..0xC887E3, immediately followed by
    // GangAttackWithCops at 0xC887E4.
    static CGangInfo Gang[10];        // 0xC88744
    static bool GangAttackWithCops[10]; // 0xC887E4

    // Ledger symbols in address order.
    static bool Save(); // 0x5802DC
    static bool Load(); // 0x580468
    static void SetWillAttackPlayerWithCops(ePedType type,
                                            bool attack); // 0x594AC8
    static bool GetWillAttackPlayerWithCops(ePedType type); // 0x594AE8
    static void Initialise(); // 0x594B2C
    static void SetGangWeapons(int16 gang, int32 first,
                               int32 second, int32 third); // 0x594B88
    static void SetGangPedModelOverride(int16 gang,
                                        int8 model); // 0x594BCC
    static uint32 ChooseGangPedModel(int16 gang);    // 0x594BE0
};

VALIDATE_SIZE(CGangs, 0x1);
