// L42_os_android — implementasi dari disassembly arm64 libGTASA.so
// (SHA-256 ab39a4ce...73355). Status: reversed, BUKAN verified.
// Shortcut host (dikomentari di titik pakai): tabel JNI _JNIEnv
// menggantikan jni.h; War_HttpGet/Post berbagi helper (asli duplikat);
// Http*/AddLineFeeds memanggil WarHttp_EnsureInitialized (asli salinan
// inline yang identik, termasuk nomor baris log 49); statik waktu
// OS_TimeAccurate (last_current_time 0x8b4f20, lastPrint 0x8b4f28)
// dipakai bersama OS_TimeMS/AND_TouchEvent karena alamatnya sama
// TERAMATI di ketiga fungsi.
#include "L42AndMisc.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <sys/time.h>
#include <unistd.h>

extern "C" int __android_log_print(int prio, const char* tag,
                                   const char* fmt, ...);

// Global asli (alamat di header). Nilai awal BSS = 0/nullptr TERAMATI.
double base_time = 0.0;
int userSelectedLanguage = 0;
int deviceRegion = 0;
AND_TouchPoint Points[2]{};
L42PointerContainer pointers[4]{};
jobject s_warHttp = nullptr;
jclass s_warHttp_class = nullptr;
jmethodID s_warHttpGet = nullptr;
jmethodID s_warHttpPost = nullptr;
jmethodID s_warHttpGetData = nullptr;
jmethodID s_warAddLineFeeds = nullptr;
jmethodID s_warHttp_ctor = nullptr;
jmethodID s_GetDeviceLocale = nullptr;
jobject L42_s_event_globalThiz = nullptr;

namespace {

// fcvtzu w, d TERAMATI: trunc ke uint32 dengan saturasi (negatif/NaN
// -> 0, >UINT32_MAX -> UINT32_MAX).
std::uint32_t Fcvtzu(double v) {
    if (!(v > 0.0)) return 0;
    if (v >= 4294967296.0) return 0xffffffffu;
    return static_cast<std::uint32_t>(v);
}

// Inti OS_TimeAccurate yang di-inline juga ke OS_TimeMS dan
// AND_TouchEvent (3x): gettimeofday, lalu current-base_time.
// Quirk TERAMATI: tv_usec di luar [0,1000000] -> pecahan diambil dari
// last_current_time (frac + 0.00033, konstanta rodata 0x736d28),
// bukan dari tv_usec; lastPrint diperbarui bila selisih > 5.0 detik
// tanpa efek lain (sisa debug print yang ter-optimize-out, INFERENSI).
double AccurateNow() {
    static double last_current_time = 0.0; // 0x8b4f20
    static double lastPrint = 0.0;         // 0x8b4f28
    timeval tv{};
    gettimeofday(&tv, nullptr);
    double sec = static_cast<double>(tv.tv_sec);
    double frac;
    if (tv.tv_usec > 1000000 || tv.tv_usec < 0) {
        double last = last_current_time;
        frac = last - static_cast<double>(Fcvtzu(last)) + 0.00033;
    } else {
        frac = static_cast<double>(tv.tv_usec) / 1000000.0;
    }
    double current = sec + frac;
    double prevPrint = lastPrint;
    last_current_time = current;
    if (current - prevPrint > 5.0) lastPrint = current;
    return current - base_time;
}

template <typename F>
F JniFn(const _JNIEnv* env, int slot) {
    return reinterpret_cast<F>(env->functions->slots[slot]);
}

// Pola cek exception war_http TERAMATI: ExceptionCheck() & 0xff,
// log "JNI Exception (line %d):" prio 3 tag "OSWrapper", lalu
// ExceptionDescribe(). Tanpa ExceptionClear, tanpa early-return.
void CheckJniException(_JNIEnv* env, int line) {
    using ExceptionCheckFn = unsigned char (*)(_JNIEnv*);
    using ExceptionDescribeFn = void (*)(_JNIEnv*);
    if ((JniFn<ExceptionCheckFn>(env, kL42JniExceptionCheck)(env) & 0xff) != 0) {
        __android_log_print(3, "OSWrapper", "JNI Exception (line %d):", line);
        JniFn<ExceptionDescribeFn>(env, kL42JniExceptionDescribe)(env);
    }
}

// War_HttpGet/War_HttpPost: badan identik TERAMATI (diff disassembly
// hanya methodID + nomor baris exception kedua: Get 103, Post 81).
const char* WarHttpGetOrPost(const char* url, jmethodID method, int line) {
    WarHttp_EnsureInitialized(); // asli: salinan inline identik
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    using NewStringUTFn = jstring (*)(_JNIEnv*, const char*);
    using DeleteLocalRefFn = void (*)(_JNIEnv*, jobject);
    using GetStringUTFCharsFn = const char* (*)(_JNIEnv*, jstring, unsigned char*);
    using ReleaseStringUTFCharsFn = void (*)(_JNIEnv*, jstring, const char*);
    jstring jurl = JniFn<NewStringUTFn>(env, kL42JniNewStringUTF)(env, url);
    jobject jresult = env->CallObjectMethod(s_warHttp, method, jurl);
    JniFn<DeleteLocalRefFn>(env, kL42JniDeleteLocalRef)(env, jurl);
    // Tanpa null-check TERAMATI: hasil Java null akan crash di sini.
    const char* chars = JniFn<GetStringUTFCharsFn>(
        env, kL42JniGetStringUTFChars)(env, static_cast<jstring>(jresult), nullptr);
    std::size_t len = std::strlen(chars);
    char* buf = static_cast<char*>(std::malloc(len + 1));
    std::strcpy(buf, chars);
    JniFn<ReleaseStringUTFCharsFn>(env, kL42JniReleaseStringUTFChars)(
        env, static_cast<jstring>(jresult), chars);
    CheckJniException(env, line);
    return buf; // jresult local ref sengaja tak dihapus (TERAMATI)
}

} // namespace

// 0x31b418: tail-call __android_log_print(3,"OSWrapper","%s",str).
void OS_DebugOut(const char* str) {
    __android_log_print(3, "OSWrapper", "%s", str);
}

// 0x31b438: log "HALT" lalu brk #1 (tak pernah return).
void OS_DebugBreak() {
    __android_log_print(3, "OSWrapper", "HALT");
#if defined(__aarch64__)
    __asm__ volatile("brk #1");
#else
    __builtin_trap(); // shortcut host: padanan brk #1
#endif
}

// 0x31e02c: kode locale Java -> tabel rodata 0x737060 (TERAMATI
// {0,7,8,10,5,14,15,18,19,11}); di luar 0..9 (unsigned) -> 0.
// Hasil disimpan ke userSelectedLanguage dan dikembalikan.
int OS_LanguageUserSelected() {
    static const int kTable[10] = {0, 7, 8, 10, 5, 14, 15, 18, 19, 11};
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    int code = env->CallIntMethod(L42_s_event_globalThiz, s_GetDeviceLocale);
    int result = (static_cast<unsigned int>(code) > 9) ? 0 : kTable[code];
    userSelectedLanguage = result;
    return result;
}

// 0x31e0a8: return deviceRegion apa adanya.
int OS_LanguageDeviceRegion() { return deviceRegion; }

// 0x31ec0c: type/id/x/y (nama INFERENSI). Tanpa bounds-check id
// (TERAMATI; Points hanya [2], pointers [4]).
// - type 1/4: Points[id].state=0, catat waktu ke times[timeIndex],
//   timeIndex=(timeIndex==0), lalu LIB_InputEvent(4).
// - type 2: Points[id].x=y=-1, state=2, lalu LIB_InputEvent(4).
// - type lain: tanpa LIB_InputEvent.
// Di semua type: bila posisi Points[id] != (x,y), perbarui Points +
// pointers[id] dan kirim OS_ApplicationEvent(3) SEBELUM LIB_InputEvent.
// Quirk: pada type 2 posisi -1,-1 langsung tertimpa (x,y) bila beda,
// jadi event aplikasi tetap terkirim dengan old=-1,-1.
void AND_TouchEvent(int type, int id, int x, int y) {
    bool sendLibEvent;
    if (type == 1 || type == 4) {
        Points[id].state = 0;
        double t = AccurateNow();
        int idx = Points[id].timeIndex;
        Points[id].times[idx] = static_cast<float>(t);
        Points[id].timeIndex = (idx == 0) ? 1 : 0;
        sendLibEvent = true;
    } else if (type == 2) {
        Points[id].x = -1;
        Points[id].y = -1;
        Points[id].state = 2;
        sendLibEvent = true;
    } else {
        sendLibEvent = false;
    }

    int oldX = Points[id].x;
    int oldY = Points[id].y;
    if (oldX != x || oldY != y) {
        L42TouchAppEvent event{};
        event.id = id;
        event.oldX = oldX;
        event.oldY = oldY;
        event.x = x;
        event.y = y;
        // pad14 tak ditulis di asli; di-nolkan di sini (shortcut host).
        double t = AccurateNow();
        Points[id].x = x;
        Points[id].y = y;
        pointers[id].x = x;
        pointers[id].y = y;
        event.time = t;
        event.field20 = 0;
        pointers[id].field20 = 0;
        OS_ApplicationEvent(static_cast<OSEventType>(3), &event);
    }

    if (!sendLibEvent) return;
    L42TouchLibEvent event{};
    event.id = id;
    event.field04 = 0;
    event.x = Points[id].x;
    event.y = Points[id].y;
    event.time = AccurateNow();
    event.field18 = 0;
    event.state = Points[id].state;
    LIB_InputEvent(static_cast<OSEventType>(4), &event);
}

// 0x31f538: ret kosong.
void AND_TouchInitialize() {}

// 0x31f53c: base_time = tv_sec + tv_usec/1e6 (tanpa quirk usec).
void AND_TimeInitialize() {
    timeval tv{};
    gettimeofday(&tv, nullptr);
    base_time = static_cast<double>(tv.tv_sec) +
                static_cast<double>(tv.tv_usec) / 1000000.0;
}

// 0x31fa84: lihat AccurateNow.
double OS_TimeAccurate() { return AccurateNow(); }

// 0x31fe08: tail-call usleep(value) TANPA konversi satuan (TERAMATI;
// pemanggil mengirim 1000..20000, jadi satuan efektif mikrodetik).
void OS_ThreadSleep(int value) {
    usleep(static_cast<useconds_t>(value));
}

// 0x320844: selalu 2.
int OS_PointerGetNumber() { return 2; }

// 0x32084c: ret kosong (argumen diabaikan).
void OS_PointerLock(bool) {}

// 0x320850: index unsigned <2 -> 2, selain itu -1 (csinv TERAMATI).
int OS_PointerGetType(int index) {
    return (static_cast<unsigned int>(index) < 2) ? 2 : -1;
}

// 0x321f68: (unsigned int)(AccurateNow()*1000.0) via fcvtzu
// (saturasi; fragmen ekor di 0x33546c TERAMATI melompat balik).
unsigned int OS_TimeMS() {
    return Fcvtzu(AccurateNow() * 1000.0);
}

// 0x322028: clock_gettime(CLOCK_REALTIME=0) -> localtime_r -> field.
// Quirk TERAMATI: field24 = tm_sec/100 (magic divide), praktis 0.
void OS_GetDateTime(DateTime* dateTime) {
    timespec ts{};
    clock_gettime(0, &ts);
    std::time_t t = static_cast<std::time_t>(ts.tv_sec);
    std::tm tmv{};
    localtime_r(&t, &tmv);
    dateTime->day = tmv.tm_mday;
    dateTime->month = tmv.tm_mon + 1;
    dateTime->year = tmv.tm_year + 1900;
    dateTime->hour = tmv.tm_hour;
    dateTime->minute = tmv.tm_min;
    dateTime->second = tmv.tm_sec;
    dateTime->field24 = tmv.tm_sec / 100;
}

// 0x322690 / 0x322844: lihat WarHttpGetOrPost (baris 81 / 103).
const char* War_HttpPost(const char* url) {
    return WarHttpGetOrPost(url, s_warHttpPost, 81);
}
const char* War_HttpGet(const char* url) {
    return WarHttpGetOrPost(url, s_warHttpGet, 103);
}

// 0x3229f8: byte[] Java -> malloc+memcpy; *outData hanya ditulis
// bila hasil non-null, return panjang (0 bila null). Release mode 2
// (JNI_ABORT, TERAMATI). Exception line 126.
unsigned int War_HttpGetData(const char* url, char** outData) {
    WarHttp_EnsureInitialized(); // asli: salinan inline identik
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    using NewStringUTFn = jstring (*)(_JNIEnv*, const char*);
    using DeleteLocalRefFn = void (*)(_JNIEnv*, jobject);
    using GetArrayLengthFn = int (*)(_JNIEnv*, jobject);
    using GetByteArrayElementsFn = signed char* (*)(_JNIEnv*, jbyteArray, unsigned char*);
    using ReleaseByteArrayElementsFn = void (*)(_JNIEnv*, jbyteArray, signed char*, int);
    jstring jurl = JniFn<NewStringUTFn>(env, kL42JniNewStringUTF)(env, url);
    jobject jresult = env->CallObjectMethod(s_warHttp, s_warHttpGetData, jurl);
    JniFn<DeleteLocalRefFn>(env, kL42JniDeleteLocalRef)(env, jurl);
    int len = 0;
    if (jresult != nullptr) {
        len = JniFn<GetArrayLengthFn>(env, kL42JniGetArrayLength)(env, jresult);
        signed char* elems = JniFn<GetByteArrayElementsFn>(
            env, kL42JniGetByteArrayElements)(
            env, static_cast<jbyteArray>(jresult), nullptr);
        char* buf = static_cast<char*>(
            std::malloc(static_cast<std::size_t>(static_cast<long long>(len))));
        *outData = buf;
        std::memcpy(buf, elems, static_cast<std::size_t>(static_cast<long long>(len)));
        JniFn<ReleaseByteArrayElementsFn>(env, kL42JniReleaseByteArrayElements)(
            env, static_cast<jbyteArray>(jresult), elems, 2);
    }
    CheckJniException(env, 126);
    return static_cast<unsigned int>(len);
}

// 0x334cfc: FindClass WarHttp -> global ref -> GetMethodID x5.
// Tanpa exception check (TERAMATI). String TERAMATI rodata.
void WarHttpInit(_JNIEnv* env) {
    using FindClassFn = jclass (*)(_JNIEnv*, const char*);
    using NewGlobalRefFn = jobject (*)(_JNIEnv*, jobject);
    using GetMethodIDFn = jmethodID (*)(_JNIEnv*, jclass, const char*, const char*);
    auto findClass = JniFn<FindClassFn>(env, kL42JniFindClass);
    auto newGlobalRef = JniFn<NewGlobalRefFn>(env, kL42JniNewGlobalRef);
    auto getMethodID = JniFn<GetMethodIDFn>(env, kL42JniGetMethodID);
    s_warHttp_class = findClass(env, "com/wardrumstudios/utils/WarHttp");
    s_warHttp_class = static_cast<jclass>(newGlobalRef(env, s_warHttp_class));
    s_warHttp_ctor = getMethodID(env, s_warHttp_class, "<init>",
                                 "(Lcom/wardrumstudios/utils/WarBase;)V");
    s_warHttpGet = getMethodID(env, s_warHttp_class, "HttpGet",
                               "(Ljava/lang/String;)Ljava/lang/String;");
    s_warHttpPost = getMethodID(env, s_warHttp_class, "HttpPost",
                                "(Ljava/lang/String;)Ljava/lang/String;");
    s_warHttpGetData = getMethodID(env, s_warHttp_class, "HttpGetData",
                                   "(Ljava/lang/String;)[B");
    s_warAddLineFeeds = getMethodID(env, s_warHttp_class,
                                    "AddHttpGetLineFeeds", "(Z)V");
}

// 0x334e50: bila s_warHttp null, buat objek WarHttp(globalThiz) dan
// jadikan global ref; exception -> log baris 49 + describe.
void WarHttp_EnsureInitialized() {
    if (s_warHttp != nullptr) return;
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    s_warHttp = env->NewObject(s_warHttp_class, s_warHttp_ctor,
                               L42_s_event_globalThiz);
    using NewGlobalRefFn = jobject (*)(_JNIEnv*, jobject);
    s_warHttp = JniFn<NewGlobalRefFn>(env, kL42JniNewGlobalRef)(env, s_warHttp);
    CheckJniException(env, 49);
}

// 0x334f10: ensure, lalu CallVoidMethod(s_warHttp, s_warAddLineFeeds,
// add&1) tail-call (TERAMATI and w3,w19,#1).
void War_AddHttpGetLineFeeds(bool add) {
    WarHttp_EnsureInitialized(); // asli: salinan inline identik
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    env->CallVoidMethod(s_warHttp, s_warAddLineFeeds,
                        static_cast<int>(add) & 1);
}
