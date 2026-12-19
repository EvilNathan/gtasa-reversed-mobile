// Differential A/B wave 36: upgrade parsial gelombang 6 --
// sisa forward OSWrapper Android + nv_util/nv_thread
// (cluster termurah sesudah wave35: fixture fake-VM
// wave32/34/35 persis berlaku, tanpa infra baru).
// HEAD 9a15c2f, verified 12.636/18.265.
//
// Klaim file ini: 32 simbol, 7 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger + seluruh
// native/tests/*.cpp saat ditulis), dipanggil literal di
// body case-nya pada cabang pembentuk badannya:
//   w36_gamepad            AND_GamepadUpdate + WarGamepad
//                          GetType/Buttons/Axis/Track +
//                          OS_GamepadTouchpad +
//                          WarGamepad_ProcessTouchpad-
//                          AsPointer                    7
//   w36_keyboard_language  OS_KeyboardRequest/IsSoft-
//                          Visible + OS_LanguageUser-
//                          Selected                     3
//   w36_system_get         OS_SystemGetBuildinfo/Get-
//                          DeviceInfo/SystemGetDeviceID/
//                          DeviceIsTV                   4
//   w36_egl_screen         OS_ThreadMake/UnmakeCurrent
//                          + OS_ScreenSwapBuffers +
//                          initGraphics + OS_ScreenSet-
//                          WakeLock                     5
//   w36_file_forward       OS_FileGetArchiveName/Delete/
//                          Rename                       3
//   w36_nvutil             NvUtilInit/GetLocalAppValue/
//                          GetParameter/HasLocalApp-
//                          Value/SetLocalAppValue +
//                          NvUtilGetStringValue (_ZL) +
//                          NVEventAppInit               7
//   w36_thread_env         NVThreadInit/GetCurrentJNI-
//                          Env + AND_ThreadCleanup      3
//
// Dikecualikan jujur (tetap reversed):
// - AND_SystemInitialize: orig membaca caps GL/perangkat
//   asli (nvGetSystemCapabilities queryGL=true), rev lewat
//   hook host; tidak ada seeding yang menyamakan caps
//   kedua sisi, jadi klasifikasi deviceChip tidak bisa
//   A/B eksak di harness ini.
// - NVEventEGLMake/Unmake/Swap/Init, GetThiz, AND_GetObj,
//   NVEventGetOrientation: thiz/slot _ZL TU nv_event
//   tidak ter-seed, hanya jalur gate/null yang teramati.
// - OS_FileOpen (file/ZIP/APK hidup), ProcessEvents,
//   NVEventAppMain (event loop), OS_ThreadLaunch/
//   NVThreadSpawnJNIThread/NVThreadSpawnProc (thread
//   hidup + nama/detach), AND_CurrentThreadAffinityMask
//   (affinity thread harness, mask perangkat tak
//   deterministik), OS_TimeAccurate/OS_TimeMS/
//   OS_GetDateTime (jam tak bisa dibekukan; perbandingan
//   longgar bukan A/B eksak), WarBilling_changeConnection
//   (storage appDenied rev terbelah, alasan wave35),
//   NativeNotifyNetworkChange (alasan wave32).
//
// Kejujuran bukti (standar wave32/34/35): marshaling
// ADALAH badan native fungsi-fungsi ini; perilaku Java
// di seberang JNI bukan bagian biner ini dan tidak
// diklaim. Fake env mencatat semua interaksi JNI
// berurutan (FindClass/GetMethodID/GetStaticMethodID
// nama+sig, Call*MethodV identitas slot + thiz + argumen
// varargs menurut sig, CallStaticObjectMethod, NewString-
// UTF isi, Get/ReleaseStringUTFChars, DeleteLocalRef,
// ExceptionCheck/Clear/Describe, AttachCurrentThread).
// Nilai balik disuntikkan per antrean preset (int/bool/
// float/string/null/exception) agar cabang pembentuk
// badan tersapu: gamepad connect/disconnect/button-diff/
// break-di-pad--1, keyboard shown/request semua kombinasi,
// locale -1..255, buildinfo indeks -1..3, deviceID
// strncpy-128 tanpa NUL, EGL bool 0/1/2/255, wakelock
// toggle/no-op, file bool 0/1/2/255, nv_util trunc/null,
// env attach/cache/null-VM/attach-gagal.
//
// Asimetri rev yang dinyatakan (TERAMATI source):
// - L41 (gamepad/keyboard/system-get) rev tidak memanggil
//   env->Call*Method; ia memanggil hook host L41Host
//   (mirror struct std::function urutan persis
//   L41AndSystemInput.h, preseden wave35). Argumen
//   terpaket L41CallArgs dinormalisasi ke urutan argumen
//   Java menurut sig dan dibandingkan dengan varargs
//   orig. Sisa badan L41 (GetStringUTFChars/DeleteLocal-
//   Ref) jalan lewat slot fake env asli.
// - Event L41 rev (LIB_InputEvent/OS_ApplicationEvent)
//   masuk hook pencatat terpisah, bukan log JNI. Sisi
//   orig: event tombol gamepad teramati sungguhan lewat
//   antrean gamepads[pad].pendingChanges (LIB_InputEvent
//   orig verified; timestamp dikecualikan karena jam,
//   force/button/state/x/y dibandingkan) dan harus sama
//   dengan event hook rev yang ditransformasi. Payload
//   OS_ApplicationEvent tipe 5/10 di orig jatuh ke
//   default no-op Osw.cpp sehingga tidak teramati
//   langsung; payload rev dicek terhadap model dari
//   seed+preset (model-check, bukan A/B -- koordinator
//   boleh veto; cabang pemicunya sendiri teramati lewat
//   panggilan JNI ulang + global lastGamepadType/
//   KeyboardWasVisible rev). KeyboardWasVisible orig
//   _ZL tidak terbaca; model-check event keyboard hanya
//   untuk skrip pertama (keadaan awal fork = 0).
// - Storage rev terbelah plain/mangled antar-chunk
//   (L39/L40/L41/L42/L46): adapter men-seed semua salinan
//   yang ter-resolve (plain + mangled) dengan sentinel/
//   nilai yang sama seperti storage plain orig
//   (KOREKSI batch35 lapis2: s_event_globalThiz orig
//   static 0x8B60C0 dan empat slot EGL orig static
//   0x8B79B0..0x8B79C8, semuanya di-seed by-address via
//   anchor TheCamera; rev plain rev_s_*; seedGlobal rev
//   plain, bukan mangled).
// - OS_FileRename: sig Java (String,String,I)Z tapi int
//   ketiga tidak pernah dilewatkan (quirk, preseden
//   AND_FileRename wave32); recorder tidak membaca slot
//   sampah itu. Argumen __android_log_print tidak
//   teramati harness dan tidak diklaim terbukti; hook
//   logPrint rev dicatat terpisah + model-check jumlahnya
//   di ProcessTouchpadAsPointer.
// - OS_ScreenSwapBuffers memanggil LIB_InputUpdate(0)
//   kedua sisi (verified, bukan klaim file ini); efek
//   container kosongnya tidak di-probe, yang dibandingkan
//   = log JNI + AND_bufferSwaps.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit).
// Integrator: regen cases.inc/ledger.inc lewat
// tools/gen_includes.py. Case yang lulus menaikkan tepat
// simbol daftarnya; tidak ada yang verified karena
// ditulis.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <cstdarg>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <memory>
#include <pthread.h>
#include <string>
#include <thread>
#include <vector>

namespace wave36 {

using u8 = uint8_t;

#define PAIR(mangled, o, r)                                            \
    do {                                                               \
        if (!c.pair(mangled, o, r)) return;                            \
    } while (0)

// ------------------------------------------------ fake JNI recorder
// Slot env: FindClass 6, ExceptionDescribe 16,
// ExceptionClear 17, NewGlobalRef 21, DeleteLocalRef 23,
// GetMethodID 33, CallObjectMethodV 35,
// CallBooleanMethodV 38, CallIntMethodV 50,
// CallFloatMethodV 56, CallVoidMethodV 62,
// GetStaticMethodID 113, CallStaticObjectMethodV 114,
// NewStringUTF 167, GetStringUTFChars 169,
// ReleaseStringUTFChars 170, ExceptionCheck 228.
// VM: AttachCurrentThread 4, DetachCurrentThread 5,
// GetEnv 6 (preseden wave32/34/35).
struct Method {
    std::string name, sig;
};
struct FakeObj {
    int id = 0;
    std::string utf;
};
struct Preset {
    std::vector<int> ints;
    std::vector<int> bools;
    std::vector<float> floats;
    std::vector<std::string> strings;
    int retInt = 0;
    int retBool = 1;
    float retFloat = 0.0f;
    std::string retString;
    bool retNull = false;
    bool exception = false;
    bool findClassNull = false;
    bool getMethodIdNull = false;
    int attachRc = 0;
};

std::vector<std::string> g_log;
std::vector<std::string> g_events;  // hook event rev saja
std::vector<std::string> g_revOnly; // hook logPrint rev saja
std::vector<std::unique_ptr<FakeObj>> g_pool;
// Meyers (batch34 cluster B): .init_array libdtrev dineuter,
// jadi global std::map ter-nol tidak valid dan default member
// Preset hilang; function-local static guard-init tetap jalan.
auto& methods() {
    static std::map<std::string, std::unique_ptr<Method>> m;
    return m;
}
auto& presetState() {
    static Preset p;
    return p;
}
size_t g_iIdx = 0, g_bIdx = 0, g_fIdx = 0, g_sIdx = 0;
int g_nextId = 1;
int g_thizSentinel = 0;
int g_classSentinel = 0;
int g_viewSentinel = 0;
int g_utilSentinel = 0;

std::string esc(const std::string& s) {
    std::string out = "\"";
    char buf[8];
    for (unsigned char ch : s) {
        if (ch >= 0x20 && ch < 0x7f && ch != '"' && ch != '\\')
            out += static_cast<char>(ch);
        else {
            std::snprintf(buf, sizeof buf, "\\x%02x", ch);
            out += buf;
        }
    }
    return out + "\"";
}
FakeObj* newObj(const std::string& utf) {
    auto o = std::make_unique<FakeObj>();
    o->id = g_nextId++;
    o->utf = utf;
    FakeObj* p = o.get();
    g_pool.push_back(std::move(o));
    return p;
}
FakeObj* findObj(void* p) {
    for (auto& o : g_pool)
        if (o.get() == p) return o.get();
    return nullptr;
}
Method* findMethod(void* p) {
    for (auto& kv : methods())
        if (kv.second.get() == p) return kv.second.get();
    return nullptr;
}
Method* methodSentinel(const char* name, const char* sig) {
    std::string key = std::string(name) + "|" + sig;
    auto it = methods().find(key);
    if (it == methods().end()) {
        auto m = std::make_unique<Method>();
        m->name = name;
        m->sig = sig;
        it = methods().emplace(key, std::move(m)).first;
    }
    return it->second.get();
}
std::string refDesc(void* p) {
    if (!p) return "null";
    if (p == &g_thizSentinel) return "thiz";
    if (p == &g_classSentinel) return "class";
    if (p == &g_viewSentinel) return "view";
    if (p == &g_utilSentinel) return "util";
    FakeObj* o = findObj(p);
    if (!o) return "BADREF";
    return "#" + std::to_string(o->id) + ":" + esc(o->utf);
}
void resetFake() {
    g_log.clear();
    g_events.clear();
    g_revOnly.clear();
    g_pool.clear();
    g_nextId = 1;
    g_iIdx = g_bIdx = g_fIdx = g_sIdx = 0;
}
int nextInt() {
    return g_iIdx < presetState().ints.size()
               ? presetState().ints[g_iIdx++]
               : presetState().retInt;
}
int nextBool() {
    return g_bIdx < presetState().bools.size()
               ? presetState().bools[g_bIdx++]
               : presetState().retBool;
}
float nextFloat() {
    return g_fIdx < presetState().floats.size()
               ? presetState().floats[g_fIdx++]
               : presetState().retFloat;
}
std::string f32bits(float v) {
    uint32_t bits;
    std::memcpy(&bits, &v, 4);
    char buf[32];
    std::snprintf(buf, sizeof buf, "f32:%08x", bits);
    return buf;
}

void* fvFindClass(void*, const char* name) {
    std::string s = std::string("FindClass ") +
                    esc(name ? name : "(null)");
    if (presetState().findClassNull) {
        g_log.push_back(s + " ret=null");
        return nullptr;
    }
    g_log.push_back(s + " ret=class");
    return &g_classSentinel;
}
void* fvGetMethodID(void*, void* cls, const char* name,
                    const char* sig) {
    std::string s = "GetMethodID " + refDesc(cls) + " " +
                    (name ? name : "(null)") + " " +
                    (sig ? sig : "(null)");
    if (presetState().getMethodIdNull) {
        g_log.push_back(s + " ret=null");
        return nullptr;
    }
    g_log.push_back(s);
    return methodSentinel(name ? name : "", sig ? sig : "");
}
void* fvNewGlobalRef(void*, void* obj) {
    g_log.push_back("NewGlobalRef " + refDesc(obj));
    return obj;
}
void fvDeleteLocalRef(void*, void* obj) {
    g_log.push_back("DeleteLocalRef " + refDesc(obj));
}
void* fvNewStringUTF(void*, const char* s) {
    FakeObj* o = newObj(s ? s : "");
    g_log.push_back("NewStringUTF " +
                    (s ? esc(s) : std::string("(null)")) +
                    " -> #" + std::to_string(o->id));
    return o;
}
const char* fvGetStringUTFChars(void*, void* str,
                                unsigned char* isCopy) {
    FakeObj* o = findObj(str);
    g_log.push_back("GetStringUTFChars " + refDesc(str) +
                    (isCopy ? " isCopy=ptr" : " isCopy=null"));
    if (isCopy) *isCopy = 1;
    return o ? o->utf.c_str() : "";
}
void fvReleaseStringUTFChars(void*, void* str,
                             const char* chars) {
    FakeObj* o = findObj(str);
    bool same = o && chars == o->utf.c_str();
    g_log.push_back("ReleaseStringUTFChars " + refDesc(str) +
                    (same ? " chars=same" : " chars=BAD"));
}
unsigned char fvExceptionCheck(void*) {
    g_log.push_back(std::string("ExceptionCheck ret=") +
                    (presetState().exception ? "1" : "0"));
    return presetState().exception ? 1 : 0;
}
void fvExceptionDescribe(void*) {
    g_log.push_back("ExceptionDescribe");
}
void fvExceptionClear(void*) {
    g_log.push_back("ExceptionClear");
}

// Baca argumen varargs menurut sig. FileRename sig
// (String,String,I)Z tapi int ketiga sampah: hanya 2
// argumen pertama dibaca (quirk TERAMATI).
std::string logCall(const char* kind, void* thiz, void* mid,
                    va_list ap) {
    Method* m = findMethod(mid);
    std::string s = kind;
    s += " thiz=" + refDesc(thiz) + " mid=" +
         (m ? m->name + m->sig : std::string("null")) +
         " args=[";
    std::vector<char> params;
    if (m) {
        const std::string& sig = m->sig;
        size_t i = sig.find('('), j = sig.find(')');
        if (i != std::string::npos && j != std::string::npos) {
            for (size_t k = i + 1; k < j;) {
                char t = sig[k];
                params.push_back(t);
                if (t == 'L') {
                    while (k < j && sig[k] != ';') ++k;
                    ++k;
                } else if (t == '[') {
                    ++k;
                    if (k < j && sig[k] == 'L') {
                        while (k < j && sig[k] != ';') ++k;
                        ++k;
                    } else {
                        ++k;
                    }
                } else {
                    ++k;
                }
            }
        }
        if (m->name == "FileRename" && params.size() > 2)
            params.resize(2);
    }
    bool first = true;
    for (char t : params) {
        if (!first) s += ",";
        first = false;
        if (t == 'L' || t == '[') {
            s += refDesc(va_arg(ap, void*));
        } else if (t == 'F' || t == 'D') {
            double d = va_arg(ap, double);
            uint64_t bits;
            std::memcpy(&bits, &d, 8);
            char buf[32];
            std::snprintf(buf, sizeof buf, "f64:%016llx",
                          static_cast<unsigned long long>(bits));
            s += buf;
        } else if (t == 'J') {
            s += std::to_string(va_arg(ap, long long));
        } else {
            s += std::to_string(va_arg(ap, int));
        }
    }
    s += "]";
    return s;
}
void* callObjectResult(const std::string& s) {
    if (presetState().retNull) {
        g_log.push_back(s + " ret=null");
        return nullptr;
    }
    std::string utf = g_sIdx < presetState().strings.size()
                          ? presetState().strings[g_sIdx++]
                          : presetState().retString;
    FakeObj* o = newObj(utf);
    g_log.push_back(s + " ret=" + refDesc(o));
    return o;
}
void fvCallVoidMethodV(void*, void* thiz, void* mid,
                       va_list ap) {
    g_log.push_back(logCall("CallVoid", thiz, mid, ap));
}
unsigned char fvCallBooleanMethodV(void*, void* thiz,
                                   void* mid, va_list ap) {
    std::string s = logCall("CallBoolean", thiz, mid, ap);
    int r = nextBool();
    s += " ret=" + std::to_string(r);
    g_log.push_back(s);
    return static_cast<unsigned char>(r);
}
int fvCallIntMethodV(void*, void* thiz, void* mid,
                     va_list ap) {
    std::string s = logCall("CallInt", thiz, mid, ap);
    int r = nextInt();
    s += " ret=" + std::to_string(r);
    g_log.push_back(s);
    return r;
}
float fvCallFloatMethodV(void*, void* thiz, void* mid,
                         va_list ap) {
    std::string s = logCall("CallFloat", thiz, mid, ap);
    float r = nextFloat();
    s += " ret=" + f32bits(r);
    g_log.push_back(s);
    return r;
}
void* fvCallObjectMethodV(void*, void* thiz, void* mid,
                          va_list ap) {
    return callObjectResult(
        logCall("CallObject", thiz, mid, ap));
}
void* fvCallStaticObjectMethodV(void*, void* cls, void* mid,
                                va_list ap) {
    std::string s = logCall("CallStaticObject", cls, mid, ap);
    g_log.push_back(s + " ret=util");
    return &g_utilSentinel;
}

struct FakeVmEnv {
    void* envTable[234];
    void* vmTable[8];
    void* envPtr;
    void* vmPtr;
    FakeVmEnv() {
        std::memset(envTable, 0, sizeof envTable);
        std::memset(vmTable, 0, sizeof vmTable);
        envTable[6] = reinterpret_cast<void*>(&fvFindClass);
        envTable[16] =
            reinterpret_cast<void*>(&fvExceptionDescribe);
        envTable[17] =
            reinterpret_cast<void*>(&fvExceptionClear);
        envTable[21] =
            reinterpret_cast<void*>(&fvNewGlobalRef);
        envTable[23] =
            reinterpret_cast<void*>(&fvDeleteLocalRef);
        envTable[33] =
            reinterpret_cast<void*>(&fvGetMethodID);
        envTable[35] =
            reinterpret_cast<void*>(&fvCallObjectMethodV);
        envTable[38] =
            reinterpret_cast<void*>(&fvCallBooleanMethodV);
        envTable[50] =
            reinterpret_cast<void*>(&fvCallIntMethodV);
        envTable[56] =
            reinterpret_cast<void*>(&fvCallFloatMethodV);
        envTable[62] =
            reinterpret_cast<void*>(&fvCallVoidMethodV);
        envTable[113] =
            reinterpret_cast<void*>(&fvGetMethodID);
        envTable[114] = reinterpret_cast<void*>(
            &fvCallStaticObjectMethodV);
        envTable[167] =
            reinterpret_cast<void*>(&fvNewStringUTF);
        envTable[169] =
            reinterpret_cast<void*>(&fvGetStringUTFChars);
        envTable[170] =
            reinterpret_cast<void*>(&fvReleaseStringUTFChars);
        envTable[228] =
            reinterpret_cast<void*>(&fvExceptionCheck);
        vmTable[4] = reinterpret_cast<void*>(&attach);
        vmTable[5] = reinterpret_cast<void*>(&detach);
        vmTable[6] = reinterpret_cast<void*>(&getEnv);
        envPtr = envTable;
        vmPtr = vmTable;
    }
    static int attach(void*, void** env, void*) {
        g_log.push_back("AttachCurrentThread rc=" +
                        std::to_string(presetState().attachRc));
        *env = presetState().attachRc == 0
                   ? static_cast<void*>(&instance().envPtr)
                   : nullptr;
        return presetState().attachRc;
    }
    static int detach(void*) {
        g_log.push_back("DetachCurrentThread");
        return 0;
    }
    static int getEnv(void*, void** env, int version) {
        g_log.push_back("GetEnv " + std::to_string(version));
        *env = &instance().envPtr;
        return 0;
    }
    static FakeVmEnv& instance() {
        static FakeVmEnv v;
        return v;
    }
};

// ------------------------------------------- L41 host hook mirror
// Urutan field persis L41HostHooks (L41AndSystemInput.h);
// tipe pointer diganti void* (ABI sama, preseden wave35).
struct CallArgs {
    long long i[10]{};
    double d = 0.0;
    void* obj = nullptr;
};
struct HostHooks {
    std::function<void*()> currentEnv;
    std::function<void(int, void*)> libInputEvent;
    std::function<void(int, void*)> osApplicationEvent;
    std::function<int(void*, void*, void*, const CallArgs&)>
        callInt;
    std::function<float(void*, void*, void*, const CallArgs&)>
        callFloat;
    std::function<unsigned char(void*, void*, void*,
                                const CallArgs&)>
        callBoolean;
    std::function<void*(void*, void*, void*, const CallArgs&)>
        callObject;
    std::function<void(void*, void*, void*, const CallArgs&)>
        callVoid;
    std::function<int(int, const char*, const char*,
                      const char*)>
        logPrint;
    std::function<void(void*, bool)> nvGetSystemCapabilities;
    std::function<int(const char*, void**)> zipFindFromStorage;
};

std::string hookArgs(const std::string& name,
                     const CallArgs& a) {
    auto num = [](long long v) { return std::to_string(v); };
    if (name == "GetGamepadType" ||
        name == "GetGamepadButtons" ||
        name == "ShowKeyboard" ||
        name == "GetAndroidBuildinfo" ||
        name == "GetDeviceInfo" ||
        name == "setProcessPositionEvents")
        return num(a.i[0]);
    if (name == "GetGamepadAxis")
        return num(a.i[0]) + "," + num(a.i[1]);
    if (name == "GetGamepadTrack")
        return num(a.i[0]) + "," + num(a.i[1]) + "," +
               num(a.i[2]);
    if (name == "IsKeyboardShown" ||
        name == "GetDeviceType" ||
        name == "OBFU_GetDeviceID" || name == "isTV")
        return "";
    return "HOOK-UNKNOWN:" + name;
}
std::string hookLog(const char* kind, void* thiz, void* mid,
                    const CallArgs& a) {
    Method* m = findMethod(mid);
    return std::string(kind) + " thiz=" + refDesc(thiz) +
           " mid=" +
           (m ? m->name + m->sig : std::string("null")) +
           " args=[" + (m ? hookArgs(m->name, a)
                           : std::string("HOOK-NOMID")) +
           "]";
}

void installHooks(HostHooks& h) {
    h.currentEnv = []() -> void* {
        return &FakeVmEnv::instance().envPtr;
    };
    h.libInputEvent = [](int t, void* p) {
        const int* ev = static_cast<const int*>(p);
        g_events.push_back(
            "LibEvent " + std::to_string(t) + " [" +
            std::to_string(ev[0]) + "," +
            std::to_string(ev[1]) + "," +
            std::to_string(ev[2]) + "]");
    };
    h.osApplicationEvent = [](int t, void* p) {
        const int* ev = static_cast<const int*>(p);
        std::string s =
            "AppEvent " + std::to_string(t) + " [";
        if (t == 5)
            s += std::to_string(ev[0]) + "," +
                 std::to_string(ev[1]) + "," +
                 std::to_string(ev[2]);
        else if (t == 10)
            s += std::to_string(ev[0]);
        g_events.push_back(s + "]");
    };
    h.callInt = [](void*, void* thiz, void* mid,
                   const CallArgs& a) {
        std::string s = hookLog("CallInt", thiz, mid, a);
        int r = nextInt();
        s += " ret=" + std::to_string(r);
        g_log.push_back(s);
        return r;
    };
    h.callFloat = [](void*, void* thiz, void* mid,
                      const CallArgs& a) {
        std::string s = hookLog("CallFloat", thiz, mid, a);
        float r = nextFloat();
        s += " ret=" + f32bits(r);
        g_log.push_back(s);
        return r;
    };
    h.callBoolean = [](void*, void* thiz, void* mid,
                       const CallArgs& a) {
        std::string s = hookLog("CallBoolean", thiz, mid, a);
        int r = nextBool();
        s += " ret=" + std::to_string(r);
        g_log.push_back(s);
        return static_cast<unsigned char>(r);
    };
    h.callObject = [](void*, void* thiz, void* mid,
                      const CallArgs& a) -> void* {
        return callObjectResult(
            hookLog("CallObject", thiz, mid, a));
    };
    h.callVoid = [](void*, void* thiz, void* mid,
                    const CallArgs& a) {
        g_log.push_back(hookLog("CallVoid", thiz, mid, a));
    };
    h.logPrint = [](int prio, const char* tag,
                    const char* fmt, const char* arg) {
        g_revOnly.push_back(
            "logPrint " + std::to_string(prio) + " " +
            (tag ? tag : "(null)") + " " +
            (fmt ? fmt : "(null)") + " " +
            (arg ? arg : "(null)"));
        return 0;
    };
    h.nvGetSystemCapabilities = [](void* caps, bool) {
        // AND_SystemInitialize tidak diklaim; hook hanya
        // penjaga agar caps rev tidak sampah bila terpanggil.
        std::memset(caps, 0, 3);
        g_revOnly.push_back("nvGetSystemCapabilities");
    };
    h.zipFindFromStorage = [](const char*, void** out) {
        *out = nullptr;
        return -1;
    };
}

// ------------------------------------------------------- fixture
// Antrean pendingChanges orig: ButtonContainer<16> stride
// 0x188, pendingChanges OSArray di +0x58, systemX/Y di
// +0x4C/+0x50 (layout L43LibInputZip.h). Change 0x20:
// button+0, state+4, x+8, y+12, timeStamp+16, force+24.
struct ChangeCraft {
    int button, state, x, y;
    double ts;
    float force;
    int pad;
};
ChangeCraft g_pending[4][64];
struct Sides {
    int* gpType[2] = {};
    int* gpMask[2] = {};
    float* gpAxis[2] = {};
    int* kbVisibleRev = nullptr;
    int* userLang[2] = {};
    char* buildinfo[2] = {}; // [3][256]
    char* deviceId[2] = {};  // [256]
    int* bufferSwaps[2] = {};
    unsigned char* wakeLock[2] = {};
    unsigned char* initGfx[2] = {};
    void** eglCtx[2] = {};
    char* storageRoot[2] = {};
    char* storageBase[2] = {};
    void** threadKey[2] = {};
    char* gamepadsOrig = nullptr;
    bool ok = false;
};

// Slot orig static tak ter-ekspor (batch35 lapis2 wave36:
// empat slot EGL) diambil by-address dari anchor TheCamera
// (dynsym 0xBBA8D0; c.origAt loader hanya alamat ledger
// fungsi, bukan data -- preseden wave23).
void** origAtData(dt::Ctx& c, unsigned addr) {
    unsigned char* anchor = c.orig<unsigned char*>("TheCamera");
    return anchor ? reinterpret_cast<void**>(anchor - 0xBBA8D0 +
                                             addr)
                  : nullptr;
}
bool seedSlot(dt::Ctx& c, const char* origName,
              const char* revMangled, const char* method,
              const char* sig, unsigned origAddr = 0) {
    void* sentinel = methodSentinel(method, sig);
    void** o = origAddr ? origAtData(c, origAddr)
                        : c.orig<void**>(origName);
    if (!o) {
        c.check(false, origName);
        return false;
    }
    *o = sentinel;
    bool anyRev = false;
    void** rPlain = c.rev<void**>(origName);
    if (rPlain) {
        *rPlain = sentinel;
        anyRev = true;
    }
    if (revMangled) {
        void** r = c.rev<void**>(revMangled);
        if (r) {
            *r = sentinel;
            anyRev = true;
        }
    }
    if (!anyRev) {
        c.check(false, origName);
        return false;
    }
    return true;
}
// Global per sisi: orig plain wajib; rev plain (storage
// rev_s_*/rev_<plain>, batch35 lapis2 wave36) didahulukan,
// rev mangled kandidat cadangan. ELF libdtrev: global di
// bawah hanya punya salinan plain, bukan mangled.
template <typename T>
bool seedGlobal(dt::Ctx& c, const char* plain,
                const char* revMangled, T*& o, T*& r) {
    o = c.orig<T*>(plain);
    r = c.rev<T*>(plain);
    if (!r) r = c.rev<T*>(revMangled);
    if (!o || !r) {
        c.check(false, plain);
        return false;
    }
    return true;
}

bool setup(dt::Ctx& c, Sides& s) {
    using InitFn = void (*)(void*);
    using EnvFn = void* (*)();
    InitFn oThreadInit, rThreadInit;
    EnvFn oEnv, rEnv;
    if (!c.pair("_Z12NVThreadInitP7_JavaVM", oThreadInit,
                rThreadInit))
        return false;
    if (!c.pair("_Z24NVThreadGetCurrentJNIEnvv", oEnv, rEnv))
        return false;
    FakeVmEnv& fv = FakeVmEnv::instance();
    oThreadInit(&fv.vmPtr);
    rThreadInit(&fv.vmPtr);

    struct Slot {
        const char* orig;
        const char* revMangled;
        const char* method;
        const char* sig;
        unsigned origAddr = 0; // orig static by-address
    };
    static const Slot kSlots[] = {
        {"s_getGamepadType", "_Z16s_getGamepadType",
         "GetGamepadType", "(I)I"},
        {"s_getGamepadButtons", "_Z19s_getGamepadButtons",
         "GetGamepadButtons", "(I)I"},
        {"s_getGamepadAxis", "_Z16s_getGamepadAxis",
         "GetGamepadAxis", "(II)F"},
        {"s_getGamepadTrack", "_Z17s_getGamepadTrack",
         "GetGamepadTrack", "(III)I"},
        {"s_ShowKeyboard", "_Z14s_ShowKeyboard",
         "ShowKeyboard", "(I)V"},
        {"s_IsKeyboardShown", "_Z17s_IsKeyboardShown",
         "IsKeyboardShown", "()Z"},
        {"s_GetDeviceType", "_Z15s_GetDeviceType",
         "GetDeviceType", "()I"},
        {"s_GetAndroidBuildinfo",
         "_Z21s_GetAndroidBuildinfo", "GetAndroidBuildinfo",
         "(I)Ljava/lang/String;"},
        {"s_GetDeviceInfo", "_Z15s_GetDeviceInfo",
         "GetDeviceInfo", "(I)I"},
        {"s_GetDeviceID", "_Z13s_GetDeviceID",
         "OBFU_GetDeviceID", "()Ljava/lang/String;"},
        {"s_IsTV", "_Z6s_IsTV", "isTV", "()Z"},
        {"s_GetDeviceLocale", "_Z17s_GetDeviceLocale",
         "GetDeviceLocale", "()I"},
        {"s_DeleteFile", "_Z12s_DeleteFile", "DeleteFile",
         "(Ljava/lang/String;)Z"},
        {"s_FileRename", "_Z12s_FileRename", "FileRename",
         "(Ljava/lang/String;Ljava/lang/String;I)Z"},
        {"s_FileGetArchiveName", "_Z20s_FileGetArchiveName",
         "FileGetArchiveName", "(I)Ljava/lang/String;"},
        {"s_initEGL", "_Z9s_initEGL", "InitEGLAndGLES2",
         "(I)Z", 0x8B79B0},
        {"s_makeCurrent", "_Z13s_makeCurrent", "makeCurrent",
         "()Z", 0x8B79B8},
        {"s_unMakeCurrent", "_Z15s_unMakeCurrent",
         "unMakeCurrent", "()Z", 0x8B79C0},
        {"s_swap", "_Z6s_swap", "swapBuffers", "()Z",
         0x8B79C8},
        {"s_ScreenSetWakeLock", "_Z19s_ScreenSetWakeLock",
         "ScreenSetWakeLock", "(Z)V"},
    };
    for (const Slot& slot : kSlots)
        if (!seedSlot(c, slot.orig, slot.revMangled,
                      slot.method, slot.sig, slot.origAddr))
            return false;

    // thiz: orig static 0x8B60C0 by-address + semua salinan
    // rev yang ada.
    void** oThiz = origAtData(c, 0x8B60C0);
    if (!oThiz) {
        c.check(false, "w36 orig s_event_globalThiz");
        return false;
    }
    *oThiz = &g_thizSentinel;
    const char* kRevThiz[] = {"s_event_globalThiz",
                              "_Z18s_event_globalThiz",
                              "_Z22L41_s_event_globalThiz",
                              "_Z22L42_s_event_globalThiz"};
    for (const char* name : kRevThiz) {
        void** t = c.rev<void**>(name);
        if (t) *t = &g_thizSentinel;
    }

    if (!seedGlobal(c, "lastGamepadType",
                    "_Z15lastGamepadType", s.gpType[0],
                    s.gpType[1]))
        return false;
    if (!seedGlobal(c, "lastGamepadMask",
                    "_Z15lastGamepadMask", s.gpMask[0],
                    s.gpMask[1]))
        return false;
    if (!seedGlobal(c, "lastGamepadAxis",
                    "_Z15lastGamepadAxis", s.gpAxis[0],
                    s.gpAxis[1]))
        return false;
    if (!seedGlobal(c, "userSelectedLanguage",
                    "_Z20userSelectedLanguage", s.userLang[0],
                    s.userLang[1]))
        return false;
    if (!seedGlobal(c, "staticBuildinfo",
                    "_Z15staticBuildinfo", s.buildinfo[0],
                    s.buildinfo[1]))
        return false;
    if (!seedGlobal(c, "staticDeviceID", "_Z14staticDeviceID",
                    s.deviceId[0], s.deviceId[1]))
        return false;
    if (!seedGlobal(c, "AND_bufferSwaps", "_Z15AND_bufferSwaps",
                    s.bufferSwaps[0], s.bufferSwaps[1]))
        return false;
    if (!seedGlobal(c, "curWakeLock", "_Z11curWakeLock",
                    s.wakeLock[0], s.wakeLock[1]))
        return false;
    if (!seedGlobal(c, "IsInitGraphics", "_Z14IsInitGraphics",
                    s.initGfx[0], s.initGfx[1]))
        return false;
    if (!seedGlobal(c, "AndroidEGLContext",
                    "_Z17AndroidEGLContext", s.eglCtx[0],
                    s.eglCtx[1]))
        return false;
    if (!seedGlobal(c, "StorageRootBuffer",
                    "_Z17StorageRootBuffer", s.storageRoot[0],
                    s.storageRoot[1]))
        return false;
    if (!seedGlobal(c, "StorageBaseRootBuffer",
                    "_Z21StorageBaseRootBuffer",
                    s.storageBase[0], s.storageBase[1]))
        return false;
    if (!seedGlobal(c, "ANDThreadStorageKey",
                    "_Z19ANDThreadStorageKey", s.threadKey[0],
                    s.threadKey[1]))
        return false;
    // batch36: storage rev plain rev_L41_KeyboardWasVisible,
    // salinan mangled hilang di libdtrev.
    s.kbVisibleRev = c.rev<int*>("L41_KeyboardWasVisible");
    if (!s.kbVisibleRev)
        s.kbVisibleRev = c.rev<int*>("_Z22L41_KeyboardWasVisible");
    s.gamepadsOrig = c.orig<char*>("gamepads");
    if (!s.kbVisibleRev || !s.gamepadsOrig) {
        c.check(false, "w36 kbVisible/gamepads tidak ada");
        return false;
    }
    // Antrean tombol orig: buffer adapter per pad.
    for (int pad = 0; pad < 4; ++pad) {
        char* cont = s.gamepadsOrig + pad * 0x188;
        *reinterpret_cast<int*>(cont + 0x4C) = 111 + pad;
        *reinterpret_cast<int*>(cont + 0x50) = 222 + pad;
        *reinterpret_cast<uint32_t*>(cont + 0x58) = 64;
        *reinterpret_cast<uint32_t*>(cont + 0x5C) = 0;
        *reinterpret_cast<void**>(cont + 0x60) = g_pending[pad];
    }

    using HostFn = HostHooks& (*)();
    HostFn rHost = c.rev<HostFn>("_Z7L41Hostv");
    if (!rHost) {
        c.check(false, "w36 rev L41Host tidak ter-resolve");
        return false;
    }
    installHooks(rHost());

    resetFake();
    presetState() = Preset{};
    void* eo = oEnv();
    resetFake();
    void* er = rEnv();
    c.check(eo == &fv.envPtr && er == &fv.envPtr,
            "w36 env kedua sisi = fake env");
    s.ok = true;
    return true;
}

struct Outcome {
    std::vector<std::string> log;
    std::vector<std::string> events;
    std::vector<std::string> revOnly;
    std::string ret;
};
template <typename F>
Outcome runSide(const Preset& preset, F&& f) {
    resetFake();
    presetState() = preset;
    std::string ret = f();
    return {g_log, g_events, g_revOnly, ret};
}
void compare(dt::Ctx& c, const Outcome& o, const Outcome& r,
             const char* what) {
    if (o.ret != r.ret)
        c.check(false, (std::string(what) + " ret orig=" +
                        o.ret + " rev=" + r.ret)
                           .c_str());
    if (o.log != r.log) {
        size_t i = 0;
        while (i < o.log.size() && i < r.log.size() &&
               o.log[i] == r.log[i])
            ++i;
        std::string msg =
            std::string(what) + " log beda @" +
            std::to_string(i) + " orig=" +
            (i < o.log.size() ? o.log[i] : "<habis>") +
            " rev=" +
            (i < r.log.size() ? r.log[i] : "<habis>");
        c.check(false, msg.c_str());
    } else if (o.ret == r.ret) {
        c.check(true, what);
    }
}
template <typename F>
Outcome compare2(dt::Ctx& c, const Preset& p,
                 const char* what, F&& f) {
    Outcome o = runSide(p, [&] { return f(0); });
    Outcome r = runSide(p, [&] { return f(1); });
    compare(c, o, r, what);
    return r;
}
std::string retBool(bool v) { return v ? "b:1" : "b:0"; }
std::string retInt(int v) { return "i:" + std::to_string(v); }
std::string retStr(const char* s) {
    return s ? "s:" + esc(s) : std::string("null");
}
std::string joinEvents(const std::vector<std::string>& ev) {
    std::string out;
    for (size_t i = 0; i < ev.size(); ++i) {
        if (i) out += ";";
        out += ev[i];
    }
    return out;
}

// ------------------------------------------------------------- cases
DT_TEST(wave36, w36_gamepad, "_Z17AND_GamepadUpdatev",
        "_Z25WarGamepad_GetGamepadTypei",
        "_Z28WarGamepad_GetGamepadButtonsi",
        "_Z25WarGamepad_GetGamepadAxisii",
        "_Z26WarGamepad_GetGamepadTrackiiPiS_",
        "_Z18OS_GamepadTouchpadjjPfS_",
        "_Z35WarGamepad_ProcessTouchpadAsPointerP7_JNIEnvP8_jobjectS2_h") {
    Sides s;
    if (!setup(c, s)) return;
    using VoidFn = void (*)();
    using IntFn = int (*)(int);
    using AxisFn = float (*)(int, int);
    using TrackFn = void (*)(int, int, int*, int*);
    using TouchFn = bool (*)(unsigned, unsigned, float*,
                             float*);
    using ProcFn = bool (*)(void*, void*, void*,
                            unsigned char);
    VoidFn update[2];
    IntFn getType[2], getButtons[2];
    AxisFn getAxis[2];
    TrackFn getTrack[2];
    TouchFn touchpad[2];
    ProcFn process[2];
    PAIR("_Z17AND_GamepadUpdatev", update[0], update[1]);
    PAIR("_Z25WarGamepad_GetGamepadTypei", getType[0],
         getType[1]);
    PAIR("_Z28WarGamepad_GetGamepadButtonsi", getButtons[0],
         getButtons[1]);
    PAIR("_Z25WarGamepad_GetGamepadAxisii", getAxis[0],
         getAxis[1]);
    PAIR("_Z26WarGamepad_GetGamepadTrackiiPiS_", getTrack[0],
         getTrack[1]);
    PAIR("_Z18OS_GamepadTouchpadjjPfS_", touchpad[0],
         touchpad[1]);
    PAIR("_Z35WarGamepad_ProcessTouchpadAsPointerP7_JNIEnvP8_jobjectS2_h",
         process[0], process[1]);

    auto seedPads = [&](int side, const int type[4],
                        const int mask[4]) {
        for (int i = 0; i < 4; ++i) {
            s.gpType[side][i] = type[i];
            s.gpMask[side][i] = mask[i];
            for (int a = 0; a < 6; ++a)
                s.gpAxis[side][i * 6 + a] = -9.0f;
        }
        if (side == 0)
            for (int pad = 0; pad < 4; ++pad)
                *reinterpret_cast<uint32_t*>(
                    s.gamepadsOrig + pad * 0x188 + 0x5C) = 0;
    };
    auto probePads = [&](int side) {
        std::string out = "type=[";
        for (int i = 0; i < 4; ++i) {
            if (i) out += ",";
            out += std::to_string(s.gpType[side][i]);
        }
        out += "] mask=[";
        for (int i = 0; i < 4; ++i) {
            if (i) out += ",";
            out += std::to_string(s.gpMask[side][i]);
        }
        out += "] axis=[";
        for (int i = 0; i < 24; ++i) {
            if (i) out += ",";
            out += f32bits(s.gpAxis[side][i]);
        }
        return out + "]";
    };
    // Event tombol orig dari pendingChanges (state down=2,
    // up=0); rev dari hook LibEvent 6/7 yang ditransformasi
    // ke format sama (x/y = systemX/Y seed per pad).
    auto pendingProbe = [&]() {
        std::string out = "btn=[";
        bool first = true;
        for (int pad = 0; pad < 4; ++pad) {
            char* cont = s.gamepadsOrig + pad * 0x188;
            uint32_t n =
                *reinterpret_cast<uint32_t*>(cont + 0x5C);
            for (uint32_t i = 0; i < n && i < 64; ++i) {
                const ChangeCraft& ch = g_pending[pad][i];
                if (!first) out += ",";
                first = false;
                out += std::to_string(pad) + ":" +
                       std::to_string(ch.button) + ":" +
                       std::to_string(ch.state) + ":" +
                       std::to_string(ch.x) + ":" +
                       std::to_string(ch.y) + ":" +
                       f32bits(ch.force);
            }
        }
        return out + "]";
    };

    struct Var {
        const char* name;
        int type[4];
        int mask[4];
        std::vector<int> ints;
        std::vector<float> floats;
        const char* appModel; // AppEvent rev yang diharapkan
    };
    const Var vars[] = {
        {"semua disconnect", {-1, 0, 0, 0}, {0, 0, 0, 0},
         {-1}, {}, ""},
        {"connect+disconnect",
         {-1, -1, 5, 0},
         {0, 0, 0, 0},
         {1, 1, 5, 2, 2, 0, -1, -1},
         {0.5f, -0.5f, 1.0f, 0.0f, 2.5f, -2.5f, 0.25f,
          0.75f, -1.0f, 3.0f, -3.0f, 0.125f},
         "AppEvent 5 [0,1,1];AppEvent 5 [0,2,1];"
         "AppEvent 5 [0,5,0]"},
        {"button diff",
         {1, 2, -1, 0},
         {0xFFFF, 0x0001, 0, 0},
         {1, 0x0F0F, 2, 0x0003, -1},
         {1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, -1.0f,
          -1.0f, -1.0f, -1.0f, -1.0f, -1.0f},
         ""},
        {"connect lalu break",
         {0, 0, 0, 0},
         {0, 0, 0, 0},
         {3, 3, 1 << 15, -1, -1},
         {0.0f, 0.5f, 1.5f, -0.5f, -1.5f, 2.0f},
         "AppEvent 5 [0,3,1];AppEvent 5 [0,0,0]"},
    };
    for (const Var& v : vars) {
        Preset p;
        p.ints = v.ints;
        p.floats = v.floats;
        Outcome r = compare2(
            c, p, v.name, [&](int side) {
                seedPads(side, v.type, v.mask);
                update[side]();
                std::string btn;
                if (side == 0) {
                    btn = pendingProbe();
                } else {
                    // Transformasi hook rev -> format orig.
                    btn = "btn=[";
                    bool first = true;
                    for (const std::string& e : g_events) {
                        int t = 0, pad = 0, ty = 0, b = 0;
                        if (std::sscanf(e.c_str(),
                                        "LibEvent %d [%d,%d,%d]",
                                        &t, &pad, &ty,
                                        &b) != 4)
                            continue;
                        if (!first) btn += ",";
                        first = false;
                        btn += std::to_string(pad) + ":" +
                               std::to_string(b) + ":" +
                               std::to_string(t == 6 ? 2 : 0) +
                               ":" +
                               std::to_string(111 + pad) +
                               ":" +
                               std::to_string(222 + pad) +
                               ":" + f32bits(0.0f);
                    }
                    btn += "]";
                }
                return probePads(side) + " " + btn;
            });
        // Model-check payload AppEvent rev (orig default
        // no-op, tidak teramati langsung).
        std::vector<std::string> app;
        for (const std::string& e : r.events)
            if (e.rfind("AppEvent", 0) == 0) app.push_back(e);
        c.check(joinEvents(app) == v.appModel,
                (std::string(v.name) + " AppEvent model rev=" +
                 joinEvents(app))
                    .c_str());
    }

    // Getter WarGamepad + touchpad langsung.
    {
        Preset p;
        p.ints = {7, -3, 0x1234, 40, -2, 0, 5, 0, 9};
        p.floats = {0.75f, -1.25f};
        compare2(c, p, "WarGamepad getter+track",
                 [&](int side) {
                     std::string out =
                         retInt(getType[side](0)) + " " +
                         retInt(getType[side](3)) + " " +
                         retInt(getButtons[side](1)) + " " +
                         f32bits(getAxis[side](2, 5)) + " " +
                         f32bits(getAxis[side](0, 0));
                     int x = -77, y = -88;
                     getTrack[side](1, 0, &x, &y);
                     out += " track=" + std::to_string(x) +
                            "," + std::to_string(y);
                     getTrack[side](1, 1, &x, &y);
                     out += " track2=" + std::to_string(x) +
                            "," + std::to_string(y);
                     return out;
                 });
    }
    {
        // Touchpad: hanya tipe 1, track 0/1, hasil
        // x!=0 && iy!=0 tanpa normalisasi.
        struct TV {
            int type;
            unsigned track;
            std::vector<int> ints;
        };
        const TV tvs[] = {
            {1, 0, {30, 40}}, {1, 1, {0, 40}},
            {1, 0, {30, 0}},  {2, 0, {}},
            {1, 2, {}},       {-1, 0, {}},
        };
        for (const TV& tv : tvs) {
            Preset p;
            p.ints = tv.ints;
            compare2(c, p, "OS_GamepadTouchpad",
                     [&](int side) {
                         const int type[4] = {tv.type, 0, 0,
                                              0};
                         const int mask[4] = {0, 0, 0, 0};
                         seedPads(side, type, mask);
                         float x = -1.5f, y = -2.5f;
                         bool r = touchpad[side](0, tv.track,
                                                 &x, &y);
                         return retBool(r) + " x=" +
                                f32bits(x) + " y=" +
                                f32bits(y);
                     });
        }
    }
    {
        // ProcessTouchpadAsPointer: FindClass/GetMethodID/
        // CallVoid/ExceptionCheck cabang-cabangnya.
        struct PV {
            const char* name;
            bool findClassNull;
            bool getMethodIdNull;
            bool exception;
            unsigned char flag;
            int revLogs;
        };
        const PV pvs[] = {
            {"process ok", false, false, false, 1, 0},
            {"process flag 0", false, false, false, 0, 0},
            {"process flag 255", false, false, false, 255, 0},
            {"process class null", true, false, false, 1, 0},
            {"process mid null", false, true, false, 1, 0},
            {"process mid null+exc", false, true, true, 1, 1},
            {"process call exc", false, false, true, 1, 1},
        };
        for (const PV& pv : pvs) {
            Preset p;
            p.findClassNull = pv.findClassNull;
            p.getMethodIdNull = pv.getMethodIdNull;
            p.exception = pv.exception;
            Outcome r = compare2(
                c, p, pv.name, [&](int side) {
                    bool ret = process[side](
                        &FakeVmEnv::instance().envPtr,
                        &g_thizSentinel, &g_viewSentinel,
                        pv.flag);
                    return retBool(ret);
                });
            c.check(static_cast<int>(r.revOnly.size()) ==
                        pv.revLogs,
                    (std::string(pv.name) +
                     " logPrint rev model")
                        .c_str());
        }
    }
}

DT_TEST(wave36, w36_keyboard_language,
        "_Z18OS_KeyboardRequesti",
        "_Z24OS_KeyboardIsSoftVisiblev",
        "_Z23OS_LanguageUserSelectedv") {
    Sides s;
    if (!setup(c, s)) return;
    using ReqFn = void (*)(int);
    using VisFn = bool (*)();
    using LangFn = int (*)();
    ReqFn request[2];
    VisFn visible[2];
    LangFn language[2];
    PAIR("_Z18OS_KeyboardRequesti", request[0], request[1]);
    PAIR("_Z24OS_KeyboardIsSoftVisiblev", visible[0],
         visible[1]);
    PAIR("_Z23OS_LanguageUserSelectedv", language[0],
         language[1]);

    // Skrip pertama: KeyboardWasVisible awal fork = 0,
    // payload AppEvent rev bisa di-model-check penuh.
    {
        Preset p;
        p.bools = {0, 1, 1, 0, 2, 0};
        Outcome r = compare2(
            c, p, "keyboard skrip 1", [&](int side) {
                if (side == 1) *s.kbVisibleRev = 0;
                std::string out;
                request[side](1); // shown 0 -> Show(1)
                out += "a";
                request[side](1); // shown 1 -> diam
                out += "b";
                out += retBool(visible[side]()); // shown 1
                out += retBool(visible[side]()); // shown 0
                request[side](0); // shown 2 -> was 1 != 0
                out += "c";
                request[side](0); // shown 0 -> diam
                out += "d";
                if (side == 1)
                    out += " kb=" +
                           std::to_string(*s.kbVisibleRev);
                else
                    out += " kb=0"; // model: was terakhir 0
                return out;
            });
        // Model AppEvent rev: Request(1) was=0 -> [0];
        // Visible 1->0 notify [0]; Request(0) shown=2:
        // was=1 -> AppEvent [1], stored=1; Request(0)
        // shown=0: notify stored=1 -> [0], stored=0.
        c.check(joinEvents(r.events) ==
                    "AppEvent 10 [0];AppEvent 10 [0];"
                    "AppEvent 10 [1];AppEvent 10 [0]",
                ("keyboard AppEvent model rev=" +
                 joinEvents(r.events))
                    .c_str());
    }
    {
        // Skrip lanjutan: hanya log JNI + return (stored
        // orig _ZL tidak bisa di-reset antar-skrip).
        Preset p;
        p.bools = {255, 0, 1, 0};
        compare2(c, p, "keyboard skrip 2", [&](int side) {
            std::string out;
            out += retBool(visible[side]()); // 255 -> true
            request[side](2); // shown 0, was 0 != 2
            out += "x";
            request[side](1); // shown 1, was 1 == 1
            out += "y";
            out += retBool(visible[side]()); // 0
            return out;
        });
    }
    {
        Preset p;
        p.ints = {-1, 0, 1, 5, 9, 10, 255};
        compare2(c, p, "OS_LanguageUserSelected",
                 [&](int side) {
                     s.userLang[side][0] = -99;
                     std::string out;
                     for (int i = 0; i < 7; ++i) {
                         out += retInt(language[side]()) +
                                "/" +
                                std::to_string(
                                    s.userLang[side][0]) +
                                " ";
                     }
                     return out;
                 });
    }
}

DT_TEST(wave36, w36_system_get, "_Z21OS_SystemGetBuildinfoi",
        "_Z16OS_GetDeviceInfoi",
        "_Z20OS_SystemGetDeviceIDv", "_Z13OS_DeviceIsTVv") {
    Sides s;
    if (!setup(c, s)) return;
    using BuildFn = const char* (*)(int);
    using InfoFn = int (*)(int);
    using IdFn = const char* (*)();
    using TvFn = bool (*)();
    BuildFn buildinfo[2];
    InfoFn deviceInfo[2];
    IdFn deviceId[2];
    TvFn isTv[2];
    PAIR("_Z21OS_SystemGetBuildinfoi", buildinfo[0],
         buildinfo[1]);
    PAIR("_Z16OS_GetDeviceInfoi", deviceInfo[0],
         deviceInfo[1]);
    PAIR("_Z20OS_SystemGetDeviceIDv", deviceId[0],
         deviceId[1]);
    PAIR("_Z13OS_DeviceIsTVv", isTv[0], isTv[1]);

    {
        Preset p;
        p.strings = {"Amazon", "foster_e", "AFTM", ""};
        compare2(c, p, "OS_SystemGetBuildinfo",
                 [&](int side) {
                     for (int i = 0; i < 3; ++i)
                         std::strcpy(s.buildinfo[side] +
                                         i * 256,
                                     "STALE");
                     std::string out;
                     for (int i : {-1, 0, 1, 2, 3, 100}) {
                         out += retStr(buildinfo[side](i)) +
                                " ";
                     }
                     out += "slots=";
                     for (int i = 0; i < 3; ++i)
                         out += esc(s.buildinfo[side] +
                                    i * 256) +
                                ",";
                     return out;
                 });
    }
    {
        Preset p;
        p.ints = {0, 1, -5, 123456};
        p.bools = {0, 1, 2, 255};
        compare2(c, p, "GetDeviceInfo+DeviceIsTV",
                 [&](int side) {
                     std::string out;
                     for (int i : {0, 1, 2, -1})
                         out += retInt(deviceInfo[side](i)) +
                                " ";
                     for (int i = 0; i < 4; ++i)
                         out += retBool(isTv[side]()) + " ";
                     return out;
                 });
    }
    {
        // DeviceID: strncpy 0x80 tanpa NUL paksa; buffer
        // di-seed 'A' penuh agar ekor sesudah 128 teramati.
        Preset p;
        p.strings = {std::string(200, 'x'), "short-id", ""};
        compare2(c, p, "OS_SystemGetDeviceID",
                 [&](int side) {
                     std::string out;
                     for (int i = 0; i < 3; ++i) {
                         std::memset(s.deviceId[side], 'A',
                                     255);
                         s.deviceId[side][255] = '\0';
                         out += retStr(deviceId[side]()) +
                                " ";
                     }
                     return out;
                 });
    }
}

DT_TEST(wave36, w36_egl_screen, "_Z20OS_ThreadMakeCurrentv",
        "_Z22OS_ThreadUnmakeCurrentv",
        "_Z20OS_ScreenSwapBuffersv", "_Z12initGraphicsv",
        "_Z20OS_ScreenSetWakeLockb") {
    Sides s;
    if (!setup(c, s)) return;
    using VoidFn = void (*)();
    using BoolFn = bool (*)();
    using WakeFn = void (*)(bool);
    VoidFn make[2], unmake[2], swap[2];
    BoolFn initGfx[2];
    WakeFn wake[2];
    PAIR("_Z20OS_ThreadMakeCurrentv", make[0], make[1]);
    PAIR("_Z22OS_ThreadUnmakeCurrentv", unmake[0],
         unmake[1]);
    PAIR("_Z20OS_ScreenSwapBuffersv", swap[0], swap[1]);
    PAIR("_Z12initGraphicsv", initGfx[0], initGfx[1]);
    PAIR("_Z20OS_ScreenSetWakeLockb", wake[0], wake[1]);

    // Mutex EGL adapter: layout ANDMutex/pthread_mutex_t
    // offset 0 (preseden wave35 billingMutex).
    alignas(8) static char mutexBuf[0x30];
    static bool mutexInit = false;
    if (!mutexInit) {
        std::memset(mutexBuf, 0, sizeof mutexBuf);
        pthread_mutex_init(
            reinterpret_cast<pthread_mutex_t*>(mutexBuf),
            nullptr);
        mutexInit = true;
    }
    auto seedEgl = [&](int side, bool ctxNull) {
        *s.eglCtx[side] = ctxNull
                              ? nullptr
                              : static_cast<void*>(mutexBuf);
        *s.bufferSwaps[side] = 10;
        *s.wakeLock[side] = 0;
        *s.initGfx[side] = 0;
    };
    auto probeEgl = [&](int side) {
        return "swaps=" +
               std::to_string(*s.bufferSwaps[side]) +
               " wake=" +
               std::to_string(*s.wakeLock[side]) +
               " gfx=" + std::to_string(*s.initGfx[side]) +
               " ctx=" +
               (*s.eglCtx[side] ? "nonnull" : "null");
    };

    {
        Preset p;
        p.bools = {1, 1, 0, 0, 2, 255, 1, 0};
        compare2(c, p, "EGL make/unmake/swap/init",
                 [&](int side) {
                     seedEgl(side, false);
                     std::string out;
                     make[side]();   // bool 1
                     unmake[side](); // bool 1, unlock
                     make[side]();   // bool 0 (log, tetap lock)
                     unmake[side](); // bool 0, unlock
                     swap[side]();   // bool 2
                     swap[side]();   // bool 255
                     out += retBool(initGfx[side]()); // 1
                     out += retBool(initGfx[side]()); // 0
                     return out + " " + probeEgl(side);
                 });
    }
    {
        // initGraphics ctx null: buat mutex sendiri.
        Preset p;
        p.bools = {1};
        compare2(c, p, "initGraphics ctx null",
                 [&](int side) {
                     seedEgl(side, true);
                     std::string out =
                         retBool(initGfx[side]());
                     return out + " " + probeEgl(side);
                 });
    }
    {
        Preset p;
        compare2(c, p, "OS_ScreenSetWakeLock",
                 [&](int side) {
                     seedEgl(side, false);
                     std::string out;
                     for (bool v :
                          {true, true, false, false, true}) {
                         wake[side](v);
                         out += std::to_string(
                                    *s.wakeLock[side]) +
                                ",";
                     }
                     return out + " " + probeEgl(side);
                 });
    }
}

DT_TEST(wave36, w36_file_forward,
        "_Z21OS_FileGetArchiveName13OSFileArchive",
        "_Z13OS_FileDelete14OSFileDataAreaPKc",
        "_Z13OS_FileRename14OSFileDataAreaPKcS1_b") {
    Sides s;
    if (!setup(c, s)) return;
    using ArcFn = const char* (*)(int);
    using DelFn = int (*)(int, const char*);
    using RenFn = int (*)(int, const char*, const char*,
                          bool);
    ArcFn archive[2];
    DelFn del[2];
    RenFn ren[2];
    PAIR("_Z21OS_FileGetArchiveName13OSFileArchive",
         archive[0], archive[1]);
    PAIR("_Z13OS_FileDelete14OSFileDataAreaPKc", del[0],
         del[1]);
    PAIR("_Z13OS_FileRename14OSFileDataAreaPKcS1_b", ren[0],
         ren[1]);

    {
        Preset p;
        p.strings = {"/storage/emulated/Android/data/x.obb",
                     "/storage/android/y.obb", "/plain/z.obb",
                     "rel/Android", ""};
        compare2(c, p, "OS_FileGetArchiveName",
                 [&](int side) {
                     std::string out;
                     for (int a : {0, 1, 2, -1, 7}) {
                         const char* r = archive[side](a);
                         out += retStr(r) + " ";
                         std::free(const_cast<char*>(r));
                     }
                     return out;
                 });
    }
    {
        Preset p;
        p.retNull = true;
        compare2(c, p, "OS_FileGetArchiveName null",
                 [&](int side) {
                     const char* r = archive[side](0);
                     std::string out = retStr(r);
                     std::free(const_cast<char*>(r));
                     return out;
                 });
    }
    {
        Preset p;
        p.bools = {0, 1, 2, 255, 0, 1, 2, 255};
        compare2(c, p, "OS_FileDelete+Rename",
                 [&](int side) {
                     std::string out;
                     // Area diabaikan, hasil Java dibuang,
                     // selalu 0.
                     out += retInt(del[side](0, "a/b.txt")) +
                            " ";
                     out += retInt(del[side](1, "")) + " ";
                     out += retInt(del[side](-1, "x")) +
                            " ";
                     out += retInt(del[side](7, "y z")) +
                            " ";
                     // Rename: ok ? 0 : 3, overwrite
                     // diabaikan.
                     out += retInt(ren[side](0, "old", "new",
                                             true)) +
                            " ";
                     out += retInt(ren[side](1, "old", "new",
                                             false)) +
                            " ";
                     out += retInt(ren[side](2, "", "n",
                                             true)) +
                            " ";
                     out += retInt(ren[side](-1, "o", "",
                                             false));
                     return out;
                 });
    }
}

DT_TEST(wave36, w36_nvutil, "_Z10NvUtilInitv",
        "_Z22NvUtilGetLocalAppValuePciPKc",
        "_Z18NvUtilGetParameterPciPKc",
        "_Z22NvUtilHasLocalAppValuePKc",
        "_Z22NvUtilSetLocalAppValuePKcS0_",
        "_ZL20NvUtilGetStringValueP10_jmethodIDPciPKc",
        "_Z14NVEventAppInitiPPc") {
    Sides s;
    if (!setup(c, s)) return;
    using VoidFn = void (*)();
    using GetFn = void (*)(char*, int, const char*);
    using HasFn = bool (*)(const char*);
    using SetFn = void (*)(const char*, const char*);
    using StrValFn = void (*)(void*, char*, int,
                              const char*);
    using AppInitFn = int (*)(int, char**);
    VoidFn init[2];
    GetFn getLocal[2], getParam[2];
    HasFn has[2];
    SetFn set[2];
    StrValFn strVal[2];
    AppInitFn appInit[2];
    PAIR("_Z10NvUtilInitv", init[0], init[1]);
    PAIR("_Z22NvUtilGetLocalAppValuePciPKc", getLocal[0],
         getLocal[1]);
    PAIR("_Z18NvUtilGetParameterPciPKc", getParam[0],
         getParam[1]);
    PAIR("_Z22NvUtilHasLocalAppValuePKc", has[0], has[1]);
    PAIR("_Z22NvUtilSetLocalAppValuePKcS0_", set[0], set[1]);
    PAIR("_ZL20NvUtilGetStringValueP10_jmethodIDPciPKc",
         strVal[0], strVal[1]);
    PAIR("_Z14NVEventAppInitiPPc", appInit[0], appInit[1]);

    {
        // Skrip penuh: Init mengisi slot+instance+storage,
        // forward memakai slot itu, AppInit = Init ulang.
        Preset p;
        p.strings = {"/data/root", "/data/base",
                     "value-one", "param-two",
                     "direct-three", "/data/root2",
                     "/data/base2"};
        p.bools = {1, 0, 2, 255};
        compare2(c, p, "nv_util skrip penuh",
                 [&](int side) {
                     std::strcpy(s.storageRoot[side],
                                 "STALE");
                     std::strcpy(s.storageBase[side],
                                 "STALE");
                     init[side]();
                     std::string out =
                         "root=" +
                         esc(s.storageRoot[side]) +
                         " base=" +
                         esc(s.storageBase[side]) + " ";
                     char buf[64];
                     std::memset(buf, 'Z', sizeof buf);
                     getLocal[side](buf, 8, "key1");
                     out += "buf8=" + esc(buf) + " ";
                     std::memset(buf, 'Z', sizeof buf);
                     getParam[side](buf, 64, "key2");
                     out += "buf64=" + esc(buf) + " ";
                     for (int i = 0; i < 4; ++i)
                         out += retBool(has[side]("key1")) +
                                " ";
                     set[side]("key1", "new-value");
                     std::memset(buf, 'Z', sizeof buf);
                     void* mid = methodSentinel(
                         "getAppLocalValue",
                         "(Ljava/lang/String;)"
                         "Ljava/lang/String;");
                     strVal[side](mid, buf, 6, "key3");
                     out += "direct=" + esc(buf) + " ";
                     char arg0[] = "game";
                     char arg1[] = "-x";
                     char* argv[] = {arg0, arg1, nullptr};
                     out += retInt(appInit[side](2, argv)) +
                            " root2=" +
                            esc(s.storageRoot[side]) +
                            " base2=" +
                            esc(s.storageBase[side]);
                     return out;
                 });
    }
    {
        // Hasil Java null: buf[0]=0, tanpa Release.
        Preset p;
        p.retNull = true;
        compare2(c, p, "nv_util null",
                 [&](int side) {
                     char buf[16];
                     std::memset(buf, 'Z', sizeof buf);
                     getLocal[side](buf, 16, "missing");
                     std::string out =
                         "buf=" + esc(buf) + " ";
                     std::memset(buf, 'Z', sizeof buf);
                     getParam[side](buf, 1, "missing2");
                     out += "buf1=" + esc(buf);
                     return out;
                 });
    }
    {
        // Trunc persis: len = strlen+1, len = strlen,
        // len = 1.
        Preset p;
        p.strings = {"abcdef", "abcdef", "abcdef"};
        compare2(c, p, "nv_util trunc",
                 [&](int side) {
                     std::string out;
                     for (int len : {7, 6, 1}) {
                         char buf[16];
                         std::memset(buf, 'Z', sizeof buf);
                         getLocal[side](buf, len, "k");
                         out += esc(buf) + " ";
                     }
                     return out;
                 });
    }
}

DT_TEST(wave36, w36_thread_env, "_Z12NVThreadInitP7_JavaVM",
        "_Z24NVThreadGetCurrentJNIEnvv",
        "_Z17AND_ThreadCleanupv") {
    Sides s;
    if (!setup(c, s)) return;
    using InitFn = void (*)(void*);
    using EnvFn = void* (*)();
    using VoidFn = void (*)();
    InitFn threadInit[2];
    EnvFn getEnv[2];
    VoidFn cleanup[2];
    PAIR("_Z12NVThreadInitP7_JavaVM", threadInit[0],
         threadInit[1]);
    PAIR("_Z24NVThreadGetCurrentJNIEnvv", getEnv[0],
         getEnv[1]);
    PAIR("_Z17AND_ThreadCleanupv", cleanup[0], cleanup[1]);

    auto inThread = [&](int side) {
        void* first = nullptr;
        void* second = nullptr;
        std::thread t([&] {
            first = getEnv[side]();
            second = getEnv[side]();
        });
        t.join();
        void* want = &FakeVmEnv::instance().envPtr;
        return std::string("first=") +
               (first == want ? "fake"
                              : first ? "BAD" : "null") +
               " second=" +
               (second == want ? "fake"
                               : second ? "BAD" : "null");
    };
    {
        // Thread baru: Attach sekali, panggilan kedua
        // dari cache TLS.
        Preset p;
        compare2(c, p, "GetCurrentJNIEnv thread baru",
                 [&](int side) {
                     threadInit[side](
                         &FakeVmEnv::instance().vmPtr);
                     return inThread(side);
                 });
    }
    {
        // VM null: return null tanpa Attach.
        Preset p;
        compare2(c, p, "GetCurrentJNIEnv VM null",
                 [&](int side) {
                     threadInit[side](nullptr);
                     std::string out = inThread(side);
                     threadInit[side](
                         &FakeVmEnv::instance().vmPtr);
                     return out;
                 });
    }
    {
        // Attach gagal: return null, dicoba lagi pada
        // panggilan kedua (tidak ada cache).
        Preset p;
        p.attachRc = -1;
        compare2(c, p, "GetCurrentJNIEnv attach gagal",
                 [&](int side) {
                     threadInit[side](
                         &FakeVmEnv::instance().vmPtr);
                     return inThread(side);
                 });
    }
    {
        compare2(c, Preset{}, "AND_ThreadCleanup",
                 [&](int side) {
                     pthread_key_t key = 0;
                     int rc = pthread_key_create(&key,
                                                 nullptr);
                     static int sentinel = 0;
                     int rc2 =
                         pthread_setspecific(key, &sentinel);
                     bool before =
                         pthread_getspecific(key) ==
                         &sentinel;
                     *s.threadKey[side] =
                         reinterpret_cast<void*>(
                             static_cast<uintptr_t>(key));
                     cleanup[side]();
                     bool after =
                         pthread_getspecific(key) == nullptr;
                     return "rc=" + std::to_string(rc) +
                            "," + std::to_string(rc2) +
                            " before=" +
                            (before ? "1" : "0") +
                            " after-null=" +
                            (after ? "1" : "0");
                 });
    }
}

} // namespace wave36
