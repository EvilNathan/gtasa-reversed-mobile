// Differential A/B wave 40: upgrade parsial gelombang 10 --
// cluster pending-notification game-service (11 simbol).
// HEAD 374454d, verified 12.636/18.265.
//
// Asal parsial/tidak: proposals/library2/02-game-service-
// billing.md + fclass/game-service.md memberi tier parsial
// ke AND_OnStateLoaded/OnSnapshotLoading/OnSnapshotSelected/
// OnSnapshotCountLoaded + 6 WarGameService_notify* ("simpan
// flag/buffer lokal orig; teramati hanya via Update") dan
// tier tidak ke LIB_GameServiceUpdate ("dispatch
// OS_ApplicationEvent ke handler game orig tak teramati").
// Wave34 mengambil 53 forward JNI kedua TU yang sama dan
// mengecualikan tepat 11 simbol ini dengan alasan yang sama:
// dispatch tipe 12-19 jatuh ke default no-op
// OS_ApplicationEvent kedua sisi sehingga parameter event +
// urutan flag tak teramati, dan flag/buffer _ZL orig tak
// terbaca. Upgrade gelombang ini: sink dispatch diganti
// perekam lewat slot GOT OS_ApplicationEvent kedua DSO
// (pola wave37/38; rev slot "rev__Z19OS_ApplicationEvent...",
// fallback nama polos bila itu yang ada di DSO rev), jadi
// seluruh badan Update teramati (urutan dispatch, tipe,
// isi parameter: int sign-in/count, struct data
// {hasData,data,size} + byte-nya, flag dibersihkan,
// count -> -1, cabang lazy-create NewObject/NewGlobalRef).
// Sebaliknya badan 10 penulis pending teramati lewat
// dispatch Update berikutnya (probe, diklaim di case-nya
// sendiri) ditambah perekam fake-JNIEnv untuk marshaling
// notify* (GetArrayLength/GetByteArrayRegion/ExceptionCheck)
// dan perekam GOT __android_log_print untuk argumen
// CHECK_JNI_EXCEPTION (prio/tag/fmt/nomor baris). Model
// event yang persis per skrip menutup celah sirkular
// seeder<->probe: penulis no-op + Update no-op tidak bisa
// menghasilkan log event model, dan sebaliknya.
// Perilaku di seberang sink (handler game asli
// OS_ApplicationEvent, logcat Android, perilaku Java)
// bukan badan fungsi-fungsi ini dan tidak diklaim di sini.
//
// Alasan termurah sesudah wave39: fixture-nya subset setup
// wave34 yang sudah terbukti bentuknya (NVThreadInit
// fake-VM + AND_GameServiceInit mutex kedua sisi + storage
// bersama s_warGameService/class/ctor di-seed sentinel)
// plus 2 GOT-patch pola wave37/38; tanpa infra baru,
// payoff 11 simbol sekaligus menutup sisa L01/L02.
// Pembanding yang ditolak: CCheat kendaraan (tail-branch
// tanpa slot GOT, alasan wave39), NVEvent (alasan wave37:
// nama storage slot rev belum terverifikasi), RwIm2D/CFont
// (alasan wave32/33), sisa jpeg controller (alasan wave39:
// checkpoint pipeline hidup), deflate/trees zlib 14
// parsial (proposals/library2/05: layout DeflateState rev
// tidak kompatibel ABI dengan asli, A/B state jujur tidak
// mungkin tanpa reverse offset DWARF), png_image_read_* 8
// (pipeline simplified-API + longjmp error + transform
// colormap, jauh lebih mahal per simbol), dan layer3
// mpg123 6 (state decoder hidup).
//
// Klaim file ini: 11 simbol, 11 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger + seluruh
// native/tests/*.cpp saat file ini ditulis), dipanggil
// literal di body case-nya pada cabang pembentuk badannya:
//   w40_gs_update            LIB_GameServiceUpdate        0x3235A4
//   w40_and_state_loaded     AND_OnStateLoaded            0x324E30
//   w40_and_snapshot_loading AND_OnSnapshotLoading        0x3256A0
//   w40_and_snapshot_selected AND_OnSnapshotSelected      0x3256B0
//   w40_and_snapshot_count   AND_OnSnapshotCountLoaded    0x32575C
//   w40_notify_signin_change WarGameService_notifySignInChange
//                                                         0x3341B8
//   w40_notify_signin_failed WarGameService_notifySignInFailed
//                                                         0x334204
//   w40_notify_state_loaded  WarGameService_notifyStateLoaded
//                                                         0x33468C
//   w40_notify_snapshot_loading
//                            WarGameService_notifySnapshotLoading
//                                                         0x3348CC
//   w40_notify_snapshot_selected
//                            WarGameService_notifySnapshotSelected
//                                                         0x3348DC
//   w40_notify_snapshot_count
//                            WarGameService_notifySnapshotCountLoaded
//                                                         0x334A18
//
// Cakupan cabang:
// - Update: cabang service sudah ada (tanpa NewObject),
//   cabang lazy-create (NewObject class/ctor/thiz +
//   NewGlobalRef, update kedua tanpa create lagi), cabang
//   lazy-create + exception preset (logPrint baris 200 +
//   ExceptionDescribe, dispatch tetap jalan), dispatch
//   semua 7 flag sekaligus dengan urutan seed teracak
//   (model urutan 12,13,14,15,18,19,17 + isi parameter
//   persis), update kedua sesudah dispatch (tanpa event:
//   flag bersih + count -1), sign-in false -> param 1,
//   count negatif/0. Seed flag lewat penulis pending
//   (setup di case ini; badan mereka diklaim di case
//   masing-masing) + AND_OnSignInChange/Failed dan
//   AND_OnAchievementsLoaded (setup, sudah ter-klaim/
//   verified gelombang lama).
// - AND_OnStateLoaded: status 0 (event 15 hasData=0 quirk,
//   byte persis), status 1/-1/2 (tanpa simpan, tanpa
//   event), data nullptr size 0, data non-null size 0,
//   size sebagian buffer, size negatif (tersimpan apa
//   adanya), timpa pending (buffer lama dibebaskan,
//   event hanya isi kedua), simpan sesudah dispatch
//   (pointer dangling lama tidak dibebaskan ulang).
//   Kepemilikan buffer berpindah ke fungsi (Update
//   delete[]-nya); buffer status!=0 sengaja dibiarkan
//   bocor adapter agar divergensi simpan tidak jadi
//   double-free adapter.
// - AND_OnSnapshotLoading: satu panggilan -> event 18
//   param null, dua panggilan -> tetap satu event,
//   dispatch kedua kosong. Itu seluruh badannya (16 B).
// - AND_OnSnapshotSelected: data -> event 19 hasData=1,
//   data nullptr size 99 -> hasData=0/size 0 (quirk
//   size di-nol-kan), data size 0 -> hasData=1, timpa
//   pending, size negatif.
// - AND_OnSnapshotCountLoaded: 0/42 -> event 17 nilai
//   persis, -1/INT_MIN -> tanpa event, timpa sebelum
//   dispatch -> hanya nilai terakhir.
// - notifySignInChange: nilai 1 -> event 12 param 0,
//   0/2/255 -> param 1 (quirk ==1), env nullptr dan
//   thiz nullptr (keduanya diabaikan badan), tanpa
//   panggilan JNI sama sekali di log.
// - notifySignInFailed: event 13; sesudah sign-in true
//   pending, drain memberi 12 param 1 (s_isSignedIn
//   ditimpa false) lalu 13; env nullptr.
// - notifyStateLoaded: array byte status 0 (log
//   GetArrayLength/GetByteArrayRegion/ExceptionCheck +
//   event 15 byte persis, hasData=0), status 3 (copy
//   tetap jalan, tanpa simpan/event), array nullptr
//   (tanpa GetArrayLength, event data null size 0),
//   array kosong (data non-null size 0), int kedua
//   diabaikan, exception preset (logPrint baris 539 +
//   ExceptionDescribe, event tetap ter-dispatch).
// - notifySnapshotLoading: env nullptr -> event 18,
//   dua panggilan -> satu event (tanpa mutex, quirk
//   source; ketiadaan lock tidak teramati langsung dan
//   tidak diklaim terbukti).
// - notifySnapshotSelected: array -> event 19 hasData=1,
//   nullptr -> hasData=0 size 0, kosong -> hasData=1
//   size 0, exception preset baris 656.
// - notifySnapshotCountLoaded: 3 -> event 17 + log
//   ExceptionCheck, -2 -> tanpa event, timpa, exception
//   preset baris 665.
//
// Normalisasi state (dinyatakan eksplisit): flag pending
// orig adalah _ZL tak ter-seed, jadi state awal tiap case
// dinormalisasi dengan dua kali Update per sisi di setup
// (service sentinel); log drain pertama dibuang -- nilai
// awal s_snapshotCount .data orig BELUM TERBUKTI (catatan
// source L01: rev menginisialisasi 0) dan inisialisasi
// storage bukan badan fungsi yang diklaim di sini --
// sedangkan drain kedua wajib tanpa event di kedua sisi
// (dicek; itu bukti flag bersih + count -1). Setiap skrip
// diakhiri drain Update yang log-nya ikut dibandingkan,
// jadi skrip berikutnya mulai dari state yang sama.
// Asimetri wave34 dipertahankan: s_event_globalThiz orig
// _ZL tak ter-seed, rev di-seed nullptr meniru harness
// segar; bila orig ternyata non-null, argumen NewObject
// tercatat BADREF vs null dan case update gagal eksplisit.
// Kalau slot GOT OS_ApplicationEvent/__android_log_print
// tidak ada di salah satu DSO (panggilan BL langsung),
// setup gagal eksplisit: klaim tidak diturunkan ke
// cabang gate saja dan simbol tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT kedua sink di kedua DSO belum
// terverifikasi tanpa run. Integrator: regen
// cases.inc/ledger.inc lewat tools/gen_includes.py. Case
// yang lulus menaikkan tepat simbol daftarnya; tidak ada
// yang verified karena ditulis.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <climits>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <initializer_list>
#include <memory>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <vector>

namespace wave40 {

using u8 = uint8_t;

#define PAIR(mangled, o, r)                                            \
    do {                                                               \
        if (!c.pair(mangled, o, r)) return;                            \
    } while (0)

// ------------------------------------------------ fake JNI recorder
// Slot env TERAMATI (L02WarGameService.h, offset/8):
// ExceptionDescribe 16, NewGlobalRef 21, NewObjectV 29,
// GetArrayLength 171, GetByteArrayRegion 200,
// ExceptionCheck 228. VM: AttachCurrentThread 4,
// DetachCurrentThread 5, GetEnv 6 (preseden wave32/34).
struct FakeObj {
    int id = 0;
    int len = 0; // GetArrayLength
    std::vector<u8> bytes;
};
struct Preset {
    bool exception = false;
    bool startNull = false; // s_warGameService awal null
};

std::vector<std::string> g_log;
std::vector<std::unique_ptr<FakeObj>> g_pool;
Preset g_preset;
int g_nextId = 1;
int g_serviceSentinel = 0;
int g_classSentinel = 0;
int g_ctorSentinel = 0;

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
FakeObj* newObj() {
    auto o = std::make_unique<FakeObj>();
    o->id = g_nextId++;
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
    if (p == &g_ctorSentinel) return "ctor";
    FakeObj* o = findObj(p);
    if (!o) return "BADREF";
    return "#" + std::to_string(o->id);
}
void resetFake() {
    g_log.clear();
    g_pool.clear();
    g_nextId = 1;
}
// Fixture array byte untuk notify*: dibuat sesudah
// resetFake di dalam run sisi, urutan id sama kedua sisi.
void* makeByteArray(const std::string& bytes) {
    FakeObj* a = newObj();
    a->len = static_cast<int>(bytes.size());
    a->bytes.assign(bytes.begin(), bytes.end());
    return a;
}

void fvExceptionDescribe(void*) {
    g_log.push_back("ExceptionDescribe");
}
void* fvNewGlobalRef(void*, void* obj) {
    g_log.push_back("NewGlobalRef " + refDesc(obj) + " -> " +
                    refDesc(obj));
    return obj;
}
void* fvNewObjectV(void*, void* cls, void* mid, va_list ap) {
    void* arg = va_arg(ap, void*);
    FakeObj* o = newObj();
    g_log.push_back("NewObject class=" + refDesc(cls) +
                    " ctor=" + refDesc(mid) +
                    " arg=" + refDesc(arg) + " ret=#" +
                    std::to_string(o->id));
    return o;
}
int fvGetArrayLength(void*, void* array) {
    FakeObj* o = findObj(array);
    int n = o ? o->len : -1;
    g_log.push_back("GetArrayLength " + refDesc(array) + " -> " +
                    std::to_string(n));
    return n;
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
unsigned char fvExceptionCheck(void*) {
    g_log.push_back(std::string("ExceptionCheck -> ") +
                    (g_preset.exception ? "1" : "0"));
    return g_preset.exception ? 1 : 0;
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
        envTable[29] = reinterpret_cast<void*>(&fvNewObjectV);
        envTable[171] = reinterpret_cast<void*>(&fvGetArrayLength);
        envTable[200] =
            reinterpret_cast<void*>(&fvGetByteArrayRegion);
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
void* fakeEnv() { return &FakeVmEnv::instance().envPtr; }

// ------------------------------------------------------- GOT perekam
// Slot GOT DT_JMPREL per nama simbol (pola wave37/38).
void** findGotSlot(void* fnPtr, const char* name) {
    Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info) || !info.dli_fbase)
        return nullptr;
    uintptr_t base = reinterpret_cast<uintptr_t>(info.dli_fbase);
    const auto* eh = reinterpret_cast<const Elf64_Ehdr*>(base);
    if (std::memcmp(eh->e_ident, ELFMAG, SELFMAG) != 0)
        return nullptr;
    const Elf64_Dyn* dyn = nullptr;
    for (int i = 0; i < eh->e_phnum; ++i) {
        const auto* ph = reinterpret_cast<const Elf64_Phdr*>(
            base + eh->e_phoff + i * eh->e_phentsize);
        if (ph->p_type == PT_DYNAMIC)
            dyn = reinterpret_cast<const Elf64_Dyn*>(base +
                                                     ph->p_vaddr);
    }
    if (!dyn) return nullptr;
    uintptr_t jmprel = 0, symtab = 0, strtab = 0;
    size_t pltrelsz = 0;
    for (const Elf64_Dyn* d = dyn; d->d_tag != DT_NULL; ++d) {
        if (d->d_tag == DT_JMPREL) jmprel = base + d->d_un.d_ptr;
        if (d->d_tag == DT_PLTRELSZ) pltrelsz = d->d_un.d_val;
        if (d->d_tag == DT_SYMTAB) symtab = base + d->d_un.d_ptr;
        if (d->d_tag == DT_STRTAB) strtab = base + d->d_un.d_ptr;
    }
    if (!jmprel || !symtab || !strtab) return nullptr;
    for (size_t off = 0; off + sizeof(Elf64_Rela) <= pltrelsz;
         off += sizeof(Elf64_Rela)) {
        const auto* rel =
            reinterpret_cast<const Elf64_Rela*>(jmprel + off);
        unsigned sym = ELF64_R_SYM(rel->r_info);
        const auto* s = reinterpret_cast<const Elf64_Sym*>(
            symtab + sym * sizeof(Elf64_Sym));
        const char* symName =
            reinterpret_cast<const char*>(strtab + s->st_name);
        if (std::strcmp(symName, name) == 0)
            return reinterpret_cast<void**>(base + rel->r_offset);
    }
    return nullptr;
}

struct GotPatch {
    void** slot = nullptr;
    void* old = nullptr;
    bool ok = false;
    bool apply(void** s, void* value) {
        slot = s;
        long ps = sysconf(_SC_PAGESIZE);
        if (!slot || ps <= 0) return false;
        uintptr_t page = reinterpret_cast<uintptr_t>(slot) &
                         ~(uintptr_t)(ps - 1);
        size_t len = (size_t)ps + sizeof(void*);
        if (mprotect(reinterpret_cast<void*>(page), len,
                     PROT_READ | PROT_WRITE) != 0)
            return false;
        old = *slot;
        *slot = value;
        ok = true;
        return true;
    }
    void restore() {
        if (ok && slot) *slot = old;
        ok = false;
    }
};

// Perekam dispatch: isi parameter disalin saat panggilan
// (Update delete[] buffer data sesudah event). Layout
// WarGameServiceData TERAMATI L02WarGameService.h:
// hasData +0x0, data +0x8, size (long) +0x10, ukuran 0x18.
void recApplicationEvent(int type, void* param) {
    std::string s = "event " + std::to_string(type);
    if (type == 12 || type == 17) {
        s += param ? " param=" +
                         std::to_string(
                             *static_cast<const int*>(param))
                   : " param=null";
    } else if (type == 15 || type == 19) {
        if (!param) {
            s += " param=null";
        } else {
            const u8* p = static_cast<const u8*>(param);
            unsigned has = p[0];
            const u8* data = nullptr;
            int64_t size = 0;
            std::memcpy(&data, p + 8, sizeof data);
            std::memcpy(&size, p + 0x10, sizeof size);
            s += " has=" + std::to_string(has) +
                 " size=" + std::to_string(size) +
                 (data ? " data=nonnull" : " data=null");
            if (!data)
                s += " bytes=-";
            else if (size < 0 || size > 4096)
                s += " bytes=BADSIZE";
            else
                s += " bytes=" +
                     esc(std::string(
                         reinterpret_cast<const char*>(data),
                         static_cast<size_t>(size)));
        }
    } else {
        s += param ? " param=nonnull" : " param=null";
    }
    g_log.push_back(s);
}
int recLogPrint(int prio, const char* tag, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int line = va_arg(ap, int);
    va_end(ap);
    g_log.push_back("logPrint prio=" + std::to_string(prio) +
                    " tag=" + esc(tag ? tag : "(null)") +
                    " fmt=" + esc(fmt ? fmt : "(null)") +
                    " line=" + std::to_string(line));
    return 0;
}

// ------------------------------------------------------- fixture
struct Sides {
    void** service = nullptr; // bersama orig/rev (wave34)
    void** cls = nullptr;
    void** ctor = nullptr;
    void* savedService = nullptr;
    void* savedCls = nullptr;
    void* savedCtor = nullptr;
    void** achievements[2] = {};
    int* achCount[2] = {};
    using VoidFn = void (*)();
    using SignInFn = void (*)(bool);
    using OnAchFn = void (*)(int, const char**, bool*, int*, int*);
    using StateLoadedFn = void (*)(int, u8*, int);
    using SnapSelectedFn = void (*)(u8*, int);
    using CountFn = void (*)(int);
    VoidFn update[2] = {};       // probe / klaim case update
    SignInFn onSignIn[2] = {};   // seeder setup
    VoidFn onSignInFailed[2] = {};
    OnAchFn onAch[2] = {};
    StateLoadedFn andState[2] = {};
    VoidFn andSnapLoading[2] = {};
    SnapSelectedFn andSnapSel[2] = {};
    CountFn andCount[2] = {};
    std::vector<GotPatch> patches;
    bool ok = false;
    ~Sides() {
        for (auto& p : patches) p.restore();
        if (service) *service = savedService;
        if (cls) *cls = savedCls;
        if (ctor) *ctor = savedCtor;
    }
};

bool setup(dt::Ctx& c, Sides& s) {
    using InitFn = void (*)(void*);
    using EnvFn = void* (*)();
    InitFn oThreadInit, rThreadInit;
    EnvFn oEnv, rEnv;
    Sides::VoidFn oGsInit, rGsInit;
    if (!c.pair("_Z12NVThreadInitP7_JavaVM", oThreadInit,
                rThreadInit))
        return false;
    if (!c.pair("_Z24NVThreadGetCurrentJNIEnvv", oEnv, rEnv))
        return false;
    if (!c.pair("_Z19AND_GameServiceInitv", oGsInit, rGsInit))
        return false;
    if (!c.pair("_Z21LIB_GameServiceUpdatev", s.update[0],
                s.update[1]))
        return false;
    if (!c.pair("_Z18AND_OnSignInChangeb", s.onSignIn[0],
                s.onSignIn[1]))
        return false;
    if (!c.pair("_Z18AND_OnSignInFailedv", s.onSignInFailed[0],
                s.onSignInFailed[1]))
        return false;
    if (!c.pair("_Z24AND_OnAchievementsLoadediPPKcPbPiS3_",
                s.onAch[0], s.onAch[1]))
        return false;
    if (!c.pair("_Z17AND_OnStateLoaded25LIB_CloudLoadResultStatusPhi",
                s.andState[0], s.andState[1]))
        return false;
    if (!c.pair("_Z21AND_OnSnapshotLoadingv", s.andSnapLoading[0],
                s.andSnapLoading[1]))
        return false;
    if (!c.pair("_Z22AND_OnSnapshotSelectedPhi", s.andSnapSel[0],
                s.andSnapSel[1]))
        return false;
    if (!c.pair("_Z25AND_OnSnapshotCountLoadedi", s.andCount[0],
                s.andCount[1]))
        return false;

    // GOT perekam kedua sink, kedua DSO; tidak ada = gagal
    // eksplisit (lihat header), bukan klaim gate saja.
    void** oEvent = findGotSlot(
        reinterpret_cast<void*>(s.update[0]),
        "_Z19OS_ApplicationEvent11OSEventTypePv");
    void** rEvent = findGotSlot(
        reinterpret_cast<void*>(s.update[1]),
        "rev__Z19OS_ApplicationEvent11OSEventTypePv");
    void** rEventPlain = findGotSlot(
        reinterpret_cast<void*>(s.update[1]),
        "_Z19OS_ApplicationEvent11OSEventTypePv");
    void** oLog = findGotSlot(reinterpret_cast<void*>(s.update[0]),
                              "__android_log_print");
    void** rLog = findGotSlot(reinterpret_cast<void*>(s.update[1]),
                              "__android_log_print");
    c.check(oEvent != nullptr, "w40 slot GOT orig OS_ApplicationEvent");
    c.check(rEvent != nullptr || rEventPlain != nullptr,
            "w40 slot GOT rev OS_ApplicationEvent");
    c.check(oLog != nullptr, "w40 slot GOT orig __android_log_print");
    c.check(rLog != nullptr, "w40 slot GOT rev __android_log_print");
    if (!oEvent || (!rEvent && !rEventPlain) || !oLog || !rLog)
        return false;
    auto patch = [&](void** slot, void* value) {
        if (!slot) return true;
        for (auto& p : s.patches)
            if (p.slot == slot) return true; // slot sama, sekali saja
        s.patches.emplace_back();
        return s.patches.back().apply(slot, value);
    };
    bool patched =
        patch(oEvent, reinterpret_cast<void*>(&recApplicationEvent)) &&
        patch(rEvent, reinterpret_cast<void*>(&recApplicationEvent)) &&
        patch(rEventPlain,
              reinterpret_cast<void*>(&recApplicationEvent)) &&
        patch(oLog, reinterpret_cast<void*>(&recLogPrint)) &&
        patch(rLog, reinterpret_cast<void*>(&recLogPrint));
    c.check(patched, "w40 GOT patch sink");
    if (!patched) return false;

    FakeVmEnv& fv = FakeVmEnv::instance();
    oThreadInit(&fv.vmPtr);
    rThreadInit(&fv.vmPtr);
    oGsInit();
    rGsInit();
    // Storage bersama: seed sekali lewat dynsym orig (wave34).
    s.service = c.orig<void**>("s_warGameService");
    s.cls = c.orig<void**>("s_warGameService_class");
    s.ctor = c.orig<void**>("s_warGameService_ctor");
    if (!s.service || !s.cls || !s.ctor) {
        c.check(false, "w40 s_warGameService tidak ter-resolve");
        return false;
    }
    s.savedService = *s.service;
    s.savedCls = *s.cls;
    s.savedCtor = *s.ctor;
    *s.cls = &g_classSentinel;
    *s.ctor = &g_ctorSentinel;
    // s_event_globalThiz rev = nullptr (asimetri di header).
    void** revThiz = c.rev<void**>("s_event_globalThiz");
    if (!revThiz) {
        c.check(false, "w40 rev s_event_globalThiz tidak ada");
        return false;
    }
    *revThiz = nullptr;
    s.achievements[0] = c.orig<void**>("achievements");
    s.achievements[1] = c.rev<void**>("achievements");
    s.achCount[0] = c.orig<int*>("achievementCount");
    s.achCount[1] = c.rev<int*>("achievementCount");
    for (int side = 0; side < 2; ++side) {
        if (!s.achievements[side] || !s.achCount[side]) {
            c.check(false, "w40 global cache tidak ada");
            return false;
        }
        // Sengaja leak cache lama: cabang achievements==nullptr.
        *s.achievements[side] = nullptr;
        *s.achCount[side] = 0;
    }
    // Warmup: AttachCurrentThread sekali per sisi di sini.
    resetFake();
    void* eo = oEnv();
    resetFake();
    void* er = rEnv();
    c.check(eo == &fv.envPtr && er == &fv.envPtr,
            "w40 env kedua sisi = fake env");
    // Normalisasi state pending (lihat header): drain
    // pertama dibuang, drain kedua wajib tanpa event.
    for (int side = 0; side < 2; ++side) {
        resetFake();
        g_preset = Preset{};
        *s.service = &g_serviceSentinel;
        s.update[side]();
        resetFake();
        s.update[side]();
        bool anyEvent = false;
        for (const auto& line : g_log)
            if (line.rfind("event ", 0) == 0) anyEvent = true;
        c.check(!anyEvent, side ? "w40 drain rev bersih"
                                : "w40 drain orig bersih");
        if (anyEvent) return false;
    }
    s.ok = true;
    return true;
}

struct Outcome {
    std::vector<std::string> log;
};
template <typename F>
Outcome runSide(Sides& s, int side, const Preset& preset, F&& f) {
    resetFake();
    g_preset = preset;
    *s.service = preset.startNull
                     ? nullptr
                     : static_cast<void*>(&g_serviceSentinel);
    f(side);
    return {g_log};
}
std::vector<std::string> eventLines(const Outcome& o) {
    std::vector<std::string> out;
    for (const auto& line : o.log)
        if (line.rfind("event ", 0) == 0) out.push_back(line);
    return out;
}
int countContaining(const Outcome& o, const char* needle) {
    int n = 0;
    for (const auto& line : o.log)
        if (line.find(needle) != std::string::npos) ++n;
    return n;
}
// Bandingkan log penuh orig vs rev + model event persis
// (agar kedua sisi yang sama-sama no-op tidak lulus).
void compareModel(dt::Ctx& c, const Outcome& o, const Outcome& r,
                  std::initializer_list<const char*> wantEvents,
                  const char* what) {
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
        return;
    }
    std::vector<std::string> want(wantEvents.begin(),
                                  wantEvents.end());
    if (eventLines(o) != want) {
        std::string msg = std::string(what) + " event model beda:";
        for (const auto& e : eventLines(o)) msg += " [" + e + "]";
        c.check(false, msg.c_str());
        return;
    }
    c.check(true, what);
}
template <typename F>
void script(dt::Ctx& c, Sides& s, const Preset& p,
            std::initializer_list<const char*> wantEvents,
            const char* what, F&& f) {
    compareModel(c, runSide(s, 0, p, f), runSide(s, 1, p, f),
                 wantEvents, what);
}
// Buffer kepemilikan berpindah ke fungsi yang diuji
// (Update delete[]-nya); selalu new[] agar sah di-delete[].
u8* dupBytes(const std::string& bytes) {
    u8* p = new u8[bytes.empty() ? 1 : bytes.size()];
    if (!bytes.empty()) std::memcpy(p, bytes.data(), bytes.size());
    return p;
}
void seedAchievements(Sides& s, int side) {
    const char* ids[] = {"ach_a"};
    bool unlocked[] = {true};
    int cur[] = {3};
    int total[] = {10};
    s.onAch[side](1, ids, unlocked, cur, total);
}

} // namespace wave40

// ------------------------------------------------------------- cases
DT_TEST(wave40, w40_gs_update, "_Z21LIB_GameServiceUpdatev") {
    using namespace wave40;
    Sides s;
    if (!setup(c, s)) return;
    using VoidFn = void (*)();
    VoidFn fn[2];
    PAIR("_Z21LIB_GameServiceUpdatev", fn[0], fn[1]);

    // Service sudah ada, tak ada pending: tanpa event,
    // tanpa NewObject.
    script(c, s, Preset{}, {}, "w40 update idle", [&](int side) {
        fn[side]();
        fn[side]();
    });
    // Lazy-create: NewObject + NewGlobalRef sekali, update
    // kedua memakai objek yang sama.
    {
        Preset p;
        p.startNull = true;
        Outcome o = runSide(s, 0, p, [&](int side) {
            fn[side]();
            fn[side]();
        });
        Outcome r = runSide(s, 1, p, [&](int side) {
            fn[side]();
            fn[side]();
        });
        compareModel(c, o, r, {}, "w40 update lazy-create");
        c.check(countContaining(o, "NewObject") == 1 &&
                    countContaining(o, "NewGlobalRef") == 1,
                "w40 update lazy-create model");
    }
    // Lazy-create + exception: logPrint baris 200 +
    // ExceptionDescribe, dispatch pending tetap jalan.
    {
        Preset p;
        p.startNull = true;
        p.exception = true;
        Outcome o = runSide(s, 0, p, [&](int side) {
            s.onSignIn[side](true);
            fn[side]();
        });
        Outcome r = runSide(s, 1, p, [&](int side) {
            s.onSignIn[side](true);
            fn[side]();
        });
        compareModel(c, o, r, {"event 12 param=0"},
                     "w40 update lazy+exception+dispatch");
        c.check(countContaining(o, "logPrint") == 1 &&
                    countContaining(o, "line=200") == 1 &&
                    countContaining(o, "ExceptionDescribe") == 1,
                "w40 update exception model");
    }
    // Semua flag sekaligus, urutan seed teracak: model
    // urutan dispatch 12,13,14,15,18,19,17 + isi parameter.
    script(c, s, Preset{},
           {"event 12 param=0", "event 13 param=null",
            "event 14 param=null",
            "event 15 has=0 size=10 data=nonnull "
            "bytes=\"cloud-data\"",
            "event 18 param=null",
            "event 19 has=1 size=4 data=nonnull bytes=\"snap\"",
            "event 17 param=7"},
           "w40 update dispatch semua", [&](int side) {
               s.andCount[side](7);
               s.andSnapSel[side](dupBytes("snap"), 4);
               s.andSnapLoading[side]();
               s.andState[side](0, dupBytes("cloud-data"), 10);
               seedAchievements(s, side);
               s.onSignInFailed[side]();
               s.onSignIn[side](true);
               fn[side]();
           });
    // Sesudah dispatch: flag bersih + count -1, update
    // berikutnya tanpa event.
    script(c, s, Preset{}, {}, "w40 update sesudah dispatch",
           [&](int side) { fn[side](); });
    // Sign-in false -> param 1; count negatif tanpa event,
    // count 0 -> event 17 param 0.
    script(c, s, Preset{}, {"event 12 param=1"},
           "w40 update signin false", [&](int side) {
               s.onSignIn[side](false);
               fn[side]();
           });
    script(c, s, Preset{}, {}, "w40 update count negatif",
           [&](int side) {
               s.andCount[side](-5);
               fn[side]();
           });
    script(c, s, Preset{}, {"event 17 param=0"},
           "w40 update count nol", [&](int side) {
               s.andCount[side](0);
               fn[side]();
           });
}

DT_TEST(wave40, w40_and_state_loaded,
        "_Z17AND_OnStateLoaded25LIB_CloudLoadResultStatusPhi") {
    using namespace wave40;
    Sides s;
    if (!setup(c, s)) return;
    using Fn = void (*)(int, u8*, int);
    Fn fn[2];
    PAIR("_Z17AND_OnStateLoaded25LIB_CloudLoadResultStatusPhi",
         fn[0], fn[1]);

    script(c, s, Preset{},
           {"event 15 has=0 size=3 data=nonnull bytes=\"abc\""},
           "w40 and state ok", [&](int side) {
               fn[side](0, dupBytes("abc"), 3);
               s.update[side]();
           });
    // Status != 0: tanpa simpan, tanpa event (buffer
    // sengaja bocor, lihat header).
    for (int status : {1, -1, 2}) {
        script(c, s, Preset{}, {}, "w40 and state status gagal",
               [&](int side) {
                   fn[side](status, dupBytes("xyz"), 3);
                   s.update[side]();
               });
    }
    script(c, s, Preset{},
           {"event 15 has=0 size=0 data=null bytes=-"},
           "w40 and state data null", [&](int side) {
               fn[side](0, nullptr, 0);
               s.update[side]();
           });
    script(c, s, Preset{},
           {"event 15 has=0 size=0 data=nonnull bytes=\"\""},
           "w40 and state size nol", [&](int side) {
               fn[side](0, dupBytes(""), 0);
               s.update[side]();
           });
    script(c, s, Preset{},
           {"event 15 has=0 size=5 data=nonnull bytes=\"12345\""},
           "w40 and state size sebagian", [&](int side) {
               fn[side](0, dupBytes("12345678"), 5);
               s.update[side]();
           });
    script(c, s, Preset{},
           {"event 15 has=0 size=-3 data=nonnull bytes=BADSIZE"},
           "w40 and state size negatif", [&](int side) {
               fn[side](0, dupBytes("abc"), -3);
               s.update[side]();
           });
    // Timpa pending: hanya isi kedua ter-dispatch.
    script(c, s, Preset{},
           {"event 15 has=0 size=7 data=nonnull bytes=\"second!\""},
           "w40 and state timpa pending", [&](int side) {
               fn[side](0, dupBytes("first"), 5);
               fn[side](0, dupBytes("second!"), 7);
               s.update[side]();
           });
    // Simpan lagi sesudah dispatch (dangling lama tak
    // dibebaskan ulang).
    script(c, s, Preset{},
           {"event 15 has=0 size=2 data=nonnull bytes=\"aa\"",
            "event 15 has=0 size=2 data=nonnull bytes=\"bb\""},
           "w40 and state dua siklus", [&](int side) {
               fn[side](0, dupBytes("aa"), 2);
               s.update[side]();
               fn[side](0, dupBytes("bb"), 2);
               s.update[side]();
           });
}

DT_TEST(wave40, w40_and_snapshot_loading,
        "_Z21AND_OnSnapshotLoadingv") {
    using namespace wave40;
    Sides s;
    if (!setup(c, s)) return;
    using Fn = void (*)();
    Fn fn[2];
    PAIR("_Z21AND_OnSnapshotLoadingv", fn[0], fn[1]);

    script(c, s, Preset{}, {"event 18 param=null"},
           "w40 and snapshot loading", [&](int side) {
               fn[side]();
               s.update[side]();
           });
    script(c, s, Preset{}, {"event 18 param=null"},
           "w40 and snapshot loading dua kali", [&](int side) {
               fn[side]();
               fn[side]();
               s.update[side]();
               s.update[side]();
           });
}

DT_TEST(wave40, w40_and_snapshot_selected,
        "_Z22AND_OnSnapshotSelectedPhi") {
    using namespace wave40;
    Sides s;
    if (!setup(c, s)) return;
    using Fn = void (*)(u8*, int);
    Fn fn[2];
    PAIR("_Z22AND_OnSnapshotSelectedPhi", fn[0], fn[1]);

    script(c, s, Preset{},
           {"event 19 has=1 size=5 data=nonnull bytes=\"snap!\""},
           "w40 and snapshot selected", [&](int side) {
               fn[side](dupBytes("snap!"), 5);
               s.update[side]();
           });
    // Data null: hasData=0 dan size di-nol-kan (quirk).
    script(c, s, Preset{},
           {"event 19 has=0 size=0 data=null bytes=-"},
           "w40 and snapshot selected null", [&](int side) {
               fn[side](nullptr, 99);
               s.update[side]();
           });
    script(c, s, Preset{},
           {"event 19 has=1 size=0 data=nonnull bytes=\"\""},
           "w40 and snapshot selected size nol", [&](int side) {
               fn[side](dupBytes(""), 0);
               s.update[side]();
           });
    script(c, s, Preset{},
           {"event 19 has=1 size=-2 data=nonnull bytes=BADSIZE"},
           "w40 and snapshot selected size negatif",
           [&](int side) {
               fn[side](dupBytes("ab"), -2);
               s.update[side]();
           });
    script(c, s, Preset{},
           {"event 19 has=1 size=3 data=nonnull bytes=\"new\""},
           "w40 and snapshot selected timpa pending",
           [&](int side) {
               fn[side](dupBytes("old-data"), 8);
               fn[side](dupBytes("new"), 3);
               s.update[side]();
           });
}

DT_TEST(wave40, w40_and_snapshot_count,
        "_Z25AND_OnSnapshotCountLoadedi") {
    using namespace wave40;
    Sides s;
    if (!setup(c, s)) return;
    using Fn = void (*)(int);
    Fn fn[2];
    PAIR("_Z25AND_OnSnapshotCountLoadedi", fn[0], fn[1]);

    script(c, s, Preset{}, {"event 17 param=0"},
           "w40 and count nol", [&](int side) {
               fn[side](0);
               s.update[side]();
           });
    script(c, s, Preset{}, {"event 17 param=42"},
           "w40 and count 42", [&](int side) {
               fn[side](42);
               s.update[side]();
           });
    for (int count : {-1, INT_MIN}) {
        script(c, s, Preset{}, {}, "w40 and count negatif",
               [&](int side) {
                   fn[side](count);
                   s.update[side]();
               });
    }
    script(c, s, Preset{}, {"event 17 param=9"},
           "w40 and count timpa", [&](int side) {
               fn[side](5);
               fn[side](9);
               s.update[side]();
           });
}

DT_TEST(wave40, w40_notify_signin_change,
        "_Z33WarGameService_notifySignInChangeP7_JNIEnvP8_jobjecth") {
    using namespace wave40;
    Sides s;
    if (!setup(c, s)) return;
    using Fn = void (*)(void*, void*, u8);
    Fn fn[2];
    PAIR("_Z33WarGameService_notifySignInChangeP7_JNIEnvP8_jobjecth",
         fn[0], fn[1]);

    // Nilai 1 -> signedIn true -> param dispatch 0; nilai
    // lain (0/2/255) -> false -> param 1 (quirk ==1).
    script(c, s, Preset{}, {"event 12 param=0"},
           "w40 notify signin 1", [&](int side) {
               fn[side](fakeEnv(), nullptr, 1);
               s.update[side]();
           });
    for (int v : {0, 2, 255}) {
        script(c, s, Preset{}, {"event 12 param=1"},
               "w40 notify signin bukan 1", [&](int side) {
                   fn[side](fakeEnv(), nullptr, static_cast<u8>(v));
                   s.update[side]();
               });
    }
    // Env dan thiz diabaikan badan: nullptr aman, tanpa
    // panggilan JNI di log.
    {
        Outcome o = runSide(s, 0, Preset{}, [&](int side) {
            fn[side](nullptr, nullptr, 1);
            s.update[side]();
        });
        Outcome r = runSide(s, 1, Preset{}, [&](int side) {
            fn[side](nullptr, nullptr, 1);
            s.update[side]();
        });
        compareModel(c, o, r, {"event 12 param=0"},
                     "w40 notify signin env null");
        c.check(o.log.size() == 1,
                "w40 notify signin tanpa panggilan JNI");
    }
}

DT_TEST(wave40, w40_notify_signin_failed,
        "_Z33WarGameService_notifySignInFailedP7_JNIEnvP8_jobject") {
    using namespace wave40;
    Sides s;
    if (!setup(c, s)) return;
    using Fn = void (*)(void*, void*);
    Fn fn[2];
    PAIR("_Z33WarGameService_notifySignInFailedP7_JNIEnvP8_jobject",
         fn[0], fn[1]);

    script(c, s, Preset{}, {"event 13 param=null"},
           "w40 notify signin failed", [&](int side) {
               fn[side](fakeEnv(), nullptr);
               s.update[side]();
           });
    // Sesudah sign-in true pending: s_isSignedIn ditimpa
    // false, drain memberi 12 param 1 lalu 13.
    script(c, s, Preset{},
           {"event 12 param=1", "event 13 param=null"},
           "w40 notify signin failed timpa true", [&](int side) {
               s.onSignIn[side](true);
               fn[side](nullptr, nullptr);
               s.update[side]();
           });
}

DT_TEST(wave40, w40_notify_state_loaded,
        "_Z32WarGameService_notifyStateLoadedP7_JNIEnvP8_jobjectiiP11_jbyteArray") {
    using namespace wave40;
    Sides s;
    if (!setup(c, s)) return;
    using Fn = void (*)(void*, void*, int, int, void*);
    Fn fn[2];
    PAIR("_Z32WarGameService_notifyStateLoadedP7_JNIEnvP8_jobjectiiP11_jbyteArray",
         fn[0], fn[1]);

    {
        Outcome o = runSide(s, 0, Preset{}, [&](int side) {
            fn[side](fakeEnv(), nullptr, 0, 12345,
                     makeByteArray("hello"));
            s.update[side]();
        });
        Outcome r = runSide(s, 1, Preset{}, [&](int side) {
            fn[side](fakeEnv(), nullptr, 0, 12345,
                     makeByteArray("hello"));
            s.update[side]();
        });
        compareModel(
            c, o, r,
            {"event 15 has=0 size=5 data=nonnull bytes=\"hello\""},
            "w40 notify state ok");
        c.check(countContaining(o, "GetArrayLength") == 1 &&
                    countContaining(o, "GetByteArrayRegion") == 1 &&
                    countContaining(o, "ExceptionCheck -> 0") == 1,
                "w40 notify state marshaling model");
    }
    // Status != 0: copy tetap jalan, tanpa simpan/event;
    // int kedua diabaikan.
    {
        Outcome o = runSide(s, 0, Preset{}, [&](int side) {
            fn[side](fakeEnv(), nullptr, 3, -7,
                     makeByteArray("drop"));
            s.update[side]();
        });
        Outcome r = runSide(s, 1, Preset{}, [&](int side) {
            fn[side](fakeEnv(), nullptr, 3, -7,
                     makeByteArray("drop"));
            s.update[side]();
        });
        compareModel(c, o, r, {}, "w40 notify state status gagal");
        c.check(countContaining(o, "GetByteArrayRegion") == 1,
                "w40 notify state copy tetap jalan");
    }
    // Array nullptr: tanpa GetArrayLength, event data null.
    {
        Outcome o = runSide(s, 0, Preset{}, [&](int side) {
            fn[side](fakeEnv(), nullptr, 0, 0, nullptr);
            s.update[side]();
        });
        Outcome r = runSide(s, 1, Preset{}, [&](int side) {
            fn[side](fakeEnv(), nullptr, 0, 0, nullptr);
            s.update[side]();
        });
        compareModel(c, o, r,
                     {"event 15 has=0 size=0 data=null bytes=-"},
                     "w40 notify state array null");
        c.check(countContaining(o, "GetArrayLength") == 0,
                "w40 notify state null tanpa GetArrayLength");
    }
    script(c, s, Preset{},
           {"event 15 has=0 size=0 data=nonnull bytes=\"\""},
           "w40 notify state array kosong", [&](int side) {
               fn[side](fakeEnv(), nullptr, 0, 0, makeByteArray(""));
               s.update[side]();
           });
    // Exception preset: logPrint baris 539 +
    // ExceptionDescribe, event tetap ter-dispatch.
    {
        Preset p;
        p.exception = true;
        Outcome o = runSide(s, 0, p, [&](int side) {
            fn[side](fakeEnv(), nullptr, 0, 0, makeByteArray("ex"));
            s.update[side]();
        });
        Outcome r = runSide(s, 1, p, [&](int side) {
            fn[side](fakeEnv(), nullptr, 0, 0, makeByteArray("ex"));
            s.update[side]();
        });
        compareModel(
            c, o, r,
            {"event 15 has=0 size=2 data=nonnull bytes=\"ex\""},
            "w40 notify state exception");
        c.check(countContaining(o, "line=539") == 1 &&
                    countContaining(o, "ExceptionDescribe") == 1,
                "w40 notify state exception model");
    }
}

DT_TEST(wave40, w40_notify_snapshot_loading,
        "_Z36WarGameService_notifySnapshotLoadingP7_JNIEnvP8_jobject") {
    using namespace wave40;
    Sides s;
    if (!setup(c, s)) return;
    using Fn = void (*)(void*, void*);
    Fn fn[2];
    PAIR("_Z36WarGameService_notifySnapshotLoadingP7_JNIEnvP8_jobject",
         fn[0], fn[1]);

    script(c, s, Preset{}, {"event 18 param=null"},
           "w40 notify snapshot loading", [&](int side) {
               fn[side](nullptr, nullptr);
               s.update[side]();
           });
    script(c, s, Preset{}, {"event 18 param=null"},
           "w40 notify snapshot loading dua kali", [&](int side) {
               fn[side](fakeEnv(), nullptr);
               fn[side](fakeEnv(), nullptr);
               s.update[side]();
               s.update[side]();
           });
}

DT_TEST(wave40, w40_notify_snapshot_selected,
        "_Z37WarGameService_notifySnapshotSelectedP7_JNIEnvP8_jobjectP11_jbyteArray") {
    using namespace wave40;
    Sides s;
    if (!setup(c, s)) return;
    using Fn = void (*)(void*, void*, void*);
    Fn fn[2];
    PAIR("_Z37WarGameService_notifySnapshotSelectedP7_JNIEnvP8_jobjectP11_jbyteArray",
         fn[0], fn[1]);

    script(c, s, Preset{},
           {"event 19 has=1 size=3 data=nonnull bytes=\"img\""},
           "w40 notify snapshot selected", [&](int side) {
               fn[side](fakeEnv(), nullptr, makeByteArray("img"));
               s.update[side]();
           });
    script(c, s, Preset{},
           {"event 19 has=0 size=0 data=null bytes=-"},
           "w40 notify snapshot selected null", [&](int side) {
               fn[side](fakeEnv(), nullptr, nullptr);
               s.update[side]();
           });
    script(c, s, Preset{},
           {"event 19 has=1 size=0 data=nonnull bytes=\"\""},
           "w40 notify snapshot selected kosong", [&](int side) {
               fn[side](fakeEnv(), nullptr, makeByteArray(""));
               s.update[side]();
           });
    {
        Preset p;
        p.exception = true;
        Outcome o = runSide(s, 0, p, [&](int side) {
            fn[side](fakeEnv(), nullptr, makeByteArray("s"));
            s.update[side]();
        });
        Outcome r = runSide(s, 1, p, [&](int side) {
            fn[side](fakeEnv(), nullptr, makeByteArray("s"));
            s.update[side]();
        });
        compareModel(
            c, o, r,
            {"event 19 has=1 size=1 data=nonnull bytes=\"s\""},
            "w40 notify snapshot selected exception");
        c.check(countContaining(o, "line=656") == 1 &&
                    countContaining(o, "ExceptionDescribe") == 1,
                "w40 notify snapshot selected exception model");
    }
}

DT_TEST(wave40, w40_notify_snapshot_count,
        "_Z40WarGameService_notifySnapshotCountLoadedP7_JNIEnvP8_jobjecti") {
    using namespace wave40;
    Sides s;
    if (!setup(c, s)) return;
    using Fn = void (*)(void*, void*, int);
    Fn fn[2];
    PAIR("_Z40WarGameService_notifySnapshotCountLoadedP7_JNIEnvP8_jobjecti",
         fn[0], fn[1]);

    {
        Outcome o = runSide(s, 0, Preset{}, [&](int side) {
            fn[side](fakeEnv(), nullptr, 3);
            s.update[side]();
        });
        Outcome r = runSide(s, 1, Preset{}, [&](int side) {
            fn[side](fakeEnv(), nullptr, 3);
            s.update[side]();
        });
        compareModel(c, o, r, {"event 17 param=3"},
                     "w40 notify count 3");
        c.check(countContaining(o, "ExceptionCheck -> 0") == 1,
                "w40 notify count exception-check model");
    }
    script(c, s, Preset{}, {}, "w40 notify count negatif",
           [&](int side) {
               fn[side](fakeEnv(), nullptr, -2);
               s.update[side]();
           });
    script(c, s, Preset{}, {"event 17 param=8"},
           "w40 notify count timpa", [&](int side) {
               fn[side](fakeEnv(), nullptr, 4);
               fn[side](fakeEnv(), nullptr, 8);
               s.update[side]();
           });
    {
        Preset p;
        p.exception = true;
        Outcome o = runSide(s, 0, p, [&](int side) {
            fn[side](fakeEnv(), nullptr, 1);
            s.update[side]();
        });
        Outcome r = runSide(s, 1, p, [&](int side) {
            fn[side](fakeEnv(), nullptr, 1);
            s.update[side]();
        });
        compareModel(c, o, r, {"event 17 param=1"},
                     "w40 notify count exception");
        c.check(countContaining(o, "line=665") == 1 &&
                    countContaining(o, "ExceptionDescribe") == 1,
                "w40 notify count exception model");
    }
}
