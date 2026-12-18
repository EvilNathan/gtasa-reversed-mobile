// Differential A/B BATCH5 kecil: sisa Audio +
// Collision + Platform/Input + Game/Other dari
// daftar tugas (24 simbol), HEAD e5fcd87,
// verified 12.636/18.265, ADB offline saat file
// ditulis. File ini mengklaim 16 simbol, 16 case,
// semua `reversed`, tepat 1 baris ledger tiap
// simbol, dipanggil literal (mangled+alamat
// ledger di body case); alamat orig dicek
// base+alamat persis, oracle log sink/trap +
// return + hash state ternormalisasi persis
// orig vs rev, model-check hadir/absen per
// skrip. Setup gagal eksplisit bila fn
// orig/rev hilang, fn orig bukan base+alamat
// ledger, slot GOT sink wajib hilang di salah
// satu DSO, opcode trap bukan brk #1, atau
// bentuk vtable beda dari model di bawah.
//
// Bukti disasm libGTASA.so ab39a4ce (SHA-256
// terverifikasi sha256sum di samptest
// baca-saja; alamat+ukuran sama ledger) +
// kompilasi TU pendefinisi rev NDK android26
// -O2 saat file ini ditulis. Target terkunci
// docs/TARGET.md 12527bfd berbeda: kesetaraan
// di target terkunci BELUM TERBUKTI.
//
// Klaim trap D0 (7): badan orig satu instruksi
// `brk #1` (4B) dan badan rev sama persis
// (4B brk #1, TU pendefinisi dikompilasi
// ulang: HID/HIDJoystick/HIDKeyboard/
// WidgetList/AEAudioChannel/AEStreamingDecoder/
// BugstarInterface). Kelas-kelasnya sudah
// abstrak di header kanonis (pure virtual
// nyata), jadi TIDAK perlu fix header ala
// batch4_small: CHID 0x347378 (pure slot 0-6,
// D2/D0 slot 19/20, vtable 0x825030),
// CHIDJoystick 0x347F04 (pure FindUVs slot 21,
// D2/D0 19/20, vt 0x8250E8), CHIDKeyboard
// 0x351618 (pure slot 21, D2/D0 19/20, vt
// 0x825870), CWidgetList 0x37AB80 (GetName
// pure slot 2, D2/D0 0/1, vt 0x828C78),
// CAEAudioChannel 0x46BDF4 (pure slot 2-8,
// D2/D0 0/1, vt 0x82F520; ditolak batch4
// audioweap sebagai "D0 4B" sebelum preseden
// trap batch4_small -- sudut baru: badan rev
// terbukti brk #1 sama persis + bentuk vtable
// dicek per sisi), CAEStreamingDecoder
// 0x486A50 (pure slot 0-5+8, D2/D0 6/7, vt
// 0x82F7D0; sudut baru sama), CBugstarInterface
// 0x49DB94 (ReadConfigData pure slot 4, D2/D0
// 0/1, vt 0x82F908). Skrip memanggil badan
// penuh (satu instruksi) fabrikasi pola A/B +
// nullptr di bawah handler SIGTRAP; si_addr
// wajib == alamat fn sisi itu, fabrikasi wajib
// utuh sesudah trap, opcode kedua sisi wajib
// 0xD4200020, slot D0 vtable wajib == fn klaim
// sisi itu, slot D2 dan slot pure wajib beda
// dari keduanya. Tidak ada sink/global/GOT
// yang dibaca badan trap (satu instruksi,
// TERAMATI); hitungan sink di state wajib 0.
//
// Klaim tail/GOT-recorder (9): badan penuh
// adalah tail-branch ke satu callee PLT
// (TERAMATI disasm + relokasi JUMP_SLOT);
// callee diganti perekam GOT di kedua DSO
// (nama polos + rev_), argumen/return
// ternormalisasi tag, isi seberang sink TIDAK
// diklaim. CNetworkPC D0 0x539310 (4B tail
// _ZdlPv; D2 orig 0x53930C verified kosong;
// rev D0 memanggil D2 kosongnya lalu tail
// _ZdlPv -- efek teramati sama: delete(this)
// sekali, objek utuh; perekam delete no-op,
// fabrikasi tidak dibebaskan), RsTimer
// 0x5D4830 (tail _Z7psTimerv, return preset
// perekam -- callee nyata tidak dijalankan
// agar deterministik), RsWindowSetText
// 0x5D4834 (tail _Z25OS_SystemSetEmulatorTitle
// PKc, callee verified tapi tetap direkam),
// RsCameraShowRaster 0x5D48F4 (tail
// _Z18psCameraShowRasterP8RwCamera),
// RsCameraBeginUpdate 0x5D48F8 (tail
// _Z19psCameraBeginUpdateP8RwCamera),
// RsPathnameDestroy 0x5D4BDC (tail
// _Z17psPathnameDestroyPc, callee verified
// direkam), RsPathnameCreate 0x5D4BE0 (tail
// _Z16psPathnameCreatePKc, callee verified
// direkam, return tag buffer preset),
// __on_dlclose 0x231AA0 (12B: x0=&__dso_handle
// orig 0x852000, tail __cxa_finalize), atexit
// 0x239F80 (24B: __cxa_atexit(wrapper orig
// 0x239F68, fn, &__dso_handle), return preset
// perekam; wrapper tidak dijalankan).
// Tag DSO/wrapper: sisi orig dicek alamat
// persis; sisi rev __dso_handle hidden tidak
// bisa dlsym dan wrapper dicoba
// rev___atexit_handler_wrapper -- pointer
// tak dikenal non-null di posisi itu ditag
// DSO/WRAPPER (argumen lain yang dikenal tetap
// tertangkap tag-nya sendiri). Alamat persis
// __dso_handle rev BELUM TERBUKTI.
//
// Yang TIDAK diklaim dari daftar 24 (8):
// ditolak wave171 tetap ditolak tanpa sudut
// baru terbukti disasm -- CCollision::
// SortOutCollisionAfterLoad 0x39C3DC,
// ClumpCollisionStreamRead 0x3A3C98,
// CCollisionPlugin::SetModelInfo 0x3A3DB4,
// CTempColModels::Shutdown 0x3A67A4.
// Ditolak batch4 audioweap (gate/tail) tetap
// ditolak -- CAEAudioHardware::LoadSoundBank
// 0x46D234, LoadSound 0x46D368 (gate byte+1 +
// tail bank loader), PlayTrack 0x46D38C
// (store byte+0xD94 + tail; bukti tambahan:
// orig meng-AND w5/w6 #1 sebelum tail, rev
// hasil kompilasi ulang tidak -- divergensi
// bool>1, tidak diperbaiki di gelombang ini),
// StartTrackPlayback 0x46D3A4 (dispatch
// virtual slot 0x30 pada [this+0xB98]).
//
// Perekam GOT: slot sink di kedua DSO dipatch
// (nama polos + rev_), wajib >=1 slot per
// sisi, dipulihkan utuh sesudah case. Fabrikasi
// objek/string pola per sisi, tag pointer
// ternormalisasi, hash state ternormalisasi.
// Tiap klaim: skrip dasar (argumen utama +
// null/kosong + varian kedua dengan preset
// berubah), mutasi (sink mengubah fabrikasi+
// preset sekali di tengah panggilan; trap:
// fabrikasi diubah eksplisit antar panggilan),
// reentransi (sink memanggil klaim yang sama
// bersarang sekali; trap: flag/depth harness
// bersarang, badan trap tidak punya callback).
// Flag reentransi g_inClaim disimpan/dipulihkan
// (pelajaran wave167-171).
//
// Unchecked: isi seberang sink, alamat persis
// __dso_handle rev, reentransi lintas klaim,
// alias fabrikasi, dynamic-init libdtrev
// dineuter infra (fabrikasi di-seed per
// skrip), kesetaraan di target terkunci
// 12527bfd.
//
// BELUM TERBUKTI: file ini belum dijalankan di
// perangkat (ADB offline); verified tidak naik
// karena file ini ditulis. Integrator: regen
// cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py; case yang
// lulus menaikkan tepat simbol daftarnya.

#define _GNU_SOURCE 1
#include "../framework.h"

#include <csetjmp>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <vector>

namespace batch5_small {

constexpr size_t kObjSize = 0x400;
constexpr size_t kStrSize = 0x100;

enum Kind { kTrap, kTimer, kStrVoid, kPtrInt, kPtrVoid,
            kStrPtr, kDlclose, kAtexit };
enum ArgKind { kArgNone, kArgObj, kArgStr, kArgFn };

struct ClaimInfo {
    uint32_t addr;
    Kind kind;
    ArgKind arg;
    const char* sink;     // nama GOT callee (non-trap)
    const char* vtable;   // trap saja
    uint32_t vtableAddr;  // trap saja
    int d0Slot;           // trap saja
    int pureSlot;         // trap saja
};

const ClaimInfo kClaims[] = {
    {0x231AA0, kDlclose, kArgNone, "__cxa_finalize",
     nullptr, 0, -1, -1},
    {0x239F80, kAtexit, kArgFn, "__cxa_atexit",
     nullptr, 0, -1, -1},
    {0x347378, kTrap, kArgObj, nullptr,
     "_ZTV4CHID", 0x825030, 20, 0},
    {0x347F04, kTrap, kArgObj, nullptr,
     "_ZTV12CHIDJoystick", 0x8250E8, 20, 21},
    {0x351618, kTrap, kArgObj, nullptr,
     "_ZTV12CHIDKeyboard", 0x825870, 20, 21},
    {0x37AB80, kTrap, kArgObj, nullptr,
     "_ZTV11CWidgetList", 0x828C78, 1, 2},
    {0x46BDF4, kTrap, kArgObj, nullptr,
     "_ZTV15CAEAudioChannel", 0x82F520, 1, 2},
    {0x486A50, kTrap, kArgObj, nullptr,
     "_ZTV19CAEStreamingDecoder", 0x82F7D0, 7, 0},
    {0x49DB94, kTrap, kArgObj, nullptr,
     "_ZTV17CBugstarInterface", 0x82F908, 1, 4},
    {0x539310, kPtrVoid, kArgObj, "_ZdlPv",
     nullptr, 0, -1, -1},
    {0x5D4830, kTimer, kArgNone, "_Z7psTimerv",
     nullptr, 0, -1, -1},
    {0x5D4834, kStrVoid, kArgStr,
     "_Z25OS_SystemSetEmulatorTitlePKc",
     nullptr, 0, -1, -1},
    {0x5D48F4, kPtrInt, kArgObj,
     "_Z18psCameraShowRasterP8RwCamera",
     nullptr, 0, -1, -1},
    {0x5D48F8, kPtrInt, kArgObj,
     "_Z19psCameraBeginUpdateP8RwCamera",
     nullptr, 0, -1, -1},
    {0x5D4BDC, kPtrVoid, kArgStr, "_Z17psPathnameDestroyPc",
     nullptr, 0, -1, -1},
    {0x5D4BE0, kStrPtr, kArgStr, "_Z16psPathnameCreatePKc",
     nullptr, 0, -1, -1},
};

std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }

alignas(8) static unsigned char g_obj[2][kObjSize];
alignas(8) static char g_str[2][kStrSize];
alignas(8) static char g_retStr[2][kStrSize];
int g_side = 0;
const ClaimInfo* g_claim = nullptr;
const char* g_mangled = nullptr;
void* g_claimFn[2] = {};
uintptr_t g_base[2] = {};
bool g_inClaim = false;
int g_depth = 0;
int g_sinkTotal = 0;
long long g_presetInt = 0;
bool g_mutateOnce = false;
bool g_reenterOnce = false;
void* g_argPtr = nullptr;
const char* g_argLabel = "";
void* g_wrapperRev = nullptr;

void dummyFnA() {}
void dummyFnB() {}

void fillPattern(unsigned char* p, size_t n, int seed) {
    for (size_t j = 0; j < n; ++j)
        p[j] = (unsigned char)((j * 17 + seed * 41 + 9) & 0xFF);
}
std::string hashBytes(const unsigned char* p, size_t n) {
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; ++i) {
        h ^= p[i];
        h *= 1099511628211ull;
    }
    char buf[32];
    std::snprintf(buf, sizeof buf, "%016llx",
                  (unsigned long long)h);
    return buf;
}
std::string snap() {
    return "objHash=" + hashBytes(g_obj[g_side], kObjSize) +
           ",strHash=" +
           hashBytes((const unsigned char*)g_str[g_side],
                     kStrSize);
}
void dumpState() {
    out("state sinks=" + num(g_sinkTotal) + " " + snap());
}

std::string ptrTag(const void* p) {
    if (!p) return "null";
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    uintptr_t obj = reinterpret_cast<uintptr_t>(g_obj[g_side]);
    if (v >= obj && v < obj + kObjSize)
        return v == obj ? "obj"
                        : "obj+" + num((long long)(v - obj));
    uintptr_t str = reinterpret_cast<uintptr_t>(g_str[g_side]);
    if (v >= str && v < str + kStrSize)
        return std::string("str:\"") +
               (v == str ? g_str[g_side] : "?") + "\"";
    uintptr_t ret = reinterpret_cast<uintptr_t>(g_retStr[g_side]);
    if (v >= ret && v < ret + kStrSize) return "retstr";
    if (p == reinterpret_cast<const void*>(&dummyFnA))
        return "fnA";
    if (p == reinterpret_cast<const void*>(&dummyFnB))
        return "fnB";
    return "asing";
}
// Posisi __dso_handle: orig alamat persis, rev tak
// dikenal non-null (hidden, lihat header).
std::string dsoTag(const void* p) {
    if (!p) return "null";
    if (g_side == 0)
        return reinterpret_cast<uintptr_t>(p) ==
                       g_base[0] + 0x852000
                   ? "DSO"
                   : "asing";
    std::string t = ptrTag(p);
    return t == "asing" ? "DSO" : t;
}
// Posisi wrapper atexit: orig alamat persis, rev
// simbol rev_ bila ada, selain itu tak dikenal.
std::string wrapperTag(const void* p) {
    if (!p) return "null";
    if (g_side == 0)
        return reinterpret_cast<uintptr_t>(p) ==
                       g_base[0] + 0x239F68
                   ? "WRAPPER"
                   : ptrTag(p);
    if (g_wrapperRev && p == g_wrapperRev) return "WRAPPER";
    std::string t = ptrTag(p);
    return t == "asing" ? "WRAPPER" : t;
}

// ------------------------------------------------------------ trap
sigjmp_buf g_trapJmp;
volatile sig_atomic_t g_trapArmed = 0;
void* volatile g_trapAddr = nullptr;
void trapHandler(int, siginfo_t* info, void*) {
    if (g_trapArmed) {
        g_trapAddr = info ? info->si_addr : nullptr;
        g_trapArmed = 0;
        siglongjmp(g_trapJmp, 1);
    }
    std::signal(SIGTRAP, SIG_DFL);
    std::raise(SIGTRAP);
}
bool callTrap(void* fn, void* thisPtr) {
    struct sigaction sa {};
    sa.sa_sigaction = &trapHandler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_SIGINFO;
    struct sigaction old {};
    if (sigaction(SIGTRAP, &sa, &old) != 0) return false;
    g_trapAddr = nullptr;
    bool trapped = false;
    if (sigsetjmp(g_trapJmp, 1) == 0) {
        g_trapArmed = 1;
        using Fn = void (*)(void*);
        reinterpret_cast<Fn>(fn)(thisPtr);
        g_trapArmed = 0;
    } else {
        trapped = true;
    }
    sigaction(SIGTRAP, &old, nullptr);
    return trapped && g_trapAddr == fn;
}

// ------------------------------------------------------------ GOT
std::vector<void**> findGotSlots(void* fnPtr, const char* name) {
    std::vector<void**> slots;
    Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info) || !info.dli_fbase)
        return slots;
    uintptr_t base = reinterpret_cast<uintptr_t>(info.dli_fbase);
    const auto* eh = reinterpret_cast<const Elf64_Ehdr*>(base);
    if (std::memcmp(eh->e_ident, ELFMAG, SELFMAG) != 0)
        return slots;
    const Elf64_Dyn* dyn = nullptr;
    for (int i = 0; i < eh->e_phnum; ++i) {
        const auto* ph = reinterpret_cast<const Elf64_Phdr*>(
            base + eh->e_phoff + i * eh->e_phentsize);
        if (ph->p_type == PT_DYNAMIC)
            dyn = reinterpret_cast<const Elf64_Dyn*>(base +
                                                     ph->p_vaddr);
    }
    if (!dyn) return slots;
    uintptr_t ranges[2] = {0, 0};
    size_t sizes[2] = {0, 0};
    uintptr_t symtab = 0, strtab = 0;
    auto norm = [&](uintptr_t p) {
        return p >= base ? p : base + p;
    };
    for (const Elf64_Dyn* d = dyn; d->d_tag != DT_NULL; ++d) {
        if (d->d_tag == DT_JMPREL) ranges[0] = norm(d->d_un.d_ptr);
        if (d->d_tag == DT_PLTRELSZ) sizes[0] = d->d_un.d_val;
        if (d->d_tag == DT_RELA) ranges[1] = norm(d->d_un.d_ptr);
        if (d->d_tag == DT_RELASZ) sizes[1] = d->d_un.d_val;
        if (d->d_tag == DT_SYMTAB) symtab = norm(d->d_un.d_ptr);
        if (d->d_tag == DT_STRTAB) strtab = norm(d->d_un.d_ptr);
    }
    if (!symtab || !strtab) return slots;
    for (int r = 0; r < 2; ++r) {
        if (!ranges[r]) continue;
        for (size_t off = 0; off + sizeof(Elf64_Rela) <= sizes[r];
             off += sizeof(Elf64_Rela)) {
            const auto* rel =
                reinterpret_cast<const Elf64_Rela*>(ranges[r] + off);
            unsigned sym = ELF64_R_SYM(rel->r_info);
            if (!sym) continue;
            const auto* sy = reinterpret_cast<const Elf64_Sym*>(
                symtab + sym * sizeof(Elf64_Sym));
            const char* symName =
                reinterpret_cast<const char*>(strtab + sy->st_name);
            if (std::strcmp(symName, name) == 0)
                slots.push_back(
                    reinterpret_cast<void**>(norm(rel->r_offset)));
        }
    }
    return slots;
}
struct GotPatch {
    void** slot = nullptr;
    void* old = nullptr;
    bool ok = false;
    bool apply(void** s, void* value) {
        slot = s;
        long ps = sysconf(_SC_PAGESIZE);
        if (!slot || ps <= 0) return false;
        uintptr_t page =
            reinterpret_cast<uintptr_t>(slot) & ~(uintptr_t)(ps - 1);
        if (mprotect(reinterpret_cast<void*>(page),
                     (size_t)ps + sizeof(void*),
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
struct Sides {
    std::vector<GotPatch> patches;
    ~Sides() {
        for (auto& p : patches) p.restore();
    }
};

// ------------------------------------------------------------ sink
void invokeClaim(); // fwd: hook reentransi sink

void sinkHook() {
    if (g_mutateOnce) {
        g_mutateOnce = false;
        out("sink-mutasi");
        fillPattern(g_obj[g_side], kObjSize, 77);
        g_obj[g_side][0x20] ^= 0x3C;
        std::snprintf(g_str[g_side], kStrSize, "mutasi");
        g_presetInt += 1000;
    }
    if (g_reenterOnce) {
        g_reenterOnce = false;
        out("sink-reentransi depth=" + num(g_depth));
        invokeClaim();
        out("sink-reentransi-selesai inClaim=" +
            num(g_inClaim ? 1 : 0) + " depth=" + num(g_depth));
    }
}
void logSink(const std::string& args, const std::string& ret) {
    ++g_sinkTotal;
    out(std::string("sink[") + g_claim->sink + "](" + args +
        ")=" + ret + " depth=" + num(g_depth));
    sinkHook();
}
uint32_t recTimer() {
    logSink("", num(g_presetInt));
    return (uint32_t)g_presetInt;
}
void recStrVoid(const char* s) { logSink(ptrTag(s), "void"); }
int recPtrInt(void* p) {
    logSink(ptrTag(p), num(g_presetInt));
    return (int)g_presetInt;
}
void recPtrVoid(void* p) { logSink(ptrTag(p), "void"); }
char* recStrPtr(const char* s) {
    logSink(ptrTag(s), "retstr");
    return g_retStr[g_side];
}
void recDlclose(void* dso) { logSink(dsoTag(dso), "void"); }
int recAtexit(void* fn, void* arg, void* dso) {
    logSink(wrapperTag(fn) + "," + ptrTag(arg) + "," +
                dsoTag(dso),
            num(g_presetInt));
    return (int)g_presetInt;
}
void* sinkRecorder() {
    switch (g_claim->kind) {
    case kTimer: return (void*)&recTimer;
    case kStrVoid: return (void*)&recStrVoid;
    case kPtrInt: return (void*)&recPtrInt;
    case kPtrVoid: return (void*)&recPtrVoid;
    case kStrPtr: return (void*)&recStrPtr;
    case kDlclose: return (void*)&recDlclose;
    case kAtexit: return (void*)&recAtexit;
    case kTrap: return nullptr;
    }
    return nullptr;
}

// ------------------------------------------------------------ invoke
void invokeClaim() {
    bool saved = g_inClaim;
    g_inClaim = true;
    ++g_depth;
    void* fn = g_claimFn[g_side];
    std::string ret = "void";
    switch (g_claim->kind) {
    case kTrap: {
        std::string before = hashBytes(g_obj[g_side], kObjSize);
        bool ok = callTrap(fn, g_argPtr);
        std::string after = hashBytes(g_obj[g_side], kObjSize);
        ret = std::string("trap,si=") +
              (ok ? "CLAIMFN" : "salah") +
              ",objUtuh=" + (before == after ? "1" : "0");
        break;
    }
    case kTimer:
        ret = num((long long)reinterpret_cast<uint32_t (*)()>(
            fn)());
        break;
    case kStrVoid:
        reinterpret_cast<void (*)(const char*)>(fn)(
            (const char*)g_argPtr);
        break;
    case kPtrInt:
        ret = num(reinterpret_cast<int (*)(void*)>(fn)(g_argPtr));
        break;
    case kPtrVoid:
        reinterpret_cast<void (*)(void*)>(fn)(g_argPtr);
        break;
    case kStrPtr:
        ret = ptrTag(reinterpret_cast<char* (*)(const char*)>(
            fn)((const char*)g_argPtr));
        break;
    case kDlclose:
        reinterpret_cast<void (*)()>(fn)();
        break;
    case kAtexit:
        ret = num(reinterpret_cast<int (*)(void (*)())>(fn)(
            reinterpret_cast<void (*)()>(g_argPtr)));
        break;
    }
    out(std::string("klaim[") + g_mangled + "](" + g_argLabel +
        ")=" + ret + " depth=" + num(g_depth) + " " + snap());
    --g_depth;
    g_inClaim = saved;
}

void setArg(const char* label, void* p) {
    g_argLabel = label;
    g_argPtr = p;
}
// Argumen utama / null-kosong / varian kedua per klaim.
void argMain(int side) {
    switch (g_claim->arg) {
    case kArgNone: setArg("tanpa-arg", nullptr); break;
    case kArgObj: setArg("objA", g_obj[side]); break;
    case kArgStr:
        std::snprintf(g_str[side], kStrSize, "halo/dunia.txt");
        setArg("strA", g_str[side]);
        break;
    case kArgFn:
        setArg("fnA", reinterpret_cast<void*>(&dummyFnA));
        break;
    }
}
void argNull(int side) {
    switch (g_claim->arg) {
    case kArgNone: setArg("tanpa-arg", nullptr); break;
    case kArgObj: setArg("null", nullptr); break;
    case kArgStr:
        g_str[side][0] = '\0';
        setArg("strKosong", g_str[side]);
        break;
    case kArgFn: setArg("null", nullptr); break;
    }
}
void argSecond(int side) {
    switch (g_claim->arg) {
    case kArgNone: setArg("tanpa-arg", nullptr); break;
    case kArgObj:
        fillPattern(g_obj[side], kObjSize, 7);
        setArg("objB", g_obj[side]);
        break;
    case kArgStr:
        std::snprintf(g_str[side], kStrSize, "x/y.z");
        setArg("strB", g_str[side]);
        break;
    case kArgFn:
        setArg("fnB", reinterpret_cast<void*>(&dummyFnB));
        break;
    }
}

template <typename Fn>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const std::vector<std::string>& absent,
            const char* what, Fn&& fn) {
    std::vector<std::string> logs[2];
    for (int side = 0; side < 2; ++side) {
        g_side = side;
        g_out.clear();
        g_sinkTotal = 0;
        g_inClaim = false;
        g_depth = 0;
        g_mutateOnce = false;
        g_reenterOnce = false;
        g_presetInt = 0x1234;
        fillPattern(g_obj[side], kObjSize, 3);
        std::memset(g_str[side], 0, kStrSize);
        std::snprintf(g_retStr[side], kStrSize, "hasil");
        fn(side);
        logs[side] = g_out;
    }
    std::string tag = std::string(g_mangled) + " " + what;
    if (logs[0] != logs[1]) {
        size_t i = 0;
        while (i < logs[0].size() && i < logs[1].size() &&
               logs[0][i] == logs[1][i])
            ++i;
        std::string msg =
            tag + " log beda @" + num((long long)i) +
            " orig=" +
            (i < logs[0].size() ? logs[0][i] : "<habis>") +
            " rev=" +
            (i < logs[1].size() ? logs[1][i] : "<habis>");
        c.check(false, msg.c_str());
        return;
    }
    std::string joined;
    for (const std::string& line : logs[0]) joined += line + "\n";
    for (const std::string& w : want) {
        if (joined.find(w) == std::string::npos) {
            c.check(false,
                    (tag + " model hilang: " + w).c_str());
            return;
        }
    }
    for (const std::string& w : absent) {
        if (joined.find(w) != std::string::npos) {
            c.check(false,
                    (tag + " model absen dilanggar: " + w)
                        .c_str());
            return;
        }
    }
    c.check(true, tag.c_str());
}

bool setup(dt::Ctx& c, Sides& sides, const char* mangled,
           uint32_t addr) {
    g_claim = nullptr;
    g_mangled = mangled;
    for (const ClaimInfo& info : kClaims)
        if (info.addr == addr) g_claim = &info;
    if (!g_claim) {
        c.check(false, "batch5_small klaim tak dikenal");
        return false;
    }
    g_claimFn[0] = c.origFn(mangled);
    g_claimFn[1] = c.revFn(mangled);
    if (!g_claimFn[0] || !g_claimFn[1]) {
        c.check(false, "batch5_small fn orig/rev hilang");
        return false;
    }
    for (int side = 0; side < 2; ++side) {
        Dl_info info{};
        g_base[side] =
            dladdr(g_claimFn[side], &info)
                ? reinterpret_cast<uintptr_t>(info.dli_fbase)
                : 0;
    }
    bool ok = g_base[0] != 0 &&
              reinterpret_cast<uintptr_t>(g_claimFn[0]) ==
                  g_base[0] + g_claim->addr;
    c.check(ok, "batch5_small orig alamat ledger");
    if (!ok) return false;
    g_wrapperRev =
        c.revNamedFn("rev___atexit_handler_wrapper");
    if (g_claim->kind == kTrap) {
        for (int side = 0; side < 2; ++side) {
            uint32_t word;
            std::memcpy(&word, g_claimFn[side], 4);
            ok = word == 0xD4200020u;
            c.check(ok, (std::string(mangled) +
                         " opcode brk sisi " + num(side))
                            .c_str());
            if (!ok) return false;
        }
        void* vt[2] = {
            reinterpret_cast<void*>(g_base[0] +
                                    g_claim->vtableAddr),
            c.revNamedFn((std::string("rev_") + g_claim->vtable)
                             .c_str())};
        if (!vt[1]) {
            c.check(false, "batch5_small vtable rev hilang");
            return false;
        }
        for (int side = 0; side < 2; ++side) {
            void** slots = reinterpret_cast<void**>(
                static_cast<unsigned char*>(vt[side]) + 0x10);
            bool shape =
                slots[g_claim->d0Slot] == g_claimFn[side] &&
                slots[g_claim->d0Slot - 1] != g_claimFn[side] &&
                slots[g_claim->pureSlot] != g_claimFn[side] &&
                slots[g_claim->pureSlot] !=
                    slots[g_claim->d0Slot - 1];
            c.check(shape, (std::string(mangled) +
                            " vtable D0/D2/pure sisi " +
                            num(side))
                               .c_str());
            if (!shape) return false;
        }
        return true;
    }
    // GOT sink kedua DSO: nama polos + rev_.
    int found[2] = {0, 0};
    std::string plain = g_claim->sink;
    std::string rev = std::string("rev_") + plain;
    for (const std::string& name : {plain, rev}) {
        for (int side = 0; side < 2; ++side) {
            for (void** slot :
                 findGotSlots(g_claimFn[side], name.c_str())) {
                ++found[side];
                bool dup = false;
                for (auto& p : sides.patches)
                    if (p.slot == slot) dup = true;
                if (dup) continue;
                sides.patches.emplace_back();
                if (!sides.patches.back().apply(slot,
                                                sinkRecorder()))
                    ok = false;
            }
        }
    }
    ok = ok && found[0] >= 1 && found[1] >= 1;
    c.check(ok, (std::string(mangled) + " GOT sink kedua DSO")
                    .c_str());
    return ok;
}

void runClaim(dt::Ctx& c, const char* mangled, uint32_t addr) {
    Sides sides;
    if (!setup(c, sides, mangled, addr)) return;
    bool trap = g_claim->kind == kTrap;
    std::vector<std::string> wantDasar;
    if (trap)
        wantDasar = {"(objA)=trap,si=CLAIMFN,objUtuh=1",
                     "(null)=trap,si=CLAIMFN,objUtuh=1",
                     "(objB)=trap,si=CLAIMFN,objUtuh=1",
                     "state sinks=0"};
    else {
        wantDasar = {std::string("sink[") + g_claim->sink + "]",
                     "state sinks=3"};
        if (g_claim->kind == kDlclose)
            wantDasar.push_back("sink[__cxa_finalize](DSO)");
        if (g_claim->kind == kAtexit)
            wantDasar.push_back(
                "sink[__cxa_atexit](WRAPPER,fnA,DSO)");
    }
    script(c, wantDasar, {"asing", "si=salah"}, "dasar",
           [&](int side) {
               argMain(side);
               invokeClaim();
               argNull(side);
               invokeClaim();
               g_presetInt = 0x5678;
               argSecond(side);
               invokeClaim();
               dumpState();
           });
    if (trap) {
        script(c,
               {"mutasi(mode=1)", "objUtuh=1", "state sinks=0"},
               {"asing", "si=salah"}, "mutasi fabrikasi",
               [&](int side) {
                   argMain(side);
                   invokeClaim();
                   out("mutasi(mode=1)");
                   fillPattern(g_obj[side], kObjSize, 123);
                   g_obj[side][0x18] ^= 0x5A;
                   argSecond(side);
                   invokeClaim();
                   invokeClaim();
                   dumpState();
               });
        script(c,
               {"reentransi-luar", "depth=2",
                "reentransi-selesai", "objUtuh=1",
                "state sinks=0"},
               {"asing", "si=salah"}, "reentransi",
               [&](int side) {
                   bool saved = g_inClaim;
                   g_inClaim = true;
                   ++g_depth;
                   out("reentransi-luar depth=" + num(g_depth));
                   argMain(side);
                   invokeClaim();
                   out("reentransi-selesai inClaim=" +
                       num(g_inClaim ? 1 : 0) +
                       " depth=" + num(g_depth));
                   --g_depth;
                   g_inClaim = saved;
                   invokeClaim();
                   dumpState();
               });
        return;
    }
    script(c,
           {"sink-mutasi", "state sinks=2"},
           {"asing", "si=salah"}, "mutasi sink",
           [&](int side) {
               argMain(side);
               g_mutateOnce = true;
               invokeClaim();
               invokeClaim();
               dumpState();
           });
    script(c,
           {"sink-reentransi", "sink-reentransi-selesai",
            "state sinks=3"},
           {"asing", "si=salah"}, "reentransi sink",
           [&](int side) {
               argMain(side);
               g_reenterOnce = true;
               invokeClaim();
               invokeClaim();
               dumpState();
           });
}

} // namespace batch5_small

DT_TEST(batch5_small, b5_on_dlclose, "__on_dlclose") { batch5_small::runClaim(c, "__on_dlclose", 0x231AA0); }
DT_TEST(batch5_small, b5_atexit, "atexit") { batch5_small::runClaim(c, "atexit", 0x239F80); }
DT_TEST(batch5_small, b5_chid_d0, "_ZN4CHIDD0Ev") { batch5_small::runClaim(c, "_ZN4CHIDD0Ev", 0x347378); }
DT_TEST(batch5_small, b5_chid_joystick_d0, "_ZN12CHIDJoystickD0Ev") { batch5_small::runClaim(c, "_ZN12CHIDJoystickD0Ev", 0x347F04); }
DT_TEST(batch5_small, b5_chid_keyboard_d0, "_ZN12CHIDKeyboardD0Ev") { batch5_small::runClaim(c, "_ZN12CHIDKeyboardD0Ev", 0x351618); }
DT_TEST(batch5_small, b5_cwidget_list_d0, "_ZN11CWidgetListD0Ev") { batch5_small::runClaim(c, "_ZN11CWidgetListD0Ev", 0x37AB80); }
DT_TEST(batch5_small, b5_cae_audio_channel_d0, "_ZN15CAEAudioChannelD0Ev") { batch5_small::runClaim(c, "_ZN15CAEAudioChannelD0Ev", 0x46BDF4); }
DT_TEST(batch5_small, b5_cae_streaming_decoder_d0, "_ZN19CAEStreamingDecoderD0Ev") { batch5_small::runClaim(c, "_ZN19CAEStreamingDecoderD0Ev", 0x486A50); }
DT_TEST(batch5_small, b5_cbugstar_interface_d0, "_ZN17CBugstarInterfaceD0Ev") { batch5_small::runClaim(c, "_ZN17CBugstarInterfaceD0Ev", 0x49DB94); }
DT_TEST(batch5_small, b5_cnetwork_pc_d0, "_ZN10CNetworkPCD0Ev") { batch5_small::runClaim(c, "_ZN10CNetworkPCD0Ev", 0x539310); }
DT_TEST(batch5_small, b5_rs_timer, "_Z7RsTimerv") { batch5_small::runClaim(c, "_Z7RsTimerv", 0x5D4830); }
DT_TEST(batch5_small, b5_rs_window_set_text, "_Z15RsWindowSetTextPKc") { batch5_small::runClaim(c, "_Z15RsWindowSetTextPKc", 0x5D4834); }
DT_TEST(batch5_small, b5_rs_camera_show_raster, "_Z18RsCameraShowRasterP8RwCamera") { batch5_small::runClaim(c, "_Z18RsCameraShowRasterP8RwCamera", 0x5D48F4); }
DT_TEST(batch5_small, b5_rs_camera_begin_update, "_Z19RsCameraBeginUpdateP8RwCamera") { batch5_small::runClaim(c, "_Z19RsCameraBeginUpdateP8RwCamera", 0x5D48F8); }
DT_TEST(batch5_small, b5_rs_pathname_destroy, "_Z17RsPathnameDestroyPc") { batch5_small::runClaim(c, "_Z17RsPathnameDestroyPc", 0x5D4BDC); }
DT_TEST(batch5_small, b5_rs_pathname_create, "_Z16RsPathnameCreatePKc") { batch5_small::runClaim(c, "_Z16RsPathnameCreatePKc", 0x5D4BE0); }
