#pragma once

#include "../../core/Types.h"

// CGenericGameStorage — SaveLoad/GenericGameStorage.h:81 in the
// original (DWARF byte_size 1, all-static), GenericGameStorage.cpp +
// GenericGameStorage_overlap.cpp. All 23 ledger symbols reimplemented
// in GenericGameStorage.cpp from the arm64 disassembly at
// 0x5743A4..0x575B48 and 0x5D40C0..0x5D42D0 (locked SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
//
// NOTE (integration): several .cpp files (GangWars, Shopping,
// GameLogic, PlayerInfo, Vehicle, AudioEngine, AERadioTrackManager,
// TheScripts, Radar, Automobile.h) still carry placeholder
// `class CGenericGameStorage { ... }` declarations; including this
// header next to those is a redefinition until the coordinator
// removes the placeholders. Likewise eLevelName is only
// forward-declared here (Zones.h defines it; World.h forwards it).

using GxtChar = uint16; // DWARF typedef

enum eLevelName : int32; // values in Zones.h (DWARF Game.h:12)

// DWARF Endianness.h:230, byte_size 0x10 (TERAMATI).
struct EndianBuffer {
    uint8* data; // 0x00
    std::size_t size; // 0x08
};

VALIDATE_SIZE(EndianBuffer, 0x10);
VALIDATE_OFFSET(EndianBuffer, data, 0x0);
VALIDATE_OFFSET(EndianBuffer, size, 0x8);

class CGenericGameStorage {
public:
    // DWARF GenericGameStorage.h:87 (TERAMATI).
    enum eBlocks {
        BLOCK_SIMPLE_VARIABLES = 0,
        BLOCK_SCRIPTS = 1,
        BLOCK_POOLS = 2,
        BLOCK_GARAGES = 3,
        BLOCK_GAMELOGIC = 4,
        BLOCK_PATHS = 5,
        BLOCK_PICKUPS = 6,
        BLOCK_PHONEINFO = 7,
        BLOCK_RESTART = 8,
        BLOCK_RADAR = 9,
        BLOCK_ZONES = 10,
        BLOCK_GANGS = 11,
        BLOCK_CARGENERATORS = 12,
        BLOCK_PEDGENERATORS = 13,
        BLOCK_AUDIOSCRIPTOBJECT = 14,
        BLOCK_PLAYERINFO = 15,
        BLOCK_STATS = 16,
        BLOCK_SETPIECES = 17,
        BLOCK_STREAMING = 18,
        BLOCK_PEDTYPE = 19,
        BLOCK_TAGS = 20,
        BLOCK_IPLS = 21,
        BLOCK_SHOPPING = 22,
        BLOCK_GANGWARS = 23,
        BLOCK_STUNTJUMPS = 24,
        BLOCK_ENTRYEXIT = 25,
        BLOCK_RADIO = 26,
        BLOCK_USER_3DMARKERS = 27,
        BLOCK_POSTEFFECTS = 28,
        BLOCK_NUMBLOCKS = 29,
    };

    // DWARF GenericGameStorage.h:121 (TERAMATI). NOTE: ReportError's
    // format strings do not line up with these names (see .cpp).
    enum eSaveLoadError {
        SLERROR_SAVE = 0,
        SLERROR_LOAD = 1,
        SLERROR_SYNC = 2,
    };

    static int32 m_currentSlotVersionNumber; // 0xC99278
    static uint32 ms_CheckSum;               // 0xC9927C
    static char ms_LoadFileName[260];        // 0xC9A6F4
    static char ms_LoadFileNameWithPath[260]; // 0xC9A7F8
    static char ms_ValidSaveName[260];       // 0xC99280
    static char ms_SaveFileNameJustSaved[260]; // 0xC99384
    static char ms_BlockTagName[6];          // 0x88CAFC, init "BLOCK"
    static int32 ms_Slots[9];                // 0xC99488
    static GxtChar ms_SlotFileName[9][260];  // 0xC994AC
    static GxtChar ms_SlotSaveDate[9][70];   // 0xC9A900
    static eLevelName ms_LevelToLoad;        // 0xC9A8FC
    static EndianBuffer ms_WorkBuffer;       // 0xC9ADF8
    static uint8* _ms_WorkBuffer;            // 0xC9ADF0
    static uint32 ms_WorkBufferPos;          // 0xC9AE08
    static uint32 ms_WorkBufferSize;         // 0x88CB04, init 65000
    static unsigned long long ms_FileHandle; // 0xC9AE10 (u_native)
    static uint32 ms_FilePos;                // 0xC9AE18
    static uint32 ms_FileSize;               // 0xC9AE1C
    static bool ms_bFailed;                  // 0xC9AE20
    static bool ms_bLoading;                 // 0xC9AE21

    static bool GenericSave(int32 slot);        // 0x5743A4
    static bool GenericLoad(bool& out);         // 0x574A40
    static bool CheckDataNotCorrupt(int32 slot, char* name); // 0x575874
    static GxtChar* GetNameOfSavedGame(int32 slot);          // 0x575B34
    static bool CheckSlotDataValid(int32 slot, bool deleteRwObjects); // 0x5757D4
    static bool RestoreForStartLoad();          // 0x5D42D0
    static void InitNewSettingsAfterLoad();     // 0x5D42CC
    static void DoGameSpecificStuffBeforeSave();      // 0x5D4238
    static void DoGameSpecificStuffAfterSucessLoad(); // 0x5D4124
    static void DoAnytimeSavingStuffAfterSucessLoad(); // 0x5D40CC
    static void MakeValidSaveName(int32 slot);  // 0x575A20
    static void InitRadioStationPositionList(); // 0x5D40C0
    static uint32 GetSavedRadioStationPosition(int32 station); // 0x5D40C4
    static uint32 GetCurrentVersionNumber();    // 0x575B48
    static uint32 GetSavedVersionNumber(uint32 key); // 0x575350

    // Declared in DWARF but with no out-of-line symbol in the locked
    // build (inline in the original header, INFERENSI); declared
    // only here so the 23 ledger symbols stay exact. Definitions
    // BELUM TERBUKTI.
    static int32 GetSlot(int32 slot);
    static char* GetValidSaveName();
    static GxtChar* GetSlotSaveDate(int32 slot);
    static int32 GetCurrentSlotVersionNumber();
    static bool FileIsLoading();
    static float GetPercentageOfFileLoaded();
    static int32* GetSlotPC(int32 slot);
    static GxtChar* GetSlotFileNamePC(int32 slot);
    static GxtChar* GetSlotSaveDatePC(int32 slot);
    static void SetStorageFailed(bool failed);
    static bool GetStorageFailed();

    static bool OpenFileForReading(char* name, uint32 slot); // 0x574EFC
    static bool OpenFileForWriting();           // 0x5747BC
    static bool CloseFile();                    // 0x574854
    static bool SaveWorkBuffer(bool appendCheckSum); // 0x5748A8
    static bool LoadWorkBuffer();               // 0x575690
    static void ReportError(eBlocks block, eSaveLoadError error); // 0x575070
    static bool _SaveDataToWorkBuffer(void* data, int32 size);    // 0x575490
    static bool _LoadDataFromWorkBuffer(void* data, int32 size);  // 0x575588
};

VALIDATE_SIZE(CGenericGameStorage, 0x1);
