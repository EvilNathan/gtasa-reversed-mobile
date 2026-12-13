// Host tests for CGenericGameStorage (reversed, NOT verified on
// device). External stubs are at the front; stubs for symbols
// already reversed in this repo are weak.
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "../source/game/Core/GenericGameStorage.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- external stub state ---------------------------------------------
static std::string g_log;
static void Log(const char* name) { g_log += name; g_log += ';'; }
static bool Logged(const char* name) {
    return g_log.find(std::string(name) + ';') != std::string::npos;
}

struct StubFile {
    std::vector<char> data;
    std::size_t pos = 0;
    int error = 0;
};
static std::map<std::string, StubFile> g_files;
static std::map<unsigned long long, std::string> g_handles;
static unsigned long long g_nextHandle = 1;
static bool g_openFail = false;
static bool g_writeShort = false;
static int g_closeResult = 0;
static bool g_cloud = false;
static char g_rockstarId[] = "RID42";
static char g_genName[260] = "GTASAsf1.b";
static int g_keyCalls = 0;
static uint32 g_versionKey = 1004;
static bool g_poolsLoad = true;
static bool g_fenceAtScriptsLoad = false;
static bool g_skipDuringMissionText = false;
static char* g_missionTextArg = nullptr;
static const void* g_sceneArg = nullptr;
static const void* g_sceneCollisionArg = nullptr;
static void* g_rebuildPed = nullptr;
alignas(8) static char g_ped[0x800];
static int32 g_findPedArg = 0;
static uint16 g_statId = 0;
static float g_statValue = 0;
static uint32 g_passTime = 0;
static float g_fadeTime = -1;
static int16 g_fadeDir = -1;
static bool g_fillColours = false;
static bool g_endGangWar = true;
static bool g_tidyA = false;
static bool g_tidyB = true;
static void* g_wantedPed = nullptr;
static int32 g_wantedLevel = -1;
static bool g_shutdownArg = true;

// ---- external stubs ---------------------------------------------------
extern int32 stub_PcSaveHelper asm("PcSaveHelper");
int32 stub_PcSaveHelper = 0;
extern char stub_DefaultPCSaveFileName[260] asm("DefaultPCSaveFileName");
char stub_DefaultPCSaveFileName[260] = "GTASAsf";
extern char stub_MarketingPCSaveFileName[260] asm("MarketingPCSaveFileName");
char stub_MarketingPCSaveFileName[260] = "GTASAmf";
extern char stub_FrontEndMenuManager[0x1B60] asm("FrontEndMenuManager");
char stub_FrontEndMenuManager[0x1B60];
extern char stub_TheText[0xAB0] asm("TheText");
char stub_TheText[0xAB0];
extern char stub_ThePaths[0x4CA8] asm("ThePaths");
char stub_ThePaths[0x4CA8];
extern char stub_TheCamera[0xDB0] asm("TheCamera");
char stub_TheCamera[0xDB0];
extern char stub_Players[0x3B0] asm("_ZN6CWorld7PlayersE");
__attribute__((weak)) char stub_Players[0x3B0];
extern uint8 stub_PlayerInFocus asm("_ZN6CWorld13PlayerInFocusE");
__attribute__((weak)) uint8 stub_PlayerInFocus = 0;
extern bool stub_UseDataFence asm("UseDataFence");
bool stub_UseDataFence = false;
extern int32 stub_TotalLoadSize asm("TotalLoadSize");
int32 stub_TotalLoadSize = 0;
extern bool stub_SkipBriefsClear asm("SkipBriefsClear");
bool stub_SkipBriefsClear = false;
extern bool stub_IsMissionSave asm("IsMissionSave");
bool stub_IsMissionSave = false;
extern bool stub_JustLoadedDontFadeInYet asm("JustLoadedDontFadeInYet");
bool stub_JustLoadedDontFadeInYet = false;
extern bool stub_StillToFadeOut asm("StillToFadeOut");
bool stub_StillToFadeOut = false;
extern char stub_anytimeMissionScript[8] asm("anytimeMissionScript");
char stub_anytimeMissionScript[8];
extern bool stub_bGangWarsActive asm("_ZN9CGangWars15bGangWarsActiveE");
__attribute__((weak)) bool stub_bGangWarsActive = false;
extern bool stub_bTrainingMission asm("_ZN9CGangWars16bTrainingMissionE");
__attribute__((weak)) bool stub_bTrainingMission = false;
extern bool stub_IsCloudSlot(int32) asm("_Z11IsCloudSloti");
bool stub_IsCloudSlot(int32) { return g_cloud; }
extern char* stub_GetRockstarID() asm("GetRockstarID");
char* stub_GetRockstarID() { return g_rockstarId; }
extern void stub_ResetFenceCount() asm("_Z15ResetFenceCountv");
void stub_ResetFenceCount() { Log("ResetFenceCount"); }
extern void stub_AddDataFence() asm("_Z12AddDataFencev");
void stub_AddDataFence() { Log("AddDataFence"); }
extern void stub_ReadDataFence() asm("_Z13ReadDataFencev");
void stub_ReadDataFence() { Log("ReadDataFence"); }
extern void stub_SaveBriefs() asm("_Z10SaveBriefsv");
void stub_SaveBriefs() { Log("SaveBriefs"); }
extern void stub_LoadBriefs() asm("_Z10LoadBriefsv");
void stub_LoadBriefs() { Log("LoadBriefs"); }
extern void* stub_FindPlayerPed(int32) asm("_Z13FindPlayerPedi");
void* stub_FindPlayerPed(int32 a0) { g_findPedArg = a0; return g_ped; }
extern uint32 stub_KeyGenGetKey(const char*) asm("_ZN7CKeyGen6GetKeyEPKc");
__attribute__((weak)) uint32 stub_KeyGenGetKey(const char* a0) { ++g_keyCalls; return a0[5] >= '0' && a0[5] <= '9' ? 1000u + (a0[5] - '0') : 7u; }
extern unsigned long long stub_FileMgrOpenFile(const char*, const char*) asm("_ZN8CFileMgr8OpenFileEPKcS1_");
__attribute__((weak)) unsigned long long stub_FileMgrOpenFile(const char* a0, const char* a1) { Log("FileMgrOpenFile");
    if (g_openFail) return 0;
    if (a1[0] == 'w') g_files[a0] = StubFile{};
    else if (!g_files.count(a0)) return 0;
    unsigned long long h = g_nextHandle++;
    g_handles[h] = a0;
    g_files[a0].pos = 0;
    return h; }
extern int32 stub_FileMgrCloseFile(unsigned long long) asm("_ZN8CFileMgr9CloseFileEy");
__attribute__((weak)) int32 stub_FileMgrCloseFile(unsigned long long a0) { Log("FileMgrCloseFile"); g_handles.erase(a0); return g_closeResult; }
extern int32 stub_FileMgrWrite(unsigned long long, char*, int32) asm("_ZN8CFileMgr5WriteEyPci");
__attribute__((weak)) int32 stub_FileMgrWrite(unsigned long long a0, char* a1, int32 a2) { StubFile& f = g_files[g_handles[a0]];
    if (f.pos + a2 > f.data.size()) f.data.resize(f.pos + a2);
    std::memcpy(f.data.data() + f.pos, a1, a2);
    f.pos += a2;
    return g_writeShort ? a2 - 1 : a2; }
extern int32 stub_FileMgrReadBytes(unsigned long long, char*, int32) asm("_ZN8CFileMgr9ReadBytesEyPci");
__attribute__((weak)) int32 stub_FileMgrReadBytes(unsigned long long a0, char* a1, int32 a2) { StubFile& f = g_files[g_handles[a0]];
    int32 avail = static_cast<int32>(f.data.size() - f.pos);
    int32 n = a2 < avail ? a2 : avail;
    std::memcpy(a1, f.data.data() + f.pos, n);
    f.pos += n;
    return n; }
extern int32 stub_FileMgrGetTotalSize(unsigned long long) asm("_ZN8CFileMgr12GetTotalSizeEy");
__attribute__((weak)) int32 stub_FileMgrGetTotalSize(unsigned long long a0) { return static_cast<int32>(g_files[g_handles[a0]].data.size()); }
extern int32 stub_FileMgrGetErrorReadWrite(unsigned long long) asm("_ZN8CFileMgr17GetErrorReadWriteEy");
__attribute__((weak)) int32 stub_FileMgrGetErrorReadWrite(unsigned long long a0) { return g_files[g_handles[a0]].error; }
extern void stub_FileMgrSetDir(const char*) asm("_ZN8CFileMgr6SetDirEPKc");
__attribute__((weak)) void stub_FileMgrSetDir(const char* ) { Log("FileMgrSetDir"); }
extern void stub_FileMgrSetDirMyDocuments() asm("_ZN8CFileMgr17SetDirMyDocumentsEv");
__attribute__((weak)) void stub_FileMgrSetDirMyDocuments() { Log("FileMgrSetDirMyDocuments"); }
extern void stub_GenerateGameFilename(void*, int32, char*) asm("_ZN8C_PcSave20GenerateGameFilenameEiPc");
void stub_GenerateGameFilename(void*, int32, char* a2) { Log("GenerateGameFilename"); std::strcpy(a2, g_genName); }
extern void stub_SimpleVarsConstruct(void*) asm("_ZN29CSimpleVariablesSaveStructure9ConstructEv");
void stub_SimpleVarsConstruct(void* a0) { Log("SimpleVarsConstruct"); std::memset(a0, 0x5A, 0x1AC); }
extern void stub_SimpleVarsExtract(void*, uint32&) asm("_ZN29CSimpleVariablesSaveStructure7ExtractERj");
void stub_SimpleVarsExtract(void*, uint32& a1) { Log("SimpleVarsExtract"); a1 = g_versionKey; }
extern void stub_ScriptsSave() asm("_ZN11CTheScripts4SaveEv");
void stub_ScriptsSave() { Log("ScriptsSave"); }
extern void stub_ScriptsLoad() asm("_ZN11CTheScripts4LoadEv");
void stub_ScriptsLoad() { Log("ScriptsLoad"); g_fenceAtScriptsLoad = stub_UseDataFence; }
extern void stub_PoolsSave() asm("_ZN6CPools4SaveEv");
void stub_PoolsSave() { Log("PoolsSave"); }
extern bool stub_PoolsLoad() asm("_ZN6CPools4LoadEv");
bool stub_PoolsLoad() { Log("PoolsLoad"); return g_poolsLoad; }
extern void stub_DoScriptSetupAfterPoolsHaveLoaded() asm("_ZN11CTheScripts33DoScriptSetupAfterPoolsHaveLoadedEv");
void stub_DoScriptSetupAfterPoolsHaveLoaded() { Log("DoScriptSetupAfterPoolsHaveLoaded"); }
extern void stub_GaragesSave() asm("_ZN8CGarages4SaveEv");
void stub_GaragesSave() { Log("GaragesSave"); }
extern void stub_GaragesLoad() asm("_ZN8CGarages4LoadEv");
void stub_GaragesLoad() { Log("GaragesLoad"); }
extern void stub_GameLogicSave() asm("_ZN10CGameLogic4SaveEv");
void stub_GameLogicSave() { Log("GameLogicSave"); }
extern void stub_GameLogicLoad() asm("_ZN10CGameLogic4LoadEv");
void stub_GameLogicLoad() { Log("GameLogicLoad"); }
extern void stub_PathFindSave(void*) asm("_ZN9CPathFind4SaveEv");
void stub_PathFindSave(void* ) { Log("PathFindSave"); }
extern void stub_PathFindLoad(void*) asm("_ZN9CPathFind4LoadEv");
void stub_PathFindLoad(void* ) { Log("PathFindLoad"); }
extern void stub_PickupsSave() asm("_ZN8CPickups4SaveEv");
void stub_PickupsSave() { Log("PickupsSave"); }
extern void stub_PickupsLoad() asm("_ZN8CPickups4LoadEv");
void stub_PickupsLoad() { Log("PickupsLoad"); }
extern void stub_RestartSave() asm("_ZN8CRestart4SaveEv");
void stub_RestartSave() { Log("RestartSave"); }
extern void stub_RestartLoad() asm("_ZN8CRestart4LoadEv");
void stub_RestartLoad() { Log("RestartLoad"); }
extern void stub_RadarSave() asm("_ZN6CRadar4SaveEv");
void stub_RadarSave() { Log("RadarSave"); }
extern void stub_RadarLoad() asm("_ZN6CRadar4LoadEv");
void stub_RadarLoad() { Log("RadarLoad"); }
extern void stub_ZonesSave() asm("_ZN9CTheZones4SaveEv");
void stub_ZonesSave() { Log("ZonesSave"); }
extern void stub_ZonesLoad() asm("_ZN9CTheZones4LoadEv");
void stub_ZonesLoad() { Log("ZonesLoad"); }
extern void stub_GangsSave() asm("_ZN6CGangs4SaveEv");
void stub_GangsSave() { Log("GangsSave"); }
extern void stub_GangsLoad() asm("_ZN6CGangs4LoadEv");
void stub_GangsLoad() { Log("GangsLoad"); }
extern void stub_CarGeneratorsSave() asm("_ZN17CTheCarGenerators4SaveEv");
void stub_CarGeneratorsSave() { Log("CarGeneratorsSave"); }
extern void stub_CarGeneratorsLoad() asm("_ZN17CTheCarGenerators4LoadEv");
void stub_CarGeneratorsLoad() { Log("CarGeneratorsLoad"); }
extern void stub_PlayerInfoSave(void*) asm("_ZN11CPlayerInfo4SaveEv");
void stub_PlayerInfoSave(void* ) { Log("PlayerInfoSave"); }
extern void stub_PlayerInfoLoad(void*) asm("_ZN11CPlayerInfo4LoadEv");
void stub_PlayerInfoLoad(void* ) { Log("PlayerInfoLoad"); }
extern void stub_StatsSave() asm("_ZN6CStats4SaveEv");
void stub_StatsSave() { Log("StatsSave"); }
extern void stub_StatsLoad() asm("_ZN6CStats4LoadEv");
void stub_StatsLoad() { Log("StatsLoad"); }
extern void stub_SetPiecesSave() asm("_ZN10CSetPieces4SaveEv");
void stub_SetPiecesSave() { Log("SetPiecesSave"); }
extern void stub_SetPiecesLoad() asm("_ZN10CSetPieces4LoadEv");
void stub_SetPiecesLoad() { Log("SetPiecesLoad"); }
extern void stub_StreamingSave() asm("_ZN10CStreaming4SaveEv");
void stub_StreamingSave() { Log("StreamingSave"); }
extern void stub_StreamingLoad() asm("_ZN10CStreaming4LoadEv");
void stub_StreamingLoad() { Log("StreamingLoad"); }
extern void stub_PedTypeSave() asm("_ZN8CPedType4SaveEv");
void stub_PedTypeSave() { Log("PedTypeSave"); }
extern void stub_PedTypeLoad() asm("_ZN8CPedType4LoadEv");
void stub_PedTypeLoad() { Log("PedTypeLoad"); }
extern void stub_TagManagerSave() asm("_ZN11CTagManager4SaveEv");
void stub_TagManagerSave() { Log("TagManagerSave"); }
extern void stub_TagManagerLoad() asm("_ZN11CTagManager4LoadEv");
void stub_TagManagerLoad() { Log("TagManagerLoad"); }
extern void stub_IplStoreSave() asm("_ZN9CIplStore4SaveEv");
void stub_IplStoreSave() { Log("IplStoreSave"); }
extern void stub_IplStoreLoad() asm("_ZN9CIplStore4LoadEv");
void stub_IplStoreLoad() { Log("IplStoreLoad"); }
extern void stub_ShoppingSave() asm("_ZN9CShopping4SaveEv");
void stub_ShoppingSave() { Log("ShoppingSave"); }
extern void stub_ShoppingLoad() asm("_ZN9CShopping4LoadEv");
void stub_ShoppingLoad() { Log("ShoppingLoad"); }
extern void stub_GangWarsSave() asm("_ZN9CGangWars4SaveEv");
void stub_GangWarsSave() { Log("GangWarsSave"); }
extern void stub_GangWarsLoad() asm("_ZN9CGangWars4LoadEv");
void stub_GangWarsLoad() { Log("GangWarsLoad"); }
extern void stub_StuntJumpSave() asm("_ZN17CStuntJumpManager4SaveEv");
void stub_StuntJumpSave() { Log("StuntJumpSave"); }
extern void stub_StuntJumpLoad() asm("_ZN17CStuntJumpManager4LoadEv");
void stub_StuntJumpLoad() { Log("StuntJumpLoad"); }
extern void stub_EntryExitSave() asm("_ZN17CEntryExitManager4SaveEv");
void stub_EntryExitSave() { Log("EntryExitSave"); }
extern void stub_EntryExitLoad() asm("_ZN17CEntryExitManager4LoadEv");
void stub_EntryExitLoad() { Log("EntryExitLoad"); }
extern void stub_RadioSave() asm("_ZN20CAERadioTrackManager4SaveEv");
void stub_RadioSave() { Log("RadioSave"); }
extern void stub_RadioLoad() asm("_ZN20CAERadioTrackManager4LoadEv");
void stub_RadioLoad() { Log("RadioLoad"); }
extern void stub_SaveUser3dMarkers() asm("_ZN10C3dMarkers17SaveUser3dMarkersEv");
void stub_SaveUser3dMarkers() { Log("SaveUser3dMarkers"); }
extern void stub_LoadUser3dMarkers() asm("_ZN10C3dMarkers17LoadUser3dMarkersEv");
void stub_LoadUser3dMarkers() { Log("LoadUser3dMarkers"); }
extern void stub_PostEffectsSave() asm("_ZN12CPostEffects4SaveEv");
void stub_PostEffectsSave() { Log("PostEffectsSave"); }
extern void stub_PostEffectsLoad() asm("_ZN12CPostEffects4LoadEv");
void stub_PostEffectsLoad() { Log("PostEffectsLoad"); }
extern void stub_CheatResetCheats() asm("_ZN6CCheat11ResetCheatsEv");
__attribute__((weak)) void stub_CheatResetCheats() { Log("CheatResetCheats"); }
extern void stub_LoadingNewChunkLoaded() asm("_ZN14CLoadingScreen14NewChunkLoadedEv");
void stub_LoadingNewChunkLoaded() { Log("LoadingNewChunkLoaded"); }
extern void stub_LoadingShutdown(bool) asm("_ZN14CLoadingScreen8ShutdownEb");
void stub_LoadingShutdown(bool a0) { Log("LoadingShutdown"); g_shutdownArg = a0; }
extern void stub_PadFixPadsAfterSave() asm("_ZN4CPad16FixPadsAfterSaveEv");
__attribute__((weak)) void stub_PadFixPadsAfterSave() { Log("PadFixPadsAfterSave"); }
extern void stub_StreamingDeleteAllRwObjects() asm("_ZN10CStreaming18DeleteAllRwObjectsEv");
__attribute__((weak)) void stub_StreamingDeleteAllRwObjects() { Log("StreamingDeleteAllRwObjects"); }
extern void stub_TextLoadMissionText(void*, char*) asm("_ZN5CText15LoadMissionTextEPc");
void stub_TextLoadMissionText(void*, char* a1) { Log("TextLoadMissionText"); g_skipDuringMissionText = stub_SkipBriefsClear; g_missionTextArg = a1; }
extern void stub_TextLoad(void*, uint8) asm("_ZN5CText4LoadEh");
void stub_TextLoad(void* , uint8 ) { Log("TextLoad"); }
extern void stub_MessagesReloadPreviousBriefArray() asm("_ZN9CMessages24ReloadPreviousBriefArrayEv");
void stub_MessagesReloadPreviousBriefArray() { Log("MessagesReloadPreviousBriefArray"); }
extern void stub_CollisionSortOutAfterLoad() asm("_ZN10CCollision25SortOutCollisionAfterLoadEv");
__attribute__((weak)) void stub_CollisionSortOutAfterLoad() { Log("CollisionSortOutAfterLoad"); }
extern void stub_StreamingLoadSceneCollision(const void*) asm("_ZN10CStreaming18LoadSceneCollisionERK7CVector");
__attribute__((weak)) void stub_StreamingLoadSceneCollision(const void* a0) { Log("StreamingLoadSceneCollision"); g_sceneCollisionArg = a0; }
extern void stub_StreamingLoadScene(const void*) asm("_ZN10CStreaming9LoadSceneERK7CVector");
__attribute__((weak)) void stub_StreamingLoadScene(const void* a0) { Log("StreamingLoadScene"); g_sceneArg = a0; }
extern void stub_StreamingLoadAllRequestedModels(bool) asm("_ZN10CStreaming22LoadAllRequestedModelsEb");
__attribute__((weak)) void stub_StreamingLoadAllRequestedModels(bool ) { Log("StreamingLoadAllRequestedModels"); }
extern void stub_StreamingRemoveInappropriatePedModels() asm("_ZN10CStreaming28RemoveInappropriatePedModelsEv");
__attribute__((weak)) void stub_StreamingRemoveInappropriatePedModels() { Log("StreamingRemoveInappropriatePedModels"); }
extern void stub_GameTidyUpMemory(bool, bool) asm("_ZN5CGame12TidyUpMemoryEbb");
void stub_GameTidyUpMemory(bool a0, bool a1) { Log("GameTidyUpMemory"); g_tidyA = a0; g_tidyB = a1; }
extern void stub_CameraFade(void*, float, int16) asm("_ZN7CCamera4FadeEfs");
__attribute__((weak)) void stub_CameraFade(void*, float a1, int16 a2) { Log("CameraFade"); g_fadeTime = a1; g_fadeDir = a2; }
extern void stub_WorldProcess() asm("_ZN6CWorld7ProcessEv");
__attribute__((weak)) void stub_WorldProcess() { Log("WorldProcess"); }
extern void stub_ScriptsProcess() asm("_ZN11CTheScripts7ProcessEv");
__attribute__((weak)) void stub_ScriptsProcess() { Log("ScriptsProcess"); }
extern void stub_TagManagerUpdateNumTagged() asm("_ZN11CTagManager15UpdateNumTaggedEv");
void stub_TagManagerUpdateNumTagged() { Log("TagManagerUpdateNumTagged"); }
extern void stub_ClothesRebuildPlayer(void*, bool) asm("_ZN8CClothes13RebuildPlayerEP10CPlayerPedb");
void stub_ClothesRebuildPlayer(void* a0, bool) { Log("ClothesRebuildPlayer"); g_rebuildPed = a0; }
extern void stub_PopCycleUpdate() asm("_ZN9CPopCycle6UpdateEv");
__attribute__((weak)) void stub_PopCycleUpdate() { Log("PopCycleUpdate"); }
extern void stub_GangWarsClearSpecificZones() asm("_ZN9CGangWars34ClearSpecificZonesToTriggerGangWarEv");
__attribute__((weak)) void stub_GangWarsClearSpecificZones() { Log("GangWarsClearSpecificZones"); }
extern void stub_ZonesFillWithGangColours(bool) asm("_ZN9CTheZones24FillZonesWithGangColoursEb");
__attribute__((weak)) void stub_ZonesFillWithGangColours(bool a0) { Log("ZonesFillWithGangColours"); g_fillColours = a0; }
extern void stub_RopesShutdown() asm("_ZN6CRopes8ShutdownEv");
void stub_RopesShutdown() { Log("RopesShutdown"); }
extern void stub_PickupsRemovePickupObjects() asm("_ZN8CPickups19RemovePickupObjectsEv");
__attribute__((weak)) void stub_PickupsRemovePickupObjects() { Log("PickupsRemovePickupObjects"); }
extern void stub_GangWarsEndGangWar(bool) asm("_ZN9CGangWars10EndGangWarEb");
__attribute__((weak)) void stub_GangWarsEndGangWar(bool a0) { Log("GangWarsEndGangWar"); g_endGangWar = a0; }
extern void stub_StatsIncrementStat(uint16, float) asm("_ZN6CStats13IncrementStatEtf");
__attribute__((weak)) void stub_StatsIncrementStat(uint16 a0, float a1) { Log("StatsIncrementStat"); g_statId = a0; g_statValue = a1; }
extern void stub_GameLogicPassTime(uint32) asm("_ZN10CGameLogic8PassTimeEj");
__attribute__((weak)) void stub_GameLogicPassTime(uint32 a0) { Log("GameLogicPassTime"); g_passTime = a0; }
extern void stub_PlayerPedResetSprintEnergy(void*) asm("_ZN10CPlayerPed17ResetSprintEnergyEv");
void stub_PlayerPedResetSprintEnergy(void* ) { Log("PlayerPedResetSprintEnergy"); }
extern void stub_PlayerPedSetWantedLevel(void*, int32) asm("_ZN10CPlayerPed14SetWantedLevelEi");
void stub_PlayerPedSetWantedLevel(void* a0, int32 a1) { Log("PlayerPedSetWantedLevel"); g_wantedPed = a0; g_wantedLevel = a1; }

// ---- tests ------------------------------------------------------------
using G = CGenericGameStorage;

static void Reset() {
    g_log.clear();
    g_files.clear();
    g_handles.clear();
    g_openFail = false;
    g_writeShort = false;
    g_closeResult = 0;
    g_cloud = false;
    g_keyCalls = 0;
    g_versionKey = 1004;
    g_poolsLoad = true;
    std::strcpy(stub_DefaultPCSaveFileName, "GTASAsf");
    std::strcpy(stub_MarketingPCSaveFileName, "GTASAmf");
    stub_FrontEndMenuManager[0xC0] = 0;
    stub_PcSaveHelper = 0;
    stub_UseDataFence = false;
    stub_TotalLoadSize = 0;
    stub_SkipBriefsClear = false;
    stub_IsMissionSave = false;
    stub_bGangWarsActive = false;
    stub_bTrainingMission = false;
    stub_PlayerInFocus = 0;
    std::memset(stub_Players, 0, sizeof(stub_Players));
    std::memset(stub_TheCamera, 0, sizeof(stub_TheCamera));
    std::memset(g_ped, 0, sizeof(g_ped));
    *reinterpret_cast<void**>(stub_Players) = g_ped;
    if (G::_ms_WorkBuffer) {
        delete[] G::_ms_WorkBuffer;
        G::_ms_WorkBuffer = nullptr;
        G::ms_WorkBuffer = {nullptr, 0};
    }
    G::ms_bFailed = false;
    G::ms_bLoading = false;
    G::ms_CheckSum = 0;
    G::ms_WorkBufferPos = 0;
    G::ms_WorkBufferSize = 65000;
    G::ms_FilePos = 0;
    G::ms_FileSize = 0;
    G::m_currentSlotVersionNumber = 0;
}

int main() {
    // Trivial stubs in the original.
    Reset();
    G::InitRadioStationPositionList();
    CHECK(G::GetSavedRadioStationPosition(3) == 0);
    G::InitNewSettingsAfterLoad();
    CHECK(!G::RestoreForStartLoad());
    CHECK(G::GetNameOfSavedGame(2) == &G::ms_SlotFileName[2][0]);
    CHECK(std::strcmp(G::ms_BlockTagName, "BLOCK") == 0);

    // MakeValidSaveName: plain, cloud, '?' replacement, '\n' stop.
    Reset();
    G::MakeValidSaveName(0);
    CHECK(std::strcmp(G::ms_ValidSaveName, "GTASAsf1.b") == 0);
    g_cloud = true;
    G::MakeValidSaveName(2);
    CHECK(std::strcmp(G::ms_ValidSaveName, "GTASAsf3_RID42.b") == 0);
    g_cloud = false;
    std::strcpy(stub_DefaultPCSaveFileName, "GT?SA?sf");
    G::MakeValidSaveName(0);
    CHECK(std::strcmp(G::ms_ValidSaveName, "GT SA sf1.b") == 0);
    std::strcpy(stub_DefaultPCSaveFileName, "A?B\nC?D");
    G::MakeValidSaveName(0);
    CHECK(std::strcmp(G::ms_ValidSaveName, "A B\nC?D1.b") == 0);

    // Version numbers: double GetKey call quirk.
    Reset();
    CHECK(G::GetCurrentVersionNumber() == 1004);
    CHECK(g_keyCalls == 1);
    g_keyCalls = 0;
    CHECK(G::GetSavedVersionNumber(1003) == 3);
    CHECK(g_keyCalls == 8);
    CHECK(G::GetSavedVersionNumber(9999) == 0);

    // ReportError: every block/error combo, no crash (output is a
    // dead local sprintf in the original).
    for (int b = -1; b <= 30; ++b)
        for (int e = -1; e <= 3; ++e)
            G::ReportError(static_cast<G::eBlocks>(b),
                           static_cast<G::eSaveLoadError>(e));

    // OpenFileForWriting failure + success.
    Reset();
    std::strcpy(G::ms_ValidSaveName, "t.b");
    g_openFail = true;
    CHECK(!G::OpenFileForWriting());
    CHECK(stub_PcSaveHelper == 4);
    g_openFail = false;
    CHECK(G::OpenFileForWriting());
    CHECK(G::_ms_WorkBuffer != nullptr);
    CHECK(G::ms_WorkBuffer.data == G::_ms_WorkBuffer);
    CHECK(G::ms_WorkBuffer.size == 65001);
    CHECK(G::CloseFile());
    CHECK(G::_ms_WorkBuffer == nullptr);
    CHECK(G::ms_WorkBuffer.data == nullptr && G::ms_WorkBuffer.size == 0);

    // _SaveData + SaveWorkBuffer(true): checksum appended.
    Reset();
    std::strcpy(G::ms_ValidSaveName, "t.b");
    CHECK(G::OpenFileForWriting());
    char abcd[4] = {'A', 'B', 'C', 'D'};
    CHECK(G::_SaveDataToWorkBuffer(abcd, 4));
    CHECK(G::ms_WorkBufferPos == 4);
    CHECK(G::SaveWorkBuffer(true));
    CHECK(g_files["t.b"].data.size() == 8);
    uint32 stored = 0;
    std::memcpy(&stored, g_files["t.b"].data.data() + 4, 4);
    CHECK(stored == 65 + 66 + 67 + 68);
    CHECK(G::ms_FilePos == 8);
    CHECK(G::CloseFile());

    // SaveWorkBuffer(true) recursion at 64997: checksum counted twice.
    Reset();
    std::strcpy(G::ms_ValidSaveName, "t.b");
    CHECK(G::OpenFileForWriting());
    std::vector<char> ones(64997, 1);
    CHECK(G::_SaveDataToWorkBuffer(ones.data(), 64997));
    CHECK(G::SaveWorkBuffer(true));
    CHECK(g_files["t.b"].data.size() == 65001);
    std::memcpy(&stored, g_files["t.b"].data.data() + 64997, 4);
    CHECK(stored == 2u * 64997u);
    CHECK(G::CloseFile());

    // SaveWorkBuffer write failure.
    Reset();
    std::strcpy(G::ms_ValidSaveName, "t.b");
    CHECK(G::OpenFileForWriting());
    CHECK(G::_SaveDataToWorkBuffer(abcd, 4));
    g_writeShort = true;
    CHECK(!G::SaveWorkBuffer(false));
    CHECK(stub_PcSaveHelper == 11);
    CHECK(G::ms_bFailed);
    CHECK(std::strcmp(G::ms_SaveFileNameJustSaved, "t.b") == 0);

    // _SaveData chunk flush across the 65000 boundary + fence.
    Reset();
    std::strcpy(G::ms_ValidSaveName, "t.b");
    CHECK(G::OpenFileForWriting());
    std::vector<char> big(64990, 2);
    stub_UseDataFence = true;
    CHECK(G::_SaveDataToWorkBuffer(big.data(), 64990));
    CHECK(Logged("AddDataFence"));
    char tail[20] = {};
    CHECK(G::_SaveDataToWorkBuffer(tail, 20));
    CHECK(g_files["t.b"].data.size() == 65000);
    CHECK(G::ms_WorkBufferPos == 10);
    CHECK(stub_UseDataFence);
    CHECK(G::CloseFile());

    // OpenFileForReading name variants.
    Reset();
    g_files["GTASAsf1.b"].data.assign(16, 7);
    char name[260] = "GTASAsf1.b";
    CHECK(G::OpenFileForReading(name, 0));
    CHECK(std::strcmp(G::ms_LoadFileNameWithPath, "GTASAsf1.b") == 0);
    CHECK(G::ms_FileSize == 16);
    CHECK(G::ms_WorkBufferPos == 65000);
    CHECK(G::CloseFile());
    g_cloud = true;
    CHECK(G::OpenFileForReading(name, 0));
    CHECK(std::strcmp(G::ms_LoadFileNameWithPath, "GTASAsf1_RID42.b") == 0);
    CHECK(G::CloseFile());
    g_cloud = false;
    stub_FrontEndMenuManager[0xC0] = 1;
    CHECK(G::OpenFileForReading(name, 0));
    CHECK(std::strcmp(G::ms_LoadFileNameWithPath, "GTASAmf1.b") == 0);
    CHECK(G::CloseFile());
    char missing[260] = "nope.b";
    CHECK(!G::OpenFileForReading(missing, 0));
    CHECK(stub_PcSaveHelper == 4);

    // LoadWorkBuffer: unaligned remainder fails without ms_bFailed;
    // read error sets it with PcSaveHelper 5.
    Reset();
    g_files["x.b"].data.assign(6, 1);
    char xname[260] = "x.b";
    CHECK(G::OpenFileForReading(xname, 0));
    CHECK(!G::LoadWorkBuffer());
    CHECK(!G::ms_bFailed);
    CHECK(G::CloseFile());
    Reset();
    g_files["x.b"].data.assign(8, 1);
    CHECK(G::OpenFileForReading(xname, 0));
    g_files["x.b"].error = 1;
    CHECK(!G::LoadWorkBuffer());
    CHECK(G::ms_bFailed);
    CHECK(stub_PcSaveHelper == 5);

    // _LoadDataFromWorkBuffer counts TotalLoadSize even when failed.
    Reset();
    G::ms_bFailed = true;
    char buf[4];
    CHECK(!G::_LoadDataFromWorkBuffer(buf, 4));
    CHECK(stub_TotalLoadSize == 4);

    // GenericSave -> CheckDataNotCorrupt -> GenericLoad round trip.
    Reset();
    G::MakeValidSaveName(0);
    CHECK(G::GenericSave(0));
    CHECK(g_files["GTASAsf1.b"].data.size() == 65000);
    CHECK(Logged("ScriptsSave") && Logged("PoolsSave") &&
          Logged("PostEffectsSave") && Logged("SaveBriefs") &&
          Logged("PadFixPadsAfterSave"));
    CHECK(std::strcmp(G::ms_SaveFileNameJustSaved, "GTASAsf1.b") == 0);
    CHECK(std::memcmp(g_files["GTASAsf1.b"].data.data(), "BLOCK", 5) == 0);
    char saveName[260] = "GTASAsf1.b";
    CHECK(G::CheckDataNotCorrupt(0, saveName));
    g_files["GTASAsf1.b"].data[10] ^= 1;
    CHECK(!G::CheckDataNotCorrupt(0, saveName));
    g_files["GTASAsf1.b"].data[10] ^= 1;

    std::strcpy(g_genName, "GTASAsf1.b");
    g_log.clear();
    CHECK(G::CheckSlotDataValid(0, true));
    CHECK(Logged("StreamingDeleteAllRwObjects"));
    g_files["GTASAsf1.b"].data[10] ^= 1;
    CHECK(!G::CheckSlotDataValid(0, false));
    CHECK(stub_PcSaveHelper == 7);
    g_files["GTASAsf1.b"].data[10] ^= 1;

    std::strcpy(G::ms_LoadFileName, "GTASAsf1.b");
    bool out = true;
    g_log.clear();
    CHECK(G::GenericLoad(out));
    CHECK(!out);
    CHECK(G::m_currentSlotVersionNumber == 4);
    CHECK(!G::ms_bLoading);
    CHECK(Logged("ScriptsLoad") && Logged("PostEffectsLoad") &&
          Logged("LoadBriefs") && Logged("TextLoad") &&
          Logged("LoadingShutdown"));
    CHECK(!g_shutdownArg);

    // Version 2: fence on during load, POSTEFFECTS skipped.
    g_versionKey = 1002;
    g_log.clear();
    CHECK(G::GenericLoad(out));
    CHECK(G::m_currentSlotVersionNumber == 2);
    CHECK(g_fenceAtScriptsLoad);
    CHECK(!Logged("PostEffectsLoad"));

    // Version 1: returns false with out=true, ms_bLoading left true.
    g_versionKey = 1001;
    out = false;
    CHECK(!G::GenericLoad(out));
    CHECK(out);
    CHECK(G::ms_bLoading);
    G::ms_bLoading = false;

    // Tag sync error on the second block.
    g_versionKey = 1004;
    g_files["GTASAsf1.b"].data[433] = 'X';
    CHECK(!G::GenericLoad(out));
    CHECK(!G::ms_bLoading);
    g_files["GTASAsf1.b"].data[433] = 'B';

    // DoAnytimeSavingStuffAfterSucessLoad.
    Reset();
    std::strcpy(stub_anytimeMissionScript, "MIS1");
    G::DoAnytimeSavingStuffAfterSucessLoad();
    CHECK(Logged("TextLoadMissionText"));
    CHECK(Logged("MessagesReloadPreviousBriefArray"));
    CHECK(g_skipDuringMissionText);
    CHECK(!stub_SkipBriefsClear);
    CHECK(stub_anytimeMissionScript[0] == '\0');
    g_log.clear();
    G::DoAnytimeSavingStuffAfterSucessLoad();
    CHECK(!Logged("TextLoadMissionText"));

    // DoGameSpecificStuffAfterSucessLoad.
    Reset();
    stub_IsMissionSave = true;
    stub_bTrainingMission = true;
    G::DoGameSpecificStuffAfterSucessLoad();
    CHECK(g_sceneArg == stub_TheCamera + 8);
    CHECK(g_sceneCollisionArg == stub_TheCamera + 8);
    CHECK(Logged("WorldProcess") && Logged("ScriptsProcess") &&
          Logged("PopCycleUpdate"));
    CHECK(g_rebuildPed == g_ped);
    CHECK(g_fadeTime == 0.0f && g_fadeDir == 0);
    CHECK(stub_JustLoadedDontFadeInYet && stub_StillToFadeOut);
    CHECK(!stub_bTrainingMission);
    CHECK(g_fillColours); // bGangWarsActive false != 1
    alignas(8) char camObj[0x40] = {};
    *reinterpret_cast<void**>(stub_TheCamera + 0x18) = camObj;
    stub_bGangWarsActive = true;
    G::DoGameSpecificStuffAfterSucessLoad();
    CHECK(g_sceneArg == camObj + 0x30);
    CHECK(!g_fillColours);

    // DoGameSpecificStuffBeforeSave.
    Reset();
    stub_Players[0x18B] = 77;
    stub_PlayerInFocus = 1;
    *reinterpret_cast<int16*>(stub_Players + 0x1D8 + 0x180) = 1234;
    G::DoGameSpecificStuffBeforeSave();
    float pedValue = 0;
    std::memcpy(&pedValue, g_ped + 0x6AC, 4);
    CHECK(pedValue == 77.0f);
    CHECK(*reinterpret_cast<int16*>(stub_Players + 0x1D8 + 0x180) == 0);
    CHECK(g_statId == 136 && g_statValue == 1.0f);
    CHECK(g_passTime == 360);
    CHECK(g_wantedPed == g_ped && g_wantedLevel == 0);
    CHECK(g_findPedArg == -1);
    CHECK(!g_endGangWar);
    CHECK(g_tidyA && !g_tidyB);
    CHECK(Logged("RopesShutdown") && Logged("PickupsRemovePickupObjects"));

    if (failures == 0)
        std::printf("test_generic_game_storage: all checks passed\n");
    return failures ? 1 : 0;
}
