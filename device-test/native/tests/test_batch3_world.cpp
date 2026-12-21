// Differential A/B batch3 World/Streaming:
// sudut direct-bl -- badan dengan direct-bl/
// tail-direct ke callee verified/terklaim yang
// jalan asli kedua sisi (orig callee di DSO orig,
// rev callee di DSO rev, tidak diganti perekam),
// sink PLT/GOT seberang callee (dan sink PLT badan
// klaim sendiri) direkam GOT kedua DSO, oracle
// log+state persis, callee diungkapkan di audit
// akhir file. Rincian klaim, audit, dan daftar
// ditolak ada di akhir file sesudah semua case
// (header ringkas di sini agar angka final satu
// sumber).
//
// Pola oracle bersama: satu perekam generik per
// sink (trampolin template per indeks sink;
// argumen integer x0-x7 + stack x8, float s0-s7
// dicatat ternormalisasi: tag fabrikasi/global/
// callback/vtable/string DSO/stack, float persis
// bit). Return sink preset per panggilan
// (tag fabrikasi/int/float/bool/vec) kecuali
// handler semantik yang dinyatakan eksplisit di
// bawah (libc nyata termasuk strcpy, CRGBA/CMatrix/
// CVector, CalcScreenCoors, FindGroundZ,
// GetBonePosition, RenderStateGet, TransformPoints
// identitas, GetModelInfo, AllocateMatrix,
// UpdateMatrix, callback literal opsional, dan
// handler interior batch3: placefurn/onwall/
// incorner/findempty/randomtile/tilecentre/
// matctor/mattranslate/multiply3x3). Isi seberang
// sink tidak diklaim; gate/skeleton tidak diklaim.
// Global badan+closure di-seed nol + fixup per
// skrip kedua sisi, disimpan/dipulihkan utuh
// (snapshot hash prefix untuk global besar);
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

namespace batch3world {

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
constexpr size_t kFabSize = 0x1000;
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
    // batch49: batch48 (int64_t)v > -0x10000 benar untuk
    // SEMUA pointer normal -> ptrTag selalu desimal mentah,
    // batch3world 0/39. Negatif kecil saja yang int.
    if (v < 0x10000 || v >= (uintptr_t)-0x10000)
        return num((long long)(int64_t)v);
    // batch50 TERAMATI A/B: int32 negatif kecil di
    // w-register zero-extended (0xFFFFFFFC=-4) lolos
    // cek di atas -> asingfffffffc (shop_counter,
    // furnish_bedroom).
    if ((v >> 32) == 0 && (int32_t)v < 0 &&
        (int32_t)v >= -0x10000)
        return num((long long)(int32_t)v);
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
        if (!code &&
            (w == reinterpret_cast<uintptr_t>(g_vt) ||
             // batch48: byteMap pool di fab byte-array
             // menimpa 2 byte rendah vptr seedAll.
             (w ^ reinterpret_cast<uintptr_t>(g_vt)) < 0x10000))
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
    ldexp_, stackfail, placefurn, onwall, incorner,
    findempty, randomtile, tilecentre, matctor,
    mattranslate, strcpy_, multiply3x3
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

    {"_ZN18FurnitureManager_c12GetFurnitureEiish", "GetFurniture", 0x52ac58, 5, 0, 0, Ret::I, Handler::ptr},
    {"_ZN18FurnitureManager_c11GetRandomIdEiih", "GetRandomId", 0x52ac90, 4, 0, 0, Ret::I, Handler::int_},
    {"_ZN10Interior_c11PlaceObjectEhP11Furniture_cffff", "PlaceObjectSink", 0x52dc48, 3, 4, 0, Ret::I, Handler::ptr},
    {"_ZN10Interior_c14PlaceFurnitureEP11Furniture_ciifiiPiS2_h", "PlaceFurnitureSink", 0x52cfdc, 8, 1, 1, Ret::I, Handler::placefurn},
    {"_ZN10Interior_c20PlaceFurnitureOnWallEiiifiiiiPiS0_S0_S0_S0_S0_", "PlaceOnWallSink", 0x52d810, 8, 1, 6, Ret::I, Handler::onwall},
    // batch53 TERAMATI disasm FurnishLounge 0x53292C..:
    // out pertama (&corner) di x7, empat out berikut di
    // stack; spec lama 7/5 membuat handler menulis lewat
    // st[4] sampah (crash orig lounge sebelum sink).
    {"_ZN10Interior_c22PlaceFurnitureInCornerEiiifiiiPiS0_S0_S0_S0_", "PlaceInCornerSink", 0x52da70, 8, 1, 4, Ret::I, Handler::incorner},
    {"_ZN10Interior_c14SetTilesStatusEiiiiih", "SetTilesStatus", 0x52d724, 7, 0, 0, Ret::V, Handler::none},
    {"_ZN10Interior_c14SetCornerTilesEiiih", "SetCornerTiles", 0x52dfd8, 5, 0, 0, Ret::V, Handler::none},
    {"_ZN10Interior_c9AddGotoPtEiiff", "AddGotoPt", 0x52e9b0, 3, 2, 0, Ret::V, Handler::none},
    {"_ZN10Interior_c13GetTileStatusEii", "GetTileStatus", 0x52cdb0, 3, 0, 0, Ret::I, Handler::int_},
    {"_ZN10Interior_c16GetNumEmptyTilesEiiii", "GetNumEmptyTiles", 0x52e570, 5, 0, 0, Ret::I, Handler::int_},
    {"_ZN10Interior_c14FindEmptyTilesEiiPiS0_", "FindEmptyTiles", 0x52e840, 5, 0, 0, Ret::I, Handler::findempty},
    {"_ZN10Interior_c13GetRandomTileEiPiS0_", "GetRandomTile", 0x52e760, 4, 0, 0, Ret::V, Handler::randomtile},
    {"_ZN10Interior_c13GetTileCentreEffP5RwV3d", "GetTileCentre", 0x52cd4c, 2, 2, 0, Ret::V, Handler::tilecentre},
    {"_ZN10Interior_c4ExitEv", "InteriorExitSink", 0x52c5a8, 1, 0, 0, Ret::V, Handler::none},
    {"_ZN17InteriorManager_c20ReturnInteriorToPoolEP10Interior_c", "ReturnInteriorToPool", 0x534ce4, 2, 0, 0, Ret::V, Handler::none},
    {"_ZN17InteriorManager_c28HasInteriorHadStealDataSetupEP10Interior_c", "HasStealDataSetup", 0x5344d8, 2, 0, 0, Ret::I, Handler::bool_},
    {"_ZN17InteriorManager_c21FindStealableObjectIdEii7CVector", "FindStealableObjectId", 0x534528, 3, 3, 0, Ret::I, Handler::int_},
    {"_ZN6List_c11GetNumItemsEv", "ListGetNumItems", 0x43d894, 1, 0, 0, Ret::I, Handler::int_},
    {"_ZN6List_c10RemoveHeadEv", "ListRemoveHead", 0x43d840, 1, 0, 0, Ret::I, Handler::ptr},
    {"_ZN6List_c7AddItemEP10ListItem_c", "ListAddItem", 0x43d7d4, 2, 0, 0, Ret::I, Handler::int_},
    {"_ZN6List_c10RemoveItemEP10ListItem_c", "ListRemoveItem2", 0x43d804, 2, 0, 0, Ret::I, Handler::int_},
    {"_ZN7CMatrixC1EP11RwMatrixTagb", "CMatrixCtor", 0x53731c, 3, 0, 0, Ret::V, Handler::matctor},
    {"_ZN7CMatrix12SetTranslateEfff", "CMatrixSetTranslate", 0x537868, 1, 3, 0, Ret::V, Handler::mattranslate},
    {"_ZN7CMatrix7RotateZEf", "CMatrixRotateZ", 0x537d88, 1, 1, 0, Ret::V, Handler::none},
    {"_ZN9CBuildingnwEm", "CBuildingNew", 0x33ab00, 1, 0, 0, Ret::I, Handler::ptr},
    {"_ZN9CBuildingC1Ev", "CBuildingCtor", 0x33aab4, 1, 0, 0, Ret::V, Handler::none},
    {"_ZN7CObjectnwEm", "CObjectNew", 0x53c0c0, 1, 0, 0, Ret::I, Handler::ptr},
    {"_ZN7CObjectC1Eib", "CObjectCtor", 0x53bc64, 3, 0, 0, Ret::V, Handler::none},
    {"_ZN10CPlaceable9SetMatrixERK7CMatrix", "SetMatrix", 0x4ebf5c, 2, 0, 0, Ret::V, Handler::none},
    {"_ZN6CWorld3AddEP7CEntity", "CWorldAdd", 0x507518, 1, 0, 0, Ret::V, Handler::none},
    {"_ZN10CStreaming21StreamPedsForInteriorEi", "StreamPedsForInterior", 0x39b948, 1, 0, 0, Ret::V, Handler::none},
    {"_ZN22CTaskInteriorBeInHouseC1EP15InteriorGroup_c", "TaskBeInHouseCtor", 0x640a40, 2, 0, 0, Ret::V, Handler::none},
    {"_ZN21CTaskInteriorBeInShopC1EP15InteriorGroup_c", "TaskBeInShopCtor", 0x6410c0, 2, 0, 0, Ret::V, Handler::none},
    {"_ZN23CTaskInteriorShopKeeperC1EP15InteriorGroup_ch", "TaskShopKeeperCtor", 0x641384, 3, 0, 0, Ret::V, Handler::none},
    {"_ZNK4CPed7IsAliveEv", "PedIsAlive", 0x59afc8, 1, 0, 0, Ret::I, Handler::bool_},
    {"_ZN9CPathFind14RemoveInteriorEj", "PathRemoveInterior", 0x3e1cac, 2, 0, 0, Ret::V, Handler::none},
    {"_ZN12CAnimManager18RemoveAnimBlockRefEi", "RemoveAnimBlockRef", 0x4688d4, 1, 0, 0, Ret::V, Handler::none},
    {"_ZN9CPopCycle25PickGangToCreateMembersOfEv", "PickGang", 0x5ca528, 0, 0, 0, Ret::I, Handler::int_},
    {"_ZN11CPopulation20ChooseGangOccupationEi", "ChooseGangOccupation", 0x5d0088, 1, 0, 0, Ret::I, Handler::int_},
    {"_ZN17CScriptsForBrains48StartOrRequestNewStreamedScriptBrainWithThisNameEPKcP7CEntitya", "StartScriptBrain", 0x3f99b0, 4, 0, 0, Ret::V, Handler::none},
    {"_ZN9CPathFind21AreNodesLoadedForAreaEffff", "AreNodesLoaded", 0x3e09ac, 1, 4, 0, Ret::I, Handler::bool_},
    {"_ZN9CPathFind16StartNewInteriorEj", "StartNewInterior", 0x3e0d68, 2, 0, 0, Ret::V, Handler::none},
    {"_ZN9CPathFind20AddNodeToNewInteriorEfffbaaaaaa", "AddNodeToNewInterior", 0x3e0dc8, 8, 3, 0, Ret::I, Handler::int_},
    {"_ZN9CPathFind15AddInteriorLinkEii", "AddInteriorLink", 0x3e0e54, 3, 0, 0, Ret::V, Handler::none},
    {"_ZN9CPathFind37FindNearestExteriorNodeToInteriorNodeEi", "FindNearestExteriorNode", 0x3e0fcc, 2, 0, 0, Ret::I, Handler::int_},
    {"_ZN9CPathFind29AddInteriorLinkToExternalNodeEi12CNodeAddress", "AddLinkToExternalNode", 0x3e0ed0, 3, 0, 0, Ret::V, Handler::none},
    {"_ZN9CPathFind19RemoveInteriorLinksEi", "RemoveInteriorLinks", 0x3e0f04, 2, 0, 0, Ret::V, Handler::none},
    {"_ZN9CPathFind19CompleteNewInteriorEP12CNodeAddress", "CompleteNewInterior", 0x3e124c, 2, 0, 0, Ret::V, Handler::none},
    {"_ZN14SurfaceInfos_c7IsGlassEj", "IsGlassSurface", 0x501bdc, 2, 0, 0, Ret::I, Handler::bool_},
    {"_ZN10CCollision23CalculateTrianglePlanesEP9CColModel", "CalculateTrianglePlanes", 0x39c40c, 1, 0, 0, Ret::V, Handler::none},
    {"_ZN10CCollision18TestSphereTriangleERK10CColSpherePK7CVectorRK12CColTriangleRK17CColTrianglePlane", "TestSphereTriangle", 0x39ce4c, 4, 0, 0, Ret::I, Handler::bool_},
    {"_ZN7CEntity11GetColModelEv", "GetColModel", 0x4cdcdc, 1, 0, 0, Ret::I, Handler::ptr},
    {"_Z11Multiply3x3RK7CMatrixRK7CVector", "Multiply3x3", 0x538ef0, 2, 0, 0, Ret::E, Handler::multiply3x3},
    {"_Z12CdStreamOpenPKcb", "CdStreamOpen", 0x38af9c, 2, 0, 0, Ret::I, Handler::int_},
    {"_ZN9CTxdStore9RemoveTxdEi", "RemoveTxd", 0x6f9130, 1, 0, 0, Ret::V, Handler::none},
    {"_ZN9CColStore9RemoveColEi", "RemoveCol", 0x3a5688, 1, 0, 0, Ret::V, Handler::none},
    {"_ZN9CIplStore9RemoveIplEi", "RemoveIpl", 0x33b320, 1, 0, 0, Ret::V, Handler::none},

    {"_ZN9CPathFind18UnLoadPathFindDataEi", "UnLoadPathFindData", 0x3dba68, 2, 0, 0, Ret::V, Handler::none},
    {"_ZN12CAnimManager15RemoveAnimBlockEi", "RemoveAnimBlock", 0x4687d4, 1, 0, 0, Ret::V, Handler::none},
    {"_ZN16CStreamedScripts30RemoveStreamedScriptFromMemoryEi", "RemoveStreamedScript", 0x3ffacc, 2, 0, 0, Ret::V, Handler::none},
    {"_Z22RpClumpGtaCancelStreamv", "RpClumpGtaCancelStream", 0x6f4e38, 0, 0, 0, Ret::V, Handler::none},
    {"_ZN9CPopCycle30IsPedAppropriateForCurrentZoneEi", "IsPedAppropriate", 0x5cb0b4, 1, 0, 0, Ret::I, Handler::bool_},
    {"_ZN7CEntity9IsVisibleEv", "EntityIsVisible", 0x4cd2b0, 1, 0, 0, Ret::I, Handler::bool_},
    {"strcpy", "strcpySink", 0x0, 2, 0, 0, Ret::I, Handler::strcpy_},
    // batch49: AddInteriorInfo rev ter-inline di
    // Lounge_AddTV (orig PLT sink) -> badan asli kedua
    // sisi, transform direkam simetris. Tanpa ini rev
    // masuk dispatch vtable RwV3dTransformPoints rev
    // (global engine null) -> crash lounge_tv/lounge.
    {"_Z21RwV3dTransformVectorsP5RwV3dPKS_iPK11RwMatrixTag", "RwV3dTransformVectors", 0x2823dc, 4, 0, 0, Ret::I, Handler::xformpts},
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
    uint64_t st[8];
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
        // batch50: x8 ditangkap sesudah prolog recorder,
        // bisa sampah dekat stack (crash rev PlaceObject
        // sesudah CMatrixRotateZ, A/B batch49). Tulis
        // hanya bila x8 di jendela frame pemanggil.
        char marker = 0;
        uintptr_t sp = reinterpret_cast<uintptr_t>(&marker);
        bool sretOk = a.x8 < sp && a.x8 + 0x10000 > sp;
        if (sretOk && a.x[0] && a.x[1]) {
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

    case Handler::placefurn: {
        void* p = retPtr(sink);
        int w = 0, d = 0;
        if (p && a.x[1]) {
            const unsigned char* f =
                reinterpret_cast<const unsigned char*>(a.x[1]);
            int fw = f[0x14], fd = f[0x15];
            if (((int)a.x[5] | 2) == 3) { w = fd; d = fw; }
            else { w = fw; d = fd; }
            if (!w) w = 2;
            if (!d) d = 1;
        }
        if (a.x[6]) *reinterpret_cast<int*>(a.x[6]) = w;
        if (a.x[7]) *reinterpret_cast<int*>(a.x[7]) = d;
        a.retI = reinterpret_cast<uint64_t>(p);
        break;
    }
    case Handler::onwall: {
        void* p = retPtr(sink);
        // batch51: tulis out selalu. FurnishBedroom orig
        // membaca dir/along stack tak terinit sesudah
        // PlaceOnWall null (disasm 0x52ED74, A/B varian
        // wall=124/asing); handler null-tanpa-tulis =
        // UB fixture, bukan perilaku klaim.
        if (true) {
            int vals[6] = {(int)a.x[5] == -1 ? 1 : (int)a.x[5],
                           (int)a.x[6] == -1 ? 2 : (int)a.x[6],
                           1, 1, 2, 1};
            for (int i = 0; i < 6; ++i)
                if (a.st[i])
                    *reinterpret_cast<int*>(a.st[i]) = vals[i];
        }
        a.retI = reinterpret_cast<uint64_t>(p);
        break;
    }
    case Handler::incorner: {
        void* p = retPtr(sink);
        if (p) {
            int vals[5] = {(int)a.x[5] == -1 ? 0 : (int)a.x[5],
                           0, 2, 2, 1};
            if (a.x[7])
                *reinterpret_cast<int*>(a.x[7]) = vals[0];
            for (int i = 0; i < 4; ++i)
                if (a.st[i])
                    *reinterpret_cast<int*>(a.st[i]) = vals[i + 1];
        }
        a.retI = reinterpret_cast<uint64_t>(p);
        break;
    }
    case Handler::findempty:
        if (g_pre.retBool[sink][ci]) {
            if (a.x[3]) *reinterpret_cast<int*>(a.x[3]) = 2;
            if (a.x[4]) *reinterpret_cast<int*>(a.x[4]) = 3;
        }
        a.retI = g_pre.retBool[sink][ci] ? 1 : 0;
        break;
    case Handler::randomtile:
        if (a.x[2]) *reinterpret_cast<int*>(a.x[2]) = 2;
        if (a.x[3]) *reinterpret_cast<int*>(a.x[3]) = 3;
        break;
    case Handler::tilecentre:
        if (a.x[1]) *asVec(a.x[1]) = g_pre.retVec[sink][ci];
        break;
    case Handler::matctor:
        if (a.x[0]) {
            unsigned char* m =
                reinterpret_cast<unsigned char*>(a.x[0]);
            if (a.x[1]) std::memcpy(m, (const void*)a.x[1], 0x40);
            *reinterpret_cast<uint64_t*>(m + 0x40) = a.x[1];
            *reinterpret_cast<uint32_t*>(m + 0x48) =
                a.x[2] ? 1u : 0u;
        }
        break;
    case Handler::mattranslate:
        if (a.x[0]) {
            float* f = reinterpret_cast<float*>(a.x[0] + 0x30);
            f[0] = argF(a, 0); f[1] = argF(a, 1); f[2] = argF(a, 2);
        }
        break;
    case Handler::strcpy_: {
        char* d = (char*)a.x[0];
        const char* s = (const char*)a.x[1];
        if (d && s) {
            size_t i = 0;
            while ((d[i] = s[i]) != 0) ++i;
        }
        a.retI = a.x[0];
        break; }
    case Handler::multiply3x3: {
        const float* m = reinterpret_cast<const float*>(a.x[0]);
        Vec v = *asVec(a.x[1]);
        a.retE = {m[0] * v.x + m[4] * v.y + m[8] * v.z,
                  m[1] * v.x + m[5] * v.y + m[9] * v.z,
                  m[2] * v.x + m[6] * v.y + m[10] * v.z};
        break;
    }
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
        // batch48: PlaceFurniture arg stack terakhir
        // uint8 flag; byte atas slot stack sampah
        // caller (AAPCS) -> bandingkan selebar tipe.
        uint64_t stv = a.st[i];
        if (i == 0 &&
            std::strcmp(sd.shortName, "PlaceFurnitureSink") == 0)
            stv &= 0xFF;
        line += ",st" + num(i) + "=" +
                ptrTag(reinterpret_cast<const void*>(stv));
    }
    if (sd.ret == Ret::I)
        line += ",ret=" +
                ptrTag(reinterpret_cast<const void*>(a.retI));
    else if (sd.ret == Ret::F)
        line += ",ret=" + fhex(a.retF);
    else if (sd.ret == Ret::E)
        line += ",ret=" + vecTag(a.retE);
    else if (sd.ret == Ret::M)
        // batch50: sret x8 artefak capture (orig NULL,
        // rev stack pada panggilan sama) -> label tetap.
        line += ",sret=sret";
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
                    double d7, uint64_t st0, uint64_t st1,
                    uint64_t st2, uint64_t st3, uint64_t st4,
                    uint64_t st5, uint64_t st6, uint64_t st7) {
    RecArgs a;
    a.x[0] = x0; a.x[1] = x1; a.x[2] = x2; a.x[3] = x3;
    a.x[4] = x4; a.x[5] = x5; a.x[6] = x6; a.x[7] = x7;
    a.d[0] = d0; a.d[1] = d1; a.d[2] = d2; a.d[3] = d3;
    a.d[4] = d4; a.d[5] = d5; a.d[6] = d6; a.d[7] = d7;
    a.st[0] = st0; a.st[1] = st1; a.st[2] = st2;
    a.st[3] = st3; a.st[4] = st4; a.st[5] = st5;
    a.st[6] = st6; a.st[7] = st7;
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
        double d5, double d6, double d7, uint64_t st0, uint64_t st1, \
        uint64_t st2, uint64_t st3, uint64_t st4, uint64_t st5,     \
        uint64_t st6, uint64_t st7
#define REC_CAPTURE                                                    \
    captureArgs<I>(x0, x1, x2, x3, x4, x5, x6, x7, d0, d1, d2, d3,   \
                   d4, d5, d6, d7, st0, st1, st2, st3, st4, st5, st6, st7)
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
            h == Handler::sscanf_ || h == Handler::strcpy_) {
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
        REC_CASE(123) REC_CASE(124) REC_CASE(125) REC_CASE(126) REC_CASE(127) REC_CASE(128) REC_CASE(129) REC_CASE(130)
        REC_CASE(131) REC_CASE(132) REC_CASE(133) REC_CASE(134) REC_CASE(135) REC_CASE(136) REC_CASE(137) REC_CASE(138)
        REC_CASE(139) REC_CASE(140) REC_CASE(141) REC_CASE(142) REC_CASE(143) REC_CASE(144) REC_CASE(145) REC_CASE(146)
        REC_CASE(147) REC_CASE(148) REC_CASE(149) REC_CASE(150) REC_CASE(151) REC_CASE(152) REC_CASE(153) REC_CASE(154)
        REC_CASE(155) REC_CASE(156) REC_CASE(157) REC_CASE(158) REC_CASE(159) REC_CASE(160) REC_CASE(161) REC_CASE(162)
        REC_CASE(163) REC_CASE(164) REC_CASE(165) REC_CASE(166) REC_CASE(167) REC_CASE(168) REC_CASE(169) REC_CASE(170)
        REC_CASE(171) REC_CASE(172) REC_CASE(173) REC_CASE(174) REC_CASE(175) REC_CASE(176) REC_CASE(177) REC_CASE(178)
        REC_CASE(179) REC_CASE(180) REC_CASE(181) REC_CASE(182) REC_CASE(183) REC_CASE(184) REC_CASE(185) REC_CASE(186)
        REC_CASE(187) REC_CASE(188)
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
    // batch52: register di luar signature virtual
    // bukan oracle (x2/x3 sampah caller tercatat
    // "asing" dan menggagalkan case yang lognya
    // sama, mis. Virt7 SetModelIndexNoCreate dan
    // Virt9 DeleteRwObject). x1 hanya bermakna
    // untuk slot 3 Add(CRect&), 5 SetIsStatic,
    // 6 SetModelIndex, 7 SetModelIndexNoCreate;
    // snapshot state tetap dibandingkan penuh.
    const bool x1Arg = (I == 3 || I == 5 || I == 6 || I == 7);
    // batch53 TERAMATI disasm RemoveModel 0x39205C:
    // slot 5 pada modelInfo = GetModelType() tanpa
    // argumen (x1 sampah, asing di delete_behind);
    // slot 5 entitas = SetIsStatic(bool). Nilai >1
    // bukan bool -> placeholder; bool dimask selebar
    // tipe agar bit atas register tak jadi oracle.
    const bool x1Show = x1Arg && !(I == 5 && x1 > 1);
    const uint64_t x1Val = I == 5 ? (x1 & 0xFF) : x1;
    out("Virt" + num(I) + "[sink](x0=" +
        ptrTag(reinterpret_cast<const void*>(x0)) +
        ",x1=" +
        (x1Show ? ptrTag(reinterpret_cast<const void*>(x1Val))
                : std::string("-")) +
        ",ret=" + ptrTag(reinterpret_cast<const void*>(ret)) +
        "," + snap() + ")");
    (void)x2; (void)x3;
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
    void restore() {
        for (auto& p : patches) p.restore();
    }
    ~Sides() { restore(); }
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

// batch48: crash guard per sisi. Tanpa ini crash
// place_*/kitchen/lounge membunuh case tanpa nama
// sisi/tahap; kini jadi fail bernama + log terakhir.
sigjmp_buf g_crashJmp;
volatile int g_crashSig = 0;
volatile int g_crashArmed = 0;
void crashHandler(int sig) {
    if (g_crashArmed) {
        g_crashSig = sig;
        siglongjmp(g_crashJmp, 1);
    }
    std::signal(sig, SIG_DFL);
    std::raise(sig);
}
void crashInstall() {
    static bool done = false;
    if (done) return;
    done = true;
    std::signal(SIGSEGV, crashHandler);
    std::signal(SIGABRT, crashHandler);
    std::signal(SIGBUS, crashHandler);
    std::signal(SIGFPE, crashHandler);
    std::signal(SIGILL, crashHandler);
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
        crashInstall();
        if (sigsetjmp(g_crashJmp, 1) == 0) {
            g_crashArmed = 1;
            // batch50: seedAll di dalam guard; crash
            // seed/restore sesudah crash klaim sebelumnya
            // lolos guard (furnish_lounge crash utuh).
            seedAll(side);
            fn(side);
            g_crashArmed = 0;
        } else {
            g_crashArmed = 0;
            g_inClaim = false;
            g_inRecorder = false;
            std::string last =
                g_out.empty() ? "<kosong>" : g_out.back();
            if (last.size() > 120) last = last.substr(0, 120);
            g_out.push_back("crash side" + num(side) + " sig" +
                            num((long long)g_crashSig) +
                            " last=" + last);
        }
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
        // batch52: fabdiff/globdiff dibangun dulu dan
        // diletakkan SEBELUM orig=/rev= agar offset
        // tak terpotong loader (glass/shop batch51).
        std::string msg =
            std::string(what) + " log beda @" +
            num((long long)i) + " char" + num((long long)j) +
            " orig~" + ctx(lo, j) + " rev~" + ctx(lr, j);
        // batch48 fabDiff: lane fab/global yang hash
        // ternormalisasinya beda di akhir skrip +
        // offset kata pertama beda (maks 4) agar
        // hash lane tak bernama bisa ditriase.
        {
            std::string fd = " fabdiff[";
            int shown = 0;
            for (int fi = 0; fi < kNumFab && shown < 4; ++fi) {
                g_side = 0;
                uint64_t h0 = hashNorm(g_fab[0][fi], kFabSize);
                g_side = 1;
                uint64_t h1 = hashNorm(g_fab[1][fi], kFabSize);
                if (h0 == h1) continue;
                if (shown) fd += ";";
                fd += "F" + num(fi);
                int words = 0;
                for (size_t off = 0;
                     off + 8 <= kFabSize && words < 4; off += 8) {
                    uint64_t w0, w1;
                    std::memcpy(&w0, g_fab[0][fi] + off, 8);
                    std::memcpy(&w1, g_fab[1][fi] + off, 8);
                    // Lewati kata pointer fabrikasi/global
                    // (alamat beda antar sisi, ternormalisasi).
                    g_side = 0;
                    bool p0 = ptrTag((const void*)w0).rfind("asing", 0) != 0 &&
                              w0 >= 0x10000;
                    g_side = 1;
                    bool p1 = ptrTag((const void*)w1).rfind("asing", 0) != 0 &&
                              w1 >= 0x10000;
                    if (w0 == w1 || (p0 && p1)) continue;
                    char buf[64];
                    std::snprintf(buf, sizeof buf,
                                  "+0x%zx:%016llx/%016llx", off,
                                  (unsigned long long)w0,
                                  (unsigned long long)w1);
                    fd += buf;
                    ++words;
                }
                ++shown;
            }
            msg += fd + "]";
            // batch51 globdiff: lane global beda +
            // offset kata pertama (triage hash glass
            // aGlassPanes yang fabdiff tak namai).
            std::string gd = " globdiff[";
            int gshown = 0;
            for (int gi = 0; gi < g_nGlob && gshown < 4; ++gi) {
                size_t sn = g_gdesc[gi].snapSize
                                ? g_gdesc[gi].snapSize
                                : g_gdesc[gi].size;
                g_side = 0;
                uint64_t h0 = hashNorm(glob(0, gi), sn);
                g_side = 1;
                uint64_t h1 = hashNorm(glob(1, gi), sn);
                if (h0 == h1) continue;
                if (gshown) gd += ";";
                gd += "G" + num(gi);
                int words = 0;
                for (size_t off = 0;
                     off + 8 <= sn && words < 4; off += 8) {
                    uint64_t w0, w1;
                    std::memcpy(&w0, glob(0, gi) + off, 8);
                    std::memcpy(&w1, glob(1, gi) + off, 8);
                    g_side = 0;
                    bool p0 = ptrTag((const void*)w0).rfind("asing", 0) != 0 && w0 >= 0x10000;
                    g_side = 1;
                    bool p1 = ptrTag((const void*)w1).rfind("asing", 0) != 0 && w1 >= 0x10000;
                    if (w0 == w1 || (p0 && p1)) continue;
                    char buf[64];
                    std::snprintf(buf, sizeof buf,
                                  "+0x%zx:%016llx/%016llx", off,
                                  (unsigned long long)w0,
                                  (unsigned long long)w1);
                    gd += buf;
                    ++words;
                }
                ++gshown;
            }
            msg += gd + "]";
        }
        msg += " | orig=" + lo + " rev=" + lr;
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
// Seed bersama. Offset field dari header reversed:
// Interior.h (Interior_c 0x840, m_box +0x28, m_mat
// +0x30, m_tiles +0x90, m_numGotoPts +0x434,
// m_gotoPts +0x438, m_exitPts +0x538, m_style
// +0x839; InteriorGroup_c m_pInteriors +0x20,
// m_pEntryExit +0x60, m_pPeds +0x70, m_pathsSetup
// +0x170), Interior.cpp FurnitureFields (modelId
// +0x10, width +0x14, depth +0x15, rotRange +0x1B),
// Entity.h (m_pMat +0x18, m_nFlags +0x28,
// m_nModelIndex +0x32, m_info +0x5A), BaseModelInfo.h
// (m_numRefs +0x22, m_flags +0x2C, m_pColModel
// +0x30), ColModel.h (CCollisionData
// m_nNoOfTriangles +0x04, m_pTriCompressedVectorArray
// +0x20, m_pTriangleArray +0x28,
// m_pTrianglePlaneArray +0x30; CColModel m_pColData
// +0x30), Streaming.h (CStreamingInfo 0x14:
// m_nextIndex +0, m_flags +6, m_cdSize +0xC,
// m_status +0x10; CStreamingFile 0x30).

void seedPresets() {
    const int rands[8] = {0x8042, 0x4022, 0xC063, 0x2011,
                          0xA055, 0x6033, 0xE077, 0x1009};
    for (int i = 0; i < 8; ++i) setPreInt("rand", i, rands[i]);
    for (int i = 0; i < 8; ++i) {
        setPreTag("GetFurniture", i, 5);
        setPreTag("PlaceFurnitureSink", i, 8);
        setPreTag("PlaceObjectSink", i, 8);
        setPreTag("PlaceOnWallSink", i, 8);
        setPreTag("PlaceInCornerSink", i, 8);
        setPreTag("ListRemoveHead", i, 6);
        setPreTag("CBuildingNew", i, 7);
        setPreTag("CObjectNew", i, 7);
        setPreTag("AddPed", i, 9);
        setPreTag("CTaskOpNew", i, 10);
        setPreTag("AllocateMatrix", i, 15);
        setPreTag("GetColModel", i, 16);
        setPreTag("FindPlayerPed", i, 17);
        setPreInt("GetRandomId", i, 2);
        setPreInt("GetNumEmptyTiles", i, 7);
        setPreInt("GetTileStatus", i, 7);
        setPreInt("ListGetNumItems", i, 3);
        setPreInt("FindStealableObjectId", i, 1);
        setPreInt("FindMIPedSlotForInterior", i, 7);
        setPreInt("GetAnimationBlockIndex", i, 2);
        setPreInt("PickGang", i, 0);
        setPreInt("ChooseGangOccupation", i, 5);
        setPreInt("AddNodeToNewInterior", i, 0x00002003); // batch51: <0x10000 agar ret node tak ditag asing
        setPreInt("FindNearestExteriorNode", i, 0xFFFF);
        setPreInt("CdStreamOpen", i, 111 + i * 111);
        setPreBool("FindEmptyTiles", i, 1);
        setPreBool("HasStealDataSetup", i, 1);
        setPreBool("IsPointerValid", i, 1);
        setPreBool("PedIsAlive", i, 1);
        setPreBool("AreNodesLoaded", i, 1);
        setPreBool("IsGlassSurface", i, 1);
        setPreBool("TestSphereTriangle", i, 1);
        setPreBool("EntityIsVisible", i, 0);
        setPreBool("IsPedAppropriate", i, 0);
        setPreBool("FindGroundZFor3DCoord", i, 1);
        setPreFloat("FindGroundZFor3DCoord", i, 25.0f);
        setPreVec("GetTileCentre", i, {10.0f, 20.0f, 31.0f});
    }
}
void seedFurn(int side, int i) {
    fAt<uint16_t>(side, i, 0x10) = 123;
    fAt<int16_t>(side, i, 0x12) = 7;
    fabU8(side, i, 0x14, 2);
    fabU8(side, i, 0x15, 1);
    fabU8(side, i, 0x18, 1);
    fabU8(side, i, 0x19, 0);
    fabU8(side, i, 0x1B, 0);
}
void seedBox(int side, int i, int w, int d) {
    fabU8(side, i, 0, 1);
    fabU8(side, i, 2, (uint8_t)w);
    fabU8(side, i, 3, (uint8_t)d);
    fabU8(side, i, 4, 4);
    fab(side, i)[5] = 3;   // m_door
    fab(side, i)[6] = (uint8_t)-1;
    fab(side, i)[7] = 2;
    fab(side, i)[8] = (uint8_t)-1;
    fab(side, i)[9] = 2;
    fab(side, i)[10] = (uint8_t)-1;
    fab(side, i)[11] = 2;
    fabU8(side, i, 0x1E, 7);
    fabU8(side, i, 0x1F, 100);
    fabF32(side, i, 0x20, 0.5f);
}
void seedInteriorObj(int side, int i, int box, int w, int d) {
    fabI32(side, i, 0x10, 42);
    fabI32(side, i, 0x20, 3);
    fabPtr(side, i, 0x28, box);
    seedBox(side, box, w, d);
    // m_mat identitas + translasi.
    fabF32(side, i, 0x30, 1.0f);
    fabF32(side, i, 0x44, 1.0f);
    fabF32(side, i, 0x58, 1.0f);
    fabVec(side, i, 0x60, {10.0f, 20.0f, 30.0f});
    fab(side, i)[0x838] = 1;
    fab(side, i)[0x839] = 2;
    fab(side, i)[0x83A] = 3;
}
void seedModelInfo(int side) {
    // fab13 model info, fab16 col model, fab11 col data.
    fAt<int16_t>(side, 13, 0x22) = 0;
    fAt<int16_t>(side, 13, 0x24) = 1;
    fAt<uint16_t>(side, 13, 0x2C) = 0x2000;
    fabPtr(side, 13, 0x30, 16);
    fabI32(side, 13, 0x54, 5);
    fabVec(side, 16, 0, {-2.0f, -3.0f, -1.0f});
    fabVec(side, 16, 0xC, {2.0f, 3.0f, 1.0f});
    fabF32(side, 16, 0x24, 5.0f);
    fabPtr(side, 16, 0x30, 11);
    fAt<int16_t>(side, 11, 4) = 2;
    fabPtr(side, 11, 0x20, 12);
    fabPtr(side, 11, 0x28, 17);
    fabPtr(side, 11, 0x30, 14);
    fabVec(side, 12, 0, {0.0f, 0.0f, 0.0f});
    fabVec(side, 12, 12, {2.0f, 0.0f, 0.0f});
    fabVec(side, 12, 24, {0.0f, 2.0f, 1.0f});
    fabVec(side, 12, 36, {2.0f, 2.0f, 1.0f});
    const int tri[2][4] = {{0, 1, 2, 1}, {1, 3, 2, 2}};
    for (int t = 0; t < 2; ++t) {
        fabI32(side, 17, t * 0x10 + 0, tri[t][0]);
        fabI32(side, 17, t * 0x10 + 4, tri[t][1]);
        fabI32(side, 17, t * 0x10 + 8, tri[t][2]);
        fabU8(side, 17, t * 0x10 + 0xC, (uint8_t)tri[t][3]);
        fabVec(side, 14, t * 0x14, {0.0f, 0.0f, 1.0f});
    }
    fAt<uint16_t>(side, 18, 0x2C) = 0x2000;
}
// Global interior: indeks 0 g_furnitureMan,
// 1 g_interiorMan, 2 ms_modelInfoPtrs.
void seedInteriorGlobals(int side) {
    for (int i = 0; i < 1000; ++i) globPtr(side, 2, i * 8, 13);
    glob(side, 1)[0x533A] = 1;
    for (int i = 0; i < 16; ++i) glob(side, 1)[0x5310 + i] = 1;
}
void seedInterior(int side, int variant) {
    seedPresets();
    seedInteriorObj(side, 1, 2, variant ? 6 : 14,
                    variant ? 7 : 12);
    if (variant) fab(side, 2)[5] = 1;
    seedFurn(side, 5);
    seedFurn(side, 12);
    seedModelInfo(side);
    seedInteriorGlobals(side);
    // Entity hasil penempatan.
    fabI32(side, 7, 0x28, 0x82);
    fAt<int16_t>(side, 7, 0x32) = 123;
    fabU8(side, 7, 0x5A, 4);
    fabI32(side, 8, 0x28, 0x82);
    fAt<int16_t>(side, 8, 0x32) = 123;
    fabU8(side, 8, 0x5A, 4);
    if (variant) {
        for (int i = 0; i < 8; ++i) {
            setPreTag("PlaceFurnitureSink", i, -1);
            setPreTag("PlaceObjectSink", i, -1);
            setPreTag("PlaceOnWallSink", i, -1);
            setPreTag("PlaceInCornerSink", i, -1);
            setPreInt("GetNumEmptyTiles", i, 0);
            setPreInt("GetTileStatus", i, 0);
            setPreBool("FindEmptyTiles", i, 0);
        }
    }
}
void seedGroup(int side, int variant) {
    seedPresets();
    seedInteriorGlobals(side);
    seedModelInfo(side);
    seedFurn(side, 5);
    // Group fab1, interior A fab2 (box fab5 dipakai
    // ulang sebagai box sesudah seedFurn), B fab4
    // (box fab6), entity fab3, ped fab9.
    fabPtr(side, 1, 0x10, 3);
    fab(side, 1)[0x18] = 3;
    fab(side, 1)[0x19] = 1;
    fab(side, 1)[0x1A] = 1;
    fab(side, 1)[0x1B] = 2;
    fabPtr(side, 1, 0x20, 2);
    fabPtr(side, 1, 0x28, 4);
    fabPtr(side, 1, 0x60, 19);
    fabU8(side, 1, 0x68, 1);
    fab(side, 1)[0x6A] = 2;
    fabPtr(side, 1, 0x70, 9);
    fabPtr(side, 1, 0x78, 17);
    seedInteriorObj(side, 2, 5, 14, 12);
    seedInteriorObj(side, 4, 6, 10, 9);
    for (int in : {2, 4}) {
        fab(side, in)[0x434] = 4;
        for (int i = 0; i < 4; ++i) {
            fabVec(side, in, 0x438 + i * 0x10 + 4,
                   {10.0f + i, 20.0f + i, 30.0f});
            fab(side, in)[0x438 + i * 0x10] = (int8_t)i;
            fab(side, in)[0x438 + i * 0x10 + 1] = (int8_t)(i + 1);
        }
        for (int i = 0; i < 8; ++i) {
            fabVec(side, in, 0x538 + i * 0x10 + 4,
                   {11.0f + i, 21.0f + i, 30.0f});
            fab(side, in)[0x538 + i * 0x10 + 2] = 0;
            fab(side, in)[0x538 + i * 0x10 + 3] = 1;
        }
    }
    // Entity group.
    fabVec(side, 3, 8, {10.0f, 20.0f, 30.0f});
    fabI32(side, 3, 0x28, 1);
    fAt<int16_t>(side, 3, 0x32) = 7;
    fabU8(side, 3, 0x5A, 2);
    // Ped + intelligence.
    fabPtr(side, 9, 0x538, 14);
    fabI32(side, 9, 0x28, 1);
    fAt<int16_t>(side, 9, 0x32) = 7;
    fabPtr(side, 17, 0x538, 14);
    if (variant) {
        fab(side, 1)[0x1B] = 1;
        fabPtr(side, 1, 0x28, -1);
        for (int i = 0; i < 8; ++i) {
            setPreTag("AddPed", i, -1);
            setPreBool("IsPointerValid", i, 0);
            setPreBool("PedIsAlive", i, 0);
            setPreBool("AreNodesLoaded", i, 0);
        }
    }
}
void seedGlassEntity(int side, int i) {
    fabVec(side, i, 8, {10.0f, 20.0f, 30.0f});
    fabPtr(side, i, 0x18, 15);
    fabI32(side, i, 0x28, 0x81);
    fAt<int16_t>(side, i, 0x32) = 7;
    fabU8(side, i, 0x5A, 4);
    fabVec(side, i, 0x68, {1.0f, 0.0f, 0.0f});
    fabI32(side, i, 0x1A4, 0x10);
    // Matrix fab15 identitas + translasi.
    fabF32(side, 15, 0, 1.0f);
    fabF32(side, 15, 0x14, 1.0f);
    fabF32(side, 15, 0x28, 1.0f);
    fabVec(side, 15, 0x30, {10.0f, 20.0f, 30.0f});
}
// Global glass: 0 Centers, 1 aGlassPanes, 2 timer,
// 3 ms_modelInfoPtrs, 4 AudioEngine, 5 surfaceInfos,
// 6 ms_pObjectPool, 7 LastTimeGlassBroken.
void seedGlass(int side, int variant) {
    seedPresets();
    seedModelInfo(side);
    for (int i = 0; i < 1000; ++i) globPtr(side, 3, i * 8, 13);
    const float centers[10] = {0.13333334f, 0.5f, 0.46666667f,
                               0.83333331f, 0.36666667f,
                               0.16666667f, 0.7f, 0.5f, 0.9f,
                               0.33333334f};
    for (int i = 0; i < 10; ++i) globF32(side, 0, i * 4, centers[i]);
    globI32(side, 2, 0, 100000);
    seedGlassEntity(side, 1);
    // Pool objek: fab3 pool, entri fab4 stride 0x220,
    // byteMap fab6. batch49: byteMap harus nol penuh;
    // sisa vptr seedAll di byte 2..7 ter-hash beda
    // antar sisi (truncated-vptr jatuh di range fab
    // sisi rev, VT di sisi orig).
    std::memset(fab(side, 6), 0, kFabSize);
    globPtr(side, 6, 0, 3);
    fabPtr(side, 3, 0, 4);
    fabPtr(side, 3, 8, 6);
    fabI32(side, 3, 0x10, 2);
    for (int e = 0; e < 2; ++e) {
        unsigned char* ent = fab(side, 4) + e * 0x220;
        std::memcpy(ent, fab(side, 1), 0x220);
        fab(side, 6)[e] = 0;
    }
    if (variant) {
        fabI32(side, 1, 0x1A4, 0x30);
        fabI32(side, 4, 0x1A4, 0x30);
        fabI32(side, 4, 0x220 + 0x1A4, 0x30);
        fAt<int16_t>(side, 11, 4) = 1;
        for (int i = 0; i < 8; ++i) {
            setPreBool("IsGlassSurface", i, 0);
            setPreBool("TestSphereTriangle", i, 0);
        }
    }
}
// Global stream: 0 ms_files, 1 gGta3ImageIndex,
// 2 ms_aInfoForModel, 3 ms_pArrayBase,
// 4 ms_modelInfoPtrs, 5 ms_memoryUsed,
// 6 ms_pedsLoaded, 7 ms_numPedsLoaded,
// 8 ms_pStartLoadedList, 9 ms_numModelsRequested,
// 10 ms_numPriorityRequests, 11 ms_channel,
// 12 ms_pBuildingPool, 13 m_pCurrZoneInfo,
// 14 ms_nCurrentScanCode.
void seedInfo(int side, int model, int status, int flags,
              int cdSize, int next, int prev) {
    unsigned char* info = glob(side, 2) + model * 0x14;
    *reinterpret_cast<int16_t*>(info) = (int16_t)next;
    *reinterpret_cast<int16_t*>(info + 2) = (int16_t)prev;
    *reinterpret_cast<int16_t*>(info + 4) = -1;
    info[6] = (uint8_t)flags;
    info[7] = 0;
    *reinterpret_cast<uint32_t*>(info + 8) = 100;
    *reinterpret_cast<uint32_t*>(info + 0xC) = (uint32_t)cdSize;
    info[0x10] = (uint8_t)status;
}
void seedStream(int side, int variant) {
    seedPresets();
    seedModelInfo(side);
    // batch47: seluruh array info diinisialisasi seperti
    // seed wave23 yang pass (next/prev/nextModelOnCd=-1,
    // cdSize=1); nol sisa seedAll berarti next=0/
    // nextModelOnCd=0 untuk 26309 entri tak ter-seed.
    for (int i = 0; i < 26316; ++i) {
        unsigned char* e = glob(side, 2) + i * 0x14;
        *reinterpret_cast<int16_t*>(e) = -1;
        *reinterpret_cast<int16_t*>(e + 2) = -1;
        *reinterpret_cast<int16_t*>(e + 4) = -1;
        *reinterpret_cast<uint32_t*>(e + 8) = (uint32_t)(i * 10);
        *reinterpret_cast<uint32_t*>(e + 0xC) = 1;
        e[0x10] = 0;
    }
    for (int i = 0; i < 20000; ++i) globPtr(side, 4, i * 8, 13);
    // Channel: currentLoading -1 semua (nol = model 0
    // sedang dimuat di kedua channel).
    for (int ch = 0; ch < 2; ++ch) {
        unsigned char* c = glob(side, 11) + ch * 0x98;
        for (int i = 0; i < 16; ++i)
            *reinterpret_cast<int32_t*>(c + i * 4) = -1;
        *reinterpret_cast<int32_t*>(c) = 7;
        *reinterpret_cast<int32_t*>(c + 0x80) = variant ? 1 : 0;
        *reinterpret_cast<int32_t*>(c + 0x84) = -600;
        *reinterpret_cast<int32_t*>(c + 0x8C) = 3;
    }
    gAt<void*>(side, 3, 0) = glob(side, 2);
    // batch46: sentinel 4 entri terakhir array
    // (26312..26315), bukan info0/info1.
    gAt<void*>(side, 8, 0) = glob(side, 2) + 26312 * 0x14;
    gAt<void*>(side, 15, 0) = glob(side, 2) + 26313 * 0x14;
    gAt<void*>(side, 16, 0) = glob(side, 2) + 26314 * 0x14;
    gAt<void*>(side, 17, 0) = glob(side, 2) + 26315 * 0x14;
    globI32(side, 5, 0, 100000);
    globI32(side, 7, 0, 3);
    globI32(side, 9, 0, 2);
    globI32(side, 10, 0, 1);
    *reinterpret_cast<uint16_t*>(glob(side, 14)) = 9;
    // Sentinel loaded 26312<->26313, requested
    // 26314<->26315 (varian: model 7 requested di antara).
    seedInfo(side, 26312, 0, 0, 0, 26313, -1);
    seedInfo(side, 26313, 0, 0, 0, -1, 26312);
    seedInfo(side, 26314, 0, 0, 0, variant ? 7 : 26315, -1);
    seedInfo(side, 26315, 0, 0, 0, -1, variant ? 7 : 26314);
    const int models[] = {7, 123, 20001, 25001, 25256,
                          25512, 25576, 26231};
    for (int m : models) seedInfo(side, m, 1, 2, 3, -1, -1);
    seedInfo(side, 20001, 1, 18, 3, -1, -1);
    const int peds[8] = {7, 123, -1, 7, -1, 123, -1, -1};
    for (int i = 0; i < 8; ++i) globI32(side, 6, i * 4, peds[i]);
    // ms_files: slot0 terisi, sisanya kosong.
    std::strcpy(reinterpret_cast<char*>(glob(side, 0)), "X.IMG");
    globI32(side, 1, 0, 99);
    globPtr(side, 13, 0, 19);
    // Pool bangunan fab10, entri fab9 stride 0x60,
    // byteMap fab8. batch48: fab11/fab12 dual-use
    // colData/colSphere seedModelInfo; model int16
    // entri+0x32 menimpa byte pointer fab14 di
    // fab11+0x30 -> hash f11 beda semua case stream.
    // batch49: byteMap nol penuh (akar hash f8
    // fed97d71 vs 02e864e7; brute-force host: rev
    // ter-normalisasi fab10+848 = truncated vptr
    // seedAll yang byte rendahnya ditimpa byteMap,
    // jatuh di range fab sisi rev saja).
    std::memset(fab(side, 8), 0, kFabSize);
    globPtr(side, 12, 0, 10);
    fabPtr(side, 10, 0, 9);
    fabPtr(side, 10, 8, 8);
    fabI32(side, 10, 0x10, 2);
    for (int e = 0; e < 2; ++e) {
        unsigned char* ent = fab(side, 9) + e * 0x60;
        // batch47: entri pool stride 0x60 tidak punya
        // vtable (hanya base fab yang di-seed setup);
        // DeleteRwObject virtual RemoveBigBuildings
        // deref sampah. Model 20001 juga di luar seed
        // modelInfoPtrs lama (1000) -> mi null.
        *reinterpret_cast<void**>(ent) = g_vt;
        *reinterpret_cast<int32_t*>(ent + 0x28) =
            e == 1 ? (1 << 8) : 0;
        *reinterpret_cast<int16_t*>(ent + 0x32) = 7;
        ent[0x5A] = 1;
        fab(side, 8)[e] = 0;
    }
    // Daftar sektor: node fab2 -> fab4, entitas
    // fab3/fab5.
    fabPtr(side, 1, 0, 2);
    fabPtr(side, 2, 0, 3);
    fabPtr(side, 2, 8, 4);
    fabPtr(side, 4, 0, 5);
    fabPtr(side, 4, 8, -1);
    for (int e : {3, 5}) {
        fabI32(side, e, 0x28, 0);
        fabPtr(side, e, 0x20, 6);
        fAt<uint16_t>(side, e, 0x48) = 0;
        fAt<int16_t>(side, e, 0x32) = e == 3 ? 7 : 123;
        fabU8(side, e, 0x4B, 0);
        fabU8(side, e, 0x5A, 1);
    }
    if (variant) {
        for (int i = 0; i < 8; ++i) {
            std::strcpy(reinterpret_cast<char*>(glob(side, 0) +
                                               i * 0x30),
                        "Y.IMG");
            setPreBool("IsPedAppropriate", i, 1);
            setPreBool("EntityIsVisible", i, 1);
        }
        globPtr(side, 13, 0, 19);
        seedInfo(side, 7, 2, 18, 3, 26315, 26314);
    }
}

enum Kind {
    kBedroom, kHifi, kTV, kCounter, kFixed, kDesk,
    k3Piece, kEdgeFillers, kEdgeDesks, kEdgeUnits,
    kDeskQuad, kFurnishCenter, kShopEdges,
    kOfficeEdges, kFurnishOffice, kPlaceFurn,
    kPlaceObj, kOnWall, kInCorner, kKitchenEdges,
    kFurnishKitchen, kFurnishBedroom, kFurnishLounge,
    kGroupExit, kSetupShop, kSetupHouse, kSetupPaths,
    kGlassCollision, kGlassBullet, kGlassExplosion,
    kGlassWindscreen, kGlassBreak, kAddImage,
    kInitImage, kRemoveModel, kRemoveBig,
    kRemoveInappropriate, kDeleteBehind, kDeleteFrustum
};
struct CaseDef {
    const char* mangled;
    uintptr_t addr;
    int kind;
    const char* wantSink;
    const char* mutSink;
};
int g_kind = 0;
int g_variant = 0;
void invokeKind() {
    void* fn = g_claimFn[g_side];
    void* self = fab(g_side, 1);
    switch (g_kind) {
    case kBedroom:
        reinterpret_cast<void (*)(void*, int, int, int, int, int, int)>(fn)(self, 2, 8, g_variant ? 1 : 0, 3, 4, 2);
        break;
    case kHifi:
        reinterpret_cast<void (*)(void*, int, int, int, int)>(fn)(self, g_variant ? 3 : 1, 3, 4, 0);
        break;
    case kTV:
        reinterpret_cast<void (*)(void*, int, int, int, int)>(fn)(self, g_variant ? 2 : 0, 0, 0, 0);
        break;
    case kCounter: {
        int r = reinterpret_cast<int (*)(void*, int)>(fn)(self, g_variant ? 1 : 0);
        logRetInt(r);
        break;
    }
    case kFixed: case kShopEdges: case kOfficeEdges:
    case kFurnishOffice: case kKitchenEdges:
    case kFurnishKitchen: case kFurnishBedroom:
    case kFurnishLounge: case kFurnishCenter:
    case kGroupExit: case kSetupShop: case kSetupHouse:
    case kSetupPaths: case kInitImage: case kRemoveBig:
    case kRemoveInappropriate:
        reinterpret_cast<void (*)(void*)>(fn)(self);
        break;
    case kDesk: {
        int r = reinterpret_cast<int (*)(void*, int, int, int, int, int, int)>(fn)(self, 2, 2, g_variant ? 1 : 2, 0, 0, 2);
        logRetInt(r);
        break;
    }
    case k3Piece: {
        int r = reinterpret_cast<int (*)(void*, int, int, int, int, int)>(fn)(self, 0, 1, 1, g_variant ? 3 : 0, 4);
        logRetInt(r);
        break;
    }
    case kEdgeFillers: {
        int r = reinterpret_cast<int (*)(void*, int, int, int, int, int)>(fn)(self, g_variant ? 3 : -1, 1, 0, 2, 0);
        logRetInt(r);
        break;
    }
    case kEdgeDesks: {
        int r = reinterpret_cast<int (*)(void*, int, int, int, int, int)>(fn)(self, 0, 1, 0, 2, 2);
        logRetInt(r);
        break;
    }
    case kEdgeUnits: {
        int r = reinterpret_cast<int (*)(void*, int, int, int, int)>(fn)(self, 0, 1, 1, g_variant ? 1 : 0);
        logRetInt(r);
        break;
    }
    case kDeskQuad: {
        int r = reinterpret_cast<int (*)(void*, int, int, int, int)>(fn)(self, 0, 6, 6, 2);
        logRetInt(r);
        break;
    }
    case kPlaceFurn: {
        int w = -9, d = -9;
        void* r = reinterpret_cast<void* (*)(void*, void*, int, int, float, int, int, int*, int*, int)>(fn)(
            self, fab(g_side, 5), 1, 1, 0.0f, g_variant ? 0 : 1,
            g_variant ? 2 : 0, &w, &d, 0);
        logRetPtr(r);
        out("wd=" + num(w) + "," + num(d));
        break;
    }
    case kPlaceObj: {
        void* r = reinterpret_cast<void* (*)(void*, int, void*, float, float, float, float)>(fn)(
            self, g_variant ? 0 : 1, fab(g_side, 5), 2.5f, 3.5f,
            0.5f, 90.0f);
        logRetPtr(r);
        break;
    }
    case kOnWall: {
        int o[6] = {-9, -9, -9, -9, -9, -9};
        void* r = reinterpret_cast<void* (*)(void*, int, int, int, float, int, int, int, int, int*, int*, int*, int*, int*, int*)>(fn)(
            self, 3, 0, -1, 0.0f, 1, g_variant ? -1 : 0,
            g_variant ? -1 : 2, 0, &o[0], &o[1], &o[2], &o[3],
            &o[4], &o[5]);
        logRetPtr(r);
        out("outs=" + num(o[0]) + "," + num(o[1]) + "," +
            num(o[2]) + "," + num(o[3]) + "," + num(o[4]) +
            "," + num(o[5]));
        break;
    }
    case kInCorner: {
        int o[5] = {-9, -9, -9, -9, -9};
        void* r = reinterpret_cast<void* (*)(void*, int, int, int, float, int, int, int, int*, int*, int*, int*, int*)>(fn)(
            self, 2, 2, -1, 0.0f, 1, g_variant ? -1 : 0, 0,
            &o[0], &o[1], &o[2], &o[3], &o[4]);
        logRetPtr(r);
        out("outs=" + num(o[0]) + "," + num(o[1]) + "," +
            num(o[2]) + "," + num(o[3]) + "," + num(o[4]));
        break;
    }
    case kGlassCollision:
        reinterpret_cast<void (*)(void*, float, Vec, Vec, int)>(fn)(
            self, g_variant ? 10.0f : 400.0f, {1.0f, 0.0f, 0.0f},
            {10.0f, 20.0f, 30.0f}, 0);
        break;
    case kGlassBullet:
        reinterpret_cast<void (*)(void*, Vec)>(fn)(
            self, {10.0f, 20.0f, 30.0f});
        break;
    case kGlassExplosion:
        reinterpret_cast<void (*)(void*, Vec)>(fn)(
            self, g_variant ? Vec{40.0f, 20.0f, 30.0f}
                            : Vec{12.0f, 20.0f, 30.0f});
        break;
    case kGlassWindscreen:
        reinterpret_cast<void (*)(void*, int)>(fn)(self, 0);
        break;
    case kGlassBreak:
        reinterpret_cast<void (*)(Vec, float)>(fn)(
            {10.0f, 20.0f, 30.0f}, 5.0f);
        break;
    case kAddImage: {
        std::strcpy(reinterpret_cast<char*>(fab(g_side, 19)),
                    "TEXDB\\NEW.IMG");
        int r = reinterpret_cast<int (*)(const char*, int)>(fn)(
            reinterpret_cast<const char*>(fab(g_side, 19)),
            g_variant ? 0 : 1);
        logRetInt(r);
        break;
    }
    case kRemoveModel:
        reinterpret_cast<void (*)(int)>(fn)(g_variant ? 7 : 20001);
        break;
    case kDeleteBehind: case kDeleteFrustum: {
        int r = reinterpret_cast<int (*)(void*, int)>(fn)(
            self, g_variant ? -100000 : 0);
        logRetInt(r);
        break;
    }
    }
}

// batch36: SetTilesStatus/GetTileStatus/GetNumEmptyTiles
// TIDAK direkam: rev memanggilnya direct-bl se-TU (tanpa
// GOT rev, TERAMATI ELF), orig lewat PLT/GOT. Recorder
// satu sisi asimetris; badan asli jalan kedua sisi dan
// efek tile dibandingkan lewat dump fab/global.
// batch49: AddInteriorInfo sama (rev ter-inline di
// Lounge_AddTV, TERAMATI disasm rev; orig PLT) -> cabut
// sink, badan asli kedua sisi, RwV3dTransformPoints/
// Vectors direkam simetris di seberangnya.
// batch54: SetCornerTiles/AddGotoPt dicabut dari
// kInteriorSinks (pola batch36/49): rev FurnishLounge
// meng-inline/direct-bl keduanya (A/B batch53 log rev
// langsung GetRandomId, tile rev tertulis 2), orig
// PLT sink stub no-op (tile orig 0, log SetCornerTiles
// ekstra) -> asimetri oracle, satu-satunya fail
// batch3world 38/39. Badan asli jalan kedua sisi;
// efek tile/gotoPts dibandingkan lewat dump fab.
const char* const kInteriorSinks[] = {
    "GetFurniture", "GetRandomId", "PlaceObjectSink",
    "PlaceFurnitureSink", "PlaceOnWallSink",
    "PlaceInCornerSink",
    "RwV3dTransformPoints", "RwV3dTransformVectors",
    "FindEmptyTiles", "rand"};
    // batch50: memset dicabut dari kInteriorSinks:
    // orig Kitchen_FurnishEdges memset@plt 128 untuk
    // array spots, rev compiler zero-store inline;
    // artefak libc, isi array dibandingkan via state.
const char* const kPlaceSinks[] = {
    "GetFurniture", "ListGetNumItems", "ListRemoveHead",
    "ListAddItem", "ListRemoveItem2", "CMatrixCtor",
    "CMatrixSetUnity", "CMatrixSetTranslate",
    "CMatrixRotateZ", "MatrixMulMatrix", "CMatrixAssign",
    "CMatrixDtor", "CBuildingNew", "CBuildingCtor",
    "CObjectNew", "CObjectCtor", "SetMatrix", "CWorldAdd",
    "CWorldRemove", "HasStealDataSetup",
    "FindStealableObjectId", "rand"};
// batch36: Interior_c::Exit/GetRandomTile/GetTileCentre
// sama: direct-bl rev tanpa GOT, badan asli kedua sisi.
const char* const kGroupSinks[] = {
    "ReturnInteriorToPool",
    "IsPointerValid", "PedIsAlive", "PopulationRemovePed",
    "PathRemoveInterior", "GetAnimationBlockIndex",
    "RemoveAnimBlockRef", "StreamPedsForInterior",
    "LoadAllRequestedModels", "FindMIPedSlotForInterior",
    "AddPed",
    "SetCharCreatedBy", "SetPedDecisionMakerType",
    "CTaskOpNew", "TaskBeInHouseCtor", "TaskBeInShopCtor",
    "TaskShopKeeperCtor", "SetTask", "PickGang",
    "ChooseGangOccupation", "StartScriptBrain",
    "AllocateMatrix", "UpdateMatrix", "MatrixMulVector",
    "AreNodesLoaded", "StartNewInterior",
    "AddNodeToNewInterior", "AddInteriorLink",
    "FindNearestExteriorNode", "AddLinkToExternalNode",
    "RemoveInteriorLinks", "CompleteNewInterior", "rand",
    "RwV3dTransformPoints", "RwV3dTransformVectors"};
const char* const kGlassSinks[] = {
    "ReportGlassCollision", "IsGlassSurface",
    "CalculateTrianglePlanes", "TestSphereTriangle",
    "GetColModel", "Multiply3x3", "CrossProduct",
    "CVectorNormalise", "FindGroundZFor3DCoord", "rand",
    "AllocateMatrix", "UpdateMatrix", "MatrixMulVector"};
const char* const kStreamSinks[] = {
    // batch48: strcpySink dicabut: orig AddImageToList
    // strcpy PLT, rev strcpy inline compiler (disasm
    // orig 0x391648); tanpa sink keduanya menulis
    // nama yang sama ke ms_files.
    "CdStreamOpen", "RemoveTxd", "RemoveCol",
    "RemoveIpl", "UnLoadPathFindData", "RemoveAnimBlock",
    "RemoveStreamedScript", "RpClumpGtaCancelStream",
    "IsPedAppropriate", "FindPlayerPed", "EntityIsVisible"};

void runCase(dt::Ctx& c, const CaseDef& def) {
    static const GDesc gdInterior[] = {
        {"g_furnitureMan", 0xC24888, 0x40F0, "rev_g_furnitureMan", false, 0x100},
        {"g_interiorMan", 0xC2C588, 0x5340, "rev_g_interiorMan", false, 0},
        {"_ZN10CModelInfo16ms_modelInfoPtrsE", 0xB666E0, 0x27100, "rev__ZN10CModelInfo16ms_modelInfoPtrsE", false, 0x100},
        {"_ZZN10Interior_c23Office_PlaceEdgeFillersEiiiiiE11placedWater", 0xC318C8, 1, "rev__ZZN10Interior_c23Office_PlaceEdgeFillersEiiiiiE11placedWater", true, 0},
        {"_ZZN10Interior_c17Shop_AddShelfInfoEiiiE13lastPlacement", 0x889CD4, 4, "rev__ZZN10Interior_c17Shop_AddShelfInfoEiiiE13lastPlacement", true, 0}};
    static const GDesc gdGroup[] = {
        {"g_furnitureMan", 0xC24888, 0x40F0, "rev_g_furnitureMan", false, 0x100},
        {"g_interiorMan", 0xC2C588, 0x5340, "rev_g_interiorMan", false, 0},
        {"_ZN10CModelInfo16ms_modelInfoPtrsE", 0xB666E0, 0x27100, "rev__ZN10CModelInfo16ms_modelInfoPtrsE", false, 0x100},
        {"ThePaths", 0x9869C0, 0x4CA8, "rev_ThePaths", false, 0x100},
        {"_ZN9CPopCycle15m_pCurrZoneInfoE", 0xC90A08, 8, "rev__ZN9CPopCycle15m_pCurrZoneInfoE", false, 0},
        {"_ZN11CTheScripts16ScriptsForBrainsE", 0x9F613C, 0x578, "rev__ZN11CTheScripts16ScriptsForBrainsE", false, 0x40}};
    static const GDesc gdGlass[] = {
        {"CentersWithTriangle", 0xCE31A0, 40, "rev_CentersWithTriangle", false, 0},
        {"_ZN6CGlass11aGlassPanesE", 0xCE1C88, 5400, "rev__ZN6CGlass11aGlassPanesE", false, 0x300},
        {"_ZN6CTimer22m_snTimeInMillisecondsE", 0xBDC558, 4, "rev__ZN6CTimer22m_snTimeInMillisecondsE", false, 0},
        {"_ZN10CModelInfo16ms_modelInfoPtrsE", 0xB666E0, 0x27100, "rev__ZN10CModelInfo16ms_modelInfoPtrsE", false, 0x100},
        {"AudioEngine", 0xBB65F8, 8, "rev_AudioEngine", false, 0},
        {"g_surfaceInfos", 0xBD6B6C, 0x40, "rev_g_surfaceInfos", false, 0},
        {"_ZN6CPools14ms_pObjectPoolE", 0xBC3BD0, 8, "rev__ZN6CPools14ms_pObjectPoolE", false, 0},
        {"_ZZN6CGlass20BreakGlassPhysicallyE7CVectorfE19LastTimeGlassBroken", 0xCE31E0, 4, "rev__ZZN6CGlass20BreakGlassPhysicallyE7CVectorfE19LastTimeGlassBroken", true, 0}};
    static const GDesc gdStream[] = {
        {"_ZN10CStreaming8ms_filesE", 0x972BEC, 0x180, "rev__ZN10CStreaming8ms_filesE", false, 0},
        {"_ZL15gGta3ImageIndex", 0x972E24, 4, "rev__ZL15gGta3ImageIndex", true, 0},
        {"_ZN10CStreaming16ms_aInfoForModelE", 0x8F2184, 0x807F0, "rev__ZN10CStreaming16ms_aInfoForModelE", false, 0x2000},
        {"_ZN14CStreamingInfo13ms_pArrayBaseE", 0x8F2178, 8, "rev__ZN14CStreamingInfo13ms_pArrayBaseE", false, 0},
        {"_ZN10CModelInfo16ms_modelInfoPtrsE", 0xB666E0, 0x27100, "rev__ZN10CModelInfo16ms_modelInfoPtrsE", false, 0x100},
        {"_ZN10CStreaming13ms_memoryUsedE", 0x9729DC, 4, "rev__ZN10CStreaming13ms_memoryUsedE", false, 0},
        {"_ZN10CStreaming13ms_pedsLoadedE", 0x972A14, 0x20, "rev__ZN10CStreaming13ms_pedsLoadedE", false, 0},
        {"_ZN10CStreaming16ms_numPedsLoadedE", 0x972A7C, 4, "rev__ZN10CStreaming16ms_numPedsLoadedE", false, 0},
        {"_ZN10CStreaming19ms_pStartLoadedListE", 0x9729B8, 8, "rev__ZN10CStreaming19ms_pStartLoadedListE", false, 0},
        {"_ZN10CStreaming21ms_numModelsRequestedE", 0x9729D8, 4, "rev__ZN10CStreaming21ms_numModelsRequestedE", false, 0},
        {"_ZN10CStreaming22ms_numPriorityRequestsE", 0x972A88, 4, "rev__ZN10CStreaming22ms_numPriorityRequestsE", false, 0},
        {"_ZN10CStreaming10ms_channelE", 0x972AA0, 0x130, "rev__ZN10CStreaming10ms_channelE", false, 0},
        {"_ZN6CPools16ms_pBuildingPoolE", 0xBC3BC8, 8, "rev__ZN6CPools16ms_pBuildingPoolE", false, 0},
        {"_ZN9CPopCycle15m_pCurrZoneInfoE", 0xC90A08, 8, "rev__ZN9CPopCycle15m_pCurrZoneInfoE", false, 0},
        {"_ZN6CWorld19ms_nCurrentScanCodeE", 0xC18350, 2, "rev__ZN6CWorld19ms_nCurrentScanCodeE", false, 0},
        // batch46: indeks 15..17, sentinel list streaming
        // (sebelumnya tidak di-seed sama sekali: null/sisa).
        {"_ZN10CStreaming17ms_pEndLoadedListE", 0x9729C0, 8, "rev__ZN10CStreaming17ms_pEndLoadedListE", false, 0},
        {"_ZN10CStreaming22ms_pStartRequestedListE", 0x9729C8, 8, "rev__ZN10CStreaming22ms_pStartRequestedListE", false, 0},
        {"_ZN10CStreaming20ms_pEndRequestedListE", 0x9729D0, 8, "rev__ZN10CStreaming20ms_pEndRequestedListE", false, 0}};
    // Callee direct-bl jalan asli per kelompok;
    // diungkapkan di audit akhir file.
    static const CalleeDesc calInterior[] = {
        {"_ZN10Interior_c17Shop_PlaceCounterEh", 0x53698C},
        {"_ZN10Interior_c16Office_PlaceDeskEiiiihi", 0x5356C4},
        {"_ZN10Interior_c20Shop_Place3PieceUnitEiiiii", 0x536668},
        {"_ZN10Interior_c12Lounge_AddTVEiiii", 0x5333E4},
        {"_ZN10Interior_c18Lounge_AddSofaInfoEiiP7CEntity", 0x5335F8},
        {"_ZN10Interior_c19Lounge_AddChairInfoEiiP7CEntity", 0x53377C},
        {"_ZN10Interior_c20Kitchen_FurnishEdgesEv", 0x532014},
        {"_ZN10Interior_c19Office_FurnishEdgesEv", 0x5350D0},
        {"_ZN10Interior_c20Office_PlaceDeskQuadEiiii", 0x535B20},
        {"_ZN10Interior_c20Office_FurnishCenterEv", 0x535404},
        {"_ZN10Interior_c17Shop_FurnishEdgesEv", 0x535E2C},
        {"_ZN10Interior_c19Shop_PlaceEdgeUnitsEiiii", 0x53688C},
        {"_ZN10Interior_c21Office_PlaceEdgeDesksEiiiii", 0x535504},
        {"_ZN10Interior_c23Office_PlaceEdgeFillersEiiiii", 0x5358A8},
        {"_ZN10Interior_c17Shop_AddShelfInfoEiii", 0x536BD0},
        {"_ZN10Interior_c22Shop_GetRandomUnitTypeEv", 0x536B60},
        {"_ZN10Interior_c14SetTilesStatusEiiiiih", 0x52D724},
        {"_ZN10Interior_c13GetTileStatusEii", 0x52CDB0},
        {"_ZN10Interior_c16GetNumEmptyTilesEiiii", 0x52E570},
        {"_ZN10Interior_c14SetCornerTilesEiiih", 0x52DFD8},
        {"_ZN10Interior_c9AddGotoPtEiiff", 0x52E9B0}};
    static const CalleeDesc calPlace[] = {
        {"_ZN10Interior_c14PlaceFurnitureEP11Furniture_ciifiiPiS2_h", 0x52CFDC}};
    static const CalleeDesc calGroup[] = {
        {"_ZN15InteriorGroup_c17GetRandomInteriorEv", 0x530BC0},
        {"_ZN15InteriorGroup_c9RemovePedEP4CPed", 0x531968},
        {"_ZN15InteriorGroup_c14ArePathsLoadedEv", 0x5313DC},
        {"_ZN10Interior_c4ExitEv", 0x52C5A8},
        {"_ZN10Interior_c13GetRandomTileEiPiS0_", 0x52E760},
        {"_ZN10Interior_c13GetTileCentreEffP5RwV3d", 0x52CD4C}};
    static const CalleeDesc calGlass[] = {
        {"_ZN6CGlass22GeneratePanesForWindowEj7CVectorS0_S0_S0_S0_fbbib", 0x6D0FB0},
        {"_ZN6CGlass25WindowRespondsToCollisionEP7CEntityf7CVectorS2_b", 0x6D14F4}};
    static const CalleeDesc calStream[] = {
        {"_ZN10CStreaming11RemoveModelEi", 0x391FF0},
        {"_ZN10CStreaming14RemoveCarModelEi", 0x394F58}};
    const GDesc* gd = gdInterior;
    // batch47: hitungan dari sizeof, bukan hardcoded.
    // Batch46 menambah gdStream indeks 15..17 tapi
    // nGlob tetap 15: seedStream menulis glob 15..17
    // yang tidak terdaftar (null) -> 7 case stream
    // crash di seed sebelum klaim.
    int nGlob = (int)(sizeof(gdInterior) / sizeof(gdInterior[0]));
    const CalleeDesc* callees = calInterior;
    int nCallee = (int)(sizeof(calInterior) / sizeof(calInterior[0]));
    const char* const* sinks = kInteriorSinks;
    int nSink = (int)(sizeof(kInteriorSinks) / sizeof(kInteriorSinks[0]));
    int group = 0; // 0 interior, 1 place, 2 group, 3 glass, 4 stream
    if (def.kind >= kPlaceFurn && def.kind <= kInCorner) {
        group = 1;
        callees = calPlace;
        nCallee = (int)(sizeof(calPlace) / sizeof(calPlace[0]));
        sinks = kPlaceSinks;
        nSink = (int)(sizeof(kPlaceSinks) / sizeof(kPlaceSinks[0]));
    } else if (def.kind >= kGroupExit && def.kind <= kSetupPaths) {
        group = 2;
        gd = gdGroup;
        nGlob = (int)(sizeof(gdGroup) / sizeof(gdGroup[0]));
        callees = calGroup;
        nCallee = (int)(sizeof(calGroup) / sizeof(calGroup[0]));
        sinks = kGroupSinks;
        nSink = (int)(sizeof(kGroupSinks) / sizeof(kGroupSinks[0]));
    } else if (def.kind >= kGlassCollision && def.kind <= kGlassBreak) {
        group = 3;
        gd = gdGlass;
        nGlob = (int)(sizeof(gdGlass) / sizeof(gdGlass[0]));
        callees = calGlass;
        nCallee = (int)(sizeof(calGlass) / sizeof(calGlass[0]));
        sinks = kGlassSinks;
        nSink = (int)(sizeof(kGlassSinks) / sizeof(kGlassSinks[0]));
    } else if (def.kind >= kAddImage) {
        group = 4;
        gd = gdStream;
        nGlob = (int)(sizeof(gdStream) / sizeof(gdStream[0]));
        callees = calStream;
        nCallee = (int)(sizeof(calStream) / sizeof(calStream[0]));
        sinks = kStreamSinks;
        nSink = (int)(sizeof(kStreamSinks) / sizeof(kStreamSinks[0]));
    }
    Sides s;
    SavedGlobals saved;
    std::string what = std::string("b3 setup ") + def.mangled;
    // batch52: guard setup/teardown terpisah (crash
    // utuh b3_furnish_lounge batch51 di luar guard
    // script). Buffer sigsetjmp baru per tahap;
    // destruktor sesudah restore manual = no-op,
    // saat crash daftar patch dikosongkan.
    crashInstall();
    bool setupOk = false;
    if (sigsetjmp(g_crashJmp, 1) == 0) {
        g_crashArmed = 1;
        setupOk = setup(c, s, saved, def.mangled, def.addr,
                        nullptr, 0, callees, nCallee, gd,
                        nGlob, sinks, nSink, nullptr, 0,
                        what.c_str());
        g_crashArmed = 0;
    } else {
        g_crashArmed = 0;
        saved.active = false;
        s.patches.clear();
        c.check(false,
                (std::string("b3 crash setup ") + def.mangled +
                 " sig" + num((long long)g_crashSig))
                    .c_str());
        return;
    }
    if (!setupOk)
        return;
    g_kind = def.kind;
    g_invokeFn = [] { invokeKind(); };
    auto seed = [&](int side, int variant) {
        if (group == 0 || group == 1) {
            seedInterior(side, variant);
            if (group == 1 && variant)
                fabU8(side, 5, 0x1B, 5);
            if (group == 1 && def.kind == kPlaceObj && variant)
                for (int i = 0; i < 8; ++i)
                    setPreBool("HasStealDataSetup", i, 0);
        } else if (group == 2) {
            seedGroup(side, variant);
            if (def.kind == kSetupShop) {
                // batch49: GetRandomTile(3) loop sampai tile
                // status 3; seed tiles nol = timeout 10 dtk
                // batch48. Interior A fab2/B fab4 tiles
                // +0x90[30][30] status goto semua.
                for (int in : {2, 4})
                    std::memset(fab(side, in) + 0x90, 3, 30 * 30);
            }
            if (def.kind == kSetupHouse && variant) {
                globPtr(side, 4, 0, 19);
                for (int i = 0; i < 8; ++i) {
                    setPreInt("PickGang", i, 8);
                    setPreInt("ChooseGangOccupation", i, 7);
                }
            }
        } else if (group == 3) {
            seedGlass(side, variant);
        } else {
            seedStream(side, variant);
            if (def.kind == kRemoveBig) {
                // batch50: entri pool model 20001 (rentang
                // TXD) agar RemoveModel memanggil
                // RemoveTxd; model 7 tidak pernah (want
                // mustahil, A/B batch49).
                *reinterpret_cast<int16_t*>(fab(side, 9) +
                                            0x60 + 0x32) = 20001;
                // batch51: seedStream hanya mengisi
                // modelInfoPtrs[0..19999]; model 20001
                // null -> crash kedua sisi sesudah Virt9.
                globPtr(side, 4, 20001 * 8, 13);
            }
            if (def.kind == kDeleteBehind) {
                // batch50: info model7 nextIndex -1 ->
                // kedua sisi skip sebelum FindPlayerPed
                // (want mustahil). Beri next valid.
                seedInfo(side, 7, 1, 2, 3, 123, -1);
            }
        }
    };
    std::string base = std::string("b3 ") + def.mangled;
    script(c, {std::string(def.wantSink) + "[sink]", "state "},
           {"asing"}, (base + " dasar").c_str(),
           [&](int side) {
               g_variant = 0;
               seed(side, 0);
               invokeClaim();
               dumpState();
           });
    script(c, {"state "}, {"asing"},
           (base + " varian").c_str(), [&](int side) {
               g_variant = 1;
               seed(side, 1);
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=1)", "state "}, {"asing"},
           (base + " reentransi").c_str(), [&](int side) {
               g_variant = 0;
               seed(side, 0);
               setMutate(def.mutSink, 1, 1,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)", "state "}, {"asing"},
           (base + " mutasi").c_str(), [&](int side) {
               g_variant = 0;
               seed(side, 0);
               setMutate(def.mutSink, 1, 2, [group](int) {
                   if (group == 0 || group == 1)
                       fabU8(g_side, 2, 2, 20);
                   else if (group == 2)
                       fab(g_side, 1)[0x1B] = 1;
                   else if (group == 3)
                       fabI32(g_side, 1, 0x1A4, 0x30);
                   else
                       globI32(g_side, 5, 0, 424242);
               });
               invokeClaim();
               dumpState();
           });
    crashInstall();
    if (sigsetjmp(g_crashJmp, 1) == 0) {
        g_crashArmed = 1;
        saved.restore();
        s.restore();
        g_crashArmed = 0;
    } else {
        g_crashArmed = 0;
        saved.active = false;
        s.patches.clear();
        c.check(false,
                (std::string("b3 crash teardown ") +
                 def.mangled + " sig" +
                 num((long long)g_crashSig))
                    .c_str());
    }
}

} // namespace batch3world

// Case: satu DT_TEST literal per simbol. Callee
// direct-bl jalan asli diungkapkan di audit akhir;
// sink PLT/GOT badan+closure direkam, isi seberang
// sink tidak diklaim.
DT_TEST(batch3world, b3_bedroom_table_item, "_ZN10Interior_c20Bedroom_AddTableItemEiiiiii") {
    batch3world::runCase(c, {"_ZN10Interior_c20Bedroom_AddTableItemEiiiiii", 0x52F738, batch3world::kBedroom, "GetFurniture", "GetFurniture"});
}
DT_TEST(batch3world, b3_lounge_hifi, "_ZN10Interior_c14Lounge_AddHifiEiiii") {
    batch3world::runCase(c, {"_ZN10Interior_c14Lounge_AddHifiEiiii", 0x533824, batch3world::kHifi, "GetFurniture", "GetFurniture"});
}
DT_TEST(batch3world, b3_lounge_tv, "_ZN10Interior_c12Lounge_AddTVEiiii") {
    batch3world::runCase(c, {"_ZN10Interior_c12Lounge_AddTVEiiii", 0x5333E4, batch3world::kTV, "GetFurniture", "GetFurniture"});
}
DT_TEST(batch3world, b3_shop_counter, "_ZN10Interior_c17Shop_PlaceCounterEh") {
    batch3world::runCase(c, {"_ZN10Interior_c17Shop_PlaceCounterEh", 0x53698C, batch3world::kCounter, "GetFurniture", "GetFurniture"});
}
DT_TEST(batch3world, b3_shop_fixed_units, "_ZN10Interior_c20Shop_PlaceFixedUnitsEv") {
    batch3world::runCase(c, {"_ZN10Interior_c20Shop_PlaceFixedUnitsEv", 0x535D40, batch3world::kFixed, "GetFurniture", "GetFurniture"});
}
DT_TEST(batch3world, b3_office_desk, "_ZN10Interior_c16Office_PlaceDeskEiiiihi") {
    batch3world::runCase(c, {"_ZN10Interior_c16Office_PlaceDeskEiiiihi", 0x5356C4, batch3world::kDesk, "GetFurniture", "GetFurniture"});
}
DT_TEST(batch3world, b3_shop_3piece, "_ZN10Interior_c20Shop_Place3PieceUnitEiiiii") {
    batch3world::runCase(c, {"_ZN10Interior_c20Shop_Place3PieceUnitEiiiii", 0x536668, batch3world::k3Piece, "GetFurniture", "GetFurniture"});
}
DT_TEST(batch3world, b3_office_edge_fillers, "_ZN10Interior_c23Office_PlaceEdgeFillersEiiiii") {
    batch3world::runCase(c, {"_ZN10Interior_c23Office_PlaceEdgeFillersEiiiii", 0x5358A8, batch3world::kEdgeFillers, "rand", "rand"});
}
DT_TEST(batch3world, b3_office_edge_desks, "_ZN10Interior_c21Office_PlaceEdgeDesksEiiiii") {
    batch3world::runCase(c, {"_ZN10Interior_c21Office_PlaceEdgeDesksEiiiii", 0x535504, batch3world::kEdgeDesks, "rand", "rand"});
}
DT_TEST(batch3world, b3_shop_edge_units, "_ZN10Interior_c19Shop_PlaceEdgeUnitsEiiii") {
    batch3world::runCase(c, {"_ZN10Interior_c19Shop_PlaceEdgeUnitsEiiii", 0x53688C, batch3world::kEdgeUnits, "rand", "rand"});
}
DT_TEST(batch3world, b3_office_desk_quad, "_ZN10Interior_c20Office_PlaceDeskQuadEiiii") {
    batch3world::runCase(c, {"_ZN10Interior_c20Office_PlaceDeskQuadEiiii", 0x535B20, batch3world::kDeskQuad, "GetFurniture", "GetFurniture"});
}
DT_TEST(batch3world, b3_office_furnish_center, "_ZN10Interior_c20Office_FurnishCenterEv") {
    batch3world::runCase(c, {"_ZN10Interior_c20Office_FurnishCenterEv", 0x535404, batch3world::kFurnishCenter, "GetFurniture", "GetFurniture"});
}
DT_TEST(batch3world, b3_shop_furnish_edges, "_ZN10Interior_c17Shop_FurnishEdgesEv") {
    batch3world::runCase(c, {"_ZN10Interior_c17Shop_FurnishEdgesEv", 0x535E2C, batch3world::kShopEdges, "GetFurniture", "GetFurniture"});
}
DT_TEST(batch3world, b3_office_furnish_edges, "_ZN10Interior_c19Office_FurnishEdgesEv") {
    batch3world::runCase(c, {"_ZN10Interior_c19Office_FurnishEdgesEv", 0x5350D0, batch3world::kOfficeEdges, "GetFurniture", "GetFurniture"});
}
DT_TEST(batch3world, b3_furnish_office, "_ZN10Interior_c13FurnishOfficeEv") {
    batch3world::runCase(c, {"_ZN10Interior_c13FurnishOfficeEv", 0x534EEC, batch3world::kFurnishOffice, "GetFurniture", "GetFurniture"});
}
DT_TEST(batch3world, b3_place_furniture, "_ZN10Interior_c14PlaceFurnitureEP11Furniture_ciifiiPiS2_h") {
    batch3world::runCase(c, {"_ZN10Interior_c14PlaceFurnitureEP11Furniture_ciifiiPiS2_h", 0x52CFDC, batch3world::kPlaceFurn, "ListGetNumItems", "ListGetNumItems"});
}
DT_TEST(batch3world, b3_place_object, "_ZN10Interior_c11PlaceObjectEhP11Furniture_cffff") {
    batch3world::runCase(c, {"_ZN10Interior_c11PlaceObjectEhP11Furniture_cffff", 0x52DC48, batch3world::kPlaceObj, "ListGetNumItems", "ListGetNumItems"});
}
DT_TEST(batch3world, b3_place_on_wall, "_ZN10Interior_c20PlaceFurnitureOnWallEiiifiiiiPiS0_S0_S0_S0_S0_") {
    batch3world::runCase(c, {"_ZN10Interior_c20PlaceFurnitureOnWallEiiifiiiiPiS0_S0_S0_S0_S0_", 0x52D810, batch3world::kOnWall, "GetFurniture", "GetFurniture"});
}
DT_TEST(batch3world, b3_place_in_corner, "_ZN10Interior_c22PlaceFurnitureInCornerEiiifiiiPiS0_S0_S0_S0_") {
    batch3world::runCase(c, {"_ZN10Interior_c22PlaceFurnitureInCornerEiiifiiiPiS0_S0_S0_S0_", 0x52DA70, batch3world::kInCorner, "GetFurniture", "GetFurniture"});
}
DT_TEST(batch3world, b3_kitchen_edges, "_ZN10Interior_c20Kitchen_FurnishEdgesEv") {
    batch3world::runCase(c, {"_ZN10Interior_c20Kitchen_FurnishEdgesEv", 0x532014, batch3world::kKitchenEdges, "GetFurniture", "GetFurniture"});
}
DT_TEST(batch3world, b3_furnish_kitchen, "_ZN10Interior_c14FurnishKitchenEv") {
    batch3world::runCase(c, {"_ZN10Interior_c14FurnishKitchenEv", 0x531DE0, batch3world::kFurnishKitchen, "GetFurniture", "GetFurniture"});
}
DT_TEST(batch3world, b3_furnish_bedroom, "_ZN10Interior_c14FurnishBedroomEv") {
    batch3world::runCase(c, {"_ZN10Interior_c14FurnishBedroomEv", 0x52ECCC, batch3world::kFurnishBedroom, "GetRandomId", "GetRandomId"});
}
DT_TEST(batch3world, b3_furnish_lounge, "_ZN10Interior_c13FurnishLoungeEv") {
    batch3world::runCase(c, {"_ZN10Interior_c13FurnishLoungeEv", 0x53288C, batch3world::kFurnishLounge, "GetFurniture", "GetFurniture"});
}
DT_TEST(batch3world, b3_group_exit, "_ZN15InteriorGroup_c4ExitEv") {
    batch3world::runCase(c, {"_ZN15InteriorGroup_c4ExitEv", 0x52F82C, batch3world::kGroupExit, "ReturnInteriorToPool", "ReturnInteriorToPool"});
}
DT_TEST(batch3world, b3_setup_shop_peds, "_ZN15InteriorGroup_c13SetupShopPedsEv") {
    batch3world::runCase(c, {"_ZN15InteriorGroup_c13SetupShopPedsEv", 0x531764, batch3world::kSetupShop, "StreamPedsForInterior", "StreamPedsForInterior"});
}
DT_TEST(batch3world, b3_setup_house_peds, "_ZN15InteriorGroup_c14SetupHousePedsEv") {
    batch3world::runCase(c, {"_ZN15InteriorGroup_c14SetupHousePedsEv", 0x531510, batch3world::kSetupHouse, "StreamPedsForInterior", "StreamPedsForInterior"});
}
DT_TEST(batch3world, b3_setup_paths, "_ZN15InteriorGroup_c10SetupPathsEv") {
    batch3world::runCase(c, {"_ZN15InteriorGroup_c10SetupPathsEv", 0x52FC60, batch3world::kSetupPaths, "StartNewInterior", "StartNewInterior"});
}
DT_TEST(batch3world, b3_glass_collision, "_ZN6CGlass25WindowRespondsToCollisionEP7CEntityf7CVectorS2_b") {
    batch3world::runCase(c, {"_ZN6CGlass25WindowRespondsToCollisionEP7CEntityf7CVectorS2_b", 0x6D14F4, batch3world::kGlassCollision, "ReportGlassCollision", "ReportGlassCollision"});
}
DT_TEST(batch3world, b3_glass_bullet, "_ZN6CGlass19WasGlassHitByBulletEP7CEntity7CVector") {
    batch3world::runCase(c, {"_ZN6CGlass19WasGlassHitByBulletEP7CEntity7CVector", 0x6D188C, batch3world::kGlassBullet, "rand", "ReportGlassCollision"});
}
DT_TEST(batch3world, b3_glass_explosion, "_ZN6CGlass25WindowRespondsToExplosionEP7CEntity7CVector") {
    batch3world::runCase(c, {"_ZN6CGlass25WindowRespondsToExplosionEP7CEntity7CVector", 0x6D1970, batch3world::kGlassExplosion, "ReportGlassCollision", "ReportGlassCollision"});
}
DT_TEST(batch3world, b3_glass_windscreen, "_ZN6CGlass21CarWindscreenShattersEP8CVehicleb") {
    batch3world::runCase(c, {"_ZN6CGlass21CarWindscreenShattersEP8CVehicleb", 0x6D1A00, batch3world::kGlassWindscreen, "GetColModel", "ReportGlassCollision"});
}
DT_TEST(batch3world, b3_glass_break, "_ZN6CGlass20BreakGlassPhysicallyE7CVectorf") {
    batch3world::runCase(c, {"_ZN6CGlass20BreakGlassPhysicallyE7CVectorf", 0x6D2328, batch3world::kGlassBreak, "TestSphereTriangle", "TestSphereTriangle"});
}
DT_TEST(batch3world, b3_add_image, "_ZN10CStreaming14AddImageToListEPKcb") {
    batch3world::runCase(c, {"_ZN10CStreaming14AddImageToListEPKcb", 0x39155C, batch3world::kAddImage, "CdStreamOpen", "CdStreamOpen"});
}
DT_TEST(batch3world, b3_init_image, "_ZN10CStreaming13InitImageListEv") {
    batch3world::runCase(c, {"_ZN10CStreaming13InitImageListEv", 0x3913F8, batch3world::kInitImage, "CdStreamOpen", "CdStreamOpen"});
}
DT_TEST(batch3world, b3_remove_model, "_ZN10CStreaming11RemoveModelEi") {
    batch3world::runCase(c, {"_ZN10CStreaming11RemoveModelEi", 0x391FF0, batch3world::kRemoveModel, "RemoveTxd", "RemoveTxd"});
}
DT_TEST(batch3world, b3_remove_big_buildings, "_ZN10CStreaming18RemoveBigBuildingsEv") {
    batch3world::runCase(c, {"_ZN10CStreaming18RemoveBigBuildingsEv", 0x3978F0, batch3world::kRemoveBig, "RemoveTxd", "RemoveTxd"});
}
DT_TEST(batch3world, b3_remove_inappropriate_peds, "_ZN10CStreaming28RemoveInappropriatePedModelsEv") {
    batch3world::runCase(c, {"_ZN10CStreaming28RemoveInappropriatePedModelsEv", 0x39B074, batch3world::kRemoveInappropriate, "IsPedAppropriate", "IsPedAppropriate"});
}
DT_TEST(batch3world, b3_delete_behind_camera, "_ZN10CStreaming39DeleteRwObjectsBehindCameraInSectorListER8CPtrListi") {
    batch3world::runCase(c, {"_ZN10CStreaming39DeleteRwObjectsBehindCameraInSectorListER8CPtrListi", 0x398E78, batch3world::kDeleteBehind, "FindPlayerPed", "FindPlayerPed"});
}
DT_TEST(batch3world, b3_delete_not_in_frustum, "_ZN10CStreaming39DeleteRwObjectsNotInFrustumInSectorListER8CPtrListi") {
    batch3world::runCase(c, {"_ZN10CStreaming39DeleteRwObjectsNotInFrustumInSectorListER8CPtrListi", 0x398F7C, batch3world::kDeleteFrustum, "EntityIsVisible", "EntityIsVisible"});
}

// ---------------------------------------------------------- audit
// Klaim file ini: 39 simbol / 39 case / 30352 byte
// badan ledger, semua World/Streaming status
// reversed, satu baris ledger, belum terklaim regex
// DT_TEST sebelum file ini (audit sendiri HEAD
// 33c6557: sisa 129 simbol / 107188 byte). Sesudah
// file ini sisa 90 simbol menurut audit itu.
// Callee direct-bl/tail jalan asli kedua sisi,
// tidak diganti perekam: Shop_GetRandomUnitType
// dan InteriorGroup_c::GetRandomInterior,
// ArePathsLoaded (verified); Lounge_AddSofaInfo,
// Lounge_AddChairInfo, Shop_AddShelfInfo,
// InteriorGroup_c::RemovePed,
// CGlass::GeneratePanesForWindow,
// CStreaming::RemoveCarModel (reversed, terklaim
// file sebelumnya; cabang vehicle RemoveModel
// tidak terpicu fabrikasi vtable perekam saat ini,
// jadi RemoveCarModel terverifikasi ada tetapi
// belum tentu terpanggil); chain diklaim file ini
// sendiri, TIDAK disebut verified: Shop_PlaceCounter,
// Office_PlaceDesk, Shop_Place3PieceUnit,
// Lounge_AddTV, Kitchen_FurnishEdges,
// Office_FurnishEdges, Office_PlaceDeskQuad,
// Office_FurnishCenter, Shop_PlaceEdgeUnits,
// Office_PlaceEdgeDesks, Office_PlaceEdgeFillers,
// PlaceFurniture, WindowRespondsToCollision,
// RemoveModel. Panggilan PLT ke PlaceFurniture/
// PlaceObject/PlaceFurnitureOnWall/InCorner di
// furnisher direkam sebagai sink; direct-bl ke
// PlaceFurniture di OnWall/InCorner jalan asli.
// FurnishOffice orig memanggil PLT Shop_FurnishCeiling
// (kosong) yang tidak dipanggil rev; tidak masuk
// daftar sink, orig menjalankan aslinya. Shop_
// FurnishEdges orig meng-inline GetRandomUnitType/
// AddShelfInfo, rev memanggil direct; static
// lastPlacement dan placedWater di-seed kedua sisi.
// Sink PLT/GOT badan+closure direkam GOT kedua DSO
// dengan handler fabrikasi yang dinyatakan
// (placefurn/onwall/incorner menulis out width/depth
// dan dir/along, findempty/randomtile/tilecentre,
// matctor/mattranslate, strcpy nyata, multiply3x3,
// plus handler batch sebelumnya); isi seberang sink
// tidak diklaim. Virtual DeleteRwObject/GetModelType/
// SetModelIndexNoCreate/SetIsStatic/AsAtomicModelInfoPtr
// adalah virtual sink vtable perekam.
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
// Initialise) dan dua __cxx_global_array_dtor
// 4 byte dilewati. Shop_FurnishAisles/FurnishShop
// tidak diklaim: sumber rev tampak tidak lengkap
// dibanding disassembly orig (848 byte, banyak
// AddGotoPt/rand/PlaceEdgeUnits/AddInteriorInfo/
// SetTilesStatus vs rev satu AddGotoPt) dan fix
// sumber belum terbukti disassembly+host test.
// InteriorGroup_c::SetupPeds/Update tidak diklaim
// (closure/inline belum terbukti cukup).
// BELUM TERBUKTI: file ini hanya compile-check
// NDK android26; belum dijalankan di perangkat
// (ADB offline), verified tidak naik dari file ini.
