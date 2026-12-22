#include "Streaming.h"

#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <strings.h>

#include "../ModelInfo/BaseModelInfo.h" // CBaseModelInfo, CCamera/TheCamera
#include "Clock.h"                      // CClock, CCheat
#include "KeyGen.h"                     // CKeyGen
#include "MemoryMgr.h"                  // CMemoryMgr
#include "Timer.h"                      // CTimer

// CStreaming bodies; see Streaming.h for the symbol map.
// External dependencies not yet reversed in this repo are
// declared minimally below with their original mangled names
// (asm labels, TERAMATI via PLT/GOT) so they neither collide
// with placeholder declarations in other TUs nor pre-empt the
// real headers when those classes land. Field accesses into
// not-yet-reversed classes stay offset-based; the field names
// for those offsets are BELUM TERBUKTI where noted.
//
// Model-id ranges (TERAMATI from the comparisons in this TU):
//   DFF models      0 .. 19999 (special chars at 290+)
//   TXD             20000 .. 24999 (5000)
//   COL             25000 .. 25254 (255)
//   IPL             25255 .. 25510 (256)
//   DAT (paths)     25511 .. 25574 (64)
//   IFP (anims)     25575 .. 25754 (180)
//   RRR (car rec)   25755 .. 26229 (475)
//   SCM (scripts)   26230 .. 26315 (86)
// The block names are INFERENSI from which store each range is
// handed to in ConvertBufferToObject/RemoveModel; the numeric
// boundaries are TERAMATI.

namespace {

// Model-id block boundaries (see header note above).
constexpr int32 kTxdBase = 20000;
constexpr int32 kColBase = 25000;
constexpr int32 kIplBase = 25255;
constexpr int32 kDatBase = 25511;
constexpr int32 kIfpBase = 25575;
constexpr int32 kRrrBase = 25755;
constexpr int32 kScmBase = 26230;
constexpr int32 kTotalModels = 26316;

// Index of an info entry in ms_aInfoForModel. The original
// computes this as (info - ms_aInfoForModel) with the int16
// list-index arithmetic in CStreamingInfo; here it is a plain
// pointer difference (same result for in-array entries).
int32 ModelIndex(const CStreamingInfo* info) {
    return static_cast<int32>(info - CStreaming::ms_aInfoForModel);
}

// Offset access into not-yet-reversed structs.
template <typename T>
T& At(void* base, std::ptrdiff_t offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<uintptr_t>(base) + offset);
}
template <typename T>
T& At(const void* base, std::ptrdiff_t offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<uintptr_t>(base) +
                                 offset);
}

} // namespace

// --- Minimal redeclaration matching ModelInfo.h (see
// Streaming.h conflict note): _ZN10CModelInfo16ms_modelInfoPtrsE
// @ 0xB666E0.
class CModelInfo {
public:
    static CBaseModelInfo* ms_modelInfoPtrs[20000];
};

// --- File-scope globals from streaming.cpp (TERAMATI nm) ---
// asm label _ZL asli: adapter dua-sisi mengacu
// rev__ZL15gGta3ImageIndex; tanpa label simbol polos ini
// tidak terjangkau nama itu (kelas gDefaultFindCB wave32).
int32 gGta3ImageIndex asm("_ZL15gGta3ImageIndex"); // 0x972E24
bool gGenerateCopsOnBikes;          // 0x972E28
bool gDisableCopsOnBikes asm("_ZL19gDisableCopsOnBikes"); // 0x972E2C
int32 gTimeBeforeChangeVehicles;    // 0x972E30
void* gStreamingStream;             // 0x972E40 (RwStream*)
bool gbForceLayerRead asm("_ZL16gbForceLayerRead"); // 0x972E80
CLink<CEntity*>* pCurrentRenderLink; // 0x972E98
int32 timeBeforeNextLoad;           // 0x972EA4 (file-scope; the
                                    // StreamVehiclesAndPeds static
                                    // of the same name is separate)
int32 timeBeforeNextGangLoad;       // 0x972EA8
int32 CurrentGangMemberToLoad;      // 0x972EAC
bool bLoadVehiclesWhenLoadingScene
    asm("_ZL29bLoadVehiclesWhenLoadingScene") = true; // 0x85EBE0
CStreamingInfo** sorted;            // 0x972E88
int32 numberOfEntries;              // 0x972E90
bool hasSortError;                  // 0x972E94

// Default-model tables (.rodata, TERAMATI contents; indexed by
// CTheZones::m_CurrLevel, no bounds check in the original).
const int32 gCopList[5] = {283, 280, 281, 282, 284};       // 0x73E7F8
const int32 gCopCarList[5] = {599, 596, 597, 598, 523};    // 0x73E80C
const int32 gCabDriverList[6] = {262, 261, 220, 234, 182, 206}; // 0x73E820
const int32 gMedicList[4] = {-1, 274, 276, 275};           // 0x73E838
const int32 gAmbulanceList[4] = {-1, 416, 416, 416};       // 0x73E848
const int32 gFiremanList[4] = {-1, 277, 279, 278};         // 0x73E858
const int32 gFireEngineList[4] = {-1, 407, 407, 407};      // 0x73E868

// --- External globals (asm labels; addresses TERAMATI) ---
extern "C" {
extern char gString[] asm("gString");                   // 0xBC0CE8
extern void* RwEngineInstance asm("RwEngineInstance");  // 0x89A358
extern char gCdImageNames[][64] asm("gCdImageNames");   // (see GetModelCDName)
extern bool bLoadingScene asm("bLoadingScene");
extern bool bDontBuildPaths asm("bDontBuildPaths");
extern float CPostEffects_SCREEN_EXTRA_MULT_CHANGE_RATE
    asm("_ZN12CPostEffects29SCREEN_EXTRA_MULT_CHANGE_RATEE");
extern float CPostEffects_SCREEN_EXTRA_MULT_BASE_CAP
    asm("_ZN12CPostEffects26SCREEN_EXTRA_MULT_BASE_CAPE");
extern float CPostEffects_SCREEN_EXTRA_MULT_BASE_MULT
    asm("_ZN12CPostEffects27SCREEN_EXTRA_MULT_BASE_MULTE");
extern int32 CPostEffects_m_colourLeftUOffset
    asm("_ZN12CPostEffects19m_colourLeftUOffsetE");
extern int32 CPostEffects_m_colourRightUOffset
    asm("_ZN12CPostEffects20m_colourRightUOffsetE");
extern int32 CPostEffects_m_colourTopVOffset
    asm("_ZN12CPostEffects18m_colourTopVOffsetE");
extern int32 CPostEffects_m_colourBottomVOffset
    asm("_ZN12CPostEffects21m_colourBottomVOffsetE");
extern bool CPostEffects_m_bRadiosity asm("_ZN12CPostEffects12m_bRadiosityE");
extern int32 CTheZones_m_CurrLevel asm("_ZN9CTheZones11m_CurrLevelE");
extern bool CRenderer_m_loadingPriority
    asm("_ZN9CRenderer17m_loadingPriorityE");
extern float CRenderer_ms_lowLodDistScale
    asm("_ZN9CRenderer18ms_lowLodDistScaleE");
extern float CRenderer_ms_fFarClipPlane
    asm("_ZN9CRenderer16ms_fFarClipPlaneE");
extern bool CRenderer_ms_bRenderOutsideTunnels
    asm("_ZN9CRenderer24ms_bRenderOutsideTunnelsE");
extern int32 CGame_currArea asm("_ZN5CGame8currAreaE");
extern uint16 CWorld_ms_nCurrentScanCode
    asm("_ZN6CWorld19ms_nCurrentScanCodeE");
extern uint8 CWorld_ms_aSectors[] asm("_ZN6CWorld11ms_aSectorsE");
extern uint8 CWorld_ms_aRepeatSectors[]
    asm("_ZN6CWorld17ms_aRepeatSectorsE");
extern uint8 CWorld_ms_aLodPtrLists[] asm("_ZN6CWorld15ms_aLodPtrListsE");
extern uint8 CWorld_Players[] asm("_ZN6CWorld7PlayersE");
extern uint8 CPopulation_m_CarGroups[]
    asm("_ZN11CPopulation11m_CarGroupsE");
extern uint8 CPopulation_m_PedGroups[]
    asm("_ZN11CPopulation11m_PedGroupsE");
extern int32 CPopulation_m_nNumCarsInGroup[]
    asm("_ZN11CPopulation17m_nNumCarsInGroupE");
extern int32 CPopulation_m_nNumPedsInGroup[]
    asm("_ZN11CPopulation17m_nNumPedsInGroupE");
extern uint8 CPopulation_m_AppropriateLoadedCars[]
    asm("_ZN11CPopulation23m_AppropriateLoadedCarsE");
extern uint8 CPopulation_m_InAppropriateLoadedCars[]
    asm("_ZN11CPopulation25m_InAppropriateLoadedCarsE");
extern uint8 CPopulation_m_LoadedBoats[]
    asm("_ZN11CPopulation13m_LoadedBoatsE");
extern uint8 CPopulation_m_LoadedGangCars[]
    asm("_ZN11CPopulation16m_LoadedGangCarsE");
extern int32 CPopulation_m_TranslationArray[]
    asm("_ZN11CPopulation18m_TranslationArrayE");
extern int32 CPopulation_CurrentWorldZone
    asm("_ZN11CPopulation16CurrentWorldZoneE");
extern void* CPopCycle_m_pCurrZoneInfo
    asm("_ZN9CPopCycle15m_pCurrZoneInfoE");
extern int32 CPopCycle_m_nCurrentTimeOfWeek
    asm("_ZN9CPopCycle20m_nCurrentTimeOfWeekE");
extern int32 CPopCycle_m_nPercGang asm("_ZN9CPopCycle11m_nPercGangE");
extern float CPopCycle_m_NumDealers_Peds
    asm("_ZN9CPopCycle17m_NumDealers_PedsE");
extern int32 CPopCycle_m_nPercTypeGroup
    asm("_ZN9CPopCycle16m_nPercTypeGroupE");
extern int32 CPopCycle_m_nCurrentTimeIndex
    asm("_ZN9CPopCycle19m_nCurrentTimeIndexE");
extern uint8 CTheScripts_StreamedScripts[]
    asm("_ZN11CTheScripts15StreamedScriptsE");
extern bool CCutsceneMgr_ms_cutsceneProcessing
    asm("_ZN12CCutsceneMgr21ms_cutsceneProcessingE");
extern bool CLoadingScreen_m_bActive
    asm("_ZN14CLoadingScreen9m_bActiveE");
extern void* CTxdStore_ms_pTxdPool asm("_ZN9CTxdStore11ms_pTxdPoolE");
extern void* CPools_ms_pBuildingPool
    asm("_ZN6CPools16ms_pBuildingPoolE");
extern void* CPools_ms_pObjectPool asm("_ZN6CPools14ms_pObjectPoolE");
extern void* CPools_ms_pDummyPool asm("_ZN6CPools13ms_pDummyPoolE");
extern void* CPools_ms_pPedPool asm("_ZN6CPools11ms_pPedPoolE");
extern uint8 CAnimManager_ms_aAnimBlocks[]
    asm("_ZN12CAnimManager14ms_aAnimBlocksE");
extern uint8 CVehicleModelInfo_ms_linkedUpgrades[]
    asm("_ZN17CVehicleModelInfo17ms_linkedUpgradesE");
extern uint8 ThePaths[] asm("ThePaths");
extern bool CWanted_bUseNewsHeliInAdditionToPolice
    asm("_ZN7CWanted30bUseNewsHeliInAdditionToPoliceE");
extern int32 CWeather_WeatherRegion asm("_ZN8CWeather13WeatherRegionE");
extern int32 CFileMgr_ms_layerStart asm("_ZN8CFileMgr13ms_layerStartE");
extern int32 CFileMgr_ms_dualLayer asm("_ZN8CFileMgr12ms_dualLayerE");
extern uint8 gMobileMenu[] asm("gMobileMenu");
extern uint8 g_LoadMonitor[] asm("g_LoadMonitor");
extern uint8 renderQueue[] asm("renderQueue");
extern float FadeDistMult asm("FadeDistMult");
extern int32 MI_HARVESTERBODYPART1 asm("MI_HARVESTERBODYPART1");
extern int32 MI_HARVESTERBODYPART2 asm("MI_HARVESTERBODYPART2");
extern int32 MI_HARVESTERBODYPART3 asm("MI_HARVESTERBODYPART3");
extern int32 MI_HARVESTERBODYPART4 asm("MI_HARVESTERBODYPART4");
extern uint8 gModelInfoAccelerator[] asm("gModelInfoAccelerator");
} // extern "C"
// Definisi storage TU ini (audit adapter dua-sisi):
// sebelumnya hanya extern di semua TU, sehingga referensi
// rev mengikat objek libGTASA.so asli dan rev_<nama>
// adapter tidak ada. Ukuran/alamat/init symtab+.data asli
// persis (TERAMATI); .bss nol.
extern "C" bool bLoadingScene; // 0x972DE0 .bss

// --- External functions (asm labels; addresses TERAMATI) ---
extern "C" {
// CdStream layer (Core/CdStream.cpp, not yet reversed).
int32 CdStreamOpen(const char* name, bool bRegister)
    asm("_Z12CdStreamOpenPKcb");
int32 CdStreamRead(int32 channel, void* buffer, uint32 posn, uint32 size)
    asm("_Z12CdStreamReadiPvjj");
int32 CdStreamGetStatus(int32 channel) asm("_Z17CdStreamGetStatusi");
void CdStreamSync(int32 channel) asm("_Z12CdStreamSynci");
int32 CdStreamGetLastPosn() asm("_Z19CdStreamGetLastPosnv");
// Mobile OS layer.
uint32 OS_TimeMS() asm("_Z9OS_TimeMSv");
// OS_TimeAccurate is declared by Timer.h with C++ linkage
// (same mangled name _Z15OS_TimeAccuratev).
int32 OS_FileRead(void* file, void* buffer, int32 size)
    asm("_Z11OS_FileReadPvS_i");
void OS_MutexObtain(void* mutex) asm("_Z14OS_MutexObtainPv");
void OS_MutexRelease(void* mutex) asm("_Z15OS_MutexReleasePv");
bool IsLowSpecDevice() asm("_Z15IsLowSpecDevicev");
void Pump_SwapBuffers() asm("_Z16Pump_SwapBuffersv");
void emu_ArraysShareResource(uint8 arg) asm("_Z23emu_ArraysShareResourceh");
// RenderWare stream helpers.
struct RwStream;
struct RwChunkHeaderInfo;
int32 RwStreamClose(RwStream* stream, void* data)
    asm("_Z13RwStreamCloseP8RwStreamPv");
void* RwStreamReadChunkHeaderInfo(RwStream* stream, RwChunkHeaderInfo* info)
    asm("_Z27RwStreamReadChunkHeaderInfoP8RwStreamP17RwChunkHeaderInfo");
RwStream* _rwStreamInitialize(RwStream* stream, int32 a, int32 type,
                         int32 access, const void* data)
    asm("_Z19_rwStreamInitializeP8RwStreami12RwStreamType18RwStreamAccessTypePKv");
void RpClumpGtaCancelStream() asm("_Z22RpClumpGtaCancelStreamv");
struct RtDictSchema;
struct RtDict;
void* RtDictSchemaStreamReadDict(RtDictSchema* schema, RwStream* stream)
    asm("_Z26RtDictSchemaStreamReadDictP12RtDictSchemaP8RwStream");
void RtDictSchemaSetCurrentDict(RtDictSchema* schema, RtDict* dict)
    asm("_Z26RtDictSchemaSetCurrentDictP12RtDictSchemaP6RtDict");
void RtDictDestroy(RtDict* dict) asm("_Z13RtDictDestroyP6RtDict");
extern RtDictSchema* _rpUVAnimDictSchema asm("_rpUVAnimDictSchema");
// Player lookup.
CEntity* FindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");
CEntity* FindPlayerVehicle(int32 player, bool bIncludeRemote)
    asm("_Z17FindPlayerVehicleib");
} // extern "C"
CVector FindPlayerCoors(int32 player) asm("_Z15FindPlayerCoorsi");
extern "C" {
void* FindPlayerWanted(int32 player) asm("_Z16FindPlayerWantedi");
} // extern "C"

extern "C" {
// Stores / managers (not yet reversed).
void CTxdStore_RemoveTxd(int32 txd) asm("_ZN9CTxdStore9RemoveTxdEi");
void CTxdStore_AddRef(int32 txd) asm("_ZN9CTxdStore6AddRefEi");
void CTxdStore_RemoveRefWithoutDelete(int32 txd)
    asm("_ZN9CTxdStore22RemoveRefWithoutDeleteEi");
int32 CTxdStore_FindTxdSlot(const char* name)
    asm("_ZN9CTxdStore11FindTxdSlotEPKc");
int32 CTxdStore_AddTxdSlot(const char* name, const char* dbName, bool a)
    asm("_ZN9CTxdStore10AddTxdSlotEPKcS1_b");
void CTxdStore_SetCurrentTxd(int32 txd, const char* name)
    asm("_ZN9CTxdStore13SetCurrentTxdEiPKc");
bool CTxdStore_FinishLoadTxd(int32 txd, RwStream* stream)
    asm("_ZN9CTxdStore13FinishLoadTxdEiP8RwStream");
void CColStore_RemoveCol(int32 col) asm("_ZN9CColStore9RemoveColEi");
bool CColStore_LoadCol(int32 col, uint8* buffer, int32 size)
    asm("_ZN9CColStore7LoadColEiPhi");
int32 CColStore_FindColSlot(const char* name)
    asm("_ZN9CColStore11FindColSlotEPKc");
int32 CColStore_AddColSlot(const char* name)
    asm("_ZN9CColStore10AddColSlotEPKc");
void CColStore_AddCollisionNeededAtPosn(const CVector& posn)
    asm("_ZN9CColStore24AddCollisionNeededAtPosnERK7CVector");
void CColStore_EnsureCollisionIsInMemory(const CVector& posn)
    asm("_ZN9CColStore25EnsureCollisionIsInMemoryERK7CVector");
void CColStore_LoadCollision(CVector posn, bool b)
    asm("_ZN9CColStore13LoadCollisionE7CVectorb");
void CIplStore_RemoveIpl(int32 ipl) asm("_ZN9CIplStore9RemoveIplEi");
bool CIplStore_LoadIpl(int32 ipl, uint8* buffer, int32 size)
    asm("_ZN9CIplStore7LoadIplEiPhi");
int32 CIplStore_FindIplSlot(const char* name)
    asm("_ZN9CIplStore11FindIplSlotEPKc");
int32 CIplStore_AddIplSlot(const char* name)
    asm("_ZN9CIplStore10AddIplSlotEPKc");
void CIplStore_AddIplsNeededAtPosn(const CVector& posn)
    asm("_ZN9CIplStore19AddIplsNeededAtPosnERK7CVector");
void CIplStore_EnsureIplsAreInMemory(const CVector& posn)
    asm("_ZN9CIplStore21EnsureIplsAreInMemoryERK7CVector");
void CIplStore_LoadIpls(CVector posn, bool b)
    asm("_ZN9CIplStore8LoadIplsE7CVectorb");
void CAnimManager_RemoveAnimBlock(int32 block)
    asm("_ZN12CAnimManager15RemoveAnimBlockEi");
void CAnimManager_AddAnimBlockRef(int32 block)
    asm("_ZN12CAnimManager15AddAnimBlockRefEi");
void CAnimManager_RemoveAnimBlockRefWithoutDelete(int32 block)
    asm("_ZN12CAnimManager31RemoveAnimBlockRefWithoutDeleteEi");
int32 CAnimManager_GetNumRefsToAnimBlock(int32 block)
    asm("_ZN12CAnimManager21GetNumRefsToAnimBlockEi");
int32 CAnimManager_RegisterAnimBlock(const char* name)
    asm("_ZN12CAnimManager17RegisterAnimBlockEPKc");
void CAnimManager_LoadAnimFile(RwStream* stream, bool b, char (*names)[32])
    asm("_ZN12CAnimManager12LoadAnimFileEP8RwStreambPA32_Kc");
void CAnimManager_CreateAnimAssocGroups()
    asm("_ZN12CAnimManager21CreateAnimAssocGroupsEv");
void CPathFind_LoadPathFindData(void* paths, RwStream* stream, int32 dat)
    asm("_ZN9CPathFind16LoadPathFindDataEP8RwStreami");
void CPathFind_UnLoadPathFindData(void* paths, int32 dat)
    asm("_ZN9CPathFind18UnLoadPathFindDataEi");
bool CPathFind_IsWaterNodeNearby(void* paths, CVector posn, float radius)
    asm("_ZN9CPathFind17IsWaterNodeNearbyE7CVectorf");
void CPathFind_LoadSceneForPathNodes(void* paths, CVector posn)
    asm("_ZN9CPathFind21LoadSceneForPathNodesE7CVector");
void CVehicleRecording_Load(RwStream* stream, int32 rrr, int32 size)
    asm("_ZN17CVehicleRecording4LoadEP8RwStreamii");
int32 CVehicleRecording_RegisterRecordingFile(const char* name)
    asm("_ZN17CVehicleRecording21RegisterRecordingFileEPKc");
void CStreamedScripts_Initialise(void* scripts)
    asm("_ZN16CStreamedScripts10InitialiseEv");
void CStreamedScripts_ReInitialise(void* scripts)
    asm("_ZN16CStreamedScripts12ReInitialiseEv");
int32 CStreamedScripts_RegisterScript(void* scripts, const char* name)
    asm("_ZN16CStreamedScripts14RegisterScriptEPKc");
void CStreamedScripts_LoadStreamedScript(void* scripts, RwStream* stream,
                                         int32 scm)
    asm("_ZN16CStreamedScripts18LoadStreamedScriptEP8RwStreami");
void CStreamedScripts_RemoveStreamedScriptFromMemory(void* scripts,
                                                     int32 scm)
    asm("_ZN16CStreamedScripts30RemoveStreamedScriptFromMemoryEi");
bool CFileLoader_LoadClumpFile(RwStream* stream, uint32 model)
    asm("_ZN11CFileLoader13LoadClumpFileEP8RwStreamj");
bool CFileLoader_LoadAtomicFile(RwStream* stream, uint32 model)
    asm("_ZN11CFileLoader14LoadAtomicFileEP8RwStreamj");
bool CFileLoader_FinishLoadClumpFile(RwStream* stream, uint32 model)
    asm("_ZN11CFileLoader19FinishLoadClumpFileEP8RwStreamj");
char* CFileLoader_LoadLine(uint64 file) asm("_ZN11CFileLoader8LoadLineEy");
uint64 CFileMgr_OpenFile(const char* name, const char* mode)
    asm("_ZN8CFileMgr8OpenFileEPKcS1_");
void CFileMgr_CloseFile(uint64 file) asm("_ZN8CFileMgr9CloseFileEy");
int32 CFileMgr_ReadBytes(uint64 file, char* buffer, int32 size)
    asm("_ZN8CFileMgr9ReadBytesEyPci");
// World / renderer / population helpers.
void CWorld_ClearScanCodes() asm("_ZN6CWorld14ClearScanCodesEv");
void CWorld_Remove(CEntity* entity) asm("_ZN6CWorld6RemoveEP7CEntity");
void CWorld_RemoveReferencesToDeletedObject(CEntity* entity)
    asm("_ZN6CWorld31RemoveReferencesToDeletedObjectEP7CEntity");
bool CRenderer_ShouldModelBeStreamed(CEntity* entity, const CVector& posn,
                                     float a)
    asm("_ZN9CRenderer21ShouldModelBeStreamedEP7CEntityRK7CVectorf");
void CRadar_StreamRadarSections(const CVector& posn)
    asm("_ZN6CRadar19StreamRadarSectionsERK7CVector");
int32 CCarCtrl_ChooseCarModelToLoad(int32 arg)
    asm("_ZN8CCarCtrl20ChooseCarModelToLoadEi");
int32 CPopCycle_PickARandomGroupOfOtherPeds()
    asm("_ZN9CPopCycle27PickARandomGroupOfOtherPedsEv");
int32 CPopCycle_PickPedMIToStreamInForCurrentZone()
    asm("_ZN9CPopCycle33PickPedMIToStreamInForCurrentZoneEv");
bool CPopCycle_IsPedAppropriateForCurrentZone(int32 model)
    asm("_ZN9CPopCycle30IsPedAppropriateForCurrentZoneEi");
void CPopulation_ManageAllPopulation()
    asm("_ZN11CPopulation19ManageAllPopulationEv");
void CPopulation_LoadSpecificDriverModelsForCar(int32 model)
    asm("_ZN11CPopulation30LoadSpecificDriverModelsForCarEi");
void CPopulation_RemoveSpecificDriverModelsForCar(int32 model)
    asm("_ZN11CPopulation32RemoveSpecificDriverModelsForCarEi");
void* CTheZones_GetZoneInfo(const CVector* posn, void** zone)
    asm("_ZN9CTheZones11GetZoneInfoEPK7CVectorPP5CZone");
int32 CTheZones_GetLevelFromPosition(const CVector* posn)
    asm("_ZN9CTheZones20GetLevelFromPositionEPK7CVector");
void CGangWars_TellStreamingWhichGangsAreNeeded(int32* gangs)
    asm("_ZN9CGangWars32TellStreamingWhichGangsAreNeededEPi");
int32 CWanted_NumOfHelisRequired(void* wanted)
    asm("_ZN7CWanted18NumOfHelisRequiredEv");
bool CWanted_AreSwatRequired(void* wanted)
    asm("_ZN7CWanted15AreSwatRequiredEv");
bool CWanted_AreArmyRequired(void* wanted)
    asm("_ZN7CWanted15AreArmyRequiredEv");
bool CWanted_AreFbiRequired(void* wanted)
    asm("_ZN7CWanted14AreFbiRequiredEv");
float CCamera_CalculateGroundHeight(void* camera, uint32 arg)
    asm("_ZN7CCamera21CalculateGroundHeightEj");
void CPad_StopPadsShaking() asm("_ZN4CPad15StopPadsShakingEv");
bool CPed_IsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
bool CPed_CanBeDeletedEvenInVehicle(void* ped)
    asm("_ZN4CPed25CanBeDeletedEvenInVehicleEv");
bool CObject_CanBeDeleted(void* object) asm("_ZN7CObject12CanBeDeletedEv");
bool CEntity_LivesInThisNonOverlapSector(CEntity* entity, int32 x, int32 y)
    asm("_ZN7CEntity27LivesInThisNonOverlapSectorEii");
void CTheScripts_RemoveThisPed(void* ped)
    asm("_ZN11CTheScripts13RemoveThisPedEP4CPed");
int16 CVehicleModelInfo_CLinkedUpgradeList_FindOtherUpgrade(
    void* list, int16 upgrade)
    asm("_ZNK17CVehicleModelInfo18CLinkedUpgradeList16FindOtherUpgradeEs");
void CLoadingScreen_Pause() asm("_ZN14CLoadingScreen5PauseEv");
void CLoadingScreen_Continue() asm("_ZN14CLoadingScreen8ContinueEv");
void CLoadingScreen_DisplayPCScreen()
    asm("_ZN14CLoadingScreen15DisplayPCScreenEv");
void TextureDatabaseRuntime_UpdateStreaming(float a, bool b)
    asm("_ZN22TextureDatabaseRuntime15UpdateStreamingEfb");
void RenderQueue_Process(void* queue) asm("_ZN11RenderQueue7ProcessEv");
void RenderQueue_Flush(void* queue) asm("_ZN11RenderQueue5FlushEv");
void CGenericGameStorage_SaveDataToWorkBuffer(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void CGenericGameStorage_LoadDataFromWorkBuffer(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void CModelInfoAccelerator_Begin(void* accel, char* name)
    asm("_ZN21CModelInfoAccelerator5BeginEPc");
bool CModelInfoAccelerator_GetEntry(void* accel, CBaseModelInfo** info,
                                     int32* id, char* name)
    asm("_ZN21CModelInfoAccelerator8GetEntryEPP14CBaseModelInfoPiPc");
void CModelInfoAccelerator_End(void* accel, char* name)
    asm("_ZN21CModelInfoAccelerator3EndEPc");
extern bool modelNightBoost asm("modelNightBoost");
extern bool modelForceColorAlpha asm("modelForceColorAlpha");
} // extern "C"

// --- Static data definitions ---
// .data initial values TERAMATI: ms_memoryAvailable
// 25600000, desiredNumVehiclesLoaded 12. Everything else is
// .bss (zero) in the original.
uint32 CStreaming::ms_memoryAvailable = 25600000;
bool CStreaming::ms_disableStreaming;
CStreamingInfo CStreaming::ms_aInfoForModel[kTotalModels];
uint32 CStreaming::ms_imageOffsets[6];
uint32 CStreaming::ms_imageSizes[6];
uint32 CStreaming::ms_interiorImageOffsets[2];
uint32 CStreaming::ms_imageSize;
uint32 CStreaming::ms_lastImageRead;
CStreamingInfo* CStreaming::ms_pStartLoadedList;
CStreamingInfo* CStreaming::ms_pEndLoadedList;
CStreamingInfo* CStreaming::ms_pStartRequestedList;
CStreamingInfo* CStreaming::ms_pEndRequestedList;
int32 CStreaming::ms_numModelsRequested;
int32 CStreaming::ms_memoryUsed;
bool CStreaming::ms_bEnableRequestListPurge;
CLoadedCarGroup CStreaming::ms_vehiclesLoaded;
int32 CStreaming::desiredNumVehiclesLoaded = 12;
int32 CStreaming::ms_currentZoneType;
int32 CStreaming::ms_pedsLoaded[8];
int32 CStreaming::ms_NextPedToLoadFromGroup[18];
int32 CStreaming::ms_numPedsLoaded;
int16 CStreaming::ms_loadedGangs;
int16 CStreaming::ms_loadedGangCars;
int32 CStreaming::ms_lastCullZone;
int32 CStreaming::ms_numPriorityRequests;
bool CStreaming::m_bStreamHarvesterModelsThisFrame;
bool CStreaming::m_bHarvesterModelsRequested;
int32 CStreaming::ms_oldSectorX;
int32 CStreaming::ms_oldSectorY;
int32 CStreaming::ms_channelError;
int32 CStreaming::ms_bIsInitialised;
CStreaming::StreamChannel CStreaming::ms_channel[2];
char* CStreaming::ms_pStreamingBuffer[2];
int32 CStreaming::ms_streamingBufferSize;
bool CStreaming::ms_bLoadingBigModel;
CStreamingFile CStreaming::ms_files[8];
bool CStreaming::m_bBoatsNeeded;
CDirectory* CStreaming::ms_pExtraObjectsDir;
CLinkList<CEntity*> CStreaming::ms_rwObjectInstances;
CStreamingInfo* CStreamingInfo::ms_pArrayBase;

// --- CStreamingInfo (0x391114..0x39131C) ---

void CStreamingInfo::Init() { // 0x391114
    m_nextIndex = -1;
    m_prevIndex = -1;
    m_nextModelOnCd = -1;
    m_flags = 0;
    m_image = 0;
    m_cdPosn = 0;
    m_cdSize = 0;
    m_status = 0;
}

// Insert after `head` (the list sentinel): this takes head's
// old next, head points at this (TERAMATI 0x391130).
void CStreamingInfo::AddToList(CStreamingInfo* head) { // 0x391130
    m_nextIndex = head->m_nextIndex;
    m_prevIndex = static_cast<int16>(head - ms_pArrayBase);
    head->m_nextIndex = static_cast<int16>(this - ms_pArrayBase);
    GetNext()->m_prevIndex = head->m_nextIndex;
}

void CStreamingInfo::RemoveFromList() { // 0x391184
    // batch51 TERAMATI disasm: aritmetika array langsung
    // tanpa cek -1 (prev=-1 menulis base-0x14, quirk
    // orig); GetPrev()/GetNext() null-deref di rev lama
    // crash DeleteBehindCamera batch50.
    ms_pArrayBase[m_nextIndex].m_prevIndex = m_prevIndex;
    ms_pArrayBase[m_prevIndex].m_nextIndex = m_nextIndex;
    m_nextIndex = -1;
    m_prevIndex = -1;
}

CStreamingInfo* CStreamingInfo::GetNext() { // 0x3911C8
    return m_nextIndex == -1 ? nullptr : &ms_pArrayBase[m_nextIndex];
}

CStreamingInfo* CStreamingInfo::GetPrev() { // 0x3911F8
    return m_prevIndex == -1 ? nullptr : &ms_pArrayBase[m_prevIndex];
}

void CStreamingInfo::SetNext(CStreamingInfo* next) { // 0x391228
    m_nextIndex =
        next ? static_cast<int16>(next - ms_pArrayBase) : int16(-1);
}

void CStreamingInfo::SetPrev(CStreamingInfo* prev) { // 0x391260
    m_prevIndex =
        prev ? static_cast<int16>(prev - ms_pArrayBase) : int16(-1);
}

bool CStreamingInfo::InList() { // 0x391298
    return m_nextIndex != -1;
}

uint32 CStreamingInfo::GetCdPosn() { // 0x3912A8
    return CStreaming::ms_files[m_image].m_lsn + m_cdPosn;
}

uint32 CStreamingInfo::GetCdSize() { // 0x3912CC
    return m_cdSize;
}

bool CStreamingInfo::GetCdPosnAndSize(uint32& posn, uint32& size) { // 0x3912D4
    if (!m_cdSize)
        return false;
    posn = GetCdPosn();
    size = m_cdSize;
    return true;
}

void CStreamingInfo::SetCdPosnAndSize(uint32 posn, uint32 size) { // 0x391318
    m_cdPosn = posn;
    m_cdSize = size;
}

// qsort comparator for SortRequests (0x396894). The bounds
// checks against the sorted array are the original's guard
// against qsort handing back foreign pointers: on violation
// hasSortError is set and 0 returned, and SortRequests then
// skips relinking (TERAMATI).
int32 CompareRequest(const void* a, const void* b) {
    const CStreamingInfo* const* first =
        static_cast<const CStreamingInfo* const*>(a);
    const CStreamingInfo* const* second =
        static_cast<const CStreamingInfo* const*>(b);
    if (sorted > first || sorted + numberOfEntries < second ||
        sorted > second || sorted + numberOfEntries < first) {
        hasSortError = true;
        return 0;
    }
    uint32 posnA = CStreaming::ms_files[(*first)->m_image].m_lsn +
                   (*first)->m_cdPosn;
    uint32 posnB = CStreaming::ms_files[(*second)->m_image].m_lsn +
                   (*second)->m_cdPosn;
    // cneg: -1 when posnA < posnB, +1 otherwise (equal included).
    return posnA < posnB ? -1 : 1;
}

void SortRequests(CStreamingInfo** start, CStreamingInfo** end) { // 0x396930
    static bool inSort; // 0x972E95
    if (inSort)
        return;
    inSort = true;
    if (*start == *end) {
        numberOfEntries = 0;
        inSort = false;
        return;
    }
    int32 count = -1;
    CStreamingInfo* info = *start;
    do {
        ++count;
        info = info->GetNext();
    } while (info != *end);
    numberOfEntries = count + 1;
    if (count < 2) {
        inSort = false;
        return;
    }
    sorted = static_cast<CStreamingInfo**>(
        std::malloc((count + 3) * sizeof(CStreamingInfo*)));
    std::memset(sorted, 0, (count + 3) * sizeof(CStreamingInfo*));
    info = *start;
    for (int32 i = 0; i <= count; ++i) {
        sorted[i] = info;
        info = info->GetNext();
    }
    sorted[numberOfEntries] = info;
    std::qsort(sorted + 1, count, sizeof(CStreamingInfo*), CompareRequest);
    if (!hasSortError) {
        for (int32 i = 0; i < numberOfEntries; ++i) {
            sorted[i + 1]->SetPrev(sorted[i]);
            sorted[i]->SetNext(sorted[i + 1]);
        }
        *end = sorted[numberOfEntries];
        (*end)->m_nextIndex = -1;
    }
    hasSortError = false;
    std::free(sorted);
    sorted = nullptr;
    inSort = false;
}

// --- CStreaming: image list / lifecycle ---

const char* CStreaming::GetModelCDName(int32 model) { // 0x391320
    static char name[64]; // 0x972DE1
    CStreamingInfo& info = ms_aInfoForModel[model];
    if (!info.m_cdSize)
        return "txd";
    uint32 posn = ms_files[info.m_image].m_lsn + info.m_cdPosn;
    std::strcpy(name, gCdImageNames[posn >> 24]);
    name[std::strlen(name) - 4] = '\0';
    // RenderWare string-uppercase through the engine instance
    // (function pointer at +0x230, TERAMATI; same call shape
    // as CutsceneMgr.cpp).
    using UppercaseFn = void (*)(char*);
    UppercaseFn uppercase = At<UppercaseFn>(
        *reinterpret_cast<void**>(RwEngineInstance), 0x230);
    uppercase(name);
    // Quirk: no backslash -> strchr returns nullptr, +1 = 0x1.
    return std::strchr(name, '\\') + 1;
}

bool CStreaming::IsInitialised() { // 0x3913E0
    return ms_bIsInitialised != 0;
}

void CStreaming::InitImageList() { // 0x3913F8
    for (int32 i = 0; i < 8; ++i) {
        ms_files[i].m_name[0] = '\0';
        ms_files[i].m_bRegister = false;
        ms_files[i].m_lsn = 0;
    }
    std::strcpy(ms_files[0].m_name, "TEXDB\\GTA3.IMG");
    ms_files[0].m_lsn = CdStreamOpen("TEXDB\\GTA3.IMG", false); // batch48 disasm 0x391468: literal, bukan buffer
    ms_files[0].m_bRegister = true;
    gGta3ImageIndex = 0;
    // AddImageToList inlined for the interior image: first
    // free slot, or nothing when all 8 are taken.
    int32 slot = -1;
    for (int32 i = 0; i < 8; ++i) {
        if (!ms_files[i].m_name[0]) {
            slot = i;
            break;
        }
    }
    if (slot != -1) {
        std::strcpy(ms_files[slot].m_name, "TEXDB\\GTA_INT.IMG");
        ms_files[slot].m_lsn = CdStreamOpen("TEXDB\\GTA_INT.IMG", false); // batch48 disasm 0x391538
        ms_files[slot].m_bRegister = true;
    }
}

int32 CStreaming::AddImageToList(const char* name, bool bRegister) { // 0x39155C
    for (int32 i = 0; i < 8; ++i) {
        if (!ms_files[i].m_name[0]) {
            std::strcpy(ms_files[i].m_name, name);
            ms_files[i].m_lsn = CdStreamOpen(name, false);
            ms_files[i].m_bRegister = bRegister;
            return i;
        }
    }
    return 0; // quirk: full list also returns slot 0
}

void CStreaming::Shutdown() { // 0x391680
    CMemoryMgr::FreeAlign(ms_pStreamingBuffer[0]);
    ms_streamingBufferSize = 0;
    delete ms_pExtraObjectsDir;
}

void CStreaming::FlushRequestList() { // 0x391BA0
    CStreamingInfo* info = ms_pStartRequestedList->GetNext();
    while (info != ms_pEndRequestedList) {
        CStreamingInfo* next = info->GetNext();
        RemoveModel(ModelIndex(info));
        info = next;
    }
    FlushChannels();
}

void CStreaming::DeleteAllRwObjects() { // 0x391C70
    // Sector lists by DWARF offset (World.h not included):
    // CSector 0x10 {building list +0x00, dummy list +0x08},
    // 120x120; CRepeatSector 0x18 {ped +0x00, vehicle +0x08,
    // object +0x10}, 16x16. Only building, dummy and object
    // lists are walked (TERAMATI).
    auto deleteList = [](void* head) {
        for (void* node = head; node;) {
            CEntity* entity = At<CEntity*>(node, 0);
            void* next = At<void*>(node, 8);
            // Skip bStreamingDontDelete (bit 10) /
            // bImBeingRendered (bit 13): flags byte +0x29.
            if (!(At<uint8>(entity, 0x29) & 0x24))
                entity->DeleteRwObject();
            node = next;
        }
    };
    for (int32 x = 0; x < 120; ++x) {
        for (int32 y = 0; y < 120; ++y) {
            uint8* sector = CWorld_ms_aSectors + (y * 120 + x) * 0x10;
            deleteList(At<void*>(sector, 0));
            uint8* repeat = CWorld_ms_aRepeatSectors +
                            (((y & 15) << 4) | (x & 15)) * 0x18;
            deleteList(At<void*>(repeat, 0x10));
            deleteList(At<void*>(sector, 8));
        }
    }
}

void CStreaming::RemoveAllUnusedModels() { // 0x391D90
    for (int32 i = 0; i < 50; ++i) // unrolled in the original
        RemoveLoadedVehicle();
    for (int32 model = 1000; model < 20000; ++model) {
        CStreamingInfo& info = ms_aInfoForModel[model];
        if (info.m_status == STREAMING_STATUS_LOADED &&
            static_cast<uint16>(
                CModelInfo::ms_modelInfoPtrs[model]->m_numRefs) == 0) {
            RemoveModel(model);
            info.m_flags = 0;
        }
    }
}

// Shared tail of SetMissionDoesntRequireModel / ReInit: clear
// the mission-required bit for `model` and its TXD, moving
// loaded entries back to the loaded list (or removing
// not-loaded ones) unless game-required (TERAMATI both sites).
static void ClearMissionRequired(int32 model) {
    for (;;) {
        CStreamingInfo& info = CStreaming::ms_aInfoForModel[model];
        uint8 flags = info.m_flags;
        info.m_flags = static_cast<uint8>(flags & ~STREAMING_MISSION_REQUIRED);
        if (!(flags & STREAMING_GAME_REQUIRED)) {
            if (info.m_status == STREAMING_STATUS_LOADED) {
                if (!info.InList())
                    info.AddToList(CStreaming::ms_pStartLoadedList);
            } else if (!(info.m_flags & STREAMING_PRIORITY_REQUEST)) {
                CStreaming::RemoveModel(model);
            }
        }
        if (model > 19999)
            break;
        model = CModelInfo::ms_modelInfoPtrs[model]->m_txdIndex + kTxdBase;
    }
}

void CStreaming::SetMissionDoesntRequireModel(int32 model) { // 0x391ED0
    ClearMissionRequired(model);
}

void CStreaming::ReInit() { // 0x3916DC
    CStreamedScripts_ReInitialise(CTheScripts_StreamedScripts);
    FlushRequestList(); // inlined in the original, then:
    DeleteAllRwObjects();
    RemoveAllUnusedModels();
    for (int32 model = 0; model < kTotalModels; ++model) {
        if (ms_aInfoForModel[model].m_flags & STREAMING_MISSION_REQUIRED)
            ClearMissionRequired(model);
    }
    for (int32 i = 0; i < 82; ++i)
        RemoveModel(kScmBase + i);
    ms_disableStreaming = false;
    ms_currentZoneType = -1;
    m_bBoatsNeeded = false;
    gGenerateCopsOnBikes = false;
    gDisableCopsOnBikes = false;
    gTimeBeforeChangeVehicles = 0;
    // Reset the special-char / clothes model slots (unrolled
    // in the original): name hash of "" and empty name.
    auto resetSpecial = [](int32 model) {
        RemoveModel(model);
        CBaseModelInfo* info = CModelInfo::ms_modelInfoPtrs[model];
        info->m_hashKey = CKeyGen::GetUppercaseKey("");
        info->m_modelName[0] = '\0';
    };
    for (int32 model = 290; model < 300; ++model)
        resetSpecial(model);
    for (int32 model = 384; model < 394; ++model)
        resetSpecial(model);
    for (int32 model = 300; model < 320; ++model)
        resetSpecial(model);
}

// --- CStreaming: request / remove core ---

void CStreaming::RequestModel(int32 model, int32 flags) { // 0x3949E0
    CStreamingInfo& info = ms_aInfoForModel[model];
    if (info.m_status == STREAMING_STATUS_REQUESTED) {
        if ((flags & STREAMING_DONT_REMOVE) &&
            !(info.m_flags & STREAMING_DONT_REMOVE)) {
            info.m_flags |= STREAMING_DONT_REMOVE;
            ++ms_numPriorityRequests;
        }
        info.m_flags = static_cast<uint8>(info.m_flags | flags);
        return;
    }
    int32 newFlags =
        info.m_status == STREAMING_STATUS_NOT_LOADED
            ? flags
            : flags & ~STREAMING_DONT_REMOVE;
    info.m_flags = static_cast<uint8>(info.m_flags | newFlags);
    if (info.m_status == STREAMING_STATUS_READING ||
        info.m_status == STREAMING_STATUS_FINISHING)
        return;
    if (info.m_status == STREAMING_STATUS_LOADED) {
        if (!info.InList())
            return;
        info.RemoveFromList();
        if (model <= 19999) {
            // GetModelType called twice in the original.
            if (CModelInfo::ms_modelInfoPtrs[model]->GetModelType() == 7)
                return;
            if (CModelInfo::ms_modelInfoPtrs[model]->GetModelType() == 6)
                return;
        }
        if (info.m_flags &
            (STREAMING_GAME_REQUIRED | STREAMING_MISSION_REQUIRED))
            return;
        info.AddToList(ms_pStartLoadedList);
        return;
    }
    if (info.m_status != STREAMING_STATUS_NOT_LOADED) {
        // Status >= 5 (TERAMATI fallthrough): just re-mark.
        info.m_flags = static_cast<uint8>(newFlags);
        info.m_status = STREAMING_STATUS_REQUESTED;
        return;
    }
    // TXD models are marked loaded immediately on mobile
    // (TextureDatabase handles the actual texture data).
    if (model >= kTxdBase && model < kColBase) {
        info.m_status = STREAMING_STATUS_LOADED;
        return;
    }
    if (model <= 19999) {
        int64 animFile =
            static_cast<int64>(CModelInfo::ms_modelInfoPtrs[model]
                                   ->GetAnimFileIndex());
        if (animFile != -1)
            RequestModel(static_cast<int32>(animFile) + kIfpBase,
                         STREAMING_PRIORITY_REQUEST);
    }
    info.AddToList(ms_pStartRequestedList);
    ++ms_numModelsRequested;
    if (newFlags & STREAMING_DONT_REMOVE)
        ++ms_numPriorityRequests;
    info.m_flags = static_cast<uint8>(newFlags);
    info.m_status = STREAMING_STATUS_REQUESTED;
}

void CStreaming::RemoveModel(int32 model) { // 0x391FF0
    CStreamingInfo& info = ms_aInfoForModel[model];
    uint8 status = info.m_status;
    if (status == STREAMING_STATUS_NOT_LOADED)
        return;
    if (status == STREAMING_STATUS_LOADED) {
        if (model <= 19999) {
            CBaseModelInfo* modelInfo =
                CModelInfo::ms_modelInfoPtrs[model];
            modelInfo->DeleteRwObject();
            if (modelInfo->GetModelType() == 7) { // ped
                for (int32 i = 0; i < 8; ++i) {
                    if (ms_pedsLoaded[i] == model) {
                        ms_pedsLoaded[i] = -1;
                        --ms_numPedsLoaded;
                    }
                }
            }
            if (modelInfo->GetModelType() == 6) // vehicle
                RemoveCarModel(model);
        } else if (model < kColBase) {
            CTxdStore_RemoveTxd(model - kTxdBase);
        } else if (model < kIplBase) {
            CColStore_RemoveCol(model - kColBase);
        } else if (model < kDatBase) {
            CIplStore_RemoveIpl(model - kIplBase);
        } else if (model < kIfpBase) {
            CPathFind_UnLoadPathFindData(ThePaths, model - kDatBase);
        } else if (model < kRrrBase) {
            CAnimManager_RemoveAnimBlock(model - kIfpBase);
        } else if (model >= kScmBase) {
            CStreamedScripts_RemoveStreamedScriptFromMemory(
                CTheScripts_StreamedScripts, model - kScmBase);
        }
        // RRR models (kRrrBase..kScmBase-1) have no unload
        // call in the loaded branch (TERAMATI gap).
        ms_memoryUsed -= static_cast<int32>(info.m_cdSize) << 11;
    }
    if (info.InList()) {
        if (status == STREAMING_STATUS_REQUESTED) {
            --ms_numModelsRequested;
            if (info.m_flags & STREAMING_DONT_REMOVE) {
                info.m_flags = static_cast<uint8>(
                    info.m_flags & ~STREAMING_DONT_REMOVE);
                --ms_numPriorityRequests;
            }
        }
        info.RemoveFromList();
        status = info.m_status;
    } else if (status == STREAMING_STATUS_READING) {
        for (int32 channel = 0; channel < 2; ++channel) {
            for (int32 i = 0; i < 16; ++i) {
                if (ms_channel[channel].currentLoading[i] == model)
                    ms_channel[channel].currentLoading[i] = -1;
            }
        }
        info.m_status = STREAMING_STATUS_NOT_LOADED;
        return;
    }
    if (status == STREAMING_STATUS_FINISHING) {
        if (model <= 19999) {
            RpClumpGtaCancelStream();
        } else if (model < kColBase) {
            CTxdStore_RemoveTxd(model - kTxdBase);
        } else if (model < kIplBase) {
            CColStore_RemoveCol(model - kColBase);
        } else if (model < kDatBase) {
            CIplStore_RemoveIpl(model - kIplBase);
        } else if (model - kIfpBase <= 0xB3) {
            CAnimManager_RemoveAnimBlock(model - kIfpBase);
        } else if (model >= kScmBase) {
            CStreamedScripts_RemoveStreamedScriptFromMemory(
                CTheScripts_StreamedScripts, model - kScmBase);
        }
        // DAT/RRR have no finishing-branch unload (TERAMATI).
    }
    info.m_status = STREAMING_STATUS_NOT_LOADED;
}

bool CStreaming::IsObjectInCdImage(int32 model) { // 0x394F38
    return ms_aInfoForModel[model].m_cdSize != 0;
}

bool CStreaming::IsVeryBusy() { // 0x392DC4
    return CRenderer_m_loadingPriority || ms_numModelsRequested > 5;
}

void CStreaming::PurgeRequestList() { // 0x3940E8
    CStreamingInfo* info = ms_pEndRequestedList->GetPrev();
    while (info != ms_pStartRequestedList) {
        CStreamingInfo* prev = info->GetPrev();
        if (!(info->m_flags & 0x1E))
            RemoveModel(ModelIndex(info));
        info = prev;
    }
}

void CStreaming::UpdateForAnimViewer() { // 0x3941C4
    AddModelsToRequestList(CVector(0.0f, 0.0f, 0.0f), 0);
    LoadRequestedModels();
    std::sprintf(gString, "Requested %d, memory size %dK\n",
                 ms_numModelsRequested, ms_memoryUsed << 1);
}

void CStreaming::ClearFlagForAll(uint32 flag) { // 0x397664
    for (int32 model = 0; model < kTotalModels; ++model) {
        ms_aInfoForModel[model].m_flags = static_cast<uint8>(
            ms_aInfoForModel[model].m_flags & ~flag);
    }
}

void CStreaming::LoadInitialPeds() { // 0x399634
    RequestModel(7, STREAMING_GAME_REQUIRED);
    StreamCopModels(1);
}

void CStreaming::LoadInitialWeapons() { // 0x399654
    RequestModel(346, STREAMING_GAME_REQUIRED);
    RequestModel(334, STREAMING_GAME_REQUIRED);
    RequestModel(345, STREAMING_GAME_REQUIRED);
}

void CStreaming::DisableCopBikes(bool disable) { // 0x399810
    gDisableCopsOnBikes = disable;
}

int32 CStreaming::GetDefaultCopModel() { // 0x399684
    int32 model = gCopList[CTheZones_m_CurrLevel];
    if (ms_aInfoForModel[model].m_status == STREAMING_STATUS_LOADED)
        return model;
    if (ms_aInfoForModel[283].m_status == STREAMING_STATUS_LOADED)
        return 283;
    if (ms_aInfoForModel[280].m_status == STREAMING_STATUS_LOADED)
        return 280;
    if (ms_aInfoForModel[281].m_status == STREAMING_STATUS_LOADED)
        return 281;
    if (ms_aInfoForModel[282].m_status == STREAMING_STATUS_LOADED)
        return 282;
    return -1; // 284 is never checked (quirk)
}

int32 CStreaming::GetDefaultCopCarModel(uint32 flags) { // 0x399718
    if (ms_aInfoForModel[284].m_status == STREAMING_STATUS_LOADED &&
        flags == 0 && gGenerateCopsOnBikes &&
        ms_aInfoForModel[523].m_status == STREAMING_STATUS_LOADED)
        return 523; // cop bike
    int32 level = CTheZones_m_CurrLevel;
    if (ms_aInfoForModel[gCopList[level]].m_status ==
            STREAMING_STATUS_LOADED &&
        ms_aInfoForModel[gCopCarList[level]].m_status ==
            STREAMING_STATUS_LOADED)
        return gCopCarList[level];
    int32 limit = flags == 0 ? 5 : 4;
    for (int32 i = 0; i < limit; ++i) {
        if (ms_aInfoForModel[gCopList[i]].m_status ==
                STREAMING_STATUS_LOADED &&
            ms_aInfoForModel[gCopCarList[i]].m_status ==
                STREAMING_STATUS_LOADED)
            return gCopCarList[i];
    }
    return -1;
}

int32 CStreaming::GetDefaultMedicModel() { // 0x399820
    return gMedicList[CTheZones_m_CurrLevel];
}

int32 CStreaming::GetDefaultAmbulanceModel() { // 0x39983C
    return gAmbulanceList[CTheZones_m_CurrLevel];
}

int32 CStreaming::GetDefaultFiremanModel() { // 0x399858
    return gFiremanList[CTheZones_m_CurrLevel];
}

int32 CStreaming::GetDefaultFireEngineModel() { // 0x399900
    return gFireEngineList[CTheZones_m_CurrLevel];
}

int32 CStreaming::GetDefaultCabDriverModel() { // 0x399874
    static int32 lastCabbie; // 0x972EA0
    int32 model = gCabDriverList[lastCabbie];
    // Quirk: any nonzero status counts, not just LOADED.
    if (ms_aInfoForModel[model].m_status != 0)
        return model;
    int32 level = CTheZones_m_CurrLevel;
    if (level == 0)
        return model;
    lastCabbie = static_cast<int32>(
                     (std::rand() & 0xFFFF) * (1.0f / 65536.0f) * 2.0f) +
                 level * 2 - 2;
    return gCabDriverList[lastCabbie];
}

int32 CStreaming::GetGta3ImageIndex() { // 0x39C198
    return gGta3ImageIndex;
}

void CStreaming::ForceLayerToRead(int32) { // 0x3963C0, arg ignored
    gbForceLayerRead = true;
}

void CStreaming::SetLoadVehiclesInLoadScene(bool load) { // 0x396E60
    bLoadVehiclesWhenLoadingScene = load;
}

// Empty bodies in the original (single ret, TERAMATI).
void CStreaming::UpdateMemoryUsed() {}       // 0x392474
void CStreaming::DeleteFarAwayRwObjects(const CVector&) {} // 0x3976DC
void CStreaming::RemoveUnusedModelsInLoadedList() {}       // 0x397C6C
void CStreaming::ImGonnaUseStreamingMemory() {}            // 0x399088
void CStreaming::IHaveUsedStreamingMemory() {}             // 0x39908C
void CStreaming::SetModelTxdIsDeletable(int32) {}          // 0x399150
void CStreaming::RemoveModelsNotVisibleFromCullzone() {}   // 0x399080
void CStreaming::RemoveModelsNotVisibleFromCullzoneInSectorList(
    CPtrList&) {}                                          // 0x399084
void CStreaming::LoadInitialVehicles() {}                  // 0x39B4B4
void CStreaming::Init() { Init2(); } // 0x553DB8: tail-branch
                                     // b Init2 (TERAMATI disasm;
                                     // r8 streaming_statics_7)

// --- CStreaming: per-frame update / sector request lists ---

namespace {

// Position pointer of a placeable-shaped object (entity or
// camera): matrix translation at m_pMat+0x30 when a matrix is
// allocated, else the simple transform at +0x08 (TERAMATI
// inlined GetPosition at every site below).
const CVector& PlaceablePosn(const void* object) {
    const void* matrix = At<const void*>(object, 0x18);
    return At<const CVector>(matrix ? static_cast<const char*>(matrix) + 0x30
                                    : static_cast<const char*>(object) + 0x8,
                             0);
}

// CWorld scan-code bump inlined in AddModels/AddLods: wraps
// 0xFFFF -> 1 after clearing all scan codes (TERAMATI).
void BumpScanCode() {
    if (CWorld_ms_nCurrentScanCode == 0xFFFF) {
        CWorld_ClearScanCodes();
        CWorld_ms_nCurrentScanCode = 1;
    } else {
        ++CWorld_ms_nCurrentScanCode;
    }
}

int32 FloorToInt(float value) { return static_cast<int32>(std::floor(value)); }
int32 MinInt(int32 a, int32 b) { return a < b ? a : b; }
int32 MaxInt(int32 a, int32 b) { return a > b ? a : b; }

// One CPtrList head inside the sector arrays, by offset.
CPtrList& PtrListAt(uint8* base, std::ptrdiff_t offset) {
    return *reinterpret_cast<CPtrList*>(base + offset);
}

} // namespace

void CStreaming::Update() { // 0x392478
    static double lastTime; // 0x972E38
    At<int32>(g_LoadMonitor, 0x44) = ms_numModelsRequested;
    double curTime = OS_TimeAccurate();
    float delta = static_cast<float>(curTime - lastTime);
    lastTime = curTime;
    // MobileMenu::IsActive inlined (field names BELUM
    // TERBUKTI; offsets/widths TERAMATI).
    bool shouldFlush =
        (At<int32>(gMobileMenu, 0x24) == 0 &&
         At<void*>(gMobileMenu, 0x30) == nullptr)
            ? false
            : At<uint8>(gMobileMenu, 0x8D) == 0;
    TextureDatabaseRuntime_UpdateStreaming(
        delta < 0.1f ? delta : 0.1f, shouldFlush); // fminnm
    if (CTimer::m_UserPause || CTimer::m_CodePause)
        return;
    float groundHeight = CCamera_CalculateGroundHeight(&TheCamera, 0);
    const CVector& cameraPosn = PlaceablePosn(&TheCamera);
    float heightAboveGround = cameraPosn.z - groundHeight;
    if (!CRenderer_m_loadingPriority && !ms_disableStreaming) {
        if (heightAboveGround < 50.0f) {
            if (CRenderer_ms_bRenderOutsideTunnels)
                AddModelsToRequestList(cameraPosn, 0);
        } else if (At<void*>(CWorld_Players, 0xE0) != nullptr) {
            if (CRenderer_ms_bRenderOutsideTunnels)
                AddModelsToRequestList(cameraPosn, 0);
        } else if (CGame_currArea == 0) {
            AddLodsToRequestList(cameraPosn, 0);
        }
    }
    if ((CTimer::m_FrameCounter & 0x7F) == 0x6A) {
        m_bBoatsNeeded = false;
        if (cameraPosn.z < 500.0f)
            m_bBoatsNeeded =
                CPathFind_IsWaterNodeNearby(ThePaths, cameraPosn, 80.0f);
    }
    if (!ms_disableStreaming && heightAboveGround < 50.0f &&
        !CCutsceneMgr_ms_cutsceneProcessing && CGame_currArea == 0) {
        StreamVehiclesAndPeds_Always(FindPlayerCoors(-1));
        if (!CRenderer_m_loadingPriority && ms_numModelsRequested <= 5) {
            StreamVehiclesAndPeds();
            StreamZoneModels(FindPlayerCoors(-1));
        }
    }
    LoadRequestedModels();
    CVector playerPosn = FindPlayerCoors(-1);
    void* playerPed = At<void*>(CWorld_Players, 0xE0);
    if (playerPed) {
        const CVector& pedPosn = PlaceablePosn(playerPed);
        CColStore_AddCollisionNeededAtPosn(playerPosn);
        CColStore_LoadCollision(pedPosn, false);
        CColStore_EnsureCollisionIsInMemory(pedPosn);
        CIplStore_AddIplsNeededAtPosn(playerPosn);
        CIplStore_LoadIpls(pedPosn, false);
        CIplStore_EnsureIplsAreInMemory(pedPosn);
    } else {
        CColStore_LoadCollision(playerPosn, false);
        CColStore_EnsureCollisionIsInMemory(playerPosn);
        CIplStore_LoadIpls(playerPosn, false);
        CIplStore_EnsureIplsAreInMemory(playerPosn);
    }
    if (ms_bEnableRequestListPurge)
        PurgeRequestList(); // inlined in the original
}

void CStreaming::AddModelsToRequestList(const CVector& posn,
                                        uint32 flags) { // 0x392874
    float radius = CGame_currArea != 0 ? 40.0f : 80.0f;
    int32 endX = MinInt(FloorToInt((posn.x + radius) / 50.0f + 60.0f), 119);
    int32 endY = MinInt(FloorToInt((posn.y + radius) / 50.0f + 60.0f), 119);
    int32 startY = MaxInt(FloorToInt((posn.y - radius) / 50.0f + 60.0f), 0);
    BumpScanCode();
    int32 radiusSectors = static_cast<int32>(radius / 50.0f);
    uint32 innerDist = static_cast<uint32>((radiusSectors - 1) *
                                           (radiusSectors - 1));
    uint32 outerDist = static_cast<uint32>((radiusSectors + 2) *
                                           (radiusSectors + 2));
    int32 centerX = FloorToInt(posn.x / 50.0f + 60.0f);
    int32 centerY = FloorToInt(posn.y / 50.0f + 60.0f);
    int32 startX = MaxInt(FloorToInt((posn.x - radius) / 50.0f + 60.0f), 0);
    for (int32 y = startY; y <= endY; ++y) {
        int32 dy = y - centerY;
        for (int32 x = startX; x <= endX; ++x) {
            int32 dx = x - centerX;
            uint32 dist = static_cast<uint32>(dx * dx + dy * dy);
            if (dist > outerDist)
                continue;
            uint8* sector = CWorld_ms_aSectors +
                            (MinInt(y, 119) * 120 + MinInt(x, 119)) * 0x10;
            uint8* repeat = CWorld_ms_aRepeatSectors +
                            (((y & 15) << 4) | (x & 15)) * 0x18;
            if (dist <= innerDist) {
                ProcessEntitiesInSectorList(PtrListAt(sector, 0), flags);
                ProcessEntitiesInSectorList(PtrListAt(repeat, 0x10), flags);
                ProcessEntitiesInSectorList(PtrListAt(sector, 8), flags);
            } else {
                float left = posn.x - radius, bottom = posn.y - radius;
                float right = posn.x + radius, top = posn.y + radius;
                ProcessEntitiesInSectorList(PtrListAt(sector, 0), posn.x,
                                            posn.y, left, bottom, right,
                                            top, radius, flags);
                ProcessEntitiesInSectorList(PtrListAt(repeat, 0x10), posn.x,
                                            posn.y, left, bottom, right,
                                            top, radius, flags);
                ProcessEntitiesInSectorList(PtrListAt(sector, 8), posn.x,
                                            posn.y, left, bottom, right,
                                            top, radius, flags);
            }
        }
    }
}

void CStreaming::AddLodsToRequestList(const CVector& posn,
                                      uint32 flags) { // 0x392B6C
    float radius = CRenderer_ms_fFarClipPlane;
    // Truncation (fcvtzs), not floor, unlike AddModels.
    int32 endX = MinInt(static_cast<int32>((posn.x + radius) / 200.0f + 15.0f),
                        29);
    int32 endY = MinInt(static_cast<int32>((posn.y + radius) / 200.0f + 15.0f),
                        29);
    int32 startY =
        MaxInt(static_cast<int32>((posn.y - radius) / 200.0f + 15.0f), 0);
    int32 startX =
        MaxInt(static_cast<int32>((posn.x - radius) / 200.0f + 15.0f), 0);
    BumpScanCode();
    for (int32 y = startY; y <= endY; ++y) {
        for (int32 x = startX; x <= endX; ++x) {
            ProcessEntitiesInSectorList(
                PtrListAt(CWorld_ms_aLodPtrLists, (y * 30 + x) * 8), posn.x,
                posn.y, posn.x - radius, posn.y - radius, posn.x + radius,
                posn.y + radius, radius, flags);
        }
    }
}

namespace {

// Shared entity gate of both ProcessEntitiesInSectorList
// overloads (TERAMATI identical in both): scan-code dedupe,
// not loaded, visible + not dont-stream, area match, time
// range. Returns the model index or -1 to skip.
int32 ProcessEntityGate(CEntity* entity) {
    if (entity->m_nScanCode == CWorld_ms_nCurrentScanCode)
        return -1;
    entity->m_nScanCode = CWorld_ms_nCurrentScanCode;
    int32 model = entity->m_nModelIndex;
    if (CStreaming::ms_aInfoForModel[model].m_status ==
        STREAMING_STATUS_LOADED)
        return -1;
    uint64 entityFlags = At<uint64>(entity, 0x28);
    if (entityFlags & (1u << 10)) // bStreamingDontDelete
        return -1;
    // bIsVisible (bit 7) set and bDontStream (bit 19) clear.
    if ((entityFlags & 0x80080u) != 0x80u)
        return -1;
    if (entity->m_areaCode != 13 && CGame_currArea != entity->m_areaCode)
        return -1;
    CTimeInfo* timeInfo = CModelInfo::ms_modelInfoPtrs[model]->GetTimeInfo();
    if (timeInfo &&
        !CClock::GetIsTimeInRange(timeInfo->m_on, timeInfo->m_off))
        return -1;
    return model;
}

// Create the RwObject when the model has one but the entity
// does not (TERAMATI tail of both overloads).
void MaybeCreateRwObject(CEntity* entity, int32 model) {
    if (CModelInfo::ms_modelInfoPtrs[model]->m_pRwObject &&
        !entity->m_pRwObject)
        entity->CreateRwObject();
}

} // namespace

void CStreaming::ProcessEntitiesInSectorList(CPtrList& list,
                                             uint32 flags) { // 0x3946DC
    for (void* node = At<void*>(&list, 0); node;) {
        CEntity* entity = At<CEntity*>(node, 0);
        node = At<void*>(node, 8);
        int32 model = ProcessEntityGate(entity);
        if (model == -1)
            continue;
        MaybeCreateRwObject(entity, model);
        RequestModel(model, static_cast<int32>(flags));
    }
}

void CStreaming::ProcessEntitiesInSectorList(
    CPtrList& list, float centerX, float centerY, float left, float bottom,
    float right, float top, float radius, uint32 flags) { // 0x394808
    float radiusSq = radius * radius;
    for (void* node = At<void*>(&list, 0); node;) {
        CEntity* entity = At<CEntity*>(node, 0);
        node = At<void*>(node, 8);
        int32 model = ProcessEntityGate(entity);
        if (model == -1)
            continue;
        const CVector& posn = PlaceablePosn(entity);
        if (posn.x <= left || posn.x >= right || posn.y <= bottom ||
            posn.y >= top)
            continue;
        float dx = centerX - posn.x;
        float dy = centerY - posn.y;
        float lodDist = CModelInfo::ms_modelInfoPtrs[model]->m_lodDistance *
                        TheCamera.LODDistMultiplier;
        float limit = radiusSq < lodDist * lodDist ? radiusSq
                                                   : lodDist * lodDist;
        if (dx * dx + dy * dy >= limit)
            continue;
        MaybeCreateRwObject(entity, model);
        RequestModel(model, static_cast<int32>(flags));
    }
}

void CStreaming::InstanceLoadedModelsInSectorList(
    CPtrList& list) { // 0x394ED4
    for (void* node = At<void*>(&list, 0); node;) {
        CEntity* entity = At<CEntity*>(node, 0);
        node = At<void*>(node, 8);
        if ((entity->m_areaCode == 13 ||
             CGame_currArea == entity->m_areaCode) &&
            !entity->m_pRwObject)
            entity->CreateRwObject();
    }
}

void CStreaming::InstanceLoadedModels(const CVector& posn) { // 0x394CA0
    float radius = CGame_currArea != 0 ? 40.0f : 80.0f;
    int32 endX = MinInt(FloorToInt((posn.x + radius) / 50.0f + 60.0f), 119);
    int32 endY = MinInt(FloorToInt((posn.y + radius) / 50.0f + 60.0f), 119);
    int32 startY = MaxInt(FloorToInt((posn.y - radius) / 50.0f + 60.0f), 0);
    int32 startX = MaxInt(FloorToInt((posn.x - radius) / 50.0f + 60.0f), 0);
    for (int32 y = startY; y <= endY; ++y) {
        for (int32 x = startX; x <= endX; ++x) {
            uint8* sector = CWorld_ms_aSectors +
                            (MinInt(y, 119) * 120 + MinInt(x, 119)) * 0x10;
            uint8* repeat = CWorld_ms_aRepeatSectors +
                            (((y & 15) << 4) | (x & 15)) * 0x18;
            // InstanceLoadedModelsInSectorList inlined x3.
            InstanceLoadedModelsInSectorList(PtrListAt(sector, 0));
            InstanceLoadedModelsInSectorList(PtrListAt(repeat, 0x10));
            InstanceLoadedModelsInSectorList(PtrListAt(sector, 8));
        }
    }
}

// --- CStreaming: loading channels ---

void CStreaming::LoadRequestedModels() { // 0x394008
    static int32 currentChannel; // 0x972E84
    if (ms_bLoadingBigModel)
        currentChannel = 0;
    int32 channel = currentChannel;
    if (ms_channel[channel].status != STATUS_IDLE) {
        ProcessLoadingChannel(channel);
        if (ms_bLoadingBigModel)
            goto toggle;
    }
    {
        int32 other = 1 - currentChannel;
        bool mayRequestCurrent = true;
        if (ms_channel[other].status == STATUS_IDLE) {
            RequestModelStream(other);
            mayRequestCurrent = !ms_bLoadingBigModel;
        }
        if (ms_channel[currentChannel].status == STATUS_IDLE &&
            mayRequestCurrent)
            RequestModelStream(currentChannel);
    }
toggle:
    if (ms_channel[currentChannel].status != STATUS_LOADING_LARGEFILE)
        currentChannel = 1 - currentChannel;
}

void CStreaming::RetryLoadFile(int32 channel) { // 0x394220
    CPad_StopPadsShaking();
    for (;;) {
        if (ms_channelError != -1)
            CLoadingScreen_Pause();
        if (ms_channelError == -1)
            break;
        StreamChannel& chan = ms_channel[channel];
        if (chan.status == STATUS_LOADING) {
            if (ProcessLoadingChannel(channel)) {
                if (chan.status == STATUS_LOADING_LARGEFILE)
                    ProcessLoadingChannel(channel);
                ms_channelError = -1;
                break;
            }
            continue;
        }
        if (chan.status == STATUS_ERROR) {
            ++chan.attempts;
            int32 status = CdStreamGetStatus(channel);
            if (status == 250)
                continue;
            if (status == 255 && CdStreamGetStatus(channel) == 255)
                continue;
        } else if (chan.status != STATUS_IDLE) {
            continue;
        }
        CdStreamRead(channel, ms_pStreamingBuffer[channel],
                     static_cast<uint32>(chan.loadStart),
                     static_cast<uint32>(chan.loadSize));
        chan.status = STATUS_LOADING;
        chan.loadTime = -600;
    }
    CLoadingScreen_Continue();
}

bool CStreaming::ProcessLoadingChannel(int32 channel) { // 0x394338
    int32 cdStatus = CdStreamGetStatus(channel);
    if (cdStatus == 255 || cdStatus == 250)
        return false;
    StreamChannel& chan = ms_channel[channel];
    if (cdStatus != 0) {
        chan.status = STATUS_ERROR;
        chan.error = cdStatus;
        if (ms_channelError != -1)
            return false;
        ms_channelError = channel;
        RetryLoadFile(channel);
        return true;
    }
    if (chan.status == STATUS_LOADING_LARGEFILE) {
        chan.status = STATUS_IDLE;
        FinishLoadingLargeFile(
            ms_pStreamingBuffer[channel] + (chan.bufferOffset[0] << 11),
            chan.currentLoading[0]);
        chan.currentLoading[0] = -1;
    } else {
        chan.status = STATUS_IDLE;
        for (int32 i = 0; i < 16; ++i) {
            int32 model = chan.currentLoading[i];
            if (model == -1)
                continue;
            CStreamingInfo& info = ms_aInfoForModel[model];
            int32 size = static_cast<int32>(info.m_cdSize) << 11;
            if (model <= 19999 &&
                CModelInfo::ms_modelInfoPtrs[model]->GetModelType() == 6 &&
                ms_vehiclesLoaded.CountMembers() >=
                    desiredNumVehiclesLoaded &&
                !RemoveLoadedVehicle() && !(info.m_flags & 6)) {
                // Quirk: the channel slot is not cleared here.
                RemoveModel(model);
                if (info.m_flags & 6)
                    RequestModel(model, info.m_flags);
                continue;
            }
            // IFP models (and 76 ids past them) skip MakeSpaceFor,
            // which is inlined here (TERAMATI range test).
            if (static_cast<uint32>(model - kIfpBase) >= 0x100)
                MakeSpaceFor(size);
            emu_ArraysShareResource(1);
            ConvertBufferToObject(
                ms_pStreamingBuffer[channel] + (chan.bufferOffset[i] << 11),
                model, 1);
            emu_ArraysShareResource(0);
            if (info.m_status == STREAMING_STATUS_FINISHING) {
                chan.status = STATUS_LOADING_LARGEFILE;
                chan.bufferOffset[0] = chan.bufferOffset[i];
                chan.currentLoading[0] = model;
                if (i == 0)
                    continue;
            }
            chan.currentLoading[i] = -1;
        }
    }
    if (ms_bLoadingBigModel && chan.status != STATUS_LOADING_LARGEFILE) {
        ms_bLoadingBigModel = false;
        for (int32 i = 0; i < 16; ++i)
            ms_channel[1].currentLoading[i] = -1;
    }
    return true;
}

int32 CStreaming::GetDiscInDrive() { // 0x394648
    int32 cdStatus = CdStreamGetStatus(0);
    if (ms_channel[0].status == STATUS_LOADING) {
        CdStreamSync(0);
        ProcessLoadingChannel(0);
        if (ms_channel[0].status == STATUS_LOADING_LARGEFILE)
            ProcessLoadingChannel(0);
        else if (cdStatus != 0)
            return -1;
        else
            goto read;
    } else if (ms_channel[0].status == STATUS_LOADING_LARGEFILE) {
        ProcessLoadingChannel(0);
        if (cdStatus != 0)
            return -1;
        goto read;
    } else if (cdStatus != 0) {
        return -1;
    }
read:
    CdStreamRead(0, ms_pStreamingBuffer[0], 0, 1);
    return 0;
}

void CStreaming::FlushChannels() { // 0x396D1C
    // RenderQueue push/flush inlined (field names BELUM
    // TERBUKTI; offsets/widths TERAMATI).
    void* queue = *reinterpret_cast<void**>(renderQueue);
    At<int32>(queue, 0x428) = 0x31;
    *At<int32*>(queue, 0x420) = 0x31;
    At<char*>(queue, 0x420) += 4;
    if (At<uint8>(queue, 0x3E9))
        OS_MutexObtain(At<void*>(queue, 0x3F0));
    At<char*>(queue, 0x418) = At<char*>(queue, 0x420);
    if (At<uint8>(queue, 0x3E9))
        OS_MutexRelease(At<void*>(queue, 0x3F0));
    if (!At<uint8>(queue, 0x3E8))
        RenderQueue_Process(queue);
    if (At<char*>(queue, 0x418) + 0x400 > At<char*>(queue, 0x400))
        RenderQueue_Flush(queue);
    if (ms_channel[1].status == STATUS_LOADING_LARGEFILE)
        ProcessLoadingChannel(1);
    if (ms_channel[0].status == STATUS_LOADING) {
        CdStreamSync(0);
        ms_channel[0].loadTime = 100;
        ProcessLoadingChannel(0);
    }
    if (ms_channel[0].status == STATUS_LOADING_LARGEFILE)
        ProcessLoadingChannel(0);
    if (ms_channel[1].status == STATUS_LOADING) {
        CdStreamSync(1);
        ms_channel[1].loadTime = 100;
        ProcessLoadingChannel(1);
    }
    if (ms_channel[1].status == STATUS_LOADING_LARGEFILE)
        ProcessLoadingChannel(1);
    TextureDatabaseRuntime_UpdateStreaming(0.0f, true);
}

void CStreaming::RequestFilesInChannel(int32 channel) { // 0x396E70
    for (int32 i = 0; i < 16; ++i) {
        int32 model = ms_channel[channel].currentLoading[i];
        if (model == -1)
            continue;
        uint8 flags = ms_aInfoForModel[model].m_flags;
        RemoveModel(model);
        RequestModel(model, flags);
    }
}

void CStreaming::MakeSpaceFor(int32 size) { // 0x395D10
    // Unsigned comparison in the original.
    while (!(static_cast<uint32>(ms_memoryUsed) <
             ms_memoryAvailable - static_cast<uint32>(size))) {
        if (RemoveLeastUsedModel(32))
            continue;
        DeleteRwObjectsBehindCamera(
            static_cast<int32>(ms_memoryAvailable -
                               static_cast<uint32>(size)));
        break;
    }
}

// --- CStreaming: buffer conversion / loaded vehicles ---

namespace {

struct RwMemoryDescriptor {
    char* buffer;
    int32 size;
};

// Open the shared memory stream over a CD buffer (TERAMATI
// head of ConvertBufferToObject/FinishLoadingLargeFile).
RwStream* OpenMemoryStream(char* buffer, int32 size,
                           RwMemoryDescriptor& descriptor) {
    descriptor.buffer = buffer;
    descriptor.size = size;
    return _rwStreamInitialize(
        reinterpret_cast<RwStream*>(&gStreamingStream), 0, 3, 1,
        &descriptor);
}

CLoadedCarGroup& LoadedCarGroupAt(uint8* base, int32 index = 0) {
    return *reinterpret_cast<CLoadedCarGroup*>(base + index * 0x2E);
}

bool ModelInCarGroup(int32 group, int32 model) {
    int32 count =
        reinterpret_cast<int16*>(CPopulation_m_nNumCarsInGroup)[group];
    uint16* members = reinterpret_cast<uint16*>(CPopulation_m_CarGroups) +
                      group * 23;
    for (int32 i = 0; i < count; ++i) {
        if (members[i] == model)
            return true;
    }
    return false;
}

} // namespace

bool CStreaming::ConvertBufferToObject(char* buffer, int32 model,
                                       int32 /*flags*/) { // 0x395114
    CStreamingInfo& info = ms_aInfoForModel[model];
    int32 size = static_cast<int32>(info.m_cdSize) << 11;
    RwMemoryDescriptor descriptor;
    RwStream* stream = OpenMemoryStream(buffer, size, descriptor);
    auto fail = [&]() {
        RemoveModel(model);
        RequestModel(model, info.m_flags);
        RwStreamClose(stream, &descriptor);
        return false;
    };
    auto finish = [&](bool addToLoadedList) {
        if (addToLoadedList && !(info.m_flags & 6))
            info.AddToList(ms_pStartLoadedList);
        if (info.m_status != STREAMING_STATUS_FINISHING) {
            info.m_status = STREAMING_STATUS_LOADED;
            ms_memoryUsed += size;
        }
        return true;
    };
    if (model > 19999) {
        if (static_cast<uint32>(model - kColBase) <= 0xFE) {
            if (!CColStore_LoadCol(model - kColBase,
                                   reinterpret_cast<uint8*>(buffer), size))
                return fail();
        } else if (static_cast<uint32>(model - kIplBase) <= 0xFF) {
            if (!CIplStore_LoadIpl(model - kIplBase,
                                   reinterpret_cast<uint8*>(buffer), size))
                return fail();
        } else if (static_cast<uint32>(model - kDatBase) <= 0x3F) {
            CPathFind_LoadPathFindData(ThePaths, stream, model - kDatBase);
        } else if (static_cast<uint32>(model - kIfpBase) <= 0xB3) {
            if (!(info.m_flags & 0xE) &&
                !AreAnimsUsedByRequestedModels(model - kIfpBase)) {
                RemoveModel(model);
                RequestModel(model, info.m_flags);
                RwStreamClose(stream, &descriptor);
                return false;
            }
            CAnimManager_LoadAnimFile(stream, true, nullptr);
            CAnimManager_CreateAnimAssocGroups();
        } else if (static_cast<uint32>(model - kRrrBase) <= 0x1DA) {
            CVehicleRecording_Load(stream, model - kRrrBase, size);
        } else if (model >= kScmBase) {
            CStreamedScripts_LoadStreamedScript(
                CTheScripts_StreamedScripts, stream, model - kScmBase);
        }
        RwStreamClose(stream, &descriptor);
        // TXD, IFP and SCM entries join the loaded list (when
        // not game/mission required); COL/IPL/DAT/RRR do not.
        bool add = model < kColBase || model >= kScmBase ||
                   static_cast<uint32>(model - kIfpBase) <= 0xB3;
        return finish(add);
    }
    CBaseModelInfo* modelInfo = CModelInfo::ms_modelInfoPtrs[model];
    int64 animFile = static_cast<int64>(modelInfo->GetAnimFileIndex());
    modelNightBoost = model == 16757 || model == 17003 || model == 17198;
    modelForceColorAlpha = model == 13675;
    bool animRefAdded = false;
    if (animFile != -1) {
        // Anim block entry 0x20, loaded byte at +0x10.
        if (!At<uint8>(CAnimManager_ms_aAnimBlocks, animFile * 0x20 + 0x10))
            return fail();
        CAnimManager_AddAnimBlockRef(static_cast<int32>(animFile));
        animRefAdded = true;
    }
    CTxdStore_SetCurrentTxd(modelInfo->m_txdIndex, GetModelCDName(model));
    bool ok;
    if (modelInfo->GetRwModelType() == 1) {
        struct ChunkHeader {
            int32 type;
            int32 length;
            int32 version;
            int32 build;
        } header;
        RwStreamReadChunkHeaderInfo(
            stream, reinterpret_cast<RwChunkHeaderInfo*>(&header));
        RtDict* dict = nullptr;
        if (header.type == 0x2B) {
            dict = static_cast<RtDict*>(
                RtDictSchemaStreamReadDict(_rpUVAnimDictSchema, stream));
            RtDictSchemaSetCurrentDict(_rpUVAnimDictSchema, dict);
        }
        RwStreamClose(stream, &descriptor);
        stream = OpenMemoryStream(buffer, size, descriptor);
        ok = CFileLoader_LoadAtomicFile(stream, static_cast<uint32>(model));
        if (dict)
            RtDictDestroy(dict);
    } else {
        modelInfo->GetModelType(); // result unused (TERAMATI)
        ok = CFileLoader_LoadClumpFile(stream, static_cast<uint32>(model));
    }
    if (info.m_status == STREAMING_STATUS_FINISHING) {
        if (!ok)
            return fail();
        RwStreamClose(stream, &descriptor);
        return finish(false);
    }
    if (animRefAdded)
        CAnimManager_RemoveAnimBlockRefWithoutDelete(
            static_cast<int32>(animFile));
    if (!ok)
        return fail();
    if (modelInfo->GetModelType() == 6)
        AddToLoadedVehiclesList(model);
    RwStreamClose(stream, &descriptor);
    if (modelInfo->GetModelType() == 6 || modelInfo->GetModelType() == 7)
        return finish(false);
    CAtomicModelInfo* atomic = modelInfo->AsAtomicModelInfoPtr();
    if (atomic)
        At<uint8>(atomic, 0x26) = (info.m_flags & 0x24) ? 0xFF : 0;
    return finish(true);
}

bool CStreaming::FinishLoadingLargeFile(char* buffer,
                                        int32 model) { // 0x395948
    CStreamingInfo& info = ms_aInfoForModel[model];
    if (info.m_status != STREAMING_STATUS_FINISHING) {
        if (model <= 19999)
            CModelInfo::ms_modelInfoPtrs[model]->RemoveRef();
        return false;
    }
    int32 size = static_cast<int32>(info.m_cdSize) << 11;
    RwMemoryDescriptor descriptor;
    RwStream* stream = OpenMemoryStream(buffer, size, descriptor);
    bool ok;
    if (model <= 19999) {
        CBaseModelInfo* modelInfo = CModelInfo::ms_modelInfoPtrs[model];
        CTxdStore_SetCurrentTxd(modelInfo->m_txdIndex, nullptr);
        ok = CFileLoader_FinishLoadClumpFile(
            stream, static_cast<uint32>(model));
        if (ok)
            AddToLoadedVehiclesList(model);
        modelInfo->RemoveRef();
        CTxdStore_RemoveRefWithoutDelete(modelInfo->m_txdIndex);
        int64 animFile = static_cast<int64>(modelInfo->GetAnimFileIndex());
        if (animFile != -1)
            CAnimManager_RemoveAnimBlockRefWithoutDelete(
                static_cast<int32>(modelInfo->GetAnimFileIndex()));
    } else if (model <= 24999) {
        int32 txd = model - kTxdBase;
        CTxdStore_AddRef(txd);
        ok = CTxdStore_FinishLoadTxd(txd, stream);
        CTxdStore_RemoveRefWithoutDelete(txd);
    } else {
        ok = true; // uninitialised in the original (BELUM TERBUKTI)
    }
    RwStreamClose(stream, &descriptor);
    info.m_status = STREAMING_STATUS_LOADED;
    ms_memoryUsed += size;
    if (!ok) {
        RemoveModel(model);
        RequestModel(model, info.m_flags);
        return false;
    }
    return true;
}

bool CStreaming::AddToLoadedVehiclesList(int32 model) { // 0x3956BC
    At<uint8>(CModelInfo::ms_modelInfoPtrs[model], 0x80) = 0;
    if (ModelInCarGroup(29, model)) { // boats
        LoadedCarGroupAt(CPopulation_m_LoadedBoats).AddMember(model);
    } else if (IsCarModelNeededInCurrentZone(model)) {
        LoadedCarGroupAt(CPopulation_m_AppropriateLoadedCars)
            .AddMember(model);
    } else {
        LoadedCarGroupAt(CPopulation_m_InAppropriateLoadedCars)
            .AddMember(model);
    }
    for (int32 gang = 0; gang < 10; ++gang) {
        if (ModelInCarGroup(18 + gang, model))
            LoadedCarGroupAt(CPopulation_m_LoadedGangCars, gang)
                .AddMember(model);
    }
    ms_vehiclesLoaded.AddMember(model);
    return true;
}

bool CStreaming::AreAnimsUsedByRequestedModels(int32 anim) { // 0x3957E4
    for (CStreamingInfo* info = ms_pStartRequestedList->GetNext();
         info != ms_pEndRequestedList; info = info->GetNext()) {
        int32 model = ModelIndex(info);
        if (model <= 19999 &&
            static_cast<int64>(
                CModelInfo::ms_modelInfoPtrs[model]->GetAnimFileIndex()) ==
                anim)
            return true;
    }
    for (int32 channel = 0; channel < 2; ++channel) {
        for (int32 i = 0; i < 16; ++i) {
            int32 model = ms_channel[channel].currentLoading[i];
            if (model != -1 && model <= 19999 &&
                static_cast<int64>(CModelInfo::ms_modelInfoPtrs[model]
                                       ->GetAnimFileIndex()) == anim)
                return true;
        }
    }
    return false;
}

namespace {

// First removable member of a loaded-car group: no refs, not
// game/mission required, loaded (TERAMATI x3 in
// RemoveLoadedVehicle).
bool RemoveFirstRemovableCar(CLoadedCarGroup& group) {
    for (int32 i = 0; i < group.CountMembers(); ++i) {
        int32 model = group.GetMember(i);
        if (static_cast<uint16>(
                CModelInfo::ms_modelInfoPtrs[model]->m_numRefs) == 0 &&
            !(CStreaming::ms_aInfoForModel[model].m_flags & 6) &&
            CStreaming::ms_aInfoForModel[model].m_status ==
                STREAMING_STATUS_LOADED) {
            CStreaming::RemoveModel(model);
            return true;
        }
    }
    return false;
}

} // namespace

bool CStreaming::RemoveLoadedVehicle() { // 0x395B10
    if (RemoveFirstRemovableCar(
            LoadedCarGroupAt(CPopulation_m_InAppropriateLoadedCars)))
        return true;
    CLoadedCarGroup& boats = LoadedCarGroupAt(CPopulation_m_LoadedBoats);
    if (boats.CountMembers() > (m_bBoatsNeeded ? 2 : 0) &&
        RemoveFirstRemovableCar(boats))
        return true;
    CLoadedCarGroup sortedCars =
        LoadedCarGroupAt(CPopulation_m_AppropriateLoadedCars);
    sortedCars.SortBasedOnUsage();
    return RemoveFirstRemovableCar(sortedCars);
}

void CStreaming::RemoveCarModel(int32 model) { // 0x394F58
    LoadedCarGroupAt(CPopulation_m_AppropriateLoadedCars).RemoveMember(model);
    LoadedCarGroupAt(CPopulation_m_InAppropriateLoadedCars)
        .RemoveMember(model);
    LoadedCarGroupAt(CPopulation_m_LoadedBoats).RemoveMember(model);
    for (int32 gang = 0; gang < 11; ++gang)
        LoadedCarGroupAt(CPopulation_m_LoadedGangCars, gang)
            .RemoveMember(model);
    ms_vehiclesLoaded.RemoveMember(model);
    CPopulation_RemoveSpecificDriverModelsForCar(model);
}

void CStreaming::RequestVehicleUpgrade(int32 model, int32 flags) { // 0x395044
    RequestModel(model, flags);
    int16 other = CVehicleModelInfo_CLinkedUpgradeList_FindOtherUpgrade(
        CVehicleModelInfo_ms_linkedUpgrades, static_cast<int16>(model));
    if (other != -1)
        RequestModel(other, flags);
}

bool CStreaming::HasVehicleUpgradeLoaded(int32 model) { // 0x395098
    if (ms_aInfoForModel[model].m_status != STREAMING_STATUS_LOADED)
        return false;
    int16 other = CVehicleModelInfo_CLinkedUpgradeList_FindOtherUpgrade(
        CVehicleModelInfo_ms_linkedUpgrades, static_cast<int16>(model));
    if (other == -1)
        return true;
    return ms_aInfoForModel[other].m_status == STREAMING_STATUS_LOADED;
}

// --- CStreaming: CD scheduling ---

int32 CStreaming::GetNextFileOnCd(int32 posn, bool bPriority) { // 0x395D7C
    for (;;) {
        int32 bestModel = -1;
        uint32 bestPosn = 0xFFFFFFFFu;
        int32 nextModel = -1;
        uint32 nextPosn = 0xFFFFFFFFu;
        for (CStreamingInfo* info = ms_pStartRequestedList->GetNext();
             info != ms_pEndRequestedList; info = info->GetNext()) {
            if (bPriority && ms_numPriorityRequests != 0 &&
                !(info->m_flags & STREAMING_DONT_REMOVE))
                continue;
            int32 model = ModelIndex(info);
            bool candidate;
            if (model <= 19999) {
                int64 animFile = static_cast<int64>(
                    CModelInfo::ms_modelInfoPtrs[model]->GetAnimFileIndex());
                if (animFile == -1) {
                    candidate = true;
                } else if ((ms_aInfoForModel[animFile + kIfpBase].m_status |
                            2) == 3) {
                    candidate = true;
                } else {
                    RequestModel(static_cast<int32>(animFile) + kIfpBase,
                                 STREAMING_PRIORITY_REQUEST);
                    candidate = false;
                }
            } else if (model <= 24999) {
                // TXD pool entry 0x40, parent TXD int16 at +0x0A.
                void* pool = *reinterpret_cast<void**>(CTxdStore_ms_pTxdPool);
                int16 parent = At<int16>(
                    static_cast<char*>(pool) + (model - kTxdBase) * 0x40,
                    0x0A);
                if (parent == -1) {
                    candidate = true;
                } else if ((ms_aInfoForModel[parent + kTxdBase].m_status |
                            2) == 3) {
                    candidate = true;
                } else {
                    RequestModel(parent + kTxdBase,
                                 STREAMING_PRIORITY_REQUEST);
                    candidate = false;
                }
            } else if (static_cast<uint32>(model - kIfpBase) <= 0xB3) {
                // IFP only streams when model 7 is loaded and no
                // cutscene is processing (TERAMATI).
                candidate = !CCutsceneMgr_ms_cutsceneProcessing &&
                            ms_aInfoForModel[7].m_status ==
                                STREAMING_STATUS_LOADED;
            } else {
                candidate = true;
            }
            if (!candidate)
                continue;
            uint32 filePosn = ms_files[info->m_image].m_lsn + info->m_cdPosn;
            if (filePosn < bestPosn) {
                bestModel = model;
                bestPosn = filePosn;
            }
            if (filePosn >= static_cast<uint32>(posn) &&
                filePosn < nextPosn) {
                nextModel = model;
                nextPosn = filePosn;
            }
        }
        int32 result = nextModel != -1 ? nextModel : bestModel;
        if (result != -1 || ms_numPriorityRequests == 0)
            return result;
        // Priority requests exist but none was eligible: clear
        // the count and retry without the priority filter.
        bPriority = false;
        ms_numPriorityRequests = 0;
    }
}

int32 CStreaming::GetCdImageOffset(int32 posn) { // 0x396018
    uint32 lastOffset = ms_imageOffsets[ms_lastImageRead];
    if (lastOffset < static_cast<uint32>(posn) &&
        lastOffset + ms_imageSize >= static_cast<uint32>(posn))
        return static_cast<int32>(lastOffset);
    int32 best = -1;
    int32 bestDist = 0x7FFFFFFF;
    for (int32 i = 0; i < 6; ++i) {
        int32 offset = static_cast<int32>(ms_imageOffsets[i]);
        if (offset == -1)
            continue;
        int32 dist = offset < posn
                         ? posn - offset - static_cast<int32>(ms_imageSize)
                         : offset - posn;
        if (CFileMgr_ms_dualLayer) {
            int32 layer = CFileMgr_ms_layerStart;
            // Only images on the same layer side as posn count
            // (unsigned comparisons, TERAMATI unrolled x6).
            if (static_cast<uint32>(layer) > static_cast<uint32>(posn) &&
                static_cast<uint32>(offset) > static_cast<uint32>(layer))
                continue;
            if (static_cast<uint32>(layer) < static_cast<uint32>(posn) &&
                static_cast<uint32>(offset) < static_cast<uint32>(layer))
                continue;
        }
        if (dist < bestDist) {
            bestDist = dist;
            best = i;
        }
    }
    ms_lastImageRead = static_cast<uint32>(best);
    // Quirk: best == -1 reads ms_imageOffsets[-1].
    return static_cast<int32>(ms_imageOffsets[best]);
}

void CStreaming::RequestModelStream(int32 channel) { // 0x3963D0
    int32 model = GetNextFileOnCd(CdStreamGetLastPosn(), true);
    int32 size = 0; // retained across iterations (TERAMATI)
    int32 startPosn = 0;
    while (model != -1) {
        CStreamingInfo& info = ms_aInfoForModel[model];
        if (static_cast<uint32>(model - kIfpBase) <= 0xB3 &&
            !(info.m_flags & 0xE) &&
            !AreAnimsUsedByRequestedModels(model - kIfpBase)) {
            RemoveModel(model);
            if (info.m_cdSize) {
                size = static_cast<int32>(info.m_cdSize);
                startPosn = ms_files[info.m_image].m_lsn + info.m_cdPosn;
            }
            model = GetNextFileOnCd(size + startPosn, true);
            continue;
        }
        break;
    }
    if (model == -1)
        return;
    {
        CStreamingInfo& info = ms_aInfoForModel[model];
        if (info.m_cdSize) {
            size = static_cast<int32>(info.m_cdSize);
            startPosn = ms_files[info.m_image].m_lsn + info.m_cdPosn;
        }
    }
    if (static_cast<uint32>(size) >
        static_cast<uint32>(ms_streamingBufferSize)) {
        if (channel == 1 || ms_channel[1].status != STATUS_IDLE)
            return;
        ms_bLoadingBigModel = true;
    }
    StreamChannel& chan = ms_channel[channel];
    int32 slot = 0;
    int32 bufferUsed = 0;
    int32 numFiles = 0;
    bool hasPed = false;
    bool hasVehicleOrBig = false;
    for (;;) {
        CStreamingInfo& info = ms_aInfoForModel[model];
        if (info.m_status != STREAMING_STATUS_REQUESTED)
            break;
        if (info.m_cdSize)
            size = static_cast<int32>(info.m_cdSize);
        if (ms_numPriorityRequests != 0 &&
            !(info.m_flags & STREAMING_DONT_REMOVE))
            break;
        bool bigOrVehicle;
        if (model <= 19999) {
            uint8 type = CModelInfo::ms_modelInfoPtrs[model]->GetModelType();
            if ((hasPed && type == 7) || (hasVehicleOrBig && type == 6))
                break;
            int64 animFile = static_cast<int64>(
                CModelInfo::ms_modelInfoPtrs[model]->GetAnimFileIndex());
            if (animFile != -1 &&
                (ms_aInfoForModel[animFile + kIfpBase].m_status | 2) != 3)
                break;
            bigOrVehicle = type == 6;
            hasPed = hasPed || type == 7;
        } else if (static_cast<uint32>(model - kIfpBase) <= 0xB3) {
            if (CCutsceneMgr_ms_cutsceneProcessing ||
                ms_aInfoForModel[7].m_status != STREAMING_STATUS_LOADED)
                break;
            bigOrVehicle = size > 200;
        } else {
            bigOrVehicle = size > 200;
            if (hasVehicleOrBig && bigOrVehicle)
                break;
        }
        chan.currentLoading[slot] = model;
        chan.bufferOffset[slot] = bufferUsed;
        int32 total = bufferUsed + size;
        if (slot >= 1 && total > ms_streamingBufferSize)
            break; // slot overwritten by the memset below
        info.m_status = STREAMING_STATUS_READING;
        info.RemoveFromList();
        --ms_numModelsRequested;
        if (info.m_flags & STREAMING_DONT_REMOVE) {
            info.m_flags = static_cast<uint8>(info.m_flags &
                                              ~STREAMING_DONT_REMOVE);
            --ms_numPriorityRequests;
        }
        ++numFiles;
        bufferUsed = total;
        hasVehicleOrBig = hasVehicleOrBig || bigOrVehicle;
        if (slot > 14) {
            slot = numFiles;
            break;
        }
        int16 next = info.m_nextModelOnCd;
        ++slot;
        if (next == -1) {
            slot = numFiles;
            break;
        }
        model = next;
    }
    if (slot <= 15)
        std::memset(&chan.currentLoading[slot], 0xFF,
                    (16 - slot) * sizeof(int32));
    CdStreamRead(channel, ms_pStreamingBuffer[channel],
                 static_cast<uint32>(startPosn),
                 static_cast<uint32>(bufferUsed));
    chan.status = STATUS_LOADING;
    chan.loadStart = startPosn;
    chan.loadSize = bufferUsed;
    chan.attempts = 0;
    if (gbForceLayerRead)
        gbForceLayerRead = false;
}

void CStreaming::LoadAllRequestedModels(bool bPriorityOnly) { // 0x396B28
    static bool inLoadAll; // 0x972E96
    if (inLoadAll)
        return;
    inLoadAll = true;
    FlushChannels();
    int32 attempts = ms_numModelsRequested * 2;
    if (attempts <= 10)
        attempts = 10;
    int32 channel = 0;
    for (;;) {
        bool hasRequested =
            ms_pEndRequestedList->GetPrev() != ms_pStartRequestedList;
        bool busy = ms_channel[0].status != STATUS_IDLE ||
                    ms_channel[1].status != STATUS_IDLE;
        if (--attempts < 0 || (!hasRequested && !busy))
            break;
        if (ms_bLoadingBigModel)
            channel = 0;
        if (ms_channel[channel].status != STATUS_IDLE) {
            CdStreamSync(channel);
            ms_channel[channel].loadTime = 100;
            if (ms_channel[channel].status == STATUS_LOADING)
                ProcessLoadingChannel(channel);
            if (ms_channel[channel].status == STATUS_LOADING_LARGEFILE)
                ProcessLoadingChannel(channel);
        }
        if (ms_numPriorityRequests == 0 && bPriorityOnly)
            break;
        if (!ms_bLoadingBigModel) {
            int32 other = 1 - channel;
            if (ms_channel[other].status == STATUS_IDLE)
                RequestModelStream(other);
            if (ms_channel[channel].status == STATUS_IDLE)
                RequestModelStream(channel);
        }
        if (ms_channel[0].status == STATUS_IDLE &&
            ms_channel[1].status == STATUS_IDLE)
            break;
        channel = 1 - channel;
    }
    FlushChannels();
    inLoadAll = false;
    TextureDatabaseRuntime_UpdateStreaming(0.0f, true);
}

// --- CStreaming: buildings / RwObject instances / special models ---

namespace {

// Reverse pool walk shared by the building/dummy/object
// scans: pool {entries +0x00, free-flag bytes +0x08 (sign =
// free), count +0x10} (TERAMATI).
template <typename Fn>
void ForEachPoolEntryReverse(void* pool, int32 entrySize, Fn&& fn) {
    int32 count = At<int32>(pool, 0x10);
    char* entries = At<char*>(pool, 0);
    int8* freeFlags = At<int8*>(pool, 8);
    for (int32 i = count - 1; i >= 0; --i) {
        if (freeFlags[i] < 0)
            continue;
        fn(reinterpret_cast<CEntity*>(entries + i * entrySize));
    }
}

bool StreamingDontDeleteOrRendered(CEntity* entity) {
    return (At<uint8>(entity, 0x29) & 0x24) != 0;
}

} // namespace

void CStreaming::LoadSceneCollision(const CVector& posn) { // 0x39769C
    CColStore_LoadCollision(posn, true);
    CIplStore_LoadIpls(posn, true);
    LoadAllRequestedModels(false);
}

void CStreaming::DeleteRwObjectsInSectorList(CPtrList& list, int32 x,
                                             int32 y) { // 0x3976E0
    for (void* node = At<void*>(&list, 0); node;) {
        CEntity* entity = At<CEntity*>(node, 0);
        node = At<void*>(node, 8);
        if (x >= 0 && !CEntity_LivesInThisNonOverlapSector(entity, x, y))
            continue;
        if (!StreamingDontDeleteOrRendered(entity))
            entity->DeleteRwObject();
    }
}

void CStreaming::RequestBigBuildings(const CVector& posn) { // 0x397270
    void* cameraField = At<void*>(reinterpret_cast<char*>(&TheCamera), 0x930);
    float dist = At<float>(cameraField, 0xAC);
    ForEachPoolEntryReverse(CPools_ms_pBuildingPool, 0x60,
                            [&](CEntity* entity) {
        if ((At<uint8>(entity, 0x29) & 1) && // bIsBIGBuilding
            CRenderer_ShouldModelBeStreamed(entity, posn, dist))
            RequestModel(entity->m_nModelIndex, 0);
    });
}

void CStreaming::LoadZoneVehicle(const CVector& posn) { // 0x39732C
    if (!CPopCycle_m_pCurrZoneInfo)
        return;
    CTheZones_GetZoneInfo(&posn, nullptr);
    int32 model = CCarCtrl_ChooseCarModelToLoad(
        CPopCycle_PickARandomGroupOfOtherPeds());
    if (model >= 0)
        RequestModel(model, STREAMING_PRIORITY_REQUEST);
}

void CStreaming::RemoveBigBuildings() { // 0x3978F0
    ForEachPoolEntryReverse(CPools_ms_pBuildingPool, 0x60,
                            [&](CEntity* entity) {
        uint64 flags = At<uint64>(entity, 0x28);
        if (!(flags & (1u << 8)) || (flags & (1u << 13)))
            return;
        entity->DeleteRwObject();
        if (static_cast<uint16>(CModelInfo::ms_modelInfoPtrs
                                    [entity->m_nModelIndex]
                                        ->m_numRefs) == 0)
            RemoveModel(entity->m_nModelIndex);
    });
}

void CStreaming::RequestAllModels() { // 0x397B84
    auto request = [](CEntity* entity) {
        RequestModel(entity->m_nModelIndex, 0);
    };
    ForEachPoolEntryReverse(CPools_ms_pBuildingPool, 0x60, request);
    ForEachPoolEntryReverse(CPools_ms_pDummyPool, 0x60, request);
}

void CStreaming::RemoveBuildingsNotInArea(int32 area) { // 0x3979AC
    auto notInArea = [&](CEntity* entity) {
        return entity->m_pRwObject && entity->m_areaCode != 13 &&
               entity->m_areaCode != area;
    };
    ForEachPoolEntryReverse(CPools_ms_pBuildingPool, 0x60,
                            [&](CEntity* entity) {
        if (notInArea(entity) &&
            !(At<uint8>(entity, 0x29) & 0x21))
            entity->DeleteRwObject();
    });
    ForEachPoolEntryReverse(CPools_ms_pObjectPool, 0x220,
                            [&](CEntity* entity) {
        if (notInArea(entity) && !(At<uint8>(entity, 0x29) & 0x20) &&
            At<uint8>(entity, 0x1A0) == 1)
            entity->DeleteRwObject();
    });
    ForEachPoolEntryReverse(CPools_ms_pDummyPool, 0x60,
                            [&](CEntity* entity) {
        if (notInArea(entity) && !(At<uint8>(entity, 0x29) & 0x20))
            entity->DeleteRwObject();
    });
}

void CStreaming::DeleteRwObjectsAfterDeath(
    const CVector& posn) { // 0x397760
    int32 centerX = FloorToInt(posn.x / 50.0f + 60.0f);
    int32 centerY = FloorToInt(posn.y / 50.0f + 60.0f);
    auto deleteList = [](void* head) {
        for (void* node = head; node;) {
            CEntity* entity = At<CEntity*>(node, 0);
            node = At<void*>(node, 8);
            if (!StreamingDontDeleteOrRendered(entity))
                entity->DeleteRwObject();
        }
    };
    for (int32 x = 0; x < 120; ++x) {
        if (std::fabs(static_cast<float>(centerX - x)) <= 3.0f)
            continue;
        for (int32 y = 0; y < 120; ++y) {
            if (std::fabs(static_cast<float>(centerY - y)) <= 3.0f)
                continue;
            uint8* sector = CWorld_ms_aSectors + (y * 120 + x) * 0x10;
            deleteList(At<void*>(sector, 0));
            uint8* repeat = CWorld_ms_aRepeatSectors +
                            (((y & 15) << 4) | (x & 15)) * 0x18;
            deleteList(At<void*>(repeat, 0x10));
            deleteList(At<void*>(sector, 8));
        }
    }
}

CLink<CEntity*>* CStreaming::AddEntity(CEntity* entity) { // 0x398CE4
    // Vehicle entities (type 2) are not tracked.
    if ((At<uint8>(entity, 0x5A) & 6) == 2)
        return nullptr;
    CLink<CEntity*>* link = ms_rwObjectInstances.GetFirstFreeLink();
    if (!link) {
        // Evict: delete RwObjects from the tail until a link
        // frees up (TERAMATI; loop shape simplified).
        for (CLink<CEntity*>* tail = ms_rwObjectInstances.m_lastLink.m_pPrev;
             tail != &ms_rwObjectInstances.m_firstLink;
             tail = tail->m_pPrev) {
            if (!StreamingDontDeleteOrRendered(tail->item))
                tail->item->DeleteRwObject();
            link = ms_rwObjectInstances.GetFirstFreeLink();
            if (link)
                break;
        }
        if (!link)
            return nullptr;
    }
    CLinkList<CEntity*>::RemoveLink(link);
    link->item = entity;
    ms_rwObjectInstances.InsertLink(link);
    return link;
}

void CStreaming::StartRenderEntities() { // 0x398DCC
    pCurrentRenderLink = &ms_rwObjectInstances.m_firstLink;
}

void CStreaming::RenderEntity(CLink<CEntity*>* link) { // 0x398DE0
    if (!link || pCurrentRenderLink == link)
        return;
    CLinkList<CEntity*>::RemoveLink(link);
    link->m_pPrev = pCurrentRenderLink;
    link->m_pNext = pCurrentRenderLink->m_pNext;
    pCurrentRenderLink->m_pNext->m_pPrev = link;
    pCurrentRenderLink->m_pNext = link;
    pCurrentRenderLink = link;
}

void CStreaming::RemoveEntity(CLink<CEntity*>* link) { // 0x398E24
    if (!link)
        return;
    if (pCurrentRenderLink == link)
        pCurrentRenderLink = link->m_pPrev;
    CLinkList<CEntity*>::RemoveLink(link);
    ms_rwObjectInstances.InsertFreeLink(link);
}

void CStreaming::SetModelIsDeletable(int32 model) { // 0x399090
    CStreamingInfo& info = ms_aInfoForModel[model];
    uint8 flags = info.m_flags;
    info.m_flags = static_cast<uint8>(flags & ~STREAMING_GAME_REQUIRED);
    // TERAMATI disasm 0x399090: clear game bit (and 0xFD),
    // return only if mission bit set (tbnz #2).
    if (flags & STREAMING_MISSION_REQUIRED)
        return;
    if (info.m_status == STREAMING_STATUS_LOADED) {
        if (!info.InList())
            info.AddToList(ms_pStartLoadedList);
    } else if (!(flags & STREAMING_PRIORITY_REQUEST)) {
        RemoveModel(model);
    }
}

bool CStreaming::CarIsCandateForRemoval(int32 model) { // 0x39C13C
    if (static_cast<uint16>(
            CModelInfo::ms_modelInfoPtrs[model]->m_numRefs) != 0)
        return false;
    if (ms_aInfoForModel[model].m_flags & 6)
        return false;
    return ms_aInfoForModel[model].m_status == STREAMING_STATUS_LOADED;
}

bool CStreaming::WeAreTryingToPhaseVehicleOut(int32 model) { // 0x39B7C4
    CStreamingInfo& info = ms_aInfoForModel[model];
    if (info.m_status != STREAMING_STATUS_LOADED)
        return false;
    if (info.m_nextIndex >= 0)
        return true;
    return info.m_prevIndex >= 0;
}

bool CStreaming::PlayerIsFlyingFast() { // 0x39B654
    CEntity* vehicle = FindPlayerVehicle(-1, false);
    if (!vehicle)
        return false;
    int32 vehicleType = At<int32>(vehicle, 0x738);
    if (vehicleType == 4)
        return true;
    if (vehicleType != 3)
        return false;
    float speedX = At<float>(vehicle, 0x68);
    float speedY = At<float>(vehicle, 0x6C);
    return std::sqrt(speedX * speedX + speedY * speedY) > 0.1f;
}

void CStreaming::RequestSpecialModel(int32 model, const char* name,
                                     int32 flags) { // 0x399154
    CBaseModelInfo* modelInfo = CModelInfo::ms_modelInfoPtrs[model];
    CStreamingInfo& info = ms_aInfoForModel[model];
    if (CKeyGen::GetUppercaseKey(name) == modelInfo->m_hashKey &&
        info.m_cdSize != 0) {
        RequestModel(model, flags);
        return;
    }
    if (modelInfo->m_numRefs >= 1) {
        ForEachPoolEntryReverse(CPools_ms_pPedPool, 0x9C8,
                                [&](CEntity* entity) {
            if (modelInfo->m_numRefs > 0 &&
                entity->m_nModelIndex == model && !CPed_IsPlayer(entity) &&
                CPed_CanBeDeletedEvenInVehicle(entity))
                CTheScripts_RemoveThisPed(entity);
        });
        ForEachPoolEntryReverse(CPools_ms_pObjectPool, 0x220,
                                [&](CEntity* entity) {
            if (entity->m_nModelIndex == model &&
                CObject_CanBeDeleted(entity)) {
                CWorld_Remove(entity);
                CWorld_RemoveReferencesToDeletedObject(entity);
                // Virtual deleting destructor (vtable +0x08).
                using DtorFn = void (*)(CEntity*);
                At<DtorFn>(*reinterpret_cast<void**>(entity), 0x08)(entity);
            }
        });
    }
    uint32 oldHash = modelInfo->m_hashKey;
    modelInfo->m_hashKey = CKeyGen::GetUppercaseKey(name);
    std::strcpy(modelInfo->m_modelName, name);
    CBaseModelInfo* match = nullptr;
    for (int32 i = 0; i < 1000; ++i) {
        CBaseModelInfo* other = CModelInfo::ms_modelInfoPtrs[i];
        if (other && other->m_hashKey == oldHash)
            match = other; // last match wins (quirk)
    }
    if (match && match->m_txdIndex != -1) {
        void* pool = *reinterpret_cast<void**>(CTxdStore_ms_pTxdPool);
        void* txdEntry =
            static_cast<char*>(pool) + match->m_txdIndex * 0x40;
        if (At<void*>(txdEntry, 0)) {
            CTxdStore_AddRef(match->m_txdIndex);
            RemoveModel(model);
            CTxdStore_RemoveRefWithoutDelete(match->m_txdIndex);
        } else {
            RemoveModel(model);
        }
    } else {
        RemoveModel(model);
    }
    uint32 posn = 0, size = 0; // uninitialised in the original
    ms_pExtraObjectsDir->FindItem(name, posn, size);
    modelInfo->ClearTexDictionary();
    if (CTxdStore_FindTxdSlot(name) != -1)
        modelInfo->SetTexDictionary(name, "gta3");
    else
        modelInfo->SetTexDictionary("generic", "txd");
    info.m_cdPosn = posn & 0xFFFFFF;
    info.m_cdSize = size;
    info.m_image = static_cast<uint8>(posn >> 24);
    info.m_nextModelOnCd = -1;
    RequestModel(model, flags);
}

void CStreaming::RequestPlayerSection(int32 model, const char* name,
                                      int32 flags) { // 0x399494
    CBaseModelInfo* modelInfo = CModelInfo::ms_modelInfoPtrs[model];
    if (CKeyGen::GetUppercaseKey(name) == modelInfo->m_hashKey) {
        RequestModel(model, flags);
        return;
    }
    RemoveModel(model);
    modelInfo->m_hashKey = CKeyGen::GetUppercaseKey(name);
    std::strcpy(modelInfo->m_modelName, name);
    modelInfo->m_flags = static_cast<uint16>(modelInfo->m_flags | 0x200);
    uint32 posn = 0, size = 0; // uninitialised in the original
    ms_pExtraObjectsDir->FindItem(name, posn, size);
    CStreamingInfo& info = ms_aInfoForModel[model];
    info.m_cdPosn = posn & 0xFFFFFF;
    info.m_cdSize = size;
    info.m_image = static_cast<uint8>(posn >> 24);
    RequestModel(model, flags);
}

void CStreaming::RequestFile(int32 model, int32 posn, int32 size,
                             int32 image, int32 flags) { // 0x399564
    CStreamingInfo& info = ms_aInfoForModel[model];
    if (info.m_cdSize != 0 &&
        static_cast<int32>(info.m_cdSize) == size &&
        static_cast<int32>(ms_files[info.m_image].m_lsn + info.m_cdPosn) ==
            (posn | (image << 24))) {
        RequestModel(model, flags);
        return;
    }
    RemoveModel(model);
    info.m_cdPosn = static_cast<uint32>(posn) & 0xFFFFFF;
    info.m_cdSize = static_cast<uint32>(size);
    info.m_image = static_cast<uint8>(image);
    RequestModel(model, flags);
}

void CStreaming::RequestSpecialChar(int32 model, const char* name,
                                    int32 flags) { // 0x39B2A0
    RequestSpecialModel(model + 290, name, flags);
}

bool CStreaming::HasSpecialCharLoaded(int32 model) { // 0x39B2A8
    return ms_aInfoForModel[model + 290].m_status ==
           STREAMING_STATUS_LOADED;
}

void CStreaming::SetSpecialCharIsDeletable(int32 model) { // 0x39B2CC
    SetModelIsDeletable(model + 290); // inlined in the original
}

void CStreaming::SetMissionDoesntRequireSpecialChar(
    int32 model) { // 0x39B390
    ClearMissionRequired(model + 290); // inlined in the original
}

void CStreaming::PossiblyStreamCarOutAfterCreation(
    int32 model) { // 0x39B6C4
    if ((At<uint8>(CModelInfo::ms_modelInfoPtrs[model], 0x7E) & 1) &&
        (std::rand() & 1))
        SetModelIsDeletable(model); // inlined in the original
}

void CStreaming::ClearSlots(int32 count) { // 0x39B81C
    for (int32 i = 0; i < count; ++i) {
        int32 model = ms_pedsLoaded[i];
        if (model < 0)
            continue;
        SetModelIsDeletable(model); // inlined in the original
        ms_pedsLoaded[i] = -1;
        --ms_numPedsLoaded;
    }
}

void CStreaming::StreamOneNewCar() { // 0x39B4B8
    if (!CPopCycle_m_pCurrZoneInfo)
        return;
    int32 model = -1;
    // Cheat car groups (indices TERAMATI).
    static const struct {
        int32 cheat;
        int32 group;
    } kCheatGroups[] = {{0x31, 4},  {0x53, 3},  {0x36, 30},
                        {0x37, 31}, {0x34, 32}, {0x4E, 33}};
    int32 group = -1;
    for (const auto& entry : kCheatGroups) {
        if (CCheat::m_aCheatsActive[entry.cheat]) {
            group = entry.group;
            break;
        }
    }
    if (group == -1 && m_bBoatsNeeded) {
        int32 boats = LoadedCarGroupAt(CPopulation_m_LoadedBoats)
                          .CountMembers();
        if (boats < 2 || (boats == 2 && (std::rand() & 7) == 3))
            model = CCarCtrl_ChooseCarModelToLoad(29);
    }
    if (group == -1 && model < 0) {
        if (ms_aInfoForModel[420].m_status == STREAMING_STATUS_LOADED ||
            ms_aInfoForModel[438].m_status == STREAMING_STATUS_LOADED) {
            group = CPopCycle_PickARandomGroupOfOtherPeds();
        } else {
            static int32 lastHarvester; // 0x972EB0
            int32 first = lastHarvester == 420 ? 438 : 420;
            int32 second = first == 420 ? 438 : 420;
            if (IsCarModelNeededInCurrentZone(first))
                model = first;
            else if (IsCarModelNeededInCurrentZone(second))
                model = second;
            if (model >= 0)
                lastHarvester = model;
            else
                group = CPopCycle_PickARandomGroupOfOtherPeds();
        }
    }
    if (group != -1)
        model = CCarCtrl_ChooseCarModelToLoad(group);
    if (model < 0)
        return;
    RequestModel(model, STREAMING_PRIORITY_REQUEST);
    CPopulation_LoadSpecificDriverModelsForCar(model);
}

void CStreaming::ReclassifyLoadedCars() { // 0x39A974
    CLoadedCarGroup appropriate =
        LoadedCarGroupAt(CPopulation_m_AppropriateLoadedCars);
    CLoadedCarGroup inappropriate =
        LoadedCarGroupAt(CPopulation_m_InAppropriateLoadedCars);
    LoadedCarGroupAt(CPopulation_m_AppropriateLoadedCars).Clear();
    LoadedCarGroupAt(CPopulation_m_InAppropriateLoadedCars).Clear();
    auto reclassify = [](CLoadedCarGroup& group) {
        for (int32 i = 0; i < group.CountMembers(); ++i) {
            int32 model = group.GetMember(i);
            if (IsCarModelNeededInCurrentZone(model))
                LoadedCarGroupAt(CPopulation_m_AppropriateLoadedCars)
                    .AddMember(model);
            else
                LoadedCarGroupAt(CPopulation_m_InAppropriateLoadedCars)
                    .AddMember(model);
        }
    };
    reclassify(appropriate);
    reclassify(inappropriate);
}

bool CStreaming::IsCarModelNeededInCurrentZone(int32 model) { // 0x39AAA0
    void* zoneInfo = CPopCycle_m_pCurrZoneInfo;
    if (!zoneInfo)
        return false;
    static const struct {
        int32 cheat;
        int32 group;
    } kCheatGroups[] = {{0x31, 4},  {0x53, 3},  {0x36, 30},
                        {0x37, 31}, {0x34, 32}, {0x4E, 33}};
    for (const auto& entry : kCheatGroups) {
        if (CCheat::m_aCheatsActive[entry.cheat])
            return ModelInCarGroup(entry.group, model);
    }
    int32 zoneType = At<uint16>(zoneInfo, 0x0F) & 0x1F;
    uint8* perc = reinterpret_cast<uint8*>(&CPopCycle_m_nPercTypeGroup) +
                  CPopCycle_m_nCurrentTimeIndex * 0x2D0 +
                  CPopCycle_m_nCurrentTimeOfWeek * 0x168 + zoneType * 0x12;
    for (int32 group = 0; group < 18; ++group) {
        if (perc[group] && ModelInCarGroup(group, model))
            return true;
    }
    for (int32 gang = 0; gang < 10; ++gang) {
        if (At<uint8>(zoneInfo, gang) &&
            ModelInCarGroup(18 + gang, model))
            return true;
    }
    return false;
}

void CStreaming::RemoveCurrentZonesModels() { // 0x39AE2C
    for (int32 i = 0; i < 8; ++i) {
        int32 model = ms_pedsLoaded[i];
        if (model < 0)
            continue;
        SetModelIsDeletable(model); // inlined in the original
        ms_pedsLoaded[i] = -1;
    }
    ms_numPedsLoaded = 0;
    RequestModel(7, STREAMING_GAME_REQUIRED);
    for (int32 zone = 0; zone < 10; ++zone) {
        int32 group = At<int32>(CPopulation_m_TranslationArray,
                                0xD8 + zone * 12);
        uint16* members =
            reinterpret_cast<uint16*>(CPopulation_m_PedGroups) + group * 21;
        for (int32 i = 0; i < 5; ++i) {
            if (members[i] != 2000)
                SetModelIsDeletable(members[i]);
        }
    }
    ms_currentZoneType = -1;
    ms_loadedGangs = 0;
    ms_loadedGangCars = 0;
}

void CStreaming::RemoveInappropriatePedModels() { // 0x39B074
    if (CPopCycle_m_pCurrZoneInfo) {
        for (int32 i = 0; i < 8; ++i) {
            int32 model = ms_pedsLoaded[i];
            if (model < 0 ||
                CPopCycle_IsPedAppropriateForCurrentZone(model))
                continue;
            SetModelIsDeletable(model); // inlined in the original
            ms_pedsLoaded[i] = -1;
            --ms_numPedsLoaded;
        }
    } else {
        for (int32 i = 0; i < 8; ++i) {
            int32 model = ms_pedsLoaded[i];
            if (model < 0)
                continue;
            SetModelIsDeletable(model); // inlined in the original
            ms_pedsLoaded[i] = -1;
        }
        ms_numPedsLoaded = 0;
    }
}

void CStreaming::StreamVehiclesAndPeds_Always(
    const CVector& posn) { // 0x392CFC
    if (PlayerIsFlyingFast()) // inlined in the original
        return;
    if ((CTimer::m_FrameCounter & 0x3F) == 0 &&
        LoadedCarGroupAt(CPopulation_m_AppropriateLoadedCars)
                .CountMembers() <= 2)
        StreamOneNewCar();
    StreamZoneModels_Gangs(posn);
    if (!CPopCycle_m_pCurrZoneInfo)
        return;
    static int32 lastZoneType; // 0x972EB4
    int32 zoneType = At<uint16>(CPopCycle_m_pCurrZoneInfo, 0x0F) & 0x1F;
    if (lastZoneType == zoneType)
        return;
    ReclassifyLoadedCars();
    lastZoneType =
        At<uint16>(CPopCycle_m_pCurrZoneInfo, 0x0F) & 0x1F;
}

void CStreaming::StreamCopModels(int32 level) { // 0x397368
    if (CGame_currArea != 0)
        return;
    void* wanted = FindPlayerWanted(-1);
    if (wanted && level != 0 && At<int32>(wanted, 0x2C) <= 2 &&
        !gDisableCopsOnBikes) {
        if (static_cast<uint32>(gTimeBeforeChangeVehicles) <
            CTimer::m_snTimeInMilliseconds) {
            gGenerateCopsOnBikes = !gGenerateCopsOnBikes;
            gTimeBeforeChangeVehicles =
                static_cast<int32>(CTimer::m_snTimeInMilliseconds) +
                static_cast<int32>((std::rand() & 0xFFFF) *
                                   (1.0f / 65536.0f) * 20000.0f) +
                30000;
        }
        if (!gGenerateCopsOnBikes)
            level = 4;
    } else {
        gGenerateCopsOnBikes = false;
    }
    int32 cop = gCopList[level];
    int32 car = gCopCarList[level];
    if (ms_aInfoForModel[cop].m_status == STREAMING_STATUS_LOADED &&
        ms_aInfoForModel[car].m_status == STREAMING_STATUS_LOADED) {
        for (int32 i = 0; i < 4; ++i) {
            if (i == level)
                continue;
            if (level != 4)
                SetModelIsDeletable(gCopList[i]);
            SetModelIsDeletable(gCopCarList[i]);
        }
    }
    RequestModel(cop, STREAMING_GAME_REQUIRED);
    RequestModel(car, STREAMING_GAME_REQUIRED);
}

void CStreaming::LoadScene(const CVector& posn) { // 0x396EEC
    int32 level = CTheZones_GetLevelFromPosition(&posn);
    CVector playerPosn(0.0f, 0.0f, 0.0f);
    bLoadingScene = true;
    if (At<void*>(CWorld_Players, 0))
        playerPosn = FindPlayerCoors(-1);
    for (CStreamingInfo* info = ms_pEndRequestedList->GetPrev();
         info != ms_pStartRequestedList;) {
        CStreamingInfo* prev = info->GetPrev();
        if (!(info->m_flags & 0x3E))
            RemoveModel(ModelIndex(info));
        info = prev;
    }
    CRenderer_m_loadingPriority = false;
    DeleteAllRwObjects();
    RequestBigBuildings(posn); // inlined in the original
    CIplStore_LoadIpls(posn, true);
    LoadAllRequestedModels(false);
    AddModelsToRequestList(posn, STREAMING_NOFADE);
    CRadar_StreamRadarSections(posn);
    CPathFind_LoadSceneForPathNodes(ThePaths, posn);
    if (CGame_currArea == 0) {
        if (bLoadVehiclesWhenLoadingScene &&
            CTheZones_GetZoneInfo(&posn, nullptr) !=
                CTheZones_GetZoneInfo(&playerPosn, nullptr)) {
            for (int32 i = 0; i < 5; ++i)
                LoadZoneVehicle(posn); // inlined x5 in the original
        }
        StreamCopModels(level);
    }
    LoadAllRequestedModels(false);
    InstanceLoadedModels(posn);
    ClearFlagForAll(STREAMING_NOFADE);
    bLoadingScene = false;
    if (At<void*>(CWorld_Players, 0))
        CPopulation_ManageAllPopulation();
}

bool CStreaming::RemoveLeastUsedModel(uint32 flags) { // 0x397C70
    for (CStreamingInfo* info = ms_pEndLoadedList->GetPrev();
         info != ms_pStartLoadedList; info = info->GetPrev()) {
        if (info->m_flags & flags)
            continue;
        int32 model = ModelIndex(info);
        if (model <= 19999) {
            if (CModelInfo::ms_modelInfoPtrs[model]->m_numRefs != 0)
                continue;
        } else if (static_cast<uint32>(model - kIfpBase) <= 0xB3) {
            if (CAnimManager_GetNumRefsToAnimBlock(model - kIfpBase) != 0 ||
                AreAnimsUsedByRequestedModels(model - kIfpBase))
                continue;
        } else if (model >= kScmBase) {
            void* script = reinterpret_cast<char*>(CTheScripts_StreamedScripts) +
                           (model - kScmBase) * 0x28;
            if (At<uint8>(script, 0x08))
                continue;
        } else {
            continue;
        }
        RemoveModel(model);
        return true;
    }
    float heightAboveGround = PlaceablePosn(&TheCamera).z -
                              CCamera_CalculateGroundHeight(&TheCamera, 0);
    if (heightAboveGround > 50.0f) {
        if (ms_numPedsLoaded >= 5 && RemoveLoadedZoneModel())
            return true;
        if (ms_vehiclesLoaded.CountMembers() >= 5 && RemoveLoadedVehicle())
            return true;
    }
    auto tryVehiclesThenPeds = []() {
        int32 vehicles = ms_vehiclesLoaded.CountMembers();
        if ((vehicles > 7 ||
             (CGame_currArea != 0 && vehicles >= 5)) &&
            RemoveLoadedVehicle())
            return true;
        return ms_numPedsLoaded >= 5 && RemoveLoadedZoneModel();
    };
    if (bLoadingScene)
        return DeleteLeastUsedEntityRwObject(true, flags) ||
               tryVehiclesThenPeds();
    if (DeleteLeastUsedEntityRwObject(false, flags))
        return true;
    if (ms_numPedsLoaded >= 5 && RemoveLoadedZoneModel())
        return true;
    int32 vehicles = ms_vehiclesLoaded.CountMembers();
    if ((vehicles > 7 || (CGame_currArea != 0 && vehicles >= 5)) &&
        RemoveLoadedVehicle())
        return true;
    return DeleteLeastUsedEntityRwObject(true, flags) ||
           tryVehiclesThenPeds();
}

bool CStreaming::RemoveLoadedZoneModel() { // 0x397F2C
    if (ms_currentZoneType == -1)
        return false;
    static const int32 kCheats[] = {0x2F, 0x30, 0x31, 0x32,
                                    0x34, 0x35, 0x4E, 0x53};
    for (int32 cheat : kCheats) {
        if (CCheat::m_aCheatsActive[cheat])
            return false;
    }
    for (int32 i = 0; i < 8; ++i) {
        int32 model = ms_pedsLoaded[i];
        if (model < 0)
            continue;
        const CStreamingInfo& info = ms_aInfoForModel[model];
        if (info.m_status != STREAMING_STATUS_LOADED || (info.m_flags & 6) ||
            CModelInfo::ms_modelInfoPtrs[model]->m_numRefs != 0)
            continue;
        RemoveModel(model);
        return true;
    }
    return false;
}

namespace {
// Shared body of the two sector-list eviction walks; the frustum variant
// additionally keeps visible entities (unless flag bit17 is set) and does
// not spare the player's current vehicle.
bool DeleteRwObjectsInSectorListImpl(CPtrList& list, int32 memoryTarget,
                                     bool frustum) {
    for (void* node = At<void*>(&list, 0); node;) {
        CEntity* entity = At<CEntity*>(node, 0);
        node = At<void*>(node, 8);
        if (entity->m_nScanCode == CWorld_ms_nCurrentScanCode)
            continue;
        entity->m_nScanCode = CWorld_ms_nCurrentScanCode;
        if (At<uint8>(entity, 0x29) & 0x24)
            continue;
        if (!At<void*>(entity, 0x20))
            continue;
        if (frustum && entity->IsVisible() &&
            !(At<uint8>(entity, 0x2A) & 2))
            continue;
        int32 model = entity->m_nModelIndex;
        if (CStreaming::ms_aInfoForModel[model].m_nextIndex == -1)
            continue;
        // batch50 TERAMATI disasm 0x398F10: FindPlayerPed
        // sekali, deref +0x6F8 tanpa cek null.
        if (!frustum &&
            At<void*>(FindPlayerPed(-1), 0x6F8) == entity)
            continue;
        entity->DeleteRwObject();
        if (CModelInfo::ms_modelInfoPtrs[model]->m_numRefs != 0)
            continue;
        CStreaming::RemoveModel(model);
        if (CStreaming::ms_memoryUsed < memoryTarget)
            return true;
    }
    return false;
}
} // namespace

bool CStreaming::DeleteRwObjectsBehindCameraInSectorList(
    CPtrList& list, int32 memoryTarget) { // 0x398E78
    return DeleteRwObjectsInSectorListImpl(list, memoryTarget, false);
}

bool CStreaming::DeleteRwObjectsNotInFrustumInSectorList(
    CPtrList& list, int32 memoryTarget) { // 0x398F7C
    return DeleteRwObjectsInSectorListImpl(list, memoryTarget, true);
}

bool CStreaming::DeleteLeastUsedEntityRwObject(
    bool checkOnScreen, uint32 flags) { // 0x39825C
    void* playerPed = FindPlayerPed(-1);
    float cameraDist = At<float>(
        At<void*>(reinterpret_cast<char*>(&TheCamera), 0x930), 0xAC);
    const CVector& cameraPosn = PlaceablePosn(&TheCamera);
    for (CLink<CEntity*>* link = ms_rwObjectInstances.m_lastLink.m_pPrev;
         link != &ms_rwObjectInstances.m_firstLink; link = link->m_pPrev) {
        CEntity* entity = link->item;
        if (At<uint64>(entity, 0x28) & 0x2400)
            continue;
        int32 model = entity->m_nModelIndex;
        CEntity* root = entity;
        while (At<CEntity*>(root, 0x50))
            root = At<CEntity*>(root, 0x50);
        float lodDist = CModelInfo::ms_modelInfoPtrs[model]->m_lodDistance *
                        At<float>(reinterpret_cast<char*>(&TheCamera), 0xF4);
        if (!(At<uint64>(entity, 0x28) & 0x100))
            lodDist *= CRenderer_ms_lowLodDistScale;
        bool candidate;
        if (bLoadingScene) {
            candidate = true;
        } else if (checkOnScreen && !root->GetIsOnScreen()) {
            candidate = true;
        } else if (entity->m_areaCode != 13 &&
                   CGame_currArea != entity->m_areaCode) {
            candidate = true;
        } else {
            const CVector& posn = PlaceablePosn(root);
            float dx = posn.x - cameraPosn.x;
            float dy = posn.y - cameraPosn.y;
            float dz = posn.z - cameraPosn.z;
            float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
            float fade = FadeDistMult * 22.0f;
            void* colModel = At<void*>(
                CModelInfo::ms_modelInfoPtrs[model], 0x30);
            candidate = dist > lodDist + fade + (fade + 10.0f) ||
                        dist > cameraDist + At<float>(colModel, 0x24);
        }
        if (!candidate)
            continue;
        const CStreamingInfo& info = ms_aInfoForModel[model];
        if (info.m_nextIndex == -1 || (info.m_flags & flags))
            continue;
        if (playerPed && !(At<uint8>(playerPed, 0x585) & 1) &&
            At<void*>(playerPed, 0x6F8) == entity)
            continue;
        entity->DeleteRwObject();
        if (CModelInfo::ms_modelInfoPtrs[model]->m_numRefs != 0)
            continue;
        RemoveModel(model);
        return true;
    }
    return false;
}

void CStreaming::DeleteRwObjectsBehindCamera(
    int32 memoryTarget) { // 0x3984F0
    if (ms_memoryUsed < memoryTarget)
        return;
    const CVector& cameraPosn = PlaceablePosn(&TheCamera);
    int32 centerX = FloorToInt(cameraPosn.x / 50.0f + 60.0f);
    int32 centerY = FloorToInt(cameraPosn.y / 50.0f + 60.0f);
    float frontX = At<float>(reinterpret_cast<char*>(&TheCamera), 0x980);
    float frontY = At<float>(reinterpret_cast<char*>(&TheCamera), 0x984);
    auto clampLow = [](int32 v) { return v < 0 ? 0 : v; };
    auto clampHigh = [](int32 v) { return v < 119 ? v : 119; };
    // One sweep: outer axis from start to end (exclusive) by step,
    // inner axis inclusive; returns true once the target is met.
    auto sweep = [&](bool outerIsX, int32 outerStart, int32 outerEnd,
                     int32 outerStep, int32 innerStart, int32 innerEnd,
                     bool frustum) {
        BumpScanCode();
        for (int32 outer = outerStart; outer != outerEnd;
             outer += outerStep) {
            for (int32 inner = innerStart; inner <= innerEnd; ++inner) {
                int32 x = outerIsX ? outer : inner;
                int32 y = outerIsX ? inner : outer;
                uint8* sector = CWorld_ms_aSectors +
                                (MinInt(y, 119) * 120 + MinInt(x, 119)) * 0x10;
                uint8* repeat = CWorld_ms_aRepeatSectors +
                                (((y & 15) << 4) | (x & 15)) * 0x18;
                auto process = [&](CPtrList& list) {
                    return frustum
                               ? DeleteRwObjectsNotInFrustumInSectorList(
                                     list, memoryTarget)
                               : DeleteRwObjectsBehindCameraInSectorList(
                                     list, memoryTarget);
                };
                if (process(PtrListAt(sector, 0)) ||
                    process(PtrListAt(sector, 8)) ||
                    process(PtrListAt(repeat, 0x10)))
                    return true;
            }
        }
        return false;
    };
    bool done;
    if (std::fabs(frontX) > std::fabs(frontY)) {
        int32 innerStart = clampLow(centerY - 10);
        int32 innerEnd = clampHigh(centerY + 10);
        if (frontX > 0.0f) {
            done = sweep(true, clampLow(centerX - 10),
                         clampLow(centerX - 2), 1, innerStart, innerEnd,
                         false) ||
                   sweep(true, clampHigh(centerX + 10),
                         clampLow(centerX - 2), -1, innerStart, innerEnd,
                         true) ||
                   sweep(true, clampHigh(centerX + 10),
                         clampLow(centerX - 2), -1, innerStart, innerEnd,
                         false);
        } else {
            done = sweep(true, clampHigh(centerX + 10),
                         clampHigh(centerX + 2), -1, innerStart, innerEnd,
                         false) ||
                   sweep(true, clampLow(centerX - 10),
                         clampHigh(centerX + 2), 1, innerStart, innerEnd,
                         true) ||
                   sweep(true, clampLow(centerX - 10),
                         clampHigh(centerX + 2), 1, innerStart, innerEnd,
                         false);
        }
    } else {
        int32 innerStart = clampLow(centerX - 10);
        int32 innerEnd = clampHigh(centerX + 10);
        if (frontY > 0.0f) {
            done = sweep(false, clampLow(centerY - 10),
                         clampLow(centerY - 2), 1, innerStart, innerEnd,
                         false) ||
                   sweep(false, clampHigh(centerY + 10),
                         clampLow(centerY - 2), -1, innerStart, innerEnd,
                         true) ||
                   sweep(false, clampHigh(centerY + 10),
                         clampLow(centerY - 2), -1, innerStart, innerEnd,
                         false);
        } else {
            done = sweep(false, clampHigh(centerY + 10),
                         clampHigh(centerY + 2), -1, innerStart, innerEnd,
                         false) ||
                   sweep(false, clampLow(centerY - 10),
                         clampHigh(centerY + 2), 1, innerStart, innerEnd,
                         true) ||
                   sweep(false, clampLow(centerY - 10),
                         clampHigh(centerY + 2), 1, innerStart, innerEnd,
                         false);
        }
    }
    if (done)
        return;
    while (ms_memoryUsed >= memoryTarget && RemoveLeastUsedModel(0)) {
    }
}

bool CStreaming::Save() { // 0x579470
    for (int32 model = 0; model < kTotalModels; ++model) {
        const CStreamingInfo& info = ms_aInfoForModel[model];
        uint8 byte = info.m_status == STREAMING_STATUS_LOADED
                         ? info.m_flags
                         : static_cast<uint8>(0xFF);
        CGenericGameStorage_SaveDataToWorkBuffer(&byte, 1);
    }
    return true;
}

bool CStreaming::Load() { // 0x5794D8
    for (int32 model = 0; model < kTotalModels; ++model) {
        uint8 byte;
        CGenericGameStorage_LoadDataFromWorkBuffer(&byte, 1);
        CStreamingInfo& info = ms_aInfoForModel[model];
        if (info.m_status == STREAMING_STATUS_LOADED && byte != 0xFF)
            info.m_flags |= byte;
    }
    return true;
}

void CStreaming::LoadCdDirectory() { // 0x55782C
    ms_imageOffsets[0] = 0;
    for (int32 i = 1; i < 6; ++i)
        ms_imageOffsets[i] = 0xFFFFFFFFu;
    for (int32 i = 0; i < 8 && ms_files[i].m_name[0]; ++i) {
        if (ms_files[i].m_bRegister)
            LoadCdDirectory(ms_files[i].m_name, i);
        if (CLoadingScreen_m_bActive)
            CLoadingScreen_DisplayPCScreen();
        else if (bLoadingScene)
            Pump_SwapBuffers();
    }
    ms_lastImageRead = 0;
    ms_imageSize >>= 11;
}

void CStreaming::LoadCdDirectory(const char* name,
                                 int32 image) { // 0x5578FC
    uint64 file = CFileMgr_OpenFile(name, "rb");
    if (!file)
        return;
    char version[4] = {};
    CFileMgr_ReadBytes(file, version, 4);
    int32 count = 0;
    OS_FileRead(reinterpret_cast<void*>(file), &count, 4);
    uint32 lastTime = OS_TimeMS();
    auto* entries = static_cast<CDirectory::DirectoryInfo*>(
        std::malloc(static_cast<size_t>(count) * 0x20));
    OS_FileRead(reinterpret_cast<void*>(file), entries, count * 0x20);
    CFileMgr_CloseFile(file);
    int32 prevModel = -1;
    for (int32 i = 0; i < count; ++i) {
        CDirectory::DirectoryInfo& entry = entries[i];
        if (OS_TimeMS() - lastTime >= 0x22) {
            if (CLoadingScreen_m_bActive)
                CLoadingScreen_DisplayPCScreen();
            else if (bLoadingScene)
                Pump_SwapBuffers();
            lastTime = OS_TimeMS();
        }
        if (static_cast<int32>(ms_streamingBufferSize) < entry.size)
            ms_streamingBufferSize = entry.size;
        entry.name[23] = '\0';
        char* dot = std::strchr(entry.name, '.');
        int32 model = -1;
        if (dot && dot - entry.name < 21) {
            *dot = '\0';
            const char* ext = dot + 1;
            if (!strncasecmp(ext, "DFF", 3)) {
                CBaseModelInfo* modelInfo = nullptr;
                CModelInfoAccelerator_GetEntry(gModelInfoAccelerator,
                                               &modelInfo, &model,
                                               entry.name);
                if (!modelInfo) {
                    entry.posn |= static_cast<uint32>(image) << 24;
                    ms_pExtraObjectsDir->AddItem(entry);
                    prevModel = -1;
                    continue;
                }
            } else if (!strncasecmp(ext, "TXD", 3)) {
                model = CTxdStore_FindTxdSlot(entry.name);
                if (model == -1)
                    model = CTxdStore_AddTxdSlot(entry.name, name, false);
                model += kTxdBase;
            } else if (!strncasecmp(ext, "COL", 3)) {
                model = CColStore_FindColSlot(entry.name);
                if (model == -1)
                    model = CColStore_AddColSlot(entry.name);
                model += kColBase;
            } else if (!strncasecmp(ext, "IPL", 3)) {
                model = CIplStore_FindIplSlot(entry.name);
                if (model == -1)
                    model = CIplStore_AddIplSlot(entry.name);
                model += kIplBase;
            } else if (!strncasecmp(ext, "DAT", 3)) {
                int32 number = 0;
                std::sscanf(entry.name + 5, "%d", &number);
                model = number + kDatBase;
            } else if (!strncasecmp(ext, "IFP", 3)) {
                model = CAnimManager_RegisterAnimBlock(entry.name) + kIfpBase;
            } else if (!strncasecmp(ext, "RRR", 3)) {
                model = CVehicleRecording_RegisterRecordingFile(entry.name) +
                        kRrrBase;
            } else if (!strncasecmp(ext, "SCM", 3)) {
                model = CStreamedScripts_RegisterScript(
                            CTheScripts_StreamedScripts, entry.name) +
                        kScmBase;
            } else {
                *dot = '.';
                prevModel = -1;
                continue;
            }
        } else {
            prevModel = -1;
            continue;
        }
        CStreamingInfo& info = ms_aInfoForModel[model];
        uint32 existingPosn, existingSize;
        if (info.GetCdPosnAndSize(existingPosn, existingSize)) {
            prevModel = -1;
            continue;
        }
        info.m_image = static_cast<uint8>(image);
        if (entry.realSize)
            entry.size = entry.realSize;
        info.SetCdPosnAndSize(entry.posn, entry.size);
        info.m_flags = 0;
        if (prevModel != -1)
            ms_aInfoForModel[prevModel].m_nextModelOnCd =
                static_cast<int16>(model);
        prevModel = model;
    }
    std::free(entries);
}

void CStreaming::ReadIniFile() { // 0x55EC48
    uint64 file = CFileMgr_OpenFile("stream.ini", "r");
    bool devkitMemory = false;
    for (char* line = CFileLoader_LoadLine(file); line;
         line = CFileLoader_LoadLine(file)) {
        if (!line[0] || line[0] == '#')
            continue;
        char* key = std::strtok(line, " ,\t");
        char* value = std::strtok(nullptr, " ,\t");
        if (!strcasecmp(key, "memory")) {
            if (devkitMemory)
                continue;
            ms_memoryAvailable = std::atoi(value) << 10;
            devkitMemory = false;
        } else if (!strcasecmp(key, "devkit_memory")) {
            ms_memoryAvailable = std::atoi(value) << 10;
            devkitMemory = true;
        } else if (!strcasecmp(key, "vehicles")) {
            desiredNumVehiclesLoaded = std::atoi(value);
        } else if (!strcasecmp(key, "dontbuildpaths")) {
            bDontBuildPaths = true;
        } else if (!strcasecmp(key, "pe_lightchangerate")) {
            CPostEffects_SCREEN_EXTRA_MULT_CHANGE_RATE =
                static_cast<float>(std::atof(value));
        } else if (!strcasecmp(key, "pe_lightingbasecap")) {
            CPostEffects_SCREEN_EXTRA_MULT_BASE_CAP =
                static_cast<float>(std::atof(value));
        } else if (!strcasecmp(key, "pe_lightingbasemult")) {
            CPostEffects_SCREEN_EXTRA_MULT_BASE_MULT =
                static_cast<float>(std::atof(value));
        } else if (!strcasecmp(key, "pe_leftx")) {
            CPostEffects_m_colourLeftUOffset = std::atoi(value);
        } else if (!strcasecmp(key, "pe_rightx")) {
            CPostEffects_m_colourRightUOffset = std::atoi(value);
        } else if (!strcasecmp(key, "pe_topy")) {
            CPostEffects_m_colourTopVOffset = std::atoi(value);
        } else if (!strcasecmp(key, "pe_bottomy")) {
            CPostEffects_m_colourBottomVOffset = std::atoi(value);
        } else if (!strcasecmp(key, "pe_bRadiosity")) {
            CPostEffects_m_bRadiosity = std::atoi(value) != 0;
        }
    }
    CFileMgr_CloseFile(file);
}

void CStreaming::Init2() { // 0x5572F8
    for (int32 model = 0; model < kTotalModels; ++model)
        ms_aInfoForModel[model].Init();
    // The last four entries are the loaded/requested list sentinels.
    ms_pStartLoadedList = &ms_aInfoForModel[kTotalModels - 4];
    ms_pEndLoadedList = &ms_aInfoForModel[kTotalModels - 3];
    ms_pStartRequestedList = &ms_aInfoForModel[kTotalModels - 2];
    ms_pEndRequestedList = &ms_aInfoForModel[kTotalModels - 1];
    ms_pStartLoadedList->m_nextIndex =
        static_cast<int16>(kTotalModels - 3);
    ms_pEndLoadedList->m_prevIndex = static_cast<int16>(kTotalModels - 4);
    ms_pStartRequestedList->m_nextIndex =
        static_cast<int16>(kTotalModels - 1);
    ms_pEndRequestedList->m_prevIndex =
        static_cast<int16>(kTotalModels - 2);
    CStreamingInfo::ms_pArrayBase = ms_aInfoForModel;
    ms_channelError = -1;
    ms_oldSectorX = 0;
    ms_oldSectorY = 0;
    ms_disableStreaming = false;
    ms_memoryUsed = 0;
    ms_bLoadingBigModel = false;
    ms_bEnableRequestListPurge = true;
    m_bStreamHarvesterModelsThisFrame = false;
    m_bHarvesterModelsRequested = false;
    for (auto& channel : ms_channel) {
        for (int32& model : channel.currentLoading)
            model = -1;
        channel.status = STATUS_IDLE;
    }
    for (int32 model = 374; model <= 381; ++model)
        ms_aInfoForModel[model].m_status = STREAMING_STATUS_LOADED;
    ms_streamingBufferSize = 0;
    for (int32 model = 0; model < kTxdBase; ++model) {
        CBaseModelInfo* modelInfo = CModelInfo::ms_modelInfoPtrs[model];
        if (!modelInfo || !At<void*>(modelInfo, 0x40))
            continue;
        CAtomicModelInfo* atomic = modelInfo->AsAtomicModelInfoPtr();
        ms_aInfoForModel[model].m_flags = STREAMING_GAME_REQUIRED;
        ms_aInfoForModel[model].m_status = STREAMING_STATUS_LOADED;
        if (atomic)
            At<uint8>(atomic, 0x26) = 0xFF;
    }
    // CTxdStore_ms_pTxdPool is the pool pointer itself
    // (batch66): the old extra dereference read
    // pool->m_pObjects as the pool, then dereferenced
    // entry 0 as m_pObjects/m_byteMap (batch65 loaders
    // #4 Init2 rev crash sig11 before the Clear sink,
    // orig log 10). The two other uses in this file
    // dereference once to reach m_pObjects entries,
    // which is correct for their indexing.
    void* txdPool = CTxdStore_ms_pTxdPool;
    for (int32 i = 0; i < 5000; ++i) {
        void* entry = At<char*>(txdPool, 0) + i * 0x40;
        if (At<int8>(At<char*>(txdPool, 8), i) >= 0 &&
            At<void*>(entry, 0))
            ms_aInfoForModel[kTxdBase + i].m_status =
                STREAMING_STATUS_LOADED;
    }
    ms_vehiclesLoaded.Clear();
    ms_numPedsLoaded = 0;
    for (int32& model : ms_pedsLoaded)
        model = -1;
    std::memset(ms_NextPedToLoadFromGroup, 0,
                sizeof(ms_NextPedToLoadFromGroup));
    ms_pExtraObjectsDir = new CDirectory(550);
    ms_currentZoneType = -1;
    ms_loadedGangs = 0;
    ms_lastCullZone = -1;
    ms_numPriorityRequests = 0;
    CStreamedScripts_Initialise(CTheScripts_StreamedScripts);
    CModelInfoAccelerator_Begin(gModelInfoAccelerator,
                                const_cast<char*>("MODELS\\MINFO.BIN"));
    LoadCdDirectory(); // inlined in the original
    CModelInfoAccelerator_End(gModelInfoAccelerator,
                              const_cast<char*>("MODELS\\MINFO.BIN"));
    if (ms_streamingBufferSize & 1)
        ++ms_streamingBufferSize;
    char* buffer = static_cast<char*>(CMemoryMgr::MallocAlign(
        static_cast<size_t>(ms_streamingBufferSize) << 11, 0x800));
    ms_streamingBufferSize /= 2;
    ms_pStreamingBuffer[0] = buffer;
    ms_pStreamingBuffer[1] =
        buffer + (static_cast<size_t>(ms_streamingBufferSize) << 11);
    if (IsLowSpecDevice()) {
        ms_memoryAvailable = 0xF00000;
        desiredNumVehiclesLoaded = 16;
    } else {
        ms_memoryAvailable = 0x3200000;
        desiredNumVehiclesLoaded = 22;
    }
    // batch67: A/B batch66 loaders #4 Init2 operator
    // new[] orig 36000 vs rev 35952 = 1498*24;
    // 36000/24 = 1500 entries in the original.
    constexpr int32 kNumInstances = 1500;
    auto* store = new CLink<CEntity*>[kNumInstances];
    ms_rwObjectInstances.m_pStore = store;
    ms_rwObjectInstances.m_firstLink.m_pNext =
        &ms_rwObjectInstances.m_lastLink;
    ms_rwObjectInstances.m_lastLink.m_pPrev =
        &ms_rwObjectInstances.m_firstLink;
    ms_rwObjectInstances.m_firstFreeLink.m_pNext = &store[0];
    ms_rwObjectInstances.m_lastFreeLink.m_pPrev = &store[kNumInstances - 1];
    for (int32 i = 0; i < kNumInstances; ++i) {
        store[i].item = nullptr;
        store[i].m_pPrev =
            i == 0 ? &ms_rwObjectInstances.m_firstFreeLink : &store[i - 1];
        store[i].m_pNext = i == kNumInstances - 1
                               ? &ms_rwObjectInstances.m_lastFreeLink
                               : &store[i + 1];
    }
    ms_bIsInitialised = 1;
}

namespace {
// Ped-group member by translation-array row (TERAMATI layout:
// int32 group ids, uint16 members, 0x2A-byte groups).
int32 PedGroupMember(int32 translationOffset, int32 index) {
    int32 group = CPopulation_m_TranslationArray[
        translationOffset / 4 + CPopulation_CurrentWorldZone];
    return reinterpret_cast<uint16*>(CPopulation_m_PedGroups)[group * 21 +
                                                              index];
}
int32 PedGroupCount(int32 translationOffset) {
    int32 group = CPopulation_m_TranslationArray[translationOffset / 4];
    return reinterpret_cast<int16*>(CPopulation_m_nNumPedsInGroup)[group];
}
} // namespace

void CStreaming::StreamPedsForInterior(int32 type) { // 0x39B948
    if (type == 0) {
        int32 indexA = std::rand() % PedGroupCount(0x174);
        int32 indexB = indexA + 3 -
                       static_cast<int32>((std::rand() & 0xFFFF) *
                                          (1.0f / 65536.0f) * 6.0f);
        if (indexB < 0)
            indexB = 0;
        int32 countB = PedGroupCount(0x180);
        if (indexB >= countB)
            indexB = countB - 1;
        int32 modelA = PedGroupMember(0x174, indexA);
        int32 modelB = PedGroupMember(0x180, indexB);
        ClearSlots(2);
        RequestModel(modelA, STREAMING_PRIORITY_REQUEST);
        ms_pedsLoaded[0] = modelA;
        ++ms_numPedsLoaded;
        RequestModel(modelB, STREAMING_PRIORITY_REQUEST);
        ms_pedsLoaded[1] = modelB;
        ++ms_numPedsLoaded;
    } else if (type == 2) {
        ClearSlots(8);
        int32 count = PedGroupCount(0x168);
        int32 start = static_cast<int32>((std::rand() & 0xFFFF) *
                                         (1.0f / 65536.0f) * count);
        for (int32 i = 0; i < 8; ++i) {
            int32 model = PedGroupMember(0x168, (start + i) % count);
            RequestModel(model, STREAMING_PRIORITY_REQUEST);
            ms_pedsLoaded[i] = model;
            ++ms_numPedsLoaded;
        }
    } else if (type == 1) {
        int32 model = PedGroupMember(
            0x15C, std::rand() % PedGroupCount(0x15C));
        ClearSlots(1);
        RequestModel(model, STREAMING_PRIORITY_REQUEST);
        ms_pedsLoaded[0] = model;
        ++ms_numPedsLoaded;
    }
}

int32 CStreaming::FindMIPedSlotForInterior(int32 slot) { // 0x39BBD8
    for (int32 i = 0; i < 8; ++i) {
        int32 model = ms_pedsLoaded[(slot + i) % 8];
        if (model >= 0 &&
            ms_aInfoForModel[model].m_status == STREAMING_STATUS_LOADED)
            return model;
    }
    return 7;
}

void CStreaming::StreamPedsIntoRandomSlots(int32* models) { // 0x39BDE8
    for (int32 i = 0; i < 8; ++i) {
        if (models[i] >= 0) {
            if (ms_pedsLoaded[i] >= 0) {
                SetModelIsDeletable(ms_pedsLoaded[i]);
                ms_pedsLoaded[i] = -1;
                --ms_numPedsLoaded;
            }
            RequestModel(models[i], STREAMING_PRIORITY_REQUEST);
            ms_pedsLoaded[i] = models[i];
            ++ms_numPedsLoaded;
        } else if (models[i] == -2 && ms_pedsLoaded[i] >= 0) {
            SetModelIsDeletable(ms_pedsLoaded[i]);
            ms_pedsLoaded[i] = -1;
            --ms_numPedsLoaded;
        }
    }
}

void CStreaming::RemoveDodgyPedsFromRandomSlots() { // 0x39BFF0
    for (int32 i = 0; i < 8; ++i) {
        int32 model = ms_pedsLoaded[i];
        if (model != 87 && model != 244 && model != 246 && model != 256 &&
            model != 257)
            continue;
        SetModelIsDeletable(model); // inlined in the original
        ms_pedsLoaded[i] = -1;
        --ms_numPedsLoaded;
    }
}

bool CStreaming::StreamAmbulanceAndMedic(bool request) { // 0x39991C
    // Unrolled in the original, duplicates included.
    SetModelIsDeletable(274);
    SetModelIsDeletable(276);
    SetModelIsDeletable(275);
    SetModelIsDeletable(416);
    SetModelIsDeletable(416);
    SetModelIsDeletable(416);
    if (CTheZones_m_CurrLevel == 0 || !request)
        return false;
    int32 medic = gMedicList[CTheZones_m_CurrLevel];
    int32 ambulance = gAmbulanceList[CTheZones_m_CurrLevel];
    RequestModel(medic, STREAMING_PRIORITY_REQUEST);
    RequestModel(ambulance, STREAMING_PRIORITY_REQUEST);
    return ms_aInfoForModel[medic].m_status == STREAMING_STATUS_LOADED &&
           ms_aInfoForModel[ambulance].m_status == STREAMING_STATUS_LOADED;
}

bool CStreaming::StreamFireEngineAndFireman(bool request) { // 0x399DD0
    SetModelIsDeletable(277);
    SetModelIsDeletable(279);
    SetModelIsDeletable(278);
    SetModelIsDeletable(407);
    SetModelIsDeletable(407);
    SetModelIsDeletable(407);
    if (CTheZones_m_CurrLevel == 0 || !request)
        return false;
    int32 fireman = gFiremanList[CTheZones_m_CurrLevel];
    int32 fireEngine = gFireEngineList[CTheZones_m_CurrLevel];
    RequestModel(fireman, STREAMING_PRIORITY_REQUEST);
    RequestModel(fireEngine, STREAMING_PRIORITY_REQUEST);
    return ms_aInfoForModel[fireman].m_status == STREAMING_STATUS_LOADED &&
           ms_aInfoForModel[fireEngine].m_status == STREAMING_STATUS_LOADED;
}

void CStreaming::StreamZoneModels(const CVector&) { // 0x3938E4
    if (!CPopCycle_m_pCurrZoneInfo)
        return;
    static const int32 kCheats[] = {0x2F, 0x30, 0x31, 0x32,
                                    0x34, 0x35, 0x4E, 0x53};
    for (int32 cheat : kCheats) {
        if (CCheat::m_aCheatsActive[cheat])
            return;
    }
    int32 zoneType = At<uint16>(CPopCycle_m_pCurrZoneInfo, 0x0F) & 0x1F;
    if (zoneType != ms_currentZoneType) {
        int32 count = ms_numPedsLoaded > 4 ? ms_numPedsLoaded : 4;
        for (int32 i = 0; i < 8; ++i) {
            if (ms_pedsLoaded[i] >= 0) {
                SetModelIsDeletable(ms_pedsLoaded[i]);
                ms_pedsLoaded[i] = -1;
            }
        }
        ms_currentZoneType = zoneType;
        ms_numPedsLoaded = 0;
        for (int32 i = 0; i < count; ++i) {
            int32 model = CPopCycle_PickPedMIToStreamInForCurrentZone();
            if (model >= 0) {
                RequestModel(model, 10);
                ms_aInfoForModel[model].m_flags &=
                    static_cast<uint8>(~STREAMING_GAME_REQUIRED);
                ++ms_numPedsLoaded;
            } else {
                model = -1;
            }
            ms_pedsLoaded[i] = model;
        }
        timeBeforeNextLoad = 300;
    } else if (timeBeforeNextLoad >= 0) {
        --timeBeforeNextLoad;
    } else {
        int32 slot = -1;
        int32 oldModel = -1;
        for (int32 i = 0; i < 8; ++i) {
            int32 model = ms_pedsLoaded[i];
            if (model == -1 ||
                CModelInfo::ms_modelInfoPtrs[model]->m_numRefs == 0) {
                slot = i;
                oldModel = model;
                break;
            }
        }
        if (slot != -1) {
            int32 model = CPopCycle_PickPedMIToStreamInForCurrentZone();
            if (model != oldModel && model >= 0) {
                RequestModel(model, 10);
                ms_aInfoForModel[model].m_flags &=
                    static_cast<uint8>(~STREAMING_GAME_REQUIRED);
                if (ms_numPedsLoaded == 8) {
                    SetModelIsDeletable(oldModel);
                    ms_pedsLoaded[slot] = -1;
                } else {
                    ++ms_numPedsLoaded;
                }
                for (int32 i = 0;; ++i) {
                    if (ms_pedsLoaded[i] < 0) {
                        ms_pedsLoaded[i] = model;
                        break;
                    }
                }
                timeBeforeNextLoad = 300;
            }
        }
    }
    if (timeBeforeNextGangLoad >= 0) {
        --timeBeforeNextGangLoad;
        return;
    }
    timeBeforeNextGangLoad = 550;
    int32 member = CurrentGangMemberToLoad;
    CurrentGangMemberToLoad = (member + 1) % 21;
    for (int32 gang = 0; gang < 10; ++gang) {
        if (!(ms_loadedGangs & (1 << gang)))
            continue;
        int32 group = CPopulation_m_TranslationArray[0xD8 / 4 + gang * 3];
        int32 count =
            reinterpret_cast<int16*>(CPopulation_m_nNumPedsInGroup)[group];
        if (count < 1)
            continue;
        int32 a = member % count;
        int32 b = (member + 1) % count;
        int32 c = CurrentGangMemberToLoad % count;
        int32 d = (CurrentGangMemberToLoad + 1) % count;
        uint16* members =
            reinterpret_cast<uint16*>(CPopulation_m_PedGroups) + group * 21;
        for (int32 j = 0; j < count; ++j, --a, --b, --c, --d) {
            if (d != 0 && c != 0 && (a == 0 || b == 0))
                SetModelIsDeletable(members[j]);
            else if (b != 0 && a != 0 && (d == 0 || c == 0))
                RequestModel(members[j], STREAMING_GAME_REQUIRED);
        }
    }
}

void CStreaming::StreamZoneModels_Gangs(const CVector&) { // 0x39A26C
    if (!CPopCycle_m_pCurrZoneInfo)
        return;
    int32 needed = 0;
    for (int32 gang = 0; gang < 10; ++gang) {
        if (At<uint8>(CPopCycle_m_pCurrZoneInfo, gang))
            needed |= 1 << gang;
    }
    if (CCheat::m_aCheatsActive[0x33])
        needed |= 0xFF;
    CGangWars_TellStreamingWhichGangsAreNeeded(&needed);
    if (needed == ms_loadedGangs && needed == ms_loadedGangCars)
        return;
    for (int32 gang = 0; gang < 10; ++gang) {
        int32 bit = 1 << gang;
        int32 group = CPopulation_m_TranslationArray[0xD8 / 4 + gang * 3];
        int32 count =
            reinterpret_cast<int16*>(CPopulation_m_nNumPedsInGroup)[group];
        uint16* members =
            reinterpret_cast<uint16*>(CPopulation_m_PedGroups) + group * 21;
        if ((needed & bit) && !(ms_loadedGangs & bit)) {
            RequestModel(members[CurrentGangMemberToLoad % count],
                         STREAMING_PRIORITY_REQUEST);
            RequestModel(members[(CurrentGangMemberToLoad + 1) % count],
                         STREAMING_PRIORITY_REQUEST);
            ms_loadedGangs = static_cast<int16>(ms_loadedGangs | bit);
        } else if (!(needed & bit) && (ms_loadedGangs & bit)) {
            for (int32 i = 0; i < count; ++i)
                SetModelIsDeletable(members[i]);
            ms_loadedGangs = static_cast<int16>(ms_loadedGangs & ~bit);
        }
        CLoadedCarGroup& gangCars =
            LoadedCarGroupAt(CPopulation_m_LoadedGangCars, gang);
        if (gangCars.CountMembers() > 0)
            continue;
        if ((needed & bit) && !(ms_loadedGangCars & bit)) {
            int32 carGroup = 18 + gang;
            int32 carCount = reinterpret_cast<int16*>(
                CPopulation_m_nNumCarsInGroup)[carGroup];
            int32 model = reinterpret_cast<uint16*>(
                CPopulation_m_CarGroups)[carGroup * 23 +
                                         std::rand() % carCount];
            if (ms_aInfoForModel[model].m_status !=
                STREAMING_STATUS_LOADED)
                RequestModel(model, STREAMING_PRIORITY_REQUEST);
        } else if (!(needed & bit) && (ms_loadedGangCars & bit)) {
            CLoadedCarGroup copy = gangCars;
            for (int32 i = 0; i < copy.CountMembers(); ++i) {
                int32 model = copy.GetMember(i);
                bool neededElsewhere = false;
                CLoadedCarGroup& appropriate =
                    LoadedCarGroupAt(CPopulation_m_AppropriateLoadedCars);
                for (int32 j = 0; j < appropriate.CountMembers(); ++j) {
                    if (appropriate.GetMember(j) == model)
                        neededElsewhere = true;
                }
                for (int32 other = 0; other < 10 && !neededElsewhere;
                     ++other) {
                    if (other == gang || !(ms_loadedGangs & (1 << other)))
                        continue;
                    uint16* carMembers = reinterpret_cast<uint16*>(
                                             CPopulation_m_CarGroups) +
                                         (18 + other) * 23;
                    for (int32 j = 0; j < 23; ++j) {
                        if (carMembers[j] != 2000 &&
                            carMembers[j] == model)
                            neededElsewhere = true;
                    }
                }
                if (!neededElsewhere)
                    SetModelIsDeletable(model);
            }
        }
    }
    ms_loadedGangCars = static_cast<int16>(needed);
}

void CStreaming::StreamVehiclesAndPeds() { // 0x392DF4
    StreamCopModels(CTheZones_m_CurrLevel);
    auto streamPair = [](bool required, int32 first, int32 second) {
        if (required) {
            RequestModel(first, STREAMING_GAME_REQUIRED);
            RequestModel(second, STREAMING_GAME_REQUIRED);
        } else {
            SetModelIsDeletable(first);
            if (ms_aInfoForModel[first].m_status !=
                STREAMING_STATUS_LOADED)
                SetModelIsDeletable(second);
        }
    };
    streamPair(CWanted_AreSwatRequired(FindPlayerWanted(-1)), 427, 285);
    streamPair(CWanted_AreFbiRequired(FindPlayerWanted(-1)), 490, 286);
    if (CWanted_AreArmyRequired(FindPlayerWanted(-1))) {
        RequestModel(432, STREAMING_GAME_REQUIRED);
        RequestModel(433, STREAMING_GAME_REQUIRED);
        RequestModel(287, STREAMING_GAME_REQUIRED);
    } else {
        SetModelIsDeletable(432);
        if (ms_aInfoForModel[432].m_status != STREAMING_STATUS_LOADED) {
            SetModelIsDeletable(433);
            if (ms_aInfoForModel[433].m_status != STREAMING_STATUS_LOADED)
                SetModelIsDeletable(287);
        }
    }
    int32 helis = CWanted_NumOfHelisRequired(FindPlayerWanted(-1));
    if (helis >= 1) {
        RequestModel(497, STREAMING_GAME_REQUIRED);
        if (CWanted_NumOfHelisRequired(FindPlayerWanted(-1)) >= 2 &&
            CWanted_bUseNewsHeliInAdditionToPolice)
            RequestModel(488, STREAMING_GAME_REQUIRED);
        else
            SetModelIsDeletable(488);
    } else {
        SetModelIsDeletable(488);
        SetModelIsDeletable(497);
    }
    int32 dealerIndex = -1;
    if (CPopCycle_m_NumDealers_Peds > 0.03f) {
        if (CWeather_WeatherRegion == 2) {
            dealerIndex = 3;
        } else if (CPopCycle_m_pCurrZoneInfo) {
            uint8 zoneByte = At<uint8>(CPopCycle_m_pCurrZoneInfo, 0x10);
            dealerIndex = (zoneByte & 1)
                              ? 0
                              : 2 - ((zoneByte & 0xF) >> 1 & 1);
        }
    }
    {
        int32 group = CPopulation_m_TranslationArray[0x150 / 4];
        int32 count =
            reinterpret_cast<int16*>(CPopulation_m_nNumPedsInGroup)[group];
        uint16* members =
            reinterpret_cast<uint16*>(CPopulation_m_PedGroups) + group * 21;
        for (int32 i = 0; i < count; ++i) {
            if (i == dealerIndex)
                RequestModel(members[i], STREAMING_GAME_REQUIRED);
            else
                SetModelIsDeletable(members[i]);
        }
    }
    static int32 timeBeforeNextVehicleLoad; // 0x972EB8
    if (timeBeforeNextVehicleLoad >= 0) {
        --timeBeforeNextVehicleLoad;
    } else if (ms_vehiclesLoaded.CountMembers() <=
                   desiredNumVehiclesLoaded &&
               CPopCycle_m_pCurrZoneInfo) {
        StreamOneNewCar();
        timeBeforeNextVehicleLoad = 350;
    }
    const int32 harvesterParts[] = {MI_HARVESTERBODYPART1,
                                    MI_HARVESTERBODYPART2,
                                    MI_HARVESTERBODYPART3,
                                    MI_HARVESTERBODYPART4};
    if (m_bStreamHarvesterModelsThisFrame) {
        for (int32 model : harvesterParts)
            RequestModel(model, STREAMING_GAME_REQUIRED);
        m_bHarvesterModelsRequested = true;
    } else if (m_bHarvesterModelsRequested) {
        for (int32 model : harvesterParts)
            RemoveModel(model);
        m_bHarvesterModelsRequested = false;
    }
    m_bStreamHarvesterModelsThisFrame = false;
}
