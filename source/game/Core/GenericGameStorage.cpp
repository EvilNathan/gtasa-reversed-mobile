#include "GenericGameStorage.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

// CGenericGameStorage implementation reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...), disassembly 0x5743A4..0x575B48
// and 0x5D40C0..0x5D42D0. Status: reversed, NOT yet verified.
//
// Quirks preserved (TERAMATI):
//  - Work buffer is 65001 bytes; flush threshold 65000, checksum
//    append threshold 64997. SaveWorkBuffer(true) at/above that
//    recurses SaveWorkBuffer(false) first, which re-adds the whole
//    buffer into ms_CheckSum a second time.
//  - GenericSave's slot argument is unused; both GenericSave and
//    GenericLoad inline the open-file halves (called here, same
//    observable behaviour). Blocks 7/13/14 (PHONEINFO,
//    PEDGENERATORS, AUDIOSCRIPTOBJECT) write/read only their tag.
//  - GenericLoad skips BLOCK_POSTEFFECTS when the saved version is
//    < 3, sets UseDataFence for version 2, and for version <= 1
//    returns false with out=true (ms_bLoading left true). Tag-sync
//    and tag-load failures also leave ms_bLoading / UseDataFence
//    unrestored on some paths (noted at each label).
//  - _LoadDataFromWorkBuffer adds to TotalLoadSize before the
//    ms_bFailed check, and again for the recursive chunk.
//  - GetSavedVersionNumber calls CKeyGen::GetKey twice per version
//    and discards the first result; no match returns 0, same as
//    version 0.
//  - ReportError: SLERROR_SYNC(2) prints "Saving error",
//    SLERROR_SAVE(0) prints "Loading sync error"; blocks 25/26 and
//    out-of-range blocks set no name (original sprintfs an
//    uninitialised stack buffer — here an empty string, deliberate
//    safe deviation). Other error values print nothing.
//  - MakeValidSaveName stops replacing '?' at the first '\n'.

namespace ggs_ext {

#define EXTV(type, name, sym) extern type name asm(sym)
#define EXT(ret, name, args, sym) ret name args asm(sym)

// External globals (original addresses in header-style comments).
EXTV(int32, PcSaveHelper, "PcSaveHelper");                 // 0xC9B318, C_PcSave (4 bytes)
EXTV(char, DefaultPCSaveFileName[260], "DefaultPCSaveFileName");   // 0x88CB08 "GTASAsf"
EXTV(char, MarketingPCSaveFileName[260], "MarketingPCSaveFileName"); // 0x88CC0C "GTASAmf"
EXTV(char, FrontEndMenuManager[], "FrontEndMenuManager");  // 0xC1DE40, byte at +0xC0
EXTV(char, TheText[], "TheText");                          // 0xCA0888
EXTV(char, ThePaths[], "ThePaths");                        // 0x9869C0
EXTV(char, TheCamera[], "TheCamera");                      // 0xBBA8D0
EXTV(char, Players[], "_ZN6CWorld7PlayersE");              // 0xBDC738, stride 0x1D8
EXTV(uint8, PlayerInFocus, "_ZN6CWorld13PlayerInFocusE");  // 0xBDCAE8
EXTV(bool, UseDataFence, "UseDataFence");                  // 0xC88608
EXTV(int32, TotalLoadSize, "TotalLoadSize");               // 0xC885D4
EXTV(bool, SkipBriefsClear, "SkipBriefsClear");            // 0xC9B316
EXTV(bool, IsMissionSave, "IsMissionSave");                // 0xC885F5
EXTV(bool, JustLoadedDontFadeInYet, "JustLoadedDontFadeInYet"); // 0xC99270
EXTV(bool, StillToFadeOut, "StillToFadeOut");              // 0xC99271
EXTV(char, anytimeMissionScript[8], "anytimeMissionScript"); // 0xC9B30E
EXTV(bool, bGangWarsActive, "_ZN9CGangWars15bGangWarsActiveE");
EXTV(bool, bTrainingMission, "_ZN9CGangWars16bTrainingMissionE");

EXT(bool, IsCloudSlot, (int32), "_Z11IsCloudSloti");
EXT(char*, GetRockstarID, (), "GetRockstarID"); // import libSCAnd.so (UND in libGTASA)
EXT(void, ResetFenceCount, (), "_Z15ResetFenceCountv");
EXT(void, AddDataFence, (), "_Z12AddDataFencev");
EXT(void, ReadDataFence, (), "_Z13ReadDataFencev");
EXT(void, SaveBriefs, (), "_Z10SaveBriefsv");
EXT(void, LoadBriefs, (), "_Z10LoadBriefsv");
EXT(void*, FindPlayerPed, (int32), "_Z13FindPlayerPedi");
EXT(uint32, KeyGenGetKey, (const char*), "_ZN7CKeyGen6GetKeyEPKc");

EXT(unsigned long long, FileMgrOpenFile, (const char*, const char*),
    "_ZN8CFileMgr8OpenFileEPKcS1_");
EXT(int32, FileMgrCloseFile, (unsigned long long), "_ZN8CFileMgr9CloseFileEy");
EXT(int32, FileMgrWrite, (unsigned long long, char*, int32), "_ZN8CFileMgr5WriteEyPci");
EXT(int32, FileMgrReadBytes, (unsigned long long, char*, int32),
    "_ZN8CFileMgr9ReadBytesEyPci");
EXT(int32, FileMgrGetTotalSize, (unsigned long long), "_ZN8CFileMgr12GetTotalSizeEy");
EXT(int32, FileMgrGetErrorReadWrite, (unsigned long long),
    "_ZN8CFileMgr17GetErrorReadWriteEy");
EXT(void, FileMgrSetDir, (const char*), "_ZN8CFileMgr6SetDirEPKc");
EXT(void, FileMgrSetDirMyDocuments, (), "_ZN8CFileMgr17SetDirMyDocumentsEv");
EXT(void, GenerateGameFilename, (void*, int32, char*),
    "_ZN8C_PcSave20GenerateGameFilenameEiPc");
EXT(void, SimpleVarsConstruct, (void*),
    "_ZN29CSimpleVariablesSaveStructure9ConstructEv");
EXT(void, SimpleVarsExtract, (void*, uint32&),
    "_ZN29CSimpleVariablesSaveStructure7ExtractERj");

// Per-block Save/Load and misc externals, in block order.
EXT(void, ScriptsSave, (), "_ZN11CTheScripts4SaveEv");
EXT(void, ScriptsLoad, (), "_ZN11CTheScripts4LoadEv");
EXT(void, PoolsSave, (), "_ZN6CPools4SaveEv");
EXT(bool, PoolsLoad, (), "_ZN6CPools4LoadEv");
EXT(void, DoScriptSetupAfterPoolsHaveLoaded, (),
    "_ZN11CTheScripts33DoScriptSetupAfterPoolsHaveLoadedEv");
EXT(void, GaragesSave, (), "_ZN8CGarages4SaveEv");
EXT(void, GaragesLoad, (), "_ZN8CGarages4LoadEv");
EXT(void, GameLogicSave, (), "_ZN10CGameLogic4SaveEv");
EXT(void, GameLogicLoad, (), "_ZN10CGameLogic4LoadEv");
EXT(void, PathFindSave, (void*), "_ZN9CPathFind4SaveEv");
EXT(void, PathFindLoad, (void*), "_ZN9CPathFind4LoadEv");
EXT(void, PickupsSave, (), "_ZN8CPickups4SaveEv");
EXT(void, PickupsLoad, (), "_ZN8CPickups4LoadEv");
EXT(void, RestartSave, (), "_ZN8CRestart4SaveEv");
EXT(void, RestartLoad, (), "_ZN8CRestart4LoadEv");
EXT(void, RadarSave, (), "_ZN6CRadar4SaveEv");
EXT(void, RadarLoad, (), "_ZN6CRadar4LoadEv");
EXT(void, ZonesSave, (), "_ZN9CTheZones4SaveEv");
EXT(void, ZonesLoad, (), "_ZN9CTheZones4LoadEv");
EXT(void, GangsSave, (), "_ZN6CGangs4SaveEv");
EXT(void, GangsLoad, (), "_ZN6CGangs4LoadEv");
EXT(void, CarGeneratorsSave, (), "_ZN17CTheCarGenerators4SaveEv");
EXT(void, CarGeneratorsLoad, (), "_ZN17CTheCarGenerators4LoadEv");
EXT(void, PlayerInfoSave, (void*), "_ZN11CPlayerInfo4SaveEv");
EXT(void, PlayerInfoLoad, (void*), "_ZN11CPlayerInfo4LoadEv");
EXT(void, StatsSave, (), "_ZN6CStats4SaveEv");
EXT(void, StatsLoad, (), "_ZN6CStats4LoadEv");
EXT(void, SetPiecesSave, (), "_ZN10CSetPieces4SaveEv");
EXT(void, SetPiecesLoad, (), "_ZN10CSetPieces4LoadEv");
EXT(void, StreamingSave, (), "_ZN10CStreaming4SaveEv");
EXT(void, StreamingLoad, (), "_ZN10CStreaming4LoadEv");
EXT(void, PedTypeSave, (), "_ZN8CPedType4SaveEv");
EXT(void, PedTypeLoad, (), "_ZN8CPedType4LoadEv");
EXT(void, TagManagerSave, (), "_ZN11CTagManager4SaveEv");
EXT(void, TagManagerLoad, (), "_ZN11CTagManager4LoadEv");
EXT(void, IplStoreSave, (), "_ZN9CIplStore4SaveEv");
EXT(void, IplStoreLoad, (), "_ZN9CIplStore4LoadEv");
EXT(void, ShoppingSave, (), "_ZN9CShopping4SaveEv");
EXT(void, ShoppingLoad, (), "_ZN9CShopping4LoadEv");
EXT(void, GangWarsSave, (), "_ZN9CGangWars4SaveEv");
EXT(void, GangWarsLoad, (), "_ZN9CGangWars4LoadEv");
EXT(void, StuntJumpSave, (), "_ZN17CStuntJumpManager4SaveEv");
EXT(void, StuntJumpLoad, (), "_ZN17CStuntJumpManager4LoadEv");
EXT(void, EntryExitSave, (), "_ZN17CEntryExitManager4SaveEv");
EXT(void, EntryExitLoad, (), "_ZN17CEntryExitManager4LoadEv");
EXT(void, RadioSave, (), "_ZN20CAERadioTrackManager4SaveEv");
EXT(void, RadioLoad, (), "_ZN20CAERadioTrackManager4LoadEv");
EXT(void, SaveUser3dMarkers, (), "_ZN10C3dMarkers17SaveUser3dMarkersEv");
EXT(void, LoadUser3dMarkers, (), "_ZN10C3dMarkers17LoadUser3dMarkersEv");
EXT(void, PostEffectsSave, (), "_ZN12CPostEffects4SaveEv");
EXT(void, PostEffectsLoad, (), "_ZN12CPostEffects4LoadEv");

EXT(void, CheatResetCheats, (), "_ZN6CCheat11ResetCheatsEv");
EXT(void, LoadingNewChunkLoaded, (), "_ZN14CLoadingScreen14NewChunkLoadedEv");
EXT(void, LoadingShutdown, (bool), "_ZN14CLoadingScreen8ShutdownEb");
EXT(void, PadFixPadsAfterSave, (), "_ZN4CPad16FixPadsAfterSaveEv");
EXT(void, StreamingDeleteAllRwObjects, (), "_ZN10CStreaming18DeleteAllRwObjectsEv");
EXT(void, TextLoadMissionText, (void*, char*), "_ZN5CText15LoadMissionTextEPc");
EXT(void, TextLoad, (void*, uint8), "_ZN5CText4LoadEh");
EXT(void, MessagesReloadPreviousBriefArray, (),
    "_ZN9CMessages24ReloadPreviousBriefArrayEv");
EXT(void, CollisionSortOutAfterLoad, (), "_ZN10CCollision25SortOutCollisionAfterLoadEv");
EXT(void, StreamingLoadSceneCollision, (const void*),
    "_ZN10CStreaming18LoadSceneCollisionERK7CVector");
EXT(void, StreamingLoadScene, (const void*), "_ZN10CStreaming9LoadSceneERK7CVector");
EXT(void, StreamingLoadAllRequestedModels, (bool),
    "_ZN10CStreaming22LoadAllRequestedModelsEb");
EXT(void, StreamingRemoveInappropriatePedModels, (),
    "_ZN10CStreaming28RemoveInappropriatePedModelsEv");
EXT(void, GameTidyUpMemory, (bool, bool), "_ZN5CGame12TidyUpMemoryEbb");
EXT(void, CameraFade, (void*, float, int16), "_ZN7CCamera4FadeEfs");
EXT(void, WorldProcess, (), "_ZN6CWorld7ProcessEv");
EXT(void, ScriptsProcess, (), "_ZN11CTheScripts7ProcessEv");
EXT(void, TagManagerUpdateNumTagged, (), "_ZN11CTagManager15UpdateNumTaggedEv");
EXT(void, ClothesRebuildPlayer, (void*, bool), "_ZN8CClothes13RebuildPlayerEP10CPlayerPedb");
EXT(void, PopCycleUpdate, (), "_ZN9CPopCycle6UpdateEv");
EXT(void, GangWarsClearSpecificZones, (),
    "_ZN9CGangWars34ClearSpecificZonesToTriggerGangWarEv");
EXT(void, ZonesFillWithGangColours, (bool),
    "_ZN9CTheZones24FillZonesWithGangColoursEb");
EXT(void, RopesShutdown, (), "_ZN6CRopes8ShutdownEv");
EXT(void, PickupsRemovePickupObjects, (), "_ZN8CPickups19RemovePickupObjectsEv");
EXT(void, GangWarsEndGangWar, (bool), "_ZN9CGangWars10EndGangWarEb");
EXT(void, StatsIncrementStat, (uint16, float), "_ZN6CStats13IncrementStatEtf");
EXT(void, GameLogicPassTime, (uint32), "_ZN10CGameLogic8PassTimeEj");
EXT(void, PlayerPedResetSprintEnergy, (void*), "_ZN10CPlayerPed17ResetSprintEnergyEv");
EXT(void, PlayerPedSetWantedLevel, (void*, int32), "_ZN10CPlayerPed14SetWantedLevelEi");

#undef EXT
#undef EXTV
} // namespace ggs_ext
using namespace ggs_ext;
// Definisi storage TU ini (audit adapter dua-sisi):
// sebelumnya hanya extern di semua TU, sehingga referensi
// rev mengikat objek libGTASA.so asli dan rev_<nama>
// adapter tidak ada. Ukuran/alamat/init symtab+.data asli
// persis (TERAMATI); .bss nol.
int32 TotalLoadSizeStorage asm("TotalLoadSize"); // 0xC885D4 .bss
bool IsMissionSaveStorage asm("IsMissionSave");  // 0xC885F5 .bss

int32 CGenericGameStorage::m_currentSlotVersionNumber;
uint32 CGenericGameStorage::ms_CheckSum;
char CGenericGameStorage::ms_LoadFileName[260];
char CGenericGameStorage::ms_LoadFileNameWithPath[260];
char CGenericGameStorage::ms_ValidSaveName[260];
char CGenericGameStorage::ms_SaveFileNameJustSaved[260];
char CGenericGameStorage::ms_BlockTagName[6] = "BLOCK";
int32 CGenericGameStorage::ms_Slots[9];
GxtChar CGenericGameStorage::ms_SlotFileName[9][260];
GxtChar CGenericGameStorage::ms_SlotSaveDate[9][70];
eLevelName CGenericGameStorage::ms_LevelToLoad;
EndianBuffer CGenericGameStorage::ms_WorkBuffer;
uint8* CGenericGameStorage::_ms_WorkBuffer;
uint32 CGenericGameStorage::ms_WorkBufferPos;
uint32 CGenericGameStorage::ms_WorkBufferSize = 65000;
unsigned long long CGenericGameStorage::ms_FileHandle;
uint32 CGenericGameStorage::ms_FilePos;
uint32 CGenericGameStorage::ms_FileSize;
bool CGenericGameStorage::ms_bFailed;
bool CGenericGameStorage::ms_bLoading;

namespace {

constexpr uint32 kWorkBufferAlloc = 65001; // 0xFDE9
constexpr uint32 kWorkBufferFlush = 65000; // 0xFDE8
constexpr int32 kSimpleVarsSize = 0x1AC;

void AllocWorkBuffer() {
    if (!CGenericGameStorage::_ms_WorkBuffer) {
        CGenericGameStorage::_ms_WorkBuffer = new uint8[kWorkBufferAlloc];
        CGenericGameStorage::ms_WorkBuffer = {
            CGenericGameStorage::_ms_WorkBuffer, kWorkBufferAlloc};
    }
}

// Original pattern everywhere: delete[] + null _ms_WorkBuffer and
// zero ms_WorkBuffer, but only when _ms_WorkBuffer was non-null.
void DeleteWorkBuffer() {
    if (CGenericGameStorage::_ms_WorkBuffer) {
        delete[] CGenericGameStorage::_ms_WorkBuffer;
        CGenericGameStorage::_ms_WorkBuffer = nullptr;
        CGenericGameStorage::ms_WorkBuffer = {nullptr, 0};
    }
}

void* PlayerInfoPtr() {
    return Players + PlayerInFocus * 0x1D8;
}

} // namespace

bool CGenericGameStorage::OpenFileForWriting() {
    ms_FileHandle = FileMgrOpenFile(ms_ValidSaveName, "wb");
    if (!ms_FileHandle) {
        PcSaveHelper = 4;
        return false;
    }
    ms_FilePos = 0;
    ms_WorkBufferPos = 0;
    AllocWorkBuffer();
    return true;
}

bool CGenericGameStorage::CloseFile() {
    DeleteWorkBuffer();
    return FileMgrCloseFile(ms_FileHandle) == 0;
}

bool CGenericGameStorage::SaveWorkBuffer(bool appendCheckSum) {
    if (ms_bFailed)
        return false;
    uint32 pos = ms_WorkBufferPos;
    if (pos == 0)
        return true;
    for (uint32 i = 0; i < pos; ++i)
        ms_CheckSum += _ms_WorkBuffer[i];
    if (appendCheckSum) {
        if (pos >= kWorkBufferFlush - 3) {
            SaveWorkBuffer(false); // re-adds checksum (quirk)
            pos = ms_WorkBufferPos;
        }
        *reinterpret_cast<uint32*>(ms_WorkBuffer.data + pos) = ms_CheckSum;
        ms_WorkBufferPos += 4;
        pos = ms_WorkBufferPos;
    }
    int32 written = FileMgrWrite(ms_FileHandle,
                                 reinterpret_cast<char*>(_ms_WorkBuffer),
                                 static_cast<int32>(pos));
    int32 error = FileMgrGetErrorReadWrite(ms_FileHandle);
    if (error != 0 || written != static_cast<int32>(ms_WorkBufferPos)) {
        PcSaveHelper = 11;
        DeleteWorkBuffer();
        if (FileMgrCloseFile(ms_FileHandle) != 0)
            PcSaveHelper = 6;
        std::strncpy(ms_SaveFileNameJustSaved, ms_ValidSaveName, 259);
        ms_bFailed = true;
        return false;
    }
    ms_WorkBufferPos = 0;
    ms_FilePos += static_cast<uint32>(written);
    return true;
}

bool CGenericGameStorage::LoadWorkBuffer() {
    if (ms_bFailed)
        return false;
    uint32 toRead = ms_FilePos + kWorkBufferFlush > ms_FileSize
                        ? ms_FileSize - ms_FilePos
                        : kWorkBufferFlush;
    if (toRead == 0)
        return false; // ms_bFailed untouched (quirk)
    if (toRead != ((toRead + 3) & ~3u))
        return false;
    int32 read = FileMgrReadBytes(ms_FileHandle,
                                  reinterpret_cast<char*>(_ms_WorkBuffer),
                                  static_cast<int32>(toRead));
    ms_WorkBuffer = {_ms_WorkBuffer, toRead};
    int32 error = FileMgrGetErrorReadWrite(ms_FileHandle);
    if (read != static_cast<int32>(toRead) || error != 0) {
        PcSaveHelper = 5;
        DeleteWorkBuffer();
        if (FileMgrCloseFile(ms_FileHandle) != 0)
            PcSaveHelper = 6;
        ms_bFailed = true;
        return false;
    }
    ms_FilePos += toRead;
    ms_WorkBufferSize = toRead;
    ms_WorkBufferPos = 0;
    return true;
}

bool CGenericGameStorage::_SaveDataToWorkBuffer(void* data, int32 size) {
    if (ms_bFailed)
        return false;
    if (UseDataFence)
        AddDataFence();
    if (size >= 1) {
        if (ms_WorkBufferPos + static_cast<uint32>(size) >= kWorkBufferAlloc) {
            bool fence = UseDataFence;
            int32 chunk = static_cast<int32>(kWorkBufferFlush - ms_WorkBufferPos);
            UseDataFence = false;
            if (!_SaveDataToWorkBuffer(data, chunk))
                return false; // fence left off (quirk)
            UseDataFence = fence;
            if (!SaveWorkBuffer(false))
                return false;
            data = static_cast<char*>(data) + chunk;
            size -= chunk;
        }
        std::memcpy(_ms_WorkBuffer + ms_WorkBufferPos, data,
                    static_cast<std::size_t>(size));
        ms_WorkBufferPos += static_cast<uint32>(size);
    }
    return true;
}

bool CGenericGameStorage::_LoadDataFromWorkBuffer(void* data, int32 size) {
    TotalLoadSize += size; // before the failed check (quirk)
    if (ms_bFailed)
        return false;
    if (UseDataFence)
        ReadDataFence();
    if (size >= 1) {
        if (ms_WorkBufferPos + static_cast<uint32>(size) > ms_WorkBufferSize) {
            bool fence = UseDataFence;
            int32 chunk = static_cast<int32>(kWorkBufferFlush - ms_WorkBufferPos);
            UseDataFence = false;
            if (!_LoadDataFromWorkBuffer(data, chunk))
                return false; // fence left off (quirk)
            UseDataFence = fence;
            if (!LoadWorkBuffer())
                return false;
            data = static_cast<char*>(data) + chunk;
            size -= chunk;
        }
        std::memcpy(data, _ms_WorkBuffer + ms_WorkBufferPos,
                    static_cast<std::size_t>(size));
        ms_WorkBufferPos += static_cast<uint32>(size);
    }
    return true;
}

bool CGenericGameStorage::OpenFileForReading(char* name, uint32 slot) {
    if (name) {
        std::strcpy(ms_LoadFileName, name);
        if (FrontEndMenuManager[0xC0]) {
            std::sprintf(ms_LoadFileNameWithPath, "%s%i%s",
                         MarketingPCSaveFileName,
                         static_cast<int32>(slot) + 1, ".b");
        } else if (IsCloudSlot(static_cast<int32>(slot))) {
            std::sprintf(ms_LoadFileNameWithPath, "%s%i_%s%s",
                         DefaultPCSaveFileName,
                         static_cast<int32>(slot) + 1, GetRockstarID(), ".b");
        } else {
            std::sprintf(ms_LoadFileNameWithPath, "%s%i%s",
                         DefaultPCSaveFileName,
                         static_cast<int32>(slot) + 1, ".b");
        }
    }
    FileMgrSetDirMyDocuments();
    ms_FileHandle = FileMgrOpenFile(ms_LoadFileName, "rb");
    FileMgrSetDir("");
    if (!ms_FileHandle) {
        PcSaveHelper = 4;
        return false;
    }
    ms_FileSize = static_cast<uint32>(FileMgrGetTotalSize(ms_FileHandle));
    ms_FilePos = 0;
    ms_WorkBufferSize = kWorkBufferFlush;
    ms_WorkBufferPos = kWorkBufferFlush; // forces first LoadWorkBuffer
    AllocWorkBuffer();
    return true;
}

bool CGenericGameStorage::GenericSave(int32 /*slot*/) {
    ResetFenceCount();
    ms_bFailed = false;
    if (!OpenFileForWriting())
        return false;
    ms_CheckSum = 0;
    for (int32 block = -1;;) {
        bool fence = UseDataFence;
        UseDataFence = false;
        if (!_SaveDataToWorkBuffer(ms_BlockTagName, 5))
            goto fail; // fence left off (quirk)
        UseDataFence = fence;
        switch (block + 1) {
        case BLOCK_SIMPLE_VARIABLES: {
            alignas(8) char simpleVars[kSimpleVarsSize];
            SimpleVarsConstruct(simpleVars);
            bool savedFence = UseDataFence;
            UseDataFence = false;
            void* copy = std::malloc(kSimpleVarsSize);
            std::memcpy(copy, simpleVars, kSimpleVarsSize);
            bool ok = _SaveDataToWorkBuffer(copy, kSimpleVarsSize);
            std::free(copy);
            ms_bFailed = !ok;
            UseDataFence = savedFence;
            break;
        }
        case BLOCK_SCRIPTS: ScriptsSave(); break;
        case BLOCK_POOLS: PoolsSave(); break;
        case BLOCK_GARAGES: GaragesSave(); break;
        case BLOCK_GAMELOGIC: GameLogicSave(); break;
        case BLOCK_PATHS: PathFindSave(ThePaths); break;
        case BLOCK_PICKUPS: PickupsSave(); break;
        case BLOCK_RESTART: RestartSave(); break;
        case BLOCK_RADAR: RadarSave(); break;
        case BLOCK_ZONES: ZonesSave(); break;
        case BLOCK_GANGS: GangsSave(); break;
        case BLOCK_CARGENERATORS: CarGeneratorsSave(); break;
        case BLOCK_PLAYERINFO: PlayerInfoSave(PlayerInfoPtr()); break;
        case BLOCK_STATS: StatsSave(); break;
        case BLOCK_SETPIECES: SetPiecesSave(); break;
        case BLOCK_STREAMING: StreamingSave(); break;
        case BLOCK_PEDTYPE: PedTypeSave(); break;
        case BLOCK_TAGS: TagManagerSave(); break;
        case BLOCK_IPLS: IplStoreSave(); break;
        case BLOCK_SHOPPING: ShoppingSave(); break;
        case BLOCK_GANGWARS: GangWarsSave(); break;
        case BLOCK_STUNTJUMPS: StuntJumpSave(); break;
        case BLOCK_ENTRYEXIT: EntryExitSave(); break;
        case BLOCK_RADIO: RadioSave(); break;
        case BLOCK_USER_3DMARKERS: SaveUser3dMarkers(); break;
        case BLOCK_POSTEFFECTS: PostEffectsSave(); break;
        default: break; // PHONEINFO/PEDGENERATORS/AUDIOSCRIPTOBJECT: tag only
        }
        if (ms_bFailed)
            goto fail;
        if (++block > 27)
            break;
    }
    SaveBriefs();
    if (static_cast<int32>(64996 - ms_WorkBufferPos) >= 0) {
        ms_WorkBufferPos = 64996; // pad with stale buffer bytes (quirk)
    } else {
        ms_WorkBufferPos = kWorkBufferFlush;
        if (!SaveWorkBuffer(false))
            goto fail;
    }
    {
        bool saved = SaveWorkBuffer(true);
        DeleteWorkBuffer();
        int32 closeResult = FileMgrCloseFile(ms_FileHandle);
        if (saved) {
            std::strncpy(ms_SaveFileNameJustSaved, ms_ValidSaveName, 259);
            if (closeResult == 0) {
                PadFixPadsAfterSave();
                return true;
            }
        }
        return false;
    }
fail:
    DeleteWorkBuffer();
    FileMgrCloseFile(ms_FileHandle);
    return false;
}

bool CGenericGameStorage::GenericLoad(bool& out) {
    TotalLoadSize = 0;
    ResetFenceCount();
    bool savedFence = UseDataFence;
    out = false;
    ms_bFailed = false;
    ms_CheckSum = 0;
    CheatResetCheats();
    // OpenFileForReading's second half, inlined in the original.
    FileMgrSetDirMyDocuments();
    ms_FileHandle = FileMgrOpenFile(ms_LoadFileName, "rb");
    FileMgrSetDir("");
    if (!ms_FileHandle) {
        PcSaveHelper = 4;
        return false;
    }
    ms_FileSize = static_cast<uint32>(FileMgrGetTotalSize(ms_FileHandle));
    ms_FilePos = 0;
    ms_WorkBufferSize = kWorkBufferFlush;
    ms_WorkBufferPos = kWorkBufferFlush;
    AllocWorkBuffer();
    ms_bLoading = true;

    alignas(8) char simpleVars[kSimpleVarsSize];
    char simpleData[kSimpleVarsSize];
    uint32 versionKey = 0;
    char tag[5];
    int32 block = -1;
    for (;;) {
        if (block == 27 && m_currentSlotVersionNumber < 3)
            break; // old saves have no POSTEFFECTS block
        LoadingNewChunkLoaded();
        bool fence = UseDataFence;
        UseDataFence = false;
        if (!_LoadDataFromWorkBuffer(tag, 5))
            goto failNoReport;
        UseDataFence = fence;
        if (std::strncmp(tag, ms_BlockTagName, 5) != 0)
            goto syncError;
        switch (block + 1) {
        case BLOCK_SIMPLE_VARIABLES: {
            SimpleVarsConstruct(simpleVars);
            bool savedFence2 = UseDataFence;
            UseDataFence = false;
            bool ok = _LoadDataFromWorkBuffer(simpleData, kSimpleVarsSize);
            ms_bFailed = !ok;
            UseDataFence = savedFence2;
            if (!ms_bFailed) {
                // NOTE: simpleData is never handed to Extract in the
                // original either; how Extract sees it is BELUM
                // TERBUKTI (presumably via a global EndianBuffer).
                SimpleVarsExtract(simpleVars, versionKey);
                m_currentSlotVersionNumber =
                    static_cast<int32>(GetSavedVersionNumber(versionKey));
                if (m_currentSlotVersionNumber <= 1)
                    goto versionOld;
                if (m_currentSlotVersionNumber == 2)
                    UseDataFence = true;
            }
            break;
        }
        case BLOCK_SCRIPTS: ScriptsLoad(); break;
        case BLOCK_POOLS:
            if (PoolsLoad())
                DoScriptSetupAfterPoolsHaveLoaded();
            break;
        case BLOCK_GARAGES: GaragesLoad(); break;
        case BLOCK_GAMELOGIC: GameLogicLoad(); break;
        case BLOCK_PATHS: PathFindLoad(ThePaths); break;
        case BLOCK_PICKUPS: PickupsLoad(); break;
        case BLOCK_RESTART: RestartLoad(); break;
        case BLOCK_RADAR: RadarLoad(); break;
        case BLOCK_ZONES: ZonesLoad(); break;
        case BLOCK_GANGS: GangsLoad(); break;
        case BLOCK_CARGENERATORS: CarGeneratorsLoad(); break;
        case BLOCK_PLAYERINFO: PlayerInfoLoad(PlayerInfoPtr()); break;
        case BLOCK_STATS: StatsLoad(); break;
        case BLOCK_SETPIECES: SetPiecesLoad(); break;
        case BLOCK_STREAMING: StreamingLoad(); break;
        case BLOCK_PEDTYPE: PedTypeLoad(); break;
        case BLOCK_TAGS: TagManagerLoad(); break;
        case BLOCK_IPLS: IplStoreLoad(); break;
        case BLOCK_SHOPPING: ShoppingLoad(); break;
        case BLOCK_GANGWARS: GangWarsLoad(); break;
        case BLOCK_STUNTJUMPS: StuntJumpLoad(); break;
        case BLOCK_ENTRYEXIT: EntryExitLoad(); break;
        case BLOCK_RADIO: RadioLoad(); break;
        case BLOCK_USER_3DMARKERS: LoadUser3dMarkers(); break;
        case BLOCK_POSTEFFECTS: PostEffectsLoad(); break;
        default: break; // tag only, as in GenericSave
        }
        if (ms_bFailed)
            goto loadError;
        if (++block >= 28)
            break;
    }
    LoadBriefs();
    UseDataFence = savedFence;
    ms_bLoading = false;
    DeleteWorkBuffer();
    if (FileMgrCloseFile(ms_FileHandle) != 0)
        return false;
    DoGameSpecificStuffAfterSucessLoad();
    DoAnytimeSavingStuffAfterSucessLoad();
    LoadingShutdown(false);
    return true;

failNoReport: // ms_bLoading/fence left as-is (quirk)
    DeleteWorkBuffer();
    FileMgrCloseFile(ms_FileHandle);
    return false;
syncError: // fence left as-is (quirk)
    if (block + 1 >= 1)
        ReportError(static_cast<eBlocks>(block), SLERROR_SYNC);
    if (block == 0)
        SimpleVarsExtract(simpleVars, versionKey);
    DeleteWorkBuffer();
    FileMgrCloseFile(ms_FileHandle);
    ms_bLoading = false;
    return false;
loadError:
    ReportError(static_cast<eBlocks>(block + 1), SLERROR_LOAD);
    DeleteWorkBuffer();
    FileMgrCloseFile(ms_FileHandle);
    UseDataFence = savedFence;
    ms_bLoading = false;
    return false;
versionOld: // ms_bLoading left true (quirk)
    SimpleVarsExtract(simpleVars, versionKey);
    DeleteWorkBuffer();
    FileMgrCloseFile(ms_FileHandle);
    out = true;
    return false;
}

void CGenericGameStorage::ReportError(eBlocks block, eSaveLoadError error) {
    char name[32] = {};
    switch (block) {
    case BLOCK_SIMPLE_VARIABLES: std::strcpy(name, "SIMPLE_VARIABLES"); break;
    case BLOCK_SCRIPTS: std::strcpy(name, "SCRIPTS"); break;
    case BLOCK_POOLS: std::strcpy(name, "POOLS"); break;
    case BLOCK_GARAGES: std::strcpy(name, "GARAGES"); break;
    case BLOCK_GAMELOGIC: std::strcpy(name, "GAMELOGIC"); break;
    case BLOCK_PATHS: std::strcpy(name, "PATHS"); break;
    case BLOCK_PICKUPS: std::strcpy(name, "PICKUPS"); break;
    case BLOCK_PHONEINFO: std::strcpy(name, "PHONEINFO"); break;
    case BLOCK_RESTART: std::strcpy(name, "RESTART"); break;
    case BLOCK_RADAR: std::strcpy(name, "RADAR"); break;
    case BLOCK_ZONES: std::strcpy(name, "ZONES"); break;
    case BLOCK_GANGS: std::strcpy(name, "GANGS"); break;
    case BLOCK_CARGENERATORS: std::strcpy(name, "CAR GENERATORS"); break;
    case BLOCK_PEDGENERATORS: std::strcpy(name, "PED GENERATORS"); break;
    case BLOCK_AUDIOSCRIPTOBJECT: std::strcpy(name, "AUDIO SCRIPT OBJECT"); break;
    case BLOCK_PLAYERINFO: std::strcpy(name, "PLAYERINFO"); break;
    case BLOCK_STATS: std::strcpy(name, "STATS"); break;
    case BLOCK_SETPIECES: std::strcpy(name, "SET PIECES"); break;
    case BLOCK_STREAMING: std::strcpy(name, "STREAMING"); break;
    case BLOCK_PEDTYPE: std::strcpy(name, "PED TYPES"); break;
    case BLOCK_TAGS: std::strcpy(name, "TAGS"); break;
    case BLOCK_IPLS: std::strcpy(name, "IPLS"); break;
    case BLOCK_SHOPPING: std::strcpy(name, "SHOPPING"); break;
    case BLOCK_GANGWARS: std::strcpy(name, "GANGWARS"); break;
    case BLOCK_STUNTJUMPS: std::strcpy(name, "STUNTJUMPS"); break;
    case BLOCK_USER_3DMARKERS: std::strcpy(name, "USER3DMARKERS"); break;
    case BLOCK_POSTEFFECTS: std::strcpy(name, "POSTEFFECTS"); break;
    default: break; // ENTRYEXIT/RADIO/out-of-range: no name (quirk)
    }
    const char* fmt;
    if (error == SLERROR_SYNC)
        fmt = "Saving error: %s";
    else if (error == SLERROR_LOAD)
        fmt = "Loading error: %s";
    else if (error == SLERROR_SAVE)
        fmt = "Loading sync error: %s";
    else
        return;
    char buf[100];
    std::sprintf(buf, fmt, name);
}

uint32 CGenericGameStorage::GetSavedVersionNumber(uint32 key) {
    char buf[40];
    for (int32 version = 0; version <= 4; ++version) {
        std::sprintf(buf, "GTASA%d", version);
        KeyGenGetKey(buf); // discarded (quirk)
        if (KeyGenGetKey(buf) == key)
            return static_cast<uint32>(version);
    }
    return 0;
}

uint32 CGenericGameStorage::GetCurrentVersionNumber() {
    char buf[40];
    std::sprintf(buf, "GTASA%d", 4);
    return KeyGenGetKey(buf);
}

bool CGenericGameStorage::CheckSlotDataValid(int32 slot, bool deleteRwObjects) {
    char name[260];
    GenerateGameFilename(&PcSaveHelper, slot, name);
    if (CheckDataNotCorrupt(slot, name)) {
        if (deleteRwObjects)
            StreamingDeleteAllRwObjects();
        return true;
    }
    PcSaveHelper = 7;
    return false;
}

bool CGenericGameStorage::CheckDataNotCorrupt(int32 slot, char* name) {
    ms_bFailed = false;
    if (!OpenFileForReading(name, static_cast<uint32>(slot)))
        return false;
    PcSaveHelper = 0;
    uint32 checkSum = 0;
    while (LoadWorkBuffer()) {
        for (uint32 i = 0; i < ms_WorkBufferSize; ++i)
            checkSum += _ms_WorkBuffer[i];
    }
    if (PcSaveHelper == 0 && ms_WorkBufferSize > 3) {
        uint32 stored = *reinterpret_cast<uint32*>(
            ms_WorkBuffer.data + (ms_WorkBufferSize - 4));
        for (uint32 i = ms_WorkBufferSize - 4; i < ms_WorkBufferSize; ++i)
            checkSum -= _ms_WorkBuffer[i];
        DeleteWorkBuffer();
        FileMgrCloseFile(ms_FileHandle);
        return checkSum == stored;
    }
    DeleteWorkBuffer();
    FileMgrCloseFile(ms_FileHandle);
    return false;
}

void CGenericGameStorage::MakeValidSaveName(int32 slot) {
    char tmp[260];
    tmp[0] = '\0';
    if (IsCloudSlot(slot)) {
        if (std::snprintf(tmp, sizeof(tmp), "%s%i_%s", DefaultPCSaveFileName,
                          slot + 1, GetRockstarID())
            >= static_cast<int32>(sizeof(tmp))) {
            tmp[0x101] = '\0'; // cap asli: 257 + ".b" = 259 + NUL
        }
    } else {
        if (std::snprintf(tmp, sizeof(tmp), "%s%i", DefaultPCSaveFileName,
                          slot + 1)
            >= static_cast<int32>(sizeof(tmp)))
            tmp[0x101] = '\0';
    }
    if (std::strlen(tmp) >= 0x101)
        tmp[0x101] = '\0';
    char* end = tmp + std::strlen(tmp);
    end[0] = '.';
    end[1] = 'b';
    end[2] = '\0';
    std::strcpy(ms_ValidSaveName, tmp);
    for (char* p = ms_ValidSaveName; *p && *p != '\n'; ++p) {
        if (*p == '?')
            *p = ' ';
    }
}

GxtChar* CGenericGameStorage::GetNameOfSavedGame(int32 slot) {
    return ms_SlotFileName[slot];
}

void CGenericGameStorage::InitRadioStationPositionList() {}

uint32 CGenericGameStorage::GetSavedRadioStationPosition(int32 /*station*/) {
    return 0;
}

void CGenericGameStorage::DoAnytimeSavingStuffAfterSucessLoad() {
    if (anytimeMissionScript[0]) {
        SkipBriefsClear = true;
        TextLoadMissionText(TheText, anytimeMissionScript);
        SkipBriefsClear = false;
    }
    MessagesReloadPreviousBriefArray();
    anytimeMissionScript[0] = '\0';
}

void CGenericGameStorage::DoGameSpecificStuffAfterSucessLoad() {
    SkipBriefsClear = true;
    TextLoad(TheText, 0);
    SkipBriefsClear = false;
    CollisionSortOutAfterLoad();
    // Camera-attached position pointer at TheCamera+0x18, else the
    // vector at TheCamera+8 (TERAMATI offsets, names INFERENSI).
    void* camPtr = *reinterpret_cast<void**>(TheCamera + 0x18);
    StreamingLoadSceneCollision(camPtr ? static_cast<char*>(camPtr) + 0x30
                                       : TheCamera + 8);
    camPtr = *reinterpret_cast<void**>(TheCamera + 0x18);
    StreamingLoadScene(camPtr ? static_cast<char*>(camPtr) + 0x30
                              : TheCamera + 8);
    StreamingLoadAllRequestedModels(false);
    GameTidyUpMemory(true, false);
    JustLoadedDontFadeInYet = true;
    StillToFadeOut = true;
    CameraFade(TheCamera, 0.0f, 0);
    if (IsMissionSave)
        WorldProcess();
    ScriptsProcess();
    TagManagerUpdateNumTagged();
    ClothesRebuildPlayer(*reinterpret_cast<void**>(Players), false);
    PopCycleUpdate();
    StreamingRemoveInappropriatePedModels();
    GangWarsClearSpecificZones();
    bTrainingMission = false;
    ZonesFillWithGangColours(bGangWarsActive != 1);
}

void CGenericGameStorage::DoGameSpecificStuffBeforeSave() {
    RopesShutdown();
    PickupsRemovePickupObjects();
    // Players[0] byte at +0x18B widened to float into the ped at
    // +0x6AC (TERAMATI offsets, field names INFERENSI).
    uint8 value = static_cast<uint8>(Players[0x18B]);
    *reinterpret_cast<float*>(*reinterpret_cast<char**>(Players) + 0x6AC) =
        static_cast<float>(value);
    GangWarsEndGangWar(false);
    StatsIncrementStat(136, 1.0f);
    GameLogicPassTime(360);
    *reinterpret_cast<int16*>(static_cast<char*>(PlayerInfoPtr()) + 0x180) = 0;
    PlayerPedResetSprintEnergy(FindPlayerPed(-1));
    PlayerPedSetWantedLevel(FindPlayerPed(-1), 0);
    GameTidyUpMemory(true, false);
}

void CGenericGameStorage::InitNewSettingsAfterLoad() {}

bool CGenericGameStorage::RestoreForStartLoad() {
    return false;
}
