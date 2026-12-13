#pragma once

#include "../../core/Types.h"

// CGame — Core/Game.cpp + Core/Init_overlay.cpp in the original
// (DWARF Game.h:56, byte_size 1, all-static). All 22 ledger symbols
// reimplemented in Game.cpp from the arm64 disassembly at
// 0x4D592C..0x4D6CE4 and 0x55B668..0x55F898 of the locked target
// build (SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// NOTE (integration/dedupe, coordinator): placeholder
// `class CGame { static int32 currArea; }` declarations live in
// Physical.h and GangWars.cpp; many TUs reach currArea /
// bMissionPackGame / m_pWorkingMatrix1/2 through asm-labelled
// aliases (Cam.cpp, Streaming.cpp, WaterLevel.cpp, Renderer.cpp,
// Wanted.cpp, GameLogic.cpp, PlayerInfo.cpp, Zones.cpp,
// ColStore.cpp, IplStore.cpp, Shadows.cpp, PlantMgr.cpp, Ped.cpp,
// PlayerPed.cpp, PopCycle.cpp, AERadioTrackManager.cpp,
// MenuManager.cpp, Hud.cpp, EntryExitManager.cpp; Cam.cpp and
// Shadows.cpp type currArea as uint8, DWARF says eVisibleArea).
// Zones.h and Collision.h define their own eLevelName, World.h
// forward-declares it; GenericGameStorage.h forward-declares it
// too. WaterLevel.cpp, GenericGameStorage.cpp, CutsceneMgr.cpp
// and MenuManager.cpp alias CanSeeWaterFromCurrArea /
// TidyUpMemory / DrasticTidyUpMemory. This header supersedes all
// of them; including it next to those will need dedupe.

// DWARF Game.h:12 (TERAMATI values).
enum eLevelName : int32 {
    LEVEL_GENERIC = 0,
    LEVEL_LOSANGELES = 1,
    LEVEL_SANFRANCISCO = 2,
    LEVEL_LASVEGAS = 3,
    MAX_LEVELS = 4,
};

// DWARF Game.h:26 (TERAMATI values, first 18; the rest of the
// enumerator list was not needed here and is BELUM TERBUKTI).
enum eVisibleArea : int32 {
    AREA_MAIN_MAP = 0,
    AREA_HOTEL = 1,
    AREA_MANSION = 2,
    AREA_BANK = 3,
    AREA_MALL = 4,
    AREA_STRIP_CLUB = 5,
    AREA_LAWYERS = 6,
    AREA_COFFEE_SHOP = 7,
    AREA_CONCERT_HALL = 8,
    AREA_STUDIO = 9,
    AREA_RIFLE_RANGE = 10,
    AREA_BIKER_BAR = 11,
    AREA_POLICE_STATION = 12,
    AREA_EVERYWHERE = 13,
    AREA_DIRT = 14,
    AREA_BLOOD = 15,
    AREA_OVALRING = 16,
    AREA_MALIBU_CLUB = 17,
};

struct RwMatrixTag;

class CGame {
public:
    static uint8 bMissionPackGame;          // 0xBC2410
    static eLevelName currLevel;            // 0xBC2414
    static eVisibleArea currArea;           // 0xBC2418
    static char aDatFile[32];               // 0xBC241C
    static RwMatrixTag* m_pWorkingMatrix1;  // 0xBC2458
    static RwMatrixTag* m_pWorkingMatrix2;  // 0xBC2460

    static bool InitialiseOnceBeforeRW();   // 0x4D592C
    static bool InitialiseRenderWare();     // 0x55B668
    static bool InitialiseEssentialsAfterRW();  // 0x55C2C4
    static bool InitialiseCoreDataAfterRW();    // 0x55C318
    static void ShutdownRenderWare();       // 0x4D595C
    static void FinalShutdown();            // 0x4D5A38
    static bool Initialise(const char* datFile);  // 0x4D5A70
    static bool Init1(const char* datFile);       // 0x55E394
    // datFile argument is never read in Init2/Init3 (TERAMATI).
    static bool Init2(const char* datFile);       // 0x55F544
    static bool Init3(const char* datFile);       // 0x55F7F4
    static void ReloadIPLs();               // 0x4D5EF0, bare ret
    static bool Shutdown();                 // 0x4D5B00
    static void Process();                  // 0x4D62D4
    static void ShutDownForRestart();       // 0x4D5EF4
    static void InitialiseWhenRestarting(); // 0x4D6108
    static void ReInitGameObjectVariables();  // 0x4D5CF0
    // Declared in DWARF Game.h:93 but no symbol in the target
    // (inlined everywhere, TERAMATI symtab); body is BELUM
    // TERBUKTI, so declared only, not defined.
    static void GameResetSpecialStuff();
    static void GenerateTempPedAtStartOfNetworkGame();  // 0x4D6738, bare ret
    static void ProcessTidyUpMemory();      // 0x4D6B40
    // Both bool arguments are never read (TERAMATI).
    static void TidyUpMemory(bool, bool);   // 0x4D601C
    // Bool argument is never read (TERAMATI).
    static void DrasticTidyUpMemory(bool);  // 0x4D6AF4
    static bool CanSeeOutSideFromCurrArea();  // 0x4D6CA8
    static bool CanSeeWaterFromCurrArea();    // 0x4D6CC0
};
VALIDATE_SIZE(CGame, 0x1);
