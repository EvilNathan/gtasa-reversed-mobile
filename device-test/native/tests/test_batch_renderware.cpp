// Differential A/B batch besar RenderWare:
// audit ulang sisa sesudah wave171 dan jujur --
// 65 simbol PLT/GOT/callback-literal, 11.560 byte,
// 19 case kelompok keluarga, satu pola oracle
// GOT-recorder bersama (log sink + state global/
// fabrikasi ternormalisasi + model-check hadir/
// absen per skrip).
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris):
// RenderWare total 2.341 baris; sisa belum
// terklaim regex saat audit akhir 222 baris /
// 96.928 byte. Sesudah file ini sisa 157 baris /
// 85.368 byte (audit 2026-12-18; perubahan
// paralel sesudah audit dapat mengubah sisa).
// Case tak-terlihat regex
// (string-concatenation tanpa koma) diperiksa:
// hanya jpeg_huffman_dct_helpers, wanted_crimes,
// generic_matrix_blend, w77_nv_texture; simbol
// belum terklaim regex dari case itu hanya
// jpeg_fdct_float, jpeg_make_c_derived_tbl, dan
// NvCreateTextureFromHHDDSImage -- tidak ada yang
// diklaim file ini. RQ_Command_rqTextureWrap
// dikecualikan eksplisit (wave172). Masing-masing
// 65 simbol tepat 1 baris ledger, status
// `reversed`, subsystem RenderWare, literal
// mangled muncul di DT_TEST dan body case.
//
// Penilaian ulang blanket-label keluarga wave171
// (alasan baru sah): simbol di bawah belum pernah
// ditolak per simbol; setup/oracle bersama per
// keluarga membuat badan PLT-only ini dapat
// di-oracle penuh tanpa gate/skeleton/parsial.
// Ditolak per simbol tetap ditolak, termasuk
// CPlantMgr cache add/remove, TextureDatabase-
// Runtime::FullyLoad, RenderQueue::Initialize,
// emu_DropAltRenderTarget, RQ_Command_rqCleanup,
// RxRenderStateVectorGetDefaultRenderStateVector,
// _rwGLHandleBlend, ES2RQShaderBinding::Setup,
// SetTargetCoords, ClumpAtomicGtaStreamRead,
// WorldSectorRender, HeapFreeBlocksNewEntry,
// _CalcDistanceSqrToEntity,
// openglDefaultAtomicReinstanceCB,
// openglWorldSectorAllInOnePipelineInit,
// openglAtomicAllInOnePipelineInit,
// RxOpenGLMeshInstanceData::DrawStored,
// InitializeShaderCloset,
// CCustomBuildingRenderer::Shutdown/Initialise,
// textureCompare, dan kantong gate/skeleton/dtor
// kecil. Badan direct-bl tidak diklaim (mis.
// emu_SwapAltRenderTarget, raster render scaled/
// fast, EmuShader ctor flags/RecompileShaders,
// RxRenderStateVectorCreate, SetRenderState,
// GetRWTexture/UpdateTextureStreaming/
// ListOverrun, PlantMgr update, Grass flush,
// Im2D primitive/indexed ke SetupScreenSpace-
// Projection). RQ_CheckError dan
// RQ_Command_rqBuildShader dilewati: jalur trap
// tidak dapat di-oracle penuh. Skeleton seperti
// ES2BindActiveTextures 4 byte, rqSwapBuffers,
// rqDebugMarker, RasterRenderFast tidak diklaim.
//
// Bukti badan: disasm/dynsym/relokasi
// libGTASA.so ab39a4ce (SHA-256
// ab39a4ce9f3e83ef8a54e7772b42fd86772ab720e30eb
// 4f50ce38fb79a073355) di samptest, alamat+ukuran
// sama ledger; hash terkunci 12527bfd BELUM
// TERBUKTI untuk rincian slot ini. Tiap badan
// hanya memanggil sink PLT/GOT yang didaftarkan
// per case atau callback literal fabrikasi
// (virtual Select slot +0x30, rwfree/malloc/free
// engine, Im2D indexed callback, Rx nodeBody).
// Isi seberang sink tidak diklaim; perekam GOT
// kedua DSO menggantikannya dengan preset +
// fabrikasi yang dinyatakan. Slot GOT disaring
// hanya R_AARCH64_JUMP_SLOT/GLOB_DAT agar entri
// vtable ABS64 tidak dipatch. Setup gagal
// eksplisit bila fn orig bukan base+alamat ledger
// persis, slot GOT fungsi orig tidak menunjuk
// target ledger (atau null untuk UND), slot GOT
// data global orig/rev tidak menunjuk storage
// yang di-seed, global/sink rev hilang, storage
// global tumpang-tindih, atau slot polos rev
// menunjuk storage selain rev/shared yang
// dinyatakan. Global orig di-seed in-place
// base+alamat, rev via revNamedFn rev_<nama>
// (static TU rev__ZL...); nilai disimpan dan
// dipulihkan utuh sesudah case. Flag reentransi
// disimpan/dipulihkan di invokeClaim. Asimetri
// alamat storage/fabrikasi/stack dinyatakan:
// perekam hanya mencatat tag fabrikasi/global +
// hash ternormalisasi (kata pointer sejajar ke
// fabrikasi/global/callback/DSO diganti kode tag
// sebelum hash). Oracle log+state persis +
// model-check hadir/absen; tiap simbol dipanggil
// dan dibedakan skripnya (cabang, preset sink,
// mutasi perekam sekali per skrip di sink yang
// dinyatakan, reentransi di sink yang dinyatakan;
// hasil sink ditangkap sebelum mutasi).
//
// Semantik perekam yang menulis state dinyatakan
// eksplisit (fabrikasi sink): GetRenderState/
// RenderStateGet menulis preset; glGetShaderiv/
// InfoLog menulis status/log; strcpy/strncat/
// memcpy/memcmp menjalankan semantik libc;
// BuildSource mengembalikan string fabrikasi;
// strdup menyalin ke fabrikasi; ImageFindRaster-
// Format menulis empat preset; CRGBA ctor menulis
// 4 byte; glGenTextures/glDeleteTextures membaca/
// menulis id; uniform/attrib membaca float payload
// persis. Sink lain mencatat + preset return.
//
// Fix source gelombang ini (terbukti disasm
// ab39a4ce): (1) _rwOpenGLCameraEndUpdate orig
// menullkan dgGGlobals.curCamera SEBELUM
// RQRenderTarget::Select(oldTarget,0); rev lama
// terbalik. Diperbaiki di BaIntoGl.cpp + host
// test test_ba_into_gl.cpp menangkap curCamera
// saat Select. (2) emu_ShutdownShaders orig
// meng-inline dtor: RQDeleteShader(node->shader)
// lalu operator delete(node); rev lama memakai
// delete curShader (panggilan D1 PLT ekstra).
// Diperbaiki di ImplShader.cpp + host test
// test_impl_shader.cpp memeriksa urutan
// RQDeleteShader dan ketiadaan dtor out-of-line.
//
// Unchecked: isi seberang sink, sink memutasi slot
// GOT itu sendiri, alias global/fabrikasi selain
// yang diskrip, reentransi lintas klaim selain
// yang diskrip, slot/global rev di DSO terkunci
// 12527bfd (setup gagal eksplisit bila hilang),
// dynamic-init libdtrev dineuter infra (global/
// fabrikasi di-seed per skrip), jadwal reload
// selain yang dimutasi per skrip. Im3D unlock:
// preset AddFragment disamakan dengan locked agar
// argumen unlock orig (sisa register) dan rev
// (locked) teramati sama; jadwal lain dinyatakan
// tidak teramati. SelectShader type >7 tidak
// di-seed (stream desync quirk, di luar domain
// aman payload fabrikasi).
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

namespace batchrw {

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

constexpr int kNumFab = 32;
constexpr size_t kFabSize = 0x800;
alignas(16) static unsigned char g_fab[2][kNumFab][kFabSize];
int g_side = 0;
constexpr int kMaxClaim = 8;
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
    // Batch65: nilai 32-bit (sentinel/out int yang tidak
    // ditulis state invalid, mis. renderstate state=0
    // out=0xA5A5A5A5) bukan pointer; pointer A/B 64-bit
    // kanonis selalu >4GB, jadi tag int, bukan asing.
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
std::string floatsTag(const float* p, int n) {
    FlagGuard fg_;
    if (!p) return "NULL";
    std::string r = "(";
    for (int i = 0; i < n; ++i) {
        if (i) r += ",";
        r += fhex(p[i]);
    }
    return r + ")";
}
// Batch65 akar snapdiff: pointer fabrikasi/global sering
// tak-sejajar (entry texturedb stride 31, instance @+0x17;
// payload RQ, struct packed). Scan lama hanya offset
// kelipatan 8, jadi kata pointer itu lolos normalisasi
// dan hash beda antar sisi walau log arg sama
// (snapdiff=f2 texturedb, g0 pipe, f0/f6/g7 di file
// batch2-4 yang pola sama). Scan semua offset byte;
// deteksi dari salinan asli, kode ditulis ke buf.
// False-positive pola seed praktis nol: nilai harus
// persis menunjuk fabrikasi/global/stack/DSO.
std::vector<unsigned char> normBuf(const unsigned char* p,
                                   size_t n) {
    FlagGuard fg_;
    std::vector<unsigned char> orig(p, p + n);
    std::vector<unsigned char> buf = orig;
    for (size_t off = 0; off + 8 <= n; ++off) {
        uintptr_t w;
        std::memcpy(&w, orig.data() + off, 8);
        // Pointer kanonis A/B >4GB dan <2^48; saring
        // cepat pola seed sebelum cek rentang.
        if (w < 0x100000000ull || (w >> 48)) continue;
        uint64_t code = 0;
        const unsigned char* q =
            reinterpret_cast<const unsigned char*>(w);
        // Fabrikasi satu array kontigu 32x0x800.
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
// Batch65 diag snapdiff: hash saja tidak menamai byte
// yang beda (pipe g0). Snap orig (ternormalisasi)
// disimpan per urutan panggilan (cap 128); snap rev
// yang beda menambah snapx=<seg>@<off>:<orig>/<rev>
// (byte hex pertama beda) sesudah kurung snap, jadi
// firstFail menamai akar, bukan cuma indeks segmen.
// Snap sama tidak berubah formatnya.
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

enum Sink {
    kClearStencil, kRwFree, kRTSelect, kRasterLock,
    kRasterUnlock, kGetRenderState, kSetRenderState,
    kRTDelete, kTexDelete, kShutdownShaders,
    kShutdownAlt, kShutdownImm, kPrintf, kOpNew,
    kOpDelete, kEmuShaderCtor, kEmuShaderDtor,
    kPipelineCreate, kPipelineLock, kPipelineDestroy,
    kNodeDefImm, kNodeDefSubmit, kAddFragment, kUnlock,
    kSetTransform, kSetRender, kRwError, kRwErrorSet,
    kPipelineOpenSink, kPipelineCloseSink, kCheckThread,
    kGlUseProgram, kGlDeleteProgram, kGlDeleteShader,
    kGlGetShaderiv, kGlGetInfoLog, kDebugOut, kStrcpy,
    kStrncat, kGlActiveTexture, kGlBindTexture,
    kGlDeleteTextures, kGetTextureSize, kPutResource,
    kBuildSource, kHashString, kStrdup, kRQCreateShader,
    kRQDeleteShader, kTextureDestroy, kAnnihilate,
    kPngRead, kImageFindFormat, kRasterCreate,
    kRasterSetFromImage, kRasterDestroy,
    kTextureCreate, kTextureSetName, kImageDestroy,
    kTextureSetRaster, kEmuEnable, kEmuDisable,
    kEmuIsEnabled, kEmuLightModelfv, kEmuLightfv,
    kEmuLightf, kEmuMaterialfv, kEmuColorMaterial,
    kFrameGetLTM, kConeAngle, kIm2DCb, kMatrixMode,
    kPushMatrix, kLoadIdentity, kScalef, kScaled,
    kTranslated, kHeapCreate, kFreeListCreate,
    kSetDefaultVector, kHeapDestroy, kHeapReset,
    kPacketDestroy, kCRGBACtor, kRenderStateGet,
    kBindActive, kGlDrawArrays, kGlDrawElements,
    kAttribPointer, kDisableAttrib, kEnableAttrib,
    kMemcmp, kMemcpy, kUniform1, kUniform2, kUniform3,
    kUniform4, kUniformMat3, kUniformMat4,
    kVertexAttrib4, kGlGenTextures, kTexParameteri,
    kTexParameterf, kSetActiveUnit, kLightsEnable,
    kLightsGlobal, kLightsLocal, kAtomicSphere,
    kVirtSelect, kNodeBody, kEngineMalloc,
    kEngineFree, kNumSinks
};
const char* kSinkName[kNumSinks] = {
    "emu_glClearStencil", "rwfree", "RTSelect",
    "RwRasterLock", "RwRasterUnlock",
    "_rwOpenGLGetRenderState", "_rwOpenGLSetRenderState",
    "RTDelete", "RQTextureDelete", "emu_ShutdownShaders",
    "emu_ShutdownAltRenderTarget", "emu_ShutdownImm",
    "printf", "opNew", "opDelete", "EmuShaderC1",
    "EmuShaderD1", "RxPipelineCreate", "RxPipelineLock",
    "_rxPipelineDestroy", "NodeDefImm", "NodeDefSubmit",
    "RxLockedPipeAddFragment", "RxLockedPipeUnlock",
    "RwIm3DSetTransformPipeline",
    "RwIm3DSetRenderPipeline", "_rwerror", "RwErrorSet",
    "_rxPipelineOpen", "_rxPipelineClose",
    "RQ_CheckThread", "glUseProgram", "glDeleteProgram",
    "glDeleteShader", "glGetShaderiv",
    "glGetShaderInfoLog", "OS_DebugOut", "strcpy",
    "strncat", "glActiveTexture", "glBindTexture",
    "glDeleteTextures", "RQTextureGetTextureSize",
    "PutResource", "RQShaderBuildSource", "HashString",
    "strdup", "RQCreateShader", "RQDeleteShader",
    "RwTextureDestroy", "TextureAnnihilate",
    "RtPNGImageRead", "RwImageFindRasterFormat",
    "RwRasterCreate", "RwRasterSetFromImage",
    "RwRasterDestroy", "RwTextureCreate",
    "RwTextureSetName", "RwImageDestroy",
    "RwTextureSetRaster", "emu_glEnable",
    "emu_glDisable", "emu_glIsEnabled",
    "emu_glLightModelfv", "emu_glLightfv",
    "emu_glLightf", "emu_glMaterialfv",
    "emu_glColorMaterial", "RwFrameGetLTM",
    "RpLightGetConeAngle", "Im2DIndexedCb",
    "emu_glMatrixMode", "emu_glPushMatrix",
    "emu_glLoadIdentity", "emu_glScalef",
    "emu_glScaled", "emu_glTranslated", "RxHeapCreate",
    "RwFreeListCreate", "SetDefaultRenderStateVector",
    "RxHeapDestroy", "_rxHeapReset", "_rxPacketDestroy",
    "CRGBACtor", "RwRenderStateGet",
    "ES2BindActiveTextures", "glDrawArrays",
    "glDrawElements", "glVertexAttribPointer",
    "glDisableVertexAttribArray",
    "glEnableVertexAttribArray", "memcmp", "memcpy",
    "glUniform1fv", "glUniform2fv", "glUniform3fv",
    "glUniform4fv", "glUniformMatrix3fv",
    "glUniformMatrix4fv", "glVertexAttrib4fv",
    "glGenTextures", "glTexParameteri",
    "glTexParameterf", "_rwOpenGLSetActiveTextureUnit",
    "_rwOpenGLLightsEnable",
    "_rwOpenGLLightsGlobalLightsEnable",
    "_rwOpenGLLightsLocalLightEnable",
    "RpAtomicGetWorldBoundingSphere", "VirtSelect",
    "NodeBodyCb", "engineMalloc", "engineFree"};
int g_count[kNumSinks] = {};
struct Preset {
    int retTag[kNumSinks][16];
    int retInt[kNumSinks][16];
    float retFloat[kNumSinks][16];
    Preset() {
        for (int i = 0; i < kNumSinks; ++i)
            for (int j = 0; j < 16; ++j) {
                retTag[i][j] = 20;
                retInt[i][j] = 7;
                retFloat[i][j] = 0.5f;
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
int retInt(int sink) {
    return g_pre.retInt[sink][callIdx(sink)];
}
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
    out(std::string(kSinkName[sink]) + "[sink](" + args +
        "," + snap() + ")");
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
// Recorder generik per signature. Hasil preset
// ditangkap sebelum mutasi; log sesudah semantik
// tulis sink, sebelum mutasi.
#define REC_VOID0(name, sink)                                      \
    void rec_##name() {                                            \
        bool active_ = recActive(); RecGuard guard_; if (!active_) return;                                  \
        ++g_count[sink];                                           \
        logSink(sink, "");                                         \
        maybeMutate(sink);                                         \
    }
#define REC_VOID_P(name, sink)                                     \
    void rec_##name(void* p) {                                     \
        bool active_ = recActive(); RecGuard guard_; if (!active_) return;                                  \
        ++g_count[sink];                                           \
        logSink(sink, "p=" + ptrTag(p));                           \
        maybeMutate(sink);                                         \
    }
#define REC_VOID_U(name, sink)                                     \
    void rec_##name(uint32_t a) {                                  \
        bool active_ = recActive(); RecGuard guard_; if (!active_) return;                                  \
        ++g_count[sink];                                           \
        logSink(sink, "a=" + num(a));                              \
        maybeMutate(sink);                                         \
    }
#define REC_PTR0(name, sink)                                       \
    void* rec_##name() {                                           \
        bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;                          \
        ++g_count[sink];                                           \
        void* ret = retPtr(sink);                                  \
        logSink(sink, "ret=" + ptrTag(ret));                       \
        maybeMutate(sink);                                         \
        return ret;                                                \
    }
#define REC_PTR_P(name, sink)                                      \
    void* rec_##name(void* p) {                                    \
        bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;                          \
        ++g_count[sink];                                           \
        void* ret = retPtr(sink);                                  \
        logSink(sink, "p=" + ptrTag(p) +                           \
                          ",ret=" + ptrTag(ret));                  \
        maybeMutate(sink);                                         \
        return ret;                                                \
    }
#define REC_INT0(name, sink)                                       \
    int rec_##name() {                                             \
        bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;                                \
        ++g_count[sink];                                           \
        int ret = retInt(sink);                                    \
        logSink(sink, "ret=" + num(ret));                          \
        maybeMutate(sink);                                         \
        return ret;                                                \
    }

REC_VOID_U(ClearStencil, kClearStencil)
REC_VOID_P(RwFree, kRwFree)
void rec_RTSelect(void* p, bool b) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kRTSelect];
    logSink(kRTSelect, "p=" + ptrTag(p) +
                           ",b=" + num(b ? 1 : 0));
    maybeMutate(kRTSelect);
}
void* rec_RasterLock(void* p, int a, int b) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kRasterLock];
    void* ret = retPtr(kRasterLock);
    logSink(kRasterLock, "p=" + ptrTag(p) + ",a=" + num(a) +
                             ",b=" + num(b) +
                             ",ret=" + ptrTag(ret));
    maybeMutate(kRasterLock);
    return ret;
}
REC_PTR_P(RasterUnlock, kRasterUnlock)
int rec_GetRenderState(int state, void* outPtr) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[kGetRenderState];
    int ret = retInt(kGetRenderState);
    int v = g_pre.retInt[kGetRenderState]
                        [(callIdx(kGetRenderState) + 1) & 15];
    void* pv = nullptr;
    if (state == 1) {
        pv = retPtr(kGetRenderState);
        if (outPtr) *reinterpret_cast<void**>(outPtr) = pv;
    } else if (outPtr) {
        *reinterpret_cast<int*>(outPtr) = v;
    }
    logSink(kGetRenderState,
            "state=" + num(state) + ",out=" + ptrTag(outPtr) +
                ",val=" +
                (state == 1 ? ptrTag(pv) : num(v)) +
                ",ret=" + num(ret));
    maybeMutate(kGetRenderState);
    return ret;
}
int rec_SetRenderState(int state, void* value) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[kSetRenderState];
    int ret = retInt(kSetRenderState);
    logSink(kSetRenderState,
            "state=" + num(state) +
                ",value=" + ptrTag(value) +
                ",ret=" + num(ret));
    maybeMutate(kSetRenderState);
    return ret;
}
REC_VOID_P(RTDelete, kRTDelete)
REC_VOID_P(TexDelete, kTexDelete)
REC_VOID0(ShutdownShaders, kShutdownShaders)
REC_VOID0(ShutdownAlt, kShutdownAlt)
REC_VOID0(ShutdownImm, kShutdownImm)
int rec_Printf(const char* fmt, ...) {
    bool active_ = recActive();
    RecGuard guard_;
    if (!active_) {
        initRealLibc();
        if (!g_real.vprintfFn) return 0;
        va_list ap;
        va_start(ap, fmt);
        int r = g_real.vprintfFn(fmt, ap);
        va_end(ap);
        return r;
    }
    ++g_count[kPrintf];
    va_list ap;
    va_start(ap, fmt);
    const char* file = va_arg(ap, const char*);
    int line = va_arg(ap, int);
    const char* msg = va_arg(ap, const char*);
    va_end(ap);
    int ret = retInt(kPrintf);
    logSink(kPrintf, "fmt=" + strTag(fmt) +
                         ",file=" + strTag(file) +
                         ",line=" + num(line) +
                         ",msg=" + strTag(msg) +
                         ",ret=" + num(ret));
    maybeMutate(kPrintf);
    return ret;
}
void* rec_OpNew(size_t n) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return realOpNew(n);
    ++g_count[kOpNew];
    void* ret = retPtr(kOpNew);
    logSink(kOpNew, "n=" + num((long long)n) +
                        ",ret=" + ptrTag(ret));
    maybeMutate(kOpNew);
    return ret;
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
void rec_EmuShaderCtor(void* self, const char* p,
                       const char* v) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kEmuShaderCtor];
    logSink(kEmuShaderCtor, "this=" + ptrTag(self) +
                                ",p=" + strTag(p) +
                                ",v=" + strTag(v));
    maybeMutate(kEmuShaderCtor);
}
REC_VOID_P(EmuShaderDtor, kEmuShaderDtor)
REC_PTR0(PipelineCreate, kPipelineCreate)
REC_PTR_P(PipelineLock, kPipelineLock)
REC_VOID_P(PipelineDestroy, kPipelineDestroy)
REC_PTR0(NodeDefImm, kNodeDefImm)
REC_PTR0(NodeDefSubmit, kNodeDefSubmit)
void* rec_AddFragment(void* a, void* b, void* c, void* d) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kAddFragment];
    void* ret = retPtr(kAddFragment);
    logSink(kAddFragment, "a=" + ptrTag(a) + ",b=" + ptrTag(b) +
                              ",c=" + ptrTag(c) +
                              ",d=" + ptrTag(d) +
                              ",ret=" + ptrTag(ret));
    maybeMutate(kAddFragment);
    return ret;
}
REC_PTR_P(Unlock, kUnlock)
REC_VOID_P(SetTransform, kSetTransform)
void rec_SetRender(void* p, int type) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kSetRender];
    logSink(kSetRender, "p=" + ptrTag(p) +
                            ",type=" + num(type));
    maybeMutate(kSetRender);
}
int rec_RwError(int code, ...) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[kRwError];
    int ret = retInt(kRwError);
    logSink(kRwError, "code=" + num(code) +
                          ",ret=" + num(ret));
    maybeMutate(kRwError);
    return ret;
}
void rec_RwErrorSet(void* p) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kRwErrorSet];
    uint32_t a = 0, b = 0;
    if (p) {
        std::memcpy(&a, p, 4);
        std::memcpy(&b, (char*)p + 4, 4);
    }
    logSink(kRwErrorSet, "p=" + ptrTag(p) + ",a=" + num(a) +
                             ",b=" + num(b));
    maybeMutate(kRwErrorSet);
}
REC_INT0(PipelineOpenSink, kPipelineOpenSink)
REC_INT0(PipelineCloseSink, kPipelineCloseSink)
REC_VOID0(CheckThread, kCheckThread)
REC_VOID_U(GlUseProgram, kGlUseProgram)
REC_VOID_U(GlDeleteProgram, kGlDeleteProgram)
REC_VOID_U(GlDeleteShader, kGlDeleteShader)
void rec_GlGetShaderiv(uint32_t sh, uint32_t pname, int* outPtr) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kGlGetShaderiv];
    int v = retInt(kGlGetShaderiv);
    if (outPtr) *outPtr = v;
    logSink(kGlGetShaderiv, "sh=" + num(sh) +
                                ",pname=" + num(pname) +
                                ",val=" + num(v));
    maybeMutate(kGlGetShaderiv);
}
void rec_GlGetInfoLog(uint32_t sh, int maxLen, int* len,
                      char* log) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kGlGetInfoLog];
    const char* text = "INFO_LOG";
    if (log && maxLen > 0) {
        std::strncpy(log, text, (size_t)maxLen - 1);
        log[maxLen - 1] = 0;
    }
    if (len) *len = 8;
    logSink(kGlGetInfoLog, "sh=" + num(sh) +
                               ",max=" + num(maxLen) +
                               ",log=" + strTag(log));
    maybeMutate(kGlGetInfoLog);
}
void rec_DebugOut(const char* s) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kDebugOut];
    logSink(kDebugOut, "s=" + strTag(s));
    maybeMutate(kDebugOut);
}
char* rec_Strcpy(char* dst, const char* src) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return realStrcpy(dst, src);
    ++g_count[kStrcpy];
    realStrcpy(dst, src);
    logSink(kStrcpy, "dst=" + ptrTag(dst) +
                         ",src=" + strTag(src));
    maybeMutate(kStrcpy);
    return dst;
}
char* rec_Strncat(char* dst, const char* src, size_t n) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return realStrncat(dst, src, n);
    ++g_count[kStrncat];
    realStrncat(dst, src, n);
    logSink(kStrncat, "dst=" + ptrTag(dst) +
                          ",src=" + strTag(src) +
                          ",n=" + num((long long)n));
    maybeMutate(kStrncat);
    return dst;
}
REC_VOID_U(GlActiveTexture, kGlActiveTexture)
void rec_GlBindTexture(uint32_t target, uint32_t tex) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kGlBindTexture];
    logSink(kGlBindTexture, "target=" + num(target) +
                                ",tex=" + num(tex));
    maybeMutate(kGlBindTexture);
}
void rec_GlDeleteTextures(int n, const uint32_t* ids) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kGlDeleteTextures];
    logSink(kGlDeleteTextures,
            "n=" + num(n) + ",id=" +
                num(ids ? (long long)ids[0] : -1) +
                ",ids=" + ptrTag(ids));
    maybeMutate(kGlDeleteTextures);
}
uint32_t rec_GetTextureSize(uint32_t w, uint32_t h, int fmt) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[kGetTextureSize];
    uint32_t ret = (uint32_t)retInt(kGetTextureSize);
    logSink(kGetTextureSize, "w=" + num(w) + ",h=" + num(h) +
                                 ",fmt=" + num(fmt) +
                                 ",ret=" + num(ret));
    maybeMutate(kGetTextureSize);
    return ret;
}
void rec_PutResource(void* pool, uint32_t id, uint32_t size) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kPutResource];
    logSink(kPutResource, "pool=" + ptrTag(pool) +
                              ",id=" + num(id) +
                              ",size=" + num(size));
    maybeMutate(kPutResource);
}
int rec_BuildSource(uint32_t flags, const char** pixel,
                    const char** vertex) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[kBuildSource];
    int ret = retInt(kBuildSource);
    if (pixel) *pixel = (const char*)fab(g_side, 28);
    if (vertex) *vertex = (const char*)fab(g_side, 29);
    logSink(kBuildSource, "flags=" + num(flags) +
                              ",ret=" + num(ret));
    maybeMutate(kBuildSource);
    return ret;
}
uint32_t rec_HashString(const char* s) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[kHashString];
    uint32_t ret = (uint32_t)retInt(kHashString);
    logSink(kHashString, "s=" + strTag(s) +
                             ",ret=" + num(ret));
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
    char* ret = (char*)fab(g_side, 24) +
                (callIdx(kStrdup) & 7) * 0x80;
    realStrcpy(ret, s ? s : "");
    logSink(kStrdup, "s=" + strTag(s) +
                         ",ret=" + ptrTag(ret));
    maybeMutate(kStrdup);
    return ret;
}
void* rec_RQCreateShader(const char* p, const char* v,
                         uint32_t flags) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kRQCreateShader];
    void* ret = retPtr(kRQCreateShader);
    logSink(kRQCreateShader, "p=" + strTag(p) +
                                 ",v=" + strTag(v) +
                                 ",flags=" + num(flags) +
                                 ",ret=" + ptrTag(ret));
    maybeMutate(kRQCreateShader);
    return ret;
}
REC_VOID_P(RQDeleteShader, kRQDeleteShader)
REC_VOID_P(TextureDestroy, kTextureDestroy)
REC_VOID_P(Annihilate, kAnnihilate)
void* rec_PngRead(const char* file) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kPngRead];
    void* ret = retPtr(kPngRead);
    logSink(kPngRead, "file=" + strTag(file) +
                          ",ret=" + ptrTag(ret));
    maybeMutate(kPngRead);
    return ret;
}
int rec_ImageFindFormat(void* image, int type, int* a, int* b,
                        int* c, int* d) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[kImageFindFormat];
    int base = retInt(kImageFindFormat);
    if (a) *a = base;
    if (b) *b = base + 1;
    if (c) *c = base + 2;
    if (d) *d = base + 3;
    logSink(kImageFindFormat,
            "image=" + ptrTag(image) + ",type=" + num(type) +
                ",vals=" + num(base) + "," + num(base + 1) +
                "," + num(base + 2) + "," + num(base + 3));
    maybeMutate(kImageFindFormat);
    return 1;
}
void* rec_RasterCreate(int a, int b, int c, int d) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kRasterCreate];
    void* ret = retPtr(kRasterCreate);
    logSink(kRasterCreate, "a=" + num(a) + ",b=" + num(b) +
                               ",c=" + num(c) + ",d=" + num(d) +
                               ",ret=" + ptrTag(ret));
    maybeMutate(kRasterCreate);
    return ret;
}
void rec_RasterSetFromImage(void* r, void* image) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kRasterSetFromImage];
    logSink(kRasterSetFromImage, "r=" + ptrTag(r) +
                                     ",image=" + ptrTag(image));
    maybeMutate(kRasterSetFromImage);
}
REC_VOID_P(RasterDestroy, kRasterDestroy)
REC_PTR_P(TextureCreate, kTextureCreate)
void rec_TextureSetName(void* tex, const char* name) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kTextureSetName];
    logSink(kTextureSetName, "tex=" + ptrTag(tex) +
                                 ",name=" + strTag(name));
    maybeMutate(kTextureSetName);
}
REC_VOID_P(ImageDestroy, kImageDestroy)
void rec_TextureSetRaster(void* tex, void* raster) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kTextureSetRaster];
    logSink(kTextureSetRaster, "tex=" + ptrTag(tex) +
                                   ",raster=" + ptrTag(raster));
    maybeMutate(kTextureSetRaster);
}
REC_VOID_U(EmuEnable, kEmuEnable)
REC_VOID_U(EmuDisable, kEmuDisable)
uint32_t rec_EmuIsEnabled(uint32_t cap) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[kEmuIsEnabled];
    uint32_t ret = (uint32_t)retInt(kEmuIsEnabled);
    logSink(kEmuIsEnabled, "cap=" + num(cap) +
                               ",ret=" + num(ret));
    maybeMutate(kEmuIsEnabled);
    return ret;
}
void rec_EmuLightModelfv(uint32_t pname, const float* p) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kEmuLightModelfv];
    logSink(kEmuLightModelfv, "pname=" + num(pname) +
                                  ",p=" + ptrTag(p) +
                                  ",vals=" + floatsTag(p, 4));
    maybeMutate(kEmuLightModelfv);
}
void rec_EmuLightfv(uint32_t light, uint32_t pname,
                    const float* p) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kEmuLightfv];
    // GL_SPOT_DIRECTION (4612) vec3; komponen ke-4 stack
    // tak terinisialisasi beda antar sisi (batch63).
    logSink(kEmuLightfv, "light=" + num(light) +
                             ",pname=" + num(pname) +
                             ",p=" + ptrTag(p) +
                             ",vals=" +
                             floatsTag(p, pname == 4612 ? 3 : 4));
    maybeMutate(kEmuLightfv);
}
void rec_EmuLightf(uint32_t light, uint32_t pname, float v) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kEmuLightf];
    logSink(kEmuLightf, "light=" + num(light) +
                            ",pname=" + num(pname) +
                            ",v=" + fhex(v));
    maybeMutate(kEmuLightf);
}
void rec_EmuMaterialfv(uint32_t face, uint32_t pname,
                       const float* p) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kEmuMaterialfv];
    logSink(kEmuMaterialfv, "face=" + num(face) +
                                ",pname=" + num(pname) +
                                ",p=" + ptrTag(p) +
                                ",vals=" + floatsTag(p, 4));
    maybeMutate(kEmuMaterialfv);
}
void rec_EmuColorMaterial(uint32_t face, uint32_t mode) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kEmuColorMaterial];
    logSink(kEmuColorMaterial, "face=" + num(face) +
                                   ",mode=" + num(mode));
    maybeMutate(kEmuColorMaterial);
}
REC_PTR_P(FrameGetLTM, kFrameGetLTM)
float rec_ConeAngle(void* light) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[kConeAngle];
    float ret = g_pre.retFloat[kConeAngle][callIdx(kConeAngle)];
    logSink(kConeAngle, "light=" + ptrTag(light) +
                            ",ret=" + fhex(ret));
    maybeMutate(kConeAngle);
    return ret;
}
int rec_Im2DCb(int type, void* verts, int numVerts,
               const uint16_t* indices, int numIndices) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[kIm2DCb];
    std::string idx = "(";
    for (int i = 0; i < numIndices && i < 8; ++i) {
        if (i) idx += ",";
        idx += num(indices ? indices[i] : 0);
    }
    idx += ")";
    logSink(kIm2DCb, "type=" + num(type) +
                         ",verts=" + ptrTag(verts) +
                         ",numVerts=" + num(numVerts) +
                         ",indices=" + idx +
                         ",numIndices=" + num(numIndices));
    maybeMutate(kIm2DCb);
    return 1;
}
REC_VOID_U(MatrixMode, kMatrixMode)
REC_VOID0(PushMatrix, kPushMatrix)
REC_VOID0(LoadIdentity, kLoadIdentity)
void rec_Scalef(float x, float y, float z) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kScalef];
    logSink(kScalef, "x=" + fhex(x) + ",y=" + fhex(y) +
                         ",z=" + fhex(z));
    maybeMutate(kScalef);
}
void rec_Scaled(double x, double y, double z) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kScaled];
    logSink(kScaled, "x=" + dhex(x) + ",y=" + dhex(y) +
                         ",z=" + dhex(z));
    maybeMutate(kScaled);
}
void rec_Translated(double x, double y, double z) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kTranslated];
    logSink(kTranslated, "x=" + dhex(x) + ",y=" + dhex(y) +
                             ",z=" + dhex(z));
    maybeMutate(kTranslated);
}
void* rec_HeapCreate(uint32_t size) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kHeapCreate];
    void* ret = retPtr(kHeapCreate);
    logSink(kHeapCreate, "size=" + num(size) +
                             ",ret=" + ptrTag(ret));
    maybeMutate(kHeapCreate);
    return ret;
}
void* rec_FreeListCreate(int a, int b, int c, int d, void* p) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kFreeListCreate];
    void* ret = retPtr(kFreeListCreate);
    logSink(kFreeListCreate, "a=" + num(a) + ",b=" + num(b) +
                                 ",c=" + num(c) + ",d=" + num(d) +
                                 ",p=" + ptrTag(p) +
                                 ",ret=" + ptrTag(ret));
    maybeMutate(kFreeListCreate);
    return ret;
}
REC_VOID_P(SetDefaultVector, kSetDefaultVector)
REC_VOID_P(HeapDestroy, kHeapDestroy)
REC_VOID_P(HeapReset, kHeapReset)
REC_VOID_P(PacketDestroy, kPacketDestroy)
void rec_CRGABCtor(void* self, uint8_t r, uint8_t g, uint8_t b,
                   uint8_t a) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kCRGBACtor];
    unsigned char* p = reinterpret_cast<unsigned char*>(self);
    p[0] = r; p[1] = g; p[2] = b; p[3] = a;
    logSink(kCRGBACtor, "this=" + ptrTag(self) +
                            ",r=" + num(r) + ",g=" + num(g) +
                            ",b=" + num(b) + ",a=" + num(a));
    maybeMutate(kCRGBACtor);
}
int rec_RenderStateGet(int state, void* outPtr) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[kRenderStateGet];
    int ret = retInt(kRenderStateGet);
    int v = g_pre.retInt[kRenderStateGet]
                        [(callIdx(kRenderStateGet) + 1) & 15];
    if (outPtr) {
        if (state == 1)
            *reinterpret_cast<void**>(outPtr) =
                retPtr(kRenderStateGet);
        else
            *reinterpret_cast<int*>(outPtr) = v;
    }
    logSink(kRenderStateGet,
            "state=" + num(state) + ",out=" + ptrTag(outPtr) +
                ",val=" + num(v) + ",ret=" + num(ret));
    maybeMutate(kRenderStateGet);
    return ret;
}
REC_VOID0(BindActive, kBindActive)
void rec_GlDrawArrays(uint32_t mode, int first, int count) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kGlDrawArrays];
    logSink(kGlDrawArrays, "mode=" + num(mode) +
                               ",first=" + num(first) +
                               ",count=" + num(count));
    maybeMutate(kGlDrawArrays);
}
void rec_GlDrawElements(uint32_t mode, int count, uint32_t type,
                        const void* indices) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kGlDrawElements];
    logSink(kGlDrawElements, "mode=" + num(mode) +
                                 ",count=" + num(count) +
                                 ",type=" + num(type) +
                                 ",indices=" + ptrTag(indices));
    maybeMutate(kGlDrawElements);
}
void rec_AttribPointer(uint32_t index, int size, uint32_t type,
                       bool normalized, int stride,
                       const void* ptr) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kAttribPointer];
    logSink(kAttribPointer, "index=" + num(index) +
                                ",size=" + num(size) +
                                ",type=" + num(type) +
                                ",norm=" + num(normalized ? 1 : 0) +
                                ",stride=" + num(stride) +
                                ",ptr=" + ptrTag(ptr));
    maybeMutate(kAttribPointer);
}
REC_VOID_U(DisableAttrib, kDisableAttrib)
REC_VOID_U(EnableAttrib, kEnableAttrib)
int rec_Memcmp(const void* a, const void* b, size_t n) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return realMemcmp(a, b, n);
    ++g_count[kMemcmp];
    int ret = realMemcmp(a, b, n);
    logSink(kMemcmp, "a=" + ptrTag(a) + ",b=" + ptrTag(b) +
                         ",n=" + num((long long)n) +
                         ",ret=" + num(ret));
    maybeMutate(kMemcmp);
    return ret;
}
void* rec_Memcpy(void* dst, const void* src, size_t n) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return realMemcpy(dst, src, n);
    ++g_count[kMemcpy];
    realMemcpy(dst, src, n);
    logSink(kMemcpy, "dst=" + ptrTag(dst) +
                         ",src=" + ptrTag(src) +
                         ",n=" + num((long long)n));
    maybeMutate(kMemcpy);
    return dst;
}
#define REC_UNIFORM(name, sink, nfloat)                            \
    void rec_##name(int loc, int count, const float* p) {          \
        bool active_ = recActive(); RecGuard guard_; if (!active_) return;                                  \
        ++g_count[sink];                                           \
        logSink(sink, "loc=" + num(loc) +                          \
                          ",count=" + num(count) +                 \
                          ",p=" + ptrTag(p) +                      \
                          ",vals=" +                               \
                          floatsTag(p, (nfloat) *                  \
                                           (count > 0 ? count : 1))); \
        maybeMutate(sink);                                         \
    }
REC_UNIFORM(Uniform1, kUniform1, 1)
REC_UNIFORM(Uniform2, kUniform2, 2)
REC_UNIFORM(Uniform3, kUniform3, 3)
REC_UNIFORM(Uniform4, kUniform4, 4)
#define REC_UNIFORM_MAT(name, sink, nfloat)                        \
    void rec_##name(int loc, int count, bool transpose,            \
                    const float* p) {                              \
        bool active_ = recActive(); RecGuard guard_; if (!active_) return;                                  \
        ++g_count[sink];                                           \
        logSink(sink, "loc=" + num(loc) +                          \
                          ",count=" + num(count) +                 \
                          ",transpose=" +                          \
                          num(transpose ? 1 : 0) +                 \
                          ",p=" + ptrTag(p) +                      \
                          ",vals=" + floatsTag(p, nfloat));        \
        maybeMutate(sink);                                         \
    }
REC_UNIFORM_MAT(UniformMat3, kUniformMat3, 9)
REC_UNIFORM_MAT(UniformMat4, kUniformMat4, 16)
void rec_VertexAttrib4(uint32_t index, const float* p) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kVertexAttrib4];
    logSink(kVertexAttrib4, "index=" + num(index) +
                                ",p=" + ptrTag(p) +
                                ",vals=" + floatsTag(p, 4));
    maybeMutate(kVertexAttrib4);
}
void rec_GlGenTextures(int n, uint32_t* ids) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kGlGenTextures];
    uint32_t id = (uint32_t)retInt(kGlGenTextures);
    if (ids && n > 0) ids[0] = id;
    logSink(kGlGenTextures, "n=" + num(n) +
                                ",ids=" + ptrTag(ids) +
                                ",id=" + num(id));
    maybeMutate(kGlGenTextures);
}
void rec_TexParameteri(uint32_t target, uint32_t pname, int v) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kTexParameteri];
    logSink(kTexParameteri, "target=" + num(target) +
                                ",pname=" + num(pname) +
                                ",v=" + num(v));
    maybeMutate(kTexParameteri);
}
void rec_TexParameterf(uint32_t target, uint32_t pname, float v) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kTexParameterf];
    logSink(kTexParameterf, "target=" + num(target) +
                                ",pname=" + num(pname) +
                                ",v=" + fhex(v));
    maybeMutate(kTexParameterf);
}
void rec_SetActiveUnit(int unit) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kSetActiveUnit];
    logSink(kSetActiveUnit, "unit=" + num(unit));
    maybeMutate(kSetActiveUnit);
}
void rec_LightsEnable(int enable) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kLightsEnable];
    logSink(kLightsEnable, "enable=" + num(enable));
    maybeMutate(kLightsEnable);
}
int rec_LightsGlobal(uint32_t flags) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[kLightsGlobal];
    int ret = retInt(kLightsGlobal);
    logSink(kLightsGlobal, "flags=" + num(flags) +
                               ",ret=" + num(ret));
    maybeMutate(kLightsGlobal);
    return ret;
}
int rec_LightsLocal(void* light) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[kLightsLocal];
    int ret = retInt(kLightsLocal);
    logSink(kLightsLocal, "light=" + ptrTag(light) +
                              ",ret=" + num(ret));
    maybeMutate(kLightsLocal);
    return ret;
}
REC_PTR_P(AtomicSphere, kAtomicSphere)
void rec_VirtSelect(void* self, int unit) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kVirtSelect];
    logSink(kVirtSelect, "this=" + ptrTag(self) +
                             ",unit=" + num(unit));
    maybeMutate(kVirtSelect);
}
int rec_NodeBody(void* node, void* param) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[kNodeBody];
    int ret = retInt(kNodeBody);
    logSink(kNodeBody, "node=" + ptrTag(node) +
                           ",param=" + ptrTag(param) +
                           ",ret=" + num(ret));
    maybeMutate(kNodeBody);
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
REC_VOID_P(EngineFree, kEngineFree)
void* g_vt[32] = {};
void initVtable() {
    for (int i = 0; i < 32; ++i)
        g_vt[i] = reinterpret_cast<void*>(&rec_VirtSelect);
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

bool setup(dt::Ctx& c, Sides& s, SavedGlobals& saved,
           const CDesc* claims, int nClaim,
           const GDesc* gdesc, int nGlob, const SDesc* sdesc,
           int nSink, const char* what) {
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
    c.check(ok, stage(3));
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
    c.check(ok, stage(4));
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
            {"memcpy", (void*)&rec_MemcpyChk}};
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
    c.check(ok, stage(5));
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
        fAt<void*>(side, i, 8) = fab(side, 23);
    }
    std::strcpy((char*)fab(side, 28), "pixel {a;b;}");
    std::strcpy((char*)fab(side, 29), "vertex {c;d;}");
    std::strcpy((char*)fab(side, 30), "file.cpp");
    std::strcpy((char*)fab(side, 31), "slow path");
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

// Batch65: fault guard invokeClaim saja tidak menangkap
// crash di luar claim (seed/script/recorder mutasi/
// teardown antar-claim; brw_es2shader/es2texture crash
// agregat batch64 tanpa FAULT). Guard tingkat script
// membungkus seluruh fn(side): fault di luar claim jadi
// baris FAULT script=... (script wajib fail), sisi
// berikutnya tetap jalan untuk diag. invokeClaim
// bersarang di depth berikutnya seperti sebelumnya.
template <typename Fn>
void runGuarded(const char* what, Fn&& fn) {
    std::fprintf(stderr, "b65crumb script=%s side=%d\n", what,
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
        // Batch66: seedAll ikut di dalam guard; crash ES2
        // batch65 tetap agregat walau script ter-guard,
        // jadi seed/setup-adjacent harus terdiag juga.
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

// Helper seed/panggilan ringkas.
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

// ---------------------------------------------------------- cases
void runRenderState(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_Z10ResetBlendv", 0x2406E8},
        {"_Z38_rwOpenGLInvalidateRStateCachedTexturev",
         0x240484},
        {"_Z23RwOpenGLSetStencilClearj", 0x241658},
        {"_Z25_rwOpenGLRenderStateClosev", 0x2403E4},
        {"_Z23_rwOpenGLGetRenderState13RwRenderStatePv",
         0x240E68}};
    static const GDesc gd[] = {
        {"_ZL11RenderState", 0x890120, 0x80,
         "rev__ZL11RenderState", true, 0, 0},
        {"dgGGlobals", 0x8900F8, 0x10, "rev_dgGGlobals",
         false, 0, 0}};
    static const SDesc sd[] = {
        {"_Z18emu_glClearStencili",
         (void*)&rec_ClearStencil, 0x24EB20}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, claims, 5, gd, 2, sd, 1,
               "brw renderstate setup"))
        return;
    auto seed = [](int side) {
        zeroGlob(side, 0);
        zeroGlob(side, 1);
        putGlobVal<int>(side, 0, 0x00, 3);
        putGlobVal<uint8_t>(side, 0, 0x04, 1);
        putGlobFab(side, 0, 0x08, 1);
        putGlobFab(side, 0, 0x10, 2);
        putGlobFab(side, 0, 0x18, 3);
        putGlobFab(side, 0, 0x20, 4);
        // Array isi: texRaster[1]=F7, filter/address
        // dibaca GetRenderState sebagai array int.
        putVal<void*>(side, 1, 8, fab(side, 7));
        putVal<int>(side, 2, 4, 2);
        putVal<int>(side, 3, 4, 5);
        putVal<int>(side, 4, 4, 5);
        putGlobVal<int>(side, 0, 0x28, 1);
        putGlobVal<int>(side, 0, 0x2C, 1);
        putGlobVal<int>(side, 0, 0x30, 0);
        putGlobVal<int>(side, 0, 0x34, 9);
        putGlobVal<int>(side, 0, 0x38, 8);
        putGlobVal<int>(side, 0, 0x3C, 1);
        putGlobVal<int>(side, 0, 0x40, 1);
        putGlobVal<uint32_t>(side, 0, 0x44, 0x11223344);
        putGlobVal<int>(side, 0, 0x48, 2);
        putGlobVal<int>(side, 0, 0x78, 17);
        putGlobVal<int>(side, 0, 0x7C, 2);
        putGlobFab(side, 1, 8, 5);
        putVal<void*>(side, 5, 8,
                      reinterpret_cast<void*>(&rec_RwFree));
    };
    script(c,
           {"call ResetBlend", "call Invalidate",
            "call SetStencilClear same=17",
            "emu_glClearStencil[sink](a=23,",
            "call GetRenderState state=1",
            "call GetRenderState state=21",
            "rwfree[sink](p=F1+0x0,", "rwfree[sink](p=F4+0x0,",
            "state emu_glClearStencil=1 rwfree=4 "},
           {"asing"}, "brw renderstate dasar", [&](int side) {
               seed(side);
               invokeClaim(0, [](void* fn) {
                   reinterpret_cast<void (*)()>(fn)();
                   out("call ResetBlend " + snap());
               });
               invokeClaim(1, [](void* fn) {
                   reinterpret_cast<void (*)()>(fn)();
                   out("call Invalidate " + snap());
               });
               // Pulihkan texRaster[1] untuk Get state 1.
               putVal<void*>(side, 1, 8, fab(side, 7));
               invokeClaim(2, [](void* fn) {
                   reinterpret_cast<void (*)(uint32_t)>(fn)(17);
                   out("call SetStencilClear same=17 " + snap());
               });
               invokeClaim(2, [](void* fn) {
                   reinterpret_cast<void (*)(uint32_t)>(fn)(23);
                   out("call SetStencilClear new=23 " + snap());
               });
               for (int state = 0; state <= 21; ++state) {
                   putVal<uint64_t>(side, 6, 0, 0xA5A5A5A5ull);
                   int ret = 0;
                   invokeClaim(4, [&](void* fn) {
                       ret = reinterpret_cast<int (*)(int, void*)>(
                           fn)(state, fab(side, 6));
                   });
                   out("call GetRenderState state=" + num(state) +
                       " ret=" + num(ret) + " out=" +
                       ptrTag(fAt<void*>(side, 6, 0)) + " " +
                       snap());
               }
               invokeClaim(3, [](void* fn) {
                   reinterpret_cast<void (*)()>(fn)();
                   out("call RenderStateClose " + snap());
               });
               invokeClaim(3, [](void* fn) {
                   reinterpret_cast<void (*)()>(fn)();
                   out("call RenderStateClose again " + snap());
               });
               dumpState();
           });
    script(c,
           {"mutasi(mode=1)", "call ResetBlend reentrant",
            "emu_glClearStencil[sink](a=31,"},
           {"asing"}, "brw renderstate mutasi", [&](int side) {
               seed(side);
               setMutate(kClearStencil, 1, 1, [](int) {
                   invokeClaim(0, [](void* fn) {
                       reinterpret_cast<void (*)()>(fn)();
                       out("call ResetBlend reentrant " + snap());
                   });
               });
               invokeClaim(2, [](void* fn) {
                   reinterpret_cast<void (*)(uint32_t)>(fn)(31);
                   out("call SetStencilClear mutasi " + snap());
               });
               dumpState();
           });
}

void runBaIntoGl(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_Z18RwRasterSetKeepCPUb", 0x23FD20},
        {"_Z24_rwOpenGLCameraEndUpdatePvS_i", 0x23F008},
        {"_Z24_rwOpenGLRasterSubRasterPvS_i", 0x23FF90},
        {"_Z22_rwOpenGLRasterDestroyPvS_i", 0x23FEB4}};
    static const GDesc gd[] = {
        {"keepingCPU", 0x890118, 1, "rev_keepingCPU", false,
         0, 0},
        {"oldTarget", 0x890110, 8, "rev_oldTarget", false, 0,
         0},
        {"dgGGlobals", 0x8900F8, 0x10, "rev_dgGGlobals",
         false, 0, 0},
        {"RasterExtOffset", 0x890108, 4, "rev_RasterExtOffset",
         false, 0, 0}};
    static const SDesc sd[] = {
        {"_ZN14RQRenderTarget6SelectEPS_b",
         (void*)&rec_RTSelect, 0x266024},
        {"_Z12RwRasterLockP8RwRasterhi",
         (void*)&rec_RasterLock, 0x272F18},
        {"_Z14RwRasterUnlockP8RwRaster",
         (void*)&rec_RasterUnlock, 0x272954},
        {"_Z23_rwOpenGLGetRenderState13RwRenderStatePv",
         (void*)&rec_GetRenderState, 0x240E68},
        {"_Z23_rwOpenGLSetRenderState13RwRenderStatePv",
         (void*)&rec_SetRenderState, 0x2406FC},
        {"_ZN14RQRenderTarget6DeleteEPS_",
         (void*)&rec_RTDelete, 0x266250},
        {"_ZN9RQTexture6DeleteEPS_", (void*)&rec_TexDelete,
         0x265564}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, claims, 4, gd, 4, sd, 7,
               "brw baintogl setup"))
        return;
    auto seed = [](int side) {
        zeroGlob(side, 0);
        putGlobFab(side, 1, 0, 9);
        zeroGlob(side, 2);
        putGlobFab(side, 2, 0, 8);
        putGlobFab(side, 2, 8, 5);
        putVal<void*>(side, 5, 8,
                      reinterpret_cast<void*>(&rec_RwFree));
        putGlobVal<int>(side, 3, 0, 0x80);
        // Raster F1, parent F6, ext di F1+0x80.
        zeroFab(side, 1, 0x200);
        putFab(side, 1, 0, 1);
        putFab(side, 1, 8, 2);
        putFab(side, 1, 0x10, 3);
        putVal<int>(side, 1, 0x18, 64);
        putVal<int>(side, 1, 0x1C, 32);
        putVal<int>(side, 1, 0x20, 16);
        putVal<int>(side, 1, 0x24, 128);
        putVal<uint8_t>(side, 1, 0x2C, 0);
        putVal<uint16_t>(side, 1, 0x2E, 4);
        putFab(side, 1, 0x80, 4);
        putFab(side, 1, 0xA0, 7);
        zeroFab(side, 6, 0x100);
        putVal<int>(side, 6, 0x20, 24);
        putVal<int>(side, 6, 0x24, 256);
        putVal<uint8_t>(side, 6, 0x2C, 0);
        putVal<uint16_t>(side, 6, 0x2E, 6);
    };
    script(c,
           {"call KeepCPU true", "RTSelect[sink](p=F9+0x0,b=0,",
            "RwRasterLock[sink](p=F1+0x0,a=0,b=1,",
            "_rwOpenGLSetRenderState[sink](state=1,value=NULL,",
            "RQTextureDelete[sink](p=F4+0x0,",
            "RTDelete[sink](p=F7+0x0,"},
           {"asing"}, "brw baintogl dasar", [&](int side) {
               seed(side);
               g_pre.retTag[kGetRenderState][0] = 1;
               invokeClaim(0, [](void* fn) {
                   reinterpret_cast<void (*)(bool)>(fn)(true);
                   out("call KeepCPU true " + snap());
               });
               invokeClaim(0, [](void* fn) {
                   reinterpret_cast<void (*)(bool)>(fn)(false);
                   out("call KeepCPU false " + snap());
               });
               int ret = 0;
               invokeClaim(1, [&](void* fn) {
                   ret = reinterpret_cast<int (*)(void*, void*,
                                                  int)>(
                       fn)(nullptr, fab(side, 8), 0);
               });
               out("call CameraEndUpdate ret=" + num(ret) + " " +
                   snap());
               invokeClaim(2, [&](void* fn) {
                   ret = reinterpret_cast<int (*)(void*, void*,
                                                  int)>(
                       fn)(fab(side, 1), fab(side, 6), 0);
               });
               out("call RasterSubRaster ctype0 ret=" + num(ret) +
                   " " + snap());
               putVal<uint8_t>(side, 6, 0x2C, 5);
               invokeClaim(2, [&](void* fn) {
                   ret = reinterpret_cast<int (*)(void*, void*,
                                                  int)>(
                       fn)(fab(side, 1), fab(side, 6), 0);
               });
               out("call RasterSubRaster ctype5 ret=" + num(ret) +
                   " " + snap());
               putVal<uint8_t>(side, 1, 0x2C, 0);
               invokeClaim(3, [&](void* fn) {
                   ret = reinterpret_cast<int (*)(void*, void*,
                                                  int)>(
                       fn)(nullptr, fab(side, 1), 0);
               });
               out("call RasterDestroy tex ret=" + num(ret) +
                   " " + snap());
               seed(side);
               g_pre.retTag[kGetRenderState][0] = 10;
               putVal<uint8_t>(side, 1, 0x2C, 5);
               putFab(side, 1, 0, 6);
               invokeClaim(3, [&](void* fn) {
                   ret = reinterpret_cast<int (*)(void*, void*,
                                                  int)>(
                       fn)(nullptr, fab(side, 1), 0);
               });
               out("call RasterDestroy rt ret=" + num(ret) + " " +
                   snap());
               dumpState();
           });
    script(c,
           {"mutasi(mode=1)", "call KeepCPU reentrant",
            "RTSelect[sink](p=F9+0x0,b=0,"},
           {"asing"}, "brw baintogl mutasi", [&](int side) {
               seed(side);
               setMutate(kRTSelect, 1, 1, [](int) {
                   invokeClaim(0, [](void* fn) {
                       reinterpret_cast<void (*)(bool)>(fn)(true);
                       out("call KeepCPU reentrant " + snap());
                   });
               });
               invokeClaim(1, [&](void* fn) {
                   int ret = reinterpret_cast<int (*)(
                       void*, void*, int)>(fn)(nullptr,
                                               fab(side, 8), 0);
                   out("call CameraEndUpdate mutasi ret=" +
                       num(ret) + " " + snap());
               });
               dumpState();
           });
}

void runEmuTarget(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_Z23emu_SetAltTargetTexturev", 0x24EE38},
        {"_Z26emu_SetShadowTargetTexturev", 0x24EE58},
        {"_Z19emu_SetAltRTGradingRK8RQVectorS1_S1_",
         0x24FCA8}};
    static const GDesc gd[] = {
        {"backTarget", 0x891018, 8, "rev_backTarget", false,
         0, 0},
        {"shadowTarget", 0x891028, 8, "rev_shadowTarget",
         false, 0, 0},
        {"usingGrading", 0x891040, 1, "rev_usingGrading",
         false, 0, 0},
        {"_ZL8redGrade", 0x852164, 16, "rev__ZL8redGrade",
         true, 0, 0},
        {"_ZL10greenGrade", 0x852174, 16,
         "rev__ZL10greenGrade", true, 0, 0},
        {"_ZL9blueGrade", 0x852184, 16, "rev__ZL9blueGrade",
         true, 0, 0}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, claims, 3, gd, 6, nullptr, 0,
               "brw emu target setup"))
        return;
    auto seed = [](int side) {
        putGlobFab(side, 0, 0, 1);
        putGlobFab(side, 1, 0, 2);
        zeroGlob(side, 2);
        for (int i = 3; i < 6; ++i) zeroGlob(side, i);
        putFab(side, 1, 0, 4);
        putFab(side, 2, 0, 5);
        putFab(side, 4, 0, 6);
        putFab(side, 5, 0, 7);
        putVal<void*>(side, 6, 0x30,
                      reinterpret_cast<void*>(&rec_VirtSelect));
        putVal<void*>(side, 7, 0x30,
                      reinterpret_cast<void*>(&rec_VirtSelect));
        float vals[3][4] = {{1, 2, 3, 4},
                            {5, 6, 7, 8},
                            {9, 10, 11, 12}};
        for (int i = 0; i < 3; ++i)
            std::memcpy(fab(side, 10 + i), vals[i], 16);
    };
    script(c,
           {"VirtSelect[sink](this=F4+0x0,unit=0,",
            "VirtSelect[sink](this=F5+0x0,unit=0,",
            "call SetAltRTGrading", "state VirtSelect=2 "},
           {"asing"}, "brw emu target dasar", [&](int side) {
               seed(side);
               invokeClaim(0, [](void* fn) {
                   reinterpret_cast<void (*)()>(fn)();
                   out("call SetAltTargetTexture " + snap());
               });
               invokeClaim(1, [](void* fn) {
                   reinterpret_cast<void (*)()>(fn)();
                   out("call SetShadowTargetTexture " + snap());
               });
               invokeClaim(2, [&](void* fn) {
                   reinterpret_cast<void (*)(const void*,
                                             const void*,
                                             const void*)>(
                       fn)(fab(side, 10), fab(side, 11),
                           fab(side, 12));
                   out("call SetAltRTGrading " + snap());
               });
               dumpState();
           });
    script(c,
           {"mutasi(mode=1)", "call SetAltRTGrading reentrant"},
           {"asing"}, "brw emu target mutasi", [&](int side) {
               seed(side);
               setMutate(kVirtSelect, 1, 1, [&](int) {
                   invokeClaim(2, [&](void* fn) {
                       reinterpret_cast<void (*)(const void*,
                                                 const void*,
                                                 const void*)>(
                           fn)(fab(side, 10), fab(side, 11),
                               fab(side, 12));
                       out("call SetAltRTGrading reentrant " +
                           snap());
                   });
               });
               invokeClaim(0, [](void* fn) {
                   reinterpret_cast<void (*)()>(fn)();
                   out("call SetAltTargetTexture mutasi " +
                       snap());
               });
               dumpState();
           });
}

void runMisc(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_Z12emu_Shutdownv", 0x252D08},
        {"_Z18PerformanceWarningPKciS0_", 0x250D84},
        {"_Z22emu_CustomShaderCreatePKcS0_", 0x248000},
        {"_Z22emu_CustomShaderDeletePv", 0x248044}};
    static const SDesc sd[] = {
        {"_Z19emu_ShutdownShadersv",
         (void*)&rec_ShutdownShaders, 0x254798},
        {"_Z27emu_ShutdownAltRenderTargetv",
         (void*)&rec_ShutdownAlt, 0x24FE30},
        {"_Z15emu_ShutdownImmv", (void*)&rec_ShutdownImm,
         0x24CD5C},
        {"printf", (void*)&rec_Printf, 0},
        {"_Znwm", (void*)&rec_OpNew, 0},
        {"_ZN9EmuShaderC1EPKcS1_",
         (void*)&rec_EmuShaderCtor, 0x253EEC},
        {"_ZN9EmuShaderD1Ev", (void*)&rec_EmuShaderDtor,
         0x253F4C},
        {"_ZdlPv", (void*)&rec_OpDelete, 0}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, claims, 4, nullptr, 0, sd, 8,
               "brw misc setup"))
        return;
    script(c,
           {"emu_ShutdownShaders[sink](",
            "emu_ShutdownAltRenderTarget[sink](",
            "emu_ShutdownImm[sink](",
            "printf[sink](fmt=\"%s(%d): PERF WARNING: %s?\"",
            "opNew[sink](n=32,ret=F7+0x0,",
            "EmuShaderC1[sink](this=F7+0x0,",
            "EmuShaderD1[sink](p=F7+0x0,",
            "opDelete[sink](p=F7+0x0,"},
           {"asing"}, "brw misc dasar", [&](int side) {
               g_pre.retTag[kOpNew][0] = 7;
               invokeClaim(0, [](void* fn) {
                   reinterpret_cast<void (*)()>(fn)();
                   out("call emu_Shutdown " + snap());
               });
               invokeClaim(1, [&](void* fn) {
                   reinterpret_cast<void (*)(const char*, int,
                                             const char*)>(
                       fn)((const char*)fab(side, 30), 42,
                           (const char*)fab(side, 31));
                   out("call PerformanceWarning " + snap());
               });
               void* ret = nullptr;
               invokeClaim(2, [&](void* fn) {
                   ret = reinterpret_cast<void* (*)(const char*,
                                                    const char*)>(
                       fn)((const char*)fab(side, 28),
                          (const char*)fab(side, 29));
               });
               out("call CustomShaderCreate ret=" + ptrTag(ret) +
                   " " + snap());
               invokeClaim(3, [](void* fn) {
                   reinterpret_cast<void (*)(void*)>(fn)(nullptr);
                   out("call CustomShaderDelete null " + snap());
               });
               invokeClaim(3, [&](void* fn) {
                   reinterpret_cast<void (*)(void*)>(fn)(
                       fab(side, 7));
                   out("call CustomShaderDelete ret " + snap());
               });
               dumpState();
           });
    script(c,
           {"mutasi(mode=1)", "call PerformanceWarning reentrant"},
           {"asing"}, "brw misc mutasi", [&](int side) {
               setMutate(kShutdownShaders, 1, 1, [&](int) {
                   invokeClaim(1, [&](void* fn) {
                       reinterpret_cast<void (*)(const char*, int,
                                                 const char*)>(
                           fn)((const char*)fab(side, 30), 7,
                               (const char*)fab(side, 31));
                       out("call PerformanceWarning reentrant " +
                           snap());
                   });
               });
               invokeClaim(0, [](void* fn) {
                   reinterpret_cast<void (*)()>(fn)();
                   out("call emu_Shutdown mutasi " + snap());
               });
               dumpState();
           });
}

void runIm3D(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_Z38_rwIm3DCreatePlatformTransformPipelinePP10RxPipeline",
         0x276908},
        {"_Z36_rwIm3DCreatePlatformRenderPipelinesP21rwIm3DRenderPipelines",
         0x276990},
        {"_Z39_rwIm3DDestroyPlatformTransformPipelinePP10RxPipeline",
         0x276A5C},
        {"_Z37_rwIm3DDestroyPlatformRenderPipelinesP21rwIm3DRenderPipelines",
         0x276A90}};
    static const SDesc sd[] = {
        {"_Z16RxPipelineCreatev", (void*)&rec_PipelineCreate,
         0x277E30},
        {"_Z14RxPipelineLockP10RxPipeline",
         (void*)&rec_PipelineLock, 0x278F50},
        {"_Z18_rxPipelineDestroyP10RxPipeline",
         (void*)&rec_PipelineDestroy, 0x277EAC},
        {"_Z36RxNodeDefinitionGetOpenGLImmInstancev",
         (void*)&rec_NodeDefImm, 0x276B00},
        {"_Z38RxNodeDefinitionGetOpenGLSubmitNoLightv",
         (void*)&rec_NodeDefSubmit, 0x276B20},
        {"_Z23RxLockedPipeAddFragmentP10RxPipelinePjP16RxNodeDefinitionz",
         (void*)&rec_AddFragment, 0x279510},
        {"_Z18RxLockedPipeUnlockP10RxPipeline",
         (void*)&rec_Unlock, 0x27871C},
        {"_Z26RwIm3DSetTransformPipelineP10RxPipeline",
         (void*)&rec_SetTransform, 0x276478},
        {"_Z23RwIm3DSetRenderPipelineP10RxPipeline15RwPrimitiveType",
         (void*)&rec_SetRender, 0x2764B0}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, claims, 4, nullptr, 0, sd, 9,
               "brw im3d setup"))
        return;
    auto presets = [](int createTag, int lockTag, int unlockTag) {
        // Batch64: preset semua indeks; callIdx kumulatif
        // antar entry membuat CreateRender kedua membaca
        // retTag[1] default F20, bukan F3 (model hilang).
        for (int i = 0; i < 16; ++i) {
            g_pre.retTag[kPipelineCreate][i] = createTag;
            g_pre.retTag[kPipelineLock][i] = lockTag;
            g_pre.retTag[kAddFragment][i] = lockTag;
            g_pre.retTag[kUnlock][i] = unlockTag;
            g_pre.retTag[kNodeDefImm][i] = 4;
            g_pre.retTag[kNodeDefSubmit][i] = 5;
        }
    };
    script(c,
           {"RxPipelineCreate[sink](ret=F1+0x0,",
            "RxLockedPipeAddFragment[sink](a=F2+0x0,b=NULL,c=F4+0x0,d=NULL,ret=F2+0x0,",
            "RwIm3DSetTransformPipeline[sink](p=F3+0x0,",
            "RwIm3DSetRenderPipeline[sink](p=F3+0x0,type=3,",
            "RwIm3DSetRenderPipeline[sink](p=F3+0x0,type=5,",
            "RwIm3DSetRenderPipeline[sink](p=F3+0x0,type=4,",
            "RwIm3DSetRenderPipeline[sink](p=F3+0x0,type=1,",
            "RwIm3DSetRenderPipeline[sink](p=F3+0x0,type=2,",
            "call CreateTransform unlockfail ret=0",
            "call DestroyRender"},
           {"asing"}, "brw im3d dasar", [&](int side) {
               int ret = 0;
               presets(1, 2, 3);
               putVal<void*>(side, 6, 0, fab(side, 10));
               invokeClaim(0, [&](void* fn) {
                   ret = reinterpret_cast<int (*)(void**)>(fn)(
                       reinterpret_cast<void**>(fab(side, 6)));
               });
               out("call CreateTransform ret=" + num(ret) + " " +
                   snap());
               presets(1, 2, 3);
               for (int i = 0; i < 6; ++i)
                   putVal<void*>(side, 7, i * 8, fab(side, 10 + i));
               invokeClaim(1, [&](void* fn) {
                   ret = reinterpret_cast<int (*)(void*)>(fn)(
                       fab(side, 7));
               });
               out("call CreateRender ret=" + num(ret) + " " +
                   snap());
               presets(-1, 2, 3);
               invokeClaim(0, [&](void* fn) {
                   ret = reinterpret_cast<int (*)(void**)>(fn)(
                       reinterpret_cast<void**>(fab(side, 6)));
               });
               out("call CreateTransform createfail ret=" +
                   num(ret) + " " + snap());
               presets(1, -1, 3);
               invokeClaim(1, [&](void* fn) {
                   ret = reinterpret_cast<int (*)(void*)>(fn)(
                       fab(side, 7));
               });
               out("call CreateRender lockfail ret=" + num(ret) +
                   " " + snap());
               presets(1, 2, -1);
               invokeClaim(0, [&](void* fn) {
                   ret = reinterpret_cast<int (*)(void**)>(fn)(
                       reinterpret_cast<void**>(fab(side, 6)));
               });
               out("call CreateTransform unlockfail ret=" +
                   num(ret) + " " + snap());
               presets(1, 2, -1);
               invokeClaim(1, [&](void* fn) {
                   ret = reinterpret_cast<int (*)(void*)>(fn)(
                       fab(side, 7));
               });
               out("call CreateRender unlockfail ret=" + num(ret) +
                   " " + snap());
               putVal<void*>(side, 6, 0, fab(side, 3));
               invokeClaim(2, [&](void* fn) {
                   reinterpret_cast<void (*)(void**)>(fn)(
                       reinterpret_cast<void**>(fab(side, 6)));
                   out("call DestroyTransform " + snap());
               });
               putVal<void*>(side, 6, 0, nullptr);
               invokeClaim(2, [&](void* fn) {
                   reinterpret_cast<void (*)(void**)>(fn)(
                       reinterpret_cast<void**>(fab(side, 6)));
                   out("call DestroyTransform null " + snap());
               });
               for (int i = 0; i < 6; ++i)
                   putVal<void*>(side, 7, i * 8, fab(side, 3));
               invokeClaim(3, [&](void* fn) {
                   reinterpret_cast<void (*)(void*)>(fn)(
                       fab(side, 7));
                   out("call DestroyRender " + snap());
               });
               dumpState();
           });
    script(c,
           {"mutasi(mode=1)", "call DestroyTransform reentrant"},
           {"asing"}, "brw im3d mutasi", [&](int side) {
               presets(1, 2, 3);
               putVal<void*>(side, 6, 0, fab(side, 10));
               setMutate(kAddFragment, 1, 1, [&](int) {
                   putVal<void*>(side, 8, 0, nullptr);
                   invokeClaim(2, [&](void* fn) {
                       reinterpret_cast<void (*)(void**)>(fn)(
                           reinterpret_cast<void**>(fab(side, 8)));
                       out("call DestroyTransform reentrant " +
                           snap());
                   });
               });
               invokeClaim(0, [&](void* fn) {
                   int ret = reinterpret_cast<int (*)(void**)>(fn)(
                       reinterpret_cast<void**>(fab(side, 6)));
                   out("call CreateTransform mutasi ret=" +
                       num(ret) + " " + snap());
               });
               dumpState();
           });
}

void runStalacPipe(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_Z15StalacTiteAllocj", 0x277F44},
        {"_Z15StalacMiteAllocj", 0x277FA8},
        {"_Z21_rwRenderPipelineOpenPvii", 0x2768A4},
        {"_Z22_rwRenderPipelineClosePvii", 0x2768D8}};
    static const GDesc gd[] = {
        {"_ZL13gMemoryLimits.0", 0x89A818, 16,
         "rev__ZL13gMemoryLimits.0", true, 0, 0},
        {"_rxPipelineGlobalsOffset", 0x89A778, 4,
         "rev__rxPipelineGlobalsOffset", false, 0, 0}};
    static const SDesc sd[] = {
        {"_Z8_rwerroriz", (void*)&rec_RwError, 0x27D308},
        {"_Z10RwErrorSetP7RwError", (void*)&rec_RwErrorSet,
         0x27D274},
        {"_Z15_rxPipelineOpenv",
         (void*)&rec_PipelineOpenSink, 0x277450},
        {"_Z16_rxPipelineClosev",
         (void*)&rec_PipelineCloseSink, 0x2773C4}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, claims, 4, gd, 2, sd, 4,
               "brw stalac pipe setup"))
        return;
    auto seed = [](int side) {
        putGlobPtr(side, 0, 0, fab(side, 1) + 0x400);
        putGlobPtr(side, 0, 8, fab(side, 1) + 0x100);
        putGlobVal<int>(side, 1, 0, 99);
    };
    script(c,
           {"call StalacTiteAlloc size=13 ret=F1+0x1008",
            "call StalacMiteAlloc size=13 ret=F1+0x256",
            "_rwerror[sink](code=-2147483629,",
            "RwErrorSet[sink](p=STACK",
            "_rxPipelineOpen[sink](ret=1,",
            "call RenderPipelineOpen fail ret=NULL",
            "_rxPipelineClose[sink](ret=0,"},
           {}, "brw stalac pipe dasar", [&](int side) {
               seed(side);
               g_pre.retInt[kRwError][0] = 1234;
               void* ret = nullptr;
               invokeClaim(0, [&](void* fn) {
                   ret = reinterpret_cast<void* (*)(uint32_t)>(fn)(
                       13);
               });
               out("call StalacTiteAlloc size=13 ret=" +
                   ptrTag(ret) + " " + snap());
               invokeClaim(1, [&](void* fn) {
                   ret = reinterpret_cast<void* (*)(uint32_t)>(fn)(
                       13);
               });
               out("call StalacMiteAlloc size=13 ret=" +
                   ptrTag(ret) + " " + snap());
               invokeClaim(0, [&](void* fn) {
                   ret = reinterpret_cast<void* (*)(uint32_t)>(fn)(
                       0x1000);
               });
               out("call StalacTiteAlloc fail ret=" + ptrTag(ret) +
                   " " + snap());
               invokeClaim(1, [&](void* fn) {
                   ret = reinterpret_cast<void* (*)(uint32_t)>(fn)(
                       0x1000);
               });
               out("call StalacMiteAlloc fail ret=" + ptrTag(ret) +
                   " " + snap());
               // Batch65: callIdx kumulatif; preset indeks 0
               // saja membuat open kedua (fail) membaca
               // default 7 (truthy) -> ret=F2, bukan NULL.
               for (int i = 0; i < 4; ++i)
                   g_pre.retInt[kPipelineOpenSink][i] = 1;
               invokeClaim(2, [&](void* fn) {
                   ret = reinterpret_cast<void* (*)(void*, int,
                                                    int)>(
                       fn)(fab(side, 2), 0x120, 55);
               });
               out("call RenderPipelineOpen ret=" + ptrTag(ret) +
                   " " + snap());
               for (int i = 0; i < 4; ++i)
                   g_pre.retInt[kPipelineOpenSink][i] = 0;
               invokeClaim(2, [&](void* fn) {
                   ret = reinterpret_cast<void* (*)(void*, int,
                                                    int)>(
                       fn)(fab(side, 2), 0x140, 55);
               });
               out("call RenderPipelineOpen fail ret=" +
                   ptrTag(ret) + " " + snap());
               g_pre.retInt[kPipelineCloseSink][0] = 0;
               invokeClaim(3, [&](void* fn) {
                   ret = reinterpret_cast<void* (*)(void*, int,
                                                    int)>(
                       fn)(fab(side, 2), 0x160, 55);
               });
               out("call RenderPipelineClose ret=" + ptrTag(ret) +
                   " " + snap());
               dumpState();
           });
    script(c,
           {"mutasi(mode=1)", "call StalacTiteAlloc reentrant"},
           {"asing"}, "brw stalac pipe mutasi", [&](int side) {
               seed(side);
               setMutate(kPipelineOpenSink, 1, 1, [&](int) {
                   void* ret = nullptr;
                   invokeClaim(0, [&](void* fn) {
                       ret = reinterpret_cast<void* (*)(uint32_t)>(
                           fn)(8);
                   });
                   out("call StalacTiteAlloc reentrant ret=" +
                       ptrTag(ret) + " " + snap());
               });
               g_pre.retInt[kPipelineOpenSink][0] = 1;
               invokeClaim(2, [&](void* fn) {
                   void* ret = reinterpret_cast<void* (*)(void*, int,
                                                          int)>(
                       fn)(fab(side, 2), 0x180, 1);
                   out("call RenderPipelineOpen mutasi ret=" +
                       ptrTag(ret) + " " + snap());
               });
               dumpState();
           });
}

void runES2Shader(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_ZN9ES2Shader9SetActiveEv", 0x261B24},
        {"_ZN9ES2ShaderD1Ev", 0x261B6C},
        {"_ZN9ES2ShaderD2Ev", 0x261B6C},
        {"_ZN9ES2ShaderD0Ev", 0x261BE8},
        {"_ZN9ES2Shader12CheckCompileEjjPKc", 0x2616A0}};
    // Vtable TIDAK masuk gd: RELRO/read-only, seedAll
    // menulis pola + SavedGlobals restore menulis balik
    // -> crash agregat batch66. GOT vtable claim tetap
    // menunjuk vtable asli masing-masing sisi.
    static const GDesc gd[] = {
        {"_ZN9ES2Shader12activeShaderE", 0x896190, 8,
         "rev__ZN9ES2Shader12activeShaderE", false, 0, 0}};
    static const SDesc sd[] = {
        {"_Z14RQ_CheckThreadv", (void*)&rec_CheckThread,
         0x267D58},
        {"glUseProgram", (void*)&rec_GlUseProgram, 0},
        {"glDeleteProgram", (void*)&rec_GlDeleteProgram, 0},
        {"glDeleteShader", (void*)&rec_GlDeleteShader, 0},
        {"glGetShaderiv", (void*)&rec_GlGetShaderiv, 0},
        {"glGetShaderInfoLog", (void*)&rec_GlGetInfoLog, 0},
        {"_Z11OS_DebugOutPKc", (void*)&rec_DebugOut, 0x31B418},
        {"strcpy", (void*)&rec_Strcpy, 0},
        {"strncat", (void*)&rec_Strncat, 0},
        {"_ZdlPv", (void*)&rec_OpDelete, 0}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, claims, 5, gd, 1, sd, 10,
               "brw es2shader setup"))
        return;
    auto seed = [](int side, bool active) {
        zeroFab(side, 1, 0x400);
        putVal<uint32_t>(side, 1, 0x3DC, 11);
        putVal<uint8_t>(side, 1, 0x3E0, 1);
        putVal<uint32_t>(side, 1, 0x3E4, 12);
        putVal<uint8_t>(side, 1, 0x3E8, 1);
        putVal<uint32_t>(side, 1, 0x3EC, 13);
        if (active)
            putGlobFab(side, 0, 0, 1);
        else
            putGlobFab(side, 0, 0, 2);
    };
    script(c,
           {"RQ_CheckThread[sink](", "glUseProgram[sink](a=13,",
            "glUseProgram[sink](a=0,",
            "glDeleteProgram[sink](a=13,",
            "glDeleteShader[sink](a=11,",
            "glDeleteShader[sink](a=12,",
            "opDelete[sink](p=F1+0x0,",
            "call CheckCompile ok ret=1",
            "OS_DebugOut[sink](s=\"void main(){\",",
            "glGetShaderInfoLog[sink](sh=77,",
            "call CheckCompile fail ret=0"},
           {"asing"}, "brw es2shader dasar", [&](int side) {
               seed(side, false);
               invokeClaim(0, [&](void* fn) {
                   reinterpret_cast<void (*)(void*)>(fn)(
                       fab(side, 1));
                   out("call ES2ShaderSetActive new " + snap());
               });
               invokeClaim(0, [&](void* fn) {
                   reinterpret_cast<void (*)(void*)>(fn)(
                       fab(side, 1));
                   out("call ES2ShaderSetActive same " + snap());
               });
               for (int idx = 1; idx <= 3; ++idx) {
                   seed(side, true);
                   invokeClaim(idx, [&](void* fn) {
                       reinterpret_cast<void (*)(void*)>(fn)(
                           fab(side, 1));
                       out("call ES2ShaderDtor idx=" + num(idx) +
                           " " + snap());
                   });
               }
               seed(side, false);
               putVal<uint8_t>(side, 1, 0x3E0, 0);
               putVal<uint8_t>(side, 1, 0x3E8, 0);
               invokeClaim(1, [&](void* fn) {
                   reinterpret_cast<void (*)(void*)>(fn)(
                       fab(side, 1));
                   out("call ES2ShaderD1 inactive " + snap());
               });
               std::strcpy((char*)fab(side, 3),
                           "void main(){a;b;}tail");
               g_pre.retInt[kGlGetShaderiv][0] = 1;
               int ret = 0;
               invokeClaim(4, [&](void* fn) {
                   ret = reinterpret_cast<int (*)(void*, uint32_t,
                                                  uint32_t,
                                                  const char*)>(
                       fn)(fab(side, 1), 77, 0x8B31,
                           (const char*)fab(side, 3));
               });
               out("call CheckCompile ok ret=" + num(ret) + " " +
                   snap());
               g_pre.retInt[kGlGetShaderiv][0] = 0;
               invokeClaim(4, [&](void* fn) {
                   ret = reinterpret_cast<int (*)(void*, uint32_t,
                                                  uint32_t,
                                                  const char*)>(
                       fn)(fab(side, 1), 77, 0x8B31,
                           (const char*)fab(side, 3));
               });
               out("call CheckCompile fail ret=" + num(ret) +
                   " " + snap());
               dumpState();
           });
    script(c,
           {"mutasi(mode=1)", "call ES2ShaderSetActive reentrant"},
           {"asing"}, "brw es2shader mutasi", [&](int side) {
               seed(side, false);
               setMutate(kCheckThread, 1, 1, [&](int) {
                   invokeClaim(0, [&](void* fn) {
                       reinterpret_cast<void (*)(void*)>(fn)(
                           fab(side, 1));
                       out("call ES2ShaderSetActive reentrant " +
                           snap());
                   });
               });
               invokeClaim(0, [&](void* fn) {
                   reinterpret_cast<void (*)(void*)>(fn)(
                       fab(side, 1));
                   out("call ES2ShaderSetActive mutasi " + snap());
               });
               dumpState();
           });
}

void runES2Texture(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_ZN10ES2Texture18BindActiveTexturesEv", 0x2669DC},
        {"_ZN10ES2TextureD2Ev", 0x266B04},
        {"_ZN10ES2TextureD0Ev", 0x266C24}};
    static const GDesc gd[] = {
        {"_ZN10ES2Texture16curActiveTextureE", 0x852338, 4,
         "rev__ZN10ES2Texture16curActiveTextureE", false, 0,
         0},
        {"_ZN10ES2Texture13boundTexturesE", 0x85233C, 32,
         "rev__ZN10ES2Texture13boundTexturesE", false, 0, 0},
        {"_ZN10ES2Texture14activeTexturesE", 0x89A1E0, 12,
         "rev__ZN10ES2Texture14activeTexturesE", false, 0,
         0},
        {"es2TexPool", 0x89A1C0, 0x20, "rev_es2TexPool", false,
         0, 0}};
    // _ZTV10ES2Texture sengaja tidak di gd (RELRO,
    // seed/restore fault -> crash agregat batch66).
    static const SDesc sd[] = {
        {"glActiveTexture", (void*)&rec_GlActiveTexture, 0},
        {"glBindTexture", (void*)&rec_GlBindTexture, 0},
        {"glDeleteTextures", (void*)&rec_GlDeleteTextures, 0},
        {"_ZN9RQTexture14GetTextureSizeEjj15RQTextureFormat",
         (void*)&rec_GetTextureSize, 0x2693CC},
        {"_ZN20ES2ResourceContainer11PutResourceEjj",
         (void*)&rec_PutResource, 0x26515C},
        // D2 bukan sink: rev D0 memanggil D2 direct (tanpa GOT,
        // TERAMATI relokasi libdtrev), orig via GOT; sink hanya
        // di orig membuat log asimetris. D2 jalan nyata kedua
        // sisi (juga klaim case ini).
        {"_ZdlPv", (void*)&rec_OpDelete, 0}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, claims, 3, gd, 4, sd, 6,
               "brw es2texture setup"))
        return;
    auto seed = [](int side) {
        putGlobVal<uint32_t>(side, 0, 0, 9);
        uint32_t bound[8] = {0, 22, 0, 44, 0, 0, 0, 0};
        std::memcpy(glob(side, 1), bound, sizeof bound);
        uint32_t active[3] = {11, 22, 33};
        std::memcpy(glob(side, 2), active, sizeof active);
        zeroGlob(side, 3);
        zeroFab(side, 1, 0x100);
        putVal<uint32_t>(side, 1, 8, 64);
        putVal<uint32_t>(side, 1, 0xC, 32);
        putVal<uint32_t>(side, 1, 0x14, 3);
        putVal<uint32_t>(side, 1, 0x30, 44);
    };
    script(c,
           {"glActiveTexture[sink](a=33984,",
            "glBindTexture[sink](target=3553,tex=11,",
            "glBindTexture[sink](target=3553,tex=33,",
            "glDeleteTextures[sink](n=1,id=44,",
            "RQTextureGetTextureSize[sink](w=64,h=32,fmt=3,",
            "PutResource[sink](pool=G3+0x0,id=44,",
            "opDelete[sink](p=F1+0x0,"},
           {"asing"}, "brw es2texture dasar", [&](int side) {
               seed(side);
               invokeClaim(0, [](void* fn) {
                   reinterpret_cast<void (*)()>(fn)();
                   out("call BindActiveTextures " + snap());
               });
               invokeClaim(0, [](void* fn) {
                   reinterpret_cast<void (*)()>(fn)();
                   out("call BindActiveTextures again " + snap());
               });
               seed(side);
               putFab(side, 1, 0x28, 2);
               invokeClaim(1, [&](void* fn) {
                   reinterpret_cast<void (*)(void*)>(fn)(
                       fab(side, 1));
                   out("call ES2TextureD2 target " + snap());
               });
               seed(side);
               putVal<void*>(side, 1, 0x28, nullptr);
               for (int i = 0; i < 4; ++i)
                   g_pre.retInt[kGetTextureSize][i] = 8192;
               invokeClaim(1, [&](void* fn) {
                   reinterpret_cast<void (*)(void*)>(fn)(
                       fab(side, 1));
                   out("call ES2TextureD2 pool " + snap());
               });
               seed(side);
               invokeClaim(2, [&](void* fn) {
                   reinterpret_cast<void (*)(void*)>(fn)(
                       fab(side, 1));
                   out("call ES2TextureD0 " + snap());
               });
               dumpState();
           });
    script(c,
           {"mutasi(mode=1)", "call BindActiveTextures reentrant"},
           {"asing"}, "brw es2texture mutasi", [&](int side) {
               seed(side);
               setMutate(kGlBindTexture, 1, 1, [](int) {
                   invokeClaim(0, [](void* fn) {
                       reinterpret_cast<void (*)()>(fn)();
                       out("call BindActiveTextures reentrant " +
                           snap());
                   });
               });
               invokeClaim(0, [](void* fn) {
                   reinterpret_cast<void (*)()>(fn)();
                   out("call BindActiveTextures mutasi " + snap());
               });
               dumpState();
           });
}

void runEmuShader(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_ZN9EmuShader9RecompileEv", 0x253DD0},
        {"_ZN9EmuShaderC1EPKcS1_", 0x253EEC},
        {"_ZN9EmuShaderC2EPKcS1_", 0x253EEC},
        {"_ZN9EmuShaderD1Ev", 0x253F4C},
        {"_ZN9EmuShaderD2Ev", 0x253F4C},
        {"_Z19emu_ShutdownShadersv", 0x254798}};
    static const GDesc gd[] = {
        {"_ZN9EmuShader12ShaderClosetE", 0x891180, 0x800,
         "rev__ZN9EmuShader12ShaderClosetE", false, 0, 0}};
    static const SDesc sd[] = {
        {"_ZN8RQShader11BuildSourceEjPPKcS2_",
         (void*)&rec_BuildSource, 0x264C4C},
        {"_Z10HashStringPKc", (void*)&rec_HashString, 0x282E88},
        {"strdup", (void*)&rec_Strdup, 0x2CDD4C},
        {"_Z14RQCreateShaderPKcS0_j",
         (void*)&rec_RQCreateShader, 0x262A9C},
        {"_Z14RQDeleteShaderP8RQShader",
         (void*)&rec_RQDeleteShader, 0x262BD4},
        {"_ZdlPv", (void*)&rec_OpDelete, 0}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, claims, 6, gd, 1, sd, 6,
               "brw emushader setup"))
        return;
    auto seedNode = [](int side, int idx, void* shader,
                       int nextIdx) {
        zeroFab(side, idx, 0x40);
        putVal<void*>(side, idx, 0, shader);
        putVal<uint8_t>(side, idx, 8, 1);
        putVal<uint32_t>(side, idx, 0xC, 0x1234);
        if (nextIdx >= 0)
            putFab(side, idx, 0x18, nextIdx);
    };
    script(c,
           {"RQShaderBuildSource[sink](flags=4660,",
            "HashString[sink](s=\"pixel {a;b;}\",",
            "strdup[sink](s=\"pixel {a;b;}\",",
            "RQCreateShader[sink](p=\"pixel {a;b;}\",",
            "call EmuShaderC1", "call EmuShaderC2",
            "RQDeleteShader[sink](p=F9+0x0,",
            "RQDeleteShader[sink](p=F10+0x0,",
            "opDelete[sink](p=F1+0x0,",
            "opDelete[sink](p=F2+0x0,"},
           {"asing"}, "brw emushader dasar", [&](int side) {
               zeroGlob(side, 0);
               seedNode(side, 1, fab(side, 9), -1);
               g_pre.retInt[kBuildSource][0] = 1;
               g_pre.retInt[kHashString][0] = 111;
               g_pre.retInt[kHashString][1] = 222;
               g_pre.retTag[kRQCreateShader][0] = 10;
               invokeClaim(0, [&](void* fn) {
                   reinterpret_cast<void (*)(void*)>(fn)(
                       fab(side, 1));
                   out("call EmuShaderRecompile " + snap());
               });
               for (int idx = 1; idx <= 2; ++idx) {
                   zeroFab(side, 3, 0x40);
                   g_pre.retTag[kRQCreateShader][0] = 11;
                   invokeClaim(idx, [&](void* fn) {
                       reinterpret_cast<void (*)(void*, const char*,
                                                 const char*)>(
                           fn)(fab(side, 3),
                               (const char*)fab(side, 28),
                               (const char*)fab(side, 29));
                       out("call EmuShaderC" + num(idx) + " " +
                           snap());
                   });
               }
               for (int idx = 3; idx <= 4; ++idx) {
                   seedNode(side, 1, fab(side, 9), -1);
                   invokeClaim(idx, [&](void* fn) {
                       reinterpret_cast<void (*)(void*)>(fn)(
                           fab(side, 1));
                       out("call EmuShaderDtor idx=" + num(idx) +
                           " " + snap());
                   });
               }
               zeroGlob(side, 0);
               seedNode(side, 1, fab(side, 9), 2);
               seedNode(side, 2, fab(side, 10), -1);
               seedNode(side, 3, fab(side, 11), -1);
               putGlobFab(side, 0, 1 * 8, 1);
               putGlobFab(side, 0, 2 * 8, 3);
               invokeClaim(5, [](void* fn) {
                   reinterpret_cast<void (*)()>(fn)();
                   out("call emu_ShutdownShaders " + snap());
               });
               invokeClaim(5, [](void* fn) {
                   reinterpret_cast<void (*)()>(fn)();
                   out("call emu_ShutdownShaders empty " + snap());
               });
               dumpState();
           });
    script(c,
           {"mutasi(mode=1)", "call EmuShaderD1 reentrant"},
           {"asing"}, "brw emushader mutasi", [&](int side) {
               zeroGlob(side, 0);
               seedNode(side, 1, fab(side, 9), 2);
               seedNode(side, 2, fab(side, 10), -1);
               putGlobFab(side, 0, 8, 1);
               setMutate(kRQDeleteShader, 1, 1, [&](int) {
                   seedNode(side, 3, fab(side, 11), -1);
                   invokeClaim(3, [&](void* fn) {
                       reinterpret_cast<void (*)(void*)>(fn)(
                           fab(side, 3));
                       out("call EmuShaderD1 reentrant " + snap());
                   });
               });
               invokeClaim(5, [](void* fn) {
                   reinterpret_cast<void (*)()>(fn)();
                   out("call emu_ShutdownShaders mutasi " +
                       snap());
               });
               dumpState();
           });
}

void runTextureDb(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_ZN22TextureDatabaseRuntime6UnloadEv", 0x287A94},
        {"_ZN20TextureDatabaseEntry6DeleteEv", 0x2855CC},
        {"_ZN20TextureDatabaseEntry7LoadPNGEPKc", 0x285514},
        {"_ZN22TextureDatabaseRuntime14DeleteTexturesEj",
         0x286054}};
    static const GDesc gd[] = {
        {"RasterExtOffset", 0x890108, 4, "rev_RasterExtOffset",
         false, 0, 0}};
    static const SDesc sd[] = {
        {"_Z16RwTextureDestroyP9RwTexture",
         (void*)&rec_TextureDestroy, 0x273E2C},
        {"_Z17TextureAnnihilateP9RwTexture",
         (void*)&rec_Annihilate, 0x273A1C},
        {"_Z14RtPNGImageReadPKc", (void*)&rec_PngRead,
         0x2AD8C8},
        {"_Z23RwImageFindRasterFormatP7RwImageiPiS1_S1_S1_",
         (void*)&rec_ImageFindFormat, 0x2725E0},
        {"_Z14RwRasterCreateiiii", (void*)&rec_RasterCreate,
         0x272E34},
        {"_Z20RwRasterSetFromImageP8RwRasterP7RwImage",
         (void*)&rec_RasterSetFromImage, 0x2725A4},
        {"_Z15RwRasterDestroyP8RwRaster",
         (void*)&rec_RasterDestroy, 0x272B24},
        {"_Z15RwTextureCreateP8RwRaster",
         (void*)&rec_TextureCreate, 0x273F74},
        {"_Z16RwTextureSetNameP9RwTexturePKc",
         (void*)&rec_TextureSetName, 0x274000},
        {"_Z14RwImageDestroyP7RwImage",
         (void*)&rec_ImageDestroy, 0x270A50},
        {"_Z18RwTextureSetRasterP9RwTextureP8RwRaster",
         (void*)&rec_TextureSetRaster, 0x273C28}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, claims, 4, gd, 1, sd, 11,
               "brw texturedb setup"))
        return;
    auto makeEntry = [](int side, unsigned char* e,
                        void* instance, uint16_t flags,
                        uint16_t packed) {
        std::memset(e, 0, 31);
        void* name = fab(side, 30);
        std::memcpy(e, &name, 8);
        std::memcpy(e + 0xC, &packed, 2);
        std::memcpy(e + 0xE, &flags, 2);
        std::memcpy(e + 0x17, &instance, 8);
    };
    auto makeTexture = [](int side, int idx, int rasterIdx,
                          int texIdx, int refCount, uint32_t w,
                          uint32_t h) {
        zeroFab(side, idx, 0x100);
        putFab(side, idx, 0, rasterIdx);
        putVal<int>(side, idx, 0x64, refCount);
        zeroFab(side, rasterIdx, 0x200);
        putFab(side, rasterIdx, 0x80, texIdx);
        zeroFab(side, texIdx, 0x40);
        putVal<uint32_t>(side, texIdx, 8, w);
        putVal<uint32_t>(side, texIdx, 0xC, h);
    };
    script(c,
           {"RwTextureDestroy[sink](p=F10+0x0,",
            "call EntryDelete ret=2048",
            "call EntryDelete refcount ret=0",
            "RtPNGImageRead[sink](file=\"file.cpp\",",
            "RwRasterCreate[sink](a=64,b=65,c=66,d=67,",
            "RwTextureSetName[sink](tex=F12+0x0,",
            "RwRasterDestroy[sink](p=F13+0x0,",
            "RwTextureSetRaster[sink](tex=F10+0x0,raster=F11+0x0,",
            "TextureAnnihilate[sink](p=F10+0x0,",
            "call DeleteTextures ret=2048"},
           {"asing"}, "brw texturedb dasar", [&](int side) {
               putGlobVal<int>(side, 0, 0, 0x80);
               // Runtime F1: entries F2 stride31, queue F3.
               zeroFab(side, 1, 0x100);
               putVal<uint32_t>(side, 1, 0x24, 3);
               putFab(side, 1, 0x28, 2);
               makeTexture(side, 10, 13, 14, 1, 64, 32);
               makeTexture(side, 11, 15, 16, 1, 16, 16);
               makeEntry(side, fab(side, 2), fab(side, 10), 0,
                         0x3000);
               makeEntry(side, fab(side, 2) + 31, fab(side, 11),
                         4, 0x3000);
               makeEntry(side, fab(side, 2) + 62, nullptr, 0,
                         0x3000);
               invokeClaim(0, [&](void* fn) {
                   reinterpret_cast<void (*)(void*)>(fn)(
                       fab(side, 1));
                   out("call RuntimeUnload " + snap());
               });
               // Entry Delete.
               makeEntry(side, fab(side, 2), fab(side, 10), 0,
                         0x3000);
               makeTexture(side, 10, 13, 14, 1, 64, 32);
               uint32_t ret = 0;
               invokeClaim(1, [&](void* fn) {
                   ret = reinterpret_cast<uint32_t (*)(void*)>(fn)(
                       fab(side, 2));
               });
               out("call EntryDelete ret=" + num(ret) + " " +
                   snap());
               makeEntry(side, fab(side, 2), fab(side, 10), 0,
                         0x3000);
               makeTexture(side, 10, 13, 14, 2, 64, 32);
               invokeClaim(1, [&](void* fn) {
                   ret = reinterpret_cast<uint32_t (*)(void*)>(fn)(
                       fab(side, 2));
               });
               out("call EntryDelete refcount ret=" + num(ret) +
                   " " + snap());
               // LoadPNG create path.
               makeEntry(side, fab(side, 2), nullptr, 0, 0x3000);
               // Batch65: preset semua indeks; reuse path
               // adalah panggilan kedua tiap sink.
               for (int i = 0; i < 4; ++i) {
                   g_pre.retTag[kPngRead][i] = 17;
                   g_pre.retInt[kImageFindFormat][i] = 64;
                   g_pre.retTag[kRasterCreate][i] = 11;
                   g_pre.retTag[kTextureCreate][i] = 12;
               }
               g_pre.retTag[kTextureCreate][0] = 12;
               void* pret = nullptr;
               invokeClaim(2, [&](void* fn) {
                   pret = reinterpret_cast<void* (*)(void*,
                                                     const char*)>(
                       fn)(fab(side, 2),
                           (const char*)fab(side, 30));
               });
               out("call LoadPNG create ret=" + ptrTag(pret) +
                   " " + snap());
               // LoadPNG reuse path.
               makeTexture(side, 10, 13, 14, 1, 64, 32);
               makeEntry(side, fab(side, 2), fab(side, 10), 0,
                         0x3000);
               // Batch65: preset semua indeks; reuse path
               // adalah panggilan kedua tiap sink.
               for (int i = 0; i < 4; ++i) {
                   g_pre.retTag[kPngRead][i] = 17;
                   g_pre.retInt[kImageFindFormat][i] = 64;
                   g_pre.retTag[kRasterCreate][i] = 11;
                   g_pre.retTag[kTextureCreate][i] = 12;
               }
               invokeClaim(2, [&](void* fn) {
                   pret = reinterpret_cast<void* (*)(void*,
                                                     const char*)>(
                       fn)(fab(side, 2),
                           (const char*)fab(side, 30));
               });
               out("call LoadPNG reuse ret=" + ptrTag(pret) +
                   " " + snap());
               // DeleteTextures: queue indices [1,0,2] pop
               // 2(refcount),0(texels), stop budget.
               zeroFab(side, 1, 0x100);
               putFab(side, 1, 0x28, 2);
               putVal<uint32_t>(side, 1, 0xDC, 3);
               putFab(side, 1, 0xE0, 3);
               uint32_t queue[3] = {1, 0, 2};
               std::memcpy(fab(side, 3), queue, sizeof queue);
               makeTexture(side, 10, 13, 14, 1, 64, 32);
               makeTexture(side, 11, 15, 16, 1, 0, 32);
               makeTexture(side, 12, 17, 18, 2, 8, 8);
               makeEntry(side, fab(side, 2), fab(side, 10), 0,
                         0x3000);
               makeEntry(side, fab(side, 2) + 31, fab(side, 11),
                         0, 0x3000);
               makeEntry(side, fab(side, 2) + 62, fab(side, 12),
                         0, 0x3000);
               invokeClaim(3, [&](void* fn) {
                   ret = reinterpret_cast<uint32_t (*)(void*,
                                                       uint32_t)>(
                       fn)(fab(side, 1), 0);
               });
               out("call DeleteTextures zero ret=" + num(ret) +
                   " " + snap());
               invokeClaim(3, [&](void* fn) {
                   ret = reinterpret_cast<uint32_t (*)(void*,
                                                       uint32_t)>(
                       fn)(fab(side, 1), 1000);
               });
               out("call DeleteTextures ret=" + num(ret) + " " +
                   snap());
               // Batch66 diag: batch65 rev meng-annihilate
               // F10 dua kali (queue 3->0) sedang orig
               // selesai ret=2048 queue=1; akar BELUM
               // TERBUKTI. State queue/entry eksplisit agar
               // rerun menamai entry yang tersisa.
               {
                   std::string st = "state DeleteTextures queue=" +
                       num(fAt<uint32_t>(side, 1, 0xDC));
                   for (int i = 0; i < 3; ++i) {
                       void* inst = nullptr;
                       std::memcpy(&inst,
                                   fab(side, 2) + 31 * i + 0x17,
                                   8);
                       st += " entry" + num(i) + "=" +
                             ptrTag(inst);
                   }
                   out(st + " " + snap());
               }
               dumpState();
           });
    script(c,
           {"mutasi(mode=1)", "call RuntimeUnload reentrant"},
           {"asing"}, "brw texturedb mutasi", [&](int side) {
               putGlobVal<int>(side, 0, 0, 0x80);
               zeroFab(side, 1, 0x100);
               putVal<uint32_t>(side, 1, 0x24, 1);
               putFab(side, 1, 0x28, 2);
               makeTexture(side, 10, 13, 14, 1, 64, 32);
               makeEntry(side, fab(side, 2), fab(side, 10), 0,
                         0x3000);
               setMutate(kTextureDestroy, 1, 1, [&](int) {
                   invokeClaim(0, [&](void* fn) {
                       reinterpret_cast<void (*)(void*)>(fn)(
                           fab(side, 1));
                       out("call RuntimeUnload reentrant " +
                           snap());
                   });
               });
               invokeClaim(0, [&](void* fn) {
                   reinterpret_cast<void (*)(void*)>(fn)(
                       fab(side, 1));
                   out("call RuntimeUnload mutasi " + snap());
               });
               dumpState();
           });
}

struct LightGlobals {
    static const GDesc* descs(int& n) {
        static const GDesc gd[] = {
            {"openglLightApplied", 0x89B2A0, 32,
             "rev_openglLightApplied", false, 0, 0},
            {"openglAmbientLight", 0x89B2C0, 16,
             "rev_openglAmbientLight", false, 0, 0},
            {"_rwOpenGLOpaqueBlack", 0x89B2D0, 16,
             "rev__rwOpenGLOpaqueBlack", false, 0, 0},
            {"_rwOpenGLLightingEnabled", 0x89B2E0, 4,
             "rev__rwOpenGLLightingEnabled", false, 0, 0},
            {"_rwOpenGLColorMaterialEnabled", 0x89B2E4, 4,
             "rev__rwOpenGLColorMaterialEnabled", false, 0, 0},
            {"_rwOpenGLNormalizeEnabled", 0x89B2E8, 4,
             "rev__rwOpenGLNormalizeEnabled", false, 0, 0},
            {"_ZL19rpOpenGLLightOffset", 0x89B2EC, 4,
             "rev__ZL19rpOpenGLLightOffset", true, 0, 0},
            {"_ZL21openglLightsMaxLights", 0x89B2F0, 1,
             "rev__ZL21openglLightsMaxLights", true, 0, 0},
            {"_ZL17openglOpaqueWhite", 0x89B300, 16,
             "rev__ZL17openglOpaqueWhite", true, 0, 0},
            {"_ZL17openglLightStatus", 0x89B310, 8,
             "rev__ZL17openglLightStatus", true, 0, 0},
            {"_ZL21openglUseAmbientLight", 0x89B318, 1,
             "rev__ZL21openglUseAmbientLight", true, 0, 0},
            {"RwEngineInstance", 0x89A358, 8,
             "rev_RwEngineInstance", false, 0, 0}};
        n = 12;
        return gd;
    }
};
void seedLights(int side) {
    for (int i = 0; i < 12; ++i) zeroGlob(side, i);
    float black[4] = {0, 0, 0, 1};
    float white[4] = {1, 1, 1, 1};
    std::memcpy(glob(side, 2), black, 16);
    std::memcpy(glob(side, 8), white, 16);
    putGlobVal<int>(side, 6, 0, 0x80);
    putGlobVal<uint8_t>(side, 7, 0, 1);
    putGlobFab(side, 9, 0, 20);
    for (int i = 0; i < 8; ++i)
        putVal<int>(side, 20, i * 4, i % 2);
    putGlobFab(side, 11, 0, 21);
    zeroFab(side, 21, 0x300);
    putFab(side, 21, 8, 22);
    putVal<void*>(side, 21, 0x248,
                  reinterpret_cast<void*>(&rec_EngineMalloc));
    putVal<void*>(side, 21, 0x250,
                  reinterpret_cast<void*>(&rec_EngineFree));
}
void runLightsBasic(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_Z21_rwOpenGLLightsEnablei", 0x2CC850},
        {"_Z20_rwOpenGLLightsClosev", 0x2CC7BC},
        {"_Z19_rwOpenGLLightsOpenv", 0x2CC6A4},
        {"_Z36_rwOpenGLLightsSetMaterialPropertiesPK10RpMaterialj",
         0x2CCED0}};
    int nGlob = 0;
    const GDesc* gd = LightGlobals::descs(nGlob);
    static const SDesc sd[] = {
        {"_Z12emu_glEnablej", (void*)&rec_EmuEnable, 0x24E374},
        {"_Z13emu_glDisablej", (void*)&rec_EmuDisable,
         0x24E5F8},
        {"_Z15emu_glIsEnabledj", (void*)&rec_EmuIsEnabled,
         0x24E890},
        {"_Z18emu_glLightModelfvjPKf",
         (void*)&rec_EmuLightModelfv, 0x24CF78},
        {"_Z16emu_glMaterialfvjjPKf",
         (void*)&rec_EmuMaterialfv, 0x24D5F8},
        {"_Z19emu_glColorMaterialjj",
         (void*)&rec_EmuColorMaterial, 0x24CD58}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, claims, 4, gd, nGlob, sd, 6,
               "brw lights basic setup"))
        return;
    script(c,
           {"emu_glLightModelfv[sink](pname=2899,p=G8+0x0,",
            "emu_glEnable[sink](a=2896,",
            "emu_glDisable[sink](a=2896,",
            "emu_glDisable[sink](a=16385,",
            "engineFree[sink](p=F20+0x0,",
            "emu_glIsEnabled[sink](cap=2896,",
            "engineMalloc[sink](n=32,ret=F20+0x0,",
            "call LightsOpen fail ret=0",
            "emu_glMaterialfv[sink](face=1028,pname=4609,",
            "emu_glColorMaterial[sink](face=1028,mode=5632,"},
           {"asing"}, "brw lights basic dasar", [&](int side) {
               seedLights(side);
               putGlobVal<uint8_t>(side, 10, 0, 1);
               invokeClaim(0, [](void* fn) {
                   reinterpret_cast<void (*)(int)>(fn)(1);
                   out("call LightsEnable on " + snap());
               });
               invokeClaim(0, [](void* fn) {
                   reinterpret_cast<void (*)(int)>(fn)(1);
                   out("call LightsEnable on again " + snap());
               });
               invokeClaim(0, [](void* fn) {
                   reinterpret_cast<void (*)(int)>(fn)(0);
                   out("call LightsEnable off " + snap());
               });
               invokeClaim(0, [](void* fn) {
                   reinterpret_cast<void (*)(int)>(fn)(0);
                   out("call LightsEnable off again " + snap());
               });
               int ret = 0;
               invokeClaim(1, [&](void* fn) {
                   ret = reinterpret_cast<int (*)()>(fn)();
               });
               out("call LightsClose ret=" + num(ret) + " " +
                   snap());
               invokeClaim(1, [&](void* fn) {
                   ret = reinterpret_cast<int (*)()>(fn)();
               });
               out("call LightsClose null ret=" + num(ret) +
                   " " + snap());
               seedLights(side);
               for (int i = 0; i < 16; ++i)
                   g_pre.retInt[kEmuIsEnabled][i] = i % 2;
               g_pre.retTag[kEngineMalloc][0] = 20;
               invokeClaim(2, [&](void* fn) {
                   ret = reinterpret_cast<int (*)()>(fn)();
               });
               out("call LightsOpen ret=" + num(ret) + " " +
                   snap());
               seedLights(side);
               g_pre.retTag[kEngineMalloc][0] = -1;
               g_pre.retTag[kEngineMalloc][1] = -1;
               invokeClaim(2, [&](void* fn) {
                   ret = reinterpret_cast<int (*)()>(fn)();
               });
               out("call LightsOpen fail ret=" + num(ret) + " " +
                   snap());
               // Material: color bytes +0x08, ambientF
               // +0x18, diffuseF +0x20.
               seedLights(side);
               float ambient[4] = {0.5f, 0.25f, 0.125f, 1};
               std::memcpy(glob(side, 1), ambient, 16);
               zeroFab(side, 3, 0x40);
               putVal<uint32_t>(side, 3, 8, 0x80402010);
               putVal<float>(side, 3, 0x18, 0.5f);
               putVal<float>(side, 3, 0x20, 0.25f);
               invokeClaim(3, [&](void* fn) {
                   reinterpret_cast<void (*)(const void*,
                                             uint32_t)>(
                       fn)(fab(side, 3), 0x48);
                   out("call SetMaterial color " + snap());
               });
               invokeClaim(3, [&](void* fn) {
                   reinterpret_cast<void (*)(const void*,
                                             uint32_t)>(
                       fn)(fab(side, 3), 0);
                   out("call SetMaterial plain " + snap());
               });
               putVal<uint32_t>(side, 3, 8, 0xFFFFFFFF);
               putVal<float>(side, 3, 0x18, 1.0f);
               invokeClaim(3, [&](void* fn) {
                   reinterpret_cast<void (*)(const void*,
                                             uint32_t)>(
                       fn)(fab(side, 3), 0x40);
                   out("call SetMaterial white " + snap());
               });
               dumpState();
           });
    script(c,
           {"mutasi(mode=1)", "call LightsEnable reentrant"},
           {"asing"}, "brw lights basic mutasi", [&](int side) {
               seedLights(side);
               setMutate(kEmuEnable, 1, 1, [](int) {
                   invokeClaim(0, [](void* fn) {
                       reinterpret_cast<void (*)(int)>(fn)(0);
                       out("call LightsEnable reentrant " + snap());
                   });
               });
               invokeClaim(0, [](void* fn) {
                   reinterpret_cast<void (*)(int)>(fn)(1);
                   out("call LightsEnable mutasi " + snap());
               });
               dumpState();
           });
}
void runLightsGlobalLocal(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_Z33_rwOpenGLLightsGlobalLightsEnable11RpLightFlag",
         0x2CC8D8},
        {"_Z31_rwOpenGLLightsLocalLightEnablePK7RpLight",
         0x2CCC48}};
    int nGlob = 0;
    const GDesc* gd = LightGlobals::descs(nGlob);
    static const SDesc sd[] = {
        {"_Z12emu_glEnablej", (void*)&rec_EmuEnable, 0x24E374},
        {"_Z13emu_glDisablej", (void*)&rec_EmuDisable,
         0x24E5F8},
        {"_Z13emu_glLightfvjjPKf", (void*)&rec_EmuLightfv,
         0x24D0D0},
        {"_Z12emu_glLightfjjf", (void*)&rec_EmuLightf,
         0x24D09C},
        {"_Z13RwFrameGetLTMP7RwFrame", (void*)&rec_FrameGetLTM,
         0x26FE10},
        {"_Z19RpLightGetConeAnglePK7RpLight",
         (void*)&rec_ConeAngle, 0x2BD968}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, claims, 2, gd, nGlob, sd, 6,
               "brw lights global local setup"))
        return;
    auto makeLight = [](int side, int idx, uint8_t subType,
                        uint8_t flags, bool mainLight,
                        float radius) {
        zeroFab(side, idx, 0x100);
        putVal<uint8_t>(side, idx, 1, subType);
        putVal<uint8_t>(side, idx, 2, flags);
        putFab(side, idx, 8, 23);
        putVal<float>(side, idx, 0x28, radius);
        float color[4] = {0.5f, 0.25f, 0.125f, 1};
        std::memcpy(fab(side, idx) + 0x2C, color, 16);
        putVal<uint8_t>(side, idx, 0x62, mainLight ? 1 : 0);
        // Plugin di +0x80.
        putVal<float>(side, idx, 0x80, 0.75f);
        putVal<float>(side, idx, 0x84, 1.0f);
        putVal<float>(side, idx, 0x88, 0.5f);
        putVal<float>(side, idx, 0x8C, 0.25f);
    };
    auto seedWorld = [&](int side) {
        seedLights(side);
        zeroFab(side, 22, 0x100);
        // Head world+0x60; node1 F3, node2 F4, node3 F5.
        putFab(side, 22, 0x60, 3);
        putVal<void*>(side, 22, 0x68, fab(side, 22) + 0x60);
        auto node = [&](int idx, int nextIdx, int lightIdx) {
            zeroFab(side, idx, 0x40);
            if (nextIdx >= 0)
                putFab(side, idx, 0, nextIdx);
            else
                putVal<void*>(side, idx, 0, fab(side, 22) + 0x60);
            putVal<void*>(side, idx, 8, fab(side, 22) + 0x60);
            // Light = node - 0x50: letakkan node di
            // light+0x50 dengan memakai blok light sama.
            (void)lightIdx;
        };
        (void)node;
        // Node harus di light+0x50; pakai F3/F4/F5
        // sebagai light dan node embedded +0x50.
        makeLight(side, 3, 2, 1, false, 2);
        makeLight(side, 4, 1, 1, true, 2);
        makeLight(side, 5, 1, 2, false, 2);
        putVal<void*>(side, 22, 0x60, fab(side, 3) + 0x50);
        putVal<void*>(side, 3, 0x50, fab(side, 4) + 0x50);
        putVal<void*>(side, 3, 0x58, fab(side, 22) + 0x60);
        putVal<void*>(side, 4, 0x50, fab(side, 5) + 0x50);
        putVal<void*>(side, 4, 0x58, fab(side, 3) + 0x50);
        putVal<void*>(side, 5, 0x50, fab(side, 22) + 0x60);
        putVal<void*>(side, 5, 0x58, fab(side, 4) + 0x50);
        zeroFab(side, 24, 0x40);
        float ltm[16] = {1, 0, 0, 0, 0, 1, 0, 0,
                         0.25f, 0.5f, 0.75f, 0,
                         10, 20, 30, 1};
        std::memcpy(fab(side, 24), ltm, sizeof ltm);
        g_pre.retTag[kFrameGetLTM][0] = 24;
    };
    script(c,
           {"emu_glLightfv[sink](light=16384,pname=4611,",
            "emu_glLightf[sink](light=16384,pname=4614,",
            "call GlobalLights ret=1",
            "call LocalLight spotsoft ret=1",
            "emu_glLightf[sink](light=16385,pname=4613,",
            "call LocalLight spot ret=1",
            "call LocalLight point ret=1",
            "call LocalLight invalid ret=0",
            "call LocalLight radius0 ret=1",
            "call LocalLight full ret=1"},
           {"asing"}, "brw lights global local dasar",
           [&](int side) {
               seedWorld(side);
               int ret = 0;
               invokeClaim(0, [&](void* fn) {
                   ret = reinterpret_cast<int (*)(uint32_t)>(fn)(1);
               });
               out("call GlobalLights ret=" + num(ret) + " " +
                   snap());
               for (int sub : {0x82, 0x81, 0x80, 0x7F}) {
                   seedLights(side);
                   zeroFab(side, 24, 0x40);
                   float ltm[16] = {1, 0, 0, 0, 0, 1, 0, 0,
                                    0.25f, 0.5f, 0.75f, 0,
                                    10, 20, 30, 1};
                   std::memcpy(fab(side, 24), ltm, sizeof ltm);
                   g_pre.retTag[kFrameGetLTM][0] = 24;
                   g_pre.retFloat[kConeAngle][0] = 0.5f;
                   makeLight(side, 3, (uint8_t)sub, 1, false, 2);
                   invokeClaim(1, [&](void* fn) {
                       ret = reinterpret_cast<int (*)(const void*)>(
                           fn)(fab(side, 3));
                   });
                   out("call LocalLight " +
                       std::string(sub == 0x82 ? "spotsoft"
                                   : sub == 0x81 ? "spot"
                                   : sub == 0x80 ? "point"
                                                 : "invalid") +
                       " ret=" + num(ret) + " " + snap());
               }
               seedLights(side);
               makeLight(side, 3, 0x80, 1, false, 0);
               invokeClaim(1, [&](void* fn) {
                   ret = reinterpret_cast<int (*)(const void*)>(fn)(
                       fab(side, 3));
               });
               out("call LocalLight radius0 ret=" + num(ret) +
                   " " + snap());
               seedLights(side);
               for (int i = 1; i < 8; ++i)
                   putGlobVal<uint32_t>(side, 0, i * 4, 1);
               makeLight(side, 3, 0x80, 1, false, 2);
               invokeClaim(1, [&](void* fn) {
                   ret = reinterpret_cast<int (*)(const void*)>(fn)(
                       fab(side, 3));
               });
               out("call LocalLight full ret=" + num(ret) + " " +
                   snap());
               dumpState();
           });
    script(c,
           {"mutasi(mode=1)", "call LocalLight reentrant"},
           {"asing"}, "brw lights global local mutasi",
           [&](int side) {
               seedWorld(side);
               setMutate(kFrameGetLTM, 1, 1, [&](int) {
                   makeLight(side, 6, 0x80, 1, true, 2);
                   int ret = 0;
                   invokeClaim(1, [&](void* fn) {
                       ret = reinterpret_cast<int (*)(const void*)>(
                           fn)(fab(side, 6));
                   });
                   out("call LocalLight reentrant ret=" + num(ret) +
                       " " + snap());
               });
               int ret = 0;
               invokeClaim(0, [&](void* fn) {
                   ret = reinterpret_cast<int (*)(uint32_t)>(fn)(1);
               });
               out("call GlobalLights mutasi ret=" + num(ret) +
                   " " + snap());
               dumpState();
           });
}

void runBaIm2D(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_ZL20OpenGLIm2DRenderLineP14RwOpenGLVertexiii",
         0x23EBD4},
        {"_ZL24OpenGLIm2DRenderTriangleP14RwOpenGLVertexiiii",
         0x23EC24},
        {"_Z26SetupScreenSpaceProjectionv", 0x23EC7C}};
    static const GDesc gd[] = {
        {"_ZL12GlobalDevice", 0x8900D0, 8,
         "rev__ZL12GlobalDevice", true, 0, 0},
        {"dgGGlobals", 0x8900F8, 0x10, "rev_dgGGlobals",
         false, 0, 0}};
    static const SDesc sd[] = {
        {"_Z16emu_glMatrixModej", (void*)&rec_MatrixMode,
         0x24D8DC},
        {"_Z16emu_glPushMatrixv", (void*)&rec_PushMatrix,
         0x24D908},
        {"_Z18emu_glLoadIdentityv", (void*)&rec_LoadIdentity,
         0x24DA30},
        {"_Z12emu_glScaleffff", (void*)&rec_Scalef, 0x24DE74},
        {"_Z12emu_glScaledddd", (void*)&rec_Scaled, 0x24DDD0},
        {"_Z16emu_glTranslatedddd", (void*)&rec_Translated,
         0x24DF0C}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, claims, 3, gd, 2, sd, 6,
               "brw baim2d setup"))
        return;
    auto seed = [](int side, bool camera, uint8_t cType) {
        putGlobFab(side, 0, 0, 1);
        zeroFab(side, 1, 0x80);
        putVal<void*>(side, 1, 0x40,
                      reinterpret_cast<void*>(&rec_Im2DCb));
        zeroGlob(side, 1);
        if (camera) putGlobFab(side, 1, 0, 2);
        zeroFab(side, 2, 0x100);
        putFab(side, 2, 0x80, 3);
        zeroFab(side, 3, 0x100);
        putFab(side, 3, 0, 4);
        zeroFab(side, 4, 0x100);
        putFab(side, 4, 0, 4);
        putVal<int>(side, 3, 0x18, 640);
        putVal<int>(side, 3, 0x1C, 480);
        putVal<uint8_t>(side, 3, 0x2C, cType);
    };
    script(c,
           {"Im2DIndexedCb[sink](type=1,verts=F5+0x0,numVerts=9,indices=(1,2),numIndices=2,",
            "Im2DIndexedCb[sink](type=3,verts=F5+0x0,numVerts=9,indices=(1,2,3),numIndices=3,",
            "emu_glMatrixMode[sink](a=5889,",
            "emu_glScalef[sink](x=3f800000,y=bf800000,z=3f800000,",
            "emu_glScaled[sink](",
            "emu_glTranslated[sink](",
            "emu_glMatrixMode[sink](a=5891,",
            "emu_glMatrixMode[sink](a=5888,"},
           {"asing"}, "brw baim2d dasar", [&](int side) {
               seed(side, true, 5);
               int ret = 0;
               invokeClaim(0, [&](void* fn) {
                   ret = reinterpret_cast<int (*)(void*, int, int,
                                                  int)>(
                       fn)(fab(side, 5), 9, 65537, 2);
               });
               out("call RenderLine ret=" + num(ret) + " " +
                   snap());
               invokeClaim(1, [&](void* fn) {
                   ret = reinterpret_cast<int (*)(void*, int, int,
                                                  int, int)>(
                       fn)(fab(side, 5), 9, 1, 65538, 3);
               });
               out("call RenderTriangle ret=" + num(ret) + " " +
                   snap());
               invokeClaim(2, [](void* fn) {
                   reinterpret_cast<void (*)()>(fn)();
                   out("call SetupScreenSpace camera " + snap());
               });
               seed(side, true, 0);
               invokeClaim(2, [](void* fn) {
                   reinterpret_cast<void (*)()>(fn)();
                   out("call SetupScreenSpace nocameraType " +
                       snap());
               });
               seed(side, false, 5);
               invokeClaim(2, [](void* fn) {
                   reinterpret_cast<void (*)()>(fn)();
                   out("call SetupScreenSpace nullcamera " +
                       snap());
               });
               dumpState();
           });
    script(c,
           {"mutasi(mode=1)", "call RenderLine reentrant"},
           {"asing"}, "brw baim2d mutasi", [&](int side) {
               seed(side, true, 5);
               setMutate(kPushMatrix, 1, 1, [&](int) {
                   int ret = 0;
                   invokeClaim(0, [&](void* fn) {
                       ret = reinterpret_cast<int (*)(void*, int,
                                                      int, int)>(
                           fn)(fab(side, 5), 4, 0, 1);
                   });
                   out("call RenderLine reentrant ret=" + num(ret) +
                       " " + snap());
               });
               invokeClaim(2, [](void* fn) {
                   reinterpret_cast<void (*)()>(fn)();
                   out("call SetupScreenSpace mutasi " + snap());
               });
               dumpState();
           });
}

void runP2Core(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_Z19RxHeapGetGlobalHeapv", 0x277864},
        {"_Z15_rxPipelineOpenv", 0x277450},
        {"_Z17RxPipelineExecuteP10RxPipelinePvi", 0x277D74}};
    static const GDesc gd[] = {
        {"RxPipelineInstanced", 0x89A7D0, 4,
         "rev_RxPipelineInstanced", false, 0, 0},
        {"_rxHeapGlobal", 0x89A7D8, 8, "rev__rxHeapGlobal",
         false, 0, 0},
        {"_rxHeapInitialSize", 0x85A818, 4,
         "rev__rxHeapInitialSize", false, 0, 0},
        {"_rxPipelineMaxNodes", 0x85A81C, 4,
         "rev__rxPipelineMaxNodes", false, 0, 0},
        {"_rxExecCtxGlobal", 0x89A7A8, 0x28,
         "rev__rxExecCtxGlobal", false, 0, 0},
        {"_rxPipelineGlobalsOffset", 0x89A778, 4,
         "rev__rxPipelineGlobalsOffset", false, 0, 0},
        {"RwEngineInstance", 0x89A358, 8,
         "rev_RwEngineInstance", false, 0, 0},
        {"_ZL25_rxPipesFreeListBlockSize", 0x85A820, 4,
         "rev__ZL25_rxPipesFreeListBlockSize", true, 0, 0},
        {"_ZL30_rxPipesFreeListPreallocBlocks", 0x85A824, 4,
         "rev__ZL30_rxPipesFreeListPreallocBlocks", true, 0,
         0},
        {"_ZL16_rxPipesFreeList", 0x89A7E0, 0x48,
         "rev__ZL16_rxPipesFreeList", true, 0, 0}};
    static const SDesc sd[] = {
        {"_Z12RxHeapCreatej", (void*)&rec_HeapCreate,
         0x27BE3C},
        {"_Z35RwFreeListCreateAndPreallocateSpaceiiiiP10RwFreeList",
         (void*)&rec_FreeListCreate, 0x27F4A8},
        {"_Z46RxRenderStateVectorSetDefaultRenderStateVectorP19RxRenderStateVector",
         (void*)&rec_SetDefaultVector, 0x27BF1C},
        {"_Z13RxHeapDestroyP6RxHeap", (void*)&rec_HeapDestroy,
         0x27BDA8},
        {"_Z12_rxHeapResetP6RxHeap", (void*)&rec_HeapReset,
         0x27BC24},
        {"_Z16_rxPacketDestroyP8RxPacket",
         (void*)&rec_PacketDestroy, 0x27720C}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, claims, 3, gd, 10, sd, 6,
               "brw p2core setup"))
        return;
    auto seed = [](int side) {
        for (int i = 0; i < 10; ++i) zeroGlob(side, i);
        putGlobFab(side, 1, 0, 9);
        putGlobVal<int>(side, 2, 0, 4096);
        putGlobVal<int>(side, 3, 0, 64);
        putGlobVal<int>(side, 5, 0, 0x100);
        putGlobFab(side, 6, 0, 21);
        zeroFab(side, 21, 0x300);
        putGlobVal<int>(side, 7, 0, 64);
        putGlobVal<int>(side, 8, 0, 1);
    };
    script(c,
           {"call RxHeapGetGlobalHeap ret=F9+0x0",
            "RxHeapCreate[sink](size=4096,ret=F10+0x0,",
            "RwFreeListCreate[sink](a=72,b=64,c=4,d=1,p=G9+0x0,ret=F11+0x0,",
            "SetDefaultRenderStateVector[sink](p=F21+0x264",
            "call PipelineOpen instanced ret=0",
            "call PipelineOpen heapfail ret=0",
            "RxHeapDestroy[sink](p=F10+0x0,",
            "_rxHeapReset[sink](p=F9+0x0,",
            // param = &_rxExecCtxGlobal.param, offset
            // 0x18 = 24 desimal di ptrTag.
            "NodeBodyCb[sink](node=F3+0x0,param=G4+0x24",
            "_rxPacketDestroy[sink](p=F12+0x0,",
            "call PipelineExecute invalid ret=NULL"},
           {"asing"}, "brw p2core dasar", [&](int side) {
               seed(side);
               void* ret = nullptr;
               invokeClaim(0, [&](void* fn) {
                   ret = reinterpret_cast<void* (*)()>(fn)();
               });
               out("call RxHeapGetGlobalHeap ret=" + ptrTag(ret) +
                   " " + snap());
               int iret = 0;
               // Batch65: preset semua indeks (callIdx
               // kumulatif lintas skenario dalam script).
               for (int i = 0; i < 4; ++i) {
                   g_pre.retTag[kHeapCreate][i] = 10;
                   g_pre.retTag[kFreeListCreate][i] = 11;
               }
               invokeClaim(1, [&](void* fn) {
                   iret = reinterpret_cast<int (*)()>(fn)();
               });
               out("call PipelineOpen ret=" + num(iret) + " " +
                   snap());
               invokeClaim(1, [&](void* fn) {
                   iret = reinterpret_cast<int (*)()>(fn)();
               });
               out("call PipelineOpen instanced ret=" + num(iret) +
                   " " + snap());
               seed(side);
               for (int i = 0; i < 4; ++i)
                   g_pre.retTag[kHeapCreate][i] = -1;
               invokeClaim(1, [&](void* fn) {
                   iret = reinterpret_cast<int (*)()>(fn)();
               });
               out("call PipelineOpen heapfail ret=" + num(iret) +
                   " " + snap());
               seed(side);
               for (int i = 0; i < 4; ++i) {
                   g_pre.retTag[kHeapCreate][i] = 10;
                   g_pre.retTag[kFreeListCreate][i] = -1;
               }
               invokeClaim(1, [&](void* fn) {
                   iret = reinterpret_cast<int (*)()>(fn)();
               });
               out("call PipelineOpen freelistfail ret=" +
                   num(iret) + " " + snap());
               // Execute valid, packet state dimutasi node.
               seed(side);
               zeroFab(side, 1, 0x40);
               putFab(side, 1, 8, 3);
               putVal<uint32_t>(side, 1, 0x14, 9);
               putFab(side, 1, 0x18, 12);
               zeroFab(side, 3, 0x40);
               putFab(side, 3, 0, 4);
               zeroFab(side, 4, 0x20);
               putVal<void*>(side, 4, 8,
                             reinterpret_cast<void*>(&rec_NodeBody));
               zeroFab(side, 9, 0x40);
               putVal<uint32_t>(side, 9, 0x28, 1);
               for (int i = 0; i < 4; ++i)
                   g_pre.retInt[kNodeBody][i] = 1;
               setMutate(kNodeBody, 1, 1, [&](int) {
                   putVal<uint32_t>(side, 1, 0x14, 3);
                   out("mutasi packetState=3 " + snap());
               });
               invokeClaim(2, [&](void* fn) {
                   ret = reinterpret_cast<void* (*)(void*, void*,
                                                    int)>(
                       fn)(fab(side, 1), fab(side, 5), 1);
               });
               out("call PipelineExecute ret=" + ptrTag(ret) +
                   " " + snap());
               seed(side);
               zeroFab(side, 1, 0x40);
               putFab(side, 1, 8, 3);
               putVal<uint32_t>(side, 1, 0x14, 0);
               putFab(side, 1, 0x18, 12);
               zeroFab(side, 3, 0x40);
               putFab(side, 3, 0, 4);
               zeroFab(side, 4, 0x20);
               putVal<void*>(side, 4, 8,
                             reinterpret_cast<void*>(&rec_NodeBody));
               zeroFab(side, 9, 0x40);
               // Batch66: callIdx kumulatif, invalid adalah
               // panggilan NodeBody kedua; preset semua
               // indeks 0 agar ret=NULL (default 7 truthy).
               for (int i = 0; i < 4; ++i)
                   g_pre.retInt[kNodeBody][i] = 0;
               invokeClaim(2, [&](void* fn) {
                   ret = reinterpret_cast<void* (*)(void*, void*,
                                                    int)>(
                       fn)(fab(side, 1), fab(side, 5), 0);
               });
               out("call PipelineExecute invalid ret=" +
                   ptrTag(ret) + " " + snap());
               dumpState();
           });
    script(c,
           {"mutasi(mode=1)", "call RxHeapGetGlobalHeap reentrant"},
           {"asing"}, "brw p2core mutasi", [&](int side) {
               seed(side);
               g_pre.retTag[kHeapCreate][0] = 10;
               g_pre.retTag[kFreeListCreate][0] = 11;
               setMutate(kHeapCreate, 1, 1, [](int) {
                   void* ret = nullptr;
                   invokeClaim(0, [&](void* fn) {
                       ret = reinterpret_cast<void* (*)()>(fn)();
                   });
                   out("call RxHeapGetGlobalHeap reentrant ret=" +
                       ptrTag(ret) + " " + snap());
               });
               int iret = 0;
               invokeClaim(1, [&](void* fn) {
                   iret = reinterpret_cast<int (*)()>(fn)();
               });
               out("call PipelineOpen mutasi ret=" + num(iret) +
                   " " + snap());
               dumpState();
           });
}

void runP2Vector(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_Z46RxRenderStateVectorSetDefaultRenderStateVectorP19RxRenderStateVector",
         0x27BF1C},
        {"_Z34RxRenderStateVectorLoadDriverStateP19RxRenderStateVector",
         0x27C16C}};
    static const GDesc gd[] = {
        {"RwEngineInstance", 0x89A358, 8,
         "rev_RwEngineInstance", false, 0, 0},
        {"_rxPipelineGlobalsOffset", 0x89A778, 4,
         "rev__rxPipelineGlobalsOffset", false, 0, 0}};
    static const SDesc sd[] = {
        {"_Z8_rwerroriz", (void*)&rec_RwError, 0x27D308},
        {"_Z10RwErrorSetP7RwError", (void*)&rec_RwErrorSet,
         0x27D274},
        {"_ZN5CRGBAC1Ehhhh", (void*)&rec_CRGABCtor, 0x6C5998},
        {"_Z16RwRenderStateGet13RwRenderStatePv",
         (void*)&rec_RenderStateGet, 0x27D6B8}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, claims, 2, gd, 2, sd, 4,
               "brw p2vector setup"))
        return;
    auto seed = [](int side, int started) {
        putGlobFab(side, 0, 0, 21);
        putGlobVal<int>(side, 1, 0, 0x100);
        zeroFab(side, 21, 0x300);
        putVal<int>(side, 21, 0x280, started);
        // Default vector engine+0x108.
        for (int i = 0; i < 12; ++i)
            putVal<uint32_t>(side, 21, 0x108 + i * 4,
                             0x1000 + i);
        zeroFab(side, 1, 0x40);
    };
    script(c,
           {"_rwerror[sink](code=-2147483626,",
            "_rwerror[sink](code=-2147483624,",
            "CRGBACtor[sink](this=STACK,r=255,g=255,b=255,a=255,",
            "call SetDefault self ret=F21+0x264",
            "call SetDefault copy ret=F1+0x0",
            "RwRenderStateGet[sink](state=5,",
            "RwRenderStateGet[sink](state=1,",
            "RwRenderStateGet[sink](state=15,",
            "call LoadDriverState ret=F1+0x0"},
           {}, "brw p2vector dasar", [&](int side) {
               void* ret = nullptr;
               seed(side, 0);
               g_pre.retInt[kRwError][0] = 777;
               invokeClaim(0, [&](void* fn) {
                   ret = reinterpret_cast<void* (*)(void*)>(fn)(
                       nullptr);
               });
               out("call SetDefault null ret=" + ptrTag(ret) +
                   " " + snap());
               invokeClaim(0, [&](void* fn) {
                   ret = reinterpret_cast<void* (*)(void*)>(fn)(
                       fab(side, 1));
               });
               out("call SetDefault notstarted ret=" + ptrTag(ret) +
                   " " + snap());
               invokeClaim(0, [&](void* fn) {
                   ret = reinterpret_cast<void* (*)(void*)>(fn)(
                       fab(side, 21) + 0x108);
               });
               out("call SetDefault self ret=" + ptrTag(ret) +
                   " " + snap());
               seed(side, 3);
               invokeClaim(0, [&](void* fn) {
                   ret = reinterpret_cast<void* (*)(void*)>(fn)(
                       fab(side, 1));
               });
               out("call SetDefault copy ret=" + ptrTag(ret) +
                   " " + snap());
               invokeClaim(1, [&](void* fn) {
                   ret = reinterpret_cast<void* (*)(void*)>(fn)(
                       nullptr);
               });
               out("call LoadDriverState null ret=" + ptrTag(ret) +
                   " " + snap());
               seed(side, 3);
               for (int i = 0; i < 16; ++i) {
                   g_pre.retInt[kRenderStateGet][i] = i % 2;
                   g_pre.retTag[kRenderStateGet][i] = 7;
               }
               invokeClaim(1, [&](void* fn) {
                   ret = reinterpret_cast<void* (*)(void*)>(fn)(
                       fab(side, 1));
               });
               out("call LoadDriverState ret=" + ptrTag(ret) +
                   " " + snap());
               dumpState();
           });
    script(c,
           {"mutasi(mode=1)", "call LoadDriverState reentrant"},
           {"asing"}, "brw p2vector mutasi", [&](int side) {
               seed(side, 3);
               setMutate(kRenderStateGet, 1, 1, [&](int) {
                   void* ret = nullptr;
                   invokeClaim(1, [&](void* fn) {
                       ret = reinterpret_cast<void* (*)(void*)>(fn)(
                           fab(side, 2));
                   });
                   out("call LoadDriverState reentrant ret=" +
                       ptrTag(ret) + " " + snap());
               });
               void* ret = nullptr;
               invokeClaim(1, [&](void* fn) {
                   ret = reinterpret_cast<void* (*)(void*)>(fn)(
                       fab(side, 1));
               });
               out("call LoadDriverState mutasi ret=" +
                   ptrTag(ret) + " " + snap());
               dumpState();
           });
}

void runRQDraw(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_Z27RQ_Command_rqDrawNonIndexedRPc", 0x260FE8},
        {"_Z24RQ_Command_rqDrawIndexedRPc", 0x260D54},
        {"_Z33RQ_Command_rqSetVertexDescriptionRPc", 0x260C08}};
    static const GDesc gd[] = {
        {"_ZN14ES2IndexBuffer12curCPUBufferE", 0x896088, 8,
         "rev__ZN14ES2IndexBuffer12curCPUBufferE", false, 0,
         0},
        {"_ZN15ES2VertexBuffer12curCPUBufferE", 0x896068, 8,
         "rev__ZN15ES2VertexBuffer12curCPUBufferE", false, 0,
         0},
        {"RQCaps", 0x896130, 16, "rev_RQCaps", false, 0, 0},
        {"activeDesc", 0x8960A4, 0x8C, "rev_activeDesc", false,
         0, 0},
        {"invalidateActiveAttribs", 0x896060, 1,
         "rev_invalidateActiveAttribs", false, 0, 0}};
    static const SDesc sd[] = {
        {"_Z21ES2BindActiveTexturesv", (void*)&rec_BindActive,
         0x265434},
        {"glDrawArrays", (void*)&rec_GlDrawArrays, 0},
        {"glDrawElements", (void*)&rec_GlDrawElements, 0},
        {"glVertexAttribPointer", (void*)&rec_AttribPointer,
         0},
        {"glDisableVertexAttribArray",
         (void*)&rec_DisableAttrib, 0},
        {"glEnableVertexAttribArray", (void*)&rec_EnableAttrib,
         0}};
    // Batch64: memcmp/memcpy ukuran konstan di-inline
    // compiler rev (orig PLT), jadi sink libc itu asimetris
    // dan dilepas; perilaku attrib/snap tetap dibandingkan.
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, claims, 3, gd, 5, sd, 6,
               "brw rq draw setup"))
        return;
    auto seedDesc = [](int side, bool activeSame) {
        zeroGlob(side, 3);
        zeroGlob(side, 4);
        for (int i = 0; i < 7; ++i) {
            unsigned char* a = glob(side, 3) + i * 0x14;
            a[0] = (i % 2 == 0) ? 1 : 0;
            a[1] = (uint8_t)(i & 1);
            uint32_t count = 1 + i;
            uint32_t stride = 32;
            int32_t offset = i * 4;
            int32_t format = i % 6;
            std::memcpy(a + 4, &count, 4);
            std::memcpy(a + 8, &stride, 4);
            std::memcpy(a + 0xC, &offset, 4);
            std::memcpy(a + 0x10, &format, 4);
        }
        zeroFab(side, 5, 0x100);
        int32_t head = 0;
        std::memcpy(fab(side, 5), &head, 4);
        if (activeSame)
            std::memcpy(fab(side, 5) + 4, glob(side, 3), 0x8C);
        else {
            std::memcpy(fab(side, 5) + 4, glob(side, 3), 0x8C);
            fab(side, 5)[4] = 1;
            fab(side, 5)[4 + 0x14] = 1;
            fab(side, 5)[4 + 8] = 99;
        }
    };
    script(c,
           {"ES2BindActiveTextures[sink](",
            "glDrawArrays[sink](mode=4,first=10,count=9,",
            "glDrawArrays[sink](mode=6,first=10,count=4,",
            "glDrawArrays[sink](mode=6,first=14,count=4,",
            "call DrawNonIndexed mode=6",
            "glDrawElements[sink](mode=5,count=9,type=5123,indices=F10+0x16",
            // Attrib1 seed: count=2, format=1 (GL_BYTE
            // 5120), norm=1, offset=4. Want lama size=3/
            // type=5126/norm=0 adalah jalur tri-strip
            // fixup DrawIndexed (ptr=F11+0x0), bukan
            // SetVertexDescription.
            "glVertexAttribPointer[sink](index=1,size=2,type=5120,norm=1,stride=32,ptr=F11+0x4,",
            "glDrawElements[sink](mode=6,count=4,type=5123,indices=F10+0x25",
            "glEnableVertexAttribArray[sink](a=0,",
            "glVertexAttribPointer[sink](index=0,"},
           {"asing"}, "brw rq draw dasar", [&](int side) {
               putGlobFab(side, 0, 0, 10);
               putGlobFab(side, 1, 0, 11);
               zeroGlob(side, 2);
               glob(side, 2)[13] = 1;
               seedDesc(side, false);
               for (int mode = 0; mode <= 6; ++mode) {
                   zeroFab(side, 1, 0x40);
                   uint32_t vals[3] = {(uint32_t)mode, 10, 9};
                   std::memcpy(fab(side, 1), vals, sizeof vals);
                   char* p = (char*)fab(side, 1);
                   invokeClaim(0, [&](void* fn) {
                       reinterpret_cast<void (*)(char*&)>(fn)(p);
                   });
                   out("call DrawNonIndexed mode=" + num(mode) +
                       " cursor=" + ptrTag(p) + " " + snap());
               }
               for (int mode : {0, 1, 3, 6}) {
                   zeroFab(side, 1, 0x40);
                   uint32_t modeCount[2] = {(uint32_t)mode, 9};
                   int64_t offset = 16;
                   std::memcpy(fab(side, 1), modeCount, 8);
                   std::memcpy(fab(side, 1) + 8, &offset, 8);
                   char* p = (char*)fab(side, 1);
                   invokeClaim(1, [&](void* fn) {
                       reinterpret_cast<void (*)(char*&)>(fn)(p);
                   });
                   out("call DrawIndexed mode=" + num(mode) +
                       " cursor=" + ptrTag(p) + " " + snap());
               }
               // SetVertexDescription beda + invalidate.
               seedDesc(side, false);
               glob(side, 4)[0] = 1;
               char* p = (char*)fab(side, 5);
               invokeClaim(2, [&](void* fn) {
                   reinterpret_cast<void (*)(char*&)>(fn)(p);
               });
               out("call SetVertexDescription cursor=" + ptrTag(p) +
                   " " + snap());
               // Sama + head=-invalidate + cpu null: skip
               // pointer untuk atribut enabled yang sama.
               seedDesc(side, true);
               putGlobPtr(side, 1, 0, nullptr);
               int32_t head = 0;
               std::memcpy(fab(side, 5), &head, 4);
               p = (char*)fab(side, 5);
               invokeClaim(2, [&](void* fn) {
                   reinterpret_cast<void (*)(char*&)>(fn)(p);
               });
               out("call SetVertexDescription same cursor=" +
                   ptrTag(p) + " " + snap());
               dumpState();
           });
    script(c,
           {"mutasi(mode=1)", "call DrawNonIndexed reentrant"},
           {"asing"}, "brw rq draw mutasi", [&](int side) {
               putGlobFab(side, 0, 0, 10);
               putGlobFab(side, 1, 0, 11);
               zeroGlob(side, 2);
               seedDesc(side, false);
               setMutate(kBindActive, 1, 1, [&](int) {
                   zeroFab(side, 2, 0x40);
                   uint32_t vals[3] = {4, 1, 3};
                   std::memcpy(fab(side, 2), vals, sizeof vals);
                   char* p = (char*)fab(side, 2);
                   invokeClaim(0, [&](void* fn) {
                       reinterpret_cast<void (*)(char*&)>(fn)(p);
                   });
                   out("call DrawNonIndexed reentrant cursor=" +
                       ptrTag(p) + " " + snap());
               });
               zeroFab(side, 1, 0x40);
               uint32_t vals[3] = {1, 10, 9};
               std::memcpy(fab(side, 1), vals, sizeof vals);
               char* p = (char*)fab(side, 1);
               invokeClaim(0, [&](void* fn) {
                   reinterpret_cast<void (*)(char*&)>(fn)(p);
               });
               out("call DrawNonIndexed mutasi cursor=" +
                   ptrTag(p) + " " + snap());
               dumpState();
           });
}

void runRQShaderTexture(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_Z25RQ_Command_rqSelectShaderRPc", 0x262E78},
        {"_Z24RQ_Command_rqInitTextureRPc", 0x26567C}};
    static const GDesc gd[] = {
        {"_ZN9ES2Shader12activeShaderE", 0x896190, 8,
         "rev__ZN9ES2Shader12activeShaderE", false, 0, 0},
        {"es2TexPool", 0x89A1C0, 0x20, "rev_es2TexPool", false,
         0, 0},
        {"_ZN10ES2Texture16curActiveTextureE", 0x852338, 4,
         "rev__ZN10ES2Texture16curActiveTextureE", false, 0,
         0},
        {"_ZN10ES2Texture13boundTexturesE", 0x85233C, 32,
         "rev__ZN10ES2Texture13boundTexturesE", false, 0, 0},
        {"RQCaps", 0x896130, 16, "rev_RQCaps", false, 0, 0}};
    static const SDesc sd[] = {
        {"_Z14RQ_CheckThreadv", (void*)&rec_CheckThread,
         0x267D58},
        {"glUseProgram", (void*)&rec_GlUseProgram, 0},
        {"glUniform1fv", (void*)&rec_Uniform1, 0},
        {"glUniform2fv", (void*)&rec_Uniform2, 0},
        {"glUniform3fv", (void*)&rec_Uniform3, 0},
        {"glUniform4fv", (void*)&rec_Uniform4, 0},
        {"glUniformMatrix3fv", (void*)&rec_UniformMat3, 0},
        {"glUniformMatrix4fv", (void*)&rec_UniformMat4, 0},
        {"glVertexAttrib4fv", (void*)&rec_VertexAttrib4, 0},
        {"_ZN9RQTexture14GetTextureSizeEjj15RQTextureFormat",
         (void*)&rec_GetTextureSize, 0x2693CC},
        {"glGenTextures", (void*)&rec_GlGenTextures, 0},
        {"glActiveTexture", (void*)&rec_GlActiveTexture, 0},
        {"glBindTexture", (void*)&rec_GlBindTexture, 0},
        {"glTexParameteri", (void*)&rec_TexParameteri, 0},
        {"glTexParameterf", (void*)&rec_TexParameterf, 0}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, claims, 2, gd, 5, sd, 15,
               "brw rq shader texture setup"))
        return;
    auto seedShader = [](int side) {
        zeroFab(side, 1, 0x400);
        for (int i = 0; i < 8; ++i)
            putVal<int>(side, 1, 8 + i * 0x1C, 100 + i);
        putVal<int>(side, 1, 8 + 3 * 0x1C, -1);
        for (int i = 0; i < 4; ++i)
            putVal<int>(side, 1, 0x2A8 + i * 0x4C, 200 + i);
        putVal<int>(side, 1, 0x3D8, 300);
        putVal<uint32_t>(side, 1, 0x3EC, 13);
        putGlobFab(side, 0, 0, 2);
    };
    auto buildPayload = [](int side) {
        zeroFab(side, 5, 0x800);
        char* base = (char*)fab(side, 5);
        char* p = base;
        void* shader = fab(side, 1);
        std::memcpy(p, &shader, 8);
        p += 8;
        auto align = [&]() {
            uintptr_t v = reinterpret_cast<uintptr_t>(p);
            p = reinterpret_cast<char*>((v + 7) & ~uintptr_t(7));
        };
        auto put32 = [&](int32_t v) {
            std::memcpy(p, &v, 4);
            p += 4;
        };
        auto putFloats = [&](int n, float start) {
            for (int i = 0; i < n; ++i) {
                float v = start + i;
                std::memcpy(p, &v, 4);
                p += 4;
            }
        };
        // type 0..5 dengan index, type7, type6, akhir 8.
        // Batch65 akar timeout: payload type0 lama 12
        // byte (8 float + pad 4) padahal claim maju 8,
        // stream desync -> subcommand sampah/loop.
        // Indeks matrix 4/5 lama di luar mBindings[4]
        // (loc bones/sampah); pakai indeks 0/1.
        for (int type = 0; type <= 5; ++type) {
            put32(type);
            put32(type == 4 ? 0 : type == 5 ? 1 : type);
            align();
            // Batch66: type1 slot payload 8 byte
            // (producer Apply numVals=2), bukan 16;
            // orig FAULT desync di type2 batch65.
            int bytes = type <= 1 ? 8
                        : type <= 3 ? 16
                                    : 64;
            putFloats(bytes / 4, type * 10.0f);
        }
        put32(7);
        put32(0); // field index dibaca, binding tidak
        align();
        putFloats(4, 70);
        put32(6);
        put32(2); // count
        // Producer SetBonesConstant: sub, count,
        // QueueAlign8(), data, terminator. Sub mulai
        // sejajar 8, jadi data tepat sesudah align
        // (type6+8). Pad 8 ekstra lama menggeser data
        // (orig baca 0,0,80.. batch66); consumer rev
        // diperbaiki ke Align8(countPtr+4).
        align();
        putFloats(8, 80);
        put32(8);
        return (size_t)(p - base);
    };
    script(c,
           {"RQ_CheckThread[sink](", "glUseProgram[sink](a=13,",
            "glUniform1fv[sink](loc=100,count=1,",
            "glUniform2fv[sink](loc=101,count=1,",
            "glUniform3fv[sink](loc=102,count=1,",
            "glUniformMatrix3fv[sink](loc=200,count=1,transpose=0,",
            "glUniformMatrix4fv[sink](loc=201,count=1,transpose=0,",
            "glVertexAttrib4fv[sink](index=3,",
            "glUniform4fv[sink](loc=300,count=2,",
            "RQTextureGetTextureSize[sink](w=64,h=32,fmt=3,ret=8192,",
            "glBindTexture[sink](target=3553,tex=44,",
            "glTexParameteri[sink](target=3553,pname=10241,v=9729,",
            "glTexParameterf[sink](target=3553,pname=34046,",
            "glGenTextures[sink](n=1,",
            "call InitTexture gen"},
           {"asing", "glUniform4fv[sink](loc=-1"},
           "brw rq shader texture dasar", [&](int side) {
               seedShader(side);
               buildPayload(side);
               char* p = (char*)fab(side, 5);
               invokeClaim(0, [&](void* fn) {
                   reinterpret_cast<void (*)(char*&)>(fn)(p);
               });
               out("call SelectShader cursor=" + ptrTag(p) + " " +
                   snap());
               // Sama aktif: tanpa glUseProgram kedua.
               buildPayload(side);
               p = (char*)fab(side, 5);
               invokeClaim(0, [&](void* fn) {
                   reinterpret_cast<void (*)(char*&)>(fn)(p);
               });
               out("call SelectShader same cursor=" + ptrTag(p) +
                   " " + snap());
               // InitTexture exact pool hit.
               zeroFab(side, 3, 0x100);
               putVal<uint32_t>(side, 3, 8, 64);
               putVal<uint32_t>(side, 3, 0xC, 32);
               putVal<uint32_t>(side, 3, 0x14, 3);
               zeroGlob(side, 1);
               putVal<uint32_t>(side, 4, 0, 4096);
               putVal<uint32_t>(side, 4, 4, 41);
               putVal<uint32_t>(side, 4, 8, 8192);
               putVal<uint32_t>(side, 4, 0xC, 44);
               putVal<uint32_t>(side, 4, 0x10, 16384);
               putVal<uint32_t>(side, 4, 0x14, 45);
               putGlobVal<uint32_t>(side, 1, 0xC, 3);
               putGlobFab(side, 1, 0x10, 4);
               putGlobVal<uint32_t>(side, 1, 0x1C, 28672);
               putGlobVal<uint32_t>(side, 2, 0, 9);
               zeroGlob(side, 3);
               zeroGlob(side, 4);
               glob(side, 4)[7] = 1;
               for (int i = 0; i < 4; ++i)
                   g_pre.retInt[kGetTextureSize][i] = 8192;
               zeroFab(side, 6, 0x40);
               void* tex = fab(side, 3);
               std::memcpy(fab(side, 6), &tex, 8);
               p = (char*)fab(side, 6);
               invokeClaim(1, [&](void* fn) {
                   reinterpret_cast<void (*)(char*&)>(fn)(p);
               });
               out("call InitTexture exact cursor=" + ptrTag(p) +
                   " " + snap());
               // Near hit.
               putGlobVal<uint32_t>(side, 1, 0xC, 1);
               putVal<uint32_t>(side, 4, 0, 10000);
               putVal<uint32_t>(side, 4, 4, 46);
               putGlobVal<uint32_t>(side, 1, 0x1C, 10000);
               p = (char*)fab(side, 6);
               invokeClaim(1, [&](void* fn) {
                   reinterpret_cast<void (*)(char*&)>(fn)(p);
               });
               out("call InitTexture near cursor=" + ptrTag(p) +
                   " " + snap());
               // Miss -> gen.
               putGlobVal<uint32_t>(side, 1, 0xC, 0);
               g_pre.retInt[kGlGenTextures][0] = 99;
               glob(side, 4)[7] = 0;
               p = (char*)fab(side, 6);
               invokeClaim(1, [&](void* fn) {
                   reinterpret_cast<void (*)(char*&)>(fn)(p);
               });
               out("call InitTexture gen cursor=" + ptrTag(p) +
                   " " + snap());
               dumpState();
           });
    script(c,
           {"mutasi(mode=1)", "call InitTexture reentrant"},
           {"asing"}, "brw rq shader texture mutasi",
           [&](int side) {
               seedShader(side);
               buildPayload(side);
               setMutate(kCheckThread, 1, 1, [&](int) {
                   zeroFab(side, 3, 0x100);
                   putVal<uint32_t>(side, 3, 8, 64);
                   putVal<uint32_t>(side, 3, 0xC, 32);
                   putVal<uint32_t>(side, 3, 0x14, 3);
                   zeroGlob(side, 1);
                   putGlobVal<uint32_t>(side, 2, 0, 5);
                   zeroGlob(side, 3);
                   zeroGlob(side, 4);
                   for (int i = 0; i < 4; ++i)
                       g_pre.retInt[kGetTextureSize][i] = 8192;
                   g_pre.retInt[kGlGenTextures][0] = 88;
                   zeroFab(side, 6, 0x40);
                   void* tex = fab(side, 3);
                   std::memcpy(fab(side, 6), &tex, 8);
                   char* p = (char*)fab(side, 6);
                   invokeClaim(1, [&](void* fn) {
                       reinterpret_cast<void (*)(char*&)>(fn)(p);
                   });
                   out("call InitTexture reentrant cursor=" +
                       ptrTag(p) + " " + snap());
               });
               char* p = (char*)fab(side, 5);
               invokeClaim(0, [&](void* fn) {
                   reinterpret_cast<void (*)(char*&)>(fn)(p);
               });
               out("call SelectShader mutasi cursor=" + ptrTag(p) +
                   " " + snap());
               dumpState();
           });
}

void runPipeInitTerm(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_Z29_rxOpenGLAllInOnePipelineTermP14RxPipelineNode",
         0x2CDA24},
        {"_Z29_rxOpenGLAllInOnePipelineInitP14RxPipelineNode",
         0x2CD92C}};
    static const GDesc gd[] = {
        {"_rwOpenGLPrimConvTbl", 0x89B320, 28,
         "rev__rwOpenGLPrimConvTbl", false, 0, 0},
        {"_rwOpenGLVertexArrayEnabled", 0x89B33C, 4,
         "rev__rwOpenGLVertexArrayEnabled", false, 0, 0},
        {"_rwOpenGLNormalArrayEnabled", 0x89B340, 4,
         "rev__rwOpenGLNormalArrayEnabled", false, 0, 0},
        {"_rwOpenGLColorArrayEnabled", 0x89B344, 4,
         "rev__rwOpenGLColorArrayEnabled", false, 0, 0},
        {"_rwOpenGLTexCoordArrayEnabled", 0x89B348, 8,
         "rev__rwOpenGLTexCoordArrayEnabled", false, 0, 0},
        {"_rwOpenGLLightingEnabled", 0x89B2E0, 4,
         "rev__rwOpenGLLightingEnabled", false, 0, 0},
        {"_rwOpenGLColorMaterialEnabled", 0x89B2E4, 4,
         "rev__rwOpenGLColorMaterialEnabled", false, 0, 0},
        {"RwEngineInstance", 0x89A358, 8,
         "rev_RwEngineInstance", false, 0, 0},
        {"_ZL26openglAllInOneInitRefCount", 0x89B354, 4,
         "rev__ZL26openglAllInOneInitRefCount", true, 0, 0}};
    static const SDesc sd[] = {
        {"_Z15emu_glIsEnabledj", (void*)&rec_EmuIsEnabled,
         0x24E890},
        {"_Z13emu_glDisablej", (void*)&rec_EmuDisable,
         0x24E5F8},
        {"_Z29_rwOpenGLSetActiveTextureUnith",
         (void*)&rec_SetActiveUnit, 0x24049C}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, claims, 2, gd, 9, sd, 3,
               "brw pipe init term setup"))
        return;
    auto seed = [](int side, uint32_t ref) {
        for (int i = 0; i < 9; ++i) zeroGlob(side, i);
        putGlobFab(side, 4, 0, 20);
        putVal<int>(side, 20, 0, 1);
        putGlobVal<int>(side, 5, 0, 1);
        putGlobVal<int>(side, 6, 0, 1);
        putGlobFab(side, 7, 0, 21);
        zeroFab(side, 21, 0x300);
        putVal<void*>(side, 21, 0x248,
                      reinterpret_cast<void*>(&rec_EngineMalloc));
        putVal<void*>(side, 21, 0x250,
                      reinterpret_cast<void*>(&rec_EngineFree));
        putGlobVal<uint32_t>(side, 8, 0, ref);
    };
    script(c,
           {"emu_glIsEnabled[sink](cap=32884,",
            "engineMalloc[sink](n=32,ret=F20+0x0,",
            "_rwOpenGLSetActiveTextureUnit[sink](unit=0,",
            "call PipelineInit again ret=1",
            "call PipelineTerm ref2",
            "emu_glDisable[sink](a=2903,",
            "emu_glDisable[sink](a=2896,",
            "engineFree[sink](p=F20+0x0,"},
           {"asing"}, "brw pipe init term dasar", [&](int side) {
               seed(side, 0);
               for (int i = 0; i < 16; ++i)
                   g_pre.retInt[kEmuIsEnabled][i] = i % 2;
               g_pre.retTag[kEngineMalloc][0] = 20;
               int ret = 0;
               invokeClaim(1, [&](void* fn) {
                   ret = reinterpret_cast<int (*)(void*)>(fn)(
                       fab(side, 1));
               });
               out("call PipelineInit ret=" + num(ret) + " " +
                   snap());
               invokeClaim(1, [&](void* fn) {
                   ret = reinterpret_cast<int (*)(void*)>(fn)(
                       fab(side, 1));
               });
               out("call PipelineInit again ret=" + num(ret) +
                   " " + snap());
               invokeClaim(0, [&](void* fn) {
                   reinterpret_cast<void (*)(void*)>(fn)(
                       fab(side, 1));
                   out("call PipelineTerm ref2 " + snap());
               });
               invokeClaim(0, [&](void* fn) {
                   reinterpret_cast<void (*)(void*)>(fn)(
                       fab(side, 1));
                   out("call PipelineTerm ref1 " + snap());
               });
               dumpState();
           });
    script(c,
           {"mutasi(mode=1)", "call PipelineInit reentrant"},
           {"asing"}, "brw pipe init term mutasi", [&](int side) {
               seed(side, 0);
               g_pre.retTag[kEngineMalloc][0] = 20;
               setMutate(kEmuIsEnabled, 1, 1, [&](int) {
                   int ret = 0;
                   invokeClaim(1, [&](void* fn) {
                       ret = reinterpret_cast<int (*)(void*)>(fn)(
                           fab(side, 1));
                   });
                   out("call PipelineInit reentrant ret=" + num(ret) +
                       " " + snap());
               });
               int ret = 0;
               invokeClaim(1, [&](void* fn) {
                   ret = reinterpret_cast<int (*)(void*)>(fn)(
                       fab(side, 1));
               });
               out("call PipelineInit mutasi ret=" + num(ret) +
                   " " + snap());
               dumpState();
           });
}

void runLightingCallbacks(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_ZL34openglDefaultWorldSectorLightingCBPv", 0x2CC4F0},
        {"_Z40_rxOpenGLDefaultAllInOneAtomicLightingCBPv",
         0x2CBC2C}};
    static const GDesc gd[] = {
        {"RwEngineInstance", 0x89A358, 8,
         "rev_RwEngineInstance", false, 0, 0}};
    static const SDesc sd[] = {
        {"_Z21_rwOpenGLLightsEnablei", (void*)&rec_LightsEnable,
         0x2CC850},
        {"_Z33_rwOpenGLLightsGlobalLightsEnable11RpLightFlag",
         (void*)&rec_LightsGlobal, 0x2CC8D8},
        {"_Z31_rwOpenGLLightsLocalLightEnablePK7RpLight",
         (void*)&rec_LightsLocal, 0x2CCC48},
        {"_Z13RwFrameGetLTMP7RwFrame", (void*)&rec_FrameGetLTM,
         0x26FE10},
        {"_Z30RpAtomicGetWorldBoundingSphereP8RpAtomic",
         (void*)&rec_AtomicSphere, 0x2B9C80}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, claims, 2, gd, 1, sd, 5,
               "brw lighting callbacks setup"))
        return;
    auto makeLight = [](int side, int idx, uint8_t flags,
                        uint16_t stamp) {
        zeroFab(side, idx, 0x100);
        putVal<uint8_t>(side, idx, 2, flags);
        putFab(side, idx, 8, 23);
        putVal<float>(side, idx, 0x28, 5.0f);
        putVal<uint16_t>(side, idx, 0x60, stamp);
    };
    auto seed = [&](int side, bool lit) {
        putGlobFab(side, 0, 0, 21);
        zeroFab(side, 21, 0x100);
        putFab(side, 21, 8, 22);
        putVal<uint16_t>(side, 21, 0x12, 10);
        zeroFab(side, 22, 0x100);
        putVal<uint8_t>(side, 22, 0x10, lit ? 0x20 : 0);
        // Object/atomic F1, world F22, list head +0x90.
        zeroFab(side, 1, 0x100);
        putFab(side, 1, 0x30, 22);
        // World sector node F6 -> light F3, node F7 -> F4.
        zeroFab(side, 6, 0x40);
        zeroFab(side, 7, 0x40);
        makeLight(side, 3, 2, 0);
        makeLight(side, 4, 1, 0);
        putFab(side, 1, 0x90, 6);
        putVal<void*>(side, 1, 0x98, fab(side, 1) + 0x90);
        putFab(side, 6, 0, 7);
        putVal<void*>(side, 6, 8, fab(side, 1) + 0x90);
        putFab(side, 6, 0x10, 3);
        putVal<void*>(side, 7, 0, fab(side, 1) + 0x90);
        putFab(side, 7, 8, 6);
        putFab(side, 7, 0x10, 4);
        // Atomic outer node F8 -> inner F2; inner list
        // F9->light F3(flags1), F10->light F4(stamp sama),
        // F11->null.
        zeroFab(side, 2, 0x100);
        zeroFab(side, 8, 0x40);
        zeroFab(side, 9, 0x40);
        zeroFab(side, 10, 0x40);
        zeroFab(side, 11, 0x40);
        makeLight(side, 3, 1, 0);
        makeLight(side, 4, 1, 11);
        putFab(side, 1, 0x90, 8);
        putVal<void*>(side, 1, 0x98, fab(side, 1) + 0x90);
        putVal<void*>(side, 8, 0, fab(side, 1) + 0x90);
        putVal<void*>(side, 8, 8, fab(side, 1) + 0x90);
        putFab(side, 8, 0x10, 2);
        putFab(side, 2, 0x90, 9);
        putVal<void*>(side, 2, 0x98, fab(side, 2) + 0x90);
        putFab(side, 9, 0, 10);
        putVal<void*>(side, 9, 8, fab(side, 2) + 0x90);
        putFab(side, 9, 0x10, 3);
        putFab(side, 10, 0, 11);
        putFab(side, 10, 8, 9);
        putFab(side, 10, 0x10, 4);
        putVal<void*>(side, 11, 0, fab(side, 2) + 0x90);
        putFab(side, 11, 8, 10);
        putVal<void*>(side, 11, 0x10, nullptr);
        zeroFab(side, 24, 0x40);
        float ltm[16] = {1, 0, 0, 0, 0, 1, 0, 0,
                         0, 0, 1, 0, 10, 20, 30, 1};
        std::memcpy(fab(side, 24), ltm, sizeof ltm);
        zeroFab(side, 25, 0x20);
        float sphere[4] = {10, 20, 30, 2};
        std::memcpy(fab(side, 25), sphere, sizeof sphere);
        g_pre.retTag[kFrameGetLTM][0] = 24;
        g_pre.retTag[kAtomicSphere][0] = 25;
        g_pre.retInt[kLightsGlobal][0] = 0;
        g_pre.retInt[kLightsLocal][0] = 1;
    };
    script(c,
           {"_rwOpenGLLightsEnable[sink](enable=0,",
            "_rwOpenGLLightsGlobalLightsEnable[sink](flags=2,",
            "_rwOpenGLLightsLocalLightEnable[sink](light=F3+0x0,",
            "_rwOpenGLLightsEnable[sink](enable=1,",
            "_rwOpenGLLightsGlobalLightsEnable[sink](flags=1,",
            "RpAtomicGetWorldBoundingSphere[sink](p=F1+0x0,",
            "call AtomicLightingCB lit"},
           {"asing"}, "brw lighting callbacks dasar",
           [&](int side) {
               seed(side, false);
               // World sector list terpisah dari atomic:
               // seed() memasang atomic list; untuk sector
               // pasang ulang node F6/F7.
               auto sectorList = [&]() {
                   makeLight(side, 3, 2, 0);
                   makeLight(side, 4, 1, 0);
                   zeroFab(side, 6, 0x40);
                   zeroFab(side, 7, 0x40);
                   putFab(side, 1, 0x90, 6);
                   putVal<void*>(side, 1, 0x98,
                                 fab(side, 1) + 0x90);
                   putFab(side, 6, 0, 7);
                   putVal<void*>(side, 6, 8, fab(side, 1) + 0x90);
                   putFab(side, 6, 0x10, 3);
                   putVal<void*>(side, 7, 0, fab(side, 1) + 0x90);
                   putFab(side, 7, 8, 6);
                   putFab(side, 7, 0x10, 4);
               };
               sectorList();
               invokeClaim(0, [&](void* fn) {
                   reinterpret_cast<void (*)(void*)>(fn)(
                       fab(side, 1));
                   out("call WorldSectorLightingCB unlit " +
                       snap());
               });
               seed(side, true);
               sectorList();
               invokeClaim(0, [&](void* fn) {
                   reinterpret_cast<void (*)(void*)>(fn)(
                       fab(side, 1));
                   out("call WorldSectorLightingCB lit " + snap());
               });
               seed(side, false);
               invokeClaim(1, [&](void* fn) {
                   reinterpret_cast<void (*)(void*)>(fn)(
                       fab(side, 1));
                   out("call AtomicLightingCB unlit " + snap());
               });
               seed(side, true);
               invokeClaim(1, [&](void* fn) {
                   reinterpret_cast<void (*)(void*)>(fn)(
                       fab(side, 1));
                   out("call AtomicLightingCB lit " + snap());
               });
               seed(side, true);
               putVal<void*>(side, 21, 8, nullptr);
               invokeClaim(1, [&](void* fn) {
                   reinterpret_cast<void (*)(void*)>(fn)(
                       fab(side, 1));
                   out("call AtomicLightingCB noworld " + snap());
               });
               dumpState();
           });
    script(c,
           {"mutasi(mode=1)", "call WorldSectorLightingCB reentrant"},
           {"asing"}, "brw lighting callbacks mutasi",
           [&](int side) {
               seed(side, true);
               setMutate(kLightsGlobal, 1, 1, [&](int) {
                   invokeClaim(0, [&](void* fn) {
                       reinterpret_cast<void (*)(void*)>(fn)(
                           fab(side, 1));
                       out("call WorldSectorLightingCB reentrant " +
                           snap());
                   });
               });
               invokeClaim(1, [&](void* fn) {
                   reinterpret_cast<void (*)(void*)>(fn)(
                       fab(side, 1));
                   out("call AtomicLightingCB mutasi " + snap());
               });
               dumpState();
           });
}

} // namespace batchrw

DT_TEST(renderware, brw_renderstate,
        "_Z10ResetBlendv",
        "_Z38_rwOpenGLInvalidateRStateCachedTexturev",
        "_Z23RwOpenGLSetStencilClearj",
        "_Z25_rwOpenGLRenderStateClosev",
        "_Z23_rwOpenGLGetRenderState13RwRenderStatePv") {
    batchrw::runRenderState(c);
}
DT_TEST(renderware, brw_baintogl,
        "_Z18RwRasterSetKeepCPUb",
        "_Z24_rwOpenGLCameraEndUpdatePvS_i",
        "_Z24_rwOpenGLRasterSubRasterPvS_i",
        "_Z22_rwOpenGLRasterDestroyPvS_i") {
    batchrw::runBaIntoGl(c);
}
DT_TEST(renderware, brw_emu_target,
        "_Z23emu_SetAltTargetTexturev",
        "_Z26emu_SetShadowTargetTexturev",
        "_Z19emu_SetAltRTGradingRK8RQVectorS1_S1_") {
    batchrw::runEmuTarget(c);
}
DT_TEST(renderware, brw_misc, "_Z12emu_Shutdownv",
        "_Z18PerformanceWarningPKciS0_",
        "_Z22emu_CustomShaderCreatePKcS0_",
        "_Z22emu_CustomShaderDeletePv") {
    batchrw::runMisc(c);
}
DT_TEST(renderware, brw_im3d,
        "_Z38_rwIm3DCreatePlatformTransformPipelinePP10RxPipeline",
        "_Z36_rwIm3DCreatePlatformRenderPipelinesP21rwIm3DRenderPipelines",
        "_Z39_rwIm3DDestroyPlatformTransformPipelinePP10RxPipeline",
        "_Z37_rwIm3DDestroyPlatformRenderPipelinesP21rwIm3DRenderPipelines") {
    batchrw::runIm3D(c);
}
DT_TEST(renderware, brw_stalac_pipe, "_Z15StalacTiteAllocj",
        "_Z15StalacMiteAllocj",
        "_Z21_rwRenderPipelineOpenPvii",
        "_Z22_rwRenderPipelineClosePvii") {
    batchrw::runStalacPipe(c);
}
DT_TEST(renderware, brw_es2shader,
        "_ZN9ES2Shader9SetActiveEv", "_ZN9ES2ShaderD1Ev",
        "_ZN9ES2ShaderD2Ev", "_ZN9ES2ShaderD0Ev",
        "_ZN9ES2Shader12CheckCompileEjjPKc") {
    batchrw::runES2Shader(c);
}
DT_TEST(renderware, brw_es2texture,
        "_ZN10ES2Texture18BindActiveTexturesEv",
        "_ZN10ES2TextureD2Ev", "_ZN10ES2TextureD0Ev") {
    batchrw::runES2Texture(c);
}
DT_TEST(renderware, brw_emushader,
        "_ZN9EmuShader9RecompileEv",
        "_ZN9EmuShaderC1EPKcS1_", "_ZN9EmuShaderC2EPKcS1_",
        "_ZN9EmuShaderD1Ev", "_ZN9EmuShaderD2Ev",
        "_Z19emu_ShutdownShadersv") {
    batchrw::runEmuShader(c);
}
DT_TEST(renderware, brw_texturedb,
        "_ZN22TextureDatabaseRuntime6UnloadEv",
        "_ZN20TextureDatabaseEntry6DeleteEv",
        "_ZN20TextureDatabaseEntry7LoadPNGEPKc",
        "_ZN22TextureDatabaseRuntime14DeleteTexturesEj") {
    batchrw::runTextureDb(c);
}
DT_TEST(renderware, brw_lights_basic,
        "_Z21_rwOpenGLLightsEnablei",
        "_Z20_rwOpenGLLightsClosev",
        "_Z19_rwOpenGLLightsOpenv",
        "_Z36_rwOpenGLLightsSetMaterialPropertiesPK10RpMaterialj") {
    batchrw::runLightsBasic(c);
}
DT_TEST(renderware, brw_lights_global_local,
        "_Z33_rwOpenGLLightsGlobalLightsEnable11RpLightFlag",
        "_Z31_rwOpenGLLightsLocalLightEnablePK7RpLight") {
    batchrw::runLightsGlobalLocal(c);
}
DT_TEST(renderware, brw_baim2d,
        "_ZL20OpenGLIm2DRenderLineP14RwOpenGLVertexiii",
        "_ZL24OpenGLIm2DRenderTriangleP14RwOpenGLVertexiiii",
        "_Z26SetupScreenSpaceProjectionv") {
    batchrw::runBaIm2D(c);
}
DT_TEST(renderware, brw_p2core, "_Z19RxHeapGetGlobalHeapv",
        "_Z15_rxPipelineOpenv",
        "_Z17RxPipelineExecuteP10RxPipelinePvi") {
    batchrw::runP2Core(c);
}
DT_TEST(renderware, brw_p2vector,
        "_Z46RxRenderStateVectorSetDefaultRenderStateVectorP19RxRenderStateVector",
        "_Z34RxRenderStateVectorLoadDriverStateP19RxRenderStateVector") {
    batchrw::runP2Vector(c);
}
DT_TEST(renderware, brw_rq_draw,
        "_Z27RQ_Command_rqDrawNonIndexedRPc",
        "_Z24RQ_Command_rqDrawIndexedRPc",
        "_Z33RQ_Command_rqSetVertexDescriptionRPc") {
    batchrw::runRQDraw(c);
}
DT_TEST(renderware, brw_rq_shader_texture,
        "_Z25RQ_Command_rqSelectShaderRPc",
        "_Z24RQ_Command_rqInitTextureRPc") {
    batchrw::runRQShaderTexture(c);
}
DT_TEST(renderware, brw_pipe_init_term,
        "_Z29_rxOpenGLAllInOnePipelineTermP14RxPipelineNode",
        "_Z29_rxOpenGLAllInOnePipelineInitP14RxPipelineNode") {
    batchrw::runPipeInitTerm(c);
}
DT_TEST(renderware, brw_lighting_callbacks,
        "_ZL34openglDefaultWorldSectorLightingCBPv",
        "_Z40_rxOpenGLDefaultAllInOneAtomicLightingCBPv") {
    batchrw::runLightingCallbacks(c);
}
