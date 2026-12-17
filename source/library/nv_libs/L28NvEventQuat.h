// L28 nv_libs: nv_event.cpp + nv_quat.cpp (48 fungsi).
// Sumber kebenaran: disassembly/DWARF libGTASA.so SHA-256
// ab39a4ce9f3e83ef8a54e7772b42fd86772ab720e30eb4f50ce38fb79a073355.
// Status maks: reversed (belum verified di perangkat).
// Label: TERAMATI = langsung dari disassembly; INFERENSI = nama/semantik
// ditebak dari konteks; BELUM TERBUKTI = belum bisa dipastikan.
#pragma once

#include <cstddef>
#include <cstdint>
#include <pthread.h>

// ---- Tipe JNI minimal (nama dipertahankan agar mangling sama persis) ----
// Shortcut berkomentar: hanya entri vtable yang dipakai chunk ini yang
// diberi tipe; sisanya padding void* pada offset yang sama (TERAMATI
// offset dari disassembly, cocok JNINativeInterface NDK).
struct _jobject {};
struct _jclass {};
struct _jmethodID {};
struct _jfieldID {};
using jobject = _jobject *;
using jclass = _jclass *;
using jmethodID = _jmethodID *;
using jfieldID = _jfieldID *;
using jboolean = unsigned char;
using jint = int;
using jsize = int;

struct JNINativeInterface {
    void *reserved[4];                                            // 0x00
    void *pad_20[2];                                              // 0x20
    jclass (*FindClass)(void *, const char *);                    // 0x30
    void *pad_38[10];                                             // 0x38
    void (*ExceptionClear)(void *);                               // 0x88
    void *pad_90[3];                                              // 0x90
    jobject (*NewGlobalRef)(void *, jobject);                     // 0xa8
    void (*DeleteGlobalRef)(void *, jobject);                     // 0xb0
    void (*DeleteLocalRef)(void *, jobject);                      // 0xb8
    void *pad_c0[9];                                              // 0xc0
    jmethodID (*GetMethodID)(void *, jclass, const char *,
                             const char *);                       // 0x108
    void *pad_110[60];                                            // 0x110
    jfieldID (*GetFieldID)(void *, jclass, const char *,
                           const char *);                         // 0x2f0
    jobject (*GetObjectField)(void *, jobject, jfieldID);         // 0x2f8
    void *pad_300[4];                                             // 0x300
    jint (*GetIntField)(void *, jobject, jfieldID);               // 0x320
    void *pad_328[43];                                            // 0x328
    jfieldID (*GetStaticFieldID)(void *, jclass, const char *,
                                 const char *);                   // 0x480
    void *pad_488[5];                                             // 0x488
    jint (*GetStaticIntField)(void *, jclass, jfieldID);          // 0x4b0
    void *pad_4b8[16];                                            // 0x4b8
    jobject (*NewStringUTF)(void *, const char *);                // 0x538
    void *pad_540[16];                                            // 0x540
    signed char *(*GetByteArrayElements)(void *, jobject,
                                         jboolean *);             // 0x5c0
    void *pad_5c8[7];                                             // 0x5c8
    void (*ReleaseByteArrayElements)(void *, jobject, signed char *,
                                     jint);                       // 0x600
    void *pad_608[22];                                            // 0x608
    jint (*RegisterNatives)(void *, jclass, const void *, jint);  // 0x6b8
};
static_assert(offsetof(JNINativeInterface, FindClass) == 0x30, "");
static_assert(offsetof(JNINativeInterface, RegisterNatives) == 0x6b8, "");

struct JNIInvokeInterface {
    void *reserved[3];                                            // 0x00
    void *DestroyJavaVM;                                          // 0x18
    void *AttachCurrentThread;                                    // 0x20
    void *DetachCurrentThread;                                    // 0x28
    jint (*GetEnv)(void *, void **, jint);                        // 0x30
};

struct _JavaVM {
    const JNIInvokeInterface *functions;
};

struct _JNIEnv {
    const JNINativeInterface *functions;
    // Eksternal (didefinisikan TU lain di aslinya; stub di tes).
    jboolean CallBooleanMethod(jobject, jmethodID, ...);
    jobject CallObjectMethod(jobject, jmethodID, ...);
    jint CallIntMethod(jobject, jmethodID, ...);
    void CallVoidMethod(jobject, jmethodID, ...);
};

// ---- Tipe event (layout DWARF nv_event.h) ----
enum NVEventType {
    NV_EVENT_KEY = 1,
    NV_EVENT_CHAR = 2,
    NV_EVENT_TOUCH = 3,
    NV_EVENT_MULTITOUCH = 4,
    NV_EVENT_ACCEL = 5,
    NV_EVENT_WINDOW_SIZE = 6,
    NV_EVENT_QUIT = 7,
    NV_EVENT_PAUSE = 8,
    NV_EVENT_RESUME = 9,
    NV_EVENT_LOMEM = 10,
    NV_EVENT_NUM_EVENT_DUMMY_DONTUSEME = 11,
    NV_EVENT_NUM_EVENTS = 10,
    NV_EVENT_FORCE_32BITS = 2147483647,
};

enum NVTouchEventType {
    NV_TOUCHACTION_UP = 0,
    NV_TOUCHACTION_DOWN = 1,
    NV_TOUCHACTION_MOVE = 2,
    NV_TOUCHACTION_FORCE_32BITS = 2147483647,
};

enum NVMultiTouchEventType {
    NV_MULTITOUCH_UP = 1,
    NV_MULTITOUCH_DOWN = 2,
    NV_MULTITOUCH_MOVE = 3,
    NV_MULTITOUCH_CANCEL = 4,
    NV_MULTITOUCH_POINTER_MASK = 65280,
    NV_MULTITOUCH_POINTER_SHIFT = 8,
    NV_MULTITOUCH_ACTION_MASK = 255,
    NV_MULTITOUCH_FORCE_32BITS = 2147483647,
};

enum NVKeyEventType {
    NV_KEYACTION_UP = 0,
    NV_KEYACTION_DOWN = 1,
    NV_KEYACTION_FORCE_32BITS = 2147483647,
};

enum NVKeyCode {
    NV_KEYCODE_NULL = 0, NV_KEYCODE_BACK = 1, NV_KEYCODE_TAB = 2,
    NV_KEYCODE_ENTER = 3, NV_KEYCODE_DEL = 4, NV_KEYCODE_SPACE = 5,
    NV_KEYCODE_ENDCALL = 6, NV_KEYCODE_HOME = 7, NV_KEYCODE_MENU = 8,
    NV_KEYCODE_STAR = 9, NV_KEYCODE_PLUS = 10, NV_KEYCODE_MINUS = 11,
    NV_KEYCODE_NUM = 12, NV_KEYCODE_DPAD_LEFT = 13, NV_KEYCODE_DPAD_UP = 14,
    NV_KEYCODE_DPAD_RIGHT = 15, NV_KEYCODE_DPAD_DOWN = 16,
    NV_KEYCODE_0 = 17, NV_KEYCODE_1 = 18, NV_KEYCODE_2 = 19,
    NV_KEYCODE_3 = 20, NV_KEYCODE_4 = 21, NV_KEYCODE_5 = 22,
    NV_KEYCODE_6 = 23, NV_KEYCODE_7 = 24, NV_KEYCODE_8 = 25,
    NV_KEYCODE_9 = 26, NV_KEYCODE_A = 27, NV_KEYCODE_B = 28,
    NV_KEYCODE_C = 29, NV_KEYCODE_D = 30, NV_KEYCODE_E = 31,
    NV_KEYCODE_F = 32, NV_KEYCODE_G = 33, NV_KEYCODE_H = 34,
    NV_KEYCODE_I = 35, NV_KEYCODE_J = 36, NV_KEYCODE_K = 37,
    NV_KEYCODE_L = 38, NV_KEYCODE_M = 39, NV_KEYCODE_N = 40,
    NV_KEYCODE_O = 41, NV_KEYCODE_P = 42, NV_KEYCODE_Q = 43,
    NV_KEYCODE_R = 44, NV_KEYCODE_S = 45, NV_KEYCODE_T = 46,
    NV_KEYCODE_U = 47, NV_KEYCODE_V = 48, NV_KEYCODE_W = 49,
    NV_KEYCODE_X = 50, NV_KEYCODE_Y = 51, NV_KEYCODE_Z = 52,
    NV_KEYCODE_ALT_LEFT = 53, NV_KEYCODE_ALT_RIGHT = 54,
    NV_KEYCODE_SHIFT_LEFT = 55, NV_KEYCODE_SHIFT_RIGHT = 56,
    NV_KEYCODE_APOSTROPHE = 57, NV_KEYCODE_SEMICOLON = 58,
    NV_KEYCODE_EQUALS = 59, NV_KEYCODE_COMMA = 60, NV_KEYCODE_PERIOD = 61,
    NV_KEYCODE_SLASH = 62, NV_KEYCODE_GRAVE = 63,
    NV_KEYCODE_BACKSLASH = 64, NV_KEYCODE_LEFT_BRACKET = 65,
    NV_KEYCODE_RIGHT_BRACKET = 66, NV_KEYCODE_CAPS_LOCK = 67,
    NV_KEYCODE_AT = 68, NV_KEYCODE_BACKSPACE = 69,
    NV_KEYCODE_FORCE_32BIT = 2147483647,
};

struct NVEventTouch { NVTouchEventType m_action; float m_x; float m_y; };
struct NVEventMultiTouch {
    NVMultiTouchEventType m_action;
    float m_x1, m_y1, m_x2, m_y2;
};
struct NVEventKey { NVKeyEventType m_action; NVKeyCode m_code; int metaState; };
struct NVEventChar { int m_unichar; };
struct NVEventAccel { float m_x, m_y, m_z; };
struct NVEventWindowSize { int m_w, m_h; };

struct NVEvent {
    NVEventType m_type;
    union NVEventData {
        NVEventTouch m_touch;
        NVEventMultiTouch m_multi;
        NVEventKey m_key;
        NVEventChar m_char;
        NVEventAccel m_accel;
        NVEventWindowSize m_size;
    } m_data;
};
static_assert(sizeof(NVEvent) == 0x18, "DWARF NVEvent 0x18");

struct NVEventSync {
    pthread_cond_t m_cond;
    bool m_block;
};

struct NVEventQueue {
    int32_t m_nextInsertIndex;   // 0x00
    int32_t m_headIndex;         // 0x04
    pthread_mutex_t m_mutex;     // 0x08
    NVEventSync m_nativeSync;    // 0x30
    NVEventSync m_javaSync;      // 0x64
    const int *m_waitEventTypes; // 0x98
    int m_waitEventTypeCount;    // 0xa0
    bool m_processingPause;      // 0xa4
    NVEvent m_events[256];       // 0xa8
};
#ifdef __ANDROID__
static_assert(offsetof(NVEventQueue, m_events) == 0xa8, "DWARF queue layout");
#endif

using NVEventPlatformAppHandle = jobject;

// siginfo: di Android pakai definisi sistem; di host definisi minimal
// (hanya 3 int pertama yang dibaca, TERAMATI).
#ifdef __ANDROID__
#include <csignal>
#else
struct siginfo {
    int si_signo;
    int si_errno;
    int si_code;
};
#endif

enum OSEventType : int;  // nilai dipakai: 10 (ImeClosed), 22 (sigaction)

// ---- Eksternal dari TU lain (stub hanya di tes) ----
_JNIEnv *NVThreadGetCurrentJNIEnv();
void NvAPKInit(jobject);
int NVEventAppMain(int, char **);
void WarBillingInit(_JNIEnv *);
void AND_MovieInit(_JNIEnv *);
void NvUtilInit();
jboolean WarGamepad_ProcessTouchpadAsPointer(_JNIEnv *, jobject, jobject,
                                             unsigned char);
void OS_ApplicationEvent(OSEventType, void *);
// Statik di TU lain aslinya; asm label mempertahankan mangled persis.
void *NVThreadSpawnProc(void *) asm("_ZL17NVThreadSpawnProcPv");

extern "C" int __android_log_print(int prio, const char *tag,
                                   const char *fmt, ...);

// Global eksternal yang ditulis/dibaca chunk ini.
extern _JavaVM *globalVM;
extern bool DoInitGraphics;
extern bool capsLockOn;
extern int IsAndroidPaused;
extern jmethodID s_getGamepadType;
extern jmethodID s_getGamepadButtons;
extern jmethodID s_getGamepadAxis;
extern jmethodID s_getGamepadTrack;
extern jclass WarKeyboard_class;
extern jmethodID s_ShowKeyboard;
extern jmethodID s_IsKeyboardShown;
extern jclass s_warHttp_class;
extern jmethodID s_warHttp_ctor;
extern jmethodID s_warHttpGet;
extern jmethodID s_warHttpPost;
extern jmethodID s_warHttpGetData;
extern jmethodID s_warAddLineFeeds;

// ---- 48 fungsi assignment ----
// nv_event.cpp
jobject GetThiz();
void NVEventEGLMakeCurrent();
void NVEventEGLUnmakeCurrent();
void NVEventEGLSwapBuffers();
bool NVEventEGLInit();
int32_t NVEventGetNextEvent(NVEvent *ev, int timeoutMsec);
const char *NVEventGetEventStr(NVEventType type);
int NVEventGetOrientation();
char *NVEventLoadFile(const char *filename);
void *NVEventGetTextureData(const char *filename, unsigned char *&data,
                            unsigned int &width, unsigned int &height,
                            unsigned int &format, unsigned int &type);
void NVEventReleaseTextureData(void *texture, unsigned char *data);
int32_t NVEventWaitForEvents(const int *eventTypes, int count,
                             int timeoutMsec);
// Statik aslinya (_ZL...): asm label agar mangled persis + bisa dites.
bool scanForEvents(NVEventQueue *q) asm("_ZL13scanForEventsP12NVEventQueue");
void NVEventUnhandledEvent(NVEvent *ev);
NVEventPlatformAppHandle NVEventGetPlatformAppHandle();
void NVImeClosed();
extern "C" void Java_com_nvidia_devtech_NvEventQueueActivity_jniNvAPKInit(
    _JNIEnv *env, jobject thiz, jobject obj);
extern "C" _JavaVM *GetJavaVM();
void android_sigaction(int sig, siginfo *info, void *context);
extern "C" jint JNI_OnLoad(_JavaVM *vm, void *reserved);
jboolean NVEventJNIInit(_JNIEnv *env, jobject thiz, bool doInitGraphics)
    asm("_ZL14NVEventJNIInitP7_JNIEnvP8_jobjectb");
jboolean NVEventTouchEvent(_JNIEnv *env, jobject thiz, int action, int x,
                           int y)
    asm("_ZL17NVEventTouchEventP7_JNIEnvP8_jobjectiii");
jboolean NVEventMultiTouchEvent(_JNIEnv *env, jobject thiz, int action,
                                int pointer, int x1, int y1, int x2, int y2)
    asm("_ZL22NVEventMultiTouchEventP7_JNIEnvP8_jobjectiiiiii");
jboolean NVEventMultiTouchEvent4(_JNIEnv *env, jobject thiz, int, int, int,
                                 int, int, int, int, int, int, int)
    asm("_ZL23NVEventMultiTouchEvent4P7_JNIEnvP8_jobjectiiiiiiiiii");
jboolean NVEventKeyEvent(_JNIEnv *env, jobject thiz, int action, int keyCode,
                         int unicode, int metaState)
    asm("_ZL15NVEventKeyEventP7_JNIEnvP8_jobjectiiii");
jboolean NVEventAccelerometerEvent(_JNIEnv *env, jobject thiz, float x,
                                   float y, float z)
    asm("_ZL25NVEventAccelerometerEventP7_JNIEnvP8_jobjectfff");
void NVEventCleanup(_JNIEnv *env) asm("_ZL14NVEventCleanupP7_JNIEnv");
void NVEventSetWindowSize(_JNIEnv *env, jobject thiz, int w, int h)
    asm("_ZL20NVEventSetWindowSizeP7_JNIEnvP8_jobjectii");
void NVEventQuitAndWait() asm("_ZL18NVEventQuitAndWaitv");
void NVEventResumeEvent() asm("_ZL18NVEventResumeEventv");
void NVEventPauseEvent() asm("_ZL17NVEventPauseEventv");
void NVLowMemory() asm("_ZL11NVLowMemoryv");
void *AND_GetObj();
void *NVEventMainLoopThreadFunc(void *arg)
    asm("_ZL25NVEventMainLoopThreadFuncPv");
// QUIRK TERAMATI: argumen pertama (q) diperlakukan sebagai NVEvent* dan
// argumen kedua diabaikan; queue yang dipakai selalu s_eventQueue global.
// Semua pemanggil internal meneruskan event di argumen pertama.
void NVEventInsertNewest(NVEventQueue *q, NVEvent *ev)
    asm("_ZL19NVEventInsertNewestP12NVEventQueueP7NVEvent");

// nv_quat.cpp (quat = float[4] x,y,z,w)
void NvQuatCopy(float *dst, const float *src);
void NvQuatConvertTo3x3Mat(float (*mat)[3], const float *quat);
void NvQuatIdentity(float *quat);
void NvQuatFromAngleAxis(float *quat, float angle, const float *axis);
void NvQuatX(float *quat, float angle);
void NvQuatY(float *quat, float angle);
void NvQuatZ(float *quat, float angle);
void NvQuatFromEuler(float *quat, float a, float b, float c);
void NvQuatMult(float *dst, const float *a, const float *b);
void NvQuatFromEulerReverse(float *quat, float a, float b, float c);
float NvQuatDot(const float *a, const float *b);
void NvQuatNLerp(float *dst, const float *a, const float *b, float t);
void NvQuatNormalize(float *dst, const float *src);
