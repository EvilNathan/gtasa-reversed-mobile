// Host tests for CloudSavesFree (source/game/HUD/
// CloudSavesFree.cpp).
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 -Isource
//       tests/test_cloud_saves_free.cpp
//       source/game/HUD/CloudSavesFree.cpp
//       -o /tmp/test_cloud_saves_free
// Already-reversed C_PcSave methods are weak test doubles; the
// platform/SC layer (OS_*, cloud*, scmainUpdate, IsSCSignedIn,
// AND_GetJNIFunc, SetJNEEnvFunc, SetupDataDownload) and the
// ms_Slots/hasTouchScreen globals are strong test doubles.
// No libc/libm/std/new/delete/vtable stubs (gettimeofday is the
// real libc one, as in the original).
#include "../source/game/HUD/CloudSavesFree.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)
#define WEAK __attribute__((weak))

// ---- stub state ------------------------------------------------------------
static std::string log_;
static void Log(const char* name) { log_ += name; log_ += ';'; }
static bool Contains(const char* s) {
    return log_.find(s) != std::string::npos;
}

static uint32 stubTimeMS = 0;
static bool stubSignedIn = false;
static int cntSignedIn = 0;

static bool fileOpenFails = false;
static std::string lastOpenName;
static int32 lastOpenArea = -1, lastOpenAccess = -1;
static std::vector<uint8> writeBytes;
static std::vector<uint8> readBytes; // served by OS_FileRead
static int cntClose = 0;

static void* stubBuffer = nullptr;
static int32 stubBufferLen = 0;
static int cntBufferPtr = 0, cntBufferLen = 0, cntGetFree = 0;
static bool stubBusy = false;
static bool stubStartDownload = false;
static std::string lastDownload, lastCheckMod, lastReset;
static std::vector<std::string> watchNames;
static cloudMod stubFind;
static bool stubFindNull = true;
static std::string lastFindName;
static std::string uploadName, uploadMime, uploadData;
static int32 uploadSize = -1;
static int cntScmain = 0;

static int32 stubServiceResult = 0;
static std::string lastServiceCmd, lastServiceArg;
static int cntSetupDownload = 0;
static void* stubJniFunc = nullptr;
static void* lastJneFunc = nullptr;
static int32 stubDeviceInfo = 0, lastDeviceIndex = -1;

static int32 lastGenSlot = -1;
static int cntPopulate = 0;

// ---- test doubles ----------------------------------------------------------
bool IsSCSignedIn() {
    cntSignedIn++;
    return stubSignedIn;
}
uint32 OS_TimeMS() { return stubTimeMS; }
int32 OS_FileOpen(OSFileDataArea area, void** file, const char* name,
                  OSFileAccessType access) {
    Log("OS_FileOpen");
    lastOpenArea = area;
    lastOpenAccess = access;
    lastOpenName = name;
    *file = reinterpret_cast<void*>(0x1234);
    return fileOpenFails ? 1 : 0;
}
int32 OS_FileRead(void*, void* data, int32 size) {
    Log("OS_FileRead");
    std::memcpy(data, readBytes.data(),
                readBytes.size() < static_cast<size_t>(size)
                    ? readBytes.size()
                    : static_cast<size_t>(size));
    return size;
}
int32 OS_FileWrite(void*, const void* data, int32 size) {
    Log("OS_FileWrite");
    const uint8* p = static_cast<const uint8*>(data);
    writeBytes.assign(p, p + size);
    return 0;
}
int32 OS_FileClose(void*) {
    Log("OS_FileClose");
    cntClose++;
    return 0;
}
int32 OS_ServiceAppCommand(const char* cmd, const char* arg) {
    lastServiceCmd = cmd;
    lastServiceArg = arg;
    return stubServiceResult;
}
void SetupDataDownload() { cntSetupDownload++; }
void* AND_GetJNIFunc() { return stubJniFunc; }
void SetJNEEnvFunc(void* (*func)(void*)) {
    lastJneFunc = reinterpret_cast<void*>(func);
}
int32 OS_GetDeviceInfo(int32 index) {
    lastDeviceIndex = index;
    return stubDeviceInfo;
}

extern "C" {
void* cloudGetBufferPtr() {
    cntBufferPtr++;
    return stubBuffer;
}
int32 cloudGetBufferLen() {
    cntBufferLen++;
    return stubBufferLen;
}
void cloudGetFree() {
    Log("cloudGetFree");
    cntGetFree++;
}
bool cloudIsBusy() { return stubBusy; }
bool cloudStartDownload(const char* filename) {
    Log("cloudStartDownload");
    lastDownload = filename;
    return stubStartDownload;
}
void cloudStartCheckMod(const char* filename) {
    Log("cloudStartCheckMod");
    lastCheckMod = filename;
}
void cloudStartUpload(const char* filename, const char* mimeType,
                      const char* data, int32 size) {
    uploadName = filename;
    uploadMime = mimeType;
    uploadData.assign(data, data + size);
    uploadSize = size;
}
cloudMod* cloudModFind(const char* filename) {
    lastFindName = filename;
    return stubFindNull ? nullptr : &stubFind;
}
void cloudModReset(const char* filename) {
    Log("cloudModReset");
    lastReset = filename;
}
void cloudModAddWatch(const char* filename) {
    watchNames.push_back(filename);
}
void scmainUpdate() { cntScmain++; }
} // extern "C"

// Already-reversed classes/globals.
C_PcSave PcSaveHelper;
int32 CGenericGameStorage::ms_Slots[9];
bool hasTouchScreen = false;

WEAK C_PcSave::C_PcSave() {}
WEAK void C_PcSave::GenerateGameFilename(int32 slot, char* name) {
    lastGenSlot = slot;
    std::sprintf(name, "GTASAsf%i.b", slot + 1);
}
WEAK void C_PcSave::PopulateSlotInfo() {
    Log("PopulateSlotInfo");
    cntPopulate++;
}

static void Reset() {
    log_.clear();
    TempSignIn = false;
    NextCheckTime = 0;
    CloudSaveState = 9;
    std::memset(myCloudSaves, 0, sizeof(myCloudSaves));
    isWatching = false;
    stubTimeMS = 0;
    stubSignedIn = false;
    cntSignedIn = 0;
    fileOpenFails = false;
    writeBytes.clear();
    readBytes.clear();
    cntClose = 0;
    stubBuffer = nullptr;
    stubBufferLen = 0;
    cntBufferPtr = cntBufferLen = cntGetFree = 0;
    stubBusy = false;
    stubStartDownload = false;
    stubFindNull = true;
    std::memset(&stubFind, 0, sizeof(stubFind));
    watchNames.clear();
    cntScmain = 0;
    cntPopulate = 0;
    std::memset(CGenericGameStorage::ms_Slots, 0,
                sizeof(CGenericGameStorage::ms_Slots));
}

// Keep IsSCCloudAvailable from refreshing: NextCheckTime far
// ahead of the stub clock.
static void FreezeSignIn(bool value) {
    TempSignIn = value;
    NextCheckTime = 1000000;
    stubTimeMS = 0;
}

int main() {
    // Globals / layout.
    CHECK(sizeof(cloudMod) == 0xC1);
    CHECK(std::strcmp(cloudFilename[0], "SaveGame0.save") == 0);
    CHECK(std::strcmp(cloudFilename[1], "SaveGame1.save") == 0);

    // IsSCCloudAvailable: stale until NextCheckTime+5000 < now.
    Reset();
    NextCheckTime = 1000;
    stubTimeMS = 6000; // equality: no refresh
    stubSignedIn = true;
    CHECK(!IsSCCloudAvailable());
    CHECK(cntSignedIn == 0);
    stubTimeMS = 6001; // refresh
    CHECK(IsSCCloudAvailable());
    CHECK(cntSignedIn == 1);
    CHECK(TempSignIn);
    CHECK(NextCheckTime == 6001); // second OS_TimeMS() read
    stubSignedIn = false;
    stubTimeMS = 11001; // 6001+5000 == now: still stale
    CHECK(IsSCCloudAvailable());
    stubTimeMS = 11002;
    CHECK(!IsSCCloudAvailable());
    CHECK(!TempSignIn);

    // IsSCCloudFree.
    Reset();
    CHECK(IsSCCloudFree());
    char buf[8] = "data";
    stubBuffer = buf;
    CHECK(!IsSCCloudFree());

    // SaveSCCloudGameToDisk: nBytes < 1 is a no-op.
    Reset();
    SaveSCCloudGameToDisk(0, buf, 0);
    SaveSCCloudGameToDisk(1, buf, -5);
    CHECK(log_.empty());
    // Slot maps to PcSave slot +6, OSFDA_User/OSFAT_Write.
    SaveSCCloudGameToDisk(1, buf, 4);
    CHECK(lastGenSlot == 7);
    CHECK(lastOpenArea == OSFDA_User);
    CHECK(lastOpenAccess == OSFAT_Write);
    CHECK(lastOpenName == "GTASAsf8.b");
    CHECK(writeBytes.size() == 4 &&
          std::memcmp(writeBytes.data(), "data", 4) == 0);
    CHECK(cntClose == 1);
    // Open failure: no write/close.
    Reset();
    fileOpenFails = true;
    SaveSCCloudGameToDisk(0, buf, 4);
    CHECK(!Contains("OS_FileWrite"));
    CHECK(cntClose == 0);

    // WriteCloudInfo writes all of myCloudSaves.
    Reset();
    myCloudSaves[1].Date[0] = 'X';
    WriteCloudInfo();
    CHECK(lastOpenName == "gtacloudsave.set");
    CHECK(lastOpenAccess == OSFAT_Write);
    CHECK(writeBytes.size() == sizeof(myCloudSaves));
    CHECK(writeBytes[sizeof(cloudMod) + 0x81] == 'X');
    CHECK(cntClose == 1);
    Reset();
    fileOpenFails = true;
    WriteCloudInfo();
    CHECK(writeBytes.empty() && cntClose == 0);

    // AddSCCloudWatch, first call: reads .set, zeroes occupied
    // slots 6/7 only, then watches both files.
    Reset();
    readBytes.assign(sizeof(myCloudSaves), 0x5A);
    CGenericGameStorage::ms_Slots[6] = 1; // occupied
    CGenericGameStorage::ms_Slots[7] = 0; // empty
    AddSCCloudWatch();
    CHECK(lastOpenName == "gtacloudsave.set");
    CHECK(lastOpenAccess == OSFAT_Read);
    CHECK(myCloudSaves[0].IsModified == false); // zeroed
    CHECK(myCloudSaves[0].Path[0] == 0);
    CHECK(static_cast<uint8>(myCloudSaves[1].Path[0]) == 0x5A);
    CHECK(isWatching);
    CHECK(watchNames.size() == 2 &&
          watchNames[0] == "SaveGame0.save" &&
          watchNames[1] == "SaveGame1.save");
    // Second call: no re-read, no re-watch (firstTime/isWatching).
    log_.clear();
    watchNames.clear();
    myCloudSaves[0].Path[0] = 'Q';
    AddSCCloudWatch();
    CHECK(log_.empty());
    CHECK(watchNames.empty());
    CHECK(myCloudSaves[0].Path[0] == 'Q');

    // NewSCCloudSaveAvailable: always false.
    Reset();
    stubFindNull = true;
    CHECK(!NewSCCloudSaveAvailable(0));
    CHECK(CloudSaveState == 9);
    CHECK(lastFindName == "SaveGame0.save");
    // IsModified, state 9, slot 0 -> state 1 + reset.
    stubFindNull = false;
    stubFind.IsModified = true;
    CHECK(!NewSCCloudSaveAvailable(0));
    CHECK(CloudSaveState == 1);
    CHECK(lastReset == "SaveGame0.save");
    // State not 9: no kick.
    log_.clear();
    CHECK(!NewSCCloudSaveAvailable(1));
    CHECK(CloudSaveState == 1);
    CHECK(!Contains("cloudModReset"));
    // Slot 1 from state 9 -> state 6.
    CloudSaveState = 9;
    CHECK(!NewSCCloudSaveAvailable(1));
    CHECK(CloudSaveState == 6);
    CHECK(lastReset == "SaveGame1.save");
    // Not modified, empty Date: nothing.
    Reset();
    stubFindNull = false;
    CHECK(!NewSCCloudSaveAvailable(0));
    CHECK(CloudSaveState == 9);
    // Not modified, same Date: nothing.
    std::strcpy(stubFind.Date, "2026-01-01");
    std::strcpy(myCloudSaves[0].Date, "2026-01-01");
    CHECK(!NewSCCloudSaveAvailable(0));
    CHECK(CloudSaveState == 9);
    // Different Date: kick.
    std::strcpy(stubFind.Date, "2026-01-02");
    CHECK(!NewSCCloudSaveAvailable(0));
    CHECK(CloudSaveState == 1);

    // SaveGameToSCCloud tail-calls cloudStartUpload.
    Reset();
    SaveGameToSCCloud(1, "payload", 7);
    CHECK(uploadName == "SaveGame1.save");
    CHECK(uploadMime == "multipart/form-data");
    CHECK(uploadData == "payload" && uploadSize == 7);

    // OS_ApplicationPreinit.
    Reset();
    stubServiceResult = 0;
    stubJniFunc = reinterpret_cast<void*>(0xBEEF);
    stubDeviceInfo = 3;
    hasTouchScreen = false;
    OS_ApplicationPreinit();
    CHECK(lastServiceCmd == "IsAmazonBuild");
    CHECK(lastServiceArg.empty());
    CHECK(cntSetupDownload == 0);
    CHECK(lastJneFunc == stubJniFunc);
    CHECK(lastDeviceIndex == 1);
    CHECK(hasTouchScreen);
    stubServiceResult = 1;
    stubDeviceInfo = 0;
    OS_ApplicationPreinit();
    CHECK(cntSetupDownload == 1);
    CHECK(!hasTouchScreen);
    stubServiceResult = 2; // bit 0 clear: no download setup
    OS_ApplicationPreinit();
    CHECK(cntSetupDownload == 1);

    // SCCloudSaveStateUpdate: signed out -> nothing at all.
    Reset();
    FreezeSignIn(false);
    CloudSaveState = 0;
    SCCloudSaveStateUpdate();
    CHECK(CloudSaveState == 0);
    CHECK(cntScmain == 0);

    // State 0 -> 1, scmainUpdate runs.
    FreezeSignIn(true);
    SCCloudSaveStateUpdate();
    CHECK(CloudSaveState == 1);
    CHECK(cntScmain == 1);

    // State 1: download start refused stays, accepted -> 2.
    stubStartDownload = false;
    SCCloudSaveStateUpdate();
    CHECK(CloudSaveState == 1);
    CHECK(lastDownload == "SaveGame0.save");
    stubStartDownload = true;
    SCCloudSaveStateUpdate();
    CHECK(CloudSaveState == 2);

    // State 2 busy stays; null buffer -> 9, no free/check-mod.
    stubBusy = true;
    SCCloudSaveStateUpdate();
    CHECK(CloudSaveState == 2);
    stubBusy = false;
    stubBuffer = nullptr;
    log_.clear();
    SCCloudSaveStateUpdate();
    CHECK(CloudSaveState == 9);
    CHECK(cntGetFree == 0 && !Contains("cloudStartCheckMod"));

    // State 2 success: save to disk slot 0, free, check-mod, -> 4.
    // cloudGetBufferPtr is called twice (quirk).
    Reset();
    FreezeSignIn(true);
    CloudSaveState = 2;
    stubBuffer = buf;
    stubBufferLen = 4;
    SCCloudSaveStateUpdate();
    CHECK(CloudSaveState == 4);
    CHECK(cntBufferPtr == 2);
    CHECK(cntBufferLen == 1);
    CHECK(lastGenSlot == 6);
    CHECK(writeBytes.size() == 4);
    CHECK(cntGetFree == 1);
    CHECK(lastCheckMod == "SaveGame0.save");

    // State 3: busy stays, else check-mod -> 4.
    CloudSaveState = 3;
    stubBusy = true;
    SCCloudSaveStateUpdate();
    CHECK(CloudSaveState == 3);
    stubBusy = false;
    SCCloudSaveStateUpdate();
    CHECK(CloudSaveState == 4);

    // State 4, find null: still advances to 5, no copy/populate.
    stubFindNull = true;
    log_.clear();
    SCCloudSaveStateUpdate();
    CHECK(CloudSaveState == 5);
    CHECK(cntPopulate == 0);
    // State 4, found: copy + WriteCloudInfo + Populate -> 5.
    CloudSaveState = 4;
    stubFindNull = false;
    std::strcpy(stubFind.Path, "SaveGame0.save");
    std::strcpy(stubFind.Date, "2026-02-02");
    SCCloudSaveStateUpdate();
    CHECK(CloudSaveState == 5);
    CHECK(std::strcmp(myCloudSaves[0].Date, "2026-02-02") == 0);
    CHECK(lastOpenName == "gtacloudsave.set");
    CHECK(cntPopulate == 1);

    // States 5..8 mirror for slot 1.
    stubStartDownload = true;
    SCCloudSaveStateUpdate(); // 5 -> 6
    CHECK(CloudSaveState == 6);
    CHECK(lastDownload == "SaveGame1.save");
    stubBuffer = buf;
    stubBufferLen = 4;
    SCCloudSaveStateUpdate(); // 6 -> 8
    CHECK(CloudSaveState == 8);
    CHECK(lastGenSlot == 7);
    CHECK(lastCheckMod == "SaveGame1.save");
    CloudSaveState = 7;
    stubBusy = true;
    SCCloudSaveStateUpdate();
    CHECK(CloudSaveState == 7);
    stubBusy = false;
    SCCloudSaveStateUpdate(); // 7 -> 8
    CHECK(CloudSaveState == 8);
    // State 8, find null -> 9 without populate.
    stubFindNull = true;
    cntPopulate = 0;
    SCCloudSaveStateUpdate();
    CHECK(CloudSaveState == 9);
    CHECK(cntPopulate == 0);
    // State 8, found: copy into slot 1 + write + populate -> 9.
    CloudSaveState = 8;
    stubFindNull = false;
    std::strcpy(stubFind.Date, "2026-03-03");
    SCCloudSaveStateUpdate();
    CHECK(CloudSaveState == 9);
    CHECK(std::strcmp(myCloudSaves[1].Date, "2026-03-03") == 0);
    CHECK(cntPopulate == 1);
    // State 6 null buffer -> 9.
    CloudSaveState = 6;
    stubBuffer = nullptr;
    SCCloudSaveStateUpdate();
    CHECK(CloudSaveState == 9);
    // States 9 and above idle (but scmainUpdate still runs).
    CloudSaveState = 10;
    int before = cntScmain;
    SCCloudSaveStateUpdate();
    CHECK(CloudSaveState == 10);
    CHECK(cntScmain == before + 1);

    // UpdateCloudSaves: kicks 9 -> 1 once, then the 30 ms
    // throttle (real gettimeofday) blocks an immediate re-kick.
    Reset();
    FreezeSignIn(true);
    CloudSaveState = 9;
    stubBuffer = nullptr;
    UpdateCloudSaves();
    CHECK(CloudSaveState == 1);
    CloudSaveState = 9;
    UpdateCloudSaves();
    CHECK(CloudSaveState == 9); // throttled: lastUpdateCheck set

    if (failures == 0)
        std::printf("all cloud saves free tests passed\n");
    return failures ? 1 : 0;
}
