// L40_os_android implementation. See header for provenance.
// Quirks preserved are marked QUIRK.
#include "L40AndMainService.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <new>
#include <sys/time.h>
#include <unistd.h>

extern "C" {
int windowSize[2] = {1024, 600}; // orig default; duplicate def in L41, either must win with this init
float accelerometerValues[3];
char priceBuffer[128];
char lastGamepadAxis[96];
int IsAndroidPaused;
int WasAndroidPaused;
int IsAndroidInMultiplayer;
int AND_bufferSwaps;
bool IsInitGraphics;
bool DoInitGraphics;
bool curWakeLock;
bool isLowMemoryDevice;
bool AND_AppStarted;
bool AND_AppInitialized;
double base_time;
int numItems;
ANDBillingItem* items;
ANDMutex* billingMutex;
ANDMutex* AndroidEGLContext;
// fileMutex/gameServiceMutex/ANDThreadStorageKey/
// ANDThread_Initted/s_event_globalThiz: extern only (header);
// sole definitions in L01/L39 (batch33 dedupe).
jmethodID s_initEGL;
jmethodID s_makeCurrent;
jmethodID s_unMakeCurrent;
jmethodID s_swap;
jmethodID s_ScreenSetWakeLock;
jmethodID s_IsAppInstalled;
jmethodID s_OpenLink;
jmethodID s_GetDeviceType;
jmethodID s_IsWifiAvailable;
jmethodID s_IsNetworkAvailable;
jmethodID s_addSku;
jmethodID s_initBilling;
jmethodID s_setBillingKey;
jmethodID s_requestPurchase;
jmethodID s_localizedPrice;
}  // extern "C"

// OS_TimeAccurate statics, accessed directly by NVEventAppMain
// in the original (same TU). Defined here for host linking;
// coordinator dedupe against the OS_TimeAccurate chunk.
double l40_last_current_time
    asm("_ZZ15OS_TimeAccuratevE17last_current_time") = 0;
double l40_lastPrint asm("_ZZ15OS_TimeAccuratevE9lastPrint") = 0;

// appDenied: satu storage _ZL9appDenied di orig, ditulis
// WarBilling_changeConnection (L41) dan AND_ConnectionChange
// di bawah, dibaca OS_Billing*. Definisi kuatnya
// L41_appDenied di L41; definisi weak simbol yang sama di
// sini agar TU ini tetap link standalone (host test L40).
// Bila L40+L41 link bersama, definisi kuat L41 menang,
// jadi tetap satu storage.
__attribute__((weak)) unsigned char L41_appDenied = 0;

namespace {
// File-local statics (names TERAMATI from symbol table).
bool AdMobInitialized;
jobject WarAdMob_thiz;
jmethodID s_showAdPopup;
jmethodID s_getAdState;
jobject WarService_thiz;
jmethodID s_LocalPushNotification;
jmethodID s_LocalPushNotificationCancel;
bool appControlledUpdates;
bool appUsesBilling;
// appDenied = L41_appDenied di atas (storage tunggal).
void* s_conflictHandler;  // only zeroed in NVEventAppMain

ANDMutex* CreateRecursiveMutex() {
    ANDMutex* m = static_cast<ANDMutex*>(::operator new(0x30));
    pthread_mutexattr_init(&m->attr);
    pthread_mutexattr_settype(&m->attr, PTHREAD_MUTEX_RECURSIVE);
    pthread_mutex_init(&m->mutex, &m->attr);
    return m;
}
void DestroyMutex(ANDMutex* m) {
    pthread_mutex_destroy(&m->mutex);
    pthread_mutexattr_destroy(&m->attr);
    ::operator delete(m);
}
// Shared MakeCurrent body: OS_ThreadMakeCurrent and the inlined
// copies in NVEventAppMain. QUIRK: on failure the EGL mutex
// stays locked (no unlock on the log paths).
void MakeCurrentLocked() {
    pthread_mutex_lock(&AndroidEGLContext->mutex);
    JNIEnv* env = NVThreadGetCurrentJNIEnv();
    if (!env || !s_event_globalThiz) {
        __android_log_print(3, "NVEvent",
                            "Error: No valid JNI env in MakeCurrent");
        return;
    }
    if (!env->CallBooleanMethod(s_event_globalThiz, s_makeCurrent))
        __android_log_print(3, "NVEvent",
                            "Error: MakeCurrent failed");
}
// Shared UnmakeCurrent body. QUIRK: unlock happens on every
// path, including no-env / failure.
void UnmakeCurrentUnlock() {
    JNIEnv* env = NVThreadGetCurrentJNIEnv();
    if (!env || !s_event_globalThiz) {
        __android_log_print(
            3, "NVEvent", "Error: No valid JNI env in UnMakeCurrent");
    } else if (!env->CallBooleanMethod(s_event_globalThiz,
                                       s_unMakeCurrent)) {
        __android_log_print(3, "NVEvent",
                            "Error: UnMakeCurrent failed");
    }
    pthread_mutex_unlock(&AndroidEGLContext->mutex);
}
ANDBillingItem* FindItem(const char* byId) {
    // Inlined in AND_BillingGetItem / AND_SkuChange /
    // OS_BillingPurchaseRequest / OS_BillingIsPurchased /
    // OS_BillingPurchasePrice (identical loop TERAMATI).
    for (int i = 0; i < numItems; i++)
        if (std::strcmp(items[i].id->id, byId) == 0) return &items[i];
    return nullptr;
}
}  // namespace

unsigned int OS_ScreenGetWidth() {
    return static_cast<unsigned int>(windowSize[0]);
}
unsigned int OS_ScreenGetHeight() {
    return static_cast<unsigned int>(windowSize[1]);
}
void OS_ScreenSetResolution(unsigned int, unsigned int) {}
void OS_SystemSet(OSDeviceChip, OSDeviceForm, OSDefinedDevice) {}
void OS_SystemSetEmulatorTitle(const char*) {}
void OS_SystemAcceptFiles() {}
void OS_ScreenSetRefresh(unsigned int) {}

void OS_ThreadMakeCurrent() { MakeCurrentLocked(); }
void OS_ThreadUnmakeCurrent() { UnmakeCurrentUnlock(); }

void OS_ScreenSwapBuffers() {
    AND_bufferSwaps++;
    JNIEnv* env = NVThreadGetCurrentJNIEnv();
    if (!env || !s_event_globalThiz) {
        __android_log_print(3, "NVEvent",
                            "Error: No valid JNI env in SwapBuffers");
    } else if (!env->CallBooleanMethod(s_event_globalThiz, s_swap)) {
        __android_log_print(3, "NVEvent",
                            "Error: SwapBuffers failed");
    }
    LIB_InputUpdate(0);
}

bool initGraphics() {
    if (!AndroidEGLContext)
        AndroidEGLContext = CreateRecursiveMutex();
    JNIEnv* env = NVThreadGetCurrentJNIEnv();
    if (!env || !s_event_globalThiz) {
        // QUIRK: reuses the MakeCurrent log string.
        __android_log_print(3, "NVEvent",
                            "Error: No valid JNI env in MakeCurrent");
    } else if (env->CallBooleanMethod(s_event_globalThiz, s_initEGL,
                                      2)) {
        IsInitGraphics = true;
    }
    return true;  // always
}

int32_t NVEventAppInit(int32_t, char**) {
    NvUtilInit();
    return 0;
}

bool ProcessEvents(bool hasInput) {
    (void)hasInput;  // QUIRK: argument never read
    static int lastAction[2];
    static int lastX[2];
    static int lastY[2];
    NVEvent ev;
    // wait = paused && !multiplayer (TERAMATI)
    auto next = [&]() {
        int wait = (IsAndroidPaused != 0 &&
                    IsAndroidInMultiplayer == 0) ? 1 : 0;
        return NVEventGetNextEvent(&ev, wait);
    };
    if (!next()) return false;
    for (;;) {
        switch (ev.m_type) {
        case NV_EVENT_KEY:
            AND_KeyboardEvent(ev.m_data.m_key.m_action == 1,
                              ev.m_data.m_key.m_code,
                              ev.m_data.m_key.metaState, false);
            break;
        case NV_EVENT_MULTITOUCH: {
            // pAction[0]=action&0xff, pAction[1]=action>>8
            int pAction[2] = {ev.m_data.m_multi.m_action & 0xff,
                              ev.m_data.m_multi.m_action >> 8};
            int x[2] = {static_cast<int>(ev.m_data.m_multi.m_x1),
                        static_cast<int>(ev.m_data.m_multi.m_x2)};
            int y[2] = {static_cast<int>(ev.m_data.m_multi.m_y1),
                        static_cast<int>(ev.m_data.m_multi.m_y2)};
            if ((x[1] | y[1]) == 0 && (lastX[1] | lastY[1]) != 0) {
                int dist = std::abs(lastX[1] - x[0]) +
                           std::abs(lastY[1] - y[0]);
                // threshold = windowSize[0]/10 (magic divide
                // 0xcccccccc>>35 TERAMATI)
                unsigned int thresh = static_cast<unsigned int>(
                    (static_cast<unsigned long long>(
                         static_cast<unsigned int>(windowSize[0])) *
                     0xccccccccULL) >> 35);
                if (static_cast<unsigned int>(dist) < thresh) {
                    // second pointer inherits first, first
                    // becomes a fresh DOWN at (0,0)
                    y[1] = y[0]; x[1] = x[0]; pAction[1] = pAction[0];
                    y[0] = 0; x[0] = 0; pAction[0] = 1;
                }
            }
            for (int i = 0; i < 2; i++) {
                if (lastAction[i] == pAction[i] && pAction[i] == 1)
                    continue;  // repeated UP suppressed
                switch (pAction[i]) {
                case NV_MULTITOUCH_UP:  // 1
                    if (x[i] == 0) {
                        if (y[i] == 0) { x[i] = lastX[i]; y[i] = lastY[i]; }
                        // QUIRK: x==0 && y!=0 falls through with
                        // x already 0 (no change)
                    }
                    AND_TouchEvent(1, i, x[i], y[i]);
                    break;
                case NV_MULTITOUCH_DOWN:  // 2
                    AND_TouchEvent(2, i, x[i], y[i]);
                    break;
                case NV_MULTITOUCH_MOVE:  // 3
                    // QUIRK: MOVE without prior DOWN (lastAction
                    // &~1 != 2) is reported as DOWN and stored
                    // as DOWN.
                    if ((lastAction[i] & ~1) == 2) {
                        AND_TouchEvent(3, i, x[i], y[i]);
                    } else {
                        AND_TouchEvent(2, i, x[i], y[i]);
                        pAction[i] = 2;
                    }
                    break;
                case NV_MULTITOUCH_CANCEL:  // 4
                    AND_TouchEvent(4, i, x[i], y[i]);
                    break;
                default:
                    break;  // stored, no event
                }
                lastAction[i] = pAction[i];
            }
            lastX[0] = x[0]; lastX[1] = x[1];
            lastY[0] = y[0]; lastY[1] = y[1];
            break;
        }
        case NV_EVENT_ACCEL:
            accelerometerValues[0] = ev.m_data.m_accel.m_x;
            accelerometerValues[1] = ev.m_data.m_accel.m_y;
            accelerometerValues[2] = ev.m_data.m_accel.m_z;
            break;
        case NV_EVENT_WINDOW_SIZE:
            windowSize[0] = ev.m_data.m_size.m_w;
            windowSize[1] = ev.m_data.m_size.m_h;
            break;
        case NV_EVENT_QUIT:
            return true;
        case NV_EVENT_PAUSE:
            if (!IsAndroidPaused) {
                OS_ApplicationEvent(OSET_Pause, nullptr);
                IsAndroidPaused = 1;
                WasAndroidPaused = 1;
            }
            break;
        case NV_EVENT_RESUME:
            if (IsAndroidPaused) {
                initGraphics();
                OS_ApplicationEvent(OSET_Resume, nullptr);
                IsAndroidPaused = 0;
            }
            break;
        case NV_EVENT_LOMEM:
            OS_ApplicationEvent(OSET_LowMemory, nullptr);
            break;
        default:  // CHAR, TOUCH, unknown: ignored
            break;
        }
        if (!next()) return false;
    }
}

int AndroidPaused() { return IsAndroidPaused; }
void SetAndroidPaused(int value) { IsAndroidPaused = value; }
void AndroidPause() { IsAndroidPaused = 1; }

int32_t NVEventAppMain(int32_t argc, char** argv) {
    static int iter;
    OS_ApplicationPreinit();
    AND_KeyboardInitialize();
    std::memset(lastGamepadAxis, 0, 0x60);
    timeval tv;
    gettimeofday(&tv, nullptr);
    base_time = static_cast<double>(tv.tv_sec) +
                static_cast<double>(tv.tv_usec) / 1000000.0;
    if (!ANDThread_Initted) {
        pthread_key_create(&ANDThreadStorageKey,
                           &ANDThreadData::Destroy);
        ANDThreadData* data = static_cast<ANDThreadData*>(
            std::malloc(0x18));
        std::memset(data, 0, 0x18);
        pthread_setspecific(ANDThreadStorageKey, data);
        ANDThread_Initted = true;
    }
    fileMutex = CreateRecursiveMutex();
    if (DoInitGraphics) initGraphics();
    bool OSQuit = false;
    // Wait for graphics + foreground, or quit while uninitialised.
    for (;;) {
        if (IsInitGraphics) {
            if (!IsAndroidPaused) break;
        } else if (!IsAndroidPaused && OSQuit) {
            break;
        }
        iter++;
        OSQuit = ProcessEvents(false);
    }
    MakeCurrentLocked();  // inlined OS_ThreadMakeCurrent
    AND_SystemInitialize();
    // QUIRK: no env/thiz null check here.
    JNIEnv* env = NVThreadGetCurrentJNIEnv();
    int val = env->CallIntMethod(s_event_globalThiz, s_GetDeviceType);
    int mem = (1 & ~(val >> 1)) | ((val >> 6) < 250 ? 1 : 0);
    isLowMemoryDevice = mem != 0;
    // TERAMATI disasm 0x31F1D4/0x31F220: billingMutex dibuat
    // lebih dulu, gameServiceMutex kedua (yang bocor).
    billingMutex = CreateRecursiveMutex();
    gameServiceMutex = CreateRecursiveMutex();
    s_conflictHandler = nullptr;
    if (!OS_ApplicationInitialize(
            argc, const_cast<const char**>(argv)))
        return 0;
    AND_AppInitialized = true;
    int state = 0;  // OSNetworkConnection: 0/1/2
    env = NVThreadGetCurrentJNIEnv();
    if (env->CallBooleanMethod(s_event_globalThiz,
                               s_IsWifiAvailable)) {
        state = 2;
    } else {
        env = NVThreadGetCurrentJNIEnv();
        if (env->CallBooleanMethod(s_event_globalThiz,
                                   s_IsNetworkAvailable))
            state = 1;
    }
    OS_ApplicationEvent(OSET_NetworkChanged, &state);
    UnmakeCurrentUnlock();  // inlined OS_ThreadUnmakeCurrent
    // QUIRK: argc passed as third argument (depth position).
    if (!OS_ApplicationStartup(windowSize[0], windowSize[1], argc,
                               const_cast<const char**>(argv))) {
        OS_ApplicationEvent(OSET_RequestExit, nullptr);
        return 0;
    }
    AND_AppStarted = true;
    gettimeofday(&tv, nullptr);
    if (!OSQuit) {
        // QUIRK TERAMATI disasm 0x31F360/0x31F408: prev awal
        // adalah tv absolut (bukan tv-base_time), sedangkan
        // elapsed = now-base_time, jadi DeltaTime pertama =
        // now-tv-base_time (sangat negatif); iterasi berikut
        // prev=elapsed sehingga delta normal.
        double prev = static_cast<double>(tv.tv_sec) +
                      static_cast<double>(tv.tv_usec) / 1000000.0;
        for (;;) {
            bool quit = ProcessEvents(false);
            while (!quit && IsAndroidPaused &&
                   !IsAndroidInMultiplayer) {
                quit = ProcessEvents(false);
                usleep(25000);
            }
            gettimeofday(&tv, nullptr);
            double frac;
            if (tv.tv_usec > 999999 || tv.tv_usec < 0) {
                // QUIRK: fractional part of last_current_time
                // + 0.00033 (OS_TimeAccurate statics)
                double last = l40_last_current_time;
                frac = last - static_cast<double>(
                                  static_cast<unsigned int>(last)) +
                       0.00033;
            } else {
                frac = static_cast<double>(tv.tv_usec) / 1000000.0;
            }
            double current_time =
                static_cast<double>(tv.tv_sec) + frac;
            l40_last_current_time = current_time;
            if (current_time - l40_lastPrint > 5.0)
                l40_lastPrint = current_time;
            double elapsed = current_time - base_time;
            double DeltaTime = elapsed - prev;
            bool tickQuit =
                OS_ApplicationTick(static_cast<float>(DeltaTime));
            AND_GamepadUpdate();
            AND_FileUpdate(DeltaTime);
            AND_BillingUpdate(false);
            prev = elapsed;
            if (quit || tickQuit) break;
        }
    }
    OS_ApplicationEvent(OSET_RequestExit, nullptr);
    pthread_key_delete(ANDThreadStorageKey);
    if (items) {
        std::free(items);
        items = nullptr;
        numItems = 0;
    }
    if (billingMutex) {
        DestroyMutex(billingMutex);
        billingMutex = nullptr;
    }
    AND_ClearAchievementData(true);
    // QUIRK: original re-checks billingMutex here (already null,
    // dead code); gameServiceMutex is never destroyed (leak).
    if (fileMutex) {
        DestroyMutex(fileMutex);
        fileMutex = nullptr;
    }
    return 0;
}

void AND_BillingInit() {
    // QUIRK: overwrites any existing billingMutex (leak).
    billingMutex = CreateRecursiveMutex();
}

void AND_BillingUpdate(bool calledFromApp) {
    if (appControlledUpdates && !calledFromApp) return;
    appControlledUpdates = calledFromApp;
    if (!appUsesBilling) return;
    pthread_mutex_lock(&billingMutex->mutex);
    // purchased table for eventType 0..4: {1,1,0,0,1} TERAMATI
    static const unsigned char kPurchased[5] = {1, 1, 0, 0, 1};
    for (int i = 0; i < numItems; i++) {
        ANDBillingItem& item = items[i];
        if (!item.hasEvent) continue;
        item.hasEvent = false;
        int type = static_cast<int>(item.eventType);
        if (type <= 4 && type >= 0)
            item.purchased = kPurchased[type] != 0;
        // QUIRK: type>4 leaves purchased unchanged; negative
        // type would index the packed constant out of range in
        // the original (guarded here, BELUM TERBUKTI reachable).
        OS_BillingChangeInfo info{item.id, item.eventType};
        OS_ApplicationEvent(OSET_BillingChange, &info);
    }
    pthread_mutex_unlock(&billingMutex->mutex);
}

void AND_BillingShutdown() {
    if (items) {
        std::free(items);
        items = nullptr;
        numItems = 0;
    }
    if (billingMutex) {
        DestroyMutex(billingMutex);
        billingMutex = nullptr;
    }
}

void OS_ScreenSetWakeLock(bool enabled) {
    if (enabled == curWakeLock) return;
    curWakeLock = enabled;
    // QUIRK: no env/thiz null check.
    JNIEnv* env = NVThreadGetCurrentJNIEnv();
    env->CallVoidMethod(s_event_globalThiz, s_ScreenSetWakeLock,
                        enabled);
}

bool OS_SystemCheckPause(int sleepTime) {
    if (!IsAndroidPaused || IsAndroidInMultiplayer) return false;
    if (sleepTime >= 0) {
        usleep(static_cast<unsigned int>(sleepTime));
        return IsAndroidPaused != 0;
    }
    // Negative: wait in 100ms slices until unpaused/multiplayer.
    while (IsAndroidPaused && !IsAndroidInMultiplayer)
        usleep(100000);
    return false;
}

void OS_SetIsMultiplayer(int value) {
    IsAndroidInMultiplayer = value;
}

// --- ANDService.cpp -------------------------------------------
bool OS_ServiceIsAppInstalled(const char* appName) {
    JNIEnv* env = NVThreadGetCurrentJNIEnv();
    jstring jname = env->NewStringUTF(appName);
    bool result = env->CallBooleanMethod(s_event_globalThiz,
                                         s_IsAppInstalled, jname) != 0;
    env->DeleteLocalRef(jname);
    return result;
}

void OS_ServiceOpenLink(const char* link) {
    JNIEnv* env = NVThreadGetCurrentJNIEnv();
    jstring jlink = env->NewStringUTF(link);
    env->CallVoidMethod(s_event_globalThiz, s_OpenLink, jlink);
    env->DeleteLocalRef(jlink);
}

namespace {
void OpenMarketLink(const char* appId) {
    // RateApp and UpdateApp are byte-identical in the original.
    char urlBuff[512];
    std::snprintf(urlBuff, 512, "market://details?id=%s", appId);
    JNIEnv* env = NVThreadGetCurrentJNIEnv();
    jstring jurl = env->NewStringUTF(urlBuff);
    env->CallVoidMethod(s_event_globalThiz, s_OpenLink, jurl);
    env->DeleteLocalRef(jurl);
}
}  // namespace
void OS_ServiceRateApp(const char* appId) { OpenMarketLink(appId); }
void OS_ServiceUpdateApp(const char* appId) { OpenMarketLink(appId); }

void OS_ServiceShowAd() {
    if (!AdMobInitialized) return;
    JNIEnv* env = NVThreadGetCurrentJNIEnv();
    env->CallVoidMethod(WarAdMob_thiz, s_showAdPopup);
}

int OS_ServiceGetAdState(int adResultType) {
    if (!AdMobInitialized) return 0;
    JNIEnv* env = NVThreadGetCurrentJNIEnv();
    return env->CallIntMethod(WarAdMob_thiz, s_getAdState,
                              adResultType);
}

extern "C" void
Java_com_wardrumstudios_utils_WarService_jniWarService(
    JNIEnv* env, jobject clazz) {
    jclass cls = env->FindClass(
        "com/wardrumstudios/utils/WarService");
    WarService_thiz = env->NewGlobalRef(clazz);
    s_LocalPushNotification = env->GetMethodID(
        cls, "LocalPushNotification",
        "(ILjava/lang/String;Ljava/lang/String;)V");
    s_LocalPushNotificationCancel = env->GetMethodID(
        cls, "LocalPushNotificationCancel", "()V");
}

extern "C" void
Java_com_wardrumstudios_utils_WarAdMob_jniWarAdMob(JNIEnv* env,
                                                   jobject clazz) {
    WarAdMob_thiz = env->NewGlobalRef(clazz);
    jclass cls = env->FindClass("com/wardrumstudios/utils/WarAdMob");
    s_showAdPopup = env->GetMethodID(cls, "ShowAdPopup", "()V");
    s_getAdState = env->GetMethodID(cls, "GetAdState", "(I)I");
    AdMobInitialized = true;
}

void OS_ServiceLocalNotification(int secondsToFire,
                                 const char* title,
                                 const char* message) {
    JNIEnv* env = NVThreadGetCurrentJNIEnv();
    jstring jTitle = env->NewStringUTF(title);
    jstring jMessage = env->NewStringUTF(message);
    // QUIRK: local refs never deleted.
    env->CallVoidMethod(WarService_thiz, s_LocalPushNotification,
                        secondsToFire, jTitle, jMessage);
}

void OS_ServiceLocalNotificationAskPermission() {}
void OS_ServiceLocalNotificationCancel() {
    JNIEnv* env = NVThreadGetCurrentJNIEnv();
    env->CallVoidMethod(WarService_thiz,
                        s_LocalPushNotificationCancel);
}
void OS_ServiceCancelAd() {}

const char* OS_HTTPPost(const char* url) { return War_HttpPost(url); }
const char* OS_HTTPGet(const char* url) { return War_HttpGet(url); }
unsigned int OS_HTTPGetData(const char* url, char** intoData) {
    return War_HttpGetData(url, intoData);
}

// --- ANDBilling.cpp -------------------------------------------
ANDBillingItem* AND_BillingGetItem(const char* byId) {
    return FindItem(byId);
}

void AND_ConnectionChange(bool isConnected) {
    pthread_mutex_lock(&billingMutex->mutex);
    L41_appDenied = !isConnected;
    pthread_mutex_unlock(&billingMutex->mutex);
}

void AND_SkuChange(const char* sku, int eventId) {
    // QUIRK: search runs without the billing mutex.
    ANDBillingItem* item = FindItem(sku);
    if (!item) return;
    pthread_mutex_lock(&billingMutex->mutex);
    item->hasEvent = true;
    item->eventType = static_cast<OSBillingItemChangeType>(eventId);
    pthread_mutex_unlock(&billingMutex->mutex);
}

void OS_BillingUpdate() { AND_BillingUpdate(true); }

void OS_BillingSubmitPurchaseIDs(OS_BillingPurchaseID* ids,
                                 int num) {
    // QUIRK: old items array leaked; malloc even for num<1.
    items = static_cast<ANDBillingItem*>(
        std::malloc(sizeof(ANDBillingItem) *
                    static_cast<size_t>(num)));
    numItems = num;
    for (int i = 0; i < num; i++) {
        items[i].id = &ids[i];
        items[i].purchased = false;
        items[i].hasEvent = false;
        items[i].eventType =
            static_cast<OSBillingItemChangeType>(2);
    }
    appUsesBilling = true;
    for (int i = 0; i < num; i++) {
        JNIEnv* env = NVThreadGetCurrentJNIEnv();
        jstring jid = env->NewStringUTF(ids[i].id);
        env->CallVoidMethod(s_event_globalThiz, s_addSku, jid);
        env->DeleteLocalRef(jid);
    }
    JNIEnv* env = NVThreadGetCurrentJNIEnv();
    // Result discarded (DWARF local "ret", void function).
    env->CallBooleanMethod(s_event_globalThiz, s_initBilling);
}

void OS_BillingSetKey(const char* key) {
    JNIEnv* env = NVThreadGetCurrentJNIEnv();
    jstring jkey = env->NewStringUTF(key);
    env->CallVoidMethod(s_event_globalThiz, s_setBillingKey, jkey);
    env->DeleteLocalRef(jkey);
}

void OS_BillingRestorePurchases() {}

bool OS_BillingPurchaseRequest(const char* identifier) {
    ANDBillingItem* item = FindItem(identifier);
    if (item && item->purchased) return false;
    if (!appUsesBilling || L41_appDenied) return false;
    JNIEnv* env = NVThreadGetCurrentJNIEnv();
    jstring jid = env->NewStringUTF(identifier);
    bool ok = env->CallBooleanMethod(s_event_globalThiz,
                                     s_requestPurchase, jid) == 1;
    env->DeleteLocalRef(jid);
    return ok;
}

bool OS_BillingIsPurchased(const char* identifier) {
    ANDBillingItem* item = FindItem(identifier);
    return item && item->purchased;
}

const char* OS_BillingPurchasePrice(const char* identifier) {
    if (!appUsesBilling || L41_appDenied) return nullptr;
    if (!FindItem(identifier)) return nullptr;
    JNIEnv* env = NVThreadGetCurrentJNIEnv();
    jstring jid = env->NewStringUTF(identifier);
    jobject jprice = env->CallObjectMethod(s_event_globalThiz,
                                           s_localizedPrice, jid);
    env->DeleteLocalRef(jid);
    const char* chars = env->GetStringUTFChars(jprice, nullptr);
    // QUIRK: unbounded strcpy into 128-byte priceBuffer, then
    // strdup of the buffer is returned.
    std::strcpy(priceBuffer, chars);
    env->ReleaseStringUTFChars(jprice, chars);
    return strdup(priceBuffer);
}

OSBillingConnection OS_BillingConnectionStatus() {
    if (!appUsesBilling) return OSBillingConnection_1;
    return L41_appDenied ? OSBillingConnection_2
                     : OSBillingConnection_0;
}
