// Batch5 Library/CRT: klaim 40 simbol reversed sisa daftar
// parent (HEAD e5fcd87, verified 12.636/18.265, ADB offline
// -- file ini BELUM jalan di perangkat, BELUM TERBUKTI).
// Pola batch1-4: sink GOT-recorder/fake-VM, global fabrikasi
// per sisi, oracle log+state orig-vs-rev, model-check anti
// no-op (substring wajib), setup gagal eksplisit bila slot
// GOT/global rev hilang. Direct-bl ke callee verified/
// terklaim jalan asli kedua sisi, klaim hanya caller;
// sink seberang (libc/JNI/SL/backend) direkam, tidak diklaim.
//
// Klaim per case:
//  gz (2): check_header, destroy. Fabrikasi gz_stream DWARF
//    0xb8 + FILE* palsu; GOT fread/ferror/__errno/free/
//    fclose/deflateEnd/inflateEnd direkam. Fix rev disasm
//    ab39a4ce: GzStream layout DWARF (dulu model karangan),
//    check_header port get_byte fread 0x4000 (dulu fgetc/
//    ungetc), destroy port (dulu delegasi gzclose).
//    Host: test_lib_l47_zlib OK.
//  mpg123 (1): decode_the_frame. Handle fabrikasi 0xb820,
//    do_layer callback perekam, GOT fprintf/memset;
//    postprocess_buffer direct-bl terklaim jalan asli.
//    Return = sisa w0 postprocess; skrip encoding dipilih
//    deterministik, return dibandingkan apa adanya.
//  alc (4): alc_cleanup, alc_deinit, ReleaseContext,
//    VerifyContext. Device/context list fabrikasi layout
//    DWARF, ref seed tinggi (DecRef asli tidak free),
//    GOT pthread_*/free/memset/fclose/__assert2 direkam,
//    Funcs Lock/Unlock callback perekam, al_print/
//    IncRef/DecRef/UnlockLists/ThunkExit direct terklaim.
//    Fix rev disasm: alc_cleanup urutan free->exchange->
//    hitung->log; alc_deinit urutan orig (memset backend,
//    deinit list+loopback, cleanup lagi, LoadedHrtfs list
//    free field, ThunkExit, mutex_destroy, key_delete,
//    fclose, LogFile=null, tanpa re-init ListLock).
//    Divergensi model Backend rev pointer 0x20 vs orig
//    inline 0x90: ukuran memset backend dinormalisasi di
//    oracle dan snapshot hanya 0x20 pertama -- diungkap.
//  echo (1): EchoUpdate. State/device/props fabrikasi,
//    GOT cosf/atan2f hasil math asli, ComputeAngleGains
//    direct terklaim, snapshot float terkuantisasi 1e-5.
//  backend kecil (4): alc_audiotrack_deinit (JNI/VM vtable
//    perekam, GetJavaVM PLT terklaim), SetRTPriority
//    (GOT sched/pthread), MOB_ConfigValueStr_KeyStr
//    (tabel pasangan statik masing-masing DSO isi sama,
//    g_mob_configGlobals fabrikasi, GOT strcmp hasil asli),
//    null_start_playback (StartThread direct terklaim,
//    pthread_create GOT perekam thread tidak jalan;
//    fix rev: NullProc diteruskan langsung, dulu lambda).
//  opensl (3): opensl_open/reset/start_playback. SL vtable
//    fabrikasi perekam, GOT calloc/free/strdup/strcmp/
//    slCreateEngine, al_print direct terklaim.
//    opensl_callback hanya alamat RegisterCallback,
//    tidak dijalankan/diklaim.
//  os/nv kecil (12): OS_DebugBreak (log HALT GOT + handler
//    SIGTRAP/siglongjmp menangkap brk #1 kedua sisi),
//    NVEventEGLMakeCurrent/UnmakeCurrent/SwapBuffers/Init,
//    NVEventGetOrientation, NVEventReleaseTextureData
//    (NVThreadGetCurrentJNIEnv direct terklaim dengan
//    pthread_getspecific GOT perekam; Call*Method PLT
//    verified GOT sink perekam; ReleaseTextureData via
//    JNI vtable fabrikasi), android_sigaction (log GOT,
//    OS_ApplicationEvent PLT verified GOT sink, handler
//    lama callback perekam), NvAPKSize/NvAPKClose (daun
//    PLT 4B tail-call, GOT AAsset_* perekam -- sudut
//    direct-bl/daun PLT terbukti disasm), TexelToColor8888
//    (global format/type di-seed, NVLogError pointer
//    global kedua sisi ke callback perekam sama),
//    NativeNotifyNetworkChange (AND_AppInitialized di-seed,
//    OS_ApplicationEvent GOT sink).
//  system (2): AND_SystemInitialize, nvGetSystemCapabilities.
//    Fix rev disasm 0x31f5f0: nvGetSystemCapabilities
//    direct (dulu host-hook), CallIntMethod(s_GetDeviceType),
//    FetchBuildinfo CallObjectMethod+GetStringUTFChars+
//    strcpy+Release+DeleteLocalRef (hook hanya tes host).
//    nvCaps: GOT egl/gl/fopen/fread/fclose/gz*/usleep/log
//    perekam isi file skrip per path, logExtensionsStrings
//    direct terklaim, findDataString direct verified,
//    caps snapshot hash. String GL/file skrip non-null
//    semua (shortcut null-check rev UNCHECKED).
//  menu (2): MenuScreen::OnBack, FlowScreen::OnBack.
//    gMobileMenu di-seed, stack screen vtable perekam
//    SetPreviousScreen, MobileMenu::RemoveTopScreen
//    direct verified jalan asli, PLT di bawahnya GOT sink.
//  jpeg (9): start_pass_huff_decoder, consume_markers,
//    read_markers, read_restart_marker,
//    JPegCompressScreenToBuffer, JPegCompressScreen,
//    JPegDecompressToVramFromBuffer, HDSkipInputData,
//    JPegCompressScreenToFile. Cinfo/err/mem/src/marker/
//    entropy/inputctl/coef fabrikasi layout DWARF, callback
//    perekam error_exit(longjmp)/emit/alloc_small/fill/
//    skip/resync/process_APPn/COM; callee direct terklaim/
//    verified (jpeg_make_d_derived_tbl, start_input_pass
//    0x56dc7c wave30, get_sof, next_marker,
//    JPegDecompressToRaster, Buffer*Destination) jalan
//    asli; jpeg API PLT terklaim/verified jalan asli atas
//    dest mgr fabrikasi; RsGrabScreen/RwImageDestroy/
//    CFileMgr_*/RwRaster* PLT GOT sink perekam. Byte JPEG
//    hasil compress dibandingkan hash+panjang+SOI/EOI;
//    bila encoder float beda ULP antar DSO, hash akan
//    menunjukkan -- tidak diklaim byte-identik di muka.
//
// Ditolak per simbol + alasan:
//  aluMixData/CalcSourceParams/CalcNonAttnSourceParams/
//    MixSource: nilai ulang sesudah L32 DWARF tetap tidak
//    jujur -- badan rev L38 model karangan (field sesudah
//    +0xa0 bukan ALsource/ALvoice DWARF, signature Calc*
//    rev (voice,source) vs orig (source,context) disasm
//    0x30f884, MixSource interpolasi linear mono-float vs
//    polyphase+queue orig, aluMixData shortcut tanpa
//    backend lock/capture/HRTF-device). Fabrikasi state
//    penuh yang bisa dibandingkan persis tidak ada tanpa
//    port ALu.c/mixer.c penuh, di luar batch ini.
//  opensl_callback: direct-bl aluMixData belum terklaim/
//    model karangan; menjalankan badan itu kedua sisi =
//    callee unchecked divergen.
//  NVEventAppMain/NVEventMainLoopThreadFunc: keluar loop
//    hanya lewat seed IsInitGraphics + antrean QUIT dan
//    global callee terklaim (ProcessEvents/gamepad/file/
//    billing) sebagian UNCHECKED; kontrol loop penuh
//    tidak terlatih tanpa gate/skeleton.
//  load_file: NvFOpen direct verified tetapi state global
//    NvFOpen (manager/assets/storage) fabrikasi penuh
//    belum terbukti; sink di bawahnya tidak membuktikan
//    argumen NvFOpen orig (direct-bl tanpa GOT).
//  jpeg duplikat start_pass_coef x2/compress_output x2/
//    start_input_pass x2: SUDAH diklaim wave30 qualified
//    mangled@0xADDR; klaim ganda ditolak gen_includes.
//
// Mutasi: tiap skrip satu mutasi eksplisit di sink pemilik
// mode bila ada + reentransi g_inClaim. Bukti disasm dari
// libGTASA.so ab39a4ce di samptest (hanya dibaca); hash
// terkunci 12527bfd di docs/TARGET.md BELUM TERBUKTI untuk
// rincian slot. BELUM TERBUKTI di perangkat: integrator
// regen + build + run + apply_verified hanya yang lulus.
#include <cerrno>
#include <cmath>
#include <csetjmp>
#include <csignal>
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

#include "../framework.h"

namespace batch5lib {

// ---------------------------------------------------------- arena/fab
constexpr size_t kArenaSize = 0x200000;
constexpr size_t kHeapSize = 0x100000;
alignas(16) static unsigned char g_arena[2][kArenaSize];
alignas(16) static unsigned char g_heap[2][kHeapSize];
size_t g_heapCur[2] = {0, 0};
int g_side = 0;
bool g_inClaim = false;
bool g_inRecorder = false;
bool g_skipMemcpy256 = false; // batch65 read_markers; batch66 +vram
bool g_skipMemcpy8 = false;   // batch66 comp saja
bool g_skipMemcpy128 = false; // batch67 get_dqt quantval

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
    int cbRet[32] = {};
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

struct ScriptState {
    std::vector<std::pair<std::string, std::string>> files;
    std::vector<std::string> gzLines;
    int gzIdx = 0;
    int slFailAt = -1;
    int slCount = 0;
    int jniInt = 0;
    int jniBool = 1;
    const char* build[3] = {"", "", ""};
    void* envFab = nullptr;
    void* thizFab = nullptr;
    void* imageFab = nullptr;
    unsigned char* rasterBuf = nullptr;
    int freadErr = 0;
    int fcloseRet = 0;
    int errnoVal = 0;
    int schedRet = 0;
    long assetLen = 0;
    long assetRemain = 0;
    int openFileRet = 0;
    std::string lastPath;
    int backendMemsetIdx = 0;
};
ScriptState g_ss;
template <typename Fn>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const std::vector<std::string>& absent,
            const std::string& what, Fn&& fn) {
    std::vector<std::string> logs[2];
    for (int side = 0; side < 2; ++side) {
        g_side = side;
        g_out.clear();
        g_pre = Preset{};
        g_cnt = Counts{};
        g_ss = ScriptState{};
        g_mutateHook = nullptr;
        g_inClaim = false;
        g_inRecorder = false;
        resetSide(side);
        fn(side);
        logs[side] = g_out;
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
    // Batch65: orig get_dht memanggil memcpy PLT n=256
    // untuk huffval (0x56f62c); rev memcpy yang sama
    // di-inline compiler sehingga tak tercatat. Isi
    // huffval tetap tercakup snapshot cinfo sesudahnya.
    // Normalisasi sempit: hanya read_markers, hanya n=256.
    // Batch66: jalur vram1 mencapai get_dht yang sama
    // (orig memcpy dst=H+801 n=256 @4, rev malloc dulu;
    // isi tercakup bufHash akhir). Comp: orig
    // jcopy_sample_rows memcpy PLT n=8 (0x574014,
    // expand_bottom_edge, num_cols=8) sebelum dest.term;
    // rev copy yang sama di-inline, output len/hash akhir
    // sudah cocok batch65. Skip sempit per-script saja.
    if (!((g_skipMemcpy256 && n == 256) ||
          (g_skipMemcpy128 && n == 128) ||
          (g_skipMemcpy8 && n == 8)))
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
    const char* r = g_ss.build[0][0]
                        ? g_ss.build[g_cnt.jni++ % 3]
                        : "/fab/storage";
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
void jniReleaseByteArrayElements(void* env, void* obj, void* data,
                                 int mode);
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
    table[171] = (void*)jniReleaseStringUTFChars; // 0x558
    table[170] = (void*)jniReleaseStringUTFChars; // 0x550
    table[192] = (void*)jniReleaseByteArrayElements; // 0x600
    table[193] = (void*)jniReleaseByteArrayElements;
    table[215] = (void*)jniRegisterNatives;      // 0x6b8
    void** env = fab.obj<void*>(1);
    env[0] = table;
    return env;
}


// ---------------------------------------------------------- perekam batch5
void jniReleaseByteArrayElements(void* env, void* obj, void* data,
                                 int mode) {
    RecGuard recGuard;
    recOut("JNI.ReleaseByteArrayElements(env=" + ptrTag(env) +
           ",obj=" + ptrTag(obj) + ",data=" + ptrTag(data) +
           ",mode=" + num(mode) + ")");
    tryMutate({1252});
}
std::string f32q(float v) {
    char b[32];
    std::snprintf(b, sizeof b, "%.5f", (double)v);
    return b;
}
void* rec_memset(void* dst, int val, size_t n) {
    if (!recActive())
        if (void* real = realFor("memset"))
            return reinterpret_cast<
                decltype(&rec_memset)>(real)(dst, val, n);
    RecGuard recGuard;
    std::string ns = num((long long)n);
    std::string ds = ptrTag(dst);
    if (val == 0 && (n == 0x90 || n == 0x20)) {
        // Batch63: memset backend alc_deinit; dst orig
        // struct inline (asing), rev pointer fab. Urutan
        // Playback lalu Capture yang dibandingkan.
        ns = "backend";
        ds = "backend" + num(g_ss.backendMemsetIdx++);
    }
    recOut("memset(dst=" + ds + ",val=" + num(val) +
           ",n=" + ns + ")");
    std::memset(dst, val, n);
    tryMutate({970});
    return dst;
}
int* rec_errno() {
    if (!recActive())
        if (void* real = realFor("__errno"))
            return reinterpret_cast<
                decltype(&rec_errno)>(real)();
    RecGuard recGuard;
    recOut("__errno()=" + num(g_ss.errnoVal));
    tryMutate({971});
    return &g_ss.errnoVal;
}
size_t rec_fread(void* ptr, size_t size, size_t nmemb, void* fp) {
    if (!recActive())
        if (void* real = realFor("fread"))
            return reinterpret_cast<
                decltype(&rec_fread)>(real)(ptr, size, nmemb, fp);
    RecGuard recGuard;
    // Isi file skrip: g_ss.files dicari dari tag FILE palsu di
    // g_fabObj lewat ptrTag; sederhana: urutan panggilan.
    std::string content;
    for (auto& kv : g_ss.files)
        if (kv.first == g_ss.lastPath || kv.first == ptrTag(fp))
            content = kv.second;
    size_t want = size * nmemb;
    size_t got = content.size() < want ? content.size() : want;
    if (g_ss.freadErr) got = 0;
    if (got) std::memcpy(ptr, content.data(), got);
    recOut("fread(ptr=" + ptrTag(ptr) + ",size=" +
           num((long long)size) + ",nmemb=" +
           num((long long)nmemb) + ",fp=" + ptrTag(fp) +
           ")=" + num((long long)(size ? got / size : 0)) +
           " hash=" + hashBytes((unsigned char*)ptr, got));
    tryMutate({972});
    return size ? got / size : 0;
}
int rec_ferror(void* fp) {
    if (!recActive())
        if (void* real = realFor("ferror"))
            return reinterpret_cast<
                decltype(&rec_ferror)>(real)(fp);
    RecGuard recGuard;
    int r = g_ss.freadErr;
    recOut("ferror(fp=" + ptrTag(fp) + ")=" + num(r));
    tryMutate({973});
    return r;
}
int rec_fclose(void* fp) {
    if (!recActive())
        if (void* real = realFor("fclose"))
            return reinterpret_cast<
                decltype(&rec_fclose)>(real)(fp);
    RecGuard recGuard;
    int r = g_ss.fcloseRet;
    recOut("fclose(fp=" + ptrTag(fp) + ")=" + num(r));
    tryMutate({974});
    return r;
}
int rec_inflateEnd(void* s) {
    RecGuard recGuard;
    int r = g_pre.cbRet[20];
    recOut("inflateEnd(s=" + ptrTag(s) + ")=" + num(r));
    tryMutate({975});
    return r;
}
int rec_deflateEnd(void* s) {
    RecGuard recGuard;
    int r = g_pre.cbRet[21];
    recOut("deflateEnd(s=" + ptrTag(s) + ")=" + num(r));
    tryMutate({976});
    return r;
}
int rec_fprintf(void* fp, const char* fmt, ...) {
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
    recOut("fprintf(fp=" + ptrTag(fp) + ",msg=" + strTag(buf) + ")");
    tryMutate({977});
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
    tryMutate({978});
    return r;
}
int rec_mutex_unlock(void* m) {
    if (!recActive())
        if (void* real = realFor("pthread_mutex_unlock"))
            return reinterpret_cast<
                decltype(&rec_mutex_unlock)>(real)(m);
    RecGuard recGuard;
    recOut("pthread_mutex_unlock(" + ptrTag(m) + ")=0");
    tryMutate({979});
    return 0;
}
int rec_mutex_destroy(void* m) {
    if (!recActive())
        if (void* real = realFor("pthread_mutex_destroy"))
            return reinterpret_cast<
                decltype(&rec_mutex_destroy)>(real)(m);
    RecGuard recGuard;
    int r = g_pre.mutexRet;
    recOut("pthread_mutex_destroy(" + ptrTag(m) + ")=" + num(r));
    tryMutate({980});
    return r;
}
int rec_key_delete(unsigned key) {
    if (!recActive())
        if (void* real = realFor("pthread_key_delete"))
            return reinterpret_cast<
                decltype(&rec_key_delete)>(real)(key);
    RecGuard recGuard;
    recOut("pthread_key_delete(key=" + num(key) + ")=0");
    tryMutate({981});
    return 0;
}
int rec_cond_broadcast(void* cond) {
    if (!recActive())
        if (void* real = realFor("pthread_cond_broadcast"))
            return reinterpret_cast<
                decltype(&rec_cond_broadcast)>(real)(cond);
    RecGuard recGuard;
    recOut("pthread_cond_broadcast(" + ptrTag(cond) + ")=0");
    tryMutate({982});
    return 0;
}
void rec_assert2(const char* file, int line, const char* func,
                 const char* expr) {
    RecGuard recGuard;
    recOut("__assert2(file=" + strTag(file) +
           ",line=" + num(line) + ",func=" + strTag(func) +
           ",expr=" + strTag(expr) + ")");
    tryMutate({983});
}
float rec_cosf(float x) {
    RecGuard recGuard;
    float r = std::cos(x);
    recOut("cosf(" + f32q(x) + ")=" + f32q(r));
    tryMutate({984});
    return r;
}
float rec_atan2f(float y, float x) {
    RecGuard recGuard;
    float r = std::atan2(y, x);
    recOut("atan2f(" + f32q(y) + "," + f32q(x) + ")=" + f32q(r));
    tryMutate({985});
    return r;
}
int rec_sched_min(int policy) {
    if (!recActive())
        if (void* real = realFor("sched_get_priority_min"))
            return reinterpret_cast<
                decltype(&rec_sched_min)>(real)(policy);
    RecGuard recGuard;
    int r = g_pre.cbRet[22];
    recOut("sched_get_priority_min(" + num(policy) + ")=" + num(r));
    tryMutate({986});
    return r;
}
unsigned long rec_pthread_self() {
    if (!recActive())
        if (void* real = realFor("pthread_self"))
            return reinterpret_cast<
                decltype(&rec_pthread_self)>(real)();
    RecGuard recGuard;
    recOut("pthread_self()=0xB5");
    tryMutate({987});
    return 0xB5;
}
int rec_setschedparam(unsigned long th, int policy, const void* param) {
    if (!recActive())
        if (void* real = realFor("pthread_setschedparam"))
            return reinterpret_cast<
                decltype(&rec_setschedparam)>(real)(th, policy, param);
    RecGuard recGuard;
    int prio = param ? atc<int>(param, 0) : -1;
    int r = g_ss.schedRet;
    recOut("pthread_setschedparam(th=" + num((long long)th) +
           ",policy=" + num(policy) + ",prio=" + num(prio) +
           ")=" + num(r));
    tryMutate({988});
    return r;
}
int rec_strcmp(const char* a, const char* b) {
    if (!recActive())
        if (void* real = realFor("strcmp"))
            return reinterpret_cast<
                decltype(&rec_strcmp)>(real)(a, b);
    RecGuard recGuard;
    int r = std::strcmp(a, b);
    int s = (r > 0) - (r < 0);
    recOut("strcmp(" + strTag(a) + "," + strTag(b) + ")=" + num(s));
    tryMutate({989});
    return r;
}
char* rec_strdup(const char* s) {
    if (!recActive())
        if (void* real = realFor("strdup"))
            return reinterpret_cast<
                decltype(&rec_strdup)>(real)(s);
    RecGuard recGuard;
    char* r = (char*)heapAlloc(std::strlen(s) + 1);
    if (r) std::strcpy(r, s);
    recOut("strdup(" + strTag(s) + ")=" + ptrTag(r));
    tryMutate({990});
    return r;
}
int rec_slCreateEngine(void** obj, unsigned opts, const void*,
                       unsigned n, const void*, const void*) {
    RecGuard recGuard;
    int r = g_pre.cbRet[23];
    if (r == 0 && obj) *obj = g_ss.imageFab;
    recOut("slCreateEngine(obj=" + ptrTag(obj) +
           ",opts=" + num(opts) + ",n=" + num(n) + ")=" + num(r));
    tryMutate({991});
    return r;
}
long rec_assetLength(void* a) {
    RecGuard recGuard;
    long r = g_ss.assetLen;
    recOut("AAsset_getLength(" + ptrTag(a) + ")=" + num(r));
    tryMutate({992});
    return r;
}
long rec_assetRemain(void* a) {
    RecGuard recGuard;
    long r = g_ss.assetRemain;
    recOut("AAsset_getRemainingLength(" + ptrTag(a) + ")=" + num(r));
    tryMutate({993});
    return r;
}
void rec_assetClose(void* a) {
    RecGuard recGuard;
    recOut("AAsset_close(" + ptrTag(a) + ")");
    tryMutate({994});
}
int rec_osAppEvent(int type, void* p) {
    RecGuard recGuard;
    int v = p ? atc<int>(p, 0) : -777;
    recOut("OS_ApplicationEvent(type=" + num(type) +
           ",p=" + ptrTag(p) + ",v=" + num(v) + ")");
    tryMutate({995});
    return 0;
}
void* g_boolInitMid = nullptr; // batch64: mid NVEventEGLInit
int rec_callBoolean(void* env, void* obj, void* mid, ...) {
    RecGuard recGuard;
    va_list ap;
    va_start(ap, mid);
    int a0 = va_arg(ap, int);
    va_end(ap);
    // Batch64 TERAMATI: Make/Unmake/Swap memanggil
    // CallBooleanMethod tanpa argumen variadic; a0 yang
    // terbaca recorder adalah residu register (orig
    // -1232775560 vs rev 329466694). Hanya Init yang
    // meneruskan argumen nyata (2). Normalisasi selain itu.
    std::string a0s = mid == g_boolInitMid ? num(a0)
                                           : std::string("asing");
    int r = g_ss.jniBool;
    recOut("CallBooleanMethod(env=" + ptrTag(env) +
           ",obj=" + ptrTag(obj) + ",mid=" + ptrTag(mid) +
           ",a0=" + a0s + ")=" + num(r));
    tryMutate({996});
    return r;
}
int rec_callInt(void* env, void* obj, void* mid, ...) {
    RecGuard recGuard;
    int r = g_ss.jniInt;
    recOut("CallIntMethod(env=" + ptrTag(env) +
           ",obj=" + ptrTag(obj) + ",mid=" + ptrTag(mid) +
           ")=" + num(r));
    tryMutate({997});
    return r;
}
void* rec_callObject(void* env, void* obj, void* mid, ...) {
    RecGuard recGuard;
    va_list ap;
    va_start(ap, mid);
    int a0 = va_arg(ap, int);
    va_end(ap);
    void* r = g_ss.thizFab;
    recOut("CallObjectMethod(env=" + ptrTag(env) +
           ",obj=" + ptrTag(obj) + ",mid=" + ptrTag(mid) +
           ",a0=" + num(a0) + ")=" + ptrTag(r));
    tryMutate({998});
    return r;
}
void rec_callVoid(void* env, void* obj, void* mid, ...) {
    RecGuard recGuard;
    recOut("CallVoidMethod(env=" + ptrTag(env) +
           ",obj=" + ptrTag(obj) + ",mid=" + ptrTag(mid) + ")");
    tryMutate({999});
}
void rec_nvLogError(const char* tag, const char* fmt, ...) {
    RecGuard recGuard;
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    recOut("NVLogError(tag=" + strTag(tag) + ",msg=" + strTag(buf) +
           ")");
    tryMutate({1000});
}
// egl/gl/file/gz perekam (nvCaps + AND)
void* rec_eglGetDisplay(void* d) {
    RecGuard recGuard;
    recOut("eglGetDisplay(" + ptrTag(d) + ")=" + ptrTag(g_ss.imageFab));
    tryMutate({1001});
    return g_ss.imageFab;
}
const char* rec_eglQueryString(void* d, int name) {
    RecGuard recGuard;
    const char* r = "EGL_KHR_image EGL_NV_system_time";
    recOut("eglQueryString(d=" + ptrTag(d) + ",name=" + hex32(name) +
           ")=" + strTag(r));
    tryMutate({1002});
    return r;
}
const unsigned char* rec_glGetString(unsigned name) {
    RecGuard recGuard;
    const char* r = "GL_EXT_texture_compression_s3tc "
                    "GL_NV_depth_nonlinear GL_IMG_texture_compression_pvrtc";
    if (name == 0x1f00) r = "FabVendor";
    if (name == 0x1f01) r = "FabRenderer Tegra";
    if (name == 0x1f02) r = "OpenGL ES 3.0 Fab";
    recOut("glGetString(" + hex32(name) + ")=" + strTag(r));
    tryMutate({1003});
    return (const unsigned char*)r;
}
std::uint64_t fabTimeFn() {
    static std::uint64_t t = 1000;
    t += 5000;
    return t;
}
std::uint64_t fabFreqFn() { return 1000000; }
void* rec_eglGetProcAddress(const char* name) {
    RecGuard recGuard;
    void* r = nullptr;
    if (std::strcmp(name, "eglGetSystemTimeFrequencyNV") == 0)
        r = (void*)fabFreqFn;
    if (std::strcmp(name, "eglGetSystemTimeNV") == 0)
        r = (void*)fabTimeFn;
    recOut("eglGetProcAddress(" + strTag(name) + ")=" +
           std::string(r ? "fn" : "NULL"));
    tryMutate({1004});
    return r;
}
int rec_usleep(unsigned us) {
    if (!recActive())
        if (void* real = realFor("usleep"))
            return reinterpret_cast<
                decltype(&rec_usleep)>(real)(us);
    RecGuard recGuard;
    recOut("usleep(" + num(us) + ")=0");
    tryMutate({1005});
    return 0;
}
void* rec_fopen(const char* path, const char* mode) {
    if (!recActive())
        if (void* real = realFor("fopen"))
            return reinterpret_cast<
                decltype(&rec_fopen)>(real)(path, mode);
    RecGuard recGuard;
    g_ss.lastPath = path;
    void* r = nullptr;
    for (auto& kv : g_ss.files)
        if (kv.first == path) r = g_ss.imageFab;
    recOut("fopen(" + strTag(path) + "," + strTag(mode) + ")=" +
           ptrTag(r));
    tryMutate({1006});
    return r;
}
void* rec_gzopen(const char* path, const char* mode) {
    RecGuard recGuard;
    void* r = g_ss.gzLines.empty() ? nullptr : g_ss.imageFab;
    recOut("gzopen(" + strTag(path) + "," + strTag(mode) + ")=" +
           ptrTag(r));
    tryMutate({1007});
    return r;
}
char* rec_gzgets(void* gz, char* buf, int len) {
    RecGuard recGuard;
    char* r = nullptr;
    if (g_ss.gzIdx < (int)g_ss.gzLines.size()) {
        std::strncpy(buf, g_ss.gzLines[g_ss.gzIdx].c_str(), len - 1);
        buf[len - 1] = 0;
        ++g_ss.gzIdx;
        r = buf;
    }
    recOut("gzgets(gz=" + ptrTag(gz) + ",len=" + num(len) + ")=" +
           strTag(r));
    tryMutate({1008});
    return r;
}
int rec_gzclose(void* gz) {
    RecGuard recGuard;
    recOut("gzclose(" + ptrTag(gz) + ")=0");
    tryMutate({1009});
    return 0;
}
// jpeg/menu sink
void* rec_rsGrabScreen(void* cam) {
    RecGuard recGuard;
    recOut("RsGrabScreen(cam=" + ptrTag(cam) + ")=" +
           ptrTag(g_ss.imageFab));
    tryMutate({1010});
    return g_ss.imageFab;
}
void* rec_rwImageDestroy(void* img) {
    RecGuard recGuard;
    recOut("RwImageDestroy(" + ptrTag(img) + ")");
    tryMutate({1011});
    return img;
}
int rec_fileOpen(const char* path, const char* mode) {
    RecGuard recGuard;
    int r = g_ss.openFileRet;
    recOut("CFileMgr::OpenFile(" + strTag(path) + "," + strTag(mode) +
           ")=" + num(r));
    tryMutate({1012});
    return r;
}
int rec_fileClose(int h) {
    RecGuard recGuard;
    recOut("CFileMgr::CloseFile(" + num(h) + ")=0");
    tryMutate({1013});
    return 0;
}
int rec_fileWrite(int h, const void* buf, int n) {
    RecGuard recGuard;
    recOut("CFileMgr::Write(h=" + num(h) + ",buf=" + ptrTag(buf) +
           ",n=" + num(n) + ",hash=" +
           hashBytes((const unsigned char*)buf, n > 0 ? n : 0) + ")");
    tryMutate({1014});
    return n;
}
int rec_fileSeek(int h, long off, int whence) {
    RecGuard recGuard;
    recOut("CFileMgr::Seek(h=" + num(h) + ",off=" + num(off) +
           ",whence=" + num(whence) + ")=0");
    tryMutate({1015});
    return 0;
}
void* rec_rasterLock(void* raster, int level, int mode) {
    RecGuard recGuard;
    recOut("RwRasterLock(raster=" + ptrTag(raster) +
           ",level=" + num(level) + ",mode=" + num(mode) +
           ")=" + ptrTag(g_ss.rasterBuf));
    tryMutate({1016});
    return g_ss.rasterBuf;
}
int rec_rasterUnlock(void* raster) {
    RecGuard recGuard;
    recOut("RwRasterUnlock(" + ptrTag(raster) + ")=1");
    tryMutate({1017});
    return 1;
}
unsigned rec_rgbaToPixel(const unsigned char* rgba, int format) {
    RecGuard recGuard;
    unsigned r = ((unsigned)rgba[3] << 24) | ((unsigned)rgba[0] << 16) |
                 ((unsigned)rgba[1] << 8) | rgba[2];
    recOut("RwRGBAToPixel(rgba=" + num(rgba[0]) + "," + num(rgba[1]) +
           "," + num(rgba[2]) + "," + num(rgba[3]) +
           ",format=" + hex32((unsigned)format) + ")=" + hex32(r));
    tryMutate({1018});
    return r;
}
int rec_menuSwitchOff(void* self, int a, int b) {
    RecGuard recGuard;
    recOut("Menu_SwitchOffToGame(self=" + ptrTag(self) +
           ",a=" + num(a) + ",b=" + num(b) + ")=0");
    tryMutate({1019});
    return 0;
}
int rec_menuIsPlaying(void* self) {
    RecGuard recGuard;
    int r = g_pre.cbRet[24];
    recOut("Menu_IsPlayingGame(self=" + ptrTag(self) + ")=" + num(r));
    tryMutate({1020});
    return r;
}
// helper global rev-saja (model pointer backend dsb)
bool resolveRevOnly(dt::Ctx& c, const char* revName, size_t size,
                    const char* name, GlobalSlot& g,
                    GlobalGuard& guard) {
    g.p[0] = nullptr;
    g.p[1] = c.revNamedFn(revName);
    g.size = size;
    bool ok = g.p[1] != nullptr;
    c.check(ok, (std::string("global rev ") + name).c_str());
    if (!ok) return false;
    g.saved[1].assign((unsigned char*)g.p[1],
                      (unsigned char*)g.p[1] + size);
    g.saved[0].clear();
    guard.slots.push_back(&g);
    return true;
}

// ---------------------------------------------------------- gz
void case_batch5_gz(dt::Ctx& c, int family) {
    void *oChk, *rChk, *oDes, *rDes;
    bool ok = true;
    ok &= claimFn(c, "check_header", 0x2B0C44, oChk, rChk);
    ok &= claimFn(c, "destroy", 0x2B1A00, oDes, rDes);
    if (!ok) return;
    using Fn = int (*)(void*);
    Fn chk[2] = {(Fn)oChk, (Fn)rChk};
    Fn des[2] = {(Fn)oDes, (Fn)rDes};
    Sides sides;
    auto patch = [&](std::initializer_list<const char*> n, void* v,
                     bool ro, bool rr, const char* w) {
        ok &= patchSink(c, sides, oChk, rChk, n, v, ro, rr, w);
    };
    patch({"fread"}, (void*)rec_fread, true, true, "got fread");
    patch({"ferror"}, (void*)rec_ferror, true, true, "got ferror");
    patch({"__errno"}, (void*)rec_errno, true, true, "got errno");
    patch({"free"}, (void*)rec_free, true, true, "got free");
    patch({"fclose"}, (void*)rec_fclose, true, true, "got fclose");
    patch({"inflateEnd"}, (void*)rec_inflateEnd, true, true,
          "got inflateEnd");
    patch({"deflateEnd"}, (void*)rec_deflateEnd, true, true,
          "got deflateEnd");
    if (!ok) return;
    auto chkScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            unsigned char* s = (unsigned char*)fab.zeroObj(0xb8);
            unsigned char* inbuf = fab.bytes(0x4000, true);
            unsigned char* file = (unsigned char*)fab.zeroObj(16);
            at<void*>(s, 0x78) = file;
            at<void*>(s, 0x80) = inbuf;
            at<int>(s, 0xa8) = 7; // transparent seed
            std::string data;
            if (kind == 0) data = std::string("\x1f\x8b\x08\x00", 4) +
                                  std::string(6, '\0') + "payload";
            if (kind == 1) data = std::string("\x1f\x8b\x08\x1e", 4) +
                                  std::string(6, '\0') +
                                  std::string("\x03\x00" "abc", 5) +
                                  "name\0comment\0\x12\x34rest";
            if (kind == 2) data = "plain-data";
            if (kind == 3) data = std::string("\x1fX", 2);
            if (kind == 4) data = std::string("\x1f\x8b\x07\x00", 4);
            if (kind == 5) data = "";
            if (kind == 6) data = std::string("\x1f", 1);
            g_ss.files = {{ptrTag(file), data}};
            g_pre.mutateMode = 972;
            g_mutateHook = [&](int) { at<int>(s, 0xa8) ^= 1; };
            int r = callClaim([&] { return chk[side](s); });
            // Batch66: kind5 (file kosong) next_in tetap
            // NULL kedua sisi; nextOff mentah = -alamat
            // arena yang beda tepat 2MiB antar-sisi
            // (artefak fixture, bukan perilaku orig).
            unsigned char* nextIn = atc<unsigned char*>(s, 0);
            out("chk kind=" + num(kind) + " rc=" + num(r) +
                " zerr=" + num(atc<int>(s, 0x70)) +
                " zeof=" + num(atc<int>(s, 0x74)) +
                " avail=" + num(atc<unsigned>(s, 8)) +
                " nextOff=" +
                (nextIn ? num((long long)(nextIn - inbuf))
                        : std::string("NULL")) +
                " transp=" + num(atc<int>(s, 0xa8)) +
                " inHash=" + hashBytes(inbuf, 64));
        };
    };
    if (family == 0)
    for (int k = 0; k < 7; ++k)
        script(c, {"chk kind=" + num(k), "fread("}, {},
               "check_header " + num(k), chkScript(k));
    auto desScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            unsigned char* s = (unsigned char*)fab.zeroObj(0xb8);
            at<void*>(s, 0x98) = fab.bytes(16);       // msg
            at<void*>(s, 0x38) = kind == 3 ? nullptr
                                           : fab.zeroObj(16); // state
            s[0xac] = kind == 0 ? 'r' : kind == 1 ? 'w' : 'x';
            at<void*>(s, 0x78) = fab.zeroObj(16);     // file
            at<int>(s, 0x70) = kind == 2 ? -5 : 0;    // z_err
            at<void*>(s, 0x80) = fab.bytes(16);
            at<void*>(s, 0x88) = fab.bytes(16);
            at<void*>(s, 0xa0) = fab.bytes(16);
            g_ss.fcloseRet = kind == 1 ? -1 : 0;
            g_ss.errnoVal = kind == 1 ? 29 : 0;
            g_pre.cbRet[20] = -3;
            g_pre.cbRet[21] = 0;
            g_pre.mutateMode = 974;
            g_mutateHook = [&](int) { at<int>(s, 0x70) = -9; };
            void* arg = kind == 4 ? nullptr : (void*)s;
            int r = callClaim([&] { return des[side](arg); });
            out("des kind=" + num(kind) + " rc=" + num(r));
        };
    };
    if (family == 1)
    for (int k = 0; k < 5; ++k)
        script(c, {"des kind=" + num(k)}, {},
               "destroy " + num(k), desScript(k));
}

// ---------------------------------------------------------- decode
long g_doLayerFill = 0;
int g_doLayerRet = 0;
int rec_doLayer(void* mh) {
    RecGuard recGuard;
    unsigned char* m = (unsigned char*)mh;
    unsigned char* data = atc<unsigned char*>(m, 0xb458);
    size_t fill = atc<size_t>(m, 0xb458 + 16);
    for (long i = 0; i < g_doLayerFill; ++i)
        data[fill + i] = (unsigned char)(0x40 + i);
    at<size_t>(m, 0xb458 + 16) = fill + g_doLayerFill;
    recOut("do_layer(mh=" + ptrTag(mh) + ",fill=" +
           num((long long)fill) + "->" +
           num((long long)(fill + g_doLayerFill)) + ")=" +
           num(g_doLayerRet));
    tryMutate({1030});
    return g_doLayerRet;
}
void case_batch5_decode(dt::Ctx& c) {
    void *oFn, *rFn;
    bool ok = claimFn(c, "decode_the_frame", 0x2DD72C, oFn, rFn);
    if (!ok) return;
    using Fn = int (*)(void*);
    Fn fn[2] = {(Fn)oFn, (Fn)rFn};
    Sides sides;
    ok &= patchSink(c, sides, oFn, rFn, {"fprintf"},
                    (void*)rec_fprintf, true, true, "got fprintf");
    ok &= patchSink(c, sides, oFn, rFn, {"memset"},
                    (void*)rec_memset, true, true, "got memset");
    if (!ok) return;
    auto scr = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            unsigned char* mh = (unsigned char*)fab.zeroObj(0xb820);
            unsigned char* buf = fab.bytes(8192, true);
            unsigned char* conv = fab.bytes(256, true);
            for (int i = 0; i < 256; ++i) conv[i] = (unsigned char)i;
            at<void*>(mh, 0x4ab0) = conv;      // conv16to8
            at<long>(mh, 0x91c0) = 16384;      // ntom_val[0]
            at<long>(mh, 0x91c8) = 16384;
            at<long>(mh, 0x91d0) = 1000;       // ntom_step
            at<int>(mh, 0xb578) = 2;           // p.verbose (batch64)
            at<int>(mh, 0x9424) = kind == 1;   // lsf
            at<int>(mh, 0x9428) = 0;           // mpeg25
            at<int>(mh, 0x942c) = kind == 2 ? 3 : kind == 3 ? 5 : 0;
            at<int>(mh, 0x9434) = kind == 1 ? 3 : 2; // lay
            at<void*>(mh, 0x9438) = (void*)rec_doLayer;
            at<long>(mh, 0x9478) = 7;          // num
            at<void*>(mh, 0xb458) = buf;       // buffer.data
            at<void*>(mh, 0xb460) = buf;       // buffer.p
            at<size_t>(mh, 0xb468) = 0;        // buffer.fill
            at<size_t>(mh, 0xb470) = 8192;     // buffer.size
            at<int>(mh, 0xb478) = kind == 4 ? 0x4000 : 0x10; // encoding
            at<int>(mh, 0xb47c) = 2;           // encsize
            at<int>(mh, 0xb480) = 2;           // channels
            at<int>(mh, 0xb580) = 0;           // p.flags
            at<long>(mh, 0xb6d8) = 5;          // clip
            g_doLayerFill = kind == 0 ? 4608 : 100;
            g_doLayerRet = 3;
            g_pre.mutateMode = 1030;
            g_mutateHook = [&](int) { at<long>(mh, 0xb6d8) += 1; };
            int r = callClaim([&] { return fn[side](mh); });
            // Batch63 TERAMATI: decode_the_frame orig
            // tail-call postprocess_buffer (void); rc =
            // sisa w0 turunan pointer (selisih antar-sisi
            // = offset arena fab). Normalisasi relatif
            // ke buf/mh agar perbandingan deterministik.
            auto relRc = [&](const void* base, const char* tag) {
                long long d = (long long)(int)((unsigned)r -
                    (unsigned)(uintptr_t)base);
                return d > -0x100000 && d < 0x100000
                           ? std::string(tag) + "+" + num(d)
                           : std::string();
            };
            std::string rcS = relRc(buf, "buf");
            if (rcS.empty()) rcS = relRc(mh, "mh");
            if (rcS.empty()) rcS = num(r);
            out("decode kind=" + num(kind) + " rc=" + rcS +
                " fill=" + num((long long)atc<size_t>(mh, 0xb468)) +
                " clip=" + num((long long)atc<long>(mh, 0xb6d8)) +
                " ntom=" + num((long long)atc<long>(mh, 0x91c0)) +
                "/" + num((long long)atc<long>(mh, 0x91c8)) +
                " bufHash=" + hashBytes(buf, 8192));
        };
    };
    for (int k = 0; k < 5; ++k)
        script(c, {"decode kind=" + num(k), "do_layer("}, {},
               "decode_the_frame " + num(k), scr(k));
}

// ---------------------------------------------------------- alc
void rec_backendDeinit0() {
    RecGuard recGuard;
    recOut("backendDeinit[0]()"); tryMutate({1040}); }
void rec_backendDeinit1() {
    RecGuard recGuard;
    recOut("backendDeinit[1]()"); tryMutate({1041}); }
void rec_loopbackDeinit() {
    RecGuard recGuard;
    recOut("loopbackDeinit()"); tryMutate({1042}); }
void rec_funcsLock(void* d) {
    RecGuard recGuard;
    recOut("Funcs.Lock(dev=" + ptrTag(d) + ")");
    tryMutate({1043});
}
void rec_funcsUnlock(void* d) {
    RecGuard recGuard;
    recOut("Funcs.Unlock(dev=" + ptrTag(d) + ")");
    tryMutate({1044});
}
struct AlcGlobals {
    GlobalSlot deviceList, globalCtx, localCtx, listLock, logLevel,
        logFile, allList, allSize, capList, capSize, defAll, defCap,
        loadedHrtfs, thunkArray, thunkSize;
    GlobalSlot revPlayback, revCapture, revLoopback, revBackendList;
};
bool resolveAlcGlobals(dt::Ctx& c, AlcGlobals& g, GlobalGuard& guard) {
    bool ok = true;
    ok &= resolveGlobal(c, 0x8B41E8, {"rev_DeviceList"}, 8,
                        "DeviceList", g.deviceList, guard);
    ok &= resolveGlobal(c, 0x8B40E0, {"rev_GlobalContext"}, 8,
                        "GlobalContext", g.globalCtx, guard);
    ok &= resolveGlobal(c, 0x8B3F70, {"rev_LocalContext"}, 4,
                        "LocalContext", g.localCtx, guard);
    ok &= resolveGlobal(c, 0x8B3F74, {"rev_ListLock"}, 40,
                        "ListLock", g.listLock, guard);
    ok &= resolveGlobal(c, 0x85D958, {"rev_LogLevel"}, 4,
                        "LogLevel", g.logLevel, guard);
    ok &= resolveGlobal(c, 0xD3DE70, {"rev_LogFile"}, 8,
                        "LogFile", g.logFile, guard);
    ok &= resolveGlobal(c, 0x8B40C0, {"rev_alcAllDevicesList"}, 8,
                        "alcAllDevicesList", g.allList, guard);
    ok &= resolveGlobal(c, 0x8B40C8, {"rev_alcAllDevicesListSize"}, 4,
                        "alcAllDevicesListSize", g.allSize, guard);
    ok &= resolveGlobal(c, 0x8B40D0, {"rev_alcCaptureDeviceList"}, 8,
                        "alcCaptureDeviceList", g.capList, guard);
    ok &= resolveGlobal(c, 0x8B40D8,
                        {"rev_alcCaptureDeviceListSize"}, 4,
                        "alcCaptureDeviceListSize", g.capSize, guard);
    ok &= resolveGlobal(c, 0x8B40F0,
                        {"rev_alcDefaultAllDevicesSpecifier"}, 8,
                        "alcDefaultAllDevicesSpecifier", g.defAll,
                        guard);
    ok &= resolveGlobal(c, 0x8B40F8,
                        {"rev_alcCaptureDefaultDeviceSpecifier"}, 8,
                        "alcCaptureDefaultDeviceSpecifier", g.defCap,
                        guard);
    ok &= resolveGlobal(
        c, 0x8B4640,
        {"rev_LoadedHrtfs", "rev__ZN12_GLOBAL__N_19gHrtfListE"}, 8,
        "LoadedHrtfs", g.loadedHrtfs, guard);
    ok &= resolveGlobal(c, 0x8B4618, {"rev_ThunkArray"}, 8,
                        "ThunkArray", g.thunkArray, guard);
    ok &= resolveGlobal(c, 0x8B4614, {"rev_ThunkArraySize"}, 4,
                        "ThunkArraySize", g.thunkSize, guard);
    ok &= resolveRevOnly(c, "rev_PlaybackBackend", 8,
                         "PlaybackBackend", g.revPlayback, guard);
    ok &= resolveRevOnly(c, "rev_CaptureBackend", 8,
                         "CaptureBackend", g.revCapture, guard);
    ok &= resolveRevOnly(c, "rev_BackendLoopback", 8,
                         "BackendLoopback", g.revLoopback, guard);
    ok &= resolveRevOnly(c, "rev_BackendList", 64, "BackendList",
                         g.revBackendList, guard);
    return ok;
}
unsigned char* makeDevice(Fab& fab, unsigned char* ctxList,
                          unsigned char* next) {
    unsigned char* d = (unsigned char*)fab.zeroObj(0x16220);
    at<unsigned>(d, 0) = 100; // ref
    at<void*>(d, 0x161f0) = ctxList;
    unsigned char* funcs = (unsigned char*)fab.zeroObj(0x70);
    at<void*>(funcs, 0x58) = (void*)rec_funcsLock;
    at<void*>(funcs, 0x60) = (void*)rec_funcsUnlock;
    at<void*>(d, 0x161f8) = funcs;
    at<void*>(d, 0x16210) = next;
    return d;
}
unsigned char* makeContext(Fab& fab, unsigned char* dev,
                           unsigned char* next) {
    unsigned char* ctx = (unsigned char*)fab.zeroObj(0xb8);
    at<unsigned>(ctx, 0) = 100;
    at<void*>(ctx, 0xa0) = dev;
    at<void*>(ctx, 0xb0) = next;
    return ctx;
}
void case_batch5_alc(dt::Ctx& c, int family) {
    void *oClean, *rClean, *oDeinit, *rDeinit, *oRel, *rRel, *oVer,
        *rVer;
    bool ok = true;
    ok &= claimFn(c, "alc_cleanup", 0x2F9750, oClean, rClean);
    ok &= claimFn(c, "alc_deinit", 0x2F9618, oDeinit, rDeinit);
    ok &= claimFn(c, "ReleaseContext", 0x2FCCD0, oRel, rRel);
    ok &= claimFn(c, "VerifyContext", 0x2FCEC8, oVer, rVer);
    if (!ok) return;
    using VoidFn = void (*)();
    VoidFn clean[2] = {(VoidFn)oClean, (VoidFn)rClean};
    VoidFn deinit[2] = {(VoidFn)oDeinit, (VoidFn)rDeinit};
    using RelFn = void (*)(void*, void*);
    using VerFn = void* (*)(void*);
    RelFn rel[2] = {(RelFn)oRel, (RelFn)rRel};
    VerFn ver[2] = {(VerFn)oVer, (VerFn)rVer};
    Sides sides;
    auto patch = [&](std::initializer_list<const char*> n, void* v,
                     bool ro, bool rr, const char* w) {
        ok &= patchSink(c, sides, oClean, rClean, n, v, ro, rr, w);
    };
    patch({"free"}, (void*)rec_free, true, true, "got free");
    patch({"memset"}, (void*)rec_memset, true, true, "got memset");
    patch({"fclose"}, (void*)rec_fclose, true, true, "got fclose");
    patch({"pthread_mutex_destroy"}, (void*)rec_mutex_destroy, true,
          true, "got mutex_destroy");
    patch({"pthread_mutex_lock"}, (void*)rec_mutex_lock, true, true,
          "got mutex_lock");
    patch({"pthread_mutex_unlock"}, (void*)rec_mutex_unlock, true,
          true, "got mutex_unlock");
    patch({"pthread_key_delete"}, (void*)rec_key_delete, true, true,
          "got key_delete");
    patch({"pthread_getspecific"}, (void*)rec_pthread_getspecific,
          true, true, "got getspecific");
    patch({"pthread_setspecific"}, (void*)rec_pthread_setspecific,
          true, true, "got setspecific");
    patch({"__assert2"}, (void*)rec_assert2, false, false,
          "got assert2");
    patch({"__android_log_print"}, (void*)rec_android_log, true, true,
          "got log");
    patch({"fputs"}, (void*)rec_fprintf, false, false, "got fputs");
    patch({"fflush"}, (void*)rec_fclose, false, false, "got fflush");
    if (!ok) return;
    GlobalGuard guard;
    AlcGlobals g;
    if (!resolveAlcGlobals(c, g, guard)) return;
    auto seedCommon = [&](int side, Fab& fab) {
        g.logLevel.v<int>(side) = 4;
        g.logFile.v<void*>(side) = fab.zeroObj(16);
        g.localCtx.v<unsigned>(side) = 0xB2;
        std::memset(g.listLock.p[side], 0, 40);
    };
    auto cleanScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            seedCommon(side, fab);
            unsigned char* d2 = makeDevice(fab, nullptr, nullptr);
            unsigned char* d1 = makeDevice(
                fab, nullptr, kind == 0 ? nullptr : d2);
            g.deviceList.v<void*>(side) = kind == 0 ? nullptr : d1;
            g.allList.v<void*>(side) = fab.bytes(32);
            g.allSize.v<int>(side) = 32;
            g.capList.v<void*>(side) = fab.bytes(32);
            g.capSize.v<int>(side) = 32;
            g.defAll.v<void*>(side) = fab.bytes(16);
            g.defCap.v<void*>(side) = fab.bytes(16);
            g_pre.mutateMode = 910;
            g_mutateHook = [&](int) { g.logLevel.v<int>(side) = 0; };
            callClaimVoid([&] { clean[side](); });
            out("clean kind=" + num(kind) +
                " devNull=" +
                num(g.deviceList.v<void*>(side) == nullptr) +
                " allNull=" + num(g.allList.v<void*>(side) == nullptr) +
                " allSize=" + num(g.allSize.v<int>(side)) +
                " capSize=" + num(g.capSize.v<int>(side)) +
                " defNull=" + num(g.defAll.v<void*>(side) == nullptr) +
                "/" + num(g.defCap.v<void*>(side) == nullptr));
        };
    };
    if (family == 0)
    for (int k = 0; k < 3; ++k)
        script(c, {"clean kind=" + num(k), "free("}, {},
               "alc_cleanup " + num(k), cleanScript(k));
    auto deinitScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            seedCommon(side, fab);
            g.deviceList.v<void*>(side) = nullptr;
            g.allList.v<void*>(side) = fab.bytes(16);
            g.allSize.v<int>(side) = 16;
            g.capList.v<void*>(side) = nullptr;
            g.capSize.v<int>(side) = 0;
            g.defAll.v<void*>(side) = nullptr;
            g.defCap.v<void*>(side) = nullptr;
            // Backend fabrikasi: orig inline 0x8b4030/0x8b3fa0
            // (Capture 0x8b4030, Playback 0x8b3fa0), rev pointer.
            unsigned char* capB = (unsigned char*)fab.zeroObj(0x90);
            unsigned char* playB = (unsigned char*)fab.zeroObj(0x90);
            fillPattern(capB, 0x90, 3);
            fillPattern(playB, 0x90, 5);
            // Batch64: node LoadedHrtfs dialokasi SEBELUM
            // fabrikasi backend rev (5x0x20 ekstra) agar
            // offset arena free() sama antar-sisi (firstFail
            // deinit @14 free A+408 vs A+568 = selisih 0xa0).
            unsigned char* node = (unsigned char*)fab.zeroObj(0x38);
            at<void*>(node, 0x10) = fab.bytes(8);
            at<void*>(node, 0x18) = fab.bytes(8);
            at<void*>(node, 0x20) = fab.bytes(8);
            at<void*>(node, 0x28) = fab.bytes(8);
            at<void*>(node, 0x30) = nullptr;
            // Batch65: thunkArray juga dialokasi sebelum
            // fabrikasi backend rev (batch64 hanya node);
            // orig free(A+408), rev A+576 = +0xa0 backend.
            unsigned char* thunk = fab.bytes(64);
            if (side == 0) {
                std::memcpy((unsigned char*)g_origBase + 0x8B4030,
                            capB, 0x90);
                std::memcpy((unsigned char*)g_origBase + 0x8B3FA0,
                            playB, 0x90);
                // BackendList inline 0x85d968 stride 0x90 deinit+0x10
                unsigned char* list =
                    (unsigned char*)g_origBase + 0x85D968;
                std::memset(list, 0, 0x90 * 3);
                at<void*>(list, 0x10) = (void*)rec_backendDeinit0;
                at<void*>(list + 0x90, 0x10) =
                    (void*)rec_backendDeinit1;
                // loopback 0x85dba8 deinit+0x10
                at<void*>((unsigned char*)g_origBase + 0x85DBA8,
                          0x10) = (void*)rec_loopbackDeinit;
            } else {
                unsigned char* capR =
                    (unsigned char*)fab.zeroObj(0x20);
                unsigned char* playR =
                    (unsigned char*)fab.zeroObj(0x20);
                std::memcpy(capR, capB, 0x20);
                std::memcpy(playR, playB, 0x20);
                g.revCapture.v<void*>(side) = capR;
                g.revPlayback.v<void*>(side) = playR;
                unsigned char* b0 = (unsigned char*)fab.zeroObj(0x20);
                unsigned char* b1 = (unsigned char*)fab.zeroObj(0x20);
                at<void*>(b0, 0x10) = (void*)rec_backendDeinit0;
                at<void*>(b1, 0x10) = (void*)rec_backendDeinit1;
                void** list = (void**)g.revBackendList.p[side];
                list[0] = b0; list[1] = b1; list[2] = nullptr;
                unsigned char* lb = (unsigned char*)fab.zeroObj(0x20);
                at<void*>(lb, 0x10) = (void*)rec_loopbackDeinit;
                g.revLoopback.v<void*>(side) = lb;
                capB = capR; playB = playR;
            }
            g.loadedHrtfs.v<void*>(side) = kind ? node : nullptr;
            g.thunkArray.v<void*>(side) = thunk;
            g.thunkSize.v<unsigned>(side) = 7;
            g_pre.mutateMode = 1040;
            g_mutateHook = [&](int) { g.logLevel.v<int>(side) = 0; };
            callClaimVoid([&] { deinit[side](); });
            const unsigned char* capAfter =
                side == 0 ? (unsigned char*)g_origBase + 0x8B4030
                          : capB;
            const unsigned char* playAfter =
                side == 0 ? (unsigned char*)g_origBase + 0x8B3FA0
                          : playB;
            out("deinit kind=" + num(kind) +
                " capHash=" + hashBytes(capAfter, 0x20) +
                " playHash=" + hashBytes(playAfter, 0x20) +
                " hrtfNull=" +
                num(g.loadedHrtfs.v<void*>(side) == nullptr) +
                " thunkNull=" +
                num(g.thunkArray.v<void*>(side) == nullptr) +
                " thunkSize=" + num(g.thunkSize.v<unsigned>(side)) +
                " logNull=" + num(g.logFile.v<void*>(side) == nullptr));
        };
    };
    if (family == 1)
    for (int k = 0; k < 2; ++k)
        script(c, {"deinit kind=" + num(k), "backendDeinit[0]",
                   "loopbackDeinit"},
               {}, "alc_deinit " + num(k), deinitScript(k));
    auto verRelScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            seedCommon(side, fab);
            unsigned char* ctx2 = makeContext(fab, nullptr, nullptr);
            unsigned char* ctx1 = makeContext(fab, nullptr, ctx2);
            unsigned char* dev = makeDevice(fab, ctx1, nullptr);
            at<void*>(ctx1, 0xa0) = dev;
            at<void*>(ctx2, 0xa0) = dev;
            g.deviceList.v<void*>(side) = dev;
            g.globalCtx.v<void*>(side) = kind == 1 ? ctx1 : nullptr;
            g_pre.specific = kind == 1 ? (void*)ctx1 : nullptr;
            g_pre.mutateMode = 978;
            g_mutateHook = [&](int) { at<unsigned>(ctx1, 0) += 1; };
            void* found = callClaim([&] {
                return ver[side](kind == 2 ? (void*)ctx2
                                           : (void*)ctx1);
            });
            out("verify kind=" + num(kind) +
                " found=" + ptrTag(found) +
                " ref1=" + num(atc<unsigned>(ctx1, 0)) +
                " ref2=" + num(atc<unsigned>(ctx2, 0)));
            callClaimVoid([&] { rel[side](ctx1, dev); });
            out("release kind=" + num(kind) +
                " ctxList=" + ptrTag(atc<void*>(dev, 0x161f0)) +
                " globalNull=" +
                num(g.globalCtx.v<void*>(side) == nullptr) +
                " ref1=" + num(atc<unsigned>(ctx1, 0)));
        };
    };
    if (family == 2)
    for (int k = 0; k < 3; ++k)
        script(c, {"verify kind=" + num(k), "release kind=" + num(k),
                   "Funcs.Lock"},
               {}, "Verify/ReleaseContext " + num(k),
               verRelScript(k));
}

// ---------------------------------------------------------- echo
// Batch63: split per-kind; case gabungan crash sig11
// tanpa PC, satu kind memveto EchoUpdate. Isolasi saja,
// akar crash BELUM TERBUKTI.
void case_batch5_echo(dt::Ctx& c, int onlyKind) {
    void *oFn, *rFn;
    bool ok = claimFn(c, "EchoUpdate", 0x3034F8, oFn, rFn);
    if (!ok) return;
    using Fn = void (*)(void*, void*, void*);
    Fn fn[2] = {(Fn)oFn, (Fn)rFn};
    Sides sides;
    ok &= patchSink(c, sides, oFn, rFn, {"cosf"}, (void*)rec_cosf,
                    true, true, "got cosf");
    ok &= patchSink(c, sides, oFn, rFn, {"atan2f"},
                    (void*)rec_atan2f, true, true, "got atan2f");
    ok &= patchSink(c, sides, oFn, rFn, {"memset"},
                    (void*)rec_memset, false, false, "got memset");
    if (!ok) return;
    auto scr = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            unsigned char* state = (unsigned char*)fab.zeroObj(0x90);
            fillPattern(state, 0x90, 9);
            // Batch64: device penuh 0x16220 (pelajaran
            // dspDevice batch53), bukan 0x180.
            unsigned char* dev =
                (unsigned char*)fab.zeroObj(0x16220);
            at<unsigned>(dev, 0x34) = 44100;
            // chanMap stereo + angles; kind3 diagnostik
            // mono pan=0 (hwidth=pi, jalur sederhana
            // ComputeAngleGains) untuk isolasi crash.
            at<int>(dev, 0x11c) = 0;
            at<int>(dev, 0x120) = 1;
            at<float>(dev, 0x140) = kind == 3 ? 0.0f : -0.5f;
            at<float>(dev, 0x144) = 0.5f;
            at<unsigned>(dev, 0x164) = kind == 4 ? 0 : kind == 3 ? 1 : 2; // batch65 kind4 numChan=0 diagnostik crash
            unsigned char* props = (unsigned char*)fab.zeroObj(0xe4);
            at<float>(props, 0x70) = 0.1f;
            at<float>(props, 0x74) = 0.05f;
            at<float>(props, 0x78) = kind == 1 ? 0.0f : 0.5f;
            at<float>(props, 0x7c) = 0.7f;
            at<float>(props, 0x80) =
                kind == 2 ? -1.0f
                          : (kind == 3 || kind == 4) ? 0.0f : 0.25f;
            at<float>(props, 0xe0) = 0.8f;
            g_pre.mutateMode = 984;
            g_mutateHook = [&](int) { at<float>(props, 0xe0) = 0.4f; };
            // Batch67 diagnostik crash: kind5 tanpa call
            // (fixture/patch saja), kind6 orig saja,
            // kind7 rev saja. Log kind6/7 sengaja beda
            // antar-sisi (fail, bukan pass) bila sisi yang
            // dipanggil tidak crash; crash = sisi itu.
            if (kind == 5) {
                out("echo kind=5 nocall");
                return;
            }
            if ((kind == 6 && side == 1) ||
                (kind == 7 && side == 0)) {
                out("echo kind=" + num(kind) + " skipped");
                return;
            }
            callClaimVoid([&] { fn[side](state, dev, props); });
            std::string gains;
            for (int i = 0; i < 18; ++i)
                gains += f32q(atc<float>(state, 0x38 + i * 4)) + ",";
            out("echo kind=" + num(kind) +
                " delay=" + num(atc<int>(state, 0x2c)) + "/" +
                num(atc<int>(state, 0x30)) +
                " feedback=" + f32q(atc<float>(state, 0x80)) +
                " lpCoeff=" + f32q(atc<float>(state, 0x84)) +
                " lp=" + f32q(atc<float>(state, 0x88)) + "/" +
                f32q(atc<float>(state, 0x8c)) + " gains=" + gains);
        };
    };
    script(c, onlyKind >= 5
                  ? std::vector<std::string>{"echo kind=" +
                                             num(onlyKind)}
                  : std::vector<std::string>{"echo kind=" +
                                                 num(onlyKind),
                                             "cosf("},
           {}, "EchoUpdate " + num(onlyKind), scr(onlyKind));
}

// ---------------------------------------------------------- backend kecil
void case_batch5_backend(dt::Ctx& c) {
    void *oAudio, *rAudio, *oRt, *rRt, *oMob, *rMob, *oNull, *rNull;
    bool ok = true;
    ok &= claimFn(c, "alc_audiotrack_deinit", 0x314200, oAudio,
                  rAudio);
    ok &= claimFn(c, "SetRTPriority", 0x31571C, oRt, rRt);
    ok &= claimFn(c, "MOB_ConfigValueStr_KeyStr", 0x315914, oMob,
                  rMob);
    ok &= claimFn(c, "null_start_playback", 0x319E04, oNull, rNull);
    if (!ok) return;
    using VoidFn = void (*)();
    VoidFn audio[2] = {(VoidFn)oAudio, (VoidFn)rAudio};
    VoidFn rt[2] = {(VoidFn)oRt, (VoidFn)rRt};
    using MobFn = int (*)(const char*, const char*, const char**);
    MobFn mob[2] = {(MobFn)oMob, (MobFn)rMob};
    using NullFn = int (*)(void*);
    NullFn nullFn[2] = {(NullFn)oNull, (NullFn)rNull};
    Sides sides;
    auto patch = [&](std::initializer_list<const char*> n, void* v,
                     bool ro, bool rr, const char* w) {
        ok &= patchSink(c, sides, oAudio, rAudio, n, v, ro, rr, w);
    };
    patch({"sched_get_priority_min"}, (void*)rec_sched_min, true,
          true, "got sched_min");
    patch({"pthread_self"}, (void*)rec_pthread_self, true, true,
          "got pthread_self");
    patch({"pthread_setschedparam"}, (void*)rec_setschedparam, true,
          true, "got setschedparam");
    patch({"strcmp"}, (void*)rec_strcmp, true, true, "got strcmp");
    patch({"pthread_create"}, (void*)rec_pthread_create, true, true,
          "got pthread_create");
    patch({"malloc"}, (void*)rec_malloc, false, false, "got malloc");
    patch({"calloc"}, (void*)rec_calloc, false, false, "got calloc");
    patch({"free"}, (void*)rec_free, false, false, "got free");
    patch({"__android_log_print"}, (void*)rec_android_log, false,
          false, "got log");
    if (!ok) return;
    GlobalGuard guard;
    GlobalSlot logLevel, logFile, javaVM, envG, cAudio, rtPrio,
        mobGlobals;
    ok &= resolveGlobal(c, 0x85D958, {"rev_LogLevel"}, 4, "LogLevel",
                        logLevel, guard);
    ok &= resolveGlobal(c, 0xD3DE70, {"rev_LogFile"}, 8, "LogFile",
                        logFile, guard);
    ok &= resolveGlobal(c, 0x8B4620, {"rev_javaVM"}, 8, "javaVM",
                        javaVM, guard);
    ok &= resolveGlobal(c, 0x8B4628, {"rev_env"}, 8, "env", envG,
                        guard);
    ok &= resolveGlobal(c, 0x8B4630, {"rev_cAudioTrack"}, 8,
                        "cAudioTrack", cAudio, guard);
    // RTPrioLevel orig U (diimpor dari .data lain); rev saja +
    // orig lewat GOT slot SetRTPriority tidak bisa di-seed --
    // seed rev dan baca orig apa adanya, skrip hanya level>=1
    // jalur bila orig juga >=1 tidak dijamin: pakai alamat
    // .data dari nm bila ada, selain itu rev-only + ungkap.
    ok &= resolveRevOnly(c, "rev_RTPrioLevel", 4, "RTPrioLevel",
                         rtPrio, guard);
    ok &= resolveGlobal(c, 0xD3DE50, {"rev_g_mob_configGlobals"}, 8,
                        "g_mob_configGlobals", mobGlobals, guard);
    if (!ok) return;
    auto audioScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            g_jniFab = &fab;
            logLevel.v<int>(side) = 4;
            logFile.v<void*>(side) = fab.zeroObj(16);
            void* env = makeJniEnv(fab);
            void* vm = makeJniEnv(fab);
            // VM vtable DetachCurrentThread slot 5
            void** vmTable = atc<void**>(vm, 0);
            vmTable[5] = (void*)jniDeleteGlobalRef;
            javaVM.v<void*>(side) = vm;
            envG.v<void*>(side) = env;
            cAudio.v<void*>(side) = kind ? fab.zeroObj(16) : nullptr;
            g_pre.mutateMode = 1236;
            g_mutateHook = [&](int) { logLevel.v<int>(side) = 0; };
            callClaimVoid([&] { audio[side](); });
            out("audio kind=" + num(kind) + " cNull=" +
                num(cAudio.v<void*>(side) == nullptr));
        };
    };
    for (int k = 0; k < 2; ++k)
        script(c, {"audio kind=" + num(k), "JNI.DeleteGlobalRef"}, {},
               "alc_audiotrack_deinit " + num(k), audioScript(k));
    auto rtScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            logLevel.v<int>(side) = 4;
            logFile.v<void*>(side) = fab.zeroObj(16);
            if (side == 1) rtPrio.v<int>(side) = kind == 0 ? 0 : 1;
            g_pre.cbRet[22] = 1;
            g_ss.schedRet = kind == 2 ? 13 : 0;
            g_pre.mutateMode = 986;
            g_mutateHook = [&](int) { logLevel.v<int>(side) = 0; };
            callClaimVoid([&] { rt[side](); });
            out("rt kind=" + num(kind));
        };
    };
    // kind0 hanya rev level0; orig RTPrioLevel U tidak di-seed,
    // jadi model-check hanya kind1/2 yang wajib sched.
    script(c, {"rt kind=1", "sched_get_priority_min"}, {},
           "SetRTPriority 1", rtScript(1));
    script(c, {"rt kind=2", "pthread_setschedparam"}, {},
           "SetRTPriority 2", rtScript(2));
    auto mobScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            // entri {key,value} stride16, terminator key0
            unsigned char* entries =
                (unsigned char*)fab.zeroObj(16 * 6);
            auto setE = [&](int i, int key, const char* v) {
                at<int>(entries, i * 16) = key;
                at<const char*>(entries, i * 16 + 8) = v;
            };
            setE(0, 2, "rtval");
            setE(1, 9, "freqval");
            setE(2, 1, "rootval");
            setE(3, 0, nullptr);
            mobGlobals.v<void*>(side) = entries;
            const char* outv = "unset";
            const char* block = kind == 0 ? nullptr : "root";
            const char* key = kind == 0 ? "disable_cpu_exts"
                              : kind == 1 ? "rt_prio"
                              : kind == 2 ? "frequency"
                                          : "tidakada";
            g_pre.mutateMode = 989;
            g_mutateHook = [&](int) { setE(0, 2, "mutated"); };
            int r = callClaim([&] { return mob[side](block, key, &outv); });
            out("mob kind=" + num(kind) + " rc=" + num(r) +
                " out=" + strTag(outv));
        };
    };
    for (int k = 0; k < 4; ++k)
        script(c, {"mob kind=" + num(k), "strcmp("}, {},
               "MOB_ConfigValueStr_KeyStr " + num(k), mobScript(k));
    auto nullScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            unsigned char* dev = (unsigned char*)fab.zeroObj(0x16220);
            unsigned char* data = (unsigned char*)fab.zeroObj(0x20);
            at<void*>(dev, 0x16200) = data;
            g_pre.pthreadCreateRet = kind ? 11 : 0;
            g_pre.mutateMode = 937;
            g_mutateHook = [&](int) { at<int>(data, 0) ^= 1; };
            int r = callClaim([&] { return nullFn[side](dev); });
            out("null kind=" + num(kind) + " rc=" + num(r) +
                " thread=" + ptrTag(atc<void*>(data, 8)));
        };
    };
    for (int k = 0; k < 2; ++k)
        script(c, {"null kind=" + num(k), "pthread_create("}, {},
               "null_start_playback " + num(k), nullScript(k));
}

// ---------------------------------------------------------- opensl
struct SlFab {
    unsigned char* obj = nullptr;
    void** table = nullptr;
};
int slRealize(void* self, unsigned async) {
    RecGuard recGuard;
    int r = g_ss.slCount++ == g_ss.slFailAt ? 7 : 0;
    recOut("SL.Realize(self=" + ptrTag(self) +
           ",async=" + num(async) + ")=" + num(r));
    tryMutate({1050});
    return r;
}
void slDestroy(void* self) {
    RecGuard recGuard;
    recOut("SL.Destroy(self=" + ptrTag(self) + ")");
    tryMutate({1051});
}
void* g_sl[6] = {};
int g_slGet = 0;
int slGetInterface(void* self, const void* iid, void** out) {
    RecGuard recGuard;
    int r = g_ss.slCount++ == g_ss.slFailAt ? 7 : 0;
    if (r == 0 && out) {
        if (self == g_sl[0]) *out = g_sl[1];
        else if (self == g_sl[3]) *out = g_sl[g_slGet++ == 0 ? 4 : 5];
        else *out = g_ss.thizFab;
    }
    recOut("SL.GetInterface(self=" + ptrTag(self) +
           ",iid=" + ptrTag(iid) + ",out=" + ptrTag(out) +
           ")=" + num(r));
    tryMutate({1052});
    return r;
}
int slCreateOutputMix(void* eng, void** mix, unsigned n,
                      const void*, const unsigned char*) {
    RecGuard recGuard;
    int r = g_ss.slCount++ == g_ss.slFailAt ? 7 : 0;
    if (r == 0 && mix) *mix = g_sl[2];
    recOut("SL.CreateOutputMix(eng=" + ptrTag(eng) +
           ",n=" + num(n) + ")=" + num(r));
    tryMutate({1053});
    return r;
}
int slCreateAudioPlayer(void* eng, void** player, void* src,
                        void*, unsigned n, const void*,
                        const unsigned char*) {
    RecGuard recGuard;
    int r = g_ss.slCount++ == g_ss.slFailAt ? 7 : 0;
    if (r == 0 && player) *player = g_sl[3];
    // dump source/sink locator+format
    std::string dump;
    if (src) {
        void* loc = atc<void*>(src, 0);
        void* fmt = atc<void*>(src, 8);
        dump = " loc=" + hex32(atc<unsigned>(loc, 0)) + "/" +
               num(atc<unsigned>(loc, 4)) +
               " fmt=" + num(atc<unsigned>(fmt, 0)) + "," +
               num(atc<unsigned>(fmt, 4)) + "," +
               num(atc<unsigned>(fmt, 8)) + "," +
               num(atc<unsigned>(fmt, 12));
    }
    recOut("SL.CreateAudioPlayer(eng=" + ptrTag(eng) +
           ",n=" + num(n) + dump + ")=" + num(r));
    tryMutate({1054});
    return r;
}
int slRegisterCallback(void* bq, void* cb, void* ctx) {
    RecGuard recGuard;
    int r = g_ss.slCount++ == g_ss.slFailAt ? 7 : 0;
    recOut("SL.RegisterCallback(bq=" + ptrTag(bq) +
           ",cb=" + ptrTag(cb) + ",ctx=" + ptrTag(ctx) +
           ")=" + num(r) + " [callback tidak dijalankan]");
    tryMutate({1055});
    return r;
}
int slEnqueue(void* bq, const void* data, unsigned size) {
    RecGuard recGuard;
    int r = g_ss.slCount++ == g_ss.slFailAt ? 7 : 0;
    recOut("SL.Enqueue(bq=" + ptrTag(bq) +
           ",data=" + ptrTag(data) + ",size=" + num(size) +
           ")=" + num(r));
    tryMutate({1056});
    return r;
}
int slSetPlayState(void* play, unsigned state) {
    RecGuard recGuard;
    int r = g_ss.slCount++ == g_ss.slFailAt ? 7 : 0;
    recOut("SL.SetPlayState(play=" + ptrTag(play) +
           ",state=" + num(state) + ")=" + num(r));
    tryMutate({1057});
    return r;
}
unsigned char* makeSlObj(Fab& fab, int role) {
    unsigned char* obj = (unsigned char*)fab.zeroObj(16);
    void** table = fab.obj<void*>(16);
    for (int i = 0; i < 16; ++i) table[i] = nullptr;
    if (role == 0) {          // engineObject
        table[0] = (void*)slRealize;
        table[3] = (void*)slGetInterface;
        table[6] = (void*)slDestroy;
    } else if (role == 1) {   // engineItf
        table[2] = (void*)slCreateAudioPlayer;
        table[7] = (void*)slCreateOutputMix;
    } else if (role == 2) {   // outputMix
        table[0] = (void*)slRealize;
        table[6] = (void*)slDestroy;
    } else if (role == 3) {   // playerObject
        table[0] = (void*)slRealize;
        table[3] = (void*)slGetInterface;
        table[6] = (void*)slDestroy;
    } else if (role == 4) {   // bufferQueue
        table[0] = (void*)slEnqueue;
        table[3] = (void*)slRegisterCallback;
    } else {                  // play
        table[0] = (void*)slSetPlayState;
    }
    at<void*>(obj, 0) = table;
    return obj;
}
void makeSlSet(Fab& fab) {
    for (int i = 0; i < 6; ++i) g_sl[i] = makeSlObj(fab, i);
    g_slGet = 0;
    g_ss.imageFab = g_sl[0];
    g_ss.thizFab = g_sl[1];
}
void case_batch5_opensl(dt::Ctx& c) {
    void *oOpen, *rOpen, *oReset, *rReset, *oStart, *rStart;
    bool ok = true;
    ok &= claimFn(c, "opensl_open_playback", 0x31A954, oOpen, rOpen);
    ok &= claimFn(c, "opensl_reset_playback", 0x31ACE4, oReset,
                  rReset);
    ok &= claimFn(c, "opensl_start_playback", 0x31AEF4, oStart,
                  rStart);
    if (!ok) return;
    using OpenFn = int (*)(void*, const char*);
    using BoolFn = int (*)(void*);
    OpenFn openFn[2] = {(OpenFn)oOpen, (OpenFn)rOpen};
    BoolFn resetFn[2] = {(BoolFn)oReset, (BoolFn)rReset};
    BoolFn startFn[2] = {(BoolFn)oStart, (BoolFn)rStart};
    Sides sides;
    auto patch = [&](std::initializer_list<const char*> n, void* v,
                     bool ro, bool rr, const char* w) {
        ok &= patchSink(c, sides, oOpen, rOpen, n, v, ro, rr, w);
    };
    patch({"strcmp"}, (void*)rec_strcmp, true, true, "got strcmp");
    patch({"calloc"}, (void*)rec_calloc, true, true, "got calloc");
    patch({"free"}, (void*)rec_free, true, true, "got free");
    patch({"strdup"}, (void*)rec_strdup, true, true, "got strdup");
    patch({"slCreateEngine"}, (void*)rec_slCreateEngine, true, true,
          "got slCreateEngine");
    patch({"__android_log_print"}, (void*)rec_android_log, false,
          false, "got log");
    // Batch63 INFERENSI crash opensl: jalur error
    // LogSlError -> al_print menulis ke LogFile fab
    // lewat fputs/fflush asli (FILE* palsu). Patch
    // seperti case alc agar perekam yang menangani.
    patch({"fputs"}, (void*)rec_fprintf, false, false,
          "got fputs");
    patch({"fflush"}, (void*)rec_fclose, false, false,
          "got fflush");
    if (!ok) return;
    GlobalGuard guard;
    GlobalSlot logLevel, logFile;
    ok &= resolveGlobal(c, 0x85D958, {"rev_LogLevel"}, 4, "LogLevel",
                        logLevel, guard);
    ok &= resolveGlobal(c, 0xD3DE70, {"rev_LogFile"}, 8, "LogFile",
                        logFile, guard);
    if (!ok) return;
    auto makeDev = [&](Fab& fab, int side) {
        unsigned char* dev = (unsigned char*)fab.zeroObj(0x16220);
        at<unsigned>(dev, 0x34) = 48000;
        at<unsigned>(dev, 0x38) = 1024;
        at<unsigned>(dev, 0x3c) = 4;
        at<int>(dev, 0x40) = 0x1501;
        at<int>(dev, 0x44) = 0x1402;
        logLevel.v<int>(side) = 4;
        logFile.v<void*>(side) = fab.zeroObj(16);
        makeSlSet(fab);
        return dev;
    };
    auto openScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            unsigned char* dev = makeDev(fab, side);
            g_ss.slFailAt = kind == 2 ? 1 : -1;
            g_pre.cbRet[23] = kind == 3 ? 7 : 0;
            const char* name = kind == 0 ? nullptr
                               : kind == 1 ? "OpenSL"
                                           : "Lain";
            if (kind == 2 || kind == 3) name = "OpenSL";
            g_pre.mutateMode = 1050;
            g_mutateHook = [&](int) { logLevel.v<int>(side) = 0; };
            int r = callClaim([&] { return openFn[side](dev, name); });
            unsigned char* extra = atc<unsigned char*>(dev, 0x16200);
            out("slopen kind=" + num(kind) + " rc=" + num(r) +
                " name=" + strTag(atc<const char*>(dev, 0x48)) +
                " extra=" + ptrTag(extra) +
                (extra ? " eng=" + ptrTag(atc<void*>(extra, 0)) +
                             " itf=" + ptrTag(atc<void*>(extra, 8)) +
                             " mix=" + ptrTag(atc<void*>(extra, 0x10))
                       : ""));
        };
    };
    for (int k = 0; k < 4; ++k)
        script(c, {"slopen kind=" + num(k)}, {},
               "opensl_open_playback " + num(k), openScript(k));
    auto resetStartScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            unsigned char* dev = makeDev(fab, side);
            unsigned char* extra = (unsigned char*)fab.zeroObj(0x30);
            at<void*>(extra, 0) = g_sl[0];
            at<void*>(extra, 8) = g_sl[1];
            at<void*>(extra, 0x10) = g_sl[2];
            at<void*>(extra, 0x18) = g_sl[3];
            at<void*>(dev, 0x16200) = extra;
            g_ss.slFailAt = kind == 2 ? 0 : -1;
            g_pre.mutateMode = 1054;
            g_mutateHook = [&](int) { logLevel.v<int>(side) = 0; };
            int r1 = callClaim([&] { return resetFn[side](dev); });
            out("slreset kind=" + num(kind) + " rc=" + num(r1) +
                " freq=" + num(atc<unsigned>(dev, 0x34)) +
                " upd=" + num(atc<unsigned>(dev, 0x38)) +
                " numUpd=" + num(atc<unsigned>(dev, 0x3c)) +
                " chans=" + hex32(atc<unsigned>(dev, 0x40)) +
                " type=" + hex32(atc<unsigned>(dev, 0x44)) +
                " off0=" + num(atc<unsigned>(dev, 0xf8)) +
                " off1=" + num(atc<unsigned>(dev, 0xfc)) +
                " off2=" + hex32(atc<unsigned>(dev, 0x100)) +
                " player=" + ptrTag(atc<void*>(extra, 0x18)));
            if (kind != 2) {
                g_slGet = 0;
                int r2 = callClaim([&] { return startFn[side](dev); });
                out("slstart kind=" + num(kind) + " rc=" + num(r2) +
                    " buf=" + ptrTag(atc<void*>(extra, 0x20)) +
                    " bufSize=" + num(atc<unsigned>(extra, 0x28)) +
                    " frame=" + num(atc<unsigned>(extra, 0x2c)));
            }
        };
    };
    for (int k = 0; k < 3; ++k)
        script(c, {"slreset kind=" + num(k),
                   "SL.CreateAudioPlayer"},
               {}, "opensl_reset/start " + num(k),
               resetStartScript(k));
}

// ---------------------------------------------------------- os/nv kecil
sigjmp_buf g_trapJmp;
volatile int g_trapArmed = 0;
void trapHandler(int sig) {
    if (g_trapArmed) siglongjmp(g_trapJmp, sig);
}
void rec_oldHandler(int sig, void* info, void* ctx) {
    RecGuard recGuard;
    recOut("oldHandler(sig=" + num(sig) + ",info=" + ptrTag(info) +
           ",ctx=" + ptrTag(ctx) + ")");
    tryMutate({1060});
}
void case_batch5_osnv(dt::Ctx& c, int family) {
    void *oDbg, *rDbg, *oMake, *rMake, *oUnmake, *rUnmake, *oSwap,
        *rSwap, *oInit, *rInit, *oOri, *rOri, *oRelTex, *rRelTex,
        *oSig, *rSig, *oSize, *rSize, *oClose, *rClose, *oTexel,
        *rTexel, *oNotify, *rNotify;
    bool ok = true;
    ok &= claimFn(c, "_Z13OS_DebugBreakv", 0x31B438, oDbg, rDbg);
    ok &= claimFn(c, "_Z21NVEventEGLMakeCurrentv", 0x31E164, oMake,
                  rMake);
    ok &= claimFn(c, "_Z23NVEventEGLUnmakeCurrentv", 0x31E23C,
                  oUnmake, rUnmake);
    ok &= claimFn(c, "_Z21NVEventEGLSwapBuffersv", 0x31E320, oSwap,
                  rSwap);
    ok &= claimFn(c, "_Z14NVEventEGLInitv", 0x31E578, oInit, rInit);
    ok &= claimFn(c, "_Z21NVEventGetOrientationv", 0x3278BC, oOri,
                  rOri);
    ok &= claimFn(c, "_Z25NVEventReleaseTextureDataPvPh", 0x327B1C,
                  oRelTex, rRelTex);
    ok &= claimFn(c, "_Z17android_sigactioniP7siginfoPv", 0x327EB0,
                  oSig, rSig);
    ok &= claimFn(c, "_Z9NvAPKSizePv", 0x327614, oSize, rSize);
    ok &= claimFn(c, "_Z10NvAPKClosePv", 0x327710, oClose, rClose);
    ok &= claimFn(c, "_ZL16TexelToColor8888Pv", 0x32E678, oTexel,
                  rTexel);
    ok &= claimFn(c,
                  "Java_com_wardrumstudios_utils_WarMedia_"
                  "NativeNotifyNetworkChange",
                  0x3335D8, oNotify, rNotify);
    if (!ok) return;
    using VoidFn = void (*)();
    VoidFn dbg[2] = {(VoidFn)oDbg, (VoidFn)rDbg};
    VoidFn make[2] = {(VoidFn)oMake, (VoidFn)rMake};
    VoidFn unmake[2] = {(VoidFn)oUnmake, (VoidFn)rUnmake};
    VoidFn swap[2] = {(VoidFn)oSwap, (VoidFn)rSwap};
    using BoolFn = int (*)();
    BoolFn init[2] = {(BoolFn)oInit, (BoolFn)rInit};
    using IntFn = int (*)();
    IntFn ori[2] = {(IntFn)oOri, (IntFn)rOri};
    using RelTexFn = void (*)(void*, unsigned char*);
    RelTexFn relTex[2] = {(RelTexFn)oRelTex, (RelTexFn)rRelTex};
    using SigFn = void (*)(int, void*, void*);
    SigFn sigFn[2] = {(SigFn)oSig, (SigFn)rSig};
    using SizeFn = long (*)(void*);
    SizeFn sizeFn[2] = {(SizeFn)oSize, (SizeFn)rSize};
    using CloseFn = void (*)(void*);
    CloseFn closeFn[2] = {(CloseFn)oClose, (CloseFn)rClose};
    using TexelFn = unsigned (*)(void*);
    TexelFn texel[2] = {(TexelFn)oTexel, (TexelFn)rTexel};
    using NotifyFn = void (*)(void*, void*, int);
    NotifyFn notify[2] = {(NotifyFn)oNotify, (NotifyFn)rNotify};
    Sides sides;
    auto patch = [&](std::initializer_list<const char*> n, void* v,
                     bool ro, bool rr, const char* w) {
        ok &= patchSink(c, sides, oMake, rMake, n, v, ro, rr, w);
    };
    patch({"__android_log_print"}, (void*)rec_android_log, true, true,
          "got log");
    patch({"pthread_getspecific"}, (void*)rec_pthread_getspecific,
          true, true, "got getspecific");
    patch({"_ZN7_JNIEnv17CallBooleanMethodEP8_jobjectP10_jmethodIDz"},
          (void*)rec_callBoolean, true, true, "got CallBoolean");
    patch({"_ZN7_JNIEnv13CallIntMethodEP8_jobjectP10_jmethodIDz"},
          (void*)rec_callInt, true, true, "got CallInt");
    // Nama mangled persis simbol asli (batch36: nama
    // polos OS_ApplicationEvent tidak pernah cocok
    // reloc; CFileMgr handle asli unsigned long long
    // = Ey, bukan Ei).
    patch({"_Z19OS_ApplicationEvent11OSEventTypePv"},
          (void*)rec_osAppEvent, true, true,
          "got OS_ApplicationEvent");
    patch({"AAsset_getLength"}, (void*)rec_assetLength, true, true,
          "got AAsset_getLength");
    patch({"AAsset_close"}, (void*)rec_assetClose, true, true,
          "got AAsset_close");
    if (!ok) return;
    GlobalGuard guard;
    GlobalSlot thiz, getOri, initEgl, makeCur, unmakeCur, swapM,
        finishM, oldSa, srcFormat, srcType, nvLogError, appInit;
    ok &= resolveGlobal(c, 0x8B60C0, {"rev__ZN12_GLOBAL__N_118s_event_globalThizE"},
                        8, "s_event_globalThiz", thiz, guard);
    ok &= resolveGlobal(c, 0x8B60C8, {"rev__ZN12_GLOBAL__N_18s_getOriE"}, 8,
                        "s_getOri", getOri, guard);
    ok &= resolveGlobal(c, 0x8B79B0, {"rev__ZN12_GLOBAL__N_19s_initEGLE"}, 8,
                        "s_initEGL", initEgl, guard);
    ok &= resolveGlobal(c, 0x8B79B8, {"rev__ZN12_GLOBAL__N_113s_makeCurrentE"}, 8,
                        "s_makeCurrent", makeCur, guard);
    ok &= resolveGlobal(c, 0x8B79C0, {"rev__ZN12_GLOBAL__N_115s_unMakeCurrentE"}, 8,
                        "s_unMakeCurrent", unmakeCur, guard);
    ok &= resolveGlobal(c, 0x8B79C8, {"rev__ZN12_GLOBAL__N_16s_swapE"}, 8, "s_swap",
                        swapM, guard);
    ok &= resolveGlobal(c, 0x8B81F8, {"rev__ZN12_GLOBAL__N_18s_finishE"}, 8,
                        "s_finish", finishM, guard);
    ok &= resolveGlobal(c, 0x8B79D8, {"rev__ZN12_GLOBAL__N_16old_saE"}, 32 * 32,
                        "old_sa", oldSa, guard);
    ok &= resolveGlobal(c, 0x8BE300, {"rev__ZN12_GLOBAL__N_111s_srcFormatE"}, 4,
                        "s_srcFormat", srcFormat, guard);
    ok &= resolveGlobal(c, 0x8BE304, {"rev__ZN12_GLOBAL__N_19s_srcTypeE"}, 4,
                        "s_srcType", srcType, guard);
    ok &= resolveGlobal(c, 0x85DC90, {"rev_NVLogError"}, 8,
                        "NVLogError", nvLogError, guard);
    ok &= resolveGlobal(c, 0x8B4E81, {"rev_AND_AppInitialized"}, 1,
                        "AND_AppInitialized", appInit, guard);
    // Batch63: kunci pthread NVThreadGetCurrentJNIEnv
    // (orig .bss 0x8bd528) tidak di-seed; alokasi kunci
    // proses beda 1 antar-DSO. Seed sama seperti
    // batch2/batch4.
    GlobalSlot envKey;
    ok &= resolveGlobal(c, 0x8BD528,
                        {"rev__ZN12_GLOBAL__N_18s_envKeyE"}, 4,
                        "s_envKey", envKey, guard);
    if (!ok) return;
    auto seedJni = [&](int side, Fab& fab, bool withEnv) {
        envKey.v<unsigned>(side) = 0xB2;
        g_jniFab = &fab;
        void* env = makeJniEnv(fab);
        g_pre.specific = withEnv ? env : nullptr;
        thiz.v<void*>(side) = fab.zeroObj(16);
        getOri.v<void*>(side) = fab.zeroObj(16);
        initEgl.v<void*>(side) = fab.zeroObj(16);
        g_boolInitMid = initEgl.v<void*>(side);
        makeCur.v<void*>(side) = fab.zeroObj(16);
        unmakeCur.v<void*>(side) = fab.zeroObj(16);
        swapM.v<void*>(side) = fab.zeroObj(16);
        finishM.v<void*>(side) = fab.zeroObj(16);
        return env;
    };
    auto eglScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            seedJni(side, fab, kind != 2);
            if (kind == 2) thiz.v<void*>(side) = nullptr;
            g_ss.jniBool = kind == 1 ? 0 : 1;
            g_ss.jniInt = 3;
            g_pre.mutateMode = 996;
            g_mutateHook = [&](int) { g_ss.jniBool ^= 1; };
            callClaimVoid([&] { make[side](); });
            callClaimVoid([&] { unmake[side](); });
            callClaimVoid([&] { swap[side](); });
            int ri = callClaim([&] { return init[side](); });
            int ro = kind == 2 ? -1
                               : callClaim([&] { return ori[side](); });
            out("egl kind=" + num(kind) + " init=" + num(ri) +
                " ori=" + num(ro));
        };
    };
    if (family == 0)
    for (int k = 0; k < 3; ++k)
        script(c, {"egl kind=" + num(k)}, {},
               "NVEventEGL* " + num(k), eglScript(k));
    auto miscScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            void* env = seedJni(side, fab, true);
            (void)env;
            unsigned char* tex = (unsigned char*)fab.zeroObj(16);
            unsigned char* data = fab.bytes(16, true);
            g_pre.mutateMode = 1252;
            g_mutateHook = [&](int) { data[0] ^= 1; };
            callClaimVoid([&] { relTex[side](tex, data); });
            // sigaction
            std::memset(oldSa.p[side], 0, 32 * 32);
            at<void*>((unsigned char*)oldSa.p[side] + 11 * 32, 8) =
                (void*)rec_oldHandler;
            unsigned char* info = (unsigned char*)fab.zeroObj(128);
            at<int>(info, 0) = 11;
            at<int>(info, 4) = 2;
            at<int>(info, 8) = -6;
            unsigned char* ctx = (unsigned char*)fab.zeroObj(64);
            callClaimVoid([&] { sigFn[side](11, info, ctx); });
            // NvAPK daun PLT
            unsigned char* asset = (unsigned char*)fab.zeroObj(16);
            g_ss.assetLen = 12345 + kind;
            long sz = callClaim([&] { return sizeFn[side](asset); });
            callClaimVoid([&] { closeFn[side](asset); });
            // Texel
            nvLogError.v<void*>(side) = (void*)rec_nvLogError;
            unsigned char px[4] = {10, 20, 30, 40};
            const int fmts[6] = {0x1908, 0x1907, 0x1906,
                                 0x1909, 0x190a, 0x1234};
            const int types[6] = {0x1401, 0x1401, 0x1401,
                                  0x1401, 0x1401, 0x1401};
            std::string texOut;
            for (int i = 0; i < 6; ++i) {
                srcFormat.v<int>(side) = fmts[i];
                srcType.v<int>(side) = types[i];
                unsigned v = callClaim([&] { return texel[side](px); });
                texOut += hex32(v) + ",";
            }
            srcFormat.v<int>(side) = 0x1908;
            srcType.v<int>(side) = 0x8033;
            unsigned short v4444 = 0x1234;
            texOut += hex32(callClaim(
                          [&] { return texel[side](&v4444); })) +
                      ",";
            srcFormat.v<int>(side) = 0x1907;
            srcType.v<int>(side) = 0x8363;
            unsigned short v565 = 0xF81F;
            texOut += hex32(callClaim(
                          [&] { return texel[side](&v565); })) +
                      ",";
            srcFormat.v<int>(side) = 0x1908;
            srcType.v<int>(side) = 0x8034;
            unsigned short v5551 = 0x7C01;
            texOut += hex32(callClaim(
                          [&] { return texel[side](&v5551); }));
            // Notify
            appInit.v<unsigned char>(side) = kind ? 1 : 0;
            callClaimVoid([&] {
                notify[side](nullptr, nullptr, 42);
            });
            out("misc kind=" + num(kind) + " size=" + num(sz) +
                " texel=" + texOut);
        };
    };
    if (family == 1)
    for (int k = 0; k < 2; ++k)
        script(c, {"misc kind=" + num(k),
                   "JNI.ReleaseByteArrayElements", "oldHandler(",
                   "AAsset_getLength(", "AAsset_close("},
               {}, "osnv misc " + num(k), miscScript(k));
    auto dbgScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            (void)fab;
            struct sigaction sa {};
            sa.sa_handler = trapHandler;
            sigemptyset(&sa.sa_mask);
            struct sigaction old {};
            sigaction(SIGTRAP, &sa, &old);
            g_trapArmed = 1;
            int trapped = 0;
            if (sigsetjmp(g_trapJmp, 1) == 0) {
                callClaimVoid([&] { dbg[side](); });
            } else {
                trapped = 1;
            }
            g_trapArmed = 0;
            sigaction(SIGTRAP, &old, nullptr);
            out("dbg kind=" + num(kind) + " trapped=" + num(trapped));
        };
    };
    if (family == 2)
    script(c, {"dbg kind=0", "trapped=1", "HALT"}, {},
           "OS_DebugBreak", dbgScript(0));
}

// ---------------------------------------------------------- system
void case_batch5_system(dt::Ctx& c, int family) {
    void *oAnd, *rAnd, *oCaps, *rCaps;
    bool ok = true;
    ok &= claimFn(c, "_Z20AND_SystemInitializev", 0x31F5F0, oAnd,
                  rAnd);
    ok &= claimFn(c, "_Z23nvGetSystemCapabilitiesP10_NvSysCapsb",
                  0x320860, oCaps, rCaps);
    if (!ok) return;
    using VoidFn = void (*)();
    VoidFn andFn[2] = {(VoidFn)oAnd, (VoidFn)rAnd};
    using CapsFn = void (*)(void*, bool);
    CapsFn capsFn[2] = {(CapsFn)oCaps, (CapsFn)rCaps};
    Sides sides;
    auto patch = [&](std::initializer_list<const char*> n, void* v,
                     bool ro, bool rr, const char* w) {
        ok &= patchSink(c, sides, oCaps, rCaps, n, v, ro, rr, w);
    };
    patch({"memset"}, (void*)rec_memset, true, true, "got memset");
    patch({"eglGetDisplay"}, (void*)rec_eglGetDisplay, true, true,
          "got eglGetDisplay");
    patch({"eglQueryString"}, (void*)rec_eglQueryString, true, true,
          "got eglQueryString");
    patch({"glGetString"}, (void*)rec_glGetString, true, true,
          "got glGetString");
    patch({"eglGetProcAddress"}, (void*)rec_eglGetProcAddress, true,
          true, "got eglGetProcAddress");
    patch({"usleep"}, (void*)rec_usleep, true, true, "got usleep");
    patch({"__android_log_print"}, (void*)rec_android_log, true, true,
          "got log");
    patch({"fopen"}, (void*)rec_fopen, true, true, "got fopen");
    patch({"fread"}, (void*)rec_fread, true, true, "got fread");
    patch({"fclose"}, (void*)rec_fclose, true, true, "got fclose");
    patch({"gzopen"}, (void*)rec_gzopen, true, true, "got gzopen");
    patch({"gzgets"}, (void*)rec_gzgets, true, true, "got gzgets");
    patch({"gzclose"}, (void*)rec_gzclose, true, true, "got gzclose");
    patch({"pthread_getspecific"}, (void*)rec_pthread_getspecific,
          true, true, "got getspecific");
    patch({"_ZN7_JNIEnv13CallIntMethodEP8_jobjectP10_jmethodIDz"},
          (void*)rec_callInt, true, true, "got CallInt");
    patch({"_ZN7_JNIEnv16CallObjectMethodEP8_jobjectP10_jmethodIDz"},
          (void*)rec_callObject, true, true, "got CallObject");
    if (!ok) return;
    GlobalGuard guard;
    GlobalSlot thiz, getDevType, getBuild, chip, form, defined,
        buildinfo;
    ok &= resolveGlobal(c, 0x8B60C0, {"rev__ZN12_GLOBAL__N_118s_event_globalThizE"},
                        8, "s_event_globalThiz", thiz, guard);
    ok &= resolveGlobal(c, 0x8BD5C0, {"rev_s_GetDeviceType"}, 8,
                        "s_GetDeviceType", getDevType, guard);
    ok &= resolveGlobal(c, 0x8BD5D0, {"rev_s_GetAndroidBuildinfo"},
                        8, "s_GetAndroidBuildinfo", getBuild, guard);
    ok &= resolveGlobal(c, 0x85DC6C, {"rev_deviceChip"}, 4,
                        "deviceChip", chip, guard);
    ok &= resolveGlobal(c, 0x85DC70, {"rev_deviceForm"}, 4,
                        "deviceForm", form, guard);
    ok &= resolveGlobal(c, 0x85DC74, {"rev_definedDevice"}, 4,
                        "definedDevice", defined, guard);
    ok &= resolveGlobal(c, 0x8BD7E8, {"rev_staticBuildinfo"}, 768,
                        "staticBuildinfo", buildinfo, guard);
    // Batch67: s_envKey (orig 0x8bd528) belum di-seed di
    // case system (batch63 hanya osnv); batch66 and
    // pthread_getspecific key orig ...663 vs rev ...664
    // = alokasi kunci proses beda 1 antar-DSO. Seed sama.
    GlobalSlot envKey;
    ok &= resolveGlobal(c, 0x8BD528,
                        {"rev__ZN12_GLOBAL__N_18s_envKeyE"}, 4,
                        "s_envKey", envKey, guard);
    if (!ok) return;
    auto seedCapsFiles = [&](Fab& fab) {
        g_ss.imageFab = fab.zeroObj(16);
        g_ss.files = {
            {"/sys/devices/system/cpu/present", "0-3\n"},
            {"/sys/devices/system/cpu/cpu0/cpufreq/cpuinfo_max_freq",
             "2000000\n"},
            {"/proc/cpuinfo",
             "Features : neon vfpv4\nCPU architecture: 8\n"
             "CPU part : 0xc0f\n"},
            {"/proc/meminfo", "MemTotal: 2048000 kB\n"},
            {"/sys/devices/platform/tegra-nvmap/misc/nvmap/"
             "heap-generic-0/total_size",
             "268435456\n"},
            {"/sys/devices/platform/tegra-nvmap/misc/nvmap/"
             "heap-generic-0/free_size",
             "134217728\n"},
        };
        // fread recorder mencari isi dari ptrTag(fp); fp sama
        // untuk semua fopen -> isi pertama. Bedakan: recorder
        // fopen menyimpan path terakhir di files[0] kunci tag.
        g_ss.gzLines = {"CONFIG_ARCH_TEGRA=y\n", "CONFIG_TEGRA_A=y\n",
                        "CONFIG_TEGRA_B=y\n", "CONFIG_TEGRA_C=y\n"};
    };
    auto capsScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            seedCapsFiles(fab);
            unsigned char* caps = (unsigned char*)fab.zeroObj(0x32c);
            fillPattern(caps, 0x32c, 4);
            g_pre.mutateMode = 1001;
            g_mutateHook = [&](int) { caps[0x325] ^= 1; };
            callClaimVoid(
                [&] { capsFn[side](caps, kind != 0); });
            out("caps kind=" + num(kind) +
                " vendor=" + strTag((const char*)caps) +
                " version=" + strTag((const char*)caps + 0x100) +
                " renderer=" + strTag((const char*)caps + 0x200) +
                " timer=" + num(caps[0x300]) +
                " s3tc=" + num(caps[0x301]) +
                " pvrtc=" + num(caps[0x304]) +
                " cpu=" + num(atc<int>(caps, 0x310)) +
                " freq=" + num(atc<int>(caps, 0x314)) +
                " vfp=" + num(atc<int>(caps, 0x318)) +
                " arch=" + num(atc<int>(caps, 0x31c)) +
                " part=" + num(atc<int>(caps, 0x320)) +
                " neon=" + num(caps[0x324]) +
                " tegra=" + num(caps[0x325]) + "/" +
                num(caps[0x326]) + "/" + num(caps[0x327]) +
                " mem=" + num(atc<int>(caps, 0x328)) +
                " nvmap=" + num(atc<int>(caps, 0x308)) + "/" +
                num(atc<int>(caps, 0x30c)) +
                " hash=" + hashBytes(caps, 0x32c));
        };
    };
    if (family == 0)
    for (int k = 0; k < 2; ++k)
        script(c, {"caps kind=" + num(k), "fopen("}, {},
               "nvGetSystemCapabilities " + num(k), capsScript(k));
    auto andScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            g_jniFab = &fab;
            seedCapsFiles(fab);
            void* env = makeJniEnv(fab);
            g_pre.specific = env;
            envKey.v<unsigned>(side) = 0xB2; // batch67
            thiz.v<void*>(side) = fab.zeroObj(16);
            getDevType.v<void*>(side) = fab.zeroObj(16);
            getBuild.v<void*>(side) = fab.zeroObj(16);
            g_ss.thizFab = fab.zeroObj(16);
            g_ss.jniInt = 3;
            const char* builds[3] = {"Amazon", "x", "SD123"};
            if (kind == 1) {
                builds[0] = "NVIDIA";
                builds[1] = "foster_e";
                builds[2] = "x";
            }
            g_ss.build[0] = builds[0];
            g_ss.build[1] = builds[1];
            g_ss.build[2] = builds[2];
            // GetStringUTFChars recorder mengembalikan string
            // skrip bergilir lewat cbRet indeks.
            g_pre.mutateMode = 997;
            g_mutateHook = [&](int) { g_ss.jniInt = 2; };
            callClaimVoid([&] { andFn[side](); });
            out("and kind=" + num(kind) +
                " chip=" + num(chip.v<int>(side)) +
                " form=" + num(form.v<int>(side)) +
                " defined=" + num(defined.v<int>(side)) +
                " b0=" + strTag((const char*)buildinfo.p[side]) +
                " b1=" +
                strTag((const char*)buildinfo.p[side] + 256) +
                " b2=" +
                strTag((const char*)buildinfo.p[side] + 512));
        };
    };
    if (family == 1)
    for (int k = 0; k < 2; ++k)
        script(c, {"and kind=" + num(k), "CallIntMethod(",
                   "CallObjectMethod("},
               {}, "AND_SystemInitialize " + num(k), andScript(k));
}

// ---------------------------------------------------------- menu
void rec_setPrevious(void* self, void* prev) {
    RecGuard recGuard;
    recOut("SetPreviousScreen(self=" + ptrTag(self) +
           ",prev=" + ptrTag(prev) + ")");
    tryMutate({1070});
}
void case_batch5_menu(dt::Ctx& c) {
    void *oMenu, *rMenu, *oFlow, *rFlow;
    bool ok = true;
    ok &= claimFn(c, "_ZN10MenuScreen6OnBackEv", 0x355AFC, oMenu,
                  rMenu);
    ok &= claimFn(c, "_ZN10FlowScreen6OnBackEv", 0x35A0A8, oFlow,
                  rFlow);
    if (!ok) return;
    using Fn = void (*)(void*);
    Fn menu[2] = {(Fn)oMenu, (Fn)rMenu};
    Fn flow[2] = {(Fn)oFlow, (Fn)rFlow};
    Sides sides;
    auto patch = [&](std::initializer_list<const char*> n, void* v,
                     bool ro, bool rr, const char* w) {
        ok &= patchSink(c, sides, oMenu, rMenu, n, v, ro, rr, w);
    };
    patch({"_ZN10MobileMenu16SwitchOffToGameEbb"},
          (void*)rec_menuSwitchOff, false, false, "got SwitchOff");
    patch({"Menu_SwitchOffToGame"}, (void*)rec_menuSwitchOff, false,
          false, "got Menu_SwitchOffToGame");
    patch({"_ZN10MobileMenu13IsPlayingGameEv"},
          (void*)rec_menuIsPlaying, false, false, "got IsPlaying");
    patch({"Menu_IsPlayingGame"}, (void*)rec_menuIsPlaying, false,
          false, "got Menu_IsPlayingGame");
    patch({"malloc"}, (void*)rec_malloc, false, false, "got malloc");
    patch({"free"}, (void*)rec_free, false, false, "got free");
    patch({"__android_log_print"}, (void*)rec_android_log, false,
          false, "got log");
    if (!ok) return;
    GlobalGuard guard;
    GlobalSlot gMenu;
    ok &= resolveGlobal(c, 0x8BE780, {"rev_gMobileMenu"}, 0xd0,
                        "gMobileMenu", gMenu, guard);
    if (!ok) return;
    auto scr = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            std::memset(gMenu.p[side], 0, 0xd0);
            // vtable screen: SetPreviousScreen slot sesudah
            // dtor/Update/Render/GainedFocus (indeks 5 dari
            // MenuScreen.h: ~,Update,Render,GainedFocus,
            // SetPreviousScreen -> slot 4+offset-to-top/RTTI
            // tidak ada di vtable pointer objek).
            void** table = fab.obj<void*>(16);
            for (int i = 0; i < 16; ++i)
                table[i] = (void*)rec_setPrevious;
            unsigned char* screens[3];
            for (int i = 0; i < 3; ++i) {
                screens[i] = (unsigned char*)fab.zeroObj(0x58);
                at<void*>(screens[i], 0) = table;
            }
            void** stack = fab.obj<void*>(4);
            int entries = kind % 4;
            for (int i = 0; i < entries; ++i) stack[i] = screens[i];
            unsigned char* m = (unsigned char*)gMenu.p[side];
            at<unsigned>(m, 0x20) = 4;
            at<unsigned>(m, 0x24) = entries;
            at<void*>(m, 0x28) = stack;
            at<void*>(m, 0x30) = nullptr;
            g_pre.cbRet[24] = 0;
            g_pre.mutateMode = 1070;
            g_mutateHook = [&](int) { at<unsigned>(m, 0x24) ^= 1; };
            if (kind < 4)
                callClaimVoid([&] { menu[side](screens[0]); });
            else
                callClaimVoid([&] { flow[side](screens[0]); });
            out("menu kind=" + num(kind) +
                " entries=" + num(atc<unsigned>(m, 0x24)) +
                " stack0=" + ptrTag(stack[0]) +
                " stack1=" + ptrTag(stack[1]) +
                " pending=" + ptrTag(atc<void*>(m, 0x30)) +
                " hash=" + hashNorm(m, 0xd0));
        };
    };
    for (int k = 0; k < 8; ++k)
        script(c, {"menu kind=" + num(k)}, {},
               "Menu/Flow OnBack " + num(k), scr(k));
}

// ---------------------------------------------------------- jpeg
const unsigned char kJpeg16x8[] = {255,216,255,224,0,16,74,70,73,70,0,1,1,0,0,1,0,1,0,0,255,219,0,67,0,3,2,2,3,2,2,3,3,3,3,4,3,3,4,5,8,5,5,4,4,5,10,7,7,6,8,12,10,12,12,11,10,11,11,13,14,18,16,13,14,17,14,11,11,16,22,16,17,19,20,21,21,21,12,15,23,24,22,20,24,18,20,21,20,255,219,0,67,1,3,4,4,5,4,5,9,5,5,9,20,13,11,13,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,20,255,192,0,17,8,0,8,0,16,3,1,34,0,2,17,1,3,17,1,255,196,0,31,0,0,1,5,1,1,1,1,1,1,0,0,0,0,0,0,0,0,1,2,3,4,5,6,7,8,9,10,11,255,196,0,181,16,0,2,1,3,3,2,4,3,5,5,4,4,0,0,1,125,1,2,3,0,4,17,5,18,33,49,65,6,19,81,97,7,34,113,20,50,129,145,161,8,35,66,177,193,21,82,209,240,36,51,98,114,130,9,10,22,23,24,25,26,37,38,39,40,41,42,52,53,54,55,56,57,58,67,68,69,70,71,72,73,74,83,84,85,86,87,88,89,90,99,100,101,102,103,104,105,106,115,116,117,118,119,120,121,122,131,132,133,134,135,136,137,138,146,147,148,149,150,151,152,153,154,162,163,164,165,166,167,168,169,170,178,179,180,181,182,183,184,185,186,194,195,196,197,198,199,200,201,202,210,211,212,213,214,215,216,217,218,225,226,227,228,229,230,231,232,233,234,241,242,243,244,245,246,247,248,249,250,255,196,0,31,1,0,3,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,1,2,3,4,5,6,7,8,9,10,11,255,196,0,181,17,0,2,1,2,4,4,3,4,7,5,4,4,0,1,2,119,0,1,2,3,17,4,5,33,49,6,18,65,81,7,97,113,19,34,50,129,8,20,66,145,161,177,193,9,35,51,82,240,21,98,114,209,10,22,36,52,225,37,241,23,24,25,26,38,39,40,41,42,53,54,55,56,57,58,67,68,69,70,71,72,73,74,83,84,85,86,87,88,89,90,99,100,101,102,103,104,105,106,115,116,117,118,119,120,121,122,130,131,132,133,134,135,136,137,138,146,147,148,149,150,151,152,153,154,162,163,164,165,166,167,168,169,170,178,179,180,181,182,183,184,185,186,194,195,196,197,198,199,200,201,202,210,211,212,213,214,215,216,217,218,226,227,228,229,230,231,232,233,234,242,243,244,245,246,247,248,249,250,255,218,0,12,3,1,0,2,17,3,17,0,63,0,242,223,9,254,202,159,115,253,15,255,0,29,175,102,240,159,236,169,247,63,208,255,0,241,218,40,175,27,57,226,124,207,95,222,31,35,225,183,24,231,30,231,239,123,127,91,159,255,217};struct JpegFab {
    unsigned char* cinfo = nullptr;
    unsigned char* err = nullptr;
    unsigned char* mem = nullptr;
    unsigned char* src = nullptr;
    unsigned char* marker = nullptr;
    unsigned char* entropy = nullptr;
    unsigned char* inputctl = nullptr;
    unsigned char* coef = nullptr;
    unsigned char* comp[4] = {};
    unsigned char* stream = nullptr;
    size_t streamLen = 0;
};
JpegFab* g_jpegFab = nullptr;
sigjmp_buf g_jpegJmp;
volatile int g_jpegArmed = 0;
void jpegErrorExit(void* cinfo) {
    RecGuard recGuard;
    unsigned char* err = atc<unsigned char*>(cinfo, 0);
    recOut("err.error_exit(code=" + num(atc<int>(err, 0x28)) +
           ",parm=" + num(atc<int>(err, 0x2c)) + "/" +
           num(atc<int>(err, 0x30)) + ")");
    tryMutate({1080});
    if (g_jpegArmed) siglongjmp(g_jpegJmp, 1);
}
void jpegEmit(void* cinfo, int level) {
    RecGuard recGuard;
    unsigned char* err = atc<unsigned char*>(cinfo, 0);
    recOut("err.emit(level=" + num(level) +
           ",code=" + num(atc<int>(err, 0x28)) + ")");
    tryMutate({1081});
}
void* jpegAllocSmall(void*, int pool, size_t n) {
    RecGuard recGuard;
    void* r = heapAlloc(n);
    if (r) std::memset(r, 0, n);
    recOut("mem.alloc_small(pool=" + num(pool) +
           ",n=" + num((long long)n) + ")=" + ptrTag(r));
    tryMutate({1082});
    return r;
}
int g_fillCount = 0;
void jpegInitSource(void* cinfo) {
    RecGuard recGuard;
    recOut("src.init(cinfo=" + ptrTag(cinfo) + ")");
}
int jpegFillInput(void* cinfo) {
    RecGuard recGuard;
    unsigned char* src = atc<unsigned char*>(cinfo, 0x28);
    int r = 0;
    if (g_fillCount == 0 && g_jpegFab && g_jpegFab->stream) {
        at<const unsigned char*>(src, 0) = g_jpegFab->stream;
        at<size_t>(src, 8) = g_jpegFab->streamLen;
        r = 1;
    }
    ++g_fillCount;
    recOut("src.fill(cinfo=" + ptrTag(cinfo) + ")=" + num(r));
    tryMutate({1083});
    return r;
}
void jpegSkipInput(void* cinfo, long n) {
    RecGuard recGuard;
    unsigned char* src = atc<unsigned char*>(cinfo, 0x28);
    const unsigned char* p = atc<const unsigned char*>(src, 0);
    size_t avail = atc<size_t>(src, 8);
    if (n > 0) {
        if ((size_t)n > avail) {
            at<size_t>(src, 8) = 0;
            at<const unsigned char*>(src, 0) = p + avail;
        } else {
            at<const unsigned char*>(src, 0) = p + n;
            at<size_t>(src, 8) = avail - (size_t)n;
        }
    }
    recOut("src.skip(cinfo=" + ptrTag(cinfo) + ",n=" + num(n) + ")");
    tryMutate({1084});
}
int jpegResync(void* cinfo, int desired) {
    RecGuard recGuard;
    recOut("src.resync(cinfo=" + ptrTag(cinfo) +
           ",desired=" + num(desired) + ")=1");
    tryMutate({1085});
    return 1;
}
void jpegTermSource(void* cinfo) {
    RecGuard recGuard;
    recOut("src.term(cinfo=" + ptrTag(cinfo) + ")");
}
int jpegProcessAppn(void* cinfo) {
    RecGuard recGuard;
    recOut("marker.process_APPn(cinfo=" + ptrTag(cinfo) + ")=1");
    tryMutate({1086});
    return 1;
}
int g_readMarkersRet = 1;
int jpegReadMarkersCb(void* cinfo) {
    RecGuard recGuard;
    recOut("marker.read_markers(cinfo=" + ptrTag(cinfo) +
           ")=" + num(g_readMarkersRet));
    tryMutate({1087});
    return g_readMarkersRet;
}
void jpegEntropyStart(void* cinfo) {
    RecGuard recGuard;
    recOut("entropy.start_pass(cinfo=" + ptrTag(cinfo) + ")");
    tryMutate({1088});
}
void jpegCoefStart(void* cinfo) {
    RecGuard recGuard;
    recOut("coef.start_input_pass(cinfo=" + ptrTag(cinfo) + ")");
    tryMutate({1089});
}
int jpegCoefConsume(void* cinfo) {
    RecGuard recGuard;
    recOut("coef.consume_data(cinfo=" + ptrTag(cinfo) + ")=0");
    return 0;
}
JpegFab makeJpegFab(Fab& fab, const unsigned char* data, size_t len) {
    JpegFab j;
    j.cinfo = (unsigned char*)fab.zeroObj(0x258);
    j.err = (unsigned char*)fab.zeroObj(0x80);
    j.mem = (unsigned char*)fab.zeroObj(0x68);
    j.src = (unsigned char*)fab.zeroObj(0x38);
    j.marker = (unsigned char*)fab.zeroObj(0x108);
    j.entropy = (unsigned char*)fab.zeroObj(0x130);
    j.inputctl = (unsigned char*)fab.zeroObj(0x30);
    j.coef = (unsigned char*)fab.zeroObj(0x28);
    j.stream = fab.bytes(len ? len : 1);
    if (len) std::memcpy(j.stream, data, len);
    j.streamLen = len;
    at<void*>(j.err, 0) = (void*)jpegErrorExit;
    at<void*>(j.err, 8) = (void*)jpegEmit;
    at<int>(j.err, 0x7c) = 10; // trace_level
    at<void*>(j.mem, 0) = (void*)jpegAllocSmall;
    at<void*>(j.cinfo, 0) = j.err;
    at<void*>(j.cinfo, 8) = j.mem;
    at<void*>(j.cinfo, 0x28) = j.src;
    at<void*>(j.cinfo, 0x210) = j.coef;
    at<void*>(j.cinfo, 0x220) = j.inputctl;
    at<void*>(j.cinfo, 0x228) = j.marker;
    at<void*>(j.cinfo, 0x230) = j.entropy;
    at<const unsigned char*>(j.src, 0) = j.stream;
    at<size_t>(j.src, 8) = len;
    at<void*>(j.src, 0x10) = (void*)jpegInitSource;
    at<void*>(j.src, 0x18) = (void*)jpegFillInput;
    at<void*>(j.src, 0x20) = (void*)jpegSkipInput;
    at<void*>(j.src, 0x28) = (void*)jpegResync;
    at<void*>(j.src, 0x30) = (void*)jpegTermSource;
    at<void*>(j.marker, 8) = (void*)jpegReadMarkersCb;
    at<void*>(j.marker, 0x28) = (void*)jpegProcessAppn;
    for (int i = 0; i < 16; ++i)
        at<void*>(j.marker, 0x30 + i * 8) = (void*)jpegProcessAppn;
    at<void*>(j.entropy, 0) = (void*)jpegEntropyStart;
    at<void*>(j.coef, 0) = (void*)jpegCoefStart;
    at<void*>(j.coef, 8) = (void*)jpegCoefConsume;
    for (int i = 0; i < 4; ++i) {
        j.comp[i] = (unsigned char*)fab.zeroObj(0x60);
        at<int>(j.comp[i], 0) = i + 1;
        at<int>(j.comp[i], 4) = i;
        at<int>(j.comp[i], 8) = 1;
        at<int>(j.comp[i], 0xc) = 1;
        at<int>(j.comp[i], 0x24) = 8;
        at<int>(j.comp[i], 0x30) = 1;
    }
    at<void*>(j.cinfo, 0x120) = j.comp[0];
    g_fillCount = 0;
    return j;
}
std::string jpegSnap(const JpegFab& j) {
    const unsigned char* c = j.cinfo;
    return "w=" + num(atc<unsigned>(c, 0x30)) +
           " h=" + num(atc<unsigned>(c, 0x34)) +
           " ncomp=" + num(atc<int>(c, 0x38)) +
           " scan=" + num(atc<int>(c, 0x9c)) +
           " iMCU=" + num(atc<unsigned>(c, 0xa0)) +
           " prec=" + num(atc<int>(c, 0x118)) +
           " prog=" + num(c[0x128]) +
           " restart=" + num(atc<unsigned>(c, 0x15c)) +
           " jfif=" + num(c[0x160]) + "/" + num(c[0x161]) + "." +
           num(c[0x162]) + " dens=" + num(c[0x163]) + "/" +
           num(atc<unsigned short>(c, 0x164)) + "/" +
           num(atc<unsigned short>(c, 0x166)) +
           " adobe=" + num(c[0x168]) + "/" + num(c[0x169]) +
           " maxhv=" + num(atc<int>(c, 0x178)) + "/" +
           num(atc<int>(c, 0x17c)) +
           " totalRows=" + num(atc<unsigned>(c, 0x184)) +
           " compsScan=" + num(atc<int>(c, 0x190)) +
           " mcuRow=" + num(atc<unsigned>(c, 0x1b8)) + "/" +
           num(atc<unsigned>(c, 0x1bc)) +
           " blocks=" + num(atc<int>(c, 0x1c0)) +
           " SsSe=" + num(atc<int>(c, 0x1ec)) + "/" +
           num(atc<int>(c, 0x1f0)) + "/" + num(atc<int>(c, 0x1f4)) +
           "/" + num(atc<int>(c, 0x1f8)) +
           " unread=" + num(atc<int>(c, 0x1fc)) +
           " sawSOI=" + num(j.marker[0x18]) +
           " sawSOF=" + num(j.marker[0x19]) +
           " nextRestart=" + num(atc<int>(j.marker, 0x1c)) +
           " srcAvail=" +
           num((long long)atc<size_t>(j.src, 8)) +
           " srcOff=" +
           num((long long)(atc<unsigned char*>(j.src, 0) -
                           j.stream)) +
           " cinfoHash=" + hashNorm(c, 0x258) +
           " markerHash=" + hashNorm(j.marker, 0x108);
}
// Batch63: split per family (0 huff, 1 markers,
// 2 compress+skip, 3 vram); case gabungan crash sig11
// tanpa PC memveto 9 simbol. Isolasi saja, akar crash
// BELUM TERBUKTI.
void case_batch5_jpeg(dt::Ctx& c, int family) {
    void *oHuff, *rHuff, *oConsume, *rConsume, *oRead, *rRead,
        *oRestart, *rRestart, *oToBuf, *rToBuf, *oComp, *rComp,
        *oVram, *rVram, *oSkip, *rSkip, *oToFile, *rToFile;
    bool ok = true;
    ok &= claimFn(c, "_ZL23start_pass_huff_decoderP22jpeg_"
                     "decompress_struct",
                  0x56D298, oHuff, rHuff);
    ok &= claimFn(c, "_ZL15consume_markersP22jpeg_decompress_struct",
                  0x56D8DC, oConsume, rConsume);
    ok &= claimFn(c, "_ZL12read_markersP22jpeg_decompress_struct",
                  0x56EBEC, oRead, rRead);
    ok &= claimFn(c,
                  "_ZL19read_restart_markerP22jpeg_decompress_struct",
                  0x56F9B4, oRestart, rRestart);
    ok &= claimFn(c, "_Z26JPegCompressScreenToBufferP8RwCameraPPcPj",
                  0x573900, oToBuf, rToBuf);
    ok &= claimFn(c, "_Z18JPegCompressScreenP8RwCameraR20jpeg_"
                     "destination_mgr",
                  0x573980, oComp, rComp);
    ok &= claimFn(c, "_Z30JPegDecompressToVramFromBufferP8RwRasterPPc",
                  0x573B28, oVram, rVram);
    ok &= claimFn(c, "_Z15HDSkipInputDataP22jpeg_decompress_structl",
                  0x573DD0, oSkip, rSkip);
    ok &= claimFn(c, "_Z24JPegCompressScreenToFileP8RwCameraPKc",
                  0x573E9C, oToFile, rToFile);
    if (!ok) return;
    using VoidFn = void (*)(void*);
    VoidFn huff[2] = {(VoidFn)oHuff, (VoidFn)rHuff};
    using IntFn = int (*)(void*);
    IntFn consume[2] = {(IntFn)oConsume, (IntFn)rConsume};
    IntFn readM[2] = {(IntFn)oRead, (IntFn)rRead};
    IntFn restart[2] = {(IntFn)oRestart, (IntFn)rRestart};
    using ToBufFn = void (*)(void*, char**, unsigned*);
    ToBufFn toBuf[2] = {(ToBufFn)oToBuf, (ToBufFn)rToBuf};
    using CompFn = void (*)(void*, void*);
    CompFn comp[2] = {(CompFn)oComp, (CompFn)rComp};
    using VramFn = int (*)(void*, char**);
    VramFn vram[2] = {(VramFn)oVram, (VramFn)rVram};
    using SkipFn = void (*)(void*, long);
    SkipFn skip[2] = {(SkipFn)oSkip, (SkipFn)rSkip};
    using ToFileFn = void (*)(void*, const char*);
    ToFileFn toFile[2] = {(ToFileFn)oToFile, (ToFileFn)rToFile};
    Sides sides;
    auto patch = [&](std::initializer_list<const char*> n, void* v,
                     bool ro, bool rr, const char* w) {
        ok &= patchSink(c, sides, oRead, rRead, n, v, ro, rr, w);
    };
    patch({"memcpy"}, (void*)rec_memcpy, true, true, "got memcpy");
    patch({"malloc"}, (void*)rec_malloc, false, false, "got malloc");
    patch({"free"}, (void*)rec_free, false, false, "got free");
    patch({"_Z12RsGrabScreenP8RwCamera"}, (void*)rec_rsGrabScreen,
          true, true, "got RsGrabScreen");
    patch({"_Z14RwImageDestroyP7RwImage"}, (void*)rec_rwImageDestroy,
          true, true, "got RwImageDestroy");
    patch({"_ZN8CFileMgr8OpenFileEPKcS1_"}, (void*)rec_fileOpen, true,
          true, "got OpenFile");
    patch({"_ZN8CFileMgr9CloseFileEy"}, (void*)rec_fileClose, true,
          true, "got CloseFile");
    patch({"_ZN8CFileMgr5WriteEyPci"}, (void*)rec_fileWrite, false,
          false, "got Write");
    patch({"_ZN8CFileMgr4SeekEyii"}, (void*)rec_fileSeek, true, true,
          "got Seek");
    patch({"_Z12RwRasterLockP8RwRasterhi"}, (void*)rec_rasterLock,
          true, true, "got RwRasterLock");
    patch({"_Z14RwRasterUnlockP8RwRaster"}, (void*)rec_rasterUnlock,
          true, true, "got RwRasterUnlock");
    patch({"_Z13RwRGBAToPixelP6RwRGBAi"}, (void*)rec_rgbaToPixel,
          true, true, "got RwRGBAToPixel");
    if (!ok) return;
    GlobalGuard guard;
    GlobalSlot scanline, pDst, frontEnd, tmpBuf, tmpSize, tmpOff;
    ok &= resolveGlobal(c, 0xC87BC0,
                        {"rev__ZL18jpegScanlineBuffer",
                         "rev__ZL13gJPegScanline"},
                        0xA00, "gJPegScanline", scanline, guard);
    ok &= resolveGlobal(c, 0xC55BA0, {"rev_pDst"}, 8, "pDst", pDst,
                        guard);
    ok &= resolveGlobal(c, 0xC1DE40, {"rev_FrontEndMenuManager"},
                        0x80, "FrontEndMenuManager", frontEnd, guard);
    ok &= resolveGlobal(c, 0xC55B90, {"rev_g_tmp_buffer"}, 8,
                        "g_tmp_buffer", tmpBuf, guard);
    ok &= resolveGlobal(c, 0xC55B98, {"rev_g_tmp_buffer_size"}, 4,
                        "g_tmp_buffer_size", tmpSize, guard);
    ok &= resolveGlobal(c, 0xC55B9C, {"rev_g_tmp_buffer_offset"}, 4,
                        "g_tmp_buffer_offset", tmpOff, guard);
    if (!ok) return;
    // start_pass_huff_decoder
    auto huffScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            JpegFab j = makeJpegFab(fab, kJpeg16x8, sizeof kJpeg16x8);
            g_jpegFab = &j;
            // huff tbl valid sederhana: bits[1]=1
            for (int t = 0; t < 4; ++t) {
                unsigned char* dc = (unsigned char*)fab.zeroObj(0x112);
                unsigned char* ac = (unsigned char*)fab.zeroObj(0x112);
                dc[1] = 1; dc[0x11] = 0;
                ac[1] = 1; ac[0x11] = 0;
                at<void*>(j.cinfo, 0xd8 + t * 8) = dc;
                at<void*>(j.cinfo, 0xf8 + t * 8) = ac;
            }
            at<int>(j.cinfo, 0x190) = 2; // comps_in_scan
            at<void*>(j.cinfo, 0x198) = j.comp[0];
            at<void*>(j.cinfo, 0x1a0) = j.comp[1];
            at<int>(j.comp[0], 0x14) = 0;
            at<int>(j.comp[0], 0x18) = 0;
            at<int>(j.comp[1], 0x14) = 1;
            at<int>(j.comp[1], 0x18) = 1;
            at<int>(j.cinfo, 0x1c0) = 2; // blocks_in_MCU
            at<int>(j.cinfo, 0x1c4) = 0;
            at<int>(j.cinfo, 0x1c8) = 1;
            at<int>(j.cinfo, 0x1ec) = kind == 1 ? 1 : 0;
            at<int>(j.cinfo, 0x1f0) = 63;
            at<unsigned>(j.cinfo, 0x15c) = 4;
            fillPattern(j.entropy, 0x130, 6);
            // Batch64: dc/ac_derived_tbls (+0x38..0x78)
            // wajib null agar make_d_derived_tbl alloc;
            // pola fabrikasi di slot itu dipakai sebagai
            // pointer tabel -> crash sig11 kedua sisi.
            std::memset(j.entropy + 0x38, 0, 0x40);
            at<void*>(j.entropy, 0) = (void*)jpegEntropyStart;
            g_jpegArmed = 1;
            int err = 0;
            if (sigsetjmp(g_jpegJmp, 1) == 0) {
                g_pre.mutateMode = 1082;
                g_mutateHook = [&](int) {
                    at<int>(j.cinfo, 0x15c) = 9;
                };
                callClaimVoid([&] { huff[side](j.cinfo); });
            } else {
                err = 1;
            }
            g_jpegArmed = 0;
            out("huff kind=" + num(kind) + " err=" + num(err) +
                " lastDc=" + num(atc<int>(j.entropy, 0x20)) + "/" +
                num(atc<int>(j.entropy, 0x24)) +
                " bitBuf=" + num(atc<int>(j.entropy, 0x18)) +
                " bitsLeft=" + num(atc<int>(j.entropy, 0x1c)) +
                " insuff=" + num(j.entropy[0x10]) +
                " restarts=" + num(atc<int>(j.entropy, 0x30)) +
                " needed=" + num(j.entropy[0x118]) + "/" +
                num(j.entropy[0x119]) +
                " corrected=" + num(j.entropy[0x122]) + "/" +
                num(j.entropy[0x123]) +
                " dcCur=" + ptrTag(atc<void*>(j.entropy, 0x78)) +
                " entHash=" + hashNorm(j.entropy, 0x130));
        };
    };
    if (family == 0)
    for (int k = 0; k < 2; ++k)
            script(c, {"huff kind=" + num(k)}, {},
                   "start_pass_huff_decoder " + num(k), huffScript(k));
    // read_markers / read_restart_marker
    auto readScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            size_t len = sizeof kJpeg16x8;
            if (kind == 1) len = 100;
            if (kind == 2) len = 0;
            static const unsigned char kEoi[] = {0xff, 0xd8, 0xff,
                                                 0xd9};
            const unsigned char* data = kind == 3 ? kEoi : kJpeg16x8;
            if (kind == 3) len = sizeof kEoi;
            JpegFab j = makeJpegFab(fab, data, len);
            g_jpegFab = &j;
            // comp_info array kontigu 4x0x60
            unsigned char* comps =
                (unsigned char*)fab.zeroObj(0x60 * 4);
            at<void*>(j.cinfo, 0x120) = comps;
            g_jpegArmed = 1;
            g_skipMemcpy256 = true;
            g_skipMemcpy128 = true; // batch67 get_dqt
            int r = -99, err = 0;
            if (sigsetjmp(g_jpegJmp, 1) == 0) {
                g_pre.mutateMode = 1083;
                g_mutateHook = [&](int) { j.marker[0x18] ^= 1; };
                r = callClaim([&] { return readM[side](j.cinfo); });
            } else {
                err = 1;
            }
            g_jpegArmed = 0;
            g_skipMemcpy256 = false;
            g_skipMemcpy128 = false;
            // Batch67: tail SEBELUM baris utama agar
            // firstFail menunjukkan field ekor yang beda
            // (batch66 tail sesudah utama tak terlihat).
            out("readm-tail kind=" + num(kind) +
                " unread=" + num(atc<int>(j.cinfo, 0x1fc)) +
                " sawSOI=" + num(j.marker[0x18]) +
                " sawSOF=" + num(j.marker[0x19]) +
                " nextRestart=" + num(atc<int>(j.marker, 0x1c)) +
                " srcAvail=" +
                num((long long)atc<size_t>(j.src, 8)) +
                " srcOff=" +
                num((long long)(atc<unsigned char*>(j.src, 0) -
                                j.stream)) +
                " cinfoHash=" + hashNorm(j.cinfo, 0x258) +
                " markerHash=" + hashNorm(j.marker, 0x108));
            out("readm kind=" + num(kind) + " rc=" + num(r) +
                " err=" + num(err) + " " + jpegSnap(j));
        };
    };
    if (family == 1)
    for (int k = 0; k < 4; ++k)
            script(c, {"readm kind=" + num(k)}, {},
               "read_markers " + num(k), readScript(k));
    auto restartScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            static const unsigned char kRst[] = {0xff, 0xd0, 0x11,
                                                 0x22};
            static const unsigned char kOther[] = {0xff, 0xc0, 0x11};
            const unsigned char* data = kind ? kOther : kRst;
            size_t len = kind ? sizeof kOther : sizeof kRst;
            JpegFab j = makeJpegFab(fab, data, len);
            g_jpegFab = &j;
            at<int>(j.marker, 0x1c) = 0; // next_restart_num
            g_jpegArmed = 1;
            int r = -99, err = 0;
            if (sigsetjmp(g_jpegJmp, 1) == 0) {
                g_pre.mutateMode = 1085;
                g_mutateHook = [&](int) { at<int>(j.marker, 0x1c) = 5; };
                r = callClaim([&] { return restart[side](j.cinfo); });
            } else {
                err = 1;
            }
            g_jpegArmed = 0;
            out("restart kind=" + num(kind) + " rc=" + num(r) +
                " err=" + num(err) + " " + jpegSnap(j));
        };
    };
    if (family == 2)
    for (int k = 0; k < 2; ++k)
            script(c, {"restart kind=" + num(k)}, {},
               "read_restart_marker " + num(k), restartScript(k));
    // consume_markers
    auto consumeScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            JpegFab j = makeJpegFab(fab, kJpeg16x8, sizeof kJpeg16x8);
            g_jpegFab = &j;
            unsigned char* comps =
                (unsigned char*)fab.zeroObj(0x60 * 4);
            for (int i = 0; i < 4; ++i) {
                unsigned char* cp = comps + i * 0x60;
                at<int>(cp, 0) = i + 1;
                at<int>(cp, 4) = i;
                at<int>(cp, 8) = i == 0 ? 2 : 1;
                at<int>(cp, 0xc) = i == 0 ? 2 : 1;
                at<int>(cp, 0x10) = 0; // quant_tbl_no
                at<int>(cp, 0x14) = 0;
                at<int>(cp, 0x18) = 0;
                at<int>(cp, 0x24) = 8;
                at<int>(cp, 0x30) = 1;
            }
            at<void*>(j.cinfo, 0x120) = comps;
            at<unsigned>(j.cinfo, 0x30) = 16;
            at<unsigned>(j.cinfo, 0x34) = 8;
            at<int>(j.cinfo, 0x38) = 3;
            at<int>(j.cinfo, 0x118) = 8;
            at<int>(j.cinfo, 0x190) = 3;
            for (int i = 0; i < 3; ++i)
                at<void*>(j.cinfo, 0x198 + i * 8) = comps + i * 0x60;
            unsigned char* quant =
                (unsigned char*)fab.zeroObj(0x80);
            at<void*>(j.cinfo, 0xb8) = quant;
            // inputctl: consume_input@0 has_multiple@8? layout
            // pub {consume,reset,start,finish,has_multiple,
            // eoi} + inheaders@40 (L10 my_input_controller)
            at<int>(j.inputctl, 0x28) = kind == 1 ? 0 : 1;
            j.marker[0x19] = 1; // saw_SOF
            g_readMarkersRet = kind == 0 ? 1 : kind == 1 ? 1
                               : kind == 2 ? 2
                                           : 0;
            if (kind == 2) at<int>(j.inputctl, 0x28) = 0;
            g_jpegArmed = 1;
            int r = -99, err = 0;
            if (sigsetjmp(g_jpegJmp, 1) == 0) {
                g_pre.mutateMode = 1087;
                g_mutateHook = [&](int) {
                    at<unsigned>(j.cinfo, 0x30) = 32;
                };
                r = callClaim([&] { return consume[side](j.cinfo); });
            } else {
                err = 1;
            }
            g_jpegArmed = 0;
            out("consume kind=" + num(kind) + " rc=" + num(r) +
                " err=" + num(err) +
                " inheaders=" + num(atc<int>(j.inputctl, 0x28)) +
                " " + jpegSnap(j));
        };
    };
    if (family == 3)
    for (int k = 0; k < 4; ++k)
            script(c, {"consume kind=" + num(k),
                   "marker.read_markers"},
               {}, "consume_markers " + num(k), consumeScript(k));
    // JPegCompressScreen / ToBuffer / ToFile / HDSkip / Vram
    auto makeImage = [&](Fab& fab) {
        unsigned char* img = (unsigned char*)fab.zeroObj(0x28);
        unsigned char* px = fab.bytes(16 * 8 * 4, true);
        for (int i = 0; i < 16 * 8 * 4; ++i)
            px[i] = (unsigned char)(i * 7 + 3);
        at<int>(img, 4) = 16;
        at<int>(img, 8) = 8;
        at<int>(img, 0xc) = 32;
        at<int>(img, 0x10) = 64;
        at<void*>(img, 0x18) = px;
        g_ss.imageFab = img;
        return img;
    };
    auto compScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            makeImage(fab);
            unsigned char* cam = (unsigned char*)fab.zeroObj(0x40);
            unsigned char* dest = (unsigned char*)fab.zeroObj(0x28);
            unsigned char* outBuf = fab.bytes(65536, true);
            struct DestState {
                unsigned char* buf;
                size_t len;
            };
            static DestState ds;
            ds = {outBuf, 0};
            auto initDest = [](void* cinfo) {
                unsigned char* d = atc<unsigned char*>(cinfo, 0x28);
                at<unsigned char*>(d, 0) = ds.buf + ds.len;
                at<size_t>(d, 8) = 65536 - ds.len;
                recOut("dest.init");
            };
            auto emptyDest = [](void* cinfo) -> int {
                unsigned char* d = atc<unsigned char*>(cinfo, 0x28);
                ds.len = atc<unsigned char*>(d, 0) - ds.buf;
                at<size_t>(d, 8) = 65536 - ds.len;
                recOut("dest.empty(len=" + num((long long)ds.len) +
                       ")");
                tryMutate({1090});
                return 1;
            };
            auto termDest = [](void* cinfo) {
                unsigned char* d = atc<unsigned char*>(cinfo, 0x28);
                ds.len = atc<unsigned char*>(d, 0) - ds.buf;
                recOut("dest.term(len=" + num((long long)ds.len) +
                       ")");
            };
            at<void*>(dest, 0x10) = (void*)+initDest;
            at<void*>(dest, 0x18) = (void*)+emptyDest;
            at<void*>(dest, 0x20) = (void*)+termDest;
            g_pre.mutateMode = 1010;
            g_mutateHook = [&](int) {
                at<int>((unsigned char*)g_ss.imageFab, 4) = 8;
            };
            g_skipMemcpy8 = true; // batch66, lihat rec_memcpy
            if (kind == 0) {
                callClaimVoid([&] { comp[side](cam, dest); });
                // Batch67: head48 (DQT/SOF) di baris yang
                // sama agar firstFail membedakan quality/
                // dimensi/sampling vs entropi FDCT.
                std::string head;
                for (int i = 0; i < 48 && i < (int)ds.len; ++i)
                    head += hex32(outBuf[i]).substr(6) + ",";
                out("comp kind=0 len=" + num((long long)ds.len) +
                    " head=" + head +
                    " hash=" + hashBytes(outBuf, ds.len) +
                    " soi=" + num(outBuf[0]) + "," + num(outBuf[1]) +
                    " eoi=" + num(outBuf[ds.len - 2]) + "," +
                    num(outBuf[ds.len - 1]));
            } else if (kind == 1) {
                char* bufPtr = (char*)outBuf;
                unsigned size = 65536;
                callClaimVoid(
                    [&] { toBuf[side](cam, &bufPtr, &size); });
                out("comp kind=1 size=" + num(size) +
                    " hash=" + hashBytes(outBuf, 4096));
            } else {
                g_ss.openFileRet = 7;
                callClaimVoid(
                    [&] { toFile[side](cam, "fab.jpg"); });
                // HDSkip daun PLT Seek
                unsigned char* cinfo =
                    (unsigned char*)fab.zeroObj(0x258);
                callClaimVoid([&] { skip[side](cinfo, 1234); });
                out("comp kind=2 done");
            }
            g_skipMemcpy8 = false;
        };
    };
    if (family >= 4 && family <= 6)
            script(c, {"comp kind=" + num(family - 4),
                       "RsGrabScreen("}, {},
               "JPegCompress* " + num(family - 4),
               compScript(family - 4));
    auto vramScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            fillPattern((unsigned char*)scanline.p[side], 0xA00, 31);
            pDst.v<void*>(side) = nullptr;
            unsigned char* raster =
                (unsigned char*)fab.zeroObj(0x40);
            raster[0x2e] = 0x02;
            g_ss.rasterBuf = fab.bytes(512 * 8 * 4, true);
            unsigned char* gallery = fab.bytes(0x32000, true);
            std::memcpy(gallery, kJpeg16x8, sizeof kJpeg16x8);
            std::memset(frontEnd.p[side], 0, 0x80);
            at<void*>((unsigned char*)frontEnd.p[side], 0x60) =
                gallery;
            char* bufPtr = (char*)gallery;
            g_pre.mutateMode = 1016;
            g_mutateHook = [&](int) { raster[0x2e] ^= 1; };
            g_skipMemcpy256 = true; // batch66 get_dht, rec_memcpy
            g_skipMemcpy128 = true; // batch67 get_dqt quantval128
            int r = callClaim([&] {
                return vram[side](raster,
                                  kind ? &bufPtr : nullptr);
            });
            g_skipMemcpy256 = false;
            g_skipMemcpy128 = false;
            out("vram kind=" + num(kind) + " rc=" + num(r) +
                " bufHash=" + hashBytes(g_ss.rasterBuf, 4096) +
                " scanHash=" +
                hashBytes((unsigned char*)scanline.p[side], 0xA00));
        };
    };
    if (family >= 7)
            script(c, {"vram kind=" + num(family - 7)}, {},
               "JPegDecompressToVramFromBuffer " +
                   num(family - 7),
               vramScript(family - 7));
}

} // namespace batch5lib

// Batch64: split per-simbol; case gabungan lama
// dipensiunkan agar satu simbol gagal tidak memveto
// simbol lain yang sudah cocok (veto apply_verified).
DT_TEST(batch5, case_batch5_gz_chk, "check_header") {
    batch5lib::case_batch5_gz(c, 0);
}
DT_TEST(batch5, case_batch5_gz_des, "destroy") {
    batch5lib::case_batch5_gz(c, 1);
}
DT_TEST(batch5, case_batch5_decode, "decode_the_frame") {
    batch5lib::case_batch5_decode(c);
}
DT_TEST(batch5, case_batch5_alc_clean, "alc_cleanup") {
    batch5lib::case_batch5_alc(c, 0);
}
DT_TEST(batch5, case_batch5_alc_deinit, "alc_deinit") {
    batch5lib::case_batch5_alc(c, 1);
}
DT_TEST(batch5, case_batch5_alc_ctx, "ReleaseContext",
        "VerifyContext") {
    batch5lib::case_batch5_alc(c, 2);
}
DT_TEST(batch5, case_batch5_echo0, "EchoUpdate") {
    batch5lib::case_batch5_echo(c, 0);
}
DT_TEST(batch5, case_batch5_echo1, "EchoUpdate") {
    batch5lib::case_batch5_echo(c, 1);
}
DT_TEST(batch5, case_batch5_echo2, "EchoUpdate") {
    batch5lib::case_batch5_echo(c, 2);
}
DT_TEST(batch5, case_batch5_echo3, "EchoUpdate") {
    batch5lib::case_batch5_echo(c, 3);
}
DT_TEST(batch5, case_batch5_echo4, "EchoUpdate") {
    batch5lib::case_batch5_echo(c, 4);
}
DT_TEST(batch5, case_batch5_echo5, "EchoUpdate") {
    batch5lib::case_batch5_echo(c, 5);
}
DT_TEST(batch5, case_batch5_echo6, "EchoUpdate") {
    batch5lib::case_batch5_echo(c, 6);
}
DT_TEST(batch5, case_batch5_echo7, "EchoUpdate") {
    batch5lib::case_batch5_echo(c, 7);
}
DT_TEST(batch5, case_batch5_backend, "alc_audiotrack_deinit",
        "SetRTPriority", "MOB_ConfigValueStr_KeyStr",
        "null_start_playback") {
    batch5lib::case_batch5_backend(c);
}
DT_TEST(batch5, case_batch5_opensl, "opensl_open_playback",
        "opensl_reset_playback", "opensl_start_playback") {
    batch5lib::case_batch5_opensl(c);
}
DT_TEST(batch5, case_batch5_osnv_egl,
        "_Z21NVEventEGLMakeCurrentv",
        "_Z23NVEventEGLUnmakeCurrentv",
        "_Z21NVEventEGLSwapBuffersv", "_Z14NVEventEGLInitv",
        "_Z21NVEventGetOrientationv") {
    batch5lib::case_batch5_osnv(c, 0);
}
DT_TEST(batch5, case_batch5_osnv_misc,
        "_Z25NVEventReleaseTextureDataPvPh",
        "_Z17android_sigactioniP7siginfoPv", "_Z9NvAPKSizePv",
        "_Z10NvAPKClosePv", "_ZL16TexelToColor8888Pv",
        "Java_com_wardrumstudios_utils_WarMedia_NativeNotifyNetworkChange") {
    batch5lib::case_batch5_osnv(c, 1);
}
DT_TEST(batch5, case_batch5_osnv_dbg, "_Z13OS_DebugBreakv") {
    batch5lib::case_batch5_osnv(c, 2);
}
DT_TEST(batch5, case_batch5_caps,
        "_Z23nvGetSystemCapabilitiesP10_NvSysCapsb") {
    batch5lib::case_batch5_system(c, 0);
}
DT_TEST(batch5, case_batch5_and, "_Z20AND_SystemInitializev") {
    batch5lib::case_batch5_system(c, 1);
}
DT_TEST(batch5, case_batch5_menu, "_ZN10MenuScreen6OnBackEv",
        "_ZN10FlowScreen6OnBackEv") {
    batch5lib::case_batch5_menu(c);
}
DT_TEST(batch5, case_batch5_jpeg_huff,
        "_ZL23start_pass_huff_decoderP22jpeg_decompress_struct") {
    batch5lib::case_batch5_jpeg(c, 0);
}
DT_TEST(batch5, case_batch5_jpeg_read,
        "_ZL12read_markersP22jpeg_decompress_struct") {
    batch5lib::case_batch5_jpeg(c, 1);
}
DT_TEST(batch5, case_batch5_jpeg_restart,
        "_ZL19read_restart_markerP22jpeg_decompress_struct") {
    batch5lib::case_batch5_jpeg(c, 2);
}
DT_TEST(batch5, case_batch5_jpeg_consume,
        "_ZL15consume_markersP22jpeg_decompress_struct") {
    batch5lib::case_batch5_jpeg(c, 3);
}
DT_TEST(batch5, case_batch5_jpeg_comp0,
        "_Z18JPegCompressScreenP8RwCameraR20jpeg_destination_mgr") {
    batch5lib::case_batch5_jpeg(c, 4);
}
DT_TEST(batch5, case_batch5_jpeg_comp1,
        "_Z26JPegCompressScreenToBufferP8RwCameraPPcPj") {
    batch5lib::case_batch5_jpeg(c, 5);
}
DT_TEST(batch5, case_batch5_jpeg_comp2,
        "_Z24JPegCompressScreenToFileP8RwCameraPKc",
        "_Z15HDSkipInputDataP22jpeg_decompress_structl") {
    batch5lib::case_batch5_jpeg(c, 6);
}
DT_TEST(batch5, case_batch5_jpeg_vram0,
        "_Z30JPegDecompressToVramFromBufferP8RwRasterPPc") {
    batch5lib::case_batch5_jpeg(c, 7);
}
DT_TEST(batch5, case_batch5_jpeg_vram1,
        "_Z30JPegDecompressToVramFromBufferP8RwRasterPPc") {
    batch5lib::case_batch5_jpeg(c, 8);
}
