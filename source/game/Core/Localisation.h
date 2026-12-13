#pragma once

#include "../../core/Types.h"

// CLocalisation — Core/localisation.cpp in the original (DWARF
// Core/localisation.h:15, byte_size 0x01: no instance members, no
// vtable, everything static). All 18 ledger symbols reimplemented in
// Localisation.cpp from the arm64 disassembly at 0x4D7784..0x4D7954
// (locked SHA-256 12527bfd...). Status: reversed, NOT verified.
//
// Layout/signatures are DWARF of the locked build (TERAMATI):
// the three flags are public static bool8 (localisation.h:39-41),
// setters return void, getters return bool8. Their .bss addresses:
// frenchGame 0xBC2760, germanGame 0xBC2761, nastyGame 0xBC2762.

using bool8 = uint8; // DWARF typedef of unsigned char

class CLocalisation {
public:
    static void Initialise();    // 0x4D7784
    static void SetNormalGame(); // 0x4D77B0
    static void SetGermanGame(); // 0x4D7808
    static void SetFrenchGame(); // 0x4D77DC

    static bool8 GermanGame();       // 0x4D7834
    static bool8 FrenchGame();       // 0x4D784C
    static bool8 Metric();           // 0x4D7864
    static bool8 Blood();            // 0x4D787C
    static bool8 Porn();             // 0x4D7884
    static bool8 ScreamsFromKills(); // 0x4D788C
    static bool8 Prostitutes();      // 0x4D78A4
    static bool8 KickingWhenDown();  // 0x4D78AC
    static bool8 ShootLimbs();       // 0x4D78C4
    static bool8 KnockDownPeds();    // 0x4D78DC
    static bool8 KillFrenzy();       // 0x4D78F4
    static bool8 StealFromDeadPed(); // 0x4D790C
    static bool8 PedsOnFire();       // 0x4D793C
    static bool8 KillPeds();         // 0x4D7924

    static bool8 frenchGame; // 0xBC2760
    static bool8 germanGame; // 0xBC2761
    static bool8 nastyGame;  // 0xBC2762
};
// Empty class: size 1 per DWARF; no instance member exists, so no
// VALIDATE_OFFSET applies.
VALIDATE_SIZE(CLocalisation, 0x1);
