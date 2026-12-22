// Batch3 Library/CRT: klaim 23 simbol reversed yang belum
// terklaim regex DT_TEST (audit ledger functions-arm64.csv +
// regex gen_includes.py di HEAD 33c6557: sisa Library/CRT
// reversed belum terklaim 91 baris; sesudah file ini 68
// baris/60784 byte, klaim file ini 55016 byte). Target puluhan tercapai 23; sisanya ditolak
// per simbol atau model rev karangan (di bawah).
//
// Sudut yang sama dengan batch2: badan orkestrasi besar boleh
// diklaim bila direct-bl ke callee verified/terklaim jalan
// asli di kedua sisi dan TIDAK diklaim di sini, sedangkan
// sink seberang (libc/GL/JNI/callback/backend) direkam lewat
// GOT patch/callback fabrikasi dan tidak diklaim. Semua
// setup callee, sink, dan jalur unchecked diungkap per case.
//
// Klaim per case:
//  png (6): png_image_read_direct/colormap/colormapped/
//    and_map/composite/background. Setup png_image_begin_read_
//    from_memory (verified), png_safe_execute (terklaim
//    wave15), png_read_start_row/png_read_transform_info/
//    png_set_*/png_read_row (verified) jalan asli direct-bl,
//    tidak diklaim. Sink malloc/free GOT direkam (arena).
//    png_error longjmp lewat png_safe_execute kedua sisi.
//  mpg123 (7): INT123_init_layer3/read_frame/do_layer1/2/3/
//    III_dequantize_sample + get_next_frame. Setup mpg123_
//    init/new/open_feed/feed/param/delete (verified) handle
//    asli; read_frame/get_next_frame sebagai setup do_layer
//    adalah klaim case ini sendiri (diungkap). Frame MP3
//    buatan header valid + payload pola; decode jalan asli.
//    Sink fprintf GOT direkam. Tabel global init_layer3 yang
//    bernama di symtab di-seed pola + snapshot; tabel statik
//    tanpa nama (COS9/tfcos36/cos9/cos18/map_) hanya terlatih
//    lewat dequantize/do_layer3, tidak di-snapshot langsung.
//  alc (3): alc_initconfig/alcOpenDevice/GetHrtf. Setup
//    GetConfigValue (terklaim wave19, config kosong kedua
//    sisi: cfgBlocks null rev, g_mob_configGlobals null orig),
//    InitializeEffect (verified), al_print (terklaim batch1),
//    LoadReverbPreset (verified) direct-bl. Sink getenv/
//    fopen/powf/strcasecmp/strtol/pthread_once/malloc/calloc/
//    free/strdup/raise GOT direkam; backend OpenPlayback
//    callback fabrikasi direkam, tidak diklaim. Jalur config
//    GetConfigValue non-kosong dan HrtfPathList file .mhr
//    UNCHECKED (config kosong; rev L37HrtfPathList null).
//    Fix rev terbukti disasm ab39a4ce: OpenPlayback/
//    OpenCapture return ALCenum (0 sukses; alcOpenDevice
//    0x2fd860 cbz sukses, nonzero disimpan LastNullDeviceError;
//    alcCaptureOpenDevice 0x2fefcc sama) -- rev dulu boolean
//    terbalik. BackendList rev diperbesar 1->8 slot (orig
//    inline 4 backend 0x85d968; loop initconfig butuh
//    terminator). Host test /tmp: alcOpenDevice sukses/
//    error 0xa004/capture/loopback lulus; test_lib_l32_openal
//    segfault juga di HEAD (multiple-definition storage +
//    unresolved alc_init), bukan regresi fix ini.
//  nv/os (3): _Z13ProcessEventsb, OS_FileOpen,
//    nv_load_program. Callee AND_KeyboardEvent/AND_TouchEvent/
//    OS_ApplicationEvent (verified) dan NvFOpen (verified)/
//    ZIPFile::FindFromStorage (terklaim wave38)/OS_FileSet-
//    Position (terklaim wave25) di-GOT-rekam sebagai sink agar
//    efek teramati persis, tidak diklaim. load_file ditolak
//    per simbol: GOT sink perekam, tidak diklaim. Sink GL
//    shader/program + __android_log_print direkam.
//  jpeg (2): JPegDecompressToRaster, decode_mcu. Callee
//    jpeg CreateDecompress/read_header/start_decompress/
//    read_scanlines/finish/destroy/std_error (terklaim
//    wave15/20) jalan asli; RwRasterLock/Unlock/RwRGBAToPixel
//    (verified) GOT sink perekam. decode_mcu sudah dilatih
//    case wave20 tanpa klaim regex; di sini skrip independen
//    fabrikasi entropy (restart/insufficient/needed/corrected)
//    seperti trio batch2. Source mgr callback perekam.
//  android (2): thread_function, android_open_playback.
//    JNI vtable fabrikasi perekam (Attach/FindClass/NewObject/
//    Call*Method/GetByteArrayElements dst), tidak diklaim.
//    GetJavaVM (reversed, belum terklaim) direct-bl setup
//    bila javaVM cache kosong, tidak diklaim. Loop mix
//    thread_function running=1 memanggil aluMixData direct-bl
//    TIDAK diklaim (model rev karangan, lihat skip) -- skrip
//    dibatasi running=0 + paused, loop mix UNCHECKED.
//
// Ditolak per simbol tetap ditolak (batch1/batch2): NvAPKSize/
// Close, HDSkipInputData, JPegCompress*/JPegDecompressToVram-
// FromBuffer, VerifyContext/ReleaseContext, MOB_ConfigValue-
// Str_KeyStr, android_sigaction, load_file, TexelToColor8888,
// Flow/MenuScreen OnBack, OS_DebugBreak, NativeNotifyNetwork-
// Change, AND_SystemInitialize, nvGetSystemCapabilities,
// NVEventEGL*/GetOrientation/ReleaseTextureData, read_restart_
// marker, start_pass_huff_decoder, read_markers, alc_cleanup/
// SetRTPriority/opensl_*, EchoUpdate, null_start_playback,
// alc_deinit, decode_the_frame, consume_markers, zlib
// deflate/trees, global ctor Frontend/Camera,
// __cxx_global_array_dtor duplikat.
// Skip batch3 dengan alasan: NVEventJNIInit/NVEventAppMain
// (state hidup/JNI besar), CalcSourceParams/CalcNonAttnSource-
// Params/MixSource/aluMixData (ABI rev model karangan:
// Calc* rev (voice,source) vs orig (source,context) disasm
// 0x30f884; layout modelled bukan offset orig),
// alcCaptureOpenDevice (layout Backend orig inline 0x90
// Funcs+0x20/OpenCapture Funcs+0x28 vs model rev pointer;
// divergensi terlalu dalam -- fix return-code-nya tetap
// diterapkan karena terbukti, klaimnya tidak).
//
// Mutasi: tiap skrip satu mutasi eksplisit di sink pemilik
// mode (hasil sink ditangkap sebelum mutasi) + reentransi
// flag g_inClaim disimpan/dipulihkan. Setup gagal eksplisit:
// claimFn cek alamat ledger, GOT slot wajib, global rev tidak
// ditemukan = check gagal, bukan skip diam-diam.
// Bukti disasm dari libGTASA.so ab39a4ce di samptest (hanya
// dibaca); hash terkunci 12527bfd di docs/TARGET.md BELUM
// TERBUKTI untuk rincian slot. BELUM TERBUKTI di perangkat:
// file ini belum jalan (ADB offline); verified tidak naik
// karena file ditulis -- integrator regen + build + run +
// apply_verified hanya yang lulus.
#include <cmath>
#include <cstdarg>
#include <csetjmp>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <functional>
#include <initializer_list>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>

#include "../framework.h"

#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <functional>
#include <initializer_list>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace batch3lib {

// ---------------------------------------------------------- arena/fab
constexpr size_t kArenaSize = 0x100000;
constexpr size_t kHeapSize = 0x100000;
alignas(16) static unsigned char g_arena[2][kArenaSize];
alignas(16) static unsigned char g_heap[2][kHeapSize];
size_t g_heapCur[2] = {0, 0};
int g_side = 0;
bool g_inClaim = false;
bool g_inRecorder = false;

// Passthrough cluster A (batch36, pola batch35
// test_batch_library.cpp): sink libc di-patch di kedua DSO,
// termasuk slot libdtrev yang dipakai adapter sendiri.
// Di luar claim (!recActive) recorder kritis meneruskan ke
// implementasi asli dari slot GOT lama (GotPatch.old,
// BIND_NOW); arena/preset/log/counter hanya di dalam claim.
// RecGuard di awal tiap recorder: string log dibangun di
// bawah guard agar alokasi adapter passthrough, bukan
// arena/rekursi rec_malloc. tryMutate melepas guard selama
// hook agar claim bersarang tetap terekam.
struct RecGuard {
    bool saved;
    RecGuard() : saved(g_inRecorder) { g_inRecorder = true; }
    ~RecGuard() { g_inRecorder = saved; }
};
struct RealEnt {
    const char* name;
    void* perSide[2];
};
RealEnt g_realEnts[256] = {};
int g_realCount = 0;
bool nameEq(const char* a, const char* b) {
    // Manual: strcmp sendiri bisa sedang ter-patch.
    while (*a && *a == *b) { ++a; ++b; }
    return *a == *b;
}
void captureReal(const char* name, int side, void* old) {
    // name = literal call-site patchSink (umur program);
    // nama rev_ temporer tidak pernah disimpan.
    if (!old) return;
    for (int i = 0; i < g_realCount; ++i)
        if (nameEq(g_realEnts[i].name, name)) {
            g_realEnts[i].perSide[side] = old;
            return;
        }
    if (g_realCount < 256) {
        g_realEnts[g_realCount] = {name, {nullptr, nullptr}};
        g_realEnts[g_realCount].perSide[side] = old;
        ++g_realCount;
    }
}
void* realFor(const char* name) {
    // Old sisi rev menang: kode adapter hidup di DSO rev,
    // pasangan alloc/free adapter harus satu allocator.
    for (int i = 0; i < g_realCount; ++i)
        if (nameEq(g_realEnts[i].name, name))
            return g_realEnts[i].perSide[1]
                       ? g_realEnts[i].perSide[1]
                       : g_realEnts[i].perSide[0];
    return nullptr;
}
bool isFabPtr(const void* p) {
    const unsigned char* q =
        static_cast<const unsigned char*>(p);
    for (int s = 0; s < 2; ++s)
        if ((q >= g_arena[s] && q < g_arena[s] + kArenaSize) ||
            (q >= g_heap[s] && q < g_heap[s] + kHeapSize))
            return true;
    return false;
}
uintptr_t g_origBase = 0;
std::vector<std::string> g_out;
void out(const std::string& s) {
    RecGuard recGuard;
    g_out.push_back(s);
}
std::string num(long long v) { return std::to_string(v); }
std::string hex32(uint32_t v) {
    char b[16];
    std::snprintf(b, sizeof b, "%08x", v);
    return b;
}
std::string fnum(double v) {
    char b[64];
    std::snprintf(b, sizeof b, "%.9g", v);
    return b;
}
std::string hashBytes(const unsigned char* p, size_t n) {
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; ++i) {
        h ^= p[i];
        h *= 1099511628211ull;
    }
    char b[24];
    std::snprintf(b, sizeof b, "%016llx", (unsigned long long)h);
    return b;
}
void fillPattern(unsigned char* p, size_t n, int seed = 7) {
    for (size_t i = 0; i < n; ++i)
        p[i] = (unsigned char)((i * 31 + seed * 17 + 5) & 0xFF);
}
struct Fab {
    int side = 0;
    size_t cur = 0;
    void* alloc(size_t n, size_t al = 8) {
        cur = (cur + al - 1) & ~(al - 1);
        void* p = g_arena[side] + cur;
        cur += n;
        return p;
    }
    unsigned char* bytes(size_t n, bool zero = false) {
        auto* p = static_cast<unsigned char*>(alloc(n, 1));
        if (zero) std::memset(p, 0, n);
        return p;
    }
    template <typename T> T* obj(size_t n = 1) {
        return static_cast<T*>(alloc(sizeof(T) * n, alignof(T)));
    }
    void* zeroObj(size_t n) {
        void* p = alloc(n, 16);
        std::memset(p, 0, n);
        return p;
    }
    char* str(const char* s) {
        size_t n = std::strlen(s) + 1;
        char* p = static_cast<char*>(alloc(n, 1));
        std::memcpy(p, s, n);
        return p;
    }
};
void resetSide(int side) {
    fillPattern(g_arena[side], kArenaSize, 7);
    fillPattern(g_heap[side], kHeapSize, 13);
    g_heapCur[side] = 0;
}
void* heapAlloc(size_t n) {
    size_t cur = (g_heapCur[g_side] + 15) & ~size_t(15);
    if (cur + n > kHeapSize) return nullptr;
    g_heapCur[g_side] = cur + n;
    return g_heap[g_side] + cur;
}

// ---------------------------------------------------------- ptr tag
struct NamedPtr {
    void* p[2];
    const char* name;
};
std::vector<NamedPtr> g_named;
void registerNamed(void* o, void* r, const char* name) {
    for (auto& e : g_named)
        if (e.p[0] == o && e.p[1] == r) return;
    g_named.push_back({{o, r}, name});
}
std::string ptrTag(const void* p) {
    if (!p) return "NULL";
    const unsigned char* q = static_cast<const unsigned char*>(p);
    for (int s = 0; s < 2; ++s) {
        if (q >= g_arena[s] && q < g_arena[s] + kArenaSize)
            return std::string(s == g_side ? "A+" : "Aasing+") +
                   num((long long)(q - g_arena[s]));
        if (q >= g_heap[s] && q < g_heap[s] + kHeapSize)
            return std::string(s == g_side ? "H+" : "Hasing+") +
                   num((long long)(q - g_heap[s]));
    }
    for (const auto& e : g_named)
        if (e.p[g_side] == p) return std::string("fn:") + e.name;
    for (const auto& e : g_named)
        if (e.p[1 - g_side] == p)
            return std::string("fnasing:") + e.name;
    return "asing";
}
std::string strTag(const char* s) {
    if (!s) return "NULL";
    std::string r = "\"";
    for (int i = 0; i < 96 && s[i]; ++i) {
        unsigned char c = (unsigned char)s[i];
        if (c == '\n') r += "\\n";
        else if (c >= 32 && c < 127) r += (char)c;
        else {
            char b[8];
            std::snprintf(b, sizeof b, "\\x%02x", c);
            r += b;
        }
    }
    return r + "\"";
}
std::string hashNorm(const void* ptr, size_t n) {
    std::vector<unsigned char> buf(
        static_cast<const unsigned char*>(ptr),
        static_cast<const unsigned char*>(ptr) + n);
    for (size_t off = 0; off + 8 <= n; off += 8) {
        uint64_t v;
        std::memcpy(&v, buf.data() + off, 8);
        const unsigned char* q =
            reinterpret_cast<const unsigned char*>((uintptr_t)v);
        uint64_t code = 0;
        bool hit = false;
        for (int s = 0; s < 2 && !hit; ++s) {
            if (q >= g_arena[s] && q < g_arena[s] + kArenaSize) {
                code = 0xA0000000ull + (uint64_t)(q - g_arena[s]) +
                       (s == g_side ? 0 : 0x80000000ull);
                hit = true;
            } else if (q >= g_heap[s] &&
                       q < g_heap[s] + kHeapSize) {
                code = 0xB0000000ull + (uint64_t)(q - g_heap[s]) +
                       (s == g_side ? 0 : 0x80000000ull);
                hit = true;
            }
        }
        if (!hit) {
            for (size_t i = 0; i < g_named.size(); ++i) {
                if (g_named[i].p[g_side] ==
                    reinterpret_cast<void*>((uintptr_t)v)) {
                    code = 0xC0000000ull + i;
                    hit = true;
                    break;
                }
                if (g_named[i].p[1 - g_side] ==
                    reinterpret_cast<void*>((uintptr_t)v)) {
                    code = 0xC8000000ull + i;
                    hit = true;
                    break;
                }
            }
        }
        if (hit) std::memcpy(buf.data() + off, &code, 8);
    }
    return hashBytes(buf.data(), n);
}
std::string floatDump(const float* p, size_t n) {
    double sum = 0, sq = 0;
    float mn = n ? p[0] : 0, mx = mn;
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; ++i) {
        sum += p[i];
        sq += (double)p[i] * p[i];
        if (p[i] < mn) mn = p[i];
        if (p[i] > mx) mx = p[i];
        long long q = std::llround((double)p[i] * 100000.0);
        h ^= (uint64_t)(q + 0x9e3779b97f4a7c15ull);
        h *= 1099511628211ull;
    }
    char b[256];
    std::snprintf(b, sizeof b,
                  "n=%zu sum=%.9g sq=%.9g min=%.7g max=%.7g "
                  "qh=%016llx head=%.7g,%.7g tail=%.7g,%.7g",
                  n, sum, sq, (double)mn, (double)mx,
                  (unsigned long long)h, n ? (double)p[0] : 0,
                  n > 1 ? (double)p[1] : 0,
                  n > 1 ? (double)p[n - 2] : 0,
                  n ? (double)p[n - 1] : 0);
    return b;
}
template <typename T> T& at(void* base, size_t off) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) +
                                 off);
}
template <typename T> T atc(const void* base, size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + off);
}

// ---------------------------------------------------------- preset
struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    int cbRet[16] = {};
    long long cbRetL[16] = {};
    int mallocNullAt = -1;
    int callocNullAt = -1;
    int reallocNullAt = -1;
    int openRet = -1;
    int glError[8] = {};
    const char* envVal[16] = {};
    int pthreadOnceRet = 0;
    int keyCreateRet = 0;
    unsigned keyCreateKey = 0xB2;
    void* specific = nullptr;
    int joinRet = 0;
    int mutexRet = 0;
    int condRet = 0;
    int sigRet = 0;
    int availSamples = 0;
    int openCaptureRet = 1;
    // stream fdread: byte stream + potongan maks per panggilan
    const unsigned char* stream = nullptr;
    size_t streamLen = 0;
    size_t streamPos = 0;
    size_t streamChunk = 0; // 0 = tak terbatas
    long long streamErrAt = -1; // panggilan ke- ini return -1
    // lseek callback: hasil berurutan
    long long lseekRet[8] = {};
    // fullread callback (buffered): hasil berurutan, -2 = isi pola
    long long fullreadRet[8] = {};
    int fullreadFill = 0;
    // head_read return
    int headReadRet = 0;
    unsigned long headReadVal = 0;
    long long skipRet = 0;
    long long tellRet = 0;
    int seekFrameRet = 0;
    // JNI
    int getEnvRet = 0;
    int jniIntField[8] = {};
    int jniStaticInt = 1;
    const unsigned char* jniBytes = nullptr;
    size_t jniBytesLen = 0;
    const char* assetText = nullptr;
    long assetLen = -1; // -1 = strlen(assetText)
    int assetNull = 0;
    const char* cfgLayout = nullptr;
};
Preset g_pre;
struct Counts {
    int cb = 0, malloc_ = 0, calloc_ = 0, realloc_ = 0, free_ = 0,
        log = 0, gl = 0, fdread = 0, lseek = 0, fullread = 0,
        math = 0, jni = 0;
};
Counts g_cnt;
std::function<void(int)> g_mutateHook;
void tryMutate(std::initializer_list<int> modes) {
    if (!g_pre.mutateMode || g_pre.mutated) return;
    for (int m : modes) {
        if (m == g_pre.mutateMode) {
            g_pre.mutated = true;
            bool saved = g_inRecorder;
            g_inRecorder = true;
            out("mutasi(mode=" + num(m) + ")");
            g_inRecorder = false;
            if (g_mutateHook) g_mutateHook(m);
            g_inRecorder = saved;
            return;
        }
    }
}
template <typename Fn> auto callClaim(Fn&& fn) -> decltype(fn()) {
    bool saved = g_inClaim;
    g_inClaim = true;
    auto r = fn();
    g_inClaim = saved;
    return r;
}
void callClaimVoid(const std::function<void()>& fn) {
    bool saved = g_inClaim;
    g_inClaim = true;
    fn();
    g_inClaim = saved;
}
bool recActive() { return g_inClaim && !g_inRecorder; }
void recOut(const std::string& s) {
    // Guard recorder membuat recActive() false saat
    // log dibangun; gerbang log adalah g_inClaim.
    if (!g_inClaim) return;
    bool saved = g_inRecorder;
    g_inRecorder = true;
    out(s);
    g_inRecorder = saved;
}


// Batch48 crash-guard library (pola coremath batch44-47):
// crash badan klaim di dalam script diubah jadi fail
// bernama skrip+sisi+signal+log terakhir, sisi lain dan
// skrip lain tetap jalan. Crash tetap fail (veto), hanya
// terlokalisasi -- 9 case library batch47 crash tanpa nama
// skrip (dsp/png batch2, alc/nvos/jpeg/android batch3,
// zlib_deflate/alc/nv batch4). Handler hanya terpasang
// selama script(); crash di luar armed (komparasi/teardown)
// dipulihkan ke default + re-raise agar record crash
// loader tetap valid.
sigjmp_buf g_crashJmp;
volatile sig_atomic_t g_crashArmed = 0;
volatile sig_atomic_t g_crashSig = 0;
void crashHandler(int sig) {
    if (g_crashArmed) {
        g_crashSig = sig;
        siglongjmp(g_crashJmp, sig);
    }
    signal(sig, SIG_DFL);
    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, sig);
    sigprocmask(SIG_UNBLOCK, &set, nullptr);
    raise(sig);
    _exit(128 + sig);
}
struct CrashGuard {
    static constexpr int kSigs[5] = {SIGSEGV, SIGBUS, SIGABRT,
                                     SIGILL, SIGFPE};
    struct sigaction old[5];
    CrashGuard() {
        struct sigaction sa {};
        sa.sa_handler = crashHandler;
        sigemptyset(&sa.sa_mask);
        for (int i = 0; i < 5; ++i)
            sigaction(kSigs[i], &sa, &old[i]);
    }
    ~CrashGuard() {
        g_crashArmed = 0;
        for (int i = 0; i < 5; ++i)
            sigaction(kSigs[i], &old[i], nullptr);
    }
};
template <typename Fn>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const std::vector<std::string>& absent,
            const std::string& what, Fn&& fn) {
    CrashGuard crashGuard;
    std::vector<std::string> logs[2];
    std::string crashInfo[2];
    for (int side = 0; side < 2; ++side) {
        g_side = side;
        g_out.clear();
        g_pre = Preset{};
        g_cnt = Counts{};
        g_mutateHook = nullptr;
        g_inClaim = false;
        g_inRecorder = false;
        resetSide(side);
        if (sigsetjmp(g_crashJmp, 1) == 0) {
            g_crashArmed = 1;
            fn(side);
            g_crashArmed = 0;
        } else {
            g_crashArmed = 0;
            g_inClaim = false;
            g_inRecorder = false;
            std::string last =
                g_out.empty() ? std::string("<belum ada log>")
                              : g_out.back();
            if (last.size() > 120) last.resize(120);
            crashInfo[side] =
                std::string(side == 0 ? "orig" : "rev") +
                " sig=" + num((long long)g_crashSig) +
                " sesudah " + last;
        }
        logs[side] = g_out;
    }
    if (!crashInfo[0].empty() || !crashInfo[1].empty()) {
        c.check(false,
                (what + " crash " +
                 (crashInfo[0].empty() ? std::string("-")
                                       : crashInfo[0]) +
                 " | " +
                 (crashInfo[1].empty() ? std::string("-")
                                       : crashInfo[1]))
                    .c_str());
        return;
    }
    if (logs[0] != logs[1]) {
        size_t i = 0;
        while (i < logs[0].size() && i < logs[1].size() &&
               logs[0][i] == logs[1][i])
            ++i;
        std::string msg =
            std::string(what) + " log beda @" + num((long long)i) +
            " orig=" + (i < logs[0].size() ? logs[0][i] : "<habis>") +
            " rev=" + (i < logs[1].size() ? logs[1][i] : "<habis>");
        c.check(false, msg.c_str());
        return;
    }
    std::string joined;
    for (const auto& line : logs[0]) joined += line + "\n";
    for (const auto& w : want)
        if (joined.find(w) == std::string::npos) {
            c.check(false, (std::string(what) +
                            " model hilang: " + w).c_str());
            return;
        }
    for (const auto& w : absent)
        if (joined.find(w) != std::string::npos) {
            c.check(false, (std::string(what) +
                            " model absen dilanggar: " + w).c_str());
            return;
        }
    c.check(true, what.c_str());
}

// ---------------------------------------------------------- GOT patch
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
    auto norm = [&](uintptr_t p) { return p >= base ? p : base + p; };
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
            const auto* rel = reinterpret_cast<const Elf64_Rela*>(
                ranges[r] + off);
            // Hanya slot GOT asli; ABS64 .data.rel.ro
            // (entri vtable/tabel fn-ptr + addend) bukan
            // slot GOT dan tidak di-patch (batch35).
            unsigned relType = ELF64_R_TYPE(rel->r_info);
            if (relType != R_AARCH64_JUMP_SLOT &&
                relType != R_AARCH64_GLOB_DAT)
                continue;
            unsigned sym = ELF64_R_SYM(rel->r_info);
            if (!sym) continue;
            const auto* s = reinterpret_cast<const Elf64_Sym*>(
                symtab + sym * sizeof(Elf64_Sym));
            const char* symName =
                reinterpret_cast<const char*>(strtab + s->st_name);
            if (std::strcmp(symName, name) == 0)
                slots.push_back(reinterpret_cast<void**>(
                    norm(rel->r_offset)));
        }
    }
    return slots;
}
uintptr_t dsoBase(void* fnPtr) {
    Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info)) return 0;
    return reinterpret_cast<uintptr_t>(info.dli_fbase);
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
bool patchSink(dt::Ctx& c, Sides& s, void* fnOrig, void* fnRev,
               std::initializer_list<const char*> aliases,
               void* value, bool requireOrig, bool requireRev,
               const char* what) {
    int found[2] = {0, 0};
    bool ok = true;
    void* fns[2] = {fnOrig, fnRev};
    for (const char* name : aliases) {
        for (int side = 0; side < 2; ++side) {
            const std::string names[2] = {
                name, std::string("rev_") + name};
            for (int ni = 0; ni < 2; ++ni) {
                const std::string& n = names[ni];
                for (void** slot :
                     findGotSlots(fns[side], n.c_str())) {
                    ++found[side];
                    bool dup = false;
                    for (auto& p : s.patches)
                        if (p.slot == slot) dup = true;
                    if (dup) continue;
                    s.patches.emplace_back();
                    if (!s.patches.back().apply(slot, value))
                        ok = false;
                    else if (ni == 0)
                        captureReal(name, side,
                                    s.patches.back().old);
                }
            }
        }
    }
    bool good = ok && (!requireOrig || found[0] >= 1) &&
                (!requireRev || found[1] >= 1);
    c.check(good, what);
    return good;
}
bool claimFn(dt::Ctx& c, const char* mangled, uintptr_t addr,
             void*& o, void*& r) {
    o = c.origFn(mangled);
    r = c.revFn(mangled);
    if (!o || !r) {
        c.check(false, mangled);
        return false;
    }
    if (!g_origBase) g_origBase = dsoBase(o);
    bool ok = g_origBase &&
              reinterpret_cast<uintptr_t>(o) == g_origBase + addr;
    c.check(ok, (std::string(mangled) + " alamat ledger").c_str());
    if (ok) registerNamed(o, r, mangled);
    return ok;
}
// Callee setup/direct-bl: jalan asli, tidak diklaim.
bool setupFn(dt::Ctx& c, const char* mangled, void*& o, void*& r) {
    o = c.origFn(mangled);
    r = c.revFn(mangled);
    bool ok = o && r;
    c.check(ok, (std::string("setup ") + mangled).c_str());
    if (ok) registerNamed(o, r, mangled);
    return ok;
}
struct GlobalSlot {
    void* p[2] = {nullptr, nullptr};
    size_t size = 0;
    std::vector<unsigned char> saved[2];
    void save() {
        for (int s = 0; s < 2; ++s) {
            saved[s].assign(
                static_cast<unsigned char*>(p[s]),
                static_cast<unsigned char*>(p[s]) + size);
        }
    }
    void restore() {
        for (int s = 0; s < 2; ++s)
            if (p[s] && saved[s].size() == size)
                std::memcpy(p[s], saved[s].data(), size);
    }
    template <typename T> T& v(int side) {
        return *static_cast<T*>(p[side]);
    }
};
struct GlobalGuard {
    std::vector<GlobalSlot*> slots;
    ~GlobalGuard() {
        for (auto* s : slots) s->restore();
    }
};
bool resolveGlobal(dt::Ctx& c, uintptr_t origAddr,
                   std::initializer_list<const char*> revNames,
                   size_t size, const char* name, GlobalSlot& g,
                   GlobalGuard& guard) {
    g.p[0] = reinterpret_cast<void*>(g_origBase + origAddr);
    g.p[1] = nullptr;
    for (const char* n : revNames) {
        g.p[1] = c.revNamedFn(n);
        if (g.p[1]) break;
    }
    g.size = size;
    bool ok = g_origBase && g.p[1] != nullptr;
    c.check(ok, (std::string("global ") + name).c_str());
    if (!ok) return false;
    g.save();
    guard.slots.push_back(&g);
    registerNamed(g.p[0], g.p[1], name);
    return true;
}

// ---------------------------------------------------------- perekam GOT
// Batch61 diagnostik png colormapped kind1 saja: batch60
// divergensi orig free(asing) vs rev malloc(n=8) @13 dan
// png-pre/pre2 cocok, jadi kandidat pointer pra-klaim tak
// membedakan. Untuk dua event itu saja (dan hanya saat
// flag ini menyala di cmappedScript kind1, yang sudah
// gagal) log ditambah rantai caller frame-pointer
// (simbol+offset via dladdr) agar call-site free/malloc
// terbaca di firstFail rerun. Kind lain tak berubah.
bool g_pngCallerDiag = false;
std::string callerChain(void* fp0) {
    std::string s = "@";
    uintptr_t fp = reinterpret_cast<uintptr_t>(fp0);
    for (int i = 0; i < 4 && fp; ++i) {
        if (fp & 0xf) break;
        uintptr_t prev = *reinterpret_cast<uintptr_t*>(fp);
        uintptr_t lr = *reinterpret_cast<uintptr_t*>(fp + 8);
        if (!lr) break;
        Dl_info info{};
        if (dladdr(reinterpret_cast<void*>(lr), &info) &&
            info.dli_sname) {
            if (i) s += "<";
            s += info.dli_sname;
            s += "+" + hex32((uint32_t)(
                     lr - reinterpret_cast<uintptr_t>(
                              info.dli_saddr)));
        } else {
            if (i) s += "<";
            s += "?";
        }
        if (prev <= fp || prev - fp > 0x10000) break;
        fp = prev;
    }
    return s;
}
void* rec_malloc(size_t n) {
    if (!recActive()) {
        // _Znwm/_Znam juga bisa dipasang ke
        // rec_malloc; operator new asli jadi
        // fallback allocator adapter.
        void* real = realFor("malloc");
        if (!real) real = realFor("_Znwm");
        if (!real) real = realFor("_Znam");
        if (real)
            return reinterpret_cast<
                decltype(&rec_malloc)>(real)(n);
    }
    RecGuard recGuard;
    int idx = g_cnt.malloc_++;
    void* r = (idx == g_pre.mallocNullAt) ? nullptr : heapAlloc(n);
    recOut("malloc(n=" + num((long long)n) + ")=" + ptrTag(r) +
           (g_pngCallerDiag && n == 8
                ? callerChain(__builtin_frame_address(0))
                : std::string()));
    tryMutate({900, 901});
    return r;
}
void* rec_calloc(size_t a, size_t b) {
    if (!recActive())
        if (void* real = realFor("calloc"))
            return reinterpret_cast<
                decltype(&rec_calloc)>(real)(a, b);
    RecGuard recGuard;
    int idx = g_cnt.calloc_++;
    void* r = (idx == g_pre.callocNullAt) ? nullptr : heapAlloc(a * b);
    if (r) std::memset(r, 0, a * b);
    recOut("calloc(a=" + num((long long)a) + ",b=" +
           num((long long)b) + ")=" + ptrTag(r));
    tryMutate({902, 903});
    return r;
}
void* rec_realloc(void* p, size_t n) {
    if (!recActive()) {
        if (isFabPtr(p)) return nullptr;
        if (void* real = realFor("realloc"))
            return reinterpret_cast<
                decltype(&rec_realloc)>(real)(
                p, n);
    }
    RecGuard recGuard;
    int idx = g_cnt.realloc_++;
    void* r = nullptr;
    if (idx != g_pre.reallocNullAt) {
        r = heapAlloc(n);
        if (r && p) std::memcpy(r, p, n < 0x400 ? n : 0x400);
    }
    recOut("realloc(p=" + ptrTag(p) + ",n=" + num((long long)n) +
           ")=" + ptrTag(r));
    tryMutate({904, 905});
    return r;
}
void rec_free(void* p) {
    if (!recActive()) {
        // Pointer fabrikasi klaim jangan
        // di-free asli (bocor seperti lama).
        if (!isFabPtr(p)) {
            void* real = realFor("free");
            if (!real) real = realFor("_ZdlPv");
            if (!real) real = realFor("_ZdaPv");
            if (real)
                reinterpret_cast<decltype(&rec_free)>(
                    real)(p);
        }
        return;
    }
    RecGuard recGuard;
    ++g_cnt.free_;
    recOut("free(" + ptrTag(p) + ")" +
           (g_pngCallerDiag && ptrTag(p) == "asing"
                ? callerChain(__builtin_frame_address(0))
                : std::string()));
    tryMutate({910, 911, 912});
}
char* rec_strdup(const char* s) {
    if (!recActive())
        if (void* real = realFor("strdup"))
            return reinterpret_cast<
                decltype(&rec_strdup)>(real)(s);
    RecGuard recGuard;
    char* r = nullptr;
    if (s) {
        size_t n = std::strlen(s) + 1;
        r = static_cast<char*>(heapAlloc(n));
        if (r) std::memcpy(r, s, n);
    }
    recOut("strdup(" + strTag(s) + ")=" + ptrTag(r));
    tryMutate({913});
    return r;
}
void* rec_memcpy(void* dst, const void* src, size_t n) {
    if (!recActive())
        if (void* real = realFor("memcpy"))
            return reinterpret_cast<
                decltype(&rec_memcpy)>(real)(dst, src, n);
    RecGuard recGuard;
    recOut("memcpy(dst=" + ptrTag(dst) + ",src=" + ptrTag(src) +
           ",n=" + num((long long)n) + ",srcHash=" +
           hashBytes(static_cast<const unsigned char*>(src), n) +
           ")");
    std::memcpy(dst, src, n);
    tryMutate({920});
    return dst;
}
void* rec_memset(void* dst, int v, size_t n) {
    if (!recActive())
        if (void* real = realFor("memset"))
            return reinterpret_cast<
                decltype(&rec_memset)>(real)(dst, v, n);
    RecGuard recGuard;
    recOut("memset(dst=" + ptrTag(dst) + ",v=" + num(v) +
           ",n=" + num((long long)n) + ")");
    std::memset(dst, v, n);
    tryMutate({921});
    return dst;
}
int rec_android_log(int prio, const char* tag, const char* fmt, ...) {
    // Variadic: di luar claim ditelan
    // (adapter tidak memakai sink ini;
    // diag adapter hilang, dinyatakan).
    if (!recActive()) return 0;
    RecGuard recGuard;
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    ++g_cnt.log;
    // Alamat mentah %p di pesan dinormalisasi kasar: ganti
    // rentetan hex panjang dengan tag.
    std::string msg = buf;
    for (size_t i = 0; i + 2 < msg.size(); ++i) {
        if (msg[i] == '0' && msg[i + 1] == 'x') {
            size_t j = i + 2;
            while (j < msg.size() &&
                   ((msg[j] >= '0' && msg[j] <= '9') ||
                    (msg[j] >= 'a' && msg[j] <= 'f')))
                ++j;
            if (j - i > 6) {
                msg.replace(i, j - i, "0xPTR");
                i += 5;
            }
        }
    }
    recOut("log(prio=" + num(prio) + ",tag=" + strTag(tag) +
           ",msg=" + strTag(msg.c_str()) + ")");
    tryMutate({930, 931});
    return 0;
}
const char* rec_getenv(const char* name) {
    if (!recActive())
        if (void* real = realFor("getenv"))
            return reinterpret_cast<
                decltype(&rec_getenv)>(real)(name);
    RecGuard recGuard;
    // Slot preset per nama agar urutan getenv orig/rev yang
    // beda tetap mendapat nilai yang sama.
    static const char* kNames[] = {
        "ALSOFT_LOGLEVEL", "ALSOFT_LOGFILE",
        "ALSOFT_TRAP_ALC_ERROR", "ALSOFT_TRAP_ERROR",
        "ALSOFT_DEFAULT_REVERB", "ALSOFT_DRIVERS",
        "ALSOFT_TRAP_AL_ERROR"};
    int idx = 15;
    for (int i = 0; i < 7; ++i)
        if (name && std::strcmp(name, kNames[i]) == 0) idx = i;
    ++g_cnt.cb;
    const char* r = g_pre.envVal[idx];
    recOut("getenv(" + strTag(name) + ")=" + strTag(r));
    tryMutate({932});
    return r;
}
int rec_strcasecmp(const char* a, const char* b) {
    if (!recActive())
        if (void* real = realFor("strcasecmp"))
            return reinterpret_cast<
                decltype(&rec_strcasecmp)>(real)(a, b);
    RecGuard recGuard;
    int r = 0;
    if (a && b) {
        size_t i = 0;
        while (a[i] && b[i]) {
            int ca = a[i], cb = b[i];
            if (ca >= 'A' && ca <= 'Z') ca += 32;
            if (cb >= 'A' && cb <= 'Z') cb += 32;
            if (ca != cb) { r = ca - cb; break; }
            ++i;
        }
        if (!r) r = (unsigned char)a[i] - (unsigned char)b[i];
    }
    recOut("strcasecmp(" + strTag(a) + "," + strTag(b) +
           ")=" + num(r));
    tryMutate({933});
    return r;
}
long rec_strtol(const char* s, char** end, int base) {
    if (!recActive())
        if (void* real = realFor("strtol"))
            return reinterpret_cast<
                decltype(&rec_strtol)>(real)(s, end, base);
    RecGuard recGuard;
    long r = s ? std::strtol(s, end, base) : 0;
    recOut("strtol(" + strTag(s) + ",base=" + num(base) +
           ")=" + num(r));
    tryMutate({934});
    return r;
}
int rec_pthread_once(void* once, void (*fn)()) {
    if (!recActive())
        if (void* real = realFor("pthread_once"))
            return reinterpret_cast<
                decltype(&rec_pthread_once)>(real)(once, fn);
    RecGuard recGuard;
    int r = g_pre.pthreadOnceRet;
    recOut("pthread_once(once=" + ptrTag(once) +
           ",fn=" + ptrTag(reinterpret_cast<void*>(fn)) +
           ")=" + num(r) + " [initconfig tidak dijalankan]");
    tryMutate({935, 936});
    return r;
}
int rec_pthread_key_create(unsigned* key, void (*dtor)(void*)) {
    if (!recActive())
        if (void* real = realFor("pthread_key_create"))
            return reinterpret_cast<
                decltype(&rec_pthread_key_create)>(real)(key, dtor);
    RecGuard recGuard;
    int r = g_pre.keyCreateRet;
    if (r == 0 && key) *key = g_pre.keyCreateKey;
    recOut("pthread_key_create(key=" + ptrTag(key) +
           ",dtor=" + ptrTag(reinterpret_cast<void*>(dtor)) +
           ")=" + num(r));
    tryMutate({937});
    return r;
}
void* rec_pthread_getspecific(unsigned key) {
    if (!recActive())
        if (void* real = realFor("pthread_getspecific"))
            return reinterpret_cast<
                decltype(&rec_pthread_getspecific)>(real)(key);
    RecGuard recGuard;
    void* r = g_pre.specific;
    recOut("pthread_getspecific(key=" + num(key) + ")=" + ptrTag(r));
    tryMutate({938});
    return r;
}
int rec_pthread_setspecific(unsigned key, const void* v) {
    if (!recActive())
        if (void* real = realFor("pthread_setspecific"))
            return reinterpret_cast<
                decltype(&rec_pthread_setspecific)>(real)(key, v);
    RecGuard recGuard;
    recOut("pthread_setspecific(key=" + num(key) +
           ",v=" + ptrTag(v) + ")=0");
    tryMutate({939});
    return 0;
}
int rec_mutex_lock(void* m) {
    if (!recActive())
        if (void* real = realFor("pthread_mutex_lock"))
            return reinterpret_cast<
                decltype(&rec_mutex_lock)>(real)(m);
    RecGuard recGuard;
    int r = g_pre.mutexRet;
    recOut("pthread_mutex_lock(" + ptrTag(m) + ")=" + num(r));
    tryMutate({940, 941});
    return r;
}
int rec_mutex_unlock(void* m) {
    if (!recActive())
        if (void* real = realFor("pthread_mutex_unlock"))
            return reinterpret_cast<
                decltype(&rec_mutex_unlock)>(real)(m);
    RecGuard recGuard;
    int r = g_pre.mutexRet;
    recOut("pthread_mutex_unlock(" + ptrTag(m) + ")=" + num(r));
    tryMutate({942});
    return r;
}
int rec_mutex_destroy(void* m) {
    if (!recActive())
        if (void* real = realFor("pthread_mutex_destroy"))
            return reinterpret_cast<
                decltype(&rec_mutex_destroy)>(real)(m);
    RecGuard recGuard;
    int r = g_pre.mutexRet;
    recOut("pthread_mutex_destroy(" + ptrTag(m) + ")=" + num(r));
    tryMutate({943});
    return r;
}
int rec_mutex_init(void* m, const void* attr) {
    if (!recActive())
        if (void* real = realFor("pthread_mutex_init"))
            return reinterpret_cast<
                decltype(&rec_mutex_init)>(real)(m, attr);
    RecGuard recGuard;
    int r = g_pre.mutexRet;
    recOut("pthread_mutex_init(" + ptrTag(m) + "," + ptrTag(attr) +
           ")=" + num(r));
    tryMutate({944});
    return r;
}
int rec_cond_broadcast(void* cond) {
    if (!recActive())
        if (void* real = realFor("pthread_cond_broadcast"))
            return reinterpret_cast<
                decltype(&rec_cond_broadcast)>(real)(cond);
    RecGuard recGuard;
    int r = g_pre.condRet;
    recOut("pthread_cond_broadcast(" + ptrTag(cond) + ")=" + num(r));
    tryMutate({945});
    return r;
}
int rec_cond_signal(void* cond) {
    if (!recActive())
        if (void* real = realFor("pthread_cond_signal"))
            return reinterpret_cast<
                decltype(&rec_cond_signal)>(real)(cond);
    RecGuard recGuard;
    int r = g_pre.condRet;
    recOut("pthread_cond_signal(" + ptrTag(cond) + ")=" + num(r));
    tryMutate({946});
    return r;
}
int rec_cond_destroy(void* cond) {
    if (!recActive())
        if (void* real = realFor("pthread_cond_destroy"))
            return reinterpret_cast<
                decltype(&rec_cond_destroy)>(real)(cond);
    RecGuard recGuard;
    int r = g_pre.condRet;
    recOut("pthread_cond_destroy(" + ptrTag(cond) + ")=" + num(r));
    tryMutate({947});
    return r;
}
int rec_pthread_join(uint64_t thread, void** retval) {
    if (!recActive())
        if (void* real = realFor("pthread_join"))
            return reinterpret_cast<
                decltype(&rec_pthread_join)>(real)(thread, retval);
    RecGuard recGuard;
    int r = g_pre.joinRet;
    recOut("pthread_join(thread=" + hex32((uint32_t)thread) +
           ",retval=" + ptrTag(retval) + ")=" + num(r));
    tryMutate({948, 949});
    return r;
}
int rec_raise(int sig) {
    RecGuard recGuard;
    recOut("raise(" + num(sig) + ")=0");
    tryMutate({950});
    return 0;
}
void rec_assert2(const char* file, int line, const char* func,
                 const char* expr) {
    RecGuard recGuard;
    (void)file; (void)line; (void)func;
    recOut("__assert2(expr=" + strTag(expr) + ")");
    tryMutate({951});
}
int rec_sigemptyset(void* set) {
    if (!recActive())
        if (void* real = realFor("sigemptyset"))
            return reinterpret_cast<
                decltype(&rec_sigemptyset)>(real)(set);
    RecGuard recGuard;
    int r = g_pre.sigRet;
    recOut("sigemptyset(" + ptrTag(set) + ")=" + num(r));
    if (set) std::memset(set, 0, 16);
    tryMutate({952});
    return r;
}
int rec_sigaction(int sig, const void* act, void* oldact) {
    if (!recActive())
        if (void* real = realFor("sigaction"))
            return reinterpret_cast<
                decltype(&rec_sigaction)>(real)(sig, act, oldact);
    RecGuard recGuard;
    int r = g_pre.sigRet;
    (void)act; // layout sigaction orig/rev beda, tidak dihash
    recOut("sigaction(sig=" + num(sig) +
           ",old=" + ptrTag(oldact) + ")=" + num(r));
    if (oldact) std::memset(oldact, 0, 32);
    tryMutate({953});
    return r;
}
int rec_open(const char* path, int flags, ...) {
    if (!recActive())
        if (void* real = realFor("open"))
            return reinterpret_cast<
                decltype(&rec_open)>(real)(path, flags);
    RecGuard recGuard;
    int r = g_pre.openRet;
    recOut("open(" + strTag(path) + ",flags=" + num(flags) +
           ")=" + num(r));
    tryMutate({954});
    return r;
}

// Batch54: FILE fabrikasi fopen recorder: posisi +
// isi deterministik untuk ftell/fseek/fread load_file
// (badan asli kedua sisi, lihat case_batch3_nvos).
long g_fabFilePos = 0;
const char kFabFileBody[] =
    "void main() { gl_FragColor = vec4(1.0); }";
void* rec_fopen(const char* path, const char* mode) {
    if (!recActive())
        if (void* real = realFor("fopen"))
            return reinterpret_cast<
                decltype(&rec_fopen)>(real)(path, mode);
    RecGuard recGuard;
    // Preset deterministik: cbRetL[0] = jumlah fopen awal yang
    // gagal; sesudah itu FILE fabrikasi arena heap.
    int idx = g_cnt.cb++;
    void* r = idx < g_pre.cbRetL[0] ? nullptr : heapAlloc(64);
    if (r) g_fabFilePos = 0;
    recOut("fopen(path=" + strTag(path) + ",mode=" + strTag(mode) +
           ")=" + ptrTag(r));
    tryMutate({1310});
    return r;
}
int rec_fclose(void* f) {
    if (!recActive())
        if (void* real = realFor("fclose"))
            return reinterpret_cast<
                decltype(&rec_fclose)>(real)(f);
    RecGuard recGuard;
    // Batch54: FILE fabrikasi jangan di-fclose asli
    // (pola fflush batch49); load_file menutupnya.
    int r = !f ? -1
               : isFabPtr(f)
                     ? 0
                     : std::fclose(static_cast<FILE*>(f));
    recOut("fclose()=" + num(r));
    tryMutate({1311});
    return r;
}
long rec_ftell(void* f) {
    if (!recActive())
        if (void* real = realFor("ftell"))
            return reinterpret_cast<decltype(&rec_ftell)>(
                real)(f);
    RecGuard recGuard;
    long r = isFabPtr(f) ? g_fabFilePos : std::ftell((FILE*)f);
    recOut("ftell()=" + num(r));
    tryMutate({1316});
    return r;
}
int rec_fseek(void* f, long off, int whence) {
    if (!recActive())
        if (void* real = realFor("fseek"))
            return reinterpret_cast<decltype(&rec_fseek)>(
                real)(f, off, whence);
    RecGuard recGuard;
    int r = 0;
    if (isFabPtr(f)) {
        long len = (long)std::strlen(kFabFileBody);
        g_fabFilePos = whence == SEEK_END
                           ? len + off
                           : whence == SEEK_CUR
                                 ? g_fabFilePos + off
                                 : off;
    } else {
        r = std::fseek((FILE*)f, off, whence);
    }
    recOut("fseek(off=" + num(off) +
           ",whence=" + num(whence) + ")=" + num(r));
    tryMutate({1317});
    return r;
}
size_t rec_fread(void* buf, size_t sz, size_t n, void* f) {
    if (!recActive())
        if (void* real = realFor("fread"))
            return reinterpret_cast<decltype(&rec_fread)>(
                real)(buf, sz, n, f);
    RecGuard recGuard;
    size_t r = 0;
    if (isFabPtr(f)) {
        long len = (long)std::strlen(kFabFileBody);
        size_t want = sz * n;
        size_t avail = g_fabFilePos < len
                           ? (size_t)(len - g_fabFilePos)
                           : 0;
        size_t got = want < avail ? want : avail;
        if (got && buf)
            std::memcpy(buf, kFabFileBody + g_fabFilePos, got);
        g_fabFilePos += (long)got;
        r = sz ? got / sz : 0;
    } else {
        r = std::fread(buf, sz, n, (FILE*)f);
    }
    recOut("fread(sz=" + num((long long)sz) +
           ",n=" + num((long long)n) + ")=" +
           num((long long)r));
    tryMutate({1318});
    return r;
}
int rec_fputs(const char* str, void* f) {
    if (!recActive())
        if (void* real = realFor("fputs"))
            return reinterpret_cast<
                decltype(&rec_fputs)>(real)(str, f);
    RecGuard recGuard;
    // Batch49: al_print menulis ke LogFile; kind LOGFILE
    // fopen recorder memberi FILE fabrikasi -- fputs asli
    // ke pointer itu abort. Rekam teksnya, jangan tulis.
    recOut("fputs(" + strTag(str) + ",file=" + ptrTag(f) + ")");
    tryMutate({1315});
    return 0;
}
int rec_fflush(void* f) {
    if (!recActive())
        if (void* real = realFor("fflush"))
            return reinterpret_cast<
                decltype(&rec_fflush)>(real)(f);
    RecGuard recGuard;
    // Batch49: FILE fabrikasi (fopen recorder) jangan
    // di-fflush asli -- abort. stderr/FILE asli tetap.
    int r = isFabPtr(f) ? 0
                        : std::fflush(static_cast<FILE*>(f));
    recOut("fflush()=" + num(r));
    tryMutate({1312});
    return r;
}
int rec_ferror(void* f) {
    if (!recActive())
        if (void* real = realFor("ferror"))
            return reinterpret_cast<
                decltype(&rec_ferror)>(real)(f);
    RecGuard recGuard;
    int r = f && !isFabPtr(f)
                ? std::ferror(static_cast<FILE*>(f))
                : 0;
    recOut("ferror()=" + num(r));
    tryMutate({1313});
    return r;
}
int rec_remove(const char* path) {
    if (!recActive())
        if (void* real = realFor("remove"))
            return reinterpret_cast<
                decltype(&rec_remove)>(real)(path);
    RecGuard recGuard;
    int r = std::remove(path);
    recOut("remove(path=" + strTag(path) + ")=" + num(r));
    tryMutate({1314});
    return r;
}
int rec_fprintf(void* stream, const char* fmt, ...) {
    // Variadic: di luar claim ditelan
    // (adapter tidak memakai sink ini;
    // diag adapter hilang, dinyatakan).
    if (!recActive()) return 0;
    RecGuard recGuard;
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    int r = std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    recOut("fprintf(stream=" + ptrTag(stream) +
           ",msg=" + strTag(buf) + ")=" + num(r));
    tryMutate({955});
    return r;
}
size_t rec_fwrite(const void* p, size_t sz, size_t n, void* stream) {
    if (!recActive())
        if (void* real = realFor("fwrite"))
            return reinterpret_cast<
                decltype(&rec_fwrite)>(real)(p, sz, n, stream);
    RecGuard recGuard;
    recOut("fwrite(p=" + ptrTag(p) + ",sz=" + num((long long)sz) +
           ",n=" + num((long long)n) +
           ",stream=" + ptrTag(stream) + ",hash=" +
           hashBytes(static_cast<const unsigned char*>(p),
                     sz * n < 256 ? sz * n : 256) +
           ")=" + num((long long)n));
    tryMutate({956});
    return n;
}
char* rec_strerror(int e) {
    if (!recActive())
        if (void* real = realFor("strerror"))
            return reinterpret_cast<
                decltype(&rec_strerror)>(real)(e);
    RecGuard recGuard;
    static char buf[64];
    std::snprintf(buf, sizeof buf, "errno%d", e);
    recOut("strerror(" + num(e) + ")=" + strTag(buf));
    tryMutate({957});
    return buf;
}
// math: hasil asli, argumen/hasil bit float
float mathRec(const char* name, float x, float r) {
    RecGuard recGuard;
    ++g_cnt.math;
    uint32_t xb, rb;
    std::memcpy(&xb, &x, 4);
    std::memcpy(&rb, &r, 4);
    recOut(std::string(name) + "(x=" + hex32(xb) + ")=" + hex32(rb));
    tryMutate({960, 961, 962});
    return r;
}
// Batch54: hasil math lewat realFor (slot GOT lama),
// BUKAN std::cos/pow/... Adapter hidup di DSO rev yang
// sama, jadi std::cos(float) memanggil GOT cosf yang
// sudah di-patch ke rec_cosf sendiri -> rekursi tak
// berujung, crash sig11 kedua sisi sebelum log pertama
// (batch53 dsp ReverbUpdate verb; host rev aman).
float mathReal1(const char* name, float x) {
    if (void* real = realFor(name))
        return reinterpret_cast<float (*)(float)>(real)(x);
    return 0.0f;
}
float mathReal2(const char* name, float x, float y) {
    if (void* real = realFor(name))
        return reinterpret_cast<float (*)(float, float)>(
            real)(x, y);
    return 0.0f;
}
float rec_cosf(float x) {
    return mathRec("cosf", x, mathReal1("cosf", x));
}
float rec_sinf(float x) {
    return mathRec("sinf", x, mathReal1("sinf", x));
}
float rec_log10f(float x) {
    RecGuard recGuard;
    return mathRec("log10f", x, mathReal1("log10f", x));
}
float rec_powf(float x, float y) {
    RecGuard recGuard;
    float r = mathReal2("powf", x, y);
    ++g_cnt.math;
    uint32_t xb, yb, rb;
    std::memcpy(&xb, &x, 4);
    std::memcpy(&yb, &y, 4);
    std::memcpy(&rb, &r, 4);
    recOut("powf(x=" + hex32(xb) + ",y=" + hex32(yb) + ")=" +
           hex32(rb));
    tryMutate({963});
    return r;
}
float rec_atan2f(float y, float x) {
    RecGuard recGuard;
    float r = mathReal2("atan2f", y, x);
    ++g_cnt.math;
    uint32_t yb, xb, rb;
    std::memcpy(&yb, &y, 4);
    std::memcpy(&xb, &x, 4);
    std::memcpy(&rb, &r, 4);
    recOut("atan2f(y=" + hex32(yb) + ",x=" + hex32(xb) + ")=" +
           hex32(rb));
    tryMutate({964});
    return r;
}
float rec_sqrtf(float x) {
    return mathRec("sqrtf", x, mathReal1("sqrtf", x));
}
// GL
unsigned rec_glGetError() {
    RecGuard recGuard;
    int idx = g_cnt.gl++;
    unsigned r = (unsigned)g_pre.glError[idx < 8 ? idx : 7];
    recOut("glGetError()=" + num(r));
    tryMutate({965});
    return r;
}
void rec_glGenTextures(int n, unsigned* tex) {
    RecGuard recGuard;
    recOut("glGenTextures(n=" + num(n) + ",tex=" + ptrTag(tex) + ")");
    if (tex && n > 0) tex[0] = 0xB200 + (unsigned)g_cnt.gl;
    ++g_cnt.gl;
    tryMutate({966});
}
void rec_glBindTexture(unsigned target, unsigned tex) {
    RecGuard recGuard;
    recOut("glBindTexture(target=" + hex32(target) +
           ",tex=" + num(tex) + ")");
    tryMutate({967});
}
void rec_glCompressedTexImage2D(unsigned target, int level,
                                unsigned ifmt, int w, int h,
                                int border, int size,
                                const void* data) {
    RecGuard recGuard;
    recOut("glCompressedTexImage2D(target=" + hex32(target) +
           ",level=" + num(level) + ",ifmt=" + hex32(ifmt) +
           ",w=" + num(w) + ",h=" + num(h) +
           ",border=" + num(border) + ",size=" + num(size) +
           ",data=" + ptrTag(data) + ",hash=" +
           (data && size > 0
                ? hashBytes(static_cast<const unsigned char*>(data),
                            size < 512 ? (size_t)size : 512)
                : std::string("-")) +
           ")");
    tryMutate({968});
}
void rec_glTexImage2D(unsigned target, int level, int ifmt, int w,
                      int h, int border, unsigned fmt,
                      unsigned type, const void* data) {
    RecGuard recGuard;
    long long bytes = (long long)w * h * 4;
    recOut("glTexImage2D(target=" + hex32(target) +
           ",level=" + num(level) + ",ifmt=" + num(ifmt) +
           ",w=" + num(w) + ",h=" + num(h) +
           ",border=" + num(border) + ",fmt=" + hex32(fmt) +
           ",type=" + hex32(type) + ",data=" + ptrTag(data) +
           ",hash=" +
           (data && bytes > 0
                ? hashBytes(static_cast<const unsigned char*>(data),
                            bytes < 512 ? (size_t)bytes : 512)
                : std::string("-")) +
           ")");
    tryMutate({969});
}
void rec_glTexParameterf(unsigned target, unsigned pname, float v) {
    RecGuard recGuard;
    uint32_t vb;
    std::memcpy(&vb, &v, 4);
    recOut("glTexParameterf(target=" + hex32(target) +
           ",pname=" + hex32(pname) + ",v=" + hex32(vb) + ")");
    tryMutate({970});
}
// AAsset
void* g_assetTag[2] = {nullptr, nullptr};
void* g_managerTag[2] = {nullptr, nullptr};
void* rec_AAssetManager_fromJava(void* env, void* obj) {
    RecGuard recGuard;
    recOut("AAssetManager_fromJava(env=" + ptrTag(env) +
           ",obj=" + ptrTag(obj) + ")=" +
           ptrTag(g_managerTag[g_side]));
    tryMutate({971});
    return g_managerTag[g_side];
}
void* rec_AAssetManager_open(void* mgr, const char* name, int mode) {
    RecGuard recGuard;
    void* r = g_pre.assetNull ? nullptr : g_assetTag[g_side];
    recOut("AAssetManager_open(mgr=" + ptrTag(mgr) +
           ",name=" + strTag(name) + ",mode=" + num(mode) +
           ")=" + ptrTag(r));
    tryMutate({972});
    return r;
}
long assetLen() {
    if (g_pre.assetLen >= 0) return g_pre.assetLen;
    return g_pre.assetText ? (long)std::strlen(g_pre.assetText) : 0;
}
long rec_AAsset_getLength(void* a) {
    RecGuard recGuard;
    long r = assetLen();
    recOut("AAsset_getLength(" + ptrTag(a) + ")=" + num(r));
    tryMutate({973});
    return r;
}
long rec_AAsset_getRemainingLength(void* a) {
    RecGuard recGuard;
    long r = assetLen() - (long)g_pre.streamPos;
    recOut("AAsset_getRemainingLength(" + ptrTag(a) + ")=" + num(r));
    tryMutate({974});
    return r;
}
int rec_AAsset_read(void* a, void* buf, size_t n) {
    RecGuard recGuard;
    size_t avail = 0;
    if (g_pre.assetText && g_pre.streamPos < (size_t)assetLen())
        avail = (size_t)assetLen() - g_pre.streamPos;
    size_t got = n < avail ? n : avail;
    if (got && buf)
        std::memcpy(buf, g_pre.assetText + g_pre.streamPos, got);
    g_pre.streamPos += got;
    recOut("AAsset_read(a=" + ptrTag(a) + ",buf=" + ptrTag(buf) +
           ",n=" + num((long long)n) + ")=" + num((long long)got));
    tryMutate({975});
    return (int)got;
}
const char* rec_cfgLayout(const char* key) {
    RecGuard recGuard;
    recOut("L38ConfigLayoutValue(" + strTag(key) + ")=" +
           strTag(g_pre.cfgLayout));
    tryMutate({976});
    return g_pre.cfgLayout;
}

// ---------------------------------------------------------- trio
// ---------------------------------------------------------- perekam batch3
int rec_usleep(unsigned us) {
    if (!recActive())
        if (void* real = realFor("usleep"))
            return reinterpret_cast<
                decltype(&rec_usleep)>(real)(us);
    RecGuard recGuard;
    recOut("usleep(" + num(us) + ")=0");
    tryMutate({1200});
    return 0;
}
int rec_mkdir(const char* path, unsigned mode) {
    if (!recActive())
        if (void* real = realFor("mkdir"))
            return reinterpret_cast<
                decltype(&rec_mkdir)>(real)(path, mode);
    RecGuard recGuard;
    int r = g_pre.cbRet[0];
    recOut("mkdir(" + strTag(path) + ",mode=" + num(mode) +
           ")=" + num(r));
    tryMutate({1201});
    return r;
}
char* rec_strcasestr(const char* hay, const char* needle) {
    if (!recActive())
        if (void* real = realFor("strcasestr"))
            return reinterpret_cast<
                decltype(&rec_strcasestr)>(real)(hay, needle);
    RecGuard recGuard;
    char* r = nullptr;
    if (hay && needle) {
        size_t hn = std::strlen(hay), nn = std::strlen(needle);
        for (size_t i = 0; i + nn <= hn && !r; ++i) {
            size_t j = 0;
            while (j < nn) {
                int a = (unsigned char)hay[i + j];
                int b = (unsigned char)needle[j];
                if (a >= 'A' && a <= 'Z') a += 32;
                if (b >= 'A' && b <= 'Z') b += 32;
                if (a != b) break;
                ++j;
            }
            if (j == nn) r = const_cast<char*>(hay + i);
        }
    }
    recOut("strcasestr(" + strTag(hay) + "," + strTag(needle) +
           ")=" + (r ? num((long long)(r - hay)) : "NULL"));
    tryMutate({1202});
    return r;
}
double rec_strtod(const char* s, char** end) {
    if (!recActive())
        if (void* real = realFor("strtod"))
            return reinterpret_cast<
                decltype(&rec_strtod)>(real)(s, end);
    RecGuard recGuard;
    double r = s ? std::strtod(s, end) : 0;
    char b[64];
    std::snprintf(b, sizeof b, "%.9g", r);
    recOut("strtod(" + strTag(s) + ")=" + b);
    tryMutate({1203});
    return r;
}
int rec_cond_wait(void* cond, void* mutex) {
    if (!recActive())
        if (void* real = realFor("pthread_cond_wait"))
            return reinterpret_cast<
                decltype(&rec_cond_wait)>(real)(cond, mutex);
    RecGuard recGuard;
    int r = g_pre.condRet;
    recOut("pthread_cond_wait(cond=" + ptrTag(cond) +
           ",mutex=" + ptrTag(mutex) + ")=" + num(r));
    tryMutate({1204});
    return r;
}
// GL shader/program sink (nv_load_program)
const unsigned char* rec_glGetString(unsigned name) {
    RecGuard recGuard;
    static const unsigned char* ext =
        (const unsigned char*)"GL_OES_texture_3D GL_EXT_fab";
    const unsigned char* r = g_pre.cbRet[1] ? nullptr : ext;
    recOut("glGetString(name=" + hex32(name) + ")=" +
           (r ? strTag((const char*)r) : "NULL"));
    tryMutate({1210});
    return r;
}
unsigned rec_glCreateShader(unsigned type) {
    RecGuard recGuard;
    unsigned r = 0x51 + (unsigned)g_cnt.gl++;
    if (g_pre.cbRet[2] && g_cnt.gl == 1) r = 0;
    recOut("glCreateShader(type=" + hex32(type) + ")=" + num(r));
    tryMutate({1211});
    return r;
}
unsigned rec_glCreateProgram() {
    RecGuard recGuard;
    unsigned r = 0x71 + (unsigned)g_cnt.gl++;
    recOut("glCreateProgram()=" + num(r));
    tryMutate({1212});
    return r;
}
void rec_glAttachShader(unsigned prog, unsigned shader) {
    RecGuard recGuard;
    recOut("glAttachShader(prog=" + num(prog) +
           ",shader=" + num(shader) + ")");
    tryMutate({1213});
}
void rec_glShaderSource(unsigned shader, int count,
                        const char* const* strings,
                        const int* lengths) {
    RecGuard recGuard;
    std::string s = "glShaderSource(shader=" + num(shader) +
                    ",count=" + num(count) + ")[";
    for (int i = 0; i < count; ++i) {
        if (lengths && lengths[i] >= 0)
            s += "len" + num(lengths[i]) + ":" +
                 hashBytes((const unsigned char*)strings[i],
                           (size_t)lengths[i]) + ";";
        else
            s += strTag(strings[i]) + ";";
    }
    s += "]";
    recOut(s);
    tryMutate({1214});
}
void rec_glCompileShader(unsigned shader) {
    RecGuard recGuard;
    recOut("glCompileShader(shader=" + num(shader) + ")");
    tryMutate({1215});
}
void rec_glGetShaderiv(unsigned shader, unsigned pname, int* outv) {
    RecGuard recGuard;
    int v = g_pre.cbRet[3]; // compile status preset
    if (outv) *outv = v;
    recOut("glGetShaderiv(shader=" + num(shader) +
           ",pname=" + hex32(pname) + ")=" + num(v));
    tryMutate({1216});
}
void rec_glGetShaderInfoLog(unsigned shader, int maxLen, int* len,
                            char* log) {
    RecGuard recGuard;
    const char* msg = "fab shader log";
    int n = (int)std::strlen(msg);
    if (log && maxLen > 0) {
        int c = n < maxLen - 1 ? n : maxLen - 1;
        std::memcpy(log, msg, (size_t)c);
        log[c] = 0;
    }
    if (len) *len = n;
    recOut("glGetShaderInfoLog(shader=" + num(shader) +
           ",maxLen=" + num(maxLen) + ")=" + strTag(msg));
    tryMutate({1217});
}
void rec_glLinkProgram(unsigned prog) {
    RecGuard recGuard;
    recOut("glLinkProgram(prog=" + num(prog) + ")");
    tryMutate({1218});
}
void rec_glGetProgramiv(unsigned prog, unsigned pname, int* outv) {
    RecGuard recGuard;
    int v = g_pre.cbRet[4]; // link status preset
    if (outv) *outv = v;
    recOut("glGetProgramiv(prog=" + num(prog) +
           ",pname=" + hex32(pname) + ")=" + num(v));
    tryMutate({1219});
}
void rec_glGetProgramInfoLog(unsigned prog, int maxLen, int* len,
                             char* log) {
    RecGuard recGuard;
    const char* msg = "fab program log";
    int n = (int)std::strlen(msg);
    if (log && maxLen > 0) {
        int c = n < maxLen - 1 ? n : maxLen - 1;
        std::memcpy(log, msg, (size_t)c);
        log[c] = 0;
    }
    if (len) *len = n;
    recOut("glGetProgramInfoLog(prog=" + num(prog) +
           ",maxLen=" + num(maxLen) + ")=" + strTag(msg));
    tryMutate({1220});
}
// JNI vtable fabrikasi perekam (android backend)
Fab* g_jniFab = nullptr;
void* jniTag() {
    RecGuard recGuard;
    return g_jniFab ? g_jniFab->zeroObj(16) : nullptr; }
int jniAttach(void* vm, void** env, void* args) {
    RecGuard recGuard;
    (void)args;
    int r = g_pre.cbRet[5];
    if (env) *env = g_pre.specific;
    recOut("VM.AttachCurrentThread(vm=" + ptrTag(vm) + ")=" + num(r));
    tryMutate({1230});
    return r;
}
int jniDetach(void* vm) {
    RecGuard recGuard;
    recOut("VM.DetachCurrentThread(vm=" + ptrTag(vm) + ")=0");
    tryMutate({1231});
    return 0;
}
void* jniFindClass(void* env, const char* name) {
    RecGuard recGuard;
    void* r = g_pre.cbRet[6] ? nullptr : jniTag();
    recOut("JNI.FindClass(env=" + ptrTag(env) +
           ",name=" + strTag(name) + ")=" + ptrTag(r));
    tryMutate({1232});
    return r;
}
int jniPushLocalFrame(void* env, int cap) {
    RecGuard recGuard;
    recOut("JNI.PushLocalFrame(env=" + ptrTag(env) +
           ",cap=" + num(cap) + ")=0");
    tryMutate({1233});
    return 0;
}
void* jniPopLocalFrame(void* env, void* result) {
    RecGuard recGuard;
    recOut("JNI.PopLocalFrame(env=" + ptrTag(env) +
           ",result=" + ptrTag(result) + ")");
    tryMutate({1234});
    return result;
}
void* jniNewGlobalRef(void* env, void* obj) {
    RecGuard recGuard;
    void* r = jniTag();
    recOut("JNI.NewGlobalRef(env=" + ptrTag(env) +
           ",obj=" + ptrTag(obj) + ")=" + ptrTag(r));
    tryMutate({1235});
    return r;
}
void jniDeleteGlobalRef(void* env, void* obj) {
    RecGuard recGuard;
    recOut("JNI.DeleteGlobalRef(env=" + ptrTag(env) +
           ",obj=" + ptrTag(obj) + ")");
    tryMutate({1236});
}
void* jniNewObject(void* env, void* cls, void* mid, ...) {
    RecGuard recGuard;
    void* r = g_pre.cbRet[7] ? nullptr : jniTag();
    recOut("JNI.NewObject(env=" + ptrTag(env) +
           ",cls=" + ptrTag(cls) + ",mid=" + ptrTag(mid) +
           ")=" + ptrTag(r));
    tryMutate({1237});
    return r;
}
void* jniGetMethodID(void* env, void* cls, const char* name,
                     const char* sig) {
    RecGuard recGuard;
    void* r = jniTag();
    recOut("JNI.GetMethodID(env=" + ptrTag(env) +
           ",cls=" + ptrTag(cls) + ",name=" + strTag(name) +
           ",sig=" + strTag(sig) + ")=" + ptrTag(r));
    tryMutate({1238});
    return r;
}
void* jniGetStaticMethodID(void* env, void* cls, const char* name,
                           const char* sig) {
    RecGuard recGuard;
    void* r = jniTag();
    recOut("JNI.GetStaticMethodID(env=" + ptrTag(env) +
           ",cls=" + ptrTag(cls) + ",name=" + strTag(name) +
           ",sig=" + strTag(sig) + ")=" + ptrTag(r));
    tryMutate({1239});
    return r;
}
int jniCallIntMethod(void* env, void* obj, void* mid, ...) {
    RecGuard recGuard;
    int r = g_pre.cbRet[8];
    recOut("JNI.CallIntMethod(env=" + ptrTag(env) +
           ",obj=" + ptrTag(obj) + ",mid=" + ptrTag(mid) +
           ")=" + num(r));
    tryMutate({1240});
    return r;
}
void jniCallVoidMethod(void* env, void* obj, void* mid, ...) {
    RecGuard recGuard;
    recOut("JNI.CallVoidMethod(env=" + ptrTag(env) +
           ",obj=" + ptrTag(obj) + ",mid=" + ptrTag(mid) + ")");
    tryMutate({1241});
}
int jniCallStaticIntMethod(void* env, void* cls, void* mid, ...) {
    RecGuard recGuard;
    int r = g_pre.cbRet[9]; // getMinBufferSize preset
    recOut("JNI.CallStaticIntMethod(env=" + ptrTag(env) +
           ",cls=" + ptrTag(cls) + ",mid=" + ptrTag(mid) +
           ")=" + num(r));
    tryMutate({1242});
    return r;
}
void* jniNewByteArray(void* env, int len) {
    RecGuard recGuard;
    void* r = jniTag();
    recOut("JNI.NewByteArray(env=" + ptrTag(env) +
           ",len=" + num(len) + ")=" + ptrTag(r));
    tryMutate({1243});
    return r;
}
signed char* jniGetByteArrayElements(void* env, void* obj,
                                     unsigned char* isCopy) {
    RecGuard recGuard;
    signed char* r = g_jniFab
        ? (signed char*)g_jniFab->bytes(8192, true) : nullptr;
    recOut("JNI.GetByteArrayElements(env=" + ptrTag(env) +
           ",obj=" + ptrTag(obj) + ",isCopy=" + ptrTag(isCopy) +
           ")=" + ptrTag(r));
    tryMutate({1244});
    return r;
}
void jniReleaseByteArrayElements(void* env, void* obj,
                                 signed char* bytes, int mode) {
    RecGuard recGuard;
    recOut("JNI.ReleaseByteArrayElements(env=" + ptrTag(env) +
           ",obj=" + ptrTag(obj) + ",bytes=" + ptrTag(bytes) +
           ",mode=" + num(mode) + ",hash=" +
           (bytes ? hashBytes((unsigned char*)bytes, 256)
                  : std::string("-")) + ")");
    tryMutate({1245});
}
void* makeJniEnv(Fab& fab) {
    void** table = fab.obj<void*>(234);
    for (int i = 0; i < 234; ++i) table[i] = nullptr;
    table[6] = (void*)jniFindClass;
    table[19] = (void*)jniPushLocalFrame;
    table[20] = (void*)jniPopLocalFrame;
    table[21] = (void*)jniNewGlobalRef;
    table[22] = (void*)jniDeleteGlobalRef;
    table[28] = (void*)jniNewObject;
    table[33] = (void*)jniGetMethodID;
    table[79] = (void*)jniCallIntMethod;
    table[91] = (void*)jniCallVoidMethod;
    table[113] = (void*)jniGetStaticMethodID;
    table[129] = (void*)jniCallStaticIntMethod;
    table[176] = (void*)jniNewByteArray;
    table[222] = (void*)jniGetByteArrayElements;
    table[223] = (void*)jniReleaseByteArrayElements;
    void** env = fab.obj<void*>(1);
    env[0] = table;
    return env;
}
void* makeJniVm(Fab& fab) {
    void** table = fab.obj<void*>(8);
    for (int i = 0; i < 8; ++i) table[i] = nullptr;
    table[4] = (void*)jniAttach;
    table[5] = (void*)jniDetach;
    void** vm = fab.obj<void*>(1);
    vm[0] = table;
    return vm;
}
std::string doubleDump(const double* p, size_t n) {
    double sum = 0, sq = 0;
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; ++i) {
        sum += p[i];
        sq += p[i] * p[i];
        long long q = std::llround(p[i] * 100000.0);
        h ^= (uint64_t)(q + 0x9e3779b97f4a7c15ull);
        h *= 1099511628211ull;
    }
    char b[192];
    std::snprintf(b, sizeof b,
                  "n=%zu sum=%.9g sq=%.9g qh=%016llx head=%.7g,%.7g",
                  n, sum, sq, (unsigned long long)h,
                  n ? p[0] : 0, n > 1 ? p[1] : 0);
    return b;
}

// ---------------------------------------------------------- png read
uint32_t crc32png(const unsigned char* data, size_t n,
                  uint32_t crc = 0xffffffffu) {
    for (size_t i = 0; i < n; ++i) {
        crc ^= data[i];
        for (int k = 0; k < 8; ++k)
            crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1u)));
    }
    return crc;
}
std::vector<unsigned char> makePng(int w, int h, int bitDepth,
                                   int colorType,
                                   const unsigned char* raw,
                                   size_t rawLen,
                                   const unsigned char* plte = nullptr,
                                   size_t plteLen = 0,
                                   const unsigned char* trns = nullptr,
                                   size_t trnsLen = 0) {
    std::vector<unsigned char> out = {137, 80, 78, 71,
                                      13,  10, 26, 10};
    auto chunk = [&](const char* type, const unsigned char* data,
                     size_t n) {
        out.push_back((unsigned char)(n >> 24));
        out.push_back((unsigned char)(n >> 16));
        out.push_back((unsigned char)(n >> 8));
        out.push_back((unsigned char)n);
        size_t start = out.size();
        out.insert(out.end(), type, type + 4);
        if (n) out.insert(out.end(), data, data + n);
        uint32_t crc = crc32png(out.data() + start, 4 + n) ^
                       0xffffffffu;
        out.push_back((unsigned char)(crc >> 24));
        out.push_back((unsigned char)(crc >> 16));
        out.push_back((unsigned char)(crc >> 8));
        out.push_back((unsigned char)crc);
    };
    unsigned char ihdr[13] = {};
    ihdr[0] = (unsigned char)(w >> 24);
    ihdr[1] = (unsigned char)(w >> 16);
    ihdr[2] = (unsigned char)(w >> 8);
    ihdr[3] = (unsigned char)w;
    ihdr[4] = (unsigned char)(h >> 24);
    ihdr[5] = (unsigned char)(h >> 16);
    ihdr[6] = (unsigned char)(h >> 8);
    ihdr[7] = (unsigned char)h;
    ihdr[8] = (unsigned char)bitDepth;
    ihdr[9] = (unsigned char)colorType;
    chunk("IHDR", ihdr, 13);
    if (plte) chunk("PLTE", plte, plteLen);
    if (trns) chunk("tRNS", trns, trnsLen);
    std::vector<unsigned char> z = {0x78, 0x01, 0x01};
    z.push_back((unsigned char)(rawLen & 0xff));
    z.push_back((unsigned char)((rawLen >> 8) & 0xff));
    unsigned nlen = (~(unsigned)rawLen) & 0xffff;
    z.push_back((unsigned char)(nlen & 0xff));
    z.push_back((unsigned char)((nlen >> 8) & 0xff));
    z.insert(z.end(), raw, raw + rawLen);
    uint32_t a = 1, b = 0;
    for (size_t i = 0; i < rawLen; ++i) {
        a = (a + raw[i]) % 65521;
        b = (b + a) % 65521;
    }
    uint32_t adler = (b << 16) | a;
    z.push_back((unsigned char)(adler >> 24));
    z.push_back((unsigned char)(adler >> 16));
    z.push_back((unsigned char)(adler >> 8));
    z.push_back((unsigned char)adler);
    chunk("IDAT", z.data(), z.size());
    chunk("IEND", nullptr, 0);
    return out;
}
void imageSnap(unsigned char* image) {
    out("image ver=" + num(atc<unsigned>(image, 8)) +
        " w=" + num(atc<unsigned>(image, 0xc)) +
        " h=" + num(atc<unsigned>(image, 0x10)) +
        " fmt=" + hex32(atc<unsigned>(image, 0x14)) +
        " flags=" + hex32(atc<unsigned>(image, 0x18)) +
        " cmap=" + num(atc<unsigned>(image, 0x1c)) +
        " warn=" + num(atc<unsigned>(image, 0x20)) +
        " msg=" + strTag((const char*)image + 0x24));
}

void case_batch3_png(dt::Ctx& c, int family) {
    void *oDirect, *rDirect, *oCmap, *rCmap, *oCmapped,
        *rCmapped, *oAndMap, *rAndMap, *oComp, *rComp, *oBg,
        *rBg;
    bool ok = true;
    ok &= claimFn(c, "png_image_read_direct", 0x29743C, oDirect,
                  rDirect);
    ok &= claimFn(c, "png_image_read_colormap", 0x295F54, oCmap,
                  rCmap);
    ok &= claimFn(c, "png_image_read_colormapped", 0x2971D4,
                  oCmapped, rCmapped);
    ok &= claimFn(c, "png_image_read_and_map", 0x2982A8, oAndMap,
                  rAndMap);
    ok &= claimFn(c, "png_image_read_composite", 0x298660, oComp,
                  rComp);
    ok &= claimFn(c, "png_image_read_background", 0x2988E0, oBg,
                  rBg);
    if (!ok) return;
    void *oBegin, *rBegin, *oSafe, *rSafe, *oFree, *rFree,
        *oStartRow, *rStartRow, *oTransInfo, *rTransInfo,
        *oSetExpand, *rSetExpand, *oSetGrayRgb, *rSetGrayRgb,
        *oSetRgbGray, *rSetRgbGray, *oSetAlphaMode, *rSetAlphaMode;
    ok &= setupFn(c, "png_image_begin_read_from_memory", oBegin,
                  rBegin);
    ok &= setupFn(c, "png_safe_execute", oSafe, rSafe);
    ok &= setupFn(c, "png_image_free", oFree, rFree);
    ok &= setupFn(c, "png_read_start_row", oStartRow, rStartRow);
    ok &= setupFn(c, "png_read_transform_info", oTransInfo,
                  rTransInfo);
    ok &= setupFn(c, "png_set_expand", oSetExpand, rSetExpand);
    ok &= setupFn(c, "png_set_gray_to_rgb", oSetGrayRgb,
                  rSetGrayRgb);
    ok &= setupFn(c, "png_set_rgb_to_gray_fixed", oSetRgbGray,
                  rSetRgbGray);
    ok &= setupFn(c, "png_set_alpha_mode_fixed", oSetAlphaMode,
                  rSetAlphaMode);
    if (!ok) return;
    using CtrlFn = int (*)(void*);
    using SafeFn = int (*)(void*, CtrlFn, void*);
    using BeginFn = int (*)(void*, const void*, size_t);
    using FreeFn = void (*)(void*);
    CtrlFn directFn[2] = {(CtrlFn)oDirect, (CtrlFn)rDirect};
    CtrlFn cmapFn[2] = {(CtrlFn)oCmap, (CtrlFn)rCmap};
    CtrlFn cmappedFn[2] = {(CtrlFn)oCmapped, (CtrlFn)rCmapped};
    CtrlFn andMapFn[2] = {(CtrlFn)oAndMap, (CtrlFn)rAndMap};
    CtrlFn compFn[2] = {(CtrlFn)oComp, (CtrlFn)rComp};
    CtrlFn bgFn[2] = {(CtrlFn)oBg, (CtrlFn)rBg};
    SafeFn safeFn[2] = {(SafeFn)oSafe, (SafeFn)rSafe};
    BeginFn beginFn[2] = {(BeginFn)oBegin, (BeginFn)rBegin};
    FreeFn freeFn[2] = {(FreeFn)oFree, (FreeFn)rFree};
    using PngFn = void (*)(void*);
    PngFn startRow[2] = {(PngFn)oStartRow, (PngFn)rStartRow};
    using TransFn = void (*)(void*, void*);
    TransFn transInfo[2] = {(TransFn)oTransInfo, (TransFn)rTransInfo};
    PngFn setExpand[2] = {(PngFn)oSetExpand, (PngFn)rSetExpand};
    (void)oSetGrayRgb; (void)rSetGrayRgb;
    using RgbGrayFn = void (*)(void*, int, int, int);
    RgbGrayFn setRgbGray[2] = {(RgbGrayFn)oSetRgbGray,
                               (RgbGrayFn)rSetRgbGray};
    using AlphaModeFn = void (*)(void*, int, int);
    AlphaModeFn setAlphaMode[2] = {(AlphaModeFn)oSetAlphaMode,
                                   (AlphaModeFn)rSetAlphaMode};
    Sides sides;
    ok &= patchSink(c, sides, oDirect, rDirect, {"malloc"},
                    (void*)rec_malloc, false, false, "got malloc");
    ok &= patchSink(c, sides, oDirect, rDirect, {"free"},
                    (void*)rec_free, false, false, "got free");
    if (!ok) return;

    // Fabrikasi image+display sesudah begin_read (setup verified).
    struct Ctx3 {
        unsigned char* image;
        unsigned char* display;
        unsigned char* buffer;
        unsigned char* colormap;
        unsigned char* background;
        unsigned char* pngPtr;
        unsigned char* infoPtr;
    };
    auto begin = [&](Fab& fab, int side,
                     const std::vector<unsigned char>& png,
                     unsigned fmt, unsigned cmapEntries) {
        Ctx3 x{};
        x.image = (unsigned char*)fab.zeroObj(0x68);
        at<unsigned>(x.image, 8) = 1; // version
        unsigned char* pngCopy = fab.bytes(png.size());
        std::memcpy(pngCopy, png.data(), png.size());
        int brc = beginFn[side](x.image, pngCopy, png.size());
        out("begin rc=" + num(brc));
        imageSnap(x.image);
        at<unsigned>(x.image, 0x14) = fmt;
        if (cmapEntries) at<unsigned>(x.image, 0x1c) = cmapEntries;
        x.display = (unsigned char*)fab.zeroObj(0x50);
        x.buffer = fab.bytes(8192);
        fillPattern(x.buffer, 8192, 5);
        x.colormap = fab.bytes(4096);
        fillPattern(x.colormap, 4096, 9);
        x.background = (unsigned char*)fab.zeroObj(16);
        at<unsigned short>(x.background, 0) = 0x1122; // index
        at<unsigned short>(x.background, 2) = 200;    // red
        at<unsigned short>(x.background, 4) = 90;     // green
        at<unsigned short>(x.background, 6) = 40;     // blue
        at<unsigned short>(x.background, 8) = 90;     // gray
        at<void*>(x.display, 0) = x.image;
        at<void*>(x.display, 8) = x.buffer;
        at<int>(x.display, 0x10) = 0; // row_stride diisi per skrip
        at<void*>(x.display, 0x18) = x.colormap;
        unsigned char* ctrl = at<unsigned char*>(x.image, 0);
        x.pngPtr = ctrl ? at<unsigned char*>(ctrl, 0) : nullptr;
        x.infoPtr = ctrl ? at<unsigned char*>(ctrl, 8) : nullptr;
        return x;
    };
    auto snap = [&](Ctx3& x, const char* tag) {
        // Batch65 diagnostik: 16 byte pertama buffer agar
        // hash beda colormapped/andmap bisa dilokalisasi
        // (piksel tertulis vs pola/mutasi).
        std::string buf16;
        for (int i = 0; i < 32; ++i) // batch67 buf32
            buf16 += num(x.buffer[i]) + ",";
        out(std::string(tag) + " buf32=" + buf16 + " buffer=" +
            hashBytes(x.buffer, 1024) +
            " colormap=" + hashBytes(x.colormap, 1024) +
            " processing=" + num(atc<int>(x.display, 0x48)) +
            " encoding=" + num(atc<int>(x.display, 0x40)) +
            " gamma=" + num(atc<int>(x.display, 0x44)) +
            " rowStep=" + num((long long)atc<int64_t>(x.display, 0x38)));
        if (x.pngPtr)
            out("png mode=" + hex32(atc<unsigned>(x.pngPtr, 0x164)) +
                " flags=" + hex32(atc<unsigned>(x.pngPtr, 0x168)) +
                " trans=" + hex32(atc<unsigned>(x.pngPtr, 0x16c)) +
                " screenGamma=" + num(atc<int>(x.pngPtr, 0x2dc)));
        imageSnap(x.image);
    };
    auto rawRows = [](int w, int h, int bpp, int seed) {
        std::vector<unsigned char> raw;
        for (int y = 0; y < h; ++y) {
            raw.push_back(0); // filter none
            for (int i = 0; i < w * bpp; ++i)
                raw.push_back((unsigned char)(seed + y * 37 + i * 11));
        }
        return raw;
    };

    // direct: konversi format
    auto directScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            std::vector<unsigned char> png;
            unsigned fmt = 0;
            int stride = 0;
            bool useBg = false;
            if (kind == 0) { // RGBA -> RGB, background null: composite
                auto raw = rawRows(4, 3, 4, 3);
                // alpha bervariasi 0/128/255
                for (size_t i = 0; i < raw.size(); ++i)
                    if ((i % 17) % 4 == 3)
                        raw[i] = (unsigned char)((i / 17) * 128);
                png = makePng(4, 3, 8, 6, raw.data(), raw.size());
                fmt = 2; stride = 12;
            } else if (kind == 1) { // RGB -> RGBA add alpha
                auto raw = rawRows(4, 3, 3, 7);
                png = makePng(4, 3, 8, 2, raw.data(), raw.size());
                fmt = 3; stride = 16;
            } else if (kind == 2) { // gray -> RGB
                auto raw = rawRows(5, 2, 1, 11);
                png = makePng(5, 2, 8, 0, raw.data(), raw.size());
                fmt = 2; stride = 15;
            } else if (kind == 3) { // RGBA -> RGB dengan background
                auto raw = rawRows(4, 3, 4, 13);
                png = makePng(4, 3, 8, 6, raw.data(), raw.size());
                fmt = 2; stride = 12; useBg = true;
            } else if (kind == 4) { // RGB16 -> RGB8 scale
                auto raw = rawRows(3, 2, 6, 17);
                png = makePng(3, 2, 16, 2, raw.data(), raw.size());
                fmt = 2; stride = 9;
            } else if (kind == 5) { // RGB -> gray+alpha compose
                auto raw = rawRows(4, 3, 3, 19);
                png = makePng(4, 3, 8, 2, raw.data(), raw.size());
                fmt = 1; stride = 8;
            } else if (kind == 6) { // format tak didukung 0x40
                auto raw = rawRows(4, 3, 3, 23);
                png = makePng(4, 3, 8, 2, raw.data(), raw.size());
                fmt = 0x42; stride = 12;
            } else if (kind == 7) {
                // Batch50 varian lokalisasi malloc50 direct1
                // (orig malloc(n=50) vs rev free @11): lebar 8
                // RGB->RGBA, skala alokasi row buf terbaca.
                auto raw = rawRows(8, 3, 3, 29);
                png = makePng(8, 3, 8, 2, raw.data(), raw.size());
                fmt = 3; stride = 32;
            } else { // kind 8: gray -> RGBA add alpha+color
                auto raw = rawRows(4, 3, 1, 31);
                png = makePng(4, 3, 8, 0, raw.data(), raw.size());
                fmt = 3; stride = 16;
            }
            Ctx3 x = begin(fab, side, png, fmt, 0);
            // Batch52 diagnostik pra-klaim: batch51 direct7
            // orig malloc(86) vs rev free(asing) @11. free rev
            // diduga read_buffer di akhir png_read_start_row,
            // orig read_buffer null di titik itu. Log state
            // begin (di luar klaim) agar firstFail berikut
            // menunjukkan field pra-klaim yang beda.
            if (x.pngPtr) {
                out("png-pre readBuf=" +
                    num(atc<void*>(x.pngPtr, 0x490) != nullptr) +
                    " readBufSize=" +
                    num((long long)atc<size_t>(x.pngPtr, 0x498)) +
                    " idatSize=" +
                    num((long long)atc<size_t>(x.pngPtr, 0x280)) +
                    " idatReadSize=" +
                    num((long long)atc<size_t>(x.pngPtr, 0x4a0)));
                // Batch53: png-pre batch52 cocok kedua sisi
                // tapi direct7 tetap orig malloc(86) vs rev
                // free(asing) @12. Tambah state big-row/
                // transformasi pra-klaim: free rev bisa
                // big_row_buf/big_prev_row di start_row
                // (oldBig rev >= kebutuhan -> tanpa malloc
                // pengganti) atau read_buffer di
                // ensure_read_buffer; baris ini membedakan.
                out("png-pre2 bigRow=" +
                    ptrTag(atc<void*>(x.pngPtr, 0x430)) +
                    " bigPrev=" +
                    ptrTag(atc<void*>(x.pngPtr, 0x4a8)) +
                    " oldBig=" +
                    num((long long)atc<size_t>(x.pngPtr, 0x488)) +
                    " rowBuf=" +
                    ptrTag(atc<void*>(x.pngPtr, 0x260)) +
                    " prevRow=" +
                    ptrTag(atc<void*>(x.pngPtr, 0x258)) +
                    " trans=" +
                    hex32(atc<unsigned>(x.pngPtr, 0x16c)) +
                    " flags=" +
                    hex32(atc<unsigned>(x.pngPtr, 0x168)) +
                    " mode=" +
                    hex32(atc<unsigned>(x.pngPtr, 0x164)));
            }
            at<int>(x.display, 0x10) = stride;
            if (useBg) at<void*>(x.display, 0x20) = x.background;
            g_pre.mutateMode = 900;
            g_mutateHook = [&](int) {
                x.buffer[0] ^= 0xff;
                out("mutasi buffer[0]");
            };
            int r = callClaim([&] {
                return safeFn[side](x.image, directFn[side],
                                    x.display);
            });
            out("direct kind=" + num(kind) + " rc=" + num(r));
            snap(x, "direct");
            freeFn[side](x.image);
        };
    };
    // Batch51: kind7/8 (varian lokalisasi batch50) jalan
    // duluan agar firstFail menunjukkan skala malloc
    // orig-nya (direct1 w4 malloc50 = panjang IDAT
    // persis; kind7 w8 IDAT86, kind8 gray IDAT26).
    // Urutan skrip saja, jumlah check sama.
    if (family == 0)
    for (int k : {7, 8, 0, 1, 2, 3, 4, 5, 6})
        script(c, {"direct kind=" + num(k)}, {},
               "png direct " + num(k), directScript(k));

    // colormap: palette/GA/RGB/RGBA/gray
    auto cmapScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            std::vector<unsigned char> png;
            unsigned fmt = 8;
            unsigned entries = 256;
            if (kind == 0) { // palette + tRNS
                unsigned char plte[12] = {255,0,0, 0,255,0,
                                          0,0,255, 10,20,30};
                unsigned char trns[3] = {0, 128, 255};
                auto raw = rawRows(4, 2, 1, 0);
                for (size_t i = 0; i < raw.size(); ++i)
                    raw[i] = (unsigned char)(i % 4);
                png = makePng(4, 2, 8, 3, raw.data(), raw.size(),
                              plte, sizeof plte, trns, sizeof trns);
                entries = 4;
            } else if (kind == 1) { // GA
                auto raw = rawRows(4, 2, 2, 29);
                png = makePng(4, 2, 8, 4, raw.data(), raw.size());
            } else if (kind == 2) { // RGB cube
                auto raw = rawRows(4, 2, 3, 31);
                png = makePng(4, 2, 8, 2, raw.data(), raw.size());
                entries = 216;
            } else if (kind == 3) { // RGBA
                auto raw = rawRows(4, 2, 4, 37);
                png = makePng(4, 2, 8, 6, raw.data(), raw.size());
                entries = 244;
            } else if (kind == 4) { // gray4
                unsigned char raw[6] = {0, 0x01, 0x23, 0, 0x45, 0x67};
                png = makePng(4, 2, 4, 0, raw, sizeof raw);
                entries = 16;
            } else { // entries terlalu sedikit untuk RGB
                auto raw = rawRows(4, 2, 3, 41);
                png = makePng(4, 2, 8, 2, raw.data(), raw.size());
                entries = 10;
            }
            Ctx3 x = begin(fab, side, png, fmt, entries);
            g_pre.mutateMode = 910;
            g_mutateHook = [&](int) {
                x.colormap[0] ^= 0xff;
                out("mutasi colormap[0]");
            };
            int r = callClaim([&] {
                return safeFn[side](x.image, cmapFn[side], x.display);
            });
            out("colormap kind=" + num(kind) + " rc=" + num(r));
            snap(x, "colormap");
            freeFn[side](x.image);
        };
    };
    if (family == 1)
    for (int k = 0; k < 6; ++k)
        script(c, {"colormap kind=" + num(k)}, {},
               "png colormap " + num(k), cmapScript(k));

    // colormapped: processing 0..4 + bad
    auto cmappedScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            std::vector<unsigned char> png;
            int processing = kind;
            unsigned entries = 256;
            if (kind == 0) { // palette processing 0
                unsigned char plte[12] = {255,0,0, 0,255,0,
                                          0,0,255, 10,20,30};
                auto raw = rawRows(4, 3, 1, 0);
                for (size_t i = 0; i < raw.size(); ++i)
                    raw[i] = (unsigned char)(i % 4);
                png = makePng(4, 3, 8, 3, raw.data(), raw.size(),
                              plte, sizeof plte);
                entries = 4;
            } else if (kind == 1 || kind == 2) { // GA
                auto raw = rawRows(4, 3, 2, 43);
                png = makePng(4, 3, 8, 4, raw.data(), raw.size());
            } else if (kind == 3) { // RGB
                auto raw = rawRows(4, 3, 3, 47);
                png = makePng(4, 3, 8, 2, raw.data(), raw.size());
                entries = 216;
            } else if (kind == 4) { // RGBA
                auto raw = rawRows(4, 3, 4, 53);
                png = makePng(4, 3, 8, 6, raw.data(), raw.size());
                entries = 244;
            } else { // processing 9 bad
                auto raw = rawRows(4, 3, 3, 59);
                png = makePng(4, 3, 8, 2, raw.data(), raw.size());
                processing = 9;
            }
            // Batch62 varian aliran nyata: colormapped
            // hanya dipanggil png_image_finish_read
            // sesudah png_image_read_colormap sukses
            // (processing/entries/screen_gamma/alpha-mode
            // + colorspace gamma diisi colormap). Seed
            // fabrikasi lama (processing+screen_gamma
            // saja, fmt=8, background null) di luar
            // kontrak itu: batch61 caller-chain orig
            // free(asing) via png_safe_execute+0x64 <
            // png_image_free+0x38 < png_safe_execute+0x88
            // = colormapped orig error -> png_image_free,
            // rev lanjut malloc row_buf n=8. Kini setup
            // colormap (klaim case ini, diungkap) dengan
            // fmt yang menghasilkan processing kind:
            // palette8->0, GA8->0, GA9->1, RGB10->3,
            // RGBA11->4 (batch63: pemetaan GA lama 1/2
            // terbalik dari disasm colormap); background
            // terisi. Kind5 bad
            // tetap fabrikasi processing=9.
            unsigned fmt = kind == 2   ? 9
                           : kind == 3 ? 10
                           : kind == 4 ? 11
                                       : 8;
            Ctx3 x = begin(fab, side, png, fmt, entries);
            at<int>(x.display, 0x10) = 4; // stride 1 byte/piksel
            at<void*>(x.display, 0x20) = x.background;
            if (kind <= 4) {
                int crc = safeFn[side](x.image, cmapFn[side],
                                       x.display);
                out("colormapped setup colormap rc=" + num(crc) +
                    " processing=" +
                    num(atc<int>(x.display, 0x48)));
            } else {
                at<int>(x.display, 0x48) = processing;
            }
            // Batch59 diagnostik pra-klaim (pola direct
            // batch52/53): batch58 colormapped 1 log @11
            // orig free(asing) vs rev malloc(n=8). Sim host
            // rev: malloc90 keep-unknown, 67+67 big row,
            // inflate state, row_buf 8, read_buffer 38,
            // window 32768, free row_buf -- malloc8 kedua
            // rev tak muncul di host (zlib sistem). Baris
            // ini membedakan state pra-klaim beda vs
            // alokasi di dalam klaim (inflate/finish).
            if (x.pngPtr) {
                out("png-pre readBuf=" +
                    num(atc<void*>(x.pngPtr, 0x490) != nullptr) +
                    " readBufSize=" +
                    num((long long)atc<size_t>(x.pngPtr, 0x498)) +
                    " bigRow=" +
                    ptrTag(atc<void*>(x.pngPtr, 0x430)) +
                    " bigPrev=" +
                    ptrTag(atc<void*>(x.pngPtr, 0x4a8)) +
                    " oldBig=" +
                    num((long long)atc<size_t>(x.pngPtr, 0x488)) +
                    " trans=" +
                    hex32(atc<unsigned>(x.pngPtr, 0x16c)) +
                    " flags=" +
                    hex32(atc<unsigned>(x.pngPtr, 0x168)) +
                    " mode=" +
                    hex32(atc<unsigned>(x.pngPtr, 0x164)));
                // Batch60: png-pre batch59 cocok, divergensi
                // tetap orig free(asing) vs rev malloc(n=8)
                // @12. Tag pointer kandidat free di
                // start_row/keep-unknown: read_buffer
                // 0x490, row_buf 0x260, prev_row 0x258,
                // unknown_chunk.data 0x470, zowner 0x170.
                out("png-pre2 readBufTag=" +
                    ptrTag(atc<void*>(x.pngPtr, 0x490)) +
                    " rowBuf=" +
                    ptrTag(atc<void*>(x.pngPtr, 0x260)) +
                    " prevRow=" +
                    ptrTag(atc<void*>(x.pngPtr, 0x258)) +
                    " unkData=" +
                    ptrTag(atc<void*>(x.pngPtr, 0x470)) +
                    " zowner=" +
                    hex32(atc<unsigned>(x.pngPtr, 0x170)));
            }
            g_pre.mutateMode = 901;
            g_mutateHook = [&](int) {
                x.buffer[1] ^= 0xff;
                out("mutasi buffer[1]");
            };
            // Batch61: caller-chain hanya kind1 (lihat
            // g_pngCallerDiag di perekam GOT).
            g_pngCallerDiag = (kind == 1);
            int r = callClaim([&] {
                return safeFn[side](x.image, cmappedFn[side],
                                    x.display);
            });
            g_pngCallerDiag = false;
            out("colormapped kind=" + num(kind) + " rc=" + num(r));
            snap(x, "colormapped");
            freeFn[side](x.image);
        };
    };
    if (family == 2)
    for (int k = 0; k < 6; ++k)
        script(c, {"colormapped kind=" + num(k)}, {},
               "png colormapped " + num(k), cmappedScript(k));

    // and_map/composite/background: start row setup verified,
    // lalu direct call klaim.
    auto rowScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            std::vector<unsigned char> png;
            unsigned fmt = 8;
            int processing = 0;
            int stride = 4;
            bool useBg = false;
            if (kind == 0) { // and_map GA processing1
                auto raw = rawRows(4, 3, 2, 61);
                png = makePng(4, 3, 8, 4, raw.data(), raw.size());
                processing = 1;
            } else if (kind == 1) { // and_map RGBA processing4
                auto raw = rawRows(4, 3, 4, 67);
                png = makePng(4, 3, 8, 6, raw.data(), raw.size());
                processing = 4;
            } else if (kind == 2) { // and_map processing0 default
                auto raw = rawRows(4, 3, 3, 71);
                png = makePng(4, 3, 8, 2, raw.data(), raw.size());
                processing = 0;
            } else if (kind == 3) { // composite RGBA->RGB
                auto raw = rawRows(4, 3, 4, 73);
                png = makePng(4, 3, 8, 6, raw.data(), raw.size());
                fmt = 2; stride = 12;
            } else if (kind == 4) { // background GA8 + bg
                auto raw = rawRows(4, 3, 2, 79);
                png = makePng(4, 3, 8, 4, raw.data(), raw.size());
                fmt = 0; stride = 4; useBg = true;
            } else if (kind == 5) { // background GA16
                auto raw = rawRows(4, 3, 4, 83);
                png = makePng(4, 3, 16, 4, raw.data(), raw.size());
                fmt = 4; stride = 8; useBg = true;
            } else { // background tanpa transformations: error
                auto raw = rawRows(4, 3, 2, 89);
                png = makePng(4, 3, 8, 4, raw.data(), raw.size());
                fmt = 0; stride = 4;
            }
            Ctx3 x = begin(fab, side, png, fmt, 256);
            at<int>(x.display, 0x10) = stride;
            at<int>(x.display, 0x48) = processing;
            if (useBg) at<void*>(x.display, 0x20) = x.background;
            // Setup transform + start row (verified, tidak diklaim)
            if (kind <= 2) {
                setExpand[side](x.pngPtr);
                setAlphaMode[side](x.pngPtr, 2, -1);
            } else if (kind == 3) {
                setExpand[side](x.pngPtr);
                setAlphaMode[side](x.pngPtr, 2, -1);
            } else {
                setExpand[side](x.pngPtr);
                setRgbGray[side](x.pngPtr, 1, -1, -1);
                setAlphaMode[side](x.pngPtr, 2, -1);
                if (kind != 6 && x.pngPtr)
                    at<unsigned>(x.pngPtr, 0x16c) |= 0x600000u;
            }
            startRow[side](x.pngPtr);
            transInfo[side](x.pngPtr, x.infoPtr);
            unsigned char* rowBuf = fab.bytes(4096);
            fillPattern(rowBuf, 4096, 3);
            at<void*>(x.display, 0x28) = rowBuf;
            at<void*>(x.display, 0x30) = x.buffer; // first_row
            at<int64_t>(x.display, 0x38) =
                (fmt & 4) && !(fmt & 8) ? stride * 2 : stride;
            g_pre.mutateMode = 911;
            g_mutateHook = [&](int) {
                x.buffer[2] ^= 0xff;
                out("mutasi buffer[2]");
            };
            CtrlFn fn = kind <= 2 ? andMapFn[side]
                        : kind == 3 ? compFn[side] : bgFn[side];
            int r = callClaim([&] {
                return safeFn[side](x.image, fn, x.display);
            });
            out("row kind=" + num(kind) + " rc=" + num(r) +
                " rowBuf=" + hashBytes(rowBuf, 256));
            snap(x, "row");
            freeFn[side](x.image);
        };
    };
    // Batch64 split row: and_map 0-2, composite 3,
    // background 4-6.
    for (int k = 0; k < 7; ++k) {
        int fam = k <= 2 ? 3 : k == 3 ? 4 : 5;
        if (family != fam) continue;
        script(c, {"row kind=" + num(k)}, {},
               "png row " + num(k), rowScript(k));
    }
}

// ---------------------------------------------------------- mpg123
std::vector<unsigned char> mp3Frame(int layer, int seed) {
    // MPEG1, bitrate index 8, 44100, stereo, no CRC/padding.
    // L1 256k size276, L2 128k size417, L3 112k size365.
    unsigned char hdr[4] = {0xff, 0xfb, 0x80, 0x00};
    int size = 365;
    if (layer == 1) { hdr[1] = 0xff; size = 276; }
    if (layer == 2) { hdr[1] = 0xfd; size = 417; }
    std::vector<unsigned char> f((size_t)size);
    std::memcpy(f.data(), hdr, 4);
    for (int i = 4; i < size; ++i)
        f[(size_t)i] = (unsigned char)(seed + i * 7 + (i >> 3));
    return f;
}

void case_batch3_mpg123(dt::Ctx& c) {
    void *oInitL3, *rInitL3, *oRead, *rRead, *oNext, *rNext,
        *oL1, *rL1, *oL2, *rL2, *oL3, *rL3, *oDeq, *rDeq;
    bool ok = true;
    ok &= claimFn(c, "INT123_init_layer3", 0x2D6310, oInitL3,
                  rInitL3);
    ok &= claimFn(c, "INT123_read_frame", 0x2DF8B4, oRead, rRead);
    ok &= claimFn(c, "get_next_frame", 0x2DDA4C, oNext, rNext);
    ok &= claimFn(c, "INT123_do_layer1", 0x2D4734, oL1, rL1);
    ok &= claimFn(c, "INT123_do_layer2", 0x2D5410, oL2, rL2);
    ok &= claimFn(c, "INT123_do_layer3", 0x2D7F2C, oL3, rL3);
    ok &= claimFn(c, "III_dequantize_sample", 0x2DA2F4, oDeq,
                  rDeq);
    if (!ok) return;
    void *oInit, *rInit, *oNew, *rNew, *oOpenFeed, *rOpenFeed,
        *oFeed, *rFeed, *oParam, *rParam, *oDelete, *rDelete;
    ok &= setupFn(c, "mpg123_init", oInit, rInit);
    ok &= setupFn(c, "mpg123_new", oNew, rNew);
    ok &= setupFn(c, "mpg123_open_feed", oOpenFeed, rOpenFeed);
    ok &= setupFn(c, "mpg123_feed", oFeed, rFeed);
    ok &= setupFn(c, "mpg123_param", oParam, rParam);
    ok &= setupFn(c, "mpg123_delete", oDelete, rDelete);
    if (!ok) return;
    using VoidFn = void (*)();
    using HandleFn = int (*)(void*);
    using NewFn = void* (*)(const char*, int*);
    using FeedFn = int (*)(void*, const unsigned char*, size_t);
    using ParamFn = int (*)(void*, int, long, double);
    using DeleteFn = void (*)(void*);
    VoidFn initL3[2] = {(VoidFn)oInitL3, (VoidFn)rInitL3};
    HandleFn readFrame[2] = {(HandleFn)oRead, (HandleFn)rRead};
    HandleFn nextFrame[2] = {(HandleFn)oNext, (HandleFn)rNext};
    HandleFn doLayer[3][2] = {{(HandleFn)oL1, (HandleFn)rL1},
                              {(HandleFn)oL2, (HandleFn)rL2},
                              {(HandleFn)oL3, (HandleFn)rL3}};
    using DeqFn = int (*)(void*, double*, int*, void*, int, int);
    DeqFn deq[2] = {(DeqFn)oDeq, (DeqFn)rDeq};
    using InitFn = int (*)();
    InitFn mpgInit[2] = {(InitFn)oInit, (InitFn)rInit};
    NewFn mpgNew[2] = {(NewFn)oNew, (NewFn)rNew};
    HandleFn openFeed[2] = {(HandleFn)oOpenFeed, (HandleFn)rOpenFeed};
    FeedFn feed[2] = {(FeedFn)oFeed, (FeedFn)rFeed};
    ParamFn param[2] = {(ParamFn)oParam, (ParamFn)rParam};
    DeleteFn mpgDelete[2] = {(DeleteFn)oDelete, (DeleteFn)rDelete};
    Sides sides;
    ok &= patchSink(c, sides, oRead, rRead, {"fprintf"},
                    (void*)rec_fprintf, false, false, "got fprintf");
    if (!ok) return;

    // Tabel global init_layer3 bernama symtab: seed pola, snapshot.
    struct Tab { uintptr_t addr; const char* rev; size_t size;
                 const char* name; bool isDouble; };
    const Tab tabs[] = {
        {0x89EAE0, "rev__ZN12_GLOBAL__N_15ispowE", 8207 * 8,
         "ispow", true},
        // aa_cs/aa_ca rev dipecah compiler jadi skalar
        // .0-.7 (SRA, TERAMATI nm libgtarev.a); resolve
        // per elemen, array utuh tidak ada (batch36).
        {0x8AEB58, "rev__ZN12_GLOBAL__N_15aa_csE.0", 8,
         "aa_cs[0]", true},
        {0x8AEB60, "rev__ZN12_GLOBAL__N_15aa_csE.1", 8,
         "aa_cs[1]", true},
        {0x8AEB68, "rev__ZN12_GLOBAL__N_15aa_csE.2", 8,
         "aa_cs[2]", true},
        {0x8AEB70, "rev__ZN12_GLOBAL__N_15aa_csE.3", 8,
         "aa_cs[3]", true},
        {0x8AEB78, "rev__ZN12_GLOBAL__N_15aa_csE.4", 8,
         "aa_cs[4]", true},
        {0x8AEB80, "rev__ZN12_GLOBAL__N_15aa_csE.5", 8,
         "aa_cs[5]", true},
        {0x8AEB88, "rev__ZN12_GLOBAL__N_15aa_csE.6", 8,
         "aa_cs[6]", true},
        {0x8AEB90, "rev__ZN12_GLOBAL__N_15aa_csE.7", 8,
         "aa_cs[7]", true},
        {0x8AEB98, "rev__ZN12_GLOBAL__N_15aa_caE.0", 8,
         "aa_ca[0]", true},
        {0x8AEBA0, "rev__ZN12_GLOBAL__N_15aa_caE.1", 8,
         "aa_ca[1]", true},
        {0x8AEBA8, "rev__ZN12_GLOBAL__N_15aa_caE.2", 8,
         "aa_ca[2]", true},
        {0x8AEBB0, "rev__ZN12_GLOBAL__N_15aa_caE.3", 8,
         "aa_ca[3]", true},
        {0x8AEBB8, "rev__ZN12_GLOBAL__N_15aa_caE.4", 8,
         "aa_ca[4]", true},
        {0x8AEBC0, "rev__ZN12_GLOBAL__N_15aa_caE.5", 8,
         "aa_ca[5]", true},
        {0x8AEBC8, "rev__ZN12_GLOBAL__N_15aa_caE.6", 8,
         "aa_ca[6]", true},
        {0x8AEBD0, "rev__ZN12_GLOBAL__N_15aa_caE.7", 8,
         "aa_ca[7]", true},
        {0x8AEBD8, "rev__ZN12_GLOBAL__N_13winE", 0x480, "win", true},
        {0x8AFA88, "rev__ZN12_GLOBAL__N_14win1E", 0x480, "win1",
         true},
        // tfcos12 juga SRA .0-.2 (batch36).
        {0x8AF060, "rev__ZN12_GLOBAL__N_17tfcos12E.0", 8,
         "tfcos12[0]", true},
        {0x8AF068, "rev__ZN12_GLOBAL__N_17tfcos12E.1", 8,
         "tfcos12[1]", true},
        {0x8AF070, "rev__ZN12_GLOBAL__N_17tfcos12E.2", 8,
         "tfcos12[2]", true},
        {0x8AF078, "rev__ZN12_GLOBAL__N_16COS6_1E", 8, "COS6_1",
         true},
        {0x8AF080, "rev__ZN12_GLOBAL__N_16COS6_2E", 8, "COS6_2",
         true},
        {0x8AF088, "rev__ZN12_GLOBAL__N_16tan1_1E", 0x80, "tan1_1",
         true},
        {0x8AF108, "rev__ZN12_GLOBAL__N_16tan2_1E", 0x80, "tan2_1",
         true},
        {0x8AF188, "rev__ZN12_GLOBAL__N_16tan1_2E", 0x80, "tan1_2",
         true},
        {0x8AF208, "rev__ZN12_GLOBAL__N_16tan2_2E", 0x80, "tan2_2",
         true},
        {0x8AF288, "rev__ZN12_GLOBAL__N_16pow1_1E", 0x200,
         "pow1_1", true},
        {0x8AF488, "rev__ZN12_GLOBAL__N_16pow2_1E", 0x200,
         "pow2_1", true},
        {0x8AF688, "rev__ZN12_GLOBAL__N_16pow1_2E", 0x200,
         "pow1_2", true},
        {0x8AF888, "rev__ZN12_GLOBAL__N_16pow2_2E", 0x200,
         "pow2_2", true},
        {0x8AFF08, "rev__ZN12_GLOBAL__N_17mapbuf0E", 0x1560,
         "mapbuf0", false},
        {0x8B1618, "rev__ZN12_GLOBAL__N_17mapbuf1E", 0x15F0,
         "mapbuf1", false},
        {0x8B2C08, "rev__ZN12_GLOBAL__N_17mapbuf2E", 0x630,
         "mapbuf2", false},
        {0x8B3238, "rev__ZN12_GLOBAL__N_17i_slen2E", 0x400,
         "i_slen2", false},
        {0x8B3638, "rev__ZN12_GLOBAL__N_17n_slen2E", 0x800,
         "n_slen2", false},
    };
    std::vector<GlobalSlot> tabSlots;
    GlobalGuard guard;
    for (const Tab& t : tabs) {
        tabSlots.emplace_back();
        ok &= resolveGlobal(c, t.addr, {t.rev}, t.size, t.name,
                            tabSlots.back(), guard);
    }
    if (!ok) return;

    auto handleSnap = [](unsigned char* mh, const char* tag) {
        out(std::string(tag) +
            " lay=" + num(atc<int>(mh, 0x9434)) +
            " stereo=" + num(atc<int>(mh, 0x9410)) +
            " jsbound=" + num(atc<int>(mh, 0x9414)) +
            " lsf=" + num(atc<int>(mh, 0x9424)) +
            " mpeg25=" + num(atc<int>(mh, 0x9428)) +
            " bitrateIdx=" + num(atc<int>(mh, 0x9444)) +
            " sampFreq=" + num(atc<int>(mh, 0x9448)) +
            " mode=" + num(atc<int>(mh, 0x9454)) +
            " modeExt=" + num(atc<int>(mh, 0x9458)) +
            " framesize=" + num(atc<int>(mh, 0x9468)) +
            " num=" + num((long long)atc<int64_t>(mh, 0x9478)) +
            " playnum=" + num((long long)atc<int64_t>(mh, 0x9480)) +
            " bitindex=" + num(atc<int>(mh, 0x94b0)) +
            " ssize=" + num(atc<int>(mh, 0x951c)) +
            " bitreservoir=" + num(atc<int>(mh, 0x9520)) +
            " bsnum=" + num(atc<int>(mh, 0xb438)) +
            " err=" + num(atc<int>(mh, 0xb6c8)) +
            " fresh=" + num(atc<int>(mh, 0)) +
            " toDecode=" + num(atc<int>(mh, 0xb4a0)));
    };
    auto makeHandle = [&](int side,
                          const std::vector<unsigned char>& data) {
        int err = 0;
        int irc = mpgInit[side]();
        void* mh = mpgNew[side](nullptr, &err);
        out("mpg init=" + num(irc) + " new=" +
            num(mh != nullptr) + " err=" + num(err));
        if (!mh) return (unsigned char*)nullptr;
        // MPG123_ADD_FLAGS=4? QUIET=0x20 lewat param flags type 0
        int prc = param[side](mh, 2, 0x20, 0); // ADD_FLAGS QUIET
        int orc = openFeed[side](mh);
        int frc = data.empty()
            ? 0 : feed[side](mh, data.data(), data.size());
        out("mpg param=" + num(prc) + " openFeed=" + num(orc) +
            " feed=" + num(frc));
        return (unsigned char*)mh;
    };

    // init_layer3: seed pola tabel, call, snapshot kuantisasi.
    script(c, {"initL3"}, {}, "mpg init_layer3", [&](int side) {
        for (size_t i = 0; i < tabSlots.size(); ++i)
            fillPattern((unsigned char*)tabSlots[i].p[side],
                        tabs[i].size, 17 + (int)i);
        g_pre.mutateMode = 955; // fprintf mode
        callClaimVoid([&] { initL3[side](); });
        out("initL3");
        for (size_t i = 0; i < tabSlots.size(); ++i) {
            const unsigned char* p =
                (const unsigned char*)tabSlots[i].p[side];
            if (tabs[i].isDouble)
                out(std::string("tab ") + tabs[i].name + " " +
                    doubleDump((const double*)p, tabs[i].size / 8));
            else
                out(std::string("tab ") + tabs[i].name + " hash=" +
                    hashBytes(p, tabs[i].size));
        }
    });

    // read_frame + get_next_frame per layer
    auto frameScript = [&](int layer, bool useNext) {
        return [&, layer, useNext](int side) {
            std::vector<unsigned char> data;
            if (useNext) { // garbage sebelum frame: resync
                for (int i = 0; i < 37; ++i)
                    data.push_back((unsigned char)(i * 3));
            }
            for (int f = 0; f < 3; ++f) {
                auto fr = mp3Frame(layer, 5 + f * 31);
                data.insert(data.end(), fr.begin(), fr.end());
            }
            unsigned char* mh = makeHandle(side, data);
            if (!mh) { out("handle null"); return; }
            g_pre.mutateMode = 955;
            g_mutateHook = [&](int) {
                at<int>(mh, 0xb6c8) ^= 0x55;
                out("mutasi err");
            };
            for (int i = 0; i < 4; ++i) {
                int r = callClaim([&] {
                    return useNext ? nextFrame[side](mh)
                                   : readFrame[side](mh);
                });
                out(std::string(useNext ? "next" : "read") +
                    " layer=" + num(layer) + " i=" + num(i) +
                    " rc=" + num(r));
                handleSnap(mh, "mh");
            }
            mpgDelete[side](mh);
        };
    };
    for (int layer = 1; layer <= 3; ++layer) {
        script(c, {"read layer=" + num(layer)}, {},
               "mpg read_frame L" + num(layer),
               frameScript(layer, false));
        script(c, {"next layer=" + num(layer)}, {},
               "mpg get_next_frame L" + num(layer),
               frameScript(layer, true));
    }
    // read_frame tanpa data: NEED_MORE
    script(c, {"read empty"}, {}, "mpg read_frame empty",
           [&](int side) {
               unsigned char* mh = makeHandle(side, {});
               if (!mh) { out("handle null"); return; }
               int r = callClaim([&] { return readFrame[side](mh); });
               out("read empty rc=" + num(r));
               handleSnap(mh, "mh");
               mpgDelete[side](mh);
           });

    // do_layer: get_next_frame setup (klaim case ini), direct do.
    auto doScript = [&](int layer) {
        return [&, layer](int side) {
            std::vector<unsigned char> data;
            for (int f = 0; f < 3; ++f) {
                auto fr = mp3Frame(layer, 9 + f * 47);
                data.insert(data.end(), fr.begin(), fr.end());
            }
            unsigned char* mh = makeHandle(side, data);
            if (!mh) { out("handle null"); return; }
            int nrc = nextFrame[side](mh); // setup, diungkap
            // Batch61: jsbound (0x9414) di-seed 0 kedua sisi.
            // Batch60 do_layer2 mh-pre orig jsbound=32 rev 0:
            // field ini hanya ditulis do_layer1 (0x2d47a4)
            // dan do_layer2 (0x2d5528) di disasm orig --
            // get_next_frame/decode_header tak menyentuhnya,
            // jadi 32 orig adalah warisan blok heap handle
            // do_layer1 sebelumnya yang ter-free (batch60
            // do_layer1 kini menyimpan 32), sedangkan rev
            // menolkan di mpg123_new (batch47). Nilai
            // pra-do_layer tak tentu heap; do_layer sendiri
            // menimpanya dan mh sesudahnya tetap dibandingkan.
            at<int>(mh, 0x9414) = 0;
            // Batch57 diagnostik: bo SEBELUM do_layer.
            // Batch56 bufs/decwin identik tapi out0 rev =
            // negasi persis orig; sim host rev bo awal 1
            // mereproduksi rev, bo awal 0 mereproduksi
            // out0 orig tapi bo akhir 4 (orig 5). Paritas
            // bo awal menentukan tanda blok pertama.
            out("do setup next rc=" + num(nrc) +
                " boPre=" + num(atc<int>(mh, 0x485c)) +
                " fillPre=" +
                num((long long)atc<long long>(mh, 0xb468)));
            handleSnap(mh, "mh-pre");
            g_pre.mutateMode = 955;
            g_mutateHook = [&](int) {
                at<int>(mh, 0xb6c8) ^= 0x55;
                out("mutasi err");
            };
            int r = callClaim(
                [&] { return doLayer[layer - 1][side](mh); });
            // Batch49: diagnostik synth SEBELUM baris rc agar
            // firstFail menunjukkannya (batch48 rc beda
            // 183 vs 314 adalah log pertama yang beda,
            // diagnostik sesudahnya tak terbaca).
            // Batch48 diagnostik clip: batch47 do_layer1
            // orig rc=183 rev rc=0. Akar rev yang sudah
            // difix: single terbalik (synth_mono fraction[3])
            // + decwin nol (maxoutburst). Log skala synth
            // agar sisa beda clip terlokalisasi (decwinmax
            // x1000, maxoutburst/lastscale x1000, bo, outmax).
            {
                double dw = 0;
                const double* decwin =
                    atc<const double*>(mh, 0x4870);
                if (decwin)
                    for (int i = 0; i < 544; ++i) {
                        double v = decwin[i];
                        if (v > dw) dw = v;
                        if (-v > dw) dw = -v;
                    }
                long long fill = atc<long long>(mh, 0xb468);
                const unsigned char* buf =
                    atc<const unsigned char*>(mh, 0xb458);
                int omx = 0;
                int sat = 0;
                if (buf)
                    for (long long i = 0; i + 1 < fill; i += 2) {
                        int v = (short)(buf[i] | (buf[i + 1] << 8));
                        if (v > omx) omx = v;
                        if (-v > omx) omx = -v;
                        if (v == 32767 || v == -32768) ++sat;
                    }
                // Batch53: fraction SEBELUM baris synth dan
                // dipecah 4x16; batch52 baris synth (sat
                // 183 vs 314) adalah firstFail sehingga
                // dump fraction sesudahnya tak terbaca.
                const double* fraction =
                    atc<const double*>(mh, 0xb7f0);
                for (int fi = 0; fi < 4; ++fi)
                    out("fraction" + num(fi) + " " +
                        (fraction
                             ? doubleDump(fraction + fi * 16, 16)
                             : std::string("-")));
                // Batch55 diagnostik: fraction+decwinmax+bo
                // cocok batch54 tapi sat 183 vs 230. Hash
                // decwin penuh + riwayat buf0/buf1 kedua
                // kanal + 32 sample output pertama
                // membedakan tabel decwin vs riwayat dct64
                // vs sum synth.
                {
                    std::string dh = decwin
                        ? hashBytes((const unsigned char*)decwin,
                                    544 * 8)
                        : std::string("-");
                    std::string bh;
                    for (int ch = 0; ch < 2; ++ch)
                        for (int b = 0; b < 2; ++b) {
                            const unsigned char* bp =
                                atc<const unsigned char*>(
                                    mh, 0x4830 + ch * 16 + b * 8);
                            bh += bp ? hashBytes(bp, 256 * 8)
                                     : std::string("-");
                            bh += ";";
                        }
                    std::string oh;
                    if (buf)
                        for (int i = 0; i < 32 && i * 2 + 1 < fill;
                             ++i)
                            oh += num((short)(buf[i * 2] |
                                              (buf[i * 2 + 1] << 8))) +
                                  ",";
                    // Batch58: pecah synthdiag + bo akhir di
                    // baris yang sama; batch57 decwin/bufs
                    // identik, out0 negasi persis, boPre cocok
                    // tapi nilainya tak terbaca di firstFail.
                    out("synthdiag decwin=" + dh + " bufs=" + bh +
                        " bo=" + num(atc<int>(mh, 0x485c)));
                    out("synthdiag out0=" + oh);
                }
                out("synth decwinmax=" +
                    num((long long)(dw * 1000)) +
                    " maxoutburst=" +
                    num((long long)(atc<double>(mh, 0x94d0) *
                                    1000)) +
                    " lastscale=" +
                    num((long long)(atc<double>(mh, 0x94d8) *
                                    1000)) +
                    " bo=" + num(atc<int>(mh, 0x485c)) +
                    " fill=" + num(fill) +
                    " outmax=" + num(omx) +
                    " sat=" + num(sat));
                // rc do_layer = jumlah clip synth; ambang
                // clip orig/rev sama (32767/-32768), beda
                // ada di fraction (dump di atas)/sum.
            }
            out("do layer=" + num(layer) + " rc=" + num(r));
            handleSnap(mh, "mh");
            // buffer output: data ptr +0x? buffer struct di handle;
            // snapshot hybrid/ssave area terkuantisasi
            out("hybrid " +
                doubleDump((const double*)(mh + 8), 576));
            out("ssave " +
                doubleDump((const double*)(mh + 0x4a80), 64));
            mpgDelete[side](mh);
        };
    };
    for (int layer = 1; layer <= 3; ++layer)
        script(c, {"do layer=" + num(layer)}, {},
               "mpg do_layer" + num(layer), doScript(layer));

    // III_dequantize_sample fabrikasi gr_info + bitstream handle
    auto deqScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            // init tabel dulu (setup klaim case ini)
            initL3[side]();
            unsigned char* mh =
                (unsigned char*)fab.zeroObj(0xb820);
            unsigned char* bs = fab.bytes(4096);
            fillPattern(bs, 4096, 21);
            at<void*>(mh, 0x94b8) = bs;      // wordpointer
            at<int>(mh, 0x94b0) = 0;         // bitindex
            at<int>(mh, 0xb578 + 8) = 0x20;  // p.flags QUIET
            // longLimit/shortLimit/gainpow2 pola kecil
            for (int i = 0; i < 64; ++i) {
                at<int>(mh, 0x4ab8 + i * 4) = i;
                at<int>(mh, 0x4df4 + i * 4) = i;
            }
            double* xr = fab.obj<double>(32 * 18);
            for (int i = 0; i < 32 * 18; ++i) xr[i] = -777.0;
            int* scf = fab.obj<int>(64);
            for (int i = 0; i < 64; ++i) scf[i] = i % 8;
            unsigned char* gr =
                (unsigned char*)fab.zeroObj(0x70);
            double* pow2gain = fab.obj<double>(256);
            double* fullGain = fab.obj<double>(3 * 256);
            for (int i = 0; i < 256; ++i) pow2gain[i] = 0.5 + i * 0.01;
            for (int i = 0; i < 3 * 256; ++i)
                fullGain[i] = 0.25 + (i % 64) * 0.01;
            at<int>(gr, 0x4) = 800;   // part2_3_length
            at<int>(gr, 0x8) = kind == 2 ? 40 : 120; // big_values
            at<int>(gr, 0x10) = kind == 1 ? 2 : 0;   // block_type
            at<int>(gr, 0x14) = kind == 1 ? 1 : 0;   // mixed
            at<int>(gr, 0x18) = 5;    // table_select[0]
            at<int>(gr, 0x1c) = 9;
            at<int>(gr, 0x20) = 16;
            at<int>(gr, 0x38) = 36;   // region1start
            at<int>(gr, 0x3c) = 72;   // region2start
            at<int>(gr, 0x40) = kind == 3 ? 1 : 0; // preflag
            at<int>(gr, 0x44) = 0;    // scalefac_scale
            at<int>(gr, 0x48) = 0;    // count1table_select
            at<void*>(gr, 0x50) = fullGain;
            at<void*>(gr, 0x58) = fullGain + 256;
            at<void*>(gr, 0x60) = fullGain + 512;
            at<void*>(gr, 0x68) = pow2gain;
            g_pre.mutateMode = 955;
            g_mutateHook = [&](int) {
                xr[0] = 123.5;
                out("mutasi xr[0]");
            };
            int r = callClaim([&] {
                return deq[side](mh, xr, scf, gr, 0, 100);
            });
            out("deq kind=" + num(kind) + " rc=" + num(r) +
                " maxband=" + num(atc<int>(gr, 0x24)) + "," +
                num(atc<int>(gr, 0x28)) + "," +
                num(atc<int>(gr, 0x2c)) +
                " maxbandl=" + num(atc<int>(gr, 0x30)) +
                " maxb=" + num(atc<int>(gr, 0x34)) +
                " bitindex=" + num(atc<int>(mh, 0x94b0)));
            out("xr " + doubleDump(xr, 32 * 18));
        };
    };
    for (int k = 0; k < 4; ++k)
        script(c, {"deq kind=" + num(k)}, {},
               "mpg dequantize " + num(k), deqScript(k));
}

// ---------------------------------------------------------- alc
int g_openPlaybackRc = 0;
bool g_openSetsName = true;
Fab* g_alcFab = nullptr;
int rec_openPlayback(void* dev, const char* name) {
    RecGuard recGuard;
    unsigned char* d = (unsigned char*)dev;
    int r = g_openPlaybackRc;
    recOut("OpenPlayback(dev=" + ptrTag(dev) +
           ",name=" + strTag(name) +
           ",freq=" + num(atc<unsigned>(d, 0x34)) +
           ",update=" + num(atc<unsigned>(d, 0x38)) +
           ",numUpdates=" + num(atc<unsigned>(d, 0x3c)) +
           ",chans=" + hex32(atc<unsigned>(d, 0x40)) +
           ",type=" + hex32(atc<unsigned>(d, 0x44)) + ")=" + num(r));
    if (r == 0 && g_openSetsName && g_alcFab &&
        !atc<void*>(d, 0x48))
        at<void*>(d, 0x48) = g_alcFab->str("Fab Device");
    tryMutate({1250});
    return r;
}
void rec_closePlayback(void* dev) {
    RecGuard recGuard;
    recOut("ClosePlayback(dev=" + ptrTag(dev) + ")");
    tryMutate({1251});
}
int rec_probeSilent(int) { return 1; } // model rev, tidak dilog
void rec_loopbackInitSilent(void*) {}  // orig saja, tidak dilog

void case_batch3_alc(dt::Ctx& c) {
    void *oInitCfg, *rInitCfg, *oOpen, *rOpen, *oHrtf, *rHrtf;
    bool ok = true;
    ok &= claimFn(c, "alc_initconfig", 0x2FDB94, oInitCfg,
                  rInitCfg);
    ok &= claimFn(c, "alcOpenDevice", 0x2FCFF0, oOpen, rOpen);
    ok &= claimFn(c, "GetHrtf", 0x301A00, oHrtf, rHrtf);
    if (!ok) return;
    using VoidFn = void (*)();
    using OpenFn = void* (*)(const char*);
    using HrtfFn = void* (*)(void*);
    VoidFn initCfg[2] = {(VoidFn)oInitCfg, (VoidFn)rInitCfg};
    OpenFn openDev[2] = {(OpenFn)oOpen, (OpenFn)rOpen};
    HrtfFn getHrtf[2] = {(HrtfFn)oHrtf, (HrtfFn)rHrtf};
    Sides sides;
    auto patch = [&](std::initializer_list<const char*> names,
                     void* v, bool ro, bool rr, const char* what) {
        ok &= patchSink(c, sides, oOpen, rOpen, names, v, ro, rr,
                        what);
    };
    patch({"getenv"}, (void*)rec_getenv, true, true, "got getenv");
    patch({"fopen"}, (void*)rec_fopen, false, false, "got fopen");
    patch({"powf"}, (void*)rec_powf, false, false, "got powf");
    patch({"strcasecmp"}, (void*)rec_strcasecmp, false, false,
          "got strcasecmp");
    patch({"strcasestr"}, (void*)rec_strcasestr, false, false,
          "got strcasestr");
    patch({"strtol"}, (void*)rec_strtol, false, false,
          "got strtol");
    patch({"strtod"}, (void*)rec_strtod, false, false,
          "got strtod");
    patch({"pthread_once"}, (void*)rec_pthread_once, true, true,
          "got pthread_once");
    patch({"malloc"}, (void*)rec_malloc, false, false,
          "got malloc");
    patch({"calloc"}, (void*)rec_calloc, false, false,
          "got calloc");
    patch({"free"}, (void*)rec_free, false, false, "got free");
    patch({"strdup"}, (void*)rec_strdup, false, false,
          "got strdup");
    patch({"raise"}, (void*)rec_raise, false, false, "got raise");
    patch({"__android_log_print"}, (void*)rec_android_log, false,
          false, "got android_log");
    // Batch49: al_print fputs/fflush(LogFile) sink.
    patch({"fputs"}, (void*)rec_fputs, false, false,
          "got fputs");
    patch({"fflush"}, (void*)rec_fflush, false, false,
          "got fflush");
    if (!ok) return;

    GlobalGuard guard;
    GlobalSlot logLevel, logFile, cpuCaps, defResampler,
        reverbBoost, emulateEax, trapErr, disabledFx, deviceList,
        lastNullErr, loadedHrtfs, cfgBlocks, cfgCount, mobGlobals,
        playbackPtr, capturePtr, backendListPtr, loopbackPtr,
        hrtfPathList;
    ok &= resolveGlobal(c, 0x85D958, {"rev_LogLevel"}, 4,
                        "LogLevel", logLevel, guard);
    ok &= resolveGlobal(c, 0xD3DE70, {"rev_LogFile"}, 8, "LogFile",
                        logFile, guard);
    ok &= resolveGlobal(c, 0x8B4104, {"rev_CPUCapFlags"}, 4,
                        "CPUCapFlags", cpuCaps, guard);
    ok &= resolveGlobal(c, 0x85DC3C, {"rev_DefaultResampler"}, 4,
                        "DefaultResampler", defResampler, guard);
    ok &= resolveGlobal(c, 0x85DC38, {"rev_ReverbBoost"}, 4,
                        "ReverbBoost", reverbBoost, guard);
    ok &= resolveGlobal(c, 0x8B45FC, {"rev_EmulateEAXReverb"}, 1,
                        "EmulateEAXReverb", emulateEax, guard);
    ok &= resolveGlobal(c, 0x8B45FD, {"rev_TrapALError"}, 1,
                        "TrapALError", trapErr, guard);
    ok &= resolveGlobal(c, 0xD3DE80, {"rev_DisabledEffects"}, 15,
                        "DisabledEffects", disabledFx, guard);
    ok &= resolveGlobal(c, 0x8B41E8, {"rev_DeviceList"}, 8,
                        "DeviceList", deviceList, guard);
    ok &= resolveGlobal(c, 0x8B40E8, {"rev_LastNullDeviceError"},
                        4, "LastNullDeviceError", lastNullErr,
                        guard);
    ok &= resolveGlobal(
        c, 0x8B4640,
        {"rev_LoadedHrtfs", "rev__ZN12_GLOBAL__N_19gHrtfListE"}, 8,
        "LoadedHrtfs", loadedHrtfs, guard);
    ok &= resolveGlobal(c, 0x8B41F0, {"rev_cfgBlocks"}, 8,
                        "cfgBlocks", cfgBlocks, guard);
    ok &= resolveGlobal(c, 0x8B41F8, {"rev_cfgCount"}, 4,
                        "cfgCount", cfgCount, guard);
    ok &= resolveGlobal(c, 0xD3DE50, {"rev_g_mob_configGlobals"},
                        8, "g_mob_configGlobals", mobGlobals,
                        guard);
    // Pointer backend rev saja; orig struct inline manual.
    auto resolveRevPtr = [&](const char* revName, const char* name,
                             GlobalSlot& g) {
        g.p[0] = nullptr;
        g.p[1] = c.revNamedFn(revName);
        g.size = 8;
        bool good = g.p[1] != nullptr;
        c.check(good, (std::string("global ") + name).c_str());
        if (good) {
            g.saved[1].assign((unsigned char*)g.p[1],
                              (unsigned char*)g.p[1] + 8);
            g.saved[0].clear();
            // restore manual di bawah (saved[0] kosong)
        }
        return good;
    };
    ok &= resolveRevPtr("rev_PlaybackBackend", "PlaybackBackend",
                        playbackPtr);
    ok &= resolveRevPtr("rev_CaptureBackend", "CaptureBackend",
                        capturePtr);
    ok &= resolveRevPtr("rev_BackendList", "BackendList",
                        backendListPtr);
    backendListPtr.size = 64;
    if (backendListPtr.p[1])
        backendListPtr.saved[1].assign(
            (unsigned char*)backendListPtr.p[1],
            (unsigned char*)backendListPtr.p[1] + 64);
    ok &= resolveRevPtr("rev_BackendLoopback", "BackendLoopback",
                        loopbackPtr);
    ok &= resolveRevPtr("rev_L37HrtfPathList", "L37HrtfPathList",
                        hrtfPathList);
    if (!ok) return;
    // Orig struct inline: simpan/pulihkan manual.
    struct OrigGlobals {
        std::vector<unsigned char> playback, capture, list,
            loopback;
        unsigned char* base = nullptr;
        void save(uintptr_t b) {
            base = (unsigned char*)b;
            playback.assign(base + 0x8B3FA0, base + 0x8B3FA0 + 0x90);
            capture.assign(base + 0x8B4030, base + 0x8B4030 + 0x90);
            list.assign(base + 0x85D968, base + 0x85D968 + 0x240);
            loopback.assign(base + 0x85DBA8,
                            base + 0x85DBA8 + 0x90);
        }
        ~OrigGlobals() {
            if (!base) return;
            std::memcpy(base + 0x8B3FA0, playback.data(), 0x90);
            std::memcpy(base + 0x8B4030, capture.data(), 0x90);
            std::memcpy(base + 0x85D968, list.data(), 0x240);
            std::memcpy(base + 0x85DBA8, loopback.data(), 0x90);
        }
    } origGlobals;
    origGlobals.save(g_origBase);
    struct RevPtrGuard {
        GlobalSlot* slots[5];
        ~RevPtrGuard() {
            for (auto* s : slots)
                if (s->p[1] && !s->saved[1].empty())
                    std::memcpy(s->p[1], s->saved[1].data(),
                                s->saved[1].size());
        }
    } revGuard{{&playbackPtr, &capturePtr, &backendListPtr,
                &loopbackPtr, &hrtfPathList}};

    auto seedCommon = [&](int side) {
        logLevel.v<int>(side) = 1;
        // Batch49: LogFile sesudah alc_init adalah stderr,
        // bukan null. Seed null + mutasi logLevel ^0x10
        // (>=3) -> al_print fputs(NULL) abort sig6 kedua
        // sisi sesudah getenv LOGFILE (batch48 alc f14).
        logFile.v<void*>(side) = (void*)stderr;
        cpuCaps.v<unsigned>(side) = 0;
        defResampler.v<int>(side) = 1;
        reverbBoost.v<float>(side) = 1.0f;
        emulateEax.v<unsigned char>(side) = 0;
        trapErr.v<unsigned char>(side) = 0;
        std::memset(disabledFx.p[side], 0, 15);
        deviceList.v<void*>(side) = nullptr;
        lastNullErr.v<int>(side) = 0;
        loadedHrtfs.v<void*>(side) = nullptr;
        cfgBlocks.v<void*>(side) = nullptr;
        cfgCount.v<unsigned>(side) = 0;
        mobGlobals.v<void*>(side) = nullptr;
        if (side == 1) hrtfPathList.v<void*>(1) = nullptr;
    };
    // Backend fabrikasi: orig inline struct, rev pointer+funcs.
    auto seedBackend = [&](Fab& fab, int side, bool playback,
                           bool capture) {
        g_alcFab = &fab;
        if (side == 0) {
            unsigned char* list =
                (unsigned char*)g_origBase + 0x85D968;
            std::memset(list, 0, 0x240);
            at<void*>(list, 0) = fab.str("fab-backend");
            // Batch52: init orig di list+8 wajib ada; tanpa
            // ini loop init orig berhenti dan Playback/
            // Capture orig kosong, sedangkan probe rev
            // silent return 1 mengisi keduanya.
            at<void*>(list, 0x8) = (void*)rec_probeSilent;
            if (playback) {
                at<void*>(list, 0x20) =
                    (void*)rec_openPlayback;
                at<void*>(list, 0x28) =
                    (void*)rec_closePlayback;
            }
            if (capture) {
                at<void*>(list, 0x48) =
                    (void*)rec_openPlayback;
                at<void*>(list, 0x50) =
                    (void*)rec_closePlayback;
            }
            unsigned char* lb =
                (unsigned char*)g_origBase + 0x85DBA8;
            std::memset(lb, 0, 0x90);
            at<void*>(lb, 0) = fab.str("loopback");
            at<void*>(lb, 8) = (void*)rec_loopbackInitSilent;
            // Playback/Capture struct kosong sebelum initconfig
            std::memset((unsigned char*)g_origBase + 0x8B3FA0, 0,
                        0x90);
            std::memset((unsigned char*)g_origBase + 0x8B4030, 0,
                        0x90);
        } else {
            unsigned char* funcs =
                (unsigned char*)fab.zeroObj(0x70);
            if (playback) {
                at<void*>(funcs, 0) = (void*)rec_openPlayback;
                at<void*>(funcs, 8) = (void*)rec_closePlayback;
            }
            if (capture) {
                // BackendFuncs DWARF (batch4 L32 reorder):
                // OpenCapture 0x28, CloseCapture 0x30.
                at<void*>(funcs, 0x28) =
                    (void*)rec_openPlayback;
                at<void*>(funcs, 0x30) =
                    (void*)rec_closePlayback;
            }
            unsigned char* backend =
                (unsigned char*)fab.zeroObj(0x20);
            at<void*>(backend, 0) = fab.str("fab-backend");
            at<void*>(backend, 8) = funcs;
            at<void*>(backend, 0x18) = (void*)rec_probeSilent;
            unsigned char* bl =
                (unsigned char*)backendListPtr.p[1];
            std::memset(bl, 0, 64);
            at<void*>(bl, 0) = backend;
            playbackPtr.v<void*>(1) = nullptr;
            capturePtr.v<void*>(1) = nullptr;
        }
    };
    auto backendName = [&](int side, bool playback) -> std::string {
        const char* name = nullptr;
        if (side == 0) {
            unsigned char* s = (unsigned char*)g_origBase +
                (playback ? 0x8B3FA0 : 0x8B4030);
            name = atc<const char*>(s, 0);
        } else {
            unsigned char* b = playback
                ? (unsigned char*)playbackPtr.v<void*>(1)
                : (unsigned char*)capturePtr.v<void*>(1);
            if (b) name = atc<const char*>(b, 0);
        }
        return strTag(name);
    };
    auto alcSnap = [&](int side, const char* tag) {
        // DisabledEffects byte array [0..4] kedua sisi
        // (batch52: rev bukan bitmask lagi).
        unsigned disabled = 0;
        const unsigned char* d =
            (const unsigned char*)disabledFx.p[side];
        for (int i = 0; i < 5; ++i)
            if (d[i]) disabled |= 1u << i;
        float rb = reverbBoost.v<float>(side);
        unsigned rbBits;
        std::memcpy(&rbBits, &rb, 4);
        out(std::string(tag) +
            " logLevel=" + num(logLevel.v<int>(side)) +
            " cpuCaps=" + hex32(cpuCaps.v<unsigned>(side)) +
            " resampler=" + num(defResampler.v<int>(side)) +
            " reverbBoost=" + hex32(rbBits) +
            " emulate=" + num(emulateEax.v<unsigned char>(side)) +
            " trap=" + num(trapErr.v<unsigned char>(side)) +
            " disabled=" + hex32(disabled) +
            " playback=" + backendName(side, true) +
            " capture=" + backendName(side, false) +
            " logFile=" + ptrTag(logFile.v<void*>(side)) +
            " lastNull=" + hex32((unsigned)lastNullErr.v<int>(side)));
    };

    // alc_initconfig
    auto initCfgScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            seedCommon(side);
            seedBackend(fab, side, kind != 3, kind != 2);
            if (kind == 1) {
                g_pre.envVal[0] = "3";          // LOGLEVEL
                g_pre.envVal[1] = "/tmp/fab.log"; // LOGFILE
                g_pre.envVal[2] = "true";       // TRAP_ALC
                g_pre.envVal[5] = "fab-backend"; // DRIVERS
            } else if (kind == 2) {
                g_pre.envVal[0] = "0";
                g_pre.envVal[5] = "other-driver";
            } else if (kind == 3) {
                g_pre.envVal[3] = "1"; // TRAP_ERROR fallback
            }
            g_pre.mutateMode = 932; // getenv
            g_mutateHook = [&](int) {
                logLevel.v<int>(side) ^= 0x10;
                out("mutasi logLevel");
            };
            callClaimVoid([&] { initCfg[side](); });
            out("initcfg kind=" + num(kind));
            alcSnap(side, "initcfg");
        };
    };
    for (int k = 0; k < 4; ++k)
        script(c, {"initcfg kind=" + num(k)}, {},
               "alc_initconfig " + num(k), initCfgScript(k));

    // alcOpenDevice: initconfig setup klaim case ini (pthread_once
    // direkam, initconfig dipanggil langsung sebagai setup).
    auto openScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            seedCommon(side);
            seedBackend(fab, side, kind != 4, true);
            initCfg[side](); // setup, diungkap
            g_openPlaybackRc = kind == 2 ? 0xa004 : 0;
            g_openSetsName = kind != 3;
            const char* name = kind == 0   ? nullptr
                               : kind == 1 ? "Fab Device"
                               : kind == 5 ? "OpenAL Soft"
                                           : "fab-backend";
            g_pre.mutateMode = 1250; // OpenPlayback
            g_mutateHook = [&](int) {
                lastNullErr.v<int>(side) ^= 0x55;
                out("mutasi lastNull");
            };
            void* dev = callClaim([&] { return openDev[side](name); });
            out("open kind=" + num(kind) +
                " dev=" + num(dev != nullptr));
            if (dev) {
                unsigned char* d = (unsigned char*)dev;
                out("dev ref=" + num(atc<int>(d, 0)) +
                    " connected=" + num(atc<int>(d, 4)) +
                    " type=" + num(atc<int>(d, 8)) +
                    " freq=" + num(atc<unsigned>(d, 0x34)) +
                    " update=" + num(atc<unsigned>(d, 0x38)) +
                    " numUpdates=" + num(atc<unsigned>(d, 0x3c)) +
                    " chans=" + hex32(atc<unsigned>(d, 0x40)) +
                    " fmtType=" + hex32(atc<unsigned>(d, 0x44)) +
                    " name=" + strTag(atc<const char*>(d, 0x48)) +
                    " lastErr=" + hex32(atc<unsigned>(d, 0x50)) +
                    " maxSources=" + num(atc<unsigned>(d, 0x54)) +
                    " auxMax=" + num(atc<unsigned>(d, 0x58)) +
                    " mono=" + num(atc<unsigned>(d, 0x5c)) +
                    " flags=" + hex32(atc<unsigned>(d, 0xf4)) +
                    " inList=" +
                    num(deviceList.v<void*>(side) == dev));
            }
            alcSnap(side, "open");
        };
    };
    for (int k = 0; k < 6; ++k)
        script(c, {"open kind=" + num(k)}, {},
               "alcOpenDevice " + num(k), openScript(k));

    // GetHrtf
    auto hrtfScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            seedCommon(side);
            // Batch60: seed state backend deterministik.
            // hrtfScript dulu tak seedBackend, jadi snap
            // playback/capture membaca sisa skrip open
            // sebelumnya: orig nama "" (pointer fabrikasi
            // basi), rev NULL (batch59 GetHrtf 0 @3, 5
            // failure = 5 kind hrtf). GetHrtf tak membaca
            // backend; nolkan kedua sisi seperti
            // seedBackend pra-initconfig.
            if (side == 0) {
                std::memset((unsigned char*)g_origBase +
                                0x8B3FA0,
                            0, 0x90);
                std::memset((unsigned char*)g_origBase +
                                0x8B4030,
                            0, 0x90);
            } else {
                playbackPtr.v<void*>(1) = nullptr;
                capturePtr.v<void*>(1) = nullptr;
            }
            unsigned char* dev =
                (unsigned char*)fab.zeroObj(0x16220);
            at<unsigned>(dev, 0x34) =
                kind == 2 ? 22050 : 44100; // Frequency
            at<unsigned>(dev, 0x40) =
                kind == 3 ? 0x1500 : 0x1501; // FmtChans mono/stereo
            if (kind == 0 || kind == 4) { // list hit/miss
                unsigned char* h =
                    (unsigned char*)fab.zeroObj(0x38);
                at<unsigned>(h, 0) = kind == 0 ? 44100 : 48000;
                at<unsigned>(h, 4) = 32;  // irSize
                at<unsigned>(h, 8) = 19;  // evCount
                // Batch61: azCount (0x10) adalah pointer
                // array uint8 per elevasi, bukan int
                // (L37Hrtf azCount@0x10, evOffset@0x18,
                // coeffs@0x20, delays@0x28). Seed lama
                // menulis int 24 di slot pointer dan dump
                // membacanya sebagai unsigned: kind0 cocok
                // semu, kind1/4 builtin membaca bit bawah
                // pointer tabel (batch60 azCount orig
                // 570233644 rev 392560832).
                unsigned char* az = fab.bytes(19, true);
                for (int i = 0; i < 19; ++i)
                    az[i] = (unsigned char)(i + 1);
                at<void*>(h, 0x10) = az;
                at<void*>(h, 0x18) = fab.bytes(256, true);
                at<void*>(h, 0x20) = fab.bytes(4096, true);
                at<void*>(h, 0x28) = fab.bytes(1024, true);
                loadedHrtfs.v<void*>(side) = h;
            }
            g_pre.mutateMode = 932;
            void* r = callClaim([&] { return getHrtf[side](dev); });
            out("hrtf kind=" + num(kind) +
                " r=" + num(r != nullptr));
            if (r) {
                unsigned char* h = (unsigned char*)r;
                out("hrtf rate=" + num(atc<unsigned>(h, 0)) +
                    " irSize=" + num(atc<unsigned>(h, 4)) +
                    " evCount=" + num(atc<unsigned>(h, 8)) +
                    " azCount=" +
                    hashBytes(atc<unsigned char*>(h, 0x10), 19) +
                    " evOffset=" +
                    hashBytes(atc<unsigned char*>(h, 0x18), 38) +
                    " coeffs=" +
                    hashBytes(atc<unsigned char*>(h, 0x20), 256) +
                    " delays=" +
                    hashBytes(atc<unsigned char*>(h, 0x28), 128));
            }
            out("hrtf listHead=" +
                num(loadedHrtfs.v<void*>(side) != nullptr));
            alcSnap(side, "hrtf");
        };
    };
    for (int k = 0; k < 5; ++k)
        script(c, {"hrtf kind=" + num(k)}, {},
               "GetHrtf " + num(k), hrtfScript(k));
}

// ---------------------------------------------------------- nv/os
void rec_keyboardEvent(bool down, int code, int meta, bool unk) {
    RecGuard recGuard;
    recOut("AND_KeyboardEvent(down=" + num(down) +
           ",code=" + num(code) + ",meta=" + num(meta) +
           ",unk=" + num(unk) + ")");
    tryMutate({1260});
}
void rec_touchEvent(int action, int pointer, int x, int y) {
    RecGuard recGuard;
    recOut("AND_TouchEvent(action=" + num(action) +
           ",pointer=" + num(pointer) + ",x=" + num(x) +
           ",y=" + num(y) + ")");
    tryMutate({1261});
}
void rec_appEvent(int type, void* data) {
    RecGuard recGuard;
    recOut("OS_ApplicationEvent(type=" + num(type) +
           ",data=" + ptrTag(data) + ")");
    tryMutate({1262});
}
Fab* g_osFab = nullptr;
int g_nvFOpenMode = 0; // 0 null, 1 type1, 2 type2
void* rec_nvFOpen(const char* base, const char* name, bool user,
                  bool unk) {
    RecGuard recGuard;
    void* r = nullptr;
    if (g_nvFOpenMode) {
        unsigned char* nv =
            (unsigned char*)g_osFab->zeroObj(16);
        at<int>(nv, 0) = g_nvFOpenMode;
        at<void*>(nv, 8) = g_osFab->zeroObj(16);
        r = nv;
    }
    recOut("NvFOpen(base=" + strTag(base) +
           ",name=" + strTag(name) + ",user=" + num(user) +
           ",unk=" + num(unk) + ")=" + ptrTag(r));
    tryMutate({1263});
    return r;
}
int g_zipMode = 0; // 0 index -1, 1 hit
int rec_findFromStorage(const char* name, void** zipOut) {
    RecGuard recGuard;
    int r = -1;
    if (g_zipMode && g_osFab) {
        unsigned char* zip =
            (unsigned char*)g_osFab->zeroObj(0x40);
        at<void*>(zip, 0) = g_osFab->str("fab.zip");
        unsigned char* entries =
            (unsigned char*)g_osFab->zeroObj(0x40);
        at<int>(entries, 0) = 1234;  // entry[0].offset INFERENSI
        at<int>(entries, 4) = 567;   // entry[0].size
        at<void*>(zip, 8) = entries; // zip->entries INFERENSI
        if (zipOut) *zipOut = zip;
        r = 0;
    }
    recOut("ZIPFile::FindFromStorage(name=" + strTag(name) +
           ")=" + num(r));
    tryMutate({1264});
    return r;
}
int rec_fileSetPosition(void* handle, int pos) {
    RecGuard recGuard;
    recOut("OS_FileSetPosition(handle=" + ptrTag(handle) +
           ",pos=" + num(pos) + ")=0");
    tryMutate({1265});
    return 0;
}
void rec_deleteArray(void* p) {
    if (!recActive()) {
        // Pointer fabrikasi klaim jangan
        // di-free asli (bocor seperti lama).
        if (!isFabPtr(p)) {
            void* real = realFor("_ZdlPv");
            if (real)
                reinterpret_cast<decltype(&rec_deleteArray)>(
                    real)(p);
        }
        return;
    }
    RecGuard recGuard;
    recOut("operator delete[](" + ptrTag(p) + ")");
    tryMutate({1267});
}

void case_batch3_nvos(dt::Ctx& c) {
    void *oProc, *rProc, *oFileOpen, *rFileOpen, *oLoadProg,
        *rLoadProg;
    bool ok = true;
    ok &= claimFn(c, "_Z13ProcessEventsb", 0x31E778, oProc, rProc);
    ok &= claimFn(c,
                  "_Z11OS_FileOpen14OSFileDataAreaPPvPKc"
                  "16OSFileAccessType",
                  0x31B7CC, oFileOpen, rFileOpen);
    ok &= claimFn(c, "_Z15nv_load_programPKcS0_", 0x33170C,
                  oLoadProg, rLoadProg);
    if (!ok) return;
    using ProcFn = bool (*)(bool);
    using FileOpenFn = int (*)(int, void**, const char*, int);
    using LoadProgFn = unsigned (*)(const char*, const char*);
    ProcFn proc[2] = {(ProcFn)oProc, (ProcFn)rProc};
    FileOpenFn fileOpen[2] = {(FileOpenFn)oFileOpen,
                              (FileOpenFn)rFileOpen};
    LoadProgFn loadProg[2] = {(LoadProgFn)oLoadProg,
                              (LoadProgFn)rLoadProg};
    Sides sides;
    auto patch = [&](std::initializer_list<const char*> names,
                     void* v, bool ro, bool rr, const char* what) {
        ok &= patchSink(c, sides, oProc, rProc, names, v, ro, rr,
                        what);
    };
    // Batch49: AND_KeyboardEvent/AND_TouchEvent TIDAK lagi
    // di-GOT-rekam. Orig memanggilnya direct-bl (badan jalan:
    // keyboard -> LIB_InputEvent -> pendingChanges.Add
    // malloc(128) adalah log pertama orig batch48), rev
    // kena recorder -- asimetri akar f15. Badan verified
    // kedua sisi jalan asli sekarang (rev LibEvent kini
    // meneruskan ke LIB_InputEvent, L41); efek teramati
    // lewat malloc/OS_ApplicationEvent/snapshot. Setup
    // AND_KeyboardInitialize + reset container di bawah.
    patch({"_Z19OS_ApplicationEvent11OSEventTypePv"},
          (void*)rec_appEvent, false, false, "got OS_ApplicationEvent");
    // Batch50: NvFOpen/FindFromStorage TIDAK lagi di-GOT-
    // rekam (pola AND_KeyboardEvent batch49). Orig direct-bl
    // badan asli, rev kena recorder -- asimetri akar
    // OS_FileOpen 0 crash orig sig11 sesudah malloc(16)
    // NvFOpen (batch49 nvos f12) vs rev fabrikasi type1.
    // Badan verified kedua sisi jalan asli; fopen/mkdir/
    // malloc/free direkam kedua sisi, AAssetManager_open
    // direkam (assetNull) agar s_manager null tidak crash
    // di libandroid, storageFiles di-nolkan per skrip agar
    // FindFromStorage deterministik miss.
    // Batch54: load_file TIDAK lagi recorder rev saja
    // (pola NvFOpen batch50). Batch53 nv_load_program0
    // crash orig sig11 sesudah fopen("/storage/shader/
    // fab.vert")=H+16: badan load_file orig asli
    // ftell(FILE fabrikasi fopen recorder), rev kena
    // recorder load_file. Badan kedua sisi jalan asli
    // sekarang; ftell/fseek/fread/fclose direkam
    // fabrikasi-aman, operator new[] ke rec_malloc agar
    // buffer shader heap-tag deterministik.
    patch({"AAssetManager_open"}, (void*)rec_AAssetManager_open,
          false, false, "got AAssetManager_open");
    patch({"_Z18OS_FileSetPositionPvi"}, (void*)rec_fileSetPosition,
          false, false, "got OS_FileSetPosition");
    patch({"ftell"}, (void*)rec_ftell, false, false,
          "got ftell");
    patch({"fseek"}, (void*)rec_fseek, false, false,
          "got fseek");
    patch({"fread"}, (void*)rec_fread, false, false,
          "got fread");
    patch({"fclose"}, (void*)rec_fclose, false, false,
          "got fclose");
    patch({"_Znam", "_Znwm"}, (void*)rec_malloc, false, false,
          "got operator new[]");
    patch({"malloc"}, (void*)rec_malloc, false, false,
          "got malloc");
    patch({"free"}, (void*)rec_free, false, false, "got free");
    patch({"strdup"}, (void*)rec_strdup, false, false,
          "got strdup");
    patch({"fopen"}, (void*)rec_fopen, false, false, "got fopen");
    patch({"mkdir"}, (void*)rec_mkdir, false, false, "got mkdir");
    patch({"usleep"}, (void*)rec_usleep, false, false,
          "got usleep");
    patch({"pthread_mutex_lock"}, (void*)rec_mutex_lock, false,
          false, "got mutex_lock");
    patch({"pthread_mutex_unlock"}, (void*)rec_mutex_unlock,
          false, false, "got mutex_unlock");
    patch({"pthread_cond_signal"}, (void*)rec_cond_signal, false,
          false, "got cond_signal");
    patch({"pthread_cond_wait"}, (void*)rec_cond_wait, false,
          false, "got cond_wait");
    patch({"__android_log_print"}, (void*)rec_android_log, false,
          false, "got android_log");
    patch({"glGetString"}, (void*)rec_glGetString, true, true,
          "got glGetString");
    patch({"glCreateShader"}, (void*)rec_glCreateShader, true,
          true, "got glCreateShader");
    patch({"glCreateProgram"}, (void*)rec_glCreateProgram, true,
          true, "got glCreateProgram");
    patch({"glAttachShader"}, (void*)rec_glAttachShader, true,
          true, "got glAttachShader");
    patch({"glShaderSource"}, (void*)rec_glShaderSource, true,
          true, "got glShaderSource");
    patch({"glCompileShader"}, (void*)rec_glCompileShader, true,
          true, "got glCompileShader");
    patch({"glGetShaderiv"}, (void*)rec_glGetShaderiv, false,
          false, "got glGetShaderiv");
    patch({"glGetShaderInfoLog"}, (void*)rec_glGetShaderInfoLog,
          false, false, "got glGetShaderInfoLog");
    patch({"glLinkProgram"}, (void*)rec_glLinkProgram, true, true,
          "got glLinkProgram");
    patch({"glGetProgramiv"}, (void*)rec_glGetProgramiv, false,
          false, "got glGetProgramiv");
    patch({"glGetProgramInfoLog"}, (void*)rec_glGetProgramInfoLog,
          false, false, "got glGetProgramInfoLog");
    patch({"_ZdaPv", "_ZdlPv"}, (void*)rec_deleteArray, false,
          false, "got operator delete[]");
    if (!ok) return;

    GlobalGuard guard;
    GlobalSlot queue, paused, wasPaused, multiplayer, winSize,
        accel, eglCtx, initGfx, basePath, storageRoot,
        firstAsync, fileMutex;
    ok &= resolveGlobal(
        c, 0x8B6108, {"rev__ZN12_GLOBAL__N_112s_eventQueueE"},
        0x18A8, "s_eventQueue", queue, guard);
    ok &= resolveGlobal(c, 0x85DC5C, {"rev_IsAndroidPaused"}, 4,
                        "IsAndroidPaused", paused, guard);
    ok &= resolveGlobal(c, 0x8B4E84, {"rev_WasAndroidPaused"}, 4,
                        "WasAndroidPaused", wasPaused, guard);
    ok &= resolveGlobal(c, 0x8B4E94,
                        {"rev_IsAndroidInMultiplayer"}, 4,
                        "IsAndroidInMultiplayer", multiplayer,
                        guard);
    ok &= resolveGlobal(c, 0x85DC54, {"rev_windowSize"}, 8,
                        "windowSize", winSize, guard);
    ok &= resolveGlobal(c, 0x8B4918, {"rev_accelerometerValues"},
                        12, "accelerometerValues", accel, guard);
    ok &= resolveGlobal(c, 0x8B4E88, {"rev_AndroidEGLContext"}, 8,
                        "AndroidEGLContext", eglCtx, guard);
    ok &= resolveGlobal(c, 0x8B4E90, {"rev_IsInitGraphics"}, 1,
                        "IsInitGraphics", initGfx, guard);
    ok &= resolveGlobal(c, 0x8B4690, {"rev_BasePath"}, 8,
                        "BasePath", basePath, guard);
    ok &= resolveGlobal(c, 0x8B46A8, {"rev_StorageRootBuffer"},
                        0x200, "StorageRootBuffer", storageRoot,
                        guard);
    ok &= resolveGlobal(c, 0x8B46A0,
                        {"rev__ZN11AndroidFile14firstAsyncFileE"},
                        8, "firstAsyncFile", firstAsync, guard);
    ok &= resolveGlobal(c, 0x8B4698, {"rev_fileMutex"}, 8,
                        "fileMutex", fileMutex, guard);
    GlobalSlot storageFiles, sManager;
    ok &= resolveGlobal(c, 0x8B5010,
                        {"rev__ZN7ZIPFile12storageFilesE"}, 16,
                        "storageFiles", storageFiles, guard);
    ok &= resolveGlobal(c, 0x8B60B0,
                        {"rev__ZN12_GLOBAL__N_19s_managerE"}, 8,
                        "s_manager", sManager, guard);
    // Batch49: container input yang disentuh badan
    // keyboard/touch/LIB_InputEvent; di-nolkan per skrip
    // agar kapasitas pendingChanges deterministik.
    GlobalSlot keysG, pointersG, pointsG;
    ok &= resolveGlobal(c, 0x8B5208, {"rev_keys"}, 2152, "keys",
                        keysG, guard);
    ok &= resolveGlobal(c, 0x8B5028, {"rev_pointers"}, 480,
                        "pointers", pointersG, guard);
    ok &= resolveGlobal(c, 0x8B4EBC, {"rev_Points"}, 56,
                        "Points", pointsG, guard);
    void *oKbInit, *rKbInit;
    ok &= setupFn(c, "_Z22AND_KeyboardInitializev", oKbInit,
                  rKbInit);
    if (!ok) return;
    using VoidFn2 = void (*)();
    VoidFn2 kbInit[2] = {(VoidFn2)oKbInit, (VoidFn2)rKbInit};

    // ProcessEvents: seed queue langsung.
    // NVEvent 0x18: type0, data+4. Queue: nextInsert0 head4
    // mutex8 nativeSync0x30 javaSync0x64 waitTypes0x98 count0xa0
    // processingPause0xa4 events0xa8[256].
    auto procScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            g_osFab = &fab;
            unsigned char* q = (unsigned char*)queue.p[side];
            std::memset(q, 0, 0x18A8);
            std::memset(keysG.p[side], 0, 2152);
            std::memset(pointersG.p[side], 0, 480);
            std::memset(pointsG.p[side], 0, 56);
            kbInit[side](); // setup, diungkap
            paused.v<int>(side) = kind == 4 ? 1 : 0;
            wasPaused.v<int>(side) = 0;
            multiplayer.v<int>(side) = kind == 5 ? 1 : 0;
            at<int>(winSize.p[side], 0) = 1024;
            at<int>(winSize.p[side], 4) = 600;
            std::memset(accel.p[side], 0, 12);
            eglCtx.v<void*>(side) = fab.zeroObj(0x30);
            initGfx.v<unsigned char>(side) = 0;
            struct Ev { int type; int a, b, cc, d, e, f; };
            std::vector<Ev> evs;
            if (kind == 0) { // key down/up + quit
                evs = {{1, 1, 42, 3, 0, 0, 0},
                       {1, 0, 42, 0, 0, 0, 0},
                       {7, 0, 0, 0, 0, 0, 0}};
            } else if (kind == 1) { // multitouch down/move/up
                // action = p0 | p1<<8; x1 y1 x2 y2 float bits
                auto fb = [](float v) {
                    int i; std::memcpy(&i, &v, 4); return i;
                };
                evs = {{4, 2 | (2 << 8), fb(100), fb(200),
                        fb(300), fb(400), 0},
                       {4, 3 | (3 << 8), fb(110), fb(210),
                        fb(310), fb(410), 0},
                       {4, 1 | (1 << 8), fb(110), fb(210),
                        fb(310), fb(410), 0},
                       {4, 1 | (1 << 8), fb(110), fb(210),
                        fb(310), fb(410), 0}}; // UP berulang ditekan
            } else if (kind == 2) { // accel + window size + lomem
                auto fb = [](float v) {
                    int i; std::memcpy(&i, &v, 4); return i;
                };
                evs = {{5, fb(1.5f), fb(-2.5f), fb(9.75f), 0, 0, 0},
                       {6, 1920, 1080, 0, 0, 0, 0},
                       {10, 0, 0, 0, 0, 0, 0},
                       {2, 65, 0, 0, 0, 0, 0}}; // char diabaikan
            } else if (kind == 3) { // pause lalu resume
                evs = {{8, 0, 0, 0, 0, 0, 0},
                       {8, 0, 0, 0, 0, 0, 0},
                       {9, 0, 0, 0, 0, 0, 0},
                       {9, 0, 0, 0, 0, 0, 0}};
            } else if (kind == 4) { // paused: wait=1, queue kosong
                evs = {};
            } else { // multiplayer paused + key
                paused.v<int>(side) = 1;
                evs = {{1, 1, 7, 0, 0, 0, 0}};
            }
            int n = (int)evs.size();
            at<int>(q, 0) = n;     // nextInsert
            at<int>(q, 4) = 0;     // head
            at<int>(q, 0xa0) = n;  // count
            for (int i = 0; i < n; ++i) {
                unsigned char* e = q + 0xa8 + i * 0x18;
                at<int>(e, 0) = evs[i].type;
                at<int>(e, 4) = evs[i].a;
                at<int>(e, 8) = evs[i].b;
                at<int>(e, 0xc) = evs[i].cc;
                at<int>(e, 0x10) = evs[i].d;
                at<int>(e, 0x14) = evs[i].e;
            }
            g_pre.mutateMode = 1260;
            g_mutateHook = [&](int) {
                wasPaused.v<int>(side) ^= 0x55;
                out("mutasi wasPaused");
            };
            bool r = callClaim([&] { return proc[side](true); });
            // Batch49: mutasi eksplisit antar klaim (sink
            // keyboard recorder sudah tidak ada).
            tryMutate({1260});
            float acc[3];
            std::memcpy(acc, accel.p[side], 12);
            out("proc kind=" + num(kind) + " r=" + num(r) +
                " paused=" + num(paused.v<int>(side)) +
                " was=" + num(wasPaused.v<int>(side)) +
                " win=" + num(atc<int>(winSize.p[side], 0)) +
                "x" + num(atc<int>(winSize.p[side], 4)) +
                " accel=" + floatDump(acc, 3) +
                " qcount=" + num(atc<int>(q, 0xa0)) +
                " qhead=" + num(atc<int>(q, 4)));
        };
    };
    for (int k = 0; k < 6; ++k)
        script(c, {"proc kind=" + num(k)}, {},
               "ProcessEvents " + num(k), procScript(k));

    // OS_FileOpen
    auto fileScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            g_osFab = &fab;
            basePath.v<void*>(side) =
                kind == 6 ? nullptr : fab.str("base/");
            std::memset(storageRoot.p[side], 0, 0x200);
            std::strcpy((char*)storageRoot.p[side], "/storage");
            firstAsync.v<void*>(side) = nullptr;
            fileMutex.v<void*>(side) = fab.zeroObj(0x30);
            std::memset(storageFiles.p[side], 0, 16);
            sManager.v<void*>(side) = nullptr;
            g_pre.assetNull = 1;
            g_nvFOpenMode = 0;
            g_zipMode = 0;
            int area = 0, access = 0; // Game, Read
            const char* name = "data/file.txt";
            if (kind == 0) { g_nvFOpenMode = 1; }
            else if (kind == 1) { // User Write fopen
                area = 1; access = 1; name = "./save.dat  ";
            } else if (kind == 2) { // ReadWrite fallback wb+
                area = 1; access = 2; name = "rw.dat";
                g_pre.cbRetL[0] = 1; // fopen rb+ gagal, wb+ sukses
            } else if (kind == 3) { // AsyncRead type1 -> daftar
                access = 3; g_nvFOpenMode = 1;
            } else if (kind == 4) { // zip fallback rekursi
                g_zipMode = 1;
            } else if (kind == 5) { // gagal total
                name = "missing.bin";
            } else if (kind == 6) { // BasePath null, backslash
                g_nvFOpenMode = 2; name = ".\\dir\\file.txt";
            } else { // access > 3
                access = 9;
            }
            // Batch50: mutasi lewat fopen recorder (1310),
            // bukan NvFOpen recorder (1263, sudah dilepas).
            g_pre.mutateMode = 1310;
            g_mutateHook = [&](int) {
                firstAsync.v<void*>(side) = fab.zeroObj(8);
                out("mutasi firstAsync");
            };
            void* outHandle = (void*)(uintptr_t)0xdead;
            int r = callClaim([&] {
                return fileOpen[side](area, &outHandle, name,
                                      access);
            });
            out("file kind=" + num(kind) + " rc=" + num(r) +
                " handle=" + num(outHandle != nullptr &&
                                 outHandle !=
                                     (void*)(uintptr_t)0xdead));
            if (outHandle &&
                outHandle != (void*)(uintptr_t)0xdead) {
                unsigned char* f = (unsigned char*)outHandle;
                out("file nv=" + ptrTag(atc<void*>(f, 0)) +
                    " fp=" + ptrTag(atc<void*>(f, 8)) +
                    " async=" + num(atc<unsigned char>(f, 0x10)) +
                    " createdEmpty=" +
                    num(atc<unsigned char>(f, 0x11)) +
                    " subSize=" + num(atc<int>(f, 0x30)) +
                    " subOffset=" + num(atc<int>(f, 0x34)) +
                    " firstAsyncIsFile=" +
                    num(firstAsync.v<void*>(side) == outHandle));
            }
            out("file basePath=" +
                strTag((const char*)basePath.v<void*>(side)));
        };
    };
    for (int k = 0; k < 8; ++k)
        script(c, {"file kind=" + num(k)}, {},
               "OS_FileOpen " + num(k), fileScript(k));

    // nv_load_program
    auto progScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            g_osFab = &fab;
            // Batch54: seed eksplisit state file yang
            // dibaca NvFOpen di dalam load_file (sebelumnya
            // sisa skrip OS_FileOpen: storageRoot
            // "/storage" terbukti dari path fopen orig).
            std::memset(storageRoot.p[side], 0, 0x200);
            std::strcpy((char*)storageRoot.p[side], "/storage");
            basePath.v<void*>(side) = nullptr;
            sManager.v<void*>(side) = nullptr;
            std::memset(storageFiles.p[side], 0, 16);
            g_pre.assetNull = 1;
            g_fabFilePos = 0;
            g_pre.cbRet[3] = 14; // shader info len
            g_pre.cbRet[4] = 14; // program info len
            const char* file = kind == 1 ? nullptr : "shader/fab";
            const char* vert =
                kind == 0 ? nullptr
                          : "attribute vec4 pos; void main(){}";
            if (kind == 3) { file = nullptr; vert = nullptr; }
            if (kind == 4) g_pre.cbRet[1] = 1; // glGetString null
            // Batch54: mutasi lewat fread load_file
            // pertama (1318), bukan recorder load_file
            // lama (1266, sudah dilepas).
            g_pre.mutateMode = 1318;
            g_mutateHook = [&](int) {
                g_pre.cbRet[3] = 0;
                out("mutasi infoLen");
            };
            unsigned r = callClaim(
                [&] { return loadProg[side](file, vert); });
            out("prog kind=" + num(kind) + " r=" + num(r));
        };
    };
    for (int k = 0; k < 5; ++k)
        script(c, {"prog kind=" + num(k)}, {},
               "nv_load_program " + num(k), progScript(k));
}

// ---------------------------------------------------------- jpeg
Fab* g_jpegFab = nullptr;
unsigned char* g_rasterBuf = nullptr;
void* rec_rasterLock(void* raster, int level, int mode) {
    RecGuard recGuard;
    recOut("RwRasterLock(raster=" + ptrTag(raster) +
           ",level=" + num(level) + ",mode=" + num(mode) +
           ")=" + ptrTag(g_rasterBuf));
    tryMutate({1270});
    return g_rasterBuf;
}
int rec_rasterUnlock(void* raster) {
    RecGuard recGuard;
    recOut("RwRasterUnlock(raster=" + ptrTag(raster) + ")=1");
    tryMutate({1271});
    return 1;
}
int g_jpegPixelCount = 0;
unsigned rec_rgbaToPixel(const unsigned char* rgba, int format) {
    RecGuard recGuard;
    // Batch54: cap konversi pixel (sah 512x8=4096 per
    // skrip raster). Loop scanline tanpa kemajuan
    // (output_scanline tak naik) jadi crash terlokalisasi,
    // bukan timeout tanpa firstFail.
    if (++g_jpegPixelCount > 8192) {
        recOut("RwRGBAToPixel cap=8192");
        std::raise(SIGSEGV);
    }
    unsigned r = ((unsigned)rgba[3] << 24) |
                 ((unsigned)rgba[0] << 16) |
                 ((unsigned)rgba[1] << 8) | rgba[2];
    recOut("RwRGBAToPixel(rgba=" + num(rgba[0]) + "," +
           num(rgba[1]) + "," + num(rgba[2]) + "," + num(rgba[3]) +
           ",format=" + hex32((unsigned)format) + ")=" + hex32(r));
    tryMutate({1272});
    return r;
}
// Source mgr callback perekam: stream preset sekali, lalu habis.
const unsigned char* g_jpegStream = nullptr;
size_t g_jpegStreamLen = 0;
int g_jpegFillCount = 0;
void jpegInitSource(void* cinfo) {
    RecGuard recGuard;
    recOut("src.init_source(cinfo=" + ptrTag(cinfo) + ")");
}
int jpegFillInput(void* cinfo) {
    RecGuard recGuard;
    // Batch53: cap fill 32x per skrip. Case ini timeout
    // 10s sejak batch49 (EOI fill batch50 tidak menyembuh-
    // kan); bila hang-nya loop fill tanpa kemajuan, cap
    // mengembalikan FALSE (suspend) agar decoder berhenti
    // dan hasil kedua sisi bisa dibandingkan, bukan
    // timeout tanpa firstFail. Fill sah per skrip << 32
    // (stream sekali + EOI sesekali).
    if (g_jpegFillCount >= 40) {
        // Backstop: pemanggil mengabaikan suspend FALSE
        // berulang. Raise agar crash-guard mengubah
        // timeout jadi fail bernama skrip+sisi+log cap.
        recOut("src.fill_input_buffer cap=40");
        ++g_jpegFillCount;
        std::raise(SIGSEGV);
        return 0;
    }
    unsigned char* src = at<unsigned char*>((unsigned char*)cinfo,
                                            0x28);
    int r = 0;
    if (g_jpegFillCount == 0 && g_jpegStream &&
        g_jpegStreamLen > 0) {
        at<const unsigned char*>(src, 0) = g_jpegStream;
        at<size_t>(src, 8) = g_jpegStreamLen;
        r = 1;
    } else if (g_jpegFillCount <= 1) {
        // Batch55: EOI hanya SEKALI, dan fill tidak pernah
        // menyediakan buffer 0 byte. Sim host rev
        // batch55: raster kind3 (len 0) fill 0 byte ->
        // INPUT_BYTE underflow bytes_in_buffer, decoder
        // membaca memori sesudah copy tanpa memanggil
        // fill lagi (hang tanpa cap kena, timeout
        // batch54); kind2 (terpotong 100) EOI berulang
        // dikonsumsi sebagai data DQT -> fill loop.
        // Sesudah EOI sekali, fill berikut return FALSE
        // (suspend sah): InputByte gagal, read_markers/
        // decode_mcu return 0, pemanggil berhenti.
        static const unsigned char kEoi[2] = {0xff, 0xd9};
        at<const unsigned char*>(src, 0) = kEoi;
        at<size_t>(src, 8) = 2;
        r = 1;
    } else {
        r = 0; // suspend: stream habis sesudah EOI
    }
    ++g_jpegFillCount;
    recOut("src.fill_input_buffer(cinfo=" + ptrTag(cinfo) +
           ")=" + num(r));
    tryMutate({1273});
    return r;
}
int g_jpegSkipCount = 0;
void jpegSkipInput(void* cinfo, long n) {
    RecGuard recGuard;
    if (++g_jpegSkipCount > 1000) {
        recOut("src.skip_input_data cap=1000");
        std::raise(SIGSEGV);
    }
    unsigned char* src = at<unsigned char*>((unsigned char*)cinfo,
                                            0x28);
    const unsigned char* p = atc<const unsigned char*>(src, 0);
    size_t avail = atc<size_t>(src, 8);
    if (n > 0) {
        if ((size_t)n > avail) {
            // Minta fill seperti jpeg_std skip: sederhanakan habis.
            at<size_t>(src, 8) = 0;
            at<const unsigned char*>(src, 0) = p + avail;
        } else {
            at<const unsigned char*>(src, 0) = p + n;
            at<size_t>(src, 8) = avail - (size_t)n;
        }
    }
    recOut("src.skip_input_data(cinfo=" + ptrTag(cinfo) +
           ",n=" + num(n) + ")");
    tryMutate({1274});
}
int g_jpegResyncCount = 0;
int jpegResync(void* cinfo, int desired) {
    RecGuard recGuard;
    if (++g_jpegResyncCount > 1000) {
        recOut("src.resync_to_restart cap=1000");
        std::raise(SIGSEGV);
    }
    recOut("src.resync_to_restart(cinfo=" + ptrTag(cinfo) +
           ",desired=" + num(desired) + ")=1");
    tryMutate({1275});
    return 1;
}
void jpegTermSource(void* cinfo) {
    RecGuard recGuard;
    recOut("src.term_source(cinfo=" + ptrTag(cinfo) + ")");
}
const unsigned char kJpeg16x8[] = {255,216,255,224,0,16,74,70,73,70,0,1,1,0,0,1,0,1,0,0,255,219,0,67,0,3,2,2,3,2,2,3,3,3,3,4,3,3,4,5,8,5,5,4,4,5,10,7,7,6,8,12,10,12,12,11,10,11,11,13,14,18,16,13,14,17,14,11,11,16,22,16,17,19,20,21,21,21,12,15,23,24,22,20,24,18,20,21,20,255,219,0,67,1,3,4,4,5,4,5,9,5,5,9,20,13,11,13,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,255,192,0,17,8,0,8,0,16,3,1,34,0,2,17,1,3,17,1,255,196,0,31,0,0,1,5,1,1,1,1,1,1,0,0,0,0,0,0,0,0,1,2,3,4,5,6,7,8,9,10,11,255,196,0,181,16,0,2,1,3,3,2,4,3,5,5,4,4,0,0,1,125,1,2,3,0,4,17,5,18,33,49,65,6,19,81,97,7,34,113,20,50,129,145,161,8,35,66,177,193,21,82,209,240,36,51,98,114,130,9,10,22,23,24,25,26,37,38,39,40,41,42,52,53,54,55,56,57,58,67,68,69,70,71,72,73,74,83,84,85,86,87,88,89,90,99,100,101,102,103,104,105,106,115,116,117,118,119,120,121,122,131,132,133,134,135,136,137,138,146,147,148,149,150,151,152,153,154,162,163,164,165,166,167,168,169,170,178,179,180,181,182,183,184,185,186,194,195,196,197,198,199,200,201,202,210,211,212,213,214,215,216,217,218,225,226,227,228,229,230,231,232,233,234,241,242,243,244,245,246,247,248,249,250,255,196,0,31,1,0,3,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,1,2,3,4,5,6,7,8,9,10,11,255,196,0,181,17,0,2,1,2,4,4,3,4,7,5,4,4,0,1,2,119,0,1,2,3,17,4,5,33,49,6,18,65,81,7,97,113,19,34,50,129,8,20,66,145,161,177,193,9,35,51,82,240,21,98,114,209,10,22,36,52,225,37,241,23,24,25,26,38,39,40,41,42,53,54,55,56,57,58,67,68,69,70,71,72,73,74,83,84,85,86,87,88,89,90,99,100,101,102,103,104,105,106,115,116,117,118,119,120,121,122,130,131,132,133,134,135,136,137,138,146,147,148,149,150,151,152,153,154,162,163,164,165,166,167,168,169,170,178,179,180,181,182,183,184,185,186,194,195,196,197,198,199,200,201,202,210,211,212,213,214,215,216,217,218,226,227,228,229,230,231,232,233,234,242,243,244,245,246,247,248,249,250,255,218,0,12,3,1,0,2,17,3,17,0,63,0,242,223,9,254,202,159,115,253,15,255,0,29,175,102,240,159,236,169,247,63,208,255,0,241,218,40,175,27,57,226,124,207,95,222,31,35,225,183,24,231,30,231,239,123,127,91,159,255,217};
// Batch62 varian isolasi jpeg: grayscale 16x8 q90
// (PIL, gradien x*16+y*8). Tanpa fancy upsample
// h2v2/YCC chroma; raster kind1 membedakan akar
// IDCT float vs upsample/YCC (batch61 raster0
// scanbytes beda 1-2, akar BELUM TERBUKTI).
const unsigned char kJpegGray16x8[] = {255,216,255,224,0,16,74,70,73,70,0,1,1,0,0,1,0,1,0,0,255,219,0,67,0,3,2,2,3,2,2,3,3,3,3,4,3,3,4,5,8,5,5,4,4,5,10,7,7,6,8,12,10,12,12,11,10,11,11,13,14,18,16,13,14,17,14,11,11,16,22,16,17,19,20,21,21,21,12,15,23,24,22,20,24,18,20,21,20,255,192,0,11,8,0,8,0,16,1,1,17,0,255,196,0,31,0,0,1,5,1,1,1,1,1,1,0,0,0,0,0,0,0,0,1,2,3,4,5,6,7,8,9,10,11,255,196,0,181,16,0,2,1,3,3,2,4,3,5,5,4,4,0,0,1,125,1,2,3,0,4,17,5,18,33,49,65,6,19,81,97,7,34,113,20,50,129,145,161,8,35,66,177,193,21,82,209,240,36,51,98,114,130,9,10,22,23,24,25,26,37,38,39,40,41,42,52,53,54,55,56,57,58,67,68,69,70,71,72,73,74,83,84,85,86,87,88,89,90,99,100,101,102,103,104,105,106,115,116,117,118,119,120,121,122,131,132,133,134,135,136,137,138,146,147,148,149,150,151,152,153,154,162,163,164,165,166,167,168,169,170,178,179,180,181,182,183,184,185,186,194,195,196,197,198,199,200,201,202,210,211,212,213,214,215,216,217,218,225,226,227,228,229,230,231,232,233,234,241,242,243,244,245,246,247,248,249,250,255,218,0,8,1,1,0,0,63,0,240,175,217,183,225,183,252,122,254,235,211,181,125,171,241,99,226,31,252,51,23,236,225,172,120,170,204,249,94,36,188,219,164,104,63,38,113,127,50,182,201,57,141,211,247,72,146,207,182,65,181,252,157,132,130,226,191,255,217};

void case_batch3_jpeg(dt::Ctx& c, int family) { // batch65 split: 0=raster 1=decode_mcu
    void *oRaster, *rRaster, *oMcu, *rMcu;
    bool ok = true;
    // Batch65 split per-simbol: raster gagal IDCT tidak
    // lagi memveto decode_mcu dan sebaliknya.
    if (family == 0)
        ok &= claimFn(c,
                      "_Z22JPegDecompressToRasterP8RwRaster"
                      "R15jpeg_source_mgr",
                      0x573BCC, oRaster, rRaster);
    else
        ok &= claimFn(c, "_ZL10decode_mcuP22jpeg_decompress_struct"
                         "PPA64_s",
                      0x56D418, oMcu, rMcu);
    if (!ok) return;
    void *oStdErr, *rStdErr, *oCreate, *rCreate, *oReadHdr,
        *rReadHdr, *oStart, *rStart, *oDestroy, *rDestroy;
    ok &= setupFn(c, "_Z14jpeg_std_errorP14jpeg_error_mgr",
                  oStdErr, rStdErr);
    ok &= setupFn(c,
                  "_Z21jpeg_CreateDecompressP22jpeg_decompress_"
                  "structim",
                  oCreate, rCreate);
    ok &= setupFn(c, "_Z16jpeg_read_headerP22jpeg_decompress_"
                     "structh",
                  oReadHdr, rReadHdr);
    ok &= setupFn(c, "_Z21jpeg_start_decompressP22jpeg_"
                     "decompress_struct",
                  oStart, rStart);
    ok &= setupFn(c, "_Z23jpeg_destroy_decompressP22jpeg_"
                     "decompress_struct",
                  oDestroy, rDestroy);
    if (!ok) return;
    using RasterFn = int (*)(void*, void*);
    using McuFn = int (*)(void*, void*);
    RasterFn rasterFn[2] = {(RasterFn)oRaster, (RasterFn)rRaster};
    McuFn mcuFn[2] = {(McuFn)oMcu, (McuFn)rMcu};
    using StdErrFn = void* (*)(void*);
    using CreateFn = void (*)(void*, int, size_t);
    using ReadHdrFn = int (*)(void*, unsigned char);
    using StartFn = int (*)(void*);
    using DestroyFn = void (*)(void*);
    StdErrFn stdErr[2] = {(StdErrFn)oStdErr, (StdErrFn)rStdErr};
    CreateFn create[2] = {(CreateFn)oCreate, (CreateFn)rCreate};
    ReadHdrFn readHdr[2] = {(ReadHdrFn)oReadHdr, (ReadHdrFn)rReadHdr};
    StartFn start[2] = {(StartFn)oStart, (StartFn)rStart};
    DestroyFn destroy[2] = {(DestroyFn)oDestroy, (DestroyFn)rDestroy};
    Sides sides;
    auto patch = [&](std::initializer_list<const char*> names,
                     void* v, bool ro, bool rr, const char* what) {
        ok &= patchSink(c, sides, family == 0 ? oRaster : oMcu,
                        family == 0 ? rRaster : rMcu, names, v, ro,
                        rr, what);
    };
    patch({"_Z12RwRasterLockP8RwRasterhi"}, (void*)rec_rasterLock,
          true, true, "got RwRasterLock");
    patch({"_Z14RwRasterUnlockP8RwRaster"},
          (void*)rec_rasterUnlock, true, true, "got RwRasterUnlock");
    patch({"_Z13RwRGBAToPixelP6RwRGBAi"}, (void*)rec_rgbaToPixel,
          true, true, "got RwRGBAToPixel");
    patch({"malloc"}, (void*)rec_malloc, false, false,
          "got malloc");
    patch({"free"}, (void*)rec_free, false, false, "got free");
    if (!ok) return;
    GlobalGuard guard;
    GlobalSlot scanline, pDst;
    ok &= resolveGlobal(c, 0xC87BC0,
                        {"rev__ZL18jpegScanlineBuffer",
                         "rev__ZL13gJPegScanline"},
                        0xA00, "gJPegScanline", scanline, guard);
    ok &= resolveGlobal(c, 0xC55BA0, {"rev_pDst"}, 8, "pDst",
                        pDst, guard);
    if (!ok) return;

    auto makeSrc = [&](Fab& fab, const unsigned char* data,
                       size_t len) {
        unsigned char* src = (unsigned char*)fab.zeroObj(0x38);
        unsigned char* copy = fab.bytes(len ? len : 1);
        if (len) std::memcpy(copy, data, len);
        g_jpegStream = copy;
        g_jpegStreamLen = len;
        g_jpegFillCount = 0;
        g_jpegPixelCount = 0;
        g_jpegSkipCount = 0;
        g_jpegResyncCount = 0;
        at<const unsigned char*>(src, 0) = copy;
        // Buffer awal kosong: fill_input_buffer menyediakan
        // stream sekali (model source mgr yang benar). Preset
        // penuh + fill replay membuat header terpotong
        // mem-parse ulang dari awal -> error_exit abort
        // (batch37 host repro rev).
        at<size_t>(src, 8) = 0;
        at<void*>(src, 0x10) = (void*)jpegInitSource;
        at<void*>(src, 0x18) = (void*)jpegFillInput;
        at<void*>(src, 0x20) = (void*)jpegSkipInput;
        at<void*>(src, 0x28) = (void*)jpegResync;
        at<void*>(src, 0x30) = (void*)jpegTermSource;
        return src;
    };

    // JPegDecompressToRaster
    auto rasterScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            g_jpegFab = &fab;
            fillPattern((unsigned char*)scanline.p[side], 0xA00,
                        31);
            pDst.v<void*>(side) = nullptr;
            unsigned char* raster =
                (unsigned char*)fab.zeroObj(0x40);
            raster[0x2e] = 0x02; // format byte
            g_rasterBuf = fab.bytes(512 * 8 * 4);
            fillPattern(g_rasterBuf, 512 * 8 * 4, 7);
            const unsigned char* jpeg =
                kind == 1 ? kJpegGray16x8 : kJpeg16x8;
            size_t len = kind == 1 ? sizeof kJpegGray16x8
                                   : sizeof kJpeg16x8;
            if (kind == 2) len = 100; // terpotong: header gagal
            // Batch55: kind3 len 0 -> fill 0 byte underflow
            // INPUT_BYTE (hang) atau EOI -> JERR_NO_SOI
            // error_exit exit(1) kedua sisi (tak
            // terbanding). len 4 = SOI+APP0 tanpa length:
            // header suspend sesudah EOI+FALSE, rc 0
            // (sim host rev).
            if (kind == 3) len = 4;
            unsigned char* src = makeSrc(fab, jpeg, len);
            g_pre.mutateMode = 1273;
            g_mutateHook = [&](int) {
                raster[0x2e] ^= 0x01;
                out("mutasi raster format");
            };
            int r = callClaim(
                [&] { return rasterFn[side](raster, src); });
            // Batch57 diagnostik: batch56 raster0 rc/buf/
            // pDstNull sama, hanya hash scanline 0xa00 beda
            // @4121. Pixel loop membaca pola lama di
            // +0x100..+0x8ff (quirk TERAMATI disasm
            // 0x573bcc), jadi beda ada di byte hasil decode
            // +0x00.. (row terakhir 16px x 4B) atau region
            // luar loop. Dump 64 byte pertama + hash per
            // region SEBELUM baris raster agar firstFail
            // menunjukkannya.
            {
                const unsigned char* sc =
                    (const unsigned char*)scanline.p[side];
                std::string sb;
                for (int i = 0; i < 64; ++i)
                    sb += num(sc[i]) + ",";
                out("scanbytes " + sb + " reg0=" +
                    hashBytes(sc, 0x100) + " reg1=" +
                    hashBytes(sc + 0x100, 0x800) + " reg2=" +
                    hashBytes(sc + 0x900, 0x100));
            }
            out("raster kind=" + num(kind) + " rc=" + num(r) +
                " buf=" + hashBytes(g_rasterBuf, 4096) +
                " scanline=" +
                hashBytes((unsigned char*)scanline.p[side], 0xA00) +
                " pDstNull=" + num(pDst.v<void*>(side) == nullptr));
        };
    };
    if (family == 0)
    for (int k = 0; k < 4; ++k)
        script(c, {"raster kind=" + num(k)}, {},
               "JPegDecompressToRaster " + num(k), rasterScript(k));

    // decode_mcu: setup start_decompress (klaim callee wave15/20),
    // lalu direct call klaim dengan blok MCU fabrikasi.
    auto mcuScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            g_jpegFab = &fab;
            size_t len = sizeof kJpeg16x8;
            // SOS berakhir di 623 dari 672; 640 = header utuh,
            // scan data kurang. 3/4 lama memotong di tengah
            // header DHT -> setup gagal sebelum decode_mcu.
            if (kind == 1) len = 640;
            unsigned char* src = makeSrc(fab, kJpeg16x8, len);
            unsigned char* cinfo =
                (unsigned char*)fab.zeroObj(0x258);
            unsigned char* jerr =
                (unsigned char*)fab.zeroObj(0xa8);
            at<void*>(cinfo, 0) = stdErr[side](jerr);
            create[side](cinfo, 62, 0x258);
            at<void*>(cinfo, 0x28) = src;
            int hrc = readHdr[side](cinfo, 1);
            // Hanya IDCT float yang ter-compile (start_pass
            // idct orig 0x56CA10 error 48 untuk metode lain);
            // default sesudah header JDCT_ISLOW, jadi
            // JPegDecompressToRaster memasang JDCT_FLOAT
            // sebelum start. Tanpa ini error_exit std abort
            // signal 6 di setup (akar crash case ini).
            at<int>(cinfo, 0x5c) = 2; // dct_method JDCT_FLOAT
            int src2 = hrc == 1 ? start[side](cinfo) : -1;
            out("mcu setup hdr=" + num(hrc) + " start=" + num(src2) +
                " w=" + num(atc<unsigned>(cinfo, 0x74)) +
                " h=" + num(atc<unsigned>(cinfo, 0x78)) +
                " blocksInMcu=" + num(atc<int>(cinfo, 0x1c0)) +
                " restart=" + num(atc<unsigned>(cinfo, 0x15c)));
            unsigned char* entropy = at<unsigned char*>(cinfo, 0x230);
            void* slotFn = entropy ? atc<void*>(entropy, 8)
                                   : nullptr;
            out("mcu slotIsClaim=" +
                num(slotFn == (side ? rMcu : oMcu)));
            int blocks = atc<int>(cinfo, 0x1c0);
            if (blocks < 1) blocks = 1;
            if (blocks > 10) blocks = 10;
            void** blockPtrs = fab.obj<void*>(10);
            short* blockData[10];
            for (int i = 0; i < 10; ++i) {
                blockData[i] = fab.obj<short>(64);
                for (int j = 0; j < 64; ++j)
                    blockData[i][j] = (short)(100 + j);
                blockPtrs[i] = blockData[i];
            }
            g_pre.mutateMode = 1273;
            g_mutateHook = [&](int) {
                blockData[0][0] ^= 0x55;
                out("mutasi block[0][0]");
            };
            for (int i = 0; i < 4; ++i) {
                int r = callClaim(
                    [&] { return mcuFn[side](cinfo, blockPtrs); });
                std::string bh;
                for (int b = 0; b < blocks; ++b)
                    bh += hashBytes(
                              (unsigned char*)blockData[b], 128) +
                          ";";
                // Batch67: koefisien blok terakhir (batch66
                // hanya hash blok6 beda) di baris sama.
                std::string lastCoef;
                if (i == 0)
                    for (int j = 0; j < 64; ++j)
                        lastCoef +=
                            num(blockData[blocks - 1][j]) + ",";
                out("mcu kind=" + num(kind) + " i=" + num(i) +
                    " rc=" + num(r) + " blocks=" + bh +
                    " last=" + lastCoef +
                    " insufficient=" +
                    num(entropy ? atc<unsigned char>(entropy, 0x10)
                                : 0) +
                    " restartsToGo=" +
                    num(entropy ? atc<int>(entropy, 0x30) : 0));
                if (!r) break;
            }
            destroy[side](cinfo);
        };
    };
    if (family == 1)
    for (int k = 0; k < 2; ++k)
        script(c, {"mcu kind=" + num(k)}, {},
               "decode_mcu " + num(k), mcuScript(k));
}

// ---------------------------------------------------------- android
void case_batch3_android(dt::Ctx& c) {
    void *oThread, *rThread, *oOpen, *rOpen;
    bool ok = true;
    ok &= claimFn(c, "thread_function", 0x31A3E8, oThread,
                  rThread);
    ok &= claimFn(c, "android_open_playback", 0x31A024, oOpen,
                  rOpen);
    if (!ok) return;
    using ThreadFn = void* (*)(void*);
    using OpenFn = int (*)(void*, const char*);
    ThreadFn threadFn[2] = {(ThreadFn)oThread, (ThreadFn)rThread};
    OpenFn openFn[2] = {(OpenFn)oOpen, (OpenFn)rOpen};
    Sides sides;
    auto patch = [&](std::initializer_list<const char*> names,
                     void* v, bool ro, bool rr, const char* what) {
        ok &= patchSink(c, sides, oOpen, rOpen, names, v, ro, rr,
                        what);
    };
    patch({"calloc"}, (void*)rec_calloc, false, false,
          "got calloc");
    patch({"free"}, (void*)rec_free, false, false, "got free");
    patch({"strdup"}, (void*)rec_strdup, false, false,
          "got strdup");
    patch({"usleep"}, (void*)rec_usleep, false, false,
          "got usleep");
    patch({"__android_log_print"}, (void*)rec_android_log, false,
          false, "got android_log");
    if (!ok) return;
    GlobalGuard guard;
    GlobalSlot javaVM, jniEnvG, cAudioTrack, mAudioTrack,
        mGetMin, mPlay, mPause, mStop, mRelease, mWrite,
        playing, paused, logLevel, logFile;
    ok &= resolveGlobal(c, 0x8B4620, {"rev_javaVM"}, 8, "javaVM",
                        javaVM, guard);
    ok &= resolveGlobal(c, 0x8B4628, {"rev_env"}, 8, "env",
                        jniEnvG, guard);
    ok &= resolveGlobal(c, 0x8B4630, {"rev_cAudioTrack"}, 8,
                        "cAudioTrack", cAudioTrack, guard);
    ok &= resolveGlobal(c, 0x8B4650, {"rev_mAudioTrack"}, 8,
                        "mAudioTrack", mAudioTrack, guard);
    ok &= resolveGlobal(c, 0x8B4658, {"rev_mGetMinBufferSize"}, 8,
                        "mGetMinBufferSize", mGetMin, guard);
    ok &= resolveGlobal(c, 0x8B4660, {"rev_mPlay"}, 8, "mPlay",
                        mPlay, guard);
    ok &= resolveGlobal(c, 0x8B4668, {"rev_mPause"}, 8, "mPause",
                        mPause, guard);
    ok &= resolveGlobal(c, 0x8B4670, {"rev_mStop"}, 8, "mStop",
                        mStop, guard);
    ok &= resolveGlobal(c, 0x8B4678, {"rev_mRelease"}, 8,
                        "mRelease", mRelease, guard);
    ok &= resolveGlobal(c, 0x8B4680, {"rev_mWrite"}, 8, "mWrite",
                        mWrite, guard);
    ok &= resolveGlobal(c, 0x8B4688, {"rev_audioTrackPlaying"}, 1,
                        "audioTrackPlaying", playing, guard);
    ok &= resolveGlobal(c, 0x85DC5C, {"rev_IsAndroidPaused"}, 4,
                        "IsAndroidPaused", paused, guard);
    ok &= resolveGlobal(c, 0x85D958, {"rev_LogLevel"}, 4,
                        "LogLevel", logLevel, guard);
    // Batch49: LogFile stderr (alc_init); rev storage nol
    // membuat al_print FindClass-null fputs(NULL) abort
    // sig6 sisi rev saja (batch48 android f5).
    ok &= resolveGlobal(c, 0xD3DE70, {"rev_LogFile"}, 8,
                        "LogFile", logFile, guard);
    if (!ok) return;

    auto seedJni = [&](Fab& fab, int side, bool classReady) {
        g_jniFab = &fab;
        void* env = makeJniEnv(fab);
        void* vm = makeJniVm(fab);
        javaVM.v<void*>(side) = vm;
        jniEnvG.v<void*>(side) = env;
        g_pre.specific = env; // Attach menulis env ini
        cAudioTrack.v<void*>(side) =
            classReady ? fab.zeroObj(16) : nullptr;
        mAudioTrack.v<void*>(side) =
            classReady ? fab.zeroObj(16) : nullptr;
        mGetMin.v<void*>(side) =
            classReady ? fab.zeroObj(16) : nullptr;
        mPlay.v<void*>(side) =
            classReady ? fab.zeroObj(16) : nullptr;
        mPause.v<void*>(side) =
            classReady ? fab.zeroObj(16) : nullptr;
        mStop.v<void*>(side) =
            classReady ? fab.zeroObj(16) : nullptr;
        mRelease.v<void*>(side) =
            classReady ? fab.zeroObj(16) : nullptr;
        mWrite.v<void*>(side) =
            classReady ? fab.zeroObj(16) : nullptr;
        playing.v<unsigned char>(side) = 0;
        paused.v<int>(side) = 0;
        logLevel.v<int>(side) = 1;
        logFile.v<void*>(side) = (void*)stderr;
        return env;
    };
    auto makeDevice = [&](Fab& fab, unsigned chans,
                          unsigned fmtType, int running) {
        unsigned char* dev =
            (unsigned char*)fab.zeroObj(0x16220);
        at<unsigned>(dev, 0x34) = 44100; // Frequency
        at<unsigned>(dev, 0x38) = 1024;  // UpdateSize
        at<unsigned>(dev, 0x3c) = 4;     // NumUpdates
        at<unsigned>(dev, 0x40) = chans;
        at<unsigned>(dev, 0x44) = fmtType;
        unsigned char* extra =
            (unsigned char*)fab.zeroObj(0x10);
        at<int>(extra, 8) = running;
        at<void*>(dev, 0x16200) = extra;
        return dev;
    };

    // android_open_playback
    auto openScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            seedJni(fab, side, kind == 3);
            if (kind == 2) g_pre.cbRet[6] = 1; // FindClass null
            unsigned char* dev =
                makeDevice(fab, 0x1501, 0x1406, 0);
            const char* name = kind == 0   ? nullptr
                               : kind == 1 ? "Other Device"
                                           : "Android Default";
            g_pre.mutateMode = 1232; // FindClass
            g_mutateHook = [&](int) {
                playing.v<unsigned char>(side) ^= 1;
                out("mutasi playing");
            };
            int r = callClaim([&] { return openFn[side](dev, name); });
            out("androidOpen kind=" + num(kind) + " rc=" +
                hex32((unsigned)r) +
                " name=" + strTag(atc<const char*>(dev, 0x48)) +
                " chans=" + hex32(atc<unsigned>(dev, 0x40)) +
                " fmtType=" + hex32(atc<unsigned>(dev, 0x44)) +
                " extra=" + ptrTag(atc<void*>(dev, 0x16200)) +
                " class=" +
                num(cAudioTrack.v<void*>(side) != nullptr));
        };
    };
    for (int k = 0; k < 4; ++k)
        script(c, {"androidOpen kind=" + num(k)}, {},
               "android_open_playback " + num(k), openScript(k));

    // thread_function running=0 / paused-satu-iterasi lewat mutasi
    // usleep mematikan running (loop mix aluMixData UNCHECKED).
    auto threadScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            seedJni(fab, side, true);
            g_pre.cbRet[9] = 8192; // getMinBufferSize
            unsigned chans = kind == 1 ? 0x1500 : 0x1501;
            unsigned fmtType = kind == 2 ? 0x1401 : 0x1402;
            int running = kind == 3 ? 1 : 0;
            unsigned char* dev =
                makeDevice(fab, chans, fmtType, running);
            unsigned char* extra = at<unsigned char*>(dev, 0x16200);
            if (kind == 3) paused.v<int>(side) = 1;
            g_pre.mutateMode = 1200; // usleep
            g_mutateHook = [&](int) {
                at<int>(extra, 8) = 0;
                out("mutasi running=0");
            };
            void* r = callClaim([&] { return threadFn[side](dev); });
            out("thread kind=" + num(kind) +
                " r=" + num(r == nullptr) +
                " playing=" +
                num(playing.v<unsigned char>(side)) +
                " running=" + num(atc<int>(extra, 8)));
        };
    };
    for (int k = 0; k < 4; ++k)
        script(c, {"thread kind=" + num(k)}, {},
               "thread_function " + num(k), threadScript(k));
}

} // namespace batch3lib

// Batch64: split per-simbol, pensiun veto gabungan png.
DT_TEST(batch3, case_batch3_png_direct,
        "png_image_read_direct") { batch3lib::case_batch3_png(c, 0); }
DT_TEST(batch3, case_batch3_png_colormap,
        "png_image_read_colormap") { batch3lib::case_batch3_png(c, 1); }
DT_TEST(batch3, case_batch3_png_colormapped,
        "png_image_read_colormapped") { batch3lib::case_batch3_png(c, 2); }
DT_TEST(batch3, case_batch3_png_andmap,
        "png_image_read_and_map") { batch3lib::case_batch3_png(c, 3); }
DT_TEST(batch3, case_batch3_png_composite,
        "png_image_read_composite") { batch3lib::case_batch3_png(c, 4); }
DT_TEST(batch3, case_batch3_png_background,
        "png_image_read_background") { batch3lib::case_batch3_png(c, 5); }
DT_TEST(batch3, case_batch3_mpg123,
        "INT123_init_layer3", "INT123_read_frame",
        "get_next_frame", "INT123_do_layer1", "INT123_do_layer2",
        "INT123_do_layer3", "III_dequantize_sample") { batch3lib::case_batch3_mpg123(c); }
DT_TEST(batch3, case_batch3_alc,
        "alc_initconfig", "alcOpenDevice", "GetHrtf") { batch3lib::case_batch3_alc(c); }
DT_TEST(batch3, case_batch3_nvos,
        "_Z13ProcessEventsb",
        "_Z11OS_FileOpen14OSFileDataAreaPPvPKc16OSFileAccessType",
        "_Z15nv_load_programPKcS0_") { batch3lib::case_batch3_nvos(c); }
DT_TEST(batch3, case_batch3_jpeg,
        "_Z22JPegDecompressToRasterP8RwRasterR15jpeg_source_mgr") { batch3lib::case_batch3_jpeg(c, 0); }
DT_TEST(batch3, case_batch3_jpeg_mcu,
        "_ZL10decode_mcuP22jpeg_decompress_structPPA64_s") { batch3lib::case_batch3_jpeg(c, 1); }
DT_TEST(batch3, case_batch3_android,
        "thread_function", "android_open_playback") { batch3lib::case_batch3_android(c); }
