#include "../source/game/Core/Stats.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

// Host test for CStats (reversed, not device-verified). All external
// globals/functions are stubbed here under their original mangled
// names.

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)
#define CHECKF(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

// ---- stubs ----
uint32 stubTimerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
float stubTimerStep asm("_ZN6CTimer12ms_fTimeStepE");
char stubAudio[64] asm("AudioEngine");
char stubText[64] asm("TheText");
alignas(16) char stubPlayers[0x1D8 * 2] asm("_ZN6CWorld7PlayersE");
uint8 stubFocus asm("_ZN6CWorld13PlayerInFocusE");
uint8 stubCheats[256] asm("_ZN6CCheat15m_aCheatsActiveE");
bool stubCheated asm("_ZN6CCheat19m_bHasPlayerCheatedE");
uint8 stubLoading asm("_ZN14CLoadingScreen9m_bActiveE");
float stubTerritory asm("_ZN9CGangWars30TerritoryUnderControlPercentageE");
int32 stubGangRatings[3] asm("_ZN9CGangWars11GangRatingsE");
int32 stubGangStrength[3] asm("_ZN9CGangWars18GangRatingStrengthE");
int32 stubNumTagged asm("_ZN11CTagManager13ms_numTaggedE");
int32 stubNumTags asm("_ZN11CTagManager11ms_numTagsE");
int32 stubStuntJumps asm("_ZN17CStuntJumpManager11m_iNumJumpsE");
void* stubModelPtrs[4] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
char gString[256] asm("gString");
char gString2[256] asm("gString2");
GxtChar gGxtString[256] asm("gGxtString");
GxtChar gGxtString2[256] asm("gGxtString2");

static int32 listenTimes[14];
static int helpCount;
static std::string helpLabel;
static int statUpdateCount;
static uint8 suType;
static uint16 suStat;
static float suValue, suMax;
static std::vector<std::string> fileLines;
static size_t filePos;
static bool german, metric, coop;
static int tagPct;
static void* playerPed;
static void* playerVehicle;
static int weaponSkillResult;
static int skillStatIndex;
static std::vector<char> saveBuffer;
static size_t loadPos;

int32* stubListen(void*) asm("_ZN12CAudioEngine26GetRadioStationListenTimesEv");
int32* stubListen(void*) { return listenTimes; }
void stubNameKey(void*, int8 station, char* out)
    asm("_ZN12CAudioEngine22GetRadioStationNameKeyEaPc");
void stubNameKey(void*, int8 station, char* out) {
    std::sprintf(out, "RADIO%d", station);
}
static GxtChar textBuffer[256];
GxtChar* stubTextGet(void*, const char* key) asm("_ZN5CText3GetEPKc");
GxtChar* stubTextGet(void*, const char* key) {
    size_t i = 0;
    for (; key[i] && i < 255; i++)
        textBuffer[i] = static_cast<uint8>(key[i]);
    textBuffer[i] = 0;
    return textBuffer;
}
void stubHelp(const char* label, GxtChar*, bool, bool, bool, uint32)
    asm("_ZN4CHud14SetHelpMessageEPKcPtbbbj");
void stubHelp(const char* label, GxtChar*, bool, bool, bool, uint32) {
    helpCount++;
    helpLabel = label;
}
void stubStatUpdate(uint8 t, uint16 s, float v, float m)
    asm("_ZN4CHud24SetHelpMessageStatUpdateEhtff");
void stubStatUpdate(uint8 t, uint16 s, float v, float m) {
    statUpdateCount++;
    suType = t;
    suStat = s;
    suValue = v;
    suMax = m;
}
void stubSetDir(const char*) asm("_ZN8CFileMgr6SetDirEPKc");
void stubSetDir(const char*) {}
uint64 stubOpen(const char*, const char*) asm("_ZN8CFileMgr8OpenFileEPKcS1_");
uint64 stubOpen(const char*, const char*) {
    filePos = 0;
    return 1;
}
void stubClose(uint64) asm("_ZN8CFileMgr9CloseFileEy");
void stubClose(uint64) {}
static char lineBuffer[256];
char* stubLoadLine(uint64) asm("_ZN11CFileLoader8LoadLineEy");
char* stubLoadLine(uint64) {
    if (filePos >= fileLines.size())
        return nullptr;
    std::strcpy(lineBuffer, fileLines[filePos++].c_str());
    return lineBuffer;
}
uint8 stubGerman() asm("_ZN13CLocalisation10GermanGameEv");
uint8 stubGerman() { return german; }
uint8 stubMetric() asm("_ZN13CLocalisation6MetricEv");
uint8 stubMetric() { return metric; }
int32 stubTagPct() asm("_ZN11CTagManager19GetPercentageTaggedEv");
int32 stubTagPct() { return tagPct; }
void* stubFindPed(int32) asm("_Z13FindPlayerPedi");
void* stubFindPed(int32) { return playerPed; }
void* stubFindVehicle(int32, bool) asm("_Z17FindPlayerVehicleib");
void* stubFindVehicle(int32, bool) { return playerVehicle; }
struct Vec3 { float x, y, z; };
Vec3 stubCoors(int32) asm("_Z15FindPlayerCoorsi");
Vec3 stubCoors(int32) { return {0, 0, 0}; }
int8 stubWeaponSkill(void*, int32) asm("_ZN4CPed14GetWeaponSkillE11eWeaponType");
int8 stubWeaponSkill(void*, int32) { return static_cast<int8>(weaponSkillResult); }
void stubRegisterRef(void*, void**) asm("_ZN7CEntity17RegisterReferenceEPPS_");
void stubRegisterRef(void*, void**) {}
void stubAscii(const char* in, GxtChar* out) asm("_Z14AsciiToGxtCharPKcPt");
void stubAscii(const char* in, GxtChar* out) {
    size_t i = 0;
    for (; in[i]; i++)
        out[i] = static_cast<uint8>(in[i]);
    out[i] = 0;
}
void stubGxtCpy(GxtChar* dst, const GxtChar* src) asm("_Z12GxtCharStrcpyPtPKt");
void stubGxtCpy(GxtChar* dst, const GxtChar* src) {
    size_t i = 0;
    for (; src[i]; i++)
        dst[i] = src[i];
    dst[i] = 0;
}
static char asciiBuffer[256];
char* stubToAscii(GxtChar* in, uint16) asm("_Z14GxtCharToAsciiPtt");
char* stubToAscii(GxtChar* in, uint16) {
    size_t i = 0;
    for (; in[i]; i++)
        asciiBuffer[i] = static_cast<char>(in[i]);
    asciiBuffer[i] = 0;
    return asciiBuffer;
}
void stubFilter(GxtChar*) asm("_ZN5CFont26FilterOutTokensFromStringEPt");
void stubFilter(GxtChar*) {}
int32 stubSkillIndex(int32) asm("_ZN11CWeaponInfo17GetSkillStatIndexE11eWeaponType");
int32 stubSkillIndex(int32) { return skillStatIndex; }
uint8 stubCoop() asm("_ZN10CGameLogic16IsCoopGameGoingOnEv");
uint8 stubCoop() { return coop; }
void stubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void stubSave(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    saveBuffer.insert(saveBuffer.end(), p, p + size);
}
void stubLoad(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void stubLoad(void* data, int32 size) {
    std::memcpy(data, saveBuffer.data() + loadPos, size);
    loadPos += size;
}

static std::string GxtToString(const GxtChar* s) {
    std::string r;
    for (; *s; s++)
        r += static_cast<char>(*s);
    return r;
}

static void Reset() {
    std::memset(CStats::StatTypesFloat, 0, sizeof(CStats::StatTypesFloat));
    std::memset(CStats::StatTypesInt, 0, sizeof(CStats::StatTypesInt));
    std::memset(CStats::StatReactionValue, 0,
                sizeof(CStats::StatReactionValue));
    std::memset(CStats::StatMessage, 0, sizeof(CStats::StatMessage));
    CStats::TotalNumStatMessages = 0;
    CStats::bShowUpdateStats = 1;
    std::memset(listenTimes, 0, sizeof(listenTimes));
    std::memset(stubPlayers, 0, sizeof(stubPlayers));
    std::memset(stubCheats, 0, sizeof(stubCheats));
    stubFocus = 0;
    stubCheated = false;
    stubLoading = 0;
    german = metric = coop = false;
    helpCount = statUpdateCount = 0;
    playerPed = playerVehicle = nullptr;
}

int main() {
    Reset();
    // Get/Set/Type/ID
    CStats::SetStatValue(21, 12.5f);
    CHECKF(CStats::GetStatValue(21), 12.5f);
    CStats::SetStatValue(165, 45.9f);
    CHECK(CStats::StatTypesInt[45] == 45);
    CHECK(CStats::GetStatType(81) == 1 && CStats::GetStatType(82) == 0);
    CHECK(std::strcmp(CStats::GetStatID(21), "stat_f_21") == 0);
    CHECK(std::strcmp(CStats::GetStatID(165), "stat_i_165") == 0);

    // Increment cap + non-positive quirk
    CStats::SetStatValue(21, 999.0f);
    CStats::IncrementStat(21, 5.0f);
    CHECKF(CStats::StatTypesFloat[21], 1000.0f);
    CStats::IncrementStat(21, 0.0f);
    CStats::IncrementStat(30, 5.0f); // uncapped float
    CHECKF(CStats::StatTypesFloat[30], 5.0f);
    CHECK(CStats::IsStatCapped(21) && CStats::IsStatCapped(165) &&
          !CStats::IsStatCapped(30) && !CStats::IsStatCapped(336));

    // Reaction: stat 165 negative burns fat on increment of 22
    Reset();
    CStats::StatTypesFloat[21] = 100.0f;
    CStats::StatTypesInt[45] = -5;
    CStats::IncrementStat(22, 10.0f);
    CHECKF(CStats::StatTypesFloat[21], 77.0f);
    // 165 over 1000 adds excess to fat
    CStats::StatTypesInt[45] = 990;
    CStats::IncrementStat(165, 20.0f); // capped to 1000, no excess
    CHECK(CStats::StatTypesInt[45] == 1000);
    CHECKF(CStats::StatTypesFloat[21], 77.0f);
    CStats::StatTypesInt[45] = 1005;
    CStats::ProcessReactionStatsOnIncrement(165);
    CHECKF(CStats::StatTypesFloat[21], 82.0f);

    // Modify/Decrement/SetNewRecord
    Reset();
    CStats::SetStatValue(30, 10.0f);
    CStats::ModifyStat(30, -15.0f);
    CHECKF(CStats::StatTypesFloat[30], 0.0f);
    CStats::ModifyStat(30, 3.0f);
    CHECKF(CStats::StatTypesFloat[30], 3.0f);
    CStats::DecrementStat(30, 1.0f);
    CHECKF(CStats::StatTypesFloat[30], 2.0f);
    CStats::SetNewRecordStat(30, 1.0f);
    CHECKF(CStats::StatTypesFloat[30], 2.0f);
    CStats::SetNewRecordStat(30, 9.0f);
    CHECKF(CStats::StatTypesFloat[30], 9.0f);

    // Mission attempted/passed
    CStats::RegisterMissionAttempted(3);
    CStats::RegisterMissionAttempted(3);
    CHECK(CStats::GetTimesMissionAttempted(3) == 2);
    CStats::RegisterMissionPassed(3);
    CStats::RegisterMissionAttempted(3);
    CHECK(CStats::TimesMissionAttempted[3] == -1);

    // Fastest time / best position (incl. int16 quirk)
    Reset();
    CStats::RegisterFastestTime(170, 70000);
    CHECK(CStats::StatTypesInt[50] == static_cast<int16>(70000));
    CStats::RegisterFastestTime(170, 100);
    CHECK(CStats::StatTypesInt[50] == 100);
    CStats::RegisterBestPosition(30, 5);
    CStats::RegisterBestPosition(30, 9);
    CHECKF(CStats::StatTypesFloat[30], 5.0f);

    // Radio stations
    Reset();
    listenTimes[1] = 10;
    listenTimes[12] = 99;
    listenTimes[5] = 50;
    CHECK(CStats::PopulateFavoriteRadioStationList() == 0);
    CHECK(CStats::FindMostFavoriteRadioStation() == 12);
    CHECK(CStats::FindLeastFavoriteRadioStation() == 2); // 0 at index 2
    CHECKF(CStats::GetFavoriteRadioStationList(5), 0.0f); // quirk
    CHECK(CStats::GetFullFavoriteRadioStationList() ==
          CStats::FavoriteRadioStationList);
    std::memset(listenTimes, 0, sizeof(listenTimes));
    CHECK(CStats::PopulateFavoriteRadioStationList() == 1);

    // Criminal rating
    Reset();
    CHECK(CStats::FindCriminalRatingNumber() == 0);
    CHECK(GxtToString(CStats::FindCriminalRatingString()) == "RATNG1");
    CStats::StatTypesInt[4] = 10; // +300
    CHECK(CStats::FindCriminalRatingNumber() == 300);
    CHECK(GxtToString(CStats::FindCriminalRatingString()) == "RATNG11");
    CStats::StatTypesInt[57] = -1000;
    stubCheated = true;
    CStats::StatTypesInt[17] = 2; // -20 more
    CHECK(CStats::FindCriminalRatingNumber() == -720);
    CHECK(GxtToString(CStats::FindCriminalRatingString()) == "RATNG54");

    // Percentage progress
    Reset();
    CHECKF(CStats::GetPercentageProgress(), 0.0f);
    CStats::StatTypesFloat[0] = 50;
    CStats::StatTypesFloat[1] = 200;
    CHECKF(CStats::GetPercentageProgress(), 25.0f);

    // Convert/threshold/safe (device A/B r8 values)
    CHECK(CStats::ConvertToMins(-100) == 0);
    CHECK(CStats::ConvertToMins(59) == 0);
    CHECK(CStats::ConvertToMins(60) == 1);
    CHECK(CStats::ConvertToMins(119) == 1);
    CHECK(CStats::ConvertToMins(3600) == 60);
    CHECK(CStats::ConvertToMins(100000) == 1666);
    CHECK(CStats::ConvertToSecs(-100) == 100);
    CHECK(CStats::ConvertToSecs(0) == 0);
    CHECK(CStats::ConvertToSecs(59) == 59);
    CHECK(CStats::ConvertToSecs(60) == 0);
    CHECK(CStats::ConvertToSecs(119) == 59);
    CHECK(CStats::ConvertToSecs(3600) == 0);
    CHECK(CStats::ConvertToSecs(100000) == 40);
    float old = 100.0f;
    CHECK(CStats::CheckForThreshold(&old, 130.0f) == 0);
    CHECK(CStats::CheckForThreshold(&old, 141.0f) == 1 && old == 141.0f);
    german = true;
    CHECK(CStats::SafeToShowThisStat(173) == 0); // mask bit 6
    CHECK(CStats::SafeToShowThisStat(100) == 1);
    german = false;

    // Stat messages: trigger + re-arm opposite
    Reset();
    CStats::TotalNumStatMessages = 2;
    CStats::StatMessage[0] = {21, 0, 1, 50.0f, "MSGUP"};
    CStats::StatMessage[1] = {21, 1, 0, 50.0f, "MSGDN"};
    CStats::SetStatValue(21, 60.0f);
    CHECK(helpCount == 1 && helpLabel == "MSGUP");
    CHECK(CStats::StatMessage[0].processed == 1);
    CHECK(CStats::StatMessage[1].processed == 0); // re-armed
    CStats::SetStatValue(21, 40.0f);
    CHECK(helpCount == 2 && helpLabel == "MSGDN");

    // File loading
    Reset();
    fileLines = {"# comment", "5 stamina 1.5", "11 health 2.5"};
    CStats::LoadActionReactionStats();
    CHECKF(CStats::StatReactionValue[5], 1.5f);
    CHECKF(CStats::StatReactionValue[11], 2.5f);
    fileLines = {"21 fat morethan 100 FATMSG", "22 stam lessthan 10 STMSG",
                 "23 mus bogus 5 MUSMSG"};
    CStats::StatMessage[2].condition = 7; // must stay (quirk)
    CStats::LoadStatUpdateConditions();
    CHECK(CStats::TotalNumStatMessages == 3);
    CHECK(CStats::StatMessage[0].condition == 1 &&
          CStats::StatMessage[0].processed == 0);
    CHECK(CStats::StatMessage[1].condition == 0 &&
          CStats::StatMessage[1].processed == 1);
    CHECK(CStats::StatMessage[2].condition == 7);

    // Init
    Reset();
    fileLines = {};
    CStats::m_CycleSkillCounter = 77; // not reset (quirk)
    CStats::Init();
    CHECKF(CStats::StatTypesFloat[24], 569.0f);
    CHECKF(CStats::StatTypesFloat[22], 100.0f);
    CHECK(CStats::m_CycleSkillCounter == 77);
    CHECK(CStats::m_SprintStaminaCounter == 0);

    // ConstructStatLine: count + render (player list)
    Reset();
    const int32 total = CStats::ConstructStatLine(999, 0);
    CHECK(total > 10);
    CHECK(CStats::ConstructStatLine(0, 0) == 0);
    CHECK(GxtToString(gGxtString) == "STAT021");
    CHECK(GxtToString(gGxtString2) == "0"); // type 10
    CHECK(CStats::m_ThisStatIsABarChart == 21);
    // Misc category fallback
    CHECK(CStats::ConstructStatLine(999, 7) >= 0);

    // BuildStatLine modes
    Reset();
    int32 iv = 42;
    CStats::BuildStatLine(const_cast<char*>("LBL"), &iv, 0, nullptr, 0);
    CHECK(GxtToString(gGxtString) == "LBL");
    CHECK(GxtToString(gGxtString2) == "42");
    int32 mins = 3, secs = 7;
    CStats::BuildStatLine(const_cast<char*>("LBL"), &mins, 0, &secs, 1);
    CHECK(GxtToString(gGxtString2) == "3:07");
    float fv = 1.5f, fv2 = 2.5f;
    CStats::BuildStatLine(const_cast<char*>("LBL"), &fv, 3, &fv2, 0);
    CHECK(GxtToString(gGxtString2) == "$1.50 FEST_OO $2.50");
    CStats::BuildStatLine(nullptr, &iv, 0, nullptr, 0); // no crash

    // DisplayScriptStatUpdateMessage gates
    Reset();
    CStats::DisplayScriptStatUpdateMessage(1, 21, 0.5f);
    CHECK(statUpdateCount == 0); // value <= 1
    CStats::DisplayScriptStatUpdateMessage(1, 21, 5.0f);
    CHECK(statUpdateCount == 1 && suStat == 21 && suMax == 1000.0f);
    CStats::DisplayScriptStatUpdateMessage(1, 64, 0.5f);
    CHECK(suMax == 100.0f);
    CStats::DisplayScriptStatUpdateMessage(1, 999, 5.0f);
    CHECK(statUpdateCount == 2);
    CStats::SetStatValue(21, 1000.0f);
    CStats::DisplayScriptStatUpdateMessage(1, 21, 5.0f);
    CHECK(statUpdateCount == 2); // capped and full

    // Group members ladder
    Reset();
    CStats::StatTypesFloat[64] = 5;
    CHECK(CStats::FindMaxNumberOfGroupMembers() == 0);
    CStats::StatTypesFloat[64] = 100;
    CHECK(CStats::FindMaxNumberOfGroupMembers() == 3);
    CStats::StatTypesFloat[64] = 900;
    CHECK(CStats::FindMaxNumberOfGroupMembers() == 7);

    // Fat/muscle modifier
    Reset();
    CStats::StatTypesFloat[21] = 900;
    CHECKF(CStats::GetFatAndMuscleModifier(STAT_MODIFIER_CLIMB_HEIGHT),
           2.0f);
    CStats::StatTypesFloat[21] = 200;
    CStats::StatTypesFloat[23] = 50;
    CHECKF(CStats::GetFatAndMuscleModifier(STAT_MODIFIER_CLIMB_SPEED),
           1.0f);
    CStats::StatTypesFloat[22] = 1000;
    CHECKF(CStats::GetFatAndMuscleModifier(STAT_MODIFIER_SPRINT_ENERGY),
           3150.0f);
    CHECKF(CStats::GetFatAndMuscleModifier(static_cast<eStatModAbilities>(99)),
           1.0f);

    // Counter-driven updates
    Reset();
    stubTimerStep = 50.0f; // increment = 1000
    CStats::StatReactionValue[35] = 0.5f; // threshold 500
    CStats::StatReactionValue[2] = 5.0f;
    CStats::m_SprintStaminaCounter = 600;
    CStats::UpdateStatsWhenSprinting();
    CHECKF(CStats::StatTypesFloat[22], 5.0f);
    CHECK(CStats::m_SprintStaminaCounter == 0);
    CStats::UpdateStatsWhenSprinting(); // below threshold now
    CHECK(CStats::m_SprintStaminaCounter == 1000);

    // AddToHealth (incl. max=1.0 quirk)
    Reset();
    CStats::StatReactionValue[58] = 10.0f;
    CStats::StatReactionValue[11] = 5.0f;
    CStats::UpdateStatsAddToHealth(20);
    CHECKF(CStats::StatTypesFloat[24], 5.0f);
    CHECK(suStat == 24 && suMax == 1.0f);
    CHECK(CStats::m_AddToHealthCounter == 0);

    // Respawn
    Reset();
    CStats::StatReactionValue[57] = 2.0f;
    CStats::StatReactionValue[25] = 5.0f;
    CStats::StatTypesFloat[24] = 300.0f;
    CStats::UpdateStatsOnRespawn();
    CHECK(CStats::m_DeathCounter == 1);
    CStats::UpdateStatsOnRespawn();
    CStats::UpdateStatsOnRespawn();
    CStats::UpdateStatsOnRespawn(); // counter 3 > threshold 2
    CHECKF(CStats::StatTypesFloat[24], 305.0f);
    CHECK(CStats::m_DeathCounter == 0);

    // Respect / sex appeal basics
    Reset();
    CStats::UpdateRespectStat(1);
    CStats::StatTypesFloat[68] = 1000.0f; // 0.4*1000 = 400
    CStats::UpdateRespectStat(0);
    CHECK(CStats::StatTypesFloat[64] >= 400.0f);
    CStats::StatTypesFloat[80] = 1000.0f;
    CStats::UpdateSexAppealStat();
    CHECKF(CStats::StatTypesFloat[25], 500.0f);

    // Save/Load round trip (stat 176 folded into 177)
    Reset();
    CStats::SetStatValue(176, 30.0f);
    CStats::SetStatValue(21, 12.0f);
    CStats::StatMessage[0].processed = 1;
    saveBuffer.clear();
    CHECK(CStats::Save());
    CHECKF(CStats::GetStatValue(176), 0.0f);
    CHECKF(CStats::GetStatValue(177), 30.0f);
    Reset();
    loadPos = 0;
    CHECK(CStats::Load());
    CHECKF(CStats::StatTypesFloat[21], 12.0f);
    CHECK(CStats::StatMessage[0].processed == 1);
    CHECK(loadPos == saveBuffer.size());

    if (failures == 0)
        std::printf("test_stats: all checks passed\n");
    return failures ? 1 : 0;
}
