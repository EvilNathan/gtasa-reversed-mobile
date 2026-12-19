// Differential A/B wave 32: upgrade parsial gelombang 2 --
// cluster termurah sesudah FX (wave31). HEAD c4043b2,
// verified 12.636/18.265.
//
// Cluster terpilih: forward JNI war_media (41 simbol parsial
// proposals/library2/03-war-media.md + fclass/war-media.md,
// sesudah 6 langsung + LoadAllGamesFromCloud diklaim wave25).
// Alasan termurah: satu fixture fake JavaVM/JNIEnv pencatat
// membuka 40 simbol sekaligus, badan tiap fungsi kecil dan
// seluruhnya marshaling. Cluster contoh lain sengaja TIDAK
// diambil: cache-parse (P-col g04 6 + CINFO.BIN start/endCache
// + LoadCol nama = +-10 simbol, oracle pointer-graph collision
// + quirk overflow vertex COL v1, jauh lebih mahal per simbol)
// dan RwIm2D/CFont probe (hudui/06: mayoritas sudah ter-klaim
// wave15 never-pass, sisa unclaimed HUD hanya 7, dan panggilan
// render/font bersama tetap tidak teramati dari maVertices --
// probe saja tidak menghasilkan klaim jujur).
//
// Kejujuran bukti (keputusan yang koordinator boleh veto):
// wave20/25 menolak klaim fake-VM karena "hanya membuktikan
// marshaling, bukan perilaku Java". Untuk cluster ini
// marshaling ADALAH seluruh badan native: tiap fungsi =
// NVThreadGetCurrentJNIEnv + NewStringUTF/NewByteArray +
// satu Call*Method(thiz, methodID-cache, argumen terkonversi)
// + olah hasil (konversi bool/int/float, strcpy/strncpy ke
// buffer statik, strstr "/Android", cache staticAppId) +
// Release/DeleteLocalRef. Perilaku Java di seberang JNI bukan
// bagian biner ini dan tidak diklaim. Fake env di sini
// mencatat SEMUA interaksi JNI secara berurutan: Attach-
// CurrentThread, FindClass/GetMethodID (nama+sig), isi
// NewStringUTF, methodID yang dipakai (identitas cache slot,
// mis. AND_VibratePhone -> ConvertToBitmap), thiz, setiap
// argumen varargs menurut signature (string di-deref isinya,
// bool/int apa adanya, float sebagai double hasil promosi
// varargs, byte array + isi SetByteArrayRegion), nilai balik
// yang disuntikkan, Get/ReleaseStringUTFChars, dan urutan+
// identitas DeleteLocalRef. Log orig vs rev harus identik
// persis, ditambah return value dan snapshot buffer statik.
// Itu observasi badan penuh, bukan gate/empty-state: tiap
// fungsi disapu cabang pembentuknya (bool balik 0/1/2/255,
// int balik negatif/0/besar, string balik null/panjang/
// "/Android" vs "/android" vs tanpa, cache AppId kosong vs
// terisi, Buildinfo 0/1/2 vs 3/-1, MemoryStats 8 kombinasi
// null, CreateBitmap size 0/1/17/negatif/data null, dst).
//
// Batas yang dinyatakan eksplisit:
// - Argumen sampah quirk TIDAK teramati dan tidak diklaim
//   terbukti: AND_FileRename membuang int-nya (Java membaca
//   argumen ketiga varargs yang tidak pernah dilewatkan),
//   AND_MovieClearText/DisplayText membuang bool-nya (Java
//   (Z)V membaca argumen yang tidak dilewatkan). Recorder
//   sengaja tidak membaca slot varargs sampah itu (nilainya
//   register sisa, tak deterministik di kedua sisi); yang
//   dibandingkan = semua perilaku terdefinisi. Ketiga fungsi
//   ini tidak akan pernah bisa dibuktikan lebih dari ini
//   oleh A/B mana pun.
// - Java_com_wardrumstudios_utils_WarMedia_
//   NativeNotifyNetworkChange TIDAK diklaim: satu-satunya
//   efeknya OS_ApplicationEvent(25, &state) yang di
//   Osw.cpp jatuh ke default no-op, jadi guard
//   AND_AppInitialized on/off tidak terbedakan secara
//   teramati. Mengklaimnya = smoke panggil-saja.
// - Setup (bukan klaim file ini): NVThreadInit(fakeVM) +
//   AND_MovieInit(fakeEnv) kedua sisi (sudah diklaim
//   wave20/wave25), seed s_event_globalThiz/windowSize/
//   buffer statik per sisi, warmup NVThreadGetCurrentJNIEnv
//   agar AttachCurrentThread sekali per sisi terjadi di
//   setup, bukan di tengah log terukur. Log MovieInit
//   kedua sisi dibandingkan sebagai sanity seeding cache.
//
// Klaim file ini: 40 simbol, 7 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger + seluruh
// native/tests/*.cpp saat ditulis), dipanggil literal di
// body case-nya.
//   w32_war_movie_void    9  Stop/IsPlaying/IsSkippable/
//                            Clear/Display/TextScale/SetText/
//                            KeepAspect/WakeLock
//   w32_war_play_movie    3  PlayMovie x2 + PlayInWindow
//   w32_war_file_app      5  FileDelete/Rename/GetArchiveName/
//                            IsAppInstalled/OpenLink
//   w32_war_device        8  Locale/Type/DeviceInfo/SpecialBuild/
//                            IsTV/Wifi/Network/ScreenInches
//   w32_war_string_get    4  GetDeviceID/Buildinfo/AppId x2
//   w32_war_stat_service  6  SendStat/TimedEnd/StatValue/
//                            ServiceAppCommand/Value/Int
//   w32_war_misc          5  MemoryStats/CreateTextBox/
//                            CreateBitmap/VibratePhone/Effect
//
// BELUM TERBUKTI: belum di-build APK / dijalankan di
// perangkat (tugas worker: tulis saja). Case yang lulus
// menaikkan tepat simbol daftarnya.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <cstdarg>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace wave32 {

using u8 = uint8_t;
using i32 = int32_t;

#define PAIR(mangled, o, r)                                            \
    do {                                                               \
        if (!c.pair(mangled, o, r)) return;                            \
    } while (0)

// ------------------------------------------------ fake JNI recorder
// Slot env TERAMATI (L46WarMedia.h/L30NvMisc.h + jni.h):
// FindClass 6, DeleteLocalRef 23, GetMethodID 33,
// CallObjectMethodV 35, CallBooleanMethodV 38,
// CallIntMethodV 50, CallFloatMethodV 56, CallVoidMethodV 62,
// NewStringUTF 167, GetStringUTFChars 169,
// ReleaseStringUTFChars 170, NewByteArray 176,
// SetByteArrayRegion 208. VM: AttachCurrentThread 4,
// DetachCurrentThread 5, GetEnv 6.
struct Method {
    std::string name, sig;
};
struct FakeObj {
    int id = 0;
    bool isString = false;
    std::string utf;
};
enum class Shape { Sig, Zero, Rename2, Vibrate1 };
struct Preset {
    int retBool = 1;
    int retInt = 0;
    float retFloat = 0.f;
    bool retNull = false;
    std::string retString;
    Shape shape = Shape::Sig;
    std::map<std::string, int> intByMethod;
};

std::vector<std::string> g_log;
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
int g_nextId = 1;
int g_thizSentinel = 0;
int g_classSentinel = 0;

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
FakeObj* newObj(bool isString, const std::string& utf) {
    auto o = std::make_unique<FakeObj>();
    o->id = g_nextId++;
    o->isString = isString;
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
std::string refDesc(void* p) {
    if (!p) return "null";
    if (p == &g_thizSentinel) return "thiz";
    if (p == &g_classSentinel) return "class";
    FakeObj* o = findObj(p);
    if (!o) return "BADREF";
    std::string s = "#" + std::to_string(o->id);
    if (o->isString) s += ":" + esc(o->utf);
    return s;
}
void resetFake() {
    g_log.clear();
    g_pool.clear();
    g_nextId = 1;
}

void* fvFindClass(void*, const char* name) {
    g_log.push_back(std::string("FindClass ") + esc(name ? name : "(null)"));
    return &g_classSentinel;
}
void* fvGetMethodID(void*, void* cls, const char* name, const char* sig) {
    g_log.push_back("GetMethodID " + refDesc(cls) + " " +
                    (name ? name : "(null)") + " " + (sig ? sig : "(null)"));
    std::string key = std::string(name ? name : "") + "|" + (sig ? sig : "");
    auto it = methods().find(key);
    if (it == methods().end()) {
        auto m = std::make_unique<Method>();
        m->name = name ? name : "";
        m->sig = sig ? sig : "";
        it = methods().emplace(key, std::move(m)).first;
    }
    return it->second.get();
}
void fvDeleteLocalRef(void*, void* obj) {
    g_log.push_back("DeleteLocalRef " + refDesc(obj));
}
void* fvNewStringUTF(void*, const char* s) {
    FakeObj* o = newObj(true, s ? s : "");
    g_log.push_back("NewStringUTF " + (s ? esc(s) : std::string("(null)")) +
                    " -> #" + std::to_string(o->id));
    return o;
}
const char* fvGetStringUTFChars(void*, void* str, unsigned char* isCopy) {
    FakeObj* o = findObj(str);
    g_log.push_back("GetStringUTFChars " + refDesc(str) +
                    (isCopy ? " isCopy=ptr" : " isCopy=null"));
    if (isCopy) *isCopy = 1;
    return o ? o->utf.c_str() : "";
}
void fvReleaseStringUTFChars(void*, void* str, const char* chars) {
    FakeObj* o = findObj(str);
    bool same = o && chars == o->utf.c_str();
    g_log.push_back("ReleaseStringUTFChars " + refDesc(str) +
                    (same ? " chars=same" : " chars=BAD"));
}
void* fvNewByteArray(void*, int len) {
    FakeObj* o = newObj(false, "");
    g_log.push_back("NewByteArray " + std::to_string(len) + " -> #" +
                    std::to_string(o->id));
    return o;
}
void fvSetByteArrayRegion(void*, void* array, int start, int len,
                          const signed char* buf) {
    std::string s = "SetByteArrayRegion " + refDesc(array) + " start=" +
                    std::to_string(start) + " len=" + std::to_string(len);
    if (!buf) {
        s += " buf=null";
    } else if (len > 0) {
        s += " bytes=" +
             esc(std::string(reinterpret_cast<const char*>(buf),
                             static_cast<size_t>(len)));
    }
    g_log.push_back(s);
}

// Baca argumen varargs menurut signature method (atau shape
// quirk). Tipe objek/string/array = pointer, I/Z/B/C/S = int
// (promosi varargs; source juga cast bool->int eksplisit),
// F = double (promosi), J/D apa adanya.
std::string logCall(const char* kind, void* thiz, void* mid, va_list ap) {
    Method* m = static_cast<Method*>(mid);
    std::string s = kind;
    s += " thiz=" + refDesc(thiz) + " mid=" +
         (m ? m->name + m->sig : std::string("null")) + " args=[";
    std::vector<char> params;
    if (presetState().shape == Shape::Vibrate1) {
        params = {'I'};
    } else if (presetState().shape != Shape::Zero && m) {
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
        if (presetState().shape == Shape::Rename2 && params.size() > 2)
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
void fvCallVoidMethodV(void*, void* thiz, void* mid, va_list ap) {
    g_log.push_back(logCall("CallVoid", thiz, mid, ap));
}
unsigned char fvCallBooleanMethodV(void*, void* thiz, void* mid, va_list ap) {
    std::string s = logCall("CallBoolean", thiz, mid, ap);
    s += " ret=" + std::to_string(presetState().retBool);
    g_log.push_back(s);
    return static_cast<unsigned char>(presetState().retBool);
}
int fvCallIntMethodV(void*, void* thiz, void* mid, va_list ap) {
    std::string s = logCall("CallInt", thiz, mid, ap);
    Method* m = static_cast<Method*>(mid);
    int v = presetState().retInt;
    if (m) {
        auto it = presetState().intByMethod.find(m->name);
        if (it != presetState().intByMethod.end()) v = it->second;
    }
    s += " ret=" + std::to_string(v);
    g_log.push_back(s);
    return v;
}
float fvCallFloatMethodV(void*, void* thiz, void* mid, va_list ap) {
    std::string s = logCall("CallFloat", thiz, mid, ap);
    uint32_t bits;
    std::memcpy(&bits, &presetState().retFloat, 4);
    char buf[32];
    std::snprintf(buf, sizeof buf, " ret=f32:%08x", bits);
    g_log.push_back(s + buf);
    return presetState().retFloat;
}
void* fvCallObjectMethodV(void*, void* thiz, void* mid, va_list ap) {
    std::string s = logCall("CallObject", thiz, mid, ap);
    if (presetState().retNull) {
        g_log.push_back(s + " ret=null");
        return nullptr;
    }
    FakeObj* o = newObj(true, presetState().retString);
    g_log.push_back(s + " ret=#" + std::to_string(o->id) + ":" +
                    esc(o->utf));
    return o;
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
        envTable[23] = reinterpret_cast<void*>(&fvDeleteLocalRef);
        envTable[33] = reinterpret_cast<void*>(&fvGetMethodID);
        envTable[35] = reinterpret_cast<void*>(&fvCallObjectMethodV);
        envTable[38] = reinterpret_cast<void*>(&fvCallBooleanMethodV);
        envTable[50] = reinterpret_cast<void*>(&fvCallIntMethodV);
        envTable[56] = reinterpret_cast<void*>(&fvCallFloatMethodV);
        envTable[62] = reinterpret_cast<void*>(&fvCallVoidMethodV);
        envTable[167] = reinterpret_cast<void*>(&fvNewStringUTF);
        envTable[169] = reinterpret_cast<void*>(&fvGetStringUTFChars);
        envTable[170] = reinterpret_cast<void*>(&fvReleaseStringUTFChars);
        envTable[176] = reinterpret_cast<void*>(&fvNewByteArray);
        envTable[208] = reinterpret_cast<void*>(&fvSetByteArrayRegion);
        vmTable[4] = reinterpret_cast<void*>(&attach);
        vmTable[5] = reinterpret_cast<void*>(&detach);
        vmTable[6] = reinterpret_cast<void*>(&getEnv);
        envPtr = envTable;
        vmPtr = vmTable;
    }
    static int attach(void*, void** env, void*) {
        g_log.push_back("AttachCurrentThread");
        *env = &instance().envPtr;
        return 0;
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

// ------------------------------------------------------- fixture
struct Sides {
    void** thiz[2] = {};
    int* window[2] = {};
    char* appId[2] = {};
    char* buildinfo[2] = {};   // [3][256]
    char* deviceId[2] = {};    // [256]
    bool ok = false;
};

bool setup(dt::Ctx& c, Sides& s) {
    using InitFn = void (*)(void*);
    using EnvFn = void* (*)();
    InitFn oThreadInit, rThreadInit, oMovieInit, rMovieInit;
    EnvFn oEnv, rEnv;
    if (!c.pair("_Z12NVThreadInitP7_JavaVM", oThreadInit, rThreadInit))
        return false;
    if (!c.pair("_Z13AND_MovieInitP7_JNIEnv", oMovieInit, rMovieInit))
        return false;
    if (!c.pair("_Z24NVThreadGetCurrentJNIEnvv", oEnv, rEnv)) return false;
    FakeVmEnv& fv = FakeVmEnv::instance();
    oThreadInit(&fv.vmPtr);
    rThreadInit(&fv.vmPtr);
    // s_event_globalThiz orig static 0x8B60C0, tidak diekspor
    // plain (batch35 lapis2 wave32): by-address dari anchor
    // TheCamera (dynsym 0xBBA8D0; c.origAt loader hanya
    // menerima alamat ledger fungsi, bukan data -- preseden
    // wave23). Rev plain rev_s_event_globalThiz ada.
    unsigned char* anchor = c.orig<unsigned char*>("TheCamera");
    s.thiz[0] = anchor ? reinterpret_cast<void**>(
                             anchor - 0xBBA8D0 + 0x8B60C0)
                       : nullptr;
    s.thiz[1] = c.rev<void**>("s_event_globalThiz");
    s.window[0] = c.orig<int*>("windowSize");
    s.window[1] = c.rev<int*>("windowSize");
    s.appId[0] = c.orig<char*>("staticAppId");
    s.appId[1] = c.rev<char*>("staticAppId");
    s.buildinfo[0] = c.orig<char*>("staticBuildinfo");
    s.buildinfo[1] = c.rev<char*>("staticBuildinfo");
    s.deviceId[0] = c.orig<char*>("staticDeviceID");
    s.deviceId[1] = c.rev<char*>("staticDeviceID");
    const struct {
        const char* name;
        const void* ptr;
    } globals[] = {
        {"w32 orig s_event_globalThiz@0x8B60C0", s.thiz[0]},
        {"w32 rev s_event_globalThiz", s.thiz[1]},
        {"w32 orig windowSize", s.window[0]},
        {"w32 rev windowSize", s.window[1]},
        {"w32 orig staticAppId", s.appId[0]},
        {"w32 rev staticAppId", s.appId[1]},
        {"w32 orig staticBuildinfo", s.buildinfo[0]},
        {"w32 rev staticBuildinfo", s.buildinfo[1]},
        {"w32 orig staticDeviceID", s.deviceId[0]},
        {"w32 rev staticDeviceID", s.deviceId[1]},
    };
    for (const auto& g : globals) {
        if (!g.ptr) {
            c.check(false, g.name);
            return false;
        }
    }
    for (int side = 0; side < 2; ++side) {
        *s.thiz[side] = &g_thizSentinel;
        s.window[side][0] = 1280;
        s.window[side][1] = 720;
    }
    // Isi cache methodID kedua sisi; log lookup harus identik
    // (sanity seeding, bukan klaim MovieInit di file ini).
    resetFake();
    oMovieInit(&fv.envPtr);
    std::vector<std::string> logO = g_log;
    resetFake();
    rMovieInit(&fv.envPtr);
    c.check(logO.size() == 47, "w32 MovieInit orig 1+46 lookup");
    c.check(logO == g_log, "w32 MovieInit log orig==rev");
    // Warmup: AttachCurrentThread sekali per sisi di sini.
    resetFake();
    void* eo = oEnv();
    resetFake();
    void* er = rEnv();
    c.check(eo == &fv.envPtr && er == &fv.envPtr,
            "w32 env kedua sisi = fake env");
    s.ok = true;
    return true;
}

struct Outcome {
    std::vector<std::string> log;
    std::string ret;
};
template <typename F>
Outcome runSide(const Preset& preset, F&& f) {
    resetFake();
    presetState() = preset;
    std::string ret = f();
    return {g_log, ret};
}
void compare(dt::Ctx& c, const Outcome& o, const Outcome& r,
             const char* what) {
    c.check(o.ret == r.ret, what);
    if (o.ret != r.ret)
        c.check(false, (std::string(what) + " ret orig=" + o.ret +
                        " rev=" + r.ret)
                           .c_str());
    if (o.log != r.log) {
        size_t i = 0;
        while (i < o.log.size() && i < r.log.size() &&
               o.log[i] == r.log[i])
            ++i;
        std::string msg = std::string(what) + " log beda @" +
                          std::to_string(i) + " orig=" +
                          (i < o.log.size() ? o.log[i] : "<habis>") +
                          " rev=" +
                          (i < r.log.size() ? r.log[i] : "<habis>");
        c.check(false, msg.c_str());
    } else {
        c.check(true, what);
    }
}
std::string retInt(int v) { return "i:" + std::to_string(v); }
std::string retBool(bool v) { return v ? "b:1" : "b:0"; }
std::string retFloat(float v) {
    uint32_t bits;
    std::memcpy(&bits, &v, 4);
    char buf[32];
    std::snprintf(buf, sizeof buf, "f:%08x", bits);
    return buf;
}
std::string retStr(const char* s) {
    return s ? "s:" + esc(s) : std::string("null");
}

// ------------------------------------------------------------- cases
DT_TEST(wave32, w32_war_movie_void,
        "_Z13AND_StopMoviev", "_Z18AND_IsMoviePlayingv",
        "_Z20AND_MovieIsSkippableb", "_Z18AND_MovieClearTextb",
        "_Z20AND_MovieDisplayTextb", "_Z18AND_MovieTextScalei",
        "_Z16AND_MovieSetTextPKcbb", "_Z23OS_MovieKeepAspectRatiob",
        "_Z21AND_ScreenSetWakeLockb") {
    Sides s;
    if (!setup(c, s)) return;
    using VoidFn = void (*)();
    using IntFn = int (*)();
    using BoolVoidFn = void (*)(bool);
    using IntVoidFn = void (*)(int);
    using SetTextFn = void (*)(const char*, bool, bool);
    VoidFn oStop, rStop;
    IntFn oPlaying, rPlaying;
    BoolVoidFn oSkip, rSkip, oClear, rClear, oDisp, rDisp, oKeep, rKeep,
        oWake, rWake;
    IntVoidFn oScale, rScale;
    SetTextFn oText, rText;
    PAIR("_Z13AND_StopMoviev", oStop, rStop);
    PAIR("_Z18AND_IsMoviePlayingv", oPlaying, rPlaying);
    PAIR("_Z20AND_MovieIsSkippableb", oSkip, rSkip);
    PAIR("_Z18AND_MovieClearTextb", oClear, rClear);
    PAIR("_Z20AND_MovieDisplayTextb", oDisp, rDisp);
    PAIR("_Z18AND_MovieTextScalei", oScale, rScale);
    PAIR("_Z16AND_MovieSetTextPKcbb", oText, rText);
    PAIR("_Z23OS_MovieKeepAspectRatiob", oKeep, rKeep);
    PAIR("_Z21AND_ScreenSetWakeLockb", oWake, rWake);

    compare(c, runSide(Preset{}, [&] { oStop(); return std::string("v"); }),
            runSide(Preset{}, [&] { rStop(); return std::string("v"); }),
            "StopMovie");
    for (int v : {-1, 0, 1, 42}) {
        Preset p;
        p.retInt = v;
        compare(c, runSide(p, [&] { return retInt(oPlaying()); }),
                runSide(p, [&] { return retInt(rPlaying()); }),
                "IsMoviePlaying");
    }
    for (bool b : {false, true}) {
        compare(c, runSide(Preset{}, [&] { oSkip(b); return std::string("v"); }),
                runSide(Preset{}, [&] { rSkip(b); return std::string("v"); }),
                "MovieIsSkippable");
        // Quirk bool dibuang: shape Zero (lihat header file).
        Preset pz;
        pz.shape = Shape::Zero;
        compare(c, runSide(pz, [&] { oClear(b); return std::string("v"); }),
                runSide(pz, [&] { rClear(b); return std::string("v"); }),
                "MovieClearText");
        compare(c, runSide(pz, [&] { oDisp(b); return std::string("v"); }),
                runSide(pz, [&] { rDisp(b); return std::string("v"); }),
                "MovieDisplayText");
        compare(c, runSide(Preset{}, [&] { oKeep(b); return std::string("v"); }),
                runSide(Preset{}, [&] { rKeep(b); return std::string("v"); }),
                "MovieKeepAspectRatio");
        compare(c, runSide(Preset{}, [&] { oWake(b); return std::string("v"); }),
                runSide(Preset{}, [&] { rWake(b); return std::string("v"); }),
                "ScreenSetWakeLock");
    }
    for (int v : {-3, 0, 1, 100}) {
        compare(c, runSide(Preset{}, [&] { oScale(v); return std::string("v"); }),
                runSide(Preset{}, [&] { rScale(v); return std::string("v"); }),
                "MovieTextScale");
    }
    for (const char* t : {"", "halo", "teks \"kutip\" \\ \xc3\xa9"}) {
        for (bool a : {false, true})
            for (bool b : {false, true})
                compare(c,
                        runSide(Preset{}, [&] { oText(t, a, b); return std::string("v"); }),
                        runSide(Preset{}, [&] { rText(t, a, b); return std::string("v"); }),
                        "MovieSetText");
    }
}

DT_TEST(wave32, w32_war_play_movie,
        "_Z13AND_PlayMoviePKcbbiif", "_Z13AND_PlayMoviePKcbbf",
        "_Z21AND_MoviePlayInWindowPKciiiibbiif") {
    Sides s;
    if (!setup(c, s)) return;
    using Play6Fn = void (*)(const char*, bool, bool, int, int, float);
    using Play4Fn = void (*)(const char*, bool, bool, float);
    using WinFn = void (*)(const char*, int, int, int, int, bool, bool,
                           int, int, float);
    Play6Fn oPlay6, rPlay6;
    Play4Fn oPlay4, rPlay4;
    WinFn oWin, rWin;
    PAIR("_Z13AND_PlayMoviePKcbbiif", oPlay6, rPlay6);
    PAIR("_Z13AND_PlayMoviePKcbbf", oPlay4, rPlay4);
    PAIR("_Z21AND_MoviePlayInWindowPKciiiibbiif", oWin, rWin);

    // windowSize di-seed beda per subcall agar terbukti dibaca
    // dari global sisi masing-masing, bukan konstanta.
    auto seedWindow = [&](int side, int w, int h) {
        s.window[side][0] = w;
        s.window[side][1] = h;
    };
    struct PlayCase { const char* path; bool a, b; int x, y; float vol; int w, h; };
    for (auto tc : {PlayCase{"movie.mp4", true, false, 3, -4, 0.5f, 1280, 720},
                    PlayCase{"", false, true, 0, 0, 0.f, 800, 480},
                    PlayCase{"a/b.m4v", true, true, -1, 999, 1.25f, 1920, 1080}}) {
        compare(c,
                runSide(Preset{}, [&] {
                    seedWindow(0, tc.w, tc.h);
                    oPlay6(tc.path, tc.a, tc.b, tc.x, tc.y, tc.vol);
                    return std::string("v");
                }),
                runSide(Preset{}, [&] {
                    seedWindow(1, tc.w, tc.h);
                    rPlay6(tc.path, tc.a, tc.b, tc.x, tc.y, tc.vol);
                    return std::string("v");
                }),
                "PlayMovie6");
        // Bentuk 4-arg: bool pertama quirk dibuang (tanpa call
        // MovieSetSkippable) -- log membuktikannya.
        compare(c,
                runSide(Preset{}, [&] {
                    seedWindow(0, tc.w, tc.h);
                    oPlay4(tc.path, tc.a, tc.b, tc.vol);
                    return std::string("v");
                }),
                runSide(Preset{}, [&] {
                    seedWindow(1, tc.w, tc.h);
                    rPlay4(tc.path, tc.a, tc.b, tc.vol);
                    return std::string("v");
                }),
                "PlayMovie4");
    }
    for (auto tc : {PlayCase{"win.mp4", true, false, 10, 20, 0.75f, 0, 0},
                    PlayCase{"w2.mp4", false, true, -5, -6, -0.5f, 0, 0}}) {
        compare(c,
                runSide(Preset{}, [&] {
                    oWin(tc.path, tc.x, tc.y, 640, 360, tc.a, tc.b, 7, 8, tc.vol);
                    return std::string("v");
                }),
                runSide(Preset{}, [&] {
                    rWin(tc.path, tc.x, tc.y, 640, 360, tc.a, tc.b, 7, 8, tc.vol);
                    return std::string("v");
                }),
                "MoviePlayInWindow");
    }
}

DT_TEST(wave32, w32_war_file_app,
        "_Z14AND_FileDeletePKc", "_Z14AND_FileRenamePKcS0_i",
        "_Z22AND_FileGetArchiveName13OSFileArchive",
        "_Z18AND_IsAppInstalledPKc", "_Z12AND_OpenLinkPKc") {
    Sides s;
    if (!setup(c, s)) return;
    using BoolStrFn = bool (*)(const char*);
    using IntStrFn = int (*)(const char*);
    using RenameFn = int (*)(const char*, const char*, int);
    using ArchiveFn = char* (*)(int);
    using VoidStrFn = void (*)(const char*);
    IntStrFn oDel, rDel;
    RenameFn oRen, rRen;
    ArchiveFn oArc, rArc;
    BoolStrFn oInst, rInst;
    VoidStrFn oLink, rLink;
    PAIR("_Z14AND_FileDeletePKc", oDel, rDel);
    PAIR("_Z14AND_FileRenamePKcS0_i", oRen, rRen);
    PAIR("_Z22AND_FileGetArchiveName13OSFileArchive", oArc, rArc);
    PAIR("_Z18AND_IsAppInstalledPKc", oInst, rInst);
    PAIR("_Z12AND_OpenLinkPKc", oLink, rLink);

    for (int rb : {0, 1, 2, 255}) {
        Preset p;
        p.retBool = rb;
        compare(c, runSide(p, [&] { return retInt(oDel("data/x.sav")); }),
                runSide(p, [&] { return retInt(rDel("data/x.sav")); }),
                "FileDelete");
        compare(c, runSide(p, [&] { return retBool(oInst("com.contoh.app")); }),
                runSide(p, [&] { return retBool(rInst("com.contoh.app")); }),
                "IsAppInstalled");
        // Quirk int dibuang: shape Rename2 (lihat header file).
        Preset pr = p;
        pr.shape = Shape::Rename2;
        compare(c, runSide(pr, [&] { return retInt(oRen("a.txt", "b.txt", 77)); }),
                runSide(pr, [&] { return retInt(rRen("a.txt", "b.txt", 77)); }),
                "FileRename");
    }
    compare(c, runSide(Preset{}, [&] { oLink("https://contoh.invalid/x?y=1"); return std::string("v"); }),
            runSide(Preset{}, [&] { rLink("https://contoh.invalid/x?y=1"); return std::string("v"); }),
            "OpenLink");
    compare(c, runSide(Preset{}, [&] { oLink(""); return std::string("v"); }),
            runSide(Preset{}, [&] { rLink(""); return std::string("v"); }),
            "OpenLink kosong");
    compare(c, runSide(Preset{}, [&] { oLink(nullptr); return std::string("v"); }),
            runSide(Preset{}, [&] { rLink(nullptr); return std::string("v"); }),
            "OpenLink null pass-through");

    // GetArchiveName: hasil malloc dibandingkan isinya lalu
    // dibebaskan; cabang strstr "/Android" -> "/android" ->
    // utuh, plus Java null.
    auto runArc = [&](ArchiveFn fn, int archive) {
        char* p = fn(archive);
        std::string r = retStr(p);
        std::free(p);
        return r;
    };
    struct ArcCase { const char* java; bool null; int archive; };
    for (auto tc : {ArcCase{"/storage/emulated/0/Android/data/com.x/files", false, 0},
                    ArcCase{"/mnt/android/obb/x", false, 1},
                    ArcCase{"/android/dulu/Android/kemudian", false, 2},
                    ArcCase{"/tanpa/penanda/sama-sekali", false, -1},
                    ArcCase{"", false, 0},
                    ArcCase{"/Android", false, 3},
                    ArcCase{nullptr, true, 0}}) {
        Preset p;
        p.retNull = tc.null;
        p.retString = tc.java ? tc.java : "";
        compare(c, runSide(p, [&] { return runArc(oArc, tc.archive); }),
                runSide(p, [&] { return runArc(rArc, tc.archive); }),
                "FileGetArchiveName");
    }
}

DT_TEST(wave32, w32_war_device,
        "_Z16AND_DeviceLocalev", "_Z14AND_DeviceTypev",
        "_Z17AND_GetDeviceInfoi", "_Z23AND_GetSpecialBuildTypev",
        "_Z14AND_DeviceIsTVv", "_Z25OS_ServiceIsWifiAvailablev",
        "_Z28OS_ServiceIsNetworkAvailablev", "_Z18OS_ScreenGetInchesv") {
    Sides s;
    if (!setup(c, s)) return;
    using IntFn = int (*)();
    using IntArgFn = int (*)(int);
    using BoolFn = bool (*)();
    using FloatFn = float (*)();
    IntFn oLocale, rLocale, oType, rType, oSpecial, rSpecial;
    IntArgFn oInfo, rInfo;
    BoolFn oTv, rTv, oWifi, rWifi, oNet, rNet;
    FloatFn oInch, rInch;
    PAIR("_Z16AND_DeviceLocalev", oLocale, rLocale);
    PAIR("_Z14AND_DeviceTypev", oType, rType);
    PAIR("_Z17AND_GetDeviceInfoi", oInfo, rInfo);
    PAIR("_Z23AND_GetSpecialBuildTypev", oSpecial, rSpecial);
    PAIR("_Z14AND_DeviceIsTVv", oTv, rTv);
    PAIR("_Z25OS_ServiceIsWifiAvailablev", oWifi, rWifi);
    PAIR("_Z28OS_ServiceIsNetworkAvailablev", oNet, rNet);
    PAIR("_Z18OS_ScreenGetInchesv", oInch, rInch);

    for (int v : {-2147483647 - 1, -1, 0, 7, 2147483647}) {
        Preset p;
        p.retInt = v;
        compare(c, runSide(p, [&] { return retInt(oLocale()); }),
                runSide(p, [&] { return retInt(rLocale()); }), "DeviceLocale");
        compare(c, runSide(p, [&] { return retInt(oType()); }),
                runSide(p, [&] { return retInt(rType()); }), "DeviceType");
        compare(c, runSide(p, [&] { return retInt(oSpecial()); }),
                runSide(p, [&] { return retInt(rSpecial()); }),
                "GetSpecialBuildType");
    }
    for (int what : {-2, 0, 1, 5, 999}) {
        Preset p;
        p.retInt = what * 10 + 3;
        compare(c, runSide(p, [&] { return retInt(oInfo(what)); }),
                runSide(p, [&] { return retInt(rInfo(what)); }),
                "GetDeviceInfo");
    }
    for (int rb : {0, 1, 2, 255}) {
        Preset p;
        p.retBool = rb;
        compare(c, runSide(p, [&] { return retBool(oTv()); }),
                runSide(p, [&] { return retBool(rTv()); }), "DeviceIsTV");
        compare(c, runSide(p, [&] { return retBool(oWifi()); }),
                runSide(p, [&] { return retBool(rWifi()); }),
                "ServiceIsWifiAvailable");
        compare(c, runSide(p, [&] { return retBool(oNet()); }),
                runSide(p, [&] { return retBool(rNet()); }),
                "ServiceIsNetworkAvailable");
    }
    for (float v : {0.f, 5.5f, -1.25f, 13.3f}) {
        Preset p;
        p.retFloat = v;
        compare(c, runSide(p, [&] { return retFloat(oInch()); }),
                runSide(p, [&] { return retFloat(rInch()); }),
                "ScreenGetInches");
    }
}

DT_TEST(wave32, w32_war_string_get,
        "_Z15AND_GetDeviceIDv", "_Z23AND_GetAndroidBuildinfoi",
        "_Z12AND_GetAppIdv", "_Z17OS_SystemGetAppIdv") {
    Sides s;
    if (!setup(c, s)) return;
    using StrFn = const char* (*)();
    using BuildFn = const char* (*)(int);
    StrFn oDevId, rDevId, oAppId, rAppId, oSysAppId, rSysAppId;
    BuildFn oBuild, rBuild;
    PAIR("_Z15AND_GetDeviceIDv", oDevId, rDevId);
    PAIR("_Z23AND_GetAndroidBuildinfoi", oBuild, rBuild);
    PAIR("_Z12AND_GetAppIdv", oAppId, rAppId);
    PAIR("_Z17OS_SystemGetAppIdv", oSysAppId, rSysAppId);

    auto snap = [](const char* p, size_t n) {
        return esc(std::string(p, n));
    };
    // GetDeviceID: strncpy 0x80 tanpa NUL paksa -- string Java
    // >0x80 membuktikan truncasi + sisa pola sesudah 0x80 utuh.
    for (std::string java :
         {std::string("device-123"), std::string(""),
          std::string(200, 'd'), std::string(128, 'e')}) {
        Preset p;
        p.retString = java;
        auto run = [&](int side, StrFn fn) {
            std::memset(s.deviceId[side], 0x3c, 256);
            const char* r = fn();
            // Return harus menunjuk buffer statik sisi itu.
            std::string out = (r == s.deviceId[side] ? "ptr=static;" : "ptr=BAD;");
            out += snap(s.deviceId[side], 256);
            return out;
        };
        compare(c, runSide(p, [&] { return run(0, oDevId); }),
                runSide(p, [&] { return run(1, rDevId); }), "GetDeviceID");
    }
    // Buildinfo: slot 0/1/2 fetch+strcpy, di luar rentang
    // "UNKNOWN" tanpa sentuh JNI (log kosong membuktikannya).
    for (int what : {0, 1, 2, 3, -1, 100}) {
        Preset p;
        p.retString = "build-" + std::to_string(what);
        auto run = [&](int side, BuildFn fn) {
            std::memset(s.buildinfo[side], 0x5a, 3 * 256);
            const char* r = fn(what);
            std::string out = retStr(r) + ";";
            out += (what >= 0 && what <= 2 &&
                            r == s.buildinfo[side] + what * 256
                        ? "ptr=slot;"
                        : "ptr=lain;");
            out += snap(s.buildinfo[side], 3 * 256);
            return out;
        };
        compare(c, runSide(p, [&] { return run(0, oBuild); }),
                runSide(p, [&] { return run(1, rBuild); }),
                "GetAndroidBuildinfo");
    }
    // AppId: cache kosong -> fetch sekali; panggilan kedua
    // (getter lain, cache bersama) tanpa JNI; cache terisi
    // sejak awal -> tanpa JNI sama sekali.
    {
        Preset p;
        p.retString = "com.contoh.appid";
        auto run = [&](int side, StrFn first, StrFn second) {
            std::memset(s.appId[side], 0xa5, 256);
            s.appId[side][0] = '\0';
            const char* r1 = first();
            std::string out = retStr(r1) + ";" +
                              (r1 == s.appId[side] ? "ptr=static;" : "ptr=BAD;");
            const char* r2 = second();
            out += retStr(r2) + ";" + snap(s.appId[side], 256);
            return out;
        };
        compare(c, runSide(p, [&] { return run(0, oAppId, oSysAppId); }),
                runSide(p, [&] { return run(1, rAppId, rSysAppId); }),
                "GetAppId lalu SystemGetAppId (cache)");
        compare(c, runSide(p, [&] { return run(0, oSysAppId, oAppId); }),
                runSide(p, [&] { return run(1, rSysAppId, rAppId); }),
                "SystemGetAppId lalu GetAppId (cache)");
        auto runCached = [&](int side, StrFn fn) {
            std::memset(s.appId[side], 0xa5, 256);
            std::strcpy(s.appId[side], "sudah-terisi");
            const char* r = fn();
            return retStr(r) + ";" + snap(s.appId[side], 256);
        };
        compare(c, runSide(p, [&] { return runCached(0, oAppId); }),
                runSide(p, [&] { return runCached(1, rAppId); }),
                "GetAppId cache terisi");
        compare(c, runSide(p, [&] { return runCached(0, oSysAppId); }),
                runSide(p, [&] { return runCached(1, rSysAppId); }),
                "SystemGetAppId cache terisi");
    }
}

DT_TEST(wave32, w32_war_stat_service,
        "_Z16OS_SendStatEventPKcb", "_Z24OS_SendTimedStatEventEndPKc",
        "_Z21OS_SendStatEventValuePKcS0_S0_b",
        "_Z20OS_ServiceAppCommandPKcS0_",
        "_Z25OS_ServiceAppCommandValuePKcS0_",
        "_Z23OS_ServiceAppCommandIntPKci") {
    Sides s;
    if (!setup(c, s)) return;
    using StatFn = void (*)(const char*, bool);
    using VoidStrFn = void (*)(const char*);
    using StatValFn = void (*)(const char*, const char*, const char*, bool);
    using CmdFn = bool (*)(const char*, const char*);
    using CmdValFn = int (*)(const char*, const char*);
    using CmdIntFn = bool (*)(const char*, int);
    StatFn oStat, rStat;
    VoidStrFn oTimed, rTimed;
    StatValFn oStatVal, rStatVal;
    CmdFn oCmd, rCmd;
    CmdValFn oCmdVal, rCmdVal;
    CmdIntFn oCmdInt, rCmdInt;
    PAIR("_Z16OS_SendStatEventPKcb", oStat, rStat);
    PAIR("_Z24OS_SendTimedStatEventEndPKc", oTimed, rTimed);
    PAIR("_Z21OS_SendStatEventValuePKcS0_S0_b", oStatVal, rStatVal);
    PAIR("_Z20OS_ServiceAppCommandPKcS0_", oCmd, rCmd);
    PAIR("_Z25OS_ServiceAppCommandValuePKcS0_", oCmdVal, rCmdVal);
    PAIR("_Z23OS_ServiceAppCommandIntPKci", oCmdInt, rCmdInt);

    for (bool b : {false, true}) {
        compare(c, runSide(Preset{}, [&] { oStat("event_a", b); return std::string("v"); }),
                runSide(Preset{}, [&] { rStat("event_a", b); return std::string("v"); }),
                "SendStatEvent");
        // Urutan DeleteLocalRef terbalik teramati di log.
        compare(c,
                runSide(Preset{}, [&] { oStatVal("ev", "kunci", "nilai", b); return std::string("v"); }),
                runSide(Preset{}, [&] { rStatVal("ev", "kunci", "nilai", b); return std::string("v"); }),
                "SendStatEventValue");
    }
    compare(c, runSide(Preset{}, [&] { oTimed("event_a"); return std::string("v"); }),
            runSide(Preset{}, [&] { rTimed("event_a"); return std::string("v"); }),
            "SendTimedStatEventEnd");
    for (int rb : {0, 1, 2, 255}) {
        Preset p;
        p.retBool = rb;
        compare(c, runSide(p, [&] { return retBool(oCmd("cmd", "arg")); }),
                runSide(p, [&] { return retBool(rCmd("cmd", "arg")); }),
                "ServiceAppCommand");
        compare(c, runSide(p, [&] { return retBool(oCmdInt("cmd", -9)); }),
                runSide(p, [&] { return retBool(rCmdInt("cmd", -9)); }),
                "ServiceAppCommandInt");
    }
    for (int v : {-1, 0, 12345}) {
        Preset p;
        p.retInt = v;
        compare(c, runSide(p, [&] { return retInt(oCmdVal("cmd", "")); }),
                runSide(p, [&] { return retInt(rCmdVal("cmd", "")); }),
                "ServiceAppCommandValue");
    }
}

DT_TEST(wave32, w32_war_misc,
        "_Z20OS_SystemMemoryStatsPiS_S_", "_Z17AND_CreateTextBoxiiiii",
        "_Z16AND_CreateBitmapPci", "_Z16AND_VibratePhonei",
        "_Z22AND_VibratePhoneEffecti") {
    Sides s;
    if (!setup(c, s)) return;
    using MemFn = void (*)(int*, int*, int*);
    using TextBoxFn = void (*)(int, int, int, int, int);
    using BitmapFn = bool (*)(char*, int);
    using IntVoidFn = void (*)(int);
    MemFn oMem, rMem;
    TextBoxFn oBox, rBox;
    BitmapFn oBmp, rBmp;
    IntVoidFn oVib, rVib, oVibFx, rVibFx;
    PAIR("_Z20OS_SystemMemoryStatsPiS_S_", oMem, rMem);
    PAIR("_Z17AND_CreateTextBoxiiiii", oBox, rBox);
    PAIR("_Z16AND_CreateBitmapPci", oBmp, rBmp);
    PAIR("_Z16AND_VibratePhonei", oVib, rVib);
    PAIR("_Z22AND_VibratePhoneEffecti", oVibFx, rVibFx);

    // Nilai balik per method beda agar identitas+urutan call
    // terbukti; 8 kombinasi null (asimetri available: selalu
    // dipanggil walau out-nya null).
    for (int mask = 0; mask < 8; ++mask) {
        Preset p;
        p.intByMethod = {{"GetAvailableMemory", 111},
                         {"GetTotalMemory", 222},
                         {"GetLowThreshhold", 333}};
        auto run = [&](MemFn fn) {
            int a = -7, t = -7, l = -7;
            fn(mask & 1 ? &a : nullptr, mask & 2 ? &t : nullptr,
               mask & 4 ? &l : nullptr);
            return std::to_string(a) + "," + std::to_string(t) + "," +
                   std::to_string(l);
        };
        compare(c, runSide(p, [&] { return run(oMem); }),
                runSide(p, [&] { return run(rMem); }),
                "SystemMemoryStats");
    }
    compare(c,
            runSide(Preset{}, [&] { oBox(1, -2, 3, 400, 5); return std::string("v"); }),
            runSide(Preset{}, [&] { rBox(1, -2, 3, 400, 5); return std::string("v"); }),
            "CreateTextBox");
    {
        char data[32];
        for (int i = 0; i < 32; ++i) data[i] = static_cast<char>(i * 7 + 1);
        for (int rb : {0, 1, 2, 255}) {
            Preset p;
            p.retBool = rb;
            compare(c, runSide(p, [&] { return retBool(oBmp(data, 17)); }),
                    runSide(p, [&] { return retBool(rBmp(data, 17)); }),
                    "CreateBitmap 17");
        }
        compare(c, runSide(Preset{}, [&] { return retBool(oBmp(data, 0)); }),
                runSide(Preset{}, [&] { return retBool(rBmp(data, 0)); }),
                "CreateBitmap 0");
        compare(c, runSide(Preset{}, [&] { return retBool(oBmp(data, 1)); }),
                runSide(Preset{}, [&] { return retBool(rBmp(data, 1)); }),
                "CreateBitmap 1");
        compare(c, runSide(Preset{}, [&] { return retBool(oBmp(nullptr, 4)); }),
                runSide(Preset{}, [&] { return retBool(rBmp(nullptr, 4)); }),
                "CreateBitmap data null");
        compare(c, runSide(Preset{}, [&] { return retBool(oBmp(data, -3)); }),
                runSide(Preset{}, [&] { return retBool(rBmp(data, -3)); }),
                "CreateBitmap size negatif");
    }
    for (int v : {0, 50, -1, 10000}) {
        // Quirk: VibratePhone lewat s_ConvertToBitmap dengan
        // satu arg int -- shape Vibrate1, log mid membuktikannya.
        Preset p;
        p.shape = Shape::Vibrate1;
        compare(c, runSide(p, [&] { oVib(v); return std::string("v"); }),
                runSide(p, [&] { rVib(v); return std::string("v"); }),
                "VibratePhone");
        compare(c, runSide(Preset{}, [&] { oVibFx(v); return std::string("v"); }),
                runSide(Preset{}, [&] { rVibFx(v); return std::string("v"); }),
                "VibratePhoneEffect");
    }
}

} // namespace wave32
#undef PAIR
