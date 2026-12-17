// L46WarMedia.cpp — see header for TU shape and quirks.
// Parameter names are INFERENSI (DWARF carries no formal
// parameters for these DIEs); types, call order, argument
// marshaling and string literals are TERAMATI.

#include "L46WarMedia.h"

#include <cstdlib>
#include <cstring>

// ---- globals defined by this TU ----------------------------
_jmethodID* s_PlayMovie = nullptr;
_jmethodID* s_PlayMovieInFile = nullptr;
_jmethodID* s_PlayMovieInWindow = nullptr;
_jmethodID* s_StopMovie = nullptr;
_jmethodID* s_MovieIsSkippable = nullptr;
_jmethodID* s_IsMoviePlaying = nullptr;
_jmethodID* s_DeleteFile = nullptr;
_jmethodID* s_FileRename = nullptr;
_jmethodID* s_GetDeviceLocale = nullptr;
_jmethodID* s_GetDeviceType = nullptr;
_jmethodID* s_GetDeviceInfo = nullptr;
_jmethodID* s_GetAndroidBuildinfo = nullptr;
_jmethodID* s_GetDeviceID = nullptr;
_jmethodID* s_FileGetArchiveName = nullptr;
_jmethodID* s_IsAppInstalled = nullptr;
_jmethodID* s_OpenLink = nullptr;
_jmethodID* s_LoadAllGamesFromCloud = nullptr;
_jmethodID* s_LoadGameFromCloud = nullptr;
_jmethodID* s_SaveGameToCloud = nullptr;
_jmethodID* s_IsCloudAvailable = nullptr;
_jmethodID* s_NewCloudSaveAvailable = nullptr;
_jmethodID* s_MovieKeepAspectRatio = nullptr;
_jmethodID* s_MovieSetText = nullptr;
_jmethodID* s_MovieDisplayText = nullptr;
_jmethodID* s_MovieTextScale = nullptr;
_jmethodID* s_MovieClearText = nullptr;
_jmethodID* s_GetSpecialBuildType = nullptr;
_jmethodID* s_SendStatEvent = nullptr;
_jmethodID* s_SendStatEventParam = nullptr;
_jmethodID* s_SendTimedStatEventEnd = nullptr;
_jmethodID* s_getTotalMemory = nullptr;
_jmethodID* s_getLowThreshhold = nullptr;
_jmethodID* s_getAvailableMemory = nullptr;
_jmethodID* s_getScreenWidthInches = nullptr;
_jmethodID* s_GetAppId = nullptr;
_jmethodID* s_ScreenSetWakeLock = nullptr;
_jmethodID* s_ServiceAppCommand = nullptr;
_jmethodID* s_ServiceAppCommandValue = nullptr;
_jmethodID* s_ServiceAppCommandInt = nullptr;
_jmethodID* s_IsNetworkAvailable = nullptr;
_jmethodID* s_IsWifiAvailable = nullptr;
_jmethodID* s_IsTV = nullptr;
_jmethodID* s_CreateTextBox = nullptr;
_jmethodID* s_ConvertToBitmap = nullptr;
_jmethodID* s_VibratePhone = nullptr;
_jmethodID* s_VibratePhoneEffect = nullptr;

char staticAppId[256] = {};
char staticBuildinfo[3][256] = {};
char staticDeviceID[256] = {};

// 0x31B6A0 _Z22AND_FileGetArchiveName13OSFileArchive
// Returns a malloc'd copy of the Java path starting at the
// first "/Android" (else "/android", else the whole string);
// nullptr when Java returns null. Caller frees (INFERENSI).
char* AND_FileGetArchiveName(OSFileArchive archive) {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    _jobject* name = env->CallObjectMethod(
        s_event_globalThiz, s_FileGetArchiveName,
        static_cast<int>(archive));
    if (!name)
        return nullptr;
    const char* chars = env->GetStringUTFChars(
        static_cast<_jstring*>(name), nullptr);
    const char* src = std::strstr(chars, "/Android");
    if (!src)
        src = std::strstr(chars, "/android");
    if (!src)
        src = chars;
    std::size_t len = std::strlen(src);
    // Original truncates len+1 through a 32-bit int before
    // malloc (orr/add/asr sequence, TERAMATI).
    char* buf = static_cast<char*>(
        std::malloc(static_cast<int>(len + 1)));
    std::strncpy(buf, src, static_cast<int>(len));
    env->ReleaseStringUTFChars(static_cast<_jstring*>(name),
                               chars);
    env->DeleteLocalRef(name);
    buf[len] = '\0';
    return buf;
}

// 0x31C600 _Z14AND_FileDeletePKc
int AND_FileDelete(const char* path) {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    _jstring* jpath = env->NewStringUTF(path);
    unsigned char result = env->CallBooleanMethod(
        s_event_globalThiz, s_DeleteFile, jpath);
    env->DeleteLocalRef(jpath);
    return result != 0;
}

// 0x31C9C4 _Z14AND_FileRenamePKcS0_i
// Quirk: the int parameter is never forwarded; Java
// FileRename(String,String,I)Z reads a garbage third arg.
int AND_FileRename(const char* from, const char* to,
                   int /*unused*/) {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    _jstring* jfrom = env->NewStringUTF(from);
    _jstring* jto = env->NewStringUTF(to);
    unsigned char result = env->CallBooleanMethod(
        s_event_globalThiz, s_FileRename, jfrom, jto);
    env->DeleteLocalRef(jfrom);
    env->DeleteLocalRef(jto);
    return result != 0;
}

// 0x31E080 _Z16AND_DeviceLocalev
int AND_DeviceLocale() {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    return env->CallIntMethod(s_event_globalThiz,
                              s_GetDeviceLocale);
}

// 0x31F944 _Z14AND_DeviceTypev
int AND_DeviceType() {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    return env->CallIntMethod(s_event_globalThiz,
                              s_GetDeviceType);
}

// 0x31FA1C _Z25OS_ServiceIsWifiAvailablev
bool OS_ServiceIsWifiAvailable() {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    return env->CallBooleanMethod(s_event_globalThiz,
                                  s_IsWifiAvailable) != 0;
}

// 0x31FA50 _Z28OS_ServiceIsNetworkAvailablev
bool OS_ServiceIsNetworkAvailable() {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    return env->CallBooleanMethod(s_event_globalThiz,
                                  s_IsNetworkAvailable) != 0;
}

// 0x31FD54 _Z21AND_ScreenSetWakeLockb
void AND_ScreenSetWakeLock(bool lock) {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    env->CallVoidMethod(s_event_globalThiz, s_ScreenSetWakeLock,
                        static_cast<int>(lock));
}

// 0x3200A0 _Z13AND_PlayMoviePKcbbiif
// Java: PlayMovieInWindow(String,IIIIFIIIZ)V with
// (path, 0, 0, windowSize[0], windowSize[1], volume,
//  a, b, flag-as-int, false), then MovieSetSkippable.
void AND_PlayMovie(const char* path, bool skippable, bool flag,
                   int a, int b, float volume) {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    _jstring* jpath = env->NewStringUTF(path);
    env->CallVoidMethod(s_event_globalThiz, s_PlayMovieInWindow,
                        jpath, 0, 0, windowSize[0], windowSize[1],
                        static_cast<double>(volume), a, b,
                        static_cast<int>(flag), 0);
    env->CallVoidMethod(s_event_globalThiz, s_MovieIsSkippable,
                        static_cast<int>(skippable));
    env->DeleteLocalRef(jpath);
}

// 0x32018C _Z13AND_PlayMoviePKcbbf
// Quirk: first bool ignored (no MovieSetSkippable call).
void AND_PlayMovie(const char* path, bool /*unused*/, bool flag,
                   float volume) {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    _jstring* jpath = env->NewStringUTF(path);
    env->CallVoidMethod(s_event_globalThiz, s_PlayMovieInWindow,
                        jpath, 0, 0, windowSize[0], windowSize[1],
                        static_cast<double>(volume), 0, 0,
                        static_cast<int>(flag), 0);
    env->DeleteLocalRef(jpath);
}

// 0x320408 _Z21AND_MoviePlayInWindowPKciiiibbiif
// Same Java method; trailing Z is true here.
void AND_MoviePlayInWindow(const char* path, int x, int y, int w,
                           int h, bool skippable, bool flag,
                           int a, int b, float volume) {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    _jstring* jpath = env->NewStringUTF(path);
    env->CallVoidMethod(s_event_globalThiz, s_PlayMovieInWindow,
                        jpath, x, y, w, h,
                        static_cast<double>(volume), a, b,
                        static_cast<int>(flag), 1);
    env->CallVoidMethod(s_event_globalThiz, s_MovieIsSkippable,
                        static_cast<int>(skippable));
    env->DeleteLocalRef(jpath);
}

// 0x320548 _Z20AND_MovieIsSkippableb
void AND_MovieIsSkippable(bool skippable) {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    env->CallVoidMethod(s_event_globalThiz, s_MovieIsSkippable,
                        static_cast<int>(skippable));
}

// 0x3205A8 _Z13AND_StopMoviev
void AND_StopMovie() {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    env->CallVoidMethod(s_event_globalThiz, s_StopMovie);
}

// 0x32060C _Z18AND_IsMoviePlayingv
int AND_IsMoviePlaying() {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    return env->CallIntMethod(s_event_globalThiz,
                              s_IsMoviePlaying);
}

// 0x3206B4 _Z16AND_MovieSetTextPKcbb
void AND_MovieSetText(const char* text, bool a, bool b) {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    _jstring* jtext = env->NewStringUTF(text);
    env->CallVoidMethod(s_event_globalThiz, s_MovieSetText,
                        jtext, static_cast<int>(a),
                        static_cast<int>(b));
    env->DeleteLocalRef(jtext);
}

// 0x32075C _Z18AND_MovieClearTextb
// Quirk: bool ignored, no argument passed to (Z)V.
void AND_MovieClearText(bool /*unused*/) {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    env->CallVoidMethod(s_event_globalThiz, s_MovieClearText);
}

// 0x3207AC _Z20AND_MovieDisplayTextb
// Quirk: bool ignored, no argument passed to (Z)V.
void AND_MovieDisplayText(bool /*unused*/) {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    env->CallVoidMethod(s_event_globalThiz, s_MovieDisplayText);
}

// 0x32080C _Z18AND_MovieTextScalei
void AND_MovieTextScale(int scale) {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    env->CallVoidMethod(s_event_globalThiz, s_MovieTextScale,
                        scale);
}

// 0x3215BC _Z17AND_GetDeviceInfoi
int AND_GetDeviceInfo(int what) {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    return env->CallIntMethod(s_event_globalThiz, s_GetDeviceInfo,
                              what);
}

// 0x3216A4 _Z15AND_GetDeviceIDv
// Quirk: strncpy 0x80 into staticDeviceID[256], no forced
// NUL, no null check on the jstring.
const char* AND_GetDeviceID() {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    _jobject* id = env->CallObjectMethod(s_event_globalThiz,
                                         s_GetDeviceID);
    unsigned char isCopy; // uninitialized in the original too
    const char* chars = env->GetStringUTFChars(
        static_cast<_jstring*>(id), &isCopy);
    std::strncpy(staticDeviceID, chars, 0x80);
    env->ReleaseStringUTFChars(static_cast<_jstring*>(id),
                               chars);
    env->DeleteLocalRef(id);
    return staticDeviceID;
}

// 0x321754 _Z23AND_GetAndroidBuildinfoi
// Unsigned range check: what > 2 (incl. negative) returns
// the literal "UNKNOWN" without touching Java.
const char* AND_GetAndroidBuildinfo(int what) {
    if (static_cast<unsigned int>(what) > 2)
        return "UNKNOWN";
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    _jobject* info = env->CallObjectMethod(
        s_event_globalThiz, s_GetAndroidBuildinfo, what);
    unsigned char isCopy;
    const char* chars = env->GetStringUTFChars(
        static_cast<_jstring*>(info), &isCopy);
    std::strcpy(staticBuildinfo[what], chars);
    env->ReleaseStringUTFChars(static_cast<_jstring*>(info),
                               chars);
    env->DeleteLocalRef(info);
    return staticBuildinfo[what];
}

// 0x321824 _Z17OS_SystemGetAppIdv
// Cached in staticAppId; body identical to AND_GetAppId.
const char* OS_SystemGetAppId() {
    if (!staticAppId[0]) {
        _JNIEnv* env = NVThreadGetCurrentJNIEnv();
        _jobject* id = env->CallObjectMethod(s_event_globalThiz,
                                             s_GetAppId);
        unsigned char isCopy;
        const char* chars = env->GetStringUTFChars(
            static_cast<_jstring*>(id), &isCopy);
        std::strcpy(staticAppId, chars);
        env->ReleaseStringUTFChars(static_cast<_jstring*>(id),
                                   chars);
        env->DeleteLocalRef(id);
    }
    return staticAppId;
}

// 0x3218D8 _Z12AND_GetAppIdv
const char* AND_GetAppId() {
    if (!staticAppId[0]) {
        _JNIEnv* env = NVThreadGetCurrentJNIEnv();
        _jobject* id = env->CallObjectMethod(s_event_globalThiz,
                                             s_GetAppId);
        unsigned char isCopy;
        const char* chars = env->GetStringUTFChars(
            static_cast<_jstring*>(id), &isCopy);
        std::strcpy(staticAppId, chars);
        env->ReleaseStringUTFChars(static_cast<_jstring*>(id),
                                   chars);
        env->DeleteLocalRef(id);
    }
    return staticAppId;
}

// 0x3219C0 _Z14AND_DeviceIsTVv
bool AND_DeviceIsTV() {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    return env->CallBooleanMethod(s_event_globalThiz, s_IsTV) !=
           0;
}

// 0x32213C _Z18AND_IsAppInstalledPKc
bool AND_IsAppInstalled(const char* package) {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    _jstring* jpackage = env->NewStringUTF(package);
    unsigned char result = env->CallBooleanMethod(
        s_event_globalThiz, s_IsAppInstalled, jpackage);
    env->DeleteLocalRef(jpackage);
    return result != 0;
}

// 0x322224 _Z12AND_OpenLinkPKc
void AND_OpenLink(const char* url) {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    _jstring* jurl = env->NewStringUTF(url);
    env->CallVoidMethod(s_event_globalThiz, s_OpenLink, jurl);
    env->DeleteLocalRef(jurl);
}

// 0x332678 _Z14AND_GetJNIFuncv
// Returns the address of NVThreadGetCurrentJNIEnv itself.
void* AND_GetJNIFunc() {
    return reinterpret_cast<void*>(&NVThreadGetCurrentJNIEnv);
}

// 0x332684 _Z10AND_GetJNIv
void* AND_GetJNI() {
    return static_cast<void*>(NVThreadGetCurrentJNIEnv());
}

// 0x332694 _Z13AND_MovieInitP7_JNIEnv
// FindClass + 46 GetMethodID lookups in this exact order;
// the jclass local ref is neither stored nor deleted.
void AND_MovieInit(_JNIEnv* env) {
    _jclass* clazz =
        env->FindClass("com/wardrumstudios/utils/WarMedia");
    s_PlayMovie = env->GetMethodID(
        clazz, "PlayMovie", "(Ljava/lang/String;F)V");
    s_PlayMovieInFile = env->GetMethodID(
        clazz, "PlayMovieInFile", "(Ljava/lang/String;FII)V");
    s_PlayMovieInWindow = env->GetMethodID(
        clazz, "PlayMovieInWindow",
        "(Ljava/lang/String;IIIIFIIIZ)V");
    s_StopMovie = env->GetMethodID(clazz, "StopMovie", "()V");
    s_MovieIsSkippable =
        env->GetMethodID(clazz, "MovieSetSkippable", "(Z)V");
    s_IsMoviePlaying =
        env->GetMethodID(clazz, "IsMoviePlaying", "()I");
    s_DeleteFile = env->GetMethodID(clazz, "DeleteFile",
                                    "(Ljava/lang/String;)Z");
    s_FileRename = env->GetMethodID(
        clazz, "FileRename",
        "(Ljava/lang/String;Ljava/lang/String;I)Z");
    s_GetDeviceLocale =
        env->GetMethodID(clazz, "GetDeviceLocale", "()I");
    s_GetDeviceType =
        env->GetMethodID(clazz, "GetDeviceType", "()I");
    s_GetDeviceInfo =
        env->GetMethodID(clazz, "GetDeviceInfo", "(I)I");
    s_GetAndroidBuildinfo = env->GetMethodID(
        clazz, "GetAndroidBuildinfo", "(I)Ljava/lang/String;");
    s_GetDeviceID = env->GetMethodID(clazz, "OBFU_GetDeviceID",
                                     "()Ljava/lang/String;");
    s_FileGetArchiveName = env->GetMethodID(
        clazz, "FileGetArchiveName", "(I)Ljava/lang/String;");
    s_IsAppInstalled = env->GetMethodID(
        clazz, "IsAppInstalled", "(Ljava/lang/String;)Z");
    s_OpenLink = env->GetMethodID(clazz, "OpenLink",
                                  "(Ljava/lang/String;)V");
    s_LoadAllGamesFromCloud =
        env->GetMethodID(clazz, "LoadAllGamesFromCloud", "()V");
    s_LoadGameFromCloud = env->GetMethodID(
        clazz, "LoadGameFromCloud", "(I[B)Ljava/lang/String;");
    s_SaveGameToCloud =
        env->GetMethodID(clazz, "SaveGameToCloud", "(I[BI)V");
    s_IsCloudAvailable =
        env->GetMethodID(clazz, "IsCloudAvailable", "()Z");
    s_NewCloudSaveAvailable =
        env->GetMethodID(clazz, "NewCloudSaveAvailable", "(I)Z");
    s_MovieKeepAspectRatio =
        env->GetMethodID(clazz, "MovieKeepAspectRatio", "(Z)V");
    s_MovieSetText = env->GetMethodID(
        clazz, "MovieSetText", "(Ljava/lang/String;ZZ)V");
    s_MovieDisplayText =
        env->GetMethodID(clazz, "MovieDisplayText", "(Z)V");
    s_MovieClearText =
        env->GetMethodID(clazz, "MovieClearText", "(Z)V");
    s_MovieTextScale =
        env->GetMethodID(clazz, "MovieSetTextScale", "(I)V");
    s_GetSpecialBuildType =
        env->GetMethodID(clazz, "GetSpecialBuildType", "()I");
    s_SendStatEvent = env->GetMethodID(
        clazz, "SendStatEvent", "(Ljava/lang/String;Z)V");
    s_SendStatEventParam = env->GetMethodID(
        clazz, "SendStatEvent",
        "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/"
        "String;Z)V");
    s_SendTimedStatEventEnd = env->GetMethodID(
        clazz, "SendTimedStatEventEnd", "(Ljava/lang/String;)V");
    s_getTotalMemory =
        env->GetMethodID(clazz, "GetTotalMemory", "()I");
    s_getLowThreshhold =
        env->GetMethodID(clazz, "GetLowThreshhold", "()I");
    s_getAvailableMemory =
        env->GetMethodID(clazz, "GetAvailableMemory", "()I");
    s_getScreenWidthInches =
        env->GetMethodID(clazz, "GetScreenWidthInches", "()F");
    s_GetAppId = env->GetMethodID(clazz, "GetAppId",
                                  "()Ljava/lang/String;");
    s_ScreenSetWakeLock =
        env->GetMethodID(clazz, "ScreenSetWakeLock", "(Z)V");
    s_ServiceAppCommand = env->GetMethodID(
        clazz, "ServiceAppCommand",
        "(Ljava/lang/String;Ljava/lang/String;)Z");
    s_ServiceAppCommandValue = env->GetMethodID(
        clazz, "ServiceAppCommandValue",
        "(Ljava/lang/String;Ljava/lang/String;)I");
    s_ServiceAppCommandInt = env->GetMethodID(
        clazz, "ServiceAppCommandInt", "(Ljava/lang/String;I)Z");
    s_IsNetworkAvailable =
        env->GetMethodID(clazz, "isNetworkAvailable", "()Z");
    s_IsWifiAvailable =
        env->GetMethodID(clazz, "isWiFiAvailable", "()Z");
    s_IsTV = env->GetMethodID(clazz, "isTV", "()Z");
    s_CreateTextBox =
        env->GetMethodID(clazz, "CreateTextBox", "(IIIII)V");
    s_ConvertToBitmap =
        env->GetMethodID(clazz, "ConvertToBitmap", "([BI)Z");
    s_VibratePhone =
        env->GetMethodID(clazz, "VibratePhone", "(I)V");
    s_VibratePhoneEffect =
        env->GetMethodID(clazz, "VibratePhoneEffect", "(I)V");
}

// 0x332F5C _Z23AND_GetSpecialBuildTypev
int AND_GetSpecialBuildType() {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    return env->CallIntMethod(s_event_globalThiz,
                              s_GetSpecialBuildType);
}

// 0x332F84 _Z16OS_SendStatEventPKcb
void OS_SendStatEvent(const char* name, bool timed) {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    _jstring* jname = env->NewStringUTF(name);
    env->CallVoidMethod(s_event_globalThiz, s_SendStatEvent,
                        jname, static_cast<int>(timed));
    env->DeleteLocalRef(jname);
}

// 0x332FFC _Z24OS_SendTimedStatEventEndPKc
void OS_SendTimedStatEventEnd(const char* name) {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    _jstring* jname = env->NewStringUTF(name);
    env->CallVoidMethod(s_event_globalThiz,
                        s_SendTimedStatEventEnd, jname);
    env->DeleteLocalRef(jname);
}

// 0x333064 _Z21OS_SendStatEventValuePKcS0_S0_b
// Local refs deleted in reverse creation order.
void OS_SendStatEventValue(const char* name, const char* key,
                           const char* value, bool timed) {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    _jstring* jname = env->NewStringUTF(name);
    _jstring* jkey = env->NewStringUTF(key);
    _jstring* jvalue = env->NewStringUTF(value);
    env->CallVoidMethod(s_event_globalThiz, s_SendStatEventParam,
                        jname, jkey, jvalue,
                        static_cast<int>(timed));
    env->DeleteLocalRef(jvalue);
    env->DeleteLocalRef(jkey);
    env->DeleteLocalRef(jname);
}

// 0x33314C _Z21OS_SendStatEventFlushv (bare ret)
void OS_SendStatEventFlush() {}

// 0x333150 _Z20OS_ServiceAppCommandPKcS0_
bool OS_ServiceAppCommand(const char* cmd, const char* arg) {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    _jstring* jcmd = env->NewStringUTF(cmd);
    _jstring* jarg = env->NewStringUTF(arg);
    unsigned char result = env->CallBooleanMethod(
        s_event_globalThiz, s_ServiceAppCommand, jcmd, jarg);
    env->DeleteLocalRef(jcmd);
    env->DeleteLocalRef(jarg);
    return result != 0;
}

// 0x333204 _Z25OS_ServiceAppCommandValuePKcS0_
int OS_ServiceAppCommandValue(const char* cmd, const char* arg) {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    _jstring* jcmd = env->NewStringUTF(cmd);
    _jstring* jarg = env->NewStringUTF(arg);
    int result = env->CallIntMethod(s_event_globalThiz,
                                    s_ServiceAppCommandValue,
                                    jcmd, jarg);
    env->DeleteLocalRef(jcmd);
    env->DeleteLocalRef(jarg);
    return result;
}

// 0x3332B4 _Z23OS_ServiceAppCommandIntPKci
bool OS_ServiceAppCommandInt(const char* cmd, int value) {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    _jstring* jcmd = env->NewStringUTF(cmd);
    unsigned char result = env->CallBooleanMethod(
        s_event_globalThiz, s_ServiceAppCommandInt, jcmd, value);
    env->DeleteLocalRef(jcmd);
    return result != 0;
}

// 0x33333C _Z20OS_SystemMemoryStatsPiS_S_
// Asymmetry (TERAMATI): GetAvailableMemory is called even
// when its out-pointer is null; the other two are skipped
// entirely when null.
void OS_SystemMemoryStats(int* available, int* total,
                          int* lowThreshold) {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    int value = env->CallIntMethod(s_event_globalThiz,
                                   s_getAvailableMemory);
    if (available)
        *available = value;
    if (total)
        *total = env->CallIntMethod(s_event_globalThiz,
                                    s_getTotalMemory);
    if (lowThreshold)
        *lowThreshold = env->CallIntMethod(s_event_globalThiz,
                                           s_getLowThreshhold);
}

// 0x3333D8 _Z18OS_ScreenGetInchesv
float OS_ScreenGetInches() {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    return env->CallFloatMethod(s_event_globalThiz,
                                s_getScreenWidthInches);
}

// 0x333400 _Z21LoadAllGamesFromCloudv
// Quirk: bare tail-call to NVThreadGetCurrentJNIEnv; the
// Java method is never invoked.
void LoadAllGamesFromCloud() { NVThreadGetCurrentJNIEnv(); }

// 0x333404 _Z17LoadGameFromCloudjPi (stub: always nullptr)
char* LoadGameFromCloud(unsigned int /*slot*/, int* /*size*/) {
    return nullptr;
}

// 0x33340C _Z15SaveGameToCloudjPKcj (bare ret)
void SaveGameToCloud(unsigned int /*slot*/,
                     const char* /*data*/,
                     unsigned int /*size*/) {}

// 0x333410 _Z16IsCloudAvailablev (stub: always false)
bool IsCloudAvailable() { return false; }

// 0x333418 _Z21NewCloudSaveAvailablei (stub: always false)
bool NewCloudSaveAvailable(int /*slot*/) { return false; }

// 0x333420 _Z23OS_MovieKeepAspectRatiob
void OS_MovieKeepAspectRatio(bool keep) {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    env->CallVoidMethod(s_event_globalThiz,
                        s_MovieKeepAspectRatio,
                        static_cast<int>(keep));
}

// 0x333458 _Z17AND_CreateTextBoxiiiii
void AND_CreateTextBox(int a, int b, int c, int d, int e) {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    env->CallVoidMethod(s_event_globalThiz, s_CreateTextBox, a,
                        b, c, d, e);
}

// 0x3334C0 _Z16AND_CreateBitmapPci
bool AND_CreateBitmap(char* data, int size) {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    _jbyteArray* array = env->NewByteArray(size);
    env->SetByteArrayRegion(
        array, 0, size,
        reinterpret_cast<const signed char*>(data));
    unsigned char result = env->CallBooleanMethod(
        s_event_globalThiz, s_ConvertToBitmap, array, size);
    env->DeleteLocalRef(array);
    return result != 0;
}

// 0x333568 _Z16AND_VibratePhonei
// BUG preserved (TERAMATI): dispatches through
// s_ConvertToBitmap (Java ConvertToBitmap([BI)Z), not
// s_VibratePhone, passing the duration as the only arg.
void AND_VibratePhone(int ms) {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    env->CallVoidMethod(s_event_globalThiz, s_ConvertToBitmap,
                        ms);
}

// 0x3335A0 _Z22AND_VibratePhoneEffecti
void AND_VibratePhoneEffect(int effect) {
    _JNIEnv* env = NVThreadGetCurrentJNIEnv();
    env->CallVoidMethod(s_event_globalThiz, s_VibratePhoneEffect,
                        effect);
}

// 0x3335D8 Java_com_wardrumstudios_utils_WarMedia_
// NativeNotifyNetworkChange
// env/thiz unused; the int is copied to a stack slot whose
// address is the event parameter.
extern "C" void
Java_com_wardrumstudios_utils_WarMedia_NativeNotifyNetworkChange(
    _JNIEnv* /*env*/, _jobject* /*thiz*/, int state) {
    if (AND_AppInitialized) {
        int value = state;
        OS_ApplicationEvent(OSET_NetworkChanged, &value);
    }
}
