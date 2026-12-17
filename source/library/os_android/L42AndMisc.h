// L42_os_android — OSWrapper war_http/ANDPointing/ANDTiming/ANDDebug/
// ANDLanguage (20 fungsi). Status maks: reversed (belum verified).
// Sumber: disassembly/DWARF libGTASA.so SHA-256
// ab39a4ce9f3e83ef8a54e7772b42fd86772ab720e30eb4f50ce38fb79a073355.
// Label: TERAMATI = langsung dari instruksi/string/GOT/PLT/symtab;
// INFERENSI = nama/semantik dari konteks; BELUM TERBUKTI = belum pasti.
// Host compile tanpa Android SDK: JNI direpresentasikan tabel fungsi
// _JNIEnv pada indeks slot JNI asli (TERAMATI offset vtable/8);
// NVThreadGetCurrentJNIEnv/__android_log_print/OS_ApplicationEvent/
// LIB_InputEvent/_JNIEnv::Call*Method/NewObject adalah eksternal yang
// di-stub di tes (shortcut host, dikomentari di .cpp).
#pragma once
#include <cstddef>
#include <cstdint>

#include "../../core/Types.h"

struct _jobject {};
struct _jclass : _jobject {};
struct _jstring : _jobject {};
struct _jbyteArray : _jobject {};
struct _jmethodID {};
using jobject = _jobject*;
using jclass = _jclass*;
using jstring = _jstring*;
using jbyteArray = _jbyteArray*;
using jmethodID = _jmethodID*;

// Tabel JNI: slot void* pada indeks spesifikasi JNI (TERAMATI offset/8).
struct L42JNINativeInterface {
    void* slots[232]{};
};
enum : int {
    kL42JniFindClass = 6,               // 0x30
    kL42JniExceptionDescribe = 16,      // 0x80
    kL42JniNewGlobalRef = 21,           // 0xa8
    kL42JniDeleteLocalRef = 23,         // 0xb8
    kL42JniGetMethodID = 33,            // 0x108
    kL42JniNewStringUTF = 167,          // 0x538
    kL42JniGetStringUTFChars = 169,     // 0x548
    kL42JniReleaseStringUTFChars = 170, // 0x550
    kL42JniGetArrayLength = 171,        // 0x558
    kL42JniGetByteArrayElements = 184,  // 0x5c0
    kL42JniReleaseByteArrayElements = 192, // 0x600
    kL42JniExceptionCheck = 228,        // 0x720
};
// _JNIEnv: nama harus persis untuk mangling WarHttpInit
// (_Z11WarHttpInitP7_JNIEnv). Call*Method/NewObject varargs adalah
// simbol eksternal asli (_ZN7_JNIEnv...z, TERAMATI PLT), di-stub di tes.
struct _JNIEnv {
    const L42JNINativeInterface* functions = nullptr;
    jobject NewObject(jclass clazz, jmethodID methodID, ...)
        asm("_ZN7_JNIEnv9NewObjectEP7_jclassP10_jmethodIDz");
    int CallIntMethod(jobject obj, jmethodID methodID, ...)
        asm("_ZN7_JNIEnv13CallIntMethodEP8_jobjectP10_jmethodIDz");
    jobject CallObjectMethod(jobject obj, jmethodID methodID, ...)
        asm("_ZN7_JNIEnv16CallObjectMethodEP8_jobjectP10_jmethodIDz");
    void CallVoidMethod(jobject obj, jmethodID methodID, ...)
        asm("_ZN7_JNIEnv14CallVoidMethodEP8_jobjectP10_jmethodIDz");
};

// Enum tanpa enumerator bernama: nilai mentah dipertahankan (nama
// enumerator BELUM TERBUKTI; mangling hanya butuh nama tipe).
enum OSEventType : int {};

// DateTime (DWARF OSTime.h:12, ukuran 0x1c TERAMATI). Nama field
// INFERENSI dari urutan store OS_GetDateTime; field24 = tm_sec/100
// TERAMATI, nama/semantik aslinya BELUM TERBUKTI.
struct DateTime {
    int month;   // +0x00 tm_mon+1
    int day;     // +0x04 tm_mday
    int year;    // +0x08 tm_year+1900
    int hour;    // +0x0c tm_hour
    int minute;  // +0x10 tm_min
    int second;  // +0x14 tm_sec
    int field24; // +0x18 tm_sec/100
};
VALIDATE_SIZE(DateTime, 0x1c);
VALIDATE_OFFSET(DateTime, month, 0x00);
VALIDATE_OFFSET(DateTime, field24, 0x18);

// AND_TouchPoint (DWARF ANDPointing.cpp:10, ukuran 0x1c TERAMATI;
// Points = AND_TouchPoint[2] di 0x8b4ebc TERAMATI). Nama field
// INFERENSI dari akses AND_TouchEvent.
struct AND_TouchPoint {
    int x;          // +0x00
    int y;          // +0x04
    int state;      // +0x08: 0 pada type 1/4, 2 pada type 2
    int timeIndex;  // +0x0c: indeks times[], ditoggle (idx==0)
    float times[3]; // +0x10,+0x14,+0x18 (idx tak dibatasi: quirk)
};
VALIDATE_SIZE(AND_TouchPoint, 0x1c);
VALIDATE_OFFSET(AND_TouchPoint, state, 0x08);
VALIDATE_OFFSET(AND_TouchPoint, times, 0x10);

// pointers = ButtonContainer<3>[4] di 0x8b5028 (DWARF LIBInput.cpp:170,
// stride 0x78 TERAMATI). Hanya +0x18/+0x1c/+0x20 disentuh di chunk ini.
struct L42PointerContainer {
    char pad00[0x18];
    int x;       // +0x18
    int y;       // +0x1c
    int field20; // +0x20: ditulis 0
    char pad24[0x78 - 0x24];
};
VALIDATE_SIZE(L42PointerContainer, 0x78);
VALIDATE_OFFSET(L42PointerContainer, x, 0x18);

// Event stack AND_TouchEvent -> OS_ApplicationEvent(3, &event):
// layout TERAMATI dari store; nama field INFERENSI, pad14 tak ditulis.
struct L42TouchAppEvent {
    int id;      // +0x00
    int oldX;    // +0x04
    int oldY;    // +0x08
    int x;       // +0x0c
    int y;       // +0x10
    int pad14;   // +0x14 tak diinisialisasi di asli
    double time; // +0x18 OS_TimeAccurate-inlined
    int field20; // +0x20 = 0
};
VALIDATE_SIZE(L42TouchAppEvent, 0x28);
VALIDATE_OFFSET(L42TouchAppEvent, time, 0x18);
// Event stack AND_TouchEvent -> LIB_InputEvent(4, &event): TERAMATI.
struct L42TouchLibEvent {
    int id;      // +0x00
    int field04; // +0x04 = 0
    int x;       // +0x08 posisi Points terkini
    int y;       // +0x0c
    double time; // +0x10
    int field18; // +0x18 = 0
    int state;   // +0x1c Points[id].state
};
VALIDATE_SIZE(L42TouchLibEvent, 0x20);
VALIDATE_OFFSET(L42TouchLibEvent, state, 0x1c);

// Global asli (nama/alamat TERAMATI symtab/GOT).
extern double base_time;            // 0x8b4f08
extern int userSelectedLanguage;    // 0x8b4e6c
extern int deviceRegion;            // 0x8b4e70
extern AND_TouchPoint Points[2];    // 0x8b4ebc
extern L42PointerContainer pointers[4]; // 0x8b5028
extern jobject s_warHttp;           // 0x8bdda0
extern jclass s_warHttp_class;      // 0x8bdda8
extern jmethodID s_warHttpGet;      // 0x8bddb0
extern jmethodID s_warHttpPost;     // 0x8bddb8
extern jmethodID s_warHttpGetData;  // 0x8bddc0
extern jmethodID s_warAddLineFeeds; // 0x8bddc8
extern jmethodID s_warHttp_ctor;    // 0x8bddd0
extern jmethodID s_GetDeviceLocale; // GOT -> s_GetDeviceLocale
// Asli static (_ZL18s_event_globalThiz 0x8b60c0); diekspos berprefix
// L42_ agar tes/integrator bisa mengisi (shortcut host).
extern jobject L42_s_event_globalThiz;

// Eksternal (di-stub di tes).
_JNIEnv* NVThreadGetCurrentJNIEnv(); // _Z24NVThreadGetCurrentJNIEnvv
void OS_ApplicationEvent(OSEventType type, void* param);
void LIB_InputEvent(OSEventType type, void* param);

// --- 20 fungsi chunk L42 (urutan assignment) ---
void OS_DebugOut(const char* str);              // 0x31b418
void OS_DebugBreak();                           // 0x31b438
int OS_LanguageUserSelected();                  // 0x31e02c, OSLanguageCode (DWARF)
int OS_LanguageDeviceRegion();                  // 0x31e0a8, tipe enum BELUM TERBUKTI
void AND_TouchEvent(int type, int id, int x, int y); // 0x31ec0c
void AND_TouchInitialize();                     // 0x31f538
void AND_TimeInitialize();                      // 0x31f53c
double OS_TimeAccurate();                       // 0x31fa84
void OS_ThreadSleep(int value);                 // 0x31fe08
int OS_PointerGetNumber();                      // 0x320844
void OS_PointerLock(bool lock);                 // 0x32084c
int OS_PointerGetType(int index);               // 0x320850, OSPointingDevice (DWARF)
unsigned int OS_TimeMS();                       // 0x321f68
void OS_GetDateTime(DateTime* dateTime);        // 0x322028
const char* War_HttpPost(const char* url);      // 0x322690
const char* War_HttpGet(const char* url);       // 0x322844
unsigned int War_HttpGetData(const char* url, char** outData); // 0x3229f8
void WarHttpInit(_JNIEnv* env);                 // 0x334cfc
void WarHttp_EnsureInitialized();               // 0x334e50
void War_AddHttpGetLineFeeds(bool add);         // 0x334f10
