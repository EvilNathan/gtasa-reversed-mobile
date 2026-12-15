#pragma once

#include "../../core/Types.h"

// CText — Text/text.cpp in the original (DWARF text.h:119,
// byte_size 0xAB0, no vtable). All 12 ledger CText symbols
// (10 unique addresses; C1/C2 and D1/D2 are aliases)
// reimplemented in Text.cpp from the arm64 disassembly of the
// locked target build (SHA-256 12527bfd...). Status: reversed,
// NOT yet verified on device (verified only after Farhan's
// real-device A/B test).
//
// Layout/signatures are DWARF (TERAMATI) unless marked
// INFERENSI / BELUM TERBUKTI. Bool8/bool8 in DWARF is uint8
// here (same ABI/mangling); GxtChar is uint16 in DWARF
// (mangles as 't', spelled uint16 to avoid a second GxtChar
// alias next to HUD/Font.h, same as HUD/Messages.h).
// u_native file handles are unsigned long long (see
// Core/FileMgr.h).
//
// DWARF also declares ChunkLoad, IsBasicTextLoaded,
// GetLoadedCDErrorText, ReloadMissionText and IsJapanese
// (text.h:137-153), but none has a symbol in the locked
// build/ledger (inlined or dead), so they are not declared
// here. The CKeyArray/CData/CMissionTextOffsets methods
// (Load/Unload/Search/...) belong to their own ledger
// classes and are likewise not declared/defined here; CText
// inlines their bodies in the original (TERAMATI), and so
// does Text.cpp.
//
// NOTE (integration/dedupe, coordinator): several TUs carry
// local minimal `class CText` declarations (Cheat.cpp,
// GangWars.cpp, GameLogic.cpp, PlayerInfo.cpp,
// AERadioTrackManager.cpp, TheScripts.cpp, MenuSystem.cpp,
// HIDKeyboard.cpp, HUD/AdjustableHUD.h) and many reach
// TheText/Get/Load through asm-labelled aliases; including
// this header in those TUs is a redefinition until the
// coordinator dedupes them. TheText/GxtErrorString storage
// is defined in Text.cpp.

// DWARF chunk.h:35, size 0x08 (TERAMATI).
struct ChunkHeader {
    char Type[4]; // 0x00, not NUL-terminated
    uint32 Size;  // 0x04
};
VALIDATE_SIZE(ChunkHeader, 0x8);
VALIDATE_OFFSET(ChunkHeader, Size, 0x4);

// DWARF text.h:52, size 0x10 (TERAMATI).
class CKeyEntry {
public:
    uint16* pData;     // 0x00 (GxtChar*)
    uint32 TextHashKey; // 0x08
};
VALIDATE_SIZE(CKeyEntry, 0x10);
VALIDATE_OFFSET(CKeyEntry, TextHashKey, 0x8);

// DWARF text.h:65, size 0x10 (TERAMATI).
class CKeyArray {
public:
    CKeyEntry* pBuffer; // 0x00
    uint32 Count;       // 0x08
};
VALIDATE_SIZE(CKeyArray, 0x10);
VALIDATE_OFFSET(CKeyArray, Count, 0x8);

// DWARF text.h:91, size 0x10 (TERAMATI).
class CData {
public:
    uint16* pBuffer; // 0x00 (GxtChar*)
    int32 Count;     // 0x08
};
VALIDATE_SIZE(CData, 0x10);
VALIDATE_OFFSET(CData, Count, 0x8);

// DWARF text.h:103, size 0x0C (TERAMATI).
struct MissionTextOffset {
    char KeyStem[8]; // 0x00
    uint32 Offset;   // 0x08
};
VALIDATE_SIZE(MissionTextOffset, 0xC);
VALIDATE_OFFSET(MissionTextOffset, Offset, 0x8);

// DWARF text.h:109, size 0x964 (TERAMATI).
class CMissionTextOffsets {
public:
    MissionTextOffset OffsetEntries[200]; // 0x000
    uint16 NumberOfEntries;               // 0x960
};
VALIDATE_SIZE(CMissionTextOffsets, 0x964);
VALIDATE_OFFSET(CMissionTextOffsets, NumberOfEntries, 0x960);

class CText {
public:
    CKeyArray KeyArray;                    // 0x000
    CData Data;                            // 0x010
    CKeyArray MissionTextKeyArray;         // 0x020
    CData MissionTextData;                 // 0x030
    char LanguageCode;                     // 0x040 (Char)
    uint8 bUsesMultipleTextChunks;         // 0x041 (Bool8)
    uint8 bTextIsLoaded;                   // 0x042 (Bool8)
    uint8 bMissionTextIsLoaded;            // 0x043 (Bool8)
    char LoadedMissionTextName[8];         // 0x044
    char LoadedCDErrorText[255];           // 0x04C
    CMissionTextOffsets MissionTextOffsets; // 0x14C

    CText();  // 0x66E434 (C1/C2)
    ~CText(); // 0x66E484 (D1/D2)

    uint16 GetUpperCase(uint16 c); // 0x66D364 (GxtChar)
    uint8 ReadChunkHeader(ChunkHeader* header,
                          unsigned long long file,
                          uint32* offset,
                          uint8 flag); // 0x66D5B8 (bool8)
    void Load(uint8 flag);             // 0x66D5F4 (bool8)
    void Unload(uint8 flag);           // 0x66DB10 (bool8)
    uint16* Get(const char* key);      // 0x66DB9C (GxtChar*)
    void LoadMissionPackText();        // 0x66DD1C
    void GetNameOfLoadedMissionText(char* name); // 0x66DFD4
    void LoadMissionText(char* name);            // 0x66DFE4
};
VALIDATE_SIZE(CText, 0xAB0);
VALIDATE_OFFSET(CText, KeyArray, 0x000);
VALIDATE_OFFSET(CText, Data, 0x010);
VALIDATE_OFFSET(CText, MissionTextKeyArray, 0x020);
VALIDATE_OFFSET(CText, MissionTextData, 0x030);
VALIDATE_OFFSET(CText, LanguageCode, 0x040);
VALIDATE_OFFSET(CText, bUsesMultipleTextChunks, 0x041);
VALIDATE_OFFSET(CText, bTextIsLoaded, 0x042);
VALIDATE_OFFSET(CText, bMissionTextIsLoaded, 0x043);
VALIDATE_OFFSET(CText, LoadedMissionTextName, 0x044);
VALIDATE_OFFSET(CText, LoadedCDErrorText, 0x04C);
VALIDATE_OFFSET(CText, MissionTextOffsets, 0x14C);

extern CText TheText;              // 0xCA0888, size 0xAB0
extern uint16 GxtErrorString[25];  // 0xCA1BD0, size 0x32
