// Host tests for chunk L46_war_media (war_media.cpp).
// A fake JNI table + stub externals record every call so the
// marshaling order and quirks of the original (VibratePhone
// dispatching through s_ConvertToBitmap, dropped arguments,
// cloud stubs, AppId caching) can be asserted without
// Android. Status: reversed, NOT verified on device.

#include "../source/library/war_media/L46WarMedia.h"

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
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
    std::vector<signed char> bytes;
};

static std::vector<std::string> g_events;
static void Event(const std::string& e) { g_events.push_back(e); }

// ---- stub globals (other TUs in the real build) ------------
static _jobject g_thiz;
_jobject* s_event_globalThiz = &g_thiz;
int windowSize[2] = {1280, 720};
bool AND_AppInitialized = false;

// Defined by L39/L40/L41 in the full library (batch33
// dedupe); this standalone test compiles L46 alone.
_jmethodID* s_PlayMovieInWindow = nullptr;
_jmethodID* s_StopMovie = nullptr;
_jmethodID* s_MovieIsSkippable = nullptr;
_jmethodID* s_IsMoviePlaying = nullptr;
_jmethodID* s_DeleteFile = nullptr;
_jmethodID* s_FileRename = nullptr;
_jmethodID* s_GetDeviceType = nullptr;
_jmethodID* s_GetDeviceInfo = nullptr;
_jmethodID* s_GetAndroidBuildinfo = nullptr;
_jmethodID* s_GetDeviceID = nullptr;
_jmethodID* s_IsAppInstalled = nullptr;
_jmethodID* s_OpenLink = nullptr;
_jmethodID* s_MovieSetText = nullptr;
_jmethodID* s_MovieDisplayText = nullptr;
_jmethodID* s_MovieTextScale = nullptr;
_jmethodID* s_MovieClearText = nullptr;
_jmethodID* s_ScreenSetWakeLock = nullptr;
_jmethodID* s_IsNetworkAvailable = nullptr;
_jmethodID* s_IsWifiAvailable = nullptr;
_jmethodID* s_IsTV = nullptr;
char staticBuildinfo[3][256] = {};  // defined in L41 (batch33)
char staticDeviceID[256] = {};      // defined in L41 (batch33)

static int g_envFetches = 0;
static std::string g_findClassName;
static std::vector<std::pair<std::string, std::string>> g_lookups;
static _jclass g_fakeClass;

struct Call {
    _jmethodID* method = nullptr;
    _jobject* obj = nullptr;
    std::vector<void*> ptrs;
    std::vector<long long> ints;
    double dbl = 0;
};
static std::vector<Call> g_calls;

static unsigned char g_boolResult = 1;
static int g_intResult = 7;
static float g_floatResult = 5.5f;
static _jobject* g_objectResult = nullptr;

static FakeString* MakeString(const char* s) {
    auto* fs = new FakeString();
    fs->value = s;
    return fs;
}

// ---- fake JNI table ----------------------------------------
static _jclass* FakeFindClass(_JNIEnv*, const char* name) {
    g_findClassName = name;
    return &g_fakeClass;
}
static _jmethodID* FakeGetMethodID(_JNIEnv*, _jclass* clazz,
                                   const char* name,
                                   const char* sig) {
    CHECK(clazz == &g_fakeClass);
    g_lookups.emplace_back(name, sig);
    return reinterpret_cast<_jmethodID*>(new int(0));
}
static void FakeDeleteLocalRef(_JNIEnv*, _jobject* obj) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "delete:%p",
                  static_cast<void*>(obj));
    Event(buf);
}
static _jstring* FakeNewStringUTF(_JNIEnv*, const char* s) {
    Event(std::string("newstring:") + s);
    return MakeString(s);
}
static const char* FakeGetStringUTFChars(_JNIEnv*, _jstring* s,
                                         unsigned char*) {
    return static_cast<FakeString*>(s)->value.c_str();
}
static void FakeReleaseStringUTFChars(_JNIEnv*, _jstring*,
                                      const char*) {
    Event("release");
}
static _jbyteArray* FakeNewByteArray(_JNIEnv*, int len) {
    auto* a = new FakeByteArray();
    a->bytes.assign(len, 0);
    Event("newbytearray");
    return a;
}
static void FakeSetByteArrayRegion(_JNIEnv*, _jbyteArray* a,
                                   int start, int len,
                                   const signed char* buf) {
    auto* fa = static_cast<FakeByteArray*>(a);
    for (int i = 0; i < len; ++i)
        fa->bytes[start + i] = buf[i];
    Event("setbytearrayregion");
}

static const void* g_slots[0x688 / 8] = {};
static _JNIEnv g_env{g_slots};

static void InitTable() {
    g_slots[0x30 / 8] =
        reinterpret_cast<const void*>(&FakeFindClass);
    g_slots[0x108 / 8] =
        reinterpret_cast<const void*>(&FakeGetMethodID);
    g_slots[0xb8 / 8] =
        reinterpret_cast<const void*>(&FakeDeleteLocalRef);
    g_slots[0x538 / 8] =
        reinterpret_cast<const void*>(&FakeNewStringUTF);
    g_slots[0x548 / 8] =
        reinterpret_cast<const void*>(&FakeGetStringUTFChars);
    g_slots[0x550 / 8] = reinterpret_cast<const void*>(
        &FakeReleaseStringUTFChars);
    g_slots[0x580 / 8] =
        reinterpret_cast<const void*>(&FakeNewByteArray);
    g_slots[0x680 / 8] = reinterpret_cast<const void*>(
        &FakeSetByteArrayRegion);
}

_JNIEnv* NVThreadGetCurrentJNIEnv() {
    ++g_envFetches;
    return &g_env;
}

static int g_eventType = -1;
static int g_eventValue = 0;
void OS_ApplicationEvent(OSEventType type, void* param) {
    g_eventType = static_cast<int>(type);
    g_eventValue = *static_cast<int*>(param);
}

// ---- _JNIEnv variadic wrappers (stubbed; jni.h on device) --
static Call& Record(_jobject* obj, _jmethodID* method) {
    g_calls.push_back(Call());
    Call& c = g_calls.back();
    c.method = method;
    c.obj = obj;
    CHECK(obj == s_event_globalThiz);
    return c;
}

void _JNIEnv::CallVoidMethod(_jobject* obj, _jmethodID* m, ...) {
    Call& c = Record(obj, m);
    va_list ap;
    va_start(ap, m);
    if (m == s_PlayMovieInWindow) {
        c.ptrs.push_back(va_arg(ap, void*));
        for (int i = 0; i < 4; ++i)
            c.ints.push_back(va_arg(ap, int));
        c.dbl = va_arg(ap, double);
        for (int i = 0; i < 4; ++i)
            c.ints.push_back(va_arg(ap, int));
    } else if (m == s_MovieSetText) {
        c.ptrs.push_back(va_arg(ap, void*));
        c.ints.push_back(va_arg(ap, int));
        c.ints.push_back(va_arg(ap, int));
    } else if (m == s_SendStatEventParam) {
        for (int i = 0; i < 3; ++i)
            c.ptrs.push_back(va_arg(ap, void*));
        c.ints.push_back(va_arg(ap, int));
    } else if (m == s_CreateTextBox) {
        for (int i = 0; i < 5; ++i)
            c.ints.push_back(va_arg(ap, int));
    } else if (m == s_OpenLink || m == s_SendTimedStatEventEnd) {
        c.ptrs.push_back(va_arg(ap, void*));
    } else if (m == s_SendStatEvent) {
        c.ptrs.push_back(va_arg(ap, void*));
        c.ints.push_back(va_arg(ap, int));
    } else if (m == s_StopMovie || m == s_MovieClearText ||
               m == s_MovieDisplayText) {
        // No argument in the original (quirk for the last two).
    } else { // single-int methods incl. s_ConvertToBitmap
             // reached from AND_VibratePhone
        c.ints.push_back(va_arg(ap, int));
    }
    va_end(ap);
}

unsigned char _JNIEnv::CallBooleanMethod(_jobject* obj,
                                         _jmethodID* m, ...) {
    Call& c = Record(obj, m);
    va_list ap;
    va_start(ap, m);
    if (m == s_FileRename || m == s_ServiceAppCommand) {
        c.ptrs.push_back(va_arg(ap, void*));
        c.ptrs.push_back(va_arg(ap, void*));
    } else if (m == s_ServiceAppCommandInt ||
               m == s_ConvertToBitmap) {
        c.ptrs.push_back(va_arg(ap, void*));
        c.ints.push_back(va_arg(ap, int));
    } else if (m == s_DeleteFile || m == s_IsAppInstalled) {
        c.ptrs.push_back(va_arg(ap, void*));
    }
    va_end(ap);
    return g_boolResult;
}

int _JNIEnv::CallIntMethod(_jobject* obj, _jmethodID* m, ...) {
    Call& c = Record(obj, m);
    va_list ap;
    va_start(ap, m);
    if (m == s_GetDeviceInfo)
        c.ints.push_back(va_arg(ap, int));
    else if (m == s_ServiceAppCommandValue) {
        c.ptrs.push_back(va_arg(ap, void*));
        c.ptrs.push_back(va_arg(ap, void*));
    }
    va_end(ap);
    if (m == s_getAvailableMemory)
        return 111;
    if (m == s_getTotalMemory)
        return 222;
    if (m == s_getLowThreshhold)
        return 333;
    return g_intResult;
}

float _JNIEnv::CallFloatMethod(_jobject* obj, _jmethodID* m,
                               ...) {
    Record(obj, m);
    return g_floatResult;
}

_jobject* _JNIEnv::CallObjectMethod(_jobject* obj, _jmethodID* m,
                                    ...) {
    Call& c = Record(obj, m);
    va_list ap;
    va_start(ap, m);
    if (m == s_FileGetArchiveName || m == s_GetAndroidBuildinfo)
        c.ints.push_back(va_arg(ap, int));
    va_end(ap);
    return g_objectResult;
}

static void Reset() {
    g_calls.clear();
    g_events.clear();
    g_envFetches = 0;
    g_boolResult = 1;
    g_intResult = 7;
}

int main() {
    InitTable();

    // ---- AND_MovieInit: class + 46 lookups in order --------
    AND_MovieInit(&g_env);
    CHECK(g_findClassName ==
          "com/wardrumstudios/utils/WarMedia");
    static const char* kExpected[][2] = {
        {"PlayMovie", "(Ljava/lang/String;F)V"},
        {"PlayMovieInFile", "(Ljava/lang/String;FII)V"},
        {"PlayMovieInWindow",
         "(Ljava/lang/String;IIIIFIIIZ)V"},
        {"StopMovie", "()V"},
        {"MovieSetSkippable", "(Z)V"},
        {"IsMoviePlaying", "()I"},
        {"DeleteFile", "(Ljava/lang/String;)Z"},
        {"FileRename",
         "(Ljava/lang/String;Ljava/lang/String;I)Z"},
        {"GetDeviceLocale", "()I"},
        {"GetDeviceType", "()I"},
        {"GetDeviceInfo", "(I)I"},
        {"GetAndroidBuildinfo", "(I)Ljava/lang/String;"},
        {"OBFU_GetDeviceID", "()Ljava/lang/String;"},
        {"FileGetArchiveName", "(I)Ljava/lang/String;"},
        {"IsAppInstalled", "(Ljava/lang/String;)Z"},
        {"OpenLink", "(Ljava/lang/String;)V"},
        {"LoadAllGamesFromCloud", "()V"},
        {"LoadGameFromCloud", "(I[B)Ljava/lang/String;"},
        {"SaveGameToCloud", "(I[BI)V"},
        {"IsCloudAvailable", "()Z"},
        {"NewCloudSaveAvailable", "(I)Z"},
        {"MovieKeepAspectRatio", "(Z)V"},
        {"MovieSetText", "(Ljava/lang/String;ZZ)V"},
        {"MovieDisplayText", "(Z)V"},
        {"MovieClearText", "(Z)V"},
        {"MovieSetTextScale", "(I)V"},
        {"GetSpecialBuildType", "()I"},
        {"SendStatEvent", "(Ljava/lang/String;Z)V"},
        {"SendStatEvent",
         "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/"
         "String;Z)V"},
        {"SendTimedStatEventEnd", "(Ljava/lang/String;)V"},
        {"GetTotalMemory", "()I"},
        {"GetLowThreshhold", "()I"},
        {"GetAvailableMemory", "()I"},
        {"GetScreenWidthInches", "()F"},
        {"GetAppId", "()Ljava/lang/String;"},
        {"ScreenSetWakeLock", "(Z)V"},
        {"ServiceAppCommand",
         "(Ljava/lang/String;Ljava/lang/String;)Z"},
        {"ServiceAppCommandValue",
         "(Ljava/lang/String;Ljava/lang/String;)I"},
        {"ServiceAppCommandInt", "(Ljava/lang/String;I)Z"},
        {"isNetworkAvailable", "()Z"},
        {"isWiFiAvailable", "()Z"},
        {"isTV", "()Z"},
        {"CreateTextBox", "(IIIII)V"},
        {"ConvertToBitmap", "([BI)Z"},
        {"VibratePhone", "(I)V"},
        {"VibratePhoneEffect", "(I)V"},
    };
    CHECK(g_lookups.size() == 46);
    for (size_t i = 0; i < g_lookups.size() && i < 46; ++i) {
        CHECK(g_lookups[i].first == kExpected[i][0]);
        CHECK(g_lookups[i].second == kExpected[i][1]);
    }
    CHECK(s_PlayMovie && s_VibratePhoneEffect &&
          s_PlayMovie != s_PlayMovieInWindow);

    // ---- AND_FileGetArchiveName ----------------------------
    Reset();
    g_objectResult =
        MakeString("/storage/emulated/0/Android/data/x.obb");
    char* name = AND_FileGetArchiveName(OSFArchive_None);
    CHECK(name &&
          std::strcmp(name, "/Android/data/x.obb") == 0);
    CHECK(g_calls.size() == 1 &&
          g_calls[0].method == s_FileGetArchiveName &&
          g_calls[0].ints[0] == 0);
    std::free(name);
    g_objectResult = MakeString("/mnt/android/obb/y");
    name = AND_FileGetArchiveName(
        static_cast<OSFileArchive>(3));
    CHECK(name && std::strcmp(name, "/android/obb/y") == 0);
    CHECK(g_calls.back().ints[0] == 3);
    std::free(name);
    g_objectResult = MakeString("/plain/path");
    name = AND_FileGetArchiveName(OSFArchive_None);
    CHECK(name && std::strcmp(name, "/plain/path") == 0);
    std::free(name);
    g_objectResult = nullptr;
    CHECK(AND_FileGetArchiveName(OSFArchive_None) == nullptr);

    // ---- file delete / rename ------------------------------
    Reset();
    CHECK(AND_FileDelete("a.txt") == 1);
    CHECK(g_calls[0].method == s_DeleteFile);
    CHECK(static_cast<FakeString*>(g_calls[0].ptrs[0])->value ==
          "a.txt");
    g_boolResult = 0;
    CHECK(AND_FileDelete("a.txt") == 0);
    Reset();
    CHECK(AND_FileRename("from", "to", 99) == 1);
    CHECK(g_calls[0].method == s_FileRename);
    CHECK(g_calls[0].ptrs.size() == 2); // int dropped (quirk)
    CHECK(static_cast<FakeString*>(g_calls[0].ptrs[1])->value ==
          "to");

    // ---- simple int/bool getters ---------------------------
    Reset();
    g_intResult = 42;
    CHECK(AND_DeviceLocale() == 42);
    CHECK(g_calls.back().method == s_GetDeviceLocale);
    CHECK(AND_DeviceType() == 42);
    CHECK(g_calls.back().method == s_GetDeviceType);
    CHECK(OS_ServiceIsWifiAvailable());
    CHECK(g_calls.back().method == s_IsWifiAvailable);
    CHECK(OS_ServiceIsNetworkAvailable());
    CHECK(g_calls.back().method == s_IsNetworkAvailable);
    CHECK(AND_DeviceIsTV());
    CHECK(g_calls.back().method == s_IsTV);
    g_boolResult = 2; // any nonzero byte reads true
    CHECK(OS_ServiceIsWifiAvailable());
    g_boolResult = 0;
    CHECK(!AND_DeviceIsTV());
    Reset();
    AND_ScreenSetWakeLock(true);
    CHECK(g_calls[0].method == s_ScreenSetWakeLock &&
          g_calls[0].ints[0] == 1);
    CHECK(AND_GetDeviceInfo(5) == 7);
    CHECK(g_calls.back().method == s_GetDeviceInfo &&
          g_calls.back().ints[0] == 5);
    CHECK(AND_GetSpecialBuildType() == 7);
    CHECK(g_calls.back().method == s_GetSpecialBuildType);
    CHECK(AND_IsMoviePlaying() == 7);
    CHECK(g_calls.back().method == s_IsMoviePlaying);
    CHECK(OS_ScreenGetInches() == 5.5f);
    CHECK(g_calls.back().method == s_getScreenWidthInches);

    // ---- movie playback marshaling -------------------------
    Reset();
    AND_PlayMovie("intro.mp4", true, false, 11, 22, 0.25f);
    CHECK(g_calls.size() == 2);
    CHECK(g_calls[0].method == s_PlayMovieInWindow);
    CHECK(static_cast<FakeString*>(g_calls[0].ptrs[0])->value ==
          "intro.mp4");
    CHECK((g_calls[0].ints ==
           std::vector<long long>{0, 0, 1280, 720, 11, 22, 0,
                                  0}));
    CHECK(g_calls[0].dbl == 0.25);
    CHECK(g_calls[1].method == s_MovieIsSkippable &&
          g_calls[1].ints[0] == 1);
    Reset();
    AND_PlayMovie("intro.mp4", true, true, 1.0f);
    CHECK(g_calls.size() == 1); // first bool ignored (quirk)
    CHECK((g_calls[0].ints ==
           std::vector<long long>{0, 0, 1280, 720, 0, 0, 1,
                                  0}));
    Reset();
    AND_MoviePlayInWindow("w.mp4", 1, 2, 3, 4, false, true, 5,
                          6, 0.5f);
    CHECK(g_calls.size() == 2);
    CHECK((g_calls[0].ints ==
           std::vector<long long>{1, 2, 3, 4, 5, 6, 1, 1}));
    CHECK(g_calls[0].dbl == 0.5);
    CHECK(g_calls[1].method == s_MovieIsSkippable &&
          g_calls[1].ints[0] == 0);
    Reset();
    AND_MovieIsSkippable(true);
    AND_StopMovie();
    CHECK(g_calls[0].method == s_MovieIsSkippable);
    CHECK(g_calls[1].method == s_StopMovie);
    Reset();
    AND_MovieSetText("hello", true, false);
    CHECK(g_calls[0].method == s_MovieSetText);
    CHECK((g_calls[0].ints == std::vector<long long>{1, 0}));
    Reset();
    AND_MovieClearText(true);   // bool dropped (quirk)
    AND_MovieDisplayText(true); // bool dropped (quirk)
    CHECK(g_calls[0].method == s_MovieClearText &&
          g_calls[0].ints.empty());
    CHECK(g_calls[1].method == s_MovieDisplayText &&
          g_calls[1].ints.empty());
    AND_MovieTextScale(3);
    CHECK(g_calls.back().method == s_MovieTextScale &&
          g_calls.back().ints[0] == 3);
    OS_MovieKeepAspectRatio(true);
    CHECK(g_calls.back().method == s_MovieKeepAspectRatio &&
          g_calls.back().ints[0] == 1);

    // ---- device id / buildinfo / app id --------------------
    Reset();
    g_objectResult = MakeString("device-123");
    CHECK(std::strcmp(AND_GetDeviceID(), "device-123") == 0);
    CHECK(g_calls[0].method == s_GetDeviceID);
    g_objectResult = MakeString("samsung");
    CHECK(std::strcmp(AND_GetAndroidBuildinfo(1), "samsung") ==
          0);
    CHECK(g_calls.back().ints[0] == 1);
    CHECK(staticBuildinfo[1] == AND_GetAndroidBuildinfo(1));
    Reset();
    CHECK(std::strcmp(AND_GetAndroidBuildinfo(3), "UNKNOWN") ==
          0);
    CHECK(std::strcmp(AND_GetAndroidBuildinfo(-1), "UNKNOWN") ==
          0);
    CHECK(g_calls.empty() && g_envFetches == 0);
    Reset();
    staticAppId[0] = '\0';
    g_objectResult = MakeString("com.example.game");
    CHECK(std::strcmp(OS_SystemGetAppId(), "com.example.game") ==
          0);
    CHECK(g_calls.size() == 1);
    CHECK(std::strcmp(AND_GetAppId(), "com.example.game") == 0);
    CHECK(g_calls.size() == 1); // cached, no second Java call
    staticAppId[0] = '\0';
    CHECK(std::strcmp(AND_GetAppId(), "com.example.game") == 0);
    CHECK(g_calls.size() == 2);

    // ---- app installed / open link -------------------------
    Reset();
    CHECK(AND_IsAppInstalled("com.x"));
    CHECK(g_calls[0].method == s_IsAppInstalled);
    AND_OpenLink("https://example.invalid");
    CHECK(g_calls.back().method == s_OpenLink);

    // ---- JNI accessors -------------------------------------
    CHECK(AND_GetJNIFunc() ==
          reinterpret_cast<void*>(&NVThreadGetCurrentJNIEnv));
    CHECK(AND_GetJNI() == static_cast<void*>(&g_env));

    // ---- stat events ---------------------------------------
    Reset();
    OS_SendStatEvent("level_start", true);
    CHECK(g_calls[0].method == s_SendStatEvent &&
          g_calls[0].ints[0] == 1);
    OS_SendTimedStatEventEnd("level_start");
    CHECK(g_calls.back().method == s_SendTimedStatEventEnd);
    Reset();
    OS_SendStatEventValue("n", "k", "v", false);
    CHECK(g_calls[0].method == s_SendStatEventParam);
    CHECK(g_calls[0].ptrs.size() == 3 &&
          g_calls[0].ints[0] == 0);
    // Local refs deleted in reverse creation order.
    std::vector<std::string> deletes;
    for (auto& e : g_events)
        if (e.rfind("delete:", 0) == 0)
            deletes.push_back(e);
    CHECK(deletes.size() == 3);
    char buf[64];
    std::snprintf(buf, sizeof(buf), "delete:%p",
                  g_calls[0].ptrs[2]);
    CHECK(deletes[0] == buf);
    std::snprintf(buf, sizeof(buf), "delete:%p",
                  g_calls[0].ptrs[0]);
    CHECK(deletes[2] == buf);
    Reset();
    OS_SendStatEventFlush();
    CHECK(g_calls.empty() && g_envFetches == 0);

    // ---- service app commands ------------------------------
    Reset();
    CHECK(OS_ServiceAppCommand("cmd", "arg"));
    CHECK(g_calls[0].method == s_ServiceAppCommand);
    g_intResult = 9;
    CHECK(OS_ServiceAppCommandValue("cmd", "arg") == 9);
    CHECK(g_calls.back().method == s_ServiceAppCommandValue);
    CHECK(OS_ServiceAppCommandInt("cmd", 77));
    CHECK(g_calls.back().method == s_ServiceAppCommandInt &&
          g_calls.back().ints[0] == 77);

    // ---- memory stats --------------------------------------
    Reset();
    int avail = 0, total = 0, low = 0;
    OS_SystemMemoryStats(&avail, &total, &low);
    CHECK(avail == 111 && total == 222 && low == 333);
    CHECK(g_calls.size() == 3);
    Reset();
    OS_SystemMemoryStats(nullptr, nullptr, nullptr);
    // Available is still queried; the other two are skipped.
    CHECK(g_calls.size() == 1 &&
          g_calls[0].method == s_getAvailableMemory);
    Reset();
    total = 0;
    OS_SystemMemoryStats(nullptr, &total, nullptr);
    CHECK(total == 222 && g_calls.size() == 2);

    // ---- cloud stubs ---------------------------------------
    Reset();
    LoadAllGamesFromCloud();
    CHECK(g_envFetches == 1 && g_calls.empty());
    Reset();
    int size = 0;
    CHECK(LoadGameFromCloud(1, &size) == nullptr);
    SaveGameToCloud(1, "data", 4);
    CHECK(!IsCloudAvailable());
    CHECK(!NewCloudSaveAvailable(1));
    CHECK(g_envFetches == 0 && g_calls.empty());

    // ---- text box / bitmap / vibrate -----------------------
    Reset();
    AND_CreateTextBox(1, 2, 3, 4, 5);
    CHECK(g_calls[0].method == s_CreateTextBox);
    CHECK((g_calls[0].ints ==
           std::vector<long long>{1, 2, 3, 4, 5}));
    Reset();
    char pixels[4] = {1, 2, 3, 4};
    CHECK(AND_CreateBitmap(pixels, 4));
    CHECK(g_calls[0].method == s_ConvertToBitmap &&
          g_calls[0].ints[0] == 4);
    auto* arr = static_cast<FakeByteArray*>(g_calls[0].ptrs[0]);
    CHECK(arr->bytes ==
          std::vector<signed char>({1, 2, 3, 4}));
    Reset();
    AND_VibratePhone(250);
    // Quirk: dispatches through s_ConvertToBitmap.
    CHECK(g_calls[0].method == s_ConvertToBitmap &&
          g_calls[0].method != s_VibratePhone &&
          g_calls[0].ints[0] == 250);
    AND_VibratePhoneEffect(2);
    CHECK(g_calls.back().method == s_VibratePhoneEffect &&
          g_calls.back().ints[0] == 2);

    // ---- network change notify -----------------------------
    AND_AppInitialized = false;
    g_eventType = -1;
    Java_com_wardrumstudios_utils_WarMedia_NativeNotifyNetworkChange(
        &g_env, &g_thiz, 1);
    CHECK(g_eventType == -1);
    AND_AppInitialized = true;
    Java_com_wardrumstudios_utils_WarMedia_NativeNotifyNetworkChange(
        &g_env, &g_thiz, 1);
    CHECK(g_eventType == 25 && g_eventValue == 1);

    if (g_failures == 0)
        std::printf("test_lib_l46_war_media: all checks passed\n");
    return g_failures ? 1 : 0;
}
