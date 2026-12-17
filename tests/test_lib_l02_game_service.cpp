// Host tests for chunk L02_game_service (war_game_service.cpp).
// A fake JNI table + stub externals record every call so the
// marshaling order, exception-check lines and notify-state
// quirks of the original can be asserted without Android.

#include "../source/library/game_service/L02WarGameService.h"

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

static int g_failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++g_failures;                                               \
        }                                                               \
    } while (0)

// ---- fake Java objects -------------------------------------
struct FakeString : _jstring {
    std::string value;
};
struct FakeByteArray : _jbyteArray {
    std::vector<unsigned char> bytes;
};
struct FakeObjectArray : _jobjectArray {
    std::vector<_jobject*> elements;
};
struct FakeBooleanArray : _jbooleanArray {
    std::vector<unsigned char> elems;
};
struct FakeIntArray : _jintArray {
    std::vector<int> elems;
};
struct FakeFloatArray : _jfloatArray {
    std::vector<float> elems;
};

static std::vector<std::string> g_events;
static bool g_exceptionPending = false;
static int g_exceptionChecks = 0;
static int g_describes = 0;
static std::vector<int> g_logLines;
static _jobject* g_serviceObject = new _jobject();
static unsigned char g_booleanResult = 1;
static _jstring* g_playerName = nullptr;

static void Event(const std::string& e) { g_events.push_back(e); }
static int CountEvent(const std::string& e) {
    int n = 0;
    for (auto& x : g_events)
        if (x == e) ++n;
    return n;
}
static int IndexEvent(const std::string& e) {
    for (size_t i = 0; i < g_events.size(); ++i)
        if (g_events[i] == e) return static_cast<int>(i);
    return -1;
}

// ---- stub globals (other TUs in the real build) ------------
_jobject* s_warGameService = nullptr;
_jclass* s_warGameService_class = new _jclass();
static int g_ctorId, g_methodIds[40];
_jmethodID* s_warGameService_ctor =
    reinterpret_cast<_jmethodID*>(&g_ctorId);
_jobject* s_event_globalThiz = new _jobject();
static pthread_mutex_t g_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t* gameServiceMutex = &g_mutex;

#define METHOD_GLOBAL(name, idx)                                        \
    _jmethodID* name =                                                  \
        reinterpret_cast<_jmethodID*>(&g_methodIds[idx])
METHOD_GLOBAL(s_showSignInUI, 0);
METHOD_GLOBAL(s_signOut, 1);
METHOD_GLOBAL(s_showAchievementList, 2);
METHOD_GLOBAL(s_getConnectionStatus, 3);
METHOD_GLOBAL(s_GameServiceExists, 4);
METHOD_GLOBAL(s_unlockAchievement, 5);
METHOD_GLOBAL(s_incrementAchievement, 6);
METHOD_GLOBAL(s_showLeaderboards, 7);
METHOD_GLOBAL(s_showLeaderboard, 8);
METHOD_GLOBAL(s_submitScore, 9);
METHOD_GLOBAL(s_SubmitLeaderboardQueryMethod, 10);
METHOD_GLOBAL(s_CancelLeaderboardQueryMethod, 11);
METHOD_GLOBAL(s_refreshData, 12);
METHOD_GLOBAL(s_resolveState, 13);
METHOD_GLOBAL(s_saveToCloud, 14);
METHOD_GLOBAL(s_loadFromCloud, 15);
METHOD_GLOBAL(s_showSnapshotList, 16);
METHOD_GLOBAL(s_loadSnapshot, 17);
METHOD_GLOBAL(s_loadSnapshotCount, 18);
METHOD_GLOBAL(s_saveSnapshot, 19);
METHOD_GLOBAL(s_deleteSnapshot, 20);
METHOD_GLOBAL(s_deleteAllSnapshots, 21);
METHOD_GLOBAL(s_saveScreenshot, 22);
METHOD_GLOBAL(s_getPlayerName, 23);
METHOD_GLOBAL(s_startQuickGame, 24);
METHOD_GLOBAL(s_startInvitedGame, 25);
METHOD_GLOBAL(s_invitePlayers, 26);
METHOD_GLOBAL(s_sendData, 27);
METHOD_GLOBAL(s_leaveRoom, 28);
METHOD_GLOBAL(s_updateMuliplayer, 29);
METHOD_GLOBAL(s_setPopupView, 30);
#undef METHOD_GLOBAL

static std::map<_jmethodID*, std::string> g_methodNames = {
    {s_showSignInUI, "showSignInUI"},
    {s_signOut, "signOut"},
    {s_unlockAchievement, "unlockAchievement"},
    {s_incrementAchievement, "incrementAchievement"},
    {s_saveSnapshot, "saveSnapshot"},
    {s_deleteSnapshot, "deleteSnapshot"},
    {s_SubmitLeaderboardQueryMethod, "submitLeaderboardQuery"},
    {s_resolveState, "resolveState"},
    {s_saveToCloud, "saveToCloud"},
    {s_saveScreenshot, "saveScreenshot"},
    {s_getPlayerName, "getPlayerName"},
    {s_invitePlayers, "invitePlayers"},
    {s_sendData, "sendData"},
    {s_GameServiceExists, "gameServiceExists"},
    {s_refreshData, "refreshData"},
    {s_startInvitedGame, "startInvitedGame"},
};

// Recorded variadic arguments of the last CallVoidMethod.
struct CallArgs {
    std::string method;
    _jobject* obj = nullptr;
    std::vector<void*> ptrs;
    std::vector<long long> ints;
};
static std::vector<CallArgs> g_calls;

// ---- fake JNI table ----------------------------------------
static JNINativeInterface_ g_table;
static _JNIEnv g_env{&g_table};

_JNIEnv* NVThreadGetCurrentJNIEnv() { return &g_env; }

extern "C" int __android_log_print(int prio, const char* tag,
                                   const char* fmt, ...) {
    CHECK(prio == 3);
    CHECK(std::strcmp(tag, "OSWrapper") == 0);
    CHECK(std::strcmp(fmt, "JNI Exception (line %d):") == 0);
    va_list ap;
    va_start(ap, fmt);
    g_logLines.push_back(va_arg(ap, int));
    va_end(ap);
    Event("log");
    return 0;
}

_jobject* _JNIEnv::NewObject(_jclass* clazz, _jmethodID* method,
                             ...) {
    CHECK(clazz == s_warGameService_class);
    CHECK(method == s_warGameService_ctor);
    va_list ap;
    va_start(ap, method);
    CHECK(va_arg(ap, _jobject*) == s_event_globalThiz);
    va_end(ap);
    Event("NewObject");
    return g_serviceObject;
}

void _JNIEnv::CallVoidMethod(_jobject* obj, _jmethodID* method,
                             ...) {
    CallArgs call;
    call.method = g_methodNames.count(method)
                      ? g_methodNames[method]
                      : "unknown";
    call.obj = obj;
    va_list ap;
    va_start(ap, method);
    // Capture generously; each test reads what it passed.
    // Pointer/int slots alternate per signature, so capture
    // both views of the same registers is impossible; tests
    // below use dedicated capture via g_captureMode.
    extern int g_captureMode;
    if (g_captureMode == 1) { // (jstring)
        call.ptrs.push_back(va_arg(ap, void*));
    } else if (g_captureMode == 2) { // (jstring, int)
        call.ptrs.push_back(va_arg(ap, void*));
        call.ints.push_back(va_arg(ap, int));
    } else if (g_captureMode == 3) { // (jstring,jstring,jbyte[],jlong)
        call.ptrs.push_back(va_arg(ap, void*));
        call.ptrs.push_back(va_arg(ap, void*));
        call.ptrs.push_back(va_arg(ap, void*));
        call.ints.push_back(va_arg(ap, long long));
    } else if (g_captureMode == 4) { // (jstring,int,int,int,uchar,uchar)
        call.ptrs.push_back(va_arg(ap, void*));
        call.ints.push_back(va_arg(ap, int));
        call.ints.push_back(va_arg(ap, int));
        call.ints.push_back(va_arg(ap, int));
        call.ints.push_back(va_arg(ap, int));
        call.ints.push_back(va_arg(ap, int));
    } else if (g_captureMode == 5) { // (jbyte[])
        call.ptrs.push_back(va_arg(ap, void*));
    } else if (g_captureMode == 6) { // (jstring, jbyte[])
        call.ptrs.push_back(va_arg(ap, void*));
        call.ptrs.push_back(va_arg(ap, void*));
    } else if (g_captureMode == 7) { // (uchar)
        call.ints.push_back(va_arg(ap, int));
    } else if (g_captureMode == 8) { // (jstring, jbyte[], uchar)
        call.ptrs.push_back(va_arg(ap, void*));
        call.ptrs.push_back(va_arg(ap, void*));
        call.ints.push_back(va_arg(ap, int));
    } else if (g_captureMode == 9) { // (jstring, jlong)
        call.ptrs.push_back(va_arg(ap, void*));
        call.ints.push_back(va_arg(ap, long long));
    }
    va_end(ap);
    Event("CallVoid:" + call.method);
    g_calls.push_back(call);
}
int g_captureMode = 0;

unsigned char _JNIEnv::CallBooleanMethod(_jobject*,
                                         _jmethodID* method,
                                         ...) {
    Event("CallBoolean:" + g_methodNames[method]);
    return g_booleanResult;
}

_jobject* _JNIEnv::CallObjectMethod(_jobject*,
                                    _jmethodID* method, ...) {
    Event("CallObject:" + g_methodNames[method]);
    return g_playerName;
}

// AND_On* captures
static int g_achCount = -1;
static std::vector<std::string> g_achIds;
static std::vector<int> g_achUnlocked, g_achCurrent, g_achTotal;
void AND_OnAchievementsLoaded(int count, const char** ids,
                              bool* unlocked, int* current,
                              int* total) {
    g_achCount = count;
    for (int i = 0; i < count; ++i) {
        g_achIds.push_back(ids[i]);
        g_achUnlocked.push_back(
            reinterpret_cast<unsigned char*>(unlocked)[i]);
        g_achCurrent.push_back(current[i]);
        g_achTotal.push_back(total[i]);
    }
    Event("AND_OnAchievementsLoaded");
}
static int g_lbId = -1, g_lbCount = -1;
static std::vector<float> g_lbScores;
static std::vector<std::string> g_lbNames;
void AND_OnLeaderboardQuery(int id, int count, float* scores,
                            const char** names) {
    g_lbId = id;
    g_lbCount = count;
    for (int i = 0; i < count; ++i) {
        g_lbScores.push_back(scores[i]);
        g_lbNames.push_back(names[i]);
    }
    Event("AND_OnLeaderboardQuery");
}

static void InitTable() {
    std::memset(&g_table, 0, sizeof(g_table));
    g_table.ExceptionDescribe = [](_JNIEnv*) {
        ++g_describes;
        Event("ExceptionDescribe");
    };
    g_table.NewGlobalRef = [](_JNIEnv*, _jobject* o) {
        Event("NewGlobalRef");
        return o;
    };
    g_table.DeleteGlobalRef = [](_JNIEnv*, _jobject*) {
        Event("DeleteGlobalRef");
    };
    g_table.DeleteLocalRef = [](_JNIEnv*, _jobject*) {
        Event("DeleteLocalRef");
    };
    g_table.NewStringUTF = [](_JNIEnv*, const char* s) {
        Event(std::string("NewStringUTF:") + s);
        auto* str = new FakeString();
        str->value = s;
        return static_cast<_jstring*>(str);
    };
    g_table.GetStringUTFChars =
        [](_JNIEnv*, _jstring* s, unsigned char*) {
            Event("GetStringUTFChars");
            return static_cast<FakeString*>(s)->value.c_str();
        };
    g_table.ReleaseStringUTFChars =
        [](_JNIEnv*, _jstring*, const char*) {
            Event("ReleaseStringUTFChars");
        };
    g_table.GetArrayLength = [](_JNIEnv*, _jarray* a) {
        if (auto* b = dynamic_cast<FakeByteArray*>(a))
            return static_cast<int>(b->bytes.size());
        if (auto* o = dynamic_cast<FakeObjectArray*>(a))
            return static_cast<int>(o->elements.size());
        return 0;
    };
    g_table.GetObjectArrayElement =
        [](_JNIEnv*, _jobjectArray* a, int i) {
            return static_cast<FakeObjectArray*>(a)->elements[i];
        };
    g_table.NewByteArray = [](_JNIEnv*, int n) {
        Event("NewByteArray");
        auto* arr = new FakeByteArray();
        arr->bytes.assign(n, 0);
        return static_cast<_jbyteArray*>(arr);
    };
    g_table.GetBooleanArrayElements =
        [](_JNIEnv*, _jbooleanArray* a, unsigned char*) {
            return static_cast<FakeBooleanArray*>(a)->elems.data();
        };
    g_table.GetIntArrayElements =
        [](_JNIEnv*, _jintArray* a, unsigned char*) {
            return static_cast<FakeIntArray*>(a)->elems.data();
        };
    g_table.GetFloatArrayElements =
        [](_JNIEnv*, _jfloatArray* a, unsigned char*) {
            Event("GetFloatArrayElements");
            return static_cast<FakeFloatArray*>(a)->elems.data();
        };
    g_table.ReleaseBooleanArrayElements =
        [](_JNIEnv*, _jbooleanArray*, unsigned char*, int mode) {
            Event("ReleaseBoolean:" + std::to_string(mode));
        };
    g_table.ReleaseIntArrayElements =
        [](_JNIEnv*, _jintArray*, int*, int mode) {
            Event("ReleaseInt:" + std::to_string(mode));
        };
    g_table.GetByteArrayRegion = [](_JNIEnv*, _jbyteArray* a,
                                    int start, int len,
                                    signed char* buf) {
        Event("GetByteArrayRegion");
        auto* arr = static_cast<FakeByteArray*>(a);
        std::memcpy(buf, arr->bytes.data() + start, len);
    };
    g_table.SetByteArrayRegion =
        [](_JNIEnv*, _jbyteArray* a, int start, int len,
           const signed char* buf) {
            Event("SetByteArrayRegion");
            auto* arr = static_cast<FakeByteArray*>(a);
            std::memcpy(arr->bytes.data() + start, buf, len);
        };
    g_table.ExceptionCheck = [](_JNIEnv*) {
        ++g_exceptionChecks;
        Event("ExceptionCheck");
        return static_cast<unsigned char>(g_exceptionPending);
    };
}

static FakeString* MakeString(const char* s) {
    auto* str = new FakeString();
    str->value = s;
    return str;
}
static FakeByteArray* MakeBytes(std::vector<unsigned char> b) {
    auto* arr = new FakeByteArray();
    arr->bytes = b;
    return arr;
}
static void Reset() {
    g_events.clear();
    g_calls.clear();
    g_logLines.clear();
    g_exceptionChecks = 0;
    g_describes = 0;
    g_exceptionPending = false;
    g_captureMode = 0;
}

int main() {
    InitTable();

    // EnsureInitialized is lazy and runs once; ShowSignInUI
    // then calls Java on the global-ref'd service object.
    WarGameService_ShowSignInUI();
    CHECK(CountEvent("NewObject") == 1);
    CHECK(CountEvent("NewGlobalRef") == 1);
    CHECK(s_warGameService == g_serviceObject);
    CHECK(g_calls.size() == 1 && g_calls[0].method == "showSignInUI");
    CHECK(g_calls[0].obj == g_serviceObject);
    Reset();
    WarGameService_SignOut();
    CHECK(CountEvent("NewObject") == 0);

    // UnlockAchievement: string marshaled, DeleteLocalRef
    // BEFORE exception check; pending exception logs line 348
    // and describes, never clears.
    Reset();
    g_captureMode = 1;
    g_exceptionPending = true;
    WarGameService_UnlockAchievement("ach_1");
    CHECK(IndexEvent("NewStringUTF:ach_1") >= 0);
    CHECK(IndexEvent("DeleteLocalRef") <
          IndexEvent("ExceptionCheck"));
    CHECK(g_logLines.size() == 1 && g_logLines[0] == 348);
    CHECK(g_describes == 1);
    CHECK(static_cast<FakeString*>(g_calls[0].ptrs[0])->value ==
          "ach_1");

    // DeleteSnapshot: opposite order (check before delete),
    // line 623.
    Reset();
    g_captureMode = 1;
    WarGameService_DeleteSnapshot("snap1");
    CHECK(IndexEvent("ExceptionCheck") <
          IndexEvent("DeleteLocalRef"));

    // IncrementAchievement / SubmitScore argument passing.
    Reset();
    g_captureMode = 2;
    WarGameService_IncrementAchievement("ach_2", 7);
    CHECK(g_calls[0].ints[0] == 7);
    Reset();
    g_captureMode = 9;
    WarGameService_SubmitScore("lb_1", 1234567890123LL);
    CHECK(g_calls[0].ints[0] == 1234567890123LL);

    // Bool argument + GameServiceExists ==1 quirk.
    Reset();
    g_captureMode = 7;
    WarGameService_RefreshData(true);
    CHECK(g_calls[0].ints[0] == 1);
    g_booleanResult = 1;
    CHECK(WarGameService_GameServiceExists() == true);
    g_booleanResult = 2; // nonzero but not 1 -> false (quirk)
    CHECK(WarGameService_GameServiceExists() == false);
    g_booleanResult = 0;
    CHECK(WarGameService_GetConnectionStatus() == false);

    // SaveToCloud deletes before check; SaveScreenshot after.
    const unsigned char payload[] = {1, 2, 3, 4};
    Reset();
    g_captureMode = 5;
    WarGameService_SaveToCloud(payload, 4);
    CHECK(IndexEvent("DeleteLocalRef") <
          IndexEvent("ExceptionCheck"));
    CHECK(static_cast<FakeByteArray*>(g_calls[0].ptrs[0])
              ->bytes ==
          std::vector<unsigned char>({1, 2, 3, 4}));
    Reset();
    g_captureMode = 5;
    WarGameService_SaveScreenshot(payload, 4);
    CHECK(IndexEvent("ExceptionCheck") <
          IndexEvent("DeleteLocalRef"));

    // SaveSnapshot: name/description/data + int as jlong,
    // check (599) before the three deletes.
    Reset();
    g_captureMode = 3;
    g_exceptionPending = true;
    WarGameService_SaveSnapshot("name", "desc", payload, 4, -5);
    CHECK(g_calls[0].ints[0] == -5);
    CHECK(static_cast<FakeString*>(g_calls[0].ptrs[0])->value ==
          "name");
    CHECK(static_cast<FakeString*>(g_calls[0].ptrs[1])->value ==
          "desc");
    CHECK(g_logLines.size() == 1 && g_logLines[0] == 599);
    CHECK(CountEvent("DeleteLocalRef") == 3);
    CHECK(IndexEvent("ExceptionCheck") <
          IndexEvent("DeleteLocalRef"));

    // SubmitLeaderboardQuery argument order incl. both bools.
    Reset();
    g_captureMode = 4;
    WarGameService_SubmitLeaderboardQuery("lb", 10, 20, 3, true,
                                          false);
    CHECK(g_calls[0].ints ==
          std::vector<long long>({10, 20, 3, 1, 0}));

    // AND_SendData marshaling.
    Reset();
    g_captureMode = 8;
    AND_SendData("player9", payload, 4, true);
    CHECK(static_cast<FakeString*>(g_calls[0].ptrs[0])->value ==
          "player9");
    CHECK(g_calls[0].ints[0] == 1);

    // InvitePLayers exception line is 256.
    Reset();
    g_exceptionPending = true;
    AND_InvitePLayers();
    CHECK(g_logLines.size() == 1 && g_logLines[0] == 256);

    // GetPlayerName: null -> "default", else malloc'd copy.
    Reset();
    g_playerName = nullptr;
    CHECK(std::strcmp(WarGameService_GetPlayerName(),
                      "default") == 0);
    g_playerName = MakeString("Farhan");
    const char* name = WarGameService_GetPlayerName();
    CHECK(std::strcmp(name, "Farhan") == 0);
    std::free(const_cast<char*>(name));

    // WarGameServiceInit is a no-op.
    Reset();
    WarGameServiceInit(&g_env);
    CHECK(g_events.empty());

    // notifySignInChange ==1 quirk + pending flag.
    WarGameService_notifySignInChange(&g_env, nullptr, 2);
    CHECK(s_isSignedIn == false);
    CHECK(s_isPendingSignInChange == true);
    WarGameService_notifySignInChange(&g_env, nullptr, 1);
    CHECK(s_isSignedIn == true);
    WarGameService_notifySignInFailed(&g_env, nullptr);
    CHECK(s_isSignedIn == false);
    CHECK(s_isPendingSignInFailed == true);

    // notifyStateLoaded: status != 0 stores nothing.
    Reset();
    s_isPendingLoadCompleteNotification = false;
    s_loadedData = {};
    WarGameService_notifyStateLoaded(&g_env, nullptr, 1, 0,
                                     MakeBytes({9, 9}));
    CHECK(s_isPendingLoadCompleteNotification == false);
    CHECK(s_loadedData.data == nullptr);
    WarGameService_notifyStateLoaded(&g_env, nullptr, 0, 0,
                                     MakeBytes({5, 6, 7}));
    CHECK(s_isPendingLoadCompleteNotification == true);
    CHECK(s_loadedData.size == 3);
    CHECK(s_loadedData.hasData == false); // quirk: always 0
    CHECK(s_loadedData.data[0] == 5 && s_loadedData.data[2] == 7);
    // Second load replaces (and frees) the first buffer.
    WarGameService_notifyStateLoaded(&g_env, nullptr, 0, 0,
                                     MakeBytes({8}));
    CHECK(s_loadedData.size == 1 && s_loadedData.data[0] == 8);
    // Null array stores null/0.
    WarGameService_notifyStateLoaded(&g_env, nullptr, 0, 0,
                                     nullptr);
    CHECK(s_loadedData.data == nullptr && s_loadedData.size == 0);

    // notifySnapshotSelected/Loading/CountLoaded.
    WarGameService_notifySnapshotLoading(&g_env, nullptr);
    CHECK(s_isPendingSnapshotLoadingNotification == true);
    WarGameService_notifySnapshotSelected(&g_env, nullptr,
                                          MakeBytes({1, 2}));
    CHECK(s_snapshotData.hasData == true);
    CHECK(s_snapshotData.size == 2);
    CHECK(s_isPendingSnapshotSelectedNotification == true);
    WarGameService_notifySnapshotSelected(&g_env, nullptr,
                                          nullptr);
    CHECK(s_snapshotData.hasData == false);
    CHECK(s_snapshotData.data == nullptr);
    Reset();
    g_exceptionPending = true;
    WarGameService_notifySnapshotCountLoaded(&g_env, nullptr, 42);
    CHECK(s_snapshotCount == 42);
    CHECK(g_logLines.size() == 1 && g_logLines[0] == 665);

    // notifyAchievementsLoaded end to end.
    Reset();
    auto* ids = new FakeObjectArray();
    ids->elements = {MakeString("a1"), MakeString("a2")};
    auto* unlocked = new FakeBooleanArray();
    unlocked->elems = {1, 0};
    auto* current = new FakeIntArray();
    current->elems = {3, 4};
    auto* total = new FakeIntArray();
    total->elems = {10, 10};
    WarGameService_notifyAchievementsLoaded(&g_env, nullptr, ids,
                                            unlocked, current,
                                            total);
    CHECK(g_achCount == 2);
    CHECK(g_achIds == std::vector<std::string>({"a1", "a2"}));
    CHECK(g_achUnlocked == std::vector<int>({1, 0}));
    CHECK(g_achCurrent == std::vector<int>({3, 4}));
    CHECK(CountEvent("ReleaseBoolean:2") == 1);
    CHECK(CountEvent("ReleaseInt:2") == 2);
    CHECK(CountEvent("DeleteGlobalRef") == 2);
    CHECK(CountEvent("ReleaseStringUTFChars") == 2);

    // notifyLeaderboardQuery: double exception check, float
    // elements never released (no release event exists).
    Reset();
    auto* scores = new FakeFloatArray();
    scores->elems = {1.5f, 2.5f};
    auto* names = new FakeObjectArray();
    names->elements = {MakeString("p1"), MakeString("p2")};
    WarGameService_notifyLeaderboardQuery(&g_env, nullptr, 77,
                                          scores, names);
    CHECK(g_lbId == 77 && g_lbCount == 2);
    CHECK(g_lbScores == std::vector<float>({1.5f, 2.5f}));
    CHECK(g_lbNames ==
          std::vector<std::string>({"p1", "p2"}));
    CHECK(g_exceptionChecks == 2);

    // notifyStateConflict: handler resolves -> resolveState
    // called with the name string and resolved bytes.
    Reset();
    g_captureMode = 6;
    s_conflictHandler = [](unsigned char* local, int localSize,
                           unsigned char* server, int serverSize,
                           unsigned char** resolved,
                           int* resolvedSize) {
        CHECK(localSize == 2 && local[0] == 1);
        CHECK(serverSize == 3 && server[2] == 9);
        *resolved = static_cast<unsigned char*>(std::malloc(2));
        (*resolved)[0] = 42;
        (*resolved)[1] = 43;
        *resolvedSize = 2;
    };
    auto* conflictName = MakeString("save1");
    WarGameService_notifyStateConflict(
        &g_env, nullptr, 0, conflictName, MakeBytes({1, 2}),
        MakeBytes({7, 8, 9}));
    CHECK(g_calls.size() == 1 &&
          g_calls[0].method == "resolveState");
    CHECK(g_calls[0].ptrs[0] == conflictName);
    CHECK(static_cast<FakeByteArray*>(g_calls[0].ptrs[1])
              ->bytes ==
          std::vector<unsigned char>({42, 43}));
    // resolvedSize == 0 -> no resolveState call.
    Reset();
    s_conflictHandler = [](unsigned char*, int, unsigned char*,
                           int, unsigned char** resolved,
                           int* resolvedSize) {
        *resolved = nullptr;
        *resolvedSize = 0;
    };
    WarGameService_notifyStateConflict(&g_env, nullptr, 0,
                                       conflictName,
                                       MakeBytes({1}),
                                       MakeBytes({2}));
    CHECK(g_calls.empty());

    // Java notifyConflict copies both arrays and discards
    // them (no handler, no store) — just the two region reads.
    Reset();
    Java_com_wardrumstudios_utils_WarGameSerice_notifyConflict(
        &g_env, nullptr, MakeBytes({1}), MakeBytes({2, 3}));
    CHECK(CountEvent("GetByteArrayRegion") == 2);
    CHECK(g_calls.empty());
    Reset();
    Java_com_wardrumstudios_utils_WarGameSerice_notifyConflict(
        &g_env, nullptr, nullptr, nullptr);
    CHECK(CountEvent("GetByteArrayRegion") == 0);

    // Remaining no-arg wrappers reach their Java methods.
    Reset();
    WarGameService_ShowAchievementList();
    WarGameService_ShowLeaderboards();
    WarGameService_LoadFromCloud();
    WarGameService_ShowSnapshotList();
    WarGameService_LoadSnapshot();
    WarGameService_LoadSnapshotCount();
    WarGameService_DeleteAllSnapshots();
    AND_StartQuickGame();
    AND_SetPopupView();
    AND_LeaveRoom();
    AND_UpdateMuliplayer();
    CHECK(g_calls.size() == 11);
    Reset();
    g_captureMode = 7;
    AND_StartInvitedGame(false);
    CHECK(g_calls[0].ints[0] == 0);
    Reset();
    g_captureMode = 2; // int captured after a dummy ptr slot
    // CancelLeaderboardQuery passes a single int; capture mode
    // 7 reads one int slot, which is where it lands.
    g_captureMode = 7;
    WarGameService_CancelLeaderboardQuery(55);
    CHECK(g_calls[0].ints[0] == 55);
    Reset();
    g_captureMode = 1;
    WarGameService_ShowLeaderboard("lb_x");
    CHECK(static_cast<FakeString*>(g_calls[0].ptrs[0])->value ==
          "lb_x");

    if (g_failures == 0)
        std::printf("ALL TESTS PASSED\n");
    else
        std::printf("%d FAILURES\n", g_failures);
    return g_failures ? 1 : 0;
}
