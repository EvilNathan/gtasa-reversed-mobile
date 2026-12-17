#pragma once

#include <cstddef>
#include <pthread.h>

#include "../../core/Types.h" // VALIDATE_SIZE/OFFSET, int32...
#include "L02WarGameService.h" // WarGameService_* callees, JNI
                               // types, s_* pending state

// L01GameService — original ANDGameService.cpp
// (AndNSight/C:/Projects/OSWrapper/OS_AND/ANDGameService.cpp,
// DWARF decl_file). All 46 ledger symbols of chunk
// L01_game_service (0x31F9C0..0x325F78, see .cpp per-function
// addresses) reimplemented from the arm64 disassembly + DWARF
// of libGTASA.so SHA-256
// ab39a4ce9f3e83ef8a54e7772b42fd86772ab720e30eb4f50ce38fb79a073355.
// Status: reversed, NOT verified (verified only by Farhan
// after a real-device test).
// Claims are TERAMATI (disassembly/relocations/symtab/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Shape of the TU (TERAMATI): LIB_* entry points are thin
// forwards to the WarGameService_* Java bridge (chunk L02),
// except the achievement cache / leaderboard-query queue /
// pending-notification state kept here under gameServiceMutex
// (recursive pthread mutex in a heap block, see
// AND_GameServiceInit). AND_On* callbacks (called from the
// L02 notify* JNI entries) store results and set pending
// flags; LIB_GameServiceUpdate polls the flags under the
// mutex and re-emits them as OS_ApplicationEvent events
// (OSEventType values 12..19, TERAMATI immediates; names from
// Osw.h DWARF enumerators).
//
// Quirks preserved (TERAMATI, details in .cpp):
// - AND_GameServiceShutdown destroys/frees billingMutex
//   (0x8B4F68, ANDBilling.cpp's mutex), NOT gameServiceMutex,
//   and nulls neither pointer.
// - AND_ClearAchievementData with achievements == nullptr
//   leaves achievementCount untouched.
// - AND_GameServiceGetAchievement takes no lock (every
//   sibling LIB_ achievement accessor locks).
// - LIB_GameServiceUnlockAchievement does not mark the cached
//   item unlocked; Increment clamps only at totalSteps (no
//   lower clamp) and always calls WarGameService_RefreshData
//   (false) after a hit.
// - LIB_GameServiceSaveToCloud truncates unsigned long size
//   to the int the War bridge takes.
// - AND_OnStateConflict tail-calls s_conflictHandler with no
//   null check; AND_ResolveConflict and
//   LIB_GameServiceTrySilentSignIn are empty.
// - AND_OnStateLoaded ignores any status != 0 (no lock, data
//   not stored/freed); stored hasData byte is always 0.
// - Pending flags are dispatched only when exactly 1.
//   LIB_GameServiceUpdate delete[]s the delivered
//   s_loadedData/s_snapshotData buffers but leaves the
//   dangling pointers in place.
// - AND_OnLeaderboardQuery / LIB_LeaderboardQueryFinished
//   leak the queued LeaderboardQuerySt, its arrays and name
//   strings on removal; Finished with count < 1 removes the
//   query, returns true and leaves *out untouched.
// - LIB_ScreenshotIsDone(bool) is a setter overload.

// ---- types (DWARF names/sizes TERAMATI) --------------------
// OSMutex (OSMutex.h:13) is a typedef for void*; the pointee
// is the heap block built in AND_GameServiceInit:
// pthread_mutex_t at +0x0, pthread_mutexattr_t at +0x28
// (bionic sizes), total allocation 0x30 (TERAMATI).
using OSMutex = void*;

// ANDAchievementItem (ANDGameService.cpp:68, size 0x18).
// Member names INFERENSI from use; offsets TERAMATI.
struct ANDAchievementItem {
    char* id;           // +0x00 (owned, delete[]'d)
    bool unlocked;      // +0x08
    int currentSteps;   // +0x0C
    int totalSteps;     // +0x10
};
VALIDATE_SIZE(ANDAchievementItem, 0x18);
VALIDATE_OFFSET(ANDAchievementItem, id, 0x00);
VALIDATE_OFFSET(ANDAchievementItem, unlocked, 0x08);
VALIDATE_OFFSET(ANDAchievementItem, currentSteps, 0x0C);
VALIDATE_OFFSET(ANDAchievementItem, totalSteps, 0x10);

// LeaderboardQuerySt (LIBGameService.h:148, size 0x18).
// Member names INFERENSI from use; offsets TERAMATI.
struct LeaderboardQuerySt {
    int queryId;    // +0x00
    int count;      // +0x04
    float* scores;  // +0x08 (owned array, count entries)
    char** names;   // +0x10 (owned array of strdup'd names)
};
VALIDATE_SIZE(LeaderboardQuerySt, 0x18);
VALIDATE_OFFSET(LeaderboardQuerySt, queryId, 0x00);
VALIDATE_OFFSET(LeaderboardQuerySt, count, 0x04);
VALIDATE_OFFSET(LeaderboardQuerySt, scores, 0x08);
VALIDATE_OFFSET(LeaderboardQuerySt, names, 0x10);

// OSArray<LeaderboardQuerySt*> (queries, size 0x10 TERAMATI
// symtab). Layout from the inlined push_back in
// AND_OnLeaderboardQuery: capacity +0x0, count +0x4,
// data +0x8; growth newCapacity = (count+1)*4/3 + 3,
// malloc/memcpy/free (TERAMATI).
struct LeaderboardQueryArray {
    int capacity;             // +0x00
    int count;                // +0x04
    LeaderboardQuerySt** data; // +0x08
};
VALIDATE_SIZE(LeaderboardQueryArray, 0x10);
VALIDATE_OFFSET(LeaderboardQueryArray, capacity, 0x00);
VALIDATE_OFFSET(LeaderboardQueryArray, count, 0x04);
VALIDATE_OFFSET(LeaderboardQueryArray, data, 0x08);

// LIB_CloudLoadResultStatus (LIBGameService.h:28 typedef of
// anonymous enum). Only 0 is tested (success, INFERENSI);
// enumerator names/values beyond that BELUM TERBUKTI.
enum LIB_CloudLoadResultStatus : int32 {
    LIB_CLRS_Success = 0,
};

// OSEventType subset used here (full enum in Osw.h; values
// TERAMATI immediates + DWARF enumerators there).
// shortcut: redeclared instead of including Osw.h (pulls the
// whole RW/OS surface); upgrade at integration by including
// Osw.h and deleting this. Same for the declaration below.
enum OSEventType : int32 {
    OSET_GameServiceChange = 12,
    OSET_GameServiceSignInFailed = 13,
    OSET_GameServiceAchievementsReady = 14,
    OSET_GameServiceCloudLoadReady = 15,
    OSET_GameServiceSnapshotCountLoaded = 17,
    OSET_GameServiceSnapshotLoading = 18,
    OSET_GameServiceSnapshotSelected = 19,
};
void OS_ApplicationEvent(OSEventType type, void* param); // 0x70AFEC

// ---- globals defined in this TU (addresses TERAMATI) -------
extern pthread_mutex_t* gameServiceMutex; // 0x8B4F88 OSMutex
extern ANDAchievementItem* achievements;  // 0x8B4FA0
extern int achievementCount;              // 0x8B4FA8
extern LeaderboardQueryArray queries;     // 0x8B4FF8
extern bool ScreenshotIsDone;             // 0x85DC78
// File-local in the original (_ZL symbol); external here so
// tests/integrator can observe it, like the s_* state L02
// already exposes. The other s_* pending flags are declared
// in L02WarGameService.h and defined in L02's .cpp.
extern bool s_isPendingAchievementsReadyNotification; // 0x8B4FBB

// ---- globals defined in other TUs --------------------------
// ANDBilling.cpp's mutex; AND_GameServiceShutdown destroys
// THIS one (quirk above). Type INFERENSI: same heap-block
// shape as gameServiceMutex (destroy + attr_destroy at
// +0x28 + operator delete, TERAMATI).
extern pthread_mutex_t* billingMutex; // 0x8B4F68 OSMutex

// ---- the 46 functions of chunk L01 -------------------------
void AND_GameServiceInit();     // 0x31F9C0
void AND_GameServiceShutdown(); // 0x31FCA8
void AND_ClearAchievementData(bool lockMutex); // 0x32344C
void AND_OnSignInChange(bool signedIn);        // 0x32351C
void AND_OnSignInFailed();                     // 0x323564
void LIB_GameServiceUpdate();                  // 0x3235A4
void LIB_GameServiceShowSignInUI();            // 0x323860
void LIB_GameServiceSignOut();                 // 0x323984
void LIB_GameServiceTrySilentSignIn();         // 0x323ABC (empty)
bool LIB_GameServiceExists();                  // 0x323AC0
bool LIB_GameServiceConnectionStatus();        // 0x323BEC
ANDAchievementItem* AND_GameServiceGetAchievement(
    const char* id); // 0x323D18 (no lock)
void LIB_GameServiceShowAchievementList(); // 0x323D88
void LIB_GameServiceUnlockAchievement(const char* id); // 0x323EAC
bool LIB_GameServiceIsAchievementUnlocked(
    const char* id); // 0x3240A4
void LIB_GameServiceIncrementAchievement(const char* id,
                                         int amount); // 0x324150
void LIB_GameServiceRefreshData(bool force);          // 0x324378
int LIB_GameServiceGetAchievementCurrentSteps(
    const char* id); // 0x324380 (-1 if not found)
int LIB_GameServiceGetAchievementTotalSteps(
    const char* id); // 0x324424 (-1 if not found)
void AND_OnAchievementsLoaded(int count, const char** ids,
                              bool* unlocked,
                              int* currentSteps,
                              int* totalSteps); // 0x3244C8
void LIB_GameServiceShowLeaderboards();         // 0x32476C
void LIB_GameServiceShowLeaderboard(const char* id); // 0x324890
void LIB_GameServiceSubmitScore(const char* id,
                                long long score); // 0x3249F4
void LIB_GameServiceSaveToCloud(const unsigned char* data,
                                unsigned long size); // 0x324B60
void LIB_GameServiceLoadFromCloud();                 // 0x324CF4
void LIB_GameServiceSetConflictHandler(
    WarGameServiceConflictHandler handler); // 0x324E18
void AND_OnStateConflict(unsigned char* localData,
                         int localSize,
                         unsigned char* serverData,
                         int serverSize,
                         unsigned char** resolvedData,
                         int* resolvedSize); // 0x324E24
void AND_OnStateLoaded(LIB_CloudLoadResultStatus status,
                       unsigned char* data,
                       int size); // 0x324E30
void AND_ResolveConflict(unsigned char* localData,
                         int localSize,
                         unsigned char* serverData,
                         int serverSize); // 0x324EC0 (empty)
void LIB_GameServiceSaveSnapshot(const char* name,
                                 const char* description,
                                 const unsigned char* data,
                                 int size,
                                 int playedTime); // 0x324EC4
void LIB_GameServiceShowSnapshotList();           // 0x3250BC
void LIB_GameServiceLoadSnapshot();               // 0x3251E0
void LIB_GameServiceLoadSnapshotCount();          // 0x325304
void LIB_GameServiceDeleteSnapshot(const char* name); // 0x325428
void LIB_GameServiceDeleteAllSnapshots();             // 0x32557C
void AND_OnSnapshotLoading();                         // 0x3256A0
void AND_OnSnapshotSelected(unsigned char* data,
                            int size); // 0x3256B0
void AND_OnSnapshotCountLoaded(int count); // 0x32575C
void AND_OnLeaderboardQuery(int queryId, int count,
                            float* scores,
                            const char** names); // 0x325798
void LIB_GameServiceCancelLeaderboardQuery(int queryId); // 0x325924
void LIB_GameServiceSubmitLeaderboardQuery(
    const char* id, int start, int count, int timeSpan,
    bool friendsOnly, bool ascending); // 0x325A5C
bool LIB_LeaderboardQueryFinished(
    int queryId, LeaderboardQuerySt*& out); // 0x325C18
void LIB_ScreenshotSetData(const void* data, int size); // 0x325DD4
bool LIB_ScreenshotIsDone();                            // 0x325F54
void LIB_ScreenshotIsDone(bool done);                   // 0x325F64
const char* LIB_GameServiceGetPlayerName();             // 0x325F78
