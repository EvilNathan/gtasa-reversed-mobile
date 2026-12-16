#pragma once

#include "../../core/Types.h"
#include "GangWars.h" // CGangWars, CZone, CZoneInfo, CVector (canonical)

// CGangWarsSaveStructure — original declared in Control/gangwars.h:140
// (DWARF, byte_size 0x60), bodies in SaveLoad/savegame_overlay.cpp
// (ledger). Both ledger symbols (Construct 0x576E68, 492 bytes;
// Extract 0x577054, 400 bytes) are reimplemented in
// GangWarsSaveStructure.cpp from the arm64 disassembly of the locked
// target build (libGTASA.so SHA-256 12527bfd...c6af11, verified
// before starting). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (DWARF/disassembly/GOT relocations of the
// locked build) unless marked INFERENSI / BELUM TERBUKTI. DWARF
// Int32/UInt32 are int32/uint32 here (same ABI).
//
// Integration conflicts (do not edit those files from here; dedupe
// when integrating): GangWars.cpp carries an anonymous duplicate of
// this layout (GangWarsSaveBlock) inlined into CGangWars::Save/Load
// and declares CTheZones::ZoneInfoArray/NavigationZoneArray as
// pointers, whereas the disassembly here (and Zones.h) shows them
// as arrays; Zones.h also redefines CZone/CZoneInfo, so it cannot
// be included next to GangWars.h. This header is canonical for the
// save structure and Save/Load should use Construct/Extract.

class CGangWarsSaveStructure {
public:
    bool m_bGangWarsActive;                 // 0x00 (gangwars.h:144)
    // 0x01..0x03 padding (never written by Construct, TERAMATI)
    int32 m_State;                          // 0x04 (gangwars.h:145)
    uint32 m_TimeStarted;                   // 0x08 (gangwars.h:146)
    int32 m_ZoneInfoToFightOver;            // 0x0C (gangwars.h:147)
    int32 m_ZoneToFightOver;                // 0x10 (gangwars.h:148)
    CVector m_CoorsOfPlayerAtStartOfWar;    // 0x14 (gangwars.h:149)
    int32 m_Gang1;                          // 0x20 (gangwars.h:150)
    int32 m_Gang2;                          // 0x24 (gangwars.h:150)
    int32 m_WarFerocity;                    // 0x28 (gangwars.h:151)
    uint32 m_LastTimeInArea;                // 0x2C (gangwars.h:152)
    int32 m_State2;                         // 0x30 (gangwars.h:153)
    float m_TimeTillNextAttack;             // 0x34 (gangwars.h:154)
    CVector m_PointOfAttack;                // 0x38 (gangwars.h:155)
    int32 m_FightTimer;                     // 0x44 (gangwars.h:156)
    int32 m_RadarBlip;                      // 0x48 (gangwars.h:157)
    bool m_bPlayerIsCloseby;                // 0x4C (gangwars.h:158)
    // 0x4D..0x4F padding (never written by Construct)
    float m_TerritoryUnderControlPercentage; // 0x50 (gangwars.h:159)
    float m_Difficulty;                     // 0x54 (gangwars.h:160)
    bool m_CanTriggerGangWarWhenOnAMission; // 0x58 (gangwars.h:161)
    bool m_bTrainingMission;                // 0x59 (gangwars.h:162)
    // 0x5A..0x5B padding (never written by Construct)
    int32 m_ZoneInfoForTraining;            // 0x5C (gangwars.h:163)

    // 0x576E68 (gangwars.h:165). Copies the CGangWars statics into
    // the fields above in declaration order; padding is left as-is.
    // The two zone pointers become indices into
    // CTheZones::ZoneInfoArray / NavigationZoneArray, or -1 when
    // null, when the corresponding total is 0, or when not found
    // within the total (TERAMATI linear search, strides 0x11/0x20).
    void Construct();

    // 0x577054 (gangwars.h:166). Copies the fields back into the
    // CGangWars statics. Quirk TERAMATI: only index -1 becomes a
    // null pointer; every other index (negative or past the end)
    // is turned into &array[index] with no bounds check.
    void Extract();
};

VALIDATE_SIZE(CGangWarsSaveStructure, 0x60);
VALIDATE_OFFSET(CGangWarsSaveStructure, m_bGangWarsActive, 0x00);
VALIDATE_OFFSET(CGangWarsSaveStructure, m_State, 0x04);
VALIDATE_OFFSET(CGangWarsSaveStructure, m_TimeStarted, 0x08);
VALIDATE_OFFSET(CGangWarsSaveStructure, m_ZoneInfoToFightOver, 0x0C);
VALIDATE_OFFSET(CGangWarsSaveStructure, m_ZoneToFightOver, 0x10);
VALIDATE_OFFSET(CGangWarsSaveStructure, m_CoorsOfPlayerAtStartOfWar, 0x14);
VALIDATE_OFFSET(CGangWarsSaveStructure, m_Gang1, 0x20);
VALIDATE_OFFSET(CGangWarsSaveStructure, m_Gang2, 0x24);
VALIDATE_OFFSET(CGangWarsSaveStructure, m_WarFerocity, 0x28);
VALIDATE_OFFSET(CGangWarsSaveStructure, m_LastTimeInArea, 0x2C);
VALIDATE_OFFSET(CGangWarsSaveStructure, m_State2, 0x30);
VALIDATE_OFFSET(CGangWarsSaveStructure, m_TimeTillNextAttack, 0x34);
VALIDATE_OFFSET(CGangWarsSaveStructure, m_PointOfAttack, 0x38);
VALIDATE_OFFSET(CGangWarsSaveStructure, m_FightTimer, 0x44);
VALIDATE_OFFSET(CGangWarsSaveStructure, m_RadarBlip, 0x48);
VALIDATE_OFFSET(CGangWarsSaveStructure, m_bPlayerIsCloseby, 0x4C);
VALIDATE_OFFSET(CGangWarsSaveStructure, m_TerritoryUnderControlPercentage, 0x50);
VALIDATE_OFFSET(CGangWarsSaveStructure, m_Difficulty, 0x54);
VALIDATE_OFFSET(CGangWarsSaveStructure, m_CanTriggerGangWarWhenOnAMission, 0x58);
VALIDATE_OFFSET(CGangWarsSaveStructure, m_bTrainingMission, 0x59);
VALIDATE_OFFSET(CGangWarsSaveStructure, m_ZoneInfoForTraining, 0x5C);
