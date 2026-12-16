// Host tests for CMissionCleanup (reversed, NOT verified on
// device). Externals stubbed here; stubs for symbols already
// reversed/defined in other repo files are weak (attribute in
// front of the out-of-line definition), the rest are strong
// test doubles (several have only weak inert stubs in
// collision_stubs.cpp, which a strong stub overrides).
#include "../source/game/Control/MissionCleanup.h"
#include "../source/game/Control/Restart.h"
#include "../source/game/Core/Camera.h"
#include "../source/game/Core/Pad.h"
#include "../source/game/Core/Pools.h"
#include "../source/game/Scripts/TheScripts.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)

#define WEAK __attribute__((weak))

// ---- recording state ----
static std::vector<std::string> g_log;
static void Log(const char* name) { g_log.emplace_back(name); }
static int CountLog(const char* name) {
    int n = 0;
    for (auto& s : g_log)
        if (s == name)
            n++;
    return n;
}
static int LogIndex(const char* name) {
    for (std::size_t i = 0; i < g_log.size(); ++i)
        if (g_log[i] == name)
            return static_cast<int>(i);
    return -1;
}
template <typename T>
static T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}

// ---- fake storage ----
alignas(16) static uint8 g_playerPed[0x1000];
alignas(16) static uint8 g_playerData[0xD8];
alignas(16) static uint8 g_wanted[0x40];
alignas(16) static uint8 g_intelligence[0x100];
alignas(16) static uint8 g_findPed[0x600];
alignas(16) static uint8 g_pad[0x158];
alignas(16) static uint8 g_vehicleStorage[2 * 0xC68];
alignas(16) static uint8 g_pedStorage[2 * 0x9C8];
alignas(16) static uint8 g_objectStorage[2 * 0x220];
alignas(16) static uint8 g_matrix[0x50];
alignas(16) static uint8 g_fx[0x40];
alignas(16) static uint8 g_txdStorage[4 * 0x40];
static uint8 g_vehicleFlags[8], g_pedFlags[8], g_objectFlags[8];
struct PoolFake {
    void* storage;
    uint8* flags;
    int32 size;
    int32 freeIndex;
    bool owns;
    bool deal;
    uint8 pad[6];
};
static PoolFake g_vehiclePool, g_pedPool, g_objectPool, g_txdPool;
static void* g_taskVtable[8];
alignas(16) static uint8 g_task[0x40];
static int32 g_taskType;
static int32 FakeGetTaskType(void*) { return g_taskType; }

// configurable stub behaviour
static bool g_hasCollision, g_haveIpls;
static int32 g_actualIndex[16];
static int32 g_txdSlot;
static void* g_findTaskResult;

// ---- canonical-header externals (reversed elsewhere: weak) ----
WEAK uint8 CTheScripts::bScriptHasFadedOut;
WEAK int32 CTheScripts::bDrawCrossHair;
WEAK int32 CTheScripts::ForceRandomCarModel;
WEAK uint8 CTheScripts::RadarZoomValue;
WEAK uint8 CTheScripts::RadarShowBlipOnAllLevels;
WEAK uint8 CTheScripts::HideAllFrontEndMapBlips;
WEAK uint8 CTheScripts::bDisplayHud;
WEAK float CTheScripts::fCameraHeadingWhenPlayerIsAttached;
WEAK float CTheScripts::fCameraHeadingStepWhenPlayerIsAttached;
WEAK uint8 CTheScripts::bEnableCraneRaise;
WEAK uint8 CTheScripts::bEnableCraneLower;
WEAK uint8 CTheScripts::bEnableCraneRelease;
WEAK uint8 CTheScripts::bUseMessageFormatting;
WEAK uint16 CTheScripts::MessageCentre;
WEAK uint16 CTheScripts::MessageWidth;
WEAK uint8 CTheScripts::bDrawOddJobTitleBeforeFade;
WEAK uint8 CTheScripts::bDrawSubtitlesBeforeFade;
WEAK uint8 CTheScripts::RiotIntensity;
WEAK int32 CTheScripts::StoreVehicleIndex;
WEAK uint8 CTheScripts::StoreVehicleWasRandom;
WEAK uint8 CTheScripts::UpsideDownCars[48];
WEAK uint8 CTheScripts::StuckCars[576];
WEAK uint8 CTheScripts::bMiniGameInProgress;
WEAK uint8 CTheScripts::ScriptSprites[1024];
WEAK CTheScripts::tScriptEffectSystem
    CTheScripts::ScriptEffectSystemArray[32];
WEAK CTheScripts::tScriptSequence
    CTheScripts::ScriptSequenceTaskArray[64];
WEAK CPedPool* CPools::ms_pPedPool;
WEAK CVehiclePool* CPools::ms_pVehiclePool;
WEAK CObjectPool* CPools::ms_pObjectPool;
WEAK alignas(16) uint8 ext_TheCamera[0xDB0] __asm__("TheCamera");

WEAK void CTheScripts::ClearAllSuppressedCarModels() {
    Log("ClearAllSuppressedCarModels");
}
WEAK void CTheScripts::CleanUpThisVehicle(CVehicle* v) {
    Log("CleanUpThisVehicle");
    CHECK(v == reinterpret_cast<CVehicle*>(g_vehicleStorage + 0xC68));
}
WEAK void CTheScripts::CleanUpThisPed(CPed* p) {
    Log("CleanUpThisPed");
    CHECK(p == reinterpret_cast<CPed*>(g_pedStorage + 0x9C8));
}
WEAK void CTheScripts::CleanUpThisObject(CObject* o) {
    Log("CleanUpThisObject");
    CHECK(o == reinterpret_cast<CObject*>(g_objectStorage + 0x220));
}
WEAK int32 CTheScripts::GetActualScriptThingIndex(int32 id, uint8 type) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "GetActual(%d,%u)", id, type);
    Log(buf);
    return type < 16 ? g_actualIndex[type] : -1;
}
WEAK void CTheScripts::RemoveScriptEffectSystem(int32 id) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "RemoveScriptEffectSystem(%d)", id);
    Log(buf);
}
WEAK void CTheScripts::RemoveScriptSearchLight(int32 id) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "RemoveScriptSearchLight(%d)", id);
    Log(buf);
}
WEAK void CTheScripts::RemoveScriptCheckpoint(int32 id) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "RemoveScriptCheckpoint(%d)", id);
    Log(buf);
}
WEAK void CRestart::ClearRespawnPointForDurationOfMission() {
    Log("ClearRespawnPointForDurationOfMission");
}
WEAK CPad* CPad::GetPad(int32 pad) {
    CHECK(pad == 0);
    Log("GetPad");
    return reinterpret_cast<CPad*>(g_pad);
}
WEAK void CPad::SetDrunkInputDelay(int32 delay) {
    CHECK(reinterpret_cast<uint8*>(this) == g_pad);
    char buf[64];
    std::snprintf(buf, sizeof(buf), "SetDrunkInputDelay(%d)", delay);
    Log(buf);
}
WEAK void CCamera::Fade(float duration, int16 direction) {
    CHECK(reinterpret_cast<uint8*>(this) == ext_TheCamera);
    char buf[64];
    std::snprintf(buf, sizeof(buf), "CameraFade(%g,%d)", duration,
                  direction);
    Log(buf);
}
WEAK void CCamera::SetWideScreenOff() { Log("SetWideScreenOff"); }
WEAK void CCamera::InitialiseScriptableComponents() {
    Log("InitialiseScriptableComponents");
}
WEAK void CCamera::ResetDuckingSystem(CPed* ped) {
    CHECK(ped == nullptr);
    Log("ResetDuckingSystem");
}
WEAK void CCamera::Restore() { Log("CameraRestore"); }

// ---- asm-labelled external variables ----
// Weak = defined in a reversed repo file; strong = no repo
// definition yet.
#define GVAR(weak, type, name, mangled) \
    weak type name __asm__(mangled)
GVAR(WEAK, uint8, ext_Players[0x3B0], "_ZN6CWorld7PlayersE");
GVAR(WEAK, uint8, ext_PlayerInFocus, "_ZN6CWorld13PlayerInFocusE");
GVAR(WEAK, float, ext_PedDensityMultiplier,
     "_ZN11CPopulation20PedDensityMultiplierE");
GVAR(WEAK, float, ext_CarDensityMultiplier,
     "_ZN8CCarCtrl20CarDensityMultiplierE");
GVAR(WEAK, uint8, ext_bTrainingMission,
     "_ZN9CGangWars16bTrainingMissionE");
GVAR(WEAK, uint8, ext_bGangWarsActive,
     "_ZN9CGangWars15bGangWarsActiveE");
GVAR(WEAK, int32, ext_m_AllRandomPedsThisType,
     "_ZN11CPopulation23m_AllRandomPedsThisTypeE");
GVAR(WEAK, uint8, ext_bCanTriggerGangWar,
     "_ZN9CGangWars32bCanTriggerGangWarWhenOnAMissionE");
GVAR(WEAK, uint8, ext_m_bDontCreateRandomGangMembers,
     "_ZN11CPopulation30m_bDontCreateRandomGangMembersE");
GVAR(WEAK, uint8, ext_m_bOnlyCreateRandomGangMembers,
     "_ZN11CPopulation30m_bOnlyCreateRandomGangMembersE");
GVAR(WEAK, uint8, ext_m_bDontCreateRandomCops,
     "_ZN11CPopulation23m_bDontCreateRandomCopsE");
GVAR(WEAK, uint8, ext_NoResprays, "_ZN8CGarages10NoRespraysE");
GVAR(WEAK, uint8, ext_bMilitaryZonesDisabled,
     "_ZN10CCullZones22bMilitaryZonesDisabledE");
GVAR(, uint8, ext_g_LoadMonitor[0x20], "g_LoadMonitor");
GVAR(WEAK, uint8, ext_bArea51SamSiteDisabled,
     "_ZN7CObject22bArea51SamSiteDisabledE");
GVAR(WEAK, uint8, ext_bAircraftCarrierSamSiteDisabled,
     "_ZN7CObject31bAircraftCarrierSamSiteDisabledE");
GVAR(WEAK, uint8, ext_ThePaths[0x40], "ThePaths");
GVAR(WEAK, float, ext_gCurDistForCam, "gCurDistForCam");
GVAR(WEAK, uint8, ext_gAllowScriptedFixedCameraCollision,
     "gAllowScriptedFixedCameraCollision");
GVAR(WEAK, uint8, ext_bScriptCoopGameGoingOn,
     "_ZN10CGameLogic22bScriptCoopGameGoingOnE");
GVAR(, uint8, ext_bVideoCam, "_ZN10CSpecialFX9bVideoCamE");
GVAR(, uint8, ext_bLiftCam, "_ZN10CSpecialFX8bLiftCamE");
GVAR(WEAK, int32, ext_currArea, "_ZN5CGame8currAreaE");
GVAR(WEAK, uint8, ext_ms_bDisabled,
     "_ZN17CEntryExitManager12ms_bDisabledE");
GVAR(, uint8, ext_AudioEngine[0x40], "AudioEngine");
GVAR(, uint8, ext_gFireManager[0xD28], "gFireManager");
GVAR(WEAK, int16, ext_m_ItemToFlash, "_ZN4CHud13m_ItemToFlashE");
GVAR(WEAK, uint8, ext_ms_disableStreaming,
     "_ZN10CStreaming19ms_disableStreamingE");
GVAR(WEAK, uint8, ext_bScriptDontDisplayRadar,
     "_ZN4CHud23bScriptDontDisplayRadarE");
GVAR(WEAK, uint8, ext_bScriptDontDisplayVehicleName,
     "_ZN4CHud29bScriptDontDisplayVehicleNameE");
GVAR(WEAK, uint8, ext_bScriptDontDisplayAreaName,
     "_ZN4CHud26bScriptDontDisplayAreaNameE");
GVAR(WEAK, uint8, ext_bScriptForceDisplayWithCounters,
     "_ZN4CHud31bScriptForceDisplayWithCountersE");
GVAR(WEAK, uint8, ext_FrontEndMenuManager[0x40], "FrontEndMenuManager");
GVAR(, uint8, ext_OnscnTimer[0x154], "_ZN12CUserDisplay10OnscnTimerE");
GVAR(WEAK, uint8, ext_ms_groups[8 * 0x4A0],
     "_ZN10CPedGroups9ms_groupsE");
GVAR(WEAK, float, ext_ms_fPlayerGroupMaxSeparation,
     "_ZN19CPedGroupMembership28ms_fPlayerGroupMaxSeparationE") = 80.0f;
GVAR(WEAK, uint8, ext_bDisableRemoteDetonation,
     "_ZN8CVehicle24bDisableRemoteDetonationE");
GVAR(WEAK, uint8, ext_bDisableRemoteDetonationOnContact,
     "_ZN8CVehicle33bDisableRemoteDetonationOnContactE");
GVAR(WEAK, uint8, ext_ms_forceVehicleLightsOff,
     "_ZN8CVehicle24ms_forceVehicleLightsOffE");
GVAR(WEAK, uint8, ext_GameState, "_ZN10CGameLogic9GameStateE");
GVAR(WEAK, uint8, ext_bShowUpdateStats,
     "_ZN6CStats16bShowUpdateStatsE");
GVAR(WEAK, float, ext_ms_fGunShotSenseRangeForRiot2,
     "_ZN13CEventGunShot29ms_fGunShotSenseRangeForRiot2E");
GVAR(, uint8, ext_ms_taskSequence[64 * 0x70],
     "_ZN14CTaskSequences15ms_taskSequenceE");
GVAR(, uint8, ext_ms_bIsOpened[64],
     "_ZN14CTaskSequences12ms_bIsOpenedE");
GVAR(, uint8, ext_ms_activated[64],
     "_ZN18CScripted2dEffects12ms_activatedE");
GVAR(WEAK, void*, ext_ms_pTxdPool, "_ZN9CTxdStore11ms_pTxdPoolE");

// ---- asm-labelled external functions ----
// Weak = reversed elsewhere; strong = unmapped in the ledger
// (FindPlayerWanted/FindPlayerPed/ClearScriptRoadBlocks/
// UnloadDecisionMaker), overriding weak inert stubs.
#define STUB(weak, ret, name, mangled, args)                            \
    extern "C" weak ret name args __asm__(mangled);                     \
    extern "C" weak ret name args

STUB(WEAK, bool, stub_HasCollisionLoaded,
     "_ZN9CColStore18HasCollisionLoadedERK7CVectori",
     (const CVector& pos, int32 area)) {
    char buf[96];
    std::snprintf(buf, sizeof(buf), "HasCollisionLoaded(%g,%g,%g,%d)",
                  pos.x, pos.y, pos.z, area);
    Log(buf);
    return g_hasCollision;
}
STUB(WEAK, bool, stub_HaveIplsLoaded,
     "_ZN9CIplStore14HaveIplsLoadedERK7CVectori",
     (const CVector& pos, int32 area)) {
    char buf[96];
    std::snprintf(buf, sizeof(buf), "HaveIplsLoaded(%g,%g,%g,%d)", pos.x,
                  pos.y, pos.z, area);
    Log(buf);
    return g_haveIpls;
}
STUB(WEAK, void, stub_AddToMovingList,
     "_ZN9CPhysical15AddToMovingListEv", (void* self)) {
    Log(self == g_vehicleStorage + 0xC68   ? "AddToMovingList(veh)"
        : self == g_pedStorage + 0x9C8     ? "AddToMovingList(ped)"
        : self == g_objectStorage + 0x220  ? "AddToMovingList(obj)"
                                           : "AddToMovingList(?)");
}
STUB(WEAK, void, stub_AutomobilePlaceOnRoadProperly,
     "_ZN11CAutomobile19PlaceOnRoadProperlyEv", (void*)) {
    Log("AutomobilePlaceOnRoadProperly");
}
STUB(WEAK, void, stub_BikePlaceOnRoadProperly,
     "_ZN5CBike19PlaceOnRoadProperlyEv", (void*)) {
    Log("BikePlaceOnRoadProperly");
}
STUB(WEAK, void, stub_DisableRandomTrains,
     "_ZN6CTrain19DisableRandomTrainsEb", (bool b)) {
    Log(b ? "DisableRandomTrains(1)" : "DisableRandomTrains(0)");
}
STUB(WEAK, void, stub_ReleaseMissionTrains,
     "_ZN6CTrain20ReleaseMissionTrainsEv", ()) {
    Log("ReleaseMissionTrains");
}
STUB(WEAK, void, stub_SwitchAmbientPlanes,
     "_ZN6CPlane19SwitchAmbientPlanesEb", (bool b)) {
    Log(b ? "SwitchAmbientPlanes(1)" : "SwitchAmbientPlanes(0)");
}
STUB(WEAK, void, stub_FillZonesWithGangColours,
     "_ZN9CTheZones24FillZonesWithGangColoursEb", (bool b)) {
    Log(b ? "FillZonesWithGangColours(1)"
          : "FillZonesWithGangColours(0)");
}
STUB(WEAK, void, stub_ClearSpecificZones,
     "_ZN9CGangWars34ClearSpecificZonesToTriggerGangWarEv", ()) {
    Log("ClearSpecificZonesToTriggerGangWar");
}
STUB(WEAK, void, stub_AllRespraysCloseOrOpen,
     "_ZN8CGarages22AllRespraysCloseOrOpenEb", (bool b)) {
    Log(b ? "AllRespraysCloseOrOpen(1)" : "AllRespraysCloseOrOpen(0)");
}
STUB(, void*, stub_FindPlayerWanted, "_Z16FindPlayerWantedi",
     (int32 player)) {
    CHECK(player == -1);
    Log("FindPlayerWanted");
    return g_wanted;
}
STUB(WEAK, void, stub_RemoveMissionPickUps,
     "_ZN8CPickups20RemoveMissionPickUpsEv", ()) {
    Log("RemoveMissionPickUps");
}
STUB(, void, stub_ClearScriptRoadBlocks,
     "_ZN11CRoadBlocks21ClearScriptRoadBlocksEv", ()) {
    Log("ClearScriptRoadBlocks");
}
STUB(WEAK, void, stub_DisableCopBikes,
     "_ZN10CStreaming15DisableCopBikesEb", (bool b)) {
    Log(b ? "DisableCopBikes(1)" : "DisableCopBikes(0)");
}
STUB(WEAK, void, stub_ReleaseRequestedNodes,
     "_ZN9CPathFind21ReleaseRequestedNodesEv", (void* self)) {
    CHECK(self == ext_ThePaths);
    Log("ReleaseRequestedNodes");
}
STUB(WEAK, void, stub_UnMarkAllRoadNodes,
     "_ZN9CPathFind30UnMarkAllRoadNodesAsDontWanderEv", (void* self)) {
    CHECK(self == ext_ThePaths);
    Log("UnMarkAllRoadNodesAsDontWander");
}
STUB(WEAK, void, stub_TidyUpNodeSwitches,
     "_ZN9CPathFind30TidyUpNodeSwitchesAfterMissionEv", (void* self)) {
    CHECK(self == ext_ThePaths);
    Log("TidyUpNodeSwitchesAfterMission");
}
STUB(WEAK, void, stub_RemoveUnusedRecordings,
     "_ZN17CVehicleRecording32RemoveAllRecordingsThatArentUsedEv", ()) {
    Log("RemoveAllRecordingsThatArentUsed");
}
STUB(WEAK, void, stub_ScriptResetForEffects,
     "_ZN12CPostEffects21ScriptResetForEffectsEv", ()) {
    Log("ScriptResetForEffects");
}
STUB(WEAK, void, stub_StopExtraColour,
     "_ZN10CTimeCycle15StopExtraColourEb", (bool b)) {
    Log(b ? "StopExtraColour(1)" : "StopExtraColour(0)");
}
STUB(WEAK, void, stub_ClearMissionAudio,
     "_ZN12CAudioEngine17ClearMissionAudioEh",
     (void* self, uint8 slot)) {
    CHECK(self == ext_AudioEngine);
    char buf[64];
    std::snprintf(buf, sizeof(buf), "ClearMissionAudio(%u)", slot);
    Log(buf);
}
STUB(WEAK, void, stub_AudioService, "_ZN12CAudioEngine7ServiceEv",
     (void* self)) {
    CHECK(self == ext_AudioEngine);
    Log("AudioService");
}
STUB(WEAK, void, stub_ReleaseWeather, "_ZN8CWeather14ReleaseWeatherEv",
     ()) {
    Log("ReleaseWeather");
}
STUB(WEAK, void, stub_SetMissionDoesntRequireSpecialChar,
     "_ZN10CStreaming34SetMissionDoesntRequireSpecialCharEi",
     (int32 i)) {
    char buf[64];
    std::snprintf(buf, sizeof(buf),
                  "SetMissionDoesntRequireSpecialChar(%d)", i);
    Log(buf);
}
STUB(WEAK, void, stub_ForceRender, "_ZN10C3dMarkers11ForceRenderEh",
     (uint8 b)) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "ForceRender(%u)", b);
    Log(buf);
}
STUB(WEAK, void, stub_SetDefaultTaskAllocatorType,
     "_ZN21CPedGroupIntelligence27SetDefaultTaskAllocatorTypeEi",
     (void* self, int32 type)) {
    CHECK(self == ext_ms_groups + 2 * 0x4A0 + 0x60);
    char buf[64];
    std::snprintf(buf, sizeof(buf), "SetDefaultTaskAllocatorType(%d)",
                  type);
    Log(buf);
}
STUB(WEAK, void, stub_SetGroupDecisionMakerType,
     "_ZN21CPedGroupIntelligence25SetGroupDecisionMakerTypeEi",
     (void* self, int32 type)) {
    CHECK(self == ext_ms_groups + 2 * 0x4A0 + 0x60);
    char buf[64];
    std::snprintf(buf, sizeof(buf), "SetGroupDecisionMakerType(%d)",
                  type);
    Log(buf);
}
STUB(WEAK, void, stub_ForceGroupToAlwaysFollow,
     "_ZN10CPlayerPed24ForceGroupToAlwaysFollowEb",
     (void* self, bool b)) {
    CHECK(self == g_playerPed);
    Log(b ? "ForceGroupToAlwaysFollow(1)"
          : "ForceGroupToAlwaysFollow(0)");
}
STUB(WEAK, void, stub_ForceGroupToNeverFollow,
     "_ZN10CPlayerPed23ForceGroupToNeverFollowEb",
     (void* self, bool b)) {
    CHECK(self == g_playerPed);
    Log(b ? "ForceGroupToNeverFollow(1)" : "ForceGroupToNeverFollow(0)");
}
STUB(WEAK, void, stub_MakePlayerGroupReappear,
     "_ZN10CPlayerPed23MakePlayerGroupReappearEv", (void* self)) {
    CHECK(self == g_playerPed);
    Log("MakePlayerGroupReappear");
}
STUB(WEAK, void, stub_EnablePedSpeech, "_ZN4CPed15EnablePedSpeechEv",
     (void* self)) {
    CHECK(self == g_playerPed);
    Log("EnablePedSpeech");
}
STUB(WEAK, void, stub_EnablePedSpeechForScriptSpeech,
     "_ZN4CPed30EnablePedSpeechForScriptSpeechEv", (void* self)) {
    CHECK(self == g_playerPed);
    Log("EnablePedSpeechForScriptSpeech");
}
STUB(WEAK, void*, stub_FindTaskByType,
     "_ZNK12CTaskManager14FindTaskByTypeEii",
     (const void* self, int32 type, int32 priority)) {
    CHECK(self == g_intelligence + 0x8);
    char buf[64];
    std::snprintf(buf, sizeof(buf), "FindTaskByType(%d,%d)", type,
                  priority);
    Log(buf);
    return g_findTaskResult;
}
STUB(WEAK, void, stub_MobilePhoneStop,
     "_ZN26CTaskComplexUseMobilePhone4StopEP4CPed",
     (void* self, void* ped)) {
    CHECK(self == g_task);
    CHECK(ped == g_playerPed);
    Log("MobilePhoneStop");
}
STUB(WEAK, void, stub_ClearSkip, "_ZN10CGameLogic9ClearSkipEb",
     (bool b)) {
    Log(b ? "ClearSkip(1)" : "ClearSkip(0)");
}
STUB(, void*, stub_FindPlayerPed, "_Z13FindPlayerPedi",
     (int32 player)) {
    CHECK(player == -1);
    Log("FindPlayerPed");
    return g_findPed;
}
STUB(WEAK, void, stub_ClearAllScriptFireFlags,
     "_ZN12CFireManager23ClearAllScriptFireFlagsEv", (void* self)) {
    CHECK(self == ext_gFireManager);
    Log("ClearAllScriptFireFlags");
}
STUB(WEAK, void, stub_MakePlayerSafe,
     "_ZN11CPlayerInfo14MakePlayerSafeEbf",
     (void* self, bool safe, float radius)) {
    CHECK(self == ext_Players);
    char buf[64];
    std::snprintf(buf, sizeof(buf), "MakePlayerSafe(%d,%g)", safe,
                  radius);
    Log(buf);
}
STUB(WEAK, void, stub_SetHelpMessage,
     "_ZN4CHud14SetHelpMessageEPKcPtbbbj",
     (const char* text, uint16* text2, bool a, bool b, bool c,
      uint32 d)) {
    CHECK(text == nullptr && text2 == nullptr);
    char buf[64];
    std::snprintf(buf, sizeof(buf), "SetHelpMessage(%d,%d,%d,%u)", a, b,
                  c, d);
    Log(buf);
}
STUB(WEAK, void, stub_FxKill, "_ZN10FxSystem_c4KillEv", (void* self)) {
    CHECK(self == g_fx);
    Log("FxKill");
}
STUB(WEAK, void, stub_RemoveGroup, "_ZN10CPedGroups11RemoveGroupEi",
     (int32 i)) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "RemoveGroup(%d)", i);
    Log(buf);
}
STUB(, void, stub_UnloadDecisionMaker,
     "_ZN29CDecisionMakerTypesFileLoader19UnloadDecisionMakerEi",
     (int32 i)) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "UnloadDecisionMaker(%d)", i);
    Log(buf);
}
static void* g_firstSprite;
static void* g_lastSprite;
STUB(WEAK, void, stub_SpriteDelete, "_ZN9CSprite2d6DeleteEv",
     (void* self)) {
    if (!g_firstSprite)
        g_firstSprite = self;
    g_lastSprite = self;
    Log("SpriteDelete");
}
STUB(WEAK, int32, stub_FindTxdSlot, "_ZN9CTxdStore11FindTxdSlotEPKc",
     (const char* name)) {
    CHECK(std::strcmp(name, "script") == 0);
    Log("FindTxdSlot");
    return g_txdSlot;
}
STUB(WEAK, void, stub_RemoveTxd, "_ZN9CTxdStore9RemoveTxdEi",
     (int32 slot)) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "RemoveTxd(%d)", slot);
    Log(buf);
}
STUB(WEAK, void, stub_SequenceFlush,
     "_ZN20CTaskComplexSequence5FlushEv", (void* self)) {
    char buf[96];
    std::snprintf(buf, sizeof(buf), "SequenceFlush(%ld)",
                  static_cast<long>(static_cast<uint8*>(self) -
                                    ext_ms_taskSequence));
    Log(buf);
}
STUB(WEAK, uint32, stub_GetPedFlag, "_ZN8CPedType10GetPedFlagEi",
     (int32 type)) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "GetPedFlag(%d)", type);
    Log(buf);
    return 0x1000 + type;
}
STUB(WEAK, void, stub_ClearPedTypeAsAcquaintance,
     "_ZN8CPedType26ClearPedTypeAsAcquaintanceEiij",
     (int32 a, int32 b, uint32 flag)) {
    char buf[96];
    std::snprintf(buf, sizeof(buf), "ClearAsAcquaintance(%d,%d,%u)", a,
                  b, flag);
    Log(buf);
}
STUB(WEAK, void, stub_ClearPedTypeAcquaintances,
     "_ZN8CPedType25ClearPedTypeAcquaintancesEii", (int32 a, int32 b)) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "ClearAcquaintances(%d,%d)", a, b);
    Log(buf);
}

// ---- setup ----
static void Reset() {
    g_log.clear();
    g_firstSprite = g_lastSprite = nullptr;
    std::memset(ext_Players, 0, sizeof(ext_Players));
    std::memset(g_playerPed, 0, sizeof(g_playerPed));
    std::memset(g_playerData, 0, sizeof(g_playerData));
    std::memset(g_wanted, 0, sizeof(g_wanted));
    std::memset(g_intelligence, 0, sizeof(g_intelligence));
    std::memset(g_findPed, 0, sizeof(g_findPed));
    std::memset(g_pad, 0, sizeof(g_pad));
    std::memset(g_vehicleStorage, 0, sizeof(g_vehicleStorage));
    std::memset(g_pedStorage, 0, sizeof(g_pedStorage));
    std::memset(g_objectStorage, 0, sizeof(g_objectStorage));
    std::memset(g_matrix, 0, sizeof(g_matrix));
    std::memset(g_txdStorage, 0, sizeof(g_txdStorage));
    std::memset(g_vehicleFlags, 0, sizeof(g_vehicleFlags));
    std::memset(g_pedFlags, 0, sizeof(g_pedFlags));
    std::memset(g_objectFlags, 0, sizeof(g_objectFlags));
    g_vehicleFlags[1] = g_pedFlags[1] = g_objectFlags[1] = 7;
    g_vehiclePool = {g_vehicleStorage, g_vehicleFlags, 2, 0, true,
                     false, {}};
    g_pedPool = {g_pedStorage, g_pedFlags, 2, 0, true, false, {}};
    g_objectPool = {g_objectStorage, g_objectFlags, 2, 0, true, false,
                    {}};
    g_txdPool = {g_txdStorage, nullptr, 4, 0, true, false, {}};
    CPools::ms_pVehiclePool =
        reinterpret_cast<CVehiclePool*>(&g_vehiclePool);
    CPools::ms_pPedPool = reinterpret_cast<CPedPool*>(&g_pedPool);
    CPools::ms_pObjectPool =
        reinterpret_cast<CObjectPool*>(&g_objectPool);
    ext_ms_pTxdPool = &g_txdPool;
    At<void*>(g_txdStorage, 2 * 0x40) = g_fx;

    At<void*>(ext_Players, 0x0) = g_playerPed;
    ext_Players[0x5D] = 9;
    ext_Players[0x5E] = 9;
    At<void*>(g_playerPed, 0x540) = g_playerData;
    At<void*>(g_playerPed, 0x538) = g_intelligence;
    At<float>(g_playerPed, 0x908) = 2.5f;
    At<void*>(g_playerData, 0x0) = g_wanted;
    At<uint16>(g_playerData, 0x48) = 0xFFFF;
    At<int32>(g_playerData, 0x4C) = 2;
    At<uint8>(g_playerData, 0x57) = 1;
    At<float>(g_wanted, 0x14) = 3.0f;
    At<uint8>(g_wanted, 0x1E) = 0xFF;
    At<uint16>(g_pad, 0x110) = 0xFFFF;
    for (int i = 0; i < 8; ++i)
        g_pad[0x12C + i] = 1;
    std::memset(ext_TheCamera, 0, 0xDB0);
    ext_TheCamera[0x4B] = 1;
    At<int16>(ext_TheCamera, 0x4C) = 11;
    At<int16>(ext_TheCamera, 0x4E) = 12;
    At<int16>(ext_TheCamera, 0x50) = 13;
    At<int16>(ext_TheCamera, 0x52) = 14;
    ext_TheCamera[0xD24] = 1;
    std::memset(ext_ms_groups, 0, sizeof(ext_ms_groups));
    std::memset(ext_gFireManager, 0, sizeof(ext_gFireManager));
    At<int32>(ext_gFireManager, 0xD20) = 1;
    std::memset(ext_FrontEndMenuManager, 0,
                sizeof(ext_FrontEndMenuManager));
    ext_FrontEndMenuManager[0x21] = 1;
    std::memset(ext_OnscnTimer, 0, sizeof(ext_OnscnTimer));
    ext_OnscnTimer[0x151] = 1;
    std::memset(ext_g_LoadMonitor, 0, sizeof(ext_g_LoadMonitor));
    std::memset(ext_ms_taskSequence, 0xAA,
                sizeof(ext_ms_taskSequence));
    std::memset(ext_ms_bIsOpened, 1, sizeof(ext_ms_bIsOpened));
    std::memset(ext_ms_activated, 1, sizeof(ext_ms_activated));

    ext_PlayerInFocus = 0;
    ext_PedDensityMultiplier = 2.0f;
    ext_CarDensityMultiplier = 2.0f;
    ext_bTrainingMission = 0;
    ext_bGangWarsActive = 0;
    ext_m_AllRandomPedsThisType = 5;
    ext_bCanTriggerGangWar = 1;
    ext_m_bDontCreateRandomGangMembers = 1;
    ext_m_bOnlyCreateRandomGangMembers = 1;
    ext_m_bDontCreateRandomCops = 1;
    ext_NoResprays = 1;
    ext_bMilitaryZonesDisabled = 1;
    ext_bArea51SamSiteDisabled = 1;
    ext_bAircraftCarrierSamSiteDisabled = 0;
    ext_gCurDistForCam = 2.0f;
    ext_gAllowScriptedFixedCameraCollision = 1;
    ext_bScriptCoopGameGoingOn = 1;
    ext_bVideoCam = 1;
    ext_bLiftCam = 1;
    ext_currArea = 1;
    ext_ms_bDisabled = 1;
    ext_m_ItemToFlash = 5;
    ext_ms_disableStreaming = 1;
    ext_bScriptDontDisplayRadar = 1;
    ext_bScriptDontDisplayVehicleName = 1;
    ext_bScriptDontDisplayAreaName = 1;
    ext_bScriptForceDisplayWithCounters = 1;
    ext_bDisableRemoteDetonation = 1;
    ext_bDisableRemoteDetonationOnContact = 1;
    ext_ms_forceVehicleLightsOff = 1;
    ext_GameState = 0;
    ext_bShowUpdateStats = 0;
    ext_ms_fGunShotSenseRangeForRiot2 = 5.0f;

    CTheScripts::bScriptHasFadedOut = 0;
    CTheScripts::bDrawCrossHair = 5;
    CTheScripts::ForceRandomCarModel = 5;
    CTheScripts::RadarZoomValue = 5;
    CTheScripts::RadarShowBlipOnAllLevels = 1;
    CTheScripts::HideAllFrontEndMapBlips = 1;
    CTheScripts::bDisplayHud = 0;
    CTheScripts::fCameraHeadingWhenPlayerIsAttached = 5.0f;
    CTheScripts::fCameraHeadingStepWhenPlayerIsAttached = 5.0f;
    CTheScripts::bEnableCraneRaise = 0;
    CTheScripts::bEnableCraneLower = 0;
    CTheScripts::bEnableCraneRelease = 0;
    CTheScripts::bUseMessageFormatting = 1;
    CTheScripts::MessageCentre = 5;
    CTheScripts::MessageWidth = 5;
    CTheScripts::bDrawOddJobTitleBeforeFade = 0;
    CTheScripts::bDrawSubtitlesBeforeFade = 0;
    CTheScripts::RiotIntensity = 5;
    CTheScripts::StoreVehicleIndex = 5;
    CTheScripts::StoreVehicleWasRandom = 0;
    std::memset(CTheScripts::UpsideDownCars, 0xAA, 48);
    std::memset(CTheScripts::StuckCars, 0xAA, 576);
    CTheScripts::bMiniGameInProgress = 0;
    std::memset(CTheScripts::ScriptSprites, 0, 1024);
    for (auto& e : CTheScripts::ScriptEffectSystemArray)
        e.fx = nullptr;
    for (auto& s : CTheScripts::ScriptSequenceTaskArray)
        s.used = 1;

    g_hasCollision = true;
    g_haveIpls = true;
    for (auto& i : g_actualIndex)
        i = -1;
    g_txdSlot = -1;
    g_findTaskResult = nullptr;
    g_taskType = 1600;
    std::memset(g_task, 0, sizeof(g_task));
    std::memset(g_taskVtable, 0, sizeof(g_taskVtable));
    g_taskVtable[5] = reinterpret_cast<void*>(&FakeGetTaskType);
    At<void*>(g_task, 0x0) = g_taskVtable;
}

static void SetEntity(uint8* entity, uint64 flags, uint8 area) {
    At<uint64>(entity, 0x28) = flags;
    At<uint8>(entity, 0x4B) = area;
    At<float>(entity, 0x8) = 1.0f;  // transform pos
    At<float>(entity, 0xC) = 2.0f;
    At<float>(entity, 0x10) = 3.0f;
    At<void*>(entity, 0x18) = nullptr;
}
static uint8* Vehicle() { return g_vehicleStorage + 0xC68; }
static uint8* Ped() { return g_pedStorage + 0x9C8; }
static uint8* Object() { return g_objectStorage + 0x220; }
constexpr int32 kHandle = (1 << 8) | 7;

int main() {
    // Layout (also static_asserted in the header).
    CHECK(sizeof(CMissionCleanup) == 0x25C);
    CHECK(sizeof(cleanup_entity_struct) == 8);

    // Ctor/Init: Type/Id/Count cleared, padding untouched.
    Reset();
    alignas(8) uint8 buf[sizeof(CMissionCleanup)];
    std::memset(buf, 0xAA, sizeof(buf));
    CMissionCleanup* placed = new (buf) CMissionCleanup();
    CHECK(placed->Count == 0);
    CHECK(placed->cleanup_entities[0].Type == 0);
    CHECK(placed->cleanup_entities[74].Id == 0);
    CHECK(buf[1] == 0xAA && buf[2] == 0xAA && buf[3] == 0xAA);
    CHECK(buf[0x259] == 0xAA);
    CHECK(placed->GetMissionEntities() == placed->cleanup_entities);
    placed->AddEntityToList(42, 1);
    placed->Init();
    CHECK(placed->Count == 0 && placed->cleanup_entities[0].Id == 0);

    // Add: duplicates, Type 0 slot reuse, hole reuse, full list.
    Reset();
    CMissionCleanup mc;
    mc.AddEntityToList(111, 1);
    mc.AddEntityToList(111, 1);
    mc.AddEntityToList(222, 0);
    CHECK(mc.Count == 3);
    CHECK(mc.cleanup_entities[2].Id == 222);
    mc.AddEntityToList(333, 2); // reuses the Type-0 slot
    CHECK(mc.cleanup_entities[2].Id == 333);
    CHECK(mc.cleanup_entities[2].Type == 2);
    CHECK(mc.Count == 4);
    mc.cleanup_entities[0].Type = 0;
    mc.AddEntityToList(444, 3); // fills the hole
    CHECK(mc.cleanup_entities[0].Id == 444);
    CMissionCleanup full;
    for (int i = 0; i < 75; ++i)
        full.AddEntityToList(i, 1);
    CHECK(full.Count == 75);
    full.AddEntityToList(999, 1); // silent no-op
    CHECK(full.Count == 75);
    CHECK(full.cleanup_entities[74].Id == 74);

    // Remove: every match, Count per removal, flag clearing.
    Reset();
    mc.Init();
    SetEntity(Vehicle(), 0x40000ULL | 0x1230ULL, 7);
    mc.AddEntityToList(kHandle, 1);
    mc.AddEntityToList(kHandle, 1);
    mc.AddEntityToList(kHandle, 2);
    mc.AddEntityToList(999, 6);
    mc.RemoveEntityFromList(kHandle, 1);
    CHECK(mc.Count == 2);
    CHECK(mc.cleanup_entities[0].Type == 0);
    CHECK(mc.cleanup_entities[1].Type == 0);
    CHECK(CountLog("AddToMovingList(veh)") == 1); // second: bit clear
    CHECK(At<uint64>(Vehicle(), 0x28) == 0x1230ULL);
    mc.RemoveEntityFromList(999, 6);
    CHECK(mc.Count == 1);
    mc.RemoveEntityFromList(12345, 1); // no match
    CHECK(mc.Count == 1);
    // Static entity: bit cleared, no moving list.
    Reset();
    mc.Init();
    SetEntity(Ped(), 0x40000ULL | 0x4ULL, 7);
    mc.AddEntityToList(kHandle, 2);
    mc.RemoveEntityFromList(kHandle, 2);
    CHECK(CountLog("AddToMovingList(ped)") == 0);
    CHECK(At<uint64>(Ped(), 0x28) == 0x4ULL);
    // Negative id / flag mismatch: entry still removed.
    mc.AddEntityToList(-5, 1);
    mc.Count = 1;
    mc.RemoveEntityFromList(-5, 1);
    CHECK(mc.Count == 0 && mc.cleanup_entities[0].Type == 0);

    // CheckIfCollision: happy path for all three entity types.
    Reset();
    mc.Init();
    SetEntity(Vehicle(), 0x40000ULL, 7);
    At<int32>(Vehicle(), 0x734) = 11;
    SetEntity(Ped(), 0x40000ULL | 0x4ULL, 8); // static ped
    SetEntity(Object(), 0x40000ULL, 9);
    mc.AddEntityToList(kHandle, 1);
    mc.AddEntityToList(kHandle, 2);
    mc.AddEntityToList(kHandle, 3);
    mc.AddEntityToList(555, 6);
    mc.CheckIfCollisionHasLoadedForMissionObjects();
    CHECK(CountLog("HasCollisionLoaded(1,2,3,7)") == 1);
    CHECK(CountLog("HaveIplsLoaded(1,2,3,9)") == 1);
    CHECK(CountLog("AddToMovingList(veh)") == 1);
    CHECK(CountLog("AddToMovingList(ped)") == 0); // static
    CHECK(CountLog("AddToMovingList(obj)") == 1);
    CHECK(CountLog("AutomobilePlaceOnRoadProperly") == 1);
    CHECK(At<uint64>(Vehicle(), 0x28) == 0);
    CHECK(mc.Count == 4); // entries are not removed here

    // Vehicle base types 9 / 0 / other.
    for (int base : {9, 0, 5}) {
        Reset();
        mc.Init();
        SetEntity(Vehicle(), 0x40000ULL, 7);
        At<int32>(Vehicle(), 0x734) = base;
        mc.AddEntityToList(kHandle, 1);
        mc.CheckIfCollisionHasLoadedForMissionObjects();
        CHECK(CountLog("BikePlaceOnRoadProperly") == (base == 9));
        CHECK(CountLog("AutomobilePlaceOnRoadProperly") == (base == 0));
    }
    // Not waiting / collision not loaded / ipls not loaded.
    Reset();
    mc.Init();
    SetEntity(Vehicle(), 0, 7);
    mc.AddEntityToList(kHandle, 1);
    mc.CheckIfCollisionHasLoadedForMissionObjects();
    CHECK(g_log.empty());
    SetEntity(Vehicle(), 0x40000ULL, 7);
    g_hasCollision = false;
    mc.CheckIfCollisionHasLoadedForMissionObjects();
    CHECK(CountLog("HaveIplsLoaded(1,2,3,7)") == 0);
    CHECK(At<uint64>(Vehicle(), 0x28) == 0x40000ULL);
    g_hasCollision = true;
    g_haveIpls = false;
    mc.CheckIfCollisionHasLoadedForMissionObjects();
    CHECK(At<uint64>(Vehicle(), 0x28) == 0x40000ULL);
    // Matrix position wins over transform.
    Reset();
    mc.Init();
    SetEntity(Object(), 0x40000ULL, 4);
    At<void*>(Object(), 0x18) = g_matrix;
    At<float>(g_matrix, 0x30) = 10.0f;
    At<float>(g_matrix, 0x34) = 20.0f;
    At<float>(g_matrix, 0x38) = 30.0f;
    mc.AddEntityToList(kHandle, 3);
    mc.CheckIfCollisionHasLoadedForMissionObjects();
    CHECK(CountLog("HasCollisionLoaded(10,20,30,4)") == 1);

    // DoFadeScrewUpCheck.
    Reset();
    mc.Init();
    mc.DoFadeScrewUpCheck();
    CHECK(g_log.empty());
    CTheScripts::bScriptHasFadedOut = 1;
    ext_Players[0x118] = 1;
    mc.DoFadeScrewUpCheck();
    CHECK(CTheScripts::bScriptHasFadedOut == 0);
    CHECK(CountLog("CameraFade(0.5,1)") == 0);
    CTheScripts::bScriptHasFadedOut = 1;
    ext_Players[0x118] = 2;
    mc.DoFadeScrewUpCheck();
    CHECK(CountLog("CameraFade(0.5,1)") == 0);
    CTheScripts::bScriptHasFadedOut = 1;
    ext_Players[0x118] = 0;
    mc.DoFadeScrewUpCheck();
    CHECK(CountLog("CameraFade(0.5,1)") == 1);
    CHECK(At<uint16>(g_pad, 0x110) == 0xFFDF);
    CTheScripts::bScriptHasFadedOut = 1;
    ext_Players[0x118] = 3;
    mc.DoFadeScrewUpCheck();
    CHECK(CountLog("CameraFade(0.5,1)") == 2);

    // Process: full reset + every entry type.
    Reset();
    mc.Init();
    ext_bTrainingMission = 1;
    ext_bGangWarsActive = 0;
    ext_currArea = 0;
    ext_PlayerInFocus = 1;
    ext_GameState = 3;
    At<int32>(g_findPed, 0x54C) = 10;
    g_findTaskResult = g_task;
    g_txdSlot = 2;
    g_actualIndex[1] = 3;
    g_actualIndex[8] = 6;
    g_actualIndex[6] = 7;
    g_actualIndex[4] = 8;
    g_actualIndex[7] = 9;
    g_actualIndex[2] = 11;
    g_actualIndex[3] = 12;
    CTheScripts::ScriptEffectSystemArray[3].fx =
        reinterpret_cast<FxSystem_c*>(g_fx);
    At<int32>(ext_ms_taskSequence + 8 * 0x70, 0x6C) = 0;
    mc.AddEntityToList(kHandle, 1);
    mc.AddEntityToList(kHandle, 2);
    mc.AddEntityToList(kHandle, 3);
    mc.AddEntityToList(44, 4);
    mc.AddEntityToList(55, 5);
    mc.AddEntityToList(66, 6);
    mc.AddEntityToList(77, 7);
    mc.AddEntityToList(88, 8);
    mc.AddEntityToList(99, 9);
    mc.AddEntityToList(110, 10);
    mc.AddEntityToList(111, 11);
    mc.AddEntityToList(112, 12);
    mc.AddEntityToList(113, 13);
    mc.AddEntityToList(114, 14);
    mc.cleanup_entities[14].Id = 777; // Type 0: skipped entirely
    mc.Count = 14;
    mc.Process();

    CHECK(mc.Count == 0);
    for (int i = 0; i < 14; ++i)
        CHECK(mc.cleanup_entities[i].Type == 0 &&
              mc.cleanup_entities[i].Id == 0);
    CHECK(mc.cleanup_entities[14].Id == 777);
    // Order of the main reset sequence.
    CHECK(LogIndex("DisableRandomTrains(0)") <
          LogIndex("ReleaseMissionTrains"));
    CHECK(LogIndex("ReleaseMissionTrains") <
          LogIndex("SwitchAmbientPlanes(1)"));
    CHECK(LogIndex("FillZonesWithGangColours(1)") > 0);
    CHECK(LogIndex("ClearSpecificZonesToTriggerGangWar") >
          LogIndex("FillZonesWithGangColours(1)"));
    CHECK(LogIndex("AllRespraysCloseOrOpen(1)") <
          LogIndex("FindPlayerWanted"));
    CHECK(LogIndex("RemoveMissionPickUps") <
          LogIndex("ClearScriptRoadBlocks"));
    CHECK(LogIndex("DisableCopBikes(0)") <
          LogIndex("ReleaseRequestedNodes"));
    CHECK(LogIndex("TidyUpNodeSwitchesAfterMission") <
          LogIndex("RemoveAllRecordingsThatArentUsed"));
    CHECK(LogIndex("SetWideScreenOff") <
          LogIndex("InitialiseScriptableComponents"));
    CHECK(LogIndex("InitialiseScriptableComponents") <
          LogIndex("ResetDuckingSystem"));
    CHECK(LogIndex("ScriptResetForEffects") <
          LogIndex("StopExtraColour(0)"));
    for (int i = 0; i < 4; ++i) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "ClearMissionAudio(%d)", i);
        CHECK(CountLog(buf) == 1);
    }
    CHECK(LogIndex("AudioService") > LogIndex("ClearMissionAudio(3)"));
    CHECK(LogIndex("ReleaseWeather") > LogIndex("AudioService"));
    for (int i = 0; i < 10; ++i) {
        char buf[64];
        std::snprintf(buf, sizeof(buf),
                      "SetMissionDoesntRequireSpecialChar(%d)", i);
        CHECK(CountLog(buf) == 1);
    }
    CHECK(CountLog("ClearAllSuppressedCarModels") == 1);
    CHECK(CountLog("ForceRender(0)") == 1);
    CHECK(CountLog("SetDefaultTaskAllocatorType(1)") == 1);
    CHECK(CountLog("SetGroupDecisionMakerType(-1)") == 1);
    CHECK(CountLog("ForceGroupToAlwaysFollow(0)") == 1);
    CHECK(CountLog("ForceGroupToNeverFollow(0)") == 1);
    CHECK(CountLog("MakePlayerGroupReappear") == 1);
    CHECK(CountLog("EnablePedSpeech") == 1);
    CHECK(CountLog("EnablePedSpeechForScriptSpeech") == 1);
    CHECK(CountLog("SetDrunkInputDelay(0)") == 1);
    CHECK(CountLog("GetPad") == 9); // drunk delay + 8 disable bytes
    CHECK(CountLog("FindTaskByType(3,1600)") == 1);
    CHECK(CountLog("MobilePhoneStop") == 1);
    CHECK(CountLog("ClearSkip(1)") == 1);
    CHECK(CountLog("FindPlayerPed") == 2);
    CHECK(CountLog("ClearRespawnPointForDurationOfMission") == 1);
    CHECK(CountLog("ClearAllScriptFireFlags") == 1);
    CHECK(CountLog("CameraRestore") == 1);
    CHECK(CountLog("MakePlayerSafe(0,10000)") == 1);
    CHECK(CountLog("SetHelpMessage(1,0,0,0)") == 1);
    // Entry actions.
    CHECK(CountLog("CleanUpThisVehicle") == 1);
    CHECK(CountLog("CleanUpThisPed") == 1);
    CHECK(CountLog("CleanUpThisObject") == 1);
    CHECK(CountLog("GetActual(44,1)") == 1);
    CHECK(CountLog("FxKill") == 1);
    CHECK(CountLog("RemoveScriptEffectSystem(44)") == 1);
    CHECK(CountLog("RemoveGroup(6)") == 1);
    CHECK(ext_ms_activated[7] == 0);
    CHECK(CountLog("SequenceFlush(896)") == 1); // 8 * 0x70
    CHECK(ext_ms_taskSequence[8 * 0x70 + 0x68] == 0);
    CHECK(ext_ms_bIsOpened[8] == 0);
    CHECK(CTheScripts::ScriptSequenceTaskArray[8].used == 0);
    CHECK(CountLog("UnloadDecisionMaker(9)") == 1);
    CHECK(CountLog("RemoveScriptSearchLight(111)") == 1);
    CHECK(CountLog("RemoveScriptCheckpoint(112)") == 1);
    CHECK(CountLog("SpriteDelete") == 128);
    CHECK(g_firstSprite == CTheScripts::ScriptSprites);
    CHECK(g_lastSprite == CTheScripts::ScriptSprites + 0x3F8);
    CHECK(CountLog("FindTxdSlot") == 1);
    CHECK(CountLog("RemoveTxd(2)") == 1);
    // Ped-type acquaintances.
    CHECK(CountLog("GetPedFlag(24)") == 120);
    CHECK(CountLog("ClearAsAcquaintance(0,0,4120)") == 1);
    CHECK(CountLog("ClearAsAcquaintance(4,23,4127)") == 1);
    int clearAs = 0, clearAcq = 0;
    for (auto& s : g_log) {
        if (s.rfind("ClearAsAcquaintance", 0) == 0)
            clearAs++;
        if (s.rfind("ClearAcquaintances", 0) == 0)
            clearAcq++;
    }
    CHECK(clearAs == 960);
    CHECK(clearAcq == 40);
    CHECK(g_log.back() == "ClearAcquaintances(4,31)");
    // Global resets.
    CHECK(ext_PedDensityMultiplier == 1.0f);
    CHECK(ext_CarDensityMultiplier == 1.0f);
    CHECK(ext_bTrainingMission == 0);
    CHECK(ext_m_AllRandomPedsThisType == -1);
    CHECK(ext_bCanTriggerGangWar == 0);
    CHECK(ext_m_bDontCreateRandomGangMembers == 0);
    CHECK(ext_m_bOnlyCreateRandomGangMembers == 0);
    CHECK(ext_m_bDontCreateRandomCops == 0);
    CHECK(ext_NoResprays == 0);
    CHECK(ext_bMilitaryZonesDisabled == 0);
    CHECK(At<float>(g_wanted, 0x14) == 1.0f);
    CHECK(ext_g_LoadMonitor[0x1C] == 1);
    CHECK(ext_bArea51SamSiteDisabled == 0);
    CHECK(ext_bAircraftCarrierSamSiteDisabled == 1);
    CHECK(ext_TheCamera[0x4B] == 0);
    CHECK(At<int16>(ext_TheCamera, 0x4C) == 50);
    CHECK(At<int16>(ext_TheCamera, 0x4E) == 49);
    CHECK(At<int16>(ext_TheCamera, 0x50) == 3);
    CHECK(At<int16>(ext_TheCamera, 0x52) == 48);
    CHECK(ext_TheCamera[0xD24] == 0);
    CHECK(ext_gCurDistForCam == 1.0f);
    CHECK(ext_gAllowScriptedFixedCameraCollision == 0);
    CHECK(ext_bScriptCoopGameGoingOn == 0);
    CHECK(CTheScripts::bDrawCrossHair == 0);
    CHECK(ext_bVideoCam == 0 && ext_bLiftCam == 0);
    CHECK(ext_ms_bDisabled == 0);
    CHECK(At<int32>(ext_gFireManager, 0xD20) == 99999);
    CHECK(CTheScripts::ForceRandomCarModel == -1);
    CHECK(ext_m_ItemToFlash == -1);
    CHECK(ext_ms_disableStreaming == 0);
    CHECK(ext_bScriptDontDisplayRadar == 0);
    CHECK(ext_bScriptDontDisplayVehicleName == 0);
    CHECK(ext_bScriptDontDisplayAreaName == 0);
    CHECK(ext_bScriptForceDisplayWithCounters == 0);
    CHECK(ext_FrontEndMenuManager[0x21] == 0);
    CHECK(CTheScripts::RadarZoomValue == 0);
    CHECK(CTheScripts::RadarShowBlipOnAllLevels == 0);
    CHECK(CTheScripts::HideAllFrontEndMapBlips == 0);
    CHECK(CTheScripts::bDisplayHud == 1);
    CHECK(CTheScripts::fCameraHeadingWhenPlayerIsAttached == 0.0f);
    CHECK(CTheScripts::fCameraHeadingStepWhenPlayerIsAttached == 0.0f);
    CHECK(CTheScripts::bEnableCraneRaise == 1);
    CHECK(CTheScripts::bEnableCraneLower == 1);
    CHECK(CTheScripts::bEnableCraneRelease == 1);
    CHECK(ext_OnscnTimer[0x151] == 0);
    CHECK(CTheScripts::bUseMessageFormatting == 0);
    CHECK(CTheScripts::MessageCentre == 0);
    CHECK(CTheScripts::MessageWidth == 0);
    CHECK(CTheScripts::bDrawOddJobTitleBeforeFade == 1);
    CHECK(CTheScripts::bDrawSubtitlesBeforeFade == 1);
    CHECK(At<float>(ext_ms_groups + 2 * 0x4A0, 0x58) == 80.0f);
    CHECK(At<uint16>(g_playerData, 0x48) == 0xFEFF);
    CHECK(At<uint8>(g_playerData, 0x57) == 99);
    CHECK(At<float>(g_playerPed, 0x908) == 1.0f);
    CHECK(ext_Players[0x5D] == 1 && ext_Players[0x5E] == 0);
    CHECK(ext_Players[0x18F] == 1);
    for (int i = 0; i < 8; ++i)
        CHECK(g_pad[0x12C + i] == 0);
    CHECK(ext_bDisableRemoteDetonation == 0);
    CHECK(ext_bDisableRemoteDetonationOnContact == 0);
    CHECK(CTheScripts::RiotIntensity == 0);
    CHECK(CTheScripts::StoreVehicleIndex == -1);
    CHECK(CTheScripts::StoreVehicleWasRandom == 1);
    for (int i = 0; i < 6; ++i)
        CHECK(At<uint64>(CTheScripts::UpsideDownCars, i * 8) ==
              0xFFFFFFFFULL);
    for (int i = 0; i < 16; ++i) {
        uint8* stuck = CTheScripts::StuckCars + i * 0x24;
        CHECK(At<int32>(stuck, 0x0) == -1);
        CHECK(At<float>(stuck, 0x4) == -5000.0f);
        CHECK(At<float>(stuck, 0x8) == -5000.0f);
        CHECK(At<float>(stuck, 0xC) == -5000.0f);
        CHECK(At<int32>(stuck, 0x10) == -1);
        for (int j = 0x14; j < 0x22; ++j)
            CHECK(stuck[j] == 0);
        CHECK(stuck[0x22] == 0xAA && stuck[0x23] == 0xAA);
    }
    CHECK(ext_bShowUpdateStats == 1);
    CHECK(ext_ms_fGunShotSenseRangeForRiot2 == -1.0f);
    CHECK(ext_ms_forceVehicleLightsOff == 0);
    CHECK(At<uint8>(g_wanted, 0x1E) == 0xFA);

    // Process branches: gang wars active, area set, minigame,
    // GameState 1, no entries.
    Reset();
    mc.Init();
    ext_bTrainingMission = 1;
    ext_bGangWarsActive = 1;
    ext_currArea = 2;
    CTheScripts::bMiniGameInProgress = 1;
    ext_GameState = 1;
    mc.Process();
    CHECK(CountLog("FillZonesWithGangColours(0)") == 1);
    CHECK(CountLog("StopExtraColour(0)") == 0);
    CHECK(CountLog("CameraRestore") == 0);
    CHECK(CountLog("MakePlayerSafe(0,10000)") == 0);
    CHECK(CountLog("SetHelpMessage(1,0,0,0)") == 0);
    CHECK(CountLog("FindPlayerPed") == 0);
    CHECK(CountLog("ClearRespawnPointForDurationOfMission") == 0);
    CHECK(CountLog("MobilePhoneStop") == 0); // no task

    // GameState/ped-state gates and remote vehicle.
    Reset();
    mc.Init();
    ext_GameState = 0;
    At<int32>(g_findPed, 0x54C) = 55;
    At<void*>(ext_Players, 0xE0) = g_vehicleStorage; // remote vehicle
    mc.Process();
    CHECK(CountLog("FindPlayerPed") == 1);
    CHECK(CountLog("ClearRespawnPointForDurationOfMission") == 0);
    CHECK(CountLog("CameraRestore") == 0);
    CHECK(CountLog("MakePlayerSafe(0,10000)") == 1);
    Reset();
    mc.Init();
    ext_GameState = 2;
    mc.Process();
    CHECK(CountLog("FindPlayerPed") == 0);
    Reset();
    mc.Init();
    At<int32>(g_findPed, 0x54C) = 54;
    g_findTaskResult = g_task;
    g_taskType = 1234; // not the phone task
    mc.Process();
    CHECK(CountLog("FindPlayerPed") == 2);
    CHECK(CountLog("ClearRespawnPointForDurationOfMission") == 0);
    CHECK(CountLog("MobilePhoneStop") == 0);

    // Entry actions with missing things: fx null, sequence
    // busy, actual index -1, txd slot -1 / empty slot.
    Reset();
    mc.Init();
    g_actualIndex[1] = 3; // fx stays nullptr
    g_actualIndex[4] = 8;
    At<int32>(ext_ms_taskSequence + 8 * 0x70, 0x6C) = 5;
    mc.AddEntityToList(44, 4);
    mc.AddEntityToList(88, 8);
    mc.AddEntityToList(55, 5);   // actual -1
    mc.AddEntityToList(113, 13); // txd slot -1
    mc.Process();
    CHECK(CountLog("FxKill") == 0);
    CHECK(CountLog("RemoveScriptEffectSystem(44)") == 0);
    CHECK(CountLog("SequenceFlush(896)") == 0);
    CHECK(ext_ms_taskSequence[8 * 0x70 + 0x68] == 1);
    CHECK(CountLog("RemoveGroup(6)") == 0);
    CHECK(CountLog("RemoveTxd(2)") == 0);
    CHECK(mc.Count == 0);
    Reset();
    mc.Init();
    g_txdSlot = 1; // empty txd slot
    mc.AddEntityToList(113, 13);
    mc.Process();
    CHECK(CountLog("SpriteDelete") == 128);
    CHECK(CountLog("RemoveTxd(1)") == 0);

    // Type-0 entry: Process leaves it and Count alone.
    Reset();
    mc.Init();
    mc.cleanup_entities[0].Id = 777;
    mc.Count = 1;
    mc.Process();
    CHECK(mc.Count == 1);
    CHECK(mc.cleanup_entities[0].Id == 777);

    if (failures == 0)
        std::printf("all mission_cleanup tests passed\n");
    return failures ? 1 : 0;
}
