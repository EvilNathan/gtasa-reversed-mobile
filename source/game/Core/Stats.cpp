#include "Stats.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// CStats implementation reversed from the locked arm64 libGTASA.so
// (SHA-256 12527bfd...), disassembly 0x4FA6E4..0x4FFD6C, 0x580720..
// 0x580934. Status: reversed, NOT yet verified on device.
//
// Conventions (TERAMATI everywhere, no bounds checks anywhere):
//  - stat <= 81: StatTypesFloat[stat]; stat > 81:
//    StatTypesInt[stat - 120] (so 82..119 read before the array).
//  - Many originals inline GetStatValue/SetStatValue+
//    CheckForStatsMessage(false); calling the public functions is
//    behaviour-identical, including the double Check where the
//    original checks inside a reaction and again at the end.

namespace statsext {

// ---- External globals/functions (not yet reversed) ----
// Minimal declarations bound to the original mangled names; the
// address in each comment is the original (libGTASA+offset).

extern uint32 g_TimerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE"); // 0xBDC558
extern float g_TimerStep asm("_ZN6CTimer12ms_fTimeStepE");          // 0xBDC580
extern char g_AudioEngine[] asm("AudioEngine");                     // 0xBB65F8
extern char g_TheText[] asm("TheText");                             // 0xCA0888
extern char g_Players[] asm("_ZN6CWorld7PlayersE");                 // 0xBDC738, stride 0x1D8
extern uint8 g_PlayerInFocus asm("_ZN6CWorld13PlayerInFocusE");     // 0xBDCAE8
extern uint8 g_CheatsActive[] asm("_ZN6CCheat15m_aCheatsActiveE");  // 0x9768E0
extern bool g_HasPlayerCheated asm("_ZN6CCheat19m_bHasPlayerCheatedE"); // 0x97694F
extern bool8 g_LoadingActive asm("_ZN14CLoadingScreen9m_bActiveE"); // 0xC20ED8
extern float g_TerritoryPct asm("_ZN9CGangWars31TerritoryUnderControlPercentageE"); // 0x9825A0
extern int32 g_GangRatings[] asm("_ZN9CGangWars11GangRatingsE");    // 0x982588
extern int32 g_GangRatingStrength[] asm("_ZN9CGangWars18GangRatingStrengthE"); // 0x982594
extern int32 g_NumTagged asm("_ZN11CTagManager13ms_numTaggedE");    // 0xA06234
extern int32 g_NumTags asm("_ZN11CTagManager11ms_numTagsE");        // 0xA06230
extern int32 g_NumStuntJumps asm("_ZN17CStuntJumpManager11m_iNumJumpsE"); // 0xA058C4
extern void* g_ModelInfoPtrs[] asm("_ZN10CModelInfo16ms_modelInfoPtrsE"); // 0xB666E0
extern char gString[] asm("gString");                               // 0xBC0CE8
extern char gString2[] asm("gString2");                             // 0xBC0E48
extern GxtChar gGxtString[] asm("gGxtString");                      // 0xCA1338
extern GxtChar gGxtString2[] asm("gGxtString2");                    // 0xCA1784

int32* AudioListenTimes(void*) asm("_ZN12CAudioEngine26GetRadioStationListenTimesEv"); // 0x3D7CB0
void AudioStationNameKey(void*, int8, char*) asm("_ZN12CAudioEngine22GetRadioStationNameKeyEaPc"); // 0x3D7A74
GxtChar* TextGet(void*, const char*) asm("_ZN5CText3GetEPKc");      // 0x47F4D0
void HudSetHelpMessage(const char*, GxtChar*, bool, bool, bool, uint32)
    asm("_ZN4CHud14SetHelpMessageEPKcPtbbbj");                      // 0x426DF0
void HudSetHelpMessageStatUpdate(uint8, uint16, float, float)
    asm("_ZN4CHud24SetHelpMessageStatUpdateEhtff");                 // 0x4286CC
void FileMgrSetDir(const char*) asm("_ZN8CFileMgr6SetDirEPKc");     // 0x3F5F88
uint64 FileMgrOpenFile(const char*, const char*) asm("_ZN8CFileMgr8OpenFileEPKcS1_"); // 0x3F61D0
void FileMgrCloseFile(uint64) asm("_ZN8CFileMgr9CloseFileEy");      // 0x3F61B0
char* FileLoaderLoadLine(uint64) asm("_ZN11CFileLoader8LoadLineEy"); // 0x3F6C14
bool8 GermanGame() asm("_ZN13CLocalisation10GermanGameEv");         // 0x45BC28
bool8 Metric() asm("_ZN13CLocalisation6MetricEv");                  // 0x45BC14
int32 TagPercentage() asm("_ZN11CTagManager19GetPercentageTaggedEv"); // 0x484E70
void* FindPlayerPed(int32) asm("_Z13FindPlayerPedi");               // 0x3F9E30
void* FindPlayerVehicle(int32, bool) asm("_Z17FindPlayerVehicleib"); // 0x3F9EE4
struct Vec3 { float x, y, z; };
Vec3 FindPlayerCoors(int32) asm("_Z15FindPlayerCoorsi");            // 0x3F9F50
int8 PedGetWeaponSkill(void*, int32) asm("_ZN4CPed14GetWeaponSkillE11eWeaponType"); // 0x4E2EB4
void EntityRegisterReference(void*, void**) asm("_ZN7CEntity17RegisterReferenceEPPS_"); // 0x40C1F8
void AsciiToGxt(const char*, GxtChar*) asm("_Z14AsciiToGxtCharPKcPt"); // 0x47F3C8
void GxtStrcpy(GxtChar*, const GxtChar*) asm("_Z12GxtCharStrcpyPtPKt"); // 0x47F350
char* GxtToAscii(GxtChar*, uint16) asm("_Z14GxtCharToAsciiPtt");    // 0x47F3A8
void FontFilterTokens(GxtChar*) asm("_ZN5CFont26FilterOutTokensFromStringEPt"); // 0x3FC3AC
int32 WeaponSkillStatIndex(int32) asm("_ZN11CWeaponInfo17GetSkillStatIndexE11eWeaponType"); // 0x4C2DCC
bool8 CoopGameGoingOn() asm("_ZN10CGameLogic17IsCoopGameGoingOnEv"); // 0x3CE920
void SaveToWorkBuffer(void*, int32) asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi"); // 0x56E8F0
void LoadFromWorkBuffer(void*, int32) asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi"); // 0x56E9C0

} // namespace statsext
using namespace statsext;

namespace {

template <typename T>
T& At(void* base, uint32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

float& StatFloat(uint16 stat) { return CStats::StatTypesFloat[stat]; }
int32& StatInt(uint16 stat) { return CStats::StatTypesInt[stat - 120]; }

void* PlayerInfo() { return g_Players + g_PlayerInFocus * 0x1D8; }

// Finish a rendered stat line (the shared tail at 0x4FD6E8/0x4FD790):
// label text into gGxtString (tokens filtered), ASCII value into
// gGxtString2.
void FinishLine(const char* label) {
    GxtStrcpy(gGxtString, TextGet(g_TheText, label));
    FontFilterTokens(gGxtString);
    AsciiToGxt(gString2, gGxtString2);
}

// Counter increment shared by the UpdateStatsWhen* family:
// (uint32)(CTimer::ms_fTimeStep / 50.0f * 1000.0f) (TERAMATI).
uint32 TimeIncrement() {
    return static_cast<uint32>(g_TimerStep / 50.0f * 1000.0f);
}

} // namespace

sStatMessageStruct CStats::StatMessage[128];
uint32 CStats::TotalNumStatMessages;
bool CStats::usingSexCheat;
bool CStats::usingRespectCheat;
uint32 CStats::DebugStatValue;
float CStats::StatTypesFloat[82];
int32 CStats::StatTypesInt[223];
float CStats::StatReactionValue[59];
uint32 CStats::PedsKilledOfThisType[32];
int32 CStats::FavoriteRadioStationList[14];
int32 CStats::TimesMissionAttempted[100];
int32 CStats::FavouriteVehicle[100];
int32 CStats::FavouriteWeapon[57];
float CStats::MoneySpent[4];
float CStats::MoneyLost[4];
float CStats::BiggestWin[4];
float CStats::BiggestLoss[4];
bool CStats::bShowRespectStat;
bool CStats::bShowSexAppealStat;
bool8 CStats::bShowUpdateStats = 1; // .data init (TERAMATI)
bool8 CStats::ShowChaseStatOnScreen;
char CStats::LastMissionPassedName[8];
uint32 CStats::m_SprintStaminaCounter;
uint32 CStats::m_CycleStaminaCounter;
uint32 CStats::m_CycleSkillCounter;
uint32 CStats::m_SwimStaminaCounter;
uint32 CStats::m_SwimUnderWaterCounter;
uint32 CStats::m_DrivingCounter;
uint32 CStats::m_FlyingCounter;
uint32 CStats::m_BoatCounter;
uint32 CStats::m_BikeCounter;
uint32 CStats::m_FatCounter;
uint32 CStats::m_RunningCounter;
uint32 CStats::m_WeaponCounter;
uint32 CStats::m_DeathCounter;
uint32 CStats::m_MaxHealthCounter;
uint32 CStats::m_AddToHealthCounter;
int32 CStats::m_LastWeaponTypeFired;
uint16 CStats::m_ThisStatIsABarChart;

// 0x4FA6E4
void CStats::Init() {
    g_TimerMs = 0;
    std::memset(StatTypesFloat, 0, 0x148);
    std::memset(StatTypesInt, 0, 0x37C);
    CheckForStatsMessage(true);
    StatTypesFloat[24] = 569.0f; // max health (TERAMATI bits)
    CheckForStatsMessage(false);
    StatTypesFloat[22] = 100.0f; // stamina
    CheckForStatsMessage(false);
    std::memset(PedsKilledOfThisType, 0, 0x80);
    std::memset(TimesMissionAttempted, 0, 0x190);
    std::memset(LastMissionPassedName, 0, 8);
    const int32* listen = AudioListenTimes(g_AudioEngine);
    for (int i = 0; i < 14; i++)
        FavoriteRadioStationList[i] = listen[i];
    LoadActionReactionStats();
    LoadStatUpdateConditions();
    usingSexCheat = false;
    usingRespectCheat = false;
    // QUIRK (TERAMATI): only these counters are reset;
    // m_CycleSkillCounter, m_SwimUnderWaterCounter, m_WeaponCounter,
    // m_DeathCounter, m_MaxHealthCounter, m_AddToHealthCounter,
    // m_LastWeaponTypeFired, FavouriteVehicle/Weapon, Money* and
    // the bShow* flags keep their previous values.
    m_SprintStaminaCounter = 0;
    m_CycleStaminaCounter = 0;
    m_SwimStaminaCounter = 0;
    m_DrivingCounter = 0;
    m_FlyingCounter = 0;
    m_BoatCounter = 0;
    m_BikeCounter = 0;
    m_FatCounter = 0;
    m_RunningCounter = 0;
}

// 0x4FA85C
void CStats::CheckForStatsMessage(bool justReset) {
    if (!bShowUpdateStats || TotalNumStatMessages == 0)
        return;
    for (uint32 i = 0; i <= 127 && i < TotalNumStatMessages; i++) {
        sStatMessageStruct& msg = StatMessage[i];
        if (msg.processed)
            continue;
        const float value = GetStatValue(msg.stat_num);
        // condition 1 = morethan, 0 = lessthan (TERAMATI). Written
        // as the original compares, so NaN triggers either way.
        if (msg.condition) {
            if (value < msg.value)
                continue;
        } else {
            if (value > msg.value)
                continue;
        }
        msg.processed = 1;
        // Re-arm the opposite-direction message for the same stat
        // and threshold.
        for (uint32 j = 0; j <= 127 && j < TotalNumStatMessages; j++) {
            sStatMessageStruct& other = StatMessage[j];
            if (j != i && other.stat_num == msg.stat_num &&
                other.value == msg.value && other.condition != msg.condition)
                other.processed = 0;
        }
        if (!justReset)
            HudSetHelpMessage(msg.TextLabel, TextGet(g_TheText, msg.TextLabel),
                              false, false, false, 0);
    }
}

// 0x4FAA40
void CStats::SetStatValue(uint16 stat, float value) {
    if (stat <= 81)
        StatFloat(stat) = value;
    else
        StatInt(stat) = static_cast<int32>(value);
    CheckForStatsMessage(false);
}

// 0x4FAA80
bool8 CStats::PopulateFavoriteRadioStationList() {
    const int32* listen = AudioListenTimes(g_AudioEngine);
    uint32 any = 0;
    for (int i = 0; i < 14; i++) {
        FavoriteRadioStationList[i] = listen[i];
        any |= static_cast<uint32>(listen[i]);
    }
    return any == 0;
}

// 0x4FAB1C
void CStats::LoadActionReactionStats() {
    FileMgrSetDir("");
    const uint64 file = FileMgrOpenFile("DATA\\AR_STATS.DAT", "rb");
    for (char* line = FileLoaderLoadLine(file); line;
         line = FileLoaderLoadLine(file)) {
        if (line[0] == '#' || line[0] == '\0')
            continue;
        int32 index;
        float value;
        char name[64];
        std::sscanf(line, "%d %s %f", &index, name, &value);
        StatReactionValue[index] = value; // no bounds check (quirk)
    }
    FileMgrCloseFile(file);
}

// 0x4FABF0
void CStats::LoadStatUpdateConditions() {
    FileMgrSetDir("");
    const uint64 file = FileMgrOpenFile("DATA\\STATDISP.DAT", "rb");
    TotalNumStatMessages = 0;
    uint32 count = 0;
    for (char* line = FileLoaderLoadLine(file); line;
         line = FileLoaderLoadLine(file)) {
        if (line[0] == '#' || line[0] == '\0')
            continue;
        int32 stat;
        float value;
        char name[64], condition[64], label[64];
        std::sscanf(line, "%d %s %s %f %s", &stat, name, condition,
                    &value, label);
        sStatMessageStruct& msg = StatMessage[count]; // no 128 cap (quirk)
        msg.stat_num = static_cast<uint16>(stat);
        if (std::strcmp(condition, "lessthan") == 0) {
            msg.condition = 0;
            msg.processed = 1;
        } else if (std::strcmp(condition, "morethan") == 0) {
            msg.condition = 1;
            msg.processed = 0;
        }
        // QUIRK: an unrecognised condition leaves condition and
        // processed untouched.
        msg.value = value;
        std::strcpy(msg.TextLabel, label);
        count++;
    }
    TotalNumStatMessages = count;
    FileMgrCloseFile(file);
}

// 0x4FAD68
char* CStats::GetStatID(uint16 stat) {
    std::sprintf(gString, stat <= 81 ? "stat_f_%d" : "stat_i_%d", stat);
    return gString;
}

// 0x4FADAC
bool8 CStats::GetStatType(uint16 stat) {
    return stat < 82;
}

// 0x4FADBC
float CStats::GetStatValue(uint16 stat) {
    if (stat <= 81)
        return StatFloat(stat);
    return static_cast<float>(StatInt(stat));
}

// 0x4FADF4
void CStats::ModifyStat(uint16 stat, float value) {
    if (value >= 0.0f) {
        IncrementStat(stat, value);
    } else if (value < -0.0f) { // dead check in the original (quirk)
        DecrementStat(stat, -value);
    }
    // NaN: neither branch in the original either... except the
    // original compares value < -0.0f with b.ge, so NaN falls into
    // the decrement path. Preserve that:
    if (value != value)
        DecrementStat(stat, -value);
}

// 0x4FAED0
void CStats::IncrementStat(uint16 stat, float value) {
    if (value <= 0.0f)
        return; // no CheckForStatsMessage (quirk); NaN continues
    if (stat <= 81) {
        StatFloat(stat) += value;
        if (IsStatCapped(stat))
            StatFloat(stat) = std::fmin(StatFloat(stat), 1000.0f);
    } else if (stat == 335) {
        // Add to health (TERAMATI raw offsets, meanings INFERENSI):
        // player info +0x180 int16 armour, +0x18B uint8 max health,
        // ped +0x6AC float health.
        void* info = PlayerInfo();
        void* ped = At<void*>(info, 0);
        const float armour = static_cast<float>(At<int16>(info, 0x180));
        At<int16>(info, 0x180) = static_cast<int16>(
            std::fmin(std::fmax(armour - value * 0.5f, 0.0f), 36.0f));
        const float health = At<float>(ped, 0x6AC);
        const float maxHealth = static_cast<float>(At<uint8>(info, 0x18B));
        const int32 missing = static_cast<int32>(maxHealth - health);
        // TERAMATI 0x4FB00C: fcmp missing, value; b.gt skips the
        // cap, so the cap applies when !(missing > value)
        // (NaN included). r5 stats_state_2..4 failed here.
        if (!(static_cast<float>(missing) > value)) {
            At<int16>(info, 0x180) = 0;
            value = static_cast<float>(missing);
        }
        At<float>(ped, 0x6AC) = value + health;
        UpdateStatsAddToHealth(static_cast<uint32>(value));
    } else if (stat == 245) {
        void* info = PlayerInfo();
        void* ped = At<void*>(info, 0);
        const float maxHealth = static_cast<float>(At<uint8>(info, 0x18B));
        const int32 missing =
            static_cast<int32>(maxHealth - At<float>(ped, 0x6AC));
        IncrementStat(335, value);
        // TERAMATI: b.ge skips when missing >= value.
        if (!(static_cast<float>(missing) >= value)) {
            const float add = (value - static_cast<float>(missing)) * 0.5f;
            if (add > 0.0f) {
                StatTypesFloat[21] =
                    std::fmin(StatTypesFloat[21] + add, 1000.0f);
                CheckForStatsMessage(false);
            }
        }
    } else {
        StatInt(stat) += static_cast<int32>(value);
        if (IsStatCapped(stat))
            StatInt(stat) = static_cast<int32>(
                std::fmin(static_cast<float>(StatInt(stat)), 1000.0f));
    }
    ProcessReactionStatsOnIncrement(static_cast<uint8>(stat));
    CheckForStatsMessage(false);
}

// 0x4FB248
void CStats::DecrementStat(uint16 stat, float value) {
    if (value <= 0.0f)
        return;
    if (stat <= 81) {
        StatFloat(stat) = std::fmax(StatFloat(stat) - value, 0.0f);
    } else {
        StatInt(stat) = static_cast<int32>(std::fmax(
            static_cast<float>(StatInt(stat) - static_cast<int32>(value)),
            0.0f));
    }
    ProcessReactionStatsOnDecrement(static_cast<uint8>(stat));
    CheckForStatsMessage(false);
}

// 0x4FB30C (jump table 0x750920)
bool8 CStats::IsStatCapped(uint16 stat) {
    switch (stat) {
    case 21: case 22: case 23: case 24: case 25:
    case 65: case 66: case 67:
    case 69: case 70: case 71: case 72: case 73: case 74: case 75:
    case 76: case 77: case 78: case 79: case 80:
    case 160: case 164: case 165:
    case 223: case 225: case 229: case 230: case 233:
    case 241: case 242: case 243: case 244:
        return 1;
    default:
        return 0;
    }
}

// 0x4FB340
void CStats::UpdateStatsAddToHealth(uint32 amount) {
    m_AddToHealthCounter += amount;
    if (StatReactionValue[58] >= static_cast<float>(m_AddToHealthCounter))
        return; // counter not reset (quirk)
    if (StatReactionValue[11] > 0.0f) {
        StatTypesFloat[24] =
            std::fmin(StatTypesFloat[24] + StatReactionValue[11], 1000.0f);
        CheckForStatsMessage(false);
    }
    if (StatReactionValue[11] > 1.0f && bShowUpdateStats &&
        StatTypesFloat[24] < 1000.0f)
        // QUIRK (TERAMATI): max argument is 1.0f here, not 1000.
        HudSetHelpMessageStatUpdate(1, 24, StatReactionValue[11], 1.0f);
    m_AddToHealthCounter = 0;
}

// 0x4FB404 (stat 165 = StatTypesInt[45], fat = StatTypesFloat[21])
void CStats::ProcessReactionStatsOnIncrement(uint8 stat) {
    if (stat == 22 || stat == 225) {
        if (StatTypesInt[45] < 0) {
            StatTypesFloat[21] =
                std::fmax(StatTypesFloat[21] - 23.0f, 0.0f);
            CheckForStatsMessage(false);
        }
    } else if (stat == 165) {
        if (StatTypesInt[45] >= 1001) {
            const float add = static_cast<float>(StatTypesInt[45]) - 1000.0f;
            if (add > 0.0f) {
                StatTypesFloat[21] =
                    std::fmin(StatTypesFloat[21] + add, 1000.0f);
                CheckForStatsMessage(false);
            }
        }
    }
}

// 0x4FB4A8
void CStats::ProcessReactionStatsOnDecrement(uint8 stat) {
    if (stat == 165 && StatTypesInt[45] < 0) {
        StatTypesFloat[21] = std::fmax(StatTypesFloat[21] - 23.0f, 0.0f);
        CheckForStatsMessage(false);
    }
}

// 0x4FB4F0
void CStats::SetNewRecordStat(uint16 stat, float value) {
    SetStatValue(stat, std::fmax(GetStatValue(stat), value));
}

// 0x4FB548 (DWARF uint8 return; the original returns the full int)
uint8 CStats::GetTimesMissionAttempted(uint8 mission) {
    return static_cast<uint8>(TimesMissionAttempted[mission]);
}

// 0x4FB55C
void CStats::RegisterMissionAttempted(uint8 mission) {
    if (TimesMissionAttempted[mission] != -1)
        TimesMissionAttempted[mission]++;
}

// 0x4FB580
void CStats::RegisterMissionPassed(uint8 mission) {
    TimesMissionAttempted[mission] = -1;
}

namespace {
void RegisterBest(int32 stat, int32 value) {
    const float old = CStats::GetStatValue(static_cast<uint16>(stat));
    if (old == 0.0f) {
        // QUIRK (TERAMATI): int stats store (int16)value here.
        if (stat <= 81)
            CStats::StatTypesFloat[stat] = static_cast<float>(value);
        else
            CStats::StatTypesInt[stat - 120] = static_cast<int16>(value);
        CStats::CheckForStatsMessage(false);
    } else {
        CStats::SetStatValue(static_cast<uint16>(stat),
                             std::fmin(old, static_cast<float>(value)));
    }
}
} // namespace

// 0x4FB598
void CStats::RegisterFastestTime(int32 stat, int32 time) {
    RegisterBest(stat, time);
}

// 0x4FB66C
void CStats::RegisterBestPosition(int32 stat, int32 position) {
    RegisterBest(stat, position);
}

// 0x4FB740
float CStats::GetFavoriteRadioStationList(int32) {
    return 0.0f; // QUIRK (TERAMATI): stub in the original
}

// 0x4FB748
int32* CStats::GetFullFavoriteRadioStationList() {
    return FavoriteRadioStationList;
}

// 0x4FB754
int32 CStats::FindMostFavoriteRadioStation() {
    int32 best = 1;
    int32 bestValue = FavoriteRadioStationList[1] < 0
                          ? 0
                          : FavoriteRadioStationList[1];
    for (int32 i = 2; i <= 12; i++) {
        if (FavoriteRadioStationList[i] > bestValue) {
            bestValue = FavoriteRadioStationList[i];
            best = i;
        }
    }
    return best;
}

// 0x4FB828
int32 CStats::FindLeastFavoriteRadioStation() {
    int32 best = 1;
    int32 bestValue = FavoriteRadioStationList[1];
    // QUIRK (TERAMATI): scans 2..11, one less than FindMost (2..12).
    for (int32 i = 2; i <= 11; i++) {
        if (FavoriteRadioStationList[i] < bestValue) {
            bestValue = FavoriteRadioStationList[i];
            best = i;
        }
    }
    return best;
}
// Display lists: exact .data contents of the locked build
// (TERAMATI), terminated by stat 0xFF9D.
static const sStatStruct StatsPlayerList[] = {
    {21,10,1,0,0},{22,10,1,0,0},{64,10,1,0,0},{225,10,1,0,0},{25,10,1,0,0},{23,10,1,0,0},
    {160,10,1,0,0},{223,10,1,0,0},{229,10,1,0,0},{230,10,1,0,0},{164,0,1,1,0},{81,10,0,0,0},
    {330,0,1,1,0},{170,0,1,0,0},{135,0,1,0,0},{184,0,0,0,0},{186,0,0,0,0},{188,0,0,0,0},
    {185,0,0,0,0},{187,0,0,0,0},{189,0,0,0,0},{190,0,0,0,0},{200,0,1,0,0},{233,0,1,0,0},
    {65437,0,0,0,0},
};
static const sStatStruct StatsMoneyList[] = {
    {53,3,0,0,0},{13,3,1,0,0},{14,3,1,0,0},{15,3,1,0,0},{16,3,1,0,0},{30,3,1,0,0},
    {31,3,1,0,0},{33,3,1,0,0},{54,3,1,0,0},{55,3,1,0,0},{20,3,1,0,0},{62,3,1,0,0},
    {35,3,0,0,0},{37,3,0,0,0},{334,3,0,1,0},{38,3,0,0,0},{39,3,0,0,0},{41,3,0,0,0},
    {40,3,0,0,0},{65437,0,0,0,0},
};
static const sStatStruct StatsWeaponList[] = {
    {328,0,1,1,0},{329,0,1,1,0},{126,0,1,0,0},{127,0,1,0,0},{128,0,1,0,0},{65437,0,0,0,0},
};
static const sStatStruct StatsCriminalList[] = {
    {191,0,0,0,0},{192,0,0,0,0},{182,0,0,0,0},{183,0,0,0,0},{194,0,0,0,0},{131,0,1,0,0},
    {132,0,1,0,0},{133,0,1,0,0},{155,0,0,0,0},{217,0,0,0,0},{218,0,0,0,0},{325,0,1,1,0},
    {324,0,1,1,0},{120,0,1,0,0},{121,0,1,0,0},{122,0,1,0,0},{123,0,1,0,0},{124,0,1,0,0},
    {125,3,1,0,0},{129,0,1,0,0},{130,0,1,0,0},{216,0,1,0,0},{176,0,0,0,0},{177,0,1,0,0},
    {65437,0,0,0,0},
};
static const sStatStruct StatsGangList[] = {
    {323,0,1,1,0},{234,0,0,0,0},{235,0,0,0,0},{337,0,0,1,0},{236,0,0,0,0},{237,0,0,0,0},
    {238,0,0,0,0},{163,0,0,0,0},{239,0,0,0,0},{240,0,0,0,0},{331,0,1,1,0},{332,0,1,1,0},
    {333,0,1,1,0},{65437,0,0,0,0},
};
static const sStatStruct StatsAchievementList[] = {
    {252,0,0,1,0},{253,0,0,1,0},{254,0,0,1,0},{255,0,0,1,0},{256,0,0,1,0},{257,0,0,1,0},
    {3,7,0,0,0},{26,7,0,0,0},{4,7,0,0,0},{27,7,0,0,0},{5,7,0,0,0},{6,7,0,0,0},
    {7,7,0,0,0},{8,7,0,0,0},{9,7,0,0,0},{28,7,0,0,0},{169,0,1,1,0},{173,0,1,1,0},
    {44,9,0,0,0},{29,7,0,0,0},{45,9,0,0,0},{143,0,1,1,0},{144,0,1,1,0},{145,0,1,1,0},
    {10,7,1,0,0},{17,9,1,0,0},{11,7,1,0,0},{18,9,1,0,0},{12,7,1,0,0},{19,9,1,0,0},
    {139,7,1,0,0},{140,0,1,0,0},{141,4,1,0,0},{142,4,1,0,0},{52,9,1,0,0},{51,9,1,0,0},
    {156,0,0,0,0},{2,7,0,0,0},{46,5,0,0,0},{47,5,0,0,0},{205,0,0,0,0},{206,0,0,0,0},
    {207,0,0,0,0},{208,0,0,0,0},{209,0,0,0,0},{322,0,1,1,0},{231,0,1,1,0},{243,0,1,1,0},
    {241,0,1,1,0},{65437,0,0,0,0},
};
static const sStatStruct StatsMissionList[] = {
    {146,0,1,0,0},{147,0,1,0,0},{157,0,0,0,0},{152,0,0,0,0},{159,0,0,0,0},{153,0,0,0,0},
    {158,0,0,0,0},{151,0,0,0,0},{149,3,0,0,0},{150,0,0,0,0},{161,0,0,0,0},{162,3,0,0,0},
    {210,0,0,0,0},{171,0,0,0,0},{36,3,0,0,0},{213,0,0,1,0},{214,0,0,0,0},{201,3,0,0,0},
    {202,9,0,0,0},{154,0,0,0,0},{166,0,0,0,0},{167,0,0,1,0},{168,0,0,1,0},{246,9,0,0,0},
    {247,9,0,0,0},{248,9,0,0,0},{249,9,0,0,0},{250,9,0,0,0},{172,0,0,0,0},{48,9,0,0,0},
    {212,9,0,0,0},{221,0,0,0,0},{220,9,0,0,0},{219,9,0,0,0},{49,9,0,0,0},{222,9,0,0,0},
    {174,0,0,1,0},{175,0,0,1,0},{179,9,0,0,0},{178,0,0,0,0},{211,0,0,0,0},{215,0,0,0,0},
    {258,0,0,0,0},{259,9,0,0,0},{260,0,0,0,0},{261,9,0,0,0},{262,0,0,0,0},{263,9,0,0,0},
    {264,0,0,0,0},{265,9,0,0,0},{266,0,0,0,0},{267,9,0,0,0},{268,0,0,0,0},{269,9,0,0,0},
    {270,0,0,0,0},{271,9,0,0,0},{272,0,0,0,0},{273,9,0,0,0},{274,0,0,0,0},{275,9,0,0,0},
    {276,0,0,0,0},{277,9,0,0,0},{278,0,0,0,0},{279,9,0,0,0},{280,0,0,0,0},{281,9,0,0,0},
    {282,0,0,0,0},{283,9,0,0,0},{284,0,0,0,0},{285,9,0,0,0},{286,0,0,0,0},{287,9,0,0,0},
    {288,0,0,0,0},{289,9,0,0,0},{290,0,0,0,0},{291,9,0,0,0},{292,0,0,0,0},{293,9,0,0,0},
    {294,0,0,0,0},{295,9,0,0,0},{296,9,0,0,0},{297,9,0,0,0},{298,9,0,0,0},{299,9,0,0,0},
    {300,9,0,0,0},{301,9,0,0,0},{65437,0,0,0,0},
};
static const sStatStruct StatsMiscList[] = {
    {0,0,1,1,0},{320,0,1,1,0},{134,0,1,0,0},{136,0,1,0,0},{137,0,0,0,0},{138,0,1,0,0},
    {326,0,1,1,0},{327,0,1,1,0},{195,0,0,0,0},{196,0,0,0,0},{197,0,0,0,0},{198,0,0,0,0},
    {65437,0,0,0,0},
};

// 0x4FB8E8
GxtChar* CStats::FindCriminalRatingString() {
    const int32 rating = FindCriminalRatingNumber();
    const char* key;
    if (rating < 0) {
        if (rating > -500) key = "RATNG53";
        else if (rating > -2000) key = "RATNG54";
        else if (rating > -4000) key = "RATNG55";
        else if (rating > -6000) key = "RATNG56";
        else key = "RATNG57";
    } else if (rating < 20) key = "RATNG1";
    else if (rating < 50) key = "RATNG2";
    else if (rating < 75) key = "RATNG3";
    else if (rating < 100) key = "RATNG4";
    else if (rating < 120) key = "RATNG5";
    else if (rating < 150) key = "RATNG6";
    else if (rating < 200) key = "RATNG7";
    else if (rating < 240) key = "RATNG8";
    else if (rating < 270) key = "RATNG9";
    else if (rating < 300) key = "RATNG10";
    else if (rating < 335) key = "RATNG11";
    else if (rating < 370) key = "RATNG12";
    else if (rating < 400) key = "RATNG13";
    else if (rating < 450) key = "RATNG14";
    else if (rating < 500) key = "RATNG15";
    else if (rating < 550) key = "RATNG16";
    else if (rating < 600) key = "RATNG17";
    else if (rating < 610) key = "RATNG18";
    else if (rating < 650) key = "RATNG19";
    else if (rating < 700) key = "RATNG20";
    else if (rating < 850) key = "RATNG21";
    else if (rating < 1000) key = "RATNG22";
    else if (rating < 1005) key = "RATNG23";
    else if (rating < 1150) key = "RATNG24";
    else if (rating <= 1299) key = StatTypesInt[13] > 0 ? "RATNG25" : "RATNG24";
    else if (rating < 1500) key = "RATNG26";
    else if (rating < 1700) key = "RATNG27";
    else if (rating < 2000) key = "RATNG28";
    else if (rating < 2100) key = "RATNG29";
    else if (rating < 2300) key = "RATNG30";
    else if (rating < 2500) key = "RATNG31";
    else if (rating < 2750) key = "RATNG32";
    else if (rating < 3000) key = "RATNG33";
    else if (rating < 3500) key = "RATNG34";
    else if (rating < 4000) key = "RATNG35";
    else if (rating < 5000) key = "RATNG36";
    else if (rating < 7500) key = "RATNG37";
    else if (rating < 10000) key = "RATNG38";
    else if (rating < 20000) key = "RATNG39";
    else if (rating < 30000) key = "RATNG40";
    else if (rating < 40000) key = "RATNG41";
    else if (rating < 50000) key = "RATNG42";
    else if (rating < 65000) key = "RATNG43";
    else if (rating < 80000) key = "RATNG44";
    else if (rating < 100000) key = "RATNG45";
    else if (rating < 150000) key = "RATNG46";
    else if (rating < 200000) key = "RATNG47";
    else if (rating < 300000) key = "RATNG48";
    else if (rating < 375000) key = "RATNG49";
    else if (rating <= 499999)
        key = static_cast<int32>(static_cast<float>(StatTypesInt[49]) /
                                 60000.0f / 60.0f) > 10
                  ? "RATNG50"
                  : "RATNG49";
    else if (rating < 1000000) key = "RATNG51";
    else
        key = At<int32>(PlayerInfo(), 0xF4) > 10000000 ? "RATNG52"
                                                        : "RATNG51";
    return TextGet(g_TheText, key);
}

// 0x4FBE34 (stat indices: StatTypesInt[n] = stat 120+n)
int32 CStats::FindCriminalRatingNumber() {
    float rating = static_cast<float>(StatTypesInt[57]);
    rating -= 3.0f * static_cast<float>(StatTypesInt[13]);
    rating -= 3.0f * static_cast<float>(StatTypesInt[15]);
    rating += 30.0f * static_cast<float>(StatTypesInt[4]);
    rating += static_cast<float>(StatTypesInt[31] + StatTypesInt[32]);
    rating += 10.0f * static_cast<float>(StatTypesInt[38]);
    rating += 10.0f * static_cast<float>(StatTypesInt[39]);
    rating += static_cast<float>(StatTypesInt[33]);
    rating += static_cast<float>(At<int32>(PlayerInfo(), 0xF0) / 5000);
    int32 result = static_cast<int32>(rating);
    if (!g_HasPlayerCheated && StatTypesInt[17] < 1) {
        if (result < 0)
            result = 0;
    } else {
        result -= 10 * StatTypesInt[17];
        if (result < -10000)
            result = -10000;
    }
    // Division first, then FMA (TERAMATI 0x4FBF50/0x4FBF80:
    // fdiv, fmadd); multiply-first rounds differently and
    // can shift the truncated rating by 1.
    if (StatTypesInt[6] >= 101)
        result = static_cast<int32>(std::fma(
            500.0f,
            static_cast<float>(StatTypesInt[8]) /
                static_cast<float>(StatTypesInt[6]),
            static_cast<float>(result)));
    if (StatTypesFloat[1] != 0.0f)
        result = static_cast<int32>(
            std::fma(1000.0f, StatTypesFloat[0] / StatTypesFloat[1],
                     static_cast<float>(result)));
    return result;
}

// 0x4FBF94
float CStats::GetPercentageProgress() {
    float progress = 0.0f;
    if (StatTypesFloat[1] != 0.0f)
        progress = StatTypesFloat[0] * 100.0f / StatTypesFloat[1];
    return std::fmin(progress, 100.0f);
}

namespace {

// Render helpers for ConstructStatLine. Each returns true when the
// requested line was rendered (caller returns 0).
struct LineCursor {
    int32 line;
    int32 count = 0;

    // One line whose value is already in gString2; label in gString.
    bool value() {
        if (count == line) {
            FinishLine(gString);
            return true;
        }
        count++;
        return false;
    }
    // First of two lines: label with empty value.
    bool firstOfTwo() {
        if (count == line) {
            gString2[0] = '\0';
            FinishLine(gString);
            return true;
        }
        return false;
    }
    // Second of two lines: empty label, GXT text as value.
    bool secondText(const char* key) {
        if (count + 1 == line) {
            gGxtString[0] = 0;
            GxtStrcpy(gGxtString2, TextGet(g_TheText, key));
            return true;
        }
        count += 2;
        return false;
    }
};

void FormatOf(int32 value, int32 total) {
    std::sprintf(gString2, " %d %s %d", value,
                 GxtToAscii(TextGet(g_TheText, "FEST_OO"), 0), total);
}

void FormatTime(int32 seconds) {
    const int32 mins = seconds / 60;
    const int32 secs = seconds % 60;
    std::sprintf(gString2, secs > 9 ? "%d:%d" : "%d:0%d", mins, secs);
}

} // namespace

// 0x4FBFD0
int32 CStats::ConstructStatLine(int32 line, uint8 category) {
    static const sStatStruct* const lists[7] = {
        StatsPlayerList, StatsMoneyList, StatsWeaponList,
        StatsCriminalList, StatsGangList, StatsAchievementList,
        StatsMissionList,
    };
    const sStatStruct* list =
        category <= 6 ? lists[category] : StatsMiscList;
    LineCursor cur{line};

    for (const sStatStruct* entry = list;; entry++) {
        const uint16 stat = entry->stat;
        if (stat == 0xFF9D)
            break;
        if (!entry->showAlways && GetStatValue(stat) <= 0.0f)
            continue;
        const int16 sstat = static_cast<int16>(stat);
        std::sprintf(gString,
                     sstat <= 9 ? "STAT00%d"
                                : (sstat <= 99 ? "STAT0%d" : "STAT%d"),
                     sstat);
        if (GermanGame() && !SafeToShowThisStat(static_cast<uint8>(stat)))
            continue;
        m_ThisStatIsABarChart = 0;

        if (!entry->barChart) {
            if (entry->type == 10)
                m_ThisStatIsABarChart = stat;
            if (cur.count != line) {
                cur.count++;
                continue;
            }
            const float value = GetStatValue(stat);
            switch (entry->type) {
            case 1:
                std::sprintf(gString2, "%.2f", value);
                break;
            case 3:
                std::sprintf(gString2, "$%.2f", value);
                break;
            case 4:
                std::sprintf(gString2, "%d|", static_cast<int32>(value));
                break;
            case 5: {
                int32 ivalue = static_cast<int32>(value);
                BuildStatLine(gString, &ivalue, 5, nullptr, 0);
                return 0;
            }
            case 6:
                std::sprintf(gString2, "%.2f %s", value,
                             GxtToAscii(TextGet(g_TheText, "ST_MILE"), 0));
                break;
            case 7:
                if (Metric())
                    std::sprintf(gString2, "%.2f m", value);
                else
                    std::sprintf(gString2, "%.2f ft", value / 0.3f);
                break;
            case 9: {
                // Original inlines ConvertToMins/ConvertToSecs here.
                const int32 seconds = static_cast<int32>(value);
                const int32 mins = ConvertToMins(seconds);
                const int32 secs = ConvertToSecs(seconds);
                std::sprintf(gString2, secs > 9 ? "%d:%d" : "%d:0%d",
                             mins, secs);
                break;
            }
            default: // 0, 2, 8, 10 and anything else
                std::sprintf(gString2, "%d", static_cast<int32>(value));
                break;
            }
            FinishLine(gString);
            return 0;
        }

        // Bar-chart / special entries (jump table 0x750CA0). Stats
        // not listed (e.g. 167, 168 in the data) are skipped
        // entirely, not even counted (quirk, TERAMATI).
        if (stat > 337)
            continue;
        switch (stat) {
        case 0:
            if (cur.count == line)
                std::sprintf(gString2, "%0.2f%%", GetPercentageProgress());
            if (cur.value())
                return 0;
            break;
        case 143: {
            if (cur.firstOfTwo())
                return 0;
            static const char* const keys[8] = {
                "INSTUN", "NOSTUC", "PRINST", "DBINST",
                "DBPINS", "TRINST", "PRTRST", "QUINST",
            };
            const int32 stunt = StatTypesInt[23];
            if (cur.secondText(stunt >= 1 && stunt <= 8 ? keys[stunt - 1]
                                                        : "NOSTUC"))
                return 0;
            break;
        }
        case 144:
        case 145:
            if (cur.count == line)
                FormatOf(StatTypesInt[stat - 120], g_NumStuntJumps);
            if (cur.value())
                return 0;
            break;
        case 164:
            if (cur.count == line)
                std::sprintf(gString2, "%d",
                             static_cast<int32>(
                                 At<float>(At<void*>(g_Players, 0), 0x6B4)));
            if (cur.value())
                return 0;
            break;
        case 169:
            if (cur.count == line)
                FormatTime(StatTypesInt[49] / 60000);
            if (cur.value())
                return 0;
            break;
        case 173:
            if (cur.count == line)
                FormatOf(StatTypesInt[54], 12);
            if (cur.value())
                return 0;
            break;
        case 174:
            if (cur.count == line)
                FormatOf(StatTypesInt[55], 25);
            if (cur.value())
                return 0;
            break;
        case 175:
            if (cur.count == line)
                FormatOf(StatTypesInt[93], 30);
            if (cur.value())
                return 0;
            break;
        case 213:
            if (cur.count == line)
                FormatOf(StatTypesInt[111], StatTypesInt[112]);
            if (cur.value())
                return 0;
            break;
        case 231:
            if (cur.count == line)
                FormatOf(StatTypesInt[121], StatTypesInt[122]);
            if (cur.value())
                return 0;
            break;
        case 241:
            if (cur.count == line)
                FormatOf(StatTypesInt[123], StatTypesInt[124]);
            if (cur.value())
                return 0;
            break;
        case 243:
            if (cur.count == line) {
                const int32 hours = static_cast<int32>(g_TimerMs / 3600000);
                const int32 mins =
                    static_cast<int32>(g_TimerMs / 60000) % 60;
                std::sprintf(gString2, mins > 9 ? "%d:%d" : "%d:0%d",
                             hours, mins);
            }
            if (cur.value())
                return 0;
            break;
        case 252: case 253: case 254: case 255: case 256: case 257:
            if (GetStatValue(stat) <= 0.0f)
                continue;
            if (cur.count == line)
                std::sprintf(gString2, "%d",
                             static_cast<int32>(GetStatValue(stat)));
            if (cur.value())
                return 0;
            break;
        case 320:
            if (cur.count == line)
                FormatTime(static_cast<int32>(g_TimerMs / 1000));
            if (cur.value())
                return 0;
            break;
        case 322:
            if (cur.count == line)
                FormatOf(g_NumTagged, g_NumTags);
            if (cur.value())
                return 0;
            break;
        case 323: {
            int32 best = PedsKilledOfThisType[7] ? 7 : 0;
            uint32 bestValue = PedsKilledOfThisType[7];
            for (int32 i = 8; i <= 14; i++) {
                if (PedsKilledOfThisType[i] > bestValue) {
                    bestValue = PedsKilledOfThisType[i];
                    best = i;
                }
            }
            if (best == 0)
                continue;
            if (cur.firstOfTwo())
                return 0;
            char key[32];
            std::sprintf(key, "ST_GNG%d", best - 7);
            if (cur.secondText(key))
                return 0;
            break;
        }
        case 324: {
            if (cur.count == line) {
                uint32 total = 0;
                for (int32 i = 7; i <= 15; i++)
                    total += PedsKilledOfThisType[i];
                std::sprintf(gString2, "%d", static_cast<int32>(total));
            }
            if (cur.value())
                return 0;
            break;
        }
        case 325:
            if (cur.count == line)
                std::sprintf(gString2, "%d",
                             static_cast<int32>(PedsKilledOfThisType[20]));
            if (cur.value())
                return 0;
            break;
        case 326:
        case 327: {
            if (PopulateFavoriteRadioStationList())
                continue; // all zero
            if (cur.firstOfTwo())
                return 0;
            const int32 station = stat == 326
                                      ? FindMostFavoriteRadioStation()
                                      : FindLeastFavoriteRadioStation();
            char key[32];
            AudioStationNameKey(g_AudioEngine, static_cast<int8>(station),
                                key);
            if (cur.secondText(key))
                return 0;
            break;
        }
        case 328: {
            void* ped = FindPlayerPed(-1);
            int32 weapon = 0;
            if (ped)
                weapon = At<uint16>(
                    ped, static_cast<int8>(At<uint8>(ped, 0x8DC)) * 32 +
                             0x730);
            if (weapon == 32)
                weapon = 28;
            if (static_cast<uint32>(weapon - 22) > 10)
                continue;
            if (cur.count == line) {
                const uint16 skillStat =
                    static_cast<uint8>(weapon + 235) + 0x44;
                std::sprintf(gString2, "%d",
                             static_cast<int32>(GetStatValue(skillStat)));
                FinishLine(gString);
                return 0;
            }
            int32 label = weapon + 235;
            if (ped && At<int32>(ped, 0x730) == 32)
                label = 11;
            const uint8 ulabel = static_cast<uint8>(label);
            std::sprintf(gString,
                         ulabel <= 9 ? "STWE00%d"
                                     : (ulabel <= 99 ? "STWE0%d" : "STWE%d"),
                         ulabel);
            if (cur.count + 1 == line) {
                gGxtString[0] = 0;
                GxtStrcpy(gGxtString2, TextGet(g_TheText, gString));
                return 0;
            }
            cur.count += 2;
            break;
        }
        case 329: {
            if (cur.firstOfTwo())
                return 0;
            for (int32 i = 0; i <= 10; i++) {
                if (i == 9)
                    std::sprintf(gString, "STWE0%d", 10);
                else
                    std::sprintf(gString, "STWE00%d", i + 1);
                void* ped = FindPlayerPed(-1);
                if (ped) {
                    const int8 skill = PedGetWeaponSkill(ped, i + 22);
                    std::strcpy(gString2, skill == 2 ? "WS_PRO"
                                          : skill == 1 ? "WS_STD"
                                                       : "WS_POOR");
                }
                if (cur.count + 1 + i == line) {
                    GxtStrcpy(gGxtString, TextGet(g_TheText, gString));
                    GxtStrcpy(gGxtString2, TextGet(g_TheText, gString2));
                    return 0;
                }
            }
            cur.count += 11;
            break;
        }
        case 330: {
            const int32 totalSecs = StatTypesInt[49] / 60000;
            const int32 secs = totalSecs % 60;
            if (totalSecs > 59 || secs >= 5) {
                if (cur.firstOfTwo())
                    return 0;
                cur.count++;
            }
            if (totalSecs <= 59 && secs < 5)
                continue;
            // Rating title by play time (thresholds TERAMATI).
            const char* key;
            if (totalSecs <= 59 && secs <= 9) key = "ST_PR01";
            else if (totalSecs <= 59 && secs <= 19) key = "ST_PR02";
            else if (totalSecs <= 59 && secs <= 29) key = "ST_PR03";
            else if (totalSecs <= 119 && secs < 30) key = "ST_PR04";
            else if (totalSecs <= 119) key = "ST_PR05";
            else if (totalSecs <= 179 && secs < 30) key = "ST_PR06";
            else if (totalSecs <= 179) key = "ST_PR07";
            else if (totalSecs <= 239 && secs < 30) key = "ST_PR08";
            else if (totalSecs <= 239) key = "ST_PR09";
            else if (totalSecs <= 299 && secs < 30) key = "ST_PR10";
            else if (totalSecs <= 359) key = "ST_PR11";
            else if (totalSecs <= 659) key = "ST_PR12";
            else if (totalSecs <= 1259) key = "ST_PR13";
            else if (totalSecs <= 1559) key = "ST_PR14";
            else if (totalSecs <= 1859) key = "ST_PR15";
            else if (totalSecs <= 2999 && secs <= 1) key = "ST_PR16";
            else if (totalSecs <= 3059) key = "ST_PR17";
            else if (totalSecs <= 6059) key = "ST_PR18";
            else key = "ST_PR19";
            if (cur.count == line) {
                gGxtString[0] = 0;
                GxtStrcpy(gGxtString2, TextGet(g_TheText, key));
                return 0;
            }
            cur.count++;
            break;
        }
        case 331:
        case 332:
        case 333: {
            const int32 gang = stat - 331;
            if (g_GangRatings[gang] < 0)
                continue;
            std::sprintf(gString2, "ST_GNG%d", gang);
            const int32 strength = g_GangRatingStrength[gang];
            std::sprintf(gString, "ST_LAB%d", gang);
            if (cur.count == line) {
                GxtStrcpy(gGxtString, TextGet(g_TheText, gString));
                GxtStrcpy(gGxtString2, TextGet(g_TheText, gString2));
                return 0;
            }
            std::sprintf(gString, "%d", strength);
            AsciiToGxt(gString, gGxtString2);
            if (cur.count + 1 == line) {
                gGxtString[0] = 0;
                return 0;
            }
            cur.count += 2;
            break;
        }
        case 334:
            if (cur.count == line)
                std::sprintf(gString2, "$%.2f",
                             std::fmax(StatTypesFloat[35] -
                                           StatTypesFloat[37],
                                       0.0f));
            if (cur.value())
                return 0;
            break;
        case 337:
            if (cur.count == line)
                std::sprintf(gString2, "%0.2f%%", g_TerritoryPct * 100.0f);
            if (cur.value())
                return 0;
            break;
        default:
            continue;
        }
    }
    return cur.count;
}

// 0x4FDB20
bool8 CStats::SafeToShowThisStat(uint8 stat) {
    // German version hides stats 167..209 whose bit is set in the
    // mask (TERAMATI 0x04037C0000007C0).
    if (GermanGame() && stat >= 167 && stat <= 209) {
        const uint64 mask = 0x04037C0000007C0ULL;
        if (mask & (1ULL << (stat - 167)))
            return 0;
    }
    return 1;
}

// 0x4FDB7C
void CStats::BuildStatLine(char* label, void* value1, int32 type,
                           void* value2, int32 time) {
    if (!label)
        return;
    gString2[0] = '\0';
    if (time == 1) {
        const int32 secs = *static_cast<int32*>(value2);
        std::sprintf(gString2, secs > 9 ? "%d:%d" : "%d:0%d",
                     *static_cast<int32*>(value1), secs);
    } else if (value2) {
        const char* of = GxtToAscii(TextGet(g_TheText, "FEST_OO"), 0);
        switch (type) {
        case 0:
            std::sprintf(gString2, " %d %s %d",
                         *static_cast<int32*>(value1), of,
                         *static_cast<int32*>(value2));
            break;
        case 1:
            std::sprintf(gString2, "%.2f %s %.2f",
                         *static_cast<float*>(value1), of,
                         *static_cast<float*>(value2));
            break;
        case 3:
            std::sprintf(gString2, "$%.2f %s $%.2f",
                         *static_cast<float*>(value1), of,
                         *static_cast<float*>(value2));
            break;
        default:
            break;
        }
    } else if (value1) {
        const float fvalue = *static_cast<float*>(value1);
        const int32 ivalue = *static_cast<int32*>(value1);
        switch (type) {
        case 0:
            std::sprintf(gString2, "%d", ivalue);
            break;
        case 1:
            std::sprintf(gString2, "%.2f", fvalue);
            break;
        case 2:
            std::sprintf(gString2, "%0.2f%%", fvalue);
            break;
        case 3:
            std::sprintf(gString2, "$%.2f", fvalue);
            break;
        case 4:
            std::sprintf(gString2, "%d|", ivalue);
            break;
        case 5:
            if (Metric())
                std::sprintf(gString2, "%dkgs",
                             static_cast<int32>(fvalue * 0.4536f));
            else
                std::sprintf(gString2, "%dlbs", ivalue);
            break;
        case 6:
            std::sprintf(gString2, "%.2f %s", fvalue,
                         GxtToAscii(TextGet(g_TheText, "ST_MILE"), 0));
            break;
        case 7:
            std::sprintf(gString2, "%.2f m", fvalue);
            break;
        case 8:
            std::sprintf(gString2, "%.2f ft", fvalue / 0.3f);
            break;
        case 9:
            std::sprintf(gString2, "%d %s", ivalue,
                         GxtToAscii(TextGet(g_TheText, "ST_SECS"), 0));
            break;
        default:
            break;
        }
    }
    FinishLine(label);
}

// 0x4FDF18 (TERAMATI disasm + device A/B r8: 60 -> 1).
// mvn/cmn/csinv: w8 = seconds >= 119 ? -120 : ~seconds, then
// w8 += seconds + 60, i.e. w = seconds >= 119 ? seconds - 60 : 59.
// Magic division by 60, +1: equals seconds/60 for seconds >= 60.
int32 CStats::ConvertToMins(int32 seconds) {
    if (seconds < 60)
        return 0;
    const uint32 w = seconds >= 119
                         ? static_cast<uint32>(seconds - 60)
                         : 59u;
    return static_cast<int32>(
               (static_cast<uint64>(w) * 0x88888889ULL) >> 37) +
           1;
}

// 0x4FDF58 (TERAMATI disasm + device A/B r8: -100 -> 100).
// mvn/cmn/csinv: w8 = seconds >= 59 ? -60 : ~seconds, then
// w8 += seconds + 60, i.e. w = seconds >= 59 ? seconds : 59.
// Result = seconds - (w/60)*60, negated if negative (cneg):
// seconds % 60 for seconds >= 59, |seconds| below that.
int32 CStats::ConvertToSecs(int32 seconds) {
    const uint32 w = seconds >= 59 ? static_cast<uint32>(seconds) : 59u;
    const uint32 q =
        static_cast<uint32>((static_cast<uint64>(w) * 0x88888889ULL) >> 37);
    const uint32 result =
        (w - q * 60) - w + static_cast<uint32>(seconds);
    return result & 0x80000000u
               ? static_cast<int32>(0u - result)
               : static_cast<int32>(result);
}

// 0x4FDF98
bool8 CStats::CheckForThreshold(float* oldValue, float newValue) {
    if (*oldValue + 40.0f < newValue || *oldValue - 40.0f > newValue) {
        *oldValue = newValue;
        return 1;
    }
    return 0;
}

// 0x4FDFD8
void CStats::DisplayScriptStatUpdateMessage(uint8 type, uint32 stat,
                                            float value) {
    if (!bShowUpdateStats)
        return;
    if (IsStatCapped(static_cast<uint16>(stat)) &&
        GetStatValue(static_cast<uint16>(stat)) >= 1000.0f)
        return;
    float maxValue;
    switch (stat) {
    case 21: case 22: case 23: case 24: case 25:
    case 69: case 70: case 71: case 72: case 73: case 74: case 75:
    case 76: case 77: case 78: case 79: case 81:
    case 160: case 164: case 165:
    case 223: case 225: case 229: case 230: case 233:
        if (value <= 1.0f)
            return;
        maxValue = 1000.0f;
        break;
    case 64:
        maxValue = 100.0f;
        break;
    case 210:
        maxValue = 10.0f;
        break;
    case 252: case 253: case 254: case 255: case 256: case 257:
        if (value <= 1.0f)
            return;
        maxValue = 100.0f;
        break;
    case 336: {
        void* ped = FindPlayerPed(-1);
        if (!ped)
            return;
        const int32 maxMembers = FindMaxNumberOfGroupMembers();
        const uint8 current =
            At<uint8>(At<void*>(ped, 0x540), 0x57);
        maxValue = static_cast<float>(maxMembers < current ? maxMembers
                                                           : current);
        break;
    }
    default:
        return;
    }
    HudSetHelpMessageStatUpdate(type, static_cast<uint16>(stat), value,
                                maxValue);
}

// 0x4FE268
int32 CStats::FindMaxNumberOfGroupMembers() {
    const float respect = StatTypesFloat[64];
    if (respect < 10.0f) return 0;
    if (respect < 60.0f) return 2; // 1 is skipped (quirk)
    if (respect < 160.0f) return 3;
    if (respect < 330.0f) return 4;
    if (respect < 540.0f) return 5;
    if (respect < 800.0f) return 6;
    return 7;
}

namespace {

// Shared stamina pattern (Sprinting/Running/Cycling/Swimming):
// when the counter passes reaction[threshold]*1000, add
// reaction[delta] to stamina (StatTypesFloat[22], capped), burn fat
// if stat 165 is negative, and show the update message.
void UpdateStamina(uint32& counter, int32 threshold, int32 delta) {
    if (CStats::StatReactionValue[threshold] * 1000.0f >=
        static_cast<float>(counter)) {
        counter += TimeIncrement();
        return;
    }
    counter = 0;
    const float add = CStats::StatReactionValue[delta];
    if (add > 0.0f) {
        CStats::StatTypesFloat[22] =
            std::fmin(CStats::StatTypesFloat[22] + add, 1000.0f);
        if (CStats::StatTypesInt[45] < 0) {
            CStats::StatTypesFloat[21] =
                std::fmax(CStats::StatTypesFloat[21] - 23.0f, 0.0f);
            CStats::CheckForStatsMessage(false);
        }
        CStats::CheckForStatsMessage(false);
    }
    if (add > 1.0f && CStats::bShowUpdateStats &&
        CStats::StatTypesFloat[22] < 1000.0f)
        HudSetHelpMessageStatUpdate(1, 22, add, 1000.0f);
}

// Shared skill pattern (Cycling/Swimming-breath/Driving/Flying/
// MotorBike): int stat capped at 1000.
bool UpdateSkill(uint32& counter, int32 threshold, int32 delta,
                 uint16 stat) {
    if (CStats::StatReactionValue[threshold] * 1000.0f >=
        static_cast<float>(counter))
        return false;
    counter = 0;
    const float add = CStats::StatReactionValue[delta];
    if (add > 0.0f) {
        int32& value = CStats::StatTypesInt[stat - 120];
        value = static_cast<int32>(
            std::fmin(static_cast<float>(value + static_cast<int32>(add)),
                      1000.0f));
        CStats::CheckForStatsMessage(false);
    }
    if (CStats::bShowUpdateStats && add > 1.0f &&
        CStats::StatTypesInt[stat - 120] <= 999)
        HudSetHelpMessageStatUpdate(1, stat, add, 1000.0f);
    return true;
}

float VehicleSpeed(void* vehicle) {
    const float x = At<float>(vehicle, 0x68);
    const float y = At<float>(vehicle, 0x6C);
    const float z = At<float>(vehicle, 0x70);
    return std::sqrt(x * x + y * y + z * z);
}

void AddVehicleCounter(uint32& counter, float factor) {
    counter = static_cast<uint32>(static_cast<float>(counter) +
                                  factor * static_cast<float>(TimeIncrement()));
}

} // namespace

// 0x4FE304
void CStats::UpdateRespectStat(uint8 reset) {
    static float old_diff_value = -99.0f;   // 0x886994 (.data)
    static float oldRespect_Total = -99.0f; // 0x886998 (.data)
    if (reset) {
        usingRespectCheat = false;
        old_diff_value = -99.0f;
        oldRespect_Total = -99.0f;
        return;
    }
    // FMA chain + constants TERAMATI 0x4FE3B4..0x4FE450:
    // territory/money/tag weight is 0.05f (not 0.6f) and
    // money is divided by 10000000.0f (not 950.0f); each
    // term caps at 50 so the total caps at 1000.
    float respect = std::fma(StatTypesFloat[68], 0.4f, 0.0f);
    respect = std::fma(
        1000.0f * static_cast<float>(StatTypesInt[104]) /
            static_cast<float>(std::max(StatTypesInt[108], 1)),
        0.36f, respect);
    respect = std::fma(StatTypesFloat[65], 0.03f, respect);
    respect = std::fma(std::fmax(g_TerritoryPct - 0.2f, 0.0f) *
                           1000.0f / 0.8f,
                       0.05f, respect);
    respect = std::fma(std::fmin(static_cast<float>(
                                     At<int32>(PlayerInfo(), 0xF0)) /
                                     10000000.0f,
                                 1.0f) *
                           1000.0f,
                       0.05f, respect);
    respect = std::fma(StatTypesFloat[23], 0.03f, respect);
    respect = std::fma(StatTypesFloat[66], 0.03f, respect);
    respect = std::fma(static_cast<float>(TagPercentage() * 10),
                       0.05f, respect);
    respect = std::fmax(respect, 0.0f);

    if (!g_LoadingActive) {
        if (g_CheatsActive[0x57]) {
            usingRespectCheat = true;
            respect = 1000.0f;
        } else if (usingRespectCheat) {
            usingRespectCheat = false;
        }
    }
    // QUIRK (TERAMATI): nothing at all updates while the integer
    // part of respect is unchanged.
    if (static_cast<int32>(oldRespect_Total) ==
        static_cast<int32>(respect))
        return;
    StatTypesFloat[64] = respect;
    CheckForStatsMessage(false);

    const bool bothSet =
        oldRespect_Total != -99.0f && old_diff_value != -99.0f;
    if (respect > old_diff_value || oldRespect_Total < 2.0f) {
        if (bothSet) {
            if (CheckForThreshold(&old_diff_value, respect)) {
                if (bShowUpdateStats)
                    HudSetHelpMessageStatUpdate(1, 64, respect, 1000.0f);
            } else if (oldRespect_Total < 2.0f && bShowUpdateStats) {
                HudSetHelpMessageStatUpdate(1, 64, respect, 1000.0f);
            }
        }
        if (respect < oldRespect_Total)
            old_diff_value = respect;
        oldRespect_Total = respect;
    } else {
        if (bothSet) {
            if (CheckForThreshold(&old_diff_value, respect)) {
                if (bShowUpdateStats)
                    HudSetHelpMessageStatUpdate(0, 64, respect, 1000.0f);
            } else if (respect < 2.0f && bShowUpdateStats) {
                HudSetHelpMessageStatUpdate(0, 64, respect, 1000.0f);
            }
        }
        if (respect > oldRespect_Total)
            old_diff_value = respect;
        oldRespect_Total = respect;
    }
}

// 0x4FE610
void CStats::UpdateSexAppealStat() {
    static void* pLastVehicle = nullptr; // 0xBD6B60
    const float clothes = StatTypesFloat[80] * 0.5f;
    void* vehicle = FindPlayerVehicle(-1, false);
    if (vehicle) {
        pLastVehicle = vehicle;
        EntityRegisterReference(vehicle, &pLastVehicle);
    }
    float vehicleAppeal = 0.0f;
    if (pLastVehicle) {
        void* matrix = At<void*>(pLastVehicle, 0x18);
        void* pos = matrix ? static_cast<char*>(matrix) + 0x30
                           : static_cast<char*>(pLastVehicle) + 0x8;
        const Vec3 player = FindPlayerCoors(-1);
        const float dx = At<float>(pos, 0) - player.x;
        const float dy = At<float>(pos, 4) - player.y;
        if (std::sqrt(dx * dx + dy * dy) < 35.0f) {
            vehicleAppeal = std::fmax(
                std::fmin(At<float>(pLastVehicle, 0x634) * 2.0f - 1000.0f,
                          1000.0f),
                0.0f);
            const int32 model = At<int16>(pLastVehicle, 0x32);
            const int8 type = At<int8>(g_ModelInfoPtrs[model], 0x7D);
            float factor = 0.5f;
            if (type <= 11) {
                if (0x8A2 & (1 << type))
                    factor = 0.1f;
                else if (0x20C & (1 << type))
                    factor = 1.0f;
                else if (0x450 & (1 << type))
                    factor = 0.3f;
            }
            vehicleAppeal *= factor;
        }
    }
    float appeal = std::fmin(std::fmax(vehicleAppeal * 0.5f + clothes, 0.0f),
                             1000.0f);
    if (!g_LoadingActive) {
        if (g_CheatsActive[0x58]) {
            usingSexCheat = true;
            appeal = 1000.0f;
        } else if (usingSexCheat) {
            usingSexCheat = false;
        }
    }
    StatTypesFloat[25] = appeal;
    CheckForStatsMessage(false);
}

// 0x4FE7DC
void CStats::UpdateFatAndMuscleStats(uint32 amount) {
    static uint8 messageState = 0; // 0xBD6B68 (unnamed in DWARF)
    if (StatReactionValue[42] * 1000.0f <
        static_cast<float>(m_FatCounter)) {
        m_FatCounter = 0;
        if (StatTypesFloat[21] > 0.0f) {
            if (StatReactionValue[23] > 0.0f) {
                StatTypesFloat[21] = std::fmax(
                    StatTypesFloat[21] - StatReactionValue[23], 0.0f);
                CheckForStatsMessage(false);
            }
            if (StatReactionValue[9] > 0.0f) {
                StatTypesFloat[23] = std::fmin(
                    StatTypesFloat[23] + StatReactionValue[9], 1000.0f);
                CheckForStatsMessage(false);
            }
            const uint8 oldState = messageState;
            messageState = oldState == 1 ? 2 : 1;
            if (oldState == 1) {
                if (StatReactionValue[9] > 1.0f && bShowUpdateStats &&
                    StatTypesFloat[23] < 1000.0f)
                    HudSetHelpMessageStatUpdate(1, 23, StatReactionValue[9],
                                                1000.0f);
            } else {
                if (StatReactionValue[23] > 1.0f && bShowUpdateStats &&
                    StatTypesFloat[21] < 1000.0f)
                    HudSetHelpMessageStatUpdate(0, 21, StatReactionValue[23],
                                                1000.0f);
            }
        } else {
            if (StatReactionValue[24] > 0.0f) {
                StatTypesFloat[23] = std::fmax(
                    StatTypesFloat[23] - StatReactionValue[24], 0.0f);
                CheckForStatsMessage(false);
            }
            messageState = 3;
            if (StatReactionValue[24] > 1.0f && bShowUpdateStats &&
                StatTypesFloat[23] < 1000.0f)
                HudSetHelpMessageStatUpdate(0, 23, StatReactionValue[24],
                                            1000.0f);
        }
    } else {
        m_FatCounter += TimeIncrement() * amount / 10;
    }

    if (StatReactionValue[45] * 1000.0f <
        static_cast<float>(m_MaxHealthCounter)) {
        if (StatReactionValue[11] > 0.0f) {
            StatTypesFloat[24] = std::fmin(
                StatTypesFloat[24] + StatReactionValue[11], 1000.0f);
            CheckForStatsMessage(false);
        }
        if (StatReactionValue[11] > 1.0f && bShowUpdateStats &&
            StatTypesFloat[24] < 1000.0f)
            HudSetHelpMessageStatUpdate(1, 24, StatReactionValue[11],
                                        1000.0f);
        m_MaxHealthCounter = 0;
    } else {
        m_MaxHealthCounter += TimeIncrement();
    }
}

// 0x4FEA88
void CStats::UpdateStatsWhenSprinting() {
    UpdateFatAndMuscleStats(static_cast<uint32>(StatReactionValue[30]));
    UpdateStamina(m_SprintStaminaCounter, 35, 2);
}

// 0x4FEBBC
void CStats::UpdateStatsWhenRunning() {
    UpdateFatAndMuscleStats(static_cast<uint32>(StatReactionValue[31]));
    UpdateStamina(m_RunningCounter, 36, 3);
}

// 0x4FECF0
void CStats::UpdateStatsWhenCycling(bool sprinting, CBmx* bmx) {
    if (At<float>(bmx, 0x608) != 0.0f || sprinting) {
        UpdateFatAndMuscleStats(
            static_cast<uint32>(StatReactionValue[sprinting ? 27 : 26]));
        UpdateStamina(m_CycleStaminaCounter, 33, 0);
    }
    if (!UpdateSkill(m_CycleSkillCounter, 39, 6, 230)) {
        const float x = At<float>(bmx, 0x68);
        const float y = At<float>(bmx, 0x6C);
        const float z = At<float>(bmx, 0x70);
        const float speed2 = x * x + y * y + z * z;
        float factor;
        if (At<uint8>(bmx, 0xA08) < 2 && speed2 > 0.0025f)
            factor = 3.0f;
        else if (speed2 <= 0.04f)
            return;
        else
            factor = sprinting ? 1.5f : 1.0f;
        m_CycleSkillCounter += static_cast<uint32>(
            std::ceil(factor * static_cast<float>(TimeIncrement())));
    }
}

// 0x4FEFA8
void CStats::UpdateStatsWhenSwimming(bool underwater, bool sprinting) {
    UpdateFatAndMuscleStats(static_cast<uint32>(
        StatReactionValue[(underwater || sprinting) ? 29 : 28]));
    UpdateStamina(m_SwimStaminaCounter, 34, 1);
    if (underwater) {
        if (StatReactionValue[44] * 1000.0f >=
            static_cast<float>(m_SwimUnderWaterCounter)) {
            m_SwimUnderWaterCounter += TimeIncrement();
        } else {
            m_SwimUnderWaterCounter = 0;
            const float add = StatReactionValue[10];
            if (add > 0.0f) {
                int32& value = StatTypesInt[105];
                value = static_cast<int32>(std::fmin(
                    static_cast<float>(value + static_cast<int32>(add)),
                    1000.0f));
                if (StatTypesInt[45] < 0) {
                    StatTypesFloat[21] =
                        std::fmax(StatTypesFloat[21] - 23.0f, 0.0f);
                    CheckForStatsMessage(false);
                }
                CheckForStatsMessage(false);
            }
            if (bShowUpdateStats && add > 1.0f && StatTypesInt[105] <= 999)
                HudSetHelpMessageStatUpdate(1, 225, add, 1000.0f);
        }
    }
}

// 0x4FF1F8
void CStats::UpdateStatsWhenDriving(CVehicle* vehicle) {
    if (!UpdateSkill(m_DrivingCounter, 37, 4, 160)) {
        const float speed = VehicleSpeed(vehicle);
        float factor;
        if (speed > 0.8f)
            factor = 1.5f;
        else if (At<int32>(vehicle, 0x734) == 0 &&
                 At<uint8>(vehicle, 0xB94) != 0)
            factor = 1.5f;
        else if (speed <= 0.2f)
            return;
        else
            factor = 0.5f;
        AddVehicleCounter(m_DrivingCounter, factor);
    }
}

// 0x4FF35C
void CStats::UpdateStatsWhenFlying(CVehicle* vehicle) {
    if (At<int32>(vehicle, 0x734) != 0)
        return;
    if (!UpdateSkill(m_FlyingCounter, 38, 5, 223)) {
        if (At<uint8>(vehicle, 0xB94) != 0)
            return;
        const float speed = VehicleSpeed(vehicle);
        float factor;
        if (speed > 1.3f) {
            factor = 1.5f;
        } else if (At<float>(At<void*>(vehicle, 0x18), 0x28) < 0.0f) {
            factor = 1.5f;
        } else if (speed <= 0.5f) {
            return;
        } else {
            factor = 0.5f;
        }
        AddVehicleCounter(m_FlyingCounter, factor);
    }
}

// 0x4FF4C4
void CStats::UpdateStatsWhenOnMotorBike(CBike* bike) {
    if (!UpdateSkill(m_BikeCounter, 40, 7, 229)) {
        const float speed = VehicleSpeed(bike);
        float factor;
        if (speed > 0.6f)
            factor = 1.5f;
        else if (speed > 0.1f && At<uint8>(bike, 0xA08) < 3)
            factor = 1.5f;
        else if (speed <= 0.2f)
            return;
        else
            factor = 0.5f;
        AddVehicleCounter(m_BikeCounter, factor);
    }
}

// 0x4FF62C
void CStats::UpdateStatsWhenWeaponHit(int32 weaponType) {
    const int32 stat = WeaponSkillStatIndex(weaponType);
    if (GetStatValue(static_cast<uint16>(stat)) >= 1000.0f ||
        CoopGameGoingOn())
        return;
    IncrementStat(static_cast<uint16>(stat), StatReactionValue[stat - 57]);
    if (m_LastWeaponTypeFired != stat - 69) {
        m_LastWeaponTypeFired = stat - 69;
        m_WeaponCounter = 0;
    } else if (StatReactionValue[stat - 23] <
               static_cast<float>(m_WeaponCounter)) {
        DisplayScriptStatUpdateMessage(
            1, static_cast<uint32>(stat),
            StatReactionValue[stat - 57] *
                static_cast<float>(m_WeaponCounter));
        m_WeaponCounter = 0;
    } else {
        m_WeaponCounter++;
    }
}

// 0x4FF73C
void CStats::UpdateStatsWhenFighting() {
    UpdateFatAndMuscleStats(static_cast<uint32>(StatReactionValue[32]));
}

// 0x4FF750
void CStats::UpdateStatsOnRespawn() {
    if (StatReactionValue[57] >= static_cast<float>(m_DeathCounter)) {
        m_DeathCounter++;
        return;
    }
    if (StatTypesFloat[24] > 220.0f) {
        if (StatReactionValue[25] > 0.0f) {
            StatTypesFloat[24] = std::fmin(
                StatTypesFloat[24] + StatReactionValue[25], 1000.0f);
            CheckForStatsMessage(false);
        }
        if (StatReactionValue[25] > 1.0f && bShowUpdateStats &&
            StatTypesFloat[24] < 1000.0f)
            HudSetHelpMessageStatUpdate(0, 24, StatReactionValue[25],
                                        1000.0f);
    }
    m_DeathCounter = 0;
}

// 0x4FF82C
float CStats::GetFatAndMuscleModifier(eStatModAbilities ability) {
    const float fat = StatTypesFloat[21];
    const float muscle = StatTypesFloat[23];
    const float fatTerm = (fat - 200.0f) / 800.0f;
    const float muscleTerm = (muscle - 50.0f) / 950.0f;
    switch (ability) {
    case STAT_MODIFIER_CLIMB_HEIGHT:
        return fat > 800.0f ? 2.0f : (fat > 400.0f ? 1.0f : 0.0f); // 400 TERAMATI 0x4FFD58
    case STAT_MODIFIER_CLIMB_SPEED:
        return std::fmax(1.0f - 0.4f * std::fmax(fatTerm, 0.0f) +
                             0.2f * muscleTerm,
                         0.7f);
    case STAT_MODIFIER_JUMP_SPEED:
        return std::fmax(1.0f - 0.2f * std::fmax(fatTerm, 0.0f) -
                             0.1f * muscleTerm,
                         0.8f);
    case STAT_MODIFIER_FIGHT_SPEED:
        return std::fmax(1.0f - 0.2f * fatTerm - 0.1f * muscleTerm, 0.8f);
    case STAT_MODIFIER_FIGHT_DAMAGE:
        return std::fmin(1.0f + 0.5f * fatTerm + muscleTerm, 2.0f);
    case STAT_MODIFIER_BMX_SPRINT_SPEED: {
        // TERAMATI 0x4FFA28: (fat-200)/-800 (not /540),
        // then +1, +0.5*muscleTerm, FMA stamina term,
        // + cycling skill/1000.
        float r = (fat - 200.0f) / -800.0f + 1.0f;
        r += (muscle - 50.0f) * 0.5f / 950.0f;
        r = std::fma(StatTypesFloat[22] / 1000.0f, 0.5f, r);
        r = static_cast<float>(StatTypesInt[110]) / 1000.0f + r;
        return std::fmin(std::fmax(r, 0.25f), 2.0f);
    }
    case STAT_MODIFIER_BMX_BUNNYHOP: {
        const float r = 1.0f - 0.5f * fatTerm +
                        static_cast<float>(StatTypesInt[110]) / 1000.0f;
        return std::fmin(std::fmax(r, 0.5f), 2.0f);
    }
    case STAT_MODIFIER_SPRINT_ENERGY:
        return StatTypesFloat[22] / 1000.0f * 3000.0f + 150.0f;
    case STAT_MODIFIER_BREATH_UNDERWATER:
        return (StatTypesFloat[22] +
                static_cast<float>(StatTypesInt[105])) /
                   2000.0f * 3000.0f +
               1000.0f;
    case 9:
        return StatTypesFloat[24] / 1000.0f * 220.0f;
    case 10:
        return 220.0f;
    case 11:
        return 1.0f + 0.5f * std::fmin(
                                  static_cast<float>(StatTypesInt[109]) /
                                      1000.0f,
                                  1.0f);
    case 12:
        return 1.0f + 0.3f * std::fmin(
                                  static_cast<float>(StatTypesInt[109]) /
                                      1000.0f,
                                  1.0f);
    case 13:
        return 1.0f + 0.25f * std::fmin(
                                   static_cast<float>(StatTypesInt[109]) /
                                       1000.0f,
                                   1.0f);
    case 14:
        return std::fmin(1.0f + 0.5f * static_cast<float>(StatTypesInt[40]) /
                                    1000.0f +
                             0.5f * fatTerm,
                         1.0f);
    case 15:
        return std::fmax(1.0f - 0.5f * fatTerm - 0.25f * muscleTerm, 0.5f);
    default:
        return 1.0f;
    }
}

namespace {
// The original mallocs a copy of each block before saving it
// (TERAMATI); preserved here.
void SaveBlock(const void* data, int32 size) {
    void* copy = std::malloc(static_cast<size_t>(size));
    std::memcpy(copy, data, static_cast<size_t>(size));
    SaveToWorkBuffer(copy, size);
    std::free(copy);
}
} // namespace

// 0x580720
bool CStats::Save() {
    // QUIRK (TERAMATI): stat 176 is folded into 177 and zeroed.
    IncrementStat(177, GetStatValue(176));
    SetStatValue(176, 0.0f);
    SaveBlock(StatTypesFloat, 0x148);
    SaveBlock(StatTypesInt, 0x37C);
    SaveBlock(PedsKilledOfThisType, 0x80);
    SaveToWorkBuffer(LastMissionPassedName, 8);
    PopulateFavoriteRadioStationList();
    SaveBlock(FavoriteRadioStationList, 0x38);
    SaveBlock(TimesMissionAttempted, 0x190);
    for (int i = 0; i < 128; i++)
        SaveToWorkBuffer(&StatMessage[i].processed, 1);
    return true;
}

// 0x580890
bool CStats::Load() {
    LoadFromWorkBuffer(StatTypesFloat, 0x148);
    LoadFromWorkBuffer(StatTypesInt, 0x37C);
    LoadFromWorkBuffer(PedsKilledOfThisType, 0x80);
    LoadFromWorkBuffer(LastMissionPassedName, 8);
    LoadFromWorkBuffer(FavoriteRadioStationList, 0x38);
    LoadFromWorkBuffer(TimesMissionAttempted, 0x190);
    for (int i = 0; i < 128; i++)
        LoadFromWorkBuffer(&StatMessage[i].processed, 1);
    return true;
}
