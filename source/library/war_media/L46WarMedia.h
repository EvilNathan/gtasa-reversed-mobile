#pragma once

#include <cstddef>

// L46WarMedia — original war_media.cpp
// (AndNSight/C:/Projects/OSWrapper/OS_AND/BUILD/jnilibs/
// war_media/war_media.cpp, DWARF decl_file).
// All 50 ledger symbols of chunk L46_war_media
// (0x31B6A0..0x3335D8, see .cpp per-function addresses)
// reimplemented from the arm64 disassembly + DWARF of
// libGTASA.so SHA-256 ab39a4ce...073355.
// Status: reversed, NOT verified (verified only by Farhan
// after a real-device test).
// Claims are TERAMATI (disassembly/relocations/symtab/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Shape of the TU (TERAMATI): AND_MovieInit(JNIEnv*) does
// FindClass("com/wardrumstudios/utils/WarMedia") and 46
// GetMethodID lookups (instance methods, vtable slot 0x108)
// into the s_* jmethodID globals below; the class ref itself
// is not stored. Every other entry fetches
// NVThreadGetCurrentJNIEnv() and calls one Java method on
// s_event_globalThiz (the WarMedia instance, static in its
// own TU at 0x8B60C0) through the cached ID. No exception
// check anywhere in the chunk (TERAMATI).
//
// Quirks preserved (TERAMATI, details in .cpp):
// - AND_VibratePhone calls through s_ConvertToBitmap, not
//   s_VibratePhone: it invokes Java ConvertToBitmap([BI)Z
//   with a single int argument via CallVoidMethod.
// - AND_FileRename drops its int parameter; the Java
//   FileRename(String,String,I)Z third argument is whatever
//   the varargs register held.
// - AND_MovieClearText/AND_MovieDisplayText ignore their
//   bool parameter and pass no argument to (Z)V methods.
// - AND_PlayMovie(path,bool,bool,float) ignores the first
//   bool (no MovieSetSkippable call, unlike the 6-arg form).
// - Both AND_PlayMovie forms and AND_MoviePlayInWindow call
//   Java PlayMovieInWindow(String,IIIIFIIIZ)V; the third I
//   after the float is the second bool widened to int, and
//   the trailing Z is 0 for PlayMovie, 1 for InWindow.
// - LoadAllGamesFromCloud is a bare tail-call to
//   NVThreadGetCurrentJNIEnv (result discarded); the other
//   cloud stubs return nullptr/false without touching Java,
//   even though AND_MovieInit still looks their methods up.
// - AND_GetDeviceID strncpy's 0x80 bytes into a 256-byte
//   buffer with no forced NUL; AND_GetAndroidBuildinfo and
//   the AppId getters strcpy unbounded. None of them
//   null-checks the returned jstring (only
//   AND_FileGetArchiveName does).
// - OS_SystemGetAppId and AND_GetAppId are byte-identical
//   bodies caching into staticAppId.
// - GetStringUTFChars isCopy points at an uninitialized
//   stack byte in the string getters (never read back).

// ---- minimal JNI types (names TERAMATI from mangling) ------
struct _jobject { virtual ~_jobject() = default; };
struct _jclass : _jobject {};
struct _jstring : _jobject {};
struct _jbyteArray : _jobject {};
struct _jmethodID;

// OSFile.h typedef (DWARF decl_line 40); enumerator names/
// values BELUM TERBUKTI (only passed through to Java).
typedef enum { OSFArchive_None = 0 } OSFileArchive;

// Osw.h enum; only the value used here (TERAMATI 0x19 at the
// call site, name cross-checked with L40 chunk).
enum OSEventType : int { OSET_NetworkChanged = 25 };

struct _JNIEnv {
    // JNINativeInterface table; slot offsets TERAMATI from
    // disassembly, cross-checked against NDK jni.h.
    const void* const* functions;

    template <typename Fn>
    Fn Slot(int offset) const {
        return reinterpret_cast<Fn>(
            const_cast<void*>(functions[offset / 8]));
    }

    // Variadic wrappers: in the original these are the jni.h
    // C++ members, reached through the PLT (TERAMATI
    // relocations _ZN7_JNIEnv14CallVoidMethod... etc.), so
    // they stay declared-not-defined here; the integrator/
    // test supplies them (on Android they come from jni.h).
    void CallVoidMethod(_jobject* obj, _jmethodID* methodID, ...);
    unsigned char CallBooleanMethod(_jobject* obj,
                                    _jmethodID* methodID, ...);
    int CallIntMethod(_jobject* obj, _jmethodID* methodID, ...);
    float CallFloatMethod(_jobject* obj, _jmethodID* methodID,
                          ...);
    _jobject* CallObjectMethod(_jobject* obj,
                               _jmethodID* methodID, ...);

    // Direct vtable calls (TERAMATI blr through these slots).
    _jclass* FindClass(const char* name) { // slot 0x30
        using Fn = _jclass* (*)(_JNIEnv*, const char*);
        return Slot<Fn>(0x30)(this,
                                                         name);
    }
    _jmethodID* GetMethodID(_jclass* clazz, const char* name,
                            const char* sig) { // slot 0x108
        using Fn = _jmethodID* (*)(_JNIEnv*, _jclass*,
                                   const char*, const char*);
        return Slot<Fn>(0x108)(
            this, clazz, name, sig);
    }
    void DeleteLocalRef(_jobject* obj) { // slot 0xb8
        using Fn = void (*)(_JNIEnv*, _jobject*);
        Slot<Fn>(0xb8)(this, obj);
    }
    _jstring* NewStringUTF(const char* str) { // slot 0x538
        using Fn = _jstring* (*)(_JNIEnv*, const char*);
        return Slot<Fn>(0x538)(this,
                                                          str);
    }
    const char* GetStringUTFChars(_jstring* str,
                                  unsigned char* isCopy) {
        // slot 0x548
        using Fn = const char* (*)(_JNIEnv*, _jstring*,
                                   unsigned char*);
        return Slot<Fn>(0x548)(
            this, str, isCopy);
    }
    void ReleaseStringUTFChars(_jstring* str,
                               const char* chars) { // 0x550
        using Fn = void (*)(_JNIEnv*, _jstring*, const char*);
        Slot<Fn>(0x550)(this, str,
                                                   chars);
    }
    _jbyteArray* NewByteArray(int length) { // slot 0x580
        using Fn = _jbyteArray* (*)(_JNIEnv*, int);
        return Slot<Fn>(0x580)(
            this, length);
    }
    void SetByteArrayRegion(_jbyteArray* array, int start,
                            int len,
                            const signed char* buf) { // 0x680
        using Fn = void (*)(_JNIEnv*, _jbyteArray*, int, int,
                            const signed char*);
        Slot<Fn>(0x680)(this, array,
                                                   start, len,
                                                   buf);
    }
};

// ---- externals defined in other TUs (TERAMATI) -------------
_JNIEnv* NVThreadGetCurrentJNIEnv();      // 0x31DF10
void OS_ApplicationEvent(OSEventType type, void* param);
                                          // 0x229980 PLT
extern _jobject* s_event_globalThiz;      // 0x8B60C0
extern int windowSize[2];                 // 0x85DC54
extern bool AND_AppInitialized;           // 0x8B4E81

// ---- globals (defined here or extern from L39/L40/L41;
// addresses TERAMATI) --------------------------------------
// jmethodID cache filled by AND_MovieInit, in lookup order.
extern _jmethodID* s_PlayMovie;             // 0x8BD578
extern _jmethodID* s_PlayMovieInFile;       // 0x8BD580
extern _jmethodID* s_PlayMovieInWindow;     // 0x8BD588
extern _jmethodID* s_StopMovie;             // 0x8BD590
extern _jmethodID* s_MovieIsSkippable;      // 0x8BD598
extern _jmethodID* s_IsMoviePlaying;        // 0x8BD5A0
extern _jmethodID* s_DeleteFile;            // 0x8BD5A8
extern _jmethodID* s_FileRename;            // 0x8BD5B0
extern _jmethodID* s_GetDeviceLocale;       // 0x8BD5B8
extern _jmethodID* s_GetDeviceType;         // 0x8BD5C0
extern _jmethodID* s_GetDeviceInfo;         // 0x8BD5C8
extern _jmethodID* s_GetAndroidBuildinfo;   // 0x8BD5D0
extern _jmethodID* s_GetDeviceID;           // 0x8BD5D8
extern _jmethodID* s_FileGetArchiveName;    // 0x8BD5E0
extern _jmethodID* s_IsAppInstalled;        // 0x8BD5E8
extern _jmethodID* s_OpenLink;              // 0x8BD5F0
extern _jmethodID* s_LoadAllGamesFromCloud; // 0x8BD5F8
extern _jmethodID* s_LoadGameFromCloud;     // 0x8BD600
extern _jmethodID* s_SaveGameToCloud;       // 0x8BD608
extern _jmethodID* s_IsCloudAvailable;      // 0x8BD610
extern _jmethodID* s_NewCloudSaveAvailable; // 0x8BD618
extern _jmethodID* s_MovieKeepAspectRatio;  // 0x8BD620
extern _jmethodID* s_MovieSetText;          // 0x8BD628
extern _jmethodID* s_MovieDisplayText;      // 0x8BD630
extern _jmethodID* s_MovieTextScale;        // 0x8BD638
extern _jmethodID* s_MovieClearText;        // 0x8BD640
extern _jmethodID* s_GetSpecialBuildType;   // 0x8BD648
extern _jmethodID* s_SendStatEvent;         // 0x8BD650
extern _jmethodID* s_SendStatEventParam;    // 0x8BD658
extern _jmethodID* s_SendTimedStatEventEnd; // 0x8BD660
extern _jmethodID* s_getTotalMemory;        // 0x8BD668
extern _jmethodID* s_getLowThreshhold;      // 0x8BD670
extern _jmethodID* s_getAvailableMemory;    // 0x8BD678
extern _jmethodID* s_getScreenWidthInches;  // 0x8BD680
extern _jmethodID* s_GetAppId;              // 0x8BD688
extern _jmethodID* s_ScreenSetWakeLock;     // 0x8BD690
extern _jmethodID* s_ServiceAppCommand;     // 0x8BD698
extern _jmethodID* s_ServiceAppCommandValue; // 0x8BD6A0
extern _jmethodID* s_ServiceAppCommandInt;  // 0x8BD6A8
extern _jmethodID* s_IsNetworkAvailable;    // 0x8BD6B0
extern _jmethodID* s_IsWifiAvailable;       // 0x8BD6B8
extern _jmethodID* s_IsTV;                  // 0x8BD6C0
extern _jmethodID* s_CreateTextBox;         // 0x8BD6C8
extern _jmethodID* s_ConvertToBitmap;       // 0x8BD6D0
extern _jmethodID* s_VibratePhone;          // 0x8BD6D8
extern _jmethodID* s_VibratePhoneEffect;    // 0x8BD6E0

extern char staticAppId[256];        // 0x8BD6E8
extern char staticBuildinfo[3][256]; // 0x8BD7E8, defined in L41
extern char staticDeviceID[256];     // 0x8BDAE8, defined in L41

// ---- the 50 functions of chunk L46 -------------------------
// Return/parameter types DWARF TERAMATI unless noted.
char* AND_FileGetArchiveName(OSFileArchive archive); // 0x31B6A0
int AND_FileDelete(const char* path);                // 0x31C600
int AND_FileRename(const char* from, const char* to,
                   int unused);                      // 0x31C9C4
int AND_DeviceLocale();                              // 0x31E080
int AND_DeviceType();                                // 0x31F944
bool OS_ServiceIsWifiAvailable();                    // 0x31FA1C
bool OS_ServiceIsNetworkAvailable();                 // 0x31FA50
void AND_ScreenSetWakeLock(bool lock);               // 0x31FD54
void AND_PlayMovie(const char* path, bool skippable,
                   bool flag, int a, int b,
                   float volume);                    // 0x3200A0
void AND_PlayMovie(const char* path, bool unused,
                   bool flag, float volume);         // 0x32018C
void AND_MoviePlayInWindow(const char* path, int x, int y,
                           int w, int h, bool skippable,
                           bool flag, int a, int b,
                           float volume);            // 0x320408
void AND_MovieIsSkippable(bool skippable);           // 0x320548
void AND_StopMovie();                                // 0x3205A8
int AND_IsMoviePlaying();                            // 0x32060C
void AND_MovieSetText(const char* text, bool a,
                      bool b);                       // 0x3206B4
void AND_MovieClearText(bool unused);                // 0x32075C
void AND_MovieDisplayText(bool unused);              // 0x3207AC
void AND_MovieTextScale(int scale);                  // 0x32080C
int AND_GetDeviceInfo(int what);                     // 0x3215BC
const char* AND_GetDeviceID();                       // 0x3216A4
const char* AND_GetAndroidBuildinfo(int what);       // 0x321754
const char* OS_SystemGetAppId();                     // 0x321824
const char* AND_GetAppId();                          // 0x3218D8
bool AND_DeviceIsTV();                               // 0x3219C0
bool AND_IsAppInstalled(const char* package);        // 0x32213C
void AND_OpenLink(const char* url);                  // 0x322224
void* AND_GetJNIFunc();                              // 0x332678
void* AND_GetJNI();                                  // 0x332684
void AND_MovieInit(_JNIEnv* env);                    // 0x332694
int AND_GetSpecialBuildType();                       // 0x332F5C
void OS_SendStatEvent(const char* name,
                      bool timed);                   // 0x332F84
void OS_SendTimedStatEventEnd(const char* name);     // 0x332FFC
void OS_SendStatEventValue(const char* name,
                           const char* key,
                           const char* value,
                           bool timed);              // 0x333064
void OS_SendStatEventFlush();                        // 0x33314C
bool OS_ServiceAppCommand(const char* cmd,
                          const char* arg);          // 0x333150
int OS_ServiceAppCommandValue(const char* cmd,
                              const char* arg);      // 0x333204
bool OS_ServiceAppCommandInt(const char* cmd,
                             int value);             // 0x3332B4
void OS_SystemMemoryStats(int* available, int* total,
                          int* lowThreshold);        // 0x33333C
float OS_ScreenGetInches();                          // 0x3333D8
void LoadAllGamesFromCloud();                        // 0x333400
char* LoadGameFromCloud(unsigned int slot,
                        int* size);                  // 0x333404
void SaveGameToCloud(unsigned int slot, const char* data,
                     unsigned int size);             // 0x33340C
bool IsCloudAvailable();                             // 0x333410
bool NewCloudSaveAvailable(int slot);                // 0x333418
void OS_MovieKeepAspectRatio(bool keep);             // 0x333420
void AND_CreateTextBox(int a, int b, int c, int d,
                       int e);                       // 0x333458
bool AND_CreateBitmap(char* data, int size);         // 0x3334C0
void AND_VibratePhone(int ms);                       // 0x333568
void AND_VibratePhoneEffect(int effect);             // 0x3335A0
// JNI entry; plain (unmangled) symbol in the binary, so
// extern "C" in the original (TERAMATI symtab).
extern "C" void
Java_com_wardrumstudios_utils_WarMedia_NativeNotifyNetworkChange(
    _JNIEnv* env, _jobject* thiz, int state);        // 0x3335D8
