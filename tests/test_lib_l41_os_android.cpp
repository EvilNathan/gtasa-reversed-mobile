// Tes host L41_os_android: stub JNI table + hook perekam (tanpa Android SDK).
#include "../source/library/os_android/L41AndSystemInput.h"

// Defined by L40 in the full library (batch33 dedupe);
// this standalone test compiles L41 alone.
float accelerometerValues[3] = {};
void* billingMutex = nullptr;
jmethodID s_GetDeviceType = nullptr, s_addSku = nullptr,
    s_initBilling = nullptr, s_requestPurchase = nullptr,
    s_localizedPrice = nullptr, s_setBillingKey = nullptr;
float lastGamepadAxis[4][6] = {};
int windowSize[2] = {1024, 600};
char priceBuffer[128] = {};
L41BillingItem* items = nullptr;
int numItems = 0;
// Batch66: thiz storage tunggal milik L28 (anon-namespace);
// tes standalone L41 menyediakan storage-nya.
_jobject* L41ThizStub
    asm("_ZN12_GLOBAL__N_118s_event_globalThizE") = nullptr;
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static std::vector<std::string> g_log;
static _JNIEnv g_env;
static L41JNINativeInterface g_table;
struct FakeStr { std::string s; };
static std::vector<FakeStr*> g_strs;
static _jobject* FakeFindClass(_JNIEnv*, const char* n) {
    g_log.push_back(std::string("FindClass:") + n);
    return reinterpret_cast<_jobject*>(const_cast<char*>(n));
}
static jmethodID FakeGetMethodID(_JNIEnv*, _jobject*, const char* n, const char* s) {
    g_log.push_back(std::string("GetMethodID:") + n + s);
    return reinterpret_cast<jmethodID>(const_cast<char*>(n));
}
static int FakeRegisterNatives(_JNIEnv*, _jobject*, const L41JNINativeMethod* m, int n) {
    for (int i = 0; i < n; ++i)
        g_log.push_back(std::string("Register:") + m[i].name + m[i].signature +
                        (m[i].fnPtr ? ":fn" : ":null"));
    return 0;
}
static _jstring* FakeNewStringUTF(_JNIEnv*, const char* s) {
    auto* f = new FakeStr{s ? s : ""};
    g_strs.push_back(f);
    g_log.push_back("NewStringUTF:" + f->s);
    return reinterpret_cast<_jstring*>(f);
}
static const char* FakeGetChars(_JNIEnv*, _jstring* s, unsigned char*) {
    return s ? reinterpret_cast<FakeStr*>(s)->s.c_str() : nullptr;
}
static void FakeRelease(_JNIEnv*, _jstring*, const char*) { g_log.push_back("ReleaseChars"); }
static void FakeDeleteRef(_JNIEnv*, void*) { g_log.push_back("DeleteLocalRef"); }
static unsigned char g_exc = 0;
static unsigned char FakeExcCheck(_JNIEnv*) { return g_exc; }
static void FakeExcClear(_JNIEnv*) { g_log.push_back("ExceptionClear"); g_exc = 0; }

static bool Has(const std::string& s) {
    for (auto& e : g_log) if (e == s) return true;
    return false;
}
static int CountPrefix(const std::string& p) {
    int n = 0;
    for (auto& e : g_log) if (e.rfind(p, 0) == 0) ++n;
    return n;
}

int main() {
    g_table.slots[kJniFindClass] = (void*)&FakeFindClass;
    g_table.slots[kJniGetMethodID] = (void*)&FakeGetMethodID;
    g_table.slots[kJniRegisterNatives] = (void*)&FakeRegisterNatives;
    g_table.slots[kJniNewStringUTF] = (void*)&FakeNewStringUTF;
    g_table.slots[kJniGetStringUTFChars] = (void*)&FakeGetChars;
    g_table.slots[kJniReleaseStringUTFChars] = (void*)&FakeRelease;
    g_table.slots[kJniDeleteLocalRef] = (void*)&FakeDeleteRef;
    g_table.slots[kJniExceptionCheck] = (void*)&FakeExcCheck;
    g_table.slots[kJniExceptionClear] = (void*)&FakeExcClear;
    g_env.functions = &g_table;
    auto& H = L41Host();
    H.currentEnv = [] { return &g_env; };
    H.logPrint = [](int p, const char* tag, const char* fmt, const char* arg) {
        g_log.push_back("Log:" + std::to_string(p) + ":" + tag + ":" + fmt +
                        (arg ? std::string(":") + arg : ""));
        return 0;
    };
    std::vector<std::vector<int>> libEv, appEv;
    // Ukuran payload per tipe event (batch27): keyboard lib 1/2 =
    // 2 int {kk,ch} (tidak ada int ketiga di asli), tombol gamepad
    // lib 6/7 dan koneksi gamepad app 5 = 3 int, visibilitas
    // keyboard app 10 = 1 int. Membaca v[2] untuk semua event
    // over-read stack event keyboard/visibilitas. Elemen di luar
    // payload diisi 0 (bukan dibaca dari event) agar indeks CHECK
    // tetap sama.
    auto record = [](std::vector<std::vector<int>>& out, int t, void* p,
                     int n) {
        int* v = (int*)p;
        out.push_back({t, v[0], n > 1 ? v[1] : 0, n > 2 ? v[2] : 0});
    };
    H.libInputEvent = [&](int t, void* p) {
        record(libEv, t, p, (t == 6 || t == 7) ? 3 : (t == 1 || t == 2) ? 2 : 1);
    };
    H.osApplicationEvent = [&](int t, void* p) {
        record(appEv, t, p, t == 5 ? 3 : 1);
    };

    // JNI init: kelas/metode/native persis string rodata.
    WarKeyboardInit(&g_env);
    assert(Has("FindClass:com/wardrumstudios/utils/WarMedia"));
    assert(Has("GetMethodID:ShowKeyboard(I)V"));
    assert(Has("GetMethodID:IsKeyboardShown()Z"));
    WarGamepadInit(&g_env);
    assert(Has("Register:processTouchpadAsPointer(Landroid/view/ViewParent;Z)Z:fn"));
    assert(Has("GetMethodID:GetGamepadTrack(III)I"));
    WarBillingInit(&g_env);
    assert(Has("Register:notifyChange(Ljava/lang/String;I)V:fn"));
    assert(Has("Register:changeConnection(Z)V:fn"));
    assert(Has("GetMethodID:LocalizedPrice(Ljava/lang/String;)Ljava/lang/String;"));
    WarGamepadShutdown(); WarBillingShutdown();

    // Keyboard tables + GetChar + Event.
    AND_KeyboardInitialize();
    assert(NVtoKK[0] == 100 && NVtoKK[1] == 0 && NVtoKK[2] == 27 && NVtoKK[68] == 98);
    assert(KKtoChar[28] == 'q' && KKtoShiftedChar[28] == 'Q' && KKtoChar[99] == 26);
    assert(AND_KeyboardGetChar((OSKeyboardKey)28, 0) == 'q');
    assert(AND_KeyboardGetChar((OSKeyboardKey)28, 1) == 'Q');
    assert(AND_KeyboardGetChar((OSKeyboardKey)26, 0) == 26);
    lastGamepadType[0] = -1;
    libEv.clear();
    AND_KeyboardEvent(true, 30, 0, false); // NVtoKK[30]=44 -> 'f'? KKtoChar[44]='d'
    assert(libEv.size() == 1 && libEv[0][0] == 1 && libEv[0][1] == 44 && libEv[0][2] == 'd');
    assert(KKDown[44] == 1);
    libEv.clear();
    AND_KeyboardEvent(false, 0x43, 0, false); // 3 event khusus; NVtoKK[67]=100 -> berhenti
    assert(libEv.size() == 3 && libEv[0][1] == 0x29 && libEv[1][0] == 1);
    lastGamepadType[0] = 1; libEv.clear();
    AND_KeyboardEvent(true, 30, 0, false); // ditelan gamepad tipe 1
    assert(libEv.empty());
    AND_KeyboardEvent(true, 30, 0, true);
    assert(libEv.size() == 1);

    // Gamepad state murni.
    AND_GamepadInitialize();
    lastGamepadType[0] = 2; lastGamepadMask[0] = 0x5; lastGamepadAxis[0][0] = 0.5f;
    OSGamepadType t = (OSGamepadType)-9;
    assert(OS_GamepadIsConnected(0, &t) && (int)t == 2);
    assert(OS_GamepadButton(0, 0) && !OS_GamepadButton(0, 1) && !OS_GamepadButton(0, 32));
    assert(OS_GamepadAxis(0, 0x40) == 0.5f && OS_GamepadAxis(0, 0x46) == 0.0f);
    AND_GamepadUpdateAccelerometer(1, 2, 3);
    float ax, ay, az; OS_GamepadAccelerometer(&ax, &ay, &az);
    assert(ax == 1 && ay == 2 && az == 3);

    // GamepadUpdate + WarGamepad getters via hook.
    int typeCalls = 0;
    H.callInt = [&](_JNIEnv*, _jobject*, jmethodID m, const L41CallArgs& a) {
        if (m == s_getGamepadType) { ++typeCalls; return a.i[0] == 0 ? 2 : -1; }
        if (m == s_getGamepadButtons) return 0x3;
        if (m == s_getGamepadTrack) return a.i[2] == 0 ? 7 : 9;
        return 0;
    };
    H.callFloat = [](_JNIEnv*, _jobject*, jmethodID, const L41CallArgs& a) {
        return (float)(a.i[0] * 10 + a.i[1]);
    };
    lastGamepadType[0] = -1; lastGamepadMask[0] = 0;
    appEv.clear(); libEv.clear();
    AND_GamepadUpdate(); // pad0 berubah, pad1 -1 -> break
    assert(appEv.size() == 2 && appEv[0][0] == 5 && appEv[0][1] == 0 &&
           appEv[0][2] == 2 && appEv[0][3] == 1); // pad1: -1 vs awal 0 -> event lalu break
    assert(libEv.size() == 2 && libEv[0][0] == 6);
    assert(lastGamepadAxis[0][5] == 5.0f && typeCalls >= 3);
    assert(WarGamepad_GetGamepadType(0) == 2 && WarGamepad_GetGamepadButtons(0) == 3);
    assert(WarGamepad_GetGamepadAxis(1, 2) == 12.0f);
    int tx, ty; WarGamepad_GetGamepadTrack(0, 1, &tx, &ty);
    assert(tx == 7 && ty == 9);
    lastGamepadType[0] = 1;
    float fx, fy;
    assert(OS_GamepadTouchpad(0, 0, &fx, &fy) && fx == 7 && fy == 9);
    assert(!OS_GamepadTouchpad(0, 2, &fx, &fy));

    // Keyboard soft visible/request quirk status lama.
    int shown = 0; std::vector<int> showCalls;
    s_IsKeyboardShown = (jmethodID)(uintptr_t)0x1001;
    s_ShowKeyboard = (jmethodID)(uintptr_t)0x1002;
    H.callBoolean = [&](_JNIEnv*, _jobject*, jmethodID m, const L41CallArgs&) -> unsigned char {
        if (m == s_IsKeyboardShown) return (unsigned char)shown;
        if (m == s_initBilling) return 1;
        if (m == s_requestPurchase) return 2; // !=1 -> false
        if (m == s_IsTV) return 1;
        return 0;
    };
    H.callVoid = [&](_JNIEnv*, _jobject*, jmethodID m, const L41CallArgs& a) {
        if (m == s_ShowKeyboard) showCalls.push_back((int)a.i[0]);
        g_log.push_back("CallVoid:" + std::to_string((uintptr_t)m) + ":" +
                        std::to_string(a.i[0]) + ":" + std::to_string(a.i[1]) +
                        ":" + std::to_string(a.i[6]) + ":" + std::to_string(a.i[7]));
    };
    L41_KeyboardWasVisible = 1; appEv.clear();
    assert(!OS_KeyboardIsSoftVisible());
    assert(appEv.size() == 1 && appEv[0][0] == 10 && appEv[0][1] == 0);
    shown = 0; appEv.clear();
    OS_KeyboardRequest(1);
    assert(showCalls.size() == 1 && showCalls[0] == 1);
    assert(L41_KeyboardWasVisible == 0); // status lama
    assert(appEv.size() == 1 && appEv[0][1] == 0);
    AND_KeyboardSoftClosed();
    assert(L41_KeyboardWasVisible == 0);

    // System initialize: Amazon SD -> defined 25 chip 17; NVIDIA foster.
    const char* build[3] = {"Amazon", "x", "SD123"};
    s_GetAndroidBuildinfo = (jmethodID)(uintptr_t)0x2001;
    s_GetDeviceType = (jmethodID)(uintptr_t)0x2002;
    s_GetDeviceID = (jmethodID)(uintptr_t)0x2003;
    s_GetDeviceInfo = (jmethodID)(uintptr_t)0x2004;
    s_IsTV = (jmethodID)(uintptr_t)0x2005;
    H.nvGetSystemCapabilities = [](L41NvSysCaps* c, bool) {
        c->flag325 = 1; c->flag326 = 1; c->flag327 = 1;
    };
    H.callInt = [&](_JNIEnv*, _jobject*, jmethodID m, const L41CallArgs& a) {
        if (m == s_GetDeviceType) return 3;
        if (m == s_GetDeviceInfo) return 40 + (int)a.i[0];
        if (m == s_IsMoviePlaying) return 1;
        return 0;
    };
    H.callObject = [&](_JNIEnv*, _jobject*, jmethodID m, const L41CallArgs& a) -> void* {
        if (m == s_GetAndroidBuildinfo)
            return FakeNewStringUTF(&g_env, build[a.i[0]]);
        if (m == s_GetDeviceID) return FakeNewStringUTF(&g_env, "device-42");
        if (m == s_localizedPrice) return FakeNewStringUTF(&g_env, "Rp1.000");
        return nullptr;
    };
    AND_SystemInitialize();
    assert(OS_SystemDevice() == 25 && OS_SystemChip() == 17 && OS_SystemForm() == 1);
    build[0] = "NVIDIA"; build[1] = "foster_e"; build[2] = "x";
    AND_SystemInitialize();
    assert(OS_SystemDevice() == 27 && OS_SystemChip() == 16);
    assert(OS_SystemVersion() == 10 && OS_GetDeviceInfo(2) == 42 && OS_DeviceIsTV());
    assert(std::strcmp(OS_SystemGetBuildinfo(3), "UNKNOWN") == 0);
    assert(std::strcmp(OS_SystemGetBuildinfo(0), "NVIDIA") == 0);
    assert(std::strcmp(OS_SystemGetDeviceID(), "device-42") == 0);

    // Movie: ZIP ketemu vs tidak (skippable hanya jalur ZIP di MoviePlay).
    s_PlayMovieInWindow = (jmethodID)(uintptr_t)0x3001;
    s_MovieIsSkippable = (jmethodID)(uintptr_t)0x3002;
    s_StopMovie = (jmethodID)(uintptr_t)0x3003;
    s_IsMoviePlaying = (jmethodID)(uintptr_t)0x3004;
    s_MovieSetText = (jmethodID)(uintptr_t)0x3005;
    s_MovieClearText = (jmethodID)(uintptr_t)0x3006;
    s_MovieDisplayText = (jmethodID)(uintptr_t)0x3007;
    s_MovieTextScale = (jmethodID)(uintptr_t)0x3008;
    L41ZipEntry entries[1] = {{11, 22, {0, 0}}};
    L41ZipFile zip; zip.entries = entries;
    std::strcpy(zip.path, "movies/intro.mp4");
    H.zipFindFromStorage = [&](const char* n, L41ZipFile** z) {
        if (std::strcmp(n, "intro") == 0) { *z = &zip; return 0; }
        return -1;
    };
    g_log.clear();
    OS_MoviePlay("intro", true, true, 0.5f);
    assert(Has("NewStringUTF:movies/intro.mp4"));
    assert(CountPrefix("CallVoid:12290:") == 1); // 0x3002 skippable
    assert(currentLoops == 1);
    g_log.clear();
    OS_MoviePlay("missing", true, false, 1.0f);
    assert(Has("NewStringUTF:missing"));
    assert(CountPrefix("CallVoid:12290:") == 0);
    assert(currentLoops == 0);
    OS_MoviePlayinWindow("missing", 1, 2, 3, 4, true, false, 1.0f);
    OS_MovieSetSkippable(true); OS_MovieStop();
    int loops = -1; assert(OS_MovieIsPlaying(&loops) == 1 && loops == 0);
    OS_MovieSetText("hi", true, false);
    OS_MovieClearText(true); OS_MovieDisplayText(false); OS_MovieTextScale(2);

    // Billing.
    s_addSku = (jmethodID)(uintptr_t)0x4001;
    s_initBilling = (jmethodID)(uintptr_t)0x4002;
    s_requestPurchase = (jmethodID)(uintptr_t)0x4003;
    s_localizedPrice = (jmethodID)(uintptr_t)0x4004;
    s_setBillingKey = (jmethodID)(uintptr_t)0x4005;
    WarBilling_AddSku("sku1"); WarBilling_SetBillingKey("key");
    assert(WarBilling_InitBilling());
    assert(!WarBilling_RequestPurchase("sku1")); // return 2 != 1
    assert(std::strcmp(WarBilling_LocalizedPrice("sku1"), "Rp1.000") == 0);
    L41BillingItem itemArr[2];
    itemArr[0].name = "a"; itemArr[1].name = "sku1";
    items = itemArr; numItems = 2;
    auto* js = FakeNewStringUTF(&g_env, "sku1");
    WarBilling_notifyChange(&g_env, nullptr, js, 7);
    assert(itemArr[1].changed == 1 && itemArr[1].state == 7 && itemArr[0].changed == 0);
    WarBilling_changeConnection(&g_env, nullptr, 1);
    assert(L41_appDenied == 0);
    WarBilling_changeConnection(&g_env, nullptr, 0);
    assert(L41_appDenied == 1);

    // ProcessTouchpadAsPointer sukses + exception.
    g_exc = 0;
    assert(WarGamepad_ProcessTouchpadAsPointer(&g_env, nullptr,
               reinterpret_cast<_jobject*>((uintptr_t)0x99), 1));
    g_exc = 1;
    // ExceptionCheck pertama sesudah CallVoid melihat g_exc=1.
    assert(!WarGamepad_ProcessTouchpadAsPointer(&g_env, nullptr,
               reinterpret_cast<_jobject*>((uintptr_t)0x99), 1));
    assert(Has("ExceptionClear"));

    std::printf("test_lib_l41_os_android OK\n");
    return 0;
}
