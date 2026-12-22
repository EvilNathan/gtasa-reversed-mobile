// Differential A/B batch2 Library/CRT: 41 simbol,
// 24192 byte, 7 case. Slice eksklusif subsystem
// Library/CRT, HEAD awal 3bdd362, verified awal
// 12636/18265, ADB offline. Audit ledger +
// regex DT_TEST gen_includes.py +
// status-overrides.csv saat file ditulis:
// Library/CRT reversed belum terklaim regex
// 139 baris / 142584 byte; sesudah file ini
// 98 baris / 118392 byte. Tiap simbol di bawah
// tepat 1 baris ledger, status reversed, belum
// terklaim regex, ditulis 1 literal utuh.
//
// Trio jpeg_fdct_float 444 /
// jpeg_make_c_derived_tbl 644 /
// NvCreateTextureFromHHDDSImage 432: sudah
// dilatih case tak-terlihat regex batch lama
// (jpeg_huffman_dct_helpers, w77_nv_texture,
// konkatenasi literal mematahkan regex).
// Dinilai jujur: skrip di sini substantif dan
// independen (blok float mutasi/reentransi,
// tabel DC/AC + error duplikat, DDS 2D/cube/
// mip/error GL), jadi diklaim dengan literal
// terlihat; bukan klaim paksa.
//
// Sudut baru batch2 (pengungkapan eksplisit):
// direct-bl ke callee verified/terklaim jalan
// ASLI kedua sisi dan TIDAK diklaim di sini:
// VerifyContext (reversed, ditolak sebagai
// klaim batch1), ALCdevice/ALCcontext_DecRef,
// GetContextRef, LookupUIntMapKey,
// SetSourceState, ThunkInit, ReleaseThreadCtx
// (identitas), NVThreadGetCurrentJNIEnv,
// NVEventInsertNewest, LoadTextureFromDDSData
// (inline), default_init, bc_add,
// INT123_frame_output_format,
// INT123_synth_ntom_set_step,
// INT123_set_synth_functions, INT123_do_rva,
// INT123_read_frame (reversed belum terklaim,
// hanya jalur EOF head_read=0), LateReverb,
// ComputeAngleGains di dalam ReverbUpdate,
// png_safe_execute, png_image_write_init,
// png_image_read_init, png_image_memory_read,
// png_set_write_fn/IHDR, png_write_info/end,
// png_image_free, uncompress (oracle IDAT).
// Sink seberang direkam GOT/callback dan tidak
// diklaim: malloc/calloc/realloc/free/strdup,
// memcpy/memset, getenv/strcasecmp/strtol,
// pthread_once/key_create/getspecific/
// setspecific/mutex_lock/unlock/destroy/
// cond_broadcast/destroy/join, raise,
// __assert2 (expr saja), __android_log_print
// (format ter-render), open/fopen/fclose/
// fflush/ferror/remove/fprintf/fwrite/
// strerror, sigemptyset/sigaction, GL
// glGetError/glGenTextures/glBindTexture/
// glCompressedTexImage2D/glTexImage2D/
// glTexParameterf, AAssetManager_fromJava/
// open, AAsset_getLength/getRemainingLength/
// read, cosf/sinf/powf/log10f/atan2f (hasil
// math asli). mpg123 skrip QUIET: teks pesan
// fprintf error tidak dibandingkan.
// alcCaptureOpenDevice TIDAK diklaim: layout
// Backend orig inline 0x90 (Funcs di +0x20,
// OpenCapture di Funcs+0x28, disasm 0x2fec90)
// vs model rev pointer+funcs/OpenCapture
// +0x10, plus nama-normalisasi/malloc-guard/
// defaults beda -- divergensi model terlalu
// dalam untuk batch ini, tidak dipaksa.
//
// Kelompok:
// 1 batch2_trio (3) di atas.
// 2 batch2_alc (7): alc_init, alcSetThread-
//   Context, alcGetDeviceReferenceCount,
//   alcCaptureClose/Start/Stop/Samples;
//   fabrikasi device/backend/funcs perekam,
//   global DeviceList/GlobalContext/
//   LocalContext/ListLock/LastNullDeviceError/
//   CaptureBackend/ConeScale/ZScale/LogLevel/
//   TrapALError/Thunk*/LogFile di-seed in-place.
// 3 batch2_alsource (5): Playv/Pausev/Stopv/
//   Rewindv/UnqueueBuffers; fabrikasi ctx/
//   device/source/queue simetris.
// 4 batch2_nv (9): jniNvAPKInit, NvAPKInit,
//   NVEventLoadFile, NVEventGetTextureData,
//   NVEventKeyEvent, NVEventCleanup,
//   NVEventQuitAndWait, JNI_OnLoad,
//   NVThreadSpawnProc; env/vm fabrikasi slot
//   JNI, global thiz/queue/keyMapping/dst
//   di-seed in-place.
// 5 batch2_mpg123 (6): INT123_open_stream,
//   stream_seek_frame, INT123_decode_update,
//   do_the_seek, buffered_fullread,
//   icy_fullread; handle/reader fabrikasi,
//   fdread/fullread/skip/tell/head_read
//   callback perekam.
// 6 batch2_dsp (4): ComputeAngleGains,
//   aluInitPanning, ReverbUpdate,
//   EAXVerbProcess; device/state/props
//   fabrikasi, math GOT-recorder.
// 7 batch2_png (7): png_image_write_memory,
//   png_image_write_main, png_image_write_to_
//   file, png_write_image_16bit/8bit,
//   png_image_begin_read_from_file,
//   png_image_read_header. PNG dibandingkan
//   per chunk + IDAT ter-inflate (byte IDAT
//   mentah tidak dihash: zlib orig 1.1.3 vs
//   delegasi platform rev boleh beda).
//
// Oracle tiap skrip: log perekam persis sama
// kedua sisi (argumen ternormalisasi tag
// fabrikasi/heap/identitas fungsi/global,
// bukan alamat mentah) + snapshot state
// ternormalisasi + model-check substring wajib
// hadir/absen. Float diringkas kuantisasi
// 1e-5 + sum/min/max/ujung (toleransi ala
// NearF, bukan bit-exact). Setup gagal
// eksplisit bila fn orig bukan base+alamat
// ledger, fn rev hilang, slot GOT sink yang
// disyaratkan tidak ada, atau global rev
// tidak ditemukan. Global di-seed in-place
// dan dipulihkan utuh. Mutasi perekam
// eksplisit sekali per skrip di sink pemilik
// mode; hasil sink ditangkap sebelum mutasi;
// reentransi menyimpan/memulihkan flag
// g_inClaim agar sink luar tetap terekam.
//
// Fix source terbukti disasm ab39a4ce:
// (1) alcCaptureCloseDevice 0x2ff0c0: cari
// DeviceList di bawah ListLock tanpa IncRef,
// unlink di lock sama, unlock, DecRef sekali,
// CloseCapture tidak dipanggil. Fix L32Alc.cpp.
// Host test_lib_l32_openal saat ini segfault
// juga di HEAD (multiple-definition storage),
// jadi hanya cek kompilasi objek untuk fix ini.
// (2)
// ReverbUpdate 0x3043b4 jalur EAX, call
// ComputeAngleGains 0x3049ec + tail 0x304a5c:
// s0=atan2f(px,pz) (bl atan2f 0x3049c8),
// s1=pi*(1-sqrt(px^2+pz^2)) (fmsub 0x3049e0,
// pi dari 0x70c190), s2=gain. Deklarasi lama
// L37 4-arg (gain,angle) + angle=pi-atan2
// menggeser ketiganya. Fix L37AlBackends.h/
// .cpp ke (angle,elevation,gain) + stub host
// test_lib_l37_openal diperbarui, lulus host.
//
// Divergensi/jalur unchecked yang dinyatakan:
// alc_init ListLock orig InitializeCritical-
// Section vs rev shortcut statis (mutex lock/
// unlock perekam tetap simetris di jalur
// lain); aluInitPanning config-override
// parse unchecked (skrip layout type capture
// melewati config kedua sisi; stub rev
// L38ConfigLayoutValue tidak dipanggil),
// type di-seed +0 (rev) dan +8 (orig);
// NVEventKeyEvent keyCode negatif tidak
// diskrip (rev indeks s_keyMapping tanpa cek
// bawah); NVEventCleanup env null tidak
// diskrip (quirk deref lanjut); stream_seek_
// frame loop read_frame hanya EOF;
// png file path eksternal app, kegagalan
// tulis simetris tetap terlog rc/pesan dan
// model-check menuntut chunk terbaca untuk
// skrip sukses.
//
// Ditolak tetap ditolak (batch1): NvAPKSize/
// Close, HDSkipInputData, JPegCompress*/
// DecompressToVram, Verify/ReleaseContext
// sebagai klaim, MOB_ConfigValueStr,
// android_sigaction, load_file,
// TexelToColor8888, Flow/Menu OnBack,
// OS_DebugBreak, NativeNotifyNetworkChange,
// AND_SystemInitialize, nvGetSystemCapab.,
// NVEventEGL*/GetOrientation/ReleaseTexture,
// read_restart_marker, start_pass_huff_
// decoder, read_markers, alc_cleanup/
// SetRTPriority/opensl_*, EchoUpdate,
// null_start_playback, alc_deinit,
// decode_the_frame, consume_markers; zlib
// deflate/trees layout rev tidak kompatibel
// + delegasi platform; global ctor Frontend/
// Camera + array_dtor duplikat; badan besar
// orkestrasi/state-hidup (NVEventJNIInit,
// NVEventAppMain, alcOpenDevice,
// alc_initconfig, aluMixData, GetHrtf,
// MixSource, CalcSourceParams, mpg123 layer
// besar/get_next_frame/INT123_read_frame
// sebagai klaim, png_image_read_colormap,
// png read direct/colormapped, dst).
//
// BELUM TERBUKTI: file ini belum jalan di
// perangkat (ADB offline); verified tidak
// naik karena file ditulis. Integrator regen
// cases.inc/ledger.inc, build APK, run, lalu
// apply_verified hanya untuk yang lulus.
// Bukti disasm dari libGTASA.so ab39a4ce di
// samptest (hanya dibaca); hash terkunci
// 12527bfd di docs/TARGET.md BELUM TERBUKTI
// untuk rincian slot.
#include "../framework.h"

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

namespace batch2lib {

// ---------------------------------------------------------- arena/fab
constexpr size_t kArenaSize = 0x100000;
constexpr size_t kHeapSize = 0x40000;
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
    const char* envVal[4] = {};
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
void* rec_malloc(size_t n) {
    if (!recActive()) {
        // _Znwm/_Znam juga dipasang ke rec_malloc (case nv);
        // operator new asli jadi fallback allocator adapter.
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
    recOut("free(" + ptrTag(p) + ")");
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
    // Batch48: srcHash ternormalisasi pointer (hashNorm) --
    // tabel JNINativeMethod JNI_OnLoad berisi pointer
    // name/sig/fnPtr DSO masing-masing, hash mentah selalu
    // beda; isi semantiknya dilog jniRegisterNatives.
    recOut("memcpy(dst=" + ptrTag(dst) + ",src=" + ptrTag(src) +
           ",n=" + num((long long)n) + ",srcHash=" +
           hashNorm(src, n) +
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
    int idx = g_cnt.cb++;
    const char* r = g_pre.envVal[idx < 4 ? idx : 3];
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

void* rec_fopen(const char* path, const char* mode) {
    if (!recActive())
        if (void* real = realFor("fopen"))
            return reinterpret_cast<
                decltype(&rec_fopen)>(real)(path, mode);
    RecGuard recGuard;
    void* r = std::fopen(path, mode);
    recOut("fopen(path=" + strTag(path) + ",mode=" + strTag(mode) +
           ")=" + (r ? std::string("FILE") : std::string("NULL")));
    tryMutate({1310});
    return r;
}
int rec_fclose(void* f) {
    if (!recActive())
        if (void* real = realFor("fclose"))
            return reinterpret_cast<
                decltype(&rec_fclose)>(real)(f);
    RecGuard recGuard;
    int r = f ? std::fclose(static_cast<FILE*>(f)) : -1;
    recOut("fclose()=" + num(r));
    tryMutate({1311});
    return r;
}
int rec_fflush(void* f) {
    if (!recActive())
        if (void* real = realFor("fflush"))
            return reinterpret_cast<
                decltype(&rec_fflush)>(real)(f);
    RecGuard recGuard;
    int r = std::fflush(static_cast<FILE*>(f));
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
    int r = f ? std::ferror(static_cast<FILE*>(f)) : 0;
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
void case_batch2_trio(dt::Ctx& c) {
    void *oFdct, *rFdct, *oTbl, *rTbl, *oTex, *rTex;
    bool ok = true;
    ok &= claimFn(c, "_Z15jpeg_fdct_floatPf", 0x571C68, oFdct, rFdct);
    ok &= claimFn(c,
                  "_Z23jpeg_make_c_derived_tblP20jpeg_compress_structhiPP13c_derived_tbl",
                  0x564834, oTbl, rTbl);
    ok &= claimFn(c,
                  "_Z29NvCreateTextureFromHHDDSImageRK12NVHHDDSImagehPiS2_PhS3_",
                  0x32BF68, oTex, rTex);
    if (!ok) return;
    using FdctFn = void (*)(float*);
    using TblFn = void (*)(void*, unsigned char, int, void**);
    using TexFn = unsigned (*)(const void*, unsigned char, int*,
                               int*, unsigned char*, unsigned char*);
    FdctFn fdct[2] = {(FdctFn)oFdct, (FdctFn)rFdct};
    TblFn tbl[2] = {(TblFn)oTbl, (TblFn)rTbl};
    TexFn tex[2] = {(TexFn)oTex, (TexFn)rTex};
    Sides sides;
    ok &= patchSink(c, sides, oTex, rTex, {"glGetError"},
                    (void*)rec_glGetError, true, true, "got glGetError");
    ok &= patchSink(c, sides, oTex, rTex, {"glGenTextures"},
                    (void*)rec_glGenTextures, true, true,
                    "got glGenTextures");
    ok &= patchSink(c, sides, oTex, rTex, {"glBindTexture"},
                    (void*)rec_glBindTexture, true, true,
                    "got glBindTexture");
    ok &= patchSink(c, sides, oTex, rTex, {"glCompressedTexImage2D"},
                    (void*)rec_glCompressedTexImage2D, true, true,
                    "got glCompressedTexImage2D");
    ok &= patchSink(c, sides, oTex, rTex, {"glTexImage2D"},
                    (void*)rec_glTexImage2D, true, true,
                    "got glTexImage2D");
    ok &= patchSink(c, sides, oTex, rTex, {"glTexParameterf"},
                    (void*)rec_glTexParameterf, true, true,
                    "got glTexParameterf");
    // NVLogError function-pointer global: seed perekam in-place.
    GlobalGuard guard;
    GlobalSlot gNvLog;
    // nm ab39a4ce: NVLogError dicari via revNamed pasangan;
    // alamat orig dari ledger global tidak ada, jadi resolusi
    // orig lewat origFn nama polos.
    void* oNvLog = c.origFn("NVLogError");
    void* rNvLog = c.revNamedFn("rev_NVLogError");
    c.check(oNvLog && rNvLog, "global NVLogError");
    if (!oNvLog || !rNvLog) return;
    gNvLog.p[0] = oNvLog;
    gNvLog.p[1] = rNvLog;
    gNvLog.size = 8;
    gNvLog.save();
    guard.slots.push_back(&gNvLog);
    registerNamed(oNvLog, rNvLog, "NVLogError");
    static void (*nvLogRec)(const char*, const char*) =
        [](const char* a, const char* b) {
            recOut("NVLogError(" + strTag(a) + "," + strTag(b) + ")");
            tryMutate({977});
        };
    for (int s = 0; s < 2; ++s)
        *static_cast<void**>(gNvLog.p[s]) = (void*)nvLogRec;
    if (!ok) return;

    // --- jpeg_fdct_float: pure in-place
    auto fdctScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            float* blk = fab.obj<float>(64);
            for (int i = 0; i < 64; ++i) {
                if (kind == 0) blk[i] = 0.0f;
                else if (kind == 1) blk[i] = 128.0f;
                else if (kind == 2) blk[i] = (float)(i - 32);
                else blk[i] = (float)(((i * 37 + 11) % 255) - 127) *
                              0.5f;
            }
            out("fdct in " + floatDump(blk, 64));
            callClaimVoid([&] { fdct[side](blk); });
            out("fdct out " + floatDump(blk, 64));
            // reentransi: panggilan bersarang blok lain
            float* blk2 = fab.obj<float>(64);
            for (int i = 0; i < 64; ++i) blk2[i] = blk[i] * 0.25f;
            callClaimVoid([&] { fdct[side](blk2); });
            out("fdct reentrant " + floatDump(blk2, 64));
        };
    };
    script(c, {"fdct out"}, {}, "trio fdct zero", fdctScript(0));
    script(c, {"fdct out"}, {}, "trio fdct const", fdctScript(1));
    script(c, {"fdct out"}, {}, "trio fdct ramp", fdctScript(2));
    script(c, {"fdct out", "fdct reentrant"}, {},
           "trio fdct pseudo", fdctScript(3));

    // --- jpeg_make_c_derived_tbl
    // Annex K luminance DC/AC (bits[17], huffval).
    static const unsigned char kDcBits[17] = {
        0, 0, 1, 5, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0};
    static const unsigned char kDcVal[12] = {0, 1, 2, 3, 4, 5,
                                             6, 7, 8, 9, 10, 11};
    static const unsigned char kAcBits[17] = {
        0, 0, 2, 1, 3, 3, 2, 4, 3, 5, 5, 4, 4, 0, 0, 1, 0x7d};
    auto tblScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            unsigned char* cinfo = fab.bytes(0x200, true);
            unsigned char* err = fab.bytes(0xa8, true);
            unsigned char* mem = fab.bytes(0x68, true);
            at<void*>(cinfo, 0x00) = err;
            at<void*>(cinfo, 0x08) = mem;
            static void (*errExit)(void*) = [](void* ci) {
                unsigned char* e = at<unsigned char*>((void*)ci, 0);
                recOut("error_exit(msg=" +
                       num(atc<int>(e, 0x28)) + ",parm=" +
                       num(atc<int>(e, 0x2c)) + ")");
                tryMutate({978, 979});
            };
            at<void*>(err, 0x00) = (void*)errExit;
            static void* (*allocSmall)(void*, int, size_t) =
                [](void* ci, int pool, size_t n) -> void* {
                void* r = heapAlloc(n);
                if (r) std::memset(r, 0xA5, n);
                recOut("alloc_small(ci=" + ptrTag(ci) +
                       ",pool=" + num(pool) +
                       ",n=" + num((long long)n) + ")=" + ptrTag(r));
                tryMutate({980});
                return r;
            };
            at<void*>(mem, 0x00) = (void*)allocSmall;
            unsigned char* htbl = fab.bytes(0x112, true);
            bool isDC = kind != 1;
            if (isDC) {
                std::memcpy(htbl, kDcBits, 17);
                std::memcpy(htbl + 0x11, kDcVal, 12);
                if (kind == 2) htbl[0x11 + 1] = 0; // duplikat simbol
                if (kind == 3) htbl[0x11] = 200;   // > maxsymbol DC
            } else {
                std::memcpy(htbl, kAcBits, 17);
                for (int i = 0; i < 162; ++i)
                    htbl[0x11 + i] = (unsigned char)i;
            }
            int tblno = kind == 4 ? 3 : 0;
            at<void*>(cinfo, (isDC ? 0x80 : 0xa0) + tblno * 8) = htbl;
            void* dtbl = nullptr;
            if (kind == 4) { // dtbl sudah ada: tanpa alloc
                dtbl = fab.bytes(0x500, true);
                std::memset(dtbl, 0x5A, 0x500);
            }
            void* pdtbl = dtbl;
            callClaimVoid(
                [&] { tbl[side](cinfo, isDC ? 1 : 0, tblno, &pdtbl); });
            out("tbl pdtbl=" + ptrTag(pdtbl) + " hash=" +
                (pdtbl ? hashNorm(pdtbl, 0x500) : std::string("-")) +
                " msg=" + num(atc<int>(err, 0x28)));
            if (pdtbl) {
                out("tbl ehufco " +
                    hashBytes((unsigned char*)pdtbl, 0x400) +
                    " ehufsi " +
                    hashBytes((unsigned char*)pdtbl + 0x400, 256));
            }
        };
    };
    script(c, {"alloc_small", "tbl ehufco"}, {"error_exit"},
           "trio tbl dc", tblScript(0));
    script(c, {"alloc_small", "tbl ehufco"}, {"error_exit"},
           "trio tbl ac", tblScript(1));
    script(c, {"error_exit(msg=8"}, {}, "trio tbl dup",
           tblScript(2));
    script(c, {"error_exit(msg=8"}, {}, "trio tbl symbol>15",
           tblScript(3));
    script(c, {"tbl ehufco"}, {"alloc_small", "error_exit"},
           "trio tbl existing", tblScript(4));

    // --- NvCreateTextureFromHHDDSImage
    auto texScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            unsigned char* img = fab.bytes(0x7b0, true);
            at<int>(img, 0x00) = 64;  // width
            at<int>(img, 0x04) = 32;  // height
            at<int>(img, 0x08) = 4;   // components
            at<int>(img, 0x0c) = 0x1401; // componentFormat
            at<int>(img, 0x10) = 4;   // bytesPerPixel
            at<int>(img, 0x14) = kind == 1 ? 0 : 1; // compressed
            at<int>(img, 0x18) = kind == 2 ? 2 : 0; // numMipmaps
            at<int>(img, 0x1c) = kind == 3 ? 1 : 0; // cubemap
            at<int>(img, 0x20) = 0x83F1; // format DXT1-ish
            at<int>(img, 0x24) = 1;      // alpha
            for (int i = 0; i < 24; ++i) {
                unsigned char* d = fab.bytes(256);
                fillPattern(d, 256, i + 3);
                at<void*>(img, 0x30 + i * 8) = d;
                at<int>(img, 0x330 + i * 4) = 128;
                at<int>(img, 0x4b0 + i * 4) = 64 >> (i % 3);
                at<int>(img, 0x630 + i * 4) = 32 >> (i % 3);
            }
            if (kind == 4) g_pre.glError[2] = 0x501; // idx2: discard+glGenTextures (batch43)
            int w = -1, h = -1;
            unsigned char alpha = 9, cube = 9;
            unsigned char genMips = kind == 2 ? 1 : 0;
            unsigned r = callClaim([&] {
                return tex[side](img, genMips,
                                 kind == 5 ? nullptr : &w,
                                 kind == 5 ? nullptr : &h,
                                 kind == 5 ? nullptr : &alpha,
                                 kind == 5 ? nullptr : &cube);
            });
            out("tex rc=" + num(r) + " w=" + num(w) + " h=" + num(h) +
                " alpha=" + num(alpha) + " cube=" + num(cube));
        };
    };
    script(c, {"glCompressedTexImage2D", "glTexParameterf"}, {},
           "trio tex compressed", texScript(0));
    script(c, {"glTexImage2D"}, {}, "trio tex uncompressed",
           texScript(1));
    script(c, {"glCompressedTexImage2D"}, {}, "trio tex mips",
           texScript(2));
    script(c, {"glBindTexture(target=00008513"}, {},
           "trio tex cubemap", texScript(3));
    script(c, {"NVLogError"}, {}, "trio tex glerror", texScript(4));
    script(c, {"tex rc="}, {}, "trio tex null-out", texScript(5));
}

// ---------------------------------------------------------- alc
// Layout ALCdevice 0x16220, ALCcontext 0xb8 (header L32).
struct AlcFab {
    Fab fab;
    unsigned char* dev = nullptr;
    unsigned char* funcs = nullptr;
    unsigned char* ctx = nullptr;
    unsigned char* dev2 = nullptr;
};
void alcFuncsInit(unsigned char* funcs) {
    RecGuard recGuard;
    static int (*openCap)(void*, const char*) =
        [](void* d, const char* name) {
            int r = g_pre.openCaptureRet;
            recOut("Funcs.OpenCapture(dev=" + ptrTag(d) +
                   ",name=" + strTag(name) + ")=" + num(r));
            tryMutate({1000, 1001});
            return r;
        };
    static void (*closeCap)(void*) = [](void* d) {
        recOut("Funcs.CloseCapture(dev=" + ptrTag(d) + ")");
        tryMutate({1002});
    };
    static void (*startCap)(void*) = [](void* d) {
        recOut("Funcs.StartCapture(dev=" + ptrTag(d) + ")");
        tryMutate({1003});
    };
    static void (*stopCap)(void*) = [](void* d) {
        recOut("Funcs.StopCapture(dev=" + ptrTag(d) + ")");
        tryMutate({1004});
    };
    static void (*capSamples)(void*, void*, unsigned) =
        [](void* d, void* buf, unsigned n) {
            recOut("Funcs.CaptureSamples(dev=" + ptrTag(d) +
                   ",buf=" + ptrTag(buf) + ",n=" + num(n) + ")");
            if (buf)
                for (unsigned i = 0; i < n && i < 64; ++i)
                    static_cast<unsigned char*>(buf)[i] =
                        (unsigned char)(i * 3 + 1);
            tryMutate({1005});
        };
    static unsigned (*avail)(void*) = [](void* d) {
        unsigned r = (unsigned)g_pre.availSamples;
        recOut("Funcs.AvailableSamples(dev=" + ptrTag(d) +
               ")=" + num(r));
        tryMutate({1006});
        return r;
    };
    static void (*lockFn)(void*) = [](void* d) {
        recOut("Funcs.Lock(dev=" + ptrTag(d) + ")");
        tryMutate({1007, 1008});
    };
    static void (*unlockFn)(void*) = [](void* d) {
        recOut("Funcs.Unlock(dev=" + ptrTag(d) + ")");
        tryMutate({1009});
    };
    at<void*>(funcs, 0x10) = (void*)openCap;  // rev model
    at<void*>(funcs, 0x28) = (void*)openCap;  // orig DWARF
    at<void*>(funcs, 0x18) = (void*)closeCap; // rev model
    at<void*>(funcs, 0x30) = (void*)closeCap; // orig DWARF
    at<void*>(funcs, 0x38) = (void*)startCap;
    at<void*>(funcs, 0x40) = (void*)stopCap;
    at<void*>(funcs, 0x48) = (void*)capSamples;
    at<void*>(funcs, 0x50) = (void*)avail;
    at<void*>(funcs, 0x58) = (void*)lockFn;
    at<void*>(funcs, 0x60) = (void*)unlockFn;
}
unsigned char* alcDeviceFab(Fab& fab, int type, unsigned ref) {
    unsigned char* dev =
        static_cast<unsigned char*>(fab.zeroObj(0x16220));
    unsigned char* funcs =
        static_cast<unsigned char*>(fab.zeroObj(0x70));
    alcFuncsInit(funcs);
    at<unsigned>(dev, 0x00) = ref;
    at<int>(dev, 0x04) = 1; // Connected
    at<int>(dev, 0x08) = type;
    at<unsigned>(dev, 0x34) = 44100;
    at<unsigned>(dev, 0x38) = 1024;
    at<void*>(dev, 0x161f8) = funcs;
    return dev;
}
void alcSnap(const char* tag, unsigned char* dev) {
    if (!dev) {
        out(std::string(tag) + " NULL");
        return;
    }
    out(std::string(tag) + " ref=" + num(atc<unsigned>(dev, 0)) +
        " conn=" + num(atc<int>(dev, 4)) +
        " type=" + num(atc<int>(dev, 8)) +
        " freq=" + num(atc<unsigned>(dev, 0x34)) +
        " upd=" + num(atc<unsigned>(dev, 0x38)) +
        " chans=" + num(atc<int>(dev, 0x40)) +
        " ftype=" + num(atc<int>(dev, 0x44)) +
        " name=" +
        strTag(atc<const char*>(dev, 0x48)) +
        " err=" + hex32((uint32_t)atc<int>(dev, 0x50)) +
        " flags=" + hex32(atc<unsigned>(dev, 0xf4)) +
        " funcs=" + ptrTag(atc<void*>(dev, 0x161f8)) +
        " next=" + ptrTag(atc<void*>(dev, 0x16210)));
}

void case_batch2_alc(dt::Ctx& c) {
    void *oInit, *rInit, *oSet, *rSet, *oRef, *rRef, *oOpen,
        *rOpen, *oClose, *rClose, *oStart, *rStart, *oStop,
        *rStop, *oSamp, *rSamp;
    bool ok = true;
    ok &= claimFn(c, "alc_init", 0x2F9390, oInit, rInit);
    ok &= claimFn(c, "alcSetThreadContext", 0x2FCF6C, oSet, rSet);
    ok &= claimFn(c, "alcGetDeviceReferenceCount", 0x2FEB60, oRef,
                  rRef);
    ok &= claimFn(c, "alcCaptureCloseDevice", 0x2FF0C0, oClose,
                  rClose);
    ok &= claimFn(c, "alcCaptureStart", 0x2FF204, oStart, rStart);
    ok &= claimFn(c, "alcCaptureStop", 0x2FF3C0, oStop, rStop);
    ok &= claimFn(c, "alcCaptureSamples", 0x2FF574, oSamp, rSamp);
    if (!ok) return;
    // anchor GOT saja, tidak diklaim (lihat header)
    setupFn(c, "alcCaptureOpenDevice", oOpen, rOpen);
    using InitFn = void (*)();
    using SetFn = unsigned char (*)(void*);
    using RefFn = int (*)(void*);
    using CloseFn = unsigned char (*)(void*);
    using StartFn = void (*)(void*);
    using SampFn = void (*)(void*, void*, int);
    InitFn initFn[2] = {(InitFn)oInit, (InitFn)rInit};
    SetFn setFn[2] = {(SetFn)oSet, (SetFn)rSet};
    RefFn refFn[2] = {(RefFn)oRef, (RefFn)rRef};
    CloseFn closeFn[2] = {(CloseFn)oClose, (CloseFn)rClose};
    StartFn startFn[2] = {(StartFn)oStart, (StartFn)rStart};
    StartFn stopFn[2] = {(StartFn)oStop, (StartFn)rStop};
    SampFn sampFn[2] = {(SampFn)oSamp, (SampFn)rSamp};

    Sides sides;
    auto patch = [&](std::initializer_list<const char*> names,
                     void* v, bool ro, bool rr, const char* what) {
        ok &= patchSink(c, sides, oOpen, rOpen, names, v, ro, rr,
                        what);
    };
    patch({"malloc"}, (void*)rec_malloc, false, false, "got malloc");
    patch({"calloc"}, (void*)rec_calloc, true, true, "got calloc");
    patch({"free"}, (void*)rec_free, true, false, "got free");
    patch({"strdup"}, (void*)rec_strdup, false, true, "got strdup");
    patch({"getenv"}, (void*)rec_getenv, true, true, "got getenv");
    patch({"strcasecmp"}, (void*)rec_strcasecmp, true, true,
          "got strcasecmp");
    patch({"strtol"}, (void*)rec_strtol, true, true, "got strtol");
    patch({"pthread_once"}, (void*)rec_pthread_once, true, true,
          "got pthread_once");
    patch({"pthread_key_create"}, (void*)rec_pthread_key_create,
          true, true, "got pthread_key_create");
    patch({"pthread_getspecific"}, (void*)rec_pthread_getspecific,
          true, true, "got pthread_getspecific");
    patch({"pthread_setspecific"}, (void*)rec_pthread_setspecific,
          true, true, "got pthread_setspecific");
    patch({"pthread_mutex_lock"}, (void*)rec_mutex_lock, true, true,
          "got mutex_lock");
    patch({"pthread_mutex_unlock"}, (void*)rec_mutex_unlock, true,
          true, "got mutex_unlock");
    patch({"pthread_mutex_destroy"}, (void*)rec_mutex_destroy,
          false, true, "got mutex_destroy");
    patch({"pthread_mutex_init"}, (void*)rec_mutex_init, false,
          true, "got mutex_init");
    patch({"raise"}, (void*)rec_raise, true, true, "got raise");
    patch({"__assert2"}, (void*)rec_assert2, true, false,
          "got __assert2");
    patch({"__android_log_print"}, (void*)rec_android_log, false,
          false, "got log");

    GlobalGuard guard;
    GlobalSlot gDevList, gGlobalCtx, gLocalCtx, gListLock,
        gLastNull, gCapBackend, gCone, gZ, gLogLevel, gTrap,
        gThunkLock, gThunkSize, gThunkArray, gLogFile;
    ok &= resolveGlobal(c, 0x8B41E8, {"rev_DeviceList"}, 8,
                        "DeviceList", gDevList, guard);
    ok &= resolveGlobal(c, 0x8B40E0, {"rev_GlobalContext"}, 8,
                        "GlobalContext", gGlobalCtx, guard);
    ok &= resolveGlobal(c, 0x8B3F70, {"rev_LocalContext"}, 4,
                        "LocalContext", gLocalCtx, guard);
    ok &= resolveGlobal(c, 0x8B3F74, {"rev_ListLock"}, 40,
                        "ListLock", gListLock, guard);
    ok &= resolveGlobal(c, 0x8B40E8, {"rev_LastNullDeviceError"},
                        4, "LastNullDeviceError", gLastNull, guard);
    ok &= resolveGlobal(c, 0x8B4030, {"rev_CaptureBackend"}, 8,
                        "CaptureBackend", gCapBackend, guard);
    ok &= resolveGlobal(c, 0x85D95C, {"rev_ConeScale"}, 4,
                        "ConeScale", gCone, guard);
    ok &= resolveGlobal(c, 0x85D960, {"rev_ZScale"}, 4, "ZScale",
                        gZ, guard);
    ok &= resolveGlobal(c, 0x85D958, {"rev_LogLevel"}, 4,
                        "LogLevel", gLogLevel, guard);
    ok &= resolveGlobal(c, 0x8B45FD, {"rev_TrapALError"}, 1,
                        "TrapALError", gTrap, guard);
    ok &= resolveGlobal(c, 0x8B4600, {"rev_ThunkLock"}, 0x14,
                        "ThunkLock", gThunkLock, guard);
    ok &= resolveGlobal(c, 0x8B4614, {"rev_ThunkArraySize"}, 4,
                        "ThunkArraySize", gThunkSize, guard);
    ok &= resolveGlobal(c, 0x8B4618, {"rev_ThunkArray"}, 8,
                        "ThunkArray", gThunkArray, guard);
    ok &= resolveGlobal(c, 0xD3DE70, {"rev_LogFile"}, 8, "LogFile",
                        gLogFile, guard);
    if (!ok) return;
    auto seedCommon = [&](int side) {
        gDevList.v<void*>(side) = nullptr;
        gGlobalCtx.v<void*>(side) = nullptr;
        gLocalCtx.v<unsigned>(side) = 0xB2;
        gLastNull.v<int>(side) = 0;
        gCapBackend.v<void*>(side) = nullptr;
        gLogLevel.v<int>(side) = 0;
        gTrap.v<unsigned char>(side) = 0;
    };
    auto snapGlobals = [&](int side) {
        out("globals devList=" + ptrTag(gDevList.v<void*>(side)) +
            " globalCtx=" + ptrTag(gGlobalCtx.v<void*>(side)) +
            " localKey=" + num(gLocalCtx.v<unsigned>(side)) +
            " lastNull=" + hex32((uint32_t)gLastNull.v<int>(side)) +
            " cone=" + fnum(gCone.v<float>(side)) +
            " z=" + fnum(gZ.v<float>(side)) +
            " thunkSize=" + num(gThunkSize.v<unsigned>(side)) +
            " thunkArray=" + ptrTag(gThunkArray.v<void*>(side)) +
            " logFile=" + ptrTag(gLogFile.v<void*>(side)));
    };

    // alc_init
    auto initScript = [&](int kind) {
        return [&, kind](int side) {
            seedCommon(side);
            gCone.v<float>(side) = 2.0f;
            gZ.v<float>(side) = 3.0f;
            gThunkSize.v<unsigned>(side) = 0;
            gThunkArray.v<void*>(side) = nullptr;
            std::memset(gThunkLock.p[side], 0x77, 0x14);
            gLogFile.v<void*>(side) = nullptr;
            if (kind == 1) {
                g_pre.envVal[0] = "true";
                g_pre.envVal[1] = "1";
            } else if (kind == 2) {
                g_pre.envVal[0] = "false";
                g_pre.envVal[1] = "0";
            }
            callClaimVoid([&] { initFn[side](); });
            snapGlobals(side);
            out("thunkLockHash=" + hashNorm(gThunkLock.p[side], 0x14));
        };
    };
    script(c, {"getenv", "pthread_key_create", "calloc"}, {},
           "alc_init plain", initScript(0));
    script(c, {"strcasecmp"}, {}, "alc_init env true",
           initScript(1));
    script(c, {"strtol"}, {}, "alc_init env false", initScript(2));

    // capture close/start/stop/samples + refcount
    auto capScript = [&](int kind) {
        return [&, kind](int side) {
            seedCommon(side);
            Fab fab{side};
            // Batch46: kind7 refcount memakai playback;
            // batch45 device capture terdaftar pun return
            // -1 di orig (lihat L32Alc.cpp), jadi playback
            // membedakan hipotesis tolak-capture vs
            // selalu -1.
            int type = (kind == 5 || kind == 7) ? 0 : 1;
            unsigned char* dev = alcDeviceFab(fab, type, 4);
            unsigned char* other =
                alcDeviceFab(fab, kind == 7 ? 0 : 1, 2);
            at<void*>(dev, 0x16210) = other;
            if (kind != 6) gDevList.v<void*>(side) = dev;
            at<unsigned>(dev, 0xf4) =
                kind == 2 ? 0x80000000u : 0;
            if (kind == 3) at<int>(dev, 4) = 0; // disconnected
            g_pre.availSamples = 3;
            unsigned char buf[64];
            std::memset(buf, 0xEE, sizeof buf);
            if (kind == 0 || kind == 5 || kind == 6) {
                unsigned char r = callClaim(
                    [&] { return closeFn[side](dev); });
                out("close rc=" + num(r));
            } else if (kind == 1 || kind == 2 || kind == 3) {
                callClaimVoid([&] { startFn[side](dev); });
                out("start done");
                callClaimVoid([&] { stopFn[side](dev); });
                out("stop done");
            } else if (kind == 4) {
                callClaimVoid(
                    [&] { sampFn[side](dev, buf, 8); });
                callClaimVoid(
                    [&] { sampFn[side](dev, buf, 2); });
                out("samples buf=" + hashBytes(buf, 16));
                callClaimVoid(
                    [&] { sampFn[side](dev, buf, -1); });
                callClaimVoid(
                    [&] { sampFn[side](dev, nullptr, 4); });
            } else if (kind == 7) {
                int r = callClaim([&] { return refFn[side](dev); });
                int r2 =
                    callClaim([&] { return refFn[side](other); });
                unsigned char* stray = alcDeviceFab(fab, 0, 9);
                int r3 =
                    callClaim([&] { return refFn[side](stray); });
                out("refcount=" + num(r) + "," + num(r2) + "," +
                    num(r3) + " strayErr=" +
                    hex32((uint32_t)atc<int>(stray, 0x50)));
            }
            alcSnap("cap dev", dev);
            snapGlobals(side);
        };
    };
    script(c, {"close rc=1"}, {},
           "alcCaptureClose ok", capScript(0));
    script(c, {"Funcs.StartCapture", "Funcs.StopCapture"}, {},
           "alcCaptureStartStop", capScript(1));
    script(c, {"start done"}, {"Funcs.StartCapture"},
           "alcCaptureStart running", capScript(2));
    script(c, {"start done"}, {"Funcs.StartCapture"},
           "alcCaptureStart disconnected", capScript(3));
    script(c, {"Funcs.AvailableSamples", "Funcs.CaptureSamples",
               "samples buf="},
           {}, "alcCaptureSamples", capScript(4));
    script(c, {"close rc=0"}, {"Funcs.CloseCapture"},
           "alcCaptureClose playback", capScript(5));
    script(c, {"close rc=0"}, {"Funcs.CloseCapture"},
           "alcCaptureClose notlisted", capScript(6));
    script(c, {"refcount=4,2,-1"}, {},
           "alcGetDeviceReferenceCount",
           capScript(7));

    // alcSetThreadContext
    auto setScript = [&](int kind) {
        return [&, kind](int side) {
            seedCommon(side);
            Fab fab{side};
            unsigned char* dev = alcDeviceFab(fab, 0, 4);
            unsigned char* ctx =
                static_cast<unsigned char*>(fab.zeroObj(0xb8));
            unsigned char* old =
                static_cast<unsigned char*>(fab.zeroObj(0xb8));
            at<unsigned>(ctx, 0) = 3;
            at<unsigned>(old, 0) = 3;
            at<void*>(ctx, 0xa0) = dev;
            at<void*>(old, 0xa0) = dev;
            at<void*>(dev, 0x161f0) = ctx; // ContextList
            gDevList.v<void*>(side) = dev;
            g_pre.specific = kind == 2 ? nullptr : old;
            void* arg = kind == 1 ? (void*)old : (void*)ctx;
            if (kind == 3) arg = nullptr;
            if (kind == 1) {
                // old tidak di ContextList: VerifyContext gagal
            }
            unsigned char r =
                callClaim([&] { return setFn[side](arg); });
            out("setThread rc=" + num(r) +
                " ctxRef=" + num(atc<unsigned>(ctx, 0)) +
                " oldRef=" + num(atc<unsigned>(old, 0)));
            snapGlobals(side);
        };
    };
    script(c, {"pthread_setspecific", "setThread rc=1"}, {},
           "alcSetThreadContext ok", setScript(0));
    script(c, {"setThread rc=0"}, {"pthread_setspecific"},
           "alcSetThreadContext invalid", setScript(1));
    script(c, {"setThread rc=1"}, {}, "alcSetThreadContext noold",
           setScript(2));
    script(c, {"setThread rc=1"}, {}, "alcSetThreadContext null",
           setScript(3));
}

// ---------------------------------------------------------- alSource
void case_batch2_alsource(dt::Ctx& c) {
    void *oPlay, *rPlay, *oPause, *rPause, *oStop, *rStop,
        *oRewind, *rRewind, *oUnq, *rUnq;
    bool ok = true;
    ok &= claimFn(c, "alSourcePlayv", 0x30D708, oPlay, rPlay);
    ok &= claimFn(c, "alSourcePausev", 0x30DACC, oPause, rPause);
    ok &= claimFn(c, "alSourceStopv", 0x30DC7C, oStop, rStop);
    ok &= claimFn(c, "alSourceRewindv", 0x30DE30, oRewind, rRewind);
    ok &= claimFn(c, "alSourceUnqueueBuffers", 0x30FF84, oUnq, rUnq);
    if (!ok) return;
    using VFn = void (*)(int, const unsigned*);
    using UnqFn = void (*)(unsigned, int, unsigned*);
    VFn playFn[2] = {(VFn)oPlay, (VFn)rPlay};
    VFn pauseFn[2] = {(VFn)oPause, (VFn)rPause};
    VFn stopFn[2] = {(VFn)oStop, (VFn)rStop};
    VFn rewindFn[2] = {(VFn)oRewind, (VFn)rRewind};
    UnqFn unqFn[2] = {(UnqFn)oUnq, (UnqFn)rUnq};
    Sides sides;
    ok &= patchSink(c, sides, oPlay, rPlay, {"realloc"},
                    (void*)rec_realloc, true, true, "got realloc");
    ok &= patchSink(c, sides, oUnq, rUnq, {"free"},
                    (void*)rec_free, true, true, "got free");
    ok &= patchSink(c, sides, oPlay, rPlay,
                    {"pthread_getspecific"},
                    (void*)rec_pthread_getspecific, false, false,
                    "got getspecific");
    ok &= patchSink(c, sides, oPlay, rPlay,
                    {"pthread_mutex_lock"}, (void*)rec_mutex_lock,
                    false, false, "got mutex_lock");
    ok &= patchSink(c, sides, oPlay, rPlay,
                    {"pthread_mutex_unlock"},
                    (void*)rec_mutex_unlock, false, false,
                    "got mutex_unlock");
    ok &= patchSink(c, sides, oPlay, rPlay, {"raise"},
                    (void*)rec_raise, true, true, "got raise");
    ok &= patchSink(c, sides, oPlay, rPlay, {"memset"},
                    (void*)rec_memset, false, false, "got memset");
    GlobalGuard guard;
    GlobalSlot gGlobalCtx, gLocalCtx, gListLock, gLogLevel, gTrap;
    ok &= resolveGlobal(c, 0x8B40E0, {"rev_GlobalContext"}, 8,
                        "GlobalContext", gGlobalCtx, guard);
    ok &= resolveGlobal(c, 0x8B3F70, {"rev_LocalContext"}, 4,
                        "LocalContext", gLocalCtx, guard);
    ok &= resolveGlobal(c, 0x8B3F74, {"rev_ListLock"}, 40,
                        "ListLock", gListLock, guard);
    ok &= resolveGlobal(c, 0x85D958, {"rev_LogLevel"}, 4,
                        "LogLevel", gLogLevel, guard);
    ok &= resolveGlobal(c, 0x8B45FD, {"rev_TrapALError"}, 1,
                        "TrapALError", gTrap, guard);
    if (!ok) return;

    struct World {
        unsigned char* dev;
        unsigned char* ctx;
        unsigned char* src[2];
        unsigned char* buf[2];
    };
    auto makeWorld = [&](Fab& fab, int state, int defer,
                         int withData) {
        World w;
        w.dev = alcDeviceFab(fab, 0, 4);
        w.ctx = static_cast<unsigned char*>(fab.zeroObj(0xb8));
        at<unsigned>(w.ctx, 0) = 4;
        at<void*>(w.ctx, 0xa0) = w.dev;
        at<int>(w.ctx, 0x7c) = defer; // DeferUpdates
        // ActiveSources array heap-arena, Max=4
        void** active = fab.obj<void*>(4);
        for (int i = 0; i < 4; ++i) active[i] = nullptr;
        at<void*>(w.ctx, 0x80) = active;
        at<int>(w.ctx, 0x88) = 0;
        at<int>(w.ctx, 0x8c) = 4;
        // SourceMap di ctx+0x10: array entry stride16 key@0 val@8
        unsigned char* entries = fab.bytes(16 * 4, true);
        at<void*>(w.ctx, 0x10) = entries;
        at<int>(w.ctx, 0x18) = 2;  // size
        at<int>(w.ctx, 0x1c) = 4;  // maxsize
        at<unsigned>(w.ctx, 0x20) = 0x100; // limit
        for (int i = 0; i < 2; ++i) {
            unsigned char* src =
                static_cast<unsigned char*>(fab.zeroObj(0x59e0));
            w.src[i] = src;
            at<int>(src, 0x80) = state;
            at<int>(src, 0x84) = 0;
            at<unsigned>(src, 0x88) = 7;  // position
            at<unsigned>(src, 0x8c) = 3;
            at<double>(src, 0x70) = -1.0; // Offset
            at<int>(src, 0x7c) = 0x1029;  // AL_STREAMING
            at<unsigned>(src, 0x59d0) = 11 + i;
            // queue item + buffer
            unsigned char* item =
                static_cast<unsigned char*>(fab.zeroObj(0x18));
            unsigned char* buffer =
                static_cast<unsigned char*>(fab.zeroObj(0x50));
            w.buf[i] = buffer;
            at<unsigned>(buffer, 0x10) = withData ? 100 : 0;
            at<unsigned>(buffer, 0x30) = 2; // ref
            at<unsigned>(buffer, 0x48) = 21 + i;
            at<void*>(item, 0) = withData == 2 ? nullptr
                                               : (void*)buffer;
            at<void*>(src, 0x90) = item;
            at<unsigned>(src, 0x98) = 1; // BuffersInQueue
            at<unsigned>(src, 0x9c) = 1; // BuffersPlayed
            at<unsigned>(entries + i * 16, 0) = 11 + i;
            at<void*>(entries + i * 16, 8) = src;
        }
        return w;
    };
    auto snapWorld = [&](World& w) {
        out("ctx ref=" + num(atc<unsigned>(w.ctx, 0)) +
            " err=" + hex32((uint32_t)atc<int>(w.ctx, 0x60)) +
            " active=" + num(atc<int>(w.ctx, 0x88)) + "/" +
            num(atc<int>(w.ctx, 0x8c)) + " active0=" +
            ptrTag(atc<void*>(atc<unsigned char*>(w.ctx, 0x80), 0)));
        for (int i = 0; i < 2; ++i) {
            unsigned char* s = w.src[i];
            out("src" + num(i) + " state=" +
                hex32((uint32_t)atc<int>(s, 0x80)) + " new=" +
                hex32((uint32_t)atc<int>(s, 0x84)) + " pos=" +
                num(atc<unsigned>(s, 0x88)) + " played=" +
                num(atc<unsigned>(s, 0x9c)) + " inq=" +
                num(atc<unsigned>(s, 0x98)) + " off=" +
                fnum(atc<double>(s, 0x70)) + " queue=" +
                ptrTag(atc<void*>(s, 0x90)) + " hrtf0=" +
                num(atc<unsigned char>(s, 0xf0)));
        }
    };
    auto seed = [&](int side, World* w) {
        gGlobalCtx.v<void*>(side) = w ? (void*)w->ctx : nullptr;
        gLocalCtx.v<unsigned>(side) = 0xB2;
        gLogLevel.v<int>(side) = 0;
        gTrap.v<unsigned char>(side) = 0;
        g_pre.specific = nullptr;
    };
    // state: INITIAL 0x1011 PLAYING 0x1012 PAUSED 0x1013 STOPPED 0x1014
    auto vScript = [&](int which, int state, int defer,
                       int withData, int nMode) {
        return [&, which, state, defer, withData, nMode](int side) {
            Fab fab{side};
            World w = makeWorld(fab, state, defer, withData);
            seed(side, nMode == 3 ? nullptr : &w);
            if (nMode == 4) { // ActiveSources penuh: realloc tumbuh
                at<int>(w.ctx, 0x88) = 4;
                at<int>(w.ctx, 0x8c) = 4;
            }
            if (nMode == 5) { // realloc OOM
                at<int>(w.ctx, 0x88) = 4;
                at<int>(w.ctx, 0x8c) = 4;
                g_pre.reallocNullAt = 0;
            }
            unsigned names[3] = {11, 12, 99};
            int n = nMode == 1 ? -1 : nMode == 2 ? 0 : 2;
            const unsigned* arg = names;
            if (nMode == 6) { n = 3; } // nama invalid campuran
            VFn fn = which == 0 ? playFn[side]
                     : which == 1 ? pauseFn[side]
                     : which == 2 ? stopFn[side]
                                  : rewindFn[side];
            callClaimVoid([&] { fn(n, arg); });
            snapWorld(w);
        };
    };
    script(c, {"Funcs.Lock", "src0 state=00001012"}, {},
           "alSourcePlayv data", vScript(0, 0x1011, 0, 1, 0));
    script(c, {"src0 state=00001014"}, {},
           "alSourcePlayv nodata", vScript(0, 0x1011, 0, 0, 0));
    script(c, {"src0 state="}, {},
           "alSourcePlayv defer", vScript(0, 0x1011, 1, 1, 0));
    script(c, {"realloc"}, {}, "alSourcePlayv grow",
           vScript(0, 0x1011, 0, 1, 4));
    script(c, {"realloc", "err=0000a005"}, {},
           "alSourcePlayv oom", vScript(0, 0x1011, 0, 1, 5));
    script(c, {"err=0000a003"}, {}, "alSourcePlayv negn",
           vScript(0, 0x1011, 0, 1, 1));
    script(c, {"err=0000a001"}, {}, "alSourcePlayv badname",
           vScript(0, 0x1011, 0, 1, 6));
    script(c, {"ctx ref="}, {"Funcs.Lock"}, "alSourcePlayv noctx",
           vScript(0, 0x1011, 0, 1, 3));
    script(c, {"src0 state=00001013"}, {},
           "alSourcePausev playing", vScript(1, 0x1012, 0, 1, 0));
    script(c, {"src0 state=00001011"}, {},
           "alSourcePausev initial", vScript(1, 0x1011, 0, 1, 0));
    script(c, {"src0 state="}, {},
           "alSourcePausev defer", vScript(1, 0x1012, 1, 1, 0));
    script(c, {"src0 state=00001014"}, {},
           "alSourceStopv playing", vScript(2, 0x1012, 0, 1, 0));
    script(c, {"src0 state=00001011"}, {},
           "alSourceStopv initial", vScript(2, 0x1011, 0, 1, 0));
    script(c, {"src0 state=00001011"}, {},
           "alSourceRewindv paused", vScript(3, 0x1013, 0, 1, 0));
    script(c, {"src0 state=00001011"}, {},
           "alSourceRewindv initial", vScript(3, 0x1011, 0, 1, 0));

    auto unqScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            World w = makeWorld(fab, 0x1014, 0,
                                kind == 5 ? 2 : 1);
            seed(side, &w);
            // SourceType streaming = 0x1028? cek: AL_STREAMING
            at<int>(w.src[0], 0x7c) = kind == 3 ? 0x1028 : 0x1029;
            if (kind == 2) at<unsigned char>(w.src[0], 0x4d) = 1;
            if (kind == 4) at<unsigned>(w.src[0], 0x9c) = 0;
            unsigned outBufs[2] = {0xEE, 0xEE};
            int nb = kind == 0 ? 1 : kind == 1 ? -1 : 1;
            if (kind == 6) nb = 0;
            unsigned name = kind == 7 ? 99 : 11;
            callClaimVoid(
                [&] { unqFn[side](name, nb, outBufs); });
            out("unq bufs=" + num(outBufs[0]) + "," + num(outBufs[1]) +
                " bufRef=" + num(atc<unsigned>(w.buf[0], 0x30)));
            snapWorld(w);
        };
    };
    script(c, {"free(", "unq bufs=21"}, {}, "alSourceUnqueue ok",
           unqScript(0));
    script(c, {"err=0000a003"}, {}, "alSourceUnqueue neg",
           unqScript(1));
    script(c, {"err=0000a003"}, {"free("},
           "alSourceUnqueue looping", unqScript(2));
    script(c, {"err=0000a003"}, {"free("},
           "alSourceUnqueue notstreaming", unqScript(3));
    script(c, {"err=0000a003"}, {"free("},
           "alSourceUnqueue insufficient", unqScript(4));
    script(c, {"unq bufs=0"}, {}, "alSourceUnqueue nullbuf",
           unqScript(5));
    script(c, {"unq bufs=238"}, {"Funcs.Lock"},
           "alSourceUnqueue zero", unqScript(6));
    script(c, {"err=0000a001"}, {}, "alSourceUnqueue badname",
           unqScript(7));
}

// ---------------------------------------------------------- NV / JNI
Fab* g_jniFab = nullptr;
void* g_jniEnv = nullptr;
void* jniTag() {
    RecGuard recGuard;
    return g_jniFab ? g_jniFab->zeroObj(16) : nullptr;
}
void* jniFindClass(void* env, const char* name) {
    RecGuard recGuard;
    void* r = jniTag();
    recOut("JNI.FindClass(env=" + ptrTag(env) + ",name=" +
           strTag(name) + ")=" + ptrTag(r));
    tryMutate({1100});
    return r;
}
void* jniNewGlobalRef(void* env, void* obj) {
    RecGuard recGuard;
    void* r = jniTag();
    recOut("JNI.NewGlobalRef(env=" + ptrTag(env) +
           ",obj=" + ptrTag(obj) + ")=" + ptrTag(r));
    tryMutate({1101});
    return r;
}
void jniDeleteGlobalRef(void* env, void* obj) {
    RecGuard recGuard;
    recOut("JNI.DeleteGlobalRef(env=" + ptrTag(env) +
           ",obj=" + ptrTag(obj) + ")");
    tryMutate({1102});
}
void jniDeleteLocalRef(void* env, void* obj) {
    RecGuard recGuard;
    recOut("JNI.DeleteLocalRef(env=" + ptrTag(env) +
           ",obj=" + ptrTag(obj) + ")");
    tryMutate({1103});
}
void* jniGetMethodID(void* env, void* cls, const char* name,
                     const char* sig) {
    RecGuard recGuard;
    void* r = jniTag();
    recOut("JNI.GetMethodID(env=" + ptrTag(env) +
           ",cls=" + ptrTag(cls) + ",name=" + strTag(name) +
           ",sig=" + strTag(sig) + ")=" + ptrTag(r));
    tryMutate({1104});
    return r;
}
void* jniGetStaticMethodID(void* env, void* cls, const char* name,
                           const char* sig) {
    RecGuard recGuard;
    void* r = jniTag();
    recOut("JNI.GetStaticMethodID(env=" + ptrTag(env) +
           ",cls=" + ptrTag(cls) + ",name=" + strTag(name) +
           ",sig=" + strTag(sig) + ")=" + ptrTag(r));
    tryMutate({1105});
    return r;
}
void* jniCallObjectMethodV(void* env, void* obj, void* mid,
                           void* args) {
    RecGuard recGuard;
    (void)args;
    void* r = jniTag();
    recOut("JNI.CallObjectMethodV(env=" + ptrTag(env) +
           ",obj=" + ptrTag(obj) + ",mid=" + ptrTag(mid) +
           ")=" + ptrTag(r));
    tryMutate({1106, 1107});
    return r;
}
void* jniCallStaticObjectMethodV(void* env, void* cls, void* mid,
                                 void* args) {
    RecGuard recGuard;
    (void)args;
    void* r = jniTag();
    recOut("JNI.CallStaticObjectMethodV(env=" + ptrTag(env) +
           ",cls=" + ptrTag(cls) + ",mid=" + ptrTag(mid) +
           ")=" + ptrTag(r));
    tryMutate({1108});
    return r;
}
void jniCallVoidMethodV(void* env, void* obj, void* mid,
                        void* args) {
    RecGuard recGuard;
    (void)args;
    recOut("JNI.CallVoidMethodV(env=" + ptrTag(env) +
           ",obj=" + ptrTag(obj) + ",mid=" + ptrTag(mid) + ")");
    tryMutate({1109});
}
unsigned char jniCallBooleanMethodV(void* env, void* obj, void* mid,
                                    void* args) {
    RecGuard recGuard;
    (void)args;
    recOut("JNI.CallBooleanMethodV(env=" + ptrTag(env) +
           ",obj=" + ptrTag(obj) + ",mid=" + ptrTag(mid) + ")=1");
    tryMutate({1110});
    return 1;
}
void* jniGetObjectField(void* env, void* obj, void* fid) {
    RecGuard recGuard;
    void* r = jniTag();
    recOut("JNI.GetObjectField(env=" + ptrTag(env) +
           ",obj=" + ptrTag(obj) + ",fid=" + ptrTag(fid) +
           ")=" + ptrTag(r));
    tryMutate({1111});
    return r;
}
int jniGetIntField(void* env, void* obj, void* fid) {
    RecGuard recGuard;
    int idx = g_cnt.jni++;
    int r = g_pre.jniIntField[idx < 8 ? idx : 7];
    recOut("JNI.GetIntField(env=" + ptrTag(env) +
           ",obj=" + ptrTag(obj) + ",fid=" + ptrTag(fid) +
           ")=" + num(r));
    tryMutate({1112});
    return r;
}
void* jniGetStaticFieldID(void* env, void* cls, const char* name,
                          const char* sig) {
    RecGuard recGuard;
    void* r = jniTag();
    recOut("JNI.GetStaticFieldID(env=" + ptrTag(env) +
           ",cls=" + ptrTag(cls) + ",name=" + strTag(name) +
           ",sig=" + strTag(sig) + ")=" + ptrTag(r));
    tryMutate({1113});
    return r;
}
int jniGetStaticIntField(void* env, void* cls, void* fid) {
    RecGuard recGuard;
    int r = g_pre.jniStaticInt;
    recOut("JNI.GetStaticIntField(env=" + ptrTag(env) +
           ",cls=" + ptrTag(cls) + ",fid=" + ptrTag(fid) +
           ")=" + num(r));
    tryMutate({1114});
    return r;
}
void* jniNewStringUTF(void* env, const char* s) {
    RecGuard recGuard;
    void* r = jniTag();
    recOut("JNI.NewStringUTF(env=" + ptrTag(env) +
           ",s=" + strTag(s) + ")=" + ptrTag(r));
    tryMutate({1115});
    return r;
}
signed char* jniGetByteArrayElements(void* env, void* obj,
                                     unsigned char* isCopy) {
    RecGuard recGuard;
    signed char* r = const_cast<signed char*>(
        reinterpret_cast<const signed char*>(g_pre.jniBytes));
    recOut("JNI.GetByteArrayElements(env=" + ptrTag(env) +
           ",obj=" + ptrTag(obj) +
           ",isCopy=" + ptrTag(isCopy) + ")=" + ptrTag(r) +
           " hash=" +
           (r ? hashBytes(g_pre.jniBytes, g_pre.jniBytesLen)
              : std::string("-")));
    tryMutate({1116});
    return r;
}
void jniReleaseByteArrayElements(void* env, void* obj,
                                 signed char* bytes, int mode) {
    RecGuard recGuard;
    recOut("JNI.ReleaseByteArrayElements(env=" + ptrTag(env) +
           ",obj=" + ptrTag(obj) + ",bytes=" + ptrTag(bytes) +
           ",mode=" + num(mode) + ")");
    tryMutate({1117});
}
int jniRegisterNatives(void* env, void* cls, const void* methods,
                       int n) {
    RecGuard recGuard;
    std::string s = "JNI.RegisterNatives(env=" + ptrTag(env) +
                    ",cls=" + ptrTag(cls) + ",n=" + num(n) + ")[";
    const unsigned char* m =
        static_cast<const unsigned char*>(methods);
    for (int i = 0; i < n; ++i) {
        const char* name = atc<const char*>(m + i * 24, 0);
        const char* sig = atc<const char*>(m + i * 24, 8);
        void* fn = atc<void*>(m + i * 24, 16);
        s += strTag(name) + ":" + strTag(sig) + ":" + ptrTag(fn) +
             ";";
    }
    s += "]=0";
    recOut(s);
    tryMutate({1118});
    return 0;
}
int jniGetEnv(void* vm, void** env, int version) {
    RecGuard recGuard;
    int r = g_pre.getEnvRet;
    if (r == 0 && env) *env = g_jniEnv;
    recOut("VM.GetEnv(vm=" + ptrTag(vm) +
           ",version=" + hex32((uint32_t)version) + ")=" + num(r));
    tryMutate({1119});
    return r;
}
int jniDetach(void* vm) {
    RecGuard recGuard;
    recOut("VM.DetachCurrentThread(vm=" + ptrTag(vm) + ")=0");
    tryMutate({1120});
    return 0;
}
void* makeJniEnv(Fab& fab) {
    void** table = fab.obj<void*>(234);
    for (int i = 0; i < 234; ++i) table[i] = nullptr;
    table[6] = (void*)jniFindClass;
    table[21] = (void*)jniNewGlobalRef;
    table[22] = (void*)jniDeleteGlobalRef;
    table[23] = (void*)jniDeleteLocalRef;
    table[33] = (void*)jniGetMethodID;
    table[35] = (void*)jniCallObjectMethodV;
    table[38] = (void*)jniCallBooleanMethodV;
    table[62] = (void*)jniCallVoidMethodV;
    table[95] = (void*)jniGetObjectField;
    table[100] = (void*)jniGetIntField;
    table[113] = (void*)jniGetStaticMethodID;
    table[115] = (void*)jniCallStaticObjectMethodV;
    table[144] = (void*)jniGetStaticFieldID;
    table[150] = (void*)jniGetStaticIntField;
    table[167] = (void*)jniNewStringUTF;
    table[184] = (void*)jniGetByteArrayElements;
    table[192] = (void*)jniReleaseByteArrayElements;
    table[215] = (void*)jniRegisterNatives;
    void** env = fab.obj<void*>(1);
    env[0] = table;
    return env;
}
void* makeJniVm(Fab& fab) {
    void** table = fab.obj<void*>(8);
    for (int i = 0; i < 8; ++i) table[i] = nullptr;
    table[5] = (void*)jniDetach;
    table[6] = (void*)jniGetEnv;
    void** vm = fab.obj<void*>(1);
    vm[0] = table;
    return vm;
}

void case_batch2_nv(dt::Ctx& c) {
    void *oJniApk, *rJniApk, *oApk, *rApk, *oLoad, *rLoad, *oTex,
        *rTex, *oKey, *rKey, *oClean, *rClean, *oQuit, *rQuit,
        *oOnLoad, *rOnLoad, *oSpawn, *rSpawn;
    bool ok = true;
    ok &= claimFn(c,
                  "Java_com_nvidia_devtech_NvEventQueueActivity_jniNvAPKInit",
                  0x327E98, oJniApk, rJniApk);
    ok &= claimFn(c, "_Z9NvAPKInitP8_jobject", 0x3272FC, oApk,
                  rApk);
    ok &= claimFn(c, "_Z15NVEventLoadFilePKc", 0x3278E0, oLoad,
                  rLoad);
    ok &= claimFn(c,
                  "_Z21NVEventGetTextureDataPKcRPhRjS3_S3_S3_",
                  0x3279F8, oTex, rTex);
    ok &= claimFn(c, "_ZL15NVEventKeyEventP7_JNIEnvP8_jobjectiiii",
                  0x32AB18, oKey, rKey);
    ok &= claimFn(c, "_ZL14NVEventCleanupP7_JNIEnv", 0x32AD64,
                  oClean, rClean);
    ok &= claimFn(c, "_ZL18NVEventQuitAndWaitv", 0x32AE44, oQuit,
                  rQuit);
    ok &= claimFn(c, "JNI_OnLoad", 0x327F2C, oOnLoad, rOnLoad);
    ok &= claimFn(c, "_ZL17NVThreadSpawnProcPv", 0x332040, oSpawn,
                  rSpawn);
    if (!ok) return;
    // identitas 13 native untuk RegisterNatives (tidak diklaim)
    const char* natives[] = {
        "_ZL14NVEventJNIInitP7_JNIEnvP8_jobjectb",
        "_ZL17NVEventTouchEventP7_JNIEnvP8_jobjectiii",
        "_ZL22NVEventMultiTouchEventP7_JNIEnvP8_jobjectiiiiii",
        "_ZL23NVEventMultiTouchEvent4P7_JNIEnvP8_jobjectiiiiiiiiii",
        "_ZL25NVEventAccelerometerEventP7_JNIEnvP8_jobjectfff",
        "_ZL20NVEventSetWindowSizeP7_JNIEnvP8_jobjectii",
        "_ZL18NVEventResumeEventv",
        "_ZL17NVEventPauseEventv",
        "_Z11NVImeClosedv",
        "_ZL11NVLowMemoryv",
    };
    for (const char* n : natives) {
        void *o, *r;
        setupFn(c, n, o, r);
    }
    using JniApkFn = void (*)(void*, void*, void*);
    using ApkFn = void (*)(void*);
    using LoadFn = char* (*)(const char*);
    using TexFn = void* (*)(const char*, unsigned char*&,
                            unsigned&, unsigned&, unsigned&,
                            unsigned&);
    using KeyFn = unsigned char (*)(void*, void*, int, int, int,
                                    int);
    using CleanFn = void (*)(void*);
    using QuitFn = void (*)();
    using OnLoadFn = int (*)(void*, void*);
    using SpawnFn = void* (*)(void*);
    JniApkFn jniApk[2] = {(JniApkFn)oJniApk, (JniApkFn)rJniApk};
    ApkFn apk[2] = {(ApkFn)oApk, (ApkFn)rApk};
    LoadFn loadFn[2] = {(LoadFn)oLoad, (LoadFn)rLoad};
    TexFn texFn[2] = {(TexFn)oTex, (TexFn)rTex};
    KeyFn keyFn[2] = {(KeyFn)oKey, (KeyFn)rKey};
    CleanFn cleanFn[2] = {(CleanFn)oClean, (CleanFn)rClean};
    QuitFn quitFn[2] = {(QuitFn)oQuit, (QuitFn)rQuit};
    OnLoadFn onLoad[2] = {(OnLoadFn)oOnLoad, (OnLoadFn)rOnLoad};
    SpawnFn spawnFn[2] = {(SpawnFn)oSpawn, (SpawnFn)rSpawn};

    Sides sides;
    auto patch = [&](std::initializer_list<const char*> names,
                     void* v, bool ro, bool rr, const char* what) {
        ok &= patchSink(c, sides, oApk, rApk, names, v, ro, rr,
                        what);
    };
    patch({"malloc"}, (void*)rec_malloc, true, true, "got malloc");
    patch({"free"}, (void*)rec_free, false, true, "got free");
    patch({"memcpy"}, (void*)rec_memcpy, false, false, "got memcpy");
    patch({"__android_log_print"}, (void*)rec_android_log, true,
          true, "got log");
    patch({"pthread_getspecific"}, (void*)rec_pthread_getspecific,
          true, true, "got getspecific");
    patch({"pthread_setspecific"}, (void*)rec_pthread_setspecific,
          false, false, "got setspecific");
    patch({"pthread_key_create"}, (void*)rec_pthread_key_create,
          false, false, "got key_create");
    patch({"pthread_mutex_lock"}, (void*)rec_mutex_lock, true,
          true, "got mutex_lock");
    patch({"pthread_mutex_unlock"}, (void*)rec_mutex_unlock, true,
          true, "got mutex_unlock");
    patch({"pthread_mutex_destroy"}, (void*)rec_mutex_destroy,
          true, true, "got mutex_destroy");
    patch({"pthread_cond_broadcast"}, (void*)rec_cond_broadcast,
          true, true, "got cond_broadcast");
    patch({"pthread_cond_signal"}, (void*)rec_cond_signal, true,
          true, "got cond_signal");
    patch({"pthread_cond_destroy"}, (void*)rec_cond_destroy, true,
          true, "got cond_destroy");
    patch({"pthread_join"}, (void*)rec_pthread_join, true, true,
          "got pthread_join");
    patch({"sigemptyset"}, (void*)rec_sigemptyset, true, true,
          "got sigemptyset");
    patch({"sigaction"}, (void*)rec_sigaction, true, true,
          "got sigaction");
    patch({"AAssetManager_fromJava"},
          (void*)rec_AAssetManager_fromJava, true, true,
          "got fromJava");
    patch({"AAssetManager_open"}, (void*)rec_AAssetManager_open,
          true, true, "got asset open");
    patch({"AAsset_getLength"}, (void*)rec_AAsset_getLength, true,
          true, "got asset length");
    patch({"AAsset_getRemainingLength"},
          (void*)rec_AAsset_getRemainingLength, false, false,
          "got asset remaining");
    patch({"AAsset_read"}, (void*)rec_AAsset_read, true, true,
          "got asset read");
    patch({"_Znam"}, (void*)rec_malloc, false, false,
          "got operator new[]");
    patch({"_Znwm"}, (void*)rec_malloc, false, false,
          "got operator new");

    GlobalGuard guard;
    GlobalSlot gThiz, gLoadFile, gDataId, gLengthId, gLoadTex,
        gTexDataId, gWidthId, gHeightId, gQueue, gInitEgl,
        gMakeCur, gUnMake, gSwap, gGlobalVm, gFinish, gAssetsCap,
        gAssetsCount, gAssetsNames,
        gManager, gCaps, gFinishing, gMainThread, gKeyMap, gVm,
        gEnvKey;
    auto R = [&](uintptr_t addr,
                 std::initializer_list<const char*> rev, size_t sz,
                 const char* name, GlobalSlot& g) {
        ok &= resolveGlobal(c, addr, rev, sz, name, g, guard);
    };
    R(0x8B60C0, {"rev__ZN12_GLOBAL__N_118s_event_globalThizE"}, 8,
      "s_event_globalThiz", gThiz);
    R(0x8B60D0, {"rev__ZN12_GLOBAL__N_110s_loadFileE"}, 8,
      "s_loadFile", gLoadFile);
    R(0x8B60D8, {"rev__ZN12_GLOBAL__N_114s_event_dataIdE"}, 8,
      "s_event_dataId", gDataId);
    R(0x8B60E0, {"rev__ZN12_GLOBAL__N_116s_event_lengthIdE"}, 8,
      "s_event_lengthId", gLengthId);
    R(0x8B60E8, {"rev__ZN12_GLOBAL__N_113s_loadTextureE"}, 8,
      "s_loadTexture", gLoadTex);
    R(0x8B60F0, {"rev__ZN12_GLOBAL__N_111s_texDataIdE"}, 8,
      "s_texDataId", gTexDataId);
    R(0x8B60F8, {"rev__ZN12_GLOBAL__N_19s_widthIdE"}, 8,
      "s_widthId", gWidthId);
    R(0x8B6100, {"rev__ZN12_GLOBAL__N_110s_heightIdE"}, 8,
      "s_heightId", gHeightId);
    R(0x8B6108, {"rev__ZN12_GLOBAL__N_112s_eventQueueE"}, 0x18a8,
      "s_eventQueue", gQueue);
    R(0x8B79B0, {"rev__ZN12_GLOBAL__N_19s_initEGLE"}, 8,
      "s_initEGL", gInitEgl);
    R(0x8B79B8, {"rev__ZN12_GLOBAL__N_113s_makeCurrentE"}, 8,
      "s_makeCurrent", gMakeCur);
    R(0x8B79C0, {"rev__ZN12_GLOBAL__N_115s_unMakeCurrentE"}, 8,
      "s_unMakeCurrent", gUnMake);
    R(0x8B79C8, {"rev__ZN12_GLOBAL__N_16s_swapE"}, 8, "s_swap",
      gSwap);
    R(0x8B79D0, {"rev_globalVM"}, 8, "globalVM", gGlobalVm);
    R(0x8B81F8, {"rev__ZN12_GLOBAL__N_18s_finishE"}, 8, "s_finish",
      gFinish);
    // assetsFiles rev SRA .0/.1/.2 = capacity/count/names
    // (ukuran 4/4/8, TERAMATI nm; batch36).
    R(0x8B6098, {"rev__ZL11assetsFiles.0"}, 4, "assetsFiles.cap",
      gAssetsCap);
    R(0x8B609C, {"rev__ZL11assetsFiles.1"}, 4,
      "assetsFiles.count", gAssetsCount);
    R(0x8B60A0, {"rev__ZL11assetsFiles.2"}, 8,
      "assetsFiles.names", gAssetsNames);
    R(0x8B60B0, {"rev__ZN12_GLOBAL__N_19s_managerE"}, 8,
      "s_manager", gManager);
    R(0x8B60B8, {"rev_capsLockOn"}, 1, "capsLockOn", gCaps);
    R(0x8BDDD8, {"rev__ZN12_GLOBAL__N_118s_alreadyFinishingE"}, 1,
      "s_alreadyFinishing", gFinishing);
    R(0x8BDDE0, {"rev__ZN12_GLOBAL__N_112s_mainThreadE"}, 8,
      "s_mainThread", gMainThread);
    R(0x8BDDE8, {"rev__ZN12_GLOBAL__N_112s_keyMappingE"}, 1024,
      "s_keyMapping", gKeyMap);
    R(0x8BD520, {"rev__ZL4s_vm"}, 8, "s_vm", gVm);
    R(0x8BD528, {"rev__ZN12_GLOBAL__N_18s_envKeyE"}, 4, "s_envKey",
      gEnvKey);
    if (!ok) return;

    auto seedNv = [&](int side, Fab& fab) {
        g_jniFab = &fab;
        void* env = makeJniEnv(fab);
        g_jniEnv = env;
        g_pre.specific = env;
        gEnvKey.v<unsigned>(side) = 0xB2;
        gVm.v<void*>(side) = nullptr;
        gThiz.v<void*>(side) = fab.zeroObj(16);
        gLoadFile.v<void*>(side) = fab.zeroObj(16);
        gDataId.v<void*>(side) = fab.zeroObj(16);
        gLengthId.v<void*>(side) = fab.zeroObj(16);
        gLoadTex.v<void*>(side) = fab.zeroObj(16);
        gTexDataId.v<void*>(side) = fab.zeroObj(16);
        gWidthId.v<void*>(side) = fab.zeroObj(16);
        gHeightId.v<void*>(side) = fab.zeroObj(16);
        std::memset(gQueue.p[side], 0, 0x18a8);
        gCaps.v<unsigned char>(side) = 0;
        gFinishing.v<unsigned char>(side) = 0;
        gMainThread.v<uint64_t>(side) = 0x1234;
        std::memset(gKeyMap.p[side], 0, 1024);
        g_assetTag[side] = fab.zeroObj(16);
        g_managerTag[side] = fab.zeroObj(16);
        return env;
    };
    auto snapQueue = [&](int side) {
        unsigned char* q = static_cast<unsigned char*>(gQueue.p[side]);
        // Batch47: mask ekor NVEvent (24 byte) yang tidak
        // dipakai tipe-nya. Orig membangun event di stack
        // tanpa inisialisasi penuh lalu menyalin 24 byte;
        // rev NVEvent ev{} ternolkan. Byte ekor orig =
        // sampah stack tak tentu (batch46 key down-repeat-up
        // next/head sama, eventsHash beda), bukan perilaku.
        // Data terpakai di +4: key/touch/accel 12, char 4,
        // multi 20, size 8, quit/pause/resume/lomem 0.
        unsigned char evs[0x1800];
        std::memcpy(evs, q + 0xa8, sizeof evs);
        for (int i = 0; i < 256; ++i) {
            unsigned char* ev = evs + i * 24;
            int type = atc<int>(ev, 0);
            int used = type == 4 ? 20
                       : type == 1 || type == 3 || type == 5 ? 12
                       : type == 6 ? 8
                       : type == 2 ? 4
                                   : 0;
            std::memset(ev + 4 + used, 0, 24 - 4 - used);
        }
        out("queue next=" + num(atc<int>(q, 0)) +
            " head=" + num(atc<int>(q, 4)) + " eventsHash=" +
            hashBytes(evs, sizeof evs) +
            " caps=" + num(gCaps.v<unsigned char>(side)) +
            " finishing=" +
            num(gFinishing.v<unsigned char>(side)));
    };

    // NvAPKInit + jniNvAPKInit
    auto apkScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            seedNv(side, fab);
            gAssetsCap.v<int>(side) = 0;
            gAssetsCount.v<int>(side) = 0;
            gAssetsNames.v<void*>(side) = nullptr;
            gManager.v<void*>(side) = nullptr;
            static const char* texts[] = {
                "a.txt\nb.txt\r\nc.txt\n",
                "",
                "only.txt",
                "x\n\ny\nz",
            };
            g_pre.assetText = texts[kind < 4 ? kind : 0];
            if (kind == 4) g_pre.assetNull = 1;
            void* obj = fab.zeroObj(16);
            if (kind == 5)
                callClaimVoid(
                    [&] { jniApk[side](g_jniEnv, obj, obj); });
            else
                callClaimVoid([&] { apk[side](obj); });
            int cap = gAssetsCap.v<int>(side);
            int count = gAssetsCount.v<int>(side);
            const char** names =
                gAssetsNames.v<const char**>(side);
            std::string s = "assets cap=" + num(cap) +
                            " count=" + num(count) + " names=[";
            for (int i = 0; i < count && i < 8; ++i)
                s += strTag(names[i]) + ";";
            s += "] manager=" + ptrTag(gManager.v<void*>(side));
            out(s);
        };
    };
    script(c, {"AAssetManager_open", "assets cap="}, {},
           "NvAPKInit lines", apkScript(0));
    script(c, {"assets cap=0 count=0"}, {}, "NvAPKInit empty",
           apkScript(1));
    script(c, {"count=0"}, {}, "NvAPKInit no-newline",
           apkScript(2));
    script(c, {"count=2"}, {}, "NvAPKInit blank-line",
           apkScript(3));
    script(c, {"AAssetManager_open"}, {"AAsset_read"},
           "NvAPKInit asset-null", apkScript(4));
    script(c, {"JNI.NewGlobalRef", "assets cap="}, {},
           "jniNvAPKInit", apkScript(5));

    // NVEventLoadFile / GetTextureData
    static const unsigned char kBytes[] = "hello-nv-data";
    auto loadScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            seedNv(side, fab);
            g_pre.jniBytes = kBytes;
            g_pre.jniBytesLen = 13;
            g_pre.jniIntField[0] = kind == 1 ? 0 : 13;
            char* r = callClaim(
                [&] { return loadFn[side]("data.bin"); });
            out("loadFile rc=" + ptrTag(r) + " text=" + strTag(r));
        };
    };
    script(c, {"JNI.NewStringUTF", "loadFile rc=",
               "text=\"hello-nv-data\""},
           {}, "NVEventLoadFile", loadScript(0));
    script(c, {"text=\"\""}, {}, "NVEventLoadFile empty",
           loadScript(1));
    auto texScript = [&](int side) {
        Fab fab{side};
        seedNv(side, fab);
        g_pre.jniBytes = kBytes;
        g_pre.jniBytesLen = 13;
        g_pre.jniIntField[0] = 64;
        g_pre.jniIntField[1] = 32;
        unsigned char* data = nullptr;
        unsigned w = 0, h = 0, fmt = 0, type = 0;
        void* r = callClaim([&] {
            return texFn[side]("tex.dds", data, w, h, fmt, type);
        });
        out("getTex rc=" + ptrTag(r) + " data=" + ptrTag(data) +
            " w=" + num(w) + " h=" + num(h) +
            " fmt=" + hex32(fmt) + " type=" + hex32(type));
    };
    script(c, {"getTex rc=", "fmt=00001908", "type=00001401"}, {},
           "NVEventGetTextureData", texScript);

    // NVEventKeyEvent (urutan penting: statik cls/last*)
    auto keyScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            void* env = seedNv(side, fab);
            int* map = static_cast<int*>(gKeyMap.p[side]);
            map[29] = 27; // A
            map[20] = 67; // caps lock
            map[30] = 28; // B
            g_pre.jniStaticInt = 1; // ACTION_UP
            struct Ev { int action, code, uni, meta; };
            std::vector<Ev> evs;
            if (kind == 0) evs = {{0, 29, 0, 0}, {0, 29, 0, 0},
                                  {1, 29, 0, 0}};
            else if (kind == 1) evs = {{0, 99, 0, 0}, {0, 30, 98, 4}};
            else if (kind == 2) evs = {{3, 20, 0, 0}, {4, 20, 0, 0}};
            else if (kind == 3) evs = {{0, 300, 65, 0}};
            else evs = {{0, 29, 97, 0}};
            for (auto e : evs) {
                unsigned char r = callClaim([&] {
                    return keyFn[side](env, nullptr, e.action,
                                       e.code, e.uni, e.meta);
                });
                out("key rc=" + num(r));
            }
            snapQueue(side);
        };
    };
    script(c, {"JNI.FindClass", "queue next="}, {},
           "NVEventKeyEvent down-repeat-up", keyScript(0));
    script(c, {"queue next="}, {}, "NVEventKeyEvent unmapped-char",
           keyScript(1));
    script(c, {"caps=0"}, {}, "NVEventKeyEvent caps", keyScript(2));
    script(c, {"queue next="}, {}, "NVEventKeyEvent code>255",
           keyScript(3));
    script(c, {"queue next="}, {}, "NVEventKeyEvent unicode",
           keyScript(4));

    // NVEventCleanup / QuitAndWait
    auto cleanScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            void* env = seedNv(side, fab);
            if (kind == 1) gThiz.v<void*>(side) = nullptr;
            callClaimVoid([&] { cleanFn[side](env); });
            out("cleanup thiz=" + ptrTag(gThiz.v<void*>(side)));
            snapQueue(side);
        };
    };
    script(c, {"JNI.DeleteGlobalRef", "pthread_mutex_destroy",
               "pthread_cond_destroy"},
           {}, "NVEventCleanup", cleanScript(0));
    script(c, {"log(", "cleanup thiz=NULL"}, {},
           "NVEventCleanup null-thiz", cleanScript(1));
    auto quitScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            seedNv(side, fab);
            if (kind == 1) gFinishing.v<unsigned char>(side) = 1;
            unsigned char* q =
                static_cast<unsigned char*>(gQueue.p[side]);
            at<int>(q, 0) = 5; // next
            at<int>(q, 4) = 2; // head
            callClaimVoid([&] { quitFn[side](); });
            snapQueue(side);
        };
    };
    script(c, {"pthread_join", "queue next=6 head=5"}, {},
           "NVEventQuitAndWait", quitScript(0));
    script(c, {"queue next=5 head=2"}, {"pthread_join"},
           "NVEventQuitAndWait finishing", quitScript(1));

    // JNI_OnLoad
    auto onLoadScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            seedNv(side, fab);
            void* vm = makeJniVm(fab);
            if (kind == 1) g_pre.getEnvRet = -2;
            int r = callClaim([&] { return onLoad[side](vm, nullptr); });
            out("onLoad rc=" + num(r) +
                " globalVM=" + ptrTag(gGlobalVm.v<void*>(side)) +
                " initEGL=" + ptrTag(gInitEgl.v<void*>(side)) +
                " finish=" + ptrTag(gFinish.v<void*>(side)) +
                " swap=" + ptrTag(gSwap.v<void*>(side)) +
                " make=" + ptrTag(gMakeCur.v<void*>(side)) +
                " unmake=" + ptrTag(gUnMake.v<void*>(side)));
        };
    };
    script(c, {"JNI.RegisterNatives", "sigaction(sig=4",
               "onLoad rc=65540"},
           {}, "JNI_OnLoad", onLoadScript(0));
    script(c, {"onLoad rc=-1"}, {"JNI.RegisterNatives"},
           "JNI_OnLoad getenv-fail", onLoadScript(1));

    // NVThreadSpawnProc
    auto spawnScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            seedNv(side, fab);
            void* vm = makeJniVm(fab);
            if (kind != 2) gVm.v<void*>(side) = vm;
            unsigned char* args =
                static_cast<unsigned char*>(fab.zeroObj(0x30));
            static void* (*userFn)(void*) = [](void* d) -> void* {
                recOut("spawn userFn(data=" + ptrTag(d) + ")");
                tryMutate({1121, 1122});
                return (void*)(uintptr_t)0xB2;
            };
            void* data = fab.zeroObj(16);
            at<void*>(args, 0) = data;
            at<void*>(args, 8) = (void*)userFn;
            const char* name = kind == 1 ? "" : "nv-worker";
            std::strncpy(reinterpret_cast<char*>(args + 16), name,
                         31);
            void* r = callClaim([&] { return spawnFn[side](args); });
            out("spawn rc=" + hex32((uint32_t)(uintptr_t)r));
        };
    };
    script(c, {"JNI.FindClass", "spawn userFn",
               "VM.DetachCurrentThread"},
           {}, "NVThreadSpawnProc named", spawnScript(0));
    script(c, {"spawn userFn"}, {"JNI.FindClass"},
           "NVThreadSpawnProc unnamed", spawnScript(1));
    script(c, {"spawn userFn"}, {"VM.DetachCurrentThread"},
           "NVThreadSpawnProc no-vm", spawnScript(2));
}

// ---------------------------------------------------------- mpg123
// Handle 0xb820; rd 0xb4c8 rdat 0xb4d0 p 0xb578 err 0xb6c8
// metaflags 0xb6e0 id3buf 0xb6e4 icy 0xb7d0 (header L21/L22).
long long streamRead(void* buf, size_t n) {
    int idx = g_cnt.fdread++;
    if (idx == g_pre.streamErrAt) return -1;
    size_t avail = g_pre.streamPos < g_pre.streamLen
                       ? g_pre.streamLen - g_pre.streamPos
                       : 0;
    size_t got = n < avail ? n : avail;
    if (g_pre.streamChunk && got > g_pre.streamChunk)
        got = g_pre.streamChunk;
    if (got && buf && g_pre.stream)
        std::memcpy(buf, g_pre.stream + g_pre.streamPos, got);
    g_pre.streamPos += got;
    return (long long)got;
}
long long cbFdread(void* mh, void* buf, size_t n) {
    RecGuard recGuard;
    long long r = streamRead(buf, n);
    recOut("cb.fdread(mh=" + ptrTag(mh) + ",buf=" + ptrTag(buf) +
           ",n=" + num((long long)n) + ")=" + num(r));
    tryMutate({1200, 1201});
    return r;
}
long long cbFullread(void* mh, void* buf, long long n) {
    RecGuard recGuard;
    int idx = g_cnt.fullread++;
    long long r = g_pre.fullreadRet[idx < 8 ? idx : 7];
    if (r > 0 && buf) {
        long long fill = r < n ? r : n;
        for (long long i = 0; i < fill; ++i)
            static_cast<unsigned char*>(buf)[i] =
                (unsigned char)(i * 7 + g_pre.fullreadFill);
    }
    recOut("cb.fullread(mh=" + ptrTag(mh) + ",buf=" + ptrTag(buf) +
           ",n=" + num(n) + ")=" + num(r));
    tryMutate({1202});
    return r;
}
long long cbLseek(int fd, long long off, int whence) {
    RecGuard recGuard;
    int idx = g_cnt.lseek++;
    long long r = g_pre.lseekRet[idx < 8 ? idx : 7];
    recOut("cb.lseek(fd=" + num(fd) + ",off=" + num(off) +
           ",whence=" + num(whence) + ")=" + num(r));
    tryMutate({1203});
    return r;
}
long long cbSkip(void* mh, long long bytes) {
    RecGuard recGuard;
    long long r = g_pre.skipRet;
    recOut("cb.skip_bytes(mh=" + ptrTag(mh) +
           ",bytes=" + num(bytes) + ")=" + num(r));
    tryMutate({1204});
    return r;
}
long long cbTell(void* mh) {
    RecGuard recGuard;
    long long r = g_pre.tellRet;
    recOut("cb.tell(mh=" + ptrTag(mh) + ")=" + num(r));
    tryMutate({1205});
    return r;
}
int cbHeadRead(void* mh, unsigned long* head) {
    RecGuard recGuard;
    int r = g_pre.headReadRet;
    if (head) *head = g_pre.headReadVal;
    recOut("cb.head_read(mh=" + ptrTag(mh) +
           ",head=" + ptrTag(head) + ")=" + num(r));
    tryMutate({1206});
    return r;
}
int cbSeekFrame(void* mh, long frame) {
    RecGuard recGuard;
    int r = g_pre.seekFrameRet;
    recOut("cb.seek_frame(mh=" + ptrTag(mh) +
           ",frame=" + num(frame) + ")=" + num(r));
    tryMutate({1207, 1208});
    return r;
}
unsigned char* mpgHandle(Fab& fab) {
    unsigned char* mh =
        static_cast<unsigned char*>(fab.zeroObj(0xb820));
    unsigned char* rd =
        static_cast<unsigned char*>(fab.zeroObj(0x60));
    at<void*>(mh, 0xb4c8) = rd;
    // reader callbacks perekam
    at<void*>(rd, 0x18) = (void*)cbHeadRead;   // head_read
    at<void*>(rd, 0x28) = (void*)cbSkip;       // skip_bytes
    at<void*>(rd, 0x40) = (void*)cbSeekFrame;  // seek_frame
    at<void*>(rd, 0x48) = (void*)cbTell;       // tell
    // rdat callbacks
    at<void*>(mh, 0xb4d0 + 0x30) = (void*)cbFdread;
    at<void*>(mh, 0xb4d0 + 0x68) = (void*)cbLseek;
    at<void*>(mh, 0xb4d0 + 0x70) = (void*)cbFullread;
    at<long>(mh, 0xb578 + 8) = 0x20; // p.flags QUIET
    return mh;
}
void mpgSnap(unsigned char* mh) {
    out("mh num=" + num(atc<long>(mh, 0x9478)) +
        " playnum=" + num(atc<long>(mh, 0x9480)) +
        " err=" + num(atc<int>(mh, 0xb6c8)) +
        " meta=" + hex32((uint32_t)atc<int>(mh, 0xb6e0)) +
        " filelen=" + num(atc<long>(mh, 0xb4d0)) +
        " filepos=" + num(atc<long>(mh, 0xb4d8)) +
        " filept=" + num(atc<int>(mh, 0xb4e0)) +
        " rflags=" + hex32((uint32_t)atc<int>(mh, 0xb4f0)) +
        " rd=" + ptrTag(atc<void*>(mh, 0xb4c8)) +
        " icyNext=" + num(atc<long>(mh, 0xb7e0)) +
        " icyData=" + strTag(atc<const char*>(mh, 0xb7d0)) +
        " accurate=" + num(atc<unsigned char>(mh, 0x9490)) +
        " silent=" + num(atc<unsigned char>(mh, 0x9491)) +
        " oldhead=" + hex32((uint32_t)atc<long>(mh, 0xb440)) +
        " firsthead=" + hex32((uint32_t)atc<long>(mh, 0xb448)));
}

void case_batch2_mpg123(dt::Ctx& c) {
    void *oOpen, *rOpen, *oSeek, *rSeek, *oUpd, *rUpd, *oDo,
        *rDo, *oBuf, *rBuf, *oIcy, *rIcy;
    bool ok = true;
    ok &= claimFn(c, "INT123_open_stream", 0x2DC2B0, oOpen, rOpen);
    ok &= claimFn(c, "stream_seek_frame", 0x2EABE8, oSeek, rSeek);
    ok &= claimFn(c, "INT123_decode_update", 0x2DCC9C, oUpd, rUpd);
    ok &= claimFn(c, "do_the_seek", 0x2DECE4, oDo, rDo);
    ok &= claimFn(c, "buffered_fullread", 0x2EB5F8, oBuf, rBuf);
    ok &= claimFn(c, "icy_fullread", 0x2EAEDC, oIcy, rIcy);
    if (!ok) return;
    using OpenFn = int (*)(void*, const char*, int);
    using SeekFn = int (*)(void*, long);
    using UpdFn = int (*)(void*);
    using ReadFn = long long (*)(void*, unsigned char*, long long);
    OpenFn openFn[2] = {(OpenFn)oOpen, (OpenFn)rOpen};
    SeekFn seekFn[2] = {(SeekFn)oSeek, (SeekFn)rSeek};
    UpdFn updFn[2] = {(UpdFn)oUpd, (UpdFn)rUpd};
    UpdFn doFn[2] = {(UpdFn)oDo, (UpdFn)rDo};
    ReadFn bufFn[2] = {(ReadFn)oBuf, (ReadFn)rBuf};
    ReadFn icyFn[2] = {(ReadFn)oIcy, (ReadFn)rIcy};
    Sides sides;
    auto patch = [&](std::initializer_list<const char*> names,
                     void* v, bool ro, bool rr, const char* what) {
        ok &= patchSink(c, sides, oIcy, rIcy, names, v, ro, rr,
                        what);
    };
    patch({"malloc"}, (void*)rec_malloc, true, true, "got malloc");
    patch({"free"}, (void*)rec_free, true, true, "got free");
    patch({"memcpy"}, (void*)rec_memcpy, false, true, "got memcpy");
    patch({"memset"}, (void*)rec_memset, false, false, "got memset");
    patch({"open"}, (void*)rec_open, false, true, "got open");
    patch({"fprintf"}, (void*)rec_fprintf, false, false,
          "got fprintf");
    patch({"fwrite"}, (void*)rec_fwrite, false, false, "got fwrite");
    patch({"strerror"}, (void*)rec_strerror, false, false,
          "got strerror");
    if (!ok) return;
    // Batch48: synth plain untuk seed tabel synths
    // decode_update (setup, tidak diklaim; identitas dilog
    // ptrTag lewat registerNamed setupFn).
    void* synthPlain[4][2] = {};
    void* synthS32[4][2] = {};
    {
        const char* names[4] = {"INT123_synth_1to1",
                                "INT123_synth_2to1",
                                "INT123_synth_4to1",
                                "INT123_synth_ntom"};
        const char* names32[4] = {"INT123_synth_1to1_s32",
                                  "INT123_synth_2to1_s32",
                                  "INT123_synth_4to1_s32",
                                  "INT123_synth_ntom_s32"};
        for (int i = 0; i < 4; ++i) {
            ok &= setupFn(c, names[i], synthPlain[i][0],
                          synthPlain[i][1]);
            ok &= setupFn(c, names32[i], synthS32[i][0],
                          synthS32[i][1]);
        }
    }
    if (!ok) return;

    // INT123_open_stream
    auto openScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            unsigned char* mh = mpgHandle(fab);
            // icy.data lama: free_icy
            char* oldIcy = static_cast<char*>(heapAlloc(16));
            std::strcpy(oldIcy, "old-icy");
            at<void*>(mh, 0xb7d0) = oldIcy;
            if (kind == 1) at<long>(mh, 0xb578 + 0x128) = 8192;
            if (kind == 2) {
                at<long>(mh, 0xb578 + 8) = 0x20 | 0x100;
            }
            if (kind == 3) g_pre.openRet = -1;
            if (kind == 4) {
                g_pre.openRet = 77;
                // default_init seekable: lseek END, END-128,
                // fullread id3, lseek SET
                g_pre.lseekRet[0] = 100000;
                g_pre.lseekRet[1] = 99872;
                g_pre.lseekRet[2] = 0;
                static unsigned char stream[128];
                std::memset(stream, 0, sizeof stream);
                std::memcpy(stream, "TAG", 3);
                g_pre.stream = stream;
                g_pre.streamLen = 128;
            }
            const char* path = kind >= 3 ? "song.mp3" : nullptr;
            int fd = kind >= 3 ? -1 : 42;
            int r = callClaim(
                [&] { return openFn[side](mh, path, fd); });
            out("openStream rc=" + num(r));
            mpgSnap(mh);
            // rd init fn identitas
            unsigned char* rd = atc<unsigned char*>(mh, 0xb4c8);
            out("rd init=" + ptrTag(atc<void*>(rd, 0)) +
                " fullread=" + ptrTag(atc<void*>(rd, 0x10)));
        };
    };
    script(c, {"free(", "openStream rc=0"}, {},
           "INT123_open_stream fd", openScript(0));
    script(c, {"openStream rc=0", "icyNext=8192"}, {},
           "INT123_open_stream icy", openScript(1));
    script(c, {"openStream rc=0"}, {},
           "INT123_open_stream force-seekable", openScript(2));
    script(c, {"open(", "openStream rc=-1"}, {},
           "INT123_open_stream open-fail", openScript(3));
    script(c, {"open(", "openStream rc=0"}, {},
           "INT123_open_stream seekable-tag", openScript(4));

    // icy_fullread
    static unsigned char icyStream[512];
    auto icyScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            unsigned char* mh = mpgHandle(fab);
            for (int i = 0; i < 512; ++i)
                icyStream[i] = (unsigned char)(i & 0xff);
            g_pre.stream = icyStream;
            g_pre.streamLen = 512;
            at<long>(mh, 0xb7d8) = 16; // icy.interval
            at<long>(mh, 0xb7e0) = kind == 0 ? 100 : 4;
            if (kind == 4) at<int>(mh, 0xb4f0) = 4; // SEEKABLE
            if (kind == 5) g_pre.streamErrAt = 0;
            if (kind == 6) {
                // metadata len=1 (16 byte) sesudah 4 byte data
                icyStream[4] = 1;
                std::memcpy(icyStream + 5, "StreamTitle='x';",
                            16);
            }
            if (kind == 7) icyStream[4] = 0; // metadata kosong
            unsigned char buf[64];
            std::memset(buf, 0xEE, sizeof buf);
            long long count = kind == 1 ? 0 : kind == 2 ? -3 : 16;
            long long r = callClaim(
                [&] { return icyFn[side](mh, buf, count); });
            out("icy rc=" + num(r) + " buf=" + hashBytes(buf, 32));
            mpgSnap(mh);
        };
    };
    script(c, {"cb.fdread", "icy rc=16"}, {}, "icy_fullread plain",
           icyScript(0));
    script(c, {"icy rc=0"}, {"cb.fdread"}, "icy_fullread zero",
           icyScript(1));
    script(c, {"icy rc=0"}, {"cb.fdread"}, "icy_fullread neg",
           icyScript(2));
    script(c, {"icy rc=16"}, {}, "icy_fullread boundary",
           icyScript(3));
    script(c, {"icy rc=-1"}, {"cb.fdread"}, "icy_fullread seekable",
           icyScript(4));
    script(c, {"icy rc=-1"}, {}, "icy_fullread fdread-err",
           icyScript(5));
    script(c, {"malloc", "icy rc=16"}, {}, "icy_fullread metadata",
           icyScript(6));
    script(c, {"icy rc=16"}, {"malloc"}, "icy_fullread meta-empty",
           icyScript(7));

    // buffered_fullread
    auto bufScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            unsigned char* mh = mpgHandle(fab);
            unsigned char* bc = mh + 0xb4d0 + 0x78;
            if (kind == 0 || kind == 4) {
                // chain sudah ada: 1 buffy 32 byte
                unsigned char* buffy =
                    static_cast<unsigned char*>(fab.zeroObj(0x20));
                unsigned char* data = fab.bytes(32);
                fillPattern(data, 32, 5);
                at<void*>(buffy, 0) = data;
                at<long>(buffy, 8) = 32;
                at<long>(buffy, 0x10) = 32;
                at<void*>(bc, 0) = buffy;
                at<void*>(bc, 8) = buffy;
                at<long>(bc, 0x10) = 32;
                at<long>(bc, 0x18) = kind == 4 ? 30 : 4;
            }
            if (kind == 1) g_pre.fullreadRet[0] = 100;
            if (kind == 2) g_pre.fullreadRet[0] = -1;
            if (kind == 3) {
                g_pre.fullreadRet[0] = 4096;
                g_pre.fullreadRet[1] = 10;
            }
            if (kind == 5) g_pre.mallocNullAt = 0;
            if (kind == 5) g_pre.fullreadRet[0] = 100;
            unsigned char buf[64];
            std::memset(buf, 0xEE, sizeof buf);
            long long count = kind == 6 ? -10 : 16;
            long long r = callClaim(
                [&] { return bufFn[side](mh, buf, count); });
            out("buffered rc=" + num(r) +
                " buf=" + hashBytes(buf, 32) +
                " bcSize=" + num(atc<long>(bc, 0x10)) +
                " bcPos=" + num(atc<long>(bc, 0x18)) +
                " bcFirst=" + ptrTag(atc<void*>(bc, 0)));
            mpgSnap(mh);
        };
    };
    script(c, {"buffered rc=16"}, {"cb.fullread"},
           "buffered_fullread cached", bufScript(0));
    script(c, {"cb.fullread", "buffered rc=16"}, {},
           "buffered_fullread fill-short", bufScript(1));
    script(c, {"buffered rc=-1"}, {}, "buffered_fullread err",
           bufScript(2));
    script(c, {"buffered rc=16"}, {}, "buffered_fullread fill-full",
           bufScript(3));
    script(c, {"buffered rc=2"}, {}, "buffered_fullread eof-clamp",
           bufScript(4));
    script(c, {"buffered rc=-1"}, {}, "buffered_fullread bc-oom",
           bufScript(5));
    script(c, {"buffered rc=-1"}, {}, "buffered_fullread neg10",
           bufScript(6));

    // stream_seek_frame
    auto seekScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            unsigned char* mh = mpgHandle(fab);
            at<long>(mh, 0x9478) = kind == 0 ? 10 : 2; // num
            at<long>(mh, 0x9488) = 100;                // audio_start
            at<long>(mh, 0xb440) = 0x1234;
            at<long>(mh, 0xb448) = 0x5678;
            if (kind == 1 || kind == 2 || kind == 3) {
                at<long>(mh, 0xb578 + 8) = 0x20 | 0x200;
                at<double>(mh, 0x9508) = 417.0; // mean_framesize
            }
            if (kind == 3) {
                unsigned char* toc = fab.bytes(100, true);
                for (int i = 0; i < 100; ++i) toc[i] = (unsigned char)i;
                at<void*>(mh, 0x9498) = toc;
                at<long>(mh, 0x94f8) = 1000;  // track_frames
                at<long>(mh, 0xb4d0) = 417000; // filelen
            }
            if (kind == 4) at<int>(mh, 0xb4f0) = 4; // seekable
            g_pre.tellRet = 0;
            g_pre.skipRet = kind == 2 ? -1 : 0;
            if (kind == 1) g_pre.skipRet = 100 + 417 * 5;
            // Batch47: kind3 frame=5 -> tocpos=0, framepos=0,
            // num=2>=framepos sehingga jalur read_frame
            // langsung, skip_bytes tidak pernah dipanggil
            // (model hilang batch46, log kedua sisi sama).
            // Frame 500: tocpos=50, framepos=500>num,
            // bytepos=toc[50]/256*417000=81445; skipRet
            // harus sama bytepos agar seek lanjut.
            if (kind == 3) g_pre.skipRet = 81445;
            long frame = kind == 3 ? 500 : 5;
            int r = callClaim(
                [&] { return seekFn[side](mh, frame); });
            out("seekFrame rc=" + num(r));
            mpgSnap(mh);
        };
    };
    script(c, {"seekFrame rc=-1"}, {"cb.head_read"},
           "stream_seek_frame backward-unseekable", seekScript(0));
    script(c, {"cb.skip_bytes", "cb.head_read", "seekFrame rc=0"},
           {}, "stream_seek_frame mean-eof", seekScript(1));
    script(c, {"seekFrame rc=-1"}, {}, "stream_seek_frame skip-fail",
           seekScript(2));
    script(c, {"cb.skip_bytes", "seekFrame rc=0"}, {},
           "stream_seek_frame toc-eof", seekScript(3));
    script(c, {"seekFrame rc=0"}, {}, "stream_seek_frame plain-eof",
           seekScript(4));

    // INT123_decode_update
    auto updScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            unsigned char* mh = mpgHandle(fab);
            at<long>(mh, 0x9478) = kind == 0 ? -1 : 3; // num
            at<int>(mh, 0x9448) = 0; // sampling_frequency 44100
            at<int>(mh, 0x9434) = 3; // lay
            at<int>(mh, 0x9410) = 1; // stereo
            // af di 0xb478: encoding, encsize, channels, rate
            at<int>(mh, 0xb478) = kind == 4 ? 0x4000 : 0xd0;
            at<int>(mh, 0xb47c) = 2;
            at<int>(mh, 0xb480) = kind == 5 ? 1 : 2;
            long rate = 44100;
            if (kind == 1) rate = 22050;
            if (kind == 2) rate = 11025;
            if (kind == 3) rate = 48000;
            at<long>(mh, 0xb488) = rate;
            if (kind == 5) at<long>(mh, 0xb578 + 8) = 0x20 | 2;
            // Batch48: seed yang hilang (batch47 semua kind
            // rc=-1 kedua sisi, model hilang): audio_caps
            // pars+0x38=0xb5b0 pola fmt_all, p.down_sample
            // pars+0x18=0xb590 untuk half/quarter (freq_fit
            // memilih rate dari down_sample, bukan af.rate),
            // force_rate pars+0x10=0xb588 untuk ntom 48000,
            // tabel synths 0x91d8 (set_synth_functions/
            // find_dectype menolak tabel kosong err37), dan
            // maxoutburst=-1. Kind4 caps hanya enc idx4
            // (signed24 0x5080, bit 0x4000) agar jalur
            // outblock faktor-4 benar terlatih. Simulasi
            // host rev: semua kind rc=0, down/single sesuai
            // model. Risiko lapis berikut: malloc
            // frame_buffers di set_synth_functions.
            for (int i = 0; i < 0xf0; ++i)
                mh[0xb5b0 + i] = (unsigned char)(
                    kind == 4 ? (i % 12 == 4 ? 1 : 0)
                              : (i % 12 == 6 ? 0 : 1));
            if (kind == 1) at<int>(mh, 0xb590) = 1;
            if (kind == 2) at<int>(mh, 0xb590) = 2;
            if (kind == 3) at<long>(mh, 0xb588) = 48000;
            at<double>(mh, 0x94d0) = -1.0; // maxoutburst
            for (int t = 0; t < 4; ++t)
                for (int a = 0; a < 4; ++a)
                    for (int b = 0; b < 4; ++b)
                        at<void*>(mh, 0x91d8 +
                                           (t * 16 + a * 4 + b) * 8) =
                            b == 3 ? synthS32[a][side]
                                   : synthPlain[a][side];
            int r = callClaim([&] { return updFn[side](mh); });
            out("decodeUpdate rc=" + num(r) +
                " down=" + num(atc<int>(mh, 0x942c)) +
                " sblimit=" + num(atc<int>(mh, 0x9420)) +
                " outblock=" + num((long long)atc<size_t>(mh, 0xb498)) +
                " single=" + num(atc<int>(mh, 0x9418)) +
                " newfmt=" + num(atc<int>(mh, 4)) +
                " synth=" + ptrTag(atc<void*>(mh, 0x93f0)));
            mpgSnap(mh);
        };
    };
    script(c, {"decodeUpdate rc=-1"}, {}, "INT123_decode_update neg",
           updScript(0));
    script(c, {"decodeUpdate rc=0", "down=1"}, {},
           "INT123_decode_update half", updScript(1));
    script(c, {"down=2"}, {}, "INT123_decode_update quarter",
           updScript(2));
    script(c, {"down=3"}, {}, "INT123_decode_update ntom",
           updScript(3));
    script(c, {"decodeUpdate rc=0"}, {},
           "INT123_decode_update enc4000", updScript(4));
    script(c, {"single=1"}, {}, "INT123_decode_update mono-flag",
           updScript(5));
    script(c, {"down=0"}, {}, "INT123_decode_update full",
           updScript(6));

    // do_the_seek
    auto doScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            unsigned char* mh = mpgHandle(fab);
            at<long>(mh, 0x9478) = 10;   // num
            at<long>(mh, 0x9480) = 9;    // playnum
            at<long>(mh, 0xb4a8) = 0;    // firstframe
            at<long>(mh, 0xb4b8) = 5;    // ignoreframe target
            at<int>(mh, 0xb4a0) = 1;     // to_decode
            at<size_t>(mh, 0xb458 + 16) = 99; // buffer.fill
            at<int>(mh, 0x942c) = kind == 4 ? 3 : 0;
            unsigned char* raw = fab.bytes(256);
            fillPattern(raw, 256, 9);
            at<void*>(mh, 0x4850) = raw;
            at<int>(mh, 0x4858) = 256;
            if (kind == 1) at<long>(mh, 0xb4b8) = 10; // num==target
            if (kind == 2) at<long>(mh, 0xb4b8) = 11; // num==target-1
            if (kind == 3) g_pre.seekFrameRet = -7;
            if (kind == 5) {
                at<long>(mh, 0x9478) = -1;
                at<long>(mh, 0xb4a8) = 10;
                at<long>(mh, 0xb4b8) = 3;
            }
            int r = callClaim([&] { return doFn[side](mh); });
            out("doSeek rc=" + num(r) +
                " toDecode=" + num(atc<int>(mh, 0xb4a0)) +
                " fill=" + num((long long)atc<size_t>(mh, 0xb468)) +
                " bsnum=" + num(atc<int>(mh, 0xb438)) +
                // Batch49: bsbuf menunjuk heap recorder, mh
                // arena -- selisih mentah beda 0x100000 antar
                // sisi dari layout arena/heap saja (batch48
                // do_the_seek at-target satu-satunya beda).
                // ptrTag menormalisasi heap H+off.
                " bsbuf=" + ptrTag(atc<void*>(mh, 0xb428)) +
                " rawHash=" + hashBytes(raw, 256) +
                " bsspaceHash=" + hashBytes(mh + 0x9524, 0x1f00));
            mpgSnap(mh);
        };
    };
    script(c, {"cb.seek_frame", "doSeek rc=0"}, {}, "do_the_seek reset",
           doScript(0));
    script(c, {"doSeek rc=0"}, {"cb.seek_frame"},
           "do_the_seek at-target", doScript(1));
    script(c, {"doSeek rc=0"}, {"cb.seek_frame"},
           "do_the_seek target-1", doScript(2));
    script(c, {"doSeek rc=-7"}, {}, "do_the_seek seek-fail",
           doScript(3));
    script(c, {"doSeek rc=0"}, {}, "do_the_seek ntom", doScript(4));
    script(c, {"doSeek rc=0"}, {}, "do_the_seek before-first",
           doScript(5));
}

// ---------------------------------------------------------- DSP
unsigned char* dspDevice(Fab& fab, int numChan) {
    // Batch53: ukuran device penuh 0x16220 (seperti
    // makeDevice android batch3), bukan 0x200. Batch52
    // ReverbUpdate verb crash sig11 KEDUA sisi sebelum log
    // sink pertama; arena sesudah dev 0x200 berisi pola
    // fabrikasi, jadi field device di luar 0x200 yang
    // dibaca ReverbUpdate terbaca sebagai pointer pola.
    unsigned char* dev =
        static_cast<unsigned char*>(fab.zeroObj(0x16220));
    at<int>(dev, 0x34) = 44100; // Frequency
    at<int>(dev, 0x164) = numChan;
    const float angles[9] = {0.0f, 1.5707963f, -1.5707963f,
                             2.3561945f, -2.3561945f, 0.7853982f,
                             -0.7853982f, 3.1415927f, 0.0f};
    for (int i = 0; i < 9; ++i) {
        at<int>(dev, 0x11c + i * 4) = i;
        at<float>(dev, 0x140 + i * 4) = angles[i];
    }
    return dev;
}
void case_batch2_dsp(dt::Ctx& c, int family) {
    void *oAngle, *rAngle, *oPan, *rPan, *oRev, *rRev, *oEax,
        *rEax;
    bool ok = true;
    ok &= claimFn(c, "ComputeAngleGains", 0x311B3C, oAngle, rAngle);
    ok &= claimFn(c, "aluInitPanning", 0x313AF0, oPan, rPan);
    ok &= claimFn(c, "ReverbUpdate", 0x3043B4, oRev, rRev);
    ok &= claimFn(c, "EAXVerbProcess", 0x316434, oEax, rEax);
    if (!ok) return;
    void *oVerb, *rVerb;
    setupFn(c, "VerbProcess", oVerb, rVerb);
    using AngleFn = void (*)(void*, float*, float, float, float);
    using PanFn = void (*)(void*);
    using RevFn = void (*)(void*, void*, void*);
    using EaxFn = void (*)(void*, unsigned, const float*, float*);
    AngleFn angleFn[2] = {(AngleFn)oAngle, (AngleFn)rAngle};
    PanFn panFn[2] = {(PanFn)oPan, (PanFn)rPan};
    RevFn revFn[2] = {(RevFn)oRev, (RevFn)rRev};
    EaxFn eaxFn[2] = {(EaxFn)oEax, (EaxFn)rEax};
    Sides sides;
    auto patch = [&](std::initializer_list<const char*> names,
                     void* v, bool ro, bool rr, const char* what) {
        ok &= patchSink(c, sides, oRev, rRev, names, v, ro, rr,
                        what);
    };
    patch({"cosf"}, (void*)rec_cosf, true, true, "got cosf");
    patch({"sinf"}, (void*)rec_sinf, true, true, "got sinf");
    patch({"powf"}, (void*)rec_powf, true, true, "got powf");
    patch({"log10f"}, (void*)rec_log10f, true, true, "got log10f");
    patch({"atan2f"}, (void*)rec_atan2f, true, true, "got atan2f");
    GlobalGuard guard;
    GlobalSlot gDisable, gGain;
    ok &= resolveGlobal(c, 0x8B45FC, {"rev_L37DisableEax"}, 1,
                        "EmulateEAXReverb", gDisable, guard);
    ok &= resolveGlobal(c, 0x85DC38, {"rev_L37EffectGain"}, 4,
                        "ReverbBoost", gGain, guard);
    if (!ok) return;

    auto angleScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            // Batch50 pensiun veto zero-chan: numChan=0
            // hwidth=-0.5 orig crash sig11 sebelum log
            // (batch49 dsp f12, firstFail), rev guard return
            // -- input di luar kontrak aluInitPanning (numChan
            // selalu >=1). Diganti varian 2-chan hwidth>pi.
            int numChan = kind == 0 ? 1 : kind == 5 ? 2 : 4;
            unsigned char* dev = dspDevice(fab, numChan);
            float gains[9];
            for (int i = 0; i < 9; ++i) gains[i] = 9.0f;
            float angle = 0.0f, elev = 0.0f, gain = 1.0f;
            if (kind == 1) angle = 0.7f;
            if (kind == 2) angle = 3.0f;
            if (kind == 3) { angle = 0.7f; elev = 3.1415927f; }
            if (kind == 4) { angle = 0.7f; elev = 0.5f; gain = 2.0f; }
            if (kind == 5) { angle = 0.7f; elev = 3.2f; gain = 1.5f; }
            if (kind == 6) {
                angle = -2.0f; elev = 1.0f;
                // Batch51: chanAngles device asli selalu
                // terurut naik (aluInitPanning sort);
                // seed dspDevice tak terurut [0,pi/2,
                // -pi/2,3pi/4] di luar kontrak itu dan
                // orig gains [0.8633378,0,1,0.8934511]
                // tidak cocok model tetangga-array/wrap
                // mana pun (batch50 dsp f11 firstFail).
                // Varian neg kini seed terurut dengan
                // map permutasi yang sama; perilaku
                // orig tak-terurut BELUM TERBUKTI.
                const float sortedAng[4] = {-1.5707963f, 0.0f,
                                            1.5707963f,
                                            2.3561945f};
                const int sortedMap[4] = {2, 0, 1, 3};
                for (int i = 0; i < 4; ++i) {
                    at<int>(dev, 0x11c + i * 4) = sortedMap[i];
                    at<float>(dev, 0x140 + i * 4) =
                        sortedAng[i];
                }
            }
            callClaimVoid([&] {
                angleFn[side](dev, gains, angle, elev, gain);
            });
            out("angleGains " + floatDump(gains, 9));
        };
    };
    if (family == 0) {
    script(c, {"angleGains"}, {}, "ComputeAngleGains mono",
           angleScript(0));
    script(c, {"angleGains"}, {}, "ComputeAngleGains interp",
           angleScript(1));
    script(c, {"angleGains"}, {}, "ComputeAngleGains wrap",
           angleScript(2));
    script(c, {"angleGains"}, {}, "ComputeAngleGains elev-pi",
           angleScript(3));
    script(c, {"angleGains"}, {}, "ComputeAngleGains elev-gain",
           angleScript(4));
    script(c, {"angleGains"}, {}, "ComputeAngleGains hwidth-pi",
           angleScript(5));
    script(c, {"angleGains"}, {}, "ComputeAngleGains neg",
           angleScript(6));
    }

    auto panScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            unsigned char* dev = dspDevice(fab, 0);
            at<int>(dev, 0) = 2; // rev type capture
            at<int>(dev, 8) = 2; // orig Type capture
            const int fmts[] = {0x1500, 0x1501, 0x1503, 0x1504,
                                0x1505, 0x1506, (int)0x80000000,
                                0x1502, 0x9999};
            at<int>(dev, 0x40) = fmts[kind];
            for (int i = 0; i < 9; ++i) {
                at<int>(dev, 0x11c + i * 4) = 77;
                at<float>(dev, 0x140 + i * 4) = 9.0f;
            }
            callClaimVoid([&] { panFn[side](dev); });
            std::string s = "panning numChan=" +
                            num(atc<int>(dev, 0x164)) + " map=[";
            for (int i = 0; i < 9; ++i)
                s += num(atc<int>(dev, 0x11c + i * 4)) + ",";
            s += "] angles=" +
                 floatDump(reinterpret_cast<float*>(dev + 0x140), 9);
            out(s);
        };
    };
    const char* panNames[] = {"mono", "stereo", "quad", "5.1",
                              "6.1",  "7.1",    "side51", "rear",
                              "unknown"};
    if (family == 1)
    for (int k = 0; k < 9; ++k)
        script(c, {"panning numChan="}, {},
               std::string("aluInitPanning ") + panNames[k],
               panScript(k));

    auto revScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            unsigned char* dev = dspDevice(fab, 4);
            unsigned char* state =
                static_cast<unsigned char*>(fab.zeroObj(0x102a0));
            unsigned char* props =
                static_cast<unsigned char*>(fab.zeroObj(0xe8));
            at<unsigned>(state, 0x4c) = 4410; // period
            float* gainsPtr = fab.obj<float>(9);
            for (int i = 0; i < 9; ++i) gainsPtr[i] = 9.0f;
            at<void*>(state, 0x298) = gainsPtr;
            // Batch62: kind6 pan-norm adalah varian EAX
            // (pan 0x40=2,0), type wajib 0x8000. Lama
            // type=1 -> VerbProcess kedua sisi, log sama
            // tapi model EAXVerbProcess hilang (batch61
            // dsp 39c/4f firstFail eax-pan-norm).
            at<unsigned>(props, 0) =
                kind == 1 || kind == 2 || kind == 6
                    ? 0x8000u
                    : kind == 3 ? 7u : 1u;
            at<float>(props, 4) = 0.5f;   // density
            at<float>(props, 8) = 0.8f;   // diffusion
            at<float>(props, 0xc) = 0.6f;
            at<float>(props, 0x10) = 0.7f; // gainHF
            at<float>(props, 0x14) = 2.0f; // decayTime
            at<float>(props, 0x18) = kind == 4 ? 5.0f : 0.5f;
            at<float>(props, 0x1c) = 0.4f;
            at<float>(props, 0x20) = 0.01f;
            at<float>(props, 0x24) = 0.3f;
            at<float>(props, 0x28) = 0.02f;
            at<float>(props, 0x2c) = 0.5f;
            if (kind == 5) at<unsigned char>(props, 0x34) = 1;
            at<float>(props, 0x40) = kind == 6 ? 2.0f : 0.3f;
            at<float>(props, 0x44) = 0.0f;
            at<float>(props, 0x48) = kind == 6 ? 0.0f : 0.4f;
            at<float>(props, 0x4c) = 0.0f;
            at<float>(props, 0x50) = 0.0f;
            at<float>(props, 0x54) = 0.0f;
            at<float>(props, 0x58) = 0.1f;
            at<float>(props, 0x5c) = 0.5f;
            at<float>(props, 0x60) = 0.25f;
            at<float>(props, 0x64) = 0.5f;
            at<float>(props, 0x68) = 5000.0f;
            at<float>(props, 0xe0) = 0.9f;
            gDisable.v<unsigned char>(side) = kind == 2 ? 1 : 0;
            gGain.v<float>(side) = 1.5f;
            callClaimVoid(
                [&] { revFn[side](state, dev, props); });
            // Batch58: dump dipecah per kelompok; satu baris
            // lama terpotong di firstFail sebelum sisi rev
            // terbaca (batch57 verb @20 decay orig saja).
            out("reverb process=" + ptrTag(atc<void*>(state, 0x18)) +
                " lp=" + floatDump(
                    reinterpret_cast<float*>(state + 0x2c), 1) +
                " phase=" + num(atc<unsigned>(state, 0x48)) +
                " period=" + num(atc<unsigned>(state, 0x4c)) +
                " refl=" + num(atc<int>(state, 0x70)) +
                " late=" + num(atc<int>(state, 0x74)));
            out("reverb early=" + floatDump(
                    reinterpret_cast<float*>(state + 0x78), 5) +
                " earlyGains=" + floatDump(
                    reinterpret_cast<float*>(state + 0xe0), 9));
            out("reverb decay=" + floatDump(
                    reinterpret_cast<float*>(state + 0x128), 8) +
                " decay2=" + floatDump(
                    reinterpret_cast<float*>(state + 0x148), 8));
            out("reverb lateGains=" + floatDump(
                    reinterpret_cast<float*>(state + 0x218), 9) +
                " echo=" + floatDump(
                    reinterpret_cast<float*>(state + 0x240), 20) +
                " gainsPtr=" + floatDump(gainsPtr, 9));
        };
    };
    if (family == 2) {
    script(c, {"reverb process=fn:VerbProcess"}, {},
           "ReverbUpdate verb", revScript(0));
    script(c, {"reverb process=fn:EAXVerbProcess", "atan2f(y="}, {},
           "ReverbUpdate eax", revScript(1));
    script(c, {"reverb process=fn:VerbProcess"}, {},
           "ReverbUpdate eax-disabled", revScript(2));
    script(c, {"reverb process=NULL"}, {},
           "ReverbUpdate other-type", revScript(3));
    script(c, {"reverb process=fn:VerbProcess"}, {},
           "ReverbUpdate decay-ratio-big", revScript(4));
    script(c, {"log10f(x="}, {}, "ReverbUpdate air-limit",
           revScript(5));
    script(c, {"reverb process=fn:EAXVerbProcess"}, {},
           "ReverbUpdate eax-pan-norm", revScript(6));
    }

    auto eaxScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            unsigned char* state =
                static_cast<unsigned char*>(fab.zeroObj(0x102a0));
            const size_t masks[] = {0x38, 0x60, 0x90, 0xa0, 0xb0,
                                    0xc0, 0x108, 0x148, 0x158,
                                    0x168, 0x178, 0x1a8, 0x1b8,
                                    0x1c8, 0x1d8, 0x258, 0x248};
            const size_t bufs[] = {0x40, 0x68, 0x98, 0xa8, 0xb8,
                                   0xc8, 0x110, 0x150, 0x160,
                                   0x170, 0x180, 0x1b0, 0x1c0,
                                   0x1d0, 0x1e0, 0x260, 0x250};
            for (int i = 0; i < 17; ++i) {
                at<unsigned>(state, masks[i]) = 1023;
                float* buf = fab.obj<float>(1024);
                for (int j = 0; j < 1024; ++j)
                    buf[j] = ((j + i * 13) % 17 - 8) * 0.01f;
                at<void*>(state, bufs[i]) = buf;
            }
            at<float>(state, 0x2c) = 0.3f;
            at<unsigned>(state, 0x48) = 10;
            at<unsigned>(state, 0x4c) = 4410;
            at<float>(state, 0x50) = 100.0f;
            at<float>(state, 0x54) = 0.01f;
            at<float>(state, 0x58) = 50.0f;
            at<int>(state, 0x70) = 20;
            at<int>(state, 0x74) = 40;
            at<float>(state, 0x78) = 0.5f;
            for (int k = 0; k < 4; ++k) {
                at<float>(state, 0x7c + k * 4) = 0.2f + 0.1f * k;
                at<int>(state, 0xd0 + k * 4) = 10 + k * 7;
                at<int>(state, 0x118 + k * 4) = 15 + k * 9;
                at<float>(state, 0x138 + k * 4) = 0.3f;
                at<int>(state, 0x188 + k * 4) = 12 + k * 5;
                at<float>(state, 0x198 + k * 4) = 0.4f;
                at<int>(state, 0x1e8 + k * 4) = 30 + k * 11;
                at<float>(state, 0x1f8 + k * 4) = 0.2f;
                at<float>(state, 0x208 + k * 4) = 0.01f * k;
            }
            at<float>(state, 0x128) = 0.6f;
            at<float>(state, 0x12c) = 0.8f;
            at<float>(state, 0x130) = 0.25f;
            at<float>(state, 0x134) = 0.1f;
            for (int i = 0; i < 9; ++i) {
                at<float>(state, 0xe0 + i * 4) = 0.1f * (i + 1);
                at<float>(state, 0x218 + i * 4) = 0.05f * (9 - i);
            }
            at<float>(state, 0x240) = 1.0f;
            at<float>(state, 0x268) = 0.4f;
            at<float>(state, 0x26c) = 0.25f;
            at<float>(state, 0x270) = 0.3f;
            at<int>(state, 0x274) = 100;
            at<int>(state, 0x278) = 50;
            at<float>(state, 0x27c) = 0.2f;
            at<float>(state, 0x284) = 0.1f;
            at<float>(state, 0x288) = 3.0f;
            at<unsigned>(state, 0x290) = 500;
            unsigned samples = kind == 0 ? 0 : (kind == 1 || kind == 4) ? 1 : 64;
            float in[64];
            for (int i = 0; i < 64; ++i)
                // Batch65 kind4: 1 sampel input nol,
                // isolasi state-driven vs input-driven.
                in[i] = kind == 4 ? 0.0f
                        : kind == 3 && i == 0
                            ? 1.0f
                            : ((i % 9) - 4) * 0.05f;
            float* outBuf = fab.obj<float>(9 * 2048);
            for (int i = 0; i < 9 * 2048; ++i) outBuf[i] = 0.0f;
            callClaimVoid(
                [&] { eaxFn[side](state, samples, in, outBuf); });
            // Batch63 diagnostik: layout out stride 2048
            // per kanal; dump lama hanya melihat kanal 0.
            // Kepala tiap kanal membedakan pre[3] (kanal
            // 3) dari selisih out0 yang BELUM TERBUKTI.
            float chanHead[9];
            for (int ch = 0; ch < 9; ++ch)
                chanHead[ch] = outBuf[ch * 2048];
            out("eax chanHead=" + floatDump(chanHead, 9) +
                " out=" + floatDump(outBuf, 9 * 64) +
                " offset=" + num(atc<unsigned>(state, 0x290)) +
                " phase=" + num(atc<unsigned>(state, 0x48)) +
                " depth=" + floatDump(
                    reinterpret_cast<float*>(state + 0x58), 1));
        };
    };
    // Batch64: model lama "eax out=" basi sesudah dump
    // chanHead batch63 -> failure zero palsu (model hilang).
    if (family == 3) {
    script(c, {"eax chanHead=", "offset=500"}, {"cosf(x="},
           "EAXVerbProcess zero", eaxScript(0));
    script(c, {"cosf(x=", "offset=501"}, {},
           "EAXVerbProcess one", eaxScript(1));
    script(c, {"offset=564"}, {}, "EAXVerbProcess 64",
           eaxScript(2));
    script(c, {"offset=564"}, {}, "EAXVerbProcess impulse",
           eaxScript(3));
    script(c, {"cosf(x=", "offset=501"}, {},
           "EAXVerbProcess one-zero", eaxScript(4));
    }
}

// ---------------------------------------------------------- png
uint32_t crc32png(const unsigned char* data, size_t n,
                  uint32_t crc = 0xffffffffu) {
    for (size_t i = 0; i < n; ++i) {
        crc ^= data[i];
        for (int k = 0; k < 8; ++k)
            crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1u)));
    }
    return crc;
}
std::string pngSummary(const unsigned char* data, size_t n,
                       int side, void* uncompFn) {
    if (!data || n < 8) return "png=none";
    static const unsigned char sig[8] = {137, 80, 78, 71,
                                         13,  10, 26, 10};
    if (std::memcmp(data, sig, 8) != 0) return "png=badsig";
    std::string s = "png[";
    std::vector<unsigned char> idat;
    size_t pos = 8;
    while (pos + 12 <= n) {
        uint32_t len = (uint32_t)data[pos] << 24 |
                       (uint32_t)data[pos + 1] << 16 |
                       (uint32_t)data[pos + 2] << 8 | data[pos + 3];
        if (pos + 12 + len > n) { s += "trunc;"; break; }
        char type[5] = {0, 0, 0, 0, 0};
        std::memcpy(type, data + pos + 4, 4);
        uint32_t stored = (uint32_t)data[pos + 8 + len] << 24 |
                          (uint32_t)data[pos + 9 + len] << 16 |
                          (uint32_t)data[pos + 10 + len] << 8 |
                          data[pos + 11 + len];
        uint32_t calc = crc32png(data + pos + 4, 4 + len) ^
                        0xffffffffu;
        s += type;
        s += ":" + num(len) + (stored == calc ? ":crcOK;" : ":crcBAD;");
        if (std::memcmp(type, "IDAT", 4) == 0)
            idat.insert(idat.end(), data + pos + 8,
                        data + pos + 8 + len);
        if (std::memcmp(type, "IHDR", 4) == 0 && len >= 13) {
            const unsigned char* h = data + pos + 8;
            uint32_t w = (uint32_t)h[0] << 24 | (uint32_t)h[1] << 16 |
                         (uint32_t)h[2] << 8 | h[3];
            uint32_t ht = (uint32_t)h[4] << 24 |
                          (uint32_t)h[5] << 16 |
                          (uint32_t)h[6] << 8 | h[7];
            s += "ihdr=" + num(w) + "x" + num(ht) +
                 "bd=" + num(h[8]) + "ct=" + num(h[9]) + ";";
        }
        pos += 12 + len;
        if (std::memcmp(type, "IEND", 4) == 0) break;
    }
    s += "]";
    if (!idat.empty() && uncompFn) {
        static unsigned char dest[65536];
        unsigned long destLen = sizeof dest;
        using Uncomp = int (*)(unsigned char*, unsigned long*,
                               const unsigned char*, unsigned long);
        int r = ((Uncomp)uncompFn)(dest, &destLen, idat.data(),
                                   idat.size());
        s += " inflate rc=" + num(r) + " len=" + num((long long)destLen) +
             " hash=" + (r == 0 ? hashBytes(dest, destLen)
                                : std::string("-"));
    }
    (void)side;
    return s;
}
std::vector<unsigned char> makePng(int w, int h, int bitDepth,
                                   int colorType,
                                   const unsigned char* raw,
                                   size_t rawLen,
                                   const unsigned char* plte = nullptr,
                                   size_t plteLen = 0) {
    std::vector<unsigned char> out = {137, 80, 78, 71,
                                      13,  10, 26, 10};
    auto chunk = [&](const char* type,
                     const unsigned char* data, size_t n) {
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
    // zlib stored block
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
std::vector<unsigned char> g_pngCapture;
void pngWriteCb(void* pngPtr, unsigned char* data, size_t n) {
    RecGuard recGuard;
    recOut("pngWriteCb(png=" + ptrTag(pngPtr) +
           ",n=" + num((long long)n) + ")");
    g_pngCapture.insert(g_pngCapture.end(), data, data + n);
    tryMutate({1300, 1301});
}
void pngFlushCb(void* pngPtr) {
    RecGuard recGuard;
    recOut("pngFlushCb(png=" + ptrTag(pngPtr) + ")");
    tryMutate({1302});
}
void imageSnap(unsigned char* image) {
    out("image ver=" + num(atc<unsigned>(image, 8)) +
        " w=" + num(atc<unsigned>(image, 0xc)) +
        " h=" + num(atc<unsigned>(image, 0x10)) +
        " fmt=" + hex32(atc<unsigned>(image, 0x14)) +
        " flags=" + hex32(atc<unsigned>(image, 0x18)) +
        " cmap=" + num(atc<unsigned>(image, 0x1c)) +
        " warn=" + num(atc<unsigned>(image, 0x20)) +
        " msg=" + strTag(reinterpret_cast<const char*>(image + 0x24)));
}

void case_batch2_png(dt::Ctx& c) {
    void *oMem, *rMem, *oMain, *rMain, *oFile, *rFile, *o16,
        *r16, *o8, *r8, *oBegin, *rBegin, *oHead, *rHead;
    bool ok = true;
    ok &= claimFn(c, "png_image_write_memory", 0x2A6EC8, oMem,
                  rMem);
    ok &= claimFn(c, "png_image_write_main", 0x2A7000, oMain,
                  rMain);
    ok &= claimFn(c, "png_image_write_to_file", 0x2A791C, oFile,
                  rFile);
    ok &= claimFn(c, "png_write_image_16bit", 0x2A7AC4, o16, r16);
    ok &= claimFn(c, "png_write_image_8bit", 0x2A7C38, o8, r8);
    ok &= claimFn(c, "png_image_begin_read_from_file", 0x295B78,
                  oBegin, rBegin);
    ok &= claimFn(c, "png_image_read_header", 0x295A80, oHead,
                  rHead);
    if (!ok) return;
    void *oWInit, *rWInit, *oSafe, *rSafe, *oFree, *rFree,
        *oSetWrite, *rSetWrite, *oIhdr, *rIhdr, *oWInfo, *rWInfo,
        *oWEnd, *rWEnd, *oRInit, *rRInit, *oMemRead, *rMemRead,
        *oUncomp, *rUncomp;
    ok &= setupFn(c, "png_image_write_init", oWInit, rWInit);
    ok &= setupFn(c, "png_safe_execute", oSafe, rSafe);
    ok &= setupFn(c, "png_image_free", oFree, rFree);
    ok &= setupFn(c, "png_set_write_fn", oSetWrite, rSetWrite);
    ok &= setupFn(c, "png_set_IHDR", oIhdr, rIhdr);
    ok &= setupFn(c, "png_write_info", oWInfo, rWInfo);
    ok &= setupFn(c, "png_write_end", oWEnd, rWEnd);
    ok &= setupFn(c, "png_image_read_init", oRInit, rRInit);
    ok &= setupFn(c, "png_image_memory_read", oMemRead, rMemRead);
    ok &= setupFn(c, "uncompress", oUncomp, rUncomp);
    if (!ok) return;
    using CtrlFn = int (*)(void*);
    using SafeFn = int (*)(void*, CtrlFn, void*);
    using InitFn = int (*)(void*);
    using FreeFn = void (*)(void*);
    using FileFn = int (*)(void*, const char*, int, const void*,
                           int, const void*);
    using BeginFn = int (*)(void*, const char*);
    CtrlFn memFn[2] = {(CtrlFn)oMem, (CtrlFn)rMem};
    CtrlFn mainFn[2] = {(CtrlFn)oMain, (CtrlFn)rMain};
    CtrlFn bit16Fn[2] = {(CtrlFn)o16, (CtrlFn)r16};
    CtrlFn bit8Fn[2] = {(CtrlFn)o8, (CtrlFn)r8};
    CtrlFn headFn[2] = {(CtrlFn)oHead, (CtrlFn)rHead};
    SafeFn safeFn[2] = {(SafeFn)oSafe, (SafeFn)rSafe};
    InitFn wInit[2] = {(InitFn)oWInit, (InitFn)rWInit};
    InitFn rInit[2] = {(InitFn)oRInit, (InitFn)rRInit};
    FreeFn freeFn[2] = {(FreeFn)oFree, (FreeFn)rFree};
    FileFn fileFn[2] = {(FileFn)oFile, (FileFn)rFile};
    BeginFn beginFn[2] = {(BeginFn)oBegin, (BeginFn)rBegin};
    void* uncomp[2] = {oUncomp, rUncomp};
    Sides sides;
    auto patch = [&](std::initializer_list<const char*> names,
                     void* v, bool ro, bool rr, const char* what) {
        ok &= patchSink(c, sides, oFile, rFile, names, v, ro, rr,
                        what);
    };
    patch({"fopen"}, (void*)rec_fopen, false, false, "got fopen");
    patch({"fclose"}, (void*)rec_fclose, false, false,
          "got fclose");
    patch({"fflush"}, (void*)rec_fflush, false, false,
          "got fflush");
    patch({"ferror"}, (void*)rec_ferror, false, false,
          "got ferror");
    patch({"remove"}, (void*)rec_remove, false, false,
          "got remove");
    if (!ok) return;

    const char* kDir =
        "/sdcard/Android/data/com.evilnathan.gtasareversed.test/files";
    auto makeImage = [&](Fab& fab, unsigned fmt, unsigned flags,
                         unsigned w = 4, unsigned h = 3) {
        unsigned char* image =
            static_cast<unsigned char*>(fab.zeroObj(0x68));
        at<unsigned>(image, 8) = 1; // version
        at<unsigned>(image, 0xc) = w;
        at<unsigned>(image, 0x10) = h;
        at<unsigned>(image, 0x14) = fmt;
        at<unsigned>(image, 0x18) = flags;
        return image;
    };

    // write_memory / write_main
    auto writeScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            struct Spec { unsigned fmt; int convert; int stride; };
            const Spec specs[] = {
                {0x00, 0, 0},  {0x02, 0, 0},  {0x03, 0, 0},
                {0x01, 0, 0},  {0x13, 0, 0},  {0x23, 0, 0},
                {0x06, 0, 0},  {0x07, 0, 0},  {0x07, 1, 0},
                {0x05, 0, 0},  {0x03, 0, 20}, {0x03, 0, -16},
                {0x0a, 0, 0},  {0x03, 0, 4},  {0xff, 0, 0},
            };
            Spec sp = specs[kind];
            unsigned char* image = makeImage(
                fab, sp.fmt, kind == 2 ? 2u : 0u);
            if (kind == 12) at<unsigned>(image, 0x1c) = 4;
            int initRc = wInit[side](image);
            unsigned char* pixels = fab.bytes(512);
            fillPattern(pixels, 512, 3);
            unsigned char* cmap = fab.bytes(64);
            fillPattern(cmap, 64, 11);
            unsigned char* memory = fab.bytes(65536);
            std::memset(memory, 0, 65536);
            unsigned char* ctrl =
                static_cast<unsigned char*>(fab.zeroObj(0x58));
            at<void*>(ctrl, 0) = image;
            at<void*>(ctrl, 8) = pixels;
            at<int>(ctrl, 0x10) = sp.stride;
            at<void*>(ctrl, 0x18) = kind == 12 ? cmap : nullptr;
            at<int>(ctrl, 0x20) = sp.convert;
            at<void*>(ctrl, 0x40) = memory;
            at<size_t>(ctrl, 0x48) = 65536;
            // Batch49: kind ganjil memanggil write_main
            // langsung, tapi write_main tidak memasang write
            // fn (itu kerja write_memory) -- png_ptr write_fn
            // null -> abort sig6 KEDUA sisi sebelum log apa
            // pun (batch48 png f11, pertama rgb8). Pasang
            // capture callback seperti bitsScript; ringkasan
            // dari capture, bukan memory/output_bytes.
            bool useMain = (kind % 2) != 0;
            if (useMain) {
                unsigned char* opaque =
                    atc<unsigned char*>(image, 0);
                void* pngPtr = opaque ? atc<void*>(opaque, 0)
                                      : nullptr;
                g_pngCapture.clear();
                using SetWrite = void (*)(void*, void*, void*,
                                          void*);
                ((SetWrite)(side ? rSetWrite : oSetWrite))(
                    pngPtr, nullptr, (void*)pngWriteCb,
                    (void*)pngFlushCb);
            }
            int r = callClaim([&] {
                return safeFn[side](
                    image, useMain ? mainFn[side] : memFn[side],
                    ctrl);
            });
            size_t outBytes = useMain
                                  ? g_pngCapture.size()
                                  : atc<size_t>(ctrl, 0x50);
            const unsigned char* outData =
                useMain ? g_pngCapture.data() : memory;
            out("write init=" + num(initRc) + " rc=" + num(r) +
                " outBytes>0=" + num(outBytes > 0 ? 1 : 0) + " " +
                pngSummary(outData, outBytes, side,
                           uncomp[side]));
            imageSnap(image);
            freeFn[side](image);
        };
    };
    const char* writeNames[] = {
        "gray8", "rgb8", "rgba8-fast", "ga8", "bgra", "argb",
        "rgb16", "rgba16", "rgba16-convert", "ga16", "stride",
        "neg-stride", "colormap", "bad-stride", "bad-format"};
    for (int k = 0; k < 15; ++k)
        script(c, {"write init=1"}, {},
               std::string("png_image_write ") + writeNames[k],
               writeScript(k));

    // write_image_8bit/16bit langsung
    auto bitsScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            unsigned fmt = kind == 0 ? 0x07 : 0x03;
            unsigned char* image = makeImage(fab, fmt, 0);
            wInit[side](image);
            unsigned char* opaque = atc<unsigned char*>(image, 0);
            void* pngPtr = atc<void*>(opaque, 0);
            void* infoPtr = atc<void*>(opaque, 8);
            g_pngCapture.clear();
            using SetWrite = void (*)(void*, void*, void*, void*);
            using SetIhdr = void (*)(void*, void*, unsigned,
                                     unsigned, int, int, int, int,
                                     int);
            using WriteInfo = void (*)(void*, void*);
            using WriteEnd = void (*)(void*, void*);
            ((SetWrite)(side ? rSetWrite : oSetWrite))(
                pngPtr, nullptr, (void*)pngWriteCb,
                (void*)pngFlushCb);
            ((SetIhdr)(side ? rIhdr : oIhdr))(
                pngPtr, infoPtr, 4, 3, kind == 0 ? 16 : 8,
                6, 0, 0, 0);
            ((WriteInfo)(side ? rWInfo : oWInfo))(pngPtr, infoPtr);
            unsigned char* pixels = fab.bytes(512);
            fillPattern(pixels, 512, 7);
            unsigned char* rowBuf = fab.bytes(256);
            std::memset(rowBuf, 0, 256);
            unsigned char* ctrl =
                static_cast<unsigned char*>(fab.zeroObj(0x58));
            at<void*>(ctrl, 0) = image;
            at<void*>(ctrl, 8) = pixels;
            at<void*>(ctrl, 0x28) = pixels;
            at<long long>(ctrl, 0x30) =
                kind == 0 ? 4 * 4 * 2 : 4 * 4;
            at<void*>(ctrl, 0x38) = rowBuf;
            int r = callClaim([&] {
                return safeFn[side](
                    image, kind == 0 ? bit16Fn[side] : bit8Fn[side],
                    ctrl);
            });
            ((WriteEnd)(side ? rWEnd : oWEnd))(pngPtr, infoPtr);
            out("bits rc=" + num(r) + " " +
                pngSummary(g_pngCapture.data(), g_pngCapture.size(),
                           side, uncomp[side]) +
                " rowBuf=" + hashBytes(rowBuf, 64));
            imageSnap(image);
            freeFn[side](image);
        };
    };
    script(c, {"pngWriteCb", "bits rc=1"}, {},
           "png_write_image_16bit", bitsScript(0));
    script(c, {"pngWriteCb", "bits rc=1"}, {},
           "png_write_image_8bit", bitsScript(1));

    // write_to_file
    auto fileScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            unsigned char* image = makeImage(fab, 0x03, 0);
            if (kind == 2) at<unsigned>(image, 8) = 99;
            unsigned char* pixels = fab.bytes(512);
            fillPattern(pixels, 512, 3);
            // Batch50: path SAMA kedua sisi (skrip jalan
            // sekuensial, file dibaca+dihapus sesudahnya).
            // Nama orig/rev beda membuat fopen log beda @0
            // murni artefak oracle (batch49 png f5).
            std::string path =
                std::string(kDir) + "/batch2_png.png";
            if (kind == 1) path = "/nonexistent-dir-xyz/x.png";
            int r = callClaim([&] {
                return fileFn[side](
                    image, kind == 3 ? nullptr : path.c_str(), 0,
                    kind == 4 ? nullptr : pixels, 0, nullptr);
            });
            out("writeFile rc=" + num(r));
            if (kind == 0) {
                FILE* f = std::fopen(path.c_str(), "rb");
                std::vector<unsigned char> data;
                if (f) {
                    unsigned char buf[4096];
                    size_t got;
                    while ((got = std::fread(buf, 1, sizeof buf, f)) >
                           0)
                        data.insert(data.end(), buf, buf + got);
                    std::fclose(f);
                }
                out(pngSummary(data.data(), data.size(), side,
                               uncomp[side]));
                std::remove(path.c_str());
            }
            imageSnap(image);
        };
    };
    script(c, {"writeFile rc=1", "IHDR"}, {},
           "png_image_write_to_file", fileScript(0));
    script(c, {"writeFile rc=0"}, {},
           "png_image_write_to_file bad-path", fileScript(1));
    script(c, {"writeFile rc=0"}, {},
           "png_image_write_to_file bad-version", fileScript(2));
    script(c, {"writeFile rc=0"}, {},
           "png_image_write_to_file null-name", fileScript(3));
    script(c, {"writeFile rc=0"}, {},
           "png_image_write_to_file null-buffer", fileScript(4));

    // begin_read_from_file
    auto beginScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            unsigned char* image =
                static_cast<unsigned char*>(fab.zeroObj(0x68));
            at<unsigned>(image, 8) = kind == 5 ? 99 : 1;
            // raw scanlines: filter byte + row
            unsigned char raw[128];
            std::memset(raw, 0, sizeof raw);
            struct Spec { int bd, ct, rowBytes; };
            const Spec specs[] = {{8, 0, 4}, {8, 2, 12}, {8, 6, 16},
                                  {8, 3, 4}, {16, 0, 8}, {8, 2, 12}};
            Spec sp = specs[kind < 6 ? kind : 0];
            size_t rawLen = 0;
            for (int y = 0; y < 3; ++y) {
                raw[rawLen++] = 0;
                for (int i = 0; i < sp.rowBytes; ++i)
                    raw[rawLen++] = (unsigned char)(y * 31 + i * 7);
            }
            static const unsigned char plte[] = {255, 0, 0, 0, 255,
                                                 0,   0, 0, 255};
            std::vector<unsigned char> png = makePng(
                4, 3, sp.bd, sp.ct, raw, rawLen,
                sp.ct == 3 ? plte : nullptr, sp.ct == 3 ? 9 : 0);
            // Batch51: path sama kedua sisi (sekuensial,
            // ditulis ulang + dihapus per sisi), pola
            // write_to_file batch50. Nama orig/rev beda
            // membuat fopen log beda @0 murni artefak
            // oracle (batch50 png f4, firstFail gray8).
            std::string path =
                std::string(kDir) + "/batch2_read.png";
            if (kind == 4) path = "/nonexistent-dir-xyz/x.png";
            if (kind != 4 && kind != 5) {
                FILE* f = std::fopen(path.c_str(), "wb");
                if (f) {
                    std::fwrite(png.data(), 1, png.size(), f);
                    std::fclose(f);
                } else {
                    out("setup: tidak bisa menulis png uji");
                }
            }
            int r = callClaim([&] {
                return beginFn[side](
                    image, kind == 6 ? nullptr : path.c_str());
            });
            out("beginRead rc=" + num(r));
            imageSnap(image);
            freeFn[side](image);
            std::remove(path.c_str());
        };
    };
    const char* beginNames[] = {"gray8", "rgb8", "rgba8",
                                "palette", "bad-path", "bad-version",
                                "null-name"};
    for (int k = 0; k < 7; ++k)
        script(c, {"beginRead rc="}, {},
               std::string("png_image_begin_read_from_file ") +
                   beginNames[k],
               beginScript(k));

    // read_header langsung
    auto headScript = [&](int kind) {
        return [&, kind](int side) {
            Fab fab{side};
            unsigned char* image =
                static_cast<unsigned char*>(fab.zeroObj(0x68));
            at<unsigned>(image, 8) = 1;
            int initRc = rInit[side](image);
            unsigned char raw[64];
            std::memset(raw, 0, sizeof raw);
            size_t rawLen = 0;
            for (int y = 0; y < 3; ++y) {
                raw[rawLen++] = 0;
                for (int i = 0; i < 12; ++i)
                    raw[rawLen++] = (unsigned char)(y * 31 + i * 7);
            }
            std::vector<unsigned char> png =
                makePng(4, 3, 8, 2, raw, rawLen);
            if (kind == 1) png.resize(20); // truncated
            if (kind == 2) png[0] = 0;     // bad signature
            unsigned char* mem = fab.bytes(png.size());
            std::memcpy(mem, png.data(), png.size());
            unsigned char* opaque = atc<unsigned char*>(image, 0);
            at<void*>(opaque, 0x18) = mem;
            at<size_t>(opaque, 0x20) = png.size();
            unsigned char* pngPtr = atc<unsigned char*>(opaque, 0);
            at<void*>(pngPtr, 0x138) =
                side ? rMemRead : oMemRead; // read_data_fn
            at<void*>(pngPtr, 0x140) = image; // io_ptr
            int r = callClaim([&] {
                return safeFn[side](image, headFn[side], image);
            });
            out("readHeader init=" + num(initRc) +
                " rc=" + num(r));
            imageSnap(image);
            freeFn[side](image);
        };
    };
    script(c, {"readHeader init=1 rc=1"}, {},
           "png_image_read_header", headScript(0));
    script(c, {"readHeader init=1 rc=0"}, {},
           "png_image_read_header truncated", headScript(1));
    script(c, {"readHeader init=1 rc=0"}, {},
           "png_image_read_header bad-sig", headScript(2));
}

} // namespace batch2lib

DT_TEST(batch2, case_batch2_trio,
        "_Z15jpeg_fdct_floatPf",
        "_Z23jpeg_make_c_derived_tblP20jpeg_compress_structhiPP13c_derived_tbl",
        "_Z29NvCreateTextureFromHHDDSImageRK12NVHHDDSImagehPiS2_PhS3_") { batch2lib::case_batch2_trio(c); }
DT_TEST(batch2, case_batch2_alc,
        "alc_init",
        "alcSetThreadContext",
        "alcGetDeviceReferenceCount",
        "alcCaptureCloseDevice",
        "alcCaptureStart",
        "alcCaptureStop",
        "alcCaptureSamples") { batch2lib::case_batch2_alc(c); }
DT_TEST(batch2, case_batch2_alsource,
        "alSourcePlayv",
        "alSourcePausev",
        "alSourceStopv",
        "alSourceRewindv",
        "alSourceUnqueueBuffers") { batch2lib::case_batch2_alsource(c); }
DT_TEST(batch2, case_batch2_nv,
        "Java_com_nvidia_devtech_NvEventQueueActivity_jniNvAPKInit",
        "_Z9NvAPKInitP8_jobject",
        "_Z15NVEventLoadFilePKc",
        "_Z21NVEventGetTextureDataPKcRPhRjS3_S3_S3_",
        "_ZL15NVEventKeyEventP7_JNIEnvP8_jobjectiiii",
        "_ZL14NVEventCleanupP7_JNIEnv",
        "_ZL18NVEventQuitAndWaitv",
        "JNI_OnLoad",
        "_ZL17NVThreadSpawnProcPv") { batch2lib::case_batch2_nv(c); }
DT_TEST(batch2, case_batch2_mpg123,
        "INT123_open_stream",
        "stream_seek_frame",
        "INT123_decode_update",
        "do_the_seek",
        "buffered_fullread",
        "icy_fullread") { batch2lib::case_batch2_mpg123(c); }
// Batch64: split per-simbol, pensiun veto gabungan dsp.
DT_TEST(batch2, case_batch2_dsp_angle, "ComputeAngleGains") {
    batch2lib::case_batch2_dsp(c, 0);
}
DT_TEST(batch2, case_batch2_dsp_pan, "aluInitPanning") {
    batch2lib::case_batch2_dsp(c, 1);
}
DT_TEST(batch2, case_batch2_dsp_rev, "ReverbUpdate") {
    batch2lib::case_batch2_dsp(c, 2);
}
DT_TEST(batch2, case_batch2_dsp_eax, "EAXVerbProcess") {
    batch2lib::case_batch2_dsp(c, 3);
}
DT_TEST(batch2, case_batch2_png,
        "png_image_write_memory",
        "png_image_write_main",
        "png_image_write_to_file",
        "png_write_image_16bit",
        "png_write_image_8bit",
        "png_image_begin_read_from_file",
        "png_image_read_header") { batch2lib::case_batch2_png(c); }
