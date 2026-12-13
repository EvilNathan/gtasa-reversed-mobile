#pragma once

#include "../../core/Types.h"

// CCheat — Control/cheat.cpp in the original (DWARF cheat.h:20,
// byte_size 1, all-static). All 97 ledger symbols reimplemented in
// Cheat.cpp from the arm64 disassembly at 0x3C1248..0x3C54F4 of the
// locked target build (SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device.
//
// Static storage below is owned by this repo for now; each comment
// gives the original address (libGTASA+offset) so it can later be
// bound to the real global. Types/sizes/enum values are DWARF
// (TERAMATI). bool8 in DWARF is uint8 here (same ABI/mangling).
//
// NOTE (integration/dedupe, coordinator): Clock.h and Physical.h
// still carry placeholder `class CCheat { static uint8
// m_aCheatsActive[...]; }` declarations and Clock.cpp defines that
// storage; including either next to this header is a redefinition
// until the placeholders are removed. Stats.cpp/Streaming.cpp use
// asm-labelled aliases of m_aCheatsActive/m_bHasPlayerCheated;
// VehicleModelInfo.cpp's alias `_ZN6CCheat14m_aCheatsActiveE` has
// the wrong length prefix (real mangling is 15, TERAMATI symtab).

class CVehicle;

class CCheat {
public:
    // DWARF cheat.h:24, values 0..111 TERAMATI.
    enum eCheat {
        WEAPON1_CHEAT = 0,
        WEAPON2_CHEAT = 1,
        WEAPON3_CHEAT = 2,
        WEAPON4_CHEAT = 3,
        TIMETRAVEL_CHEAT = 4,
        SCRIPTBYPASS_CHEAT = 5,
        SHOWMAPPINGS_CHEAT = 6,
        INVINCIBILITY_CHEAT = 7,
        SHOWTAPTOTARGET_CHEAT = 8,
        SHOWTARGETING_CHEAT = 9,
        MONEYARMOURHEALTH_CHEAT = 10,
        WANTEDLEVELUP_CHEAT = 11,
        WANTEDLEVELDOWN_CHEAT = 12,
        SUNNYWEATHER_CHEAT = 13,
        EXTRASUNNYWEATHER_CHEAT = 14,
        CLOUDYWEATHER_CHEAT = 15,
        RAINYWEATHER_CHEAT = 16,
        FOGGYWEATHER_CHEAT = 17,
        FASTWEATHER_CHEAT = 18,
        FASTTIME_CHEAT = 19,
        SLOWTIME_CHEAT = 20,
        MAYHEM_CHEAT = 21,
        EVERYBODYATTACKSPLAYER_CHEAT = 22,
        WEAPONSFORALL_CHEAT = 23,
        TANK_CHEAT = 24,
        STOCKCAR_CHEAT = 25,
        STOCKCAR2_CHEAT = 26,
        STOCKCAR3_CHEAT = 27,
        STOCKCAR4_CHEAT = 28,
        HEARSE_CHEAT = 29,
        LOVEFIST_CHEAT = 30,
        TRASHMASTER_CHEAT = 31,
        GOLFCART_CHEAT = 32,
        BLOWUPCARS_CHEAT = 33,
        ONLYRENDERWHEELS_CHEAT = 34,
        STRONGGRIP_CHEAT = 35,
        SUICIDE_CHEAT = 36,
        TRAFFICLIGHTS_CHEAT = 37,
        MADDRIVERS_CHEAT = 38,
        PINKCARS_CHEAT = 39,
        BLACKCARS_CHEAT = 40,
        BACKTOTHEFUTURE_CHEAT = 41,
        FLYINGFISH_CHEAT = 42,
        FAT_CHEAT = 43,
        MUSCLE_CHEAT = 44,
        THE_GAMBLER_CHEAT = 45,
        SKINNY_CHEAT = 46,
        ELVISLIVES_CHEAT = 47,
        VILLAGEPEOPLE_CHEAT = 48,
        BEACHPARTY_CHEAT = 49,
        GANGS_CHEAT = 50,
        GANGLAND_CHEAT = 51,
        NINJA_CHEAT = 52,
        LOVECONQUERSALL_CHEAT = 53,
        ALLCARSARESHIT_CHEAT = 54,
        ALLCARSAREGREAT_CHEAT = 55,
        FLYINGCARS_CHEAT = 56,
        CJPHONEHOME_CHEAT = 57,
        FLYBOY_CHEAT = 58,
        VORTEX_CHEAT = 59,
        VEHICLEOFDEATH_CHEAT = 60,
        NITRO_CHEAT = 61,
        SUPERPOWERCAR_CHEAT = 62,
        MIDNIGHT_CHEAT = 63,
        DUSK_CHEAT = 64,
        STORM_CHEAT = 65,
        SANDSTORM_CHEAT = 66,
        PREDATOR_CHEAT = 67,
        HIGHJUMP_CHEAT = 68,
        BULLETPROOF_CHEAT = 69,
        SCUBA_CHEAT = 70,
        PARACHUTE_CHEAT = 71,
        JETPACK_CHEAT = 72,
        NOTWANTED_CHEAT = 73,
        WANTED_CHEAT = 74,
        SUPERPUNCH_CHEAT = 75,
        NOFOOD_CHEAT = 76,
        RIOT_CHEAT = 77,
        FUNHOUSE_CHEAT = 78,
        ADRENALINE_CHEAT = 79,
        AMMO_CHEAT = 80,
        DRIVEBY_CHEAT = 81,
        WASTELAND_CHEAT = 82,
        COUNTRYSIDEINVASION_CHEAT = 83,
        RECRUITME_CHEAT = 84,
        RECRUITME_AK47_CHEAT = 85,
        RECRUITME_ROCKET_CHEAT = 86,
        RESPECT_CHEAT = 87,
        SEXAPPEAL_CHEAT = 88,
        STAMINA_CHEAT = 89,
        WEAPONSKILLS_CHEAT = 90,
        VEHICLESKILLS_CHEAT = 91,
        APACHE_CHEAT = 92,
        QUAD_CHEAT = 93,
        TANKER_CHEAT = 94,
        DOZER_CHEAT = 95,
        STUNTPLANE_CHEAT = 96,
        MONSTERTRUCK_CHEAT = 97,
        PIMP_CHEAT = 98,
        TAXINITRO_CHEAT = 99,
        SLOT_MELEE = 100,
        SLOT_HANDGUN = 101,
        SLOT_SMG = 102,
        SLOT_SHOTGUN = 103,
        SLOT_ASSAULT_RIFLES = 104,
        SLOT_LONG_RIFLES = 105,
        SLOT_THROWN = 106,
        SLOT_HEAVY_ARTILLERY = 107,
        SLOT_EQUIPMENT = 108,
        SLOT_OTHER = 109,
        XBOX_HELPER = 110,
        NUM_CHEATS = 111,
    };

    using CheatFunction = void (*)();

    static uint8 m_bHasPlayerCheated;        // 0x97694F (bool8)
    static int32 m_nLastScriptBypasstime;    // 0x976950 (DWARF int)
    static bool m_bShowMappings;             // 0x976972
    static const char* CheatLabel[NUM_CHEATS];  // 0x85EC00 (.data)

    // Ledger symbols; address of each in Cheat.cpp. Return types
    // are DWARF (TERAMATI), including the odd char/uint32/eCheat/
    // bool ones, which do not affect mangling.
    static void DoCheats();
    static void ResetCheats();
    static char AddToCheatString(char c);
    static void HealthCheat();
    static CVehicle* VehicleCheat(int32 model);
    static void WeaponCheat1();
    static void WeaponCheat2();
    static void WeaponCheat3();
    static void WeaponCheat4();
    static void TimeTravelCheat();
    static void ScriptBypassCheat();
    static void ShowMappingsCheat();
    static void TogglePlayerInvincibility();
    static void ToggleShowTapToTarget();
    static void ToggleShowTargeting();
    static void MoneyArmourHealthCheat();
    static void WantedLevelUpCheat();
    static void WantedLevelDownCheat();
    static void SunnyWeatherCheat();
    static void ExtraSunnyWeatherCheat();
    static void CloudyWeatherCheat();
    static void RainyWeatherCheat();
    static void FoggyWeatherCheat();
    static void FastTimeCheat();
    static void SlowTimeCheat();
    static void MayhemCheat();
    static void EverybodyAttacksPlayerCheat();
    static void TankCheat();
    static void StockCarCheat();
    static void StockCar2Cheat();
    static void StockCar3Cheat();
    static void StockCar4Cheat();
    static void HearseCheat();
    static void LovefistCheat();
    static void TrashmasterCheat();
    static void GolfcartCheat();
    static void BlowUpCarsCheat();
    static void PinkCarsCheat();
    static void BlackCarsCheat();
    static void SuicideCheat();
    static void FatCheat();
    static void MuscleCheat();
    static void TheGamblerCheat();
    static void SkinnyCheat();
    static void ElvisLivesCheat();
    static void VillagePeopleCheat();
    static void BeachPartyCheat();
    static void GangsCheat();
    static void GangLandCheat();
    static void NinjaCheat();
    static void LoveConquersAllCheat();
    static void AllCarsAreShitCheat();
    static void AllCarsAreGreatCheat();
    static void FlyboyCheat();
    static void VortexCheat();
    static void MidnightCheat();
    static void DuskCheat();
    static void StormCheat();
    static void SandstormCheat();
    static void PredatorCheat();
    static void ParachuteCheat();
    static void JetpackCheat();
    static void NotWantedCheat();
    static void WantedCheat();
    static void RiotCheat();
    static void FunhouseCheat();
    static void AdrenalineCheat();
    static void DrivebyCheat();
    static void CountrysideInvasionCheat();
    static void StaminaCheat();
    static void WeaponSkillsCheat();
    static void VehicleSkillsCheat();
    static void ApacheCheat();
    static void QuadCheat();
    static void TankerCheat();
    static void DozerCheat();
    static void StuntPlaneCheat();
    static void MonsterTruckCheat();
    static void WeaponSlotCheat();
    static void xboxHelperCheat();
    static int32 FindCheatIndex(const char* label);
    static eCheat ClearVehiclePopulationCheats(eCheat keep);
    static void HandleGameCheats();
    static void HandleCarCheat();
    static bool HandleMissionJump(bool open, int32 page);
    static bool HandleCheatMenu(bool open);
    static void ProcessWeaponSlotCheats();
    static void ProcessDebugCarCheats();
    static void ProcessDebugMissionSkip();
    static bool ProcessCheats();
    static void ProcessCheatMenu();
    static void ClearMissionSkip();
    static void ClearGameCheatsList();
    static void ProcessAllCheats();
    static void HandleAllCheats();
    static void StartPause();
    static void EndPause();

    // Declared in DWARF but no symbol in the locked build (inlined
    // or dead in the original); bodies BELUM TERBUKTI, declared
    // only so callers have the original signatures.
    static uint32 ActivateCheat(uint32 cheat);
    static uint8 IsCheatActive(uint32 cheat);
    static uint32 ClearCheat(uint32 cheat);
    static uint8 IsPopulationCheatActive();
    static uint8 IsRecruitCheatActive();
    static void ShowChaseStatCheat();
    static void FixCarCheat();
    static void GenerateCheatHashKeys();
    static void DoDebugCheats();

public: // protected in the original; public here per repo convention
    static uint8 m_aCheatsActive[NUM_CHEATS];       // 0x9768E0 (bool8)
    static char m_CheatString[30];                  // 0x976954
    static uint32 m_aCheatHashKeys[NUM_CHEATS];     // 0x85F2F0 (.data)
    static CheatFunction m_aCheatFunctions[NUM_CHEATS];  // 0x85EF78
    static const char* m_aCheatStrings[NUM_CHEATS];     // 0x85F4B0
};

VALIDATE_SIZE(CCheat, 0x1);
