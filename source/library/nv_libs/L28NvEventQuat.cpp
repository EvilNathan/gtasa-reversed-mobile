// L28 nv_libs: implementasi dari disassembly (lihat header).
#include "L28NvEventQuat.h"

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <csignal>
#include <ctime>

// s_vm BUKAN milik TU ini: storage tunggal asli _ZL4s_vm
// (0x8BD520) didefinisikan L30; JNI_OnLoad di bawah menulisnya
// langsung, persis str orig 0x327F70. Salinan anon-namespace
// lama membuat NVThreadGetCurrentJNIEnv (L30) tidak melihat
// vm dari JNI_OnLoad (batch27 svm-storage).
extern _JavaVM *s_vm asm("_ZL4s_vm");

namespace {

// Global statik TU asli (nama dari nm/DWARF).
jobject s_event_globalThiz;
jmethodID s_getOri;
jmethodID s_loadFile;
jfieldID s_event_dataId;
jfieldID s_event_lengthId;
jmethodID s_loadTexture;
jfieldID s_texDataId;
jfieldID s_widthId;
jfieldID s_heightId;
NVEventQueue s_eventQueue;
jmethodID s_initEGL;
jmethodID s_makeCurrent;
jmethodID s_unMakeCurrent;
jmethodID s_swap;
jmethodID s_finish;
// old_sa[32]: struct sigaction Android arm64, handler di offset 8 (TERAMATI).
struct AndroidSigaction {
    int sa_flags;
    int pad;
    void (*handler)(int, siginfo *, void *);
    char rest[16];
};
static_assert(sizeof(AndroidSigaction) == 32, "");
AndroidSigaction old_sa[32];
bool s_supportPauseResume = true;  // nilai awal .data = 1 (TERAMATI)
bool s_alreadyFinishing;
pthread_t s_mainThread;
int s_keyMapping[256];
bool KeyboardWasVisible;

const char *const kEventNames[10] = {
    "NV_EVENT_KEY",   "NV_EVENT_CHAR",  "NV_EVENT_TOUCH",
    "NV_EVENT_MULTITOUCH", "NV_EVENT_ACCEL", "NV_EVENT_WINDOW_SIZE",
    "NV_EVENT_QUIT",  "NV_EVENT_PAUSE", "NV_EVENT_RESUME", "NV_EVENT_LOMEM",
};

void Log(const char *msg) { __android_log_print(3, "NVEvent", "%s", msg); }

// QUIRK TERAMATI (GetNextEvent + WaitForEvents): timespec absolut
// {5, timeoutMsec*1000} apa adanya, bukan now+timeout.
void WaitNative(int timeoutMsec) {
    if (timeoutMsec < 0) {
        pthread_cond_wait(&s_eventQueue.m_nativeSync.m_cond,
                          &s_eventQueue.m_mutex);
    } else {
        timespec ts;
        ts.tv_sec = 5;
        ts.tv_nsec = static_cast<long>(timeoutMsec * 1000);
        pthread_cond_timedwait(&s_eventQueue.m_nativeSync.m_cond,
                               &s_eventQueue.m_mutex, &ts);
    }
}

// Inti insert yang di-inline 3x di aslinya (TERAMATI).
void InsertCore(const NVEvent *ev) {
    NVEventQueue &q = s_eventQueue;
    int32_t next = (q.m_nextInsertIndex + 1) & 0xff;
    int32_t head = q.m_headIndex;
    if (next != head || next == q.m_nextInsertIndex) {
        q.m_events[q.m_nextInsertIndex] = *ev;
        q.m_nextInsertIndex = next;
        return;
    }
    // Penuh: timpa slot berikutnya, kecuali tipenya 6..9 (dilindungi),
    // maka timpa head+2. QUIRK TERAMATI: bila keduanya 6..9 -> loop
    // tak berujung di aslinya (b .), dipertahankan apa adanya.
    int32_t cand = (head + 2) & 0xff;
    uint32_t tNext = static_cast<uint32_t>(q.m_events[next].m_type) - 6;
    int32_t slot = tNext > 3 ? next : cand;
    if (cand != head && tNext <= 3) {
        uint32_t tCand = static_cast<uint32_t>(q.m_events[cand].m_type) - 6;
        if (tCand <= 3) {
            for (;;) {
            }
        }
        slot = cand;
    }
    if (slot == head) {
        q.m_events[q.m_nextInsertIndex] = *ev;
        q.m_nextInsertIndex = next;
    } else {
        q.m_events[slot] = *ev;
    }
}

void InsertEvent(const NVEvent &ev) {
    NVEventInsertNewest(reinterpret_cast<NVEventQueue *>(
                            const_cast<NVEvent *>(&ev)),
                        nullptr);
}

// Kompaksi Resume/Pause/LowMemory yang identik (TERAMATI): salin event
// pertama bertipe 6..9 ke slot head, indeks tidak berubah.
void CompactProtected() {
    NVEventQueue &q = s_eventQueue;
    pthread_mutex_lock(&q.m_mutex);
    int32_t next = q.m_nextInsertIndex;
    int32_t i = q.m_headIndex;
    if (i != next) {
        for (;;) {
            uint32_t t = static_cast<uint32_t>(q.m_events[i].m_type) - 6;
            if (t <= 3) {
                q.m_events[q.m_headIndex] = q.m_events[i];
                break;
            }
            i = (i + 1) & 0xff;
            if (i == next)
                break;
        }
    }
    pthread_mutex_unlock(&q.m_mutex);
}

bool EGLCall(jmethodID method, const char *noEnvMsg, const char *failMsg) {
    _JNIEnv *env = NVThreadGetCurrentJNIEnv();
    if (!env || !s_event_globalThiz) {
        __android_log_print(3, "NVEvent", "%s", noEnvMsg);
        return false;
    }
    if (!env->CallBooleanMethod(s_event_globalThiz, method)) {
        __android_log_print(3, "NVEvent", "%s", failMsg);
        return false;
    }
    return true;
}

}  // namespace

jobject GetThiz() { return s_event_globalThiz; }

void NVEventEGLMakeCurrent() {
    EGLCall(s_makeCurrent, "Error: No valid JNI env in MakeCurrent",
            "Error: MakeCurrent failed");
}

void NVEventEGLUnmakeCurrent() {
    EGLCall(s_unMakeCurrent, "Error: No valid JNI env in UnMakeCurrent",
            "Error: UnMakeCurrent failed");
}

void NVEventEGLSwapBuffers() {
    EGLCall(s_swap, "Error: No valid JNI env in SwapBuffers",
            "Error: SwapBuffers failed");
}

bool NVEventEGLInit() {
    _JNIEnv *env = NVThreadGetCurrentJNIEnv();
    if (!env || !s_event_globalThiz) {
        // QUIRK TERAMATI: pesan sama dengan MakeCurrent.
        Log("Error: No valid JNI env in MakeCurrent");
        return false;
    }
    return env->CallBooleanMethod(s_event_globalThiz, s_initEGL, 2) != 0;
}

int32_t NVEventGetNextEvent(NVEvent *ev, int timeoutMsec) {
    NVEventQueue &q = s_eventQueue;
    pthread_mutex_lock(&q.m_mutex);
    if (q.m_processingPause) {
        q.m_processingPause = false;
        pthread_cond_signal(&q.m_javaSync.m_cond);
    }
    if (q.m_nextInsertIndex == q.m_headIndex) {
        if (timeoutMsec == 0) {
            pthread_mutex_unlock(&q.m_mutex);
            return 0;
        }
        if (q.m_nativeSync.m_block)
            WaitNative(timeoutMsec);
        if (q.m_nextInsertIndex == q.m_headIndex) {
            pthread_mutex_unlock(&q.m_mutex);
            return 0;
        }
    }
    *ev = q.m_events[q.m_headIndex];
    if (ev->m_type == NV_EVENT_PAUSE)
        q.m_processingPause = true;
    q.m_headIndex = (q.m_headIndex + 1) & 0xff;
    pthread_mutex_unlock(&q.m_mutex);
    return 1;
}

const char *NVEventGetEventStr(NVEventType type) {
    uint32_t i = static_cast<uint32_t>(type) - 1;
    if (i > 9)
        return "unknown event type!";
    return kEventNames[i];
}

int NVEventGetOrientation() {
    _JNIEnv *env = NVThreadGetCurrentJNIEnv();
    return env->CallIntMethod(s_event_globalThiz, s_getOri);
}

char *NVEventLoadFile(const char *filename) {
    _JNIEnv *env = NVThreadGetCurrentJNIEnv();
    jobject name = env->functions->NewStringUTF(env, filename);
    jobject raw = env->CallObjectMethod(s_event_globalThiz, s_loadFile, name);
    jobject dataObj =
        env->functions->GetObjectField(env, raw, s_event_dataId);
    jint length = env->functions->GetIntField(env, raw, s_event_lengthId);
    signed char *bytes =
        env->functions->GetByteArrayElements(env, dataObj, nullptr);
    char *out = new char[length + 1];
    std::memcpy(out, bytes, length);
    out[length] = '\0';
    env->functions->ReleaseByteArrayElements(env, dataObj, bytes, 0);
    env->functions->DeleteLocalRef(env, raw);
    return out;
}

void *NVEventGetTextureData(const char *filename, unsigned char *&data,
                            unsigned int &width, unsigned int &height,
                            unsigned int &format, unsigned int &type) {
    _JNIEnv *env = NVThreadGetCurrentJNIEnv();
    jobject name = env->functions->NewStringUTF(env, filename);
    jobject raw =
        env->CallObjectMethod(s_event_globalThiz, s_loadTexture, name);
    jobject dataObj = env->functions->GetObjectField(env, raw, s_texDataId);
    width = static_cast<unsigned int>(
        env->functions->GetIntField(env, raw, s_widthId));
    height = static_cast<unsigned int>(
        env->functions->GetIntField(env, raw, s_heightId));
    format = 0x1908;  // GL_RGBA (TERAMATI konstanta)
    type = 0x1401;    // GL_UNSIGNED_BYTE (TERAMATI konstanta)
    data = reinterpret_cast<unsigned char *>(
        env->functions->GetByteArrayElements(env, dataObj, nullptr));
    env->functions->DeleteLocalRef(env, raw);
    return dataObj;
}

void NVEventReleaseTextureData(void *texture, unsigned char *data) {
    _JNIEnv *env = NVThreadGetCurrentJNIEnv();
    env->functions->ReleaseByteArrayElements(
        env, static_cast<jobject>(texture),
        reinterpret_cast<signed char *>(data), 2);  // JNI_ABORT
    env->functions->DeleteLocalRef(env, static_cast<jobject>(texture));
}

int32_t NVEventWaitForEvents(const int *eventTypes, int count,
                             int timeoutMsec) {
    NVEventQueue &q = s_eventQueue;
    pthread_mutex_lock(&q.m_mutex);
    __android_log_print(3, "NVEvent",
                        "entered NVEventWaitForEvents, wait time %d",
                        timeoutMsec);
    q.m_waitEventTypes = eventTypes;
    q.m_waitEventTypeCount = count;
    int32_t result;
    if (scanForEvents(&q)) {
        result = 1;
    } else {
        if (q.m_nativeSync.m_block)
            WaitNative(timeoutMsec);
        result = scanForEvents(&q) ? 1 : 0;
    }
    q.m_waitEventTypes = nullptr;
    q.m_waitEventTypeCount = 0;
    pthread_mutex_unlock(&q.m_mutex);
    Log("exited NVEventWaitForEvents");
    return result;
}

bool scanForEvents(NVEventQueue * /*q*/) {
    // QUIRK TERAMATI: parameter diabaikan, selalu s_eventQueue global.
    NVEventQueue &q = s_eventQueue;
    Log("scanForEvents");
    for (int i = 0; i < q.m_waitEventTypeCount; ++i) {
        __android_log_print(3, "NVEvent", "    event %s",
                            NVEventGetEventStr(static_cast<NVEventType>(
                                q.m_waitEventTypes[i])));
    }
    int32_t i = q.m_headIndex;
    if (i == q.m_nextInsertIndex) {
        Log("event not matched");
        return false;
    }
    for (;;) {
        NVEventType t = q.m_events[i].m_type;
        __android_log_print(3, "NVEvent", "examining event type [%d]: %s", i,
                            NVEventGetEventStr(t));
        for (int j = 0; j < q.m_waitEventTypeCount; ++j) {
            if (t == static_cast<NVEventType>(q.m_waitEventTypes[j])) {
                Log("event matched");
                return true;
            }
        }
        i = (i + 1) & 0xff;
        if (i == q.m_nextInsertIndex)
            break;
    }
    Log("event not matched");
    return false;
}

void NVEventUnhandledEvent(NVEvent *ev) {
    if (!s_supportPauseResume)
        return;
    uint32_t t = static_cast<uint32_t>(ev->m_type) - 7;
    if (t > 1)
        return;
    __android_log_print(
        3, "NVEvent",
        "C:/Projects/OSWrapper\\OS_AND/BUILD/jnilibs/nv_event/nv_event.cpp, "
        "%s, line(694): \"supportPauseResume\" applications should handle "
        "NV_EVENT_PAUSE and NV_EVENT_QUIT",
        "NVEventUnhandledEvent");
}

NVEventPlatformAppHandle NVEventGetPlatformAppHandle() {
    return s_event_globalThiz;
}

void NVImeClosed() {
    KeyboardWasVisible = false;
    int value = 0;
    OS_ApplicationEvent(static_cast<OSEventType>(10), &value);
}

extern "C" void Java_com_nvidia_devtech_NvEventQueueActivity_jniNvAPKInit(
    _JNIEnv *, jobject, jobject obj) {
    NvAPKInit(obj);
}

extern "C" _JavaVM *GetJavaVM() { return globalVM; }

void android_sigaction(int sig, siginfo *info, void *context) {
    __android_log_print(3, "NVEvent", "android_sigaction signal %d (%d %d %d)",
                        sig, info->si_code, info->si_errno, info->si_signo);
    OS_ApplicationEvent(static_cast<OSEventType>(22), nullptr);
    old_sa[sig].handler(sig, info, context);
}

extern "C" jint JNI_OnLoad(_JavaVM *vm, void *) {
    globalVM = vm;
    s_vm = vm;
    jint version = 0x00010004;
    Log("JNI_OnLoad called");
    _JNIEnv *env = nullptr;
    if (vm->functions->GetEnv(vm, reinterpret_cast<void **>(&env), version) !=
        0) {
        Log("Failed to get the environment using GetEnv()");
        return -1;
    }
    // Tabel RegisterNatives 13 entri (TERAMATI dari .data.rel.ro).
    struct NativeMethod {
        const char *name;
        const char *signature;
        void *fnPtr;
    };
    NativeMethod methods[13] = {
        {"init", "(Z)Z", reinterpret_cast<void *>(&NVEventJNIInit)},
        {"touchEvent", "(IIILandroid/view/MotionEvent;)Z",
         reinterpret_cast<void *>(&NVEventTouchEvent)},
        {"multiTouchEvent", "(IIIIIILandroid/view/MotionEvent;)Z",
         reinterpret_cast<void *>(&NVEventMultiTouchEvent)},
        {"multiTouchEvent4", "(IIIIIIIIIILandroid/view/MotionEvent;)Z",
         reinterpret_cast<void *>(&NVEventMultiTouchEvent4)},
        {"keyEvent", "(IIIILandroid/view/KeyEvent;)Z",
         reinterpret_cast<void *>(&NVEventKeyEvent)},
        {"accelerometerEvent", "(FFF)Z",
         reinterpret_cast<void *>(&NVEventAccelerometerEvent)},
        {"cleanup", "()V", reinterpret_cast<void *>(&NVEventCleanup)},
        {"setWindowSize", "(II)V",
         reinterpret_cast<void *>(&NVEventSetWindowSize)},
        {"quitAndWait", "()V", reinterpret_cast<void *>(&NVEventQuitAndWait)},
        {"resumeEvent", "()V", reinterpret_cast<void *>(&NVEventResumeEvent)},
        {"pauseEvent", "()V", reinterpret_cast<void *>(&NVEventPauseEvent)},
        {"imeClosed", "()V", reinterpret_cast<void *>(&NVImeClosed)},
        {"lowMemoryEvent", "()V", reinterpret_cast<void *>(&NVLowMemory)},
    };
    jclass cls = env->functions->FindClass(
        env, "com/nvidia/devtech/NvEventQueueActivity");
    env->functions->RegisterNatives(env, cls, methods, 13);
    // QUIRK TERAMATI: yang dilog konstanta 13, bukan hasil RegisterNatives.
    __android_log_print(3, "NVEvent", "RegisterNatives %d", 13);
    s_initEGL = env->functions->GetMethodID(env, cls, "InitEGLAndGLES2",
                                            "(I)Z");
    s_finish = env->functions->GetMethodID(env, cls, "finish", "()V");
    s_swap = env->functions->GetMethodID(env, cls, "swapBuffers", "()Z");
    s_makeCurrent =
        env->functions->GetMethodID(env, cls, "makeCurrent", "()Z");
    s_unMakeCurrent =
        env->functions->GetMethodID(env, cls, "unMakeCurrent", "()Z");

    // Aslinya: malloc(0x20), sa_flags=4 (SA_SIGINFO) di +0,
    // sa_sigaction di +8, sigemptyset mask di +0x10, lalu
    // sigaction untuk 4,6,7,8,11,16,13 menyimpan handler lama
    // ke old_sa[sig] (TERAMATI; batch48 case_batch2_nv satu-
    // satunya failure: orig malloc(n=32) sebelum sigemptyset,
    // rev sigemptyset langsung dari struct stack). Buffer
    // tidak di-free orig (tidak ada free di log), bocor sama.
    // Host glibc: layout sigaction beda (mask 128 byte), jadi
    // jalur host tetap struct host; jalur Android persis orig.
    const int signals[] = {4, 6, 7, 8, 11, 16, 13};
#ifdef __ANDROID__
    AndroidSigaction *sa = static_cast<AndroidSigaction *>(
        std::malloc(sizeof(AndroidSigaction)));
    // Batch50: JANGAN memset(sa,0,32) -- compiler mengubah
    // malloc+memset-nol jadi calloc (tak direkam GOT malloc),
    // sehingga log rev batch49 mulai sigemptyset padahal orig
    // malloc(n=32) (satu-satunya failure case_batch2_nv).
    // Isi field eksplisit: flags/pad/handler/mask.
    sa->sa_flags = 4; // SA_SIGINFO bionic
    sa->pad = 0;
    sa->handler = &android_sigaction;
    sigemptyset(reinterpret_cast<sigset_t *>(sa->rest));
    reinterpret_cast<unsigned long long *>(sa->rest)[1] = 0;
    for (int sig : signals)
        sigaction(sig, reinterpret_cast<struct sigaction *>(sa),
                  reinterpret_cast<struct sigaction *>(&old_sa[sig]));
#else
    struct sigaction sa {};
    sa.sa_sigaction = reinterpret_cast<void (*)(int, siginfo_t *, void *)>(
        &android_sigaction);
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_SIGINFO;
    for (int sig : signals) {
        struct sigaction old {};
        sigaction(sig, &sa, &old);
        old_sa[sig].handler =
            reinterpret_cast<void (*)(int, siginfo *, void *)>(
                old.sa_sigaction);
    }
#endif
    return version;
}

namespace {

void MapKey(_JNIEnv *env, jclass cls, const char *name, int nvCode) {
    jfieldID field = env->functions->GetStaticFieldID(env, cls, name, "I");
    if (!field) {
        env->functions->ExceptionClear(env);
        return;
    }
    jint code = env->functions->GetStaticIntField(env, cls, field);
    // QUIRK TERAMATI: hanya cek code <= 255 (signed), negatif lolos.
    if (code <= 255)
        s_keyMapping[code] = nvCode;
}

}  // namespace

jboolean NVEventJNIInit(_JNIEnv *env, jobject thiz, bool doInitGraphics) {
    if (!s_event_globalThiz) {
        s_event_globalThiz = env->functions->NewGlobalRef(env, thiz);
        if (!s_event_globalThiz)
            Log("Error: Thiz NewGlobalRef failed!");
        __android_log_print(3, "NVEvent", "Thiz NewGlobalRef: 0x%p",
                            static_cast<void *>(s_event_globalThiz));
    }
    Log("initMap");
    jclass keyEventCls = env->functions->FindClass(env, "android/view/KeyEvent");
    std::memset(s_keyMapping, 0, sizeof(s_keyMapping));
    // Urutan persis disassembly (TERAMATI).
    MapKey(env, keyEventCls, "KEYCODE_BACK", NV_KEYCODE_BACK);
    MapKey(env, keyEventCls, "KEYCODE_TAB", NV_KEYCODE_TAB);
    MapKey(env, keyEventCls, "KEYCODE_ENTER", NV_KEYCODE_ENTER);
    MapKey(env, keyEventCls, "KEYCODE_MENU", NV_KEYCODE_MENU);
    MapKey(env, keyEventCls, "KEYCODE_SPACE", NV_KEYCODE_SPACE);
    MapKey(env, keyEventCls, "KEYCODE_ENDCALL", NV_KEYCODE_ENDCALL);
    MapKey(env, keyEventCls, "KEYCODE_HOME", NV_KEYCODE_HOME);
    MapKey(env, keyEventCls, "KEYCODE_DPAD_LEFT", NV_KEYCODE_DPAD_LEFT);
    MapKey(env, keyEventCls, "KEYCODE_DPAD_UP", NV_KEYCODE_DPAD_UP);
    MapKey(env, keyEventCls, "KEYCODE_DPAD_RIGHT", NV_KEYCODE_DPAD_RIGHT);
    MapKey(env, keyEventCls, "KEYCODE_DPAD_DOWN", NV_KEYCODE_DPAD_DOWN);
    MapKey(env, keyEventCls, "KEYCODE_DPAD_CENTER", NV_KEYCODE_ENTER);
    MapKey(env, keyEventCls, "KEYCODE_DEL", NV_KEYCODE_DEL);
    MapKey(env, keyEventCls, "KEYCODE_0", NV_KEYCODE_0);
    MapKey(env, keyEventCls, "KEYCODE_1", NV_KEYCODE_1);
    MapKey(env, keyEventCls, "KEYCODE_2", NV_KEYCODE_2);
    MapKey(env, keyEventCls, "KEYCODE_3", NV_KEYCODE_3);
    MapKey(env, keyEventCls, "KEYCODE_4", NV_KEYCODE_4);
    MapKey(env, keyEventCls, "KEYCODE_5", NV_KEYCODE_5);
    MapKey(env, keyEventCls, "KEYCODE_6", NV_KEYCODE_6);
    MapKey(env, keyEventCls, "KEYCODE_7", NV_KEYCODE_7);
    MapKey(env, keyEventCls, "KEYCODE_8", NV_KEYCODE_8);
    MapKey(env, keyEventCls, "KEYCODE_9", NV_KEYCODE_9);
    MapKey(env, keyEventCls, "KEYCODE_A", NV_KEYCODE_A);
    MapKey(env, keyEventCls, "KEYCODE_B", NV_KEYCODE_B);
    MapKey(env, keyEventCls, "KEYCODE_C", NV_KEYCODE_C);
    MapKey(env, keyEventCls, "KEYCODE_D", NV_KEYCODE_D);
    MapKey(env, keyEventCls, "KEYCODE_E", NV_KEYCODE_E);
    MapKey(env, keyEventCls, "KEYCODE_F", NV_KEYCODE_F);
    MapKey(env, keyEventCls, "KEYCODE_G", NV_KEYCODE_G);
    MapKey(env, keyEventCls, "KEYCODE_H", NV_KEYCODE_H);
    MapKey(env, keyEventCls, "KEYCODE_I", NV_KEYCODE_I);
    MapKey(env, keyEventCls, "KEYCODE_J", NV_KEYCODE_J);
    MapKey(env, keyEventCls, "KEYCODE_K", NV_KEYCODE_K);
    MapKey(env, keyEventCls, "KEYCODE_L", NV_KEYCODE_L);
    MapKey(env, keyEventCls, "KEYCODE_M", NV_KEYCODE_M);
    MapKey(env, keyEventCls, "KEYCODE_N", NV_KEYCODE_N);
    MapKey(env, keyEventCls, "KEYCODE_O", NV_KEYCODE_O);
    MapKey(env, keyEventCls, "KEYCODE_P", NV_KEYCODE_P);
    MapKey(env, keyEventCls, "KEYCODE_Q", NV_KEYCODE_Q);
    MapKey(env, keyEventCls, "KEYCODE_R", NV_KEYCODE_R);
    MapKey(env, keyEventCls, "KEYCODE_S", NV_KEYCODE_S);
    MapKey(env, keyEventCls, "KEYCODE_T", NV_KEYCODE_T);
    MapKey(env, keyEventCls, "KEYCODE_U", NV_KEYCODE_U);
    MapKey(env, keyEventCls, "KEYCODE_V", NV_KEYCODE_V);
    MapKey(env, keyEventCls, "KEYCODE_W", NV_KEYCODE_W);
    MapKey(env, keyEventCls, "KEYCODE_X", NV_KEYCODE_X);
    MapKey(env, keyEventCls, "KEYCODE_Y", NV_KEYCODE_Y);
    MapKey(env, keyEventCls, "KEYCODE_Z", NV_KEYCODE_Z);
    MapKey(env, keyEventCls, "KEYCODE_STAR", NV_KEYCODE_STAR);
    MapKey(env, keyEventCls, "KEYCODE_PLUS", NV_KEYCODE_PLUS);
    MapKey(env, keyEventCls, "KEYCODE_MINUS", NV_KEYCODE_MINUS);
    MapKey(env, keyEventCls, "KEYCODE_NUM", NV_KEYCODE_NUM);
    MapKey(env, keyEventCls, "KEYCODE_ALT_LEFT", NV_KEYCODE_ALT_LEFT);
    MapKey(env, keyEventCls, "KEYCODE_ALT_RIGHT", NV_KEYCODE_ALT_RIGHT);
    MapKey(env, keyEventCls, "KEYCODE_SHIFT_LEFT", NV_KEYCODE_SHIFT_LEFT);
    MapKey(env, keyEventCls, "KEYCODE_SHIFT_RIGHT", NV_KEYCODE_SHIFT_RIGHT);
    MapKey(env, keyEventCls, "KEYCODE_APOSTROPHE", NV_KEYCODE_APOSTROPHE);
    MapKey(env, keyEventCls, "KEYCODE_SEMICOLON", NV_KEYCODE_SEMICOLON);
    MapKey(env, keyEventCls, "KEYCODE_EQUALS", NV_KEYCODE_EQUALS);
    MapKey(env, keyEventCls, "KEYCODE_COMMA", NV_KEYCODE_COMMA);
    MapKey(env, keyEventCls, "KEYCODE_PERIOD", NV_KEYCODE_PERIOD);
    MapKey(env, keyEventCls, "KEYCODE_SLASH", NV_KEYCODE_SLASH);
    MapKey(env, keyEventCls, "KEYCODE_GRAVE", NV_KEYCODE_GRAVE);
    MapKey(env, keyEventCls, "KEYCODE_LEFT_BRACKET", NV_KEYCODE_LEFT_BRACKET);
    MapKey(env, keyEventCls, "KEYCODE_BACKSLASH", NV_KEYCODE_BACKSLASH);
    MapKey(env, keyEventCls, "KEYCODE_RIGHT_BRACKET",
           NV_KEYCODE_RIGHT_BRACKET);
    MapKey(env, keyEventCls, "KEYCODE_CAPS_LOCK", NV_KEYCODE_CAPS_LOCK);
    MapKey(env, keyEventCls, "KEYCODE_AT", NV_KEYCODE_AT);
    MapKey(env, keyEventCls, "KEYCODE_BACKSPACE", NV_KEYCODE_BACKSPACE);

    Log("file methods");
    jclass activityCls = env->functions->FindClass(
        env, "com/nvidia/devtech/NvEventQueueActivity");
    s_loadFile = env->functions->GetMethodID(
        env, activityCls, "loadFile",
        "(Ljava/lang/String;)Lcom/nvidia/devtech/NvEventQueueActivity$"
        "RawData;");
    jclass rawDataCls = env->functions->FindClass(
        env, "com/nvidia/devtech/NvEventQueueActivity$RawData");
    s_event_lengthId =
        env->functions->GetFieldID(env, rawDataCls, "length", "I");
    s_event_dataId = env->functions->GetFieldID(env, rawDataCls, "data", "[B");

    Log("texture methods");
    s_loadTexture = env->functions->GetMethodID(
        env, activityCls, "loadTexture",
        "(Ljava/lang/String;)Lcom/nvidia/devtech/NvEventQueueActivity$"
        "RawTexture;");
    jclass rawTexCls = env->functions->FindClass(
        env, "com/nvidia/devtech/NvEventQueueActivity$RawTexture");
    s_widthId = env->functions->GetFieldID(env, rawTexCls, "width", "I");
    s_heightId = env->functions->GetFieldID(env, rawTexCls, "height", "I");
    s_texDataId = env->functions->GetFieldID(env, rawTexCls, "data", "[B");
    s_getOri =
        env->functions->GetMethodID(env, activityCls, "getOrientation", "()I");

    s_eventQueue.m_nextInsertIndex = 0;
    s_eventQueue.m_headIndex = 0;
    pthread_mutex_init(&s_eventQueue.m_mutex, nullptr);
    pthread_cond_init(&s_eventQueue.m_nativeSync.m_cond, nullptr);
    s_eventQueue.m_nativeSync.m_block = true;
    pthread_cond_init(&s_eventQueue.m_javaSync.m_cond, nullptr);
    s_eventQueue.m_javaSync.m_block = true;
    s_eventQueue.m_processingPause = false;
    s_eventQueue.m_waitEventTypeCount = 0;
    s_eventQueue.m_waitEventTypes = nullptr;
    Log("Leave NVEventInit");

    __android_log_print(3, "WarGamepad", "%s", "JNI Init");
    jclass gamepadCls =
        env->functions->FindClass(env, "com/wardrumstudios/utils/WarGamepad");
    struct NativeMethod {
        const char *name;
        const char *signature;
        void *fnPtr;
    };
    NativeMethod gamepadMethod = {
        "processTouchpadAsPointer", "(Landroid/view/ViewParent;Z)Z",
        reinterpret_cast<void *>(&WarGamepad_ProcessTouchpadAsPointer)};
    env->functions->RegisterNatives(env, gamepadCls, &gamepadMethod, 1);
    s_getGamepadType =
        env->functions->GetMethodID(env, gamepadCls, "GetGamepadType", "(I)I");
    s_getGamepadButtons = env->functions->GetMethodID(
        env, gamepadCls, "GetGamepadButtons", "(I)I");
    s_getGamepadAxis =
        env->functions->GetMethodID(env, gamepadCls, "GetGamepadAxis", "(II)F");
    s_getGamepadTrack = env->functions->GetMethodID(env, gamepadCls,
                                                    "GetGamepadTrack", "(III)I");
    __android_log_print(3, "WarGamepad", "%s", "JNI Done Init");

    WarBillingInit(env);
    WarKeyboard_class =
        env->functions->FindClass(env, "com/wardrumstudios/utils/WarMedia");
    s_ShowKeyboard =
        env->functions->GetMethodID(env, WarKeyboard_class, "ShowKeyboard",
                                    "(I)V");
    s_IsKeyboardShown = env->functions->GetMethodID(
        env, WarKeyboard_class, "IsKeyboardShown", "()Z");

    jclass httpCls =
        env->functions->FindClass(env, "com/wardrumstudios/utils/WarHttp");
    s_warHttp_class = reinterpret_cast<jclass>(
        env->functions->NewGlobalRef(env, reinterpret_cast<jobject>(httpCls)));
    s_warHttp_ctor = env->functions->GetMethodID(
        env, s_warHttp_class, "<init>",
        "(Lcom/wardrumstudios/utils/WarBase;)V");
    s_warHttpGet = env->functions->GetMethodID(
        env, s_warHttp_class, "HttpGet", "(Ljava/lang/String;)Ljava/lang/String;");
    s_warHttpPost = env->functions->GetMethodID(
        env, s_warHttp_class, "HttpPost",
        "(Ljava/lang/String;)Ljava/lang/String;");
    s_warHttpGetData = env->functions->GetMethodID(
        env, s_warHttp_class, "HttpGetData", "(Ljava/lang/String;)[B");
    s_warAddLineFeeds =
        env->functions->GetMethodID(env, s_warHttp_class,
                                    "AddHttpGetLineFeeds", "(Z)V");

    AND_MovieInit(env);
    DoInitGraphics = doInitGraphics;
    Log("Calling NVEventAppInit");
    NvUtilInit();
    jclass cls2 = env->functions->FindClass(
        env, "com/nvidia/devtech/NvEventQueueActivity");
    jmethodID getSupport = env->functions->GetMethodID(
        env, cls2, "getSupportPauseResume", "()Z");
    if (getSupport) {
        s_supportPauseResume =
            env->CallBooleanMethod(s_event_globalThiz, getSupport) != 0;
    }
    __android_log_print(3, "NVEvent",
                        "spawning thread support supportPauseResume %d",
                        s_supportPauseResume ? 1 : 0);
    Log("No app jni");
    s_alreadyFinishing = false;
    // Struct arg thread 0x30: {0, fn, char name[32]} (TERAMATI).
    struct ThreadArg {
        void *reserved;
        void *(*fn)(void *);
        char name[32];
    };
    ThreadArg *arg = static_cast<ThreadArg *>(std::malloc(sizeof(ThreadArg)));
    arg->reserved = nullptr;
    arg->fn = &NVEventMainLoopThreadFunc;
    std::strncpy(arg->name, "NVEvent", 31);
    if (pthread_create(&s_mainThread, nullptr, &NVThreadSpawnProc, arg) != 0)
        std::free(arg);
    Log("thread spawned");
    return 1;
}

jboolean NVEventTouchEvent(_JNIEnv *env, jobject, int action, int x, int y) {
    static jclass cls = env->functions->FindClass(env, "android/view/MotionEvent");
    static jfieldID downField =
        env->functions->GetStaticFieldID(env, cls, "ACTION_DOWN", "I");
    static jfieldID upField =
        env->functions->GetStaticFieldID(env, cls, "ACTION_UP", "I");
    static jint downValue =
        env->functions->GetStaticIntField(env, cls, downField);
    static jint upValue = env->functions->GetStaticIntField(env, cls, upField);
    NVEvent ev{};
    ev.m_type = NV_EVENT_TOUCH;
    ev.m_data.m_touch.m_action =
        action == upValue ? NV_TOUCHACTION_UP
        : action == downValue ? NV_TOUCHACTION_DOWN
                              : NV_TOUCHACTION_MOVE;
    ev.m_data.m_touch.m_x = static_cast<float>(x);
    ev.m_data.m_touch.m_y = static_cast<float>(y);
    InsertEvent(ev);
    return 1;
}

jboolean NVEventMultiTouchEvent(_JNIEnv *env, jobject, int action,
                                int pointer, int x1, int y1, int x2, int y2) {
    static jclass cls = env->functions->FindClass(env, "android/view/MotionEvent");
    static jfieldID downField =
        env->functions->GetStaticFieldID(env, cls, "ACTION_DOWN", "I");
    static jfieldID upField =
        env->functions->GetStaticFieldID(env, cls, "ACTION_UP", "I");
    static jfieldID cancelField =
        env->functions->GetStaticFieldID(env, cls, "ACTION_CANCEL", "I");
    static jfieldID maskField = env->functions->GetStaticFieldID(
        env, cls, "ACTION_POINTER_ID_MASK", "I");
    static jint downValue =
        env->functions->GetStaticIntField(env, cls, downField);
    static jint upValue = env->functions->GetStaticIntField(env, cls, upField);
    static jint cancelValue =
        env->functions->GetStaticIntField(env, cls, cancelField);
    static jint maskValue =
        env->functions->GetStaticIntField(env, cls, maskField);

    int pointerBits = pointer > 1 ? 0x300 : (pointer != 0 ? 0x100 : 0);
    int masked = action & ~maskValue;
    int code = masked == upValue ? NV_MULTITOUCH_UP
               : masked == downValue ? NV_MULTITOUCH_DOWN
               : masked == cancelValue ? NV_MULTITOUCH_CANCEL
                                       : NV_MULTITOUCH_MOVE;
    NVEvent ev{};
    ev.m_type = NV_EVENT_MULTITOUCH;
    ev.m_data.m_multi.m_action =
        static_cast<NVMultiTouchEventType>(code | pointerBits);
    ev.m_data.m_multi.m_x1 = static_cast<float>(x1);
    ev.m_data.m_multi.m_y1 = static_cast<float>(y1);
    ev.m_data.m_multi.m_x2 = static_cast<float>(x2);
    ev.m_data.m_multi.m_y2 = static_cast<float>(y2);
    // Konstanta mentah 0x106/6 (TERAMATI), bukan dari field Java.
    if (action == 0x106) {
        ev.m_data.m_multi.m_action =
            static_cast<NVMultiTouchEventType>(code | 0x100);
        ev.m_data.m_multi.m_x2 = 0.0f;
        ev.m_data.m_multi.m_y2 = 0.0f;
    } else if (action == 6) {
        ev.m_data.m_multi.m_action =
            static_cast<NVMultiTouchEventType>(pointerBits | NV_MULTITOUCH_UP);
        ev.m_data.m_multi.m_x1 = 0.0f;
        ev.m_data.m_multi.m_y1 = 0.0f;
    }
    InsertEvent(ev);
    return 1;
}

jboolean NVEventMultiTouchEvent4(_JNIEnv *, jobject, int, int, int, int, int,
                                 int, int, int, int, int) {
    return 1;  // TERAMATI: langsung return true, tanpa insert.
}

jboolean NVEventKeyEvent(_JNIEnv *env, jobject, int action, int keyCode,
                         int unicode, int metaState) {
    static jclass cls = env->functions->FindClass(env, "android/view/KeyEvent");
    static jfieldID upField =
        env->functions->GetStaticFieldID(env, cls, "ACTION_UP", "I");
    static jint upValue = env->functions->GetStaticIntField(env, cls, upField);
    static int lastAction;
    static int lastCode;

    if (keyCode <= 255) {
        int mapped = s_keyMapping[keyCode];
        if ((action == 3 || action == 4) && mapped == NV_KEYCODE_CAPS_LOCK) {
            capsLockOn = action == 3;
            return 1;
        }
        if (mapped == 0 || mapped != lastCode || lastAction != action) {
            if (mapped != 0) {
                NVEvent ev{};
                ev.m_type = NV_EVENT_KEY;
                ev.m_data.m_key.m_action =
                    action != upValue ? NV_KEYACTION_DOWN : NV_KEYACTION_UP;
                ev.m_data.m_key.m_code = static_cast<NVKeyCode>(mapped);
                ev.m_data.m_key.metaState = metaState;
                InsertEvent(ev);
            }
        }
        lastAction = action;
        lastCode = mapped;
    }
    if (unicode != 0 && action != upValue) {
        NVEvent ev{};
        ev.m_type = NV_EVENT_CHAR;
        ev.m_data.m_char.m_unichar = unicode;
        InsertEvent(ev);
    }
    return 1;
}

jboolean NVEventAccelerometerEvent(_JNIEnv *, jobject, float x, float y,
                                   float z) {
    if (IsAndroidPaused)
        return 1;
    NVEvent ev{};
    ev.m_type = NV_EVENT_ACCEL;
    ev.m_data.m_accel.m_x = x;
    ev.m_data.m_accel.m_y = y;
    ev.m_data.m_accel.m_z = z;
    InsertEvent(ev);
    return 1;
}

void NVEventCleanup(_JNIEnv *) {
    _JNIEnv *env = NVThreadGetCurrentJNIEnv();
    if (!env || !s_event_globalThiz)
        Log("Error: DestroyingRegisteredObjectInstance no TLS data!");
    // QUIRK TERAMATI: sesudah log error tetap lanjut memakai env/thiz.
    env->functions->DeleteGlobalRef(env, s_event_globalThiz);
    s_event_globalThiz = nullptr;
    Log("Released global thiz!");
    pthread_mutex_destroy(&s_eventQueue.m_mutex);
    s_eventQueue.m_nativeSync.m_block = false;
    pthread_cond_broadcast(&s_eventQueue.m_nativeSync.m_cond);
    s_eventQueue.m_javaSync.m_block = false;
    pthread_cond_broadcast(&s_eventQueue.m_javaSync.m_cond);
    pthread_cond_destroy(&s_eventQueue.m_nativeSync.m_cond);
    pthread_cond_destroy(&s_eventQueue.m_javaSync.m_cond);
}

void NVEventSetWindowSize(_JNIEnv *, jobject, int w, int h) {
    NVEvent ev{};
    ev.m_type = NV_EVENT_WINDOW_SIZE;
    ev.m_data.m_size.m_w = w;
    ev.m_data.m_size.m_h = h;
    InsertEvent(ev);
}

void NVEventQuitAndWait() {
    if (s_alreadyFinishing)
        return;
    Log("Posting quit event");
    // Tanpa lock (TERAMATI): buang semua event antre.
    s_eventQueue.m_headIndex = s_eventQueue.m_nextInsertIndex;
    NVEvent ev{};
    ev.m_type = NV_EVENT_QUIT;
    InsertEvent(ev);
    s_eventQueue.m_nativeSync.m_block = false;
    pthread_cond_broadcast(&s_eventQueue.m_nativeSync.m_cond);
    Log("Waiting for main loop exit");
    pthread_join(s_mainThread, nullptr);
    Log("Main loop exited");
}

void NVEventResumeEvent() {
    CompactProtected();
    NVEvent ev{};
    ev.m_type = NV_EVENT_RESUME;
    InsertEvent(ev);
}

void NVEventPauseEvent() {
    CompactProtected();
    NVEvent ev{};
    ev.m_type = NV_EVENT_PAUSE;
    InsertEvent(ev);
}

void NVLowMemory() {
    CompactProtected();
    NVEvent ev{};
    ev.m_type = NV_EVENT_LOMEM;
    InsertEvent(ev);
}

void *AND_GetObj() { return s_event_globalThiz; }

void *NVEventMainLoopThreadFunc(void *) {
    NVEventAppMain(0, nullptr);
    s_eventQueue.m_javaSync.m_block = false;
    pthread_cond_broadcast(&s_eventQueue.m_javaSync.m_cond);
    s_alreadyFinishing = true;
    _JNIEnv *env = NVThreadGetCurrentJNIEnv();
    env->CallVoidMethod(s_event_globalThiz, s_finish);
    return nullptr;
}

void NVEventInsertNewest(NVEventQueue *q, NVEvent * /*ev*/) {
    // QUIRK TERAMATI: q adalah event-nya, ev diabaikan (lihat header).
    const NVEvent *ev = reinterpret_cast<const NVEvent *>(q);
    if (s_alreadyFinishing)
        return;
    NVEventQueue &queue = s_eventQueue;
    pthread_mutex_lock(&queue.m_mutex);
    bool signalNative;
    bool waitJava = false;
    if (queue.m_waitEventTypes) {
        signalNative = false;
        for (int i = 0; i < queue.m_waitEventTypeCount; ++i) {
            if (ev->m_type ==
                static_cast<NVEventType>(queue.m_waitEventTypes[i])) {
                signalNative = true;
                break;
            }
        }
    } else if (ev->m_type == NV_EVENT_PAUSE) {
        signalNative = true;
        waitJava = true;
    } else {
        signalNative = true;
    }
    InsertCore(ev);
    if (signalNative)
        pthread_cond_signal(&queue.m_nativeSync.m_cond);
    if (waitJava) {
        if (queue.m_javaSync.m_block)
            pthread_cond_wait(&queue.m_javaSync.m_cond, &queue.m_mutex);
        Log("java unblocking from native handling pause");
    }
    pthread_mutex_unlock(&queue.m_mutex);
}

// ---- nv_quat.cpp ----
void NvQuatCopy(float *dst, const float *src) {
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    dst[3] = src[3];
}

void NvQuatConvertTo3x3Mat(float (*mat)[3], const float *quat) {
    float x = quat[0], y = quat[1], z = quat[2], w = quat[3];
    float xx = 2.0f * x * x, yy = 2.0f * y * y, zz = 2.0f * z * z;
    float xy = 2.0f * x * y, xz = 2.0f * x * z, xw = 2.0f * x * w;
    float yz = 2.0f * y * z, yw = 2.0f * y * w, zw = 2.0f * z * w;
    mat[0][0] = 1.0f - yy - zz;
    mat[0][1] = xy - zw;
    mat[0][2] = xz + yw;
    mat[1][0] = xy + zw;
    mat[1][1] = 1.0f - xx - zz;
    mat[1][2] = yz - xw;
    mat[2][0] = xz - yw;
    mat[2][1] = yz + xw;
    mat[2][2] = 1.0f - xx - yy;
}

void NvQuatIdentity(float *quat) {
    quat[0] = 0.0f;
    quat[1] = 0.0f;
    quat[2] = 0.0f;
    quat[3] = 1.0f;
}

void NvQuatFromAngleAxis(float *quat, float angle, const float *axis) {
    float half = angle * 0.5f;
    float c = std::cos(half);
    float s = std::sin(half);
    quat[0] = s * axis[0];
    quat[1] = s * axis[1];
    quat[2] = s * axis[2];
    quat[3] = c;
}

void NvQuatX(float *quat, float angle) {
    float half = angle * 0.5f;
    float c = std::cos(half);
    float s = std::sin(half);
    quat[0] = s;
    quat[1] = 0.0f;
    quat[2] = 0.0f;
    quat[3] = c;
}

void NvQuatY(float *quat, float angle) {
    float half = angle * 0.5f;
    float c = std::cos(half);
    float s = std::sin(half);
    quat[0] = 0.0f;
    quat[1] = s;
    quat[2] = 0.0f;
    quat[3] = c;
}

void NvQuatZ(float *quat, float angle) {
    float half = angle * 0.5f;
    float c = std::cos(half);
    float s = std::sin(half);
    quat[0] = 0.0f;
    quat[1] = 0.0f;
    quat[2] = s;
    quat[3] = c;
}

void NvQuatFromEuler(float *quat, float a, float b, float c) {
    // INFERENSI (triase r5): komposisi Hamilton Qz(c)*Qy(a)*Qx(b).
    // Rumus lama salah tanda suku kedua y/z (device: 1000/1000
    // check Euler+Reverse gagal, x bitwise sama).
    float sa = std::sin(a * 0.5f), ca = std::cos(a * 0.5f);
    float sb = std::sin(b * 0.5f), cb = std::cos(b * 0.5f);
    float sc = std::sin(c * 0.5f), cc = std::cos(c * 0.5f);
    quat[0] = cc * ca * sb - sc * sa * cb;
    quat[1] = cc * sa * cb + sc * ca * sb;
    quat[2] = sc * ca * cb - cc * sa * sb;
    quat[3] = cc * ca * cb + sc * sa * sb;
}

void NvQuatMult(float *dst, const float *a, const float *b) {
    float ax = a[0], ay = a[1], az = a[2], aw = a[3];
    float bx = b[0], by = b[1], bz = b[2], bw = b[3];
    // INFERENSI (triase r5): Hamilton biasa.  Tanda fmsub lama
    // salah baca operand (device mult/nlerp 2278 fail di luar
    // Euler).
    dst[0] = aw * bx + ax * bw + ay * bz - az * by;
    dst[1] = aw * by - ax * bz + ay * bw + az * bx;
    dst[2] = aw * bz + ax * by - ay * bx + az * bw;
    dst[3] = aw * bw - ax * bx - ay * by - az * bz;
}

void NvQuatFromEulerReverse(float *quat, float a, float b, float c) {
    float sa = std::sin(a * 0.5f), ca = std::cos(a * 0.5f);
    float sb = std::sin(b * 0.5f), cb = std::cos(b * 0.5f);
    float sc = std::sin(c * 0.5f), cc = std::cos(c * 0.5f);
    // INFERENSI (triase r5): urutan terbalik Qx(b)*Qy(a)*Qz(c).
    quat[0] = cc * sb * ca + sc * cb * sa;
    quat[1] = cc * cb * sa - sc * sb * ca;
    quat[2] = sc * cb * ca + cc * sb * sa;
    quat[3] = cc * cb * ca - sc * sb * sa;
}

float NvQuatDot(const float *a, const float *b) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3];
}

void NvQuatNLerp(float *dst, const float *a, const float *b, float t) {
    float u = 1.0f - t;
    if (NvQuatDot(a, b) < 0.0f) {
        // TERAMATI disasm 0x3314b8 (triase r6): fnmul/fmla =
        // t*b - u*a (negasi a, bukan b); tanda terbalik dari
        // u*a-t*b, itu sebab 1536 fail ~separuh check dot<0.
        dst[0] = t * b[0] - u * a[0];
        dst[1] = t * b[1] - u * a[1];
        dst[2] = t * b[2] - u * a[2];
        dst[3] = t * b[3] - u * a[3];
    } else {
        dst[0] = u * a[0] + t * b[0];
        dst[1] = u * a[1] + t * b[1];
        dst[2] = u * a[2] + t * b[2];
        dst[3] = u * a[3] + t * b[3];
    }
    float len = std::sqrt(dst[0] * dst[0] + dst[1] * dst[1] +
                          dst[2] * dst[2] + dst[3] * dst[3]);
    float inv = 1.0f / len;
    dst[0] *= inv;
    dst[1] *= inv;
    dst[2] *= inv;
    dst[3] *= inv;
}

void NvQuatNormalize(float *dst, const float *src) {
    float len = std::sqrt(src[0] * src[0] + src[1] * src[1] +
                          src[2] * src[2] + src[3] * src[3]);
    float inv = 1.0f / len;
    dst[0] = src[0] * inv;
    dst[1] = src[1] * inv;
    dst[2] = src[2] * inv;
    dst[3] = src[3] * inv;
}
