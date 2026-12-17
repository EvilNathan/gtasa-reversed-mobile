#pragma once
// L40_os_android — OSWrapper ANDMain.cpp + ANDService.cpp +
// ANDBilling.cpp, 49 functions, from arm64 disassembly/DWARF/
// relocations of libGTASA.so SHA-256 ab39a4ce...073355
// (assignment target; note repo AGENTS.md locks 12527bfd...).
// Status: reversed, NOT verified. TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Host shortcut (commented, coordinator dedupe): no Android SDK
// / jni.h. _JNIEnv below is a minimal vtable with the real JNI
// slot indices (TERAMATI from vtable offsets in disassembly:
// FindClass 0x30/6, NewGlobalRef 0xa8/21, DeleteLocalRef
// 0xb8/23, GetMethodID 0x108/33, NewStringUTF 0x538/167,
// GetStringUTFChars 0x548/169, ReleaseStringUTFChars 0x550/170;
// Call*Method slots are the standard JNI indices 34/37/49/61
// INFERENSI). Replace with jni.h on Android integration; the
// 49 mangled names below do not depend on these types except
// OS_SystemSet enums and OS_BillingPurchaseID (names TERAMATI).
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <pthread.h>

struct _jobject {};
struct _jmethodID {};
using jobject = _jobject*;
using jclass = jobject;   // host shortcut, see above
using jstring = jobject;  // host shortcut, see above
using jmethodID = _jmethodID*;
using jboolean = unsigned char;
using jint = int32_t;

struct _JNIEnv {
    void* functions[256];
    template <typename F> F fn(int idx) const {
        return reinterpret_cast<F>(functions[idx]);
    }
    jclass FindClass(const char* name) {
        return fn<jclass (*)(_JNIEnv*, const char*)>(6)(this, name);
    }
    jobject NewGlobalRef(jobject obj) {
        return fn<jobject (*)(_JNIEnv*, jobject)>(21)(this, obj);
    }
    void DeleteLocalRef(jobject obj) {
        fn<void (*)(_JNIEnv*, jobject)>(23)(this, obj);
    }
    jmethodID GetMethodID(jclass cls, const char* name,
                          const char* sig) {
        return fn<jmethodID (*)(_JNIEnv*, jclass, const char*,
                                const char*)>(33)(this, cls, name, sig);
    }
    jstring NewStringUTF(const char* s) {
        return fn<jstring (*)(_JNIEnv*, const char*)>(167)(this, s);
    }
    const char* GetStringUTFChars(jstring s, jboolean* isCopy) {
        return fn<const char* (*)(_JNIEnv*, jstring, jboolean*)>(
            169)(this, s, isCopy);
    }
    void ReleaseStringUTFChars(jstring s, const char* chars) {
        fn<void (*)(_JNIEnv*, jstring, const char*)>(170)(this, s,
                                                          chars);
    }
    // Variadic Call*Method: forwarded as (env,obj,mid,args...)
    // through a fixed-arity cast is not portable; host shortcut
    // uses the *V-style slot with a va_list instead. INFERENSI:
    // observable behaviour (args delivered to Java) is the same.
    jobject CallObjectMethod(jobject obj, jmethodID mid, ...) {
        va_list ap; va_start(ap, mid);
        jobject r = fn<jobject (*)(_JNIEnv*, jobject, jmethodID,
                                   va_list)>(35)(this, obj, mid, ap);
        va_end(ap); return r;
    }
    jboolean CallBooleanMethod(jobject obj, jmethodID mid, ...) {
        va_list ap; va_start(ap, mid);
        jboolean r = fn<jboolean (*)(_JNIEnv*, jobject, jmethodID,
                                     va_list)>(38)(this, obj, mid, ap);
        va_end(ap); return r;
    }
    jint CallIntMethod(jobject obj, jmethodID mid, ...) {
        va_list ap; va_start(ap, mid);
        jint r = fn<jint (*)(_JNIEnv*, jobject, jmethodID,
                             va_list)>(50)(this, obj, mid, ap);
        va_end(ap); return r;
    }
    void CallVoidMethod(jobject obj, jmethodID mid, ...) {
        va_list ap; va_start(ap, mid);
        fn<void (*)(_JNIEnv*, jobject, jmethodID, va_list)>(
            62)(this, obj, mid, ap);
        va_end(ap);
    }
};
using JNIEnv = _JNIEnv;

// --- DWARF types (TERAMATI) -----------------------------------
// Enumerator names/values of these three: BELUM TERBUKTI (only
// the type names affect mangling); force enumerator invented.
enum OSDeviceChip : int { OSDeviceChip_Force32 = 2147483647 };
enum OSDeviceForm : int { OSDeviceForm_Force32 = 2147483647 };
enum OSDefinedDevice : int { OSDefinedDevice_Force32 = 2147483647 };

// OSEventType values TERAMATI via repo Osw.h DWARF extract;
// only the ones used here are exercised. Coordinator dedupe.
enum OSEventType : int {
    OSET_RequestExit = 0, OSET_Pause = 8, OSET_Resume = 9,
    OSET_BillingChange = 11, OSET_LowMemory = 20,
    OSET_NetworkChanged = 25,
};

// nv_event.h (DWARF TERAMATI)
enum NVEventType : int {
    NV_EVENT_KEY = 1, NV_EVENT_CHAR = 2, NV_EVENT_TOUCH = 3,
    NV_EVENT_MULTITOUCH = 4, NV_EVENT_ACCEL = 5,
    NV_EVENT_WINDOW_SIZE = 6, NV_EVENT_QUIT = 7,
    NV_EVENT_PAUSE = 8, NV_EVENT_RESUME = 9, NV_EVENT_LOMEM = 10,
    NV_EVENT_NUM_EVENT_DUMMY_DONTUSEME = 11,
    NV_EVENT_NUM_EVENTS = 10, NV_EVENT_FORCE_32BITS = 2147483647,
};
enum NVKeyEventType : int {
    NV_KEYACTION_UP = 0, NV_KEYACTION_DOWN = 1,
    NV_KEYACTION_FORCE_32BITS = 2147483647,
};
enum NVMultiTouchEventType : int {
    NV_MULTITOUCH_UP = 1, NV_MULTITOUCH_DOWN = 2,
    NV_MULTITOUCH_MOVE = 3, NV_MULTITOUCH_CANCEL = 4,
    NV_MULTITOUCH_POINTER_MASK = 65280,
    NV_MULTITOUCH_POINTER_SHIFT = 8,
    NV_MULTITOUCH_ACTION_MASK = 255,
    NV_MULTITOUCH_FORCE_32BITS = 2147483647,
};
struct NVEventKey { int m_action; int m_code; int metaState; };
struct NVEventTouch { int m_action; float m_x; float m_y; };
struct NVEventMultiTouch {
    int m_action; float m_x1; float m_y1; float m_x2; float m_y2;
};
struct NVEventAccel { float m_x; float m_y; float m_z; };
struct NVEventWindowSize { int32_t m_w; int32_t m_h; };
struct NVEvent {
    NVEventType m_type;  // 0x00
    union {              // 0x04, size 0x14
        NVEventTouch m_touch;
        NVEventMultiTouch m_multi;
        NVEventKey m_key;
        NVEventAccel m_accel;
        NVEventWindowSize m_size;
        char m_char[0x14];  // NVEventChar layout BELUM TERBUKTI
    } m_data;
};
static_assert(sizeof(NVEvent) == 0x18, "NVEvent size");
static_assert(offsetof(NVEvent, m_data) == 0x04, "NVEvent data");
static_assert(sizeof(NVEventMultiTouch) == 0x14, "multi size");

// OSBilling.h:37. Member name BELUM TERBUKTI; size 8 and first
// member const char* INFERENSI from SubmitPurchaseIDs stride
// (input += 8) and strcmp(**item, sku) in the find loops.
struct OS_BillingPurchaseID { const char* id; };
static_assert(sizeof(OS_BillingPurchaseID) == 8, "purchase id");

// ANDBillingItem (DWARF TERAMATI layout)
enum OSBillingItemChangeType : int {
    OSBillingItemChangeType_Force32 = 2147483647,
};
struct ANDBillingItem {
    OS_BillingPurchaseID* id;       // 0x00
    bool purchased;                 // 0x08
    bool hasEvent;                  // 0x09
    char pad_[2];                   // 0x0A
    OSBillingItemChangeType eventType;  // 0x0C
};
static_assert(sizeof(ANDBillingItem) == 0x10, "billing item");
static_assert(offsetof(ANDBillingItem, purchased) == 0x08, "purch");
static_assert(offsetof(ANDBillingItem, hasEvent) == 0x09, "event");
static_assert(offsetof(ANDBillingItem, eventType) == 0x0C, "type");

// OS_BillingChangeInfo passed to OSET_BillingChange:
// {id ptr, int type} INFERENSI from stack layout in
// AND_BillingUpdate (sp+0 ptr, sp+8 int).
struct OS_BillingChangeInfo {
    OS_BillingPurchaseID* id;
    OSBillingItemChangeType type;
};

// Return values 0/1/2 TERAMATI; enumerator names BELUM TERBUKTI.
enum OSBillingConnection : int {
    OSBillingConnection_0 = 0, OSBillingConnection_1 = 1,
    OSBillingConnection_2 = 2,
};

// ANDThreadData (DWARF TERAMATI, size 0x18)
struct ANDThreadData {
    unsigned int (*func)(void*);  // 0x00
    void* functionData;           // 0x08
    void* tlsData;                // 0x10
    static void Destroy(void*);   // defined in another TU
};
static_assert(sizeof(ANDThreadData) == 0x18, "thread data");

// Recursive-mutex allocation pattern TERAMATI: operator new
// (0x30), mutexattr_init at +0x28, settype(1=RECURSIVE),
// mutex_init at +0. Host struct mirrors that layout.
struct ANDMutex {
    pthread_mutex_t mutex;
    pthread_mutexattr_t attr;
};

// --- globals (names/sizes TERAMATI from symbol table) ---------
// Defined in L40AndMainService.cpp for host linking; several
// belong to other TUs in the original (coordinator dedupe).
extern "C" {
extern int windowSize[2];            // 8 bytes
extern float accelerometerValues[3]; // 12
extern char priceBuffer[128];
extern char lastGamepadAxis[96];
extern int IsAndroidPaused;
extern int WasAndroidPaused;
extern int IsAndroidInMultiplayer;
extern int AND_bufferSwaps;
extern bool IsInitGraphics;
extern bool DoInitGraphics;
extern bool curWakeLock;
extern bool isLowMemoryDevice;
extern bool AND_AppStarted;
extern bool AND_AppInitialized;
extern double base_time;
extern int numItems;
extern ANDBillingItem* items;
extern ANDMutex* billingMutex;
extern ANDMutex* fileMutex;
extern ANDMutex* gameServiceMutex;
extern ANDMutex* AndroidEGLContext;
extern pthread_key_t ANDThreadStorageKey;
extern bool ANDThread_Initted;
extern jobject s_event_globalThiz;
extern jmethodID s_initEGL;
extern jmethodID s_makeCurrent;
extern jmethodID s_unMakeCurrent;
extern jmethodID s_swap;
extern jmethodID s_ScreenSetWakeLock;
extern jmethodID s_IsAppInstalled;
extern jmethodID s_OpenLink;
extern jmethodID s_GetDeviceType;
extern jmethodID s_IsWifiAvailable;
extern jmethodID s_IsNetworkAvailable;
extern jmethodID s_addSku;
extern jmethodID s_initBilling;
extern jmethodID s_setBillingKey;
extern jmethodID s_requestPurchase;
extern jmethodID s_localizedPrice;
int __android_log_print(int prio, const char* tag,
                        const char* fmt, ...);
}  // extern "C"

// --- external functions (other chunks/TUs) --------------------
JNIEnv* NVThreadGetCurrentJNIEnv();
void LIB_InputUpdate(int);
void NvUtilInit();
int NVEventGetNextEvent(NVEvent* ev, int wait);
void AND_KeyboardEvent(bool down, int code, int meta, bool);
void AND_TouchEvent(int action, int pointer, int x, int y);
void AND_KeyboardInitialize();
void AND_SystemInitialize();
void AND_GamepadUpdate();
void AND_FileUpdate(double delta);
void AND_ClearAchievementData(bool);
void OS_ApplicationPreinit();
bool OS_ApplicationInitialize(int argc, const char** argv);
bool OS_ApplicationStartup(int width, int height, int argc,
                           const char** argv);
bool OS_ApplicationTick(float delta);
void OS_ApplicationEvent(OSEventType type, void* param);
const char* War_HttpPost(const char* url);
const char* War_HttpGet(const char* url);
unsigned int War_HttpGetData(const char* url, char** intoData);

// --- the 49 functions -----------------------------------------
unsigned int OS_ScreenGetWidth();    // 0x31E0B8
unsigned int OS_ScreenGetHeight();   // 0x31E0C8
void OS_ScreenSetResolution(unsigned int width,
                            unsigned int height);  // 0x31E0D8 ret
void OS_SystemSet(OSDeviceChip chip, OSDeviceForm form,
                  OSDefinedDevice device);         // 0x31E0DC ret
void OS_SystemSetEmulatorTitle(const char* title); // 0x31E0E0 ret
void OS_SystemAcceptFiles();                       // 0x31E0E4 ret
void OS_ScreenSetRefresh(unsigned int rate);       // 0x31E0E8 ret
void OS_ThreadMakeCurrent();       // 0x31E0EC
void OS_ThreadUnmakeCurrent();     // 0x31E1CC
void OS_ScreenSwapBuffers();       // 0x31E2A4
bool initGraphics();               // 0x31E4AC
int32_t NVEventAppInit(int32_t argc, char** argv);  // 0x31E5D8
bool ProcessEvents(bool hasInput); // 0x31E778 (arg ignored)
int AndroidPaused();               // 0x31EF44
void SetAndroidPaused(int value);  // 0x31EF54
void AndroidPause();               // 0x31EF64
int32_t NVEventAppMain(int32_t argc, char** argv);  // 0x31EF78
void AND_BillingInit();            // 0x31F96C
void AND_BillingUpdate(bool calledFromApp);  // 0x31FB34
void AND_BillingShutdown();        // 0x31FC40
void OS_ScreenSetWakeLock(bool enabled);  // 0x31FCF8
bool OS_SystemCheckPause(int sleepTime);  // 0x31FD8C
void OS_SetIsMultiplayer(int value);      // 0x31FE0C
bool OS_ServiceIsAppInstalled(const char* appName);  // 0x3220BC
void OS_ServiceOpenLink(const char* link);           // 0x3221BC
void OS_ServiceRateApp(const char* appId);           // 0x32228C
void OS_ServiceUpdateApp(const char* appId);         // 0x322340
void OS_ServiceShowAd();                             // 0x3223F4
int OS_ServiceGetAdState(int adResultType);          // 0x32242C
extern "C" void Java_com_wardrumstudios_utils_WarService_jniWarService(
    JNIEnv* env, jobject clazz);                     // 0x322480
extern "C" void Java_com_wardrumstudios_utils_WarAdMob_jniWarAdMob(
    JNIEnv* env, jobject clazz);                     // 0x322534
void OS_ServiceLocalNotification(int secondsToFire,
                                 const char* title,
                                 const char* message);  // 0x3225E4
void OS_ServiceLocalNotificationAskPermission();  // 0x322660 ret
void OS_ServiceLocalNotificationCancel();         // 0x322664
void OS_ServiceCancelAd();                        // 0x322688 ret
const char* OS_HTTPPost(const char* url);         // 0x32268C thunk
const char* OS_HTTPGet(const char* url);          // 0x322840 thunk
unsigned int OS_HTTPGetData(const char* url,
                            char** intoData);     // 0x3229F4 thunk
ANDBillingItem* AND_BillingGetItem(const char* byId);  // 0x322BD8
void AND_ConnectionChange(bool isConnected);      // 0x322C4C
void AND_SkuChange(const char* sku, int eventId); // 0x322C90
void OS_BillingUpdate();                          // 0x322D44
void OS_BillingSubmitPurchaseIDs(OS_BillingPurchaseID* ids,
                                 int num);        // 0x322D4C
void OS_BillingSetKey(const char* key);           // 0x322F30
void OS_BillingRestorePurchases();                // 0x323000 ret
bool OS_BillingPurchaseRequest(const char* identifier);  // 0x323004
bool OS_BillingIsPurchased(const char* identifier);      // 0x323108
const char* OS_BillingPurchasePrice(const char* identifier);
                                                  // 0x323214
OSBillingConnection OS_BillingConnectionStatus(); // 0x32341C
