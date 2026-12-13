// Host tests for CPopCycle (reversed, not verified on device).
// Stubs first: already-reversed symbols weak, the rest strong.
#include "../source/game/Peds/PopCycle.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %d %s\n", __LINE__, #cond); failures++; } } while (0)
#define CHECKF(a, b) CHECK(std::fabs((a) - (b)) < 1e-5f)

// ---- fake state ----
static char fakeLine[512] = "";
static int fakeLineCalls = 0;
static const char* fakePrefix[2] = {nullptr, nullptr};
static float fakePos[3] = {0, 0, 0};
static uint8 fakeZoneInfo[0x11];
static uint8 fakeZoneArray[4][0x11];
static bool fakeMission = false, fakeFrenzy = false, fakeRiots = false;
static bool fakeGangWar = false;
static uint8 fakePed[0x800];
static uint8 fakeVeh[0x100];
static int32 fakePoliceModel = 280, fakeGangModel = 105;
static int32 fakeCivModel = 7;
static uint8 fakeModelInfo[20000][0x80];
static void* fakeModelPtrs[20000];

// ---- stubs (weak = already reversed elsewhere) ----
#define WSTUB __attribute__((weak))
extern "C" {
WSTUB void stub_SetDir(const char*) __asm__("_ZN8CFileMgr6SetDirEPKc");
WSTUB void stub_SetDir(const char*) {}
WSTUB unsigned long long stub_OpenFile(const char*, const char*)
    __asm__("_ZN8CFileMgr8OpenFileEPKcS1_");
WSTUB unsigned long long stub_OpenFile(const char*, const char*) { return 1; }
WSTUB int stub_CloseFile(unsigned long long)
    __asm__("_ZN8CFileMgr9CloseFileEy");
WSTUB int stub_CloseFile(unsigned long long) { return 0; }
WSTUB char* stub_LoadLine(unsigned long long)
    __asm__("_ZN11CFileLoader8LoadLineEy");
WSTUB char* stub_LoadLine(unsigned long long) {
    if (fakeLineCalls < 2 && fakePrefix[fakeLineCalls])
        return const_cast<char*>(fakePrefix[fakeLineCalls++]);
    fakeLineCalls++;
    return fakeLine;
}
WSTUB bool stub_GangWarFighting() __asm__("_ZN9CGangWars22GangWarFightingGoingOnEv");
WSTUB bool stub_GangWarFighting() { return fakeGangWar; }
WSTUB bool stub_LaRiots() __asm__("_ZN10CGameLogic17LaRiotsActiveHereEv");
WSTUB bool stub_LaRiots() { return fakeRiots; }
WSTUB bool stub_OnMission() __asm__("_ZN11CTheScripts18IsPlayerOnAMissionEv");
WSTUB bool stub_OnMission() { return fakeMission; }
WSTUB void* stub_GetZoneInfo(const void*, void**)
    __asm__("_ZN9CTheZones11GetZoneInfoEPK7CVectorPP5CZone");
WSTUB void* stub_GetZoneInfo(const void*, void**) { return fakeZoneInfo; }
WSTUB int stub_PoliceOcc() __asm__("_ZN11CPopulation25ChoosePolicePedOccupationEv");
WSTUB int stub_PoliceOcc() { return fakePoliceModel; }
WSTUB int stub_GangOcc(int) __asm__("_ZN11CPopulation20ChooseGangOccupationEi");
WSTUB int stub_GangOcc(int) { return fakeGangModel; }
WSTUB int stub_CivOcc(bool, bool, int, int, int, bool, bool, bool, char*)
    __asm__("_ZN11CPopulation24ChooseCivilianOccupationEbbiiibbbPc");
WSTUB int stub_CivOcc(bool, bool, int, int, int, bool, bool, bool, char*) {
    return fakeCivModel;
}
// strong: not reversed yet
float* stub_Centre(int) __asm__("_Z23FindPlayerCentreOfWorldi");
float* stub_Centre(int) { return fakePos; }
void* stub_FindPed(int) __asm__("_Z13FindPlayerPedi");
void* stub_FindPed(int) { return fakePed; }
bool stub_Frenzy() __asm__("_ZN7CDarkel13FrenzyOnGoingEv");
bool stub_Frenzy() { return fakeFrenzy; }
} // extern "C"

uint8 stub_CurrentDay __asm__("_ZN6CClock10CurrentDayE") WSTUB;
uint8 stub_ClockHours __asm__("_ZN6CClock18ms_nGameClockHoursE") WSTUB;
uint8 stub_PlayerInFocus __asm__("_ZN6CWorld13PlayerInFocusE") WSTUB;
bool stub_bGangWarsActive __asm__("_ZN9CGangWars15bGangWarsActiveE") WSTUB;
uint32 stub_TimeMs __asm__("_ZN6CTimer22m_snTimeInMillisecondsE") WSTUB;
uint32 stub_PrevTimeMs
    __asm__("_ZN6CTimer30m_snPreviousTimeInMillisecondsE") WSTUB;
uint8 stub_Cheats[0x100] __asm__("_ZN6CCheat15m_aCheatsActiveE") WSTUB;
uint8 stub_ZoneArray[4][0x11]
    __asm__("_ZN9CTheZones13ZoneInfoArrayE") WSTUB;
uint16 stub_TotalZones
    __asm__("_ZN9CTheZones22TotalNumberOfZoneInfosE") WSTUB;
int32 stub_PedsLoaded[8] __asm__("_ZN10CStreaming13ms_pedsLoadedE") WSTUB;
int32 stub_NextPed[18]
    __asm__("_ZN10CStreaming25ms_NextPedToLoadFromGroupE") WSTUB;
uint8 stub_InfoForModel[20000 * 20]
    __asm__("_ZN10CStreaming16ms_aInfoForModelE") WSTUB;
void* stub_ModelPtrs[20000]
    __asm__("_ZN10CModelInfo16ms_modelInfoPtrsE") WSTUB;
int32 stub_NumGang[10] __asm__("_ZN11CPopulation11ms_nNumGangE") WSTUB;
int32 stub_NumDealers __asm__("_ZN11CPopulation14ms_nNumDealersE") WSTUB;
int32 stub_NumCop __asm__("_ZN11CPopulation10ms_nNumCopE") WSTUB;
int32 stub_NumCivMale __asm__("_ZN11CPopulation14ms_nNumCivMaleE") WSTUB;
int32 stub_NumCivFemale
    __asm__("_ZN11CPopulation16ms_nNumCivFemaleE") WSTUB;
uint8 stub_bPolice __asm__("_ZN11CPopulation16bInPoliceStationE") WSTUB;
uint8 stub_DontGang
    __asm__("_ZN11CPopulation30m_bDontCreateRandomGangMembersE") WSTUB;
uint8 stub_OnlyGang
    __asm__("_ZN11CPopulation30m_bOnlyCreateRandomGangMembersE") WSTUB;
uint8 stub_DontCops
    __asm__("_ZN11CPopulation23m_bDontCreateRandomCopsE") WSTUB;
int32 stub_WorldZone __asm__("_ZN11CPopulation16CurrentWorldZoneE") WSTUB;
int32 stub_Translation[33][3]
    __asm__("_ZN11CPopulation18m_TranslationArrayE") WSTUB;
uint16 stub_PedGroups[57][21]
    __asm__("_ZN11CPopulation11m_PedGroupsE") WSTUB;
int16 stub_NumInGroup[57]
    __asm__("_ZN11CPopulation17m_nNumPedsInGroupE") WSTUB;
// strong variables
float stub_Rain __asm__("_ZN8CWeather4RainE");
uint32 stub_CurrArea __asm__("_ZN5CGame8currAreaE");
float stub_DNParam
    __asm__("_ZN25CCustomBuildingDNPipeline17m_fDNBalanceParamE");
float gfLaRiotsLightMult = 1.0f;

static void SetZone(uint8 gang, uint8 dealer, uint8 typeByte, uint8 race) {
    std::memset(fakeZoneInfo, 0, sizeof(fakeZoneInfo));
    for (int i = 0; i < 10; i++) fakeZoneInfo[i] = gang;
    fakeZoneInfo[0xA] = dealer;
    fakeZoneInfo[0xF] = typeByte;
    fakeZoneInfo[0x10] = race;
    CPopCycle::m_pCurrZoneInfo = reinterpret_cast<CZoneInfo*>(fakeZoneInfo);
}

int main() {
    for (int i = 0; i < 20000; i++) {
        fakeModelPtrs[i] = fakeModelInfo[i];
        stub_ModelPtrs[i] = fakeModelInfo[i];
    }
    // ---- Initialise: comment/empty skipped, normalisation ----
    std::strcpy(fakeLine,
                "10 20 30 40 50 60 1 1 1 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0");
    fakePrefix[0] = "/ comment";
    fakePrefix[1] = "";
    fakeLineCalls = 0;
    CPopCycle::Initialise();
    CHECK(CPopCycle::m_nMaxNumPeds[0][0][0] == 10);
    CHECK(CPopCycle::m_nMaxNumCars[11][1][19] == 20);
    CHECK(CPopCycle::m_nPercOther[5][1][7] == 60);
    // 1,1,1 -> 33,33,34 (remainder to last largest)
    CHECK(CPopCycle::m_nPercTypeGroup[0][0][0][0] == 33);
    CHECK(CPopCycle::m_nPercTypeGroup[0][0][0][2] == 34);
    CHECK(CPopCycle::m_nCurrentZoneType == -1);
    CHECK(CPopCycle::m_pCurrZoneInfo == nullptr);
    // sum 0 -> entry 17 = 100
    std::strcpy(fakeLine, "0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0");
    fakePrefix[0] = fakePrefix[1] = nullptr;
    fakeLineCalls = 99;
    CPopCycle::Initialise();
    CHECK(CPopCycle::m_nPercTypeGroup[3][1][9][17] == 100);
    CHECK(CPopCycle::m_nPercTypeGroup[3][1][9][0] == 0);

    // ---- getters / percentages / dodgyness / gang area ----
    CPopCycle::m_nCurrentTimeIndex = 2;
    CPopCycle::m_nCurrentTimeOfWeek = 1;
    CPopCycle::m_nCurrentZoneType = 3;
    CPopCycle::m_nPercDealers[2][1][3] = 10;
    CPopCycle::m_nPercGang[2][1][3] = 20;
    CPopCycle::m_nPercCops[2][1][3] = 30;
    CPopCycle::m_nPercOther[2][1][3] = 40;
    CPopCycle::m_nMaxNumPeds[2][1][3] = 25;
    CPopCycle::m_nMaxNumCars[2][1][3] = 12;
    CPopCycle::m_nPercTypeGroup[2][1][3][4] = 77;
    CHECK(CPopCycle::GetCurrentPercDealers() == 10);
    CHECK(CPopCycle::GetCurrentPercGangs() == 20);
    CHECK(CPopCycle::GetCurrentPercCops() == 30);
    CHECK(CPopCycle::GetCurrentPercOther_Cars() == 40);
    CHECK(CPopCycle::GetCurrentMaxNumPeds() == 25);
    CHECK(CPopCycle::GetCurrentMaxNumCars() == 12);
    CHECK(CPopCycle::GetCurrentPercTypeGroup(4) == 77);
    stub_Rain = 0.25f; // factor 1-0.8*0.5=0.6
    CHECK(CPopCycle::GetCurrentPercOther_Peds() == 24);
    fakeFrenzy = true;
    CHECK(CPopCycle::GetCurrentPercOther_Peds() == 40);
    fakeFrenzy = false;
    fakeMission = true;
    fakePed[0x585] = 1;
    *reinterpret_cast<uint8**>(fakePed + 0x708) = fakeVeh;
    *reinterpret_cast<int16*>(fakeVeh + 0x32) = 420;
    CHECK(CPopCycle::GetCurrentPercOther_Peds() == 40);
    fakeMission = false;

    SetZone(2, 5, 3, 0); // gangSum 20, dealer 5
    stub_Rain = 0.0f;
    gfLaRiotsLightMult = 0.5f;
    CPopCycle::UpdatePercentages();
    CHECKF(CPopCycle::m_fPercDealers, 0.05f);
    CHECKF(CPopCycle::m_fPercGangs, 0.2f);
    CHECKF(CPopCycle::m_fPercCops, 0.1f); // type3: max(0.3-0.2,0.03)=0.1
    CHECKF(CPopCycle::m_fPercOther, 0.65f);
    CHECKF(CPopCycle::m_NumOther_Peds, 0.65f * 40 * 0.01f * 25);
    CHECKF(gfLaRiotsLightMult, 0.51f); // no riots: +0.01
    // zone type 4 mask: cops floor 0.1 even if computed lower
    SetZone(4, 0, 4, 0); // gangs 0.4, cops max(0.3-0.4,0.03)=0.03 -> 0.1
    CPopCycle::UpdatePercentages();
    CHECKF(CPopCycle::m_fPercCops, 0.1f);
    // zone type 8 mask: cops 0
    SetZone(4, 0, 8, 0);
    CPopCycle::UpdatePercentages();
    CHECKF(CPopCycle::m_fPercCops, 0.0f);
    // riots: maxPeds floor 20 already 25; cars *0.75; light mult down
    fakeRiots = true;
    stub_DNParam = 0.0f;
    gfLaRiotsLightMult = 0.61f;
    SetZone(2, 5, 3, 0);
    CPopCycle::UpdatePercentages();
    CHECKF(gfLaRiotsLightMult, 0.6f);
    CHECKF(CPopCycle::m_NumOther_Cars, 0.65f * 40 * 0.01f * 12 * 0.75f);
    fakeRiots = false;

    SetZone(3, 10, 0, 0);
    CPopCycle::UpdateAreaDodgyness();
    CHECKF(CPopCycle::m_fCurrentZoneDodgyness, 0.7f + 0.3f);
    CPopCycle::UpdateIsGangArea();
    CHECK(CPopCycle::m_bCurrentZoneIsGangArea); // 30 > 20
    SetZone(2, 0, 0, 0);
    CPopCycle::UpdateIsGangArea();
    CHECK(!CPopCycle::m_bCurrentZoneIsGangArea); // 20 not > 20
    CPopCycle::Display();

    // ---- PlayerKilledADealer ----
    SetZone(0, 2, 0, 0);
    CPopCycle::PlayerKilledADealer();
    CHECK(fakeZoneInfo[0xA] == 1);
    fakeZoneInfo[0xA] = 0;
    CPopCycle::PlayerKilledADealer();
    CHECK(fakeZoneInfo[0xA] == 0);
    CPopCycle::m_pCurrZoneInfo = nullptr;
    CPopCycle::PlayerKilledADealer(); // no crash

    // ---- PickGang ----
    SetZone(0, 0, 0, 0);
    CHECK(CPopCycle::PickGangToCreateMembersOf() == 0);
    fakeZoneInfo[3] = 10;
    CPopCycle::m_NumGangs_Peds = 10.0f;
    std::memset(stub_NumGang, 0, sizeof(stub_NumGang));
    CHECK(CPopCycle::PickGangToCreateMembersOf() == 10);
    stub_Cheats[0x33] = 1;
    std::srand(42);
    int expected = 7 + int((std::rand() & 0xFFFF) * 0x1p-16f * 8.0f);
    std::srand(42);
    CHECK(CPopCycle::PickGangToCreateMembersOf() == expected);
    stub_Cheats[0x33] = 0;

    // ---- UpdateDealerStrengths ----
    std::memcpy(stub_ZoneArray, fakeZoneArray, sizeof(stub_ZoneArray));
    std::memset(stub_ZoneArray, 0, sizeof(stub_ZoneArray));
    stub_TotalZones = 2;
    stub_bGangWarsActive = true;
    stub_TimeMs = 120000;
    stub_PrevTimeMs = 60000;
    stub_ZoneArray[0][2] = 11; // not skipped
    stub_ZoneArray[1][0] = 0;  // skipped (weak 0/1, gang2 < 11)
    std::srand(1);
    CPopCycle::UpdateDealerStrengths();
    CHECK(stub_ZoneArray[1][0xA] == 0);
    stub_PrevTimeMs = 119999; // same minute as 120000? 1 vs 2: no
    stub_TimeMs = 60000;
    stub_PrevTimeMs = 61000; // same minute: no change
    uint8 before = stub_ZoneArray[0][0xA];
    CPopCycle::UpdateDealerStrengths();
    CHECK(stub_ZoneArray[0][0xA] == before);

    // ---- groups: IsPedInGroup / Appropriate / Acceptable / PickMI ----
    std::memset(stub_Translation, 0, sizeof(stub_Translation));
    std::memset(stub_PedGroups, 0, sizeof(stub_PedGroups));
    std::memset(stub_NumInGroup, 0, sizeof(stub_NumInGroup));
    stub_Translation[5][0] = 10;
    stub_Translation[5][1] = 11;
    stub_Translation[5][2] = 12;
    stub_NumInGroup[11] = 2;
    stub_PedGroups[11][0] = 100;
    stub_PedGroups[11][1] = 101;
    CHECK(CPopCycle::IsPedInGroup(101, 5));
    CHECK(!CPopCycle::IsPedInGroup(102, 5));

    CPopCycle::m_nCurrentTimeIndex = 0;
    CPopCycle::m_nCurrentTimeOfWeek = 0;
    std::memset(CPopCycle::m_nPercTypeGroup, 0,
                sizeof(CPopCycle::m_nPercTypeGroup));
    CPopCycle::m_nPercTypeGroup[0][0][3][5] = 100;
    stub_WorldZone = 1;
    SetZone(0, 0, 3, 0x1); // race mask bit0
    fakeModelInfo[101][0x6A] = 1; // race1 ok
    fakeModelInfo[100][0x6A] = 2; // race2 not in mask
    CHECK(CPopCycle::IsPedAppropriateForCurrentZone(101));
    CHECK(!CPopCycle::IsPedAppropriateForCurrentZone(100));
    CHECK(CPopCycle::PedIsAcceptableInCurrentZone(101));
    CHECK(!CPopCycle::PedIsAcceptableInCurrentZone(100));
    stub_Cheats[0x2F] = 1;
    CHECK(CPopCycle::PedIsAcceptableInCurrentZone(100));
    stub_Cheats[0x2F] = 0;
    CPopCycle::m_pCurrZoneInfo = nullptr;
    CHECK(!CPopCycle::PedIsAcceptableInCurrentZone(101));
    SetZone(0, 0, 3, 0x1);

    // PickPedMI: group5 -> translation[5][1]=11, members 100,101;
    // 100 race-blocked, 101 returned. NextPed cycles.
    std::memset(stub_PedsLoaded, -1, sizeof(stub_PedsLoaded));
    std::memset(stub_NextPed, 0, sizeof(stub_NextPed));
    std::srand(7);
    CHECK(CPopCycle::PickPedMIToStreamInForCurrentZone() == 101);
    // PickARandomGroup: perc[5]=100 but groups 0..4 are 0;
    // r<=0 picks 0, else walks to 5.
    std::srand(7);
    int r = int((std::rand() & 0xFFFF) * 0x1p-16f * 100.0f);
    std::srand(7);
    CHECK(CPopCycle::PickARandomGroupOfOtherPeds() == (r <= 0 ? 0 : 5));

    // ---- FindNewPedType ----
    ePedType type;
    int32 model;
    SetZone(0, 0, 3, 0);
    stub_bPolice = 0;
    stub_DontGang = stub_OnlyGang = stub_DontCops = 0;
    fakeGangWar = false;
    stub_CurrArea = 0;
    // cops win
    CPopCycle::m_NumDealers_Peds = 0;
    CPopCycle::m_NumGangs_Peds = 0;
    CPopCycle::m_NumCops_Peds = 10;
    CPopCycle::m_NumOther_Peds = 0;
    stub_NumCop = 0;
    stub_NumDealers = 0;
    std::memset(stub_NumGang, 0, sizeof(stub_NumGang));
    stub_NumCivMale = stub_NumCivFemale = 0;
    std::srand(3);
    CHECK(CPopCycle::FindNewPedType(&type, &model, false, false));
    CHECK(type == 6 && model == fakePoliceModel);
    // bNoCops zone byte suppresses cops -> nothing needed
    SetZone(0, 0, 3 | 0x80, 0);
    CPopCycle::m_NumCops_Peds = 10;
    std::srand(3);
    CHECK(!CPopCycle::FindNewPedType(&type, &model, false, false));
    // civilian win, model 7 rejected
    SetZone(0, 0, 3, 0);
    CPopCycle::m_NumCops_Peds = 0;
    CPopCycle::m_NumOther_Peds = 10;
    fakeCivModel = 7;
    std::srand(3);
    CHECK(!CPopCycle::FindNewPedType(&type, &model, false, false));
    fakeCivModel = 55;
    *reinterpret_cast<int32*>(fakeModelInfo[55] + 0x54) = 4;
    std::srand(3);
    CHECK(CPopCycle::FindNewPedType(&type, &model, false, false));
    CHECK(type == 4 && model == 55);
    // gang win
    CPopCycle::m_NumOther_Peds = 0;
    CPopCycle::m_NumGangs_Peds = 10;
    SetZone(0, 0, 3, 0);
    fakeZoneInfo[0] = 10;
    std::srand(3);
    CHECK(CPopCycle::FindNewPedType(&type, &model, false, false));
    CHECK(type == 7 && model == fakeGangModel);
    // dealer win: group 28 -> translation 20, last loaded wins
    CPopCycle::m_NumGangs_Peds = 0;
    CPopCycle::m_NumDealers_Peds = 10;
    stub_Translation[28][0] = 20;
    stub_NumInGroup[20] = 3;
    stub_PedGroups[20][0] = 200;
    stub_PedGroups[20][1] = 201;
    stub_PedGroups[20][2] = 202;
    std::memset(stub_InfoForModel, 0, sizeof(stub_InfoForModel));
    stub_InfoForModel[200 * 20 + 0x10] = 1;
    stub_InfoForModel[202 * 20 + 0x10] = 1;
    std::srand(3);
    CHECK(CPopCycle::FindNewPedType(&type, &model, false, false));
    CHECK(type == 17 && model == 202);
    // police station shortcut
    stub_bPolice = 1;
    std::srand(0);
    // find a seed whose first rand16 gives r<=69
    for (int seed = 0;; seed++) {
        std::srand(seed);
        if (int((std::rand() & 0xFFFF) * 0x1p-16f * 100.0f) <= 69) {
            std::srand(seed);
            break;
        }
    }
    CHECK(CPopCycle::FindNewPedType(&type, &model, false, false));
    CHECK(type == 6);
    stub_bPolice = 0;
    CPopCycle::m_pCurrZoneInfo = nullptr;
    CHECK(!CPopCycle::FindNewPedType(&type, &model, false, false));

    // ---- Update: day switch + stale zone quirk ----
    SetZone(1, 1, 6, 0);
    stub_CurrentDay = 9; // invalid: reset to 0, week stale
    CPopCycle::m_nCurrentTimeOfWeek = 1;
    stub_ClockHours = 13;
    fakePos[1] = 1000.0f; // y>=950 and zone exists: keep stale
    CPopCycle::m_nCurrentZoneType = 3;
    stub_bGangWarsActive = false;
    CPopCycle::Update();
    CHECK(stub_CurrentDay == 0);
    CHECK(CPopCycle::m_nCurrentTimeOfWeek == 1);
    CHECK(CPopCycle::m_nCurrentTimeIndex == 6);
    CHECK(CPopCycle::m_nCurrentZoneType == 3);
    stub_CurrentDay = 6;
    stub_ClockHours = 20;
    fakePos[1] = 0.0f; // refresh zone
    CPopCycle::Update();
    CHECK(CPopCycle::m_nCurrentTimeOfWeek == 1);
    CHECK(CPopCycle::m_nCurrentZoneType == 6);
    stub_CurrentDay = 1;
    stub_ClockHours = 20;
    CPopCycle::Update();
    CHECK(CPopCycle::m_nCurrentTimeOfWeek == 0); // day1: hours<20
    stub_CurrentDay = 3;
    CPopCycle::Update();
    CHECK(CPopCycle::m_nCurrentTimeOfWeek == 0);

    std::printf(failures ? "%d FAILURES\n" : "ALL OK\n", failures);
    return failures != 0;
}
