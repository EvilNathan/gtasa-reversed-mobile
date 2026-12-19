// Differential A/B batch besar World/Streaming:
// audit ulang sisa sesudah wave171 (HEAD 19e95df)
// dan jujur -- 17 simbol PLT-only/blr-fabrikasi,
// 9.572 byte, 17 badan, 17 case, satu pola oracle
// GOT-recorder bersama (log sink + state global/
// fabrikasi ternormalisasi + model-check hadir/
// absen per skrip). Verified 12.636/18.265
// (69,18%), cases 15.377 saat ditulis.
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris):
// World/Streaming total 887 = verified 397 +
// reversed 490; reversed belum terklaim DT_TEST
// tepat 187 baris. Sesudah file ini 170 baris;
// cases 15.377 -> 15.394; klaim DT_TEST menutup
// 16.978 baris -> 16.995 (12.636 verified +
// 4.359 reversed menunggu lulus perangkat).
// Case tak-terlihat regex (string-concatenation
// tanpa koma, temuan wave139) diperiksa ulang:
// hanya 4 case (jpeg_huffman_dct_helpers,
// wanted_crimes, generic_matrix_blend,
// w77_nv_texture); simbolnya yang masih belum
// terklaim regex hanya jpeg_fdct_float,
// jpeg_make_c_derived_tbl, dan
// NvCreateTextureFromHHDDSImage -- tidak ada
// yang diklaim file ini, dan 17 simbol di bawah
// tidak ada di case tak-terlihat mana pun.
// Masing-masing tepat 1 baris ledger, status
// `reversed`, subsystem World/Streaming.
//
// Penilaian ulang (alasan baru terhadap label
// blanket keluarga di daftar hindari wave39-171;
// ke-17 simbol ini belum pernah ditolak per
// simbol direct-bl/gate): analisis disasm
// ab39a4ce atas 187 baris sisa menunjukkan hanya
// 34 badan tanpa direct-bl/tail-direct. Dari 34
// itu 17 ditolak per simbol di wave171 dan tetap
// ditolak di sini (CPlayerSkin::Shutdown 16,
// RemoveRefsForAtomic 16, RasterCreatePostEffects
// 40, NightVision/InfraredVision lights 40x4,
// CSkidmarks::Shutdown 40, SetCustomCarPlateCB
// 56 + AfterUpgradeCB 52, Interior_c::Furnish
// 64, CShadows::SetRenderModeForShadowType 148,
// CGridRef::Init 280, CPlayerSkin::
// RenderFrontendSkinEdit 284, CEntity::
// RemoveEscalatorsForEntity 300, plus 2 baris
// __cxx_global_array_dtor 4 byte skeleton/nama
// duplikat). Sisa 17 badan PLT-only itulah yang
// diklaim file ini, dikelompokkan pola oracle
// sama: (a) TXD/texture init -- CCoronas::Init,
// CShadows::Init, C3dMarkers::Init, LoadMarker;
// (b) marker draw -- User3dMarkersDraw,
// DirectionArrowsDraw, RenderIndicatorShadow;
// (c) daun state/sink tunggal -- CStreaming::
// Shutdown, InteriorGroup_c::RemovePed,
// Interior_c::Lounge_AddChairInfo,
// InfraredVisionStoreAndSetLightsForHeatObjects,
// CGlass::FindWindowSectorList, CStreaming::
// RemoveBuildingsNotInArea, CShadows::
// StoreShadowForPedObject, CFallingGlassPane::
// Update; (d) render temp-buffer -- CCoronas::
// RenderSunReflection, CClouds::
// RenderBottomFromHeight. Badan dengan direct-bl
// tidak diklaim (termasuk saudara dekat seperti
// CGlass::Update -> CFallingGlassPane::Update,
// CSpecialFX::Init -> C3dMarkers::Init,
// CStreaming::MakeSpaceFor/LoadZoneVehicle/
// LoadSceneCollision/GetDiscInDrive/
// RequestSpecialChar yang ditolak per simbol
// wave171, Interior_c::Exit/Bedroom/Lounge_Hifi/
// Shop_AddShelfInfo, RenderBuffer::
// RenderStuffInBuffer, C3dMarker::
// UpdateZCoordinate/AddMarker, CMirrors,
// CIplStore::LoadAllRemainingIpls -- semuanya
// direct-bl/tail-direct, tetap tanpa klaim).
// Isi seberang sink (TXD/RW/GL/audio/streaming
// sungguhan) tidak diklaim; perekam GOT kedua
// DSO menggantikannya dengan preset + fabrikasi
// yang dinyatakan eksplisit per sink di bawah.
// Callback literal: User3dMarkerAtomicCB
// diteruskan apa adanya ke perekam
// RpClumpForAllAtomics (dikenali sebagai tag CB
// kedua sisi; perekam boleh memanggilnya sekali
// pada fabrikasi atomic dalam mode yang
// dinyatakan, badan callback itu sendiri tidak
// diklaim). Virtual blr (DeleteRwObject slot
// +0x48, AsAtomicModelInfoPtr slot +0x10,
// CreateInstance slot +0x58) diarahkan ke
// fabrikasi vtable perekam literal.
//
// Bukti badan (TERAMATI disasm/dynsym/relokasi
// libGTASA.so ab39a4ce di samptest, alamat+
// ukuran sama ledger; hash terkunci 12527bfd
// BELUM TERBUKTI untuk rincian slot ini):
// tiap badan hanya memanggil sink PLT yang
// didaftarkan per case di bawah (daftar sink +
// alamat target orig per case) atau blr virtual
// di atas; tidak ada direct-bl. Sink GOT
// diganti perekam kedua DSO (rev dicoba nama
// rev_ + nama polos, semua slot bernama itu
// dipatch dan dipulihkan sesudah case; kode
// lain pemakai slot tidak jalan selama case
// kecuali kode test sendiri yang berbagi slot
// rev -- perekam bukan-klaim di luar klaim;
// setup gagal eksplisit bila fn orig bukan
// base+alamat ledger persis, slot GOT fungsi
// orig tidak menunjuk target ledger, slot GOT
// data global orig/rev tidak menunjuk storage
// yang di-seed, global rev hilang, atau slot
// sink hilang di salah satu DSO). Global orig
// di-seed in-place base+alamat symtab, rev via
// revNamedFn rev_<nama> (static TU rev via
// rev__ZL.../rev__ZZ...); global yang tidak
// terdefinisi di rev (TempVertexBuffer,
// TempBufferRenderIndexList, kedua counter
// TempBuffer, gpCloudTex) adalah storage orig
// bersama -- di-seed in-place sebelum tiap sisi,
// disimpan/dipulihkan utuh sesudah case, sama
// seperti global per sisi. Nilai semua global
// yang disentuh disimpan dan dipulihkan utuh
// sesudah case. Flag reentransi perekam
// disimpan/dipulihkan di invokeClaim agar sink
// luar sesudah reentransi tetap terekam
// (pelajaran wave167-171). Asimetri dinyatakan:
// alamat storage global/fabrikasi/stack berbeda
// antar sisi secara inheren; perekam hanya
// mencatat tag fabrikasi/global + hash
// ternormalisasi persis (kata pointer sejajar
// yang menunjuk fabrikasi/global/vtable
// fabrikasi/callback literal diganti kode tag
// sebelum hash). Oracle log+state persis +
// model-check hadir/absen per skrip; tiap
// simbol dipanggil dan dibedakan skripnya
// (cabang, preset sink, mutasi perekam sekali
// per skrip di sink yang dinyatakan, reentransi
// klaim yang sama di sink yang dinyatakan;
// panggilan kedua memakai fabrikasi yang sama
// tanpa seed ulang kecuali dinyatakan; hasil
// sink ditangkap sebelum mutasi).
//
// Semantik perekam yang menulis state dinyatakan
// eksplisit (fabrikasi sink, bukan klaim isi
// seberang sink): GetModelInfo menulis id preset;
// RenderStateGet menulis nilai preset ke slot
// ms_imf; GetBonePosition menulis pos preset;
// CalcScreenCoors menulis screen/w/h preset;
// CrossProduct/Normalise/CMatrix ctor/Attach/
// SetUnity/operator=/operator*/UpdateRW meniru
// semantik state sink-nya pada fabrikasi/stack
// (salin blok 0x40, m_pRwMat/m_owner, basis
// identitas, hasil kali) agar aritmetika badan
// klaim teramati; CRGBA ctor menulis 4 byte
// argumennya. Sink lain hanya mencatat +
// mengembalikan preset (tag fabrikasi/int/float/
// bool per panggilan).
//
// Fix source gelombang ini (terbukti disasm
// ab39a4ce): COLMISSIONMARKER di TU Shadows
// orig adalah CRGBA(255,0,0,255) --
// _GLOBAL__sub_I_Shadows.cpp 0x23979C memanggil
// CRGBA ctor (255,0,0,255) pada 0xCEB1B0;
// rev sebelumnya static uint8[4] nol tanpa
// penulis. Diperbaiki jadi {255,0,0,255} di
// source/game/Renderer/Shadows.cpp + host test
// tests/test_shadows.cpp. Tanpa fix itu case
// RenderIndicatorShadow akan gagal jujur
// (r/g/b 0,0,0 vs 255,0,0 pada seed awal).
//
// Yang ditolak file ini: 170 baris sisa lain
// (direct-bl/tail-direct, gate/skeleton/dtor,
// orkestrasi besar CStreaming/CIplStore/
// Interior/CShadows/C3dMarkers/CMirrors/
// CPostEffects/CGlass/CClouds/CCoronas selain
// 17 di atas, dan daftar hindari wave39-171
// utuh selain badan daun PLT-only ini).
//
// Unchecked: isi seberang sink tidak diklaim
// (perekam menggantikannya), sink memutasi slot
// GOT itu sendiri, global/fabrikasi yang
// beralias satu sama lain (fabrikasi terpisah),
// reentransi lintas klaim tidak diskrip, slot
// GOT/global rev di DSO terkunci 12527bfd belum
// teruji (setup gagal eksplisit bila hilang),
// dynamic-init libdtrev dineuter infra
// (fabrikasi/global di-seed per skrip jadi tidak
// bergantung padanya, kecuali COLMISSIONMARKER
// yang kini volatile .data {255,0,0,255} dan WindShift
// static TU rev (_ZL9WindShift) yang di-seed
// in-place kedua sisi; static Shadows diganti
// nama internal COLMISSIONMARKER_SHADOWS agar
// unik -- nama _ZL16COLMISSIONMARKER juga
// didefinisikan static di Script4Free.cpp
// sehingga aturan globalize build_apk.sh
// (count==1) tidak mengekspor rev_-nya dan
// seed rev tidak bisa menunjuk salinan Shadows),
// jadwal reload global lain dari
// yang dimutasi per skrip tidak diskrip.
//
// Klaim file ini: 17 simbol, 17 case, `reversed`,
// dipanggil literal di body case-nya:
//   bw_streaming_shutdown
//     _ZN10CStreaming8ShutdownEv 0x391680
//   bw_load_marker
//     _ZN10C3dMarkers10LoadMarkerEPKc 0x6E78A8
//   bw_lounge_add_chair_info
//     _ZN10Interior_c19Lounge_AddChairInfoEiiP7CEntity
//     0x53377C
//   bw_coronas_init _ZN8CCoronas4InitEv 0x6C7004
//   bw_infrared_store_heat
//     _ZN12CPostEffects45InfraredVisionStoreAndSet
//     LightsForHeatObjectsEP4CPed 0x6DAF64
//   bw_render_indicator_shadow
//     _ZN8CShadows21RenderIndicatorShadowEyhP9Rw
//     TextureP7CVectorffffs 0x6E25F4
//   bw_find_window_sector_list
//     _ZN6CGlass20FindWindowSectorListER8CPtrList
//     PfPP7CEntityfff 0x6D2214
//   bw_interior_group_remove_ped
//     _ZN15InteriorGroup_c9RemovePedEP4CPed
//     0x531968
//   bw_user_3d_markers_draw
//     _ZN10C3dMarkers17User3dMarkersDrawEv 0x6E38AC
//   bw_remove_buildings_not_in_area
//     _ZN10CStreaming24RemoveBuildingsNotInAreaEi
//     0x3979AC
//   bw_store_shadow_for_ped_object
//     _ZN8CShadows23StoreShadowForPedObjectEP7CEntity
//     ffffff 0x6DE5C4
//   bw_falling_glass_pane_update
//     _ZN17CFallingGlassPane6UpdateEv 0x6D036C
//   bw_3d_markers_init _ZN10C3dMarkers4InitEv
//     0x6E41DC
//   bw_shadows_init _ZN8CShadows4InitEv 0x6DD170
//   bw_direction_arrows_draw
//     _ZN10C3dMarkers19DirectionArrowsDrawEv
//     0x6E3B84
//   bw_render_sun_reflection
//     _ZN8CCoronas19RenderSunReflectionEv 0x6C6958
//   bw_render_bottom_from_height
//     _ZN7CClouds22RenderBottomFromHeightEv
//     0x6C3E80
//
// BELUM TERBUKTI: file ini belum dijalankan di
// perangkat; verified tidak naik karena file
// ini ditulis. Integrator: regen
// cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py; case yang
// lulus menaikkan tepat simbol daftarnya.

#define _GNU_SOURCE 1
#include "../framework.h"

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

namespace batchworld {

// ---------------------------------------------------- outcome + fake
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
constexpr size_t kFabSize = 0x600;
alignas(16) static unsigned char g_fab[2][kNumFab][kFabSize];
int g_side = 0;
void* g_claimFn[2] = {};
bool g_inClaim = false;
bool g_inRecorder = false;
std::function<void()> g_invokeFn;
std::function<void(int)> g_mutFn;
int g_mutSink = -1;
int g_mutAt = 1;
int g_mutMode = 0;
bool g_mutated = false;
void* g_cbFn[2] = {}; // callback literal per sisi

unsigned char* fab(int side, int i) { return g_fab[side][i]; }
std::string globTag(const void* p);

std::string ptrTag(const void* p) {
    if (!p) return "NULL";
    const unsigned char* q =
        reinterpret_cast<const unsigned char*>(p);
    for (int i = 0; i < kNumFab; ++i) {
        const unsigned char* base = g_fab[g_side][i];
        if (q >= base && q < base + kFabSize)
            return "F" + num(i) + "+0x" +
                   num((long long)(q - base));
    }
    if (p == g_cbFn[g_side]) return "CB";
    std::string gt = globTag(p);
    if (!gt.empty()) return gt;
    return "asing";
}
// this stack (CMatrix/CVector/CRGBA lokal badan
// klaim): tag fabrikasi/global bila dikenal,
// selain itu label stack eksplisit.
std::string selfTag(const void* p) {
    std::string s = ptrTag(p);
    return s == "asing" ? "stack" : s;
}
std::string vecTag(const Vec& v) {
    return "(" + fhex(v.x) + "," + fhex(v.y) + "," +
           fhex(v.z) + ")";
}
std::string strTag(const char* s) {
    if (!s) return "NULL";
    std::string r = "\"";
    for (int i = 0; i < 40 && s[i]; ++i)
        r += (s[i] >= 32 && s[i] < 127) ? s[i] : '?';
    return r + "\"";
}

// ---------------------------------------------------------- globals
struct GDesc {
    const char* name;    // nama GOT/storage orig
    uintptr_t addr;      // alamat ledger/symtab orig
    size_t size;
    const char* revName; // rev_<nama>; nullptr = shared orig
    bool staticLocal;    // akses adrp, tanpa slot GOT wajib
    size_t snapOff;
    size_t snapSize; // 0 = size
};
constexpr int kMaxGlob = 24;
const GDesc* g_gdesc = nullptr;
int g_nGlob = 0;
void* g_glob[2][kMaxGlob] = {};
uintptr_t g_base[2] = {};

unsigned char* glob(int side, int i) {
    return reinterpret_cast<unsigned char*>(g_glob[side][i]);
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
            if (q >= base && q < base + g_gdesc[i].size)
                code = 0x610B000000000000ull |
                       (uint64_t)i << 24 | (uint64_t)(q - base);
        }
        if (!code && (void*)w == g_cbFn[g_side])
            code = 0xCB00000000000000ull;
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
        s += hashTag(glob(g_side, i) + g_gdesc[i].snapOff, sn);
    }
    s += "]f[";
    for (int i = 0; i < kNumFab; ++i) {
        if (i) s += ",";
        s += hashTag(g_fab[g_side][i], kFabSize);
    }
    return s + "]";
}

// ---------------------------------------------------------- preset
enum Sink {
    kFreeAlign, kDirDtor, kOpDelete, kGetModelInfo,
    kRequestModel, kLoadAllReq, kAddRef, kClumpCreate,
    kFrameIdentity, kClumpAddAtomic, kAddInteriorInfo,
    kPushTxd, kFindTxdSlot, kSetCurrentTxd,
    kTextureRead, kPopTxd, kStoreSetLights,
    kPlaceMarkerSet, kPopRemovePed, kRenderStateGet,
    kRenderStateSet, kSinf, kFrameTranslate,
    kClumpForAllAtomics, kClumpRender, kGetBonePos,
    kFindPlayerPed, kIsSphereVisible, kCrossProduct,
    kReportGlass, kCRGBACtor, kRand, kAddGlass,
    kChangeDir, kMatrixCtor, kMatrixUpdateRW,
    kMatrixAttach, kMatrixSetUnity, kNormalise,
    kMatrixMul, kMatrixAssign, kMatrixDtor,
    kFrameUpdateObjects, kIm3DTransform,
    kIm3DRenderIndexed, kIm3DEnd, kInitSpriteBuffer,
    kCalcScreenCoors, kRenderBufferedSprite,
    kFlushSpriteBuffer, kVirtAsAtomic, kVirtDeleteRw,
    kVirtCreateInstance, kNumSinks
};
const char* kSinkName[kNumSinks] = {
    "FreeAlign", "CDirectoryD1", "OpDelete",
    "GetModelInfo", "RequestModel", "LoadAllRequested",
    "AddRef", "RpClumpCreate", "RwFrameSetIdentity",
    "RpClumpAddAtomic", "AddInteriorInfo",
    "PushCurrentTxd", "FindTxdSlot", "SetCurrentTxd",
    "RwTextureRead", "PopCurrentTxd", "StoreSetLightsIR",
    "PlaceMarkerSet", "PopulationRemovePed",
    "RwRenderStateGet", "RwRenderStateSet", "sinf",
    "RwFrameTranslate", "RpClumpForAllAtomics",
    "RpClumpRender", "GetBonePosition", "FindPlayerPed",
    "IsSphereVisible", "CrossProduct",
    "ReportGlassCollision", "CRGBACtor", "rand",
    "FxAddGlass", "ChangeDir", "CMatrixCtor",
    "CMatrixUpdateRW", "CMatrixAttach",
    "CMatrixSetUnity", "CVectorNormalise", "CMatrixMul",
    "CMatrixAssign", "CMatrixDtor",
    "RwFrameUpdateObjects", "RwIm3DTransform",
    "RwIm3DRenderIndexed", "RwIm3DEnd",
    "InitSpriteBuffer", "CalcScreenCoors",
    "RenderBufferedOneXLUSprite", "FlushSpriteBuffer",
    "VirtAsAtomic", "VirtDeleteRwObject",
    "VirtCreateInstance"};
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
    bool saved = g_inClaim;
    g_inClaim = true;
    if (g_invokeFn) g_invokeFn();
    g_inClaim = saved;
}
void maybeMutate(int sink) {
    if (g_mutated || !g_mutMode || sink != g_mutSink ||
        g_count[sink] != g_mutAt || !g_mutFn)
        return;
    g_mutated = true;
    g_inRecorder = true;
    out("mutasi(mode=" + num(g_mutMode) + ")");
    g_inRecorder = false;
    g_mutFn(g_mutMode);
}
void logSink(int sink, const std::string& args) {
    g_inRecorder = true;
    out(std::string(kSinkName[sink]) + "[sink](" + args +
        "," + snap() + ")");
    g_inRecorder = false;
}
void dumpState() {
    std::string s = "state";
    for (int i = 0; i < kNumSinks; ++i)
        if (g_count[i])
            s += " " + std::string(kSinkName[i]) + "=" +
                 num(g_count[i]);
    out(s + " " + snap());
}

// ---------------------------------------------------------- perekam
void rec_FreeAlign(void* p) {
    if (!recActive()) return;
    ++g_count[kFreeAlign];
    logSink(kFreeAlign, "p=" + ptrTag(p));
    maybeMutate(kFreeAlign);
}
void rec_DirDtor(void* p) {
    if (!recActive()) return;
    ++g_count[kDirDtor];
    logSink(kDirDtor, "this=" + ptrTag(p));
    maybeMutate(kDirDtor);
}
void rec_OpDelete(void* p) {
    if (!recActive()) return;
    ++g_count[kOpDelete];
    logSink(kOpDelete, "p=" + ptrTag(p));
    maybeMutate(kOpDelete);
}
void* rec_GetModelInfo(const char* name, int* id) {
    if (!recActive()) return nullptr;
    ++g_count[kGetModelInfo];
    int v = g_pre.retInt[kGetModelInfo][callIdx(kGetModelInfo)];
    if (id) *id = v;
    void* ret = retPtr(kGetModelInfo);
    logSink(kGetModelInfo, "name=" + strTag(name) +
                               ",id=" + num(v) +
                               ",ret=" + ptrTag(ret));
    maybeMutate(kGetModelInfo);
    return ret;
}
void rec_RequestModel(int id, int flags) {
    if (!recActive()) return;
    ++g_count[kRequestModel];
    logSink(kRequestModel,
            "id=" + num(id) + ",flags=" + num(flags));
    maybeMutate(kRequestModel);
}
void rec_LoadAllReq(bool priority) {
    if (!recActive()) return;
    ++g_count[kLoadAllReq];
    logSink(kLoadAllReq, "priority=" + num(priority ? 1 : 0));
    maybeMutate(kLoadAllReq);
}
void rec_AddRef(void* p) {
    if (!recActive()) return;
    ++g_count[kAddRef];
    logSink(kAddRef, "this=" + ptrTag(p));
    maybeMutate(kAddRef);
}
void* rec_ClumpCreate() {
    if (!recActive()) return nullptr;
    ++g_count[kClumpCreate];
    void* ret = retPtr(kClumpCreate);
    logSink(kClumpCreate, "ret=" + ptrTag(ret));
    maybeMutate(kClumpCreate);
    return ret;
}
void rec_FrameIdentity(void* p) {
    if (!recActive()) return;
    ++g_count[kFrameIdentity];
    logSink(kFrameIdentity, "frame=" + ptrTag(p));
    maybeMutate(kFrameIdentity);
}
void rec_ClumpAddAtomic(void* clump, void* atomic) {
    if (!recActive()) return;
    ++g_count[kClumpAddAtomic];
    logSink(kClumpAddAtomic, "clump=" + ptrTag(clump) +
                                 ",atomic=" + ptrTag(atomic));
    maybeMutate(kClumpAddAtomic);
}
void rec_AddInteriorInfo(void* self, int type, float x,
                         float y, int dir, void* entity) {
    if (!recActive()) return;
    ++g_count[kAddInteriorInfo];
    logSink(kAddInteriorInfo,
            "this=" + ptrTag(self) + ",type=" + num(type) +
                ",x=" + fhex(x) + ",y=" + fhex(y) +
                ",dir=" + num(dir) +
                ",entity=" + ptrTag(entity));
    maybeMutate(kAddInteriorInfo);
}
void rec_PushTxd() {
    if (!recActive()) return;
    ++g_count[kPushTxd];
    logSink(kPushTxd, "");
    maybeMutate(kPushTxd);
}
int rec_FindTxdSlot(const char* name) {
    if (!recActive()) return 0;
    ++g_count[kFindTxdSlot];
    int ret = g_pre.retInt[kFindTxdSlot][callIdx(kFindTxdSlot)];
    logSink(kFindTxdSlot,
            "name=" + strTag(name) + ",ret=" + num(ret));
    maybeMutate(kFindTxdSlot);
    return ret;
}
void rec_SetCurrentTxd(int slot, const char* name) {
    if (!recActive()) return;
    ++g_count[kSetCurrentTxd];
    logSink(kSetCurrentTxd, "slot=" + num(slot) +
                                ",name=" + strTag(name));
    maybeMutate(kSetCurrentTxd);
}
void* rec_TextureRead(const char* name, const char* mask) {
    if (!recActive()) return nullptr;
    ++g_count[kTextureRead];
    void* ret = retPtr(kTextureRead);
    logSink(kTextureRead, "name=" + strTag(name) +
                              ",mask=" + strTag(mask) +
                              ",ret=" + ptrTag(ret));
    maybeMutate(kTextureRead);
    return ret;
}
void rec_PopTxd() {
    if (!recActive()) return;
    ++g_count[kPopTxd];
    logSink(kPopTxd, "");
    maybeMutate(kPopTxd);
}
void rec_StoreSetLights() {
    if (!recActive()) return;
    ++g_count[kStoreSetLights];
    logSink(kStoreSetLights, "");
    maybeMutate(kStoreSetLights);
}
void rec_PlaceMarkerSet(uint64_t id, uint16_t type, Vec& pos,
                        float size, uint8_t r, uint8_t g,
                        uint8_t b, uint8_t a,
                        uint16_t pulsePeriod,
                        float pulseFraction,
                        int16_t rotateRate) {
    if (!recActive()) return;
    ++g_count[kPlaceMarkerSet];
    logSink(kPlaceMarkerSet,
            "id=" + num((long long)id) +
                ",type=" + num(type) + ",pos=" + vecTag(pos) +
                ",size=" + fhex(size) + ",r=" + num(r) +
                ",g=" + num(g) + ",b=" + num(b) +
                ",a=" + num(a) +
                ",pulse=" + num(pulsePeriod) +
                ",frac=" + fhex(pulseFraction) +
                ",rot=" + num(rotateRate));
    maybeMutate(kPlaceMarkerSet);
}
void rec_PopRemovePed(void* ped) {
    if (!recActive()) return;
    ++g_count[kPopRemovePed];
    logSink(kPopRemovePed, "ped=" + ptrTag(ped));
    maybeMutate(kPopRemovePed);
}
void rec_RenderStateGet(int state, void* outPtr) {
    if (!recActive()) return;
    ++g_count[kRenderStateGet];
    int v = g_pre.retInt[kRenderStateGet][callIdx(kRenderStateGet)];
    if (outPtr) *reinterpret_cast<int*>(outPtr) = v;
    logSink(kRenderStateGet, "state=" + num(state) +
                                 ",out=" + ptrTag(outPtr) +
                                 ",val=" + num(v));
    maybeMutate(kRenderStateGet);
}
void rec_RenderStateSet(int state, void* value) {
    if (!recActive()) return;
    ++g_count[kRenderStateSet];
    uintptr_t v = reinterpret_cast<uintptr_t>(value);
    std::string vs = v < 0x10000 ? num((long long)v)
                                 : ptrTag(value);
    logSink(kRenderStateSet,
            "state=" + num(state) + ",value=" + vs);
    maybeMutate(kRenderStateSet);
}
float rec_Sinf(float x) {
    if (!recActive()) return 0.0f;
    ++g_count[kSinf];
    float ret = g_pre.retFloat[kSinf][callIdx(kSinf)];
    logSink(kSinf, "x=" + fhex(x) + ",ret=" + fhex(ret));
    maybeMutate(kSinf);
    return ret;
}
void rec_FrameTranslate(void* frame, const Vec* pos,
                        int combine) {
    if (!recActive()) return;
    ++g_count[kFrameTranslate];
    logSink(kFrameTranslate,
            "frame=" + ptrTag(frame) + ",pos=" +
                (pos ? vecTag(*pos) : std::string("NULL")) +
                ",combine=" + num(combine));
    maybeMutate(kFrameTranslate);
}
bool g_invokeCallback = false;
void* rec_ClumpForAllAtomics(void* clump, void* cb,
                             void* data) {
    if (!recActive()) return nullptr;
    ++g_count[kClumpForAllAtomics];
    logSink(kClumpForAllAtomics,
            "clump=" + ptrTag(clump) + ",cb=" + ptrTag(cb) +
                ",data=" + ptrTag(data));
    if (g_invokeCallback && cb) {
        // Emulasi sink: callback literal dipanggil
        // sekali pada fabrikasi atomic F20; badan
        // callback tidak diklaim.
        using Cb = void* (*)(void*, void*);
        void* r = reinterpret_cast<Cb>(cb)(fab(g_side, 20),
                                           data);
        g_inRecorder = true;
        out("callback-literal(ret=" + ptrTag(r) + "," +
            snap() + ")");
        g_inRecorder = false;
    }
    maybeMutate(kClumpForAllAtomics);
    return clump;
}
void* rec_ClumpRender(void* clump) {
    if (!recActive()) return nullptr;
    ++g_count[kClumpRender];
    logSink(kClumpRender, "clump=" + ptrTag(clump));
    maybeMutate(kClumpRender);
    return clump;
}
void rec_GetBonePos(void* self, Vec& outVec, uint32_t bone,
                    bool update) {
    if (!recActive()) return;
    ++g_count[kGetBonePos];
    Vec v = g_pre.retVec[kGetBonePos][callIdx(kGetBonePos)];
    outVec = v;
    logSink(kGetBonePos, "this=" + ptrTag(self) +
                             ",bone=" + num(bone) +
                             ",update=" + num(update ? 1 : 0) +
                             ",out=" + vecTag(v));
    maybeMutate(kGetBonePos);
}
void* rec_FindPlayerPed(int player) {
    if (!recActive()) return nullptr;
    ++g_count[kFindPlayerPed];
    void* ret = retPtr(kFindPlayerPed);
    logSink(kFindPlayerPed, "player=" + num(player) +
                                ",ret=" + ptrTag(ret));
    maybeMutate(kFindPlayerPed);
    return ret;
}
bool rec_IsSphereVisible(void* self, const Vec& pos,
                         float radius) {
    if (!recActive()) return false;
    ++g_count[kIsSphereVisible];
    bool ret = g_pre.retBool[kIsSphereVisible]
                            [callIdx(kIsSphereVisible)] != 0;
    logSink(kIsSphereVisible,
            "this=" + ptrTag(self) + ",pos=" + vecTag(pos) +
                ",radius=" + fhex(radius) +
                ",ret=" + num(ret ? 1 : 0));
    maybeMutate(kIsSphereVisible);
    return ret;
}
Vec rec_CrossProduct(const Vec& a, const Vec& b) {
    if (!recActive()) return {0, 0, 0};
    ++g_count[kCrossProduct];
    Vec r{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
          a.x * b.y - a.y * b.x};
    logSink(kCrossProduct, "a=" + vecTag(a) +
                               ",b=" + vecTag(b) +
                               ",ret=" + vecTag(r));
    maybeMutate(kCrossProduct);
    return r;
}
void rec_ReportGlass(void* self, int event, Vec& pos) {
    if (!recActive()) return;
    ++g_count[kReportGlass];
    logSink(kReportGlass, "this=" + ptrTag(self) +
                              ",event=" + num(event) +
                              ",pos=" + vecTag(pos));
    maybeMutate(kReportGlass);
}
void rec_CRGABCtor(void* self, uint8_t r, uint8_t g,
                   uint8_t b, uint8_t a) {
    if (!recActive()) return;
    ++g_count[kCRGBACtor];
    unsigned char* p = reinterpret_cast<unsigned char*>(self);
    p[0] = r; p[1] = g; p[2] = b; p[3] = a;
    logSink(kCRGBACtor, "this=" + selfTag(self) +
                            ",r=" + num(r) + ",g=" + num(g) +
                            ",b=" + num(b) + ",a=" + num(a));
    maybeMutate(kCRGBACtor);
}
int rec_Rand() {
    if (!recActive()) return 0;
    ++g_count[kRand];
    int ret = g_pre.retInt[kRand][callIdx(kRand)];
    logSink(kRand, "ret=" + num(ret));
    maybeMutate(kRand);
    return ret;
}
void rec_AddGlass(void* self, Vec& pos, void* colour,
                  float size, int type) {
    if (!recActive()) return;
    ++g_count[kAddGlass];
    uint32_t c = 0;
    if (colour) std::memcpy(&c, colour, 4);
    logSink(kAddGlass, "this=" + ptrTag(self) +
                           ",pos=" + vecTag(pos) +
                           ",colour=" + hex32(c) +
                           ",size=" + fhex(size) +
                           ",type=" + num(type));
    maybeMutate(kAddGlass);
}
void rec_ChangeDir(const char* dir) {
    if (!recActive()) return;
    ++g_count[kChangeDir];
    logSink(kChangeDir, "dir=" + strTag(dir));
    maybeMutate(kChangeDir);
}
// CMatrix sink emulation: blok 0x40 + m_pRwMat
// +0x40 + m_owner +0x48 (layout TERAMATI).
void matCopyBlock(void* dst, const void* src) {
    std::memcpy(dst, src, 0x40);
}
std::string matTag(const void* m) {
    if (!m) return "NULL";
    const unsigned char* p =
        reinterpret_cast<const unsigned char*>(m);
    void* rw;
    uint32_t owner;
    std::memcpy(&rw, p + 0x40, 8);
    std::memcpy(&owner, p + 0x48, 4);
    return "mat(hash=" + hashTag(p, 0x40) +
           ",rw=" + ptrTag(rw) + ",owner=" + num(owner) + ")";
}
void rec_MatrixCtor(void* self, void* rw, bool owner) {
    if (!recActive()) return;
    ++g_count[kMatrixCtor];
    if (rw) matCopyBlock(self, rw);
    *reinterpret_cast<void**>(
        reinterpret_cast<unsigned char*>(self) + 0x40) = rw;
    *reinterpret_cast<uint32_t*>(
        reinterpret_cast<unsigned char*>(self) + 0x48) =
        owner ? 1u : 0u;
    logSink(kMatrixCtor, "this=" + selfTag(self) +
                             ",rw=" + ptrTag(rw) +
                             ",owner=" + num(owner ? 1 : 0) +
                             "," + matTag(self));
    maybeMutate(kMatrixCtor);
}
void rec_MatrixUpdateRW(const void* self) {
    if (!recActive()) return;
    ++g_count[kMatrixUpdateRW];
    void* rw = *reinterpret_cast<void* const*>(
        reinterpret_cast<const unsigned char*>(self) + 0x40);
    if (rw) matCopyBlock(rw, self);
    logSink(kMatrixUpdateRW,
            "this=" + selfTag(self) + "," + matTag(self));
    maybeMutate(kMatrixUpdateRW);
}
void rec_MatrixAttach(void* self, void* rw, bool owner) {
    if (!recActive()) return;
    ++g_count[kMatrixAttach];
    *reinterpret_cast<void**>(
        reinterpret_cast<unsigned char*>(self) + 0x40) = rw;
    *reinterpret_cast<uint32_t*>(
        reinterpret_cast<unsigned char*>(self) + 0x48) =
        owner ? 1u : 0u;
    if (rw) matCopyBlock(self, rw);
    logSink(kMatrixAttach, "this=" + selfTag(self) +
                               ",rw=" + ptrTag(rw) +
                               ",owner=" + num(owner ? 1 : 0) +
                               "," + matTag(self));
    maybeMutate(kMatrixAttach);
}
void rec_MatrixSetUnity(void* self) {
    if (!recActive()) return;
    ++g_count[kMatrixSetUnity];
    float* f = reinterpret_cast<float*>(self);
    for (int i = 0; i < 16; ++i) f[i] = 0.0f;
    f[0] = f[5] = f[10] = 1.0f;
    logSink(kMatrixSetUnity,
            "this=" + selfTag(self) + "," + matTag(self));
    maybeMutate(kMatrixSetUnity);
}
void rec_Normalise(void* self) {
    if (!recActive()) return;
    ++g_count[kNormalise];
    Vec& v = *reinterpret_cast<Vec*>(self);
    float mag = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    Vec before = v;
    if (mag != 0.0f) {
        v.x /= mag; v.y /= mag; v.z /= mag;
    }
    logSink(kNormalise, "this=" + selfTag(self) +
                            ",before=" + vecTag(before) +
                            ",after=" + vecTag(v));
    maybeMutate(kNormalise);
}
struct MatRet {
    unsigned char b[0x50];
    ~MatRet() {}
};
MatRet rec_MatrixMul(const void* a, const void* b) {
    MatRet r;
    std::memset(r.b, 0, sizeof r.b);
    if (!recActive()) return r;
    ++g_count[kMatrixMul];
    const float* A = reinterpret_cast<const float*>(a);
    const float* B = reinterpret_cast<const float*>(b);
    float* R = reinterpret_cast<float*>(r.b);
    for (int col = 0; col < 3; ++col)
        for (int row = 0; row < 3; ++row) {
            float s = 0.0f;
            for (int k = 0; k < 3; ++k)
                s += A[k * 4 + row] * B[col * 4 + k];
            R[col * 4 + row] = s;
        }
    for (int row = 0; row < 3; ++row) {
        float s = A[12 + row];
        for (int k = 0; k < 3; ++k)
            s += A[k * 4 + row] * B[12 + k];
        R[12 + row] = s;
    }
    logSink(kMatrixMul, "a=" + matTag(a) + ",b=" + matTag(b) +
                            ",ret=" + matTag(r.b));
    maybeMutate(kMatrixMul);
    return r;
}
void* rec_MatrixAssign(void* self, const void* other) {
    if (!recActive()) return self;
    ++g_count[kMatrixAssign];
    matCopyBlock(self, other);
    void* rw = *reinterpret_cast<void**>(
        reinterpret_cast<unsigned char*>(self) + 0x40);
    if (rw) matCopyBlock(rw, self);
    logSink(kMatrixAssign, "this=" + selfTag(self) +
                               ",other=" + matTag(other) +
                               "," + matTag(self));
    maybeMutate(kMatrixAssign);
    return self;
}
void rec_MatrixDtor(void* self) {
    if (!recActive()) return;
    ++g_count[kMatrixDtor];
    logSink(kMatrixDtor,
            "this=" + selfTag(self) + "," + matTag(self));
    maybeMutate(kMatrixDtor);
}
void rec_FrameUpdateObjects(void* frame) {
    if (!recActive()) return;
    ++g_count[kFrameUpdateObjects];
    logSink(kFrameUpdateObjects, "frame=" + ptrTag(frame));
    maybeMutate(kFrameUpdateObjects);
}
void* rec_Im3DTransform(void* verts, uint32_t count,
                        void* matrix, uint32_t flags) {
    if (!recActive()) return nullptr;
    ++g_count[kIm3DTransform];
    void* ret = g_pre.retBool[kIm3DTransform]
                             [callIdx(kIm3DTransform)]
                    ? verts
                    : nullptr;
    logSink(kIm3DTransform,
            "verts=" + ptrTag(verts) +
                ",count=" + num(count) +
                ",matrix=" + ptrTag(matrix) +
                ",flags=" + num(flags) +
                ",ret=" + (ret ? "verts" : "NULL"));
    maybeMutate(kIm3DTransform);
    return ret;
}
void rec_Im3DRenderIndexed(int type, void* indices,
                           int count) {
    if (!recActive()) return;
    ++g_count[kIm3DRenderIndexed];
    logSink(kIm3DRenderIndexed,
            "type=" + num(type) +
                ",indices=" + ptrTag(indices) +
                ",count=" + num(count));
    maybeMutate(kIm3DRenderIndexed);
}
void rec_Im3DEnd() {
    if (!recActive()) return;
    ++g_count[kIm3DEnd];
    logSink(kIm3DEnd, "");
    maybeMutate(kIm3DEnd);
}
void rec_InitSpriteBuffer() {
    if (!recActive()) return;
    ++g_count[kInitSpriteBuffer];
    logSink(kInitSpriteBuffer, "");
    maybeMutate(kInitSpriteBuffer);
}
bool rec_CalcScreenCoors(const Vec& pos, Vec* screen, float* w,
                         float* h, bool a, bool b) {
    if (!recActive()) return false;
    ++g_count[kCalcScreenCoors];
    int i = callIdx(kCalcScreenCoors);
    Vec v = g_pre.retVec[kCalcScreenCoors][i];
    if (screen) *screen = v;
    if (w) *w = g_pre.retFloat[kCalcScreenCoors][i];
    if (h) *h = g_pre.retFloat[kCalcScreenCoors][i] * 2.0f;
    bool ret = g_pre.retBool[kCalcScreenCoors][i] != 0;
    logSink(kCalcScreenCoors,
            "pos=" + vecTag(pos) + ",screen=" + vecTag(v) +
                ",w=" + fhex(w ? *w : 0.0f) +
                ",h=" + fhex(h ? *h : 0.0f) +
                ",a=" + num(a ? 1 : 0) +
                ",b=" + num(b ? 1 : 0) +
                ",ret=" + num(ret ? 1 : 0));
    maybeMutate(kCalcScreenCoors);
    return ret;
}
void rec_RenderBufferedSprite(float x, float y, float z,
                              float w, float h, uint8_t r,
                              uint8_t g, uint8_t b,
                              int16_t alpha256, float rhw,
                              uint8_t alpha) {
    if (!recActive()) return;
    ++g_count[kRenderBufferedSprite];
    logSink(kRenderBufferedSprite,
            "x=" + fhex(x) + ",y=" + fhex(y) +
                ",z=" + fhex(z) + ",w=" + fhex(w) +
                ",h=" + fhex(h) + ",r=" + num(r) +
                ",g=" + num(g) + ",b=" + num(b) +
                ",a256=" + num(alpha256) +
                ",rhw=" + fhex(rhw) +
                ",alpha=" + num(alpha));
    maybeMutate(kRenderBufferedSprite);
}
void rec_FlushSpriteBuffer() {
    if (!recActive()) return;
    ++g_count[kFlushSpriteBuffer];
    logSink(kFlushSpriteBuffer, "");
    maybeMutate(kFlushSpriteBuffer);
}
// Virtual fabrikasi (callback literal vtable).
void* rec_VirtAsAtomic(void* self) {
    if (!recActive()) return nullptr;
    ++g_count[kVirtAsAtomic];
    void* ret = retPtr(kVirtAsAtomic);
    logSink(kVirtAsAtomic, "this=" + ptrTag(self) +
                               ",ret=" + ptrTag(ret));
    maybeMutate(kVirtAsAtomic);
    return ret;
}
void rec_VirtDeleteRw(void* self) {
    if (!recActive()) return;
    ++g_count[kVirtDeleteRw];
    logSink(kVirtDeleteRw, "this=" + ptrTag(self));
    maybeMutate(kVirtDeleteRw);
}
void* rec_VirtCreateInstance(void* self) {
    if (!recActive()) return nullptr;
    ++g_count[kVirtCreateInstance];
    void* ret = retPtr(kVirtCreateInstance);
    logSink(kVirtCreateInstance, "this=" + ptrTag(self) +
                                     ",ret=" + ptrTag(ret));
    maybeMutate(kVirtCreateInstance);
    return ret;
}
void* g_vt[32] = {};
void initVtable() {
    for (int i = 0; i < 32; ++i)
        g_vt[i] = reinterpret_cast<void*>(&rec_VirtDeleteRw);
    g_vt[0x10 / 8] =
        reinterpret_cast<void*>(&rec_VirtAsAtomic);
    g_vt[0x48 / 8] =
        reinterpret_cast<void*>(&rec_VirtDeleteRw);
    g_vt[0x58 / 8] =
        reinterpret_cast<void*>(&rec_VirtCreateInstance);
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
struct SDesc {
    const char* name;
    void* recorder;
    uintptr_t origTarget; // 0 = libc/tidak dicek alamat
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

bool setup(dt::Ctx& c, Sides& s, SavedGlobals& saved,
           const char* mangled, uintptr_t addr,
           const GDesc* gdesc, int nGlob, const SDesc* sdesc,
           int nSink, const char* what) {
    initVtable();
    g_gdesc = gdesc;
    g_nGlob = nGlob;
    g_claimFn[0] = c.origFn(mangled);
    g_claimFn[1] = c.revFn(mangled);
    if (!g_claimFn[0] || !g_claimFn[1]) {
        c.check(false, what);
        return false;
    }
    g_base[0] = dsoBase(g_claimFn[0]);
    g_base[1] = dsoBase(g_claimFn[1]);
    bool ok = g_base[0] != 0 && g_base[1] != 0 &&
              reinterpret_cast<uintptr_t>(g_claimFn[0]) ==
                  g_base[0] + addr;
    c.check(ok, what);
    if (!ok) return false;
    for (int i = 0; i < nGlob; ++i) {
        g_glob[0][i] =
            reinterpret_cast<void*>(g_base[0] + gdesc[i].addr);
        if (gdesc[i].revName) {
            g_glob[1][i] = c.revNamedFn(gdesc[i].revName);
            if (!g_glob[1][i]) ok = false;
        } else {
            g_glob[1][i] = g_glob[0][i]; // shared orig
        }
    }
    // Rentang storage global tidak tumpang-tindih
    // per sisi (seed satu tidak menimpa lain),
    // kecuali global shared yang sama persis.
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
    // Slot GOT data global: orig nama polos semua
    // menunjuk storage orig; rev nama rev_ ada dan
    // semua menunjuk storage rev; nama polos di
    // DSO rev wajib menunjuk storage rev (defined)
    // atau storage orig (shared) -- selain itu
    // badan rev bisa membaca global sisi lain.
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
        int found[2] = {0, 0};
        const std::string names[2] = {
            sdesc[i].name,
            std::string("rev_") + sdesc[i].name};
        for (int side = 0; side < 2; ++side) {
            for (const std::string& n : names) {
                for (void** slot :
                     findGotSlots(g_claimFn[side], n.c_str())) {
                    ++found[side];
                    if (side == 0 && sdesc[i].origTarget &&
                        *slot != reinterpret_cast<void*>(
                                     g_base[0] +
                                     sdesc[i].origTarget))
                        ok = false;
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
    c.check(ok, what);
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
void setMutate(int sink, int at, int mode,
               std::function<void(int)> fn) {
    g_mutSink = sink;
    g_mutAt = at;
    g_mutMode = mode;
    g_mutFn = std::move(fn);
}

// ---------------------------------------------------------- cases
void runStreamingShutdown(dt::Ctx& c, const char* mangled) {
    static const GDesc gd[] = {
        {"_ZN10CStreaming19ms_pStreamingBufferE", 0x972BD8, 16,
         "rev__ZN10CStreaming19ms_pStreamingBufferE", false, 0, 0},
        {"_ZN10CStreaming22ms_streamingBufferSizeE", 0x972BD0,
         4, "rev__ZN10CStreaming22ms_streamingBufferSizeE",
         false, 0, 0},
        {"_ZN10CStreaming19ms_pExtraObjectsDirE", 0x972D70, 8,
         "rev__ZN10CStreaming19ms_pExtraObjectsDirE", false, 0,
         0}};
    static const SDesc sd[] = {
        {"_ZN10CMemoryMgr9FreeAlignEPv",
         (void*)&rec_FreeAlign, 0x6F7C88},
        {"_ZN10CDirectoryD1Ev", (void*)&rec_DirDtor, 0x4CA108},
        {"_ZdlPv", (void*)&rec_OpDelete, 0}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x391680, gd, 3, sd, 3,
               "bw streaming shutdown setup"))
        return;
    g_invokeFn = [] {
        reinterpret_cast<void (*)()>(g_claimFn[g_side])();
    };
    auto seed = [](int side) {
        gAt<void*>(side, 0, 0) = fab(side, 1);
        gAt<void*>(side, 0, 8) = fab(side, 2);
        gAt<int>(side, 1, 0) = 123;
        gAt<void*>(side, 2, 0) = fab(side, 3);
    };
    script(c,
           {"FreeAlign[sink](p=F1+0x0,", "CDirectoryD1[sink]("
            "this=F3+0x0,", "OpDelete[sink](p=F3+0x0,",
            "state FreeAlign=2 CDirectoryD1=2 OpDelete=2 "},
           {"asing"}, "bw shutdown dasar", [&](int side) {
               seed(side);
               invokeClaim();
               invokeClaim();
               dumpState();
           });
    script(c,
           {"FreeAlign[sink](p=NULL,",
            "state FreeAlign=1 "},
           {"asing", "CDirectoryD1[sink]", "OpDelete[sink]"},
           "bw shutdown null", [&](int side) {
               seed(side);
               gAt<void*>(side, 0, 0) = nullptr;
               gAt<void*>(side, 2, 0) = nullptr;
               invokeClaim();
               dumpState();
           });
    // Mutasi dir+size di FreeAlign: dir baru yang
    // dihapus (dimuat sesudah sink), size ditimpa 0.
    script(c,
           {"mutasi(mode=1)", "CDirectoryD1[sink](this=F4+0x0,",
            "state FreeAlign=1 CDirectoryD1=1 OpDelete=1 "},
           {"asing", "CDirectoryD1[sink](this=F3"},
           "bw shutdown mutasi freealign", [&](int side) {
               seed(side);
               setMutate(kFreeAlign, 1, 1, [](int) {
                   gAt<void*>(g_side, 2, 0) = fab(g_side, 4);
                   gAt<int>(g_side, 1, 0) = 999;
               });
               invokeClaim();
               dumpState();
           });
    // Mutasi dir di dtor: OpDelete tetap dir lama.
    script(c,
           {"mutasi(mode=2)", "OpDelete[sink](p=F3+0x0,"},
           {"asing", "OpDelete[sink](p=F4"},
           "bw shutdown mutasi dtor", [&](int side) {
               seed(side);
               setMutate(kDirDtor, 1, 2, [](int) {
                   gAt<void*>(g_side, 2, 0) = fab(g_side, 4);
               });
               invokeClaim();
               dumpState();
           });
    // Reentransi di FreeAlign: Shutdown bersarang
    // penuh, luar melanjutkan dir yang sama.
    script(c,
           {"mutasi(mode=3)",
            "state FreeAlign=2 CDirectoryD1=2 OpDelete=2 "},
           {"asing"}, "bw shutdown reentransi",
           [&](int side) {
               seed(side);
               setMutate(kFreeAlign, 1, 3,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
}

void runLoadMarker(dt::Ctx& c, const char* mangled) {
    static const SDesc sd[] = {
        {"_ZN10CModelInfo12GetModelInfoEPKcPi",
         (void*)&rec_GetModelInfo, 0x45C6CC},
        {"_ZN10CStreaming12RequestModelEii",
         (void*)&rec_RequestModel, 0x3949E0},
        {"_ZN10CStreaming22LoadAllRequestedModelsEb",
         (void*)&rec_LoadAllReq, 0x396B28},
        {"_ZN14CBaseModelInfo6AddRefEv", (void*)&rec_AddRef,
         0x45B528},
        {"_Z13RpClumpCreatev", (void*)&rec_ClumpCreate,
         0x2BA4AC},
        {"_Z18RwFrameSetIdentityP7RwFrame",
         (void*)&rec_FrameIdentity, 0x270290},
        {"_Z16RpClumpAddAtomicP7RpClumpP8RpAtomic",
         (void*)&rec_ClumpAddAtomic, 0x2BA680}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6E78A8, nullptr, 0, sd,
               7, "bw load marker setup"))
        return;
    const char* name = "diamond_3";
    void* ret = nullptr;
    g_invokeFn = [&] {
        ret = reinterpret_cast<void* (*)(const char*)>(
            g_claimFn[g_side])(name);
    };
    auto seed = [](int side) {
        // modelInfo F5 (vtable F), atomic F6 frame F7,
        // clump F8.
        fAt<void*>(side, 6, 8) = fab(side, 7);
        g_pre.retTag[kGetModelInfo][0] = 5;
        g_pre.retInt[kGetModelInfo][0] = 4242;
        g_pre.retTag[kVirtCreateInstance][0] = 6;
        g_pre.retTag[kClumpCreate][0] = 8;
    };
    auto invoke = [&](int side) {
        (void)side;
        invokeClaim();
        out("ret=" + ptrTag(ret));
        dumpState();
    };
    script(c,
           {"GetModelInfo[sink](name=\"diamond_3\",id=4242,"
            "ret=F5+0x0,",
            "RequestModel[sink](id=4242,flags=2,",
            "LoadAllRequested[sink](priority=0,",
            "VirtCreateInstance[sink](this=F5+0x0,ret=F6+0x0,",
            "AddRef[sink](this=F5+0x0,",
            "RpClumpCreate[sink](ret=F8+0x0,",
            "RwFrameSetIdentity[sink](frame=F7+0x0,",
            "RpClumpAddAtomic[sink](clump=F8+0x0,"
            "atomic=F6+0x0,",
            "ret=F8+0x0"},
           {"asing"}, "bw loadmarker dasar",
           [&](int side) {
               seed(side);
               invoke(side);
           });
    script(c,
           {"GetModelInfo[sink](name=\"\",id=-7,",
            "RequestModel[sink](id=-7,flags=2,", "ret=NULL"},
           {"asing"}, "bw loadmarker id negatif clump null",
           [&](int side) {
               seed(side);
               name = "";
               g_pre.retInt[kGetModelInfo][0] = -7;
               g_pre.retTag[kClumpCreate][0] = -1;
               invoke(side);
               name = "diamond_3";
           });
    // Mutasi frame atomic di GetModelInfo (sebelum
    // CreateInstance): frame baru yang dipakai.
    script(c,
           {"mutasi(mode=1)",
            "RwFrameSetIdentity[sink](frame=F9+0x0,"},
           {"asing", "RwFrameSetIdentity[sink](frame=F7"},
           "bw loadmarker mutasi frame awal", [&](int side) {
               seed(side);
               setMutate(kGetModelInfo, 1, 1, [](int) {
                   fAt<void*>(g_side, 6, 8) = fab(g_side, 9);
               });
               invoke(side);
           });
    // Mutasi frame atomic di CreateInstance:
    // FrameSetIdentity + clump+8 memakai frame baru.
    script(c,
           {"mutasi(mode=2)",
            "RwFrameSetIdentity[sink](frame=F9+0x0,"},
           {"asing", "RwFrameSetIdentity[sink](frame=F7"},
           "bw loadmarker mutasi frame", [&](int side) {
               seed(side);
               setMutate(kVirtCreateInstance, 1, 2, [](int) {
                   fAt<void*>(g_side, 6, 8) = fab(g_side, 9);
               });
               invoke(side);
           });
    // Reentransi di RequestModel: LoadMarker
    // bersarang penuh sebelum luar lanjut.
    script(c,
           {"mutasi(mode=3)", "state GetModelInfo=2 "
            "RequestModel=2 LoadAllRequested=2 AddRef=2 "
            "RpClumpCreate=2 RwFrameSetIdentity=2 "
            "RpClumpAddAtomic=2 VirtCreateInstance=2 "},
           {"asing"}, "bw loadmarker reentransi",
           [&](int side) {
               seed(side);
               g_pre.retTag[kGetModelInfo][1] = 5;
               g_pre.retInt[kGetModelInfo][1] = 4242;
               g_pre.retTag[kVirtCreateInstance][1] = 6;
               g_pre.retTag[kClumpCreate][1] = 8;
               setMutate(kRequestModel, 1, 3,
                         [](int) { invokeClaim(); });
               invoke(side);
           });
}

void runLoungeChair(dt::Ctx& c, const char* mangled) {
    static const SDesc sd[] = {
        {"_ZN10Interior_c15AddInteriorInfoEiffiP7CEntity",
         (void*)&rec_AddInteriorInfo, 0x52EB3C}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x53377C, nullptr, 0, sd,
               1, "bw lounge chair setup"))
        return;
    int dir = 0, along = 3;
    g_invokeFn = [&] {
        reinterpret_cast<void (*)(void*, int, int, void*)>(
            g_claimFn[g_side])(fab(g_side, 1), dir, along,
                               fab(g_side, 2));
    };
    auto seed = [](int side) {
        fAt<void*>(side, 1, 0x28) = fab(side, 3); // m_box
        fAt<uint8_t>(side, 3, 2) = 10;            // m_width
        fAt<uint8_t>(side, 3, 3) = 8;             // m_depth
    };
    auto invoke = [&](int side, int d, int a) {
        dir = d;
        along = a;
        invokeClaim();
        (void)side;
    };
    script(c,
           {"AddInteriorInfo[sink](this=F1+0x0,type=1,"
            "x=40600000,y=40c00000,dir=2,entity=F2+0x0,",
            "dir=3,entity=F2+0x0,", "dir=0,entity=F2+0x0,",
            "dir=1,entity=F2+0x0,",
            "state AddInteriorInfo=4 "},
           {"asing"}, "bw chair empat arah",
           [&](int side) {
               seed(side);
               invoke(side, 0, 3);  // x=3.5 y=depth-2=6
               invoke(side, 1, 4);  // x=1 y=4.5
               invoke(side, 2, 5);  // x=5.5 y=1
               invoke(side, 3, 6);  // x=width-2=8 y=6.5
               dumpState();
           });
    script(c, {"state "},
           {"asing", "AddInteriorInfo[sink]"},
           "bw chair dir luar jangkauan", [&](int side) {
               seed(side);
               invoke(side, 4, 3);
               invoke(side, -1, 3);
               invoke(side, 100, 3);
               dumpState();
           });
    script(c,
           {"x=bf000000,y=bf800000,dir=2,",
            "x=bf800000,y=bf000000,dir=1,"},
           {"asing"}, "bw chair box kecil along negatif",
           [&](int side) {
               seed(side);
               fAt<uint8_t>(side, 3, 2) = 1;
               fAt<uint8_t>(side, 3, 3) = 1;
               invoke(side, 0, -1); // x=-0.5 y=-1
               invoke(side, 3, -1); // x=-1 y=-0.5
               dumpState();
           });
    // Mutasi box di sink (tail): panggilan kedua
    // membaca width/depth baru.
    script(c,
           {"mutasi(mode=1)", "y=41200000,dir=2,",
            "state AddInteriorInfo=2 "},
           {"asing"}, "bw chair mutasi box", [&](int side) {
               seed(side);
               setMutate(kAddInteriorInfo, 1, 1, [](int) {
                   fAt<uint8_t>(g_side, 3, 3) = 12;
               });
               invoke(side, 0, 3);
               invoke(side, 0, 3); // y=10
               dumpState();
           });
    // Reentransi di sink dengan argumen sama.
    script(c,
           {"mutasi(mode=2)", "state AddInteriorInfo=2 "},
           {"asing"}, "bw chair reentransi", [&](int side) {
               seed(side);
               setMutate(kAddInteriorInfo, 1, 2,
                         [](int) { invokeClaim(); });
               invoke(side, 1, 2);
               dumpState();
           });
}

void runCoronasInit(dt::Ctx& c, const char* mangled) {
    static const GDesc gd[] = {
        {"gpCoronaTexture", 0xCC6A18, 0x50,
         "rev_gpCoronaTexture", false, 0, 0},
        {"_ZN8CCoronas8aCoronasE", 0xCC6A80, 0x1400,
         "rev__ZN8CCoronas8aCoronasE", false, 0, 0},
        {"_ZN8CCoronas10NumCoronasE", 0xCC6A78, 4,
         "rev__ZN8CCoronas10NumCoronasE", false, 0, 0}};
    static const SDesc sd[] = {
        {"_ZN9CTxdStore14PushCurrentTxdEv",
         (void*)&rec_PushTxd, 0x6F92A8},
        {"_ZN9CTxdStore11FindTxdSlotEPKc",
         (void*)&rec_FindTxdSlot, 0x6F8EA0},
        {"_ZN9CTxdStore13SetCurrentTxdEiPKc",
         (void*)&rec_SetCurrentTxd, 0x6F91EC},
        {"_Z13RwTextureReadPKcS0_", (void*)&rec_TextureRead,
         0x2742C8},
        {"_ZN9CTxdStore13PopCurrentTxdEv", (void*)&rec_PopTxd,
         0x6F92D4}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6C7004, gd, 3, sd, 5,
               "bw coronas init setup"))
        return;
    g_invokeFn = [] {
        reinterpret_cast<void (*)()>(g_claimFn[g_side])();
    };
    auto seed = [](int side) {
        for (int i = 0; i < 10; ++i)
            gAt<void*>(side, 0, i * 8) = nullptr;
        for (int i = 0; i < 64; ++i)
            gAt<uint64_t>(side, 1, i * 0x50) = 1000 + i;
        gAt<int>(side, 2, 0) = 55;
        g_pre.retInt[kFindTxdSlot][0] = 31;
        for (int i = 0; i < 8; ++i)
            g_pre.retTag[kTextureRead][i] = 10 + (i % 4);
    };
    script(c,
           {"PushCurrentTxd[sink](",
            "FindTxdSlot[sink](name=\"particle\",ret=31,",
            "SetCurrentTxd[sink](slot=31,name=NULL,",
            "RwTextureRead[sink](name=\"coronastar\",mask=\"\",",
            "name=\"coronamoon\",mask=\"\",",
            "name=\"coronareflect\",mask=\"coronareflectm\",",
            "name=\"coronaheadlightline\",mask=\"\",",
            "name=\"coronaringb\",mask=\"\",",
            "PopCurrentTxd[sink](",
            "state PushCurrentTxd=1 FindTxdSlot=1 "
            "SetCurrentTxd=1 RwTextureRead=6 PopCurrentTxd=1 "},
           {"asing"}, "bw coronasinit dasar",
           [&](int side) {
               seed(side);
               invokeClaim();
               dumpState();
           });
    // Sebagian slot sudah terisi + TextureRead
    // NULL: slot kosong bernama tetap dibaca,
    // hasil NULL disimpan apa adanya.
    script(c,
           {"state PushCurrentTxd=1 FindTxdSlot=1 "
            "SetCurrentTxd=1 RwTextureRead=4 PopCurrentTxd=1 "},
           {"asing", "name=\"coronamoon\""},
           "bw coronasinit sebagian terisi", [&](int side) {
               seed(side);
               gAt<void*>(side, 0, 0) = fab(side, 1);
               gAt<void*>(side, 0, 2 * 8) = fab(side, 2);
               g_pre.retTag[kTextureRead][0] = -1;
               invokeClaim();
               dumpState();
           });
    // Mutasi slot berikut di TextureRead pertama:
    // slot 1 jadi terisi sehingga dilewati.
    script(c,
           {"mutasi(mode=1)",
            "state PushCurrentTxd=1 FindTxdSlot=1 "
            "SetCurrentTxd=1 RwTextureRead=5 PopCurrentTxd=1 "},
           {"asing"}, "bw coronasinit mutasi slot",
           [&](int side) {
               seed(side);
               setMutate(kTextureRead, 1, 1, [](int) {
                   gAt<void*>(g_side, 0, 8) = fab(g_side, 3);
               });
               invokeClaim();
               dumpState();
           });
    // Mutasi Identifier/NumCoronas di PopTxd:
    // loop nol sesudah sink menimpanya.
    script(c,
           {"mutasi(mode=2)",
            "state PushCurrentTxd=1 FindTxdSlot=1 "
            "SetCurrentTxd=1 RwTextureRead=6 PopCurrentTxd=1 "},
           {"asing"}, "bw coronasinit mutasi pop",
           [&](int side) {
               seed(side);
               setMutate(kPopTxd, 1, 2, [](int) {
                   gAt<uint64_t>(g_side, 1, 0) = 777;
                   gAt<int>(g_side, 2, 0) = 99;
               });
               invokeClaim();
               dumpState();
           });
    // Reentransi di PushTxd: Init bersarang
    // mengisi tekstur, luar melewati slot terisi.
    script(c,
           {"mutasi(mode=3)",
            "state PushCurrentTxd=2 FindTxdSlot=2 "
            "SetCurrentTxd=2 RwTextureRead=6 PopCurrentTxd=2 "},
           {"asing"}, "bw coronasinit reentransi",
           [&](int side) {
               seed(side);
               g_pre.retInt[kFindTxdSlot][1] = 31;
               setMutate(kPushTxd, 1, 3,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
}

void runInfraredStore(dt::Ctx& c, const char* mangled) {
    static const GDesc gd[] = {
        {"_ZN12CPostEffects17m_bInfraredVisionE", 0xCEA6B4, 1,
         "rev__ZN12CPostEffects17m_bInfraredVisionE", false, 0,
         0},
        {"_ZN12CPostEffects13m_bInCutsceneE", 0xCEA6A3, 1,
         "rev__ZN12CPostEffects13m_bInCutsceneE", false, 0, 0},
        {"_ZN12CPostEffects30m_fInfraredVisionHeatObjectColE",
         0x88EBA4, 16,
         "rev__ZN12CPostEffects30m_fInfraredVisionHeatObjectColE",
         false, 0, 0},
        {"_ZN6CTimer22m_snTimeInMillisecondsE", 0xBDC558, 4,
         "rev__ZN6CTimer22m_snTimeInMillisecondsE", false, 0,
         0}};
    static const SDesc sd[] = {
        {"_Z45StoreAndSetLightsForInfraredVisionHeatObjectsv",
         (void*)&rec_StoreSetLights, 0x6F68B0}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6DAF64, gd, 4, sd, 1,
               "bw infrared store setup"))
        return;
    g_invokeFn = [] {
        reinterpret_cast<void (*)(void*)>(g_claimFn[g_side])(
            fab(g_side, 1));
    };
    auto seed = [](int side) {
        gAt<uint8_t>(side, 0, 0) = 1;
        gAt<uint8_t>(side, 1, 0) = 0;
        float col[4] = {0.8f, 0.6f, 0.2f, 1.0f};
        std::memcpy(glob(side, 2), col, 16);
        gAt<uint32_t>(side, 3, 0) = 20000;
        fAt<int>(side, 1, 0x54C) = 0x37;
        fAt<int>(side, 1, 0x92C) = 15000;
    };
    script(c,
           {"StoreSetLightsIR[sink](",
            "state StoreSetLightsIR=1 "},
           {"asing"}, "bw infrared dasar state55",
           [&](int side) {
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c, {"state "},
           {"asing", "StoreSetLightsIR[sink]"},
           "bw infrared gate mati/cutscene", [&](int side) {
               seed(side);
               gAt<uint8_t>(side, 0, 0) = 0;
               invokeClaim();
               gAt<uint8_t>(side, 0, 0) = 2;
               gAt<uint8_t>(side, 1, 0) = 1;
               invokeClaim();
               dumpState();
           });
    // State ped bukan 55: warna tidak diubah
    // sebelum sink; clamp red/blue pada d besar.
    script(c,
           {"state StoreSetLightsIR=3 "}, {"asing"},
           "bw infrared state lain + clamp", [&](int side) {
               seed(side);
               fAt<int>(side, 1, 0x54C) = 54;
               invokeClaim();
               fAt<int>(side, 1, 0x54C) = 0x37;
               fAt<int>(side, 1, 0x92C) = -100000;
               invokeClaim(); // d=12: red->0 blue->1
               gAt<uint32_t>(side, 3, 0) = 0;
               fAt<int>(side, 1, 0x92C) = 20000;
               invokeClaim(); // |d|=2
               dumpState();
           });
    // Mutasi warna/waktu di sink: warna dipulihkan
    // sesudah sink (saved), waktu baru bertahan.
    script(c, {"mutasi(mode=1)", "state StoreSetLightsIR=1 "},
           {"asing"}, "bw infrared mutasi sink",
           [&](int side) {
               seed(side);
               setMutate(kStoreSetLights, 1, 1, [](int) {
                   float col[4] = {0.1f, 0.2f, 0.3f, 0.4f};
                   std::memcpy(glob(g_side, 2), col, 16);
                   gAt<uint32_t>(g_side, 3, 0) = 555;
               });
               invokeClaim();
               dumpState();
           });
    // Reentransi di sink: dalam mengubah+memulih-
    // kan warna sementara yang sama.
    script(c, {"mutasi(mode=2)", "state StoreSetLightsIR=2 "},
           {"asing"}, "bw infrared reentransi",
           [&](int side) {
               seed(side);
               setMutate(kStoreSetLights, 1, 2,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
}

void runIndicatorShadow(dt::Ctx& c, const char* mangled) {
    static const GDesc gd[] = {
        {"_ZL16COLMISSIONMARKER", 0xCEB1B0, 4,
         "rev__ZL24COLMISSIONMARKER_SHADOWS", true, 0, 0}};
    static const SDesc sd[] = {
        {"_ZN10C3dMarkers14PlaceMarkerSetEytR7CVectorfhhhhtfs",
         (void*)&rec_PlaceMarkerSet, 0x6E82CC}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6E25F4, gd, 1, sd, 1,
               "bw indicator shadow setup"))
        return;
    uint64_t id = 0x1122334455667788ull;
    float fwd = 2.0f, sideY = -3.0f;
    g_invokeFn = [&] {
        Vec* pos = reinterpret_cast<Vec*>(fab(g_side, 1));
        reinterpret_cast<void (*)(uint64_t, uint8_t, void*,
                                  Vec*, float, float, float,
                                  float, int16_t)>(
            g_claimFn[g_side])(id, 9, fab(g_side, 2), pos, fwd,
                               111.0f, 222.0f, sideY, 77);
    };
    auto seed = [](int side) {
        unsigned char col[4] = {255, 0, 0, 255};
        std::memcpy(glob(side, 0), col, 4);
        Vec pos{1.0f, 2.0f, 3.0f};
        std::memcpy(fab(side, 1), &pos, sizeof pos);
    };
    script(c,
           {"PlaceMarkerSet[sink](id=1234605616436508552,"
            "type=1,pos=(3f800000,40000000,40400000),"
            "size=4019999a,r=255,g=0,b=0,a=255,pulse=2048,"
            "frac=3e4ccccd,rot=0,",
            "size=402ccccc,", "size=40400000,",
            "state PlaceMarkerSet=3 "},
           {"asing"}, "bw indicator dasar", [&](int side) {
               seed(side);
               fwd = 2.0f;
               sideY = -3.0f; // size=max(2,3)=3
               invokeClaim();
               dumpState();
           });
    script(c,
           {"size=becccccd,", "size=bf800000,",
            "state PlaceMarkerSet=6 "},
           {"asing"}, "bw indicator size negatif",
           [&](int side) {
               seed(side);
               fwd = -1.0f;
               sideY = 0.5f; // max(-1,-0.5)=-0.5
               invokeClaim();
               fwd = -4.0f;
               sideY = 1.0f; // max(-4,-1)=-1
               invokeClaim();
               dumpState();
           });
    // Warna marker di-seed lain + mutasi coors
    // stack di sink pertama: skala berikut memakai
    // pos baru (ref yang sama), warna dibaca ulang
    // tiap panggilan sink.
    script(c,
           {"mutasi(mode=1)", "r=10,g=20,b=30,",
            "pos=(40a00000,40c00000,40e00000),",
            "state PlaceMarkerSet=3 "},
           {"asing"}, "bw indicator mutasi coors/warna",
           [&](int side) {
               seed(side);
               unsigned char col[4] = {10, 20, 30, 40};
               std::memcpy(glob(side, 0), col, 4);
               fwd = 1.0f;
               sideY = 0.0f;
               setMutate(kPlaceMarkerSet, 1, 1, [](int) {
                   // coors adalah salinan stack; mutasi
                   // warna global saja yang teramati
                   // panggilan berikut.
                   unsigned char c2[4] = {1, 2, 3, 4};
                   std::memcpy(glob(g_side, 0), c2, 4);
               });
               invokeClaim();
               dumpState();
           });
    script(c,
           {"mutasi(mode=2)", "state PlaceMarkerSet=6 "},
           {"asing"}, "bw indicator reentransi",
           [&](int side) {
               seed(side);
               fwd = 2.0f;
               sideY = -3.0f;
               setMutate(kPlaceMarkerSet, 1, 2,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
}

void runFindWindow(dt::Ctx& c, const char* mangled) {
    static const GDesc gd[] = {
        {"_ZN6CWorld19ms_nCurrentScanCodeE", 0xC18350, 2,
         "rev__ZN6CWorld19ms_nCurrentScanCodeE", false, 0, 0},
        {"_ZN10CModelInfo16ms_modelInfoPtrsE", 0xB666E0,
         0x27100, "rev__ZN10CModelInfo16ms_modelInfoPtrsE",
         false, 0, 0x400}};
    static const SDesc sd[] = {};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6D2214, gd, 2, sd, 0,
               "bw find window setup"))
        return;
    float dist = 20.0f;
    void* best = nullptr;
    g_invokeFn = [&] {
        reinterpret_cast<void (*)(void*, float*, void**,
                                  float, float, float)>(
            g_claimFn[g_side])(fab(g_side, 1), &dist, &best,
                               0.0f, 0.0f, 0.0f);
    };
    // Node F10->F11->F12, entity F4/F5/F6,
    // modelInfo F7 (atomic F8), list F1.
    auto seed = [](int side) {
        gAt<uint16_t>(side, 0, 0) = 42;
        for (int i = 0; i < 3; ++i) {
            int node = 10 + i, ent = 4 + i;
            fAt<void*>(side, node, 0) = fab(side, ent);
            fAt<void*>(side, node, 8) =
                i < 2 ? (void*)fab(side, node + 1) : nullptr;
            fAt<uint8_t>(side, ent, 0x5A) = 4; // type object
            fAt<int16_t>(side, ent, 0x32) = 100 + i;
            fAt<uint16_t>(side, ent, 0x48) = 0; // scanCode
            fAt<void*>(side, ent, 0x18) = nullptr; // m_pMat
            Vec pos{(float)(3 - i), 4.0f, 0.0f};
            std::memcpy(fab(side, ent) + 8, &pos, sizeof pos);
            gAt<void*>(side, 1, (100 + i) * 8) = fab(side, 7);
        }
        fAt<void*>(side, 1, 0) = fab(side, 10);
        fAt<uint16_t>(side, 8, 0x2C) = 0x2000; // glass flags
        g_pre.retTag[kVirtAsAtomic][0] = 8;
        g_pre.retTag[kVirtAsAtomic][1] = 8;
        g_pre.retTag[kVirtAsAtomic][2] = 8;
    };
    auto invoke = [&](int side) {
        (void)side;
        dist = 20.0f;
        best = nullptr;
        invokeClaim();
        out("dist=" + fhex(dist) + ",best=" + ptrTag(best));
        dumpState();
    };
    script(c,
           {"VirtAsAtomic[sink](this=F7+0x0,ret=F8+0x0,",
            "dist=4083f07b,best=F6+0x0,",
            "state VirtAsAtomic=3 "},
           {"asing"}, "bw findwindow terdekat terakhir",
           [&](int side) {
               seed(side);
               invoke(side); // jarak 5, 4.47, 4.12
           });
    script(c, {"dist=41a00000,best=NULL,", "state "},
           {"asing", "VirtAsAtomic[sink]"},
           "bw findwindow list kosong", [&](int side) {
               seed(side);
               fAt<void*>(side, 1, 0) = nullptr;
               invoke(side);
           });
    // Campuran: tipe salah, atomic NULL, flags
    // salah, scanCode sudah sama, tie jarak.
    script(c,
           {"dist=403504f3,best=F6+0x0,",
            "dist2=403504f3,best2=F5+0x0,",
            "state VirtAsAtomic=4 "},
           {"asing"}, "bw findwindow saringan",
           [&](int side) {
               seed(side);
               fAt<uint8_t>(side, 4, 0x5A) = 1; // bukan object
               g_pre.retTag[kVirtAsAtomic][0] = -1;
               // F5 lolos (jarak sqrt(8)=2.828->pos ubah)
               Vec pos{2.0f, 2.0f, 0.0f};
               std::memcpy(fab(side, 5) + 8, &pos, sizeof pos);
               std::memcpy(fab(side, 6) + 8, &pos, sizeof pos);
               invoke(side); // F6 tie, tidak mengganti
               // Panggilan kedua: scanCode F5/F6 sudah
               // 42, F4 tipe salah: tidak ada kandidat.
               dist = 20.0f;
               best = nullptr;
               invokeClaim();
               out("dist2=" + fhex(dist) +
                   ",best2=" + ptrTag(best));
               dumpState();
           });
    // Matrix pos (m_pMat+0x30) vs simple transform.
    script(c, {"dist=40000000,best=F4+0x0,"}, {"asing"},
           "bw findwindow matrix pos", [&](int side) {
               seed(side);
               fAt<void*>(side, 4, 0x18) = fab(side, 9);
               Vec pos{0.0f, 2.0f, 0.0f};
               std::memcpy(fab(side, 9) + 0x30, &pos,
                           sizeof pos);
               fAt<void*>(side, 11, 8) = nullptr;
               invoke(side);
           });
    // Mutasi scanCode global di virtual pertama:
    // entity berikut distempel nilai baru.
    script(c, {"mutasi(mode=1)", "state VirtAsAtomic=3 "},
           {"asing"}, "bw findwindow mutasi scancode",
           [&](int side) {
               seed(side);
               setMutate(kVirtAsAtomic, 1, 1, [](int) {
                   gAt<uint16_t>(g_side, 0, 0) = 99;
               });
               invoke(side);
           });
    // Reentransi di virtual pertama: scan dalam
    // menempel scanCode semua, luar melewati sisa.
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "bw findwindow reentransi", [&](int side) {
               seed(side);
               for (int i = 3; i < 8; ++i)
                   g_pre.retTag[kVirtAsAtomic][i] = 8;
               setMutate(kVirtAsAtomic, 1, 2,
                         [](int) { invokeClaim(); });
               invoke(side);
           });
}

void runRemovePed(dt::Ctx& c, const char* mangled) {
    static const SDesc sd[] = {
        {"_ZN11CPopulation9RemovePedEP4CPed",
         (void*)&rec_PopRemovePed, 0x5CDC64}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x531968, nullptr, 0, sd,
               1, "bw remove ped setup"))
        return;
    g_invokeFn = [] {
        reinterpret_cast<void (*)(void*, void*)>(
            g_claimFn[g_side])(fab(g_side, 1), fab(g_side, 2));
    };
    auto seed = [](int side) {
        for (int i = 0; i < 16; ++i)
            fAt<void*>(side, 1, 0x70 + i * 8) = nullptr;
        fAt<int8_t>(side, 1, 0x6A) = 3;
    };
    script(c,
           {"PopulationRemovePed[sink](ped=F2+0x0,",
            "state PopulationRemovePed=2 "},
           {"asing"}, "bw removeped ditemukan tengah",
           [&](int side) {
               seed(side);
               fAt<void*>(side, 1, 0x70) = fab(side, 3);
               fAt<void*>(side, 1, 0x70 + 5 * 8) = fab(side, 2);
               fAt<void*>(side, 1, 0x70 + 6 * 8) = fab(side, 2);
               invokeClaim();
               invokeClaim(); // slot berikut sekarang cocok
               dumpState();
           });
    script(c, {"state "},
           {"asing", "PopulationRemovePed[sink]"},
           "bw removeped tidak ditemukan", [&](int side) {
               seed(side);
               fAt<void*>(side, 1, 0x70) = fab(side, 3);
               invokeClaim();
               dumpState();
           });
    // Ped NULL: slot NULL tidak cocok (guard
    // m_pPeds[i] && == ped).
    script(c, {"state "},
           {"asing", "PopulationRemovePed[sink]"},
           "bw removeped null", [&](int side) {
               seed(side);
               reinterpret_cast<void (*)(void*, void*)>(
                   g_claimFn[side])(fab(side, 1), nullptr);
               dumpState();
           });
    // Mutasi m_numPeds + slot di sink: sesudah
    // sink slot dinullkan dan numPeds-- dari nilai
    // mutasi.
    script(c, {"mutasi(mode=1)", "state PopulationRemovePed=1 "},
           {"asing"}, "bw removeped mutasi sink",
           [&](int side) {
               seed(side);
               fAt<void*>(side, 1, 0x70) = fab(side, 2);
               setMutate(kPopRemovePed, 1, 1, [](int) {
                   fAt<int8_t>(g_side, 1, 0x6A) = 10;
                   fAt<void*>(g_side, 1, 0x70) = fab(g_side, 3);
               });
               invokeClaim();
               dumpState();
           });
    // Reentransi di sink: dalam menemukan slot
    // yang sama (belum dinullkan luar), menghapus
    // + numPeds--, luar menullkan + -- lagi.
    script(c, {"mutasi(mode=2)", "state PopulationRemovePed=2 "},
           {"asing"}, "bw removeped reentransi",
           [&](int side) {
               seed(side);
               fAt<void*>(side, 1, 0x70 + 2 * 8) = fab(side, 2);
               setMutate(kPopRemovePed, 1, 2,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
}

void runUserMarkersDraw(dt::Ctx& c, const char* mangled) {
    static const GDesc gd[] = {
        {"_ZN10C3dMarkers16ms_user3dMarkersE", 0xCFE428, 0x8C,
         "rev__ZN10C3dMarkers16ms_user3dMarkersE", false, 0, 0},
        {"_ZN10C3dMarkers14m_angleDiamondE", 0xCFD268, 4,
         "rev__ZN10C3dMarkers14m_angleDiamondE", false, 0, 0},
        {"_ZN10C3dMarkers15m_pRpClumpArrayE", 0xCFBB28, 0x38,
         "rev__ZN10C3dMarkers15m_pRpClumpArrayE", false, 0, 0},
        {"_ZN10C3dMarkers19m_user3dMarkerColorE", 0xCFE4B4, 4,
         "rev__ZN10C3dMarkers19m_user3dMarkerColorE", false, 0,
         0},
        {"_ZN12CPostEffects6ms_imfE", 0xCEA540, 0x160,
         "rev__ZN12CPostEffects6ms_imfE", false, 0x140, 0x20}};
    static const SDesc sd[] = {
        {"_Z16RwRenderStateGet13RwRenderStatePv",
         (void*)&rec_RenderStateGet, 0x27D6B8},
        {"_Z16RwRenderStateSet13RwRenderStatePv",
         (void*)&rec_RenderStateSet, 0x27D668},
        {"sinf", (void*)&rec_Sinf, 0},
        {"_Z18RwFrameSetIdentityP7RwFrame",
         (void*)&rec_FrameIdentity, 0x270290},
        {"_Z16RwFrameTranslateP7RwFramePK5RwV3d15RwOpCombineType",
         (void*)&rec_FrameTranslate, 0x270060},
        {"_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_",
         (void*)&rec_ClumpForAllAtomics, 0x2BA020},
        {"_Z13RpClumpRenderP7RpClump", (void*)&rec_ClumpRender,
         0x2BA6A4}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6E38AC, gd, 5, sd, 7,
               "bw user markers draw setup"))
        return;
    g_cbFn[0] = c.origFn("_ZN10C3dMarkers20User3dMarkerAtomicCBEP8RpAtomicPv");
    g_cbFn[1] = c.revFn("_ZN10C3dMarkers20User3dMarkerAtomicCBEP8RpAtomicPv");
    c.check(g_cbFn[0] && g_cbFn[1], "bw user markers cb literal");
    if (!g_cbFn[0] || !g_cbFn[1]) return;
    g_invokeFn = [] {
        reinterpret_cast<void (*)()>(g_claimFn[g_side])();
    };
    auto seed = [](int side) {
        for (int i = 0; i < 5; ++i) {
            unsigned char* m = glob(side, 0) + i * 0x1C;
            m[0] = 0;
            Vec pos{(float)i, (float)(i + 1), (float)(i + 2)};
            std::memcpy(m + 4, &pos, sizeof pos);
            *reinterpret_cast<int*>(m + 0x10) = 10 + i;
            *reinterpret_cast<int*>(m + 0x14) = 20 + i;
            *reinterpret_cast<int*>(m + 0x18) = 30 + i;
        }
        gAt<float>(side, 1, 0) = 90.0f;
        for (int i = 0; i < 7; ++i)
            gAt<void*>(side, 2, i * 8) = nullptr;
        gAt<void*>(side, 2, 5 * 8) = fab(side, 5);
        fAt<void*>(side, 5, 8) = fab(side, 6); // clump frame
        g_pre.retFloat[kSinf][0] = 1.0f;
        g_pre.retFloat[kSinf][1] = -0.5f;
        g_pre.retInt[kRenderStateGet][0] = 111;
        g_pre.retInt[kRenderStateGet][1] = 222;
        g_pre.retInt[kRenderStateGet][2] = 333;
    };
    script(c, {"state "},
           {"asing", "RpClumpRender[sink]", "sinf[sink]"},
           "bw usermarkers tidak aktif", [&](int side) {
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c,
           {"RwRenderStateGet[sink](state=20,",
            "RwRenderStateSet[sink](state=20,value=1,",
            "RwRenderStateSet[sink](state=6,value=1,",
            "RwRenderStateSet[sink](state=8,value=0,",
            "sinf[sink](x=3fc90fdb,ret=3f800000,",
            "RwFrameSetIdentity[sink](frame=F6+0x0,",
            "RpClumpForAllAtomics[sink](clump=F5+0x0,cb=CB,"
            "data=NULL,",
            "RpClumpRender[sink](clump=F5+0x0,",
            "RwRenderStateSet[sink](state=20,value=111,",
            "RwRenderStateSet[sink](state=6,value=222,",
            "RwRenderStateSet[sink](state=8,value=333,",
            "state RwRenderStateGet=3 RwRenderStateSet=6 "
            "sinf=2 RwFrameSetIdentity=2 RwFrameTranslate=2 "
            "RpClumpForAllAtomics=2 RpClumpRender=2 "},
           {"asing"}, "bw usermarkers dua aktif",
           [&](int side) {
               seed(side);
               glob(side, 0)[0] = 1;
               glob(side, 0)[3 * 0x1C] = 1;
               invokeClaim();
               dumpState();
           });
    // Callback literal benar-benar dipanggil
    // perekam pada atomic F20 (geometry F21,
    // material F22): warna material ditulis CB.
    script(c,
           {"callback-literal(ret=NULL,",
            "state RwRenderStateGet=3 RwRenderStateSet=6 "
            "sinf=1 RwFrameSetIdentity=1 RwFrameTranslate=1 "
            "RpClumpForAllAtomics=1 RpClumpRender=1 "},
           {"asing"}, "bw usermarkers callback literal",
           [&](int side) {
               seed(side);
               glob(side, 0)[0x1C] = 1;
               fAt<void*>(side, 20, 0x30) = fab(side, 21);
               fAt<void*>(side, 21, 0x28) = fab(side, 22);
               g_invokeCallback = true;
               invokeClaim();
               dumpState();
           });
    // Mutasi angle + slot aktif di sinf pertama:
    // marker berikut memakai angle baru / aktif
    // baru.
    script(c,
           {"mutasi(mode=1)", "sinf[sink](x=00000000,"},
           {"asing"}, "bw usermarkers mutasi sinf",
           [&](int side) {
               seed(side);
               glob(side, 0)[0] = 1;
               setMutate(kSinf, 1, 1, [](int) {
                   gAt<float>(g_side, 1, 0) = 0.0f;
                   glob(g_side, 0)[4 * 0x1C] = 1;
               });
               invokeClaim();
               dumpState();
           });
    // Reentransi di ClumpRender pertama.
    script(c,
           {"mutasi(mode=2)", "RpClumpRender=2 "},
           {"asing"}, "bw usermarkers reentransi",
           [&](int side) {
               seed(side);
               glob(side, 0)[0] = 1;
               setMutate(kClumpRender, 1, 2,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
}

void runRemoveBuildings(dt::Ctx& c, const char* mangled) {
    static const GDesc gd[] = {
        {"_ZN6CPools16ms_pBuildingPoolE", 0xBC3BC8, 8,
         "rev__ZN6CPools16ms_pBuildingPoolE", false, 0, 0},
        {"_ZN6CPools14ms_pObjectPoolE", 0xBC3BD0, 8,
         "rev__ZN6CPools14ms_pObjectPoolE", false, 0, 0},
        {"_ZN6CPools13ms_pDummyPoolE", 0xBC3BD8, 8,
         "rev__ZN6CPools13ms_pDummyPoolE", false, 0, 0}};
    static const SDesc sd[] = {};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x3979AC, gd, 3, sd, 0,
               "bw remove buildings setup"))
        return;
    int area = 5;
    g_invokeFn = [&] {
        reinterpret_cast<void (*)(int)>(g_claimFn[g_side])(area);
    };
    // Pool struct F1/F2/F3, entries di F10/F11/F12
    // (stride building/dummy 0x60, object 0x220),
    // byteMap di F13/F14/F15.
    auto seedPool = [](int side, int poolFab, int entriesFab,
                       int mapFab, int count) {
        fAt<void*>(side, poolFab, 0) = fab(side, entriesFab);
        fAt<void*>(side, poolFab, 8) = fab(side, mapFab);
        fAt<int>(side, poolFab, 0x10) = count;
        for (int i = 0; i < count; ++i)
            fab(side, mapFab)[i] = 0;
    };
    auto seed = [&](int side) {
        gAt<void*>(side, 0, 0) = fab(side, 1);
        gAt<void*>(side, 1, 0) = fab(side, 2);
        gAt<void*>(side, 2, 0) = fab(side, 3);
        seedPool(side, 1, 10, 13, 3);
        seedPool(side, 2, 11, 14, 2);
        seedPool(side, 3, 12, 15, 2);
        auto entry = [](int side, int fabIdx, size_t off,
                        uint8_t areaCode, uint8_t flags29) {
            unsigned char* e = fab(side, fabIdx) + off;
            *reinterpret_cast<void**>(e) = g_vt;
            *reinterpret_cast<void**>(e + 0x20) =
                fab(side, 20); // m_pRwObject
            e[0x29] = flags29;
            e[0x4B] = areaCode;
        };
        // building reverse: idx2 area13 skip, idx1
        // area5=area skip, idx0 area7 delete.
        entry(side, 10, 0, 7, 0);
        entry(side, 10, 0x60, 5, 0);
        entry(side, 10, 0xC0, 13, 0);
        // object: idx1 flags bit5 skip, idx0 delete
        // bila +0x1A0==1.
        entry(side, 11, 0, 7, 0);
        fab(side, 11)[0x1A0] = 1;
        entry(side, 11, 0x220, 7, 0x20);
        fab(side, 11)[0x220 + 0x1A0] = 1;
        // dummy: idx1 free-flag, idx0 delete.
        entry(side, 12, 0, 7, 0);
        entry(side, 12, 0x60, 7, 0);
        fab(side, 15)[1] = (unsigned char)-1;
    };
    script(c,
           {"VirtDeleteRwObject[sink](this=F10+0x0,",
            "VirtDeleteRwObject[sink](this=F11+0x0,",
            "VirtDeleteRwObject[sink](this=F12+0x0,",
            "state VirtDeleteRwObject=3 "},
           {"asing"}, "bw removebuildings dasar",
           [&](int side) {
               seed(side);
               area = 5;
               invokeClaim();
               dumpState();
           });
    script(c, {"state "},
           {"asing", "VirtDeleteRwObject[sink]"},
           "bw removebuildings pool kosong/area13",
           [&](int side) {
               seed(side);
               fAt<int>(side, 1, 0x10) = 0;
               fAt<int>(side, 2, 0x10) = 0;
               fAt<int>(side, 3, 0x10) = 0;
               area = 5;
               invokeClaim();
               seed(side);
               area = 7; // semua area7/13: tidak ada
               invokeClaim();
               dumpState();
           });
    // Saringan flags: building bit0/bit5, object
    // +0x1A0!=1, RwObject NULL.
    script(c, {"state VirtDeleteRwObject=1 "}, {"asing"},
           "bw removebuildings saringan flags",
           [&](int side) {
               seed(side);
               fab(side, 10)[0x29] = 0x01;
               fab(side, 11)[0x1A0] = 2;
               *reinterpret_cast<void**>(fab(side, 12) +
                                         0x20) = nullptr;
               // hanya building idx1 (area5) bila
               // area=9 yang terhapus.
               area = 9;
               invokeClaim();
               dumpState();
           });
    // Mutasi byteMap building di DeleteRwObject
    // pertama (object pool belum jalan): tandai
    // object idx0 free sehingga dilewati.
    script(c, {"mutasi(mode=1)", "state VirtDeleteRwObject=2 "},
           {"asing", "VirtDeleteRwObject[sink](this=F11"},
           "bw removebuildings mutasi bytemap",
           [&](int side) {
               seed(side);
               area = 5;
               setMutate(kVirtDeleteRw, 1, 1, [](int) {
                   fab(g_side, 14)[0] = (unsigned char)-1;
               });
               invokeClaim();
               dumpState();
           });
    // Reentransi di DeleteRwObject pertama.
    script(c, {"mutasi(mode=2)", "state VirtDeleteRwObject=6 "},
           {"asing"}, "bw removebuildings reentransi",
           [&](int side) {
               seed(side);
               area = 5;
               setMutate(kVirtDeleteRw, 1, 2,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
}

void runStoreShadowPed(dt::Ctx& c, const char* mangled) {
    static const GDesc gd[] = {
        {"TheCamera", 0xBBA8D0, 0x40, "rev_TheCamera", false,
         0, 0},
        {"MAX_DISTANCE_PED_SHADOWS", 0xCF76E0, 4,
         "rev_MAX_DISTANCE_PED_SHADOWS", false, 0, 0},
        {"MAX_DISTANCE_PED_SHADOWS_SQR", 0xCF76E4, 4,
         "rev_MAX_DISTANCE_PED_SHADOWS_SQR", false, 0, 0},
        {"_ZN10CTimeCycle16m_CurrentColoursE", 0xBD75C8, 0x60,
         "rev__ZN10CTimeCycle16m_CurrentColoursE", false, 0x40,
         0x20},
        {"_ZN5CGame8currAreaE", 0xBC2418, 4,
         "rev__ZN5CGame8currAreaE", false, 0, 0},
        {"_ZN8CShadows25ShadowsStoredToBeRenderedE", 0xCEB220,
         2, "rev__ZN8CShadows25ShadowsStoredToBeRenderedE",
         false, 0, 0},
        {"_ZN8CShadows15asShadowsStoredE", 0xCEB228, 0xC00,
         "rev__ZN8CShadows15asShadowsStoredE", false, 0, 0},
        {"gpShadowPedTex", 0xCEB1C8, 8, "rev_gpShadowPedTex",
         false, 0, 0}};
    static const SDesc sd[] = {
        {"_ZN4CPed15GetBonePositionER5RwV3djb",
         (void*)&rec_GetBonePos, 0x59AEE4},
        {"_Z13FindPlayerPedi", (void*)&rec_FindPlayerPed,
         0x4EFAE0},
        {"_ZN7CCamera15IsSphereVisibleERK7CVectorf",
         (void*)&rec_IsSphereVisible, 0x3C0430}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6DE5C4, gd, 8, sd, 3,
               "bw store shadow ped setup"))
        return;
    g_invokeFn = [] {
        reinterpret_cast<void (*)(void*, float, float, float,
                                  float, float, float)>(
            g_claimFn[g_side])(fab(g_side, 1), 1.0f, 2.0f,
                               3.0f, 4.0f, 5.0f, 6.0f);
    };
    auto seed = [](int side) {
        // TheCamera simple transform pos (0,0,0).
        gAt<void*>(side, 0, 0x18) = nullptr;
        Vec cam{0.0f, 0.0f, 0.0f};
        std::memcpy(glob(side, 0) + 8, &cam, sizeof cam);
        Vec ent{1.0f, 1.0f, 0.0f};
        std::memcpy(fab(side, 1) + 8, &ent, sizeof ent);
        fAt<void*>(side, 1, 0x18) = nullptr;
        gAt<float>(side, 1, 0) = 20.0f;
        gAt<float>(side, 2, 0) = 400.0f;
        gAt<uint16_t>(side, 3, 0x48) = 200; // shadowStrength
        gAt<uint8_t>(side, 4, 0) = 0;
        gAt<uint16_t>(side, 5, 0) = 0;
        gAt<void*>(side, 7, 0) = fab(side, 7);
        g_pre.retVec[kGetBonePos][0] = {3.0f, 4.0f, 5.0f};
        g_pre.retTag[kFindPlayerPed][0] = -1;
        g_pre.retBool[kIsSphereVisible][0] = 1;
    };
    script(c,
           {"GetBonePosition[sink](this=F1+0x0,bone=0,"
            "update=0,out=(40400000,40800000,40a00000),",
            "FindPlayerPed[sink](player=-1,ret=NULL,",
            "IsSphereVisible[sink](this=G0+0x0,",
            "state GetBonePosition=1 FindPlayerPed=1 "
            "IsSphereVisible=1 "},
           {}, "bw storeped dasar", [&](int side) {
               seed(side);
               invokeClaim();
               dumpState();
           });
    // Jarak >= MAX: kembali sebelum FindPlayerPed.
    script(c,
           {"state GetBonePosition=1 "},
           {"FindPlayerPed[sink]", "IsSphereVisible[sink]"},
           "bw storeped terlalu jauh", [&](int side) {
               seed(side);
               g_pre.retVec[kGetBonePos][0] = {20.0f, 0.0f,
                                               0.0f};
               invokeClaim();
               dumpState();
           });
    // Player sendiri: IsSphereVisible dilewati.
    // Bukan player + tidak terlihat: kembali.
    script(c,
           {"FindPlayerPed[sink](player=-1,ret=F1+0x0,",
            "state GetBonePosition=2 FindPlayerPed=2 "
            "IsSphereVisible=1 "},
           {"asing"}, "bw storeped player/tak terlihat",
           [&](int side) {
               seed(side);
               g_pre.retTag[kFindPlayerPed][0] = 1;
               invokeClaim();
               g_pre.retTag[kFindPlayerPed][1] = -1;
               g_pre.retBool[kIsSphereVisible][0] = 0;
               invokeClaim();
               dumpState();
           });
    // currArea != 0 (skala 0.5/0.75, brightness
    // 0.65) + jarak jauh (brightness turun) +
    // tabel penuh >47.
    script(c,
           {"state GetBonePosition=2 FindPlayerPed=2 "
            "IsSphereVisible=2 "},
           {"asing"}, "bw storeped area/jauh/penuh",
           [&](int side) {
               seed(side);
               gAt<uint8_t>(side, 4, 0) = 3;
               g_pre.retVec[kGetBonePos][0] = {15.0f, 0.0f,
                                               0.0f};
               invokeClaim();
               gAt<uint16_t>(side, 5, 0) = 48;
               g_pre.retVec[kGetBonePos][1] = {3.0f, 4.0f,
                                               5.0f};
               invokeClaim();
               dumpState();
           });
    // Mutasi currArea + counter di IsSphereVisible.
    script(c, {"mutasi(mode=1)"}, {"asing"},
           "bw storeped mutasi visible", [&](int side) {
               seed(side);
               setMutate(kIsSphereVisible, 1, 1, [](int) {
                   gAt<uint8_t>(g_side, 4, 0) = 2;
                   gAt<uint16_t>(g_side, 5, 0) = 10;
               });
               invokeClaim();
               dumpState();
           });
    script(c,
           {"mutasi(mode=2)", "GetBonePosition=2 "},
           {"asing"}, "bw storeped reentransi",
           [&](int side) {
               seed(side);
               g_pre.retVec[kGetBonePos][1] = {3.0f, 4.0f,
                                               5.0f};
               g_pre.retTag[kFindPlayerPed][1] = -1;
               g_pre.retBool[kIsSphereVisible][1] = 1;
               setMutate(kGetBonePos, 1, 2,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
}

void runFallingGlassUpdate(dt::Ctx& c, const char* mangled) {
    static const GDesc gd[] = {
        {"_ZN6CTimer22m_snTimeInMillisecondsE", 0xBDC558, 4,
         "rev__ZN6CTimer22m_snTimeInMillisecondsE", false, 0,
         0},
        {"_ZN6CTimer12ms_fTimeStepE", 0xBDC580, 4,
         "rev__ZN6CTimer12ms_fTimeStepE", false, 0, 0},
        {"AudioEngine", 0xBB65F8, 8, "rev_AudioEngine", false,
         0, 0},
        {"g_fx", 0xA062A8, 8, "rev_g_fx", false, 0, 0}};
    // batch37: CrossProduct keluar recorder -- rev
    // meng-inline/direct-bl (tidak ada bl di badan rev
    // Update), orig lewat PLT; badan asli jalan dua sisi
    // dan hasil spin dibandingkan hash fabrikasi.
    static const SDesc sd[] = {
        {"_ZN12CAudioEngine25ReportGlassCollisionEventEiR7CVector",
         (void*)&rec_ReportGlass, 0x49B378},
        {"_ZN5CRGBAC1Ehhhh", (void*)&rec_CRGABCtor, 0x6C5998},
        {"rand", (void*)&rec_Rand, 0},
        {"_ZN4Fx_c8AddGlassER7CVectorR6RwRGBAfi",
         (void*)&rec_AddGlass, 0x435094}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6D036C, gd, 4, sd, 4,
               "bw falling glass update setup"))
        return;
    g_invokeFn = [] {
        reinterpret_cast<void (*)(void*)>(g_claimFn[g_side])(
            fab(g_side, 1));
    };
    auto seed = [](int side) {
        gAt<uint32_t>(side, 0, 0) = 5000;
        gAt<float>(side, 1, 0) = 2.0f;
        // Matrix basis identitas, tx/ty/tz 1/2/10.
        float* m = reinterpret_cast<float*>(fab(side, 1));
        for (int i = 0; i < 16; ++i) m[i] = 0.0f;
        m[0] = m[5] = m[10] = 1.0f;
        m[12] = 1.0f; m[13] = 2.0f; m[14] = 10.0f;
        Vec speed{1.0f, 0.5f, -1.0f};
        std::memcpy(fab(side, 1) + 0x50, &speed, sizeof speed);
        Vec spin{0.1f, 0.2f, 0.3f};
        std::memcpy(fab(side, 1) + 0x5C, &spin, sizeof spin);
        fAt<uint32_t>(side, 1, 0x68) = 1000;
        fAt<float>(side, 1, 0x6C) = 0.0f; // GroundZ
        fab(side, 1)[0x75] = 1;           // Active
        fab(side, 1)[0x77] = 0;           // bWindScreen
        for (int i = 0; i < 8; ++i)
            g_pre.retInt[kRand][i] = 0x40000000 + i;
    };
    script(c, {"state "},
           {"asing", "ReportGlassCollision[sink]",
            "FxAddGlass[sink]"},
           "bw fallingglass di udara", [&](int side) {
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c, {"state "},
           {"asing", "CrossProduct[sink]"},
           "bw fallingglass belum aktif waktu",
           [&](int side) {
               seed(side);
               fAt<uint32_t>(side, 1, 0x68) = 6000;
               invokeClaim();
               dumpState();
           });
    // Jatuh ke tanah, bukan windscreen: report +
    // CRGBA + 4x rand/AddGlass.
    script(c,
           {"ReportGlassCollision[sink](this=G2+0x0,event=127,",
            "CRGBACtor[sink](this=stack,r=255,g=255,b=255,"
            "a=32,",
            "rand[sink](ret=1073741824,",
            "FxAddGlass[sink](this=G3+0x0,",
            "state ReportGlassCollision=1 "
            "CRGBACtor=1 rand=4 FxAddGlass=4 "},
           {}, "bw fallingglass jatuh", [&](int side) {
               seed(side);
               fAt<float>(side, 1, 0x6C) = 20.0f;
               invokeClaim();
               dumpState();
           });
    // Windscreen: skala 1, gravitasi tabel[1],
    // jatuh tanpa AddGlass.
    script(c,
           {"ReportGlassCollision[sink](",
            "state ReportGlassCollision=1 "},
           {"FxAddGlass[sink]", "rand[sink]"},
           "bw fallingglass windscreen jatuh",
           [&](int side) {
               seed(side);
               fab(side, 1)[0x77] = 1;
               fAt<float>(side, 1, 0x6C) = 20.0f;
               invokeClaim();
               dumpState();
           });
    // bWindScreen byte 2: skala 1 (bukan-nol),
    // gravitasi tabel[2]=0, jatuh + AddGlass
    // (bWindScreen bool dibaca sebagai byte).
    script(c,
           {"state ReportGlassCollision=1 "
            "CRGBACtor=1 rand=4 FxAddGlass=4 "},
           {"asing"}, "bw fallingglass windscreen byte2",
           [&](int side) {
               seed(side);
               fab(side, 1)[0x77] = 2;
               fAt<float>(side, 1, 0x6C) = 20.0f;
               invokeClaim();
               dumpState();
           });
    // Mutasi bWindScreen di ReportGlassCollision:
    // AddGlass sesudahnya dilewati (cek sesudah report).
    script(c,
           {"mutasi(mode=1)", "ReportGlassCollision[sink]("},
           {"asing", "FxAddGlass[sink]"},
           "bw fallingglass mutasi windscreen",
           [&](int side) {
               seed(side);
               fAt<float>(side, 1, 0x6C) = 20.0f;
               setMutate(kReportGlass, 1, 1, [](int) {
                   fab(g_side, 1)[0x77] = 1;
               });
               invokeClaim();
               dumpState();
           });
    // Reentransi di rand pertama jalur jatuh: klaim
    // dalam report+AddGlass lagi (Active sudah false
    // tapi tz<GroundZ), luar menyelesaikan sisanya.
    script(c,
           {"mutasi(mode=2)", "ReportGlassCollision=2 ",
            "rand=8 ", "FxAddGlass=8 "},
           {"asing"}, "bw fallingglass reentransi",
           [&](int side) {
               seed(side);
               fAt<float>(side, 1, 0x6C) = 20.0f;
               for (int i = 8; i < 16; ++i)
                   g_pre.retInt[kRand][i] = 0x40000000 + i;
               setMutate(kRand, 1, 2,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
}

void runMarkersInit(dt::Ctx& c, const char* mangled) {
    static const GDesc gd[] = {
        {"_ZN10C3dMarkers14m_aMarkerArrayE", 0xCFBB60, 0x1700,
         "rev__ZN10C3dMarkers14m_aMarkerArrayE", false, 0, 0},
        {"_ZN10C3dMarkers15m_pRpClumpArrayE", 0xCFBB28, 0x38,
         "rev__ZN10C3dMarkers15m_pRpClumpArrayE", false, 0, 0},
        {"_ZN10C3dMarkers16NumActiveMarkersE", 0xCFD260, 4,
         "rev__ZN10C3dMarkers16NumActiveMarkersE", false, 0, 0},
        {"_ZN10C3dMarkers14m_angleDiamondE", 0xCFD268, 4,
         "rev__ZN10C3dMarkers14m_angleDiamondE", false, 0, 0}};
    static const SDesc sd[] = {
        {"_ZN9CTxdStore11FindTxdSlotEPKc",
         (void*)&rec_FindTxdSlot, 0x6F8EA0},
        {"_ZN9CTxdStore14PushCurrentTxdEv",
         (void*)&rec_PushTxd, 0x6F92A8},
        {"_ZN9CTxdStore13SetCurrentTxdEiPKc",
         (void*)&rec_SetCurrentTxd, 0x6F91EC},
        {"_ZN8CFileMgr9ChangeDirEPKc", (void*)&rec_ChangeDir,
         0x4D28B0},
        {"_ZN10CModelInfo12GetModelInfoEPKcPi",
         (void*)&rec_GetModelInfo, 0x45C6CC},
        {"_ZN10CStreaming12RequestModelEii",
         (void*)&rec_RequestModel, 0x3949E0},
        {"_ZN10CStreaming22LoadAllRequestedModelsEb",
         (void*)&rec_LoadAllReq, 0x396B28},
        {"_ZN14CBaseModelInfo6AddRefEv", (void*)&rec_AddRef,
         0x45B528},
        {"_Z13RpClumpCreatev", (void*)&rec_ClumpCreate,
         0x2BA4AC},
        {"_Z18RwFrameSetIdentityP7RwFrame",
         (void*)&rec_FrameIdentity, 0x270290},
        {"_Z16RpClumpAddAtomicP7RpClumpP8RpAtomic",
         (void*)&rec_ClumpAddAtomic, 0x2BA680},
        {"_ZN9CTxdStore13PopCurrentTxdEv", (void*)&rec_PopTxd,
         0x6F92D4}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6E41DC, gd, 4, sd, 12,
               "bw 3d markers init setup"))
        return;
    g_invokeFn = [] {
        reinterpret_cast<void (*)()>(g_claimFn[g_side])();
    };
    auto seed = [](int side) {
        for (int i = 0; i < 7; ++i)
            gAt<void*>(side, 1, i * 8) = fab(side, 20);
        gAt<int>(side, 2, 0) = 77;
        gAt<float>(side, 3, 0) = 12.5f;
        g_pre.retInt[kFindTxdSlot][0] = 31;
        for (int i = 0; i < 3; ++i) {
            g_pre.retTag[kGetModelInfo][i] = 5;
            g_pre.retInt[kGetModelInfo][i] = 100 + i;
            g_pre.retTag[kVirtCreateInstance][i] = 6;
            g_pre.retTag[kClumpCreate][i] = 8 + i;
        }
        fAt<void*>(side, 6, 8) = fab(side, 7);
    };
    script(c,
           {"FindTxdSlot[sink](name=\"particle\",ret=31,",
            "PushCurrentTxd[sink](",
            "SetCurrentTxd[sink](slot=31,name=NULL,",
            "ChangeDir[sink](dir=\"\\\",",
            "GetModelInfo[sink](name=\"cylinder\",id=100,",
            "GetModelInfo[sink](name=\"hoop\",id=101,",
            "GetModelInfo[sink](name=\"diamond_3\",id=102,",
            "PopCurrentTxd[sink](",
            "state FindTxdSlot=1 PushCurrentTxd=1 "
            "SetCurrentTxd=1 ChangeDir=1 GetModelInfo=3 "
            "RequestModel=3 LoadAllRequested=3 AddRef=3 "
            "RpClumpCreate=3 RwFrameSetIdentity=3 "
            "RpClumpAddAtomic=3 PopCurrentTxd=1 "
            "VirtCreateInstance=3 "},
           {"asing"}, "bw markersinit dasar",
           [&](int side) {
               seed(side);
               invokeClaim();
               dumpState();
           });
    // ClumpCreate NULL semua: slot array NULL,
    // frame tetap ditulis ke clump NULL? Badan
    // loadClump menulis clump+8 -- fabrikasi
    // preset NULL akan crash kedua sisi, jadi
    // preset clump fabrikasi yang sama dipakai
    // ulang (diamond berbagi slot 0/5/6).
    script(c,
           {"RpClumpCreate[sink](ret=F8+0x0,",
            "state FindTxdSlot=1 PushCurrentTxd=1 "
            "SetCurrentTxd=1 ChangeDir=1 GetModelInfo=3 "
            "RequestModel=3 LoadAllRequested=3 AddRef=3 "
            "RpClumpCreate=3 RwFrameSetIdentity=3 "
            "RpClumpAddAtomic=3 PopCurrentTxd=1 "
            "VirtCreateInstance=3 "},
           {"asing"}, "bw markersinit clump sama",
           [&](int side) {
               seed(side);
               for (int i = 0; i < 3; ++i)
                   g_pre.retTag[kClumpCreate][i] = 8;
               invokeClaim();
               dumpState();
           });
    // Mutasi NumActiveMarkers/angle di ChangeDir:
    // sudah dinolkan sebelum sink, mutasi bertahan.
    script(c, {"mutasi(mode=1)"}, {"asing"},
           "bw markersinit mutasi changedir",
           [&](int side) {
               seed(side);
               setMutate(kChangeDir, 1, 1, [](int) {
                   gAt<int>(g_side, 2, 0) = 55;
                   gAt<float>(g_side, 3, 0) = 3.25f;
               });
               invokeClaim();
               dumpState();
           });
    // Mutasi slot clump array di PopTxd: sesudah
    // sink tidak ditulis lagi, mutasi bertahan.
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "bw markersinit mutasi pop", [&](int side) {
               seed(side);
               setMutate(kPopTxd, 1, 2, [](int) {
                   gAt<void*>(g_side, 1, 0) = fab(g_side, 19);
               });
               invokeClaim();
               dumpState();
           });
    // Reentransi di FindTxdSlot.
    script(c,
           {"mutasi(mode=3)", "FindTxdSlot=2 ",
            "GetModelInfo=6 ", "PopCurrentTxd=2 "},
           {"asing"}, "bw markersinit reentransi",
           [&](int side) {
               seed(side);
               g_pre.retInt[kFindTxdSlot][1] = 31;
               for (int i = 3; i < 6; ++i) {
                   g_pre.retTag[kGetModelInfo][i] = 5;
                   g_pre.retInt[kGetModelInfo][i] = 97 + i;
                   g_pre.retTag[kVirtCreateInstance][i] = 6;
                   g_pre.retTag[kClumpCreate][i] = 8;
               }
               setMutate(kFindTxdSlot, 1, 3,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
}

void runShadowsInit(dt::Ctx& c, const char* mangled) {
    static const GDesc gd[] = {
        {"gpShadowCarTex", 0xCEB1C0, 8, "rev_gpShadowCarTex",
         false, 0, 0},
        {"gpShadowPedTex", 0xCEB1C8, 8, "rev_gpShadowPedTex",
         false, 0, 0},
        {"gpShadowHeliTex", 0xCEB1D0, 8,
         "rev_gpShadowHeliTex", false, 0, 0},
        {"gpShadowBikeTex", 0xCEB1D8, 8,
         "rev_gpShadowBikeTex", false, 0, 0},
        {"gpShadowBaronTex", 0xCEB1E0, 8,
         "rev_gpShadowBaronTex", false, 0, 0},
        {"gpShadowExplosionTex", 0xCEB1E8, 8,
         "rev_gpShadowExplosionTex", false, 0, 0},
        {"gpShadowHeadLightsTex", 0xCEB1F0, 8,
         "rev_gpShadowHeadLightsTex", false, 0, 0},
        {"gpShadowHeadLightsTex2", 0xCEB1F8, 8,
         "rev_gpShadowHeadLightsTex2", false, 0, 0},
        {"gpBloodPoolTex", 0xCEB200, 8, "rev_gpBloodPoolTex",
         false, 0, 0},
        {"gpHandManTex", 0xCEB208, 8, "rev_gpHandManTex",
         false, 0, 0},
        {"gpCrackedGlassTex", 0xCEB210, 8,
         "rev_gpCrackedGlassTex", false, 0, 0},
        {"gpPostShadowTex", 0xCEB218, 8,
         "rev_gpPostShadowTex", false, 0, 0},
        {"_ZN8CShadows14aStaticShadowsE", 0xCF5BA8, 0xF00,
         "rev__ZN8CShadows14aStaticShadowsE", false, 0, 0},
        {"_ZL15ShadowIndexList", 0xCF76B0, 0x30,
         "rev__ZL15ShadowIndexList", true, 0, 0},
        {"_ZN8CShadows15pEmptyBunchListE", 0xCF6AA8, 8,
         "rev__ZN8CShadows15pEmptyBunchListE", false, 0, 0},
        {"_ZN8CShadows12aPolyBunchesE", 0xCEBE28, 0x9D80,
         "rev__ZN8CShadows12aPolyBunchesE", false, 0, 0},
        {"_ZN8CShadows17aPermanentShadowsE", 0xCF6AB0, 0xC00,
         "rev__ZN8CShadows17aPermanentShadowsE", false, 0, 0}};
    static const SDesc sd[] = {
        {"_ZN9CTxdStore14PushCurrentTxdEv",
         (void*)&rec_PushTxd, 0x6F92A8},
        {"_ZN9CTxdStore11FindTxdSlotEPKc",
         (void*)&rec_FindTxdSlot, 0x6F8EA0},
        {"_ZN9CTxdStore13SetCurrentTxdEiPKc",
         (void*)&rec_SetCurrentTxd, 0x6F91EC},
        {"_Z13RwTextureReadPKcS0_", (void*)&rec_TextureRead,
         0x2742C8},
        {"_ZN9CTxdStore13PopCurrentTxdEv", (void*)&rec_PopTxd,
         0x6F92D4}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6DD170, gd, 17, sd, 5,
               "bw shadows init setup"))
        return;
    g_invokeFn = [] {
        reinterpret_cast<void (*)()>(g_claimFn[g_side])();
    };
    auto seed = [](int) {
        g_pre.retInt[kFindTxdSlot][0] = 31;
        for (int i = 0; i < 8; ++i)
            g_pre.retTag[kTextureRead][i] = 10 + (i % 4);
    };
    script(c,
           {"PushCurrentTxd[sink](",
            "FindTxdSlot[sink](name=\"particle\",ret=31,",
            "SetCurrentTxd[sink](slot=31,name=NULL,",
            "name=\"shad_car\",mask=NULL,",
            "name=\"shad_ped\",mask=NULL,",
            "name=\"shad_heli\",mask=NULL,",
            "name=\"shad_bike\",mask=NULL,",
            "name=\"shad_rcbaron\",mask=NULL,",
            "name=\"shad_exp\",mask=NULL,",
            "name=\"headlight\",mask=NULL,",
            "name=\"headlight1\",mask=NULL,",
            "name=\"bloodpool_64\",mask=NULL,",
            "name=\"handman\",mask=NULL,",
            "name=\"wincrack_32\",mask=NULL,",
            "name=\"lamp_shad_64\",mask=NULL,",
            "PopCurrentTxd[sink](",
            "state PushCurrentTxd=1 FindTxdSlot=1 "
            "SetCurrentTxd=1 RwTextureRead=12 PopCurrentTxd=1 "},
           {"asing"}, "bw shadowsinit dasar",
           [&](int side) {
               seed(side);
               invokeClaim();
               dumpState();
           });
    // TextureRead NULL bergantian.
    script(c,
           {"state PushCurrentTxd=1 FindTxdSlot=1 "
            "SetCurrentTxd=1 RwTextureRead=12 PopCurrentTxd=1 "},
           {"asing"}, "bw shadowsinit texture null",
           [&](int side) {
               seed(side);
               for (int i = 0; i < 8; i += 2)
                   g_pre.retTag[kTextureRead][i] = -1;
               invokeClaim();
               dumpState();
           });
    // Mutasi tekstur pertama + bunch list di
    // TextureRead pertama: tekstur ditimpa hasil
    // sink, bunch list ditulis ulang sesudah Pop.
    script(c, {"mutasi(mode=1)"}, {"asing"},
           "bw shadowsinit mutasi texture", [&](int side) {
               seed(side);
               setMutate(kTextureRead, 1, 1, [](int) {
                   gAt<void*>(g_side, 0, 0) = fab(g_side, 19);
                   gAt<void*>(g_side, 14, 0) = fab(g_side, 19);
               });
               invokeClaim();
               dumpState();
           });
    // Mutasi aPermanentShadows Type di PopTxd:
    // loop Type=0 sesudah sink menimpanya.
    script(c, {"mutasi(mode=2)"}, {"asing"},
           "bw shadowsinit mutasi pop", [&](int side) {
               seed(side);
               setMutate(kPopTxd, 1, 2, [](int) {
                   glob(g_side, 16)[0x3A] = 9;
                   gAt<uint64_t>(g_side, 12, 0) = 12345;
               });
               invokeClaim();
               dumpState();
           });
    script(c,
           {"mutasi(mode=3)", "RwTextureRead=24 ",
            "PopCurrentTxd=2 "},
           {"asing"}, "bw shadowsinit reentransi",
           [&](int side) {
               seed(side);
               g_pre.retInt[kFindTxdSlot][1] = 31;
               setMutate(kPushTxd, 1, 3,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
}

void runDirectionArrows(dt::Ctx& c, const char* mangled) {
    static const GDesc gd[] = {
        {"_ZN10C3dMarkers18ms_directionArrowsE", 0xCFE4B8,
         0xF0, "rev__ZN10C3dMarkers18ms_directionArrowsE",
         false, 0, 0},
        {"_ZN10C3dMarkers15m_pRpClumpArrayE", 0xCFBB28, 0x38,
         "rev__ZN10C3dMarkers15m_pRpClumpArrayE", false, 0, 0},
        {"_ZN10C3dMarkers19m_user3dMarkerColorE", 0xCFE4B4, 4,
         "rev__ZN10C3dMarkers19m_user3dMarkerColorE", false, 0,
         0},
        {"_ZN12CPostEffects6ms_imfE", 0xCEA540, 0x160,
         "rev__ZN12CPostEffects6ms_imfE", false, 0x140, 0x20}};
    static const SDesc sd[] = {
        {"_Z16RwRenderStateGet13RwRenderStatePv",
         (void*)&rec_RenderStateGet, 0x27D6B8},
        {"_Z16RwRenderStateSet13RwRenderStatePv",
         (void*)&rec_RenderStateSet, 0x27D668},
        {"_Z18RwFrameSetIdentityP7RwFrame",
         (void*)&rec_FrameIdentity, 0x270290},
        {"_Z16RwFrameTranslateP7RwFramePK5RwV3d15RwOpCombineType",
         (void*)&rec_FrameTranslate, 0x270060},
        {"_ZN7CMatrixC1EP11RwMatrixTagb",
         (void*)&rec_MatrixCtor, 0x53731C},
        {"_ZNK7CMatrix8UpdateRWEv",
         (void*)&rec_MatrixUpdateRW, 0x53757C},
        {"_ZN7CMatrix6AttachEP11RwMatrixTagb",
         (void*)&rec_MatrixAttach, 0x53738C},
        {"_ZN7CMatrix8SetUnityEv",
         (void*)&rec_MatrixSetUnity, 0x5377C8},
        {"_Z12CrossProductRK7CVectorS1_",
         (void*)&rec_CrossProduct, 0x538EC4},
        {"_ZN7CVector9NormaliseEv", (void*)&rec_Normalise,
         0x5390C8},
        {"_ZmlRK7CMatrixS1_", (void*)&rec_MatrixMul, 0x5382B0},
        {"_ZN7CMatrixaSERKS_", (void*)&rec_MatrixAssign,
         0x5371B0},
        {"_ZN7CMatrixD1Ev", (void*)&rec_MatrixDtor, 0x537438},
        {"_Z20RwFrameUpdateObjectsP7RwFrame",
         (void*)&rec_FrameUpdateObjects, 0x26F7B4},
        {"_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_",
         (void*)&rec_ClumpForAllAtomics, 0x2BA020},
        {"_Z13RpClumpRenderP7RpClump", (void*)&rec_ClumpRender,
         0x2BA6A4}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6E3B84, gd, 4, sd, 16,
               "bw direction arrows setup"))
        return;
    g_cbFn[0] = c.origFn("_ZN10C3dMarkers20User3dMarkerAtomicCBEP8RpAtomicPv");
    g_cbFn[1] = c.revFn("_ZN10C3dMarkers20User3dMarkerAtomicCBEP8RpAtomicPv");
    c.check(g_cbFn[0] && g_cbFn[1], "bw arrows cb literal");
    if (!g_cbFn[0] || !g_cbFn[1]) return;
    g_invokeFn = [] {
        reinterpret_cast<void (*)()>(g_claimFn[g_side])();
    };
    auto seed = [](int side) {
        for (int i = 0; i < 5; ++i) {
            unsigned char* a = glob(side, 0) + i * 0x30;
            a[0] = 0;
            Vec pos{(float)i, (float)(i + 1), (float)(i + 2)};
            std::memcpy(a + 4, &pos, sizeof pos);
            *reinterpret_cast<float*>(a + 0x10) = 2.0f;
            Vec normal{0.0f, 0.0f, 1.0f};
            std::memcpy(a + 0x14, &normal, sizeof normal);
            *reinterpret_cast<int*>(a + 0x20) = 10 + i;
            *reinterpret_cast<int*>(a + 0x24) = 20 + i;
            *reinterpret_cast<int*>(a + 0x28) = 30 + i;
            *reinterpret_cast<int*>(a + 0x2C) = 40 + i;
        }
        for (int i = 0; i < 7; ++i)
            gAt<void*>(side, 1, i * 8) = nullptr;
        gAt<void*>(side, 1, 5 * 8) = fab(side, 5);
        fAt<void*>(side, 5, 8) = fab(side, 6); // frame
        float* fm = reinterpret_cast<float*>(fab(side, 6) + 0x20);
        for (int i = 0; i < 16; ++i) fm[i] = 0.0f;
        fm[0] = fm[5] = fm[10] = 1.0f;
        fm[12] = 1.0f; fm[13] = 2.0f; fm[14] = 3.0f;
        for (int i = 0; i < 8; ++i)
            g_pre.retInt[kRenderStateGet][i] = 100 + i;
    };
    script(c, {"state "},
           {"asing", "RpClumpRender[sink]"},
           "bw arrows tidak aktif", [&](int side) {
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c,
           {"RwRenderStateGet[sink](state=20,",
            "RwRenderStateGet[sink](state=12,",
            "RwFrameSetIdentity[sink](frame=F6+0x0,",
            "CMatrixCtor[sink](", "CMatrixUpdateRW[sink](",
            "CMatrixAttach[sink](", "CMatrixSetUnity[sink](",
            "CMatrixMul[sink](", "CMatrixAssign[sink](",
            "CMatrixDtor[sink](",
            "RwFrameUpdateObjects[sink](frame=F6+0x0,",
            "RpClumpForAllAtomics[sink](clump=F5+0x0,cb=CB,",
            "RpClumpRender[sink](clump=F5+0x0,",
            "state RwRenderStateGet=4 RwRenderStateSet=8 "
            "RwFrameSetIdentity=1 RwFrameTranslate=1 "
            "CMatrixCtor=1 CMatrixUpdateRW=3 CMatrixAttach=1 "
            "CMatrixSetUnity=1 CMatrixMul=1 CMatrixAssign=1 "
            "CMatrixDtor=4 RwFrameUpdateObjects=2 "
            "RpClumpForAllAtomics=2 RpClumpRender=2 "},
           {"asing", "CrossProduct[sink]"},
           "bw arrows normal z", [&](int side) {
               seed(side);
               glob(side, 0)[0] = 1;
               invokeClaim();
               dumpState();
           });
    // Normal miring: CrossProduct + Normalise x2.
    script(c,
           {"CrossProduct[sink](", "CVectorNormalise[sink](",
            "state RwRenderStateGet=4 RwRenderStateSet=8 "
            "RwFrameSetIdentity=1 RwFrameTranslate=1 "
            "CMatrixCtor=1 CMatrixUpdateRW=3 CMatrixAttach=1 "
            "CMatrixSetUnity=1 CrossProduct=2 "
            "CVectorNormalise=2 CMatrixMul=1 "
            "CMatrixAssign=1 CMatrixDtor=4 "
            "RwFrameUpdateObjects=2 RpClumpForAllAtomics=2 "
            "RpClumpRender=2 "},
           {"asing"}, "bw arrows normal miring",
           [&](int side) {
               seed(side);
               glob(side, 0)[0] = 1;
               Vec normal{0.0f, 1.0f, 0.0f};
               std::memcpy(glob(side, 0) + 0x14, &normal,
                           sizeof normal);
               invokeClaim();
               dumpState();
           });
    // Dua panah aktif; yang pertama one-shot mati.
    script(c, {"RpClumpRender=4 ", "RwRenderStateGet=4 "},
           {"asing"}, "bw arrows dua aktif", [&](int side) {
               seed(side);
               glob(side, 0)[0] = 1;
               glob(side, 0)[2 * 0x30] = 1;
               invokeClaim();
               invokeClaim(); // keduanya sudah mati
               dumpState();
           });
    // Mutasi fSize panah berikut di ClumpRender
    // pertama + aktifkan panah terakhir.
    script(c, {"mutasi(mode=1)", "RpClumpRender=4 "},
           {"asing"}, "bw arrows mutasi render",
           [&](int side) {
               seed(side);
               glob(side, 0)[0] = 1;
               setMutate(kClumpRender, 1, 1, [](int) {
                   glob(g_side, 0)[4 * 0x30] = 1;
                   *reinterpret_cast<float*>(
                       glob(g_side, 0) + 4 * 0x30 + 0x10) =
                       5.0f;
               });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)", "RpClumpRender=4 "},
           {"asing"}, "bw arrows reentransi",
           [&](int side) {
               seed(side);
               glob(side, 0)[0] = 1;
               setMutate(kClumpRender, 1, 2,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
}

void runSunReflection(dt::Ctx& c, const char* mangled) {
    static const GDesc gd[] = {
        {"_ZN10CTimeCycle13m_VectorToSunE", 0xBDC2D4, 0xC0,
         "rev__ZN10CTimeCycle13m_VectorToSunE", false, 0, 0x30},
        {"_ZN10CTimeCycle20m_CurrentStoredValueE", 0xBDC2D0, 4,
         "rev__ZN10CTimeCycle20m_CurrentStoredValueE", false, 0,
         0},
        {"_ZN8CWeather13CloudCoverageE", 0xD21704, 4,
         "rev__ZN8CWeather13CloudCoverageE", false, 0, 0},
        {"_ZN8CWeather9FoggynessE", 0xD21708, 4,
         "rev__ZN8CWeather9FoggynessE", false, 0, 0},
        {"_ZN8CWeather4WindE", 0xD21728, 4,
         "rev__ZN8CWeather4WindE", false, 0, 0},
        {"TheCamera", 0xBBA8D0, 0x40, "rev_TheCamera", false,
         0, 0},
        {"_ZN10CTimeCycle16m_CurrentColoursE", 0xBD75C8, 0x60,
         "rev__ZN10CTimeCycle16m_CurrentColoursE", false, 0x2C,
         0x14},
        {"TempVertexBuffer", 0xCFE6F8, 0x20000, "rev_TempVertexBuffer", false,
         0, 0x24 * 48},
        {"TempBufferRenderIndexList", 0xD1E6F8, 0x2000, "rev_TempBufferRenderIndexList", false, 0, 0x100},
        {"TempBufferIndicesStored", 0xD206F8, 4, "rev_TempBufferIndicesStored", false,
         0, 0},
        {"TempBufferVerticesStored", 0xD206FC, 4, "rev_TempBufferVerticesStored",
         false, 0, 0},
        {"gpCoronaTexture", 0xCC6A18, 0x50,
         "rev_gpCoronaTexture", false, 0, 0},
        {"_ZN6CTimer22m_snTimeInMillisecondsE", 0xBDC558, 4,
         "rev__ZN6CTimer22m_snTimeInMillisecondsE", false, 0,
         0}};
    static const SDesc sd[] = {
        {"_ZN7CVector9NormaliseEv", (void*)&rec_Normalise,
         0x5390C8},
        {"sinf", (void*)&rec_Sinf, 0},
        {"_Z16RwRenderStateSet13RwRenderStatePv",
         (void*)&rec_RenderStateSet, 0x27D668},
        {"_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj",
         (void*)&rec_Im3DTransform, 0x275D54},
        {"_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti",
         (void*)&rec_Im3DRenderIndexed, 0x275E70},
        {"_Z9RwIm3DEndv", (void*)&rec_Im3DEnd, 0x275E20}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6C6958, gd, 13, sd, 6,
               "bw sun reflection setup"))
        return;
    g_invokeFn = [] {
        reinterpret_cast<void (*)()>(g_claimFn[g_side])();
    };
    auto seed = [](int side) {
        gAt<int>(side, 1, 0) = 1;
        Vec sun{0.6f, 0.8f, 0.25f};
        std::memcpy(glob(side, 0) + 12, &sun, sizeof sun);
        gAt<float>(side, 2, 0) = 0.1f;
        gAt<float>(side, 3, 0) = 0.2f;
        gAt<float>(side, 4, 0) = 0.3f;
        gAt<void*>(side, 5, 0x18) = nullptr;
        Vec cam{0.0f, 0.0f, 10.0f};
        std::memcpy(glob(side, 5) + 8, &cam, sizeof cam);
        for (int i = 0; i < 6; ++i)
            gAt<uint16_t>(side, 6, 0x30 + i * 2) =
                (uint16_t)(100 + i * 10);
        gAt<int>(side, 9, 0) = 999;
        gAt<int>(side, 10, 0) = 888;
        for (int i = 0; i < 10; ++i)
            gAt<void*>(side, 11, i * 8) = fab(side, 5);
        fAt<void*>(side, 5, 0) = fab(side, 6); // raster
        gAt<uint32_t>(side, 12, 0) = 12345;
        for (int i = 0; i < 8; ++i)
            g_pre.retFloat[kSinf][i] = 0.25f * (i - 2);
        g_pre.retBool[kIm3DTransform][0] = 1;
    };
    script(c,
           {"CVectorNormalise[sink](", "sinf[sink](",
            "RwRenderStateSet[sink](state=8,value=0,",
            "RwRenderStateSet[sink](state=1,value=F6+0x0,",
            "RwIm3DTransform[sink](verts=G7+0x0,count=44,"
            "matrix=NULL,flags=1,ret=verts,",
            "RwIm3DRenderIndexed[sink](type=3,indices=G8+0x0,"
            "count=126,",
            "RwIm3DEnd[sink](",
            "state CVectorNormalise=1 sinf=20 "
            "RwRenderStateSet=14 RwIm3DTransform=1 "
            "RwIm3DRenderIndexed=1 RwIm3DEnd=1 "},
           {"asing"}, "bw sun dasar", [&](int side) {
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c, {"state "},
           {"asing", "CVectorNormalise[sink]",
            "RwRenderStateSet[sink]"},
           "bw sun di bawah horizon", [&](int side) {
               seed(side);
               Vec sun{0.6f, 0.8f, -0.05f};
               std::memcpy(glob(side, 0) + 12, &sun,
                           sizeof sun);
               invokeClaim();
               sun.z = -1.0f;
               std::memcpy(glob(side, 0) + 12, &sun,
                           sizeof sun);
               invokeClaim();
               dumpState();
           });
    // Strength habis oleh cuaca / fade lokasi:
    // kamera di titik fade pertama (611,875).
    script(c, {"state "},
           {"asing", "RwIm3DTransform[sink]"},
           "bw sun strength nol", [&](int side) {
               seed(side);
               gAt<float>(side, 2, 0) = 1.0f;
               invokeClaim();
               seed(side);
               Vec cam{611.0f, 875.0f, 10.0f};
               std::memcpy(glob(side, 5) + 8, &cam,
                           sizeof cam);
               invokeClaim();
               dumpState();
           });
    // Im3DTransform NULL: tanpa render/end,
    // counter tetap dinolkan.
    script(c,
           {"RwIm3DTransform[sink](verts=G7+0x0,count=44,"
            "matrix=NULL,flags=1,ret=NULL,",
            "state CVectorNormalise=1 sinf=20 "
            "RwRenderStateSet=14 RwIm3DTransform=1 "},
           {"asing", "RwIm3DRenderIndexed[sink]",
            "RwIm3DEnd[sink]"},
           "bw sun transform null", [&](int side) {
               seed(side);
               g_pre.retBool[kIm3DTransform][0] = 0;
               invokeClaim();
               dumpState();
           });
    // Mutasi waktu + tekstur di sinf pertama:
    // segmen berikut memakai waktu baru; raster
    // dibaca sesudah loop.
    script(c, {"mutasi(mode=1)", "value=F9+0x0,"}, {"asing"},
           "bw sun mutasi sinf", [&](int side) {
               seed(side);
               setMutate(kSinf, 1, 1, [](int) {
                   gAt<uint32_t>(g_side, 12, 0) = 99999;
                   gAt<void*>(g_side, 11, 4 * 8) =
                       fab(g_side, 8);
                   fAt<void*>(g_side, 8, 0) = fab(g_side, 9);
               });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)", "RwIm3DTransform=2 "},
           {"asing"}, "bw sun reentransi", [&](int side) {
               seed(side);
               for (int i = 0; i < 8; ++i)
                   g_pre.retFloat[kSinf][i] = 0.1f;
               g_pre.retBool[kIm3DTransform][1] = 1;
               setMutate(kIm3DEnd, 1, 2,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
}

void runRenderBottom(dt::Ctx& c, const char* mangled) {
    static const GDesc gd[] = {
        {"TheCamera", 0xBBA8D0, 0x40, "rev_TheCamera", false,
         0, 0},
        {"_ZL9WindShift", 0xCC69D8, 4,
         "rev__ZL9WindShift",
         true, 0, 0},
        {"_ZN8CWeather4WindE", 0xD21728, 4,
         "rev__ZN8CWeather4WindE", false, 0, 0},
        {"_ZN6CTimer12ms_fTimeStepE", 0xBDC580, 4,
         "rev__ZN6CTimer12ms_fTimeStepE", false, 0, 0},
        {"_ZN10CTimeCycle16m_CurrentColoursE", 0xBD75C8, 0xA0,
         "rev__ZN10CTimeCycle16m_CurrentColoursE", false, 0x60,
         0x40},
        {"gpCloudTex", 0xCC4CD8, 0x10, "rev_gpCloudTex", false, 0, 0},
        {"TempVertexBuffer", 0xCFE6F8, 0x20000, "rev_TempVertexBuffer", false,
         0, 0x24 * 68},
        {"TempBufferRenderIndexList", 0xD1E6F8, 0x2000, "rev_TempBufferRenderIndexList", false, 0, 0x100},
        {"TempBufferIndicesStored", 0xD206F8, 4, "rev_TempBufferIndicesStored", false,
         0, 0},
        {"TempBufferVerticesStored", 0xD206FC, 4, "rev_TempBufferVerticesStored",
         false, 0, 0}};
    static const SDesc sd[] = {
        {"_Z16RwRenderStateSet13RwRenderStatePv",
         (void*)&rec_RenderStateSet, 0x27D668},
        {"_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj",
         (void*)&rec_Im3DTransform, 0x275D54},
        {"_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti",
         (void*)&rec_Im3DRenderIndexed, 0x275E70},
        {"_Z9RwIm3DEndv", (void*)&rec_Im3DEnd, 0x275E20},
        {"_ZN7CSprite16InitSpriteBufferEv",
         (void*)&rec_InitSpriteBuffer, 0x6EA094},
        {"_ZN7CSprite15CalcScreenCoorsERK5RwV3dPS0_PfS4_bb",
         (void*)&rec_CalcScreenCoors, 0x6E9DF8},
        {"_ZN7CSprite26RenderBufferedOneXLUSpriteEfffffhhhsfh",
         (void*)&rec_RenderBufferedSprite, 0x6EA118},
        {"_ZN7CSprite17FlushSpriteBufferEv",
         (void*)&rec_FlushSpriteBuffer, 0x6E9FE8}};
    Sides s;
    SavedGlobals saved;
    if (!setup(c, s, saved, mangled, 0x6C3E80, gd, 10, sd, 8,
               "bw render bottom setup"))
        return;
    g_invokeFn = [] {
        reinterpret_cast<void (*)()>(g_claimFn[g_side])();
    };
    auto seed = [](int side) {
        gAt<void*>(side, 0, 0x18) = nullptr;
        Vec cam{0.0f, 0.0f, 300.0f};
        std::memcpy(glob(side, 0) + 8, &cam, sizeof cam);
        gAt<float>(side, 1, 0) = 0.0f; // WindShift
        gAt<float>(side, 2, 0) = 0.5f; // Wind
        gAt<float>(side, 3, 0) = 2.0f; // timeStep
        gAt<uint16_t>(side, 4, 0x62) = 200;
        gAt<uint16_t>(side, 4, 0x64) = 150;
        gAt<uint16_t>(side, 4, 0x66) = 100;
        gAt<float>(side, 4, 0x98) = 90.0f; // alphaBase
        gAt<void*>(side, 5, 0) = fab(side, 4);
        gAt<void*>(side, 5, 8) = fab(side, 5);
        fAt<void*>(side, 5, 0) = fab(side, 6); // raster
        gAt<int>(side, 8, 0) = 999;
        gAt<int>(side, 9, 0) = 888;
        for (int i = 0; i < 8; ++i) {
            g_pre.retVec[kCalcScreenCoors][i] = {100.0f, 200.0f,
                                                 0.5f};
            g_pre.retFloat[kCalcScreenCoors][i] = 2.0f;
            g_pre.retBool[kCalcScreenCoors][i] = 1;
            g_pre.retBool[kIm3DTransform][i] = 1;
        }
    };
    script(c,
           {"RwRenderStateSet[sink](state=8,value=0,",
            "RwRenderStateSet[sink](state=1,value=F6+0x0,",
            "RwIm3DTransform[sink](verts=G6+0x0,",
            "InitSpriteBuffer[sink](",
            "CalcScreenCoors[sink](",
            "RenderBufferedOneXLUSprite[sink](",
            "FlushSpriteBuffer[sink](",
            "RwRenderStateSet[sink](state=1,value=0,",
            "RwRenderStateSet[sink](state=12,value=0,",
            "RwRenderStateSet[sink](state=8,value=1,",
            "RwRenderStateSet[sink](state=6,value=1,"},
           {"asing"}, "bw bottom dasar", [&](int side) {
               seed(side);
               invokeClaim();
               dumpState();
           });
    script(c, {"state "},
           {"asing", "RwRenderStateSet[sink]",
            "InitSpriteBuffer[sink]"},
           "bw bottom kamera rendah", [&](int side) {
               seed(side);
               Vec cam{0.0f, 0.0f, -91.0f};
               std::memcpy(glob(side, 0) + 8, &cam,
                           sizeof cam);
               invokeClaim();
               cam.z = -90.0f; // tidak < -90: jalan
               std::memcpy(glob(side, 0) + 8, &cam,
                           sizeof cam);
               gAt<float>(side, 4, 0x98) = 0.0f;
               invokeClaim();
               dumpState();
           });
    // Alpha kecil: tanpa quad Im3D, sprite loop
    // tetap Init/Flush tanpa CalcScreenCoors.
    script(c,
           {"InitSpriteBuffer[sink](",
            "FlushSpriteBuffer[sink]("},
           {"asing", "RwIm3DTransform[sink]",
            "CalcScreenCoors[sink]"},
           "bw bottom alpha kecil", [&](int side) {
               seed(side);
               gAt<float>(side, 4, 0x98) = 1.0f;
               invokeClaim();
               dumpState();
           });
    // CalcScreenCoors selalu false.
    script(c, {"CalcScreenCoors[sink]("},
           {"asing", "RenderBufferedOneXLUSprite[sink]"},
           "bw bottom screen false", [&](int side) {
               seed(side);
               for (int i = 0; i < 8; ++i)
                   g_pre.retBool[kCalcScreenCoors][i] = 0;
               invokeClaim();
               dumpState();
           });
    // Panggilan kedua: WindShift terakumulasi.
    script(c, {"InitSpriteBuffer=2 ", "FlushSpriteBuffer=2 "},
           {"asing"}, "bw bottom dua kali", [&](int side) {
               seed(side);
               invokeClaim();
               invokeClaim();
               dumpState();
           });
    // Mutasi kamera + WindShift di
    // InitSpriteBuffer: loop sprite membaca
    // kamera baru tiap iterasi.
    script(c, {"mutasi(mode=1)"}, {"asing"},
           "bw bottom mutasi spritebuffer", [&](int side) {
               seed(side);
               setMutate(kInitSpriteBuffer, 1, 1, [](int) {
                   Vec cam{500.0f, -500.0f, 100.0f};
                   std::memcpy(glob(g_side, 0) + 8, &cam,
                               sizeof cam);
                   gAt<float>(g_side, 1, 0) = 1000.0f;
               });
               invokeClaim();
               dumpState();
           });
    script(c, {"mutasi(mode=2)", "InitSpriteBuffer=2 "},
           {"asing"}, "bw bottom reentransi",
           [&](int side) {
               seed(side);
               setMutate(kFlushSpriteBuffer, 1, 2,
                         [](int) { invokeClaim(); });
               invokeClaim();
               dumpState();
           });
}

} // namespace batchworld

DT_TEST(batchworld, bw_streaming_shutdown,
        "_ZN10CStreaming8ShutdownEv") {
    batchworld::runStreamingShutdown(
        c, "_ZN10CStreaming8ShutdownEv");
}
DT_TEST(batchworld, bw_load_marker,
        "_ZN10C3dMarkers10LoadMarkerEPKc") {
    batchworld::runLoadMarker(
        c, "_ZN10C3dMarkers10LoadMarkerEPKc");
}
DT_TEST(batchworld, bw_lounge_add_chair_info,
        "_ZN10Interior_c19Lounge_AddChairInfoEiiP7CEntity") {
    batchworld::runLoungeChair(
        c, "_ZN10Interior_c19Lounge_AddChairInfoEiiP7CEntity");
}
DT_TEST(batchworld, bw_coronas_init, "_ZN8CCoronas4InitEv") {
    batchworld::runCoronasInit(c, "_ZN8CCoronas4InitEv");
}
DT_TEST(batchworld, bw_infrared_store_heat,
        "_ZN12CPostEffects45InfraredVisionStoreAndSetLightsForHeatObjectsEP4CPed") {
    batchworld::runInfraredStore(
        c,
        "_ZN12CPostEffects45InfraredVisionStoreAndSetLightsForHeatObjectsEP4CPed");
}
DT_TEST(batchworld, bw_render_indicator_shadow,
        "_ZN8CShadows21RenderIndicatorShadowEyhP9RwTextureP7CVectorffffs") {
    batchworld::runIndicatorShadow(
        c,
        "_ZN8CShadows21RenderIndicatorShadowEyhP9RwTextureP7CVectorffffs");
}
DT_TEST(batchworld, bw_find_window_sector_list,
        "_ZN6CGlass20FindWindowSectorListER8CPtrListPfPP7CEntityfff") {
    batchworld::runFindWindow(
        c,
        "_ZN6CGlass20FindWindowSectorListER8CPtrListPfPP7CEntityfff");
}
DT_TEST(batchworld, bw_interior_group_remove_ped,
        "_ZN15InteriorGroup_c9RemovePedEP4CPed") {
    batchworld::runRemovePed(
        c, "_ZN15InteriorGroup_c9RemovePedEP4CPed");
}
DT_TEST(batchworld, bw_user_3d_markers_draw,
        "_ZN10C3dMarkers17User3dMarkersDrawEv") {
    batchworld::runUserMarkersDraw(
        c, "_ZN10C3dMarkers17User3dMarkersDrawEv");
}
DT_TEST(batchworld, bw_remove_buildings_not_in_area,
        "_ZN10CStreaming24RemoveBuildingsNotInAreaEi") {
    batchworld::runRemoveBuildings(
        c, "_ZN10CStreaming24RemoveBuildingsNotInAreaEi");
}
DT_TEST(batchworld, bw_store_shadow_for_ped_object,
        "_ZN8CShadows23StoreShadowForPedObjectEP7CEntityffffff") {
    batchworld::runStoreShadowPed(
        c,
        "_ZN8CShadows23StoreShadowForPedObjectEP7CEntityffffff");
}
DT_TEST(batchworld, bw_falling_glass_pane_update,
        "_ZN17CFallingGlassPane6UpdateEv") {
    batchworld::runFallingGlassUpdate(
        c, "_ZN17CFallingGlassPane6UpdateEv");
}
DT_TEST(batchworld, bw_3d_markers_init,
        "_ZN10C3dMarkers4InitEv") {
    batchworld::runMarkersInit(c, "_ZN10C3dMarkers4InitEv");
}
DT_TEST(batchworld, bw_shadows_init, "_ZN8CShadows4InitEv") {
    batchworld::runShadowsInit(c, "_ZN8CShadows4InitEv");
}
DT_TEST(batchworld, bw_direction_arrows_draw,
        "_ZN10C3dMarkers19DirectionArrowsDrawEv") {
    batchworld::runDirectionArrows(
        c, "_ZN10C3dMarkers19DirectionArrowsDrawEv");
}
DT_TEST(batchworld, bw_render_sun_reflection,
        "_ZN8CCoronas19RenderSunReflectionEv") {
    batchworld::runSunReflection(
        c, "_ZN8CCoronas19RenderSunReflectionEv");
}
DT_TEST(batchworld, bw_render_bottom_from_height,
        "_ZN7CClouds22RenderBottomFromHeightEv") {
    batchworld::runRenderBottom(
        c, "_ZN7CClouds22RenderBottomFromHeightEv");
}
