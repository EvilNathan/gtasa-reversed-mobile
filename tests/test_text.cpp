// Host tests for CText (reversed, not device-verified).
// Stubs for already-reversed externals (CFileMgr, CMessages,
// CTimer, CGame::bMissionPackGame, CKeyGen::GetUppercaseKey,
// FrontEndMenuManager/CheckMissionPackValidMenu) are weak so
// the real definitions win if linked; not-yet-reversed
// externals (OS_FileRead, GxtCharToAscii::aStr,
// anytimeMissionScript) are strong.

#include "../source/game/Core/Text.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <map>
#include <new>
#include <string>
#include <utility>
#include <vector>

static int failures;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)

#define WEAK __attribute__((weak))

// ---- stub state -----------------------------------------------------
static std::vector<std::string> calls;
static std::map<std::string, std::vector<uint8>> fileContents;
struct FakeFile {
    std::vector<uint8> data;
    std::size_t pos = 0;
};
static std::vector<FakeFile> openFiles;
static int osReadFailCount;
static bool checkMissionPackResult = true;
static bool checkMissionPackClearsPack;

static FakeFile* FromHandle(unsigned long long handle) {
    if (handle == 0 || handle > openFiles.size())
        return nullptr;
    return &openFiles[handle - 1];
}
static int32 ReadFake(unsigned long long handle, char* buf,
                      int32 size) {
    FakeFile* file = FromHandle(handle);
    if (!file || size <= 0)
        return 0;
    std::size_t avail = file->data.size() - file->pos;
    std::size_t n = std::min<std::size_t>(avail, size);
    std::memcpy(buf, file->data.data() + file->pos, n);
    file->pos += n;
    return static_cast<int32>(n);
}

// CKeyGen::GetUppercaseKey: CRC-32 IEEE reflected, seed
// 0xFFFFFFFF, no final xor, uppercased input (KeyGen.h).
static uint32 UppercaseKey(const char* str) {
    uint32 crc = 0xFFFFFFFFu;
    for (; *str; str++) {
        char c = *str;
        if (c >= 'a' && c <= 'z')
            c = static_cast<char>(c - 0x20);
        crc ^= static_cast<uint8>(c);
        for (int i = 0; i < 8; i++)
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1)));
    }
    return crc;
}

extern uint8 stub_bMissionPackGame
    asm("_ZN5CGame16bMissionPackGameE");
WEAK uint8 stub_bMissionPackGame;
extern char stub_FrontEndMenuManager[0x1B60]
    asm("FrontEndMenuManager");
WEAK alignas(8) char stub_FrontEndMenuManager[0x1B60];

static void SetLanguage(int8 language) {
    stub_FrontEndMenuManager[0x48] = static_cast<char>(language);
}

WEAK void stub_SetDir(const char* dir)
    asm("_ZN8CFileMgr6SetDirEPKc");
WEAK void stub_SetDir(const char* dir) {
    calls.push_back(std::string("SetDir:") + dir);
}
WEAK void stub_SetDirMyDocuments()
    asm("_ZN8CFileMgr17SetDirMyDocumentsEv");
WEAK void stub_SetDirMyDocuments() {
    calls.push_back("SetDirMyDocuments");
}
WEAK unsigned long long stub_OpenFile(const char* name,
                                      const char* mode)
    asm("_ZN8CFileMgr8OpenFileEPKcS1_");
WEAK unsigned long long stub_OpenFile(const char* name,
                                      const char* mode) {
    calls.push_back(std::string("OpenFile:") + name + ":" + mode);
    auto it = fileContents.find(name);
    if (it == fileContents.end())
        return 0;
    openFiles.push_back({it->second, 0});
    return openFiles.size();
}
WEAK int32 stub_ReadBytes(unsigned long long file, char* buf,
                          int32 size)
    asm("_ZN8CFileMgr9ReadBytesEyPci");
WEAK int32 stub_ReadBytes(unsigned long long file, char* buf,
                          int32 size) {
    return ReadFake(file, buf, size);
}
WEAK int32 stub_ReadOld(unsigned long long file, char* buf,
                        int32 size)
    asm("_ZN8CFileMgr8Read_oldEyPci");
WEAK int32 stub_ReadOld(unsigned long long file, char* buf,
                        int32 size) {
    return ReadFake(file, buf, size);
}
WEAK int32 stub_CloseFile(unsigned long long)
    asm("_ZN8CFileMgr9CloseFileEy");
WEAK int32 stub_CloseFile(unsigned long long) {
    calls.push_back("CloseFile");
    return 0;
}
WEAK bool stub_Seek(unsigned long long file, int32 offset,
                    int32 whence)
    asm("_ZN8CFileMgr4SeekEyii");
WEAK bool stub_Seek(unsigned long long file, int32 offset,
                    int32 whence) {
    calls.push_back("Seek:" + std::to_string(offset) + ":" +
                    std::to_string(whence));
    if (FakeFile* f = FromHandle(file))
        f->pos = static_cast<std::size_t>(offset);
    return true;
}
WEAK void stub_ClearAll(uint8 flag)
    asm("_ZN9CMessages31ClearAllMessagesDisplayedByGameEh");
WEAK void stub_ClearAll(uint8 flag) {
    calls.push_back("ClearAll:" + std::to_string(flag));
}
WEAK void stub_Suspend() asm("_ZN6CTimer7SuspendEv");
WEAK void stub_Suspend() { calls.push_back("Suspend"); }
WEAK void stub_Resume() asm("_ZN6CTimer6ResumeEv");
WEAK void stub_Resume() { calls.push_back("Resume"); }
WEAK uint32 stub_GetUppercaseKey(const char* str)
    asm("_ZN7CKeyGen15GetUppercaseKeyEPKc");
WEAK uint32 stub_GetUppercaseKey(const char* str) {
    return UppercaseKey(str);
}
WEAK uint8 stub_CheckMissionPackValidMenu(void*)
    asm("_ZN12CMenuManager25CheckMissionPackValidMenuEv");
WEAK uint8 stub_CheckMissionPackValidMenu(void*) {
    calls.push_back("CheckMissionPackValidMenu");
    if (checkMissionPackClearsPack)
        stub_bMissionPackGame = 0;
    return checkMissionPackResult ? 1 : 0;
}

// Not reversed yet: strong stubs.
int32 stub_OSFileRead(void* file, void* data, int32 size)
    asm("_Z11OS_FileReadPvS_i");
int32 stub_OSFileRead(void* file, void* data, int32 size) {
    if (osReadFailCount > 0) {
        osReadFailCount--;
        return 1;
    }
    ReadFake(reinterpret_cast<unsigned long long>(file),
             static_cast<char*>(data), size);
    return 0;
}
extern char stub_aStr[256] asm("_ZZ14GxtCharToAsciiPthE4aStr");
char stub_aStr[256];
extern char stub_anytimeMissionScript[8] asm("anytimeMissionScript");
char stub_anytimeMissionScript[8];

// ---- GXT file builder ----------------------------------------------
using GxtString = std::vector<uint16>;
static GxtString Gxt(const char* ascii) {
    GxtString out;
    while (*ascii)
        out.push_back(static_cast<uint8>(*ascii++));
    out.push_back(0);
    return out;
}
static void Append32(std::vector<uint8>& out, uint32 v) {
    for (int i = 0; i < 4; i++)
        out.push_back(static_cast<uint8>(v >> (8 * i)));
}
static void AppendChunk(std::vector<uint8>& out, const char* type,
                        const std::vector<uint8>& payload) {
    out.insert(out.end(), type, type + 4);
    Append32(out, static_cast<uint32>(payload.size()));
    out.insert(out.end(), payload.begin(), payload.end());
}
// TKEY+TDAT chunks for the given key/string pairs.
static void AppendTextChunks(
    std::vector<uint8>& out,
    std::vector<std::pair<std::string, GxtString>> entries) {
    std::vector<uint8> data;
    std::vector<std::pair<uint32, uint32>> keys; // offset, hash
    for (auto& entry : entries) {
        keys.push_back({static_cast<uint32>(data.size()),
                        UppercaseKey(entry.first.c_str())});
        for (uint16 c : entry.second) {
            data.push_back(static_cast<uint8>(c));
            data.push_back(static_cast<uint8>(c >> 8));
        }
    }
    std::sort(keys.begin(), keys.end(),
              [](const auto& a, const auto& b) {
                  return a.second < b.second;
              });
    std::vector<uint8> keyPayload;
    for (auto& key : keys) {
        Append32(keyPayload, key.first);
        Append32(keyPayload, key.second);
    }
    AppendChunk(out, "TKEY", keyPayload);
    AppendChunk(out, "TDAT", data);
}
static std::string GxtToString(const uint16* s) {
    std::string out;
    if (s)
        while (*s)
            out += static_cast<char>(*s++);
    return out;
}
static bool Called(const std::string& call) {
    return std::find(calls.begin(), calls.end(), call) !=
           calls.end();
}
static int CallCount(const std::string& call) {
    return static_cast<int>(
        std::count(calls.begin(), calls.end(), call));
}

static void Reset() {
    TheText.Unload(0);
    calls.clear();
    openFiles.clear();
    stub_bMissionPackGame = 0;
    SetLanguage(0);
    osReadFailCount = 0;
    checkMissionPackResult = true;
    checkMissionPackClearsPack = false;
    stub_anytimeMissionScript[0] = '\0';
}

int main() {
    // Ctor quirks: bTextIsLoaded / LoadedCDErrorText untouched.
    {
        alignas(CText) char storage[sizeof(CText)];
        std::memset(storage, 0xAA, sizeof(storage));
        std::memset(GxtErrorString, 0xAA, sizeof(GxtErrorString));
        CText* text = new (storage) CText;
        CHECK(text->LanguageCode == 'e');
        CHECK(text->bUsesMultipleTextChunks == 0);
        CHECK(text->bTextIsLoaded == 0xAA);
        CHECK(text->bMissionTextIsLoaded == 0);
        CHECK(text->LoadedMissionTextName[0] == '\0');
        CHECK(static_cast<uint8>(text->LoadedCDErrorText[0]) ==
              0xAA);
        CHECK(text->KeyArray.pBuffer == nullptr &&
              text->KeyArray.Count == 0);
        CHECK(text->Data.pBuffer == nullptr &&
              text->Data.Count == 0);
        CHECK(text->MissionTextOffsets.NumberOfEntries == 0);
        CHECK(GxtErrorString[0] == 0 && GxtErrorString[24] == 0);
        text->~CText();
    }

    // GetUpperCase per language.
    {
        CText text;
        text.LanguageCode = 'e';
        CHECK(text.GetUpperCase('a') == 'A');
        CHECK(text.GetUpperCase('z') == 'Z');
        CHECK(text.GetUpperCase('A') == 'A');
        CHECK(text.GetUpperCase(0x97) == 0x97);
        text.LanguageCode = 'f';
        CHECK(text.GetUpperCase('a') == 'A');
        CHECK(text.GetUpperCase(0x97) == 'A');
        CHECK(text.GetUpperCase(0x9B) == 0x84);
        CHECK(text.GetUpperCase(0x9D) == 'E');
        CHECK(text.GetUpperCase(0xAE) == 0xAD);
        CHECK(text.GetUpperCase(0x80) == 0x80);
        CHECK(text.GetUpperCase(0x100) == 0x100);
        for (char lang : {'g', 'i', 's'}) {
            text.LanguageCode = lang;
            CHECK(text.GetUpperCase('b') == 'B');
            CHECK(text.GetUpperCase(0x97) == 0x80);
            CHECK(text.GetUpperCase(0xAC) == 0x95);
            CHECK(text.GetUpperCase(0xAE) == 0xAD);
            CHECK(text.GetUpperCase(0xAD) == 0xAD);
        }
        text.LanguageCode = 'x';
        CHECK(text.GetUpperCase('a') == 'a');
    }

    // Build the main .GXT: version, TABL, unknown chunk,
    // TKEY/TDAT, then a mission section at a TABL offset.
    GxtString cdError = {'C', 'D', ' ', 0x80, 0x9B,
                         0xCD, 0xD1, '!', 0};
    std::vector<uint8> mainFile = {1, 0, 2, 0}; // version 2+2
    std::vector<uint8> tabl;
    for (const char* stem : {"MISS1", "OTHER"}) {
        char name[8] = {};
        std::strcpy(name, stem);
        tabl.insert(tabl.end(), name, name + 8);
        Append32(tabl, 0); // offset patched below
    }
    AppendChunk(mainFile, "TABL", tabl);
    AppendChunk(mainFile, "XXXX", {9, 9, 9}); // skipped
    AppendTextChunks(mainFile, {{"HELLO", Gxt("Hello")},
                                {"WORLD", Gxt("World!")},
                                {"CDERROR", cdError}});
    uint32 missionOffset = static_cast<uint32>(mainFile.size());
    // Patch MISS1 offset (version4 + header8 + name8).
    for (int i = 0; i < 4; i++)
        mainFile[20 + i] =
            static_cast<uint8>(missionOffset >> (8 * i));
    mainFile.insert(mainFile.end(), 8, 0xEE); // skipped by seek+8
    AppendTextChunks(mainFile, {{"MKEY", Gxt("Mission")}});
    fileContents["AMERICAN.GXT"] = mainFile;
    fileContents["FRENCH.GXT"] = mainFile;

    std::vector<uint8> packFile = {1, 0, 2, 0};
    AppendChunk(packFile, "XXXX", {7, 7});
    AppendTextChunks(packFile, {{"PKEY", Gxt("Pack")}});
    fileContents["MPACK//MPACK2//TEXT.GXT"] = packFile;

    // ReadChunkHeader: always 1, offset += 8.
    {
        Reset();
        unsigned long long file =
            stub_OpenFile("AMERICAN.GXT", "rb");
        ChunkHeader header;
        uint32 offset = 100;
        CHECK(TheText.ReadChunkHeader(&header, file, &offset,
                                      1) == 1);
        CHECK(offset == 108);
        CHECK(std::memcmp(header.Type, "\x01\x00\x02\x00", 4) ==
              0);
    }

    // Load main text.
    {
        Reset();
        TheText.Load(0);
        CHECK(TheText.bTextIsLoaded == 1);
        CHECK(TheText.bUsesMultipleTextChunks == 1);
        CHECK(TheText.MissionTextOffsets.NumberOfEntries == 2);
        CHECK(TheText.KeyArray.Count == 3);
        CHECK(GxtToString(TheText.Get("HELLO")) == "Hello");
        CHECK(GxtToString(TheText.Get("hello")) == "Hello");
        CHECK(GxtToString(TheText.Get("WORLD")) == "World!");
        CHECK(TheText.Get("NOPE") == GxtErrorString);
        CHECK(GxtErrorString[0] == 0);
        CHECK(TheText.Get("") == GxtErrorString);
        CHECK(TheText.Get(" HELLO") == GxtErrorString);
        const uint8 expected[] = {'C', 'D', ' ', 0xC0, 0xE6,
                                  0xD1, '#', '!', 0};
        CHECK(std::memcmp(TheText.LoadedCDErrorText, expected,
                          sizeof(expected)) == 0);
        CHECK(Called("SetDir:TEXT"));
        CHECK(Called("OpenFile:AMERICAN.GXT:rb"));
        CHECK(Called("CloseFile"));
        CHECK(Called("SetDir:"));
        CHECK(TheText.LanguageCode == 'e');

        // Language filename switch; LanguageCode not updated.
        SetLanguage(1);
        TheText.Load(0);
        CHECK(Called("OpenFile:FRENCH.GXT:rb"));
        CHECK(TheText.LanguageCode == 'e');
        SetLanguage(0);
    }

    // LoadMissionText via TABL offset.
    {
        Reset();
        TheText.Load(0);
        calls.clear();
        std::strcpy(stub_anytimeMissionScript, "MISS1");
        char name[] = "MISS1";
        TheText.LoadMissionText(name);
        CHECK(TheText.bMissionTextIsLoaded == 1);
        char loaded[16];
        TheText.GetNameOfLoadedMissionText(loaded);
        CHECK(std::string(loaded) == "MISS1");
        CHECK(stub_anytimeMissionScript[0] == '\0');
        CHECK(GxtToString(TheText.Get("MKEY")) == "Mission");
        CHECK(Called("Seek:" + std::to_string(missionOffset) +
                     ":0"));
        CHECK(Called("Suspend") && Called("Resume"));
        CHECK(Called("ClearAll:1"));

        // Unknown name clears the mission text.
        char nope[] = "NOPE";
        TheText.LoadMissionText(nope);
        CHECK(TheText.bMissionTextIsLoaded == 0);
        CHECK(TheText.LoadedMissionTextName[0] == '\0');
        CHECK(TheText.Get("MKEY") == GxtErrorString);

        // Mission-pack game: immediate return, nothing cleared.
        TheText.LoadMissionText(name);
        CHECK(TheText.bMissionTextIsLoaded == 1);
        stub_bMissionPackGame = 1;
        TheText.LoadMissionText(nope);
        CHECK(TheText.bMissionTextIsLoaded == 1);
        CHECK(std::string(TheText.LoadedMissionTextName) ==
              "MISS1");
        stub_bMissionPackGame = 0;

        // Unload(1) keeps mission, Unload(0) clears it.
        TheText.Unload(1);
        CHECK(TheText.bTextIsLoaded == 0);
        CHECK(TheText.KeyArray.pBuffer == nullptr);
        CHECK(TheText.bMissionTextIsLoaded == 1);
        TheText.Unload(0);
        CHECK(TheText.bMissionTextIsLoaded == 0);
        CHECK(TheText.MissionTextKeyArray.pBuffer == nullptr);
        CHECK(Called("ClearAll:0"));
    }

    // LoadMissionPackText.
    {
        Reset();
        TheText.Load(0);
        stub_bMissionPackGame = 2;
        calls.clear();
        TheText.LoadMissionPackText();
        CHECK(TheText.bMissionTextIsLoaded == 1);
        CHECK(std::string(TheText.LoadedMissionTextName) ==
              "MPNAME");
        CHECK(GxtToString(TheText.Get("PKEY")) == "Pack");
        CHECK(Called("SetDirMyDocuments"));
        CHECK(Called("OpenFile:MPACK//MPACK2//TEXT.GXT:rb"));
        CHECK(CallCount("CloseFile") == 0); // never closed

        // Missing file / version-read failure / skip failure.
        stub_bMissionPackGame = 3;
        TheText.LoadMissionPackText();
        CHECK(TheText.bMissionTextIsLoaded == 0);
        stub_bMissionPackGame = 2;
        osReadFailCount = 1;
        TheText.LoadMissionPackText();
        CHECK(TheText.bMissionTextIsLoaded == 0);
        std::vector<uint8> truncated = {1, 0, 2, 0};
        AppendChunk(truncated, "XXXX", {1, 2});
        truncated[8] = 100; // Size larger than the payload
        fileContents["MPACK//MPACK2//TEXT.GXT"] = truncated;
        TheText.LoadMissionPackText();
        CHECK(TheText.bMissionTextIsLoaded == 0);
        fileContents["MPACK//MPACK2//TEXT.GXT"] = packFile;
    }

    // Load auto-loads the mission pack when valid.
    {
        Reset();
        stub_bMissionPackGame = 2;
        TheText.Load(0);
        CHECK(TheText.bTextIsLoaded == 1);
        CHECK(TheText.bMissionTextIsLoaded == 1);
        CHECK(std::string(TheText.LoadedMissionTextName) ==
              "MPNAME");
        CHECK(Called("CheckMissionPackValidMenu"));
        CHECK(Called("Suspend") && Called("Resume"));

        // Invalid pack that turns itself off: loop breaks.
        Reset();
        stub_bMissionPackGame = 2;
        checkMissionPackResult = false;
        checkMissionPackClearsPack = true;
        TheText.Load(0);
        CHECK(TheText.bMissionTextIsLoaded == 0);
        CHECK(stub_bMissionPackGame == 0);
    }

    // Get mission gating, manually populated.
    {
        Reset();
        CText text;
        static uint16 missionString[] = {'M', 0};
        text.MissionTextKeyArray.pBuffer = new CKeyEntry[1];
        text.MissionTextKeyArray.Count = 1;
        text.MissionTextKeyArray.pBuffer[0].pData = missionString;
        text.MissionTextKeyArray.pBuffer[0].TextHashKey =
            UppercaseKey("MKEY");
        text.bMissionTextIsLoaded = 1;
        text.bUsesMultipleTextChunks = 0;
        stub_bMissionPackGame = 0;
        CHECK(text.Get("MKEY") == GxtErrorString);
        text.bUsesMultipleTextChunks = 1;
        CHECK(text.Get("MKEY") == missionString);
        text.bUsesMultipleTextChunks = 0;
        stub_bMissionPackGame = 1;
        CHECK(text.Get("MKEY") == missionString);
        text.bMissionTextIsLoaded = 0;
        CHECK(text.Get("MKEY") == GxtErrorString);
        stub_bMissionPackGame = 0;
    }

    Reset();
    if (failures == 0)
        std::printf("test_text: all checks passed\n");
    return failures ? 1 : 0;
}
