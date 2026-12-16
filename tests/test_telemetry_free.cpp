// Host tests for TelemetryFree
// (source/game/HUD/TelemetryFree.cpp, 15 free functions of
// FrontEnd/Telemetry.cpp).
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 -Isource
//       tests/test_telemetry_free.cpp
//       source/game/HUD/TelemetryFree.cpp
//       -o /tmp/test_telemetry_free
// Stubs for already-reversed symbols (CStats, CTimer,
// CFileMgr::ReadBytes, MobileSettings::settings,
// Telemetry::SendTelemetry) are weak out-of-line definitions;
// the not-yet-reversed/platform externals
// (IsProfileStatsBusy, ProfileStatsSend, IsSCSignedIn,
// OS_TimeMS, OS_File*) are strong test doubles. No
// libc/libm/std/new/delete/vtable/typeinfo stubs
// (gettimeofday is the real one).
#undef NDEBUG
#include "../source/game/HUD/TelemetryFree.h"

#include "../source/game/Core/FileMgr.h"
#include "../source/game/Core/Stats.h"
#include "../source/game/Core/Timer.h"
#include "../source/game/HUD/MobileSettings.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <sys/time.h>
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
static bool busy = false;
static bool scSignedIn = false;
static int32 osTimeMs = 0;
static int cntOsTimeMs = 0;
static int cntSendTelemetry = 0;
static int cntProfileSend = 0;
static const char* lastProfileData = nullptr;
static int32 lastProfileLength = -1;
static float percentage = 0.0f;
static float statValues[512] = {};
static uint8 missionAttempted[100] = {};

// fake file: one open handle (the address of fileToken)
static int fileToken = 0;
static int32 openResult = 0;
static std::string lastOpenName;
static int32 lastOpenArea = -1, lastOpenAccess = -1;
static int cntClose = 0;
static std::vector<uint8> writeBuf;
static std::vector<uint8> readBuf;
static size_t readPos = 0;
static int cntReadBytes = 0;

static void AppendI32(std::vector<uint8>& buf, int32 v) {
    const uint8* p = reinterpret_cast<const uint8*>(&v);
    buf.insert(buf.end(), p, p + 4);
}
static int32 ReadI32(const std::vector<uint8>& buf, size_t off) {
    int32 v;
    std::memcpy(&v, buf.data() + off, 4);
    return v;
}
static long long ReadI64(const std::vector<uint8>& buf, size_t off) {
    long long v;
    std::memcpy(&v, buf.data() + off, 8);
    return v;
}

// ---- weak stubs for already-reversed symbols -------------------------------
WEAK float CStats::GetPercentageProgress() { return percentage; }
WEAK float CStats::GetStatValue(uint16 stat) {
    return stat < 512 ? statValues[stat] : 0.0f;
}
WEAK uint8 CStats::GetTimesMissionAttempted(uint8 mission) {
    return mission < 100 ? missionAttempted[mission] : 0;
}
WEAK uint32 CTimer::m_snTimeInMilliseconds = 0;
WEAK MobileSettings::Setting MobileSettings::settings[MS_MAX];
WEAK int32 CFileMgr::ReadBytes(unsigned long long /*file*/,
                               char* buf, int32 size) {
    cntReadBytes++;
    int32 n = 0;
    while (n < size && readPos < readBuf.size())
        buf[n++] = static_cast<char>(readBuf[readPos++]);
    return n;
}
WEAK void Telemetry::SendTelemetry() { cntSendTelemetry++; }

// ---- strong doubles for not-yet-reversed externals -------------------------
extern "C" bool IsProfileStatsBusy() { return busy; }
void ProfileStatsSend(const char* data, int32 length) {
    cntProfileSend++;
    lastProfileData = data;
    lastProfileLength = length;
}
bool IsSCSignedIn() { return scSignedIn; }
int32 OS_TimeMS() {
    cntOsTimeMs++;
    return osTimeMs;
}
int32 OS_FileOpen(OSFileDataArea area, void** file,
                  const char* name, OSFileAccessType access) {
    lastOpenArea = area;
    lastOpenAccess = access;
    lastOpenName = name;
    *file = &fileToken;
    return openResult;
}
int32 OS_FileRead(void* /*file*/, void* data, int32 size) {
    int32 n = 0;
    uint8* out = static_cast<uint8*>(data);
    while (n < size && readPos < readBuf.size())
        out[n++] = readBuf[readPos++];
    return n;
}
int32 OS_FileWrite(void* /*file*/, const void* data, int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
    writeBuf.insert(writeBuf.end(), p, p + size);
    return size;
}
int32 OS_FileClose(void* /*file*/) {
    cntClose++;
    return 0;
}

// ---- helpers ---------------------------------------------------------------
static long long RealNowMs() {
    timeval tv;
    gettimeofday(&tv, nullptr);
    return static_cast<long long>(tv.tv_sec) * 1000;
}
static void ResetFile() {
    openResult = 0;
    cntClose = 0;
    cntReadBytes = 0;
    writeBuf.clear();
    readBuf.clear();
    readPos = 0;
}
// Check one 9-byte big-endian record at statValue+off.
static void CheckRecord(size_t off, int32 id, int32 type,
                        int32 value) {
    const uint8* p =
        reinterpret_cast<const uint8*>(statValue) + off;
    const int32 gotId = (p[0] << 24) | (p[1] << 16) |
                        (p[2] << 8) | p[3];
    const int32 gotValue = (p[5] << 24) | (p[6] << 16) |
                           (p[7] << 8) | p[8];
    if (gotId != id || p[4] != type || gotValue != value)
        std::printf("  record@%zu got id=%d type=%d value=%d, "
                    "want id=%d type=%d value=%d\n",
                    off, gotId, p[4], gotValue, id, type, value);
    CHECK(gotId == id);
    CHECK(p[4] == type);
    CHECK(gotValue == value);
}

int main() {
    // ---- InitProfileData ----------------------------------------------
    std::memset(ProfileData, 0, sizeof(ProfileData));
    ProfileData[0].index = 7;
    ProfileData[145].type = TeleSetting;
    ProfileData[145].lastValue = 99;
    ProfileData[145].index = 5;
    ProfileData[364].id = 1234;
    ProfileData[364].lastValue = 77;
    firstStartTime = 424242;
    baseID = 10;
    InitProfileData();
    CHECK(firstStartTime == 424242); // preset: clock not read
    CHECK(ProfileData[0].type == TeleStat &&
          ProfileData[0].id == 10 &&
          ProfileData[0].index == 7); // index untouched
    CHECK(ProfileData[2].type == TeleStat &&
          ProfileData[2].id == 12);
    CHECK(ProfileData[3].type == TeleMenu &&
          ProfileData[3].id == 13);
    CHECK(ProfileData[29].type == TeleMenu &&
          ProfileData[29].id == 39);
    CHECK(ProfileData[30].type == TeleSetting &&
          ProfileData[30].id == 40);
    CHECK(ProfileData[62].type == TeleSetting &&
          ProfileData[62].id == 72);
    CHECK(ProfileData[63].type == TeleStatFloat &&
          ProfileData[63].id == 73);
    CHECK(ProfileData[144].type == TeleStatFloat &&
          ProfileData[144].id == 154);
    CHECK(ProfileData[145].id == -1 &&
          ProfileData[145].type == TeleSetting &&
          ProfileData[145].lastValue == 99 &&
          ProfileData[145].index == 5); // id only (quirk)
    CHECK(ProfileData[182].id == -1);
    CHECK(ProfileData[183].type == TeleStat &&
          ProfileData[183].id == 10 + 145);
    CHECK(ProfileData[363].type == TeleStat &&
          ProfileData[363].id == 10 + 325);
    CHECK(ProfileData[364].id == 1234 &&
          ProfileData[364].lastValue == 77); // untouched
    CHECK(ProfileData[405].id == 0);
    firstStartTime = 0;
    InitProfileData();
    CHECK(firstStartTime <= RealNowMs() &&
          firstStartTime > RealNowMs() - 5000);

    // ---- DoProfileStats -----------------------------------------------
    baseID = 1;
    InitProfileData();
    std::memset(MenuCounts, 0, sizeof(MenuCounts));
    std::memset(MobileSettings::settings, 0,
                sizeof(MobileSettings::settings));
    std::memset(statValues, 0, sizeof(statValues));
    std::memset(missionAttempted, 0, sizeof(missionAttempted));
    percentage = 0.5f;                    // -> 50
    CTimer::m_snTimeInMilliseconds = 123456; // -> 123
    missionAttempted[0] = 255;
    missionAttempted[1] = 255;
    missionAttempted[2] = 254; // not counted (quirk)
    missionAttempted[3] = 1;   // not counted
    MenuCounts[0] = 7;         // entry 3, id 4
    MobileSettings::settings[0].value = 9;  // entry 30, id 31
    MobileSettings::settings[32].value = 11; // entry 62, id 63
    statValues[0] = 3.9f;   // entry 63, type 3, -> 3
    statValues[81] = -2.5f; // entry 144, type 3, -> -2
    statValues[120] = 5.0f; // entry 183, type 4
    statValues[300] = 6.0f; // entry 363, type 4
    busy = false;
    cntProfileSend = 0;
    DoProfileStats();
    CHECK(cntProfileSend == 1);
    CHECK(lastProfileData == statValue);
    CHECK(statValueLength == 90); // 10 records
    CHECK(lastProfileLength == statValueLength);
    CheckRecord(0, 1, 4, 50);
    CheckRecord(9, 2, 4, 123);
    CheckRecord(18, 3, 4, 2);
    CheckRecord(27, 4, 4, 7);
    CheckRecord(36, 31, 4, 9);
    CheckRecord(45, 63, 4, 11);
    CheckRecord(54, 64, 3, 3);
    CheckRecord(63, 145, 3, -2);
    CheckRecord(72, 146, 4, 5);
    // entry 363 is the 10th record
    CheckRecord(81, 326, 4, 6);
    CHECK(ProfileData[63].lastValuef == 3.9f);
    // No changes: length reset, nothing sent.
    DoProfileStats();
    CHECK(statValueLength == 0);
    CHECK(cntProfileSend == 1);
    // Busy: early return, length untouched.
    statValueLength = 77;
    busy = true;
    DoProfileStats();
    CHECK(statValueLength == 77);
    CHECK(cntProfileSend == 1);
    busy = false;

    // ---- UpdateTelemetry timing ---------------------------------------
    DelayBetweenProfilestats = 600;
    DelayBetweenSends = 100;
    OneTimeSend = 1500;
    cntSendTelemetry = 0;
    cntOsTimeMs = 0;
    // Busy: OS_TimeMS not even read.
    busy = true;
    UpdateTelemetry();
    CHECK(cntOsTimeMs == 0);
    busy = false;
    // Profile due: DoProfileStats runs, only its stamp moves.
    InitProfileData();
    MenuCounts[0] = 42; // force a profile record
    lastUpdateProfilestatsTime = 1000;
    lastUpdateTime = 1111;
    osTimeMs = 2000;
    cntProfileSend = 0;
    UpdateTelemetry();
    CHECK(cntProfileSend == 1);
    CHECK(lastUpdateProfilestatsTime == 2000);
    CHECK(lastUpdateTime == 1111);
    CHECK(cntSendTelemetry == 0);
    // lastUpdateTime==0 sends immediately.
    lastUpdateTime = 0;
    osTimeMs = 2100;
    UpdateTelemetry();
    CHECK(cntSendTelemetry == 1);
    CHECK(lastUpdateTime == 2100);
    CHECK(lastUpdateProfilestatsTime == 2000);
    // DelayBetweenSends elapsed.
    lastUpdateTime = 1000;
    osTimeMs = 1200; // 1000+100 < 1200, profile not due
    UpdateTelemetry();
    CHECK(cntSendTelemetry == 2);
    CHECK(lastUpdateTime == 1200);
    // One-time send window crossed.
    DelayBetweenSends = 100000;
    lastUpdateTime = 1000;
    osTimeMs = 1600; // > OneTimeSend, last < OneTimeSend
    UpdateTelemetry();
    CHECK(cntSendTelemetry == 3);
    CHECK(lastUpdateTime == 1600);
    // Nothing due.
    lastUpdateTime = 1000;
    osTimeMs = 1400;
    UpdateTelemetry();
    CHECK(cntSendTelemetry == 3);
    CHECK(lastUpdateTime == 1000);

    // ---- updateUsage ----------------------------------------------------
    // First call: static lastTime is 0, so usage is skipped
    // but lastTime is stamped.
    busy = true; // keep timing paths out
    currentDayindex = -1;
    updateUsage(false);
    CHECK(currentDayindex == -1);
    // Second call: day rollover resets today's counters.
    timeval tv;
    gettimeofday(&tv, nullptr);
    const int32 today =
        static_cast<int32>((tv.tv_sec / 86400) % 30);
    DailyUse[today] = 55;
    TimeInBackground[today] = 66;
    updateUsage(true);
    CHECK(currentDayindex == today);
    CHECK(DailyUse[today] == 0);
    CHECK(TimeInBackground[today] == 0); // +0 elapsed minutes
    busy = false;

    // ---- EnterGameFromSC ------------------------------------------------
    lastUpdateTime = 999;
    scSignedIn = false;
    EnterGameFromSC();
    CHECK(lastUpdateTime == 999);
    scSignedIn = true;
    EnterGameFromSC();
    CHECK(lastUpdateTime == 0);

    // ---- Menu stats -----------------------------------------------------
    ClearMenuStats();
    isDirty = false;
    AddMenuStat(eOptions, 3);
    AddMenuStat(eOptions, 2);
    AddMenuStat(eRedefineControlsRestoreDefaults, 1);
    CHECK(MenuCounts[eOptions] == 5);
    CHECK(MenuCounts[26] == 1);
    CHECK(isDirty);
    // SaveMenuStats wipes before writing (quirk).
    ResetFile();
    SaveMenuStats(&fileToken);
    CHECK(writeBuf.size() == 4 + 108);
    CHECK(ReadI32(writeBuf, 0) == 27);
    CHECK(ReadI32(writeBuf, 4 + eOptions * 4) == 0);
    CHECK(MenuCounts[eOptions] == 0);
    // LoadMenuStats: memset, then count entries.
    ResetFile();
    MenuCounts[5] = 123;
    AppendI32(readBuf, 3);
    AppendI32(readBuf, 10);
    AppendI32(readBuf, 20);
    AppendI32(readBuf, 30);
    LoadMenuStats(&fileToken);
    CHECK(MenuCounts[0] == 10 && MenuCounts[1] == 20 &&
          MenuCounts[2] == 30 && MenuCounts[3] == 0 &&
          MenuCounts[5] == 0);
    LoadMenuValues(&fileToken); // empty
    LoadOtherData(&fileToken);  // empty

    // ---- SaveUsage / LoadUsage ------------------------------------------
    firstStartTime = 111222333444LL;
    currentDayindex = 9;
    for (int i = 0; i < 30; i++) {
        DailyUse[i] = 100 + i;
        TimeInBackground[i] = 200 + i;
    }
    ResetFile();
    SaveUsage(&fileToken);
    CHECK(writeBuf.size() == 6 + 8 + 8 + 4 + 120 + 120);
    CHECK(std::memcmp(writeBuf.data(), "Usage\0", 6) == 0);
    CHECK(ReadI64(writeBuf, 6) <= RealNowMs() &&
          ReadI64(writeBuf, 6) > RealNowMs() - 5000);
    CHECK(ReadI64(writeBuf, 14) == 111222333444LL);
    CHECK(ReadI32(writeBuf, 22) == 9);
    CHECK(ReadI32(writeBuf, 26) == 100);
    CHECK(ReadI32(writeBuf, 26 + 116) == 129);
    CHECK(ReadI32(writeBuf, 146) == 200);
    // Load reads only 28 bytes of each array (quirk).
    readBuf = writeBuf;
    readPos = 0;
    firstStartTime = 0;
    currentDayindex = -1;
    for (int i = 0; i < 30; i++)
        DailyUse[i] = TimeInBackground[i] = 99;
    cntReadBytes = 0;
    LoadUsage(&fileToken);
    CHECK(cntReadBytes == 1); // header via CFileMgr::ReadBytes
    CHECK(firstStartTime == 111222333444LL);
    CHECK(currentDayindex == 9);
    CHECK(DailyUse[0] == 100 && DailyUse[6] == 106 &&
          DailyUse[7] == 99 && DailyUse[29] == 99);
    // Sequential reads: TimeInBackground gets DailyUse[7..13]
    // from the file, not its own saved values (quirk).
    CHECK(TimeInBackground[0] == 107 &&
          TimeInBackground[6] == 113 &&
          TimeInBackground[7] == 99);

    // ---- SaveTelemetry / LoadTelemetry round trip -----------------------
    lastUpdateTime = 555;
    isDirty = true;
    MenuCounts[0] = 8;
    ResetFile();
    SaveTelemetry();
    CHECK(lastOpenArea == OSFDA_User);
    CHECK(lastOpenAccess == OSFAT_Write);
    CHECK(lastOpenName == "gtasatelem.set");
    CHECK(cntClose == 1);
    CHECK(!isDirty);
    CHECK(writeBuf.size() ==
          10 + 4 + (4 + 108) + (6 + 8 + 8 + 4 + 120 + 120));
    CHECK(std::memcmp(writeBuf.data(), "telemv001\0", 10) == 0);
    CHECK(ReadI32(writeBuf, 10) == 555);
    CHECK(MenuCounts[0] == 0); // wiped by SaveMenuStats
    // Load it back.
    readBuf = writeBuf;
    readPos = 0;
    cntClose = 0;
    lastUpdateTime = 0;
    firstStartTime = 0;
    LoadTelemetry();
    CHECK(lastOpenAccess == OSFAT_Read);
    CHECK(cntClose == 1);
    CHECK(lastUpdateTime == 555);
    CHECK(firstStartTime == 111222333444LL);
    CHECK(currentDayindex == 9);
    // Open failure: nothing written, isDirty kept.
    ResetFile();
    openResult = 1;
    isDirty = true;
    SaveTelemetry();
    CHECK(writeBuf.empty());
    CHECK(isDirty);
    CHECK(cntClose == 0);
    LoadTelemetry();
    CHECK(cntClose == 0);
    // Old "telemetry" header: MenuCounts only, no memset.
    ResetFile();
    const char oldHeader[10] = "telemetry";
    readBuf.insert(readBuf.end(), oldHeader, oldHeader + 10);
    AppendI32(readBuf, 2);
    AppendI32(readBuf, 31);
    AppendI32(readBuf, 32);
    MenuCounts[2] = 77;
    lastUpdateTime = 444;
    LoadTelemetry();
    CHECK(MenuCounts[0] == 31 && MenuCounts[1] == 32 &&
          MenuCounts[2] == 77); // not cleared (quirk)
    CHECK(lastUpdateTime == 444);
    CHECK(cntClose == 1);
    // Unknown header: return without closing (quirk).
    ResetFile();
    const char badHeader[10] = "bogus\0\0\0\0";
    readBuf.insert(readBuf.end(), badHeader, badHeader + 10);
    LoadTelemetry();
    CHECK(cntClose == 0);

    if (failures == 0)
        std::printf("test_telemetry_free: all checks passed\n");
    return failures != 0;
}
