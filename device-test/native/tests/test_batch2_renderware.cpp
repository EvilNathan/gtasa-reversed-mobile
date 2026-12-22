// Differential A/B batch2 RenderWare: sudut baru
// untuk sisa belum terklaim sesudah batch1
// (test_batch_renderware.cpp, 65 simbol).
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat): RenderWare
// 2.341 baris, verified 818, sisa belum terklaim
// regex 139 baris (dua __cxx_global_array_dtor
// 4-byte ret di 0x232E00/0x232E04 sudah terklaim
// qualified wave30, bukan sisa). File ini mengklaim
// 49 simbol / 12 case; sisa sesudah file ini 90
// baris. Tiap simbol tepat 1 baris ledger, status
// `reversed`, subsystem RenderWare, literal mangled
// muncul di DT_TEST dan body case.
//
// Sudut baru per simbol (alasan sah menilai ulang
// badan yang batch1 lewati sebagai direct-bl /
// daun / D0):
// (1) Direct-bl/tail ke callee verified/terklaim
//     atau terklaim di batch ini: callee jalan
//     ASLI di kedua sisi (orig->orig, rev->rev_),
//     tidak di-patch. Setup memverifikasi callee
//     ada di kedua DSO, alamat orig persis ledger,
//     dan untuk callee PLT slot GOT orig menunjuk
//     base+alamat ledger serta slot GOT rev
//     menunjuk rev_<callee> persis (RDesc). Contoh:
//     OpenGLIm2DRenderPrimitive/Indexed ->
//     SetupScreenSpaceProjection (terklaim batch1,
//     PLT asli), _rwOpenGLRasterRenderScaled/Render
//     -> OpenGLRasterRenderFunc -> OpenGLLockAndCopy-
//     Rasters (direct, batch ini), HandleTexture-
//     Enhancements -> HandleForceZOff/HandleDecalZ
//     (PLT asli, batch ini), ES2Shader::Build ->
//     CheckCompile (terklaim batch1, direct) +
//     InitializeAfterCompile (direct, batch ini),
//     wrapped_glCompressedTexImage2D x2 -> dxtSwizzler
//     InlineSwizzleATC/SwizzlePVR/CreateUncompressed-
//     Texture16 (verified, direct asli),
//     RxRenderStateVectorCreate -> LoadDriverState
//     (terklaim batch1, direct), openglDefaultAtomic-
//     InstanceCB -> VertexArray (direct, batch ini),
//     CPlantColEntEntry::ReleaseEntry ->
//     CPlantLocTri::Release (terklaim, direct),
//     CPlantMgr::Shutdown -> ReleaseEntry (direct,
//     batch ini), emu_glEnd -> emu_glEndInternal
//     (tail, batch ini), emu_SwapAltRenderTarget ->
//     emu_FlushAltRenderTarget (direct, batch ini),
//     TextureDatabaseRuntime GetRWTexture/LoadFull-
//     Texture/UpdateStreaming/UpdateTextureStreaming/
//     GetTexture/ListOverrun/D0 -> LoadInstance/
//     CreateRaster/GetEntry/GetRWTexture/LoadFull-
//     Texture/D1 (direct, batch ini) +
//     StreamFullTexture/DeleteTextures/MarkTextures-
//     AsUnrendered/LoadPNG (terklaim, direct asli).
// (2) Sink seberang GOT-recorder: PLT/GOT di luar
//     callee asli (termasuk sink di dalam callee
//     asli) diganti perekam di kedua DSO dengan
//     preset + fabrikasi yang dinyatakan; isi
//     seberang sink TIDAK diklaim. Slot GOT disaring
//     hanya R_AARCH64_JUMP_SLOT/GLOB_DAT.
// (3) Daun terlewat batch1: _PropDownElimPath
//     (396 B, rekursi sendiri, tanpa panggilan) dan
//     _rxOpenGLAllInOneAtomicInstanceVertexArray
//     (1.036 B, tanpa panggilan selain global
//     RwHackNoCompressedTexCoords) di-oracle penuh
//     dari state fabrikasi + hash ternormalisasi.
// (4) D0 terlewat batch1: TextureDatabaseRuntime
//     D0 (36 B: direct D1 batch ini + operator
//     delete PLT sink) beserta D1/D2 (444 B).
//     D0 daun skeleton RQTexture::~RQTexture
//     (4 B ret) TIDAK diklaim.
//
// Ditolak per simbol batch1 tetap ditolak, termasuk
// _rwGLHandleBlend (karenanya _rwOpenGLSetRender-
// State/NoExtras yang direct-bl ke sana juga tidak
// diklaim: callee direct-nya ditolak+belum terklaim),
// CPlantMgr cache add/remove, FullyLoad, RenderQueue::
// Initialize, emu_DropAltRenderTarget, RQ_Command_
// rqCleanup, RxRenderStateVectorGetDefaultRender-
// StateVector, ES2RQShaderBinding::Setup,
// SetTargetCoords (ter-inline di Resolve/Flush;
// badannya sendiri tidak diklaim), ClumpAtomicGta-
// StreamRead, WorldSectorRender, HeapFreeBlocks-
// NewEntry, _CalcDistanceSqrToEntity, openglDefault-
// AtomicReinstanceCB, PipelineInit x2, DrawStored,
// InitializeShaderCloset, CCustomBuildingRenderer
// Initialise/Shutdown, textureCompare (daun tetapi
// ditolak per simbol), RQ_CheckError/rqBuildShader
// (jalur trap), dan skeleton/gate: ES2BindActive-
// Textures, rqSwapBuffers, rqDebugMarker,
// _rwOpenGLRasterRenderFast (12 B forwarding konstan),
// customCarPipelineSetupAtomicCB (4 B), RQTexture D0
// (4 B ret), gdtor ret. Gate murni tidak diklaim;
// wrapper yang diklaim (RenderScaled/Render, glEnd,
// SwapAlt, D0 texdb) punya logika sendiri yang
// dibedakan skripnya (argumen turunan cFormat,
// flag shader-state, flushedSinceSwap, delete).
//
// Bukti badan: disasm/dynsym/relokasi libGTASA.so
// ab39a4ce (SHA-256 ab39a4ce9f3e83ef8a54e7772b42
// fd86772ab720e30eb4f50ce38fb79a073355) di samptest,
// alamat+ukuran sama ledger; hash terkunci 12527bfd
// BELUM TERBUKTI untuk rincian slot ini. Setup gagal
// eksplisit bila fn klaim/callee orig bukan
// base+alamat ledger persis, fn rev/callee rev
// hilang, slot GOT callee-asli PLT tidak menunjuk
// target yang dinyatakan, slot GOT sink orig tidak
// menunjuk target ledger (atau null untuk UND/libc),
// slot GOT data global orig/rev tidak menunjuk
// storage yang di-seed, global rev hilang, atau
// storage global tumpang-tindih. Global orig di-seed
// in-place base+alamat, rev via revNamedFn
// rev_<nama> (static TU rev__ZL...); nilai disimpan
// dan dipulihkan utuh sesudah case. CurrRasterTarget
// rev punya dua storage (anon-namespace BaSpriteGl
// untuk wrapper/ClearRect, _ZL16CurrRasterTarget
// BaSpriteGlFree2 untuk RenderFunc/LockAndCopy):
// keduanya di-seed, yang pertama lewat setter
// terklaim _rwOpenGLSetRasterContext jalan asli
// kedua sisi, yang kedua via revNamedFn; orig satu
// storage 0x8901B8. Asimetri alamat storage/
// fabrikasi/stack dinyatakan: perekam hanya mencatat
// tag fabrikasi/global + hash ternormalisasi (kata
// pointer sejajar ke fabrikasi/global/callback/DSO
// diganti kode tag sebelum hash). Oracle log+state
// persis + model-check hadir/absen; tiap simbol
// dipanggil dan dibedakan skripnya (cabang, preset
// sink, mutasi perekam sekali per skrip di sink yang
// dinyatakan, reentransi di sink yang dinyatakan;
// hasil sink ditangkap sebelum mutasi).
//
// Semantik perekam yang menulis state dinyatakan
// eksplisit (fabrikasi sink): glGetFloatv/glGetIntegerv/
// glGetShaderiv/glGetProgramiv menulis preset int/
// float; glGetString mengembalikan string fabrikasi
// per pname; glGen* menulis id preset; BuildSource
// menulis string fabrikasi; strcpy/strncat/strdup/
// strcmp/strstr/memcpy/memmove/memset/snprintf
// menjalankan semantik libc (snprintf ke buffer
// fabrikasi); malloc mengembalikan fabrikasi preset
// (isi tidak di-zero kecuali pemanggil memset);
// RwStreamRead menulis byte preset deterministik;
// HashString preset; RenderStateGet menulis preset.
// Callback virtual fabrikasi: vtable fabrikasi dengan
// perekam per slot (Select/SetWrap/UploadMip/
// SetAniso/SetMipMode/GetTexture dan sejenisnya),
// argumen dicatat apa adanya. Sink lain mencatat +
// preset return. Allocator engine (rwmalloc/rwfree
// di RwGlobals fabrikasi, CMemoryMgr::Malloc/Free
// PLT) adalah sink fabrikasi, bukan heap asli.
//
// Unchecked: isi seberang sink, sink memutasi slot
// GOT itu sendiri, alias global/fabrikasi selain
// yang diskrip, reentransi lintas klaim selain yang
// diskrip, slot/global rev di DSO terkunci 12527bfd
// (setup gagal eksplisit bila hilang), dynamic-init
// libdtrev dineuter infra (global/fabrikasi di-seed
// per skrip), jadwal reload selain yang dimutasi per
// skrip. Counts[3] tak-terinisialisasi di
// ReevaluateLightingFlags (quirk orig) tidak
// teramati: skrip hanya memakai bucket 0/3 yang
// terdeterminasi dari preset GetLight.
//
// BELUM TERBUKTI: file ini belum dijalankan di
// perangkat; verified tidak naik karena file ini
// ditulis. Integrator: regen cases.inc/ledger.inc
// lewat device-test/tools/gen_includes.py; case
// yang lulus menaikkan tepat simbol daftarnya.

#define _GNU_SOURCE 1
#include "../framework.h"

#include <cstdarg>
#include <cstdint>
#include <csignal>
#include <csetjmp>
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

namespace batch2rw {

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
std::string dhex(double d) {
    uint64_t u;
    std::memcpy(&u, &d, 8);
    char buf[24];
    std::snprintf(buf, sizeof buf, "%016llx",
                  (unsigned long long)u);
    return buf;
}

constexpr int kNumFab = 24;
constexpr size_t kFabSize = 0x800;
alignas(16) static unsigned char g_fab[2][kNumFab][kFabSize];
int g_side = 0;
constexpr int kMaxClaim = 16;
void* g_claimFn[2][kMaxClaim] = {};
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
    size_t snapOff;
    size_t snapSize;
};
constexpr int kMaxGlob = 32;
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
// ba/world/custom/barstate/texworld/plant/clump walau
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
        if (q >= fabBase && q < fabBase + kNumFab * kFabSize) {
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
    kArraysReset, kArraysVertex, kArraysIndices,
    kArraysVertexAttrib, kArraysDrawCurrent, kMatrixMode,
    kPushMatrix, kPopMatrix, kLoadIdentity, kScalef,
    kScaled, kTranslated, kRasterLock, kRasterUnlock,
    kLockPalette, kUnlockPalette, kNextPow2, kGlEnable,
    kGlDisable, kGlViewport, kGlBegin, kGlEnd, kGlColor4f,
    kGlTexCoord2f, kGlVertex2f, kGlClear, kGlScissor,
    kGlGetFloatv, kGlClearColor, kEngineWinH, kMutexObtain,
    kMutexRelease, kQueueProcess, kQueueFlush, kMemcpy,
    kTexturingDetail, kCameraNormals, kDetailTexture,
    kMobileEffect, kGetLight, kSetLightType, kGetLightByType,
    kDepthWriteOn, kIsAltTarget, kIsAltDrawing, kBuildSource,
    kHashString, kStrdup, kRQCreateShader, kRegisterShader,
    kCheckThread, kGlUseProgram, kGlGetUniformLoc,
    kGlUniform1i, kGlCreateProgram, kGlCreateShader,
    kGlShaderSource, kGlCompileShader, kGlGetShaderiv,
    kGlGetShaderInfoLog, kGlAttachShader, kGlBindAttribLoc,
    kGlLinkProgram, kGlGetProgramiv, kDebugOut, kStrcpy,
    kStrncat, kMalloc, kFree, kMemmove, kGlGetError,
    kGlFrontFace, kGlGetString, kStrcmp, kStrstr, kGlHint,
    kSystemChip, kGlGetIntegerv, kGlPolygonOffset,
    kES2InitTextures, kRQTextureCreate, kGlCompressedTex,
    kGlTexImage, kRwErrorSet, kRwError, kRenderStateGet,
    kArraysDelete, kArraysStore, kMemMgrMalloc, kMemMgrFree,
    kCleanUpRef, kRegisterRef, kGetColModel, kSurfProps,
    kProcTriRemoved, kAtomicDestroy, kFrameDestroy,
    kAtomicSetFrame, kTextureDestroy, kFindTxdSlot,
    kRemoveTxdSlot, kHeapMalloc, kHeapRealloc, kMemset,
    kStreamFindChunk, kStreamRead, kGeometryStreamRead,
    kFrameListRead, kFrameListDeinit, kImageCreate,
    kImageDestroy, kImageFindFormat, kRasterCreate,
    kRasterSetFromImage, kImageAllocate, kImageCopy,
    kImageResample, kImageGamma, kGlColor4ubv, kGlTexCoord2fv,
    kGlVertex3fv, kPushLoadMatrix, kRTSelect, kRTClear,
    kRTCreate, kRTDelete, kCustomShaderCreate,
    kCustomShaderSet, kCustomShaderUniform, kGlVertex3f,
    kGetSelected, kResetBlend, kIsAltDrawing2, kOpDelete,
    kOpNew, kTextureCreate, kTextureSetName, kTextureSetRaster,
    kRasterDestroy, kListingRQFormat, kListingMipCount,
    kListingMipSize, kConvertRaw32, kFileSetPos, kFileRead,
    kFileClose, kRLEDecompress, kGetPNGFilename, kTimeMS,
    kCheckPump, kSnprintf, kVirt, kEngineMalloc, kEngineFree,
    kAssignShader, kRQSetDescription, kGLDrawMode,
    kRQDrawNonIndexed, kTextureAnnihilate, kRtPNGRead,
    kNumSinks
};
const char* kSinkName[kNumSinks] = {
    "emu_ArraysReset", "emu_ArraysVertex", "emu_ArraysIndices",
    "emu_ArraysVertexAttrib", "emu_ArraysDrawCurrent",
    "emu_glMatrixMode", "emu_glPushMatrix", "emu_glPopMatrix",
    "emu_glLoadIdentity", "emu_glScalef", "emu_glScaled",
    "emu_glTranslated", "RwRasterLock", "RwRasterUnlock",
    "RwRasterLockPalette", "RwRasterUnlockPalette",
    "_rwOpenGLNextPowerOf2", "emu_glEnable", "emu_glDisable",
    "emu_glViewport", "emu_glBegin", "emu_glEnd",
    "emu_glColor4f", "emu_glTexCoord2f", "emu_glVertex2f",
    "emu_glClear", "emu_glScissor", "emu_glGetFloatv",
    "emu_glClearColor", "_rwOpenGLGetEngineWindowHeight",
    "OS_MutexObtain", "OS_MutexRelease", "RenderQueueProcess",
    "RenderQueueFlush", "memcpy", "emu_TexturingSetEnhancedDetail",
    "emu_SetCameraBasedNormals", "emu_TextureSetDetailTexture",
    "GetMobileEffectSetting", "GetLight", "SetLightToTypeIndex",
    "GetLightByType", "rwIsDepthWriteOn", "emu_IsAltRenderTarget",
    "emu_IsAltDrawing", "RQShaderBuildSource", "HashString",
    "strdup", "RQCreateShader", "RegisterShader", "RQ_CheckThread",
    "glUseProgram", "glGetUniformLocation", "glUniform1i",
    "glCreateProgram", "glCreateShader", "glShaderSource",
    "glCompileShader", "glGetShaderiv", "glGetShaderInfoLog",
    "glAttachShader", "glBindAttribLocation", "glLinkProgram",
    "glGetProgramiv", "OS_DebugOut", "strcpy", "strncat",
    "malloc", "free", "memmove", "glGetError", "glFrontFace",
    "glGetString", "strcmp", "strstr", "glHint", "OS_SystemChip",
    "glGetIntegerv", "glPolygonOffset", "ES2InitTextures",
    "RQTextureCreate", "glCompressedTexImage2D", "glTexImage2D",
    "RwErrorSet", "_rwerror", "RwRenderStateGet",
    "emu_ArraysDelete", "emu_ArraysStore", "CMemoryMgrMalloc",
    "CMemoryMgrFree", "CleanUpOldReference", "RegisterReference",
    "GetColModel", "GetSurfProperties", "ProcessTriangleRemoved",
    "RpAtomicDestroy", "RwFrameDestroy", "RpAtomicSetFrame",
    "RwTextureDestroy", "FindTxdSlot", "RemoveTxdSlot",
    "CMemoryHeapMalloc", "CMemoryHeapRealloc", "memset",
    "RwStreamFindChunk", "RwStreamRead", "RpGeometryStreamRead",
    "_rwFrameListStreamRead", "_rwFrameListDeinitialize",
    "RwImageCreate", "RwImageDestroy", "RwImageFindRasterFormat",
    "RwRasterCreate", "RwRasterSetFromImage",
    "RwImageAllocatePixels", "RwImageCopy", "RwImageResample",
    "RwImageGammaCorrect", "emu_glColor4ubv", "emu_glTexCoord2fv",
    "emu_glVertex3fv", "emu_glPushAndLoadMatrix", "RTSelect",
    "RTClear", "RTCreate", "RTDelete", "emu_CustomShaderCreate",
    "emu_CustomShaderSet", "emu_CustomShaderUniform",
    "emu_glVertex3f", "RQTextureGetSelected", "ResetBlend",
    "emu_IsAltDrawingB", "opDelete", "opNew", "RwTextureCreate",
    "RwTextureSetName", "RwTextureSetRaster", "RwRasterDestroy",
    "TextureListingGetRQFormat", "TextureListingGetMipCount",
    "TextureListingGetMipSize", "RQTextureConvertToRaw32",
    "OS_FileSetPosition", "OS_FileRead", "OS_FileClose",
    "RLEDecompress", "GetPNGFilename", "OS_TimeMS",
    "CheckForPump", "snprintf", "VirtCb", "engineMalloc",
    "engineFree", "AssignShader", "RQSetDescription",
    "GLDrawModeToRQ", "RQDrawNonIndexed",
    "TextureAnnihilate", "RtPNGImageRead"};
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
// sebelum mutasi; log sesudah semantik tulis sink,
// sebelum mutasi.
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
template <int S> void recVPI(void* p, int a) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[S];
    logSink(S, "p=" + ptrTag(p) + ",a=" + num(a));
    maybeMutate(S);
}
template <int S> void recVUP(uint32_t a, void* p) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[S];
    logSink(S, "a=" + num(a) + ",p=" + ptrTag(p));
    maybeMutate(S);
}
template <int S> void recVUU(uint32_t a, uint32_t b) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[S];
    logSink(S, "a=" + num(a) + ",b=" + num(b));
    maybeMutate(S);
}
template <int S> void recVII(int a, int b) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[S];
    logSink(S, "a=" + num(a) + ",b=" + num(b));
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
template <int S> void recVDDD(double a, double b, double c) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[S];
    logSink(S, "a=" + dhex(a) + ",b=" + dhex(b) + ",c=" +
                   dhex(c));
    maybeMutate(S);
}
template <int S> void recVIIII(int a, int b, int c, int d) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[S];
    logSink(S, "a=" + num(a) + ",b=" + num(b) + ",c=" + num(c) +
                   ",d=" + num(d));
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
template <int S> int recIU(uint32_t a) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[S];
    int ret = retInt(S);
    logSink(S, "a=" + num(a) + ",ret=" + num(ret));
    maybeMutate(S);
    return ret;
}
template <int S> int recII(int a) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[S];
    int ret = retInt(S);
    logSink(S, "a=" + num(a) + ",ret=" + num(ret));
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
template <int S> void* recPU(uint32_t a) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[S];
    void* ret = retPtr(S);
    logSink(S, "a=" + num(a) + ",ret=" + ptrTag(ret));
    maybeMutate(S);
    return ret;
}
template <int S> void recVL(uint64_t a) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[S];
    logSink(S, "a=" + num((long long)a));
    maybeMutate(S);
}

// Recorder khusus semantik tulis (fabrikasi dinyatakan).
void* rec_RasterLock(void* p, uint32_t a, int b) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kRasterLock];
    void* ret = retPtr(kRasterLock);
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
void rec_ArraysVertex(void* p, uint32_t a, uint32_t b,
                      uint32_t c) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kArraysVertex];
    logSink(kArraysVertex, "p=" + ptrTag(p) + ",a=" + num(a) +
                               ",b=" + num(b) + ",c=" + num(c));
    maybeMutate(kArraysVertex);
}
void rec_ArraysIndices(void* p, uint32_t a, uint32_t b) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kArraysIndices];
    logSink(kArraysIndices, "p=" + ptrTag(p) + ",a=" + num(a) +
                                ",b=" + num(b));
    maybeMutate(kArraysIndices);
}
void rec_ArraysVertexAttrib(uint32_t a, int b, uint32_t c,
                            uint8_t d, int e) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kArraysVertexAttrib];
    logSink(kArraysVertexAttrib,
            "a=" + num(a) + ",b=" + num(b) + ",c=" + num(c) +
                ",d=" + num(d) + ",e=" + num(e));
    maybeMutate(kArraysVertexAttrib);
}
uint64_t rec_ArraysStore(uint8_t a, uint8_t b) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[kArraysStore];
    uint64_t ret = (uint64_t)(uint32_t)retInt(kArraysStore);
    logSink(kArraysStore, "a=" + num(a) + ",b=" + num(b) +
                              ",ret=" + num((long long)ret));
    maybeMutate(kArraysStore);
    return ret;
}
void rec_GlGetFloatv(uint32_t a, float* p) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kGlGetFloatv];
    if (p)
        for (int i = 0; i < 4; ++i) p[i] = 0.25f * (i + 1);
    logSink(kGlGetFloatv, "a=" + num(a) + ",p=" + ptrTag(p));
    maybeMutate(kGlGetFloatv);
}
void rec_BuildSource(uint32_t flags, const char** pixel,
                     const char** vertex) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kBuildSource];
    if (pixel) *pixel = (const char*)fab(g_side, 21);
    if (vertex) *vertex = (const char*)fab(g_side, 22);
    logSink(kBuildSource, "flags=" + num(flags));
    maybeMutate(kBuildSource);
}
uint32_t rec_HashString(const char* s) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[kHashString];
    uint32_t ret = (uint32_t)retInt(kHashString);
    logSink(kHashString,
            "s=" + strTag(s) + ",ret=" + num(ret));
    maybeMutate(kHashString);
    return ret;
}
char* rec_Strdup(const char* s) {
    bool active_ = recActive();
    RecGuard guard_;
    if (!active_) {
        if (!s) return nullptr;
        char* r = (char*)realMalloc(realStrlen(s) + 1);
        if (r) realStrcpy(r, s);
        return r;
    }
    ++g_count[kStrdup];
    char* ret = (char*)retPtr(kStrdup);
    if (ret && s) realStrcpy(ret, s);
    logSink(kStrdup, "s=" + strTag(s) + ",ret=" + ptrTag(ret));
    maybeMutate(kStrdup);
    return ret;
}
void* rec_RQCreateShader(const char* p, const char* q,
                         uint32_t a) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kRQCreateShader];
    void* ret = retPtr(kRQCreateShader);
    logSink(kRQCreateShader, "p=" + strTag(p) + ",q=" + strTag(q) +
                                 ",a=" + num(a) +
                                 ",ret=" + ptrTag(ret));
    maybeMutate(kRQCreateShader);
    return ret;
}
int rec_GlGetUniformLoc(uint32_t a, const char* s) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return -1;
    ++g_count[kGlGetUniformLoc];
    int ret = retInt(kGlGetUniformLoc);
    logSink(kGlGetUniformLoc, "a=" + num(a) + ",s=" + strTag(s) +
                                  ",ret=" + num(ret));
    maybeMutate(kGlGetUniformLoc);
    return ret;
}
void rec_GlShaderSource(uint32_t a, int b, const char* const* p,
                        const int* q) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kGlShaderSource];
    logSink(kGlShaderSource,
            "a=" + num(a) + ",b=" + num(b) +
                ",src=" + (p ? strTag(*p) : std::string("NULL")) +
                ",len=" + num(q ? *q : -999));
    maybeMutate(kGlShaderSource);
}
template <int S> void rec_GlGetiv(uint32_t a, uint32_t b,
                                  int* p) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[S];
    if (p) *p = retInt(S);
    logSink(S, "a=" + num(a) + ",b=" + num(b) + ",p=" + ptrTag(p) +
                   ",val=" + num(p ? *p : -999));
    maybeMutate(S);
}
void rec_GlGetShaderInfoLog(uint32_t a, int b, int* len,
                            char* log) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kGlGetShaderInfoLog];
    if (len) *len = 4;
    if (log) std::strcpy(log, "log!");
    logSink(kGlGetShaderInfoLog,
            "a=" + num(a) + ",b=" + num(b));
    maybeMutate(kGlGetShaderInfoLog);
}
void rec_GlBindAttribLoc(uint32_t a, uint32_t b, const char* s) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kGlBindAttribLoc];
    logSink(kGlBindAttribLoc,
            "a=" + num(a) + ",b=" + num(b) + ",s=" + strTag(s));
    maybeMutate(kGlBindAttribLoc);
}
char* rec_Strcpy(char* d, const char* s) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return realStrcpy(d, s);
    ++g_count[kStrcpy];
    if (d && s) realStrcpy(d, s);
    logSink(kStrcpy, "d=" + ptrTag(d) + ",s=" + strTag(s));
    maybeMutate(kStrcpy);
    return d;
}
char* rec_Strncat(char* d, const char* s, size_t n) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return realStrncat(d, s, n);
    ++g_count[kStrncat];
    if (d && s) realStrncat(d, s, n);
    logSink(kStrncat, "d=" + ptrTag(d) + ",s=" + strTag(s) +
                          ",n=" + num((long long)n));
    maybeMutate(kStrncat);
    return d;
}
int rec_Strcmp(const char* a, const char* b) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return realStrcmp(a, b);
    ++g_count[kStrcmp];
    int ret = (a && b) ? realStrcmp(a, b) : 0;
    logSink(kStrcmp, "a=" + strTag(a) + ",b=" + strTag(b) +
                         ",ret=" + num(ret));
    maybeMutate(kStrcmp);
    return ret;
}
char* rec_Strstr(const char* a, const char* b) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return realStrstr(a, b);
    ++g_count[kStrstr];
    char* ret = (a && b) ? const_cast<char*>(realStrstr(a, b))
                         : nullptr;
    logSink(kStrstr, "a=" + strTag(a) + ",b=" + strTag(b) +
                         ",hit=" + num(ret ? 1 : 0));
    maybeMutate(kStrstr);
    return ret;
}
void* rec_Malloc(size_t n) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return realMalloc(n);
    ++g_count[kMalloc];
    void* ret = retPtr(kMalloc);
    logSink(kMalloc, "n=" + num((long long)n) +
                         ",ret=" + ptrTag(ret));
    maybeMutate(kMalloc);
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
void* rec_Memmove(void* d, const void* s, size_t n) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return realMemmove(d, s, n);
    ++g_count[kMemmove];
    if (d && s && n) realMemmove(d, s, n);
    logSink(kMemmove, "d=" + ptrTag(d) + ",s=" + ptrTag(s) +
                          ",n=" + num((long long)n));
    maybeMutate(kMemmove);
    return d;
}
void* rec_Memset(void* d, int v, size_t n) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return realMemset(d, v, n);
    ++g_count[kMemset];
    if (d && n) realMemset(d, v, n);
    logSink(kMemset, "d=" + ptrTag(d) + ",v=" + num(v) +
                         ",n=" + num((long long)n));
    maybeMutate(kMemset);
    return d;
}
const char* rec_GlGetString(uint32_t a) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kGlGetString];
    // String fabrikasi per pname di fab 21/22/23 di-seed
    // skrip; retTag memilih fabrikasi.
    const char* ret = (const char*)retPtr(kGlGetString);
    logSink(kGlGetString, "a=" + num(a) + ",ret=" + strTag(ret));
    maybeMutate(kGlGetString);
    return ret;
}
void rec_GlGetIntegerv(uint32_t a, int* p) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kGlGetIntegerv];
    if (p) *p = retInt(kGlGetIntegerv);
    logSink(kGlGetIntegerv, "a=" + num(a) + ",val=" +
                                num(p ? *p : -999));
    maybeMutate(kGlGetIntegerv);
}
void* rec_RQTextureCreate(uint32_t fmt, uint32_t w, uint32_t h,
                          bool mips) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kRQTextureCreate];
    void* ret = retPtr(kRQTextureCreate);
    logSink(kRQTextureCreate,
            "fmt=" + num(fmt) + ",w=" + num(w) + ",h=" + num(h) +
                ",mips=" + num(mips ? 1 : 0) +
                ",ret=" + ptrTag(ret));
    maybeMutate(kRQTextureCreate);
    return ret;
}
void rec_GlCompressedTex(uint32_t t, int lvl, uint32_t fmt,
                         int w, int h, int border, int size,
                         const void* data) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kGlCompressedTex];
    logSink(kGlCompressedTex,
            "t=" + num(t) + ",lvl=" + num(lvl) +
                ",fmt=" + num(fmt) + ",w=" + num(w) +
                ",h=" + num(h) + ",border=" + num(border) +
                ",size=" + num(size) + ",data=" + ptrTag(data));
    maybeMutate(kGlCompressedTex);
}
// Batch66: px hasil dekompresi DXT adalah heap malloc
// di dalam claim (wrapped batch65 px=asing kedua sisi);
// alamat heap tak bisa dibandingkan, isi piksel bisa.
// Fab/global tetap ptrTag; heap di-hash sebesar
// w*h*bpp (bpp dari type/format, cap 4096).
std::string pxTag(const void* px, int w, int h,
                  uint32_t format, uint32_t type) {
    std::string t = ptrTag(px);
    if (t != "asing" || w <= 0 || h <= 0 || w > 2048 ||
        h > 2048)
        return t;
    int bpp = (type == 32820 || type == 32819 ||
               type == 5123 || type == 5122)
                  ? 2
              : type == 5126 ? 16
              : (type == 5121 || type == 5120)
                  ? (format == 6408 ? 4 : format == 6407 ? 3 : 1)
                  : 4;
    size_t n = (size_t)w * (size_t)h * (size_t)bpp;
    if (n > 4096) n = 4096;
    return "HEAP:" +
           hashTag(reinterpret_cast<const unsigned char*>(px),
                   n);
}
void rec_GlTexImage(uint32_t t, int lvl, int fmt, int w, int h,
                    int border, uint32_t format, uint32_t type,
                    const void* px) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kGlTexImage];
    logSink(kGlTexImage,
            "t=" + num(t) + ",lvl=" + num(lvl) +
                ",fmt=" + num(fmt) + ",w=" + num(w) +
                ",h=" + num(h) + ",border=" + num(border) +
                ",format=" + num(format) + ",type=" + num(type) +
                ",px=" + pxTag(px, w, h, format, type));
    maybeMutate(kGlTexImage);
}
int rec_RwError(int code, ...) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[kRwError];
    int ret = retInt(kRwError);
    logSink(kRwError, "code=" + num(code) + ",ret=" + num(ret));
    maybeMutate(kRwError);
    return ret;
}
int rec_RenderStateGet(int state, void* p) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[kRenderStateGet];
    int ret = retInt(kRenderStateGet);
    if (p) *reinterpret_cast<int*>(p) = retInt(kRenderStateGet) + 100;
    logSink(kRenderStateGet, "state=" + num(state) +
                                 ",p=" + ptrTag(p) +
                                 ",ret=" + num(ret));
    maybeMutate(kRenderStateGet);
    return ret;
}
void* rec_MemMgrMalloc(unsigned long n) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kMemMgrMalloc];
    void* ret = retPtr(kMemMgrMalloc);
    logSink(kMemMgrMalloc, "n=" + num((long long)n) +
                               ",ret=" + ptrTag(ret));
    maybeMutate(kMemMgrMalloc);
    return ret;
}
void* rec_HeapMalloc(void* heap, unsigned long n) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kHeapMalloc];
    void* ret = retPtr(kHeapMalloc);
    logSink(kHeapMalloc, "heap=" + ptrTag(heap) +
                             ",n=" + num((long long)n) +
                             ",ret=" + ptrTag(ret));
    maybeMutate(kHeapMalloc);
    return ret;
}
void* rec_HeapRealloc(void* heap, void* p, unsigned long n) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kHeapRealloc];
    void* ret = retPtr(kHeapRealloc);
    logSink(kHeapRealloc, "heap=" + ptrTag(heap) +
                              ",p=" + ptrTag(p) +
                              ",n=" + num((long long)n) +
                              ",ret=" + ptrTag(ret));
    maybeMutate(kHeapRealloc);
    return ret;
}
int rec_StreamFindChunk(void* s, uint32_t type, uint32_t* len,
                        uint32_t* ver) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[kStreamFindChunk];
    int ret = retInt(kStreamFindChunk);
    if (len) *len = (uint32_t)retInt(kStreamFindChunk) + 1000;
    if (ver) *ver = 0x1803;
    logSink(kStreamFindChunk,
            "s=" + ptrTag(s) + ",type=" + num(type) +
                ",ret=" + num(ret));
    maybeMutate(kStreamFindChunk);
    return ret;
}
uint32_t rec_StreamRead(void* s, void* buf, uint32_t n) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[kStreamRead];
    uint32_t ret = (uint32_t)retInt(kStreamRead);
    if (buf)
        for (uint32_t i = 0; i < n && i < 64; ++i)
            reinterpret_cast<unsigned char*>(buf)[i] =
                (unsigned char)(i * 7 + 3);
    logSink(kStreamRead, "s=" + ptrTag(s) + ",buf=" + ptrTag(buf) +
                             ",n=" + num(n) +
                             ",ret=" + num(ret));
    maybeMutate(kStreamRead);
    return ret;
}
void* rec_ImageCreate(int w, int h, int d) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kImageCreate];
    void* ret = retPtr(kImageCreate);
    logSink(kImageCreate, "w=" + num(w) + ",h=" + num(h) +
                              ",d=" + num(d) +
                              ",ret=" + ptrTag(ret));
    maybeMutate(kImageCreate);
    return ret;
}
int rec_ImageFindFormat(void* img, int type, int* w, int* h,
                        int* d, int* f) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[kImageFindFormat];
    int ret = retInt(kImageFindFormat);
    if (w) *w = 128;
    if (h) *h = 64;
    if (d) *d = 32;
    if (f) *f = 0x504;
    logSink(kImageFindFormat, "img=" + ptrTag(img) +
                                  ",type=" + num(type) +
                                  ",ret=" + num(ret));
    maybeMutate(kImageFindFormat);
    return ret;
}
void* rec_RasterCreate(int w, int h, int d, int f) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kRasterCreate];
    void* ret = retPtr(kRasterCreate);
    logSink(kRasterCreate, "w=" + num(w) + ",h=" + num(h) +
                               ",d=" + num(d) + ",f=" + num(f) +
                               ",ret=" + ptrTag(ret));
    maybeMutate(kRasterCreate);
    return ret;
}
void rec_RTSelect(void* p, bool b) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kRTSelect];
    logSink(kRTSelect, "p=" + ptrTag(p) + ",b=" + num(b ? 1 : 0));
    maybeMutate(kRTSelect);
}
void rec_RTClear(uint32_t flags, float* color, float depth,
                 int stencil) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kRTClear];
    logSink(kRTClear, "flags=" + num(flags) +
                          ",color=" +
                          (color ? fhex(color[0]) + "," +
                                       fhex(color[1]) + "," +
                                       fhex(color[2]) + "," +
                                       fhex(color[3])
                                 : std::string("NULL")) +
                          ",depth=" + fhex(depth) +
                          ",stencil=" + num(stencil));
    maybeMutate(kRTClear);
}
void* rec_RTCreate(uint32_t w, uint32_t h, int ct, int dt) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kRTCreate];
    void* ret = retPtr(kRTCreate);
    logSink(kRTCreate, "w=" + num(w) + ",h=" + num(h) +
                           ",ct=" + num(ct) + ",dt=" + num(dt) +
                           ",ret=" + ptrTag(ret));
    maybeMutate(kRTCreate);
    return ret;
}
void* rec_CustomShaderCreate(const char* p, const char* q) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kCustomShaderCreate];
    void* ret = retPtr(kCustomShaderCreate);
    logSink(kCustomShaderCreate,
            "p=" + ptrTag(p) + ",q=" + ptrTag(q) +
                ",ret=" + ptrTag(ret));
    maybeMutate(kCustomShaderCreate);
    return ret;
}
void rec_CustomShaderUniform(void* sh, uint32_t id, int n,
                             float* v) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kCustomShaderUniform];
    std::string vals;
    if (v)
        for (int i = 0; i < n && i < 4; ++i)
            vals += (i ? "," : "") + fhex(v[i]);
    logSink(kCustomShaderUniform,
            "sh=" + ptrTag(sh) + ",id=" + num(id) +
                ",n=" + num(n) + ",v=(" + vals + ")");
    maybeMutate(kCustomShaderUniform);
}
void* rec_GetSelected(int unit) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kGetSelected];
    void* ret = retPtr(kGetSelected);
    logSink(kGetSelected, "unit=" + num(unit) +
                              ",ret=" + ptrTag(ret));
    maybeMutate(kGetSelected);
    return ret;
}
void* rec_TextureCreate(void* raster) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kTextureCreate];
    void* ret = retPtr(kTextureCreate);
    logSink(kTextureCreate, "raster=" + ptrTag(raster) +
                                ",ret=" + ptrTag(ret));
    maybeMutate(kTextureCreate);
    return ret;
}
void* rec_TextureSetName(void* tex, const char* name) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kTextureSetName];
    logSink(kTextureSetName, "tex=" + ptrTag(tex) +
                                 ",name=" + strTag(name));
    maybeMutate(kTextureSetName);
    return tex;
}
void* rec_TextureSetRaster(void* tex, void* raster) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kTextureSetRaster];
    logSink(kTextureSetRaster, "tex=" + ptrTag(tex) +
                                   ",raster=" + ptrTag(raster));
    maybeMutate(kTextureSetRaster);
    return tex;
}
uint32_t rec_ListingMipSize(void* self, uint32_t level) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[kListingMipSize];
    uint32_t ret = (uint32_t)retInt(kListingMipSize);
    logSink(kListingMipSize, "self=" + ptrTag(self) +
                                 ",level=" + num(level) +
                                 ",ret=" + num(ret));
    maybeMutate(kListingMipSize);
    return ret;
}
void rec_ConvertRaw32(void* dst, void* src, uint32_t w,
                      uint32_t h, int fmt) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kConvertRaw32];
    logSink(kConvertRaw32, "dst=" + ptrTag(dst) +
                               ",src=" + ptrTag(src) +
                               ",w=" + num(w) + ",h=" + num(h) +
                               ",fmt=" + num(fmt));
    maybeMutate(kConvertRaw32);
}
void rec_FileRead(void* file, void* dst, int n) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kFileRead];
    if (dst)
        for (int i = 0; i < n && i < 64; ++i)
            reinterpret_cast<unsigned char*>(dst)[i] =
                (unsigned char)(i * 11 + 5);
    logSink(kFileRead, "file=" + ptrTag(file) +
                           ",dst=" + ptrTag(dst) +
                           ",n=" + num(n));
    maybeMutate(kFileRead);
}
void rec_RLEDecompress(void* dst, uint32_t dstSize, const void* src,
                       uint32_t segSize, uint32_t segCount) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kRLEDecompress];
    logSink(kRLEDecompress,
            "dst=" + ptrTag(dst) + ",dstSize=" + num(dstSize) +
                ",src=" + ptrTag(src) +
                ",segSize=" + num(segSize) +
                ",segCount=" + num(segCount));
    maybeMutate(kRLEDecompress);
}
// Member TextureDatabase: arg pertama this, bukan buf.
// Recorder lama menulis "fab.png" ke objek db dan
// melog buffer stack sebagai name.
void rec_GetPNGFilename(void* self, char* outBuf,
                        const char* name) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kGetPNGFilename];
    if (outBuf) std::strcpy(outBuf, "fab.png");
    std::string bt = ptrTag(outBuf);
    if (bt == "asing") bt = "stack";
    logSink(kGetPNGFilename, "this=" + ptrTag(self) +
                                 ",out=" + bt +
                                 ",name=" + strTag(name));
    maybeMutate(kGetPNGFilename);
}
int rec_Snprintf(char* buf, size_t n, const char* fmt, ...) {
    bool active_ = recActive();
    RecGuard guard_;
    if (!active_) {
        initRealLibc();
        if (!g_real.vsnprintfFn) return 0;
        va_list ap;
        va_start(ap, fmt);
        int r = g_real.vsnprintfFn(buf, n, fmt, ap);
        va_end(ap);
        return r;
    }
    ++g_count[kSnprintf];
    va_list ap;
    va_start(ap, fmt);
    int ret = (buf && fmt) ? std::vsnprintf(buf, n, fmt, ap) : 0;
    va_end(ap);
    logSink(kSnprintf, "buf=" + ptrTag(buf) +
                           ",n=" + num((long long)n) +
                           ",fmt=" + strTag(fmt) +
                           ",out=" + strTag(buf) +
                           ",ret=" + num(ret));
    maybeMutate(kSnprintf);
    return ret;
}
void* rec_EngineMalloc(size_t n) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kEngineMalloc];
    void* ret = retPtr(kEngineMalloc);
    logSink(kEngineMalloc, "n=" + num((long long)n) +
                               ",ret=" + ptrTag(ret));
    maybeMutate(kEngineMalloc);
    return ret;
}
// Callback virtual fabrikasi: satu perekam per slot vtable.
template <int Slot>
void* rec_Virt(void* self, long a, long b) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kVirt];
    void* ret = retPtr(kVirt);
    // Batch66: slot6 = RQTexture::Select(uint32 stage);
    // a adalah stage int, b register sampah (asing/DSO
    // beda antar sisi, sprite/emu batch65). Slot lain
    // tetap log a/b apa adanya.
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
    uintptr_t origTarget; // 0 = UND/libc, slot wajib non-null
};
// Callee asli (verified/terklaim/batch ini): tidak di-patch.
// plt=true: slot GOT kedua DSO wajib menunjuk target persis.
// plt=false: direct-bl, cukup fn kedua sisi + alamat orig.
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

// Batch63 alias fortify (lihat batch5): rev TU dengan dest
// size diketahui memanggil __strcpy_chk/__strncat_chk/
// __memcpy_chk/__memmove_chk, orig bentuk polos. Recorder
// _chk mendelegasikan ke recorder polos agar log identik.
char* rec_StrcpyChk(char* d, const char* s, size_t) {
    return rec_Strcpy(d, s);
}
char* rec_StrncatChk(char* d, const char* s, size_t n,
                     size_t) {
    return rec_Strncat(d, s, n);
}
void* rec_MemcpyChk(void* d, const void* s, size_t n,
                    size_t) {
    return rec_Memcpy(d, s, n);
}
void* rec_MemmoveChk(void* d, const void* s, size_t n,
                     size_t) {
    return rec_Memmove(d, s, n);
}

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
    // Callee asli: verifikasi, jangan patch.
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
    // Batch63 alias fortify: patch __<sink>_chk di sisi mana pun
    // yang punya slotnya, hanya sink polos terdeklarasi case ini.
    {
        struct ChkAlias { const char* plain; void* rec; };
        const ChkAlias aliases[] = {
            {"strcpy", (void*)&rec_StrcpyChk},
            {"strncat", (void*)&rec_StrncatChk},
            {"memcpy", (void*)&rec_MemcpyChk},
            {"memmove", (void*)&rec_MemmoveChk}};
        for (const ChkAlias& al : aliases) {
            bool declared = false;
            for (int i = 0; i < nSink; ++i)
                if (std::strcmp(sdesc[i].name, al.plain) == 0)
                    declared = true;
            if (!declared) continue;
            std::string chk =
                std::string("__") + al.plain + "_chk";
            for (int side = 0; side < 2; ++side) {
                for (void** slot : findGotSlots(
                         g_claimFn[side][0], chk.c_str())) {
                    bool dup = false;
                    for (auto& patch : s.patches)
                        if (patch.slot == slot) dup = true;
                    if (dup) continue;
                    s.patches.emplace_back();
                    if (!s.patches.back().apply(slot, al.rec))
                        ok = false;
                }
            }
        }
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
    std::strcpy((char*)fab(side, 21), "pixel {a;b;}");
    std::strcpy((char*)fab(side, 22), "vertex {c;d;}");
    std::strcpy((char*)fab(side, 23), "file.cpp");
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
// RenderQueue fabrikasi: queue Fq, buffer Fb. multiThread=1
// menekan Process; queueEnd jauh menekan Flush, kecuali
// skrip mengubahnya. Kata antrean teramati di snap.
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

// ---------------------------------------------------------- cases
void runIm2D(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_ZL25OpenGLIm2DRenderPrimitive15RwPrimitiveTypeP14"
         "RwOpenGLVertexi",
         0x23E9C0},
        {"_ZL32OpenGLIm2DRenderIndexedPrimitive15RwPrimitiveType"
         "P14RwOpenGLVertexiPti",
         0x23EA8C}};
    static const GDesc gd[] = {
        {"_ZL10PrimLookup", 0x8900D8, 28, "rev__ZL10PrimLookup",
         true, 0, 0},
        {"dgGGlobals", 0x8900F8, 16, "rev_dgGGlobals", false, 0,
         0}};
    static const SDesc sd[] = {
        {"_Z15emu_ArraysResetv", (void*)&recV0<kArraysReset>,
         0x25022C},
        {"_Z16emu_ArraysVertexPvjjj", (void*)&rec_ArraysVertex,
         0x250288},
        {"_Z17emu_ArraysIndicesPvjj", (void*)&rec_ArraysIndices,
         0x250240},
        {"_Z22emu_ArraysVertexAttribjijhi",
         (void*)&rec_ArraysVertexAttrib, 0x2502BC},
        {"_Z21emu_ArraysDrawCurrentj",
         (void*)&recVU<kArraysDrawCurrent>, 0x2505C0},
        {"_Z16emu_glMatrixModej", (void*)&recVU<kMatrixMode>,
         0x24D8DC},
        {"_Z16emu_glPushMatrixv", (void*)&recV0<kPushMatrix>,
         0x24D908},
        {"_Z15emu_glPopMatrixv", (void*)&recV0<kPopMatrix>,
         0x24DA00},
        {"_Z18emu_glLoadIdentityv", (void*)&recV0<kLoadIdentity>,
         0x24DA30},
        {"_Z12emu_glScaleffff", (void*)&recVFFF<kScalef>,
         0x24DE74},
        {"_Z12emu_glScaledddd", (void*)&recVDDD<kScaled>,
         0x24DDD0},
        {"_Z16emu_glTranslatedddd", (void*)&recVDDD<kTranslated>,
         0x24DF0C}};
    static const RDesc rd[] = {
        {"_Z26SetupScreenSpaceProjectionv", 0x23EC7C, true}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, claims, 2, gd, 2, sd, 12, rd, 1,
               "b2rw im2d setup"))
        return;
    auto seed = [](int side, bool camera, uint8_t ctype) {
        uint32_t prim[7] = {0, 1, 3, 4, 5, 6, 0};
        std::memcpy(glob(side, 0), prim, sizeof prim);
        zeroGlob(side, 1);
        if (camera) putGlobFab(side, 1, 0, 1);
        zeroFab(side, 1, 0x100);
        putFab(side, 1, 0x80, 2);
        zeroFab(side, 2, 0x100);
        putFab(side, 2, 0, 2);
        putVal<int>(side, 2, 0x18, 64);
        putVal<int>(side, 2, 0x1C, 32);
        putVal<uint8_t>(side, 2, 0x2C, ctype);
    };
    script(c,
           {"emu_glMatrixMode[sink](a=5889,",
            "emu_glScalef[sink](", "emu_glScaled[sink](",
            "emu_glTranslated[sink](",
            "emu_ArraysDrawCurrent[sink](a=4,",
            "emu_ArraysIndices[sink](p=F4+0x0,a=5123,b=6,",
            "emu_ArraysDrawCurrent[sink](a=1,",
            "call Im2DPrimitive ret=1",
            "call Im2DIndexed ret=1"},
           {"asing"}, "b2rw im2d dasar", [&](int side) {
               seed(side, true, 5);
               int ret = 0;
               invokeClaim(0, [&](void* fn) {
                   ret = reinterpret_cast<int (*)(int, void*, int)>(
                       fn)(3, fab(side, 3), 4);
               });
               out("call Im2DPrimitive ret=" + num(ret) + " " +
                   snap());
               invokeClaim(1, [&](void* fn) {
                   ret = reinterpret_cast<int (*)(int, void*, int,
                                                  void*, int)>(
                       fn)(1, fab(side, 3), 4, fab(side, 4), 6);
               });
               out("call Im2DIndexed ret=" + num(ret) + " " +
                   snap());
               seed(side, false, 0);
               invokeClaim(0, [&](void* fn) {
                   ret = reinterpret_cast<int (*)(int, void*, int)>(
                       fn)(6, fab(side, 3), 1);
               });
               out("call Im2DPrimitive nocam ret=" + num(ret) +
                   " " + snap());
               dumpState();
           });
    script(c, {"mutasi(mode=1)", "call Im2DPrimitive reentrant"},
           {"asing"}, "b2rw im2d mutasi", [&](int side) {
               seed(side, true, 0);
               setMutate(kArraysReset, 1, 1, [&](int) {
                   invokeClaim(0, [&](void* fn) {
                       int r = reinterpret_cast<int (*)(int, void*,
                                                        int)>(
                           fn)(2, fab(side, 3), 2);
                       out("call Im2DPrimitive reentrant ret=" +
                           num(r) + " " + snap());
                   });
               });
               invokeClaim(0, [&](void* fn) {
                   int r = reinterpret_cast<int (*)(int, void*, int)>(
                       fn)(3, fab(side, 3), 3);
                   out("call Im2DPrimitive mutasi ret=" + num(r) +
                       " " + snap());
               });
               dumpState();
           });
}

void runSprite(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_ZL24OpenGLLockAndCopyRastersP8RwRasterP6RwRectii",
         0x242AA0},
        {"_ZL22OpenGLRasterRenderFuncP8RwRasterP6RwRectii",
         0x241E10},
        {"_Z27_rwOpenGLRasterRenderScaledPvS_i", 0x241DF8},
        {"_Z21_rwOpenGLRasterRenderPvS_i", 0x2423C4},
        {"_Z24_rwOpenGLRasterClearRectPvS_i", 0x2423E8}};
    static const GDesc gd[] = {
        {"_ZL16CurrRasterTarget", 0x8901B8, 8,
         "rev__ZL16CurrRasterTarget", true, 0, 0},
        {"RasterExtOffset", 0x890108, 4, "rev_RasterExtOffset",
         false, 0, 0},
        {"renderQueue", 0x89A238, 8, "rev_renderQueue", false, 0,
         0}};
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
        {"_Z11emu_glClearj", (void*)&recVU<kGlClear>, 0x24EAC0},
        {"_Z13emu_glScissoriiii", (void*)&recVIIII<kGlScissor>,
         0x24EB2C},
        {"_Z15emu_glGetFloatvjPf", (void*)&rec_GlGetFloatv,
         0x24E94C},
        {"_Z16emu_glClearColorffff",
         (void*)&recVFFFF<kGlClearColor>, 0x24EAFC},
        {"_Z30_rwOpenGLGetEngineWindowHeightv",
         (void*)&recI0<kEngineWinH>, 0x2431B8},
        {"_Z14OS_MutexObtainPv", (void*)&recVP<kMutexObtain>,
         0x31B5A0},
        {"_Z15OS_MutexReleasePv", (void*)&recVP<kMutexRelease>,
         0x31B5B4},
        {"_ZN11RenderQueue7ProcessEv",
         (void*)&recIP<kQueueProcess>, 0x2677D4},
        {"_ZN11RenderQueue5FlushEv", (void*)&recVP<kQueueFlush>,
         0x267878},
        {"memcpy", (void*)&rec_Memcpy, 0}};
    static const RDesc rd[] = {
        {"_Z25_rwOpenGLSetRasterContextPvS_i", 0x242A90, false}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, claims, 5, gd, 3, sd, 23, rd, 1,
               "b2rw sprite setup"))
        return;
    void* setter[2] = {c.origFn("_Z25_rwOpenGLSetRasterContextPvS_i"),
                       c.revFn("_Z25_rwOpenGLSetRasterContextPvS_i")};
    auto raster = [](int side, int idx, uint8_t ctype,
                     uint8_t cformat, int w, int h, int stride) {
        zeroFab(side, idx, 0x200);
        putFab(side, idx, 0, idx);
        putVal<int>(side, idx, 0x18, w);
        putVal<int>(side, idx, 0x1C, h);
        putVal<int>(side, idx, 0x24, stride);
        putVal<uint8_t>(side, idx, 0x2C, ctype);
        putVal<uint8_t>(side, idx, 0x2E, cformat);
        putFab(side, idx, 0x80, 7);
    };
    auto seed = [&](int side, uint8_t currType, uint8_t currFmt,
                    uint8_t srcType, uint8_t srcFmt) {
        putGlobVal<int>(side, 1, 0, 0x80);
        putGlobFab(side, 2, 0, 5);
        seedQueue(side, 5, 6);
        raster(side, 1, currType, currFmt, 64, 32, 16);
        raster(side, 2, srcType, srcFmt, 4, 2, 16);
        zeroFab(side, 3, 0x40);
        putVal<int>(side, 3, 0, 1);
        putVal<int>(side, 3, 4, 2);
        putVal<int>(side, 3, 8, 8);
        putVal<int>(side, 3, 12, 4);
        zeroFab(side, 7, 0x40);
        // CurrRasterTarget kedua storage rev + orig.
        putGlobFab(side, 0, 0, 1);
        reinterpret_cast<int (*)(void*, void*, int)>(
            setter[side])(nullptr, fab(side, 1), 0);
    };
    script(c,
           {"RwRasterLock[sink](p=F1+0x0,a=0,b=1,",
            "memcpy[sink](d=F8+0x0,s=F9+0x0,n=16,",
            "call LockAndCopy ret=1",
            "call LockAndCopy mismatch ret=0",
            "call RenderFunc cpu ret=1",
            "VirtCb[sink](slot=6,this=F7+0x0,",
            "emu_glBegin[sink](a=7,", "call RenderFunc quad ret=1",
            "call RenderScaled ret=1", "call RasterRender ret=1",
            "call ClearRect cpu ret=1",
            "emu_glScissor[sink](a=1,b=474,c=8,d=4,",
            "call ClearRect gl ret=1", "call ClearRect type3 ret=0"},
           {"asing"}, "b2rw sprite dasar", [&](int side) {
               int ret = 0;
               seed(side, 0, 5, 0, 5);
               g_pre.retTag[kRasterLock][0] = 8;
               g_pre.retTag[kRasterLock][1] = 9;
               invokeClaim(0, [&](void* fn) {
                   ret = reinterpret_cast<int (*)(void*, void*, int,
                                                  int)>(
                       fn)(fab(side, 2), fab(side, 3), 0, 0);
               });
               out("call LockAndCopy ret=" + num(ret) + " " +
                   snap());
               seed(side, 0, 5, 0, 6);
               invokeClaim(0, [&](void* fn) {
                   ret = reinterpret_cast<int (*)(void*, void*, int,
                                                  int)>(
                       fn)(fab(side, 2), fab(side, 3), 0, 0);
               });
               out("call LockAndCopy mismatch ret=" + num(ret) +
                   " " + snap());
               seed(side, 0, 5, 0, 5);
               g_pre.retTag[kRasterLock][0] = 8;
               g_pre.retTag[kRasterLock][1] = 9;
               invokeClaim(1, [&](void* fn) {
                   ret = reinterpret_cast<int (*)(void*, void*, int,
                                                  int)>(
                       fn)(fab(side, 2), fab(side, 3), 0, 0);
               });
               out("call RenderFunc cpu ret=" + num(ret) + " " +
                   snap());
               seed(side, 2, 5, 0, 0x16);
               g_pre.retInt[kNextPow2][0] = 4;
               g_pre.retInt[kNextPow2][1] = 2;
               invokeClaim(1, [&](void* fn) {
                   ret = reinterpret_cast<int (*)(void*, void*, int,
                                                  int)>(
                       fn)(fab(side, 2), fab(side, 3), 1, 0);
               });
               out("call RenderFunc quad ret=" + num(ret) + " " +
                   snap());
               seed(side, 2, 5, 0, 0x16);
               g_pre.retInt[kNextPow2][0] = 4;
               g_pre.retInt[kNextPow2][1] = 2;
               invokeClaim(2, [&](void* fn) {
                   ret = reinterpret_cast<int (*)(void*, void*, int)>(
                       fn)(fab(side, 2), fab(side, 3), 0);
               });
               out("call RenderScaled ret=" + num(ret) + " " +
                   snap());
               seed(side, 2, 5, 0, 0x15);
               g_pre.retInt[kNextPow2][0] = 4;
               g_pre.retInt[kNextPow2][1] = 2;
               invokeClaim(3, [&](void* fn) {
                   ret = reinterpret_cast<int (*)(void*, void*, int)>(
                       fn)(fab(side, 2), fab(side, 3), 0);
               });
               out("call RasterRender ret=" + num(ret) + " " +
                   snap());
               seed(side, 0, 5, 0, 5);
               g_pre.retTag[kRasterLock][0] = 8;
               invokeClaim(4, [&](void* fn) {
                   ret = reinterpret_cast<int (*)(void*, void*, int)>(
                       fn)(nullptr, fab(side, 3), 0x11223344);
               });
               out("call ClearRect cpu ret=" + num(ret) + " " +
                   snap());
               seed(side, 2, 5, 0, 5);
               g_pre.retInt[kEngineWinH][0] = 480;
               invokeClaim(4, [&](void* fn) {
                   ret = reinterpret_cast<int (*)(void*, void*, int)>(
                       fn)(nullptr, fab(side, 3), 0xFF804020);
               });
               out("call ClearRect gl ret=" + num(ret) + " " +
                   snap());
               seed(side, 3, 5, 0, 5);
               invokeClaim(4, [&](void* fn) {
                   ret = reinterpret_cast<int (*)(void*, void*, int)>(
                       fn)(nullptr, fab(side, 3), 0);
               });
               out("call ClearRect type3 ret=" + num(ret) + " " +
                   snap());
               dumpState();
           });
    script(c,
           {"mutasi(mode=1)", "call RenderScaled reentrant",
            "RwRasterLockPalette[sink](",
            "call LockAndCopy palette ret=0"},
           {"asing"}, "b2rw sprite mutasi", [&](int side) {
               seed(side, 2, 5, 0, 0x16);
               g_pre.retInt[kNextPow2][0] = 4;
               g_pre.retInt[kNextPow2][1] = 2;
               setMutate(kGlBegin, 1, 1, [&](int) {
                   seed(side, 2, 5, 0, 0x16);
                   g_pre.retInt[kNextPow2][0] = 4;
                   g_pre.retInt[kNextPow2][1] = 2;
                   invokeClaim(2, [&](void* fn) {
                       int r = reinterpret_cast<int (*)(void*, void*,
                                                        int)>(
                           fn)(fab(side, 2), fab(side, 3), 0);
                       out("call RenderScaled reentrant ret=" +
                           num(r) + " " + snap());
                   });
               });
               invokeClaim(1, [&](void* fn) {
                   int r = reinterpret_cast<int (*)(void*, void*, int,
                                                  int)>(
                       fn)(fab(side, 2), fab(side, 3), 1, 1);
                   out("call RenderFunc mutasi ret=" + num(r) + " " +
                       snap());
               });
               seed(side, 0, 0x65, 0, 0x65);
               g_pre.retTag[kRasterLock][0] = 8;
               g_pre.retTag[kRasterLock][1] = 9;
               g_pre.retTag[kLockPalette][0] = -1;
               invokeClaim(0, [&](void* fn) {
                   int r = reinterpret_cast<int (*)(void*, void*, int,
                                                  int)>(
                       fn)(fab(side, 2), fab(side, 3), 0, 0);
                   out("call LockAndCopy palette ret=" + num(r) +
                       " " + snap());
               });
               dumpState();
           });
}

void runHandles(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_Z25HandleTextureEnhancementsP8RwRaster", 0x241688},
        {"_Z15HandleForceZOfft", 0x24191C},
        {"_Z12HandleDecalZt", 0x241AE0}};
    static const GDesc gd[] = {
        {"_ZL11RenderState", 0x890120, 0x80,
         "rev__ZL11RenderState", true, 0, 0},
        {"textureEnhanced", 0x8901A0, 4, "rev_textureEnhanced",
         false, 0, 0},
        {"textureDetail", 0x8901A4, 4, "rev_textureDetail", false,
         0, 0},
        {"textureCameraNormals", 0x8901A8, 4,
         "rev_textureCameraNormals", false, 0, 0},
        {"textureForceZOff", 0x8901AC, 4, "rev_textureForceZOff",
         false, 0, 0},
        {"textureDecalZ", 0x8901B0, 4, "rev_textureDecalZ", false,
         0, 0},
        {"gNoDetailTextures", 0x8901B4, 4, "rev_gNoDetailTextures",
         false, 0, 0},
        {"_ZN22TextureDatabaseRuntime14detailTexturesE", 0x89AA70,
         16, "rev__ZN22TextureDatabaseRuntime14detailTexturesE",
         false, 0, 0},
        {"RasterExtOffset", 0x890108, 4, "rev_RasterExtOffset",
         false, 0, 0},
        {"renderQueue", 0x89A238, 8, "rev_renderQueue", false, 0,
         0}};
    static const SDesc sd[] = {
        {"_Z30emu_TexturingSetEnhancedDetailh",
         (void*)&recVU<kTexturingDetail>, 0x24FEF0},
        {"_Z25emu_SetCameraBasedNormalsh",
         (void*)&recVU<kCameraNormals>, 0x252B4C},
        {"_Z27emu_TextureSetDetailTexturePvj",
         (void*)&recVPU<kDetailTexture>, 0x24FF28},
        {"_Z22GetMobileEffectSettingv",
         (void*)&recI0<kMobileEffect>, 0x70AD80},
        {"_Z13emu_glDisablej", (void*)&recVU<kGlDisable>,
         0x24E5F8},
        {"_Z14OS_MutexObtainPv", (void*)&recVP<kMutexObtain>,
         0x31B5A0},
        {"_Z15OS_MutexReleasePv", (void*)&recVP<kMutexRelease>,
         0x31B5B4},
        {"_ZN11RenderQueue7ProcessEv",
         (void*)&recIP<kQueueProcess>, 0x2677D4},
        {"_ZN11RenderQueue5FlushEv", (void*)&recVP<kQueueFlush>,
         0x267878}};
    static const RDesc rd[] = {
        {"_Z15HandleForceZOfft", 0x24191C, true},
        {"_Z12HandleDecalZt", 0x241AE0, true}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, claims, 3, gd, 10, sd, 9, rd, 2,
               "b2rw handles setup"))
        return;
    auto seed = [](int side, uint16_t flags) {
        zeroGlob(side, 0);
        putGlobVal<int>(side, 0, 0x30, 1);
        putGlobVal<int>(side, 0, 0x7C, 2);
        for (int i = 1; i <= 6; ++i) putGlobVal<int>(side, i, 0, 0);
        putGlobVal<uint32_t>(side, 7, 0, 4);
        putGlobVal<uint32_t>(side, 7, 4, 1);
        putGlobFab(side, 7, 8, 3);
        putGlobVal<int>(side, 8, 0, 0x80);
        putGlobFab(side, 9, 0, 5);
        seedQueue(side, 5, 6);
        zeroFab(side, 1, 0x200);
        putFab(side, 1, 0x38, 2);
        putVal<uint16_t>(side, 1, 0x40, flags);
        zeroFab(side, 2, 0x40);
        putVal<uint16_t>(side, 2, 0x0E, 0x20);
        putVal<uint8_t>(side, 2, 0x11, 1);
        putVal<uint8_t>(side, 2, 0x12, 3);
        zeroFab(side, 3, 0x40);
        putFab(side, 3, 0, 4);
        zeroFab(side, 4, 0x100);
        putFab(side, 4, 0, 8);
        zeroFab(side, 8, 0x200);
        putFab(side, 8, 0x80, 7);
        zeroFab(side, 7, 0x40);
    };
    script(c,
           {"emu_TexturingSetEnhancedDetail[sink](a=1,",
            "emu_SetCameraBasedNormals[sink](a=1,",
            "emu_TextureSetDetailTexture[sink](p=F7+0x0,a=3,",
            "emu_glDisable[sink](a=3008,",
            "call Enhancements flags",
            "call Enhancements null",
            "call ForceZOff on", "call DecalZ on",
            "call ForceZOff off", "call DecalZ off"},
           {"asing"}, "b2rw handles dasar", [&](int side) {
               seed(side, 0x80 | 0x20 | 0x40 | 0x10 | 0x200 | 0x400);
               g_pre.retInt[kMobileEffect][0] = 2;
               invokeClaim(0, [&](void* fn) {
                   reinterpret_cast<void (*)(void*)>(fn)(
                       fab(side, 1));
                   out("call Enhancements flags " + snap());
               });
               invokeClaim(0, [&](void* fn) {
                   reinterpret_cast<void (*)(void*)>(fn)(nullptr);
                   out("call Enhancements null " + snap());
               });
               seed(side, 0);
               invokeClaim(1, [&](void* fn) {
                   reinterpret_cast<void (*)(uint16_t)>(fn)(0x10);
                   out("call ForceZOff on " + snap());
               });
               invokeClaim(1, [&](void* fn) {
                   reinterpret_cast<void (*)(uint16_t)>(fn)(0x10);
                   out("call ForceZOff again " + snap());
               });
               invokeClaim(2, [&](void* fn) {
                   reinterpret_cast<void (*)(uint16_t)>(fn)(0x200);
                   out("call DecalZ on " + snap());
               });
               invokeClaim(1, [&](void* fn) {
                   reinterpret_cast<void (*)(uint16_t)>(fn)(0);
                   out("call ForceZOff off " + snap());
               });
               invokeClaim(2, [&](void* fn) {
                   reinterpret_cast<void (*)(uint16_t)>(fn)(0);
                   out("call DecalZ off " + snap());
               });
               dumpState();
           });
    script(c, {"mutasi(mode=1)", "call ForceZOff reentrant"},
           {"asing"}, "b2rw handles mutasi", [&](int side) {
               seed(side, 0x40);
               g_pre.retInt[kMobileEffect][0] = 2;
               setMutate(kMobileEffect, 1, 1, [&](int) {
                   invokeClaim(1, [&](void* fn) {
                       reinterpret_cast<void (*)(uint16_t)>(fn)(
                           0x10);
                       out("call ForceZOff reentrant " + snap());
                   });
               });
               invokeClaim(0, [&](void* fn) {
                   reinterpret_cast<void (*)(void*)>(fn)(
                       fab(side, 1));
                   out("call Enhancements mutasi " + snap());
               });
               dumpState();
           });
}

void runEmuShader(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_ZN9EmuShader23ReevaluateLightingFlagsEb", 0x2531C0},
        {"_ZN9EmuShader19EvaluateRenderFlagsEv", 0x253368},
        {"_ZN9EmuShader16RecompileShadersEv", 0x253D1C},
        {"_ZN9EmuShaderC1Ej", 0x253E50},
        {"_ZN9EmuShaderC2Ej", 0x253E50}};
    static const GDesc gd[] = {
        {"curShaderStateFlags", 0x8944A8, 4,
         "rev_curShaderStateFlags", false, 0, 0},
        {"curEmulatorStateFlags", 0x8944AC, 4,
         "rev_curEmulatorStateFlags", false, 0, 0},
        {"emu_InternalBlendEnabled", 0x891178, 1,
         "rev_emu_InternalBlendEnabled", false, 0, 0},
        {"_ZN9EmuShader12ShaderClosetE", 0x891180, 2048,
         "rev__ZN9EmuShader12ShaderClosetE", false, 0, 0},
        {"renderQueue", 0x89A238, 8, "rev_renderQueue", false, 0, 0}};
    static const SDesc sd[] = {
        {"_Z8GetLightj", (void*)&recPP<kGetLight>, 0x24CE7C},
        {"_Z19SetLightToTypeIndexP8EmuLightj",
         (void*)&recVPU<kSetLightType>, 0x24CEA8},
        {"_Z14GetLightByType12EmuLightTypej",
         (void*)&recPP<kGetLightByType>, 0x24CE90},
        {"_Z22GetMobileEffectSettingv", (void*)&recI0<kMobileEffect>,
         0x70AD80},
        {"_Z16rwIsDepthWriteOnv", (void*)&recI0<kDepthWriteOn>,
         0x2403B4},
        {"_Z21emu_IsAltRenderTargetv", (void*)&recI0<kIsAltTarget>,
         0x24EA90},
        {"_Z16emu_IsAltDrawingv", (void*)&recI0<kIsAltDrawing>,
         0x24EB30},
        {"_ZN8RQShader11BuildSourceEjPPKcS2_",
         (void*)&rec_BuildSource, 0x264C4C},
        {"_Z10HashStringPKc", (void*)&rec_HashString, 0x282E88},
        {"strdup", (void*)&rec_Strdup, 0},
        {"_Z14RQCreateShaderPKcS0_j", (void*)&rec_RQCreateShader,
         0x262A9C},
        {"_Z14RegisterShaderj", (void*)&recVU<kRegisterShader>,
         0x254980},
        {"_Z14OS_MutexObtainPv", (void*)&recVP<kMutexObtain>,
         0x31B5A0},
        {"_Z15OS_MutexReleasePv", (void*)&recVP<kMutexRelease>,
         0x31B5B4},
        {"_ZN11RenderQueue7ProcessEv", (void*)&recIP<kQueueProcess>,
         0x2677D4},
        {"_ZN11RenderQueue5FlushEv", (void*)&recVP<kQueueFlush>,
         0x267878}};
    Sides s; SavedGlobals saved;
    if (!setup(c, s, saved, claims, 5, gd, 5, sd, 16, nullptr, 0,
               "b2rw emushader setup")) return;
    auto seed = [](int side, uint32_t flags) {
        putGlobVal<uint32_t>(side, 0, 0, flags);
        putGlobVal<uint32_t>(side, 1, 0, 0x10000000u);
        putGlobVal<uint8_t>(side, 2, 0, 0);
        zeroGlob(side, 3);
        putGlobFab(side, 4, 0, 5);
        seedQueue(side, 5, 6);
        zeroFab(side, 1, 0x100); // light
        putVal<uint8_t>(side, 1, 0, 1);
        putVal<float>(side, 1, 0x40, 1.0f);
        putVal<float>(side, 1, 0x58, 90.0f);
        zeroFab(side, 2, 0x100); // shader node
        putVal<uint32_t>(side, 2, 0x0C, 0x1234);
        putPtr(side, 2, 0x18, nullptr);
        zeroFab(side, 3, 0x100);
    };
    script(c, {"call Reevaluate", "call Evaluate", "call RecompileShaders",
               "call C1", "call C2", "GetLight[sink]"},
           {"asing"}, "b2rw emushader dasar", [&](int side) {
               seed(side, 2);
               for (int i = 0; i < 16; ++i) {
                   g_pre.retTag[kGetLight][i] = 1;
                   g_pre.retTag[kGetLightByType][i] = 1;
               }
               g_pre.retInt[kMobileEffect][0] = 2;
               invokeClaim(0, [&](void* fn) {
                   reinterpret_cast<void (*)(bool)>(fn)(true);
                   out("call Reevaluate " + snap());
               });
               seed(side, 0xFFFFFFFFu);
               g_pre.retInt[kDepthWriteOn][0] = 1;
               g_pre.retInt[kIsAltTarget][0] = 1;
               g_pre.retInt[kIsAltDrawing][0] = 1;
               invokeClaim(1, [&](void* fn) {
                   reinterpret_cast<void (*)()>(fn)();
                   out("call Evaluate " + snap());
               });
               seed(side, 0);
               putGlobFab(side, 3, 0, 2);
               g_pre.retTag[kStrdup][0] = 10;
               g_pre.retTag[kStrdup][1] = 11;
               g_pre.retTag[kRQCreateShader][0] = 12;
               invokeClaim(2, [&](void* fn) {
                   reinterpret_cast<void (*)()>(fn)();
                   out("call RecompileShaders " + snap());
               });
               seed(side, 0);
               g_pre.retTag[kStrdup][0] = 10;
               g_pre.retTag[kStrdup][1] = 11;
               g_pre.retTag[kRQCreateShader][0] = 12;
               invokeClaim(3, [&](void* fn) {
                   void* r = reinterpret_cast<void* (*)(void*, uint32_t)>(
                       fn)(fab(side, 3), 0x55);
                   out(std::string("call C1 ret=") +
                       (r == fab(side, 3) ? "this" : "lain") + " " + snap());
               });
               seed(side, 0);
               invokeClaim(4, [&](void* fn) {
                   void* r = reinterpret_cast<void* (*)(void*, uint32_t)>(
                       fn)(fab(side, 3), 0x56);
                   out(std::string("call C2 ret=") +
                       (r == fab(side, 3) ? "this" : "lain") + " " + snap());
               });
               dumpState();
           });
    script(c, {"mutasi(mode=1)", "call Evaluate reentrant"},
           {"asing"}, "b2rw emushader mutasi", [&](int side) {
               seed(side, 0xFFFFFFFFu);
               setMutate(kDepthWriteOn, 1, 1, [&](int) {
                   invokeClaim(1, [&](void* fn) {
                       reinterpret_cast<void (*)()>(fn)();
                       out("call Evaluate reentrant " + snap());
                   });
               });
               invokeClaim(1, [&](void* fn) {
                   reinterpret_cast<void (*)()>(fn)();
                   out("call Evaluate mutasi " + snap());
               });
               dumpState();
           });
}

void runES2(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_ZN9ES2Shader22InitializeAfterCompileEv", 0x2617E4},
        {"_ZN9ES2Shader5BuildEPKcS1_", 0x261C60},
        {"_Z17RQ_Command_rqInitRPc", 0x261154}};
    static const GDesc gd[] = {
        {"_ZN9ES2Shader12activeShaderE", 0x896190, 8,
         "rev__ZN9ES2Shader12activeShaderE", false, 0, 0},
        {"pixelShaders", 0x896170, 16, "rev_pixelShaders", false, 0, 0},
        {"vertexShaders", 0x896180, 16, "rev_vertexShaders", false, 0, 0},
        {"RQCaps", 0x896130, 16, "rev_RQCaps", false, 0, 0},
        {"RQMaxBones", 0x896140, 4, "rev_RQMaxBones", false, 0, 0},
        {"rqVendor", 0x896148, 8, "rev_rqVendor", false, 0, 0},
        {"rqRenderer", 0x896150, 8, "rev_rqRenderer", false, 0, 0}};
    static const SDesc sd[] = {
        {"_Z14RQ_CheckThreadv", (void*)&recV0<kCheckThread>, 0x267D58},
        {"glUseProgram", (void*)&recVU<kGlUseProgram>, 0},
        {"glGetUniformLocation", (void*)&rec_GlGetUniformLoc, 0},
        {"glUniform1i", (void*)&recVII<kGlUniform1i>, 0},
        {"glCreateProgram", (void*)&recI0<kGlCreateProgram>, 0},
        {"glCreateShader", (void*)&recIU<kGlCreateShader>, 0},
        {"glShaderSource", (void*)&rec_GlShaderSource, 0},
        {"glCompileShader", (void*)&recVU<kGlCompileShader>, 0},
        {"glGetShaderiv", (void*)&rec_GlGetiv<kGlGetShaderiv>, 0},
        {"glGetShaderInfoLog", (void*)&rec_GlGetShaderInfoLog, 0},
        {"glAttachShader", (void*)&recVUU<kGlAttachShader>, 0},
        {"glBindAttribLocation", (void*)&rec_GlBindAttribLoc, 0},
        {"glLinkProgram", (void*)&recVU<kGlLinkProgram>, 0},
        {"glGetProgramiv", (void*)&rec_GlGetiv<kGlGetProgramiv>, 0},
        {"_Z11OS_DebugOutPKc", (void*)&recVP<kDebugOut>, 0x31B418},
        {"strcpy", (void*)&rec_Strcpy, 0},
        {"strncat", (void*)&rec_Strncat, 0},
        {"_Z10HashStringPKc", (void*)&rec_HashString, 0x282E88},
        {"malloc", (void*)&rec_Malloc, 0},
        {"free", (void*)&rec_Free<kFree>, 0},
        {"memmove", (void*)&rec_Memmove, 0},
        {"glGetError", (void*)&recI0<kGlGetError>, 0},
        {"glFrontFace", (void*)&recVU<kGlFrontFace>, 0},
        {"glGetString", (void*)&rec_GlGetString, 0},
        {"strdup", (void*)&rec_Strdup, 0},
        {"strcmp", (void*)&rec_Strcmp, 0},
        {"strstr", (void*)&rec_Strstr, 0},
        {"glHint", (void*)&recVUU<kGlHint>, 0},
        {"_Z13OS_SystemChipv", (void*)&recI0<kSystemChip>, 0x32154C},
        {"glGetIntegerv", (void*)&rec_GlGetIntegerv, 0},
        {"glPolygonOffset", (void*)&recVFF<kGlPolygonOffset>, 0},
        {"_Z15ES2InitTexturesv", (void*)&recV0<kES2InitTextures>,
         0x265384}};
    static const RDesc rd[] = {
        {"_ZN9ES2Shader12CheckCompileEjjPKc", 0x2616A0, false}};
    Sides s; SavedGlobals saved;
    if (!setup(c, s, saved, claims, 3, gd, 7, sd, 32, rd, 1,
               "b2rw es2 setup")) return;
    auto seed = [](int side) {
        zeroGlob(side, 0); zeroGlob(side, 3);
        for (int g = 1; g <= 2; ++g) {
            putGlobVal<uint32_t>(side, g, 0, 16);
            putGlobVal<uint32_t>(side, g, 4, 0);
            putGlobFab(side, g, 8, g == 1 ? 8 : 9);
        }
        zeroFab(side, 1, 0x400); // ES2Shader obj
        putVal<uint32_t>(side, 1, 0x3EC, 77);
        zeroFab(side, 8, 0x100); zeroFab(side, 9, 0x100);
        std::strcpy((char*)fab(side, 10), "Adreno (TM) 320");
        std::strcpy((char*)fab(side, 11),
                    "GL_OES_depth24 GL_OES_packed_depth_stencil "
                    "GL_OES_texture_npot GL_EXT_texture_compression_dxt1 "
                    "GL_AMD_compressed_ATC_texture "
                    "GL_IMG_texture_compression_pvrtc "
                    "GL_OES_rgb8_rgba8 GL_EXT_texture_filter_anisotropic "
                    "GL_OES_alpha_test");
        std::strcpy((char*)fab(side, 12), "vendor");
    };
    script(c, {"call InitAfterCompile", "call Build", "call rqInit",
               "glGetUniformLocation[sink]"},
           {"asing"}, "b2rw es2 dasar", [&](int side) {
               seed(side);
               for (int i = 0; i < 16; ++i)
                   g_pre.retInt[kGlGetUniformLoc][i] = i;
               invokeClaim(0, [&](void* fn) {
                   reinterpret_cast<void (*)(void*)>(fn)(fab(side, 1));
                   out("call InitAfterCompile " + snap());
               });
               seed(side);
               g_pre.retInt[kGlCreateProgram][0] = 77;
               g_pre.retInt[kGlCreateShader][0] = 21;
               g_pre.retInt[kGlCreateShader][1] = 22;
               g_pre.retInt[kGlGetShaderiv][0] = 1;
               g_pre.retInt[kGlGetShaderiv][1] = 1;
               g_pre.retInt[kGlGetProgramiv][0] = 1;
               g_pre.retInt[kHashString][0] = 111;
               g_pre.retInt[kHashString][1] = 222;
               invokeClaim(1, [&](void* fn) {
                   bool r = reinterpret_cast<bool (*)(void*, const char*,
                                                      const char*)>(
                       fn)(fab(side, 1), (const char*)fab(side, 21),
                           (const char*)fab(side, 22));
                   out("call Build ret=" + num(r ? 1 : 0) + " " + snap());
               });
               seed(side);
               g_pre.retTag[kGlGetString][0] = 12;
               g_pre.retTag[kGlGetString][1] = 10;
               g_pre.retTag[kGlGetString][2] = 11;
               g_pre.retTag[kStrdup][0] = 13;
               g_pre.retTag[kStrdup][1] = 14;
               g_pre.retInt[kSystemChip][0] = 5;
               g_pre.retInt[kGlGetIntegerv][0] = 128;
               void* p = fab(side, 3);
               invokeClaim(2, [&](void* fn) {
                   reinterpret_cast<void (*)(void**)>(fn)(&p);
                   out("call rqInit " + snap());
               });
               dumpState();
           });
    script(c, {"mutasi(mode=1)", "call InitAfterCompile reentrant"},
           {"asing"}, "b2rw es2 mutasi", [&](int side) {
               seed(side);
               setMutate(kCheckThread, 1, 1, [&](int) {
                   invokeClaim(0, [&](void* fn) {
                       reinterpret_cast<void (*)(void*)>(fn)(fab(side, 1));
                       out("call InitAfterCompile reentrant " + snap());
                   });
               });
               invokeClaim(0, [&](void* fn) {
                   reinterpret_cast<void (*)(void*)>(fn)(fab(side, 1));
                   out("call InitAfterCompile mutasi " + snap());
               });
               dumpState();
           });
}

void runWrapped(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_Z30wrapped_glCompressedTexImage2DRP9RQTextureijiiiPKvb",
         0x2451D4},
        {"_Z30wrapped_glCompressedTexImage2DjijiiiPKv", 0x245440}};
    static const GDesc gd[] = {
        {"NativeFormat", 0x852120, 4, "rev_NativeFormat", false, 0, 0},
        {"RQCaps", 0x896130, 16, "rev_RQCaps", false, 0, 0}};
    static const SDesc sd[] = {
        {"_ZN9RQTexture6CreateE15RQTextureFormatjjb",
         (void*)&rec_RQTextureCreate, 0x265438},
        {"glCompressedTexImage2D", (void*)&rec_GlCompressedTex, 0},
        {"glTexImage2D", (void*)&rec_GlTexImage, 0},
        {"free", (void*)&rec_Free<kFree>, 0}};
    Sides s; SavedGlobals saved;
    if (!setup(c, s, saved, claims, 2, gd, 2, sd, 4, nullptr, 0,
               "b2rw wrapped setup")) return;
    auto seed = [](int side, int nativeFmt) {
        putGlobVal<int>(side, 0, 0, nativeFmt);
        zeroGlob(side, 1);
        zeroFab(side, 1, 0x100); // data DXT block
        for (int i = 0; i < 64; ++i)
            fab(side, 1)[i] = (unsigned char)(i * 7 + 3);
        zeroFab(side, 2, 0x100); // RQTexture target
    };
    script(c, {"call WrappedRQ", "call WrappedGL"},
           {"asing"}, "b2rw wrapped dasar", [&](int side) {
               for (int fmt = 0; fmt < 4; ++fmt) {
                   seed(side, fmt);
                   g_pre.retTag[kRQTextureCreate][0] = 2;
                   void* target = nullptr;
                   invokeClaim(0, [&](void* fn) {
                       reinterpret_cast<void (*)(void**, uint32_t, int,
                                                 int, int, int,
                                                 const void*, bool)>(
                           fn)(&target, 0x83F1, 0, 8, 8, 0, fab(side, 1),
                               false);
                       out("call WrappedRQ fmt=" + num(fmt) + " " + snap());
                   });
                   seed(side, fmt);
                   invokeClaim(1, [&](void* fn) {
                       reinterpret_cast<void (*)(uint32_t, int, uint32_t,
                                                  int, int, int,
                                                  const void*)>(
                           fn)(0xDE1, 0, 0x83F1, 8, 8, 0, fab(side, 1));
                       out("call WrappedGL fmt=" + num(fmt) + " " + snap());
                   });
               }
               dumpState();
           });
    script(c, {"mutasi(mode=1)", "call WrappedGL reentrant"},
           {"asing"}, "b2rw wrapped mutasi", [&](int side) {
               seed(side, 0);
               setMutate(kGlCompressedTex, 1, 1, [&](int) {
                   invokeClaim(1, [&](void* fn) {
                       reinterpret_cast<void (*)(uint32_t, int, uint32_t,
                                                  int, int, int,
                                                  const void*)>(
                           fn)(0xDE1, 0, 0x83F1, 4, 4, 0, fab(side, 1));
                       out("call WrappedGL reentrant " + snap());
                   });
               });
               invokeClaim(1, [&](void* fn) {
                   reinterpret_cast<void (*)(uint32_t, int, uint32_t, int,
                                              int, int, const void*)>(
                       fn)(0xDE1, 0, 0x83F1, 8, 8, 0, fab(side, 1));
                   out("call WrappedGL mutasi " + snap());
               });
               dumpState();
           });
}

void runP2(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_ZL17_PropDownElimPathP10RxPipelineP14RxPipelineNodeP19"
         "RxClusterDefinition", 0x27B354},
        {"_Z25RxRenderStateVectorCreatei", 0x27C07C}};
    static const GDesc gd[] = {
        {"RwEngineInstance", 0x89A358, 8, "rev_RwEngineInstance",
         false, 0, 0},
        {"_rxPipelineGlobalsOffset", 0x89A778, 4,
         "rev__rxPipelineGlobalsOffset", false, 0, 0}};
    static const SDesc sd[] = {
        {"_Z10RwErrorSetP7RwError", (void*)&recIP<kRwErrorSet>,
         0x27D274},
        {"_Z8_rwerroriz", (void*)&rec_RwError, 0x27D308},
        {"_Z16RwRenderStateGet13RwRenderStatePv",
         (void*)&rec_RenderStateGet, 0x27D6B8}};
    static const RDesc rd[] = {
        {"_Z34RxRenderStateVectorLoadDriverStateP19"
         "RxRenderStateVector", 0x27C16C, false}};
    Sides s; SavedGlobals saved;
    if (!setup(c, s, saved, claims, 2, gd, 2, sd, 3, rd, 1,
               "b2rw p2 setup")) return;
    // Engine fabrikasi F1 (0x800): memoryFuncs 0x248
    // rwmalloc/rwfree = perekam engine; engineStatus 0x280.
    // Pipe globals di F1+0x400, default vector +8.
    auto seedEngine = [](int side, int status) {
        zeroFab(side, 1);
        putPtr(side, 1, 0x248, (void*)&rec_EngineMalloc);
        putPtr(side, 1, 0x250, (void*)&recVP<kEngineFree>);
        putVal<int>(side, 1, 0x280, status);
        for (int i = 0; i < 0x30; ++i)
            fab(side, 1)[0x408 + i] = (unsigned char)(i + 1);
        putGlobFab(side, 0, 0, 1);
        putGlobVal<int>(side, 1, 0, 0x400);
    };
    auto seedPipe = [](int side) {
        // pipeline F2 nodes F3 (2 node 0x50), nodeDef F4,
        // clustersOfInterest F5, outputs spec F6,
        // outputClusters F7, topSort F8, req F9, entries F10,
        // clusterDef F11, outputs idx F12.
        zeroFab(side, 2, 0x100);
        putVal<uint32_t>(side, 2, 4, 2);
        putFab(side, 2, 8, 3);
        zeroFab(side, 3, 0x200);
        for (int n = 0; n < 2; ++n) {
            size_t base = (size_t)n * 0x50;
            putFab(side, 3, base + 0, 4);
            putVal<uint32_t>(side, 3, base + 8, 1);
            putFab(side, 3, base + 0x10, 12);
            putFab(side, 3, base + 0x38, 8, (size_t)n * 0x10);
        }
        zeroFab(side, 4, 0x100);
        putVal<uint32_t>(side, 4, 0x40, 1);
        putFab(side, 4, 0x48, 5);
        putVal<uint32_t>(side, 4, 0x58, 1);
        putFab(side, 4, 0x60, 6);
        zeroFab(side, 5, 0x40);
        putFab(side, 5, 0, 11);
        zeroFab(side, 6, 0x40);
        putFab(side, 6, 8, 7);
        putVal<uint32_t>(side, 6, 0x10, 0);
        zeroFab(side, 7, 0x40);
        putVal<uint32_t>(side, 7, 0, 0);
        zeroFab(side, 8, 0x40);
        putFab(side, 8, 8, 9);
        putFab(side, 8, 0x18, 9);
        zeroFab(side, 9, 0x40);
        putVal<uint32_t>(side, 9, 0, 1);
        putFab(side, 9, 0x10, 10);
        zeroFab(side, 10, 0x100);
        putFab(side, 10, 0, 11);
        putVal<uint32_t>(side, 10, 0x0C, 1);
        zeroFab(side, 11, 0x40);
        zeroFab(side, 12, 0x40);
        putVal<uint32_t>(side, 12, 0, 1);
    };
    script(c, {"call PropDown", "call VectorCreate current",
               "call VectorCreate default", "call VectorCreate stopped"},
           {"asing"}, "b2rw p2 dasar", [&](int side) {
               seedPipe(side);
               invokeClaim(0, [&](void* fn) {
                   reinterpret_cast<void (*)(void*, void*, void*)>(fn)(
                       fab(side, 2), fab(side, 3), fab(side, 11));
                   out("call PropDown " + snap());
               });
               seedEngine(side, 3);
               g_pre.retTag[kEngineMalloc][0] = 13;
               invokeClaim(1, [&](void* fn) {
                   void* r = reinterpret_cast<void* (*)(int)>(fn)(1);
                   out(std::string("call VectorCreate current ret=") +
                       (r == fab(side, 13) ? "F13" : "lain") + " " + snap());
               });
               seedEngine(side, 3);
               g_pre.retTag[kEngineMalloc][0] = 13;
               invokeClaim(1, [&](void* fn) {
                   void* r = reinterpret_cast<void* (*)(int)>(fn)(0);
                   out(std::string("call VectorCreate default ret=") +
                       (r == fab(side, 13) ? "F13" : "lain") + " " + snap());
               });
               seedEngine(side, 0);
               invokeClaim(1, [&](void* fn) {
                   void* r = reinterpret_cast<void* (*)(int)>(fn)(1);
                   out(std::string("call VectorCreate stopped ret=") +
                       (r ? "nonnull" : "NULL") + " " + snap());
               });
               dumpState();
           });
    script(c, {"mutasi(mode=1)", "call VectorCreate reentrant"},
           {"asing"}, "b2rw p2 mutasi", [&](int side) {
               seedEngine(side, 3);
               g_pre.retTag[kEngineMalloc][0] = 13;
               g_pre.retTag[kEngineMalloc][1] = 14;
               setMutate(kEngineMalloc, 1, 1, [&](int) {
                   invokeClaim(1, [&](void* fn) {
                       void* r = reinterpret_cast<void* (*)(int)>(fn)(0);
                       out(std::string("call VectorCreate reentrant ret=") +
                           (r ? "nonnull" : "NULL") + " " + snap());
                   });
               });
               invokeClaim(1, [&](void* fn) {
                   void* r = reinterpret_cast<void* (*)(int)>(fn)(1);
                   out(std::string("call VectorCreate mutasi ret=") +
                       (r ? "nonnull" : "NULL") + " " + snap());
               });
               dumpState();
           });
}

void runNode(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_Z42_rxOpenGLAllInOneAtomicInstanceVertexArrayP24"
         "RxOpenGLMeshInstanceDataPK8RpAtomicPK10RpGeometry"
         "14RpGeometryFlagiiPhP6RwRGBASA_", 0x2CB820},
        {"_ZL29openglDefaultAtomicInstanceCBPvP24"
         "RxOpenGLMeshInstanceDataii", 0x2CBD80}};
    static const GDesc gd[] = {
        {"RwHackNoCompressedTexCoords", 0x85C058, 1,
         "rev_RwHackNoCompressedTexCoords", false, 0, 0}};
    static const SDesc sd[] = {
        {"_Z16emu_ArraysDeletey", (void*)&recVL<kArraysDelete>,
         0x2505D8},
        {"_Z15emu_ArraysStorehh", (void*)&rec_ArraysStore, 0x250324},
        {"_Z15emu_ArraysResetv", (void*)&recV0<kArraysReset>,
         0x25022C},
        {"_Z16emu_ArraysVertexPvjjj", (void*)&rec_ArraysVertex,
         0x250288},
        {"_Z17emu_ArraysIndicesPvjj", (void*)&rec_ArraysIndices,
         0x250240},
        {"_Z22emu_ArraysVertexAttribjijhi",
         (void*)&rec_ArraysVertexAttrib, 0x2502BC},
        {"malloc", (void*)&rec_Malloc, 0}};
    Sides s; SavedGlobals saved;
    if (!setup(c, s, saved, claims, 2, gd, 1, sd, 7, nullptr, 0,
               "b2rw node setup")) return;
    auto seed = [](int side, uint32_t flags) {
        putGlobVal<uint8_t>(side, 0, 0, 0);
        zeroFab(side, 1, 0x200); // instanceData
        // vertexStride 0x08, numVertices 0x0C,
        // numIndices 0x3C, indexData 0x40.
        putVal<uint32_t>(side, 1, 0x08, 48);
        putVal<uint32_t>(side, 1, 0x0C, 2);
        putFab(side, 1, 0x40, 10);
        putVal<uint32_t>(side, 1, 0x3C, 3);
        zeroFab(side, 2, 0x200); // atomic
        putFab(side, 2, 0x30, 3); // atomic->geometry
        zeroFab(side, 3, 0x200); // geometry
        putVal<uint32_t>(side, 3, 0x10, flags);
        putVal<uint16_t>(side, 3, 0x14, 0);
        putVal<uint32_t>(side, 3, 0x24, 1);
        // RpGeometry: preLitLum 0x40, texCoords[8] 0x48,
        // vertexBuffer 0x88 (nol), morphTarget 0xA0.
        putFab(side, 3, 0x40, 11);
        putFab(side, 3, 0x48, 7);
        putFab(side, 3, 0x50, 8);
        putFab(side, 3, 0xA0, 4);
        zeroFab(side, 4, 0x100); // morphTarget
        putFab(side, 4, 0x18, 5);
        putFab(side, 4, 0x20, 6);
        for (int f = 5; f <= 8; ++f) {
            zeroFab(side, f, 0x100);
            for (int i = 0; i < 8; ++i) {
                putVal<float>(side, f, (size_t)i * 4, 0.25f * (i + 1));
                fab(side, f)[0x40 + i] = (unsigned char)(i * 30);
            }
        }
        zeroFab(side, 9, 0x100); // out vertex mem
        zeroFab(side, 10, 0x40);
        zeroFab(side, 11, 0x40);
        zeroFab(side, 12, 0x40); // second colour
    };
    script(c, {"call VertexArray", "call InstanceCB"},
           {"asing"}, "b2rw node dasar", [&](int side) {
               seed(side, 8 | 16);
               invokeClaim(0, [&](void* fn) {
                   // 9 argumen: vertexColor + secondVertexColor
                   // (P6RwRGBASA_); arg ke-9 lama register sampah
                   // -> FAULT addr=NULL batch66.
                   reinterpret_cast<void (*)(void*, void*, void*,
                                             uint32_t, int, int,
                                             unsigned char*, void*,
                                             void*)>(fn)(
                       fab(side, 1), fab(side, 2), fab(side, 3),
                       8 | 16, 2, 0, fab(side, 9), nullptr,
                       fab(side, 12));
                   out("call VertexArray " + snap());
               });
               seed(side, 8 | 16);
               g_pre.retTag[kMalloc][0] = 9;
               g_pre.retInt[kArraysStore][0] = 0x1234;
               invokeClaim(1, [&](void* fn) {
                   int r = reinterpret_cast<int (*)(void*, void*, int,
                                                    int)>(
                       fn)(fab(side, 2), fab(side, 1), 0, 0);
                   out("call InstanceCB ret=" + num(r) + " " + snap());
               });
               seed(side, 0x1000000u);
               invokeClaim(1, [&](void* fn) {
                   int r = reinterpret_cast<int (*)(void*, void*, int,
                                                    int)>(
                       fn)(fab(side, 2), fab(side, 1), 1, 0);
                   out("call InstanceCB native ret=" + num(r) + " " +
                       snap());
               });
               dumpState();
           });
    script(c, {"mutasi(mode=1)", "call InstanceCB reentrant"},
           {"asing"}, "b2rw node mutasi", [&](int side) {
               seed(side, 8);
               g_pre.retTag[kMalloc][0] = 9;
               setMutate(kMalloc, 1, 1, [&](int) {
                   invokeClaim(1, [&](void* fn) {
                       int r = reinterpret_cast<int (*)(void*, void*,
                                                        int, int)>(
                           fn)(fab(side, 2), fab(side, 1), 0, 0);
                       out("call InstanceCB reentrant ret=" + num(r) +
                           " " + snap());
                   });
               });
               invokeClaim(1, [&](void* fn) {
                   int r = reinterpret_cast<int (*)(void*, void*, int,
                                                    int)>(
                       fn)(fab(side, 2), fab(side, 1), 0, 0);
                   out("call InstanceCB mutasi ret=" + num(r) + " " +
                       snap());
               });
               dumpState();
           });
}

void runPlant(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_ZN17CPlantColEntEntry12ReleaseEntryEv", 0x38F5E0},
        {"_ZN17CPlantColEntEntry8AddEntryEP7CEntity", 0x38FFD8},
        {"_ZN9CPlantMgr8ShutdownEv", 0x38F370}};
    static const GDesc gd[] = {
        {"_ZN9CPlantMgr22m_UnusedColEntListHeadE", 0x8F19B8, 8,
         "rev__ZN9CPlantMgr22m_UnusedColEntListHeadE", false, 0, 0},
        {"_ZN9CPlantMgr21m_CloseColEntListHeadE", 0x8F19C0, 8,
         "rev__ZN9CPlantMgr21m_CloseColEntListHeadE", false, 0, 0},
        {"_ZN9CPlantMgr22m_UnusedLocTriListHeadE", 0x8EB990, 8,
         "rev__ZN9CPlantMgr22m_UnusedLocTriListHeadE", false, 0, 0},
        {"_ZN9CPlantMgr21m_CloseLocTriListHeadE", 0x8EB998, 32,
         "rev__ZN9CPlantMgr21m_CloseLocTriListHeadE", false, 0, 0},
        {"_ZN9CPlantMgr19PC_PlantTextureTab0E", 0x8F2008, 32,
         "rev__ZN9CPlantMgr19PC_PlantTextureTab0E", false, 0, 0},
        {"_ZN9CPlantMgr18PC_PlantModelsTab0E", 0x8F20A8, 32,
         "rev__ZN9CPlantMgr18PC_PlantModelsTab0E", false, 0, 0}};
    static const SDesc sd[] = {
        {"_ZN10CMemoryMgr6MallocEm", (void*)&rec_MemMgrMalloc,
         0x6F7A68},
        {"_ZN10CMemoryMgr4FreeEPv", (void*)&recVP<kMemMgrFree>,
         0x6F7A64},
        {"_ZN7CEntity19CleanUpOldReferenceEPPS_",
         (void*)&recVP<kCleanUpRef>, 0x4F3E0C},
        {"_ZN7CEntity17RegisterReferenceEPPS_",
         (void*)&recVP<kRegisterRef>, 0x4F3B58},
        {"_ZN7CEntity11GetColModelEv", (void*)&recPP<kGetColModel>,
         0x4CDCDC},
        {"_ZN17CPlantSurfPropMgr17GetSurfPropertiesEt",
         (void*)&recPP<kSurfProps>, 0x6C0880},
        {"_ZN15ProcObjectMan_c22ProcessTriangleRemovedEP12"
         "CPlantLocTri", (void*)&recVP<kProcTriRemoved>, 0x540808},
        {"_Z15RpAtomicDestroyP8RpAtomic",
         (void*)&recIP<kAtomicDestroy>, 0x2BA534},
        {"_Z14RwFrameDestroyP7RwFrame", (void*)&recIP<kFrameDestroy>,
         0x26FD08},
        {"_Z16RpAtomicSetFrameP8RpAtomicP7RwFrame",
         (void*)&recVPP<kAtomicSetFrame>, 0x2BA5C8},
        {"_Z16RwTextureDestroyP9RwTexture",
         (void*)&recIP<kTextureDestroy>, 0x273E2C},
        {"_ZN9CTxdStore11FindTxdSlotEPKc",
         (void*)&recIP<kFindTxdSlot>, 0x6F8EA0},
        {"_ZN9CTxdStore13RemoveTxdSlotEi",
         (void*)&recVI<kRemoveTxdSlot>, 0x6F8E14}};
    static const RDesc rd[] = {
        {"_ZN12CPlantLocTri7ReleaseEv", 0x390888, false}};
    Sides s; SavedGlobals saved;
    if (!setup(c, s, saved, claims, 3, gd, 6, sd, 13, rd, 1,
               "b2rw plant setup")) return;
    auto seed = [](int side) {
        for (int g = 0; g < 6; ++g) zeroGlob(side, g);
        zeroFab(side, 1, 0x100); // entry
        putFab(side, 1, 0, 2);
        putFab(side, 1, 8, 3);
        putVal<uint16_t>(side, 1, 0x10, 1);
        zeroFab(side, 2, 0x100); // entity
        zeroFab(side, 3, 0x200); // tri array (1 tri)
        putVal<uint16_t>(side, 3, 0x46, 1);
        fab(side, 3)[0x48] = 7;
        // m_LocTriArray[0] harus tri itu sendiri; zeroFab
        // menulis g_vt di F3[0], jadi Release menerima
        // tri=g_vt (snapx f6 batch66). m_pNextTri/PrevTri
        // 0x50/0x58 tetap nol.
        putFab(side, 3, 0, 3);
        zeroFab(side, 4, 0x100); // colModel
        putFab(side, 4, 0x10, 5);
        zeroFab(side, 5, 0x100); // colData
        putVal<int16_t>(side, 5, 4, 2);
        zeroFab(side, 6, 0x40); // surf props
        putVal<uint16_t>(side, 6, 0, 1);
        putGlobFab(side, 1, 0, 1);
    };
    script(c, {"call ReleaseEntry", "call AddEntry", "call Shutdown"},
           {"asing"}, "b2rw plant dasar", [&](int side) {
               seed(side);
               g_pre.retTag[kSurfProps][0] = 6;
               invokeClaim(0, [&](void* fn) {
                   reinterpret_cast<void (*)(void*)>(fn)(fab(side, 1));
                   out("call ReleaseEntry " + snap());
               });
               seed(side);
               g_pre.retTag[kGetColModel][0] = 4;
               g_pre.retTag[kMemMgrMalloc][0] = 3;
               invokeClaim(1, [&](void* fn) {
                   void* r = reinterpret_cast<void* (*)(void*, void*)>(
                       fn)(fab(side, 1), fab(side, 2));
                   out(std::string("call AddEntry ret=") +
                       (r ? "nonnull" : "NULL") + " " + snap());
               });
               seed(side);
               g_pre.retTag[kSurfProps][0] = 6;
               g_pre.retInt[kFindTxdSlot][0] = 3;
               invokeClaim(2, [&](void* fn) {
                   reinterpret_cast<void (*)()>(fn)();
                   out("call Shutdown " + snap());
               });
               dumpState();
           });
    script(c, {"mutasi(mode=1)", "call AddEntry reentrant"},
           {"asing"}, "b2rw plant mutasi", [&](int side) {
               seed(side);
               g_pre.retTag[kGetColModel][0] = 4;
               g_pre.retTag[kMemMgrMalloc][0] = 3;
               setMutate(kRegisterRef, 1, 1, [&](int) {
                   invokeClaim(1, [&](void* fn) {
                       void* r =
                           reinterpret_cast<void* (*)(void*, void*)>(
                               fn)(fab(side, 1), fab(side, 2));
                       out(std::string("call AddEntry reentrant ret=") +
                           (r ? "nonnull" : "NULL") + " " + snap());
                   });
               });
               invokeClaim(1, [&](void* fn) {
                   void* r = reinterpret_cast<void* (*)(void*, void*)>(
                       fn)(fab(side, 1), fab(side, 2));
                   out(std::string("call AddEntry mutasi ret=") +
                       (r ? "nonnull" : "NULL") + " " + snap());
               });
               dumpState();
           });
}

void runTexDb(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_ZNK23TextureListingContainer12CreateRasterERK20"
         "TextureDatabaseEntry", 0x2851DC},
        {"_ZN20TextureDatabaseEntry12LoadInstanceERK23"
         "TextureListingContainer", 0x2853F0},
        {"_ZN22TextureDatabaseRuntime12GetRWTextureEi", 0x285710},
        {"_ZN22TextureDatabaseRuntime15LoadFullTextureEj", 0x28582C},
        {"_ZN22TextureDatabaseRuntime15UpdateStreamingEfb", 0x285DBC},
        {"_ZN22TextureDatabaseRuntime22UpdateTextureStreamingEjj",
         0x286148},
        {"_ZN22TextureDatabaseRuntime10GetTextureEPKc", 0x286718},
        {"_ZN22TextureDatabaseRuntimeD1Ev", 0x28753C},
        {"_ZN22TextureDatabaseRuntimeD2Ev", 0x28753C},
        {"_ZN22TextureDatabaseRuntimeD0Ev", 0x2876F8},
        {"_ZN22TextureDatabaseRuntime11ListOverrunEv", 0x287B8C}};
    static const GDesc gd[] = {
        {"_ZN22TextureDatabaseRuntime10registeredE", 0x89AA08, 16,
         "rev__ZN22TextureDatabaseRuntime10registeredE", false, 0, 0},
        {"_ZN22TextureDatabaseRuntime6loadedE", 0x89AA18, 16,
         "rev__ZN22TextureDatabaseRuntime6loadedE", false, 0, 0},
        {"_ZN22TextureDatabaseRuntime12storedTexelsE", 0x89AA28, 4,
         "rev__ZN22TextureDatabaseRuntime12storedTexelsE", false, 0, 0},
        {"_ZN22TextureDatabaseRuntime13curParentNameE", 0x89AA2C, 64,
         "rev__ZN22TextureDatabaseRuntime13curParentNameE", false, 0, 0},
        {"_ZN22TextureDatabaseRuntime14detailTexturesE", 0x89AA70, 16,
         "rev__ZN22TextureDatabaseRuntime14detailTexturesE", false, 0, 0},
        {"RasterExtOffset", 0x890108, 4, "rev_RasterExtOffset",
         false, 0, 0},
        {"RQCaps", 0x896130, 16, "rev_RQCaps", false, 0, 0},
        {"_ZZN22TextureDatabaseRuntime15UpdateStreamingEfbE"
         "12texelOverrun", 0x89AA84, 4,
         "rev__ZZN22TextureDatabaseRuntime15UpdateStreamingEfbE"
         "12texelOverrun", true, 0, 0}};
    static const SDesc sd[] = {
        {"_Z14RwRasterCreateiiii", (void*)&rec_RasterCreate, 0x272E34},
        {"_ZN9RQTexture6CreateE15RQTextureFormatjjb",
         (void*)&rec_RQTextureCreate, 0x265438},
        {"_ZNK14TextureListing11GetRQFormatEv",
         (void*)&recIP<kListingRQFormat>, 0x2836A4},
        {"_ZNK14TextureListing11GetMipCountEv",
         (void*)&recIP<kListingMipCount>, 0x283454},
        {"_ZNK14TextureListing10GetMipSizeEj",
         (void*)&rec_ListingMipSize, 0x2834A8},
        {"_ZN9RQTexture14ConvertToRaw32EPhS0_jj15RQTextureFormat",
         (void*)&rec_ConvertRaw32, 0x26996C},
        {"_Z15RwTextureCreateP8RwRaster", (void*)&rec_TextureCreate,
         0x273F74},
        {"_Z16RwTextureSetNameP9RwTexturePKc",
         (void*)&rec_TextureSetName, 0x274000},
        {"_Z18RwTextureSetRasterP9RwTextureP8RwRaster",
         (void*)&rec_TextureSetRaster, 0x273C28},
        {"_Z15RwRasterDestroyP8RwRaster", (void*)&recIP<kRasterDestroy>,
         0x272B24},
        {"_Z18OS_FileSetPositionPvi", (void*)&recVPI<kFileSetPos>,
         0x31BF34},
        {"_Z11OS_FileReadPvS_i", (void*)&rec_FileRead, 0x31C190},
        {"_Z12OS_FileClosePv", (void*)&recVP<kFileClose>, 0x31C04C},
        {"_Z13RLEDecompressPhjPKhjj", (void*)&rec_RLEDecompress,
         0x283030},
        {"_ZN15TextureDatabase14GetPNGFilenameEPcPKc",
         (void*)&rec_GetPNGFilename, 0x284B90},
        {"_Z9OS_TimeMSv", (void*)&recI0<kTimeMS>, 0x321F68},
        {"_Z12CheckForPumpv", (void*)&recV0<kCheckPump>, 0x285140},
        {"_Z10HashStringPKc", (void*)&rec_HashString, 0x282E88},
        {"malloc", (void*)&rec_Malloc, 0},
        {"free", (void*)&rec_Free<kFree>, 0},
        {"memmove", (void*)&rec_Memmove, 0},
        {"memset", (void*)&rec_Memset, 0},
        {"snprintf", (void*)&rec_Snprintf, 0},
        {"_Z17TextureAnnihilateP9RwTexture",
         (void*)&recVP<kTextureAnnihilate>, 0x273A1C},
        {"_Z14RtPNGImageReadPKc", (void*)&recPP<kRtPNGRead>, 0x2AD8C8},
        {"_Z13RwImageCreateiii", (void*)&rec_ImageCreate, 0x2709D8},
        {"_Z14RwImageDestroyP7RwImage", (void*)&recIP<kImageDestroy>,
         0x270A50},
        {"_Z23RwImageFindRasterFormatP7RwImageiPiS1_S1_S1_",
         (void*)&rec_ImageFindFormat, 0x2725E0},
        {"_Z20RwRasterSetFromImageP8RwRasterP7RwImage",
         (void*)&recVPP<kRasterSetFromImage>, 0x2725A4}};
    static const RDesc rd[] = {
        {"_ZN22TextureDatabaseRuntime17StreamFullTextureEj",
         0x285B50, false},
        {"_ZN22TextureDatabaseRuntime14DeleteTexturesEj",
         0x286054, false},
        {"_ZN22TextureDatabaseRuntime24MarkTexturesAsUnrenderedEv",
         0x286238, false},
        {"_ZN20TextureDatabaseEntry7LoadPNGEPKc", 0x285514, false},
        {"_ZN22TextureDatabaseRuntime8GetEntryEPKcRb", 0x285630,
         false}};
    Sides s; SavedGlobals saved;
    if (!setup(c, s, saved, claims, 11, gd, 8, sd, 29, rd, 5,
               "b2rw texdb setup")) return;
    auto arr = [](int side, int fabIdx, size_t off, uint32_t alloc,
                  uint32_t entries, int dataFab) {
        putVal<uint32_t>(side, fabIdx, off, alloc);
        putVal<uint32_t>(side, fabIdx, off + 4, entries);
        putFab(side, fabIdx, off + 8, dataFab);
    };
    auto seed = [&](int side, uint16_t status, uint16_t streamMode) {
        // runtime F1, entry F2, container F3
        zeroFab(side, 1, 0x200);
        std::strcpy((char*)fab(side, 10), "db");
        putFab(side, 1, 8, 10);
        arr(side, 1, 0x10, 16, 0, 11);
        arr(side, 1, 0x20, 16, 1, 2);
        for (int i = 0; i < 6; ++i)
            arr(side, 1, 0x30 + (size_t)i * 0x10, 16, 1, 3);
        arr(side, 1, 0x90, 16, 0, 11);
        putVal<int>(side, 1, 0xA0, 1); // DF_DXT
        arr(side, 1, 0xA8, 16, 0, 12);
        arr(side, 1, 0xB8, 16, 0, 12);
        arr(side, 1, 0xC8, 16, 0, 12);
        arr(side, 1, 0xD8, 16, 0, 12);
        putFab(side, 1, 0xE8, 13);
        arr(side, 1, 0xF0, 16, 1, 14);
        arr(side, 1, 0x100, 16, 0, 14);
        zeroFab(side, 14, 0x40);
        zeroFab(side, 2, 0x40);
        std::strcpy((char*)fab(side, 15), "tex");
        putFab(side, 2, 0, 15);
        putVal<uint32_t>(side, 2, 8, 12345);
        putVal<uint16_t>(side, 2, 0x0C,
                          (uint16_t)(1 | (streamMode << 8) |
                                     (status << 12)));
        putVal<uint16_t>(side, 2, 0x13, 8);
        putVal<uint16_t>(side, 2, 0x15, 8);
        zeroFab(side, 3, 0x40);
        putVal<uint16_t>(side, 3, 2, 1);
        putVal<uint16_t>(side, 3, 4, 8);
        putVal<uint16_t>(side, 3, 6, 8);
        putFab(side, 3, 8, 17);
        putVal<uint32_t>(side, 3, 0x10, 64);
        zeroFab(side, 16, 0x100); // texture
        putFab(side, 16, 0, 18);
        zeroFab(side, 18, 0x200); // raster, ext +0x80
        putFab(side, 18, 0x80, 19);
        putVal<uint32_t>(side, 18, 0x88, 64);
        putVal<uint32_t>(side, 18, 0x8C, 1);
        zeroFab(side, 19, 0x40);
        zeroFab(side, 20, 0x40);
        putFab(side, 20, 0, 1);
        for (int g = 0; g < 2; ++g) {
            putGlobVal<uint32_t>(side, g, 0, 16);
            putGlobVal<uint32_t>(side, g, 4, 1);
            putGlobFab(side, g, 8, 20);
        }
        putGlobVal<uint32_t>(side, 2, 0, 0);
        zeroGlob(side, 3);
        putGlobVal<uint32_t>(side, 4, 0, 16);
        putGlobVal<uint32_t>(side, 4, 4, 0);
        putGlobFab(side, 4, 8, 11);
        putGlobVal<int>(side, 5, 0, 0x80);
        zeroGlob(side, 6);
        glob(side, 6)[13] = 1;
        glob(side, 6)[14] = 1;
        putGlobVal<int>(side, 7, 0, 0);
    };
    auto presets = []() {
        g_pre.retTag[kRasterCreate][0] = 18;
        g_pre.retTag[kRQTextureCreate][0] = 19;
        g_pre.retInt[kListingRQFormat][0] = 1;
        g_pre.retInt[kListingMipCount][0] = 1;
        g_pre.retInt[kListingMipSize][0] = 64;
        g_pre.retInt[kListingMipSize][1] = 32;
        g_pre.retTag[kTextureCreate][0] = 16;
        g_pre.retInt[kHashString][0] = 12345;
        g_pre.retInt[kHashString][1] = 12345;
        g_pre.retInt[kTimeMS][0] = 1000;
        g_pre.retTag[kMalloc][0] = 17;
        g_pre.retTag[kMalloc][1] = 17;
    };
    script(c, {"call CreateRaster", "call LoadInstance",
               "call GetRWTexture", "call LoadFullTexture",
               "call UpdateStreaming", "call UpdateTextureStreaming",
               "call GetTexture", "call ListOverrun", "call D1",
               "call D2", "call D0"},
           {"asing"}, "b2rw texdb dasar", [&](int side) {
               seed(side, 0, 0); presets();
               invokeClaim(0, [&](void* fn) {
                   void* r = reinterpret_cast<void* (*)(void*, void*)>(
                       fn)(fab(side, 3), fab(side, 2));
                   out(std::string("call CreateRaster ret=") +
                       (r ? "nonnull" : "NULL") + " " + snap());
               });
               seed(side, 0, 0); presets();
               invokeClaim(1, [&](void* fn) {
                   void* r = reinterpret_cast<void* (*)(void*, void*)>(
                       fn)(fab(side, 2), fab(side, 3));
                   out(std::string("call LoadInstance ret=") +
                       (r ? "nonnull" : "NULL") + " " + snap());
               });
               seed(side, 0, 0); presets();
               invokeClaim(2, [&](void* fn) {
                   void* r = reinterpret_cast<void* (*)(void*, int)>(
                       fn)(fab(side, 1), 0);
                   out(std::string("call GetRWTexture ret=") +
                       (r ? "nonnull" : "NULL") + " " + snap());
               });
               seed(side, 0, 1); presets();
               invokeClaim(3, [&](void* fn) {
                   uint32_t r =
                       reinterpret_cast<uint32_t (*)(void*, uint32_t)>(
                           fn)(fab(side, 1), 0);
                   out("call LoadFullTexture ret=" + num(r) + " " +
                       snap());
               });
               seed(side, 0, 0); presets();
               invokeClaim(4, [&](void* fn) {
                   reinterpret_cast<void (*)(float, bool)>(fn)(0.016f,
                                                               true);
                   out("call UpdateStreaming " + snap());
               });
               seed(side, 0, 0); presets();
               invokeClaim(5, [&](void* fn) {
                   uint32_t r = reinterpret_cast<uint32_t (*)(
                       void*, uint32_t, uint32_t)>(fn)(fab(side, 1),
                                                       100000, 0);
                   out("call UpdateTextureStreaming ret=" + num(r) +
                       " " + snap());
               });
               seed(side, 3, 0); presets();
               putFab(side, 2, 0x17, 16);
               invokeClaim(6, [&](void* fn) {
                   void* r = reinterpret_cast<void* (*)(const char*)>(
                       fn)((const char*)fab(side, 15));
                   out(std::string("call GetTexture ret=") +
                       (r ? "nonnull" : "NULL") + " " + snap());
               });
               seed(side, 0, 0); presets();
               invokeClaim(10, [&](void* fn) {
                   reinterpret_cast<void (*)()>(fn)();
                   out("call ListOverrun " + snap());
               });
               for (int d = 7; d <= 9; ++d) {
                   seed(side, 0, 0); presets();
                   invokeClaim(d, [&](void* fn) {
                       reinterpret_cast<void (*)(void*)>(fn)(
                           fab(side, 1));
                       out("call D" + num(d - 6) + " " + snap());
                   });
               }
               dumpState();
           });
    script(c, {"mutasi(mode=1)", "call CreateRaster reentrant"},
           {"asing"}, "b2rw texdb mutasi", [&](int side) {
               seed(side, 0, 0); presets();
               setMutate(kRasterCreate, 1, 1, [&](int) {
                   invokeClaim(0, [&](void* fn) {
                       void* r =
                           reinterpret_cast<void* (*)(void*, void*)>(
                               fn)(fab(side, 3), fab(side, 2));
                       out(std::string("call CreateRaster reentrant "
                                       "ret=") +
                           (r ? "nonnull" : "NULL") + " " + snap());
                   });
               });
               invokeClaim(0, [&](void* fn) {
                   void* r = reinterpret_cast<void* (*)(void*, void*)>(
                       fn)(fab(side, 3), fab(side, 2));
                   out(std::string("call CreateRaster mutasi ret=") +
                       (r ? "nonnull" : "NULL") + " " + snap());
               });
               dumpState();
           });
}

void runEmu(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_Z16emu_glReadPixelsiiiijjPv", 0x247E98},
        {"_Z17emu_glEndInternalv", 0x2484EC},
        {"_Z9emu_glEndv", 0x248734},
        {"_Z22emu_SetAltRenderTargetii", 0x24EB68},
        {"_Z23emu_ResolveShadowTargetf", 0x24EE78},
        {"_Z24emu_FlushAltRenderTargetv", 0x24F5B8},
        {"_Z23emu_SwapAltRenderTargetv", 0x24FD48}};
    static const GDesc gd[] = {
        {"curShaderStateFlags", 0x8944A8, 4,
         "rev_curShaderStateFlags", false, 0, 0},
        {"curEmulatorStateFlags", 0x8944AC, 4,
         "rev_curEmulatorStateFlags", false, 0, 0},
        {"Imm", 0x8901D8, 128, "rev_Imm", false, 0, 0},
        {"storageInited", 0x890258, 1, "rev_storageInited", false,
         0, 0},
        {"ImmArrayMode", 0x89025C, 4, "rev_ImmArrayMode", false, 0, 0},
        {"desc", 0x890260, 140, "rev_desc", false, 0, 0},
        {"_ZN9EmuShader17curSelectedShaderE", 0x891980, 8,
         "rev__ZN9EmuShader17curSelectedShaderE", false, 0, 0},
        {"_ZN9EmuShader15curCustomShaderE", 0x8901C8, 8,
         "rev__ZN9EmuShader15curCustomShaderE", false, 0, 0},
        {"backTarget", 0x891018, 8, "rev_backTarget", false, 0, 0},
        {"hackTarget", 0x891020, 8, "rev_hackTarget", false, 0, 0},
        {"shadowTarget", 0x891028, 8, "rev_shadowTarget", false, 0, 0},
        {"NoRenderTarget", 0x891010, 1, "rev_NoRenderTarget", false,
         0, 0},
        {"usingGrading", 0x891040, 1, "rev_usingGrading", false, 0, 0},
        {"gradeBlur", 0x891044, 4, "rev_gradeBlur", false, 0, 0},
        {"renderWidth", 0x891048, 4, "rev_renderWidth", false, 0, 0},
        {"renderHeight", 0x89104C, 4, "rev_renderHeight", false, 0, 0},
        {"flushedSinceSwap", 0x891050, 1, "rev_flushedSinceSwap",
         false, 0, 0},
        {"contrastMult", 0x852154, 16, "rev_contrastMult", false, 0, 0},
        {"contrastAdd", 0x891030, 16, "rev_contrastAdd", false, 0, 0},
        {"_ZL14contrastShader", 0x891058, 8, "rev__ZL14contrastShader",
         true, 0, 0},
        {"_ZL13gradingShader", 0x891060, 8, "rev__ZL13gradingShader",
         true, 0, 0},
        {"_ZL10blurShader", 0x891068, 8, "rev__ZL10blurShader", true,
         0, 0},
        {"_ZL19shadowResolveShader", 0x891070, 8,
         "rev__ZL19shadowResolveShader", true, 0, 0},
        {"_ZL8redGrade", 0x852164, 16, "rev__ZL8redGrade", true, 0, 0},
        {"_ZL10greenGrade", 0x852174, 16, "rev__ZL10greenGrade", true,
         0, 0},
        {"_ZL9blueGrade", 0x852184, 16, "rev__ZL9blueGrade", true, 0,
         0},
        {"RQCaps", 0x896130, 16, "rev_RQCaps", false, 0, 0},
        {"renderQueue", 0x89A238, 8, "rev_renderQueue", false, 0, 0},
        {"_ZN9RQTexture8selectedE", 0x89A2E8, 32,
         "rev__ZN9RQTexture8selectedE", false, 0, 0},
        {"emu_InternalBlendEnabled", 0x891178, 1,
         "rev_emu_InternalBlendEnabled", false, 0, 0}};
    static const SDesc sd[] = {
        {"_Z16emu_IsAltDrawingv", (void*)&recI0<kIsAltDrawing>,
         0x24EB30},
        {"_Z14OS_MutexObtainPv", (void*)&recVP<kMutexObtain>,
         0x31B5A0},
        {"_Z15OS_MutexReleasePv", (void*)&recVP<kMutexRelease>,
         0x31B5B4},
        {"_ZN11RenderQueue7ProcessEv", (void*)&recIP<kQueueProcess>,
         0x2677D4},
        {"_ZN11RenderQueue5FlushEv", (void*)&recVP<kQueueFlush>,
         0x267878},
        {"_Z11emu_glBeginj", (void*)&recVU<kGlBegin>, 0x24830C},
        {"_Z9emu_glEndv", (void*)&recV0<kGlEnd>, 0x248734},
        {"_Z22emu_CustomShaderCreatePKcS0_",
         (void*)&rec_CustomShaderCreate, 0x248000},
        {"_Z19emu_CustomShaderSetPv", (void*)&recVP<kCustomShaderSet>,
         0x24807C},
        {"_Z23emu_CustomShaderUniformPvjiPf",
         (void*)&rec_CustomShaderUniform, 0x2480BC},
        {"_ZN14RQRenderTarget6SelectEPS_b", (void*)&rec_RTSelect,
         0x266024},
        {"_ZN14RQRenderTarget5ClearEjPffi", (void*)&rec_RTClear,
         0x269840},
        {"_ZN14RQRenderTarget6CreateEjj17RQTargetColorType"
         "17RQTargetDepthType", (void*)&rec_RTCreate, 0x265D88},
        {"_ZN14RQRenderTarget6DeleteEPS_", (void*)&recVP<kRTDelete>,
         0x266250},
        {"_Z14emu_glVertex3ffff", (void*)&recVFFF<kGlVertex3f>,
         0x24BDD0},
        {"_Z16emu_glTexCoord2fff", (void*)&recVFF<kGlTexCoord2f>,
         0x24A9D0},
        {"_Z10ResetBlendv", (void*)&recV0<kResetBlend>, 0x2406E8},
        {"_ZN9EmuShader12AssignShaderEb", (void*)&recVI<kAssignShader>,
         0x252D60},
        {"_Z16RQSetDescriptionRK25RQVertexBufferDescription",
         (void*)&recVP<kRQSetDescription>, 0x268B18},
        {"_Z14GLDrawModeToRQj", (void*)&recIU<kGLDrawMode>, 0x24FFDC},
        {"_Z16RQDrawNonIndexedP8RQShader10RQDrawModejj",
         (void*)&recVPP<kRQDrawNonIndexed>, 0x268E78}};
    Sides s; SavedGlobals saved;
    if (!setup(c, s, saved, claims, 7, gd, 30, sd, 21, nullptr, 0,
               "b2rw emu setup")) return;
    auto seed = [](int side) {
        for (int g = 0; g < 30; ++g) zeroGlob(side, g);
        putGlobFab(side, 27, 0, 5);
        seedQueue(side, 5, 6);
        // backTarget F1 -> texture F4 (vptr g_vt), hack F2,
        // shadow F3
        for (int f = 1; f <= 4; ++f) zeroFab(side, f, 0x100);
        putFab(side, 1, 0, 4);
        putFab(side, 3, 0, 4);
        putGlobFab(side, 8, 0, 1);
        putGlobFab(side, 9, 0, 2);
        putGlobFab(side, 10, 0, 3);
        putGlobVal<int>(side, 14, 0, 64);
        putGlobVal<int>(side, 15, 0, 32);
        putGlobFab(side, 19, 0, 7);
        putGlobFab(side, 20, 0, 7);
        putGlobFab(side, 21, 0, 7);
        putGlobFab(side, 22, 0, 7);
        zeroFab(side, 7, 0x40);
        putGlobFab(side, 28, 0, 4);
    };
    script(c, {"call ReadPixels", "call EndInternal", "call glEnd",
               "call SetAlt", "call Resolve", "call Flush", "call Swap"},
           {"asing"}, "b2rw emu dasar", [&](int side) {
               seed(side);
               g_pre.retInt[kIsAltDrawing][0] = 1;
               invokeClaim(0, [&](void* fn) {
                   reinterpret_cast<void (*)(int, int, int, int,
                                             uint32_t, uint32_t,
                                             void*)>(
                       fn)(0, 0, 4, 4, 0x1908, 0x1401, fab(side, 8));
                   out("call ReadPixels " + snap());
               });
               seed(side);
               invokeClaim(1, [&](void* fn) {
                   reinterpret_cast<void (*)()>(fn)();
                   out("call EndInternal " + snap());
               });
               seed(side);
               invokeClaim(2, [&](void* fn) {
                   reinterpret_cast<void (*)()>(fn)();
                   out("call glEnd " + snap());
               });
               seed(side);
               g_pre.retTag[kRTCreate][0] = 1;
               invokeClaim(3, [&](void* fn) {
                   reinterpret_cast<void (*)(int, int)>(fn)(128, 64);
                   out("call SetAlt " + snap());
               });
               seed(side);
               invokeClaim(4, [&](void* fn) {
                   reinterpret_cast<void (*)(float)>(fn)(0.5f);
                   out("call Resolve " + snap());
               });
               seed(side);
               invokeClaim(5, [&](void* fn) {
                   reinterpret_cast<void (*)()>(fn)();
                   out("call Flush " + snap());
               });
               seed(side);
               invokeClaim(6, [&](void* fn) {
                   reinterpret_cast<void (*)()>(fn)();
                   out("call Swap " + snap());
               });
               dumpState();
           });
    script(c, {"mutasi(mode=1)", "call Swap reentrant"},
           {"asing"}, "b2rw emu mutasi", [&](int side) {
               seed(side);
               setMutate(kRTSelect, 1, 1, [&](int) {
                   invokeClaim(6, [&](void* fn) {
                       reinterpret_cast<void (*)()>(fn)();
                       out("call Swap reentrant " + snap());
                   });
               });
               invokeClaim(5, [&](void* fn) {
                   reinterpret_cast<void (*)()>(fn)();
                   out("call Flush mutasi " + snap());
               });
               dumpState();
           });
}

void runMisc(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_ZN10CMemoryMgr15InternalReallocEPvm", 0x6F7958},
        {"_Z21RpClumpGtaStreamRead1P8RwStream", 0x6F4A10},
        {"_Z16_rwCameraValOpenv", 0x26E2C0},
        {"_ZL23openGLSubmitNoLightNodeP14RxPipelineNodePK19"
         "RxPipelineNodeParam", 0x276B2C}};
    static const GDesc gd[] = {
        {"_ZL9gMainHeap", 0xD28370, 120,
         "rev__ZN12_GLOBAL__N_19gMainHeapE", true,
         0, 0},
        {"_ZL10gSmallHeap", 0xD283E8, 120,
         "rev__ZN12_GLOBAL__N_110gSmallHeapE",
         true, 0, 0},
        {"_ZL15gScratchPadHeap", 0xD28460, 120,
         "rev__ZN12_GLOBAL__N_115gScratchPadHeapE", true, 0, 0},
        {"_ZL10LogoRaster", 0x89A350, 8, "rev__ZL10LogoRaster", true,
         0, 0},
        {"_ZL13openGLImmPool", 0x89A780, 8, "rev__ZL13openGLImmPool",
         true, 0, 0},
        {"_ZL17openGLPrimConvTbl", 0x89A788, 28,
         "rev__ZL17openGLPrimConvTbl", true, 0, 0}};
    static const SDesc sd[] = {
        {"_ZN11CMemoryHeap6MallocEm", (void*)&rec_HeapMalloc,
         0x6F6C3C},
        {"_ZN11CMemoryHeap7ReallocEPvm", (void*)&rec_HeapRealloc,
         0x6F6F0C},
        {"_ZN10CMemoryMgr4FreeEPv", (void*)&recVP<kMemMgrFree>,
         0x6F7A64},
        {"memcpy", (void*)&rec_Memcpy, 0},
        {"memset", (void*)&rec_Memset, 0},
        {"_Z17RwStreamFindChunkP8RwStreamjPjS1_",
         (void*)&rec_StreamFindChunk, 0x27C9F4},
        {"_Z12RwStreamReadP8RwStreamPvj", (void*)&rec_StreamRead,
         0x28091C},
        {"_Z20RpGeometryStreamReadP8RwStream",
         (void*)&recPP<kGeometryStreamRead>, 0x2BD4F8},
        {"_Z22_rwFrameListStreamReadP8RwStreamP11rwFrameList",
         (void*)&recVPP<kFrameListRead>, 0x26BD1C},
        {"_Z24_rwFrameListDeinitializeP11rwFrameList",
         (void*)&recVP<kFrameListDeinit>, 0x26BA08},
        {"_ZN10CMemoryMgr6MallocEm", (void*)&rec_MemMgrMalloc,
         0x6F7A68},
        {"_Z13RwImageCreateiii", (void*)&rec_ImageCreate, 0x2709D8},
        {"_Z14RwImageDestroyP7RwImage", (void*)&recIP<kImageDestroy>,
         0x270A50},
        {"_Z23RwImageFindRasterFormatP7RwImageiPiS1_S1_S1_",
         (void*)&rec_ImageFindFormat, 0x2725E0},
        {"_Z14RwRasterCreateiiii", (void*)&rec_RasterCreate, 0x272E34},
        {"_Z20RwRasterSetFromImageP8RwRasterP7RwImage",
         (void*)&recVPP<kRasterSetFromImage>, 0x2725A4},
        {"_Z21RwImageAllocatePixelsP7RwImage",
         (void*)&recIP<kImageAllocate>, 0x270B1C},
        {"_Z11RwImageCopyP7RwImagePKS_", (void*)&recVPP<kImageCopy>,
         0x2712F8},
        {"_Z15RwImageResampleP7RwImagePKS_",
         (void*)&recVPP<kImageResample>, 0x273110},
        {"_Z19RwImageGammaCorrectP7RwImage", (void*)&recVP<kImageGamma>,
         0x2723E8},
        {"_Z16emu_glMatrixModej", (void*)&recVU<kMatrixMode>,
         0x24D8DC},
        {"_Z23emu_glPushAndLoadMatrixPf",
         (void*)&recVP<kPushLoadMatrix>, 0x24D960},
        {"_Z11emu_glBeginj", (void*)&recVU<kGlBegin>, 0x24830C},
        {"_Z9emu_glEndv", (void*)&recV0<kGlEnd>, 0x248734},
        {"_Z15emu_glColor4ubvPKh", (void*)&recVP<kGlColor4ubv>,
         0x249F48},
        {"_Z17emu_glTexCoord2fvPKf", (void*)&recVP<kGlTexCoord2fv>,
         0x24AA98},
        {"_Z15emu_glVertex3fvPKf", (void*)&recVP<kGlVertex3fv>,
         0x24BEA8},
        {"_Z15emu_glPopMatrixv", (void*)&recV0<kPopMatrix>, 0x24DA00},
        {"_Z10RwErrorSetP7RwError", (void*)&recIP<kRwErrorSet>,
         0x27D274},
        {"_Z8_rwerroriz", (void*)&rec_RwError, 0x27D308}};
    Sides s; SavedGlobals saved;
    if (!setup(c, s, saved, claims, 4, gd, 6, sd, 30, nullptr, 0,
               "b2rw misc setup")) return;
    auto seed = [](int side) {
        for (int g = 0; g < 3; ++g) {
            zeroGlob(side, g);
            putGlobFab(side, g, 0, 1);
            putPtr(side, 0, 0, nullptr);
            gAt<void*>(side, g, 8) = fab(side, 1) + 0x400;
        }
        zeroFab(side, 1, 0x800);
        putVal<uint32_t>(side, 1, 0x40 - 0x18, 64);
        zeroGlob(side, 3);
        zeroGlob(side, 4);
        putGlobFab(side, 4, 0, 2);
        zeroFab(side, 2, 0x200); // imm pool
        putVal<uint32_t>(side, 2, 0, 2);
        putFab(side, 2, 8, 3);
        zeroFab(side, 3, 0x200); // elements
        for (int i = 0; i < 2; ++i) {
            size_t base = (size_t)i * 0x24;
            putVal<float>(side, 3, base, 1.0f + i);
            putVal<float>(side, 3, base + 4, 2.0f);
            putVal<float>(side, 3, base + 8, 3.0f);
            putVal<float>(side, 3, base + 0x1C, 0.5f);
            putVal<float>(side, 3, base + 0x20, 0.25f);
        }
        uint32_t prim[7] = {0, 1, 3, 4, 5, 6, 0};
        std::memcpy(glob(side, 5), prim, sizeof prim);
        zeroFab(side, 4, 0x100); // node
        zeroFab(side, 5, 0x100); // param/stash
        putFab(side, 5, 0x20, 6);
        putVal<uint32_t>(side, 5, 0x60, 3);
        putFab(side, 5, 0x68, 7);
        putVal<uint32_t>(side, 5, 0x70, 2);
        zeroFab(side, 6, 0x100);
        zeroFab(side, 7, 0x40);
        putVal<uint16_t>(side, 7, 0, 0);
        putVal<uint16_t>(side, 7, 2, 1);
        zeroFab(side, 8, 0x100); // stream
        putVal<uint32_t>(side, 8, 0x10, 0x100);
        zeroFab(side, 9, 0x100); // image
    };
    script(c, {"call InternalRealloc", "call ClumpRead1",
               "call CameraValOpen", "call SubmitNoLight"},
           {"asing"}, "b2rw misc dasar", [&](int side) {
               seed(side);
               g_pre.retTag[kHeapRealloc][0] = 1;
               invokeClaim(0, [&](void* fn) {
                   void* r = reinterpret_cast<void* (*)(void*,
                                                        unsigned long)>(
                       fn)(fab(side, 1) + 0x40, 128);
                   out(std::string("call InternalRealloc ret=") +
                       (r ? "nonnull" : "NULL") + " " + snap());
               });
               seed(side);
               g_pre.retInt[kStreamFindChunk][0] = 1;
               g_pre.retInt[kStreamRead][0] = 12;
               g_pre.retInt[kStreamRead][1] = 4;
               g_pre.retTag[kMemMgrMalloc][0] = 10;
               invokeClaim(1, [&](void* fn) {
                   void* r = reinterpret_cast<void* (*)(void*)>(fn)(
                       fab(side, 8));
                   out(std::string("call ClumpRead1 ret=") +
                       (r ? "nonnull" : "NULL") + " " + snap());
               });
               seed(side);
               g_pre.retTag[kImageCreate][0] = 9;
               g_pre.retTag[kRasterCreate][0] = 11;
               invokeClaim(2, [&](void* fn) {
                   int r = reinterpret_cast<int (*)()>(fn)();
                   out("call CameraValOpen ret=" + num(r) + " " +
                       snap());
               });
               seed(side);
               invokeClaim(3, [&](void* fn) {
                   int r = reinterpret_cast<int (*)(void*, void*)>(
                       fn)(fab(side, 4), fab(side, 5));
                   out("call SubmitNoLight ret=" + num(r) + " " +
                       snap());
               });
               dumpState();
           });
    script(c, {"mutasi(mode=1)", "call SubmitNoLight reentrant"},
           {"asing"}, "b2rw misc mutasi", [&](int side) {
               seed(side);
               setMutate(kGlBegin, 1, 1, [&](int) {
                   invokeClaim(3, [&](void* fn) {
                       int r = reinterpret_cast<int (*)(void*, void*)>(
                           fn)(fab(side, 4), fab(side, 5));
                       out("call SubmitNoLight reentrant ret=" +
                           num(r) + " " + snap());
                   });
               });
               invokeClaim(3, [&](void* fn) {
                   int r = reinterpret_cast<int (*)(void*, void*)>(
                       fn)(fab(side, 4), fab(side, 5));
                   out("call SubmitNoLight mutasi ret=" + num(r) +
                       " " + snap());
               });
               dumpState();
           });
}

} // namespace batch2rw

DT_TEST(renderware, brw2_im2d,
        "_ZL25OpenGLIm2DRenderPrimitive15RwPrimitiveTypeP14RwOpenGLVertexi",
        "_ZL32OpenGLIm2DRenderIndexedPrimitive15RwPrimitiveTypeP14RwOpenGLVertexiPti") {
    batch2rw::runIm2D(c);
}
DT_TEST(renderware, brw2_sprite,
        "_ZL24OpenGLLockAndCopyRastersP8RwRasterP6RwRectii",
        "_ZL22OpenGLRasterRenderFuncP8RwRasterP6RwRectii",
        "_Z27_rwOpenGLRasterRenderScaledPvS_i",
        "_Z21_rwOpenGLRasterRenderPvS_i",
        "_Z24_rwOpenGLRasterClearRectPvS_i") {
    batch2rw::runSprite(c);
}
DT_TEST(renderware, brw2_handles,
        "_Z25HandleTextureEnhancementsP8RwRaster",
        "_Z15HandleForceZOfft", "_Z12HandleDecalZt") {
    batch2rw::runHandles(c);
}
DT_TEST(renderware, brw2_emushader,
        "_ZN9EmuShader23ReevaluateLightingFlagsEb",
        "_ZN9EmuShader19EvaluateRenderFlagsEv",
        "_ZN9EmuShader16RecompileShadersEv",
        "_ZN9EmuShaderC1Ej", "_ZN9EmuShaderC2Ej") {
    batch2rw::runEmuShader(c);
}
DT_TEST(renderware, brw2_es2,
        "_ZN9ES2Shader22InitializeAfterCompileEv",
        "_ZN9ES2Shader5BuildEPKcS1_", "_Z17RQ_Command_rqInitRPc") {
    batch2rw::runES2(c);
}
DT_TEST(renderware, brw2_wrapped,
        "_Z30wrapped_glCompressedTexImage2DRP9RQTextureijiiiPKvb",
        "_Z30wrapped_glCompressedTexImage2DjijiiiPKv") {
    batch2rw::runWrapped(c);
}
DT_TEST(renderware, brw2_p2,
        "_ZL17_PropDownElimPathP10RxPipelineP14RxPipelineNodeP19RxClusterDefinition",
        "_Z25RxRenderStateVectorCreatei") {
    batch2rw::runP2(c);
}
DT_TEST(renderware, brw2_node,
        "_Z42_rxOpenGLAllInOneAtomicInstanceVertexArrayP24RxOpenGLMeshInstanceDataPK8RpAtomicPK10RpGeometry14RpGeometryFlagiiPhP6RwRGBASA_",
        "_ZL29openglDefaultAtomicInstanceCBPvP24RxOpenGLMeshInstanceDataii") {
    batch2rw::runNode(c);
}
DT_TEST(renderware, brw2_plant,
        "_ZN17CPlantColEntEntry12ReleaseEntryEv",
        "_ZN17CPlantColEntEntry8AddEntryEP7CEntity",
        "_ZN9CPlantMgr8ShutdownEv") {
    batch2rw::runPlant(c);
}
DT_TEST(renderware, brw2_texdb,
        "_ZNK23TextureListingContainer12CreateRasterERK20TextureDatabaseEntry",
        "_ZN20TextureDatabaseEntry12LoadInstanceERK23TextureListingContainer",
        "_ZN22TextureDatabaseRuntime12GetRWTextureEi",
        "_ZN22TextureDatabaseRuntime15LoadFullTextureEj",
        "_ZN22TextureDatabaseRuntime15UpdateStreamingEfb",
        "_ZN22TextureDatabaseRuntime22UpdateTextureStreamingEjj",
        "_ZN22TextureDatabaseRuntime10GetTextureEPKc",
        "_ZN22TextureDatabaseRuntimeD1Ev",
        "_ZN22TextureDatabaseRuntimeD2Ev",
        "_ZN22TextureDatabaseRuntimeD0Ev",
        "_ZN22TextureDatabaseRuntime11ListOverrunEv") {
    batch2rw::runTexDb(c);
}
DT_TEST(renderware, brw2_emu,
        "_Z16emu_glReadPixelsiiiijjPv", "_Z17emu_glEndInternalv",
        "_Z9emu_glEndv", "_Z22emu_SetAltRenderTargetii",
        "_Z23emu_ResolveShadowTargetf",
        "_Z24emu_FlushAltRenderTargetv",
        "_Z23emu_SwapAltRenderTargetv") {
    batch2rw::runEmu(c);
}
DT_TEST(renderware, brw2_misc,
        "_ZN10CMemoryMgr15InternalReallocEPvm",
        "_Z21RpClumpGtaStreamRead1P8RwStream",
        "_Z16_rwCameraValOpenv",
        "_ZL23openGLSubmitNoLightNodeP14RxPipelineNodePK19RxPipelineNodeParam") {
    batch2rw::runMisc(c);
}
