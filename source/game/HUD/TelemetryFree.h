#pragma once

#include "Telemetry.h" // Telemetry (canonical, SendTelemetry
                       // already reversed in Telemetry.cpp)
#include "../Core/CdStreamOsw.h" // OSFileDataArea /
                                 // OSFileAccessType (canonical
                                 // OSFile.h enums, DWARF)

// TelemetryFree — free functions of original
// FrontEnd/Telemetry.cpp. All 15 ledger symbols of that file
// not yet reversed reimplemented in TelemetryFree.cpp from
// the arm64 disassembly at 0x36B1E4..0x36C1B8 (locked
// SHA-256 12527bfd...). Telemetry::SendTelemetry (0x36B950)
// is already reversed in Telemetry.cpp and not repeated.
// Status: reversed, NOT verified on device. Claims TERAMATI
// (DWARF/disassembly/relocations/nm) unless marked.
//
// NOTE (integration/dedupe, coordinator):
// - Telemetry.cpp externs firstStartTime/DailyUse/
//   TimeInBackground/strforjson; the definitions live here
//   (same original TU), so linking both is correct.
// - SelectScreen.cpp/MainMenuScreen.cpp asm-label
//   AddMenuStat(int32,int32); this header's MenuStat
//   signature mangles identically, replace those decls.
// - OS_FileOpen is declared int32 here (FileMgr.cpp/PcSave
//   convention); CdStreamOsw.cpp declares the same symbol
//   returning OSFileError. Return type does not mangle, but
//   the two declarations cannot share a TU.
// - Including CdStreamOsw.h brings its OS* void* aliases
//   (see its conflict note).

// enumTele (Telemetry.cpp:26, DWARF, byte_size 4).
enum enumTele : int32 {
    TeleMenu = 0,
    TeleSetting = 1,
    TeleStatFloat = 2,
    TeleStat = 3,
    Tele_Max = 4,
};

// stProfileData (Telemetry.cpp:36, DWARF, size 0x10). The
// index field is never read or written by any of the 15
// functions (TERAMATI); type is written by InitProfileData
// but never read (DoProfileStats dispatches on array index).
struct stProfileData {
    enumTele type; // 0x00
    int32 id;      // 0x04
    int32 index;   // 0x08 (untouched, TERAMATI)
    union {        // 0x0C (anonymous, DWARF)
        int32 lastValue;
        float lastValuef;
    };
};
VALIDATE_SIZE(stProfileData, 0x10);
VALIDATE_OFFSET(stProfileData, type, 0x00);
VALIDATE_OFFSET(stProfileData, id, 0x04);
VALIDATE_OFFSET(stProfileData, index, 0x08);
VALIDATE_OFFSET(stProfileData, lastValue, 0x0C);

// MenuStat (Telemetry.h:34, DWARF, byte_size 4; spelling
// eStatAchievments is the original's).
enum MenuStat : int32 {
    eUnknown = 0,
    eMenuResume = 1,
    eOptions = 2,
    eStats = 3,
    eBrief = 4,
    eStartGame = 5,
    eNewGame = 6,
    eLoadGame = 7,
    eDeleteGame = 8,
    eRedefineControls = 9,
    eGame = 10,
    eDisplaySetup = 11,
    eAudioSetup = 12,
    eLanguage = 13,
    eStatPlayer = 14,
    eStatMoney = 15,
    eStatWeapons = 16,
    eStatCrimes = 17,
    eStatGangs = 18,
    eStatAchievments = 19,
    eStatMission = 20,
    eStatMisc = 21,
    eSocialClub = 22,
    eAudioRestoreDefaults = 23,
    eDisplayRestoreDefaults = 24,
    eGameRestoreDefaults = 25,
    eRedefineControlsRestoreDefaults = 26,
    eMenuStatMax = 27,
};

// Globals of FrontEnd/Telemetry.cpp (DWARF type/line and
// nm address/size TERAMATI; initial values from .data).
extern long long firstStartTime;          // :46,  0x8BF118
extern stProfileData ProfileData[406];    // :48,  0x8BF120
extern int32 baseID;                      // :50,  0x85E720 = 1
extern char statValue[65536];             // :103, 0x8C0A8C
extern int32 statValueLength;             // :104, 0x8D0A8C
extern int32 DailyUse[30];                // :192, 0x8D0AFC
extern int32 TimeInBackground[30];        // :193, 0x8D0B74
extern int32 currentDayindex;             // :194, 0x8D0BEC
extern char strforjson[5120];             // :223, 0x8D0C00
extern uint32 DelayBetweenSends;          // :288, 0x85E724 = 7200000
extern uint32 OneTimeSend;                // :289, 0x85E728 = 900000
extern uint32 lastUpdateTime;             // :290, 0x8D2000
extern uint32 lastUpdateProfilestatsTime; // :299, 0x8D2004
extern uint32 DelayBetweenProfilestats;   // :300, 0x85E72C = 600000
extern int32 MenuCounts[27];              // :316, 0x8D0A90
extern bool isDirty;                      // :317, 0x8D2008
extern char* telemFileName;               // :379, 0x85E730
                                          // = "gtasatelem.set"
extern char teleheader[10];               // :380, 0x85E738
                                          // = "telemv001"

// The 15 free functions (DWARF decl lines in the .cpp).
void InitProfileData();            // 0x36B1E4
void DoProfileStats();             // 0x36B330
void updateUsage(bool inBackground); // 0x36B6E4 (param name
                                   // INFERENSI from csel target)
void UpdateTelemetry();            // 0x36B898
void EnterGameFromSC();            // 0x36BBE4
void AddMenuStat(MenuStat stat, int32 count); // 0x36BC08
void ClearMenuStats();             // 0x36BC38
void SaveMenuStats(void* file);    // 0x36BC4C
void LoadMenuStats(void* file);    // 0x36BCB0
void LoadMenuValues(void* file);   // 0x36BD18 (empty)
void LoadOtherData(void* file);    // 0x36BD1C (empty)
void SaveUsage(void* file);        // 0x36BD20
void LoadUsage(void* file);        // 0x36BDD0
void SaveTelemetry();              // 0x36BE9C
void LoadTelemetry();              // 0x36BFF0

// Not-yet-reversed externals (TERAMATI PLT/relocations;
// IsProfileStatsBusy/ProfileStatsSend are undefined in the
// locked build, provided by the platform layer).
extern "C" bool IsProfileStatsBusy(); // undefined, C linkage
void ProfileStatsSend(const char* data, int32 length);
bool IsSCSignedIn();                  // 0x22DAF0 PLT, undefined
int32 OS_TimeMS();                    // 0x321F68
int32 OS_FileOpen(OSFileDataArea area, void** file,
                  const char* name,
                  OSFileAccessType access); // 0x31B7CC
int32 OS_FileRead(void* file, void* data, int32 size);  // 0x31C190
int32 OS_FileWrite(void* file, const void* data,
                   int32 size);                        // 0x31C548
int32 OS_FileClose(void* file);                        // 0x31C04C
