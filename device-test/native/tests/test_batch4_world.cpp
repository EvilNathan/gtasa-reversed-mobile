// Differential A/B batch4 World/Streaming sisa:
// sudut direct-bl/tail-direct ke callee verified/
// terklaim/chain batch4 yang jalan asli kedua sisi,
// sink PLT/GOT badan+closure direkam GOT kedua DSO,
// oracle log+state persis, callee diungkapkan di
// audit akhir file. Badan tanpa direct-bl (IPL/
// mirrors/specialfx/coronas/escalator/clouds Render/
// CastXYZ) diklaim lewat sink PLT/GOT + state oracle
// dan diungkapkan sebagai tanpa direct-bl.
// Handler semantik fabrikasi dinyatakan di audit;
// isi seberang sink tidak diklaim; gate/skeleton
// tidak diklaim. Global badan+closure di-seed nol +
// fixup kedua sisi, disimpan/dipulihkan utuh
// (snapshot hash prefix global besar dan prefix
// 0x1000 tiap fabrikasi 0x4000). Setup gagal
// eksplisit bila fn klaim/callee orig bukan
// base+alamat ledger, rev hilang, slot GOT sink/
// global hilang atau target orig salah, atau
// storage global tumpang-tindih. Mutasi perekam +
// reentransi klaim yang sama di sink dinyatakan.
// BELUM TERBUKTI: belum dijalankan di perangkat
// (ADB offline); verified tidak naik dari file ini.
// Integrator regen cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py.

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

namespace batch4world {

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

constexpr int kNumFab = 24;
constexpr size_t kFabSize = 0x4000;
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
void* g_cbFn[2][8] = {};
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
constexpr int kMaxGlob = 160;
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
        // batch43: snapSize>size membaca global tetangga
        // (layout orig/rev beda) ke hash state -> log beda
        // semu; clamp ke size semantik.
        size_t sn = g_gdesc[i].snapSize ? g_gdesc[i].snapSize
                                        : g_gdesc[i].size;
        if (sn > g_gdesc[i].size) sn = g_gdesc[i].size;
        if (i) s += ",";
        s += hashTag(glob(g_side, i), sn);
    }
    s += "]f[";
    for (int i = 0; i < kNumFab; ++i) {
        if (i) s += ",";
        s += hashTag(g_fab[g_side][i], 0x1000);
    }
    return s + "]";
}

// ---------------------------------------------------------- sinks
enum class Ret { V, I, F, E, M, D };
enum class Handler {
    none, ptr, int_, bool_, float_, vec, ptrvec, cross,
    normalise, rgba, rsget, groundz, bonepos, calcscreen,
    xformpts, getmodelinfo, allocmat, updatematrix,
    matattach, matunity, matassign, matupdaterw, matvec,
    matmat, clumpcb, geomcb, vertline, memset_, strncpy_,
    strcmp_, sprintf_, sscanf_, sin_, cos_, atan2_, log_,
    ldexp_, stackfail, placefurn, onwall, incorner,
    findempty, randomtile, tilecentre, matctor,
    mattranslate, strcpy_, multiply3x3, memcpy_, strchr_, strrchr_, strcasecmp_, strncasecmp_, strncmp_, malloc_, fopen_, guardacq, hashkey, finditem, loadline2, getipldef, forallmatching, tellgangs, getzoneinfo, chunkheader, trianglepoint, colsphere, matcopy, rwmatinvert, rwmatscale, rwmattranslate, normalisemag, ostime, waterlevel, processlos, transformpoint, strlen_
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
    {"_Z10LittleTestv", "LittleTest", 0x4e0224, 0, 0, 0, Ret::V, Handler::none},
    {"_Z12CrossProductRK7CVectorS1_", "CrossProduct", 0x538ec4, 2, 0, 0, Ret::E, Handler::cross},
    {"_Z12DefinedStatev", "DefinedState", 0x6f4ec4, 0, 0, 0, Ret::V, Handler::none},
    {"_Z12RwRasterLockP8RwRasterhi", "RwRasterLock", 0x272f18, 3, 0, 0, Ret::I, Handler::ptr},
    {"_Z13FindPlayerPedi", "FindPlayerPed", 0x4efae0, 1, 0, 0, Ret::I, Handler::ptr},
    {"_Z13RpAtomicCloneP8RpAtomic", "RpAtomicClone", 0x2ba76c, 1, 0, 0, Ret::I, Handler::ptr},
    {"_Z13RpClumpCreatev", "RpClumpCreate", 0x2ba4ac, 0, 0, 0, Ret::I, Handler::ptr},
    {"_Z13RwFrameCreatev", "RwFrameCreate", 0x26f9e0, 0, 0, 0, Ret::I, Handler::ptr},
    {"_Z13RwTextureReadPKcS0_", "RwTextureRead", 0x2742c8, 2, 0, 0, Ret::I, Handler::ptr},
    {"_Z14Im2DRenderQuadfffffff", "Im2DRenderQuad", 0x6dbe74, 0, 7, 0, Ret::V, Handler::none},
    {"_Z14RwFrameDestroyP7RwFrame", "RwFrameDestroy", 0x26fd08, 1, 0, 0, Ret::I, Handler::ptr},
    {"_Z14RwRasterCreateiiii", "RwRasterCreate", 0x272e34, 4, 0, 0, Ret::I, Handler::ptr},
    {"_Z14RwRasterUnlockP8RwRaster", "RwRasterUnlock", 0x272954, 1, 0, 0, Ret::I, Handler::ptr},
    {"_Z15FindPlayerCoorsi", "FindPlayerCoors", 0x4efea8, 1, 0, 0, Ret::E, Handler::vec},
    {"_Z15FindPlayerSpeedi", "FindPlayerSpeed", 0x4f0378, 1, 0, 0, Ret::I, Handler::ptrvec},
    {"_Z15RwCameraDestroyP8RwCamera", "RwCameraDestroy", 0x26d3f8, 1, 0, 0, Ret::I, Handler::ptr},
    {"_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj", "RwIm3DTransform", 0x275d54, 4, 0, 0, Ret::I, Handler::bool_},
    {"_Z15RwRasterDestroyP8RwRaster", "RwRasterDestroy", 0x272b24, 1, 0, 0, Ret::I, Handler::ptr},
    {"_Z15RwTextureCreateP8RwRaster", "RwTextureCreate", 0x273f74, 1, 0, 0, Ret::I, Handler::ptr},
    {"_Z16RpAtomicSetFrameP8RpAtomicP7RwFrame", "RpAtomicSetFrame", 0x2ba5c8, 2, 0, 0, Ret::I, Handler::ptr},
    {"_Z16RpClumpAddAtomicP7RpClumpP8RpAtomic", "RpClumpAddAtomic", 0x2ba680, 2, 0, 0, Ret::I, Handler::ptr},
    {"_Z16RwRenderStateGet13RwRenderStatePv", "RwRenderStateGet", 0x27d6b8, 2, 0, 0, Ret::I, Handler::rsget},
    {"_Z16RwRenderStateSet13RwRenderStatePv", "RwRenderStateSet", 0x27d668, 2, 0, 0, Ret::I, Handler::ptr},
    {"_Z16RwTextureDestroyP9RwTexture", "RwTextureDestroy", 0x273e2c, 1, 0, 0, Ret::I, Handler::ptr},
    {"_Z16RwTextureSetNameP9RwTexturePKc", "RwTextureSetName", 0x274000, 2, 0, 0, Ret::I, Handler::ptr},
    {"_Z17FindPlayerVehicleib", "FindPlayerVehicle", 0x4efdec, 2, 0, 0, Ret::I, Handler::ptr},
    {"_Z18RwFrameSetIdentityP7RwFrame", "RwFrameSetIdentity", 0x270290, 1, 0, 0, Ret::I, Handler::ptr},
    {"_Z18RwTextureSetRasterP9RwTextureP8RwRaster", "RwTextureSetRaster", 0x273c28, 2, 0, 0, Ret::I, Handler::ptr},
    {"_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_", "RpClumpForAllAtomics", 0x2ba020, 3, 0, 0, Ret::I, Handler::clumpcb},
    {"_Z20RwFrameUpdateObjectsP7RwFrame", "RwFrameUpdateObjects", 0x26f7b4, 1, 0, 0, Ret::I, Handler::ptr},
    {"_Z20RwIm2DGetNearScreenZv", "RwIm2DGetNearScreenZ", 0x27d640, 0, 0, 0, Ret::F, Handler::float_},
    {"_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag", "RwV3dTransformPoints", 0x28235c, 4, 0, 0, Ret::I, Handler::xformpts},
    {"_Z22SetBrightMarkerColoursf", "SetBrightMarkerColours", 0x6f65b0, 0, 1, 0, Ret::V, Handler::none},
    {"_Z23emu_EnableAlphaModulatef", "emu_EnableAlphaModulate", 0x24d834, 0, 1, 0, Ret::V, Handler::none},
    {"_Z24emu_DisableAlphaModulatev", "emu_DisableAlphaModulate", 0x24d804, 0, 0, 0, Ret::V, Handler::none},
    {"_Z25RpGeometryForAllMaterialsP10RpGeometryPFP10RpMaterialS2_PvES3_", "RpGeometryForAllMaterials", 0x2bce78, 3, 0, 0, Ret::I, Handler::geomcb},
    {"_Z25_rwObjectHasFrameSetFramePvP7RwFrame", "rwObjectHasFrameSetFrame", 0x275cf0, 2, 0, 0, Ret::I, Handler::ptr},
    {"_Z28RwIm2DRenderPrimitive_BUGFIX15RwPrimitiveTypeP14RwOpenGLVertexi", "RwIm2DRenderPrimitive", 0x6f5dcc, 3, 0, 0, Ret::V, Handler::none},
    {"_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti", "RwIm3DRenderIndexedPrimitive", 0x275e70, 3, 0, 0, Ret::I, Handler::bool_},
    {"_Z33ReSetAmbientAndDirectionalColoursv", "ReSetAmbientColours", 0x6f6628, 0, 0, 0, Ret::V, Handler::none},
    {"_Z35RwIm2DRenderIndexedPrimitive_BUGFIX15RwPrimitiveTypeP14RwOpenGLVertexiPti", "RwIm2DRenderIndexedPrimitive", 0x6f5dd0, 5, 0, 0, Ret::V, Handler::none},
    {"_Z9RwIm3DEndv", "RwIm3DEnd", 0x275e20, 0, 0, 0, Ret::I, Handler::bool_},
    {"_ZN10CModelInfo12GetModelInfoEPKcPi", "GetModelInfo", 0x45c6cc, 2, 0, 0, Ret::I, Handler::getmodelinfo},
    {"_ZN10CPlaceable14AllocateMatrixEv", "AllocateMatrix", 0x4ebfd8, 1, 0, 0, Ret::V, Handler::allocmat},
    {"_ZN10CStreaming12RequestModelEii", "RequestModel", 0x3949e0, 2, 0, 0, Ret::V, Handler::none},
    {"_ZN10CStreaming22LoadAllRequestedModelsEb", "LoadAllRequestedModels", 0x396b28, 1, 0, 0, Ret::V, Handler::none},
    {"_ZN10CStreaming24FindMIPedSlotForInteriorEi", "FindMIPedSlotForInterior", 0x39bbd8, 1, 0, 0, Ret::I, Handler::int_},
    {"_ZN10Interior_c10IsPtInsideEP5RwV3dfff", "IsPtInside", 0x52cdec, 2, 3, 0, Ret::I, Handler::bool_},
    {"_ZN10Interior_c15AddInteriorInfoEiffiP7CEntity", "AddInteriorInfo", 0x52eb3c, 4, 2, 0, Ret::V, Handler::none},
    {"_ZN11CFileLoader8LoadLineEy", "LoadLine", 0x4d007c, 1, 0, 0, Ret::I, Handler::ptr},
    {"_ZN11CPopulation30LoadSpecificDriverModelsForCarEi", "LoadSpecificDriverModelsForCar", 0x5d0930, 1, 0, 0, Ret::V, Handler::none},
    {"_ZN11CPopulation6AddPedE8ePedTypejRK7CVectorb", "AddPed", 0x5ceb40, 4, 0, 0, Ret::I, Handler::ptr},
    {"_ZN11CPopulation9RemovePedEP4CPed", "PopulationRemovePed", 0x5cdc64, 1, 0, 0, Ret::V, Handler::none},
    {"_ZN12CAnimManager15AddAnimBlockRefEi", "AddAnimBlockRef", 0x4688b4, 1, 0, 0, Ret::V, Handler::none},
    {"_ZN12CAnimManager22GetAnimationBlockIndexEPKc", "GetAnimationBlockIndex", 0x46695c, 1, 0, 0, Ret::I, Handler::int_},
    {"_ZN12CAudioEngine25ReportGlassCollisionEventEiR7CVector", "ReportGlassCollision", 0x49b378, 3, 0, 0, Ret::V, Handler::none},
    {"_ZN12CTaskManager7SetTaskEP5CTaskib", "SetTask", 0x64e084, 4, 0, 0, Ret::V, Handler::none},
    {"_ZN14CBaseModelInfo6AddRefEv", "AddRef", 0x45b528, 1, 0, 0, Ret::V, Handler::none},
    {"_ZN15CLoadedCarGroup12CountMembersEv", "CountMembers", 0x5d16dc, 1, 0, 0, Ret::I, Handler::int_},
    {"_ZN15CRealTimeShadow18GetShadowRwTextureEv", "GetShadowRwTexture", 0x6dc900, 1, 0, 0, Ret::I, Handler::ptr},
    {"_ZN15CRealTimeShadow18SetLightPropertiesEffb", "SetLightProperties", 0x6dc604, 2, 2, 0, Ret::V, Handler::none},
    {"_ZN16CPedIntelligence23SetPedDecisionMakerTypeEi", "SetPedDecisionMakerType", 0x5ba338, 2, 0, 0, Ret::V, Handler::none},
    {"_ZN16FurnitureGroup_c11AddSubGroupEiiiiihhh", "AddSubGroup", 0x52aa2c, 8, 0, 1, Ret::V, Handler::none},
    {"_ZN16FurnitureGroup_c4InitEv", "FurnitureGroupInit", 0x52a9ec, 1, 0, 0, Ret::V, Handler::none},
    {"_ZN18CVisibilityPlugins23SetAtomicRenderCallbackEP8RpAtomicPFS1_S1_E", "SetAtomicRenderCallback", 0x6fb5a4, 2, 0, 0, Ret::V, Handler::none},
    {"_ZN23CTaskInteriorBeInOfficeC1EP15InteriorGroup_c", "CTaskInteriorBeInOfficeCtor", 0x640d98, 2, 0, 0, Ret::V, Handler::none},
    {"_ZN4CPed14IsPointerValidEv", "IsPointerValid", 0x59df64, 1, 0, 0, Ret::I, Handler::bool_},
    {"_ZN4CPed15GetBonePositionER5RwV3djb", "GetBonePosition", 0x59aee4, 4, 0, 0, Ret::V, Handler::bonepos},
    {"_ZN4CPed16SetCharCreatedByEh", "SetCharCreatedBy", 0x5958ac, 2, 0, 0, Ret::V, Handler::none},
    {"_ZN4CPed29GetEntityThatThisPedIsHoldingEv", "GetEntityThatThisPedIsHolding", 0x59ed54, 1, 0, 0, Ret::I, Handler::ptr},
    {"_ZN4Fx_c12GetFxQualityEv", "GetFxQuality", 0x436160, 1, 0, 0, Ret::I, Handler::int_},
    {"_ZN4Fx_c8AddGlassER7CVectorR6RwRGBAfi", "FxAddGlass", 0x435094, 4, 1, 0, Ret::V, Handler::none},
    {"_ZN5CGame25CanSeeOutSideFromCurrAreaEv", "CanSeeOutSideFromCurrArea", 0x4d6ca8, 0, 0, 0, Ret::I, Handler::bool_},
    {"_ZN5CRGBAC1Ehhhh", "CRGBACtor", 0x6c5998, 5, 0, 0, Ret::V, Handler::rgba},
    {"_ZN5CTasknwEm", "CTaskOpNew", 0x5d7414, 1, 0, 0, Ret::I, Handler::ptr},
    {"_ZN6CClock16GetIsTimeInRangeEhh", "GetIsTimeInRange", 0x4c2054, 2, 0, 0, Ret::I, Handler::bool_},
    {"_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly", "ProcessVerticalLine", 0x50a700, 8, 1, 2, Ret::I, Handler::vertline},
    {"_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity", "FindGroundZFor3DCoord", 0x50f408, 2, 3, 0, Ret::F, Handler::groundz},
    {"_ZN6CWorld6RemoveEP7CEntity", "CWorldRemove", 0x5073a0, 1, 0, 0, Ret::V, Handler::none},
    {"_ZN6List_c10RemoveItemEP10ListItem_c", "ListRemoveItem", 0x43d804, 2, 0, 0, Ret::V, Handler::none},
    {"_ZN6List_c7AddItemEP10ListItem_c", "ListAddItem", 0x43d7d4, 2, 0, 0, Ret::V, Handler::none},
    {"_ZN7CCamera15IsSphereVisibleERK7CVectorf", "IsSphereVisible", 0x3c0430, 2, 1, 0, Ret::I, Handler::bool_},
    {"_ZN7CEntity11GetColModelEv", "GetColModel", 0x4cdcdc, 1, 0, 0, Ret::I, Handler::ptr},
    {"_ZN7CEntity17RegisterReferenceEPPS_", "RegisterReference", 0x4f3b58, 2, 0, 0, Ret::V, Handler::none},
    {"_ZN7CMatrix6AttachEP11RwMatrixTagb", "CMatrixAttach", 0x53738c, 3, 0, 0, Ret::V, Handler::matattach},
    {"_ZN7CMatrix8SetUnityEv", "CMatrixSetUnity", 0x5377c8, 1, 0, 0, Ret::V, Handler::matunity},
    {"_ZN7CMatrixD1Ev", "CMatrixDtor", 0x537438, 1, 0, 0, Ret::V, Handler::none},
    {"_ZN7CMatrixaSERKS_", "CMatrixAssign", 0x5371b0, 2, 0, 0, Ret::I, Handler::matassign},
    {"_ZN7CSprite15CalcScreenCoorsERK5RwV3dPS0_PfS4_bb", "CalcScreenCoors", 0x6e9df8, 6, 0, 0, Ret::I, Handler::calcscreen},
    {"_ZN7CSprite16InitSpriteBufferEv", "InitSpriteBuffer", 0x6ea094, 0, 0, 0, Ret::V, Handler::none},
    {"_ZN7CSprite17FlushSpriteBufferEv", "FlushSpriteBuffer", 0x6e9fe8, 0, 0, 0, Ret::V, Handler::none},
    {"_ZN7CSprite26RenderBufferedOneXLUSpriteEfffffhhhsfh", "RenderBufferedOneXLUSprite", 0x6ea118, 5, 6, 0, Ret::V, Handler::none},
    {"_ZN7CVector9NormaliseEv", "CVectorNormalise", 0x5390c8, 1, 0, 0, Ret::F, Handler::normalise},
    {"_ZN8CCarCtrl20ChooseCarModelToLoadEi", "ChooseCarModelToLoad", 0x3b0240, 1, 0, 0, Ret::I, Handler::int_},
    {"_ZN8CFileMgr8OpenFileEPKcS1_", "OpenFile", 0x4d2b74, 2, 0, 0, Ret::I, Handler::int_},
    {"_ZN8CFileMgr9ChangeDirEPKc", "ChangeDir", 0x4d28b0, 1, 0, 0, Ret::V, Handler::none},
    {"_ZN8CFileMgr9CloseFileEy", "CloseFile", 0x4d2f4c, 1, 0, 0, Ret::V, Handler::none},
    {"_ZN8CPickups14GenerateNewOneE7CVectorjhjjbPc", "GenerateNewOne", 0x3e6488, 6, 3, 0, Ret::I, Handler::int_},
    {"_ZN8CPickups19RemovePickUpsInAreaEffffff", "RemovePickUpsInArea", 0x3e96d8, 0, 6, 0, Ret::V, Handler::none},
    {"_ZN8CPickups25GenerateNewOne_WeaponTypeE7CVector11eWeaponTypehjbPc", "GenerateNewOneWeaponType", 0x3e6890, 5, 3, 0, Ret::I, Handler::int_},
    {"_ZN9CColStore18HasCollisionLoadedERK7CVectori", "HasCollisionLoaded", 0x3a625c, 2, 0, 0, Ret::I, Handler::bool_},
    {"_ZN9CPopCycle27PickARandomGroupOfOtherPedsEv", "PickARandomGroupOfOtherPeds", 0x5cb30c, 0, 0, 0, Ret::I, Handler::int_},
    {"_ZN9CTxdStore11FindTxdSlotEPKc", "FindTxdSlot", 0x6f8ea0, 1, 0, 0, Ret::I, Handler::int_},
    {"_ZN9CTxdStore13PopCurrentTxdEv", "PopCurrentTxd", 0x6f92d4, 0, 0, 0, Ret::V, Handler::none},
    {"_ZN9CTxdStore13SetCurrentTxdEiPKc", "SetCurrentTxd", 0x6f91ec, 2, 0, 0, Ret::V, Handler::none},
    {"_ZN9CTxdStore14PushCurrentTxdEv", "PushCurrentTxd", 0x6f92a8, 0, 0, 0, Ret::V, Handler::none},
    {"_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix", "UpdateMatrix", 0x4ebca8, 2, 0, 0, Ret::V, Handler::updatematrix},
    {"_ZNK7CMatrix8UpdateRWEv", "CMatrixUpdateRW", 0x53757c, 1, 0, 0, Ret::V, Handler::matupdaterw},
    {"_ZNK8CVehicle20GetVehicleAppearanceEv", "GetVehicleAppearance", 0x6a65dc, 1, 0, 0, Ret::I, Handler::int_},
    {"_ZmlRK7CMatrixRK7CVector", "MatrixMulVector", 0x53906c, 2, 0, 0, Ret::E, Handler::matvec},
    {"_ZmlRK7CMatrixS1_", "MatrixMulMatrix", 0x5382b0, 2, 0, 0, Ret::M, Handler::matmat},
    {"__stack_chk_fail", "StackChkFail", 0x0, 0, 0, 0, Ret::V, Handler::stackfail},
    {"atan2f", "atan2f", 0x0, 0, 2, 0, Ret::F, Handler::atan2_},
    {"cosf", "cosf", 0x0, 0, 1, 0, Ret::F, Handler::cos_},
    {"ldexpf", "ldexpf", 0x0, 1, 1, 0, Ret::F, Handler::ldexp_},
    {"logf", "logf", 0x0, 0, 1, 0, Ret::F, Handler::log_},
    {"memset", "memset", 0x0, 3, 0, 0, Ret::I, Handler::memset_},
    {"rand", "rand", 0x0, 0, 0, 0, Ret::I, Handler::int_},
    {"sinf", "sinf", 0x0, 0, 1, 0, Ret::F, Handler::sin_},
    {"sprintf", "sprintf", 0x0, 8, 0, 0, Ret::I, Handler::sprintf_},
    {"sscanf", "sscanf", 0x0, 8, 0, 0, Ret::I, Handler::sscanf_},
    {"strcmp", "strcmp", 0x0, 2, 0, 0, Ret::I, Handler::strcmp_},
    {"strncpy", "strncpy", 0x0, 3, 0, 0, Ret::I, Handler::strncpy_},
    {"_ZN18FurnitureManager_c12GetFurnitureEiish", "GetFurniture", 0x52ac58, 5, 0, 0, Ret::I, Handler::ptr},
    {"_ZN18FurnitureManager_c11GetRandomIdEiih", "GetRandomId", 0x52ac90, 4, 0, 0, Ret::I, Handler::int_},
    {"_ZN10Interior_c11PlaceObjectEhP11Furniture_cffff", "PlaceObjectSink", 0x52dc48, 3, 4, 0, Ret::I, Handler::ptr},
    {"_ZN10Interior_c14PlaceFurnitureEP11Furniture_ciifiiPiS2_h", "PlaceFurnitureSink", 0x52cfdc, 8, 1, 1, Ret::I, Handler::placefurn},
    {"_ZN10Interior_c20PlaceFurnitureOnWallEiiifiiiiPiS0_S0_S0_S0_S0_", "PlaceOnWallSink", 0x52d810, 8, 1, 6, Ret::I, Handler::onwall},
    {"_ZN10Interior_c22PlaceFurnitureInCornerEiiifiiiPiS0_S0_S0_S0_", "PlaceInCornerSink", 0x52da70, 7, 1, 5, Ret::I, Handler::incorner},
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
    {"_Z11Multiply3x3RK7CVectorRK7CMatrix", "Multiply3x3_2dcf70", 0x538f38, 2, 0, 0, Ret::I, Handler::int_},
    {"_Z11RenderSceneb", "RenderScene", 0x4d85fc, 1, 0, 0, Ret::I, Handler::ptr},
    {"_Z12CdStreamReadiPvjj", "CdStreamRead", 0x38acb8, 4, 0, 0, Ret::I, Handler::int_},
    {"_Z12CdStreamSynci", "CdStreamSync", 0x38ae10, 1, 0, 0, Ret::I, Handler::int_},
    {"_Z13RpClumpRenderP7RpClump", "RpClumpRender", 0x2ba6a4, 1, 0, 0, Ret::I, Handler::ptr},
    {"_Z13RtDictDestroyP6RtDict", "RtDictDestroy", 0x28b2d0, 1, 0, 0, Ret::I, Handler::ptr},
    {"_Z13RwCameraClearP8RwCameraP6RwRGBAi", "RwCameraClear", 0x26d1e8, 3, 0, 0, Ret::I, Handler::ptr},
    {"_Z13RwFrameGetLTMP7RwFrame", "RwFrameGetLTM", 0x26fe10, 1, 0, 0, Ret::I, Handler::ptr},
    {"_Z13RwMatrixScaleP11RwMatrixTagPK5RwV3d15RwOpCombineType", "RwMatrixScale", 0x27ea9c, 3, 0, 0, Ret::I, Handler::rwmatscale},
    {"_Z13RwStreamCloseP8RwStreamPv", "RwStreamClose", 0x280d24, 2, 0, 0, Ret::I, Handler::int_},
    {"_Z14AsciiToGxtCharPKcPt", "AsciiToGxtChar", 0x6cbef0, 2, 0, 0, Ret::I, Handler::int_},
    {"_Z14OS_MutexObtainPv", "OS_MutexObtain", 0x31b5a0, 1, 0, 0, Ret::I, Handler::int_},
    {"_Z14RwMatrixInvertP11RwMatrixTagPKS_", "RwMatrixInvert", 0x27e7c8, 2, 0, 0, Ret::I, Handler::rwmatinvert},
    {"_Z14TransformPointR5RwV3dRK16CSimpleTransformRKS_", "TransformPoint", 0x4eb7e0, 3, 0, 0, Ret::V, Handler::transformpoint},
    {"_Z15OS_MutexReleasePv", "OS_MutexRelease", 0x31b5b4, 1, 0, 0, Ret::I, Handler::int_},
    {"_Z15OS_TimeAccuratev", "OS_TimeAccurate", 0x31fa84, 0, 0, 0, Ret::D, Handler::ostime},
    {"_Z15RpAtomicDestroyP8RpAtomic", "RpAtomicDestroy", 0x2ba534, 1, 0, 0, Ret::I, Handler::ptr},
    {"_Z16FindPlayerWantedi", "FindPlayerWanted", 0x4f0454, 1, 0, 0, Ret::I, Handler::ptr},
    {"_Z16RpMaterialCreatev", "RpMaterialCreate", 0x2be528, 0, 0, 0, Ret::I, Handler::ptr},
    {"_Z16RwFrameTranslateP7RwFramePK5RwV3d15RwOpCombineType", "RwFrameTranslate", 0x270060, 3, 0, 0, Ret::I, Handler::ptr},
    {"_Z17CdStreamGetStatusi", "CdStreamGetStatus", 0x38ada4, 1, 0, 0, Ret::I, Handler::int_},
    {"_Z17RwCameraEndUpdateP8RwCamera", "RwCameraEndUpdate", 0x26cf48, 1, 0, 0, Ret::I, Handler::ptr},
    {"_Z17RwMatrixTranslateP11RwMatrixTagPK5RwV3d15RwOpCombineType", "RwMatrixTranslate", 0x27ec8c, 3, 0, 0, Ret::I, Handler::rwmattranslate},
    {"_Z17SetAmbientColoursP10RwRGBAReal", "SetAmbientColours", 0x6f6750, 1, 0, 0, Ret::I, Handler::int_},
    {"_Z17emu_SetAltBlurAmtf", "emu_SetAltBlurAmt", 0x24fcec, 0, 1, 0, Ret::I, Handler::int_},
    {"_Z18RwRasterPopContextv", "RwRasterPopContext", 0x272c8c, 0, 0, 0, Ret::I, Handler::ptr},
    {"_Z18RwRasterRenderFastP8RwRasterii", "RwRasterRenderFast", 0x272a18, 3, 0, 0, Ret::I, Handler::ptr},
    {"_Z19ActivateDirectionalv", "ActivateDirectional", 0x6f6678, 0, 0, 0, Ret::I, Handler::int_},
    {"_Z19CdStreamGetLastPosnv", "CdStreamGetLastPosn", 0x38ae04, 0, 0, 0, Ret::I, Handler::int_},
    {"_Z19RsCameraBeginUpdateP8RwCamera", "RsCameraBeginUpdate", 0x5d48f8, 1, 0, 0, Ret::I, Handler::ptr},
    {"_Z19RwRasterPushContextP8RwRaster", "RwRasterPushContext", 0x272b94, 1, 0, 0, Ret::I, Handler::ptr},
    {"_Z19_rwStreamInitializeP8RwStreami12RwStreamType18RwStreamAccessTypePKv", "_rwStreamInitialize", 0x2807a8, 5, 0, 0, Ret::I, Handler::ptr},
    {"_Z19emu_SetAltRTGradingRK8RQVectorS1_S1_", "emu_SetAltRTGrading", 0x24fca8, 3, 0, 0, Ret::I, Handler::int_},
    {"_Z20RpMaterialSetTextureP10RpMaterialP9RwTexture", "RpMaterialSetTexture", 0x2be620, 2, 0, 0, Ret::I, Handler::ptr},
    {"_Z20emu_SetAltRTContrastffffff", "emu_SetAltRTContrast", 0x24fc04, 0, 6, 0, Ret::I, Handler::int_},
    {"_Z21RwIm3DRenderPrimitive15RwPrimitiveType", "RwIm3DRenderPrimitive", 0x275fd8, 1, 0, 0, Ret::I, Handler::ptr},
    {"_Z21SetDirectionalColoursP10RwRGBAReal", "SetDirectionalColours", 0x6f676c, 1, 0, 0, Ret::I, Handler::int_},
    {"_Z21emu_SetCameraPositionPf", "emu_SetCameraPosition", 0x252b70, 1, 0, 0, Ret::I, Handler::int_},
    {"_Z22emu_SetRenderingSpherePfh", "emu_SetRenderingSphere", 0x252b28, 2, 0, 0, Ret::I, Handler::ptr},
    {"_Z23FindPlayerCentreOfWorldi", "FindPlayerCentreOfWorld", 0x4f0480, 1, 0, 0, Ret::I, Handler::ptrvec},
    {"_Z23emu_ArraysShareResourceh", "emu_ArraysShareResource", 0x250628, 1, 0, 0, Ret::I, Handler::int_},
    {"_Z24JPegCompressScreenToFileP8RwCameraPKc", "JPegCompressScreenToFile", 0x573e9c, 2, 0, 0, Ret::I, Handler::int_},
    {"_Z26RtDictSchemaSetCurrentDictP12RtDictSchemaP6RtDict", "RtDictSchemaSetCurrentDict", 0x28b06c, 2, 0, 0, Ret::I, Handler::int_},
    {"_Z26RtDictSchemaStreamReadDictP12RtDictSchemaP8RwStream", "RtDictSchemaStreamReadDict", 0x28b444, 2, 0, 0, Ret::I, Handler::ptr},
    {"_Z27RwStreamReadChunkHeaderInfoP8RwStreamP17RwChunkHeaderInfo", "RwStreamReadChunkHeaderInfo", 0x27cd04, 2, 0, 0, Ret::I, Handler::chunkheader},
    {"_Z28RwIm2DRenderIndexedPrimitive15RwPrimitiveTypeP14RwOpenGLVertexiPti", "RwIm2DRenderIndexedPrimitive_90655f", 0x27d708, 5, 0, 0, Ret::I, Handler::ptr},
    {"_Z31RpMorphTargetCalcBoundingSpherePK13RpMorphTargetP8RwSphere", "RpMorphTargetCalcBoundingSphere", 0x2bc400, 2, 0, 0, Ret::I, Handler::int_},
    {"_ZN10CColSphere3SetEfRK7CVectorhhh", "Set", 0x3a4d0c, 5, 1, 0, Ret::V, Handler::colsphere},
    {"_ZN10CCullZones12PlayerNoRainEv", "PlayerNoRain", 0x6f457c, 0, 0, 0, Ret::I, Handler::bool_},
    {"_ZN10CCullZones9CamNoRainEv", "CamNoRain", 0x6f4568, 0, 0, 0, Ret::I, Handler::bool_},
    {"_ZN10CDirectory8FindItemEPKcRjS2_", "FindItem", 0x4ca334, 3, 0, 0, Ret::I, Handler::finditem},
    {"_ZN10CGameLogic17LaRiotsActiveHereEv", "LaRiotsActiveHere", 0x3cf7c4, 0, 0, 0, Ret::I, Handler::bool_},
    {"_ZN10CStreaming11RemoveModelEi", "RemoveModel", 0x391ff0, 1, 0, 0, Ret::I, Handler::int_},
    {"_ZN11CFileLoader13LoadClumpFileEP8RwStreamj", "LoadClumpFile", 0x4d054c, 3, 0, 0, Ret::I, Handler::bool_},
    {"_ZN11CFileLoader14LoadAtomicFileEP8RwStreamj", "LoadAtomicFile", 0x4d046c, 3, 0, 0, Ret::I, Handler::bool_},
    {"_ZN11CFileLoader19FinishLoadClumpFileEP8RwStreamj", "FinishLoadClumpFile", 0x4d07a4, 3, 0, 0, Ret::I, Handler::bool_},
    {"_ZN11CFileLoader8LoadLineEPPhRi", "LoadLine_49a9a0", 0x4d0108, 3, 0, 0, Ret::I, Handler::loadline2},
    {"_ZN11CPopulation19ManageAllPopulationEv", "ManageAllPopulation", 0x5cdca0, 1, 0, 0, Ret::I, Handler::int_},
    {"_ZN11CPopulation32RemoveSpecificDriverModelsForCarEi", "RemoveSpecificDriverModelsForCar", 0x5d09ac, 2, 0, 0, Ret::I, Handler::int_},
    {"_ZN11CTheScripts13RemoveThisPedEP4CPed", "RemoveThisPed", 0x419eb8, 2, 0, 0, Ret::I, Handler::int_},
    {"_ZN11CWaterLevel20GetWaterLevelNoWavesEfffPfS0_S0_", "GetWaterLevelNoWaves", 0x6ba8dc, 4, 3, 0, Ret::I, Handler::waterlevel},
    {"_ZN11RenderQueue5FlushEv", "Flush", 0x267878, 1, 0, 0, Ret::I, Handler::ptr},
    {"_ZN11RenderQueue7ProcessEv", "Process", 0x2677d4, 1, 0, 0, Ret::I, Handler::ptr},
    {"_ZN12CAnimManager12LoadAnimFileEP8RwStreambPA32_Kc", "LoadAnimFile", 0x46776c, 4, 0, 0, Ret::I, Handler::int_},
    {"_ZN12CAnimManager21CreateAnimAssocGroupsEv", "CreateAnimAssocGroups", 0x467328, 1, 0, 0, Ret::I, Handler::ptr},
    {"_ZN12CAnimManager21GetNumRefsToAnimBlockEi", "GetNumRefsToAnimBlock", 0x468914, 2, 0, 0, Ret::I, Handler::int_},
    {"_ZN12CAnimManager31RemoveAnimBlockRefWithoutDeleteEi", "RemoveAnimBlockRefWithoutDelete", 0x4688f4, 2, 0, 0, Ret::I, Handler::int_},
    {"_ZN12CMenuManager13MessageScreenEPcbb", "MessageScreen", 0x5163d8, 4, 0, 0, Ret::I, Handler::int_},
    {"_ZN12CPointLights8AddLightEh7CVectorS0_ffffhbP7CEntity", "AddLight", 0x6d5bc4, 4, 8, 0, Ret::I, Handler::int_},
    {"_ZN12CPostEffects28ImmediateModeRenderStatesSetEv", "ImmediateModeRenderStatesSet", 0x6d6f3c, 0, 0, 0, Ret::I, Handler::ptr},
    {"_ZN12CPostEffects30ImmediateModeRenderStatesStoreEv", "ImmediateModeRenderStatesStore", 0x6d6ea8, 0, 0, 0, Ret::I, Handler::ptr},
    {"_ZN12CPostEffects32ImmediateModeRenderStatesReStoreEv", "ImmediateModeRenderStatesReStore", 0x6d6fc0, 0, 0, 0, Ret::I, Handler::ptr},
    {"_ZN12RenderBuffer19RenderStuffInBufferEv", "RenderStuffInBuffer", 0x6dfbbc, 0, 0, 0, Ret::I, Handler::ptr},
    {"_ZN13CBrightLights23RenderOutGeometryBufferEv", "RenderOutGeometryBuffer", 0x6e6fbc, 0, 0, 0, Ret::I, Handler::ptr},
    {"_ZN13CQuadTreeNode14ForAllMatchingERK9CVector2DPFvS2_PvE", "ForAllMatching", 0x4f32f0, 2, 0, 0, Ret::V, Handler::forallmatching},
    {"_ZN13CQuadTreeNode7AddItemEPvRK5CRect", "AddItem", 0x4f3430, 2, 0, 0, Ret::I, Handler::int_},
    {"_ZN14CBaseModelInfo11Get2dEffectEi", "Get2dEffect", 0x45b5dc, 2, 0, 0, Ret::I, Handler::ptr},
    {"_ZN14CBaseModelInfo16SetTexDictionaryEPKcS1_", "SetTexDictionary", 0x45b4b4, 3, 0, 0, Ret::I, Handler::int_},
    {"_ZN14CBaseModelInfo18ClearTexDictionaryEv", "ClearTexDictionary", 0x45b50c, 1, 0, 0, Ret::I, Handler::ptr},
    {"_ZN14CBaseModelInfo9RemoveRefEv", "RemoveRef", 0x45b53c, 1, 0, 0, Ret::I, Handler::int_},
    {"_ZN14CLoadingScreen5PauseEv", "Pause", 0x520288, 1, 0, 0, Ret::I, Handler::int_},
    {"_ZN14CLoadingScreen8ContinueEv", "Continue", 0x52028c, 1, 0, 0, Ret::I, Handler::int_},
    {"_ZN15CRealTimeShadow15GetShadowCameraEv", "GetShadowCamera", 0x6dc6e8, 1, 0, 0, Ret::I, Handler::ptr},
    {"_ZN16CStreamedScripts12ReInitialiseEv", "ReInitialise", 0x3ff728, 1, 0, 0, Ret::I, Handler::int_},
    {"_ZN16CStreamedScripts18LoadStreamedScriptEP8RwStreami", "LoadStreamedScript", 0x3ff998, 3, 0, 0, Ret::I, Handler::int_},
    {"_ZN17CVehicleRecording4LoadEP8RwStreamii", "Load", 0x3ec6ec, 4, 0, 0, Ret::I, Handler::int_},
    {"_ZN18CVisibilityPlugins21RenderWeaponPedsForPCEv", "RenderWeaponPedsForPC", 0x6f99f4, 0, 0, 0, Ret::I, Handler::ptr},
    {"_ZN22CRealTimeShadowManager17DoShadowThisFrameEP9CPhysical", "DoShadowThisFrame", 0x6dcfd8, 2, 0, 0, Ret::I, Handler::bool_},
    {"_ZN22TextureDatabaseRuntime15UpdateStreamingEfb", "UpdateStreaming", 0x285dbc, 1, 1, 0, Ret::I, Handler::int_},
    {"_ZN25CAEWaterCannonAudioEntity10InitialiseEP12CWaterCannon", "Initialise", 0x496dd4, 2, 0, 0, Ret::I, Handler::int_},
    {"_ZN4CPad15StopPadsShakingEv", "StopPadsShaking", 0x4dc3bc, 1, 0, 0, Ret::I, Handler::int_},
    {"_ZN4CPad6GetPadEi", "GetPad", 0x4db628, 2, 0, 0, Ret::I, Handler::ptr},
    {"_ZN4CPed25CanBeDeletedEvenInVehicleEv", "CanBeDeletedEvenInVehicle", 0x59b150, 1, 0, 0, Ret::I, Handler::bool_},
    {"_ZN4Fx_c6RenderEP8RwCamerah", "Render", 0x433f54, 3, 0, 0, Ret::I, Handler::ptr},
    {"_ZN5CFont11PrintStringEffPt", "PrintString", 0x6cdeb0, 1, 2, 0, Ret::I, Handler::int_},
    {"_ZN5CFont12SetFontStyleEh", "SetFontStyle", 0x6ceff8, 1, 0, 0, Ret::I, Handler::int_},
    {"_ZN5CFont13SetBackgroundEhh", "SetBackground", 0x6cf18c, 2, 0, 0, Ret::I, Handler::int_},
    {"_ZN5CFont14SetOrientationEh", "SetOrientation", 0x6cf1dc, 1, 0, 0, Ret::I, Handler::int_},
    {"_ZN5CFont15SetProportionalEh", "SetProportional", 0x6cf17c, 1, 0, 0, Ret::I, Handler::int_},
    {"_ZN5CFont8SetColorE5CRGBA", "SetColor", 0x6cee0c, 1, 0, 0, Ret::I, Handler::int_},
    {"_ZN5CFont8SetScaleEf", "SetScale", 0x6cefbc, 0, 1, 0, Ret::I, Handler::ptr},
    {"_ZN6CBirds6RenderEv", "Render_b22226", 0x6c1d6c, 0, 0, 0, Ret::I, Handler::ptr},
    {"_ZN6CRadar19StreamRadarSectionsERK7CVector", "StreamRadarSections", 0x52975c, 2, 0, 0, Ret::I, Handler::int_},
    {"_ZN6CTimer6ResumeEv", "Resume", 0x5047f4, 0, 0, 0, Ret::I, Handler::int_},
    {"_ZN6CTimer7SuspendEv", "Suspend", 0x5047a4, 0, 0, 0, Ret::I, Handler::int_},
    {"_ZN6CWorld14ClearScanCodesEv", "ClearScanCodes", 0x50ce20, 0, 0, 0, Ret::I, Handler::ptr},
    {"_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7CEntitybbbbbbbb", "ProcessLineOfSight", 0x508c7c, 8, 0, 4, Ret::I, Handler::processlos},
    {"_ZN6CWorld31RemoveReferencesToDeletedObjectEP7CEntity", "RemoveReferencesToDeletedObject", 0x50f594, 1, 0, 0, Ret::I, Handler::int_},
    {"_ZN7CCamera19GetScreenFadeStatusEv", "GetScreenFadeStatus", 0x4b9d58, 1, 0, 0, Ret::I, Handler::int_},
    {"_ZN7CCamera20SetCameraUpForMirrorEv", "SetCameraUpForMirror", 0x4bcfd4, 1, 0, 0, Ret::I, Handler::int_},
    {"_ZN7CCamera21CalculateGroundHeightEj", "CalculateGroundHeight", 0x4ba958, 2, 0, 0, Ret::F, Handler::float_},
    {"_ZN7CCamera24RestoreCameraAfterMirrorEv", "RestoreCameraAfterMirror", 0x4bd168, 1, 0, 0, Ret::I, Handler::int_},
    {"_ZN7CEntity13GetIsOnScreenEv", "GetIsOnScreen", 0x4cbc98, 1, 0, 0, Ret::I, Handler::bool_},
    {"_ZN7CEntity13UpdateRwFrameEv", "UpdateRwFrame", 0x4cbaec, 1, 0, 0, Ret::I, Handler::int_},
    {"_ZN7CKeyGen15GetUppercaseKeyEPKc", "GetUppercaseKey", 0x4d7280, 1, 0, 0, Ret::I, Handler::hashkey},
    {"_ZN7CMatrix14SetRotateZOnlyEf", "SetRotateZOnly", 0x537958, 1, 1, 0, Ret::I, Handler::int_},
    {"_ZN7CMatrix16SetTranslateOnlyEfff", "SetTranslateOnly", 0x537894, 1, 3, 0, Ret::I, Handler::ptr},
    {"_ZN7CObject12CanBeDeletedEv", "CanBeDeleted", 0x53c750, 1, 0, 0, Ret::I, Handler::bool_},
    {"_ZN7CSprite18RenderOneXLUSpriteEfffffhhhsfhhhff", "RenderOneXLUSprite", 0x6ea5ac, 7, 8, 0, Ret::I, Handler::ptr},
    {"_ZN7CVector15NormaliseAndMagEv", "NormaliseAndMag", 0x539114, 1, 0, 0, Ret::F, Handler::normalisemag},
    {"_ZN7CWanted14AreFbiRequiredEv", "AreFbiRequired", 0x506090, 1, 0, 0, Ret::I, Handler::bool_},
    {"_ZN7CWanted15AreArmyRequiredEv", "AreArmyRequired", 0x5060b0, 1, 0, 0, Ret::I, Handler::bool_},
    {"_ZN7CWanted15AreSwatRequiredEv", "AreSwatRequired", 0x506070, 1, 0, 0, Ret::I, Handler::bool_},
    {"_ZN7CWanted18NumOfHelisRequiredEv", "NumOfHelisRequired", 0x5060d0, 1, 0, 0, Ret::I, Handler::int_},
    {"_ZN8CFileMgr17SetDirMyDocumentsEv", "SetDirMyDocuments", 0x4d29bc, 0, 0, 0, Ret::I, Handler::int_},
    {"_ZN8CFileMgr6SetDirEPKc", "SetDir", 0x4d293c, 1, 0, 0, Ret::I, Handler::int_},
    {"_ZN9CColAccel14isCacheLoadingEv", "isCacheLoading", 0x55151c, 0, 0, 0, Ret::I, Handler::bool_},
    {"_ZN9CColAccel9getIplDefEi", "getIplDef", 0x55194c, 1, 0, 0, Ret::M, Handler::getipldef},
    {"_ZN9CColAccel9setIplDefEi6IplDef", "setIplDef", 0x551910, 2, 0, 0, Ret::I, Handler::int_},
    {"_ZN9CColStore13LoadCollisionE7CVectorb", "LoadCollision", 0x3a5afc, 2, 3, 0, Ret::I, Handler::bool_},
    {"_ZN9CColStore24AddCollisionNeededAtPosnERK7CVector", "AddCollisionNeededAtPosn", 0x3a5904, 2, 0, 0, Ret::I, Handler::int_},
    {"_ZN9CColStore25EnsureCollisionIsInMemoryERK7CVector", "EnsureCollisionIsInMemory", 0x3a5ea4, 2, 0, 0, Ret::I, Handler::int_},
    {"_ZN9CColStore7LoadColEiPhi", "LoadCol", 0x3a579c, 4, 0, 0, Ret::I, Handler::bool_},
    {"_ZN9CGangWars32TellStreamingWhichGangsAreNeededEPi", "TellStreamingWhichGangsAreNeeded", 0x3d3d4c, 1, 0, 0, Ret::V, Handler::tellgangs},
    {"_ZN9CIplStore19AddIplsNeededAtPosnERK7CVector", "AddIplsNeededAtPosn", 0x33c140, 1, 0, 0, Ret::I, Handler::int_},
    {"_ZN9CPathFind16LoadPathFindDataEP8RwStreami", "LoadPathFindData", 0x3db4ec, 3, 0, 0, Ret::I, Handler::ptr},
    {"_ZN9CPathFind17IsWaterNodeNearbyE7CVectorf", "IsWaterNodeNearby", 0x3e0ccc, 1, 4, 0, Ret::I, Handler::bool_},
    {"_ZN9CPathFind21LoadSceneForPathNodesE7CVector", "LoadSceneForPathNodes", 0x3e0aac, 1, 3, 0, Ret::I, Handler::ptr},
    {"_ZN9CPhysical12RemoveAndAddEv", "RemoveAndAdd", 0x4e08d0, 1, 0, 0, Ret::I, Handler::int_},
    {"_ZN9CPhysical8GetSpeedE7CVector", "GetSpeed", 0x4e1038, 1, 3, 0, Ret::F, Handler::float_},
    {"_ZN9CPopCycle33PickPedMIToStreamInForCurrentZoneEv", "PickPedMIToStreamInForCurrentZone", 0x5cae78, 1, 0, 0, Ret::I, Handler::int_},
    {"_ZN9CRenderer21ShouldModelBeStreamedEP7CEntityRK7CVectorf", "ShouldModelBeStreamed", 0x4f6e24, 2, 1, 0, Ret::I, Handler::bool_},
    {"_ZN9CRenderer23ConstructReflectionListEv", "ConstructReflectionList", 0x4f4220, 0, 0, 0, Ret::I, Handler::ptr},
    {"_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBA", "DrawRect", 0x6ee91c, 2, 0, 0, Ret::I, Handler::int_},
    {"_ZN9CTheZones11GetZoneInfoEPK7CVectorPP5CZone", "GetZoneInfo", 0x513034, 2, 0, 0, Ret::I, Handler::getzoneinfo},
    {"_ZN9CTheZones20GetLevelFromPositionEPK7CVector", "GetLevelFromPosition", 0x512498, 1, 0, 0, Ret::I, Handler::int_},
    {"_ZN9CTxdStore13FinishLoadTxdEiP8RwStream", "FinishLoadTxd", 0x6f90a0, 3, 0, 0, Ret::I, Handler::bool_},
    {"_ZN9CTxdStore22RemoveRefWithoutDeleteEi", "RemoveRefWithoutDelete", 0x6f9364, 2, 0, 0, Ret::I, Handler::int_},
    {"_ZN9CTxdStore6AddRefEi", "AddRef_d300aa", 0x6f9068, 2, 0, 0, Ret::I, Handler::int_},
    {"_ZNK14CCollisionData16GetTrianglePointER7CVectori", "GetTrianglePoint", 0x3a44b8, 3, 0, 0, Ret::V, Handler::trianglepoint},
    {"_ZNK16CPedIntelligence11GetTaskSwimEv", "GetTaskSwim", 0x5b5c4c, 1, 0, 0, Ret::I, Handler::ptr},
    {"_ZNK16CPedIntelligence14GetTaskJetPackEv", "GetTaskJetPack", 0x5b5c94, 1, 0, 0, Ret::I, Handler::ptr},
    {"_ZNK16CSimpleTransform14UpdateRwMatrixEP11RwMatrixTag", "UpdateRwMatrix", 0x4ebc2c, 2, 0, 0, Ret::I, Handler::int_},
    {"_ZNK4CPed8IsPlayerEv", "IsPlayer", 0x595400, 1, 0, 0, Ret::I, Handler::bool_},
    {"_ZNK7CMatrix14UpdateRwMatrixEP11RwMatrixTag", "UpdateRwMatrix_bfd5d1", 0x537688, 2, 0, 0, Ret::I, Handler::int_},
    {"_ZNK9CPhysical18GetLightingFromColEb", "GetLightingFromCol", 0x4eb144, 2, 0, 0, Ret::F, Handler::float_},
    {"__cxa_guard_acquire", "__cxa_guard_acquire", 0x0, 0, 0, 0, Ret::I, Handler::guardacq},
    {"__cxa_guard_release", "__cxa_guard_release", 0x0, 0, 0, 0, Ret::V, Handler::none},
    {"fclose", "fclose", 0x0, 0, 0, 0, Ret::I, Handler::int_},
    {"fopen", "fopen", 0x0, 0, 0, 0, Ret::I, Handler::fopen_},
    {"free", "free", 0x0, 0, 0, 0, Ret::V, Handler::none},
    {"malloc", "malloc", 0x0, 0, 0, 0, Ret::I, Handler::malloc_},
    {"memcpy", "memcpy", 0x0, 0, 0, 0, Ret::I, Handler::memcpy_},
    {"strcasecmp", "strcasecmp", 0x0, 0, 0, 0, Ret::I, Handler::strcasecmp_},
    {"strchr", "strchr", 0x0, 0, 0, 0, Ret::I, Handler::strchr_},
    {"strlen", "strlen", 0x0, 1, 0, 0, Ret::I, Handler::strlen_},
    {"strncasecmp", "strncasecmp", 0x0, 0, 0, 0, Ret::I, Handler::strncasecmp_},
    {"strncmp", "strncmp", 0x0, 0, 0, 0, Ret::I, Handler::strncmp_},
    {"strrchr", "strrchr", 0x0, 0, 0, 0, Ret::I, Handler::strrchr_},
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
    double retD = 0.0;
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
        if (p) {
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
            for (int i = 0; i < 5; ++i)
                if (a.st[i])
                    *reinterpret_cast<int*>(a.st[i]) = vals[i];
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

    case Handler::memcpy_: {
        unsigned char* d = (unsigned char*)a.x[0];
        const unsigned char* s =
            (const unsigned char*)a.x[1];
        if (d && s && a.x[2] < 0x100000) {
            if (d < s)
                for (size_t i = 0; i < (size_t)a.x[2]; ++i)
                    d[i] = s[i];
            else
                for (size_t i = (size_t)a.x[2]; i-- > 0;)
                    d[i] = s[i];
        }
        a.retI = a.x[0]; break; }
    case Handler::strchr_: {
        const char* s = (const char*)a.x[0];
        const char* r = nullptr;
        if (s) {
            size_t i = 0;
            while (true) {
                if (s[i] == (char)a.x[1]) { r = s + i; break; }
                if (!s[i]) break;
                ++i;
            }
        }
        a.retI = (uint64_t)r; break; }
    case Handler::strrchr_: {
        const char* s = (const char*)a.x[0];
        const char* r = nullptr;
        if (s)
            for (size_t i = 0;; ++i) {
                if (s[i] == (char)a.x[1]) r = s + i;
                if (!s[i]) break;
            }
        a.retI = (uint64_t)r; break; }
    case Handler::strcasecmp_: {
        const unsigned char* s =
            (const unsigned char*)a.x[0];
        const unsigned char* t =
            (const unsigned char*)a.x[1];
        auto low = [](unsigned char c) {
            return (c >= 'A' && c <= 'Z')
                       ? (unsigned char)(c + 32) : c;
        };
        int r = 0;
        if (s && t) {
            size_t i = 0;
            while (s[i] && low(s[i]) == low(t[i])) ++i;
            r = (int)low(s[i]) - (int)low(t[i]);
        }
        a.retI = (uint64_t)(int64_t)r; break; }
    case Handler::strncasecmp_: {
        const unsigned char* s =
            (const unsigned char*)a.x[0];
        const unsigned char* t =
            (const unsigned char*)a.x[1];
        auto low = [](unsigned char c) {
            return (c >= 'A' && c <= 'Z')
                       ? (unsigned char)(c + 32) : c;
        };
        int r = 0;
        if (s && t)
            for (size_t i = 0; i < (size_t)a.x[2]; ++i) {
                r = (int)low(s[i]) - (int)low(t[i]);
                if (r || !s[i]) break;
            }
        a.retI = (uint64_t)(int64_t)r; break; }
    case Handler::strncmp_: {
        const unsigned char* s =
            (const unsigned char*)a.x[0];
        const unsigned char* t =
            (const unsigned char*)a.x[1];
        int r = 0;
        if (s && t)
            for (size_t i = 0; i < (size_t)a.x[2]; ++i) {
                r = (int)s[i] - (int)t[i];
                if (r || !s[i]) break;
            }
        a.retI = (uint64_t)(int64_t)r; break; }
    case Handler::strlen_: {
        const char* s = (const char*)a.x[0];
        size_t n = 0;
        if (s) while (s[n]) ++n;
        a.retI = n; break; }
    case Handler::malloc_:
        a.retI = reinterpret_cast<uint64_t>(retPtr(sink)); break;
    case Handler::fopen_:
        a.retI = reinterpret_cast<uint64_t>(retPtr(sink)); break;
    case Handler::guardacq:
        a.retI = g_pre.retBool[sink][ci] ? 1 : 0; break;
    case Handler::hashkey: {
        uint32_t h = 0; const char* s = (const char*)a.x[0];
        if (s) for (; *s; ++s) h = h * 31u + (unsigned char)*s;
        a.retI = h ? h : 7; break; }
    case Handler::finditem:
        if (a.x[1]) *reinterpret_cast<uint32_t*>(a.x[1]) = 100;
        if (a.x[2]) *reinterpret_cast<uint32_t*>(a.x[2]) = 3;
        a.retI = g_pre.retBool[sink][ci] ? 1 : 0; break;
    case Handler::loadline2: {
        // Fabrikasi: majukan *buffer melewati newline,
        // NUL-kan newline, kembalikan awal baris.
        char** pp = reinterpret_cast<char**>(a.x[0]);
        if (!pp || !*pp || !**pp) { a.retI = 0; break; }
        char* start = *pp; char* nl = std::strchr(start, '\n');
        if (nl) { *nl = 0; *pp = nl + 1; } else *pp = start + std::strlen(start);
        a.retI = reinterpret_cast<uint64_t>(start); break; }
    case Handler::getipldef:
        if (a.x8) std::memcpy((void*)a.x8, fab(g_side, 9), 0x34);
        break;
    case Handler::forallmatching: {
        // Fabrikasi QuadTree: panggil callback literal
        // sekali dengan def fabrikasi fab9.
        if (a.x[2]) {
            using Cb = void (*)(const void*, void*);
            g_inRecorder = false;
            reinterpret_cast<Cb>(a.x[2])((const void*)a.x[1], fab(g_side, 9));
            g_inRecorder = true;
            bool savedRec = g_inRecorder; g_inRecorder = true;
            out("callback-literal(" + snap() + ")"); g_inRecorder = savedRec;
        }
        break; }
    case Handler::tellgangs:
        if (a.x[0]) { int* p = (int*)a.x[0]; p[0]=1; p[1]=0; p[2]=1; p[3]=0; }
        break;
    case Handler::getzoneinfo:
        if (a.x[1]) *reinterpret_cast<void**>(a.x[1]) = fab(g_side, 19);
        a.retI = reinterpret_cast<uint64_t>(fab(g_side, 19)); break;
    case Handler::chunkheader:
        if (a.x[1]) { uint32_t* p=(uint32_t*)a.x[1]; p[0]=g_pre.retInt[sink][ci]; p[1]=16; p[2]=0; }
        a.retI = 1; break;
    case Handler::trianglepoint:
        if (a.x[1]) *asVec(a.x[1]) = g_pre.retVec[sink][ci];
        break;
    case Handler::colsphere:
        if (a.x[0]) { float* f=(float*)a.x[0]; f[0]=argF(a,0); f[1]=1.0f; f[2]=2.0f; f[3]=3.0f; }
        break;
    case Handler::matcopy:
        if (a.x[0] && a.x[1]) std::memcpy((void*)a.x[1], (const void*)a.x[0], 0x40);
        break;
    case Handler::rwmatinvert:
        if (a.x[0]) matIdentity(reinterpret_cast<unsigned char*>(a.x[0]));
        a.retI = a.x[0]; break;
    case Handler::rwmatscale:
    case Handler::rwmattranslate:
        a.retI = a.x[0]; break;
    case Handler::normalisemag: {
        Vec* v = asVec(a.x[0]);
        float len = std::sqrt(v->x*v->x + v->y*v->y + v->z*v->z);
        if (len > 0.0f) { v->x/=len; v->y/=len; v->z/=len; }
        a.retF = len; break; }
    case Handler::ostime:
        a.retD = 1000.0 + ci; break;
    case Handler::waterlevel:
        if (a.x[0]) *reinterpret_cast<float*>(a.x[0]) = 25.0f;
        if (a.x[1]) *reinterpret_cast<float*>(a.x[1]) = 0.0f;
        if (a.x[2]) *reinterpret_cast<float*>(a.x[2]) = 0.0f;
        a.retI = g_pre.retBool[sink][ci] ? 1 : 0; break;
    case Handler::processlos:
        if (a.x[3]) *reinterpret_cast<void**>(a.x[3]) = retPtr(sink);
        a.retI = g_pre.retBool[sink][ci] ? 1 : 0; break;
    case Handler::transformpoint:
        if (a.x[0] && a.x[2]) *asVec(a.x[0]) = *asVec(a.x[2]);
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
    else if (sd.ret == Ret::D)
        line += ",ret=" + num((long long)a.retD);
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
            h == Handler::sscanf_ || h == Handler::memcpy_ || h == Handler::strchr_ || h == Handler::strrchr_ || h == Handler::strcasecmp_ || h == Handler::strncasecmp_ || h == Handler::strncmp_ || h == Handler::strcpy_ || h == Handler::strlen_) { // batch46: tanpa strlen_ nyata, std::string(sd.name) di setup sesudah sink strlen ter-patch berpanjang 0 -> gate strncasecmp found=0,0; tanpa strcpy_ seed string tidak tersalin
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
            h == Handler::ldexp_ || h == Handler::normalise || h == Handler::normalisemag) {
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
double recDouble(REC_PARAMS) {
    if (!recActive()) return 0.0;
    RecArgs a = REC_CAPTURE;
    recCore(I, a);
    return a.retD;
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
        case Ret::D:                                                   \
            return reinterpret_cast<void*>(&recDouble<IDX>);             \
        }                                                              \
        return nullptr;
        REC_CASE(0) REC_CASE(1) REC_CASE(2) REC_CASE(3) REC_CASE(4) REC_CASE(5) REC_CASE(6) REC_CASE(7) REC_CASE(8) REC_CASE(9) REC_CASE(10) REC_CASE(11) REC_CASE(12) REC_CASE(13) REC_CASE(14) REC_CASE(15) REC_CASE(16) REC_CASE(17) REC_CASE(18) REC_CASE(19) REC_CASE(20) REC_CASE(21) REC_CASE(22) REC_CASE(23) REC_CASE(24) REC_CASE(25) REC_CASE(26) REC_CASE(27) REC_CASE(28) REC_CASE(29) REC_CASE(30) REC_CASE(31) REC_CASE(32) REC_CASE(33) REC_CASE(34) REC_CASE(35) REC_CASE(36) REC_CASE(37) REC_CASE(38) REC_CASE(39) REC_CASE(40) REC_CASE(41) REC_CASE(42) REC_CASE(43) REC_CASE(44) REC_CASE(45) REC_CASE(46) REC_CASE(47) REC_CASE(48) REC_CASE(49) REC_CASE(50) REC_CASE(51) REC_CASE(52) REC_CASE(53) REC_CASE(54) REC_CASE(55) REC_CASE(56) REC_CASE(57) REC_CASE(58) REC_CASE(59) REC_CASE(60) REC_CASE(61) REC_CASE(62) REC_CASE(63) REC_CASE(64) REC_CASE(65) REC_CASE(66) REC_CASE(67) REC_CASE(68) REC_CASE(69) REC_CASE(70) REC_CASE(71) REC_CASE(72) REC_CASE(73) REC_CASE(74) REC_CASE(75) REC_CASE(76) REC_CASE(77) REC_CASE(78) REC_CASE(79) REC_CASE(80) REC_CASE(81) REC_CASE(82) REC_CASE(83) REC_CASE(84) REC_CASE(85) REC_CASE(86) REC_CASE(87) REC_CASE(88) REC_CASE(89) REC_CASE(90) REC_CASE(91) REC_CASE(92) REC_CASE(93) REC_CASE(94) REC_CASE(95) REC_CASE(96) REC_CASE(97) REC_CASE(98) REC_CASE(99) REC_CASE(100) REC_CASE(101) REC_CASE(102) REC_CASE(103) REC_CASE(104) REC_CASE(105) REC_CASE(106) REC_CASE(107) REC_CASE(108) REC_CASE(109) REC_CASE(110) REC_CASE(111) REC_CASE(112) REC_CASE(113) REC_CASE(114) REC_CASE(115) REC_CASE(116) REC_CASE(117) REC_CASE(118) REC_CASE(119) REC_CASE(120) REC_CASE(121) REC_CASE(122) REC_CASE(123) REC_CASE(124) REC_CASE(125) REC_CASE(126) REC_CASE(127) REC_CASE(128) REC_CASE(129) REC_CASE(130) REC_CASE(131) REC_CASE(132) REC_CASE(133) REC_CASE(134) REC_CASE(135) REC_CASE(136) REC_CASE(137) REC_CASE(138) REC_CASE(139) REC_CASE(140) REC_CASE(141) REC_CASE(142) REC_CASE(143) REC_CASE(144) REC_CASE(145) REC_CASE(146) REC_CASE(147) REC_CASE(148) REC_CASE(149) REC_CASE(150) REC_CASE(151) REC_CASE(152) REC_CASE(153) REC_CASE(154) REC_CASE(155) REC_CASE(156) REC_CASE(157) REC_CASE(158) REC_CASE(159) REC_CASE(160) REC_CASE(161) REC_CASE(162) REC_CASE(163) REC_CASE(164) REC_CASE(165) REC_CASE(166) REC_CASE(167) REC_CASE(168) REC_CASE(169) REC_CASE(170) REC_CASE(171) REC_CASE(172) REC_CASE(173) REC_CASE(174) REC_CASE(175) REC_CASE(176) REC_CASE(177) REC_CASE(178) REC_CASE(179) REC_CASE(180) REC_CASE(181) REC_CASE(182) REC_CASE(183) REC_CASE(184) REC_CASE(185) REC_CASE(186) REC_CASE(187) REC_CASE(188) REC_CASE(189) REC_CASE(190) REC_CASE(191) REC_CASE(192) REC_CASE(193) REC_CASE(194) REC_CASE(195) REC_CASE(196) REC_CASE(197) REC_CASE(198) REC_CASE(199) REC_CASE(200) REC_CASE(201) REC_CASE(202) REC_CASE(203) REC_CASE(204) REC_CASE(205) REC_CASE(206) REC_CASE(207) REC_CASE(208) REC_CASE(209) REC_CASE(210) REC_CASE(211) REC_CASE(212) REC_CASE(213) REC_CASE(214) REC_CASE(215) REC_CASE(216) REC_CASE(217) REC_CASE(218) REC_CASE(219) REC_CASE(220) REC_CASE(221) REC_CASE(222) REC_CASE(223) REC_CASE(224) REC_CASE(225) REC_CASE(226) REC_CASE(227) REC_CASE(228) REC_CASE(229) REC_CASE(230) REC_CASE(231) REC_CASE(232) REC_CASE(233) REC_CASE(234) REC_CASE(235) REC_CASE(236) REC_CASE(237) REC_CASE(238) REC_CASE(239) REC_CASE(240) REC_CASE(241) REC_CASE(242) REC_CASE(243) REC_CASE(244) REC_CASE(245) REC_CASE(246) REC_CASE(247) REC_CASE(248) REC_CASE(249) REC_CASE(250) REC_CASE(251) REC_CASE(252) REC_CASE(253) REC_CASE(254) REC_CASE(255) REC_CASE(256) REC_CASE(257) REC_CASE(258) REC_CASE(259) REC_CASE(260) REC_CASE(261) REC_CASE(262) REC_CASE(263) REC_CASE(264) REC_CASE(265) REC_CASE(266) REC_CASE(267) REC_CASE(268) REC_CASE(269) REC_CASE(270) REC_CASE(271) REC_CASE(272) REC_CASE(273) REC_CASE(274) REC_CASE(275) REC_CASE(276) REC_CASE(277) REC_CASE(278) REC_CASE(279) REC_CASE(280) REC_CASE(281) REC_CASE(282) REC_CASE(283) REC_CASE(284) REC_CASE(285) REC_CASE(286) REC_CASE(287) REC_CASE(288) REC_CASE(289) REC_CASE(290) REC_CASE(291) REC_CASE(292) REC_CASE(293) REC_CASE(294) REC_CASE(295) REC_CASE(296) REC_CASE(297) REC_CASE(298) REC_CASE(299) REC_CASE(300) REC_CASE(301) REC_CASE(302) REC_CASE(303) REC_CASE(304) REC_CASE(305) REC_CASE(306) REC_CASE(307) REC_CASE(308) REC_CASE(309) REC_CASE(310) REC_CASE(311) REC_CASE(312) REC_CASE(313) REC_CASE(314) REC_CASE(315) REC_CASE(316) REC_CASE(317) REC_CASE(318) REC_CASE(319) REC_CASE(320) REC_CASE(321) REC_CASE(322) REC_CASE(323) REC_CASE(324) REC_CASE(325) REC_CASE(326) REC_CASE(327) REC_CASE(328) REC_CASE(329) REC_CASE(330) REC_CASE(331) REC_CASE(332) REC_CASE(333) REC_CASE(334) REC_CASE(335) REC_CASE(336) REC_CASE(337) REC_CASE(338) REC_CASE(339) REC_CASE(340) REC_CASE(341) REC_CASE(342) REC_CASE(343) REC_CASE(344) REC_CASE(345) REC_CASE(346) REC_CASE(347) REC_CASE(348) REC_CASE(349) REC_CASE(350) REC_CASE(351) REC_CASE(352) REC_CASE(353)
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
struct Rect4 { float left, top, right, bottom; };
Rect4 recVirtRect(uint64_t x0, uint64_t x1, uint64_t x2, uint64_t x3) {
    if (recActive()) {
        bool savedRec = g_inRecorder; g_inRecorder = true;
        out("Virt10[sink](x0=" + ptrTag(reinterpret_cast<const void*>(x0)) + ",x1=" + ptrTag(reinterpret_cast<const void*>(x1)) + ",x2=" + ptrTag(reinterpret_cast<const void*>(x2)) + ",x3=" + ptrTag(reinterpret_cast<const void*>(x3)) + ",ret=rect," + snap() + ")");
        g_inRecorder = savedRec;
    }
    return {-100.0f, 100.0f, 100.0f, -100.0f};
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
    g_vt[10] = reinterpret_cast<void*>(&recVirtRect);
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
    uintptr_t symtab = 0, strtab = 0, pltgot = 0;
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
        if (d->d_tag == DT_PLTGOT) pltgot = norm(d->d_un.d_ptr);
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
    if (slots.empty() && pltgot && sizes[0] &&
        name[0] != '_' && std::strncmp(name, "rev_", 4) != 0) {
        // batch45 fallback: scan nama dynsym gagal untuk
        // strncasecmp di perangkat (found=0,0 batch44)
        // padahal relokasi ada di ELF host dua sisi.
        // Cari slot GOT yang nilainya alamat libc hasil
        // dlsym; independen dari parsing dynsym.
        void* target = dlsym(RTLD_DEFAULT, name);
        if (target) {
            size_t n = sizes[0] / sizeof(Elf64_Rela);
            void** got = reinterpret_cast<void**>(pltgot);
            for (size_t i = 3; i < n + 3; ++i)
                if (got[i] == target) slots.push_back(&got[i]);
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
    // Nama global pertama yang gagal resolve/overlap/GOT, agar
    // firstFail tidak generik (cluster B fail-massal batch34).
    const char* badGlob = nullptr;
    for (int i = 0; i < nGlob; ++i) {
        g_glob[0][i] =
            reinterpret_cast<void*>(g_base[0] + gdesc[i].addr);
        if (gdesc[i].revName) {
            g_glob[1][i] = c.revNamedFn(gdesc[i].revName);
            if (!g_glob[1][i]) {
                ok = false;
                if (!badGlob) badGlob = gdesc[i].revName;
            }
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
                    b < a + gdesc[i].size) {
                    ok = false;
                    if (!badGlob) badGlob = gdesc[j].name;
                }
            }
    {
        std::string msg = what;
        if (!ok && badGlob) msg += std::string(" glob=") + badGlob;
        c.check(ok, msg.c_str());
    }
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
        if (!ok && !badGlob) badGlob = gdesc[i].name;
    }
    {
        std::string msg = what;
        if (!ok && badGlob) msg += std::string(" glob=") + badGlob;
        c.check(ok, msg.c_str());
    }
    if (!ok) return false;
    saved.save();
    // batch43: nama sink pertama yang gagal (gate IPL
    // checks=4 tak terbaca dari firstFail generik).
    const char* badSink = nullptr;
    // batch44: rincian gate sink pertama yang gagal
    // (IPL strncasecmp: audit GOT host bersih dua sisi,
    // jadi found/patch/null harus terbaca dari rerun).
    int badFound[2] = {-1, -1};
    int badPatch = 0, badNull = 0, badTarget = 0;
    for (int i = 0; i < nSink; ++i) {
        bool okBefore = ok;
        int patchFail = 0, nullOrig = 0, targetBad = 0;
        int idx = sinkIdx(sinkNames[i]);
        if (idx < 0) {
            ok = false;
            if (!badSink) badSink = sinkNames[i];
            continue;
        }
        const SinkDesc& sd = kSinks[idx];
        // batch45: paksa resolusi PLT strncasecmp (rev
        // RTLD_LAZY) agar fallback GOT-by-value di
        // findGotSlots bisa menemukan slotnya.
        if (std::strcmp(sd.name, "strncasecmp") == 0) {
            volatile int r = strncasecmp("a", "A", 1);
            (void)r;
        }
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
                                     g_base[0] + sd.origTarget)) {
                        ok = false;
                        ++targetBad;
                    }
                    if (side == 0 && !sd.origTarget && !*slot) {
                        ok = false;
                        ++nullOrig;
                    }
                    bool dup = false;
                    for (auto& p : s.patches)
                        if (p.slot == slot) dup = true;
                    if (dup) continue;
                    s.patches.emplace_back();
                    if (!s.patches.back().apply(
                            slot, recorderFor(idx))) {
                        ok = false;
                        ++patchFail;
                    }
                }
            }
        }
        if (found[0] < 1 || found[1] < 1) ok = false;
        if (okBefore && !ok && !badSink) {
            badSink = sinkNames[i];
            badFound[0] = found[0];
            badFound[1] = found[1];
            badPatch = patchFail;
            badNull = nullOrig;
            badTarget = targetBad;
        }
    }
    {
        std::string msg = what;
        if (!ok && badSink) {
            char buf[96];
            std::snprintf(buf, sizeof buf,
                          " sink=%s found=%d,%d patch=%d "
                          "null=%d target=%d",
                          badSink, badFound[0], badFound[1],
                          badPatch, badNull, badTarget);
            msg += buf;
        }
        c.check(ok, msg.c_str());
    }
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
        std::string msg =
            std::string(what) + " log beda @" +
            num((long long)i) + " orig=" +
            (i < logs[0].size() ? logs[0][i] : "<habis>") +
            " rev=" +
            (i < logs[1].size() ? logs[1][i] : "<habis>");
        c.check(false, msg.c_str());
        return;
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
            c.check(false, (std::string(what) +
                            " model absen dilanggar: " + w)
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


// Cluster B (fail-massal batch34): global plain Streaming.cpp
// ter-ekspor sebagai rev_<plain>, bukan rev__ZL...; size-nya
// ukuran tipe semantik (bool 1 / int32 4 / pointer 8, TERAMATI
// ukuran simbol rev), bukan slot orig ber-padding — slot orig
// akan overlap tetangga rev yang ter-packing rapat dan
// memset/snap-nya menimpa global rev sebelah. Prinsip sama
// diterapkan ke entri gd0-gd5 lain yang terbukti overlap di
// dynsym libdtrev existing (gDisableCopsOnBikes,
// ms_disableStreaming, ms_lastImageRead,
// ms_streamingBufferSize, timeBeforeNextVehicleLoad,
// ShadowsStoredToBeRendered, ms_directionArrows,
// m_bDarknessFilter): size = ukuran simbol rev.
static const GDesc gd0[] = {
    {"_ZN10CStreaming18ms_memoryAvailableE", 0x85ebd8, 0x4, "rev__ZN10CStreaming18ms_memoryAvailableE", false, 0x4},
    {"_ZN10CStreaming24desiredNumVehiclesLoadedE", 0x85ebdc, 0x4, "rev__ZN10CStreaming24desiredNumVehiclesLoadedE", false, 0x4},
    {"_ZL29bLoadVehiclesWhenLoadingScene", 0x85ebe0, 0x1, "rev__ZL29bLoadVehiclesWhenLoadingScene", true, 0x1},
    {"_ZZN10Interior_c17Shop_AddShelfInfoEiiiE13lastPlacement", 0x889cd4, 0x4, "rev__ZZN10Interior_c17Shop_AddShelfInfoEiiiE13lastPlacement", true, 0x4},
    {"_ZN14MobileSettings8settingsE", 0x8beb38, 0x5c8, "rev__ZN14MobileSettings8settingsE", false, 0x100},
    {"_ZN14CStreamingInfo13ms_pArrayBaseE", 0x8f2178, 0x8, "rev__ZN14CStreamingInfo13ms_pArrayBaseE", false, 0x8},
    {"_ZN10CStreaming19ms_disableStreamingE", 0x8f2180, 0x1, "rev__ZN10CStreaming19ms_disableStreamingE", false, 0x1},
    {"_ZN10CStreaming16ms_aInfoForModelE", 0x8f2184, 0x807f0, "rev__ZN10CStreaming16ms_aInfoForModelE", false, 0x2000},
    {"_ZN10CStreaming15ms_imageOffsetsE", 0x972974, 0x18, "rev__ZN10CStreaming15ms_imageOffsetsE", false, 0x18},
    {"_ZN10CStreaming13ms_imageSizesE", 0x97298c, 0x18, "rev__ZN10CStreaming13ms_imageSizesE", true, 0x18},
    {"_ZN10CStreaming23ms_interiorImageOffsetsE", 0x9729a4, 0x8, "rev__ZN10CStreaming23ms_interiorImageOffsetsE", true, 0x8},
    {"_ZN10CStreaming12ms_imageSizeE", 0x9729ac, 0x4, "rev__ZN10CStreaming12ms_imageSizeE", false, 0x4},
    {"_ZN10CStreaming16ms_lastImageReadE", 0x9729b0, 0x4, "rev__ZN10CStreaming16ms_lastImageReadE", false, 0x4},
    {"_ZN10CStreaming19ms_pStartLoadedListE", 0x9729b8, 0x8, "rev__ZN10CStreaming19ms_pStartLoadedListE", false, 0x8},
    {"_ZN10CStreaming17ms_pEndLoadedListE", 0x9729c0, 0x8, "rev__ZN10CStreaming17ms_pEndLoadedListE", false, 0x8},
    {"_ZN10CStreaming22ms_pStartRequestedListE", 0x9729c8, 0x8, "rev__ZN10CStreaming22ms_pStartRequestedListE", false, 0x8},
    {"_ZN10CStreaming20ms_pEndRequestedListE", 0x9729d0, 0x8, "rev__ZN10CStreaming20ms_pEndRequestedListE", false, 0x8},
    {"_ZN10CStreaming21ms_numModelsRequestedE", 0x9729d8, 0x4, "rev__ZN10CStreaming21ms_numModelsRequestedE", false, 0x4},
    {"_ZN10CStreaming13ms_memoryUsedE", 0x9729dc, 0x4, "rev__ZN10CStreaming13ms_memoryUsedE", false, 0x4},
    {"_ZN10CStreaming26ms_bEnableRequestListPurgeE", 0x9729e0, 0x1, "rev__ZN10CStreaming26ms_bEnableRequestListPurgeE", false, 0x1},
    {"_ZN10CStreaming17ms_vehiclesLoadedE", 0x9729e2, 0x2e, "rev__ZN10CStreaming17ms_vehiclesLoadedE", false, 0x2e},
    {"_ZN10CStreaming18ms_currentZoneTypeE", 0x972a10, 0x4, "rev__ZN10CStreaming18ms_currentZoneTypeE", false, 0x4},
    {"_ZN10CStreaming13ms_pedsLoadedE", 0x972a14, 0x20, "rev__ZN10CStreaming13ms_pedsLoadedE", false, 0x20},
    {"_ZN10CStreaming25ms_NextPedToLoadFromGroupE", 0x972a34, 0x48, "rev__ZN10CStreaming25ms_NextPedToLoadFromGroupE", false, 0x48},
    {"_ZN10CStreaming16ms_numPedsLoadedE", 0x972a7c, 0x4, "rev__ZN10CStreaming16ms_numPedsLoadedE", false, 0x4},
    {"_ZN10CStreaming14ms_loadedGangsE", 0x972a80, 0x2, "rev__ZN10CStreaming14ms_loadedGangsE", false, 0x2},
    {"_ZN10CStreaming17ms_loadedGangCarsE", 0x972a82, 0x2, "rev__ZN10CStreaming17ms_loadedGangCarsE", false, 0x2},
    {"_ZN10CStreaming15ms_lastCullZoneE", 0x972a84, 0x4, "rev__ZN10CStreaming15ms_lastCullZoneE", false, 0x4},
    {"_ZN10CStreaming22ms_numPriorityRequestsE", 0x972a88, 0x4, "rev__ZN10CStreaming22ms_numPriorityRequestsE", false, 0x4},
    {"_ZN10CStreaming33m_bStreamHarvesterModelsThisFrameE", 0x972a8c, 0x1, "rev__ZN10CStreaming33m_bStreamHarvesterModelsThisFrameE", false, 0x1},
    {"_ZN10CStreaming27m_bHarvesterModelsRequestedE", 0x972a8d, 0x1, "rev__ZN10CStreaming27m_bHarvesterModelsRequestedE", false, 0x1},
    {"_ZN10CStreaming13ms_oldSectorXE", 0x972a90, 0x4, "rev__ZN10CStreaming13ms_oldSectorXE", false, 0x4},
    {"_ZN10CStreaming13ms_oldSectorYE", 0x972a94, 0x4, "rev__ZN10CStreaming13ms_oldSectorYE", false, 0x4},
    {"_ZN10CStreaming15ms_channelErrorE", 0x972a98, 0x4, "rev__ZN10CStreaming15ms_channelErrorE", false, 0x4},
    {"_ZN10CStreaming17ms_bIsInitialisedE", 0x972a9c, 0x4, "rev__ZN10CStreaming17ms_bIsInitialisedE", false, 0x4},
    {"_ZN10CStreaming10ms_channelE", 0x972aa0, 0x130, "rev__ZN10CStreaming10ms_channelE", false, 0x130},
    {"_ZN10CStreaming22ms_streamingBufferSizeE", 0x972bd0, 0x4, "rev__ZN10CStreaming22ms_streamingBufferSizeE", false, 0x4},
    {"_ZN10CStreaming19ms_pStreamingBufferE", 0x972bd8, 0x10, "rev__ZN10CStreaming19ms_pStreamingBufferE", false, 0x10},
    {"_ZN10CStreaming19ms_bLoadingBigModelE", 0x972be8, 0x1, "rev__ZN10CStreaming19ms_bLoadingBigModelE", false, 0x1},
    {"_ZN10CStreaming8ms_filesE", 0x972bec, 0x180, "rev__ZN10CStreaming8ms_filesE", false, 0x180},
    {"_ZN10CStreaming14m_bBoatsNeededE", 0x972d6c, 0x1, "rev__ZN10CStreaming14m_bBoatsNeededE", false, 0x1},
    {"_ZN10CStreaming19ms_pExtraObjectsDirE", 0x972d70, 0x8, "rev__ZN10CStreaming19ms_pExtraObjectsDirE", false, 0x8},
    {"_ZN10CStreaming20ms_rwObjectInstancesE", 0x972d78, 0x68, "rev__ZN10CStreaming20ms_rwObjectInstancesE", false, 0x68},
    {"_ZL15gGta3ImageIndex", 0x972e24, 0x4, "rev__ZL15gGta3ImageIndex", true, 0x4},
    {"_ZL20gGenerateCopsOnBikes", 0x972e28, 0x1, "rev_gGenerateCopsOnBikes", true, 0x1},
    {"_ZL19gDisableCopsOnBikes", 0x972e2c, 0x1, "rev__ZL19gDisableCopsOnBikes", true, 0x1},
    {"_ZL25gTimeBeforeChangeVehicles", 0x972e30, 0x4, "rev_gTimeBeforeChangeVehicles", true, 0x4},
    {"ThePaths", 0x9869c0, 0x4ca8, "rev_ThePaths", false, 0x100},
    {"_ZN11CTheScripts16ScriptsForBrainsE", 0x9f613c, 0x578, "rev__ZN11CTheScripts16ScriptsForBrainsE", false, 0x40},
    {"_ZN10CModelInfo16ms_modelInfoPtrsE", 0xb666e0, 0x27100, "rev__ZN10CModelInfo16ms_modelInfoPtrsE", false, 0x100},
    {"_ZN12CAnimManager14ms_aAnimBlocksE", 0xba7220, 0x1680, "rev__ZN12CAnimManager14ms_aAnimBlocksE", false, 0x400},
    {"TheCamera", 0xbba8d0, 0xdb0, "rev_TheCamera", false, 0x400},
    {"_ZN5CGame8currAreaE", 0xbc2418, 0x4, "rev__ZN5CGame8currAreaE", false, 0x4},
    {"_ZN10CTimeCycle16m_CurrentColoursE", 0xbd75c8, 0xdc, "rev__ZN10CTimeCycle16m_CurrentColoursE", false, 0x100},
    {"_ZN6CTimer22m_snTimeInMillisecondsE", 0xbdc558, 0x4, "rev__ZN6CTimer22m_snTimeInMillisecondsE", false, 0x4},
    {"_ZN6CTimer12ms_fTimeStepE", 0xbdc580, 0x4, "rev__ZN6CTimer12ms_fTimeStepE", false, 0x4},
    {"_ZN6CTimer14m_FrameCounterE", 0xbdc590, 0x4, "rev__ZN6CTimer14m_FrameCounterE", false, 0x4},
    {"_ZN6CWorld11ms_aSectorsE", 0xbdcb20, 0x38400, "rev__ZN6CWorld11ms_aSectorsE", false, 0x400},
    {"_ZN6CWorld19ms_nCurrentScanCodeE", 0xc18350, 0x2, "rev__ZN6CWorld19ms_nCurrentScanCodeE", false, 0x2},
    {"g_furnitureMan", 0xc24888, 0x40f0, "rev_g_furnitureMan", false, 0x100},
    {"g_interiorMan", 0xc2c588, 0x5340, "rev_g_interiorMan", false, 0x400},
    {"_ZZN10Interior_c23Office_PlaceEdgeFillersEiiiiiE11placedWater", 0xc318c8, 0x1, "rev__ZZN10Interior_c23Office_PlaceEdgeFillersEiiiiiE11placedWater", true, 0x1},
    {"_ZN9CPopCycle15m_pCurrZoneInfoE", 0xc90a08, 0x8, "rev__ZN9CPopCycle15m_pCurrZoneInfoE", false, 0x8},
};
static const CalleeDesc cal0[] = {
    {"_ZN15InteriorGroup_c10SetupPathsEv", 0x52fc60},
    {"_ZN15InteriorGroup_c17GetRandomInteriorEv", 0x530bc0},
    {"_ZN15InteriorGroup_c14ArePathsLoadedEv", 0x5313dc},
    {"_ZN15InteriorGroup_c14SetupHousePedsEv", 0x531510},
    {"_ZN15InteriorGroup_c13SetupShopPedsEv", 0x531764},
    {"_ZN15InteriorGroup_c9RemovePedEP4CPed", 0x531968},
    {"_ZN15InteriorGroup_c16UpdateOfficePedsEv", 0x531ae0},
    {"_ZN10Interior_c20Shop_PlaceFixedUnitsEv", 0x535d40},
    {"_ZN10Interior_c17Shop_FurnishEdgesEv", 0x535e2c},
    {"_ZN10Interior_c18Shop_FurnishAislesEv", 0x536314},
    {"_ZN10Interior_c20Shop_Place3PieceUnitEiiiii", 0x536668},
    {"_ZN10Interior_c19Shop_PlaceEdgeUnitsEiiii", 0x53688c},
    {"_ZN10Interior_c17Shop_PlaceCounterEh", 0x53698c},
};
// batch43: Interior tile sinks (GetNumEmptyTiles/
// GetRandomTile/GetTileCentre/GetTileStatus/
// SetTilesStatus) keluar recorder: rev direct-bl satu
// TU Interior.cpp, tak ada slot GOT rev (TERAMATI
// dynsym libdtrev) -> setup gate checks=4 untuk 4 case
// grup0. Callee jalan asli dua sisi, oracle state.
// FurnishShop want/mut pindah ke GetFurniture
// (FurnitureManager TU lain, GOT dua sisi).
static const char* const sinks0[] = {
    "AddAnimBlockRef",
    "AddGotoPt",
    "AddInteriorInfo",
    "AddInteriorLink",
    "AddLinkToExternalNode",
    "AddNodeToNewInterior",
    "AddPed",
    "AllocateMatrix",
    "AreNodesLoaded",
    "CTaskInteriorBeInOfficeCtor",
    "CTaskOpNew",
    "ChooseGangOccupation",
    "CompleteNewInterior",
    "FindMIPedSlotForInterior",
    "FindNearestExteriorNode",
    "GetAnimationBlockIndex",
    "GetFurniture",
    "GetIsTimeInRange",
    "IsPointerValid",
    "MatrixMulVector",
    "PickGang",
    "PlaceFurnitureSink",
    "PopulationRemovePed",
    "RemoveInteriorLinks",
    "RequestModel",
    "SetCharCreatedBy",
    "SetPedDecisionMakerType",
    "SetTask",
    "StackChkFail",
    "StartNewInterior",
    "StartScriptBrain",
    "StreamPedsForInterior",
    "TaskBeInHouseCtor",
    "TaskBeInShopCtor",
    "TaskShopKeeperCtor",
    "UpdateMatrix",
    "rand",
};
static const GDesc gd1[] = {
    {"_rpUVAnimDictSchema", 0x8521f0, 0x60, "rev__rpUVAnimDictSchema", false, 0x60},
    {"_ZN10CStreaming18ms_memoryAvailableE", 0x85ebd8, 0x4, "rev__ZN10CStreaming18ms_memoryAvailableE", false, 0x4},
    {"_ZN10CStreaming24desiredNumVehiclesLoadedE", 0x85ebdc, 0x4, "rev__ZN10CStreaming24desiredNumVehiclesLoadedE", false, 0x4},
    {"_ZL29bLoadVehiclesWhenLoadingScene", 0x85ebe0, 0x1, "rev__ZL29bLoadVehiclesWhenLoadingScene", true, 0x1},
    {"MI_HARVESTERBODYPART1", 0x8862c8, 0x2, "rev_MI_HARVESTERBODYPART1", false, 0x2},
    {"MI_HARVESTERBODYPART2", 0x8862ca, 0x2, "rev_MI_HARVESTERBODYPART2", false, 0x2},
    {"MI_HARVESTERBODYPART3", 0x8862cc, 0x2, "rev_MI_HARVESTERBODYPART3", false, 0x2},
    {"MI_HARVESTERBODYPART4", 0x8862ce, 0x2, "rev_MI_HARVESTERBODYPART4", false, 0x2},
    {"_ZN9CRenderer18ms_lowLodDistScaleE", 0x886368, 0x4, "rev__ZN9CRenderer18ms_lowLodDistScaleE", false, 0x4},
    {"FadeDistMult", 0x88636c, 0x4, "rev_FadeDistMult", false, 0x4},
    {"_ZN11CPopulation18m_TranslationArrayE", 0x88c46c, 0x18c, "rev__ZN11CPopulation18m_TranslationArrayE", false, 0x400},
    {"renderQueue", 0x89a238, 0x8, "rev_renderQueue", false, 0x8},
    {"RwEngineInstance", 0x89a358, 0x8, "rev_RwEngineInstance", false, 0x8},
    {"modelNightBoost", 0x89b298, 0x1, "rev_modelNightBoost", false, 0x1},
    {"modelForceColorAlpha", 0x89b299, 0x1, "rev_modelForceColorAlpha", false, 0x1},
    {"gMobileMenu", 0x8be780, 0xd0, "rev_gMobileMenu", false, 0x100},
    {"_ZN14MobileSettings8settingsE", 0x8beb38, 0x5c8, "rev__ZN14MobileSettings8settingsE", false, 0x100},
    {"gCdImageNames", 0x8ea208, 0x800, "rev_gCdImageNames", false, 0x100},
    {"_ZN14CStreamingInfo13ms_pArrayBaseE", 0x8f2178, 0x8, "rev__ZN14CStreamingInfo13ms_pArrayBaseE", false, 0x8},
    {"_ZN10CStreaming19ms_disableStreamingE", 0x8f2180, 0x1, "rev__ZN10CStreaming19ms_disableStreamingE", false, 0x1},
    {"_ZN10CStreaming16ms_aInfoForModelE", 0x8f2184, 0x807f0, "rev__ZN10CStreaming16ms_aInfoForModelE", false, 0x2000},
    {"_ZN10CStreaming15ms_imageOffsetsE", 0x972974, 0x18, "rev__ZN10CStreaming15ms_imageOffsetsE", false, 0x18},
    {"_ZN10CStreaming13ms_imageSizesE", 0x97298c, 0x18, "rev__ZN10CStreaming13ms_imageSizesE", true, 0x18},
    {"_ZN10CStreaming23ms_interiorImageOffsetsE", 0x9729a4, 0x8, "rev__ZN10CStreaming23ms_interiorImageOffsetsE", true, 0x8},
    {"_ZN10CStreaming12ms_imageSizeE", 0x9729ac, 0x4, "rev__ZN10CStreaming12ms_imageSizeE", false, 0x4},
    {"_ZN10CStreaming16ms_lastImageReadE", 0x9729b0, 0x4, "rev__ZN10CStreaming16ms_lastImageReadE", false, 0x4},
    {"_ZN10CStreaming19ms_pStartLoadedListE", 0x9729b8, 0x8, "rev__ZN10CStreaming19ms_pStartLoadedListE", false, 0x8},
    {"_ZN10CStreaming17ms_pEndLoadedListE", 0x9729c0, 0x8, "rev__ZN10CStreaming17ms_pEndLoadedListE", false, 0x8},
    {"_ZN10CStreaming22ms_pStartRequestedListE", 0x9729c8, 0x8, "rev__ZN10CStreaming22ms_pStartRequestedListE", false, 0x8},
    {"_ZN10CStreaming20ms_pEndRequestedListE", 0x9729d0, 0x8, "rev__ZN10CStreaming20ms_pEndRequestedListE", false, 0x8},
    {"_ZN10CStreaming21ms_numModelsRequestedE", 0x9729d8, 0x4, "rev__ZN10CStreaming21ms_numModelsRequestedE", false, 0x4},
    {"_ZN10CStreaming13ms_memoryUsedE", 0x9729dc, 0x4, "rev__ZN10CStreaming13ms_memoryUsedE", false, 0x4},
    {"_ZN10CStreaming26ms_bEnableRequestListPurgeE", 0x9729e0, 0x1, "rev__ZN10CStreaming26ms_bEnableRequestListPurgeE", false, 0x1},
    {"_ZN10CStreaming17ms_vehiclesLoadedE", 0x9729e2, 0x2e, "rev__ZN10CStreaming17ms_vehiclesLoadedE", false, 0x2e},
    {"_ZN10CStreaming18ms_currentZoneTypeE", 0x972a10, 0x4, "rev__ZN10CStreaming18ms_currentZoneTypeE", false, 0x4},
    {"_ZN10CStreaming13ms_pedsLoadedE", 0x972a14, 0x20, "rev__ZN10CStreaming13ms_pedsLoadedE", false, 0x20},
    {"_ZN10CStreaming25ms_NextPedToLoadFromGroupE", 0x972a34, 0x48, "rev__ZN10CStreaming25ms_NextPedToLoadFromGroupE", false, 0x48},
    {"_ZN10CStreaming16ms_numPedsLoadedE", 0x972a7c, 0x4, "rev__ZN10CStreaming16ms_numPedsLoadedE", false, 0x4},
    {"_ZN10CStreaming14ms_loadedGangsE", 0x972a80, 0x2, "rev__ZN10CStreaming14ms_loadedGangsE", false, 0x2},
    {"_ZN10CStreaming17ms_loadedGangCarsE", 0x972a82, 0x2, "rev__ZN10CStreaming17ms_loadedGangCarsE", false, 0x2},
    {"_ZN10CStreaming15ms_lastCullZoneE", 0x972a84, 0x4, "rev__ZN10CStreaming15ms_lastCullZoneE", false, 0x4},
    {"_ZN10CStreaming22ms_numPriorityRequestsE", 0x972a88, 0x4, "rev__ZN10CStreaming22ms_numPriorityRequestsE", false, 0x4},
    {"_ZN10CStreaming33m_bStreamHarvesterModelsThisFrameE", 0x972a8c, 0x1, "rev__ZN10CStreaming33m_bStreamHarvesterModelsThisFrameE", false, 0x1},
    {"_ZN10CStreaming27m_bHarvesterModelsRequestedE", 0x972a8d, 0x1, "rev__ZN10CStreaming27m_bHarvesterModelsRequestedE", false, 0x1},
    {"_ZN10CStreaming13ms_oldSectorXE", 0x972a90, 0x4, "rev__ZN10CStreaming13ms_oldSectorXE", false, 0x4},
    {"_ZN10CStreaming13ms_oldSectorYE", 0x972a94, 0x4, "rev__ZN10CStreaming13ms_oldSectorYE", false, 0x4},
    {"_ZN10CStreaming15ms_channelErrorE", 0x972a98, 0x4, "rev__ZN10CStreaming15ms_channelErrorE", false, 0x4},
    {"_ZN10CStreaming17ms_bIsInitialisedE", 0x972a9c, 0x4, "rev__ZN10CStreaming17ms_bIsInitialisedE", false, 0x4},
    {"_ZN10CStreaming10ms_channelE", 0x972aa0, 0x130, "rev__ZN10CStreaming10ms_channelE", false, 0x130},
    {"_ZN10CStreaming22ms_streamingBufferSizeE", 0x972bd0, 0x4, "rev__ZN10CStreaming22ms_streamingBufferSizeE", false, 0x4},
    {"_ZN10CStreaming19ms_pStreamingBufferE", 0x972bd8, 0x10, "rev__ZN10CStreaming19ms_pStreamingBufferE", false, 0x10},
    {"_ZN10CStreaming19ms_bLoadingBigModelE", 0x972be8, 0x1, "rev__ZN10CStreaming19ms_bLoadingBigModelE", false, 0x1},
    {"_ZN10CStreaming8ms_filesE", 0x972bec, 0x180, "rev__ZN10CStreaming8ms_filesE", false, 0x180},
    {"_ZN10CStreaming14m_bBoatsNeededE", 0x972d6c, 0x1, "rev__ZN10CStreaming14m_bBoatsNeededE", false, 0x1},
    {"_ZN10CStreaming19ms_pExtraObjectsDirE", 0x972d70, 0x8, "rev__ZN10CStreaming19ms_pExtraObjectsDirE", false, 0x8},
    {"_ZN10CStreaming20ms_rwObjectInstancesE", 0x972d78, 0x68, "rev__ZN10CStreaming20ms_rwObjectInstancesE", false, 0x68},
    {"bLoadingScene", 0x972de0, 0x1, "rev_bLoadingScene", false, 0x1},
    {"_ZL15gGta3ImageIndex", 0x972e24, 0x4, "rev__ZL15gGta3ImageIndex", true, 0x4},
    {"_ZL20gGenerateCopsOnBikes", 0x972e28, 0x1, "rev_gGenerateCopsOnBikes", true, 0x1},
    {"_ZL19gDisableCopsOnBikes", 0x972e2c, 0x1, "rev__ZL19gDisableCopsOnBikes", true, 0x1},
    {"_ZL25gTimeBeforeChangeVehicles", 0x972e30, 0x4, "rev_gTimeBeforeChangeVehicles", true, 0x4},
    {"_ZZN10CStreaming6UpdateEvE8lastTime", 0x972e38, 0x8, "rev__ZZN10CStreaming6UpdateEvE8lastTime", true, 0x8},
    {"_ZL16gStreamingStream", 0x972e40, 0x8, "rev_gStreamingStream", true, 0x8},
    {"_ZL16gbForceLayerRead", 0x972e80, 0x1, "rev__ZL16gbForceLayerRead", true, 0x1},
    {"_ZZN10CStreaming19LoadRequestedModelsEvE14currentChannel", 0x972e84, 0x4, "rev__ZZN10CStreaming19LoadRequestedModelsEvE14currentChannel", true, 0x4},
    {"sorted", 0x972e88, 0x8, "rev_sorted", false, 0x8},
    {"numberOfEntries", 0x972e90, 0x4, "rev_numberOfEntries", false, 0x4},
    {"hasSortError", 0x972e94, 0x1, "rev_hasSortError", false, 0x1},
    {"_ZZN10CStreaming22LoadAllRequestedModelsEbE14bInsideLoadAll", 0x972e96, 0x1, "rev__ZZN10CStreaming22LoadAllRequestedModelsEbE9inLoadAll", true, 0x1},
    {"_ZL18pCurrentRenderLink", 0x972e98, 0x8, "rev_pCurrentRenderLink", true, 0x8},
    {"_ZZN10CStreaming24GetDefaultCabDriverModelEvE10lastCabbie", 0x972ea0, 0x4, "rev__ZZN10CStreaming24GetDefaultCabDriverModelEvE10lastCabbie", true, 0x4},
    {"timeBeforeNextLoad", 0x972ea4, 0x4, "rev_timeBeforeNextLoad", false, 0x4},
    {"timeBeforeNextGangLoad", 0x972ea8, 0x4, "rev_timeBeforeNextGangLoad", false, 0x4},
    {"CurrentGangMemberToLoad", 0x972eac, 0x4, "rev_CurrentGangMemberToLoad", false, 0x4},
    {"_ZZN10CStreaming15StreamOneNewCarEvE14LastLoadedTaxi", 0x972eb0, 0x4, "rev__ZZN10CStreaming15StreamOneNewCarEvE13lastHarvester", true, 0x4},
    {"_ZZN10CStreaming28StreamVehiclesAndPeds_AlwaysERK7CVectorE14LoadCarPopType", 0x972eb4, 0x4, "rev__ZZN10CStreaming28StreamVehiclesAndPeds_AlwaysERK7CVectorE12lastZoneType", true, 0x4},
    {"_ZZN10CStreaming21StreamVehiclesAndPedsEvE18timeBeforeNextLoad", 0x972eb8, 0x4, "rev__ZZN10CStreaming21StreamVehiclesAndPedsEvE25timeBeforeNextVehicleLoad", true, 0x4},
    {"_ZN6CCheat15m_aCheatsActiveE", 0x9768e0, 0x6f, "rev__ZN6CCheat15m_aCheatsActiveE", false, 0x100},
    {"ThePaths", 0x9869c0, 0x4ca8, "rev_ThePaths", false, 0x100},
    {"bDontBuildPaths", 0x98b668, 0x1, "rev_bDontBuildPaths", false, 0x1},
    {"_ZN11CTheScripts15StreamedScriptsE", 0x9f6dc0, 0xcd8, "rev__ZN11CTheScripts15StreamedScriptsE", false, 0x100},
    {"_ZN10CModelInfo16ms_modelInfoPtrsE", 0xb666e0, 0x27100, "rev__ZN10CModelInfo16ms_modelInfoPtrsE", false, 0x100},
    {"gModelInfoAccelerator", 0xb8d7e8, 0x20, "rev_gModelInfoAccelerator", false, 0x100},
    {"_ZN17CVehicleModelInfo17ms_linkedUpgradesE", 0xb8dab8, 0x7c, "rev__ZN17CVehicleModelInfo17ms_linkedUpgradesE", false, 0x7c},
    {"_ZN12CAnimManager14ms_aAnimBlocksE", 0xba7220, 0x1680, "rev__ZN12CAnimManager14ms_aAnimBlocksE", false, 0x400},
    {"_ZN12CCutsceneMgr21ms_cutsceneProcessingE", 0xba8926, 0x1, "rev__ZN12CCutsceneMgr21ms_cutsceneProcessingE", false, 0x1},
    {"TheCamera", 0xbba8d0, 0xdb0, "rev_TheCamera", false, 0x400},
    {"gString", 0xbc0ce8, 0x160, "rev_gString", false, 0x100},
    {"_ZN8CFileMgr12ms_dualLayerE", 0xbc12cc, 0x4, "rev__ZN8CFileMgr12ms_dualLayerE", false, 0x4},
    {"_ZN8CFileMgr13ms_layerStartE", 0xbc12d0, 0x4, "rev__ZN8CFileMgr13ms_layerStartE", false, 0x4},
    {"_ZN5CGame8currAreaE", 0xbc2418, 0x4, "rev__ZN5CGame8currAreaE", false, 0x4},
    {"g_LoadMonitor", 0xbc24b0, 0x2b0, "rev_g_LoadMonitor", false, 0x100},
    {"_ZN6CPools11ms_pPedPoolE", 0xbc3bb8, 0x8, "rev__ZN6CPools11ms_pPedPoolE", false, 0x8},
    {"_ZN6CPools15ms_pVehiclePoolE", 0xbc3bc0, 0x8, "rev__ZN6CPools15ms_pVehiclePoolE", false, 0x8},
    {"_ZN6CPools16ms_pBuildingPoolE", 0xbc3bc8, 0x8, "rev__ZN6CPools16ms_pBuildingPoolE", false, 0x8},
    {"_ZN6CPools14ms_pObjectPoolE", 0xbc3bd0, 0x8, "rev__ZN6CPools14ms_pObjectPoolE", false, 0x8},
    {"_ZN6CPools13ms_pDummyPoolE", 0xbc3bd8, 0x8, "rev__ZN6CPools13ms_pDummyPoolE", false, 0x8},
    {"_ZN9CRenderer16ms_fFarClipPlaneE", 0xbcf8e0, 0x4, "rev__ZN9CRenderer16ms_fFarClipPlaneE", false, 0x4},
    {"_ZN9CRenderer17m_loadingPriorityE", 0xbd3df0, 0x1, "rev__ZN9CRenderer17m_loadingPriorityE", false, 0x1},
    {"_ZN9CRenderer24ms_bRenderOutsideTunnelsE", 0xbd3e10, 0x1, "rev__ZN9CRenderer24ms_bRenderOutsideTunnelsE", false, 0x1},
    {"_ZN10CTimeCycle16m_CurrentColoursE", 0xbd75c8, 0xdc, "rev__ZN10CTimeCycle16m_CurrentColoursE", false, 0x100},
    {"_ZN6CTimer22m_snTimeInMillisecondsE", 0xbdc558, 0x4, "rev__ZN6CTimer22m_snTimeInMillisecondsE", false, 0x4},
    {"_ZN6CTimer12ms_fTimeStepE", 0xbdc580, 0x4, "rev__ZN6CTimer12ms_fTimeStepE", false, 0x4},
    {"_ZN6CTimer14m_FrameCounterE", 0xbdc590, 0x4, "rev__ZN6CTimer14m_FrameCounterE", false, 0x4},
    {"_ZN6CTimer11m_UserPauseE", 0xbdc594, 0x1, "rev__ZN6CTimer11m_UserPauseE", false, 0x1},
    {"_ZN6CTimer11m_CodePauseE", 0xbdc595, 0x1, "rev__ZN6CTimer11m_CodePauseE", false, 0x1},
    {"_ZN7CWanted30bUseNewsHeliInAdditionToPoliceE", 0xbdc730, 0x1, "rev__ZN7CWanted30bUseNewsHeliInAdditionToPoliceE", false, 0x1},
    {"_ZN6CWorld7PlayersE", 0xbdc738, 0x3b0, "rev__ZN6CWorld7PlayersE", false, 0x400},
    {"_ZN6CWorld11ms_aSectorsE", 0xbdcb20, 0x38400, "rev__ZN6CWorld11ms_aSectorsE", false, 0x400},
    {"_ZN6CWorld17ms_aRepeatSectorsE", 0xc14f20, 0x1800, "rev__ZN6CWorld17ms_aRepeatSectorsE", false, 0x400},
    {"_ZN6CWorld15ms_aLodPtrListsE", 0xc16720, 0x1c20, "rev__ZN6CWorld15ms_aLodPtrListsE", false, 0x400},
    {"_ZN6CWorld19ms_nCurrentScanCodeE", 0xc18350, 0x2, "rev__ZN6CWorld19ms_nCurrentScanCodeE", false, 0x2},
    {"_ZN9CTheZones11m_CurrLevelE", 0xc1de24, 0x4, "rev__ZN9CTheZones11m_CurrLevelE", false, 0x4},
    {"_ZN14CLoadingScreen9m_bActiveE", 0xc20ed8, 0x1, "rev__ZN14CLoadingScreen9m_bActiveE", false, 0x1},
    {"_ZN9CPopCycle11m_nPercGangE", 0xc8e298, 0x1e0, "rev__ZN9CPopCycle11m_nPercGangE", false, 0x1e0},
    {"_ZN9CPopCycle16m_nPercTypeGroupE", 0xc8e838, 0x21c0, "rev__ZN9CPopCycle16m_nPercTypeGroupE", false, 0x400},
    {"_ZN9CPopCycle19m_nCurrentTimeIndexE", 0xc909f8, 0x4, "rev__ZN9CPopCycle19m_nCurrentTimeIndexE", false, 0x4},
    {"_ZN9CPopCycle20m_nCurrentTimeOfWeekE", 0xc909fc, 0x4, "rev__ZN9CPopCycle20m_nCurrentTimeOfWeekE", false, 0x4},
    {"_ZN9CPopCycle15m_pCurrZoneInfoE", 0xc90a08, 0x8, "rev__ZN9CPopCycle15m_pCurrZoneInfoE", false, 0x8},
    {"_ZN9CPopCycle17m_NumDealers_PedsE", 0xc90a30, 0x4, "rev__ZN9CPopCycle17m_NumDealers_PedsE", false, 0x4},
    {"_ZN11CPopulation16CurrentWorldZoneE", 0xc90ae4, 0x4, "rev__ZN11CPopulation16CurrentWorldZoneE", false, 0x4},
    {"_ZN11CPopulation11m_PedGroupsE", 0xc90ae8, 0x95a, "rev__ZN11CPopulation11m_PedGroupsE", false, 0x400},
    {"_ZN11CPopulation11m_CarGroupsE", 0xc91442, 0x61c, "rev__ZN11CPopulation11m_CarGroupsE", false, 0x400},
    {"_ZN11CPopulation17m_nNumPedsInGroupE", 0xc91a5e, 0x72, "rev__ZN11CPopulation17m_nNumPedsInGroupE", false, 0x72},
    {"_ZN11CPopulation17m_nNumCarsInGroupE", 0xc91ad0, 0x44, "rev__ZN11CPopulation17m_nNumCarsInGroupE", false, 0x44},
    {"_ZN11CPopulation16m_LoadedGangCarsE", 0xc91b14, 0x1fa, "rev__ZN11CPopulation16m_LoadedGangCarsE", false, 0x1fa},
    {"_ZN11CPopulation23m_AppropriateLoadedCarsE", 0xc91d0e, 0x2e, "rev__ZN11CPopulation23m_AppropriateLoadedCarsE", false, 0x2e},
    {"_ZN11CPopulation25m_InAppropriateLoadedCarsE", 0xc91d3c, 0x2e, "rev__ZN11CPopulation25m_InAppropriateLoadedCarsE", false, 0x2e},
    {"_ZN11CPopulation13m_LoadedBoatsE", 0xc91d6a, 0x2e, "rev__ZN11CPopulation13m_LoadedBoatsE", false, 0x2e},
    {"_ZN12CPostEffects12m_bRadiosityE", 0xcea6ec, 0x1, "rev__ZN12CPostEffects12m_bRadiosityE", false, 0x1},
    {"_ZN8CWeather13WeatherRegionE", 0xd216f6, 0x2, "rev__ZN8CWeather13WeatherRegionE", false, 0x2},
    {"_ZN8CWeather9FoggynessE", 0xd21708, 0x4, "rev__ZN8CWeather9FoggynessE", false, 0x4},
    {"_ZN9CTxdStore11ms_pTxdPoolE", 0xd28568, 0x8, "rev__ZN9CTxdStore11ms_pTxdPoolE", false, 0x8},
};
static const CalleeDesc cal1[] = {
    {"_ZN10CStreaming18DeleteAllRwObjectsEv", 0x391c70},
    {"_ZN10CStreaming21RemoveAllUnusedModelsEv", 0x391d90},
    {"_ZN10CStreaming11RemoveModelEi", 0x391ff0},
    {"_ZN10CStreaming22AddModelsToRequestListERK7CVectorj", 0x392874},
    {"_ZN10CStreaming20AddLodsToRequestListERK7CVectorj", 0x392b6c},
    {"_ZN10CStreaming28StreamVehiclesAndPeds_AlwaysERK7CVector", 0x392cfc},
    {"_ZN10CStreaming21StreamVehiclesAndPedsEv", 0x392df4},
    {"_ZN10CStreaming16StreamZoneModelsERK7CVector", 0x3938e4},
    {"_ZN10CStreaming19LoadRequestedModelsEv", 0x394008},
    {"_ZN10CStreaming13RetryLoadFileEi", 0x394220},
    {"_ZN10CStreaming21ProcessLoadingChannelEi", 0x394338},
    {"_ZN10CStreaming27ProcessEntitiesInSectorListER8CPtrListj", 0x3946dc},
    {"_ZN10CStreaming27ProcessEntitiesInSectorListER8CPtrListfffffffj", 0x394808},
    {"_ZN10CStreaming12RequestModelEii", 0x3949e0},
    {"_ZN10CStreaming20InstanceLoadedModelsERK7CVector", 0x394ca0},
    {"_ZN10CStreaming14RemoveCarModelEi", 0x394f58},
    {"_ZN10CStreaming21ConvertBufferToObjectEPcii", 0x395114},
    {"_ZN10CStreaming23AddToLoadedVehiclesListEi", 0x3956bc},
    {"_ZN10CStreaming29AreAnimsUsedByRequestedModelsEi", 0x3957e4},
    {"_ZN10CStreaming22FinishLoadingLargeFileEPci", 0x395948},
    {"_ZN10CStreaming19RemoveLoadedVehicleEv", 0x395b10},
    {"_ZN10CStreaming15GetNextFileOnCdEib", 0x395d7c},
    {"_ZN10CStreaming18RequestModelStreamEi", 0x3963d0},
    {"_ZN10CStreaming22LoadAllRequestedModelsEb", 0x396b28},
    {"_ZN10CStreaming13FlushChannelsEv", 0x396d1c},
    {"_ZN10CStreaming15StreamCopModelsEi", 0x397368},
    {"_ZN10CStreaming20RemoveLeastUsedModelEj", 0x397c70},
    {"_ZN10CStreaming21RemoveLoadedZoneModelEv", 0x397f2c},
    {"_ZN10CStreaming29DeleteLeastUsedEntityRwObjectEbj", 0x39825c},
    {"_ZN10CStreaming27DeleteRwObjectsBehindCameraEi", 0x3984f0},
    {"_ZN10CStreaming39DeleteRwObjectsBehindCameraInSectorListER8CPtrListi", 0x398e78},
    {"_ZN10CStreaming39DeleteRwObjectsNotInFrustumInSectorListER8CPtrListi", 0x398f7c},
    {"_ZN10CStreaming22StreamZoneModels_GangsERK7CVector", 0x39a26c},
    {"_ZN10CStreaming20ReclassifyLoadedCarsEv", 0x39a974},
    {"_ZN10CStreaming29IsCarModelNeededInCurrentZoneEi", 0x39aaa0},
    {"_ZN10CStreaming15StreamOneNewCarEv", 0x39b4b8},
};
static const char* const sinks1[] = {
    "AddAnimBlockRef",
    "AddCollisionNeededAtPosn",
    "AddIplsNeededAtPosn",
    "AddRef_d300aa",
    "AreArmyRequired",
    "AreFbiRequired",
    "AreSwatRequired",
    "CWorldRemove",
    "CalculateGroundHeight",
    "CanBeDeleted",
    "CanBeDeletedEvenInVehicle",
    "CdStreamGetLastPosn",
    "CdStreamGetStatus",
    "CdStreamRead",
    "CdStreamSync",
    "ChooseCarModelToLoad",
    "ClearScanCodes",
    "ClearTexDictionary",
    "Continue",
    "CountMembers",
    "CreateAnimAssocGroups",
    "EnsureCollisionIsInMemory",
    "EntityIsVisible",
    "FindItem",
    "FindPlayerCoors",
    "FindPlayerPed",
    "FindPlayerVehicle",
    "FindPlayerWanted",
    "FindTxdSlot",
    "FinishLoadClumpFile",
    "FinishLoadTxd",
    "Flush",
    "GetIsOnScreen",
    "GetIsTimeInRange",
    "GetLevelFromPosition",
    "GetNumRefsToAnimBlock",
    "GetUppercaseKey",
    "GetZoneInfo",
    "IsPlayer",
    "IsWaterNodeNearby",
    "Load",
    "LoadAnimFile",
    "LoadAtomicFile",
    "LoadClumpFile",
    "LoadCol",
    "LoadCollision",
    "LoadPathFindData",
    "LoadSceneForPathNodes",
    "LoadSpecificDriverModelsForCar",
    "LoadStreamedScript",
    "ManageAllPopulation",
    "NumOfHelisRequired",
    "OS_MutexObtain",
    "OS_MutexRelease",
    "OS_TimeAccurate",
    "Pause",
    "PickARandomGroupOfOtherPeds",
    "PickPedMIToStreamInForCurrentZone",
    "Process",
    "ReInitialise",
    "RemoveAnimBlock",
    "RemoveAnimBlockRefWithoutDelete",
    "RemoveCol",
    "RemoveIpl",
    "RemoveRef",
    "RemoveRefWithoutDelete",
    "RemoveReferencesToDeletedObject",
    "RemoveSpecificDriverModelsForCar",
    "RemoveStreamedScript",
    "RemoveThisPed",
    "RemoveTxd",
    "RpClumpGtaCancelStream",
    "RtDictDestroy",
    "RtDictSchemaSetCurrentDict",
    "RtDictSchemaStreamReadDict",
    "RwStreamClose",
    "RwStreamReadChunkHeaderInfo",
    "SetCurrentTxd",
    "SetTexDictionary",
    "ShouldModelBeStreamed",
    "StopPadsShaking",
    "StreamRadarSections",
    "TellStreamingWhichGangsAreNeeded",
    "UnLoadPathFindData",
    "UpdateStreaming",
    "_rwStreamInitialize",
    "emu_ArraysShareResource",
    "memset",
    "rand",
    "sprintf",
    "strchr",
    "strcpySink",
    "strlen",
};
static const GDesc gd2[] = {
    {"_ZN10CStreaming18ms_memoryAvailableE", 0x85ebd8, 0x4, "rev__ZN10CStreaming18ms_memoryAvailableE", false, 0x4},
    {"_ZN10CStreaming24desiredNumVehiclesLoadedE", 0x85ebdc, 0x4, "rev__ZN10CStreaming24desiredNumVehiclesLoadedE", false, 0x4},
    {"_ZL29bLoadVehiclesWhenLoadingScene", 0x85ebe0, 0x1, "rev__ZL29bLoadVehiclesWhenLoadingScene", true, 0x1},
    {"_ZN9CIplStore8ms_pPoolE", 0x8be3a8, 0x8, "rev__ZN9CIplStore8ms_pPoolE", false, 0x8},
    {"_ZN9CIplStore8m_onlyBBE", 0x8be3b0, 0x1, "rev__ZN9CIplStore8m_onlyBBE", true, 0x1},
    {"_ZN9CIplStore12ms_pQuadTreeE", 0x8be3b8, 0x8, "rev__ZN9CIplStore12ms_pQuadTreeE", false, 0x8},
    {"_ZL8gIplPosn", 0x8be3c0, 0xc, "rev__ZN12_GLOBAL__N_18gIplPosnE", true, 0xc},
    {"_ZL13gCheckIplPosn", 0x8be3cc, 0x1, "rev__ZN12_GLOBAL__N_113gCheckIplPosnE", true, 0x1},
    {"_ZL20numEntityIndexArrays", 0x8be3d0, 0x4, "rev__ZN12_GLOBAL__N_120numEntityIndexArraysE", true, 0x4},
    {"_ZL21ppEntityArrayToUpdate", 0x8be3d8, 0x8, "rev__ZN12_GLOBAL__N_121ppEntityArrayToUpdateE", true, 0x8},
    {"_ZL18ppEntityIndexArray", 0x8be3e0, 0x140, "rev__ZN12_GLOBAL__N_118ppEntityIndexArrayE", true, 0x140},
    {"_ZL14entityAreaCode", 0x8be520, 0x4, "rev__ZN12_GLOBAL__N_117entityAreaCodeIplE", true, 0x4},
    {"_ZN14MobileSettings8settingsE", 0x8beb38, 0x5c8, "rev__ZN14MobileSettings8settingsE", false, 0x100},
    {"_ZN14CStreamingInfo13ms_pArrayBaseE", 0x8f2178, 0x8, "rev__ZN14CStreamingInfo13ms_pArrayBaseE", false, 0x8},
    {"_ZN10CStreaming19ms_disableStreamingE", 0x8f2180, 0x1, "rev__ZN10CStreaming19ms_disableStreamingE", false, 0x1},
    {"_ZN10CStreaming16ms_aInfoForModelE", 0x8f2184, 0x807f0, "rev__ZN10CStreaming16ms_aInfoForModelE", false, 0x2000},
    {"_ZN10CStreaming15ms_imageOffsetsE", 0x972974, 0x18, "rev__ZN10CStreaming15ms_imageOffsetsE", false, 0x18},
    {"_ZN10CStreaming13ms_imageSizesE", 0x97298c, 0x18, "rev__ZN10CStreaming13ms_imageSizesE", true, 0x18},
    {"_ZN10CStreaming23ms_interiorImageOffsetsE", 0x9729a4, 0x8, "rev__ZN10CStreaming23ms_interiorImageOffsetsE", true, 0x8},
    {"_ZN10CStreaming12ms_imageSizeE", 0x9729ac, 0x4, "rev__ZN10CStreaming12ms_imageSizeE", false, 0x4},
    {"_ZN10CStreaming16ms_lastImageReadE", 0x9729b0, 0x4, "rev__ZN10CStreaming16ms_lastImageReadE", false, 0x4},
    {"_ZN10CStreaming19ms_pStartLoadedListE", 0x9729b8, 0x8, "rev__ZN10CStreaming19ms_pStartLoadedListE", false, 0x8},
    {"_ZN10CStreaming17ms_pEndLoadedListE", 0x9729c0, 0x8, "rev__ZN10CStreaming17ms_pEndLoadedListE", false, 0x8},
    {"_ZN10CStreaming22ms_pStartRequestedListE", 0x9729c8, 0x8, "rev__ZN10CStreaming22ms_pStartRequestedListE", false, 0x8},
    {"_ZN10CStreaming20ms_pEndRequestedListE", 0x9729d0, 0x8, "rev__ZN10CStreaming20ms_pEndRequestedListE", false, 0x8},
    {"_ZN10CStreaming21ms_numModelsRequestedE", 0x9729d8, 0x4, "rev__ZN10CStreaming21ms_numModelsRequestedE", false, 0x4},
    {"_ZN10CStreaming13ms_memoryUsedE", 0x9729dc, 0x4, "rev__ZN10CStreaming13ms_memoryUsedE", false, 0x4},
    {"_ZN10CStreaming26ms_bEnableRequestListPurgeE", 0x9729e0, 0x1, "rev__ZN10CStreaming26ms_bEnableRequestListPurgeE", false, 0x1},
    {"_ZN10CStreaming17ms_vehiclesLoadedE", 0x9729e2, 0x2e, "rev__ZN10CStreaming17ms_vehiclesLoadedE", false, 0x2e},
    {"_ZN10CStreaming18ms_currentZoneTypeE", 0x972a10, 0x4, "rev__ZN10CStreaming18ms_currentZoneTypeE", false, 0x4},
    {"_ZN10CStreaming13ms_pedsLoadedE", 0x972a14, 0x20, "rev__ZN10CStreaming13ms_pedsLoadedE", false, 0x20},
    {"_ZN10CStreaming25ms_NextPedToLoadFromGroupE", 0x972a34, 0x48, "rev__ZN10CStreaming25ms_NextPedToLoadFromGroupE", false, 0x48},
    {"_ZN10CStreaming16ms_numPedsLoadedE", 0x972a7c, 0x4, "rev__ZN10CStreaming16ms_numPedsLoadedE", false, 0x4},
    {"_ZN10CStreaming14ms_loadedGangsE", 0x972a80, 0x2, "rev__ZN10CStreaming14ms_loadedGangsE", false, 0x2},
    {"_ZN10CStreaming17ms_loadedGangCarsE", 0x972a82, 0x2, "rev__ZN10CStreaming17ms_loadedGangCarsE", false, 0x2},
    {"_ZN10CStreaming15ms_lastCullZoneE", 0x972a84, 0x4, "rev__ZN10CStreaming15ms_lastCullZoneE", false, 0x4},
    {"_ZN10CStreaming22ms_numPriorityRequestsE", 0x972a88, 0x4, "rev__ZN10CStreaming22ms_numPriorityRequestsE", false, 0x4},
    {"_ZN10CStreaming33m_bStreamHarvesterModelsThisFrameE", 0x972a8c, 0x1, "rev__ZN10CStreaming33m_bStreamHarvesterModelsThisFrameE", false, 0x1},
    {"_ZN10CStreaming27m_bHarvesterModelsRequestedE", 0x972a8d, 0x1, "rev__ZN10CStreaming27m_bHarvesterModelsRequestedE", false, 0x1},
    {"_ZN10CStreaming13ms_oldSectorXE", 0x972a90, 0x4, "rev__ZN10CStreaming13ms_oldSectorXE", false, 0x4},
    {"_ZN10CStreaming13ms_oldSectorYE", 0x972a94, 0x4, "rev__ZN10CStreaming13ms_oldSectorYE", false, 0x4},
    {"_ZN10CStreaming15ms_channelErrorE", 0x972a98, 0x4, "rev__ZN10CStreaming15ms_channelErrorE", false, 0x4},
    {"_ZN10CStreaming17ms_bIsInitialisedE", 0x972a9c, 0x4, "rev__ZN10CStreaming17ms_bIsInitialisedE", false, 0x4},
    {"_ZN10CStreaming10ms_channelE", 0x972aa0, 0x130, "rev__ZN10CStreaming10ms_channelE", false, 0x130},
    {"_ZN10CStreaming22ms_streamingBufferSizeE", 0x972bd0, 0x4, "rev__ZN10CStreaming22ms_streamingBufferSizeE", false, 0x4},
    {"_ZN10CStreaming19ms_pStreamingBufferE", 0x972bd8, 0x10, "rev__ZN10CStreaming19ms_pStreamingBufferE", false, 0x10},
    {"_ZN10CStreaming19ms_bLoadingBigModelE", 0x972be8, 0x1, "rev__ZN10CStreaming19ms_bLoadingBigModelE", false, 0x1},
    {"_ZN10CStreaming8ms_filesE", 0x972bec, 0x180, "rev__ZN10CStreaming8ms_filesE", false, 0x180},
    {"_ZN10CStreaming14m_bBoatsNeededE", 0x972d6c, 0x1, "rev__ZN10CStreaming14m_bBoatsNeededE", false, 0x1},
    {"_ZN10CStreaming19ms_pExtraObjectsDirE", 0x972d70, 0x8, "rev__ZN10CStreaming19ms_pExtraObjectsDirE", false, 0x8},
    {"_ZN10CStreaming20ms_rwObjectInstancesE", 0x972d78, 0x68, "rev__ZN10CStreaming20ms_rwObjectInstancesE", false, 0x68},
    {"_ZL15gGta3ImageIndex", 0x972e24, 0x4, "rev__ZL15gGta3ImageIndex", true, 0x4},
    {"_ZL20gGenerateCopsOnBikes", 0x972e28, 0x1, "rev_gGenerateCopsOnBikes", true, 0x1},
    {"_ZL19gDisableCopsOnBikes", 0x972e2c, 0x1, "rev__ZL19gDisableCopsOnBikes", true, 0x1},
    {"_ZL25gTimeBeforeChangeVehicles", 0x972e30, 0x4, "rev_gTimeBeforeChangeVehicles", true, 0x4},
    {"_ZN11CTheScripts14MissionCleanUpE", 0x9f5c70, 0x25c, "rev__ZN11CTheScripts14MissionCleanUpE", false, 0x100},
    {"_ZN10CModelInfo16ms_modelInfoPtrsE", 0xb666e0, 0x27100, "rev__ZN10CModelInfo16ms_modelInfoPtrsE", false, 0x100},
    {"TheCamera", 0xbba8d0, 0xdb0, "rev_TheCamera", false, 0x400},
    {"_ZN5CGame8currAreaE", 0xbc2418, 0x4, "rev__ZN5CGame8currAreaE", false, 0x4},
    {"_ZN6CPools11ms_pPedPoolE", 0xbc3bb8, 0x8, "rev__ZN6CPools11ms_pPedPoolE", false, 0x8},
    {"_ZN6CPools15ms_pVehiclePoolE", 0xbc3bc0, 0x8, "rev__ZN6CPools15ms_pVehiclePoolE", false, 0x8},
    {"_ZN6CPools16ms_pBuildingPoolE", 0xbc3bc8, 0x8, "rev__ZN6CPools16ms_pBuildingPoolE", false, 0x8},
    {"_ZN6CPools14ms_pObjectPoolE", 0xbc3bd0, 0x8, "rev__ZN6CPools14ms_pObjectPoolE", false, 0x8},
    {"_ZN6CPools13ms_pDummyPoolE", 0xbc3bd8, 0x8, "rev__ZN6CPools13ms_pDummyPoolE", false, 0x8},
    {"_ZN10CTimeCycle16m_CurrentColoursE", 0xbd75c8, 0xdc, "rev__ZN10CTimeCycle16m_CurrentColoursE", false, 0x100},
    {"_ZN6CTimer22m_snTimeInMillisecondsE", 0xbdc558, 0x4, "rev__ZN6CTimer22m_snTimeInMillisecondsE", false, 0x4},
    {"_ZN6CTimer12ms_fTimeStepE", 0xbdc580, 0x4, "rev__ZN6CTimer12ms_fTimeStepE", false, 0x4},
    {"_ZN6CTimer14m_FrameCounterE", 0xbdc590, 0x4, "rev__ZN6CTimer14m_FrameCounterE", false, 0x4},
    {"_ZN6CWorld11ms_aSectorsE", 0xbdcb20, 0x38400, "rev__ZN6CWorld11ms_aSectorsE", false, 0x400},
    {"_ZN6CWorld19ms_nCurrentScanCodeE", 0xc18350, 0x2, "rev__ZN6CWorld19ms_nCurrentScanCodeE", false, 0x2},
    {"FrontEndMenuManager", 0xc1de40, 0x1b60, "rev_FrontEndMenuManager", false, 0x100},
};
static const CalleeDesc cal2[] = {
    {"_ZN9CIplStore18LoadIplBoundingBoxEiPhi", 0x33bb34},
    {"_ZN9CIplStore15SetIplsRequiredERK7CVectori", 0x33c938},
};
static const char* const sinks2[] = {
    "AddItem",
    "FindPlayerPed",
    "FindPlayerVehicle",
    "ForAllMatching",
    "GetScreenFadeStatus",
    "LoadLine_49a9a0",
    "MessageScreen",
    "RemoveModel",
    "RequestModel",
    "Resume",
    "StackChkFail",
    "Suspend",
    "free",
    "getIplDef",
    "isCacheLoading",
    "malloc",
    "setIplDef",
    "strcasecmp",
    "strchr",
    "strlen",
    "strncasecmp",
    "strncmp",
    "strrchr",
};
static const GDesc gd3[] = {
    {"_ZN25CCustomBuildingDNPipeline17m_fDNBalanceParamE", 0x85ebbc, 0x4, "rev__ZN25CCustomBuildingDNPipeline17m_fDNBalanceParamE", false, 0x4},
    {"_ZN14MobileSettings8settingsE", 0x8beb38, 0x5c8, "rev__ZN14MobileSettings8settingsE", false, 0x100},
    {"_ZL16COLMISSIONMARKER", 0x8eabc8, 0x4, "rev__ZL24COLMISSIONMARKER_SHADOWS", true, 0x4},
    {"_ZN10CModelInfo16ms_modelInfoPtrsE", 0xb666e0, 0x27100, "rev__ZN10CModelInfo16ms_modelInfoPtrsE", false, 0x100},
    {"_ZN12CCutsceneMgr10ms_runningE", 0xba8925, 0x1, "rev__ZN12CCutsceneMgr10ms_runningE", false, 0x1},
    {"TheCamera", 0xbba8d0, 0xdb0, "rev_TheCamera", false, 0x400},
    {"gFireManager", 0xbc12d8, 0xd28, "rev_gFireManager", false, 0x100},
    {"_ZN5CGame8currAreaE", 0xbc2418, 0x4, "rev__ZN5CGame8currAreaE", false, 0x4},
    {"_ZN10CTimeCycle16m_CurrentColoursE", 0xbd75c8, 0xdc, "rev__ZN10CTimeCycle16m_CurrentColoursE", false, 0x100},
    {"_ZN10CTimeCycle20m_CurrentStoredValueE", 0xbdc2d0, 0x4, "rev__ZN10CTimeCycle20m_CurrentStoredValueE", false, 0x4},
    {"_ZN10CTimeCycle13m_VectorToSunE", 0xbdc2d4, 0xc0, "rev__ZN10CTimeCycle13m_VectorToSunE", false, 0xc0},
    {"_ZN10CTimeCycle14m_fShadowSideXE", 0xbdc414, 0x40, "rev__ZN10CTimeCycle14m_fShadowSideXE", false, 0x40},
    {"_ZN10CTimeCycle14m_fShadowSideYE", 0xbdc454, 0x40, "rev__ZN10CTimeCycle14m_fShadowSideYE", false, 0x40},
    {"_ZN6CTimer22m_snTimeInMillisecondsE", 0xbdc558, 0x4, "rev__ZN6CTimer22m_snTimeInMillisecondsE", false, 0x4},
    {"_ZN6CTimer12ms_fTimeStepE", 0xbdc580, 0x4, "rev__ZN6CTimer12ms_fTimeStepE", false, 0x4},
    {"_ZN6CTimer14m_FrameCounterE", 0xbdc590, 0x4, "rev__ZN6CTimer14m_FrameCounterE", false, 0x4},
    {"_ZN6CWorld11ms_aSectorsE", 0xbdcb20, 0x38400, "rev__ZN6CWorld11ms_aSectorsE", false, 0x400},
    {"_ZN6CWorld19ms_nCurrentScanCodeE", 0xc18350, 0x2, "rev__ZN6CWorld19ms_nCurrentScanCodeE", false, 0x2},
    {"_ZN12CPointLights9NumLightsE", 0xce9c18, 0x4, "rev__ZN12CPointLights9NumLightsE", false, 0x4},
    {"_ZN12CPointLights7aLightsE", 0xce9c20, 0x700, "rev__ZN12CPointLights7aLightsE", false, 0x400},
    {"g_realTimeShadowMan", 0xceb040, 0x170, "rev_g_realTimeShadowMan", false, 0x100},
    {"gpShadowCarTex", 0xceb1c0, 0x8, "rev_gpShadowCarTex", false, 0x8},
    {"gpShadowPedTex", 0xceb1c8, 0x8, "rev_gpShadowPedTex", false, 0x8},
    {"gpShadowHeliTex", 0xceb1d0, 0x8, "rev_gpShadowHeliTex", false, 0x8},
    {"gpShadowBikeTex", 0xceb1d8, 0x8, "rev_gpShadowBikeTex", false, 0x8},
    {"gpShadowBaronTex", 0xceb1e0, 0x8, "rev_gpShadowBaronTex", false, 0x8},
    {"gpShadowExplosionTex", 0xceb1e8, 0x8, "rev_gpShadowExplosionTex", false, 0x8},
    {"gpShadowHeadLightsTex", 0xceb1f0, 0x8, "rev_gpShadowHeadLightsTex", false, 0x8},
    {"gpShadowHeadLightsTex2", 0xceb1f8, 0x8, "rev_gpShadowHeadLightsTex2", false, 0x8},
    {"gpBloodPoolTex", 0xceb200, 0x8, "rev_gpBloodPoolTex", false, 0x8},
    {"gpHandManTex", 0xceb208, 0x8, "rev_gpHandManTex", false, 0x8},
    {"gpCrackedGlassTex", 0xceb210, 0x8, "rev_gpCrackedGlassTex", false, 0x8},
    {"gpPostShadowTex", 0xceb218, 0x8, "rev_gpPostShadowTex", false, 0x8},
    {"_ZN8CShadows25ShadowsStoredToBeRenderedE", 0xceb220, 0x2, "rev__ZN8CShadows25ShadowsStoredToBeRenderedE", false, 0x2},
    {"_ZN8CShadows15asShadowsStoredE", 0xceb228, 0xc00, "rev__ZN8CShadows15asShadowsStoredE", false, 0x400},
    {"_ZN8CShadows12aPolyBunchesE", 0xcebe28, 0x9d80, "rev__ZN8CShadows12aPolyBunchesE", false, 0x400},
    {"_ZN8CShadows14aStaticShadowsE", 0xcf5ba8, 0xf00, "rev__ZN8CShadows14aStaticShadowsE", false, 0x400},
    {"_ZN8CShadows15pEmptyBunchListE", 0xcf6aa8, 0x8, "rev__ZN8CShadows15pEmptyBunchListE", false, 0x8},
    {"_ZN8CShadows17aPermanentShadowsE", 0xcf6ab0, 0xc00, "rev__ZN8CShadows17aPermanentShadowsE", false, 0x400},
    {"_ZL15ShadowIndexList", 0xcf76b0, 0x30, "rev__ZL15ShadowIndexList", true, 0x30},
    {"MAX_DISTANCE_PED_SHADOWS", 0xcf76e0, 0x4, "rev_MAX_DISTANCE_PED_SHADOWS", false, 0x4},
    {"MAX_DISTANCE_PED_SHADOWS_SQR", 0xcf76e4, 0x4, "rev_MAX_DISTANCE_PED_SHADOWS_SQR", false, 0x4},
    {"_ZN12RenderBuffer17IndicesToBeStoredE", 0xcf7910, 0x4, "rev__ZN12RenderBuffer17IndicesToBeStoredE", false, 0x4},
    {"_ZN12RenderBuffer18VerticesToBeStoredE", 0xcf7914, 0x4, "rev__ZN12RenderBuffer18VerticesToBeStoredE", false, 0x4},
    {"TempVertexBuffer", 0xcfe6f8, 0x20000, "rev_TempVertexBuffer", false, 0x400},
    {"TempBufferRenderIndexList", 0xd1e6f8, 0x2000, "rev_TempBufferRenderIndexList", false, 0x400},
    {"TempBufferIndicesStored", 0xd206f8, 0x4, "rev_TempBufferIndicesStored", false, 0x4},
    {"TempBufferVerticesStored", 0xd206fc, 0x4, "rev_TempBufferVerticesStored", false, 0x4},
    {"_ZN8CWeather9FoggynessE", 0xd21708, 0x4, "rev__ZN8CWeather9FoggynessE", false, 0x4},
};
static const CalleeDesc cal3[] = {
    {"_ZN8CShadows17StoreStaticShadowEyhP9RwTextureP7CVectorffffshhhfffbf", 0x6dd6a4},
    {"_ZN8CShadows28GeneratePolysForStaticShadowEs", 0x6dd99c},
    {"_ZN8CShadows26SetRenderModeForShadowTypeEh", 0x6dee7c},
    {"_ZN8CShadows28CastRealTimeShadowSectorListER8CPtrListffffP7CVectorffffshhhffPP10CPolyBunchP15CRealTimeShadowPh", 0x6df5e8},
    {"_ZN8CShadows26CastPlayerShadowSectorListER8CPtrListffffP7CVectorffffshhhffPP10CPolyBunchPhi", 0x6df7c0},
    {"_ZN8CShadows20CastShadowSectorListER8CPtrListffffP7CVectorffffshhhffPP10CPolyBunchPhi", 0x6df9bc},
    {"_ZN12RenderBuffer19RenderStuffInBufferEv", 0x6dfbbc},
    {"_ZN8CShadows18CastShadowEntityXYEP7CEntityffffP7CVectorffffshhhffPP10CPolyBunchPhi", 0x6e0514},
};
static const char* const sinks3[] = {
    "AllocateMatrix",
    "CalculateTrianglePlanes",
    "ClearScanCodes",
    "CrossProduct",
    "DoShadowThisFrame",
    "FindPlayerPed",
    "FindPlayerVehicle",
    "GetColModel",
    "GetShadowCamera",
    "GetTrianglePoint",
    "NormaliseAndMag",
    "RenderStuffInBuffer",
    "RwIm3DEnd",
    "RwIm3DRenderIndexedPrimitive",
    "RwIm3DTransform",
    "RwMatrixInvert",
    "RwMatrixScale",
    "RwMatrixTranslate",
    "RwRenderStateSet",
    "RwV3dTransformPoints",
    "Set",
    "TestSphereTriangle",
    "UpdateMatrix",
    "__cxa_guard_acquire",
    "__cxa_guard_release",
    "memcpy",
};
static const GDesc gd4[] = {
    {"_ZN11CWaterLevel17m_bWaterFogScriptE", 0x88df75, 0x1, "rev__ZN11CWaterLevel17m_bWaterFogScriptE", false, 0x1},
    {"_ZN14MobileSettings8settingsE", 0x8beb38, 0x5c8, "rev__ZN14MobileSettings8settingsE", false, 0x100},
    {"_ZN10CModelInfo16ms_modelInfoPtrsE", 0xb666e0, 0x27100, "rev__ZN10CModelInfo16ms_modelInfoPtrsE", false, 0x100},
    {"TheCamera", 0xbba8d0, 0xdb0, "rev_TheCamera", false, 0x400},
    {"_ZN5CGame8currAreaE", 0xbc2418, 0x4, "rev__ZN5CGame8currAreaE", false, 0x4},
    {"_ZN10CTimeCycle16m_CurrentColoursE", 0xbd75c8, 0xdc, "rev__ZN10CTimeCycle16m_CurrentColoursE", false, 0x100},
    {"_ZN6CTimer22m_snTimeInMillisecondsE", 0xbdc558, 0x4, "rev__ZN6CTimer22m_snTimeInMillisecondsE", false, 0x4},
    {"_ZN6CTimer12ms_fTimeStepE", 0xbdc580, 0x4, "rev__ZN6CTimer12ms_fTimeStepE", false, 0x4},
    {"_ZN6CTimer14m_FrameCounterE", 0xbdc590, 0x4, "rev__ZN6CTimer14m_FrameCounterE", false, 0x4},
    {"_ZN6CWorld11ms_aSectorsE", 0xbdcb20, 0x38400, "rev__ZN6CWorld11ms_aSectorsE", false, 0x400},
    {"_ZN6CWorld19ms_nCurrentScanCodeE", 0xc18350, 0x2, "rev__ZN6CWorld19ms_nCurrentScanCodeE", false, 0x2},
    {"HudColour", 0xc20e91, 0x40, "rev_HudColour", false, 0x40},
    {"_ZN5CDraw13ms_fNearClipZE", 0xcc7ef4, 0x4, "rev__ZN5CDraw13ms_fNearClipZE", false, 0x4},
    {"_ZN5CDraw12ms_fFarClipZE", 0xcc7ef8, 0x4, "rev__ZN5CDraw12ms_fFarClipZE", false, 0x4},
    {"_ZN12CPostEffects6ms_imfE", 0xcea540, 0x160, "rev__ZN12CPostEffects6ms_imfE", false, 0x200},
    {"_ZN10C3dMarkers15m_pRpClumpArrayE", 0xcfbb28, 0x38, "rev__ZN10C3dMarkers15m_pRpClumpArrayE", false, 0x38},
    {"_ZN10C3dMarkers14m_aMarkerArrayE", 0xcfbb60, 0x1700, "rev__ZN10C3dMarkers14m_aMarkerArrayE", false, 0x400},
    {"_ZN10C3dMarkers16NumActiveMarkersE", 0xcfd260, 0x4, "rev__ZN10C3dMarkers16NumActiveMarkersE", false, 0x4},
    {"_ZN10C3dMarkers12m_colDiamondE", 0xcfd264, 0x4, "rev__ZN10C3dMarkers12m_colDiamondE", false, 0x4},
    {"_ZN10C3dMarkers14m_angleDiamondE", 0xcfd268, 0x4, "rev__ZN10C3dMarkers14m_angleDiamondE", false, 0x4},
    {"_ZN10C3dMarkers17IgnoreRenderLimitE", 0xcfd26c, 0x1, "rev__ZN10C3dMarkers17IgnoreRenderLimitE", false, 0x1},
    {"_ZN10CSpecialFX9bVideoCamE", 0xcfe380, 0x1, "rev__ZN10CSpecialFX9bVideoCamE", false, 0x1},
    {"_ZN10CSpecialFX8bLiftCamE", 0xcfe381, 0x1, "rev__ZN10CSpecialFX8bLiftCamE", false, 0x1},
    {"_ZN10CSpecialFX14SnapShotFramesE", 0xcfe384, 0x4, "rev__ZN10CSpecialFX14SnapShotFramesE", false, 0x4},
    {"_ZN10CSpecialFX15bSnapShotActiveE", 0xcfe388, 0x1, "rev__ZN10CSpecialFX15bSnapShotActiveE", false, 0x1},
    {"gpFinishFlagTex", 0xcfe420, 0x8, "rev_gpFinishFlagTex", false, 0x8},
    {"_ZN10C3dMarkers16ms_user3dMarkersE", 0xcfe428, 0x8c, "rev__ZN10C3dMarkers16ms_user3dMarkersE", false, 0x8c},
    {"_ZN10C3dMarkers19m_user3dMarkerColorE", 0xcfe4b4, 0x4, "rev__ZN10C3dMarkers19m_user3dMarkerColorE", false, 0x4},
    {"_ZN10C3dMarkers18ms_directionArrowsE", 0xcfe4b8, 0xf0, "rev__ZN10C3dMarkers18ms_directionArrowsE", false, 0xf0},
    {"_ZL15StreakIndexList", 0xcfe5b0, 0x18, "rev__ZL15StreakIndexList", true, 0x18},
};
static const CalleeDesc cal4[] = {
    {"_ZN10C3dMarkers17User3dMarkersDrawEv", 0x6e38ac},
    {"_ZN10C3dMarkers19DirectionArrowsDrawEv", 0x6e3b84},
    {"_ZN18CMotionBlurStreaks6RenderEv", 0x6e5180},
    {"_ZN13CBulletTraces6RenderEv", 0x6e5274},
    {"_ZN11CShinyTexts6RenderEv", 0x6e54e8},
    {"_ZN10C3dMarkers6RenderEv", 0x6e5844},
    {"_ZN27CRegisteredMotionBlurStreak6RenderEv", 0x6e6790},
    {"_ZN9C3dMarker9AddMarkerEytfhhhhtfs", 0x6e72e0},
    {"_ZN9C3dMarker6RenderEv", 0x6e74a4},
    {"_ZN9C3dMarker17UpdateZCoordinateE7CVectorf", 0x6e776c},
    {"_ZN10C3dMarkers11PlaceMarkerEytR7CVectorfhhhhtfsfffb", 0x6e7a50},
    {"_ZN11CCheckpoint6RenderEv", 0x6e8314},
};
static const char* const sinks4[] = {
    "ActivateDirectional",
    "AsciiToGxtChar",
    "CMatrixAssign",
    "CMatrixAttach",
    "CMatrixCtor",
    "CMatrixDtor",
    "CMatrixRotateZ",
    "CMatrixSetTranslate",
    "CMatrixSetUnity",
    "CMatrixUpdateRW",
    "CRGBACtor",
    "CVectorNormalise",
    "CalcScreenCoors",
    "CrossProduct",
    "DrawRect",
    "FindGroundZFor3DCoord",
    "FindPlayerCentreOfWorld",
    "FindPlayerCoors",
    "GetWaterLevelNoWaves",
    "HasCollisionLoaded",
    "LittleTest",
    "MatrixMulMatrix",
    "PrintString",
    "ProcessLineOfSight",
    "ReSetAmbientColours",
    "RenderOneXLUSprite",
    "RpAtomicClone",
    "RpAtomicDestroy",
    "RpAtomicSetFrame",
    "RpClumpForAllAtomics",
    "RpClumpRender",
    "RwFrameCreate",
    "RwFrameDestroy",
    "RwFrameSetIdentity",
    "RwFrameTranslate",
    "RwFrameUpdateObjects",
    "RwIm3DEnd",
    "RwIm3DRenderIndexedPrimitive",
    "RwIm3DTransform",
    "RwRenderStateGet",
    "RwRenderStateSet",
    "RwV3dTransformPoints",
    "SetAmbientColours",
    "SetAtomicRenderCallback",
    "SetBackground",
    "SetBrightMarkerColours",
    "SetColor",
    "SetDirectionalColours",
    "SetFontStyle",
    "SetOrientation",
    "SetProportional",
    "SetScale",
    "emu_DisableAlphaModulate",
    "emu_EnableAlphaModulate",
    "rand",
    "sinf",
    "sprintf",
};
static const GDesc gd5[] = {
    {"_ZN25CCustomBuildingDNPipeline17m_fDNBalanceParamE", 0x85ebbc, 0x4, "rev__ZN25CCustomBuildingDNPipeline17m_fDNBalanceParamE", false, 0x4},
    {"MI_ESCALATORSTEP", 0x886290, 0x2, "rev_MI_ESCALATORSTEP", false, 0x2},
    {"MI_ESCALATORSTEP8", 0x886292, 0x2, "rev_MI_ESCALATORSTEP8", false, 0x2},
    {"_ZN11CWaterLevel17m_bWaterFogScriptE", 0x88df75, 0x1, "rev__ZN11CWaterLevel17m_bWaterFogScriptE", false, 0x1},
    {"_ZN7CClouds25m_fVolumetricCloudDensityE", 0x88dfdc, 0x4, "rev__ZN7CClouds25m_fVolumetricCloudDensityE", false, 0x4},
    {"_ZN7CClouds30m_bVolumetricCloudHeightSwitchE", 0x88dfe0, 0x1, "rev__ZN7CClouds30m_bVolumetricCloudHeightSwitchE", false, 0x1},
    {"_ZN7CClouds32m_fVolumetricCloudWindMoveFactorE", 0x88dfe4, 0x4, "rev__ZN7CClouds32m_fVolumetricCloudWindMoveFactorE", false, 0x4},
    {"_ZL21fgMovingFogAlphaFader", 0x88dfec, 0x4, "rev__ZL21fgMovingFogAlphaFader", true, 0x4},
    {"_ZN8CCoronas10LightsMultE", 0x88dff0, 0x4, "rev__ZN8CCoronas10LightsMultE", false, 0x4},
    {"_ZN8CCoronas10ScreenMultE", 0x88dff4, 0x4, "rev__ZN8CCoronas10ScreenMultE", false, 0x4},
    {"_ZN8CCoronas8MoonSizeE", 0x88dff8, 0x4, "rev__ZN8CCoronas8MoonSizeE", false, 0x4},
    {"_ZN12CPostEffects21m_HeatHazeFXIntensityE", 0x88ebc8, 0x4, "rev__ZN12CPostEffects21m_HeatHazeFXIntensityE", false, 0x4},
    {"_ZN12CPostEffects10m_bSpeedFXE", 0x88ebdc, 0x1, "rev__ZN12CPostEffects10m_bSpeedFXE", false, 0x1},
    {"_ZN12CPostEffects19m_colour1MultiplierE", 0x88ec38, 0x4, "rev__ZN12CPostEffects19m_colour1MultiplierE", false, 0x4},
    {"_ZN12CPostEffects19m_colour2MultiplierE", 0x88ec3c, 0x4, "rev__ZN12CPostEffects19m_colour2MultiplierE", false, 0x4},
    {"_ZL11MirrorIndex", 0x88eda8, 0xc, "rev__ZL11MirrorIndex", true, 0xc},
    {"_ZN14MobileSettings8settingsE", 0x8beb38, 0x5c8, "rev__ZN14MobileSettings8settingsE", false, 0x100},
    {"g_fx", 0xa062a8, 0xa8, "rev_g_fx", false, 0xa8},
    {"_ZN10CModelInfo16ms_modelInfoPtrsE", 0xb666e0, 0x27100, "rev__ZN10CModelInfo16ms_modelInfoPtrsE", false, 0x100},
    {"_ZN12CCutsceneMgr10ms_runningE", 0xba8925, 0x1, "rev__ZN12CCutsceneMgr10ms_runningE", false, 0x1},
    {"_ZN12CCutsceneMgr21ms_cutsceneProcessingE", 0xba8926, 0x1, "rev__ZN12CCutsceneMgr21ms_cutsceneProcessingE", false, 0x1},
    {"TheCamera", 0xbba8d0, 0xdb0, "rev_TheCamera", false, 0x400},
    {"_ZN6CClock17ms_nGameClockDaysE", 0xbbbc19, 0x1, "rev__ZN6CClock17ms_nGameClockDaysE", false, 0x1},
    {"_ZN6CClock18ms_nGameClockHoursE", 0xbbbc1a, 0x1, "rev__ZN6CClock18ms_nGameClockHoursE", false, 0x1},
    {"_ZN6CClock20ms_nGameClockMinutesE", 0xbbbc1b, 0x1, "rev__ZN6CClock20ms_nGameClockMinutesE", false, 0x1},
    {"_ZN6CClock20ms_nGameClockSecondsE", 0xbbbc1c, 0x2, "rev__ZN6CClock20ms_nGameClockSecondsE", false, 0x2},
    {"_ZN5CGame8currAreaE", 0xbc2418, 0x4, "rev__ZN5CGame8currAreaE", false, 0x4},
    {"_ZN6CPools11ms_pPedPoolE", 0xbc3bb8, 0x8, "rev__ZN6CPools11ms_pPedPoolE", false, 0x8},
    {"_ZN6CPools15ms_pVehiclePoolE", 0xbc3bc0, 0x8, "rev__ZN6CPools15ms_pVehiclePoolE", false, 0x8},
    {"_ZN6CPools14ms_pObjectPoolE", 0xbc3bd0, 0x8, "rev__ZN6CPools14ms_pObjectPoolE", false, 0x8},
    {"_ZN10CTimeCycle16m_CurrentColoursE", 0xbd75c8, 0xdc, "rev__ZN10CTimeCycle16m_CurrentColoursE", false, 0x100},
    {"_ZN10CTimeCycle13m_VectorToSunE", 0xbdc2d4, 0xc0, "rev__ZN10CTimeCycle13m_VectorToSunE", false, 0xc0},
    {"_ZN6CTimer22m_snTimeInMillisecondsE", 0xbdc558, 0x4, "rev__ZN6CTimer22m_snTimeInMillisecondsE", false, 0x4},
    {"_ZN6CTimer12ms_fTimeStepE", 0xbdc580, 0x4, "rev__ZN6CTimer12ms_fTimeStepE", false, 0x4},
    {"_ZN6CTimer14m_FrameCounterE", 0xbdc590, 0x4, "rev__ZN6CTimer14m_FrameCounterE", false, 0x4},
    {"_ZN6CTimer11m_UserPauseE", 0xbdc594, 0x1, "rev__ZN6CTimer11m_UserPauseE", false, 0x1},
    {"_ZN6CTimer11m_CodePauseE", 0xbdc595, 0x1, "rev__ZN6CTimer11m_CodePauseE", false, 0x1},
    {"_ZN6CWorld11ms_aSectorsE", 0xbdcb20, 0x38400, "rev__ZN6CWorld11ms_aSectorsE", false, 0x400},
    {"_ZN6CWorld19ms_nCurrentScanCodeE", 0xc18350, 0x2, "rev__ZN6CWorld19ms_nCurrentScanCodeE", false, 0x2},
    {"HudColour", 0xc20e91, 0x40, "rev_HudColour", false, 0x40},
    {"Scene", 0xc9b370, 0x10, "rev_Scene", false, 0x10},
    {"gpCloudTex", 0xcc4cd8, 0x10, "rev_gpCloudTex", false, 0x10},
    {"gpMoonMask", 0xcc4ce8, 0x8, "rev_gpMoonMask", false, 0x8},
    {"_ZN7CClouds13CloudRotationE", 0xcc4cf0, 0x4, "rev__ZN7CClouds13CloudRotationE", false, 0x4},
    {"_ZN7CClouds18IndividualRotationE", 0xcc4cf4, 0x4, "rev__ZN7CClouds18IndividualRotationE", false, 0x4},
    {"_ZN7CClouds12ms_colourTopE", 0xcc4cf8, 0x4, "rev__ZN7CClouds12ms_colourTopE", true, 0x4},
    {"_ZN7CClouds15ms_colourBottomE", 0xcc4cfc, 0x4, "rev__ZN7CClouds15ms_colourBottomE", true, 0x4},
    {"_ZN7CClouds11ms_horizonZE", 0xcc4d00, 0x4, "rev__ZN7CClouds11ms_horizonZE", true, 0x4},
    {"_ZN7CClouds13ms_cameraRollE", 0xcc4d04, 0x4, "rev__ZN7CClouds13ms_cameraRollE", false, 0x4},
    {"_ZN7CClouds14ms_HorizonTiltE", 0xcc4d08, 0x4, "rev__ZN7CClouds14ms_HorizonTiltE", true, 0x4},
    {"_ZN7CClouds17m_fFrothIntensityE", 0xcc4d0c, 0x4, "rev__ZN7CClouds17m_fFrothIntensityE", true, 0x4},
    {"_ZN7CClouds12m_FrothCoorsE", 0xcc4d10, 0xc, "rev__ZN7CClouds12m_FrothCoorsE", true, 0xc},
    {"_ZN7CClouds25m_VolumetricCloudsUsedNumE", 0xcc4d1c, 0x4, "rev__ZN7CClouds25m_VolumetricCloudsUsedNumE", false, 0x4},
    {"_ZN7CClouds29m_fVolumetricCloudMaxDistanceE", 0xcc4d20, 0x4, "rev__ZN7CClouds29m_fVolumetricCloudMaxDistanceE", false, 0x4},
    {"_ZN7CClouds5ms_vcE", 0xcc4d28, 0x16b0, "rev__ZN7CClouds5ms_vcE", false, 0x400},
    {"_ZN7CClouds5ms_mfE", 0xcc63d8, 0x600, "rev__ZN7CClouds5ms_mfE", false, 0x400},
    {"_ZZN7CClouds22RenderBottomFromHeightEvE9WindShift", 0xcc69d8, 0x4, "rev__ZL9WindShift", true, 0x4},
    {"_ZZN7CClouds22VolumetricCloudsRenderEvE22gfVolumetricCloudFader", 0xcc69f0, 0x4, "rev__ZL22gfVolumetricCloudFader", true, 0x4},
    {"gpCoronaTexture", 0xcc6a18, 0x50, "rev_gpCoronaTexture", false, 0x50},
    {"_ZN8CCoronas10SunScreenXE", 0xcc6a68, 0x4, "rev__ZN8CCoronas10SunScreenXE", false, 0x4},
    {"_ZN8CCoronas10SunScreenYE", 0xcc6a6c, 0x4, "rev__ZN8CCoronas10SunScreenYE", false, 0x4},
    {"_ZN8CCoronas18SunBlockedByCloudsE", 0xcc6a70, 0x1, "rev__ZN8CCoronas18SunBlockedByCloudsE", false, 0x1},
    {"_ZN8CCoronas28bChangeBrightnessImmediatelyE", 0xcc6a74, 0x4, "rev__ZN8CCoronas28bChangeBrightnessImmediatelyE", false, 0x4},
    {"_ZN8CCoronas10NumCoronasE", 0xcc6a78, 0x4, "rev__ZN8CCoronas10NumCoronasE", false, 0x4},
    {"_ZN8CCoronas8aCoronasE", 0xcc6a80, 0x1400, "rev__ZN8CCoronas8aCoronasE", false, 0x400},
    {"_ZL20pLockedCharsetRaster", 0xcc7ec8, 0x8, "rev__ZL20pLockedCharsetRaster", true, 0x8},
    {"_ZN18CCustomRoadsignMgr11pCharsetTexE", 0xcc7ee0, 0x8, "rev__ZN18CCustomRoadsignMgr11pCharsetTexE", false, 0x8},
    {"_ZN5CDraw13ms_fNearClipZE", 0xcc7ef4, 0x4, "rev__ZN5CDraw13ms_fNearClipZE", false, 0x4},
    {"_ZN5CDraw12ms_fFarClipZE", 0xcc7ef8, 0x4, "rev__ZN5CDraw12ms_fFarClipZE", false, 0x4},
    {"_ZN12CPointLights9NumLightsE", 0xce9c18, 0x4, "rev__ZN12CPointLights9NumLightsE", false, 0x4},
    {"_ZN12CPointLights7aLightsE", 0xce9c20, 0x700, "rev__ZN12CPointLights7aLightsE", false, 0x400},
    {"_ZN12CPostEffects6ms_imfE", 0xcea540, 0x160, "rev__ZN12CPostEffects6ms_imfE", false, 0x160},
    {"_ZN12CPostEffects14m_bNightVisionE", 0xcea6a4, 0x1, "rev__ZN12CPostEffects14m_bNightVisionE", false, 0x1},
    {"_ZN12CPostEffects17m_bInfraredVisionE", 0xcea6b4, 0x1, "rev__ZN12CPostEffects17m_bInfraredVisionE", false, 0x1},
    {"_ZN12CPostEffects13m_bHeatHazeFXE", 0xcea6bd, 0x1, "rev__ZN12CPostEffects13m_bHeatHazeFXE", false, 0x1},
    {"_ZN12CPostEffects16m_HeatHazeFXTypeE", 0xcea6c0, 0x4, "rev__ZN12CPostEffects16m_HeatHazeFXTypeE", false, 0x4},
    {"_ZN12CPostEffects17m_bDarknessFilterE", 0xcea6d8, 0x1, "rev__ZN12CPostEffects17m_bDarknessFilterE", false, 0x1},
    {"_ZN12CPostEffects7m_bCCTVE", 0xcea6e0, 0x1, "rev__ZN12CPostEffects7m_bCCTVE", false, 0x1},
    {"_ZN12CPostEffects6m_bFogE", 0xcea6e5, 0x1, "rev__ZN12CPostEffects6m_bFogE", false, 0x1},
    {"_ZN12CPostEffects12m_bRadiosityE", 0xcea6ec, 0x1, "rev__ZN12CPostEffects12m_bRadiosityE", false, 0x1},
    {"_ZN12CPostEffects23m_bDisableAllPostEffectE", 0xcea6fa, 0x1, "rev__ZN12CPostEffects23m_bDisableAllPostEffectE", false, 0x1},
    {"_ZN12CPostEffects22m_bSavePhotoFromScriptE", 0xcea6fb, 0x1, "rev__ZN12CPostEffects22m_bSavePhotoFromScriptE", false, 0x1},
    {"_ZN12CPostEffects18pRasterFrontBufferE", 0xcea718, 0x8, "rev__ZN12CPostEffects18pRasterFrontBufferE", false, 0x8},
    {"_ZN10C3dMarkers15m_pRpClumpArrayE", 0xcfbb28, 0x38, "rev__ZN10C3dMarkers15m_pRpClumpArrayE", false, 0x38},
    {"_ZN10C3dMarkers14m_aMarkerArrayE", 0xcfbb60, 0x1700, "rev__ZN10C3dMarkers14m_aMarkerArrayE", false, 0x400},
    {"_ZN10C3dMarkers16NumActiveMarkersE", 0xcfd260, 0x4, "rev__ZN10C3dMarkers16NumActiveMarkersE", false, 0x4},
    {"_ZN10C3dMarkers12m_colDiamondE", 0xcfd264, 0x4, "rev__ZN10C3dMarkers12m_colDiamondE", false, 0x4},
    {"_ZN10C3dMarkers14m_angleDiamondE", 0xcfd268, 0x4, "rev__ZN10C3dMarkers14m_angleDiamondE", false, 0x4},
    {"_ZN10C3dMarkers17IgnoreRenderLimitE", 0xcfd26c, 0x1, "rev__ZN10C3dMarkers17IgnoreRenderLimitE", false, 0x1},
    {"_ZN10CSpecialFX14SnapShotFramesE", 0xcfe384, 0x4, "rev__ZN10CSpecialFX14SnapShotFramesE", false, 0x4},
    {"_ZN10CSpecialFX15bSnapShotActiveE", 0xcfe388, 0x1, "rev__ZN10CSpecialFX15bSnapShotActiveE", false, 0x1},
    {"_ZN10C3dMarkers16ms_user3dMarkersE", 0xcfe428, 0x8c, "rev__ZN10C3dMarkers16ms_user3dMarkersE", false, 0x8c},
    {"_ZN10C3dMarkers19m_user3dMarkerColorE", 0xcfe4b4, 0x4, "rev__ZN10C3dMarkers19m_user3dMarkerColorE", false, 0x4},
    {"_ZN10C3dMarkers18ms_directionArrowsE", 0xcfe4b8, 0xf0, "rev__ZN10C3dMarkers18ms_directionArrowsE", false, 0xf0},
    {"_ZN8CMirrors7pBufferE", 0xcfe640, 0x8, "rev__ZN8CMirrors7pBufferE", false, 0x8},
    {"_ZN8CMirrors8pZBufferE", 0xcfe648, 0x8, "rev__ZN8CMirrors8pZBufferE", false, 0x8},
    {"_ZN8CMirrors10reflBufferE", 0xcfe650, 0x10, "rev__ZN8CMirrors10reflBufferE", false, 0x10},
    {"_ZN8CMirrors7MirrorVE", 0xcfe660, 0x4, "rev__ZN8CMirrors7MirrorVE", false, 0x4},
    {"_ZN8CMirrors12MirrorNormalE", 0xcfe664, 0xc, "rev__ZN8CMirrors12MirrorNormalE", false, 0xc},
    {"_ZN8CMirrors12TypeOfMirrorE", 0xcfe670, 0x4, "rev__ZN8CMirrors12TypeOfMirrorE", false, 0x4},
    {"_ZN8CMirrors11MirrorFlagsE", 0xcfe674, 0x4, "rev__ZN8CMirrors11MirrorFlagsE", false, 0x4},
    {"_ZN8CMirrors20bRenderingReflectionE", 0xcfe678, 0x1, "rev__ZN8CMirrors20bRenderingReflectionE", false, 0x1},
    {"_ZN8CMirrors11d3dRestoredE", 0xcfe679, 0x1, "rev__ZN8CMirrors11d3dRestoredE", false, 0x1},
    {"bFudgeNow", 0xcfe67a, 0x1, "rev_bFudgeNow", false, 0x1},
    {"_ZL12MirrorVertex", 0xcfe688, 0x70, "rev__ZL12MirrorVertex", true, 0x70},
    {"TempVertexBuffer", 0xcfe6f8, 0x20000, "rev_TempVertexBuffer", false, 0x400},
    {"TempBufferRenderIndexList", 0xd1e6f8, 0x2000, "rev_TempBufferRenderIndexList", false, 0x400},
    {"TempBufferIndicesStored", 0xd206f8, 0x4, "rev_TempBufferIndicesStored", false, 0x4},
    {"TempBufferVerticesStored", 0xd206fc, 0x4, "rev_TempBufferVerticesStored", false, 0x4},
    {"_ZN8CWeather14OldWeatherTypeE", 0xd216f0, 0x2, "rev__ZN8CWeather14OldWeatherTypeE", false, 0x2},
    {"_ZN8CWeather14NewWeatherTypeE", 0xd216f2, 0x2, "rev__ZN8CWeather14NewWeatherTypeE", false, 0x2},
    {"_ZN8CWeather8WetRoadsE", 0xd21700, 0x4, "rev__ZN8CWeather8WetRoadsE", false, 0x4},
    {"_ZN8CWeather13CloudCoverageE", 0xd21704, 0x4, "rev__ZN8CWeather13CloudCoverageE", false, 0x4},
    {"_ZN8CWeather9FoggynessE", 0xd21708, 0x4, "rev__ZN8CWeather9FoggynessE", false, 0x4},
    {"_ZN8CWeather12Foggyness_SFE", 0xd2170c, 0x4, "rev__ZN8CWeather12Foggyness_SFE", false, 0x4},
    {"_ZN8CWeather14ExtraSunnynessE", 0xd21710, 0x4, "rev__ZN8CWeather14ExtraSunnynessE", false, 0x4},
    {"_ZN8CWeather14UnderWaternessE", 0xd21714, 0x4, "rev__ZN8CWeather14UnderWaternessE", false, 0x4},
    {"_ZN8CWeather10WaterDepthE", 0xd21718, 0x4, "rev__ZN8CWeather10WaterDepthE", false, 0x4},
    {"_ZN8CWeather4RainE", 0xd21720, 0x4, "rev__ZN8CWeather4RainE", false, 0x4},
    {"_ZN8CWeather4WindE", 0xd21728, 0x4, "rev__ZN8CWeather4WindE", false, 0x4},
    {"_ZN8CWeather7WindDirE", 0xd2172c, 0xc, "rev__ZN8CWeather7WindDirE", false, 0xc},
    {"_ZN8CWeather7RainbowE", 0xd21740, 0x4, "rev__ZN8CWeather7RainbowE", false, 0x4},
    {"_ZN8CWeather8HeatHazeE", 0xd21748, 0x4, "rev__ZN8CWeather8HeatHazeE", false, 0x4},
    {"_ZN8CWeather17HeatHazeFXControlE", 0xd2174c, 0x4, "rev__ZN8CWeather17HeatHazeFXControlE", false, 0x4},
    {"_ZN18CVisibilityPlugins18ms_weaponPedsForPCE", 0xd28990, 0x68, "rev__ZN18CVisibilityPlugins18ms_weaponPedsForPCE", false, 0x68},
    {"_ZN7CWeapon13ms_bTakePhotoE", 0xd2b029, 0x1, "rev__ZN7CWeapon13ms_bTakePhotoE", false, 0x1},
};
static const CalleeDesc cal5[] = {
    {"_ZN7CClouds15SetUpOneSkyPolyE7CVectorS0_S0_S0_hhhhhh", 0x6c3700},
    {"_ZN7CClouds23VolumetricClouds_CreateEP7CVector", 0x6c45ac},
    {"_ZN7CClouds16MovingFog_CreateEP7CVector", 0x6c5230},
    {"_ZN7CClouds16MovingFog_UpdateEv", 0x6c5384},
    {"_ZN8CCoronas14RegisterCoronaEyP7CEntityhhhhRK7CVectorffP9RwTexturehhhhfbfbfbb", 0x6c71d0},
    {"_ZN18CCustomRoadsignMgr21CreateRoadsignTextureEPci", 0x6c9168},
    {"_ZN18CCustomRoadsignMgr21CreateRoadsignAtomicAEffiPcS0_S0_S0_ih", 0x6c9628},
    {"_ZN12CPostEffects14HeatHazeFXInitEv", 0x6d6bc8},
    {"_ZN12CPostEffects30ImmediateModeRenderStatesStoreEv", 0x6d6ea8},
    {"_ZN12CPostEffects28ImmediateModeRenderStatesSetEv", 0x6d6f3c},
    {"_ZN12CPostEffects32ImmediateModeRenderStatesReStoreEv", 0x6d6fc0},
    {"_ZN12CPostEffects3FogEv", 0x6d7edc},
    {"_ZN12CPostEffects12ColourFilterE6RwRGBAS0_", 0x6d82c8},
    {"_ZN12CPostEffects9RadiosityEiiii", 0x6d8548},
    {"_ZN12CPostEffects7SpeedFXEf", 0x6d8b00},
    {"_ZN12CPostEffects11NightVisionE6RwRGBA", 0x6d8ec8},
    {"_ZN12CPostEffects14InfraredVisionE6RwRGBAS0_", 0x6d9068},
    {"_ZN12CPostEffects10HeatHazeFXEfb", 0x6d9284},
    {"_ZN12CPostEffects16UnderWaterRippleE6RwRGBAffiff", 0x6d9d54},
    {"_ZN12CPostEffects4CCTVEv", 0x6da0b4},
    {"_ZN12CPostEffects19SetFilterMainColourEP8RwRaster6RwRGBA", 0x6dade8},
    {"_ZN8CMirrors12CreateBufferEv", 0x6e8e6c},
    {"_ZN8CMirrors27BuildCameraMatrixForScreensEP7CMatrix", 0x6e9010},
    {"_ZN13CWaterCannons9UpdateOneEjP7CVectorS1_", 0x6f032c},
};
static const char* const sinks5[] = {
    "AddLight",
    "AllocateMatrix",
    "CMatrixAssign",
    "CMatrixDtor",
    "CObjectCtor",
    "CObjectNew",
    "CRGBACtor",
    "CVectorNormalise",
    "CWorldAdd",
    "CWorldRemove",
    "CalcScreenCoors",
    "CamNoRain",
    "CanSeeOutSideFromCurrArea",
    "ConstructReflectionList",
    "CrossProduct",
    "DefinedState",
    "FindPlayerCoors",
    "FindPlayerPed",
    "FindPlayerSpeed",
    "FindPlayerVehicle",
    "FlushSpriteBuffer",
    "Get2dEffect",
    "GetBonePosition",
    "GetFxQuality",
    "GetLightingFromCol",
    "GetPad",
    "GetSpeed",
    "GetTaskJetPack",
    "GetTaskSwim",
    "ImmediateModeRenderStatesReStore",
    "ImmediateModeRenderStatesSet",
    "ImmediateModeRenderStatesStore",
    "InitSpriteBuffer",
    "Initialise",
    "IsSphereVisible",
    "JPegCompressScreenToFile",
    "LaRiotsActiveHere",
    "MatrixMulVector",
    "Multiply3x3",
    "Multiply3x3_2dcf70",
    "PlayerNoRain",
    "ProcessLineOfSight",
    "RegisterReference",
    "RemoveAndAdd",
    "Render",
    "RenderBufferedOneXLUSprite",
    "RenderOneXLUSprite",
    "RenderOutGeometryBuffer",
    "RenderScene",
    "RenderWeaponPedsForPC",
    "Render_b22226",
    "RestoreCameraAfterMirror",
    "Resume",
    "RpAtomicDestroy",
    "RpAtomicSetFrame",
    "RpMaterialCreate",
    "RpMaterialSetTexture",
    "RpMorphTargetCalcBoundingSphere",
    "RsCameraBeginUpdate",
    "RwCameraClear",
    "RwCameraEndUpdate",
    "RwFrameCreate",
    "RwFrameGetLTM",
    "RwFrameSetIdentity",
    "RwIm2DGetNearScreenZ",
    "RwIm2DRenderIndexedPrimitive",
    "RwIm2DRenderIndexedPrimitive_90655f",
    "RwIm2DRenderPrimitive",
    "RwIm3DEnd",
    "RwIm3DRenderIndexedPrimitive",
    "RwIm3DRenderPrimitive",
    "RwIm3DTransform",
    "RwRasterCreate",
    "RwRasterDestroy",
    "RwRasterLock",
    "RwRasterPopContext",
    "RwRasterPushContext",
    "RwRasterRenderFast",
    "RwRasterUnlock",
    "RwRenderStateGet",
    "RwRenderStateSet",
    "RwTextureCreate",
    "RwTextureDestroy",
    "RwTextureSetName",
    "SetCameraUpForMirror",
    "SetDir",
    "SetDirMyDocuments",
    "SetRotateZOnly",
    "SetTranslateOnly",
    "StackChkFail",
    "Suspend",
    "TransformPoint",
    "UpdateMatrix",
    "UpdateRwFrame",
    "UpdateRwMatrix",
    "UpdateRwMatrix_bfd5d1",
    "__cxa_guard_acquire",
    "__cxa_guard_release",
    "atan2f",
    "cosf",
    "emu_SetAltBlurAmt",
    "emu_SetAltRTContrast",
    "emu_SetAltRTGrading",
    "emu_SetCameraPosition",
    "emu_SetRenderingSphere",
    "fclose",
    "fopen",
    "memset",
    "rand",
    "sinf",
    "sprintf",
    "strncpy",
};
static const char* const cbIpl[] = {"_Z18SetIfIplIsRequiredRK9CVector2DPv", "_Z26SetIfInteriorIplIsRequiredRK9CVector2DPv", "_Z27SetIfIplIsRequiredReducedBBRK9CVector2DPv"};

int globIdx(const char* name) {
    for (int i = 0; i < g_nGlob; ++i)
        if (std::strcmp(g_gdesc[i].name, name) == 0) return i;
    return -1;
}
void gPtr(const char* n, size_t off, int target) {
    int i = globIdx(n); if (i >= 0 && off + 8 <= g_gdesc[i].size) globPtr(g_side, i, off, target);
}
void gRawPtr(const char* n, size_t off, void* p) {
    int i = globIdx(n); if (i >= 0 && off + 8 <= g_gdesc[i].size) gAt<void*>(g_side, i, off) = p;
}
void gI32(const char* n, size_t off, int32_t v) {
    int i = globIdx(n); if (i >= 0 && off + 4 <= g_gdesc[i].size) globI32(g_side, i, off, v);
}
void gF32(const char* n, size_t off, float v) {
    int i = globIdx(n); if (i >= 0 && off + 4 <= g_gdesc[i].size) globF32(g_side, i, off, v);
}
void gU8(const char* n, size_t off, uint8_t v) {
    int i = globIdx(n); if (i >= 0 && off < g_gdesc[i].size) globU8(g_side, i, off, v);
}
void gVec(const char* n, size_t off, Vec v) {
    int i = globIdx(n); if (i >= 0 && off + 12 <= g_gdesc[i].size) std::memcpy(glob(g_side,i)+off,&v,12);
}
void seedPresetsB4(int variant) {
    const int rands[8] = {0x8042,0x4022,0xC063,0x2011,0xA055,0x6033,0xE077,0x1009};
    for (int i=0;i<kNumSinks;++i) for(int j=0;j<8;++j){
        g_pre.retTag[i][j]=12; g_pre.retInt[i][j]=2; g_pre.retFloat[i][j]=0.5f; g_pre.retBool[i][j]=1; g_pre.retVec[i][j]={1.0f,2.0f,3.0f};
    }
    auto tag=[&](const char*n,int t){int i=sinkIdx(n); if(i>=0) for(int j=0;j<8;++j)g_pre.retTag[i][j]=t;};
    auto iv=[&](const char*n,int v){int i=sinkIdx(n); if(i>=0) for(int j=0;j<8;++j)g_pre.retInt[i][j]=v;};
    auto bv=[&](const char*n,int v){int i=sinkIdx(n); if(i>=0) for(int j=0;j<8;++j)g_pre.retBool[i][j]=v;};
    auto fv=[&](const char*n,float v){int i=sinkIdx(n); if(i>=0) for(int j=0;j<8;++j)g_pre.retFloat[i][j]=v;};
    for(int j=0;j<8;++j) setPreInt("rand",j,rands[j]);
    tag("GetFurniture",5); tag("PlaceFurnitureSink",8); tag("PlaceObjectSink",8); tag("PlaceOnWallSink",8); tag("PlaceInCornerSink",8);
    tag("AllocateMatrix",15); tag("GetColModel",16); tag("FindPlayerPed",17); tag("FindPlayerVehicle",17); tag("FindPlayerWanted",17);
    tag("AddPed",9); tag("CTaskOpNew",10); tag("CObjectNew",7); tag("CBuildingNew",7); tag("ListRemoveHead",6);
    tag("malloc",20); tag("fopen",20); tag("LoadObjectInstance",7); tag("GetShadowCamera",21); tag("Get2dEffect",18);
    iv("GetNumEmptyTiles",7); iv("GetTileStatus",7); iv("ListGetNumItems",3); iv("GetAnimationBlockIndex",2);
    iv("CdStreamGetStatus", variant?0:255); iv("CdStreamGetLastPosn",100); iv("CdStreamRead",1); iv("CdStreamOpen",111);
    iv("CountMembers",2); iv("GetMember",7); iv("PickPedMIToStreamInForCurrentZone",7); iv("PickARandomGroupOfOtherPeds",0);
    iv("ChooseCarModelToLoad",400); iv("FindTxdSlot",3); iv("GetNumRefsToAnimBlock",0); iv("GetScreenFadeStatus",0);
    iv("RwStreamReadChunkHeaderInfo",1); iv("GetFxQuality",2); iv("NumOfHelisRequired",0);
    bv("FindEmptyTiles",1); bv("HasStealDataSetup",1); bv("IsPointerValid",1); bv("PedIsAlive",1); bv("AreNodesLoaded",1);
    bv("EntityIsVisible",variant?1:0); bv("IsPedAppropriate",variant?1:0); bv("isCacheLoading",variant?1:0);
    bv("FindItem",1); bv("FinishLoadClumpFile",1); bv("FinishLoadTxd",1); bv("LoadCol",1); bv("TestSphereTriangle",1);
    bv("IsSphereVisible",1); bv("CanSeeOutSideFromCurrArea",1); bv("GetIsOnScreen",0); bv("IsPlayer",0);
    bv("CanBeDeleted",1); bv("CanBeDeletedEvenInVehicle",1); bv("AreSwatRequired",0); bv("AreFbiRequired",0); bv("AreArmyRequired",0);
    bv("__cxa_guard_acquire",1); bv("GetWaterLevelNoWaves",1); bv("ProcessLineOfSight",variant?1:0);
    fv("FindGroundZFor3DCoord",25.0f); fv("CalculateGroundHeight",25.0f); fv("RwIm2DGetNearScreenZ",0.5f);
    fv("GetLightingFromCol",0.5f); fv("GetSpeed",1.0f);
    if (variant) { tag("PlaceFurnitureSink",-1); tag("PlaceObjectSink",-1); }
}
void seedFabGeneric(int side) {
    for (int i=0;i<kNumFab;++i){
        fabVec(side,i,8,{10.0f,20.0f,30.0f});
        fabPtr(side,i,0x18,15);
        fabI32(side,i,0x28,1);
        fAt<int16_t>(side,i,0x32)=7;
        fabU8(side,i,0x4B,0); fabU8(side,i,0x5A,2);
        fabVec(side,i,0x68,{1.0f,0.0f,0.0f});
        // matrix identitas di +0x30 dan translasi +0x60
        fabF32(side,i,0x30,1.0f); fabF32(side,i,0x44,1.0f); fabF32(side,i,i==15?0x28:0x58,1.0f);
        fabVec(side,i,0x60,{10.0f,20.0f,30.0f});
    }
    // fab15 matrix murni
    std::memset(fab(side,15),0,0x80); fAt<void*>(side,15,0)=g_vt;
    fabF32(side,15,0,1.0f); fabF32(side,15,0x14,1.0f); fabF32(side,15,0x28,1.0f);
    fabVec(side,15,0x30,{10.0f,20.0f,30.0f});
    // fab13 modelInfo, fab16 colModel, fab11 colData, fab12 verts, fab17 tris, fab14 planes
    fAt<int16_t>(side,13,0x22)=0; fAt<int16_t>(side,13,0x24)=1; fAt<uint16_t>(side,13,0x2C)=0x2000;
    fabPtr(side,13,0x30,16); fabF32(side,13,0x38,10.0f); fabI32(side,13,0x54,5);
    fabVec(side,16,0,{-2.0f,-3.0f,-1.0f}); fabVec(side,16,0xC,{2.0f,3.0f,1.0f}); fabF32(side,16,0x24,5.0f); fabPtr(side,16,0x30,11);
    fAt<int16_t>(side,11,4)=2; fabPtr(side,11,0x20,12); fabPtr(side,11,0x28,17); fabPtr(side,11,0x30,14);
    fabVec(side,12,0,{0.0f,0.0f,0.0f}); fabVec(side,12,12,{4.0f,0.0f,0.0f}); fabVec(side,12,24,{0.0f,4.0f,1.0f}); fabVec(side,12,36,{4.0f,4.0f,1.0f});
    const int tri[2][4]={{0,1,2,1},{1,3,2,2}};
    for(int t=0;t<2;++t){fabI32(side,17,t*0x10,tri[t][0]);fabI32(side,17,t*0x10+4,tri[t][1]);fabI32(side,17,t*0x10+8,tri[t][2]);fabU8(side,17,t*0x10+0xC,(uint8_t)tri[t][3]);fabU8(side,17,t*0x10+0xD,200);fabVec(side,14,t*0x14,{0.0f,0.0f,1.0f});}
    // fab3 pos, fab2 sector list head/node, fab4 node, fab5 entity, fab6 texture/frame, fab7 entity hasil, fab8 entity, fab9 def/zone, fab10 pool, fab19 buffer/string, fab20 array, fab21 rt/camera, fab22 lighting byte
    fabVec(side,3,0,{10.0f,20.0f,30.0f});
    fabPtr(side,2,0,5); fabPtr(side,2,8,4); fabPtr(side,4,0,8); fabPtr(side,4,8,-1);
    for(int e:{5,8}){fabVec(side,e,8,{10.0f,20.0f,30.0f});fabPtr(side,e,0x18,15);fabI32(side,e,0x28,0);fAt<int16_t>(side,e,0x32)=7;fabU8(side,e,0x5A,1);}
    fabPtr(side,6,8,6); fabPtr(side,6,0x30,12); fabPtr(side,12,0x28,17); fabPtr(side,17,0,18); fabPtr(side,18,8,6);
    fabI32(side,7,0x28,0x82); fAt<int16_t>(side,7,0x32)=7; fAt<int64_t>(side,7,0x50)=-1; fabU8(side,7,0x5A,1);
    fabPtr(side,10,0,11); fabPtr(side,10,8,12); fabI32(side,10,0x10,256); fabI32(side,10,0x14,-1);
    fabPtr(side,21,0,6); fabF32(side,21,0x4C,4.0f); fabF32(side,21,0x90,2.0f); fabPtr(side,6,0x20,15);
    fab(side,22)[0]=200;
    std::strcpy((char*)fab(side,19),"inst\n123, model, 0, 10.0, 20.0, 30.0, 0.0, 0.0, 0.0, 1.0, -1\nend\n");
}
void seedCommonGlobals(int variant) {
    int mi=globIdx("_ZN10CModelInfo16ms_modelInfoPtrsE");
    // batch47: 20000 entri (model 1000 ter-seed status
    // loaded dulu menunjuk mi null di batas 1000).
    if(mi>=0) for(int i=0;i<20000;++i) globPtr(g_side,mi,i*8,13);
    gVec("TheCamera",8,{10.0f,20.0f,30.0f}); gPtr("TheCamera",0x18,15); gF32("TheCamera",0xF4,1.0f);
    gVec("TheCamera",0xE0,{0.0f,1.0f,0.0f}); gPtr("TheCamera",0x930,21); gF32("TheCamera",0x980,0.0f); gF32("TheCamera",0x984,1.0f);
    gI32("_ZN6CTimer22m_snTimeInMillisecondsE",0,100000); gI32("_ZN6CTimer14m_FrameCounterE",0,variant?101:100);
    gF32("_ZN6CTimer12ms_fTimeStepE",0,1.0f); gI32("_ZN5CGame8currAreaE",0,0);
    int sc=globIdx("_ZN6CWorld19ms_nCurrentScanCodeE"); if(sc>=0)*reinterpret_cast<uint16_t*>(glob(g_side,sc))=9;
    gI32("_ZN14MobileSettings8settingsE",0xD8,variant?1:2);
    int col=globIdx("_ZN10CTimeCycle16m_CurrentColoursE");
    if(col>=0){*reinterpret_cast<uint16_t*>(glob(g_side,col)+0x48)=128;*reinterpret_cast<uint16_t*>(glob(g_side,col)+0x4C)=90;}
}
void seedInfoB4(int model,int status,int flags,int cdSize,int next,int prev){
    int gi=globIdx("_ZN10CStreaming16ms_aInfoForModelE"); if(gi<0)return;
    unsigned char* info=glob(g_side,gi)+model*0x14;
    *reinterpret_cast<int16_t*>(info)=(int16_t)next;*reinterpret_cast<int16_t*>(info+2)=(int16_t)prev;
    *reinterpret_cast<int16_t*>(info+4)=-1;info[6]=(uint8_t)flags;info[7]=0;
    *reinterpret_cast<uint32_t*>(info+8)=100;*reinterpret_cast<uint32_t*>(info+0xC)=(uint32_t)cdSize;info[0x10]=(uint8_t)status;
}
void seedStreamGlobals(int variant){
    gI32("_ZN10CStreaming18ms_memoryAvailableE",0,25600000); gI32("_ZN10CStreaming24desiredNumVehiclesLoadedE",0,12);
    gU8("_ZL29bLoadVehiclesWhenLoadingScene",0,1);
    int info=globIdx("_ZN10CStreaming16ms_aInfoForModelE");
    // batch47: inisialisasi SELURUH array info seperti
    // seed wave23 yang pass (next/prev/nextModelOnCd=-1,
    // cdPosn=i*10, cdSize=1, status=0). Nol sisa seedAll
    // = next=0/nextModelOnCd=0 untuk entri tak ter-seed:
    // rantai model-on-CD dan scan list berjalan ke
    // model 0 berulang. Seed khusus di bawah menimpa.
    if(info>=0)for(int i=0;i<26316;++i){unsigned char* e=glob(g_side,info)+i*0x14;
      *reinterpret_cast<int16_t*>(e)=-1;*reinterpret_cast<int16_t*>(e+2)=-1;
      *reinterpret_cast<int16_t*>(e+4)=-1;*reinterpret_cast<uint32_t*>(e+8)=(uint32_t)(i*10);
      *reinterpret_cast<uint32_t*>(e+0xC)=1;e[0x10]=0;}
    // batch46: sentinel list adalah 4 entri terakhir array
    // (26312..26315 dari 26316, sama seperti seed wave23),
    // BUKAN model 0..3. Seed lama menjadikan model 0/1
    // sentinel loaded dan 2/3 sentinel requested sambil
    // berbagi node 7: rantai requested 2->7->1 tidak pernah
    // mencapai end=3, lanjut ke next=-1 (info[-1]) ->
    // RemoveModel(-1)/deref sebelum array, crash semua
    // case streaming yang berjalan di list. Kini loaded:
    // 26312->7->26313 (varian: 7 requested), requested:
    // 26314->2->26315; model 0/1/3 node biasa di luar list.
    if(info>=0){gRawPtr("_ZN14CStreamingInfo13ms_pArrayBaseE",0,glob(g_side,info));
      gRawPtr("_ZN10CStreaming19ms_pStartLoadedListE",0,glob(g_side,info)+26312*0x14);
      gRawPtr("_ZN10CStreaming17ms_pEndLoadedListE",0,glob(g_side,info)+26313*0x14);
      gRawPtr("_ZN10CStreaming22ms_pStartRequestedListE",0,glob(g_side,info)+26314*0x14);
      gRawPtr("_ZN10CStreaming20ms_pEndRequestedListE",0,glob(g_side,info)+26315*0x14);}
    seedInfoB4(26312,0,0,0,variant?26313:7,-1);
    seedInfoB4(26313,0,0,0,-1,variant?26312:7);
    seedInfoB4(26314,0,0,0,variant?7:2,-1);
    seedInfoB4(26315,0,0,0,-1,2);
    seedInfoB4(0,1,2,3,-1,-1); seedInfoB4(1,1,2,3,-1,-1);
    seedInfoB4(2,2,2,3,26315,variant?7:26314); seedInfoB4(3,0,0,0,-1,-1);
    const int models[]={7,123,290,400,1000,20001,25001,25256,25512,25576,26231};
    for(int m:models)seedInfoB4(m,1,2,3,-1,-1);
    if(variant)seedInfoB4(7,2,18,3,2,26314);
    else seedInfoB4(7,1,2,3,26313,26312);
    seedInfoB4(20001,1,18,3,-1,-1);
    gI32("_ZN10CStreaming21ms_numModelsRequestedE",0,1); gI32("_ZN10CStreaming13ms_memoryUsedE",0,100000);
    gI32("_ZN10CStreaming16ms_numPedsLoadedE",0,3); gI32("_ZN10CStreaming22ms_numPriorityRequestsE",0,1);
    gI32("_ZN10CStreaming15ms_channelErrorE",0,-1); gI32("_ZN10CStreaming17ms_bIsInitialisedE",0,1);
    int ch=globIdx("_ZN10CStreaming10ms_channelE");
    if(ch>=0)for(int c=0;c<2;++c){unsigned char* p=glob(g_side,ch)+c*0x98;for(int i=0;i<16;++i)*reinterpret_cast<int32_t*>(p+i*4)=-1;*reinterpret_cast<int32_t*>(p)=7;*reinterpret_cast<int32_t*>(p+0x80)=variant?1:0;*reinterpret_cast<int32_t*>(p+0x84)=-600;*reinterpret_cast<int32_t*>(p+0x8C)=3;}
    gI32("_ZN10CStreaming22ms_streamingBufferSizeE",0,16); gPtr("_ZN10CStreaming19ms_pStreamingBufferE",0,19); gPtr("_ZN10CStreaming19ms_pStreamingBufferE",8,20);
    int files=globIdx("_ZN10CStreaming8ms_filesE");
    if(files>=0){std::strcpy((char*)glob(g_side,files),"TEXDB\\GTA3.IMG");*reinterpret_cast<int32_t*>(glob(g_side,files)+0x2C)=111;}
    gI32("_ZL15gGta3ImageIndex",0,0); gPtr("_ZN9CPopCycle15m_pCurrZoneInfoE",0,19);
    // batch47: pointer global yang selama ini nol.
    // renderQueue: FlushChannels deref *renderQueue
    // tanpa cek null (queue di fab18: byte 0x3E8=1
    // melewati Process sink, ptr 0x400/0x418/0x420 ke
    // fab20 agar cek flush 0x418+0x400>0x400 false).
    gPtr("renderQueue",0,18);
    fab(g_side,18)[0x3E8]=1; fab(g_side,18)[0x3E9]=0;
    fAt<void*>(g_side,18,0x400)=fab(g_side,20)+0x2000;
    fAt<void*>(g_side,18,0x418)=fab(g_side,20);
    fAt<void*>(g_side,18,0x420)=fab(g_side,20);
    fabI32(g_side,18,0x428,0);
    // ms_rwObjectInstances: sentinel + store 16 link di
    // fab18+0x800 (AddEntity/RenderEntity/DeleteRwObjects
    // berjalan di list ini; nol = GetFirstFreeLink
    // membaca next null sebagai link).
    {int inst=globIdx("_ZN10CStreaming20ms_rwObjectInstancesE");
     if(inst>=0){unsigned char* b=glob(g_side,inst);
       unsigned char* store=fab(g_side,18)+0x800;
       auto put=[&](unsigned char* q,size_t off,void* v){*reinterpret_cast<void**>(q+off)=v;};
       put(b,0x10,b+0x18); put(b+0x18,0x08,b);
       put(b+0x30,0x10,store); put(store,0x08,b+0x30);
       for(int i=0;i<16;++i){unsigned char* l=store+i*0x18;
         put(l,0,nullptr);
         put(l,0x10,i<15?(void*)(store+(i+1)*0x18):(void*)(b+0x48));
         if(i>0)put(l,0x08,store+(i-1)*0x18);}
       put(b+0x48,0x08,store+15*0x18); put(b,0x60,store);}}
    // vehiclesLoaded/pedsLoaded: nol = model 0 termuat
    // 23x/8x; isi -1 + ped contoh, numPedsLoaded=3 di
    // atas tetap (7,123,290).
    {int vl=globIdx("_ZN10CStreaming17ms_vehiclesLoadedE");
     if(vl>=0)for(int i=0;i<23;++i)*reinterpret_cast<int16_t*>(glob(g_side,vl)+i*2)=-1;
     int pl=globIdx("_ZN10CStreaming13ms_pedsLoadedE");
     if(pl>=0){const int peds[8]={7,123,290,-1,-1,-1,-1,-1};
       for(int i=0;i<8;++i)*reinterpret_cast<int32_t*>(glob(g_side,pl)+i*4)=peds[i];}}
    // Image offsets/sizes + files lsn semua slot +
    // channel bufferOffset (nol semua sebelumnya).
    for(int i=0;i<6;++i){gI32("_ZN10CStreaming15ms_imageOffsetsE",i*4,i*100000);
      gI32("_ZN10CStreaming13ms_imageSizesE",i*4,100000);}
    gI32("_ZN10CStreaming12ms_imageSizeE",0,100000);
    if(files>=0)for(int i=0;i<8;++i)*reinterpret_cast<int32_t*>(glob(g_side,files)+i*0x30+0x2C)=111*(i+1);
    if(ch>=0)for(int c=0;c<2;++c){unsigned char* q=glob(g_side,ch)+c*0x98;
      for(int i=0;i<16;++i)*reinterpret_cast<int32_t*>(q+0x40+i*4)=i*2048;}
}

void seedInteriorB4(int variant){
    int im=globIdx("g_interiorMan"); if(im>=0){glob(g_side,im)[0x533A]=1;for(int i=0;i<16;++i)glob(g_side,im)[0x5310+i]=1;}
    // interior fab1 box fab2
    fabPtr(g_side,1,0x28,2); fabU8(g_side,2,0,1); fabU8(g_side,2,2,variant?10:14); fabU8(g_side,2,3,variant?9:12); fab(g_side,2)[5]=3;
    for(int i=0;i<3;++i){fab(g_side,2)[6+i*2]=(uint8_t)-1;fab(g_side,2)[7+i*2]=2;}
    // furniture fab5/fab12
    for(int f:{5,12}){fAt<uint16_t>(g_side,f,0x10)=123;fAt<int16_t>(g_side,f,0x12)=7;fabU8(g_side,f,0x14,2);fabU8(g_side,f,0x15,1);}
    // group: fab1 juga group (field tumpang tindih interior box tidak dipakai SetupPeds/Update selain interiors)
    fabPtr(g_side,1,0x10,3); fab(g_side,1)[0x18]=3; fab(g_side,1)[0x19]=1; fab(g_side,1)[0x1A]=1; fab(g_side,1)[0x1B]=variant?1:2;
    fabPtr(g_side,1,0x20,2); fabPtr(g_side,1,0x28,4); fabPtr(g_side,1,0x60,19); fabU8(g_side,1,0x68,1); fab(g_side,1)[0x6A]=2;
    fabPtr(g_side,1,0x70,9); fabPtr(g_side,1,0x78,17); fabU8(g_side,1,0x170,1); fabU8(g_side,1,0x171,0);
    for(int in:{2,4}){fabPtr(g_side,in,0x28,5);fabU8(g_side,5,2,14);fabU8(g_side,5,3,12);fab(g_side,in)[0x434]=4;
      for(int i=0;i<4;++i)fabVec(g_side,in,0x438+i*0x10+4,{10.0f+i,20.0f+i,30.0f});
      for(int i=0;i<8;++i)fabVec(g_side,in,0x538+i*0x10+4,{11.0f+i,21.0f+i,30.0f});}
    fabPtr(g_side,9,0x538,14); fabPtr(g_side,17,0x538,14);
    int ab=globIdx("_ZN12CAnimManager14ms_aAnimBlocksE"); if(ab>=0)for(int i=0;i<8;++i)glob(g_side,ab)[i*0x20+0x10]=variant?0:1;
}
void seedIplB4(int variant){
    // pool fab10 objects fab23 (0x4000), byteMap fab12
    fabPtr(g_side,10,0,23); fabPtr(g_side,10,8,12); fabI32(g_side,10,0x10,256); fabI32(g_side,10,0x14,3);
    for(int i=0;i<256;++i)fab(g_side,12)[i]=0x80;
    auto def=[&](int slot,const char*name,float l,float t,float r,float b,int loaded,int required){
      unsigned char* d=fab(g_side,23)+slot*0x34; float bb[4]={l,t,r,b}; std::memcpy(d,bb,16);
      std::strncpy((char*)d+0x10,name,17); *reinterpret_cast<int16_t*>(d+0x22)=0; *reinterpret_cast<int16_t*>(d+0x24)=0;
      *reinterpret_cast<int16_t*>(d+0x26)=-1; *reinterpret_cast<int16_t*>(d+0x28)=-1; *reinterpret_cast<int16_t*>(d+0x2A)=-1;
      d[0x2C]=0; d[0x2D]=(uint8_t)loaded; d[0x2E]=(uint8_t)required; d[0x2F]=0; d[0x30]=0; d[0x31]=0; fab(g_side,12)[slot]=0;};
    def(0,"generic",-3000,3000,3000,-3000,1,0);
    def(1,"lae2_stream",100,100,-100,-100,0,1);
    def(2,"gen_int1_stream",-100,100,100,-100,variant?1:0,1);
    def(3,"lae2",-100,100,100,-100,1,0);
    std::memcpy(fab(g_side,9),fab(g_side,23)+0x34,0x34);
    gPtr("_ZN9CIplStore8ms_pPoolE",0,10); gPtr("_ZN9CIplStore12ms_pQuadTreeE",0,21);
    seedInfoB4(25256,0,2,3,-1,-1); seedInfoB4(25257,0,2,3,-1,-1);
}
void seedShadowB4(int variant){
    int stored=globIdx("_ZN8CShadows25ShadowsStoredToBeRenderedE"); if(stored>=0)*reinterpret_cast<uint16_t*>(glob(g_side,stored))=2;
    int as=globIdx("_ZN8CShadows15asShadowsStoredE");
    if(as>=0)for(int i=0;i<2;++i){unsigned char*s=glob(g_side,as)+i*0x40;Vec p{10.0f,20.0f,30.0f};std::memcpy(s,&p,12);*reinterpret_cast<float*>(s+0xC)=2;*reinterpret_cast<float*>(s+0x14)=2;*reinterpret_cast<float*>(s+0x1C)=10;*reinterpret_cast<void**>(s+0x28)=fab(g_side,6);*reinterpret_cast<void**>(s+0x30)=variant?fab(g_side,21):nullptr;*reinterpret_cast<int16_t*>(s+0x38)=200;s[0x3A]=1;s[0x3E]=0;}
    int poly=globIdx("_ZN8CShadows12aPolyBunchesE");
    if(poly>=0){for(int i=0;i<8;++i){unsigned char*b=glob(g_side,poly)+i*0x70;*reinterpret_cast<void**>(b+0x58)=i<7?glob(g_side,poly)+(i+1)*0x70:nullptr;*reinterpret_cast<int16_t*>(b+0x60)=4;for(int k=0;k<4;++k){Vec p{10.0f+k,20.0f+k,30.0f};std::memcpy(b+k*12,&p,12);b[0x62+k]=100;b[0x69+k]=100;}}
      gRawPtr("_ZN8CShadows15pEmptyBunchListE",0,glob(g_side,poly));}
    int st=globIdx("_ZN8CShadows14aStaticShadowsE");
    if(st>=0)for(int i=0;i<2;++i){unsigned char*s=glob(g_side,st)+i*0x50;*reinterpret_cast<uint64_t*>(s)=42+i;*reinterpret_cast<void**>(s+8)=poly>=0?glob(g_side,poly):nullptr;Vec p{10.0f,20.0f,30.0f};std::memcpy(s+0x14,&p,12);*reinterpret_cast<float*>(s+0x20)=2;*reinterpret_cast<float*>(s+0x28)=2;*reinterpret_cast<void**>(s+0x38)=fab(g_side,6);*reinterpret_cast<int16_t*>(s+0x40)=200;s[0x42]=1;s[0x49]=200;}
    int idx=globIdx("_ZL15ShadowIndexList"); if(idx>=0){const uint16_t v[24]={0,2,1,0,3,2,0,4,3,0,5,4,0,6,5,0,7,6,0,8,7,0,9,8};std::memcpy(glob(g_side,idx),v,sizeof v);}
    for(const char*n:{"gpShadowCarTex","gpShadowPedTex","gpShadowHeliTex","gpShadowBikeTex","gpShadowBaronTex","gpShadowExplosionTex","gpShadowHeadLightsTex","gpShadowHeadLightsTex2","gpBloodPoolTex","gpHandManTex","gpCrackedGlassTex","gpPostShadowTex"})gPtr(n,0,6);
    gF32("MAX_DISTANCE_PED_SHADOWS",0,32.0f); gF32("MAX_DISTANCE_PED_SHADOWS_SQR",0,1024.0f);
    gVec("_ZN10CTimeCycle13m_VectorToSunE",0,{0.0f,0.0f,1.0f}); gF32("_ZN10CTimeCycle14m_fShadowSideXE",0,1.0f); gF32("_ZN10CTimeCycle14m_fShadowSideYE",0,0.0f);
    gF32("_ZN25CCustomBuildingDNPipeline17m_fDNBalanceParamE",0,0.5f); gF32("_ZN8CWeather9FoggynessE",0,0.25f);
    // sector sekitar (10,20): node fab2
    int sec=globIdx("_ZN6CWorld11ms_aSectorsE");
    if(sec>=0){for(int y=58;y<64;++y)for(int x=58;x<64;++x)*reinterpret_cast<void**>(glob(g_side,sec)+(y*120+x)*16)=fab(g_side,2);}
    fabPtr(g_side,20,0,-1);
}
void seedMarkerB4(int variant){
    int user=globIdx("_ZN10C3dMarkers16ms_user3dMarkersE");
    if(user>=0){unsigned char*m=glob(g_side,user);Vec p{10.0f,20.0f,30.0f};std::memcpy(m,&p,12);m[0x10]=1;}
    int arrow=globIdx("_ZN10C3dMarkers18ms_directionArrowsE");
    if(arrow>=0){unsigned char*m=glob(g_side,arrow);Vec p{10.0f,20.0f,30.0f};std::memcpy(m,&p,12);*reinterpret_cast<float*>(m+0xC)=2;Vec n{0,0,1};std::memcpy(m+0x10,&n,12);m[0x28]=1;}
    int clumps=globIdx("_ZN10C3dMarkers15m_pRpClumpArrayE"); if(clumps>=0)for(int i=0;i<7;++i)globPtr(g_side,clumps,i*8,6);
    int markers=globIdx("_ZN10C3dMarkers14m_aMarkerArrayE");
    if(markers>=0)for(int i=0;i<4;++i){unsigned char*m=glob(g_side,markers)+i*0x68;*reinterpret_cast<uint64_t*>(m)=42+i;*reinterpret_cast<void**>(m+8)=fab(g_side,6);*reinterpret_cast<uint32_t*>(m+0x60)=0x101;}
    gI32("_ZN10C3dMarkers16NumActiveMarkersE",0,1); gF32("_ZN10C3dMarkers14m_angleDiamondE",0,45.0f);
    gF32("_ZN5CDraw13ms_fNearClipZE",0,0.1f); gF32("_ZN5CDraw12ms_fFarClipZE",0,1000.0f);
    gU8("_ZN10CSpecialFX9bVideoCamE",0,variant?1:0); gU8("_ZN10CSpecialFX15bSnapShotActiveE",0,0);
}
void seedMiscB4(int variant){
    gPtr("_ZN8CMirrors7pBufferE",0,6); gPtr("_ZN8CMirrors8pZBufferE",0,6); gPtr("_ZN8CMirrors10reflBufferE",0,6); gPtr("_ZN8CMirrors10reflBufferE",8,6);
    gF32("_ZN8CMirrors7MirrorVE",0,0.5f); gVec("_ZN8CMirrors12MirrorNormalE",0,{0,1,0}); gI32("_ZN8CMirrors12TypeOfMirrorE",0,variant?2:1); gI32("_ZN8CMirrors11MirrorFlagsE",0,1);
    gPtr("Scene",0,6); gPtr("Scene",8,6); gPtr("g_fx",0,6);
    gF32("_ZN7CClouds13CloudRotationE",0,0.5f); gF32("_ZN7CClouds11ms_horizonZE",0,0.0f); gF32("_ZN7CClouds25m_fVolumetricCloudDensityE",0,1.0f);
    gI32("_ZN7CClouds25m_VolumetricCloudsUsedNumE",0,1); gU8("_ZN7CClouds30m_bVolumetricCloudHeightSwitchE",0,1);
    gF32("_ZN7CClouds29m_fVolumetricCloudMaxDistanceE",0,100.0f); gF32("_ZN7CClouds32m_fVolumetricCloudWindMoveFactorE",0,0.1f);
    int vc=globIdx("_ZN7CClouds5ms_vcE"); if(vc>=0){glob(g_side,vc)[0]=1;*reinterpret_cast<float*>(glob(g_side,vc)+4)=10;*reinterpret_cast<float*>(glob(g_side,vc)+8)=20;*reinterpret_cast<float*>(glob(g_side,vc)+12)=30;}
    int mf=globIdx("_ZN7CClouds5ms_mfE"); if(mf>=0){glob(g_side,mf)[0]=1;*reinterpret_cast<float*>(glob(g_side,mf)+4)=10;*reinterpret_cast<float*>(glob(g_side,mf)+8)=20;*reinterpret_cast<float*>(glob(g_side,mf)+12)=30;}
    gPtr("gpCloudTex",0,6); gPtr("gpCloudTex",8,6); gPtr("gpMoonMask",0,6); gPtr("gpCoronaTexture",0,6);
    gF32("_ZN8CWeather4WindE",0,0.5f); gF32("_ZN8CWeather9FoggynessE",0,0.5f); gF32("_ZN8CWeather12Foggyness_SFE",0,0.5f); gF32("_ZN8CWeather13CloudCoverageE",0,0.5f);
    gF32("_ZN8CCoronas10LightsMultE",0,1.0f); gF32("_ZN8CCoronas10ScreenMultE",0,1.0f); gI32("_ZN8CCoronas8MoonSizeE",0,3); gI32("_ZN8CCoronas10NumCoronasE",0,1);
    int ac=globIdx("_ZN8CCoronas8aCoronasE"); if(ac>=0){unsigned char*c=glob(g_side,ac);*reinterpret_cast<uint64_t*>(c)=42;Vec p{10,20,30};std::memcpy(c+8,&p,12);*reinterpret_cast<float*>(c+0x14)=5;c[0x20]=255;c[0x21]=255;c[0x22]=255;c[0x23]=255;}
    gU8("_ZN12CPostEffects13m_bHeatHazeFXE",0,1); gU8("_ZN12CPostEffects6m_bFogE",0,variant?1:0); gU8("_ZN12CPostEffects10m_bSpeedFXE",0,1);
    gU8("_ZN12CPostEffects14m_bNightVisionE",0,0); gU8("_ZN12CPostEffects17m_bInfraredVisionE",0,0); gU8("_ZN12CPostEffects7m_bCCTVE",0,variant?1:0);
    gPtr("_ZN12CPostEffects18pRasterFrontBufferE",0,6); gPtr("_ZN18CCustomRoadsignMgr11pCharsetTexE",0,6);
    int mi=globIdx("MI_ESCALATORSTEP"); if(mi>=0)*reinterpret_cast<uint16_t*>(glob(g_side,mi))=7;
    mi=globIdx("MI_ESCALATORSTEP8"); if(mi>=0)*reinterpret_cast<uint16_t*>(glob(g_side,mi))=7;
    // escalator/fire/process entity fab1 fields
    fabPtr(g_side,1,0x18,15); fabVec(g_side,1,8,{10,20,30}); fabVec(g_side,1,0x68,{1,0,0});
    fabPtr(g_side,3,0,1); fabVec(g_side,3,8,{12,22,30});
    seedMarkerB4(variant);
}
void seedGroupB4(int group,int variant){
    seedPresetsB4(variant); seedFabGeneric(g_side); seedCommonGlobals(variant);
    if(group==0){seedStreamGlobals(variant);seedInteriorB4(variant);}
    else if(group==1){seedStreamGlobals(variant);seedIplB4(variant);}
    else if(group==2){seedStreamGlobals(variant);seedIplB4(variant);}
    else if(group==3){seedShadowB4(variant);}
    else if(group==4){seedMarkerB4(variant);}
    else {seedMiscB4(variant);seedShadowB4(variant);}
    g_invokeCallback=true;
}

struct CaseDef { const char* mangled; uintptr_t addr; int kind; int group; const char* wantSink; const char* mutSink;
    // Steer seed per-case agar want/mutSink benar-benar
    // tercapai di jalur nyata (batch35 lapis-2), bukan want
    // mustahil: 1 scanCode=0xFFFF (nextScanCode ->
    // ClearScanCodes), 2 settings quality=1 (hindari
    // DoShadowThisFrame early-return high-quality sebelum
    // FindPlayerVehicle), 3 veh+0x734=9 (gerbang
    // FindPlayerVehicle di StoreCarLightShadow).
    int seedTweak = 0; };
void seedTweakB4(int tweak) {
    if (tweak == 1) {
        int sc = globIdx("_ZN6CWorld19ms_nCurrentScanCodeE");
        if (sc >= 0)
            *reinterpret_cast<uint16_t*>(glob(g_side, sc)) =
                0xFFFF;
    } else if (tweak == 2) {
        gI32("_ZN14MobileSettings8settingsE", 0xD8, 1);
    } else if (tweak == 3) {
        fabI32(g_side, 1, 0x734, 9);
    }
}
int g_kind=0; int g_variant=0; int g_group=0;
void invokeKind() {
    void* fn = g_claimFn[g_side];
    void* self = fab(g_side, 1);
    switch (g_kind) {
    case 0: reinterpret_cast<void (*)(void*)>(fn)(self); break;
    case 1: reinterpret_cast<void (*)(void*)>(fn)(self); break;
    case 2: reinterpret_cast<void (*)(void*, int)>(fn)(self, g_variant ? 1 : 0); break;
    case 3: reinterpret_cast<void (*)(void*)>(fn)(self); break;
    case 4: reinterpret_cast<void (*)()>(fn)(); break;
    case 5: reinterpret_cast<void (*)()>(fn)(); break;
    case 6: reinterpret_cast<void (*)()>(fn)(); break;
    case 7: reinterpret_cast<void (*)()>(fn)(); break;
    case 8: { Vec p{g_variant?20.0f:10.0f,20.0f,30.0f}; reinterpret_cast<void (*)(Vec*)>(fn)(&p); } break;
    case 9: reinterpret_cast<void (*)()>(fn)(); break;
    case 10: { Vec p{10.0f,20.0f,30.0f}; reinterpret_cast<void (*)(Vec*)>(fn)(&p); } break;
    case 11: reinterpret_cast<void (*)()>(fn)(); break;
    case 12: reinterpret_cast<void (*)()>(fn)(); break;
    case 13: reinterpret_cast<void (*)(int)>(fn)(0); break;
    case 14: { int r=reinterpret_cast<int (*)(int)>(fn)(0); logRetInt(r); } break;
    case 15: { int r=reinterpret_cast<int (*)(void*,int,int)>(fn)(fab(g_side,19),g_variant?20001:7,3); logRetInt(r); } break;
    case 16: { int r=reinterpret_cast<int (*)(void*,int)>(fn)(fab(g_side,19),g_variant?20001:7); logRetInt(r); } break;
    case 17: { int r=reinterpret_cast<int (*)(int)>(fn)(0); logRetInt(r); } break;
    case 18: reinterpret_cast<void (*)(int)>(fn)(g_variant?1:0); break;
    case 19: reinterpret_cast<void (*)()>(fn)(); break;
    case 20: { Vec p{g_variant?20.0f:10.0f,20.0f,30.0f}; reinterpret_cast<void (*)(Vec*)>(fn)(&p); } break;
    case 21: { int r=reinterpret_cast<int (*)(unsigned)>(fn)(g_variant?1u:0u); logRetInt(r); } break;
    case 22: { int r=reinterpret_cast<int (*)(int,unsigned)>(fn)(g_variant?1:0,0); logRetInt(r); } break;
    case 23: reinterpret_cast<void (*)(int)>(fn)(g_variant?0:100000); break;
    case 24: std::strcpy((char*)fab(g_side,19), g_variant?"SPECIAL2":"SPECIAL"); reinterpret_cast<void (*)(int,const char*,int)>(fn)(290,(const char*)fab(g_side,19),2); break;
    case 25: std::strcpy((char*)fab(g_side,19), g_variant?"PLAYER2":"PLAYER"); reinterpret_cast<void (*)(int,const char*,int)>(fn)(290,(const char*)fab(g_side,19),2); break;
    case 26: { Vec p{10.0f,20.0f,30.0f}; reinterpret_cast<void (*)(Vec*)>(fn)(&p); } break;
    case 27: { int r=reinterpret_cast<int (*)(int,void*,int)>(fn)(1,fab(g_side,19),128); logRetInt(r); } break;
    case 28: std::strcpy((char*)fab(g_side,19),"DATA\\MAPS\\LA\\LAE2.IPL"); { int r=reinterpret_cast<int (*)(const char*,int,void**)>(fn)((const char*)fab(g_side,19),1,(void**)fab(g_side,20)); logRetInt(r); } break;
    case 29: reinterpret_cast<void (*)(Vec,int)>(fn)({10.0f,20.0f,30.0f},g_variant?1:0); break;
    case 30: { Vec p{10.0f,20.0f,30.0f}; reinterpret_cast<void (*)(Vec*)>(fn)(&p); } break;
    case 31: reinterpret_cast<void (*)()>(fn)(); break;
    case 32: { int r=reinterpret_cast<int (*)(unsigned long long,int,void*,Vec*,float,float,float,float,int,int,int,int,float,float,float,int,float)>(fn)(42,1,fab(g_side,6),(Vec*)fab(g_side,3),2.0f,0.0f,0.0f,2.0f,200,255,255,255,10.0f,1.0f,0.0f,0,g_variant?20.0f:10.0f); logRetInt(r); } break;
    case 33: reinterpret_cast<void (*)(int)>(fn)(0); break;
    case 34: reinterpret_cast<void (*)(void*,int)>(fn)(fab(g_side,1),g_variant?1:0); break;
    case 35: reinterpret_cast<void (*)(void*,int,void*,Vec*,float,float,float,float,int,int,int,float)>(fn)(fab(g_side,1),1,fab(g_side,6),(Vec*)fab(g_side,3),2.0f,0.0f,0.0f,2.0f,255,255,255,g_variant?20.0f:10.0f); break;
    case 36: reinterpret_cast<void (*)(void*,float,float,float,float,float,unsigned)>(fn)(fab(g_side,1),2.0f,0.0f,0.0f,2.0f,10.0f,0xFF0000u); break;
    case 37: reinterpret_cast<void (*)(int)>(fn)(g_variant?1:0); break;
    case 38: reinterpret_cast<void (*)(void*,float,float,float,float,Vec*,float,float,float,float,int,int,int,int,float,float,void**,void*,void*)>(fn)(fab(g_side,2),0.0f,0.0f,100.0f,100.0f,(Vec*)fab(g_side,3),2.0f,0.0f,0.0f,2.0f,200,255,255,255,10.0f,1.0f,(void**)fab(g_side,20),fab(g_side,21),fab(g_side,22)); break;
    case 39: reinterpret_cast<void (*)(void*,float,float,float,float,Vec*,float,float,float,float,int,int,int,int,float,float,void**,void*,int)>(fn)(fab(g_side,2),0.0f,0.0f,100.0f,100.0f,(Vec*)fab(g_side,3),2.0f,0.0f,0.0f,2.0f,200,255,255,255,10.0f,1.0f,(void**)fab(g_side,20),fab(g_side,22),1); break;
    case 40: reinterpret_cast<void (*)(void*,float,float,float,float,Vec*,float,float,float,float,int,int,int,int,float,float,void**,void*,int)>(fn)(fab(g_side,2),0.0f,0.0f,100.0f,100.0f,(Vec*)fab(g_side,3),2.0f,0.0f,0.0f,2.0f,200,255,255,255,10.0f,1.0f,(void**)fab(g_side,20),fab(g_side,22),1); break;
    case 41: reinterpret_cast<void (*)(int)>(fn)(g_variant?1:0); break;
    case 42: reinterpret_cast<void (*)(void*,float,float,float,float,Vec*,float,float,float,float,int,int,int,int,float,float,void**,void*,int)>(fn)(fab(g_side,1),0.0f,0.0f,100.0f,100.0f,(Vec*)fab(g_side,3),2.0f,0.0f,0.0f,2.0f,200,255,255,255,10.0f,1.0f,(void**)fab(g_side,20),fab(g_side,22),1); break;
    case 43: reinterpret_cast<void (*)(void*,Vec*,float,float,float,float,int,int,int,int,float,float,void**,void*,void*)>(fn)(fab(g_side,1),(Vec*)fab(g_side,3),2.0f,0.0f,0.0f,2.0f,200,255,255,255,10.0f,1.0f,(void**)fab(g_side,20),fab(g_side,21),fab(g_side,22)); break;
    case 44: reinterpret_cast<void (*)()>(fn)(); break;
    case 45: reinterpret_cast<void (*)()>(fn)(); break;
    case 46: reinterpret_cast<void (*)()>(fn)(); break;
    case 47: { Vec p{10.0f,20.0f,30.0f}; reinterpret_cast<void (*)(unsigned long long,Vec&,float,int,int,int,int,int,float,int,int)>(fn)(42,p,2.0f,255,0,0,255,1000,1.0f,100,0); } break;
    case 48: { Vec p{10.0f,20.0f,30.0f}; reinterpret_cast<void (*)(unsigned long long,int,Vec&,float,int,int,int,int,int,float,int,float,float,float,int)>(fn)(42,1,p,2.0f,255,0,0,255,1000,1.0f,100,0.0f,0.0f,1.0f,0); } break;
    case 49: { Vec p{10.0f,20.0f,30.0f}; reinterpret_cast<void (*)(unsigned long long,int,Vec&,float,int,int,int,int,int,float,int)>(fn)(42,1,p,2.0f,255,0,0,255,1000,1.0f,100); } break;
    case 50: reinterpret_cast<void (*)()>(fn)(); break;
    case 51: reinterpret_cast<void (*)()>(fn)(); break;
    case 52: reinterpret_cast<void (*)()>(fn)(); break;
    case 53: reinterpret_cast<void (*)()>(fn)(); break;
    case 54: reinterpret_cast<void (*)()>(fn)(); break;
    case 55: reinterpret_cast<void (*)(void*)>(fn)(fab(g_side,1)); break;
    case 56: std::strcpy((char*)fab(g_side,19),"LINE1"); std::strcpy((char*)fab(g_side,20),"LINE2"); { void* r=reinterpret_cast<void* (*)(float,float,int,char*,char*,char*,char*,int,int)>(fn)(4.0f,2.0f,2,(char*)fab(g_side,19),(char*)fab(g_side,20),(char*)fab(g_side,19),(char*)fab(g_side,20),1,0); logRetPtr(r); } break;
    case 57: std::strcpy((char*)fab(g_side,19),"LINE1"); std::strcpy((char*)fab(g_side,20),"LINE2"); { void* r=reinterpret_cast<void* (*)(float,float,int,char*,char*,char*,char*,int,int)>(fn)(4.0f,2.0f,2,(char*)fab(g_side,19),(char*)fab(g_side,20),(char*)fab(g_side,19),(char*)fab(g_side,20),1,0); logRetPtr(r); } break;
    case 58: reinterpret_cast<void (*)()>(fn)(); break;
    case 59: reinterpret_cast<void (*)()>(fn)(); break;
    case 60: reinterpret_cast<void (*)(float,int)>(fn)(g_variant?0.5f:1.0f,g_variant?1:0); break;
    case 61: reinterpret_cast<void (*)()>(fn)(); break;
    case 62: reinterpret_cast<void (*)()>(fn)(); break;
    case 63: reinterpret_cast<void (*)()>(fn)(); break;
    case 64: reinterpret_cast<void (*)()>(fn)(); break;
    case 65: reinterpret_cast<void (*)(void*,void*)>(fn)(fab(g_side,1),fab(g_side,3)); break;
    }
}

void runCase(dt::Ctx& c, const CaseDef& def) {
    const GDesc* gd=nullptr; int nGlob=0; const CalleeDesc* callees=nullptr; int nCallee=0;
    const char* const* sinks=nullptr; int nSink=0; const char* const* callbacks=nullptr; int nCb=0;
    switch(def.group){
      case 0: gd=gd0; nGlob=(int)(sizeof(gd0)/sizeof(gd0[0])); callees=cal0; nCallee=(int)(sizeof(cal0)/sizeof(cal0[0])); sinks=sinks0; nSink=(int)(sizeof(sinks0)/sizeof(sinks0[0])); break;
      case 1: gd=gd1; nGlob=(int)(sizeof(gd1)/sizeof(gd1[0])); callees=cal1; nCallee=(int)(sizeof(cal1)/sizeof(cal1[0])); sinks=sinks1; nSink=(int)(sizeof(sinks1)/sizeof(sinks1[0])); callbacks=cbIpl; nCb=3; break;
      case 2: gd=gd2; nGlob=(int)(sizeof(gd2)/sizeof(gd2[0])); callees=cal2; nCallee=(int)(sizeof(cal2)/sizeof(cal2[0])); sinks=sinks2; nSink=(int)(sizeof(sinks2)/sizeof(sinks2[0])); callbacks=cbIpl; nCb=3; break;
      case 3: gd=gd3; nGlob=(int)(sizeof(gd3)/sizeof(gd3[0])); callees=cal3; nCallee=(int)(sizeof(cal3)/sizeof(cal3[0])); sinks=sinks3; nSink=(int)(sizeof(sinks3)/sizeof(sinks3[0])); break;
      case 4: gd=gd4; nGlob=(int)(sizeof(gd4)/sizeof(gd4[0])); callees=cal4; nCallee=(int)(sizeof(cal4)/sizeof(cal4[0])); sinks=sinks4; nSink=(int)(sizeof(sinks4)/sizeof(sinks4[0])); break;
      default: gd=gd5; nGlob=(int)(sizeof(gd5)/sizeof(gd5[0])); callees=cal5; nCallee=(int)(sizeof(cal5)/sizeof(cal5[0])); sinks=sinks5; nSink=(int)(sizeof(sinks5)/sizeof(sinks5[0])); break;
    }
    Sides s; SavedGlobals saved;
    std::string what=std::string("b4 setup ")+def.mangled;
    if(!setup(c,s,saved,def.mangled,def.addr,nullptr,0,callees,nCallee,gd,nGlob,sinks,nSink,callbacks,nCb,what.c_str())) return;
    g_kind=def.kind; g_group=def.group; g_invokeFn=[] { invokeKind(); };
    std::string base=std::string("b4 ")+def.mangled;
    script(c,{std::string(def.wantSink)+"[sink]","state "},{"asing"},(base+" dasar").c_str(),[&](int){g_variant=0;seedGroupB4(def.group,0);seedTweakB4(def.seedTweak);invokeClaim();dumpState();});
    script(c,{"state "},{"asing"},(base+" varian").c_str(),[&](int){g_variant=1;seedGroupB4(def.group,1);seedTweakB4(def.seedTweak);invokeClaim();dumpState();});
    script(c,{"mutasi(mode=1)","state "},{"asing"},(base+" reentransi").c_str(),[&](int){g_variant=0;seedGroupB4(def.group,0);seedTweakB4(def.seedTweak);setMutate(def.mutSink,1,1,[](int){invokeClaim();});invokeClaim();dumpState();});
    script(c,{"mutasi(mode=2)","state "},{"asing"},(base+" mutasi").c_str(),[&](int){g_variant=0;seedGroupB4(def.group,0);seedTweakB4(def.seedTweak);setMutate(def.mutSink,1,2,[](int){fabU8(g_side,2,2,20);fabVec(g_side,1,8,{11.0f,21.0f,31.0f});if(g_nGlob>0)glob(g_side,0)[0]^=1;});invokeClaim();dumpState();});
}
} // namespace batch4world

// Case: satu DT_TEST literal per simbol.
DT_TEST(batch4world, b4_interiorgroup_c_update, "_ZN15InteriorGroup_c6UpdateEv") {
    batch4world::runCase(c, {"_ZN15InteriorGroup_c6UpdateEv", 0x52fa1c, 0, 0, "StreamPedsForInterior", "StreamPedsForInterior"});
}
DT_TEST(batch4world, b4_interiorgroup_c_setuppeds, "_ZN15InteriorGroup_c9SetupPedsEv") {
    batch4world::runCase(c, {"_ZN15InteriorGroup_c9SetupPedsEv", 0x5308e4, 1, 0, "StreamPedsForInterior", "StreamPedsForInterior"});
}
DT_TEST(batch4world, b4_interior_c_furnishshop, "_ZN10Interior_c11FurnishShopEi") {
    batch4world::runCase(c, {"_ZN10Interior_c11FurnishShopEi", 0x535c44, 2, 0, "GetFurniture", "GetFurniture"});
}
DT_TEST(batch4world, b4_interior_c_shop_furnishaisles, "_ZN10Interior_c18Shop_FurnishAislesEv") {
    batch4world::runCase(c, {"_ZN10Interior_c18Shop_FurnishAislesEv", 0x536314, 3, 0, "AddGotoPt", "AddGotoPt"});
}
DT_TEST(batch4world, b4_cstreaming_reinit, "_ZN10CStreaming6ReInitEv") {
    batch4world::runCase(c, {"_ZN10CStreaming6ReInitEv", 0x3916dc, 4, 1, "GetUppercaseKey", "GetUppercaseKey"});
}
DT_TEST(batch4world, b4_cstreaming_flushrequestlist, "_ZN10CStreaming16FlushRequestListEv") {
    batch4world::runCase(c, {"_ZN10CStreaming16FlushRequestListEv", 0x391ba0, 5, 1, "RemoveTxd", "RemoveTxd"});
}
DT_TEST(batch4world, b4_cstreaming_removeallunusedmodels, "_ZN10CStreaming21RemoveAllUnusedModelsEv") {
    batch4world::runCase(c, {"_ZN10CStreaming21RemoveAllUnusedModelsEv", 0x391d90, 6, 1, "RemoveTxd", "RemoveTxd"});
}
DT_TEST(batch4world, b4_cstreaming_update, "_ZN10CStreaming6UpdateEv") {
    batch4world::runCase(c, {"_ZN10CStreaming6UpdateEv", 0x392478, 7, 1, "OS_TimeAccurate", "OS_TimeAccurate"});
}
DT_TEST(batch4world, b4_cstreaming_streamvehiclesandpeds_always, "_ZN10CStreaming28StreamVehiclesAndPeds_AlwaysERK7CVector") {
    batch4world::runCase(c, {"_ZN10CStreaming28StreamVehiclesAndPeds_AlwaysERK7CVector", 0x392cfc, 8, 1, "FindPlayerVehicle", "FindPlayerVehicle"});
}
DT_TEST(batch4world, b4_cstreaming_streamvehiclesandpeds, "_ZN10CStreaming21StreamVehiclesAndPedsEv") {
    batch4world::runCase(c, {"_ZN10CStreaming21StreamVehiclesAndPedsEv", 0x392df4, 9, 1, "FindPlayerWanted", "FindPlayerWanted"});
}
DT_TEST(batch4world, b4_cstreaming_streamzonemodels, "_ZN10CStreaming16StreamZoneModelsERK7CVector") {
    batch4world::runCase(c, {"_ZN10CStreaming16StreamZoneModelsERK7CVector", 0x3938e4, 10, 1, "PickPedMIToStreamInForCurrentZone", "PickPedMIToStreamInForCurrentZone"});
}
DT_TEST(batch4world, b4_cstreaming_loadrequestedmodels, "_ZN10CStreaming19LoadRequestedModelsEv") {
    batch4world::runCase(c, {"_ZN10CStreaming19LoadRequestedModelsEv", 0x394008, 11, 1, "CdStreamGetStatus", "CdStreamGetStatus"});
}
DT_TEST(batch4world, b4_cstreaming_updateforanimviewer, "_ZN10CStreaming19UpdateForAnimViewerEv") {
    batch4world::runCase(c, {"_ZN10CStreaming19UpdateForAnimViewerEv", 0x3941c4, 12, 1, "sprintf", "sprintf"});
}
DT_TEST(batch4world, b4_cstreaming_retryloadfile, "_ZN10CStreaming13RetryLoadFileEi") {
    batch4world::runCase(c, {"_ZN10CStreaming13RetryLoadFileEi", 0x394220, 13, 1, "Continue", "Continue"});
}
DT_TEST(batch4world, b4_cstreaming_processloadingchannel, "_ZN10CStreaming21ProcessLoadingChannelEi") {
    batch4world::runCase(c, {"_ZN10CStreaming21ProcessLoadingChannelEi", 0x394338, 14, 1, "CdStreamGetStatus", "CdStreamGetStatus"});
}
DT_TEST(batch4world, b4_cstreaming_convertbuffertoobject, "_ZN10CStreaming21ConvertBufferToObjectEPcii") {
    batch4world::runCase(c, {"_ZN10CStreaming21ConvertBufferToObjectEPcii", 0x395114, 15, 1, "_rwStreamInitialize", "_rwStreamInitialize"});
}
DT_TEST(batch4world, b4_cstreaming_finishloadinglargefile, "_ZN10CStreaming22FinishLoadingLargeFileEPci") {
    batch4world::runCase(c, {"_ZN10CStreaming22FinishLoadingLargeFileEPci", 0x395948, 16, 1, "RemoveRef", "RemoveRef"});
}
DT_TEST(batch4world, b4_cstreaming_requestmodelstream, "_ZN10CStreaming18RequestModelStreamEi") {
    batch4world::runCase(c, {"_ZN10CStreaming18RequestModelStreamEi", 0x3963d0, 17, 1, "CdStreamGetLastPosn", "CdStreamGetLastPosn"});
}
DT_TEST(batch4world, b4_cstreaming_loadallrequestedmodels, "_ZN10CStreaming22LoadAllRequestedModelsEb") {
    batch4world::runCase(c, {"_ZN10CStreaming22LoadAllRequestedModelsEb", 0x396b28, 18, 1, "CdStreamSync", "CdStreamSync"});
}
DT_TEST(batch4world, b4_cstreaming_flushchannels, "_ZN10CStreaming13FlushChannelsEv") {
    batch4world::runCase(c, {"_ZN10CStreaming13FlushChannelsEv", 0x396d1c, 19, 1, "CdStreamSync", "CdStreamSync"});
}
DT_TEST(batch4world, b4_cstreaming_loadscene, "_ZN10CStreaming9LoadSceneERK7CVector") {
    batch4world::runCase(c, {"_ZN10CStreaming9LoadSceneERK7CVector", 0x396eec, 20, 1, "GetZoneInfo", "GetZoneInfo"});
}
DT_TEST(batch4world, b4_cstreaming_removeleastusedmodel, "_ZN10CStreaming20RemoveLeastUsedModelEj") {
    batch4world::runCase(c, {"_ZN10CStreaming20RemoveLeastUsedModelEj", 0x397c70, 21, 1, "CountMembers", "CountMembers"});
}
DT_TEST(batch4world, b4_cstreaming_deleteleastusedentityrwobject, "_ZN10CStreaming29DeleteLeastUsedEntityRwObjectEbj") {
    batch4world::runCase(c, {"_ZN10CStreaming29DeleteLeastUsedEntityRwObjectEbj", 0x39825c, 22, 1, "FindPlayerPed", "FindPlayerPed"});
}
DT_TEST(batch4world, b4_cstreaming_deleterwobjectsbehindcamera, "_ZN10CStreaming27DeleteRwObjectsBehindCameraEi") {
    batch4world::runCase(c, {"_ZN10CStreaming27DeleteRwObjectsBehindCameraEi", 0x3984f0, 23, 1, "ClearScanCodes", "ClearScanCodes"});
}
DT_TEST(batch4world, b4_cstreaming_requestspecialmodel, "_ZN10CStreaming19RequestSpecialModelEiPKci") {
    batch4world::runCase(c, {"_ZN10CStreaming19RequestSpecialModelEiPKci", 0x399154, 24, 1, "GetUppercaseKey", "GetUppercaseKey"});
}
DT_TEST(batch4world, b4_cstreaming_requestplayersection, "_ZN10CStreaming20RequestPlayerSectionEiPKci") {
    batch4world::runCase(c, {"_ZN10CStreaming20RequestPlayerSectionEiPKci", 0x399494, 25, 1, "GetUppercaseKey", "GetUppercaseKey"});
}
DT_TEST(batch4world, b4_cstreaming_streamzonemodels_gangs, "_ZN10CStreaming22StreamZoneModels_GangsERK7CVector") {
    batch4world::runCase(c, {"_ZN10CStreaming22StreamZoneModels_GangsERK7CVector", 0x39a26c, 26, 1, "CountMembers", "CountMembers"});
}
DT_TEST(batch4world, b4_ciplstore_loadipl, "_ZN9CIplStore7LoadIplEiPhi") {
    batch4world::runCase(c, {"_ZN9CIplStore7LoadIplEiPhi", 0x33b5f4, 27, 2, "LoadLine_49a9a0", "LoadLine_49a9a0"});
}
DT_TEST(batch4world, b4_ciplstore_setuprelatedipls, "_ZN9CIplStore16SetupRelatedIplsEPKciPP7CEntity") {
    batch4world::runCase(c, {"_ZN9CIplStore16SetupRelatedIplsEPKciPP7CEntity", 0x33c328, 28, 2, "strrchr", "strrchr"});
}
DT_TEST(batch4world, b4_ciplstore_loadipls, "_ZN9CIplStore8LoadIplsE7CVectorb") {
    batch4world::runCase(c, {"_ZN9CIplStore8LoadIplsE7CVectorb", 0x33ca20, 29, 2, "FindPlayerPed", "FindPlayerPed"});
}
DT_TEST(batch4world, b4_ciplstore_ensureiplsareinmemory, "_ZN9CIplStore21EnsureIplsAreInMemoryERK7CVector") {
    batch4world::runCase(c, {"_ZN9CIplStore21EnsureIplsAreInMemoryERK7CVector", 0x33cd08, 30, 2, "FindPlayerPed", "FindPlayerPed"});
}
DT_TEST(batch4world, b4_ciplstore_loadallremainingipls, "_ZN9CIplStore20LoadAllRemainingIplsEv") {
    batch4world::runCase(c, {"_ZN9CIplStore20LoadAllRemainingIplsEv", 0x33d0dc, 31, 2, "isCacheLoading", "isCacheLoading"});
}
DT_TEST(batch4world, b4_cshadows_storestaticshadow, "_ZN8CShadows17StoreStaticShadowEyhP9RwTextureP7CVectorffffshhhfffbf") {
    batch4world::runCase(c, {"_ZN8CShadows17StoreStaticShadowEyhP9RwTextureP7CVectorffffshhhfffbf", 0x6dd6a4, 32, 3, "ClearScanCodes", "ClearScanCodes", 1});
}
DT_TEST(batch4world, b4_cshadows_generatepolysforstaticshadow, "_ZN8CShadows28GeneratePolysForStaticShadowEs") {
    batch4world::runCase(c, {"_ZN8CShadows28GeneratePolysForStaticShadowEs", 0x6dd99c, 33, 3, "ClearScanCodes", "ClearScanCodes", 1});
}
DT_TEST(batch4world, b4_cshadows_storeshadowforvehicle, "_ZN8CShadows21StoreShadowForVehicleEP8CVehicle12VEH_SHD_TYPE") {
    batch4world::runCase(c, {"_ZN8CShadows21StoreShadowForVehicleEP8CVehicle12VEH_SHD_TYPE", 0x6dde2c, 34, 3, "FindPlayerVehicle", "FindPlayerVehicle", 2});
}
DT_TEST(batch4world, b4_cshadows_storecarlightshadow, "_ZN8CShadows19StoreCarLightShadowEP8CVehicleiP9RwTextureP7CVectorffffhhhf") {
    batch4world::runCase(c, {"_ZN8CShadows19StoreCarLightShadowEP8CVehicleiP9RwTextureP7CVectorffffhhhf", 0x6de444, 35, 3, "FindPlayerVehicle", "FindPlayerVehicle", 3});
}
DT_TEST(batch4world, b4_cshadows_storeshadowforpole, "_ZN8CShadows18StoreShadowForPoleEP7CEntityfffffj") {
    batch4world::runCase(c, {"_ZN8CShadows18StoreShadowForPoleEP7CEntityfffffj", 0x6dec0c, 36, 3, "AllocateMatrix", "AllocateMatrix"});
}
DT_TEST(batch4world, b4_cshadows_renderstoredshadows, "_ZN8CShadows19RenderStoredShadowsEb") {
    batch4world::runCase(c, {"_ZN8CShadows19RenderStoredShadowsEb", 0x6def10, 37, 3, "RwRenderStateSet", "RwRenderStateSet"});
}
DT_TEST(batch4world, b4_cshadows_castrealtimeshadowsectorlist, "_ZN8CShadows28CastRealTimeShadowSectorListER8CPtrListffffP7CVectorffffshhhffPP10CPolyBunchP15CRealTimeShadowPh") {
    batch4world::runCase(c, {"_ZN8CShadows28CastRealTimeShadowSectorListER8CPtrListffffP7CVectorffffshhhffPP10CPolyBunchP15CRealTimeShadowPh", 0x6df5e8, 38, 3, "AllocateMatrix", "AllocateMatrix"});
}
DT_TEST(batch4world, b4_cshadows_castplayershadowsectorlist, "_ZN8CShadows26CastPlayerShadowSectorListER8CPtrListffffP7CVectorffffshhhffPP10CPolyBunchPhi") {
    batch4world::runCase(c, {"_ZN8CShadows26CastPlayerShadowSectorListER8CPtrListffffP7CVectorffffshhhffPP10CPolyBunchPhi", 0x6df7c0, 39, 3, "AllocateMatrix", "AllocateMatrix"});
}
DT_TEST(batch4world, b4_cshadows_castshadowsectorlist, "_ZN8CShadows20CastShadowSectorListER8CPtrListffffP7CVectorffffshhhffPP10CPolyBunchPhi") {
    batch4world::runCase(c, {"_ZN8CShadows20CastShadowSectorListER8CPtrListffffP7CVectorffffshhhffPP10CPolyBunchPhi", 0x6df9bc, 40, 3, "AllocateMatrix", "AllocateMatrix"});
}
DT_TEST(batch4world, b4_cshadows_renderstaticshadows, "_ZN8CShadows19RenderStaticShadowsEb") {
    batch4world::runCase(c, {"_ZN8CShadows19RenderStaticShadowsEb", 0x6dfc60, 41, 3, "RwRenderStateSet", "RwRenderStateSet"});
}
DT_TEST(batch4world, b4_cshadows_castshadowentityxy, "_ZN8CShadows18CastShadowEntityXYEP7CEntityffffP7CVectorffffshhhffPP10CPolyBunchPhi") {
    batch4world::runCase(c, {"_ZN8CShadows18CastShadowEntityXYEP7CEntityffffP7CVectorffffshhhffPP10CPolyBunchPhi", 0x6e0514, 42, 3, "CalculateTrianglePlanes", "CalculateTrianglePlanes"});
}
DT_TEST(batch4world, b4_cshadows_castshadowentityxyz, "_ZN8CShadows19CastShadowEntityXYZEP7CEntityP7CVectorffffshhhffPP10CPolyBunchP15CRealTimeShadowPh") {
    batch4world::runCase(c, {"_ZN8CShadows19CastShadowEntityXYZEP7CEntityP7CVectorffffshhhffPP10CPolyBunchP15CRealTimeShadowPh", 0x6e26e4, 43, 3, "GetShadowCamera", "GetShadowCamera"});
}
DT_TEST(batch4world, b4_cspecialfx_render, "_ZN10CSpecialFX6RenderEv") {
    batch4world::runCase(c, {"_ZN10CSpecialFX6RenderEv", 0x6e50cc, 44, 4, "RwRenderStateSet", "RwRenderStateSet"});
}
DT_TEST(batch4world, b4_c3dmarkers_render, "_ZN10C3dMarkers6RenderEv") {
    batch4world::runCase(c, {"_ZN10C3dMarkers6RenderEv", 0x6e5844, 45, 4, "ActivateDirectional", "ActivateDirectional"});
}
DT_TEST(batch4world, b4_cspecialfx_render2dfxs, "_ZN10CSpecialFX11Render2DFXsEv") {
    batch4world::runCase(c, {"_ZN10CSpecialFX11Render2DFXsEv", 0x6e5a78, 46, 4, "RwRenderStateSet", "RwRenderStateSet"});
}
DT_TEST(batch4world, b4_c3dmarkers_placemarkercone, "_ZN10C3dMarkers15PlaceMarkerConeEyR7CVectorfhhhhtfsh") {
    batch4world::runCase(c, {"_ZN10C3dMarkers15PlaceMarkerConeEyR7CVectorfhhhhtfsh", 0x6e7978, 47, 4, "sinf", "sinf"});
}
DT_TEST(batch4world, b4_c3dmarkers_placemarker, "_ZN10C3dMarkers11PlaceMarkerEytR7CVectorfhhhhtfsfffb") {
    batch4world::runCase(c, {"_ZN10C3dMarkers11PlaceMarkerEytR7CVectorfhhhhtfsfffb", 0x6e7a50, 48, 4, "sinf", "sinf"});
}
DT_TEST(batch4world, b4_c3dmarkers_placemarkerset, "_ZN10C3dMarkers14PlaceMarkerSetEytR7CVectorfhhhhtfs") {
    batch4world::runCase(c, {"_ZN10C3dMarkers14PlaceMarkerSetEytR7CVectorfhhhhtfs", 0x6e82cc, 49, 4, "sinf", "sinf"});
}
DT_TEST(batch4world, b4_cclouds_render, "_ZN7CClouds6RenderEv") {
    batch4world::runCase(c, {"_ZN7CClouds6RenderEv", 0x6c2af8, 50, 5, "RwRenderStateSet", "RwRenderStateSet"});
}
DT_TEST(batch4world, b4_cclouds_renderskypolys, "_ZN7CClouds14RenderSkyPolysEv") {
    batch4world::runCase(c, {"_ZN7CClouds14RenderSkyPolysEv", 0x6c37fc, 51, 5, "RwRenderStateSet", "RwRenderStateSet"});
}
DT_TEST(batch4world, b4_cclouds_volumetriccloudsrender, "_ZN7CClouds22VolumetricCloudsRenderEv") {
    batch4world::runCase(c, {"_ZN7CClouds22VolumetricCloudsRenderEv", 0x6c4974, 52, 5, "RwRenderStateSet", "RwRenderStateSet"});
}
DT_TEST(batch4world, b4_cclouds_movingfogrender, "_ZN7CClouds15MovingFogRenderEv") {
    batch4world::runCase(c, {"_ZN7CClouds15MovingFogRenderEv", 0x6c552c, 53, 5, "RwRenderStateSet", "RwRenderStateSet"});
}
DT_TEST(batch4world, b4_ccoronas_render, "_ZN8CCoronas6RenderEv") {
    batch4world::runCase(c, {"_ZN8CCoronas6RenderEv", 0x6c5cd4, 54, 5, "RwRenderStateSet", "RwRenderStateSet"});
}
DT_TEST(batch4world, b4_centity_processlightsforentity, "_ZN7CEntity22ProcessLightsForEntityEv") {
    batch4world::runCase(c, {"_ZN7CEntity22ProcessLightsForEntityEv", 0x6c7904, 55, 5, "LaRiotsActiveHere", "LaRiotsActiveHere"});
}
DT_TEST(batch4world, b4_ccustomroadsignmgr_createroadsignatomica, "_ZN18CCustomRoadsignMgr21CreateRoadsignAtomicAEffiPcS0_S0_S0_ih") {
    batch4world::runCase(c, {"_ZN18CCustomRoadsignMgr21CreateRoadsignAtomicAEffiPcS0_S0_S0_ih", 0x6c9628, 56, 5, "RpMaterialCreate", "RpMaterialCreate"});
}
DT_TEST(batch4world, b4_ccustomroadsignmgr_createroadsignatomic, "_ZN18CCustomRoadsignMgr20CreateRoadsignAtomicEffiPcS0_S0_S0_ih") {
    batch4world::runCase(c, {"_ZN18CCustomRoadsignMgr20CreateRoadsignAtomicEffiPcS0_S0_S0_ih", 0x6c9b48, 57, 5, "RpMaterialCreate", "RpMaterialCreate"});
}
DT_TEST(batch4world, b4_cescalator_update, "_ZN10CEscalator6UpdateEv") {
    batch4world::runCase(c, {"_ZN10CEscalator6UpdateEv", 0x6caab4, 58, 5, "CVectorNormalise", "CVectorNormalise"});
}
DT_TEST(batch4world, b4_cposteffects_render, "_ZN12CPostEffects6RenderEv") {
    batch4world::runCase(c, {"_ZN12CPostEffects6RenderEv", 0x6d72dc, 59, 5, "CRGBACtor", "CRGBACtor"});
}
DT_TEST(batch4world, b4_cposteffects_heathazefx, "_ZN12CPostEffects10HeatHazeFXEfb") {
    batch4world::runCase(c, {"_ZN12CPostEffects10HeatHazeFXEfb", 0x6d9284, 60, 5, "RwRenderStateSet", "RwRenderStateSet"});
}
DT_TEST(batch4world, b4_cposteffects_mobilerender, "_ZN12CPostEffects12MobileRenderEv") {
    batch4world::runCase(c, {"_ZN12CPostEffects12MobileRenderEv", 0x6da2b8, 61, 5, "FindPlayerPed", "FindPlayerPed"});
}
DT_TEST(batch4world, b4_cmirrors_beforeconstructrenderlist, "_ZN8CMirrors25BeforeConstructRenderListEv") {
    batch4world::runCase(c, {"_ZN8CMirrors25BeforeConstructRenderListEv", 0x6e8b80, 62, 5, "IsSphereVisible", "IsSphereVisible"});
}
DT_TEST(batch4world, b4_cmirrors_beforemainrender, "_ZN8CMirrors16BeforeMainRenderEv") {
    batch4world::runCase(c, {"_ZN8CMirrors16BeforeMainRenderEv", 0x6e9244, 63, 5, "SetCameraUpForMirror", "SetCameraUpForMirror"});
}
DT_TEST(batch4world, b4_cmirrors_renderreflections, "_ZN8CMirrors17RenderReflectionsEv") {
    batch4world::runCase(c, {"_ZN8CMirrors17RenderReflectionsEv", 0x6e9380, 64, 5, "FindPlayerPed", "FindPlayerPed"});
}
DT_TEST(batch4world, b4_cautomobile_firetruckcontrol, "_ZN11CAutomobile16FireTruckControlEP5CFire") {
    batch4world::runCase(c, {"_ZN11CAutomobile16FireTruckControlEP5CFire", 0x6f05a8, 65, 5, "FindPlayerVehicle", "FindPlayerVehicle"});
}
// ---------------------------------------------------------- audit
// Klaim file ini: 66 simbol / 66 case / 74976 byte
// badan ledger, semua World/Streaming status
// reversed, satu baris ledger, belum terklaim regex
// DT_TEST sebelum file ini (audit sendiri: sisa 88
// simbol / 76828 byte; 22 ditolak/gate tidak
// diklaim, sisa sesudah file ini 22 simbol).
// Grup: interior 4, streaming 23, IPL 5, shadows
// 12, markers/specialfx 6, render/misc 16.
// Callee direct-bl/tail jalan asli kedua sisi,
// tidak diganti perekam (verified/terklaim/chain
// batch4; chain batch4 TIDAK disebut verified):
// InteriorGroup_c::SetupPaths, InteriorGroup_c::GetRandomInterior, InteriorGroup_c::ArePathsLoaded, InteriorGroup_c::SetupHousePeds, InteriorGroup_c::SetupShopPeds, InteriorGroup_c::RemovePed, InteriorGroup_c::UpdateOfficePeds, Interior_c::Shop_PlaceFixedUnits, Interior_c::Shop_FurnishEdges, Interior_c::Shop_FurnishAisles, Interior_c::Shop_Place3PieceUnit, Interior_c::Shop_PlaceEdgeUnits, Interior_c::Shop_PlaceCounter, CStreaming::DeleteAllRwObjects, CStreaming::RemoveAllUnusedModels, CStreaming::RemoveModel, CStreaming::AddModelsToRequestList, CStreaming::AddLodsToRequestList, CStreaming::StreamVehiclesAndPeds_Always, CStreaming::StreamVehiclesAndPeds, CStreaming::StreamZoneModels, CStreaming::LoadRequestedModels, CStreaming::RetryLoadFile, CStreaming::ProcessLoadingChannel, CStreaming::ProcessEntitiesInSectorList, CStreaming::RequestModel, CStreaming::InstanceLoadedModels, CStreaming::RemoveCarModel, CStreaming::ConvertBufferToObject, CStreaming::AddToLoadedVehiclesList, CStreaming::AreAnimsUsedByRequestedModels, CStreaming::FinishLoadingLargeFile, CStreaming::RemoveLoadedVehicle, CStreaming::GetNextFileOnCd, CStreaming::RequestModelStream, CStreaming::LoadAllRequestedModels, CStreaming::FlushChannels, CStreaming::StreamCopModels, CStreaming::RemoveLeastUsedModel, CStreaming::RemoveLoadedZoneModel, CStreaming::DeleteLeastUsedEntityRwObject, CStreaming::DeleteRwObjectsBehindCamera, CStreaming::DeleteRwObjectsBehindCameraInSectorList, CStreaming::DeleteRwObjectsNotInFrustumInSectorList, CStreaming::StreamZoneModels_Gangs, CStreaming::ReclassifyLoadedCars, CStreaming::IsCarModelNeededInCurrentZone, CStreaming::StreamOneNewCar, CIplStore::LoadIplBoundingBox, CIplStore::SetIplsRequired, CShadows::StoreStaticShadow, CShadows::GeneratePolysForStaticShadow, CShadows::SetRenderModeForShadowType, CShadows::CastRealTimeShadowSectorList, CShadows::CastPlayerShadowSectorList, CShadows::CastShadowSectorList, RenderBuffer::RenderStuffInBuffer, CShadows::CastShadowEntityXY, C3dMarkers::User3dMarkersDraw, C3dMarkers::DirectionArrowsDraw, CMotionBlurStreaks::Render, CBulletTraces::Render, CShinyTexts::Render, C3dMarkers::Render, CRegisteredMotionBlurStreak::Render, C3dMarker::AddMarker, C3dMarker::Render, C3dMarker::UpdateZCoordinate, C3dMarkers::PlaceMarker, CCheckpoint::Render, CClouds::SetUpOneSkyPoly, CClouds::VolumetricClouds_Create, CClouds::MovingFog_Create, CClouds::MovingFog_Update, CCoronas::RegisterCorona, CCustomRoadsignMgr::CreateRoadsignTexture, CCustomRoadsignMgr::CreateRoadsignAtomicA, CPostEffects::HeatHazeFXInit, CPostEffects::ImmediateModeRenderStatesStore, CPostEffects::ImmediateModeRenderStatesSet, CPostEffects::ImmediateModeRenderStatesReStore, CPostEffects::Fog, CPostEffects::ColourFilter, CPostEffects::Radiosity, CPostEffects::SpeedFX, CPostEffects::NightVision, CPostEffects::InfraredVision, CPostEffects::HeatHazeFX, CPostEffects::UnderWaterRipple, CPostEffects::CCTV, CPostEffects::SetFilterMainColour, CMirrors::CreateBuffer, CMirrors::BuildCameraMatrixForScreens, CWaterCannons::UpdateOne.
// PLT ke kandidat batch4 sendiri (LoadAllRequested
// Models, LoadIpls, EnsureIplsAreInMemory, LoadIpl,
// CastShadowEntityXYZ, PlaceMarkerSet) tidak
// direkam sebagai sink; badan chain jalan asli.
// Sink PLT/GOT badan+closure direkam GOT kedua DSO;
// handler fabrikasi: libc nyata subset (memcpy/
// strchr/strrchr/strcasecmp/strncasecmp/strncmp/
// strcpy/strncpy/strcmp/sprintf/sscanf), malloc/
// fopen return fabrikasi, guard acquire preset,
// GetUppercaseKey hash fabrikasi, CDirectory
// FindItem menulis posn/size, LoadLine maju buffer,
// getIplDef sret def fabrikasi, QuadTree
// ForAllMatching memanggil callback literal sekali
// dengan def fabrikasi, TellStreaming menulis
// needed, GetZoneInfo return zone fabrikasi,
// RwStreamReadChunkHeaderInfo menulis header,
// GetTrianglePoint menulis vec preset, CColSphere
// Set, matrix copy/invert/scale/translate
// fabrikasi, NormaliseAndMag nyata, OS_TimeAccurate
// double preset, waterlevel/processlos/transform
// point, plus handler batch3. Virtual slot 10
// return CRect fabrikasi {-100,100,100,-100};
// virtual lain return tag fabrikasi/null. Isi
// seberang sink tidak diklaim.
// Ditolak per simbol tetap tidak diklaim:
// CPlayerSkin::Shutdown, RemoveRefsForAtomic,
// RasterCreatePostEffects, NightVisionSetLights,
// InfraredVision*Lights*, CSkidmarks::Shutdown,
// SetCustomCarPlateCB/AfterUpgradeCB,
// Interior_c::Furnish, SetRenderModeForShadowType
// (boleh jalan asli sebagai direct callee
// RenderStatic/StoredShadows, sink RwRenderStateSet
// seberangnya direkam), CGridRef::Init,
// RenderFrontendSkinEdit, RemoveEscalatorsForEntity,
// MakeSpaceFor, LoadZoneVehicle, LoadSceneCollision,
// GetDiscInDrive, RequestSpecialChar. Gate/skeleton
// Render_BeforeClouds dan PostEffects::Initialise
// dilewati. Fix Shop_FurnishAisles di Interior.cpp:
// badan penuh dari disassembly orig 0x536314,
// jump table switch i%4, host test /tmp dan
// compile-check source lulus; BELUM TERBUKTI di
// perangkat. File ini hanya compile-check NDK
// android26; ADB offline, verified tidak naik.
