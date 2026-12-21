// Differential A/B batch2 World/Streaming:
// sudut baru direct-bl -- badan dengan direct-bl/
// tail-direct ke callee verified/terklaim yang
// jalan asli kedua sisi (orig callee di DSO orig,
// rev callee di DSO rev, tidak diganti perekam),
// sink PLT/GOT seberang callee (dan sink PLT badan
// klaim sendiri) direkam GOT kedua DSO, oracle
// log+state persis, callee diungkapkan per case.
// Ditambah daun/D1/D2 terlewat pola batch1
// (PLT-only, sink direkam). Rincian klaim, audit,
// dan daftar ditolak ada di akhir file sesudah
// semua case (header ringkas di sini agar angka
// final satu sumber).
//
// Pola oracle bersama: satu perekam generik per
// sink (trampolin template per indeks sink;
// argumen integer x0-x7 + stack, float s0-s7
// dicatat ternormalisasi: tag fabrikasi/global/
// callback/vtable/string DSO/stack, float persis
// bit). Return sink preset per panggilan
// (tag fabrikasi/int/float/bool/vec) kecuali
// handler semantik yang dinyatakan eksplisit di
// bawah (libc nyata, CRGBA/CMatrix/CVector,
// CalcScreenCoors, FindGroundZ, GetBonePosition,
// RenderStateGet, TransformPoints identitas,
// GetModelInfo, AllocateMatrix, UpdateMatrix,
// callback literal opsional). Isi seberang sink
// tidak diklaim; gate/skeleton tidak diklaim.
// Global badan+closure A di-seed nol + fixup per
// skrip kedua sisi, disimpan/dipulihkan utuh;
// fabrikasi di-seed nol + vtable perekam di +0.
// Setup gagal eksplisit bila fn klaim orig bukan
// base+alamat ledger persis, callee orig bukan
// base+alamatnya / rev callee hilang, slot GOT
// sink hilang di salah satu DSO atau target orig
// bukan alamat ledger (sink eksternal: slot
// wajib non-null), slot GOT data global tidak
// menunjuk storage yang di-seed, global rev
// hilang, atau storage global tumpang-tindih.
// Mutasi perekam sekali per skrip di sink yang
// dinyatakan + reentransi klaim yang sama di
// sink yang dinyatakan; flag inClaim/inRecorder
// disimpan/dipulihkan di invokeClaim dan di
// sekitar log/mutasi agar sink luar sesudahnya
// tetap terekam. Hasil sink ditangkap sebelum
// mutasi (preset dibaca handler sebelum log).
//
// BELUM TERBUKTI: file ini belum dijalankan di
// perangkat (ADB offline saat ditulis); verified
// tidak naik karena file ini ditulis. Integrator:
// regen cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py; case yang
// lulus menaikkan tepat simbol daftarnya.

#define _GNU_SOURCE 1
#include "../framework.h"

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

namespace batch2world {

std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string hex32(uint32_t v) {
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
struct Vec {
    float x, y, z;
};

constexpr int kNumFab = 20;
constexpr size_t kFabSize = 0x800;
alignas(16) static unsigned char g_fab[2][kNumFab][kFabSize];
int g_side = 0;
void* g_claimFn[2] = {};
void* g_claim2Fn[2] = {};
bool g_inClaim = false;
bool g_inRecorder = false;
std::function<void()> g_invokeFn;
std::function<void(int)> g_mutFn;
int g_mutSink = -1;
int g_mutAt = 1;
int g_mutMode = 0;
bool g_mutated = false;
bool g_invokeCallback = false;
uintptr_t g_base[2] = {};
void* g_cbFn[2][4] = {};
int g_nCb = 0;

unsigned char* fab(int side, int i) { return g_fab[side][i]; }
std::string globTag(const void* p);
void* g_vt[32] = {};

std::string ptrTag(const void* p) {
    if (!p) return "NULL";
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    if (v < 0x10000) return num((long long)v);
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
    for (int i = 0; i < g_nCb; ++i)
        if (p == g_cbFn[g_side][i]) return "CB" + num(i);
    if (p == (const void*)g_vt) return "VT";
    // Stack lokal badan klaim/closure: alamat
    // berbeda antar sisi, label saja.
    char marker = 0;
    uintptr_t sp = reinterpret_cast<uintptr_t>(&marker);
    if (v + 0x100000 > sp && v < sp + 0x100000)
        return "stack";
    for (int s = 0; s < 2; ++s) {
        if (g_base[s] && v >= g_base[s] &&
            v < g_base[s] + 0xE00000) {
            // String literal .rodata DSO: isi
            // adalah oracle, alamat bukan.
            const char* str = reinterpret_cast<const char*>(p);
            bool printable = str[0] != 0;
            for (int i = 0; i < 48 && printable; ++i) {
                if (str[i] == 0) {
                    std::string r = "\"";
                    r.append(str, (size_t)i);
                    return r + "\"";
                }
                if (str[i] < 32 || str[i] >= 127)
                    printable = false;
            }
            return "dso";
        }
    }
    char buf[24];
    std::snprintf(buf, sizeof buf, "asing%llx",
                  (unsigned long long)v);
    return buf;
}
std::string vecTag(const Vec& v) {
    return "(" + fhex(v.x) + "," + fhex(v.y) + "," +
           fhex(v.z) + ")";
}

// ---------------------------------------------------------- globals
struct GDesc {
    const char* name;
    uintptr_t addr;
    size_t size;
    const char* revName; // nullptr = shared orig
    bool staticLocal;    // adrp langsung, tanpa GOT wajib
    size_t snapSize;     // 0 = size
};
constexpr int kMaxGlob = 28;
const GDesc* g_gdesc = nullptr;
int g_nGlob = 0;
void* g_glob[2][kMaxGlob] = {};
unsigned char* glob(int side, int i) {
    return reinterpret_cast<unsigned char*>(g_glob[side][i]);
}
std::string globTag(const void* p) {
    const unsigned char* q =
        reinterpret_cast<const unsigned char*>(p);
    for (int i = 0; i < g_nGlob; ++i) {
        const unsigned char* base = glob(g_side, i);
        if (base && q >= base && q < base + g_gdesc[i].size)
            return "G" + num(i) + "+0x" +
                   num((long long)(q - base));
    }
    return "";
}
template <typename T>
T& gAt(int side, int i, size_t off) {
    return *reinterpret_cast<T*>(glob(side, i) + off);
}
template <typename T>
T& fAt(int side, int i, size_t off) {
    return *reinterpret_cast<T*>(fab(side, i) + off);
}
uint64_t hashNorm(const unsigned char* p, size_t n) {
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
            if (base && q >= base &&
                q < base + g_gdesc[i].size)
                code = 0x610B000000000000ull |
                       (uint64_t)i << 24 | (uint64_t)(q - base);
        }
        if (!code && w == reinterpret_cast<uintptr_t>(g_vt))
            code = 0x7700000000000000ull;
        for (int i = 0; i < g_nCb && !code; ++i)
            if ((void*)w == g_cbFn[g_side][i])
                code = 0xCB00000000000000ull | (uint64_t)i;
        if (!code) {
            for (int s = 0; s < 2; ++s)
                if (g_base[s] && w >= g_base[s] &&
                    w < g_base[s] + 0xE00000)
                    code = 0xD500000000000000ull;
        }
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
    char buf[24];
    std::snprintf(buf, sizeof buf, "%016llx",
                  (unsigned long long)hashNorm(p, n));
    return buf;
}
std::string snap() {
    std::string s = "g[";
    for (int i = 0; i < g_nGlob; ++i) {
        size_t sn = g_gdesc[i].snapSize ? g_gdesc[i].snapSize
                                        : g_gdesc[i].size;
        if (i) s += ",";
        s += hashTag(glob(g_side, i), sn);
    }
    s += "]f[";
    for (int i = 0; i < kNumFab; ++i) {
        if (i) s += ",";
        s += hashTag(g_fab[g_side][i], kFabSize);
    }
    return s + "]";
}

// ---------------------------------------------------------- sinks
enum class Ret { V, I, F, E, M };
enum class Handler {
    none, ptr, int_, bool_, float_, vec, ptrvec, cross,
    normalise, rgba, rsget, groundz, bonepos, calcscreen,
    xformpts, getmodelinfo, allocmat, updatematrix,
    matattach, matunity, matassign, matupdaterw, matvec,
    matmat, clumpcb, geomcb, vertline, memset_, strncpy_,
    strcmp_, sprintf_, sscanf_, sin_, cos_, atan2_, log_,
    ldexp_, stackfail
};
struct SinkDesc {
    const char* name;
    const char* shortName;
    uintptr_t origTarget; // 0 = eksternal
    int nInt;
    int nFloat;
    int nStack;
    Ret ret;
    Handler handler;
};
const SinkDesc kSinks[] = {
    {"_Z10LittleTestv", "LittleTest", 0x4e0224, 0, 0, 0, Ret::V, Handler::none}, // 0
    {"_Z12CrossProductRK7CVectorS1_", "CrossProduct", 0x538ec4, 2, 0, 0, Ret::E, Handler::cross}, // 1
    {"_Z12DefinedStatev", "DefinedState", 0x6f4ec4, 0, 0, 0, Ret::V, Handler::none}, // 2
    {"_Z12RwRasterLockP8RwRasterhi", "RwRasterLock", 0x272f18, 3, 0, 0, Ret::I, Handler::ptr}, // 3
    {"_Z13FindPlayerPedi", "FindPlayerPed", 0x4efae0, 1, 0, 0, Ret::I, Handler::ptr}, // 4
    {"_Z13RpAtomicCloneP8RpAtomic", "RpAtomicClone", 0x2ba76c, 1, 0, 0, Ret::I, Handler::ptr}, // 5
    {"_Z13RpClumpCreatev", "RpClumpCreate", 0x2ba4ac, 0, 0, 0, Ret::I, Handler::ptr}, // 6
    {"_Z13RwFrameCreatev", "RwFrameCreate", 0x26f9e0, 0, 0, 0, Ret::I, Handler::ptr}, // 7
    {"_Z13RwTextureReadPKcS0_", "RwTextureRead", 0x2742c8, 2, 0, 0, Ret::I, Handler::ptr}, // 8
    {"_Z14Im2DRenderQuadfffffff", "Im2DRenderQuad", 0x6dbe74, 0, 7, 0, Ret::V, Handler::none}, // 9
    {"_Z14RwFrameDestroyP7RwFrame", "RwFrameDestroy", 0x26fd08, 1, 0, 0, Ret::I, Handler::ptr}, // 10
    {"_Z14RwRasterCreateiiii", "RwRasterCreate", 0x272e34, 4, 0, 0, Ret::I, Handler::ptr}, // 11
    {"_Z14RwRasterUnlockP8RwRaster", "RwRasterUnlock", 0x272954, 1, 0, 0, Ret::I, Handler::ptr}, // 12
    {"_Z15FindPlayerCoorsi", "FindPlayerCoors", 0x4efea8, 1, 0, 0, Ret::E, Handler::vec}, // 13
    {"_Z15FindPlayerSpeedi", "FindPlayerSpeed", 0x4f0378, 1, 0, 0, Ret::I, Handler::ptrvec}, // 14
    {"_Z15RwCameraDestroyP8RwCamera", "RwCameraDestroy", 0x26d3f8, 1, 0, 0, Ret::I, Handler::ptr}, // 15
    {"_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj", "RwIm3DTransform", 0x275d54, 4, 0, 0, Ret::I, Handler::bool_}, // 16
    {"_Z15RwRasterDestroyP8RwRaster", "RwRasterDestroy", 0x272b24, 1, 0, 0, Ret::I, Handler::ptr}, // 17
    {"_Z15RwTextureCreateP8RwRaster", "RwTextureCreate", 0x273f74, 1, 0, 0, Ret::I, Handler::ptr}, // 18
    {"_Z16RpAtomicSetFrameP8RpAtomicP7RwFrame", "RpAtomicSetFrame", 0x2ba5c8, 2, 0, 0, Ret::I, Handler::ptr}, // 19
    {"_Z16RpClumpAddAtomicP7RpClumpP8RpAtomic", "RpClumpAddAtomic", 0x2ba680, 2, 0, 0, Ret::I, Handler::ptr}, // 20
    {"_Z16RwRenderStateGet13RwRenderStatePv", "RwRenderStateGet", 0x27d6b8, 2, 0, 0, Ret::I, Handler::rsget}, // 21
    {"_Z16RwRenderStateSet13RwRenderStatePv", "RwRenderStateSet", 0x27d668, 2, 0, 0, Ret::I, Handler::ptr}, // 22
    {"_Z16RwTextureDestroyP9RwTexture", "RwTextureDestroy", 0x273e2c, 1, 0, 0, Ret::I, Handler::ptr}, // 23
    {"_Z16RwTextureSetNameP9RwTexturePKc", "RwTextureSetName", 0x274000, 2, 0, 0, Ret::I, Handler::ptr}, // 24
    {"_Z17FindPlayerVehicleib", "FindPlayerVehicle", 0x4efdec, 2, 0, 0, Ret::I, Handler::ptr}, // 25
    {"_Z18RwFrameSetIdentityP7RwFrame", "RwFrameSetIdentity", 0x270290, 1, 0, 0, Ret::I, Handler::ptr}, // 26
    {"_Z18RwTextureSetRasterP9RwTextureP8RwRaster", "RwTextureSetRaster", 0x273c28, 2, 0, 0, Ret::I, Handler::ptr}, // 27
    {"_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_", "RpClumpForAllAtomics", 0x2ba020, 3, 0, 0, Ret::I, Handler::clumpcb}, // 28
    {"_Z20RwFrameUpdateObjectsP7RwFrame", "RwFrameUpdateObjects", 0x26f7b4, 1, 0, 0, Ret::I, Handler::ptr}, // 29
    {"_Z20RwIm2DGetNearScreenZv", "RwIm2DGetNearScreenZ", 0x27d640, 0, 0, 0, Ret::F, Handler::float_}, // 30
    {"_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag", "RwV3dTransformPoints", 0x28235c, 4, 0, 0, Ret::I, Handler::xformpts}, // 31
    {"_Z22SetBrightMarkerColoursf", "SetBrightMarkerColours", 0x6f65b0, 0, 1, 0, Ret::V, Handler::none}, // 32
    {"_Z23emu_EnableAlphaModulatef", "emu_EnableAlphaModulate", 0x24d834, 0, 1, 0, Ret::V, Handler::none}, // 33
    {"_Z24emu_DisableAlphaModulatev", "emu_DisableAlphaModulate", 0x24d804, 0, 0, 0, Ret::V, Handler::none}, // 34
    {"_Z25RpGeometryForAllMaterialsP10RpGeometryPFP10RpMaterialS2_PvES3_", "RpGeometryForAllMaterials", 0x2bce78, 3, 0, 0, Ret::I, Handler::geomcb}, // 35
    {"_Z25_rwObjectHasFrameSetFramePvP7RwFrame", "rwObjectHasFrameSetFrame", 0x275cf0, 2, 0, 0, Ret::I, Handler::ptr}, // 36
    {"_Z28RwIm2DRenderPrimitive_BUGFIX15RwPrimitiveTypeP14RwOpenGLVertexi", "RwIm2DRenderPrimitive", 0x6f5dcc, 3, 0, 0, Ret::V, Handler::none}, // 37
    {"_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti", "RwIm3DRenderIndexedPrimitive", 0x275e70, 3, 0, 0, Ret::I, Handler::bool_}, // 38
    {"_Z33ReSetAmbientAndDirectionalColoursv", "ReSetAmbientColours", 0x6f6628, 0, 0, 0, Ret::V, Handler::none}, // 39
    {"_Z35RwIm2DRenderIndexedPrimitive_BUGFIX15RwPrimitiveTypeP14RwOpenGLVertexiPti", "RwIm2DRenderIndexedPrimitive", 0x6f5dd0, 5, 0, 0, Ret::V, Handler::none}, // 40
    {"_Z9RwIm3DEndv", "RwIm3DEnd", 0x275e20, 0, 0, 0, Ret::I, Handler::bool_}, // 41
    {"_ZN10CModelInfo12GetModelInfoEPKcPi", "GetModelInfo", 0x45c6cc, 2, 0, 0, Ret::I, Handler::getmodelinfo}, // 42
    {"_ZN10CPlaceable14AllocateMatrixEv", "AllocateMatrix", 0x4ebfd8, 1, 0, 0, Ret::V, Handler::allocmat}, // 43
    {"_ZN10CStreaming12RequestModelEii", "RequestModel", 0x3949e0, 2, 0, 0, Ret::V, Handler::none}, // 44
    {"_ZN10CStreaming22LoadAllRequestedModelsEb", "LoadAllRequestedModels", 0x396b28, 1, 0, 0, Ret::V, Handler::none}, // 45
    {"_ZN10CStreaming24FindMIPedSlotForInteriorEi", "FindMIPedSlotForInterior", 0x39bbd8, 1, 0, 0, Ret::I, Handler::int_}, // 46
    {"_ZN10Interior_c10IsPtInsideEP5RwV3dfff", "IsPtInside", 0x52cdec, 2, 3, 0, Ret::I, Handler::bool_}, // 47
    {"_ZN10Interior_c15AddInteriorInfoEiffiP7CEntity", "AddInteriorInfo", 0x52eb3c, 4, 2, 0, Ret::V, Handler::none}, // 48
    {"_ZN11CFileLoader8LoadLineEy", "LoadLine", 0x4d007c, 1, 0, 0, Ret::I, Handler::ptr}, // 49
    {"_ZN11CPopulation30LoadSpecificDriverModelsForCarEi", "LoadSpecificDriverModelsForCar", 0x5d0930, 1, 0, 0, Ret::V, Handler::none}, // 50
    {"_ZN11CPopulation6AddPedE8ePedTypejRK7CVectorb", "AddPed", 0x5ceb40, 4, 0, 0, Ret::I, Handler::ptr}, // 51
    {"_ZN11CPopulation9RemovePedEP4CPed", "PopulationRemovePed", 0x5cdc64, 1, 0, 0, Ret::V, Handler::none}, // 52
    {"_ZN12CAnimManager15AddAnimBlockRefEi", "AddAnimBlockRef", 0x4688b4, 1, 0, 0, Ret::V, Handler::none}, // 53
    {"_ZN12CAnimManager22GetAnimationBlockIndexEPKc", "GetAnimationBlockIndex", 0x46695c, 1, 0, 0, Ret::I, Handler::int_}, // 54
    {"_ZN12CAudioEngine25ReportGlassCollisionEventEiR7CVector", "ReportGlassCollision", 0x49b378, 3, 0, 0, Ret::V, Handler::none}, // 55
    {"_ZN12CTaskManager7SetTaskEP5CTaskib", "SetTask", 0x64e084, 4, 0, 0, Ret::V, Handler::none}, // 56
    {"_ZN14CBaseModelInfo6AddRefEv", "AddRef", 0x45b528, 1, 0, 0, Ret::V, Handler::none}, // 57
    {"_ZN15CLoadedCarGroup12CountMembersEv", "CountMembers", 0x5d16dc, 1, 0, 0, Ret::I, Handler::int_}, // 58
    {"_ZN15CRealTimeShadow18GetShadowRwTextureEv", "GetShadowRwTexture", 0x6dc900, 1, 0, 0, Ret::I, Handler::ptr}, // 59
    {"_ZN15CRealTimeShadow18SetLightPropertiesEffb", "SetLightProperties", 0x6dc604, 2, 2, 0, Ret::V, Handler::none}, // 60
    {"_ZN16CPedIntelligence23SetPedDecisionMakerTypeEi", "SetPedDecisionMakerType", 0x5ba338, 2, 0, 0, Ret::V, Handler::none}, // 61
    {"_ZN16FurnitureGroup_c11AddSubGroupEiiiiihhh", "AddSubGroup", 0x52aa2c, 8, 0, 1, Ret::V, Handler::none}, // 62
    {"_ZN16FurnitureGroup_c4InitEv", "FurnitureGroupInit", 0x52a9ec, 1, 0, 0, Ret::V, Handler::none}, // 63
    {"_ZN18CVisibilityPlugins23SetAtomicRenderCallbackEP8RpAtomicPFS1_S1_E", "SetAtomicRenderCallback", 0x6fb5a4, 2, 0, 0, Ret::V, Handler::none}, // 64
    {"_ZN23CTaskInteriorBeInOfficeC1EP15InteriorGroup_c", "CTaskInteriorBeInOfficeCtor", 0x640d98, 2, 0, 0, Ret::V, Handler::none}, // 65
    {"_ZN4CPed14IsPointerValidEv", "IsPointerValid", 0x59df64, 1, 0, 0, Ret::I, Handler::bool_}, // 66
    {"_ZN4CPed15GetBonePositionER5RwV3djb", "GetBonePosition", 0x59aee4, 4, 0, 0, Ret::V, Handler::bonepos}, // 67
    {"_ZN4CPed16SetCharCreatedByEh", "SetCharCreatedBy", 0x5958ac, 2, 0, 0, Ret::V, Handler::none}, // 68
    {"_ZN4CPed29GetEntityThatThisPedIsHoldingEv", "GetEntityThatThisPedIsHolding", 0x59ed54, 1, 0, 0, Ret::I, Handler::ptr}, // 69
    {"_ZN4Fx_c12GetFxQualityEv", "GetFxQuality", 0x436160, 1, 0, 0, Ret::I, Handler::int_}, // 70
    {"_ZN4Fx_c8AddGlassER7CVectorR6RwRGBAfi", "FxAddGlass", 0x435094, 4, 1, 0, Ret::V, Handler::none}, // 71
    {"_ZN5CGame25CanSeeOutSideFromCurrAreaEv", "CanSeeOutSideFromCurrArea", 0x4d6ca8, 0, 0, 0, Ret::I, Handler::bool_}, // 72
    {"_ZN5CRGBAC1Ehhhh", "CRGBACtor", 0x6c5998, 5, 0, 0, Ret::V, Handler::rgba}, // 73
    {"_ZN5CTasknwEm", "CTaskOpNew", 0x5d7414, 1, 0, 0, Ret::I, Handler::ptr}, // 74
    {"_ZN6CClock16GetIsTimeInRangeEhh", "GetIsTimeInRange", 0x4c2054, 2, 0, 0, Ret::I, Handler::bool_}, // 75
    {"_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly", "ProcessVerticalLine", 0x50a700, 8, 1, 2, Ret::I, Handler::vertline}, // 76
    {"_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity", "FindGroundZFor3DCoord", 0x50f408, 2, 3, 0, Ret::F, Handler::groundz}, // 77
    {"_ZN6CWorld6RemoveEP7CEntity", "CWorldRemove", 0x5073a0, 1, 0, 0, Ret::V, Handler::none}, // 78
    {"_ZN6List_c10RemoveItemEP10ListItem_c", "ListRemoveItem", 0x43d804, 2, 0, 0, Ret::V, Handler::none}, // 79
    {"_ZN6List_c7AddItemEP10ListItem_c", "ListAddItem", 0x43d7d4, 2, 0, 0, Ret::V, Handler::none}, // 80
    {"_ZN7CCamera15IsSphereVisibleERK7CVectorf", "IsSphereVisible", 0x3c0430, 2, 1, 0, Ret::I, Handler::bool_}, // 81
    {"_ZN7CEntity11GetColModelEv", "GetColModel", 0x4cdcdc, 1, 0, 0, Ret::I, Handler::ptr}, // 82
    {"_ZN7CEntity17RegisterReferenceEPPS_", "RegisterReference", 0x4f3b58, 2, 0, 0, Ret::V, Handler::none}, // 83
    {"_ZN7CMatrix6AttachEP11RwMatrixTagb", "CMatrixAttach", 0x53738c, 3, 0, 0, Ret::V, Handler::matattach}, // 84
    {"_ZN7CMatrix8SetUnityEv", "CMatrixSetUnity", 0x5377c8, 1, 0, 0, Ret::V, Handler::matunity}, // 85
    {"_ZN7CMatrixD1Ev", "CMatrixDtor", 0x537438, 1, 0, 0, Ret::V, Handler::none}, // 86
    {"_ZN7CMatrixaSERKS_", "CMatrixAssign", 0x5371b0, 2, 0, 0, Ret::I, Handler::matassign}, // 87
    {"_ZN7CSprite15CalcScreenCoorsERK5RwV3dPS0_PfS4_bb", "CalcScreenCoors", 0x6e9df8, 6, 0, 0, Ret::I, Handler::calcscreen}, // 88
    {"_ZN7CSprite16InitSpriteBufferEv", "InitSpriteBuffer", 0x6ea094, 0, 0, 0, Ret::V, Handler::none}, // 89
    {"_ZN7CSprite17FlushSpriteBufferEv", "FlushSpriteBuffer", 0x6e9fe8, 0, 0, 0, Ret::V, Handler::none}, // 90
    {"_ZN7CSprite26RenderBufferedOneXLUSpriteEfffffhhhsfh", "RenderBufferedOneXLUSprite", 0x6ea118, 5, 6, 0, Ret::V, Handler::none}, // 91
    {"_ZN7CVector9NormaliseEv", "CVectorNormalise", 0x5390c8, 1, 0, 0, Ret::F, Handler::normalise}, // 92
    {"_ZN8CCarCtrl20ChooseCarModelToLoadEi", "ChooseCarModelToLoad", 0x3b0240, 1, 0, 0, Ret::I, Handler::int_}, // 93
    {"_ZN8CFileMgr8OpenFileEPKcS1_", "OpenFile", 0x4d2b74, 2, 0, 0, Ret::I, Handler::int_}, // 94
    {"_ZN8CFileMgr9ChangeDirEPKc", "ChangeDir", 0x4d28b0, 1, 0, 0, Ret::V, Handler::none}, // 95
    {"_ZN8CFileMgr9CloseFileEy", "CloseFile", 0x4d2f4c, 1, 0, 0, Ret::V, Handler::none}, // 96
    {"_ZN8CPickups14GenerateNewOneE7CVectorjhjjbPc", "GenerateNewOne", 0x3e6488, 6, 3, 0, Ret::I, Handler::int_}, // 97
    {"_ZN8CPickups19RemovePickUpsInAreaEffffff", "RemovePickUpsInArea", 0x3e96d8, 0, 6, 0, Ret::V, Handler::none}, // 98
    {"_ZN8CPickups25GenerateNewOne_WeaponTypeE7CVector11eWeaponTypehjbPc", "GenerateNewOneWeaponType", 0x3e6890, 5, 3, 0, Ret::I, Handler::int_}, // 99
    {"_ZN9CColStore18HasCollisionLoadedERK7CVectori", "HasCollisionLoaded", 0x3a625c, 2, 0, 0, Ret::I, Handler::bool_}, // 100
    {"_ZN9CPopCycle27PickARandomGroupOfOtherPedsEv", "PickARandomGroupOfOtherPeds", 0x5cb30c, 0, 0, 0, Ret::I, Handler::int_}, // 101
    {"_ZN9CTxdStore11FindTxdSlotEPKc", "FindTxdSlot", 0x6f8ea0, 1, 0, 0, Ret::I, Handler::int_}, // 102
    {"_ZN9CTxdStore13PopCurrentTxdEv", "PopCurrentTxd", 0x6f92d4, 0, 0, 0, Ret::V, Handler::none}, // 103
    {"_ZN9CTxdStore13SetCurrentTxdEiPKc", "SetCurrentTxd", 0x6f91ec, 2, 0, 0, Ret::V, Handler::none}, // 104
    {"_ZN9CTxdStore14PushCurrentTxdEv", "PushCurrentTxd", 0x6f92a8, 0, 0, 0, Ret::V, Handler::none}, // 105
    {"_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix", "UpdateMatrix", 0x4ebca8, 2, 0, 0, Ret::V, Handler::updatematrix}, // 106
    {"_ZNK7CMatrix8UpdateRWEv", "CMatrixUpdateRW", 0x53757c, 1, 0, 0, Ret::V, Handler::matupdaterw}, // 107
    {"_ZNK8CVehicle20GetVehicleAppearanceEv", "GetVehicleAppearance", 0x6a65dc, 1, 0, 0, Ret::I, Handler::int_}, // 108
    {"_ZmlRK7CMatrixRK7CVector", "MatrixMulVector", 0x53906c, 2, 0, 0, Ret::E, Handler::matvec}, // 109
    {"_ZmlRK7CMatrixS1_", "MatrixMulMatrix", 0x5382b0, 2, 0, 0, Ret::M, Handler::matmat}, // 110
    {"__stack_chk_fail", "StackChkFail", 0x0, 0, 0, 0, Ret::V, Handler::stackfail}, // 111
    {"atan2f", "atan2f", 0x0, 0, 2, 0, Ret::F, Handler::atan2_}, // 112
    {"cosf", "cosf", 0x0, 0, 1, 0, Ret::F, Handler::cos_}, // 113
    {"ldexpf", "ldexpf", 0x0, 1, 1, 0, Ret::F, Handler::ldexp_}, // 114
    {"logf", "logf", 0x0, 0, 1, 0, Ret::F, Handler::log_}, // 115
    {"memset", "memset", 0x0, 3, 0, 0, Ret::I, Handler::memset_}, // 116
    {"rand", "rand", 0x0, 0, 0, 0, Ret::I, Handler::int_}, // 117
    {"sinf", "sinf", 0x0, 0, 1, 0, Ret::F, Handler::sin_}, // 118
    {"sprintf", "sprintf", 0x0, 8, 0, 0, Ret::I, Handler::sprintf_}, // 119
    {"sscanf", "sscanf", 0x0, 8, 0, 0, Ret::I, Handler::sscanf_}, // 120
    {"strcmp", "strcmp", 0x0, 2, 0, 0, Ret::I, Handler::strcmp_}, // 121
    {"strncpy", "strncpy", 0x0, 3, 0, 0, Ret::I, Handler::strncpy_}, // 122
    {"_ZN4CPed29GetEntityThatThisPedIsHoldingEv", "GetEntityHeld", 0x59ed54, 1, 0, 0, Ret::I, Handler::ptr}, // 123 batch36
};
constexpr int kNumSinks = (int)(sizeof(kSinks) / sizeof(kSinks[0]));
int sinkIdx(const char* shortName) {
    for (int i = 0; i < kNumSinks; ++i)
        if (std::strcmp(kSinks[i].shortName, shortName) == 0)
            return i;
    return -1;
}
int g_count[kNumSinks] = {};
struct Preset {
    int retTag[kNumSinks][8];
    int retInt[kNumSinks][8];
    float retFloat[kNumSinks][8];
    int retBool[kNumSinks][8];
    Vec retVec[kNumSinks][8];
    Preset() {
        for (int i = 0; i < kNumSinks; ++i)
            for (int j = 0; j < 8; ++j) {
                retTag[i][j] = 12;
                retInt[i][j] = 7;
                retFloat[i][j] = 0.5f;
                retBool[i][j] = 1;
                retVec[i][j] = {1.0f, 2.0f, 3.0f};
            }
    }
};
Preset g_pre;
int callIdx(int sink) {
    int i = g_count[sink] - 1;
    return i < 0 ? 0 : (i > 7 ? 7 : i);
}
void* retPtr(int sink) {
    int t = g_pre.retTag[sink][callIdx(sink)];
    return t < 0 ? nullptr : (void*)fab(g_side, t);
}
bool recActive() { return g_inClaim && !g_inRecorder; }
void invokeClaim() {
    bool savedClaim = g_inClaim;
    bool savedRec = g_inRecorder;
    g_inClaim = true;
    g_inRecorder = false;
    if (g_invokeFn) g_invokeFn();
    g_inClaim = savedClaim;
    g_inRecorder = savedRec;
}
void maybeMutate(int sink) {
    if (g_mutated || !g_mutMode || sink != g_mutSink ||
        g_count[sink] != g_mutAt || !g_mutFn)
        return;
    g_mutated = true;
    bool savedRec = g_inRecorder;
    g_inRecorder = true;
    out("mutasi(mode=" + num(g_mutMode) + ")");
    g_inRecorder = savedRec;
    g_mutFn(g_mutMode);
}
void setMutate(const char* shortName, int at, int mode,
               std::function<void(int)> fn) {
    g_mutSink = sinkIdx(shortName);
    g_mutAt = at;
    g_mutMode = mode;
    g_mutFn = std::move(fn);
}
void setPreTag(const char* n, int call, int tag) {
    g_pre.retTag[sinkIdx(n)][call] = tag;
}
void setPreInt(const char* n, int call, int v) {
    g_pre.retInt[sinkIdx(n)][call] = v;
}
void setPreFloat(const char* n, int call, float v) {
    g_pre.retFloat[sinkIdx(n)][call] = v;
}
void setPreBool(const char* n, int call, int v) {
    g_pre.retBool[sinkIdx(n)][call] = v;
}
void setPreVec(const char* n, int call, Vec v) {
    g_pre.retVec[sinkIdx(n)][call] = v;
}
// Alamat recorder sink sesudah patch GOT (untuk
// callback fabrikasi di field objek).
void* recorderFor(int sink);
void* sinkRecorderAddr(int, const char* shortName) {
    return recorderFor(sinkIdx(shortName));
}

void dumpState() {
    std::string s = "state";
    for (int i = 0; i < kNumSinks; ++i)
        if (g_count[i])
            s += " " + std::string(kSinks[i].shortName) +
                 "=" + num(g_count[i]);
    out(s + " " + snap());
}

// Handler semantik sink (fabrikasi dinyatakan,
// bukan klaim isi seberang sink). xs/ds adalah
// register argumen; st argumen stack; x8 sret.
struct RecArgs {
    uint64_t x[8];
    double d[8];
    uint64_t st[2];
    uint64_t x8;
    uint64_t retI = 0;
    float retF = 0.0f;
    Vec retE = {0, 0, 0};
};
float argF(const RecArgs& a, int i) {
    uint32_t u = (uint32_t)a.d[i];
    float f;
    std::memcpy(&f, &u, 4);
    return f;
}
Vec* asVec(uint64_t p) {
    return reinterpret_cast<Vec*>(p);
}
void matIdentity(unsigned char* m) {
    std::memset(m, 0, 0x40);
    float* f = reinterpret_cast<float*>(m);
    f[0] = f[5] = f[10] = 1.0f;
}
void runHandler(int sink, RecArgs& a) {
    const SinkDesc& sd = kSinks[sink];
    int ci = callIdx(sink);
    switch (sd.handler) {
    case Handler::none:
        break;
    case Handler::ptr:
        a.retI = reinterpret_cast<uint64_t>(retPtr(sink));
        break;
    case Handler::int_:
        a.retI = (uint64_t)(int64_t)g_pre.retInt[sink][ci];
        break;
    case Handler::bool_:
        a.retI = g_pre.retBool[sink][ci] ? 1 : 0;
        break;
    case Handler::float_:
        a.retF = g_pre.retFloat[sink][ci];
        break;
    case Handler::vec:
        a.retE = g_pre.retVec[sink][ci];
        break;
    case Handler::ptrvec: {
        void* p = retPtr(sink);
        if (p) *asVec(reinterpret_cast<uint64_t>(p)) =
                   g_pre.retVec[sink][ci];
        a.retI = reinterpret_cast<uint64_t>(p);
        break;
    }
    case Handler::cross: {
        Vec u = *asVec(a.x[0]);
        Vec v = *asVec(a.x[1]);
        a.retE = {u.y * v.z - u.z * v.y,
                  u.z * v.x - u.x * v.z,
                  u.x * v.y - u.y * v.x};
        break;
    }
    case Handler::normalise: {
        Vec* v = asVec(a.x[0]);
        float len = std::sqrt(v->x * v->x + v->y * v->y +
                              v->z * v->z);
        if (len > 0.0f) {
            v->x /= len;
            v->y /= len;
            v->z /= len;
        }
        a.retF = len;
        break;
    }
    case Handler::rgba: {
        unsigned char* p =
            reinterpret_cast<unsigned char*>(a.x[0]);
        p[0] = (unsigned char)a.x[1];
        p[1] = (unsigned char)a.x[2];
        p[2] = (unsigned char)a.x[3];
        p[3] = (unsigned char)a.x[4];
        break;
    }
    case Handler::rsget:
        if (a.x[1])
            *reinterpret_cast<int*>(a.x[1]) =
                g_pre.retInt[sink][ci];
        a.retI = 1;
        break;
    case Handler::groundz:
        if (a.x[0])
            *reinterpret_cast<unsigned char*>(a.x[0]) =
                g_pre.retBool[sink][ci] ? 1 : 0;
        if (a.x[1])
            *reinterpret_cast<void**>(a.x[1]) =
                retPtr(sink);
        a.retF = g_pre.retFloat[sink][ci];
        break;
    case Handler::bonepos:
        if (a.x[1]) *asVec(a.x[1]) = g_pre.retVec[sink][ci];
        break;
    case Handler::calcscreen: {
        if (a.x[1]) *asVec(a.x[1]) = g_pre.retVec[sink][ci];
        if (a.x[2])
            *reinterpret_cast<float*>(a.x[2]) =
                g_pre.retFloat[sink][ci];
        if (a.x[3])
            *reinterpret_cast<float*>(a.x[3]) =
                g_pre.retFloat[sink][ci] * 2.0f;
        a.retI = g_pre.retBool[sink][ci] ? 1 : 0;
        break;
    }
    case Handler::xformpts: {
        // Transformasi identitas fabrikasi.
        int n = (int)a.x[2];
        if (a.x[0] && a.x[1] && n > 0 && n < 100000)
            std::memmove(reinterpret_cast<void*>(a.x[0]),
                         reinterpret_cast<const void*>(a.x[1]),
                         (size_t)n * 12);
        a.retI = a.x[0];
        break;
    }
    case Handler::getmodelinfo:
        if (a.x[1])
            *reinterpret_cast<int*>(a.x[1]) =
                g_pre.retInt[sink][ci];
        a.retI = reinterpret_cast<uint64_t>(retPtr(sink));
        break;
    case Handler::allocmat: {
        // m_pMat di this+0x18 (Placeable.h), matriks
        // identitas fabrikasi di tag preset.
        void* p = retPtr(sink);
        if (p) matIdentity(reinterpret_cast<unsigned char*>(p));
        if (a.x[0])
            *reinterpret_cast<void**>(a.x[0] + 0x18) = p;
        break;
    }
    case Handler::updatematrix: {
        // CSimpleTransform this: translate +0, heading
        // +0xC; tulis matriks identitas+translate.
        if (a.x[1]) {
            unsigned char* m =
                reinterpret_cast<unsigned char*>(a.x[1]);
            matIdentity(m);
            if (a.x[0])
                std::memcpy(m + 0x30,
                            reinterpret_cast<const void*>(a.x[0]),
                            12);
        }
        break;
    }
    case Handler::matattach:
        if (a.x[0]) {
            unsigned char* m =
                reinterpret_cast<unsigned char*>(a.x[0]);
            if (a.x[1]) std::memcpy(m, (const void*)a.x[1], 0x40);
            *reinterpret_cast<uint64_t*>(m + 0x40) = a.x[1];
            *reinterpret_cast<uint32_t*>(m + 0x48) =
                a.x[2] ? 1u : 0u;
        }
        break;
    case Handler::matunity:
        if (a.x[0])
            matIdentity(reinterpret_cast<unsigned char*>(a.x[0]));
        break;
    case Handler::matassign:
        if (a.x[0] && a.x[1])
            std::memcpy((void*)a.x[0], (const void*)a.x[1], 0x50);
        a.retI = a.x[0];
        break;
    case Handler::matupdaterw:
        if (a.x[0]) {
            uint64_t rw =
                *reinterpret_cast<uint64_t*>(a.x[0] + 0x40);
            if (rw)
                std::memcpy((void*)rw, (const void*)a.x[0], 0x40);
        }
        break;
    case Handler::matvec: {
        const float* m =
            reinterpret_cast<const float*>(a.x[0]);
        Vec v = *asVec(a.x[1]);
        a.retE = {m[0] * v.x + m[4] * v.y + m[8] * v.z + m[12],
                  m[1] * v.x + m[5] * v.y + m[9] * v.z + m[13],
                  m[2] * v.x + m[6] * v.y + m[10] * v.z + m[14]};
        break;
    }
    case Handler::matmat: {
        // sret di x8; hasil kali blok 0x40 fabrikasi.
        if (a.x8 && a.x[0] && a.x[1]) {
            const float* A =
                reinterpret_cast<const float*>(a.x[0]);
            const float* B =
                reinterpret_cast<const float*>(a.x[1]);
            float* R = reinterpret_cast<float*>(a.x8);
            float tmp[16] = {};
            for (int c = 0; c < 4; ++c)
                for (int r = 0; r < 4; ++r) {
                    float s = 0.0f;
                    for (int k = 0; k < 4; ++k)
                        s += A[k * 4 + r] * B[c * 4 + k];
                    tmp[c * 4 + r] = s;
                }
            std::memcpy(R, tmp, sizeof tmp);
            std::memset(reinterpret_cast<unsigned char*>(a.x8) +
                            0x40,
                        0, 0x10);
        }
        break;
    }
    case Handler::clumpcb:
    case Handler::geomcb: {
        a.retI = a.x[0];
        if (g_invokeCallback && a.x[1]) {
            using Cb = void* (*)(void*, void*);
            g_inRecorder = false;
            void* r = reinterpret_cast<Cb>(a.x[1])(
                fab(g_side, 19), (void*)a.x[2]);
            g_inRecorder = true;
            bool savedRec = g_inRecorder;
            g_inRecorder = true;
            out("callback-literal(ret=" + ptrTag(r) + "," +
                snap() + ")");
            g_inRecorder = savedRec;
        }
        break;
    }
    case Handler::vertline:
        if (a.x[2])
            *reinterpret_cast<void**>(a.x[2]) = retPtr(sink);
        a.retI = g_pre.retBool[sink][ci] ? 1 : 0;
        break;
    case Handler::memset_: {
        // Loop manual: slot GOT memset sedang ter-patch ke
        // recorder ini; std::memset di sini rekursi tak
        // berujung (akar crash grup memset batch44).
        unsigned char* d = (unsigned char*)a.x[0];
        if (d)
            for (size_t i = 0; i < (size_t)a.x[2]; ++i)
                d[i] = (unsigned char)a.x[1];
        a.retI = a.x[0];
        break; }
    case Handler::strncpy_: {
        char* d = (char*)a.x[0];
        const char* s = (const char*)a.x[1];
        if (d && s) {
            size_t i = 0;
            for (; i < (size_t)a.x[2] && s[i]; ++i) d[i] = s[i];
            for (; i < (size_t)a.x[2]; ++i) d[i] = 0;
        }
        a.retI = a.x[0];
        break; }
    case Handler::strcmp_: {
        const unsigned char* s =
            (const unsigned char*)a.x[0];
        const unsigned char* t =
            (const unsigned char*)a.x[1];
        int r = 0;
        if (s && t) {
            size_t i = 0;
            while (s[i] && s[i] == t[i]) ++i;
            r = (int)s[i] - (int)t[i];
        }
        a.retI = (uint64_t)(int64_t)r;
        break; }
    case Handler::sprintf_: {
        // Subset format %s/%d/%f/%% nyata; argumen
        // sesudah format di x2.. (variadic AAPCS).
        char* dst = (char*)a.x[0];
        const char* fmt = (const char*)a.x[1];
        int argi = 2;
        std::string res;
        for (const char* p = fmt; *p; ++p) {
            if (*p != '%') {
                res += *p;
                continue;
            }
            ++p;
            if (*p == '%') {
                res += '%';
                continue;
            }
            char buf[128];
            if (*p == 's') {
                std::snprintf(buf, sizeof buf, "%s",
                              (const char*)a.x[argi++]);
            } else if (*p == 'd' || *p == 'i') {
                std::snprintf(buf, sizeof buf, "%d",
                              (int)a.x[argi++]);
            } else if (*p == 'f') {
                std::snprintf(buf, sizeof buf, "%f",
                              (double)argF(a, argi - 2));
                ++argi;
            } else {
                buf[0] = 0;
            }
            res += buf;
        }
        if (dst) {
            size_t i = 0;
            while ((dst[i] = res.c_str()[i]) != 0) ++i;
        }
        a.retI = res.size();
        break;
    }
    case Handler::sscanf_: {
        // Subset %s/%d/%f nyata berurutan.
        const char* src = (const char*)a.x[0];
        const char* fmt = (const char*)a.x[1];
        int argi = 2;
        int matched = 0;
        const char* p = src;
        for (const char* f = fmt; *f; ++f) {
            if (*f == ' ' || *f == '\t') continue;
            if (*f != '%') continue;
            ++f;
            while (*p == ' ' || *p == '\t') ++p;
            if (!*p) break;
            if (*f == 's') {
                char* dst = (char*)a.x[argi++];
                int n = 0;
                while (p[n] && p[n] != ' ' && p[n] != '\t' &&
                       p[n] != '\n')
                    ++n;
                for (int i = 0; i < n; ++i) dst[i] = p[i];
                dst[n] = 0;
                p += n;
                ++matched;
            } else if (*f == 'd' || *f == 'i') {
                char* end = nullptr;
                long v = std::strtol(p, &end, 10);
                if (end == p) break;
                *reinterpret_cast<int*>(a.x[argi++]) = (int)v;
                p = end;
                ++matched;
            } else if (*f == 'f') {
                char* end = nullptr;
                float v = std::strtof(p, &end);
                if (end == p) break;
                *reinterpret_cast<float*>(a.x[argi++]) = v;
                p = end;
                ++matched;
            }
        }
        a.retI = (uint64_t)(int64_t)matched;
        break;
    }
    case Handler::sin_:
        a.retF = (float)std::sin((double)argF(a, 0)); // double: PLT sin bukan sink sinf ter-patch
        break;
    case Handler::cos_:
        a.retF = (float)std::cos((double)argF(a, 0));
        break;
    case Handler::atan2_:
        a.retF = (float)std::atan2((double)argF(a, 0), (double)argF(a, 1));
        break;
    case Handler::log_:
        a.retF = (float)std::log((double)argF(a, 0));
        break;
    case Handler::ldexp_:
        a.retF = (float)std::ldexp((double)argF(a, 0), (int)a.x[0]);
        break;
    case Handler::stackfail:
        std::abort();
        break;
    }
}

void recCore(int sink, RecArgs& a) {
    ++g_count[sink];
    // batch46: handler + bangun log/snap di bawah guard.
    // Tanpa ini panggilan libc eksplisit TU test di dalam
    // handler (memset/memcpy/strchr/strlen matIdentity/
    // matattach/loadline2/getipldef) dan snap/hashNorm
    // re-enter recorder seolah klaim memanggilnya: log
    // ekstra + rekursi (sinf/cosf/atan2f handler di bawah
    // dulu memanggil PLT ter-patch yang sama -> stack
    // overflow, cluster crash markers/clouds/postfx).
    // Callback literal handler menyalakan lagi recorder
    // hanya selama callback berjalan (semantik lama).
    bool savedRecCore = g_inRecorder;
    g_inRecorder = true;
    runHandler(sink, a);
    const SinkDesc& sd = kSinks[sink];
    std::string line = std::string(sd.shortName) + "[sink](";
    for (int i = 0; i < sd.nInt; ++i) {
        if (i) line += ",";
        line += "x" + num(i) + "=" +
                ptrTag(reinterpret_cast<const void*>(a.x[i]));
    }
    for (int i = 0; i < sd.nFloat; ++i) {
        if (sd.nInt || i) line += ",";
        line += "s" + num(i) + "=" + fhex(argF(a, i));
    }
    for (int i = 0; i < sd.nStack; ++i) {
        line += ",st" + num(i) + "=" +
                ptrTag(reinterpret_cast<const void*>(a.st[i]));
    }
    if (sd.ret == Ret::I)
        line += ",ret=" +
                ptrTag(reinterpret_cast<const void*>(a.retI));
    else if (sd.ret == Ret::F)
        line += ",ret=" + fhex(a.retF);
    else if (sd.ret == Ret::E)
        line += ",ret=" + vecTag(a.retE);
    else if (sd.ret == Ret::M)
        line += ",sret=" +
                ptrTag(reinterpret_cast<const void*>(a.x8));
    bool savedRec = g_inRecorder;
    g_inRecorder = true;
    out(line + "," + snap() + ")");
    g_inRecorder = savedRecCore;
    maybeMutate(sink);
}

template <int I>
RecArgs captureArgs(uint64_t x0, uint64_t x1, uint64_t x2,
                    uint64_t x3, uint64_t x4, uint64_t x5,
                    uint64_t x6, uint64_t x7, double d0,
                    double d1, double d2, double d3,
                    double d4, double d5, double d6,
                    double d7, uint64_t st0, uint64_t st1) {
    RecArgs a;
    a.x[0] = x0; a.x[1] = x1; a.x[2] = x2; a.x[3] = x3;
    a.x[4] = x4; a.x[5] = x5; a.x[6] = x6; a.x[7] = x7;
    a.d[0] = d0; a.d[1] = d1; a.d[2] = d2; a.d[3] = d3;
    a.d[4] = d4; a.d[5] = d5; a.d[6] = d6; a.d[7] = d7;
    a.st[0] = st0;
    a.st[1] = st1;
    uint64_t x8v = 0;
#if defined(__aarch64__)
    __asm__ volatile("mov %0, x8" : "=r"(x8v));
#endif
    a.x8 = x8v;
    return a;
}
#define REC_PARAMS                                                     \
    uint64_t x0, uint64_t x1, uint64_t x2, uint64_t x3,               \
        uint64_t x4, uint64_t x5, uint64_t x6, uint64_t x7,           \
        double d0, double d1, double d2, double d3, double d4,        \
        double d5, double d6, double d7, uint64_t st0, uint64_t st1
#define REC_CAPTURE                                                    \
    captureArgs<I>(x0, x1, x2, x3, x4, x5, x6, x7, d0, d1, d2, d3,   \
                   d4, d5, d6, d7, st0, st1)
template <int I>
void recVoid(REC_PARAMS) {
    if (!recActive()) return;
    RecArgs a = REC_CAPTURE;
    recCore(I, a);
}
template <int I>
uint64_t recInt(REC_PARAMS) {
    if (!recActive()) {
        // Di luar klaim: perilaku aman minimal.
        // Handler libc nyata tetap dijalankan agar
        // kode lain pemakai slot tidak rusak.
        RecArgs a = REC_CAPTURE;
        Handler h = kSinks[I].handler;
        if (h == Handler::memset_ || h == Handler::strncpy_ ||
            h == Handler::strcmp_ || h == Handler::sprintf_ ||
            h == Handler::sscanf_) {
            runHandler(I, a);
            return a.retI;
        }
        return 0;
    }
    RecArgs a = REC_CAPTURE;
    recCore(I, a);
    return a.retI;
}
template <int I>
float recFloat(REC_PARAMS) {
    if (!recActive()) {
        RecArgs a = REC_CAPTURE;
        Handler h = kSinks[I].handler;
        if (h == Handler::sin_ || h == Handler::cos_ ||
            h == Handler::atan2_ || h == Handler::log_ ||
            h == Handler::ldexp_ || h == Handler::normalise) {
            runHandler(I, a);
            return a.retF;
        }
        return 0.0f;
    }
    RecArgs a = REC_CAPTURE;
    recCore(I, a);
    return a.retF;
}
template <int I>
Vec recVec(REC_PARAMS) {
    if (!recActive()) return {0, 0, 0};
    RecArgs a = REC_CAPTURE;
    recCore(I, a);
    return a.retE;
}
template <int I>
void recMat(REC_PARAMS) {
    if (!recActive()) return;
    RecArgs a = REC_CAPTURE;
    recCore(I, a);
}
void* recorderFor(int sink) {
    // Trampolin dipilih menurut return sink; tabel
    // fungsi dibangun sekali lewat switch indeks
    // yang digenerate makro di bawah.
    switch (sink) {
#define REC_CASE(IDX)                                                    \
    case IDX:                                                            \
        switch (kSinks[IDX].ret) {                                       \
        case Ret::V:                                                   \
            return reinterpret_cast<void*>(&recVoid<IDX>);               \
        case Ret::I:                                                   \
            return reinterpret_cast<void*>(&recInt<IDX>);                \
        case Ret::F:                                                   \
            return reinterpret_cast<void*>(&recFloat<IDX>);              \
        case Ret::E:                                                   \
            return reinterpret_cast<void*>(&recVec<IDX>);                \
        case Ret::M:                                                   \
            return reinterpret_cast<void*>(&recMat<IDX>);                \
        }                                                              \
        return nullptr;
        REC_CASE(0) REC_CASE(1) REC_CASE(2) REC_CASE(3)
        REC_CASE(4) REC_CASE(5) REC_CASE(6) REC_CASE(7)
        REC_CASE(8) REC_CASE(9) REC_CASE(10) REC_CASE(11)
        REC_CASE(12) REC_CASE(13) REC_CASE(14) REC_CASE(15)
        REC_CASE(16) REC_CASE(17) REC_CASE(18) REC_CASE(19)
        REC_CASE(20) REC_CASE(21) REC_CASE(22) REC_CASE(23)
        REC_CASE(24) REC_CASE(25) REC_CASE(26) REC_CASE(27)
        REC_CASE(28) REC_CASE(29) REC_CASE(30) REC_CASE(31)
        REC_CASE(32) REC_CASE(33) REC_CASE(34) REC_CASE(35)
        REC_CASE(36) REC_CASE(37) REC_CASE(38) REC_CASE(39)
        REC_CASE(40) REC_CASE(41) REC_CASE(42) REC_CASE(43)
        REC_CASE(44) REC_CASE(45) REC_CASE(46) REC_CASE(47)
        REC_CASE(48) REC_CASE(49) REC_CASE(50) REC_CASE(51)
        REC_CASE(52) REC_CASE(53) REC_CASE(54) REC_CASE(55)
        REC_CASE(56) REC_CASE(57) REC_CASE(58) REC_CASE(59)
        REC_CASE(60) REC_CASE(61) REC_CASE(62) REC_CASE(63)
        REC_CASE(64) REC_CASE(65) REC_CASE(66) REC_CASE(67)
        REC_CASE(68) REC_CASE(69) REC_CASE(70) REC_CASE(71)
        REC_CASE(72) REC_CASE(73) REC_CASE(74) REC_CASE(75)
        REC_CASE(76) REC_CASE(77) REC_CASE(78) REC_CASE(79)
        REC_CASE(80) REC_CASE(81) REC_CASE(82) REC_CASE(83)
        REC_CASE(84) REC_CASE(85) REC_CASE(86) REC_CASE(87)
        REC_CASE(88) REC_CASE(89) REC_CASE(90) REC_CASE(91)
        REC_CASE(92) REC_CASE(93) REC_CASE(94) REC_CASE(95)
        REC_CASE(96) REC_CASE(97) REC_CASE(98) REC_CASE(99)
        REC_CASE(100) REC_CASE(101) REC_CASE(102) REC_CASE(103)
        REC_CASE(104) REC_CASE(105) REC_CASE(106) REC_CASE(107)
        REC_CASE(108) REC_CASE(109) REC_CASE(110) REC_CASE(111)
        REC_CASE(112) REC_CASE(113) REC_CASE(114) REC_CASE(115)
        REC_CASE(116) REC_CASE(117) REC_CASE(118) REC_CASE(119)
        REC_CASE(120) REC_CASE(121) REC_CASE(122)
#undef REC_CASE
    }
    return nullptr;
}

// Vtable fabrikasi: tiap slot perekam virtual
// sendiri agar slot terbedakan; return preset
// tag fabrikasi (non-null) kecuali mode nol.
int g_virtMode = 1; // 1=tag, 0=null
template <int I>
uint64_t recVirt(uint64_t x0, uint64_t x1, uint64_t x2,
                 uint64_t x3, double d0, double d1,
                 double d2, double d3) {
    if (!recActive()) return 0;
    uint64_t ret = g_virtMode
                       ? reinterpret_cast<uint64_t>(fab(g_side, 18))
                       : 0;
    bool savedRec = g_inRecorder;
    g_inRecorder = true;
    out("Virt" + num(I) + "[sink](x0=" +
        ptrTag(reinterpret_cast<const void*>(x0)) +
        ",x1=" + ptrTag(reinterpret_cast<const void*>(x1)) +
        ",x2=" + ptrTag(reinterpret_cast<const void*>(x2)) +
        ",x3=" + ptrTag(reinterpret_cast<const void*>(x3)) +
        ",ret=" + ptrTag(reinterpret_cast<const void*>(ret)) +
        "," + snap() + ")");
    g_inRecorder = savedRec;
    (void)d0; (void)d1; (void)d2; (void)d3;
    return ret;
}
void initVtable() {
    g_vt[0] = reinterpret_cast<void*>(&recVirt<0>);
    g_vt[1] = reinterpret_cast<void*>(&recVirt<1>);
    g_vt[2] = reinterpret_cast<void*>(&recVirt<2>);
    g_vt[3] = reinterpret_cast<void*>(&recVirt<3>);
    g_vt[4] = reinterpret_cast<void*>(&recVirt<4>);
    g_vt[5] = reinterpret_cast<void*>(&recVirt<5>);
    g_vt[6] = reinterpret_cast<void*>(&recVirt<6>);
    g_vt[7] = reinterpret_cast<void*>(&recVirt<7>);
    g_vt[8] = reinterpret_cast<void*>(&recVirt<8>);
    g_vt[9] = reinterpret_cast<void*>(&recVirt<9>);
    g_vt[10] = reinterpret_cast<void*>(&recVirt<10>);
    g_vt[11] = reinterpret_cast<void*>(&recVirt<11>);
    g_vt[12] = reinterpret_cast<void*>(&recVirt<12>);
    g_vt[13] = reinterpret_cast<void*>(&recVirt<13>);
    g_vt[14] = reinterpret_cast<void*>(&recVirt<14>);
    g_vt[15] = reinterpret_cast<void*>(&recVirt<15>);
    g_vt[16] = reinterpret_cast<void*>(&recVirt<16>);
    g_vt[17] = reinterpret_cast<void*>(&recVirt<17>);
    g_vt[18] = reinterpret_cast<void*>(&recVirt<18>);
    g_vt[19] = reinterpret_cast<void*>(&recVirt<19>);
    g_vt[20] = reinterpret_cast<void*>(&recVirt<20>);
    g_vt[21] = reinterpret_cast<void*>(&recVirt<21>);
    g_vt[22] = reinterpret_cast<void*>(&recVirt<22>);
    g_vt[23] = reinterpret_cast<void*>(&recVirt<23>);
    g_vt[24] = reinterpret_cast<void*>(&recVirt<24>);
    g_vt[25] = reinterpret_cast<void*>(&recVirt<25>);
    g_vt[26] = reinterpret_cast<void*>(&recVirt<26>);
    g_vt[27] = reinterpret_cast<void*>(&recVirt<27>);
    g_vt[28] = reinterpret_cast<void*>(&recVirt<28>);
    g_vt[29] = reinterpret_cast<void*>(&recVirt<29>);
    g_vt[30] = reinterpret_cast<void*>(&recVirt<30>);
    g_vt[31] = reinterpret_cast<void*>(&recVirt<31>);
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
struct CalleeDesc {
    const char* mangled;
    uintptr_t addr;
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

// setup: klaim (+klaim kedua opsional D2), callee
// direct-bl yang jalan asli (diverifikasi alamat
// orig + rev ada, slotnya TIDAK dipatch), global,
// sink GOT direkam, callback literal opsional.
bool setup(dt::Ctx& c, Sides& s, SavedGlobals& saved,
           const char* mangled, uintptr_t addr,
           const char* mangled2, uintptr_t addr2,
           const CalleeDesc* callees, int nCallee,
           const GDesc* gdesc, int nGlob,
           const char* const* sinkNames, int nSink,
           const char* const* callbacks, int nCb,
           const char* what) {
    initVtable();
    g_gdesc = gdesc;
    g_nGlob = nGlob;
    g_claimFn[0] = c.origFn(mangled);
    g_claimFn[1] = c.revFn(mangled);
    g_claim2Fn[0] = mangled2 ? c.origFn(mangled2) : nullptr;
    g_claim2Fn[1] = mangled2 ? c.revFn(mangled2) : nullptr;
    if (!g_claimFn[0] || !g_claimFn[1] ||
        (mangled2 && (!g_claim2Fn[0] || !g_claim2Fn[1]))) {
        c.check(false, what);
        return false;
    }
    g_base[0] = dsoBase(g_claimFn[0]);
    g_base[1] = dsoBase(g_claimFn[1]);
    bool ok = g_base[0] != 0 && g_base[1] != 0 &&
              reinterpret_cast<uintptr_t>(g_claimFn[0]) ==
                  g_base[0] + addr &&
              (!mangled2 ||
               reinterpret_cast<uintptr_t>(g_claim2Fn[0]) ==
                   g_base[0] + addr2);
    // Callee direct-bl: jalan asli kedua sisi.
    for (int i = 0; i < nCallee && ok; ++i) {
        void* o = c.origFn(callees[i].mangled);
        void* r = c.revFn(callees[i].mangled);
        if (!o || !r ||
            reinterpret_cast<uintptr_t>(o) !=
                g_base[0] + callees[i].addr)
            ok = false;
    }
    g_nCb = nCb;
    for (int i = 0; i < nCb && ok; ++i) {
        g_cbFn[0][i] = c.origFn(callbacks[i]);
        g_cbFn[1][i] = c.revFn(callbacks[i]);
        if (!g_cbFn[0][i] || !g_cbFn[1][i]) ok = false;
    }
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
        int idx = sinkIdx(sinkNames[i]);
        if (idx < 0) {
            ok = false;
            continue;
        }
        const SinkDesc& sd = kSinks[idx];
        int found[2] = {0, 0};
        const std::string names[2] = {
            sd.name, std::string("rev_") + sd.name};
        for (int side = 0; side < 2; ++side) {
            for (const std::string& n : names) {
                for (void** slot :
                     findGotSlots(g_claimFn[side], n.c_str())) {
                    ++found[side];
                    if (side == 0 && sd.origTarget &&
                        *slot != reinterpret_cast<void*>(
                                     g_base[0] + sd.origTarget))
                        ok = false;
                    if (side == 0 && !sd.origTarget && !*slot)
                        ok = false;
                    bool dup = false;
                    for (auto& p : s.patches)
                        if (p.slot == slot) dup = true;
                    if (dup) continue;
                    s.patches.emplace_back();
                    if (!s.patches.back().apply(
                            slot, recorderFor(idx)))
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
    for (int i = 0; i < g_nGlob; ++i)
        std::memset(glob(side, i), 0, g_gdesc[i].size);
    for (int i = 0; i < kNumFab; ++i) {
        std::memset(g_fab[side][i], 0, kFabSize);
        fAt<void*>(side, i, 0) = g_vt;
    }
    g_virtMode = 1;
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
        g_invokeCallback = false;
        seedAll(side);
        fn(side);
        logs[side] = g_out;
    }
    if (logs[0] != logs[1]) {
        size_t i = 0;
        while (i < logs[0].size() && i < logs[1].size() &&
               logs[0][i] == logs[1][i])
            ++i;
        // batch37: konteks char pertama beda di depan --
        // firstFail terpotong loader sebelum rev= tampil.
        std::string lo = i < logs[0].size() ? logs[0][i] : "<habis>";
        std::string lr = i < logs[1].size() ? logs[1][i] : "<habis>";
        size_t j = 0;
        while (j < lo.size() && j < lr.size() && lo[j] == lr[j])
            ++j;
        auto ctx = [](const std::string& s, size_t at) {
            size_t b = at > 24 ? at - 24 : 0;
            return s.substr(b, 72);
        };
        std::string msg =
            std::string(what) + " log beda @" +
            num((long long)i) + " char" + num((long long)j) +
            " orig~" + ctx(lo, j) + " rev~" + ctx(lr, j) +
            " | orig=" + lo + " rev=" + lr;
        c.check(false, msg.c_str());
        return;
    }
    std::string joined;
    for (const std::string& line : logs[0]) joined += line + "\n";
    for (const std::string& w : want) {
        if (joined.find(w) == std::string::npos) {
            c.check(false, (std::string(what) +
                            " model hilang: " + w +
                            " | log~" + joined.substr(0, 220))
                               .c_str());
            return;
        }
    }
    for (const std::string& w : absent) {
        if (joined.find(w) != std::string::npos) {
            size_t at = joined.find(w);
            size_t b = at > 40 ? at - 40 : 0;
            c.check(false, (std::string(what) +
                            " model absen dilanggar: " + w +
                            " | log~" + joined.substr(b, 160))
                               .c_str());
            return;
        }
    }
    c.check(true, what);
}

// Helper seed ringkas per case.
void fabPtr(int side, int i, size_t off, int target) {
    fAt<void*>(side, i, off) =
        target < 0 ? nullptr : (void*)fab(side, target);
}
void fabI32(int side, int i, size_t off, int32_t v) {
    fAt<int32_t>(side, i, off) = v;
}
void fabU8(int side, int i, size_t off, uint8_t v) {
    fab(side, i)[off] = v;
}
void fabF32(int side, int i, size_t off, float v) {
    fAt<float>(side, i, off) = v;
}
void fabVec(int side, int i, size_t off, Vec v) {
    std::memcpy(fab(side, i) + off, &v, sizeof v);
}
void globPtr(int side, int i, size_t off, int target) {
    gAt<void*>(side, i, off) =
        target < 0 ? nullptr : (void*)fab(side, target);
}
void globI32(int side, int i, size_t off, int32_t v) {
    gAt<int32_t>(side, i, off) = v;
}
void globF32(int side, int i, size_t off, float v) {
    gAt<float>(side, i, off) = v;
}
void globU8(int side, int i, size_t off, uint8_t v) {
    glob(side, i)[off] = v;
}
void logRetPtr(void* p) { out("ret=" + ptrTag(p)); }
void logRetInt(long long v) { out("ret=" + num(v)); }
void logRetFloat(float v) { out("ret=" + fhex(v)); }
void logRetVec(Vec v) { out("ret=" + vecTag(v)); }


// ---------------------------------------------------------- cases
// CShadowCamera D1/D2: tail-direct ke Destroy
// (terklaim), jalan asli; sink RW direkam.
void runShadowCameraDtor(dt::Ctx& c, const char* mangled,
                         const char* mangled2) {
    static const CalleeDesc callees[] = {
        {"_ZN13CShadowCamera7DestroyEv", 0x6DB128}};
    static const char* sinks[] = {
        "RwFrameDestroy", "RwCameraDestroy",
        "RwRasterDestroy", "RwTextureDestroy",
        "RwTextureSetRaster", "rwObjectHasFrameSetFrame"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6DB124, mangled2,
               0x6DB124, callees, 1, nullptr, 0, sinks, 6,
               nullptr, 0, "b2 shadowcamera dtor setup"))
        return;
    int which = 0;
    g_invokeFn = [&] {
        reinterpret_cast<void (*)(void*)>(
            which ? g_claim2Fn[g_side] : g_claimFn[g_side])(
            fab(g_side, 1));
    };
    auto seed = [](int side) {
        fabPtr(side, 1, 0, 2);   // m_pShadowCamera
        fabPtr(side, 1, 8, 5);   // m_pShadowTexture
        fabPtr(side, 2, 8, 3);   // camera frame
        fabPtr(side, 2, 0x80, 4); // camera raster
    };
    script(c, {"state "}, {"RwCameraDestroy[sink]"},
           "b2 shadowcamera dtor null", [&](int) {
               which = 0;
               invokeClaim();
               dumpState();
           });
    script(c,
           {"rwObjectHasFrameSetFrame[sink](x0=F2+0x0,x1=0,",
            "RwFrameDestroy[sink](x0=F3+0x0,",
            "RwRasterDestroy[sink](x0=F4+0x0,",
            "RwTextureSetRaster[sink](x0=F5+0x0,x1=0,",
            "RwTextureDestroy[sink](x0=F5+0x0,",
            "RwCameraDestroy[sink](x0=F2+0x0,",
            "state RwFrameDestroy=1 RwCameraDestroy=1 "
            "RwRasterDestroy=1 RwTextureDestroy=1 "
            "RwTextureSetRaster=1 "
            "rwObjectHasFrameSetFrame=1 "},
           {"asing"}, "b2 shadowcamera d1 penuh",
           [&](int side) {
               which = 0;
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c, {"RwCameraDestroy=1 "}, {"asing"},
           "b2 shadowcamera d2 tanpa frame/raster/tex",
           [&](int side) {
               which = 1;
               fabPtr(side, 1, 0, 2);
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)", "RwCameraDestroy=2 "},
           {"asing"}, "b2 shadowcamera dtor reentransi",
           [&](int side) {
               which = 0;
               seed(side);
               setMutate("RwFrameDestroy", 1, 1, [&](int) {
                   // Seed ulang eksplisit sebelum
                   // panggilan kedua (Destroy menullkan
                   // field sesudah sink pertama).
                   seed(g_side);
                   invokeClaim();
               });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)", "RwTextureDestroy[sink]"},
           {"asing"}, "b2 shadowcamera dtor mutasi tex",
           [&](int side) {
               which = 1;
               seed(side);
               fabPtr(side, 1, 8, -1);
               setMutate("RwRasterDestroy", 1, 2, [](int) {
                   fabPtr(g_side, 1, 8, 6);
               });
               invokeClaim();
               dumpState();
           });
}

// DrawBorderAroundTexture: tail-direct ke
// DrawOutlineBorder (terklaim) jalan asli.
void runDrawBorder(dt::Ctx& c, const char* mangled) {
    static const CalleeDesc callees[] = {
        {"_ZN13CShadowCamera17DrawOutlineBorderERK6RwRGBA",
         0x6DB81C}};
    static const char* sinks[] = {
        "RwRenderStateSet", "RwIm2DGetNearScreenZ",
        "RwIm2DRenderIndexedPrimitive"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6DC90C, nullptr, 0,
               callees, 1, nullptr, 0, sinks, 3, nullptr, 0,
               "b2 drawborder setup"))
        return;
    uint32_t colour = 0xFF804020u;
    g_invokeFn = [&] {
        std::memcpy(fab(g_side, 7), &colour, 4);
        reinterpret_cast<void (*)(void*, void*)>(
            g_claimFn[g_side])(fab(g_side, 1), fab(g_side, 7));
    };
    auto seed = [](int side) {
        fabPtr(side, 1, 0x10, 2); // m_ShadowCamera
        fabPtr(side, 2, 0, 3);    // m_pShadowCamera
        fabPtr(side, 3, 0x80, 4); // camera raster
        fabI32(side, 4, 0x18, 128); // raster width
        fabF32(side, 3, 0xA8, 2.0f);
        setPreFloat("RwIm2DGetNearScreenZ", 0, 0.25f);
    };
    script(c,
           {"RwIm2DRenderIndexedPrimitive[sink](x0=3,",
            "state RwRenderStateSet=5 "
            "RwIm2DGetNearScreenZ=1 "
            "RwIm2DRenderIndexedPrimitive=4 "},
           {"asing"}, "b2 drawborder penuh", [&](int side) {
               colour = 0xFF804020u;
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c, {"RwIm2DRenderIndexedPrimitive=4 "}, {"asing"},
           "b2 drawborder warna nol lebar kecil",
           [&](int side) {
               colour = 0;
               seed(side);
               fabI32(side, 4, 0x18, 4);
               fabF32(side, 3, 0xA8, 0.5f);
               setPreFloat("RwIm2DGetNearScreenZ", 0, -1.0f);
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)", "RwIm2DRenderIndexedPrimitive=8 "},
           {"asing"}, "b2 drawborder reentransi",
           [&](int side) {
               colour = 0x10203040u;
               seed(side);
               setMutate("RwRenderStateSet", 1, 1,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "b2 drawborder mutasi lebar", [&](int side) {
               colour = 0xFF0000FFu;
               seed(side);
               setMutate("RwIm2DGetNearScreenZ", 1, 2,
                         [](int) {
                             fabI32(g_side, 4, 0x18, 256);
                         });
               invokeClaim();
               dumpState();
           });
}

// CGlass::Update: direct-bl CFallingGlassPane::
// Update (terklaim batch1) jalan asli per pane
// aktif; sink closure direkam.
void runGlassUpdate(dt::Ctx& c, const char* mangled) {
    static const CalleeDesc callees[] = {
        {"_ZN17CFallingGlassPane6UpdateEv", 0x6D036C}};
    static const GDesc gd[] = {
        {"_ZN6CGlass11aGlassPanesE", 0xCE1C88, 5400,
         "rev__ZN6CGlass11aGlassPanesE", false, 0x300},
        {"_ZN6CTimer22m_snTimeInMillisecondsE", 0xBDC558, 4,
         "rev__ZN6CTimer22m_snTimeInMillisecondsE", false, 0},
        {"_ZN6CTimer12ms_fTimeStepE", 0xBDC580, 4,
         "rev__ZN6CTimer12ms_fTimeStepE", false, 0},
        {"AudioEngine", 0xBB65F8, 8, "rev_AudioEngine",
         false, 0},
        {"g_fx", 0xA062A8, 8, "rev_g_fx", false, 0}};
    // batch37: CrossProduct keluar recorder (rev inline/
    // direct-bl di FallingGlassPane::Update, orig PLT);
    // hasil spin dibandingkan snapshot aGlassPanes.
    static const char* sinks[] = {
        "ReportGlassCollision", "FxAddGlass",
        "CRGBACtor", "rand"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6D032C, nullptr, 0,
               callees, 1, gd, 5, sinks, 4, nullptr, 0,
               "b2 glass update setup"))
        return;
    g_invokeFn = [] {
        reinterpret_cast<void (*)()>(g_claimFn[g_side])();
    };
    // Pane stride 0x78, Active +0x75 (batch1).
    auto seedPane = [](int side, int idx, float groundZ) {
        unsigned char* p = glob(side, 0) + idx * 0x78;
        float* m = reinterpret_cast<float*>(p);
        for (int i = 0; i < 16; ++i) m[i] = 0.0f;
        m[0] = m[5] = m[10] = 1.0f;
        m[12] = 1.0f;
        m[13] = 2.0f;
        m[14] = 10.0f;
        Vec speed{1.0f, 0.5f, -1.0f};
        std::memcpy(p + 0x50, &speed, sizeof speed);
        Vec spin{0.1f, 0.2f, 0.3f};
        std::memcpy(p + 0x5C, &spin, sizeof spin);
        *reinterpret_cast<uint32_t*>(p + 0x68) = 1000;
        *reinterpret_cast<float*>(p + 0x6C) = groundZ;
        p[0x75] = 1;
        p[0x77] = 0;
    };
    auto seed = [&](int side) {
        globI32(side, 1, 0, 5000);
        globF32(side, 2, 0, 2.0f);
        for (int i = 0; i < 8; ++i)
            setPreInt("rand", i, 0x40000000 + i);
        (void)seedPane;
    };
    script(c, {"state "}, {"CrossProduct[sink]"},
           "b2 glass update semua nonaktif", [&](int side) {
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c, {"state "},
           {"asing", "ReportGlassCollision[sink]"},
           "b2 glass update satu pane udara",
           [&](int side) {
               seed(side);
               seedPane(side, 2, 0.0f);
               invokeClaim();
               dumpState();
           });
    script(c,
           {"ReportGlassCollision[sink](x0=G3+0x0,x1=127,",
            "state ReportGlassCollision=1 "},
           {"asing"}, "b2 glass update dua pane satu jatuh",
           [&](int side) {
               seed(side);
               seedPane(side, 0, 0.0f);
               seedPane(side, 5, 20.0f);
               invokeClaim();
               dumpState();
           });
    // Reentransi di rand pertama pane jatuh: klaim
    // dalam memproses semua pane lagi.
    script(c, {"mutasi(mode=1)", "ReportGlassCollision=2 "},
           {"asing"}, "b2 glass update reentransi",
           [&](int side) {
               seed(side);
               seedPane(side, 1, 20.0f);
               for (int i = 8; i < 16; ++i)
                   setPreInt("rand", i, 0x40000000 + i);
               setMutate("rand", 1, 1,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
    // Mutasi bWindScreen pane jatuh di report:
    // AddGlass dilewati.
    script(c, {"mutasi(mode=2)", "ReportGlassCollision[sink]"},
           {"asing", "FxAddGlass[sink]"},
           "b2 glass update mutasi windscreen",
           [&](int side) {
               seed(side);
               seedPane(side, 3, 20.0f);
               setMutate("ReportGlassCollision", 1, 2, [](int) {
                   glob(g_side, 0)[3 * 0x78 + 0x77] = 1;
               });
               invokeClaim();
               dumpState();
           });
}

// RenderStuffInBuffer: daun PLT terlewat batch1;
// TempBuffer shared orig (batch1), sink Im3D
// direkam, counter di-nol-kan badan klaim.
void runRenderStuff(dt::Ctx& c, const char* mangled) {
    static const GDesc gd[] = {
        {"TempVertexBuffer", 0xCFE6F8, 0x20000, "rev_TempVertexBuffer",
         false, 0x200},
        {"TempBufferRenderIndexList", 0xD1E6F8, 0x2000, "rev_TempBufferRenderIndexList", false, 0x100},
        {"TempBufferIndicesStored", 0xD206F8, 4, "rev_TempBufferIndicesStored",
         false, 0},
        {"TempBufferVerticesStored", 0xD206FC, 4, "rev_TempBufferVerticesStored",
         false, 0}};
    static const char* sinks[] = {
        "RwIm3DTransform", "RwIm3DRenderIndexedPrimitive",
        "RwIm3DEnd"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6DFBBC, nullptr, 0,
               nullptr, 0, gd, 4, sinks, 3, nullptr, 0,
               "b2 renderstuff setup"))
        return;
    g_invokeFn = [] {
        reinterpret_cast<void (*)()>(g_claimFn[g_side])();
    };
    script(c,
           {"RwIm3DTransform[sink](x0=G0+0x0,x1=1,x2=0,x3=1,",
            "state RwIm3DTransform=1 "
            "RwIm3DRenderIndexedPrimitive=1 RwIm3DEnd=1 "},
           {"asing"}, "b2 renderstuff kosong transform ok",
           [&](int) {
               setPreBool("RwIm3DTransform", 0, 1);
               invokeClaim();
               dumpState();
           });
    script(c, {"state RwIm3DTransform=1 "},
           {"RwIm3DEnd[sink]"},
           "b2 renderstuff kosong transform gagal",
           [&](int) {
               setPreBool("RwIm3DTransform", 0, 0);
               invokeClaim();
               dumpState();
           });
    script(c,
           {"RwIm3DTransform[sink](x0=G0+0x0,x1=17,",
            "RwIm3DRenderIndexedPrimitive[sink](x0=3,"
            "x1=G1+0x0,x2=42,",
            "state RwIm3DTransform=1 "},
           {"asing"}, "b2 renderstuff terisi", [&](int side) {
               globI32(side, 3, 0, 17);
               globI32(side, 2, 0, 42);
               setPreBool("RwIm3DTransform", 0, 1);
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)", "RwIm3DTransform=2 "},
           {"asing"}, "b2 renderstuff reentransi",
           [&](int side) {
               globI32(side, 3, 0, 3);
               globI32(side, 2, 0, 6);
               setPreBool("RwIm3DTransform", 0, 1);
               setPreBool("RwIm3DTransform", 1, 1);
               setMutate("RwIm3DTransform", 1, 1,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "b2 renderstuff mutasi counter", [&](int side) {
               globI32(side, 3, 0, 3);
               globI32(side, 2, 0, 6);
               setPreBool("RwIm3DTransform", 0, 1);
               setMutate("RwIm3DRenderIndexedPrimitive", 1, 2,
                         [](int) {
                             globI32(g_side, 3, 0, 99);
                         });
               invokeClaim();
               dumpState();
           });
}

// Shop_AddShelfInfo: daun PLT; static lokal
// lastPlacement di-seed in-place kedua sisi.
void runShopShelf(dt::Ctx& c, const char* mangled) {
    static const GDesc gd[] = {
        {"_ZZN10Interior_c17Shop_AddShelfInfoEiiiE13"
         "lastPlacement",
         0x889CD4, 4,
         "rev__ZZN10Interior_c17Shop_AddShelfInfoEiiiE13"
         "lastPlacement",
         true, 0}};
    static const char* sinks[] = {"AddInteriorInfo", "rand"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x536BD0, nullptr, 0,
               nullptr, 0, gd, 1, sinks, 2, nullptr, 0,
               "b2 shopshelf setup"))
        return;
    int ax = 3, ay = 4, adir = 2;
    g_invokeFn = [&] {
        reinterpret_cast<void (*)(void*, int, int, int)>(
            g_claimFn[g_side])(fab(g_side, 1), ax, ay, adir);
    };
    script(c, {"state "}, {"rand[sink]", "AddInteriorInfo[sink]"},
           "b2 shopshelf placement kecil", [&](int side) {
               ax = 3; ay = 4; adir = 2;
               globI32(side, 0, 0, 1);
               invokeClaim();
               dumpState();
           });
    script(c,
           {"AddInteriorInfo[sink](x0=F1+0x0,x1=8,x2=2,x3=0,",
            "state AddInteriorInfo=1 rand=1 "},
           {"asing"}, "b2 shopshelf rand besar",
           [&](int side) {
               ax = 5; ay = 6; adir = 2;
               globI32(side, 0, 0, 5);
               setPreInt("rand", 0, 0xFFFF);
               invokeClaim();
               dumpState();
           });
    script(c, {"state rand=1 "}, {"AddInteriorInfo[sink]"},
           "b2 shopshelf rand kecil", [&](int side) {
               ax = 5; ay = 6; adir = 1;
               globI32(side, 0, 0, 5);
               setPreInt("rand", 0, 0);
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)", "rand=2 "}, {"asing"},
           "b2 shopshelf reentransi", [&](int side) {
               ax = 1; ay = 2; adir = 0;
               globI32(side, 0, 0, 5);
               setPreInt("rand", 0, 0xFFFF);
               setPreInt("rand", 1, 0);
               setMutate("rand", 1, 1, [](int) {
                   globI32(g_side, 0, 0, 5);
                   invokeClaim();
               });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "b2 shopshelf mutasi placement", [&](int side) {
               ax = 7; ay = 8; adir = 3;
               globI32(side, 0, 0, 5);
               setPreInt("rand", 0, 0xFFFF);
               setMutate("AddInteriorInfo", 1, 2, [](int) {
                   globI32(g_side, 0, 0, 41);
               });
               invokeClaim();
               dumpState();
           });
}

// Lounge_AddSofaInfo: daun, AddInteriorInfo dua
// kali (kedua tail via GOT), m_box fabrikasi.
void runLoungeSofa(dt::Ctx& c, const char* mangled) {
    static const char* sinks[] = {"AddInteriorInfo"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x5335F8, nullptr, 0,
               nullptr, 0, nullptr, 0, sinks, 1, nullptr, 0,
               "b2 loungesofa setup"))
        return;
    int adir = 0, aalong = 2;
    g_invokeFn = [&] {
        reinterpret_cast<void (*)(void*, int, int, void*)>(
            g_claimFn[g_side])(fab(g_side, 1), adir, aalong,
                               fab(g_side, 3));
    };
    auto seed = [](int side) {
        // Interior_c::m_box +0x28; CInteriorAttr
        // m_width +2, m_depth +3 (Interior.h).
        fabPtr(side, 1, 0x28, 2);
        fabU8(side, 2, 2, 10);
        fabU8(side, 2, 3, 12);
    };
    for (int dir = 0; dir < 4; ++dir) {
        script(c, {"state AddInteriorInfo=2 "}, {"asing"},
               "b2 loungesofa dir", [&](int side) {
                   adir = dir;
                   aalong = 2;
                   seed(side);
                   invokeClaim();
                   dumpState();
               });
    }
    script(c, {"state "}, {"AddInteriorInfo[sink]"},
           "b2 loungesofa dir invalid", [&](int side) {
               adir = 9;
               aalong = 2;
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)", "AddInteriorInfo=4 "},
           {"asing"}, "b2 loungesofa reentransi",
           [&](int side) {
               adir = 1;
               aalong = 3;
               seed(side);
               setMutate("AddInteriorInfo", 1, 1,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "b2 loungesofa mutasi box", [&](int side) {
               adir = 0;
               aalong = 1;
               seed(side);
               setMutate("AddInteriorInfo", 1, 2, [](int) {
                   fabU8(g_side, 2, 2, 20);
                   fabU8(g_side, 2, 3, 22);
               });
               invokeClaim();
               dumpState();
           });
}

// UpdateZCoordinate: daun PLT dua sink.
void runUpdateZ(dt::Ctx& c, const char* mangled) {
    static const char* sinks[] = {"FindGroundZFor3DCoord",
                                  "HasCollisionLoaded"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6E776C, nullptr, 0,
               nullptr, 0, nullptr, 0, sinks, 2, nullptr, 0,
               "b2 updatez setup"))
        return;
    Vec pos{10.0f, 20.0f, 30.0f};
    float dist = 5.0f;
    g_invokeFn = [&] {
        reinterpret_cast<void (*)(void*, Vec, float)>(
            g_claimFn[g_side])(fab(g_side, 1), pos, dist);
    };
    auto seed = [](int side) {
        // C3dMarker m_mat.tx/ty/tz +0x30, LastMapRead
        // +0x9C (Marker3d.h); beda dari posisi agar
        // tidak up-to-date.
        fabVec(side, 1, 0x30, {10.0f, 20.0f, 30.0f});
        fAt<int16_t>(side, 1, 0x9C) = -7;
        fAt<int16_t>(side, 1, 0x9E) = -9;
    };
    script(c, {"state "}, {"asing"}, "b2 updatez dasar",
           [&](int side) {
               pos = {10.0f, 20.0f, 30.0f};
               dist = 5.0f;
               seed(side);
               setPreBool("HasCollisionLoaded", 0, 1);
               setPreFloat("FindGroundZFor3DCoord", 0, 12.5f);
               invokeClaim();
               dumpState();
           });
    script(c, {"state "}, {"asing"},
           "b2 updatez collision belum load",
           [&](int side) {
               pos = {-5.0f, 0.0f, 100.0f};
               dist = 1.0f;
               seed(side);
               setPreBool("HasCollisionLoaded", 0, 0);
               setPreFloat("FindGroundZFor3DCoord", 0, -3.0f);
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)"}, {"asing"},
           "b2 updatez reentransi", [&](int side) {
               pos = {1.0f, 2.0f, 3.0f};
               dist = 2.0f;
               seed(side);
               setPreBool("HasCollisionLoaded", 0, 1);
               setPreBool("HasCollisionLoaded", 1, 1);
               setMutate("HasCollisionLoaded", 1, 1,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "b2 updatez mutasi marker", [&](int side) {
               pos = {1.0f, 2.0f, 3.0f};
               dist = 2.0f;
               seed(side);
               setPreBool("HasCollisionLoaded", 0, 1);
               setMutate("FindGroundZFor3DCoord", 1, 2,
                         [](int) {
                             fabVec(g_side, 1, 0x30,
                                    {9.0f, 9.0f, 9.0f});
                         });
               invokeClaim();
               dumpState();
           });
}

// InteriorGroup::Setup: direct-bl ContainsInterior-
// Type (verified) jalan asli; ReferenceAnims
// inline, sink AnimManager/RequestModel direkam.
void runInteriorGroupSetup(dt::Ctx& c, const char* mangled) {
    static const CalleeDesc callees[] = {
        {"_ZN15InteriorGroup_c20ContainsInteriorTypeEi",
         0x53130C}};
    static const GDesc gd[] = {
        {"_ZN12CAnimManager14ms_aAnimBlocksE", 0xBA7220,
         5760, "rev__ZN12CAnimManager14ms_aAnimBlocksE",
         false, 0x100}};
    static const char* sinks[] = {
        "RequestModel", "AddAnimBlockRef",
        "GetAnimationBlockIndex"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x531218, nullptr, 0,
               callees, 1, gd, 1, sinks, 3, nullptr, 0,
               "b2 interiorgroup setup setup"))
        return;
    g_invokeFn = [] {
        reinterpret_cast<void (*)(void*)>(g_claimFn[g_side])(
            fab(g_side, 1));
    };
    // m_pInteriors +0x20[8]; Interior_c::m_box +0x28;
    // CInteriorAttr::m_type +0. m_groupType +0x1A,
    // m_animsReferenced +0x172.
    auto seedType = [](int side, int slot, int type) {
        fabPtr(side, 1, 0x20 + slot * 8, 2);
        fabPtr(side, 2, 0x28, 3);
        fabU8(side, 3, 0, (uint8_t)type);
    };
    script(c,
           {"GetAnimationBlockIndex[sink](x0=\"int_house\",",
            "RequestModel[sink](x0=25578,x1=8,",
            "state RequestModel=1 GetAnimationBlockIndex=1 "},
           {"asing", "AddAnimBlockRef[sink]"},
           "b2 interiorgroup setup type2 request",
           [&](int side) {
               seedType(side, 0, 2);
               setPreInt("GetAnimationBlockIndex", 0, 3);
               invokeClaim();
               dumpState();
           });
    script(c,
           {"GetAnimationBlockIndex[sink](x0=\"int_shop\",",
            "AddAnimBlockRef[sink](x0=3,",
            "state AddAnimBlockRef=1 "},
           {"asing", "RequestModel[sink]"},
           "b2 interiorgroup setup type0 loaded",
           [&](int side) {
               seedType(side, 1, 0);
               globU8(side, 0, 3 * 0x20 + 0x10, 1);
               setPreInt("GetAnimationBlockIndex", 0, 3);
               invokeClaim();
               dumpState();
           });
    script(c,
           {"GetAnimationBlockIndex[sink](x0=\"int_office\",",
            "state RequestModel=1 "},
           {"asing"}, "b2 interiorgroup setup type1",
           [&](int side) {
               seedType(side, 2, 1);
               setPreInt("GetAnimationBlockIndex", 0, 4);
               invokeClaim();
               dumpState();
           });
    script(c, {"state "},
           {"GetAnimationBlockIndex[sink]", "RequestModel[sink]"},
           "b2 interiorgroup setup tanpa interior",
           [&](int) {
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)", "RequestModel=2 "},
           {"asing"}, "b2 interiorgroup setup reentransi",
           [&](int side) {
               seedType(side, 0, 2);
               setPreInt("GetAnimationBlockIndex", 0, 3);
               setPreInt("GetAnimationBlockIndex", 1, 3);
               setMutate("GetAnimationBlockIndex", 1, 1,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)", "AddAnimBlockRef[sink]"},
           {"asing"}, "b2 interiorgroup setup mutasi loaded",
           [&](int side) {
               seedType(side, 0, 2);
               setPreInt("GetAnimationBlockIndex", 0, 3);
               setMutate("GetAnimationBlockIndex", 1, 2,
                         [](int) {
                             globU8(g_side, 0,
                                    3 * 0x20 + 0x10, 1);
                         });
               invokeClaim();
               dumpState();
           });
}

// FurnitureManager::Init: direct-bl LoadFurniture
// (+ GetGroupId/GetSubGroupId/AddFurniture closure)
// jalan asli; sink List/Group/File direkam.
// this = g_furnitureMan global yang di-seed.
void runFurnitureInit(dt::Ctx& c, const char* mangled) {
    static const CalleeDesc callees[] = {
        {"_ZN18FurnitureManager_c13LoadFurnitureEv",
         0x561F94},
        {"_ZN18FurnitureManager_c10GetGroupIdEPc", 0x562214},
        {"_ZN18FurnitureManager_c13GetSubGroupIdEPc",
         0x5622D0},
        {"_ZN19FurnitureSubGroup_c12AddFurnitureEtshhh",
         0x5627E4}};
    static const GDesc gd[] = {
        {"g_furnitureMan", 0xC24888, 16624,
         "rev_g_furnitureMan", false, 0x200},
        {"g_currSubGroupId", 0xC28978, 2,
         "rev_g_currSubGroupId", false, 0},
        {"g_currFurnitureId", 0xC2A580, 2,
         "rev_g_currFurnitureId", false, 0},
        {"g_furnitureStore", 0xC2A588, 8192,
         "rev_g_furnitureStore", false, 0x100}};
    static const char* sinks[] = {
        "GetModelInfo", "LoadLine", "AddSubGroup",
        "FurnitureGroupInit", "ListAddItem", "OpenFile",
        "CloseFile", "StackChkFail", "sprintf", "sscanf",
        "strcmp"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x561EDC, nullptr, 0,
               callees, 4, gd, 4, sinks, 11, nullptr, 0,
               "b2 furniture init setup"))
        return;
    g_invokeFn = [] {
        int r = reinterpret_cast<int (*)(void*)>(
            g_claimFn[g_side])(glob(g_side, 0));
        logRetInt(r);
    };
    auto line = [](int side, int fabIdx, const char* text) {
        std::strcpy(reinterpret_cast<char*>(fab(side, fabIdx)),
                    text);
    };
    script(c,
           {"OpenFile[sink](x0=\"data\\\\furnitur.dat\",x1=\"rb\",",
            "state ListAddItem=512 FurnitureGroupInit=9 "
            "OpenFile=1 LoadLine=1 CloseFile=1 "},
           {"asing"}, "b2 furniture init file kosong",
           [&](int) {
               setPreInt("OpenFile", 0, 77);
               setPreTag("LoadLine", 0, -1);
               invokeClaim();
               dumpState();
           });
    script(c,
           {"AddSubGroup[sink](", "GetModelInfo[sink](",
            "state ListAddItem=512 FurnitureGroupInit=9 "},
           {"asing"}, "b2 furniture init group subgroup item",
           [&](int side) {
               // Subgroup fabrikasi di grup 0 agar
               // AddFurniture closure jalan.
               globPtr(side, 0, 0, 5); // group0 list head
               fabI32(side, 5, 0x10, 0); // m_id
               line(side, 6, "GROUP: IT_SHOP");
               line(side, 7,
                    "SUBGROUP: SHOP_UNIT1_L 1 2 3 4 5 6 7");
               line(side, 8, "ITEM: modelx 11 2 3 4");
               setPreInt("OpenFile", 0, 77);
               setPreTag("LoadLine", 0, 6);
               setPreTag("LoadLine", 1, 7);
               setPreTag("LoadLine", 2, 8);
               setPreTag("LoadLine", 3, -1);
               setPreTag("GetModelInfo", 0, 9);
               setPreInt("GetModelInfo", 0, 1234);
               invokeClaim();
               dumpState();
           });
    script(c, {"sprintf[sink](", "state ListAddItem=512 "},
           {"asing"}, "b2 furniture init model hilang",
           [&](int side) {
               line(side, 6, "GROUP: IT_OFFICE");
               line(side, 7, "ITEM: nosuch 1 2 3 4");
               setPreInt("OpenFile", 0, 77);
               setPreTag("LoadLine", 0, 6);
               setPreTag("LoadLine", 1, 7);
               setPreTag("LoadLine", 2, -1);
               setPreTag("GetModelInfo", 0, -1);
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)", "OpenFile=2 "}, {"asing"},
           "b2 furniture init reentransi", [&](int) {
               setPreInt("OpenFile", 0, 77);
               setPreInt("OpenFile", 1, 78);
               setPreTag("LoadLine", 0, -1);
               setPreTag("LoadLine", 1, -1);
               setMutate("OpenFile", 1, 1,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "b2 furniture init mutasi curr id",
           [&](int) {
               setPreInt("OpenFile", 0, 77);
               setPreTag("LoadLine", 0, -1);
               setMutate("FurnitureGroupInit", 1, 2,
                         [](int) {
                             globI32(g_side, 1, 0, 0x1234);
                         });
               invokeClaim();
               dumpState();
           });
}

// CClouds::Init: direct-bl VolumetricCloudsInit
// (verified) jalan asli; MovingFogInit inline;
// sink TXD/texture/memset direkam.
void runCloudsInit(dt::Ctx& c, const char* mangled) {
    static const CalleeDesc callees[] = {
        {"_ZN7CClouds20VolumetricCloudsInitEv", 0x6C2808}};
    static const GDesc gd[] = {
        {"gpCloudTex", 0xCC4CD8, 16, "rev_gpCloudTex", false, 0},
        {"gpMoonMask", 0xCC4CE8, 8, "rev_gpMoonMask",
         false, 0},
        {"_ZN7CClouds13CloudRotationE", 0xCC4CF0, 4,
         "rev__ZN7CClouds13CloudRotationE", false, 0},
        {"_ZN7CClouds5ms_vcE", 0xCC4D28, 5808,
         "rev__ZN7CClouds5ms_vcE", false, 0x200},
        {"_ZN7CClouds5ms_mfE", 0xCC63D8, 1536,
         "rev__ZN7CClouds5ms_mfE", false, 0x100}};
    static const char* sinks[] = {
        "RwTextureRead", "FindTxdSlot", "PopCurrentTxd",
        "SetCurrentTxd", "PushCurrentTxd", "memset"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6C2710, nullptr, 0,
               callees, 1, gd, 5, sinks, 6, nullptr, 0,
               "b2 clouds init setup"))
        return;
    g_invokeFn = [] {
        reinterpret_cast<void (*)()>(g_claimFn[g_side])();
    };
    auto seed = [](int side) {
        setPreInt("FindTxdSlot", 0, 31);
        for (int i = 0; i < 4; ++i)
            setPreTag("RwTextureRead", i, 5 + i);
        globF32(side, 2, 0, 9.5f);
    };
    script(c,
           {"PushCurrentTxd[sink](",
            "SetCurrentTxd[sink](x0=31,x1=0,",
            "RwTextureRead[sink](x0=\"cloud1\",x1=0,",
            "RwTextureRead[sink](x0=\"lunar\",x1=\"lunarm\",",
            "state RwTextureRead=4 FindTxdSlot=1 "
            "PopCurrentTxd=1 SetCurrentTxd=1 "
            "PushCurrentTxd=1 "},
           {"asing"}, "b2 clouds init penuh", [&](int side) {
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c, {"state RwTextureRead=4 "}, {"asing"},
           "b2 clouds init texture null", [&](int side) {
               seed(side);
               for (int i = 0; i < 4; ++i)
                   setPreTag("RwTextureRead", i, -1);
               setPreInt("FindTxdSlot", 0, -1);
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)", "RwTextureRead=8 "},
           {"asing"}, "b2 clouds init reentransi",
           [&](int side) {
               seed(side);
               setMutate("PushCurrentTxd", 1, 1,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "b2 clouds init mutasi rotation", [&](int side) {
               seed(side);
               setMutate("RwTextureRead", 1, 2, [](int) {
                   globF32(g_side, 2, 0, 3.25f);
               });
               invokeClaim();
               dumpState();
           });
}

// CPlaneTrails::Render: direct-bl CPlaneTrail::
// Render (terklaim) jalan asli x3; sink Im3D/
// RenderState direkam.
void runPlaneTrails(dt::Ctx& c, const char* mangled) {
    static const CalleeDesc callees[] = {
        {"_ZN11CPlaneTrail6RenderEf", 0x6CA5E4}};
    static const GDesc gd[] = {
        {"_ZN12CPlaneTrails6aArrayE", 0xCCC01C, 768,
         "rev__ZN12CPlaneTrails6aArrayE", false, 0x300},
        {"_ZN8CWeather13CloudCoverageE", 0xD21704, 4,
         "rev__ZN8CWeather13CloudCoverageE", false, 0},
        {"_ZN8CWeather9FoggynessE", 0xD21708, 4,
         "rev__ZN8CWeather9FoggynessE", false, 0},
        {"_ZN8CWeather4RainE", 0xD21720, 4,
         "rev__ZN8CWeather4RainE", false, 0},
        {"_ZN10CTimeCycle16m_CurrentColoursE", 0xBD75C8,
         220, "rev__ZN10CTimeCycle16m_CurrentColoursE",
         false, 0},
        {"_ZN6CTimer22m_snTimeInMillisecondsE", 0xBDC558, 4,
         "rev__ZN6CTimer22m_snTimeInMillisecondsE", false, 0},
        {"TempVertexBuffer", 0xCFE6F8, 0x20000, "rev_TempVertexBuffer",
         false, 0x200},
        {"TrailIndices", 0x88E7E8, 64, "rev_TrailIndices",
         false, 0}};
    static const char* sinks[] = {
        "RwIm3DTransform", "RwRenderStateSet",
        "RwIm3DRenderIndexedPrimitive", "RwIm3DEnd"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6CA4D8, nullptr, 0,
               callees, 1, gd, 8, sinks, 4, nullptr, 0,
               "b2 planetrails setup"))
        return;
    g_invokeFn = [] {
        reinterpret_cast<void (*)()>(g_claimFn[g_side])();
    };
    auto seed = [](int side) {
        globF32(side, 1, 0, 0.2f);
        globF32(side, 2, 0, 0.1f);
        globF32(side, 3, 0, 0.0f);
        // Sky bottom RGB uint16 di colours: isi
        // beberapa slot awal agar limit > 0.
        for (int off = 0; off < 0x40; off += 2)
            *reinterpret_cast<uint16_t*>(glob(side, 4) + off) =
                200;
        globI32(side, 5, 0, 100000);
        setPreBool("RwIm3DTransform", 0, 1);
        setPreBool("RwIm3DTransform", 1, 1);
        setPreBool("RwIm3DTransform", 2, 1);
    };
    script(c, {"state "}, {"RwIm3DTransform[sink]"},
           "b2 planetrails alpha nol", [&](int side) {
               seed(side);
               globF32(side, 1, 0, 1.0f);
               globF32(side, 2, 0, 1.0f);
               invokeClaim();
               dumpState();
           });
    script(c, {"state "}, {"asing"},
           "b2 planetrails render trails kosong",
           [&](int side) {
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)"}, {"asing"},
           "b2 planetrails reentransi", [&](int side) {
               seed(side);
               // Mutasi di RenderStateSet bila ada,
               // selain itu script tetap membedakan
               // lewat state; reentransi dipicu sink
               // pertama yang muncul.
               setMutate("RwRenderStateSet", 1, 1,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "b2 planetrails mutasi cuaca", [&](int side) {
               seed(side);
               setMutate("RwIm3DTransform", 1, 2, [](int) {
                   globF32(g_side, 1, 0, 0.9f);
               });
               invokeClaim();
               dumpState();
           });
}

// SetupBackBufferVertex: direct-bl ImmediateMode-
// FilterStuffInitialize + HeatHazeFXInit
// (terklaim) jalan asli; sink raster/rand/log.
void runSetupBackBuffer(dt::Ctx& c, const char* mangled) {
    static const CalleeDesc callees[] = {
        {"_ZN12CPostEffects34ImmediateModeFilterStuff"
         "InitializeEv",
         0x6D6A3C},
        {"_ZN12CPostEffects14HeatHazeFXInitEv", 0x6D6BC8}};
    static const GDesc gd[] = {
        {"_ZN12CPostEffects18pRasterFrontBufferE", 0xCEA718,
         8, "rev__ZN12CPostEffects18pRasterFrontBufferE",
         false, 0},
        {"RsGlobal", 0xC9B320, 80, "rev_RsGlobal", false, 0},
        {"Scene", 0xC9B370, 16, "rev_Scene", false, 0},
        {"_ZN12CPostEffects6ms_imfE", 0xCEA540, 352,
         "rev__ZN12CPostEffects6ms_imfE", false, 0},
        {"_ZN12CPostEffects16m_HeatHazeFXTypeE", 0xCEA6C0,
         4, "rev__ZN12CPostEffects16m_HeatHazeFXTypeE",
         false, 0},
        {"_ZN12CPostEffects20m_HeatHazeFXTypeLastE",
         0x88EBC4, 4,
         "rev__ZN12CPostEffects20m_HeatHazeFXTypeLastE",
         false, 0},
        {"_ZN12CPostEffects21m_HeatHazeFXIntensityE",
         0x88EBC8, 4,
         "rev__ZN12CPostEffects21m_HeatHazeFXIntensityE",
         false, 0},
        {"_ZN12CPostEffects23m_HeatHazeFXRandomShiftE",
         0xCEA6C4, 4,
         "rev__ZN12CPostEffects23m_HeatHazeFXRandomShiftE",
         false, 0},
        {"_ZN12CPostEffects20m_HeatHazeFXSpeedMinE",
         0x88EBCC, 4,
         "rev__ZN12CPostEffects20m_HeatHazeFXSpeedMinE",
         false, 0},
        {"_ZN12CPostEffects20m_HeatHazeFXSpeedMaxE",
         0x88EBD0, 4,
         "rev__ZN12CPostEffects20m_HeatHazeFXSpeedMaxE",
         false, 0},
        {"_ZN12CPostEffects21m_HeatHazeFXScanSizeXE",
         0xCEA6C8, 4,
         "rev__ZN12CPostEffects21m_HeatHazeFXScanSizeXE",
         false, 0},
        {"_ZN12CPostEffects21m_HeatHazeFXScanSizeYE",
         0xCEA6CC, 4,
         "rev__ZN12CPostEffects21m_HeatHazeFXScanSizeYE",
         false, 0},
        {"_ZN12CPostEffects23m_HeatHazeFXRenderSizeXE",
         0xCEA6D0, 4,
         "rev__ZN12CPostEffects23m_HeatHazeFXRenderSizeXE",
         false, 0},
        {"_ZN12CPostEffects23m_HeatHazeFXRenderSizeYE",
         0xCEA6D4, 4,
         "rev__ZN12CPostEffects23m_HeatHazeFXRenderSizeYE",
         false, 0},
        {"_ZL9pe_vertex", 0xCEA720, 112,
         "rev__ZN12_GLOBAL__N_19pe_vertexE", true, 0},
        {"_ZL3hpX", 0xCEA7C0, 720,
         "rev__ZN12_GLOBAL__N_13hpXE", true, 0x40},
        {"_ZL3hpY", 0xCEAA90, 720,
         "rev__ZN12_GLOBAL__N_13hpYE", true, 0x40},
        {"_ZL3hpS", 0xCEAD60, 720,
         "rev__ZN12_GLOBAL__N_13hpSE", true, 0x40}};
    static const char* sinks[] = {
        "RwRasterCreate", "RwRasterDestroy",
        "RwIm2DGetNearScreenZ", "ldexpf", "logf", "rand"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6D68E8, nullptr, 0,
               callees, 2, gd, 18, sinks, 6, nullptr, 0,
               "b2 setupbackbuffer setup"))
        return;
    g_invokeFn = [] {
        reinterpret_cast<void (*)()>(g_claimFn[g_side])();
    };
    auto seed = [](int side) {
        // Scene+8 camera F2, camera raster +0x80 F3,
        // nearClip +0xA8; raster w/h/depth.
        globPtr(side, 2, 8, 2);
        fabPtr(side, 2, 0x80, 3);
        fabF32(side, 2, 0xA8, 0.5f);
        fabI32(side, 3, 0x18, 640);
        fabI32(side, 3, 0x1C, 448);
        fabI32(side, 3, 0x20, 32);
        globI32(side, 1, 8, 640);
        globI32(side, 1, 0xC, 448);
        setPreFloat("RwIm2DGetNearScreenZ", 0, 0.25f);
        for (int i = 0; i < 8; ++i)
            setPreInt("rand", i, 0x4000 + i * 977);
    };
    script(c,
           {"RwRasterCreate[sink](x0=64,x1=64,",
            "state RwRasterCreate=1 "},
           {"asing"}, "b2 setupbackbuffer buat raster",
           [&](int side) {
               seed(side);
               // Raster hasil create F4 64x64.
               fabI32(side, 4, 0x18, 64);
               fabI32(side, 4, 0x1C, 64);
               setPreTag("RwRasterCreate", 0, 4);
               globI32(side, 4, 0, 1); // HeatHaze type
               globI32(side, 5, 0, 0); // last
               invokeClaim();
               dumpState();
           });
    script(c, {"state "}, {"RwRasterCreate[sink]", "asing"},
           "b2 setupbackbuffer raster sudah 64",
           [&](int side) {
               seed(side);
               globPtr(side, 0, 0, 4);
               fabI32(side, 4, 0x18, 64);
               fabI32(side, 4, 0x1C, 64);
               globI32(side, 4, 0, 2);
               globI32(side, 5, 0, 2); // type sama: skip
               invokeClaim();
               dumpState();
           });
    script(c,
           {"RwRasterDestroy[sink](x0=F4+0x0,",
            "RwRasterDestroy[sink](x0=0,",
            "state RwRasterCreate=1 RwRasterDestroy=2 "},
           {"asing"}, "b2 setupbackbuffer create gagal",
           [&](int side) {
               seed(side);
               globPtr(side, 0, 0, 4);
               fabI32(side, 4, 0x18, 32);
               fabI32(side, 4, 0x1C, 32);
               setPreTag("RwRasterCreate", 0, -1);
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)"}, {"asing"},
           "b2 setupbackbuffer reentransi", [&](int side) {
               seed(side);
               globPtr(side, 0, 0, 4);
               fabI32(side, 4, 0x18, 64);
               fabI32(side, 4, 0x1C, 64);
               globI32(side, 4, 0, 2);
               globI32(side, 5, 0, 2);
               setMutate("RwIm2DGetNearScreenZ", 1, 1,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "b2 setupbackbuffer mutasi type", [&](int side) {
               seed(side);
               globPtr(side, 0, 0, 4);
               fabI32(side, 4, 0x18, 64);
               fabI32(side, 4, 0x1C, 64);
               globI32(side, 4, 0, 0);
               globI32(side, 5, 0, 0);
               setMutate("RwIm2DGetNearScreenZ", 1, 2,
                         [](int) {
                             globI32(g_side, 4, 0, 3);
                         });
               invokeClaim();
               dumpState();
           });
}

// CSpecialFX::Init: direct-bl C3dMarkers::Init
// (terklaim batch1) jalan asli; sink closure
// direkam; virtual CreateInstance fabrikasi.
void runSpecialFXInit(dt::Ctx& c, const char* mangled) {
    static const CalleeDesc callees[] = {
        {"_ZN10C3dMarkers4InitEv", 0x6E41DC}};
    static const GDesc gd[] = {
        {"_ZN13CBulletTraces7aTracesE", 0xCFA500, 704,
         "rev__ZN13CBulletTraces7aTracesE", false, 0x100},
        {"_ZN10C3dMarkers16ms_user3dMarkersE", 0xCFE428,
         140, "rev__ZN10C3dMarkers16ms_user3dMarkersE",
         false, 0},
        {"_ZN10C3dMarkers18ms_directionArrowsE", 0xCFE4B8,
         240, "rev__ZN10C3dMarkers18ms_directionArrowsE",
         false, 0},
        {"_ZN18CMotionBlurStreaks8aStreaksE", 0xCFA7C0,
         352, "rev__ZN18CMotionBlurStreaks8aStreaksE",
         false, 0x100},
        {"_ZN13CBrightLights15NumBrightLightsE", 0xCFA920,
         4, "rev__ZN13CBrightLights15NumBrightLightsE",
         false, 0},
        {"_ZN11CShinyTexts13NumShinyTextsE", 0xCFB024, 4,
         "rev__ZN11CShinyTexts13NumShinyTextsE", false, 0},
        {"_ZN10C3dMarkers14m_aMarkerArrayE", 0xCFBB60,
         5888, "rev__ZN10C3dMarkers14m_aMarkerArrayE",
         false, 0x200},
        {"_ZN10C3dMarkers15m_pRpClumpArrayE", 0xCFBB28, 56,
         "rev__ZN10C3dMarkers15m_pRpClumpArrayE", false, 0},
        {"_ZN10C3dMarkers16NumActiveMarkersE", 0xCFD260, 4,
         "rev__ZN10C3dMarkers16NumActiveMarkersE", false, 0},
        {"_ZN10C3dMarkers14m_angleDiamondE", 0xCFD268, 4,
         "rev__ZN10C3dMarkers14m_angleDiamondE", false, 0},
        {"_ZN12CCheckpoints15m_aCheckPtArrayE", 0xCFD270,
         1792, "rev__ZN12CCheckpoints15m_aCheckPtArrayE",
         false, 0x200},
        {"_ZN12CCheckpoints13NumActiveCPtsE", 0xCFD970, 4,
         "rev__ZN12CCheckpoints13NumActiveCPtsE", false, 0},
        {"_ZN9CLightFxs15m_aLightFxArrayE", 0xCFD974, 1028,
         "rev__ZN9CLightFxs15m_aLightFxArrayE", true,
         0x100},
        {"_ZN10CSpecialFX9bVideoCamE", 0xCFE380, 1,
         "rev__ZN10CSpecialFX9bVideoCamE", false, 0},
        {"_ZN10CSpecialFX8bLiftCamE", 0xCFE381, 1,
         "rev__ZN10CSpecialFX8bLiftCamE", false, 0},
        {"_ZN10CSpecialFX14SnapShotFramesE", 0xCFE384, 4,
         "rev__ZN10CSpecialFX14SnapShotFramesE", false, 0},
        {"_ZN10CSpecialFX15bSnapShotActiveE", 0xCFE388, 1,
         "rev__ZN10CSpecialFX15bSnapShotActiveE", false, 0},
        {"gpFinishFlagTex", 0xCFE420, 8, "rev_gpFinishFlagTex",
         false, 0},
        {"_ZN8CMirrors12TypeOfMirrorE", 0xCFE670, 4,
         "rev__ZN8CMirrors12TypeOfMirrorE", false, 0},
        {"_ZN8CMirrors11MirrorFlagsE", 0xCFE674, 4,
         "rev__ZN8CMirrors11MirrorFlagsE", false, 0},
        {"_ZL14StreakVertices", 0xCFE38C, 144,
         "rev__ZL14StreakVertices", true, 0},
        {"_ZL15StreakIndexList", 0xCFE5B0, 24,
         "rev__ZL15StreakIndexList", true,
         0}};
    static const char* sinks[] = {
        "RpClumpCreate", "RwTextureRead", "RpClumpAddAtomic",
        "RwFrameSetIdentity", "GetModelInfo", "RequestModel",
        "LoadAllRequestedModels", "AddRef", "ChangeDir",
        "FindTxdSlot", "PopCurrentTxd", "SetCurrentTxd",
        "PushCurrentTxd"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6E3F64, nullptr, 0,
               callees, 1, gd, 22, sinks, 13, nullptr, 0,
               "b2 specialfx init setup"))
        return;
    g_invokeFn = [] {
        reinterpret_cast<void (*)()>(g_claimFn[g_side])();
    };
    auto seed = [](int side) {
        for (int i = 0; i < 7; ++i)
            globPtr(side, 7, i * 8, 10);
        setPreInt("FindTxdSlot", 0, 31);
        setPreInt("FindTxdSlot", 1, 32);
        for (int i = 0; i < 3; ++i) {
            setPreTag("GetModelInfo", i, 5);
            setPreInt("GetModelInfo", i, 100 + i);
            setPreTag("RpClumpCreate", i, 8 + i);
        }
        fabPtr(side, 6, 8, 7); // atomic frame fabrikasi
        setPreTag("RwTextureRead", 0, 11);
    };
    script(c,
           {"RwTextureRead[sink](x0=\"finishFlag\",x1=0,",
            "state "},
           {"asing"}, "b2 specialfx init penuh",
           [&](int side) {
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c, {"state "},
           {"RwTextureRead[sink]", "asing"},
           "b2 specialfx init finishflag sudah ada",
           [&](int side) {
               seed(side);
               globPtr(side, 17, 0, 11);
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)"}, {"asing"},
           "b2 specialfx init reentransi", [&](int side) {
               seed(side);
               setMutate("FindTxdSlot", 1, 1,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "b2 specialfx init mutasi finishflag",
           [&](int side) {
               seed(side);
               setMutate("PushCurrentTxd", 1, 2, [](int) {
                   globPtr(g_side, 17, 0, 11);
               });
               invokeClaim();
               dumpState();
           });
}

// DoSunAndMoon: direct-bl RegisterCorona
// (verified) jalan asli; sink CalcScreenCoors/
// CanSeeOutSide + closure RegisterCorona direkam.
void runDoSunAndMoon(dt::Ctx& c, const char* mangled) {
    static const CalleeDesc callees[] = {
        {"_ZN8CCoronas14RegisterCoronaEyP7CEntityhhhhRK7"
         "CVectorffP9RwTexturehhhhfbfbfbb",
         0x6C71D0}};
    static const GDesc gd[] = {
        {"TheCamera", 0xBBA8D0, 0x200, "rev_TheCamera",
         false, 0},
        {"_ZN10CTimeCycle13m_VectorToSunE", 0xBDC2D4, 192,
         "rev__ZN10CTimeCycle13m_VectorToSunE", false, 0},
        {"_ZN10CTimeCycle20m_CurrentStoredValueE", 0xBDC2D0,
         4, "rev__ZN10CTimeCycle20m_CurrentStoredValueE",
         false, 0},
        {"_ZN10CTimeCycle16m_CurrentColoursE", 0xBD75C8,
         220, "rev__ZN10CTimeCycle16m_CurrentColoursE",
         false, 0},
        {"_ZN5CDraw12ms_fFarClipZE", 0xCC7EF8, 4,
         "rev__ZN5CDraw12ms_fFarClipZE", false, 0},
        {"_ZN5CGame8currAreaE", 0xBC2418, 4,
         "rev__ZN5CGame8currAreaE", false, 0},
        {"gpCoronaTexture", 0xCC6A18, 80,
         "rev_gpCoronaTexture", false, 0},
        {"_ZN8CCoronas10NumCoronasE", 0xCC6A78, 4,
         "rev__ZN8CCoronas10NumCoronasE", false, 0},
        {"_ZN8CCoronas8aCoronasE", 0xCC6A80, 5120,
         "rev__ZN8CCoronas8aCoronasE", false, 0x200},
        {"_ZN8CCoronas10SunScreenXE", 0xCC6A68, 4,
         "rev__ZN8CCoronas10SunScreenXE", false, 0},
        {"_ZN8CCoronas10SunScreenYE", 0xCC6A6C, 4,
         "rev__ZN8CCoronas10SunScreenYE", false, 0}};
    static const char* sinks[] = {
        "AllocateMatrix", "CanSeeOutSideFromCurrArea",
        "RegisterReference", "CalcScreenCoors",
        "UpdateMatrix", "MatrixMulVector"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6C75E4, nullptr, 0,
               callees, 1, gd, 11, sinks, 6, nullptr, 0,
               "b2 dosunandmoon setup"))
        return;
    g_invokeFn = [] {
        reinterpret_cast<void (*)()>(g_claimFn[g_side])();
    };
    auto seed = [](int side) {
        // CamPos: TheCamera+8 simple transform.
        Vec cam{100.0f, 200.0f, 50.0f};
        std::memcpy(glob(side, 0) + 8, &cam, sizeof cam);
        Vec sun{0.5f, 0.25f, 0.5f};
        std::memcpy(glob(side, 1), &sun, sizeof sun);
        globI32(side, 2, 0, 0);
        for (int off = 0x30; off < 0x40; off += 2)
            *reinterpret_cast<uint16_t*>(glob(side, 3) + off) =
                180;
        *reinterpret_cast<float*>(glob(side, 3) + 0x3C) =
            10.0f;
        globF32(side, 4, 0, 1000.0f);
        globI32(side, 5, 0, 0);
        globPtr(side, 6, 0, 5);
        setPreBool("CanSeeOutSideFromCurrArea", 0, 1);
        setPreBool("CalcScreenCoors", 0, 1);
        setPreVec("CalcScreenCoors", 0, {320.0f, 240.0f, 1.0f});
        setPreFloat("CalcScreenCoors", 0, 2.0f);
    };
    script(c, {"CalcScreenCoors[sink](", "state "}, {"asing"},
           "b2 dosunandmoon siang area0", [&](int side) {
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c, {"state "}, {"CalcScreenCoors[sink]", "asing"},
           "b2 dosunandmoon tidak bisa lihat luar",
           [&](int side) {
               seed(side);
               setPreBool("CanSeeOutSideFromCurrArea", 0, 0);
               invokeClaim();
               dumpState();
           });
    script(c, {"CalcScreenCoors[sink](", "state "}, {"asing"},
           "b2 dosunandmoon matahari bawah calc gagal",
           [&](int side) {
               seed(side);
               Vec sun{0.5f, 0.25f, -0.5f};
               std::memcpy(glob(side, 1), &sun, sizeof sun);
               setPreBool("CalcScreenCoors", 0, 0);
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)", "CalcScreenCoors=2 "},
           {"asing"}, "b2 dosunandmoon reentransi",
           [&](int side) {
               seed(side);
               setPreBool("CanSeeOutSideFromCurrArea", 1, 1);
               setPreBool("CalcScreenCoors", 1, 1);
               setMutate("CanSeeOutSideFromCurrArea", 1, 1,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "b2 dosunandmoon mutasi currArea",
           [&](int side) {
               seed(side);
               setMutate("CanSeeOutSideFromCurrArea", 1, 2,
                         [](int) {
                             globI32(g_side, 5, 0, 3);
                         });
               invokeClaim();
               dumpState();
           });
}

// FindClosestInteriorInfo: daun PLT IsPtInside.
void runFindClosest(dt::Ctx& c, const char* mangled) {
    static const char* sinks[] = {"IsPtInside"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x530F30, nullptr, 0,
               nullptr, 0, nullptr, 0, sinks, 1, nullptr, 0,
               "b2 findclosest setup"))
        return;
    int atype = -1;
    Vec pos{10.0f, 20.0f, 30.0f};
    float maxDist = 100.0f;
    g_invokeFn = [&] {
        // Out-param di fabrikasi F8/F9/F10.
        int r = reinterpret_cast<int (*)(void*, int, Vec,
                                         float, void*, void*,
                                         void*)>(
            g_claimFn[g_side])(fab(g_side, 1), atype, pos,
                               maxDist, fab(g_side, 8),
                               fab(g_side, 9), fab(g_side, 10));
        logRetInt(r);
        out("outinfo=" +
            ptrTag(*reinterpret_cast<void**>(fab(g_side, 8))));
        out("outinterior=" +
            ptrTag(*reinterpret_cast<void**>(fab(g_side, 9))));
        out("outdist=" +
            fhex(*reinterpret_cast<float*>(fab(g_side, 10))));
    };
    auto seed = [](int side) {
        // Dua interior F2/F3 di m_pInteriors +0x20;
        // m_numInteriorInfos +0x435, infos +0x5B8
        // stride 0x28 (Interior.h). Fab 0x800 cukup
        // untuk 2 info pertama.
        fabPtr(side, 1, 0x20, 2);
        fabPtr(side, 1, 0x28, 3);
        for (int f : {2, 3}) {
            fab(side, f)[0x435] = 2;
            // info0 type 5 pos dekat, info1 type 6 jauh
            fab(side, f)[0x5B8] = 5;
            fabVec(side, f, 0x5B8 + 4, {11.0f, 20.0f, 30.0f});
            fab(side, f)[0x5B8 + 0x28] = 6;
            fabVec(side, f, 0x5B8 + 0x28 + 4,
                   {50.0f, 20.0f, 30.0f});
        }
        // Interior kedua lebih dekat lagi.
        fabVec(side, 3, 0x5B8 + 4, {10.5f, 20.0f, 30.0f});
    };
    script(c,
           {"state IsPtInside=2 ", "ret=1", "outinterior=F3+0x0"},
           {"asing"}, "b2 findclosest type bebas",
           [&](int side) {
               atype = -1;
               pos = {10.0f, 20.0f, 30.0f};
               maxDist = 100.0f;
               seed(side);
               setPreBool("IsPtInside", 0, 1);
               setPreBool("IsPtInside", 1, 1);
               invokeClaim();
               dumpState();
           });
    script(c, {"ret=0", "state IsPtInside=2 "}, {"asing"},
           "b2 findclosest type tidak cocok",
           [&](int side) {
               atype = 9;
               pos = {10.0f, 20.0f, 30.0f};
               maxDist = 100.0f;
               seed(side);
               setPreBool("IsPtInside", 0, 1);
               setPreBool("IsPtInside", 1, 1);
               invokeClaim();
               dumpState();
           });
    script(c, {"ret=0", "state IsPtInside=2 "}, {"asing"},
           "b2 findclosest di luar interior",
           [&](int side) {
               atype = -1;
               pos = {10.0f, 20.0f, 30.0f};
               maxDist = 100.0f;
               seed(side);
               setPreBool("IsPtInside", 0, 0);
               setPreBool("IsPtInside", 1, 0);
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)", "IsPtInside=4 "}, {"asing"},
           "b2 findclosest reentransi", [&](int side) {
               atype = -1;
               pos = {10.0f, 20.0f, 30.0f};
               maxDist = 100.0f;
               seed(side);
               for (int i = 0; i < 4; ++i)
                   setPreBool("IsPtInside", i, 1);
               setMutate("IsPtInside", 1, 1,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "b2 findclosest mutasi info", [&](int side) {
               atype = 6;
               pos = {10.0f, 20.0f, 30.0f};
               maxDist = 100.0f;
               seed(side);
               setPreBool("IsPtInside", 0, 1);
               setPreBool("IsPtInside", 1, 1);
               setMutate("IsPtInside", 1, 2, [](int) {
                   fabVec(g_side, 2, 0x5B8 + 0x28 + 4,
                          {10.1f, 20.0f, 30.0f});
               });
               invokeClaim();
               dumpState();
           });
}

// AddMarker: daun PLT; callback MarkerAtomicCB
// literal dipanggil perekam sekali (fabrikasi),
// CMatrix SetUnity/Attach sink direkam.
void runAddMarker(dt::Ctx& c, const char* mangled) {
    static const GDesc gd[] = {
        {"_ZN10C3dMarkers15m_pRpClumpArrayE", 0xCFBB28, 56,
         "rev__ZN10C3dMarkers15m_pRpClumpArrayE", false, 0},
        {"_ZN6CTimer22m_snTimeInMillisecondsE", 0xBDC558, 4,
         "rev__ZN6CTimer22m_snTimeInMillisecondsE", false, 0}};
    static const char* sinks[] = {
        "RpAtomicClone", "RwFrameCreate", "RpAtomicSetFrame",
        "RpClumpForAllAtomics", "SetAtomicRenderCallback",
        "CMatrixAttach", "CMatrixSetUnity"};
    static const char* cbs[] = {"_Z14MarkerAtomicCBP8RpAtomicPv"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6E72E0, nullptr, 0,
               nullptr, 0, gd, 2, sinks, 7, cbs, 1,
               "b2 addmarker setup"))
        return;
    int type = 3;
    g_invokeFn = [&] {
        int r = reinterpret_cast<int (*)(void*, uint64_t,
                                         uint16_t, float,
                                         uint8_t, uint8_t,
                                         uint8_t, uint8_t,
                                         uint16_t, float,
                                         int16_t)>(
            g_claimFn[g_side])(fab(g_side, 1), 0x1122334455ull,
                               (uint16_t)type, 2.5f, 10, 20,
                               30, 40, 1000, 0.25f, -5);
        logRetInt(r);
    };
    auto seed = [](int side) {
        for (int i = 0; i < 7; ++i)
            globPtr(side, 0, i * 8, 5);
        globI32(side, 1, 0, 777000);
        // Atomic hasil clone F6: frame +8 F7,
        // geometry +0x30 F8; geometry flags +0x10,
        // material list +0x28 -> F9[0]=F10.
        fabPtr(side, 6, 8, 7);
        fabPtr(side, 6, 0x30, 8);
        fabPtr(side, 8, 0x28, 9);
        fabPtr(side, 9, 0, 10);
        setPreTag("RpAtomicClone", 0, 6);
        setPreTag("RwFrameCreate", 0, 7);
    };
    script(c,
           {"RpClumpForAllAtomics[sink](x0=F5+0x0,x1=CB0,",
            "RpAtomicClone[sink](x0=F19+0x0,",
            "state RpAtomicClone=1 RwFrameCreate=1 "},
           {"asing"}, "b2 addmarker type3", [&](int side) {
               type = 3;
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c, {"state RpClumpForAllAtomics=1 "}, {"asing"},
           "b2 addmarker type2 tanpa callback",
           [&](int side) {
               type = 2;
               seed(side);
               g_invokeCallback = 0;
               setPreTag("RpAtomicClone", 0, 6);
               invokeClaim();
               dumpState();
           });
    script(c, {"state RpClumpForAllAtomics=1 "}, {"asing"},
           "b2 addmarker type5", [&](int side) {
               type = 5;
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)", "RpAtomicClone=2 "},
           {"asing"}, "b2 addmarker reentransi",
           [&](int side) {
               type = 3;
               seed(side);
               setPreTag("RpAtomicClone", 1, 6);
               setPreTag("RwFrameCreate", 1, 7);
               setMutate("RpClumpForAllAtomics", 1, 1,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "b2 addmarker mutasi clump", [&](int side) {
               type = 3;
               seed(side);
               setMutate("RpClumpForAllAtomics", 1, 2,
                         [](int) {
                             globPtr(g_side, 0, 0, 11);
                         });
               invokeClaim();
               dumpState();
           });
}

// RenderReflBuffer: daun PLT.
void runRenderRefl(dt::Ctx& c, const char* mangled) {
    static const GDesc gd[] = {
        {"RwEngineInstance", 0x89A358, 8,
         "rev_RwEngineInstance", false, 0},
        {"_ZN14MobileSettings8settingsE", 0x8BEB38, 0x140,
         "rev__ZN14MobileSettings8settingsE", false, 0},
        {"_ZN8CMirrors10reflBufferE", 0xCFE650, 16,
         "rev__ZN8CMirrors10reflBufferE", false, 0}};
    static const char* sinks[] = {
        "Im2DRenderQuad", "RwRenderStateSet",
        "RwIm2DGetNearScreenZ"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6E95F4, nullptr, 0,
               nullptr, 0, gd, 3, sinks, 3, nullptr, 0,
               "b2 renderrefl setup"))
        return;
    int arg = 0;
    g_invokeFn = [&] {
        reinterpret_cast<void (*)(int)>(g_claimFn[g_side])(arg);
    };
    auto seed = [](int side) {
        // **RwEngineInstance = camera F2; frameBuffer
        // +0x80 F3 w/h; nearPlane +0xA8.
        globPtr(side, 0, 0, 5);
        fabPtr(side, 5, 0, 2);
        fabPtr(side, 2, 0x80, 3);
        fabI32(side, 3, 0x18, 640);
        fabI32(side, 3, 0x1C, 448);
        fabF32(side, 2, 0xA8, 0.5f);
        globPtr(side, 2, 0, 4);
        globI32(side, 1, 7 * 0x28 + 0x10, 3);
        setPreFloat("RwIm2DGetNearScreenZ", 0, 0.25f);
    };
    script(c,
           {"Im2DRenderQuad[sink](", "state RwRenderStateSet=6 "
            "RwIm2DGetNearScreenZ=1 Im2DRenderQuad=1 "},
           {"asing"}, "b2 renderrefl arg0", [&](int side) {
               arg = 0;
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c, {"Im2DRenderQuad[sink]("}, {"asing"},
           "b2 renderrefl arg1 degenerate", [&](int side) {
               arg = 1;
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c, {"state "}, {"Im2DRenderQuad[sink]", "asing"},
           "b2 renderrefl setting rendah", [&](int side) {
               arg = 0;
               seed(side);
               globI32(side, 1, 7 * 0x28 + 0x10, 1);
               invokeClaim();
               dumpState();
           });
    script(c, {"state "}, {"Im2DRenderQuad[sink]", "asing"},
           "b2 renderrefl buffer null", [&](int side) {
               arg = 0;
               seed(side);
               globPtr(side, 2, 0, -1);
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)", "Im2DRenderQuad=2 "},
           {"asing"}, "b2 renderrefl reentransi",
           [&](int side) {
               arg = 0;
               seed(side);
               setPreFloat("RwIm2DGetNearScreenZ", 1, 0.25f);
               setMutate("RwRenderStateSet", 1, 1,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "b2 renderrefl mutasi setting", [&](int side) {
               arg = 0;
               seed(side);
               setMutate("RwRenderStateSet", 1, 2, [](int) {
                   globI32(g_side, 1, 7 * 0x28 + 0x10, 2);
               });
               invokeClaim();
               dumpState();
           });
}

// CreateBuffer: daun PLT.
void runCreateBuffer(dt::Ctx& c, const char* mangled) {
    static const GDesc gd[] = {
        {"Scene", 0xC9B370, 16, "rev_Scene", false, 0},
        {"_ZN14MobileSettings8settingsE", 0x8BEB38, 0x140,
         "rev__ZN14MobileSettings8settingsE", false, 0},
        {"_ZN8CMirrors10reflBufferE", 0xCFE650, 16,
         "rev__ZN8CMirrors10reflBufferE", false, 0},
        {"_ZN8CMirrors7pBufferE", 0xCFE640, 8,
         "rev__ZN8CMirrors7pBufferE", false, 0},
        {"_ZN8CMirrors8pZBufferE", 0xCFE648, 8,
         "rev__ZN8CMirrors8pZBufferE", false, 0},
        {"g_fx", 0xA062A8, 8, "rev_g_fx", false, 0}};
    static const char* sinks[] = {
        "RwRasterCreate", "RwRasterDestroy", "GetFxQuality"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6E8E6C, nullptr, 0,
               nullptr, 0, gd, 6, sinks, 3, nullptr, 0,
               "b2 createbuffer setup"))
        return;
    g_invokeFn = [] {
        reinterpret_cast<void (*)()>(g_claimFn[g_side])();
    };
    auto seed = [](int side) {
        globPtr(side, 0, 8, 2);   // Scene.camera
        fabPtr(side, 2, 0x80, 3); // frameBuffer
        fabI32(side, 3, 0x20, 32); // depth
        globI32(side, 1, 7 * 0x28 + 0x10, 3);
        setPreInt("GetFxQuality", 0, 2);
    };
    script(c,
           {"RwRasterCreate[sink](x0=1024,x1=512,x2=32,x3=5,",
            "RwRasterCreate[sink](x0=512,x1=512,x2=32,x3=5,",
            "state RwRasterCreate=4 GetFxQuality=1 "},
           {"asing"}, "b2 createbuffer kualitas tinggi",
           [&](int side) {
               seed(side);
               for (int i = 0; i < 4; ++i)
                   setPreTag("RwRasterCreate", i, 6 + i);
               invokeClaim();
               dumpState();
           });
    script(c,
           {"RwRasterCreate[sink](x0=512,x1=256,x2=32,x3=5,",
            "state RwRasterCreate=2 "},
           {"asing"}, "b2 createbuffer fallback setting0",
           [&](int side) {
               seed(side);
               setPreInt("GetFxQuality", 0, 0);
               globI32(side, 1, 7 * 0x28 + 0x10, 0);
               setPreTag("RwRasterCreate", 0, 6);
               setPreTag("RwRasterCreate", 1, 7);
               invokeClaim();
               dumpState();
           });
    script(c,
           {"RwRasterDestroy[sink](", "state RwRasterDestroy=2 "},
           {"asing"}, "b2 createbuffer setting0 hapus refl",
           [&](int side) {
               seed(side);
               globPtr(side, 3, 0, 6); // pBuffer ada
               globPtr(side, 2, 0, 7);
               globPtr(side, 2, 8, 8);
               globI32(side, 1, 7 * 0x28 + 0x10, 0);
               invokeClaim();
               dumpState();
           });
    script(c, {"state "}, {"RwRasterCreate[sink]", "asing"},
           "b2 createbuffer refl sudah pas",
           [&](int side) {
               seed(side);
               globPtr(side, 3, 0, 6);
               globPtr(side, 2, 0, 7);
               globPtr(side, 2, 8, 8);
               fabI32(side, 7, 0x1C, 512); // height
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)"}, {"asing"},
           "b2 createbuffer reentransi", [&](int side) {
               seed(side);
               globPtr(side, 3, 0, 6);
               globPtr(side, 2, 0, 7);
               globPtr(side, 2, 8, 8);
               fabI32(side, 7, 0x1C, 512);
               setMutate("GetFxQuality", 1, 1,
                         [](int) { invokeClaim(); });
               // GetFxQuality hanya dipanggil bila
               // pBuffer null; pakai script pBuffer null:
               globPtr(side, 3, 0, -1);
               for (int i = 0; i < 8; ++i)
                   setPreTag("RwRasterCreate", i, 6 + (i % 4));
               setPreInt("GetFxQuality", 1, 2);
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "b2 createbuffer mutasi setting", [&](int side) {
               seed(side);
               for (int i = 0; i < 4; ++i)
                   setPreTag("RwRasterCreate", i, 6 + i);
               setMutate("GetFxQuality", 1, 2, [](int) {
                   globI32(g_side, 1, 7 * 0x28 + 0x10, 2);
               });
               invokeClaim();
               dumpState();
           });
}

// AddPickups: daun PLT + rand; GetTileCentre
// inline (transform sink).
void runAddPickups(dt::Ctx& c, const char* mangled) {
    static const GDesc gd[] = {
        {"MI_MONEY", 0x886214, 2, "rev_MI_MONEY", false, 0},
        {"_ZN6CTimer22m_snTimeInMillisecondsE", 0xBDC558, 4,
         "rev__ZN6CTimer22m_snTimeInMillisecondsE", false, 0},
        {"g_interiorMan", 0xC2C588, 0x5340,
         "rev_g_interiorMan", false, 0x40}};
    static const char* sinks[] = {
        "RwV3dTransformPoints", "GenerateNewOne",
        "GenerateNewOneWeaponType", "rand"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x52C2CC, nullptr, 0,
               nullptr, 0, gd, 3, sinks, 4, nullptr, 0,
               "b2 addpickups setup"))
        return;
    g_invokeFn = [] {
        reinterpret_cast<void (*)(void*)>(g_claimFn[g_side])(
            fab(g_side, 1));
    };
    auto seed = [](int side) {
        fabPtr(side, 1, 0x28, 2); // m_box
        fab(side, 2)[2] = 10;     // width
        fab(side, 2)[3] = 12;     // depth
        fab(side, 2)[4] = 4;      // height
        // m_tiles +0x90 [x][y], tile 0 lolos mask.
        globI32(side, 1, 0, 1000000);
        globI32(side, 2, 0x533C, 0);
        *reinterpret_cast<uint16_t*>(glob(side, 0)) = 1212;
    };
    script(c, {"state "}, {"rand[sink]", "asing"},
           "b2 addpickups terlalu dini", [&](int side) {
               seed(side);
               globI32(side, 1, 0, 1000);
               invokeClaim();
               dumpState();
           });
    script(c,
           {"GenerateNewOne[sink](", "state GenerateNewOne=1 "},
           {"asing", "GenerateNewOneWeaponType[sink]"},
           "b2 addpickups uang", [&](int side) {
               seed(side);
               // rand urutan: x,y,roll uang,amount.
               setPreInt("rand", 0, 0x1000);
               setPreInt("rand", 1, 0x2000);
               setPreInt("rand", 2, 0);
               setPreInt("rand", 3, 0x4000);
               invokeClaim();
               dumpState();
           });
    script(c,
           {"GenerateNewOneWeaponType[sink](",
            "state GenerateNewOneWeaponType=1 "},
           {"asing"}, "b2 addpickups senjata",
           [&](int side) {
               seed(side);
               setPreInt("rand", 0, 0x1000);
               setPreInt("rand", 1, 0x2000);
               setPreInt("rand", 2, 0x7FFFFFFF);
               setPreInt("rand", 3, 0);
               setPreInt("rand", 4, 0x4000);
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)"}, {"asing"},
           "b2 addpickups reentransi", [&](int side) {
               seed(side);
               for (int i = 0; i < 8; ++i)
                   setPreInt("rand", i, 0x1000 + i * 0x111);
               setMutate("rand", 1, 1,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "b2 addpickups mutasi tile", [&](int side) {
               seed(side);
               for (int i = 0; i < 8; ++i)
                   setPreInt("rand", i, 0x1000 + i * 0x111);
               setMutate("rand", 1, 2, [](int) {
                   for (int i = 0; i < 900; ++i)
                       fab(g_side, 1)[0x90 + i] = 9;
               });
               invokeClaim();
               dumpState();
           });
}

// CalcExitPts: daun PLT transform saja.
void runCalcExitPts(dt::Ctx& c, const char* mangled) {
    static const char* sinks[] = {"RwV3dTransformPoints"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x52BBC8, nullptr, 0,
               nullptr, 0, nullptr, 0, sinks, 1, nullptr, 0,
               "b2 calcexitpts setup"))
        return;
    g_invokeFn = [] {
        reinterpret_cast<void (*)(void*)>(g_claimFn[g_side])(
            fab(g_side, 1));
    };
    auto seed = [](int side) {
        fabPtr(side, 1, 0x28, 2);
        fab(side, 2)[2] = 10; // width
        fab(side, 2)[3] = 12; // depth
        fab(side, 2)[4] = 4;  // height
        // doors: m_door+5, lStart+6,lEnd+7,rStart+8,
        // rEnd+9,tStart+0xA,tEnd+0xB; -1 = tidak ada.
        for (int off = 5; off <= 0xB; ++off)
            fab(side, 2)[off] = (uint8_t)-1;
    };
    script(c, {"state "}, {"RwV3dTransformPoints[sink]",
                          "asing"},
           "b2 calcexitpts tanpa pintu", [&](int side) {
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c,
           {"state RwV3dTransformPoints=8 "}, {"asing"},
           "b2 calcexitpts semua pintu goto sedikit",
           [&](int side) {
               seed(side);
               fab(side, 2)[5] = 3;
               fab(side, 2)[6] = 2;
               fab(side, 2)[7] = 5;
               fab(side, 2)[8] = 4;
               fab(side, 2)[9] = 7;
               fab(side, 2)[0xA] = 1;
               fab(side, 2)[0xB] = 6;
               fab(side, 1)[0x434] = 2; // numGotoPts
               invokeClaim();
               dumpState();
           });
    script(c,
           {"state RwV3dTransformPoints=8 "}, {"asing"},
           "b2 calcexitpts goto banyak", [&](int side) {
               seed(side);
               fab(side, 2)[5] = 3;
               fab(side, 2)[6] = 2;
               fab(side, 2)[7] = 5;
               fab(side, 2)[8] = 4;
               fab(side, 2)[9] = 7;
               fab(side, 2)[0xA] = 1;
               fab(side, 2)[0xB] = 6;
               fab(side, 1)[0x434] = 6;
               // gotoPts +0x438 stride 0x10 tileX/Y.
               const int8_t pts[6][2] = {{1, 1}, {2, 2},
                                         {4, 3}, {5, 4},
                                         {7, 5}, {8, 6}};
               for (int i = 0; i < 6; ++i) {
                   fab(side, 1)[0x438 + i * 0x10] =
                       (uint8_t)pts[i][0];
                   fab(side, 1)[0x438 + i * 0x10 + 1] =
                       (uint8_t)pts[i][1];
               }
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)", "RwV3dTransformPoints=4 "},
           {"asing"}, "b2 calcexitpts reentransi",
           [&](int side) {
               seed(side);
               fab(side, 2)[5] = 3;
               setMutate("RwV3dTransformPoints", 1, 1,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "b2 calcexitpts mutasi pintu", [&](int side) {
               seed(side);
               fab(side, 2)[5] = 3;
               fab(side, 2)[6] = 2;
               fab(side, 2)[7] = 5;
               setMutate("RwV3dTransformPoints", 1, 2,
                         [](int) {
                             fab(g_side, 2)[6] = (uint8_t)-1;
                         });
               invokeClaim();
               dumpState();
           });
}

// GetBoundingBox: direct-bl FindBoundingBox
// (verified) jalan asli; sink transform/memset.
void runGetBoundingBox(dt::Ctx& c, const char* mangled) {
    static const CalleeDesc callees[] = {
        {"_ZN10Interior_c15FindBoundingBoxEiiPiS0_S0_S0_S0_",
         0x52CA1C}};
    static const GDesc gd[] = {
        {"_ZN20CPedGeometryAnalyser20ms_fPedNominalRadiusE",
         0x88C1B0, 4,
         "rev__ZN20CPedGeometryAnalyser20ms_fPedNominalRadiusE",
         false, 0}};
    static const char* sinks[] = {"RwV3dTransformPoints",
                                  "memset"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x52C724, nullptr, 0,
               callees, 1, gd, 1, sinks, 2, nullptr, 0,
               "b2 getboundingbox setup"))
        return;
    g_invokeFn = [] {
        int r = reinterpret_cast<int (*)(void*, void*, void*)>(
            g_claimFn[g_side])(fab(g_side, 1), fab(g_side, 3),
                               fab(g_side, 4));
        logRetInt(r);
    };
    auto seed = [](int side) {
        fabPtr(side, 1, 0x28, 2);
        fab(side, 2)[0] = 0;  // type shop
        fab(side, 2)[2] = 10; // width
        fab(side, 2)[3] = 12; // depth
        fab(side, 2)[4] = 4;  // height
        // FurnitureEntity tileX +0x18 tileY +0x1A.
        *reinterpret_cast<uint16_t*>(fab(side, 3) + 0x18) = 3;
        *reinterpret_cast<uint16_t*>(fab(side, 3) + 0x1A) = 4;
        globF32(side, 0, 0, 0.35f);
    };
    script(c, {"ret=0", "state "},
           {"RwV3dTransformPoints[sink]", "asing"},
           "b2 getboundingbox type ditolak", [&](int side) {
               seed(side);
               fab(side, 2)[0] = 3;
               invokeClaim();
               dumpState();
           });
    script(c,
           {"ret=1", "state RwV3dTransformPoints=4 "},
           {"asing"}, "b2 getboundingbox satu tile",
           [&](int side) {
               seed(side);
               fab(side, 1)[0x90 + 3 * 30 + 4] = 5;
               invokeClaim();
               dumpState();
           });
    script(c,
           {"ret=1", "state RwV3dTransformPoints=4 "},
           {"asing"}, "b2 getboundingbox blok tile",
           [&](int side) {
               seed(side);
               for (int x = 2; x <= 5; ++x)
                   for (int y = 3; y <= 6; ++y)
                       fab(side, 1)[0x90 + x * 30 + y] = 5;
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)", "RwV3dTransformPoints=8 "},
           {"asing"}, "b2 getboundingbox reentransi",
           [&](int side) {
               seed(side);
               fab(side, 1)[0x90 + 3 * 30 + 4] = 5;
               setMutate("RwV3dTransformPoints", 1, 1,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "b2 getboundingbox mutasi radius", [&](int side) {
               seed(side);
               fab(side, 1)[0x90 + 3 * 30 + 4] = 5;
               setMutate("memset", 1, 2, [](int) {
                   globF32(g_side, 0, 0, 0.5f);
               });
               invokeClaim();
               dumpState();
           });
}

// MovingFog_Update: direct-bl MovingFog_Create
// (verified) jalan asli; sink rand direkam.
void runMovingFogUpdate(dt::Ctx& c, const char* mangled) {
    static const CalleeDesc callees[] = {
        {"_ZN7CClouds16MovingFog_CreateEP7CVector", 0x6C5230}};
    static const GDesc gd[] = {
        {"TheCamera", 0xBBA8D0, 0x200, "rev_TheCamera",
         false, 0},
        {"_ZN14MobileSettings8settingsE", 0x8BEB38, 0x40,
         "rev__ZN14MobileSettings8settingsE", false, 0},
        {"_ZN6CTimer12ms_fTimeStepE", 0xBDC580, 4,
         "rev__ZN6CTimer12ms_fTimeStepE", false, 0},
        {"_ZN7CClouds5ms_mfE", 0xCC63D8, 1536,
         "rev__ZN7CClouds5ms_mfE", false, 0x200},
        {"_ZN8CWeather12Foggyness_SFE", 0xD2170C, 4,
         "rev__ZN8CWeather12Foggyness_SFE", false, 0}};
    static const char* sinks[] = {"rand"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6C5384, nullptr, 0,
               callees, 1, gd, 5, sinks, 1, nullptr, 0,
               "b2 movingfog update setup"))
        return;
    g_invokeFn = [] {
        reinterpret_cast<void (*)()>(g_claimFn[g_side])();
    };
    auto seed = [](int side) {
        Vec cam{100.0f, 200.0f, 50.0f};
        std::memcpy(glob(side, 0) + 8, &cam, sizeof cam);
        globI32(side, 1, 0x10, 0); // setting -> 25
        globF32(side, 2, 0, 0.5f);
        globF32(side, 4, 0, 0.8f);
        for (int i = 0; i < 64; ++i)
            setPreInt("rand", i, 0x1000 + i * 0x2AB);
    };
    script(c, {"state "}, {"rand[sink]", "asing"},
           "b2 movingfog fog nol", [&](int side) {
               seed(side);
               globF32(side, 4, 0, 0.0f);
               invokeClaim();
               dumpState();
           });
    script(c, {"state rand="}, {"asing"},
           "b2 movingfog semua slot kosong buat",
           [&](int side) {
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c, {"state "}, {"asing"},
           "b2 movingfog slot terisi dekat jauh",
           [&](int side) {
               seed(side);
               // bUsed +0, pos +0x34 stride12, fAlpha
               // +0x354, fAlphaMax +0x41C, wind +0x4E4,
               // fSpeedFactor +0x4F0.
               for (int i = 0; i < 25; ++i) {
                   glob(side, 3)[i] = 1;
                   Vec p{100.0f + i, 200.0f, 50.0f};
                   if (i == 3)
                       p = {300.0f, 200.0f, 50.0f};
                   std::memcpy(glob(side, 3) + 0x34 + i * 12,
                               &p, sizeof p);
                   globF32(side, 3, 0x354 + i * 4, 1.0f);
                   globF32(side, 3, 0x41C + i * 4, 5.0f);
                   globF32(side, 3, 0x4F0 + i * 4, 1.0f);
               }
               Vec wind{1.0f, 0.5f, 0.0f};
               std::memcpy(glob(side, 3) + 0x4E4, &wind,
                           sizeof wind);
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)"}, {"asing"},
           "b2 movingfog reentransi", [&](int side) {
               seed(side);
               for (int i = 25; i < 128; ++i)
                   setPreInt("rand", i, 0x1000 + i * 0x2AB);
               setMutate("rand", 1, 1,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "b2 movingfog mutasi foggyness", [&](int side) {
               seed(side);
               setMutate("rand", 1, 2, [](int) {
                   globF32(g_side, 4, 0, 0.0f);
               });
               invokeClaim();
               dumpState();
           });
}

// Fog: direct-bl 3 ImmediateModeRenderStates
// (terklaim) jalan asli; sink renderstate/prim/
// speed/sin/cos direkam.
void runFog(dt::Ctx& c, const char* mangled) {
    static const CalleeDesc callees[] = {
        {"_ZN12CPostEffects32ImmediateModeRenderStates"
         "ReStoreEv",
         0x6D6FC0},
        {"_ZN12CPostEffects30ImmediateModeRenderStates"
         "StoreEv",
         0x6D6EA8},
        {"_ZN12CPostEffects28ImmediateModeRenderStates"
         "SetEv",
         0x6D6F3C}};
    static const GDesc gd[] = {
        {"RsGlobal", 0xC9B320, 80, "rev_RsGlobal", false, 0},
        {"_ZN10CTimeCycle16m_CurrentColoursE", 0xBD75C8, 220,
         "rev__ZN10CTimeCycle16m_CurrentColoursE", false, 0},
        {"_ZN12CPostEffects6ms_imfE", 0xCEA540, 352,
         "rev__ZN12CPostEffects6ms_imfE", false, 0},
        {"_ZN6CTimer12ms_fTimeStepE", 0xBDC580, 4,
         "rev__ZN6CTimer12ms_fTimeStepE", false, 0},
        {"_ZN7CClouds5ms_vcE", 0xCC4D28, 5808,
         "rev__ZN7CClouds5ms_vcE", false, 0x100},
        {"gfFogRadius", 0xCEB030, 4,
         "rev__ZN12_GLOBAL__N_111gfFogRadiusE", true, 0},
        {"gfFogAngle", 0xCEB034, 4,
         "rev__ZN12_GLOBAL__N_110gfFogAngleE", true, 0},
        {"TempVertexBuffer", 0xCFE6F8, 0x20000, "rev_TempVertexBuffer",
         false, 0x200}};
    static const char* sinks[] = {
        "FindPlayerSpeed", "RwRenderStateGet",
        "RwRenderStateSet", "RwIm2DRenderPrimitive",
        "cosf", "sinf"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6D7EDC, nullptr, 0,
               callees, 3, gd, 8, sinks, 6, nullptr, 0,
               "b2 fog setup"))
        return;
    g_invokeFn = [] {
        reinterpret_cast<void (*)()>(g_claimFn[g_side])();
    };
    auto seed = [](int side) {
        globI32(side, 0, 8, 640);
        globI32(side, 0, 0xC, 448);
        for (int off = 0x2A; off <= 0x2E; off += 2)
            *reinterpret_cast<uint16_t*>(glob(side, 1) + off) =
                120;
        globF32(side, 3, 0, 1.0f);
        // cloudTex = **(ms_vc+0x1518)
        globPtr(side, 4, 0x1518, 5);
        fabPtr(side, 5, 0, 6);
        globF32(side, 5, 0, 10.0f); // radius
        globF32(side, 6, 0, 5.0f);  // angle
        setPreTag("FindPlayerSpeed", 0, 7);
        fabVec(side, 7, 0, {0.0f, 0.0f, 0.0f});
    };
    script(c,
           {"state RwIm2DRenderPrimitive=20 "
            "FindPlayerSpeed=1 "},
           {"asing"}, "b2 fog diam", [&](int side) {
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c, {"state RwIm2DRenderPrimitive=20 "}, {"asing"},
           "b2 fog bergerak radius cap", [&](int side) {
               seed(side);
               fabVec(side, 7, 0, {1.0f, 0.0f, 0.0f});
               globF32(side, 5, 0, 159.9f);
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)",
               "RwIm2DRenderPrimitive=40 "},
           {"asing"}, "b2 fog reentransi", [&](int side) {
               seed(side);
               setPreTag("FindPlayerSpeed", 1, 7);
               setMutate("FindPlayerSpeed", 1, 1,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "b2 fog mutasi radius", [&](int side) {
               seed(side);
               setMutate("FindPlayerSpeed", 1, 2, [](int) {
                   globF32(g_side, 5, 0, 100.0f);
               });
               invokeClaim();
               dumpState();
           });
}

// GeneratePanesForWindow: daun PLT; CrossProduct/
// Normalise sink matematika fabrikasi dinyatakan.
void runGeneratePanes(dt::Ctx& c, const char* mangled) {
    static const GDesc gd[] = {
        {"CentersWithTriangle", 0xCE31A0, 40,
         "rev_CentersWithTriangle", false, 0},
        {"_ZN6CGlass11aGlassPanesE", 0xCE1C88, 5400,
         "rev__ZN6CGlass11aGlassPanesE", false, 0x300},
        {"_ZN6CTimer22m_snTimeInMillisecondsE", 0xBDC558, 4,
         "rev__ZN6CTimer22m_snTimeInMillisecondsE", false, 0}};
    static const char* sinks[] = {
        "CrossProduct", "FindGroundZFor3DCoord",
        "CVectorNormalise", "rand"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6D0FB0, nullptr, 0,
               nullptr, 0, gd, 3, sinks, 4, nullptr, 0,
               "b2 generatepanes setup"))
        return;
    int type = 0, multiplier = 1, single = 0;
    float speed = 0.0f;
    g_invokeFn = [&] {
        reinterpret_cast<void (*)(uint32_t, Vec, Vec, Vec,
                                  Vec, Vec, float, int, int,
                                  int, int)>(
            g_claimFn[g_side])(
            (uint32_t)type, {10.0f, 20.0f, 30.0f},
            {0.0f, 0.0f, 2.0f}, {3.0f, 0.0f, 0.0f},
            {1.0f, 0.0f, 0.0f}, {10.0f, 20.0f, 30.0f},
            speed, 1, single, multiplier, 0);
    };
    auto seed = [](int side) {
        for (int i = 0; i < 10; ++i)
            globF32(side, 0, i * 4, 0.1f * (i + 1));
        globI32(side, 2, 0, 555000);
        setPreBool("FindGroundZFor3DCoord", 0, 1);
        setPreFloat("FindGroundZFor3DCoord", 0, 25.0f);
        for (int i = 0; i < 128; ++i)
            setPreInt("rand", i, 0x40 + i * 7);
    };
    script(c,
           {"FindGroundZFor3DCoord[sink](",
            "state CrossProduct="},
           {"asing"}, "b2 generatepanes type0", [&](int side) {
               type = 0;
               multiplier = 1;
               single = 0;
               speed = 0.0f;
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c, {"state CrossProduct="}, {"asing"},
           "b2 generatepanes type1 speed single",
           [&](int side) {
               type = 1;
               multiplier = 2;
               single = 1;
               speed = 3.0f;
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c, {"state CrossProduct=0 "}, {"asing"},
           "b2 generatepanes multiplier nol ground hilang",
           [&](int side) {
               type = 2;
               multiplier = 0;
               single = 0;
               speed = 0.0f;
               seed(side);
               setPreBool("FindGroundZFor3DCoord", 0, 0);
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)"}, {"asing"},
           "b2 generatepanes reentransi", [&](int side) {
               type = 0;
               multiplier = 1;
               single = 0;
               speed = 0.0f;
               seed(side);
               setPreBool("FindGroundZFor3DCoord", 1, 1);
               setPreFloat("FindGroundZFor3DCoord", 1, 25.0f);
               setMutate("FindGroundZFor3DCoord", 1, 1,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "b2 generatepanes mutasi pane aktif",
           [&](int side) {
               type = 0;
               multiplier = 1;
               single = 0;
               speed = 0.0f;
               seed(side);
               setMutate("FindGroundZFor3DCoord", 1, 2,
                         [](int) {
                             for (int i = 0; i < 45; ++i)
                                 glob(g_side, 1)[i * 0x78 +
                                                  0x75] = 1;
                         });
               invokeClaim();
               dumpState();
           });
}

// StoreRealTimeShadow: daun PLT.
void runStoreRTShadow(dt::Ctx& c, const char* mangled) {
    static const GDesc gd[] = {
        {"MAX_DISTANCE_PED_SHADOWS", 0xCF76E0, 4,
         "rev_MAX_DISTANCE_PED_SHADOWS", false, 0},
        {"TheCamera", 0xBBA8D0, 0x200, "rev_TheCamera",
         false, 0},
        {"_ZN10CTimeCycle13m_VectorToSunE", 0xBDC2D4, 192,
         "rev__ZN10CTimeCycle13m_VectorToSunE", false, 0},
        {"_ZN10CTimeCycle16m_CurrentColoursE", 0xBD75C8, 220,
         "rev__ZN10CTimeCycle16m_CurrentColoursE", false, 0},
        {"_ZN10CTimeCycle20m_CurrentStoredValueE", 0xBDC2D0,
         4, "rev__ZN10CTimeCycle20m_CurrentStoredValueE",
         false, 0},
        {"_ZN14MobileSettings8settingsE", 0x8BEB38, 0x140,
         "rev__ZN14MobileSettings8settingsE", false, 0},
        {"_ZN8CShadows15asShadowsStoredE", 0xCEB228, 3072,
         "rev__ZN8CShadows15asShadowsStoredE", false, 0x100},
        {"_ZN8CShadows25ShadowsStoredToBeRenderedE", 0xCEB220,
         2, "rev__ZN8CShadows25ShadowsStoredToBeRenderedE",
         false, 0}};
    static const char* sinks[] = {
        "FindPlayerPed", "GetShadowRwTexture",
        "SetLightProperties", "GetBonePosition",
        "IsSphereVisible", "CVectorNormalise", "atan2f"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6DE7E0, nullptr, 0,
               nullptr, 0, gd, 8, sinks, 7, nullptr, 0,
               "b2 storertshadow setup"))
        return;
    g_invokeFn = [] {
        int r = reinterpret_cast<int (*)(void*, float, float,
                                         float, float, float,
                                         float)>(
            g_claimFn[g_side])(fab(g_side, 1), 1.0f, 2.0f,
                               3.0f, 4.0f, 5.0f, 6.0f);
        logRetInt(r);
    };
    auto seed = [](int side) {
        // physical F1: matrix +0x18 F2 pos +0x30,
        // type +0x5A, rt +0x190 F3.
        fabPtr(side, 1, 0x18, 2);
        fabVec(side, 2, 0x30, {10.0f, 20.0f, 30.0f});
        fabPtr(side, 1, 0x190, 3);
        fab(side, 3)[9] = 80; // intensity
        fabVec(side, 3, 0x40, {0.6f, 0.8f, 0.0f});
        Vec cam{10.0f, 20.0f, 30.0f};
        std::memcpy(glob(side, 1) + 8, &cam, sizeof cam);
        Vec sun{0.5f, 0.25f, 0.5f};
        std::memcpy(glob(side, 2), &sun, sizeof sun);
        *reinterpret_cast<uint16_t*>(glob(side, 3) + 0x48) =
            200;
        globF32(side, 0, 0, 40.0f);
        setPreTag("FindPlayerPed", 0, 9);
        setPreBool("IsSphereVisible", 0, 1);
        setPreTag("GetShadowRwTexture", 0, 8);
    };
    script(c, {"ret=0", "state "}, {"asing"},
           "b2 storertshadow rt null", [&](int side) {
               seed(side);
               fabPtr(side, 1, 0x190, -1);
               invokeClaim();
               dumpState();
           });
    script(c,
           {"ret=1", "SetLightProperties[sink](",
            "state IsSphereVisible=1 "},
           {"asing"}, "b2 storertshadow kendaraan",
           [&](int side) {
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c,
           {"ret=1", "GetBonePosition[sink](", "state "},
           {"asing"}, "b2 storertshadow ped player",
           [&](int side) {
               seed(side);
               fab(side, 1)[0x5A] = 3; // ped
               setPreTag("FindPlayerPed", 0, 1);
               setPreVec("GetBonePosition", 0,
                         {10.0f, 20.0f, 32.0f});
               Vec sun{0.1f, 0.2f, 0.9f};
               std::memcpy(glob(side, 2), &sun, sizeof sun);
               invokeClaim();
               dumpState();
           });
    script(c, {"ret=0", "state "}, {"asing"},
           "b2 storertshadow tidak terlihat", [&](int side) {
               seed(side);
               setPreBool("IsSphereVisible", 0, 0);
               invokeClaim();
               dumpState();
           });
    script(c, {"ret=1", "state "}, {"asing"},
           "b2 storertshadow tabel penuh quirk",
           [&](int side) {
               seed(side);
               *reinterpret_cast<uint16_t*>(glob(side, 7)) = 48;
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)", "IsSphereVisible=2 "},
           {"asing"}, "b2 storertshadow reentransi",
           [&](int side) {
               seed(side);
               setPreTag("FindPlayerPed", 1, 9);
               setPreBool("IsSphereVisible", 1, 1);
               setPreTag("GetShadowRwTexture", 1, 8);
               setMutate("FindPlayerPed", 1, 1,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "b2 storertshadow mutasi counter", [&](int side) {
               seed(side);
               setMutate("IsSphereVisible", 1, 2, [](int) {
                   *reinterpret_cast<uint16_t*>(
                       glob(g_side, 7)) = 47;
               });
               invokeClaim();
               dumpState();
           });
}

// RenderExtraPlayerShadows: daun PLT.
void runRenderExtraShadows(dt::Ctx& c, const char* mangled) {
    static const GDesc gd[] = {
        {"_ZN10CTimeCycle16m_CurrentColoursE", 0xBD75C8, 220,
         "rev__ZN10CTimeCycle16m_CurrentColoursE", false, 0},
        {"_ZN12CPointLights7aLightsE", 0xCE9C20, 1792,
         "rev__ZN12CPointLights7aLightsE", false, 0x100},
        {"_ZN12CPointLights9NumLightsE", 0xCE9C18, 4,
         "rev__ZN12CPointLights9NumLightsE", false, 0},
        {"_ZN8CShadows15asShadowsStoredE", 0xCEB228, 3072,
         "rev__ZN8CShadows15asShadowsStoredE", false, 0x100},
        {"_ZN8CShadows25ShadowsStoredToBeRenderedE", 0xCEB220,
         2, "rev__ZN8CShadows25ShadowsStoredToBeRenderedE",
         false, 0},
        {"gpShadowCarTex", 0xCEB1C0, 8, "rev_gpShadowCarTex",
         false, 0}};
    static const char* sinks[] = {
        "FindPlayerCoors", "FindPlayerVehicle", "GetColModel",
        "GetVehicleAppearance"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6E2204, nullptr, 0,
               nullptr, 0, gd, 6, sinks, 4, nullptr, 0,
               "b2 renderextra setup"))
        return;
    g_invokeFn = [] {
        reinterpret_cast<void (*)()>(g_claimFn[g_side])();
    };
    auto seed = [](int side) {
        *reinterpret_cast<uint16_t*>(glob(side, 0) + 0x4A) =
            160;
        // Vehicle F1: model +0x32, type +0x734,
        // matrix +0x18 F2 (right/up/at + pos).
        fabPtr(side, 1, 0x18, 2);
        fabVec(side, 2, 0x00, {1.0f, 0.0f, 0.0f});
        fabVec(side, 2, 0x10, {0.0f, 1.0f, 0.0f});
        fabVec(side, 2, 0x20, {0.0f, 0.0f, 1.0f});
        fabVec(side, 2, 0x30, {10.0f, 20.0f, 30.0f});
        globI32(side, 2, 0, 2); // NumLights
        // Light0 stride 0x38: pos+0 radius+0x18
        // dir+0x1C flag+0x30 type+0x32.
        Vec lp{13.0f, 20.0f, 30.0f};
        std::memcpy(glob(side, 1), &lp, sizeof lp);
        globF32(side, 1, 0x18, 10.0f);
        Vec dir{1.0f, 0.0f, 0.0f};
        std::memcpy(glob(side, 1) + 0x1C, &dir, sizeof dir);
        glob(side, 1)[0x32] = 1;
        // Light1 jauh di luar radius.
        Vec lp2{100.0f, 20.0f, 30.0f};
        std::memcpy(glob(side, 1) + 0x38, &lp2, sizeof lp2);
        globF32(side, 1, 0x38 + 0x18, 5.0f);
        std::memcpy(glob(side, 1) + 0x38 + 0x1C, &dir,
                    sizeof dir);
        glob(side, 1)[0x38 + 0x32] = 1;
        globPtr(side, 5, 0, 8);
        setPreTag("FindPlayerVehicle", 0, 1);
        setPreTag("FindPlayerVehicle", 1, 1);
        setPreInt("GetVehicleAppearance", 0, 0);
        setPreVec("FindPlayerCoors", 0, {10.0f, 20.0f, 30.0f});
        setPreTag("GetColModel", 0, 6);
        fabVec(side, 6, 0x00, {-1.0f, -2.0f, 0.0f});
        fabVec(side, 6, 0x0C, {1.0f, 2.0f, 1.0f});
    };
    script(c, {"state "}, {"FindPlayerVehicle[sink]",
                          "asing"},
           "b2 renderextra strength nol", [&](int side) {
               seed(side);
               *reinterpret_cast<uint16_t*>(glob(side, 0) +
                                            0x4A) = 0;
               invokeClaim();
               dumpState();
           });
    script(c, {"state FindPlayerVehicle=2 "}, {"asing"},
           "b2 renderextra satu lampu dekat", [&](int side) {
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c, {"state "}, {"asing"},
           "b2 renderextra appearance ditolak",
           [&](int side) {
               seed(side);
               setPreInt("GetVehicleAppearance", 0, 2);
               invokeClaim();
               dumpState();
           });
    script(c, {"state "}, {"asing"},
           "b2 renderextra tanpa lampu", [&](int side) {
               seed(side);
               globI32(side, 2, 0, 0);
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)"}, {"asing"},
           "b2 renderextra reentransi", [&](int side) {
               seed(side);
               for (int i = 2; i < 6; ++i)
                   setPreTag("FindPlayerVehicle", i, 1);
               setPreInt("GetVehicleAppearance", 1, 0);
               setPreVec("FindPlayerCoors", 1,
                         {10.0f, 20.0f, 30.0f});
               setPreTag("GetColModel", 1, 6);
               setMutate("FindPlayerVehicle", 1, 1,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "b2 renderextra mutasi numlights", [&](int side) {
               seed(side);
               setMutate("GetVehicleAppearance", 1, 2,
                         [](int) {
                             globI32(g_side, 2, 0, 0);
                         });
               invokeClaim();
               dumpState();
           });
}

// C3dMarker::Render: daun PLT + blr renderCB
// fabrikasi recorder RwFrameUpdateObjects.
void runMarkerRender(dt::Ctx& c, const char* mangled) {
    static const char* sinks[] = {
        "CrossProduct", "RwRenderStateSet",
        "RwFrameUpdateObjects", "SetBrightMarkerColours",
        "emu_EnableAlphaModulate", "emu_DisableAlphaModulate",
        "ReSetAmbientColours", "CMatrixAttach",
        "CMatrixSetUnity", "CMatrixDtor", "CMatrixAssign",
        "CVectorNormalise", "CMatrixUpdateRW", "MatrixMulMatrix"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6E74A4, nullptr, 0,
               nullptr, 0, nullptr, 0, sinks, 14, nullptr, 0,
               "b2 markerrender setup"))
        return;
    int type = 0;
    g_invokeFn = [&] {
        reinterpret_cast<void (*)(void*)>(g_claimFn[g_side])(
            fab(g_side, 1));
    };
    auto seed = [&](int side) {
        // m_mat +0 (m_pRwMat +0x40?), m_pRwObject
        // +0x50 F2, m_pMaterial +0x58 F3, m_nType
        // +0x60, rwColour +0x70, m_fSize +0x84,
        // m_normal +0x88? (cek header di footer).
        fabPtr(side, 1, 0x50, 2);
        fabPtr(side, 1, 0x58, 3);
        *reinterpret_cast<uint16_t*>(fab(side, 1) + 0x60) =
            (uint16_t)type;
        fab(side, 1)[0x70] = 10;
        fab(side, 1)[0x71] = 20;
        fab(side, 1)[0x72] = 30;
        fab(side, 1)[0x73] = 128;
        fabF32(side, 1, 0x84, 2.0f);
        fabF32(side, 1, 0x88, 0.5f); // m_fBrightness
        fabVec(side, 1, 0x90, {0.5f, 0.5f, 0.5f}); // normal
        fabPtr(side, 1, 0x40, 5); // m_mat.m_pRwMat
        fabVec(side, 5, 0x00, {1.0f, 0.0f, 0.0f});
        fabVec(side, 5, 0x10, {0.0f, 1.0f, 0.0f});
        fabVec(side, 5, 0x20, {0.0f, 0.0f, 1.0f});
        fabVec(side, 5, 0x30, {10.0f, 20.0f, 30.0f});
        fabPtr(side, 2, 8, 4);        // frame
        void* cb = sinkRecorderAddr(side, "RwFrameUpdateObjects");
        std::memcpy(fab(side, 2) + 0x70, &cb, sizeof cb);
    };
    script(c, {"state "}, {"RwRenderStateSet[sink]", "asing"},
           "b2 markerrender object null", [&](int side) {
               type = 0;
               seed(side);
               fabPtr(side, 1, 0x50, -1);
               invokeClaim();
               dumpState();
           });
    script(c,
           {"emu_EnableAlphaModulate[sink](", "state "}, {"asing"},
           "b2 markerrender type0", [&](int side) {
               type = 0;
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c, {"state "}, {"asing"}, "b2 markerrender type3",
           [&](int side) {
               type = 3;
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c, {"state "}, {"asing"}, "b2 markerrender type2",
           [&](int side) {
               type = 2;
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)"}, {"asing"},
           "b2 markerrender reentransi", [&](int side) {
               type = 0;
               seed(side);
               setMutate("RwRenderStateSet", 1, 1,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "b2 markerrender mutasi type", [&](int side) {
               type = 0;
               seed(side);
               setMutate("RwRenderStateSet", 1, 2, [](int) {
                   *reinterpret_cast<uint16_t*>(fab(g_side, 1) +
                                                0x60) = 3;
               });
               invokeClaim();
               dumpState();
           });
}

// StreamOneNewCar: direct-bl RequestModel
// (terklaim) + IsCarModelNeededInCurrentZone
// (verified) jalan asli; sink popcycle/carctrl.
void runStreamOneNewCar(dt::Ctx& c, const char* mangled) {
    static const CalleeDesc callees[] = {
        {"_ZN10CStreaming29IsCarModelNeededInCurrentZoneEi",
         0x39AAA0},
        {"_ZN10CStreaming12RequestModelEii", 0x3949E0}};
    static const GDesc gd[] = {
        {"_ZN9CPopCycle15m_pCurrZoneInfoE", 0xC90A08, 8,
         "rev__ZN9CPopCycle15m_pCurrZoneInfoE", false, 0},
        {"_ZN6CCheat15m_aCheatsActiveE", 0x9768E0, 0x60,
         "rev__ZN6CCheat15m_aCheatsActiveE", false, 0},
        {"_ZN10CStreaming14m_bBoatsNeededE", 0x972D6C, 1,
         "rev__ZN10CStreaming14m_bBoatsNeededE", false, 0},
        {"_ZN10CStreaming16ms_aInfoForModelE", 0x8F2184,
         0x3000, "rev__ZN10CStreaming16ms_aInfoForModelE",
         false, 0x100},
        {"_ZN10CStreaming22ms_numPriorityRequestsE", 0x972A88,
         4, "rev__ZN10CStreaming22ms_numPriorityRequestsE",
         false, 0},
        {"_ZZN10CStreaming15StreamOneNewCarEvE13lastHarvester",
         0x972EB0, 4,
         "rev__ZZN10CStreaming15StreamOneNewCarEvE13lastHarvester",
         true, 0},
        {"_ZN11CPopulation13m_LoadedBoatsE", 0xC91D6A, 46,
         "rev__ZN11CPopulation13m_LoadedBoatsE", false, 0}};
    static const char* sinks[] = {
        "LoadSpecificDriverModelsForCar", "CountMembers",
        "ChooseCarModelToLoad", "PickARandomGroupOfOtherPeds",
        "rand"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x39B4B8, nullptr, 0,
               callees, 2, gd, 7, sinks, 5, nullptr, 0,
               "b2 streamonenewcar setup"))
        return;
    g_invokeFn = [] {
        reinterpret_cast<void (*)()>(g_claimFn[g_side])();
    };
    auto seed = [](int side) {
        globPtr(side, 0, 0, 5); // zone info
        // Model 500 status REQUESTED agar RequestModel
        // closure berhenti awal.
        glob(side, 3)[500 * 0x14 + 0x10] = 2;
        glob(side, 3)[420 * 0x14 + 0x10] = 2;
        glob(side, 3)[438 * 0x14 + 0x10] = 2;
        setPreInt("ChooseCarModelToLoad", 0, 500);
        setPreInt("PickARandomGroupOfOtherPeds", 0, 7);
    };
    script(c, {"state "}, {"ChooseCarModelToLoad[sink]",
                          "asing"},
           "b2 streamonenewcar tanpa zona", [&](int side) {
               seed(side);
               globPtr(side, 0, 0, -1);
               invokeClaim();
               dumpState();
           });
    script(c,
           {"ChooseCarModelToLoad[sink](x0=4,",
            "LoadSpecificDriverModelsForCar[sink](x0=500,",
            "state ChooseCarModelToLoad=1 "},
           {"asing"}, "b2 streamonenewcar cheat group",
           [&](int side) {
               seed(side);
               glob(side, 1)[0x31] = 1;
               invokeClaim();
               dumpState();
           });
    script(c,
           {"ChooseCarModelToLoad[sink](x0=29,",
            "state CountMembers=1 "},
           {"asing"}, "b2 streamonenewcar boats",
           [&](int side) {
               seed(side);
               glob(side, 2)[0] = 1;
               setPreInt("CountMembers", 0, 1);
               invokeClaim();
               dumpState();
           });
    script(c,
           {"PickARandomGroupOfOtherPeds[sink](",
            "ChooseCarModelToLoad[sink](x0=7,",
            "state PickARandomGroupOfOtherPeds=1 "},
           {"asing"}, "b2 streamonenewcar harvester loaded",
           [&](int side) {
               seed(side);
               glob(side, 3)[420 * 0x14 + 0x10] = 1;
               invokeClaim();
               dumpState();
           });
    script(c, {"state ChooseCarModelToLoad=1 "}, {"asing"},
           "b2 streamonenewcar model negatif",
           [&](int side) {
               seed(side);
               glob(side, 1)[0x31] = 1;
               setPreInt("ChooseCarModelToLoad", 0, -1);
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)"}, {"asing"},
           "b2 streamonenewcar reentransi", [&](int side) {
               seed(side);
               glob(side, 1)[0x31] = 1;
               setPreInt("ChooseCarModelToLoad", 1, 500);
               setMutate("ChooseCarModelToLoad", 1, 1,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "b2 streamonenewcar mutasi cheat", [&](int side) {
               seed(side);
               glob(side, 2)[0] = 1;
               setPreInt("CountMembers", 0, 5);
               setMutate("CountMembers", 1, 2, [](int) {
                   glob(g_side, 1)[0x53] = 1;
               });
               invokeClaim();
               dumpState();
           });
}

// Pane Render: direct-bl RenderHiLightPolys +
// RenderShatteredPolys (terklaim) jalan asli.
void runPaneRender(dt::Ctx& c, const char* mangled) {
    static const CalleeDesc callees[] = {
        {"_ZN6CGlass20RenderShatteredPolysEv", 0x6D0D84},
        {"_ZN6CGlass18RenderHiLightPolysEv", 0x6D0CE0}};
    static const GDesc gd[] = {
        {"CentersWithTriangle", 0xCE31A0, 40,
         "rev_CentersWithTriangle", false, 0},
        {"TempBufferIndicesStoredHiLight", 0xCE31C8, 4,
         "rev_TempBufferIndicesStoredHiLight", false, 0},
        {"TempBufferIndicesStoredShattered", 0xCE31D0, 4,
         "rev_TempBufferIndicesStoredShattered", false, 0},
        {"TempBufferVerticesStoredHiLight", 0xCE31CC, 4,
         "rev_TempBufferVerticesStoredHiLight", false, 0},
        {"TempBufferVerticesStoredShattered", 0xCE31D4, 4,
         "rev_TempBufferVerticesStoredShattered", false, 0},
        {"TempVertexBuffer", 0xCFE6F8, 0x20000, "rev_TempVertexBuffer",
         false, 0x400},
        {"TempBufferRenderIndexList", 0xD1E6F8, 0x2000, "rev_TempBufferRenderIndexList", false, 0x100},
        {"TheCamera", 0xBBA8D0, 0xA00, "rev_TheCamera",
         false, 0},
        {"_ZN6CTimer22m_snTimeInMillisecondsE", 0xBDC558, 4,
         "rev__ZN6CTimer22m_snTimeInMillisecondsE", false, 0},
        {"gpCrackedGlassTex", 0xCEB210, 8,
         "rev_gpCrackedGlassTex", false, 0},
        {"gpShadowExplosionTex", 0xCEB1E8, 8,
         "rev_gpShadowExplosionTex", false, 0}};
    static const char* sinks[] = {
        "RwIm3DTransform", "RwRenderStateSet",
        "RwIm3DRenderIndexedPrimitive", "RwIm3DEnd",
        "CVectorNormalise", "MatrixMulVector"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6D06F0, nullptr, 0,
               callees, 2, gd, 11, sinks, 6, nullptr, 0,
               "b2 panerender setup"))
        return;
    g_invokeFn = [] {
        reinterpret_cast<void (*)(void*)>(g_claimFn[g_side])(
            fab(g_side, 1));
    };
    auto seed = [](int side) {
        const float centers[10] = {0.13333334f, 0.5f,
                                   0.46666667f, 0.83333331f,
                                   0.36666667f, 0.16666667f,
                                   0.7f,        0.5f,
                                   0.9f,        0.33333334f};
        for (int i = 0; i < 10; ++i)
            globF32(side, 0, i * 4, centers[i]);
        // Pane matrix identitas + pos; up +0x10.
        fabVec(side, 1, 0x00, {1.0f, 0.0f, 0.0f});
        fabVec(side, 1, 0x10, {0.0f, 1.0f, 0.0f});
        fabVec(side, 1, 0x20, {0.0f, 0.0f, 1.0f});
        fabVec(side, 1, 0x30, {10.0f, 20.0f, 30.0f});
        fabI32(side, 1, 0x68, 1000); // activation
        fabF32(side, 1, 0x70, 0.5f); // scale shattered
        fab(side, 1)[0x74] = 1;      // triangle type
        Vec cam{10.0f, 20.0f, 30.0f};
        std::memcpy(glob(side, 7) + 8, &cam, sizeof cam);
        Vec up{0.0f, 0.0f, 1.0f};
        std::memcpy(glob(side, 7) + 0x980, &up, sizeof up);
        globI32(side, 8, 0, 2000);
        globPtr(side, 9, 0, 8);
        globPtr(side, 10, 0, 9);
        setPreBool("RwIm3DTransform", 0, 1);
        setPreBool("RwIm3DTransform", 1, 1);
    };
    script(c, {"state MatrixMulVector=3 "}, {"asing"},
           "b2 panerender tidak shattered", [&](int side) {
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c, {"state MatrixMulVector=3 "}, {"asing"},
           "b2 panerender shattered windshield",
           [&](int side) {
               seed(side);
               fab(side, 1)[0x76] = 1;
               fab(side, 1)[0x77] = 1;
               globI32(side, 4, 0, 0x400);
               globI32(side, 2, 0, 0x800);
               invokeClaim();
               dumpState();
           });
    script(c,
           {"RwIm3DTransform[sink](", "state "}, {"asing"},
           "b2 panerender buffer hilight penuh flush",
           [&](int side) {
               seed(side);
               globI32(side, 1, 0, 0x800);
               globI32(side, 3, 0, 0x400);
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)"}, {"asing"},
           "b2 panerender reentransi", [&](int side) {
               seed(side);
               globI32(side, 1, 0, 0x800);
               globI32(side, 3, 0, 0x400);
               setMutate("RwRenderStateSet", 1, 1,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "b2 panerender mutasi shattered", [&](int side) {
               seed(side);
               setMutate("CVectorNormalise", 1, 2, [](int) {
                   fab(g_side, 1)[0x76] = 1;
                   globI32(g_side, 4, 0, 0x400);
                   globI32(g_side, 2, 0, 0x800);
               });
               invokeClaim();
               dumpState();
           });
}

// BrightLights Render: daun PLT.
void runBrightLights(dt::Ctx& c, const char* mangled) {
    static const GDesc gd[] = {
        {"TempBufferIndicesStored", 0xD206F8, 4, "rev_TempBufferIndicesStored",
         false, 0},
        {"TempBufferRenderIndexList", 0xD1E6F8, 0x2000, "rev_TempBufferRenderIndexList", false, 0x100},
        {"TempBufferVerticesStored", 0xD206FC, 4, "rev_TempBufferVerticesStored",
         false, 0},
        {"TempVertexBuffer", 0xCFE6F8, 0x20000, "rev_TempVertexBuffer",
         false, 0x400},
        {"TrafficLightsSide", 0x88ED00, 24,
         "rev_TrafficLightsSide", false, 0},
        {"TrafficLightsUp", 0x88ED18, 24,
         "rev_TrafficLightsUp", false, 0},
        {"_ZN13CBrightLights13aBrightLightsE", 0xCFA924,
         1792, "rev__ZN13CBrightLights13aBrightLightsE",
         false, 0x200},
        {"_ZN13CBrightLights15NumBrightLightsE", 0xCFA920, 4,
         "rev__ZN13CBrightLights15NumBrightLightsE", false,
         0},
        {"TheCamera", 0xBBA8D0, 0x200, "rev_TheCamera",
         false, 0}};
    static const char* sinks[] = {
        "LittleTest", "RwIm3DTransform", "RwRenderStateSet",
        "RwIm3DRenderIndexedPrimitive", "RwIm3DEnd", "cosf",
        "rand", "sinf"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6E6940, nullptr, 0,
               nullptr, 0, gd, 9, sinks, 8, nullptr, 0,
               "b2 brightlights setup"))
        return;
    g_invokeFn = [] {
        reinterpret_cast<void (*)()>(g_claimFn[g_side])();
    };
    auto seed = [](int side) {
        Vec cam{0.0f, 0.0f, 0.0f};
        std::memcpy(glob(side, 8) + 8, &cam, sizeof cam);
        globF32(side, 8, 0xF4, 1.0f); // LOD multiplier
        for (int i = 0; i < 16; ++i)
            setPreInt("rand", i, 0x1234 + i * 0x111);
        setPreBool("RwIm3DTransform", 0, 1);
    };
    auto light = [](int side, int idx, int type) {
        uint8_t* l = glob(side, 6) + idx * 0x38;
        Vec coors{10.0f, 20.0f, 30.0f};
        Vec up{0.0f, 0.0f, 1.0f};
        Vec sidev{1.0f, 0.0f, 0.0f};
        std::memcpy(l, &coors, sizeof coors);
        std::memcpy(l + 0xC, &up, sizeof up);
        std::memcpy(l + 0x18, &sidev, sizeof sidev);
        std::memcpy(l + 0x24, &up, sizeof up);
        *reinterpret_cast<float*>(l + 0x30) = 10.0f;
        l[0x34] = (uint8_t)type;
        l[0x35] = 200;
        l[0x36] = 100;
        l[0x37] = 50;
    };
    script(c, {"state "}, {"RwRenderStateSet[sink]", "asing"},
           "b2 brightlights kosong", [&](int side) {
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c, {"state rand=3 "}, {"asing"},
           "b2 brightlights tiga type", [&](int side) {
               seed(side);
               globI32(side, 7, 0, 3);
               light(side, 0, 1);
               light(side, 1, 4);
               light(side, 2, 12);
               invokeClaim();
               dumpState();
           });
    script(c, {"state rand=1 "}, {"asing"},
           "b2 brightlights negatif quirk", [&](int side) {
               seed(side);
               globI32(side, 7, 0, -1);
               globI32(side, 0, 0, 9);
               globI32(side, 2, 0, 9);
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)"}, {"asing"},
           "b2 brightlights reentransi", [&](int side) {
               seed(side);
               globI32(side, 7, 0, 1);
               light(side, 0, 1);
               setMutate("RwRenderStateSet", 1, 1,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "b2 brightlights mutasi jumlah", [&](int side) {
               seed(side);
               globI32(side, 7, 0, 2);
               light(side, 0, 1);
               light(side, 1, 3);
               setMutate("rand", 1, 2, [](int) {
                   globI32(g_side, 7, 0, 1);
               });
               invokeClaim();
               dumpState();
           });
}

// RenderReflections: daun PLT.
void runCoronasReflections(dt::Ctx& c, const char* mangled) {
    static const GDesc gd[] = {
        {"Scene", 0xC9B370, 16, "rev_Scene", false, 0},
        {"_ZN6CTimer14m_FrameCounterE", 0xBDC590, 4,
         "rev__ZN6CTimer14m_FrameCounterE", false, 0},
        {"_ZN8CCoronas8aCoronasE", 0xCC6A80, 5120,
         "rev__ZN8CCoronas8aCoronasE", false, 0x200},
        {"_ZN8CWeather8WetRoadsE", 0xD21700, 4,
         "rev__ZN8CWeather8WetRoadsE", false, 0},
        {"gpCoronaTexture", 0xCC6A18, 80,
         "rev_gpCoronaTexture", false, 0},
        {"TheCamera", 0xBBA8D0, 0x200, "rev_TheCamera",
         false, 0}};
    static const char* sinks[] = {
        "RwRenderStateSet", "RwIm2DGetNearScreenZ",
        "AllocateMatrix", "ProcessVerticalLine",
        "CalcScreenCoors", "InitSpriteBuffer",
        "FlushSpriteBuffer", "RenderBufferedOneXLUSprite",
        "UpdateMatrix", "MatrixMulVector"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6C647C, nullptr, 0,
               nullptr, 0, gd, 6, sinks, 10, nullptr, 0,
               "b2 coronasreflections setup"))
        return;
    g_invokeFn = [] {
        reinterpret_cast<void (*)()>(g_claimFn[g_side])();
    };
    auto seed = [](int side) {
        globPtr(side, 0, 8, 2); // Scene.camera
        fabF32(side, 2, 0xA8, 0.5f);
        globF32(side, 3, 0, 0.8f); // WetRoads
        globPtr(side, 4, 3 * 8, 5);
        fabPtr(side, 5, 0, 6); // texture raster
        Vec cam{10.0f, 20.0f, 40.0f};
        std::memcpy(glob(side, 5) + 8, &cam, sizeof cam);
        // Corona0 stride 0x50.
        uint8_t* co = glob(side, 2);
        Vec pos{10.0f, 20.0f, 30.0f};
        std::memcpy(co, &pos, sizeof pos);
        *reinterpret_cast<uint64_t*>(co + 0x10) = 42;
        *reinterpret_cast<float*>(co + 0x20) = 2.0f; // Size
        *reinterpret_cast<float*>(co + 0x28) = 100.0f;
        *reinterpret_cast<float*>(co + 0x30) = 5.0f;
        co[0x38] = 200;
        co[0x39] = 100;
        co[0x3A] = 50;
        co[0x3B] = 255; // Intensity
        co[0x3F] = 1;   // ReflectionType
        co[0x42] = 4;   // valid height bit2
        setPreBool("CalcScreenCoors", 0, 1);
        setPreVec("CalcScreenCoors", 0, {320.0f, 240.0f, 10.0f});
        setPreFloat("CalcScreenCoors", 0, 2.0f);
        setPreFloat("RwIm2DGetNearScreenZ", 0, 0.25f);
    };
    script(c, {"state "}, {"InitSpriteBuffer[sink]", "asing"},
           "b2 coronasreflections jalan kering",
           [&](int side) {
               seed(side);
               globF32(side, 3, 0, 0.0f);
               invokeClaim();
               dumpState();
           });
    script(c,
           {"RenderBufferedOneXLUSprite[sink](",
            "state FlushSpriteBuffer=1 "},
           {"asing"}, "b2 coronasreflections satu corona",
           [&](int side) {
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c,
           {"ProcessVerticalLine[sink](", "state "}, {"asing"},
           "b2 coronasreflections ukur tinggi",
           [&](int side) {
               seed(side);
               glob(side, 2)[0x42] = 0;
               setPreBool("ProcessVerticalLine", 0, 1);
               setPreFloat("ProcessVerticalLine", 0, 25.0f);
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)"}, {"asing"},
           "b2 coronasreflections reentransi", [&](int side) {
               seed(side);
               setPreBool("CalcScreenCoors", 1, 1);
               setPreVec("CalcScreenCoors", 1,
                         {320.0f, 240.0f, 10.0f});
               setPreFloat("RwIm2DGetNearScreenZ", 1, 0.25f);
               setMutate("InitSpriteBuffer", 1, 1,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "b2 coronasreflections mutasi wetroads",
           [&](int side) {
               seed(side);
               setMutate("InitSpriteBuffer", 1, 2, [](int) {
                   globF32(g_side, 3, 0, 0.0f);
               });
               invokeClaim();
               dumpState();
           });
}

// Buffer charset fabrikasi bersama (pola dinyatakan).
uint8_t g_charset[0x10000];

// CreateRoadsignTexture: daun PLT + strncpy nyata.
void runCreateRoadsign(dt::Ctx& c, const char* mangled) {
    static const GDesc gd[] = {
        {"_ZN18CCustomRoadsignMgr11pCharsetTexE", 0xCC7EE0, 8,
         "rev__ZN18CCustomRoadsignMgr11pCharsetTexE", false, 0},
        {"_ZL20pLockedCharsetRaster", 0xCC7EE8, 8,
         "rev__ZL20pLockedCharsetRaster" /* batch46: bukan GLOBAL__N_1 (itu pLocked CarPlate 0xCC7EC8); roadsign asm _ZL 0xCC7EE8 */, true,
         0}};
    static const char* sinks[] = {
        "RwRasterLock", "RwRasterCreate", "RwRasterUnlock",
        "RwRasterDestroy", "RwTextureCreate",
        "RwTextureSetName", "StackChkFail", "strncpy"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6C9168, nullptr, 0,
               nullptr, 0, gd, 2, sinks, 8, nullptr, 0,
               "b2 createroadsign setup"))
        return;
    int numLetters = 3;
    g_invokeFn = [&] {
        std::strcpy(reinterpret_cast<char*>(fab(g_side, 1)),
                    "AB!");
        void* r = reinterpret_cast<void* (*)(void*, int)>(
            g_claimFn[g_side])(fab(g_side, 1), numLetters);
        logRetPtr(r);
    };
    auto seed = [](int side) {
        for (int i = 0; i < 0x10000; ++i)
            g_charset[i] = (uint8_t)(i * 31 + 7);
        globPtr(side, 0, 0, 5); // pCharsetTex
        fabPtr(side, 5, 0, 6);  // charset raster
        fabI32(side, 6, 0x24, 64); // stride
        void* locked = g_charset;
        std::memcpy(glob(side, 1), &locked, sizeof locked);
        setPreTag("RwRasterCreate", 0, 7);
        fabI32(side, 7, 0x24, 96); // raster stride
        setPreTag("RwRasterLock", 0, 8);
        setPreTag("RwTextureCreate", 0, 9);
    };
    script(c,
           {"RwTextureSetName[sink](x0=F9+0x0,x1=\"AB!\",",
            "ret=F9+0x0", "state RwRasterUnlock=1 "},
           {"asing"}, "b2 createroadsign penuh",
           [&](int side) {
               numLetters = 3;
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c, {"ret=0", "state "}, {"asing"},
           "b2 createroadsign raster gagal", [&](int side) {
               numLetters = 3;
               seed(side);
               setPreTag("RwRasterCreate", 0, -1);
               invokeClaim();
               dumpState();
           });
    script(c, {"ret=0", "RwRasterDestroy[sink]("}, {"asing"},
           "b2 createroadsign lock gagal", [&](int side) {
               numLetters = 3;
               seed(side);
               setPreTag("RwRasterLock", 0, -1);
               invokeClaim();
               dumpState();
           });
    script(c, {"ret=0", "RwRasterDestroy[sink]("}, {"asing"},
           "b2 createroadsign texture gagal", [&](int side) {
               numLetters = 0;
               seed(side);
               setPreTag("RwTextureCreate", 0, -1);
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)"}, {"asing"},
           "b2 createroadsign reentransi", [&](int side) {
               numLetters = 3;
               seed(side);
               setPreTag("RwRasterCreate", 1, 7);
               setPreTag("RwRasterLock", 1, 8);
               setPreTag("RwTextureCreate", 1, 9);
               setMutate("RwRasterCreate", 1, 1,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "b2 createroadsign mutasi locked", [&](int side) {
               numLetters = 3;
               seed(side);
               setMutate("RwRasterLock", 1, 2, [](int) {
                   globPtr(g_side, 1, 0, -1);
               });
               invokeClaim();
               dumpState();
           });
}

// RenderMirrorBuffer: daun PLT; RenderTempQuad
// inline.
void runRenderMirrorBuffer(dt::Ctx& c, const char* mangled) {
    static const GDesc gd[] = {
        {"Scene", 0xC9B370, 16, "rev_Scene", false, 0},
        {"Screens8Track", 0x88ED48, 96, "rev_Screens8Track",
         false, 0},
        {"TempBufferIndicesStored", 0xD206F8, 4, "rev_TempBufferIndicesStored",
         false, 0},
        {"TempBufferRenderIndexList", 0xD1E6F8, 0x2000, "rev_TempBufferRenderIndexList", false, 0x100},
        {"TempBufferVerticesStored", 0xD206FC, 4, "rev_TempBufferVerticesStored",
         false, 0},
        {"TempVertexBuffer", 0xCFE6F8, 0x20000, "rev_TempVertexBuffer",
         false, 0x400},
        {"TheCamera", 0xBBA8D0, 0x200, "rev_TheCamera",
         false, 0},
        {"_ZN8CMirrors11MirrorFlagsE", 0xCFE674, 4,
         "rev__ZN8CMirrors11MirrorFlagsE", false, 0},
        {"_ZN8CMirrors12TypeOfMirrorE", 0xCFE670, 4,
         "rev__ZN8CMirrors12TypeOfMirrorE", false, 0},
        {"_ZN8CMirrors7pBufferE", 0xCFE640, 8,
         "rev__ZN8CMirrors7pBufferE", false, 0},
        {"bFudgeNow", 0xCFE67A, 1, "rev_bFudgeNow", false, 0},
        {"_ZL12MirrorVertex", 0xCFE688, 112, // 4x RwIm2DVertex 0x1C; 144 overlap TempVertexBuffer@0xCFE6F8 (setup gate b2_render_mirror_buffer)
         "rev__ZL12MirrorVertex", true, 0},
        {"_ZL11MirrorIndex", 0x88EDA8, 12,
         "rev__ZL11MirrorIndex", true, 0}};
    static const char* sinks[] = {
        "DefinedState", "RwIm3DTransform", "RwRenderStateSet",
        "RwIm2DGetNearScreenZ", "RwIm3DRenderIndexedPrimitive",
        "RwIm2DRenderIndexedPrimitive", "RwIm3DEnd"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6E974C, nullptr, 0,
               nullptr, 0, gd, 13, sinks, 7, nullptr, 0,
               "b2 rendermirrorbuffer setup"))
        return;
    int arg = 0;
    g_invokeFn = [&] {
        reinterpret_cast<void (*)(int)>(g_claimFn[g_side])(arg);
    };
    auto seed = [](int side) {
        globPtr(side, 0, 8, 2);
        fabPtr(side, 2, 0x80, 3);
        fabI32(side, 3, 0x18, 640);
        fabI32(side, 3, 0x1C, 448);
        fabF32(side, 2, 0xA8, 0.5f);
        globI32(side, 8, 0, 1); // TypeOfMirror
        globPtr(side, 9, 0, 4); // pBuffer
        // MirrorIndex {0,1,2,0,2,3}
        const uint16_t idx[6] = {0, 1, 2, 0, 2, 3};
        std::memcpy(glob(side, 12), idx, sizeof idx);
        setPreFloat("RwIm2DGetNearScreenZ", 0, 0.25f);
        for (int i = 1; i < 8; ++i)
            setPreFloat("RwIm2DGetNearScreenZ", i, 0.25f);
        setPreBool("RwIm3DTransform", 0, 1);
        setPreBool("RwIm3DTransform", 1, 1);
    };
    script(c, {"state "}, {"DefinedState[sink]", "asing"},
           "b2 rendermirrorbuffer tanpa mirror",
           [&](int side) {
               arg = 0;
               seed(side);
               globI32(side, 8, 0, 0);
               invokeClaim();
               dumpState();
           });
    script(c,
           {"RwIm2DRenderIndexedPrimitive[sink](",
            "state DefinedState=1 "},
           {"asing"}, "b2 rendermirrorbuffer quad penuh",
           [&](int side) {
               arg = 0;
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c, {"state DefinedState=1 "},
           {"RwIm2DRenderIndexedPrimitive[sink]", "asing"},
           "b2 rendermirrorbuffer arg1 quirk",
           [&](int side) {
               arg = 1;
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c, {"RwIm3DTransform[sink](", "state "}, {"asing"},
           "b2 rendermirrorbuffer fudge screens",
           [&](int side) {
               arg = 1;
               seed(side);
               globI32(side, 7, 0, 2); // MirrorFlags bit1
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)"}, {"asing"},
           "b2 rendermirrorbuffer reentransi", [&](int side) {
               arg = 0;
               seed(side);
               setMutate("DefinedState", 1, 1,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "b2 rendermirrorbuffer mutasi flags",
           [&](int side) {
               arg = 1;
               seed(side);
               setMutate("DefinedState", 1, 2, [](int) {
                   globI32(g_side, 7, 0, 2);
               });
               invokeClaim();
               dumpState();
           });
}

// Unfurnish: daun PLT + blr dtor virtual
// fabrikasi; List Remove/Add sink direkam
// (isi list tidak diubah recorder: pola
// dinyatakan, loop memakai next yang disimpan).
void runUnfurnish(dt::Ctx& c, const char* mangled) {
    static const GDesc gd[] = {
        {"_ZN6CTimer22m_snTimeInMillisecondsE", 0xBDC558, 4,
         "rev__ZN6CTimer22m_snTimeInMillisecondsE", false, 0},
        {"_ZN7CObject14nNoTempObjectsE", 0xC32714, 2,
         "rev__ZN7CObject14nNoTempObjectsE", false, 0},
        {"g_furnitureMan", 0xC24888, 0x40F0,
         "rev_g_furnitureMan", false, 0x100}};
    static const char* sinks[] = {
        "FindPlayerPed", "GetEntityHeld", "CWorldRemove",
        "ListRemoveItem", "ListAddItem"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x52C5FC, nullptr, 0,
               nullptr, 0, gd, 3, sinks, 5, nullptr, 0,
               "b2 unfurnish setup"))
        return;
    g_invokeFn = [] {
        reinterpret_cast<void (*)(void*)>(g_claimFn[g_side])(
            fab(g_side, 1));
    };
    auto seed = [](int side) {
        globI32(side, 0, 0, 1000);
        setPreTag("FindPlayerPed", 0, 9);
        setPreTag("GetEntityHeld", 0, -1);
    };
    auto item = [](int side, int fabIdx, int entityIdx,
                   int nextIdx) {
        // ListItem prev+0 next+8; FurnitureEntity
        // entity +0x10 (m_pData).
        fabPtr(side, fabIdx, 8, nextIdx);
        fabPtr(side, fabIdx, 0x10, entityIdx);
    };
    script(c, {"state "}, {"FindPlayerPed[sink]", "asing"},
           "b2 unfurnish kosong", [&](int side) {
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c,
           {"CWorldRemove[sink](x0=F6+0x0,",
            "state CWorldRemove=2 ListRemoveItem=2 "
            "ListAddItem=2 "},
           {"asing"}, "b2 unfurnish dua item", [&](int side) {
               seed(side);
               fabPtr(side, 1, 0x78, 4); // list head
               item(side, 4, 6, 5);
               item(side, 5, 7, -1);
               setPreTag("FindPlayerPed", 1, 9);
               setPreTag("GetEntityHeld", 1, -1);
               invokeClaim();
               dumpState();
           });
    script(c, {"state CWorldRemove=0 "}, {"asing"},
           "b2 unfurnish item dipegang player",
           [&](int side) {
               seed(side);
               fabPtr(side, 1, 0x78, 4);
               item(side, 4, 6, -1);
               setPreTag("GetEntityHeld", 0, 6);
               fab(side, 6)[0x5A] = 4;
               fab(side, 6)[0x1A5] = 0x20;
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)"}, {"asing"},
           "b2 unfurnish reentransi", [&](int side) {
               seed(side);
               fabPtr(side, 1, 0x78, 4);
               item(side, 4, 6, -1);
               setPreTag("FindPlayerPed", 1, 9);
               setPreTag("GetEntityHeld", 1, -1);
               setMutate("FindPlayerPed", 1, 1,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "b2 unfurnish mutasi held", [&](int side) {
               seed(side);
               fabPtr(side, 1, 0x78, 4);
               item(side, 4, 6, -1);
               setMutate("FindPlayerPed", 1, 2, [](int) {
                   setPreTag("GetEntityHeld", 0, 6);
                   fab(g_side, 6)[0x5A] = 4;
                   fab(g_side, 6)[0x1A5] = 0x20;
               });
               invokeClaim();
               dumpState();
           });
}

// DeleteAllRwObjects: blr virtual DeleteRwObject
// fabrikasi; sector global di-seed penuh nol.
void runDeleteAllRw(dt::Ctx& c, const char* mangled) {
    static const GDesc gd[] = {
        {"_ZN6CWorld11ms_aSectorsE", 0xBDCB20, 230400,
         "rev__ZN6CWorld11ms_aSectorsE", false, 0x100},
        {"_ZN6CWorld17ms_aRepeatSectorsE", 0xC14F20, 6144,
         "rev__ZN6CWorld17ms_aRepeatSectorsE", false, 0x100}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x391C70, nullptr, 0,
               nullptr, 0, gd, 2, nullptr, 0, nullptr, 0,
               "b2 deleteallrw setup"))
        return;
    g_invokeFn = [] {
        reinterpret_cast<void (*)()>(g_claimFn[g_side])();
    };
    auto node = [](int side, int fabIdx, int entityIdx,
                   int flags) {
        fabPtr(side, fabIdx, 0, entityIdx);
        fabPtr(side, fabIdx, 8, -1);
        fab(side, entityIdx)[0x29] = (uint8_t)flags;
    };
    script(c, {"state "}, {"virt", "asing"},
           "b2 deleteallrw kosong", [&](int) {
               invokeClaim();
               dumpState();
           });
    script(c, {"virt", "state "}, {"asing"},
           "b2 deleteallrw tiga list", [&](int side) {
               globPtr(side, 0, 0, 4);    // building
               globPtr(side, 0, 8, 5);    // dummy
               globPtr(side, 1, 0x10, 6); // repeat object
               node(side, 4, 10, 0);
               node(side, 5, 11, 0x04); // skip bit10
               node(side, 6, 12, 0);
               invokeClaim();
               dumpState();
           });
    script(c, {"state "}, {"virt", "asing"},
           "b2 deleteallrw semua skip", [&](int side) {
               globPtr(side, 0, 0, 4);
               node(side, 4, 10, 0x24);
               invokeClaim();
               dumpState();
           });
    // Tanpa sink bernama: mutasi/reentransi lewat
    // virtual recorder tidak didukung infra; dua
    // script berikut membedakan lewat state saja
    // dan dicatat di footer.
    script(c, {"virt", "state "}, {"asing"},
           "b2 deleteallrw node rantai", [&](int side) {
               globPtr(side, 0, 0, 4);
               node(side, 4, 10, 0);
               fabPtr(side, 4, 8, 5);
               node(side, 5, 11, 0);
               invokeClaim();
               dumpState();
           });
}

// Interior Exit: chain direct-bl Unfurnish
// (diklaim file ini) jalan asli.
void runInteriorExit(dt::Ctx& c, const char* mangled) {
    static const CalleeDesc callees[] = {
        {"_ZN10Interior_c9UnfurnishEv", 0x52C5FC}};
    static const GDesc gd[] = {
        {"_ZN6CTimer22m_snTimeInMillisecondsE", 0xBDC558, 4,
         "rev__ZN6CTimer22m_snTimeInMillisecondsE", false, 0},
        {"_ZN7CObject14nNoTempObjectsE", 0xC32714, 2,
         "rev__ZN7CObject14nNoTempObjectsE", false, 0},
        {"g_furnitureMan", 0xC24888, 0x40F0,
         "rev_g_furnitureMan", false, 0x100}};
    static const char* sinks[] = {
        "FindPlayerPed", "GetEntityHeld", "CWorldRemove",
        "ListRemoveItem", "ListAddItem",
        "RemovePickUpsInArea"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x52C5A8, nullptr, 0,
               callees, 1, gd, 3, sinks, 6, nullptr, 0,
               "b2 interiorexit setup"))
        return;
    g_invokeFn = [] {
        reinterpret_cast<void (*)(void*)>(g_claimFn[g_side])(
            fab(g_side, 1));
    };
    auto seed = [](int side) {
        fabVec(side, 1, 0x30 + 0x30, {10.0f, 20.0f, 30.0f});
        setPreTag("FindPlayerPed", 0, 9);
        setPreTag("GetEntityHeld", 0, -1);
    };
    script(c,
           {"RemovePickUpsInArea[sink](",
            "state RemovePickUpsInArea=1 "},
           {"asing"}, "b2 interiorexit kosong",
           [&](int side) {
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c, {"CWorldRemove[sink](", "state "}, {"asing"},
           "b2 interiorexit satu item", [&](int side) {
               seed(side);
               fabPtr(side, 1, 0x78, 4);
               fabPtr(side, 4, 8, -1);
               fabPtr(side, 4, 0x10, 6);
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)"}, {"asing"},
           "b2 interiorexit reentransi", [&](int side) {
               seed(side);
               setPreTag("FindPlayerPed", 0, 9);
               setMutate("RemovePickUpsInArea", 1, 1,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "b2 interiorexit mutasi pos", [&](int side) {
               seed(side);
               setMutate("RemovePickUpsInArea", 1, 2,
                         [](int) {
                             fabVec(g_side, 1, 0x60,
                                    {99.0f, 20.0f, 30.0f});
                         });
               invokeClaim();
               dumpState();
           });
}

// UpdateOfficePeds: daun PLT (helper inline).
void runUpdateOfficePeds(dt::Ctx& c, const char* mangled) {
    static const GDesc gd[] = {
        {"_ZN10CModelInfo16ms_modelInfoPtrsE", 0xB666E0,
         0x2000, "rev__ZN10CModelInfo16ms_modelInfoPtrsE",
         false, 0x100},
        {"g_interiorMan", 0xC2C588, 0x5340,
         "rev_g_interiorMan", false, 0x40}};
    static const char* sinks[] = {
        "AllocateMatrix", "FindMIPedSlotForInterior",
        "AddPed", "PopulationRemovePed", "SetTask",
        "SetPedDecisionMakerType", "CTaskInteriorBeInOfficeCtor",
        "IsPointerValid", "SetCharCreatedBy", "CTaskOpNew",
        "GetIsTimeInRange", "UpdateMatrix", "MatrixMulVector",
        "rand"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x531AE0, nullptr, 0,
               nullptr, 0, gd, 2, sinks, 14, nullptr, 0,
               "b2 updateofficepeds setup"))
        return;
    g_invokeFn = [] {
        reinterpret_cast<void (*)(void*)>(g_claimFn[g_side])(
            fab(g_side, 1));
    };
    auto seed = [](int side) {
        // m_pEntity +0x18? (cek: group entity di
        // +0x10/+0x18) di-seed keduanya ke F2.
        fabPtr(side, 1, 0x10, 2);
        fabPtr(side, 1, 0x18, 2);
        fabPtr(side, 2, 0x18, 3); // entity matrix
        fabVec(side, 3, 0x00, {1.0f, 0.0f, 0.0f});
        fabVec(side, 3, 0x10, {0.0f, 1.0f, 0.0f});
        fabVec(side, 3, 0x20, {0.0f, 0.0f, 1.0f});
        fabVec(side, 3, 0x30, {10.0f, 20.0f, 30.0f});
        for (int i = 0; i < 16; ++i)
            setPreInt("rand", i, 0x4000 + i * 0x111);
    };
    script(c, {"state "}, {"GetIsTimeInRange[sink]", "asing"},
           "b2 updateofficepeds tidak terlihat",
           [&](int side) {
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c,
           {"PopulationRemovePed[sink](", "state "}, {"asing"},
           "b2 updateofficepeds baru hilang",
           [&](int side) {
               seed(side);
               fab(side, 1)[0x69] = 1; // lastIsVisible
               fabPtr(side, 1, 0x70, 6);
               fabPtr(side, 1, 0x78, 7);
               setPreBool("IsPointerValid", 0, 1);
               setPreBool("IsPointerValid", 1, 0);
               invokeClaim();
               dumpState();
           });
    script(c, {"state "}, {"AddPed[sink]", "asing"},
           "b2 updateofficepeds sudah terlihat",
           [&](int side) {
               seed(side);
               fab(side, 1)[0x68] = 1;
               fab(side, 1)[0x69] = 1;
               invokeClaim();
               dumpState();
           });
    script(c,
           {"AddPed[sink](", "SetTask[sink](", "state "},
           {"asing"}, "b2 updateofficepeds spawn jam kerja",
           [&](int side) {
               seed(side);
               fab(side, 1)[0x68] = 1;
               // Interior F4 dengan 4 info type6.
               fabPtr(side, 1, 0x20, 4);
               fab(side, 4)[0x435] = 4;
               for (int i = 0; i < 4; ++i)
                   fab(side, 4)[0x5B8 + i * 0x28] = 6;
               setPreBool("GetIsTimeInRange", 0, 1);
               setPreInt("FindMIPedSlotForInterior", 0, 100);
               setPreInt("FindMIPedSlotForInterior", 1, 101);
               globPtr(side, 0, 100 * 8, 8);
               globPtr(side, 0, 101 * 8, 8);
               fabI32(side, 8, 0x54, 4); // ped type
               setPreTag("AddPed", 0, 10);
               setPreTag("AddPed", 1, 11);
               fabPtr(side, 10, 0x538, 12);
               fabPtr(side, 11, 0x538, 12);
               setPreTag("CTaskOpNew", 0, 13);
               setPreTag("CTaskOpNew", 1, 13);
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)"}, {"asing"},
           "b2 updateofficepeds reentransi", [&](int side) {
               seed(side);
               fab(side, 1)[0x69] = 1;
               fabPtr(side, 1, 0x70, 6);
               setPreBool("IsPointerValid", 0, 1);
               setPreBool("IsPointerValid", 1, 1);
               setMutate("IsPointerValid", 1, 1,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "b2 updateofficepeds mutasi visible",
           [&](int side) {
               seed(side);
               fab(side, 1)[0x68] = 1;
               fabPtr(side, 1, 0x20, 4);
               fab(side, 4)[0x435] = 4;
               for (int i = 0; i < 4; ++i)
                   fab(side, 4)[0x5B8 + i * 0x28] = 6;
               setPreBool("GetIsTimeInRange", 0, 1);
               setMutate("GetIsTimeInRange", 1, 2, [](int) {
                   fab(g_side, 1)[0x68] = 0;
               });
               invokeClaim();
               dumpState();
           });
}

// UpdatePeds: chain direct-bl UpdateOfficePeds
// (diklaim file ini) + RemovePed (terklaim).
void runUpdatePeds(dt::Ctx& c, const char* mangled) {
    static const CalleeDesc callees[] = {
        {"_ZN15InteriorGroup_c9RemovePedEP4CPed", 0x531968},
        {"_ZN15InteriorGroup_c16UpdateOfficePedsEv",
         0x531AE0}};
    static const GDesc gd[] = {
        {"_ZN10CModelInfo16ms_modelInfoPtrsE", 0xB666E0,
         0x2000, "rev__ZN10CModelInfo16ms_modelInfoPtrsE",
         false, 0x100},
        {"g_interiorMan", 0xC2C588, 0x5340,
         "rev_g_interiorMan", false, 0x40}};
    static const char* sinks[] = {
        "AllocateMatrix", "FindMIPedSlotForInterior",
        "AddPed", "PopulationRemovePed", "SetTask",
        "SetPedDecisionMakerType", "CTaskInteriorBeInOfficeCtor",
        "IsPointerValid", "SetCharCreatedBy", "CTaskOpNew",
        "GetIsTimeInRange", "UpdateMatrix", "MatrixMulVector",
        "rand"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x530968, nullptr, 0,
               callees, 2, gd, 2, sinks, 14, nullptr, 0,
               "b2 updatepeds setup"))
        return;
    g_invokeFn = [] {
        reinterpret_cast<void (*)(void*)>(g_claimFn[g_side])(
            fab(g_side, 1));
    };
    auto seed = [](int side) {
        fabPtr(side, 1, 0x60, 5); // m_pEntryExit
        glob(side, 1)[0x533A] = 1;
        for (int i = 0; i < 16; ++i)
            setPreInt("rand", i, 0x4000 + i * 0x111);
    };
    script(c, {"state "}, {"IsPointerValid[sink]", "asing"},
           "b2 updatepeds tanpa entryexit", [&](int side) {
               seed(side);
               fabPtr(side, 1, 0x60, -1);
               invokeClaim();
               dumpState();
           });
    script(c, {"state IsPointerValid=2 "}, {"asing"},
           "b2 updatepeds hapus ped type bukan office",
           [&](int side) {
               seed(side);
               fab(side, 1)[0x1A] = 1;
               fabPtr(side, 1, 0xF0, 6);
               fabPtr(side, 1, 0xF8, 7);
               setPreBool("IsPointerValid", 0, 1);
               setPreBool("IsPointerValid", 1, 0);
               invokeClaim();
               dumpState();
           });
    script(c, {"PopulationRemovePed[sink](", "state "},
           {"asing"}, "b2 updatepeds office hilang",
           [&](int side) {
               seed(side);
               fab(side, 1)[0x1A] = 2;
               fab(side, 1)[0x69] = 1;
               fabPtr(side, 1, 0x70, 6);
               setPreBool("IsPointerValid", 0, 1);
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)"}, {"asing"},
           "b2 updatepeds reentransi", [&](int side) {
               seed(side);
               fab(side, 1)[0x1A] = 1;
               fabPtr(side, 1, 0xF0, 6);
               setPreBool("IsPointerValid", 0, 1);
               setPreBool("IsPointerValid", 1, 1);
               setMutate("IsPointerValid", 1, 1,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "b2 updatepeds mutasi grouptype", [&](int side) {
               seed(side);
               fab(side, 1)[0x1A] = 1;
               fabPtr(side, 1, 0xF0, 6);
               fab(side, 1)[0x69] = 1;
               fabPtr(side, 1, 0x70, 7);
               setPreBool("IsPointerValid", 0, 1);
               setPreBool("IsPointerValid", 1, 1);
               setMutate("IsPointerValid", 1, 2, [](int) {
                   fab(g_side, 1)[0x1A] = 2;
               });
               invokeClaim();
               dumpState();
           });
}

// CGlass::Render: chain direct-bl Pane::Render
// (diklaim file ini) + RenderHiLight/Shattered/
// Reflection (terklaim) jalan asli.
void runGlassRender(dt::Ctx& c, const char* mangled) {
    static const CalleeDesc callees[] = {
        {"_ZN17CFallingGlassPane6RenderEv", 0x6D06F0},
        {"_ZN6CGlass18RenderHiLightPolysEv", 0x6D0CE0},
        {"_ZN6CGlass20RenderShatteredPolysEv", 0x6D0D84},
        {"_ZN6CGlass21RenderReflectionPolysEv", 0x6D0E44}};
    static const GDesc gd[] = {
        {"_ZN6CGlass11aGlassPanesE", 0xCE1C88, 5400,
         "rev__ZN6CGlass11aGlassPanesE", false, 0x300},
        {"CentersWithTriangle", 0xCE31A0, 40,
         "rev_CentersWithTriangle", false, 0},
        {"TempBufferIndicesStoredHiLight", 0xCE31C8, 4,
         "rev_TempBufferIndicesStoredHiLight", false, 0},
        {"TempBufferIndicesStoredShattered", 0xCE31D0, 4,
         "rev_TempBufferIndicesStoredShattered", false, 0},
        {"TempBufferVerticesStoredHiLight", 0xCE31CC, 4,
         "rev_TempBufferVerticesStoredHiLight", false, 0},
        {"TempBufferVerticesStoredShattered", 0xCE31D4, 4,
         "rev_TempBufferVerticesStoredShattered", false, 0},
        {"TempBufferIndicesStoredReflection", 0xCE31D8, 4,
         "rev_TempBufferIndicesStoredReflection", false, 0},
        {"TempBufferVerticesStoredReflection", 0xCE31DC, 4,
         "rev_TempBufferVerticesStoredReflection", false, 0},
        {"TempVertexBuffer", 0xCFE6F8, 0x20000, "rev_TempVertexBuffer",
         false, 0x400},
        {"TempBufferRenderIndexList", 0xD1E6F8, 0x2000, "rev_TempBufferRenderIndexList", false, 0x100},
        {"TheCamera", 0xBBA8D0, 0xA00, "rev_TheCamera",
         false, 0},
        {"_ZN6CTimer22m_snTimeInMillisecondsE", 0xBDC558, 4,
         "rev__ZN6CTimer22m_snTimeInMillisecondsE", false, 0},
        {"_ZN10CTimeCycle16m_CurrentColoursE", 0xBD75C8, 220,
         "rev__ZN10CTimeCycle16m_CurrentColoursE", false, 0},
        {"gpCrackedGlassTex", 0xCEB210, 8,
         "rev_gpCrackedGlassTex", false, 0},
        {"gpShadowExplosionTex", 0xCEB1E8, 8,
         "rev_gpShadowExplosionTex", false, 0},
        {"gpShadowHeadLightsTex", 0xCEB1F0, 8,
         "rev_gpShadowHeadLightsTex", false, 0}};
    static const char* sinks[] = {
        "RwIm3DTransform", "RwRenderStateSet",
        "RwIm3DRenderIndexedPrimitive", "RwIm3DEnd",
        "CVectorNormalise", "MatrixMulVector"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6D05A0, nullptr, 0,
               callees, 4, gd, 16, sinks, 6, nullptr, 0,
               "b2 glassrender setup"))
        return;
    g_invokeFn = [] {
        reinterpret_cast<void (*)()>(g_claimFn[g_side])();
    };
    auto seed = [](int side) {
        const float centers[10] = {0.13333334f, 0.5f,
                                   0.46666667f, 0.83333331f,
                                   0.36666667f, 0.16666667f,
                                   0.7f,        0.5f,
                                   0.9f,        0.33333334f};
        for (int i = 0; i < 10; ++i)
            globF32(side, 1, i * 4, centers[i]);
        Vec cam{10.0f, 20.0f, 30.0f};
        std::memcpy(glob(side, 10) + 8, &cam, sizeof cam);
        Vec up{0.0f, 0.0f, 1.0f};
        std::memcpy(glob(side, 10) + 0x980, &up, sizeof up);
        globI32(side, 11, 0, 2000);
        for (int off = 0x2A; off <= 0x2E; off += 2)
            *reinterpret_cast<uint16_t*>(glob(side, 12) + off) =
                120;
        globPtr(side, 13, 0, 8);
        globPtr(side, 14, 0, 9);
        globPtr(side, 15, 0, 10);
        setPreBool("RwIm3DTransform", 0, 1);
        setPreBool("RwIm3DTransform", 1, 1);
        setPreBool("RwIm3DTransform", 2, 1);
    };
    auto pane = [](int side, int idx) {
        uint8_t* p = glob(side, 0) + idx * 0x78;
        Vec r{1.0f, 0.0f, 0.0f}, u{0.0f, 1.0f, 0.0f},
            a{0.0f, 0.0f, 1.0f}, t{10.0f, 20.0f, 30.0f};
        std::memcpy(p, &r, 12);
        std::memcpy(p + 0x10, &u, 12);
        std::memcpy(p + 0x20, &a, 12);
        std::memcpy(p + 0x30, &t, 12);
        *reinterpret_cast<int32_t*>(p + 0x68) = 1000;
        *reinterpret_cast<float*>(p + 0x70) = 0.5f;
        p[0x74] = 1;
        p[0x75] = 1; // Active
    };
    script(c, {"state RwRenderStateSet="}, {"asing"},
           "b2 glassrender tanpa pane", [&](int side) {
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c, {"state MatrixMulVector=6 "}, {"asing"},
           "b2 glassrender dua pane", [&](int side) {
               seed(side);
               pane(side, 0);
               pane(side, 2);
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)"}, {"asing"},
           "b2 glassrender reentransi", [&](int side) {
               seed(side);
               pane(side, 0);
               setMutate("RwRenderStateSet", 1, 1,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "b2 glassrender mutasi aktif", [&](int side) {
               seed(side);
               pane(side, 0);
               setMutate("RwRenderStateSet", 1, 2, [](int) {
                   glob(g_side, 0)[0x75] = 0;
               });
               invokeClaim();
               dumpState();
           });
}

// SetupRoadsignAtomic: chain direct-bl
// CreateRoadsignTexture (diklaim file ini);
// callback SetTextureMatCB literal dipanggil
// perekam sekali.
void runSetupRoadsign(dt::Ctx& c, const char* mangled) {
    static const CalleeDesc callees[] = {
        {"_ZN18CCustomRoadsignMgr21CreateRoadsignTextureEPci",
         0x6C9168}};
    static const GDesc gd[] = {
        {"_ZN18CCustomRoadsignMgr11pCharsetTexE", 0xCC7EE0, 8,
         "rev__ZN18CCustomRoadsignMgr11pCharsetTexE", false, 0},
        {"_ZL20pLockedCharsetRaster", 0xCC7EE8, 8,
         "rev__ZL20pLockedCharsetRaster" /* batch46: bukan GLOBAL__N_1 (itu pLocked CarPlate 0xCC7EC8); roadsign asm _ZL 0xCC7EE8 */, true,
         0}};
    static const char* sinks[] = {
        "RwRasterLock", "RwRasterCreate", "RwRasterUnlock",
        "RwRasterDestroy", "RwTextureCreate",
        "RwTextureSetName", "RpGeometryForAllMaterials",
        "StackChkFail", "strncpy"};
    static const char* cbs[] = {
        "_ZL15SetTextureMatCBP10RpMaterialPv"};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6C9574, nullptr, 0,
               callees, 1, gd, 2, sinks, 9, cbs, 1,
               "b2 setuproadsign setup"))
        return;
    g_invokeFn = [] {
        std::strcpy(reinterpret_cast<char*>(fab(g_side, 2)),
                    "AB!");
        void* r = reinterpret_cast<void* (*)(void*, void*,
                                             int)>(
            g_claimFn[g_side])(fab(g_side, 1), fab(g_side, 2),
                               3);
        logRetPtr(r);
    };
    auto seed = [](int side) {
        fabPtr(side, 1, 0x30, 4); // geometry
        for (int i = 0; i < 0x10000; ++i)
            g_charset[i] = (uint8_t)(i * 31 + 7);
        globPtr(side, 0, 0, 5);
        fabPtr(side, 5, 0, 6);
        fabI32(side, 6, 0x24, 64);
        void* locked = g_charset;
        std::memcpy(glob(side, 1), &locked, sizeof locked);
        setPreTag("RwRasterCreate", 0, 7);
        fabI32(side, 7, 0x24, 96);
        setPreTag("RwRasterLock", 0, 8);
        setPreTag("RwTextureCreate", 0, 9);
    };
    script(c,
           {"RpGeometryForAllMaterials[sink](x0=F4+0x0,x1=CB0,"
            "x2=F9+0x0,",
            "ret=F1+0x0", "state "},
           {"asing"}, "b2 setuproadsign penuh",
           [&](int side) {
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c, {"ret=0", "state "},
           {"RpGeometryForAllMaterials[sink]", "asing"},
           "b2 setuproadsign texture gagal", [&](int side) {
               seed(side);
               setPreTag("RwRasterCreate", 0, -1);
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)"}, {"asing"},
           "b2 setuproadsign reentransi", [&](int side) {
               seed(side);
               setPreTag("RwRasterCreate", 1, 7);
               setPreTag("RwRasterLock", 1, 8);
               setPreTag("RwTextureCreate", 1, 9);
               setMutate("RwRasterCreate", 1, 1,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "b2 setuproadsign mutasi geometry", [&](int side) {
               seed(side);
               setMutate("RwTextureCreate", 1, 2, [](int) {
                   fabPtr(g_side, 1, 0x30, 10);
               });
               invokeClaim();
               dumpState();
           });
}

} // namespace batch2world
DT_TEST(batch2world, b2_shadowcamera_dtor, "_ZN13CShadowCameraD1Ev", "_ZN13CShadowCameraD2Ev") {
    batch2world::runShadowCameraDtor(c, "_ZN13CShadowCameraD1Ev", "_ZN13CShadowCameraD2Ev");
}
DT_TEST(batch2world, b2_draw_border, "_ZN15CRealTimeShadow23DrawBorderAroundTextureERK6RwRGBA") {
    batch2world::runDrawBorder(c, "_ZN15CRealTimeShadow23DrawBorderAroundTextureERK6RwRGBA");
}
DT_TEST(batch2world, b2_glass_update, "_ZN6CGlass6UpdateEv") {
    batch2world::runGlassUpdate(c, "_ZN6CGlass6UpdateEv");
}
DT_TEST(batch2world, b2_render_stuff, "_ZN12RenderBuffer19RenderStuffInBufferEv") {
    batch2world::runRenderStuff(c, "_ZN12RenderBuffer19RenderStuffInBufferEv");
}
DT_TEST(batch2world, b2_shop_shelf, "_ZN10Interior_c17Shop_AddShelfInfoEiii") {
    batch2world::runShopShelf(c, "_ZN10Interior_c17Shop_AddShelfInfoEiii");
}
DT_TEST(batch2world, b2_lounge_sofa, "_ZN10Interior_c18Lounge_AddSofaInfoEiiP7CEntity") {
    batch2world::runLoungeSofa(c, "_ZN10Interior_c18Lounge_AddSofaInfoEiiP7CEntity");
}
DT_TEST(batch2world, b2_marker_update_z, "_ZN9C3dMarker17UpdateZCoordinateE7CVectorf") {
    batch2world::runUpdateZ(c, "_ZN9C3dMarker17UpdateZCoordinateE7CVectorf");
}
DT_TEST(batch2world, b2_interior_group_setup, "_ZN15InteriorGroup_c5SetupEv") {
    batch2world::runInteriorGroupSetup(c, "_ZN15InteriorGroup_c5SetupEv");
}
DT_TEST(batch2world, b2_furniture_init, "_ZN18FurnitureManager_c4InitEv") {
    batch2world::runFurnitureInit(c, "_ZN18FurnitureManager_c4InitEv");
}
DT_TEST(batch2world, b2_clouds_init, "_ZN7CClouds4InitEv") {
    batch2world::runCloudsInit(c, "_ZN7CClouds4InitEv");
}
DT_TEST(batch2world, b2_plane_trails_render, "_ZN12CPlaneTrails6RenderEv") {
    batch2world::runPlaneTrails(c, "_ZN12CPlaneTrails6RenderEv");
}
DT_TEST(batch2world, b2_setup_back_buffer, "_ZN12CPostEffects21SetupBackBufferVertexEv") {
    batch2world::runSetupBackBuffer(c, "_ZN12CPostEffects21SetupBackBufferVertexEv");
}
DT_TEST(batch2world, b2_specialfx_init, "_ZN10CSpecialFX4InitEv") {
    batch2world::runSpecialFXInit(c, "_ZN10CSpecialFX4InitEv");
}
DT_TEST(batch2world, b2_do_sun_and_moon, "_ZN8CCoronas12DoSunAndMoonEv") {
    batch2world::runDoSunAndMoon(c, "_ZN8CCoronas12DoSunAndMoonEv");
}
DT_TEST(batch2world, b2_find_closest_interior, "_ZN15InteriorGroup_c23FindClosestInteriorInfoEi7CVectorfPP14InteriorInfo_tPP10Interior_cPf") {
    batch2world::runFindClosest(c, "_ZN15InteriorGroup_c23FindClosestInteriorInfoEi7CVectorfPP14InteriorInfo_tPP10Interior_cPf");
}
DT_TEST(batch2world, b2_add_marker, "_ZN9C3dMarker9AddMarkerEytfhhhhtfs") {
    batch2world::runAddMarker(c, "_ZN9C3dMarker9AddMarkerEytfhhhhtfs");
}
DT_TEST(batch2world, b2_render_refl_buffer, "_ZN8CMirrors16RenderReflBufferEb") {
    batch2world::runRenderRefl(c, "_ZN8CMirrors16RenderReflBufferEb");
}
DT_TEST(batch2world, b2_mirrors_create_buffer, "_ZN8CMirrors12CreateBufferEv") {
    batch2world::runCreateBuffer(c, "_ZN8CMirrors12CreateBufferEv");
}
DT_TEST(batch2world, b2_add_pickups, "_ZN10Interior_c10AddPickupsEv") {
    batch2world::runAddPickups(c, "_ZN10Interior_c10AddPickupsEv");
}
DT_TEST(batch2world, b2_calc_exit_pts, "_ZN10Interior_c11CalcExitPtsEv") {
    batch2world::runCalcExitPts(c, "_ZN10Interior_c11CalcExitPtsEv");
}
DT_TEST(batch2world, b2_get_bounding_box, "_ZN10Interior_c14GetBoundingBoxEP17FurnitureEntity_cP7CVector") {
    batch2world::runGetBoundingBox(c, "_ZN10Interior_c14GetBoundingBoxEP17FurnitureEntity_cP7CVector");
}
DT_TEST(batch2world, b2_moving_fog_update, "_ZN7CClouds16MovingFog_UpdateEv") {
    batch2world::runMovingFogUpdate(c, "_ZN7CClouds16MovingFog_UpdateEv");
}
DT_TEST(batch2world, b2_posteffects_fog, "_ZN12CPostEffects3FogEv") {
    batch2world::runFog(c, "_ZN12CPostEffects3FogEv");
}
DT_TEST(batch2world, b2_generate_panes, "_ZN6CGlass22GeneratePanesForWindowEj7CVectorS0_S0_S0_S0_fbbib") {
    batch2world::runGeneratePanes(c, "_ZN6CGlass22GeneratePanesForWindowEj7CVectorS0_S0_S0_S0_fbbib");
}
DT_TEST(batch2world, b2_store_rt_shadow, "_ZN8CShadows19StoreRealTimeShadowEP9CPhysicalffffff") {
    batch2world::runStoreRTShadow(c, "_ZN8CShadows19StoreRealTimeShadowEP9CPhysicalffffff");
}
DT_TEST(batch2world, b2_render_extra_shadows, "_ZN8CShadows24RenderExtraPlayerShadowsEv") {
    batch2world::runRenderExtraShadows(c, "_ZN8CShadows24RenderExtraPlayerShadowsEv");
}
DT_TEST(batch2world, b2_marker_render, "_ZN9C3dMarker6RenderEv") {
    batch2world::runMarkerRender(c, "_ZN9C3dMarker6RenderEv");
}
DT_TEST(batch2world, b2_stream_one_new_car, "_ZN10CStreaming15StreamOneNewCarEv") {
    batch2world::runStreamOneNewCar(c, "_ZN10CStreaming15StreamOneNewCarEv");
}
DT_TEST(batch2world, b2_pane_render, "_ZN17CFallingGlassPane6RenderEv") {
    batch2world::runPaneRender(c, "_ZN17CFallingGlassPane6RenderEv");
}
DT_TEST(batch2world, b2_bright_lights_render, "_ZN13CBrightLights6RenderEv") {
    batch2world::runBrightLights(c, "_ZN13CBrightLights6RenderEv");
}
DT_TEST(batch2world, b2_coronas_reflections, "_ZN8CCoronas17RenderReflectionsEv") {
    batch2world::runCoronasReflections(c, "_ZN8CCoronas17RenderReflectionsEv");
}
DT_TEST(batch2world, b2_create_roadsign_texture, "_ZN18CCustomRoadsignMgr21CreateRoadsignTextureEPci") {
    batch2world::runCreateRoadsign(c, "_ZN18CCustomRoadsignMgr21CreateRoadsignTextureEPci");
}
DT_TEST(batch2world, b2_render_mirror_buffer, "_ZN8CMirrors18RenderMirrorBufferEb") {
    batch2world::runRenderMirrorBuffer(c, "_ZN8CMirrors18RenderMirrorBufferEb");
}
DT_TEST(batch2world, b2_unfurnish, "_ZN10Interior_c9UnfurnishEv") {
    batch2world::runUnfurnish(c, "_ZN10Interior_c9UnfurnishEv");
}
DT_TEST(batch2world, b2_delete_all_rw_objects, "_ZN10CStreaming18DeleteAllRwObjectsEv") {
    batch2world::runDeleteAllRw(c, "_ZN10CStreaming18DeleteAllRwObjectsEv");
}
DT_TEST(batch2world, b2_interior_exit, "_ZN10Interior_c4ExitEv") {
    batch2world::runInteriorExit(c, "_ZN10Interior_c4ExitEv");
}
DT_TEST(batch2world, b2_update_office_peds, "_ZN15InteriorGroup_c16UpdateOfficePedsEv") {
    batch2world::runUpdateOfficePeds(c, "_ZN15InteriorGroup_c16UpdateOfficePedsEv");
}
DT_TEST(batch2world, b2_update_peds, "_ZN15InteriorGroup_c10UpdatePedsEv") {
    batch2world::runUpdatePeds(c, "_ZN15InteriorGroup_c10UpdatePedsEv");
}
DT_TEST(batch2world, b2_glass_render, "_ZN6CGlass6RenderEv") {
    batch2world::runGlassRender(c, "_ZN6CGlass6RenderEv");
}
DT_TEST(batch2world, b2_setup_roadsign_atomic, "_ZN18CCustomRoadsignMgr19SetupRoadsignAtomicEP8RpAtomicPci") {
    batch2world::runSetupRoadsign(c, "_ZN18CCustomRoadsignMgr19SetupRoadsignAtomicEP8RpAtomicPci");
}

// ---------------------------------------------------------- audit
// Klaim file ini: 41 simbol / 40 case /
// 22472 byte badan ledger, semua World/Streaming
// status reversed dan belum terklaim regex DT_TEST
// sebelum file ini (audit sendiri HEAD 3bdd362:
// sisa 168 baris / 129.652 byte; header batch1
// menyebut 170, selisih 2 klaim lintas-slice batch
// lain). Sesudah file ini sisa 127 baris.
// Callee direct-bl jalan asli diungkapkan per case
// di komentar run-function; chain callee yang
// diklaim file ini sendiri (Unfurnish, PaneRender,
// CreateRoadsignTexture, UpdateOfficePeds) disebut
// eksplisit dan tidak disebut verified. Isi
// seberang sink PLT/GOT tidak diklaim.
// Ditolak per simbol tetap tidak diklaim:
// CPlayerSkin::Shutdown, RemoveRefsForAtomic,
// RasterCreatePostEffects, NightVisionSetLights,
// InfraredVision*Lights*, CSkidmarks::Shutdown,
// SetCustomCarPlateCB/AfterUpgradeCB,
// Interior_c::Furnish, SetRenderModeForShadowType,
// CGridRef::Init, RenderFrontendSkinEdit,
// RemoveEscalatorsForEntity, MakeSpaceFor,
// LoadZoneVehicle, LoadSceneCollision,
// GetDiscInDrive, RequestSpecialChar. Gate/skeleton
// tail biasa (Render_BeforeClouds, PostEffects
// Initialise) dilewati.
// BELUM TERBUKTI: file ini hanya compile-check
// NDK android26; belum dijalankan di perangkat
// (ADB offline), verified tidak naik dari file ini.
// Catatan jujur: DeleteAllRwObjects tanpa sink
// bernama sehingga mutasi/reentransi perekam tidak
// diterapkan (virtual recorder saja); beberapa
// global prefix di-seed sebagian (snapshot prefix),
// handler sink semantik adalah fabrikasi yang
// dinyatakan di header, bukan isi seberang sink.
