// TelemetryFree — the 15 not-yet-reversed free functions of
// FrontEnd/Telemetry.cpp (0x36B1E4..0x36C1B8), reversed from
// the arm64 disassembly + DWARF of the locked target
// (SHA-256 12527bfd...). NOT verified on device. Claims
// TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI):
// - InitProfileData never writes stProfileData.index, and
//   entries 145..182 get only id=-1 (type/lastValue keep
//   whatever they had); entries 364..405 are untouched.
//   DoProfileStats still iterates all 406 and skips
//   145..182 and 364..405 by unsigned range checks, and
//   dispatches on array index, never on the type field.
// - DoProfileStats mission count (entry 2) counts missions
//   whose GetTimesMissionAttempted low byte is 0xFF exactly
//   (bics 0xFF & ~ret == 0), not merely nonzero.
// - Float stats are compared as float (NaN re-emits every
//   call) but sent truncated to int; record type byte is 3
//   for entries 63..144 (TeleStatFloat) and 4 elsewhere.
//   No bounds check on statValue (max 406*9 bytes anyway).
// - updateUsage/UpdateTelemetry: the profile-stats path
//   updates only lastUpdateProfilestatsTime, the send path
//   only lastUpdateTime; all time compares are unsigned
//   32-bit, and lastUpdateTime==0 sends immediately via
//   (lastUpdateTime-1) >= now. updateUsage still stamps
//   its static lastTime when IsProfileStatsBusy.
// - SaveMenuStats memsets MenuCounts to zero BEFORE writing
//   it (so the file always gets 27 zeros and the counts are
//   lost); LoadMenuStats reads count*4 bytes with no clamp
//   against MenuCounts[27].
// - SaveUsage writes DailyUse/TimeInBackground as 120 bytes
//   each but LoadUsage reads only 28 bytes each (7 entries),
//   so sequentially TimeInBackground is loaded from the
//   saved DailyUse[7..13] bytes, never its own;
//   LoadUsage reads its 6-byte header via
//   CFileMgr::ReadBytes (everything else OS_FileRead) and
//   never checks it, and the "now" it reads is discarded.
// - LoadTelemetry: an unrecognised header returns WITHOUT
//   closing the file; the old "telemetry" header loads only
//   MenuCounts (no memset, no lastUpdateTime/usage).
//   SaveTelemetry clears isDirty only after a successful
//   open+write+close.
// - gettimeofday tv_usec is never used; "now" is whole
//   seconds * 1000 everywhere (cf. Telemetry.cpp).
#include "TelemetryFree.h"

#include "MobileSettings.h"   // MobileSettings::settings
#include "../Core/FileMgr.h"  // CFileMgr::ReadBytes
#include "../Core/Stats.h"    // CStats::*
#include "../Core/Timer.h"    // CTimer::m_snTimeInMilliseconds

#include <cstring>
#include <sys/time.h>

// Globals (initial values from .data, TERAMATI).
long long firstStartTime = 0;
stProfileData ProfileData[406] = {};
int32 baseID = 1;
char statValue[65536] = {};
int32 statValueLength = 0;
int32 DailyUse[30] = {};
int32 TimeInBackground[30] = {};
int32 currentDayindex = 0;
char strforjson[5120] = {};
uint32 DelayBetweenSends = 7200000;
uint32 OneTimeSend = 900000;
uint32 lastUpdateTime = 0;
uint32 lastUpdateProfilestatsTime = 0;
uint32 DelayBetweenProfilestats = 600000;
int32 MenuCounts[27] = {};
bool isDirty = false;
char* telemFileName = const_cast<char*>("gtasatelem.set");
char teleheader[10] = "telemv001";

namespace {

long long NowMs() {
    timeval tv;
    gettimeofday(&tv, nullptr);
    return static_cast<long long>(tv.tv_sec) * 1000;
}

// One 9-byte record: big-endian id, type byte, big-endian
// value (TERAMATI byte stores in every emit path).
void Emit(int32 id, uint8 type, int32 value) {
    char* out = statValue + statValueLength;
    const uint32 uid = static_cast<uint32>(id);
    const uint32 uvalue = static_cast<uint32>(value);
    out[0] = static_cast<char>(uid >> 24);
    out[1] = static_cast<char>(uid >> 16);
    out[2] = static_cast<char>(uid >> 8);
    out[3] = static_cast<char>(uid);
    out[4] = static_cast<char>(type);
    out[5] = static_cast<char>(uvalue >> 24);
    out[6] = static_cast<char>(uvalue >> 16);
    out[7] = static_cast<char>(uvalue >> 8);
    out[8] = static_cast<char>(uvalue);
    statValueLength += 9;
}

void EmitInt(stProfileData& entry, int32 value) {
    if (value == entry.lastValue)
        return;
    entry.lastValue = value;
    Emit(entry.id, 4, value);
}

void EmitFloat(stProfileData& entry, float value, uint8 type) {
    if (value == entry.lastValuef)
        return;
    entry.lastValuef = value;
    Emit(entry.id, type, static_cast<int32>(value));
}

// Shared tail of updateUsage/UpdateTelemetry (inlined in
// both in the original; observable behaviour identical).
// Caller has already checked IsProfileStatsBusy and read
// OS_TimeMS into now.
void CheckProfileAndSend(uint32 now) {
    if (lastUpdateProfilestatsTime + DelayBetweenProfilestats <
        now) {
        DoProfileStats();
        lastUpdateProfilestatsTime = now;
        return;
    }
    if (lastUpdateTime - 1 >= now ||
        lastUpdateTime + DelayBetweenSends < now ||
        (now > OneTimeSend && lastUpdateTime < OneTimeSend)) {
        Telemetry::SendTelemetry();
        lastUpdateTime = now;
    }
}

} // namespace

// FrontEnd/Telemetry.cpp:51
void InitProfileData() {
    if (firstStartTime == 0)
        firstStartTime = NowMs();

    // Entries 0..2: TeleStat (percentage / time / missions).
    for (int32 i = 0; i < 3; i++) {
        ProfileData[i].type = TeleStat;
        ProfileData[i].id = baseID + i;
        ProfileData[i].lastValue = 0;
    }
    // Entries 3..29: TeleMenu.
    for (int32 i = 3; i < 30; i++) {
        ProfileData[i].type = TeleMenu;
        ProfileData[i].id = baseID + i;
        ProfileData[i].lastValue = 0;
    }
    // Entries 30..62: TeleSetting.
    for (int32 i = 30; i < 63; i++) {
        ProfileData[i].type = TeleSetting;
        ProfileData[i].id = baseID + i;
        ProfileData[i].lastValue = 0;
    }
    // Entries 63..144: TeleStatFloat (stats 0..81).
    for (int32 i = 63; i < 145; i++) {
        ProfileData[i].type = TeleStatFloat;
        ProfileData[i].id = baseID + i;
        ProfileData[i].lastValue = 0;
    }
    // Entries 145..182: disabled, id only (quirk).
    for (int32 i = 145; i < 183; i++)
        ProfileData[i].id = -1;
    // Entries 183..363: TeleStat (stats 120..300), ids
    // continue from baseID+145.
    for (int32 i = 183; i < 364; i++) {
        ProfileData[i].type = TeleStat;
        ProfileData[i].id = baseID + 145 + (i - 183);
        ProfileData[i].lastValue = 0;
    }
    // Entries 364..405 untouched (quirk).
}

// FrontEnd/Telemetry.cpp:133
void DoProfileStats() {
    if (IsProfileStatsBusy())
        return;
    statValueLength = 0;

    for (int32 i = 0; i < 406; i++) {
        stProfileData& entry = ProfileData[i];
        if (i == 0) {
            EmitInt(entry, static_cast<int32>(
                               CStats::GetPercentageProgress() *
                               100.0f));
        } else if (i == 1) {
            EmitInt(entry, static_cast<int32>(
                               CTimer::m_snTimeInMilliseconds /
                               1000));
        } else if (i == 2) {
            int32 count = 0;
            for (int32 mission = 0; mission < 100; mission++) {
                if ((CStats::GetTimesMissionAttempted(
                         static_cast<uint8>(mission)) &
                     0xFF) == 0xFF)
                    count++;
            }
            EmitInt(entry, count);
        } else if (i <= 29) {
            EmitInt(entry, MenuCounts[i - 3]);
        } else if (i <= 62) {
            EmitInt(entry,
                    MobileSettings::settings[i - 30].value);
        } else if (i <= 144) {
            EmitFloat(entry,
                      CStats::GetStatValue(
                          static_cast<uint16>(i - 63)),
                      3);
        } else if (i >= 183 && i <= 363) {
            EmitFloat(entry,
                      CStats::GetStatValue(
                          static_cast<uint16>(i - 63)),
                      4);
        }
        // 145..182 and 364..405 skipped (quirk).
    }

    if (statValueLength > 0)
        ProfileStatsSend(statValue, statValueLength);
}

// FrontEnd/Telemetry.cpp:196
void updateUsage(bool inBackground) {
    // Function-local static (nm _ZZ11updateUsagebE8lastTime,
    // 0x8D0BF0, 8 bytes, TERAMATI).
    static long long lastTime = 0;

    timeval tv;
    gettimeofday(&tv, nullptr);
    const long long nowMs =
        static_cast<long long>(tv.tv_sec) * 1000;

    if (lastTime != 0) {
        const long long dayIndex =
            (static_cast<long long>(tv.tv_sec) / 86400) % 30;
        if (currentDayindex != dayIndex) {
            DailyUse[dayIndex] = 0;
            currentDayindex = static_cast<int32>(dayIndex);
            TimeInBackground[dayIndex] = 0;
        }
        int32& target = inBackground
                            ? TimeInBackground[dayIndex]
                            : DailyUse[dayIndex];
        target += static_cast<int32>((nowMs - lastTime) / 60000);

        if (!IsProfileStatsBusy())
            CheckProfileAndSend(
                static_cast<uint32>(OS_TimeMS()));
    }
    lastTime = nowMs;
}

// FrontEnd/Telemetry.cpp:301
void UpdateTelemetry() {
    if (IsProfileStatsBusy())
        return;
    CheckProfileAndSend(static_cast<uint32>(OS_TimeMS()));
}

// FrontEnd/Telemetry.cpp:292
void EnterGameFromSC() {
    if (IsSCSignedIn())
        lastUpdateTime = 0;
}

// FrontEnd/Telemetry.cpp:368
void AddMenuStat(MenuStat stat, int32 count) {
    const int32 value = MenuCounts[stat] + count; // no
    isDirty = true; // bounds check; dirty stored first
    MenuCounts[stat] = value; // (TERAMATI order)
}

// FrontEnd/Telemetry.cpp:375
void ClearMenuStats() {
    std::memset(MenuCounts, 0, sizeof(MenuCounts));
}

// FrontEnd/Telemetry.cpp:384
void SaveMenuStats(void* file) {
    ClearMenuStats(); // inlined memset in the original; the
                      // counts are wiped before writing
                      // (quirk, TERAMATI)
    int32 count = eMenuStatMax; // 27
    OS_FileWrite(file, &count, 4);
    OS_FileWrite(file, MenuCounts, sizeof(MenuCounts));
}

// FrontEnd/Telemetry.cpp:393
void LoadMenuStats(void* file) {
    ClearMenuStats();
    int32 count = eMenuStatMax;
    OS_FileRead(file, &count, 4);
    // No clamp: count > 27 overflows MenuCounts (quirk).
    OS_FileRead(file, MenuCounts, count * 4);
}

// FrontEnd/Telemetry.cpp:402
void LoadMenuValues(void* /*file*/) {}

// FrontEnd/Telemetry.cpp:406
void LoadOtherData(void* /*file*/) {}

// FrontEnd/Telemetry.cpp:411
void SaveUsage(void* file) {
    OS_FileWrite(file, "Usage", 6); // includes the NUL
    long long nowMs = NowMs();
    OS_FileWrite(file, &nowMs, 8);
    OS_FileWrite(file, &firstStartTime, 8);
    OS_FileWrite(file, &currentDayindex, 4);
    OS_FileWrite(file, DailyUse, sizeof(DailyUse));       // 120
    OS_FileWrite(file, TimeInBackground,
                 sizeof(TimeInBackground));               // 120
}

// FrontEnd/Telemetry.cpp:423
void LoadUsage(void* file) {
    char header[6];
    // ReadBytes, not OS_FileRead, and never checked (quirk).
    CFileMgr::ReadBytes(
        static_cast<unsigned long long>(
            reinterpret_cast<uintptr_t>(file)),
        header, 6);
    long long nowMs = NowMs(); // overwritten below, discarded
    OS_FileRead(file, &nowMs, 8);
    OS_FileRead(file, &firstStartTime, 8);
    OS_FileRead(file, &currentDayindex, 4);
    OS_FileRead(file, DailyUse, 28);        // 7 entries only
    OS_FileRead(file, TimeInBackground, 28); // (quirk)
}

// FrontEnd/Telemetry.cpp:437
void SaveTelemetry() {
    void* file = nullptr;
    if (OS_FileOpen(OSFDA_User, &file, telemFileName,
                    OSFAT_Write) != 0)
        return;
    OS_FileWrite(file, teleheader, sizeof(teleheader)); // 10
    OS_FileWrite(file, &lastUpdateTime, 4);
    SaveMenuStats(file); // inlined in the original
    SaveUsage(file);     // inlined in the original
    OS_FileClose(file);
    isDirty = false;
}

// FrontEnd/Telemetry.cpp:453
void LoadTelemetry() {
    void* file = nullptr;
    if (OS_FileOpen(OSFDA_User, &file, telemFileName,
                    OSFAT_Read) != 0)
        return;
    char header[10];
    OS_FileRead(file, header, sizeof(header));
    if (std::strcmp(header, "telemetry") == 0) {
        // Old format: MenuCounts only, no memset (quirk).
        int32 count = eMenuStatMax;
        OS_FileRead(file, &count, 4);
        OS_FileRead(file, MenuCounts, count * 4);
        OS_FileClose(file);
        return;
    }
    if (std::strncmp(header, "telemv", 6) != 0)
        return; // file left open (quirk)
    OS_FileRead(file, &lastUpdateTime, 4);
    LoadMenuStats(file); // inlined in the original
    LoadUsage(file);     // inlined in the original
    OS_FileClose(file);
}
