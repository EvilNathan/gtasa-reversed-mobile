// Host tests for CStreaming (reversed, not verified on device).
// All external symbols Streaming.cpp references are weak-stubbed
// below (functions return 0, data is zeroed storage); the tests
// only exercise logic that does not depend on those externals.
#include <cassert>
#include <cstdio>
#include <cstring>

#include "../source/game/Core/Streaming.h"
#include "../source/game/ModelInfo/BaseModelInfo.h"

asm(".text\n.globl streaming_test_stub\nstreaming_test_stub: xor %eax,%eax; ret\n.weak _Z11OS_FileReadPvS_i\n.set _Z11OS_FileReadPvS_i, streaming_test_stub\n.weak _Z12CdStreamOpenPKcb\n.set _Z12CdStreamOpenPKcb, streaming_test_stub\n.weak _Z12CdStreamReadiPvjj\n.set _Z12CdStreamReadiPvjj, streaming_test_stub\n.weak _Z12CdStreamSynci\n.set _Z12CdStreamSynci, streaming_test_stub\n.weak _Z13FindPlayerPedi\n.set _Z13FindPlayerPedi, streaming_test_stub\n.weak _Z13RtDictDestroyP6RtDict\n.set _Z13RtDictDestroyP6RtDict, streaming_test_stub\n.weak _Z13RwStreamCloseP8RwStreamPv\n.set _Z13RwStreamCloseP8RwStreamPv, streaming_test_stub\n.weak _Z14OS_MutexObtainPv\n.set _Z14OS_MutexObtainPv, streaming_test_stub\n.weak _Z15FindPlayerCoorsi\n.set _Z15FindPlayerCoorsi, streaming_test_stub\n.weak _Z15IsLowSpecDevicev\n.set _Z15IsLowSpecDevicev, streaming_test_stub\n.weak _Z15OS_MutexReleasePv\n.set _Z15OS_MutexReleasePv, streaming_test_stub\n.weak _Z15OS_TimeAccuratev\n.set _Z15OS_TimeAccuratev, streaming_test_stub\n.weak _Z16FindPlayerWantedi\n.set _Z16FindPlayerWantedi, streaming_test_stub\n.weak _Z16Pump_SwapBuffersv\n.set _Z16Pump_SwapBuffersv, streaming_test_stub\n.weak _Z17CdStreamGetStatusi\n.set _Z17CdStreamGetStatusi, streaming_test_stub\n.weak _Z17FindPlayerVehicleib\n.set _Z17FindPlayerVehicleib, streaming_test_stub\n.weak _Z19CdStreamGetLastPosnv\n.set _Z19CdStreamGetLastPosnv, streaming_test_stub\n.weak _Z19_rwStreamInitializeP8RwStreami12RwStreamType18RwStreamAccessTypePKv\n.set _Z19_rwStreamInitializeP8RwStreami12RwStreamType18RwStreamAccessTypePKv, streaming_test_stub\n.weak _Z22RpClumpGtaCancelStreamv\n.set _Z22RpClumpGtaCancelStreamv, streaming_test_stub\n.weak _Z23emu_ArraysShareResourceh\n.set _Z23emu_ArraysShareResourceh, streaming_test_stub\n.weak _Z26RtDictSchemaSetCurrentDictP12RtDictSchemaP6RtDict\n.set _Z26RtDictSchemaSetCurrentDictP12RtDictSchemaP6RtDict, streaming_test_stub\n.weak _Z26RtDictSchemaStreamReadDictP12RtDictSchemaP8RwStream\n.set _Z26RtDictSchemaStreamReadDictP12RtDictSchemaP8RwStream, streaming_test_stub\n.weak _Z27RwStreamReadChunkHeaderInfoP8RwStreamP17RwChunkHeaderInfo\n.set _Z27RwStreamReadChunkHeaderInfoP8RwStreamP17RwChunkHeaderInfo, streaming_test_stub\n.weak _Z9OS_TimeMSv\n.set _Z9OS_TimeMSv, streaming_test_stub\n.weak _ZN10CDirectory7AddItemERKNS_13DirectoryInfoE\n.set _ZN10CDirectory7AddItemERKNS_13DirectoryInfoE, streaming_test_stub\n.weak _ZN10CDirectory8FindItemEPKcRjS2_\n.set _ZN10CDirectory8FindItemEPKcRjS2_, streaming_test_stub\n.weak _ZN10CDirectoryC1Ei\n.set _ZN10CDirectoryC1Ei, streaming_test_stub\n.weak _ZN10CDirectoryD1Ev\n.set _ZN10CDirectoryD1Ev, streaming_test_stub\n.weak _ZN10CMemoryMgr11MallocAlignEmm\n.set _ZN10CMemoryMgr11MallocAlignEmm, streaming_test_stub\n.weak _ZN10CMemoryMgr9FreeAlignEPv\n.set _ZN10CMemoryMgr9FreeAlignEPv, streaming_test_stub\n.weak _ZN11CFileLoader13LoadClumpFileEP8RwStreamj\n.set _ZN11CFileLoader13LoadClumpFileEP8RwStreamj, streaming_test_stub\n.weak _ZN11CFileLoader14LoadAtomicFileEP8RwStreamj\n.set _ZN11CFileLoader14LoadAtomicFileEP8RwStreamj, streaming_test_stub\n.weak _ZN11CFileLoader19FinishLoadClumpFileEP8RwStreamj\n.set _ZN11CFileLoader19FinishLoadClumpFileEP8RwStreamj, streaming_test_stub\n.weak _ZN11CFileLoader8LoadLineEy\n.set _ZN11CFileLoader8LoadLineEy, streaming_test_stub\n.weak _ZN11CPopulation19ManageAllPopulationEv\n.set _ZN11CPopulation19ManageAllPopulationEv, streaming_test_stub\n.weak _ZN11CPopulation30LoadSpecificDriverModelsForCarEi\n.set _ZN11CPopulation30LoadSpecificDriverModelsForCarEi, streaming_test_stub\n.weak _ZN11CPopulation32RemoveSpecificDriverModelsForCarEi\n.set _ZN11CPopulation32RemoveSpecificDriverModelsForCarEi, streaming_test_stub\n.weak _ZN11CTheScripts13RemoveThisPedEP4CPed\n.set _ZN11CTheScripts13RemoveThisPedEP4CPed, streaming_test_stub\n.weak _ZN11RenderQueue5FlushEv\n.set _ZN11RenderQueue5FlushEv, streaming_test_stub\n.weak _ZN11RenderQueue7ProcessEv\n.set _ZN11RenderQueue7ProcessEv, streaming_test_stub\n.weak _ZN12CAnimManager12LoadAnimFileEP8RwStreambPA32_Kc\n.set _ZN12CAnimManager12LoadAnimFileEP8RwStreambPA32_Kc, streaming_test_stub\n.weak _ZN12CAnimManager15AddAnimBlockRefEi\n.set _ZN12CAnimManager15AddAnimBlockRefEi, streaming_test_stub\n.weak _ZN12CAnimManager15RemoveAnimBlockEi\n.set _ZN12CAnimManager15RemoveAnimBlockEi, streaming_test_stub\n.weak _ZN12CAnimManager17RegisterAnimBlockEPKc\n.set _ZN12CAnimManager17RegisterAnimBlockEPKc, streaming_test_stub\n.weak _ZN12CAnimManager21CreateAnimAssocGroupsEv\n.set _ZN12CAnimManager21CreateAnimAssocGroupsEv, streaming_test_stub\n.weak _ZN12CAnimManager21GetNumRefsToAnimBlockEi\n.set _ZN12CAnimManager21GetNumRefsToAnimBlockEi, streaming_test_stub\n.weak _ZN12CAnimManager31RemoveAnimBlockRefWithoutDeleteEi\n.set _ZN12CAnimManager31RemoveAnimBlockRefWithoutDeleteEi, streaming_test_stub\n.weak _ZN14CBaseModelInfo16SetTexDictionaryEPKcS1_\n.set _ZN14CBaseModelInfo16SetTexDictionaryEPKcS1_, streaming_test_stub\n.weak _ZN14CBaseModelInfo18ClearTexDictionaryEv\n.set _ZN14CBaseModelInfo18ClearTexDictionaryEv, streaming_test_stub\n.weak _ZN14CBaseModelInfo9RemoveRefEv\n.set _ZN14CBaseModelInfo9RemoveRefEv, streaming_test_stub\n.weak _ZN14CLoadingScreen15DisplayPCScreenEv\n.set _ZN14CLoadingScreen15DisplayPCScreenEv, streaming_test_stub\n.weak _ZN14CLoadingScreen5PauseEv\n.set _ZN14CLoadingScreen5PauseEv, streaming_test_stub\n.weak _ZN14CLoadingScreen8ContinueEv\n.set _ZN14CLoadingScreen8ContinueEv, streaming_test_stub\n.weak _ZN15CLoadedCarGroup12CountMembersEv\n.set _ZN15CLoadedCarGroup12CountMembersEv, streaming_test_stub\n.weak _ZN15CLoadedCarGroup12RemoveMemberEi\n.set _ZN15CLoadedCarGroup12RemoveMemberEi, streaming_test_stub\n.weak _ZN15CLoadedCarGroup16SortBasedOnUsageEv\n.set _ZN15CLoadedCarGroup16SortBasedOnUsageEv, streaming_test_stub\n.weak _ZN15CLoadedCarGroup5ClearEv\n.set _ZN15CLoadedCarGroup5ClearEv, streaming_test_stub\n.weak _ZN15CLoadedCarGroup9AddMemberEi\n.set _ZN15CLoadedCarGroup9AddMemberEi, streaming_test_stub\n.weak _ZN15CLoadedCarGroup9GetMemberEi\n.set _ZN15CLoadedCarGroup9GetMemberEi, streaming_test_stub\n.weak _ZN16CStreamedScripts10InitialiseEv\n.set _ZN16CStreamedScripts10InitialiseEv, streaming_test_stub\n.weak _ZN16CStreamedScripts12ReInitialiseEv\n.set _ZN16CStreamedScripts12ReInitialiseEv, streaming_test_stub\n.weak _ZN16CStreamedScripts14RegisterScriptEPKc\n.set _ZN16CStreamedScripts14RegisterScriptEPKc, streaming_test_stub\n.weak _ZN16CStreamedScripts18LoadStreamedScriptEP8RwStreami\n.set _ZN16CStreamedScripts18LoadStreamedScriptEP8RwStreami, streaming_test_stub\n.weak _ZN16CStreamedScripts30RemoveStreamedScriptFromMemoryEi\n.set _ZN16CStreamedScripts30RemoveStreamedScriptFromMemoryEi, streaming_test_stub\n.weak _ZN17CVehicleRecording21RegisterRecordingFileEPKc\n.set _ZN17CVehicleRecording21RegisterRecordingFileEPKc, streaming_test_stub\n.weak _ZN17CVehicleRecording4LoadEP8RwStreamii\n.set _ZN17CVehicleRecording4LoadEP8RwStreamii, streaming_test_stub\n.weak _ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi\n.set _ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi, streaming_test_stub\n.weak _ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi\n.set _ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi, streaming_test_stub\n.weak _ZN21CModelInfoAccelerator3EndEPc\n.set _ZN21CModelInfoAccelerator3EndEPc, streaming_test_stub\n.weak _ZN21CModelInfoAccelerator5BeginEPc\n.set _ZN21CModelInfoAccelerator5BeginEPc, streaming_test_stub\n.weak _ZN21CModelInfoAccelerator8GetEntryEPP14CBaseModelInfoPiPc\n.set _ZN21CModelInfoAccelerator8GetEntryEPP14CBaseModelInfoPiPc, streaming_test_stub\n.weak _ZN22TextureDatabaseRuntime15UpdateStreamingEfb\n.set _ZN22TextureDatabaseRuntime15UpdateStreamingEfb, streaming_test_stub\n.weak _ZN4CPad15StopPadsShakingEv\n.set _ZN4CPad15StopPadsShakingEv, streaming_test_stub\n.weak _ZN4CPed25CanBeDeletedEvenInVehicleEv\n.set _ZN4CPed25CanBeDeletedEvenInVehicleEv, streaming_test_stub\n.weak _ZN6CClock16GetIsTimeInRangeEhh\n.set _ZN6CClock16GetIsTimeInRangeEhh, streaming_test_stub\n.weak _ZN6CRadar19StreamRadarSectionsERK7CVector\n.set _ZN6CRadar19StreamRadarSectionsERK7CVector, streaming_test_stub\n.weak _ZN6CWorld14ClearScanCodesEv\n.set _ZN6CWorld14ClearScanCodesEv, streaming_test_stub\n.weak _ZN6CWorld31RemoveReferencesToDeletedObjectEP7CEntity\n.set _ZN6CWorld31RemoveReferencesToDeletedObjectEP7CEntity, streaming_test_stub\n.weak _ZN6CWorld6RemoveEP7CEntity\n.set _ZN6CWorld6RemoveEP7CEntity, streaming_test_stub\n.weak _ZN7CCamera21CalculateGroundHeightEj\n.set _ZN7CCamera21CalculateGroundHeightEj, streaming_test_stub\n.weak _ZN7CEntity13GetIsOnScreenEv\n.set _ZN7CEntity13GetIsOnScreenEv, streaming_test_stub\n.weak _ZN7CEntity27LivesInThisNonOverlapSectorEii\n.set _ZN7CEntity27LivesInThisNonOverlapSectorEii, streaming_test_stub\n.weak _ZN7CEntity9IsVisibleEv\n.set _ZN7CEntity9IsVisibleEv, streaming_test_stub\n.weak _ZN7CKeyGen15GetUppercaseKeyEPKc\n.set _ZN7CKeyGen15GetUppercaseKeyEPKc, streaming_test_stub\n.weak _ZN7CObject12CanBeDeletedEv\n.set _ZN7CObject12CanBeDeletedEv, streaming_test_stub\n.weak _ZN7CWanted14AreFbiRequiredEv\n.set _ZN7CWanted14AreFbiRequiredEv, streaming_test_stub\n.weak _ZN7CWanted15AreArmyRequiredEv\n.set _ZN7CWanted15AreArmyRequiredEv, streaming_test_stub\n.weak _ZN7CWanted15AreSwatRequiredEv\n.set _ZN7CWanted15AreSwatRequiredEv, streaming_test_stub\n.weak _ZN7CWanted18NumOfHelisRequiredEv\n.set _ZN7CWanted18NumOfHelisRequiredEv, streaming_test_stub\n.weak _ZN8CCarCtrl20ChooseCarModelToLoadEi\n.set _ZN8CCarCtrl20ChooseCarModelToLoadEi, streaming_test_stub\n.weak _ZN8CFileMgr8OpenFileEPKcS1_\n.set _ZN8CFileMgr8OpenFileEPKcS1_, streaming_test_stub\n.weak _ZN8CFileMgr9CloseFileEy\n.set _ZN8CFileMgr9CloseFileEy, streaming_test_stub\n.weak _ZN8CFileMgr9ReadBytesEyPci\n.set _ZN8CFileMgr9ReadBytesEyPci, streaming_test_stub\n.weak _ZN9CColStore10AddColSlotEPKc\n.set _ZN9CColStore10AddColSlotEPKc, streaming_test_stub\n.weak _ZN9CColStore11FindColSlotEPKc\n.set _ZN9CColStore11FindColSlotEPKc, streaming_test_stub\n.weak _ZN9CColStore13LoadCollisionE7CVectorb\n.set _ZN9CColStore13LoadCollisionE7CVectorb, streaming_test_stub\n.weak _ZN9CColStore24AddCollisionNeededAtPosnERK7CVector\n.set _ZN9CColStore24AddCollisionNeededAtPosnERK7CVector, streaming_test_stub\n.weak _ZN9CColStore25EnsureCollisionIsInMemoryERK7CVector\n.set _ZN9CColStore25EnsureCollisionIsInMemoryERK7CVector, streaming_test_stub\n.weak _ZN9CColStore7LoadColEiPhi\n.set _ZN9CColStore7LoadColEiPhi, streaming_test_stub\n.weak _ZN9CColStore9RemoveColEi\n.set _ZN9CColStore9RemoveColEi, streaming_test_stub\n.weak _ZN9CGangWars32TellStreamingWhichGangsAreNeededEPi\n.set _ZN9CGangWars32TellStreamingWhichGangsAreNeededEPi, streaming_test_stub\n.weak _ZN9CIplStore10AddIplSlotEPKc\n.set _ZN9CIplStore10AddIplSlotEPKc, streaming_test_stub\n.weak _ZN9CIplStore11FindIplSlotEPKc\n.set _ZN9CIplStore11FindIplSlotEPKc, streaming_test_stub\n.weak _ZN9CIplStore19AddIplsNeededAtPosnERK7CVector\n.set _ZN9CIplStore19AddIplsNeededAtPosnERK7CVector, streaming_test_stub\n.weak _ZN9CIplStore21EnsureIplsAreInMemoryERK7CVector\n.set _ZN9CIplStore21EnsureIplsAreInMemoryERK7CVector, streaming_test_stub\n.weak _ZN9CIplStore7LoadIplEiPhi\n.set _ZN9CIplStore7LoadIplEiPhi, streaming_test_stub\n.weak _ZN9CIplStore8LoadIplsE7CVectorb\n.set _ZN9CIplStore8LoadIplsE7CVectorb, streaming_test_stub\n.weak _ZN9CIplStore9RemoveIplEi\n.set _ZN9CIplStore9RemoveIplEi, streaming_test_stub\n.weak _ZN9CPathFind16LoadPathFindDataEP8RwStreami\n.set _ZN9CPathFind16LoadPathFindDataEP8RwStreami, streaming_test_stub\n.weak _ZN9CPathFind17IsWaterNodeNearbyE7CVectorf\n.set _ZN9CPathFind17IsWaterNodeNearbyE7CVectorf, streaming_test_stub\n.weak _ZN9CPathFind18UnLoadPathFindDataEi\n.set _ZN9CPathFind18UnLoadPathFindDataEi, streaming_test_stub\n.weak _ZN9CPathFind21LoadSceneForPathNodesE7CVector\n.set _ZN9CPathFind21LoadSceneForPathNodesE7CVector, streaming_test_stub\n.weak _ZN9CPopCycle27PickARandomGroupOfOtherPedsEv\n.set _ZN9CPopCycle27PickARandomGroupOfOtherPedsEv, streaming_test_stub\n.weak _ZN9CPopCycle30IsPedAppropriateForCurrentZoneEi\n.set _ZN9CPopCycle30IsPedAppropriateForCurrentZoneEi, streaming_test_stub\n.weak _ZN9CPopCycle33PickPedMIToStreamInForCurrentZoneEv\n.set _ZN9CPopCycle33PickPedMIToStreamInForCurrentZoneEv, streaming_test_stub\n.weak _ZN9CRenderer21ShouldModelBeStreamedEP7CEntityRK7CVectorf\n.set _ZN9CRenderer21ShouldModelBeStreamedEP7CEntityRK7CVectorf, streaming_test_stub\n.weak _ZN9CTheZones11GetZoneInfoEPK7CVectorPP5CZone\n.set _ZN9CTheZones11GetZoneInfoEPK7CVectorPP5CZone, streaming_test_stub\n.weak _ZN9CTheZones20GetLevelFromPositionEPK7CVector\n.set _ZN9CTheZones20GetLevelFromPositionEPK7CVector, streaming_test_stub\n.weak _ZN9CTxdStore10AddTxdSlotEPKcS1_b\n.set _ZN9CTxdStore10AddTxdSlotEPKcS1_b, streaming_test_stub\n.weak _ZN9CTxdStore11FindTxdSlotEPKc\n.set _ZN9CTxdStore11FindTxdSlotEPKc, streaming_test_stub\n.weak _ZN9CTxdStore13FinishLoadTxdEiP8RwStream\n.set _ZN9CTxdStore13FinishLoadTxdEiP8RwStream, streaming_test_stub\n.weak _ZN9CTxdStore13SetCurrentTxdEiPKc\n.set _ZN9CTxdStore13SetCurrentTxdEiPKc, streaming_test_stub\n.weak _ZN9CTxdStore22RemoveRefWithoutDeleteEi\n.set _ZN9CTxdStore22RemoveRefWithoutDeleteEi, streaming_test_stub\n.weak _ZN9CTxdStore6AddRefEi\n.set _ZN9CTxdStore6AddRefEi, streaming_test_stub\n.weak _ZN9CTxdStore9RemoveTxdEi\n.set _ZN9CTxdStore9RemoveTxdEi, streaming_test_stub\n.weak _ZNK17CVehicleModelInfo18CLinkedUpgradeList16FindOtherUpgradeEs\n.set _ZNK17CVehicleModelInfo18CLinkedUpgradeList16FindOtherUpgradeEs, streaming_test_stub\n.weak _ZNK4CPed8IsPlayerEv\n.set _ZNK4CPed8IsPlayerEv, streaming_test_stub\n.weak strtod\n.set strtod, streaming_test_stub\n.bss\n.globl streaming_test_data\nstreaming_test_data: .zero 1048576\n.weak FadeDistMult\n.set FadeDistMult, streaming_test_data+0\n.weak MI_HARVESTERBODYPART1\n.set MI_HARVESTERBODYPART1, streaming_test_data+4096\n.weak MI_HARVESTERBODYPART2\n.set MI_HARVESTERBODYPART2, streaming_test_data+8192\n.weak MI_HARVESTERBODYPART3\n.set MI_HARVESTERBODYPART3, streaming_test_data+12288\n.weak MI_HARVESTERBODYPART4\n.set MI_HARVESTERBODYPART4, streaming_test_data+16384\n.weak RwEngineInstance\n.set RwEngineInstance, streaming_test_data+20480\n.weak TheCamera\n.set TheCamera, streaming_test_data+24576\n.weak ThePaths\n.set ThePaths, streaming_test_data+28672\n.weak _ZN11CPopulation11m_CarGroupsE\n.set _ZN11CPopulation11m_CarGroupsE, streaming_test_data+36864\n.weak _ZN11CPopulation11m_PedGroupsE\n.set _ZN11CPopulation11m_PedGroupsE, streaming_test_data+40960\n.weak _ZN11CPopulation13m_LoadedBoatsE\n.set _ZN11CPopulation13m_LoadedBoatsE, streaming_test_data+45056\n.weak _ZN11CPopulation16CurrentWorldZoneE\n.set _ZN11CPopulation16CurrentWorldZoneE, streaming_test_data+49152\n.weak _ZN11CPopulation16m_LoadedGangCarsE\n.set _ZN11CPopulation16m_LoadedGangCarsE, streaming_test_data+53248\n.weak _ZN11CPopulation17m_nNumCarsInGroupE\n.set _ZN11CPopulation17m_nNumCarsInGroupE, streaming_test_data+57344\n.weak _ZN11CPopulation17m_nNumPedsInGroupE\n.set _ZN11CPopulation17m_nNumPedsInGroupE, streaming_test_data+61440\n.weak _ZN11CPopulation18m_TranslationArrayE\n.set _ZN11CPopulation18m_TranslationArrayE, streaming_test_data+65536\n.weak _ZN11CPopulation23m_AppropriateLoadedCarsE\n.set _ZN11CPopulation23m_AppropriateLoadedCarsE, streaming_test_data+69632\n.weak _ZN11CPopulation25m_InAppropriateLoadedCarsE\n.set _ZN11CPopulation25m_InAppropriateLoadedCarsE, streaming_test_data+73728\n.weak _ZN11CTheScripts15StreamedScriptsE\n.set _ZN11CTheScripts15StreamedScriptsE, streaming_test_data+77824\n.weak _ZN12CAnimManager14ms_aAnimBlocksE\n.set _ZN12CAnimManager14ms_aAnimBlocksE, streaming_test_data+81920\n.weak _ZN12CCutsceneMgr21ms_cutsceneProcessingE\n.set _ZN12CCutsceneMgr21ms_cutsceneProcessingE, streaming_test_data+86016\n.weak _ZN12CPostEffects12m_bRadiosityE\n.set _ZN12CPostEffects12m_bRadiosityE, streaming_test_data+90112\n.weak _ZN12CPostEffects18m_colourTopVOffsetE\n.set _ZN12CPostEffects18m_colourTopVOffsetE, streaming_test_data+94208\n.weak _ZN12CPostEffects19m_colourLeftUOffsetE\n.set _ZN12CPostEffects19m_colourLeftUOffsetE, streaming_test_data+98304\n.weak _ZN12CPostEffects20m_colourRightUOffsetE\n.set _ZN12CPostEffects20m_colourRightUOffsetE, streaming_test_data+102400\n.weak _ZN12CPostEffects21m_colourBottomVOffsetE\n.set _ZN12CPostEffects21m_colourBottomVOffsetE, streaming_test_data+106496\n.weak _ZN12CPostEffects26SCREEN_EXTRA_MULT_BASE_CAPE\n.set _ZN12CPostEffects26SCREEN_EXTRA_MULT_BASE_CAPE, streaming_test_data+110592\n.weak _ZN12CPostEffects27SCREEN_EXTRA_MULT_BASE_MULTE\n.set _ZN12CPostEffects27SCREEN_EXTRA_MULT_BASE_MULTE, streaming_test_data+114688\n.weak _ZN12CPostEffects29SCREEN_EXTRA_MULT_CHANGE_RATEE\n.set _ZN12CPostEffects29SCREEN_EXTRA_MULT_CHANGE_RATEE, streaming_test_data+118784\n.weak _ZN14CLoadingScreen9m_bActiveE\n.set _ZN14CLoadingScreen9m_bActiveE, streaming_test_data+122880\n.weak _ZN17CVehicleModelInfo17ms_linkedUpgradesE\n.set _ZN17CVehicleModelInfo17ms_linkedUpgradesE, streaming_test_data+126976\n.weak _ZN5CGame8currAreaE\n.set _ZN5CGame8currAreaE, streaming_test_data+131072\n.weak _ZN6CCheat15m_aCheatsActiveE\n.set _ZN6CCheat15m_aCheatsActiveE, streaming_test_data+135168\n.weak _ZN6CPools11ms_pPedPoolE\n.set _ZN6CPools11ms_pPedPoolE, streaming_test_data+139264\n.weak _ZN6CPools13ms_pDummyPoolE\n.set _ZN6CPools13ms_pDummyPoolE, streaming_test_data+143360\n.weak _ZN6CPools14ms_pObjectPoolE\n.set _ZN6CPools14ms_pObjectPoolE, streaming_test_data+147456\n.weak _ZN6CPools16ms_pBuildingPoolE\n.set _ZN6CPools16ms_pBuildingPoolE, streaming_test_data+151552\n.weak _ZN6CTimer11m_CodePauseE\n.set _ZN6CTimer11m_CodePauseE, streaming_test_data+155648\n.weak _ZN6CTimer11m_UserPauseE\n.set _ZN6CTimer11m_UserPauseE, streaming_test_data+159744\n.weak _ZN6CTimer14m_FrameCounterE\n.set _ZN6CTimer14m_FrameCounterE, streaming_test_data+163840\n.weak _ZN6CTimer22m_snTimeInMillisecondsE\n.set _ZN6CTimer22m_snTimeInMillisecondsE, streaming_test_data+167936\n.weak _ZN6CWorld11ms_aSectorsE\n.set _ZN6CWorld11ms_aSectorsE, streaming_test_data+172032\n.weak _ZN6CWorld15ms_aLodPtrListsE\n.set _ZN6CWorld15ms_aLodPtrListsE, streaming_test_data+176128\n.weak _ZN6CWorld17ms_aRepeatSectorsE\n.set _ZN6CWorld17ms_aRepeatSectorsE, streaming_test_data+180224\n.weak _ZN6CWorld19ms_nCurrentScanCodeE\n.set _ZN6CWorld19ms_nCurrentScanCodeE, streaming_test_data+184320\n.weak _ZN6CWorld7PlayersE\n.set _ZN6CWorld7PlayersE, streaming_test_data+188416\n.weak _ZN7CWanted30bUseNewsHeliInAdditionToPoliceE\n.set _ZN7CWanted30bUseNewsHeliInAdditionToPoliceE, streaming_test_data+192512\n.weak _ZN8CFileMgr12ms_dualLayerE\n.set _ZN8CFileMgr12ms_dualLayerE, streaming_test_data+196608\n.weak _ZN8CFileMgr13ms_layerStartE\n.set _ZN8CFileMgr13ms_layerStartE, streaming_test_data+200704\n.weak _ZN8CWeather13WeatherRegionE\n.set _ZN8CWeather13WeatherRegionE, streaming_test_data+204800\n.weak _ZN9CPopCycle15m_pCurrZoneInfoE\n.set _ZN9CPopCycle15m_pCurrZoneInfoE, streaming_test_data+208896\n.weak _ZN9CPopCycle16m_nPercTypeGroupE\n.set _ZN9CPopCycle16m_nPercTypeGroupE, streaming_test_data+212992\n.weak _ZN9CPopCycle17m_NumDealers_PedsE\n.set _ZN9CPopCycle17m_NumDealers_PedsE, streaming_test_data+217088\n.weak _ZN9CPopCycle19m_nCurrentTimeIndexE\n.set _ZN9CPopCycle19m_nCurrentTimeIndexE, streaming_test_data+221184\n.weak _ZN9CPopCycle20m_nCurrentTimeOfWeekE\n.set _ZN9CPopCycle20m_nCurrentTimeOfWeekE, streaming_test_data+225280\n.weak _ZN9CRenderer16ms_fFarClipPlaneE\n.set _ZN9CRenderer16ms_fFarClipPlaneE, streaming_test_data+229376\n.weak _ZN9CRenderer17m_loadingPriorityE\n.set _ZN9CRenderer17m_loadingPriorityE, streaming_test_data+233472\n.weak _ZN9CRenderer18ms_lowLodDistScaleE\n.set _ZN9CRenderer18ms_lowLodDistScaleE, streaming_test_data+237568\n.weak _ZN9CRenderer24ms_bRenderOutsideTunnelsE\n.set _ZN9CRenderer24ms_bRenderOutsideTunnelsE, streaming_test_data+241664\n.weak _ZN9CTheZones11m_CurrLevelE\n.set _ZN9CTheZones11m_CurrLevelE, streaming_test_data+245760\n.weak _ZN9CTxdStore11ms_pTxdPoolE\n.set _ZN9CTxdStore11ms_pTxdPoolE, streaming_test_data+249856\n.weak _rpUVAnimDictSchema\n.set _rpUVAnimDictSchema, streaming_test_data+253952\n.weak bDontBuildPaths\n.set bDontBuildPaths, streaming_test_data+258048\n.weak bLoadingScene\n.set bLoadingScene, streaming_test_data+262144\n.weak gCdImageNames\n.set gCdImageNames, streaming_test_data+266240\n.weak gMobileMenu\n.set gMobileMenu, streaming_test_data+270336\n.weak gModelInfoAccelerator\n.set gModelInfoAccelerator, streaming_test_data+274432\n.weak gString\n.set gString, streaming_test_data+278528\n.weak g_LoadMonitor\n.set g_LoadMonitor, streaming_test_data+282624\n.weak modelForceColorAlpha\n.set modelForceColorAlpha, streaming_test_data+286720\n.weak modelNightBoost\n.set modelNightBoost, streaming_test_data+290816\n.weak renderQueue\n.set renderQueue, streaming_test_data+294912\n.text");


asm(".weak _ZN14CBaseModelInfoC1Ev\n.set _ZN14CBaseModelInfoC1Ev, streaming_test_stub\n"
    ".weak _ZN14CBaseModelInfoC2Ev\n.set _ZN14CBaseModelInfoC2Ev, streaming_test_stub\n"
    ".weak _ZN14CBaseModelInfo20AsAtomicModelInfoPtrEv\n.set _ZN14CBaseModelInfo20AsAtomicModelInfoPtrEv, streaming_test_stub\n"
    ".weak _ZN14CBaseModelInfo26AsDamageAtomicModelInfoPtrEv\n.set _ZN14CBaseModelInfo26AsDamageAtomicModelInfoPtrEv, streaming_test_stub\n"
    ".weak _ZN14CBaseModelInfo23AsLodAtomicModelInfoPtrEv\n.set _ZN14CBaseModelInfo23AsLodAtomicModelInfoPtrEv, streaming_test_stub\n"
    ".weak _ZN14CBaseModelInfo11GetTimeInfoEv\n.set _ZN14CBaseModelInfo11GetTimeInfoEv, streaming_test_stub\n"
    ".weak _ZN14CBaseModelInfo4InitEv\n.set _ZN14CBaseModelInfo4InitEv, streaming_test_stub\n"
    ".weak _ZN14CBaseModelInfo8ShutdownEv\n.set _ZN14CBaseModelInfo8ShutdownEv, streaming_test_stub\n"
    ".weak _ZN14CBaseModelInfo11SetAnimFileEPKc\n.set _ZN14CBaseModelInfo11SetAnimFileEPKc, streaming_test_stub\n"
    ".weak _ZN14CBaseModelInfo20ConvertAnimFileIndexEv\n.set _ZN14CBaseModelInfo20ConvertAnimFileIndexEv, streaming_test_stub\n"
    ".weak _ZTI14CBaseModelInfo\n.set _ZTI14CBaseModelInfo, streaming_test_data+1040000\n");

// CModelInfo::ms_modelInfoPtrs is stubbed data above; the test
// reaches it through this declaration (same mangled name).
class CModelInfo {
public:
    static CBaseModelInfo* ms_modelInfoPtrs[20000];
};

CBaseModelInfo* CModelInfo::ms_modelInfoPtrs[20000];

namespace {

class FakeModelInfo : public CBaseModelInfo {
public:
    uint8 type = 1;
    uint8 GetModelType() override { return type; }
    void DeleteRwObject() override {}
    int32 GetRwModelType() override { return 1; }
    RwObject* CreateInstance() override { return nullptr; }
    RwObject* CreateInstance(RwMatrixTag*) override { return nullptr; }
    u_native GetAnimFileIndex() override {
        return static_cast<u_native>(-1);
    }
};

FakeModelInfo g_fake[20000];

void ResetStreaming() {
    for (int32 i = 0; i < 26316; ++i)
        CStreaming::ms_aInfoForModel[i].Init();
    CStreamingInfo::ms_pArrayBase = CStreaming::ms_aInfoForModel;
    CStreaming::ms_pStartLoadedList = &CStreaming::ms_aInfoForModel[26312];
    CStreaming::ms_pEndLoadedList = &CStreaming::ms_aInfoForModel[26313];
    CStreaming::ms_pStartRequestedList =
        &CStreaming::ms_aInfoForModel[26314];
    CStreaming::ms_pEndRequestedList = &CStreaming::ms_aInfoForModel[26315];
    CStreaming::ms_pStartLoadedList->m_nextIndex = 26313;
    CStreaming::ms_pEndLoadedList->m_prevIndex = 26312;
    CStreaming::ms_pStartRequestedList->m_nextIndex = 26315;
    CStreaming::ms_pEndRequestedList->m_prevIndex = 26314;
    CStreaming::ms_numModelsRequested = 0;
    CStreaming::ms_numPriorityRequests = 0;
    CStreaming::ms_memoryUsed = 0;
    CStreaming::ms_numPedsLoaded = 0;
    for (int32& model : CStreaming::ms_pedsLoaded)
        model = -1;
    for (int32 i = 0; i < 20000; ++i) {
        g_fake[i].type = 1;
        g_fake[i].m_numRefs = 0;
        g_fake[i].m_txdIndex = -1;
        g_fake[i].m_pRwObject = nullptr;
        CModelInfo::ms_modelInfoPtrs[i] = &g_fake[i];
    }
}

int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                  \
        }                                                               \
    } while (0)

} // namespace

int main() {
    // CStreamingInfo list primitives + CD position maths.
    ResetStreaming();
    CStreaming::ms_files[2].m_lsn = 100;
    auto& info = CStreaming::ms_aInfoForModel[10];
    info.m_image = 2;
    info.SetCdPosnAndSize(50, 7);
    uint32 posn = 0, size = 0;
    CHECK(info.GetCdPosnAndSize(posn, size));
    CHECK(posn == 150 && size == 7);
    CHECK(info.GetCdPosn() == 150 && info.GetCdSize() == 7);
    auto& empty = CStreaming::ms_aInfoForModel[11];
    posn = 123;
    CHECK(!empty.GetCdPosnAndSize(posn, size));
    CHECK(posn == 123); // untouched on failure (TERAMATI)

    // RequestModel: DFF goes to the requested list, TXD is
    // immediately "loaded" (mobile quirk).
    ResetStreaming();
    CStreaming::RequestModel(100, STREAMING_PRIORITY_REQUEST);
    CHECK(CStreaming::ms_aInfoForModel[100].m_status ==
          STREAMING_STATUS_REQUESTED);
    CHECK(CStreaming::ms_numModelsRequested == 1);
    CHECK(CStreaming::ms_aInfoForModel[100].InList());
    CStreaming::RequestModel(100, STREAMING_DONT_REMOVE);
    CHECK(CStreaming::ms_numPriorityRequests == 1);
    CHECK(CStreaming::ms_numModelsRequested == 1);
    CStreaming::RequestModel(20000, 0);
    CHECK(CStreaming::ms_aInfoForModel[20000].m_status ==
          STREAMING_STATUS_LOADED);
    CHECK(CStreaming::ms_numModelsRequested == 1);

    // PurgeRequestList drops flagless requests only.
    ResetStreaming();
    CStreaming::RequestModel(100, 0);
    CStreaming::RequestModel(101, STREAMING_GAME_REQUIRED);
    CStreaming::PurgeRequestList();
    CHECK(CStreaming::ms_aInfoForModel[100].m_status ==
          STREAMING_STATUS_NOT_LOADED);
    CHECK(CStreaming::ms_aInfoForModel[101].m_status ==
          STREAMING_STATUS_REQUESTED);
    CHECK(CStreaming::ms_numModelsRequested == 1);

    // RemoveModel on a loaded model refunds memory and unlinks.
    ResetStreaming();
    auto& loaded = CStreaming::ms_aInfoForModel[100];
    loaded.m_status = STREAMING_STATUS_LOADED;
    loaded.m_cdSize = 3;
    loaded.AddToList(CStreaming::ms_pStartLoadedList);
    CStreaming::ms_memoryUsed = 3 << 11;
    CStreaming::RemoveModel(100);
    CHECK(loaded.m_status == STREAMING_STATUS_NOT_LOADED);
    CHECK(CStreaming::ms_memoryUsed == 0);
    CHECK(!loaded.InList());

    // SetModelIsDeletable: clears the game-required bit; the
    // early return is gated on the MISSION bit (TERAMATI
    // 0x3990B0 tbnz flags, #2), so a loaded model joins the
    // loaded list on the first call.
    ResetStreaming();
    auto& del = CStreaming::ms_aInfoForModel[100];
    del.m_status = STREAMING_STATUS_LOADED;
    del.m_flags = STREAMING_GAME_REQUIRED;
    CStreaming::SetModelIsDeletable(100);
    CHECK(!(del.m_flags & STREAMING_GAME_REQUIRED));
    CHECK(del.InList());
    CStreaming::SetModelIsDeletable(100);
    CHECK(del.InList()); // idempotent while loaded
    ResetStreaming();
    del.m_status = STREAMING_STATUS_LOADED;
    del.m_flags = STREAMING_GAME_REQUIRED |
                  STREAMING_MISSION_REQUIRED;
    CStreaming::SetModelIsDeletable(100);
    CHECK(!(del.m_flags & STREAMING_GAME_REQUIRED));
    CHECK(!del.InList()); // mission bit set: early return

    // ClearFlagForAll + ClearSlots.
    ResetStreaming();
    CStreaming::ms_aInfoForModel[5].m_flags = 0x3F;
    CStreaming::ClearFlagForAll(STREAMING_NOFADE);
    CHECK(CStreaming::ms_aInfoForModel[5].m_flags == 0x1F);
    CStreaming::ms_pedsLoaded[0] = 100;
    CStreaming::ms_pedsLoaded[1] = -1;
    CStreaming::ms_numPedsLoaded = 2;
    CStreaming::ClearSlots(2);
    CHECK(CStreaming::ms_pedsLoaded[0] == -1);
    CHECK(CStreaming::ms_numPedsLoaded == 1); // only occupied slots decrement

    // Special chars are DFF slots at +290.
    ResetStreaming();
    CStreaming::ms_aInfoForModel[290].m_status = STREAMING_STATUS_LOADED;
    CHECK(CStreaming::HasSpecialCharLoaded(0));
    CHECK(!CStreaming::HasSpecialCharLoaded(1));

    // Default cop/cab selection.
    ResetStreaming();
    CHECK(CStreaming::GetDefaultCopModel() == -1);
    CStreaming::ms_aInfoForModel[280].m_status = STREAMING_STATUS_LOADED;
    CHECK(CStreaming::GetDefaultCopModel() == 280);
    CHECK(CStreaming::GetDefaultCopCarModel(0) == -1);
    CStreaming::ms_aInfoForModel[596].m_status = STREAMING_STATUS_LOADED;
    CHECK(CStreaming::GetDefaultCopCarModel(0) == 596);

    // Car removal predicates.
    ResetStreaming();
    auto& car = CStreaming::ms_aInfoForModel[400];
    car.m_status = STREAMING_STATUS_LOADED;
    CHECK(CStreaming::CarIsCandateForRemoval(400));
    car.m_flags = STREAMING_GAME_REQUIRED;
    CHECK(!CStreaming::CarIsCandateForRemoval(400));
    CHECK(!CStreaming::WeAreTryingToPhaseVehicleOut(400));
    car.m_nextIndex = 5;
    CHECK(CStreaming::WeAreTryingToPhaseVehicleOut(400));

    // AddImageToList: full table returns 0 (quirk).
    ResetStreaming();
    for (auto& file : CStreaming::ms_files)
        file.m_name[0] = 'x';
    CHECK(CStreaming::AddImageToList("NEW.IMG", true) == 0);

    // RequestFile dedupes an identical registration.
    ResetStreaming();
    CStreaming::RequestFile(26230, 1000, 5, 1, 0);
    CHECK(CStreaming::ms_aInfoForModel[26230].m_status ==
          STREAMING_STATUS_REQUESTED);
    CHECK(CStreaming::ms_numModelsRequested == 1);
    CStreaming::RequestFile(26230, 1000, 5, 1, 0);
    CHECK(CStreaming::ms_numModelsRequested == 1);

    // GetNextFileOnCd picks the earliest requested file at/after
    // the position, wrapping to the earliest overall.
    ResetStreaming();
    for (int32 model : {100, 101}) {
        auto& entry = CStreaming::ms_aInfoForModel[model];
        entry.m_cdSize = 1;
        CStreaming::RequestModel(model, 0);
    }
    CStreaming::ms_aInfoForModel[100].m_cdPosn = 500;
    CStreaming::ms_aInfoForModel[101].m_cdPosn = 300;
    CHECK(CStreaming::GetNextFileOnCd(0, false) == 101);
    CHECK(CStreaming::GetNextFileOnCd(400, false) == 100);
    CHECK(CStreaming::GetNextFileOnCd(600, false) == 101);

    if (failures == 0)
        std::printf("test_streaming: all checks passed\n");
    return failures ? 1 : 0;
}
