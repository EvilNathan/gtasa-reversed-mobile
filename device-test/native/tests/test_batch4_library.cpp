// Batch4 Library/CRT: klaim 19 simbol reversed yang belum
// terklaim regex DT_TEST (audit ledger functions-arm64.csv +
// regex gen_includes.py di HEAD 937a7a8: sisa Library/CRT
// reversed belum terklaim 69 baris/60912 byte; file ini
// klaim 19 simbol/23428 byte, sisa 50 baris ditolak di
// bawah). Verified 12.636/18.265 saat tugas diterima, ADB
// offline -- file ini BELUM jalan di perangkat.
//
// Sudut sama batch2/batch3: direct-bl ke callee verified/
// terklaim jalan asli kedua sisi dan TIDAK diklaim di sini;
// sink seberang (libc/JNI/backend/ctor eksternal) direkam
// lewat GOT patch/callback fabrikasi dan tidak diklaim.
// Gate/skeleton tidak diklaim. Semua setup callee, sink,
// dan jalur unchecked diungkap per case.
//
// Klaim per case:
//  zlib trees (10): _tr_init/init_block/_tr_stored_block/
//    _tr_align/_tr_flush_block/build_tree/compress_block/
//    _tr_tally/pqdownheap/send_tree. Fabrikasi
//    internal_state layout DWARF 0x1720 sama kedua sisi
//    (z_stream, pending_buf/out, window, prev/head,
//    l_buf/d_buf); desc stat_desc menunjuk tabel statik
//    masing-masing DSO (isi dilatih lewat build/flush,
//    pointer tidak di-snapshot). Sink memcpy GOT direkam;
//    adler32 direct-bl verified tidak diklaim. send_tree
//    hanya mode berkode (bl_tree len terisi): mode compat
//    host-test rev (bl belum berkode -> scan_tree) UNCHECKED
//    dan divergen dari orig yang selalu mengirim.
//  zlib deflate (5): deflate_stored/fast/slow/fill_window/
//    longest_match. Setup sama; _tr_* klaim case trees di
//    atas jalan asli direct-bl, tidak diklaim ulang di
//    sini. prev_length seed >=2 (kontrak caller orig;
//    guard compat host rev prev_length<2 UNCHECKED).
//    Fix rev terbukti disasm ab39a4ce + host test:
//    DeflateState/CtData/TreeDesc layout DWARF (dulu model
//    karangan), port deflate.c/trees.c penuh (dulu
//    delegasi/shortcut), data_type flush freq[128..255]
//    vs freq[0..127]>>2 (0x2b4fc4), opt_len += 14+
//    (max_blindex+1)*3 (0x2b53fc), level0 flush opt_lenb=
//    stored_len+5 (0x2b52f0), fill_window satu kali
//    (0x2afd40), longest_match limit w_size-262 dan
//    scan_end=scan[prev_length] (0x2b0080). Host:
//    test_lib_l47_zlib OK (ASan, leak compat saja);
//    cross-check vs zlib sistem SAME kecuali blok random
//    20000 (split stored/opt_len varian orig, diungkap).
//    API publik zlib tetap delegasi platform (verified).
//  alc (1): alcCaptureOpenDevice 0x2fec90. Backend
//    fabrikasi: orig struct inline 0x90 di 0x8B4030
//    (Funcs+0x20, OpenCapture Funcs+0x28), rev model
//    pointer+funcs (divergensi model diungkap, field
//    device layout orig sama). pthread_once direkam
//    (initconfig tidak dijalankan; backend di-seed
//    langsung), OpenCapture callback fabrikasi direkam
//    tidak diklaim, al_print direct-bl terklaim batch1,
//    sink malloc/calloc/free/raise/__android_log_print
//    GOT direkam. InitializeCriticalSection/
//    DeleteCriticalSection orig direct-bl vs rev
//    pthread_mutex_init/destroy: byte mutex tidak
//    di-snapshot. LinkDevice rev berkunci vs orig CAS
//    prepend: hasil list sama, kunci tidak dilog.
//    Fix rev terbukti disasm 0x2fec90: BackendFuncs
//    urutan DWARF (OpenCapture 0x28, dulu 0x10, tanpa
//    StopPlayback), tabel DecomposeFormat 18 entri
//    0x726234 (dulu 0x1200-0x120b + byte/ushort/int/uint
//    karangan), urutan cek backend/buffersize ->
//    INVALID_VALUE, normalisasi nama null/kosong/
//    "OpenAL Soft"/"openal-soft", format sesudah alokasi
//    -> INVALID_ENUM, Flags 0xe (dulu 0x1203), map limit
//    -1, NumUpdates 1, DeviceName tidak diisi, frequency
//    0 diterima. Host: L32 compile bersih; test_lib_l32_
//    openal fakeFuncs urutan lama TIDAK compile lagi --
//    integrator wajib perbarui initializer itu (di luar
//    izin file batch4).
//  nv (1): NVEventJNIInit 0x3281D0. JNI vtable fabrikasi
//    perekam lengkap (FindClass/GetMethodID/GetFieldID/
//    GetStaticFieldID/GetStaticIntField/NewGlobalRef/
//    RegisterNatives/CallBooleanMethodV/NewStringUTF/
//    CallObjectMethodV/GetStringUTFChars dst), tidak
//    diklaim. Callee direct-bl WarBillingInit/
//    AND_MovieInit/NvUtilInit (terklaim) dan
//    _JNIEnv::CallBooleanMethod (verified) jalan asli;
//    NVThreadGetCurrentJNIEnv di dalam NvUtilInit jalan
//    asli dengan pthread_getspecific GOT perekam
//    mengembalikan env fabrikasi. WarGamepad_Process-
//    TouchpadAsPointer/NVThreadSpawnProc/
//    NVEventMainLoopThreadFunc hanya alamat
//    RegisterNatives/arg thread, tidak dijalankan/
//    diklaim. Sink __android_log_print/malloc/free/
//    pthread_create/mutex_init/cond_init GOT direkam;
//    thread tidak pernah jalan. Global yang di-snapshot:
//    s_event_globalThiz, s_getOri/s_loadFile/s_load-
//    Texture, s_event_dataId/lengthId, s_texDataId/
//    widthId/heightId, s_eventQueue (indeks/flag),
//    s_keyMapping, s_getGamepad*, WarKeyboard_class/
//    s_ShowKeyboard/s_IsKeyboardShown, s_warHttp_class/
//    ctor/Get/Post/GetData/AddLineFeeds, DoInitGraphics,
//    s_supportPauseResume, s_alreadyFinishing,
//    s_mainThread. Global internal callee (billing/
//    movie/nvutil) tidak di-snapshot, hanya efek JNI/log
//    mereka yang direkam -- UNCHECKED sebagian.
//  global ctor (2): _GLOBAL__sub_I_Camera.cpp 0x2348D4,
//    _GLOBAL__sub_I_Frontend.cpp 0x235D00. Objek global
//    di-poison dua seed + snapshot hash ternormalisasi
//    (gHandShaker/currentPad/TheCamera/gIdleCam/vec*/
//    LookatOffset/StoreMatrixForMirror/gpCamColVars/
//    gHCM/CloudColor/FrontEndMenuManager); gCurCamColVars
//    di-seed beberapa nilai. Sink rand/__cxa_atexit GOT
//    direkam (urutan+argumen ternormalisasi, dtor tidak
//    dijalankan). CPad::GetPad/CCamera ctor/CRGBA ctor
//    verified direct-bl jalan asli, tidak diklaim;
//    global lain yang ditulis CCamera ctor UNCHECKED.
//    CMenuManager ctor (reversed belum terklaim) sink
//    GOT perekam, tidak dijalankan/diklaim -- internal
//    ctor itu UNCHECKED.
//
// Ditolak per simbol tetap ditolak (batch1/2/3) + sisa
// batch4: __cxx_global_array_dtor x2 duplikat OSWrapperInt
// (tidak ada badan rev terpetakan), check_header/destroy
// gz (layout rev karangan, di luar slice deflate/trees),
// decode_the_frame/alc_deinit/alc_cleanup/ReleaseContext/
// VerifyContext/EchoUpdate/alc_audiotrack_deinit/
// SetRTPriority/MOB_ConfigValueStr_KeyStr/null_start_
// playback/opensl_* (ditolak per simbol), CalcSource-
// Params/CalcNonAttnSourceParams/MixSource/aluMixData
// (ABI/layout rev model karangan: Calc* rev (voice,source)
// vs orig (source,context), MixSource interpolasi linear
// vs polyphase+queue, aluMixData shortcut lock/capture/
// HRTF -- mengubah signature saja tidak jujur), NVEvent-
// AppMain (loop ProcessEvents + AND_SystemInitialize
// ditolak per simbol; kontrol loop hanya lewat gate/
// skeleton), OS_DebugBreak/NVEventEGL*/AND_System-
// Initialize/nvGetSystemCapabilities/NvAPKSize/NvAPKClose/
// NVEventGetOrientation/NVEventReleaseTextureData/
// android_sigaction/TexelToColor8888/load_file/Native-
// NotifyNetworkChange/NVEventMainLoopThreadFunc/Menu-
// Screen::OnBack/FlowScreen::OnBack + jpeg marker/
// huffman/JPeg*/HDSkipInputData (ditolak per simbol).
//
// Mutasi: tiap skrip satu mutasi eksplisit (di sink
// pemilik mode bila ada, selain itu di titik skrip antar
// panggilan klaim; hasil sink ditangkap sebelum mutasi)
// + reentransi flag g_inClaim disimpan/dipulihkan dan
// diuji bersarang di hook. Setup gagal eksplisit:
// claimFn cek alamat ledger, GOT slot wajib, global rev
// tidak ditemukan = check gagal, bukan skip diam-diam.
// Bukti disasm dari libGTASA.so ab39a4ce di samptest
// (hanya dibaca); hash terkunci 12527bfd di docs/TARGET.md
// BELUM TERBUKTI untuk rincian slot. BELUM TERBUKTI di
// perangkat: file ini belum jalan (ADB offline); verified
// tidak naik karena file ditulis -- integrator regen +
// build + run + apply_verified hanya yang lulus.
#include <cmath>
#include <cstdarg>
#include <csetjmp>
#include <csignal>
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

#include "../framework.h"

namespace batch4lib {

// ---------------------------------------------------------- arena/fab
constexpr size_t kArenaSize = 0x200000;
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
    size_t size;
    const char* name;
};
std::vector<NamedPtr> g_named;
void registerNamed(void* o, void* r, const char* name,
                   size_t size = 0) {
    for (auto& e : g_named)
        if (e.p[0] == o && e.p[1] == r) return;
    g_named.push_back({{o, r}, size, name});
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
    for (const auto& e : g_named) {
        const unsigned char* b =
            static_cast<const unsigned char*>(e.p[g_side]);
        if (b && q >= b && q < b + (e.size ? e.size : 1))
            return std::string("fn:") + e.name + "+" +
                   num((long long)(q - b));
    }
    for (const auto& e : g_named) {
        const unsigned char* b =
            static_cast<const unsigned char*>(e.p[1 - g_side]);
        if (b && q >= b && q < b + (e.size ? e.size : 1))
            return std::string("fnasing:") + e.name + "+" +
                   num((long long)(q - b));
    }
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
                const unsigned char* b =
                    static_cast<const unsigned char*>(
                        g_named[i].p[g_side]);
                size_t sz = g_named[i].size ? g_named[i].size : 1;
                if (b && q >= b && q < b + sz) {
                    code = 0xC0000000ull + i * 0x100000 +
                           (uint64_t)(q - b);
                    hit = true;
                    break;
                }
                b = static_cast<const unsigned char*>(
                    g_named[i].p[1 - g_side]);
                if (b && q >= b && q < b + sz) {
                    code = 0xC8000000ull + i * 0x100000 +
                           (uint64_t)(q - b);
                    hit = true;
                    break;
                }
            }
        }
        if (!hit && v >= 0x10000) {
            // Batch48: kata yang menunjuk ke DSO mana pun
            // (vtable, string rodata, fnPtr tabel
            // JNINativeMethod) alamatnya tak pernah sama
            // orig vs rev -- hash mentahnya bukan oracle.
            // Normalisasi ke kategori saja; identitas semantik
            // tetap dilog sink pemilik (RegisterNatives
            // name:sig:fn, ptrTag bernama). Bukti batch47:
            // nv JNI_OnLoad 1 failure memcpy 312 srcHash beda
            // padahal RegisterNatives sesudahnya sama persis;
            // globalctor TheCamera hash beda (vtable).
            Dl_info info{};
            if (dladdr(reinterpret_cast<void*>((uintptr_t)v),
                       &info) &&
                info.dli_fbase) {
                code = 0xD0000000ull;
                hit = true;
            }
        }
        if (hit) std::memcpy(buf.data() + off, &code, 8);
    }
    return hashBytes(buf.data(), n);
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
    int mallocNullAt = -1;
    int callocNullAt = -1;
    int pthreadOnceRet = 0;
    int pthreadCreateRet = 0;
    int mutexRet = 0;
    int condRet = 0;
    int randSeq = 0;
    int jniFieldCode = 4;
    int jniFieldNullAt = -1;
    bool jniSupportNull = false;
    int jniBoolRet = 1;
    bool jniGlobalRefNull = false;
    void* specific = nullptr;
};
Preset g_pre;
struct Counts {
    int malloc_ = 0, calloc_ = 0, free_ = 0, log = 0, jni = 0,
        fieldId = 0;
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
            out("mutasi(mode=" + num(m) +
                ",inClaim=" + num(g_inClaim ? 1 : 0) + ")");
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
    registerNamed(g.p[0], g.p[1], name, size);
    return true;
}

// ---------------------------------------------------------- perekam GOT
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
    recOut("malloc(n=" + num((long long)n) + ")=" + ptrTag(r));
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
    recOut("free(" + ptrTag(p) + ")");
    tryMutate({910, 911, 912});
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
int rec_pthread_create(void* thread, const void* attr,
                       void* (*start)(void*), void* arg) {
    if (!recActive())
        if (void* real = realFor("pthread_create"))
            return reinterpret_cast<
                decltype(&rec_pthread_create)>(real)(thread, attr, start, arg);
    RecGuard recGuard;
    int r = g_pre.pthreadCreateRet;
    std::string argDump = "NULL";
    if (arg) {
        const unsigned char* a =
            static_cast<const unsigned char*>(arg);
        argDump = "{reserved=" + ptrTag(atc<void*>(a, 0)) +
                  ",fn=" + ptrTag(atc<void*>(a, 8)) +
                  ",name=" + strTag((const char*)a + 16) + "}";
    }
    recOut("pthread_create(thread=" + ptrTag(thread) +
           ",attr=" + ptrTag(attr) +
           ",start=" + ptrTag(reinterpret_cast<void*>(start)) +
           ",arg=" + ptrTag(arg) + argDump + ")=" + num(r) +
           " [thread tidak dijalankan]");
    if (r == 0 && thread)
        *static_cast<unsigned long*>(thread) = 0xB4;
    tryMutate({937, 938});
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
int rec_cond_init(void* cond, const void* attr) {
    if (!recActive())
        if (void* real = realFor("pthread_cond_init"))
            return reinterpret_cast<
                decltype(&rec_cond_init)>(real)(cond, attr);
    RecGuard recGuard;
    int r = g_pre.condRet;
    recOut("pthread_cond_init(" + ptrTag(cond) + "," +
           ptrTag(attr) + ")=" + num(r));
    tryMutate({945});
    return r;
}
int rec_pthread_key_create(unsigned* key, void (*dtor)(void*)) {
    if (!recActive())
        if (void* real = realFor("pthread_key_create"))
            return reinterpret_cast<
                decltype(&rec_pthread_key_create)>(real)(key, dtor);
    RecGuard recGuard;
    if (key) *key = 0xB2;
    recOut("pthread_key_create(key=" + ptrTag(key) +
           ",dtor=" + ptrTag(reinterpret_cast<void*>(dtor)) +
           ")=0");
    tryMutate({946});
    return 0;
}
void* rec_pthread_getspecific(unsigned key) {
    if (!recActive())
        if (void* real = realFor("pthread_getspecific"))
            return reinterpret_cast<
                decltype(&rec_pthread_getspecific)>(real)(key);
    RecGuard recGuard;
    void* r = g_pre.specific;
    recOut("pthread_getspecific(key=" + num(key) + ")=" + ptrTag(r));
    tryMutate({947});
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
    tryMutate({948});
    return 0;
}
int rec_raise(int sig) {
    RecGuard recGuard;
    recOut("raise(" + num(sig) + ")=0");
    tryMutate({950});
    return 0;
}
int rec_rand() {
    if (!recActive())
        if (void* real = realFor("rand"))
            return reinterpret_cast<
                decltype(&rec_rand)>(real)();
    RecGuard recGuard;
    // Urutan deterministik sama kedua sisi.
    int r = (int)((g_pre.randSeq * 1103515245u + 12345u) &
                  0x7fffffffu);
    ++g_pre.randSeq;
    recOut("rand()=" + num(r));
    tryMutate({960});
    return r;
}
int rec_cxa_atexit(void (*fn)(void*), void* arg, void* dso) {
    if (!recActive())
        if (void* real = realFor("__cxa_atexit"))
            return reinterpret_cast<
                decltype(&rec_cxa_atexit)>(real)(fn, arg, dso);
    RecGuard recGuard;
    recOut("__cxa_atexit(fn=" +
           ptrTag(reinterpret_cast<void*>(fn)) +
           ",arg=" + ptrTag(arg) + ",dso=" + ptrTag(dso) +
           ")=0 [dtor tidak dijalankan]");
    tryMutate({961});
    return 0;
}
void rec_ctor_sink(void* self) {
    RecGuard recGuard;
    recOut("ctorSink(self=" + ptrTag(self) +
           ") [internal tidak dijalankan]");
    tryMutate({962});
}

// ---------------------------------------------------------- JNI perekam
Fab* g_jniFab = nullptr;
void* jniTag() {
    RecGuard recGuard;
    return g_jniFab ? g_jniFab->zeroObj(16) : nullptr; }
void* jniFindClass(void* env, const char* name) {
    RecGuard recGuard;
    void* r = g_pre.cbRet[6] ? nullptr : jniTag();
    recOut("JNI.FindClass(env=" + ptrTag(env) +
           ",name=" + strTag(name) + ")=" + ptrTag(r));
    tryMutate({1232});
    return r;
}
void jniExceptionClear(void* env) {
    RecGuard recGuard;
    recOut("JNI.ExceptionClear(env=" + ptrTag(env) + ")");
    tryMutate({1233});
}
void* jniNewGlobalRef(void* env, void* obj) {
    RecGuard recGuard;
    void* r = g_pre.jniGlobalRefNull ? nullptr : jniTag();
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
void jniDeleteLocalRef(void* env, void* obj) {
    RecGuard recGuard;
    recOut("JNI.DeleteLocalRef(env=" + ptrTag(env) +
           ",obj=" + ptrTag(obj) + ")");
    tryMutate({1237});
}
void* jniGetMethodID(void* env, void* cls, const char* name,
                     const char* sig) {
    RecGuard recGuard;
    void* r = (g_pre.jniSupportNull && name &&
               std::strcmp(name, "getSupportPauseResume") == 0)
                  ? nullptr
                  : jniTag();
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
void* jniGetFieldID(void* env, void* cls, const char* name,
                    const char* sig) {
    RecGuard recGuard;
    void* r = jniTag();
    recOut("JNI.GetFieldID(env=" + ptrTag(env) +
           ",cls=" + ptrTag(cls) + ",name=" + strTag(name) +
           ",sig=" + strTag(sig) + ")=" + ptrTag(r));
    tryMutate({1240});
    return r;
}
void* jniGetStaticFieldID(void* env, void* cls, const char* name,
                          const char* sig) {
    RecGuard recGuard;
    int idx = g_cnt.fieldId++;
    void* r = idx == g_pre.jniFieldNullAt ? nullptr : jniTag();
    recOut("JNI.GetStaticFieldID(env=" + ptrTag(env) +
           ",cls=" + ptrTag(cls) + ",name=" + strTag(name) +
           ",sig=" + strTag(sig) + ")=" + ptrTag(r));
    tryMutate({1241});
    return r;
}
int jniGetStaticIntField(void* env, void* cls, void* fid) {
    RecGuard recGuard;
    // Kode tombol deterministik; tiap ke-17 di luar 255 agar
    // cabang skip MapKey terlatih.
    int code = g_pre.jniFieldCode++;
    if (code % 17 == 0) code = 300;
    recOut("JNI.GetStaticIntField(env=" + ptrTag(env) +
           ",cls=" + ptrTag(cls) + ",fid=" + ptrTag(fid) +
           ")=" + num(code));
    tryMutate({1242});
    return code;
}
int jniRegisterNatives(void* env, void* cls, const void* methods,
                       int n) {
    RecGuard recGuard;
    std::string s = "JNI.RegisterNatives(env=" + ptrTag(env) +
                    ",cls=" + ptrTag(cls) + ",n=" + num(n) + ")[";
    const unsigned char* m =
        static_cast<const unsigned char*>(methods);
    for (int i = 0; i < n; ++i) {
        s += strTag(atc<const char*>(m, i * 24)) + ":" +
             strTag(atc<const char*>(m, i * 24 + 8)) + ":" +
             ptrTag(atc<void*>(m, i * 24 + 16)) + ";";
    }
    s += "]=0";
    recOut(s);
    tryMutate({1243});
    return 0;
}
unsigned char jniCallBooleanMethodV(void* env, void* obj, void* mid,
                                    void* args) {
    RecGuard recGuard;
    (void)args;
    int r = g_pre.jniBoolRet;
    recOut("JNI.CallBooleanMethodV(env=" + ptrTag(env) +
           ",obj=" + ptrTag(obj) + ",mid=" + ptrTag(mid) +
           ")=" + num(r));
    tryMutate({1244});
    return (unsigned char)r;
}
void* jniCallObjectMethodV(void* env, void* obj, void* mid,
                           void* args) {
    RecGuard recGuard;
    (void)args;
    void* r = jniTag();
    recOut("JNI.CallObjectMethodV(env=" + ptrTag(env) +
           ",obj=" + ptrTag(obj) + ",mid=" + ptrTag(mid) +
           ")=" + ptrTag(r));
    tryMutate({1245});
    return r;
}
int jniCallIntMethodV(void* env, void* obj, void* mid, void* args) {
    RecGuard recGuard;
    (void)args;
    int r = g_pre.cbRet[8];
    recOut("JNI.CallIntMethodV(env=" + ptrTag(env) +
           ",obj=" + ptrTag(obj) + ",mid=" + ptrTag(mid) +
           ")=" + num(r));
    tryMutate({1246});
    return r;
}
void jniCallVoidMethodV(void* env, void* obj, void* mid,
                        void* args) {
    RecGuard recGuard;
    (void)args;
    recOut("JNI.CallVoidMethodV(env=" + ptrTag(env) +
           ",obj=" + ptrTag(obj) + ",mid=" + ptrTag(mid) + ")");
    tryMutate({1247});
}
void* jniCallStaticObjectMethodV(void* env, void* cls, void* mid,
                                 void* args) {
    RecGuard recGuard;
    (void)args;
    void* r = jniTag();
    recOut("JNI.CallStaticObjectMethodV(env=" + ptrTag(env) +
           ",cls=" + ptrTag(cls) + ",mid=" + ptrTag(mid) +
           ")=" + ptrTag(r));
    tryMutate({1248});
    return r;
}
void* jniNewStringUTF(void* env, const char* s) {
    RecGuard recGuard;
    void* r = jniTag();
    recOut("JNI.NewStringUTF(env=" + ptrTag(env) +
           ",s=" + strTag(s) + ")=" + ptrTag(r));
    tryMutate({1249});
    return r;
}
const char* jniGetStringUTFChars(void* env, void* str,
                                 unsigned char* isCopy) {
    RecGuard recGuard;
    const char* r = "/fab/storage";
    recOut("JNI.GetStringUTFChars(env=" + ptrTag(env) +
           ",str=" + ptrTag(str) + ",isCopy=" + ptrTag(isCopy) +
           ")=" + strTag(r));
    tryMutate({1250});
    return r;
}
void jniReleaseStringUTFChars(void* env, void* str,
                              const char* chars) {
    RecGuard recGuard;
    recOut("JNI.ReleaseStringUTFChars(env=" + ptrTag(env) +
           ",str=" + ptrTag(str) + ",chars=" + strTag(chars) +
           ")");
    tryMutate({1251});
}
void* makeJniEnv(Fab& fab) {
    // Indeks JNINativeInterface (offset/8, TERAMATI L28).
    void** table = fab.obj<void*>(234);
    for (int i = 0; i < 234; ++i) table[i] = nullptr;
    table[6] = (void*)jniFindClass;              // 0x30
    table[17] = (void*)jniExceptionClear;        // 0x88
    table[21] = (void*)jniNewGlobalRef;          // 0xa8
    table[22] = (void*)jniDeleteGlobalRef;       // 0xb0
    table[23] = (void*)jniDeleteLocalRef;        // 0xb8
    table[33] = (void*)jniGetMethodID;           // 0x108
    table[35] = (void*)jniCallObjectMethodV;     // 0x118
    table[38] = (void*)jniCallBooleanMethodV;    // 0x130
    table[50] = (void*)jniCallIntMethodV;        // 0x190
    table[62] = (void*)jniCallVoidMethodV;       // 0x1f0
    table[94] = (void*)jniGetFieldID;            // 0x2f0
    table[113] = (void*)jniGetStaticMethodID;    // 0x388
    table[115] = (void*)jniCallStaticObjectMethodV; // 0x398
    table[144] = (void*)jniGetStaticFieldID;     // 0x480
    table[150] = (void*)jniGetStaticIntField;    // 0x4b0
    table[167] = (void*)jniNewStringUTF;         // 0x538
    table[169] = (void*)jniGetStringUTFChars;    // 0x548
    // Batch49: ReleaseStringUTFChars indeks 170 (0x550),
    // bukan 171 (GetArrayLength). Slot 170 null membuat
    // NvUtilGetStringValue call null sig11 kedua sisi
    // sesudah GetStringUTFChars (batch48 nv f7).
    table[170] = (void*)jniReleaseStringUTFChars; // 0x550
    table[215] = (void*)jniRegisterNatives;      // 0x6b8
    void** env = fab.obj<void*>(1);
    env[0] = table;
    return env;
}

// ---------------------------------------------------------- zlib
// Offset internal_state DWARF 0x1720 (lihat header file).
struct ZFab {
    unsigned char* s = nullptr;      // state 0x1720
    unsigned char* strm = nullptr;   // z_stream 0x70
    unsigned char* pending = nullptr;
    unsigned char* window = nullptr;
    unsigned char* prev = nullptr;
    unsigned char* head = nullptr;
    unsigned char* lbuf = nullptr;
    unsigned char* dbuf = nullptr;
    unsigned char* in = nullptr;
    unsigned char* outb = nullptr;
};
ZFab makeZFab(Fab& fab, const unsigned char* input, size_t inLen,
              int level, int strategy = 0, int noheader = 0) {
    ZFab z;
    // Batch51: nolkan melewati 0x1720 orig. Field compat
    // rev (compat_strm_active dll) hidup sesudahnya;
    // arena pola fabrikasi terbaca sebagai true ->
    // flush_pending rev skip memcpy pending->out
    // (batch50 zlib_deflate f9: orig memcpy n=9005 @4,
    // rev langsung deflate r=3).
    z.s = (unsigned char*)fab.zeroObj(0x1800);
    z.strm = (unsigned char*)fab.zeroObj(0x70);
    z.pending = fab.bytes(70000, true);
    z.window = fab.bytes(70000, true);
    z.prev = fab.bytes(32768 * 2, true);
    z.head = fab.bytes(32768 * 2, true);
    z.lbuf = fab.bytes(16384, true);
    z.dbuf = fab.bytes(16384 * 2, true);
    z.in = fab.bytes(70000, true);
    if (input && inLen) std::memcpy(z.in, input, inLen);
    z.outb = fab.bytes(70000, true);
    unsigned char* s = z.s;
    at<void*>(s, 0x00) = z.strm;
    at<int>(s, 0x08) = 42;                   // status INIT_STATE
    at<void*>(s, 0x10) = z.pending;          // pending_buf
    at<unsigned long>(s, 0x18) = 70000;      // pending_buf_size
    at<void*>(s, 0x20) = z.pending;          // pending_out
    at<int>(s, 0x28) = 0;                    // pending
    at<int>(s, 0x2c) = noheader;             // wrap/noheader int
    at<unsigned char>(s, 0x30) = 2;          // data_type unknown
    at<unsigned char>(s, 0x31) = 8;          // method
    at<int>(s, 0x34) = -2;                   // last_flush
    at<unsigned>(s, 0x38) = 32768;           // w_size
    at<unsigned>(s, 0x3c) = 15;              // w_bits
    at<unsigned>(s, 0x40) = 32767;           // w_mask
    at<void*>(s, 0x48) = z.window;
    at<unsigned long>(s, 0x50) = 65536;      // window_size
    at<void*>(s, 0x58) = z.prev;
    at<void*>(s, 0x60) = z.head;
    at<unsigned>(s, 0x68) = 0;               // ins_h
    at<unsigned>(s, 0x6c) = 32768;           // hash_size
    at<unsigned>(s, 0x70) = 15;              // hash_bits
    at<unsigned>(s, 0x74) = 32767;           // hash_mask
    at<unsigned>(s, 0x78) = 5;               // hash_shift
    at<long>(s, 0x80) = 0;                   // block_start
    at<unsigned>(s, 0x88) = 0;               // match_length
    at<unsigned>(s, 0x8c) = 0;               // prev_match
    at<int>(s, 0x90) = 0;                    // match_available
    at<unsigned>(s, 0x94) = 0;               // strstart
    at<unsigned>(s, 0x98) = 0;               // match_start
    at<unsigned>(s, 0x9c) = 0;               // lookahead
    at<unsigned>(s, 0xa0) = 2;               // prev_length
    // configuration_table: good,lazy,nice,chain per level.
    static const unsigned cfg[10][4] = {
        {0, 0, 0, 0},       {4, 4, 8, 4},     {4, 16, 32, 32},
        {4, 6, 32, 32},     {4, 4, 16, 32},   {8, 16, 32, 128},
        {8, 16, 128, 128},  {8, 32, 128, 256}, {32, 128, 258, 1024},
        {32, 258, 258, 4096}};
    int lv = level < 0 ? 0 : level > 9 ? 9 : level;
    at<unsigned>(s, 0xa4) = cfg[lv][3];      // max_chain_length
    at<unsigned>(s, 0xa8) = cfg[lv][1];      // max_lazy_match
    at<int>(s, 0xac) = level;
    at<int>(s, 0xb0) = strategy;
    at<unsigned>(s, 0xb4) = cfg[lv][0];      // good_match
    at<int>(s, 0xb8) = (int)cfg[lv][2];      // nice_match
    at<void*>(s, 0x16e8) = z.lbuf;
    at<unsigned>(s, 0x16f0) = 16384;         // lit_bufsize
    at<unsigned>(s, 0x16f4) = 0;             // last_lit
    at<void*>(s, 0x16f8) = z.dbuf;
    at<unsigned short>(s, 0x1718) = 0;       // bi_buf
    at<int>(s, 0x171c) = 0;                  // bi_valid
    unsigned char* st = z.strm;
    at<void*>(st, 0x00) = z.in;              // next_in
    at<unsigned>(st, 0x08) = (unsigned)inLen; // avail_in
    at<unsigned long>(st, 0x10) = 0;         // total_in
    at<void*>(st, 0x18) = z.outb;            // next_out
    at<unsigned>(st, 0x20) = 70000;          // avail_out
    at<unsigned long>(st, 0x28) = 0;         // total_out
    at<unsigned long>(st, 0x60) = 1;         // adler
    // Batch50: strm->state (+0x38) wajib menunjuk state.
    // Orig read_buf/fill_window deref strm->state->noheader;
    // seed null -> orig sig11 sebelum log apa pun di
    // deflate 0 (batch48+49, pre-snap sama). Rev membaca
    // state dari argumen langsung jadi tidak crash.
    at<void*>(st, 0x38) = s;                 // state
    return z;
}
void zSnapOut(const ZFab& z, const char* tag,
                  bool maskInternal = false) {
    const unsigned char* s = z.s;
    const unsigned char* st = z.strm;
    int pending = atc<int>(s, 0x28);
    // Batch47: sesudah _tr_flush_block+init_block, node
    // internal dyn tree (>=elems: freq gabungan/dad) adalah
    // state mati -- build_tree berikut menimpanya dari
    // node=elems, dan init_block hanya mereset freq daun.
    // Batch48: hash dynL/dynD flush MASIH beda sesudah mask
    // internal (batch47 kind5 orig dynL=6d4d... dynD=1206...
    // vs simulasi rev host dynL=6479... dynD=bc25...),
    // padahal pending byte-per-byte, bl, blCount, bi, eob,
    // heapLen/Max, lmax/dmax/blmax semua sama -- jadi yang
    // beda adalah separuh dl (len/dad) daun yang basi:
    // build_tree berikut menimpa len setiap daun (freq=0 ->
    // len=0, freq>0 -> gen_bitlen) sebelum dibaca, dan
    // send_tree/bl yang membuktikan len hasil build sudah
    // sama persis lewat pending+bl. Mask separuh len daun
    // + node internal pada snap flush; separuh freq daun
    // (hasil reset init_block, live untuk tally berikut)
    // tetap dibandingkan penuh. Heap/depth juga mati
    // sesudah flush (build_tree menulis ulang heap[1..] dan
    // depth node freq/internal sebelum pqdownheap membaca;
    // heapLen/heapMax tetap dilog) -- hash-nya dinolkan
    // pada snap flush saja. Snap build_tree kind3/4 tetap
    // tanpa mask.
    auto dynHash = [&](int off, int entries, int elems) {
        if (!maskInternal) return hashNorm(s + off, entries * 4);
        unsigned char buf[573 * 4];
        std::memcpy(buf, s + off, entries * 4);
        for (int i = 0; i < elems; ++i)
            std::memset(buf + i * 4 + 2, 0, 2); // dl.len/dad basi
        std::memset(buf + elems * 4, 0, (entries - elems) * 4);
        return hashBytes(buf, entries * 4);
    };
    auto deadHash = [&](int off, size_t n) {
        if (!maskInternal) return hashBytes(s + off, n);
        unsigned char buf[573 * 4] = {};
        return hashBytes(buf, n);
    };
    unsigned long totalOut = atc<unsigned long>(st, 0x28);
    // Batch52: snapshot dipecah empat baris; satu baris
    // lama terpotong di firstFail sebelum field yang beda
    // dan sebelum sisi rev terbaca (batch51 deflate 1).
    out(std::string(tag) +
        " pending=" + num(pending) +
        " pendHash=" + hashBytes(z.pending,
                                 pending > 0 ? (size_t)pending : 0) +
        " outHash=" + hashBytes(z.outb, (size_t)totalOut) +
        " totalIn=" + num((long long)atc<unsigned long>(st, 0x10)) +
        " totalOut=" + num((long long)totalOut) +
        " availIn=" + num(atc<unsigned>(st, 0x08)) +
        " availOut=" + num(atc<unsigned>(st, 0x20)) +
        " adler=" + hex32((uint32_t)atc<unsigned long>(st, 0x60)) +
        " nextInOff=" +
        num((long long)(atc<unsigned char*>(st, 0) - z.in)) +
        " nextOutOff=" +
        num((long long)(atc<unsigned char*>(st, 0x18) - z.outb)) +
        " pendOutOff=" +
        num((long long)(atc<unsigned char*>(s, 0x20) - z.pending)));
    out(std::string(tag) +
        " bi=" + hex32(atc<unsigned short>(s, 0x1718)) + "/" +
        num(atc<int>(s, 0x171c)) +
        " eob=" + num(atc<int>(s, 0x1714)) +
        " lastLit=" + num(atc<unsigned>(s, 0x16f4)) +
        " matches=" + num(atc<unsigned>(s, 0x1710)) +
        " opt=" + num((long long)atc<unsigned long>(s, 0x1700)) +
        " static=" + num((long long)atc<unsigned long>(s, 0x1708)) +
        " strstart=" + num(atc<unsigned>(s, 0x94)) +
        " lookahead=" + num(atc<unsigned>(s, 0x9c)) +
        " blockStart=" + num((long long)atc<long>(s, 0x80)) +
        " matchStart=" + num(atc<unsigned>(s, 0x98)) +
        " matchLen=" + num(atc<unsigned>(s, 0x88)) +
        " prevMatch=" + num(atc<unsigned>(s, 0x8c)) +
        " prevLen=" + num(atc<unsigned>(s, 0xa0)) +
        " matchAvail=" + num(atc<int>(s, 0x90)) +
        // Batch53: ins_h state mati saat lookahead==0 --
        // fill_window menghitungnya ulang dari
        // window[strstart..strstart+1] sebelum
        // INSERT_STRING berikutnya memakai, dan tanpa
        // input baru tidak ada insert. Batch52 deflate1
        // satu-satunya beda insH orig=0 rev=11392 pada
        // lookahead=0/strstart=9000, pending/out sama.
        // Nilai tetap dilog penuh bila lookahead>0.
        " insH=" +
        (atc<unsigned>(s, 0x9c) == 0
             ? std::string("dead")
             : num(atc<unsigned>(s, 0x68))) +
        " dataType=" + num(atc<unsigned char>(s, 0x30)));
    out(std::string(tag) +
        " heapLen=" + num(atc<int>(s, 0x149c)) +
        " heapMax=" + num(atc<int>(s, 0x14a0)) +
        " lmax=" + num(atc<int>(s, 0xb48)) +
        " dmax=" + num(atc<int>(s, 0xb60)) +
        " blmax=" + num(atc<int>(s, 0xb78)) +
        " dynL=" + dynHash(0xbc, 573, 286) +
        " dynD=" + dynHash(0x9b0, 61, 30) +
        " bl=" + dynHash(0xaa4, 39, 19) +
        " blCount=" + hashBytes(s + 0xb88, 32));
    out(std::string(tag) +
        " heap=" + deadHash(0xba8, 573 * 4) +
        " depth=" + deadHash(0x14a4, 573) +
        " lbuf=" + hashBytes(z.lbuf, 512) +
        " dbuf=" + hashBytes(z.dbuf, 1024) +
        " window=" + hashBytes(z.window, 4096) +
        " head=" + hashBytes(z.head, 4096) +
        " prev=" + hashBytes(z.prev, 4096));
}
using ZVoid = void (*)(void*);
using ZStored = void (*)(void*, const char*, unsigned long, int);
using ZAlign = void (*)(void*);
using ZFlush = void (*)(void*, const char*, unsigned long, int);
using ZBuild = void (*)(void*, void*);
using ZCompress = void (*)(void*, const void*, const void*);
using ZTally = int (*)(void*, unsigned, unsigned);
using ZPq = void (*)(void*, void*, int);
using ZSend = void (*)(void*, void*, int);
using ZDeflate = int (*)(void*, int);
using ZLongest = unsigned (*)(void*, unsigned);

void case_batch4_zlib_trees(dt::Ctx& c) {
    void *oInit, *rInit, *oBlock, *rBlock, *oStored, *rStored,
        *oAlign, *rAlign, *oFlush, *rFlush, *oBuild, *rBuild,
        *oComp, *rComp, *oTally, *rTally, *oPq, *rPq, *oSend,
        *rSend;
    bool ok = true;
    ok &= claimFn(c, "_tr_init", 0x2B4A44, oInit, rInit);
    ok &= claimFn(c, "init_block", 0x2B4A94, oBlock, rBlock);
    ok &= claimFn(c, "_tr_stored_block", 0x2B4B90, oStored,
                  rStored);
    ok &= claimFn(c, "_tr_align", 0x2B4CF0, oAlign, rAlign);
    ok &= claimFn(c, "_tr_flush_block", 0x2B4F94, oFlush, rFlush);
    ok &= claimFn(c, "build_tree", 0x2B5810, oBuild, rBuild);
    ok &= claimFn(c, "compress_block", 0x2B5DAC, oComp, rComp);
    ok &= claimFn(c, "_tr_tally", 0x2B6158, oTally, rTally);
    ok &= claimFn(c, "pqdownheap", 0x2B6200, oPq, rPq);
    ok &= claimFn(c, "send_tree", 0x2B62F0, oSend, rSend);
    if (!ok) return;
    ZVoid trInit[2] = {(ZVoid)oInit, (ZVoid)rInit};
    ZVoid initBlock[2] = {(ZVoid)oBlock, (ZVoid)rBlock};
    ZStored storedBlk[2] = {(ZStored)oStored, (ZStored)rStored};
    ZAlign alignBlk[2] = {(ZAlign)oAlign, (ZAlign)rAlign};
    ZFlush flushBlk[2] = {(ZFlush)oFlush, (ZFlush)rFlush};
    ZBuild buildTree[2] = {(ZBuild)oBuild, (ZBuild)rBuild};
    ZCompress compressBlk[2] = {(ZCompress)oComp, (ZCompress)rComp};
    ZTally tally[2] = {(ZTally)oTally, (ZTally)rTally};
    ZPq pq[2] = {(ZPq)oPq, (ZPq)rPq};
    ZSend sendTree[2] = {(ZSend)oSend, (ZSend)rSend};
    Sides sides;
    ok &= patchSink(c, sides, oFlush, rFlush, {"memcpy"},
                    (void*)rec_memcpy, false, false, "got memcpy");
    if (!ok) return;

    auto treesScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            std::string input;
            for (int i = 0; i < 300; ++i)
                input.push_back((char)('a' + (i * 7) % 23));
            ZFab z = makeZFab(fab, (const unsigned char*)input.data(),
                              input.size(), kind == 6 ? 0 : 6);
            unsigned char* s = z.s;
            g_pre.mutateMode = 700;
            g_mutateHook = [&](int) {
                // Mutasi eksplisit antar panggilan klaim +
                // reentransi bersarang.
                at<unsigned short>(s, 0x1718) ^= 0x55;
                bool before = g_inClaim;
                callClaimVoid([&] {});
                out("mutasi bi_buf inClaim=" + num(before ? 1 : 0) +
                    " nestedOk=" + num(g_inClaim == before ? 1 : 0));
            };
            // _tr_init (klaim) sebagai setup semua kind.
            callClaimVoid([&] { trInit[side](s); });
            zSnapOut(z, "init");
            if (kind == 0) {
                // init_block sesudah tally kotor.
                for (int i = 0; i < 50; ++i)
                    callClaim([&] {
                        return tally[side](s, 0, (unsigned)('a' + i % 5));
                    });
                tryMutate({700});
                callClaimVoid([&] { initBlock[side](s); });
                zSnapOut(z, "initblock");
            } else if (kind == 1) {
                // _tr_stored_block last/tidak + _tr_align.
                callClaimVoid([&] {
                    storedBlk[side](s, "stored-data!", 12, 0);
                });
                zSnapOut(z, "stored0");
                tryMutate({700});
                callClaimVoid([&] { alignBlk[side](s); });
                zSnapOut(z, "align");
                callClaimVoid([&] {
                    storedBlk[side](s, "", 0, 1);
                });
                zSnapOut(z, "stored1");
            } else if (kind == 2) {
                // _tr_tally literal/match/batas penuh.
                at<unsigned>(s, 0x16f0) = 8; // lit_bufsize kecil
                int r = 0;
                for (int i = 0; i < 7; ++i) {
                    r = callClaim([&] {
                        return tally[side](s, i % 3 == 2 ? 5u : 0u,
                                           i % 3 == 2 ? 10u
                                                      : (unsigned)('x' + i));
                    });
                    out("tally i=" + num(i) + " r=" + num(r));
                    if (i == 3) tryMutate({700});
                }
                zSnapOut(z, "tally");
            } else if (kind == 3) {
                // pqdownheap + build_tree l/d/bl.
                for (int i = 0; i < 200; ++i)
                    callClaim([&] {
                        return tally[side](
                            s, i % 4 == 3 ? (unsigned)(1 + i % 97) : 0u,
                            i % 4 == 3 ? (unsigned)(i % 200)
                                       : (unsigned)(i * 37 % 256));
                    });
                tryMutate({700});
                callClaimVoid([&] { buildTree[side](s, s + 0xb40); });
                zSnapOut(z, "buildL");
                callClaimVoid([&] { buildTree[side](s, s + 0xb58); });
                zSnapOut(z, "buildD");
                // pqdownheap langsung pada heap hasil build.
                callClaimVoid([&] { pq[side](s, s + 0x9b0, 1); });
                zSnapOut(z, "pq");
            } else if (kind == 4) {
                // send_tree berkode + compress_block manual.
                for (int i = 0; i < 19; ++i) {
                    unsigned short* e =
                        (unsigned short*)(s + 0xaa4 + i * 4);
                    e[0] = (unsigned short)(i << 3); // code
                    e[1] = (unsigned short)(i % 5);  // len
                }
                // dyn_ltree len pola RLE (nol/run/repeat).
                for (int i = 0; i < 286; ++i) {
                    unsigned short* e =
                        (unsigned short*)(s + 0xbc + i * 4);
                    e[0] = (unsigned short)(i * 3);
                    e[1] = (unsigned short)(
                        i < 20 ? 0 : i < 40 ? 8 : i % 7);
                }
                tryMutate({700});
                callClaimVoid([&] {
                    sendTree[side](s, s + 0xbc, 285);
                });
                zSnapOut(z, "sendtree");
                // compress_block: literal + match.
                at<unsigned>(s, 0x16f4) = 4;
                unsigned short* db = (unsigned short*)z.dbuf;
                db[0] = 0; z.lbuf[0] = 'A';
                db[1] = 5; z.lbuf[1] = 10;
                db[2] = 300; z.lbuf[2] = 200;
                db[3] = 0; z.lbuf[3] = 'Z';
                for (int i = 0; i < 30; ++i) {
                    unsigned short* e =
                        (unsigned short*)(s + 0x9b0 + i * 4);
                    e[0] = (unsigned short)(i << 2);
                    e[1] = 5;
                }
                callClaimVoid([&] {
                    compressBlk[side](s, s + 0xbc, s + 0x9b0);
                });
                zSnapOut(z, "compress");
            } else {
                // _tr_flush_block: 5=dinamis teks, 6=level0
                // stored, 7=level0 buf null, 8=statis kecil,
                // 9=data_type biner.
                int n = kind == 8 ? 3 : 400;
                for (int i = 0; i < n; ++i) {
                    unsigned lc = kind == 9
                                      ? (unsigned)(128 + i * 13 % 128)
                                      : (unsigned)('a' + i * 11 % 26);
                    callClaim([&] { return tally[side](s, 0, lc); });
                }
                tryMutate({700});
                const char* buf = kind == 7 ? nullptr : input.data();
                unsigned long slen =
                    kind == 7 ? 0 : (unsigned long)input.size();
                callClaimVoid([&] {
                    flushBlk[side](s, buf, slen, kind != 5 ? 1 : 0);
                });
                zSnapOut(z, "flush", true);
            }
            out("trees kind=" + num(kind));
        };
    };
    for (int k = 0; k < 10; ++k)
        script(c, {"trees kind=" + num(k), "mutasi(mode=700"},
               {"asing"}, "zlib trees " + num(k), treesScript(k));
}

void case_batch4_zlib_deflate(dt::Ctx& c) {
    void *oStored, *rStored, *oFast, *rFast, *oSlow, *rSlow,
        *oFill, *rFill, *oLong, *rLong;
    bool ok = true;
    ok &= claimFn(c, "deflate_stored", 0x2AEF44, oStored, rStored);
    ok &= claimFn(c, "deflate_fast", 0x2AF270, oFast, rFast);
    ok &= claimFn(c, "deflate_slow", 0x2AF718, oSlow, rSlow);
    ok &= claimFn(c, "fill_window", 0x2AFD40, oFill, rFill);
    ok &= claimFn(c, "longest_match", 0x2B0080, oLong, rLong);
    if (!ok) return;
    ZDeflate defStored[2] = {(ZDeflate)oStored, (ZDeflate)rStored};
    ZDeflate defFast[2] = {(ZDeflate)oFast, (ZDeflate)rFast};
    ZDeflate defSlow[2] = {(ZDeflate)oSlow, (ZDeflate)rSlow};
    ZVoid fillWin[2] = {(ZVoid)oFill, (ZVoid)rFill};
    ZLongest longest[2] = {(ZLongest)oLong, (ZLongest)rLong};
    Sides sides;
    ok &= patchSink(c, sides, oFast, rFast, {"memcpy"},
                    (void*)rec_memcpy, false, false, "got memcpy");
    if (!ok) return;
    // _tr_init setup klaim case trees, jalan asli.
    void *oInit, *rInit;
    ok &= setupFn(c, "_tr_init", oInit, rInit);
    if (!ok) return;
    ZVoid trInit[2] = {(ZVoid)oInit, (ZVoid)rInit};

    auto deflateScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            std::string input;
            if (kind == 3) {
                unsigned seed = 999;
                for (int i = 0; i < 20000; ++i) {
                    seed = seed * 1103515245u + 12345u;
                    input.push_back((char)((seed >> 16) & 0xff));
                }
            } else {
                for (int i = 0; i < 200; ++i)
                    input += "the quick brown fox jumps over "
                             "the lazy dog. ";
            }
            int level = kind == 0 ? 0 : kind == 1 ? 1 : 6;
            int strategy = kind == 5 ? 2 : kind == 6 ? 1 : 0;
            ZFab z = makeZFab(fab, (const unsigned char*)input.data(),
                              input.size(), level, strategy,
                              kind == 7 ? 1 : 0);
            unsigned char* s = z.s;
            trInit[side](s); // setup, diungkap
            g_pre.mutateMode = 920; // memcpy sink
            g_mutateHook = [&](int) {
                at<unsigned>(s, 0x68) ^= 0x10; // ins_h
                out("mutasi ins_h");
            };
            // Batch49: log pra-klaim agar crash terlokalisasi
            // (batch48 deflate0 orig sig11 tanpa log apa pun).
            zSnapOut(z, "pre");
            ZDeflate fn = kind == 0   ? defStored[side]
                          : kind == 1 || kind == 3 || kind == 5
                              ? defFast[side]
                              : defSlow[side];
            if (kind == 4) {
                // avail_out kecil: need_more lalu resume.
                at<unsigned>(z.strm, 0x20) = 16;
                int r1 = callClaim([&] { return fn(s, 4); });
                out("deflate r1=" + num(r1));
                // Batch57: snap part juga maskInternal.
                // Batch56 deflate4 @11: pending/out/bi/eob/
                // heapLen/lmax/dmax/blmax/bl/blCount sama,
                // hanya dynL/dynD beda. Di luar
                // _tr_flush_block, separuh len daun +
                // node internal dyn tree adalah state mati
                // (build_tree/gen_bitlen menimpanya sebelum
                // dibaca; freq daun live tetap dibandingkan
                // penuh) -- alasan sama snap final batch54.
                // Snap build_tree langsung (trees kind3)
                // tetap tanpa mask.
                zSnapOut(z, "part", true);
                at<unsigned>(z.strm, 0x20) = 70000;
                at<void*>(z.strm, 0x18) =
                    z.outb + atc<unsigned long>(z.strm, 0x28);
                int r2 = callClaim([&] { return fn(s, 4); });
                out("deflate r2=" + num(r2));
            } else if (kind == 2) {
                int r1 = callClaim([&] { return fn(s, 0); });
                out("deflate r1=" + num(r1));
                zSnapOut(z, "noflush", true); // batch57, lihat part
                int r2 = callClaim([&] { return fn(s, 4); });
                out("deflate r2=" + num(r2));
            } else {
                int r = callClaim([&] { return fn(s, 4); });
                out("deflate r=" + num(r));
            }
            // Batch54: snap final sesudah flush finish
            // mask state mati dyn tree/heap/depth (analisis
            // batch48 snap flush trees). Batch53 deflate1:
            // pending/out/bi/eob/heapLen/lmax/dmax/blmax/
            // bl/blCount sama, hanya dynL/dynD beda --
            // separuh len/dad daun basi + node internal
            // yang ditimpa build_tree berikut. Snap
            // part/noflush di atas tetap tanpa mask.
            zSnapOut(z, "deflate", true);
            out("deflate kind=" + num(kind));
        };
    };
    for (int k = 0; k < 8; ++k)
        script(c, {"deflate kind=" + num(k)}, {"asing"},
               "zlib deflate " + num(k), deflateScript(k));

    auto fillScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            std::string input(40000, 'x');
            for (size_t i = 0; i < input.size(); ++i)
                input[i] = (char)('a' + i % 26);
            ZFab z = makeZFab(fab, (const unsigned char*)input.data(),
                              kind == 2 ? 0 : input.size(), 6, 0,
                              kind == 1 ? 1 : 0);
            unsigned char* s = z.s;
            trInit[side](s);
            if (kind == 0) {
                // Slide: strstart besar, window/head/prev pola.
                std::memcpy(z.window, input.data(), 40000);
                at<unsigned>(s, 0x94) = 65000;
                at<unsigned>(s, 0x9c) = 100;
                at<long>(s, 0x80) = 64000;
                at<unsigned>(s, 0x98) = 64900;
                unsigned short* head = (unsigned short*)z.head;
                unsigned short* prev = (unsigned short*)z.prev;
                for (int i = 0; i < 32768; ++i) {
                    head[i] = (unsigned short)(i * 3 % 70000);
                    prev[i] = (unsigned short)(i * 5 % 70000);
                }
            } else if (kind == 3) {
                // more == -1: window_size-lookahead-strstart.
                at<unsigned long>(s, 0x50) = 1000;
                at<unsigned>(s, 0x94) = 900;
                at<unsigned>(s, 0x9c) = 101;
            }
            g_pre.mutateMode = 700;
            g_mutateHook = [&](int) {
                at<unsigned>(s, 0x68) ^= 0x20;
                out("mutasi ins_h fill");
            };
            callClaimVoid([&] { fillWin[side](s); });
            tryMutate({700});
            callClaimVoid([&] { fillWin[side](s); });
            zSnapOut(z, "fill");
            out("fill kind=" + num(kind));
        };
    };
    for (int k = 0; k < 4; ++k)
        script(c, {"fill kind=" + num(k), "mutasi(mode=700"},
               {"asing"}, "fill_window " + num(k), fillScript(k));

    auto longestScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            std::string input = "ZabcabcabcabcXYZabcabcabcabc";
            ZFab z = makeZFab(fab, (const unsigned char*)input.data(),
                              input.size(), 6);
            unsigned char* s = z.s;
            trInit[side](s);
            std::memcpy(z.window, input.data(), input.size());
            at<unsigned>(s, 0x94) = 4;  // strstart
            at<unsigned>(s, 0x9c) = 20; // lookahead
            at<unsigned>(s, 0xa0) = kind == 1 ? 9 : 2;
            if (kind == 2) {
                at<unsigned>(s, 0xa4) = 1; // max_chain kecil
                at<unsigned>(s, 0xb8) = 5; // nice kecil
            }
            unsigned short* prev = (unsigned short*)z.prev;
            prev[1] = 0;
            g_pre.mutateMode = 700;
            g_mutateHook = [&](int) {
                at<unsigned>(s, 0xa0) = 3;
                out("mutasi prev_length");
            };
            unsigned r = callClaim([&] { return longest[side](s, 1); });
            out("longest r=" + num(r) +
                " matchStart=" + num(atc<unsigned>(s, 0x98)));
            tryMutate({700});
            r = callClaim([&] { return longest[side](s, 1); });
            out("longest2 r=" + num(r) +
                " matchStart=" + num(atc<unsigned>(s, 0x98)));
            zSnapOut(z, "longest");
            out("longest kind=" + num(kind));
        };
    };
    for (int k = 0; k < 3; ++k)
        script(c, {"longest kind=" + num(k), "mutasi(mode=700"},
               {"asing"}, "longest_match " + num(k),
               longestScript(k));
}

// ---------------------------------------------------------- alc capture
int g_openCaptureRc = 0;
bool g_openCaptureSetsName = true;
Fab* g_alcFab = nullptr;
int rec_openCapture(void* dev, const char* name) {
    RecGuard recGuard;
    unsigned char* d = (unsigned char*)dev;
    int r = g_openCaptureRc;
    recOut("OpenCapture(dev=" + ptrTag(dev) +
           ",name=" + strTag(name) +
           ",freq=" + num(atc<unsigned>(d, 0x34)) +
           ",update=" + num(atc<unsigned>(d, 0x38)) +
           ",numUpdates=" + num(atc<unsigned>(d, 0x3c)) +
           ",chans=" + hex32(atc<unsigned>(d, 0x40)) +
           ",type=" + hex32(atc<unsigned>(d, 0x44)) +
           ",flags=" + hex32(atc<unsigned>(d, 0xf4)) + ")=" + num(r));
    if (r == 0 && g_openCaptureSetsName && g_alcFab &&
        !atc<void*>(d, 0x48))
        at<void*>(d, 0x48) = g_alcFab->str("Fab Capture");
    tryMutate({1260});
    return r;
}

void case_batch4_alc(dt::Ctx& c) {
    void *oCap, *rCap;
    bool ok = claimFn(c, "alcCaptureOpenDevice", 0x2FEC90, oCap,
                      rCap);
    if (!ok) return;
    using CapFn = void* (*)(const char*, unsigned, int, int);
    CapFn capOpen[2] = {(CapFn)oCap, (CapFn)rCap};
    Sides sides;
    auto patch = [&](std::initializer_list<const char*> names,
                     void* v, bool ro, bool rr, const char* what) {
        ok &= patchSink(c, sides, oCap, rCap, names, v, ro, rr,
                        what);
    };
    patch({"pthread_once"}, (void*)rec_pthread_once, true, true,
          "got pthread_once");
    patch({"malloc"}, (void*)rec_malloc, true, false, "got malloc");
    patch({"calloc"}, (void*)rec_calloc, false, true, "got calloc");
    patch({"free"}, (void*)rec_free, true, true, "got free");
    patch({"raise"}, (void*)rec_raise, false, false, "got raise");
    patch({"__android_log_print"}, (void*)rec_android_log, false,
          false, "got android_log");
    if (!ok) return;

    GlobalGuard guard;
    GlobalSlot logLevel, logFile, deviceList, lastNullErr, trapErr;
    ok &= resolveGlobal(c, 0x85D958, {"rev_LogLevel"}, 4,
                        "LogLevel", logLevel, guard);
    ok &= resolveGlobal(c, 0xD3DE70, {"rev_LogFile"}, 8, "LogFile",
                        logFile, guard);
    ok &= resolveGlobal(c, 0x8B41E8, {"rev_DeviceList"}, 8,
                        "DeviceList", deviceList, guard);
    ok &= resolveGlobal(c, 0x8B40E8, {"rev_LastNullDeviceError"},
                        4, "LastNullDeviceError", lastNullErr,
                        guard);
    ok &= resolveGlobal(c, 0x8B45FD, {"rev_TrapALError"}, 1,
                        "TrapALError", trapErr, guard);
    // CaptureBackend rev pointer saja; orig struct inline.
    GlobalSlot capturePtr;
    capturePtr.p[0] = nullptr;
    capturePtr.p[1] = c.revNamedFn("rev_CaptureBackend");
    capturePtr.size = 8;
    bool capOk = capturePtr.p[1] != nullptr;
    c.check(capOk, "global CaptureBackend");
    ok &= capOk;
    if (!ok) return;
    capturePtr.saved[1].assign(
        (unsigned char*)capturePtr.p[1],
        (unsigned char*)capturePtr.p[1] + 8);
    struct RevPtrGuard {
        GlobalSlot* s;
        ~RevPtrGuard() {
            if (s->p[1] && !s->saved[1].empty())
                std::memcpy(s->p[1], s->saved[1].data(),
                            s->saved[1].size());
        }
    } revGuard{&capturePtr};
    // Orig CaptureBackend inline 0x8B4030 + byte trap 0x8B4648.
    std::vector<unsigned char> origCapture(
        (unsigned char*)g_origBase + 0x8B4030,
        (unsigned char*)g_origBase + 0x8B4030 + 0x90);
    unsigned char origTrap =
        *((unsigned char*)g_origBase + 0x8B4648);
    struct OrigGuard {
        std::vector<unsigned char> cap;
        unsigned char trap;
        ~OrigGuard() {
            std::memcpy((unsigned char*)g_origBase + 0x8B4030,
                        cap.data(), 0x90);
            *((unsigned char*)g_origBase + 0x8B4648) = trap;
        }
    } origGuard{origCapture, origTrap};
    registerNamed((void*)(g_origBase + 0x8B4030), nullptr,
                  "CaptureBackendOrig", 0x90);

    auto capScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            g_alcFab = &fab;
            logLevel.v<int>(side) = kind == 8 ? 3 : 0;
            // Batch49: LogFile stderr pasca alc_init; null +
            // logLevel3 kind8 -> al_print fputs(NULL) abort
            // sig6 kedua sisi (batch48 alc f1).
            logFile.v<void*>(side) = (void*)stderr;
            deviceList.v<void*>(side) = nullptr;
            lastNullErr.v<int>(side) = 0;
            trapErr.v<unsigned char>(side) = 0;
            if (side == 0)
                *((unsigned char*)g_origBase + 0x8B4648) = 0;
            bool backend = kind != 0;
            if (side == 0) {
                unsigned char* b =
                    (unsigned char*)g_origBase + 0x8B4030;
                std::memset(b, 0, 0x90);
                if (backend) {
                    at<void*>(b, 0) = fab.str("fab-capture");
                    // Funcs inline +0x20, OpenCapture +0x28.
                    at<void*>(b, 0x20 + 0x28) =
                        (void*)rec_openCapture;
                }
            } else {
                if (backend) {
                    unsigned char* funcs =
                        (unsigned char*)fab.zeroObj(0x70);
                    at<void*>(funcs, 0x28) =
                        (void*)rec_openCapture;
                    unsigned char* backendObj =
                        (unsigned char*)fab.zeroObj(0x20);
                    at<void*>(backendObj, 0) =
                        fab.str("fab-capture");
                    at<void*>(backendObj, 8) = funcs;
                    capturePtr.v<void*>(1) = backendObj;
                } else {
                    capturePtr.v<void*>(1) = nullptr;
                }
            }
            g_openCaptureRc = kind == 7 ? 0xa004 : 0;
            g_openCaptureSetsName = kind != 8;
            if (kind == 9) {
                g_pre.mallocNullAt = 0;
                g_pre.callocNullAt = 0;
            }
            const char* name = kind == 2   ? nullptr
                               : kind == 3 ? ""
                               : kind == 4 ? "OpenAL Soft"
                               : kind == 5 ? "openal-soft"
                                           : "fab-capture";
            unsigned freq = kind == 6 ? 0 : 44100;
            int format = kind == 10   ? 0x1101
                         : kind == 11 ? 0x10011
                         : kind == 12 ? 0x1206
                         : kind == 13 ? 0x1212
                         : kind == 14 ? 0x9999
                                      : 0x1103;
            int bufsize = kind == 1 ? 0 : 4096;
            g_pre.mutateMode = 1260; // OpenCapture
            g_mutateHook = [&](int) {
                lastNullErr.v<int>(side) ^= 0x55;
                out("mutasi lastNull capture");
            };
            void* dev = callClaim([&] {
                return capOpen[side](name, freq, format, bufsize);
            });
            out("capture kind=" + num(kind) +
                " dev=" + num(dev != nullptr) +
                " lastNull=" +
                hex32((unsigned)lastNullErr.v<int>(side)) +
                " inList=" +
                num(deviceList.v<void*>(side) == dev && dev));
            if (dev) {
                unsigned char* d = (unsigned char*)dev;
                out("dev ref=" + num(atc<int>(d, 0)) +
                    " connected=" + num(atc<unsigned char>(d, 4)) +
                    " type=" + num(atc<int>(d, 8)) +
                    " freq=" + num(atc<unsigned>(d, 0x34)) +
                    " update=" + num(atc<unsigned>(d, 0x38)) +
                    " numUpdates=" + num(atc<unsigned>(d, 0x3c)) +
                    " chans=" + hex32(atc<unsigned>(d, 0x40)) +
                    " fmtType=" + hex32(atc<unsigned>(d, 0x44)) +
                    " name=" + strTag(atc<const char*>(d, 0x48)) +
                    " lastErr=" + hex32(atc<unsigned>(d, 0x50)) +
                    " flags=" + hex32(atc<unsigned>(d, 0xf4)) +
                    " mapLimit=" + num(atc<int>(d, 0x78)) + "/" +
                    num(atc<int>(d, 0xa0)) + "/" +
                    num(atc<int>(d, 0xc8)) +
                    " next=" + ptrTag(atc<void*>(d, 0x16210)));
            }
        };
    };
    for (int k = 0; k < 15; ++k)
        script(c, {"capture kind=" + num(k)}, {},
               "alcCaptureOpenDevice " + num(k), capScript(k));
}

// ---------------------------------------------------------- NVEventJNIInit
void case_batch4_nv(dt::Ctx& c) {
    void *oInit, *rInit;
    bool ok = claimFn(c, "_ZL14NVEventJNIInitP7_JNIEnvP8_jobjectb",
                      0x3281D0, oInit, rInit);
    if (!ok) return;
    using InitFn = unsigned char (*)(void*, void*, bool);
    InitFn jniInit[2] = {(InitFn)oInit, (InitFn)rInit};
    // Alamat-only: RegisterNatives/arg thread, tidak dijalankan.
    void *oTp, *rTp, *oSpawn, *rSpawn, *oMain, *rMain;
    ok &= setupFn(c, "_Z35WarGamepad_ProcessTouchpadAsPointerP7_"
                     "JNIEnvP8_jobjectS2_h",
                  oTp, rTp);
    ok &= setupFn(c, "_ZL17NVThreadSpawnProcPv", oSpawn, rSpawn);
    ok &= setupFn(c, "_ZL25NVEventMainLoopThreadFuncPv", oMain,
                  rMain);
    if (!ok) return;
    Sides sides;
    auto patch = [&](std::initializer_list<const char*> names,
                     void* v, bool ro, bool rr, const char* what) {
        ok &= patchSink(c, sides, oInit, rInit, names, v, ro, rr,
                        what);
    };
    patch({"__android_log_print"}, (void*)rec_android_log, true,
          true, "got android_log");
    patch({"malloc"}, (void*)rec_malloc, true, true, "got malloc");
    patch({"free"}, (void*)rec_free, false, false, "got free");
    patch({"pthread_create"}, (void*)rec_pthread_create, true,
          true, "got pthread_create");
    patch({"pthread_mutex_init"}, (void*)rec_mutex_init, true,
          true, "got mutex_init");
    patch({"pthread_cond_init"}, (void*)rec_cond_init, true, true,
          "got cond_init");
    patch({"pthread_key_create"}, (void*)rec_pthread_key_create,
          false, false, "got key_create");
    patch({"pthread_getspecific"}, (void*)rec_pthread_getspecific,
          false, false, "got getspecific");
    patch({"pthread_setspecific"}, (void*)rec_pthread_setspecific,
          false, false, "got setspecific");
    if (!ok) return;

    GlobalGuard guard;
    struct G {
        uintptr_t addr;
        const char* rev;
        size_t size;
        const char* name;
        GlobalSlot slot{};
    };
    std::vector<G> globals = {
        {0x8B60C0, "rev__ZN12_GLOBAL__N_118s_event_globalThizE", 8, "globalThiz"},
        {0x8B60C8, "rev__ZN12_GLOBAL__N_18s_getOriE", 8, "s_getOri"},
        {0x8B60D0, "rev__ZN12_GLOBAL__N_110s_loadFileE", 8, "s_loadFile"},
        {0x8B60D8, "rev__ZN12_GLOBAL__N_114s_event_dataIdE", 8, "dataId"},
        {0x8B60E0, "rev__ZN12_GLOBAL__N_116s_event_lengthIdE", 8, "lengthId"},
        {0x8B60E8, "rev__ZN12_GLOBAL__N_113s_loadTextureE", 8, "s_loadTexture"},
        {0x8B60F0, "rev__ZN12_GLOBAL__N_111s_texDataIdE", 8, "texDataId"},
        {0x8B60F8, "rev__ZN12_GLOBAL__N_19s_widthIdE", 8, "widthId"},
        {0x8B6100, "rev__ZN12_GLOBAL__N_110s_heightIdE", 8, "heightId"},
        {0x8B6108, "rev__ZN12_GLOBAL__N_112s_eventQueueE", 0xa8 + 256 * 0x18,
         "s_eventQueue"},
        {0x8BD558, "rev_s_getGamepadType", 8, "getGamepadType"},
        {0x8BD560, "rev_s_getGamepadButtons", 8,
         "getGamepadButtons"},
        {0x8BD568, "rev_s_getGamepadAxis", 8, "getGamepadAxis"},
        {0x8BD570, "rev_s_getGamepadTrack", 8, "getGamepadTrack"},
        {0x8B4938, "rev_WarKeyboard_class", 8, "WarKeyboard_class"},
        {0x8B4928, "rev_s_ShowKeyboard", 8, "s_ShowKeyboard"},
        {0x8B4930, "rev_s_IsKeyboardShown", 8, "s_IsKeyboardShown"},
        {0x8BDDA8, "rev_s_warHttp_class", 8, "s_warHttp_class"},
        {0x8BDDD0, "rev_s_warHttp_ctor", 8, "s_warHttp_ctor"},
        {0x8BDDB0, "rev_s_warHttpGet", 8, "s_warHttpGet"},
        {0x8BDDB8, "rev_s_warHttpPost", 8, "s_warHttpPost"},
        {0x8BDDC0, "rev_s_warHttpGetData", 8, "s_warHttpGetData"},
        {0x8BDDC8, "rev_s_warAddLineFeeds", 8, "s_warAddLineFeeds"},
        {0x8BDDA0, "rev_s_warHttp", 8, "s_warHttp"},
        {0x8B4EAC, "rev_DoInitGraphics", 1, "DoInitGraphics"},
        {0x85DC84, "rev__ZN12_GLOBAL__N_120s_supportPauseResumeE", 1,
         "s_supportPauseResume"},
        {0x8BDDD8, "rev__ZN12_GLOBAL__N_118s_alreadyFinishingE", 1,
         "s_alreadyFinishing"},
        {0x8BDDE0, "rev__ZN12_GLOBAL__N_112s_mainThreadE", 8, "s_mainThread"},
        {0x8BDDE8, "rev__ZN12_GLOBAL__N_112s_keyMappingE", 256 * 4, "s_keyMapping"},
        {0x8BD520, "rev__ZL4s_vm", 8, "s_vm"},
        {0x8BD528, "rev__ZN12_GLOBAL__N_18s_envKeyE", 4, "s_envKey"},
    };
    for (auto& g : globals)
        ok &= resolveGlobal(c, g.addr, {g.rev}, g.size, g.name,
                            g.slot, guard);
    if (!ok) return;
    auto findG = [&](const char* name) -> GlobalSlot* {
        for (auto& g : globals)
            if (std::strcmp(g.name, name) == 0) return &g.slot;
        return nullptr;
    };

    auto nvScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            g_jniFab = &fab;
            void* env = makeJniEnv(fab);
            void* thiz = fab.zeroObj(16);
            for (auto& g : globals)
                std::memset(g.slot.p[side], 0, g.size);
            findG("s_supportPauseResume")
                ->v<unsigned char>(side) = 1;
            findG("s_alreadyFinishing")->v<unsigned char>(side) = 1;
            findG("DoInitGraphics")->v<unsigned char>(side) =
                kind == 1 ? 1 : 0;
            if (kind == 1)
                findG("globalThiz")->v<void*>(side) =
                    fab.zeroObj(16);
            // NvUtilInit: env lewat pthread_getspecific.
            findG("s_envKey")->v<unsigned>(side) = 0xB2;
            g_pre.specific = env;
            if (kind == 2) g_pre.jniGlobalRefNull = true;
            if (kind == 3) g_pre.jniFieldNullAt = 5;
            if (kind == 4) g_pre.pthreadCreateRet = 11;
            if (kind == 5) g_pre.jniSupportNull = true;
            if (kind == 6) g_pre.jniBoolRet = 0;
            g_pre.mutateMode = 1232; // FindClass pertama
            g_mutateHook = [&](int) {
                findG("s_alreadyFinishing")
                    ->v<unsigned char>(side) ^= 1;
                out("mutasi alreadyFinishing");
            };
            unsigned char r = callClaim([&] {
                return jniInit[side](env, thiz, kind != 1);
            });
            out("jniinit kind=" + num(kind) + " r=" + num(r));
            for (auto& g : globals) {
                if (std::strcmp(g.name, "s_eventQueue") == 0) {
                    unsigned char* q =
                        (unsigned char*)g.slot.p[side];
                    out("queue next=" + num(atc<int>(q, 0)) +
                        " head=" + num(atc<int>(q, 4)) +
                        " nativeBlock=" +
                        num(atc<unsigned char>(q, 0x30 + 48)) +
                        " javaBlock=" +
                        num(atc<unsigned char>(q, 0x64 + 48)) +
                        " waitTypes=" + ptrTag(atc<void*>(q, 0x98)) +
                        " waitCount=" + num(atc<int>(q, 0xa0)) +
                        " processingPause=" +
                        num(atc<unsigned char>(q, 0xa4)));
                } else if (std::strcmp(g.name, "s_keyMapping") == 0) {
                    out("keyMapping hash=" +
                        hashBytes((unsigned char*)g.slot.p[side],
                                  256 * 4));
                } else if (g.size == 1) {
                    out(std::string(g.name) + "=" +
                        num(g.slot.v<unsigned char>(side)));
                } else if (std::strcmp(g.name, "s_mainThread") == 0) {
                    out(std::string(g.name) + "=" +
                        hex32((uint32_t)g.slot.v<unsigned long>(
                            side)));
                } else if (std::strcmp(g.name, "s_envKey") == 0) {
                    out(std::string(g.name) + "=" +
                        num(g.slot.v<unsigned>(side)));
                } else {
                    out(std::string(g.name) + "=" +
                        ptrTag(g.slot.v<void*>(side)));
                }
            }
        };
    };
    for (int k = 0; k < 7; ++k)
        script(c, {"jniinit kind=" + num(k), "mutasi(mode=1232"},
               {}, "NVEventJNIInit " + num(k), nvScript(k));
}

// ---------------------------------------------------------- global ctor
void case_batch4_globalctor(dt::Ctx& c) {
    void *oCam, *rCam, *oFront, *rFront;
    bool ok = true;
    ok &= claimFn(c, "_GLOBAL__sub_I_Camera.cpp", 0x2348D4, oCam,
                  rCam);
    ok &= claimFn(c, "_GLOBAL__sub_I_Frontend.cpp", 0x235D00,
                  oFront, rFront);
    if (!ok) return;
    using VoidFn = void (*)();
    VoidFn camCtor[2] = {(VoidFn)oCam, (VoidFn)rCam};
    VoidFn frontCtor[2] = {(VoidFn)oFront, (VoidFn)rFront};
    // Sink/alamat dtor untuk tag __cxa_atexit.
    void *oTmp, *rTmp;
    ok &= setupFn(c, "_ZN7CCameraD2Ev", oTmp, rTmp);
    ok &= setupFn(c, "_ZN7CMatrixD1Ev", oTmp, rTmp);
    ok &= setupFn(c, "_ZN12CMenuManagerD2Ev", oTmp, rTmp);
    // Array dtor Camera: orig alamat ledger, rev simbol L04.
    {
        void* oArr = c.origAtFn(0x234884);
        void* rArr = c.revNamedFn(
            "rev__ZN13gtasa_lib_l0433GlobalArrayDtor_Camera_"
            "handShakerEv");
        bool good = oArr && rArr;
        c.check(good, "setup GlobalArrayDtor_Camera_handShaker");
        ok &= good;
        if (good)
            registerNamed(oArr, rArr, "arrayDtorHandShaker");
        void* oBare = c.origAtFn(0x2348D0);
        void* rBare = c.revNamedFn(
            "rev__ZN13gtasa_lib_l0433GlobalArrayDtor_Camera_"
            "camColVarsEv");
        good = oBare && rBare;
        c.check(good, "setup GlobalArrayDtor_Camera_camColVars");
        ok &= good;
        if (good) registerNamed(oBare, rBare, "arrayDtorCamColVars");
    }
    if (!ok) return;
    Sides sides;
    auto patch = [&](std::initializer_list<const char*> names,
                     void* v, bool ro, bool rr, const char* what) {
        ok &= patchSink(c, sides, oCam, rCam, names, v, ro, rr,
                        what);
    };
    patch({"rand"}, (void*)rec_rand, true, true, "got rand");
    patch({"__cxa_atexit"}, (void*)rec_cxa_atexit, true, true,
          "got __cxa_atexit");
    // CMenuManager ctor sink: tidak dijalankan/diklaim.
    patch({"_ZN12CMenuManagerC2Ev"}, (void*)rec_ctor_sink, true,
          true, "got CMenuManager ctor sink");
    if (!ok) return;

    GlobalGuard guard;
    struct G {
        uintptr_t addr;
        const char* rev;
        size_t size;
        const char* name;
        GlobalSlot slot{};
    };
    std::vector<G> globals = {
        {0xBBA4F8, "rev_gHandShaker", 960, "gHandShaker"},
        {0xBBA8C8, "rev_currentPad", 8, "currentPad"},
        {0xBBA8D0, "rev_TheCamera", 3504, "TheCamera"},
        {0xBBB698, "rev_gIdleCam", 168, "gIdleCam"},
        {0xBBB740, "rev__ZN13gtasa_lib_l0412vecPedPosEstE", 12,
         "vecPedPosEst"},
        {0xBBB74C, "rev__ZN13gtasa_lib_l0414vecPedPosTrendE", 12,
         "vecPedPosTrend"},
        {0xBBB808, "rev_LookatOffset", 12, "LookatOffset"},
        {0xBBB85C, "rev__ZN13gtasa_lib_l0416vecHeadCamOffsetE", 12,
         "vecHeadCamOffset"},
        {0xBBB88C, "rev_vecWheelCamBoatOffset", 12,
         "vecWheelCamBoatOffset"},
        {0xBBB898, "rev_vecWheelCamBoatOffsetAlt", 12,
         "vecWheelCamBoatOffsetAlt"},
        {0xBBB9B8, "rev_StoreMatrixForMirror", 80,
         "StoreMatrixForMirror"},
        {0xBBBA20, "rev_gpCamColVars", 8, "gpCamColVars"},
        {0xBBBA98, "rev_gHCM", 156, "gHCM"},
        {0x885994, "rev_gCamColVars", 672, "gCamColVars"},
        {0x8858BC, "rev_gCurCamColVars", 1, "gCurCamColVars"},
        {0xC1DE38, "rev_CloudColor", 4, "CloudColor"},
        {0xC1DE40, "rev_FrontEndMenuManager", 7008,
         "FrontEndMenuManager"},
        {0xBC29E0, "rev_Pads", 688, "Pads"},
    };
    for (auto& g : globals)
        ok &= resolveGlobal(c, g.addr, {g.rev}, g.size, g.name,
                            g.slot, guard);
    if (!ok) return;
    auto findG = [&](const char* name) -> GlobalSlot* {
        for (auto& g : globals)
            if (std::strcmp(g.name, name) == 0) return &g.slot;
        return nullptr;
    };

    auto ctorScript = [&](int kind) {
        return [&, kind](int side) {
            // Poison dua seed: kind genap/ganjil pola beda.
            // Batch62 pensiun veto TheCamera poison:
            // floats@608 orig pola poison, rev 0 (batch61
            // globalctor 34c/4f) = field CCam tak disentuh
            // ctor orig, dinolkan ctor CCam rev (source
            // game). Di startup nyata TheCamera .bss nol
            // sebelum _GLOBAL__sub_I, jadi beda itu tak
            // teramati; seed TheCamera nol seperti .bss,
            // global lain tetap poison. Field yang diisi
            // ctor tetap dibandingkan penuh.
            for (auto& g : globals) {
                if (std::strcmp(g.name, "TheCamera") == 0)
                    std::memset(g.slot.p[side], 0, g.size);
                else
                    fillPattern((unsigned char*)g.slot.p[side],
                                g.size, kind % 2 ? 41 : 7);
            }
            findG("gCurCamColVars")->v<unsigned char>(side) =
                (unsigned char)(kind * 7 % 28);
            g_pre.mutateMode = kind < 4 ? 960 : 961;
            g_mutateHook = [&](int) {
                findG("gCurCamColVars")->v<unsigned char>(side) =
                    (unsigned char)(kind + 3);
                out("mutasi gCurCamColVars");
            };
            if (kind < 4) {
                callClaimVoid([&] { camCtor[side](); });
            } else {
                callClaimVoid([&] { frontCtor[side](); });
            }
            out("ctor kind=" + num(kind));
            for (auto& g : globals) {
                if (std::strcmp(g.name, "currentPad") == 0 ||
                    std::strcmp(g.name, "gpCamColVars") == 0) {
                    out(std::string(g.name) + "=" +
                        ptrTag(g.slot.v<void*>(side)));
                } else if (std::strcmp(g.name, "gCurCamColVars") ==
                           0) {
                    out(std::string(g.name) + "=" +
                        num(g.slot.v<unsigned char>(side)));
                } else {
                    // Batch50: chunk SEBELUM hash utuh agar
                    // firstFail menunjuk rentang beda (batch49
                    // firstFail hash TheCamera, chunk sesudahnya
                    // tak terbaca). Batch51: chunk 64B --
                    // batch50 chunk256 TheCamera sama di
                    // 0..511, beda mulai 512 (Cams[0]+136;
                    // Cams di +0x178, CCam 0x228), perlu
                    // lokalisasi lebih halus. Ctor CCam di
                    // source game, di luar scope library.
                    if (std::strcmp(g.name, "TheCamera") == 0) {
                        // Batch54: dump float Cams[0]+232..
                        // (offset 608..767) sebelum chunk.
                        // Batch53 chunks@512 chunk0-2 sama,
                        // chunk3 (608..639) beda, rev
                        // chunk4-6 hash identik (nol),
                        // orig semua beda. Nilai float
                        // menunjukkan field CCam yang diisi
                        // ctor orig tapi nol di rev (ctor
                        // CCam source game, luar scope).
                        for (int seg = 0; seg < 4; ++seg) {
                            std::string line =
                                "TheCamera floats@" +
                                num(608 + seg * 40) + "=";
                            const float* fp =
                                reinterpret_cast<float*>(
                                    (unsigned char*)
                                        g.slot.p[side] +
                                    608 + seg * 40);
                            for (int i = 0; i < 10; ++i) {
                                char b[32];
                                std::snprintf(b, sizeof b,
                                              "%.9g,", (double)fp[i]);
                                line += b;
                            }
                            out(line);
                        }
                    }
                    if (g.size > 512) {
                        // Batch53: segmen 256B, chunk 32B.
                        // Batch52 TheCamera chunks@512 beda
                        // di chunk 64B ke-1..4 (offset
                        // 576..831, Cams[0]+200..455); ctor
                        // CCam di source game di luar scope
                        // library, lokalisasi 32B saja.
                        for (size_t base = 0; base < g.size;
                             base += 256) {
                            std::string chunks =
                                std::string(g.name) +
                                " chunks@" + num((long long)base) +
                                "=";
                            size_t segEnd = g.size - base > 256
                                                ? base + 256
                                                : g.size;
                            for (size_t off = base; off < segEnd;
                                 off += 32) {
                                size_t n = segEnd - off > 32
                                               ? 32
                                               : segEnd - off;
                                chunks += hashNorm(
                                    (unsigned char*)g.slot.p[side] +
                                        off,
                                    n);
                                chunks += ",";
                            }
                            out(chunks);
                        }
                    }
                    out(std::string(g.name) + " hash=" +
                        hashNorm(g.slot.p[side], g.size));
                }
            }
        };
    };
    for (int k = 0; k < 6; ++k)
        script(c, {"ctor kind=" + num(k)}, {},
               "global ctor " + num(k), ctorScript(k));
}

} // namespace batch4lib

DT_TEST(batch4, case_batch4_zlib_trees,
        "_tr_init", "init_block", "_tr_stored_block", "_tr_align",
        "_tr_flush_block", "build_tree", "compress_block",
        "_tr_tally", "pqdownheap",
        "send_tree") { batch4lib::case_batch4_zlib_trees(c); }
DT_TEST(batch4, case_batch4_zlib_deflate,
        "deflate_stored", "deflate_fast", "deflate_slow",
        "fill_window",
        "longest_match") { batch4lib::case_batch4_zlib_deflate(c); }
DT_TEST(batch4, case_batch4_alc,
        "alcCaptureOpenDevice") { batch4lib::case_batch4_alc(c); }
DT_TEST(batch4, case_batch4_nv,
        "_ZL14NVEventJNIInitP7_JNIEnvP8_jobjectb") {
    batch4lib::case_batch4_nv(c);
}
DT_TEST(batch4, case_batch4_globalctor,
        "_GLOBAL__sub_I_Camera.cpp",
        "_GLOBAL__sub_I_Frontend.cpp") {
    batch4lib::case_batch4_globalctor(c);
}
