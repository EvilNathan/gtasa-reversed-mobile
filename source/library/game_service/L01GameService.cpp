#include "L01GameService.h"

#include <cstdlib>
#include <cstring>
#include <new>

// ANDGameService.cpp reimplementation; see L01GameService.h
// for status/labels/quirks.

// ---- externals (other TUs, mangling TERAMATI) --------------
_JNIEnv* NVThreadGetCurrentJNIEnv(); // 0x31DF10
extern "C" int __android_log_print(int prio, const char* tag,
                                   const char* fmt, ...);

// ---- globals defined in this TU ----------------------------
// shortcut: s_snapshotCount's initial value is defined in
// L02's .cpp as 0; the original .data initialiser could not
// be read back cleanly (BELUM TERBUKTI), and Update treats
// any negative as "nothing pending" after the first dispatch.
pthread_mutex_t* gameServiceMutex = nullptr; // 0x8B4F88
ANDAchievementItem* achievements = nullptr;  // 0x8B4FA0
int achievementCount = 0;                    // 0x8B4FA8
LeaderboardQueryArray queries = {};          // 0x8B4FF8
bool ScreenshotIsDone = true;                // 0x85DC78 (.data=1: A/B r8 orig awal 1, rev 0)
bool s_isPendingAchievementsReadyNotification = false; // 0x8B4FBB

namespace {

// Heap block behind OSMutex (TERAMATI: operator new(0x30),
// attr at +0x28 on bionic; host pthread types give the same
// offsets/sizes with glibc).
struct MutexBlock {
    pthread_mutex_t mutex;     // +0x00
    pthread_mutexattr_t attr;  // +0x28
};

// Linear strcmp search of the achievement cache, the loop
// inlined at every call site in the original (TERAMATI).
// Callers decide locking / null checks exactly as the
// original does per function.
ANDAchievementItem* FindAchievement(const char* id) {
    if (achievementCount < 1)
        return nullptr;
    for (int i = 0; i < achievementCount; i++) {
        if (std::strcmp(id, achievements[i].id) == 0)
            return &achievements[i];
    }
    return nullptr;
}

// Cache teardown inlined in AND_ClearAchievementData and
// AND_OnAchievementsLoaded (TERAMATI): free every id, then
// the array. Quirk: achievements == nullptr skips the count
// reset too.
void ClearAchievementCacheLocked() {
    if (!achievements)
        return;
    for (int i = 0; i < achievementCount; i++) {
        delete[] achievements[i].id;
        achievements[i].id = nullptr;
    }
    delete[] achievements;
    achievements = nullptr;
    achievementCount = 0;
}

} // namespace

// 0x31F9C0: allocate the mutex block, recursive attr,
// clear the conflict handler, publish gameServiceMutex last
// (store order TERAMATI).
void AND_GameServiceInit() {
    MutexBlock* block = static_cast<MutexBlock*>(
        ::operator new(sizeof(MutexBlock)));
    pthread_mutexattr_init(&block->attr);
    pthread_mutexattr_settype(&block->attr,
                              PTHREAD_MUTEX_RECURSIVE);
    pthread_mutex_init(&block->mutex, &block->attr);
    s_conflictHandler = nullptr;
    gameServiceMutex = &block->mutex;
}

// 0x31FCA8: clear achievements (locking), then destroy the
// BILLING mutex block if present (quirk, TERAMATI GOT
// reloc to billingMutex 0x8B4F68); neither pointer is nulled
// and gameServiceMutex itself is never destroyed here.
void AND_GameServiceShutdown() {
    AND_ClearAchievementData(true);
    if (billingMutex) {
        MutexBlock* block =
            reinterpret_cast<MutexBlock*>(billingMutex);
        pthread_mutex_destroy(&block->mutex);
        pthread_mutexattr_destroy(&block->attr);
        ::operator delete(block);
    }
}

// 0x32344C: optional lock around the cache teardown.
void AND_ClearAchievementData(bool lockMutex) {
    if (lockMutex)
        pthread_mutex_lock(gameServiceMutex);
    ClearAchievementCacheLocked();
    if (lockMutex)
        pthread_mutex_unlock(gameServiceMutex);
}

// 0x32351C
void AND_OnSignInChange(bool signedIn) {
    pthread_mutex_lock(gameServiceMutex);
    s_isSignedIn = signedIn;
    s_isPendingSignInChange = true;
    pthread_mutex_unlock(gameServiceMutex);
}

// 0x323564: also forces s_isSignedIn = false (TERAMATI).
void AND_OnSignInFailed() {
    pthread_mutex_lock(gameServiceMutex);
    s_isSignedIn = false;
    s_isPendingSignInFailed = true;
    pthread_mutex_unlock(gameServiceMutex);
}

// 0x3235A4: lazy-create the Java WarGameService object
// (same inlined EnsureInitialized shape as L02, line 200
// exception check), then dispatch pending notifications as
// OS events under the mutex, in flag order TERAMATI:
// signInChange, signInFailed, achievementsReady,
// cloudLoadReady, snapshotLoading, snapshotSelected,
// snapshotCount. A flag dispatches only when exactly 1 and
// is cleared after its event.
void LIB_GameServiceUpdate() {
    if (!s_warGameService) {
        _JNIEnv* env = NVThreadGetCurrentJNIEnv();
        s_warGameService = env->NewObject(
            s_warGameService_class, s_warGameService_ctor,
            s_event_globalThiz);
        s_warGameService = env->NewGlobalRef(s_warGameService);
        if (env->ExceptionCheck()) {
            __android_log_print(3, "OSWrapper",
                                "JNI Exception (line %d):",
                                200);
            env->ExceptionDescribe();
        }
    }

    pthread_mutex_lock(gameServiceMutex);
    if (s_isPendingSignInChange == true) {
        // Param is !s_isSignedIn as int (TERAMATI eor #1).
        int param = s_isSignedIn ? 0 : 1;
        OS_ApplicationEvent(OSET_GameServiceChange, &param);
        s_isPendingSignInChange = false;
    }
    if (s_isPendingSignInFailed == true) {
        OS_ApplicationEvent(OSET_GameServiceSignInFailed,
                            nullptr);
        s_isPendingSignInFailed = false;
    }
    if (s_isPendingAchievementsReadyNotification == true) {
        OS_ApplicationEvent(OSET_GameServiceAchievementsReady,
                            nullptr);
        s_isPendingAchievementsReadyNotification = false;
    }
    if (s_isPendingLoadCompleteNotification == true) {
        OS_ApplicationEvent(OSET_GameServiceCloudLoadReady,
                            &s_loadedData);
        if (s_loadedData.data)
            delete[] s_loadedData.data;
        // Quirk: dangling s_loadedData.data left in place.
        s_isPendingLoadCompleteNotification = false;
    }
    if (s_isPendingSnapshotLoadingNotification == true) {
        OS_ApplicationEvent(OSET_GameServiceSnapshotLoading,
                            nullptr);
        s_isPendingSnapshotLoadingNotification = false;
    }
    if (s_isPendingSnapshotSelectedNotification == true) {
        OS_ApplicationEvent(OSET_GameServiceSnapshotSelected,
                            &s_snapshotData);
        if (s_snapshotData.data)
            delete[] s_snapshotData.data;
        // Quirk: dangling s_snapshotData.data left in place.
        s_isPendingSnapshotSelectedNotification = false;
    }
    if (s_snapshotCount >= 0) {
        OS_ApplicationEvent(
            OSET_GameServiceSnapshotCountLoaded,
            &s_snapshotCount);
        s_snapshotCount = -1;
    }
    pthread_mutex_unlock(gameServiceMutex);
}

// 0x323860: tail forward.
void LIB_GameServiceShowSignInUI() {
    WarGameService_ShowSignInUI();
}

// 0x323984: Java sign-out first, then clear the cache.
void LIB_GameServiceSignOut() {
    WarGameService_SignOut();
    AND_ClearAchievementData(true);
}

// 0x323ABC: empty in the original (bare ret).
void LIB_GameServiceTrySilentSignIn() {}

// 0x323AC0: tail forward.
bool LIB_GameServiceExists() {
    return WarGameService_GameServiceExists();
}

// 0x323BEC: tail forward.
bool LIB_GameServiceConnectionStatus() {
    return WarGameService_GetConnectionStatus();
}

// 0x323D18: NO lock (quirk, TERAMATI); returns the cache
// entry itself or nullptr.
ANDAchievementItem* AND_GameServiceGetAchievement(
    const char* id) {
    return FindAchievement(id);
}

// 0x323D88: tail forward.
void LIB_GameServiceShowAchievementList() {
    WarGameService_ShowAchievementList();
}

// 0x323EAC: only forwards to Java when the id is in the
// cache; does not set the cached unlocked flag (TERAMATI).
void LIB_GameServiceUnlockAchievement(const char* id) {
    pthread_mutex_lock(gameServiceMutex);
    if (achievements && FindAchievement(id))
        WarGameService_UnlockAchievement(id);
    pthread_mutex_unlock(gameServiceMutex);
}

// 0x3240A4
bool LIB_GameServiceIsAchievementUnlocked(const char* id) {
    pthread_mutex_lock(gameServiceMutex);
    ANDAchievementItem* item = FindAchievement(id);
    bool unlocked = item && item->unlocked;
    pthread_mutex_unlock(gameServiceMutex);
    return unlocked;
}

// 0x324150: forward to Java, bump the cached steps clamped
// at totalSteps only, then RefreshData(false) (TERAMATI).
void LIB_GameServiceIncrementAchievement(const char* id,
                                         int amount) {
    pthread_mutex_lock(gameServiceMutex);
    if (achievements) {
        ANDAchievementItem* item = FindAchievement(id);
        if (item) {
            WarGameService_IncrementAchievement(id, amount);
            int steps = item->currentSteps + amount;
            item->currentSteps =
                steps < item->totalSteps ? steps
                                         : item->totalSteps;
            WarGameService_RefreshData(false);
        }
    }
    pthread_mutex_unlock(gameServiceMutex);
}

// 0x324378: tail forward (bool masked to 1 bit, TERAMATI).
void LIB_GameServiceRefreshData(bool force) {
    WarGameService_RefreshData(force);
}

// 0x324380
int LIB_GameServiceGetAchievementCurrentSteps(const char* id) {
    pthread_mutex_lock(gameServiceMutex);
    ANDAchievementItem* item = FindAchievement(id);
    int steps = item ? item->currentSteps : -1;
    pthread_mutex_unlock(gameServiceMutex);
    return steps;
}

// 0x324424
int LIB_GameServiceGetAchievementTotalSteps(const char* id) {
    pthread_mutex_lock(gameServiceMutex);
    ANDAchievementItem* item = FindAchievement(id);
    int steps = item ? item->totalSteps : -1;
    pthread_mutex_unlock(gameServiceMutex);
    return steps;
}

// 0x3244C8: replace the whole cache with copies of the
// Java-provided arrays (ids strdup'd via new char[]+strcpy,
// TERAMATI), then flag achievements-ready. count < 1 still
// allocates (and a negative count hits the new[] overflow
// path in the original).
void AND_OnAchievementsLoaded(int count, const char** ids,
                              bool* unlocked,
                              int* currentSteps,
                              int* totalSteps) {
    pthread_mutex_lock(gameServiceMutex);
    ClearAchievementCacheLocked();
    achievementCount = count;
    achievements = new ANDAchievementItem[count];
    for (int i = 0; i < count; i++) {
        char* copy = new char[std::strlen(ids[i]) + 1];
        achievements[i].id = copy;
        std::strcpy(copy, ids[i]);
        achievements[i].unlocked = unlocked[i];
        achievements[i].currentSteps = currentSteps[i];
        achievements[i].totalSteps = totalSteps[i];
    }
    s_isPendingAchievementsReadyNotification = true;
    pthread_mutex_unlock(gameServiceMutex);
}

// 0x32476C: tail forward.
void LIB_GameServiceShowLeaderboards() {
    WarGameService_ShowLeaderboards();
}

// 0x324890: tail forward.
void LIB_GameServiceShowLeaderboard(const char* id) {
    WarGameService_ShowLeaderboard(id);
}

// 0x3249F4: tail forward.
void LIB_GameServiceSubmitScore(const char* id,
                                long long score) {
    WarGameService_SubmitScore(id, score);
}

// 0x324B60: size truncated to int (TERAMATI register pass).
void LIB_GameServiceSaveToCloud(const unsigned char* data,
                                unsigned long size) {
    WarGameService_SaveToCloud(data, static_cast<int>(size));
}

// 0x324CF4: tail forward.
void LIB_GameServiceLoadFromCloud() {
    WarGameService_LoadFromCloud();
}

// 0x324E18
void LIB_GameServiceSetConflictHandler(
    WarGameServiceConflictHandler handler) {
    s_conflictHandler = handler;
}

// 0x324E24: tail-call through the handler, no null check.
void AND_OnStateConflict(unsigned char* localData,
                         int localSize,
                         unsigned char* serverData,
                         int serverSize,
                         unsigned char** resolvedData,
                         int* resolvedSize) {
    s_conflictHandler(localData, localSize, serverData,
                      serverSize, resolvedData, resolvedSize);
}

// 0x324E30: status != 0 returns before locking/storing.
// Old buffer freed only while the previous notification is
// still pending; hasData stored as 0 (quirks, TERAMATI).
void AND_OnStateLoaded(LIB_CloudLoadResultStatus status,
                       unsigned char* data, int size) {
    if (status != LIB_CLRS_Success)
        return;
    pthread_mutex_lock(gameServiceMutex);
    if (s_isPendingLoadCompleteNotification == true &&
        s_loadedData.data)
        delete[] s_loadedData.data;
    s_loadedData.hasData = false;
    s_loadedData.data = data;
    s_loadedData.size = size;
    s_isPendingLoadCompleteNotification = true;
    pthread_mutex_unlock(gameServiceMutex);
}

// 0x324EC0: empty in the original (bare ret).
void AND_ResolveConflict(unsigned char* /*localData*/,
                         int /*localSize*/,
                         unsigned char* /*serverData*/,
                         int /*serverSize*/) {}

// 0x324EC4: tail forward.
void LIB_GameServiceSaveSnapshot(const char* name,
                                 const char* description,
                                 const unsigned char* data,
                                 int size, int playedTime) {
    WarGameService_SaveSnapshot(name, description, data, size,
                                playedTime);
}

// 0x3250BC: tail forward.
void LIB_GameServiceShowSnapshotList() {
    WarGameService_ShowSnapshotList();
}

// 0x3251E0: tail forward.
void LIB_GameServiceLoadSnapshot() {
    WarGameService_LoadSnapshot();
}

// 0x325304: tail forward.
void LIB_GameServiceLoadSnapshotCount() {
    WarGameService_LoadSnapshotCount();
}

// 0x325428: tail forward.
void LIB_GameServiceDeleteSnapshot(const char* name) {
    WarGameService_DeleteSnapshot(name);
}

// 0x32557C: tail forward.
void LIB_GameServiceDeleteAllSnapshots() {
    WarGameService_DeleteAllSnapshots();
}

// 0x3256A0: no lock (TERAMATI, matches L02's note).
void AND_OnSnapshotLoading() {
    s_isPendingSnapshotLoadingNotification = true;
}

// 0x3256B0: like AND_OnStateLoaded, but hasData =
// (data != nullptr) and a null data zeroes size too.
void AND_OnSnapshotSelected(unsigned char* data, int size) {
    pthread_mutex_lock(gameServiceMutex);
    if (s_isPendingSnapshotSelectedNotification == true &&
        s_snapshotData.data)
        delete[] s_snapshotData.data;
    if (data) {
        s_snapshotData.hasData = true;
        s_snapshotData.data = data;
        s_snapshotData.size = size;
    } else {
        s_snapshotData.hasData = false;
        s_snapshotData.data = nullptr;
        s_snapshotData.size = 0;
    }
    s_isPendingSnapshotSelectedNotification = true;
    pthread_mutex_unlock(gameServiceMutex);
}

// 0x32575C
void AND_OnSnapshotCountLoaded(int count) {
    pthread_mutex_lock(gameServiceMutex);
    s_snapshotCount = count;
    pthread_mutex_unlock(gameServiceMutex);
}

// 0x325798: deep-copy the result into a new
// LeaderboardQuerySt (scores array + strdup'd names;
// count < 1 leaves both arrays null) and push it onto the
// queries OSArray with its inlined growth (TERAMATI:
// newCapacity = (count+1)*4/3 + 3, malloc/memcpy/free).
void AND_OnLeaderboardQuery(int queryId, int count,
                            float* scores,
                            const char** names) {
    pthread_mutex_lock(gameServiceMutex);
    LeaderboardQuerySt* query = new LeaderboardQuerySt;
    query->queryId = queryId;
    query->count = count;
    query->scores = nullptr;
    query->names = nullptr;
    if (count >= 1) {
        query->scores = new float[count];
        query->names = new char*[count];
        for (int i = 0; i < count; i++) {
            query->scores[i] = scores[i];
            query->names[i] = ::strdup(names[i]);
        }
    }
    if (queries.capacity < queries.count + 1) {
        int newCapacity = (queries.count + 1) * 4 / 3 + 3;
        LeaderboardQuerySt** newData =
            static_cast<LeaderboardQuerySt**>(
                std::malloc(newCapacity *
                            sizeof(LeaderboardQuerySt*)));
        if (queries.data) {
            std::memcpy(newData, queries.data,
                        queries.count *
                            sizeof(LeaderboardQuerySt*));
            std::free(queries.data);
        }
        queries.capacity = newCapacity;
        queries.data = newData;
    }
    queries.data[queries.count] = query;
    queries.count++;
    pthread_mutex_unlock(gameServiceMutex);
}

// 0x325924: tail forward.
void LIB_GameServiceCancelLeaderboardQuery(int queryId) {
    WarGameService_CancelLeaderboardQuery(queryId);
}

// 0x325A5C: tail forward (bools masked to 1 bit, TERAMATI).
void LIB_GameServiceSubmitLeaderboardQuery(
    const char* id, int start, int count, int timeSpan,
    bool friendsOnly, bool ascending) {
    WarGameService_SubmitLeaderboardQuery(
        id, start, count, timeSpan, friendsOnly, ascending);
}

// 0x325C18: find the queued query by id; on a hit with
// count >= 1, hand back a deep copy in *out (queryId of the
// copy left 0, TERAMATI: only count/scores/names filled),
// remove the queued entry via memmove and return true.
// The queued struct/arrays/names leak (never freed).
// count < 1: entry removed, true returned, *out untouched.
// No hit: false, *out untouched.
bool LIB_LeaderboardQueryFinished(int queryId,
                                  LeaderboardQuerySt*& out) {
    pthread_mutex_lock(gameServiceMutex);
    bool finished = false;
    for (int i = 0; i < queries.count; i++) {
        LeaderboardQuerySt* query = queries.data[i];
        if (query->queryId != queryId)
            continue;
        if (query->count >= 1) {
            LeaderboardQuerySt* copy = new LeaderboardQuerySt;
            copy->queryId = 0;
            copy->count = query->count;
            copy->scores = nullptr;
            copy->names = nullptr;
            out = copy;
            copy->scores = new float[query->count];
            copy->names = new char*[query->count];
            for (int j = 0; j < query->count; j++) {
                copy->scores[j] = query->scores[j];
                copy->names[j] = ::strdup(query->names[j]);
            }
        }
        std::memmove(&queries.data[i], &queries.data[i + 1],
                     (queries.count - 1 - i) *
                         sizeof(LeaderboardQuerySt*));
        queries.count--;
        finished = true;
        break;
    }
    pthread_mutex_unlock(gameServiceMutex);
    return finished;
}

// 0x325DD4: tail forward, void* reinterpreted as bytes.
void LIB_ScreenshotSetData(const void* data, int size) {
    WarGameService_SaveScreenshot(
        static_cast<const unsigned char*>(data), size);
}

// 0x325F54
bool LIB_ScreenshotIsDone() { return ScreenshotIsDone; }

// 0x325F64: setter overload.
void LIB_ScreenshotIsDone(bool done) { ScreenshotIsDone = done; }

// 0x325F78: tail forward.
const char* LIB_GameServiceGetPlayerName() {
    return WarGameService_GetPlayerName();
}
