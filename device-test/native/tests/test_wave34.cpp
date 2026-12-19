// Differential A/B wave 34: upgrade parsial gelombang 4 --
// cluster termurah berikutnya sesudah cache-parse (wave33).
// HEAD aeea557, verified 12.636/18.265.
//
// Cluster terpilih: forward JNI game-service
// (ANDGameService.cpp + war_game_service.cpp). Alasan
// termurah: pola fake-VM wave32 (war_media, 40 simbol) persis
// berlaku lagi -- badan tiap fungsi = EnsureInitialized +
// NVThreadGetCurrentJNIEnv + marshaling argumen + satu
// Call*Method(s_warGameService, methodID-cache, ...) +
// CHECK_JNI_EXCEPTION -- dan satu fixture membuka 53 simbol
// sekaligus, payoff terbesar dari cluster parsial yang
// tersisa. Pembanding yang ditolak: layer forward OSWrapper
// (ANDService/ANDMovie/ANDBilling/war_http/war_billing,
// +-43 simbol, fixture sama tapi payoff lebih kecil) dan
// RwIm2D/CFont (tetap tidak teramati, alasan wave32/33).
//
// Klaim file ini: 53 simbol, 11 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger + seluruh
// native/tests/*.cpp saat ditulis: dari 64 simbol bebas
// kedua TU, 53 diklaim di sini, 11 dikecualikan di bawah),
// dipanggil literal di body case-nya pada cabang pembentuk
// badannya, bukan gate/empty-state saja:
//   w34_gs_ensure             EnsureInitialized            1
//   w34_gs_void_noargs        8 pasang LIB_/War_ void     16
//   w34_gs_bool               Exists/ConnectionStatus     4
//   w34_gs_string_arg         Unlock(War)/Leaderboard/
//                             DeleteSnapshot              5
//   w34_gs_numeric            SubmitScore/Cancel/Submit-
//                             LeaderboardQuery/Refresh    8
//   w34_gs_achievement_lib    LIB_Unlock/Increment +
//                             War_Increment/SignOut       5
//   w34_gs_player_screenshot  GetPlayerName + Screenshot  3
//   w34_gs_multiplayer        AND_* room/send             7
//   w34_gs_notify_achieve     notifyAchievementsLoaded    1
//   w34_gs_notify_conflict    notifyStateConflict +
//                             Java_..._notifyConflict     2
//   w34_gs_notify_leaderboard notifyLeaderboardQuery      1
// Pasang LIB_/War_ diklaim dua-duanya karena keduanya
// dipanggil literal terpisah (LIB_ mayoritas tail-forward
// 4 byte; yang berbadan sendiri -- SignOut clear-cache,
// Unlock/Increment cache-gated -- disapu cabang
// null-cache/miss/hit + clamp steps + probe getter).
//
// Kejujuran bukti (standar wave32): marshaling ADALAH
// seluruh badan native fungsi-fungsi ini; perilaku Java
// Play Games di seberang JNI bukan bagian biner ini dan
// tidak diklaim. Fake env mencatat SEMUA interaksi JNI
// berurutan: AttachCurrentThread (warmup setup),
// NewObject/NewGlobalRef, NewStringUTF/NewByteArray +
// SetByteArrayRegion isi, Call*MethodV (identitas slot
// methodID yang dipakai, thiz, tiap argumen varargs
// menurut bentuk yang TERAMATI di source L01/L02 --
// string/array di-deref isinya, bool sebagai slot int
// hasil promosi varargs, skor/playedTime sebagai jlong),
// nilai balik suntikan (jboolean 0/1/2/255 untuk quirk
// ==1, jstring null/isi untuk GetPlayerName),
// Get/ReleaseStringUTFChars, GetArrayLength,
// GetObjectArrayElement, Get/Release*ArrayElements
// (mode release tercatat), GetByteArrayRegion,
// DeleteLocalRef/DeleteGlobalRef (urutan vs exception
// check berbeda per fungsi, TERAMATI source), dan
// ExceptionCheck/ExceptionDescribe. Log orig vs rev harus
// identik persis, ditambah return value dan probe state
// native (cache achievement via getter verified,
// antrean leaderboard via LIB_LeaderboardQueryFinished
// verified, callback conflict handler adapter).
// Cabang exception disapu per keluarga (preset
// exception=true): yang teramati = ExceptionCheck ->
// ExceptionDescribe; argumen __android_log_print (termasuk
// nomor baris macro) tidak teramati harness dan tidak
// diklaim terbukti -- nomor baris di source L02 berasal
// dari disasm, bukan dari A/B ini.
//
// Seeding (setup, bukan klaim file ini):
// NVThreadInit(fakeVM) + AND_GameServiceInit (mutex kedua
// sisi) + LIB_GameServiceSetConflictHandler(handler
// adapter) kedua sisi; AND_OnAchievementsLoaded +
// getter + LeaderboardQueryFinished sebagai seed/probe
// (sudah verified). KOREKSI batch35 lapis2: storage rev
// TERPISAH (rev_s_warGameService/class/ctor + rev_s_* 31
// slot methodID via revstor_* asm label L02), bukan
// bersama orig. Adapter men-seed per sisi (orig plain +
// rev plain lewat c.rev) dengan sentinel bernama
// slotnya, dan service sisi yang berjalan di-reset ke
// nilai awal preset sebelum tiap sisi agar
// EnsureInitialized kedua sisi sama-sama teramati; probe
// membaca storage sisi terkait. achievements/
// achievementCount/queries/gameServiceMutex juga per
// sisi (L01).
// s_event_globalThiz: orig static 0x8B60C0 by-address via
// anchor TheCamera (c.origAt loader hanya alamat ledger
// fungsi), rev plain; keduanya di-seed nullptr (keadaan
// harness segar, NVEventJNIInit tidak pernah jalan).
// Probe leaderboard memasker queryId copy: orig
// membiarkannya tak terinisialisasi (sampah heap), rev
// menyetel 0 -- field uninit tidak dibandingkan dan
// =0 rev tidak dihapus demi meniru uninit.
//
// Dikecualikan jujur (11, tetap reversed, alasan sama
// dengan penolakan NativeNotifyNetworkChange wave32:
// efeknya tidak terbedakan secara teramati):
// LIB_GameServiceUpdate (dispatch OS_ApplicationEvent
// tipe 12-19 jatuh ke default no-op kedua sisi; parameter
// event + urutan flag tak teramati), AND_OnStateLoaded/
// AND_OnSnapshotLoading/AND_OnSnapshotSelected/
// AND_OnSnapshotCountLoaded dan WarGameService_notify
// SignInChange/SignInFailed/StateLoaded/SnapshotLoading/
// SnapshotSelected/SnapshotCountLoaded (tulis flag/buffer
// _ZL orig yang tak terbaca; separuh marshaling notify*
// saja tidak cukup untuk klaim badan penuh). Simbol
// kedua TU yang sudah diklaim case lain tapi never-pass
// (SaveToCloud/SaveSnapshot/SaveScreenshot/OnSignIn*)
// tidak diklaim ulang di sini.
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
#include <initializer_list>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace wave34 {

using u8 = uint8_t;

#define PAIR(mangled, o, r)                                            \
    do {                                                               \
        if (!c.pair(mangled, o, r)) return;                            \
    } while (0)

// ------------------------------------------------ fake JNI recorder
// Slot env TERAMATI (L02WarGameService.h, offset/8):
// ExceptionDescribe 16, NewGlobalRef 21, DeleteGlobalRef
// 22, DeleteLocalRef 23, NewObjectV 29, CallObjectMethodV
// 35, CallBooleanMethodV 38, CallVoidMethodV 62,
// NewStringUTF 167, GetStringUTFChars 169,
// ReleaseStringUTFChars 170, GetArrayLength 171,
// GetObjectArrayElement 173, NewByteArray 176,
// GetBooleanArrayElements 183, GetIntArrayElements 187,
// GetFloatArrayElements 189, ReleaseBooleanArrayElements
// 191, ReleaseIntArrayElements 195, GetByteArrayRegion
// 200, SetByteArrayRegion 208, ExceptionCheck 228.
// VM: AttachCurrentThread 4, DetachCurrentThread 5,
// GetEnv 6 (preseden wave32).
struct Method {
    std::string name;
};
struct FakeObj {
    int id = 0;
    bool isString = false;
    std::string utf;
    int len = 0; // GetArrayLength
    std::vector<u8> bytes;
    std::vector<FakeObj*> elems;
    std::vector<u8> boolElems;
    std::vector<int> intElems;
    std::vector<float> floatElems;
};
struct Preset {
    bool exception = false;
    int retBool = 1;
    bool retNull = false;
    std::string retString;
    bool startNull = false;     // s_warGameService awal null
    bool nullNewObject = false; // NewObject balik null
    std::string resolved;       // isi resolved conflict handler
};

// Bentuk argumen varargs per slot methodID, TERAMATI dari
// call site L02: o=objek/string/array, i=slot int (termasuk
// bool hasil promosi varargs), j=jlong.
const std::map<std::string, std::string>& shapes() {
    static const std::map<std::string, std::string> m = {
        {"s_unlockAchievement", "o"}, {"s_incrementAchievement", "oi"},
        {"s_showLeaderboard", "o"},   {"s_submitScore", "oj"},
        {"s_SubmitLeaderboardQueryMethod", "oiiiii"},
        {"s_CancelLeaderboardQueryMethod", "i"},
        {"s_refreshData", "i"},       {"s_resolveState", "oo"},
        {"s_saveToCloud", "o"},       {"s_saveSnapshot", "oooj"},
        {"s_deleteSnapshot", "o"},    {"s_saveScreenshot", "o"},
        {"s_startInvitedGame", "i"},  {"s_sendData", "ooi"},
    };
    return m;
}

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
int g_serviceSentinel = 0;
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
    if (p == &g_serviceSentinel) return "service";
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
Method* methodSentinel(const std::string& name) {
    auto it = methods().find(name);
    if (it == methods().end()) {
        auto m = std::make_unique<Method>();
        m->name = name;
        it = methods().emplace(name, std::move(m)).first;
    }
    return it->second.get();
}
std::string methodDesc(void* mid) {
    Method* m = static_cast<Method*>(mid);
    return m ? m->name : std::string("null");
}

// Fixture array untuk notify*: dibuat sesudah resetFake di
// dalam run sisi, urutan id sama kedua sisi. Vektor elemen
// dialokasi minimal 1 agar pointer elemen tak pernah null
// untuk array len 0.
void* makeString(const std::string& s) { return newObj(true, s); }
void* makeStringArray(const std::vector<std::string>& v) {
    FakeObj* a = newObj(false, "");
    a->len = static_cast<int>(v.size());
    for (const auto& s : v) a->elems.push_back(newObj(true, s));
    return a;
}
void* makeBoolArray(const std::vector<int>& v) {
    FakeObj* a = newObj(false, "");
    a->len = static_cast<int>(v.size());
    a->boolElems.assign(v.empty() ? 1 : v.size(), 0);
    for (size_t i = 0; i < v.size(); ++i)
        a->boolElems[i] = static_cast<u8>(v[i]);
    return a;
}
void* makeIntArray(const std::vector<int>& v) {
    FakeObj* a = newObj(false, "");
    a->len = static_cast<int>(v.size());
    a->intElems = v.empty() ? std::vector<int>{0} : v;
    return a;
}
void* makeFloatArray(const std::vector<float>& v) {
    FakeObj* a = newObj(false, "");
    a->len = static_cast<int>(v.size());
    a->floatElems = v.empty() ? std::vector<float>{0.f} : v;
    return a;
}
void* makeByteArray(const std::string& bytes) {
    FakeObj* a = newObj(false, "");
    a->len = static_cast<int>(bytes.size());
    a->bytes.assign(bytes.begin(), bytes.end());
    return a;
}

std::string logCall(const char* kind, void* thiz, void* mid,
                    va_list ap) {
    std::string s = kind;
    s += " thiz=" + refDesc(thiz) + " mid=" + methodDesc(mid) +
         " args=[";
    std::string shape;
    auto it = shapes().find(methodDesc(mid));
    if (it != shapes().end()) shape = it->second;
    bool first = true;
    for (char t : shape) {
        if (!first) s += ",";
        first = false;
        if (t == 'o') {
            s += refDesc(va_arg(ap, void*));
        } else if (t == 'j') {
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
unsigned char fvCallBooleanMethodV(void*, void* thiz, void* mid,
                                   va_list ap) {
    std::string s = logCall("CallBoolean", thiz, mid, ap);
    s += " ret=" + std::to_string(presetState().retBool);
    g_log.push_back(s);
    return static_cast<unsigned char>(presetState().retBool);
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
void* fvNewObjectV(void*, void* cls, void* mid, va_list ap) {
    void* arg = va_arg(ap, void*);
    std::string s = "NewObject class=" + refDesc(cls) +
                    " ctor=" + methodDesc(mid) +
                    " arg=" + refDesc(arg);
    if (presetState().nullNewObject) {
        g_log.push_back(s + " ret=null");
        return nullptr;
    }
    FakeObj* o = newObj(false, "");
    g_log.push_back(s + " ret=#" + std::to_string(o->id));
    return o;
}
void* fvNewGlobalRef(void*, void* obj) {
    g_log.push_back("NewGlobalRef " + refDesc(obj) + " -> " +
                    refDesc(obj));
    return obj;
}
void fvDeleteGlobalRef(void*, void* obj) {
    g_log.push_back("DeleteGlobalRef " + refDesc(obj));
}
void fvDeleteLocalRef(void*, void* obj) {
    g_log.push_back("DeleteLocalRef " + refDesc(obj));
}
void fvExceptionDescribe(void*) {
    g_log.push_back("ExceptionDescribe");
}
unsigned char fvExceptionCheck(void*) {
    g_log.push_back(std::string("ExceptionCheck -> ") +
                    (presetState().exception ? "1" : "0"));
    return presetState().exception ? 1 : 0;
}
void* fvNewStringUTF(void*, const char* s) {
    FakeObj* o = newObj(true, s ? s : "");
    g_log.push_back("NewStringUTF " +
                    (s ? esc(s) : std::string("(null)")) + " -> #" +
                    std::to_string(o->id));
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
void fvReleaseStringUTFChars(void*, void* str, const char* chars) {
    FakeObj* o = findObj(str);
    bool same = o && chars == o->utf.c_str();
    g_log.push_back("ReleaseStringUTFChars " + refDesc(str) +
                    (same ? " chars=same" : " chars=BAD"));
}
int fvGetArrayLength(void*, void* array) {
    FakeObj* o = findObj(array);
    int n = o ? o->len : -1;
    g_log.push_back("GetArrayLength " + refDesc(array) + " -> " +
                    std::to_string(n));
    return n;
}
void* fvGetObjectArrayElement(void*, void* array, int index) {
    FakeObj* o = findObj(array);
    void* el = nullptr;
    if (o && index >= 0 &&
        index < static_cast<int>(o->elems.size()))
        el = o->elems[static_cast<size_t>(index)];
    g_log.push_back("GetObjectArrayElement " + refDesc(array) +
                    "[" + std::to_string(index) + "] -> " +
                    refDesc(el));
    return el;
}
void* fvNewByteArray(void*, int len) {
    FakeObj* o = newObj(false, "");
    o->len = len;
    g_log.push_back("NewByteArray " + std::to_string(len) +
                    " -> #" + std::to_string(o->id));
    return o;
}
void fvSetByteArrayRegion(void*, void* array, int start, int len,
                          const signed char* buf) {
    std::string s = "SetByteArrayRegion " + refDesc(array) +
                    " start=" + std::to_string(start) +
                    " len=" + std::to_string(len);
    if (!buf) {
        s += " buf=null";
    } else if (len > 0) {
        s += " bytes=" +
             esc(std::string(reinterpret_cast<const char*>(buf),
                             static_cast<size_t>(len)));
    }
    g_log.push_back(s);
}
void fvGetByteArrayRegion(void*, void* array, int start, int len,
                          signed char* buf) {
    FakeObj* o = findObj(array);
    std::string data;
    if (o && buf && len > 0) {
        for (int i = 0; i < len; ++i) {
            u8 b = (start + i >= 0 &&
                    start + i < static_cast<int>(o->bytes.size()))
                       ? o->bytes[static_cast<size_t>(start + i)]
                       : 0;
            buf[i] = static_cast<signed char>(b);
            data += static_cast<char>(b);
        }
    }
    g_log.push_back("GetByteArrayRegion " + refDesc(array) +
                    " start=" + std::to_string(start) +
                    " len=" + std::to_string(len) +
                    " bytes=" + esc(data));
}
unsigned char* fvGetBooleanArrayElements(void*, void* array,
                                         unsigned char* isCopy) {
    FakeObj* o = findObj(array);
    g_log.push_back("GetBooleanArrayElements " + refDesc(array) +
                    (isCopy ? " isCopy=ptr" : " isCopy=null"));
    if (isCopy) *isCopy = 0;
    return o ? o->boolElems.data() : nullptr;
}
int* fvGetIntArrayElements(void*, void* array,
                           unsigned char* isCopy) {
    FakeObj* o = findObj(array);
    g_log.push_back("GetIntArrayElements " + refDesc(array) +
                    (isCopy ? " isCopy=ptr" : " isCopy=null"));
    if (isCopy) *isCopy = 0;
    return o ? o->intElems.data() : nullptr;
}
float* fvGetFloatArrayElements(void*, void* array,
                               unsigned char* isCopy) {
    FakeObj* o = findObj(array);
    g_log.push_back("GetFloatArrayElements " + refDesc(array) +
                    (isCopy ? " isCopy=ptr" : " isCopy=null"));
    if (isCopy) *isCopy = 0;
    return o ? o->floatElems.data() : nullptr;
}
void fvReleaseBooleanArrayElements(void*, void* array,
                                   unsigned char* elems, int mode) {
    FakeObj* o = findObj(array);
    bool same = o && elems == o->boolElems.data();
    g_log.push_back("ReleaseBooleanArrayElements " +
                    refDesc(array) +
                    (same ? " elems=same" : " elems=BAD") +
                    " mode=" + std::to_string(mode));
}
void fvReleaseIntArrayElements(void*, void* array, int* elems,
                               int mode) {
    FakeObj* o = findObj(array);
    bool same = o && elems == o->intElems.data();
    g_log.push_back("ReleaseIntArrayElements " + refDesc(array) +
                    (same ? " elems=same" : " elems=BAD") +
                    " mode=" + std::to_string(mode));
}

struct FakeVmEnv {
    void* envTable[234];
    void* vmTable[8];
    void* envPtr;
    void* vmPtr;
    FakeVmEnv() {
        std::memset(envTable, 0, sizeof envTable);
        std::memset(vmTable, 0, sizeof vmTable);
        envTable[16] = reinterpret_cast<void*>(&fvExceptionDescribe);
        envTable[21] = reinterpret_cast<void*>(&fvNewGlobalRef);
        envTable[22] = reinterpret_cast<void*>(&fvDeleteGlobalRef);
        envTable[23] = reinterpret_cast<void*>(&fvDeleteLocalRef);
        envTable[29] = reinterpret_cast<void*>(&fvNewObjectV);
        envTable[35] = reinterpret_cast<void*>(&fvCallObjectMethodV);
        envTable[38] =
            reinterpret_cast<void*>(&fvCallBooleanMethodV);
        envTable[62] = reinterpret_cast<void*>(&fvCallVoidMethodV);
        envTable[167] = reinterpret_cast<void*>(&fvNewStringUTF);
        envTable[169] =
            reinterpret_cast<void*>(&fvGetStringUTFChars);
        envTable[170] =
            reinterpret_cast<void*>(&fvReleaseStringUTFChars);
        envTable[171] = reinterpret_cast<void*>(&fvGetArrayLength);
        envTable[173] =
            reinterpret_cast<void*>(&fvGetObjectArrayElement);
        envTable[176] = reinterpret_cast<void*>(&fvNewByteArray);
        envTable[183] =
            reinterpret_cast<void*>(&fvGetBooleanArrayElements);
        envTable[187] =
            reinterpret_cast<void*>(&fvGetIntArrayElements);
        envTable[189] =
            reinterpret_cast<void*>(&fvGetFloatArrayElements);
        envTable[191] =
            reinterpret_cast<void*>(&fvReleaseBooleanArrayElements);
        envTable[195] =
            reinterpret_cast<void*>(&fvReleaseIntArrayElements);
        envTable[200] =
            reinterpret_cast<void*>(&fvGetByteArrayRegion);
        envTable[208] =
            reinterpret_cast<void*>(&fvSetByteArrayRegion);
        envTable[228] = reinterpret_cast<void*>(&fvExceptionCheck);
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

// Conflict handler adapter: mencatat argumen, resolved
// selalu di-set (malloc; source free() hasilnya) agar
// jalur resolvedSize==0 dan >0 sama-sama teramati.
void conflictHandler(unsigned char* localData, int localSize,
                     unsigned char* serverData, int serverSize,
                     unsigned char** resolvedData,
                     int* resolvedSize) {
    std::string local(localSize > 0
                          ? reinterpret_cast<const char*>(localData)
                          : "",
                      localSize > 0
                          ? static_cast<size_t>(localSize)
                          : 0);
    std::string server(serverSize > 0
                           ? reinterpret_cast<const char*>(serverData)
                           : "",
                       serverSize > 0
                           ? static_cast<size_t>(serverSize)
                           : 0);
    g_log.push_back("handler local=" + esc(local) +
                    " server=" + esc(server));
    size_t n = presetState().resolved.size();
    unsigned char* buf =
        static_cast<unsigned char*>(std::malloc(n ? n : 1));
    if (n) std::memcpy(buf, presetState().resolved.data(), n);
    *resolvedData = buf;
    *resolvedSize = static_cast<int>(n);
}

// ------------------------------------------------------- fixture
struct QueryArray {
    int capacity;
    int count;
    void* data;
};
struct LeaderboardCopy {
    int queryId;
    int count;
    float* scores;
    char** names;
};
struct Sides {
    void** service[2] = {}; // storage per sisi (header)
    void** achievements[2] = {};
    int* achCount[2] = {};
    QueryArray* queries[2] = {};
    using OnAchFn = void (*)(int, const char**, bool*, int*, int*);
    using StepsFn = int (*)(const char*);
    using UnlockedFn = bool (*)(const char*);
    using FinishedFn = bool (*)(int, void**);
    OnAchFn onAch[2] = {};
    StepsFn getSteps[2] = {};
    UnlockedFn isUnlocked[2] = {};
    FinishedFn finished[2] = {};
    bool ok = false;
};

bool setup(dt::Ctx& c, Sides& s) {
    using InitFn = void (*)(void*);
    using EnvFn = void* (*)();
    using VoidFn = void (*)();
    using HandlerFn = void (*)(void (*)(unsigned char*, int,
                                        unsigned char*, int,
                                        unsigned char**, int*));
    InitFn oThreadInit, rThreadInit;
    EnvFn oEnv, rEnv;
    VoidFn oGsInit, rGsInit;
    HandlerFn oSetHandler, rSetHandler;
    if (!c.pair("_Z12NVThreadInitP7_JavaVM", oThreadInit,
                rThreadInit))
        return false;
    if (!c.pair("_Z24NVThreadGetCurrentJNIEnvv", oEnv, rEnv))
        return false;
    if (!c.pair("_Z19AND_GameServiceInitv", oGsInit, rGsInit))
        return false;
    if (!c.pair("_Z33LIB_GameServiceSetConflictHandlerPFvPhiS_iPS_PiE",
                oSetHandler, rSetHandler))
        return false;
    if (!c.pair("_Z24AND_OnAchievementsLoadediPPKcPbPiS3_",
                s.onAch[0], s.onAch[1]))
        return false;
    if (!c.pair("_Z41LIB_GameServiceGetAchievementCurrentStepsPKc",
                s.getSteps[0], s.getSteps[1]))
        return false;
    if (!c.pair("_Z36LIB_GameServiceIsAchievementUnlockedPKc",
                s.isUnlocked[0], s.isUnlocked[1]))
        return false;
    if (!c.pair("_Z28LIB_LeaderboardQueryFinishediRP18LeaderboardQuerySt",
                s.finished[0], s.finished[1]))
        return false;
    FakeVmEnv& fv = FakeVmEnv::instance();
    oThreadInit(&fv.vmPtr);
    rThreadInit(&fv.vmPtr);
    oGsInit();
    rGsInit();
    oSetHandler(&conflictHandler);
    rSetHandler(&conflictHandler);
    // Storage per sisi: orig plain, rev plain (rev_s_*).
    for (int side = 0; side < 2; ++side) {
        auto sym = [&](const char* name) {
            return side ? c.rev<void**>(name)
                        : c.orig<void**>(name);
        };
        s.service[side] = sym("s_warGameService");
        void** cls = sym("s_warGameService_class");
        void** ctor = sym("s_warGameService_ctor");
        if (!s.service[side] || !cls || !ctor) {
            c.check(false,
                    side ? "w34 rev s_warGameService/class/ctor"
                         : "w34 orig s_warGameService/class/ctor");
            return false;
        }
        *cls = &g_classSentinel;
        *ctor = methodSentinel("s_warGameService_ctor");
    }
    static const char* kSlots[] = {
        "s_showSignInUI",   "s_signOut",
        "s_showAchievementList", "s_getConnectionStatus",
        "s_GameServiceExists",   "s_unlockAchievement",
        "s_incrementAchievement", "s_showLeaderboards",
        "s_showLeaderboard",     "s_submitScore",
        "s_SubmitLeaderboardQueryMethod",
        "s_CancelLeaderboardQueryMethod", "s_refreshData",
        "s_resolveState",   "s_saveToCloud",
        "s_loadFromCloud",  "s_showSnapshotList",
        "s_loadSnapshot",   "s_loadSnapshotCount",
        "s_saveSnapshot",   "s_deleteSnapshot",
        "s_deleteAllSnapshots", "s_saveScreenshot",
        "s_getPlayerName",  "s_startQuickGame",
        "s_startInvitedGame", "s_invitePlayers",
        "s_sendData",       "s_leaveRoom",
        "s_updateMuliplayer", "s_setPopupView",
    };
    for (int side = 0; side < 2; ++side) {
        for (const char* name : kSlots) {
            void** slot = side ? c.rev<void**>(name)
                               : c.orig<void**>(name);
            if (!slot) {
                c.check(false,
                        (std::string(side ? "w34 rev " : "w34 orig ") +
                         name)
                            .c_str());
                return false;
            }
            *slot = methodSentinel(name);
        }
    }
    // s_event_globalThiz per sisi = nullptr: orig static
    // 0x8B60C0 by-address via anchor TheCamera (dynsym
    // 0xBBA8D0), rev plain.
    unsigned char* anchor = c.orig<unsigned char*>("TheCamera");
    void** origThiz =
        anchor ? reinterpret_cast<void**>(anchor - 0xBBA8D0 +
                                          0x8B60C0)
               : nullptr;
    void** revThiz = c.rev<void**>("s_event_globalThiz");
    if (!origThiz || !revThiz) {
        c.check(false, origThiz ? "w34 rev s_event_globalThiz"
                                : "w34 orig s_event_globalThiz@0x8B60C0");
        return false;
    }
    *origThiz = nullptr;
    *revThiz = nullptr;
    s.achievements[0] = c.orig<void**>("achievements");
    s.achievements[1] = c.rev<void**>("achievements");
    s.achCount[0] = c.orig<int*>("achievementCount");
    s.achCount[1] = c.rev<int*>("achievementCount");
    s.queries[0] = c.orig<QueryArray*>("queries");
    s.queries[1] = c.rev<QueryArray*>("queries");
    for (int side = 0; side < 2; ++side) {
        if (!s.achievements[side] || !s.achCount[side] ||
            !s.queries[side]) {
            c.check(false, "w34 global cache/queries tidak ada");
            return false;
        }
        *s.achievements[side] = nullptr;
        *s.achCount[side] = 0;
        s.queries[side]->capacity = 0;
        s.queries[side]->count = 0;
        s.queries[side]->data = nullptr;
    }
    // Warmup: AttachCurrentThread sekali per sisi di sini.
    resetFake();
    void* eo = oEnv();
    resetFake();
    void* er = rEnv();
    c.check(eo == &fv.envPtr && er == &fv.envPtr,
            "w34 env kedua sisi = fake env");
    s.ok = true;
    return true;
}

struct Outcome {
    std::vector<std::string> log;
    std::string ret;
};
template <typename F>
Outcome runSide(Sides& s, int side, const Preset& preset, F&& f) {
    resetFake();
    presetState() = preset;
    *s.service[side] = preset.startNull
                     ? nullptr
                     : static_cast<void*>(&g_serviceSentinel);
    std::string ret = f(side);
    return {g_log, ret};
}
void compare(dt::Ctx& c, const Outcome& o, const Outcome& r,
             const char* what) {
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
    } else if (o.ret == r.ret) {
        c.check(true, what);
    }
}
template <typename F>
void compare2(dt::Ctx& c, Sides& s, const Preset& p,
              const char* what, F&& f) {
    compare(c, runSide(s, 0, p, f), runSide(s, 1, p, f), what);
}
std::string retBool(bool v) { return v ? "b:1" : "b:0"; }

// Seed cache achievement per sisi lewat fungsi verified
// (tanpa log JNI, jadi log terukur tidak tercemar).
void seedCache(Sides& s, int side) {
    const char* ids[] = {"ach_a", "ach_b"};
    bool unlocked[] = {true, false};
    int cur[] = {3, 0};
    int total[] = {10, 5};
    s.onAch[side](2, ids, unlocked, cur, total);
}
void clearCacheGlobals(Sides& s, int side) {
    // Sengaja leak cache lama: cabang achievements==nullptr.
    *s.achievements[side] = nullptr;
    *s.achCount[side] = 0;
}
std::string cacheProbe(Sides& s, int side) {
    return " steps_a=" +
           std::to_string(s.getSteps[side]("ach_a")) +
           " steps_b=" +
           std::to_string(s.getSteps[side]("ach_b")) +
           " steps_miss=" +
           std::to_string(s.getSteps[side]("ach_zz")) +
           " unl_a=" + (s.isUnlocked[side]("ach_a") ? "1" : "0") +
           " ach_null=" +
           (*s.achievements[side] ? "0" : "1") +
           " count=" + std::to_string(*s.achCount[side]);
}

// ------------------------------------------------------------- cases
DT_TEST(wave34, w34_gs_ensure,
        "_Z32WarGameService_EnsureInitializedv") {
    Sides s;
    if (!setup(c, s)) return;
    using VoidFn = void (*)();
    VoidFn fn[2];
    PAIR("_Z32WarGameService_EnsureInitializedv", fn[0], fn[1]);
    auto call = [&](int side) {
        fn[side]();
        return "service=" + refDesc(*s.service[side]);
    };
    Preset p;
    p.startNull = true;
    compare2(c, s, p, "Ensure create", call);
    p.exception = true;
    compare2(c, s, p, "Ensure create+exception", call);
    p = Preset{};
    p.startNull = true;
    p.nullNewObject = true;
    compare2(c, s, p, "Ensure NewObject null", call);
    p = Preset{};
    compare2(c, s, p, "Ensure sudah ada", call);
    p.exception = true;
    compare2(c, s, p, "Ensure sudah ada+exception", call);
}

DT_TEST(wave34, w34_gs_void_noargs,
        "_Z27LIB_GameServiceShowSignInUIv",
        "_Z27WarGameService_ShowSignInUIv",
        "_Z34LIB_GameServiceShowAchievementListv",
        "_Z34WarGameService_ShowAchievementListv",
        "_Z28LIB_GameServiceLoadFromCloudv",
        "_Z28WarGameService_LoadFromCloudv",
        "_Z31LIB_GameServiceShowLeaderboardsv",
        "_Z31WarGameService_ShowLeaderboardsv",
        "_Z31LIB_GameServiceShowSnapshotListv",
        "_Z31WarGameService_ShowSnapshotListv",
        "_Z27LIB_GameServiceLoadSnapshotv",
        "_Z27WarGameService_LoadSnapshotv",
        "_Z32LIB_GameServiceLoadSnapshotCountv",
        "_Z32WarGameService_LoadSnapshotCountv",
        "_Z33LIB_GameServiceDeleteAllSnapshotsv",
        "_Z33WarGameService_DeleteAllSnapshotsv") {
    Sides s;
    if (!setup(c, s)) return;
    using VoidFn = void (*)();
    struct Pair {
        const char* lib;
        const char* war;
        const char* what;
        VoidFn fn[2][2]; // [lib/war][side]
    };
    Pair pairs[] = {
        {"_Z27LIB_GameServiceShowSignInUIv",
         "_Z27WarGameService_ShowSignInUIv", "ShowSignInUI", {}},
        {"_Z34LIB_GameServiceShowAchievementListv",
         "_Z34WarGameService_ShowAchievementListv",
         "ShowAchievementList", {}},
        {"_Z28LIB_GameServiceLoadFromCloudv",
         "_Z28WarGameService_LoadFromCloudv", "LoadFromCloud", {}},
        {"_Z31LIB_GameServiceShowLeaderboardsv",
         "_Z31WarGameService_ShowLeaderboardsv",
         "ShowLeaderboards", {}},
        {"_Z31LIB_GameServiceShowSnapshotListv",
         "_Z31WarGameService_ShowSnapshotListv",
         "ShowSnapshotList", {}},
        {"_Z27LIB_GameServiceLoadSnapshotv",
         "_Z27WarGameService_LoadSnapshotv", "LoadSnapshot", {}},
        {"_Z32LIB_GameServiceLoadSnapshotCountv",
         "_Z32WarGameService_LoadSnapshotCountv",
         "LoadSnapshotCount", {}},
        {"_Z33LIB_GameServiceDeleteAllSnapshotsv",
         "_Z33WarGameService_DeleteAllSnapshotsv",
         "DeleteAllSnapshots", {}},
    };
    for (auto& pr : pairs) {
        PAIR(pr.lib, pr.fn[0][0], pr.fn[0][1]);
        PAIR(pr.war, pr.fn[1][0], pr.fn[1][1]);
    }
    for (auto& pr : pairs) {
        for (int which = 0; which < 2; ++which) {
            compare2(c, s, Preset{}, pr.what, [&](int side) {
                pr.fn[which][side]();
                return std::string("v");
            });
        }
        Preset pe;
        pe.exception = true;
        compare2(c, s, pe, pr.what, [&](int side) {
            pr.fn[1][side]();
            return std::string("v");
        });
    }
    // Forward dari service null: EnsureInitialized inline
    // teramati di dalam forward.
    Preset pn;
    pn.startNull = true;
    compare2(c, s, pn, "ShowSignInUI service null",
             [&](int side) {
                 pairs[0].fn[0][side]();
                 return "service=" + refDesc(*s.service[side]);
             });
}

DT_TEST(wave34, w34_gs_bool, "_Z21LIB_GameServiceExistsv",
        "_Z32WarGameService_GameServiceExistsv",
        "_Z31LIB_GameServiceConnectionStatusv",
        "_Z34WarGameService_GetConnectionStatusv") {
    Sides s;
    if (!setup(c, s)) return;
    using BoolFn = bool (*)();
    BoolFn fn[2][2];
    PAIR("_Z21LIB_GameServiceExistsv", fn[0][0], fn[0][1]);
    PAIR("_Z32WarGameService_GameServiceExistsv", fn[1][0],
         fn[1][1]);
    BoolFn gn[2][2];
    PAIR("_Z31LIB_GameServiceConnectionStatusv", gn[0][0],
         gn[0][1]);
    PAIR("_Z34WarGameService_GetConnectionStatusv", gn[1][0],
         gn[1][1]);
    for (int v : {0, 1, 2, 255}) {
        Preset p;
        p.retBool = v;
        for (int which = 0; which < 2; ++which) {
            compare2(c, s, p, "Exists", [&](int side) {
                return retBool(fn[which][side]());
            });
            compare2(c, s, p, "ConnectionStatus", [&](int side) {
                return retBool(gn[which][side]());
            });
        }
    }
    Preset pe;
    pe.exception = true;
    compare2(c, s, pe, "Exists+exception", [&](int side) {
        return retBool(fn[1][side]());
    });
}

DT_TEST(wave34, w34_gs_string_arg,
        "_Z32WarGameService_UnlockAchievementPKc",
        "_Z30LIB_GameServiceShowLeaderboardPKc",
        "_Z30WarGameService_ShowLeaderboardPKc",
        "_Z29LIB_GameServiceDeleteSnapshotPKc",
        "_Z29WarGameService_DeleteSnapshotPKc") {
    Sides s;
    if (!setup(c, s)) return;
    using StrFn = void (*)(const char*);
    StrFn unlock[2], board[2][2], del[2][2];
    PAIR("_Z32WarGameService_UnlockAchievementPKc", unlock[0],
         unlock[1]);
    PAIR("_Z30LIB_GameServiceShowLeaderboardPKc", board[0][0],
         board[0][1]);
    PAIR("_Z30WarGameService_ShowLeaderboardPKc", board[1][0],
         board[1][1]);
    PAIR("_Z29LIB_GameServiceDeleteSnapshotPKc", del[0][0],
         del[0][1]);
    PAIR("_Z29WarGameService_DeleteSnapshotPKc", del[1][0],
         del[1][1]);
    std::string longId(200, 'x');
    const char* ids[] = {"", "ach_1", longId.c_str(),
                         "snap-\xc3\xa9\xe2\x82\xac"};
    for (const char* id : ids) {
        compare2(c, s, Preset{}, "War Unlock", [&](int side) {
            unlock[side](id);
            return std::string("v");
        });
        for (int which = 0; which < 2; ++which) {
            compare2(c, s, Preset{}, "ShowLeaderboard",
                     [&](int side) {
                         board[which][side](id);
                         return std::string("v");
                     });
            compare2(c, s, Preset{}, "DeleteSnapshot",
                     [&](int side) {
                         del[which][side](id);
                         return std::string("v");
                     });
        }
    }
    // Urutan DeleteLocalRef vs exception check beda:
    // Unlock delete-dulu, DeleteSnapshot check-dulu.
    Preset pe;
    pe.exception = true;
    compare2(c, s, pe, "War Unlock+exception", [&](int side) {
        unlock[side]("ach_1");
        return std::string("v");
    });
    compare2(c, s, pe, "DeleteSnapshot+exception",
             [&](int side) {
                 del[1][side]("snap1");
                 return std::string("v");
             });
}

DT_TEST(wave34, w34_gs_numeric,
        "_Z26LIB_GameServiceSubmitScorePKcx",
        "_Z26WarGameService_SubmitScorePKcx",
        "_Z37LIB_GameServiceCancelLeaderboardQueryi",
        "_Z37WarGameService_CancelLeaderboardQueryi",
        "_Z37LIB_GameServiceSubmitLeaderboardQueryPKciiibb",
        "_Z37WarGameService_SubmitLeaderboardQueryPKciiibb",
        "_Z26LIB_GameServiceRefreshDatab",
        "_Z26WarGameService_RefreshDatab") {
    Sides s;
    if (!setup(c, s)) return;
    using ScoreFn = void (*)(const char*, long long);
    using IntFn = void (*)(int);
    using QueryFn = void (*)(const char*, int, int, int, bool,
                             bool);
    using BoolFn = void (*)(bool);
    ScoreFn score[2][2];
    IntFn cancel[2][2];
    QueryFn query[2][2];
    BoolFn refresh[2][2];
    PAIR("_Z26LIB_GameServiceSubmitScorePKcx", score[0][0],
         score[0][1]);
    PAIR("_Z26WarGameService_SubmitScorePKcx", score[1][0],
         score[1][1]);
    PAIR("_Z37LIB_GameServiceCancelLeaderboardQueryi",
         cancel[0][0], cancel[0][1]);
    PAIR("_Z37WarGameService_CancelLeaderboardQueryi",
         cancel[1][0], cancel[1][1]);
    PAIR("_Z37LIB_GameServiceSubmitLeaderboardQueryPKciiibb",
         query[0][0], query[0][1]);
    PAIR("_Z37WarGameService_SubmitLeaderboardQueryPKciiibb",
         query[1][0], query[1][1]);
    PAIR("_Z26LIB_GameServiceRefreshDatab", refresh[0][0],
         refresh[0][1]);
    PAIR("_Z26WarGameService_RefreshDatab", refresh[1][0],
         refresh[1][1]);
    for (long long v :
         {0LL, -1LL, 1234567890123LL, 9223372036854775807LL,
          (-9223372036854775807LL - 1)}) {
        for (int which = 0; which < 2; ++which)
            compare2(c, s, Preset{}, "SubmitScore",
                     [&](int side) {
                         score[which][side]("lb_1", v);
                         return std::string("v");
                     });
    }
    for (int v : {0, -7, 42}) {
        for (int which = 0; which < 2; ++which)
            compare2(c, s, Preset{}, "CancelLeaderboardQuery",
                     [&](int side) {
                         cancel[which][side](v);
                         return std::string("v");
                     });
    }
    struct Q {
        const char* id;
        int start, count, span;
        bool friends, asc;
    };
    for (Q q : {Q{"lb", 0, 10, 0, false, false},
                Q{"lb2", -5, 0, 2, true, false},
                Q{"", 100, 1000, -1, false, true},
                Q{"lb", 1, 1, 1, true, true}}) {
        for (int which = 0; which < 2; ++which)
            compare2(c, s, Preset{}, "SubmitLeaderboardQuery",
                     [&](int side) {
                         query[which][side](q.id, q.start,
                                            q.count, q.span,
                                            q.friends, q.asc);
                         return std::string("v");
                     });
    }
    for (bool b : {false, true}) {
        for (int which = 0; which < 2; ++which)
            compare2(c, s, Preset{}, "RefreshData",
                     [&](int side) {
                         refresh[which][side](b);
                         return std::string("v");
                     });
    }
    Preset pe;
    pe.exception = true;
    compare2(c, s, pe, "SubmitScore+exception", [&](int side) {
        score[1][side]("lb_1", 7);
        return std::string("v");
    });
}

DT_TEST(wave34, w34_gs_achievement_lib,
        "_Z32LIB_GameServiceUnlockAchievementPKc",
        "_Z35LIB_GameServiceIncrementAchievementPKci",
        "_Z35WarGameService_IncrementAchievementPKci",
        "_Z22LIB_GameServiceSignOutv",
        "_Z22WarGameService_SignOutv") {
    Sides s;
    if (!setup(c, s)) return;
    using StrFn = void (*)(const char*);
    using IncFn = void (*)(const char*, int);
    using VoidFn = void (*)();
    StrFn unlock[2];
    IncFn incLib[2], incWar[2];
    VoidFn signLib[2], signWar[2];
    PAIR("_Z32LIB_GameServiceUnlockAchievementPKc", unlock[0],
         unlock[1]);
    PAIR("_Z35LIB_GameServiceIncrementAchievementPKci", incLib[0],
         incLib[1]);
    PAIR("_Z35WarGameService_IncrementAchievementPKci", incWar[0],
         incWar[1]);
    PAIR("_Z22LIB_GameServiceSignOutv", signLib[0], signLib[1]);
    PAIR("_Z22WarGameService_SignOutv", signWar[0], signWar[1]);

    // LIB Unlock: cache null / miss / hit.
    compare2(c, s, Preset{}, "LIB Unlock cache null",
             [&](int side) {
                 clearCacheGlobals(s, side);
                 unlock[side]("ach_a");
                 return cacheProbe(s, side);
             });
    compare2(c, s, Preset{}, "LIB Unlock miss", [&](int side) {
        seedCache(s, side);
        unlock[side]("ach_zz");
        return cacheProbe(s, side);
    });
    compare2(c, s, Preset{}, "LIB Unlock hit", [&](int side) {
        seedCache(s, side);
        unlock[side]("ach_b");
        return cacheProbe(s, side);
    });
    // War Increment langsung + LIB Increment cabang/clamp.
    compare2(c, s, Preset{}, "War Increment", [&](int side) {
        incWar[side]("ach_a", -3);
        return std::string("v");
    });
    compare2(c, s, Preset{}, "LIB Increment cache null",
             [&](int side) {
                 clearCacheGlobals(s, side);
                 incLib[side]("ach_a", 4);
                 return cacheProbe(s, side);
             });
    compare2(c, s, Preset{}, "LIB Increment miss",
             [&](int side) {
                 seedCache(s, side);
                 incLib[side]("ach_zz", 4);
                 return cacheProbe(s, side);
             });
    for (int amount : {0, 4, 100, -5}) {
        compare2(c, s, Preset{}, "LIB Increment hit",
                 [&](int side) {
                     seedCache(s, side);
                     incLib[side]("ach_a", amount);
                     return cacheProbe(s, side);
                 });
    }
    // SignOut: War saja (cache utuh) vs LIB (cache bersih),
    // dan LIB dari cache null.
    compare2(c, s, Preset{}, "War SignOut", [&](int side) {
        seedCache(s, side);
        signWar[side]();
        return cacheProbe(s, side);
    });
    compare2(c, s, Preset{}, "LIB SignOut", [&](int side) {
        seedCache(s, side);
        signLib[side]();
        return cacheProbe(s, side);
    });
    compare2(c, s, Preset{}, "LIB SignOut cache null",
             [&](int side) {
                 clearCacheGlobals(s, side);
                 signLib[side]();
                 return cacheProbe(s, side);
             });
}

DT_TEST(wave34, w34_gs_player_screenshot,
        "_Z28LIB_GameServiceGetPlayerNamev",
        "_Z28WarGameService_GetPlayerNamev",
        "_Z21LIB_ScreenshotSetDataPKvi") {
    Sides s;
    if (!setup(c, s)) return;
    using NameFn = const char* (*)();
    using ShotFn = void (*)(const void*, int);
    NameFn name[2][2];
    ShotFn shot[2];
    PAIR("_Z28LIB_GameServiceGetPlayerNamev", name[0][0],
         name[0][1]);
    PAIR("_Z28WarGameService_GetPlayerNamev", name[1][0],
         name[1][1]);
    PAIR("_Z21LIB_ScreenshotSetDataPKvi", shot[0], shot[1]);
    struct NP {
        bool nullRet;
        const char* str;
    };
    for (NP np : {NP{true, ""}, NP{false, ""},
                  NP{false, "Farhan"},
                  NP{false, "nama-\xc3\xa9-panjang-sekali"}}) {
        Preset p;
        p.retNull = np.nullRet;
        p.retString = np.str;
        for (int which = 0; which < 2; ++which)
            compare2(c, s, p, "GetPlayerName", [&](int side) {
                const char* r = name[which][side]();
                std::string out = r ? esc(r) : "null";
                if (!np.nullRet) std::free(const_cast<char*>(r));
                return out;
            });
    }
    Preset pe;
    pe.exception = true;
    pe.retString = "X";
    compare2(c, s, pe, "GetPlayerName+exception",
             [&](int side) {
                 const char* r = name[1][side]();
                 std::string out = r ? esc(r) : "null";
                 std::free(const_cast<char*>(r));
                 return out;
             });
    std::string bytes("\x89PNG\x00\x01\x02", 7);
    bytes += std::string(10, '\x7f');
    for (int n : {0, 1, 17}) {
        compare2(c, s, Preset{}, "ScreenshotSetData",
                 [&](int side) {
                     shot[side](bytes.data(), n);
                     return std::string("v");
                 });
    }
    // SaveScreenshot check-dulu baru DeleteLocalRef.
    compare2(c, s, pe, "ScreenshotSetData+exception",
             [&](int side) {
                 shot[side](bytes.data(), 7);
                 return std::string("v");
             });
}

DT_TEST(wave34, w34_gs_multiplayer, "_Z20AND_StartInvitedGameb",
        "_Z18AND_StartQuickGamev", "_Z16AND_SetPopupViewv",
        "_Z13AND_LeaveRoomv", "_Z20AND_UpdateMuliplayerv",
        "_Z17AND_InvitePLayersv",
        "_Z12AND_SendDataPKcPKhjb") {
    Sides s;
    if (!setup(c, s)) return;
    using BoolFn = void (*)(bool);
    using VoidFn = void (*)();
    using SendFn = void (*)(const char*, const u8*, unsigned int,
                            bool);
    BoolFn invited[2];
    VoidFn voids[5][2];
    SendFn send[2];
    PAIR("_Z20AND_StartInvitedGameb", invited[0], invited[1]);
    PAIR("_Z18AND_StartQuickGamev", voids[0][0], voids[0][1]);
    PAIR("_Z16AND_SetPopupViewv", voids[1][0], voids[1][1]);
    PAIR("_Z13AND_LeaveRoomv", voids[2][0], voids[2][1]);
    PAIR("_Z20AND_UpdateMuliplayerv", voids[3][0], voids[3][1]);
    PAIR("_Z17AND_InvitePLayersv", voids[4][0], voids[4][1]);
    PAIR("_Z12AND_SendDataPKcPKhjb", send[0], send[1]);
    const char* names[] = {"StartQuickGame", "SetPopupView",
                           "LeaveRoom", "UpdateMuliplayer",
                           "InvitePLayers"};
    for (bool b : {false, true})
        compare2(c, s, Preset{}, "StartInvitedGame",
                 [&](int side) {
                     invited[side](b);
                     return std::string("v");
                 });
    for (int i = 0; i < 5; ++i)
        compare2(c, s, Preset{}, names[i], [&](int side) {
            voids[i][side]();
            return std::string("v");
        });
    std::string data("\x00\x01\x02\x03", 4);
    data += std::string(13, '\x55');
    struct SD {
        const char* player;
        unsigned int n;
        bool reliable;
    };
    for (SD sd : {SD{"p1", 0, false}, SD{"p2", 1, true},
                  SD{"", 17, true}, SD{"player-xyz", 4, false}}) {
        compare2(c, s, Preset{}, "SendData", [&](int side) {
            send[side](sd.player,
                       reinterpret_cast<const u8*>(data.data()),
                       sd.n, sd.reliable);
            return std::string("v");
        });
    }
    Preset pe;
    pe.exception = true;
    compare2(c, s, pe, "SendData+exception", [&](int side) {
        send[side]("p1",
                   reinterpret_cast<const u8*>(data.data()), 4,
                   true);
        return std::string("v");
    });
    compare2(c, s, pe, "LeaveRoom+exception", [&](int side) {
        voids[2][side]();
        return std::string("v");
    });
}

DT_TEST(wave34, w34_gs_notify_achievements,
        "_Z39WarGameService_notifyAchievementsLoadedP7_JNIEnvP8_jobjectP13_jobjectArrayP14_jbooleanArrayP10_jintArrayS8_") {
    Sides s;
    if (!setup(c, s)) return;
    using NotifyFn = void (*)(void*, void*, void*, void*, void*,
                              void*);
    NotifyFn fn[2];
    PAIR("_Z39WarGameService_notifyAchievementsLoadedP7_JNIEnvP8_jobjectP13_jobjectArrayP14_jbooleanArrayP10_jintArrayS8_",
         fn[0], fn[1]);
    void* env = &FakeVmEnv::instance().envPtr;
    struct V {
        std::vector<std::string> ids;
        std::vector<int> unlocked, cur, total;
    };
    std::vector<V> variants = {
        {{"ach_a", "ach_b", "ach_c"}, {1, 0, 1}, {3, 0, 9},
         {10, 5, 9}},
        {{}, {}, {}, {}},
        {{"solo"}, {0}, {-2}, {7}},
    };
    for (const V& v : variants) {
        compare2(c, s, Preset{}, "notifyAchievementsLoaded",
                 [&](int side) {
                     fn[side](env, nullptr,
                              makeStringArray(v.ids),
                              makeBoolArray(v.unlocked),
                              makeIntArray(v.cur),
                              makeIntArray(v.total));
                     std::string out = "probe";
                     for (const auto& id : v.ids)
                         out += " " + id + "=" +
                                std::to_string(
                                    s.getSteps[side](id.c_str())) +
                                "/" +
                                (s.isUnlocked[side](id.c_str())
                                     ? "1"
                                     : "0");
                     out += " miss=" +
                            std::to_string(
                                s.getSteps[side]("ach_zz")) +
                            " count=" +
                            std::to_string(*s.achCount[side]);
                     return out;
                 });
    }
    Preset pe;
    pe.exception = true;
    compare2(c, s, pe, "notifyAchievementsLoaded+exception",
             [&](int side) {
                 fn[side](env, nullptr,
                          makeStringArray({"ach_a", "ach_b"}),
                          makeBoolArray({1, 0}),
                          makeIntArray({1, 2}),
                          makeIntArray({4, 4}));
                 return "count=" +
                        std::to_string(*s.achCount[side]);
             });
}

DT_TEST(wave34, w34_gs_notify_conflict,
        "_Z34WarGameService_notifyStateConflictP7_JNIEnvP8_jobjectiP8_jstringP11_jbyteArrayS6_",
        "_Z58Java_com_wardrumstudios_utils_WarGameSerice_notifyConflictP7_JNIEnvP8_jobjectP11_jbyteArrayS4_") {
    Sides s;
    if (!setup(c, s)) return;
    using ConflictFn = void (*)(void*, void*, int, void*, void*,
                                void*);
    using JavaFn = void (*)(void*, void*, void*, void*);
    ConflictFn fn[2];
    JavaFn java[2];
    PAIR("_Z34WarGameService_notifyStateConflictP7_JNIEnvP8_jobjectiP8_jstringP11_jbyteArrayS6_",
         fn[0], fn[1]);
    PAIR("_Z58Java_com_wardrumstudios_utils_WarGameSerice_notifyConflictP7_JNIEnvP8_jobjectP11_jbyteArrayS4_",
         java[0], java[1]);
    void* env = &FakeVmEnv::instance().envPtr;
    struct V {
        const char* name;
        std::string local, server, resolved;
        int key;
    };
    std::vector<V> variants = {
        {"save1", "LOCAL", "SERVER!", "RESOLVED", 0},
        {"save2", "", "S", "", 7},
        {"", std::string("\x00\x01", 2), "", "R", -3},
    };
    for (const V& v : variants) {
        Preset p;
        p.resolved = v.resolved;
        compare2(c, s, p, "notifyStateConflict",
                 [&](int side) {
                     fn[side](env, nullptr, v.key,
                              makeString(v.name),
                              makeByteArray(v.local),
                              makeByteArray(v.server));
                     return std::string("v");
                 });
    }
    Preset pe;
    pe.exception = true;
    pe.resolved = "RX";
    compare2(c, s, pe, "notifyStateConflict+exception",
             [&](int side) {
                 fn[side](env, nullptr, 0, makeString("s"),
                          makeByteArray("L"),
                          makeByteArray("R"));
                 return std::string("v");
             });
    // Java notifyConflict: salin kedua array lalu buang;
    // null array -> {nullptr,0} tanpa GetByteArrayRegion.
    struct J {
        bool localNull, serverNull;
        std::string local, server;
    };
    for (J j : {J{false, false, "abc", "de"},
                J{true, false, "", "x"},
                J{false, true, "y", ""},
                J{true, true, "", ""}}) {
        compare2(c, s, Preset{}, "Java notifyConflict",
                 [&](int side) {
                     java[side](env, nullptr,
                                j.localNull
                                    ? nullptr
                                    : makeByteArray(j.local),
                                j.serverNull
                                    ? nullptr
                                    : makeByteArray(j.server));
                     return std::string("v");
                 });
    }
    Preset pj;
    pj.exception = true;
    compare2(c, s, pj, "Java notifyConflict+exception",
             [&](int side) {
                 java[side](env, nullptr, makeByteArray("a"),
                            makeByteArray("b"));
                 return std::string("v");
             });
}

DT_TEST(wave34, w34_gs_notify_leaderboard,
        "_Z37WarGameService_notifyLeaderboardQueryP7_JNIEnvP8_jobjectiP12_jfloatArrayP13_jobjectArray") {
    Sides s;
    if (!setup(c, s)) return;
    using NotifyFn = void (*)(void*, void*, int, void*, void*);
    NotifyFn fn[2];
    PAIR("_Z37WarGameService_notifyLeaderboardQueryP7_JNIEnvP8_jobjectiP12_jfloatArrayP13_jobjectArray",
         fn[0], fn[1]);
    void* env = &FakeVmEnv::instance().envPtr;
    auto probe = [&](Sides& ss, int side, int id) {
        void* out = nullptr;
        bool hit = ss.finished[side](id, &out);
        std::string r = " finished=" + std::string(hit ? "1" : "0");
        if (hit && out) {
            auto* copy = static_cast<LeaderboardCopy*>(out);
            // qid dimasker: uninit di orig, 0 di rev (header).
            r += " qid=MASKED count=" +
                 std::to_string(copy->count);
            for (int i = 0; i < copy->count; ++i) {
                uint32_t bits;
                float f = copy->scores[i];
                std::memcpy(&bits, &f, 4);
                char buf[32];
                std::snprintf(buf, sizeof buf, " [%d]=%08x:%s", i,
                              bits, copy->names[i]);
                r += buf;
                std::free(copy->names[i]);
            }
            delete[] copy->scores;
            delete[] copy->names;
            delete copy;
        }
        return r;
    };
    struct V {
        int id;
        std::vector<float> scores;
        std::vector<std::string> names;
    };
    std::vector<V> variants = {
        {7, {1.5f, -0.25f}, {"alice", "bob"}},
        {8, {}, {}},
        {-3, {0.f}, {""}},
    };
    for (const V& v : variants) {
        compare2(c, s, Preset{}, "notifyLeaderboardQuery",
                 [&](int side) {
                     s.queries[side]->capacity = 0;
                     s.queries[side]->count = 0;
                     s.queries[side]->data = nullptr;
                     fn[side](env, nullptr, v.id,
                              makeFloatArray(v.scores),
                              makeStringArray(v.names));
                     std::string out = "qcount=" +
                         std::to_string(s.queries[side]->count);
                     out += probe(s, side, v.id + 1000);
                     out += probe(s, side, v.id);
                     out += probe(s, side, v.id);
                     return out;
                 });
    }
    // Exception check dua kali (quirk baris 696+700).
    Preset pe;
    pe.exception = true;
    compare2(c, s, pe, "notifyLeaderboardQuery+exception",
             [&](int side) {
                 s.queries[side]->capacity = 0;
                 s.queries[side]->count = 0;
                 s.queries[side]->data = nullptr;
                 fn[side](env, nullptr, 9,
                          makeFloatArray({2.5f}),
                          makeStringArray({"z"}));
                 return "qcount=" +
                        std::to_string(s.queries[side]->count);
             });
}

// Diag batch36 (0 klaim): setup saja + Ensure orig/rev
// terpisah, membelah fail void_noargs/numeric/
// multiplayer sesudah fix storage per sisi batch35.
DT_TEST(wave34, w34_diag_setup) {
    Sides s;
    c.check(true, "w34 diag checkpoint sebelum setup");
    if (!setup(c, s)) return;
    c.check(true, "w34 diag checkpoint sesudah setup");
}
DT_TEST(wave34, w34_diag_ensure_orig) {
    Sides s;
    if (!setup(c, s)) return;
    using VoidFn = void (*)();
    VoidFn fn[2];
    PAIR("_Z32WarGameService_EnsureInitializedv", fn[0], fn[1]);
    Preset p;
    p.startNull = true;
    Outcome o = runSide(s, 0, p, [&](int side) {
        c.check(true, "w34 diag checkpoint sebelum ensure orig");
        fn[side]();
        c.check(true, "w34 diag checkpoint sesudah ensure orig");
        return std::string("service=") +
               refDesc(*s.service[side]);
    });
    c.check(o.ret != "service=null",
            "w34 diag ensure orig service terisi");
}
DT_TEST(wave34, w34_diag_ensure_rev) {
    Sides s;
    if (!setup(c, s)) return;
    using VoidFn = void (*)();
    VoidFn fn[2];
    PAIR("_Z32WarGameService_EnsureInitializedv", fn[0], fn[1]);
    Preset p;
    p.startNull = true;
    Outcome o = runSide(s, 1, p, [&](int side) {
        c.check(true, "w34 diag checkpoint sebelum ensure rev");
        fn[side]();
        c.check(true, "w34 diag checkpoint sesudah ensure rev");
        return std::string("service=") +
               refDesc(*s.service[side]);
    });
    c.check(o.ret != "service=null",
            "w34 diag ensure rev service terisi");
}

} // namespace wave34
