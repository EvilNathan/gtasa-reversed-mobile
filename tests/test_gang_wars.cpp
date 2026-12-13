// Host tests for CGangWars (reversed, NOT verified on device).
// All external symbols GangWars.cpp needs are stubbed here only.
// Stubs for classes already reversed in this repo are weak.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

#include "../source/game/Core/GangWars.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- fake state ----------------------------------------------------
alignas(16) static char g_playerPed[0x1000];
alignas(16) static char g_vehicle[0x1000];
alignas(16) static char g_carMatrix[0x50];
static CVector g_playerCoors(0.0f, 0.0f, 10.0f);
static bool g_onMission = false;
static bool g_nodesLoaded = true;
static bool g_sphereVisible = false;
static float g_stats[300] = {};
static char g_lastMessage[64] = "";
static char g_lastHelp[64] = "";
static int g_fillCount = 0;
static bool g_lastFill = false;
static int g_requestCount = 0;
static int g_lastRequestModel = -1;
static int g_clearBlipCount = 0;
static int g_setEntityBlipCount = 0;
static int g_pickupCount = 0;
static int g_lastPickupModel = -1;
static int g_worldAddCount = 0;
static int g_eventAddCount = 0;
static int g_killTaskCount = 0;
static int g_civilianCount = 0;
static int g_lastCivilianType = -1;
static int g_sayCount = 0;
static int g_lastSay = -1;
static int g_streamGangsCount = 0;
static int g_gangCarModel = -1;
static void* g_emergencyCar = nullptr;
static uint32 g_nodeAddress = 0;  // area 0, index 0
static float g_zoneDistance = 5.0f;
static void* g_nearestPed = nullptr;
static void* g_activeTask = nullptr;
static char g_saveBuf[0x100];
static int g_saveLen = 0;
static int g_loadPos = 0;
static uint16 g_textBuf[8] = {1, 0};
static char g_acqBuf[32] = {};
alignas(16) static char g_nodeArray[0x100];

template <typename T>
static T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}

// ---- data stubs ------------------------------------------------------
extern int32 stub_MI_HEALTH asm("MI_PICKUP_HEALTH");
int32 stub_MI_HEALTH = 1240;
extern int32 stub_MI_ARMOUR asm("MI_PICKUP_BODYARMOUR");
int32 stub_MI_ARMOUR = 1242;
extern char stub_TheCamera[] asm("TheCamera");
char stub_TheCamera[0x100];
extern char stub_ThePaths[] asm("ThePaths");
char stub_ThePaths[0x2000];
extern char stub_TheText[] asm("TheText");
char stub_TheText[0x100];
extern char* stub_ms_groups asm("_ZN10CPedGroups9ms_groupsE");
char* stub_ms_groups = nullptr;
extern char stub_ms_aInfoForModel[] asm("_ZN10CStreaming16ms_aInfoForModelE");
char stub_ms_aInfoForModel[0x14 * 2000];
extern uint16 stub_m_PedGroups[57][21] asm("_ZN11CPopulation11m_PedGroupsE");
uint16 stub_m_PedGroups[57][21] = {};
extern int16 stub_m_nNumPedsInGroup[57] asm("_ZN11CPopulation17m_nNumPedsInGroupE");
int16 stub_m_nNumPedsInGroup[57] = {};
extern int32 stub_m_TranslationArray[33][3] asm("_ZN11CPopulation18m_TranslationArrayE");
int32 stub_m_TranslationArray[33][3] = {};
extern bool stub_cutscene asm("_ZN12CCutsceneMgr21ms_cutsceneProcessingE");
bool stub_cutscene = false;
extern float stub_targetRadius asm("_ZN18CTaskComplexWander16ms_fTargetRadiusE");
float stub_targetRadius = 1.0f;
extern int32 stub_currArea asm("_ZN5CGame8currAreaE");
int32 stub_currArea = 0;
struct FakePool { void* objects; int8* flags; int32 size; int32 pad; };
static FakePool g_pedPool, g_vehiclePool;
extern void* stub_pPedPool asm("_ZN6CPools11ms_pPedPoolE");
void* stub_pPedPool = &g_pedPool;
extern void* stub_pVehiclePool asm("_ZN6CPools15ms_pVehiclePoolE");
void* stub_pVehiclePool = &g_vehiclePool;
extern float stub_timeStep asm("_ZN6CTimer12ms_fTimeStepE");
float stub_timeStep = 1.0f;
extern uint32 stub_frameCounter asm("_ZN6CTimer14m_FrameCounterE");
uint32 stub_frameCounter = 0;
extern uint32 stub_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
uint32 stub_timeMs = 0;
extern uint32 stub_prevTimeMs asm("_ZN6CTimer30m_snPreviousTimeInMillisecondsE");
uint32 stub_prevTimeMs = 0;
extern int32 stub_weatherRegion asm("_ZN8CWeather13WeatherRegionE");
int32 stub_weatherRegion = 0;
static CZoneInfo g_zoneInfoArr[8];
extern CZoneInfo* stub_ZoneInfoArray asm("_ZN9CTheZones13ZoneInfoArrayE");
CZoneInfo* stub_ZoneInfoArray = g_zoneInfoArr;
static CZone g_navZoneArr[8];
extern CZone* stub_NavigationZoneArray asm("_ZN9CTheZones19NavigationZoneArrayE");
CZone* stub_NavigationZoneArray = g_navZoneArr;
extern int32 stub_totalZoneInfos asm("_ZN9CTheZones22TotalNumberOfZoneInfosE");
int32 stub_totalZoneInfos = 8;
extern int32 stub_totalNavZones asm("_ZN9CTheZones28TotalNumberOfNavigationZonesE");
int32 stub_totalNavZones = 8;
extern uint8 stub_coloursR[10] asm("gaGangColoursR");
uint8 stub_coloursR[10] = {10, 20, 30, 40, 50, 60, 70, 80, 90, 100};
extern uint8 stub_coloursG[10] asm("gaGangColoursG");
uint8 stub_coloursG[10] = {11, 21, 31, 41, 51, 61, 71, 81, 91, 101};
extern uint8 stub_coloursB[10] asm("gaGangColoursB");
uint8 stub_coloursB[10] = {12, 22, 32, 42, 52, 62, 72, 82, 92, 102};
extern void* stub_pDriveByCar asm("pDriveByCar");
void* stub_pDriveByCar = nullptr;

// ---- function stubs --------------------------------------------------
#define STUB(name, mangled) extern "C" name asm(mangled); name
#define WSTUB(name, mangled) \
    extern "C" name asm(mangled); \
    __attribute__((weak)) name

STUB(void* stub_FindPlayerPed(int), "_Z13FindPlayerPedi") {
    return g_playerPed;
}
STUB(CVector stub_FindPlayerCoors(int), "_Z15FindPlayerCoorsi") {
    return g_playerCoors;
}
STUB(void* stub_FindPlayerVehicle(int, bool), "_Z17FindPlayerVehicleib") {
    return nullptr;
}
STUB(bool stub_IsCoop(), "_ZN10CGameLogic17IsCoopGameGoingOnEv") {
    return false;
}
WSTUB(void stub_RequestModel(int model, int),
      "_ZN10CStreaming12RequestModelEii") {
    g_requestCount++;
    g_lastRequestModel = model;
}
WSTUB(void stub_StreamGangs(const CVector&),
      "_ZN10CStreaming22StreamZoneModels_GangsERK7CVector") {
    g_streamGangsCount++;
}
STUB(void stub_PlaceOnRoad(void*), "_ZN11CAutomobile19PlaceOnRoadProperlyEv") {}
STUB(void stub_EventGroupAdd(void*, void*, bool), "_ZN11CEventGroup3AddER6CEventb") {
    g_eventAddCount++;
}
WSTUB(int stub_PickGangCar(int), "_ZN11CPopulation11PickGangCarEi") {
    return g_gangCarModel;
}
STUB(bool stub_IsPlayerOnAMission(),
     "_ZN11CTheScripts18IsPlayerOnAMissionEv") {
    return g_onMission;
}
STUB(void stub_CivilianPedCtor(void* self, int type, unsigned),
     "_ZN12CCivilianPedC1E8ePedTypej") {
    std::memset(self, 0, 0x988);
    g_civilianCount++;
    g_lastCivilianType = type;
}
STUB(void stub_SetAsAcquaintance(void*, int, unsigned),
     "_ZN13CAcquaintance17SetAsAcquaintanceEij") {}
STUB(void stub_SetDecisionMaker(void*, int),
     "_ZN16CPedIntelligence23SetPedDecisionMakerTypeEi") {}
STUB(void* stub_GetWanderTask(const void*),
     "_ZN18CTaskComplexWander22GetWanderTaskByPedTypeERK4CPed") {
    return std::calloc(1, 0x80);
}
STUB(void stub_EventScriptCommandCtor(void*, int, void*, bool),
     "_ZN19CEventScriptCommandC1EiP5CTaskb") {}
STUB(void stub_EventScriptCommandDtor(void*),
     "_ZN19CEventScriptCommandD1Ev") {}
STUB(void stub_SaveData(void* data, int size),
     "_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi") {
    std::memcpy(g_saveBuf + g_saveLen, data, size);
    g_saveLen += size;
}
STUB(void stub_LoadData(void* data, int size),
     "_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi") {
    std::memcpy(data, g_saveBuf + g_loadPos, size);
    g_loadPos += size;
}
STUB(void stub_TaskSimpleCarDriveCtor(void*, void*, void*, bool),
     "_ZN19CTaskSimpleCarDriveC1EP8CVehicleP28CTaskUtilityLineUpPedWithCarb") {}
STUB(void stub_WanderGangCtor(void*, int, unsigned char, int, bool, float),
     "_ZN22CTaskComplexWanderGangC1Eihibf") {}
STUB(void stub_DriveByCtor(void*, void*, const void*, float, signed char,
                           signed char, bool),
     "_ZN22CTaskSimpleGangDriveByC1EP7CEntityPK7CVectorfaab") {}
STUB(void stub_KillPedCtor(void*, void*, int, unsigned, unsigned, unsigned,
                           int),
     "_ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji") {
    g_killTaskCount++;
}
STUB(void stub_CarDriveWanderCtor(void*, void*, int, float),
     "_ZN26CTaskComplexCarDriveWanderC1EP8CVehicleif") {}
STUB(void stub_SetHelpMessage(const char* key, unsigned short*, bool,
                              bool, bool, unsigned),
     "_ZN4CHud14SetHelpMessageEPKcPtbbbj") {
    std::strncpy(g_lastHelp, key, sizeof(g_lastHelp) - 1);
}
WSTUB(void stub_GiveWeapon(void*, int, unsigned, bool),
      "_ZN4CPed10GiveWeaponE11eWeaponTypejb") {}
WSTUB(void stub_SetCharCreatedBy(void*, unsigned char),
      "_ZN4CPed16SetCharCreatedByEh") {}
WSTUB(void stub_SetCurrentWeapon(void*, int),
      "_ZN4CPed16SetCurrentWeaponE11eWeaponType") {}
WSTUB(void stub_GiveDelayedWeapon(void*, int, unsigned),
      "_ZN4CPed17GiveDelayedWeaponE11eWeaponTypej") {}
WSTUB(void stub_Say(void*, unsigned short sound, unsigned, float,
                    unsigned char, unsigned char, unsigned char),
      "_ZN4CPed3SayEtjfhhh") {
    g_sayCount++;
    g_lastSay = sound;
}
WSTUB(bool stub_IsPlayer(const void* self), "_ZNK4CPed8IsPlayerEv") {
    return self == g_playerPed;
}
alignas(16) static char g_pedArena[0x9C8 * 64];
static int8 g_pedArenaFlags[64];
static int g_arenaNext = 0;
STUB(void* stub_PedNew(unsigned long size), "_ZN4CPednwEm") {
    if (size <= 0x9C8 && g_arenaNext < 64) {
        void* slot = g_pedArena + g_arenaNext++ * 0x9C8;
        std::memset(slot, 0, 0x9C8);
        return slot;
    }
    return std::calloc(1, size);
}
STUB(void stub_PedDelete(void* p), "_ZN4CPeddlEPv") {
    if (static_cast<char*>(p) < g_pedArena ||
        static_cast<char*>(p) >= g_pedArena + sizeof(g_pedArena))
        std::free(p);
}
STUB(void* stub_TaskNew(unsigned long size), "_ZN5CTasknwEm") {
    return std::calloc(1, size);
}
STUB(void stub_TaskDelete(void* p), "_ZN5CTaskdlEPv") { std::free(p); }
STUB(unsigned short* stub_TextGet(const char*), "_ZN5CText3GetEPKc") {
    return g_textBuf;
}
STUB(int stub_SetCoordBlip(int, CVector, unsigned, int, char*),
     "_ZN6CRadar12SetCoordBlipE9eBlipType7CVectorj12eBlipDisplayPc") {
    return 77;
}
STUB(void stub_SetBlipSprite(int, int), "_ZN6CRadar13SetBlipSpriteEii") {}
WSTUB(int stub_SetEntityBlip(int, int, unsigned, int, char*),
      "_ZN6CRadar13SetEntityBlipE9eBlipTypeij12eBlipDisplayPc") {
    g_setEntityBlipCount++;
    return 88;
}
WSTUB(void stub_ChangeBlipScale(int, int),
      "_ZN6CRadar15ChangeBlipScaleEii") {}
WSTUB(void stub_ChangeBlipColour(int, unsigned),
      "_ZN6CRadar16ChangeBlipColourEij") {}
WSTUB(void stub_ChangeBlipDisplay(int, int),
      "_ZN6CRadar17ChangeBlipDisplayEi12eBlipDisplay") {}
WSTUB(void stub_ClearBlipForEntity(int, int),
      "_ZN6CRadar18ClearBlipForEntityE9eBlipTypei") {
    g_clearBlipCount++;
}
WSTUB(void stub_ClearBlip(int), "_ZN6CRadar9ClearBlipEi") {
    g_clearBlipCount++;
}
WSTUB(float stub_GetStatValue(unsigned short stat),
      "_ZN6CStats12GetStatValueEt") {
    return g_stats[stat];
}
WSTUB(void stub_SetStatValue(unsigned short stat, float v),
      "_ZN6CStats12SetStatValueEtf") {
    g_stats[stat] = v;
}
WSTUB(void stub_DecrementStat(unsigned short stat, float v),
      "_ZN6CStats13DecrementStatEtf") {
    g_stats[stat] -= v;
}
WSTUB(void stub_IncrementStat(unsigned short stat, float v),
      "_ZN6CStats13IncrementStatEtf") {
    g_stats[stat] += v;
}
WSTUB(float stub_FindGroundZ(float, float, float, bool*, void**),
      "_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity") {
    return 10.0f;
}
WSTUB(void stub_WorldAdd(void*), "_ZN6CWorld3AddEP7CEntity") {
    g_worldAddCount++;
}
WSTUB(bool stub_IsSphereVisible(void*, const CVector&, float),
      "_ZN7CCamera15IsSphereVisibleERK7CVectorf") {
    return g_sphereVisible;
}
STUB(void stub_RegisterReference(void*, void**),
     "_ZN7CEntity17RegisterReferenceEPPS_") {}
STUB(void stub_SetRotateZOnly(void*, float), "_ZN7CMatrix14SetRotateZOnlyEf") {}
WSTUB(void stub_Normalise(CVector* self), "_ZN7CVector9NormaliseEv") {
    float mag = std::sqrt(self->x * self->x + self->y * self->y +
                          self->z * self->z);
    if (mag > 0.0f) {
        self->x /= mag;
        self->y /= mag;
        self->z /= mag;
    }
}
STUB(void stub_InitSequence(int), "_ZN8CCarCtrl12InitSequenceEi") {}
STUB(void* stub_CreateCarForScript(int, CVector, unsigned char),
     "_ZN8CCarCtrl18CreateCarForScriptEi7CVectorh") {
    std::memset(g_vehicle, 0, sizeof(g_vehicle));
    At<void*>(g_vehicle, 0x18) = g_carMatrix;
    return g_vehicle;
}
STUB(int stub_FindSequenceElement(int i),
     "_ZN8CCarCtrl19FindSequenceElementEi") {
    return i;
}
STUB(bool stub_GenerateCarCoors(CVector player, float, float, float,
                                bool, float, float, CVector* out, void*,
                                void*, float*, bool, bool),
     "_ZN8CCarCtrl25GenerateCarCreationCoors2E7CVectorfffbffPS0_P12CNodeAddressS3_Pfbb") {
    *out = CVector(player.x + 60.0f, player.y, player.z);
    return true;
}
STUB(void stub_JoinCar(void*, const CVector&, bool, bool),
     "_ZN8CCarCtrl30JoinCarWithRoadSystemGotoCoorsEP8CVehicleRK7CVectorbb") {}
STUB(void* stub_GenerateEmergencyCar(unsigned, CVector),
     "_ZN8CCarCtrl31GenerateOneEmergencyServicesCarEj7CVector") {
    return g_emergencyCar;
}
STUB(void stub_SetUpDriver(void* car, int, int, bool, bool, int),
     "_ZN8CCarCtrl34SetUpDriverAndPassengersForVehicleEP8CVehicleiibbi") {
    (void)car;
}
STUB(unsigned stub_GetPedFlag(int type), "_ZN8CPedType10GetPedFlagEi") {
    return 1u << type;
}
STUB(void* stub_GetAcquaintances(int),
     "_ZN8CPedType23GetPedTypeAcquaintancesEi") {
    return g_acqBuf;
}
STUB(void stub_GenerateNewOne(CVector, unsigned model, unsigned char,
                              unsigned, unsigned, bool, char*),
     "_ZN8CPickups14GenerateNewOneE7CVectorjhjjbPc") {
    g_pickupCount++;
    g_lastPickupModel = static_cast<int>(model);
}
STUB(void stub_SetVehicleCreatedBy(void*, int, bool),
     "_ZN8CVehicle19SetVehicleCreatedByEib") {}
STUB(void stub_AddMessage(const char* key, unsigned short*, unsigned,
                          unsigned short, bool),
     "_ZN9CMessages10AddMessageEPKcPtjtb") {
    std::strncpy(g_lastMessage, key, sizeof(g_lastMessage) - 1);
}
STUB(void stub_AddToPreviousBrief(const char*, unsigned short*, int,
                                  int, int, int, int, int, unsigned short*),
     "_ZN9CMessages23AddToPreviousBriefArrayEPKcPtiiiiiiS2_") {}
WSTUB(bool stub_AreNodesLoaded(void*, float, float, float, float),
      "_ZN9CPathFind21AreNodesLoadedForAreaEffff") {
    return g_nodesLoaded;
}
WSTUB(unsigned stub_FindNodeClosest(void*, CVector, unsigned char, float,
                                    bool, bool, bool, bool, bool),
      "_ZN9CPathFind22FindNodeClosestToCoorsE7CVectorhfbbbbb") {
    return g_nodeAddress;
}
WSTUB(unsigned stub_FindNthNode(void*, CVector, unsigned char, float, bool,
                                bool, int, bool, bool, void*),
      "_ZN9CPathFind25FindNthNodeClosestToCoorsE7CVectorhfbbibbP12CNodeAddress") {
    return g_nodeAddress;
}
STUB(float stub_FindNearestMember(void*, void** out),
     "_ZN9CPedGroup27FindDistanceToNearestMemberEPP4CPed") {
    *out = g_nearestPed;
    return 1.0f;
}
STUB(void* stub_GetZoneInfo(const CVector*, void** zone),
     "_ZN9CTheZones11GetZoneInfoEPK7CVectorPP5CZone") {
    *zone = &g_navZoneArr[1];
    return &g_zoneInfoArr[1];
}
STUB(void stub_FillZones(bool fill),
     "_ZN9CTheZones24FillZonesWithGangColoursEb") {
    g_fillCount++;
    g_lastFill = fill;
}
STUB(float stub_CalcZoneDist(void*, void*),
     "_ZN9CTheZones27Calc2DDistanceBetween2ZonesEP5CZoneS1_") {
    return g_zoneDistance;
}
STUB(void* stub_FindActiveTask(const void*, int),
     "_ZNK12CTaskManager20FindActiveTaskByTypeEi") {
    return g_activeTask;
}
STUB(bool stub_IsDriver(const void*, const void*),
     "_ZNK8CVehicle8IsDriverEPK4CPed") {
    return false;
}

static void ResetState() {
    CGangWars::bGangWarsActive = true;
    CGangWars::bTrainingMission = false;
    CGangWars::State = 0;
    CGangWars::State2 = 0;
    CGangWars::Provocation = 0.0f;
    CGangWars::NumSpecificZones = 0;
    CGangWars::bIsPlayerOnAMission = false;
    CGangWars::bCanTriggerGangWarWhenOnAMission = false;
    CGangWars::Gang1 = 0;
    CGangWars::Gang2 = 2;
    CGangWars::TerritoryUnderControlPercentage = 0.0f;
    CGangWars::Difficulty = 0.0f;
    CGangWars::TimeTillNextAttack = 100000.0f;
    CGangWars::RadarBlip = 0;
    CGangWars::pZoneInfoToFightOver = &g_zoneInfoArr[1];
    CGangWars::pZoneToFightOver = &g_navZoneArr[1];
    g_onMission = false;
    g_playerCoors = CVector(0.0f, 0.0f, 10.0f);
    stub_currArea = 0;
    stub_cutscene = false;
    stub_frameCounter = 0;
    std::memset(g_stats, 0, sizeof(g_stats));
    std::memset(g_zoneInfoArr, 0, sizeof(g_zoneInfoArr));
    std::memset(g_navZoneArr, 0, sizeof(g_navZoneArr));
    // Empty pools.
    g_pedPool = {nullptr, nullptr, 0, 0};
    g_vehiclePool = {nullptr, nullptr, 0, 0};
}

int main() {
    std::srand(12345);

    // InitAtStartOfGame
    ResetState();
    CGangWars::bGangWarsActive = true;
    CGangWars::State = 3;
    CGangWars::State2 = 2;
    CGangWars::Provocation = 5.0f;
    CGangWars::NumSpecificZones = 2;
    CGangWars::bIsPlayerOnAMission = true;
    CGangWars::InitAtStartOfGame();
    CHECK(!CGangWars::bGangWarsActive);
    CHECK(CGangWars::State == 0 && CGangWars::State2 == 0);
    CHECK(CGangWars::Provocation == 0.0f);
    CHECK(CGangWars::NumSpecificZones == 0);
    CHECK(!CGangWars::bIsPlayerOnAMission);

    // State queries
    ResetState();
    CHECK(!CGangWars::DontCreateCivilians());
    CHECK(!CGangWars::GangWarGoingOn());
    CHECK(!CGangWars::GangWarFightingGoingOn());
    CGangWars::State2 = 1;
    CHECK(CGangWars::GangWarGoingOn());
    CHECK(!CGangWars::GangWarFightingGoingOn());
    CGangWars::State2 = 2;
    CHECK(CGangWars::GangWarFightingGoingOn());
    CGangWars::State = 1;
    CHECK(CGangWars::DontCreateCivilians());

    // DoesPlayerControlThisZone
    ResetState();
    CZoneInfo info{};
    info.aGangStrengths[0] = 10;
    info.aGangStrengths[1] = 10;
    info.aGangStrengths[2] = 0;
    CHECK(CGangWars::DoesPlayerControlThisZone(&info));
    info.aGangStrengths[2] = 1;
    CHECK(!CGangWars::DoesPlayerControlThisZone(&info));
    info.aGangStrengths[1] = 0;
    info.aGangStrengths[0] = 0;
    info.aGangStrengths[2] = 0;
    CHECK(!CGangWars::DoesPlayerControlThisZone(&info));

    // CalculateTimeTillNextAttack range: [0.6, 1.5) * 1080000
    for (int i = 0; i < 100; i++) {
        uint32 t = CGangWars::CalculateTimeTillNextAttack();
        CHECK(t >= 648000 && t < 1620000);
    }

    // CanPlayerStartAGangWarHere: no specific zones -> true
    ResetState();
    CHECK(CGangWars::CanPlayerStartAGangWarHere(&g_zoneInfoArr[3]));
    // Training mission: only the training zone.
    CGangWars::bTrainingMission = true;
    CGangWars::ZoneInfoForTraining = 2;
    CHECK(CGangWars::CanPlayerStartAGangWarHere(&g_zoneInfoArr[2]));
    CHECK(!CGangWars::CanPlayerStartAGangWarHere(&g_zoneInfoArr[3]));
    CGangWars::bTrainingMission = false;
    // Specific zones.
    g_navZoneArr[4].ZoneInfoIndex = 5;
    CGangWars::SetSpecificZoneToTriggerGangWar(4);
    CHECK(CGangWars::NumSpecificZones == 1);
    CHECK(CGangWars::CanPlayerStartAGangWarHere(&g_zoneInfoArr[5]));
    CHECK(!CGangWars::CanPlayerStartAGangWarHere(&g_zoneInfoArr[3]));
    CGangWars::ClearSpecificZonesToTriggerGangWar();
    CHECK(CGangWars::NumSpecificZones == 0);
    CHECK(CGangWars::CanPlayerStartAGangWarHere(&g_zoneInfoArr[3]));

    // MakePlayerGainInfluenceInZone
    ResetState();
    CZoneInfo& zi = g_zoneInfoArr[1];
    zi.aGangStrengths[0] = 20;
    zi.aGangStrengths[1] = 0;
    zi.aGangStrengths[2] = 10;
    CHECK(!CGangWars::MakePlayerGainInfluenceInZone(0.3f));
    CHECK(zi.aGangStrengths[0] == 14);   // (int)(0.7*20)
    CHECK(zi.aGangStrengths[2] == 7);    // (int)(0.7*10)
    CHECK(zi.aGangStrengths[1] == 9);    // gained 6+3
    CHECK(CGangWars::MakePlayerGainInfluenceInZone(1.0f));
    CHECK(zi.aGangStrengths[0] == 0 && zi.aGangStrengths[2] == 0);
    CHECK(zi.aGangStrengths[1] == 30);
    CHECK(g_stats[234] == 1.0f);  // gained control once
    // Small strengths collapse to 0 below 4.
    zi.aGangStrengths[0] = 5;
    zi.aGangStrengths[1] = 30;
    CGangWars::MakePlayerGainInfluenceInZone(0.3f);
    CHECK(zi.aGangStrengths[0] == 0);  // (int)(0.7*5)=3 <4 -> 0
    CHECK(zi.aGangStrengths[1] == 35);

    // MakeEnemyGainInfluenceInZone / StrengthenPlayerInfluenceInZone
    ResetState();
    zi.aGangStrengths[0] = 0;
    zi.aGangStrengths[1] = 50;
    zi.aGangStrengths[2] = 0;
    CGangWars::MakeEnemyGainInfluenceInZone(0, 30);
    CHECK(zi.aGangStrengths[0] == 30);
    CHECK(g_stats[235] == 0.0f);  // 30 <= 50, still controlled
    CGangWars::MakeEnemyGainInfluenceInZone(0, 30);
    CHECK(zi.aGangStrengths[0] == 60);
    CHECK(g_stats[235] == 1.0f);  // lost control
    // No strengths at all: no-op.
    std::memset(zi.aGangStrengths, 0, 10);
    CGangWars::MakeEnemyGainInfluenceInZone(0, 30);
    CHECK(zi.aGangStrengths[0] == 0);
    zi.aGangStrengths[1] = 50;
    CGangWars::StrengthenPlayerInfluenceInZone(10);
    CHECK(zi.aGangStrengths[1] == 55);  // capped
    CGangWars::StrengthenPlayerInfluenceInZone(10);
    CHECK(zi.aGangStrengths[1] == 55);  // >54: no change

    // AddKillToProvocation
    ResetState();
    CGangWars::AddKillToProvocation(7);
    CHECK(CGangWars::Provocation == 1.0f);
    CGangWars::AddKillToProvocation(8);  // player gang: ignored
    CHECK(CGangWars::Provocation == 1.0f);
    CGangWars::AddKillToProvocation(9);
    CHECK(CGangWars::Provocation == 2.0f);
    g_onMission = true;
    CGangWars::AddKillToProvocation(7);
    CHECK(CGangWars::Provocation == 2.0f);  // blocked on mission
    CGangWars::bCanTriggerGangWarWhenOnAMission = true;
    CGangWars::AddKillToProvocation(7);
    CHECK(CGangWars::Provocation == 3.0f);
    g_onMission = false;
    // Specific zone without that gang: blocked.
    g_navZoneArr[4].ZoneInfoIndex = 5;
    g_zoneInfoArr[5].aGangStrengths[0] = 10;
    CGangWars::SetSpecificZoneToTriggerGangWar(4);
    CGangWars::AddKillToProvocation(9);  // gang 2 absent there
    CHECK(CGangWars::Provocation == 3.0f);
    CGangWars::AddKillToProvocation(7);  // gang 0 present
    CHECK(CGangWars::Provocation == 4.0f);

    // SetGangWarsActive / SwitchGangWarsActive
    ResetState();
    CGangWars::bGangWarsActive = false;
    int fills = g_fillCount;
    CGangWars::SetGangWarsActive(false);  // no change
    CHECK(g_fillCount == fills);
    CGangWars::SetGangWarsActive(true);
    CHECK(CGangWars::bGangWarsActive);
    CHECK(g_lastFill == false);
    fills = g_fillCount;
    CGangWars::SwitchGangWarsActive();
    CHECK(!CGangWars::bGangWarsActive);
    // Fill(true) then EndGangWar's Fill(false).
    CHECK(g_fillCount == fills + 2);
    CHECK(g_lastFill == false);

    // UpdateTerritoryUnderControlPercentage + ratings sort
    ResetState();
    stub_totalNavZones = 4;
    g_navZoneArr[0].ZoneInfoIndex = 1;  // player
    g_zoneInfoArr[1].aGangStrengths[1] = 20;
    g_navZoneArr[1].ZoneInfoIndex = 2;  // gang 0
    g_zoneInfoArr[2].aGangStrengths[0] = 20;
    g_zoneInfoArr[2].aGangStrengths[1] = 5;
    g_navZoneArr[2].ZoneInfoIndex = 3;  // gang 2
    g_zoneInfoArr[3].aGangStrengths[2] = 20;
    g_navZoneArr[3].ZoneInfoIndex = 4;  // gang 2
    g_zoneInfoArr[4].aGangStrengths[2] = 30;
    g_zoneInfoArr[4].aGangStrengths[0] = 10;
    CGangWars::UpdateTerritoryUnderControlPercentage();
    CHECK(CGangWars::TerritoryUnderControlPercentage == 0.25f);
    CHECK(g_stats[236] == 1.0f && g_stats[237] == 1.0f);
    CHECK(CGangWars::GangRatings[0] == 2);
    CHECK(CGangWars::GangRatingStrength[0] == 2);
    CHECK(CGangWars::GangRatings[1] == 1);
    CHECK(CGangWars::GangRatings[2] == 0);
    stub_totalNavZones = 8;

    // StartOffensiveGangWar: ranking + ferocity
    ResetState();
    g_zoneInfoArr[1].aGangStrengths[0] = 20;
    g_zoneInfoArr[1].aGangStrengths[2] = 10;
    CGangWars::Provocation = 3.0f;
    stub_timeMs = 5000;
    CGangWars::StartOffensiveGangWar();
    CHECK(CGangWars::State == 1);
    CHECK(CGangWars::Gang1 == 0 && CGangWars::Gang2 == 0);  // 20 > 10/3
    CHECK(CGangWars::WarFerocity == 5);  // (30-1)/5
    CHECK(CGangWars::Provocation == 0.0f);
    CHECK(std::strcmp(g_lastMessage, "GW_PROV") == 0);
    CHECK(g_zoneInfoArr[1].RadarRed == 0xFF);
    CHECK(g_zoneInfoArr[1].RadarMode == 2);
    // Quirk: gang >= 4 strongest can only become Gang2.
    ResetState();
    g_zoneInfoArr[1].aGangStrengths[0] = 10;
    g_zoneInfoArr[1].aGangStrengths[5] = 40;
    CGangWars::Gang1 = 2;
    CGangWars::StartOffensiveGangWar();
    CHECK(CGangWars::Gang1 == 0);  // gang 5 never becomes Gang1
    // Final max > second/3 override (TERAMATI) then sets Gang2=Gang1.
    CHECK(CGangWars::Gang2 == 0);
    // Total > 44: ferocity 2 quirk.
    ResetState();
    g_zoneInfoArr[1].aGangStrengths[0] = 50;
    CGangWars::StartOffensiveGangWar();
    CHECK(CGangWars::WarFerocity == 2);

    // PickZoneToAttack + StartDefensiveGangWar
    ResetState();
    stub_totalNavZones = 3;
    g_navZoneArr[0].ZoneInfoIndex = 1;
    g_zoneInfoArr[1].aGangStrengths[0] = 25;  // enemy zone
    g_navZoneArr[0].x1 = 1000;
    g_navZoneArr[0].x2 = 1100;
    g_navZoneArr[0].y1 = 1000;
    g_navZoneArr[0].y2 = 1100;
    g_navZoneArr[1].ZoneInfoIndex = 2;
    g_zoneInfoArr[2].aGangStrengths[1] = 20;  // player zone
    g_navZoneArr[1].x1 = 1000;
    g_navZoneArr[1].x2 = 1100;
    g_navZoneArr[1].y1 = 1000;
    g_navZoneArr[1].y2 = 1100;
    g_navZoneArr[2].ZoneInfoIndex = 0;
    CHECK(CGangWars::PickZoneToAttack());
    CHECK(CGangWars::Gang1 == 0);
    CHECK(CGangWars::PointOfAttack.x == 1050.0f);
    CHECK(CGangWars::PointOfAttack.y == 1050.0f);
    CHECK(CGangWars::PointOfAttack.z == 10.0f);
    CGangWars::StartDefensiveGangWar();
    CHECK(CGangWars::State2 == 1);
    CHECK(CGangWars::RadarBlip == 77);
    CHECK(std::strcmp(g_lastHelp, "GW_ATK") == 0);
    CHECK(g_zoneInfoArr[2].RadarRed == 0xFF);
    stub_totalNavZones = 8;

    // TellStreamingWhichGangsAreNeeded
    ResetState();
    int32 gangs = 0;
    CGangWars::TellStreamingWhichGangsAreNeeded(&gangs);
    CHECK(gangs == 0);  // State2 inactive
    CGangWars::State2 = 1;
    CGangWars::Gang1 = 2;
    CGangWars::PointOfAttack = CVector(100.0f, 0.0f, 0.0f);
    CGangWars::TellStreamingWhichGangsAreNeeded(&gangs);
    CHECK(gangs == (1 << 2));
    CGangWars::PointOfAttack = CVector(1000.0f, 0.0f, 0.0f);
    gangs = 0;
    CGangWars::TellStreamingWhichGangsAreNeeded(&gangs);
    CHECK(gangs == 0);

    // PedStreamedInForThisGang / PickStreamedInPedForThisGang
    ResetState();
    stub_m_TranslationArray[18][0] = 3;  // gang 0 -> group 3
    stub_m_PedGroups[3][0] = 102;
    stub_m_PedGroups[3][1] = 103;
    stub_m_nNumPedsInGroup[3] = 2;
    std::memset(stub_ms_aInfoForModel, 0, sizeof(stub_ms_aInfoForModel));
    CHECK(!CGangWars::PedStreamedInForThisGang(0));
    stub_ms_aInfoForModel[103 * 0x14 + 0x10] = 1;
    CHECK(CGangWars::PedStreamedInForThisGang(0));
    int32 model = -1;
    bool picked = false;
    for (int i = 0; i < 4 && !picked; i++)
        picked = CGangWars::PickStreamedInPedForThisGang(0, &model);
    CHECK(picked && model == 103);

    // Save / Load round trip
    ResetState();
    CGangWars::State = 4;
    CGangWars::State2 = 1;
    CGangWars::Gang1 = 2;
    CGangWars::Gang2 = 0;
    CGangWars::WarFerocity = 3;
    CGangWars::FightTimer = 12345;
    CGangWars::RadarBlip = 55;
    CGangWars::TerritoryUnderControlPercentage = 0.5f;
    CGangWars::Difficulty = 0.25f;
    CGangWars::PointOfAttack = CVector(1.0f, 2.0f, 3.0f);
    CGangWars::pZoneInfoToFightOver = &g_zoneInfoArr[6];
    CGangWars::pZoneToFightOver = &g_navZoneArr[7];
    g_saveLen = 0;
    CHECK(CGangWars::Save());
    CHECK(g_saveLen == 4 + 0x60);
    int32 savedSize;
    std::memcpy(&savedSize, g_saveBuf, 4);
    CHECK(savedSize == 0x60);
    ResetState();
    g_loadPos = 0;
    CHECK(CGangWars::Load());
    CHECK(CGangWars::State == 4 && CGangWars::State2 == 1);
    CHECK(CGangWars::Gang1 == 2 && CGangWars::Gang2 == 0);
    CHECK(CGangWars::WarFerocity == 3 && CGangWars::FightTimer == 12345);
    CHECK(CGangWars::RadarBlip == 55);
    CHECK(CGangWars::TerritoryUnderControlPercentage == 0.5f);
    CHECK(CGangWars::PointOfAttack.x == 1.0f);
    CHECK(CGangWars::pZoneInfoToFightOver == &g_zoneInfoArr[6]);
    CHECK(CGangWars::pZoneToFightOver == &g_navZoneArr[7]);

    // EndGangWar defensive: enemy gains 3 per released ped (pool empty)
    ResetState();
    CGangWars::State2 = 2;
    g_zoneInfoArr[1].aGangStrengths[0] = 10;
    g_zoneInfoArr[1].aGangStrengths[1] = 20;
    CGangWars::EndGangWar(false);
    CHECK(CGangWars::State == 0 && CGangWars::State2 == 0);
    CHECK(g_zoneInfoArr[1].aGangStrengths[0] == 10);  // 0 released

    // AttackWaveOvercome with fake pool: 1 alive far -> overcome
    ResetState();
    alignas(16) static char pedObjects[0x9C8 * 2];
    static int8 pedFlags[2];
    std::memset(pedObjects, 0, sizeof(pedObjects));
    pedFlags[0] = 0;   // free slot marker per pool convention
    pedFlags[1] = 1;
    g_pedPool = {pedObjects, pedFlags, 2, 0};
    char* ped1 = pedObjects + 0x9C8;
    At<uint32>(ped1, 0x58C) = 1u << 12;
    At<int32>(ped1, 0x54C) = 0;
    At<CVector>(ped1, 0x8) = CVector(1000.0f, 0.0f, 0.0f);
    CHECK(CGangWars::AttackWaveOvercome());  // alive 1, close 0
    At<CVector>(ped1, 0x8) = CVector(10.0f, 0.0f, 0.0f);
    CHECK(!CGangWars::AttackWaveOvercome());  // close 1
    At<int32>(ped1, 0x54C) = 54;              // dead
    CHECK(CGangWars::AttackWaveOvercome());
    CHECK((At<uint32>(ped1, 0x58C) & (1u << 12)) == 0);
    // ReleasePedsInAttackWave count + blip clear
    At<int32>(ped1, 0x54C) = 0;
    At<uint32>(ped1, 0x58C) = (1u << 12) | (1u << 13);
    int clears = g_clearBlipCount;
    CHECK(CGangWars::ReleasePedsInAttackWave(true, false) == 1);
    CHECK(g_clearBlipCount == clears + 1);
    CHECK(At<uint32>(ped1, 0x58C) == 0);

    // CreateAttackWave: models not loaded -> request + false
    ResetState();
    std::memset(stub_ms_aInfoForModel, 0, sizeof(stub_ms_aInfoForModel));
    stub_m_TranslationArray[18][0] = 3;
    stub_m_TranslationArray[20][0] = 4;
    stub_m_PedGroups[3][0] = 102;
    stub_m_PedGroups[4][0] = 104;
    stub_m_nNumPedsInGroup[3] = 1;
    stub_m_nNumPedsInGroup[4] = 1;
    int requests = g_requestCount;
    CHECK(!CGangWars::CreateAttackWave(1, 0));
    CHECK(g_requestCount > requests);
    // Load everything: wave spawns peds + health pickup.
    for (int m : {102, 104, 346, 352})
        stub_ms_aInfoForModel[m * 0x14 + 0x10] = 1;
    g_pedPool = {g_pedArena, g_pedArenaFlags, 64, 0};
    std::memset(g_pedArenaFlags, 1, sizeof(g_pedArenaFlags));
    g_arenaNext = 0;
    int civilians = g_civilianCount;
    int pickups = g_pickupCount;
    CHECK(CGangWars::CreateAttackWave(1, 0));
    CHECK(g_civilianCount > civilians);
    CHECK(g_lastCivilianType == 7);  // Gang1 + 7
    CHECK(g_pickupCount == pickups + 1);
    CHECK(g_lastPickupModel == stub_MI_HEALTH);

    // CreateDefendingGroup: node at (800,800), player far -> spawns
    ResetState();
    stub_m_TranslationArray[18][0] = 3;
    stub_m_PedGroups[3][0] = 102;
    stub_m_nNumPedsInGroup[3] = 1;
    stub_ms_aInfoForModel[102 * 0x14 + 0x10] = 1;
    // Node array pointer at ThePaths+0x1008 (area 0).
    At<void*>(stub_ThePaths, 0x1008) = g_nodeArray;
    At<int16>(g_nodeArray, 0x10) = 6400;  // 800.0
    At<int16>(g_nodeArray, 0x12) = 6400;
    At<int16>(g_nodeArray, 0x14) = 80;    // 10.0
    CGangWars::PointOfAttack = CVector(800.0f, 800.0f, 10.0f);
    g_pedPool = {g_pedArena, g_pedArenaFlags, 64, 0};
    std::memset(g_pedArenaFlags, 1, sizeof(g_pedArenaFlags));
    g_arenaNext = 0;
    civilians = g_civilianCount;
    CHECK(CGangWars::CreateDefendingGroup(-1));
    CHECK(g_civilianCount > civilians);
    // Player too close to node -> false.
    g_playerCoors = CVector(810.0f, 800.0f, 10.0f);
    CHECK(!CGangWars::CreateDefendingGroup(-1));

    // Update: provocation triggers offensive war
    ResetState();
    g_zoneInfoArr[1].aGangStrengths[0] = 20;
    CGangWars::Provocation = 3.0f;
    stub_timeStep = 1.0f;
    CGangWars::Update();
    CHECK(CGangWars::State == 1);

    if (failures == 0)
        std::printf("test_gang_wars: all checks passed\n");
    return failures ? 1 : 0;
}
