// Host tests L42_os_android (20 fungsi). Stub: JNI table _JNIEnv,
// _JNIEnv::Call*Method/NewObject (asm label mangled asli),
// NVThreadGetCurrentJNIEnv, __android_log_print, OS_ApplicationEvent,
// LIB_InputEvent, gettimeofday/clock_gettime/localtime_r/usleep
// (asm label, meng-override libc untuk TU ini). Reversed != verified.
#undef NDEBUG
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

#include "../source/library/os_android/L42AndMisc.h"

// Defined by L40 in the full library (batch33 dedupe).
double base_time = 0.0;

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)
bool Near(double a, double b) { double d = a - b; return d < 1e-9 && d > -1e-9; }

// --- fake waktu -------------------------------------------------
long g_tvSec = 0;
long g_tvUsec = 0;
int g_clockId = -1;
long g_clockSec = 0;
std::time_t g_localtimeInput = 0;
std::tm g_tm{};
unsigned int g_usleepArg = 0;
int g_usleepCalls = 0;

// --- fake log ---------------------------------------------------
struct LogCall { int prio; std::string tag; std::string text; };
std::vector<LogCall> g_logs;

// --- fake JNI ---------------------------------------------------
_jobject g_thizObj, g_httpObj, g_httpGlobalObj, g_jurlObj, g_jresultObj;
_jclass g_classObj, g_classGlobalObj;
_jmethodID g_mCtor, g_mGet, g_mPost, g_mGetData, g_mLineFeeds, g_mLocale;
L42JNINativeInterface g_table;
_JNIEnv g_env{&g_table};
int g_localeCode = 0;
jobject g_callObj = nullptr;
jmethodID g_callMethod = nullptr;
jobject g_callArgObj = nullptr;
int g_callArgInt = -1;
int g_newObjectCalls = 0;
jclass g_newObjectClass = nullptr;
jmethodID g_newObjectCtor = nullptr;
jobject g_newObjectArg = nullptr;
jobject g_httpResult = nullptr;
const char* g_httpChars = "";
signed char g_bytes[8] = {1, 2, 0, 4, 5, 6, 7, 8};
int g_arrayLen = 4;
int g_releaseMode = -1;
unsigned char g_exception = 0;
int g_describeCalls = 0;
int g_deleteLocalCalls = 0;
std::string g_findClassName;
std::vector<std::string> g_methodNames;
std::vector<std::string> g_methodSigs;
std::string g_newStringArg;

jclass FakeFindClass(_JNIEnv*, const char* name) {
    g_findClassName = name;
    return &g_classObj;
}
jobject FakeNewGlobalRef(_JNIEnv*, jobject obj) {
    if (obj == static_cast<jobject>(&g_classObj)) return &g_classGlobalObj;
    if (obj == &g_httpObj) return &g_httpGlobalObj;
    return obj;
}
jmethodID FakeGetMethodID(_JNIEnv*, jclass, const char* name, const char* sig) {
    g_methodNames.emplace_back(name);
    g_methodSigs.emplace_back(sig);
    if (!std::strcmp(name, "<init>")) return &g_mCtor;
    if (!std::strcmp(name, "HttpGet")) return &g_mGet;
    if (!std::strcmp(name, "HttpPost")) return &g_mPost;
    if (!std::strcmp(name, "HttpGetData")) return &g_mGetData;
    return &g_mLineFeeds;
}
jstring FakeNewStringUTF(_JNIEnv*, const char* s) {
    g_newStringArg = s;
    return reinterpret_cast<jstring>(&g_jurlObj);
}
void FakeDeleteLocalRef(_JNIEnv*, jobject) { ++g_deleteLocalCalls; }
const char* FakeGetStringUTFChars(_JNIEnv*, jstring, unsigned char*) {
    return g_httpChars;
}
void FakeReleaseStringUTFChars(_JNIEnv*, jstring, const char*) {}
int FakeGetArrayLength(_JNIEnv*, jobject) { return g_arrayLen; }
signed char* FakeGetByteArrayElements(_JNIEnv*, jbyteArray, unsigned char*) {
    return g_bytes;
}
void FakeReleaseByteArrayElements(_JNIEnv*, jbyteArray, signed char*, int mode) {
    g_releaseMode = mode;
}
unsigned char FakeExceptionCheck(_JNIEnv*) { return g_exception; }
void FakeExceptionDescribe(_JNIEnv*) { ++g_describeCalls; }

// --- fake event -------------------------------------------------
std::string g_eventOrder;
int g_appType = -1, g_libType = -1;
L42TouchAppEvent g_appEvent{};
L42TouchLibEvent g_libEvent{};
} // namespace

// --- stub eksternal ---------------------------------------------
extern "C" int __android_log_print(int prio, const char* tag,
                                   const char* fmt, ...) {
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    g_logs.push_back({prio, tag, buf});
    return 0;
}
_JNIEnv* NVThreadGetCurrentJNIEnv() { return &g_env; }
void OS_ApplicationEvent(OSEventType type, void* param) {
    g_eventOrder += 'A';
    g_appType = static_cast<int>(type);
    g_appEvent = *static_cast<L42TouchAppEvent*>(param);
}
void LIB_InputEvent(OSEventType type, void* param) {
    g_eventOrder += 'L';
    g_libType = static_cast<int>(type);
    g_libEvent = *static_cast<L42TouchLibEvent*>(param);
}
jobject FakeNewObject(_JNIEnv*, jclass clazz, jmethodID ctor, ...)
    asm("_ZN7_JNIEnv9NewObjectEP7_jclassP10_jmethodIDz");
jobject FakeNewObject(_JNIEnv*, jclass clazz, jmethodID ctor, ...) {
    va_list ap;
    va_start(ap, ctor);
    g_newObjectArg = va_arg(ap, jobject);
    va_end(ap);
    ++g_newObjectCalls;
    g_newObjectClass = clazz;
    g_newObjectCtor = ctor;
    return &g_httpObj;
}
int FakeCallInt(_JNIEnv*, jobject obj, jmethodID method, ...)
    asm("_ZN7_JNIEnv13CallIntMethodEP8_jobjectP10_jmethodIDz");
int FakeCallInt(_JNIEnv*, jobject obj, jmethodID method, ...) {
    g_callObj = obj;
    g_callMethod = method;
    return g_localeCode;
}
jobject FakeCallObject(_JNIEnv*, jobject obj, jmethodID method, ...)
    asm("_ZN7_JNIEnv16CallObjectMethodEP8_jobjectP10_jmethodIDz");
jobject FakeCallObject(_JNIEnv*, jobject obj, jmethodID method, ...) {
    va_list ap;
    va_start(ap, method);
    g_callArgObj = va_arg(ap, jobject);
    va_end(ap);
    g_callObj = obj;
    g_callMethod = method;
    return g_httpResult;
}
void FakeCallVoid(_JNIEnv*, jobject obj, jmethodID method, ...)
    asm("_ZN7_JNIEnv14CallVoidMethodEP8_jobjectP10_jmethodIDz");
void FakeCallVoid(_JNIEnv*, jobject obj, jmethodID method, ...) {
    va_list ap;
    va_start(ap, method);
    g_callArgInt = va_arg(ap, int);
    va_end(ap);
    g_callObj = obj;
    g_callMethod = method;
}
int FakeGetTimeOfDay(timeval* tv, void*) asm("gettimeofday");
int FakeGetTimeOfDay(timeval* tv, void*) {
    tv->tv_sec = g_tvSec;
    tv->tv_usec = g_tvUsec;
    return 0;
}
int FakeClockGetTime(int clk, timespec* ts) asm("clock_gettime");
int FakeClockGetTime(int clk, timespec* ts) {
    g_clockId = clk;
    ts->tv_sec = g_clockSec;
    ts->tv_nsec = 123;
    return 0;
}
std::tm* FakeLocaltimeR(const std::time_t* t, std::tm* out) asm("localtime_r");
std::tm* FakeLocaltimeR(const std::time_t* t, std::tm* out) {
    g_localtimeInput = *t;
    *out = g_tm;
    return out;
}
int FakeUsleep(unsigned int usec) asm("usleep");
int FakeUsleep(unsigned int usec) {
    g_usleepArg = usec;
    ++g_usleepCalls;
    return 0;
}

namespace {
void InstallTable() {
    g_table.slots[kL42JniFindClass] = reinterpret_cast<void*>(&FakeFindClass);
    g_table.slots[kL42JniExceptionDescribe] =
        reinterpret_cast<void*>(&FakeExceptionDescribe);
    g_table.slots[kL42JniNewGlobalRef] =
        reinterpret_cast<void*>(&FakeNewGlobalRef);
    g_table.slots[kL42JniDeleteLocalRef] =
        reinterpret_cast<void*>(&FakeDeleteLocalRef);
    g_table.slots[kL42JniGetMethodID] =
        reinterpret_cast<void*>(&FakeGetMethodID);
    g_table.slots[kL42JniNewStringUTF] =
        reinterpret_cast<void*>(&FakeNewStringUTF);
    g_table.slots[kL42JniGetStringUTFChars] =
        reinterpret_cast<void*>(&FakeGetStringUTFChars);
    g_table.slots[kL42JniReleaseStringUTFChars] =
        reinterpret_cast<void*>(&FakeReleaseStringUTFChars);
    g_table.slots[kL42JniGetArrayLength] =
        reinterpret_cast<void*>(&FakeGetArrayLength);
    g_table.slots[kL42JniGetByteArrayElements] =
        reinterpret_cast<void*>(&FakeGetByteArrayElements);
    g_table.slots[kL42JniReleaseByteArrayElements] =
        reinterpret_cast<void*>(&FakeReleaseByteArrayElements);
    g_table.slots[kL42JniExceptionCheck] =
        reinterpret_cast<void*>(&FakeExceptionCheck);
}
void ResetTouch() {
    std::memset(Points, 0, sizeof(Points));
    std::memset(pointers, 0, sizeof(pointers));
    g_eventOrder.clear();
    base_time = 1000.0;
    g_tvSec = 1010;
    g_tvUsec = 500000; // AccurateNow() == 10.5
}
} // namespace

int main() {
    InstallTable();
    L42_s_event_globalThiz = &g_thizObj;
    s_GetDeviceLocale = &g_mLocale;

    // OS_DebugOut / OS_DebugBreak
    OS_DebugOut("halo");
    CHECK(g_logs.size() == 1 && g_logs[0].prio == 3 &&
          g_logs[0].tag == "OSWrapper" && g_logs[0].text == "halo");
    pid_t pid = fork();
    if (pid == 0) {
        OS_DebugBreak();
        _exit(42); // tak boleh tercapai
    }
    int status = 0;
    waitpid(pid, &status, 0);
    CHECK(WIFSIGNALED(status));

    // OS_LanguageUserSelected: tabel + di luar rentang
    const int want[10] = {0, 7, 8, 10, 5, 14, 15, 18, 19, 11};
    for (int i = 0; i < 10; ++i) {
        g_localeCode = i;
        CHECK(OS_LanguageUserSelected() == want[i]);
        CHECK(userSelectedLanguage == want[i]);
    }
    CHECK(g_callObj == &g_thizObj && g_callMethod == &g_mLocale);
    g_localeCode = 10;
    CHECK(OS_LanguageUserSelected() == 0);
    g_localeCode = -1;
    CHECK(OS_LanguageUserSelected() == 0);
    deviceRegion = 77;
    CHECK(OS_LanguageDeviceRegion() == 77);

    // AND_TouchInitialize (noop) + AND_TimeInitialize
    AND_TouchInitialize();
    g_tvSec = 2000;
    g_tvUsec = 250000;
    AND_TimeInitialize();
    CHECK(Near(base_time, 2000.25));

    // OS_TimeAccurate normal + quirk usec di luar [0,1e6]
    base_time = 1000.0;
    g_tvSec = 1010;
    g_tvUsec = 500000;
    CHECK(Near(OS_TimeAccurate(), 10.5));
    g_tvSec = 1020;
    g_tvUsec = 2000000; // frac dari last (1010.5) + 0.00033
    CHECK(Near(OS_TimeAccurate(), 20.50033));
    g_tvUsec = -5; // negatif juga quirk; last=1020.50033
    CHECK(Near(OS_TimeAccurate(), 20.50066));

    // OS_ThreadSleep: argumen diteruskan apa adanya ke usleep
    OS_ThreadSleep(5000);
    CHECK(g_usleepCalls == 1 && g_usleepArg == 5000);

    // Pointer
    CHECK(OS_PointerGetNumber() == 2);
    OS_PointerLock(true);
    OS_PointerLock(false);
    CHECK(OS_PointerGetType(0) == 2 && OS_PointerGetType(1) == 2);
    CHECK(OS_PointerGetType(2) == -1 && OS_PointerGetType(-1) == -1);

    // OS_TimeMS + saturasi fcvtzu
    base_time = 1000.0;
    g_tvSec = 1010;
    g_tvUsec = 250000;
    CHECK(OS_TimeMS() == 10250u);
    base_time = 2000.0;
    CHECK(OS_TimeMS() == 0u); // negatif -> 0
    base_time = 0.0;
    g_tvSec = 5000000;
    g_tvUsec = 0;
    CHECK(OS_TimeMS() == 0xffffffffu); // > UINT32_MAX -> saturasi

    // OS_GetDateTime
    g_clockSec = 1700000000L;
    g_tm = std::tm{};
    g_tm.tm_mon = 11;
    g_tm.tm_mday = 31;
    g_tm.tm_year = 124;
    g_tm.tm_hour = 23;
    g_tm.tm_min = 59;
    g_tm.tm_sec = 58;
    DateTime dt{};
    OS_GetDateTime(&dt);
    CHECK(g_clockId == 0 && g_localtimeInput == 1700000000);
    CHECK(dt.month == 12 && dt.day == 31 && dt.year == 2024);
    CHECK(dt.hour == 23 && dt.minute == 59 && dt.second == 58);
    CHECK(dt.field24 == 0);
    g_tm.tm_sec = 250; // pin quirk tm_sec/100
    OS_GetDateTime(&dt);
    CHECK(dt.second == 250 && dt.field24 == 2);

    // AND_TouchEvent type 1: app event lalu lib event
    ResetTouch();
    AND_TouchEvent(1, 0, 10, 20);
    CHECK(g_eventOrder == "AL" && g_appType == 3 && g_libType == 4);
    CHECK(g_appEvent.id == 0 && g_appEvent.oldX == 0 && g_appEvent.oldY == 0);
    CHECK(g_appEvent.x == 10 && g_appEvent.y == 20);
    CHECK(Near(g_appEvent.time, 10.5) && g_appEvent.field20 == 0);
    CHECK(g_libEvent.id == 0 && g_libEvent.x == 10 && g_libEvent.y == 20);
    CHECK(g_libEvent.state == 0 && Near(g_libEvent.time, 10.5));
    CHECK(Points[0].x == 10 && Points[0].y == 20 && Points[0].state == 0);
    CHECK(Near(Points[0].times[0], 10.5) && Points[0].timeIndex == 1);
    CHECK(pointers[0].x == 10 && pointers[0].y == 20 && pointers[0].field20 == 0);
    // type 1 posisi sama: hanya lib, timeIndex toggle balik
    g_eventOrder.clear();
    AND_TouchEvent(1, 0, 10, 20);
    CHECK(g_eventOrder == "L");
    CHECK(Near(Points[0].times[1], 10.5) && Points[0].timeIndex == 0);
    // type 2: old=-1,-1, state 2, posisi tertimpa (quirk)
    g_eventOrder.clear();
    AND_TouchEvent(2, 1, 30, 40);
    CHECK(g_eventOrder == "AL");
    CHECK(g_appEvent.oldX == -1 && g_appEvent.oldY == -1);
    CHECK(g_libEvent.state == 2 && g_libEvent.x == 30 && g_libEvent.y == 40);
    CHECK(Points[1].x == 30 && Points[1].state == 2);
    // type 2 ke -1,-1: tanpa app event
    g_eventOrder.clear();
    AND_TouchEvent(2, 1, -1, -1);
    CHECK(g_eventOrder == "L" && g_libEvent.x == -1 && g_libEvent.state == 2);
    // type lain (3): hanya app event saat bergerak
    g_eventOrder.clear();
    AND_TouchEvent(3, 0, 11, 20);
    CHECK(g_eventOrder == "A" && Points[0].x == 11);
    g_eventOrder.clear();
    AND_TouchEvent(3, 0, 11, 20);
    CHECK(g_eventOrder.empty());
    // type 4 sama seperti type 1
    g_eventOrder.clear();
    Points[0].state = 9;
    AND_TouchEvent(4, 0, 11, 20);
    CHECK(g_eventOrder == "L" && Points[0].state == 0 && g_libEvent.state == 0);

    // WarHttpInit: FindClass + global ref + 5 GetMethodID berurutan
    WarHttpInit(&g_env);
    CHECK(g_findClassName == "com/wardrumstudios/utils/WarHttp");
    CHECK(s_warHttp_class == &g_classGlobalObj);
    CHECK(g_methodNames.size() == 5);
    CHECK(g_methodNames[0] == "<init>" &&
          g_methodSigs[0] == "(Lcom/wardrumstudios/utils/WarBase;)V");
    CHECK(g_methodNames[1] == "HttpGet" && g_methodNames[2] == "HttpPost");
    CHECK(g_methodSigs[1] == "(Ljava/lang/String;)Ljava/lang/String;");
    CHECK(g_methodNames[3] == "HttpGetData" &&
          g_methodSigs[3] == "(Ljava/lang/String;)[B");
    CHECK(g_methodNames[4] == "AddHttpGetLineFeeds" && g_methodSigs[4] == "(Z)V");
    CHECK(s_warHttp_ctor == &g_mCtor && s_warHttpGet == &g_mGet &&
          s_warHttpPost == &g_mPost && s_warHttpGetData == &g_mGetData &&
          s_warAddLineFeeds == &g_mLineFeeds);

    // WarHttp_EnsureInitialized + idempoten + exception baris 49
    s_warHttp = nullptr;
    g_exception = 0;
    WarHttp_EnsureInitialized();
    CHECK(g_newObjectCalls == 1 && g_newObjectClass == &g_classGlobalObj);
    CHECK(g_newObjectCtor == &g_mCtor && g_newObjectArg == &g_thizObj);
    CHECK(s_warHttp == &g_httpGlobalObj);
    WarHttp_EnsureInitialized();
    CHECK(g_newObjectCalls == 1);
    s_warHttp = nullptr;
    g_exception = 1;
    g_logs.clear();
    g_describeCalls = 0;
    WarHttp_EnsureInitialized();
    CHECK(g_logs.size() == 1 &&
          g_logs[0].text == "JNI Exception (line 49):" && g_describeCalls == 1);
    g_exception = 0;

    // War_HttpGet / War_HttpPost
    g_httpResult = &g_jresultObj;
    g_httpChars = "hello";
    g_deleteLocalCalls = 0;
    const char* got = War_HttpGet("http://x/get");
    CHECK(got != nullptr && !std::strcmp(got, "hello"));
    CHECK(g_callMethod == &g_mGet && g_callObj == &g_httpGlobalObj);
    CHECK(g_newStringArg == "http://x/get");
    CHECK(g_callArgObj == static_cast<jobject>(reinterpret_cast<jstring>(&g_jurlObj)));
    CHECK(g_deleteLocalCalls == 1);
    std::free(const_cast<char*>(got));
    g_httpChars = "posted";
    const char* posted = War_HttpPost("http://x/post");
    CHECK(posted != nullptr && !std::strcmp(posted, "posted"));
    CHECK(g_callMethod == &g_mPost);
    std::free(const_cast<char*>(posted));
    // exception: baris Get 103, Post 81
    g_exception = 1;
    g_logs.clear();
    got = War_HttpGet("u");
    CHECK(g_logs.size() == 1 && g_logs[0].text == "JNI Exception (line 103):");
    std::free(const_cast<char*>(got));
    g_logs.clear();
    posted = War_HttpPost("u");
    CHECK(g_logs.size() == 1 && g_logs[0].text == "JNI Exception (line 81):");
    std::free(const_cast<char*>(posted));
    g_exception = 0;

    // War_HttpGetData: byte[] + null + exception baris 126
    g_httpResult = &g_jresultObj;
    g_arrayLen = 4;
    char* data = nullptr;
    CHECK(War_HttpGetData("http://x/data", &data) == 4u);
    CHECK(g_callMethod == &g_mGetData);
    CHECK(data != nullptr && data[0] == 1 && data[1] == 2 && data[2] == 0 &&
          data[3] == 4);
    CHECK(g_releaseMode == 2);
    std::free(data);
    g_httpResult = nullptr;
    char sentinel = 0;
    data = &sentinel;
    CHECK(War_HttpGetData("u", &data) == 0u);
    CHECK(data == &sentinel); // tak disentuh saat null
    g_httpResult = &g_jresultObj;
    g_exception = 1;
    g_logs.clear();
    CHECK(War_HttpGetData("u", &data) == 4u);
    CHECK(g_logs.size() == 1 && g_logs[0].text == "JNI Exception (line 126):");
    std::free(data);
    g_exception = 0;

    // War_AddHttpGetLineFeeds
    War_AddHttpGetLineFeeds(true);
    CHECK(g_callMethod == &g_mLineFeeds && g_callArgInt == 1);
    War_AddHttpGetLineFeeds(false);
    CHECK(g_callArgInt == 0);

    if (g_failures == 0) std::printf("ALL PASS\n");
    return g_failures ? 1 : 0;
}
