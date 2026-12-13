#pragma once

#include "../../core/Types.h"

// CStats — Core/Stats.cpp in the original (DWARF Stats.h:703,
// byte_size 1, all-static; Save/Load in SaveLoad/savegame_overlay.cpp).
// All 53 ledger symbols reimplemented in Stats.cpp from the arm64
// disassembly at 0x4FA6E4..0x4FFD6C and 0x580720..0x580934 (locked
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on device.
//
// Static storage below is owned by this repo for now; each comment
// gives the original address (libGTASA+offset) so it can later be
// bound to the real global. Types/sizes are DWARF (TERAMATI).
//
// NOTE (integration): Clock.h and Physical.h still carry placeholder
// `class CStats { static void IncrementStat(...); }` declarations;
// including either next to this header is a redefinition until the
// coordinator removes those placeholders.

using bool8 = uint8; // DWARF typedef of unsigned char
using GxtChar = uint16;

class CBmx;
class CBike;
class CVehicle;

// DWARF StatsDisplayList.h; size 6 TERAMATI from the .data lists
// (StatsPlayerList 0x8863F0[25] .. StatsMiscList 0x886942[13], each
// terminated by stat 0xFF9D). Member names INFERENSI from use in
// ConstructStatLine: +2 display type, +3 show-even-if-zero,
// +4 has-bar-chart/special handling, +5 unused (always 0 in data).
struct sStatStruct {
    uint16 stat;        // 0x00
    uint8 type;         // 0x02
    uint8 showAlways;   // 0x03 (INFERENSI name)
    uint8 barChart;     // 0x04 (INFERENSI name)
    uint8 pad;          // 0x05
};

VALIDATE_SIZE(sStatStruct, 0x6);
VALIDATE_OFFSET(sStatStruct, type, 0x2);
VALIDATE_OFFSET(sStatStruct, barChart, 0x4);

// DWARF sStatMessageStruct, byte_size 0x10 (TERAMATI).
struct sStatMessageStruct {
    uint16 stat_num;    // 0x00
    bool8 processed;    // 0x02
    uint8 condition;    // 0x03 (0 = lessthan, 1 = morethan; TERAMATI)
    float value;        // 0x04
    char TextLabel[8];  // 0x08
};

VALIDATE_SIZE(sStatMessageStruct, 0x10);
VALIDATE_OFFSET(sStatMessageStruct, processed, 0x2);
VALIDATE_OFFSET(sStatMessageStruct, value, 0x4);
VALIDATE_OFFSET(sStatMessageStruct, TextLabel, 0x8);

// DWARF eStatModAbilities (values 0..8 TERAMATI from DWARF; names
// for 9..15 not recovered from the DWARF slice, behaviour in
// GetFatAndMuscleModifier noted in Stats.cpp — BELUM TERBUKTI).
enum eStatModAbilities {
    STAT_MODIFIER_CLIMB_HEIGHT = 0,
    STAT_MODIFIER_CLIMB_SPEED = 1,
    STAT_MODIFIER_JUMP_SPEED = 2,
    STAT_MODIFIER_FIGHT_SPEED = 3,
    STAT_MODIFIER_FIGHT_DAMAGE = 4,
    STAT_MODIFIER_BMX_SPRINT_SPEED = 5,
    STAT_MODIFIER_BMX_BUNNYHOP = 6,
    STAT_MODIFIER_SPRINT_ENERGY = 7,
    STAT_MODIFIER_BREATH_UNDERWATER = 8,
    STAT_MODIFIER_9 = 9,
    STAT_MODIFIER_10 = 10,
    STAT_MODIFIER_11 = 11,
    STAT_MODIFIER_12 = 12,
    STAT_MODIFIER_13 = 13,
    STAT_MODIFIER_14 = 14,
    STAT_MODIFIER_15 = 15,
};

class CStats {
public:
    static sStatMessageStruct StatMessage[128];   // 0xBD6318
    static uint32 TotalNumStatMessages;           // 0xBD6B18
    static bool usingSexCheat;                    // 0xBD6B1C
    static bool usingRespectCheat;                // 0xBD6B1D
    static uint32 DebugStatValue;                 // 0xBD5858
    static float StatTypesFloat[82];              // 0xBD585C (stats 0..81)
    static int32 StatTypesInt[223];               // 0xBD59A4 (stats 120..342)
    static float StatReactionValue[59];           // 0xBD5D20
    static uint32 PedsKilledOfThisType[32];       // 0xBD5E10
    static int32 FavoriteRadioStationList[14];    // 0xBD5E90
    static int32 TimesMissionAttempted[100];      // 0xBD5EC8
    static int32 FavouriteVehicle[100];           // 0xBD6058
    static int32 FavouriteWeapon[57];             // 0xBD61E8
    static float MoneySpent[4];                   // 0xBD62CC
    static float MoneyLost[4];                    // 0xBD62DC
    static float BiggestWin[4];                   // 0xBD62EC
    static float BiggestLoss[4];                  // 0xBD62FC
    static bool bShowRespectStat;                 // 0xBD630C
    static bool bShowSexAppealStat;               // 0xBD630D
    static bool8 bShowUpdateStats;                // 0x886990 (.data, init 1)
    static bool8 ShowChaseStatOnScreen;           // 0xBD630E
    static char LastMissionPassedName[8];         // 0xBD630F
    static uint32 m_SprintStaminaCounter;         // 0xBD6B20
    static uint32 m_CycleStaminaCounter;          // 0xBD6B24
    static uint32 m_CycleSkillCounter;            // 0xBD6B28
    static uint32 m_SwimStaminaCounter;           // 0xBD6B2C
    static uint32 m_SwimUnderWaterCounter;        // 0xBD6B30
    static uint32 m_DrivingCounter;               // 0xBD6B34
    static uint32 m_FlyingCounter;                // 0xBD6B38
    static uint32 m_BoatCounter;                  // 0xBD6B3C
    static uint32 m_BikeCounter;                  // 0xBD6B40
    static uint32 m_FatCounter;                   // 0xBD6B44
    static uint32 m_RunningCounter;               // 0xBD6B48
    static uint32 m_WeaponCounter;                // 0xBD6B4C
    static uint32 m_DeathCounter;                 // 0xBD6B50
    static uint32 m_MaxHealthCounter;             // 0xBD6B54
    static uint32 m_AddToHealthCounter;           // 0xBD6B58
    static int32 m_LastWeaponTypeFired;           // 0xBD6B5C
    static uint16 m_ThisStatIsABarChart;          // 0xBD5E0C

    static void Init();                                        // 0x4FA6E4
    static void CheckForStatsMessage(bool justReset);          // 0x4FA85C
    static void SetStatValue(uint16 stat, float value);        // 0x4FAA40
    static bool8 PopulateFavoriteRadioStationList();           // 0x4FAA80
    static void LoadActionReactionStats();                     // 0x4FAB1C
    static void LoadStatUpdateConditions();                    // 0x4FABF0
    static char* GetStatID(uint16 stat);                       // 0x4FAD68
    static bool8 GetStatType(uint16 stat);                     // 0x4FADAC
    static float GetStatValue(uint16 stat);                    // 0x4FADBC
    static void ModifyStat(uint16 stat, float value);          // 0x4FADF4
    static void IncrementStat(uint16 stat, float value);       // 0x4FAED0
    static void DecrementStat(uint16 stat, float value);       // 0x4FB248
    static bool8 IsStatCapped(uint16 stat);                    // 0x4FB30C
    static void UpdateStatsAddToHealth(uint32 amount);         // 0x4FB340
    static void ProcessReactionStatsOnIncrement(uint8 stat);   // 0x4FB404
    static void ProcessReactionStatsOnDecrement(uint8 stat);   // 0x4FB4A8
    static void SetNewRecordStat(uint16 stat, float value);    // 0x4FB4F0
    static uint8 GetTimesMissionAttempted(uint8 mission);      // 0x4FB548
    static void RegisterMissionAttempted(uint8 mission);       // 0x4FB55C
    static void RegisterMissionPassed(uint8 mission);          // 0x4FB580
    static void RegisterFastestTime(int32 stat, int32 time);   // 0x4FB598
    static void RegisterBestPosition(int32 stat, int32 pos);   // 0x4FB66C
    static float GetFavoriteRadioStationList(int32 station);   // 0x4FB740
    static int32* GetFullFavoriteRadioStationList();           // 0x4FB748
    static int32 FindMostFavoriteRadioStation();               // 0x4FB754
    static int32 FindLeastFavoriteRadioStation();              // 0x4FB828
    static GxtChar* FindCriminalRatingString();                // 0x4FB8E8
    static int32 FindCriminalRatingNumber();                   // 0x4FBE34
    static float GetPercentageProgress();                      // 0x4FBF94
    static int32 ConstructStatLine(int32 line, uint8 category);// 0x4FBFD0
    static bool8 SafeToShowThisStat(uint8 stat);               // 0x4FDB20
    static void BuildStatLine(char* label, void* value1, int32 type,
                              void* value2, int32 time);      // 0x4FDB7C
    static int32 ConvertToMins(int32 seconds);                 // 0x4FDF18
    static int32 ConvertToSecs(int32 seconds);                 // 0x4FDF58
    static bool8 CheckForThreshold(float* oldValue, float newValue); // 0x4FDF98
    static void DisplayScriptStatUpdateMessage(uint8 type, uint32 stat,
                                               float value);   // 0x4FDFD8
    static int32 FindMaxNumberOfGroupMembers();                // 0x4FE268
    static void UpdateRespectStat(uint8 reset);                 // 0x4FE304
    static void UpdateSexAppealStat();                         // 0x4FE610
    static void UpdateFatAndMuscleStats(uint32 amount);        // 0x4FE7DC
    static void UpdateStatsWhenSprinting();                    // 0x4FEA88
    static void UpdateStatsWhenRunning();                      // 0x4FEBBC
    static void UpdateStatsWhenCycling(bool sprinting, CBmx* bmx); // 0x4FECF0
    static void UpdateStatsWhenSwimming(bool underwater, bool sprinting); // 0x4FEFA8
    static void UpdateStatsWhenDriving(CVehicle* vehicle);     // 0x4FF1F8
    static void UpdateStatsWhenFlying(CVehicle* vehicle);      // 0x4FF35C
    static void UpdateStatsWhenOnMotorBike(CBike* bike);       // 0x4FF4C4
    static void UpdateStatsWhenWeaponHit(int32 weaponType);    // 0x4FF62C
    static void UpdateStatsWhenFighting();                     // 0x4FF73C
    static void UpdateStatsOnRespawn();                        // 0x4FF750
    static float GetFatAndMuscleModifier(eStatModAbilities ability); // 0x4FF82C
    static bool Save();                                        // 0x580720
    static bool Load();                                        // 0x580890
};

VALIDATE_SIZE(CStats, 0x1);
