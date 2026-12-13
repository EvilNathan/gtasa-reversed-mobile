#pragma once

#include "../../core/Types.h"
#include "Vector.h"  // CVector

// CGangWars — Control/gangwars.cpp in the original (DWARF
// gangwars.h:24, byte_size 1, all-static). All 35 ledger symbols
// reimplemented in GangWars.cpp from the arm64 disassembly at
// 0x3CFB38..0x3D3E0C and 0x580FB4..0x581440 (Save/Load) of the
// locked target build (SHA-256 12527bfd...). Status: reversed,
// NOT yet verified on device. Claims are TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Static storage below is owned by this repo for now; each comment
// gives the original address (libGTASA+offset) so it can later be
// bound to the real global.
//
// NOTE (integration/dedupe, coordinator): Radar.cpp, CarCtrl.cpp
// and Population.cpp carry placeholder `class CGangWars`
// declarations (Radar's bGangWarsActive/CanPlayerStartAGangWarHere
// are uint8 there, bool here per DWARF); Pad.cpp/Streaming.cpp/
// Stats.cpp use asm-labelled aliases of GangWarGoingOn /
// TellStreamingWhichGangsAreNeeded / TerritoryUnderControlPercentage
// / GangRatings / GangRatingStrength. CZone/CZoneInfo/CTheZones
// are declared here minimally (Core/zones.h in the original) until
// that class is reversed.

// CZoneInfo — DWARF Core/zones.h, byte_size 0x11 (TERAMATI).
class CZoneInfo {
public:
    uint8 aGangStrengths[10];  // 0x00
    uint8 DealerStrength;      // 0x0A
    uint8 RadarRed;            // 0x0B
    uint8 RadarGreen;          // 0x0C
    uint8 RadarBlue;           // 0x0D
    uint8 RadarAlpha;          // 0x0E
    uint8 ZonePopulationType : 5;  // 0x0F bits 0..4
    uint8 RadarMode : 2;           // 0x0F bits 5..6
    uint8 bNoCops : 1;             // 0x0F bit 7
    uint8 ZonePopulationRace : 4;  // 0x10 bits 0..3
    uint8 m_pad10 : 4;             // 0x10 bits 4..7
};
VALIDATE_SIZE(CZoneInfo, 0x11);
VALIDATE_OFFSET(CZoneInfo, DealerStrength, 0xA);
VALIDATE_OFFSET(CZoneInfo, RadarRed, 0xB);
VALIDATE_OFFSET(CZoneInfo, RadarAlpha, 0xE);

// CZone — DWARF Core/zones.h, byte_size 0x20 (TERAMATI).
class CZone {
public:
    uint64 InfoLabel;       // 0x00
    uint64 TextLabel;       // 0x08
    int16 x1;               // 0x10
    int16 y1;               // 0x12
    int16 z1;               // 0x14
    int16 x2;               // 0x16
    int16 y2;               // 0x18
    int16 z2;               // 0x1A
    uint16 ZoneInfoIndex;   // 0x1C
    uint8 ZoneType;         // 0x1E
    uint8 Level;            // 0x1F
};
VALIDATE_SIZE(CZone, 0x20);
VALIDATE_OFFSET(CZone, x1, 0x10);
VALIDATE_OFFSET(CZone, x2, 0x16);
VALIDATE_OFFSET(CZone, ZoneInfoIndex, 0x1C);

class CGangWars {
public:
    // DWARF gangwars.h:59/61 (TERAMATI values).
    enum {
        GW_INACTIVE = 0,
        GW_CLEARINGSTREETS = 1,
        GW_WAVE1 = 2,
        GW_WAIT_FOR_WAVE2 = 3,
        GW_WAVE2 = 4,
        GW_WAIT_FOR_WAVE3 = 5,
        GW_WAVE3 = 6,
    };
    enum {
        GW2_INACTIVE = 0,
        GW2_WAITINGFORPLAYER = 1,
        GW2_FIGHT = 2,
    };

    static bool bGangWarsActive;              // 0x982508
    static bool bTrainingMission;             // 0x982509
    static int32 ZoneInfoForTraining;         // 0x85F838 (.data)
    static int32 State;                       // 0x982548
    static uint32 TimeStarted;                // 0x98254C
    static float Provocation;                 // 0x982550
    static CZoneInfo* pZoneInfoToFightOver;   // 0x982510
    static CZone* pZoneToFightOver;           // 0x982518
    static CVector CoorsOfPlayerAtStartOfWar; // 0x982554
    static int32 Gang1;                       // 0x982520
    static int32 Gang2;                       // 0x982568
    static int32 WarFerocity;                 // 0x982560
    static uint32 LastTimeInArea;             // 0x982564
    static int32 State2;                      // 0x98256C
    static float TimeTillNextAttack;          // 0x982570
    static CVector PointOfAttack;             // 0x982574
    static int32 FightTimer;                  // 0x982580
    static int32 RadarBlip;                   // 0x982584
    static bool bPlayerIsCloseby;             // 0x982524
    static bool bCanTriggerGangWarWhenOnAMission;  // 0x982525
    static float TerritoryUnderControlPercentage;  // 0x9825A0
    static float Difficulty;                  // 0x982528
    static int32 NumSpecificZones;            // 0x98252C
    static int32 aSpecificZones[6];           // 0x982530
    static int32 GangRatings[3];              // 0x982588
    static int32 GangRatingStrength[3];       // 0x982594
    static bool bIsPlayerOnAMission;          // 0x9825A4

    static void CheerVictory();                    // 0x3D0DA8
    static void InitAtStartOfGame();               // 0x3CFB38
    static void StartOffensiveGangWar();           // 0x3CFB84
    static void StartDefensiveGangWar();           // 0x3D056C
    static void DoStuffWhenPlayerVictorious();     // 0x3D09B4
    static void Update();                          // 0x3D0FA0
    static void AddKillToProvocation(int32 pedType);  // 0x3D3984
    static bool DontCreateCivilians();             // 0x3D3A50
    static void EndGangWar(bool arg);              // 0x3D1DBC
    static void ClearTheStreets();                 // 0x3D0294
    static void TellGangMembersTo(int32 command);  // 0x3D0348
    static bool PedStreamedInForThisGang(int32 gang);  // 0x3D3A68
    static bool PickStreamedInPedForThisGang(int32 gang, int32* model);  // 0x3D3AEC
    static bool CreateAttackWave(int32 ferocity, int32 wave);  // 0x3D212C
    static bool CreateDefendingGroup(int32 arg);   // 0x3D3078
    static bool AttackWaveOvercome();              // 0x3D2E2C
    static int32 ReleasePedsInAttackWave(bool clearBlips, bool wander);  // 0x3D0B20
    static void ReleaseCarsInAttackWave();         // 0x3D0D1C
    static void SetGangWarsActive(bool active);    // 0x3D3B98
    static void SwitchGangWarsActive();            // 0x3D3C38
    static bool GangWarGoingOn();                  // 0x3D3CC8
    static bool GangWarFightingGoingOn();          // 0x3D3CF0
    static bool MakePlayerGainInfluenceInZone(float amount);  // 0x3D2F84
    static void MakeEnemyGainInfluenceInZone(int32 gang, int32 amount);  // 0x3D386C
    static void StrengthenPlayerInfluenceInZone(int32 amount);  // 0x3D38F8
    static bool DoesPlayerControlThisZone(CZoneInfo* info);  // 0x3D3D20
    static bool PickZoneToAttack();                // 0x3D0770
    static void TellStreamingWhichGangsAreNeeded(int32* gangs);  // 0x3D3D4C
    static uint32 CalculateTimeTillNextAttack();   // 0x3D096C
    // Declared in DWARF gangwars.h:123 but no symbol in the target
    // (inlined everywhere, TERAMATI symtab); body is INFERENSI.
    static float GetTerritoryUnderControlPercentage() {
        return TerritoryUnderControlPercentage;
    }
    static void UpdateTerritoryUnderControlPercentage();  // 0x3D1F78
    static bool CanPlayerStartAGangWarHere(CZoneInfo* info);  // 0x3D01E8
    static void ClearSpecificZonesToTriggerGangWar();  // 0x3D3DD0
    static void SetSpecificZoneToTriggerGangWar(int32 zone);  // 0x3D3DE4
    static bool Save();  // 0x580FB4
    static bool Load();  // 0x581298
};
VALIDATE_SIZE(CGangWars, 0x1);
