// Host tests for CWanted (reversed, NOT verified on device).
// All external symbols Wanted.cpp needs are stubbed here only.
// Stubs for symbols already reversed in this repo are weak
// (attribute in front); the rest are strong.
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "../source/game/Core/Wanted.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

template <typename T>
static T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}

// ---- fake state ------------------------------------------------------
alignas(16) static char g_playerPed[0x1000];
alignas(16) static char g_vehicle[0x1000];
static CVector g_playerCoors(0.0f, 0.0f, 0.0f);
static void* g_playerVehicle = nullptr;
static CWanted* g_playerWanted = nullptr;
static bool g_lawVehicle = false;
static bool g_gangWar = false;
static int g_gangWarCalls = 0;
static int g_forbiddenCalls = 0;
static float g_statRecord[256] = {};
static float g_statValue[256] = {};
static float g_statIncrement[256] = {};
static int g_scannerCalls = 0;
static int g_scannerEvent = -1;
static int g_scannerCrime = -1;

struct FakePool {
    void* objects;
    int8* flags;
    int32 size;
    int32 pad;
};
static FakePool g_pedPool{nullptr, nullptr, 0, 0};
static FakePool g_vehiclePool{nullptr, nullptr, 0, 0};
alignas(16) static char g_pedArena[0x9C8 * 4];
alignas(16) static char g_vehicleArena[0xC68 * 4];
static int8 g_pedFlags[4];
static int8 g_vehicleFlags[4];

// ---- data stubs ------------------------------------------------------
// Weak: reversed in Timer.cpp / Cheat.cpp.
__attribute__((weak)) extern uint32 stub_timeMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
__attribute__((weak)) uint32 stub_timeMs = 0;
__attribute__((weak)) extern uint8 stub_cheats[]
    asm("_ZN6CCheat15m_aCheatsActiveE");
__attribute__((weak)) uint8 stub_cheats[128] = {};
// Strong: not yet reversed.
extern uint16 stub_darkel asm("_ZN7CDarkel6StatusE");
uint16 stub_darkel = 0;
extern uint16 stub_weatherRegion asm("_ZN8CWeather13WeatherRegionE");
uint16 stub_weatherRegion = 0;
extern int32 stub_currArea asm("_ZN5CGame8currAreaE");
int32 stub_currArea = 0;
extern void* stub_pPedPool asm("_ZN6CPools11ms_pPedPoolE");
void* stub_pPedPool = &g_pedPool;
extern void* stub_pVehiclePool asm("_ZN6CPools15ms_pVehiclePoolE");
void* stub_pVehiclePool = &g_vehiclePool;

// ---- function stubs --------------------------------------------------
#define STUB(name, mangled) extern "C" name asm(mangled); name
#define WSTUB(name, mangled) \
    extern "C" name asm(mangled); \
    __attribute__((weak)) name

// Weak: reversed in Stats.cpp / GangWars.cpp / Ped.cpp / Vehicle.cpp.
WSTUB(void stub_SetNewRecordStat(uint16 stat, float value),
      "_ZN6CStats16SetNewRecordStatEtf") {
    g_statRecord[stat] = value;
}
WSTUB(void stub_SetStatValue(uint16 stat, float value),
      "_ZN6CStats12SetStatValueEtf") {
    g_statValue[stat] = value;
}
WSTUB(void stub_IncrementStat(uint16 stat, float value),
      "_ZN6CStats13IncrementStatEtf") {
    g_statIncrement[stat] += value;
}
WSTUB(bool stub_GangWarFighting(), "_ZN9CGangWars22GangWarFightingGoingOnEv") {
    ++g_gangWarCalls;
    return g_gangWar;
}
WSTUB(bool stub_IsAlive(const void* ped), "_ZNK4CPed7IsAliveEv") {
    return At<uint8>(const_cast<void*>(ped), 0x7FF) != 0;
}
WSTUB(bool stub_IsLawVehicle(const void*),
      "_ZNK8CVehicle23IsLawEnforcementVehicleEv") {
    return g_lawVehicle;
}
// Strong: not yet reversed.
STUB(void* stub_FindPlayerPed(int), "_Z13FindPlayerPedi") {
    return g_playerPed;
}
STUB(CVector stub_FindPlayerCoors(int), "_Z15FindPlayerCoorsi") {
    return g_playerCoors;
}
STUB(void* stub_FindPlayerVehicle(int, bool), "_Z17FindPlayerVehicleib") {
    return g_playerVehicle;
}
STUB(CWanted* stub_FindPlayerWanted(int), "_Z16FindPlayerWantedi") {
    return g_playerWanted;
}
STUB(void stub_SetForbidden(bool),
     "_ZN10CGameLogic43SetPlayerWantedLevelForForbiddenTerritoriesEb") {
    ++g_forbiddenCalls;
}
STUB(void stub_ScannerAdd(void*, int event, int crime, const CVector*),
     "_ZN27CAEPoliceScannerAudioEntity13AddAudioEventEi10eCrimeTypeRK7CVector") {
    ++g_scannerCalls;
    g_scannerEvent = event;
    g_scannerCrime = crime;
}

static void ResetState() {
    stub_timeMs = 0;
    std::memset(stub_cheats, 0, sizeof(stub_cheats));
    stub_darkel = 0;
    stub_weatherRegion = 0;
    stub_currArea = 0;
    g_playerVehicle = nullptr;
    g_playerWanted = nullptr;
    g_lawVehicle = false;
    g_gangWar = false;
    g_gangWarCalls = 0;
    g_forbiddenCalls = 0;
    g_scannerCalls = 0;
    std::memset(g_statRecord, 0, sizeof(g_statRecord));
    std::memset(g_statValue, 0, sizeof(g_statValue));
    std::memset(g_statIncrement, 0, sizeof(g_statIncrement));
    std::memset(g_playerPed, 0, sizeof(g_playerPed));
    std::memset(g_vehicle, 0, sizeof(g_vehicle));
    CWanted::InitialiseStaticVariables();
}

static void SetPos(void* entity, float x, float y, float z) {
    At<void*>(entity, 0x18) = nullptr;
    At<CVector>(entity, 0x8) = CVector(x, y, z);
    At<uint8>(entity, 0x7FF) = 1;  // alive marker for the stub
}

int main() {
    CWanted w;
    std::memset(static_cast<void*>(&w), 0xFF, sizeof(w));
    w.m_PoliceBackOff = 1;
    w.current_chase_time = 77;
    w.Initialise();
    CHECK(w.m_nWantedLevel == 0 && w.m_fMultiplier == 1.0f);
    CHECK(w.m_PoliceBackOff == 1);        // kept (flags &= 0xC0)
    CHECK(w.m_EverybodyBackOff == 0);
    CHECK(w.current_chase_time == 77);    // untouched quirk
    CHECK(w.CrimesBeingQd[0].CrimeType == CRIME_NONE);
    CHECK(w.m_pCopsInPursuit[0] == nullptr);
    CHECK(!w.m_bStoredPoliceBackOff);
    w.ResetPolicePursuit();  // empty

    ResetState();
    CHECK(CWanted::MaximumWantedLevel == WANTED_LEVEL6);
    CHECK(CWanted::nMaximumWantedLevel == 9200);  // quirk vs table
    CHECK(!CWanted::bUseNewsHeliInAdditionToPolice);

    // UpdateWantedLevel thresholds + stat delta.
    w.Initialise(); w.m_PoliceBackOff = 0; w.m_PoliceBackOffGarage = 0;
    w.m_PoliceBackOff = 0; w.m_PoliceBackOffGarage = 0;
    w.m_nWantedLevel = 49;
    w.UpdateWantedLevel();
    CHECK(w.m_WantedLevel == WANTED_CLEAN);
    w.m_nWantedLevel = 50;
    stub_timeMs = 1234;
    w.UpdateWantedLevel();
    CHECK(w.m_WantedLevel == WANTED_LEVEL1);
    CHECK(w.m_nMaxCopsInPursuit == 1 && w.m_nMaxCopCarsInPursuit == 1);
    CHECK(w.m_LastTimeWantedLevelChanged == 1234);
    CHECK(g_statIncrement[131] == 1.0f);
    w.m_nWantedLevel = 4600;
    w.UpdateWantedLevel();
    CHECK(w.m_WantedLevel == WANTED_LEVEL6);
    CHECK(w.m_nChanceOnRoadBlock == 30 && w.m_nMaxCopsInPursuit == 10);
    CHECK(g_statIncrement[131] == 6.0f);
    w.m_nWantedLevel = 99999;  // capped by nMaximumWantedLevel
    w.UpdateWantedLevel();
    CHECK(w.m_nWantedLevel == 9200);
    w.m_nWantedLevel = 0;
    w.m_WantedLevel = WANTED_LEVEL1;
    w.UpdateWantedLevel();
    CHECK(g_statIncrement[132] == 1.0f);  // dropped 1 -> clean
    // PoliceBackOff zeroes the maxima.
    w.m_nWantedLevel = 1200;
    w.m_EverybodyBackOff = 1;
    w.UpdateWantedLevel();
    CHECK(w.m_WantedLevel == WANTED_LEVEL4);
    CHECK(w.m_nMaxCopsInPursuit == 0 && w.m_nChanceOnRoadBlock == 0);
    w.m_EverybodyBackOff = 0;

    // Are*Required exact-level quirk + helis.
    w.m_WantedLevel = WANTED_LEVEL6;
    CHECK(w.AreArmyRequired() && !w.AreSwatRequired());
    CHECK(w.AreMiamiViceRequired());
    CHECK(w.NumOfHelisRequired() == 2);
    w.m_WantedLevel = WANTED_LEVEL3;
    CHECK(w.NumOfHelisRequired() == 1);
    w.m_WantedLevel = WANTED_LEVEL2;
    CHECK(w.NumOfHelisRequired() == 0 && !w.AreMiamiViceRequired());
    w.m_swatRequired = 1;
    CHECK(w.AreSwatRequired());
    w.m_PoliceBackOff = 1;
    w.m_WantedLevel = WANTED_LEVEL4;
    CHECK(w.NumOfHelisRequired() == 0);
    w.m_PoliceBackOff = 0; w.m_PoliceBackOffGarage = 0;
    w.m_swatRequired = 0;

    // Crime queue: add, duplicate, reported, full.
    ResetState();
    w.Initialise(); w.m_PoliceBackOff = 0; w.m_PoliceBackOffGarage = 0;
    stub_timeMs = 1000;
    CHECK(!w.AddCrimeToQ(CRIME_HIT_PED, 42, CVector(1, 2, 3),
                         false, false));
    CHECK(w.CrimesBeingQd[0].CrimeType == CRIME_HIT_PED);
    CHECK(w.CrimesBeingQd[0].TimeOfQing == 1000);
    CHECK(!w.AddCrimeToQ(CRIME_HIT_PED, 42, CVector(), false, false));
    CHECK(!w.AddCrimeToQ(CRIME_HIT_PED, 42, CVector(), true, false));
    CHECK(w.CrimesBeingQd[0].bAlreadyReported);
    CHECK(w.AddCrimeToQ(CRIME_HIT_PED, 42, CVector(), false, false));
    w.ClearQdCrimes();
    CHECK(w.CrimesBeingQd[0].CrimeType == CRIME_NONE);
    CHECK(w.CrimesBeingQd[0].CrimeID == 42);  // rest kept
    for (int i = 0; i < 16; ++i)
        w.RegisterCrime(CRIME_STEAL_CAR, CVector(), 100 + i, false);
    CHECK(!w.AddCrimeToQ(CRIME_STEAL_CAR, 999, CVector(), false,
                         false));  // full, dropped
    CHECK(w.CrimesBeingQd[15].CrimeID == 115);

    // UpdateCrimesQ: report after 500ms, expire after 10000ms.
    ResetState();
    w.Initialise(); w.m_PoliceBackOff = 0; w.m_PoliceBackOffGarage = 0;
    stub_timeMs = 0;
    w.RegisterCrime(CRIME_HIT_COP, CVector(), 7, false);
    stub_timeMs = 500;
    w.UpdateCrimesQ();
    CHECK(w.m_nWantedLevel == 0);  // not yet (strict >)
    stub_timeMs = 501;
    w.UpdateCrimesQ();
    CHECK(w.m_nWantedLevel == 45);  // CRIME_HIT_COP value
    CHECK(w.CrimesBeingQd[0].bAlreadyReported);
    stub_timeMs = 10001;
    w.UpdateCrimesQ();
    CHECK(w.CrimesBeingQd[0].CrimeType == CRIME_NONE);

    // ReportCrimeNow modifiers.
    ResetState();
    w.Initialise(); w.m_PoliceBackOff = 0; w.m_PoliceBackOffGarage = 0;
    w.ReportCrimeNow(CRIME_DESTROY_HELI, CVector(), false);
    CHECK(w.m_nWantedLevel == 400);
    CHECK(w.m_WantedLevel == WANTED_LEVEL2);
    CHECK(g_scannerCalls == 1 && g_scannerEvent == 164);
    CHECK(g_scannerCrime == CRIME_DESTROY_HELI);
    CHECK(g_gangWarCalls == 2);  // called twice quirk
    w.ReportCrimeNow(CRIME_HIT_PED, CVector(), true);
    CHECK(w.m_nWantedLevel == 401);  // 5 * 0.333 truncated
    stub_darkel = 1;
    w.ReportCrimeNow(CRIME_HIT_COP, CVector(), false);
    CHECK(w.m_nWantedLevel == 414);  // 45 * 0.3 = 13.5
    stub_darkel = 0;
    g_gangWar = true;
    w.ReportCrimeNow(CRIME_HIT_COP, CVector(), false);
    CHECK(w.m_nWantedLevel == 414);
    g_gangWar = false;
    w.m_fMultiplier = -1.0f;
    w.ReportCrimeNow(CRIME_HIT_COP, CVector(), false);
    CHECK(w.m_nWantedLevel == 414);
    w.m_fMultiplier = 1.0f;
    stub_cheats[0x49] = 1;
    w.ReportCrimeNow(CRIME_HIT_COP, CVector(), false);
    CHECK(w.m_nWantedLevel == 414);
    stub_cheats[0x49] = 0;
    // Parole floor.
    w.m_nWantedLevelBeforeParole = 500;
    w.ReportCrimeNow(CRIME_NONE, CVector(), false);
    CHECK(w.m_nWantedLevel == 500);

    // RegisterCrime_Immediately reports unless already reported.
    ResetState();
    w.Initialise(); w.m_PoliceBackOff = 0; w.m_PoliceBackOffGarage = 0;
    w.RegisterCrime_Immediately(CRIME_HIT_PED, CVector(), 5, false);
    CHECK(w.m_nWantedLevel == 5);
    w.RegisterCrime_Immediately(CRIME_HIT_PED, CVector(), 5, false);
    CHECK(w.m_nWantedLevel == 5);  // duplicate already reported

    // SetWantedLevel / Cheat / SetMaximum / NoDrop.
    ResetState();
    w.Initialise(); w.m_PoliceBackOff = 0; w.m_PoliceBackOffGarage = 0;
    w.SetWantedLevel(3);
    CHECK(w.m_nWantedLevel == 570 && w.m_WantedLevel == WANTED_LEVEL3);
    w.SetWantedLevel(-1);  // clears queue, stores nothing
    CHECK(w.m_nWantedLevel == 570);
    CWanted::SetMaximumWantedLevel(2);
    CHECK(CWanted::nMaximumWantedLevel == 365);
    w.SetWantedLevel(6);  // capped by MaximumWantedLevel
    CHECK(w.m_nWantedLevel == 200);
    CWanted::SetMaximumWantedLevel(7);  // ignored
    CHECK(CWanted::MaximumWantedLevel == WANTED_LEVEL2);
    w.CheatWantedLevel(5);  // raises maximum
    CHECK(CWanted::MaximumWantedLevel == WANTED_LEVEL5);
    CHECK(CWanted::nMaximumWantedLevel == 3500);
    CHECK(w.m_nWantedLevel == 2420);
    stub_cheats[0x49] = 1;
    w.CheatWantedLevel(0);  // cheat active: update only
    CHECK(w.m_nWantedLevel == 2420);
    w.SetWantedLevel(0);
    CHECK(w.m_nWantedLevel == 2420);
    stub_cheats[0x49] = 0;
    ResetState();
    w.Initialise(); w.m_PoliceBackOff = 0; w.m_PoliceBackOffGarage = 0;
    w.m_WantedLevelBeforeParole = WANTED_LEVEL2;
    w.SetWantedLevelNoDrop(1);  // parole level wins first
    CHECK(w.m_WantedLevel == WANTED_LEVEL2);
    w.SetWantedLevelNoDrop(4);
    CHECK(w.m_WantedLevel == WANTED_LEVEL4);
    w.SetWantedLevelNoDrop(1);  // no drop
    CHECK(w.m_WantedLevel == WANTED_LEVEL4);

    // Parole: values come from FindPlayerWanted, not `this`.
    ResetState();
    w.Initialise(); w.m_PoliceBackOff = 0; w.m_PoliceBackOffGarage = 0;
    CWanted other;
    other.Initialise();
    other.m_nWantedLevel = 321;
    other.m_WantedLevel = WANTED_LEVEL2;
    g_playerWanted = &other;
    w.m_WantedLevel = WANTED_LEVEL3;
    stub_timeMs = 999;
    w.ClearWantedLevelAndGoOnParole();
    CHECK(w.m_nWantedLevel == 0 && w.m_WantedLevel == WANTED_CLEAN);
    CHECK(w.m_nWantedLevelBeforeParole == 321);
    CHECK(w.m_WantedLevelBeforeParole == WANTED_LEVEL2);
    CHECK(w.m_TimeOfParole == 999);
    CHECK(g_statIncrement[132] == 3.0f);

    // UpdateEachFrame: only ever sets the news-heli flag.
    ResetState();
    g_playerWanted = &other;
    other.Initialise();
    other.m_WantedLevel = WANTED_LEVEL4;
    CWanted::UpdateEachFrame();
    CHECK(!CWanted::bUseNewsHeliInAdditionToPolice);
    other.m_WantedLevel = WANTED_LEVEL2;
    CWanted::UpdateEachFrame();
    CHECK(CWanted::bUseNewsHeliInAdditionToPolice);
    other.m_WantedLevel = WANTED_LEVEL4;
    CWanted::UpdateEachFrame();
    CHECK(CWanted::bUseNewsHeliInAdditionToPolice);  // never cleared

    // Pursuit list basics.
    ResetState();
    w.Initialise(); w.m_PoliceBackOff = 0; w.m_PoliceBackOffGarage = 0;
    alignas(16) static char copA[0x1000], copB[0x1000], copC[0x1000];
    SetPos(g_playerPed, 0, 0, 0);
    SetPos(copA, 10, 0, 0);
    SetPos(copB, 20, 0, 0);
    SetPos(copC, 30, 0, 0);
    auto* a = reinterpret_cast<CCopPed*>(copA);
    auto* b = reinterpret_cast<CCopPed*>(copB);
    auto* c = reinterpret_cast<CCopPed*>(copC);
    CHECK(!w.SetPursuitCop(a));  // max 0
    w.m_nMaxCopsInPursuit = 2;
    CHECK(w.SetPursuitCop(a));
    CHECK(w.SetPursuitCop(b));
    CHECK(w.m_nCopsInPursuit == 2 && w.IsInPursuit(a));
    CHECK(w.IsInPursuit(nullptr));  // null slot quirk
    // Joining cop closer than farthest: displaces b.
    alignas(16) static char copD[0x1000];
    SetPos(copD, 5, 0, 0);
    auto* d = reinterpret_cast<CCopPed*>(copD);
    CHECK(w.CanCopJoinPursuit(d));
    CHECK(w.SetPursuitCop(d));
    CHECK(w.IsInPursuit(d) && !w.IsInPursuit(b));
    CHECK(w.m_nCopsInPursuit == 2);
    // Far joining cop cannot displace anyone.
    alignas(16) static char copE[0x1000];
    SetPos(copE, 100, 0, 0);
    auto* e = reinterpret_cast<CCopPed*>(copE);
    CHECK(!w.CanCopJoinPursuit(e));
    CHECK(!w.SetPursuitCop(e));
    // Dead cop is displaced first.
    At<uint8>(copA, 0x7FF) = 0;
    CHECK(CWanted::ComputePursuitCopToDisplace(e, w.m_pCopsInPursuit) == a);
    At<uint8>(copA, 0x7FF) = 1;
    // Remove / excess / closest.
    w.RemovePursuitCop(a);
    CHECK(w.m_nCopsInPursuit == 1 && !w.IsInPursuit(a));
    w.m_pCopsInPursuit[0] = c;
    w.m_pCopsInPursuit[1] = a;
    w.m_pCopsInPursuit[2] = b;
    w.m_nCopsInPursuit = 3;
    w.m_nMaxCopsInPursuit = 1;
    w.RemoveExcessPursuitCops();  // farthest first: c, then b
    CHECK(w.m_nCopsInPursuit == 1 && w.IsInPursuit(a));
    w.m_pCopsInPursuit[0] = a;
    w.m_pCopsInPursuit[1] = b;
    w.m_pCopsInPursuit[2] = c;
    CHECK(w.IsClosestCop(reinterpret_cast<CPed*>(a), 1));
    CHECK(!w.IsClosestCop(reinterpret_cast<CPed*>(c), 2));
    CHECK(w.IsClosestCop(reinterpret_cast<CPed*>(c), 3));
    CHECK(!w.IsClosestCop(reinterpret_cast<CPed*>(a), 0));
    // Static CanCopJoinPursuit mutates the given list.
    CCopPed* list[10] = {a, b, c};
    uint8 num = 3;
    CHECK(CWanted::CanCopJoinPursuit(d, 2, list, num));
    CHECK(num == 1 && list[1] == nullptr && list[2] == nullptr);
    CHECK(!CWanted::CanCopJoinPursuit(d, 0, list, num));
    uint8 num2 = 1;
    CWanted::RemovePursuitCop(a, list, num2);
    CHECK(num2 == 0 && list[0] == nullptr);

    // WorkOutPolicePresence over fake pools.
    ResetState();
    std::memset(g_pedArena, 0, sizeof(g_pedArena));
    std::memset(g_vehicleArena, 0, sizeof(g_vehicleArena));
    g_pedPool = {g_pedArena, g_pedFlags, 4, 0};
    g_vehiclePool = {g_vehicleArena, g_vehicleFlags, 4, 0};
    for (int i = 0; i < 4; ++i) {
        g_pedFlags[i] = static_cast<int8>(-1);  // free
        g_vehicleFlags[i] = static_cast<int8>(-1);
    }
    char* ped0 = g_pedArena;
    g_pedFlags[0] = 0;
    SetPos(ped0, 3, 4, 0);  // dist 5
    At<int32>(ped0, 0x720) = 6;
    char* ped1 = g_pedArena + 0x9C8;
    g_pedFlags[1] = 0;
    SetPos(ped1, 100, 0, 0);
    At<int32>(ped1, 0x720) = 6;  // too far
    char* ped2 = g_pedArena + 2 * 0x9C8;
    g_pedFlags[2] = 0;
    SetPos(ped2, 1, 0, 0);
    At<int32>(ped2, 0x720) = 5;  // not a cop
    char* veh0 = g_vehicleArena;
    g_vehicleFlags[0] = 0;
    SetPos(veh0, 0, 6, 0);
    At<uint8>(veh0, 0x568) = 1;  // law enforcement
    char* veh1 = g_vehicleArena + 0xC68;
    g_vehicleFlags[1] = 0;
    SetPos(veh1, 0, 7, 0);
    At<uint16>(veh1, 0x32) = 497;  // model counts too
    At<uint8>(veh1, 0x5A) = 0x20;  // ...but status excludes it
    w.Initialise(); w.m_PoliceBackOff = 0; w.m_PoliceBackOffGarage = 0;
    CHECK(w.WorkOutPolicePresence(CVector(0, 0, 0), 18.0f) == 2);
    CHECK(w.WorkOutPolicePresence(CVector(0, 0, 0), 5.0f) == 0);
    g_playerVehicle = veh0;  // player's own vehicle excluded
    CHECK(w.WorkOutPolicePresence(CVector(0, 0, 0), 18.0f) == 1);
    g_pedPool.size = 0;
    g_vehiclePool.size = 0;

    // Update: chase timing at level >= 5.
    ResetState();
    w.Initialise(); w.m_PoliceBackOff = 0; w.m_PoliceBackOffGarage = 0;
    w.m_WantedLevel = WANTED_LEVEL5;
    w.m_nWantedLevel = 3000;
    stub_timeMs = 10000;
    w.Update();
    CHECK(w.m_bTimeCounting == 1 && w.current_chase_time == 0);
    stub_timeMs = 11000;
    w.Update();  // 1000 < 1001
    CHECK(w.current_chase_time == 0);
    stub_timeMs = 11001;
    w.Update();
    CHECK(w.current_chase_time == 1);
    w.m_WantedLevel = WANTED_LEVEL4;
    w.Update();
    CHECK(w.m_bTimeCounting == 0);
    CHECK(g_statRecord[51] == 1.0f && g_statValue[52] == 1.0f);

    // Update: parole expiry + decrease with no police around.
    ResetState();
    w.Initialise(); w.m_PoliceBackOff = 0; w.m_PoliceBackOffGarage = 0;
    w.m_nWantedLevel = 100;
    w.m_WantedLevel = WANTED_LEVEL1;
    w.m_nWantedLevelBeforeParole = 50;
    w.m_WantedLevelBeforeParole = WANTED_LEVEL1;
    w.m_TimeOfParole = 0;
    w.m_LastTimeWantedDecreased = 0;
    stub_timeMs = 20001;
    w.Update();
    CHECK(w.m_nWantedLevelBeforeParole == 0);
    CHECK(w.m_nWantedLevel == 98);  // region 0 -> drop 2
    CHECK(w.m_LastTimeWantedDecreased == 20001);
    CHECK(g_forbiddenCalls == 1);
    // Region other than 0/4 at level >= 2 blocks the drop.
    w.m_nWantedLevel = 600;
    w.m_WantedLevel = WANTED_LEVEL3;
    stub_weatherRegion = 1;
    stub_timeMs = 22002;
    w.Update();
    CHECK(w.m_nWantedLevel == 600);
    CHECK(w.m_LastTimeWantedDecreased == 22002);
    // Law-enforcement vehicle blocks; drop is 1 in region 1
    // below level 2.
    stub_weatherRegion = 1;
    w.m_nWantedLevel = 100;
    w.m_WantedLevel = WANTED_LEVEL1;
    g_playerVehicle = g_vehicle;
    g_lawVehicle = true;
    stub_timeMs = 24003;
    w.Update();
    CHECK(w.m_nWantedLevel == 100);
    g_lawVehicle = false;
    At<int32>(g_vehicle, 0x738) = 3;
    stub_timeMs = 26004;
    w.Update();
    CHECK(w.m_nWantedLevel == 100);
    At<int32>(g_vehicle, 0x738) = 0;
    stub_timeMs = 28005;
    w.Update();
    CHECK(w.m_nWantedLevel == 99);  // drop 1
    g_playerVehicle = nullptr;

    // Update: pursuit compaction + count recount, stored back-off.
    ResetState();
    w.Initialise(); w.m_PoliceBackOff = 0; w.m_PoliceBackOffGarage = 0;
    w.m_pCopsInPursuit[1] = a;
    w.m_pCopsInPursuit[3] = b;
    w.m_nCopsInPursuit = 9;  // wrong on purpose
    w.m_LastTimeWantedDecreased = 0;
    stub_timeMs = 2000;
    w.Update();
    CHECK(w.m_nCopsInPursuit == 2);
    CHECK(w.m_pCopsInPursuit[0] == a && w.m_pCopsInPursuit[1] == b);
    CHECK(w.m_pCopsInPursuit[2] == nullptr);
    w.m_nWantedLevel = 600;
    w.m_EverybodyBackOff = 1;
    stub_timeMs = 2500;  // decrease timer not elapsed
    w.Update();
    CHECK(w.m_bStoredPoliceBackOff);
    CHECK(w.m_nMaxCopsInPursuit == 0);  // UpdateWantedLevel ran

    if (failures == 0)
        std::printf("test_wanted: all checks passed\n");
    return failures ? 1 : 0;
}
