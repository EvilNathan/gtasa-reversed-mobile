// Tes host L28 nv_libs. Stub eksternal HANYA di file ini.
#include "../source/library/nv_libs/L28NvEventQuat.h"

#include <cmath>
#include <csignal>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <unistd.h>

static int g_failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            ++g_failures;                                               \
        }                                                               \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 1e-5f)

// ---- Stub global eksternal ----
// s_vm storage tunggal asli _ZL4s_vm milik L30 (batch27);
// di tes L28 saja, stub definisinya di sini.
_JavaVM *s_vm asm("_ZL4s_vm") = nullptr;
_JavaVM *globalVM = nullptr;
bool DoInitGraphics = false;
bool capsLockOn = false;
int IsAndroidPaused = 0;
jmethodID s_getGamepadType = nullptr;
jmethodID s_getGamepadButtons = nullptr;
jmethodID s_getGamepadAxis = nullptr;
jmethodID s_getGamepadTrack = nullptr;
jclass WarKeyboard_class = nullptr;
jmethodID s_ShowKeyboard = nullptr;
jmethodID s_IsKeyboardShown = nullptr;
jclass s_warHttp_class = nullptr;
jmethodID s_warHttp_ctor = nullptr;
jmethodID s_warHttpGet = nullptr;
jmethodID s_warHttpPost = nullptr;
jmethodID s_warHttpGetData = nullptr;
jmethodID s_warAddLineFeeds = nullptr;

// ---- Stub fungsi eksternal ----
static int g_logCount = 0;
extern "C" int __android_log_print(int, const char *, const char *, ...) {
    ++g_logCount;
    return 0;
}

static _JNIEnv *g_env = nullptr;
static bool g_boolResult = true;
static int g_callBoolCount = 0;
static int g_callVoidCount = 0;
static _jobject g_rawObj;
static _jobject g_thizObj;

jboolean _JNIEnv::CallBooleanMethod(jobject, jmethodID, ...) {
    ++g_callBoolCount;
    return g_boolResult ? 1 : 0;
}
jobject _JNIEnv::CallObjectMethod(jobject, jmethodID, ...) {
    return &g_rawObj;
}
jint _JNIEnv::CallIntMethod(jobject, jmethodID, ...) { return 3; }
void _JNIEnv::CallVoidMethod(jobject, jmethodID, ...) { ++g_callVoidCount; }

_JNIEnv *NVThreadGetCurrentJNIEnv() { return g_env; }
static jobject g_apkObj = nullptr;
void NvAPKInit(jobject obj) { g_apkObj = obj; }
static volatile bool g_appMainGo = false;
int NVEventAppMain(int, char **) {
    while (!g_appMainGo)
        usleep(1000);
    NVEvent ev;
    for (;;) {
        if (NVEventGetNextEvent(&ev, 0) && ev.m_type == NV_EVENT_QUIT)
            return 0;
        usleep(1000);
    }
}
static int g_billingInit = 0, g_movieInit = 0, g_utilInit = 0;
void WarBillingInit(_JNIEnv *) { ++g_billingInit; }
void AND_MovieInit(_JNIEnv *) { ++g_movieInit; }
void NvUtilInit() { ++g_utilInit; }
jboolean WarGamepad_ProcessTouchpadAsPointer(_JNIEnv *, jobject, jobject,
                                             unsigned char) {
    return 1;
}
static int g_osEventType = -1;
static int g_osEventValue = -1;
void OS_ApplicationEvent(OSEventType type, void *data) {
    g_osEventType = static_cast<int>(type);
    g_osEventValue = data ? *static_cast<int *>(data) : -2;
}
void *NVThreadSpawnProc(void *arg) {
    struct ThreadArg {
        void *reserved;
        void *(*fn)(void *);
        char name[32];
    };
    ThreadArg *a = static_cast<ThreadArg *>(arg);
    void *result = a->fn(nullptr);
    std::free(a);
    return result;
}

// ---- Fake JNI ----
static std::map<std::string, void *> g_pool;
static std::map<void *, std::string> g_names;
static void *Pool(const std::string &name) {
    auto it = g_pool.find(name);
    if (it != g_pool.end())
        return it->second;
    void *p = std::malloc(8);
    g_pool[name] = p;
    g_names[p] = name;
    return p;
}
static int g_registerCount = 0;
static int g_registerTotal = 0;
static signed char g_bytes[] = {'h', 'e', 'l', 'l', 'o', 0};
static _jobject g_dataObj;
static int g_releaseMode = -1;
static int g_deleteGlobal = 0;

static JNINativeInterface MakeTable() {
    JNINativeInterface t{};
    t.FindClass = [](void *, const char *name) {
        return static_cast<jclass>(Pool(std::string("class:") + name));
    };
    t.ExceptionClear = [](void *) {};
    t.NewGlobalRef = [](void *, jobject obj) { return obj; };
    t.DeleteGlobalRef = [](void *, jobject) { ++g_deleteGlobal; };
    t.DeleteLocalRef = [](void *, jobject) {};
    t.GetMethodID = [](void *, jclass, const char *name, const char *) {
        return static_cast<jmethodID>(Pool(std::string("method:") + name));
    };
    t.GetFieldID = [](void *, jclass, const char *name, const char *) {
        return static_cast<jfieldID>(Pool(std::string("field:") + name));
    };
    t.GetObjectField = [](void *, jobject, jfieldID) {
        return static_cast<jobject>(&g_dataObj);
    };
    t.GetIntField = [](void *, jobject, jfieldID field) {
        std::string n = g_names[field];
        if (n == "field:length")
            return 5;
        if (n == "field:width")
            return 64;
        if (n == "field:height")
            return 32;
        return 0;
    };
    t.GetStaticFieldID = [](void *, jclass, const char *name, const char *) {
        return static_cast<jfieldID>(Pool(std::string("sfield:") + name));
    };
    t.GetStaticIntField = [](void *, jclass, jfieldID field) {
        std::string n = g_names[field];
        if (n == "sfield:ACTION_DOWN")
            return 0;
        if (n == "sfield:ACTION_UP")
            return 1;
        if (n == "sfield:ACTION_CANCEL")
            return 3;
        if (n == "sfield:ACTION_POINTER_ID_MASK")
            return 0xff00;
        if (n == "sfield:KEYCODE_BACK")
            return 4;
        if (n == "sfield:KEYCODE_CAPS_LOCK")
            return 115;
        if (n == "sfield:KEYCODE_A")
            return 29;
        return 250;
    };
    t.NewStringUTF = [](void *, const char *) {
        return static_cast<jobject>(Pool("jstring"));
    };
    t.GetByteArrayElements = [](void *, jobject, jboolean *) {
        return g_bytes;
    };
    t.ReleaseByteArrayElements = [](void *, jobject, signed char *, jint mode) {
        g_releaseMode = mode;
    };
    t.RegisterNatives = [](void *, jclass, const void *, jint count) {
        ++g_registerCount;
        g_registerTotal += count;
        return 0;
    };
    return t;
}

static volatile bool g_oldHandlerCalled = false;
static void OldHandler(int, siginfo_t *, void *) { g_oldHandlerCalled = true; }

int main() {
    // ---- Quat ----
    float q[4], r[4];
    NvQuatIdentity(q);
    CHECK(q[0] == 0 && q[3] == 1);
    NvQuatCopy(r, q);
    CHECK(r[3] == 1);
    float axis[3] = {1, 0, 0};
    NvQuatFromAngleAxis(q, 3.14159265f, axis);
    CHECK_F(q[0], 1.0f);
    CHECK_F(q[3], 0.0f);
    NvQuatX(q, 3.14159265f);
    CHECK_F(q[0], 1.0f);
    NvQuatY(q, 3.14159265f);
    CHECK_F(q[1], 1.0f);
    NvQuatZ(q, 3.14159265f);
    CHECK_F(q[2], 1.0f);
    float id[4] = {0, 0, 0, 1};
    NvQuatMult(r, q, id);
    CHECK_F(r[2], 1.0f);
    CHECK_F(NvQuatDot(q, q), 1.0f);
    float big[4] = {0, 0, 0, 2};
    NvQuatNormalize(r, big);
    CHECK_F(r[3], 1.0f);
    float mat[3][3];
    NvQuatConvertTo3x3Mat(mat, id);
    CHECK_F(mat[0][0], 1.0f);
    CHECK_F(mat[1][1], 1.0f);
    CHECK_F(mat[2][2], 1.0f);
    NvQuatFromEuler(q, 0, 0, 0);
    CHECK_F(q[3], 1.0f);
    NvQuatFromEulerReverse(q, 0, 0, 0);
    CHECK_F(q[3], 1.0f);
    NvQuatFromEuler(q, 0.3f, -0.5f, 1.2f);
    CHECK_F(NvQuatDot(q, q), 1.0f);
    NvQuatFromEulerReverse(r, 0.3f, -0.5f, 1.2f);
    // Reverse unit-norm (komposisi Qx*Qy*Qz).
    CHECK_F(r[2], 0.51043195f);
    CHECK_F(r[3], 0.81157414f);
    CHECK(std::fabs(q[2] - r[2]) > 1e-4f);  // Euler != Reverse
    float a[4] = {0, 0, 0, 1}, b[4] = {1, 0, 0, 0};
    NvQuatNLerp(r, a, b, 0.5f);
    CHECK_F(r[0], 0.70710678f);
    CHECK_F(r[3], 0.70710678f);
    float nb[4] = {-1, 0, 0, 0};
    NvQuatNLerp(r, a, nb, 0.5f);  // dot<0, quirk tanda x
    CHECK_F(r[0], -0.70710678f);
    CHECK_F(r[3], 0.70710678f);

    // ---- EventStr ----
    CHECK(std::strcmp(NVEventGetEventStr(NV_EVENT_KEY), "NV_EVENT_KEY") == 0);
    CHECK(std::strcmp(NVEventGetEventStr(NV_EVENT_LOMEM), "NV_EVENT_LOMEM") ==
          0);
    CHECK(std::strcmp(NVEventGetEventStr(static_cast<NVEventType>(99)),
                      "unknown event type!") == 0);

    // ---- JNI_OnLoad + JNIInit ----
    struct sigaction oldSa {};
    oldSa.sa_sigaction = &OldHandler;
    sigemptyset(&oldSa.sa_mask);
    oldSa.sa_flags = SA_SIGINFO;
    sigaction(SIGPIPE, &oldSa, nullptr);

    JNINativeInterface table = MakeTable();
    _JNIEnv env{&table};
    g_env = &env;
    JNIInvokeInterface invoke{};
    invoke.GetEnv = [](void *, void **out, jint) {
        *out = g_env;
        return 0;
    };
    _JavaVM vm{&invoke};
    CHECK(JNI_OnLoad(&vm, nullptr) == 0x00010004);
    CHECK(GetJavaVM() == &vm);
    CHECK(s_vm == &vm);  // storage bersama L30, bukan salinan L28
    CHECK(g_registerTotal == 13);
    Java_com_nvidia_devtech_NvEventQueueActivity_jniNvAPKInit(&env, &g_thizObj,
                                                               &g_rawObj);
    CHECK(g_apkObj == &g_rawObj);

    CHECK(NVEventJNIInit(&env, &g_thizObj, true) == 1);
    CHECK(GetThiz() == &g_thizObj);
    CHECK(AND_GetObj() == &g_thizObj);
    CHECK(NVEventGetPlatformAppHandle() == &g_thizObj);
    CHECK(DoInitGraphics);
    CHECK(g_billingInit == 1 && g_movieInit == 1 && g_utilInit == 1);
    CHECK(s_getGamepadType != nullptr && s_warHttpGet != nullptr);
    CHECK(WarKeyboard_class != nullptr);

    // ---- EGL / orientation / file / texture ----
    NVEventEGLMakeCurrent();
    NVEventEGLUnmakeCurrent();
    NVEventEGLSwapBuffers();
    CHECK(NVEventEGLInit());
    g_boolResult = false;
    CHECK(!NVEventEGLInit());
    g_boolResult = true;
    CHECK(NVEventGetOrientation() == 3);
    char *content = NVEventLoadFile("x.txt");
    CHECK(std::strcmp(content, "hello") == 0);
    delete[] content;
    unsigned char *data = nullptr;
    unsigned int w = 0, h = 0, fmt = 0, type = 0;
    void *tex = NVEventGetTextureData("t.png", data, w, h, fmt, type);
    CHECK(tex == &g_dataObj && w == 64 && h == 32);
    CHECK(fmt == 0x1908 && type == 0x1401);
    CHECK(data == reinterpret_cast<unsigned char *>(g_bytes));
    NVEventReleaseTextureData(tex, data);
    CHECK(g_releaseMode == 2);

    // ---- Insert / GetNext ----
    NVEvent ev;
    CHECK(NVEventGetNextEvent(&ev, 0) == 0);
    CHECK(NVEventGetNextEvent(&ev, 1) == 0);  // timespec masa lalu: langsung
    NVEventSetWindowSize(&env, &g_thizObj, 800, 600);
    CHECK(NVEventGetNextEvent(&ev, 0) == 1);
    CHECK(ev.m_type == NV_EVENT_WINDOW_SIZE && ev.m_data.m_size.m_w == 800 &&
          ev.m_data.m_size.m_h == 600);

    CHECK(NVEventTouchEvent(&env, &g_thizObj, 0, 10, 20) == 1);  // DOWN
    CHECK(NVEventGetNextEvent(&ev, 0) == 1);
    CHECK(ev.m_type == NV_EVENT_TOUCH &&
          ev.m_data.m_touch.m_action == NV_TOUCHACTION_DOWN &&
          ev.m_data.m_touch.m_x == 10.0f);
    NVEventTouchEvent(&env, &g_thizObj, 1, 11, 21);  // UP
    CHECK(NVEventGetNextEvent(&ev, 0) == 1);
    CHECK(ev.m_data.m_touch.m_action == NV_TOUCHACTION_UP);
    NVEventTouchEvent(&env, &g_thizObj, 2, 12, 22);  // MOVE
    CHECK(NVEventGetNextEvent(&ev, 0) == 1);
    CHECK(ev.m_data.m_touch.m_action == NV_TOUCHACTION_MOVE);

    NVEventMultiTouchEvent(&env, &g_thizObj, 0, 1, 1, 2, 3, 4);
    CHECK(NVEventGetNextEvent(&ev, 0) == 1);
    CHECK(ev.m_type == NV_EVENT_MULTITOUCH &&
          ev.m_data.m_multi.m_action ==
              static_cast<NVMultiTouchEventType>(NV_MULTITOUCH_DOWN | 0x100));
    NVEventMultiTouchEvent(&env, &g_thizObj, 6, 0, 5, 6, 7, 8);
    CHECK(NVEventGetNextEvent(&ev, 0) == 1);
    CHECK(ev.m_data.m_multi.m_x1 == 0.0f && ev.m_data.m_multi.m_x2 == 7.0f);
    NVEventMultiTouchEvent(&env, &g_thizObj, 0x106, 0, 5, 6, 7, 8);
    CHECK(NVEventGetNextEvent(&ev, 0) == 1);
    CHECK(ev.m_data.m_multi.m_x2 == 0.0f && ev.m_data.m_multi.m_x1 == 5.0f);
    CHECK(NVEventMultiTouchEvent4(&env, &g_thizObj, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                                  0) == 1);
    CHECK(NVEventGetNextEvent(&ev, 0) == 0);  // Multi4 tidak insert

    // Key: BACK android=4 -> NV_KEYCODE_BACK, dedup, char.
    NVEventKeyEvent(&env, &g_thizObj, 0, 4, 0, 7);
    CHECK(NVEventGetNextEvent(&ev, 0) == 1);
    CHECK(ev.m_type == NV_EVENT_KEY && ev.m_data.m_key.m_code == NV_KEYCODE_BACK &&
          ev.m_data.m_key.m_action == NV_KEYACTION_DOWN &&
          ev.m_data.m_key.metaState == 7);
    NVEventKeyEvent(&env, &g_thizObj, 0, 4, 0, 7);  // duplikat: ditelan
    CHECK(NVEventGetNextEvent(&ev, 0) == 0);
    NVEventKeyEvent(&env, &g_thizObj, 0, 29, 'a', 0);  // A + char
    CHECK(NVEventGetNextEvent(&ev, 0) == 1);
    CHECK(ev.m_data.m_key.m_code == NV_KEYCODE_A);
    CHECK(NVEventGetNextEvent(&ev, 0) == 1);
    CHECK(ev.m_type == NV_EVENT_CHAR && ev.m_data.m_char.m_unichar == 'a');
    NVEventKeyEvent(&env, &g_thizObj, 3, 115, 0, 0);  // caps lock
    CHECK(capsLockOn);
    CHECK(NVEventGetNextEvent(&ev, 0) == 0);

    NVEventAccelerometerEvent(&env, &g_thizObj, 1, 2, 3);
    CHECK(NVEventGetNextEvent(&ev, 0) == 1);
    CHECK(ev.m_type == NV_EVENT_ACCEL && ev.m_data.m_accel.m_z == 3.0f);
    IsAndroidPaused = 1;
    NVEventAccelerometerEvent(&env, &g_thizObj, 1, 2, 3);
    CHECK(NVEventGetNextEvent(&ev, 0) == 0);
    IsAndroidPaused = 0;

    // WaitForEvents / scanForEvents
    NVEventSetWindowSize(&env, &g_thizObj, 1, 1);
    const int want[] = {NV_EVENT_WINDOW_SIZE};
    CHECK(NVEventWaitForEvents(want, 1, 0) == 1);
    CHECK(scanForEvents(nullptr) == false);  // waitTypes sudah dibersihkan
    CHECK(NVEventGetNextEvent(&ev, 0) == 1);
    const int wantKey[] = {NV_EVENT_KEY};
    CHECK(NVEventWaitForEvents(wantKey, 1, 1) == 0);

    // Resume/LowMemory langsung; Pause butuh consumer (javaSync wait).
    NVEventResumeEvent();
    CHECK(NVEventGetNextEvent(&ev, 0) == 1 && ev.m_type == NV_EVENT_RESUME);
    NVLowMemory();
    CHECK(NVEventGetNextEvent(&ev, 0) == 1 && ev.m_type == NV_EVENT_LOMEM);
    pthread_t consumer;
    pthread_create(
        &consumer, nullptr,
        [](void *) -> void * {
            NVEvent e;
            NVEventGetNextEvent(&e, -1);  // ambil PAUSE
            NVEventGetNextEvent(&e, 0);   // sinyal javaSync
            return nullptr;
        },
        nullptr);
    NVEventPauseEvent();
    pthread_join(consumer, nullptr);

    // Unhandled / ImeClosed / sigaction
    NVEvent quitEv{};
    quitEv.m_type = NV_EVENT_QUIT;
    int logsBefore = g_logCount;
    NVEventUnhandledEvent(&quitEv);
    CHECK(g_logCount == logsBefore + 1);
    NVImeClosed();
    CHECK(g_osEventType == 10 && g_osEventValue == 0);
    siginfo info{13, 0, 0};
    android_sigaction(13, &info, nullptr);
    CHECK(g_osEventType == 22 && g_oldHandlerCalled);

    // Queue penuh: slot berikutnya window-size (dilindungi 6..9), maka
    // insert menimpa head+2 tanpa menggeser indeks.
    NVEventSetWindowSize(&env, &g_thizObj, 1, 1);
    for (int i = 0; i < 254; ++i)
        NVEventTouchEvent(&env, &g_thizObj, 2, i, i);
    NVEventTouchEvent(&env, &g_thizObj, 2, 999, 999);
    int drained = 0;
    float thirdX = -1;
    while (NVEventGetNextEvent(&ev, 0)) {
        if (drained == 2)
            thirdX = ev.m_data.m_touch.m_x;
        ++drained;
    }
    CHECK(drained == 255);
    CHECK(thirdX == 999.0f);

    // QuitAndWait + thread utama + Cleanup
    g_appMainGo = true;
    NVEventQuitAndWait();
    CHECK(g_callVoidCount >= 1);  // finish() dari MainLoopThreadFunc
    NVEventCleanup(&env);
    CHECK(GetThiz() == nullptr);
    CHECK(g_deleteGlobal == 1);

    if (g_failures == 0)
        std::printf("ALL PASS\n");
    return g_failures ? 1 : 0;
}
