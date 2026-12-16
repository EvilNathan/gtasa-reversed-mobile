#include "MissionCleanup.h"

#include <cstddef>
#include <cstring>

#include "../Core/Camera.h" // TheCamera/CCamera (canonical)
#include "../Core/Entity.h" // CEntity fields (canonical)
#include "../Core/Pad.h"    // CPad (canonical)
#include "../Core/Pools.h"  // CPools pool pointers (canonical)
#include "../Scripts/TheScripts.h" // CTheScripts (canonical; its
                                   // CRunningScript placeholder is
                                   // not redefined here)
#include "Restart.h" // CRestart (canonical, Control/)

// Reimplemented from arm64 disassembly of the locked target build:
//   ctor 0x3EF7AC, Init 0x3EF7D0, FindFree 0x3EF7F4,
//   CheckIfCollisionHasLoadedForMissionObjects 0x3EF81C,
//   AddEntityToList 0x3EFAAC, RemoveEntityFromList 0x3EFAF0,
//   Process 0x3EFC7C (plus the out-of-line fragment at 0x3F7518:
//   HideAllFrontEndMapBlips = 0, then back into Process),
//   DoFadeScrewUpCheck 0x3F08D8 (also inlined at Process entry).
// Status: reversed, NOT verified on device. Claims TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Externals not reached through the canonical headers above are
// asm-labelled declarations carrying the original mangled name,
// so placeholder classes in other repo headers cannot collide
// (several of those headers also conflict with each other, e.g.
// CRect in EntryExitManager.h/ColStore.h/IplStore.h vs Entity.h,
// CPlayerInfo in World.h vs PlayerInfo.h). Object fields of
// classes not included are reached by raw offset; offsets are
// TERAMATI in this disassembly and match the owning headers
// (Peds/Ped.h, Core/PlayerInfo.h, Core/Wanted.h,
// Core/FireManager.h, HUD/MenuManager.h, ...).
//
// Quirks kept (TERAMATI):
// - ctor/Init clear Count first, then Type/Id of all 75 entries;
//   the 3 padding bytes of each entry and the tail padding are
//   never written. Count is otherwise only maintained by
//   Add/Remove and never read by any method here.
// - AddEntityToList allows duplicates and Type 0 (the slot then
//   still looks free, but Count was incremented); a full list is
//   a silent no-op. Id is stored before Type.
// - RemoveEntityFromList removes EVERY matching entry (no
//   break), decrementing Count each time (uint8 wrap), even for
//   types other than 1..3 or when the entity no longer resolves.
// - Process removes every non-zero entry after handling it,
//   re-reading Id/Type at removal time; types 6, 10 and >13 get
//   no action besides removal, type 0 is skipped entirely.
// - CheckIfCollision.../Remove only clear
//   bIsStaticWaitingForCollision (flag bit 18) when it was set,
//   and only then AddToMovingList when not bIsStatic (bit 2).
// - Pool handles are not bounds-checked (flag byte compared at
//   index ref>>8); a negative ref resolves to nullptr.

#define EXT(ret, name, mangled, args) \
    extern ret name args __asm__(mangled)
#define EXTV(type, name, mangled) extern type name __asm__(mangled)

// ---- external functions (original mangled names) ----
EXT(bool, ColStore_HasCollisionLoaded,
    "_ZN9CColStore18HasCollisionLoadedERK7CVectori",
    (const CVector& pos, int32 area));
EXT(bool, IplStore_HaveIplsLoaded,
    "_ZN9CIplStore14HaveIplsLoadedERK7CVectori",
    (const CVector& pos, int32 area));
EXT(void, Physical_AddToMovingList, "_ZN9CPhysical15AddToMovingListEv",
    (void* self));
EXT(void, Automobile_PlaceOnRoadProperly,
    "_ZN11CAutomobile19PlaceOnRoadProperlyEv", (void* self));
EXT(void, Bike_PlaceOnRoadProperly, "_ZN5CBike19PlaceOnRoadProperlyEv",
    (void* self));
EXT(void, Train_DisableRandomTrains, "_ZN6CTrain19DisableRandomTrainsEb",
    (bool disable));
EXT(void, Train_ReleaseMissionTrains,
    "_ZN6CTrain20ReleaseMissionTrainsEv", ());
EXT(void, Plane_SwitchAmbientPlanes,
    "_ZN6CPlane19SwitchAmbientPlanesEb", (bool enable));
EXT(void, TheZones_FillZonesWithGangColours,
    "_ZN9CTheZones24FillZonesWithGangColoursEb", (bool fill));
EXT(void, GangWars_ClearSpecificZones,
    "_ZN9CGangWars34ClearSpecificZonesToTriggerGangWarEv", ());
EXT(void, Garages_AllRespraysCloseOrOpen,
    "_ZN8CGarages22AllRespraysCloseOrOpenEb", (bool open));
EXT(void*, FindPlayerWanted, "_Z16FindPlayerWantedi", (int32 player));
EXT(void, Pickups_RemoveMissionPickUps,
    "_ZN8CPickups20RemoveMissionPickUpsEv", ());
EXT(void, RoadBlocks_ClearScriptRoadBlocks,
    "_ZN11CRoadBlocks21ClearScriptRoadBlocksEv", ());
EXT(void, Streaming_DisableCopBikes,
    "_ZN10CStreaming15DisableCopBikesEb", (bool disable));
EXT(void, PathFind_ReleaseRequestedNodes,
    "_ZN9CPathFind21ReleaseRequestedNodesEv", (void* self));
EXT(void, PathFind_UnMarkAllRoadNodes,
    "_ZN9CPathFind30UnMarkAllRoadNodesAsDontWanderEv", (void* self));
EXT(void, PathFind_TidyUpNodeSwitches,
    "_ZN9CPathFind30TidyUpNodeSwitchesAfterMissionEv", (void* self));
EXT(void, VehicleRecording_RemoveUnused,
    "_ZN17CVehicleRecording32RemoveAllRecordingsThatArentUsedEv", ());
EXT(void, PostEffects_ScriptResetForEffects,
    "_ZN12CPostEffects21ScriptResetForEffectsEv", ());
EXT(void, TimeCycle_StopExtraColour,
    "_ZN10CTimeCycle15StopExtraColourEb", (bool stop));
EXT(void, AudioEngine_ClearMissionAudio,
    "_ZN12CAudioEngine17ClearMissionAudioEh", (void* self, uint8 slot));
EXT(void, AudioEngine_Service, "_ZN12CAudioEngine7ServiceEv",
    (void* self));
EXT(void, Weather_ReleaseWeather, "_ZN8CWeather14ReleaseWeatherEv", ());
EXT(void, Streaming_SetMissionDoesntRequireSpecialChar,
    "_ZN10CStreaming34SetMissionDoesntRequireSpecialCharEi",
    (int32 index));
EXT(void, Markers3d_ForceRender, "_ZN10C3dMarkers11ForceRenderEh",
    (uint8 force));
EXT(void, PedGroupIntelligence_SetDefaultTaskAllocatorType,
    "_ZN21CPedGroupIntelligence27SetDefaultTaskAllocatorTypeEi",
    (void* self, int32 type));
EXT(void, PedGroupIntelligence_SetGroupDecisionMakerType,
    "_ZN21CPedGroupIntelligence25SetGroupDecisionMakerTypeEi",
    (void* self, int32 type));
EXT(void, PlayerPed_ForceGroupToAlwaysFollow,
    "_ZN10CPlayerPed24ForceGroupToAlwaysFollowEb",
    (void* self, bool force));
EXT(void, PlayerPed_ForceGroupToNeverFollow,
    "_ZN10CPlayerPed23ForceGroupToNeverFollowEb",
    (void* self, bool force));
EXT(void, PlayerPed_MakePlayerGroupReappear,
    "_ZN10CPlayerPed23MakePlayerGroupReappearEv", (void* self));
EXT(void, Ped_EnablePedSpeech, "_ZN4CPed15EnablePedSpeechEv",
    (void* self));
EXT(void, Ped_EnablePedSpeechForScriptSpeech,
    "_ZN4CPed30EnablePedSpeechForScriptSpeechEv", (void* self));
EXT(void*, TaskManager_FindTaskByType,
    "_ZNK12CTaskManager14FindTaskByTypeEii",
    (const void* self, int32 type, int32 priority));
EXT(void, TaskComplexUseMobilePhone_Stop,
    "_ZN26CTaskComplexUseMobilePhone4StopEP4CPed",
    (void* self, void* ped));
EXT(void, GameLogic_ClearSkip, "_ZN10CGameLogic9ClearSkipEb",
    (bool clear));
EXT(void*, FindPlayerPed, "_Z13FindPlayerPedi", (int32 player));
EXT(void, FireManager_ClearAllScriptFireFlags,
    "_ZN12CFireManager23ClearAllScriptFireFlagsEv", (void* self));
EXT(void, PlayerInfo_MakePlayerSafe, "_ZN11CPlayerInfo14MakePlayerSafeEbf",
    (void* self, bool safe, float radius));
EXT(void, Hud_SetHelpMessage, "_ZN4CHud14SetHelpMessageEPKcPtbbbj",
    (const char* text, uint16* text2, bool a, bool b, bool c,
     uint32 d));
EXT(void, FxSystem_Kill, "_ZN10FxSystem_c4KillEv", (void* self));
EXT(void, PedGroups_RemoveGroup, "_ZN10CPedGroups11RemoveGroupEi",
    (int32 index));
EXT(void, DecisionMaker_Unload,
    "_ZN29CDecisionMakerTypesFileLoader19UnloadDecisionMakerEi",
    (int32 index));
EXT(void, Sprite2d_Delete, "_ZN9CSprite2d6DeleteEv", (void* self));
EXT(int32, TxdStore_FindTxdSlot, "_ZN9CTxdStore11FindTxdSlotEPKc",
    (const char* name));
EXT(void, TxdStore_RemoveTxd, "_ZN9CTxdStore9RemoveTxdEi",
    (int32 slot));
EXT(void, TaskComplexSequence_Flush,
    "_ZN20CTaskComplexSequence5FlushEv", (void* self));
EXT(uint32, PedType_GetPedFlag, "_ZN8CPedType10GetPedFlagEi",
    (int32 type));
EXT(void, PedType_ClearPedTypeAsAcquaintance,
    "_ZN8CPedType26ClearPedTypeAsAcquaintanceEiij",
    (int32 a, int32 b, uint32 flag));
EXT(void, PedType_ClearPedTypeAcquaintances,
    "_ZN8CPedType25ClearPedTypeAcquaintancesEii", (int32 a, int32 b));

// ---- external variables (original mangled names) ----
EXTV(uint8, World_Players[], "_ZN6CWorld7PlayersE"); // CPlayerInfo[2]
EXTV(uint8, World_PlayerInFocus, "_ZN6CWorld13PlayerInFocusE");
EXTV(float, Population_PedDensityMultiplier,
     "_ZN11CPopulation20PedDensityMultiplierE");
EXTV(float, CarCtrl_CarDensityMultiplier,
     "_ZN8CCarCtrl20CarDensityMultiplierE");
EXTV(uint8, GangWars_bTrainingMission,
     "_ZN9CGangWars16bTrainingMissionE");
EXTV(uint8, GangWars_bGangWarsActive, "_ZN9CGangWars15bGangWarsActiveE");
EXTV(int32, Population_m_AllRandomPedsThisType,
     "_ZN11CPopulation23m_AllRandomPedsThisTypeE");
EXTV(uint8, GangWars_bCanTriggerGangWarWhenOnAMission,
     "_ZN9CGangWars32bCanTriggerGangWarWhenOnAMissionE");
EXTV(uint8, Population_m_bDontCreateRandomGangMembers,
     "_ZN11CPopulation30m_bDontCreateRandomGangMembersE");
EXTV(uint8, Population_m_bOnlyCreateRandomGangMembers,
     "_ZN11CPopulation30m_bOnlyCreateRandomGangMembersE");
EXTV(uint8, Population_m_bDontCreateRandomCops,
     "_ZN11CPopulation23m_bDontCreateRandomCopsE");
EXTV(uint8, Garages_NoResprays, "_ZN8CGarages10NoRespraysE");
EXTV(uint8, CullZones_bMilitaryZonesDisabled,
     "_ZN10CCullZones22bMilitaryZonesDisabledE");
EXTV(uint8, g_LoadMonitor[], "g_LoadMonitor");
EXTV(uint8, Object_bArea51SamSiteDisabled,
     "_ZN7CObject22bArea51SamSiteDisabledE");
EXTV(uint8, Object_bAircraftCarrierSamSiteDisabled,
     "_ZN7CObject31bAircraftCarrierSamSiteDisabledE");
EXTV(uint8, ThePaths[], "ThePaths");
EXTV(float, gCurDistForCam, "gCurDistForCam");
EXTV(uint8, gAllowScriptedFixedCameraCollision,
     "gAllowScriptedFixedCameraCollision");
EXTV(uint8, GameLogic_bScriptCoopGameGoingOn,
     "_ZN10CGameLogic22bScriptCoopGameGoingOnE");
EXTV(uint8, SpecialFX_bVideoCam, "_ZN10CSpecialFX9bVideoCamE");
EXTV(uint8, SpecialFX_bLiftCam, "_ZN10CSpecialFX8bLiftCamE");
EXTV(int32, Game_currArea, "_ZN5CGame8currAreaE");
EXTV(uint8, EntryExitManager_ms_bDisabled,
     "_ZN17CEntryExitManager12ms_bDisabledE");
EXTV(uint8, AudioEngine[], "AudioEngine");
EXTV(uint8, gFireManager[], "gFireManager");
EXTV(int16, Hud_m_ItemToFlash, "_ZN4CHud13m_ItemToFlashE");
EXTV(uint8, Streaming_ms_disableStreaming,
     "_ZN10CStreaming19ms_disableStreamingE");
EXTV(uint8, Hud_bScriptDontDisplayRadar,
     "_ZN4CHud23bScriptDontDisplayRadarE");
EXTV(uint8, Hud_bScriptDontDisplayVehicleName,
     "_ZN4CHud29bScriptDontDisplayVehicleNameE");
EXTV(uint8, Hud_bScriptDontDisplayAreaName,
     "_ZN4CHud26bScriptDontDisplayAreaNameE");
EXTV(uint8, Hud_bScriptForceDisplayWithCounters,
     "_ZN4CHud31bScriptForceDisplayWithCountersE");
EXTV(uint8, FrontEndMenuManager[], "FrontEndMenuManager");
EXTV(uint8, UserDisplay_OnscnTimer[], "_ZN12CUserDisplay10OnscnTimerE");
EXTV(uint8, PedGroups_ms_groups[], "_ZN10CPedGroups9ms_groupsE");
EXTV(const float, PedGroupMembership_ms_fPlayerGroupMaxSeparation,
     "_ZN19CPedGroupMembership28ms_fPlayerGroupMaxSeparationE");
EXTV(uint8, Vehicle_bDisableRemoteDetonation,
     "_ZN8CVehicle24bDisableRemoteDetonationE");
EXTV(uint8, Vehicle_bDisableRemoteDetonationOnContact,
     "_ZN8CVehicle33bDisableRemoteDetonationOnContactE");
EXTV(uint8, Vehicle_ms_forceVehicleLightsOff,
     "_ZN8CVehicle24ms_forceVehicleLightsOffE");
EXTV(uint8, GameLogic_GameState, "_ZN10CGameLogic9GameStateE");
EXTV(uint8, Stats_bShowUpdateStats, "_ZN6CStats16bShowUpdateStatsE");
EXTV(float, EventGunShot_ms_fGunShotSenseRangeForRiot2,
     "_ZN13CEventGunShot29ms_fGunShotSenseRangeForRiot2E");
EXTV(uint8, TaskSequences_ms_taskSequence[],
     "_ZN14CTaskSequences15ms_taskSequenceE");
EXTV(uint8, TaskSequences_ms_bIsOpened[],
     "_ZN14CTaskSequences12ms_bIsOpenedE");
EXTV(uint8, Scripted2dEffects_ms_activated[],
     "_ZN18CScripted2dEffects12ms_activatedE");
EXTV(void*, TxdStore_ms_pTxdPool, "_ZN9CTxdStore11ms_pTxdPoolE");

namespace {

// Raw field access by byte offset.
template <typename T>
T& At(const void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(
        reinterpret_cast<std::uintptr_t>(base) + offset);
}

// Pool strides (sizeof of the storage type, Pools.h TERAMATI):
// vehicle CPlane, ped CCopPed, object CCutsceneObject.
constexpr int32 kVehicleStride = 0xC68;
constexpr int32 kPedStride = 0x9C8;
constexpr int32 kObjectStride = 0x220;

// Inlined CPools::GetVehicle/GetPed/GetObject (TERAMATI at every
// call site here): negative ref or flag mismatch -> nullptr, no
// bounds check. Pool layout: storage +0x00, flags +0x08.
void* PoolEntity(const void* pool, int32 ref, int32 stride) {
    if (ref < 0)
        return nullptr;
    const int32 index = ref >> 8;
    if (At<uint8*>(pool, 0x8)[index] != static_cast<uint8>(ref))
        return nullptr;
    return At<char*>(pool, 0x0) +
           static_cast<std::size_t>(index) * stride;
}

void* EntityForType(uint8 type, int32 id) {
    switch (type) {
    case 1:
        return PoolEntity(CPools::ms_pVehiclePool, id, kVehicleStride);
    case 2:
        return PoolEntity(CPools::ms_pPedPool, id, kPedStride);
    case 3:
        return PoolEntity(CPools::ms_pObjectPool, id, kObjectStride);
    default:
        return nullptr;
    }
}

// Clear bIsStaticWaitingForCollision (bit 18 of the 64-bit flag
// word at +0x28, Entity.h CFlags) and, when it was set and the
// entity is not bIsStatic (bit 2), put it back on the moving
// list. Returns whether bit 18 had been set.
bool ClearWaitingForCollision(void* entity) {
    uint64& flags = At<uint64>(entity, 0x28);
    const uint64 old = flags;
    if (!(old & 0x40000ULL))
        return false;
    flags = old & ~0x40000ULL;
    if (!(old & 0x4ULL))
        Physical_AddToMovingList(entity);
    return true;
}

} // namespace

CMissionCleanup::CMissionCleanup() { Init(); } // 0x3EF7AC

void CMissionCleanup::Init() { // 0x3EF7D0
    Count = 0;
    for (auto& entry : cleanup_entities) {
        entry.Type = 0;
        entry.Id = 0;
    }
}

cleanup_entity_struct* CMissionCleanup::FindFree() { // 0x3EF7F4
    for (uint16 i = 0; i < 75; ++i) {
        if (cleanup_entities[i].Type == 0)
            return &cleanup_entities[i];
    }
    return nullptr;
}

void CMissionCleanup::AddEntityToList(int32 id, uint8 type) { // 0x3EFAAC
    cleanup_entity_struct* entry = FindFree();
    if (entry) {
        entry->Id = id;
        entry->Type = type;
        ++Count;
    }
}

void CMissionCleanup::RemoveEntityFromList(int32 id,
                                           uint8 type) { // 0x3EFAF0
    for (uint16 i = 0; i < 75; ++i) {
        cleanup_entity_struct& entry = cleanup_entities[i];
        if (entry.Type != type || entry.Id != id)
            continue;
        if (void* entity = EntityForType(type, id))
            ClearWaitingForCollision(entity);
        entry.Id = 0;
        entry.Type = 0;
        --Count;
    }
}

void CMissionCleanup::CheckIfCollisionHasLoadedForMissionObjects() {
    // 0x3EF81C
    for (uint16 i = 0; i < 75; ++i) {
        const uint8 type = cleanup_entities[i].Type;
        void* raw = EntityForType(type, cleanup_entities[i].Id);
        if (!raw)
            continue;
        // bIsStaticWaitingForCollision, byte +0x2A bit 2.
        if (!(At<uint8>(raw, 0x2A) & 0x4))
            continue;
        CEntity* entity = static_cast<CEntity*>(raw);
        // Position and area code are re-read for the second test
        // (TERAMATI); position is m_pMat translation (+0x30)
        // when a matrix is allocated, else m_transform.
        const CVector* pos =
            entity->m_pMat
                ? &At<CVector>(entity->m_pMat, 0x30)
                : &entity->m_transform.m_translate;
        if (!ColStore_HasCollisionLoaded(*pos, entity->m_areaCode))
            continue;
        pos = entity->m_pMat
                  ? &At<CVector>(entity->m_pMat, 0x30)
                  : &entity->m_transform.m_translate;
        if (!IplStore_HaveIplsLoaded(*pos, entity->m_areaCode))
            continue;
        // Unconditional here (bit 18 was tested above): even if
        // a callback cleared it meanwhile, AddToMovingList
        // still runs for non-static entities (TERAMATI).
        uint64& flags = At<uint64>(raw, 0x28);
        const uint64 old = flags;
        flags = old & ~0x40000ULL;
        if (!(old & 0x4ULL))
            Physical_AddToMovingList(raw);
        if (type == 1) {
            // m_baseVehicleType +0x734 (Vehicle.h): 0 and 11 are
            // automobiles, 9 is a bike; anything else is left.
            const int32 baseType = At<int32>(raw, 0x734);
            if (baseType == 11 || baseType == 0)
                Automobile_PlaceOnRoadProperly(raw);
            else if (baseType == 9)
                Bike_PlaceOnRoadProperly(raw);
        }
    }
}

void CMissionCleanup::DoFadeScrewUpCheck() { // 0x3F08D8
    if (!CTheScripts::bScriptHasFadedOut)
        return;
    CTheScripts::bScriptHasFadedOut = 0;
    // Players[0].PlayerState +0x118 (PlayerInfo.h): states 1
    // and 2 skip the fade; 0 and >=3 fade back in.
    const uint8 playerState = At<uint8>(World_Players, 0x118);
    if (static_cast<uint32>(playerState - 1) < 2)
        return;
    TheCamera.Fade(0.5f, 1);
    // DisablePlayerControls bit 5 cleared (Pad.h +0x110).
    CPad::GetPad(0)->DisablePlayerControls &= 0xFFDF;
}

void CMissionCleanup::Process() { // 0x3EFC7C
    DoFadeScrewUpCheck(); // inlined in the original

    Train_DisableRandomTrains(false);
    Train_ReleaseMissionTrains();
    Plane_SwitchAmbientPlanes(true);
    Population_PedDensityMultiplier = 1.0f;
    const uint8 trainingMission = GangWars_bTrainingMission;
    CarCtrl_CarDensityMultiplier = 1.0f;
    if (trainingMission) {
        GangWars_bTrainingMission = 0;
        TheZones_FillZonesWithGangColours(GangWars_bGangWarsActive == 0);
    }
    Population_m_AllRandomPedsThisType = -1;
    GangWars_bCanTriggerGangWarWhenOnAMission = 0;
    GangWars_ClearSpecificZones();
    Population_m_bDontCreateRandomGangMembers = 0;
    Population_m_bOnlyCreateRandomGangMembers = 0;
    Population_m_bDontCreateRandomCops = 0;
    Garages_NoResprays = 0;
    Garages_AllRespraysCloseOrOpen(true);
    CullZones_bMilitaryZonesDisabled = 0;
    // CWanted::m_fMultiplier +0x14 (Wanted.h).
    At<float>(FindPlayerWanted(-1), 0x14) = 1.0f;
    Pickups_RemoveMissionPickUps();
    RoadBlocks_ClearScriptRoadBlocks();
    Streaming_DisableCopBikes(false);
    g_LoadMonitor[0x1C] = 1;
    Object_bArea51SamSiteDisabled = 0;
    Object_bAircraftCarrierSamSiteDisabled = 1;
    PathFind_ReleaseRequestedNodes(ThePaths);
    PathFind_UnMarkAllRoadNodes(ThePaths);
    PathFind_TidyUpNodeSwitches(ThePaths);
    VehicleRecording_RemoveUnused();
    TheCamera.SetWideScreenOff();
    TheCamera.m_bDisableFirstPersonInCar = false;
    TheCamera.m_ModeForTwoPlayersSeparateCars = 50;
    TheCamera.m_ModeForTwoPlayersSameCarShootingAllowed = 49;
    TheCamera.m_ModeForTwoPlayersSameCarShootingNotAllowed = 3;
    TheCamera.m_ModeForTwoPlayersNotBothInCar = 48;
    TheCamera.m_bForceCinemaCam = false;
    TheCamera.InitialiseScriptableComponents();
    TheCamera.ResetDuckingSystem(nullptr);
    gCurDistForCam = 1.0f;
    gAllowScriptedFixedCameraCollision = 0;
    GameLogic_bScriptCoopGameGoingOn = 0;
    CTheScripts::bDrawCrossHair = 0;
    SpecialFX_bVideoCam = 0;
    SpecialFX_bLiftCam = 0;
    PostEffects_ScriptResetForEffects();
    const int32 currArea = Game_currArea;
    EntryExitManager_ms_bDisabled = 0;
    if (currArea == 0)
        TimeCycle_StopExtraColour(false);
    for (uint8 slot = 0; slot < 4; ++slot)
        AudioEngine_ClearMissionAudio(AudioEngine, slot);
    AudioEngine_Service(AudioEngine);
    Weather_ReleaseWeather();
    // CFireManager::m_nMaxGenerationsAllowed +0xD20 (FireManager.h).
    At<int32>(gFireManager, 0xD20) = 99999;
    for (int32 i = 0; i < 10; ++i)
        Streaming_SetMissionDoesntRequireSpecialChar(i);
    CTheScripts::ClearAllSuppressedCarModels();
    CTheScripts::ForceRandomCarModel = -1;
    Hud_m_ItemToFlash = -1;
    Streaming_ms_disableStreaming = 0;
    Hud_bScriptDontDisplayRadar = 0;
    Hud_bScriptDontDisplayVehicleName = 0;
    Hud_bScriptDontDisplayAreaName = 0;
    Hud_bScriptForceDisplayWithCounters = 0;
    // CMenuManager::bPauseWhenInWidescreen +0x21 (MenuManager.h).
    FrontEndMenuManager[0x21] = 0;
    CTheScripts::RadarZoomValue = 0;
    CTheScripts::RadarShowBlipOnAllLevels = 0;
    CTheScripts::HideAllFrontEndMapBlips = 0;
    Markers3d_ForceRender(0);
    CTheScripts::bDisplayHud = 1;
    CTheScripts::fCameraHeadingWhenPlayerIsAttached = 0.0f;
    CTheScripts::fCameraHeadingStepWhenPlayerIsAttached = 0.0f;
    CTheScripts::bEnableCraneRaise = 1;
    CTheScripts::bEnableCraneLower = 1;
    CTheScripts::bEnableCraneRelease = 1;
    UserDisplay_OnscnTimer[0x151] = 0;
    CTheScripts::bUseMessageFormatting = 0;
    CTheScripts::MessageCentre = 0;
    CTheScripts::MessageWidth = 0;
    CTheScripts::bDrawOddJobTitleBeforeFade = 1;
    CTheScripts::bDrawSubtitlesBeforeFade = 1;

    // Player group reset. Players[0].pPed +0x00, CPed
    // m_pPlayerData +0x540, CPlayerPedData m_PlayerGroup +0x4C
    // (Ped.h/PlayerInfo.h); CPedGroup stride 0x4A0, its
    // intelligence at +0x60, separation float at +0x58.
    void* playerData =
        At<void*>(At<void*>(World_Players, 0x0), 0x540);
    uint8* group = PedGroups_ms_groups +
                   static_cast<std::size_t>(At<int32>(playerData, 0x4C)) *
                       0x4A0;
    PedGroupIntelligence_SetDefaultTaskAllocatorType(group + 0x60, 1);
    PedGroupIntelligence_SetGroupDecisionMakerType(group + 0x60, -1);
    At<float>(group, 0x58) =
        PedGroupMembership_ms_fPlayerGroupMaxSeparation;
    playerData = At<void*>(At<void*>(World_Players, 0x0), 0x540);
    // CPlayerPedData flag word +0x48: clear m_GroupStuffDisabled
    // (bit 8); only the low 16 bits are read/written.
    At<uint16>(playerData, 0x48) &= 0xFEFF;
    PlayerPed_ForceGroupToAlwaysFollow(At<void*>(World_Players, 0x0),
                                       false);
    PlayerPed_ForceGroupToNeverFollow(At<void*>(World_Players, 0x0),
                                      false);
    PlayerPed_MakePlayerGroupReappear(At<void*>(World_Players, 0x0));
    void* ped = At<void*>(World_Players, 0x0);
    // m_nScriptLimitToGangSize +0x57 in CPlayerPedData.
    At<uint8>(At<void*>(ped, 0x540), 0x57) = 99;
    At<float>(ped, 0x908) = 1.0f; // CPed::FireDamageMultiplier
    // Unaligned uint16 store at Players[0]+0x5D: embedded
    // CPlayerPedData m_bFadeDrunkenness (+0x55) = 1 and
    // m_nDrugLevel (+0x56) = 0 in one store (TERAMATI).
    const uint16 fadeDrunkenness = 1;
    std::memcpy(World_Players + 0x5D, &fadeDrunkenness, 2);
    Ped_EnablePedSpeech(ped);
    Ped_EnablePedSpeechForScriptSpeech(At<void*>(World_Players, 0x0));
    CPad::GetPad(0)->SetDrunkInputDelay(0);
    // GetPad(0) is re-called before every store (TERAMATI).
    CPad::GetPad(0)->bApplyBrakes = 0;
    CPad::GetPad(0)->bDisablePlayerEnterCar = 0;
    CPad::GetPad(0)->bDisablePlayerDuck = 0;
    CPad::GetPad(0)->bDisablePlayerFireWeapon = 0;
    CPad::GetPad(0)->bDisablePlayerFireWeaponWithL1 = 0;
    CPad::GetPad(0)->bDisablePlayerCycleWeapon = 0;
    CPad::GetPad(0)->bDisablePlayerJump = 0;
    CPad::GetPad(0)->bDisablePlayerDisplayVitalStats = 0;
    ped = At<void*>(World_Players, 0x0);
    At<uint8>(World_Players, 0x18F) = 1; // CPlayerInfo::bCanDoDriveBy
    // CPed::m_pPedIntelligence +0x538, task manager at +0x08;
    // task type 1600 is the mobile-phone task (INFERENSI name,
    // the vtable slot +0x28 type query is TERAMATI).
    void* task = TaskManager_FindTaskByType(
        At<uint8*>(ped, 0x538) + 0x8, 3, 1600);
    if (task) {
        using GetTaskType = int32 (*)(void*);
        const auto getTaskType =
            reinterpret_cast<GetTaskType>(At<void**>(task, 0x0)[5]);
        if (getTaskType(task) == 1600)
            TaskComplexUseMobilePhone_Stop(
                task, At<void*>(World_Players, 0x0));
    }
    Vehicle_bDisableRemoteDetonation = 0;
    Vehicle_bDisableRemoteDetonationOnContact = 0;
    GameLogic_ClearSkip(true);
    // GameState 1 and 2 skip; CPed::m_nPedState +0x54C values
    // 55 and 54 also skip (FindPlayerPed re-called, TERAMATI).
    if (static_cast<uint32>(GameLogic_GameState - 1) >= 2 &&
        At<int32>(FindPlayerPed(-1), 0x54C) != 55 &&
        At<int32>(FindPlayerPed(-1), 0x54C) != 54)
        CRestart::ClearRespawnPointForDurationOfMission();
    CTheScripts::RiotIntensity = 0;
    FireManager_ClearAllScriptFireFlags(gFireManager);
    CTheScripts::StoreVehicleIndex = -1;
    CTheScripts::StoreVehicleWasRandom = 1;
    // CUpsideDownCarCheck storage (48 bytes): 6 slots of
    // {int32 -1, int32 0} (TERAMATI pattern).
    for (int32 i = 0; i < 6; ++i)
        At<uint64>(CTheScripts::UpsideDownCars, i * 8) = 0xFFFFFFFFULL;
    // CStuckCarCheck storage (576 bytes): 16 entries of 0x24,
    // {int32 -1, float -5000 x3, int32 -1, 14 zero bytes}; the
    // last 2 bytes of each entry are NOT written (TERAMATI).
    for (int32 i = 0; i < 16; ++i) {
        uint8* stuck = CTheScripts::StuckCars + i * 0x24;
        At<int32>(stuck, 0x0) = -1;
        At<float>(stuck, 0x4) = -5000.0f;
        At<float>(stuck, 0x8) = -5000.0f;
        At<float>(stuck, 0xC) = -5000.0f;
        At<int32>(stuck, 0x10) = -1;
        std::memset(stuck + 0x14, 0, 0xE);
    }
    Stats_bShowUpdateStats = 1;
    EventGunShot_ms_fGunShotSenseRangeForRiot2 = -1.0f;
    Vehicle_ms_forceVehicleLightsOff = 0;
    if (!CTheScripts::bMiniGameInProgress) {
        // Players[PlayerInFocus].pRemoteVehicle +0xE0.
        if (!At<void*>(World_Players +
                           static_cast<std::size_t>(World_PlayerInFocus) *
                               0x1D8,
                       0xE0))
            TheCamera.Restore();
        // CWanted flag byte +0x1E (Wanted.h): clear
        // m_PoliceBackOff (bit 0), then m_EverybodyBackOff
        // (bit 2), re-walking ped -> playerData -> wanted.
        void* wanted = At<void*>(
            At<void*>(At<void*>(World_Players, 0x0), 0x540), 0x0);
        At<uint8>(wanted, 0x1E) &= 0xFE;
        wanted = At<void*>(
            At<void*>(At<void*>(World_Players, 0x0), 0x540), 0x0);
        At<uint8>(wanted, 0x1E) &= 0xFB;
        PlayerInfo_MakePlayerSafe(World_Players, false, 10000.0f);
        Hud_SetHelpMessage(nullptr, nullptr, true, false, false, 0);
    }

    for (uint16 i = 0; i < 75; ++i) {
        cleanup_entity_struct& entry = cleanup_entities[i];
        const bool remove = entry.Type != 0;
        switch (entry.Type) {
        case 1:
            if (void* vehicle = PoolEntity(CPools::ms_pVehiclePool,
                                           entry.Id, kVehicleStride))
                CTheScripts::CleanUpThisVehicle(
                    static_cast<CVehicle*>(vehicle));
            break;
        case 2:
            if (void* pedEntry =
                    PoolEntity(CPools::ms_pPedPool, entry.Id, kPedStride))
                CTheScripts::CleanUpThisPed(
                    static_cast<CPed*>(pedEntry));
            break;
        case 3:
            if (void* object = PoolEntity(CPools::ms_pObjectPool,
                                          entry.Id, kObjectStride))
                CTheScripts::CleanUpThisObject(
                    static_cast<CObject*>(object));
            break;
        case 4: {
            const int32 index =
                CTheScripts::GetActualScriptThingIndex(entry.Id, 1);
            if (index >= 0) {
                FxSystem_c* fx =
                    CTheScripts::ScriptEffectSystemArray[index].fx;
                if (fx) {
                    FxSystem_Kill(fx);
                    CTheScripts::RemoveScriptEffectSystem(entry.Id);
                }
            }
            break;
        }
        case 5: {
            const int32 index =
                CTheScripts::GetActualScriptThingIndex(entry.Id, 8);
            if (index >= 0)
                PedGroups_RemoveGroup(index);
            break;
        }
        case 7: {
            const int32 index =
                CTheScripts::GetActualScriptThingIndex(entry.Id, 6);
            if (index >= 0)
                Scripted2dEffects_ms_activated[index] = 0;
            break;
        }
        case 8: {
            const int32 index =
                CTheScripts::GetActualScriptThingIndex(entry.Id, 4);
            if (index >= 0) {
                // CTaskComplexSequence stride 0x70; byte +0x68,
                // int32 +0x6C (field names BELUM TERBUKTI).
                uint8* sequence = TaskSequences_ms_taskSequence +
                                  static_cast<std::size_t>(index) * 0x70;
                if (At<int32>(sequence, 0x6C) != 0) {
                    At<uint8>(sequence, 0x68) = 1;
                } else {
                    At<uint8>(sequence, 0x68) = 0;
                    TaskComplexSequence_Flush(sequence);
                }
                TaskSequences_ms_bIsOpened[index] = 0;
                CTheScripts::ScriptSequenceTaskArray[index].used = 0;
            }
            break;
        }
        case 9: {
            const int32 index =
                CTheScripts::GetActualScriptThingIndex(entry.Id, 7);
            if (index >= 0)
                DecisionMaker_Unload(index);
            break;
        }
        case 11: {
            const int32 index =
                CTheScripts::GetActualScriptThingIndex(entry.Id, 2);
            if (index >= 0)
                CTheScripts::RemoveScriptSearchLight(entry.Id);
            break;
        }
        case 12: {
            const int32 index =
                CTheScripts::GetActualScriptThingIndex(entry.Id, 3);
            if (index >= 0)
                CTheScripts::RemoveScriptCheckpoint(entry.Id);
            break;
        }
        case 13: {
            // 128 CSprite2d of 8 bytes in ScriptSprites.
            for (int32 offset = 0; offset < 0x400; offset += 8)
                Sprite2d_Delete(CTheScripts::ScriptSprites + offset);
            const int32 slot = TxdStore_FindTxdSlot("script");
            // Only -1 is rejected; other negatives index the
            // pool storage unchecked (TERAMATI quirk).
            if (slot != -1) {
                void* storage = At<void*>(TxdStore_ms_pTxdPool, 0x0);
                if (At<void*>(storage,
                              static_cast<std::size_t>(
                                  static_cast<int64>(slot) * 0x40)))
                    TxdStore_RemoveTxd(slot);
            }
            break;
        }
        default:
            break;
        }
        if (remove)
            RemoveEntityFromList(entry.Id, entry.Type);
    }

    // Ped-type acquaintances: GetPedFlag is re-called for every
    // (a, b, c) triple (TERAMATI).
    for (int32 a = 0; a < 24; ++a)
        for (int32 b = 24; b < 32; ++b)
            for (int32 c = 0; c < 5; ++c)
                PedType_ClearPedTypeAsAcquaintance(
                    c, a, PedType_GetPedFlag(b));
    for (int32 b = 24; b < 32; ++b)
        for (int32 c = 0; c < 5; ++c)
            PedType_ClearPedTypeAcquaintances(c, b);
}
