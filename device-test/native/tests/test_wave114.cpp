// Differential A/B wave 114: kantong non-dtor di
// balik blanket-avoid "specialfx" -- CBrightLights::
// RenderOutGeometryBuffer 112 byte 0x6E6FBC +
// CShinyTexts::RenderOutGeometryBuffer 112 byte
// 0x6E7104 = 2 simbol, 224 byte, 2 badan, 2 case.
// HEAD 5b6cfc1 (wave113), verified 12.636/18.265
// (69,18%), cases 15.269.
//
// Audit ulang (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat dihitung per baris, +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.395 baris / 1.371 nama unik /
// 898.856 byte, semuanya `reversed`; sesudah file ini
// 1.393 / 1.369 / 898.632, cases 15.269 -> 15.271.
// Rekonsiliasi: klaim DT_TEST 25.075 literal menutup
// 16.870 baris (12.636 verified + 4.234 reversed
// menunggu lulus perangkat); override bare-name cocok
// persis status ledger (0 mismatch), 27 kunci
// qualified alamat. Per subsystem sisa sebelum file
// ini: Core/Math 244/246.520, RenderWare 232/100.392,
// World/Streaming 212/142.652 (kedua simbol file ini
// dari sini -> 210/142.428), Library/CRT
// 200/163.088, Audio 106/76.420, Platform/Input
// 104/76.380, Game/Other 99/12.728, Entity/Physics
// 36/16.216, Weapons 36/37.112, Models 32/6.980,
// Vehicle 31/9.564, Collision 22/9.672, Tasks 11/184,
// HUD/UI 9/196, Ped 8/336, FX 5/116, Events 5/20,
// Animation 3/280.
//
// Audit kantong non-dtor ala wave92/111: ctor C1/C2
// sisa 16 baris semuanya keluarga hindari (CObject 6,
// EmuShader 4, OALBuffer 4, CProjectile 2); operator
// 0; dtor sisa 113 baris (100x D0 + 13 D1/D2 keluarga
// hindari wave112) + 33 __cxx_global_array_dtor;
// Init/Shutdown/Initialise/Exit/Close <=400 byte ada
// 39 baris, hampir semua gate/keluarga hindari
// (CloseFile + Skidmarks::Shutdown gate dan
// SurfaceInfos_c::Init nested-loader sudah ditolak
// per simbol wave69); callback CB <=300 byte ada 20
// baris (traversal Models/Ped, CarPlate, ShCam,
// FileLoader). Yang gugur penolakannya per simbol:
// kedua RenderOutGeometryBuffer ini ditolak wave69
// hanya dengan label blanket "(specialfx)" pra-infra
// GOT-recorder, padahal badannya bukan gate murni dan
// bukan render hidup: permukaan sentuhnya persis dua
// counter global + dua buffer global + empat sink
// PLT (di bawah), semuanya bisa difabrikasi/diganti
// perekam kedua DSO pola wave37-113.
//
// Bukti badan (TERAMATI disasm libGTASA.so ab39a4ce
// di samptest, alamat+ukuran sama ledger; hash
// terkunci 12527bfd BELUM TERBUKTI untuk rincian slot
// ini + kompilasi NDK clang -O2 TU rev BrightLights.
// cpp/ShinyTexts.cpp, badan rev instruksi-identik
// modulo frame): kedua badan byte-per-byte sama
// urutannya -- TempBufferIndicesStored (0xD206F8,
// GLOB_DAT 0x84AA78) == 0 -> kembali tanpa menyentuh
// apa pun (counter vertex + buffer utuh); selain itu
// LittleTest() (JUMP_SLOT 0x8402F0), lalu
// RwIm3DTransform(TempVertexBuffer 0xCFE6F8 GLOB_DAT
// 0x8515C0, (uint32)TempBufferVerticesStored
// 0xD206FC GLOB_DAT 0x851A20 dibaca SESUDAH
// LittleTest, nullptr, 1) (JUMP_SLOT 0x83D938); hasil
// non-null -> RwIm3DRenderIndexedPrimitive(3,
// TempBufferRenderIndexList 0xD1E6F8 GLOB_DAT
// 0x849E30, TempBufferIndicesStored DIBACA ULANG)
// (JUMP_SLOT 0x844190) lalu RwIm3DEnd() (JUMP_SLOT
// 0x83F6A0); ekor selalu (indices != 0) nol-kan
// vertices lalu indices, apa pun hasil transform.
// Return render/end diabaikan. Counter negatif lolos
// apa adanya (indices -3 diteruskan int32, vertices
// -2 jadi uint32 0xFFFFFFFE di argumen transform).
// Perilaku di seberang sink (isi LittleTest/RwIm3D*
// asli) bukan badan kedua fungsi ini dan tidak
// diklaim; RwIm3D sebagai klaim tetap daftar hindari,
// di sini hanya perekam.
//
// Global per sisi: asli base+vaddr di atas, rev
// rev_TempBufferIndicesStored/rev_TempBufferVertices
// Stored/rev_TempVertexBuffer/rev_TempBufferRender
// IndexList via revNamedFn (definisi storage rev di
// Core/WaterLevel.cpp); counter + potongan awal
// buffer (vertex 0x48, index 0x20) di-seed pola sama,
// disimpan/dipulihkan utuh per case. Setup gagal
// eksplisit bila ekspor rev_ atau slot GOT sink
// hilang di salah satu DSO.
//
// Semantik perekam yang memutasi dinyatakan eksplisit:
// LittleTest mode mutasi menukar kedua counter sebelum
// badan membaca vertices/indices; RwIm3DTransform
// mode mutasi menukar indices (argumen render membaca
// nilai baru) + mengotori buffer; RenderIndexed mode
// mutasi memasang counter baru (ekor badan tetap
// menolkannya) + mengotori index list; RwIm3DEnd mode
// mutasi mengotori vertex buffer. Perekam lain hanya
// mencatat argumen persis (pointer ditag global
// fabrikasi) + return preset. Model-check hadir+absen
// per skrip memastikan no-op bersama tidak lulus
// diam-diam (sink wajib hadir/absen sesuai skrip).
//
// Yang ditolak gelombang ini: CCoronas::RenderOut
// GeometryBufferForReflections 112 0x6C6880 badan
// identik persis TETAPI keluarga Coronas daftar
// hindari wave39-113, tidak diambil; CSpecialFX::
// Render 180 (helper direct-bl CMotionBlurStreaks/
// CBulletTraces/CShinyTexts/C3dMarkers/CCheckpoint
// Render semuanya `reversed` belum verified, jalan
// asli = render hidup) dan Render2DFXs 1716 (CFont
// print + sprite); sisa daftar hindari wave39-113
// utuh (CCheat, NVEvent/AppEventHandler/
// RsEventHandler, RwIm2D/CFont render-print, jpeg,
// deflate/trees, png_image, mpg123, OpenAL/OAL,
// NvAPKInit/Size/Close, RQ draw/texture-target-
// shader/rqInit/SwapBuffers, CdStream/CStreaming,
// EmuRenderTarget/barstate/ImplShader/EmuShader/
// ES2Shader, InteriorShop/BreakObject/clouds/fluff,
// Rs*/skeleton, baintogl/basprigl, RQES2Texture/
// Shader, CGlass/C3dMarkers/CMirrors, im3dpipe,
// callback traversal Clump/Ped/Models, CustomBuilding
// renderer gate, RwRenderState, OpenGLLights,
// CShadowCamera D1/D2, TextureDatabaseRuntime/Entry,
// PlantMgr/PostEffects/WaterLevel, CFileLoader,
// CAEAudioHardware, p2core, MP3Bank, AEStream,
// ColStore/IplStore, Shopping, D0 deleting-dtor,
// CRope/CRopes, CCollision sisa, CAEPedSpeech,
// Interior_c/Group, CPlayerInfo, Fire/Projectile/
// Coronas/InteriorOffice, Main/Entity/Renderer/World,
// Roadsign/MobileMenu, nested Init/Fx Init, loader
// Init_overlay, sisa besar CObject/CCarCtrl/CCamera/
// CCam/CVehicleModelInfo/Models/Vehicle/Audio/Radio,
// LoadPathSplines, CWeapon/CShadows/CPhysical/
// CAEVehicleAudioEntity mahal, CopyObjectsCB,
// CMemoryMgr::InternalRealloc, CGridRef::Init,
// CPad::UpdatePads/Update, TexelToColor8888,
// SecuromStateDisplay, DoGameState,
// AND_SystemInitialize, CAEStreamingChannel,
// CAESoundManager::Service, nvGetSystemCapabilities,
// MenuScreen, CPlayerSkin, CAEStreamThread,
// TextureDatabaseEntry, CPlantColEntEntry, C3dMarker,
// DrawBorderAroundTexture/GetShadowRwTexture,
// StalacAlloc/textureCompare, gate/skeleton kecil
// wave61-113, dtor keluarga hindari sisa 13 baris,
// kantong wave92-113 tuntas per simbol diambil).
// Kandidat berikutnya: CSpecialFX::Shutdown 100 +
// Update 204 (helper direct-bl C3dMarkers::Shutdown/
// CMotionBlurStreaks::Update/CCheckpoints::Update
// sudah verified, jalan asli dinyatakan tidak
// diklaim, sink di bawahnya perekam) atau
// CWeaponEffects::Init 208 (gCrossHair fabrikasi +
// sink CTxdStore/RwTextureRead); jangan paksa bila
// gate.
//
// Klaim file ini: 2 simbol, 2 case, `reversed`,
// dipanggil literal di body case-nya:
//   w114_brightlights_renderoutgeometrybuffer
//     CBrightLights::RenderOutGeometryBuffer 0x6E6FBC
//   w114_shinytexts_renderoutgeometrybuffer
//     CShinyTexts::RenderOutGeometryBuffer 0x6E7104
//
// BELUM TERBUKTI: file ini belum dijalankan di
// perangkat (ADB offline saat ditulis); slot GOT
// sink di DSO terkunci 12527bfd dan di libdtrev.so
// serta ekspor rev_ keempat global TempBuffer*
// belum terverifikasi (setup gagal eksplisit bila
// hilang); verified tidak naik karena file ini
// ditulis. Integrator: regen cases.inc/ledger.inc
// lewat device-test/tools/gen_includes.py; case yang
// lulus menaikkan tepat simbol daftarnya.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace wave114 {

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
template <typename T> T rd(const void* p, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const char*>(p) + off, sizeof v);
    return v;
}
template <typename T> void wr(void* p, size_t off, T v) {
    std::memcpy(static_cast<char*>(p) + off, &v, sizeof v);
}
std::string hex32(uint32_t v) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "%08x", v);
    return buf;
}
std::string hex64(uint64_t v) {
    char buf[24];
    std::snprintf(buf, sizeof buf, "%016llx",
                  (unsigned long long)v);
    return buf;
}
uint64_t fnv(const unsigned char* p, size_t n) {
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; ++i) {
        h ^= p[i];
        h *= 1099511628211ull;
    }
    return h;
}

// Global TempBuffer* per sisi: [0] asli base+vaddr,
// [1] rev revNamedFn. Potongan buffer yang di-seed/
// dibandingkan: vertex 0x48 (2 vertex 0x24), index
// 0x20 (16 uint16); sisa buffer asli tidak disentuh
// badan maupun perekam.
constexpr size_t kVertexSeed = 0x48;
constexpr size_t kIndexSeed = 0x20;
int32_t* g_indices[2] = {nullptr, nullptr};
int32_t* g_vertices[2] = {nullptr, nullptr};
unsigned char* g_vertexBuf[2] = {nullptr, nullptr};
unsigned char* g_indexList[2] = {nullptr, nullptr};
alignas(16) unsigned char g_other[0x40];
int g_side = 0;

int g_counts[4] = {0}; // little, transform, render, end
int g_transformRet = 1; // 0 null, 1 vertexBuf, 2 other
bool g_mutLittle = false;
bool g_mutTransform = false;
bool g_mutRender = false;
bool g_mutEnd = false;

std::string tagPtr(const void* p) {
    if (!p) return "null";
    if (p == g_vertexBuf[g_side]) return "vertexBuf";
    if (p == g_indexList[g_side]) return "indexList";
    if (p == g_other) return "other";
    return "otherPtr";
}

void resetRun() {
    g_out.clear();
    std::memset(g_counts, 0, sizeof g_counts);
}

// ---------------------------------------------------------- recorders
void rec_littleTest() {
    ++g_counts[0];
    out(std::string("LittleTest[sink]()") +
        (g_mutLittle ? ",mut" : ""));
    if (g_mutLittle) {
        *g_indices[g_side] = 9;
        *g_vertices[g_side] = 5;
    }
}
void* rec_im3dTransform(void* vertices, uint32_t count,
                        void* matrix, uint32_t flags) {
    ++g_counts[1];
    void* ret = g_transformRet == 0   ? nullptr
                : g_transformRet == 1 ? (void*)g_vertexBuf[g_side]
                                      : (void*)g_other;
    out("RwIm3DTransform[sink](" + tagPtr(vertices) + "," +
        num((long long)count) + "," + tagPtr(matrix) + "," +
        num((long long)flags) + ")->" + tagPtr(ret) +
        (g_mutTransform ? ",mut" : ""));
    if (g_mutTransform) {
        *g_indices[g_side] = 7;
        g_vertexBuf[g_side][0] = 0xEE;
        g_indexList[g_side][0] = 0xDD;
    }
    return ret;
}
int rec_im3dRenderIndexed(int type, void* indices, int count) {
    ++g_counts[2];
    out("RwIm3DRenderIndexedPrimitive[sink](" + num(type) +
        "," + tagPtr(indices) + "," + num(count) + ")->11" +
        (g_mutRender ? ",mut" : ""));
    if (g_mutRender) {
        *g_indices[g_side] = 13;
        *g_vertices[g_side] = 17;
        g_indexList[g_side][1] = 0xCC;
    }
    return 11;
}
int rec_im3dEnd() {
    ++g_counts[3];
    out(std::string("RwIm3DEnd[sink]()->22") +
        (g_mutEnd ? ",mut" : ""));
    if (g_mutEnd) g_vertexBuf[g_side][1] = 0xBB;
    return 22;
}

// ------------------------------------------------------------- seeding
void seedBase(int side) {
    *g_indices[side] = 6;
    *g_vertices[side] = 4;
    for (size_t i = 0; i < kVertexSeed; ++i)
        g_vertexBuf[side][i] = (unsigned char)(0x40 + (i & 0x3F));
    for (size_t i = 0; i < kIndexSeed; ++i)
        g_indexList[side][i] = (unsigned char)(0x80 + (i & 0x1F));
    std::memset(g_other, 0x5A, sizeof g_other);
    g_transformRet = 1;
    g_mutLittle = false;
    g_mutTransform = false;
    g_mutRender = false;
    g_mutEnd = false;
}
void dumpState() {
    out("indices=" + num(*g_indices[g_side]) +
        " vertices=" + num(*g_vertices[g_side]) +
        " vertexHash=" +
        hex64(fnv(g_vertexBuf[g_side], kVertexSeed)) +
        " indexHash=" +
        hex64(fnv(g_indexList[g_side], kIndexSeed)) +
        " counts little=" + num(g_counts[0]) +
        " transform=" + num(g_counts[1]) +
        " render=" + num(g_counts[2]) +
        " end=" + num(g_counts[3]));
}

// ------------------------------------------------------------ GOT patch
std::vector<void**> findGotSlots(void* fnPtr, const char* name) {
    std::vector<void**> slots;
    Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info) || !info.dli_fbase)
        return slots;
    uintptr_t base = reinterpret_cast<uintptr_t>(info.dli_fbase);
    const auto* eh = reinterpret_cast<const Elf64_Ehdr*>(base);
    if (std::memcmp(eh->e_ident, ELFMAG, SELFMAG) != 0) return slots;
    const Elf64_Dyn* dyn = nullptr;
    for (int i = 0; i < eh->e_phnum; ++i) {
        const auto* ph = reinterpret_cast<const Elf64_Phdr*>(
            base + eh->e_phoff + i * eh->e_phentsize);
        if (ph->p_type == PT_DYNAMIC)
            dyn = reinterpret_cast<const Elf64_Dyn*>(base + ph->p_vaddr);
    }
    if (!dyn) return slots;
    uintptr_t ranges[2] = {0, 0};
    size_t sizes[2] = {0, 0};
    uintptr_t symtab = 0, strtab = 0;
    for (const Elf64_Dyn* d = dyn; d->d_tag != DT_NULL; ++d) {
        if (d->d_tag == DT_JMPREL) ranges[0] = base + d->d_un.d_ptr;
        if (d->d_tag == DT_PLTRELSZ) sizes[0] = d->d_un.d_val;
        if (d->d_tag == DT_RELA) ranges[1] = base + d->d_un.d_ptr;
        if (d->d_tag == DT_RELASZ) sizes[1] = d->d_un.d_val;
        if (d->d_tag == DT_SYMTAB) symtab = base + d->d_un.d_ptr;
        if (d->d_tag == DT_STRTAB) strtab = base + d->d_un.d_ptr;
    }
    if (!symtab || !strtab) return slots;
    for (int r = 0; r < 2; ++r) {
        if (!ranges[r]) continue;
        for (size_t off = 0; off + sizeof(Elf64_Rela) <= sizes[r];
             off += sizeof(Elf64_Rela)) {
            const auto* rel =
                reinterpret_cast<const Elf64_Rela*>(ranges[r] + off);
            unsigned sym = ELF64_R_SYM(rel->r_info);
            if (!sym) continue;
            const auto* s = reinterpret_cast<const Elf64_Sym*>(
                symtab + sym * sizeof(Elf64_Sym));
            const char* symName =
                reinterpret_cast<const char*>(strtab + s->st_name);
            if (std::strcmp(symName, name) == 0)
                slots.push_back(
                    reinterpret_cast<void**>(base + rel->r_offset));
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
    // Global TempBuffer* disimpan/dipulihkan utuh
    // (counter + potongan buffer yang di-seed).
    int32_t savedIndices[2] = {0, 0};
    int32_t savedVertices[2] = {0, 0};
    unsigned char savedVertex[2][kVertexSeed];
    unsigned char savedIndex[2][kIndexSeed];
    bool saved = false;
    ~Sides() {
        for (auto& p : patches) p.restore();
        if (saved) {
            for (int i = 0; i < 2; ++i) {
                *g_indices[i] = savedIndices[i];
                *g_vertices[i] = savedVertices[i];
                std::memcpy(g_vertexBuf[i], savedVertex[i],
                            kVertexSeed);
                std::memcpy(g_indexList[i], savedIndex[i],
                            kIndexSeed);
            }
        }
    }
};

struct Sink {
    const char* name;
    void* fn;
};
const Sink kSinks[] = {
    {"_Z10LittleTestv",
     reinterpret_cast<void*>(&rec_littleTest)},
    {"_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj",
     reinterpret_cast<void*>(&rec_im3dTransform)},
    {"_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti",
     reinterpret_cast<void*>(&rec_im3dRenderIndexed)},
    {"_Z9RwIm3DEndv", reinterpret_cast<void*>(&rec_im3dEnd)},
};

bool setup(dt::Ctx& c, Sides& s, const char* claim, void* fn[2]) {
    fn[0] = c.origFn(claim);
    fn[1] = c.revFn(claim);
    if (!fn[0] || !fn[1]) {
        c.check(false, claim);
        return false;
    }
    uintptr_t base = dsoBase(fn[0]);
    c.check(base != 0, "w114 base DSO asli");
    if (!base) return false;
    g_indices[0] =
        reinterpret_cast<int32_t*>(base + 0xD206F8);
    g_vertices[0] =
        reinterpret_cast<int32_t*>(base + 0xD206FC);
    g_vertexBuf[0] =
        reinterpret_cast<unsigned char*>(base + 0xCFE6F8);
    g_indexList[0] =
        reinterpret_cast<unsigned char*>(base + 0xD1E6F8);
    g_indices[1] = static_cast<int32_t*>(
        c.revNamedFn("rev_TempBufferIndicesStored"));
    g_vertices[1] = static_cast<int32_t*>(
        c.revNamedFn("rev_TempBufferVerticesStored"));
    g_vertexBuf[1] = static_cast<unsigned char*>(
        c.revNamedFn("rev_TempVertexBuffer"));
    g_indexList[1] = static_cast<unsigned char*>(
        c.revNamedFn("rev_TempBufferRenderIndexList"));
    bool ok = g_indices[1] && g_vertices[1] &&
              g_vertexBuf[1] && g_indexList[1];
    c.check(ok, "w114 global rev TempBuffer*");
    if (!ok) return false;
    for (int i = 0; i < 2; ++i) {
        s.savedIndices[i] = *g_indices[i];
        s.savedVertices[i] = *g_vertices[i];
        std::memcpy(s.savedVertex[i], g_vertexBuf[i],
                    kVertexSeed);
        std::memcpy(s.savedIndex[i], g_indexList[i],
                    kIndexSeed);
    }
    s.saved = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        for (void** slot : findGotSlots(fn[side], name.c_str())) {
            found = true;
            bool dup = false;
            for (auto& p : s.patches)
                if (p.slot == slot) dup = true;
            if (dup) continue;
            s.patches.emplace_back();
            if (!s.patches.back().apply(slot, value)) ok = false;
        }
    };
    for (int side = 0; side < 2; ++side) {
        for (const Sink& sink : kSinks) {
            bool found = false;
            if (side)
                patchSlots(side, std::string("rev_") + sink.name,
                           sink.fn, found);
            patchSlots(side, sink.name, sink.fn, found);
            c.check(found,
                    (std::string("w114 slot GOT ") +
                     (side ? "rev " : "orig ") + sink.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w114 GOT patch sink RenderOutGeometryBuffer");
    return ok;
}

template <typename Fn>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const std::vector<std::string>& absent, const char* what,
            Fn&& fn) {
    std::vector<std::string> logs[2];
    for (int side = 0; side < 2; ++side) {
        g_side = side;
        resetRun();
        seedBase(side);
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
    for (const std::string& line : logs[0]) joined += line + "\n";
    for (const std::string& w : want) {
        if (joined.find(w) == std::string::npos) {
            c.check(false,
                    (std::string(what) + " model hilang: " + w).c_str());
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

// Skrip bersama kedua badan (urutan instruksi identik
// TERAMATI); label membedakan case di log.
void runScripts(dt::Ctx& c, void* fn[2], const char* label) {
    using Fn = void (*)();
    auto call = [&](int side) {
        out(std::string("call ") + label +
            "::RenderOutGeometryBuffer()");
        reinterpret_cast<Fn>(fn[side])();
        dumpState();
    };
    auto resetCounts = [&]() {
        std::memset(g_counts, 0, sizeof g_counts);
    };

    // indices 0: kembali tanpa sink, vertices + buffer
    // utuh (gate-nya counter index, bukan vertex).
    script(c,
           {"indices=0 vertices=7",
            "counts little=0 transform=0 render=0 end=0"},
           {"LittleTest[sink]", "RwIm3DTransform[sink]",
            "RwIm3DRenderIndexedPrimitive[sink]",
            "RwIm3DEnd[sink]"},
           "w114 indices nol tanpa sink",
           [&](int side) {
               *g_indices[side] = 0;
               *g_vertices[side] = 7;
               call(side);
           });
    // Jalur penuh: LittleTest -> transform(vertexBuf,4,
    // null,1) -> render(3,indexList,6) -> end, counter
    // dinolkan. Transform mengembalikan pointer lain
    // (bukan vertexBuf) tetap jalur sukses (cbz saja).
    script(c,
           {"LittleTest[sink]()",
            "RwIm3DTransform[sink](vertexBuf,4,null,1)"
            "->vertexBuf",
            "RwIm3DRenderIndexedPrimitive[sink](3,indexList,6)"
            "->11",
            "RwIm3DEnd[sink]()->22",
            "indices=0 vertices=0",
            "counts little=1 transform=1 render=1 end=1",
            "RwIm3DTransform[sink](vertexBuf,4,null,1)"
            "->other"},
           {},
           "w114 flush penuh dan return transform lain",
           [&](int side) {
               call(side);
               resetCounts();
               seedBase(side);
               g_transformRet = 2;
               call(side);
           });
    // Transform gagal: tanpa render/end, counter tetap
    // dinolkan ekor badan.
    script(c,
           {"RwIm3DTransform[sink](vertexBuf,4,null,1)->null",
            "indices=0 vertices=0",
            "counts little=1 transform=1 render=0 end=0"},
           {"RwIm3DRenderIndexedPrimitive[sink]",
            "RwIm3DEnd[sink]"},
           "w114 transform gagal counter tetap nol",
           [&](int side) {
               g_transformRet = 0;
               call(side);
           });
    // Counter negatif/nol vertex lolos apa adanya:
    // vertices -2 jadi uint32 di transform, indices -3
    // int32 di render; vertices 0 tetap flush.
    script(c,
           {"RwIm3DTransform[sink](vertexBuf,4294967294,null,1)",
            "RwIm3DRenderIndexedPrimitive[sink](3,indexList,-3)",
            "RwIm3DTransform[sink](vertexBuf,0,null,1)",
            "RwIm3DRenderIndexedPrimitive[sink](3,indexList,6)",
            "indices=0 vertices=0"},
           {},
           "w114 counter negatif dan vertex nol",
           [&](int side) {
               *g_indices[side] = -3;
               *g_vertices[side] = -2;
               call(side);
               resetCounts();
               seedBase(side);
               *g_vertices[side] = 0;
               call(side);
           });
    // Mutasi LittleTest: counter ditukar sebelum badan
    // membaca vertices (transform) dan indices
    // (render); mutasi transform: indices ditukar
    // sebelum render membacanya ulang + buffer kotor.
    script(c,
           {"LittleTest[sink](),mut",
            "RwIm3DTransform[sink](vertexBuf,5,null,1)",
            "RwIm3DRenderIndexedPrimitive[sink](3,indexList,9)",
            "RwIm3DTransform[sink](vertexBuf,4,null,1)"
            "->vertexBuf,mut",
            "RwIm3DRenderIndexedPrimitive[sink](3,indexList,7)",
            "indices=0 vertices=0"},
           {},
           "w114 mutasi LittleTest dan transform",
           [&](int side) {
               g_mutLittle = true;
               call(side);
               resetCounts();
               seedBase(side);
               g_mutTransform = true;
               call(side);
           });
    // Mutasi render/end: counter baru dari render tetap
    // dinolkan ekor; buffer kotor dari render/end
    // terlihat di hash state.
    script(c,
           {"RwIm3DRenderIndexedPrimitive[sink](3,indexList,6)"
            "->11,mut",
            "RwIm3DEnd[sink]()->22,mut",
            "indices=0 vertices=0",
            "counts little=1 transform=1 render=1 end=1"},
           {},
           "w114 mutasi render dan end",
           [&](int side) {
               g_mutRender = true;
               g_mutEnd = true;
               call(side);
           });
}

} // namespace wave114

// ------------------------------------------------------------- cases
DT_TEST(wave114, w114_brightlights_renderoutgeometrybuffer,
        "_ZN13CBrightLights23RenderOutGeometryBufferEv") {
    using namespace wave114;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides,
               "_ZN13CBrightLights23RenderOutGeometryBufferEv",
               fn))
        return;
    runScripts(c, fn, "CBrightLights");
}

DT_TEST(wave114, w114_shinytexts_renderoutgeometrybuffer,
        "_ZN11CShinyTexts23RenderOutGeometryBufferEv") {
    using namespace wave114;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides,
               "_ZN11CShinyTexts23RenderOutGeometryBufferEv",
               fn))
        return;
    runScripts(c, fn, "CShinyTexts");
}
