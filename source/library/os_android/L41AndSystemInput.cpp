// L41_os_android implementasi. Lihat header untuk label & shortcut host.
// Semua konstanta/urutan panggilan/quirk di bawah TERAMATI dari disassembly
// kecuali ditandai INFERENSI/BELUM TERBUKTI. Shortcut host: hook kosong =
// no-op/0 (aslinya deref null akan crash) agar tes host aman.
#include "L41AndSystemInput.h"
#include <cstring>
#include <strings.h>

int lastGamepadType[4] = {-1, 0, 0, 0};
int lastGamepadMask[4] = {};
int NVtoKK[255] = {};
unsigned char KKDown[100] = {};
unsigned char KKtoChar[100] = {};
unsigned char KKtoShiftedChar[100] = {};
int currentLoops = 0;
int deviceChip = 19;
int deviceForm = 1;
int definedDevice = 27;
char staticBuildinfo[3][256] = {};
char staticDeviceID[256] = {};
// items/numItems/priceBuffer/lastGamepadAxis/windowSize/
// accelerometerValues/billingMutex: extern only (header).
// Sole definitions in L40AndMainService.cpp (batch33 dedupe;
// sizes/inits were identical, L40 won the archive order).
// Batch66: storage tunggal orig _ZL18s_event_globalThiz
// 0x8b60c0 milik TU nv_event (rev L28 anon-namespace);
// salinan L41 lama selalu null sehingga AND_SystemInitialize
// CallIntMethod obj=NULL vs orig obj ter-seed (batch65
// case_batch5_and @43, 2 failures). Alias ke storage L28,
// pola s_vm batch27. Salinan L39/L42 masih terpisah
// (follow-up, bukan jalur case ini).
extern _jobject* L41_s_event_globalThiz
    asm("_ZN12_GLOBAL__N_118s_event_globalThizE");
int L41_KeyboardWasVisible = 0;
unsigned char L41_appDenied = 0; // _ZL9appDenied (definisi kuat;
// L40 weak def simbol sama, dibaca OS_Billing* di sana)
_jobject* WarKeyboard_class = nullptr;
jmethodID s_getGamepadType = nullptr, s_getGamepadButtons = nullptr,
    s_getGamepadAxis = nullptr, s_getGamepadTrack = nullptr,
    s_ShowKeyboard = nullptr, s_IsKeyboardShown = nullptr,
    s_PlayMovieInWindow = nullptr, s_MovieIsSkippable = nullptr,
    s_StopMovie = nullptr, s_IsMoviePlaying = nullptr,
    s_MovieSetText = nullptr, s_MovieClearText = nullptr,
    s_MovieDisplayText = nullptr, s_MovieTextScale = nullptr,
    s_GetAndroidBuildinfo = nullptr,
    s_GetDeviceInfo = nullptr, s_GetDeviceID = nullptr, s_IsTV = nullptr;

L41HostHooks& L41Host() { static L41HostHooks h; return h; }

// Callee direct-bl asli (terklaim): NVThreadGetCurrentJNIEnv +
// nvGetSystemCapabilities(_NvSysCaps 0x32c, bool).
_JNIEnv* NVThreadGetCurrentJNIEnv();
struct _NvSysCaps { unsigned char bytes[0x32c]; };
void nvGetSystemCapabilities(_NvSysCaps* caps, bool queryGL);
// Batch49: callee event asli (global, mangling
// _Z14LIB_InputEvent11OSEventTypePv /
// _Z19OS_ApplicationEvent11OSEventTypePv).
enum OSEventType : int;
void LIB_InputEvent(OSEventType type, void* param);
void OS_ApplicationEvent(OSEventType type, void* param);

namespace {
_JNIEnv* Env() {
    // Hook host hanya untuk tes host; tanpa hook jalur asli
    // direct NVThreadGetCurrentJNIEnv (disasm ab39a4ce).
    return L41Host().currentEnv ? L41Host().currentEnv()
                                : NVThreadGetCurrentJNIEnv();
}
// Batch49: tanpa hook host, teruskan ke callee asli
// direct-bl (LIB_InputEvent 0x31CF84 / OS_ApplicationEvent
// 0x70AFEC). Shortcut lama menelan event di device:
// ProcessEvents orig AND_KeyboardEvent->LIB_InputEvent->
// pendingChanges.Add malloc(128), rev tidak ada apa-apa
// (batch48 case_batch3_nvos f15, log pertama beda).
void LibEvent(int t, void* p) {
    if (L41Host().libInputEvent) L41Host().libInputEvent(t, p);
    else LIB_InputEvent(static_cast<OSEventType>(t), p);
}
void AppEvent(int t, void* p) {
    if (L41Host().osApplicationEvent) L41Host().osApplicationEvent(t, p);
    else OS_ApplicationEvent(static_cast<OSEventType>(t), p);
}
int CallInt(jmethodID m, L41CallArgs a = {}) {
    return L41Host().callInt ? L41Host().callInt(Env(), L41_s_event_globalThiz, m, a) : 0;
}
float CallFloat(jmethodID m, L41CallArgs a = {}) {
    return L41Host().callFloat ? L41Host().callFloat(Env(), L41_s_event_globalThiz, m, a) : 0.0f;
}
unsigned char CallBool(jmethodID m, L41CallArgs a = {}) {
    return L41Host().callBoolean ? L41Host().callBoolean(Env(), L41_s_event_globalThiz, m, a) : 0;
}
void* CallObj(jmethodID m, L41CallArgs a = {}) {
    return L41Host().callObject ? L41Host().callObject(Env(), L41_s_event_globalThiz, m, a) : nullptr;
}
void CallVoid(jmethodID m, L41CallArgs a = {}) {
    if (L41Host().callVoid) L41Host().callVoid(Env(), L41_s_event_globalThiz, m, a);
}
extern "C" __attribute__((weak)) int __android_log_print(
    int prio, const char* tag, const char* fmt, ...);
void Log(int prio, const char* tag, const char* fmt, const char* arg = nullptr) {
    // Batch50: tanpa hook host jangan telan log (pola sama
    // LibEvent/AppEvent batch49). Orig WarBillingInit log
    // "JNI Init (Billing)" sebelum FindClass WarBilling;
    // rev batch49 langsung FindClass (case_batch4_nv f7,
    // log beda @171) karena hook kosong. Weak agar tes host
    // tanpa liblog tetap link (hook diisi di sana).
    if (L41Host().logPrint) L41Host().logPrint(prio, tag, fmt, arg);
    else if (&__android_log_print)
        __android_log_print(prio, tag, fmt, arg);
}
// Akses slot JNI asli; slot kosong = shortcut host no-op/0.
template <typename F> F JniFn(_JNIEnv* env, int slot) {
    if (!env || !env->functions) return nullptr;
    return reinterpret_cast<F>(env->functions->slots[slot]);
}
_jobject* FindClass(_JNIEnv* env, const char* name) {
    using F = _jobject* (*)(_JNIEnv*, const char*);
    F f = JniFn<F>(env, kJniFindClass);
    return f ? f(env, name) : nullptr;
}
jmethodID GetMethodID(_JNIEnv* env, _jobject* cls, const char* n, const char* s) {
    using F = jmethodID (*)(_JNIEnv*, _jobject*, const char*, const char*);
    F f = JniFn<F>(env, kJniGetMethodID);
    return f ? f(env, cls, n, s) : nullptr;
}
void RegisterNatives(_JNIEnv* env, _jobject* cls, const L41JNINativeMethod* m, int n) {
    using F = int (*)(_JNIEnv*, _jobject*, const L41JNINativeMethod*, int);
    if (F f = JniFn<F>(env, kJniRegisterNatives)) f(env, cls, m, n);
}
_jstring* NewStringUTF(_JNIEnv* env, const char* s) {
    using F = _jstring* (*)(_JNIEnv*, const char*);
    F f = JniFn<F>(env, kJniNewStringUTF);
    return f ? f(env, s) : nullptr;
}
const char* GetStringUTFChars(_JNIEnv* env, _jstring* s, unsigned char* isCopy) {
    using F = const char* (*)(_JNIEnv*, _jstring*, unsigned char*);
    F f = JniFn<F>(env, kJniGetStringUTFChars);
    return f ? f(env, s, isCopy) : nullptr;
}
void ReleaseStringUTFChars(_JNIEnv* env, _jstring* s, const char* c) {
    using F = void (*)(_JNIEnv*, _jstring*, const char*);
    if (F f = JniFn<F>(env, kJniReleaseStringUTFChars)) f(env, s, c);
}
void DeleteLocalRef(_JNIEnv* env, void* o) {
    using F = void (*)(_JNIEnv*, void*);
    if (F f = JniFn<F>(env, kJniDeleteLocalRef)) f(env, o);
}
unsigned char ExceptionCheck(_JNIEnv* env) {
    using F = unsigned char (*)(_JNIEnv*);
    F f = JniFn<F>(env, kJniExceptionCheck);
    return f ? f(env) : 0;
}
void ExceptionClear(_JNIEnv* env) {
    using F = void (*)(_JNIEnv*);
    if (F f = JniFn<F>(env, kJniExceptionClear)) f(env);
}
// Billing mutex: aslinya pthread_mutex_lock/unlock(billingMutex);
// shortcut host: billingMutex dipakai sebagai std::mutex* bila di-set tes
// lewat hook? Tidak — cukup penanda; penguncian nyata tidak teramati
// efeknya di host. BELUM TERBUKTI tidak ada efek samping lain.
void BillingLock() {}
void BillingUnlock() {}
} // namespace

// --- Gamepad ---
void AND_GamepadInitialize() { // memset(lastGamepadAxis,0,0x60)
    std::memset(lastGamepadAxis, 0, sizeof(lastGamepadAxis));
}
void AND_GamepadUpdate() {
    for (int i = 0; i < 4; ++i) {
        L41CallArgs a{}; a.i[0] = i;
        int type = CallInt(s_getGamepadType, a);
        if (type != lastGamepadType[i]) {
            // Event {0, type==-1?last:type, type!=-1}: field pertama
            // selalu 0, bukan i (quirk TERAMATI). Tipe dipanggil ulang
            // dan disimpan sebelum event dikirim.
            int ev[3] = {0, type == -1 ? lastGamepadType[i] : type, type != -1 ? 1 : 0};
            lastGamepadType[i] = CallInt(s_getGamepadType, a);
            AppEvent(5, ev);
        }
        if (type == -1) break; // berhenti total, bukan lanjut pad berikut
        int buttons = CallInt(s_getGamepadButtons, a);
        if (buttons != lastGamepadMask[i]) {
            int changed = lastGamepadMask[i] ^ buttons;
            for (int b = 0; b < 16; ++b) {
                if (changed & (1 << b)) {
                    int ev[3] = {i, lastGamepadType[i], b};
                    LibEvent((buttons & (1 << b)) ? 6 : 7, ev);
                }
            }
            lastGamepadMask[i] = buttons;
        }
        for (int axis = 0; axis < 6; ++axis) {
            L41CallArgs aa{}; aa.i[0] = i; aa.i[1] = axis;
            lastGamepadAxis[i][axis] = CallFloat(s_getGamepadAxis, aa);
        }
    }
}
int WarGamepad_GetGamepadType(int i) { L41CallArgs a{}; a.i[0] = i; return CallInt(s_getGamepadType, a); }
int WarGamepad_GetGamepadButtons(int i) { L41CallArgs a{}; a.i[0] = i; return CallInt(s_getGamepadButtons, a); }
float WarGamepad_GetGamepadAxis(int i, int axis) {
    L41CallArgs a{}; a.i[0] = i; a.i[1] = axis; return CallFloat(s_getGamepadAxis, a);
}
bool OS_GamepadIsConnected(unsigned int i, OSGamepadType* out) {
    int t = lastGamepadType[i]; // tanpa cek batas (asli)
    if (t == -1) return false;
    if (out) *out = static_cast<OSGamepadType>(t);
    return true;
}
bool OS_GamepadButton(unsigned int i, unsigned int button) {
    if (button > 0x1f) return false;
    if (lastGamepadType[i] == -1) return false;
    return (lastGamepadMask[i] & (1u << button)) != 0;
}
float OS_GamepadAxis(unsigned int i, unsigned int axis) {
    unsigned int idx = axis - 0x40; // axis enum mulai 0x40
    if (idx > 5) return 0.0f;
    if (lastGamepadType[i] == -1) return 0.0f;
    return lastGamepadAxis[i][idx];
}
bool OS_GamepadTouchpad(unsigned int i, unsigned int track, float* x, float* y) {
    if (track > 1) return false;
    if (lastGamepadType[i] != 1) return false; // hanya tipe 1
    int ix = 0, iy = 0;
    WarGamepad_GetGamepadTrack((int)i, (int)track, &ix, &iy);
    *x = (float)ix; *y = (float)iy; // tanpa normalisasi (quirk)
    return *x != 0.0f && iy != 0;
}
void WarGamepad_GetGamepadTrack(int i, int track, int* x, int* y) {
    L41CallArgs a{}; a.i[0] = i; a.i[1] = track; a.i[2] = 0;
    *x = CallInt(s_getGamepadTrack, a);
    a.i[2] = 1;
    *y = CallInt(s_getGamepadTrack, a);
}
void AND_GamepadUpdateAccelerometer(float x, float y, float z) {
    accelerometerValues[0] = x; accelerometerValues[1] = y; accelerometerValues[2] = z;
}
void OS_GamepadAccelerometer(float* x, float* y, float* z) {
    *x = accelerometerValues[0]; *y = accelerometerValues[1]; *z = accelerometerValues[2];
}

// --- Keyboard ---
void WarKeyboardInit(_JNIEnv* env) {
    WarKeyboard_class = FindClass(env, "com/wardrumstudios/utils/WarMedia");
    s_ShowKeyboard = GetMethodID(env, WarKeyboard_class, "ShowKeyboard", "(I)V");
    s_IsKeyboardShown = GetMethodID(env, WarKeyboard_class, "IsKeyboardShown", "()Z");
}
void AND_KeyboardInitialize() {
    // Tabel hasil emulasi store disassembly (TERAMATI): NVtoKK diisi 100
    // lalu assignment di bawah; KKDown memset 0 (100); KKtoChar/
    // KKtoShiftedChar dari konstanta .rodata + byte ekor.
    for (int& v : NVtoKK) v = 100;
    static const int kNv[][2] = {
        {1,0},{2,27},{3,53},{4,26},{5,68},{6,2},{7,75},{8,1},{9,84},{10,89},
        {11,24},{12,3},{13,81},{14,79},{15,82},{16,80},{17,14},{18,15},
        {19,16},{20,17},{21,18},{22,19},{23,20},{24,21},{25,22},{26,23},
        {27,42},{28,59},{29,57},{30,44},{31,30},{32,45},{33,46},{34,47},
        {35,35},{36,48},{37,49},{38,50},{39,61},{40,60},{41,36},{42,37},
        {43,28},{44,31},{45,43},{46,32},{47,34},{48,58},{49,29},{50,56},
        {51,33},{52,55},{53,67},{54,69},{55,54},{56,65},{57,52},{58,51},
        {59,25},{60,62},{61,63},{62,64},{63,13},{64,40},{65,38},{66,39},
        {68,98},{69,99}};
    for (auto& p : kNv) NVtoKK[p[0]] = p[1];
    std::memset(KKDown, 0, sizeof(KKDown));
    static const unsigned char kChar[100] = {0,0,0,0,0,0,0,0,0,0,0,0,0,96,48,49,50,51,52,53,54,55,56,57,45,61,0,9,113,119,101,114,116,121,117,105,111,112,91,93,92,0,97,115,100,102,103,104,106,107,108,59,39,13,0,122,120,99,118,98,110,109,44,46,47,0,0,0,32,0,0,0,0,0,0,0,0,0,0,0,0,0,0,47,42,45,55,56,57,43,52,53,54,49,50,51,48,46,64,26};
    static const unsigned char kShift[100] = {0,0,0,0,0,0,0,0,0,0,0,0,0,126,41,33,64,35,36,37,94,38,42,40,95,43,0,9,81,87,69,82,84,89,85,73,79,80,123,125,124,0,65,83,68,70,71,72,74,75,76,58,34,13,0,90,88,67,86,66,78,77,60,62,63,0,0,0,32,0,0,0,0,0,0,0,0,0,0,0,0,0,0,47,42,45,55,56,57,43,52,53,54,49,50,51,48,46,64,26};
    std::memcpy(KKtoChar, kChar, 100);
    std::memcpy(KKtoShiftedChar, kShift, 100);
}
char AND_KeyboardGetChar(OSKeyboardKey key, int shift) {
    // shift di luar {-1,0} -> tabel shifted; key 0x1a -> 0x1a apa adanya.
    if ((unsigned)(shift + 1) > 1u) return (char)KKtoShiftedChar[(int)key];
    if ((int)key == 0x1a) return (char)0x1a;
    return (char)KKtoChar[(int)key];
}
void AND_KeyboardEvent(bool down, int keyCode, int shift, bool force) {
    int kk = NVtoKK[keyCode]; // tanpa cek batas (asli)
    // Gamepad tipe 1 terhubung & !force: event keyboard ditelan.
    if (lastGamepadType[0] == 1 && !force) return;
    if (keyCode == 0x43 && !down) { // keyCode 67 lepas: 3 event {0x29,0}
        int ev[2] = {0x29, 0};
        LibEvent(2, ev); LibEvent(1, ev); LibEvent(2, ev);
    }
    if (kk == 100) return;
    int ch;
    if ((unsigned)(shift + 1) > 1u) ch = KKtoShiftedChar[kk];
    else if (kk == 0x1a) ch = 0x1a;
    else ch = KKtoChar[kk];
    KKDown[kk] = down ? 1 : 0;
    int ev[2] = {kk, ch};
    LibEvent(down ? 1 : 2, ev);
}
namespace {
int KeyboardShownRaw() { return CallBool(s_IsKeyboardShown) & 0xff; }
void NotifyKeyboardClosedIfWasVisible(int shown) {
    if (!shown && L41_KeyboardWasVisible) {
        int ev = 0; AppEvent(10, &ev);
    }
}
} // namespace
void OS_KeyboardRequest(int request) {
    int shown = KeyboardShownRaw();
    NotifyKeyboardClosedIfWasVisible(shown);
    int was = shown != 0 ? 1 : 0;
    L41_KeyboardWasVisible = shown;
    if (was != request) {
        L41CallArgs a{}; a.i[0] = request;
        CallVoid(s_ShowKeyboard, a);
        // Quirk: yang disimpan/dilaporkan status LAMA (was), bukan request.
        L41_KeyboardWasVisible = was;
        int ev = was; AppEvent(10, &ev);
    }
}
bool OS_KeyboardIsSoftVisible() {
    int shown = KeyboardShownRaw();
    NotifyKeyboardClosedIfWasVisible(shown);
    L41_KeyboardWasVisible = shown;
    return shown != 0;
}
void AND_KeyboardSoftClosed() {
    L41_KeyboardWasVisible = 0;
    int ev = 0; AppEvent(10, &ev);
}

// --- System ---
namespace {
// GetAndroidBuildinfo(i) -> strcpy staticBuildinfo[i] (256 stride, tanpa
// batas — asli strcpy). Urutan: CallObject, GetStringUTFChars(&isCopy),
// strcpy, ReleaseStringUTFChars, DeleteLocalRef.
void FetchBuildinfo(int i) {
    _JNIEnv* env = Env();
    L41CallArgs a{}; a.i[0] = i;
    // Batch65 TERAMATI disasm: CallObjectMethod PLT
    // tanpa cek env null (env dari NVThreadGetCurrentJNIEnv
    // bisa NULL bila JavaVM belum ada; orig tetap panggil).
    _jstring* js = L41Host().callObject
        ? (_jstring*)CallObj(s_GetAndroidBuildinfo, a)
        : (_jstring*)env->CallObjectMethod(
              L41_s_event_globalThiz, s_GetAndroidBuildinfo, i);
    unsigned char isCopy = 0;
    const char* chars = GetStringUTFChars(env, js, &isCopy);
    if (chars) std::strcpy(staticBuildinfo[i], chars); // null: shortcut host
    ReleaseStringUTFChars(env, js, chars);
    DeleteLocalRef(env, js);
}
} // namespace
void AND_SystemInitialize() {
    // Orig 0x31f5f0: nvGetSystemCapabilities(&caps,true)
    // direct, CallIntMethod(s_GetDeviceType)&1, FetchBuildinfo
    // 0/1/2. Hook caps/callInt hanya shortcut tes host.
    unsigned char flag325 = 0, flag326 = 0, flag327 = 0;
    if (L41Host().nvGetSystemCapabilities) {
        L41NvSysCaps caps{};
        L41Host().nvGetSystemCapabilities(&caps, true);
        flag325 = caps.flag325; flag326 = caps.flag326;
        flag327 = caps.flag327;
    } else {
        // Batch64 TERAMATI: caps stack orig tak
        // terinisialisasi (0x31f61c sp+0x18 langsung);
        // caps{} rev menambah memset 812 ekstra sebelum
        // memset di nvGetSystemCapabilities (firstFail
        // system @1 orig eglGetDisplay rev memset).
        _NvSysCaps caps;
        nvGetSystemCapabilities(&caps, true);
        flag325 = caps.bytes[0x325]; flag326 = caps.bytes[0x326];
        flag327 = caps.bytes[0x327];
    }
    if (!flag325) deviceChip = 19;
    else if (!flag326) deviceChip = 12;
    else deviceChip = 13 + (flag327 != 0 ? 1 : 0);
    if (L41Host().callInt) {
        deviceForm = CallInt(s_GetDeviceType) & 1;
    } else {
        // Batch65 TERAMATI 0x31f680: CallIntMethod PLT
        // tanpa syarat sesudah NVThreadGetCurrentJNIEnv,
        // env NULL pun tetap dipanggil (hasil &1).
        _JNIEnv* env = Env();
        deviceForm = env->CallIntMethod(L41_s_event_globalThiz,
                                        s_GetDeviceType) & 1;
    }
    FetchBuildinfo(0); FetchBuildinfo(1); FetchBuildinfo(2);
    // Klasifikasi perangkat (TERAMATI string/konstanta).
    if (strcasecmp(staticBuildinfo[0], "Amazon") == 0 &&
        std::strlen(staticBuildinfo[2]) >= 3) {
        const char* m = staticBuildinfo[2];
        if (strcasecmp(m, "Kindle Fire") == 0) definedDevice = 23;
        else if (m[0] == 'A') definedDevice = (m[1] == 'F' && m[2] == 'T') ? 24 : 27;
        else if (m[0] == 'K') definedDevice = (m[1] == 'F') ? 23 : 27;
        else if (m[0] == 'S') {
            if (m[1] == 'D') { definedDevice = 25; deviceChip = 17; }
            else definedDevice = 27;
        } else definedDevice = 27;
    } else {
        // Termasuk Amazon dengan model <3 char (quirk alur asli).
        definedDevice = 27;
        if (strcasecmp(staticBuildinfo[0], "NVIDIA") == 0 &&
            std::strstr(staticBuildinfo[1], "foster"))
            deviceChip = 16;
    }
}
const char* OS_SystemGetBuildinfo(int i) {
    if ((unsigned)i > 2u) return "UNKNOWN"; // cmp #2, b.ls
    FetchBuildinfo(i);
    return staticBuildinfo[i];
}
int OS_SystemChip() { return deviceChip; }
int OS_SystemForm() { return deviceForm; }
int OS_SystemDevice() { return definedDevice; }
int OS_SystemVersion() { return 10; }
int OS_GetDeviceInfo(int i) { L41CallArgs a{}; a.i[0] = i; return CallInt(s_GetDeviceInfo, a); }
const char* OS_SystemGetDeviceID() {
    _JNIEnv* env = Env();
    _jstring* js = (_jstring*)CallObj(s_GetDeviceID);
    unsigned char isCopy = 0;
    const char* chars = GetStringUTFChars(env, js, &isCopy);
    if (chars) std::strncpy(staticDeviceID, chars, 0x80); // batas 128, buffer 256
    ReleaseStringUTFChars(env, js, chars);
    DeleteLocalRef(env, js);
    return staticDeviceID;
}
bool OS_DeviceIsTV() { return (CallBool(s_IsTV) & 0xff) != 0; }

// --- Movie ---
namespace {
// PlayMovieInWindow(jstr, x,y,w,h, entryA,entryB, loops, inWindow, vol)
// urutan argumen TERAMATI dari register/stack; nama INFERENSI.
void PlayMovieInWindow(_jstring* js, int x, int y, int w, int h,
                       int ea, int eb, int loops, int inWindow, float vol) {
    L41CallArgs a{};
    a.obj = js; a.i[0] = x; a.i[1] = y; a.i[2] = w; a.i[3] = h;
    a.i[4] = ea; a.i[5] = eb; a.i[6] = loops; a.i[7] = inWindow;
    a.d = (double)vol;
    CallVoid(s_PlayMovieInWindow, a);
}
int ZipFind(const char* name, L41ZipFile** zip) {
    *zip = nullptr;
    return L41Host().zipFindFromStorage ? L41Host().zipFindFromStorage(name, zip) : -1;
}
} // namespace
void OS_MoviePlay(const char* name, bool skippable, bool loops, float volume) {
    L41ZipFile* zip = nullptr;
    int idx = ZipFind(name, &zip);
    _JNIEnv* env = Env();
    if (idx != -1) {
        int ea = zip->entries[idx].a, eb = zip->entries[idx].b;
        _jstring* js = NewStringUTF(env, zip->path);
        PlayMovieInWindow(js, 0, 0, windowSize[0], windowSize[1], ea, eb,
                          loops ? 1 : 0, 0, volume);
        L41CallArgs a{}; a.i[0] = skippable ? 1 : 0;
        CallVoid(s_MovieIsSkippable, a);
        DeleteLocalRef(env, js);
    } else {
        // Jalur ZIP tidak ketemu: MovieIsSkippable TIDAK dipanggil (quirk).
        _jstring* js = NewStringUTF(env, name);
        PlayMovieInWindow(js, 0, 0, windowSize[0], windowSize[1], 0, 0,
                          loops ? 1 : 0, 0, volume);
        DeleteLocalRef(env, js);
    }
    currentLoops = loops ? 1 : 0;
}
void OS_MoviePlayinWindow(const char* name, int x, int y, int w, int h,
                          bool skippable, bool loops, float volume) {
    L41ZipFile* zip = nullptr;
    int idx = ZipFind(name, &zip);
    _JNIEnv* env = Env();
    _jstring* js;
    if (idx != -1) {
        int ea = zip->entries[idx].a, eb = zip->entries[idx].b;
        js = NewStringUTF(env, zip->path);
        PlayMovieInWindow(js, x, y, w, h, ea, eb, loops ? 1 : 0, 1, volume);
    } else {
        js = NewStringUTF(env, name);
        PlayMovieInWindow(js, x, y, w, h, 0, 0, loops ? 1 : 0, 1, volume);
    }
    L41CallArgs a{}; a.i[0] = skippable ? 1 : 0;
    CallVoid(s_MovieIsSkippable, a);
    DeleteLocalRef(env, js);
    currentLoops = loops ? 1 : 0;
}
void OS_MovieSetSkippable(bool skippable) {
    L41CallArgs a{}; a.i[0] = skippable ? 1 : 0; CallVoid(s_MovieIsSkippable, a);
}
void OS_MovieStop() { CallVoid(s_StopMovie); }
int OS_MovieIsPlaying(int* loopsOut) {
    if (loopsOut) *loopsOut = currentLoops;
    return CallInt(s_IsMoviePlaying);
}
void OS_MovieSetText(const char* text, bool b1, bool b2) {
    _JNIEnv* env = Env();
    _jstring* js = NewStringUTF(env, text);
    L41CallArgs a{}; a.obj = js; a.i[0] = b1 ? 1 : 0; a.i[1] = b2 ? 1 : 0;
    CallVoid(s_MovieSetText, a);
    DeleteLocalRef(env, js);
}
// Quirk TERAMATI: argumen bool Clear/DisplayText tidak diteruskan ke Java.
void OS_MovieClearText(bool) { CallVoid(s_MovieClearText); }
void OS_MovieDisplayText(bool) { CallVoid(s_MovieDisplayText); }
void OS_MovieTextScale(int scale) { L41CallArgs a{}; a.i[0] = scale; CallVoid(s_MovieTextScale, a); }

// --- Billing ---
namespace {
void BillingStringVoid(jmethodID m, const char* s) {
    _JNIEnv* env = Env();
    _jstring* js = NewStringUTF(env, s);
    L41CallArgs a{}; a.obj = js;
    CallVoid(m, a);
    DeleteLocalRef(env, js);
}
} // namespace
void WarBilling_AddSku(const char* sku) { BillingStringVoid(s_addSku, sku); }
bool WarBilling_InitBilling() { return (CallBool(s_initBilling) & 0xff) != 0; }
void WarBilling_SetBillingKey(const char* key) { BillingStringVoid(s_setBillingKey, key); }
bool WarBilling_RequestPurchase(const char* sku) {
    _JNIEnv* env = Env();
    _jstring* js = NewStringUTF(env, sku);
    L41CallArgs a{}; a.obj = js;
    unsigned char r = CallBool(s_requestPurchase, a) & 0xff;
    DeleteLocalRef(env, js);
    return r == 1; // persis ==1, bukan !=0 (quirk)
}
const char* WarBilling_LocalizedPrice(const char* sku) {
    _JNIEnv* env = Env();
    _jstring* js = NewStringUTF(env, sku);
    L41CallArgs a{}; a.obj = js;
    _jstring* price = (_jstring*)CallObj(s_localizedPrice, a);
    DeleteLocalRef(env, js);
    const char* chars = GetStringUTFChars(env, price, nullptr);
    if (chars) std::strcpy(priceBuffer, chars); // tanpa batas (asli)
    ReleaseStringUTFChars(env, price, chars);
    return priceBuffer; // DeleteLocalRef(price) tidak ada di asli (quirk)
}

// --- JNI Init / native callback ---
void WarGamepadInit(_JNIEnv* env) {
    Log(3, "WarGamepad", "JNI Init");
    _jobject* cls = FindClass(env, "com/wardrumstudios/utils/WarGamepad");
    // Native method dari relokasi .data.rel.ro 0x824d20 (TERAMATI).
    L41JNINativeMethod methods[1] = {{
        "processTouchpadAsPointer", "(Landroid/view/ViewParent;Z)Z",
        reinterpret_cast<void*>(&WarGamepad_ProcessTouchpadAsPointer)}};
    RegisterNatives(env, cls, methods, 1);
    s_getGamepadType = GetMethodID(env, cls, "GetGamepadType", "(I)I");
    s_getGamepadButtons = GetMethodID(env, cls, "GetGamepadButtons", "(I)I");
    s_getGamepadAxis = GetMethodID(env, cls, "GetGamepadAxis", "(II)F");
    s_getGamepadTrack = GetMethodID(env, cls, "GetGamepadTrack", "(III)I");
    Log(3, "WarGamepad", "JNI Done Init");
}
bool WarGamepad_ProcessTouchpadAsPointer(_JNIEnv* env, _jobject* /*thiz*/,
                                         _jobject* viewParent, unsigned char flag) {
    _jobject* cls = FindClass(env, "android/view/ViewRoot");
    if (!cls) return false;
    jmethodID mid = GetMethodID(env, cls, "setProcessPositionEvents", "(Z)V");
    if (mid) {
        if (L41Host().callVoid) {
            L41CallArgs a{}; a.i[0] = flag & 0xff;
            L41Host().callVoid(env, viewParent, mid, a);
        }
        if (!(ExceptionCheck(env) & 0xff)) return true;
        Log(3, "WarGamepad",
            "%s - setProcessPositionEvents() threw exception!",
            "WarGamepad_ProcessTouchpadAsPointer");
        ExceptionClear(env);
        return false; // nilai asli sisa register: BELUM TERBUKTI
    }
    if (ExceptionCheck(env) & 0xff) {
        Log(3, "WarGamepad",
            "%s - GetMethodID( 'setProcessPositionEvents' ) threw exception!",
            "WarGamepad_ProcessTouchpadAsPointer");
        ExceptionClear(env);
    }
    return false;
}
void WarGamepadShutdown() {} // ret kosong TERAMATI
void WarBillingInit(_JNIEnv* env) {
    Log(3, "OSWrapper", "JNI Init (Billing)");
    _jobject* cls = FindClass(env, "com/wardrumstudios/utils/WarBilling");
    L41JNINativeMethod methods[2] = {
        {"notifyChange", "(Ljava/lang/String;I)V",
         reinterpret_cast<void*>(&WarBilling_notifyChange)},
        {"changeConnection", "(Z)V",
         reinterpret_cast<void*>(&WarBilling_changeConnection)}};
    RegisterNatives(env, cls, methods, 2);
    s_addSku = GetMethodID(env, cls, "AddSKU", "(Ljava/lang/String;)V");
    s_initBilling = GetMethodID(env, cls, "InitBilling", "()Z");
    s_requestPurchase = GetMethodID(env, cls, "RequestPurchase", "(Ljava/lang/String;)Z");
    s_localizedPrice = GetMethodID(env, cls, "LocalizedPrice",
                                   "(Ljava/lang/String;)Ljava/lang/String;");
    s_setBillingKey = GetMethodID(env, cls, "SetBillingKey", "(Ljava/lang/String;)V");
    Log(3, "OSWrapper", "JNI Init Done (Billing)");
}
void WarBilling_notifyChange(_JNIEnv* env, _jobject* /*thiz*/, _jstring* sku, int state) {
    const char* chars = GetStringUTFChars(env, sku, nullptr);
    if (chars) { // null: shortcut host (asli strcmp null crash)
        for (int i = 0; i < numItems; ++i) {
            if (std::strcmp(items[i].name, chars) == 0) {
                BillingLock();
                items[i].changed = 1;
                items[i].state = state;
                BillingUnlock();
                break;
            }
        }
    }
    ReleaseStringUTFChars(env, sku, chars);
}
void WarBilling_changeConnection(_JNIEnv*, _jobject*, unsigned char connected) {
    BillingLock();
    L41_appDenied = (connected & 0xff) != 1 ? 1 : 0; // terbalik (quirk)
    BillingUnlock();
}
void WarBillingShutdown() {} // ret kosong TERAMATI
