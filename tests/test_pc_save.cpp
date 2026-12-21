// Host tests for C_PcSave (reversed, NOT verified on device).
// External stubs are at the front, out-of-line; stubs for symbols
// already reversed in this repo are weak, not-yet-reversed
// externals are strong.
#undef NDEBUG
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "../source/game/Core/FileMgr.h"
#include "../source/game/Core/GenericGameStorage.h"
#include "../source/game/Core/PcSave.h"
#include "../source/game/Core/Text.h"
#include "../source/game/HUD/Messages.h"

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

static bool g_cloudSlot = false;
static int32 g_cloudSlotArg = -99;
static char g_rockstarId[] = "RID42";
static bool g_scAvailable = false;
static int g_scCalls = 0;
static int32 g_uploadSlot = -99;
static std::string g_uploadData;
static int32 g_genericSaveArg = -99;
static bool g_genericSaveResult = true;
static bool g_savingDuringGenericSave = false;
static int32 g_makeValidArg = -99;
static bool g_checkCorrupt[9];
static int32 g_checkArg = -99;
static std::string g_checkName;
static std::string g_lastSetDir;
static int g_setDirMyDocsCalls = 0;
static int g_closeCalls = 0;
static int32 g_seekOffset = -99;
static int32 g_seekWhence = -99;
static int32 g_osOpenArea = -99;
static int32 g_osOpenAccess = -99;
static std::string g_osOpenName;
static bool g_osOpenFail = false;
static std::string g_osFileData = "cloud-bytes";
static int32 g_osDeleteArea = -99;
static std::string g_osDeleteName;
static std::string g_textGetKey;
static uint16 g_textGetBuffer[64];
static int32 g_insertNumber = -99;
static int32 g_insertRest[5];
static uint16* g_insertDest = nullptr;

// Fake save files for CFileMgr::OpenFile / OS_FileRead.
struct StubFile {
    std::vector<char> data;
    std::size_t pos = 0;
};
static std::map<std::string, StubFile> g_files;
static std::map<unsigned long long, std::string> g_handles;
static unsigned long long g_nextHandle = 1;

// ---- weak stubs: already reversed in this repo ------------------------
__attribute__((weak)) int32 CGenericGameStorage::ms_Slots[9];
__attribute__((weak)) GxtChar
    CGenericGameStorage::ms_SlotFileName[9][260];
__attribute__((weak)) GxtChar
    CGenericGameStorage::ms_SlotSaveDate[9][70];
__attribute__((weak)) char CGenericGameStorage::ms_ValidSaveName[260];

__attribute__((weak)) void
CGenericGameStorage::MakeValidSaveName(int32 slot) {
    Log("MakeValidSaveName");
    g_makeValidArg = slot;
    std::sprintf(ms_ValidSaveName, "GTASAsf%i.b", slot + 1);
}
__attribute__((weak)) void
CGenericGameStorage::DoGameSpecificStuffBeforeSave() {
    Log("DoGameSpecificStuffBeforeSave");
}
__attribute__((weak)) bool CGenericGameStorage::GenericSave(int32 slot) {
    Log("GenericSave");
    g_genericSaveArg = slot;
    g_savingDuringGenericSave = g_bSaving;
    return g_genericSaveResult;
}
__attribute__((weak)) uint32
CGenericGameStorage::GetSavedVersionNumber(uint32 key) {
    return key == 1004 ? 4 : key == 1001 ? 1 : 0;
}
__attribute__((weak)) bool CGenericGameStorage::CheckDataNotCorrupt(
    int32 slot, char* name) {
    Log("CheckDataNotCorrupt");
    g_checkArg = slot;
    g_checkName = name;
    return slot >= 0 && slot < 9 ? g_checkCorrupt[slot] : true;
}

__attribute__((weak)) void CFileMgr::SetDirMyDocuments() {
    Log("SetDirMyDocuments");
    ++g_setDirMyDocsCalls;
}
__attribute__((weak)) void CFileMgr::SetDir(const char* dir) {
    Log("SetDir");
    g_lastSetDir = dir;
}
__attribute__((weak)) unsigned long long
CFileMgr::OpenFile(const char* name, const char* mode) {
    Log("OpenFile");
    CHECK(std::strcmp(mode, "rb") == 0);
    if (!g_files.count(name))
        return 0;
    unsigned long long h = g_nextHandle++;
    g_handles[h] = name;
    g_files[name].pos = 0;
    return h;
}
__attribute__((weak)) bool CFileMgr::Seek(unsigned long long file,
                                          int32 offset, int32 whence) {
    Log("Seek");
    g_seekOffset = offset;
    g_seekWhence = whence;
    g_files[g_handles[file]].pos = static_cast<std::size_t>(offset);
    return true;
}
__attribute__((weak)) int32
CFileMgr::CloseFile(unsigned long long file) {
    Log("CloseFile");
    ++g_closeCalls;
    g_handles.erase(file);
    return 0;
}

alignas(16) __attribute__((weak)) char stub_TheText[0xAB0]
    asm("TheText");
extern uint16* stub_TextGet(void*, const char*)
    asm("_ZN5CText3GetEPKc");
__attribute__((weak)) uint16* stub_TextGet(void*, const char* key) {
    Log("TextGet");
    g_textGetKey = key;
    for (int i = 0; i < 64; ++i)
        g_textGetBuffer[i] = static_cast<uint16>('A' + (i % 26));
    g_textGetBuffer[30] = 'Z'; // past the 0x30-byte copy window
    return g_textGetBuffer;
}

alignas(16) __attribute__((weak)) char stub_FrontEndMenuManager[0x1B60]
    asm("FrontEndMenuManager");

__attribute__((weak)) void CMessages::InsertNumberInString(
    uint16* src, int32 number, int32 number2, int32 number3,
    int32 number4, int32 number5, int32 number6,
    uint16* shortMessage) {
    Log("InsertNumberInString");
    CHECK(src == g_textGetBuffer);
    g_insertNumber = number;
    g_insertRest[0] = number2;
    g_insertRest[1] = number3;
    g_insertRest[2] = number4;
    g_insertRest[3] = number5;
    g_insertRest[4] = number6;
    g_insertDest = shortMessage;
    shortMessage[0] = 'E';
    shortMessage[1] = static_cast<uint16>('0' + number);
    shortMessage[2] = 0;
}

// ---- strong stubs: not yet reversed -----------------------------------
enum OSFileAccessType : int32;

bool IsCloudSlot(int32 slot) {
    Log("IsCloudSlot");
    g_cloudSlotArg = slot;
    return g_cloudSlot;
}
extern "C" char* GetRockstarID() {
    Log("GetRockstarID");
    return g_rockstarId;
}
bool IsSCCloudAvailable() {
    Log("IsSCCloudAvailable");
    ++g_scCalls;
    return g_scAvailable;
}
void SaveGameToSCCloud(int32 slot, const char* data, int32 size) {
    Log("SaveGameToSCCloud");
    g_uploadSlot = slot;
    g_uploadData.assign(data, static_cast<std::size_t>(size));
}
int32 OS_FileOpen(OSFileDataArea area, void** handle,
                  const char* name, OSFileAccessType access) {
    Log("OS_FileOpen");
    g_osOpenArea = static_cast<int32>(area);
    g_osOpenAccess = static_cast<int32>(access);
    g_osOpenName = name;
    if (g_osOpenFail)
        return 1;
    *handle = reinterpret_cast<void*>(static_cast<uintptr_t>(0x1234));
    return 0;
}
int32 OS_FileRead(void* handle, void* buf, int32 size) {
    Log("OS_FileRead");
    if (handle ==
        reinterpret_cast<void*>(static_cast<uintptr_t>(0x1234))) {
        std::memcpy(buf, g_osFileData.data(),
                    static_cast<std::size_t>(size));
        return 0;
    }
    StubFile& f =
        g_files[g_handles[reinterpret_cast<unsigned long long>(
            handle)]];
    std::size_t avail = f.data.size() - f.pos;
    std::size_t n = static_cast<std::size_t>(size) < avail
                        ? static_cast<std::size_t>(size)
                        : avail;
    std::memcpy(buf, f.data.data() + f.pos, n);
    f.pos += n;
    return 0;
}
int32 OS_FileClose(void*) {
    Log("OS_FileClose");
    return 0;
}
int32 OS_FileSize(void*) {
    Log("OS_FileSize");
    return static_cast<int32>(g_osFileData.size());
}
int32 OS_FileDelete(OSFileDataArea area, const char* name) {
    Log("OS_FileDelete");
    g_osDeleteArea = static_cast<int32>(area);
    g_osDeleteName = name;
    return 0;
}
char* GxtCharToAscii(uint16* text, uint8 flag) {
    Log("GxtCharToAscii");
    CHECK(flag == 0);
    static char ascii[64];
    int i = 0;
    while (i < 63 && text[i]) {
        ascii[i] = static_cast<char>(text[i]);
        ++i;
    }
    ascii[i] = '\0';
    return ascii;
}

// ---- tests -------------------------------------------------------------
static void Reset() {
    g_log.clear();
    g_files.clear();
    g_handles.clear();
    g_cloudSlot = false;
    g_scAvailable = false;
    g_scCalls = 0;
    g_uploadSlot = -99;
    g_uploadData.clear();
    g_genericSaveArg = -99;
    g_genericSaveResult = true;
    g_savingDuringGenericSave = false;
    g_makeValidArg = -99;
    for (bool& b : g_checkCorrupt)
        b = true;
    g_lastSetDir = "<unset>";
    g_setDirMyDocsCalls = 0;
    g_closeCalls = 0;
    g_osOpenFail = false;
    g_insertNumber = -99;
    g_insertDest = nullptr;
    std::strcpy(DefaultPCSaveFileName, "GTASAsf");
    std::strcpy(MarketingPCSaveFileName, "GTASAmf");
    std::memset(stub_FrontEndMenuManager, 0,
                sizeof(stub_FrontEndMenuManager));
    PcSaveHelper.ErrorCode = 77;
    g_bSaving = false;
}

// Save-file image: 5 prefix bytes, then the 0x1AC header probe
// (uint32 version key + 24 GxtChars of name).
static void AddSaveFile(const char* name, uint32 versionKey,
                        const char* gxtName) {
    StubFile f;
    f.data.assign(5 + 0x1AC, 0);
    std::memcpy(f.data.data() + 5, &versionKey, 4);
    for (int i = 0; gxtName[i] && i < 24; ++i) {
        uint16 c = static_cast<uint16>(gxtName[i]);
        std::memcpy(f.data.data() + 5 + 4 + i * 2, &c, 2);
    }
    g_files[name] = f;
}

int main() {
    CHECK(sizeof(C_PcSave) == 0x4);
    CHECK(offsetof(C_PcSave, ErrorCode) == 0);
    CHECK(std::strcmp(DefaultPCSaveFileName, "GTASAsf") == 0);
    CHECK(std::strcmp(MarketingPCSaveFileName, "GTASAmf") == 0);
    CHECK(std::strcmp(TopLineEmptyFile,
                      "THIS FILE IS NOT VALID YET") == 0);
    CHECK(PcSaveHelper.ErrorCode == 0);
    CHECK(!g_bSaving);

    // Raw storage: the declared ctor has no symbol in the locked
    // build, so the test must not call it.
    alignas(C_PcSave) char helperStorage[sizeof(C_PcSave)] = {};
    C_PcSave& helper =
        *reinterpret_cast<C_PcSave*>(helperStorage);
    helper.ErrorCode = 55;

    // SetSaveDirectory quirk: both sprintfs land in
    // DefaultPCSaveFileName, marketing name untouched.
    Reset();
    C_PcSave::SetSaveDirectory("C:\\Saves");
    CHECK(std::strcmp(DefaultPCSaveFileName,
                      "C:\\Saves\\GTASAsf") == 0);
    CHECK(std::strcmp(MarketingPCSaveFileName, "GTASAmf") == 0);

    // GenerateGameFilename: plain / cloud / marketing byte +0xC0.
    Reset();
    char name[268];
    helper.GenerateGameFilename(0, name);
    CHECK(std::strcmp(name, "GTASAsf1.b") == 0);
    CHECK(g_cloudSlotArg == 0);
    g_cloudSlot = true;
    helper.GenerateGameFilename(6, name);
    CHECK(std::strcmp(name, "GTASAsf7_RID42.b") == 0);
    stub_FrontEndMenuManager[0xC0] = 1;
    g_log.clear();
    helper.GenerateGameFilename(2, name);
    CHECK(std::strcmp(name, "GTASAmf3.b") == 0);
    CHECK(!Logged("IsCloudSlot")); // marketing short-circuits

    // SaveSlot success, flag=false: full sequence, GenericSave(0),
    // global ErrorCode reset (not this->), return 0.
    Reset();
    CHECK(helper.SaveSlot(3, false) == 0);
    CHECK(g_makeValidArg == 3);
    CHECK(g_genericSaveArg == 0);
    CHECK(g_savingDuringGenericSave);
    CHECK(!g_bSaving);
    CHECK(PcSaveHelper.ErrorCode == 0);
    CHECK(helper.ErrorCode == 55);
    CHECK(Logged("DoGameSpecificStuffBeforeSave"));
    CHECK(g_lastSetDir.empty());
    CHECK(g_scCalls == 1); // asked even for a non-cloud slot
    CHECK(!Logged("SaveGameToSCCloud"));

    // flag=true skips DoGameSpecificStuffBeforeSave.
    Reset();
    CHECK(helper.SaveSlot(3, true) == 0);
    CHECK(!Logged("DoGameSpecificStuffBeforeSave"));

    // GenericSave failure: return 2, no cloud query.
    Reset();
    g_genericSaveResult = false;
    g_scAvailable = true;
    CHECK(helper.SaveSlot(6, false) == 2);
    CHECK(g_scCalls == 0);
    CHECK(!g_bSaving);

    // Cloud slots 6/7 upload as 0/1 with the file contents.
    Reset();
    g_scAvailable = true;
    CHECK(helper.SaveSlot(6, false) == 0);
    CHECK(g_osOpenArea == 1 && g_osOpenAccess == 0);
    CHECK(g_osOpenName == "GTASAsf7.b");
    CHECK(g_uploadSlot == 0);
    CHECK(g_uploadData == g_osFileData);
    Reset();
    g_scAvailable = true;
    CHECK(helper.SaveSlot(7, false) == 0);
    CHECK(g_uploadSlot == 1);
    // Slot 5 never uploads; unavailable cloud never uploads;
    // OS_FileOpen failure still returns 0.
    Reset();
    g_scAvailable = true;
    CHECK(helper.SaveSlot(5, false) == 0);
    CHECK(!Logged("OS_FileOpen"));
    Reset();
    CHECK(helper.SaveSlot(6, false) == 0);
    CHECK(!Logged("OS_FileOpen"));
    Reset();
    g_scAvailable = true;
    g_osOpenFail = true;
    CHECK(helper.SaveSlot(6, false) == 0);
    CHECK(!Logged("SaveGameToSCCloud"));

    // PopulateSlotInfo.
    Reset();
    for (int i = 0; i < 9; ++i) {
        CGenericGameStorage::ms_Slots[i] = 9;
        CGenericGameStorage::ms_SlotFileName[i][0] = 'x';
        CGenericGameStorage::ms_SlotSaveDate[i][0] = 'y';
    }
    AddSaveFile("GTASAsf1.b", 1004, "HELLO"); // slot 0: valid
    // Orig 0x5D4674: CheckDataNotCorrupt hanya untuk slot
    // valid (ms_Slots[i]==0); slot 0 korup -> FEC_SLC insert
    // menimpa nama slot 0. Slot kosong/invalid tidak dicek.
    g_checkCorrupt[0] = false;
    g_checkCorrupt[1] = false; // slot 1 missing: tidak dicek
    // slot 2: top line is the empty marker -> stays empty
    AddSaveFile("GTASAsf3.b", 1004, "");
    std::memcpy(g_files["GTASAsf3.b"].data.data() + 5 + 4,
                "THIS FILE IS NOT VALID YET", 26);
    // slot 3: version 1 -> stays empty, tidak dicek korup
    AddSaveFile("GTASAsf4.b", 1001, "OLD");
    g_checkCorrupt[3] = false;
    helper.PopulateSlotInfo();
    CHECK(PcSaveHelper.ErrorCode == 0);
    CHECK(g_setDirMyDocsCalls == 9);
    CHECK(g_lastSetDir.empty());
    CHECK(g_seekOffset == 5 && g_seekWhence == 0);
    CHECK(CGenericGameStorage::ms_Slots[0] == 0);
    // Nama valid tertimpa FEC_SLC insert (slot 0 korup).
    CHECK(CGenericGameStorage::ms_SlotFileName[0][0] == 'E');
    CHECK(CGenericGameStorage::ms_SlotFileName[0][1] == '1');
    CHECK(CGenericGameStorage::ms_Slots[1] == 1);
    CHECK(CGenericGameStorage::ms_SlotFileName[1][0] == 0);
    CHECK(CGenericGameStorage::ms_Slots[2] == 1);
    CHECK(CGenericGameStorage::ms_SlotFileName[2][0] == 0);
    CHECK(CGenericGameStorage::ms_Slots[3] == 1);
    CHECK(CGenericGameStorage::ms_SlotFileName[3][0] == 0);
    for (int i = 4; i < 9; ++i) {
        CHECK(CGenericGameStorage::ms_Slots[i] == 1);
        CHECK(CGenericGameStorage::ms_SlotFileName[i][0] == 0);
    }
    for (int i = 0; i < 9; ++i)
        CHECK(CGenericGameStorage::ms_SlotSaveDate[i][0] == 0);
    CHECK(g_insertNumber == 1); // only slot 0 inserted
    for (int v : g_insertRest)
        CHECK(v == -1);
    CHECK(g_textGetKey == "FEC_SLC");
    CHECK(g_closeCalls == 3); // slots 0, 2, 3 had files

    // DeleteSlot: missing after delete -> true; still present ->
    // false + CloseFile. Filename variants plain/cloud/marketing.
    Reset();
    CHECK(helper.DeleteSlot(0));
    CHECK(g_osDeleteArea == 1);
    CHECK(g_osDeleteName == "GTASAsf1.b");
    CHECK(PcSaveHelper.ErrorCode == 0);
    CHECK(g_setDirMyDocsCalls == 0);
    Reset();
    g_files["GTASAsf1.b"] = StubFile{};
    CHECK(!helper.DeleteSlot(0));
    CHECK(g_closeCalls == 1);
    Reset();
    g_cloudSlot = true;
    CHECK(helper.DeleteSlot(6));
    CHECK(g_osDeleteName == "GTASAsf7_RID42.b");
    Reset();
    stub_FrontEndMenuManager[0xC0] = 1;
    CHECK(helper.DeleteSlot(2));
    CHECK(g_osDeleteName == "GTASAmf3.b");

    if (failures == 0)
        std::printf("test_pc_save: all checks passed\n");
    return failures ? 1 : 0;
}
