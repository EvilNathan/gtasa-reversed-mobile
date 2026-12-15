// CText — see Text.h. Reimplemented from the arm64
// disassembly (0x66D364-0x66E4F0) of the locked libGTASA.so.
// Status: reversed, NOT device-verified.
//
// Quirks retained (TERAMATI):
// - The ctor does NOT clear bTextIsLoaded (0x42),
//   LoadedCDErrorText or MissionTextOffsets.OffsetEntries;
//   only LanguageCode='e', bUsesMultipleTextChunks=0,
//   bMissionTextIsLoaded + LoadedMissionTextName,
//   NumberOfEntries, the four buffer/count pairs and the
//   global GxtErrorString are zeroed.
// - Load never sets LanguageCode from the loaded language;
//   GetUpperCase keys off whatever LanguageCode already is.
// - Load/LoadMissionText pick the .GXT filename by
//   FrontEndMenuManager.m_PrefsLanguage 0..6; any other
//   value (incl. LANGUAGE_KOREAN=7) leaves the stack
//   filename buffer uninitialised and OpenFile is called
//   on it anyway. Load also never checks OpenFile failure.
// - Chunk loops: a Size==0 chunk is re-read forever; an
//   unknown chunk is skipped byte-by-byte while
//   Size > (uint16)skipped (so Size > 0xFFFF never ends);
//   duplicate TKEY/TDAT chunks overwrite (and leak) the
//   previous buffer. TABL sets bUsesMultipleTextChunks and
//   NumberOfEntries=(uint16)(Size/12); the original then
//   runs a store-free dead loop over the entry count
//   (0x66D7F4-0x66D844) that is not reproduced here —
//   BELUM TERBUKTI what it was for; it only matters as a
//   hang for Size/12 > 0xFFFF.
// - TDAT allocates Size&~1 bytes but Read_old reads Size
//   bytes (1-byte overrun on odd Size); Data.Count=Size/2.
//   TKEY entry pData values are byte offsets into the TDAT
//   buffer, fixed up by adding Data.pBuffer at the end.
// - Load reads the 2+2 version bytes via OS_FileRead and
//   ignores the results; LoadMissionPackText checks them
//   (non-zero = fail) and also checks every skipped byte
//   (ReadBytes != 1 = fail), but never closes the file on
//   success or failure. LoadMissionText returns at once
//   when CGame::bMissionPackGame is set, without clearing
//   anything; when the name is not in MissionTextOffsets
//   it returns after clearing the mission text.
// - Load fills LoadedCDErrorText from TheText.Get("CDERROR")
//   — the global, not `this` — converted through the
//   GxtCharToAscii static aStr[256] (inlined in the
//   original, mapping below) and strcpy'd into the
//   255-byte field (a 255-char string overruns by the NUL).
// - Get: a key starting with '\0' or ' ' returns the
//   zeroed GxtErrorString; binary search bounds are int16,
//   so Count > 32767 truncates. Mission text is searched
//   only when (bMissionPackGame || bUsesMultipleTextChunks)
//   && bMissionTextIsLoaded, with the hash recomputed.
// - ReadChunkHeader always returns 1, ignores its flag
//   argument and the ReadBytes result, and advances
//   *offset by 8. Unload(flag != 0) keeps the mission text.

#include "Text.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../HUD/MenuManager.h"
#include "../HUD/Messages.h"
#include "FileMgr.h"
#include "Game.h"
#include "KeyGen.h"
#include "Timer.h"

namespace ext { // external symbols, original mangled names
// Platform layer (unmapped in the ledger), 0x31C190.
int32 OS_FileRead(void* file, void* data, int32 size)
    asm("_Z11OS_FileReadPvS_i");
// GxtCharToAscii's static conversion buffer, 0xCA1C02.
extern char aStr[256] asm("_ZZ14GxtCharToAsciiPthE4aStr");
// 0xC9B30E, char[8]; cleared by LoadMissionText.
extern char anytimeMissionScript[8] asm("anytimeMissionScript");
} // namespace ext

CText TheText;
uint16 GxtErrorString[25];

namespace {

#define ALWAYS_INLINE __attribute__((always_inline)) inline

ALWAYS_INLINE void DeleteKeys(CKeyArray& keys) {
    if (keys.pBuffer) {
        delete[] keys.pBuffer;
        keys.pBuffer = nullptr;
    }
    keys.Count = 0;
}

ALWAYS_INLINE void DeleteData(CData& data) {
    if (data.pBuffer) {
        delete[] data.pBuffer;
        data.pBuffer = nullptr;
    }
    data.Count = 0;
}

// Mission buffers + loaded flag/name, as inlined in
// Unload(0) / LoadMissionPackText / LoadMissionText.
ALWAYS_INLINE void ClearMissionText(CText& text) {
    DeleteKeys(text.MissionTextKeyArray);
    DeleteData(text.MissionTextData);
    text.bMissionTextIsLoaded = 0;
    std::memset(text.LoadedMissionTextName, 0,
                sizeof(text.LoadedMissionTextName));
}

// .GXT filename by FrontEndMenuManager.m_PrefsLanguage;
// other values leave `filename` untouched (quirk above).
ALWAYS_INLINE void LanguageFilename(char* filename) {
    switch (FrontEndMenuManager.m_PrefsLanguage) {
    case 0: std::strcpy(filename, "AMERICAN.GXT"); break;
    case 1: std::strcpy(filename, "FRENCH.GXT"); break;
    case 2: std::strcpy(filename, "GERMAN.GXT"); break;
    case 3: std::strcpy(filename, "ITALIAN.GXT"); break;
    case 4: std::strcpy(filename, "SPANISH.GXT"); break;
    case 5: std::strcpy(filename, "RUSSIAN.GXT"); break;
    case 6: std::strcpy(filename, "JAPANESE.GXT"); break;
    default: break;
    }
}

// TKEY/TDAT chunk loop shared by Load (allowTabl),
// LoadMissionPackText (checkSkip) and LoadMissionText.
// Returns false only on a checked skip-read failure.
ALWAYS_INLINE bool LoadChunks(CText& text, CKeyArray& keys,
                              CData& data,
                              unsigned long long file,
                              bool allowTabl, bool checkSkip) {
    bool needData = true;
    bool haveKeys = false;
    for (;;) {
        ChunkHeader header;
        CFileMgr::ReadBytes(file, reinterpret_cast<char*>(&header),
                            8);
        if (header.Size == 0)
            continue;
        if (allowTabl &&
            std::strncmp(header.Type, "TABL", 4) == 0) {
            uint32 entries = header.Size / 12;
            CFileMgr::Read_old(
                file,
                reinterpret_cast<char*>(&text.MissionTextOffsets),
                static_cast<int32>(entries * 12));
            text.MissionTextOffsets.NumberOfEntries =
                static_cast<uint16>(entries);
            text.bUsesMultipleTextChunks = 1;
            continue;
        }
        if (std::strncmp(header.Type, "TKEY", 4) == 0) {
            keys.Count = header.Size >> 3;
            keys.pBuffer = new CKeyEntry[keys.Count];
            uint32* tmp = static_cast<uint32*>(
                std::malloc(header.Size));
            CFileMgr::Read_old(file, reinterpret_cast<char*>(tmp),
                               static_cast<int32>(header.Size));
            for (uint32 i = 0; i < keys.Count; i++) {
                keys.pBuffer[i].pData =
                    reinterpret_cast<uint16*>(
                        static_cast<std::uintptr_t>(tmp[2 * i]));
                keys.pBuffer[i].TextHashKey = tmp[2 * i + 1];
            }
            std::free(tmp);
            if (needData) {
                haveKeys = true;
                continue;
            }
            return true;
        }
        if (std::strncmp(header.Type, "TDAT", 4) == 0) {
            data.Count = static_cast<int32>(header.Size >> 1);
            data.pBuffer = new uint16[data.Count];
            CFileMgr::Read_old(
                file, reinterpret_cast<char*>(data.pBuffer),
                static_cast<int32>(header.Size));
            needData = false;
            if (!haveKeys) {
                needData = true;
                haveKeys = false;
                continue;
            }
            return true;
        }
        uint32 skipped = 0;
        char byte;
        do {
            int32 read = CFileMgr::ReadBytes(file, &byte, 1);
            if (checkSkip && read != 1)
                return false;
            skipped++;
        } while (header.Size > static_cast<uint16>(skipped));
    }
}

ALWAYS_INLINE void FixupKeys(CKeyArray& keys, CData& data) {
    for (uint32 i = 0; i < keys.Count; i++)
        keys.pBuffer[i].pData = reinterpret_cast<uint16*>(
            reinterpret_cast<std::uintptr_t>(keys.pBuffer[i].pData) +
            reinterpret_cast<std::uintptr_t>(data.pBuffer));
}

// Inlined CKeyArray::BinarySearch (int16 bounds, TERAMATI).
ALWAYS_INLINE uint16* SearchKeys(CKeyArray& keys, uint32 hash) {
    int16 lo = 0;
    int16 hi = static_cast<int16>(keys.Count - 1);
    if (hi < 0)
        return nullptr;
    while (lo <= hi) {
        int16 mid = static_cast<int16>((lo + hi) / 2);
        CKeyEntry& entry = keys.pBuffer[static_cast<uint16>(mid)];
        if (entry.TextHashKey == hash)
            return entry.pData;
        if (entry.TextHashKey < hash)
            lo = static_cast<int16>(mid + 1);
        else
            hi = static_cast<int16>(mid - 1);
    }
    return nullptr;
}

ALWAYS_INLINE uint16* ErrorString() {
    std::memset(GxtErrorString, 0, sizeof(GxtErrorString));
    return GxtErrorString;
}

#undef ALWAYS_INLINE
} // namespace

// 0x66E434
CText::CText() {
    KeyArray.pBuffer = nullptr;
    KeyArray.Count = 0;
    Data.pBuffer = nullptr;
    Data.Count = 0;
    MissionTextKeyArray.pBuffer = nullptr;
    MissionTextKeyArray.Count = 0;
    MissionTextData.pBuffer = nullptr;
    MissionTextData.Count = 0;
    MissionTextOffsets.NumberOfEntries = 0;
    bMissionTextIsLoaded = 0;
    std::memset(LoadedMissionTextName, 0,
                sizeof(LoadedMissionTextName));
    LanguageCode = 'e';
    bUsesMultipleTextChunks = 0;
    // bTextIsLoaded / LoadedCDErrorText deliberately untouched.
    std::memset(GxtErrorString, 0, sizeof(GxtErrorString));
}

// 0x66E484 — member dtors inlined, reverse order.
CText::~CText() {
    DeleteData(MissionTextData);
    DeleteKeys(MissionTextKeyArray);
    DeleteData(Data);
    DeleteKeys(KeyArray);
}

// 0x66D364
uint16 CText::GetUpperCase(uint16 c) {
    bool lower = c >= 'a' && c <= 'z';
    switch (LanguageCode) {
    case 'e':
        return lower ? static_cast<uint16>(c - 0x20) : c;
    case 'f':
        if (lower)
            return static_cast<uint16>(c - 0x20);
        if (c < 0x80 || c > 0xFF)
            return c;
        if (c >= 0x97 && c <= 0x9A)
            return 'A';
        if (c == 0x9B)
            return 0x84;
        if (c == 0x9C)
            return 0x85;
        if (c >= 0x9D && c <= 0xA0)
            return 'E';
        if (c >= 0xA1 && c <= 0xA4)
            return 'I';
        if (c >= 0xA5 && c <= 0xA8)
            return 'O';
        if (c >= 0xA9 && c <= 0xAC)
            return 'U';
        if (c == 0xAE)
            return 0xAD;
        return c;
    case 'g':
    case 'i':
    case 's':
        if (lower)
            return static_cast<uint16>(c - 0x20);
        if (c < 0x80 || c > 0xFF)
            return c;
        if (c >= 0x97 && c <= 0xAC)
            return static_cast<uint16>(c - 0x17);
        if (c == 0xAE)
            return 0xAD;
        return c;
    default:
        return c;
    }
}

// 0x66D5B8
uint8 CText::ReadChunkHeader(ChunkHeader* header,
                             unsigned long long file,
                             uint32* offset, uint8) {
    CFileMgr::ReadBytes(file, reinterpret_cast<char*>(header), 8);
    *offset += 8;
    return 1;
}

// 0x66DB10
void CText::Unload(uint8 flag) {
    CMessages::ClearAllMessagesDisplayedByGame(0);
    DeleteKeys(KeyArray);
    DeleteData(Data);
    bTextIsLoaded = 0;
    if (!flag)
        ClearMissionText(*this);
}

// 0x66DB9C
uint16* CText::Get(const char* key) {
    if ((key[0] | 0x20) == 0x20)
        return ErrorString();
    if (uint16* found = SearchKeys(
            KeyArray, CKeyGen::GetUppercaseKey(key)))
        return found;
    bool searchMission =
        (CGame::bMissionPackGame || bUsesMultipleTextChunks) &&
        bMissionTextIsLoaded;
    if (!searchMission)
        return ErrorString();
    if (uint16* found = SearchKeys(
            MissionTextKeyArray,
            CKeyGen::GetUppercaseKey(key)))
        return found;
    return ErrorString();
}

// 0x66DFD4
void CText::GetNameOfLoadedMissionText(char* name) {
    std::strcpy(name, LoadedMissionTextName);
}

// 0x66D5F4
void CText::Load(uint8 flag) {
    bUsesMultipleTextChunks = 0;
    Unload(flag);
    CFileMgr::SetDir("TEXT");
    char filename[16];
    LanguageFilename(filename);
    unsigned long long file = CFileMgr::OpenFile(filename, "rb");
    char version[2];
    ext::OS_FileRead(reinterpret_cast<void*>(file), version, 2);
    ext::OS_FileRead(reinterpret_cast<void*>(file), version, 2);
    LoadChunks(*this, KeyArray, Data, file, true, false);
    FixupKeys(KeyArray, Data);
    CFileMgr::CloseFile(file);

    // Inlined GxtCharToAscii(TheText.Get("CDERROR"), ?).
    uint16* cdError = TheText.Get("CDERROR");
    if (!cdError) {
        ext::aStr[0] = '\0';
    } else {
        for (int32 i = 0;; i++) {
            uint16 c = cdError[i];
            if (!c) {
                ext::aStr[i] = '\0';
                break;
            }
            uint32 mapped;
            if (c < 0x80)
                mapped = c;
            else if (c <= 0x83)
                mapped = c + 0x40;
            else if (c <= 0x8D)
                mapped = c + 0x42;
            else if (c <= 0x91)
                mapped = c + 0x44;
            else if (c <= 0x95)
                mapped = c + 0x47;
            else if (c <= 0x9A)
                mapped = c + 0x49;
            else if (c <= 0xA4)
                mapped = c + 0x4B;
            else if (c <= 0xA8)
                mapped = c + 0x4D;
            else if (c <= 0xCC)
                mapped = c + 0x50;
            else if (c <= 0xD0)
                mapped = 0x00BFF1D1u >> ((c - 0xCD) * 8);
            else
                mapped = '#';
            ext::aStr[i] = static_cast<char>(mapped);
            if (i == 254) {
                ext::aStr[255] = '\0';
                break;
            }
        }
    }
    std::strcpy(LoadedCDErrorText, ext::aStr);
    CFileMgr::SetDir("");
    bTextIsLoaded = 1;

    if (!flag && CGame::bMissionPackGame &&
        !bMissionTextIsLoaded) {
        for (;;) {
            if (FrontEndMenuManager.CheckMissionPackValidMenu()) {
                CTimer::Suspend();
                LoadMissionPackText();
                CFileMgr::SetDir("");
                CTimer::Resume();
            }
            if (bMissionTextIsLoaded)
                break;
            if (!CGame::bMissionPackGame)
                break;
        }
    }
}

// 0x66DD1C
void CText::LoadMissionPackText() {
    CMessages::ClearAllMessagesDisplayedByGame(1);
    CFileMgr::SetDir("");
    ClearMissionText(*this);
    CFileMgr::SetDirMyDocuments();
    char filename[52];
    std::sprintf(filename, "MPACK//MPACK%d//TEXT.GXT",
                 CGame::bMissionPackGame);
    unsigned long long file = CFileMgr::OpenFile(filename, "rb");
    if (!file) {
        bMissionTextIsLoaded = 0;
        return;
    }
    char version[2];
    if (ext::OS_FileRead(reinterpret_cast<void*>(file), version,
                         2) != 0 ||
        ext::OS_FileRead(reinterpret_cast<void*>(file), version,
                         2) != 0) {
        bMissionTextIsLoaded = 0;
        return;
    }
    if (!LoadChunks(*this, MissionTextKeyArray, MissionTextData,
                    file, false, true)) {
        bMissionTextIsLoaded = 0;
        return;
    }
    FixupKeys(MissionTextKeyArray, MissionTextData);
    std::strcpy(LoadedMissionTextName, "MPNAME");
    bMissionTextIsLoaded = 1;
    // File deliberately not closed (TERAMATI).
}

// 0x66DFE4
void CText::LoadMissionText(char* name) {
    if (CGame::bMissionPackGame)
        return;
    CMessages::ClearAllMessagesDisplayedByGame(1);
    ClearMissionText(*this);

    std::size_t nameLength = std::strlen(name);
    int32 index = -1;
    for (int32 i = 0; i < MissionTextOffsets.NumberOfEntries;
         i++) {
        MissionTextOffset& entry =
            MissionTextOffsets
                .OffsetEntries[static_cast<uint16>(i)];
        if (((std::strlen(entry.KeyStem) ^ nameLength) &
             0xFFFF) == 0 &&
            std::strncmp(entry.KeyStem, name,
                         nameLength & 0xFFFF) == 0) {
            index = i;
            break;
        }
    }
    if (index < 0)
        return;

    CFileMgr::SetDir("TEXT");
    char filename[16];
    LanguageFilename(filename);
    CTimer::Suspend();
    uint32 offset =
        MissionTextOffsets.OffsetEntries[index].Offset;
    unsigned long long file = CFileMgr::OpenFile(filename, "rb");
    CFileMgr::Seek(file, static_cast<int32>(offset), 0);
    char byte;
    for (int32 i = 0; i < 8; i++)
        CFileMgr::ReadBytes(file, &byte, 1);
    LoadChunks(*this, MissionTextKeyArray, MissionTextData, file,
               false, false);
    FixupKeys(MissionTextKeyArray, MissionTextData);
    CFileMgr::CloseFile(file);
    CTimer::Resume();
    CFileMgr::SetDir("");
    std::strcpy(LoadedMissionTextName, name);
    ext::anytimeMissionScript[0] = '\0';
    bMissionTextIsLoaded = 1;
}
