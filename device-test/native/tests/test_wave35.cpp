// Differential A/B wave 35: upgrade parsial gelombang 5 --
// forward OSWrapper (cluster yang ditolak wave34 sebagai
// pembanding: ANDService/ANDMovie/ANDBilling/war_http/
// war_billing, +-43 simbol). HEAD a9606b2, verified
// 12.636/18.265. Pola fake-VM wave32 (war_media) +
// wave34 (game-service) dipakai lagi.
//
// Hitungan TERAMATI saat ditulis (ledger + DT_TEST seluruh
// native/tests/*.cpp): kelima TU punya 39 simbol `reversed`
// belum diklaim. File ini mengklaim 39 dalam 9 case, semua
// dipanggil literal di body case-nya pada cabang pembentuk
// badannya:
//   w35_movie_play          OS_MoviePlay/PlayinWindow     2
//   w35_movie_void          SetSkippable/Stop/IsPlaying/
//                           SetText/Clear/Display/Scale   7
//   w35_service_link        IsAppInstalled/OpenLink/
//                           RateApp/UpdateApp             4
//   w35_service_ad_notif    ShowAd/GetAdState/Local-
//                           Notification(+Cancel)         4
//   w35_http_get_post       War_HttpGet/Post +
//                           OS_HTTPGet/Post               4
//   w35_http_data_ensure    War_HttpGetData/OS_HTTPGetData/
//                           WarHttp_EnsureInitialized/
//                           War_AddHttpGetLineFeeds       4
//   w35_billing_submit_update SubmitPurchaseIDs/
//                           AND_BillingUpdate/OS_Billing-
//                           Update/AND_ConnectionChange/
//                           OS_BillingConnectionStatus/
//                           WarBilling_changeConnection   6
//   w35_billing_request_price OS_BillingSetKey/Purchase-
//                           Request/PurchasePrice         3
//   w35_warbilling_forward  WarBilling_AddSku/InitBilling/
//                           SetBillingKey/RequestPurchase/
//                           LocalizedPrice                5
// Pasang OS_/War_ diklaim dua-duanya karena keduanya
// dipanggil literal terpisah (OS_HTTP* tail-forward 4 byte;
// OS_Billing* berbadan sendiri di atas slot methodID yang
// sama dengan WarBilling_*).
//
// WarBilling_changeConnection ikut diklaim: di orig
// appDenied satu storage _ZL9appDenied (symtab 0x8b4f80,
// satu-satunya salinan) yang ditulis war_billing dan
// dibaca OS_BillingConnectionStatus. Storage rev yang
// tadinya terbelah (L41 menulis L41_appDenied, L40 membaca
// appDenied anon-namespace sendiri) sudah disatukan:
// definisi kuat L41_appDenied di L41, weak def simbol yang
// sama di L40 (agar host test L40 standalone tetap link;
// link bersama = definisi kuat menang, satu storage), dan
// semua penulis/pembaca L40 memakai L41_appDenied.
// Efeknya diprobe lewat status sesudah
// changeConnection(0/1/2/255) di w35_billing_submit_update
// (appUsesBilling sudah true di titik itu, jadi status
// 0 vs 2 membedakan; 2/255 = denied karena quirk !=1).
// Simbol kelima TU yang sudah diklaim case lain tapi
// never-pass (jniWarService/jniWarAdMob/WarBillingInit/
// notifyChange/WarHttpInit, wave25) tidak diklaim ulang;
// jniWarService/jniWarAdMob dipakai sebagai setup saja.
//
// Kejujuran bukti (standar wave32/34): marshaling ADALAH
// seluruh badan native fungsi-fungsi ini; perilaku Java
// (WarMedia/WarService/WarAdMob/WarBilling/WarHttp) di
// seberang JNI bukan bagian biner ini dan tidak diklaim.
// Fake env mencatat SEMUA interaksi JNI berurutan:
// FindClass/GetMethodID (nama+sig, dari jni init setup),
// NewGlobalRef, NewObjectV (kelas+ctor+argumen),
// NewStringUTF isi, Call*MethodV (identitas slot methodID
// yang dipakai, thiz, tiap argumen varargs menurut sig --
// string di-deref isinya, bool sebagai slot int hasil
// promosi, volume sebagai double hasil promosi float),
// nilai balik suntikan (jboolean 0/1/2/255 untuk quirk
// !=0 vs ==1, jint, jstring isi, jbyteArray isi),
// Get/ReleaseStringUTFChars, GetArrayLength,
// Get/ReleaseByteArrayElements (mode release tercatat),
// DeleteLocalRef (termasuk yang TIDAK ada: leak local ref
// LocalNotification + LocalizedPrice), dan
// ExceptionCheck/ExceptionDescribe. Log orig vs rev harus
// identik persis, ditambah return value dan probe state
// native (currentLoops, items/numItems, priceBuffer,
// status koneksi billing, buffer hasil malloc).
// Argumen __android_log_print war_http (termasuk nomor
// baris macro 49/81/103/126) tidak teramati harness dan
// tidak diklaim terbukti. Cabang Java-mengembalikan-null
// yang di native langsung di-deref tanpa cek (HttpGet/
// Post, PurchasePrice, LocalizedPrice) sengaja tidak
// disapu: di JNI asli itu crash, fake env yang
// mengarang chars untuk null hanya membuktikan fake env.
// GetData null disapu karena native memang mengeceknya.
//
// Asimetri rev yang dinyatakan (semua TERAMATI source):
// - L41 (OS_Movie*/WarBilling_*) rev tidak memanggil
//   env->Call*Method; ia memanggil hook host L41Host
//   (shortcut host, hook kosong = no-op di libdtrev).
//   Adapter memasang hook pencatat ke storage rev
//   L41Host() (mirror struct std::function urutan persis
//   L41AndSystemInput.h, toolchain libc++ yang sama --
//   bila layout beda, case gagal/crash eksplisit, bukan
//   pass diam-diam). Yang dibandingkan = argumen terpaket
//   L41CallArgs yang dibentuk badan rev vs argumen
//   varargs orig, dinormalisasi ke urutan argumen Java
//   menurut sig (PlayMovieInWindow: obj,x,y,w,h,volume,
//   entryA,entryB,loops,inWindow; pemetaan field
//   L41CallArgs dari nama parameter PlayMovieInWindow
//   L41 + sig L46). Pilihan slot Void/Boolean/Int/Object
//   teramati dari hook mana yang dipanggil rev. Sisa
//   badan L41 (NewStringUTF/DeleteLocalRef/
//   GetStringUTFChars) jalan lewat slot fake env asli.
// - Storage rev terbelah plain vs mangled: L40/L42/L46
//   memakai nama plain (windowSize, priceBuffer,
//   s_addSku, ...), L41 memakai nama ter-mangle C++
//   (_Z10windowSize, _Z11priceBuffer, _Z8s_addSku, ...,
//   _Z12currentLoops, _Z22L41_s_event_globalThiz).
//   Adapter men-seed KEDUA storage rev dengan nilai yang
//   sama seperti storage tunggal orig (dynsym
//   terverifikasi llvm-nm untuk semua slot methodID,
//   windowSize, currentLoops, priceBuffer, items,
//   numItems, billingMutex, s_warHttp*, storageFiles).
//   Pengecualian: appDenied rev sudah satu storage
//   (L41_appDenied, lihat di atas), tidak di-seed adapter.
// - s_event_globalThiz orig adalah _ZL lokal (bukan
//   dynsym, tak bisa di-seed; sama seperti wave34):
//   sisi rev di-seed nullptr meniru harness segar
//   (fork-per-case, NVEventJNIInit tidak pernah jalan),
//   jadi thiz tercatat null di kedua sisi dan identitas
//   methodID yang membedakan panggilan. Bila orig
//   ternyata non-null, thiz tercatat BADREF vs null dan
//   case gagal eksplisit. WarService/WarAdMob thiz
//   ter-seed sungguhan lewat jni init kedua sisi
//   (clazz sentinel -> NewGlobalRef), termasuk cabang
//   guard AdMobInitialized=false sebelum init.
// - State billing lokal (appUsesBilling/appDenied/
//   appControlledUpdates) tidak di-seed langsung di sisi
//   mana pun; ia digerakkan lewat fungsi publiknya
//   sendiri (SubmitPurchaseIDs, AND_SkuChange verified,
//   AND_ConnectionChange, WarBilling_changeConnection)
//   dalam skrip per sisi, dan
//   dibaca lewat probe items/status. Dispatch
//   OSET_BillingChange di AND_BillingUpdate jatuh ke
//   default no-op OS_ApplicationEvent kedua sisi
//   (Osw.cpp), jadi isi OS_BillingChangeInfo tidak
//   teramati; yang teramati = guard appControlled/
//   appUsesBilling, tabel purchased per eventType
//   0..4/5/100, dan pembersihan hasEvent. eventType
//   negatif tidak disapu (orig mengindeks konstanta
//   terpaket di luar rentang, rev menjaga -- divergensi
//   UB yang sudah dicatat di source L40).
// - ZIP OS_MoviePlay/PlayinWindow: sisi orig memakai
//   ZIPFile::FindFromStorage asli atas storageFiles
//   crafted adapter (vtable slot 0 = ZIPFile::Find orig,
//   entri terurut, filename path yang sama); sisi rev
//   memakai hook zipFindFromStorage yang meniru
//   normalisasi nama Find L43 (strip "./", backslash,
//   spasi ekor, strcasecmp) atas tabel entri yang sama.
//   ZIPFile::Find sendiri tidak diklaim di file ini;
//   yang diklaim = cabang hit/miss OS_Movie* (path zip
//   vs nama asli, entryA/B, MovieSetSkippable hanya di
//   hit untuk Play tapi selalu untuk PlayinWindow,
//   currentLoops).
// - Quirk argumen bool dibuang (OS_MovieClearText/
//   DisplayText, Java (Z)V tanpa argumen varargs):
//   recorder tidak membaca slot sampah itu (preseden
//   wave32); bool disapu 0/1 dan log identik membuktikan
//   quirk-nya sejauh yang terdefinisi.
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
#include <strings.h>
#include <vector>

namespace wave35 {

using u8 = uint8_t;

#define PAIR(mangled, o, r)                                            \
    do {                                                               \
        if (!c.pair(mangled, o, r)) return;                            \
    } while (0)

// ------------------------------------------------ fake JNI recorder
// Slot env TERAMATI (header L40/L41/L42/L46 + jni.h):
// FindClass 6, ExceptionDescribe 16, NewGlobalRef 21,
// DeleteLocalRef 23, NewObjectV 29, GetMethodID 33,
// CallObjectMethodV 35, CallBooleanMethodV 38,
// CallIntMethodV 50, CallFloatMethodV 56, CallVoidMethodV
// 62, NewStringUTF 167, GetStringUTFChars 169,
// ReleaseStringUTFChars 170, GetArrayLength 171,
// GetByteArrayElements 184, ReleaseByteArrayElements 192,
// ExceptionCheck 228. VM: AttachCurrentThread 4,
// DetachCurrentThread 5, GetEnv 6 (preseden wave32/34).
struct Method {
    std::string name, sig;
};
struct FakeObj {
    int id = 0;
    bool isString = false;
    bool isBytes = false;
    std::string utf;
    std::vector<u8> bytes;
    u8 dummy = 0; // elems untuk byte array kosong
};
struct Preset {
    int retBool = 1;
    int retInt = 0;
    bool retNull = false;
    bool retBytesMode = false;
    std::string retString;
    std::string retBytes;
    bool exception = false;
    bool startNullHttp = false;  // s_warHttp awal null
    bool nullNewObject = false;  // NewObject balik null
    int loopsSeed = 0;           // currentLoops awal
    int winW = 1280, winH = 720; // windowSize awal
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
int g_classSentinel = 0;
int g_clazzSentinel = 0;
int g_httpSentinel = 0;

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
    if (p == &g_classSentinel) return "class";
    if (p == &g_clazzSentinel) return "clazz";
    if (p == &g_httpSentinel) return "warHttp";
    FakeObj* o = findObj(p);
    if (!o) return "BADREF";
    std::string s = "#" + std::to_string(o->id);
    if (o->isString) s += ":" + esc(o->utf);
    if (o->isBytes)
        s += ":bytes" +
             esc(std::string(
                 reinterpret_cast<const char*>(o->bytes.data()),
                 o->bytes.size()));
    return s;
}
void resetFake() {
    g_log.clear();
    g_pool.clear();
    g_nextId = 1;
}

void* fvFindClass(void*, const char* name) {
    g_log.push_back(std::string("FindClass ") +
                    esc(name ? name : "(null)"));
    return &g_classSentinel;
}
void* fvGetMethodID(void*, void* cls, const char* name,
                    const char* sig) {
    g_log.push_back("GetMethodID " + refDesc(cls) + " " +
                    (name ? name : "(null)") + " " +
                    (sig ? sig : "(null)"));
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
    FakeObj* o = newObj(true, s ? s : "");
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
int fvGetArrayLength(void*, void* array) {
    FakeObj* o = findObj(array);
    int len = o ? static_cast<int>(o->bytes.size()) : -1;
    g_log.push_back("GetArrayLength " + refDesc(array) +
                    " -> " + std::to_string(len));
    return len;
}
signed char* fvGetByteArrayElements(void*, void* array,
                                    unsigned char* isCopy) {
    FakeObj* o = findObj(array);
    g_log.push_back("GetByteArrayElements " + refDesc(array) +
                    (isCopy ? " isCopy=ptr" : " isCopy=null"));
    if (!o) return nullptr;
    if (isCopy) *isCopy = 0;
    return reinterpret_cast<signed char*>(
        o->bytes.empty() ? &o->dummy : o->bytes.data());
}
void fvReleaseByteArrayElements(void*, void* array,
                                signed char* elems, int mode) {
    FakeObj* o = findObj(array);
    const void* want =
        o ? static_cast<const void*>(o->bytes.empty()
                                         ? &o->dummy
                                         : o->bytes.data())
          : nullptr;
    g_log.push_back("ReleaseByteArrayElements " +
                    refDesc(array) + " mode=" +
                    std::to_string(mode) +
                    (elems == want ? " elems=same"
                                   : " elems=BAD"));
}
unsigned char fvExceptionCheck(void*) {
    g_log.push_back(std::string("ExceptionCheck ret=") +
                    (presetState().exception ? "1" : "0"));
    return presetState().exception ? 1 : 0;
}
void fvExceptionDescribe(void*) {
    g_log.push_back("ExceptionDescribe");
}

// Baca argumen varargs menurut sig method. Objek/string/
// array = pointer, I/Z/B/C/S = int (promosi varargs),
// F/D = double (promosi float), J = long long. Quirk:
// MovieClearText/MovieDisplayText sig (Z)V tapi bool
// tidak dilewatkan -- slot sampah tidak dibaca.
std::string logCall(const char* kind, void* thiz, void* mid,
                    va_list ap) {
    Method* m = findMethod(mid);
    std::string s = kind;
    s += " thiz=" + refDesc(thiz) + " mid=" +
         (m ? m->name + m->sig : std::string("null")) +
         " args=[";
    std::vector<char> params;
    bool zeroQuirk = m && (m->name == "MovieClearText" ||
                           m->name == "MovieDisplayText");
    if (m && !zeroQuirk) {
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
    FakeObj* o;
    if (presetState().retBytesMode) {
        o = newObj(false, "");
        o->isBytes = true;
        o->bytes.assign(presetState().retBytes.begin(),
                        presetState().retBytes.end());
    } else {
        o = newObj(true, presetState().retString);
    }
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
    s += " ret=" + std::to_string(presetState().retBool);
    g_log.push_back(s);
    return static_cast<unsigned char>(presetState().retBool);
}
int fvCallIntMethodV(void*, void* thiz, void* mid,
                     va_list ap) {
    std::string s = logCall("CallInt", thiz, mid, ap);
    s += " ret=" + std::to_string(presetState().retInt);
    g_log.push_back(s);
    return presetState().retInt;
}
void* fvCallObjectMethodV(void*, void* thiz, void* mid,
                          va_list ap) {
    return callObjectResult(
        logCall("CallObject", thiz, mid, ap));
}
void* fvNewObjectV(void*, void* cls, void* ctor, va_list ap) {
    Method* m = findMethod(ctor);
    std::string s = "NewObject class=" + refDesc(cls) +
                    " ctor=" +
                    (m ? m->name + m->sig
                       : std::string("null")) +
                    " args=[" + refDesc(va_arg(ap, void*)) +
                    "]";
    if (presetState().nullNewObject) {
        g_log.push_back(s + " ret=null");
        return nullptr;
    }
    FakeObj* o = newObj(false, "");
    g_log.push_back(s + " ret=#" + std::to_string(o->id));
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
        envTable[16] =
            reinterpret_cast<void*>(&fvExceptionDescribe);
        envTable[21] =
            reinterpret_cast<void*>(&fvNewGlobalRef);
        envTable[23] =
            reinterpret_cast<void*>(&fvDeleteLocalRef);
        envTable[29] = reinterpret_cast<void*>(&fvNewObjectV);
        envTable[33] =
            reinterpret_cast<void*>(&fvGetMethodID);
        envTable[35] =
            reinterpret_cast<void*>(&fvCallObjectMethodV);
        envTable[38] =
            reinterpret_cast<void*>(&fvCallBooleanMethodV);
        envTable[50] =
            reinterpret_cast<void*>(&fvCallIntMethodV);
        envTable[62] =
            reinterpret_cast<void*>(&fvCallVoidMethodV);
        envTable[167] =
            reinterpret_cast<void*>(&fvNewStringUTF);
        envTable[169] =
            reinterpret_cast<void*>(&fvGetStringUTFChars);
        envTable[170] =
            reinterpret_cast<void*>(&fvReleaseStringUTFChars);
        envTable[171] =
            reinterpret_cast<void*>(&fvGetArrayLength);
        envTable[184] =
            reinterpret_cast<void*>(&fvGetByteArrayElements);
        envTable[192] = reinterpret_cast<void*>(
            &fvReleaseByteArrayElements);
        envTable[228] =
            reinterpret_cast<void*>(&fvExceptionCheck);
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

// ------------------------------------------- L41 host hook mirror
// Urutan field persis L41HostHooks (L41AndSystemInput.h);
// tipe pointer diganti void* (ABI sama).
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
    std::function<int(const char*, void**)>
        zipFindFromStorage;
};

// Argumen terpaket L41 -> urutan argumen Java menurut sig.
std::string hookArgs(const std::string& name,
                     const CallArgs& a) {
    auto num = [](long long v) { return std::to_string(v); };
    if (name == "PlayMovieInWindow") {
        uint64_t bits;
        std::memcpy(&bits, &a.d, 8);
        char buf[32];
        std::snprintf(buf, sizeof buf, "f64:%016llx",
                      static_cast<unsigned long long>(bits));
        return refDesc(a.obj) + "," + num(a.i[0]) + "," +
               num(a.i[1]) + "," + num(a.i[2]) + "," +
               num(a.i[3]) + "," + buf + "," + num(a.i[4]) +
               "," + num(a.i[5]) + "," + num(a.i[6]) + "," +
               num(a.i[7]);
    }
    if (name == "MovieSetText")
        return refDesc(a.obj) + "," + num(a.i[0]) + "," +
               num(a.i[1]);
    if (name == "MovieSetSkippable" ||
        name == "MovieSetTextScale")
        return num(a.i[0]);
    if (name == "StopMovie" || name == "IsMoviePlaying" ||
        name == "MovieClearText" ||
        name == "MovieDisplayText" || name == "InitBilling")
        return "";
    if (name == "AddSKU" || name == "SetBillingKey" ||
        name == "RequestPurchase" ||
        name == "LocalizedPrice")
        return refDesc(a.obj);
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

// ZIP crafted: entri terurut strcasecmp untuk binary
// search ZIPFile::Find orig.
struct ZipEntryCraft {
    uint32_t offset, length;
    const char* filename;
};
ZipEntryCraft g_zipEntries[2] = {
    {111, 2222, "intro.mp4"},
    {333, 4444, "menu.mp4"},
};
const char* kZipPath = "/storage/obb/main.obb";
// Layout ZIPFile orig: vtable +0, entries OSArray +8
// {numAlloced,numEntries,dataPtr}, filename +0x18.
struct ZipFileCraft {
    void* vtable[1];
    uint32_t numAlloced, numEntries;
    ZipEntryCraft* entries;
    char filename[260];
    void* pooledName;
};
ZipFileCraft g_zipFile;
ZipFileCraft* g_storageData[1] = {&g_zipFile};
// Layout L41ZipFile rev: pad0,pad1,entries +0x10,path +0x18.
struct L41ZipEntryCraft {
    int a, b, pad[2];
};
struct L41ZipCraft {
    void* pad0 = nullptr;
    void* pad1 = nullptr;
    L41ZipEntryCraft* entries = nullptr;
    char path[256]{};
};
L41ZipEntryCraft g_l41Entries[2] = {{111, 2222, {0, 0}},
                                    {333, 4444, {0, 0}}};
L41ZipCraft g_l41Zip;

// Normalisasi nama meniru ZIPFile::Find L43 (hook rev).
int zipFindHook(const char* name, void** out) {
    *out = nullptr;
    if (!name) return -1;
    const char* n = name;
    if (n[0] == '.' && (n[1] == '\\' || n[1] == '/')) n += 2;
    std::string buf(n);
    for (char& ch : buf)
        if (ch == '\\') ch = '/';
    while (!buf.empty() && buf.back() == ' ') buf.pop_back();
    for (int i = 0; i < 2; ++i) {
        if (strcasecmp(buf.c_str(),
                       g_zipEntries[i].filename) == 0) {
            *out = &g_l41Zip;
            return i;
        }
    }
    return -1;
}

void installHooks(HostHooks& h) {
    h.currentEnv = []() -> void* {
        return &FakeVmEnv::instance().envPtr;
    };
    h.libInputEvent = [](int t, void*) {
        g_log.push_back("LIB_InputEvent " +
                        std::to_string(t));
    };
    h.osApplicationEvent = [](int t, void*) {
        g_log.push_back("OS_ApplicationEvent " +
                        std::to_string(t));
    };
    h.callInt = [](void*, void* thiz, void* mid,
                   const CallArgs& a) {
        std::string s = hookLog("CallInt", thiz, mid, a);
        s += " ret=" + std::to_string(presetState().retInt);
        g_log.push_back(s);
        return presetState().retInt;
    };
    h.callFloat = [](void*, void* thiz, void* mid,
                      const CallArgs& a) {
        g_log.push_back(hookLog("CallFloat", thiz, mid, a));
        return 0.0f;
    };
    h.callBoolean = [](void*, void* thiz, void* mid,
                       const CallArgs& a) {
        std::string s = hookLog("CallBoolean", thiz, mid, a);
        s += " ret=" + std::to_string(presetState().retBool);
        g_log.push_back(s);
        return static_cast<unsigned char>(presetState().retBool);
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
                    const char* fmt, const char*) {
        g_log.push_back("logPrint " + std::to_string(prio) +
                        " " + (tag ? tag : "(null)") + " " +
                        (fmt ? fmt : "(null)"));
        return 0;
    };
    h.zipFindFromStorage = [](const char* name, void** out) {
        return zipFindHook(name, out);
    };
}

// ------------------------------------------------------- fixture
struct Sides {
    void** warHttp[2] = {};
    int* currentLoops[2] = {};
    int* window[3] = {}; // orig, rev plain, rev mangled
    char* pricePlain[2] = {};
    char* priceMangled = nullptr; // rev L41 saja
    void** itemsPtr[2] = {};
    int* numItemsPtr[2] = {};
    using SkuChangeFn = void (*)(const char*, int);
    using IsPurchasedFn = bool (*)(const char*);
    SkuChangeFn skuChange[2] = {};
    IsPurchasedFn isPurchased[2] = {};
    bool ok = false;
};

bool seedSlot(dt::Ctx& c, const char* origName,
              const char* revPlain, const char* revMangled,
              const char* method, const char* sig) {
    void* sentinel = methodSentinel(method, sig);
    void** o = c.orig<void**>(origName);
    if (!o) {
        c.check(false, origName);
        return false;
    }
    *o = sentinel;
    if (revPlain) {
        void** r = c.rev<void**>(revPlain);
        if (!r) {
            c.check(false, revPlain);
            return false;
        }
        *r = sentinel;
    }
    // batch36: salinan mangled rev hilang di libdtrev
    // sekarang (storage plain rev_s_* saja, TERAMATI
    // dynsym+reloc); mangled opsional, seed bila ada.
    if (revMangled) {
        void** r = c.rev<void**>(revMangled);
        if (r) *r = sentinel;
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
    if (!c.pair("_Z13AND_SkuChangePKci", s.skuChange[0],
                s.skuChange[1]))
        return false;
    if (!c.pair("_Z21OS_BillingIsPurchasedPKc",
                s.isPurchased[0], s.isPurchased[1]))
        return false;
    FakeVmEnv& fv = FakeVmEnv::instance();
    oThreadInit(&fv.vmPtr);
    rThreadInit(&fv.vmPtr);

    // Slot methodID: orig plain + rev plain/mangled.
    struct Slot {
        const char* orig;
        const char* revPlain;
        const char* revMangled;
        const char* method;
        const char* sig;
    };
    static const Slot kSlots[] = {
        {"s_PlayMovieInWindow", "s_PlayMovieInWindow",
         "_Z19s_PlayMovieInWindow", "PlayMovieInWindow",
         "(Ljava/lang/String;IIIIFIIIZ)V"},
        {"s_MovieIsSkippable", "s_MovieIsSkippable",
         "_Z18s_MovieIsSkippable", "MovieSetSkippable",
         "(Z)V"},
        {"s_StopMovie", "s_StopMovie", "_Z11s_StopMovie",
         "StopMovie", "()V"},
        {"s_IsMoviePlaying", "s_IsMoviePlaying",
         "_Z16s_IsMoviePlaying", "IsMoviePlaying", "()I"},
        {"s_MovieSetText", "s_MovieSetText",
         "_Z14s_MovieSetText", "MovieSetText",
         "(Ljava/lang/String;ZZ)V"},
        {"s_MovieClearText", "s_MovieClearText",
         "_Z16s_MovieClearText", "MovieClearText", "(Z)V"},
        {"s_MovieDisplayText", "s_MovieDisplayText",
         "_Z18s_MovieDisplayText", "MovieDisplayText",
         "(Z)V"},
        {"s_MovieTextScale", "s_MovieTextScale",
         "_Z16s_MovieTextScale", "MovieSetTextScale",
         "(I)V"},
        {"s_IsAppInstalled", "s_IsAppInstalled", nullptr,
         "IsAppInstalled", "(Ljava/lang/String;)Z"},
        {"s_OpenLink", "s_OpenLink", nullptr, "OpenLink",
         "(Ljava/lang/String;)V"},
        {"s_addSku", "s_addSku", "_Z8s_addSku", "AddSKU",
         "(Ljava/lang/String;)V"},
        {"s_initBilling", "s_initBilling",
         "_Z13s_initBilling", "InitBilling", "()Z"},
        {"s_setBillingKey", "s_setBillingKey",
         "_Z15s_setBillingKey", "SetBillingKey",
         "(Ljava/lang/String;)V"},
        {"s_requestPurchase", "s_requestPurchase",
         "_Z17s_requestPurchase", "RequestPurchase",
         "(Ljava/lang/String;)Z"},
        {"s_localizedPrice", "s_localizedPrice",
         "_Z16s_localizedPrice", "LocalizedPrice",
         "(Ljava/lang/String;)Ljava/lang/String;"},
        {"s_warHttp_ctor", "s_warHttp_ctor", nullptr, "<init>",
         "(Lcom/wardrumstudios/utils/WarBase;)V"},
        {"s_warHttpGet", "s_warHttpGet", nullptr, "HttpGet",
         "(Ljava/lang/String;)Ljava/lang/String;"},
        {"s_warHttpPost", "s_warHttpPost", nullptr, "HttpPost",
         "(Ljava/lang/String;)Ljava/lang/String;"},
        {"s_warHttpGetData", "s_warHttpGetData", nullptr,
         "HttpGetData", "(Ljava/lang/String;)[B"},
        {"s_warAddLineFeeds", "s_warAddLineFeeds", nullptr,
         "AddHttpGetLineFeeds", "(Z)V"},
    };
    for (const Slot& slot : kSlots)
        if (!seedSlot(c, slot.orig, slot.revPlain,
                      slot.revMangled, slot.method, slot.sig))
            return false;

    // Kelas WarHttp + objek warHttp kedua sisi.
    void** oCls = c.orig<void**>("s_warHttp_class");
    void** rCls = c.rev<void**>("s_warHttp_class");
    s.warHttp[0] = c.orig<void**>("s_warHttp");
    s.warHttp[1] = c.rev<void**>("s_warHttp");
    if (!oCls || !rCls || !s.warHttp[0] || !s.warHttp[1]) {
        c.check(false, "w35 s_warHttp tidak ter-resolve");
        return false;
    }
    *oCls = &g_classSentinel;
    *rCls = &g_classSentinel;

    // thiz rev = nullptr (asimetri di header); ketiga
    // storage rev (plain L40/L46, L41, L42).
    // batch36: thiz rev plain L41_/L42_ (rev_L41_...),
    // bukan mangled _Z22... (hilang di libdtrev).
    const char* kRevThiz[] = {"s_event_globalThiz",
                              "L41_s_event_globalThiz",
                              "L42_s_event_globalThiz"};
    for (const char* name : kRevThiz) {
        void** t = c.rev<void**>(name);
        if (!t) {
            c.check(false, name);
            return false;
        }
        *t = nullptr;
    }

    // Global state kedua sisi.
    // batch36: storage rev plain saja (rev_windowSize,
    // rev_currentLoops, rev_priceBuffer; salinan mangled
    // hilang). window[2]/priceMangled opsional: jatuh ke
    // plain rev yang sama agar seed/probe tetap jalan.
    s.window[0] = c.orig<int*>("windowSize");
    s.window[1] = c.rev<int*>("windowSize");
    s.window[2] = c.rev<int*>("_Z10windowSize");
    if (!s.window[2]) s.window[2] = s.window[1];
    s.currentLoops[0] = c.orig<int*>("currentLoops");
    s.currentLoops[1] = c.rev<int*>("currentLoops");
    if (!s.currentLoops[1])
        s.currentLoops[1] = c.rev<int*>("_Z12currentLoops");
    s.pricePlain[0] = c.orig<char*>("priceBuffer");
    s.pricePlain[1] = c.rev<char*>("priceBuffer");
    s.priceMangled = c.rev<char*>("_Z11priceBuffer");
    if (!s.priceMangled) s.priceMangled = s.pricePlain[1];
    s.itemsPtr[0] = c.orig<void**>("items");
    s.itemsPtr[1] = c.rev<void**>("items");
    s.numItemsPtr[0] = c.orig<int*>("numItems");
    s.numItemsPtr[1] = c.rev<int*>("numItems");
    if (!s.window[0] || !s.window[1] || !s.window[2] ||
        !s.currentLoops[0] || !s.currentLoops[1] ||
        !s.pricePlain[0] || !s.pricePlain[1] ||
        !s.priceMangled || !s.itemsPtr[0] ||
        !s.itemsPtr[1] || !s.numItemsPtr[0] ||
        !s.numItemsPtr[1]) {
        c.check(false, "w35 global state tidak ter-resolve");
        return false;
    }

    // billingMutex: buffer adapter, mutex di offset 0
    // (layout ANDMutex L40 / pthread_mutex_t orig).
    alignas(8) static char mutexBuf[0x30];
    static bool mutexInit = false;
    if (!mutexInit) {
        std::memset(mutexBuf, 0, sizeof mutexBuf);
        pthread_mutex_init(
            reinterpret_cast<pthread_mutex_t*>(mutexBuf),
            nullptr);
        mutexInit = true;
    }
    void** oMutex = c.orig<void**>("billingMutex");
    void** rMutex = c.rev<void**>("billingMutex");
    void** rMutexMangled = c.rev<void**>("_Z12billingMutex");
    if (!oMutex || !rMutex) {
        c.check(false, "w35 billingMutex tidak ter-resolve");
        return false;
    }
    *oMutex = mutexBuf;
    *rMutex = mutexBuf;
    if (rMutexMangled) *rMutexMangled = mutexBuf;

    // Storage ZIP orig crafted; hook rev tabel yang sama.
    void* findFn = c.origFn("_ZN7ZIPFile4FindEPKc");
    struct OSArrayCraft {
        uint32_t numAlloced, numEntries;
        void* dataPtr;
    };
    OSArrayCraft* storage =
        c.orig<OSArrayCraft*>("_ZN7ZIPFile12storageFilesE");
    if (!findFn || !storage) {
        c.check(false, "w35 ZIP storage tidak ter-resolve");
        return false;
    }
    std::memset(&g_zipFile, 0, sizeof g_zipFile);
    g_zipFile.vtable[0] = findFn;
    g_zipFile.numAlloced = 2;
    g_zipFile.numEntries = 2;
    g_zipFile.entries = g_zipEntries;
    std::strncpy(g_zipFile.filename, kZipPath,
                 sizeof g_zipFile.filename - 1);
    storage->numAlloced = 1;
    storage->numEntries = 1;
    storage->dataPtr = g_storageData;
    std::memset(&g_l41Zip, 0, sizeof g_l41Zip);
    g_l41Zip.entries = g_l41Entries;
    std::strncpy(g_l41Zip.path, kZipPath,
                 sizeof g_l41Zip.path - 1);

    // Hook host rev L41.
    using HostFn = HostHooks& (*)();
    HostFn rHost = c.rev<HostFn>("_Z7L41Hostv");
    if (!rHost) {
        c.check(false, "w35 rev L41Host tidak ter-resolve");
        return false;
    }
    installHooks(rHost());

    // Warmup: AttachCurrentThread sekali per sisi di sini.
    resetFake();
    void* eo = oEnv();
    resetFake();
    void* er = rEnv();
    c.check(eo == &fv.envPtr && er == &fv.envPtr,
            "w35 env kedua sisi = fake env");
    s.ok = true;
    return true;
}

struct Outcome {
    std::vector<std::string> log;
    std::string ret;
};
template <typename F>
Outcome runSide(Sides& s, int side, const Preset& preset,
                F&& f) {
    resetFake();
    presetState() = preset;
    *s.warHttp[side] =
        preset.startNullHttp
            ? nullptr
            : static_cast<void*>(&g_httpSentinel);
    *s.currentLoops[side] = preset.loopsSeed;
    if (side == 0) {
        s.window[0][0] = preset.winW;
        s.window[0][1] = preset.winH;
        std::strcpy(s.pricePlain[0], "STALE");
    } else {
        s.window[1][0] = preset.winW;
        s.window[1][1] = preset.winH;
        s.window[2][0] = preset.winW;
        s.window[2][1] = preset.winH;
        std::strcpy(s.pricePlain[1], "STALE");
        std::strcpy(s.priceMangled, "STALE");
    }
    std::string ret = f(side);
    return {g_log, ret};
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
void compare2(dt::Ctx& c, Sides& s, const Preset& p,
              const char* what, F&& f) {
    compare(c, runSide(s, 0, p, f), runSide(s, 1, p, f),
            what);
}
std::string retBool(bool v) { return v ? "b:1" : "b:0"; }
std::string retInt(int v) { return "i:" + std::to_string(v); }
std::string retStr(const char* s) {
    return s ? "s:" + esc(s) : std::string("null");
}

// Probe items billing (stride 16: id ptr, purchased +8,
// hasEvent +9, eventType +12; layout DWARF L40).
struct ItemCraft {
    void* idPtr;
    unsigned char purchased, hasEvent;
    char pad[2];
    int eventType;
};
std::string itemsProbe(Sides& s, int side) {
    std::string out =
        "num=" + std::to_string(*s.numItemsPtr[side]) + " [";
    ItemCraft* items =
        static_cast<ItemCraft*>(*s.itemsPtr[side]);
    for (int i = 0; i < *s.numItemsPtr[side]; ++i) {
        if (i) out += ",";
        const char* id = items[i].idPtr
                             ? *static_cast<const char**>(
                                   items[i].idPtr)
                             : "(null)";
        out += std::string(id) + ":" +
               std::to_string(items[i].purchased) + ":" +
               std::to_string(items[i].hasEvent) + ":" +
               std::to_string(items[i].eventType);
    }
    return out + "]";
}
struct PurchaseID {
    const char* id;
};

// ------------------------------------------------------------- cases
DT_TEST(wave35, w35_movie_play, "_Z12OS_MoviePlayPKcbbf",
        "_Z20OS_MoviePlayinWindowPKciiiibbf") {
    Sides s;
    if (!setup(c, s)) return;
    using PlayFn = void (*)(const char*, bool, bool, float);
    using PlayWinFn = void (*)(const char*, int, int, int,
                               int, bool, bool, float);
    PlayFn play[2];
    PlayWinFn playWin[2];
    PAIR("_Z12OS_MoviePlayPKcbbf", play[0], play[1]);
    PAIR("_Z20OS_MoviePlayinWindowPKciiiibbf", playWin[0],
         playWin[1]);
    struct Var {
        const char* name;
        bool skippable, loops;
        float volume;
        int winW, winH, loopsSeed;
    };
    const Var vars[] = {
        {"intro.mp4", true, false, 0.5f, 1280, 720, 0},
        {"MENU.MP4", false, true, 1.0f, 1920, 1080, 0},
        {"./menu.mp4", true, true, 0.0f, 800, 480, 1},
        {"intro.mp4 ", false, false, -1.25f, 1280, 720, 1},
        {"missing.mp4", true, false, 0.75f, 1280, 720, 0},
        {"missing.mp4", false, true, 3.5f, 0, 0, 0},
        {"", true, true, 0.5f, 1280, 720, 0},
    };
    for (const Var& v : vars) {
        Preset p;
        p.winW = v.winW;
        p.winH = v.winH;
        p.loopsSeed = v.loopsSeed;
        std::string what =
            std::string("MoviePlay ") + esc(v.name);
        compare2(c, s, p, what.c_str(), [&](int side) {
            play[side](v.name, v.skippable, v.loops,
                       v.volume);
            return "loops=" +
                   std::to_string(*s.currentLoops[side]);
        });
        compare2(c, s, p,
                 (what + " inWindow").c_str(),
                 [&](int side) {
                     playWin[side](v.name, 10, -20, 640, 360,
                                   v.skippable, v.loops,
                                   v.volume);
                     return "loops=" +
                            std::to_string(
                                *s.currentLoops[side]);
                 });
    }
}

DT_TEST(wave35, w35_movie_void, "_Z20OS_MovieSetSkippableb",
        "_Z12OS_MovieStopv", "_Z17OS_MovieIsPlayingPi",
        "_Z15OS_MovieSetTextPKcbb", "_Z17OS_MovieClearTextb",
        "_Z19OS_MovieDisplayTextb", "_Z17OS_MovieTextScalei") {
    Sides s;
    if (!setup(c, s)) return;
    using BoolFn = void (*)(bool);
    using VoidFn = void (*)();
    using IsPlayingFn = int (*)(int*);
    using SetTextFn = void (*)(const char*, bool, bool);
    using IntFn = void (*)(int);
    BoolFn setSkip[2], clear[2], display[2];
    VoidFn stop[2];
    IsPlayingFn isPlaying[2];
    SetTextFn setText[2];
    IntFn textScale[2];
    PAIR("_Z20OS_MovieSetSkippableb", setSkip[0], setSkip[1]);
    PAIR("_Z12OS_MovieStopv", stop[0], stop[1]);
    PAIR("_Z17OS_MovieIsPlayingPi", isPlaying[0],
         isPlaying[1]);
    PAIR("_Z15OS_MovieSetTextPKcbb", setText[0], setText[1]);
    PAIR("_Z17OS_MovieClearTextb", clear[0], clear[1]);
    PAIR("_Z19OS_MovieDisplayTextb", display[0], display[1]);
    PAIR("_Z17OS_MovieTextScalei", textScale[0],
         textScale[1]);
    Preset p;
    for (bool b : {false, true}) {
        std::string what =
            std::string("MovieVoid bool=") + (b ? "1" : "0");
        compare2(c, s, p, what.c_str(), [&](int side) {
            setSkip[side](b);
            stop[side]();
            clear[side](b);
            display[side](b);
            return std::string("void");
        });
    }
    for (int scale : {0, 1, -3, 100000}) {
        compare2(c, s, p, "MovieTextScale",
                 [&](int side) {
                     textScale[side](scale);
                     return std::string("void");
                 });
    }
    const char* texts[] = {"", "halo", "teks \"kutip\" \\"};
    for (const char* t : texts)
        for (bool a : {false, true})
            for (bool b : {false, true})
                compare2(c, s, p, "MovieSetText",
                         [&](int side) {
                             setText[side](t, a, b);
                             return std::string("void");
                         });
    for (int ret : {0, 1, -1, 42})
        for (int seed : {0, 1}) {
            Preset q;
            q.retInt = ret;
            q.loopsSeed = seed;
            compare2(c, s, q, "MovieIsPlaying",
                     [&](int side) {
                         int loopsOut = -99;
                         int r = isPlaying[side](&loopsOut);
                         int r2 = isPlaying[side](nullptr);
                         return retInt(r) + "/" +
                                retInt(r2) + " loopsOut=" +
                                std::to_string(loopsOut);
                     });
        }
}

DT_TEST(wave35, w35_service_link,
        "_Z24OS_ServiceIsAppInstalledPKc",
        "_Z18OS_ServiceOpenLinkPKc",
        "_Z17OS_ServiceRateAppPKc",
        "_Z19OS_ServiceUpdateAppPKc") {
    Sides s;
    if (!setup(c, s)) return;
    using BoolStrFn = bool (*)(const char*);
    using VoidStrFn = void (*)(const char*);
    BoolStrFn isInstalled[2];
    VoidStrFn openLink[2], rate[2], update[2];
    PAIR("_Z24OS_ServiceIsAppInstalledPKc", isInstalled[0],
         isInstalled[1]);
    PAIR("_Z18OS_ServiceOpenLinkPKc", openLink[0],
         openLink[1]);
    PAIR("_Z17OS_ServiceRateAppPKc", rate[0], rate[1]);
    PAIR("_Z19OS_ServiceUpdateAppPKc", update[0], update[1]);
    std::string longId(600, 'a');
    const char* names[] = {"", "com.example.app",
                           "a b&c=%s%n", longId.c_str()};
    for (int rb : {0, 1, 2, 255}) {
        Preset p;
        p.retBool = rb;
        for (const char* n : names)
            compare2(c, s, p, "ServiceIsAppInstalled",
                     [&](int side) {
                         return retBool(isInstalled[side](n));
                     });
    }
    Preset p;
    for (const char* n : names) {
        compare2(c, s, p, "ServiceOpenLink", [&](int side) {
            openLink[side](n);
            return std::string("void");
        });
        compare2(c, s, p, "ServiceRateApp", [&](int side) {
            rate[side](n);
            return std::string("void");
        });
        compare2(c, s, p, "ServiceUpdateApp", [&](int side) {
            update[side](n);
            return std::string("void");
        });
    }
}

DT_TEST(wave35, w35_service_ad_notif, "_Z16OS_ServiceShowAdv",
        "_Z20OS_ServiceGetAdStatei",
        "_Z27OS_ServiceLocalNotificationiPKcS0_",
        "_Z33OS_ServiceLocalNotificationCancelv") {
    Sides s;
    if (!setup(c, s)) return;
    using VoidFn = void (*)();
    using AdStateFn = int (*)(int);
    using NotifFn = void (*)(int, const char*, const char*);
    using JniInitFn = void (*)(void*, void*);
    VoidFn showAd[2], cancel[2];
    AdStateFn adState[2];
    NotifFn notif[2];
    JniInitFn jniAdMob[2], jniService[2];
    PAIR("_Z16OS_ServiceShowAdv", showAd[0], showAd[1]);
    PAIR("_Z20OS_ServiceGetAdStatei", adState[0], adState[1]);
    PAIR("_Z27OS_ServiceLocalNotificationiPKcS0_", notif[0],
         notif[1]);
    PAIR("_Z33OS_ServiceLocalNotificationCancelv", cancel[0],
         cancel[1]);
    PAIR("Java_com_wardrumstudios_utils_WarAdMob_jniWarAdMob",
         jniAdMob[0], jniAdMob[1]);
    PAIR("Java_com_wardrumstudios_utils_WarService_"
         "jniWarService",
         jniService[0], jniService[1]);
    // Skrip per sisi: guard AdMobInitialized=false dulu,
    // lalu jni init (setup, log dibandingkan), lalu
    // forward. Fork-per-case = keadaan segar tiap sisi
    // hanya bila skrip jalan sekali per sisi di sini.
    std::string longTitle(300, 't');
    Preset p;
    compare2(c, s, p, "ServiceAdNotif script",
             [&](int side) {
                 std::string out;
                 showAd[side]();
                 out += "guardState=" +
                        retInt(adState[side](3));
                 jniAdMob[side](
                     &FakeVmEnv::instance().envPtr,
                     &g_clazzSentinel);
                 showAd[side]();
                 for (int arg : {-1, 0, 7}) {
                     presetState().retInt = arg * 10 + 1;
                     out += " state" +
                            std::to_string(arg) + "=" +
                            retInt(adState[side](arg));
                 }
                 jniService[side](
                     &FakeVmEnv::instance().envPtr,
                     &g_clazzSentinel);
                 notif[side](60, "judul", "pesan");
                 notif[side](0, "", "");
                 notif[side](-5, longTitle.c_str(), "x");
                 cancel[side]();
                 return out;
             });
}

DT_TEST(wave35, w35_http_get_post, "_Z11War_HttpGetPKc",
        "_Z12War_HttpPostPKc", "_Z10OS_HTTPGetPKc",
        "_Z11OS_HTTPPostPKc") {
    Sides s;
    if (!setup(c, s)) return;
    using HttpFn = const char* (*)(const char*);
    HttpFn warGet[2], warPost[2], osGet[2], osPost[2];
    PAIR("_Z11War_HttpGetPKc", warGet[0], warGet[1]);
    PAIR("_Z12War_HttpPostPKc", warPost[0], warPost[1]);
    PAIR("_Z10OS_HTTPGetPKc", osGet[0], osGet[1]);
    PAIR("_Z11OS_HTTPPostPKc", osPost[0], osPost[1]);
    HttpFn* fns[4] = {warGet, warPost, osGet, osPost};
    const char* names[4] = {"War_HttpGet", "War_HttpPost",
                            "OS_HTTPGet", "OS_HTTPPost"};
    std::string longBody(500, 'x');
    struct Var {
        bool startNull, exception;
        const char* url;
        std::string body;
    };
    const Var vars[] = {
        {true, false, "http://a/b?c=d", "halo"},
        {false, false, "http://a/b", ""},
        {true, true, "", "isi"},
        {false, true, "https://x/y", longBody},
        {true, false, "http://a", "baris1\nbaris2"},
    };
    for (int f = 0; f < 4; ++f)
        for (const Var& v : vars) {
            Preset p;
            p.startNullHttp = v.startNull;
            p.exception = v.exception;
            p.retString = v.body;
            compare2(c, s, p, names[f], [&](int side) {
                const char* r = fns[f][side](v.url);
                std::string out = retStr(r) + " http=" +
                                  refDesc(*s.warHttp[side]);
                std::free(const_cast<char*>(r));
                return out;
            });
        }
}

DT_TEST(wave35, w35_http_data_ensure,
        "_Z15War_HttpGetDataPKcPPc",
        "_Z14OS_HTTPGetDataPKcPPc",
        "_Z25WarHttp_EnsureInitializedv",
        "_Z23War_AddHttpGetLineFeedsb") {
    Sides s;
    if (!setup(c, s)) return;
    using DataFn = unsigned int (*)(const char*, char**);
    using VoidFn = void (*)();
    using IntFn = void (*)(int); // bool &1 quirk sweep
    DataFn warData[2], osData[2];
    VoidFn ensure[2];
    IntFn lineFeeds[2];
    PAIR("_Z15War_HttpGetDataPKcPPc", warData[0],
         warData[1]);
    PAIR("_Z14OS_HTTPGetDataPKcPPc", osData[0], osData[1]);
    PAIR("_Z25WarHttp_EnsureInitializedv", ensure[0],
         ensure[1]);
    PAIR("_Z23War_AddHttpGetLineFeedsb", lineFeeds[0],
         lineFeeds[1]);
    static char sentinelBuf[] = "SENTINEL";
    auto dataCall = [&](DataFn* fn, int side) {
        char* out = sentinelBuf;
        unsigned int len = fn[side]("http://a/data", &out);
        std::string r = "len=" + std::to_string(len);
        if (out == sentinelBuf) {
            r += " out=untouched";
        } else {
            r += " out=" +
                 esc(std::string(out, len));
            std::free(out);
        }
        return r + " http=" + refDesc(*s.warHttp[side]);
    };
    std::string binary("a\0b\xff", 4);
    std::string big(300, '\x7f');
    struct Var {
        bool startNull, exception, retNull;
        std::string bytes;
    };
    const Var vars[] = {
        {true, false, false, "hello"},
        {false, false, false, ""},
        {false, false, false, binary},
        {true, true, false, big},
        {false, false, true, ""},
        {true, true, true, ""},
    };
    for (const Var& v : vars) {
        Preset p;
        p.startNullHttp = v.startNull;
        p.exception = v.exception;
        p.retNull = v.retNull;
        p.retBytesMode = true;
        p.retBytes = v.bytes;
        compare2(c, s, p, "War_HttpGetData",
                 [&](int side) {
                     return dataCall(warData, side);
                 });
        compare2(c, s, p, "OS_HTTPGetData",
                 [&](int side) {
                     return dataCall(osData, side);
                 });
    }
    for (bool startNull : {true, false})
        for (bool exception : {false, true})
            for (bool nullObj : {false, true}) {
                Preset p;
                p.startNullHttp = startNull;
                p.exception = exception;
                p.nullNewObject = nullObj;
                compare2(c, s, p, "WarHttp_EnsureInitialized",
                         [&](int side) {
                             ensure[side]();
                             return "http=" +
                                    refDesc(
                                        *s.warHttp[side]);
                         });
            }
    for (int v : {0, 1, 2, 3, -1, 255})
        for (bool startNull : {false, true}) {
            Preset p;
            p.startNullHttp = startNull;
            compare2(c, s, p, "War_AddHttpGetLineFeeds",
                     [&](int side) {
                         lineFeeds[side](v);
                         return "http=" +
                                refDesc(*s.warHttp[side]);
                     });
        }
}

DT_TEST(wave35, w35_billing_submit_update,
        "_Z27OS_BillingSubmitPurchaseIDsP20OS_BillingPurchaseIDi",
        "_Z17AND_BillingUpdateb", "_Z16OS_BillingUpdatev",
        "_Z20AND_ConnectionChangeb",
        "_Z26OS_BillingConnectionStatusv",
        "_Z27WarBilling_changeConnectionP7_JNIEnvP8_jobjecth") {
    Sides s;
    if (!setup(c, s)) return;
    using SubmitFn = void (*)(PurchaseID*, int);
    using UpdateFn = void (*)(bool);
    using VoidFn = void (*)();
    using StatusFn = int (*)();
    using WarConnFn = void (*)(void*, void*, unsigned char);
    SubmitFn submit[2];
    UpdateFn andUpdate[2], connChange[2];
    VoidFn osUpdate[2];
    StatusFn status[2];
    WarConnFn warConn[2];
    PAIR("_Z27OS_BillingSubmitPurchaseIDsP20OS_Billing"
         "PurchaseIDi",
         submit[0], submit[1]);
    PAIR("_Z17AND_BillingUpdateb", andUpdate[0],
         andUpdate[1]);
    PAIR("_Z16OS_BillingUpdatev", osUpdate[0], osUpdate[1]);
    PAIR("_Z20AND_ConnectionChangeb", connChange[0],
         connChange[1]);
    PAIR("_Z26OS_BillingConnectionStatusv", status[0],
         status[1]);
    PAIR("_Z27WarBilling_changeConnectionP7_JNIEnvP8_"
         "jobjecth",
         warConn[0], warConn[1]);
    static PurchaseID ids3[3] = {{"sku_a"}, {"sku_b"},
                                 {"sku_c"}};
    static PurchaseID ids1[1] = {{"sku_z"}};
    Preset p;
    p.retBool = 1; // initBilling hasil dibuang native
    // Skrip state per sisi (file-local tidak bisa di-reset
    // di tengah case): urutan cabang di header file.
    compare2(c, s, p, "BillingSubmitUpdate script",
             [&](int side) {
                 std::string out;
                 out += "status0=" + retInt(status[side]());
                 andUpdate[side](false); // !appUsesBilling
                 out += " pre=" + itemsProbe(s, side);
                 submit[side](ids3, 3);
                 out += " submit3=" + itemsProbe(s, side) +
                        " status=" + retInt(status[side]());
                 s.skuChange[side]("sku_a", 0);
                 s.skuChange[side]("sku_b", 1);
                 s.skuChange[side]("sku_c", 2);
                 s.skuChange[side]("sku_missing", 0);
                 andUpdate[side](false);
                 out += " round1=" + itemsProbe(s, side);
                 s.skuChange[side]("sku_a", 3);
                 s.skuChange[side]("sku_b", 4);
                 s.skuChange[side]("sku_c", 0);
                 osUpdate[side](); // controlled=true
                 out += " round2=" + itemsProbe(s, side);
                 s.skuChange[side]("sku_a", 100);
                 s.skuChange[side]("sku_c", 5);
                 osUpdate[side]();
                 out += " round3=" + itemsProbe(s, side);
                 s.skuChange[side]("sku_a", 1);
                 andUpdate[side](false); // early: controlled
                 out += " early=" + itemsProbe(s, side);
                 andUpdate[side](true);
                 out += " late=" + itemsProbe(s, side) +
                        " purchA=" +
                        retBool(s.isPurchased[side]("sku_a"));
                 connChange[side](false);
                 out += " denied=" + retInt(status[side]());
                 connChange[side](true);
                 out += " ok=" + retInt(status[side]());
                 connChange[side](false);
                 out += " denied2=" +
                        retInt(status[side]());
                 // WarBilling_changeConnection menulis
                 // appDenied yang sama dengan yang dibaca
                 // status (appUsesBilling sudah true):
                 // 0/2/255 = denied (quirk !=1), 1 = ok.
                 // env/thiz tidak dipakai kedua sisi.
                 for (int v : {0, 1, 2, 255}) {
                     warConn[side](
                         &FakeVmEnv::instance().envPtr,
                         &g_clazzSentinel,
                         static_cast<unsigned char>(v));
                     out += " warConn" + std::to_string(v) +
                            "=" + retInt(status[side]());
                 }
                 submit[side](ids1, 0);
                 out += " submit0=" + itemsProbe(s, side);
                 submit[side](ids1, 1);
                 out += " submit1=" + itemsProbe(s, side) +
                        " status=" + retInt(status[side]());
                 return out;
             });
}

DT_TEST(wave35, w35_billing_request_price,
        "_Z16OS_BillingSetKeyPKc",
        "_Z25OS_BillingPurchaseRequestPKc",
        "_Z23OS_BillingPurchasePricePKc") {
    Sides s;
    if (!setup(c, s)) return;
    using VoidStrFn = void (*)(const char*);
    using BoolStrFn = bool (*)(const char*);
    using PriceFn = const char* (*)(const char*);
    using SubmitFn = void (*)(PurchaseID*, int);
    using UpdateFn = void (*)(bool);
    VoidStrFn setKey[2];
    BoolStrFn request[2];
    PriceFn price[2];
    SubmitFn submit[2];
    UpdateFn andUpdate[2], connChange[2];
    PAIR("_Z16OS_BillingSetKeyPKc", setKey[0], setKey[1]);
    PAIR("_Z25OS_BillingPurchaseRequestPKc", request[0],
         request[1]);
    PAIR("_Z23OS_BillingPurchasePricePKc", price[0],
         price[1]);
    // Setup saja (diklaim case lain di file ini).
    PAIR("_Z27OS_BillingSubmitPurchaseIDsP20OS_Billing"
         "PurchaseIDi",
         submit[0], submit[1]);
    PAIR("_Z17AND_BillingUpdateb", andUpdate[0],
         andUpdate[1]);
    PAIR("_Z20AND_ConnectionChangeb", connChange[0],
         connChange[1]);
    static PurchaseID ids2[2] = {{"sku_a"}, {"sku_b"}};
    std::string longPrice(120, '9');
    Preset p;
    compare2(c, s, p, "BillingRequestPrice script",
             [&](int side) {
                 std::string out;
                 // Guard !appUsesBilling: tanpa JNI.
                 out += "reqPre=" +
                        retBool(request[side]("sku_a"));
                 const char* pr = price[side]("sku_a");
                 out += " pricePre=" + retStr(pr);
                 setKey[side]("kunci-rahasia");
                 setKey[side]("");
                 presetState().retBool = 1;
                 submit[side](ids2, 2);
                 for (int rb : {0, 1, 2, 255}) {
                     presetState().retBool = rb;
                     out += " reqMiss" +
                            std::to_string(rb) + "=" +
                            retBool(
                                request[side]("sku_zz"));
                 }
                 // sku_a jadi purchased: request ditolak
                 // tanpa JNI.
                 s.skuChange[side]("sku_a", 0);
                 andUpdate[side](false);
                 presetState().retBool = 1;
                 out += " reqPurchased=" +
                        retBool(request[side]("sku_a"));
                 out += " reqHit=" +
                        retBool(request[side]("sku_b"));
                 const char* miss = price[side]("sku_zz");
                 out += " priceMiss=" + retStr(miss);
                 for (const std::string& body :
                      {std::string(""), std::string("Rp1.000"),
                       longPrice}) {
                     presetState().retString = body;
                     const char* r = price[side]("sku_b");
                     out += " price=" + retStr(r) +
                            " buf=" +
                            esc(s.pricePlain[side]);
                     std::free(const_cast<char*>(r));
                 }
                 connChange[side](false); // appDenied
                 out += " reqDenied=" +
                        retBool(request[side]("sku_b"));
                 const char* denied = price[side]("sku_b");
                 out += " priceDenied=" + retStr(denied);
                 connChange[side](true);
                 presetState().retBool = 1;
                 out += " reqBack=" +
                        retBool(request[side]("sku_b"));
                 return out;
             });
}

DT_TEST(wave35, w35_warbilling_forward,
        "_Z17WarBilling_AddSkuPKc",
        "_Z22WarBilling_InitBillingv",
        "_Z24WarBilling_SetBillingKeyPKc",
        "_Z26WarBilling_RequestPurchasePKc",
        "_Z25WarBilling_LocalizedPricePKc") {
    Sides s;
    if (!setup(c, s)) return;
    using VoidStrFn = void (*)(const char*);
    using BoolFn = bool (*)();
    using BoolStrFn = bool (*)(const char*);
    using PriceFn = const char* (*)(const char*);
    VoidStrFn addSku[2], setKey[2];
    BoolFn initBilling[2];
    BoolStrFn request[2];
    PriceFn price[2];
    PAIR("_Z17WarBilling_AddSkuPKc", addSku[0], addSku[1]);
    PAIR("_Z22WarBilling_InitBillingv", initBilling[0],
         initBilling[1]);
    PAIR("_Z24WarBilling_SetBillingKeyPKc", setKey[0],
         setKey[1]);
    PAIR("_Z26WarBilling_RequestPurchasePKc", request[0],
         request[1]);
    PAIR("_Z25WarBilling_LocalizedPricePKc", price[0],
         price[1]);
    Preset p;
    const char* names[] = {"", "sku_a", "sku \"x\""};
    for (const char* n : names) {
        compare2(c, s, p, "WarBilling_AddSku",
                 [&](int side) {
                     addSku[side](n);
                     return std::string("void");
                 });
        compare2(c, s, p, "WarBilling_SetBillingKey",
                 [&](int side) {
                     setKey[side](n);
                     return std::string("void");
                 });
    }
    for (int rb : {0, 1, 2, 255}) {
        Preset q;
        q.retBool = rb;
        compare2(c, s, q, "WarBilling_InitBilling",
                 [&](int side) {
                     return retBool(initBilling[side]());
                 });
        compare2(c, s, q, "WarBilling_RequestPurchase",
                 [&](int side) {
                     return retBool(request[side]("sku_a"));
                 });
    }
    std::string longPrice(120, '7');
    for (const std::string& body :
         {std::string(""), std::string("$0.99"), longPrice}) {
        Preset q;
        q.retString = body;
        compare2(c, s, q, "WarBilling_LocalizedPrice",
                 [&](int side) {
                     const char* r = price[side]("sku_a");
                     const char* buf =
                         side == 0 ? s.pricePlain[0]
                                   : s.priceMangled;
                     return retStr(r) + " buf=" + esc(buf) +
                            (r == buf ? " ptr=buffer"
                                      : " ptr=other");
                 });
    }
}

// Diag batch36 (0 klaim): belah billing_submit_update
// crash signal 11 per sisi. Setup saja, submit orig
// saja, submit rev saja (checkpoint sebelum/sesudah).
DT_TEST(wave35, w35_diag_billing_setup) {
    Sides s;
    c.check(true, "w35 diag checkpoint sebelum setup");
    if (!setup(c, s)) return;
    c.check(true, "w35 diag checkpoint sesudah setup");
}
DT_TEST(wave35, w35_diag_billing_submit_orig) {
    Sides s;
    if (!setup(c, s)) return;
    using SubmitFn = void (*)(PurchaseID*, int);
    SubmitFn submit[2];
    PAIR("_Z27OS_BillingSubmitPurchaseIDsP20OS_Billing"
         "PurchaseIDi",
         submit[0], submit[1]);
    static PurchaseID ids3[3] = {{"sku_a"}, {"sku_b"},
                                 {"sku_c"}};
    Preset p;
    p.retBool = 1;
    Outcome o = runSide(s, 0, p, [&](int side) {
        c.check(true, "w35 diag checkpoint sebelum submit orig");
        submit[side](ids3, 3);
        c.check(true, "w35 diag checkpoint sesudah submit orig");
        return itemsProbe(s, side);
    });
    c.check(!o.ret.empty(), "w35 diag submit orig selesai");
}
DT_TEST(wave35, w35_diag_billing_submit_rev) {
    Sides s;
    if (!setup(c, s)) return;
    using SubmitFn = void (*)(PurchaseID*, int);
    SubmitFn submit[2];
    PAIR("_Z27OS_BillingSubmitPurchaseIDsP20OS_Billing"
         "PurchaseIDi",
         submit[0], submit[1]);
    static PurchaseID ids3[3] = {{"sku_a"}, {"sku_b"},
                                 {"sku_c"}};
    Preset p;
    p.retBool = 1;
    Outcome o = runSide(s, 1, p, [&](int side) {
        c.check(true, "w35 diag checkpoint sebelum submit rev");
        submit[side](ids3, 3);
        c.check(true, "w35 diag checkpoint sesudah submit rev");
        return itemsProbe(s, side);
    });
    c.check(!o.ret.empty(), "w35 diag submit rev selesai");
}

// Diag batch37 (0 klaim): tahap sesudah submit pertama
// (skuChange/andUpdate/osUpdate/connChange/warConn/
// submit0/1) per sisi, checkpoint tiap tahap. State
// file-local tidak di-reset: diag ini jalan sebagai case
// tersendiri (fork per case), urutan sama script utama.
DT_TEST(wave35, w35_diag_billing_script_orig) {
    Sides s;
    if (!setup(c, s)) return;
    using SubmitFn = void (*)(PurchaseID*, int);
    using UpdateFn = void (*)(bool);
    using VoidFn = void (*)();
    using StatusFn = int (*)();
    using WarConnFn = void (*)(void*, void*, unsigned char);
    SubmitFn submit[2];
    UpdateFn andUpdate[2], connChange[2];
    VoidFn osUpdate[2];
    StatusFn status[2];
    WarConnFn warConn[2];
    PAIR("_Z27OS_BillingSubmitPurchaseIDsP20OS_Billing"
         "PurchaseIDi", submit[0], submit[1]);
    PAIR("_Z17AND_BillingUpdateb", andUpdate[0], andUpdate[1]);
    PAIR("_Z16OS_BillingUpdatev", osUpdate[0], osUpdate[1]);
    PAIR("_Z20AND_ConnectionChangeb", connChange[0],
         connChange[1]);
    PAIR("_Z26OS_BillingConnectionStatusv", status[0],
         status[1]);
    PAIR("_Z27WarBilling_changeConnectionP7_JNIEnvP8_"
         "jobjecth", warConn[0], warConn[1]);
    static PurchaseID ids3[3] = {{"sku_a"}, {"sku_b"},
                                 {"sku_c"}};
    static PurchaseID ids1[1] = {{"sku_z"}};
    Preset p;
    p.retBool = 1;
    const int side = 0;
    Outcome o = runSide(s, side, p, [&](int sd) {
        std::string out;
        c.check(true, "w35 diag checkpoint status0 orig");
        out += retInt(status[sd]());
        andUpdate[sd](false);
        c.check(true, "w35 diag checkpoint submit3 orig");
        submit[sd](ids3, 3);
        out += itemsProbe(s, sd);
        c.check(true, "w35 diag checkpoint skuChange orig");
        s.skuChange[sd]("sku_a", 0);
        s.skuChange[sd]("sku_b", 1);
        s.skuChange[sd]("sku_c", 2);
        s.skuChange[sd]("sku_missing", 0);
        c.check(true, "w35 diag checkpoint andUpdate orig");
        andUpdate[sd](false);
        out += itemsProbe(s, sd);
        s.skuChange[sd]("sku_a", 3);
        s.skuChange[sd]("sku_b", 4);
        s.skuChange[sd]("sku_c", 0);
        c.check(true, "w35 diag checkpoint osUpdate orig");
        osUpdate[sd]();
        out += itemsProbe(s, sd);
        c.check(true, "w35 diag checkpoint connChange orig");
        connChange[sd](false);
        out += retInt(status[sd]());
        connChange[sd](true);
        out += retInt(status[sd]());
        c.check(true, "w35 diag checkpoint warConn orig");
        for (int v : {0, 1, 2, 255}) {
            warConn[sd](&FakeVmEnv::instance().envPtr,
                        &g_clazzSentinel,
                        static_cast<unsigned char>(v));
            out += retInt(status[sd]());
        }
        c.check(true, "w35 diag checkpoint submit0/1 orig");
        submit[sd](ids1, 0);
        out += itemsProbe(s, sd);
        submit[sd](ids1, 1);
        out += itemsProbe(s, sd);
        c.check(true, "w35 diag checkpoint selesai orig");
        return out;
    });
    c.check(!o.ret.empty(), "w35 diag billing script orig");
}
DT_TEST(wave35, w35_diag_billing_script_rev) {
    Sides s;
    if (!setup(c, s)) return;
    using SubmitFn = void (*)(PurchaseID*, int);
    using UpdateFn = void (*)(bool);
    using VoidFn = void (*)();
    using StatusFn = int (*)();
    using WarConnFn = void (*)(void*, void*, unsigned char);
    SubmitFn submit[2];
    UpdateFn andUpdate[2], connChange[2];
    VoidFn osUpdate[2];
    StatusFn status[2];
    WarConnFn warConn[2];
    PAIR("_Z27OS_BillingSubmitPurchaseIDsP20OS_Billing"
         "PurchaseIDi", submit[0], submit[1]);
    PAIR("_Z17AND_BillingUpdateb", andUpdate[0], andUpdate[1]);
    PAIR("_Z16OS_BillingUpdatev", osUpdate[0], osUpdate[1]);
    PAIR("_Z20AND_ConnectionChangeb", connChange[0],
         connChange[1]);
    PAIR("_Z26OS_BillingConnectionStatusv", status[0],
         status[1]);
    PAIR("_Z27WarBilling_changeConnectionP7_JNIEnvP8_"
         "jobjecth", warConn[0], warConn[1]);
    static PurchaseID ids3[3] = {{"sku_a"}, {"sku_b"},
                                 {"sku_c"}};
    static PurchaseID ids1[1] = {{"sku_z"}};
    Preset p;
    p.retBool = 1;
    const int side = 1;
    Outcome o = runSide(s, side, p, [&](int sd) {
        std::string out;
        c.check(true, "w35 diag checkpoint status0 rev");
        out += retInt(status[sd]());
        andUpdate[sd](false);
        c.check(true, "w35 diag checkpoint submit3 rev");
        submit[sd](ids3, 3);
        out += itemsProbe(s, sd);
        c.check(true, "w35 diag checkpoint skuChange rev");
        s.skuChange[sd]("sku_a", 0);
        s.skuChange[sd]("sku_b", 1);
        s.skuChange[sd]("sku_c", 2);
        s.skuChange[sd]("sku_missing", 0);
        c.check(true, "w35 diag checkpoint andUpdate rev");
        andUpdate[sd](false);
        out += itemsProbe(s, sd);
        s.skuChange[sd]("sku_a", 3);
        s.skuChange[sd]("sku_b", 4);
        s.skuChange[sd]("sku_c", 0);
        c.check(true, "w35 diag checkpoint osUpdate rev");
        osUpdate[sd]();
        out += itemsProbe(s, sd);
        c.check(true, "w35 diag checkpoint connChange rev");
        connChange[sd](false);
        out += retInt(status[sd]());
        connChange[sd](true);
        out += retInt(status[sd]());
        c.check(true, "w35 diag checkpoint warConn rev");
        for (int v : {0, 1, 2, 255}) {
            warConn[sd](&FakeVmEnv::instance().envPtr,
                        &g_clazzSentinel,
                        static_cast<unsigned char>(v));
            out += retInt(status[sd]());
        }
        c.check(true, "w35 diag checkpoint submit0/1 rev");
        submit[sd](ids1, 0);
        out += itemsProbe(s, sd);
        submit[sd](ids1, 1);
        out += itemsProbe(s, sd);
        c.check(true, "w35 diag checkpoint selesai rev");
        return out;
    });
    c.check(!o.ret.empty(), "w35 diag billing script rev");
}
// Diag batch37 (0 klaim): request_price per sisi.
DT_TEST(wave35, w35_diag_billing_request_orig) {
    Sides s;
    if (!setup(c, s)) return;
    using VoidStrFn = void (*)(const char*);
    using BoolStrFn = bool (*)(const char*);
    using PriceFn = const char* (*)(const char*);
    using SubmitFn = void (*)(PurchaseID*, int);
    VoidStrFn setKey[2];
    BoolStrFn request[2];
    PriceFn price[2];
    SubmitFn submit[2];
    PAIR("_Z16OS_BillingSetKeyPKc", setKey[0], setKey[1]);
    PAIR("_Z25OS_BillingPurchaseRequestPKc", request[0],
         request[1]);
    PAIR("_Z23OS_BillingPurchasePricePKc", price[0], price[1]);
    PAIR("_Z27OS_BillingSubmitPurchaseIDsP20OS_Billing"
         "PurchaseIDi", submit[0], submit[1]);
    static PurchaseID ids2[2] = {{"sku_a"}, {"sku_b"}};
    Preset p;
    Outcome o = runSide(s, 0, p, [&](int sd) {
        std::string out;
        c.check(true, "w35 diag checkpoint reqPre orig");
        out += retBool(request[sd]("sku_a"));
        out += retStr(price[sd]("sku_a"));
        c.check(true, "w35 diag checkpoint setKey orig");
        setKey[sd]("kunci-rahasia");
        presetState().retBool = 1;
        c.check(true, "w35 diag checkpoint submit orig");
        submit[sd](ids2, 2);
        c.check(true, "w35 diag checkpoint request orig");
        out += retBool(request[sd]("sku_b"));
        c.check(true, "w35 diag checkpoint price orig");
        presetState().retString = "Rp1.000";
        const char* r = price[sd]("sku_b");
        out += retStr(r);
        std::free(const_cast<char*>(r));
        c.check(true, "w35 diag checkpoint selesai orig");
        return out;
    });
    c.check(!o.ret.empty(), "w35 diag billing request orig");
}
DT_TEST(wave35, w35_diag_billing_request_rev) {
    Sides s;
    if (!setup(c, s)) return;
    using VoidStrFn = void (*)(const char*);
    using BoolStrFn = bool (*)(const char*);
    using PriceFn = const char* (*)(const char*);
    using SubmitFn = void (*)(PurchaseID*, int);
    VoidStrFn setKey[2];
    BoolStrFn request[2];
    PriceFn price[2];
    SubmitFn submit[2];
    PAIR("_Z16OS_BillingSetKeyPKc", setKey[0], setKey[1]);
    PAIR("_Z25OS_BillingPurchaseRequestPKc", request[0],
         request[1]);
    PAIR("_Z23OS_BillingPurchasePricePKc", price[0], price[1]);
    PAIR("_Z27OS_BillingSubmitPurchaseIDsP20OS_Billing"
         "PurchaseIDi", submit[0], submit[1]);
    static PurchaseID ids2[2] = {{"sku_a"}, {"sku_b"}};
    Preset p;
    Outcome o = runSide(s, 1, p, [&](int sd) {
        std::string out;
        c.check(true, "w35 diag checkpoint reqPre rev");
        out += retBool(request[sd]("sku_a"));
        out += retStr(price[sd]("sku_a"));
        c.check(true, "w35 diag checkpoint setKey rev");
        setKey[sd]("kunci-rahasia");
        presetState().retBool = 1;
        c.check(true, "w35 diag checkpoint submit rev");
        submit[sd](ids2, 2);
        c.check(true, "w35 diag checkpoint request rev");
        out += retBool(request[sd]("sku_b"));
        c.check(true, "w35 diag checkpoint price rev");
        presetState().retString = "Rp1.000";
        const char* r = price[sd]("sku_b");
        out += retStr(r);
        std::free(const_cast<char*>(r));
        c.check(true, "w35 diag checkpoint selesai rev");
        return out;
    });
    c.check(!o.ret.empty(), "w35 diag billing request rev");
}

} // namespace wave35
