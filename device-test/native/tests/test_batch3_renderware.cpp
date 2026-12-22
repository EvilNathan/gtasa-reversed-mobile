// Differential A/B BATCH3 RenderWare: 53 simbol, 9 case.
// HEAD 33c6557 saat ditulis; verified 12.636/18.265,
// ADB offline.
//
// Audit TERAMATI (ledger + regex DT_TEST gen_includes.py):
// RenderWare 2.341 baris, verified 818, sisa reversed belum
// terklaim sesudah batch2 = 90 baris. File ini mengklaim 53
// simbol di bawah; sisa sesudah file ini 37 baris. Tiap
// simbol tepat 1 baris ledger, status `reversed`, subsystem
// RenderWare, literal mangled di DT_TEST dan body case,
// dipanggil + dibedakan oracle log sink + return + snapshot
// hash ternormalisasi + model-check hadir/absen.
//
// Sudut sah batch2: callee direct-bl yang verified/terklaim
// atau terklaim batch ini jalan ASLI kedua sisi (orig->orig,
// rev->rev_), tidak di-patch; setup memverifikasi fn klaim/
// callee orig = base+alamat ledger persis, fn rev ada.
// Rantai batch-ini: RasterCreate->_rwOpenGLGetRasterFormat
// (terklaim), D3D8->_rwD3D8PixelToRGB (terklaim),
// AssignShader/ShaderListCompile->Select (batch ini) +
// Evaluate/ReevaluateLightingFlags (terklaim), skin CB->
// SetBones (terklaim, emu_SkinSetMatrices sink),
// LoadEntries->LoadEntry (terklaim), LoadDataFile->
// GetTotalSize (terklaim), LoadThumbs->LoadDataFile
// (batch ini), Reload/Load->SortEntries/GetRWTexture/
// LoadFullTexture (terklaim; qsort semantik libc asli),
// FlushTriPlantBuffer->DrawTriPlants (batch ini),
// _UpdateLocTris/_Process->Add/RemoveLocTris (batch ini)
// ->CPlantLocTri::Add/Release (terklaim). Sink PLT/GOT di
// seberang batas (termasuk di dalam callee asli) diganti
// perekam identik kedua DSO; isi seberang sink TIDAK
// diklaim. Slot GOT disaring R_AARCH64_JUMP_SLOT/GLOB_DAT;
// setup gagal eksplisit bila slot sink orig tidak menunjuk
// target ledger (atau null untuk UND/libc), slot sink/global
// hilang di salah satu DSO, global rev hilang, atau storage
// global tumpang-tindih. Global orig di-seed in-place
// base+alamat, rev via rev_<nama> (static rev__ZL.../
// rev__ZZ...); disimpan + dipulihkan utuh sesudah case.
//
// Ditolak per simbol batch1/2 tetap ditolak, TIDAK diklaim:
// _rwGLHandleBlend (karenanya _rwOpenGLSetRenderState/
// NoExtras yang direct-bl ke sana juga tidak diklaim; hanya
// sink di MatFX/custom-car/renderCB), _rxChaseDependencies,
// SetTargetCoords, emu_DropAltRenderTarget,
// InitializeShaderCloset, RQ_CheckError/rqBuildShader
// (trap), rqSwapBuffers/rqDebugMarker/rqCleanup,
// ES2RQShaderBinding::Setup, ES2BindActiveTextures,
// RQTexture D0, HeapFreeBlocksNewEntry,
// RxRenderStateVectorGetDefaultRenderStateVector,
// TextureDatabaseRuntime::FullyLoad (inlined di Load;
// badannya sendiri tidak diklaim), textureCompare,
// WorldSectorRender, PipelineInit x2,
// openglDefaultAtomicReinstanceCB, DrawStored (hanya sink),
// customCarPipelineSetupAtomicCB, CCustomBuildingRenderer
// Initialise/Shutdown, _CalcDistanceSqrToEntity (karenanya
// _ColEntityCache_Update/PreUpdate/Update tidak diklaim),
// CPlantMgr cache add/remove, ClumpAtomicGtaStreamRead,
// _rwOpenGLRasterRenderFast, GraphicsThread (loop dispatch
// tidak langsung; tidak diklaim gelombang ini),
// RenderQueue::Initialize. Gate/skeleton/seberang sink
// tidak diklaim.
//
// Fabrikasi perekam dinyatakan eksplisit: stream/file
// sekuensial (RwStreamRead/OS_FileRead menyalin byte skrip
// berurutan, return = byte tersalin / 0 sukses-1 gagal;
// OS_FileSetPosition hanya dicatat, kursor skrip yang
// menentukan), FindChunk menulis versi 0x36003, Create-
// TextureData sret NativeTextureInfo preset, setjmp preset
// 0/1 (longjmp asli TIDAK dijalankan; jalur error PNG
// difabrikasi dari return kedua), png_get_IHDR/PLTE/tRNS
// menulis preset, OS_FileOpen/FileMgr menulis handle
// fabrikasi + ReadLine baris preset, sscanf/strcat/strlen/
// atoi/strchr/strncmp/strcmp/strstr/strcpy/strdup/memcpy/
// memmove/memset/snprintf/qsort semantik libc asli,
// rand preset per urutan + srand dicatat, glGen* menulis id
// preset, glGetIntegerv/RenderStateGet/DescribeMipLevel
// menulis preset, TransformPoints menyalin lokal->dunia,
// GetTrianglePoint menulis titik preset, LoadEntries/
// LoadThumbs/LoadDataOffsets sebagai sink di caller
// Reload/Load hanya preset return (isi fabrikasi tidak
// mengisi db; SortEntries jalan asli atas state seed),
// callback/private-data/virtual fabrikasi mencatat slot +
// argumen (Select: 4 float pertama argumen vektor dibaca
// perekam), allocator engine/memFuncs/malloc mengembalikan
// fabrikasi preset. NativeTextureWrite: byte unused[4]
// tak-terinisialisasi yang di-stream hanya dicatat
// tag+panjang, tidak di-hash. Mutasi perekam sekali per
// skrip + reentransi claim bersarang di tiap case; hasil
// sink ditangkap sebelum mutasi.
//
// Bukti badan: disasm/dynsym/relokasi libGTASA.so ab39a4ce
// (SHA-256 ab39a4ce9f3e83ef8a54e7772b42fd86772ab720e30eb4f
// 50ce38fb79a073355), alamat+ukuran sama ledger; hash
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
namespace batch3rw {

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
constexpr size_t kFabSize = 0x1000;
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
    kPalQuantInit,kPalQuantTerm,kPalQuantAdd,kPalQuantResolve,kPalQuantMatch,kFrameLTM,kFrustum,kMultMatrix,kRTViewport,kGetRenderState,kDescribeMip,kReadPixels,kOrtho,kGetNumComp,kCreateTexData,kStreamWrite,kStreamWriteHdr,kStreamSkip,kTextureSetMask,kRasterDestroy2,kImageAlloc2,kGetTexSize,kWrappedComp,kSetEnvMap,kResetEnvMap,kMatrixCreate,kMatrixDestroy,kMatrixMultiply,kApplyMatrix,kShareResource,kMobileEffect2,kSetRenderState,kSetRenderStateNE,kDrawStored,kGlIsEnabled,kSetTexMatrix,kSkinGetSkin,kSkinHierarchy,kSkinWeights,kSkinIndices,kArraysLock,kArraysUnlock,kPrepareMatrix,kVertexArray,kGenericBlend,kSkinSetMatrices,kAlphaModulate,kInitShaderCache,kGlBegin2,kGlVertex3f2,kGlTexCoord2f2,kGlEndInternal,kFileMgrOpen,kFileMgrReadLine,kFileMgrClose,kSscanf,kStrcat,kStrlen,kAtoi,kStrchr,kStrncmp,kQsort,kRand,kSrand,kOSFileOpen,kOSFileSize,kOSFileWrite,kLoadEntriesSink,kLoadThumbsSink,kLoadOffsetsSink,kContainerDtor,kStreamOpen,kStreamClose,kStreamWriteInt32,kPngCreateWrite,kPngCreateRead,kPngCreateInfo,kPngSetLongjmp,kPngDestroyWrite,kPngDestroyRead,kPngSetWriteFn,kPngSetReadFn,kPngSetIHDR,kPngGetIHDR,kPngSetPLTE,kPngGetPLTE,kPngSetTRNS,kPngGetTRNS,kPngGetValid,kPngWriteInfo,kPngSetPacking,kPngWriteImage,kPngWriteEnd,kPngReadInfo,kPngReadImage,kPngReadEnd,kPngStrip16,kPngExpandGray,kPngFiller,kPngGrayToRgb,kSetjmp,kTieDestroy,kLightTieDestroy,kFreeResEntry,kPluginDeInit,kAllocResEntry,kGlColor4fv,kArraysDrawStored,kArraysDrawSep,kEnableAlphaMod,kDisableAlphaMod,kLightsMaterial,kSetReflMap,kSetEnvMapTex,kResetEnvMap2,kGetAtomicId,kRxPipelineCreate,kRxPipelineLock,kRxPipelineUnlock,kRxPipelineDestroy,kRxAddFragment,kRxFindNode,kRxSetRenderCb,kRxSetInstanceCb,kRxNodeDefGet,kTextureRead,kGetDatabase,kRegisterDb,kFrameTranslate,kMatrixUpdate,kGeomForAllMat,kFxQuality,kTransformPoints,kTestSphereBox,kAllocateMatrix,kBoxSet,kBoxRecalc,kSphereSet,kUpdateMatrix,kProcTriAdded,kCreatesPlants,kCreatesObjects,kGetTriPoint,kClumpRender,kMatrixRotate,kRenderStateSet,kHAnimIndex,kMatrixTranslate,kFrameUpdateObj,kGetAnimHier,kGetMatrixArray,kWeaponInfo,kWeaponSkill,kGunFlashAlpha,kResetGunFlash,kGlActiveTex,kGlBindTex,kGlBindFb,kGlBindRb,kGlCheckFb,kGlClear2,kGlFbRenderbuffer,kGlFbTexture,kGlGenFb,kGlGenRb,kGlGenTex,kGlRbStorage,kGlTexParam,kATC1,kATC3,kATC1A,kATC5,kWrappedComp2,kGuardAcquire,kGuardRelease,kGetGlobalColor,kGetMaterialDirty,kSetMaterialDirty,kGetGlobalColorDirty,kAmbientColor,kAmbientDirty,kCurViewMat,kMaterialParam,kCameraPos,kCurObjectMat,kFogDirty,kCurTexMat,kFogColor,kFogSetDirty,kEnvMapCoef,kCamPosDirty,kCurProjMat,kCamPosSetDirty,kSkinMatrices,kFogParams,kSkinMatDirty,kSkinVecCount,kGetLightByType2,kCb,kEngineStrcpy,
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
    "TextureAnnihilate", "RtPNGImageRead","PalQuantInit","PalQuantTerm","PalQuantAdd","PalQuantResolve","PalQuantMatch","FrameLTM","Frustum","MultMatrix","RTViewport","GetRenderState","DescribeMip","ReadPixels","Ortho","GetNumComp","CreateTexData","StreamWrite","StreamWriteHdr","StreamSkip","TextureSetMask","RasterDestroy2","ImageAlloc2","GetTexSize","WrappedComp","SetEnvMap","ResetEnvMap","MatrixCreate","MatrixDestroy","MatrixMultiply","ApplyMatrix","ShareResource","MobileEffect2","SetRenderState","SetRenderStateNE","DrawStored","GlIsEnabled","SetTexMatrix","SkinGetSkin","SkinHierarchy","SkinWeights","SkinIndices","ArraysLock","ArraysUnlock","PrepareMatrix","VertexArray","GenericBlend","SkinSetMatrices","AlphaModulate","InitShaderCache","GlBegin2","GlVertex3f2","GlTexCoord2f2","GlEndInternal","FileMgrOpen","FileMgrReadLine","FileMgrClose","Sscanf","Strcat","Strlen","Atoi","Strchr","Strncmp","Qsort","Rand","Srand","OSFileOpen","OSFileSize","OSFileWrite","LoadEntriesSink","LoadThumbsSink","LoadOffsetsSink","ContainerDtor","StreamOpen","StreamClose","StreamWriteInt32","PngCreateWrite","PngCreateRead","PngCreateInfo","PngSetLongjmp","PngDestroyWrite","PngDestroyRead","PngSetWriteFn","PngSetReadFn","PngSetIHDR","PngGetIHDR","PngSetPLTE","PngGetPLTE","PngSetTRNS","PngGetTRNS","PngGetValid","PngWriteInfo","PngSetPacking","PngWriteImage","PngWriteEnd","PngReadInfo","PngReadImage","PngReadEnd","PngStrip16","PngExpandGray","PngFiller","PngGrayToRgb","Setjmp","TieDestroy","LightTieDestroy","FreeResEntry","PluginDeInit","AllocResEntry","GlColor4fv","ArraysDrawStored","ArraysDrawSep","EnableAlphaMod","DisableAlphaMod","LightsMaterial","SetReflMap","SetEnvMapTex","ResetEnvMap2","GetAtomicId","RxPipelineCreate","RxPipelineLock","RxPipelineUnlock","RxPipelineDestroy","RxAddFragment","RxFindNode","RxSetRenderCb","RxSetInstanceCb","RxNodeDefGet","TextureRead","GetDatabase","RegisterDb","FrameTranslate","MatrixUpdate","GeomForAllMat","FxQuality","TransformPoints","TestSphereBox","AllocateMatrix","BoxSet","BoxRecalc","SphereSet","UpdateMatrix","ProcTriAdded","CreatesPlants","CreatesObjects","GetTriPoint","ClumpRender","MatrixRotate","RenderStateSet","HAnimIndex","MatrixTranslate","FrameUpdateObj","GetAnimHier","GetMatrixArray","WeaponInfo","WeaponSkill","GunFlashAlpha","ResetGunFlash","GlActiveTex","GlBindTex","GlBindFb","GlBindRb","GlCheckFb","GlClear2","GlFbRenderbuffer","GlFbTexture","GlGenFb","GlGenRb","GlGenTex","GlRbStorage","GlTexParam","ATC1","ATC3","ATC1A","ATC5","WrappedComp2","GuardAcquire","GuardRelease","GetGlobalColor","GetMaterialDirty","SetMaterialDirty","GetGlobalColorDirty","AmbientColor","AmbientDirty","CurViewMat","MaterialParam","CameraPos","CurObjectMat","FogDirty","CurTexMat","FogColor","FogSetDirty","EnvMapCoef","CamPosDirty","CurProjMat","CamPosSetDirty","SkinMatrices","FogParams","SkinMatDirty","SkinVecCount","GetLightByType2","Cb","EngineStrcpy"};
int g_count[kNumSinks] = {};
unsigned char g_seq[16384] = {};
size_t g_seqLen = 0;
size_t g_seqPos = 0;
void setSeq(const void* p, size_t n) {
    if (n > sizeof g_seq) n = sizeof g_seq;
    if (p && n) std::memcpy(g_seq, p, n);
    g_seqLen = n; g_seqPos = 0;
}
void setSeqStr(const char* s) { setSeq(s, s ? std::strlen(s) : 0); }
size_t seqRead(void* dst, size_t n) {
    size_t avail = g_seqPos < g_seqLen ? g_seqLen - g_seqPos : 0;
    size_t k = n < avail ? n : avail;
    if (dst && k) std::memcpy(dst, g_seq + g_seqPos, k);
    g_seqPos += k;
    return k;
}
uint32_t g_findVer = 0x36003;
bool g_virtFloat = false;
const char* g_lines[8] = {};
int g_nLines = 0;
int g_linePos = 0;
void setLines(const char* const* lines, int n) {
    g_nLines = n > 8 ? 8 : n; g_linePos = 0;
    for (int i = 0; i < g_nLines; ++i) g_lines[i] = lines[i];
}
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
// Batch66: png_create_write/read_struct_2 arg pertama
// const char* versi ("1.6.34"); recPU memotongnya ke
// low32 pointer (image batch65 a=615981844/352266788).
template <int S>
void* rec_PngCreate(const char* ver, void*, void*, void*,
                    void*, void*, void*) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[S];
    void* ret = retPtr(S);
    logSink(S, "ver=" + strTag(ver) +
                   ",ret=" + ptrTag(ret));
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
    if (ver) *ver = g_findVer;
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
    logSink(kStreamRead, "s=" + ptrTag(s) + ",buf=" + ptrTag(buf) +
                             ",n=" + num(n) +
                             ",ret=" + num(ret) +
                             ",pos=" + num((long long)g_seqPos));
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
int rec_FileRead(void* file, void* dst, int n) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 1;
    ++g_count[kFileRead];
    size_t got = n > 0 ? seqRead(dst, (size_t)n) : 0;
    int ret = (n >= 0 && got == (size_t)n) ? 0 : 1;
    logSink(kFileRead, "file=" + ptrTag(file) +
                           ",dst=" + ptrTag(dst) +
                           ",n=" + num(n) + ",ret=" + num(ret) +
                           ",pos=" + num((long long)g_seqPos));
    maybeMutate(kFileRead);
    return ret;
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
void rec_GetPNGFilename(char* outBuf, const char* name) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kGetPNGFilename];
    if (outBuf) std::strcpy(outBuf, "fab.png");
    logSink(kGetPNGFilename, "out=" + ptrTag(outBuf) +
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
    std::string bs;
    if (g_virtFloat && b >= 0x10000) {
        const float* f = reinterpret_cast<const float*>(b);
        bs = "f(" + fhex(f[0]) + "," + fhex(f[1]) + "," +
             fhex(f[2]) + "," + fhex(f[3]) + ")";
    } else {
        bs = ptrTag((void*)b);
    }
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
                           ",b=" + bs +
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


// ---- recorder batch3 tambahan (fabrikasi dinyatakan) ----
template <int S> float recF0() {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0.0f;
    ++g_count[S];
    float ret = 0.25f * (float)(retInt(S) + 1);
    logSink(S, "ret=" + fhex(ret));
    maybeMutate(S);
    return ret;
}
template <int S> void recVPFloat(void* p, float f, int a) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[S];
    logSink(S, "p=" + ptrTag(p) + ",f=" + fhex(f) + ",a=" + num(a));
    maybeMutate(S);
}
int rec_DescribeMip(int a, int b, int c, int d, int* w, int* h,
                    int* st) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[kDescribeMip];
    int ret = retInt(kDescribeMip);
    if (w) *w = 8;
    if (h) *h = 4;
    if (st) *st = 32;
    logSink(kDescribeMip, "a=" + num(a) + ",b=" + num(b) +
                              ",c=" + num(c) + ",d=" + num(d) +
                              ",ret=" + num(ret));
    maybeMutate(kDescribeMip);
    return ret;
}
void rec_CreateTexData(void* sret, int id, void* raster) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kCreateTexData];
    unsigned char* o = reinterpret_cast<unsigned char*>(sret);
    if (o) {
        std::memset(o, 0, 0x18);
        o[0] = 2; o[1] = 0; o[2] = 1;
        *reinterpret_cast<uint16_t*>(o + 4) = 8;
        *reinterpret_cast<uint16_t*>(o + 6) = 4;
        *reinterpret_cast<uint32_t*>(o + 8) = 3;
        *reinterpret_cast<uint32_t*>(o + 0xC) = 64;
        *reinterpret_cast<void**>(o + 0x10) = retPtr(kCreateTexData);
    }
    logSink(kCreateTexData, "id=" + num(id) +
                                ",raster=" + ptrTag(raster));
    maybeMutate(kCreateTexData);
}
int rec_Setjmp(void* buf) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[kSetjmp];
    int ret = retInt(kSetjmp);
    logSink(kSetjmp, "buf=" + ptrTag(buf) + ",ret=" + num(ret));
    maybeMutate(kSetjmp);
    return ret;
}
void* rec_PngSetLongjmp(void* png, void* fn, size_t n) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kPngSetLongjmp];
    void* ret = retPtr(kPngSetLongjmp);
    logSink(kPngSetLongjmp, "png=" + ptrTag(png) +
                                ",fn=" + ptrTag(fn) +
                                ",n=" + num((long long)n) +
                                ",ret=" + ptrTag(ret));
    maybeMutate(kPngSetLongjmp);
    return ret;
}
void rec_PngGetIHDR(void* png, void* info, uint32_t* w, uint32_t* h,
                    int* bd, int* ct, int* it, int* comp, int* filt) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kPngGetIHDR];
    if (w) *w = 4;
    if (h) *h = 2;
    if (bd) *bd = 8;
    if (ct) *ct = retInt(kPngGetIHDR);
    if (it) *it = 0;
    if (comp) *comp = 0;
    if (filt) *filt = 0;
    logSink(kPngGetIHDR, "png=" + ptrTag(png) +
                             ",info=" + ptrTag(info) +
                             ",ct=" + num(ct ? *ct : -1));
    maybeMutate(kPngGetIHDR);
}
void rec_PngGetPLTE(void* png, void* info, void** pal, int* nump) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kPngGetPLTE];
    if (pal) *pal = retPtr(kPngGetPLTE);
    if (nump) *nump = 4;
    logSink(kPngGetPLTE, "png=" + ptrTag(png) +
                             ",info=" + ptrTag(info));
    maybeMutate(kPngGetPLTE);
}
void rec_PngGetTRNS(void* png, void* info, void** trans, int* numt,
                    void** vals) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kPngGetTRNS];
    if (trans) *trans = retPtr(kPngGetTRNS);
    if (numt) *numt = 3;
    if (vals) *vals = nullptr;
    logSink(kPngGetTRNS, "png=" + ptrTag(png) +
                             ",info=" + ptrTag(info));
    maybeMutate(kPngGetTRNS);
}
int rec_OSFileOpen(int area, void** out, const char* name, int access) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 1;
    ++g_count[kOSFileOpen];
    int ret = retInt(kOSFileOpen);
    if (out) *out = retPtr(kOSFileOpen);
    logSink(kOSFileOpen, "area=" + num(area) +
                             ",name=" + strTag(name) +
                             ",access=" + num(access) +
                             ",ret=" + num(ret));
    maybeMutate(kOSFileOpen);
    return ret;
}
int rec_OSFileWrite(void* file, const void* buf, int n) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 1;
    ++g_count[kOSFileWrite];
    std::string bytes;
    if (buf && n > 0)
        bytes = hashTag(reinterpret_cast<const unsigned char*>(buf),
                        (size_t)(n > 256 ? 256 : n));
    logSink(kOSFileWrite, "file=" + ptrTag(file) +
                              ",buf=" + ptrTag(buf) +
                              ",n=" + num(n) + ",h=" + bytes);
    maybeMutate(kOSFileWrite);
    return retInt(kOSFileWrite);
}
void* rec_FileMgrOpen(const char* name, const char* mode) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kFileMgrOpen];
    void* ret = retPtr(kFileMgrOpen);
    logSink(kFileMgrOpen, "name=" + strTag(name) +
                              ",mode=" + strTag(mode) +
                              ",ret=" + ptrTag(ret));
    maybeMutate(kFileMgrOpen);
    return ret;
}
int rec_FileMgrReadLine(void* file, char* buf, int n) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[kFileMgrReadLine];
    int ret = 0;
    if (g_linePos < g_nLines && buf && n > 1) {
        std::strncpy(buf, g_lines[g_linePos], (size_t)n - 1);
        buf[n - 1] = 0;
        ++g_linePos;
        ret = 1;
    }
    logSink(kFileMgrReadLine, "file=" + ptrTag(file) +
                                  ",buf=" + ptrTag(buf) +
                                  ",n=" + num(n) +
                                  ",ret=" + num(ret) +
                                  ",line=" + strTag(buf));
    maybeMutate(kFileMgrReadLine);
    return ret;
}
int rec_Sscanf(const char* s, const char* fmt, ...) {
    bool active_ = recActive();
    RecGuard guard_;
    if (!active_) {
        initRealLibc();
        if (!g_real.vsscanfFn) return 0;
        va_list ap;
        va_start(ap, fmt);
        int r = g_real.vsscanfFn(s, fmt, ap);
        va_end(ap);
        return r;
    }
    ++g_count[kSscanf];
    va_list ap;
    va_start(ap, fmt);
    int ret = (s && fmt) ? std::vsscanf(s, fmt, ap) : 0;
    va_end(ap);
    logSink(kSscanf, "s=" + strTag(s) + ",fmt=" + strTag(fmt) +
                         ",ret=" + num(ret));
    maybeMutate(kSscanf);
    return ret;
}
char* rec_Strcat(char* d, const char* s) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return realStrcat(d, s);
    ++g_count[kStrcat];
    if (d && s) realStrcat(d, s);
    logSink(kStrcat, "d=" + ptrTag(d) + ",s=" + strTag(s));
    maybeMutate(kStrcat);
    return d;
}
size_t rec_Strlen(const char* s) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return realStrlen(s);
    ++g_count[kStrlen];
    size_t ret = s ? realStrlen(s) : 0;
    logSink(kStrlen, "s=" + strTag(s) +
                         ",ret=" + num((long long)ret));
    maybeMutate(kStrlen);
    return ret;
}
int rec_Atoi(const char* s) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return realAtoi(s);
    ++g_count[kAtoi];
    int ret = s ? realAtoi(s) : 0;
    logSink(kAtoi, "s=" + strTag(s) + ",ret=" + num(ret));
    maybeMutate(kAtoi);
    return ret;
}
char* rec_Strchr(const char* s, int ch) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return realStrchr(s, ch);
    ++g_count[kStrchr];
    char* ret = s ? const_cast<char*>(realStrchr(s, ch)) : nullptr;
    logSink(kStrchr, "s=" + strTag(s) + ",ch=" + num(ch) +
                         ",hit=" + num(ret ? 1 : 0));
    maybeMutate(kStrchr);
    return ret;
}
int rec_Strncmp(const char* a, const char* b, size_t n) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return realStrncmp(a, b, n);
    ++g_count[kStrncmp];
    int ret = (a && b) ? realStrncmp(a, b, n) : 0;
    logSink(kStrncmp, "a=" + strTag(a) + ",b=" + strTag(b) +
                          ",n=" + num((long long)n) +
                          ",ret=" + num(ret));
    maybeMutate(kStrncmp);
    return ret;
}
void rec_Qsort(void* base, size_t n, size_t sz,
               int (*cmp)(const void*, const void*)) {
    bool active_ = recActive();
    RecGuard guard_;
    if (!active_) {
        initRealLibc();
        if (g_real.qsortFn) g_real.qsortFn(base, n, sz, cmp);
        return;
    }
    ++g_count[kQsort];
    if (base && cmp && n > 1 && sz)
        std::qsort(base, n, sz, cmp);
    logSink(kQsort, "base=" + ptrTag(base) +
                        ",n=" + num((long long)n) +
                        ",sz=" + num((long long)sz));
    maybeMutate(kQsort);
}
int rec_Rand() {
    bool active_ = recActive();
    RecGuard guard_;
    if (!active_) {
        initRealLibc();
        return g_real.randFn ? g_real.randFn() : 0;
    }
    ++g_count[kRand];
    int ret = retInt(kRand) & 0x7FFF;
    logSink(kRand, "ret=" + num(ret));
    maybeMutate(kRand);
    return ret;
}
void rec_Srand(unsigned seed) {
    bool active_ = recActive();
    RecGuard guard_;
    if (!active_) {
        initRealLibc();
        if (g_real.srandFn) g_real.srandFn(seed);
        return;
    }
    ++g_count[kSrand];
    logSink(kSrand, "seed=" + num((long long)seed));
    maybeMutate(kSrand);
}
template <int S> void rec_GlGen(int n, uint32_t* ids) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[S];
    if (ids)
        for (int i = 0; i < n && i < 4; ++i)
            ids[i] = (uint32_t)(100 + retInt(S) + i);
    logSink(S, "n=" + num(n) + ",ids=" + ptrTag(ids));
    maybeMutate(S);
}
// RwStreamWrite mengembalikan RwStream*; recorder void
// membuat claim membaca x0 sisa log (ret sampah asimetris
// NativeWrite batch66). Sama untuk WriteInt32.
void* rec_StreamWrite(void* s, const void* buf, uint32_t n) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return s;
    ++g_count[kStreamWrite];
    std::string h = (buf && n)
        ? hashTag(reinterpret_cast<const unsigned char*>(buf),
                  n > 256 ? 256 : n)
        : std::string("-");
    logSink(kStreamWrite, "s=" + ptrTag(s) +
                              ",buf=" + ptrTag(buf) +
                              ",n=" + num(n) + ",h=" + h);
    maybeMutate(kStreamWrite);
    return s;
}
void* rec_StreamWriteInt32(void* s, const int* v, uint32_t n) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return s;
    ++g_count[kStreamWriteInt32];
    logSink(kStreamWriteInt32,
            "s=" + ptrTag(s) + ",v=" + num(v ? *v : -999) +
                ",n=" + num(n));
    maybeMutate(kStreamWriteInt32);
    return s;
}
// _rwStreamWriteVersionedChunkHeader mengembalikan int
// yang diperiksa claim; recVIIII void = ret sampah.
int rec_StreamWriteHdr(void* s, int type, int size,
                       uint32_t version, uint32_t build) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[kStreamWriteHdr];
    int ret = retInt(kStreamWriteHdr);
    logSink(kStreamWriteHdr,
            "s=" + ptrTag(s) + ",type=" + num(type) +
                ",size=" + num(size) +
                ",ver=" + num((long long)version) +
                ",build=" + num((long long)build) +
                ",ret=" + num(ret));
    maybeMutate(kStreamWriteHdr);
    return ret;
}
// Pointer heap asli (png/pipeline) tidak boleh dilog
// low32/asing: alamat heap beda antar sisi bukan
// perilaku claim.
std::string heapTag(const void* p) {
    std::string s = ptrTag(p);
    return s == "asing" ? std::string("heap") : s;
}
void rec_PngSetIHDR(void* png, void* info, uint32_t w,
                    uint32_t h, int depth, int color,
                    int interlace, int compression,
                    int filter) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kPngSetIHDR];
    logSink(kPngSetIHDR,
            "png=" + heapTag(png) + ",info=" + heapTag(info) +
                ",w=" + num((long long)w) +
                ",h=" + num((long long)h) +
                ",depth=" + num(depth) +
                ",color=" + num(color) +
                ",inter=" + num(interlace) +
                ",comp=" + num(compression) +
                ",filter=" + num(filter));
    maybeMutate(kPngSetIHDR);
}
void* rec_RxAddFragment(void* pipe, uint32_t* idx,
                        void* nodeDef, ...) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return nullptr;
    ++g_count[kRxAddFragment];
    void* ret = retPtr(kRxAddFragment);
    logSink(kRxAddFragment,
            "p=" + heapTag(pipe) + ",idx=" + ptrTag(idx) +
                ",node=" + ptrTag(nodeDef) +
                ",ret=" + ptrTag(ret));
    maybeMutate(kRxAddFragment);
    return ret;
}
// Batch67 diag ba: log 16 float matriks paralel penuh.
// Batch66 hanya snapx g7@35 (elemen 8 orig -0.125, rev
// 0); tanpa isi penuh belum terbukti orig menulis
// [8]/[9], [12]/[13], atau keduanya, jadi source
// BaIntoGl belum diubah.
void rec_MultMatrix(const float* m) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kMultMatrix];
    std::string v = "p=" + ptrTag(m) + ",m=";
    for (int i = 0; i < 16; ++i) {
        if (i) v += "/";
        v += m ? fhex(m[i]) : std::string("-");
    }
    logSink(kMultMatrix, v);
    maybeMutate(kMultMatrix);
}
// Callback fabrikasi generik: log argumen, preset return.
long rec_Cb(void* a, void* b, long c, long d) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return 0;
    ++g_count[kCb];
    long ret = retInt(kCb);
    logSink(kCb, "a=" + ptrTag(a) + ",b=" + ptrTag(b) +
                     ",c=" + ptrTag((void*)c) +
                     ",d=" + ptrTag((void*)d) +
                     ",ret=" + num(ret));
    maybeMutate(kCb);
    return ret;
}


void rec_TransformPoints(void* dst, int n, const void* mat,
                         const void* src) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kTransformPoints];
    if (dst && src && n > 0 && n < 16)
        std::memcpy(dst, src, (size_t)n * 12);
    logSink(kTransformPoints, "dst=" + ptrTag(dst) +
                                  ",n=" + num(n) +
                                  ",mat=" + ptrTag(mat) +
                                  ",src=" + ptrTag(src));
    maybeMutate(kTransformPoints);
}
void rec_GetTriPoint(void* self, float* out, int idx) {
    bool active_ = recActive(); RecGuard guard_; if (!active_) return;
    ++g_count[kGetTriPoint];
    if (out) { out[0] = 1.0f + idx; out[1] = 2.0f; out[2] = 3.0f; }
    logSink(kGetTriPoint, "self=" + ptrTag(self) +
                              ",out=" + ptrTag(out) +
                              ",idx=" + num(idx));
    maybeMutate(kGetTriPoint);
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
        g_seqLen = 0; g_seqPos = 0; g_findVer = 0x36003;
        g_virtFloat = false; g_nLines = 0; g_linePos = 0;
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
void seedEngine(int side, int eng) {
    zeroFab(side, eng, 0x300);
    putPtr(side, eng, 0x248, (void*)&rec_EngineMalloc);
    putPtr(side, eng, 0x250, (void*)&recVP<kEngineFree>);
    putPtr(side, eng, 0x268, (void*)&rec_EngineMalloc);
    putPtr(side, eng, 0x270, (void*)&recVP<kEngineFree>);
    putPtr(side, eng, 0x1E0, (void*)&rec_Strcpy);
}
void seedMemFuncs(int side, int mf) {
    zeroFab(side, mf, 0x40);
    putPtr(side, mf, 0x00, (void*)&rec_EngineMalloc);
    putPtr(side, mf, 0x08, (void*)&recVP<kEngineFree>);
    putPtr(side, mf, 0x10, (void*)&rec_EngineMalloc);
    putPtr(side, mf, 0x18, (void*)&rec_EngineMalloc);
}
#define NARR(a) (int)(sizeof(a) / sizeof((a)[0]))
void seedRaster(int side, int idx, uint8_t ctype, uint8_t cfmt,
                int w, int h, int depth, int stride) {
    zeroFab(side, idx, 0x300);
    putFab(side, idx, 0x00, idx);          // parent=self
    putFab(side, idx, 0x08, 12);           // cpPixels
    putFab(side, idx, 0x10, 13);           // palette
    putVal<int>(side, idx, 0x18, w);
    putVal<int>(side, idx, 0x1C, h);
    putVal<int>(side, idx, 0x20, depth);
    putVal<int>(side, idx, 0x24, stride);
    putVal<uint8_t>(side, idx, 0x2C, ctype);
    putVal<uint8_t>(side, idx, 0x2E, cfmt);
    putVal<int>(side, idx, 0x30, w);
    putVal<int>(side, idx, 0x34, h);
    putFab(side, idx, 0x80, 14);           // ext (RasterExtOffset=0x80)
    zeroFab(side, 14, 0x40);
    putFab(side, 14, 0x00, 15);            // ext.tex
    zeroFab(side, 15, 0x40);               // tex vptr=g_vt
    putFab(side, 14, 0x20, 16);            // ext.rt
    zeroFab(side, 16, 0x40);
}
void seedImage(int side, int idx, int w, int h, int depth,
               int stride) {
    zeroFab(side, idx, 0x40);
    putVal<int>(side, idx, 0x04, w);
    putVal<int>(side, idx, 0x08, h);
    putVal<int>(side, idx, 0x0C, depth);
    putVal<int>(side, idx, 0x10, stride);
    putFab(side, idx, 0x18, 17);
    putFab(side, idx, 0x20, 18);
}

// A. BaIntoGl/BaConvGl 6
void runBa(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_Z23_rwOpenGLRasterSetImagePvS_i", 0x23E0AC},
        {"_Z26_rwOpenGLCameraBeginUpdatePvS_i", 0x23ED98},
        {"_Z20_rwOpenGLCameraClearPvS_i", 0x23F03C},
        {"_Z19_rwOpenGLRasterLockPvS_i", 0x23F3A0},
        {"_Z21_rwOpenGLRasterUnlockPvS_i", 0x23F6C8},
        {"_Z21_rwOpenGLRasterCreatePvS_i", 0x23FD34}};
    static const GDesc gd[] = {
        {"dgGGlobals", 0x8900F8, 16, "rev_dgGGlobals", false, 0, 0},
        {"RasterExtOffset", 0x890108, 4, "rev_RasterExtOffset", false, 0, 0},
        {"oldTarget", 0x890110, 8, "rev_oldTarget", false, 0, 0},
        {"keepingCPU", 0x890118, 1, "rev_keepingCPU", false, 0, 0},
        {"renderQueue", 0x89A238, 8, "rev_renderQueue", false, 0, 0},
        {"RwEngineInstance", 0x89A358, 8, "rev_RwEngineInstance", false, 0, 0},
        {"_ZN14RQRenderTarget8selectedE", 0x89A308, 8,
         "rev__ZN14RQRenderTarget8selectedE", false, 0, 0},
        {"_ZZ26_rwOpenGLCameraBeginUpdatePvS_iE7projMat", 0x8520D0, 64,
         "rev__ZN12_GLOBAL__N_114parallelMatrixE", true, 0, 0}};
    static const SDesc sd[] = {
        {"_Z10RwErrorSetP7RwError", (void*)&recVP<kRwErrorSet>, 0x27D274},
        {"_Z8_rwerroriz", (void*)&rec_RwError, 0x27D308},
        {"_Z12RwRasterLockP8RwRasterhi", (void*)&rec_RasterLock, 0x272F18},
        {"_Z14RwRasterUnlockP8RwRaster", (void*)&recIP<kRasterUnlock>, 0x272954},
        {"_Z21RwRasterUnlockPaletteP8RwRaster", (void*)&recIP<kUnlockPalette>, 0x272AE4},
        {"_Z15_rwPalQuantInitP10rwPalQuant", (void*)&recIP<kPalQuantInit>, 0x23CCA4},
        {"_Z15_rwPalQuantTermP10rwPalQuant", (void*)&recVP<kPalQuantTerm>, 0x23CDBC},
        {"_Z19_rwPalQuantAddImageP10rwPalQuantP7RwImagef", (void*)&recVPP<kPalQuantAdd>, 0x23BBAC},
        {"_Z21_rwPalQuantMatchImagePhiiiP10rwPalQuantP7RwImage", (void*)&recIP<kPalQuantMatch>, 0x23C920},
        {"_Z25_rwPalQuantResolvePaletteP6RwRGBAiP10rwPalQuant", (void*)&recVPI<kPalQuantResolve>, 0x23C0D8},
        {"memcpy", (void*)&rec_Memcpy, 0},
        {"_Z13RwFrameGetLTMP7RwFrame", (void*)&recPP<kFrameLTM>, 0x26FE10},
        {"_Z13emu_glFrustumdddddd", (void*)&recVDDD<kFrustum>, 0x24DFEC},
        {"_Z16emu_glMatrixModej", (void*)&recVU<kMatrixMode>, 0x24D8DC},
        {"_Z17emu_glMultMatrixfPKf", (void*)&rec_MultMatrix, 0x24DAF8},
        {"_Z18emu_glLoadIdentityv", (void*)&recV0<kLoadIdentity>, 0x24DA30},
        {"_ZN14RQRenderTarget6SelectEPS_b", (void*)&rec_RTSelect, 0x266024},
        {"_ZN14RQRenderTarget8ViewportEiijj", (void*)&recVIIII<kRTViewport>, 0x269728},
        {"_Z11emu_glClearj", (void*)&recVU<kGlClear>, 0x24EAC0},
        {"_Z12emu_glEnablej", (void*)&recVU<kGlEnable>, 0x24E374},
        {"_Z13emu_glDisablej", (void*)&recVU<kGlDisable>, 0x24E5F8},
        {"_Z13emu_glScissoriiii", (void*)&recVIIII<kGlScissor>, 0x24EB2C},
        {"_Z14OS_MutexObtainPv", (void*)&recVP<kMutexObtain>, 0x31B5A0},
        {"_Z15OS_MutexReleasePv", (void*)&recVP<kMutexRelease>, 0x31B5B4},
        {"_Z16emu_glClearColorffff", (void*)&recVFFFF<kGlClearColor>, 0x24EAFC},
        {"_Z23_rwOpenGLGetRenderState13RwRenderStatePv", (void*)&rec_RenderStateGet, 0x240E68},
        {"_Z30_rwOpenGLGetEngineWindowHeightv", (void*)&recI0<kEngineWinH>, 0x2431B8},
        {"_ZN11RenderQueue5FlushEv", (void*)&recVP<kQueueFlush>, 0x267878},
        {"_ZN11RenderQueue7ProcessEv", (void*)&recIP<kQueueProcess>, 0x2677D4},
        {"_Z16emu_glReadPixelsiiiijjPv", (void*)&recVIIII<kReadPixels>, 0x247E98},
        {"_Z25_rwOpenGLDescribeMipLeveliiiiPiS_S_", (void*)&rec_DescribeMip, 0x242EB8},
        {"_Z11emu_glOrthodddddd", (void*)&recVDDD<kOrtho>, 0x24E0BC},
        {"_Z14emu_glViewportiiii", (void*)&recVIIII<kGlViewport>, 0x24E9B4},
        {"_ZN9RQTexture6CreateE15RQTextureFormatjjb", (void*)&rec_RQTextureCreate, 0x265438},
        {"_ZNK9RQTexture16GetNumComponentsEv", (void*)&recIP<kGetNumComp>, 0x269704},
        {"_ZN14RQRenderTarget6CreateEjj17RQTargetColorType17RQTargetDepthType",
         (void*)&rec_RTCreate, 0x265D88},
        {"_Z30_rwOpenGLGetEngineZBufferDepthv", (void*)&recI0<kNextPow2>, 0x2431BC}};
    static const RDesc rd[] = {
        {"_Z24_rwOpenGLGetRasterFormatPvS_i", 0x23FBD4, false}};
    Sides s; SavedGlobals saved;
    if (!setup(c, s, saved, claims, NARR(claims), gd, NARR(gd), sd,
               NARR(sd), rd, NARR(rd), "b3rw ba setup")) return;
    auto seed = [](int side) {
        zeroGlob(side, 0); seedMemFuncs(side, 20);
        putGlobFab(side, 0, 8, 20);
        putGlobVal<int>(side, 1, 0, 0x80);
        putGlobFab(side, 2, 0, 16);
        putGlobVal<uint8_t>(side, 3, 0, 1);
        putGlobFab(side, 4, 0, 5); seedQueue(side, 5, 6, true, true);
        seedEngine(side, 7); putGlobFab(side, 5, 0, 7);
        putGlobFab(side, 6, 0, 16);
        zeroGlob(side, 7); putGlobVal<float>(side, 7, 60, 1.0f);
        seedRaster(side, 1, 0, 0x05, 4, 2, 32, 16);
        seedImage(side, 2, 4, 2, 32, 16);
        // camera F3, frame F4, LTM F8
        zeroFab(side, 3, 0xC0); putFab(side, 3, 0x08, 4);
        putFab(side, 3, 0x80, 1);
        putVal<int>(side, 3, 0x28, 1);
        putVal<float>(side, 3, 0x90, 2.0f);
        putVal<float>(side, 3, 0x94, 1.0f);
        putVal<float>(side, 3, 0xA0, 0.25f);
        putVal<float>(side, 3, 0xA4, -0.5f);
        putVal<float>(side, 3, 0xA8, 0.5f);
        putVal<float>(side, 3, 0xAC, 100.0f);
        zeroFab(side, 8, 0x40);
        for (int i = 0; i < 16; ++i)
            putVal<float>(side, 8, i * 4, (i % 5 == 0) ? 1.0f : 0.125f * i);
        zeroFab(side, 9, 0x40);
        putVal<uint32_t>(side, 9, 0, 0xFF804020u);
    };
    using Fn3 = int (*)(void*, void*, int);
    script(c, {"call SetImage", "call BeginUpdate", "call CameraClear",
               "call RasterLock", "call RasterUnlock", "call RasterCreate"},
           {"asing"}, "b3rw ba dasar", [&](int side) {
        seed(side);
        g_pre.retTag[kRasterLock][0] = 12;
        g_pre.retTag[kFrameLTM][0] = 8;
        g_pre.retInt[kDescribeMip][0] = 1;
        g_pre.retTag[kEngineMalloc][0] = 21;
        g_pre.retTag[kRTCreate][0] = 16;
        int r;
        invokeClaim(0, [&](void* fn){ r = ((Fn3)fn)(fab(side,1), fab(side,2), 0); });
        out("call SetImage ret=" + num(r) + " " + snap());
        seed(side); g_pre.retTag[kFrameLTM][0] = 8;
        invokeClaim(1, [&](void* fn){ r = ((Fn3)fn)(nullptr, fab(side,3), 0); });
        out("call BeginUpdate ret=" + num(r) + " " + snap());
        seed(side); putVal<int>(side, 3, 0x28, 2);
        g_pre.retTag[kFrameLTM][0] = 8;
        invokeClaim(1, [&](void* fn){ r = ((Fn3)fn)(nullptr, fab(side,3), 0); });
        out("call BeginUpdate parallel ret=" + num(r) + " " + snap());
        seed(side); g_pre.retInt[kEngineWinH][0] = 480;
        invokeClaim(2, [&](void* fn){ r = ((Fn3)fn)(fab(side,3), fab(side,9), 7); });
        out("call CameraClear ret=" + num(r) + " " + snap());
        seed(side); g_pre.retInt[kDescribeMip][0] = 1;
        g_pre.retTag[kEngineMalloc][0] = 21;
        putPtr(side, 1, 0x08, nullptr);
        zeroFab(side, 10, 0x10);
        invokeClaim(3, [&](void* fn){ r = ((Fn3)fn)(fab(side,10), fab(side,1), 3); });
        out("call RasterLock ret=" + num(r) + " " + snap());
        seed(side); putVal<uint16_t>(side, 1, 0x40, 4);
        g_pre.retTag[kRQTextureCreate][0] = 15;
        invokeClaim(4, [&](void* fn){ r = ((Fn3)fn)(nullptr, fab(side,1), 0); });
        out("call RasterUnlock ret=" + num(r) + " " + snap());
        seed(side); g_pre.retTag[kRTCreate][0] = 16;
        zeroFab(side, 11, 0x100);
        putVal<int>(side, 11, 0, 8); putVal<int>(side, 11, 4, 4);
        putVal<int>(side, 11, 8, 32); putVal<int>(side, 11, 12, 0x505);
        invokeClaim(5, [&](void* fn){ r = ((Fn3)fn)(fab(side,1), fab(side,11), 5); });
        out("call RasterCreate ret=" + num(r) + " " + snap());
        dumpState();
    });
    script(c, {"mutasi(mode=1)", "call BeginUpdate reentrant"},
           {"asing"}, "b3rw ba mutasi", [&](int side) {
        seed(side); g_pre.retTag[kFrameLTM][0] = 8;
        g_pre.retTag[kFrameLTM][1] = 8;
        setMutate(kMatrixMode, 1, 1, [&](int) {
            invokeClaim(1, [&](void* fn){
                int r = ((Fn3)fn)(nullptr, fab(side,3), 0);
                out("call BeginUpdate reentrant ret=" + num(r) + " " + snap());
            });
        });
        invokeClaim(1, [&](void* fn){
            int r = ((Fn3)fn)(nullptr, fab(side,3), 0);
            out("call BeginUpdate mutasi ret=" + num(r) + " " + snap());
        });
        dumpState();
    });
}

// B. NativeTexture 6
void runNative(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_Z27_rwOpenGLNativeTextureWritePvS_i", 0x2400D4},
        {"_Z26_rwOpenGLNativeTextureReadPvS_i", 0x24022C},
        {"_Z30_rwOpenGLNativeTextureReadD3D8PvS_", 0x243444},
        {"_Z21ReadTextureDataRasterjP8RwStreami", 0x2466E4},
        {"_Z30_rwOpenGLNativeTextureReadD3D9PvS_", 0x2469A8},
        {"_Z30_rwOpenGLNativeTextureReadXBOXPvS_", 0x2476A0}};
    static const GDesc gd[] = {
        {"es2TextureType", 0x852110, 4, "rev_es2TextureType", false, 0, 0},
        {"RasterExtOffset", 0x890108, 4, "rev_RasterExtOffset", false, 0, 0},
        {"RwEngineInstance", 0x89A358, 8, "rev_RwEngineInstance", false, 0, 0}};
    static const SDesc sd[] = {
        {"_Z13RwStreamWriteP8RwStreamPKvj", (void*)&rec_StreamWrite, 0x280A84},
        {"_Z17CreateTextureData12RwPlatformIDP8RwRaster", (void*)&rec_CreateTexData, 0x2466D8},
        {"_Z34_rwStreamWriteVersionedChunkHeaderP8RwStreamiijj",
         (void*)&rec_StreamWriteHdr, 0x27C9AC},
        {"free", (void*)&rec_Free<kFree>, 0},
        {"_Z12RwStreamReadP8RwStreamPvj", (void*)&rec_StreamRead, 0x28091C},
        {"_Z15RwRasterDestroyP8RwRaster", (void*)&recIP<kRasterDestroy2>, 0x272B24},
        {"_Z15RwTextureCreateP8RwRaster", (void*)&rec_TextureCreate, 0x273F74},
        {"_Z16RwTextureSetNameP9RwTexturePKc", (void*)&rec_TextureSetName, 0x274000},
        {"_Z17RwStreamFindChunkP8RwStreamjPjS1_", (void*)&rec_StreamFindChunk, 0x27C9F4},
        {"_Z20RwTextureSetMaskNameP9RwTexturePKc", (void*)&rec_TextureSetName, 0x274090},
        {"_Z21ReadTextureDataRasterjP8RwStreami", (void*)&recPU<kRasterCreate>, 0x2466E4},
        {"_Z30_rwOpenGLNativeTextureReadD3D8PvS_", (void*)&recIP<kPalQuantInit>, 0x243444},
        {"_Z30_rwOpenGLNativeTextureReadD3D9PvS_", (void*)&recIP<kPalQuantTerm>, 0x2469A8},
        {"_Z30_rwOpenGLNativeTextureReadXBOXPvS_", (void*)&recIP<kPalQuantAdd>, 0x2476A0},
        {"_Z10RwErrorSetP7RwError", (void*)&recVP<kRwErrorSet>, 0x27D274},
        {"_Z8_rwerroriz", (void*)&rec_RwError, 0x27D308},
        {"_Z12RwRasterLockP8RwRasterhi", (void*)&rec_RasterLock, 0x272F18},
        {"_Z12RwStreamSkipP8RwStreamj", (void*)&recVPU<kStreamSkip>, 0x280C40},
        {"_Z13RwImageCreateiii", (void*)&rec_ImageCreate, 0x2709D8},
        {"_Z14RwImageDestroyP7RwImage", (void*)&recIP<kImageDestroy>, 0x270A50},
        {"_Z14RwRasterCreateiiii", (void*)&rec_RasterCreate, 0x272E34},
        {"_Z14RwRasterUnlockP8RwRaster", (void*)&recIP<kRasterUnlock>, 0x272954},
        {"_Z20RwRasterGetNumLevelsP8RwRaster", (void*)&recIP<kNextPow2>, 0x272CF4},
        {"_Z20RwRasterSetFromImageP8RwRasterP7RwImage", (void*)&recIP<kRasterSetFromImage>, 0x2725A4},
        {"_Z21RwImageAllocatePixelsP7RwImage", (void*)&recIP<kImageAllocate>, 0x270B1C},
        {"malloc", (void*)&rec_Malloc, 0},
        {"memcpy", (void*)&rec_Memcpy, 0},
        {"_ZN9RQTexture6CreateE15RQTextureFormatjjb", (void*)&rec_RQTextureCreate, 0x265438},
        {"_ZN9RQTexture14GetTextureSizeEjj15RQTextureFormat", (void*)&recIU<kGetTexSize>, 0x2693CC},
        {"_Z19RwRasterLockPaletteP8RwRasteri", (void*)&rec_LockPalette, 0x272C40},
        {"_Z21RwRasterUnlockPaletteP8RwRaster", (void*)&recIP<kUnlockPalette>, 0x272AE4},
        {"_Z30wrapped_glCompressedTexImage2DRP9RQTextureijiiiPKvb",
         (void*)&recVIIII<kWrappedComp>, 0x2451D4}};
    static const RDesc rd[] = {
        {"_Z17_rwD3D8PixelToRGBPvS_i", 0x2432BC, false}};
    Sides s; SavedGlobals saved;
    if (!setup(c, s, saved, claims, NARR(claims), gd, NARR(gd), sd,
               NARR(sd), rd, NARR(rd), "b3rw native setup")) return;
    auto seed = [](int side) {
        putGlobVal<int>(side, 0, 0, 13);
        putGlobVal<int>(side, 1, 0, 0x80);
        seedEngine(side, 7); putGlobFab(side, 2, 0, 7);
        seedRaster(side, 1, 0, 0x05, 4, 2, 32, 16);
        zeroFab(side, 2, 0x80); putFab(side, 2, 0, 1);
        std::strcpy((char*)fab(side, 2) + 0x20, "texname");
        std::strcpy((char*)fab(side, 2) + 0x40, "maskname");
        putVal<uint32_t>(side, 2, 0x60, 0x1234);
        zeroFab(side, 3, 0x40); // stream
        zeroFab(side, 10, 0x10); // texture out slot
    };
    auto seqNative = [](int id) {
        unsigned char buf[256] = {};
        std::memcpy(buf, &id, 4);
        // native texture struct 0x20 + names 64
        uint32_t v = 6; std::memcpy(buf + 4, &v, 4);
        v = 1; std::memcpy(buf + 8, &v, 4);
        v = 2; std::memcpy(buf + 12, &v, 4);
        std::strcpy((char*)buf + 0x24, "abc");
        std::strcpy((char*)buf + 0x44, "def");
        setSeq(buf, 0x64);
    };
    using Fn3 = int (*)(void*, void*, int);
    using Fn2 = int (*)(void*, void*);
    script(c, {"call NativeWrite", "call NativeRead", "call D3D8",
               "call ReadTexData", "call D3D9", "call XBOX"},
           {"asing"}, "b3rw native dasar", [&](int side) {
        int r;
        seed(side); g_pre.retTag[kCreateTexData][0] = 21;
        invokeClaim(0, [&](void* fn){ r = ((Fn3)fn)(fab(side,3), fab(side,2), 0); });
        out("call NativeWrite ret=" + num(r) + " " + snap());
        seed(side); seqNative(13);
        g_pre.retInt[kStreamFindChunk][0] = 1;
        g_pre.retTag[kRasterCreate][0] = 1;
        g_pre.retTag[kTextureCreate][0] = 2;
        invokeClaim(1, [&](void* fn){ r = ((Fn3)fn)(fab(side,3), fab(side,10), 0); });
        out("call NativeRead ret=" + num(r) + " " + snap());
        // D3D8/D3D9/XBOX: 0x44 header + native raster
        auto seqD = [](int fmt, int extra) {
            unsigned char buf[512] = {};
            std::strcpy((char*)buf, "nm");
            std::strcpy((char*)buf + 0x20, "mk");
            unsigned char* nr = buf + 0x44;
            std::memcpy(nr, &fmt, 4);
            uint16_t w = 4, h = 2;
            std::memcpy(nr + 8, &w, 2); std::memcpy(nr + 10, &h, 2);
            nr[12] = 32; nr[13] = 1; nr[14] = 0; nr[15] = 0;
            std::memcpy(nr + 16, &extra, 4);
            for (int i = 0; i < 128; ++i) buf[0x58 + i] = (unsigned char)(i * 3 + 1);
            setSeq(buf, 0x58 + 128);
        };
        seed(side); seqD(0x500, 0);
        g_pre.retTag[kRasterCreate][0] = 1;
        g_pre.retTag[kTextureCreate][0] = 2;
        g_pre.retTag[kRasterLock][0] = 12;
        g_pre.retTag[kMalloc][0] = 21;
        invokeClaim(2, [&](void* fn){ r = ((Fn2)fn)(fab(side,3), fab(side,10)); });
        out("call D3D8 ret=" + num(r) + " " + snap());
        seed(side);
        {
            unsigned char buf[256] = {};
            buf[0] = 1; buf[2] = 1;
            uint16_t w = 4, h = 2;
            std::memcpy(buf + 4, &w, 2); std::memcpy(buf + 6, &h, 2);
            uint32_t sz = 32; std::memcpy(buf + 12, &sz, 4);
            for (int i = 0; i < 64; ++i) buf[0x14 + i] = (unsigned char)i;
            setSeq(buf, 0x14 + 64);
        }
        g_pre.retTag[kMalloc][0] = 21;
        g_pre.retTag[kRasterCreate][0] = 1;
        g_pre.retTag[kRQTextureCreate][0] = 15;
        void* rp = nullptr;
        invokeClaim(3, [&](void* fn){
            rp = reinterpret_cast<void* (*)(uint32_t, void*, int)>(fn)(13, fab(side,3), 0);
        });
        out("call ReadTexData ret=" + ptrTag(rp) + " " + snap());
        seed(side); seqD(0x500, 0);
        g_pre.retTag[kRasterCreate][0] = 1;
        g_pre.retTag[kTextureCreate][0] = 2;
        g_pre.retTag[kRasterLock][0] = 12;
        g_pre.retTag[kMalloc][0] = 21;
        g_pre.retInt[kGetTexSize][0] = 64;
        g_pre.retTag[kRQTextureCreate][0] = 15;
        invokeClaim(4, [&](void* fn){ r = ((Fn2)fn)(fab(side,3), fab(side,10)); });
        out("call D3D9 ret=" + num(r) + " " + snap());
        seed(side); seqD(0x500, 64);
        g_pre.retTag[kRasterCreate][0] = 1;
        g_pre.retTag[kTextureCreate][0] = 2;
        g_pre.retTag[kMalloc][0] = 21;
        invokeClaim(5, [&](void* fn){ r = ((Fn2)fn)(fab(side,3), fab(side,10)); });
        out("call XBOX ret=" + num(r) + " " + snap());
        dumpState();
    });
    script(c, {"mutasi(mode=1)", "call NativeRead reentrant"},
           {"asing"}, "b3rw native mutasi", [&](int side) {
        seed(side); seqNative(13);
        g_pre.retInt[kStreamFindChunk][0] = 1;
        g_pre.retTag[kRasterCreate][0] = 1;
        g_pre.retTag[kTextureCreate][0] = 2;
        setMutate(kStreamRead, 1, 1, [&](int) {
            // reentrant: baca ulang dari awal seq
            seqNative(8);
            invokeClaim(1, [&](void* fn){
                int r = ((Fn3)fn)(fab(side,3), fab(side,10), 0);
                out("call NativeRead reentrant ret=" + num(r) + " " + snap());
            });
            seqNative(13);
            // lewati id yang sudah dibaca panggilan luar
            unsigned char tmp[4]; seqRead(tmp, 4);
        });
        invokeClaim(1, [&](void* fn){
            int r = ((Fn3)fn)(fab(side,3), fab(side,10), 0);
            out("call NativeRead mutasi ret=" + num(r) + " " + snap());
        });
        dumpState();
    });
}

// C. Initial/MatFX/skin 7
void runMatFx(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_Z30_rwOpenGLSetInitialRenderStatev", 0x240F98},
        {"_ZL25openglMatFXEnvMapRenderMPP24RxOpenGLMeshInstanceDataP9RwTexturejPKv", 0x257260},
        {"_ZL26openglMatFXBumpMapRenderMPP24RxOpenGLMeshInstanceDataP9RwTexturejPKvS4_", 0x257408},
        {"_ZL23openglMatFXDualRenderMPP24RxOpenGLMeshInstanceDataP9RwTexturejPKv", 0x257600},
        {"_ZL18openglUVAnimRenderP24RxOpenGLMeshInstanceDataP9RwTexturejPKv", 0x257738},
        {"_ZL34openglSkinAllInOneAtomicInstanceCBPvP24RxOpenGLMeshInstanceDataii", 0x25BFE8},
        {"_ZL36openglSkinAllInOneAtomicReinstanceCBPvP10RwResEntryPK12RpMeshHeaderiPFiS_P24RxOpenGLMeshInstanceDataiiE", 0x25C690}};
    static const GDesc gd[] = {
        {"dgGGlobals", 0x8900F8, 16, "rev_dgGGlobals", false, 0, 0},
        {"RasterExtOffset", 0x890108, 4, "rev_RasterExtOffset", false, 0, 0},
        {"renderQueue", 0x89A238, 8, "rev_renderQueue", false, 0, 0},
        {"RwEngineInstance", 0x89A358, 8, "rev_RwEngineInstance", false, 0, 0},
        {"_ZL11RenderState", 0x890120, 128, "rev__ZL11RenderState", true, 0, 0},
        {"_ZL19openglBumpMapUVData", 0x894528, 8, "rev__ZL19openglBumpMapUVData", true, 0, 0},
        {"_ZZL22openglMatFXCalcBumpUVsP24RxOpenGLMeshInstanceDataPK16MatFXBumpMapDataE18lastBumpUVDataSize",
         0x894530, 4,
         "rev__ZZN12_GLOBAL__N_122openglMatFXCalcBumpUVsEP24RxOpenGLMeshInstanceDataPK16MatFXBumpMapDataE18lastBumpUVDataSize",
         true, 0, 0},
        {"_rpSkinGlobals", 0x894798, 112, "rev__rpSkinGlobals", false, 0, 0},
        {"RQMaxBones", 0x896140, 4, "rev_RQMaxBones", false, 0, 0},
        {"UseGpuSkinning", 0x8521E4, 4, "rev_UseGpuSkinning", false, 0, 0},
        {"RwHackNoCompressedTexCoords", 0x85C058, 1, "rev_RwHackNoCompressedTexCoords", false, 0, 0},
        {"_ZL25openglDefaultReinstanceCB", 0x894808, 8, "rev__ZL25openglDefaultReinstanceCB", true, 0, 0},
        {"_ZZL8SetBonesPK16RpHAnimHierarchyPK11RwMatrixTagE14staticMatrices",
         0x894810, 6144,
         "rev__ZZL8SetBonesPK16RpHAnimHierarchyPK11RwMatrixTagE14staticMatrices",
         true, 0, 0x600}};
    static const SDesc sd[] = {
        {"_Z12emu_glEnablej", (void*)&recVU<kGlEnable>, 0x24E374},
        {"_Z13emu_glDisablej", (void*)&recVU<kGlDisable>, 0x24E5F8},
        {"_Z13emu_glLightfvjjPKf", (void*)&recVUP<kGlColor4ubv>, 0x24D0D0},
        {"_Z14OS_MutexObtainPv", (void*)&recVP<kMutexObtain>, 0x31B5A0},
        {"_Z15OS_MutexReleasePv", (void*)&recVP<kMutexRelease>, 0x31B5B4},
        {"_Z16emu_glClearColorffff", (void*)&recVFFFF<kGlClearColor>, 0x24EAFC},
        {"_Z16emu_glMaterialfvjjPKf", (void*)&recVUP<kGlTexCoord2fv>, 0x24D5F8},
        {"_Z16emu_glMatrixModej", (void*)&recVU<kMatrixMode>, 0x24D8DC},
        {"_Z18emu_glLightModelfvjPKf", (void*)&recVUP<kGlVertex3fv>, 0x24CF78},
        {"_Z18emu_glLoadIdentityv", (void*)&recV0<kLoadIdentity>, 0x24DA30},
        {"_ZN11RenderQueue5FlushEv", (void*)&recVP<kQueueFlush>, 0x267878},
        {"_ZN11RenderQueue7ProcessEv", (void*)&recIP<kQueueProcess>, 0x2677D4},
        {"_Z13RwFrameGetLTMP7RwFrame", (void*)&recPP<kFrameLTM>, 0x26FE10},
        {"_Z13emu_SetEnvMapPvfi", (void*)&recVPFloat<kSetEnvMap>, 0x252A50},
        {"_Z14RwMatrixCreatev", (void*)&recP0<kMatrixCreate>, 0x27F260},
        {"_Z15RwMatrixDestroyP11RwMatrixTag", (void*)&recVP<kMatrixDestroy>, 0x27F220},
        {"_Z15emu_ResetEnvMapv", (void*)&recV0<kResetEnvMap>, 0x252B08},
        {"_Z15emu_glPopMatrixv", (void*)&recV0<kPopMatrix>, 0x24DA00},
        {"_Z16emu_glPushMatrixv", (void*)&recV0<kPushMatrix>, 0x24D908},
        {"_Z16RwMatrixMultiplyP11RwMatrixTagPKS_S2_", (void*)&recVPP<kMatrixMultiply>, 0x27E230},
        {"_Z22GetMobileEffectSettingv", (void*)&recI0<kMobileEffect>, 0x70AD80},
        {"_Z22_rwOpenGLApplyRwMatrixP11RwMatrixTag", (void*)&recVP<kApplyMatrix>, 0x242DB4},
        {"_Z23_rwOpenGLSetRenderState13RwRenderStatePv", (void*)&recVPI<kSetRenderState>, 0x2406FC},
        {"_Z26emu_ArraysGetShareResourcev", (void*)&recI0<kShareResource>, 0x2506A8},
        {"_Z31_rwOpenGLSetRenderStateNoExtras13RwRenderStatePv", (void*)&recVPI<kSetRenderStateNE>, 0x2405B8},
        {"_ZN24RxOpenGLMeshInstanceData10DrawStoredEv", (void*)&recVP<kDrawStored>, 0x2CD634},
        {"_Z15emu_glIsEnabledj", (void*)&recIU<kGlIsEnabled>, 0x24E890},
        {"_Z23_rwOpenGLGetRenderState13RwRenderStatePv", (void*)&rec_RenderStateGet, 0x240E68},
        {"memset", (void*)&rec_Memset, 0},
        {"_Z27emu_SetTextureMatrixEnabledPfh", (void*)&recVPU<kSetTexMatrix>, 0x248158},
        {"RpSkinAtomicGetHAnimHierarchy", (void*)&recPP<kSkinHierarchy>, 0x25DE8C},
        {"RpSkinGeometryGetSkin", (void*)&recPP<kSkinGetSkin>, 0x25DEA0},
        {"RpSkinGetVertexBoneIndices", (void*)&recPP<kSkinIndices>, 0x25E25C},
        {"RpSkinGetVertexBoneWeights", (void*)&recPP<kSkinWeights>, 0x25E254},
        {"_Z14emu_ArraysLocky", (void*)&recPU<kArraysLock>, 0x250370},
        {"_Z15emu_ArraysResetv", (void*)&recV0<kArraysReset>, 0x25022C},
        {"_Z15emu_ArraysStorehh", (void*)&rec_ArraysStore, 0x250324},
        {"_Z16emu_ArraysUnlocky", (void*)&recVU<kArraysUnlock>, 0x2503A8},
        {"_Z16emu_ArraysVertexPvjjj", (void*)&rec_ArraysVertex, 0x250288},
        {"_Z17emu_ArraysIndicesPvjj", (void*)&rec_ArraysIndices, 0x250240},
        {"_Z22emu_ArraysVertexAttribjijhi", (void*)&rec_ArraysVertexAttrib, 0x2502BC},
        {"_Z26_rpSkinPrepareAtomicMatrixP8RpAtomicP6RpSkinP16RpHAnimHierarchy",
         (void*)&recPP<kPrepareMatrix>, 0x25CAF8},
        {"_Z42_rxOpenGLAllInOneAtomicInstanceVertexArrayP24RxOpenGLMeshInstanceDataPK8RpAtomicPK10RpGeometry14RpGeometryFlagiiPhP6RwRGBASA_",
         (void*)&recVP<kVertexArray>, 0x2CB820},
        {"_Z25_rpSkinGenericMatrixBlendiPK15RwMatrixWeightsPKjPK11RwMatrixTagPhPK5RwV3dS7_SA_j",
         (void*)&recVP<kGenericBlend>, 0x25CDD0},
        {"_Z19emu_SkinSetMatricesPfi", (void*)&recVPI<kSkinSetMatrices>, 0x2549F4}};
    static const RDesc rd[] = {
        {"_ZL8SetBonesPK16RpHAnimHierarchyPK11RwMatrixTag", 0x25C978, false}};
    Sides s; SavedGlobals saved;
    if (!setup(c, s, saved, claims, NARR(claims), gd, NARR(gd), sd,
               NARR(sd), rd, NARR(rd), "b3rw matfx setup")) return;
    auto seed = [](int side) {
        zeroGlob(side, 0); seedMemFuncs(side, 20);
        putGlobFab(side, 0, 8, 20);
        putGlobVal<int>(side, 1, 0, 0x80);
        putGlobFab(side, 2, 0, 5); seedQueue(side, 5, 6, true, true);
        seedEngine(side, 7); putGlobFab(side, 3, 0, 7);
        putFab(side, 7, 0x00, 8); putFab(side, 8, 0x08, 4);
        putVal<uint16_t>(side, 7, 0x10, 3);
        zeroGlob(side, 4);
        putGlobPtr(side, 5, 0, nullptr);
        putGlobVal<int>(side, 6, 0, 0);
        zeroGlob(side, 7);
        putGlobFab(side, 7, 0x10, 21); // matrixCache.aligned
        putGlobVal<int>(side, 7, 0x20, 4);
        putGlobVal<int>(side, 8, 0, 64);
        putGlobVal<int>(side, 9, 0, 1);
        putGlobVal<uint8_t>(side, 10, 0, 0);
        putGlobPtr(side, 11, 0, (void*)&rec_Cb);
        // instanceData F1, baseTexture F2, env data F3
        zeroFab(side, 1, 0x60);
        putVal<uint32_t>(side, 1, 0x0C, 4); // numVertices
        putVal<uint32_t>(side, 1, 0x50, 1); // vertexAlpha
        zeroFab(side, 2, 0x80); putFab(side, 2, 0, 9);
        seedRaster(side, 9, 0, 0x05, 4, 2, 32, 16);
        zeroFab(side, 3, 0x40);
        putFab(side, 3, 0x00, 4); putFab(side, 3, 0x08, 2);
        putVal<float>(side, 3, 0x10, 0.5f);
        putFab(side, 3, 0x10, 2); // bump texture slot (dual pakai +0)
        // atomic F10 geometry F11 skin F12 hierarchy F13
        zeroFab(side, 10, 0xC0); putFab(side, 10, 0x08, 4);
        putFab(side, 10, 0x30, 11);
        zeroFab(side, 11, 0xC0);
        putVal<uint32_t>(side, 11, 0x10, 0x1000000u); // native
        putVal<int>(side, 11, 0x1C, 4);
        putVal<int>(side, 11, 0x24, 1);
        putFab(side, 11, 0x88, 17);
        zeroFab(side, 12, 0x80);
        putVal<int>(side, 12, 0x00, 2); // numBones
        putVal<int>(side, 12, 0x18, 4); // maxWeights
        zeroFab(side, 13, 0x40);
        putVal<int>(side, 13, 0x04, 2); // numNodes
        zeroFab(side, 21, 0x200);
        for (int i = 0; i < 32; ++i)
            putVal<float>(side, 21, i * 4, 0.25f * i);
        zeroFab(side, 14, 0x40); // resEntry
        putVal<uint16_t>(side, 14, 0x32, 1);
        zeroFab(side, 17, 0x40);
    };
    script(c, {"call Initial", "call EnvMap", "call BumpMap",
               "call Dual", "call UVAnim", "call SkinInstance",
               "call SkinReinstance"},
           {"asing"}, "b3rw matfx dasar", [&](int side) {
        seed(side);
        for (int i = 0; i < 4; ++i) g_pre.retTag[kEngineMalloc][i] = 22 + i;
        invokeClaim(0, [&](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
        out("call Initial " + snap());
        seed(side); g_pre.retInt[kMobileEffect][0] = 0;
        g_pre.retInt[kShareResource][0] = 0;
        g_pre.retTag[kMatrixCreate][0] = 22;
        g_pre.retTag[kMatrixCreate][1] = 23;
        g_pre.retTag[kFrameLTM][0] = 21;
        invokeClaim(1, [&](void* fn){
            reinterpret_cast<void (*)(void*, void*, uint32_t, const void*)>(fn)(
                fab(side,1), fab(side,2), 0x84, fab(side,3));
        });
        out("call EnvMap " + snap());
        seed(side);
        putFab(side, 3, 0x00, 4); putFab(side, 3, 0x08, 2);
        putFab(side, 3, 0x10, 2);
        putVal<float>(side, 3, 0x18, 0.75f);
        putVal<float>(side, 3, 0x1C, 0.25f);
        g_pre.retTag[kEngineMalloc][0] = 22;
        invokeClaim(2, [&](void* fn){
            reinterpret_cast<void (*)(void*, void*, uint32_t, const void*, const void*)>(fn)(
                fab(side,1), fab(side,2), 0x84, fab(side,3), fab(side,3));
        });
        out("call BumpMap " + snap());
        seed(side); putFab(side, 3, 0x00, 2);
        putVal<int>(side, 3, 0x08, 1); putVal<int>(side, 3, 0x0C, 2);
        invokeClaim(3, [&](void* fn){
            reinterpret_cast<void (*)(void*, void*, uint32_t, const void*)>(fn)(
                fab(side,1), fab(side,2), 0x84, fab(side,3));
        });
        out("call Dual " + snap());
        seed(side); zeroFab(side, 18, 0x20);
        putFab(side, 3, 0x00, 18);
        invokeClaim(4, [&](void* fn){
            reinterpret_cast<void (*)(void*, void*, uint32_t, const void*)>(fn)(
                fab(side,1), fab(side,2), 0x84, fab(side,3));
        });
        out("call UVAnim " + snap());
        seed(side);
        g_pre.retTag[kSkinGetSkin][0] = 12;
        for (int i = 1; i < 16; ++i) g_pre.retTag[kSkinGetSkin][i] = 12;
        g_pre.retTag[kSkinHierarchy][0] = 13;
        g_pre.retTag[kPrepareMatrix][0] = 21;
        int r = 0;
        invokeClaim(5, [&](void* fn){
            r = reinterpret_cast<int (*)(void*, void*, int, int)>(fn)(
                fab(side,10), fab(side,1), 0, 0);
        });
        out("call SkinInstance ret=" + num(r) + " " + snap());
        seed(side);
        for (int i = 0; i < 16; ++i) g_pre.retTag[kSkinGetSkin][i] = 12;
        g_pre.retTag[kSkinHierarchy][0] = 13;
        g_pre.retTag[kPrepareMatrix][0] = 21;
        g_pre.retInt[kCb][0] = 1;
        invokeClaim(6, [&](void* fn){
            r = reinterpret_cast<int (*)(void*, void*, const void*, int, void*)>(fn)(
                fab(side,10), fab(side,14), fab(side,17), 0, (void*)&rec_Cb);
        });
        out("call SkinReinstance ret=" + num(r) + " " + snap());
        dumpState();
    });
    script(c, {"mutasi(mode=1)", "call Dual reentrant"},
           {"asing"}, "b3rw matfx mutasi", [&](int side) {
        seed(side); putFab(side, 3, 0x00, 2);
        setMutate(kDrawStored, 1, 1, [&](int) {
            invokeClaim(3, [&](void* fn){
                reinterpret_cast<void (*)(void*, void*, uint32_t, const void*)>(fn)(
                    fab(side,1), fab(side,2), 0, fab(side,3));
                out("call Dual reentrant " + snap());
            });
        });
        invokeClaim(3, [&](void* fn){
            reinterpret_cast<void (*)(void*, void*, uint32_t, const void*)>(fn)(
                fab(side,1), fab(side,2), 0x84, fab(side,3));
            out("call Dual mutasi " + snap());
        });
        dumpState();
    });
}

// D. EmuShader 4
void runEmu(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_ZN9EmuShader12AssignShaderEb", 0x252D60},
        {"_ZN9EmuShader6SelectEb", 0x253578},
        {"_Z21emu_ShaderListCompilePjj", 0x254060},
        {"_Z15InitShaderCachev", 0x2547F8}};
    static const GDesc gd[] = {
        {"_ZN9EmuShader15curCustomShaderE", 0x8901C8, 8, "rev__ZN9EmuShader15curCustomShaderE", false, 0, 0},
        {"_ZN9EmuShader17curSelectedShaderE", 0x891980, 8, "rev__ZN9EmuShader17curSelectedShaderE", false, 0, 0},
        {"_ZN9EmuShader12ShaderClosetE", 0x891180, 2048, "rev__ZN9EmuShader12ShaderClosetE", false, 0, 0},
        {"curAssignedShader", 0x891988, 8, "rev_curAssignedShader", false, 0, 0},
        {"ShaderClosetInitialized", 0x891990, 1, "rev_ShaderClosetInitialized", false, 0, 0},
        {"curShaderStateFlags", 0x8944A8, 4, "rev_curShaderStateFlags", false, 0, 0},
        {"curEmulatorStateFlags", 0x8944AC, 4, "rev_curEmulatorStateFlags", false, 0, 0},
        {"emu_InternalBlendEnabled", 0x891178, 1, "rev_emu_InternalBlendEnabled", false, 0, 0},
        {"RQCaps", 0x896130, 16, "rev_RQCaps", false, 0, 0},
        {"renderQueue", 0x89A238, 8, "rev_renderQueue", false, 0, 0},
        {"detailTilingFactor", 0x8521AC, 4, "rev_detailTilingFactor", false, 0, 0},
        {"waterVars", 0x852124, 16, "rev_waterVars", false, 0, 0},
        {"colorInterp", 0x8901D0, 4, "rev_colorInterp", false, 0, 0},
        {"DirectionalLightColourFromDay", 0xD2830C, 16, "rev_DirectionalLightColourFromDay", false, 0, 0},
        {"regShaders", 0x8919D8, 4800, "rev_regShaders", false, 0, 0},
        {"dirtyCache", 0x892C98, 1, "rev_dirtyCache", false, 0, 0},
        {"curNumShaders", 0x892C9C, 4, "rev_curNumShaders", false, 0, 0},
        {"_ZZN9EmuShader6SelectEbE4zero", 0x8919A0, 16, "rev__ZZN9EmuShader6SelectEbE4zero", true, 0, 0},
        {"_ZZN9EmuShader6SelectEbE3one", 0x8919C0, 16, "rev__ZZN9EmuShader6SelectEbE3one", true, 0, 0}};
    static const SDesc sd[] = {
        {"_Z10HashStringPKc", (void*)&rec_HashString, 0x282E88},
        {"_Z14OS_MutexObtainPv", (void*)&recVP<kMutexObtain>, 0x31B5A0},
        {"_Z14RQCreateShaderPKcS0_j", (void*)&rec_RQCreateShader, 0x262A9C},
        {"_Z14RegisterShaderj", (void*)&recVU<kRegisterShader>, 0x254980},
        {"_Z15InitShaderCachev", (void*)&recV0<kInitShaderCache>, 0x2547F8},
        {"_Z15OS_MutexReleasePv", (void*)&recVP<kMutexRelease>, 0x31B5B4},
        {"_Z16GetAlphaModulatev", (void*)&recF0<kAlphaModulate>, 0x24D7F4},
        {"_ZN11RenderQueue5FlushEv", (void*)&recVP<kQueueFlush>, 0x267878},
        {"_ZN11RenderQueue7ProcessEv", (void*)&recIP<kQueueProcess>, 0x2677D4},
        {"_ZN8RQShader11BuildSourceEjPPKcS2_", (void*)&rec_BuildSource, 0x264C4C},
        {"_Znwm", (void*)&rec_Malloc, 0},
        {"memset", (void*)&rec_Memset, 0},
        {"strdup", (void*)&rec_Strdup, 0x2CDD4C},
        {"_Z14GetGlobalColorv", (void*)&recP0<kGetGlobalColor>, 0x2482B8},
        {"_Z14GetLightByType12EmuLightTypej", (void*)&recPU<kGetLightByType>, 0x24CE90},
        {"_Z16GetMaterialDirtyv", (void*)&recI0<kGetMaterialDirty>, 0x24CE58},
        {"_Z16SetMaterialDirtyb", (void*)&recVU<kSetMaterialDirty>, 0x24CE68},
        {"_Z19GetGlobalColorDirtyv", (void*)&recP0<kGetGlobalColorDirty>, 0x2482C4},
        {"_Z20GetAmbientLightColorv", (void*)&recP0<kAmbientColor>, 0x24CEE8},
        {"_Z20GetAmbientLightDirtyv", (void*)&recP0<kAmbientDirty>, 0x24CEF4},
        {"_Z20GetCurrentViewMatrixv", (void*)&recP0<kCurViewMat>, 0x24D888},
        {"_Z20GetMaterialParameterj", (void*)&recPU<kMaterialParam>, 0x24CDDC},
        {"_Z21emu_GetCameraPositionv", (void*)&recP0<kCameraPos>, 0x252BCC},
        {"_Z22GetCurrentObjectMatrixv", (void*)&recP0<kCurObjectMat>, 0x24D86C},
        {"_Z22emu_DistanceFogIsDirtyv", (void*)&recI0<kFogDirty>, 0x252CC4},
        {"_Z23GetCurrentTextureMatrixv", (void*)&recP0<kCurTexMat>, 0x24D8C0},
        {"_Z23emu_DistanceFogGetColorv", (void*)&recP0<kFogColor>, 0x252CAC},
        {"_Z23emu_DistanceFogSetDirtyh", (void*)&recVU<kFogSetDirty>, 0x252CD4},
        {"_Z24emu_GetEnvMapCoefficientv", (void*)&recF0<kEnvMapCoef>, 0x252A40},
        {"_Z25emu_CameraPositionIsDirtyv", (void*)&recI0<kCamPosDirty>, 0x252BD8},
        {"_Z26GetCurrentProjectionMatrixv", (void*)&recP0<kCurProjMat>, 0x24D8A4},
        {"_Z26emu_CameraPositionSetDirtyh", (void*)&recVU<kCamPosSetDirty>, 0x252BE8},
        {"_Z27emu_InternalSkinGetMatricesv", (void*)&recP0<kSkinMatrices>, 0x2549D4},
        {"_Z28emu_DistanceFogGetParametersv", (void*)&recP0<kFogParams>, 0x252CB8},
        {"_Z29emu_InternalSkinMatricesDirtyv", (void*)&recI0<kSkinMatDirty>, 0x2549B4},
        {"_Z30emu_InternalSkinGetVectorCountv", (void*)&recI0<kSkinVecCount>, 0x2549E0},
        {"__cxa_guard_acquire", (void*)&rec_GuardAcquire<kGuardAcquire>, 0},
        {"__cxa_guard_release", (void*)&rec_GuardRelease<kGuardRelease>, 0},
        {"_Z11emu_glBeginj", (void*)&recVU<kGlBegin>, 0x24830C},
        {"_Z14emu_glVertex3ffff", (void*)&recVFFF<kGlVertex3f>, 0x24BDD0},
        {"_Z16emu_glTexCoord2fff", (void*)&recVFF<kGlTexCoord2f>, 0x24A9D0},
        {"_Z17emu_glEndInternalv", (void*)&recV0<kGlEndInternal>, 0x2484EC},
        {"_ZN8CFileMgr8OpenFileEPKcS1_", (void*)&rec_FileMgrOpen, 0x4D2B74},
        {"_ZN8CFileMgr8ReadLineEyPci", (void*)&rec_FileMgrReadLine, 0x4D2D48},
        {"_ZN8CFileMgr9CloseFileEy", (void*)&recVP<kFileMgrClose>, 0x4D2F4C},
        {"sscanf", (void*)&rec_Sscanf, 0},
        {"_Z8GetLightj", (void*)&recPU<kGetLight>, 0x24CE7C},
        {"_Z19SetLightToTypeIndexP8EmuLightj", (void*)&recVPU<kSetLightType>, 0x24CEA8},
        {"_Z22GetMobileEffectSettingv", (void*)&recI0<kMobileEffect>, 0x70AD80},
        {"_Z16rwIsDepthWriteOnv", (void*)&recI0<kDepthWriteOn>, 0x2403B4},
        {"_Z21emu_IsAltRenderTargetv", (void*)&recI0<kIsAltTarget>, 0x24EA90},
        {"_Z16emu_IsAltDrawingv", (void*)&recI0<kIsAltDrawing>, 0x24EB30}};
    // alamat sink direct-callee diisi 0 = UND-check dilewati? tidak:
    // setup mewajibkan slot non-null untuk origTarget 0.
    static const RDesc rd[] = {
        {"_ZN9EmuShader19EvaluateRenderFlagsEv", 0x253368, false},
        {"_ZN9EmuShader23ReevaluateLightingFlagsEb", 0x2531C0, false},
        {"_ZN9EmuShader6SelectEb", 0x253578, false}};
    Sides s; SavedGlobals saved;
    if (!setup(c, s, saved, claims, NARR(claims), gd, NARR(gd), sd,
               NARR(sd), rd, NARR(rd), "b3rw emu setup")) return;
    auto seed = [](int side) {
        g_virtFloat = true;
        putGlobPtr(side, 0, 0, nullptr);
        putGlobPtr(side, 1, 0, nullptr);
        zeroGlob(side, 2);
        putGlobPtr(side, 3, 0, nullptr);
        putGlobVal<uint8_t>(side, 4, 0, 1);
        putGlobVal<uint32_t>(side, 5, 0, 0x2 | 0x2000 | 0x4 | 0x10);
        putGlobVal<uint32_t>(side, 6, 0, (1u << 23) | (1u << 28));
        putGlobVal<uint8_t>(side, 7, 0, 0);
        zeroGlob(side, 8); putGlobVal<uint8_t>(side, 8, 0xB, 0);
        putGlobFab(side, 9, 0, 5); seedQueue(side, 5, 6, true, true);
        putGlobVal<float>(side, 10, 0, 2.0f);
        for (int i = 0; i < 4; ++i) {
            putGlobVal<float>(side, 11, i * 4, 0.1f * (i + 1));
            putGlobVal<float>(side, 13, i * 4, 0.2f * (i + 1));
        }
        putGlobVal<float>(side, 12, 0, 0.5f);
        zeroGlob(side, 14);
        putGlobVal<uint8_t>(side, 15, 0, 1);
        putGlobVal<int>(side, 16, 0, 0);
        zeroGlob(side, 17); putGlobVal<float>(side, 17, 12, 1.0f);
        zeroGlob(side, 18);
        putGlobVal<float>(side, 18, 8, 1.0f);
        putGlobVal<float>(side, 18, 12, 1.0f);
        // EmuShader F1: shader F2, programFlags, next null
        zeroFab(side, 1, 0x20); putFab(side, 1, 0, 2);
        putVal<uint32_t>(side, 1, 0x0C, 0x2 | 0x2000 | 0x4 | 0x10040 | 0x400 | 0x180);
        zeroFab(side, 2, 0x40);
        // matrix F8 dirty, light F9, dirty bool F10, color F11
        zeroFab(side, 8, 0x50);
        for (int i = 0; i < 16; ++i) putVal<float>(side, 8, i * 4, 0.25f * i);
        fab(side, 8)[0x40] = 1;
        zeroFab(side, 9, 0x60);
        fab(side, 9)[0] = 1; fab(side, 9)[1] = 1;
        for (int i = 0; i < 3; ++i) {
            putVal<float>(side, 9, 0x14 + i * 4, 0.3f * (i + 1));
            putVal<float>(side, 9, 0x34 + i * 4, -0.2f * (i + 1));
        }
        putVal<float>(side, 9, 0x40, 0.0f);
        putVal<float>(side, 9, 0x58, 200.0f);
        zeroFab(side, 10, 0x10); fab(side, 10)[0] = 1;
        zeroFab(side, 11, 0x20);
        for (int i = 0; i < 4; ++i) putVal<float>(side, 11, i * 4, 0.4f * (i + 1));
        zeroFab(side, 12, 0x20);
        putVal<uint32_t>(side, 12, 0, 0x1234);
        putVal<uint32_t>(side, 12, 4, 0x5678);
    };
    auto presets = []() {
        g_pre.retTag[kCurObjectMat][0] = 8;
        g_pre.retTag[kCurViewMat][0] = 8;
        g_pre.retTag[kCurProjMat][0] = 8;
        g_pre.retTag[kCurTexMat][0] = 8;
        g_pre.retTag[kFogParams][0] = 11;
        g_pre.retTag[kFogColor][0] = 11;
        g_pre.retTag[kCameraPos][0] = 11;
        g_pre.retTag[kSkinMatrices][0] = 11;
        g_pre.retTag[kAmbientColor][0] = 11;
        g_pre.retTag[kAmbientDirty][0] = 10;
        g_pre.retTag[kGetGlobalColor][0] = 11;
        g_pre.retTag[kGetGlobalColorDirty][0] = 10;
        for (int i = 0; i < 16; ++i) {
            g_pre.retTag[kMaterialParam][i] = 11;
            g_pre.retTag[kGetLight][i] = 9;
            g_pre.retTag[kGetLightByType][i] = 9;
        }
        g_pre.retInt[kFogDirty][0] = 1;
        g_pre.retInt[kCamPosDirty][0] = 1;
        g_pre.retInt[kSkinMatDirty][0] = 1;
        g_pre.retInt[kSkinVecCount][0] = 3;
        g_pre.retInt[kSkinVecCount][1] = 3;
        g_pre.retInt[kGetMaterialDirty][0] = 1;
        g_pre.retInt[kDepthWriteOn][0] = 1;
        g_pre.retInt[kGuardAcquire][0] = 0;
    };
    script(c, {"call Select", "call Assign", "call ShaderList",
               "call InitCache"},
           {"asing"}, "b3rw emu dasar", [&](int side) {
        seed(side); presets();
        invokeClaim(1, [&](void* fn){
            reinterpret_cast<void (*)(void*, bool)>(fn)(fab(side,1), true);
        });
        out("call Select " + snap());
        seed(side); presets();
        putGlobFab(side, 3, 0, 1);
        putVal<uint32_t>(side, 1, 0x0C, 0x16);
        invokeClaim(0, [&](void* fn){
            reinterpret_cast<void (*)(void*, bool)>(fn)(fab(side,1), true);
        });
        out("call Assign " + snap());
        seed(side); presets();
        g_pre.retTag[kMalloc][0] = 14;
        g_pre.retTag[kRQCreateShader][0] = 2;
        g_pre.retTag[kStrdup][0] = 22;
        g_pre.retTag[kStrdup][1] = 23;
        invokeClaim(2, [&](void* fn){
            reinterpret_cast<void (*)(uint32_t*, uint32_t)>(fn)(
                reinterpret_cast<uint32_t*>(fab(side,12)), 2);
        });
        out("call ShaderList " + snap());
        seed(side);
        static const char* lines[] = {"1234\n", "5678\n", "1234\n", "zz\n"};
        setLines(lines, 4);
        g_pre.retTag[kFileMgrOpen][0] = 12;
        invokeClaim(3, [&](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
        out("call InitCache " + snap());
        dumpState();
    });
    script(c, {"mutasi(mode=1)", "call Select reentrant"},
           {"asing"}, "b3rw emu mutasi", [&](int side) {
        seed(side); presets();
        setMutate(kVirt, 2, 1, [&](int) {
            invokeClaim(1, [&](void* fn){
                reinterpret_cast<void (*)(void*, bool)>(fn)(fab(side,1), false);
                out("call Select reentrant " + snap());
            });
        });
        invokeClaim(1, [&](void* fn){
            reinterpret_cast<void (*)(void*, bool)>(fn)(fab(side,1), true);
            out("call Select mutasi " + snap());
        });
        dumpState();
    });
}

// E. Shader builders + RQ ES2 4
void runBuildRq(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_Z16BuildPixelSourcej", 0x263618},
        {"_Z17BuildVertexSourcej", 0x263DBC},
        {"_Z23RQ_Command_rqTextureMipRPc", 0x265AD4},
        {"_Z25RQ_Command_rqTargetCreateRPc", 0x2663F8}};
    static const GDesc gd[] = {
        {"_ZL8pixelSrc", 0x896198, 8193, "rev__ZL8pixelSrc", true, 0, 0},
        {"_ZL9vertexSrc", 0x89819C, 8193, "rev__ZL9vertexSrc", true, 0, 0},
        {"RQCaps", 0x896130, 16, "rev_RQCaps", false, 0, 0},
        {"RQMaxBones", 0x896140, 4, "rev_RQMaxBones", false, 0, 0},
        {"_ZN10ES2Texture16curActiveTextureE", 0x852338, 4,
         "rev__ZN10ES2Texture16curActiveTextureE", false, 0, 0},
        {"_ZN10ES2Texture13boundTexturesE", 0x85233C, 32,
         "rev__ZN10ES2Texture13boundTexturesE", false, 0, 0},
        {"_ZN15ES2RenderTarget10backBufferE", 0x85248C, 4,
         "rev__ZN15ES2RenderTarget10backBufferE", false, 0, 0}};
    // Batch66/67: sink snprintf+strcat dilepas di case
    // ini saja; keduanya di-inline compiler rev (orig
    // PLT) sehingga log/snap asimetris (buildrq batch65/
    // 66: snap pada Strcat pertama vs call selesai).
    // Isi pixelSrc/vertexSrc tetap dibandingkan lewat
    // snap global + snapx sesudah call.
    static const SDesc sd[] = {
        {"_Z13OS_SystemChipv", (void*)&recI0<kSystemChip>, 0x32154C},
        {"_Z22GetMobileEffectSettingv", (void*)&recI0<kMobileEffect>, 0x70AD80},
        {"_Z18ATCConvertFromDXT1iiPv", (void*)&recVIIII<kATC1>, 0x25FD80},
        {"_Z18ATCConvertFromDXT3iiPv", (void*)&recVIIII<kATC3>, 0x260168},
        {"_Z19ATCConvertFromDXT1AiiPv", (void*)&recPU<kATC1A>, 0x25FECC},
        {"_Z18ATCConvertFromDXT5iiPv", (void*)&recVIIII<kATC5>, 0x2602B4},
        {"_Z30wrapped_glCompressedTexImage2DjijiiiPKv",
         (void*)&recVIIII<kWrappedComp2>, 0x245440},
        {"glActiveTexture", (void*)&recVU<kGlActiveTex>, 0},
        {"glBindTexture", (void*)&recVUU<kGlBindTex>, 0},
        {"glCompressedTexImage2D", (void*)&rec_GlCompressedTex, 0},
        {"glTexImage2D", (void*)&rec_GlTexImage, 0},
        {"glBindFramebuffer", (void*)&recVUU<kGlBindFb>, 0},
        {"glBindRenderbuffer", (void*)&recVUU<kGlBindRb>, 0},
        {"glCheckFramebufferStatus", (void*)&recIU<kGlCheckFb>, 0},
        {"glClear", (void*)&recVU<kGlClear>, 0},
        {"glFramebufferRenderbuffer", (void*)&recVIIII<kGlFbRenderbuffer>, 0},
        {"glFramebufferTexture2D", (void*)&recVIIII<kGlFbTexture>, 0},
        {"glGenFramebuffers", (void*)&rec_GlGen<kGlGenFb>, 0},
        {"glGenRenderbuffers", (void*)&rec_GlGen<kGlGenRb>, 0},
        {"glGenTextures", (void*)&rec_GlGen<kGlGenTex>, 0},
        {"glGetIntegerv", (void*)&rec_GlGetIntegerv, 0},
        {"glRenderbufferStorage", (void*)&recVIIII<kGlRbStorage>, 0},
        {"glTexParameteri", (void*)&recVIIII<kGlTexParam>, 0},
        {"free", (void*)&rec_Free<kFree>, 0}};
    Sides s; SavedGlobals saved;
    if (!setup(c, s, saved, claims, NARR(claims), gd, NARR(gd), sd,
               NARR(sd), nullptr, 0, "b3rw buildrq setup")) return;
    auto seed = [](int side) {
        // Builder append tanpa reset; mulai dari buffer
        // kosong seperti sesudah ShaderCreator::Reset(),
        // bukan append sesudah pola seedAll.
        zeroGlob(side, 0);
        zeroGlob(side, 1);
        zeroGlob(side, 2);
        putGlobVal<uint8_t>(side, 2, 3, 1);
        putGlobVal<uint8_t>(side, 2, 4, 1);
        putGlobVal<uint8_t>(side, 2, 6, 1);
        putGlobVal<uint8_t>(side, 2, 14, 0);
        putGlobVal<int>(side, 3, 0, 32);
        putGlobVal<uint32_t>(side, 4, 0, 0);
        zeroGlob(side, 5);
        putGlobVal<int>(side, 6, 0, -1);
        // tex F1 (RQTexture+texID), target F2, payload F3
        zeroFab(side, 1, 0x40);
        putVal<uint32_t>(side, 1, 0x08, 8);
        putVal<uint32_t>(side, 1, 0x0C, 4);
        putVal<uint32_t>(side, 1, 0x14, 2); // format RGB565
        putVal<uint32_t>(side, 1, 0x30, 77);
        zeroFab(side, 2, 0x40);
        putFab(side, 2, 0x00, 1);
        putVal<uint32_t>(side, 2, 0x08, 1); // colorType
        putVal<uint32_t>(side, 2, 0x0C, 1); // depthType
        zeroFab(side, 3, 0x100);
    };
    script(c, {"call BuildPixel", "call BuildVertex",
               "call rqTextureMip", "call rqTargetCreate"},
           {"asing"}, "b3rw buildrq dasar", [&](int side) {
        seed(side); g_pre.retInt[kSystemChip][0] = 1;
        void* r = nullptr;
        invokeClaim(0, [&](void* fn){
            r = reinterpret_cast<void* (*)(uint32_t)>(fn)(0x2 | 0x2000 | 0x4 | 0x400);
        });
        out("call BuildPixel ret=" + ptrTag(r) + " " + snap());
        seed(side); g_pre.retInt[kMobileEffect][0] = 1;
        g_pre.retInt[kMobileEffect][1] = 1;
        invokeClaim(1, [&](void* fn){
            r = reinterpret_cast<void* (*)(uint32_t)>(fn)(0x2 | 0x180 | 0x2000);
        });
        out("call BuildVertex ret=" + ptrTag(r) + " " + snap());
        seed(side);
        putFab(side, 3, 0, 1);
        putVal<uint32_t>(side, 3, 8, 0);
        putVal<uint32_t>(side, 3, 12, 64);
        putVal<uint32_t>(side, 3, 16, 1);
        char* p = (char*)fab(side, 3);
        invokeClaim(2, [&](void* fn){
            reinterpret_cast<void (*)(char*&)>(fn)(p);
        });
        out("call rqTextureMip cursor=" +
            num((long long)(p - (char*)fab(side,3))) + " " + snap());
        seed(side); putVal<uint32_t>(side, 1, 0x14, 10); // DXT5
        putFab(side, 3, 0, 1);
        putVal<uint32_t>(side, 3, 8, 1);
        putVal<uint32_t>(side, 3, 12, 32);
        putVal<uint32_t>(side, 3, 16, 0);
        putFab(side, 3, 24, 9);
        p = (char*)fab(side, 3);
        invokeClaim(2, [&](void* fn){
            reinterpret_cast<void (*)(char*&)>(fn)(p);
        });
        out("call rqTextureMip dxt5 cursor=" +
            num((long long)(p - (char*)fab(side,3))) + " " + snap());
        seed(side); putFab(side, 3, 0, 2);
        g_pre.retInt[kGlGetIntegerv][0] = 5;
        g_pre.retInt[kGlGetIntegerv][1] = 6;
        p = (char*)fab(side, 3);
        invokeClaim(3, [&](void* fn){
            reinterpret_cast<void (*)(char*&)>(fn)(p);
        });
        out("call rqTargetCreate cursor=" +
            num((long long)(p - (char*)fab(side,3))) + " " + snap());
        dumpState();
    });
    script(c, {"mutasi(mode=1)", "call rqTargetCreate reentrant"},
           {"asing"}, "b3rw buildrq mutasi", [&](int side) {
        seed(side); putFab(side, 3, 0, 2);
        g_pre.retInt[kGlGetIntegerv][0] = 5;
        g_pre.retInt[kGlGetIntegerv][1] = 6;
        g_pre.retInt[kGlGetIntegerv][2] = 5;
        g_pre.retInt[kGlGetIntegerv][3] = 6;
        setMutate(kGlGenTex, 1, 1, [&](int) {
            char* q = (char*)fab(side, 3);
            invokeClaim(3, [&](void* fn){
                reinterpret_cast<void (*)(char*&)>(fn)(q);
                out("call rqTargetCreate reentrant cursor=" +
                    num((long long)(q - (char*)fab(side,3))) + " " + snap());
            });
        });
        char* p = (char*)fab(side, 3);
        invokeClaim(3, [&](void* fn){
            reinterpret_cast<void (*)(char*&)>(fn)(p);
            out("call rqTargetCreate mutasi cursor=" +
                num((long long)(p - (char*)fab(side,3))) + " " + snap());
        });
        dumpState();
    });
}

// F. TextureDatabase Load* 6
void runTexDb(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_ZN15TextureDatabase11LoadEntriesEbb", 0x284204},
        {"_ZN15TextureDatabase12LoadDataFileEPKcR8TDBArrayI23TextureListingContainerE", 0x2845B4},
        {"_ZN15TextureDatabase10LoadThumbsE21TextureDatabaseFormatb", 0x284A9C},
        {"_ZN15TextureDatabase15LoadDataOffsetsE21TextureDatabaseFormatR8TDBArrayIjERPvb", 0x284BB8},
        {"_ZN22TextureDatabaseRuntime13ReloadEntriesEv", 0x287330},
        {"_ZN22TextureDatabaseRuntime4LoadEPKcb21TextureDatabaseFormat", 0x28771C}};
    static const GDesc gd[] = {
        {"_ZN22TextureDatabaseRuntime6loadedE", 0x89AA18, 16,
         "rev__ZN22TextureDatabaseRuntime6loadedE", false, 0, 0},
        {"_ZN22TextureDatabaseRuntime14detailTexturesE", 0x89AA70, 16,
         "rev__ZN22TextureDatabaseRuntime14detailTexturesE", false, 0, 0},
        {"RQCaps", 0x896130, 16, "rev_RQCaps", false, 0, 0},
        {"RasterExtOffset", 0x890108, 4, "rev_RasterExtOffset", false, 0, 0}};
    static const SDesc sd[] = {
        {"_Z11OS_FileOpen14OSFileDataAreaPPvPKc16OSFileAccessType",
         (void*)&rec_OSFileOpen, 0x31B7CC},
        {"_Z11OS_FileReadPvS_i", (void*)&rec_FileRead, 0x31C190},
        {"_Z11OS_FileSizePv", (void*)&recIP<kOSFileSize>, 0x31C680},
        {"_Z12OS_FileClosePv", (void*)&recVP<kFileClose>, 0x31C04C},
        {"free", (void*)&rec_Free<kFree>, 0},
        {"malloc", (void*)&rec_Malloc, 0},
        {"memmove", (void*)&rec_Memmove, 0},
        {"memcpy", (void*)&rec_Memcpy, 0},
        {"memset", (void*)&rec_Memset, 0},
        {"snprintf", (void*)&rec_Snprintf, 0},
        {"strdup", (void*)&rec_Strdup, 0x2CDD4C},
        {"strlen", (void*)&rec_Strlen, 0},
        {"atoi", (void*)&rec_Atoi, 0},
        {"strchr", (void*)&rec_Strchr, 0},
        {"strncmp", (void*)&rec_Strncmp, 0},
        {"strcmp", (void*)&rec_Strcmp, 0},
        {"qsort", (void*)&rec_Qsort, 0},
        {"_Z12OS_FileWritePvPKvi", (void*)&rec_OSFileWrite, 0x31C548},
        {"_Z18OS_FileSetPositionPvi", (void*)&recVPI<kFileSetPos>, 0x31BF34},
        {"_ZN23TextureListingContainerD1Ev", (void*)&recVP<kContainerDtor>, 0x2837D4},
        {"_ZN15TextureDatabase11LoadEntriesEbb", (void*)&recIP<kLoadEntriesSink>, 0x284204},
        {"_ZN15TextureDatabase10LoadThumbsE21TextureDatabaseFormatb",
         (void*)&recIP<kLoadThumbsSink>, 0x284A9C},
        {"_ZN15TextureDatabase15LoadDataOffsetsE21TextureDatabaseFormatR8TDBArrayIjERPvb",
         (void*)&recIP<kLoadOffsetsSink>, 0x284BB8},
        {"_Znwm", (void*)&rec_Malloc, 0}};
    static const RDesc rd[] = {
        {"_ZN15TextureDatabase9LoadEntryEPcb", 0x2839E0, false},
        {"_ZNK14TextureListing12GetTotalSizeEv", 0x28324C, false},
        {"_ZN15TextureDatabase12LoadDataFileEPKcR8TDBArrayI23TextureListingContainerE", 0x2845B4, false},
        {"_ZN22TextureDatabaseRuntime11SortEntriesEb", 0x286CF8, false},
        {"_ZN22TextureDatabaseRuntime12GetRWTextureEi", 0x285710, false},
        {"_ZN22TextureDatabaseRuntime15LoadFullTextureEj", 0x28582C, false}};
    Sides s; SavedGlobals saved;
    if (!setup(c, s, saved, claims, NARR(claims), gd, NARR(gd), sd,
               NARR(sd), rd, NARR(rd), "b3rw texdb setup")) return;
    auto seedDb = [](int side, int db) {
        zeroFab(side, db, 0x200);
        std::strcpy((char*)fab(side, 19), "testdb");
        putFab(side, db, 0x08, 19);
        // categories F20 entries F21 thumbs[1] F22 toFree F23
        putVal<uint32_t>(side, db, 0x10, 4);
        putVal<uint32_t>(side, db, 0x14, 1);
        putFab(side, db, 0x18, 20);
        putVal<uint32_t>(side, db, 0x20, 4);
        putVal<uint32_t>(side, db, 0x24, 2);
        putFab(side, db, 0x28, 21);
        for (int f = 0; f < 6; ++f) {
            putVal<uint32_t>(side, db, 0x30 + f * 0x10, 4);
            putVal<uint32_t>(side, db, 0x34 + f * 0x10, 2);
            putFab(side, db, 0x38 + f * 0x10, 22);
        }
        putVal<uint32_t>(side, db, 0x90, 4);
        putVal<uint32_t>(side, db, 0x94, 0);
        putFab(side, db, 0x98, 23);
        putVal<uint32_t>(side, db, 0xA0, 1);
        zeroFab(side, 20, 0x80);
        std::strcpy((char*)fab(side, 18), "cat0");
        putFab(side, 20, 0x00, 18);
        putVal<uint16_t>(side, 20, 0x14, 2);
        putVal<uint16_t>(side, 20, 0x16, 1);
        zeroFab(side, 21, 0x100);
        for (int i = 0; i < 2; ++i) {
            unsigned char* e = fab(side, 21) + i * 0x1F;
            std::memcpy(e, fab(side, 19), 8);
            uint32_t h = 100 + i * 50;
            std::memcpy(e + 8, &h, 4);
            uint16_t packed = 0x102, flags = 1;
            std::memcpy(e + 0xC, &packed, 2);
            std::memcpy(e + 0xE, &flags, 2);
        }
        zeroFab(side, 22, 0x100);
        zeroFab(side, 23, 0x40);
        // runtime arrays
        putVal<uint32_t>(side, db, 0xF0, 4);
        putVal<uint32_t>(side, db, 0xF4, 2);
        putFab(side, db, 0xF8, 24);
        putVal<uint32_t>(side, db, 0x100, 16);
        putVal<uint32_t>(side, db, 0x104, 0);
        putFab(side, db, 0x108, 25);
        zeroFab(side, 24, 0x40); zeroFab(side, 25, 0x80);
    };
    auto seed = [&](int side) {
        zeroGlob(side, 0); zeroGlob(side, 1); zeroGlob(side, 2);
        putGlobVal<uint8_t>(side, 2, 3, 1);
        putGlobVal<int>(side, 3, 0, 0x80);
        seedDb(side, 1);
    };
    script(c, {"call LoadEntries", "call LoadDataFile",
               "call LoadThumbs", "call LoadDataOffsets",
               "call ReloadEntries", "call Load"},
           {"asing"}, "b3rw texdb dasar", [&](int side) {
        int r;
        seed(side);
        const char* txt =
            "cat=x name=cat0 onfoot=5 slow=6 fast=7 defaultformat=2 defaultstream=1\n"
            "alpha format=3 width=8 height=4\n"
            "beta format=2 streammode=1\n";
        setSeqStr(txt);
        g_pre.retInt[kOSFileOpen][0] = 0;
        g_pre.retTag[kOSFileOpen][0] = 12;
        g_pre.retInt[kOSFileSize][0] = (int)std::strlen(txt);
        g_pre.retTag[kMalloc][0] = 26;
        for (int i = 1; i < 16; ++i) g_pre.retTag[kMalloc][i] = 20 + (i % 8);
        for (int i = 0; i < 16; ++i) g_pre.retTag[kStrdup][i] = 27 + (i % 4);
        invokeClaim(0, [&](void* fn){
            r = reinterpret_cast<int (*)(void*, bool, bool)>(fn)(fab(side,1), false, false);
        });
        out("call LoadEntries ret=" + num(r) + " " + snap());
        seed(side);
        {
            unsigned char buf[128] = {};
            for (int i = 0; i < 2; ++i) {
                unsigned char* rec = buf + i * 32;
                uint16_t hash = 100 + i * 50, fmt = 2, w = 4, h = 2;
                std::memcpy(rec, &hash, 2); std::memcpy(rec + 2, &fmt, 2);
                std::memcpy(rec + 4, &w, 2); std::memcpy(rec + 6, &h, 2);
                uint32_t stored = 20, seg = 0;
                std::memcpy(rec + 8, &stored, 4);
                std::memcpy(rec + 12, &seg, 4);
                for (int j = 0; j < 16; ++j) rec[16 + j] = (unsigned char)(i * 16 + j);
            }
            setSeq(buf, 64);
            g_pre.retInt[kOSFileSize][0] = 64;
        }
        g_pre.retInt[kOSFileOpen][0] = 0;
        g_pre.retTag[kOSFileOpen][0] = 12;
        g_pre.retTag[kMalloc][0] = 26;
        for (int i = 1; i < 16; ++i) g_pre.retTag[kMalloc][i] = 22 + (i % 4);
        std::strcpy((char*)fab(side, 19), "file.tmb");
        invokeClaim(1, [&](void* fn){
            r = reinterpret_cast<int (*)(void*, const char*, void*)>(fn)(
                fab(side,1), (char*)fab(side,19), fab(side,1) + 0x40);
        });
        out("call LoadDataFile ret=" + num(r) + " " + snap());
        seed(side);
        {
            unsigned char buf[64] = {};
            uint32_t stored = 20, seg = 0;
            std::memcpy(buf + 8, &stored, 4);
            std::memcpy(buf + 12, &seg, 4);
            setSeq(buf, 64);
            g_pre.retInt[kOSFileSize][0] = 64;
        }
        g_pre.retInt[kOSFileOpen][0] = 0;
        g_pre.retTag[kOSFileOpen][0] = 12;
        g_pre.retTag[kMalloc][0] = 26;
        invokeClaim(2, [&](void* fn){
            r = reinterpret_cast<int (*)(void*, int, bool)>(fn)(fab(side,1), 1, false);
        });
        out("call LoadThumbs ret=" + num(r) + " " + snap());
        seed(side);
        {
            unsigned char buf[128] = {};
            uint32_t tocSize = 64;
            std::memcpy(buf, &tocSize, 4);
            uint32_t offs[2] = {0, 32};
            std::memcpy(buf + 4, offs, 8);
            setSeq(buf, 64);
            g_pre.retInt[kOSFileSize][0] = 64;
        }
        g_pre.retInt[kOSFileOpen][0] = 0;
        g_pre.retInt[kOSFileOpen][1] = 0;
        g_pre.retTag[kOSFileOpen][0] = 12;
        g_pre.retTag[kOSFileOpen][1] = 13;
        for (int i = 0; i < 16; ++i) g_pre.retTag[kMalloc][i] = 24 + (i % 2);
        zeroFab(side, 14, 0x20);
        putVal<uint32_t>(side, 14, 0, 4); putFab(side, 14, 8, 24);
        zeroFab(side, 15, 0x10);
        invokeClaim(3, [&](void* fn){
            r = reinterpret_cast<int (*)(void*, int, void*, void*, bool)>(fn)(
                fab(side,1), 1, fab(side,14), fab(side,15), false);
        });
        out("call LoadDataOffsets ret=" + num(r) + " " + snap());
        seed(side);
        g_pre.retInt[kLoadEntriesSink][0] = 1;
        for (int i = 0; i < 16; ++i) g_pre.retTag[kMalloc][i] = 26 + (i % 4);
        invokeClaim(4, [&](void* fn){
            reinterpret_cast<void (*)(void*)>(fn)(fab(side,1));
        });
        out("call ReloadEntries " + snap());
        seed(side);
        g_pre.retTag[kMalloc][0] = 1;
        for (int i = 1; i < 16; ++i) g_pre.retTag[kMalloc][i] = 24 + (i % 4);
        g_pre.retTag[kStrdup][0] = 19;
        g_pre.retInt[kLoadEntriesSink][0] = 1;
        g_pre.retInt[kLoadThumbsSink][0] = 1;
        g_pre.retInt[kLoadOffsetsSink][0] = 1;
        std::strcpy((char*)fab(side, 19), "testdb");
        void* db = nullptr;
        invokeClaim(5, [&](void* fn){
            db = reinterpret_cast<void* (*)(const char*, bool, int)>(fn)(
                (char*)fab(side,19), false, 1);
        });
        out("call Load ret=" + ptrTag(db) + " " + snap());
        dumpState();
    });
    script(c, {"mutasi(mode=1)", "call LoadThumbs reentrant"},
           {"asing"}, "b3rw texdb mutasi", [&](int side) {
        seed(side);
        unsigned char buf[64] = {};
        uint32_t stored = 20;
        std::memcpy(buf + 8, &stored, 4);
        setSeq(buf, 64);
        g_pre.retInt[kOSFileSize][0] = 64;
        g_pre.retInt[kOSFileSize][1] = 64;
        g_pre.retTag[kMalloc][0] = 26;
        g_pre.retTag[kMalloc][1] = 26;
        setMutate(kOSFileOpen, 1, 1, [&](int) {
            setSeq(buf, 64);
            invokeClaim(2, [&](void* fn){
                int r = reinterpret_cast<int (*)(void*, int, bool)>(fn)(fab(side,1), 1, false);
                out("call LoadThumbs reentrant ret=" + num(r) + " " + snap());
            });
            setSeq(buf, 64);
        });
        invokeClaim(2, [&](void* fn){
            int r = reinterpret_cast<int (*)(void*, int, bool)>(fn)(fab(side,1), 1, false);
            out("call LoadThumbs mutasi ret=" + num(r) + " " + snap());
        });
        dumpState();
    });
}

// G. BMP/PNG 3
void runImage(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_Z15RtBMPImageWriteP7RwImagePKc", 0x289DDC},
        {"_Z15RtPNGImageWriteP7RwImagePKc", 0x2AD4D0},
        {"_Z14RtPNGImageReadPKc", 0x2AD8C8}};
    static const GDesc gd[] = {
        {"RwEngineInstance", 0x89A358, 8, "rev_RwEngineInstance", false, 0, 0}};
    static const SDesc sd[] = {
        {"_Z12RwStreamOpen12RwStreamType18RwStreamAccessTypePKv",
         (void*)&recPU<kStreamOpen>, 0x280E44},
        {"_Z13RwStreamCloseP8RwStreamPv", (void*)&recIP<kStreamClose>, 0x280D24},
        {"_Z13RwStreamWriteP8RwStreamPKvj", (void*)&rec_StreamWrite, 0x280A84},
        {"_Z18RwStreamWriteInt32P8RwStreamPKij", (void*)&rec_StreamWriteInt32, 0x27CBE4},
        {"png_create_info_struct", (void*)&recPP<kPngCreateInfo>, 0x28BB34},
        {"png_create_write_struct_2", (void*)&rec_PngCreate<kPngCreateWrite>, 0x2A61C4},
        {"png_create_read_struct_2", (void*)&rec_PngCreate<kPngCreateRead>, 0x294424},
        {"png_destroy_write_struct", (void*)&recVP<kPngDestroyWrite>, 0x2A66B4},
        {"png_destroy_read_struct", (void*)&recVP<kPngDestroyRead>, 0x2954EC},
        {"png_set_IHDR", (void*)&rec_PngSetIHDR, 0x2A3600},
        {"png_set_PLTE", (void*)&recVPI<kPngSetPLTE>, 0x2A3CC4},
        {"png_set_longjmp_fn", (void*)&rec_PngSetLongjmp, 0x291238},
        {"png_set_packing", (void*)&recVP<kPngSetPacking>, 0x2A4E94},
        {"png_set_tRNS", (void*)&recVPI<kPngSetTRNS>, 0x2A4408},
        {"png_set_write_fn", (void*)&recVPP<kPngSetWriteFn>, 0x2A59C4},
        {"png_set_read_fn", (void*)&recVPP<kPngSetReadFn>, 0x298F54},
        {"png_write_end", (void*)&recVPP<kPngWriteEnd>, 0x2A5F20},
        {"png_write_image", (void*)&recVPP<kPngWriteImage>, 0x2A65CC},
        {"png_write_info", (void*)&recVPP<kPngWriteInfo>, 0x2A5C20},
        {"png_read_info", (void*)&recVPP<kPngReadInfo>, 0x294478},
        {"png_read_image", (void*)&recVPP<kPngReadImage>, 0x294E3C},
        {"png_read_end", (void*)&recVPP<kPngReadEnd>, 0x294F38},
        {"png_get_IHDR", (void*)&rec_PngGetIHDR, 0x292150},
        {"png_get_PLTE", (void*)&rec_PngGetPLTE, 0x29244C},
        {"png_get_tRNS", (void*)&rec_PngGetTRNS, 0x292528},
        {"png_get_valid", (void*)&recIP<kPngGetValid>, 0x2915A8},
        {"png_set_strip_16", (void*)&recVP<kPngStrip16>, 0x299234},
        {"png_set_expand_gray_1_2_4_to_8", (void*)&recVP<kPngExpandGray>, 0x29A074},
        {"png_set_filler", (void*)&recVPU<kPngFiller>, 0x2A4F34},
        {"png_set_gray_to_rgb", (void*)&recVP<kPngGrayToRgb>, 0x29A114},
        {"setjmp", (void*)&rec_Setjmp, 0},
        {"_Z10RwErrorSetP7RwError", (void*)&recVP<kRwErrorSet>, 0x27D274},
        {"_Z8_rwerroriz", (void*)&rec_RwError, 0x27D308},
        {"_Z13RwImageCreateiii", (void*)&rec_ImageCreate, 0x2709D8},
        {"_Z14RwImageDestroyP7RwImage", (void*)&recIP<kImageDestroy>, 0x270A50},
        {"_Z17RwImageFreePixelsP7RwImage", (void*)&recIP<kImageAllocate>, 0x270AD4},
        {"_Z21RwImageAllocatePixelsP7RwImage", (void*)&recIP<kImageAlloc2>, 0x270B1C}};
    Sides s; SavedGlobals saved;
    if (!setup(c, s, saved, claims, NARR(claims), gd, NARR(gd), sd,
               NARR(sd), nullptr, 0, "b3rw image setup")) return;
    auto seed = [](int side, int depth) {
        seedEngine(side, 7); putGlobFab(side, 0, 0, 7);
        seedImage(side, 1, 4, 2, depth, 16);
        std::strcpy((char*)fab(side, 19), "img.out");
        zeroFab(side, 3, 0x40);
    };
    script(c, {"call BMPWrite", "call PNGWrite", "call PNGRead",
               "call PNGWrite setjmp", "call PNGRead setjmp"},
           {"asing"}, "b3rw image dasar", [&](int side) {
        void* r = nullptr;
        seed(side, 32); g_pre.retTag[kStreamOpen][0] = 3;
        g_pre.retTag[kEngineMalloc][0] = 21;
        invokeClaim(0, [&](void* fn){
            r = reinterpret_cast<void* (*)(void*, const char*)>(fn)(fab(side,1), (char*)fab(side,19));
        });
        out("call BMPWrite ret=" + ptrTag(r) + " " + snap());
        seed(side, 8); g_pre.retTag[kStreamOpen][0] = 3;
        g_pre.retTag[kPngCreateWrite][0] = 8;
        g_pre.retTag[kPngCreateInfo][0] = 9;
        g_pre.retTag[kPngSetLongjmp][0] = 10;
        g_pre.retInt[kSetjmp][0] = 0;
        g_pre.retTag[kEngineMalloc][0] = 21;
        g_pre.retTag[kEngineMalloc][1] = 22;
        g_pre.retTag[kEngineMalloc][2] = 23;
        invokeClaim(1, [&](void* fn){
            r = reinterpret_cast<void* (*)(void*, const char*)>(fn)(fab(side,1), (char*)fab(side,19));
        });
        out("call PNGWrite ret=" + ptrTag(r) + " " + snap());
        seed(side, 8); g_pre.retTag[kStreamOpen][0] = 3;
        g_pre.retTag[kPngCreateRead][0] = 8;
        g_pre.retTag[kPngCreateInfo][0] = 9;
        g_pre.retTag[kPngSetLongjmp][0] = 10;
        g_pre.retInt[kSetjmp][0] = 0;
        g_pre.retInt[kPngGetIHDR][0] = 3;
        g_pre.retTag[kImageCreate][0] = 1;
        g_pre.retInt[kImageAlloc2][0] = 1;
        g_pre.retTag[kEngineMalloc][0] = 21;
        g_pre.retInt[kPngGetValid][0] = 1;
        g_pre.retInt[kPngGetValid][1] = 1;
        g_pre.retTag[kPngGetPLTE][0] = 18;
        g_pre.retTag[kPngGetTRNS][0] = 17;
        invokeClaim(2, [&](void* fn){
            r = reinterpret_cast<void* (*)(const char*)>(fn)((char*)fab(side,19));
        });
        out("call PNGRead ret=" + ptrTag(r) + " " + snap());
        seed(side, 32); g_pre.retTag[kStreamOpen][0] = 3;
        g_pre.retTag[kPngCreateWrite][0] = 8;
        g_pre.retTag[kPngCreateInfo][0] = 9;
        g_pre.retTag[kPngSetLongjmp][0] = 10;
        g_pre.retInt[kSetjmp][0] = 1;
        invokeClaim(1, [&](void* fn){
            r = reinterpret_cast<void* (*)(void*, const char*)>(fn)(fab(side,1), (char*)fab(side,19));
        });
        out("call PNGWrite setjmp ret=" + ptrTag(r) + " " + snap());
        seed(side, 32); g_pre.retTag[kStreamOpen][0] = 3;
        g_pre.retTag[kPngCreateRead][0] = 8;
        g_pre.retTag[kPngCreateInfo][0] = 9;
        g_pre.retTag[kPngSetLongjmp][0] = 10;
        g_pre.retInt[kSetjmp][0] = 1;
        invokeClaim(2, [&](void* fn){
            r = reinterpret_cast<void* (*)(const char*)>(fn)((char*)fab(side,19));
        });
        out("call PNGRead setjmp ret=" + ptrTag(r) + " " + snap());
        dumpState();
    });
    script(c, {"mutasi(mode=1)", "call BMPWrite reentrant"},
           {"asing"}, "b3rw image mutasi", [&](int side) {
        seed(side, 32); g_pre.retTag[kStreamOpen][0] = 3;
        g_pre.retTag[kStreamOpen][1] = 3;
        g_pre.retTag[kEngineMalloc][0] = 21;
        g_pre.retTag[kEngineMalloc][1] = 21;
        setMutate(kStreamWrite, 2, 1, [&](int) {
            invokeClaim(0, [&](void* fn){
                void* r = reinterpret_cast<void* (*)(void*, const char*)>(fn)(fab(side,1), (char*)fab(side,19));
                out("call BMPWrite reentrant ret=" + ptrTag(r) + " " + snap());
            });
        });
        invokeClaim(0, [&](void* fn){
            void* r = reinterpret_cast<void* (*)(void*, const char*)>(fn)(fab(side,1), (char*)fab(side,19));
            out("call BMPWrite mutasi ret=" + ptrTag(r) + " " + snap());
        });
        dumpState();
    });
}

// H. World sector/node/pipe 7
void runWorld(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_ZL24WorldSectorDeinstanceAllP8RpSector", 0x2C63A8},
        {"_ZL25WorldSectorDestroyRecurseP8RpSector", 0x2C6484},
        {"_Z34_rxOpenGLDefaultAtomicAllInOneNodeP14RxPipelineNodePK19RxPipelineNodeParam", 0x2CB5E0},
        {"_ZL29openglWorldSectorAllInOneNodeP14RxPipelineNodePK19RxPipelineNodeParam", 0x2CBFC4},
        {"_ZL34openglDefaultWorldSectorInstanceCBPvP24RxOpenGLMeshInstanceDataii", 0x2CC194},
        {"_Z17_rxOpenGLInstancePvS_PP10RwResEntryP12RpMeshHeaderiPFiS_P24RxOpenGLMeshInstanceDataiiE", 0x2CD0F0},
        {"_Z32_rxOpenGLDefaultAllInOneRenderCBP10RwResEntryPvhj", 0x2CD73C}};
    static const GDesc gd[] = {
        {"sectorTKList", 0x85BF70, 32, "rev_sectorTKList", false, 0, 0},
        {"RwEngineInstance", 0x89A358, 8, "rev_RwEngineInstance", false, 0, 0},
        {"resourcesModule", 0x89A8D0, 8, "rev_resourcesModule", false, 0, 0},
        {"meshModule", 0x89B1A8, 8, "rev_meshModule", false, 0, 0},
        {"_rwOpenGLLightingEnabled", 0x89B2E0, 4, "rev__rwOpenGLLightingEnabled", false, 0, 0},
        {"_rwOpenGLColorMaterialEnabled", 0x89B2E4, 4, "rev__rwOpenGLColorMaterialEnabled", false, 0, 0},
        {"_rwOpenGLOpaqueBlack", 0x89B2D0, 16, "rev__rwOpenGLOpaqueBlack", false, 0, 0},
        {"_rwOpenGLNormalizeEnabled", 0x89B2E8, 4, "rev__rwOpenGLNormalizeEnabled", false, 0, 0},
        {"_rwOpenGLPrimConvTbl", 0x89B320, 28, "rev__rwOpenGLPrimConvTbl", false, 0, 0},
        {"skipBlendRender", 0x89B350, 1, "rev_skipBlendRender", false, 0, 0},
        {"skipNonblendRender", 0x89B351, 1, "rev_skipNonblendRender", false, 0, 0},
        {"emu_InternalBlendEnabled", 0x891178, 1, "rev_emu_InternalBlendEnabled", false, 0, 0},
        {"RasterExtOffset", 0x890108, 4, "rev_RasterExtOffset", false, 0, 0}};
    static const SDesc sd[] = {
        {"_Z13_rpTieDestroyP5RpTie", (void*)&recVP<kTieDestroy>, 0x2C6F1C},
        {"_Z18_rpLightTieDestroyP10RpLightTie", (void*)&recVP<kLightTieDestroy>, 0x2C6EBC},
        {"_Z23RwResourcesFreeResEntryP10RwResEntry", (void*)&recVP<kFreeResEntry>, 0x28021C},
        {"_Z29_rwPluginRegistryDeInitObjectPK16RwPluginRegistryPv",
         (void*)&recVPP<kPluginDeInit>, 0x2818CC},
        {"_Z13RwFrameGetLTMP7RwFrame", (void*)&recPP<kFrameLTM>, 0x26FE10},
        {"_Z13emu_glDisablej", (void*)&recVU<kGlDisable>, 0x24E5F8},
        {"_Z15emu_glPopMatrixv", (void*)&recV0<kPopMatrix>, 0x24DA00},
        {"_Z17_rxOpenGLInstancePvS_PP10RwResEntryP12RpMeshHeaderiPFiS_P24RxOpenGLMeshInstanceDataiiE",
         (void*)&recPU<kRasterCreate>, 0x2CD0F0},
        {"_Z23emu_glPushAndLoadMatrixPf", (void*)&recVP<kPushLoadMatrix>, 0x24D960},
        {"_Z15emu_ArraysResetv", (void*)&recV0<kArraysReset>, 0x25022C},
        {"_Z15emu_ArraysStorehh", (void*)&rec_ArraysStore, 0x250324},
        {"_Z16emu_ArraysVertexPvjjj", (void*)&rec_ArraysVertex, 0x250288},
        {"_Z17emu_ArraysIndicesPvjj", (void*)&rec_ArraysIndices, 0x250240},
        {"_Z22emu_ArraysVertexAttribjijhi", (void*)&rec_ArraysVertexAttrib, 0x2502BC},
        {"malloc", (void*)&rec_Malloc, 0},
        {"_Z27RwResourcesAllocateResEntryPvPP10RwResEntryiPFvS1_E",
         (void*)&recPU<kAllocResEntry>, 0x28035C},
        {"_Z14emu_glColor4fvPKf", (void*)&recVP<kGlColor4fv>, 0x24997C},
        {"_Z20emu_ArraysDrawStoredyj", (void*)&recVPU<kArraysDrawStored>, 0x2503B8},
        {"_Z23_rwOpenGLSetRenderState13RwRenderStatePv", (void*)&recVPI<kSetRenderState>, 0x2406FC},
        {"_Z23emu_EnableAlphaModulatef", (void*)&recVPFloat<kEnableAlphaMod>, 0x24D834},
        {"_Z24emu_DisableAlphaModulatev", (void*)&recV0<kDisableAlphaMod>, 0x24D804},
        {"_Z28emu_ArraysDrawStoredSeparateyyjjj", (void*)&recVIIII<kArraysDrawSep>, 0x2504A0},
        {"_Z31_rwOpenGLSetRenderStateNoExtras13RwRenderStatePv", (void*)&recVPI<kSetRenderStateNE>, 0x2405B8},
        {"_Z36_rwOpenGLLightsSetMaterialPropertiesPK10RpMaterialj",
         (void*)&recVPU<kLightsMaterial>, 0x2CCED0}};
    Sides s; SavedGlobals saved;
    if (!setup(c, s, saved, claims, NARR(claims), gd, NARR(gd), sd,
               NARR(sd), nullptr, 0, "b3rw world setup")) return;
    auto seedSector = [](int side, int idx, int type) {
        zeroFab(side, idx, 0x100);
        putVal<int>(side, idx, 0, type);
        if (type == -1) {
            putFab(side, idx, 0x08, 21);
            putFab(side, idx, 0x10, 22);
            putFab(side, idx, 0x18, 23);
            putFab(side, idx, 0x20, 24);
            putFab(side, idx, 0x60, 25);
            putFab(side, idx, 0x68, 26);
            for (int li = 0; li < 3; ++li) {
                size_t off = 0x70 + li * 0x10;
                putPtr(side, idx, off, fab(side, idx) + off);
                putPtr(side, idx, off + 8, fab(side, idx) + off);
            }
            putFab(side, idx, 0xD0, 27);
            putVal<uint16_t>(side, idx, 0xE2, 4);
            putVal<uint16_t>(side, idx, 0xE4, 2);
        }
    };
    auto seed = [&](int side) {
        seedEngine(side, 7); putGlobFab(side, 1, 0, 7);
        putGlobVal<int>(side, 2, 0, 0x100);
        putGlobVal<int>(side, 3, 0, 0x180);
        putGlobVal<int>(side, 4, 0, 1);
        putGlobVal<int>(side, 5, 0, 1);
        putGlobVal<int>(side, 7, 0, 1);
        putGlobVal<uint8_t>(side, 9, 0, 0);
        putGlobVal<uint8_t>(side, 10, 0, 0);
        putGlobVal<uint8_t>(side, 11, 0, 0);
        putGlobVal<int>(side, 12, 0, 0x80);
        uint32_t prim[7] = {0,1,3,4,5,6,0};
        std::memcpy(glob(side, 8), prim, sizeof prim);
        // engine world F8 flags, usedEntries di engine+0x100+0x40
        putFab(side, 7, 0x08, 8); zeroFab(side, 8, 0x40);
        putVal<uint32_t>(side, 8, 0x10, 0x84);
        zeroFab(side, 20, 0x40);
        // plane F1 -> leaf F2, empty F3
        seedSector(side, 1, 0);
        putFab(side, 1, 0x08, 2); putFab(side, 1, 0x10, 3);
        seedSector(side, 2, -1);
        seedSector(side, 3, -2);
        for (int i = 21; i <= 27; ++i) zeroFab(side, i, 0x80);
        putVal<uint16_t>(side, 27, 0x04, 1); // mesh numMeshes
        putVal<uint16_t>(side, 27, 0x06, 7); // serial
        // node F10 private F11 params F12 atomic F13 geometry F14
        zeroFab(side, 10, 0x40); putFab(side, 10, 0x28, 11);
        zeroFab(side, 11, 0x30);
        putPtr(side, 11, 0x08, (void*)&rec_Cb);
        putPtr(side, 11, 0x10, (void*)&rec_Cb);
        putPtr(side, 11, 0x18, (void*)&rec_Cb);
        putPtr(side, 11, 0x20, (void*)&rec_Cb);
        zeroFab(side, 12, 0x10); putFab(side, 12, 0, 13);
        zeroFab(side, 13, 0xC0); putFab(side, 13, 0x08, 4);
        putFab(side, 13, 0x30, 14); putFab(side, 13, 0x28, 26);
        zeroFab(side, 14, 0xC0);
        putVal<uint32_t>(side, 14, 0x10, 0x84);
        putVal<int>(side, 14, 0x1C, 4);
        putVal<int>(side, 14, 0x20, 1);
        putFab(side, 14, 0x90, 27);
        putFab(side, 14, 0x98, 26);
        zeroFab(side, 26, 0x100);
        // RwResEntry::link.next 0x00 harus null; zeroFab
        // menulis g_vt sehingga AtomicNode menulis lewat
        // link.prev=null (fault, ret sampah 55/15 batch66).
        putPtr(side, 26, 0, nullptr);
        putVal<uint16_t>(side, 26, 0x30, 7);
        putVal<uint16_t>(side, 26, 0x32, 1);
        // mesh instance di resEntry+0x34: material F15
        zeroFab(side, 15, 0x40);
        putVal<uint32_t>(side, 15, 0x08, 0xFFFFFFFFu);
        putFab(side, 26, 0x34 + 0x48, 15);
        putVal<uint32_t>(side, 26, 0x34 + 0x50, 1);
        zeroFab(side, 16, 0x60); // instanceData
        putVal<uint32_t>(side, 16, 0x0C, 4);
        putFab(side, 16, 0x48, 15);
        putVal<uint32_t>(side, 16, 0x50, 1);
        zeroFab(side, 17, 0x40); // resEntryPtr slot
        zeroFab(side, 18, 0x40);
        for (int i = 0; i < 16; ++i) putVal<float>(side, 18, i * 4, 0.25f * i);
    };
    script(c, {"call Deinstance", "call Destroy", "call AtomicNode",
               "call WorldNode", "call WorldInstance", "call Instance",
               "call RenderCB"},
           {"asing"}, "b3rw world dasar", [&](int side) {
        int r = 0;
        seed(side);
        invokeClaim(0, [&](void* fn){
            reinterpret_cast<void (*)(void*)>(fn)(fab(side,1));
        });
        out("call Deinstance " + snap());
        seed(side);
        invokeClaim(1, [&](void* fn){
            reinterpret_cast<void (*)(void*)>(fn)(fab(side,1));
        });
        out("call Destroy " + snap());
        seed(side); g_pre.retInt[kCb][0] = 1;
        for (int i = 1; i < 16; ++i) g_pre.retInt[kCb][i] = 1;
        g_pre.retTag[kFrameLTM][0] = 18;
        invokeClaim(2, [&](void* fn){
            r = reinterpret_cast<int (*)(void*, const void*)>(fn)(fab(side,10), fab(side,12));
        });
        out("call AtomicNode ret=" + num(r) + " " + snap());
        seed(side); putFab(side, 12, 0, 2);
        for (int i = 0; i < 16; ++i) g_pre.retInt[kCb][i] = 1;
        invokeClaim(3, [&](void* fn){
            r = reinterpret_cast<int (*)(void*, const void*)>(fn)(fab(side,10), fab(side,12));
        });
        out("call WorldNode ret=" + num(r) + " " + snap());
        seed(side); g_pre.retTag[kMalloc][0] = 21;
        invokeClaim(4, [&](void* fn){
            r = reinterpret_cast<int (*)(void*, void*, int, int)>(fn)(fab(side,2), fab(side,16), 0, 0);
        });
        out("call WorldInstance ret=" + num(r) + " " + snap());
        seed(side); g_pre.retTag[kAllocResEntry][0] = 26;
        g_pre.retInt[kCb][0] = 1;
        void* rp = nullptr;
        invokeClaim(5, [&](void* fn){
            rp = reinterpret_cast<void* (*)(void*, void*, void*, void*, int, void*)>(fn)(
                fab(side,13), fab(side,14), fab(side,17), fab(side,27), 0, (void*)&rec_Cb);
        });
        out("call Instance ret=" + ptrTag(rp) + " " + snap());
        seed(side);
        invokeClaim(6, [&](void* fn){
            reinterpret_cast<void (*)(void*, void*, uint8_t, uint32_t)>(fn)(
                fab(side,26), fab(side,13), 200, 0x84);
        });
        out("call RenderCB " + snap());
        dumpState();
    });
    script(c, {"mutasi(mode=1)", "call RenderCB reentrant"},
           {"asing"}, "b3rw world mutasi", [&](int side) {
        seed(side);
        setMutate(kArraysDrawStored, 1, 1, [&](int) {
            invokeClaim(6, [&](void* fn){
                reinterpret_cast<void (*)(void*, void*, uint8_t, uint32_t)>(fn)(
                    fab(side,26), fab(side,13), 100, 0);
                out("call RenderCB reentrant " + snap());
            });
        });
        invokeClaim(6, [&](void* fn){
            reinterpret_cast<void (*)(void*, void*, uint8_t, uint32_t)>(fn)(
                fab(side,26), fab(side,13), 200, 0x84);
            out("call RenderCB mutasi " + snap());
        });
        dumpState();
    });
}

// I. CustomCar/Grass/Plant/Visibility 10
void runCustom(dt::Ctx& c) {
    static const CDesc claims[] = {
        {"_ZN24CCustomCarEnvMapPipeline18CustomPipeRenderCBEP10RwResEntryPvhj", 0x38D1D0},
        {"_ZN24CCustomCarEnvMapPipeline25CreateCustomOpenGLObjPipeEv", 0x38D7D0},
        {"_ZN24CCustomCarEnvMapPipeline25pluginSpecMatStreamReadCBEP8RwStreamiPvii", 0x38E768},
        {"_ZN14CGrassRenderer19FlushTriPlantBufferEv", 0x38ED4C},
        {"_ZN14CGrassRenderer13DrawTriPlantsEP10PPTriPlantiPP8RpAtomicP11RwMatrixTag", 0x38EF20},
        {"_ZN9CPlantMgr14_UpdateLocTrisERK7CVectori", 0x38FCA0},
        {"_ZN9CPlantMgr34_ProcessEntryCollisionDataSectionsEP17CPlantColEntEntryRK7CVectori", 0x3900E4},
        {"_ZN9CPlantMgr48_ProcessEntryCollisionDataSections_RemoveLocTrisEP17CPlantColEntEntryRK7CVectoriii", 0x39029C},
        {"_ZN9CPlantMgr45_ProcessEntryCollisionDataSections_AddLocTrisEP17CPlantColEntEntryRK7CVectoriii", 0x3904C0},
        {"_ZN18CVisibilityPlugins21RenderWeaponPedsForPCEv", 0x6F99F4}};
    static const GDesc gd[] = {
        {"pDirect", 0xD282B8, 8, "rev_pDirect", false, 0, 0},
        {"g_realTimeShadowMan", 0xCEB040, 368, "rev_g_realTimeShadowMan", false, 0, 0x160},
        {"_ZN14MobileSettings8settingsE", 0x8BEB38, 1480, "rev__ZN14MobileSettings8settingsE", false, 0, 0x140},
        {"_ZN8CMirrors12TypeOfMirrorE", 0xCFE670, 4, "rev__ZN8CMirrors12TypeOfMirrorE", false, 0, 0},
        {"carLodLerp", 0x88DCF4, 4, "rev_carLodLerp", false, 0, 0},
        {"_ZN24CCustomCarEnvMapPipeline21ms_envMapPluginOffsetE", 0x85EBC0, 4,
         "rev__ZN24CCustomCarEnvMapPipeline21ms_envMapPluginOffsetE", false, 0, 0},
        {"_ZN24CCustomCarEnvMapPipeline26ms_specularMapPluginOffsetE", 0x85EBC8, 4,
         "rev__ZN24CCustomCarEnvMapPipeline26ms_specularMapPluginOffsetE", false, 0, 0},
        {"_ZN24CCustomCarEnvMapPipeline25m_gSpecMapPipeMatDataPoolE", 0x8EAC20, 8,
         "rev__ZN24CCustomCarEnvMapPipeline25m_gSpecMapPipeMatDataPoolE", false, 0, 0},
        {"_rwOpenGLLightingEnabled", 0x89B2E0, 4, "rev__rwOpenGLLightingEnabled", false, 0, 0},
        {"_rwOpenGLColorMaterialEnabled", 0x89B2E4, 4, "rev__rwOpenGLColorMaterialEnabled", false, 0, 0},
        {"_rwOpenGLOpaqueBlack", 0x89B2D0, 16, "rev__rwOpenGLOpaqueBlack", false, 0, 0},
        {"RasterExtOffset", 0x890108, 4, "rev_RasterExtOffset", false, 0, 0},
        {"_ZN14CGrassRenderer14m_vecCameraPosE", 0x8EAC38, 12, "rev__ZN14CGrassRenderer14m_vecCameraPosE", false, 0, 0},
        {"_ZN14CGrassRenderer13m_windBendingE", 0x8EAC44, 4, "rev__ZN14CGrassRenderer13m_windBendingE", false, 0, 0},
        {"_ZN14CGrassRenderer11m_closeDistE", 0x8EAC48, 4, "rev__ZN14CGrassRenderer11m_closeDistE", false, 0, 0},
        {"_ZN14CGrassRenderer9m_farDistE", 0x85EBD0, 4, "rev__ZN14CGrassRenderer9m_farDistE", false, 0, 0},
        {"_ZL14_pPlantTexture", 0x8EB980, 8, "rev__ZL14_pPlantTexture", true, 0, 0},
        {"_ZL16PPTriPlantBuffer", 0x8EAC50, 3376, "rev__ZL16PPTriPlantBuffer", true, 0, 0x200},
        {"g_fx", 0xA062A8, 168, "rev_g_fx", false, 0, 0x20},
        {"_ZN9CPlantMgr22m_UnusedLocTriListHeadE", 0x8EB990, 8,
         "rev__ZN9CPlantMgr22m_UnusedLocTriListHeadE", false, 0, 0},
        {"_ZN9CPlantMgr21m_CloseLocTriListHeadE", 0x8EB998, 8,
         "rev__ZN9CPlantMgr21m_CloseLocTriListHeadE", false, 0, 0},
        {"_ZN18CVisibilityPlugins18ms_weaponPedsForPCE", 0xD28990, 104,
         "rev__ZN18CVisibilityPlugins18ms_weaponPedsForPCE", false, 0, 0},
        {"_ZN6CPedIK7YaxisIKE", 0x88C238, 12, "rev__ZN6CPedIK7YaxisIKE", false, 0, 0}};
    static const SDesc sd[] = {
        {"_Z10SetReflMapf", (void*)&recVPFloat<kSetReflMap>, 0x38C650},
        {"_Z11ResetEnvMapv", (void*)&recV0<kResetEnvMap2>, 0x38BFC8},
        {"_Z13RwFrameGetLTMP7RwFrame", (void*)&recPP<kFrameLTM>, 0x26FE10},
        {"_Z13emu_glDisablej", (void*)&recVU<kGlDisable>, 0x24E5F8},
        {"_Z14emu_glColor4fvPKf", (void*)&recVP<kGlColor4fv>, 0x24997C},
        {"_Z16SetEnvMapTextureP9RwTexturefff5RwV2d", (void*)&recVP<kSetEnvMapTex>, 0x38BF50},
        {"_Z23_rwOpenGLSetRenderState13RwRenderStatePv", (void*)&recVPI<kSetRenderState>, 0x2406FC},
        {"_Z23emu_EnableAlphaModulatef", (void*)&recVPFloat<kEnableAlphaMod>, 0x24D834},
        {"_Z24emu_DisableAlphaModulatev", (void*)&recV0<kDisableAlphaMod>, 0x24D804},
        {"_Z31_rwOpenGLSetRenderStateNoExtras13RwRenderStatePv", (void*)&recVPI<kSetRenderStateNE>, 0x2405B8},
        {"_Z36_rwOpenGLLightsSetMaterialPropertiesPK10RpMaterialj",
         (void*)&recVPU<kLightsMaterial>, 0x2CCED0},
        {"_ZN18CVisibilityPlugins11GetAtomicIdEP8RpAtomic", (void*)&recIP<kGetAtomicId>, 0x6F9D68},
        {"_ZN24RxOpenGLMeshInstanceData10DrawStoredEv", (void*)&recVP<kDrawStored>, 0x2CD634},
        {"strstr", (void*)&rec_Strstr, 0},
        {"_Z14RxPipelineLockP10RxPipeline", (void*)&recPP<kRxPipelineLock>, 0x278F50},
        {"_Z16RxPipelineCreatev", (void*)&recP0<kRxPipelineCreate>, 0x277E30},
        {"_Z18RxLockedPipeUnlockP10RxPipeline", (void*)&recPP<kRxPipelineUnlock>, 0x27871C},
        {"_Z18_rxPipelineDestroyP10RxPipeline", (void*)&recVP<kRxPipelineDestroy>, 0x277EAC},
        {"_Z23RxLockedPipeAddFragmentP10RxPipelinePjP16RxNodeDefinitionz",
         (void*)&rec_RxAddFragment, 0x279510},
        {"_Z24RxPipelineFindNodeByNameP10RxPipelinePKcP14RxPipelineNodePi",
         (void*)&recPP<kRxFindNode>, 0x279410},
        {"_Z33RxOpenGLAllInOneSetRenderCallBackP14RxPipelineNodePFvP10RwResEntryPvhjE",
         (void*)&recVPP<kRxSetRenderCb>, 0x2CDB14},
        {"_Z35RxOpenGLAllInOneSetInstanceCallBackP14RxPipelineNodePFiPvP24RxOpenGLMeshInstanceDataiiE",
         (void*)&recVPP<kRxSetInstanceCb>, 0x2CDACC},
        {"_Z39RxNodeDefinitionGetOpenGLAtomicAllInOnev", (void*)&recP0<kRxNodeDefGet>, 0x2CB5D4},
        {"_Z12RwStreamReadP8RwStreamPvj", (void*)&rec_StreamRead, 0x28091C},
        {"_Z13RwTextureReadPKcS0_", (void*)&recPP<kTextureRead>, 0x2742C8},
        {"_ZN22TextureDatabaseRuntime11GetDatabaseEPKc", (void*)&recPP<kGetDatabase>, 0x287AF4},
        {"_ZN22TextureDatabaseRuntime8RegisterEPS_", (void*)&recVP<kRegisterDb>, 0x2865D8},
        {"rand", (void*)&rec_Rand, 0},
        {"srand", (void*)&rec_Srand, 0},
        {"_Z14RwMatrixUpdateP11RwMatrixTag", (void*)&recVP<kMatrixUpdate>, 0x27E218},
        {"_Z16RwFrameTranslateP7RwFramePK5RwV3d15RwOpCombineType",
         (void*)&recVPP<kFrameTranslate>, 0x270060},
        {"_Z25RpGeometryForAllMaterialsP10RpGeometryPFP10RpMaterialS2_PvES3_",
         (void*)&recVPP<kGeomForAllMat>, 0x2BCE78},
        {"_ZN4Fx_c12GetFxQualityEv", (void*)&recIP<kFxQuality>, 0x436160},
        {"_Z15TransformPointsP5RwV3diRK7CMatrixPKS_", (void*)&rec_TransformPoints, 0x4EBBC0},
        {"_ZN10CCollision13TestSphereBoxERK7CSphereRK4CBox", (void*)&recIP<kTestSphereBox>, 0x39C8B8},
        {"_ZN10CPlaceable14AllocateMatrixEv", (void*)&recVP<kAllocateMatrix>, 0x4EBFD8},
        {"_ZN4CBox3SetERK7CVectorS2_", (void*)&recVPP<kBoxSet>, 0x39C1A4},
        {"_ZN4CBox6RecalcEv", (void*)&recVP<kBoxRecalc>, 0x39C1C8},
        {"_ZN7CEntity11GetColModelEv", (void*)&recPP<kGetColModel>, 0x4CDCDC},
        {"_ZN7CSphere3SetEfRK7CVector", (void*)&recVPFloat<kSphereSet>, 0x3A4CF4},
        {"_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix", (void*)&recVPP<kUpdateMatrix>, 0x4EBCA8},
        {"_ZN15ProcObjectMan_c20ProcessTriangleAddedEP12CPlantLocTri",
         (void*)&recIP<kProcTriAdded>, 0x540780},
        {"_ZN14SurfaceInfos_c13CreatesPlantsEj", (void*)&recIP<kCreatesPlants>, 0x501D44},
        {"_ZN14SurfaceInfos_c14CreatesObjectsEj", (void*)&recIP<kCreatesObjects>, 0x501D58},
        {"_ZNK14CCollisionData16GetTrianglePointER7CVectori", (void*)&rec_GetTriPoint, 0x3A44B8},
        {"_Z13RpClumpRenderP7RpClump", (void*)&recVP<kClumpRender>, 0x2BA6A4},
        {"_Z14RwMatrixRotateP11RwMatrixTagPK5RwV3df15RwOpCombineType",
         (void*)&recVPP<kMatrixRotate>, 0x27E710},
        {"_Z16RwRenderStateSet13RwRenderStatePv", (void*)&recVPI<kRenderStateSet>, 0x27D668},
        {"_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi", (void*)&recIP<kHAnimIndex>, 0x255BE8},
        {"_Z17RwMatrixTranslateP11RwMatrixTagPK5RwV3d15RwOpCombineType",
         (void*)&recVPP<kMatrixTranslate>, 0x27EC8C},
        {"_Z20RwFrameUpdateObjectsP7RwFrame", (void*)&recVP<kFrameUpdateObj>, 0x26F7B4},
        {"_Z29GetAnimHierarchyFromSkinClumpP7RpClump", (void*)&recPP<kGetAnimHier>, 0x6F54CC},
        {"_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy",
         (void*)&recPP<kGetMatrixArray>, 0x255B68},
        {"_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea", (void*)&recPU<kWeaponInfo>, 0x709BA8},
        {"_ZN4CPed14GetWeaponSkillEv", (void*)&recIP<kWeaponSkill>, 0x597464},
        {"_ZN4CPed16SetGunFlashAlphaEb", (void*)&recVPU<kGunFlashAlpha>, 0x59BD58},
        {"_ZN4CPed18ResetGunFlashAlphaEv", (void*)&recVP<kResetGunFlash>, 0x59BE2C}};
    static const RDesc rd[] = {
        {"_ZN14CGrassRenderer13DrawTriPlantsEP10PPTriPlantiPP8RpAtomicP11RwMatrixTag", 0x38EF20, false},
        {"_ZN9CPlantMgr34_ProcessEntryCollisionDataSectionsEP17CPlantColEntEntryRK7CVectori", 0x3900E4, false},
        {"_ZN9CPlantMgr48_ProcessEntryCollisionDataSections_RemoveLocTrisEP17CPlantColEntEntryRK7CVectoriii", 0x39029C, false},
        {"_ZN9CPlantMgr45_ProcessEntryCollisionDataSections_AddLocTrisEP17CPlantColEntEntryRK7CVectoriii", 0x3904C0, false},
        {"_ZN12CPlantLocTri7ReleaseEv", 0x390888, false},
        {"_ZN12CPlantLocTri3AddERK5RwV3dS2_S2_hhhh", 0x390994, false}};
    Sides s; SavedGlobals saved;
    if (!setup(c, s, saved, claims, NARR(claims), gd, NARR(gd), sd,
               NARR(sd), rd, NARR(rd), "b3rw custom setup")) return;
    auto seed = [](int side) {
        zeroFab(side, 20, 0x40); putGlobFab(side, 0, 0, 20);
        fab(side, 20)[2] = 1;
        zeroGlob(side, 1); zeroGlob(side, 2);
        putGlobVal<int>(side, 3, 0, 0);
        putGlobVal<float>(side, 4, 0, 0.5f);
        putGlobVal<int>(side, 5, 0, 0x40);
        putGlobVal<int>(side, 6, 0, 0x48);
        zeroFab(side, 21, 0x40); putGlobFab(side, 7, 0, 21);
        putFab(side, 21, 0x00, 22);
        putFab(side, 21, 0x08, 23);
        putVal<int>(side, 21, 0x10, 4);
        putVal<int>(side, 21, 0x14, 0);
        zeroFab(side, 22, 0x100); zeroFab(side, 23, 0x40);
        putGlobVal<int>(side, 8, 0, 1);
        putGlobVal<int>(side, 9, 0, 1);
        putGlobVal<int>(side, 11, 0, 0x80);
        // resEntry F1 material F2 atomic F3 geometry F4
        zeroFab(side, 1, 0x100);
        putVal<uint16_t>(side, 1, 0x32, 1);
        zeroFab(side, 2, 0x80);
        putVal<uint32_t>(side, 2, 0x08, 0xFF804020u);
        std::strcpy((char*)fab(side, 2) + 0x20, "carbody");
        zeroFab(side, 24, 0x20); putFab(side, 2, 0x40, 24);
        fab(side, 24)[4] = 100;
        putFab(side, 24, 0x08, 25);
        zeroFab(side, 25, 0x80); putFab(side, 25, 0, 26);
        seedRaster(side, 26, 0, 0x05, 4, 2, 32, 16);
        putFab(side, 1, 0x34 + 0x48, 2);
        putVal<uint32_t>(side, 1, 0x34 + 0x50, 1);
        zeroFab(side, 3, 0xC0); putFab(side, 3, 0x08, 4);
        zeroFab(side, 4, 0xC0); putFab(side, 3, 0x30, 4);
        // grass globals + plant F5 atomic tab F6
        putGlobVal<float>(side, 12, 0, 0.0f);
        putGlobVal<float>(side, 12, 4, 0.0f);
        putGlobVal<float>(side, 12, 8, 0.0f);
        putGlobVal<float>(side, 13, 0, 0.5f);
        putGlobVal<float>(side, 14, 0, 1.0f);
        putGlobVal<float>(side, 15, 0, 20.0f);
        zeroFab(side, 5, 0x80);
        for (int v = 0; v < 4; ++v)
            for (int i = 0; i < 3; ++i)
                putVal<float>(side, 5, v * 0xC + i * 4, 1.0f + v + i);
        putVal<uint16_t>(side, 5, 0x30, 0);
        putVal<uint16_t>(side, 5, 0x32, 2);
        putVal<float>(side, 5, 0x34, 1.0f);
        putVal<float>(side, 5, 0x38, 1.0f);
        putFab(side, 5, 0x40, 25);
        putVal<uint32_t>(side, 5, 0x48, 0xFF804020u);
        putVal<float>(side, 5, 0x4C, 1.0f);
        putVal<float>(side, 5, 0x50, 123.0f);
        zeroFab(side, 6, 0x40); putFab(side, 6, 0, 3);
        putPtr(side, 3, 0x70, (void*)&rec_Cb);
        // plant entry F8 entity F9 colModel F10 colData F11
        zeroFab(side, 8, 0x40); putFab(side, 8, 0, 9);
        putFab(side, 8, 0x08, 12);
        putVal<uint16_t>(side, 8, 0x10, 1);
        zeroFab(side, 12, 0x40);
        zeroFab(side, 9, 0x80); putFab(side, 9, 0x18, 13);
        zeroFab(side, 13, 0x80);
        zeroFab(side, 10, 0x60); putFab(side, 10, 0x30, 11);
        zeroFab(side, 11, 0x80);
        putVal<uint16_t>(side, 11, 0x04, 1);
        putFab(side, 11, 0x28, 14);
        zeroFab(side, 14, 0x40);
        putGlobFab(side, 19, 0, 15);
        zeroFab(side, 15, 0x80);
        putGlobFab(side, 20, 0, 8);
        // weapon ped list: head di global, link F16 ped F17
        zeroGlob(side, 21);
        putGlobPtr(side, 21, 0x00, glob(side, 21));
        putGlobPtr(side, 21, 0x08, glob(side, 21));
        zeroFab(side, 16, 0x20); putFab(side, 16, 0, 17);
        putGlobPtr(side, 21, 0x10, fab(side, 16));
        putPtr(side, 16, 0x08, glob(side, 21));
        putPtr(side, 16, 0x10, glob(side, 21));
        putGlobPtr(side, 21, 0x18, glob(side, 21) + 0x18);
        putGlobPtr(side, 21, 0x20, fab(side, 16));
        zeroFab(side, 17, 0x900);
        putFab(side, 17, 0x20, 18);
        putFab(side, 17, 0x650, 18);
        putVal<int>(side, 17, 0x730, 1);
        fab(side, 17)[0x8DC] = 0;
        zeroFab(side, 18, 0x80);
        zeroFab(side, 19, 0x40);
    };
    script(c, {"call CustomRender", "call CreatePipe", "call SpecRead",
               "call FlushGrass", "call DrawTri", "call UpdateLoc",
               "call ProcessEntry", "call RemoveLoc", "call AddLoc",
               "call RenderWeapon"},
           {"asing"}, "b3rw custom dasar", [&](int side) {
        int r;
        seed(side); g_pre.retInt[kGetAtomicId][0] = 1;
        g_pre.retInt[kGetAtomicId][1] = 0;
        g_pre.retTag[kFrameLTM][0] = 19;
        invokeClaim(0, [&](void* fn){
            reinterpret_cast<void (*)(void*, void*, uint8_t, uint32_t)>(fn)(
                fab(side,1), fab(side,3), 200, 0x84);
        });
        out("call CustomRender " + snap());
        seed(side);
        g_pre.retTag[kRxPipelineCreate][0] = 8;
        g_pre.retTag[kRxPipelineLock][0] = 8;
        g_pre.retTag[kRxNodeDefGet][0] = 9;
        g_pre.retTag[kRxAddFragment][0] = 8;
        g_pre.retTag[kRxPipelineUnlock][0] = 8;
        g_pre.retTag[kRxFindNode][0] = 10;
        void* pipe = nullptr;
        invokeClaim(1, [&](void* fn){
            pipe = reinterpret_cast<void* (*)()>(fn)();
        });
        out("call CreatePipe ret=" + ptrTag(pipe) + " " + snap());
        seed(side);
        {
            unsigned char buf[64] = {};
            float spec = 0.75f;
            std::memcpy(buf, &spec, 4);
            std::strcpy((char*)buf + 4, "spec.tex");
            setSeq(buf, 28);
        }
        g_pre.retTag[kTextureRead][0] = 25;
        g_pre.retTag[kGetDatabase][0] = 8;
        invokeClaim(2, [&](void* fn){
            r = reinterpret_cast<int (*)(void*, int, void*, int, int)>(fn)(
                fab(side,19), 28, fab(side,2), 0, 0);
        });
        out("call SpecRead ret=" + num(r) + " " + snap());
        seed(side);
        putGlobVal<int>(side, 17, 0, 1);
        std::memcpy(glob(side, 17) + 8, fab(side, 5), 0x68);
        putGlobVal<int>(side, 17, 0xD08, 0);
        putGlobFab(side, 17, 0xD10, 6);
        for (int i = 0; i < 16; ++i) g_pre.retInt[kRand][i] = 1000 + i * 137;
        g_pre.retInt[kFxQuality][0] = 2;
        g_pre.retInt[kCb][0] = 1;
        invokeClaim(3, [&](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
        out("call FlushGrass " + snap());
        seed(side);
        for (int i = 0; i < 16; ++i) g_pre.retInt[kRand][i] = 2000 + i * 251;
        g_pre.retInt[kFxQuality][0] = 2;
        invokeClaim(4, [&](void* fn){
            reinterpret_cast<void (*)(void*, int, void*, void*)>(fn)(
                fab(side,5), 1, fab(side,6), nullptr);
        });
        out("call DrawTri " + snap());
        seed(side); g_pre.retTag[kGetColModel][0] = 10;
        for (int i = 1; i < 16; ++i) g_pre.retTag[kGetColModel][i] = 10;
        g_pre.retInt[kCreatesPlants][0] = 1;
        g_pre.retInt[kCreatesObjects][0] = 0;
        float cam[3] = {1, 2, 3};
        invokeClaim(5, [&](void* fn){
            r = reinterpret_cast<int (*)(const float*, int)>(fn)(cam, 0xFAFAFAFA);
        });
        out("call UpdateLoc ret=" + num(r) + " " + snap());
        seed(side);
        for (int i = 0; i < 16; ++i) g_pre.retTag[kGetColModel][i] = 10;
        invokeClaim(6, [&](void* fn){
            r = reinterpret_cast<int (*)(void*, const float*, int)>(fn)(fab(side,8), cam, 0);
        });
        out("call ProcessEntry ret=" + num(r) + " " + snap());
        seed(side); putFab(side, 12, 0, 15);
        for (int i = 0; i < 16; ++i) g_pre.retTag[kGetColModel][i] = 10;
        invokeClaim(7, [&](void* fn){
            reinterpret_cast<void (*)(void*, const float*, int, int, int)>(fn)(
                fab(side,8), cam, 0, 0, 0);
        });
        out("call RemoveLoc " + snap());
        seed(side);
        for (int i = 0; i < 16; ++i) g_pre.retTag[kGetColModel][i] = 10;
        g_pre.retInt[kCreatesPlants][0] = 1;
        invokeClaim(8, [&](void* fn){
            reinterpret_cast<void (*)(void*, const float*, int, int, int)>(fn)(
                fab(side,8), cam, 0, 0, 0);
        });
        out("call AddLoc " + snap());
        seed(side);
        g_pre.retTag[kGetAnimHier][0] = 19;
        g_pre.retTag[kGetMatrixArray][0] = 19;
        g_pre.retInt[kHAnimIndex][0] = 0;
        g_pre.retTag[kWeaponInfo][0] = 19;
        invokeClaim(9, [&](void* fn){ reinterpret_cast<void (*)()>(fn)(); });
        out("call RenderWeapon " + snap());
        dumpState();
    });
    script(c, {"mutasi(mode=1)", "call DrawTri reentrant"},
           {"asing"}, "b3rw custom mutasi", [&](int side) {
        seed(side);
        for (int i = 0; i < 16; ++i) g_pre.retInt[kRand][i] = 3000 + i * 97;
        g_pre.retInt[kFxQuality][0] = 2;
        g_pre.retInt[kFxQuality][1] = 2;
        setMutate(kSrand, 1, 1, [&](int) {
            invokeClaim(4, [&](void* fn){
                reinterpret_cast<void (*)(void*, int, void*, void*)>(fn)(
                    fab(side,5), 1, fab(side,6), nullptr);
                out("call DrawTri reentrant " + snap());
            });
        });
        invokeClaim(4, [&](void* fn){
            reinterpret_cast<void (*)(void*, int, void*, void*)>(fn)(
                fab(side,5), 1, fab(side,6), nullptr);
            out("call DrawTri mutasi " + snap());
        });
        dumpState();
    });
}

} // namespace batch3rw

DT_TEST(renderware, brw3_ba,
        "_Z23_rwOpenGLRasterSetImagePvS_i",
        "_Z26_rwOpenGLCameraBeginUpdatePvS_i",
        "_Z20_rwOpenGLCameraClearPvS_i",
        "_Z19_rwOpenGLRasterLockPvS_i",
        "_Z21_rwOpenGLRasterUnlockPvS_i",
        "_Z21_rwOpenGLRasterCreatePvS_i") {
    batch3rw::runBa(c);
}
DT_TEST(renderware, brw3_native,
        "_Z27_rwOpenGLNativeTextureWritePvS_i",
        "_Z26_rwOpenGLNativeTextureReadPvS_i",
        "_Z30_rwOpenGLNativeTextureReadD3D8PvS_",
        "_Z21ReadTextureDataRasterjP8RwStreami",
        "_Z30_rwOpenGLNativeTextureReadD3D9PvS_",
        "_Z30_rwOpenGLNativeTextureReadXBOXPvS_") {
    batch3rw::runNative(c);
}
DT_TEST(renderware, brw3_matfx,
        "_Z30_rwOpenGLSetInitialRenderStatev",
        "_ZL25openglMatFXEnvMapRenderMPP24RxOpenGLMeshInstanceDataP9RwTexturejPKv",
        "_ZL26openglMatFXBumpMapRenderMPP24RxOpenGLMeshInstanceDataP9RwTexturejPKvS4_",
        "_ZL23openglMatFXDualRenderMPP24RxOpenGLMeshInstanceDataP9RwTexturejPKv",
        "_ZL18openglUVAnimRenderP24RxOpenGLMeshInstanceDataP9RwTexturejPKv",
        "_ZL34openglSkinAllInOneAtomicInstanceCBPvP24RxOpenGLMeshInstanceDataii",
        "_ZL36openglSkinAllInOneAtomicReinstanceCBPvP10RwResEntryPK12RpMeshHeaderiPFiS_P24RxOpenGLMeshInstanceDataiiE") {
    batch3rw::runMatFx(c);
}
DT_TEST(renderware, brw3_emu,
        "_ZN9EmuShader12AssignShaderEb",
        "_ZN9EmuShader6SelectEb",
        "_Z21emu_ShaderListCompilePjj",
        "_Z15InitShaderCachev") {
    batch3rw::runEmu(c);
}
DT_TEST(renderware, brw3_buildrq,
        "_Z16BuildPixelSourcej",
        "_Z17BuildVertexSourcej",
        "_Z23RQ_Command_rqTextureMipRPc",
        "_Z25RQ_Command_rqTargetCreateRPc") {
    batch3rw::runBuildRq(c);
}
DT_TEST(renderware, brw3_texdb,
        "_ZN15TextureDatabase11LoadEntriesEbb",
        "_ZN15TextureDatabase12LoadDataFileEPKcR8TDBArrayI23TextureListingContainerE",
        "_ZN15TextureDatabase10LoadThumbsE21TextureDatabaseFormatb",
        "_ZN15TextureDatabase15LoadDataOffsetsE21TextureDatabaseFormatR8TDBArrayIjERPvb",
        "_ZN22TextureDatabaseRuntime13ReloadEntriesEv",
        "_ZN22TextureDatabaseRuntime4LoadEPKcb21TextureDatabaseFormat") {
    batch3rw::runTexDb(c);
}
DT_TEST(renderware, brw3_image,
        "_Z15RtBMPImageWriteP7RwImagePKc",
        "_Z15RtPNGImageWriteP7RwImagePKc",
        "_Z14RtPNGImageReadPKc") {
    batch3rw::runImage(c);
}
DT_TEST(renderware, brw3_world,
        "_ZL24WorldSectorDeinstanceAllP8RpSector",
        "_ZL25WorldSectorDestroyRecurseP8RpSector",
        "_Z34_rxOpenGLDefaultAtomicAllInOneNodeP14RxPipelineNodePK19RxPipelineNodeParam",
        "_ZL29openglWorldSectorAllInOneNodeP14RxPipelineNodePK19RxPipelineNodeParam",
        "_ZL34openglDefaultWorldSectorInstanceCBPvP24RxOpenGLMeshInstanceDataii",
        "_Z17_rxOpenGLInstancePvS_PP10RwResEntryP12RpMeshHeaderiPFiS_P24RxOpenGLMeshInstanceDataiiE",
        "_Z32_rxOpenGLDefaultAllInOneRenderCBP10RwResEntryPvhj") {
    batch3rw::runWorld(c);
}
DT_TEST(renderware, brw3_custom,
        "_ZN24CCustomCarEnvMapPipeline18CustomPipeRenderCBEP10RwResEntryPvhj",
        "_ZN24CCustomCarEnvMapPipeline25CreateCustomOpenGLObjPipeEv",
        "_ZN24CCustomCarEnvMapPipeline25pluginSpecMatStreamReadCBEP8RwStreamiPvii",
        "_ZN14CGrassRenderer19FlushTriPlantBufferEv",
        "_ZN14CGrassRenderer13DrawTriPlantsEP10PPTriPlantiPP8RpAtomicP11RwMatrixTag",
        "_ZN9CPlantMgr14_UpdateLocTrisERK7CVectori",
        "_ZN9CPlantMgr34_ProcessEntryCollisionDataSectionsEP17CPlantColEntEntryRK7CVectori",
        "_ZN9CPlantMgr48_ProcessEntryCollisionDataSections_RemoveLocTrisEP17CPlantColEntEntryRK7CVectoriii",
        "_ZN9CPlantMgr45_ProcessEntryCollisionDataSections_AddLocTrisEP17CPlantColEntEntryRK7CVectoriii",
        "_ZN18CVisibilityPlugins21RenderWeaponPedsForPCEv") {
    batch3rw::runCustom(c);
}
