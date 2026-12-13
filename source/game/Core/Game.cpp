#include "Game.h"

#include <cstring>
#include <new>

// CGame — reimplemented from the arm64 disassembly of the locked
// target build (SHA-256 12527bfd...), Core/Game.cpp at
// 0x4D592C..0x4D6CE4 and Core/Init_overlay.cpp at
// 0x55B668..0x55F898. Status: reversed, NOT yet verified on
// device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// This is an orchestrator class: almost every body is a fixed
// call sequence into other subsystems. External functions are
// declared minimally below with their original mangled names
// (same practice as GenericGameStorage.cpp); data globals are
// reached through asm-labelled aliases with the original mangled
// names and the original addresses in comments. Including this
// TU next to the real headers for those classes will need dedupe
// by the coordinator.
//
// Quirks preserved (TERAMATI):
//  - ReloadIPLs and GenerateTempPedAtStartOfNetworkGame are bare
//    `ret`.
//  - TidyUpMemory(bool, bool), DrasticTidyUpMemory(bool) and
//    Init2/Init3(const char*) never read their arguments.
//  - Shutdown calls CCarFXRenderer::Shutdown twice;
//    ReInitGameObjectVariables calls CCamera::Init twice.
//  - InitialiseCoreDataAfterRW returns the INVERSE of
//    IKChainManager_c::Init's result on the success path, and
//    skips CAudioEngine::Initialise entirely when
//    NeedsAmazonDownload() is true.
//  - InitialiseWhenRestarting constructs a white CRGBA on the
//    stack and never uses it.
//  - Process: CPopulation::Update(true) runs twice when the
//    streaming time is <= 3ms and MobileSettings::settings[4]
//    >= 2; car density is forced by settings[44] transitions
//    (eOldMode starts at -1) and then overridden to 0.75 while
//    script "cprace" is active and 1.0 while "heist4" is active.
//  - DrasticTidyUpMemory is guarded by a static bInside flag;
//    a re-entrant call does nothing at all.
//  - ProcessTidyUpMemory scans at most 1000 pool entries per
//    round and calls TidyUpModelInfo2 at most 10 times per pool;
//    the entry computed on the 1001st scan step is discarded but
//    the saved index has already advanced past it.
//  - Init1 inlines CAnimManager::Initialise (already reversed);
//    the call below is the same observable behaviour.
//    InitialiseCoreDataAfterRW inlines CPedStats::Initialise
//    (not yet reversed); its raw writes are reproduced here.
//  - The free helpers MoveMem / MoveColModelMemory /
//    MoveGeometryMemory / TidyUpModelInfo2 sit between the CGame
//    functions in the original TU (0x4D673C..0x4D6AF4) but are
//    not CGame ledger symbols; TidyUpModelInfo2 is external here.

namespace game_ext {

#define EXTV(type, name, sym) extern type name asm(sym)
#define EXT(ret, name, args, sym) ret name args asm(sym)

struct Vec3 {
    float x, y, z;
};

// External globals (original addresses in comments).
EXTV(char, TheCamera[], "TheCamera");              // 0xBBA8D0
EXTV(char, ThePaths[], "ThePaths");                // 0x9869C0
EXTV(char, TheText[], "TheText");                  // 0xCA0888
EXTV(char, FrontEndMenuManager[], "FrontEndMenuManager");  // 0xC1DE40
EXTV(char, AudioEngine[], "AudioEngine");          // 0xBB65F8
EXTV(char, gMobileMenu[], "gMobileMenu");          // 0x8BE780, byte +0x6D
EXTV(char, Scene[], "Scene");  // 0xC9B370, +0 world, +8 camera
EXTV(char, RsGlobal[], "RsGlobal");  // 0xC9B320, int32 +8/+0xC
EXTV(char, Players[], "_ZN6CWorld7PlayersE");      // 0xBDC738, stride 0x1D8
EXTV(uint8, PlayerInFocus, "_ZN6CWorld13PlayerInFocusE");  // 0xBDCAE8
EXTV(uint8, bDoingCarCollisions,
     "_ZN6CWorld19bDoingCarCollisionsE");          // 0xBDCAE9
EXTV(char, g_breakMan[], "g_breakMan");            // 0xC31CF0
EXTV(char, g_interiorMan[], "g_interiorMan");      // 0xC2C588
EXTV(char, g_procObjMan[], "g_procObjMan");        // 0xC36618
EXTV(char, g_waterCreatureMan[], "g_waterCreatureMan");  // 0xCB4540
EXTV(char, g_fx[], "g_fx");                        // 0xA062A8
EXTV(char, g_boneNodeMan[], "g_boneNodeMan");      // 0xC92328
EXTV(char, g_ikChainMan[], "g_ikChainMan");        // 0xC98340
EXTV(char, g_realTimeShadowMan[], "g_realTimeShadowMan");  // 0xCEB040
EXTV(char, gFireManager[], "gFireManager");        // 0xBC12D8
EXTV(char, g_LoadMonitor[], "g_LoadMonitor");      // 0xBC24B0
EXTV(char, g_InterestingEvents[], "g_InterestingEvents");  // 0xC8C180
EXTV(char, g_surfaceInfos[], "g_surfaceInfos");    // 0xBD6B6C
EXTV(char, mod_HandlingManager[], "mod_HandlingManager");  // 0xCA6844
EXTV(int32, skipFirstMissionSave, "skipFirstMissionSave");  // 0xC88620
EXTV(int32, gameTxdSlot, "gameTxdSlot");           // 0xBC2450
EXTV(uint8, gbLARiots, "gbLARiots");               // 0xBC24A8
EXTV(uint8, gbLARiots_NoPoliceCars, "gbLARiots_NoPoliceCars");  // 0xBC24A9
EXTV(uint8, bLoadingScene, "bLoadingScene");       // 0x972DE0
// 0x89AA18: +4 int32 count, +8 TextureDatabaseRuntime** array
// (layout TERAMATI; field names BELUM TERBUKTI).
EXTV(char, texDbLoaded[], "_ZN22TextureDatabaseRuntime6loadedE");
EXTV(int32, mobileSettings[], "_ZN14MobileSettings8settingsE");  // 0x8BEB38
EXTV(uint8, ms_bFailed, "_ZN19CGenericGameStorage10ms_bFailedE");  // 0xC9AE20
EXTV(uint8, loadingScreenActive, "_ZN14CLoadingScreen9m_bActiveE");  // 0xC20ED8
EXTV(uint8, ZonesVisited[], "_ZN9CTheZones12ZonesVisitedE");  // 0xC1BF92
EXTV(uint8, ms_forceVehicleLightsOff,
     "_ZN8CVehicle24ms_forceVehicleLightsOffE");   // 0xCB3238
EXTV(char, m_ListOfProcessedBuildings[],
     "_ZN6CCover26m_ListOfProcessedBuildingsE");   // 0xC9C338
EXTV(char, m_sStrikeColData[],
     "_ZN16CTaskSimpleFight16m_sStrikeColDataE");  // 0xC9CAE0
EXTV(char, m_sStrikeColModel[],
     "_ZN16CTaskSimpleFight17m_sStrikeColModelE");  // 0xC9CAA8
EXTV(char, pedAttractorTasks[], "_ZN13CPedAttractor8ms_tasksE");  // 0xC89BD0
EXTV(int32, m_sDeadPedWalkingTimer,
     "_ZN13CEventScanner22m_sDeadPedWalkingTimerE");  // 0xC8C350
EXTV(uint8, ms_cutsceneProcessing,
     "_ZN12CCutsceneMgr21ms_cutsceneProcessingE");  // 0xBA8926
EXTV(uint8, ms_cutsceneRunning, "_ZN12CCutsceneMgr10ms_runningE");  // 0xBA8925
EXTV(uint8, m_CodePause, "_ZN6CTimer11m_CodePauseE");    // 0xBDC595
EXTV(uint8, m_UserPause, "_ZN6CTimer11m_UserPauseE");    // 0xBDC594
EXTV(uint8, bSkipProcessThisFrame,
     "_ZN6CTimer21bSkipProcessThisFrameE");        // 0xBDC597
EXTV(float, ms_fTimeStep, "_ZN6CTimer12ms_fTimeStepE");  // 0xBDC580
EXTV(int32, windModifiersNumber, "_ZN14CWindModifiers6NumberE");  // 0xD217F8
EXTV(float, CarDensityMultiplier,
     "_ZN8CCarCtrl20CarDensityMultiplierE");       // 0x85EBF4
EXTV(void*, pActiveScripts, "_ZN11CTheScripts14pActiveScriptsE");  // 0x9A2028
EXTV(void*, ms_pBuildingPool, "_ZN6CPools16ms_pBuildingPoolE");  // 0xBC3BC8
EXTV(void*, ms_pDummyPool, "_ZN6CPools13ms_pDummyPoolE");        // 0xBC3BD8
EXTV(char, ms_aAnimations[], "_ZN12CAnimManager14ms_aAnimationsE");  // 0xB8EB80, stride 0x28
EXTV(void*, ms_apPedStats, "_ZN9CPedStats13ms_apPedStatsE");     // 0xC8DCE0
EXTV(uint8, bCreditsGoing, "_ZN8CCredits13bCreditsGoingE");      // 0xCC7E84
EXTV(float, ms_fLODDistance, "_ZN5CDraw15ms_fLODDistanceE");     // 0xCC7EFC

EXT(void, BoneNodeManager_c_Exit, (void*), "_ZN17BoneNodeManager_c4ExitEv");
EXT(bool, BoneNodeManager_c_Init, (void*), "_ZN17BoneNodeManager_c4InitEv");
EXT(void, BoneNodeManager_c_Reset, (void*), "_ZN17BoneNodeManager_c5ResetEv");
EXT(void, BreakManager_c_Exit, (void*), "_ZN14BreakManager_c4ExitEv");
EXT(bool, BreakManager_c_Init, (void*), "_ZN14BreakManager_c4InitEv");
EXT(void, BreakManager_c_ResetAll, (void*), "_ZN14BreakManager_c8ResetAllEv");
EXT(void, BreakManager_c_Update, (void*, float), "_ZN14BreakManager_c6UpdateEf");
EXT(void, CAnimBlendHierarchy_MoveMemory, (void*), "_ZN19CAnimBlendHierarchy10MoveMemoryEv");
EXT(void, CAnimManager_Initialise, (), "_ZN12CAnimManager10InitialiseEv");
EXT(void, CAnimManager_LoadAnimFiles, (), "_ZN12CAnimManager13LoadAnimFilesEv");
EXT(void, CAnimManager_ReadAnimAssociationDefinitions, (), "_ZN12CAnimManager30ReadAnimAssociationDefinitionsEv");
EXT(void, CAnimManager_RegisterAnimBlock, (const char*), "_ZN12CAnimManager17RegisterAnimBlockEPKc");
EXT(void, CAnimManager_Shutdown, (), "_ZN12CAnimManager8ShutdownEv");
EXT(bool, CAudioEngine_Initialise, (void*), "_ZN12CAudioEngine10InitialiseEv");
EXT(void, CAudioEngine_ResetSoundEffects, (void*), "_ZN12CAudioEngine17ResetSoundEffectsEv");
EXT(void, CAudioEngine_ResetStatistics, (void*), "_ZN12CAudioEngine15ResetStatisticsEv");
EXT(void, CAudioEngine_Restart, (void*), "_ZN12CAudioEngine7RestartEv");
EXT(void, CAudioZones_Init, (), "_ZN11CAudioZones4InitEv");
EXT(void, CAudioZones_Update, (bool, Vec3), "_ZN11CAudioZones6UpdateEb7CVector");
EXT(void, CBirds_Init, (), "_ZN6CBirds4InitEv");
EXT(void, CBirds_Shutdown, (), "_ZN6CBirds8ShutdownEv");
EXT(void, CBirds_Update, (), "_ZN6CBirds6UpdateEv");
EXT(void, CBridge_Init, (), "_ZN7CBridge4InitEv");
EXT(void, CBridge_Update, (), "_ZN7CBridge6UpdateEv");
EXT(void, CCamera_Init, (void*), "_ZN7CCamera4InitEv");
EXT(void, CCamera_Process, (void*), "_ZN7CCamera7ProcessEv");
EXT(void, CCamera_SetFadeColour, (void*, uint8, uint8, uint8), "_ZN7CCamera13SetFadeColourEhhh");
EXT(void, CCamera_SetRwCamera, (void*, void*), "_ZN7CCamera11SetRwCameraEP8RwCamera");
EXT(void, CCarCtrl_GenerateRandomCars, (), "_ZN8CCarCtrl18GenerateRandomCarsEv");
EXT(void, CCarCtrl_Init, (), "_ZN8CCarCtrl4InitEv");
EXT(void, CCarCtrl_PruneVehiclesOfInterest, (), "_ZN8CCarCtrl23PruneVehiclesOfInterestEv");
EXT(void, CCarCtrl_ReInit, (), "_ZN8CCarCtrl6ReInitEv");
EXT(void, CCarCtrl_RemoveCarsIfThePoolGetsFull, (), "_ZN8CCarCtrl27RemoveCarsIfThePoolGetsFullEv");
EXT(void, CCarCtrl_RemoveDistantCars, (), "_ZN8CCarCtrl17RemoveDistantCarsEv");
EXT(bool, CCarFXRenderer_Initialise, (), "_ZN14CCarFXRenderer10InitialiseEv");
EXT(void, CCarFXRenderer_Shutdown, (), "_ZN14CCarFXRenderer8ShutdownEv");
EXT(void, CCheat_DoCheats, (), "_ZN6CCheat8DoCheatsEv");
EXT(void, CCheat_ProcessAllCheats, (), "_ZN6CCheat16ProcessAllCheatsEv");
EXT(void, CCheat_ResetCheats, (), "_ZN6CCheat11ResetCheatsEv");
EXT(void, CClock_Initialise, (uint32), "_ZN6CClock10InitialiseEj");
EXT(void, CClock_Update, (), "_ZN6CClock6UpdateEv");
EXT(void, CClothes_Init, (), "_ZN8CClothes4InitEv");
EXT(void, CClouds_Init, (), "_ZN7CClouds4InitEv");
EXT(void, CClouds_Shutdown, (), "_ZN7CClouds8ShutdownEv");
EXT(void, CClouds_Update, (), "_ZN7CClouds6UpdateEv");
EXT(void, CColAccel_endCache, (), "_ZN9CColAccel8endCacheEv");
EXT(void, CColAccel_startCache, (), "_ZN9CColAccel10startCacheEv");
EXT(void, CCollision_Init, (), "_ZN10CCollision4InitEv");
EXT(void, CCollision_Shutdown, (), "_ZN10CCollision8ShutdownEv");
EXT(void, CCollision_SortOutCollisionAfterLoad, (), "_ZN10CCollision25SortOutCollisionAfterLoadEv");
EXT(void, CCollision_Update, (), "_ZN10CCollision6UpdateEv");
EXT(void, CConversations_Clear, (), "_ZN14CConversations5ClearEv");
EXT(void, CConversations_Update, (), "_ZN14CConversations6UpdateEv");
EXT(void, CCoronas_DoSunAndMoon, (), "_ZN8CCoronas12DoSunAndMoonEv");
EXT(void, CCoronas_Init, (), "_ZN8CCoronas4InitEv");
EXT(void, CCoronas_Shutdown, (), "_ZN8CCoronas8ShutdownEv");
EXT(void, CCoronas_Update, (), "_ZN8CCoronas6UpdateEv");
EXT(void, CCover_Init, (), "_ZN6CCover4InitEv");
EXT(void, CCover_Update, (), "_ZN6CCover6UpdateEv");
EXT(void, CCranes_InitCranes, (), "_ZN7CCranes10InitCranesEv");
EXT(void, CCranes_UpdateCranes, (), "_ZN7CCranes12UpdateCranesEv");
EXT(void, CCreepingFire_Update, (), "_ZN13CCreepingFire6UpdateEv");
EXT(void, CCullZones_Init, (), "_ZN10CCullZones4InitEv");
EXT(void, CCullZones_Update, (), "_ZN10CCullZones6UpdateEv");
EXT(bool, CCustomBuildingRenderer_Initialise, (), "_ZN23CCustomBuildingRenderer10InitialiseEv");
EXT(void, CCustomBuildingRenderer_Shutdown, (), "_ZN23CCustomBuildingRenderer8ShutdownEv");
EXT(void, CCustomBuildingRenderer_Update, (), "_ZN23CCustomBuildingRenderer6UpdateEv");
EXT(bool, CCustomCarPlateMgr_Initialise, (), "_ZN18CCustomCarPlateMgr10InitialiseEv");
EXT(void, CCustomCarPlateMgr_Shutdown, (), "_ZN18CCustomCarPlateMgr8ShutdownEv");
EXT(bool, CCustomRoadsignMgr_Initialise, (), "_ZN18CCustomRoadsignMgr10InitialiseEv");
EXT(void, CCustomRoadsignMgr_Shutdown, (), "_ZN18CCustomRoadsignMgr8ShutdownEv");
EXT(void, CCutsceneMgr_Initialise, (), "_ZN12CCutsceneMgr10InitialiseEv");
EXT(void, CCutsceneMgr_Shutdown, (), "_ZN12CCutsceneMgr8ShutdownEv");
EXT(void, CCutsceneMgr_Update, (), "_ZN12CCutsceneMgr6UpdateEv");
EXT(void, CDarkel_Init, (), "_ZN7CDarkel4InitEv");
EXT(void, CDarkel_Update, (), "_ZN7CDarkel6UpdateEv");
EXT(void, CDebug_DebugInitTextBuffer, (), "_ZN6CDebug19DebugInitTextBufferEv");
EXT(void, CDecisionMakerTypesFileLoader_LoadDefaultDecisionMaker, (), "_ZN29CDecisionMakerTypesFileLoader24LoadDefaultDecisionMakerEv");
EXT(void, CDecisionMakerTypesFileLoader_ReStart, (), "_ZN29CDecisionMakerTypesFileLoader7ReStartEv");
EXT(void, CDraw_SetFOV, (float, bool), "_ZN5CDraw6SetFOVEfb");
EXT(void, CEntryExitManager_Init, (), "_ZN17CEntryExitManager4InitEv");
EXT(void, CEntryExitManager_PostEntryExitsCreation, (), "_ZN17CEntryExitManager22PostEntryExitsCreationEv");
EXT(void, CEntryExitManager_Shutdown, (), "_ZN17CEntryExitManager8ShutdownEv");
EXT(void, CEntryExitManager_ShutdownForRestart, (), "_ZN17CEntryExitManager18ShutdownForRestartEv");
EXT(void, CEntryExitManager_Update, (), "_ZN17CEntryExitManager6UpdateEv");
EXT(void, CFileLoader_LoadLevel, (const char*), "_ZN11CFileLoader9LoadLevelEPKc");
EXT(void, CFileMgr_Initialise, (), "_ZN8CFileMgr10InitialiseEv");
EXT(void, CFireManager_Init, (void*), "_ZN12CFireManager4InitEv");
EXT(void, CFireManager_Shutdown, (void*), "_ZN12CFireManager8ShutdownEv");
EXT(void, CFireManager_Update, (void*), "_ZN12CFireManager6UpdateEv");
EXT(void, CFont_InitPerFrame, (), "_ZN5CFont12InitPerFrameEv");
EXT(void, CFont_Initialise, (), "_ZN5CFont10InitialiseEv");
EXT(void, CFont_Shutdown, (), "_ZN5CFont8ShutdownEv");
EXT(void, CGameLogic_ClearSkip, (bool), "_ZN10CGameLogic9ClearSkipEb");
EXT(void, CGameLogic_InitAtStartOfGame, (), "_ZN10CGameLogic17InitAtStartOfGameEv");
EXT(void, CGameLogic_Update, (), "_ZN10CGameLogic6UpdateEv");
EXT(void, CGangWars_InitAtStartOfGame, (), "_ZN9CGangWars17InitAtStartOfGameEv");
EXT(void, CGangWars_Update, (), "_ZN9CGangWars6UpdateEv");
EXT(void, CGangs_Initialise, (), "_ZN6CGangs10InitialiseEv");
EXT(void, CGarages_Init, (), "_ZN8CGarages4InitEv");
EXT(void, CGarages_Init_AfterRestart, (), "_ZN8CGarages17Init_AfterRestartEv");
EXT(void, CGarages_Shutdown, (), "_ZN8CGarages8ShutdownEv");
EXT(void, CGarages_Update, (), "_ZN8CGarages6UpdateEv");
EXT(bool, CGenericGameStorage_GenericLoad, (bool&), "_ZN19CGenericGameStorage11GenericLoadERb");
EXT(void, CGenericGameStorage_InitRadioStationPositionList, (), "_ZN19CGenericGameStorage28InitRadioStationPositionListEv");
EXT(void, CGenericGameStorage_RestoreForStartLoad, (), "_ZN19CGenericGameStorage19RestoreForStartLoadEv");
EXT(void, CGlass_Init, (), "_ZN6CGlass4InitEv");
EXT(void, CGlass_Update, (), "_ZN6CGlass6UpdateEv");
EXT(bool, CGrassRenderer_Initialise, (), "_ZN14CGrassRenderer10InitialiseEv");
EXT(void, CGrassRenderer_Shutdown, (), "_ZN14CGrassRenderer8ShutdownEv");
EXT(void, CGridRef_Init, (), "_ZN8CGridRef4InitEv");
EXT(void, CHID_Update, (), "_ZN4CHID6UpdateEv");
EXT(void, CHeli_InitHelis, (), "_ZN5CHeli9InitHelisEv");
EXT(void, CHeli_UpdateHelis, (), "_ZN5CHeli11UpdateHelisEv");
EXT(void, CHud_Initialise, (), "_ZN4CHud10InitialiseEv");
EXT(void, CHud_ReInitialise, (), "_ZN4CHud12ReInitialiseEv");
EXT(void, CHud_Shutdown, (), "_ZN4CHud8ShutdownEv");
EXT(void, CInformFriendsEventQueue_Flush, (), "_ZN24CInformFriendsEventQueue5FlushEv");
EXT(void, CInformFriendsEventQueue_Init, (), "_ZN24CInformFriendsEventQueue4InitEv");
EXT(void, CInformGroupEventQueue_Flush, (), "_ZN22CInformGroupEventQueue5FlushEv");
EXT(void, CInformGroupEventQueue_Init, (), "_ZN22CInformGroupEventQueue4InitEv");
EXT(void, CIniFile_LoadIniFile, (), "_ZN8CIniFile11LoadIniFileEv");
EXT(void, CInterestingEvents_ScanForNearbyEntities, (void*), "_ZN18CInterestingEvents21ScanForNearbyEntitiesEv");
EXT(void, CLoadMonitor_BeginFrame, (void*), "_ZN12CLoadMonitor10BeginFrameEv");
EXT(void, CLoadMonitor_EndFrame, (void*), "_ZN12CLoadMonitor8EndFrameEv");
EXT(void, CLoadingScreen_DisplayPCScreen, (), "_ZN14CLoadingScreen15DisplayPCScreenEv");
EXT(void, CLoadingScreen_Shutdown, (bool), "_ZN14CLoadingScreen8ShutdownEb");
EXT(void, CLocalisation_Initialise, (), "_ZN13CLocalisation10InitialiseEv");
EXT(void, CMBlur_MotionBlurClose, (), "_ZN6CMBlur15MotionBlurCloseEv");
EXT(void, CMaths_InitMathsTables, (), "_ZN6CMaths15InitMathsTablesEv");
EXT(void, CMemoryMgr_Init, (), "_ZN10CMemoryMgr4InitEv");
EXT(void, CMenuManager_MessageScreen, (void*, char*, bool, bool), "_ZN12CMenuManager13MessageScreenEPcbb");
EXT(void, CMenuManager_UnloadTextures, (void*), "_ZN12CMenuManager14UnloadTexturesEv");
EXT(void, CMenuSystem_Initialise, (), "_ZN11CMenuSystem10InitialiseEv");
EXT(void, CMessages_ClearAllMessagesDisplayedByGame, (uint8), "_ZN9CMessages31ClearAllMessagesDisplayedByGameEh");
EXT(void, CMessages_Init, (), "_ZN9CMessages4InitEv");
EXT(void, CModelInfo_Initialise, (), "_ZN10CModelInfo10InitialiseEv");
EXT(void, CModelInfo_ShutDown, (), "_ZN10CModelInfo8ShutDownEv");
EXT(void, CMovingThings_Init, (), "_ZN13CMovingThings4InitEv");
EXT(void, CMovingThings_Shutdown, (), "_ZN13CMovingThings8ShutdownEv");
EXT(void, CMovingThings_Update, (), "_ZN13CMovingThings6UpdateEv");
EXT(void, COcclusion_Init, (), "_ZN10COcclusion4InitEv");
EXT(void, CPad_Clear, (void*, bool, bool), "_ZN4CPad5ClearEbb");
EXT(void*, CPad_GetPad, (int), "_ZN4CPad6GetPadEi");
EXT(void, CPad_Initialise, (), "_ZN4CPad10InitialiseEv");
EXT(void, CPad_UpdatePads, (), "_ZN4CPad10UpdatePadsEv");
EXT(void, CPathFind_AllocatePathFindInfoMem, (void*), "_ZN9CPathFind23AllocatePathFindInfoMemEv");
EXT(void, CPathFind_Init, (void*), "_ZN9CPathFind4InitEv");
EXT(void, CPathFind_PreparePathData, (void*), "_ZN9CPathFind15PreparePathDataEv");
EXT(void, CPathFind_ReInit, (void*), "_ZN9CPathFind6ReInitEv");
EXT(void, CPathFind_Shutdown, (void*), "_ZN9CPathFind8ShutdownEv");
EXT(void, CPathFind_UpdateStreaming, (void*, bool), "_ZN9CPathFind15UpdateStreamingEb");
EXT(void, CPed_Initialise, (), "_ZN4CPed10InitialiseEv");
EXT(void, CPedGroups_CleanUpForShutDown, (), "_ZN10CPedGroups18CleanUpForShutDownEv");
EXT(void, CPedGroups_Init, (), "_ZN10CPedGroups4InitEv");
EXT(void, CPedStats_LoadPedStats, (), "_ZN9CPedStats12LoadPedStatsEv");
EXT(void, CPedStats_Shutdown, (), "_ZN9CPedStats8ShutdownEv");
EXT(void, CPedToPlayerConversations_Clear, (), "_ZN25CPedToPlayerConversations5ClearEv");
EXT(void, CPedToPlayerConversations_Update, (), "_ZN25CPedToPlayerConversations6UpdateEv");
EXT(void, CPedType_Shutdown, (), "_ZN8CPedType8ShutdownEv");
EXT(void, CPickups_Init, (), "_ZN8CPickups4InitEv");
EXT(void, CPickups_Update, (), "_ZN8CPickups6UpdateEv");
EXT(void, CPlaceable_InitMatrixArray, (), "_ZN10CPlaceable15InitMatrixArrayEv");
EXT(void, CPlane_InitPlaneGenerationAndRemoval, (), "_ZN6CPlane29InitPlaneGenerationAndRemovalEv");
EXT(bool, CPlantMgr_Initialise, (), "_ZN9CPlantMgr10InitialiseEv");
EXT(void, CPlantMgr_Shutdown, (), "_ZN9CPlantMgr8ShutdownEv");
EXT(void, CPlantMgr_Update, (const void*), "_ZN9CPlantMgr6UpdateERK7CVector");
EXT(void, CPlayerInfo_Clear, (void*), "_ZN11CPlayerInfo5ClearEv");
EXT(void, CPlayerInfo_DeletePlayerSkin, (void*), "_ZN11CPlayerInfo16DeletePlayerSkinEv");
EXT(void, CPlayerInfo_LoadPlayerSkin, (void*), "_ZN11CPlayerInfo14LoadPlayerSkinEv");
EXT(void, CPlayerSkin_Initialise, (), "_ZN11CPlayerSkin10InitialiseEv");
EXT(void, CPlayerSkin_Shutdown, (), "_ZN11CPlayerSkin8ShutdownEv");
EXT(void, CPools_Initialise, (), "_ZN6CPools10InitialiseEv");
EXT(void, CPools_ShutDown, (), "_ZN6CPools8ShutDownEv");
EXT(void, CPopCycle_Initialise, (), "_ZN9CPopCycle10InitialiseEv");
EXT(void, CPopCycle_Update, (), "_ZN9CPopCycle6UpdateEv");
EXT(void, CPopulation_Initialise, (), "_ZN11CPopulation10InitialiseEv");
EXT(void, CPopulation_Update, (bool), "_ZN11CPopulation6UpdateEb");
EXT(void, CPostEffects_Close, (), "_ZN12CPostEffects5CloseEv");
EXT(void, CPostEffects_Initialise, (), "_ZN12CPostEffects10InitialiseEv");
EXT(void, CPostEffects_ScriptResetForEffects, (), "_ZN12CPostEffects21ScriptResetForEffectsEv");
EXT(void, CPostEffects_Update, (), "_ZN12CPostEffects6UpdateEv");
EXT(void, CPtrListDoubleLink_Flush, (void*), "_ZN18CPtrListDoubleLink5FlushEv");
EXT(void, CQuadTreeNode_InitPool, (), "_ZN13CQuadTreeNode8InitPoolEv");
EXT(void, CRGBA_CRGBA, (void*, uint8, uint8, uint8, uint8), "_ZN5CRGBAC1Ehhhh");
EXT(void, CRadar_Initialise, (), "_ZN6CRadar10InitialiseEv");
EXT(void, CRadar_LoadTextures, (), "_ZN6CRadar12LoadTexturesEv");
EXT(void, CRadar_RemoveRadarSections, (), "_ZN6CRadar19RemoveRadarSectionsEv");
EXT(void, CRadar_Shutdown, (), "_ZN6CRadar8ShutdownEv");
EXT(void, CRealTimeShadowManager_Exit, (void*), "_ZN22CRealTimeShadowManager4ExitEv");
EXT(void, CRealTimeShadowManager_Init, (void*), "_ZN22CRealTimeShadowManager4InitEv");
EXT(void, CReferences_Init, (), "_ZN11CReferences4InitEv");
EXT(void, CRenderer_Init, (), "_ZN9CRenderer4InitEv");
EXT(void, CRenderer_Shutdown, (), "_ZN9CRenderer8ShutdownEv");
EXT(void, CRestart_Initialise, (), "_ZN8CRestart10InitialiseEv");
EXT(void, CRoadBlocks_GenerateRoadBlocks, (), "_ZN11CRoadBlocks18GenerateRoadBlocksEv");
EXT(void, CRoadBlocks_Init, (), "_ZN11CRoadBlocks4InitEv");
EXT(void, CRopes_Init, (), "_ZN6CRopes4InitEv");
EXT(void, CRopes_Shutdown, (), "_ZN6CRopes8ShutdownEv");
EXT(void, CRopes_Update, (), "_ZN6CRopes6UpdateEv");
EXT(void, CSetPieces_Init, (), "_ZN10CSetPieces4InitEv");
EXT(void, CSetPieces_Update, (), "_ZN10CSetPieces6UpdateEv");
EXT(void, CShadows_Init, (), "_ZN8CShadows4InitEv");
EXT(void, CShadows_Shutdown, (), "_ZN8CShadows8ShutdownEv");
EXT(void, CShadows_UpdatePermanentShadows, (), "_ZN8CShadows22UpdatePermanentShadowsEv");
EXT(void, CShopping_Init, (), "_ZN9CShopping4InitEv");
EXT(void, CShopping_ShutdownForRestart, (), "_ZN9CShopping18ShutdownForRestartEv");
EXT(void, CSkidmarks_Clear, (), "_ZN10CSkidmarks5ClearEv");
EXT(void, CSkidmarks_Init, (), "_ZN10CSkidmarks4InitEv");
EXT(void, CSkidmarks_Shutdown, (), "_ZN10CSkidmarks8ShutdownEv");
EXT(void, CSkidmarks_Update, (), "_ZN10CSkidmarks6UpdateEv");
EXT(void, CSpecialFX_Init, (), "_ZN10CSpecialFX4InitEv");
EXT(void, CSpecialFX_Shutdown, (), "_ZN10CSpecialFX8ShutdownEv");
EXT(void, CSpecialFX_Update, (), "_ZN10CSpecialFX6UpdateEv");
EXT(void, CSprite2d_InitPerFrame, (), "_ZN9CSprite2d12InitPerFrameEv");
EXT(void, CSprite2d_SetRecipNearClip, (), "_ZN9CSprite2d16SetRecipNearClipEv");
EXT(void, CStats_Init, (), "_ZN6CStats4InitEv");
EXT(void, CStreaming_DisableCopBikes, (bool), "_ZN10CStreaming15DisableCopBikesEb");
EXT(void, CStreaming_InitImageList, (), "_ZN10CStreaming13InitImageListEv");
EXT(void, CStreaming_LoadAllRequestedModels, (bool), "_ZN10CStreaming22LoadAllRequestedModelsEb");
EXT(void, CStreaming_LoadInitialPeds, (), "_ZN10CStreaming15LoadInitialPedsEv");
EXT(void, CStreaming_LoadInitialVehicles, (), "_ZN10CStreaming19LoadInitialVehiclesEv");
EXT(void, CStreaming_LoadInitialWeapons, (), "_ZN10CStreaming18LoadInitialWeaponsEv");
EXT(void, CStreaming_ReInit, (), "_ZN10CStreaming6ReInitEv");
EXT(void, CStreaming_ReadIniFile, (), "_ZN10CStreaming11ReadIniFileEv");
EXT(void, CStreaming_RemoveBigBuildings, (), "_ZN10CStreaming18RemoveBigBuildingsEv");
EXT(void, CStreaming_RemoveInappropriatePedModels, (), "_ZN10CStreaming28RemoveInappropriatePedModelsEv");
EXT(void, CStreaming_Shutdown, (), "_ZN10CStreaming8ShutdownEv");
EXT(void, CStreaming_Update, (), "_ZN10CStreaming6UpdateEv");
EXT(void, CStuntJumpManager_Init, (), "_ZN17CStuntJumpManager4InitEv");
EXT(void, CStuntJumpManager_Shutdown, (), "_ZN17CStuntJumpManager8ShutdownEv");
EXT(void, CStuntJumpManager_ShutdownForRestart, (), "_ZN17CStuntJumpManager18ShutdownForRestartEv");
EXT(void, CStuntJumpManager_Update, (), "_ZN17CStuntJumpManager6UpdateEv");
EXT(void, CTagManager_Init, (), "_ZN11CTagManager4InitEv");
EXT(void, CTagManager_ShutdownForRestart, (), "_ZN11CTagManager18ShutdownForRestartEv");
EXT(void, CTaskSequences_CleanUpForShutdown, (), "_ZN14CTaskSequences18CleanUpForShutdownEv");
EXT(void, CTaskSimpleClimb_Shutdown, (), "_ZN16CTaskSimpleClimb8ShutdownEv");
EXT(void, CTaskSimpleFight_LoadMeleeData, (), "_ZN16CTaskSimpleFight13LoadMeleeDataEv");
EXT(void, CTempColModels_Initialise, (), "_ZN14CTempColModels10InitialiseEv");
EXT(void, CTempColModels_Shutdown, (), "_ZN14CTempColModels8ShutdownEv");
EXT(void, CText_Load, (void*, uint8), "_ZN5CText4LoadEh");
EXT(void, CText_Unload, (void*, uint8), "_ZN5CText6UnloadEh");
EXT(void, CTheCarGenerators_Init, (), "_ZN17CTheCarGenerators4InitEv");
EXT(void, CTheCarGenerators_Process, (), "_ZN17CTheCarGenerators7ProcessEv");
EXT(void, CTheScripts_Init, (), "_ZN11CTheScripts4InitEv");
EXT(bool, CTheScripts_IsPlayerOnAMission, (), "_ZN11CTheScripts18IsPlayerOnAMissionEv");
EXT(void, CTheScripts_Process, (), "_ZN11CTheScripts7ProcessEv");
EXT(void, CTheScripts_RemoveScriptTextureDictionary, (), "_ZN11CTheScripts29RemoveScriptTextureDictionaryEv");
EXT(void, CTheScripts_StartTestScript, (), "_ZN11CTheScripts15StartTestScriptEv");
EXT(void, CTheScripts_UndoBuildingSwaps, (), "_ZN11CTheScripts17UndoBuildingSwapsEv");
EXT(void, CTheScripts_UndoEntityInvisibilitySettings, (), "_ZN11CTheScripts30UndoEntityInvisibilitySettingsEv");
EXT(void, CTheZones_Init, (), "_ZN9CTheZones4InitEv");
EXT(void, CTheZones_PostZoneCreation, (), "_ZN9CTheZones16PostZoneCreationEv");
EXT(void, CTheZones_ResetZonesRevealed, (), "_ZN9CTheZones18ResetZonesRevealedEv");
EXT(void, CTheZones_Update, (), "_ZN9CTheZones6UpdateEv");
EXT(void, CTimeCycle_InitForRestart, (), "_ZN10CTimeCycle14InitForRestartEv");
EXT(void, CTimeCycle_Initialise, (bool), "_ZN10CTimeCycle10InitialiseEb");
EXT(void, CTimeCycle_Shutdown, (), "_ZN10CTimeCycle8ShutdownEv");
EXT(void, CTimeCycle_Update, (), "_ZN10CTimeCycle6UpdateEv");
EXT(uint32, CTimer_GetCurrentTimeInCycles, (), "_ZN6CTimer22GetCurrentTimeInCyclesEv");
EXT(uint32, CTimer_GetCyclesPerMillisecond, (), "_ZN6CTimer23GetCyclesPerMillisecondEv");
EXT(void, CTimer_Initialise, (), "_ZN6CTimer10InitialiseEv");
EXT(void, CTimer_Resume, (), "_ZN6CTimer6ResumeEv");
EXT(void, CTimer_Shutdown, (), "_ZN6CTimer8ShutdownEv");
EXT(void, CTimer_Stop, (), "_ZN6CTimer4StopEv");
EXT(void, CTimer_Suspend, (), "_ZN6CTimer7SuspendEv");
EXT(void, CTimer_Update, (), "_ZN6CTimer6UpdateEv");
EXT(void, CTouchInterface_Clear, (), "_ZN15CTouchInterface5ClearEv");
EXT(void, CTouchInterface_DeleteAll, (), "_ZN15CTouchInterface9DeleteAllEv");
EXT(void, CTouchInterface_LoadTouchControls, (), "_ZN15CTouchInterface17LoadTouchControlsEv");
EXT(void, CTrain_InitTrains, (), "_ZN6CTrain10InitTrainsEv");
EXT(void, CTrain_Shutdown, (), "_ZN6CTrain8ShutdownEv");
EXT(void, CTrain_UpdateTrains, (), "_ZN6CTrain12UpdateTrainsEv");
EXT(void, CTxdStore_AddRef, (int), "_ZN9CTxdStore6AddRefEi");
EXT(int32, CTxdStore_AddTxdSlot, (const char*, const char*, bool), "_ZN9CTxdStore10AddTxdSlotEPKcS1_b");
EXT(void, CTxdStore_Create, (int), "_ZN9CTxdStore6CreateEi");
EXT(int32, CTxdStore_FindTxdSlot, (const char*), "_ZN9CTxdStore11FindTxdSlotEPKc");
EXT(void, CTxdStore_GameShutdown, (), "_ZN9CTxdStore12GameShutdownEv");
EXT(void, CTxdStore_Initialise, (), "_ZN9CTxdStore10InitialiseEv");
EXT(void, CTxdStore_LoadTxd, (int, const char*), "_ZN9CTxdStore7LoadTxdEiPKc");
EXT(void, CTxdStore_RemoveTxdSlot, (int), "_ZN9CTxdStore13RemoveTxdSlotEi");
EXT(void, CTxdStore_SetCurrentTxd, (int, const char*), "_ZN9CTxdStore13SetCurrentTxdEiPKc");
EXT(void, CTxdStore_Shutdown, (), "_ZN9CTxdStore8ShutdownEv");
EXT(void, CUserDisplay_Init, (), "_ZN12CUserDisplay4InitEv");
EXT(void, CUserDisplay_Process, (), "_ZN12CUserDisplay7ProcessEv");
EXT(void, CVehicle_Shutdown, (), "_ZN8CVehicle8ShutdownEv");
EXT(void, CVehicleModelInfo_DeleteVehicleColourTextures, (), "_ZN17CVehicleModelInfo27DeleteVehicleColourTexturesEv");
EXT(void, CVehicleModelInfo_ShutdownEnvironmentMaps, (), "_ZN17CVehicleModelInfo23ShutdownEnvironmentMapsEv");
EXT(void, CVehicleModelInfo_ShutdownLightTexture, (), "_ZN17CVehicleModelInfo20ShutdownLightTextureEv");
EXT(void, CVehicleRecording_Init, (), "_ZN17CVehicleRecording4InitEv");
EXT(void, CVehicleRecording_InitAtStartOfGame, (), "_ZN17CVehicleRecording17InitAtStartOfGameEv");
EXT(void, CVehicleRecording_ShutDown, (), "_ZN17CVehicleRecording8ShutDownEv");
EXT(void, CVisibilityPlugins_Initialise, (), "_ZN18CVisibilityPlugins10InitialiseEv");
EXT(void, CVisibilityPlugins_Shutdown, (), "_ZN18CVisibilityPlugins8ShutdownEv");
EXT(void, CWanted_InitialiseStaticVariables, (), "_ZN7CWanted25InitialiseStaticVariablesEv");
EXT(void, CWanted_UpdateEachFrame, (), "_ZN7CWanted15UpdateEachFrameEv");
EXT(void, CWaterCannons_Init, (), "_ZN13CWaterCannons4InitEv");
EXT(void, CWaterCannons_Update, (), "_ZN13CWaterCannons6UpdateEv");
EXT(void, CWaterLevel_PreRenderWater, (), "_ZN11CWaterLevel14PreRenderWaterEv");
EXT(void, CWaterLevel_Shutdown, (), "_ZN11CWaterLevel8ShutdownEv");
EXT(void, CWaterLevel_WaterLevelInitialise, (), "_ZN11CWaterLevel20WaterLevelInitialiseEv");
EXT(void, CWeapon_InitialiseWeapons, (), "_ZN7CWeapon17InitialiseWeaponsEv");
EXT(void, CWeapon_ShutdownWeapons, (), "_ZN7CWeapon15ShutdownWeaponsEv");
EXT(void, CWeapon_UpdateWeapons, (), "_ZN7CWeapon13UpdateWeaponsEv");
EXT(void, CWeaponEffects_Init, (), "_ZN14CWeaponEffects4InitEv");
EXT(void, CWeaponEffects_Shutdown, (), "_ZN14CWeaponEffects8ShutdownEv");
EXT(void, CWeather_Init, (), "_ZN8CWeather4InitEv");
EXT(void, CWeather_Update, (), "_ZN8CWeather6UpdateEv");
EXT(void, CWidgetListShop_LoadFromFile, (), "_ZN15CWidgetListShop12LoadFromFileEv");
EXT(void, CWorld_ClearForRestart, (), "_ZN6CWorld15ClearForRestartEv");
EXT(void, CWorld_Initialise, (), "_ZN6CWorld10InitialiseEv");
EXT(void, CWorld_Process, (), "_ZN6CWorld7ProcessEv");
EXT(void, CWorld_Remove, (void*), "_ZN6CWorld6RemoveEP7CEntity");
EXT(void, CWorld_ShutDown, (), "_ZN6CWorld8ShutDownEv");
EXT(void*, CameraCreate, (int, int, int), "_Z12CameraCreateiii");
EXT(void, CameraDestroy, (void*), "_Z13CameraDestroyP8RwCamera");
EXT(void, CameraSize, (void*, void*, float, float), "_Z10CameraSizeP8RwCameraP6RwRectff");
EXT(void, CdStreamInit, (int), "_Z12CdStreamIniti");
EXT(void, CdStreamRemoveImages, (), "_Z20CdStreamRemoveImagesv");
EXT(void, CdStreamShutdown, (), "_Z16CdStreamShutdownv");
EXT(void, CreateDebugFont, (), "_Z15CreateDebugFontv");
EXT(void, DestroyDebugFont, (), "_Z16DestroyDebugFontv");
EXT(void, Fx_c_Exit, (void*), "_ZN4Fx_c4ExitEv");
EXT(void, Fx_c_Init, (void*), "_ZN4Fx_c4InitEv");
EXT(void, Fx_c_Reset, (void*), "_ZN4Fx_c5ResetEv");
EXT(void, Fx_c_Update, (void*, void*, float), "_ZN4Fx_c6UpdateEP8RwCameraf");
EXT(void, IKChainManager_c_Exit, (void*), "_ZN16IKChainManager_c4ExitEv");
EXT(bool, IKChainManager_c_Init, (void*), "_ZN16IKChainManager_c4InitEv");
EXT(void, IKChainManager_c_Reset, (void*), "_ZN16IKChainManager_c5ResetEv");
EXT(void, InitModelIndices, (), "_Z16InitModelIndicesv");
EXT(void, InteriorManager_c_Exit, (void*), "_ZN17InteriorManager_c4ExitEv");
EXT(void, InteriorManager_c_Init, (void*), "_ZN17InteriorManager_c4InitEv");
EXT(void, InteriorManager_c_Update, (void*), "_ZN17InteriorManager_c6UpdateEv");
EXT(void, LightsCreate, (void*), "_Z12LightsCreateP7RpWorld");
EXT(void, LightsDestroy, (void*), "_Z13LightsDestroyP7RpWorld");
EXT(void, LoadingScreen, (const char*, const char*, const char*), "_Z13LoadingScreenPKcS0_S0_");
EXT(void, Menu_ApplyAudioSettings, (), "_Z23Menu_ApplyAudioSettingsv");
EXT(void, MobileMenu_LoadFailed, (void*), "_ZN10MobileMenu10LoadFailedEv");
EXT(void, MobileMenu_Update, (void*), "_ZN10MobileMenu6UpdateEv");
EXT(void, MobileSettings_Initialize, (), "_ZN14MobileSettings10InitializeEv");
EXT(bool, NeedsAmazonDownload, (), "_Z19NeedsAmazonDownloadv");
EXT(void, ProcObjectMan_c_Exit, (void*), "_ZN15ProcObjectMan_c4ExitEv");
EXT(void, ProcObjectMan_c_Init, (void*), "_ZN15ProcObjectMan_c4InitEv");
EXT(void, ProcObjectMan_c_Update, (void*), "_ZN15ProcObjectMan_c6UpdateEv");
EXT(void, Pump_SwapBuffers, (), "_Z16Pump_SwapBuffersv");
EXT(void, RpWorldAddCamera, (void*, void*), "_Z16RpWorldAddCameraP7RpWorldP8RwCamera");
EXT(void*, RpWorldCreate, (void*), "_Z13RpWorldCreateP6RwBBox");
EXT(void, RpWorldDestroy, (void*), "_Z14RpWorldDestroyP7RpWorld");
EXT(void, RpWorldRemoveCamera, (void*, void*), "_Z19RpWorldRemoveCameraP7RpWorldP8RwCamera");
EXT(void, RwCameraSetFarClipPlane, (void*, float), "_Z23RwCameraSetFarClipPlaneP8RwCameraf");
EXT(void, RwCameraSetNearClipPlane, (void*, float), "_Z24RwCameraSetNearClipPlaneP8RwCameraf");
EXT(void*, RwMatrixCreate, (), "_Z14RwMatrixCreatev");
EXT(void, RwMatrixDestroy, (void*), "_Z15RwMatrixDestroyP11RwMatrixTag");
EXT(void, SurfaceInfos_c_Init, (void*), "_ZN14SurfaceInfos_c4InitEv");
EXT(void, TestModelIndices, (), "_Z16TestModelIndicesv");
EXT(void, TextureDatabaseRuntime_Load, (const char*, bool, int32), "_ZN22TextureDatabaseRuntime4LoadEPKcb21TextureDatabaseFormat");
EXT(void, TextureDatabaseRuntime_Unload, (void*), "_ZN22TextureDatabaseRuntime6UnloadEv");
EXT(bool, TidyUpModelInfo2, (void*, bool), "_Z16TidyUpModelInfo2P7CEntityb");
EXT(bool, UseHiDetailPlayer, (), "_Z17UseHiDetailPlayerv");
EXT(void, ValidateVersion, (), "_Z15ValidateVersionv");
EXT(void, WaterCreatureManager_c_Exit, (void*), "_ZN22WaterCreatureManager_c4ExitEv");
EXT(void, WaterCreatureManager_c_Init, (void*), "_ZN22WaterCreatureManager_c4InitEv");
EXT(void, WaterCreatureManager_c_Update, (void*, float), "_ZN22WaterCreatureManager_c6UpdateEf");
EXT(void, cHandlingDataMgr_LoadHandlingData, (void*), "_ZN16cHandlingDataMgr16LoadHandlingDataEv");

#undef EXT
#undef EXTV
} // namespace game_ext
using namespace game_ext;

uint8 CGame::bMissionPackGame;
eLevelName CGame::currLevel;
eVisibleArea CGame::currArea;
char CGame::aDatFile[32];
RwMatrixTag* CGame::m_pWorkingMatrix1;
RwMatrixTag* CGame::m_pWorkingMatrix2;

namespace {
// Raw-offset accessors for the external structs above.
template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}
template <typename T>
T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<T*>(const_cast<char*>(
               static_cast<const char*>(base)) +
           off);
}

// CWorld::Players[i] is a CPlayerInfo (stride 0x1D8) whose first
// member is the player ped pointer (TERAMATI).
void* PlayerPed(int32 i) { return At<void*>(Players, i * 0x1D8); }
void SetPlayerPed(int32 i, void* ped) {
    At<void*>(Players, i * 0x1D8) = ped;
}
void* PlayerInfo(int32 i) { return Players + i * 0x1D8; }

// TheCamera game-cam position: RwCamera* at +0x18; if set the
// position is at RwCamera+0x30, else at TheCamera+0x8 (TERAMATI,
// inlined CCamera::GetGameCamPosition, INFERENSI).
Vec3 GameCamPosition() {
    char* rwCam = At<char*>(TheCamera, 0x18);
    const char* src = rwCam ? rwCam + 0x30 : TheCamera + 0x8;
    Vec3 pos;
    std::memcpy(&pos, src, sizeof(pos));
    return pos;
}
const void* GameCamPositionPtr() {
    char* rwCam = At<char*>(TheCamera, 0x18);
    return rwCam ? rwCam + 0x30 : TheCamera + 0x8;
}
} // namespace

// 0x4D592C
bool CGame::InitialiseOnceBeforeRW() {
    CMemoryMgr_Init();
    MobileSettings_Initialize();
    CLocalisation_Initialise();
    CFileMgr_Initialise();
    CdStreamInit(5);
    CPad_Initialise();
    return true;
}

// 0x4D595C
void CGame::ShutdownRenderWare() {
    RwMatrixDestroy(m_pWorkingMatrix1);
    RwMatrixDestroy(m_pWorkingMatrix2);
    CLoadingScreen_Shutdown(false);
    CHud_Shutdown();
    CFont_Shutdown();
    CPlayerInfo_DeletePlayerSkin(PlayerInfo(0));
    CPlayerInfo_DeletePlayerSkin(PlayerInfo(1));
    CPlayerSkin_Shutdown();
    DestroyDebugFont();
    LightsDestroy(At<void*>(Scene, 0));
    CVisibilityPlugins_Shutdown();
    RpWorldRemoveCamera(At<void*>(Scene, 0), At<void*>(Scene, 8));
    RpWorldDestroy(At<void*>(Scene, 0));
    CameraDestroy(At<void*>(Scene, 8));
    At<void*>(Scene, 0) = nullptr;
    At<void*>(Scene, 8) = nullptr;
    // Unload every loaded texture database, front first, shifting
    // the array down each time (TERAMATI).
    while (At<int32>(texDbLoaded, 4) != 0) {
        void** databases = At<void**>(texDbLoaded, 8);
        TextureDatabaseRuntime_Unload(databases[0]);
        int32 count = At<int32>(texDbLoaded, 4);
        std::memmove(databases, databases + 1,
                     static_cast<std::size_t>(count - 1) * sizeof(void*));
        At<int32>(texDbLoaded, 4) = count - 1;
    }
    CPostEffects_Close();
}

// 0x4D5A38
void CGame::FinalShutdown() {
    CPathFind_Shutdown(ThePaths);
    CTempColModels_Shutdown();
    CTxdStore_Shutdown();
    CPedStats_Shutdown();
    CText_Unload(TheText, 0);
    CdStreamShutdown();
}

// 0x4D5A70
bool CGame::Initialise(const char* datFile) {
    Init1(datFile);
    CColAccel_startCache();
    CFileLoader_LoadLevel("DATA\\DEFAULT.DAT");
    CFileLoader_LoadLevel(datFile);
    CColAccel_endCache();
    Init2(datFile);
    LoadingScreen("Loading the Game", "Start script", nullptr);
    CTheScripts_StartTestScript();
    skipFirstMissionSave = 1;
    CTheScripts_Process();
    skipFirstMissionSave = 0;
    CCamera_Process(TheCamera);
    Init3(datFile);
    return true;
}

// 0x4D5B00
bool CGame::Shutdown() {
    BreakManager_c_Exit(g_breakMan);
    InteriorManager_c_Exit(g_interiorMan);
    ProcObjectMan_c_Exit(g_procObjMan);
    WaterCreatureManager_c_Exit(g_waterCreatureMan);
    CPlantMgr_Shutdown();
    CGrassRenderer_Shutdown();
    CRopes_Shutdown();
    CVehicleRecording_ShutDown();
    CTrain_Shutdown();
    CBirds_Shutdown();
    CSpecialFX_Shutdown();
    CGarages_Shutdown();
    CStuntJumpManager_Shutdown();
    CMovingThings_Shutdown();
    CWeapon_ShutdownWeapons();
    CPedType_Shutdown();
    for (int32 i = 0; i < 2; ++i) {
        if (PlayerPed(i)) {
            CWorld_Remove(PlayerPed(i));
            // Re-read: CWorld::Remove may have cleared it. Delete
            // through vtable slot 1 (deleting destructor).
            void* ped = PlayerPed(i);
            if (ped) {
                void** vtable = At<void**>(ped, 0);
                reinterpret_cast<void (*)(void*)>(vtable[1])(ped);
            }
            SetPlayerPed(i, nullptr);
        }
        CPlayerInfo_Clear(PlayerInfo(i));
    }
    CRenderer_Shutdown();
    CWorld_ShutDown();
    CEntryExitManager_Shutdown();
    Fx_c_Exit(g_fx);
    BoneNodeManager_c_Exit(g_boneNodeMan);
    IKChainManager_c_Exit(g_ikChainMan);
    CRealTimeShadowManager_Exit(g_realTimeShadowMan);
    CModelInfo_ShutDown();
    CAnimManager_Shutdown();
    CCutsceneMgr_Shutdown();
    CVehicleModelInfo_DeleteVehicleColourTextures();
    CVehicleModelInfo_ShutdownEnvironmentMaps();
    CRadar_Shutdown();
    CTouchInterface_DeleteAll();
    CStreaming_Shutdown();
    CTxdStore_GameShutdown();
    CCollision_Shutdown();
    CWaterLevel_Shutdown();
    CClouds_Shutdown();
    CShadows_Shutdown();
    CCoronas_Shutdown();
    CSkidmarks_Shutdown();
    CWeaponEffects_Shutdown();
    CTimeCycle_Shutdown();
    CPtrListDoubleLink_Flush(m_ListOfProcessedBuildings);
    CPedGroups_CleanUpForShutDown();
    CTaskSequences_CleanUpForShutdown();
    CInformGroupEventQueue_Flush();
    CInformFriendsEventQueue_Flush();
    CPools_ShutDown();
    CCarFXRenderer_Shutdown();
    CCustomBuildingRenderer_Shutdown();
    CVehicleModelInfo_ShutdownLightTexture();
    CVehicle_Shutdown();
    CCarFXRenderer_Shutdown();  // quirk: twice (TERAMATI)
    CCustomCarPlateMgr_Shutdown();
    CCustomRoadsignMgr_Shutdown();
    CHud_ReInitialise();
    CTxdStore_RemoveTxdSlot(gameTxdSlot);
    CTxdStore_RemoveTxdSlot(CTxdStore_FindTxdSlot("particle"));
    At<void*>(m_sStrikeColData, 8) = nullptr;
    At<void*>(m_sStrikeColModel, 0x30) = nullptr;
    CTaskSimpleClimb_Shutdown();
    At<int32>(pedAttractorTasks, 4) = 0;
    CTheScripts_RemoveScriptTextureDictionary();
    CMBlur_MotionBlurClose();
    CdStreamRemoveImages();
    return true;
}

// 0x4D5CF0
void CGame::ReInitGameObjectVariables() {
    CCamera_Init(TheCamera);
    CGameLogic_InitAtStartOfGame();
    CGangWars_InitAtStartOfGame();
    CWanted_InitialiseStaticVariables();
    CCamera_Init(TheCamera);  // quirk: twice (TERAMATI)
    CCamera_SetRwCamera(TheCamera, At<void*>(Scene, 8));
    CSkidmarks_Clear();
    CWeather_Init();
    CCover_Init();
    CUserDisplay_Init();
    CMessages_Init();
    CRestart_Initialise();
    CPostEffects_ScriptResetForEffects();
    bDoingCarCollisions = 0;
    CHud_ReInitialise();
    CRadar_Initialise();
    CCarCtrl_ReInit();
    CPathFind_ReInit(ThePaths);
    CTimeCycle_Initialise(false);
    CPopCycle_Initialise();
    CDraw_SetFOV(120.0f, false);
    ms_fLODDistance = 500.0f;
    currArea = AREA_MAIN_MAP;
    CPed_Initialise();
    CWeapon_InitialiseWeapons();
    CPopulation_Initialise();
    CPlayerInfo_Clear(PlayerInfo(0));
    CPlayerInfo_Clear(PlayerInfo(1));
    PlayerInFocus = 0;
    CGlass_Init();
    gbLARiots_NoPoliceCars = 0;
    gbLARiots = 0;
    CTheScripts_Init();
    CMenuSystem_Initialise();
    CGangs_Initialise();
    CTimer_Initialise();
    CClock_Initialise(1000);
    CTheCarGenerators_Init();
    CHeli_InitHelis();
    CMovingThings_Init();
    CDarkel_Init();
    CStats_Init();
    CGarages_Init_AfterRestart();
    CRoadBlocks_Init();
    CStreaming_DisableCopBikes(false);
    CSpecialFX_Init();
    CRopes_Init();
    CWaterCannons_Init();
    CDecisionMakerTypesFileLoader_ReStart();
    CVehicleRecording_Init();
    CFireManager_Init(gFireManager);
    InteriorManager_c_Init(g_interiorMan);
    ProcObjectMan_c_Init(g_procObjMan);
    WaterCreatureManager_c_Init(g_waterCreatureMan);
    CRealTimeShadowManager_Init(g_realTimeShadowMan);
    CStreaming_RemoveInappropriatePedModels();
    CAudioEngine_ResetStatistics(AudioEngine);
    // gMobileMenu byte +0x6D: a load is in progress (INFERENSI
    // name; offset TERAMATI).
    if (At<uint8>(gMobileMenu, 0x6D) == 0) {
        CCranes_InitCranes();
        CTheScripts_StartTestScript();
        CTheScripts_Process();
        CCamera_Process(TheCamera);
        CTrain_InitTrains();
    }
    CPad_Clear(CPad_GetPad(0), true, true);
    CPad_Clear(CPad_GetPad(1), true, true);
}

// 0x4D5EF0. Bare ret in the original (TERAMATI).
void CGame::ReloadIPLs() {}

// 0x4D5EF4
void CGame::ShutDownForRestart() {
    CVehicleRecording_ShutDown();
    CMovingThings_Shutdown();
    CPlayerInfo_Clear(PlayerInfo(0));
    CPlayerInfo_Clear(PlayerInfo(1));
    std::memset(ZonesVisited, 0, 100);
    CTheScripts_UndoBuildingSwaps();
    CTheScripts_UndoEntityInvisibilitySettings();
    InteriorManager_c_Exit(g_interiorMan);
    ProcObjectMan_c_Exit(g_procObjMan);
    WaterCreatureManager_c_Exit(g_waterCreatureMan);
    CRopes_Shutdown();
    CWorld_ClearForRestart();
    CGameLogic_ClearSkip(false);
    CTimer_Shutdown();
    CStreaming_ReInit();
    CRadar_RemoveRadarSections();
    CMenuManager_UnloadTextures(FrontEndMenuManager);
    CSetPieces_Init();
    CConversations_Clear();
    CPedToPlayerConversations_Clear();
    CPedType_Shutdown();
    CSpecialFX_Shutdown();
    CFireManager_Shutdown(gFireManager);
    Fx_c_Reset(g_fx);
    BreakManager_c_ResetAll(g_breakMan);
    BoneNodeManager_c_Reset(g_boneNodeMan);
    IKChainManager_c_Reset(g_ikChainMan);
    CRealTimeShadowManager_Exit(g_realTimeShadowMan);
    CTheZones_ResetZonesRevealed();
    CEntryExitManager_ShutdownForRestart();
    CShopping_ShutdownForRestart();
    CTagManager_ShutdownForRestart();
    CStuntJumpManager_ShutdownForRestart();
    TidyUpMemory(false, false);
    ms_forceVehicleLightsOff = 0;
}

namespace {
// Pool layout TERAMATI: +0 objects, +8 int8 flags (negative =
// free), +0x10 int32 count. Building/dummy entity stride 0x60;
// entity +0x20 is the pointer TidyUpModelInfo2 needs non-null
// (INFERENSI: m_pRwObject).
void TidyUpPool(void* pool) {
    int32 count = At<int32>(pool, 0x10);
    for (int32 i = count - 1; i >= 0; --i) {
        int8* flags = At<int8*>(pool, 8);
        if (flags[i] < 0)
            continue;
        char* entity = At<char*>(pool, 0) + i * 0x60;
        if (At<void*>(entity, 0x20) != nullptr)
            TidyUpModelInfo2(entity, false);
    }
}
} // namespace

// 0x4D601C. Both arguments are never read (TERAMATI).
void CGame::TidyUpMemory(bool, bool) {
    CTimer_Suspend();
    TidyUpPool(ms_pBuildingPool);
    TidyUpPool(ms_pDummyPool);
    CTimer_Resume();
}

// 0x4D6108
void CGame::InitialiseWhenRestarting() {
    // Constructed and never used (TERAMATI quirk).
    alignas(4) char fadeColour[4];
    CRGBA_CRGBA(fadeColour, 255, 255, 255, 255);
    (void)fadeColour;
    CTimer_Initialise();
    m_sDeadPedWalkingTimer = 0;
    if (At<uint8>(gMobileMenu, 0x6D) != 0) {
        if (loadingScreenActive != 0)
            CLoadingScreen_DisplayPCScreen();
        else if (bLoadingScene != 0)
            Pump_SwapBuffers();
        CGenericGameStorage_RestoreForStartLoad();
        CStreaming_RemoveBigBuildings();
    }
    ReInitGameObjectVariables();
    CTimeCycle_InitForRestart();
    CWeaponEffects_Init();
    CPlane_InitPlaneGenerationAndRemoval();
    if (At<uint8>(gMobileMenu, 0x6D) != 0) {
        if (loadingScreenActive != 0)
            CLoadingScreen_DisplayPCScreen();
        else if (bLoadingScene != 0)
            Pump_SwapBuffers();
        At<uint8>(gMobileMenu, 0x6D) = 0;
        CGenericGameStorage_InitRadioStationPositionList();
        // Original leaves this uninitialised until GenericLoad
        // writes it; initialised here as a safe deviation.
        bool loadFailed = false;
        if (CGenericGameStorage_GenericLoad(loadFailed)) {
            CTrain_InitTrains();
        } else {
            // MessageScreen argument is a char* in the original;
            // the literals are only read (INFERENSI).
            for (int32 i = 0; i < 50; ++i) {
                CMenuManager_MessageScreen(
                    FrontEndMenuManager,
                    const_cast<char*>(loadFailed ? "FES_LOC" : "FED_LFL"),
                    true, false);
            }
            CCamera_SetFadeColour(TheCamera, 0, 0, 0);
            ShutDownForRestart();
            CTimer_Stop();
            CTimer_Initialise();
            At<uint8>(gMobileMenu, 0x6D) = 0;
            ReInitGameObjectVariables();
            currLevel = LEVEL_GENERIC;
            bMissionPackGame = 0;
            CCollision_SortOutCollisionAfterLoad();
            if (ms_bFailed != 0) {
                ms_bFailed = 0;
                MobileMenu_LoadFailed(gMobileMenu);
            }
        }
    }
    CTimer_Update();
    CAudioEngine_ResetSoundEffects(AudioEngine);
    CAudioEngine_Restart(AudioEngine);
    Menu_ApplyAudioSettings();
}

// 0x4D62D4
void CGame::Process() {
    // Function-local statics in the original: bCpraceActive
    // 0xBC2468, bHeist4Active 0xBC246C, eOldMode 0x885D98
    // (initial value -1 in .data, TERAMATI).
    static bool bCpraceActive = false;
    static bool bHeist4Active = false;
    static int32 eOldMode = -1;

    CPad_UpdatePads();
    CTouchInterface_Clear();
    CHID_Update();
    CLoadMonitor_BeginFrame(g_LoadMonitor);
    uint32 streamingStart = CTimer_GetCurrentTimeInCycles();
    uint32 streamingCyclesPerMs = CTimer_GetCyclesPerMillisecond();
    CStreaming_Update();
    uint32 streamingEnd = CTimer_GetCurrentTimeInCycles();
    uint32 streamingEndCyclesPerMs = CTimer_GetCyclesPerMillisecond();
    CCutsceneMgr_Update();
    if ((ms_cutsceneProcessing | m_CodePause) == 0)
        MobileMenu_Update(gMobileMenu);
    CTheZones_Update();
    CCover_Update();
    CAudioZones_Update(false, GameCamPosition());
    windModifiersNumber = 0;
    if ((m_CodePause | m_UserPause) == 0) {
        uint32 streamingTime = streamingEnd / streamingEndCyclesPerMs -
                               streamingStart / streamingCyclesPerMs;
        CSprite2d_SetRecipNearClip();
        CSprite2d_InitPerFrame();
        CFont_InitPerFrame();
        CCheat_DoCheats();
        CClock_Update();
        CWeather_Update();
        CTheScripts_Process();
        CCollision_Update();
        CPathFind_UpdateStreaming(ThePaths, false);
        CTrain_UpdateTrains();
        CHeli_UpdateHelis();
        CDarkel_Update();
        CSkidmarks_Update();
        CGlass_Update();
        CWanted_UpdateEachFrame();
        CCreepingFire_Update();
        CSetPieces_Update();
        CFireManager_Update(gFireManager);
        if (streamingTime <= 3) {
            uint32 populationStart = CTimer_GetCurrentTimeInCycles() /
                                     CTimer_GetCyclesPerMillisecond();
            CPopulation_Update(true);
            if (mobileSettings[4] >= 2)
                CPopulation_Update(true);
            streamingTime = CTimer_GetCurrentTimeInCycles() /
                                CTimer_GetCyclesPerMillisecond() -
                            populationStart;
        } else {
            CPopulation_Update(false);
        }
        CWeapon_UpdateWeapons();
        if (ms_cutsceneRunning == 0)
            CTheCarGenerators_Process();
        CCranes_UpdateCranes();
        CClouds_Update();
        CMovingThings_Update();
        CWaterCannons_Update();
        CUserDisplay_Process();
        CWorld_Process();
        int32 densityMode = mobileSettings[44];
        if (densityMode == 0) {
            if (eOldMode != 0)
                CarDensityMultiplier = 1.0f;
        } else if (densityMode == 2) {
            if (eOldMode != 2)
                CarDensityMultiplier = 1.0f;
        } else if (densityMode == 1) {
            CarDensityMultiplier = 0.5f;
        }
        eOldMode = densityMode;
        if (CTheScripts_IsPlayerOnAMission()) {
            const char* scriptName =
                static_cast<const char*>(pActiveScripts) + 0x10;
            // Neither flag is cleared while another mission is
            // active; only leaving missions clears both
            // (TERAMATI quirk).
            if (std::strcmp(scriptName, "cprace") == 0)
                bCpraceActive = true;
            if (std::strcmp(scriptName, "heist4") == 0)
                bHeist4Active = true;
        } else {
            bCpraceActive = false;
            bHeist4Active = false;
        }
        if (bCpraceActive)
            CarDensityMultiplier = 0.75f;
        if (bHeist4Active)
            CarDensityMultiplier = 1.0f;
        CLoadMonitor_EndFrame(g_LoadMonitor);
        if (bSkipProcessThisFrame == 0) {
            CPickups_Update();
            CCarCtrl_PruneVehiclesOfInterest();
            CGarages_Update();
            CEntryExitManager_Update();
            CStuntJumpManager_Update();
            CBirds_Update();
            CSpecialFX_Update();
            CRopes_Update();
        }
        CPostEffects_Update();
        CTimeCycle_Update();
        CPopCycle_Update();
        if ((At<uint8>(g_InterestingEvents, 0x14C) & 1) != 0)
            CInterestingEvents_ScanForNearbyEntities(g_InterestingEvents);
        CCamera_Process(TheCamera);
        CCullZones_Update();
        CGameLogic_Update();
        CGangWars_Update();
        CConversations_Update();
        CPedToPlayerConversations_Update();
        CBridge_Update();
        CCoronas_DoSunAndMoon();
        CCoronas_Update();
        CShadows_UpdatePermanentShadows();
        CPlantMgr_Update(GameCamPositionPtr());
        CCustomBuildingRenderer_Update();
        if (streamingTime <= 3)
            CCarCtrl_GenerateRandomCars();
        CRoadBlocks_GenerateRoadBlocks();
        CCarCtrl_RemoveDistantCars();
        CCarCtrl_RemoveCarsIfThePoolGetsFull();
        Fx_c_Update(g_fx, At<void*>(TheCamera, 0x930),
                    ms_fTimeStep / 50.0f);
        BreakManager_c_Update(g_breakMan, ms_fTimeStep);
        InteriorManager_c_Update(g_interiorMan);
        ProcObjectMan_c_Update(g_procObjMan);
        WaterCreatureManager_c_Update(g_waterCreatureMan,
                                      ms_fTimeStep / 50.0f);
    }
    if ((m_CodePause | m_UserPause) != 0) {
        // gMobileMenu +0x24 int32 / +0x30 pointer gate the extra
        // camera process while paused (offsets TERAMATI, names
        // BELUM TERBUKTI).
        if (At<int32>(gMobileMenu, 0x24) == 0 &&
            At<void*>(gMobileMenu, 0x30) == nullptr)
            CCamera_Process(TheCamera);
        CHeli_UpdateHelis();
    }
    CCheat_ProcessAllCheats();
    CWaterLevel_PreRenderWater();
}

// 0x4D6738. Bare ret in the original (TERAMATI).
void CGame::GenerateTempPedAtStartOfNetworkGame() {}

namespace {
// File statics in the original TU: gNumMemMoved 0xBC2470,
// ProcessTidyUpMemory::animIndex 0xBC2478, ::buildingIndex
// 0xBC247C, ::dummyIndex 0xBC2480, DrasticTidyUpMemory::bInside
// 0xBC2474.
int32 gNumMemMoved = 0;
int32 animIndex = 0;
int32 buildingIndex = 0;
int32 dummyIndex = 0;
bool drasticBInside = false;

// One ProcessTidyUpMemory pool round (TERAMATI): scan forward
// from the saved index (wrapping at the pool count), at most
// 1000 entries examined; the first live entity with a non-null
// +0x20 gets TidyUpModelInfo2. Returns false when a full
// 1000-entry scan found nothing. The saved index is stored
// before the call, and also after a fruitless scan (where it
// has advanced past the discarded 1001st entry).
bool ProcessTidyUpPool(void* pool, int32& index) {
    int32 scanIndex = index;
    int32 scanned = 0;
    for (;;) {
        int8* flags = At<int8*>(pool, 8);
        int32 count = At<int32>(pool, 0x10);
        char* entity = nullptr;
        if (flags[scanIndex] >= 0)
            entity = At<char*>(pool, 0) + scanIndex * 0x60;
        ++scanIndex;
        if (scanIndex >= count)
            scanIndex = 0;
        if (scanned >= 1000) {
            index = scanIndex;
            return false;
        }
        ++scanned;
        if (entity == nullptr)
            continue;
        if (At<void*>(entity, 0x20) == nullptr)
            continue;
        index = scanIndex;
        TidyUpModelInfo2(entity, false);
        return true;
    }
}
} // namespace

// 0x4D6B40
void CGame::ProcessTidyUpMemory() {
    gNumMemMoved = 0;
    for (int32 i = 0; i < 10; ++i) {
        if (!ProcessTidyUpPool(ms_pBuildingPool, buildingIndex))
            break;
    }
    for (int32 i = 0; i < 10; ++i) {
        if (!ProcessTidyUpPool(ms_pDummyPool, dummyIndex))
            break;
    }
    // Advance one animation per call, wrapping after index 2498
    // (0x9C2); the hierarchy moved is the one at the OLD index.
    char* hierarchy = ms_aAnimations + animIndex * 0x28;
    animIndex = animIndex > 2498 ? 0 : animIndex + 1;
    CAnimBlendHierarchy_MoveMemory(hierarchy);
}

// 0x4D6AF4. The bool argument is never read (TERAMATI).
void CGame::DrasticTidyUpMemory(bool) {
    if (drasticBInside)
        return;
    drasticBInside = true;
    CTimer_Suspend();
    TidyUpMemory(false, false);
    CStreaming_LoadAllRequestedModels(false);
    CTimer_Resume();
    drasticBInside = false;
}

// 0x4D6CA8
bool CGame::CanSeeOutSideFromCurrArea() {
    return currArea == AREA_MAIN_MAP;
}

// 0x4D6CC0
bool CGame::CanSeeWaterFromCurrArea() {
    return currArea == AREA_MAIN_MAP || currArea == AREA_STRIP_CLUB;
}

// 0x55B668
bool CGame::InitialiseRenderWare() {
    ValidateVersion();
    CTxdStore_Initialise();
    CVisibilityPlugins_Initialise();
    TextureDatabaseRuntime_Load("mobile", false, 6);
    TextureDatabaseRuntime_Load("txd", false, 6);
    TextureDatabaseRuntime_Load("gta3", false, 6);
    TextureDatabaseRuntime_Load("gta_int", false, 6);
    TextureDatabaseRuntime_Load("cutscene", false, 6);
    TextureDatabaseRuntime_Load(UseHiDetailPlayer() ? "playerhi" : "player",
                                false, 4);
    TextureDatabaseRuntime_Load("menu", false, 4);
    void* camera = CameraCreate(At<int32>(RsGlobal, 8),
                                At<int32>(RsGlobal, 0xC), 1);
    At<void*>(Scene, 8) = camera;
    if (camera == nullptr)
        return false;
    CCamera_Init(TheCamera);
    CCamera_SetRwCamera(TheCamera, At<void*>(Scene, 8));
    RwCameraSetFarClipPlane(At<void*>(Scene, 8), 2000.0f);
    RwCameraSetNearClipPlane(At<void*>(Scene, 8), 0.9f);
    CameraSize(At<void*>(Scene, 8), nullptr, 0.7f, 1.3333334f);
    // RwBBox {10000,10000,10000} / {-10000,-10000,-10000}
    // (TERAMATI values; member order BELUM TERBUKTI).
    float bbox[6] = {10000.0f, 10000.0f, 10000.0f,
                     -10000.0f, -10000.0f, -10000.0f};
    void* world = RpWorldCreate(bbox);
    void* sceneCamera = At<void*>(Scene, 8);
    At<void*>(Scene, 0) = world;
    if (world == nullptr) {
        CameraDestroy(sceneCamera);
        At<void*>(Scene, 8) = nullptr;
        return false;
    }
    RpWorldAddCamera(world, sceneCamera);
    LightsCreate(At<void*>(Scene, 0));
    CreateDebugFont();
    CFont_Initialise();
    CHud_Initialise();
    CPlayerSkin_Initialise();
    CPostEffects_Initialise();
    m_pWorkingMatrix1 =
        static_cast<RwMatrixTag*>(RwMatrixCreate());
    m_pWorkingMatrix2 =
        static_cast<RwMatrixTag*>(RwMatrixCreate());
    return true;
}

// 0x55C2C4
bool CGame::InitialiseEssentialsAfterRW() {
    CText_Load(TheText, 0);
    if (!CCarFXRenderer_Initialise())
        return false;
    if (!CGrassRenderer_Initialise())
        return false;
    if (!CCustomBuildingRenderer_Initialise())
        return false;
    CTimer_Initialise();
    CTouchInterface_LoadTouchControls();
    CWidgetListShop_LoadFromFile();
    return true;
}

// 0x55C318
bool CGame::InitialiseCoreDataAfterRW() {
    CTempColModels_Initialise();
    cHandlingDataMgr_LoadHandlingData(mod_HandlingManager);
    // Five floats at the head of mod_HandlingManager, written
    // after LoadHandlingData (TERAMATI values; names BELUM
    // TERBUKTI).
    At<float>(mod_HandlingManager, 0x00) = 0.1f;
    At<float>(mod_HandlingManager, 0x04) = 0.9f;
    At<float>(mod_HandlingManager, 0x08) = 1.0f;
    At<float>(mod_HandlingManager, 0x0C) = 0.8f;
    At<float>(mod_HandlingManager, 0x10) = 0.98f;
    SurfaceInfos_c_Init(g_surfaceInfos);
    // Inlined CPedStats::Initialise (TERAMATI): 42 entries of
    // 0x34 bytes, each defaulted as below. Field names are
    // BELUM TERBUKTI; offsets/values are exact.
    char* pedStats = static_cast<char*>(operator new[](0x8BC));
    ms_apPedStats = pedStats;
    for (int32 i = 0; i < 42; ++i) {
        char* entry = pedStats + i * 0x34;
        At<int32>(entry, 0x00) = 0;
        std::memcpy(entry + 0x04, "PLAYER", 7);  // incl. NUL at +0x0A
        At<float>(entry, 0x1C) = 20.0f;
        At<float>(entry, 0x20) = 15.0f;
        std::memcpy(entry + 0x24, "2222", 4);
        At<float>(entry, 0x28) = 1.0f;
        At<float>(entry, 0x2C) = 1.0f;
        At<uint16>(entry, 0x30) = 0;
        At<uint8>(entry, 0x32) = 0;
    }
    CPedStats_LoadPedStats();
    CDecisionMakerTypesFileLoader_LoadDefaultDecisionMaker();
    CTimeCycle_Initialise(false);
    CPopCycle_Initialise();
    CVehicleRecording_InitAtStartOfGame();
    if (!NeedsAmazonDownload()) {
        if (!CAudioEngine_Initialise(AudioEngine))
            return false;
    }
    if (!BreakManager_c_Init(g_breakMan))
        return false;
    if (!BoneNodeManager_c_Init(g_boneNodeMan))
        return false;
    // Quirk: success path returns the inverse (TERAMATI).
    return !IKChainManager_c_Init(g_ikChainMan);
}

// 0x55E394
bool CGame::Init1(const char* datFile) {
    CMaths_InitMathsTables();
    std::strcpy(aDatFile, datFile);
    CPools_Initialise();
    CPlaceable_InitMatrixArray();
    CIniFile_LoadIniFile();
    currLevel = LEVEL_GENERIC;
    currArea = AREA_MAIN_MAP;
    gameTxdSlot = CTxdStore_AddTxdSlot("generic", "txd", false);
    CTxdStore_Create(gameTxdSlot);
    CTxdStore_AddRef(gameTxdSlot);
    int32 particleSlot = CTxdStore_AddTxdSlot("particle", "txd", true);
    CTxdStore_LoadTxd(particleSlot, "MODELS\\PARTICLE.TXD");
    CTxdStore_AddRef(particleSlot);
    CTxdStore_SetCurrentTxd(gameTxdSlot, nullptr);
    CGameLogic_InitAtStartOfGame();
    CGangWars_InitAtStartOfGame();
    CConversations_Clear();
    CPedToPlayerConversations_Clear();
    CQuadTreeNode_InitPool();
    if (!CPlantMgr_Initialise())
        return false;
    if (!CCustomRoadsignMgr_Initialise())
        return false;
    CReferences_Init();
    CDebug_DebugInitTextBuffer();
    CTagManager_Init();
    CWeather_Init();
    CCover_Init();
    CCullZones_Init();
    COcclusion_Init();
    CCollision_Init();
    CBirds_Init();
    CEntryExitManager_Init();
    CStuntJumpManager_Init();
    CSetPieces_Init();
    CTheZones_Init();
    CUserDisplay_Init();
    CMessages_Init();
    CMessages_ClearAllMessagesDisplayedByGame(0);
    CVehicleRecording_Init();
    CRestart_Initialise();
    CWorld_Initialise();
    // Inlined CAnimManager::Initialise (already reversed).
    CAnimManager_Initialise();
    CCutsceneMgr_Initialise();
    CCarCtrl_Init();
    InitModelIndices();
    CModelInfo_Initialise();
    CPickups_Init();
    CTheCarGenerators_Init();
    CGarages_Init();
    CAudioZones_Init();
    CStreaming_InitImageList();
    CStreaming_ReadIniFile();
    CPathFind_Init(ThePaths);
    CPathFind_AllocatePathFindInfoMem(ThePaths);
    CTaskSimpleFight_LoadMeleeData();
    CCheat_ResetCheats();
    Fx_c_Init(g_fx);
    return true;
}

// 0x55F544. The datFile argument is never read (TERAMATI).
bool CGame::Init2(const char*) {
    LoadingScreen("Loading the Game", "Add Particles", nullptr);
    CTheZones_PostZoneCreation();
    CEntryExitManager_PostEntryExitsCreation();
    LoadingScreen("Loading the Game", "Setup paths", nullptr);
    CPathFind_PreparePathData(ThePaths);
    CPlayerInfo_Clear(PlayerInfo(0));
    CPlayerInfo_Clear(PlayerInfo(1));
    CPlayerInfo_LoadPlayerSkin(PlayerInfo(0));
    TestModelIndices();
    LoadingScreen("Loading the Game", "Setup water", nullptr);
    CClothes_Init();
    CWaterLevel_WaterLevelInitialise();
    CDraw_SetFOV(120.0f, false);
    ms_fLODDistance = 500.0f;
    if (!CCustomCarPlateMgr_Initialise())
        return false;
    LoadingScreen("Loading the Game", "Setup streaming", nullptr);
    CStreaming_LoadInitialVehicles();
    CStreaming_LoadInitialPeds();
    CStreaming_LoadAllRequestedModels(false);
    LoadingScreen("Loading the Game", "Load animations", nullptr);
    CAnimManager_LoadAnimFiles();
    LoadingScreen("Loading the Game", "Setup streaming", nullptr);
    CStreaming_LoadInitialWeapons();
    CStreaming_LoadAllRequestedModels(false);
    LoadingScreen("Loading the Game", "Ped Init", nullptr);
    CPed_Initialise();
    CRenderer_Init();
    LoadingScreen("Loading the Game", "Setup game variables", nullptr);
    CRadar_Initialise();
    CRadar_LoadTextures();
    LoadingScreen(nullptr, nullptr, nullptr);
    CWeapon_InitialiseWeapons();
    CRoadBlocks_Init();
    LoadingScreen(nullptr, nullptr, nullptr);
    CPopulation_Initialise();
    LoadingScreen(nullptr, nullptr, nullptr);
    PlayerInFocus = 0;
    CCoronas_Init();
    CShadows_Init();
    LoadingScreen(nullptr, nullptr, nullptr);
    CWeaponEffects_Init();
    CSkidmarks_Init();
    CGlass_Init();
    CGarages_Init_AfterRestart();
    LoadingScreen("Loading the Game", "Load scripts", nullptr);
    CTheScripts_Init();
    CGangs_Initialise();
    LoadingScreen("Loading the Game", "Setup game variables", nullptr);
    CClock_Initialise(1000);
    CHeli_InitHelis();
    CCranes_InitCranes();
    LoadingScreen(nullptr, nullptr, nullptr);
    CMovingThings_Init();
    CDarkel_Init();
    LoadingScreen(nullptr, nullptr, nullptr);
    CGridRef_Init();
    CStats_Init();
    CClouds_Init();
    CSpecialFX_Init();
    LoadingScreen(nullptr, nullptr, nullptr);
    CRopes_Init();
    CWaterCannons_Init();
    CBridge_Init();
    CPedGroups_Init();
    CInformFriendsEventQueue_Init();
    CInformGroupEventQueue_Init();
    LoadingScreen(nullptr, nullptr, nullptr);
    bCreditsGoing = 0;
    CShopping_Init();
    LoadingScreen(nullptr, nullptr, nullptr);
    return true;
}

// 0x55F7F4. The datFile argument is never read (TERAMATI).
bool CGame::Init3(const char*) {
    LoadingScreen("Loading the Game", "Load scene", nullptr);
    CPad_Clear(CPad_GetPad(0), true, true);
    CPad_Clear(CPad_GetPad(1), true, true);
    LoadingScreen("Loading the Game", "Procedural Interiors", nullptr);
    InteriorManager_c_Init(g_interiorMan);
    ProcObjectMan_c_Init(g_procObjMan);
    WaterCreatureManager_c_Init(g_waterCreatureMan);
    CRealTimeShadowManager_Init(g_realTimeShadowMan);
    return true;
}
