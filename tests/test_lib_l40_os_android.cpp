// Host test for L40_os_android. Stubs for JNI + other TUs.
#include "../source/library/os_android/L40AndMainService.h"

// Defined by L39/L01 in the full library (batch33 dedupe);
// this standalone test compiles L40 alone, so it provides
// the storage itself.
ANDMutex* fileMutex = nullptr;
ANDMutex* gameServiceMutex = nullptr;
pthread_key_t ANDThreadStorageKey = 0;
bool ANDThread_Initted = false;
jobject s_event_globalThiz = nullptr;  // defined in L39 (batch33)

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <queue>
#include <string>
#include <vector>

// Triase host-suite: side-effect di dalam assert() hilang saat
// -DNDEBUG (Release) -> global tak terinisialisasi -> SEGV.
// Paksa assert selalu dievaluasi.
#undef assert
#define assert(cond)                                                     \
    do {                                                                 \
        if (!(cond)) {                                                   \
            std::fprintf(stderr, "ASSERT FAIL %s:%d: %s\n", __FILE__,    \
                         __LINE__, #cond);                               \
            std::abort();                                                \
        }                                                                \
    } while (0)

// --- fake JNI -------------------------------------------------
static _JNIEnv g_env;
static std::vector<std::string> g_calls;
static std::string g_lastString;
static int g_boolResult = 1;
static int g_intResult = 0;
static _jobject g_thizObj, g_classObj, g_stringObj;
static _jmethodID g_midObj;
static char g_priceChars[] = "$1.99";

static jclass FakeFindClass(JNIEnv*, const char* name) {
    g_calls.push_back(std::string("FindClass:") + name);
    return &g_classObj;
}
static jobject FakeNewGlobalRef(JNIEnv*, jobject o) {
    g_calls.push_back("NewGlobalRef");
    return o;
}
static void FakeDeleteLocalRef(JNIEnv*, jobject) {
    g_calls.push_back("DeleteLocalRef");
}
static jmethodID FakeGetMethodID(JNIEnv*, jclass, const char* name,
                                 const char* sig) {
    g_calls.push_back(std::string("GetMethodID:") + name + sig);
    return &g_midObj;
}
static jstring FakeNewStringUTF(JNIEnv*, const char* s) {
    g_lastString = s ? s : "";
    g_calls.push_back("NewStringUTF:" + g_lastString);
    return &g_stringObj;
}
static const char* FakeGetStringUTFChars(JNIEnv*, jstring,
                                         jboolean*) {
    return g_priceChars;
}
static void FakeReleaseStringUTFChars(JNIEnv*, jstring,
                                      const char*) {}
static jobject FakeCallObjectV(JNIEnv*, jobject, jmethodID,
                               va_list) {
    g_calls.push_back("CallObject");
    return &g_stringObj;
}
static jboolean FakeCallBooleanV(JNIEnv*, jobject, jmethodID,
                                 va_list) {
    g_calls.push_back("CallBoolean");
    return static_cast<jboolean>(g_boolResult);
}
static jint FakeCallIntV(JNIEnv*, jobject, jmethodID, va_list) {
    g_calls.push_back("CallInt");
    return g_intResult;
}
static void FakeCallVoidV(JNIEnv*, jobject, jmethodID, va_list) {
    g_calls.push_back("CallVoid");
}
static bool HasCall(const std::string& s) {
    for (auto& c : g_calls) if (c == s) return true;
    return false;
}

// --- stubs for other TUs --------------------------------------
static JNIEnv* g_currentEnv = &g_env;
JNIEnv* NVThreadGetCurrentJNIEnv() { return g_currentEnv; }
static int g_inputUpdates;
void LIB_InputUpdate(int) { g_inputUpdates++; }
static int g_nvUtilInit;
void NvUtilInit() { g_nvUtilInit++; }
static std::queue<NVEvent> g_events;
static int g_lastWait = -1;
int NVEventGetNextEvent(NVEvent* ev, int wait) {
    g_lastWait = wait;
    if (g_events.empty()) return 0;
    *ev = g_events.front();
    g_events.pop();
    return 1;
}
struct TouchRec { int action, ptr, x, y; };
static std::vector<TouchRec> g_touches;
void AND_TouchEvent(int a, int p, int x, int y) {
    g_touches.push_back({a, p, x, y});
}
static std::vector<std::string> g_keys;
void AND_KeyboardEvent(bool down, int code, int meta, bool) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%d/%d/%d", down, code, meta);
    g_keys.push_back(buf);
}
void AND_KeyboardInitialize() {}
void AND_SystemInitialize() {}
void AND_GamepadUpdate() {}
void AND_FileUpdate(double) {}
static int g_clearAch;
void AND_ClearAchievementData(bool) { g_clearAch++; }
void ANDThreadData::Destroy(void*) {}
void OS_ApplicationPreinit() {}
static bool g_appInitOk = true, g_appStartOk = true;
bool OS_ApplicationInitialize(int, const char**) {
    return g_appInitOk;
}
static int g_startupArgc = -1;
bool OS_ApplicationStartup(int, int, int argc, const char**) {
    g_startupArgc = argc;
    return g_appStartOk;
}
static int g_ticks;
bool OS_ApplicationTick(float) { g_ticks++; return true; }
static std::vector<int> g_appEvents;
static int g_billingChangeType = -1;
void OS_ApplicationEvent(OSEventType type, void* param) {
    g_appEvents.push_back(static_cast<int>(type));
    if (type == OSET_BillingChange)
        g_billingChangeType = static_cast<int>(
            static_cast<OS_BillingChangeInfo*>(param)->type);
    if (type == OSET_NetworkChanged)
        g_billingChangeType = *static_cast<int*>(param);
}
const char* War_HttpPost(const char*) { return "post"; }
const char* War_HttpGet(const char*) { return "get"; }
unsigned int War_HttpGetData(const char*, char** into) {
    *into = nullptr;
    return 7;
}
extern "C" int __android_log_print(int, const char*, const char*,
                                   ...) {
    g_calls.push_back("log");
    return 0;
}

static NVEvent Ev(NVEventType t) {
    NVEvent e{};
    e.m_type = t;
    return e;
}

int main() {
    std::memset(&g_env, 0, sizeof g_env);
    g_env.functions[6] = reinterpret_cast<void*>(&FakeFindClass);
    g_env.functions[21] =
        reinterpret_cast<void*>(&FakeNewGlobalRef);
    g_env.functions[23] =
        reinterpret_cast<void*>(&FakeDeleteLocalRef);
    g_env.functions[33] =
        reinterpret_cast<void*>(&FakeGetMethodID);
    g_env.functions[167] =
        reinterpret_cast<void*>(&FakeNewStringUTF);
    g_env.functions[169] =
        reinterpret_cast<void*>(&FakeGetStringUTFChars);
    g_env.functions[170] =
        reinterpret_cast<void*>(&FakeReleaseStringUTFChars);
    g_env.functions[35] =
        reinterpret_cast<void*>(&FakeCallObjectV);
    g_env.functions[38] =
        reinterpret_cast<void*>(&FakeCallBooleanV);
    g_env.functions[50] = reinterpret_cast<void*>(&FakeCallIntV);
    g_env.functions[62] = reinterpret_cast<void*>(&FakeCallVoidV);
    s_event_globalThiz = &g_thizObj;
    s_initEGL = s_makeCurrent = s_unMakeCurrent = s_swap = &g_midObj;
    s_ScreenSetWakeLock = s_IsAppInstalled = s_OpenLink = &g_midObj;
    s_GetDeviceType = s_IsWifiAvailable = &g_midObj;
    s_IsNetworkAvailable = s_addSku = s_initBilling = &g_midObj;
    s_setBillingKey = s_requestPurchase = s_localizedPrice =
        &g_midObj;

    // Screen / no-ops
    windowSize[0] = 1920; windowSize[1] = 1080;
    assert(OS_ScreenGetWidth() == 1920);
    assert(OS_ScreenGetHeight() == 1080);
    OS_ScreenSetResolution(1, 2);
    OS_SystemSet(OSDeviceChip_Force32, OSDeviceForm_Force32,
                 OSDefinedDevice_Force32);
    OS_SystemSetEmulatorTitle("x");
    OS_SystemAcceptFiles();
    OS_ScreenSetRefresh(60);
    OS_ServiceLocalNotificationAskPermission();
    OS_ServiceCancelAd();
    OS_BillingRestorePurchases();

    // Graphics / thread current / swap
    assert(initGraphics() && IsInitGraphics);
    OS_ThreadMakeCurrent();
    OS_ThreadUnmakeCurrent();
    int swaps = AND_bufferSwaps;
    OS_ScreenSwapBuffers();
    assert(AND_bufferSwaps == swaps + 1 && g_inputUpdates == 1);
    // No-env path logs but still updates input
    g_currentEnv = nullptr;
    OS_ScreenSwapBuffers();
    assert(HasCall("log"));
    g_currentEnv = &g_env;

    assert(NVEventAppInit(0, nullptr) == 0 && g_nvUtilInit == 1);

    // Pause helpers
    AndroidPause();
    assert(AndroidPaused() == 1);
    OS_SetIsMultiplayer(1);
    assert(!OS_SystemCheckPause(0));  // multiplayer: no wait
    OS_SetIsMultiplayer(0);
    assert(OS_SystemCheckPause(0));   // paused, sleep 0
    SetAndroidPaused(0);
    assert(!OS_SystemCheckPause(0));

    // Wake lock: only on change
    g_calls.clear();
    OS_ScreenSetWakeLock(true);
    OS_ScreenSetWakeLock(true);
    int voids = 0;
    for (auto& c : g_calls) if (c == "CallVoid") voids++;
    assert(voids == 1 && curWakeLock);

    // ProcessEvents: key, accel, window size, pause/resume,
    // lomem, quit
    NVEvent key = Ev(NV_EVENT_KEY);
    key.m_data.m_key = {1, 42, 3};
    g_events.push(key);
    NVEvent acc = Ev(NV_EVENT_ACCEL);
    acc.m_data.m_accel = {1.5f, -2.5f, 9.5f};
    g_events.push(acc);
    NVEvent ws = Ev(NV_EVENT_WINDOW_SIZE);
    ws.m_data.m_size = {1280, 720};
    g_events.push(ws);
    g_events.push(Ev(NV_EVENT_PAUSE));
    g_events.push(Ev(NV_EVENT_PAUSE));  // second: suppressed
    g_events.push(Ev(NV_EVENT_RESUME));
    g_events.push(Ev(NV_EVENT_LOMEM));
    assert(!ProcessEvents(true));  // drained, no quit
    assert(g_keys.size() == 1 && g_keys[0] == "1/42/3");
    assert(accelerometerValues[2] == 9.5f);
    assert(windowSize[0] == 1280 && windowSize[1] == 720);
    assert(IsAndroidPaused == 0 && WasAndroidPaused == 1);
    int pauses = 0, resumes = 0, lomems = 0;
    for (int t : g_appEvents) {
        pauses += t == OSET_Pause;
        resumes += t == OSET_Resume;
        lomems += t == OSET_LowMemory;
    }
    assert(pauses == 1 && resumes == 1 && lomems == 1);
    g_events.push(Ev(NV_EVENT_QUIT));
    assert(ProcessEvents(false));

    // Multitouch: DOWN p0, MOVE p0, UP p0 (coords kept),
    // repeated UP suppressed
    auto multi = [](int action, float x1, float y1, float x2,
                    float y2) {
        NVEvent e = Ev(NV_EVENT_MULTITOUCH);
        e.m_data.m_multi = {action, x1, y1, x2, y2};
        return e;
    };
    g_touches.clear();
    g_events.push(multi(2, 100, 200, 0, 0));       // DOWN
    g_events.push(multi(3, 110, 210, 0, 0));       // MOVE
    g_events.push(multi(1, 0, 0, 0, 0));           // UP, last pos
    g_events.push(multi(1, 0, 0, 0, 0));           // UP suppressed
    assert(!ProcessEvents(false));
    assert(g_touches.size() == 3);
    assert(g_touches[0].action == 2 && g_touches[0].x == 100);
    assert(g_touches[1].action == 3 && g_touches[1].x == 110);
    assert(g_touches[2].action == 1 && g_touches[2].x == 110 &&
           g_touches[2].y == 210);

    // Service
    g_boolResult = 1;
    assert(OS_ServiceIsAppInstalled("com.x"));
    OS_ServiceOpenLink("http://x");
    OS_ServiceRateApp("com.y");
    assert(g_lastString == "market://details?id=com.y");
    OS_ServiceUpdateApp("com.z");
    assert(g_lastString == "market://details?id=com.z");
    assert(OS_ServiceGetAdState(0) == 0);  // not initialised yet
    OS_ServiceShowAd();                    // no-op
    Java_com_wardrumstudios_utils_WarAdMob_jniWarAdMob(
        &g_env, &g_thizObj);
    assert(HasCall("FindClass:com/wardrumstudios/utils/WarAdMob"));
    assert(HasCall("GetMethodID:ShowAdPopup()V"));
    assert(HasCall("GetMethodID:GetAdState(I)I"));
    g_intResult = 5;
    assert(OS_ServiceGetAdState(2) == 5);
    OS_ServiceShowAd();
    Java_com_wardrumstudios_utils_WarService_jniWarService(
        &g_env, &g_thizObj);
    assert(HasCall(
        "FindClass:com/wardrumstudios/utils/WarService"));
    assert(HasCall("GetMethodID:LocalPushNotification"
                   "(ILjava/lang/String;Ljava/lang/String;)V"));
    assert(HasCall("GetMethodID:LocalPushNotificationCancel()V"));
    OS_ServiceLocalNotification(60, "t", "m");
    OS_ServiceLocalNotificationCancel();

    // HTTP thunks
    assert(std::strcmp(OS_HTTPPost("u"), "post") == 0);
    assert(std::strcmp(OS_HTTPGet("u"), "get") == 0);
    char* data = nullptr;
    assert(OS_HTTPGetData("u", &data) == 7 && data == nullptr);

    // Billing
    assert(OS_BillingConnectionStatus() == OSBillingConnection_1);
    AND_BillingInit();
    OS_BillingPurchaseID ids[2] = {{"sku.a"}, {"sku.b"}};
    g_boolResult = 1;
    OS_BillingSubmitPurchaseIDs(ids, 2);
    assert(numItems == 2);
    assert(AND_BillingGetItem("sku.b") == &items[1]);
    assert(AND_BillingGetItem("nope") == nullptr);
    assert(!OS_BillingIsPurchased("sku.a"));
    assert(OS_BillingConnectionStatus() == OSBillingConnection_0);
    OS_BillingSetKey("key");
    // Purchase request goes to Java, returns its bool==1
    assert(OS_BillingPurchaseRequest("sku.a"));
    // SkuChange type 0 -> purchased via update, event fired
    AND_SkuChange("sku.a", 0);
    OS_BillingUpdate();
    assert(OS_BillingIsPurchased("sku.a"));
    assert(g_billingChangeType == 0);
    // Already purchased: request short-circuits false
    assert(!OS_BillingPurchaseRequest("sku.a"));
    // Type 2 -> not purchased
    AND_SkuChange("sku.a", 2);
    AND_BillingUpdate(true);
    assert(!OS_BillingIsPurchased("sku.a"));
    // appControlledUpdates gate: after calledFromApp=true,
    // AND_BillingUpdate(false) is ignored
    AND_SkuChange("sku.b", 1);
    AND_BillingUpdate(false);
    assert(!OS_BillingIsPurchased("sku.b"));
    OS_BillingUpdate();
    assert(OS_BillingIsPurchased("sku.b"));
    // Price
    const char* price = OS_BillingPurchasePrice("sku.a");
    assert(price && std::strcmp(price, "$1.99") == 0);
    assert(OS_BillingPurchasePrice("nope") == nullptr);
    // Connection change -> denied
    AND_ConnectionChange(false);
    assert(OS_BillingConnectionStatus() == OSBillingConnection_2);
    assert(!OS_BillingPurchaseRequest("sku.a"));
    assert(OS_BillingPurchasePrice("sku.a") == nullptr);
    AND_ConnectionChange(true);
    assert(OS_BillingConnectionStatus() == OSBillingConnection_0);
    AND_BillingShutdown();
    assert(items == nullptr && numItems == 0 &&
           billingMutex == nullptr);

    // NVEventAppMain: init ok, startup ok, tick quits at once.
    // DoInitGraphics false, IsInitGraphics already true,
    // not paused. Wifi bool=1 -> network state 2.
    g_boolResult = 1;
    g_intResult = 0;  // device type 0 -> low memory
    char arg0[] = "app";
    char* argv[] = {arg0, nullptr};
    g_appEvents.clear();
    assert(NVEventAppMain(1, argv) == 0);
    assert(AND_AppInitialized && AND_AppStarted);
    assert(isLowMemoryDevice);
    assert(g_ticks == 1);
    assert(g_startupArgc == 1);  // argc in depth slot (quirk)
    assert(g_clearAch == 1);
    bool sawNetwork = false, sawExit = false;
    for (int t : g_appEvents) {
        sawNetwork |= t == OSET_NetworkChanged;
        sawExit |= t == OSET_RequestExit;
    }
    assert(sawNetwork && sawExit);
    assert(g_billingChangeType == 2);  // wifi state recorded

    std::printf("test_lib_l40_os_android OK\n");
    return 0;
}
