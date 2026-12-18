// Host tests for CCheat (reversed, not verified on device).
// All external symbols Cheat.cpp needs are stubbed here only.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../source/game/Core/Cheat.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// Protected CCheat storage, reached by asm label.
extern uint8 g_active[] asm("_ZN6CCheat15m_aCheatsActiveE");
extern char g_cheatString[] asm("_ZN6CCheat13m_CheatStringE");
extern uint32 g_hashKeys[] asm("_ZN6CCheat16m_aCheatHashKeysE");
extern void (*g_functions[])() asm("_ZN6CCheat17m_aCheatFunctionsE");
extern const char* g_strings[] asm("_ZN6CCheat15m_aCheatStringsE");

// ---- fake objects -------------------------------------------------
alignas(16) static char g_ped[0x1000];
alignas(16) static char g_ped2[0x1000];
alignas(16) static char g_mat[0x50];
alignas(16) static char g_data[0x400];       // *(ped + 0x540)
alignas(16) static char g_wanted[0x100];     // **(ped + 0x540)
alignas(16) static char g_clothes[0x100];    // *(g_data + 8)
alignas(16) static char g_pad[0x200];
alignas(16) static char g_vehicle[0x1000];
alignas(16) static char g_vehVtable[0x400];
alignas(16) static char g_modelInfo[0x100];
alignas(16) static char g_colModel[0x100];
static void* g_playerVehicle = nullptr;
static void* g_jetpackTask = nullptr;
static bool g_affectsPed = true;
static bool g_released = false;
static bool g_doubleTap = false;
static int g_selected = -1;
static char g_selectedText[256] = "";
static int g_inputType = 0;
static bool g_onMission = false;
static char g_pressedKeys[256] = {};

// ---- call recording ------------------------------------------------
static int g_giveWeaponCount = 0;
static int g_lastWeapon = -1;
static uint32 g_lastAmmo = 0;
static int g_delayedCount = 0;
static int g_currentWeapon = -1;
static int g_requestCount = 0;
static int g_lastRequestModel = -1;
static int g_lastRequestFlags = -1;
static int g_loadAllCount = 0;
static int g_deletableCount = 0;
static int g_statCount = 0;
static int g_lastStat = -1;
static float g_lastStatValue = 0;
static int g_incrementCount = 0;
static int g_weather = -999;
static int g_releaseWeather = 0;
static int g_rebuildCount = 0;
static int g_clothesCount = 0;
static char g_lastClothesTex[64] = "";
static int g_streamPeds[8];
static int g_streamCount = 0;
static int g_wantedLevel = -1;
static int g_helpCount = 0;
static char g_lastHelp[64] = "";
static int g_eventAddCount = 0;
static int g_hateCount = 0;
static int g_acqCount = 0;
static int g_pickupCount = 0;
static int g_worldAddCount = 0;
static void* g_worldAdded = nullptr;
static int g_clearSpaceCount = 0;
static int g_placeRoadCount = 0;
static int g_ctorCount = 0;
static int g_lastCtorModel = -1;
static std::size_t g_lastAllocSize = 0;
static int g_createListCount = 0;
static int g_lastListCount = 0;
static int g_lastListId = -1;
static const char* g_lastListFirst = nullptr;
static const char* g_lastListSecond = nullptr;
static int g_deleteWidgetCount = 0;
static int g_lastDeletedWidget = -1;
static int g_startPauseCount = 0;
static int g_endPauseCount = 0;
static int g_clearTapCount = 0;
static int g_toggleFpsCount = 0;
static int g_slotHandleCount = 0;
static int g_blowUpCount = 0;
static int g_fixCount = 0;
static int g_trailerAttachCount = 0;
static int g_reclassifyCount = 0;

template <typename T>
static T& At(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

// ---- stub variables -------------------------------------------------
uint8 g_dbgInvincible asm("_ZN10CPlayerPed22bDebugPlayerInvincibleE");
uint8 g_dbgTargetting asm("_ZN10CPlayerPed16bDebugTargettingE");
uint8 g_dbgTap asm("_ZN10CPlayerPed17bDebugTapToTargetE");
alignas(16) char g_infoForModel[0x14 * 0x400]
    asm("_ZN10CStreaming16ms_aInfoForModelE");
void* g_modelInfoPtrs[1024] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
uint8 g_onlyGang asm("_ZN11CPopulation30m_bOnlyCreateRandomGangMembersE");
uint8 g_cutscene asm("_ZN12CCutsceneMgr10ms_runningE");
uint8 g_heatHaze asm("_ZN12CPostEffects13m_bHeatHazeFXE");
void* g_widgets[256] asm("_ZN15CTouchInterface10m_pWidgetsE");
float g_lastScroll asm("_ZN15CWidgetListText13m_fLastScrollE");
float g_scrollCheat asm("_ZN4CPad18m_fLastCheatScrollE");
float g_scrollCar asm("_ZN4CPad21m_fLastCarCheatScrollE");
float g_scrollMission asm("_ZN4CPad24m_fLastMissionSkipScrollE");
uint8 g_clockHours asm("_ZN6CClock18ms_nGameClockHoursE");
uint8 g_clockMinutes asm("_ZN6CClock20ms_nGameClockMinutesE");
uint8 g_clockSeconds asm("_ZN6CClock20ms_nGameClockSecondsE");
uint8 g_clockDays asm("_ZN6CClock17ms_nGameClockDaysE");
struct FakePool {
    void* objects;
    int8* flags;
    int32 size;
    int32 firstFree;
};
static FakePool g_pedPool;
static FakePool g_vehiclePool;
FakePool* g_pPedPool asm("_ZN6CPools11ms_pPedPoolE") = &g_pedPool;
FakePool* g_pVehiclePool asm("_ZN6CPools15ms_pVehiclePoolE") =
    &g_vehiclePool;
bool g_userPause asm("_ZN6CTimer11m_UserPauseE");
float g_timeScale asm("_ZN6CTimer13ms_fTimeScaleE") = 1.0f;
uint32 g_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
uint8 g_playerInFocus asm("_ZN6CWorld13PlayerInFocusE");
alignas(16) char g_players[0x1D8 * 2] asm("_ZN6CWorld7PlayersE");
float g_rain asm("_ZN8CWeather4RainE");
float g_wind asm("_ZN8CWeather4WindE");
alignas(16) char g_hateVtable[0x100]
    asm("_ZTV25CEventAcquaintancePedHate");
uint16 MI_PICKUP_ADRENALINE = 0x1234;
alignas(16) char TheText[0x100];
int16 numMissions[6];
char missionLabel[24576];
char missionList[16384];
int currentMissionPage;
int SkipToMissionPage;
int SkipToMissionNumber;
int currentSkipToMissionNumber;
int missionReplaySetting;
uint8 DoMissionCleanup;

// ---- stub functions -------------------------------------------------
void* stubFindPlayerPed(int) asm("_Z13FindPlayerPedi");
void* stubFindPlayerPed(int) { return g_ped; }
void* stubFindPlayerVehicle(int, bool) asm("_Z17FindPlayerVehicleib");
void* stubFindPlayerVehicle(int, bool) { return g_playerVehicle; }
void* stubGetPad(int) asm("_ZN4CPad6GetPadEi");
void* stubGetPad(int) { return g_pad; }
int stubRsKey(int key) asm("_Z13RsKeyToOSWKey10RsKeyCodes");
int stubRsKey(int key) { return key; }
bool stubKeyPressed(int key) asm("_Z19LIB_KeyboardPressed13OSKeyboardKey");
bool stubKeyPressed(int key) {
    return key >= 0 && key < 256 && g_pressedKeys[key];
}
uint32 stubGetKey(const char* s) asm("_ZN7CKeyGen6GetKeyEPKc");
uint32 stubGetKey(const char* s) {  // real CKeyGen CRC
    uint32 crc = 0xFFFFFFFFu;
    for (const unsigned char* p =
             reinterpret_cast<const unsigned char*>(s);
         *p; ++p) {
        crc ^= *p;
        for (int i = 0; i < 8; ++i)
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
    }
    return crc;  // GetKey has no final xor
}
void stubGiveWeapon(void*, int weapon, uint32 ammo, bool)
    asm("_ZN4CPed10GiveWeaponE11eWeaponTypejb");
void stubGiveWeapon(void*, int weapon, uint32 ammo, bool) {
    ++g_giveWeaponCount;
    g_lastWeapon = weapon;
    g_lastAmmo = ammo;
}
void stubGiveDelayed(void*, int weapon, uint32 ammo)
    asm("_ZN4CPed17GiveDelayedWeaponE11eWeaponTypej");
void stubGiveDelayed(void*, int weapon, uint32 ammo) {
    ++g_delayedCount;
    g_lastWeapon = weapon;
    g_lastAmmo = ammo;
}
void stubSetCurrent(void*, int weapon)
    asm("_ZN4CPed16SetCurrentWeaponE11eWeaponType");
void stubSetCurrent(void*, int weapon) { g_currentWeapon = weapon; }
bool stubIsPlayer(const void* self) asm("_ZNK4CPed8IsPlayerEv");
bool stubIsPlayer(const void* self) { return self == g_ped; }
void stubCheatWanted(void*, int level)
    asm("_ZN10CPlayerPed16CheatWantedLevelEi");
void stubCheatWanted(void*, int level) { g_wantedLevel = level; }
void stubClearTarget(void*) asm("_ZN10CPlayerPed17ClearWeaponTargetEv");
void stubClearTarget(void*) {}
void stubRequestModel(int model, int flags)
    asm("_ZN10CStreaming12RequestModelEii");
void stubRequestModel(int model, int flags) {
    ++g_requestCount;
    g_lastRequestModel = model;
    g_lastRequestFlags = flags;
    At<uint8>(g_infoForModel, model * 0x14 + 0x10) = 1;  // loaded
}
void stubLoadAll(bool) asm("_ZN10CStreaming22LoadAllRequestedModelsEb");
void stubLoadAll(bool) { ++g_loadAllCount; }
void stubSetDeletable(int) asm("_ZN10CStreaming19SetModelIsDeletableEi");
void stubSetDeletable(int) { ++g_deletableCount; }
void stubSetTxdDeletable(int)
    asm("_ZN10CStreaming22SetModelTxdIsDeletableEi");
void stubSetTxdDeletable(int) { ++g_deletableCount; }
void stubReclassify() asm("_ZN10CStreaming20ReclassifyLoadedCarsEv");
void stubReclassify() { ++g_reclassifyCount; }
void stubStreamPeds(int* models)
    asm("_ZN10CStreaming25StreamPedsIntoRandomSlotsEPi");
void stubStreamPeds(int* models) {
    ++g_streamCount;
    std::memcpy(g_streamPeds, models, sizeof(g_streamPeds));
}
void stubSetStat(uint16 stat, float value)
    asm("_ZN6CStats12SetStatValueEtf");
void stubSetStat(uint16 stat, float value) {
    ++g_statCount;
    g_lastStat = stat;
    g_lastStatValue = value;
}
void stubIncrementStat(uint16, float) asm("_ZN6CStats13IncrementStatEtf");
void stubIncrementStat(uint16, float) { ++g_incrementCount; }
void stubForceWeather(int16 w) asm("_ZN8CWeather15ForceWeatherNowEs");
void stubForceWeather(int16 w) { g_weather = w; }
void stubReleaseWeather() asm("_ZN8CWeather14ReleaseWeatherEv");
void stubReleaseWeather() { ++g_releaseWeather; }
void stubSetClock(uint8 h, uint8 m, uint8 s)
    asm("_ZN6CClock12SetGameClockEhhh");
void stubSetClock(uint8 h, uint8 m, uint8 s) {
    g_clockHours = h;
    g_clockMinutes = m;
    g_clockSeconds = s;
}
void stubRebuild(void*, bool) asm("_ZN8CClothes13RebuildPlayerEP10CPlayerPedb");
void stubRebuild(void*, bool) { ++g_rebuildCount; }
void stubSetTexture(void*, const char* tex, const char*, int)
    asm("_ZN15CPedClothesDesc18SetTextureAndModelEPKcS1_i");
void stubSetTexture(void*, const char* tex, const char*, int) {
    ++g_clothesCount;
    std::strncpy(g_lastClothesTex, tex, sizeof(g_lastClothesTex) - 1);
}
uint32 stubGetPedFlag(int type) asm("_ZN8CPedType10GetPedFlagEi");
uint32 stubGetPedFlag(int type) { return 1u << type; }
void stubSetPedTypeAcq(int, int, uint32)
    asm("_ZN8CPedType24SetPedTypeAsAcquaintanceEiij");
void stubSetPedTypeAcq(int, int, uint32) { ++g_acqCount; }
void stubSetAsAcq(void*, int, uint32)
    asm("_ZN13CAcquaintance17SetAsAcquaintanceEij");
void stubSetAsAcq(void*, int, uint32) { ++g_acqCount; }
void stubEventAcqCtor(void*, void*)
    asm("_ZN21CEventAcquaintancePedC1EP4CPed");
void stubEventAcqCtor(void*, void*) { ++g_hateCount; }
void stubEventAcqDtor(void*) asm("_ZN21CEventAcquaintancePedD1Ev");
void stubEventAcqDtor(void*) {}
void stubEventGroupAdd(void*, void*, bool)
    asm("_ZN11CEventGroup3AddER6CEventb");
void stubEventGroupAdd(void*, void*, bool) { ++g_eventAddCount; }
void* stubGetClosest(const void*)
    asm("_ZNK11CPedScanner20GetClosestPedInRangeEv");
void* stubGetClosest(const void*) { return g_ped2; }
void* stubGetJetpack(const void*)
    asm("_ZNK16CPedIntelligence14GetTaskJetPackEv");
void* stubGetJetpack(const void*) { return g_jetpackTask; }
void stubCalcCtor(void*, const void*, float, int, int, bool)
    asm("_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf11eWeaponType14ePedPieceTypesb");
void stubCalcCtor(void*, const void*, float, int, int, bool) {}
void stubCalcDtor(void*)
    asm("_ZN28CPedDamageResponseCalculatorD1Ev");
void stubCalcDtor(void*) {}
void stubCompute(void*, void*, void*, bool)
    asm("_ZN28CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR18CPedDamageResponseb");
void stubCompute(void*, void*, void*, bool) { ++g_eventAddCount; }
void stubEventDamageCtor(void*, void*, uint32, int, int, uint8, bool,
                         bool)
    asm("_ZN12CEventDamageC1EP7CEntityj11eWeaponType14ePedPieceTypeshbb");
void stubEventDamageCtor(void*, void*, uint32, int, int, uint8, bool,
                         bool) {}
void stubEventDamageDtor(void*) asm("_ZN12CEventDamageD1Ev");
void stubEventDamageDtor(void*) {}
bool stubAffectsPed(const void*, void*)
    asm("_ZNK12CEventDamage10AffectsPedEP4CPed");
bool stubAffectsPed(const void*, void*) { return g_affectsPed; }
void* stubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* stubTaskNew(std::size_t size) {
    g_lastAllocSize = size;
    return std::calloc(1, size);
}
void stubJetpackCtor(void*, const void*, float, int, void*)
    asm("_ZN18CTaskSimpleJetPackC1EPK7CVectorfiP7CEntity");
void stubJetpackCtor(void*, const void*, float, int, void*) {
    ++g_ctorCount;
}
void stubScriptCmdCtor(void*, int, void*, bool)
    asm("_ZN19CEventScriptCommandC1EiP5CTaskb");
void stubScriptCmdCtor(void*, int, void*, bool) {}
void stubScriptCmdDtor(void*) asm("_ZN19CEventScriptCommandD1Ev");
void stubScriptCmdDtor(void*) {}
void stubPickup(uint16, int)
    asm("_ZN8CPickups29GivePlayerGoodiesWithPickUpMIEti");
void stubPickup(uint16, int) { ++g_pickupCount; }
uint16* stubTextGet(void*, const char*) asm("_ZN5CText3GetEPKc");
uint16* stubTextGet(void*, const char*) {
    static uint16 text[4] = {0};
    return text;
}
void stubHelp(const char* key, uint16*, bool, bool, bool, uint32)
    asm("_ZN4CHud14SetHelpMessageEPKcPtbbbj");
void stubHelp(const char* key, uint16*, bool, bool, bool, uint32) {
    ++g_helpCount;
    std::strncpy(g_lastHelp, key, sizeof(g_lastHelp) - 1);
}
void stubClearSpace(const void*, void*)
    asm("_ZN11CTheScripts26ClearSpaceForMissionEntityERK7CVectorP7CEntity");
void stubClearSpace(const void*, void*) { ++g_clearSpaceCount; }
uint8 stubOnMission() asm("_ZN11CTheScripts18IsPlayerOnAMissionEv");
uint8 stubOnMission() { return g_onMission ? 1 : 0; }
void stubWorldAdd(void* entity) asm("_ZN6CWorld3AddEP7CEntity");
void stubWorldAdd(void* entity) {
    ++g_worldAddCount;
    g_worldAdded = entity;
}
void stubSetRotate(void* self, float, float, float heading)
    asm("_ZN7CMatrix9SetRotateEfff");
void stubSetRotate(void* self, float, float, float heading) {
    // Keep it simple: zero the matrix, remember heading in xy.
    std::memset(self, 0, 0x40);
    At<float>(self, 0x10) = heading;
}
void* stubVehicleNew(std::size_t size) asm("_ZN8CVehiclenwEm");
void* stubVehicleNew(std::size_t size) {
    g_lastAllocSize = size;
    return std::calloc(1, size > 0x1000 ? size : 0x1000);
}
static void VehicleCtor(void* self, int model) {
    ++g_ctorCount;
    g_lastCtorModel = model;
    At<int16>(self, 0x32) = static_cast<int16>(model);
    At<void*>(self, 0x18) = g_mat;
    At<void*>(self, 0) = g_vehVtable;
}
#define VEHICLE_CTOR(name, mangled)                    \
    void name(void*, int, uint8) asm(mangled);         \
    void name(void* self, int model, uint8) {          \
        VehicleCtor(self, model);                      \
    }
VEHICLE_CTOR(stubBikeCtor, "_ZN5CBikeC1Eih")
VEHICLE_CTOR(stubBmxCtor, "_ZN4CBmxC1Eih")
VEHICLE_CTOR(stubBoatCtor, "_ZN5CBoatC1Eih")
VEHICLE_CTOR(stubHeliCtor, "_ZN5CHeliC1Eih")
VEHICLE_CTOR(stubMonsterCtor, "_ZN13CMonsterTruckC1Eih")
VEHICLE_CTOR(stubPlaneCtor, "_ZN6CPlaneC1Eih")
VEHICLE_CTOR(stubQuadCtor, "_ZN9CQuadBikeC1Eih")
VEHICLE_CTOR(stubTrailerCtor, "_ZN8CTrailerC1Eih")
void stubAutoCtor(void*, int, uint8, uint8)
    asm("_ZN11CAutomobileC1Eihh");
void stubAutoCtor(void* self, int model, uint8, uint8) {
    VehicleCtor(self, model);
}
void stubAutoPlace(void*) asm("_ZN11CAutomobile19PlaceOnRoadProperlyEv");
void stubAutoPlace(void*) { ++g_placeRoadCount; }
void stubBikePlace(void*) asm("_ZN5CBike19PlaceOnRoadProperlyEv");
void stubBikePlace(void*) { ++g_placeRoadCount; }
int stubGetSelected(void*, char* buffer)
    asm("_ZN11CWidgetList16GetSelectedEntryEPc");
int stubGetSelected(void*, char* buffer) {
    std::strcpy(buffer, g_selectedText);
    return g_selected;
}
void stubDeleteWidget(int id)
    asm("_ZN15CTouchInterface12DeleteWidgetENS_9WidgetIDsE");
void stubDeleteWidget(int id) {
    ++g_deleteWidgetCount;
    g_lastDeletedWidget = id;
    g_widgets[id] = nullptr;
}
bool stubIsReleased(int, void*, int)
    asm("_ZN15CTouchInterface10IsReleasedENS_9WidgetIDsEP9CVector2Di");
bool stubIsReleased(int, void*, int) { return g_released; }
bool stubIsDoubleTapped(int, bool, int)
    asm("_ZN15CTouchInterface14IsDoubleTappedENS_9WidgetIDsEbi");
bool stubIsDoubleTapped(int, bool, int) { return g_doubleTap; }
void stubClearTap(int)
    asm("_ZN15CTouchInterface15ClearTapHistoryENS_9WidgetIDsE");
void stubClearTap(int) { ++g_clearTapCount; }
static void RecordList(const char** list, int count, int id) {
    ++g_createListCount;
    g_lastListCount = count;
    g_lastListId = id;
    g_lastListFirst = count > 0 ? list[0] : nullptr;
    g_lastListSecond = count > 1 ? list[1] : nullptr;
    g_widgets[id] = g_pad;  // pretend the widget now exists
}
void stubCreateList(const char** list, int count, int id, bool, bool,
                    bool)
    asm("_ZN15CTouchInterface20CreateListTextWidgetEPPKciNS_9WidgetIDsEbbb");
void stubCreateList(const char** list, int count, int id, bool, bool,
                    bool) {
    RecordList(list, count, id);
}
void stubCreateListPos(const char** list, int count, int id, void*,
                       bool, bool, bool)
    asm("_ZN15CTouchInterface20CreateListTextWidgetEPPKciNS_9WidgetIDsER14WidgetPositionbbb");
void stubCreateListPos(const char** list, int count, int id, void*,
                       bool, bool, bool) {
    RecordList(list, count, id);
}
int stubHidType() asm("_ZN4CHID12GetInputTypeEv");
int stubHidType() { return g_inputType; }
bool stubHidReleased(int) asm("_ZN4CHID10IsReleasedE10HIDMapping");
bool stubHidReleased(int) { return false; }
void stubStartPause() asm("_ZN6CTimer14StartUserPauseEv");
void stubStartPause() {
    ++g_startPauseCount;
    g_userPause = true;
}
void stubEndPause() asm("_ZN6CTimer12EndUserPauseEv");
void stubEndPause() {
    ++g_endPauseCount;
    g_userPause = false;
}
void stubToggleFps() asm("_Z14ToggleDebugFPSv");
void stubToggleFps() { ++g_toggleFpsCount; }
#define SLOT_STUB(name, mangled)        \
    void name() asm(mangled);           \
    void name() { ++g_slotHandleCount; }
SLOT_STUB(stubSlotMelee, "_Z15HandleSlotMeleev")
SLOT_STUB(stubSlotOther, "_Z15HandleSlotOtherv")
SLOT_STUB(stubSlotThrow, "_Z15HandleSlotThrowv")
SLOT_STUB(stubSlotHandguns, "_Z18HandleSlotHandgunsv")
SLOT_STUB(stubSlotShotguns, "_Z18HandleSlotShotgunsv")
SLOT_STUB(stubSlotArtillery, "_Z19HandleSlotArtilleryv")
SLOT_STUB(stubSlotEquipment, "_Z19HandleSlotEquipmentv")
SLOT_STUB(stubSlotLongRifles, "_Z20HandleSlotLongRiflesv")
SLOT_STUB(stubSlotAssault, "_Z23HandleSlotAssaultRiflesv")
SLOT_STUB(stubSlotSmg, "_Z24HandleSlotSubmachineGunsv")

// ---- test scaffolding ------------------------------------------------
static void Reset() {
    std::memset(g_ped, 0, sizeof(g_ped));
    std::memset(g_ped2, 0, sizeof(g_ped2));
    std::memset(g_mat, 0, sizeof(g_mat));
    std::memset(g_data, 0, sizeof(g_data));
    std::memset(g_wanted, 0, sizeof(g_wanted));
    std::memset(g_pad, 0, sizeof(g_pad));
    std::memset(g_vehicle, 0, sizeof(g_vehicle));
    std::memset(g_players, 0, sizeof(g_players));
    std::memset(g_infoForModel, 0, sizeof(g_infoForModel));
    std::memset(g_modelInfoPtrs, 0, sizeof(g_modelInfoPtrs));
    std::memset(g_widgets, 0, sizeof(g_widgets));
    std::memset(g_active, 0, 111);
    g_cheatString[0] = '\0';
    At<void*>(g_ped, 0x18) = g_mat;
    At<void*>(g_ped2, 0x18) = g_mat;
    At<void*>(g_ped, 0x540) = g_data;
    At<void*>(g_ped2, 0x540) = g_data;
    At<void*>(g_data, 0) = g_wanted;
    At<void*>(g_data, 8) = g_clothes;
    At<void*>(g_ped, 0x538) = g_data;   // intelligence (event group +0xC8)
    At<void*>(g_ped2, 0x538) = g_data;
    At<float>(g_mat, 0x10) = 0.0f;      // xy
    At<float>(g_mat, 0x14) = 1.0f;      // yy (forward = +Y)
    At<float>(g_mat, 0x18) = 0.0f;      // zy
    At<float>(g_mat, 0x30) = 10.0f;     // tx
    At<float>(g_mat, 0x34) = 20.0f;     // ty
    At<float>(g_mat, 0x38) = 30.0f;     // tz
    std::memset(g_vehVtable, 0, sizeof(g_vehVtable));
    At<void*>(g_vehVtable, 0x150) =
        reinterpret_cast<void*>(+[](void*, void*, bool) {
            ++g_blowUpCount;
        });
    At<void*>(g_vehVtable, 0x198) =
        reinterpret_cast<void*>(+[](void*) { ++g_fixCount; });
    At<void*>(g_vehVtable, 0x1F0) =
        reinterpret_cast<void*>(+[](void*, void*, bool) {
            ++g_trailerAttachCount;
        });
    g_playerVehicle = nullptr;
    g_jetpackTask = nullptr;
    g_affectsPed = true;
    g_released = false;
    g_doubleTap = false;
    g_selected = -1;
    g_selectedText[0] = '\0';
    g_inputType = 0;
    g_onMission = false;
    std::memset(g_pressedKeys, 0, sizeof(g_pressedKeys));
    g_playerInFocus = 0;
    g_timeScale = 1.0f;
    g_userPause = false;
    g_cutscene = 0;
    g_heatHaze = 0;
    g_onlyGang = 0;
    CCheat::m_bHasPlayerCheated = 0;
    // pools: empty
    static int8 pedFlags[4] = {-1, -1, -1, -1};
    static int8 vehFlags[4] = {-1, -1, -1, -1};
    g_pedPool = {g_ped, pedFlags, 0, 0};
    g_vehiclePool = {g_vehicle, vehFlags, 0, 0};
    // model info for vehicle spawns
    std::memset(g_modelInfo, 0, sizeof(g_modelInfo));
    std::memset(g_colModel, 0, sizeof(g_colModel));
    At<void*>(g_modelInfo, 0x30) = g_colModel;
    At<float>(g_colModel, 0x24) = 3.0f;  // radius
    for (int i = 0; i < 1024; ++i)
        g_modelInfoPtrs[i] = g_modelInfo;
}

static void TypeCheat(const char* s) {
    for (; *s; ++s)
        CCheat::AddToCheatString(*s);
}

int main() {
    // ---- tables ---------------------------------------------------
    Reset();
    CHECK(CCheat::NUM_CHEATS == 111);
    CHECK(std::strcmp(CCheat::CheatLabel[0], "WEAPON1") == 0);
    // Quirk: labels 101..110 start with a space.
    CHECK(std::strcmp(CCheat::CheatLabel[101], " SLOT_HANDGUN") == 0);
    CHECK(g_strings[0] != nullptr &&
          std::strcmp(g_strings[0], "THUGSARMOURY") == 0);
    CHECK(g_strings[93] == nullptr && g_strings[110] == nullptr);
    CHECK(g_strings[19] != nullptr && g_strings[19][0] == '\0');
    // Quirk: hash table shifts by one from index 38.
    CHECK(g_hashKeys[38] == stubGetKey("NAEMDNANAEL"));
    CHECK(g_hashKeys[59] == 0 && g_hashKeys[90] == 0);
    CHECK(g_functions[0] == &CCheat::WeaponCheat1);
    CHECK(g_functions[18] == nullptr);  // FOGGYWEATHER flag-only
    CHECK(g_functions[100] == &CCheat::WeaponSlotCheat);
    CHECK(g_functions[110] == &CCheat::xboxHelperCheat);
    int nullFunctions = 0;
    for (int i = 0; i < 111; ++i)
        if (!g_functions[i])
            ++nullFunctions;
    CHECK(nullFunctions == 27);

    // ---- FindCheatIndex -------------------------------------------
    CHECK(CCheat::FindCheatIndex("WEAPON1") == 0);
    CHECK(CCheat::FindCheatIndex(" SLOT_HANDGUN") == 101);
    CHECK(CCheat::FindCheatIndex("SLOT_HANDGUN") == -1);
    CHECK(CCheat::FindCheatIndex("NOPE") == -1);

    // ---- toggles ----------------------------------------------------
    Reset();
    CCheat::PinkCarsCheat();
    CHECK(g_active[39] == 1 && g_active[40] == 0);
    CCheat::BlackCarsCheat();
    CHECK(g_active[40] == 1 && g_active[39] == 0);
    CCheat::BlackCarsCheat();
    CHECK(g_active[40] == 0);
    CCheat::MidnightCheat();
    CHECK(g_active[63] == 1 && g_clockHours == 0);
    CCheat::MidnightCheat();  // off: clock untouched
    CHECK(g_active[63] == 0);
    CCheat::DuskCheat();
    CHECK(g_clockHours == 21);
    CCheat::StormCheat();
    CHECK(g_weather == 16 && g_rain == 1.0f && g_wind == 1.0f);

    // ---- time scale bounds -----------------------------------------
    Reset();
    g_timeScale = 1.0f;
    CCheat::FastTimeCheat();
    CHECK(g_timeScale == 2.0f);
    g_timeScale = 4.0f;
    CCheat::FastTimeCheat();
    CHECK(g_timeScale == 4.0f);  // not < 4
    g_timeScale = 0.25f;
    CCheat::SlowTimeCheat();
    CHECK(g_timeScale == 0.25f);  // not > 0.25
    g_timeScale = 1.0f;
    CCheat::SlowTimeCheat();
    CHECK(g_timeScale == 0.5f);

    // ---- wanted ------------------------------------------------------
    Reset();
    At<int32>(g_wanted, 0x2C) = 0;
    CCheat::WantedLevelUpCheat();  // quirk: +2
    CHECK(g_wantedLevel == 2);
    At<int32>(g_wanted, 0x2C) = 4;
    CCheat::WantedLevelUpCheat();
    CHECK(g_wantedLevel == 6);
    CCheat::WantedLevelDownCheat();
    CHECK(g_wantedLevel == 0);
    CCheat::NotWantedCheat();
    CHECK(g_active[73] == 1 && g_wantedLevel == 0);
    CCheat::WantedCheat();
    CHECK(g_active[74] == 0 && g_wantedLevel == 6);  // no toggle

    // ---- money/armour/health (Players[0] quirk) ----------------------
    Reset();
    g_playerInFocus = 1;
    At<int32>(g_players, 0x1D8 + 0xF0) = 100;   // Players[1] money
    At<uint8>(g_players, 0x18C) = 75;           // Players[0] armour byte
    At<float>(g_players, 0x1D8 + 0x18C) = 10.0f;
    At<uint8>(g_players, 0x18B) = 200;          // Players[0] max health
    CCheat::MoneyArmourHealthCheat();
    CHECK(At<int32>(g_players, 0x1D8 + 0xF0) == 250100);
    CHECK(At<float>(g_ped, 0x6B4) == 75.0f);    // from Players[0]
    CHECK(At<float>(g_ped, 0x6AC) == 200.0f);
    // HealthCheat vehicle branch: type 0 clears +0xB00, vtable fix.
    g_playerVehicle = g_vehicle;
    At<float>(g_vehicle, 0x634) = 1.0f;
    At<int32>(g_vehicle, 0x734) = 0;
    At<int32>(g_vehicle, 0xB00) = 7;
    At<void*>(g_vehicle, 0) = g_vehVtable;
    At<void*>(g_vehVtable, 0x198) =
        reinterpret_cast<void*>(+[](void*) { ++g_fixCount; });
    CCheat::HealthCheat();
    CHECK(At<float>(g_vehicle, 0x634) == 1000.0f);
    CHECK(At<int32>(g_vehicle, 0xB00) == 0);
    CHECK(g_fixCount == 1);
    At<int32>(g_vehicle, 0x734) = 5;  // other type: no fix call
    CCheat::HealthCheat();
    CHECK(g_fixCount == 1);

    // ---- weapon cheat 1 ----------------------------------------------
    Reset();
    CCheat::WeaponCheat1();
    CHECK(g_giveWeaponCount >= 5);
    CHECK(g_requestCount >= 5);
    CHECK(g_lastRequestFlags == 2);
    CHECK(g_loadAllCount == 1);

    // ---- AddToCheatString ---------------------------------------------
    Reset();
    const int helpBefore = g_helpCount;
    const int incBefore = g_incrementCount;
    TypeCheat("THUGSARMOURY");
    CHECK(CCheat::m_bHasPlayerCheated == 1);
    CHECK(g_cheatString[0] == '\0');
    CHECK(std::strcmp(g_lastHelp, "YOUCHTD") == 0);
    CHECK(g_helpCount == helpBefore + 2);  // CHEAT1 + YOUCHTD
    CHECK(g_incrementCount == incBefore + 1);
    // Already active: CHEAT8, function still runs, no stat again.
    g_active[0] = 1;
    const int weaponsBefore = g_giveWeaponCount;
    TypeCheat("THUGSARMOURY");
    CHECK(std::strcmp(g_lastHelp, "CHEAT8") == 0);
    CHECK(g_giveWeaponCount > weaponsBefore);
    CHECK(g_incrementCount == incBefore + 1);
    // Shifted hash quirk: LEANANDMEAN toggles MADDRIVERS (38),
    // BUFFMEUP toggles TRAFFICLIGHTS (37), and THEGAMBLER's hash
    // is missing from the table entirely.
    Reset();
    TypeCheat("LEANANDMEAN");
    CHECK(g_active[38] == 1);
    Reset();
    TypeCheat("BUFFMEUP");
    CHECK(g_active[37] == 1);
    Reset();
    TypeCheat("THEGAMBLER");
    CHECK(CCheat::m_bHasPlayerCheated == 0);
    // Cutscene blocks input.
    Reset();
    g_cutscene = 1;
    TypeCheat("THUGSARMOURY");
    CHECK(CCheat::m_bHasPlayerCheated == 0);
    // DoCheats feeds pressed keys.
    Reset();
    for (const char* s = "THUGSARMOURY"; *s; ++s)
        g_pressedKeys[static_cast<uint8>(*s)] = 0;
    g_pressedKeys['T'] = 1;
    CCheat::DoCheats();
    CHECK(g_cheatString[0] == 'T');

    // ---- ResetCheats ---------------------------------------------------
    Reset();
    g_active[5] = 1;
    g_timeScale = 2.0f;
    CCheat::m_bHasPlayerCheated = 1;
    CCheat::ResetCheats();
    CHECK(g_active[5] == 0 && g_timeScale == 1.0f);
    CHECK(CCheat::m_bHasPlayerCheated == 0);
    CHECK(g_releaseWeather >= 1);

    // ---- VehicleCheat ----------------------------------------------------
    Reset();
    At<int32>(g_modelInfo, 0x6C) = 6;  // automobile
    void* veh = CCheat::VehicleCheat(0x1B0);
    CHECK(veh != nullptr);
    CHECK(g_lastCtorModel == 0x1B0);
    CHECK(g_lastAllocSize == 0xBC8);
    CHECK(g_worldAddCount == 1 && g_worldAdded == veh);
    CHECK(g_clearSpaceCount == 1);
    CHECK(g_placeRoadCount == 1);
    // Spawned at player pos + (radius 3 + 2) * forward (+Y).
    CHECK(At<float>(g_mat, 0x34) == 25.0f);
    CHECK(At<int32>(veh, 0x684) == 1);
    // Flag byte +0x5A is written on the matrix path too
    // (disasm ab39a4ce 0x3C3DF8, after the branches merge).
    CHECK(At<uint8>(veh, 0x5A) == 0x20);
    // Blocked while ped flag +0x4B set.
    At<uint8>(g_ped, 0x4B) = 1;
    CHECK(CCheat::VehicleCheat(0x1B0) == nullptr);
    // Tank shortcut.
    Reset();
    At<int32>(g_modelInfo, 0x6C) = 6;
    CCheat::TankCheat();
    CHECK(g_lastCtorModel == 0x1B0);

    // ---- TankerCheat ------------------------------------------------------
    Reset();
    At<int32>(g_modelInfo, 0x6C) = 6;
    const int ctorBefore = g_ctorCount;
    CCheat::TankerCheat();
    CHECK(g_ctorCount == ctorBefore + 2);  // tanker + trailer
    CHECK(g_lastCtorModel == 0x248);
    CHECK(g_lastRequestFlags == 0);  // quirk: flags 0 for trailer

    // ---- Suicide / Jetpack / Driveby / Adrenaline -------------------------
    Reset();
    const int eventsBefore = g_eventAddCount;
    CCheat::SuicideCheat();
    CHECK(g_eventAddCount > eventsBefore);  // compute + add
    Reset();
    g_jetpackTask = g_pad;  // already has jetpack: no-op
    const int ctor0 = g_ctorCount;
    CCheat::JetpackCheat();
    CHECK(g_ctorCount == ctor0);
    g_jetpackTask = nullptr;
    CCheat::JetpackCheat();
    CHECK(g_ctorCount == ctor0 + 1);
    CHECK(g_lastAllocSize == 0x90);
    Reset();
    CCheat::DrivebyCheat();  // grants on toggle ON path (disasm
                             // ab39a4ce 0x3C2D28: old != 0 returns)
    CHECK(g_active[81] == 1 && g_delayedCount == 1);
    CCheat::DrivebyCheat();
    CHECK(g_active[81] == 0 && g_delayedCount == 1);
    CHECK(g_lastWeapon == 0x1C && g_currentWeapon == 0x1C);
    Reset();
    CCheat::AdrenalineCheat();
    CHECK(g_active[79] == 1 && g_pickupCount == 1);
    At<uint16>(g_data, 0x48) = 0xFFFF;
    CCheat::AdrenalineCheat();
    CHECK(g_active[79] == 0);
    CHECK((At<uint16>(g_data, 0x48) & 2) == 0);

    // ---- population cheats --------------------------------------------------
    Reset();
    CCheat::ElvisLivesCheat();
    CHECK(g_streamPeds[0] == 82 && g_streamPeds[3] == -2);
    CCheat::VillagePeopleCheat();
    CHECK(g_streamPeds[0] == 27 && g_active[23] == 1);
    Reset();
    CCheat::BeachPartyCheat();
    CHECK(g_active[49] == 1 && g_weather == 0);
    CHECK(g_clothesCount == 4);
    CCheat::ClearVehiclePopulationCheats(
        CCheat::ALLCARSARESHIT_CHEAT);
    CHECK(g_active[49] == 0);  // beach party toggled off
    Reset();
    g_active[54] = 1;
    g_active[55] = 1;
    CCheat::ClearVehiclePopulationCheats(CCheat::BEACHPARTY_CHEAT);
    CHECK(g_active[54] == 0 && g_active[55] == 0);
    Reset();
    CCheat::NinjaCheat();
    CHECK(g_active[52] == 1 && g_active[40] == 1 && g_active[39] == 0);
    CHECK(g_lastWeapon == 8 && g_currentWeapon == 8);

    // ---- Mayhem / EverybodyAttacks -------------------------------------------
    Reset();
    static char pedPoolObjs[0x9C8 * 2];
    static int8 pedPoolFlags[2] = {0, 0};
    std::memcpy(pedPoolObjs, g_ped, 0x100);
    std::memcpy(pedPoolObjs + 0x9C8, g_ped2, 0x100);
    At<void*>(pedPoolObjs + 0x9C8, 0x538) = g_data;
    g_pedPool = {pedPoolObjs, pedPoolFlags, 2, 0};
    const int hateBefore = g_hateCount;
    CCheat::MayhemCheat();
    CHECK(g_active[21] == 1);
    CHECK(g_hateCount > hateBefore);
    CCheat::MayhemCheat();
    CHECK(g_active[21] == 0);

    // ---- BlowUpCars -------------------------------------------------------------
    Reset();
    static char vehPoolObjs[0xC68];
    static int8 vehPoolFlags[1] = {0};
    std::memset(vehPoolObjs, 0, sizeof(vehPoolObjs));
    At<void*>(vehPoolObjs, 0) = g_vehVtable;
    At<void*>(g_vehVtable, 0x150) =
        reinterpret_cast<void*>(+[](void*, void*, bool) {
            ++g_blowUpCount;
        });
    g_vehiclePool = {vehPoolObjs, vehPoolFlags, 1, 0};
    CCheat::BlowUpCarsCheat();
    CHECK(g_blowUpCount == 1);

    // ---- menus ---------------------------------------------------------------------
    Reset();
    CCheat::HandleGameCheats();
    CHECK(g_lastListId == 154 && g_lastListCount == 111);
    CHECK(std::strcmp(g_lastListFirst, "WEAPON1") == 0);
    CCheat::HandleGameCheats();  // toggle off
    CHECK(g_lastDeletedWidget == 154);
    Reset();
    CCheat::HandleCarCheat();
    CHECK(g_lastListId == 152 && g_lastListCount == 212);
    Reset();
    numMissions[0] = 2;
    std::strcpy(missionLabel, "MISSION A");
    std::strcpy(missionLabel + 16, "MISSION B");
    CCheat::HandleMissionJump(true, 1);
    CHECK(g_lastListId == 153 && g_lastListCount == 2);
    CHECK(std::strcmp(g_lastListFirst, "MISSION A") == 0);
    CHECK(SkipToMissionPage == 1 && currentMissionPage == 0);
    Reset();
    CCheat::HandleCheatMenu(true);
    CHECK(g_lastListId == 155 && g_lastListCount == 8);
    CHECK(std::strcmp(g_lastListFirst, "CHT_GAM") == 0);
    // ProcessCheats: select WEAPON1.
    Reset();
    g_widgets[154] = g_pad;
    g_released = true;
    g_selected = 0;
    std::strcpy(g_selectedText, "WEAPON1");
    const int weapons0 = g_giveWeaponCount;
    CHECK(CCheat::ProcessCheats() == true);
    CHECK(g_giveWeaponCount > weapons0);
    CHECK(g_lastDeletedWidget == 154);
    // Flag-only cheat toggles.
    Reset();
    g_widgets[154] = g_pad;
    g_released = true;
    g_selected = 18;
    std::strcpy(g_selectedText, "FASTWEATHER");
    CHECK(CCheat::ProcessCheats() == true);
    CHECK(g_active[18] == 1);
    // WeaponSlotCheat: assault list order quirk M4 before AK47.
    Reset();
    g_widgets[154] = g_pad;
    g_selected = 104;
    CCheat::WeaponSlotCheat();
    CHECK(g_lastListId == 151 && g_lastListCount == 2);
    CHECK(std::strcmp(g_lastListFirst, "M4") == 0);
    CHECK(std::strcmp(g_lastListSecond, "AK47") == 0);
    // ProcessWeaponSlotCheats dispatches and closes.
    g_widgets[151] = g_pad;
    g_released = true;
    const int slotBefore = g_slotHandleCount;
    CCheat::ProcessWeaponSlotCheats();
    CHECK(g_slotHandleCount == slotBefore + 1);
    CHECK(g_lastDeletedWidget == 151);
    // ProcessDebugCarCheats found path (not-found runs VehicleCheat
    // with the leftover strcasecmp result; not exercised here).
    Reset();
    g_widgets[152] = g_pad;
    g_released = true;
    g_selected = 0;
    std::strcpy(g_selectedText, "TESTCAR");
    std::memset(g_modelInfoPtrs, 0, sizeof(g_modelInfoPtrs));
    std::strcpy(g_modelInfo + 0x62, "TESTCAR");
    g_modelInfoPtrs[401] = g_modelInfo;
    At<int32>(g_modelInfo, 0x6C) = 6;
    CCheat::ProcessDebugCarCheats();
    CHECK(g_lastCtorModel == 401);
    CHECK(g_lastDeletedWidget == 152);

    // ---- stats cheats ---------------------------------------------------------------
    Reset();
    CCheat::xboxHelperCheat();
    CHECK(g_lastStat == 0x79 && g_lastStatValue == 3999.0f);
    CCheat::FatCheat();
    CHECK(g_lastStat == 0x15 && g_lastStatValue == 1000.0f);
    CHECK(g_rebuildCount >= 1);
    CCheat::WeaponSkillsCheat();
    CHECK(g_lastStat == 0x4F);

    if (failures == 0)
        std::printf("all cheat tests passed\n");
    return failures ? 1 : 0;
}
