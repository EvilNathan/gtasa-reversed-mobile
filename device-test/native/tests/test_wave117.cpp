// Differential A/B wave 117: kantong non-dtor di
// balik blanket-avoid "(im3d)" wave68/69 --
// CLines::RenderLineNoClipping 116 byte 0x6D2A10 =
// 1 simbol, 116 byte, 1 badan, 1 case. Sink PLT
// perekam GOT kedua DSO, global v fabrikasi per
// sisi. HEAD 199be49 (wave116), verified
// 12.636/18.265 (69,18%), cases 15.274.
//
// Audit ulang (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat dihitung per baris, +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.390 baris / 1.366 nama unik /
// 898.120 byte, semuanya `reversed`; sesudah file ini
// 1.389 / 1.365 / 898.004, cases 15.274 -> 15.275.
// Rekonsiliasi: klaim DT_TEST 25.080 literal menutup
// 16.875 baris (12.636 verified + 4.239 reversed
// menunggu lulus perangkat); sesudah file ini 16.876
// (12.636 + 4.240). Per subsystem sisa sebelum file
// ini: Core/Math 244/246.520, RenderWare 232/100.392,
// World/Streaming 208/142.124 (simbol file ini dari
// sini -> 207/142.008), Library/CRT 200/163.088,
// Audio 106/76.420, Platform/Input 104/76.380,
// Game/Other 99/12.728, Entity/Physics 36/16.216,
// Weapons 35/36.904, Models 32/6.980, Vehicle
// 31/9.564, Collision 22/9.672, Tasks 11/184, HUD/UI
// 9/196, Ped 8/336, FX 5/116, Events 5/20, Animation
// 3/280. Kantong wave92-116 tuntas per simbol diambil.
//
// Audit kantong ala wave92/111/114: ctor C1/C2 sisa
// 16 baris semuanya keluarga hindari; operator 0;
// dtor sisa 113 baris (100x D0 + 13 D1/D2 keluarga
// hindari) + 33 __cxx_global_array_dtor;
// Init/Shutdown/Initialise/Exit/Close <=400 byte ada
// 25 baris, hampir semua gate/keluarga hindari
// (CSkidmarks::Shutdown 40 + SurfaceInfos_c::Init 64
// sudah ditolak per simbol wave69/114, Fx_c::Init 100
// nested loader file, CTempColModels::Shutdown 332
// keluarga ColStore/CCollision + loop 32 sink tanpa
// cabang sendiri); callback CB <=300 byte ada 20
// baris (traversal Models/Ped, CarPlate, ShCam,
// FileLoader, CopyObjectsCB). Singleton TU lain yang
// dinilai per simbol gelombang ini: CUserDisplay::
// Process 160 orkestrasi murni 3 direct-bl tanpa
// state sendiri, GetModelFromName 20 gate Models,
// RemoveRefsForAtomic 16 traversal specialfx,
// CAEPoliceScannerAudioEntity::LoadSlots 296 jujur
// (state machine slot) tetapi sink-nya keluarga
// AEAudioHardware daftar hindari + lebih mahal,
// CAEPedAudioEntity::HandleSwimWake 324 audio mahal.
// Yang gugur penolakannya per simbol:
// RenderLineNoClipping ditolak wave68/69 hanya dengan
// label blanket "(im3d)" pra-penilaian per simbol,
// padahal dua saudaranya di TU yang sama sudah
// diklaim dengan sink yang sama persis
// (CLines::ImmediateLine2D wave74,
// CLines::RenderLineWithClipping wave77) dan pola
// LittleTest+RwIm3DTransform+render+End yang sama
// diklaim wave114; badannya bukan gate murni dan
// bukan render hidup: ia menulis state sendiri
// (byteswap warna + posisi kedua vertex global v)
// sebelum sink, dan normal/uv basi adalah quirk
// teramati yang dibuktikan skrip di bawah.
//
// Bukti badan (TERAMATI disasm libGTASA.so ab39a4ce
// di samptest, alamat+ukuran sama ledger; hash
// terkunci 12527bfd BELUM TERBUKTI untuk rincian slot
// ini + kompilasi NDK clang -O2 TU rev Lines.cpp,
// badan rev instruksi-identik modulo frame):
// - v (0xCE3E68, GLOB_DAT 0x84C618) 2 vertex stride
//   0x24: rev colour1 -> +0x18, rev colour2 -> +0x3C
//   (instruksi rev w,w), pos s0..s2 -> +0x00..0x0B,
//   s3..s5 -> +0x24..0x2F; normal +0x0C..0x17 /
//   +0x30..0x3B dan uv +0x1C..0x23 / +0x40..0x47
//   TIDAK disentuh (basi apa adanya). Float diteruskan
//   bitwise (termasuk -0.0/inf/denormal).
// - LittleTest() (JUMP_SLOT 0x8402F0) sesudah semua
//   tulisan vertex; lalu RwIm3DTransform(v, 2,
//   nullptr, 0) (JUMP_SLOT 0x83D938); hasil null ->
//   kembali tanpa sink lain, state tetap tertulis.
// - Hasil non-null apa pun (bukan hanya v) ->
//   RwIm3DRenderLine(0, 1) (JUMP_SLOT 0x83F9B8), lalu
//   ekor tail-call RwIm3DEnd() (JUMP_SLOT 0x83F6A0).
//   Return render/end diabaikan.
// Perilaku di seberang sink (isi LittleTest/RwIm3D*
// asli) bukan badan fungsi ini dan tidak diklaim;
// im3dpipe sebagai klaim tetap daftar hindari, di
// sini hanya perekam.
//
// Global per sisi: asli base+0xCE3E68, rev rev_v via
// revNamedFn; seluruh 0x48 byte di-seed pola sama dan
// disimpan/dipulihkan utuh per case. Setup gagal
// eksplisit bila ekspor rev_v atau slot GOT sink
// hilang di salah satu DSO.
//
// Semantik perekam yang memutasi dinyatakan eksplisit:
// LittleTest mode mutasi mengotori colour0 + pos1.x
// sesudah tulisan badan (mutasi bertahan di state
// akhir, membuktikan urutan tulis -> LittleTest);
// RwIm3DTransform mode mutasi mengotori uv1 + colour1;
// RwIm3DRenderLine mode mutasi mengotori normal0;
// RwIm3DEnd mode mutasi mengotori pos0.z. Perekam
// lain hanya mencatat argumen persis (pointer ditag
// global fabrikasi) + return preset. Model-check
// hadir+absen per skrip memastikan no-op bersama
// tidak lulus diam-diam (sink wajib hadir/absen
// sesuai skrip, warna byteswap + pos + lane basi
// wajib persis).
//
// Yang ditolak gelombang ini: CUserDisplay::Process,
// CTempColModels::Shutdown, CAEPoliceScannerAudio
// Entity::LoadSlots + CAEPedAudioEntity::
// HandleSwimWake (audio mahal/keluarga hindari,
// kandidat berikut hanya bila sink-nya dinilai ulang
// per simbol), CSkidmarks::Shutdown +
// SurfaceInfos_c::Init (ditolak wave69/114), Fx_c::
// Init (nested loader), GetModelFromName,
// RemoveRefsForAtomic; sisa daftar hindari wave39-116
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
// StalacAlloc/textureCompare, CSpecialFX::Render/
// Render2DFXs, CCoronas reflections, gate/skeleton/
// orkestrasi murni, dtor/ctor keluarga hindari,
// kantong wave92-116 tuntas per simbol diambil).
// Kandidat berikutnya: audit kantong berikutnya dari
// sisa 1.389 ala wave92/111/114, atau
// CAEPoliceScannerAudioEntity::LoadSlots 296 bila
// sink AEAudioHardware-nya dinilai ulang per simbol;
// jangan paksa bila gate/orkestrasi murni.
//
// Klaim file ini: 1 simbol, 1 case, `reversed`,
// dipanggil literal di body case-nya:
//   w117_lines_renderlinenoclipping
//     CLines::RenderLineNoClipping 0x6D2A10
//
// BELUM TERBUKTI: file ini belum dijalankan di
// perangkat (ADB offline saat ditulis); slot GOT
// sink di DSO terkunci 12527bfd dan di libdtrev.so
// serta ekspor rev_v belum terverifikasi (setup gagal
// eksplisit bila hilang); verified tidak naik karena
// file ini ditulis. Integrator: regen
// cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py; case yang lulus
// menaikkan tepat simbol daftarnya.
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

namespace wave117 {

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
float f32bits(uint32_t v) {
    float f;
    std::memcpy(&f, &v, sizeof f);
    return f;
}

// Global v per sisi: [0] asli base+vaddr, [1] rev
// rev_v. Seluruh 0x48 byte (2 vertex stride 0x24)
// di-seed/dibandingkan.
constexpr size_t kVertexBytes = 0x48;
unsigned char* g_v[2] = {nullptr, nullptr};
alignas(16) static unsigned char g_other[0x40];
int g_side = 0;

int g_counts[4] = {0}; // little, transform, render, end
int g_transformRet = 1; // 0 null, 1 v, 2 other
bool g_mutLittle = false;
bool g_mutTransform = false;
bool g_mutRender = false;
bool g_mutEnd = false;

std::string tagPtr(const void* p) {
    if (!p) return "null";
    if (p == g_v[g_side]) return "v";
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
        wr<uint32_t>(g_v[g_side], 0x18, 0xDEADBEEFu);
        wr<uint32_t>(g_v[g_side], 0x24, 0x3F800000u);
    }
}
void* rec_im3dTransform(void* vertices, uint32_t count,
                        void* matrix, uint32_t flags) {
    ++g_counts[1];
    void* ret = g_transformRet == 0   ? nullptr
                : g_transformRet == 1 ? (void*)g_v[g_side]
                                      : (void*)g_other;
    out("RwIm3DTransform[sink](" + tagPtr(vertices) + "," +
        num((long long)count) + "," + tagPtr(matrix) + "," +
        num((long long)flags) + ")->" + tagPtr(ret) +
        (g_mutTransform ? ",mut" : ""));
    if (g_mutTransform) {
        g_v[g_side][0x40] = 0xEE;
        wr<uint32_t>(g_v[g_side], 0x3C, 0x01020304u);
    }
    return ret;
}
int rec_im3dRenderLine(int vert1, int vert2) {
    ++g_counts[2];
    out("RwIm3DRenderLine[sink](" + num(vert1) + "," +
        num(vert2) + ")->11" + (g_mutRender ? ",mut" : ""));
    if (g_mutRender) g_v[g_side][0x0C] = 0xDD;
    return 11;
}
int rec_im3dEnd() {
    ++g_counts[3];
    out(std::string("RwIm3DEnd[sink]()->22") +
        (g_mutEnd ? ",mut" : ""));
    if (g_mutEnd) wr<uint32_t>(g_v[g_side], 0x08, 0x40000000u);
    return 22;
}

// ------------------------------------------------------------- seeding
void seedBase(int side) {
    for (size_t i = 0; i < kVertexBytes; ++i)
        g_v[side][i] = (unsigned char)(0x30 + i);
    std::memset(g_other, 0x5A, sizeof g_other);
    g_transformRet = 1;
    g_mutLittle = false;
    g_mutTransform = false;
    g_mutRender = false;
    g_mutEnd = false;
}
std::string staleHex() {
    // Lane yang tidak boleh disentuh badan: normal0
    // +0x0C..0x17, uv0 +0x1C..0x23, normal1
    // +0x30..0x3B, uv1 +0x40..0x47.
    static const size_t kRanges[4][2] = {
        {0x0C, 0x18}, {0x1C, 0x24}, {0x30, 0x3C}, {0x40, 0x48}};
    std::string s;
    char buf[4];
    for (const auto& r : kRanges)
        for (size_t i = r[0]; i < r[1]; ++i) {
            std::snprintf(buf, sizeof buf, "%02x", g_v[g_side][i]);
            s += buf;
        }
    return s;
}
void dumpState() {
    out("pos0=" + hex32(rd<uint32_t>(g_v[g_side], 0x00)) +
        "," + hex32(rd<uint32_t>(g_v[g_side], 0x04)) + "," +
        hex32(rd<uint32_t>(g_v[g_side], 0x08)) +
        " col0=" + hex32(rd<uint32_t>(g_v[g_side], 0x18)) +
        " pos1=" + hex32(rd<uint32_t>(g_v[g_side], 0x24)) +
        "," + hex32(rd<uint32_t>(g_v[g_side], 0x28)) + "," +
        hex32(rd<uint32_t>(g_v[g_side], 0x2C)) +
        " col1=" + hex32(rd<uint32_t>(g_v[g_side], 0x3C)) +
        " stale=" + staleHex() +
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
    unsigned char savedV[2][kVertexBytes];
    bool saved = false;
    ~Sides() {
        for (auto& p : patches) p.restore();
        if (saved)
            for (int i = 0; i < 2; ++i)
                std::memcpy(g_v[i], savedV[i], kVertexBytes);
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
    {"_Z16RwIm3DRenderLineii",
     reinterpret_cast<void*>(&rec_im3dRenderLine)},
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
    c.check(base != 0, "w117 base DSO asli");
    if (!base) return false;
    g_v[0] = reinterpret_cast<unsigned char*>(base + 0xCE3E68);
    g_v[1] = static_cast<unsigned char*>(c.revNamedFn("rev_v"));
    bool ok = g_v[1] != nullptr;
    c.check(ok, "w117 global rev rev_v");
    if (!ok) return false;
    for (int i = 0; i < 2; ++i)
        std::memcpy(s.savedV[i], g_v[i], kVertexBytes);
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
                    (std::string("w117 slot GOT ") +
                     (side ? "rev " : "orig ") + sink.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w117 GOT patch sink RenderLineNoClipping");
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

void runScripts(dt::Ctx& c, void* fn[2]) {
    using Fn = void (*)(float, float, float, float, float, float,
                        uint32_t, uint32_t);
    auto call = [&](int side, float x1, float y1, float z1, float x2,
                    float y2, float z2, uint32_t colour1,
                    uint32_t colour2) {
        out("call CLines::RenderLineNoClipping()");
        reinterpret_cast<Fn>(fn[side])(x1, y1, z1, x2, y2, z2,
                                       colour1, colour2);
        dumpState();
    };
    auto resetCounts = [&]() {
        std::memset(g_counts, 0, sizeof g_counts);
    };
    // Lane basi pola seed 0x30+i: normal0+uv0+normal1+
    // uv1 persis seperti di-seed bila badan tidak
    // menyentuhnya.
    const std::string kStale =
        "stale=3c3d3e3f4041424344454647"
        "4c4d4e4f50515253"
        "606162636465666768696a6b"
        "7071727374757677";

    // Jalur penuh: warna byteswap, pos bitwise, lane
    // basi utuh, LittleTest -> transform(v,2,null,0)
    // -> render(0,1) -> end. Transform mengembalikan
    // pointer lain tetap jalur sukses (cbz saja), dan
    // panggilan kedua menimpa state panggilan pertama.
    script(c,
           {"LittleTest[sink]()",
            "RwIm3DTransform[sink](v,2,null,0)->v",
            "RwIm3DRenderLine[sink](0,1)->11",
            "RwIm3DEnd[sink]()->22",
            "pos0=3fc00000,c0100000,3e000000 col0=44332211 "
            "pos1=80000000,7f800000,00000001 col1=d0c0b0a0",
            kStale,
            "counts little=1 transform=1 render=1 end=1",
            "RwIm3DTransform[sink](v,2,null,0)->other",
            "col0=ffffffff", "col1=00000000"},
           {},
           "w117 jalur penuh byteswap dan return lain",
           [&](int side) {
               call(side, 1.5f, -2.25f, 0.125f, f32bits(0x80000000u),
                    f32bits(0x7F800000u), f32bits(0x00000001u),
                    0x11223344u, 0xA0B0C0D0u);
               resetCounts();
               g_transformRet = 2;
               call(side, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                    0xFFFFFFFFu, 0x00000000u);
           });
    // Transform gagal: tanpa render/end, tetapi
    // tulisan vertex badan tetap ada.
    script(c,
           {"RwIm3DTransform[sink](v,2,null,0)->null",
            "col0=44332211", "col1=d0c0b0a0", kStale,
            "counts little=1 transform=1 render=0 end=0"},
           {"RwIm3DRenderLine[sink]", "RwIm3DEnd[sink]"},
           "w117 transform gagal state tetap tertulis",
           [&](int side) {
               g_transformRet = 0;
               call(side, 1.5f, -2.25f, 0.125f, 4.0f, 5.0f, 6.0f,
                    0x11223344u, 0xA0B0C0D0u);
           });
    // Mutasi LittleTest/transform: tulisan badan sudah
    // lewat sebelum LittleTest (mutasi bertahan), lane
    // basi yang dikotori transform terlihat di state.
    script(c,
           {"LittleTest[sink](),mut",
            "RwIm3DTransform[sink](v,2,null,0)->v,mut",
            "col0=deadbeef", "pos1=3f800000", "col1=01020304",
            "counts little=1 transform=1 render=1 end=1"},
           {},
           "w117 mutasi LittleTest dan transform",
           [&](int side) {
               g_mutLittle = true;
               g_mutTransform = true;
               call(side, 1.5f, -2.25f, 0.125f, 4.0f, 5.0f, 6.0f,
                    0x11223344u, 0xA0B0C0D0u);
           });
    // Mutasi render/end: normal0 + pos0.z dikotori
    // sesudah badan selesai menulis, terlihat di
    // state akhir; urutan render sebelum end.
    script(c,
           {"RwIm3DRenderLine[sink](0,1)->11,mut",
            "RwIm3DEnd[sink]()->22,mut",
            "pos0=3fc00000,c0100000,40000000",
            "stale=dd3d3e3f4041424344454647",
            "counts little=1 transform=1 render=1 end=1"},
           {},
           "w117 mutasi render dan end",
           [&](int side) {
               g_mutRender = true;
               g_mutEnd = true;
               call(side, 1.5f, -2.25f, 0.125f, 4.0f, 5.0f, 6.0f,
                    0x11223344u, 0xA0B0C0D0u);
           });
}

} // namespace wave117

// ------------------------------------------------------------- cases
DT_TEST(wave117, w117_lines_renderlinenoclipping,
        "_ZN6CLines20RenderLineNoClippingEffffffjj") {
    using namespace wave117;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides,
               "_ZN6CLines20RenderLineNoClippingEffffffjj", fn))
        return;
    runScripts(c, fn);
}
