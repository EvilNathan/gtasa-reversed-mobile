// Host tests for CGameLogic (reversed, NOT verified on device).
// All external symbols GameLogic.cpp needs are stubbed here only.
// Stubs for classes already reversed in this repo are weak.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "../source/game/Core/GameLogic.h"
#include "../source/game/Weapons/Weapon.h"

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
alignas(16) static char g_ped[2][0x1000];
alignas(16) static char g_vehicle[0x1000];
alignas(16) static char g_playerData[0x100];
alignas(16) static char g_wanted[0x100];
alignas(16) static char g_clothes[0x100];
alignas(16) static char g_intelligence[0x100];
alignas(16) static char g_pad[0x200];
alignas(16) static char g_fire[0x100];
static void* g_vtbl[32];
static CVector g_coors(0.0f, 0.0f, 10.0f);
static CVector g_infoPos(1.0f, 2.0f, 3.0f);
static CVector g_camPos(0.0f, 0.0f, 0.0f);
static void* g_playerVehicle = nullptr;
static bool g_swim = false;
static bool g_jetpack = false;
static bool g_onMission = false;
static bool g_onScreen = true;
static bool g_losClear = true;
static float g_stat181 = 2.0f;
static float g_farClip = 123.0f;
static float g_groundZ = 42.0f;
static CVector g_restartPos(100.0f, 200.0f, 30.0f);
static float g_restartHeading = 90.0f;
static int g_weaponModels[64][2];
static char g_weaponInfo[0x100];
static uint16 g_textBuf[8] = {1, 0};
static std::string g_lastHelpKey;
static std::string g_lastTextKey;
static int g_fadeCount = 0;
static float g_lastFadeDuration = 0.0f;
static int g_lastFadeDir = 0;
static int g_clearWeapons = 0;
static int g_giveWeapon = 0;
static int g_lastGiveType = -1;
static int g_teleport = 0;
static CVector g_teleportPos;
static int g_dtor = 0;
static int g_removeEntity = 0;
static int g_addEntity = 0;
static int g_killPlayer = 0;
static int g_arrestPlayer = 0;
static int g_bigMessage = 0;
static int g_say = 0;
static int g_setWantedLevel = 0;
static int g_lastWantedLevel = -1;
static int g_pickupsPassTime = 0;
static uint32 g_lastPickupsTime = 0;
static int g_incrementStat = 0;
static int g_clockSet = 0;
static int g_clockH = -1, g_clockM = -1, g_clockD = -1;
static int g_taskManagerCalls = 0;
static int g_rebuildPlayer = 0;
static int g_rebuildIfNeeded = 0;
static int g_setTexture = 0;
static int g_wantedReset = 0;
static void* g_wantedResetThis = nullptr;
static int g_registerRef = 0;
static int g_cleanUpRef = 0;
static int g_removePassenger = 0;
static int g_placeOnRoad = 0;
static int g_extinguish = 0;
static int g_helpMessage = 0;
static int g_setMessage = 0;
static int g_suspend = 0, g_resume = 0, g_timerStop = 0, g_timerUpdate = 0;
static float g_lastFarClipSet = 0.0f;
static char g_saveBuf[0x1000];
static int g_saveLen = 0;
static int g_loadPos = 0;
static float g_acq[5] = {11, 22, 33, 44, 55};

static void FakeTeleport(void*, CVector pos, uint8) {
    ++g_teleport;
    g_teleportPos = pos;
}
static void FakeDtor(void*) { ++g_dtor; }

// ---- data stubs ------------------------------------------------------
// Weak: already reversed elsewhere in this repo.
__attribute__((weak)) char stub_Players[2 * 0x1D8] asm("_ZN6CWorld7PlayersE");
__attribute__((weak)) uint8 stub_PlayerInFocus
    asm("_ZN6CWorld13PlayerInFocusE") = 0;
__attribute__((weak)) char stub_TheCamera[0x1000] asm("TheCamera") = {};
__attribute__((weak)) char stub_AudioEngine[0x100] asm("AudioEngine") = {};
__attribute__((weak)) uint8 stub_CountDownCars
    asm("_ZN8CCarCtrl22CountDownToCarsAtStartE") = 0;
__attribute__((weak)) uint8 stub_CountDownPeds
    asm("_ZN11CPopulation24m_CountDownToPedsAtStartE") = 0;
__attribute__((weak)) bool stub_bInPoliceStation
    asm("_ZN11CPopulation16bInPoliceStationE") = false;
__attribute__((weak)) bool stub_bIsHospital
    asm("_ZN11CPopulation13m_bIsHospitalE") = false;
__attribute__((weak)) uint8 stub_clockHours
    asm("_ZN6CClock18ms_nGameClockHoursE") = 0;
__attribute__((weak)) uint8 stub_clockMinutes
    asm("_ZN6CClock20ms_nGameClockMinutesE") = 0;
__attribute__((weak)) uint8 stub_currentDay asm("_ZN6CClock10CurrentDayE") = 1;
__attribute__((weak)) uint32 stub_timeMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
__attribute__((weak)) uint32 stub_prevTimeMs
    asm("_ZN6CTimer30m_snPreviousTimeInMillisecondsE") = 0;
__attribute__((weak)) uint32 stub_frameCounter
    asm("_ZN6CTimer14m_FrameCounterE") = 0;
__attribute__((weak)) char stub_infoForModel[0x14 * 2000]
    asm("_ZN10CStreaming16ms_aInfoForModelE") = {};
__attribute__((weak)) uint8 stub_cutscene
    asm("_ZN12CCutsceneMgr21ms_cutsceneProcessingE") = 0;
__attribute__((weak)) bool stub_waterEnable
    asm("_ZN12CPostEffects13m_waterEnableE") = false;
__attribute__((weak)) uint8 stub_cheats[0x100]
    asm("_ZN6CCheat15m_aCheatsActiveE") = {};
// Strong: not yet reversed.
extern char stub_TheText[0x100] asm("TheText");
char stub_TheText[0x100] = {};
extern char stub_BigMessage[0x400] asm("_ZN4CHud12m_BigMessageE");
char stub_BigMessage[0x400] = {};
extern int32 stub_currArea asm("_ZN5CGame8currAreaE");
int32 stub_currArea = 0;
extern int32 stub_entryExitPosn
    asm("_ZN17CEntryExitManager21ms_entryExitStackPosnE");
int32 stub_entryExitPosn = 0;
extern bool stub_fadeDeath asm("_ZN8CRestart21bFadeInAfterNextDeathE");
bool stub_fadeDeath = false;
extern bool stub_fadeArrest asm("_ZN8CRestart22bFadeInAfterNextArrestE");
bool stub_fadeArrest = false;
extern bool stub_gbLARiots asm("gbLARiots");
bool stub_gbLARiots = false;

// ---- function stubs --------------------------------------------------
#define STUB(name, mangled) extern "C" name asm(mangled); name
#define WSTUB(name, mangled) \
    extern "C" name asm(mangled); \
    __attribute__((weak)) name

WSTUB(void* stub_FindPlayerPed(int i), "_Z13FindPlayerPedi") {
    return g_ped[i == 1 ? 1 : 0];
}
WSTUB(CVector stub_FindPlayerCoors(int), "_Z15FindPlayerCoorsi") {
    return g_coors;
}
WSTUB(void* stub_FindPlayerVehicle(int, bool), "_Z17FindPlayerVehicleib") {
    return g_playerVehicle;
}
WSTUB(void* stub_FindPlayerWanted(int), "_Z16FindPlayerWantedi") {
    return g_wanted;
}
STUB(void stub_RwCameraSetFarClip(void*, float f),
     "_Z23RwCameraSetFarClipPlaneP8RwCameraf") {
    g_lastFarClipSet = f;
}
// Ray (x1,y1)+t*(x2,y2) vs segment (x3,y3)+u*(x4,y4).
WSTUB(bool stub_Test2DLine(float x1, float y1, float x2, float y2, float x3,
                          float y3, float x4, float y4),
     "_ZN10CCollision23Test2DLineAgainst2DLineEffffffff") {
    const float denom = x2 * y4 - y2 * x4;
    if (denom == 0.0f)
        return false;
    const float t = ((x3 - x1) * y4 - (y3 - y1) * x4) / denom;
    const float u = ((x3 - x1) * y2 - (y3 - y1) * x2) / denom;
    return t > 0.0f && u >= 0.0f && u < 1.0f;
}
STUB(void stub_EntryExitPos(void*, CVector&), "_ZN10CEntryExit33GetPositionRelativeToOutsideWorldER7CVector") {}
WSTUB(void stub_SetWantedLevel(void*, int level), "_ZN10CPlayerPed14SetWantedLevelEi") {
    ++g_setWantedLevel;
    g_lastWantedLevel = level;
}
WSTUB(void stub_ClearAdrenaline(void*), "_ZN10CPlayerPed15ClearAdrenalineEv") {}
WSTUB(void stub_SetInitialState(void*, bool), "_ZN10CPlayerPed15SetInitialStateEb") {}
WSTUB(void stub_ClearWeaponTarget(void*), "_ZN10CPlayerPed17ClearWeaponTargetEv") {}
WSTUB(void stub_ResetSprintEnergy(void*), "_ZN10CPlayerPed17ResetSprintEnergyEv") {}
WSTUB(void stub_PickWeapon(void*), "_ZN10CPlayerPed27PickWeaponAllowedFor2PlayerEv") {}
WSTUB(void* stub_GetPlayerInfo(void*), "_ZN10CPlayerPed29GetPlayerInfoForThisPlayerPedEv") {
    return stub_Players;
}
WSTUB(void stub_FlushRequestList(), "_ZN10CStreaming16FlushRequestListEv") {}
WSTUB(void stub_StreamZoneModels(const CVector&), "_ZN10CStreaming16StreamZoneModelsERK7CVector") {}
WSTUB(void stub_LoadSceneCollision(const CVector&), "_ZN10CStreaming18LoadSceneCollisionERK7CVector") {}
WSTUB(void stub_RemoveBuildings(int), "_ZN10CStreaming24RemoveBuildingsNotInAreaEi") {}
WSTUB(void stub_DeleteRwObjects(const CVector&), "_ZN10CStreaming25DeleteRwObjectsAfterDeathERK7CVector") {}
WSTUB(void stub_RemoveUnusedModels(), "_ZN10CStreaming30RemoveUnusedModelsInLoadedListEv") {}
WSTUB(void stub_LoadScene(const CVector&), "_ZN10CStreaming9LoadSceneERK7CVector") {}
STUB(void stub_StopExtraColour(bool), "_ZN10CTimeCycle15StopExtraColourEb") {}
STUB(float stub_FindFarClip(CVector), "_ZN10CTimeCycle19FindFarClipForCoorsE7CVector") {
    return g_farClip;
}
STUB(void stub_AudioZonesUpdate(bool, CVector), "_ZN11CAudioZones6UpdateEb7CVector") {}
WSTUB(void stub_AutomobilePlace(void*), "_ZN11CAutomobile19PlaceOnRoadProperlyEv") { ++g_placeOnRoad; }
STUB(void stub_KillPlayer(void* info), "_ZN11CPlayerInfo10KillPlayerEv") {
    ++g_killPlayer;
    void* ped = At<void*>(info, 0x0);
    if (ped)
        At<int32>(ped, 0x54C) = 0;
}
STUB(void stub_ArrestPlayer(void* info), "_ZN11CPlayerInfo12ArrestPlayerEv") {
    ++g_arrestPlayer;
    void* ped = At<void*>(info, 0x0);
    if (ped)
        At<int32>(ped, 0x54C) = 0;
}
STUB(void stub_MakePlayerSafe(void*, bool, float), "_ZN11CPlayerInfo14MakePlayerSafeEbf") {}
STUB(CVector stub_GetPos(void*), "_ZN11CPlayerInfo6GetPosEv") { return g_infoPos; }
STUB(void stub_RemoveReferences(), "_ZN11CReferences24RemoveReferencesToPlayerEv") {}
WSTUB(bool stub_IsPlayerOnAMission(), "_ZN11CTheScripts18IsPlayerOnAMissionEv") {
    return g_onMission;
}
WSTUB(void stub_ClearSpace(const CVector&, void*), "_ZN11CTheScripts26ClearSpaceForMissionEntityERK7CVectorP7CEntity") {}
WSTUB(void stub_FindNearestWater(), "_ZN11CWaterLevel26FindNearestWaterAndItsFlowEv") {}
STUB(void* stub_GetWeaponInfo(int type, int8), "_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea") {
    At<int32>(g_weaponInfo, 0xC) = g_weaponModels[type & 63][0];
    At<int32>(g_weaponInfo, 0x10) = g_weaponModels[type & 63][1];
    return g_weaponInfo;
}
WSTUB(void stub_StopPoliceScanner(void*, uint8), "_ZN12CAudioEngine17StopPoliceScannerEh") {}
WSTUB(void stub_ScriptResetEffects(), "_ZN12CPostEffects21ScriptResetForEffectsEv") {}
STUB(void stub_ClearCrossHairs(), "_ZN14CWeaponEffects15ClearCrossHairsEv") {}
STUB(void stub_SetTexture(void*, uint32, uint32, int), "_ZN15CPedClothesDesc18SetTextureAndModelEjji") {
    ++g_setTexture;
}
WSTUB(void stub_TurnOffJetPack(void*), "_ZN17CAEPedAudioEntity14TurnOffJetPackEv") {}
STUB(void stub_SaveData(void* data, int size), "_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi") {
    std::memcpy(g_saveBuf + g_saveLen, data, size);
    g_saveLen += size;
}
STUB(void stub_LoadData(void* data, int size), "_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi") {
    std::memcpy(data, g_saveBuf + g_loadPos, size);
    g_loadPos += size;
}
STUB(void stub_SetMessage(uint16*), "_ZN4CHud10SetMessageEPt") { ++g_setMessage; }
STUB(void stub_SetHelpMessage(const char* key, uint16*, bool, bool, bool, uint32),
     "_ZN4CHud14SetHelpMessageEPKcPtbbbj") {
    ++g_helpMessage;
    g_lastHelpKey = key ? key : "";
}
STUB(void stub_ResetWastedText(), "_ZN4CHud15ResetWastedTextEv") {}
WSTUB(void stub_StopShaking(void*, int16), "_ZN4CPad11StopShakingEs") {}
WSTUB(void* stub_GetPad(int), "_ZN4CPad6GetPadEi") { return g_pad; }
WSTUB(void stub_GiveWeapon(void*, int type, uint32, bool), "_ZN4CPed10GiveWeaponE11eWeaponTypejb") {
    ++g_giveWeapon;
    g_lastGiveType = type;
}
WSTUB(void stub_ClearWeapons(void*), "_ZN4CPed12ClearWeaponsEv") { ++g_clearWeapons; }
WSTUB(void stub_RestoreHeadingRate(void*), "_ZN4CPed18RestoreHeadingRateEv") {}
WSTUB(void stub_RestartAnims(void*), "_ZN4CPed22RestartNonPartialAnimsEv") {}
WSTUB(void stub_BonePos(void*, float* pos, uint32, bool), "_ZN4CPed26GetTransformedBonePositionER5RwV3djb") {
    pos[0] = 1.0f; pos[1] = 2.0f; pos[2] = 3.0f;
}
WSTUB(void stub_Say(void*, uint16, uint32, float, uint8, uint8, uint8), "_ZN4CPed3SayEtjfhhh") { ++g_say; }
WSTUB(void stub_BikePlace(void*), "_ZN5CBike19PlaceOnRoadProperlyEv") { ++g_placeOnRoad; }
STUB(void stub_Extinguish(void*), "_ZN5CFire10ExtinguishEv") { ++g_extinguish; }
STUB(void stub_DrasticTidy(bool), "_ZN5CGame19DrasticTidyUpMemoryEb") {}
STUB(uint16* stub_TextGet(void*, const char* key), "_ZN5CText3GetEPKc") {
    g_lastTextKey = key;
    return g_textBuf;
}
WSTUB(void stub_SetGameClock(uint8 h, uint8 m, uint8 d), "_ZN6CClock12SetGameClockEhhh") {
    ++g_clockSet;
    g_clockH = h; g_clockM = m; g_clockD = d;
}
STUB(void stub_ClearDrunkBlur(), "_ZN6CMBlur14ClearDrunkBlurEv") {}
WSTUB(float stub_GetStatValue(uint16 stat), "_ZN6CStats12GetStatValueEt") {
    return stat == 181 ? g_stat181 : 0.0f;
}
WSTUB(void stub_SetStatValue(uint16, float), "_ZN6CStats12SetStatValueEtf") {}
WSTUB(void stub_IncrementStat(uint16, float), "_ZN6CStats13IncrementStatEtf") { ++g_incrementStat; }
WSTUB(void stub_UpdateRespect(uint8), "_ZN6CStats17UpdateRespectStatEh") {}
WSTUB(void stub_UpdateSexAppeal(), "_ZN6CStats19UpdateSexAppealStatEv") {}
WSTUB(void stub_UpdateStatsRespawn(), "_ZN6CStats20UpdateStatsOnRespawnEv") {}
WSTUB(void stub_TimerStop(), "_ZN6CTimer4StopEv") { ++g_timerStop; }
WSTUB(void stub_TimerResume(), "_ZN6CTimer6ResumeEv") { ++g_resume; }
WSTUB(void stub_TimerUpdate(), "_ZN6CTimer6UpdateEv") { ++g_timerUpdate; }
WSTUB(void stub_TimerSuspend(), "_ZN6CTimer7SuspendEv") { ++g_suspend; }
WSTUB(float stub_FindGroundZ(float, float), "_ZN6CWorld19FindGroundZForCoordEff") { return g_groundZ; }
WSTUB(bool stub_LOSClear(const CVector&, const CVector&, bool, bool, bool, bool, bool, bool, bool),
      "_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb") { return g_losClear; }
WSTUB(void stub_ClearExciting(const CVector&, float, uint8), "_ZN6CWorld26ClearExcitingStuffFromAreaERK7CVectorfh") {}
WSTUB(void stub_WorldAdd(void*), "_ZN6CWorld3AddEP7CEntity") { ++g_addEntity; }
WSTUB(void stub_WorldRemove(void*), "_ZN6CWorld6RemoveEP7CEntity") { ++g_removeEntity; }
WSTUB(void stub_SetFadeColour(void*, uint8, uint8, uint8), "_ZN7CCamera13SetFadeColourEhhh") {}
WSTUB(void stub_SetMotionBlur(void*, int, int, int, int, int), "_ZN7CCamera13SetMotionBlurEiiiii") {}
WSTUB(CVector stub_GetGameCamPos(void*), "_ZN7CCamera18GetGameCamPositionEv") { return g_camPos; }
WSTUB(void stub_RestoreJumpCut(void*), "_ZN7CCamera18RestoreWithJumpCutEv") {}
WSTUB(void stub_SetCamBehind(void*), "_ZN7CCamera48SetCameraDirectlyBehindForFollowPed_CamOnAStringEv") {}
WSTUB(void stub_Fade(void*, float duration, int16 dir), "_ZN7CCamera4FadeEfs") {
    ++g_fadeCount;
    g_lastFadeDuration = duration;
    g_lastFadeDir = dir;
}
WSTUB(bool stub_GetIsOnScreen(void*), "_ZN7CEntity13GetIsOnScreenEv") { return g_onScreen; }
WSTUB(void stub_RegisterRef(void*, void**), "_ZN7CEntity17RegisterReferenceEPPS_") { ++g_registerRef; }
WSTUB(void stub_CleanUpRef(void*, void**), "_ZN7CEntity19CleanUpOldReferenceEPPS_") { ++g_cleanUpRef; }
WSTUB(void stub_SetRotateZ(void*, float), "_ZN7CMatrix14SetRotateZOnlyEf") {}
WSTUB(void stub_Normalise(CVector* v), "_ZN7CVector9NormaliseEv") {
    const float mag = std::sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
    if (mag > 0.0f) {
        v->x /= mag; v->y /= mag; v->z /= mag;
    } else {
        v->x = 1.0f;
    }
}
WSTUB(void stub_WantedReset(void* self), "_ZN7CWanted5ResetEv") {
    ++g_wantedReset;
    g_wantedResetThis = self;
}
WSTUB(void stub_ClearInteresting(), "_ZN8CCarCtrl27ClearInterestingVehicleListEv") {}
STUB(void stub_RebuildPlayer(void*, bool), "_ZN8CClothes13RebuildPlayerEP10CPlayerPedb") { ++g_rebuildPlayer; }
STUB(void stub_RebuildIfNeeded(void*), "_ZN8CClothes21RebuildPlayerIfNeededEP10CPlayerPed") { ++g_rebuildIfNeeded; }
WSTUB(void stub_PlayerArrestedOrDied(), "_ZN8CGarages20PlayerArrestedOrDiedEv") {}
WSTUB(void stub_CloseHideOut(), "_ZN8CGarages29CloseHideOutGaragesBeforeSaveEv") {}
STUB(void* stub_GetAcquaintances(int), "_ZN8CPedType23GetPedTypeAcquaintancesEi") { return g_acq; }
WSTUB(void stub_PickupsPassTime(uint32 t), "_ZN8CPickups8PassTimeEj") {
    ++g_pickupsPassTime;
    g_lastPickupsTime = t;
}
STUB(void stub_PoliceRestart(CVector, CVector* out, float* heading),
     "_ZN8CRestart29FindClosestPoliceRestartPointE7CVectorPS0_Pf") {
    *out = g_restartPos;
    *heading = g_restartHeading;
}
STUB(void stub_HospitalRestart(CVector, CVector* out, float* heading),
     "_ZN8CRestart31FindClosestHospitalRestartPointE7CVectorPS0_Pf") {
    *out = g_restartPos;
    *heading = g_restartHeading;
}
WSTUB(void stub_RemovePassenger(void*, void*), "_ZN8CVehicle15RemovePassengerEP4CPed") { ++g_removePassenger; }
STUB(void stub_AddBigMessage(uint16*, uint32, uint16), "_ZN9CMessages13AddBigMessageEPtjt") { ++g_bigMessage; }
STUB(void stub_ClearMessages(uint8), "_ZN9CMessages13ClearMessagesEh") {}
WSTUB(void stub_RequestObjects(const CVector&, float, int), "_ZN9CRenderer25RequestObjectsInDirectionERK7CVectorfi") {}
WSTUB(void stub_RemoveLoadedShop(), "_ZN9CShopping16RemoveLoadedShopEv") {}
STUB(void* stub_GetSimplestTask(const void*), "_ZNK12CTaskManager21GetSimplestActiveTaskEv") {
    ++g_taskManagerCalls;
    return nullptr;
}
WSTUB(void* stub_GetTaskSwim(const void*), "_ZNK16CPedIntelligence11GetTaskSwimEv") {
    return g_swim ? g_intelligence : nullptr;
}
WSTUB(void* stub_GetTaskJetPack(const void*), "_ZNK16CPedIntelligence14GetTaskJetPackEv") {
    return g_jetpack ? g_intelligence : nullptr;
}

// ---- helpers ---------------------------------------------------------
static void* Info(int i) { return stub_Players + i * 0x1D8; }
static void SetPedPos(int i, float x, float y, float z) {
    At<CVector>(g_ped[i], 0x8) = CVector(x, y, z);
}

static void ResetState() {
    std::memset(stub_Players, 0, sizeof(stub_Players));
    std::memset(g_ped, 0, sizeof(g_ped));
    std::memset(g_vehicle, 0, sizeof(g_vehicle));
    std::memset(g_playerData, 0, sizeof(g_playerData));
    std::memset(g_wanted, 0, sizeof(g_wanted));
    std::memset(g_clothes, 0, sizeof(g_clothes));
    std::memset(g_pad, 0, sizeof(g_pad));
    std::memset(stub_TheCamera, 0, sizeof(stub_TheCamera));
    std::memset(stub_BigMessage, 0, sizeof(stub_BigMessage));
    std::memset(stub_cheats, 0, sizeof(stub_cheats));
    std::memset(stub_infoForModel, 0, sizeof(stub_infoForModel));
    for (int i = 0; i < 32; ++i)
        g_vtbl[i] = reinterpret_cast<void*>(&FakeDtor);
    g_vtbl[15] = reinterpret_cast<void*>(&FakeTeleport);
    for (int i = 0; i < 2; ++i) {
        At<void**>(g_ped[i], 0x0) = g_vtbl;
        At<void*>(g_ped[i], 0x538) = g_intelligence;
        At<void*>(g_ped[i], 0x540) = g_playerData;
        At<uint32>(g_ped[i], 0x584) = 1;  // bIsStanding
        At<float>(g_ped[i], 0x6AC) = 100.0f;
        At<void*>(Info(i), 0x0) = g_ped[i];
        At<uint8>(Info(i), 0x18B) = 150;  // MaxHealth
        SetPedPos(i, 0.0f, 0.0f, 10.0f);
    }
    At<void**>(g_vehicle, 0x0) = g_vtbl;
    At<void*>(g_playerData, 0x0) = g_wanted;
    At<void*>(g_playerData, 0x8) = g_clothes;
    stub_PlayerInFocus = 0;
    stub_timeMs = 100000;
    stub_prevTimeMs = 100000;
    stub_frameCounter = 0;
    stub_clockHours = 10;
    stub_clockMinutes = 30;
    stub_currentDay = 3;
    stub_currArea = 0;
    stub_cutscene = 0;
    stub_fadeDeath = false;
    stub_fadeArrest = false;
    stub_gbLARiots = false;
    g_coors = CVector(0.0f, 0.0f, 10.0f);
    g_infoPos = CVector(1.0f, 2.0f, 3.0f);
    g_playerVehicle = nullptr;
    g_swim = false;
    g_jetpack = false;
    g_onMission = false;
    g_onScreen = true;
    g_losClear = true;
    g_stat181 = 2.0f;
    g_restartPos = CVector(100.0f, 200.0f, 30.0f);
    g_restartHeading = 90.0f;
    for (int i = 0; i < 64; ++i)
        g_weaponModels[i][0] = g_weaponModels[i][1] = -1;
    g_fadeCount = g_clearWeapons = g_giveWeapon = g_teleport = g_dtor = 0;
    g_removeEntity = g_addEntity = g_killPlayer = g_arrestPlayer = 0;
    g_bigMessage = g_say = g_setWantedLevel = 0;
    g_pickupsPassTime = g_incrementStat = g_clockSet = 0;
    g_taskManagerCalls = g_rebuildPlayer = g_rebuildIfNeeded = 0;
    g_setTexture = g_wantedReset = g_registerRef = g_cleanUpRef = 0;
    g_removePassenger = g_placeOnRoad = g_extinguish = 0;
    g_helpMessage = g_setMessage = 0;
    g_suspend = g_resume = g_timerStop = g_timerUpdate = 0;
    g_lastHelpKey.clear();
    g_lastTextKey.clear();
    CGameLogic::InitAtStartOfGame();
    CGameLogic::bPenaltyForDeathApplies = true;
    CGameLogic::bPenaltyForArrestApplies = true;
    CGameLogic::bLimitPlayerDistance = true;
    CGameLogic::MaxPlayerDistance = 20.0f;
    CGameLogic::n2PlayerPedInFocus = 2;
    CGameLogic::SkipVehicle = nullptr;
    CGameLogic::SkipToBeFinishedByScript = false;
    std::memset(static_cast<void*>(CGameLogic::SavedWeaponSlots), 0,
                sizeof(CWeapon) * 13);
}

int main() {
    // Init / simple getters
    ResetState();
    CGameLogic::ActivePlayers = 9;
    CGameLogic::SkipState = 7;
    CGameLogic::NumAfterDeathStartPoints = 3;
    CGameLogic::GameState = 4;
    CGameLogic::TimeOfLastEvent = 123;
    CGameLogic::bScriptCoopGameGoingOn = true;
    CGameLogic::InitAtStartOfGame();
    CHECK(CGameLogic::ActivePlayers == 1);
    CHECK(CGameLogic::SkipState == 0);
    CHECK(CGameLogic::NumAfterDeathStartPoints == 0);
    CHECK(CGameLogic::GameState == 0);
    CHECK(CGameLogic::TimeOfLastEvent == 0);
    CHECK(!CGameLogic::bScriptCoopGameGoingOn);
    CHECK(!CGameLogic::IsScriptCoopGameGoingOn());
    CHECK(CGameLogic::IsCoopGameGoingOn());
    At<void*>(Info(1), 0x0) = nullptr;
    CHECK(!CGameLogic::IsCoopGameGoingOn());
    CHECK(CGameLogic::Disable2ndControllerForDebug());

    // PassTime: carry minutes/hours, day wrap + stat
    ResetState();
    CGameLogic::PassTime(45);
    CHECK(g_clockH == 11 && g_clockM == 15 && g_clockD == 3);
    CHECK(g_lastPickupsTime == 45000);
    stub_clockHours = 23;
    stub_clockMinutes = 30;
    stub_currentDay = 7;
    CGameLogic::PassTime(60);
    CHECK(g_clockH == 0 && g_clockM == 30 && g_clockD == 1);
    CHECK(g_incrementStat == 1);
    // Quirk: huge time wraps the int32 minute sum negative, so the
    // carry is skipped and the clock is set from wrapped values.
    stub_clockHours = 10;
    stub_clockMinutes = 30;
    CGameLogic::PassTime(0x7FFFFFFF);
    CHECK(g_clockH == 10);
    CHECK(g_clockM == static_cast<uint8>(30u + 0x7FFFFFFFu));

    // FindCityClosestToPoint
    CHECK(CGameLogic::FindCityClosestToPoint(CVector(2161, 2140, 0)) == 3);
    CHECK(CGameLogic::FindCityClosestToPoint(CVector(1670, -1137, 0)) == 1);
    CHECK(CGameLogic::FindCityClosestToPoint(CVector(-1810, 884, 0)) == 2);

    // IsPointWithinLineArea: unit square scaled up
    CVector square[4] = {{0, 0, 0}, {100, 0, 0}, {100, 100, 0}, {0, 100, 0}};
    CHECK(CGameLogic::IsPointWithinLineArea(square, 4, CVector(50, 50, 0)));
    CHECK(!CGameLogic::IsPointWithinLineArea(square, 4, CVector(150, 50, 0)));
    CHECK(!CGameLogic::IsPointWithinLineArea(square, 0, CVector(50, 50, 0)));

    // CalcDistanceToForbiddenTrainCrossing
    ResetState();
    CVector out(9, 9, 9);
    g_stat181 = 2.0f;  // no crossing forbidden
    CHECK_F(CGameLogic::CalcDistanceToForbiddenTrainCrossing(
                CVector(0, 0, 0), CVector(1, 0, 0), true, &out),
            100000.0f);
    CHECK(out.x == 9.0f);  // untouched
    g_stat181 = 0.0f;      // LS + LV crossings
    float d = CGameLogic::CalcDistanceToForbiddenTrainCrossing(
        CVector(82, -921, 5), CVector(0, -1, 0), false, &out);
    CHECK_F(d, 100.0f);
    CHECK_F(out.x, 0.0f);
    CHECK_F(out.y, -100.0f);
    CHECK_F(out.z, -5.0f);
    // Behind the direction and arg=false: skipped.
    d = CGameLogic::CalcDistanceToForbiddenTrainCrossing(
        CVector(82, -921, 5), CVector(-1, 0, 0), false, &out);
    CHECK_F(d, 100000.0f);

    // LaRiotsActiveHere
    ResetState();
    g_coors = CVector(2000, -1500, 10);
    CHECK(!CGameLogic::LaRiotsActiveHere());
    stub_gbLARiots = true;
    CHECK(CGameLogic::LaRiotsActiveHere());
    g_coors = CVector(500, -1500, 10);
    CHECK(CGameLogic::LaRiotsActiveHere());  // second box
    g_coors = CVector(500, -500, 10);
    CHECK(!CGameLogic::LaRiotsActiveHere());
    stub_cheats[0x4D] = 1;
    CHECK(CGameLogic::LaRiotsActiveHere());  // cheat overrides
    g_coors.z = 1000.0f;
    CHECK(!CGameLogic::LaRiotsActiveHere());  // too high

    // SetPlayerWantedLevelForForbiddenTerritories
    ResetState();
    g_stat181 = 0.0f;
    g_coors = CVector(2000, 2000, 10);  // inside Las Venturas polygon
    stub_frameCounter = 0;
    CGameLogic::SetPlayerWantedLevelForForbiddenTerritories(false);
    CHECK(g_setWantedLevel == 0);  // frame gate
    stub_frameCounter = 0x12;
    At<int32>(g_wanted, 0xC) = 777;
    CGameLogic::SetPlayerWantedLevelForForbiddenTerritories(false);
    CHECK(g_setWantedLevel == 1 && g_lastWantedLevel == 4);
    CHECK(At<int32>(g_wanted, 0xC) == 777);  // arg=false keeps it
    CGameLogic::SetPlayerWantedLevelForForbiddenTerritories(true);
    CHECK(At<int32>(g_wanted, 0xC) == 0);
    g_coors = CVector(-2000, 0, 10);  // inside San Fierro polygon
    g_setWantedLevel = 0;
    CGameLogic::SetPlayerWantedLevelForForbiddenTerritories(true);
    CHECK(g_setWantedLevel == 1);
    g_stat181 = 2.0f;  // both territories unlocked
    g_setWantedLevel = 0;
    CGameLogic::SetPlayerWantedLevelForForbiddenTerritories(true);
    CHECK(g_setWantedLevel == 0);
    g_stat181 = 0.0f;
    g_swim = true;
    CGameLogic::SetPlayerWantedLevelForForbiddenTerritories(true);
    CHECK(g_setWantedLevel == 0);  // swimming
    g_swim = false;
    At<int32>(g_wanted, 0x2C) = 4;
    CGameLogic::SetPlayerWantedLevelForForbiddenTerritories(true);
    CHECK(g_setWantedLevel == 0);  // already wanted enough

    // Skip setup / clear / waiting
    ResetState();
    At<uint16>(g_pad, 0x110) = 0xFFFF;
    CGameLogic::SetUpSkip(CVector(10, 20, 30), 45.0f, false,
                          reinterpret_cast<CVehicle*>(g_vehicle), true);
    CHECK(CGameLogic::SkipState == 1);
    CHECK(CGameLogic::SkipDestination.x == 10.0f);
    CHECK(CGameLogic::SkipTimer == stub_timeMs);
    CHECK(g_registerRef == 1);
    CHECK(CGameLogic::SkipToBeFinishedByScript);
    CHECK((At<uint16>(g_pad, 0x110) & 0x100) == 0);
    CGameLogic::ClearSkip(false);
    CHECK(CGameLogic::SkipState == 0);
    CGameLogic::SkipState = 4;
    CGameLogic::ClearSkip(true);
    CHECK(CGameLogic::SkipState == 4);  // arg protects state 4
    CGameLogic::SkipState = 2;
    CGameLogic::ClearSkip(false);
    CHECK(CGameLogic::SkipState == 0);
    CHECK(g_fadeCount == 1 && g_lastFadeDuration == 0.5f);
    CGameLogic::SkipState = 5;
    CHECK(CGameLogic::IsSkipWaitingForScriptToFadeIn());
    CHECK(CGameLogic::SkipState == 0);  // consumed
    CHECK(!CGameLogic::IsSkipWaitingForScriptToFadeIn());

    // SkipCanBeActivated
    ResetState();
    CGameLogic::SkipState = 1;
    CHECK(!CGameLogic::SkipCanBeActivated());  // no vehicle, not swimming
    g_swim = true;
    CHECK(!CGameLogic::SkipCanBeActivated());  // swim only for state 4
    CGameLogic::SkipState = 4;
    CHECK(CGameLogic::SkipCanBeActivated());
    g_swim = false;
    g_playerVehicle = g_vehicle;
    At<int32>(g_vehicle, 0x738) = 9;
    CGameLogic::SkipState = 1;
    CHECK(CGameLogic::SkipCanBeActivated());
    At<int32>(g_vehicle, 0x738) = 5;
    CHECK(!CGameLogic::SkipCanBeActivated());
    At<int32>(g_vehicle, 0x738) = 0;
    CGameLogic::SkipVehicle = reinterpret_cast<CVehicle*>(g_ped[0]);
    CHECK(!CGameLogic::SkipCanBeActivated());  // wrong vehicle
    CGameLogic::SkipVehicle = nullptr;
    stub_currArea = 1;
    CHECK(!CGameLogic::SkipCanBeActivated());
    stub_currArea = 0;
    At<uint8>(stub_TheCamera, 0x57) = 1;  // fading
    CHECK(!CGameLogic::SkipCanBeActivated());

    // UpdateSkip state 1: near destination cancels, timeout cancels
    ResetState();
    CGameLogic::SkipState = 1;
    CGameLogic::SkipDestination = CVector(10, 0, 0);
    g_coors = CVector(0, 0, 10);
    CGameLogic::UpdateSkip();
    CHECK(CGameLogic::SkipState == 0);
    CGameLogic::SkipState = 1;
    CGameLogic::SkipDestination = CVector(1000, 0, 0);
    CGameLogic::SkipTimer = stub_timeMs - 36000;
    CGameLogic::UpdateSkip();
    CHECK(CGameLogic::SkipState == 0);
    // State 3 waits for the timer then clears the pad bit
    CGameLogic::SkipState = 3;
    CGameLogic::SkipTimer = stub_timeMs + 1000;
    At<uint16>(g_pad, 0x110) = 0x100;
    CGameLogic::UpdateSkip();
    CHECK(CGameLogic::SkipState == 3);
    stub_timeMs += 2000;
    CGameLogic::UpdateSkip();
    CHECK(CGameLogic::SkipState == 0);
    CHECK((At<uint16>(g_pad, 0x110) & 0x100) == 0);
    // State 2 on foot: teleport, ground snap, pass time, fade in
    ResetState();
    CGameLogic::SkipState = 2;
    CGameLogic::SkipDestination = CVector(400, 0, 0);
    CGameLogic::SkipTimer = stub_timeMs - 1;
    g_coors = CVector(0, 0, 10);
    CGameLogic::UpdateSkip();
    CHECK(g_teleport == 1);
    CHECK(g_teleportPos.x == 400.0f);
    CHECK_F(At<CVector>(g_ped[0], 0x8).z, g_groundZ + 1.0f);
    CHECK(CGameLogic::SkipState == 3);
    CHECK(g_suspend == 1 && g_resume == 1);
    CHECK(g_lastPickupsTime == (400 / 20 + 23) * 1000);
    CHECK(g_fadeCount == 1 && g_lastFadeDuration == 1.5f);
    // State 2 in a vehicle, finished by script -> state 5
    ResetState();
    alignas(16) static char mat[0x40];
    std::memset(mat, 0, sizeof(mat));
    At<float>(mat, 0x10) = 1.0f;
    At<void*>(g_vehicle, 0x18) = mat;
    At<int32>(g_vehicle, 0x734) = 0;
    g_playerVehicle = g_vehicle;
    CGameLogic::SkipState = 2;
    CGameLogic::SkipDestination = CVector(400, 0, 0);
    CGameLogic::SkipDestinationOrientation = 90.0f;
    CGameLogic::SkipTimer = stub_timeMs - 1;
    CGameLogic::SkipToBeFinishedByScript = true;
    g_coors = CVector(0, 0, 10);
    CGameLogic::UpdateSkip();
    CHECK(g_teleport == 1);
    CHECK(g_placeOnRoad == 1);
    CHECK_F(At<CVector>(g_vehicle, 0x68).x, 0.4f);
    CHECK(CGameLogic::SkipState == 5);
    CHECK(g_fadeCount == 0);

    // Store / restore weapons, incl. the model-index quirk
    ResetState();
    At<int32>(g_ped[0], 0x730) = 22;         // slot 0 type
    At<uint32>(g_ped[0], 0x730 + 0xC) = 50;  // ammo
    At<int32>(g_ped[0], 0x750) = 23;         // slot 1 type
    CGameLogic::StorePedsWeapons(reinterpret_cast<CPed*>(g_ped[0]));
    CHECK(CGameLogic::SavedWeaponSlots[0].m_eWeaponType == 22);
    CGameLogic::RestorePedsWeapons(reinterpret_cast<CPed*>(g_ped[1]));
    CHECK(g_clearWeapons == 1);
    CHECK(g_giveWeapon == 13);  // empty slots given too (models -1)
    // Model 5 not loaded blocks slot 0 only
    g_weaponModels[22][0] = 5;
    g_weaponModels[22][1] = -1;
    g_giveWeapon = 0;
    CGameLogic::RestorePedsWeapons(reinterpret_cast<CPed*>(g_ped[1]));
    CHECK(g_giveWeapon == 12);
    At<uint8>(stub_infoForModel + 5 * 0x14, 0x10) = 1;
    g_giveWeapon = 0;
    CGameLogic::RestorePedsWeapons(reinterpret_cast<CPed*>(g_ped[1]));
    CHECK(g_giveWeapon == 13);
    // Quirk: second check reuses model1's index. model1 loaded,
    // model2 not loaded -> still given.
    g_weaponModels[22][1] = 6;
    g_giveWeapon = 0;
    CGameLogic::RestorePedsWeapons(reinterpret_cast<CPed*>(g_ped[1]));
    CHECK(g_giveWeapon == 13);

    // DoWeaponStuffAtStartOf2PlayerGame
    ResetState();
    At<int32>(g_ped[0], 0x730) = 22;
    At<uint8>(g_playerData, 0x2C) = 3;
    CGameLogic::DoWeaponStuffAtStartOf2PlayerGame(true);
    CHECK(g_giveWeapon == 1 && g_lastGiveType == 22);
    CHECK(CGameLogic::SavedWeaponSlots[0].m_eWeaponType == 22);
    g_giveWeapon = 0;
    CGameLogic::DoWeaponStuffAtStartOf2PlayerGame(false);
    CHECK(g_giveWeapon == 0);

    // Remove2ndPlayerIfPresent
    ResetState();
    CGameLogic::n2PlayerPedInFocus = 1;
    CGameLogic::Remove2ndPlayerIfPresent();
    CHECK(g_removeEntity == 1 && g_dtor == 1);
    CHECK(At<void*>(Info(1), 0x0) == nullptr);
    CHECK(g_rebuildPlayer == 1);
    CHECK(CGameLogic::n2PlayerPedInFocus == 2);
    CGameLogic::Remove2ndPlayerIfPresent();  // already gone
    CHECK(g_dtor == 1);

    // StopPlayerMovingFromDirection
    ResetState();
    At<CVector>(g_ped[0], 0x68) = CVector(-5, 3, 0);
    CGameLogic::StopPlayerMovingFromDirection(0, CVector(1, 0, 0));
    CHECK_F(At<CVector>(g_ped[0], 0x68).x, 0.0f);
    CHECK_F(At<CVector>(g_ped[0], 0x68).y, 3.0f);
    // Moving with the direction: untouched
    At<CVector>(g_ped[0], 0x68) = CVector(5, 0, 0);
    CGameLogic::StopPlayerMovingFromDirection(0, CVector(1, 0, 0));
    CHECK_F(At<CVector>(g_ped[0], 0x68).x, 5.0f);
    // Airborne without jetpack: untouched
    At<uint32>(g_ped[0], 0x584) = 0;
    At<CVector>(g_ped[0], 0x68) = CVector(-5, 0, 0);
    CGameLogic::StopPlayerMovingFromDirection(0, CVector(1, 0, 0));
    CHECK_F(At<CVector>(g_ped[0], 0x68).x, -5.0f);
    g_jetpack = true;
    CGameLogic::StopPlayerMovingFromDirection(0, CVector(1, 0, 0));
    CHECK_F(At<CVector>(g_ped[0], 0x68).x, 0.0f);

    // IsPlayerUse2PlayerControls / IsPlayerAllowedToGoInThisDirection
    ResetState();
    auto* ped0 = reinterpret_cast<CPlayerPed*>(g_ped[0]);
    auto* ped1 = reinterpret_cast<CPlayerPed*>(g_ped[1]);
    CHECK(CGameLogic::IsPlayerUse2PlayerControls(ped0));  // n2 == 2
    CGameLogic::n2PlayerPedInFocus = 0;
    CHECK(!CGameLogic::IsPlayerUse2PlayerControls(ped0));
    CHECK(CGameLogic::IsPlayerUse2PlayerControls(ped1));
    CGameLogic::n2PlayerPedInFocus = 2;
    SetPedPos(0, 0, 0, 10);
    SetPedPos(1, 10, 0, 10);
    CHECK(CGameLogic::IsPlayerAllowedToGoInThisDirection(
        ped0, CVector(-1, 0, 0), 0.0f));  // within limit
    SetPedPos(1, 30, 0, 10);
    CHECK(!CGameLogic::IsPlayerAllowedToGoInThisDirection(
        ped0, CVector(-1, 0, 0), 0.0f));  // away from partner
    CHECK(CGameLogic::IsPlayerAllowedToGoInThisDirection(
        ped0, CVector(1, 0, 0), 0.0f));  // towards partner
    CHECK(!CGameLogic::IsPlayerAllowedToGoInThisDirection(
        ped1, CVector(1, 0, 0), 0.0f));
    CGameLogic::bLimitPlayerDistance = false;
    CHECK(CGameLogic::IsPlayerAllowedToGoInThisDirection(
        ped0, CVector(-1, 0, 0), 0.0f));
    CGameLogic::bLimitPlayerDistance = true;
    CGameLogic::n2PlayerPedInFocus = 0;
    CHECK(CGameLogic::IsPlayerAllowedToGoInThisDirection(
        ped0, CVector(-1, 0, 0), 0.0f));  // focused player exempt
    g_onScreen = false;
    CHECK(!CGameLogic::IsPlayerAllowedToGoInThisDirection(
        ped1, CVector(1, 0, 0), 0.0f));
    g_onScreen = true;
    g_losClear = false;
    CHECK(!CGameLogic::IsPlayerAllowedToGoInThisDirection(
        ped1, CVector(1, 0, 0), 0.0f));

    // ForceDeathRestart
    ResetState();
    CGameLogic::ForceDeathRestart();
    CHECK(CGameLogic::GameState == 1);
    CHECK(At<uint8>(Info(0), 0x118) == 1);
    CHECK(CGameLogic::TimeOfLastEvent == stub_timeMs - 3001);
    CHECK(g_fadeCount == 1 && g_lastFadeDuration == 4.0f &&
          g_lastFadeDir == 0);

    // SortOutStreamingAndMemory
    ResetState();
    CGameLogic::SortOutStreamingAndMemory(CVector(1, 2, 3), 0.5f);
    CHECK(g_timerStop == 1 && g_timerUpdate == 1);
    CHECK_F(g_lastFarClipSet, g_farClip);

    // RestorePlayerStuffDuringResurrection
    ResetState();
    At<float>(g_ped[0], 0x6AC) = 0.0f;    // dead
    At<float>(g_ped[0], 0x6B4) = 50.0f;   // armour
    At<void*>(g_ped[0], 0x900) = g_fire;  // fire
    At<uint8>(g_fire, 0x0) = 0xFF;
    At<void*>(g_ped[0], 0x708) = g_vehicle;
    At<uint32>(g_ped[0], 0x54C) = 55;
    CGameLogic::RestorePlayerStuffDuringResurrection(
        ped0, CVector(10, 20, 30), 180.0f);
    CHECK_F(At<float>(g_ped[0], 0x6AC), 150.0f);  // MaxHealth
    CHECK_F(At<float>(g_ped[0], 0x6B4), 0.0f);
    CHECK(g_extinguish == 1);
    CHECK(At<void*>(g_ped[0], 0x900) == nullptr);
    CHECK(At<void*>(g_ped[0], 0x708) == nullptr);
    CHECK(g_wantedReset == 1 && g_wantedResetThis == g_wanted);
    CHECK(g_teleport == 1);
    CHECK_F(g_teleportPos.z, 31.0f);  // pos + 1 z
    CHECK_F(At<float>(g_ped[0], 0x6C4), 3.1415927f);
    CHECK(g_removeEntity == 1 && g_addEntity == 1);
    CHECK(g_rebuildIfNeeded == 1);  // clothes flag clear
    CHECK_F(At<float>(stub_TheCamera, 0xE8), 99999.8984375f);
    CHECK(At<float>(g_acq, 0) == At<float>(g_ped[0], 0x63C));
    // Clothes rebuild path
    At<uint32>(g_clothes, 0x24) = 1;
    CGameLogic::RestorePlayerStuffDuringResurrection(
        ped0, CVector(10, 20, 30), 0.0f);
    CHECK(g_setTexture == 1 && g_rebuildPlayer == 1);

    // ResetStuffUponResurrection
    ResetState();
    At<float>(g_ped[0], 0x6C4) = 1.5707963f;
    CGameLogic::GameState = 1;
    CGameLogic::ResetStuffUponResurrection();
    CHECK(CGameLogic::GameState == 0);
    CHECK(g_clockH == 22 && g_clockM == 30);  // +720 minutes
    CHECK(stub_CountDownCars == 10 && stub_CountDownPeds == 10);

    // Update: cutscene gate, distance warnings, failed mission
    ResetState();
    stub_cutscene = 1;
    CGameLogic::Update();
    CHECK(g_taskManagerCalls == 0);
    stub_cutscene = 0;
    SetPedPos(0, 0, 0, 10);
    SetPedPos(1, 50, 0, 10);
    CGameLogic::Update();  // OldDist = 50
    SetPedPos(1, 90, 0, 10);
    CGameLogic::Update();
    CHECK(g_lastHelpKey == "WRN_2P");
    SetPedPos(1, 10, 0, 10);
    CGameLogic::Update();  // OldDist = 10
    CGameLogic::nPrintFocusHelpTimer = 0;
    CGameLogic::nPrintFocusHelpCounter = 0;
    SetPedPos(1, 30, 0, 10);
    CGameLogic::Update();
    CHECK(g_lastHelpKey == "WRN1_2P");
    CHECK(CGameLogic::nPrintFocusHelpTimer == stub_timeMs + 15000);
    CHECK(CGameLogic::nPrintFocusHelpCounter == 1);
    // Too far apart: failed mission
    SetPedPos(1, 150, 0, 10);
    CGameLogic::Update();
    CHECK(CGameLogic::GameState == 3);
    CHECK(CGameLogic::TimeOfLastEvent == stub_timeMs);
    // Respawn after 3s at police point, no time pass, fade in
    SetPedPos(1, 10, 0, 10);
    stub_prevTimeMs = stub_timeMs + 2000;
    stub_timeMs += 4000;
    const int pickupsBefore = g_pickupsPassTime;
    CGameLogic::Update();
    CHECK(CGameLogic::GameState == 0);
    CHECK(g_pickupsPassTime == pickupsBefore);
    CHECK(At<void*>(Info(1), 0x0) == nullptr);  // 2nd player removed
    CHECK(g_lastFadeDuration == 3.0f && g_lastFadeDir == 1);

    // Update: distance limiter kills outward velocity
    ResetState();
    CGameLogic::nPrintFocusHelpCounter = 99;  // suppress warnings
    SetPedPos(0, 0, 0, 10);
    SetPedPos(1, 30, 0, 10);
    At<CVector>(g_ped[0], 0x68) = CVector(-5, 0, 0);
    At<CVector>(g_ped[1], 0x68) = CVector(5, 0, 0);
    At<uint8>(Info(0), 0x118) = 1;  // skip death detection
    At<uint8>(Info(1), 0x118) = 1;
    CGameLogic::Update();
    CHECK_F(At<CVector>(g_ped[0], 0x68).x, 0.0f);
    CHECK_F(At<CVector>(g_ped[1], 0x68).x, 0.0f);

    // Update: death detection + hospital respawn (coop: no penalty)
    ResetState();
    SetPedPos(0, 0, 0, 10);
    SetPedPos(1, 10, 0, 10);
    At<int32>(g_ped[0], 0x54C) = 55;
    At<int32>(Info(0), 0xF0) = 1000;  // Score
    CGameLogic::Update();
    CHECK(g_killPlayer == 1);
    CHECK(CGameLogic::GameState == 1);
    stub_prevTimeMs = stub_timeMs + 2000;
    stub_timeMs += 4000;
    CGameLogic::Update();
    CHECK(CGameLogic::GameState == 0);
    CHECK(At<int32>(Info(0), 0xF0) == 1000);  // coop: no penalty
    CHECK(stub_bIsHospital);
    CHECK(stub_fadeDeath);  // flag consumed/set, no 3s fade
    CHECK(At<void*>(Info(1), 0x0) == nullptr);

    // Update: death penalty solo, clamped at zero
    ResetState();
    At<void*>(Info(1), 0x0) = nullptr;
    At<int32>(Info(0), 0xF0) = 50;
    CGameLogic::GameState = 1;
    CGameLogic::TimeOfLastEvent = stub_timeMs - 4000;
    stub_prevTimeMs = stub_timeMs - 1000;
    CGameLogic::Update();
    CHECK(At<int32>(Info(0), 0xF0) == 0);
    CHECK(CGameLogic::GameState == 0);
    // First death: flag set instead of the 3s fade (quirk); only
    // the 2s crossing fade happened.
    CHECK(stub_fadeDeath);
    CHECK(g_lastFadeDuration == 2.0f);

    // Update: arrest detection, BUSTED only for player 2 (quirk)
    ResetState();
    SetPedPos(0, 0, 0, 10);
    SetPedPos(1, 10, 0, 10);
    At<int32>(g_ped[0], 0x54C) = 63;
    CGameLogic::Update();
    CHECK(g_arrestPlayer == 1 && g_say == 1);
    CHECK(CGameLogic::GameState == 2);
    CHECK(g_bigMessage == 0);
    ResetState();
    SetPedPos(0, 0, 0, 10);
    SetPedPos(1, 10, 0, 10);
    At<int32>(g_ped[1], 0x54C) = 63;
    CGameLogic::Update();
    CHECK(g_bigMessage == 1);
    CHECK(g_lastTextKey == "BUSTED");

    // Update: arrest respawn penalty by wanted level
    ResetState();
    At<void*>(Info(1), 0x0) = nullptr;
    g_onMission = true;
    At<int32>(g_wanted, 0x2C) = 4;
    At<void*>(Info(0), 0x8) = g_wanted;
    At<int32>(Info(0), 0xF0) = 1000;
    CGameLogic::GameState = 2;
    CGameLogic::TimeOfLastEvent = stub_timeMs - 5000;
    stub_prevTimeMs = stub_timeMs - 1000;
    CGameLogic::Update();
    CHECK(At<int32>(Info(0), 0xF0) == 400);  // 1000 - 600
    CHECK(g_clearWeapons >= 1);
    CHECK(CGameLogic::GameState == 0);
    CHECK(stub_fadeArrest);

    // Update: busted audio random branch (glibc rand, fixed seeds)
    ResetState();
    At<void*>(Info(1), 0x0) = nullptr;
    CGameLogic::GameState = 2;
    CGameLogic::TimeOfLastEvent = stub_timeMs;
    std::srand(6);  // first rand gives bucket 0
    CGameLogic::Update();
    CHECK(At<uint8>(Info(0), 0x190) == 1);
    CHECK(At<uint16>(Info(0), 0x192) == 1);  // 0 % 28 + 1
    At<uint8>(Info(0), 0x190) = 0;
    std::srand(0);  // bucket 1
    CGameLogic::Update();
    CHECK(At<uint8>(Info(0), 0x190) == 2);

    // Save / Load roundtrip
    ResetState();
    CGameLogic::NumAfterDeathStartPoints = 2;
    CGameLogic::AfterDeathStartPoints[0] = CVector(1, 2, 3);
    CGameLogic::AfterDeathStartPoints[1] = CVector(4, 5, 6);
    CGameLogic::AfterDeathStartPointOrientations[0] = 10.0f;
    CGameLogic::AfterDeathStartPointOrientations[1] = 20.0f;
    CGameLogic::bPenaltyForDeathApplies = false;
    CGameLogic::GameState = 2;
    CGameLogic::TimeOfLastEvent = 424242;
    g_saveLen = 0;
    CHECK(CGameLogic::Save());
    CHECK(g_saveLen == 4 + 1 + 1 + 1 + 4 + 2 * (12 + 4));
    CGameLogic::NumAfterDeathStartPoints = 0;
    CGameLogic::AfterDeathStartPoints[0] = CVector(0, 0, 0);
    CGameLogic::bPenaltyForDeathApplies = true;
    CGameLogic::GameState = 0;
    CGameLogic::TimeOfLastEvent = 0;
    g_loadPos = 0;
    CHECK(CGameLogic::Load());
    CHECK(CGameLogic::NumAfterDeathStartPoints == 2);
    CHECK(CGameLogic::AfterDeathStartPoints[1].y == 5.0f);
    CHECK(CGameLogic::AfterDeathStartPointOrientations[1] == 20.0f);
    CHECK(!CGameLogic::bPenaltyForDeathApplies);
    CHECK(CGameLogic::GameState == 2);
    CHECK(CGameLogic::TimeOfLastEvent == 424242);

    if (failures == 0)
        std::printf("all game logic tests passed\n");
    return failures ? 1 : 0;
}
