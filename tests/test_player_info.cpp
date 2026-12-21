// Host tests for CPlayerInfo (reversed, NOT verified on device).
// All external symbols PlayerInfo.cpp needs are stubbed here only,
// weak (several belong to classes already reversed in this repo).
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <string>

#include "../source/game/Core/PlayerInfo.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

template <typename T>
static T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}

// ---- fake state ------------------------------------------------------
alignas(16) static char g_ped[0x1000];
alignas(16) static char g_vehicle[0x1000];
alignas(16) static char g_matrix[0x100];
alignas(16) static char g_vehMatrix[0x100];
alignas(16) static char g_intelligence[0x200];
alignas(16) static char g_playerData[0x100];
alignas(16) static char g_wanted[0x100];
alignas(16) static char g_pad[0x200];
alignas(16) static char g_task[0x100];
static void* g_vtbl[80];
static int g_deletableCount = 0;
static int g_requestCount = 0;
static int g_sayCount = 0;
static int g_helpCount = 0;
static int g_crossHairCount = 0;
static int g_giveWeaponType = -1;
static int g_registerCount = 0;
static int g_cleanCount = 0;
static int g_destroyTextureCount = 0;
static int g_blowUpCount = 0;
static float g_statValues[256];
static float g_decremented[256];
static int g_incremented[256];
static uint16 g_textBuf[4] = {1, 0, 0, 0};
static char g_saveBuffer[0x100];
static std::size_t g_savePos = 0;
static std::size_t g_loadPos = 0;
static bool g_doorOk = true;
static int g_appearance = 0;
static float g_boundRadius = 1.0f;

static float stub_boundRadius(void*) { return g_boundRadius; }
static void stub_blowUp(void*, void*, int) { ++g_blowUpCount; }
static int stub_taskType(void*) { return 0x123; }
static bool stub_taskAbortable(void*, void*, int, void*) { return true; }

// ---- data stubs (weak) ----------------------------------------------
#define WEAK __attribute__((weak))
WEAK alignas(16) char stub_Players[2 * 0x1D8] asm("_ZN6CWorld7PlayersE") = {};
WEAK uint8 stub_PlayerInFocus asm("_ZN6CWorld13PlayerInFocusE") = 0;
WEAK alignas(16) char stub_RepeatSectors[256 * 0x18]
    asm("_ZN6CWorld17ms_aRepeatSectorsE") = {};
WEAK uint16 stub_ScanCode asm("_ZN6CWorld19ms_nCurrentScanCodeE") = 1;
WEAK alignas(16) char stub_TheCamera[0x1000] asm("TheCamera") = {};
WEAK alignas(16) char stub_TheText[0x100] asm("TheText") = {};
WEAK alignas(16) char stub_ThePaths[0x100] asm("ThePaths") = {};
WEAK alignas(16) char stub_FireManager[0x100] asm("gFireManager") = {};
WEAK uint32 stub_TimeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
WEAK uint32 stub_PrevTimeMs
    asm("_ZN6CTimer30m_snPreviousTimeInMillisecondsE") = 0;
WEAK uint32 stub_FrameCounter asm("_ZN6CTimer14m_FrameCounterE") = 1;
WEAK float stub_TimeStep asm("_ZN6CTimer12ms_fTimeStepE") = 1.0f;
WEAK uint8 stub_ClockHours asm("_ZN6CClock18ms_nGameClockHoursE") = 10;
WEAK uint8 stub_Cheats[0x100] asm("_ZN6CCheat15m_aCheatsActiveE") = {};
WEAK uint8 stub_NumMenus asm("_ZN11CMenuSystem16num_menus_in_useE") = 0;
WEAK uint8 stub_Cutscene asm("_ZN12CCutsceneMgr10ms_runningE") = 0;
WEAK int32 stub_HID asm("_ZN4CHID20currentInstanceIndexE") = 0;
WEAK int32 stub_CurrArea asm("_ZN5CGame8currAreaE") = 0;
WEAK void* stub_Widgets[4] asm("_ZN15CTouchInterface10m_pWidgetsE") = {};
WEAK int32 stub_PutDown asm("_ZN21CTaskSimpleHoldEntity15m_nPutDownTimerE") = 0;
WEAK uint8 stub_GameState asm("_ZN10CGameLogic9GameStateE") = 0;
WEAK uint32 stub_TimeOfLastEvent asm("_ZN10CGameLogic15TimeOfLastEventE") = 0;
WEAK bool stub_SeparateCars
    asm("_ZN10CGameLogic27bPlayersCanBeInSeparateCarsE") = false;
WEAK char stub_InfoForModel[0x4000]
    asm("_ZN10CStreaming16ms_aInfoForModelE") = {};

// ---- function stubs (weak) -------------------------------------------
#define STUB(ret, name, mangled, args, body)                            \
    WEAK ret name args asm(mangled);                                    \
    WEAK ret name args body

STUB(float, stub_fatMuscle, "_ZN6CStats23GetFatAndMuscleModifierE17eStatModAbilities",
     (int ability), { return ability == 7 ? 111.0f : ability == 8 ? 222.0f : 150.0f; })
STUB(float, stub_getStat, "_ZN6CStats12GetStatValueEt", (uint16 s),
     { return g_statValues[s]; })
STUB(void, stub_decStat, "_ZN6CStats13DecrementStatEtf", (uint16 s, float v),
     { g_decremented[s] += v; })
STUB(void, stub_incStat, "_ZN6CStats13IncrementStatEtf", (uint16 s, float),
     { ++g_incremented[s]; })
STUB(void, stub_dispStat, "_ZN6CStats30DisplayScriptStatUpdateMessageEhjf",
     (uint8, uint32, float), {})
STUB(void, stub_recordStat, "_ZN6CStats16SetNewRecordStatEtf",
     (uint16, float), {})
STUB(void, stub_updDriving, "_ZN6CStats22UpdateStatsWhenDrivingEP8CVehicle",
     (void*), {})
STUB(void, stub_updFlying, "_ZN6CStats21UpdateStatsWhenFlyingEP8CVehicle",
     (void*), {})
STUB(void, stub_updBike, "_ZN6CStats26UpdateStatsWhenOnMotorBikeEP5CBike",
     (void*), {})
STUB(bool, stub_coop, "_ZN10CGameLogic17IsCoopGameGoingOnEv", (),
     { return false; })
STUB(void, stub_deletable, "_ZN10CStreaming19SetModelIsDeletableEi", (int),
     { ++g_deletableCount; })
STUB(void, stub_request, "_ZN10CStreaming12RequestModelEii", (int, int),
     { ++g_requestCount; })
STUB(void, stub_loadModels, "_ZN10CStreaming22LoadAllRequestedModelsEb",
     (bool), {})
STUB(void*, stub_getPad, "_ZN4CPad6GetPadEi", (int), { return g_pad; })
STUB(void, stub_stopShake, "_ZN4CPad15StopPadsShakingEv", (), {})
STUB(void, stub_startShake, "_ZN4CPad10StartShakeEshj",
     (void*, int16, uint8, uint32), {})
STUB(int, stub_walkLR, "_ZN4CPad19GetPedWalkLeftRightEv", (void*),
     { return 0; })
STUB(bool, stub_exitVeh, "_ZN4CPad14GetExitVehicleEv", (void*),
     { return false; })
STUB(bool, stub_exitJustDown,
     "_ZN4CPad19ExitVehicleJustDownEbP8CVehiclebRK7CVector",
     (void*, bool, void*, bool, const CVector&), { return false; })
STUB(float, stub_ground, "_ZN7CCamera21CalculateGroundHeightEj",
     (void*, uint32), { return 0.0f; })
STUB(bool, stub_targeting, "_ZN7CCamera17IsTargetingActiveEP10CPlayerPed",
     (void*, void*), { return false; })
STUB(void, stub_fadeColour, "_ZN7CCamera13SetFadeColourEhhh",
     (void*, uint8, uint8, uint8), {})
STUB(void, stub_fade, "_ZN7CCamera4FadeEfs", (void*, float, int16), {})
STUB(void, stub_restoreCam, "_ZN7CCamera18RestoreWithJumpCutEv", (void*),
     {})
STUB(void, stub_camProcess, "_ZN7CCamera7ProcessEv", (void*), {})
STUB(void, stub_stopLaw, "_ZN6CWorld32StopAllLawEnforcersInTheirTracksEv",
     (), {})
STUB(void, stub_carsDamage, "_ZN6CWorld22SetAllCarsCanBeDamagedEb", (bool),
     {})
STUB(void, stub_extCarFires,
     "_ZN6CWorld27ExtinguishAllCarFiresInAreaE7CVectorf",
     (CVector, float), {})
STUB(void, stub_clearScan, "_ZN6CWorld14ClearScanCodesEv", (), {})
STUB(void, stub_timerStop, "_ZN6CTimer4StopEv", (), {})
STUB(void, stub_timerUpdate, "_ZN6CTimer6UpdateEv", (), {})
STUB(uint16*, stub_textGet, "_ZN5CText3GetEPKc", (void*, const char*),
     { return g_textBuf; })
STUB(void, stub_help, "_ZN4CHud14SetHelpMessageEPKcPtbbbj",
     (const char*, uint16*, bool, bool, bool, uint32), { ++g_helpCount; })
STUB(void, stub_bigMsg, "_ZN9CMessages13AddBigMessageEPtjt",
     (uint16*, uint32, uint16), {})
STUB(void, stub_darkel, "_ZN7CDarkel18ResetOnPlayerDeathEv", (), {})
STUB(void, stub_gangWar, "_ZN9CGangWars10EndGangWarEb", (bool), {})
STUB(void, stub_remote, "_ZN7CRemote33TakeRemoteControlledCarFromPlayerEb",
     (bool), {})
STUB(void, stub_extinguish, "_ZN12CFireManager15ExtinguishPointE7CVectorf",
     (void*, CVector, float), {})
STUB(void, stub_explosions,
     "_ZN10CExplosion25RemoveAllExplosionsInAreaE7CVectorf",
     (CVector, float), {})
STUB(void, stub_projectiles, "_ZN15CProjectileInfo20RemoveAllProjectilesEv",
     (), {})
STUB(void*, stub_skinTex, "_ZN11CPlayerSkin14GetSkinTextureEPKc",
     (const char*), { return g_task; })
STUB(void*, stub_destroyTex, "_Z16RwTextureDestroyP9RwTexture", (void* t),
     { ++g_destroyTextureCount; return t; })
STUB(void, stub_saveData, "_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi",
     (void* data, int size),
     { std::memcpy(g_saveBuffer + g_savePos, data, size);
       g_savePos += size; })
STUB(void, stub_loadData, "_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi",
     (void* data, int size),
     { std::memcpy(data, g_saveBuffer + g_loadPos, size);
       g_loadPos += size; })
STUB(float, stub_atanXY, "_ZN8CGeneral11GetATanOfXYEff", (float x, float y),
     { return std::atan2(x, y); })
STUB(bool, stub_nearestDoor,
     "_ZN13CCarEnterExit17GetNearestCarDoorERK4CPedRK8CVehicleR7CVectorRi",
     (const void*, const void*, CVector& pos, int&),
     { pos = CVector(0, 0, 0); return g_doorOk; })
STUB(bool, stub_liesInside,
     "_ZN20CPedGeometryAnalyser21LiesInsideBoundingBoxERK4CPedRK7CVectorR7CEntity",
     (const void*, const CVector&, char&), { return false; })
STUB(bool, stub_crane, "_ZN7CCranes31IsThisCarBeingCarriedByAnyCraneEP8CVehicle",
     (void*), { return false; })
STUB(void, stub_frustum, "_ZN9CRenderer23RequestObjectsInFrustumEP11RwMatrixTagi",
     (void*, int), {})
STUB(float, stub_roadDensity, "_ZN9CPathFind15CalcRoadDensityEff",
     (void*, float, float), { return 1.0f; })
STUB(int, stub_findNode, "_ZN9CPathFind22FindNodeClosestToCoorsE7CVectorhfbbbbb",
     (void*, CVector, uint8, float, bool, bool, bool, bool, bool),
     { return 0; })
STUB(bool, stub_noPolice, "_ZN10CCullZones8NoPoliceEv", (), { return false; })
STUB(bool, stub_policeAbandon, "_ZN10CCullZones17PoliceAbandonCarsEv", (),
     { return false; })
STUB(bool, stub_onMission, "_ZN11CTheScripts18IsPlayerOnAMissionEv", (),
     { return false; })
STUB(bool, stub_bridge, "_ZN7CBridge27ThisIsABridgeObjectMovingUpEj",
     (uint32), { return false; })
STUB(void, stub_engine, "_ZN14CDamageManager15SetEngineStatusEj",
     (void*, uint32), {})
STUB(void*, stub_activeTask, "_ZNK12CTaskManager13GetActiveTaskEv",
     (const void*), { return nullptr; })
STUB(void*, stub_simplestTask, "_ZNK12CTaskManager21GetSimplestActiveTaskEv",
     (const void*), { return g_task; })
STUB(void*, stub_secondaryTask, "_ZNK12CTaskManager16GetTaskSecondaryEi",
     (const void*, int), { return nullptr; })
STUB(void, stub_setTask, "_ZN12CTaskManager7SetTaskEP5CTaskib",
     (void*, void*, int, bool), {})
STUB(void, stub_eventAdd, "_ZN11CEventGroup3AddER6CEventb",
     (void*, char&, bool), {})
STUB(void*, stub_taskSwim, "_ZNK16CPedIntelligence11GetTaskSwimEv",
     (const void*), { return nullptr; })
STUB(void*, stub_taskJetPack, "_ZNK16CPedIntelligence14GetTaskJetPackEv",
     (const void*), { return nullptr; })
STUB(void*, stub_taskHold, "_ZNK16CPedIntelligence11GetTaskHoldEb",
     (const void*, bool), { return nullptr; })
STUB(void*, stub_taskFighting, "_ZNK16CPedIntelligence15GetTaskFightingEv",
     (const void*), { return nullptr; })
STUB(void, stub_clearTasks, "_ZN16CPedIntelligence10ClearTasksEbb",
     (void*, bool, bool), {})
STUB(void*, stub_taskNew, "_ZN5CTasknwEm", (std::size_t size),
     { return std::malloc(size); })
STUB(void, stub_pickUpCtor, "_ZN26CTaskComplexGoPickUpEntityC1EP7CEntity12AssocGroupId",
     (void*, void*, int), {})
STUB(void, stub_leaveCarCtor, "_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb",
     (void*, void*, int, int, bool, bool), {})
STUB(void, stub_enterDriverCtor, "_ZN28CTaskComplexEnterCarAsDriverC1EP8CVehicle",
     (void*, void*), {})
STUB(void, stub_enterPassCtor,
     "_ZN31CTaskComplexEnterCarAsPassengerC1EP8CVehicleib",
     (void*, void*, int, bool), {})
STUB(void, stub_dropJetPack, "_ZN18CTaskSimpleJetPack11DropJetPackEP4CPed",
     (void*, void*), {})
STUB(void, stub_eventCtor, "_ZN19CEventScriptCommandC1EiP5CTaskb",
     (void*, int, void*, bool), {})
STUB(void, stub_eventDtor, "_ZN19CEventScriptCommandD1Ev", (void*), {})
STUB(void, stub_widgetType,
     "_ZN21CWidgetButtonEnterCar22SetEnterCarVehicleTypeEiibRK7CVectori",
     (void*, int, int, bool, const CVector&, int), {})
STUB(bool, stub_touchReleased,
     "_ZN15CTouchInterface10IsReleasedENS_9WidgetIDsEP9CVector2Di",
     (int, void*, int), { return false; })
STUB(void, stub_giveWeapon, "_ZN4CPed10GiveWeaponE11eWeaponTypejb",
     (void*, int type, uint32, bool), { g_giveWeaponType = type; })
STUB(void, stub_say, "_ZN4CPed3SayEtjfhhh",
     (void*, uint16, uint32, float, uint8, uint8, uint8),
     { ++g_sayCount; })
STUB(bool, stub_isAlive, "_ZNK4CPed7IsAliveEv", (const void*),
     { return true; })
STUB(void*, stub_padFromPlayer, "_ZN10CPlayerPed16GetPadFromPlayerEv",
     (void*), { return g_pad; })
STUB(void, stub_clearAdrenaline, "_ZN10CPlayerPed15ClearAdrenalineEv",
     (void*), {})
STUB(void, stub_clearTarget, "_ZN10CPlayerPed17ClearWeaponTargetEv",
     (void*), {})
STUB(float, stub_sprint, "_ZN10CPlayerPed19ControlButtonSprintE11eSprintType",
     (void*, int), { return 0.0f; })
STUB(bool, stub_isPassenger, "_ZNK8CVehicle11IsPassengerEPK4CPed",
     (const void*, const void*), { return false; })
STUB(bool, stub_canBeDriven, "_ZNK8CVehicle11CanBeDrivenEv",
     (const void*), { return true; })
STUB(int, stub_appearance, "_ZNK8CVehicle20GetVehicleAppearanceEv",
     (const void*), { return g_appearance; })
STUB(void, stub_registerRef, "_ZN7CEntity17RegisterReferenceEPPS_",
     (void*, void**), { ++g_registerCount; })
STUB(void, stub_cleanRef, "_ZN7CEntity19CleanUpOldReferenceEPPS_",
     (void*, void**), { ++g_cleanCount; })
STUB(CVector, stub_boundCentre, "_ZNK7CEntity14GetBoundCentreEv",
     (const void*), { return CVector(0, 0, 0); })
STUB(void, stub_allocMatrix, "_ZN10CPlaceable14AllocateMatrixEv", (void*),
     {})
STUB(void, stub_updateMatrix, "_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix",
     (const void*, void*), {})
STUB(void, stub_crossHair, "_ZN16CPlayerCrossHair6UpdateEiP4CPad",
     (void*, int, void*), { ++g_crossHairCount; })

static CPlayerInfo& Players(int i) {
    return *reinterpret_cast<CPlayerInfo*>(stub_Players + i * 0x1D8);
}

int main() {
    std::memset(g_vtbl, 0, sizeof(g_vtbl));
    g_vtbl[0x1B0 / 8] = reinterpret_cast<void*>(&stub_boundRadius);
    g_vtbl[0x150 / 8] = reinterpret_cast<void*>(&stub_blowUp);
    g_vtbl[0x28 / 8] = reinterpret_cast<void*>(&stub_taskType);
    g_vtbl[0x38 / 8] = reinterpret_cast<void*>(&stub_taskAbortable);
    At<void*>(g_task, 0) = g_vtbl;
    At<void*>(g_vehicle, 0) = g_vtbl;

    // Ctor quirks: untouched fields keep garbage, flag bits kept.
    alignas(16) static char infoBuf[sizeof(CPlayerInfo)];
    std::memset(infoBuf, 0xFF, sizeof(infoBuf));
    CPlayerInfo* info = new (infoBuf) CPlayerInfo();
    CHECK(info->PlayerPedData.m_nScriptLimitToGangSize == 99);
    CHECK(info->PlayerPedData.m_playersGangActive == 1);
    CHECK(At<uint16>(&info->PlayerPedData, 0x48) == 0xF730);
    CHECK_F(info->PlayerPedData.m_fSprintEnergy, 111.0f);
    CHECK_F(info->PlayerPedData.m_fBreath, 222.0f);
    CHECK(info->PlayerPedData.m_nModelIndexOfLastBuildingShot == -1);
    CHECK(At<uint32>(&info->PlayerPedData, 0xC4) == 0x80000000u);
    CHECK(info->Score == -1); // untouched
    CHECK(info->m_pSkinTexture == nullptr);
    CHECK(!info->m_bParachuteReferenced);

    // Setup ped/vehicle fakes.
    std::memset(g_ped, 0, sizeof(g_ped));
    std::memset(g_vehicle, 0, sizeof(g_vehicle));
    std::memset(g_matrix, 0, sizeof(g_matrix));
    std::memset(g_vehMatrix, 0, sizeof(g_vehMatrix));
    At<void*>(g_vehicle, 0) = g_vtbl;
    At<void*>(g_ped, 0x18) = g_matrix;
    At<float>(g_matrix, 0x10) = 0.0f; // up
    At<float>(g_matrix, 0x14) = 1.0f;
    At<CVector>(g_matrix, 0x30) = CVector(0, 0, 0);
    At<void*>(g_ped, 0x538) = g_intelligence;
    At<void*>(g_ped, 0x540) = g_playerData;
    At<void*>(g_vehicle, 0x18) = g_vehMatrix;
    At<CVector>(g_vehMatrix, 0x30) = CVector(0, 0, 100);
    info->pPed = reinterpret_cast<CPlayerPed*>(g_ped);
    info->PlayerPedData.m_Wanted =
        reinterpret_cast<CWanted*>(g_wanted);
    Players(0).pPed = reinterpret_cast<CPlayerPed*>(g_ped);
    Players(0).TimeLastEaten = 77;

    // Clear.
    info->Score = 500;
    info->pSpecCar = reinterpret_cast<CVehicle*>(g_vehicle);
    At<uint32>(g_vehicle, 0x64) = 0xFFFFFFFFu;
    info->m_bParachuteReferenced = true;
    info->Clear();
    CHECK(info->pPed == nullptr);
    CHECK(info->pSpecCar == nullptr);
    CHECK((At<uint32>(g_vehicle, 0x64) & 0x04000000u) == 0);
    CHECK(info->Score == 0 && info->TotalNumCollectables == 3);
    CHECK(info->MaxHealth == 100 && info->MaxArmour == 100);
    CHECK(info->bCanDoDriveBy);
    CHECK(Players(0).TimeLastEaten == 0); // focus quirk
    CHECK(g_deletableCount == 1);
    info->pPed = reinterpret_cast<CPlayerPed*>(g_ped);

    // AddHealth clamp + never decreases.
    info->MaxHealth = 100;
    At<float>(g_ped, 0x6AC) = 50.0f;
    info->AddHealth(80);
    CHECK_F(At<float>(g_ped, 0x6AC), 100.0f);
    info->AddHealth(-30);
    CHECK_F(At<float>(g_ped, 0x6AC), 100.0f);

    // Restart states.
    info->PlayerState = 0;
    info->KillPlayer();
    CHECK(info->PlayerState == 1 && info->IsRestartingAfterDeath());
    int incBefore = g_incremented[0x87];
    info->KillPlayer(); // no-op second time
    CHECK(g_incremented[0x87] == incBefore);
    info->PlayerState = 0;
    info->ArrestPlayer();
    CHECK(info->PlayerState == 2 && info->IsRestartingAfterArrest());
    info->PlayerState = 0;
    info->PlayerFailedCriticalMission();
    CHECK(info->PlayerState == 3 &&
          info->IsRestartingAfterMissionFailed());
    CHECK(stub_GameState == 3);
    info->PlayerState = 0;
    info->CancelPlayerEnteringCars(nullptr);

    // GetPos/GetSpeed via vehicle when in vehicle.
    At<CVector>(g_ped, 0x68) = CVector(1, 2, 3);
    CVector pos = info->GetPos();
    CHECK_F(pos.z, 0.0f);
    At<uint8>(g_ped, 0x585) = 1;
    At<void*>(g_ped, 0x708) = g_vehicle;
    At<CVector>(g_vehicle, 0x68) = CVector(4, 5, 6);
    pos = info->GetPos();
    CHECK_F(pos.z, 100.0f);
    CVector speed = info->GetSpeed();
    CHECK_F(speed.x, 4.0f);

    // StreamParachuteWeapon: plane altitude timer + request.
    At<int32>(g_vehicle, 0x738) = 4;
    info->m_nRequireParachuteTimer = 0;
    info->StreamParachuteWeapon(true);
    CHECK(info->m_nRequireParachuteTimer == 5000);
    CHECK(info->m_bParachuteReferenced);
    CHECK(g_requestCount == 1);
    info->m_nRequireParachuteTimer = 100;
    info->StreamParachuteWeapon(true); // dec 20
    CHECK(info->m_nRequireParachuteTimer == 80);
    info->StreamParachuteWeapon(false);
    CHECK(!info->m_bParachuteReferenced);
    CHECK(info->m_nRequireParachuteTimer == 0);

    // GivePlayerParachute.
    info->m_nRequireParachuteTimer = 10;
    stub_InfoForModel[0x173 * 0x14 + 0x10] = 1;
    info->GivePlayerParachute();
    CHECK(g_giveWeaponType == 46);
    CHECK(At<int32>(g_ped, 0x8D0) == 46);

    // SetLastTargetVehicle reference bookkeeping.
    info->pLastTargetVehicle = nullptr;
    info->SetLastTargetVehicle(reinterpret_cast<CVehicle*>(g_vehicle));
    CHECK(g_registerCount == 1);
    info->SetLastTargetVehicle(nullptr);
    CHECK(g_cleanCount == 1);
    CHECK(info->pLastTargetVehicle == nullptr);

    // Skin.
    info->SetPlayerSkin("abcdefghijklmnopqrstuvwxyz0123456789");
    CHECK(std::strncmp(info->m_skinName,
                       "abcdefghijklmnopqrstuvwxyz012345", 32) == 0);
    CHECK(info->m_pSkinTexture != nullptr);
    info->DeletePlayerSkin();
    CHECK(info->m_pSkinTexture == nullptr);
    CHECK(g_destroyTextureCount >= 1);

    // MakePlayerSafe bits both ways.
    info->PlayerPedData.m_fSprintEnergy = -5.0f;
    At<uint16>(g_playerData, 0x48) = 0x10;
    info->MakePlayerSafe(true, 10.0f);
    CHECK((At<uint8>(g_wanted, 0x1E) & 4) != 0);
    CHECK((At<uint16>(g_pad, 0x110) & 0x20) != 0);
    CHECK((At<uint32>(g_ped, 0x64) & 0x400000u) != 0);
    CHECK((At<uint16>(g_playerData, 0x48) & 0x10) == 0);
    CHECK_F(info->PlayerPedData.m_fSprintEnergy, 0.0f);
    info->MakePlayerSafe(false, 10.0f);
    CHECK((At<uint8>(g_wanted, 0x1E) & 4) == 0);
    CHECK((At<uint32>(g_ped, 0x64) & 0x400000u) == 0);
    CHECK((At<uint16>(g_playerData, 0x48) & 0x10) != 0);

    // BlowUpRCBuggy.
    info->pRemoteVehicle = reinterpret_cast<CVehicle*>(g_vehicle);
    CHECK(info->IsPlayerInRemoteMode());
    info->BlowUpRCBuggy(true);
    CHECK(g_blowUpCount == 1);
    info->pRemoteVehicle = nullptr;
    info->bAfterRemoteVehicleExplosion = true;
    CHECK(info->IsPlayerInRemoteMode());
    info->bAfterRemoteVehicleExplosion = false;
    CHECK(!info->IsPlayerInRemoteMode());

    // FindObjectToSteal: last matching object wins (quirk).
    At<uint8>(g_ped, 0x585) = 0;
    alignas(16) static char obj1[0x200];
    alignas(16) static char obj2[0x200];
    alignas(16) static char objMat1[0x100];
    alignas(16) static char objMat2[0x100];
    for (auto* obj : {obj1, obj2}) {
        std::memset(obj, 0, 0x200);
        At<uint8>(obj, 0x1A5) = 0x20;
        At<uint16>(obj, 0x48) = 999;
    }
    std::memset(objMat1, 0, sizeof(objMat1));
    std::memset(objMat2, 0, sizeof(objMat2));
    At<void*>(obj1, 0x18) = objMat1;
    At<void*>(obj2, 0x18) = objMat2;
    At<CVector>(objMat1, 0x30) = CVector(0, 0.75f, 0);
    At<CVector>(objMat2, 0x30) = CVector(0.5f, 0.75f, 0);
    CPtrNode node2{obj2, nullptr};
    CPtrNode node1{obj1, &node2};
    std::size_t sectorOff = ((60 & 15) | ((60 & 15) << 4)) * 0x18 + 0x10;
    At<CPtrNode*>(stub_RepeatSectors, sectorOff) = &node1;
    CObject* stolen = info->FindObjectToSteal(
        reinterpret_cast<CPed*>(g_ped));
    CHECK(stolen == reinterpret_cast<CObject*>(obj2));

    // EvaluateCarPosition score. Bigger score wins (batch47
    // disasm 0x4F02D8: score >= best; the caller seeds
    // bestScore = 0), so a best above the score is kept.
    At<CVector>(g_vehMatrix, 0x30) = CVector(10, 0, 0);
    float best = 10.0f;
    CVehicle* bestVeh = nullptr;
    info->EvaluateCarPosition(reinterpret_cast<CEntity*>(g_vehicle),
                              reinterpret_cast<CPed*>(g_ped), 5.0f,
                              &best, &bestVeh);
    CHECK_F(best, 10.0f);
    CHECK(bestVeh == nullptr);
    best = 0.0f;
    info->EvaluateCarPosition(reinterpret_cast<CEntity*>(g_vehicle),
                              reinterpret_cast<CPed*>(g_ped), 5.0f,
                              &best, &bestVeh);
    CHECK_F(best, 3.75f);
    CHECK(bestVeh == reinterpret_cast<CVehicle*>(g_vehicle));

    // FindClosestCarSectorList.
    At<uint8>(g_vehicle, 0x28) = 1;
    At<uint8>(g_vehicle, 0x5A) = 2;
    At<uint16>(g_vehicle, 0x48) = 999;
    At<uint16>(g_vehicle, 0x32) = 400;
    At<int32>(g_vehicle, 0x734) = 0;
    At<float>(g_vehMatrix, 0x28) = 1.0f;
    At<CVector>(g_vehMatrix, 0x30) = CVector(3, 4, 0);
    At<uint8>(g_vehicle, 0x56E) = 0x20;
    CPtrNode carNode{g_vehicle, nullptr};
    CPtrList carList;
    carList.m_pHead = &carNode;
    best = 0.0f; // caller seeds bestScore = 0 (bigger wins)
    bestVeh = nullptr;
    info->FindClosestCarSectorList(carList,
                                   reinterpret_cast<CPed*>(g_ped),
                                   0, 0, 0, 0, &best, &bestVeh);
    CHECK(bestVeh == reinterpret_cast<CVehicle*>(g_vehicle));
    CHECK(At<uint16>(g_vehicle, 0x48) == stub_ScanCode);

    // Hunger: first hour change shows message, second decrements.
    g_statValues[21] = 100.0f;
    g_statValues[23] = 100.0f;
    info->TimeLastEaten = 48;
    stub_ClockHours = 10;
    info->WorkOutEnergyFromHunger(); // prime static last hour
    stub_ClockHours = 11;
    info->WorkOutEnergyFromHunger();
    CHECK(info->TimeLastEaten == 49);
    CHECK(g_sayCount == 1);
    CHECK(g_helpCount == 1);
    CHECK_F(g_decremented[21], 0.0f);
    stub_ClockHours = 12;
    info->WorkOutEnergyFromHunger();
    CHECK(info->TimeLastEaten == 50);
    CHECK_F(g_decremented[21], 25.0f);

    // Save/Load roundtrip incl. TimeLastEaten byte quirk.
    info->Score = 12345;
    info->DisplayScore = 12300;
    info->TimeLastEaten = 300;
    info->MaxHealth = 150;
    g_savePos = 0;
    CHECK(info->Save());
    alignas(16) static char info2Buf[sizeof(CPlayerInfo)];
    std::memset(info2Buf, 0, sizeof(info2Buf));
    CPlayerInfo* info2 = reinterpret_cast<CPlayerInfo*>(info2Buf);
    g_loadPos = 0;
    CHECK(info2->Load());
    CHECK(info2->Score == 12345);
    CHECK(info2->DisplayScore == 12300);
    CHECK(info2->TimeLastEaten == 44); // 300 & 0xFF
    CHECK(info2->MaxHealth == 150);

    // Process: money step, density clamp, crosshair, score cap.
    stub_Cheats[0x4C] = 1; // skip hunger inside Process
    At<uint8>(g_ped, 0x585) = 0;
    At<uint64>(g_ped, 0x58C) = 0;
    At<int32>(g_wanted, 0x2C) = 0;
    info->Score = 100000;
    info->DisplayScore = 0;
    info->RoadDensityAroundPlayer = 10.0f;
    info->bTaxiTimerScore = 0;
    int crossBefore = g_crossHairCount;
    info->Process(0);
    CHECK(info->DisplayScore == 1234);
    CHECK_F(info->RoadDensityAroundPlayer, 1.45f);
    CHECK(g_crossHairCount == crossBefore + 1);
    CHECK(info->MaxHealth == 150); // fat/muscle stub 150
    info->Score = 2000000000;
    info->DisplayScore = 2000000000;
    info->Process(0);
    CHECK(info->Score == 999999999);
    CHECK(info->DisplayScore == 999999999);

    // Process taxi fare.
    At<uint8>(g_ped, 0x585) = 1;
    At<void*>(g_ped, 0x708) = g_vehicle;
    At<int16>(g_vehicle, 0x32) = 0x1B6;
    At<void*>(g_vehicle, 0x5A0) = g_ped;
    At<uint8>(g_vehicle, 0x5E8) = 1;
    At<int32>(g_vehicle, 0x734) = 2; // other type: clear counters
    info->bTaxiTimerScore = 1;
    info->TaxiTimer = 0;
    info->Score = 100;
    info->DisplayScore = 100;
    stub_TimeMs = 3500;
    info->Process(0);
    CHECK(info->Score == 103);
    CHECK(info->TaxiTimer == 3000);

    if (failures == 0) std::printf("test_player_info: all checks passed\n");
    return failures ? 1 : 0;
}
