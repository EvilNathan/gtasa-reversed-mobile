// Differential A/B batch9: satu case untuk
// _Z25_rwOpenGLRasterRenderFastPvS_i @0x2423DC, satu-
// satunya sisa belum terklaim yang bisa di-adapter
// jujur menurut audit host
// device-test/proposals/hostaudit-unclaimed38.md §2.
// Klaim case ini HANYA simbol Fast itu; callee, setter,
// dan sink di bawah tidak diklaim ulang.
//
// Badan rev (source/game/Renderer/BaSpriteGl.cpp:290,
// TERAMATI): forwarding konstan
// OpenGLRasterRenderFunc(raster, rect, scaled=0,
// opaque=1); numIn diabaikan, cFormat tidak dibaca.
// Callee-nya direct-bl (orig _ZL22OpenGLRasterRender-
// Func... @0x241E10, sudah terklaim batch2
// renderware/brw2_sprite; rev salinan anon-namespace
// BaSpriteGl.cpp yang sama dengan yang dipakai wrapper
// Render/RenderScaled terklaim batch2), jadi tidak ada
// slot GOT di callee untuk direkam -- pola batch2
// kriteria (1): callee jalan ASLI di kedua sisi, sink
// PLT di hilir callee direkam GOT-recorder di kedua
// DSO, isi seberang sink tidak diklaim.
//
// Kedua konstanta dibedakan teramati di jalur quad
// (currType=2, rasterType=0), bukan hanya A/B sama:
// - scaled=0: rect 8x4 vs raster 4x2 (dan geometri
//   kedua rect 3x9 vs raster 6x5); model-check vertex
//   emu_glVertex2f persis dari dstWidth/Height =
//   raster->width/height. scaled=1 akan memberi vertex
//   x1/y1 lain dan gagal model.
// - opaque=1: cFormat 0x15/0x10 (low-nibble != 6, di
//   mana wrapper Render memberi opaque=0) dan 0x16;
//   dump kata antrean renderQueue wajib persis
//   [33,0,34,0] (rqEnableDepthWrite{0},
//   rqEnableBlend{0}) tanpa rqBlendFunc (35), dan
//   pola [33,0,34,1 / [...,35] dinyatakan absen.
//   numIn divariasi 0/negatif/besar: log + antrean +
//   return harus tetap model yang sama.
// Kelengkapan jalur callee lewat Fast yang sama:
// CPU-copy (currType=0, format cocok/mismatch, palet
// sukses/gagal lock), kombinasi cType no-op return 0
// tanpa sink (delta sink dihitung), reset-viewport
// (root curr beda dari curr), antrean mutex+
// Process/Flush, dan reentransi Fast di dalam sink
// emu_glBegin (mutasi sekali, pola batch2).
//
// Fixture disalin minimal dari brw2_sprite
// (test_batch2_renderware.cpp) karena helper-nya
// TU-local di namespace batch2rw dan tidak bisa
// dipakai ulang lintas TU: findGotSlots/GotPatch/
// Sides, SavedGlobals, setup verifikasi alamat klaim
// + callee setter + slot GOT global/sink, script
// A/B log+model, snap hash ternormalisasi fabrikasi/
// global, seedQueue, seed raster/rect, perekam sink
// generik + khusus. Yang dipersempit: hanya sink yang
// bisa dicapai Fast (quad/CPU-copy/reset-viewport);
// yang ditambah dari daftar sprite batch2:
// emu_glMatrixMode/emu_glLoadIdentity direkam juga
// (jalur quad memanggilnya; batch2 membiarkannya
// jalan asli). CurrRasterTarget rev punya dua
// storage (anon-namespace BaSpriteGl untuk Fast/
// setter, _ZL16CurrRasterTarget BaSpriteGlFree2):
// keduanya di-seed seperti batch2 -- glob via
// revNamedFn, storage anon lewat setter terklaim
// _rwOpenGLSetRasterContext jalan asli kedua sisi
// (return setter wajib 1, dinyatakan absen bila
// tidak); orig satu storage 0x8901B8. Global lain:
// RasterExtOffset 0x890108, renderQueue 0x89A238,
// di-seed in-place orig / rev_<nama> rev, disimpan
// dan dipulihkan utuh; slot GOT diverifikasi menunjuk
// storage/target ledger persis. Setup/resolusi gagal
// = check gagal eksplisit (fail-closed), case tidak
// jalan vakum. Fabrikasi sink dinyatakan: RasterLock
// mengembalikan buffer fabrikasi per peran (dst F8,
// src F9; preset -1 = gagal), LockPalette preset
// fabrikasi/null, NextPowerOf2 preset per argumen,
// memcpy semantik libc, callback virtual Select
// slot 6 vtable fabrikasi, sink lain catat + preset
// return. Kata antrean dibaca dari buffer fabrikasi
// (mainWorkPointer queue fabrikasi) sesudah panggilan.
//
// Unchecked: isi seberang sink (termasuk isi Select,
// Process/Flush, lock asli), alias global/fabrikasi
// selain yang diskrip, reentransi selain di
// emu_glBegin, storage anon CurrRasterTarget rev
// tidak dipulihkan (case jalan di child fork infra,
// setter menimpanya per seed), slot/global di DSO
// terkunci 12527bfd (setup gagal eksplisit bila
// hilang/beda alamat).
//
// BELUM TERBUKTI: file ini belum dijalankan di
// perangkat; verified TIDAK naik karena file ini
// ditulis. Integrator: regen cases.inc/ledger.inc
// lewat device-test/tools/gen_includes.py; case yang
// lulus di perangkat menaikkan tepat simbol Fast.

#define _GNU_SOURCE 1
#include "../framework.h"

#include <cmath>
#include <cstdint>
#include <csignal>
#include <csetjmp>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <functional>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace batch9fast {

extern bool g_inRecorder;
struct FlagGuard {
    bool sv;
    FlagGuard() : sv(g_inRecorder) { g_inRecorder = true; }
    ~FlagGuard() { g_inRecorder = sv; }
};
std::vector<std::string> g_out;
void out(const std::string& s) {
    bool sv_ = g_inRecorder;
    g_inRecorder = true;
    g_out.push_back(s);
    g_inRecorder = sv_;
}
std::string num(long long v) {
    bool sv_ = g_inRecorder;
    g_inRecorder = true;
    std::string r = std::to_string(v);
    g_inRecorder = sv_;
    return r;
}
std::string hex32(uint32_t v) {
    FlagGuard fg_;
    char buf[16];
    std::snprintf(buf, sizeof buf, "%08x", v);
    return buf;
}
uint32_t fbits(float f) {
    uint32_t u;
    std::memcpy(&u, &f, 4);
    return u;
}
std::string fhex(float f) { return hex32(fbits(f)); }

constexpr int kNumFab = 24;
constexpr size_t kFabSize = 0x800;
alignas(16) static unsigned char g_fab[2][kNumFab][kFabSize];
int g_side = 0;
void* g_claimFn[2] = {};
bool g_inClaim = false;
bool g_inRecorder = false;
std::function<void(int)> g_mutFn;
int g_mutSink = -1;
int g_mutAt = 1;
int g_mutMode = 0;
bool g_mutated = false;
uintptr_t g_base[3] = {}; // orig, rev, test DSO
uintptr_t g_extent[3] = {};
uintptr_t g_stackTop = 0;
// Batch64: rentang DSO lama 0xE00000 jauh lebih kecil
// dari libGTASA (~50MB) dan libdtrev (~111MB), jadi
// pointer fungsi/global/vtable DSO ditag "asing" dan
// kata pointer DSO di snap tidak ternormalisasi
// (snapdiff). Extent asli dari PT_LOAD di setup;
// pointer stack claim ditag STACK, bukan asing.
bool inDso(uintptr_t v) {
    for (int s = 0; s < 3; ++s) {
        uintptr_t ext = g_extent[s] ? g_extent[s] : 0xE00000;
        if (g_base[s] && v >= g_base[s] &&
            v < g_base[s] + ext)
            return true;
    }
    return false;
}
bool inStack(uintptr_t v) {
    return g_stackTop && v + 0x80000 >= g_stackTop &&
           v <= g_stackTop + 0x10000;
}

unsigned char* fab(int side, int i) { return g_fab[side][i]; }

struct GDesc {
    const char* name;
    uintptr_t addr;
    size_t size;
    const char* revName; // nullptr = shared orig
    bool staticLocal;
};
constexpr int kMaxGlob = 8;
const GDesc* g_gdesc = nullptr;
int g_nGlob = 0;
void* g_glob[2][kMaxGlob] = {};
unsigned char* glob(int side, int i) {
    return reinterpret_cast<unsigned char*>(g_glob[side][i]);
}
template <typename T> T& gAt(int side, int i, size_t off) {
    return *reinterpret_cast<T*>(glob(side, i) + off);
}
template <typename T> T& fAt(int side, int i, size_t off) {
    return *reinterpret_cast<T*>(fab(side, i) + off);
}
std::string ptrTag(const void* p) {
    FlagGuard fg_;
    if (!p) return "NULL";
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    if (v < 0x10000) return "int" + num((long long)v);
    const unsigned char* q =
        reinterpret_cast<const unsigned char*>(p);
    for (int i = 0; i < kNumFab; ++i) {
        const unsigned char* base = g_fab[g_side][i];
        if (q >= base && q < base + kFabSize)
            return "F" + num(i) + "+0x" +
                   num((long long)(q - base));
    }
    for (int i = 0; i < g_nGlob; ++i) {
        const unsigned char* base = glob(g_side, i);
        if (q >= base && q < base + g_gdesc[i].size)
            return "G" + num(i) + "+0x" +
                   num((long long)(q - base));
    }
    if (inStack(v)) return "STACK";
    if (inDso(v)) return "DSO";
    return "asing";
}
uint64_t hashNorm(const unsigned char* p, size_t n) {
    FlagGuard fg_;
    std::vector<unsigned char> buf(p, p + n);
    for (size_t off = 0; off + 8 <= n; off += 8) {
        uintptr_t w;
        std::memcpy(&w, buf.data() + off, 8);
        if (!w) continue;
        uint64_t code = 0;
        const unsigned char* q =
            reinterpret_cast<const unsigned char*>(w);
        for (int i = 0; i < kNumFab && !code; ++i) {
            const unsigned char* base = g_fab[g_side][i];
            if (q >= base && q < base + kFabSize)
                code = 0xFAB0000000000000ull |
                       (uint64_t)i << 20 | (uint64_t)(q - base);
        }
        for (int i = 0; i < g_nGlob && !code; ++i) {
            const unsigned char* base = glob(g_side, i);
            if (q >= base && q < base + g_gdesc[i].size)
                code = 0x610B000000000000ull |
                       (uint64_t)i << 24 | (uint64_t)(q - base);
        }
        if (!code && inStack(w))
            code = 0x57AC000000000000ull;
        if (!code && inDso(w))
            code = 0xD500000000000000ull;
        if (code) std::memcpy(buf.data() + off, &code, 8);
    }
    uint64_t h = 1469598103934665603ull;
    for (unsigned char b : buf) {
        h ^= b;
        h *= 1099511628211ull;
    }
    return h;
}
std::string hashTag(const unsigned char* p, size_t n) {
    FlagGuard fg_;
    char buf[24];
    std::snprintf(buf, sizeof buf, "%016llx",
                  (unsigned long long)hashNorm(p, n));
    return buf;
}
std::string snap() {
    FlagGuard fg_;
    std::string s = "g[";
    for (int i = 0; i < g_nGlob; ++i) {
        if (i) s += ",";
        s += hashTag(glob(g_side, i), g_gdesc[i].size);
    }
    s += "]f[";
    for (int i = 0; i < kNumFab; ++i) {
        if (i) s += ",";
        s += hashTag(g_fab[g_side][i], kFabSize);
    }
    return s + "]";
}

// ------------------------------------------------------------ sinks
enum Sink {
    kRasterLock, kRasterUnlock, kLockPalette,
    kUnlockPalette, kNextPow2, kMatrixMode, kLoadIdentity,
    kGlEnable, kGlDisable, kGlViewport, kGlBegin, kGlEnd,
    kGlColor4f, kGlTexCoord2f, kGlVertex2f, kMutexObtain,
    kMutexRelease, kQueueProcess, kQueueFlush, kMemcpy,
    kVirt, kNumSinks
};
const char* kSinkName[kNumSinks] = {
    "RwRasterLock", "RwRasterUnlock", "RwRasterLockPalette",
    "RwRasterUnlockPalette", "_rwOpenGLNextPowerOf2",
    "emu_glMatrixMode", "emu_glLoadIdentity", "emu_glEnable",
    "emu_glDisable", "emu_glViewport", "emu_glBegin",
    "emu_glEnd", "emu_glColor4f", "emu_glTexCoord2f",
    "emu_glVertex2f", "OS_MutexObtain", "OS_MutexRelease",
    "RenderQueueProcess", "RenderQueueFlush", "memcpy",
    "VirtCb"};
int g_count[kNumSinks] = {};
struct Preset {
    int retTag[kNumSinks][16];
    int retInt[kNumSinks][16];
    Preset() {
        for (int i = 0; i < kNumSinks; ++i)
            for (int j = 0; j < 16; ++j) {
                retTag[i][j] = 20;
                retInt[i][j] = 7;
            }
    }
};
Preset g_pre;
int callIdx(int sink) {
    int i = g_count[sink] - 1;
    return i < 0 ? 0 : (i > 15 ? 15 : i);
}
void* retPtr(int sink) {
    int t = g_pre.retTag[sink][callIdx(sink)];
    return t < 0 ? nullptr : (void*)fab(g_side, t);
}
int retInt(int sink) { return g_pre.retInt[sink][callIdx(sink)]; }
bool recActive() { return g_inClaim && !g_inRecorder; }

// Batch63 akar adapter: GOT libc sink yang dipatch juga dipakai
// kode adapter sendiri di libdtrev yang sama. Recorder lama
// memanggil std::strcpy/memcpy/... -> rekursi ke dirinya, dan
// jalur !recActive return tanpa semantik -> seed std::strcpy/
// memset dan normalisasi hash snap std::memcpy jadi no-op
// (log@0 snap beda, crash agregat). Semantik manual + guard
// di bawah wajib untuk semua recorder libc; jalur inactive
// tetap menjalankan semantik nyata tanpa log.
struct RecGuard {
    bool saved;
    RecGuard() : saved(g_inRecorder) { g_inRecorder = true; }
    ~RecGuard() { g_inRecorder = saved; }
};

// Batch64 akar GOT-libc lanjutan: sink allocator/format
// (malloc/free/operator new/delete/snprintf/sscanf/
// printf/rand/qsort/__cxa_guard) mem-patch GOT libdtrev
// yang sama dengan adapter. Recorder lama jalur inactive
// return nullptr/0/no-op, jadi alokasi std::string/vector
// adapter di setup/script/logSink (snap) dan snprintf
// hex32/hashTag/stage rusak -> crash agregat + firstFail
// kosong (brw3_buildrq). Fungsi libc asli ditangkap via
// dlsym sebelum patch (setup) dan dipakai jalur inactive;
// free/delete pointer heap asing (temporer adapter) juga
// real-free tanpa log, free fabrikasi/global tetap log.
struct RealLibc {
    void* (*mallocFn)(size_t) = nullptr;
    void (*freeFn)(void*) = nullptr;
    void* (*opNewFn)(size_t) = nullptr;
    void (*opDeleteFn)(void*) = nullptr;
    int (*vsnprintfFn)(char*, size_t, const char*,
                       va_list) = nullptr;
    int (*vsscanfFn)(const char*, const char*,
                     va_list) = nullptr;
    int (*vprintfFn)(const char*, va_list) = nullptr;
    int (*randFn)() = nullptr;
    void (*srandFn)(unsigned) = nullptr;
    void (*qsortFn)(void*, size_t, size_t,
                    int (*)(const void*, const void*)) =
        nullptr;
    int (*guardAcquireFn)(void*) = nullptr;
    void (*guardReleaseFn)(void*) = nullptr;
    bool ready = false;
};
RealLibc g_real;
void initRealLibc() {
    if (g_real.ready) return;
    g_real.ready = true;
    void* libc = dlopen("libc.so", RTLD_NOW | RTLD_NOLOAD);
    void* cxx =
        dlopen("libc++_shared.so", RTLD_NOW | RTLD_NOLOAD);
    auto sym = [](void* h, const char* n) -> void* {
        void* p = h ? dlsym(h, n) : nullptr;
        return p ? p : dlsym(RTLD_DEFAULT, n);
    };
    g_real.mallocFn =
        (void* (*)(size_t))sym(libc, "malloc");
    g_real.freeFn = (void (*)(void*))sym(libc, "free");
    g_real.opNewFn =
        (void* (*)(size_t))sym(cxx, "_Znwm");
    g_real.opDeleteFn =
        (void (*)(void*))sym(cxx, "_ZdlPv");
    g_real.vsnprintfFn =
        (int (*)(char*, size_t, const char*, va_list))sym(
            libc, "vsnprintf");
    g_real.vsscanfFn =
        (int (*)(const char*, const char*, va_list))sym(
            libc, "vsscanf");
    g_real.vprintfFn =
        (int (*)(const char*, va_list))sym(libc, "vprintf");
    g_real.randFn = (int (*)())sym(libc, "rand");
    g_real.srandFn =
        (void (*)(unsigned))sym(libc, "srand");
    g_real.qsortFn =
        (void (*)(void*, size_t, size_t,
                  int (*)(const void*, const void*)))sym(
            libc, "qsort");
    g_real.guardAcquireFn =
        (int (*)(void*))sym(cxx, "__cxa_guard_acquire");
    g_real.guardReleaseFn =
        (void (*)(void*))sym(cxx, "__cxa_guard_release");
}
void* realMalloc(size_t n) {
    initRealLibc();
    return g_real.mallocFn ? g_real.mallocFn(n) : nullptr;
}
void realFree(void* p) {
    if (!p) return;
    initRealLibc();
    if (g_real.freeFn) g_real.freeFn(p);
}
void* realOpNew(size_t n) {
    initRealLibc();
    return g_real.opNewFn ? g_real.opNewFn(n)
                          : realMalloc(n);
}
void realOpDelete(void* p) {
    if (!p) return;
    initRealLibc();
    if (g_real.opDeleteFn)
        g_real.opDeleteFn(p);
    else
        realFree(p);
}
bool isHeapPtr(const void* p) {
    return p && ptrTag(p) == "asing";
}
// Batch64 fault guard: crash agregat multi-simbol diubah
// jadi baris FAULT claim=<idx> di log (script wajib fail
// bila ada FAULT, jadi tidak ada verified dari fault);
// entry/script berikutnya tetap jalan untuk diag.
sigjmp_buf g_faultJmp[4];
volatile sig_atomic_t g_faultDepth = 0;
volatile sig_atomic_t g_faultArmed = 0;
volatile sig_atomic_t g_faultSig = 0;
void* volatile g_faultAddr = nullptr;
void faultHandler(int sig, siginfo_t* info, void*) {
    if (g_faultArmed && g_faultDepth > 0) {
        g_faultSig = sig;
        g_faultAddr = info ? info->si_addr : nullptr;
        g_faultArmed = 0;
        siglongjmp(g_faultJmp[g_faultDepth - 1], 1);
    }
    std::signal(sig, SIG_DFL);
    std::raise(sig);
}
size_t realStrlen(const char* s) {
    RecGuard guard;
    size_t n = 0;
    if (s) while (s[n]) ++n;
    return n;
}
char* realStrcpy(char* d, const char* s) {
    RecGuard guard;
    if (d && s) {
        size_t i = 0;
        while (s[i]) { d[i] = s[i]; ++i; }
        d[i] = 0;
    }
    return d;
}
char* realStrncat(char* d, const char* s, size_t n) {
    RecGuard guard;
    if (d && s) {
        size_t i = realStrlen(d), j = 0;
        while (j < n && s[j]) d[i++] = s[j++];
        d[i] = 0;
    }
    return d;
}
char* realStrcat(char* d, const char* s) {
    return realStrncat(d, s, ~(size_t)0);
}
int realStrcmp(const char* a, const char* b) {
    RecGuard guard;
    if (!a || !b) return 0;
    size_t i = 0;
    while (a[i] && a[i] == b[i]) ++i;
    return (int)(unsigned char)a[i] - (int)(unsigned char)b[i];
}
int realStrncmp(const char* a, const char* b, size_t n) {
    RecGuard guard;
    if (!a || !b) return 0;
    for (size_t i = 0; i < n; ++i) {
        if (a[i] != b[i] || !a[i])
            return (int)(unsigned char)a[i] -
                   (int)(unsigned char)b[i];
    }
    return 0;
}
char* realStrstr(const char* a, const char* b) {
    RecGuard guard;
    if (!a || !b) return nullptr;
    if (!b[0]) return const_cast<char*>(a);
    for (size_t i = 0; a[i]; ++i) {
        size_t j = 0;
        while (b[j] && a[i + j] == b[j]) ++j;
        if (!b[j]) return const_cast<char*>(a + i);
    }
    return nullptr;
}
char* realStrchr(const char* s, int ch) {
    RecGuard guard;
    if (!s) return nullptr;
    for (size_t i = 0;; ++i) {
        if (s[i] == (char)ch) return const_cast<char*>(s + i);
        if (!s[i]) return nullptr;
    }
}
void* realMemcpy(void* d, const void* s, size_t n) {
    RecGuard guard;
    if (d && s) {
        unsigned char* dd = (unsigned char*)d;
        const unsigned char* ss = (const unsigned char*)s;
        for (size_t i = 0; i < n; ++i) dd[i] = ss[i];
    }
    return d;
}
void* realMemmove(void* d, const void* s, size_t n) {
    RecGuard guard;
    if (d && s) {
        unsigned char* dd = (unsigned char*)d;
        const unsigned char* ss = (const unsigned char*)s;
        if (dd > ss && dd < ss + n) {
            for (size_t i = n; i-- > 0;) dd[i] = ss[i];
        } else {
            for (size_t i = 0; i < n; ++i) dd[i] = ss[i];
        }
    }
    return d;
}
void* realMemset(void* d, int v, size_t n) {
    RecGuard guard;
    if (d) {
        unsigned char* dd = (unsigned char*)d;
        for (size_t i = 0; i < n; ++i) dd[i] = (unsigned char)v;
    }
    return d;
}
int realMemcmp(const void* a, const void* b, size_t n) {
    RecGuard guard;
    if (!a || !b) return 0;
    const unsigned char* aa = (const unsigned char*)a;
    const unsigned char* bb = (const unsigned char*)b;
    for (size_t i = 0; i < n; ++i)
        if (aa[i] != bb[i]) return (int)aa[i] - (int)bb[i];
    return 0;
}
int realAtoi(const char* s) {
    RecGuard guard;
    if (!s) return 0;
    while (*s == ' ' || *s == '\t' || *s == '\n') ++s;
    int sign = 1;
    if (*s == '-' || *s == '+') { if (*s == '-') sign = -1; ++s; }
    long v = 0;
    while (*s >= '0' && *s <= '9') v = v * 10 + (*s++ - '0');
    return (int)(sign * v);
}
template <typename Fn> void invokeClaim(Fn&& fn) {
    std::fprintf(stderr, "b64crumb claim=0 side=%d\n",
                 g_side);
    std::fflush(stderr);
    volatile bool savedClaim = g_inClaim;
    volatile bool savedRec = g_inRecorder;
    volatile int depth = (int)g_faultDepth;
    g_stackTop =
        (uintptr_t)__builtin_frame_address(0);
    struct sigaction sa {};
    sa.sa_sigaction = &faultHandler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_SIGINFO;
    struct sigaction oldSegv {}, oldBus {};
    volatile bool haveHandlers =
        depth < 4 &&
        sigaction(SIGSEGV, &sa, &oldSegv) == 0 &&
        sigaction(SIGBUS, &sa, &oldBus) == 0;
    volatile sig_atomic_t savedArmed = g_faultArmed;
    if (haveHandlers &&
        sigsetjmp(g_faultJmp[depth], 1) != 0) {
        g_faultDepth = depth;
        g_faultArmed = savedArmed;
        g_inClaim = savedClaim;
        g_inRecorder = savedRec;
        sigaction(SIGSEGV, &oldSegv, nullptr);
        sigaction(SIGBUS, &oldBus, nullptr);
        out("FAULT claim=0 sig=" +
            num((int)g_faultSig) +
            " addr=" + ptrTag(g_faultAddr));
        return;
    }
    if (haveHandlers) {
        g_faultDepth = depth + 1;
        g_faultArmed = 1;
    }
    g_inClaim = true;
    g_inRecorder = false;
    fn(g_claimFn[g_side]);
    g_inClaim = savedClaim;
    g_inRecorder = savedRec;
    if (haveHandlers) {
        g_faultArmed = savedArmed;
        g_faultDepth = depth;
        sigaction(SIGSEGV, &oldSegv, nullptr);
        sigaction(SIGBUS, &oldBus, nullptr);
    }
}
void maybeMutate(int sink) {
    if (g_mutated || !g_mutMode || sink != g_mutSink ||
        g_count[sink] != g_mutAt || !g_mutFn)
        return;
    g_mutated = true;
    bool sv_ = g_inRecorder;
    g_inRecorder = true;
    out("mutasi(mode=" + num(g_mutMode) + ")");
    g_mutFn(g_mutMode);
    g_inRecorder = sv_;
}
void logSink(int sink, const std::string& args) {
    bool sv_ = g_inRecorder;
    g_inRecorder = true;
    out(std::string(kSinkName[sink]) + "[sink](" + args + "," +
        snap() + ")");
    g_inRecorder = sv_;
}
int sinkTotal() {
    int n = 0;
    for (int i = 0; i < kNumSinks; ++i) n += g_count[i];
    return n;
}
void dumpState() {
    FlagGuard fg_;
    std::string s = "state";
    for (int i = 0; i < kNumSinks; ++i)
        if (g_count[i])
            s += " " + std::string(kSinkName[i]) + "=" +
                 num(g_count[i]);
    out(s + " " + snap());
}
void setMutate(int sink, int at, int mode,
               std::function<void(int)> fn) {
    // Batch63: arm ulang wajib reset; tanpa ini mutasi kedua
    // dalam satu script tidak pernah terpicu (checkerror mode=2).
    g_mutated = false;
    g_mutSink = sink;
    g_mutAt = at;
    g_mutMode = mode;
    g_mutFn = std::move(fn);
}


// Batch64 recorder khusus allocator/free/guard/rand:
// jalur inactive dan free heap asing memakai semantik
// nyata tanpa log (lihat RealLibc di atas).
template <int S> void rec_Free(void* p) {
    bool active_ = recActive();
    RecGuard guard_;
    if (!active_ || isHeapPtr(p)) {
        if (isHeapPtr(p)) realFree(p);
        return;
    }
    ++g_count[S];
    logSink(S, "p=" + ptrTag(p));
    maybeMutate(S);
}
template <int S> int rec_GuardAcquire(void* p) {
    bool active_ = recActive();
    RecGuard guard_;
    if (!active_) {
        initRealLibc();
        return g_real.guardAcquireFn
                   ? g_real.guardAcquireFn(p)
                   : 0;
    }
    ++g_count[S];
    int ret = retInt(S);
    logSink(S, "p=" + ptrTag(p) + ",ret=" + num(ret));
    maybeMutate(S);
    return ret;
}
template <int S> void rec_GuardRelease(void* p) {
    bool active_ = recActive();
    RecGuard guard_;
    if (!active_) {
        initRealLibc();
        if (g_real.guardReleaseFn)
            g_real.guardReleaseFn(p);
        return;
    }
    ++g_count[S];
    logSink(S, "p=" + ptrTag(p));
    maybeMutate(S);
}
template <int S> void* rec_AllocPU(unsigned long n) {
    bool active_ = recActive();
    RecGuard guard_;
    if (!active_) return realMalloc((size_t)n);
    ++g_count[S];
    void* ret = retPtr(S);
    logSink(S, "n=" + num((long long)n) +
                   ",ret=" + ptrTag(ret));
    maybeMutate(S);
    return ret;
}
template <int S> int rec_RandSink() {
    bool active_ = recActive();
    RecGuard guard_;
    if (!active_) {
        initRealLibc();
        return g_real.randFn ? g_real.randFn() : 0;
    }
    ++g_count[S];
    int ret = retInt(S);
    logSink(S, "ret=" + num(ret));
    maybeMutate(S);
    return ret;
}
template <int S> void recV0() {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[S];
    logSink(S, "");
    maybeMutate(S);
}
template <int S> void recVU(uint32_t a) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[S];
    logSink(S, "a=" + num(a));
    maybeMutate(S);
}
template <int S> void recVP(void* p) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[S];
    logSink(S, "p=" + ptrTag(p));
    maybeMutate(S);
}
template <int S> void recVFFFF(float a, float b, float c,
                               float d) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[S];
    logSink(S, "a=" + fhex(a) + ",b=" + fhex(b) + ",c=" +
                   fhex(c) + ",d=" + fhex(d));
    maybeMutate(S);
}
template <int S> void recVFF(float a, float b) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[S];
    logSink(S, "a=" + fhex(a) + ",b=" + fhex(b));
    maybeMutate(S);
}
template <int S> void recVIIII(int a, int b, int c, int d) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[S];
    logSink(S, "a=" + num(a) + ",b=" + num(b) + ",c=" + num(c) +
                   ",d=" + num(d));
    maybeMutate(S);
}
template <int S> int recIP(void* p) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[S];
    int ret = retInt(S);
    logSink(S, "p=" + ptrTag(p) + ",ret=" + num(ret));
    maybeMutate(S);
    return ret;
}
template <int S> int recIU(uint32_t a) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[S];
    int ret = retInt(S);
    logSink(S, "a=" + num(a) + ",ret=" + num(ret));
    maybeMutate(S);
    return ret;
}
// RasterLock: buffer fabrikasi per peran lock (b=1 dst
// F8, b=2 src F9); preset tag -1 = gagal (null).
void* rec_RasterLock(void* p, uint32_t a, int b) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kRasterLock];
    void* ret = g_pre.retTag[kRasterLock][callIdx(kRasterLock)] < 0
                    ? nullptr
                    : (void*)fab(g_side, b == 1 ? 8 : 9);
    logSink(kRasterLock, "p=" + ptrTag(p) + ",a=" + num(a) +
                             ",b=" + num(b) +
                             ",ret=" + ptrTag(ret));
    maybeMutate(kRasterLock);
    return ret;
}
void* rec_LockPalette(void* p, int a) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kLockPalette];
    void* ret = retPtr(kLockPalette);
    logSink(kLockPalette, "p=" + ptrTag(p) + ",a=" + num(a) +
                              ",ret=" + ptrTag(ret));
    maybeMutate(kLockPalette);
    return ret;
}
void* rec_Memcpy(void* d, const void* s, size_t n) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return realMemcpy(d, s, n);
    ++g_count[kMemcpy];
    if (d && s && n) realMemcpy(d, s, n);
    logSink(kMemcpy, "d=" + ptrTag(d) + ",s=" + ptrTag(s) +
                         ",n=" + num((long long)n));
    maybeMutate(kMemcpy);
    return d;
}
// Callback virtual fabrikasi (Select slot 6): hanya
// argumen eksplisit pertama dicatat; register sesudahnya
// bukan bagian ABI panggilan ini.
template <int Slot> void* rec_Virt(void* self, long a) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kVirt];
    void* ret = retPtr(kVirt);
    logSink(kVirt, "slot=" + num(Slot) +
                       ",this=" + ptrTag(self) +
                       ",a=" + ptrTag((void*)a) +
                       ",ret=" + ptrTag(ret));
    maybeMutate(kVirt);
    return ret;
}
void* g_vt[32] = {};
void initVtable() {
    g_vt[0] = (void*)&rec_Virt<0>;
    g_vt[1] = (void*)&rec_Virt<1>;
    g_vt[2] = (void*)&rec_Virt<2>;
    g_vt[3] = (void*)&rec_Virt<3>;
    g_vt[4] = (void*)&rec_Virt<4>;
    g_vt[5] = (void*)&rec_Virt<5>;
    g_vt[6] = (void*)&rec_Virt<6>;
    g_vt[7] = (void*)&rec_Virt<7>;
    g_vt[8] = (void*)&rec_Virt<8>;
    g_vt[9] = (void*)&rec_Virt<9>;
    g_vt[10] = (void*)&rec_Virt<10>;
    g_vt[11] = (void*)&rec_Virt<11>;
    g_vt[12] = (void*)&rec_Virt<12>;
    g_vt[13] = (void*)&rec_Virt<13>;
    g_vt[14] = (void*)&rec_Virt<14>;
    g_vt[15] = (void*)&rec_Virt<15>;
    for (int i = 16; i < 32; ++i) g_vt[i] = g_vt[15];
}

// ------------------------------------------------------------ GOT patch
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
                reinterpret_cast<const Elf64_Rela*>(ranges[r] +
                                                    off);
            unsigned type = ELF64_R_TYPE(rel->r_info);
            if (type != R_AARCH64_JUMP_SLOT &&
                type != R_AARCH64_GLOB_DAT)
                continue;
            unsigned sym = ELF64_R_SYM(rel->r_info);
            if (!sym) continue;
            const auto* s = reinterpret_cast<const Elf64_Sym*>(
                symtab + sym * sizeof(Elf64_Sym));
            const char* symName =
                reinterpret_cast<const char*>(strtab + s->st_name);
            if (std::strcmp(symName, name) == 0)
                slots.push_back(
                    reinterpret_cast<void**>(norm(rel->r_offset)));
        }
    }
    return slots;
}
uintptr_t dsoBase(void* fnPtr) {
    Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info)) return 0;
    return reinterpret_cast<uintptr_t>(info.dli_fbase);
}
uintptr_t dsoExtent(uintptr_t base) {
    if (!base) return 0;
    const auto* eh =
        reinterpret_cast<const Elf64_Ehdr*>(base);
    if (std::memcmp(eh->e_ident, ELFMAG, SELFMAG) != 0)
        return 0;
    uintptr_t ext = 0;
    for (int i = 0; i < eh->e_phnum; ++i) {
        const auto* ph = reinterpret_cast<const Elf64_Phdr*>(
            base + eh->e_phoff + i * eh->e_phentsize);
        if (ph->p_type == PT_LOAD) {
            uintptr_t end = ph->p_vaddr + ph->p_memsz;
            if (end > ext) ext = end;
        }
    }
    return ext;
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
            reinterpret_cast<uintptr_t>(slot) &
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
struct Sides {
    std::vector<GotPatch> patches;
    ~Sides() {
        for (auto& p : patches) p.restore();
    }
};
struct SDesc {
    const char* name;
    void* recorder;
    uintptr_t origTarget; // 0 = UND/libc, slot wajib non-null
};
struct SavedGlobals {
    std::vector<unsigned char> bytes[2][kMaxGlob];
    bool active = false;
    void save() {
        for (int side = 0; side < 2; ++side)
            for (int i = 0; i < g_nGlob; ++i) {
                if (side == 1 && !g_gdesc[i].revName) continue;
                bytes[side][i].assign(
                    glob(side, i), glob(side, i) + g_gdesc[i].size);
            }
        active = true;
    }
    void restore() {
        if (!active) return;
        for (int side = 0; side < 2; ++side)
            for (int i = 0; i < g_nGlob; ++i) {
                if (side == 1 && !g_gdesc[i].revName) continue;
                std::memcpy(glob(side, i), bytes[side][i].data(),
                            g_gdesc[i].size);
            }
        active = false;
    }
    ~SavedGlobals() { restore(); }
};

// Setup fail-closed: klaim Fast ada di kedua DSO dan
// alamat orig persis ledger 0x2423DC; setter asli ada
// dan alamat orig persis 0x242A90 (tidak di-patch,
// tidak diklaim); global rev ada, tidak tumpang-
// tindih, slot GOT global non-static menunjuk storage
// yang di-seed; tiap sink punya slot GOT di kedua DSO,
// slot orig menunjuk target ledger (atau non-null
// untuk memcpy), lalu di-patch ke perekam.
bool setup(dt::Ctx& c, Sides& s, SavedGlobals& saved,
           const GDesc* gdesc, int nGlob, const SDesc* sdesc,
           int nSink, const char* what) {
    initVtable();
    g_gdesc = gdesc;
    g_nGlob = nGlob;
    bool ok = nGlob > 0 && nGlob <= kMaxGlob;
    g_claimFn[0] = c.origFn("_Z25_rwOpenGLRasterRenderFastPvS_i");
    g_claimFn[1] = c.revFn("_Z25_rwOpenGLRasterRenderFastPvS_i");
    if (!g_claimFn[0] || !g_claimFn[1]) ok = false;
    c.check(ok, what);
    if (!ok) return false;
    g_base[0] = dsoBase(g_claimFn[0]);
    g_base[1] = dsoBase(g_claimFn[1]);
    g_base[2] = dsoBase(reinterpret_cast<void*>(&setup));
    for (int s_ = 0; s_ < 3; ++s_)
        g_extent[s_] = dsoExtent(g_base[s_]);
    initRealLibc();
    ok = g_base[0] != 0 && g_base[1] != 0 &&
         reinterpret_cast<uintptr_t>(g_claimFn[0]) ==
             g_base[0] + 0x2423DC;
    void* setterO = c.origFn("_Z25_rwOpenGLSetRasterContextPvS_i");
    void* setterR = c.revFn("_Z25_rwOpenGLSetRasterContextPvS_i");
    if (!setterO || !setterR ||
        reinterpret_cast<uintptr_t>(setterO) !=
            g_base[0] + 0x242A90)
        ok = false;
    c.check(ok, what);
    if (!ok) return false;
    for (int i = 0; i < nGlob; ++i) {
        g_glob[0][i] =
            reinterpret_cast<void*>(g_base[0] + gdesc[i].addr);
        if (gdesc[i].revName) {
            g_glob[1][i] = c.revNamedFn(gdesc[i].revName);
            if (!g_glob[1][i]) ok = false;
        } else {
            g_glob[1][i] = g_glob[0][i];
        }
    }
    for (int side = 0; side < 2 && ok; ++side)
        for (int i = 0; i < nGlob; ++i)
            for (int j = i + 1; j < nGlob; ++j) {
                uintptr_t a =
                    reinterpret_cast<uintptr_t>(g_glob[side][i]);
                uintptr_t b =
                    reinterpret_cast<uintptr_t>(g_glob[side][j]);
                if (a == b && side == 1) continue;
                if (a < b + gdesc[j].size &&
                    b < a + gdesc[i].size)
                    ok = false;
            }
    c.check(ok, what);
    if (!ok) return false;
    for (int i = 0; i < nGlob && ok; ++i) {
        if (gdesc[i].staticLocal) continue;
        int foundOrig = 0, foundRev = 0;
        for (void** slot :
             findGotSlots(g_claimFn[0], gdesc[i].name)) {
            ++foundOrig;
            if (*slot != g_glob[0][i]) ok = false;
        }
        if (gdesc[i].revName) {
            for (void** slot :
                 findGotSlots(g_claimFn[1], gdesc[i].revName)) {
                ++foundRev;
                if (*slot != g_glob[1][i]) ok = false;
            }
            for (void** slot :
                 findGotSlots(g_claimFn[1], gdesc[i].name)) {
                if (*slot != g_glob[1][i]) ok = false;
            }
            if (foundRev < 1) ok = false;
        } else {
            for (void** slot :
                 findGotSlots(g_claimFn[1], gdesc[i].name)) {
                ++foundRev;
                if (*slot != g_glob[0][i]) ok = false;
            }
            if (foundRev < 1) ok = false;
        }
        if (foundOrig < 1) ok = false;
    }
    c.check(ok, what);
    if (!ok) return false;
    saved.save();
    for (int i = 0; i < nSink; ++i) {
        int found[2] = {0, 0};
        const std::string names[2] = {
            sdesc[i].name,
            std::string("rev_") + sdesc[i].name};
        for (int side = 0; side < 2; ++side) {
            for (const std::string& n : names) {
                for (void** slot :
                     findGotSlots(g_claimFn[side], n.c_str())) {
                    ++found[side];
                    if (side == 0) {
                        if (sdesc[i].origTarget) {
                            if (*slot != reinterpret_cast<void*>(
                                             g_base[0] +
                                             sdesc[i].origTarget))
                                ok = false;
                        } else if (!*slot) {
                            ok = false;
                        }
                    }
                    bool dup = false;
                    for (auto& p : s.patches)
                        if (p.slot == slot) dup = true;
                    if (dup) continue;
                    s.patches.emplace_back();
                    if (!s.patches.back().apply(
                            slot, sdesc[i].recorder))
                        ok = false;
                }
            }
        }
        if (found[0] < 1 || found[1] < 1) ok = false;
    }
    c.check(ok, what);
    return ok;
}

void seedAll(int side) {
    for (int i = 0; i < g_nGlob; ++i) {
        unsigned char* p = glob(side, i);
        for (size_t j = 0; j < g_gdesc[i].size; ++j)
            p[j] = (unsigned char)((j * 31 + i * 17 + 9) & 0xFF);
    }
    for (int i = 0; i < kNumFab; ++i) {
        for (size_t j = 0; j < kFabSize; ++j)
            g_fab[side][i][j] =
                (unsigned char)((j * 13 + i * 41 + 5) & 0xFF);
        fAt<void*>(side, i, 0) = g_vt;
    }
}

// Batch63 diag: firstFail terpotong 511 char oleh hash snap
// sehingga sisi rev tidak pernah terbaca. stripSnap membuang
// g[... ]f[... ] dari pesan; snapDiff menamai indeks global/fab
// pertama yang hash-nya beda (state divergen, bukan arg sink).
std::string stripSnap(const std::string& s) {
    size_t a = s.find(",g[");
    if (a == std::string::npos) a = s.find(" g[");
    if (a == std::string::npos) return s;
    size_t b = s.rfind(']');
    std::string tail =
        (b != std::string::npos && b + 1 < s.size())
            ? s.substr(b + 1) : "";
    return s.substr(0, a) + tail;
}
std::string snapDiff(const std::string& x, const std::string& y) {
    auto hashes = [](const std::string& s, const char* tag) {
        std::vector<std::string> out;
        size_t a = s.find(tag);
        if (a == std::string::npos) return out;
        a += 2;
        size_t b = s.find(']', a);
        if (b == std::string::npos) return out;
        size_t p = a;
        while (p < b) {
            size_t q = s.find(',', p);
            if (q == std::string::npos || q > b) q = b;
            out.push_back(s.substr(p, q - p));
            p = q + 1;
        }
        return out;
    };
    const char* tags[2] = {"g[", "f["};
    for (int t = 0; t < 2; ++t) {
        auto hx = hashes(x, tags[t]), hy = hashes(y, tags[t]);
        size_t n = hx.size() < hy.size() ? hx.size() : hy.size();
        for (size_t i = 0; i < n; ++i)
            if (hx[i] != hy[i])
                return std::string(" snapdiff=") + tags[t][0] +
                       num((long long)i);
        if (hx.size() != hy.size())
            return std::string(" snapdiff=") + tags[t][0] +
                   num((long long)n) + "len";
    }
    return " snapdiff=none";
}

template <typename Fn>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const std::vector<std::string>& absent,
            const char* what, Fn&& fn) {
    std::vector<std::string> logs[2];
    for (int side = 0; side < 2; ++side) {
        g_side = side;
        g_out.clear();
        g_pre = Preset{};
        for (int i = 0; i < kNumSinks; ++i) g_count[i] = 0;
        g_inClaim = false;
        g_inRecorder = false;
        g_mutSink = -1;
        g_mutAt = 1;
        g_mutMode = 0;
        g_mutated = false;
        g_mutFn = nullptr;
        seedAll(side);
        fn(side);
        logs[side] = g_out;
    }
    if (logs[0] != logs[1]) {
        size_t i = 0;
        while (i < logs[0].size() && i < logs[1].size() &&
               logs[0][i] == logs[1][i])
            ++i;
        std::string lo =
            i < logs[0].size() ? logs[0][i] : "<habis>";
        std::string lr =
            i < logs[1].size() ? logs[1][i] : "<habis>";
        std::string msg =
            std::string(what) + " log beda @" +
            num((long long)i) + " orig=" + stripSnap(lo) +
            " rev=" + stripSnap(lr) + snapDiff(lo, lr);
        c.check(false, msg.c_str());
        return;
    }
    for (const std::string& line : logs[0]) {
        if (line.rfind("FAULT claim=", 0) == 0) {
            c.check(false, (std::string(what) +
                            " fault: " + line)
                               .c_str());
            return;
        }
    }
    std::string joined;
    for (const std::string& line : logs[0]) joined += line + "\n";
    for (const std::string& w : want) {
        if (joined.find(w) == std::string::npos) {
            c.check(false, (std::string(what) +
                            " model hilang: " + w)
                               .c_str());
            return;
        }
    }
    for (const std::string& w : absent) {
        if (joined.find(w) != std::string::npos) {
            std::string line;
            for (const std::string& l : logs[0])
                if (l.find(w) != std::string::npos) {
                    line = stripSnap(l);
                    break;
                }
            if (line.size() > 160) line = line.substr(0, 160);
            c.check(false, (std::string(what) +
                            " model absen dilanggar: " + w +
                            " @ " + line)
                               .c_str());
            return;
        }
    }
    c.check(true, what);
}

void putPtr(int side, int fabIdx, size_t off, void* p) {
    fAt<void*>(side, fabIdx, off) = p;
}
void putFab(int side, int fabIdx, size_t off, int target,
            size_t targetOff = 0) {
    putPtr(side, fabIdx, off, fab(side, target) + targetOff);
}
template <typename T>
void putVal(int side, int fabIdx, size_t off, T v) {
    fAt<T>(side, fabIdx, off) = v;
}
template <typename T>
void putGlobVal(int side, int globIdx, size_t off, T v) {
    gAt<T>(side, globIdx, off) = v;
}
void zeroFab(int side, int idx, size_t n = kFabSize) {
    std::memset(fab(side, idx), 0, n);
    fAt<void*>(side, idx, 0) = g_vt;
}
// RenderQueue fabrikasi: queue F5, buffer F6.
// multiThread=1 menekan Process; queueEnd jauh menekan
// Flush, kecuali skrip mengubahnya. Kata antrean
// teramati di snap + dump queueWords.
void seedQueue(int side) {
    zeroFab(side, 5, 0x430);
    zeroFab(side, 6, 0x800);
    putVal<uint8_t>(side, 5, 0x3E8, 1); // multiThread
    putVal<uint8_t>(side, 5, 0x3E9, 0); // useMutex
    putFab(side, 5, 0x3F0, 19);         // commandMutex
    putFab(side, 5, 0x3F8, 6);          // queueStart
    putPtr(side, 5, 0x400, fab(side, 6) + 0x700); // queueEnd
    putFab(side, 5, 0x408, 6);          // renderPointer
    putFab(side, 5, 0x418, 6);          // mainPointer
    putFab(side, 5, 0x420, 6);          // mainWorkPointer
}
std::string queueWords(int side) {
    const unsigned char* buf = fab(side, 6);
    const unsigned char* work =
        fAt<const unsigned char*>(side, 5, 0x420);
    long n = work >= buf ? (long)(work - buf) / 4 : -1;
    std::string s = "queue=[";
    if (n < 0 || n > 64) return s + "rusak]";
    for (long i = 0; i < n; ++i) {
        uint32_t w;
        std::memcpy(&w, buf + i * 4, 4);
        if (i) s += ",";
        s += num(w);
    }
    return s + "]";
}

// ---------------------------------------------------------- case
void runRasterFast(dt::Ctx& c) {
    static const GDesc gd[] = {
        {"_ZL16CurrRasterTarget", 0x8901B8, 8,
         "rev__ZL16CurrRasterTarget", true},
        {"RasterExtOffset", 0x890108, 4, "rev_RasterExtOffset",
         false},
        {"renderQueue", 0x89A238, 8, "rev_renderQueue", false}};
    static const SDesc sd[] = {
        {"_Z12RwRasterLockP8RwRasterhi", (void*)&rec_RasterLock,
         0x272F18},
        {"_Z14RwRasterUnlockP8RwRaster", (void*)&recIP<kRasterUnlock>,
         0x272954},
        {"_Z19RwRasterLockPaletteP8RwRasteri",
         (void*)&rec_LockPalette, 0x272C40},
        {"_Z21RwRasterUnlockPaletteP8RwRaster",
         (void*)&recIP<kUnlockPalette>, 0x272AE4},
        {"_Z21_rwOpenGLNextPowerOf2j", (void*)&recIU<kNextPow2>,
         0x23FD00},
        {"_Z16emu_glMatrixModej", (void*)&recVU<kMatrixMode>,
         0x24D8DC},
        {"_Z18emu_glLoadIdentityv", (void*)&recV0<kLoadIdentity>,
         0x24DA30},
        {"_Z12emu_glEnablej", (void*)&recVU<kGlEnable>, 0x24E374},
        {"_Z13emu_glDisablej", (void*)&recVU<kGlDisable>,
         0x24E5F8},
        {"_Z14emu_glViewportiiii", (void*)&recVIIII<kGlViewport>,
         0x24E9B4},
        {"_Z11emu_glBeginj", (void*)&recVU<kGlBegin>, 0x24830C},
        {"_Z9emu_glEndv", (void*)&recV0<kGlEnd>, 0x248734},
        {"_Z13emu_glColor4fffff", (void*)&recVFFFF<kGlColor4f>,
         0x24983C},
        {"_Z16emu_glTexCoord2fff", (void*)&recVFF<kGlTexCoord2f>,
         0x24A9D0},
        {"_Z14emu_glVertex2fff", (void*)&recVFF<kGlVertex2f>,
         0x24B8EC},
        {"_Z14OS_MutexObtainPv", (void*)&recVP<kMutexObtain>,
         0x31B5A0},
        {"_Z15OS_MutexReleasePv", (void*)&recVP<kMutexRelease>,
         0x31B5B4},
        {"_ZN11RenderQueue7ProcessEv",
         (void*)&recIP<kQueueProcess>, 0x2677D4},
        {"_ZN11RenderQueue5FlushEv", (void*)&recVP<kQueueFlush>,
         0x267878},
        {"memcpy", (void*)&rec_Memcpy, 0}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, gd, 3, sd, 20, "b9fast setup"))
        return;
    void* setter[2] = {c.origFn("_Z25_rwOpenGLSetRasterContextPvS_i"),
                       c.revFn("_Z25_rwOpenGLSetRasterContextPvS_i")};
    if (!setter[0] || !setter[1]) {
        c.check(false, "b9fast setter resolusi");
        return;
    }
    auto raster = [](int side, int idx, uint8_t ctype,
                     uint8_t cformat, int w, int h, int stride) {
        zeroFab(side, idx, 0x200);
        putFab(side, idx, 0, idx); // parent = diri (root)
        putVal<int>(side, idx, 0x18, w);
        putVal<int>(side, idx, 0x1C, h);
        putVal<int>(side, idx, 0x24, stride);
        putVal<uint8_t>(side, idx, 0x2C, ctype);
        putVal<uint8_t>(side, idx, 0x2E, cformat);
        putFab(side, idx, 0x80, 7); // ext->tex = F7
    };
    // curr F1 64x32, src F2, rect F3, queue F5/F6, tex F7.
    auto seed = [&](int side, uint8_t currType, uint8_t currFmt,
                    uint8_t srcType, uint8_t srcFmt,
                    int rectX = 1, int rectY = 2, int rectW = 8,
                    int rectH = 4, int srcW = 4, int srcH = 2) {
        putGlobVal<int>(side, 1, 0, 0x80); // RasterExtOffset
        gAt<void*>(side, 2, 0) = fab(side, 5); // renderQueue
        seedQueue(side);
        raster(side, 1, currType, currFmt, 64, 32, 16);
        raster(side, 2, srcType, srcFmt, srcW, srcH, 16);
        zeroFab(side, 3, 0x40);
        putVal<int>(side, 3, 0, rectX);
        putVal<int>(side, 3, 4, rectY);
        putVal<int>(side, 3, 8, rectW);
        putVal<int>(side, 3, 12, rectH);
        zeroFab(side, 7, 0x40);
        // CurrRasterTarget kedua storage rev + orig.
        gAt<void*>(side, 0, 0) = fab(side, 1);
        int sr = reinterpret_cast<int (*)(void*, void*, int)>(
            setter[side])(nullptr, fab(side, 1), 0);
        if (sr != 1) out("seed setter ret=" + num(sr));
    };
    auto presetPow2 = [](int w, int h) {
        for (int i = 0; i < 16; ++i)
            g_pre.retInt[kNextPow2][i] = (i % 2) ? h : w;
    };
    auto callFast = [&](int side, int numIn, const char* label) {
        int before = sinkTotal();
        int ret = 0;
        invokeClaim([&](void* fn) {
            ret = reinterpret_cast<int (*)(void*, void*, int)>(
                fn)(fab(side, 2), fab(side, 3), numIn);
        });
        out(std::string("call Fast ") + label +
            " ret=" + num(ret) +
            " sinkDelta=" + num(sinkTotal() - before) + " " +
            queueWords(side) + " " + snap());
        return ret;
    };
    // Model vertex scaled=0 (semua nilai diadik, eksak):
    // geometri 1 rect(1,2,8,4) raster 4x2 curr 64x32;
    // geometri 2 rect(3,5,3,9) raster 6x5 curr 64x32.
    auto vx = [](float rectPos, float curr, int dst) {
        float x0 = std::fmaf(rectPos / curr, 2.0f, -1.0f);
        return x0 + (float)(2 * dst) / curr;
    };
    auto vy = [](float rectPos, float curr, int dst) {
        return (float)(-2 * dst) / curr -
               std::fmaf(rectPos / curr, 2.0f, -1.0f);
    };
    std::vector<std::string> want = {
        "emu_glMatrixMode[sink](a=5889,",
        "emu_glMatrixMode[sink](a=5891,",
        "emu_glMatrixMode[sink](a=5888,",
        "emu_glEnable[sink](a=3553,",
        "VirtCb[sink](slot=6,this=F7+0x0,a=NULL,",
        "emu_glDisable[sink](a=2929,",
        "emu_glBegin[sink](a=7,",
        // x1/y1 dari raster 4x2, bukan rect 8x4.
        "emu_glVertex2f[sink](a=" + fhex(vx(1, 64, 4)) +
            ",b=" + fhex(vy(2, 32, 2)) + ",",
        // x1/y1 dari raster 6x5, bukan rect 3x9.
        "emu_glVertex2f[sink](a=" + fhex(vx(3, 64, 6)) +
            ",b=" + fhex(vy(5, 32, 5)) + ",",
        "call Fast quad15 ret=1", "call Fast quad16 ret=1",
        "call Fast quad10 ret=1",
        "queue=[33,0,34,0]",
        "RwRasterLock[sink](p=F1+0x0,a=0,b=1,ret=F8+0x0,",
        "RwRasterLock[sink](p=F2+0x0,a=0,b=2,ret=F9+0x0,",
        "memcpy[sink](d=F8+0x0,s=F9+0x0,n=16,",
        "call Fast cpu ret=1", "call Fast cpuMismatch ret=0",
        "RwRasterLockPalette[sink](p=F1+0x0,a=1,",
        "call Fast palette ret=0",
        "call Fast paletteFail ret=0",
        "call Fast noopCurr3 ret=0 sinkDelta=0 queue=[]",
        "call Fast noopSrc3 ret=0 sinkDelta=0 queue=[]",
        "emu_glViewport[sink](a=0,b=0,c=0,d=0,",
        "emu_glDisable[sink](a=3089,",
        "call Fast resetViewport ret=0",
        "OS_MutexObtain[sink](p=F19+0x0,",
        "RenderQueueProcess[sink](p=F5+0x0,",
        "RenderQueueFlush[sink](p=F5+0x0,",
        "call Fast quadMutex ret=1"};
    script(c, want,
           {"asing", "seed setter ret=", "[33,0,34,1",
            "[33,0,34,0,35"},
           "b9fast dasar", [&](int side) {
               // Quad: cFormat&0xF != 6, opaque tetap 1.
               seed(side, 2, 5, 0, 0x15);
               presetPow2(4, 2);
               callFast(side, 0, "quad15");
               // cFormat&0xF == 6 + numIn negatif: sama.
               seed(side, 2, 5, 0, 0x16);
               presetPow2(4, 2);
               callFast(side, -7, "quad16");
               // Geometri kedua + numIn besar.
               seed(side, 2, 5, 0, 0x10, 3, 5, 3, 9, 6, 5);
               presetPow2(8, 8);
               callFast(side, 1000000, "quad10");
               // CPU-copy format cocok.
               seed(side, 0, 5, 0, 5);
               callFast(side, 42, "cpu");
               // CPU-copy format mismatch: return 0.
               seed(side, 0, 5, 0, 6);
               callFast(side, 0, "cpuMismatch");
               // Palet: lock palet sukses, format palet
               // tidak pernah sampai copy, return 0.
               seed(side, 0, 0x65, 0, 0x65);
               callFast(side, 0, "palette");
               // Palet: lock palet dst gagal (null).
               seed(side, 0, 0x65, 0, 0x65);
               for (int i = 0; i < 16; ++i)
                   g_pre.retTag[kLockPalette][i] = -1;
               callFast(side, 0, "paletteFail");
               for (int i = 0; i < 16; ++i)
                   g_pre.retTag[kLockPalette][i] = 20;
               // No-op cType: return 0 tanpa sink.
               seed(side, 3, 5, 0, 5);
               callFast(side, 0, "noopCurr3");
               seed(side, 2, 5, 3, 5);
               callFast(side, 0, "noopSrc3");
               // Reset viewport: root curr (F10 128x64)
               // beda dari curr (F1 64x32), cType no-op.
               seed(side, 3, 5, 0, 5);
               raster(side, 10, 3, 5, 128, 64, 16);
               putFab(side, 1, 0, 10);
               callFast(side, 0, "resetViewport");
               // Antrean mutex + Process + Flush per
               // QueueCommand (multiThread=0, queueEnd
               // dekat): kata antrean tetap [33,0,34,0].
               seed(side, 2, 5, 0, 0x15);
               presetPow2(4, 2);
               putVal<uint8_t>(side, 5, 0x3E8, 0);
               putVal<uint8_t>(side, 5, 0x3E9, 1);
               putPtr(side, 5, 0x400, fab(side, 6) + 0x40);
               callFast(side, 0, "quadMutex");
               dumpState();
           });
    script(c,
           {"mutasi(mode=1)", "call Fast reentrant ret=1",
            "queue=[33,0,34,0]", "call Fast mutasi ret=1"},
           {"asing", "seed setter ret=", "[33,0,34,1",
            "[33,0,34,0,35"},
           "b9fast mutasi", [&](int side) {
               seed(side, 2, 5, 0, 0x15);
               presetPow2(4, 2);
               setMutate(kGlBegin, 1, 1, [&, side](int) {
                   seed(side, 2, 5, 0, 0x15);
                   presetPow2(4, 2);
                   callFast(side, -1, "reentrant");
               });
               callFast(side, 0, "mutasi");
               dumpState();
           });
}

} // namespace batch9fast

DT_TEST(batch9, b9_rasterfast,
        "_Z25_rwOpenGLRasterRenderFastPvS_i") {
    batch9fast::runRasterFast(c);
}
