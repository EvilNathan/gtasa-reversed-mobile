// Differential A/B BATCH4 RenderWare: 24 simbol, 7 case,
// 10.456 byte. HEAD 937a7a8 saat ditulis; verified
// 12.636/18.265, ADB offline.
//
// Audit TERAMATI (ledger + regex DT_TEST gen_includes.py):
// RenderWare 2.341 baris, verified 818, sisa reversed belum
// terklaim sesudah batch3 = 37 baris. File ini mengklaim 24
// simbol di bawah; sisa sesudah file ini 13 baris. Tiap
// simbol tepat 1 baris ledger, status `reversed`, subsystem
// RenderWare, literal mangled di DT_TEST dan body case,
// dipanggil + dibedakan oracle log sink + return + snapshot
// hash ternormalisasi + model-check hadir/absen.
//
// Alasan baru per keluarga (penilaian ulang batch1-3):
// (1) _rwGLHandleBlend badannya PLT-only (emu_glEnable/
//     Disable terklaim wave19) atas RenderState statik +
//     raster/dbEntry fabrikasi; klaimnya di file ini membuka
//     _rwOpenGLSetRenderState/NoExtras yang direct-bl ke
//     sana (callee batch ini jalan ASLI kedua sisi), sink
//     PLT lain + virtual Select/SetWrap/SetMipMode fabrikasi
//     direkam. Antrean RenderQueue inlined teramati sebagai
//     kata antrean fabrikasi + mutex/Process/Flush perekam.
// (2) SetTargetCoords/DropAlt/InitializeShaderCloset/
//     rqCleanup: sink PLT terklaim/terklaim-batch3
//     (InitShaderCache tail), global fabrikasi, virtual
//     DeleteResource fabrikasi; argumen bool SetTargetCoords
//     yang diabaikan dan p rqCleanup yang tak disentuh
//     dibedakan eksplisit.
// (3) GraphicsThread/RenderQueue::Initialize: loop dispatch
//     tidak langsung kini di-oracle dengan antrean fabrikasi
//     (callback perintah perekam), Process/Reset inlined di
//     orig vs PLT terklaim di rev jalan ASLI kedua sisi
//     (sink mutex di dalamnya direkam), ctor RenderQueue
//     direct verified jalan asli, OS thread/semaphore sink
//     perekam preset + mutasi Kill/paused dinyatakan.
//     Tidak ada thread/GL hidup.
// (4) _rxChaseDependencies: _PropDownElimPath direct
//     terklaim batch2 jalan asli; PipelineCalc/stalac/radix
//     sink perekam dengan arena fabrikasi sekuensial
//     (tite turun, mite naik, dinyatakan). HeapFreeBlocks-
//     NewEntry: rwrealloc callback engine fabrikasi preset.
// (5) FullyLoad: LoadFullTexture direct terklaim batch2 +
//     LoadPNG direct terklaim batch1 jalan asli, sink PNG
//     di seberangnya direkam. WorldSectorRender/
//     PipelineInit x2/ReinstanceCB/DrawStored: sink PLT
//     terklaim direkam, identitas callback privateData
//     dicek per sisi (bukan hanya tag DSO).
// (6) Plant cache: _CalcDistanceSqrToEntity diklaim file
//     ini membuka _ColEntityCache_Update; AddEntry/
//     ReleaseEntry direct terklaim batch2, CalculateWind-
//     Bending direct verified, _ProcessEntry direct
//     terklaim batch3 jalan asli; sink PLT di seberang
//     (grass/ambient/GetColModel/matrix/transform/memmgr/
//     reference/scan) direkam. Sektor CWorld fabrikasi
//     hanya jendela yang disentuh skrip yang di-seed.
// (7) ClumpAtomicGtaStreamRead: stream sekuensial fabrikasi
//     + sink PLT verified direkam.
//
// Ditolak per simbol tetap ditolak, TIDAK diklaim (13):
// _rwOpenGLRasterRenderFast (12 B forwarding konstan),
// RQ_CheckError (trap/OS_DebugBreak belum terklaim),
// RQ_Command_rqSwapBuffers (4 B gate), rqDebugMarker
// (12 B gate), ES2RQShaderBinding::Setup (44 B forwarding
// + store), RQ_Command_rqBuildShader (jalur trap brk,
// hanya parsial), ES2BindActiveTextures (4 B gate),
// RQTexture D0 (4 B trap), RxRenderStateVectorGetDefault-
// RenderStateVector (gate engineStatus + error),
// textureCompare (orig fault: dataPtr dibaca dari 0x8,
// staticOffsets terlipat null), customCarPipelineSetup-
// AtomicCB (4 B gate), CCustomBuildingRenderer
// Initialise/Shutdown (gate dua panggilan). Gate/skeleton/
// seberang sink tidak diklaim.
//
// Setup gagal eksplisit bila fn klaim/callee orig bukan
// base+alamat ledger persis, fn rev/callee rev hilang, slot
// GOT callee-asli PLT tidak menunjuk target persis, slot
// GOT sink orig tidak menunjuk target ledger (atau null
// untuk UND/libc), slot sink/global hilang di salah satu
// DSO, global rev hilang, atau storage global tumpang-
// tindih. Slot GOT disaring R_AARCH64_JUMP_SLOT/GLOB_DAT.
// Global orig di-seed in-place base+alamat, rev via
// rev_<nama> (statik rev__ZL...); disimpan + dipulihkan
// utuh sesudah case. Isi seberang sink TIDAK diklaim;
// perekam identik kedua DSO menggantikannya dengan preset
// + fabrikasi yang dinyatakan di header case. Mutasi
// perekam sekali per skrip + reentransi claim bersarang di
// tiap case; hasil sink ditangkap sebelum mutasi.
//
// Bukti badan: disasm/dynsym/relokasi libGTASA.so ab39a4ce
// (SHA-256 ab39a4ce9f3e83ef8a54e7772b42fd86772ab720e30eb
// 4f50ce38fb79a073355), alamat+ukuran sama ledger; hash
// terkunci 12527bfd BELUM TERBUKTI untuk rincian slot ini.
// Tanpa divergensi terbukti dari disasm, tanpa fix source.
//
// BELUM TERBUKTI: file ini belum dijalankan di perangkat
// (ADB offline); verified tidak naik karena file ini
// ditulis. Integrator: regen cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py; case yang lulus
// menaikkan tepat simbol daftarnya.
#define _GNU_SOURCE 1
#include "../framework.h"
#include <cstdarg>
#include <cstdint>
#include <csignal>
#include <csetjmp>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <functional>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>
namespace batch4rw {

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

constexpr int kNumFab = 32;
constexpr size_t kFabSize = 0x1000;
alignas(16) static unsigned char g_fab[2][kNumFab][kFabSize];
int g_side = 0;
constexpr int kMaxClaim = 16;
void* g_claimFn[2][kMaxClaim] = {};
int g_nClaim = 0;
bool g_inClaim = false;
bool g_inRecorder = false;
std::function<void(int)> g_mutFn;
int g_mutSink = -1;
int g_mutAt = 1;
int g_mutMode = 0;
bool g_mutated = false;
uintptr_t g_base[3] = {};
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
    const char* revName;
    bool staticLocal;
    size_t snapOff;
    size_t snapSize;
};
constexpr int kMaxGlob = 48;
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
std::string globTag(const void* p) {
    const unsigned char* q =
        reinterpret_cast<const unsigned char*>(p);
    for (int i = 0; i < g_nGlob; ++i) {
        const unsigned char* base = glob(g_side, i);
        if (q >= base && q < base + g_gdesc[i].size)
            return "G" + num(i) + "+0x" +
                   num((long long)(q - base));
    }
    return "";
}
std::string ptrTag(const void* p) {
    FlagGuard fg_;
    if (!p) return "NULL";
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    // Batch66: nilai 32-bit sentinel/out-int bukan
    // pointer (port batch65); pointer A/B >4GB.
    if (v < 0x100000000ull)
        return "int" + num((long long)v);
    const unsigned char* q =
        reinterpret_cast<const unsigned char*>(p);
    for (int i = 0; i < kNumFab; ++i) {
        const unsigned char* base = g_fab[g_side][i];
        if (q >= base && q < base + kFabSize)
            return "F" + num(i) + "+0x" +
                   num((long long)(q - base));
    }
    std::string gt = globTag(p);
    if (!gt.empty()) return gt;
    for (int i = 0; i < g_nClaim; ++i)
        if (p == g_claimFn[g_side][i])
            return "claim" + num(i);
    if (inStack(v)) return "STACK";
    if (inDso(v)) return "DSO";
    return "asing";
}
std::string strTag(const char* s) {
    FlagGuard fg_;
    if (!s) return "NULL";
    std::string r = "\"";
    for (int i = 0; i < 64 && s[i]; ++i)
        r += (s[i] >= 32 && s[i] < 127) ? s[i] : '?';
    return r + "\"";
}
// Batch66 port normBuf+snapx dari test_batch_renderware
// (batch65): scan pointer semua offset byte, bukan hanya
// kelipatan 8; pointer tak-sejajar (struct packed/entry
// stride ganjil) lolos normalisasi lama -> snapdiff
// barstate/texworld/plant/clump walau log arg sama.
// Batch67: rentang fabrikasi TIDAK diperluas. Array
// fabrikasi hanya kNumFab*kFabSize=0x10000; rentang
// 0x200000 menelan g_vt (BSS sesudah g_fab, di-seed ke
// fab[i][0]) sehingga indeks fabrikasi semu berbeda
// antar sisi (snapx f0@3:04/02 batch66). Pointer di
// luar array jatuh ke kode DSO yang sama kedua sisi.
// log arg sama. Deteksi dari salinan asli, kode tag
// ditulis ke buffer hash. snapx menamai byte pertama
// beda sesudah kurung snap bila masih divergen.
std::vector<unsigned char> normBuf(const unsigned char* p,
                                   size_t n) {
    FlagGuard fg_;
    std::vector<unsigned char> orig(p, p + n);
    std::vector<unsigned char> buf = orig;
    for (size_t off = 0; off + 8 <= n; ++off) {
        uintptr_t w;
        std::memcpy(&w, orig.data() + off, 8);
        if (w < 0x100000000ull || (w >> 48)) continue;
        uint64_t code = 0;
        const unsigned char* q =
            reinterpret_cast<const unsigned char*>(w);
        const unsigned char* fabBase = g_fab[g_side][0];
        if (q >= fabBase &&
            q < fabBase + kNumFab * kFabSize) {
            size_t rel = (size_t)(q - fabBase);
            code = 0xFAB0000000000000ull |
                   (uint64_t)(rel / kFabSize) << 20 |
                   (uint64_t)(rel % kFabSize);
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
    return buf;
}
uint64_t hashNorm(const unsigned char* p, size_t n) {
    FlagGuard fg_;
    std::vector<unsigned char> buf = normBuf(p, n);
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
int g_snapSeq = 0;
std::vector<std::vector<std::pair<std::string,
                                  std::vector<unsigned char>>>>
    g_origSnaps;
std::string snap() {
    FlagGuard fg_;
    std::vector<std::pair<std::string,
                          std::vector<unsigned char>>>
        segs;
    std::string s = "g[";
    for (int i = 0; i < g_nGlob; ++i) {
        size_t sn = g_gdesc[i].snapSize ? g_gdesc[i].snapSize
                                        : g_gdesc[i].size;
        if (i) s += ",";
        const unsigned char* gp =
            glob(g_side, i) + g_gdesc[i].snapOff;
        s += hashTag(gp, sn);
        segs.push_back({"g" + num(i), normBuf(gp, sn)});
    }
    s += "]f[";
    for (int i = 0; i < kNumFab; ++i) {
        if (i) s += ",";
        s += hashTag(g_fab[g_side][i], kFabSize);
        segs.push_back(
            {"f" + num(i), normBuf(g_fab[g_side][i], kFabSize)});
    }
    s += "]";
    int seq = g_snapSeq++;
    if (g_side == 0) {
        if (seq < 128) {
            if ((int)g_origSnaps.size() <= seq)
                g_origSnaps.resize(seq + 1);
            g_origSnaps[seq] = segs;
        }
    } else if (seq < (int)g_origSnaps.size()) {
        const auto& orig = g_origSnaps[seq];
        for (size_t i = 0; i < segs.size() && i < orig.size();
             ++i) {
            const auto& a = orig[i].second;
            const auto& b = segs[i].second;
            size_t n = a.size() < b.size() ? a.size() : b.size();
            size_t off = 0;
            while (off < n && a[off] == b[off]) ++off;
            if (off < n || a.size() != b.size()) {
                char buf[96];
                std::snprintf(
                    buf, sizeof buf, " snapx=%s@%zu:%02x/%02x",
                    segs[i].first.c_str(), off,
                    off < a.size() ? a[off] : 0,
                    off < b.size() ? b[off] : 0);
                s += buf;
                break;
            }
        }
    }
    return s;
}

// ------------------------------------------------------------ sinks
enum Sink {
    kGlEnable, kGlDisable, kShareResource, kRenderingEntry,
    kHandleEnh, kMutexObtain, kMutexRelease, kAllowFog,
    kFogEnabled, kFogSetup, kQueueProcess, kQueueFlush,
    kGlColor4f, kIm2DFuncs, kVertex3f, kTexCoord2f,
    kRTSelect, kRTClear, kMemset, kInitShaderCache,
    kThreadMake, kThreadUnmake, kThreadSetValue,
    kThreadSleep, kSemaphorePost, kSetSafeIdx, kSetSafeVtx,
    kOpNew, kOpDelete, kThreadLaunch, kSemaphoreCreate, kMutexCreate,
    kIsLowSpec, kMalloc, kCalcUnique, kStalacTite,
    kStalacMite, kRwError, kRwErrorSet, kRadixSort,
    kEngineRealloc, kGetPNGFilename, kRtPNGRead,
    kFindRasterFormat, kRasterCreate, kRasterSetFromImage,
    kRasterDestroy, kTextureSetRaster, kTextureCreate,
    kTextureSetName, kImageDestroy, kWorldSectorRender,
    kAtomicSphere, kFrustumTest, kPipelineInit, kReinstance,
    kDrawStored, kDrawStoredSep, kGrassScan, kGrassCam,
    kAmbientR, kAmbientG, kAmbientB, kGrassWind,
    kClearScanCodes, kGetColModel, kMatrixMulVec,
    kTransformPoint, kRegisterRef, kCleanUpRef,
    kMemMgrMalloc, kMemMgrFree, kProcTriRemoved,
    kSurfProps, kRand, kGuardAcquire, kGuardRelease,
    kStreamFindChunk, kStreamRead, kAtomicCreate,
    kAtomicSetFrame, kAtomicSetGeometry, kGeometryStreamRead,
    kGeometryDestroy, kAtomicDestroy, kVirt, kCb,
    kNumSinks
};
const char* kSinkName[kNumSinks] = {
    "emu_glEnable", "emu_glDisable", "ArraysGetShareResource",
    "RenderingTextureEntry", "HandleTextureEnhancements",
    "OS_MutexObtain", "OS_MutexRelease", "AllowDistanceFog",
    "DistanceFogSetEnabled", "DistanceFogSetup",
    "RenderQueueProcess", "RenderQueueFlush", "emu_glColor4f",
    "Im2DSetVertexFuncs", "emu_glVertex3f", "emu_glTexCoord2f",
    "RTSelect", "RTClear", "memset", "InitShaderCache",
    "OS_ThreadMakeCurrent", "OS_ThreadUnmakeCurrent",
    "OS_ThreadSetValue", "OS_ThreadSleep", "OS_SemaphorePost",
    "RQIndexSetSafe", "RQVertexSetSafe", "opNew", "opDelete",
    "OS_ThreadLaunch", "OS_SemaphoreCreate", "OS_MutexCreate",
    "IsLowSpecDevice", "malloc", "PipelineCalcUnique",
    "StalacTiteAlloc", "StalacMiteAlloc", "_rwerror",
    "RwErrorSet", "RadixSort", "engineRealloc",
    "GetPNGFilename", "RtPNGImageRead", "RwImageFindRasterFormat",
    "RwRasterCreate", "RwRasterSetFromImage", "RwRasterDestroy",
    "RwTextureSetRaster", "RwTextureCreate", "RwTextureSetName",
    "RwImageDestroy", "RpWorldSectorRender",
    "RpAtomicGetWorldBoundingSphere", "RwCameraFrustumTestSphere",
    "_rxOpenGLAllInOnePipelineInit", "_rxOpenGLReinstance",
    "emu_ArraysDrawStored", "emu_ArraysDrawStoredSeparate",
    "GrassSetScanCode", "GrassSetCameraPos", "GetAmbientRed",
    "GetAmbientGreen", "GetAmbientBlue", "GrassSetWindBending",
    "CWorldClearScanCodes", "GetColModel", "MatrixMulVec",
    "TransformPoint", "RegisterReference", "CleanUpOldReference",
    "CMemoryMgrMalloc", "CMemoryMgrFree", "ProcessTriangleRemoved",
    "GetSurfProperties", "rand", "guardAcquire", "guardRelease",
    "RwStreamFindChunk", "RwStreamRead", "RpAtomicCreate",
    "RpAtomicSetFrame", "RpAtomicSetGeometry",
    "RpGeometryStreamRead", "RpGeometryDestroy", "RpAtomicDestroy",
    "VirtCb", "Cb"};
int g_count[kNumSinks] = {};
unsigned char g_seq[16384] = {};
size_t g_seqLen = 0;
size_t g_seqPos = 0;
void setSeq(const void* p, size_t n) {
    if (n > sizeof g_seq) n = sizeof g_seq;
    if (p && n) std::memcpy(g_seq, p, n);
    g_seqLen = n;
    g_seqPos = 0;
}
size_t seqRead(void* dst, size_t n) {
    size_t avail = g_seqPos < g_seqLen ? g_seqLen - g_seqPos : 0;
    size_t k = n < avail ? n : avail;
    if (dst && k) std::memcpy(dst, g_seq + g_seqPos, k);
    g_seqPos += k;
    return k;
}
uint32_t g_chunkLen = 12;
bool g_virtInt = false;
int g_cbAdvance = 8;
float g_centre[3] = {0, 0, 0};
// Arena stalac fabrikasi: tite turun dari ujung F30, mite
// naik dari awal F30; failAt = hitungan alloc yang gagal.
int g_arenaFab = 30;
size_t g_titeOff = 0x1000;
size_t g_miteOff = 0;
int g_stalacFailAt = -1;
int g_stalacCount = 0;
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
template <typename Fn> void invokeClaim(int idx, Fn&& fn) {
    // Batch64 breadcrumb + fault guard (lihat faultHandler).
    std::fprintf(stderr, "b64crumb claim=%d side=%d\n", idx,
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
        out("FAULT claim=" + num(idx) +
            " sig=" + num((int)g_faultSig) +
            " addr=" + ptrTag(g_faultAddr));
        return;
    }
    if (haveHandlers) {
        g_faultDepth = depth + 1;
        g_faultArmed = 1;
    }
    g_inClaim = true;
    g_inRecorder = false;
    fn(g_claimFn[g_side][idx]);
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
void rec_OpDelete(void* p) {
    bool active_ = recActive();
    RecGuard guard_;
    if (!active_ || isHeapPtr(p)) {
        if (isHeapPtr(p)) realOpDelete(p);
        return;
    }
    ++g_count[kOpDelete];
    logSink(kOpDelete, "p=" + ptrTag(p));
    maybeMutate(kOpDelete);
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
// Recorder generik per signature. Hasil preset ditangkap
// sebelum mutasi; log sesudah semantik tulis sink.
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
template <int S> void recVI(int a) {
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
template <int S> void recVPP(void* p, void* q) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[S];
    logSink(S, "p=" + ptrTag(p) + ",q=" + ptrTag(q));
    maybeMutate(S);
}
template <int S> void recVPU(void* p, uint32_t a) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[S];
    logSink(S, "p=" + ptrTag(p) + ",a=" + num(a));
    maybeMutate(S);
}
template <int S> void recVII(int a, int b) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[S];
    logSink(S, "a=" + num(a) + ",b=" + num(b));
    maybeMutate(S);
}
template <int S> void recVIII(int a, int b, int c) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[S];
    logSink(S, "a=" + num(a) + ",b=" + num(b) + ",c=" + num(c));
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
template <int S> void recVFFF(float a, float b, float c) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[S];
    logSink(S, "a=" + fhex(a) + ",b=" + fhex(b) + ",c=" +
                   fhex(c));
    maybeMutate(S);
}
template <int S> void recVFF(float a, float b) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[S];
    logSink(S, "a=" + fhex(a) + ",b=" + fhex(b));
    maybeMutate(S);
}
template <int S> void recVF(float a) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[S];
    logSink(S, "a=" + fhex(a));
    maybeMutate(S);
}
template <int S> int recI0() {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[S];
    int ret = retInt(S);
    logSink(S, "ret=" + num(ret));
    maybeMutate(S);
    return ret;
}
template <int S> int recIP(void* p) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[S];
    int ret = retInt(S);
    logSink(S, "p=" + ptrTag(p) + ",ret=" + num(ret));
    maybeMutate(S);
    return ret;
}
template <int S> int recIPP(void* p, void* q) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[S];
    int ret = retInt(S);
    logSink(S, "p=" + ptrTag(p) + ",q=" + ptrTag(q) +
                   ",ret=" + num(ret));
    maybeMutate(S);
    return ret;
}
template <int S> void* recP0() {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[S];
    void* ret = retPtr(S);
    logSink(S, "ret=" + ptrTag(ret));
    maybeMutate(S);
    return ret;
}
template <int S> void* recPP(void* p) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[S];
    void* ret = retPtr(S);
    logSink(S, "p=" + ptrTag(p) + ",ret=" + ptrTag(ret));
    maybeMutate(S);
    return ret;
}
template <int S> void* recPU(unsigned long n) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[S];
    void* ret = retPtr(S);
    logSink(S, "n=" + num((long long)n) +
                   ",ret=" + ptrTag(ret));
    maybeMutate(S);
    return ret;
}
template <int S> float recF0() {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0.0f;
    ++g_count[S];
    float ret = 0.125f * (float)(retInt(S) + 1);
    logSink(S, "ret=" + fhex(ret));
    maybeMutate(S);
    return ret;
}
template <int S> void recVL(uint64_t a) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[S];
    logSink(S, "a=" + num((long long)a));
    maybeMutate(S);
}
template <int S> void recVLU(uint64_t a, uint32_t b) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[S];
    logSink(S, "a=" + num((long long)a) + ",b=" + num(b));
    maybeMutate(S);
}
void rec_FogSetup(float a, float b, float c, float d,
                  float e) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kFogSetup];
    logSink(kFogSetup, "a=" + fhex(a) + ",b=" + fhex(b) +
                           ",c=" + fhex(c) + ",d=" + fhex(d) +
                           ",e=" + fhex(e));
    maybeMutate(kFogSetup);
}
void rec_RTSelect(void* p, bool b) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kRTSelect];
    logSink(kRTSelect,
            "p=" + ptrTag(p) + ",b=" + num(b ? 1 : 0));
    maybeMutate(kRTSelect);
}
void rec_RTClear(uint32_t flags, float* color, float depth,
                 int stencil) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kRTClear];
    std::string cs = color ? fhex(color[0]) + "/" +
                                 fhex(color[1]) + "/" +
                                 fhex(color[2]) + "/" +
                                 fhex(color[3])
                           : "NULL";
    logSink(kRTClear, "flags=" + num(flags) + ",color=" + cs +
                          ",depth=" + fhex(depth) +
                          ",stencil=" + num(stencil));
    maybeMutate(kRTClear);
}
void* rec_Memset(void* dst, int v, size_t n) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return realMemset(dst, v, n);
    ++g_count[kMemset];
    if (dst && n) realMemset(dst, v, n);
    logSink(kMemset, "dst=" + ptrTag(dst) + ",v=" + num(v) +
                         ",n=" + num((long long)n));
    maybeMutate(kMemset);
    return dst;
}
void* rec_ThreadLaunch(void* fn, void* arg, uint32_t stack,
                       const char* name, int a, int prio) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kThreadLaunch];
    void* ret = retPtr(kThreadLaunch);
    logSink(kThreadLaunch,
            "fn=" + ptrTag(fn) + ",arg=" + ptrTag(arg) +
                ",stack=" + num(stack) +
                ",name=" + strTag(name) + ",a=" + num(a) +
                ",prio=" + num(prio) +
                ",ret=" + ptrTag(ret));
    maybeMutate(kThreadLaunch);
    return ret;
}
void* rec_MutexCreate(const char* name) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kMutexCreate];
    void* ret = retPtr(kMutexCreate);
    logSink(kMutexCreate, "name=" + strTag(name) +
                              ",ret=" + ptrTag(ret));
    maybeMutate(kMutexCreate);
    return ret;
}
void* rec_StalacTite(uint32_t size) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kStalacTite];
    ++g_stalacCount;
    void* ret = nullptr;
    size_t rounded = (size + 7) & ~(size_t)7;
    if (g_stalacCount != g_stalacFailAt &&
        rounded <= g_titeOff - g_miteOff) {
        g_titeOff -= rounded;
        ret = fab(g_side, g_arenaFab) + g_titeOff;
    }
    logSink(kStalacTite, "size=" + num(size) +
                             ",ret=" + ptrTag(ret));
    maybeMutate(kStalacTite);
    return ret;
}
void* rec_StalacMite(uint32_t size) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kStalacMite];
    ++g_stalacCount;
    void* ret = nullptr;
    size_t rounded = (size + 7) & ~(size_t)7;
    if (g_stalacCount != g_stalacFailAt &&
        rounded <= g_titeOff - g_miteOff) {
        ret = fab(g_side, g_arenaFab) + g_miteOff;
        g_miteOff += rounded;
    }
    logSink(kStalacMite, "size=" + num(size) +
                             ",ret=" + ptrTag(ret));
    maybeMutate(kStalacMite);
    return ret;
}
int rec_RwError(int code, ...) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[kRwError];
    int ret = retInt(kRwError);
    // Argumen variadic (nama fabrikasi/int) sengaja tidak
    // dicatat: kode + RwErrorSet sesudahnya yang dibandingkan.
    logSink(kRwError, "code=" + num(code) + ",ret=" + num(ret));
    maybeMutate(kRwError);
    return ret;
}
void rec_RwErrorSet(void* p) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kRwErrorSet];
    int plugin = 0, code = 0;
    if (p) {
        plugin = reinterpret_cast<int*>(p)[0];
        code = reinterpret_cast<int*>(p)[1];
    }
    logSink(kRwErrorSet, "plugin=" + num(plugin) +
                             ",code=" + num(code));
    maybeMutate(kRwErrorSet);
}
void rec_RadixSort(void* base, uint32_t n, uint32_t sz,
                   uint32_t a, uint32_t b, uint32_t c) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kRadixSort];
    // Sink seberang tidak diklaim; urutan tidak diubah
    // (skrip memakai <=1 entri kepala / urutan seed).
    logSink(kRadixSort, "base=" + ptrTag(base) +
                            ",n=" + num(n) + ",sz=" + num(sz) +
                            ",a=" + num(a) + ",b=" + num(b) +
                            ",c=" + num(c));
    maybeMutate(kRadixSort);
}
void* rec_EngineRealloc(void* p, size_t n) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kEngineRealloc];
    void* ret = retPtr(kEngineRealloc);
    logSink(kEngineRealloc, "p=" + ptrTag(p) +
                                ",n=" + num((long long)n) +
                                ",ret=" + ptrTag(ret));
    maybeMutate(kEngineRealloc);
    return ret;
}
// Member TextureDatabase: arg pertama this, bukan buf.
// Recorder lama menulis "tex.png" ke objek db dan
// melog buffer stack sebagai name (garbage/empty).
void rec_GetPNGFilename(void* self, char* buf,
                        const char* name) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kGetPNGFilename];
    if (buf) std::strcpy(buf, "tex.png");
    std::string bt = ptrTag(buf);
    if (bt == "asing") bt = "stack";
    logSink(kGetPNGFilename, "this=" + ptrTag(self) +
                                 ",buf=" + bt +
                                 ",name=" + strTag(name));
    maybeMutate(kGetPNGFilename);
}
void* rec_RtPNGRead(const char* name) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kRtPNGRead];
    void* ret = retPtr(kRtPNGRead);
    logSink(kRtPNGRead, "name=" + strTag(name) +
                            ",ret=" + ptrTag(ret));
    maybeMutate(kRtPNGRead);
    return ret;
}
int rec_FindRasterFormat(void* img, int type, int* w, int* h,
                         int* d, int* f) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[kFindRasterFormat];
    int ret = retInt(kFindRasterFormat);
    if (w) *w = 4;
    if (h) *h = 2;
    if (d) *d = 32;
    if (f) *f = 0x504;
    logSink(kFindRasterFormat,
            "img=" + ptrTag(img) + ",type=" + num(type) +
                ",ret=" + num(ret));
    maybeMutate(kFindRasterFormat);
    return ret;
}
void* rec_RasterCreate(int w, int h, int d, int f) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kRasterCreate];
    void* ret = retPtr(kRasterCreate);
    logSink(kRasterCreate,
            "w=" + num(w) + ",h=" + num(h) + ",d=" + num(d) +
                ",f=" + num(f) + ",ret=" + ptrTag(ret));
    maybeMutate(kRasterCreate);
    return ret;
}
void rec_TextureSetName(void* p, const char* name) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kTextureSetName];
    logSink(kTextureSetName, "p=" + ptrTag(p) +
                                 ",name=" + strTag(name));
    maybeMutate(kTextureSetName);
}
void rec_GrassCam(const float* v) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kGrassCam];
    logSink(kGrassCam, "v=" + fhex(v[0]) + "/" + fhex(v[1]) +
                           "/" + fhex(v[2]));
    maybeMutate(kGrassCam);
}
void rec_MatrixMulVec(float* out, void* mat, const float* v) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kMatrixMulVec];
    if (out)
        for (int i = 0; i < 3; ++i) out[i] = g_centre[i];
    logSink(kMatrixMulVec,
            "out=" + ptrTag(out) + ",mat=" + ptrTag(mat) +
                ",v=" + fhex(v[0]) + "/" + fhex(v[1]) + "/" +
                fhex(v[2]));
    maybeMutate(kMatrixMulVec);
}
void rec_TransformPoint(float* out, void* tr,
                        const float* v) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kTransformPoint];
    if (out)
        for (int i = 0; i < 3; ++i) out[i] = g_centre[i];
    logSink(kTransformPoint,
            "out=" + ptrTag(out) + ",tr=" + ptrTag(tr) +
                ",v=" + fhex(v[0]) + "/" + fhex(v[1]) + "/" +
                fhex(v[2]));
    maybeMutate(kTransformPoint);
}
int rec_StreamFindChunk(void* s, uint32_t type, uint32_t* len,
                        uint32_t* ver) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[kStreamFindChunk];
    int ret = retInt(kStreamFindChunk);
    if (len) *len = g_chunkLen;
    if (ver) *ver = 0x36003;
    logSink(kStreamFindChunk,
            "s=" + ptrTag(s) + ",type=" + num(type) +
                ",ret=" + num(ret));
    maybeMutate(kStreamFindChunk);
    return ret;
}
uint32_t rec_StreamRead(void* s, void* buf, uint32_t n) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[kStreamRead];
    uint32_t ret = (uint32_t)seqRead(buf, n);
    logSink(kStreamRead,
            "s=" + ptrTag(s) + ",buf=" + ptrTag(buf) +
                ",n=" + num(n) + ",ret=" + num(ret) +
                ",pos=" + num((long long)g_seqPos));
    maybeMutate(kStreamRead);
    return ret;
}
void rec_DrawStoredSep(uint64_t a, uint64_t b, uint32_t c,
                       uint32_t d, uint32_t e) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kDrawStoredSep];
    logSink(kDrawStoredSep,
            "a=" + num((long long)a) +
                ",b=" + num((long long)b) + ",c=" + num(c) +
                ",d=" + num(d) + ",e=" + num(e));
    maybeMutate(kDrawStoredSep);
}
int rec_Reinstance(void* obj, void* mesh, void* inst, int a,
                   void* cb) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[kReinstance];
    int ret = retInt(kReinstance);
    logSink(kReinstance,
            "obj=" + ptrTag(obj) + ",mesh=" + ptrTag(mesh) +
                ",inst=" + ptrTag(inst) + ",a=" + num(a) +
                ",cb=" + ptrTag(cb) + ",ret=" + num(ret));
    maybeMutate(kReinstance);
    return ret;
}
// Callback virtual fabrikasi: satu perekam per slot vtable.
template <int Slot>
void* rec_Virt(void* self, long a, long b) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kVirt];
    void* ret = g_virtInt
                    ? reinterpret_cast<void*>(
                          (long)retInt(kVirt))
                    : retPtr(kVirt);
    // Batch66: slot6 = RQTexture::Select(uint32 stage);
    // a stage int, b register sampah. Slot lain tetap.
    if (Slot == 6)
        logSink(kVirt, "slot=6,this=" + ptrTag(self) +
                           ",stage=" + num((long long)a) +
                           ",ret=" + ptrTag(ret));
    else
        logSink(kVirt, "slot=" + num(Slot) +
                           ",this=" + ptrTag(self) +
                           ",a=" + ptrTag((void*)a) +
                           ",b=" + ptrTag((void*)b) +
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
// Callback perintah RenderQueue fabrikasi: majukan kursor
// payload sebesar g_cbAdvance (semantik dinyatakan).
void rec_Cb(char*& p) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kCb];
    logSink(kCb, "p=" + ptrTag(p));
    p += g_cbAdvance;
    maybeMutate(kCb);
}
// Callback render atomic fabrikasi.
void* rec_AtomicCb(void* a) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kCb];
    logSink(kCb, "atomic=" + ptrTag(a));
    maybeMutate(kCb);
    return a;
}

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
// Batch67: guard teardown/setup per item. Crash agregat
// batch66 (texdb/misc/matfx/emu) tidak tertangkap guard
// script, jadi fault save/restore global atau GOT harus
// tidak membunuh case: item lain tetap direstore dan
// fault dicatat ke stderr (bukan log A/B, agar tidak
// mengasimetriskan log; case tetap fail lewat hasil
// script/snap yang tidak utuh bila restore gagal).
template <typename Fn>
bool guardedVoid(const char* what, Fn&& fn) {
    if (g_faultDepth > 0) { fn(); return true; }
    struct sigaction sa {};
    sa.sa_sigaction = &faultHandler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_SIGINFO;
    struct sigaction oldSegv {}, oldBus {};
    if (sigaction(SIGSEGV, &sa, &oldSegv) != 0 ||
        sigaction(SIGBUS, &sa, &oldBus) != 0) {
        fn();
        return true;
    }
    if (sigsetjmp(g_faultJmp[0], 1) != 0) {
        g_faultDepth = 0;
        g_faultArmed = 0;
        sigaction(SIGSEGV, &oldSegv, nullptr);
        sigaction(SIGBUS, &oldBus, nullptr);
        std::fprintf(stderr,
                     "b67crumb teardown fault %s sig=%d\n",
                     what, (int)g_faultSig);
        std::fflush(stderr);
        return false;
    }
    g_faultDepth = 1;
    g_faultArmed = 1;
    fn();
    g_faultArmed = 0;
    g_faultDepth = 0;
    sigaction(SIGSEGV, &oldSegv, nullptr);
    sigaction(SIGBUS, &oldBus, nullptr);
    return true;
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
        guardedVoid("got-restore", [&] {
            if (ok && slot) *slot = old;
        });
        ok = false;
    }
};
struct Sides {
    std::vector<GotPatch> patches;
    ~Sides() {
        for (auto& p : patches) p.restore();
    }
};
struct CDesc {
    const char* mangled;
    uintptr_t addr;
};
struct SDesc {
    const char* name;
    void* recorder;
    uintptr_t origTarget; // 0 = UND/libc
};
struct RDesc {
    const char* mangled;
    uintptr_t addr;
    bool plt;
};
struct SavedGlobals {
    std::vector<unsigned char> bytes[2][kMaxGlob];
    bool active = false;
    void save() {
        for (int side = 0; side < 2; ++side)
            for (int i = 0; i < g_nGlob; ++i) {
                if (side == 1 && !g_gdesc[i].revName) continue;
                guardedVoid("glob-save", [&] {
                    bytes[side][i].assign(
                        glob(side, i),
                        glob(side, i) + g_gdesc[i].size);
                });
            }
        active = true;
    }
    void restore() {
        if (!active) return;
        for (int side = 0; side < 2; ++side)
            for (int i = 0; i < g_nGlob; ++i) {
                if (side == 1 && !g_gdesc[i].revName) continue;
                if (bytes[side][i].size() != g_gdesc[i].size)
                    continue;
                guardedVoid("glob-restore", [&] {
                    std::memcpy(glob(side, i),
                                bytes[side][i].data(),
                                g_gdesc[i].size);
                });
            }
        active = false;
    }
    ~SavedGlobals() { restore(); }
};

bool setup(dt::Ctx& c, Sides& s, SavedGlobals& saved,
           const CDesc* claims, int nClaim,
           const GDesc* gdesc, int nGlob, const SDesc* sdesc,
           int nSink, const RDesc* rdesc, int nReal,
           const char* what) {
    // Batch43 triage: number the setup stages in
    // firstFail ("<case> setup#N"); the 2026-12-19
    // renderware run left 13 cases at bare "setup"
    // with no way to tell claim resolution from
    // GOT-global/sink patching. Stage order:
    // 1 claims resolve, 2 orig base/ledger addr,
    // then real-callee/globals/overlap/GOT checks
    // in file order, last = sink GOT patching.
    char stageBuf[256];
    auto stage = [&](int n) -> const char* {
        std::snprintf(stageBuf, sizeof stageBuf,
                      "%s#%d", what, n);
        return stageBuf;
    };
    initVtable();
    g_gdesc = gdesc;
    g_nGlob = nGlob;
    g_nClaim = nClaim;
    bool ok = nClaim > 0 && nClaim <= kMaxClaim &&
              nGlob <= kMaxGlob;
    for (int i = 0; i < nClaim && ok; ++i) {
        g_claimFn[0][i] = c.origFn(claims[i].mangled);
        g_claimFn[1][i] = c.revFn(claims[i].mangled);
        if (!g_claimFn[0][i] || !g_claimFn[1][i]) ok = false;
    }
    c.check(ok, stage(1));
    if (!ok) return false;
    g_base[0] = dsoBase(g_claimFn[0][0]);
    g_base[1] = dsoBase(g_claimFn[1][0]);
    g_base[2] = dsoBase(reinterpret_cast<void*>(&setup));
    for (int s_ = 0; s_ < 3; ++s_)
        g_extent[s_] = dsoExtent(g_base[s_]);
    initRealLibc();
    ok = g_base[0] != 0 && g_base[1] != 0;
    for (int i = 0; i < nClaim && ok; ++i)
        if (reinterpret_cast<uintptr_t>(g_claimFn[0][i]) !=
            g_base[0] + claims[i].addr)
            ok = false;
    c.check(ok, stage(2));
    if (!ok) return false;
    for (int i = 0; i < nReal && ok; ++i) {
        void* o = c.origFn(rdesc[i].mangled);
        void* r = c.revFn(rdesc[i].mangled);
        if (!o || !r ||
            reinterpret_cast<uintptr_t>(o) !=
                g_base[0] + rdesc[i].addr)
            ok = false;
        if (!ok || !rdesc[i].plt) continue;
        int foundO = 0, foundR = 0;
        for (void** slot :
             findGotSlots(g_claimFn[0][0], rdesc[i].mangled)) {
            ++foundO;
            if (*slot != o) ok = false;
        }
        std::string revName =
            std::string("rev_") + rdesc[i].mangled;
        for (void** slot :
             findGotSlots(g_claimFn[1][0], revName.c_str())) {
            ++foundR;
            if (*slot != r) ok = false;
        }
        for (void** slot :
             findGotSlots(g_claimFn[1][0], rdesc[i].mangled)) {
            ++foundR;
            if (*slot != r) ok = false;
        }
        if (foundO < 1 || foundR < 1) ok = false;
    }
    c.check(ok, stage(3));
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
    c.check(ok, stage(4));
    if (!ok) return false;
    for (int i = 0; i < nGlob && ok; ++i) {
        if (gdesc[i].staticLocal) continue;
        int foundOrig = 0, foundRev = 0;
        for (void** slot :
             findGotSlots(g_claimFn[0][0], gdesc[i].name)) {
            ++foundOrig;
            if (*slot != g_glob[0][i]) ok = false;
        }
        if (gdesc[i].revName) {
            for (void** slot :
                 findGotSlots(g_claimFn[1][0], gdesc[i].revName)) {
                ++foundRev;
                if (*slot != g_glob[1][i]) ok = false;
            }
            for (void** slot :
                 findGotSlots(g_claimFn[1][0], gdesc[i].name)) {
                if (*slot != g_glob[1][i]) ok = false;
            }
            if (foundRev < 1) ok = false;
        } else {
            for (void** slot :
                 findGotSlots(g_claimFn[1][0], gdesc[i].name)) {
                ++foundRev;
                if (*slot != g_glob[0][i]) ok = false;
            }
            if (foundRev < 1) ok = false;
        }
        if (foundOrig < 1) ok = false;
    }
    c.check(ok, stage(5));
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
                     findGotSlots(g_claimFn[side][0], n.c_str())) {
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
    // Batch67: operator delete oportunistik. Dtor claim
    // (mis. TextureDatabaseRuntime D0) memanggil _ZdlPv
    // pada objek fabrikasi; tanpa recorder itu free nyata
    // pada BSS fabrikasi = korupsi heap/crash agregat.
    // Patch bila slot ada di sisi mana pun, tanpa syarat
    // found (case yang tidak delete tidak gagal setup).
    // Delete heap nyata tetap tanpa log (rec_OpDelete).
    for (int side = 0; side < 2; ++side) {
        for (const char* n : {"_ZdlPv", "rev__ZdlPv"}) {
            for (void** slot : findGotSlots(
                     g_claimFn[side][0], n)) {
                bool dup = false;
                for (auto& patch : s.patches)
                    if (patch.slot == slot) dup = true;
                if (dup) continue;
                s.patches.emplace_back();
                s.patches.back().apply(
                    slot, (void*)&rec_OpDelete);
            }
        }
    }
    c.check(ok, stage(6));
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

// Batch66 port fault guard tingkat script (batch65 file
// utama): crash di seed/script/recorder-mutasi antar-claim
// jadi baris FAULT script=... (script wajib fail), bukan
// crash agregat tanpa nama. invokeClaim bersarang di
// depth berikutnya.
template <typename Fn>
void runGuarded(const char* what, Fn&& fn) {
    std::fprintf(stderr, "b66crumb script=%s side=%d\n", what,
                 g_side);
    std::fflush(stderr);
    volatile int depth = (int)g_faultDepth;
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
        g_inClaim = false;
        g_inRecorder = false;
        sigaction(SIGSEGV, &oldSegv, nullptr);
        sigaction(SIGBUS, &oldBus, nullptr);
        out(std::string("FAULT script=") + what +
            " sig=" + num((int)g_faultSig) +
            " addr=" + ptrTag(g_faultAddr));
        return;
    }
    if (haveHandlers) {
        g_faultDepth = depth + 1;
        g_faultArmed = 1;
    }
    fn();
    if (haveHandlers) {
        g_faultArmed = savedArmed;
        g_faultDepth = depth;
        sigaction(SIGSEGV, &oldSegv, nullptr);
        sigaction(SIGBUS, &oldBus, nullptr);
    }
}


template <typename Fn>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const std::vector<std::string>& absent,
            const char* what, Fn&& fn) {
    std::vector<std::string> logs[2];
    g_origSnaps.clear();
    for (int side = 0; side < 2; ++side) {
        g_side = side;
        g_snapSeq = 0;
        g_out.clear();
        g_pre = Preset{};
        for (int i = 0; i < kNumSinks; ++i) g_count[i] = 0;
        g_inClaim = false;
        g_inRecorder = false;
        // Batch67: depth/armed bocor dari sisi/case
        // sebelumnya membuat guard claim tidak terpasang
        // (depth>=4) atau handler menembak tanpa guard.
        g_faultDepth = 0;
        g_faultArmed = 0;
        g_mutSink = -1;
        g_mutAt = 1;
        g_mutMode = 0;
        g_mutated = false;
        g_mutFn = nullptr;
        g_seqLen = 0;
        g_seqPos = 0;
        g_chunkLen = 12;
        g_virtInt = false;
        g_cbAdvance = 8;
        g_centre[0] = g_centre[1] = g_centre[2] = 0;
        g_arenaFab = 30;
        g_titeOff = 0x1000;
        g_miteOff = 0;
        g_stalacFailAt = -1;
        g_stalacCount = 0;
        runGuarded(what, [&] {
            seedAll(side);
            fn(side);
        });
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
        if (line.rfind("FAULT ", 0) == 0) {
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
void putGlobPtr(int side, int globIdx, size_t off, void* p) {
    gAt<void*>(side, globIdx, off) = p;
}
void putGlobFab(int side, int globIdx, size_t off, int target,
                size_t targetOff = 0) {
    putGlobPtr(side, globIdx, off, fab(side, target) + targetOff);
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
void zeroGlob(int side, int idx) {
    std::memset(glob(side, idx), 0, g_gdesc[idx].size);
}
#define NARR(a) (int)(sizeof(a) / sizeof((a)[0]))
// RenderQueue fabrikasi: queue Fq, buffer Fb.
void seedQueue(int side, int q, int b, bool multi = true,
               bool mutex = false) {
    zeroFab(side, q, 0x430);
    zeroFab(side, b, 0x800);
    putVal<uint8_t>(side, q, 0x3E8, multi ? 1 : 0);
    putVal<uint8_t>(side, q, 0x3E9, mutex ? 1 : 0);
    putFab(side, q, 0x3F0, 19);
    putFab(side, q, 0x3F8, b);
    putPtr(side, q, 0x400, fab(side, b) + 0x700);
    putFab(side, q, 0x408, b);
    putFab(side, q, 0x418, b);
    putFab(side, q, 0x420, b);
}
void* valArg(int v) {
    return reinterpret_cast<void*>(
        (uintptr_t)(uint32_t)v);
}

// A. barstate 3: HandleBlend + SetRenderState(NoExtras)
void runBarstate(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_Z16_rwGLHandleBlendP8RwRaster", 0x2404C0},
        {"_Z31_rwOpenGLSetRenderStateNoExtras13RwRenderStatePv",
         0x2405B8},
        {"_Z23_rwOpenGLSetRenderState13RwRenderStatePv",
         0x2406FC}};
    static const GDesc gd[] = {
        {"_ZL11RenderState", 0x890120, 128,
         "rev__ZL11RenderState", true, 0, 0},
        {"dgGGlobals", 0x8900F8, 16, "rev_dgGGlobals", false,
         0, 0},
        {"RasterExtOffset", 0x890108, 4, "rev_RasterExtOffset",
         false, 0, 0},
        {"renderQueue", 0x89A238, 8, "rev_renderQueue", false,
         0, 0}};
    static const SDesc sd[] = {
        {"_Z12emu_glEnablej", (void*)&recVU<kGlEnable>,
         0x24E374},
        {"_Z13emu_glDisablej", (void*)&recVU<kGlDisable>,
         0x24E5F8},
        {"_Z26emu_ArraysGetShareResourcev",
         (void*)&recI0<kShareResource>, 0x2506A8},
        {"_ZN22TextureDatabaseRuntime21RenderingTextureEntry"
         "EP20TextureDatabaseEntry",
         (void*)&recVP<kRenderingEntry>, 0x286A24},
        {"_Z25HandleTextureEnhancementsP8RwRaster",
         (void*)&recVP<kHandleEnh>, 0x241688},
        {"_Z14OS_MutexObtainPv", (void*)&recVP<kMutexObtain>,
         0x31B5A0},
        {"_Z15OS_MutexReleasePv", (void*)&recVP<kMutexRelease>,
         0x31B5B4},
        {"_Z16AllowDistanceFogv", (void*)&recI0<kAllowFog>,
         0x4F4200},
        {"_Z25emu_DistanceFogSetEnabledh",
         (void*)&recVU<kFogEnabled>, 0x252C88},
        {"_Z20emu_DistanceFogSetupfffff",
         (void*)&rec_FogSetup, 0x252BF8},
        {"_ZN11RenderQueue7ProcessEv",
         (void*)&recIP<kQueueProcess>, 0x2677D4},
        {"_ZN11RenderQueue5FlushEv",
         (void*)&recVP<kQueueFlush>, 0x267878},
        {"_Z13emu_glColor4fffff", (void*)&recVFFFF<kGlColor4f>,
         0x24983C},
        {"_Z27_rwOpenGLIm2DSetVertexFuncsiii",
         (void*)&recVIII<kIm2DFuncs>, 0x23EB78}};
    static const RDesc rd[] = {
        {"_Z16_rwGLHandleBlendP8RwRaster", 0x2404C0, false}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, claims, NARR(claims), gd, NARR(gd),
               sd, NARR(sd), rd, NARR(rd), "b4rw barstate setup"))
        return;
    auto seed = [](int side) {
        zeroGlob(side, 0);
        zeroFab(side, 10, 0x40);
        zeroFab(side, 11, 0x40);
        zeroFab(side, 12, 0x40);
        zeroFab(side, 13, 0x40);
        putGlobFab(side, 0, 0x08, 10);
        putGlobFab(side, 0, 0x10, 11);
        putGlobFab(side, 0, 0x18, 12);
        putGlobFab(side, 0, 0x20, 13);
        putGlobVal<int>(side, 0, 0x2C, 1);
        putGlobVal<int>(side, 0, 0x30, 1);
        putGlobVal<int>(side, 0, 0x34, 5);
        putGlobVal<int>(side, 0, 0x38, 6);
        putGlobVal<uint32_t>(side, 0, 0x44, 0xFF804020u);
        putGlobVal<int>(side, 0, 0x7C, 2);
        zeroGlob(side, 1);
        zeroFab(side, 14, 0xC0);
        putGlobFab(side, 1, 0, 14);
        putVal<float>(side, 14, 0xAC, 100.0f);
        putVal<float>(side, 14, 0xB0, 10.0f);
        putGlobVal<int>(side, 2, 0, 0x80);
        putGlobFab(side, 3, 0, 5);
        seedQueue(side, 5, 6, true, true);
        // raster F1, dbEntry F2, tex F3, cached F7/F8
        zeroFab(side, 1, 0x200);
        fab(side, 1)[0x2E] = 0x05;
        putFab(side, 1, 0x38, 2);
        zeroFab(side, 2, 0x40);
        putVal<uint16_t>(side, 2, 0x0C, (uint16_t)(2 << 4));
        zeroFab(side, 3, 0x40);
        fab(side, 3)[0x10] = 1;
        putFab(side, 1, 0x80, 3);
        putVal<int>(side, 1, 0x90, 2);
        zeroFab(side, 7, 0x200);
        fab(side, 7)[0x2E] = 0x06;
        zeroFab(side, 8, 0x40);
        putFab(side, 7, 0x80, 8);
        putVal<int>(side, 7, 0x90, 2);
    };
    using FnBlend = void (*)(void*);
    using FnState = int (*)(int, void*);
    script(c,
           {"call Blend entry2", "call Blend entry0",
            "call Blend noentry6", "call NoExtras tex",
            "call SetState ztest", "call SetState fog",
            "call SetState filter", "call SetState srcblend"},
           {"asing"}, "b4rw barstate dasar", [&](int side) {
               int r;
               seed(side);
               invokeClaim(0, [&](void* fn) {
                   ((FnBlend)fn)(fab(side, 1));
               });
               out("call Blend entry2 " + snap());
               seed(side);
               putVal<uint16_t>(side, 2, 0x0C, 0);
               invokeClaim(0, [&](void* fn) {
                   ((FnBlend)fn)(fab(side, 1));
               });
               out("call Blend entry0 " + snap());
               seed(side);
               putPtr(side, 1, 0x38, nullptr);
               fab(side, 1)[0x2E] = 0x16;
               putGlobVal<int>(side, 0, 0x3C, 1);
               invokeClaim(0, [&](void* fn) {
                   ((FnBlend)fn)(fab(side, 1));
               });
               out("call Blend noentry6 " + snap());
               seed(side);
               putPtr(side, 1, 0x38, nullptr);
               fab(side, 1)[0x2E] = 0x15;
               invokeClaim(0, [&](void* fn) {
                   ((FnBlend)fn)(fab(side, 1));
               });
               out("call Blend noentry5 " + snap());
               // NoExtras: state lain, null, sama, baru
               seed(side);
               invokeClaim(1, [&](void* fn) {
                   r = ((FnState)fn)(6, valArg(1));
               });
               out("call NoExtras lain ret=" + num(r) + " " +
                   snap());
               seed(side);
               invokeClaim(1, [&](void* fn) {
                   r = ((FnState)fn)(1, nullptr);
               });
               out("call NoExtras null-nocache ret=" + num(r) +
                   " " + snap());
               seed(side);
               putFab(side, 10, 0, 7);
               putGlobVal<int>(side, 0, 0x28, 1);
               invokeClaim(1, [&](void* fn) {
                   r = ((FnState)fn)(1, nullptr);
               });
               out("call NoExtras null-cache ret=" + num(r) +
                   " " + snap());
               seed(side);
               putFab(side, 10, 0, 1);
               invokeClaim(1, [&](void* fn) {
                   r = ((FnState)fn)(1, fab(side, 1));
               });
               out("call NoExtras sama ret=" + num(r) + " " +
                   snap());
               seed(side);
               g_pre.retInt[kShareResource][0] = 0;
               invokeClaim(1, [&](void* fn) {
                   r = ((FnState)fn)(1, fab(side, 1));
               });
               out("call NoExtras tex ret=" + num(r) + " " +
                   snap());
               seed(side);
               putFab(side, 10, 0, 7);
               putVal<int>(side, 12, 0, 3); // clamp
               g_pre.retInt[kShareResource][0] = 1;
               invokeClaim(1, [&](void* fn) {
                   r = ((FnState)fn)(1, fab(side, 1));
               });
               out("call NoExtras tex-share ret=" + num(r) +
                   " " + snap());
               seed(side);
               putPtr(side, 1, 0x80, nullptr);
               invokeClaim(1, [&](void* fn) {
                   r = ((FnState)fn)(1, fab(side, 1));
               });
               out("call NoExtras notex ret=" + num(r) + " " +
                   snap());
               // SetRenderState semua cabang
               auto setState = [&](int state, void* v,
                                   const char* label) {
                   invokeClaim(2, [&](void* fn) {
                       r = ((FnState)fn)(state, v);
                   });
                   out(std::string("call SetState ") + label +
                       " ret=" + num(r) + " " + snap());
               };
               seed(side);
               setState(2, valArg(3), "address");
               seed(side);
               setState(5, valArg(1), "perspective1");
               seed(side);
               setState(5, nullptr, "perspective0");
               seed(side);
               setState(6, valArg(1), "ztest-sama");
               seed(side);
               setState(6, valArg(0), "ztest");
               seed(side);
               setState(7, valArg(2), "shade");
               seed(side);
               setState(8, valArg(0), "zwrite");
               seed(side);
               setState(9, valArg(3), "filter-noraster");
               seed(side);
               putFab(side, 10, 0, 1);
               fab(side, 3)[0x10] = 0;
               setState(9, valArg(3), "filter-nomips");
               seed(side);
               putFab(side, 10, 0, 1);
               setState(9, valArg(2), "filter-sama");
               seed(side);
               putFab(side, 10, 0, 1);
               setState(9, valArg(5), "filter");
               seed(side);
               putFab(side, 10, 0, 1);
               fab(side, 1)[0x2E] = 0x85;
               setState(9, valArg(6), "filter-neg");
               seed(side);
               putFab(side, 10, 0, 1);
               setState(9, valArg(9), "filter-invalid");
               seed(side);
               setState(10, valArg(3), "srcblend-invalid");
               seed(side);
               setState(10, valArg(5), "srcblend-sama");
               seed(side);
               setState(10, valArg(2), "srcblend");
               seed(side);
               setState(11, valArg(9), "destblend-invalid");
               seed(side);
               setState(11, valArg(1), "destblend");
               seed(side);
               setState(12, valArg(1), "vertexalpha-on");
               seed(side);
               putGlobVal<int>(side, 0, 0x3C, 1);
               setState(12, valArg(1), "vertexalpha-on-sama");
               seed(side);
               putGlobVal<int>(side, 0, 0x3C, 1);
               setState(12, valArg(0), "vertexalpha-off");
               seed(side);
               setState(12, valArg(0), "vertexalpha-off-sama");
               seed(side);
               putGlobVal<int>(side, 0, 0x40, 1);
               setState(14, valArg(0), "fog-off");
               seed(side);
               g_pre.retInt[kAllowFog][0] = 1;
               setState(14, valArg(1), "fog");
               seed(side);
               g_pre.retInt[kAllowFog][0] = 0;
               setState(14, valArg(1), "fog-noallow");
               seed(side);
               setState(15, valArg(0x11223344), "fogcolor");
               seed(side);
               setState(20, valArg(3), "cull");
               seed(side);
               setState(29, valArg(1), "alphatest");
               seed(side);
               setState(99, valArg(1), "default");
               seed(side);
               g_pre.retInt[kShareResource][0] = 0;
               setState(1, fab(side, 1), "texraster");
               dumpState();
           });
    script(c, {"mutasi(mode=1)", "call Blend reentrant"},
           {"asing"}, "b4rw barstate mutasi", [&](int side) {
               seed(side);
               setMutate(kGlEnable, 1, 1, [&](int) {
                   invokeClaim(0, [&](void* fn) {
                       ((FnBlend)fn)(fab(side, 7));
                   });
                   out("call Blend reentrant " + snap());
               });
               invokeClaim(2, [&](void* fn) {
                   int r = ((FnState)fn)(12, valArg(1));
                   out("call SetState mutasi ret=" + num(r) +
                       " " + snap());
               });
               dumpState();
           });
}

// B. EmuRenderTarget/ImplShader/RQES2Texture 4
void runEmuRq(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_Z15SetTargetCoordsb", 0x24ED9C},
        {"_Z23emu_DropAltRenderTargetv", 0x24FCFC},
        {"_Z22InitializeShaderClosetv", 0x252D20},
        {"_Z20RQ_Command_rqCleanupRPc", 0x2653B4}};
    static const GDesc gd[] = {
        {"gradeBlur", 0x891044, 4, "rev_gradeBlur", false, 0,
         0},
        {"flushedSinceSwap", 0x891050, 1,
         "rev_flushedSinceSwap", false, 0, 0},
        {"_ZN9EmuShader12ShaderClosetE", 0x891180, 2048,
         "rev__ZN9EmuShader12ShaderClosetE", false, 0, 0x200},
        {"curAssignedShader", 0x891988, 8,
         "rev_curAssignedShader", false, 0, 0},
        {"ShaderClosetInitialized", 0x891990, 1,
         "rev_ShaderClosetInitialized", false, 0, 0},
        {"es2TexPool", 0x89A1C0, 0x20, "rev_es2TexPool", false,
         0, 0}};
    static const SDesc sd[] = {
        {"_Z14emu_glVertex3ffff", (void*)&recVFFF<kVertex3f>,
         0x24BDD0},
        {"_Z16emu_glTexCoord2fff", (void*)&recVFF<kTexCoord2f>,
         0x24A9D0},
        {"_ZN14RQRenderTarget6SelectEPS_b",
         (void*)&rec_RTSelect, 0x266024},
        {"_ZN14RQRenderTarget5ClearEjPffi",
         (void*)&rec_RTClear, 0x269840},
        {"memset", (void*)&rec_Memset, 0},
        {"_Z15InitShaderCachev", (void*)&recV0<kInitShaderCache>,
         0x2547F8}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, claims, NARR(claims), gd, NARR(gd),
               sd, NARR(sd), nullptr, 0, "b4rw emurq setup"))
        return;
    auto seed = [](int side) {
        putGlobVal<float>(side, 0, 0, 0.25f);
        putGlobVal<uint8_t>(side, 1, 0, 0);
        // ShaderCloset pola seedAll dibiarkan (memset teramati
        // di snap 0x200 pertama + hash penuh via pola).
        putGlobFab(side, 3, 0, 1);
        putGlobVal<uint8_t>(side, 4, 0, 0);
        zeroGlob(side, 5);
        putGlobPtr(side, 5, 0, g_vt);
        putGlobVal<int>(side, 5, 0x08, 4);
        putGlobVal<int>(side, 5, 0x0C, 3);
        putGlobFab(side, 5, 0x10, 2);
        putGlobVal<int>(side, 5, 0x18, 100);
        putGlobVal<int>(side, 5, 0x1C, 60);
        zeroFab(side, 2, 0x40);
        putVal<int>(side, 2, 0x00, 10);
        putVal<int>(side, 2, 0x04, 101);
        putVal<int>(side, 2, 0x08, 20);
        putVal<int>(side, 2, 0x0C, 102);
        putVal<int>(side, 2, 0x10, 30);
        putVal<int>(side, 2, 0x14, 103);
        zeroFab(side, 3, 0x40);
        std::strcpy((char*)fab(side, 3), "payload");
    };
    script(c,
           {"call SetTargetCoords true", "call DropAlt",
            "call InitCloset", "call rqCleanup"},
           {"asing"}, "b4rw emurq dasar", [&](int side) {
               seed(side);
               invokeClaim(0, [&](void* fn) {
                   reinterpret_cast<void (*)(bool)>(fn)(true);
               });
               out("call SetTargetCoords true " + snap());
               seed(side);
               putGlobVal<float>(side, 0, 0, -0.5f);
               invokeClaim(0, [&](void* fn) {
                   reinterpret_cast<void (*)(bool)>(fn)(false);
               });
               out("call SetTargetCoords false " + snap());
               seed(side);
               invokeClaim(1, [&](void* fn) {
                   reinterpret_cast<void (*)()>(fn)();
               });
               out("call DropAlt " + snap());
               seed(side);
               invokeClaim(2, [&](void* fn) {
                   reinterpret_cast<void (*)()>(fn)();
               });
               out("call InitCloset " + snap());
               seed(side);
               char* p = (char*)fab(side, 3);
               invokeClaim(3, [&](void* fn) {
                   reinterpret_cast<void (*)(char*&)>(fn)(p);
               });
               out("call rqCleanup p=" + ptrTag(p) + " " +
                   snap());
               seed(side);
               putGlobVal<int>(side, 5, 0x0C, 0);
               p = (char*)fab(side, 3);
               invokeClaim(3, [&](void* fn) {
                   reinterpret_cast<void (*)(char*&)>(fn)(p);
               });
               out("call rqCleanup kosong p=" + ptrTag(p) +
                   " " + snap());
               dumpState();
           });
    script(c, {"mutasi(mode=1)", "call rqCleanup reentrant"},
           {"asing"}, "b4rw emurq mutasi", [&](int side) {
               seed(side);
               setMutate(kVirt, 1, 1, [&](int) {
                   char* p = (char*)fab(side, 3);
                   invokeClaim(3, [&](void* fn) {
                       reinterpret_cast<void (*)(char*&)>(fn)(p);
                   });
                   out("call rqCleanup reentrant " + snap());
               });
               char* p = (char*)fab(side, 3);
               invokeClaim(3, [&](void* fn) {
                   reinterpret_cast<void (*)(char*&)>(fn)(p);
               });
               out("call rqCleanup mutasi " + snap());
               dumpState();
           });
}

// C. GraphicsThread + RenderQueue::Initialize 2
void runGraphics(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_Z14GraphicsThreadPv", 0x267968},
        {"_ZN11RenderQueue10InitializeEv", 0x267C44}};
    static const GDesc gd[] = {
        {"renderQueue", 0x89A238, 8, "rev_renderQueue", false,
         0, 0},
        {"GraphicsFlushSemaphore", 0x89A220, 8,
         "rev_GraphicsFlushSemaphore", false, 0, 0},
        {"GraphicsFinishSemaphore", 0x89A228, 8,
         "rev_GraphicsFinishSemaphore", false, 0, 0},
        {"GraphicsThreadHandle", 0x89A218, 8,
         "rev_GraphicsThreadHandle", false, 0, 0},
        {"KillGraphicsThread", 0x89A230, 1,
         "rev_KillGraphicsThread", false, 0, 0},
        {"IsAndroidPaused", 0x85DC5C, 4, "rev_IsAndroidPaused",
         false, 0, 0}};
    static const SDesc sd[] = {
        {"_Z20OS_ThreadMakeCurrentv",
         (void*)&recV0<kThreadMake>, 0x31E0EC},
        {"_Z22OS_ThreadUnmakeCurrentv",
         (void*)&recV0<kThreadUnmake>, 0x31E1CC},
        {"_Z17OS_ThreadSetValuePv",
         (void*)&recVP<kThreadSetValue>, 0x321DE0},
        {"_Z14OS_ThreadSleepi", (void*)&recVI<kThreadSleep>,
         0x31FE08},
        {"_Z16OS_SemaphorePostPv",
         (void*)&recVP<kSemaphorePost>, 0x321EFC},
        {"_ZN13RQIndexBuffer7SetSafeEv",
         (void*)&recV0<kSetSafeIdx>, 0x260860},
        {"_ZN14RQVertexBuffer7SetSafeEv",
         (void*)&recV0<kSetSafeVtx>, 0x260534},
        {"_Z14OS_MutexObtainPv", (void*)&recVP<kMutexObtain>,
         0x31B5A0},
        {"_Z15OS_MutexReleasePv", (void*)&recVP<kMutexRelease>,
         0x31B5B4},
        {"_Znwm", (void*)&rec_AllocPU<kOpNew>, 0},
        {"_Z15OS_ThreadLaunchPFjPvES_jPKci16OSThreadPriority",
         (void*)&rec_ThreadLaunch, 0x321B78},
        {"_Z18OS_SemaphoreCreatev",
         (void*)&recP0<kSemaphoreCreate>, 0x321EC0},
        {"_Z14OS_MutexCreatePKc", (void*)&rec_MutexCreate,
         0x31B4C0},
        {"_Z15IsLowSpecDevicev", (void*)&recI0<kIsLowSpec>,
         0x285130},
        {"malloc", (void*)&rec_AllocPU<kMalloc>, 0}};
    static const RDesc rd[] = {
        {"_ZN11RenderQueue7ProcessEv", 0x2677D4, true},
        {"_ZN11RenderQueue5ResetEv", 0x267730, false},
        {"_ZN11RenderQueueC1Ev", 0x266F94, false}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, claims, NARR(claims), gd, NARR(gd),
               sd, NARR(sd), rd, NARR(rd), "b4rw graphics setup"))
        return;
    auto seed = [](int side) {
        putGlobFab(side, 0, 0, 5);
        putGlobFab(side, 1, 0, 20);
        putGlobFab(side, 2, 0, 21);
        putGlobFab(side, 3, 0, 22);
        putGlobVal<uint8_t>(side, 4, 0, 0);
        putGlobVal<int>(side, 5, 0, 0);
        seedQueue(side, 5, 6, true, true);
        putPtr(side, 5, 0, (void*)&rec_Cb);
        putVal<int>(side, 6, 0, 0);
        putPtr(side, 5, 0x418, fab(side, 6) + 12);
    };
    using FnThread = unsigned (*)(void*);
    script(c,
           {"call Initialize low0", "call Graphics kill",
            "call Graphics flushfinish", "call Graphics paused"},
           {"asing"}, "b4rw graphics dasar", [&](int side) {
               unsigned r = 0;
               seed(side);
               g_pre.retTag[kOpNew][0] = 5;
               g_pre.retTag[kMalloc][0] = 6;
               g_pre.retTag[kMutexCreate][0] = 19;
               g_pre.retInt[kIsLowSpec][0] = 0;
               g_pre.retInt[kIsLowSpec][1] = 0;
               g_pre.retTag[kSemaphoreCreate][0] = 20;
               g_pre.retTag[kSemaphoreCreate][1] = 21;
               g_pre.retTag[kThreadLaunch][0] = 22;
               invokeClaim(1, [&](void* fn) {
                   reinterpret_cast<void (*)()>(fn)();
               });
               out("call Initialize low0 " + snap());
               seed(side);
               g_pre.retTag[kOpNew][0] = 5;
               g_pre.retTag[kMalloc][0] = 6;
               g_pre.retTag[kMutexCreate][0] = 19;
               g_pre.retInt[kIsLowSpec][0] = 1;
               g_pre.retInt[kIsLowSpec][1] = 1;
               g_pre.retTag[kSemaphoreCreate][0] = 20;
               g_pre.retTag[kSemaphoreCreate][1] = 21;
               g_pre.retTag[kThreadLaunch][0] = 22;
               invokeClaim(1, [&](void* fn) {
                   reinterpret_cast<void (*)()>(fn)();
               });
               out("call Initialize low1 " + snap());
               seed(side);
               putGlobVal<uint8_t>(side, 4, 0, 1);
               invokeClaim(0, [&](void* fn) {
                   r = ((FnThread)fn)(fab(side, 9));
               });
               out("call Graphics kill ret=" + num(r) + " " +
                   snap());
               seed(side);
               fab(side, 5)[0x410] = 1;
               fab(side, 5)[0x411] = 1;
               setMutate(kSemaphorePost, 2, 1, [&](int) {
                   putGlobVal<uint8_t>(side, 4, 0, 1);
               });
               invokeClaim(0, [&](void* fn) {
                   r = ((FnThread)fn)(nullptr);
               });
               out("call Graphics flushfinish ret=" + num(r) +
                   " " + snap());
               seed(side);
               putPtr(side, 5, 0x418, fab(side, 6));
               setMutate(kThreadSleep, 1, 1, [&](int) {
                   putGlobVal<uint8_t>(side, 4, 0, 1);
               });
               invokeClaim(0, [&](void* fn) {
                   r = ((FnThread)fn)(nullptr);
               });
               out("call Graphics kosong ret=" + num(r) + " " +
                   snap());
               seed(side);
               putGlobVal<int>(side, 5, 0, 1);
               // g_count kumulatif per sisi: Sleep kosong
               // sudah memakai count 1, jadi mutate paused
               // harus di count berikutnya, bukan 1 lagi
               // (batch66: tidak pernah terpicu -> timeout).
               setMutate(kThreadSleep,
                         g_count[kThreadSleep] + 1, 1,
                         [&](int) {
                   putGlobVal<int>(side, 5, 0, 0);
                   putGlobVal<uint8_t>(side, 4, 0, 1);
               });
               invokeClaim(0, [&](void* fn) {
                   r = ((FnThread)fn)(nullptr);
               });
               out("call Graphics paused ret=" + num(r) + " " +
                   snap());
               dumpState();
           });
    script(c, {"mutasi(mode=1)", "call Graphics reentrant"},
           {"asing"}, "b4rw graphics mutasi", [&](int side) {
               seed(side);
               g_pre.retTag[kOpNew][0] = 5;
               g_pre.retTag[kMalloc][0] = 6;
               g_pre.retTag[kMutexCreate][0] = 19;
               g_pre.retInt[kIsLowSpec][0] = 0;
               g_pre.retInt[kIsLowSpec][1] = 0;
               g_pre.retTag[kSemaphoreCreate][0] = 20;
               g_pre.retTag[kSemaphoreCreate][1] = 21;
               g_pre.retTag[kThreadLaunch][0] = 22;
               setMutate(kSemaphoreCreate, 1, 1, [&](int) {
                   putGlobVal<uint8_t>(side, 4, 0, 1);
                   invokeClaim(0, [&](void* fn) {
                       unsigned r = ((FnThread)fn)(nullptr);
                       out("call Graphics reentrant ret=" +
                           num(r) + " " + snap());
                   });
                   putGlobVal<uint8_t>(side, 4, 0, 0);
               });
               invokeClaim(1, [&](void* fn) {
                   reinterpret_cast<void (*)()>(fn)();
               });
               out("call Initialize mutasi " + snap());
               dumpState();
           });
}

// D. _rxChaseDependencies + HeapFreeBlocksNewEntry 2
void runChase(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_Z20_rxChaseDependenciesP10RxPipeline", 0x27A540},
        {"_ZL22HeapFreeBlocksNewEntryP6RxHeap", 0x27B670}};
    static const GDesc gd[] = {
        {"RwEngineInstance", 0x89A358, 8, "rev_RwEngineInstance",
         false, 0, 0}};
    static const SDesc sd[] = {
        {"_Z29PipelineCalcNumUniqueClustersP10RxPipeline",
         (void*)&recIP<kCalcUnique>, 0x278010},
        {"_Z15StalacTiteAllocj", (void*)&rec_StalacTite,
         0x277F44},
        {"_Z15StalacMiteAllocj", (void*)&rec_StalacMite,
         0x277FA8},
        {"_Z8_rwerroriz", (void*)&rec_RwError, 0x27D308},
        {"_Z10RwErrorSetP7RwError", (void*)&rec_RwErrorSet,
         0x27D274},
        {"memset", (void*)&rec_Memset, 0},
        {"_Z23_rx_rxRadixExchangeSortPvjjjjj",
         (void*)&rec_RadixSort, 0x27C300}};
    static const RDesc rd[] = {
        {"_ZL17_PropDownElimPathP10RxPipelineP14RxPipelineNode"
         "P19RxClusterDefinition",
         0x27B354, false}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, claims, NARR(claims), gd, NARR(gd),
               sd, NARR(sd), rd, NARR(rd), "b4rw chase setup"))
        return;
    // presinout: 0 nochange, 1 valid, 2 invalid.
    // required: 1 required, 2 optional.
    auto seed = [](int side, int presinout, int required,
                   int forcePresent, int numClusters) {
        zeroFab(side, 1);
        putPtr(side, 1, 0x258, (void*)&rec_EngineRealloc);
        putGlobFab(side, 0, 0, 1);
        zeroFab(side, 30);
        g_titeOff = 0x1000;
        g_miteOff = 0;
        g_stalacCount = 0;
        // pipeline F2, nodes F3, nodeDef F4, clusters F5,
        // inputReq F6, outSpec F7, outClusters F8,
        // topSort F9, clusterDef F11, outputs F15/F16
        zeroFab(side, 2, 0x100);
        putVal<uint32_t>(side, 2, 4, 2);
        putFab(side, 2, 8, 3);
        putFab(side, 2, 0x30, 30);
        putVal<uint32_t>(side, 2, 0x38, 0x1000);
        zeroFab(side, 3, 0x200);
        for (int n = 0; n < 2; ++n) {
            size_t base = (size_t)n * 0x50;
            putFab(side, 3, base + 0, 4);
            putVal<uint32_t>(side, 3, base + 8, 1);
            putFab(side, 3, base + 0x10, 15 + n);
            putFab(side, 3, base + 0x38, 9, (size_t)n * 0x10);
        }
        zeroFab(side, 15, 0x40);
        putVal<uint32_t>(side, 15, 0, 1);
        zeroFab(side, 16, 0x40);
        putVal<uint32_t>(side, 16, 0, 0xFFFFFFFFu);
        zeroFab(side, 4, 0x100);
        std::strcpy((char*)fab(side, 13), "node");
        putFab(side, 4, 0, 13);
        putVal<uint32_t>(side, 4, 0x40, (uint32_t)numClusters);
        putFab(side, 4, 0x48, 5);
        putFab(side, 4, 0x50, 6);
        putVal<uint32_t>(side, 4, 0x58, 1);
        putFab(side, 4, 0x60, 7);
        putVal<uint32_t>(side, 4, 0x68, 0x10);
        zeroFab(side, 5, 0x40);
        for (int i = 0; i < numClusters; ++i) {
            putFab(side, 5, (size_t)i * 0x10, 11);
            putVal<int>(side, 5, (size_t)i * 0x10 + 8,
                        forcePresent);
        }
        zeroFab(side, 6, 0x40);
        for (int i = 0; i < numClusters; ++i)
            putVal<int>(side, 6, (size_t)i * 4, required);
        zeroFab(side, 7, 0x40);
        std::strcpy((char*)fab(side, 14), "out");
        putFab(side, 7, 0, 14);
        putFab(side, 7, 8, 8);
        putVal<int>(side, 7, 0x10, presinout);
        zeroFab(side, 8, 0x40);
        putVal<int>(side, 8, 0, presinout);
        zeroFab(side, 9, 0x40);
        putVal<uint32_t>(side, 9, 0, 1);
        putVal<uint32_t>(side, 9, 0x10, 1);
        zeroFab(side, 11, 0x40);
        std::strcpy((char*)fab(side, 12), "cl");
        putFab(side, 11, 0, 12);
        putVal<uint32_t>(side, 11, 8, 16);
        putVal<uint32_t>(side, 11, 0x0C, 0x1234);
        // heap F17, freeBlocks F18, grown F19, hdr F20
        zeroFab(side, 17, 0x40);
        putFab(side, 17, 0x18, 18);
        putVal<uint32_t>(side, 17, 0x20, 2);
        putVal<uint32_t>(side, 17, 0x24, 1);
        zeroFab(side, 18, 0x100);
        putVal<uint32_t>(side, 18, 0, 64);
        putFab(side, 18, 8, 20);
        zeroFab(side, 19, 0x400);
        std::memcpy(fab(side, 19), fab(side, 18), 0x100);
        zeroFab(side, 20, 0x40);
        putFab(side, 20, 0x18, 18);
    };
    using FnChase = unsigned (*)(void*);
    using FnHeap = void* (*)(void*);
    script(c,
           {"call Chase valid", "call Chase nochange",
            "call Chase invalid-optional", "call Heap nogrow",
            "call Heap grow"},
           {"asing"}, "b4rw chase dasar", [&](int side) {
               unsigned r;
               auto chase = [&](int pres, int req, int force,
                                int ncl, const char* label) {
                   seed(side, pres, req, force, ncl);
                   for (int i = 0; i < 16; ++i)
                       g_pre.retInt[kCalcUnique][i] = 1;
                   invokeClaim(0, [&](void* fn) {
                       r = ((FnChase)fn)(fab(side, 2));
                   });
                   out(std::string("call Chase ") + label +
                       " ret=" + num(r) + " " + snap());
               };
               chase(1, 1, 0, 1, "valid");
               chase(0, 1, 0, 1, "nochange");
               chase(2, 2, 0, 1, "invalid-optional");
               chase(2, 1, 0, 1, "invalid-required");
               chase(1, 1, 1, 1, "forcepresent");
               seed(side, 1, 1, 0, 1);
               putPtr(side, 5, 0, nullptr);
               invokeClaim(0, [&](void* fn) {
                   r = ((FnChase)fn)(fab(side, 2));
               });
               out("call Chase nullcluster ret=" + num(r) +
                   " " + snap());
               chase(1, 1, 0, 2, "duplicate");
               seed(side, 1, 1, 0, 1);
               for (int i = 0; i < 16; ++i)
                   g_pre.retInt[kCalcUnique][i] = 1;
               g_stalacFailAt = 1;
               invokeClaim(0, [&](void* fn) {
                   r = ((FnChase)fn)(fab(side, 2));
               });
               out("call Chase stalacfail ret=" + num(r) +
                   " " + snap());
               void* rp;
               seed(side, 1, 1, 0, 1);
               invokeClaim(1, [&](void* fn) {
                   rp = ((FnHeap)fn)(fab(side, 17));
               });
               out("call Heap nogrow ret=" + ptrTag(rp) + " " +
                   snap());
               seed(side, 1, 1, 0, 1);
               putVal<uint32_t>(side, 17, 0x20, 1);
               g_pre.retTag[kEngineRealloc][0] = 19;
               invokeClaim(1, [&](void* fn) {
                   rp = ((FnHeap)fn)(fab(side, 17));
               });
               out("call Heap grow ret=" + ptrTag(rp) + " " +
                   snap());
               seed(side, 1, 1, 0, 1);
               putVal<uint32_t>(side, 17, 0x20, 1);
               g_pre.retTag[kEngineRealloc][0] = 18;
               invokeClaim(1, [&](void* fn) {
                   rp = ((FnHeap)fn)(fab(side, 17));
               });
               out("call Heap grow-same ret=" + ptrTag(rp) +
                   " " + snap());
               seed(side, 1, 1, 0, 1);
               putVal<uint32_t>(side, 17, 0x20, 1);
               g_pre.retTag[kEngineRealloc][0] = -1;
               invokeClaim(1, [&](void* fn) {
                   rp = ((FnHeap)fn)(fab(side, 17));
               });
               out("call Heap grow-fail-old ret=" + ptrTag(rp) +
                   " " + snap());
               seed(side, 1, 1, 0, 1);
               putVal<uint32_t>(side, 17, 0x20, 0);
               putVal<uint32_t>(side, 17, 0x24, 0);
               putPtr(side, 17, 0x18, nullptr);
               g_pre.retTag[kEngineRealloc][0] = -1;
               invokeClaim(1, [&](void* fn) {
                   rp = ((FnHeap)fn)(fab(side, 17));
               });
               out("call Heap grow-fail-null ret=" +
                   ptrTag(rp) + " " + snap());
               dumpState();
           });
    script(c, {"mutasi(mode=1)", "call Heap reentrant"},
           {"asing"}, "b4rw chase mutasi", [&](int side) {
               seed(side, 1, 1, 0, 1);
               for (int i = 0; i < 16; ++i)
                   g_pre.retInt[kCalcUnique][i] = 1;
               setMutate(kCalcUnique, 1, 1, [&](int) {
                   invokeClaim(1, [&](void* fn) {
                       void* rp = ((FnHeap)fn)(fab(side, 17));
                       out("call Heap reentrant ret=" +
                           ptrTag(rp) + " " + snap());
                   });
               });
               invokeClaim(0, [&](void* fn) {
                   unsigned r = ((FnChase)fn)(fab(side, 2));
                   out("call Chase mutasi ret=" + num(r) + " " +
                       snap());
               });
               dumpState();
           });
}

// E. FullyLoad/WorldSector/PipelineInit/Reinstance/Draw 6
void runTexWorld(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_ZN22TextureDatabaseRuntime9FullyLoadEv", 0x285D18},
        {"_ZL17WorldSectorRenderP13RpWorldSectorPv", 0x2C6158},
        {"_ZL32openglAtomicAllInOnePipelineInitP14RxPipelineNode",
         0x2CB7C8},
        {"_ZL31openglDefaultAtomicReinstanceCBPvP10RwResEntryPK12RpMeshHeaderiPFiS_P24RxOpenGLMeshInstanceDataiiE",
         0x2CBF78},
        {"_ZL37openglWorldSectorAllInOnePipelineInitP14RxPipelineNode",
         0x2CC144},
        {"_ZN24RxOpenGLMeshInstanceData10DrawStoredEv",
         0x2CD634}};
    static const GDesc gd[] = {
        {"_ZN22TextureDatabaseRuntime12storedTexelsE",
         0x89AA28, 4,
         "rev__ZN22TextureDatabaseRuntime12storedTexelsE",
         false, 0, 0},
        {"RasterExtOffset", 0x890108, 4, "rev_RasterExtOffset",
         false, 0, 0},
        {"RwEngineInstance", 0x89A358, 8, "rev_RwEngineInstance",
         false, 0, 0},
        {"skipBlendRender", 0x89B350, 1, "rev_skipBlendRender",
         false, 0, 0},
        {"skipNonblendRender", 0x89B351, 1,
         "rev_skipNonblendRender", false, 0, 0},
        {"emu_InternalBlendEnabled", 0x891178, 1,
         "rev_emu_InternalBlendEnabled", false, 0, 0}};
    static const SDesc sd[] = {
        {"_ZN15TextureDatabase14GetPNGFilenameEPcPKc",
         (void*)&rec_GetPNGFilename, 0x284B90},
        {"_Z14RtPNGImageReadPKc", (void*)&rec_RtPNGRead,
         0x2AD8C8},
        {"_Z23RwImageFindRasterFormatP7RwImageiPiS1_S1_S1_",
         (void*)&rec_FindRasterFormat, 0x2725E0},
        {"_Z14RwRasterCreateiiii", (void*)&rec_RasterCreate,
         0x272E34},
        {"_Z20RwRasterSetFromImageP8RwRasterP7RwImage",
         (void*)&recVPP<kRasterSetFromImage>, 0x2725A4},
        {"_Z15RwRasterDestroyP8RwRaster",
         (void*)&recVP<kRasterDestroy>, 0x272B24},
        {"_Z18RwTextureSetRasterP9RwTextureP8RwRaster",
         (void*)&recVPP<kTextureSetRaster>, 0x273C28},
        {"_Z15RwTextureCreateP8RwRaster",
         (void*)&recPP<kTextureCreate>, 0x273F74},
        {"_Z16RwTextureSetNameP9RwTexturePKc",
         (void*)&rec_TextureSetName, 0x274000},
        {"_Z14RwImageDestroyP7RwImage",
         (void*)&recVP<kImageDestroy>, 0x270A50},
        {"_ZN23TextureListingContainerD1Ev",
         (void*)&recVP<kVirt>, 0x2837D4},
        {"_Z19RpWorldSectorRenderP13RpWorldSector",
         (void*)&recPP<kWorldSectorRender>, 0x2C59A8},
        {"_Z30RpAtomicGetWorldBoundingSphereP8RpAtomic",
         (void*)&recPP<kAtomicSphere>, 0x2B9C80},
        {"_Z25RwCameraFrustumTestSpherePK8RwCameraPK8RwSphere",
         (void*)&recIPP<kFrustumTest>, 0x26D0DC},
        {"_Z29_rxOpenGLAllInOnePipelineInitP14RxPipelineNode",
         (void*)&recIP<kPipelineInit>, 0x2CD92C},
        {"_Z19_rxOpenGLReinstancePvPK12RpMeshHeaderP24RxOpen"
         "GLMeshInstanceDataiPFiS_S4_iiE",
         (void*)&rec_Reinstance, 0x2CD6CC},
        {"_Z20emu_ArraysDrawStoredyj",
         (void*)&recVLU<kDrawStored>, 0x2503B8},
        {"_Z28emu_ArraysDrawStoredSeparateyyjjj",
         (void*)&rec_DrawStoredSep, 0x2504A0}};
    static const RDesc rd[] = {
        {"_ZN22TextureDatabaseRuntime15LoadFullTextureEj",
         0x28582C, false},
        {"_ZN20TextureDatabaseEntry7LoadPNGEPKc", 0x285514,
         false}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, claims, NARR(claims), gd, NARR(gd),
               sd, NARR(sd), rd, NARR(rd), "b4rw texworld setup"))
        return;
    auto seed = [](int side) {
        putGlobVal<int>(side, 0, 0, 100);
        putGlobVal<int>(side, 1, 0, 0x80);
        putGlobFab(side, 2, 0, 15);
        putGlobVal<uint8_t>(side, 3, 0, 0);
        putGlobVal<uint8_t>(side, 4, 0, 0);
        putGlobVal<uint8_t>(side, 5, 0, 0);
        // db F1 (this), entries F2, texture F3, raster F5,
        // nama F6, image F7, raster-baru F8
        zeroFab(side, 1, 0xC0);
        putVal<int>(side, 1, 0x20, 4);
        putVal<int>(side, 1, 0x24, 4);
        putFab(side, 1, 0x28, 2);
        putVal<int>(side, 1, 0xA0, 0);
        zeroFab(side, 2, 0x100);
        std::strcpy((char*)fab(side, 6), "tex");
        for (int i = 0; i < 4; ++i) {
            size_t e = (size_t)i * 0x1F;
            putFab(side, 2, e, 6);
            putVal<uint16_t>(side, 2, e + 0x0C,
                              (uint16_t)(1 << 12));
            fab(side, 2)[e + 0x10] = 2;
            putFab(side, 2, e + 0x17, 3);
        }
        fab(side, 2)[0x0E] = 4; // affiliate
        putVal<uint16_t>(side, 2, 0x1F + 0x0C,
                          (uint16_t)(3 << 12));
        putVal<uint16_t>(side, 2, 3 * 0x1F + 0x0C, 0);
        zeroFab(side, 3, 0x80);
        putFab(side, 3, 0, 5);
        putVal<int>(side, 3, 0x64, 10);
        zeroFab(side, 5, 0x200);
        putVal<int>(side, 5, 0x88, 4);
        putVal<int>(side, 5, 0x8C, 3);
        zeroFab(side, 7, 0x40);
        zeroFab(side, 8, 0x40);
        // sector F10, ties F11/F13, atomics F12/F14,
        // engine F15, camera F16, sphere F17
        zeroFab(side, 10, 0xA0);
        putFab(side, 10, 0x70, 11);
        putFab(side, 10, 0x78, 10, 0x70);
        putFab(side, 10, 0x80, 13);
        putFab(side, 10, 0x88, 10, 0x80);
        zeroFab(side, 11, 0x20);
        putFab(side, 11, 0, 10, 0x70);
        putFab(side, 11, 8, 10, 0x70);
        putFab(side, 11, 0x10, 12);
        zeroFab(side, 13, 0x20);
        putFab(side, 13, 0, 10, 0x80);
        putFab(side, 13, 8, 10, 0x80);
        putFab(side, 13, 0x10, 14);
        for (int a = 12; a <= 14; a += 2) {
            zeroFab(side, a, 0xA0);
            fab(side, a)[2] = 4;
            putPtr(side, a, 0x70, (void*)&rec_AtomicCb);
            putVal<uint16_t>(side, a, 0x8C, 3);
        }
        zeroFab(side, 15, 0x40);
        putFab(side, 15, 0, 16);
        putVal<uint16_t>(side, 15, 0x10, 7);
        zeroFab(side, 16, 0x40);
        zeroFab(side, 17, 0x20);
        // node F21, privateData F22, resEntry F23,
        // meshHeader F24, geometry F25, draw F26
        zeroFab(side, 21, 0x60);
        putFab(side, 21, 0x28, 22);
        zeroFab(side, 22, 0x40);
        zeroFab(side, 23, 0x60);
        putVal<int>(side, 23, 0x34, 0x1111);
        zeroFab(side, 24, 0x40);
        zeroFab(side, 25, 0x40);
        putVal<uint16_t>(side, 25, 0x14, 2);
        putFab(side, 12, 0x30, 25);
        zeroFab(side, 26, 0x60);
        putVal<uint32_t>(side, 26, 0, 4);
        putVal<uint64_t>(side, 26, 0x18, 111);
        putVal<uint64_t>(side, 26, 0x28, 0);
        putVal<uint64_t>(side, 26, 0x30, 0);
        putVal<uint32_t>(side, 26, 0x38, 3);
        putVal<uint32_t>(side, 26, 0x3C, 9);
    };
    auto cbTag = [&](int side, void* p) -> std::string {
        static const char* names[] = {
            "_ZL29openglDefaultAtomicInstanceCBPvP24RxOpenGL"
            "MeshInstanceDataii",
            "_ZL31openglDefaultAtomicReinstanceCBPvP10RwRes"
            "EntryPK12RpMeshHeaderiPFiS_P24RxOpenGLMesh"
            "InstanceDataiiE",
            "_Z40_rxOpenGLDefaultAllInOneAtomicLightingCBPv",
            "_Z32_rxOpenGLDefaultAllInOneRenderCBP10RwResEntry"
            "Pvhj",
            "_ZL34openglDefaultWorldSectorInstanceCBPvP24Rx"
            "OpenGLMeshInstanceDataii",
            "_ZL34openglDefaultWorldSectorLightingCBPv"};
        for (const char* n : names) {
            void* want = side == 0 ? c.origFn(n) : c.revFn(n);
            if (p && p == want) return n;
        }
        return ptrTag(p);
    };
    script(c,
           {"call FullyLoad", "call WorldSector walk",
            "call AtomicInit ok", "call Reinstance ok",
            "call DrawStored sep"},
           {"asing"}, "b4rw texworld dasar", [&](int side) {
               seed(side);
               g_pre.retTag[kRtPNGRead][0] = 7;
               g_pre.retTag[kRtPNGRead][1] = 7;
               g_pre.retTag[kRasterCreate][0] = 8;
               g_pre.retTag[kRasterCreate][1] = 8;
               g_pre.retInt[kFindRasterFormat][0] = 1;
               g_pre.retInt[kFindRasterFormat][1] = 1;
               invokeClaim(0, [&](void* fn) {
                   reinterpret_cast<void (*)(void*)>(fn)(
                       fab(side, 1));
               });
               out("call FullyLoad " + snap());
               seed(side);
               g_pre.retTag[kWorldSectorRender][0] = 10;
               g_pre.retTag[kAtomicSphere][0] = 17;
               g_pre.retTag[kAtomicSphere][1] = 17;
               g_pre.retInt[kFrustumTest][0] = 1;
               g_pre.retInt[kFrustumTest][1] = 0;
               void* rp;
               invokeClaim(1, [&](void* fn) {
                   rp = reinterpret_cast<void* (*)(void*, void*)>(
                       fn)(fab(side, 10), fab(side, 9));
               });
               out("call WorldSector walk ret=" + ptrTag(rp) +
                   " " + snap());
               seed(side);
               g_pre.retTag[kWorldSectorRender][0] = -1;
               invokeClaim(1, [&](void* fn) {
                   rp = reinterpret_cast<void* (*)(void*, void*)>(
                       fn)(fab(side, 10), nullptr);
               });
               out("call WorldSector null ret=" + ptrTag(rp) +
                   " " + snap());
               seed(side);
               fab(side, 12)[2] = 0;
               putVal<uint16_t>(side, 14, 0x8C, 7);
               g_pre.retTag[kWorldSectorRender][0] = 10;
               invokeClaim(1, [&](void* fn) {
                   rp = reinterpret_cast<void* (*)(void*, void*)>(
                       fn)(fab(side, 10), nullptr);
               });
               out("call WorldSector skip ret=" + ptrTag(rp) +
                   " " + snap());
               int r;
               seed(side);
               g_pre.retInt[kPipelineInit][0] = 0;
               invokeClaim(2, [&](void* fn) {
                   r = reinterpret_cast<int (*)(void*)>(fn)(
                       fab(side, 21));
               });
               out("call AtomicInit fail ret=" + num(r) + " " +
                   snap());
               seed(side);
               g_pre.retInt[kPipelineInit][0] = 1;
               invokeClaim(2, [&](void* fn) {
                   r = reinterpret_cast<int (*)(void*)>(fn)(
                       fab(side, 21));
               });
               out("call AtomicInit ok ret=" + num(r) +
                   " cb=" + cbTag(side, fAt<void*>(side, 22, 8)) +
                   "/" + cbTag(side, fAt<void*>(side, 22, 0x10)) +
                   "/" + cbTag(side, fAt<void*>(side, 22, 0x18)) +
                   "/" + cbTag(side, fAt<void*>(side, 22, 0x20)) +
                   " " + snap());
               seed(side);
               g_pre.retInt[kPipelineInit][0] = 0;
               invokeClaim(4, [&](void* fn) {
                   r = reinterpret_cast<int (*)(void*)>(fn)(
                       fab(side, 21));
               });
               out("call WorldInit fail ret=" + num(r) + " " +
                   snap());
               seed(side);
               g_pre.retInt[kPipelineInit][0] = 1;
               invokeClaim(4, [&](void* fn) {
                   r = reinterpret_cast<int (*)(void*)>(fn)(
                       fab(side, 21));
               });
               out("call WorldInit ok ret=" + num(r) +
                   " cb=" + cbTag(side, fAt<void*>(side, 22, 8)) +
                   "/" + cbTag(side, fAt<void*>(side, 22, 0x10)) +
                   "/" + cbTag(side, fAt<void*>(side, 22, 0x18)) +
                   "/" + cbTag(side, fAt<void*>(side, 22, 0x20)) +
                   " " + snap());
               using FnRe = int (*)(void*, void*, void*, int,
                                    void*);
               seed(side);
               putVal<uint16_t>(side, 25, 0x14, 0);
               invokeClaim(3, [&](void* fn) {
                   r = ((FnRe)fn)(fab(side, 12), fab(side, 23),
                                  fab(side, 24), 1,
                                  (void*)&rec_Cb);
               });
               out("call Reinstance locked0 ret=" + num(r) +
                   " " + snap());
               seed(side);
               g_pre.retInt[kReinstance][0] = 0;
               invokeClaim(3, [&](void* fn) {
                   r = ((FnRe)fn)(fab(side, 12), fab(side, 23),
                                  fab(side, 24), 1,
                                  (void*)&rec_Cb);
               });
               out("call Reinstance fail ret=" + num(r) + " " +
                   snap());
               seed(side);
               g_pre.retInt[kReinstance][0] = 1;
               invokeClaim(3, [&](void* fn) {
                   r = ((FnRe)fn)(fab(side, 12), fab(side, 23),
                                  fab(side, 24), 1,
                                  (void*)&rec_Cb);
               });
               out("call Reinstance ok ret=" + num(r) + " " +
                   snap());
               auto draw = [&](const char* label) {
                   invokeClaim(5, [&](void* fn) {
                       reinterpret_cast<void (*)(void*)>(fn)(
                           fab(side, 26));
                   });
                   out(std::string("call DrawStored ") + label +
                       " " + snap());
               };
               seed(side);
               draw("emu");
               seed(side);
               putVal<uint64_t>(side, 26, 0x28, 222);
               draw("vtx");
               seed(side);
               putVal<uint64_t>(side, 26, 0x28, 222);
               putVal<uint64_t>(side, 26, 0x30, 333);
               draw("sep");
               seed(side);
               putGlobVal<uint8_t>(side, 3, 0, 1);
               putGlobVal<uint8_t>(side, 5, 0, 1);
               draw("skipblend");
               seed(side);
               putGlobVal<uint8_t>(side, 4, 0, 1);
               draw("skipnonblend");
               dumpState();
           });
    script(c, {"mutasi(mode=1)", "call Reinstance reentrant"},
           {"asing"}, "b4rw texworld mutasi", [&](int side) {
               seed(side);
               g_pre.retInt[kPipelineInit][0] = 1;
               setMutate(kPipelineInit, 1, 1, [&](int) {
                   putVal<uint16_t>(side, 25, 0x14, 0);
                   invokeClaim(3, [&](void* fn) {
                       int r = reinterpret_cast<
                           int (*)(void*, void*, void*, int,
                                   void*)>(fn)(
                           fab(side, 12), fab(side, 23),
                           fab(side, 24), 1, (void*)&rec_Cb);
                       out("call Reinstance reentrant ret=" +
                           num(r) + " " + snap());
                   });
               });
               invokeClaim(2, [&](void* fn) {
                   int r = reinterpret_cast<int (*)(void*)>(fn)(
                       fab(side, 21));
                   out("call AtomicInit mutasi ret=" + num(r) +
                       " " + snap());
               });
               dumpState();
           });
}

// F. Plant cache 6. Sektor/model array besar: hanya slot
// yang disentuh skrip di-seed + di-snapshot; sisanya pola
// seedAll dan dipulihkan utuh sesudah case.
void runPlant(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_ZN9CPlantMgr28PreUpdateOnceForNewCameraPosERK7CVector",
         0x38F6B0},
        {"_ZN9CPlantMgr22_ColEntityCache_UpdateERK7CVectorh",
         0x38F97C},
        {"_ZN9CPlantMgr6UpdateERK7CVector", 0x38FCF4},
        {"_ZL24_CalcDistanceSqrToEntityP7CEntityRK7CVector",
         0x38FE84},
        {"_ZN9CPlantMgr19_ColEntityCache_AddEP7CEntityh",
         0x38FF68},
        {"_ZN9CPlantMgr22_ColEntityCache_RemoveEP7CEntity",
         0x3900B4}};
    static const GDesc gd[] = {
        {"_ZN9CPlantMgr10m_scanCodeE", 0x8EB988, 2,
         "rev__ZN9CPlantMgr10m_scanCodeE", false, 0, 0},
        {"_ZN9CPlantMgr14m_AmbientColorE", 0x8EB98A, 4,
         "rev__ZN9CPlantMgr14m_AmbientColorE", false, 0, 0},
        {"_ZN9CPlantMgr22m_UnusedColEntListHeadE", 0x8F19B8, 8,
         "rev__ZN9CPlantMgr22m_UnusedColEntListHeadE", false, 0,
         0},
        {"_ZN9CPlantMgr21m_CloseColEntListHeadE", 0x8F19C0, 8,
         "rev__ZN9CPlantMgr21m_CloseColEntListHeadE", false, 0,
         0},
        {"_ZN9CPlantMgr16m_ColEntCacheTabE", 0x8F19C8, 1600,
         "rev__ZN9CPlantMgr16m_ColEntCacheTabE", false, 0, 0},
        {"_ZN8CWeather4WindE", 0xD21728, 4,
         "rev__ZN8CWeather4WindE", false, 0, 0},
        {"_ZN6CTimer22m_snTimeInMillisecondsE", 0xBDC558, 4,
         "rev__ZN6CTimer22m_snTimeInMillisecondsE", false, 0, 0},
        {"WindTabel", 0x885CD8, 64, "rev_WindTabel", false, 0,
         0},
        {"_ZN5CGame8currAreaE", 0xBC2418, 4,
         "rev__ZN5CGame8currAreaE", false, 0, 0},
        {"_ZN10CModelInfo16ms_modelInfoPtrsE", 0xB666E0,
         0x27100, "rev__ZN10CModelInfo16ms_modelInfoPtrsE",
         false, 56, 8},
        {"_ZN6CWorld11ms_aSectorsE", 0xBDCB20, 0x38400,
         "rev__ZN6CWorld11ms_aSectorsE", false, 0x34F00,
         13568},
        {"_ZN6CWorld19ms_nCurrentScanCodeE", 0xC18350, 2,
         "rev__ZN6CWorld19ms_nCurrentScanCodeE", false, 0, 0}};
    static const SDesc sd[] = {
        {"_ZN14CGrassRenderer18SetCurrentScanCodeEt",
         (void*)&recVU<kGrassScan>, 0x38EA38},
        {"_ZN14CGrassRenderer18SetGlobalCameraPosERK7CVector",
         (void*)&rec_GrassCam, 0x38EED8},
        {"_ZN10CTimeCycle13GetAmbientRedEv",
         (void*)&recF0<kAmbientR>, 0x50423C},
        {"_ZN10CTimeCycle15GetAmbientGreenEv",
         (void*)&recF0<kAmbientG>, 0x50425C},
        {"_ZN10CTimeCycle14GetAmbientBlueEv",
         (void*)&recF0<kAmbientB>, 0x50427C},
        {"_ZN14CGrassRenderer20SetGlobalWindBendingEf",
         (void*)&recVF<kGrassWind>, 0x38EF10},
        {"_ZN6CWorld14ClearScanCodesEv",
         (void*)&recV0<kClearScanCodes>, 0x50CE20},
        {"_ZN7CEntity11GetColModelEv",
         (void*)&recPP<kGetColModel>, 0x4CDCDC},
        {"_ZmlRK7CMatrixRK7CVector", (void*)&rec_MatrixMulVec,
         0x53906C},
        {"_Z14TransformPointR5RwV3dRK16CSimpleTransformRKS_",
         (void*)&rec_TransformPoint, 0x4EB7E0},
        {"_ZN7CEntity17RegisterReferenceEPPS_",
         (void*)&recVPP<kRegisterRef>, 0x4F3B58},
        {"_ZN7CEntity19CleanUpOldReferenceEPPS_",
         (void*)&recVP<kCleanUpRef>, 0x4F3E0C},
        {"_ZN10CMemoryMgr6MallocEm",
         (void*)&recPU<kMemMgrMalloc>, 0x6F7A68},
        {"_ZN10CMemoryMgr4FreeEPv", (void*)&recVP<kMemMgrFree>,
         0x6F7A64},
        {"_ZN15ProcObjectMan_c22ProcessTriangleRemovedEP12"
         "CPlantLocTri",
         (void*)&recVP<kProcTriRemoved>, 0x540808},
        {"_ZN17CPlantSurfPropMgr17GetSurfPropertiesEt",
         (void*)&recPU<kSurfProps>, 0x6C0880},
        {"rand", (void*)&rec_RandSink<kRand>, 0},
        {"__cxa_guard_acquire", (void*)&rec_GuardAcquire<kGuardAcquire>, 0},
        {"__cxa_guard_release", (void*)&rec_GuardRelease<kGuardRelease>,
         0}};
    static const RDesc rd[] = {
        {"_ZN9CPlantMgr20CalculateWindBendingEv", 0x38F860,
         false},
        {"_ZN9CPlantMgr34_ProcessEntryCollisionDataSections"
         "EP17CPlantColEntEntryRK7CVectori",
         0x3900E4, false},
        {"_ZN17CPlantColEntEntry8AddEntryEP7CEntity", 0x38FFD8,
         false},
        {"_ZN17CPlantColEntEntry12ReleaseEntryEv", 0x38F5E0,
         false},
        {"_ZN12CPlantLocTri7ReleaseEv", 0x390888, false}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, claims, NARR(claims), gd, NARR(gd),
               sd, NARR(sd), rd, NARR(rd), "b4rw plant setup"))
        return;
    auto seed = [](int side, bool sectorNode) {
        putGlobVal<uint16_t>(side, 0, 0, 5);
        putGlobVal<uint32_t>(side, 1, 0, 0x11223344u);
        // cache tab: close 0,1,2 ; unused 3,4,5
        zeroGlob(side, 4);
        auto entry = [&](int i) {
            return glob(side, 4) + (size_t)i * 0x28;
        };
        auto link = [&](int i, int next, int prev) {
            unsigned char* e = entry(i);
            *reinterpret_cast<void**>(e + 0x18) =
                next >= 0 ? (void*)entry(next) : nullptr;
            *reinterpret_cast<void**>(e + 0x20) =
                prev >= 0 ? (void*)entry(prev) : nullptr;
        };
        link(0, 1, -1);
        link(1, 2, 0);
        link(2, -1, 1);
        link(3, 4, -1);
        link(4, 5, 3);
        link(5, -1, 4);
        *reinterpret_cast<void**>(entry(0)) = fab(side, 11);
        *reinterpret_cast<void**>(entry(1)) = fab(side, 12);
        putGlobPtr(side, 3, 0, entry(0));
        putGlobPtr(side, 2, 0, entry(3));
        putGlobVal<float>(side, 5, 0, 0.1f);
        putGlobVal<uint32_t>(side, 6, 0, 1000);
        for (int i = 0; i < 16; ++i)
            putGlobVal<float>(side, 7, (size_t)i * 4,
                              0.01f * (float)i);
        putGlobVal<int>(side, 8, 0, 3);
        putGlobFab(side, 9, 56, 21);
        std::memset(glob(side, 10) + 0x34F00, 0, 13568);
        if (sectorNode) {
            size_t off = (size_t)(115 * 120 + 115) * 16;
            putGlobFab(side, 10, off, 22);
        }
        putGlobVal<uint16_t>(side, 11, 0, 10);
        // entities F11 dekat area13, F12 area salah,
        // F13 sektor/add area3
        for (int e = 11; e <= 13; ++e) {
            zeroFab(side, e, 0x60);
            putFab(side, e, 0x18, 14);
            putVal<int16_t>(side, e, 0x32, 7);
            putVal<uint16_t>(side, e, 0x48, 1);
        }
        fab(side, 11)[0x4B] = 13;
        fab(side, 12)[0x4B] = 9;
        fab(side, 13)[0x4B] = 3;
        zeroFab(side, 14, 0x40); // matrix
        // colModel F16: sphere centre/radius, colData F17
        zeroFab(side, 16, 0x40);
        putVal<float>(side, 16, 0x18, 1.0f);
        putVal<float>(side, 16, 0x1C, 2.0f);
        putVal<float>(side, 16, 0x20, 3.0f);
        putVal<float>(side, 16, 0x24, 2.0f);
        putFab(side, 16, 0x30, 17);
        zeroFab(side, 17, 0x40);
        putVal<int16_t>(side, 17, 4, 0);
        zeroFab(side, 18, 0x40); // malloc array
        zeroFab(side, 21, 0x40); // modelInfo
        putVal<uint16_t>(side, 21, 0x2C, 0x200);
        zeroFab(side, 22, 0x20); // ptr node
        putFab(side, 22, 0, 13);
    };
    float camArr[3] = {2950.0f, 2950.0f, 0.0f};
    auto preset = [&]() {
        g_pre.retTag[kGetColModel][0] = 16;
        for (int i = 1; i < 16; ++i)
            g_pre.retTag[kGetColModel][i] = 16;
        g_pre.retTag[kMemMgrMalloc][0] = 18;
        g_pre.retInt[kRand][0] = 12345;
        g_pre.retInt[kGuardAcquire][0] = 1;
        g_pre.retInt[kAmbientR][0] = 0;
        g_pre.retInt[kAmbientG][0] = 3;
        g_pre.retInt[kAmbientB][0] = 7;
        g_virtInt = true;
        g_pre.retInt[kVirt][0] = 1;
        g_centre[0] = 2953.0f;
        g_centre[1] = 2954.0f;
        g_centre[2] = 0.0f;
    };
    script(c,
           {"call CalcDist matrix", "call CacheAdd ok",
            "call CacheUpdate normal", "call PreUpdate",
            "call Update"},
           {"asing"}, "b4rw plant dasar", [&](int side) {
               float fr;
               int r;
               void* rp;
               seed(side, false);
               preset();
               invokeClaim(3, [&](void* fn) {
                   fr = reinterpret_cast<float (*)(void*, void*)>(
                       fn)(fab(side, 11), camArr);
               });
               out("call CalcDist matrix ret=" + fhex(fr) +
                   " " + snap());
               seed(side, false);
               preset();
               putPtr(side, 11, 0x18, nullptr);
               g_centre[0] = 2951.0f;
               g_centre[1] = 2950.0f;
               invokeClaim(3, [&](void* fn) {
                   fr = reinterpret_cast<float (*)(void*, void*)>(
                       fn)(fab(side, 11), camArr);
               });
               out("call CalcDist transform ret=" + fhex(fr) +
                   " " + snap());
               seed(side, false);
               preset();
               invokeClaim(4, [&](void* fn) {
                   rp = reinterpret_cast<void* (*)(void*, int)>(
                       fn)(fab(side, 11), 1);
               });
               out("call CacheAdd existing ret=" + ptrTag(rp) +
                   " " + snap());
               seed(side, false);
               preset();
               putGlobPtr(side, 2, 0, nullptr);
               invokeClaim(4, [&](void* fn) {
                   rp = reinterpret_cast<void* (*)(void*, int)>(
                       fn)(fab(side, 13), 1);
               });
               out("call CacheAdd nounused ret=" + ptrTag(rp) +
                   " " + snap());
               seed(side, false);
               preset();
               invokeClaim(4, [&](void* fn) {
                   rp = reinterpret_cast<void* (*)(void*, int)>(
                       fn)(fab(side, 13), 1);
               });
               out("call CacheAdd fail0tri ret=" + ptrTag(rp) +
                   " " + snap());
               seed(side, false);
               preset();
               putVal<int16_t>(side, 17, 4, 2);
               invokeClaim(4, [&](void* fn) {
                   rp = reinterpret_cast<void* (*)(void*, int)>(
                       fn)(fab(side, 13), 1);
               });
               out("call CacheAdd ok ret=" + ptrTag(rp) + " " +
                   snap());
               seed(side, false);
               preset();
               invokeClaim(5, [&](void* fn) {
                   reinterpret_cast<void (*)(void*)>(fn)(
                       fab(side, 11));
               });
               out("call CacheRemove found " + snap());
               seed(side, false);
               preset();
               invokeClaim(5, [&](void* fn) {
                   reinterpret_cast<void (*)(void*)>(fn)(
                       fab(side, 13));
               });
               out("call CacheRemove absent " + snap());
               seed(side, false);
               preset();
               invokeClaim(1, [&](void* fn) {
                   r = reinterpret_cast<int (*)(void*, int)>(fn)(
                       camArr, 1);
               });
               out("call CacheUpdate force ret=" + num(r) +
                   " " + snap());
               seed(side, true);
               preset();
               g_centre[0] = 2950.0f;
               g_centre[1] = 2950.0f;
               putVal<int16_t>(side, 17, 4, 2);
               invokeClaim(1, [&](void* fn) {
                   r = reinterpret_cast<int (*)(void*, int)>(fn)(
                       camArr, 0);
               });
               out("call CacheUpdate normal ret=" + num(r) +
                   " " + snap());
               seed(side, false);
               preset();
               putGlobVal<uint16_t>(side, 11, 0, 0xFFFF);
               putGlobPtr(side, 3, 0, nullptr);
               invokeClaim(1, [&](void* fn) {
                   r = reinterpret_cast<int (*)(void*, int)>(fn)(
                       camArr, 0);
               });
               out("call CacheUpdate scanwrap ret=" + num(r) +
                   " " + snap());
               seed(side, true);
               preset();
               g_centre[0] = 2950.0f;
               g_centre[1] = 2950.0f;
               putVal<int16_t>(side, 17, 4, 2);
               putGlobPtr(side, 3, 0, nullptr);
               putGlobPtr(side, 2, 0, glob(side, 4) + 3 * 0x28);
               *reinterpret_cast<void**>(glob(side, 4) +
                                         3 * 0x28 + 0x18) =
                   nullptr;
               invokeClaim(1, [&](void* fn) {
                   r = reinterpret_cast<int (*)(void*, int)>(fn)(
                       camArr, 0);
               });
               out("call CacheUpdate unusedhabis ret=" +
                   num(r) + " " + snap());
               seed(side, false);
               preset();
               g_centre[0] = 2950.0f;
               g_centre[1] = 2950.0f;
               invokeClaim(0, [&](void* fn) {
                   r = reinterpret_cast<int (*)(void*)>(fn)(
                       camArr);
               });
               out("call PreUpdate ret=" + num(r) + " " +
                   snap());
               seed(side, false);
               preset();
               putGlobVal<float>(side, 5, 0, 0.6f);
               invokeClaim(2, [&](void* fn) {
                   r = reinterpret_cast<int (*)(void*)>(fn)(
                       camArr);
               });
               out("call Update ret=" + num(r) + " " + snap());
               seed(side, false);
               preset();
               invokeClaim(2, [&](void* fn) {
                   r = reinterpret_cast<int (*)(void*)>(fn)(
                       camArr);
               });
               out("call Update2 ret=" + num(r) + " " + snap());
               dumpState();
           });
    script(c, {"mutasi(mode=1)", "call CacheRemove reentrant"},
           {"asing"}, "b4rw plant mutasi", [&](int side) {
               seed(side, false);
               preset();
               g_centre[0] = 2950.0f;
               g_centre[1] = 2950.0f;
               setMutate(kGrassScan, 1, 1, [&](int) {
                   invokeClaim(5, [&](void* fn) {
                       reinterpret_cast<void (*)(void*)>(fn)(
                           fab(side, 13));
                   });
                   out("call CacheRemove reentrant " + snap());
               });
               invokeClaim(0, [&](void* fn) {
                   int r = reinterpret_cast<int (*)(void*)>(fn)(
                       camArr);
                   out("call PreUpdate mutasi ret=" + num(r) +
                       " " + snap());
               });
               dumpState();
           });
}

// G. ClumpAtomicGtaStreamRead 1
void runClump(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_ZL24ClumpAtomicGtaStreamReadP8RwStreamP11rwFrameListP14rpGeometryList",
         0x6F4904}};
    static const SDesc sd[] = {
        {"_Z17RwStreamFindChunkP8RwStreamjPjS1_",
         (void*)&rec_StreamFindChunk, 0x27C9F4},
        {"_Z12RwStreamReadP8RwStreamPvj",
         (void*)&rec_StreamRead, 0x28091C},
        {"_Z14RpAtomicCreatev", (void*)&recP0<kAtomicCreate>,
         0x2BA3EC},
        {"_Z16RpAtomicSetFrameP8RpAtomicP7RwFrame",
         (void*)&recVPP<kAtomicSetFrame>, 0x2BA5C8},
        {"_Z19RpAtomicSetGeometryP8RpAtomicP10RpGeometryj",
         (void*)&recVPU<kAtomicSetGeometry>, 0x2BA5F8},
        {"_Z20RpGeometryStreamReadP8RwStream",
         (void*)&recPP<kGeometryStreamRead>, 0x2BD4F8},
        {"_Z17RpGeometryDestroyP10RpGeometry",
         (void*)&recVP<kGeometryDestroy>, 0x2BC668},
        {"_Z15RpAtomicDestroyP8RpAtomic",
         (void*)&recVP<kAtomicDestroy>, 0x2BA534}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, claims, NARR(claims), nullptr, 0,
               sd, NARR(sd), nullptr, 0, "b4rw clump setup"))
        return;
    auto seed = [](int side, int numFrames, int numGeoms) {
        zeroFab(side, 1, 0x40); // stream
        zeroFab(side, 2, 0x20); // frameList
        putVal<int>(side, 2, 0, numFrames);
        putFab(side, 2, 8, 3);
        zeroFab(side, 3, 0x20);
        putFab(side, 3, 0, 7);
        putFab(side, 3, 8, 7);
        zeroFab(side, 4, 0x20); // geometryList
        putVal<int>(side, 4, 0, numGeoms);
        putFab(side, 4, 8, 5);
        zeroFab(side, 5, 0x20);
        putFab(side, 5, 0, 8);
        putFab(side, 5, 8, 8);
        zeroFab(side, 6, 0x40); // atomic
        zeroFab(side, 7, 0x20); // frame
        zeroFab(side, 8, 0x20); // geometry
        uint32_t info[3] = {1, 1, 0xAB};
        setSeq(info, sizeof info);
        g_chunkLen = 12;
    };
    using Fn = void* (*)(void*, void*, void*);
    script(c,
           {"call Clump list", "call Clump streamgeom",
            "call Clump findfail"},
           {"asing"}, "b4rw clump dasar", [&](int side) {
               void* rp;
               auto call = [&](const char* label) {
                   invokeClaim(0, [&](void* fn) {
                       rp = ((Fn)fn)(fab(side, 1), fab(side, 2),
                                     fab(side, 4));
                   });
                   out(std::string("call Clump ") + label +
                       " ret=" + ptrTag(rp) + " " + snap());
               };
               seed(side, 2, 2);
               g_pre.retInt[kStreamFindChunk][0] = 1;
               g_pre.retTag[kAtomicCreate][0] = 6;
               call("list");
               seed(side, 0, 0);
               g_pre.retInt[kStreamFindChunk][0] = 1;
               g_pre.retInt[kStreamFindChunk][1] = 1;
               g_pre.retTag[kAtomicCreate][0] = 6;
               g_pre.retTag[kGeometryStreamRead][0] = 8;
               call("streamgeom");
               seed(side, 2, 2);
               g_pre.retInt[kStreamFindChunk][0] = 0;
               call("findfail");
               seed(side, 2, 2);
               g_chunkLen = 8;
               g_pre.retInt[kStreamFindChunk][0] = 1;
               call("badlen");
               seed(side, 2, 2);
               g_pre.retInt[kStreamFindChunk][0] = 1;
               g_pre.retTag[kAtomicCreate][0] = -1;
               call("createfail");
               seed(side, 2, 0);
               g_pre.retInt[kStreamFindChunk][0] = 1;
               g_pre.retInt[kStreamFindChunk][1] = 0;
               g_pre.retTag[kAtomicCreate][0] = 6;
               call("geomfindfail");
               seed(side, 2, 0);
               g_pre.retInt[kStreamFindChunk][0] = 1;
               g_pre.retInt[kStreamFindChunk][1] = 1;
               g_pre.retTag[kAtomicCreate][0] = 6;
               g_pre.retTag[kGeometryStreamRead][0] = -1;
               call("geomreadfail");
               dumpState();
           });
    script(c, {"mutasi(mode=1)", "call Clump reentrant"},
           {"asing"}, "b4rw clump mutasi", [&](int side) {
               seed(side, 2, 2);
               g_pre.retInt[kStreamFindChunk][0] = 1;
               g_pre.retInt[kStreamFindChunk][1] = 0;
               g_pre.retTag[kAtomicCreate][0] = 6;
               setMutate(kAtomicCreate, 1, 1, [&](int) {
                   invokeClaim(0, [&](void* fn) {
                       void* rp = ((Fn)fn)(fab(side, 1),
                                           fab(side, 2),
                                           fab(side, 4));
                       out("call Clump reentrant ret=" +
                           ptrTag(rp) + " " + snap());
                   });
               });
               invokeClaim(0, [&](void* fn) {
                   void* rp = ((Fn)fn)(fab(side, 1), fab(side, 2),
                                       fab(side, 4));
                   out("call Clump mutasi ret=" + ptrTag(rp) +
                       " " + snap());
               });
               dumpState();
           });
}
} // namespace batch4rw

DT_TEST(renderware, brw4_barstate,
        "_Z16_rwGLHandleBlendP8RwRaster",
        "_Z31_rwOpenGLSetRenderStateNoExtras13RwRenderStatePv",
        "_Z23_rwOpenGLSetRenderState13RwRenderStatePv") {
    batch4rw::runBarstate(c);
}
DT_TEST(renderware, brw4_emu_rq, "_Z15SetTargetCoordsb",
        "_Z23emu_DropAltRenderTargetv",
        "_Z22InitializeShaderClosetv",
        "_Z20RQ_Command_rqCleanupRPc") {
    batch4rw::runEmuRq(c);
}
DT_TEST(renderware, brw4_graphics_thread,
        "_Z14GraphicsThreadPv",
        "_ZN11RenderQueue10InitializeEv") {
    batch4rw::runGraphics(c);
}
DT_TEST(renderware, brw4_chase_heap,
        "_Z20_rxChaseDependenciesP10RxPipeline",
        "_ZL22HeapFreeBlocksNewEntryP6RxHeap") {
    batch4rw::runChase(c);
}
DT_TEST(renderware, brw4_texdb_world_node,
        "_ZN22TextureDatabaseRuntime9FullyLoadEv",
        "_ZL17WorldSectorRenderP13RpWorldSectorPv",
        "_ZL32openglAtomicAllInOnePipelineInitP14RxPipelineNode",
        "_ZL31openglDefaultAtomicReinstanceCBPvP10RwResEntryPK12RpMeshHeaderiPFiS_P24RxOpenGLMeshInstanceDataiiE",
        "_ZL37openglWorldSectorAllInOnePipelineInitP14RxPipelineNode",
        "_ZN24RxOpenGLMeshInstanceData10DrawStoredEv") {
    batch4rw::runTexWorld(c);
}
DT_TEST(renderware, brw4_plant,
        "_ZN9CPlantMgr28PreUpdateOnceForNewCameraPosERK7CVector",
        "_ZN9CPlantMgr22_ColEntityCache_UpdateERK7CVectorh",
        "_ZN9CPlantMgr6UpdateERK7CVector",
        "_ZL24_CalcDistanceSqrToEntityP7CEntityRK7CVector",
        "_ZN9CPlantMgr19_ColEntityCache_AddEP7CEntityh",
        "_ZN9CPlantMgr22_ColEntityCache_RemoveEP7CEntity") {
    batch4rw::runPlant(c);
}
DT_TEST(renderware, brw4_clump,
        "_ZL24ClumpAtomicGtaStreamReadP8RwStreamP11rwFrameListP14rpGeometryList") {
    batch4rw::runClump(c);
}
