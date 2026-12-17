// Host tests for L01GameService (ANDGameService.cpp chunk
// L01_game_service; reversed, not device-verified).
//
// Stub policy: WarGameService_* (chunk L02), OS_ApplicationEvent,
// NVThreadGetCurrentJNIEnv, _JNIEnv::NewObject and
// __android_log_print are recording stubs defined here; the
// s_* pending state normally defined in L02's .cpp is also
// defined here. No libc/pthread/new/delete stubbed.

#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "../source/library/game_service/L01GameService.h"

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,      \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- recording stubs ---------------------------------------
static std::vector<std::string> calls;
static std::vector<int> events;
static int lastEventParam;
static bool lastEventParamValid;

void OS_ApplicationEvent(OSEventType type, void* param) {
    events.push_back(static_cast<int>(type));
    lastEventParamValid = param != nullptr;
    if (param && (type == OSET_GameServiceChange ||
                  type == OSET_GameServiceSnapshotCountLoaded))
        lastEventParam = *static_cast<int*>(param);
}

void WarGameService_ShowSignInUI() { calls.push_back("ShowSignInUI"); }
void WarGameService_SignOut() { calls.push_back("SignOut"); }
bool WarGameService_GameServiceExists() { return true; }
bool WarGameService_GetConnectionStatus() { return false; }
void WarGameService_ShowAchievementList() {
    calls.push_back("ShowAchievementList");
}
void WarGameService_UnlockAchievement(const char* id) {
    calls.push_back(std::string("Unlock:") + id);
}
void WarGameService_IncrementAchievement(const char* id,
                                         int amount) {
    calls.push_back(std::string("Increment:") + id + ":" +
                    std::to_string(amount));
}
void WarGameService_RefreshData(bool force) {
    calls.push_back(force ? "Refresh:1" : "Refresh:0");
}
void WarGameService_ShowLeaderboards() {
    calls.push_back("ShowLeaderboards");
}
void WarGameService_ShowLeaderboard(const char* id) {
    calls.push_back(std::string("ShowLeaderboard:") + id);
}
void WarGameService_SubmitScore(const char* id, long long score) {
    calls.push_back(std::string("SubmitScore:") + id + ":" +
                    std::to_string(score));
}
static int lastSaveToCloudSize;
void WarGameService_SaveToCloud(const unsigned char*, int size) {
    lastSaveToCloudSize = size;
    calls.push_back("SaveToCloud");
}
void WarGameService_LoadFromCloud() { calls.push_back("LoadFromCloud"); }
void WarGameService_SaveSnapshot(const char*, const char*,
                                 const unsigned char*, int,
                                 int) {
    calls.push_back("SaveSnapshot");
}
void WarGameService_ShowSnapshotList() {
    calls.push_back("ShowSnapshotList");
}
void WarGameService_LoadSnapshot() { calls.push_back("LoadSnapshot"); }
void WarGameService_LoadSnapshotCount() {
    calls.push_back("LoadSnapshotCount");
}
void WarGameService_DeleteSnapshot(const char* name) {
    calls.push_back(std::string("DeleteSnapshot:") + name);
}
void WarGameService_DeleteAllSnapshots() {
    calls.push_back("DeleteAllSnapshots");
}
void WarGameService_CancelLeaderboardQuery(int id) {
    calls.push_back("CancelQuery:" + std::to_string(id));
}
void WarGameService_SubmitLeaderboardQuery(const char* id, int,
                                           int, int, bool,
                                           bool) {
    calls.push_back(std::string("SubmitQuery:") + id);
}
void WarGameService_SaveScreenshot(const unsigned char*, int size) {
    calls.push_back("SaveScreenshot:" + std::to_string(size));
}
const char* WarGameService_GetPlayerName() { return "default"; }

// JNI fakes for LIB_GameServiceUpdate's lazy init.
static _jobject fakeLocal, fakeGlobal;
static int exceptionCheckResult;
static JNINativeInterface_ fakeTable;
static _JNIEnv fakeEnv;
_JNIEnv* NVThreadGetCurrentJNIEnv() { return &fakeEnv; }
_jobject* _JNIEnv::NewObject(_jclass*, _jmethodID*, ...) {
    calls.push_back("NewObject");
    return &fakeLocal;
}
extern "C" int __android_log_print(int, const char*, const char*,
                                   ...) {
    calls.push_back("LogPrint");
    return 0;
}

// Globals normally defined by L02 / other TUs.
_jobject* s_warGameService = nullptr;
_jclass* s_warGameService_class = nullptr;
_jmethodID* s_warGameService_ctor = nullptr;
_jobject* s_event_globalThiz = nullptr;
pthread_mutex_t* billingMutex = nullptr;
WarGameServiceConflictHandler s_conflictHandler = nullptr;
bool s_isSignedIn = false;
bool s_isPendingSignInChange = false;
bool s_isPendingSignInFailed = false;
bool s_isPendingLoadCompleteNotification = false;
WarGameServiceData s_loadedData = {};
bool s_isPendingSnapshotLoadingNotification = false;
bool s_isPendingSnapshotSelectedNotification = false;
WarGameServiceData s_snapshotData = {};
int s_snapshotCount = -1;

static bool Called(const char* name) {
    for (auto& c : calls)
        if (c == name)
            return true;
    return false;
}

int main() {
    fakeTable.NewGlobalRef = [](_JNIEnv*, _jobject*) {
        return &fakeGlobal;
    };
    fakeTable.ExceptionCheck = [](_JNIEnv*) {
        return static_cast<unsigned char>(exceptionCheckResult);
    };
    fakeTable.ExceptionDescribe = [](_JNIEnv*) {
        calls.push_back("ExceptionDescribe");
    };
    fakeEnv.functions = &fakeTable;

    // Init: recursive mutex, handler cleared.
    s_conflictHandler = [](unsigned char*, int, unsigned char*,
                           int, unsigned char**, int*) {};
    AND_GameServiceInit();
    CHECK(gameServiceMutex != nullptr);
    CHECK(s_conflictHandler == nullptr);
    pthread_mutex_lock(gameServiceMutex);
    pthread_mutex_lock(gameServiceMutex); // recursive: no deadlock
    pthread_mutex_unlock(gameServiceMutex);
    pthread_mutex_unlock(gameServiceMutex);

    // Achievement cache.
    const char* ids[] = {"ach1", "ach2"};
    bool unlocked[] = {true, false};
    int current[] = {3, 9};
    int total[] = {10, 10};
    AND_OnAchievementsLoaded(2, ids, unlocked, current, total);
    CHECK(achievementCount == 2);
    CHECK(AND_GameServiceGetAchievement("ach2") != nullptr);
    CHECK(AND_GameServiceGetAchievement("nope") == nullptr);
    CHECK(LIB_GameServiceIsAchievementUnlocked("ach1"));
    CHECK(!LIB_GameServiceIsAchievementUnlocked("ach2"));
    CHECK(!LIB_GameServiceIsAchievementUnlocked("nope"));
    CHECK(LIB_GameServiceGetAchievementCurrentSteps("ach1") == 3);
    CHECK(LIB_GameServiceGetAchievementTotalSteps("ach1") == 10);
    CHECK(LIB_GameServiceGetAchievementCurrentSteps("nope") == -1);
    CHECK(LIB_GameServiceGetAchievementTotalSteps("nope") == -1);

    LIB_GameServiceUnlockAchievement("ach2");
    CHECK(Called("Unlock:ach2"));
    CHECK(!LIB_GameServiceIsAchievementUnlocked("ach2")); // quirk
    LIB_GameServiceUnlockAchievement("nope");
    CHECK(!Called("Unlock:nope"));

    LIB_GameServiceIncrementAchievement("ach2", 5);
    CHECK(Called("Increment:ach2:5"));
    CHECK(Called("Refresh:0"));
    CHECK(LIB_GameServiceGetAchievementCurrentSteps("ach2") == 10);
    LIB_GameServiceIncrementAchievement("ach1", -7);
    CHECK(LIB_GameServiceGetAchievementCurrentSteps("ach1") == -4);

    // Pending dispatch: achievements-ready from the load above.
    LIB_GameServiceUpdate();
    CHECK(Called("NewObject")); // lazy Java object creation
    CHECK(s_warGameService == &fakeGlobal);
    CHECK(events == std::vector<int>{14});
    events.clear();
    LIB_GameServiceUpdate(); // nothing pending, no re-init
    CHECK(events.empty());

    // Sign-in change: param is !signedIn.
    AND_OnSignInChange(true);
    LIB_GameServiceUpdate();
    CHECK(events == std::vector<int>{12});
    CHECK(lastEventParamValid && lastEventParam == 0);
    events.clear();
    AND_OnSignInFailed();
    CHECK(!s_isSignedIn);
    LIB_GameServiceUpdate();
    CHECK(events == std::vector<int>{13});
    events.clear();

    // Cloud load: nonzero status ignored, success dispatched
    // and buffer delete[]'d by Update (dangling ptr quirk).
    unsigned char* dropped = new unsigned char[4];
    AND_OnStateLoaded(static_cast<LIB_CloudLoadResultStatus>(1),
                      dropped, 4);
    CHECK(!s_isPendingLoadCompleteNotification);
    delete[] dropped;
    unsigned char* cloud = new unsigned char[3]{1, 2, 3};
    AND_OnStateLoaded(LIB_CLRS_Success, cloud, 3);
    CHECK(s_loadedData.data == cloud && s_loadedData.size == 3);
    CHECK(!s_loadedData.hasData); // quirk
    LIB_GameServiceUpdate();
    CHECK(events == std::vector<int>{15});
    CHECK(s_loadedData.data == cloud); // dangling, not nulled
    s_loadedData.data = nullptr;
    events.clear();

    // Snapshot selected / loading / count.
    AND_OnSnapshotLoading();
    unsigned char* snap = new unsigned char[2]{9, 9};
    AND_OnSnapshotSelected(snap, 2);
    CHECK(s_snapshotData.hasData && s_snapshotData.size == 2);
    AND_OnSnapshotCountLoaded(7);
    LIB_GameServiceUpdate();
    CHECK(events == (std::vector<int>{18, 19, 17}));
    CHECK(lastEventParam == 7);
    CHECK(s_snapshotCount == -1);
    s_snapshotData.data = nullptr;
    events.clear();
    AND_OnSnapshotSelected(nullptr, 5);
    CHECK(!s_snapshotData.hasData && s_snapshotData.size == 0);
    LIB_GameServiceUpdate();
    CHECK(events == std::vector<int>{19});
    events.clear();

    // Leaderboard queue: growth, deep copy out, removal.
    float scores[] = {1.5f, 2.5f};
    const char* names[] = {"alice", "bob"};
    AND_OnLeaderboardQuery(42, 2, scores, names);
    AND_OnLeaderboardQuery(43, 0, nullptr, nullptr);
    CHECK(queries.count == 2);
    CHECK(queries.capacity == 4); // (0+1)*4/3+3
    LeaderboardQuerySt* out = nullptr;
    CHECK(!LIB_LeaderboardQueryFinished(99, out));
    CHECK(out == nullptr);
    CHECK(LIB_LeaderboardQueryFinished(42, out));
    CHECK(out != nullptr && out->count == 2);
    CHECK(out->queryId == 0); // quirk: copy id left 0
    CHECK(out->scores[1] == 2.5f);
    CHECK(std::strcmp(out->names[0], "alice") == 0);
    CHECK(queries.count == 1);
    // count < 1: removed, true, *out untouched (quirk).
    LeaderboardQuerySt* sentinel = out;
    CHECK(LIB_LeaderboardQueryFinished(43, out));
    CHECK(out == sentinel);
    CHECK(queries.count == 0);

    // Conflict handler round-trip + empty functions.
    static int handlerCalls;
    LIB_GameServiceSetConflictHandler(
        [](unsigned char*, int, unsigned char*, int,
           unsigned char** resolved, int* resolvedSize) {
            handlerCalls++;
            *resolved = nullptr;
            *resolvedSize = 0;
        });
    unsigned char* resolved = reinterpret_cast<unsigned char*>(1);
    int resolvedSize = -1;
    AND_OnStateConflict(nullptr, 0, nullptr, 0, &resolved,
                        &resolvedSize);
    CHECK(handlerCalls == 1 && resolved == nullptr &&
          resolvedSize == 0);
    AND_ResolveConflict(nullptr, 0, nullptr, 0);
    LIB_GameServiceTrySilentSignIn();

    // Thin forwards.
    LIB_GameServiceShowSignInUI();
    CHECK(LIB_GameServiceExists());
    CHECK(!LIB_GameServiceConnectionStatus());
    LIB_GameServiceShowAchievementList();
    LIB_GameServiceRefreshData(true);
    LIB_GameServiceShowLeaderboards();
    LIB_GameServiceShowLeaderboard("lb1");
    LIB_GameServiceSubmitScore("lb1", 123456789012LL);
    LIB_GameServiceSaveToCloud(nullptr, 0x100000005UL);
    CHECK(lastSaveToCloudSize == 5); // truncation quirk
    LIB_GameServiceLoadFromCloud();
    LIB_GameServiceSaveSnapshot("n", "d", nullptr, 0, 0);
    LIB_GameServiceShowSnapshotList();
    LIB_GameServiceLoadSnapshot();
    LIB_GameServiceLoadSnapshotCount();
    LIB_GameServiceDeleteSnapshot("n");
    LIB_GameServiceDeleteAllSnapshots();
    LIB_GameServiceCancelLeaderboardQuery(42);
    LIB_GameServiceSubmitLeaderboardQuery("lb1", 0, 10, 0, true,
                                          false);
    LIB_ScreenshotSetData(nullptr, 64);
    CHECK(std::strcmp(LIB_GameServiceGetPlayerName(), "default") ==
          0);
    for (const char* name :
         {"ShowSignInUI", "ShowAchievementList", "Refresh:1",
          "ShowLeaderboards", "ShowLeaderboard:lb1",
          "SubmitScore:lb1:123456789012", "SaveToCloud",
          "LoadFromCloud", "SaveSnapshot", "ShowSnapshotList",
          "LoadSnapshot", "LoadSnapshotCount", "DeleteSnapshot:n",
          "DeleteAllSnapshots", "CancelQuery:42",
          "SubmitQuery:lb1", "SaveScreenshot:64"})
        CHECK(Called(name));

    // Screenshot flag getter/setter overloads. Default true
    // (A/B device r8: orig awal 1).
    CHECK(LIB_ScreenshotIsDone());
    LIB_ScreenshotIsDone(false);
    CHECK(!LIB_ScreenshotIsDone());
    LIB_ScreenshotIsDone(true);
    CHECK(LIB_ScreenshotIsDone());

    // SignOut clears the cache; Clear with null cache leaves
    // count alone (quirk).
    LIB_GameServiceSignOut();
    CHECK(Called("SignOut"));
    CHECK(achievements == nullptr && achievementCount == 0);
    achievementCount = 5;
    AND_ClearAchievementData(true);
    CHECK(achievementCount == 5);
    achievementCount = 0;

    // Shutdown destroys billingMutex, not gameServiceMutex
    // (quirk): give billing its own block via a second Init.
    pthread_mutex_t* gameMutex = gameServiceMutex;
    AND_GameServiceInit();
    billingMutex = gameServiceMutex;
    gameServiceMutex = gameMutex;
    AND_GameServiceShutdown();
    CHECK(billingMutex != nullptr); // not nulled (quirk)
    pthread_mutex_lock(gameServiceMutex); // still alive
    pthread_mutex_unlock(gameServiceMutex);

    if (failures == 0)
        std::printf("test_lib_l01_game_service: all checks "
                    "passed\n");
    return failures ? 1 : 0;
}
