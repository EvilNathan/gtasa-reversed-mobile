// Differential A/B wave 142: audit ulang sisa
// sesudah wave141 menilai ulang kandidat bernama
// wave141 dan jujur -- C3dMarkers::Update (128,
// TU source/game/Renderer/3dMarkers.cpp) = 1
// simbol, 128 byte, 1 badan, 1 case. HEAD
// cfea88e (wave141), verified 12.636/18.265
// (69,18%), cases 15.323.
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis):
// sisa belum-terklaim 1.341 baris / 1.317 nama
// unik / 891.412 byte, semuanya `reversed`;
// sesudah file ini 1.340 / 1.316 / 891.284,
// cases 15.323 -> 15.324. Rekonsiliasi: klaim
// DT_TEST menutup 16.924 baris (12.636 verified
// + 4.288 reversed menunggu lulus perangkat);
// sesudah file ini 16.925 (12.636 + 4.289).
// World/Streaming 195 -> 194. Case tak-terlihat
// regex (string-concatenation tanpa koma, temuan
// wave139) diperiksa ulang: hanya 4 case
// (jpeg_huffman_dct_helpers, wanted_crimes,
// generic_matrix_blend, w77_nv_texture);
// simbolnya yang masih belum terklaim regex
// hanya jpeg_fdct_float 444,
// jpeg_make_c_derived_tbl 644, dan
// NvCreateTextureFromHHDDSImage 432 -- tidak ada
// yang diklaim gelombang ini, dan simbol di
// bawah tidak ada di case tak-terlihat mana pun.
// Simbol tepat 1 baris ledger.
//
// Kenapa jujur, bukan gate/orkestrasi murni atau
// keluarga hindari: dipanggil literal langsung
// dan seluruh badan teramati persis di sink
// perekam GOT kedua DSO + fabrikasi global
// in-place per sisi (m_aMarkerArray[32] stride
// 0xB8 = 5.888 byte, m_angleDiamond,
// CTimer::ms_fTimeStep; disimpan/dipulihkan
// utuh sesudah case). Bukan traversal
// C3dMarkers lain (Place*/Render/Init/Shutdown
// tidak diklaim) dan bukan CSpecialFX::Update
// (loop yang sama di-inline di sana, wave116;
// di sini simbolnya sendiri). Badan:
// m_angleDiamond = fmadd(ms_fTimeStep, 5.0f,
// m_angleDiamond) satu instruksi fused (bukan
// mul+add terpisah, dibuktikan bit persis di
// skrip campuran), lalu 32 marker berurutan:
// m_bIsUsed+0x62 nol = lewati (m_bIsActive+0x63
// tidak disentuh); nonzero (termasuk 2/255) ->
// CMatrix::UpdateRW(marker+0) ->
// RwFrameUpdateObjects([[marker+0x50]+8]) dengan
// m_pRwObject dimuat ULANG sesudah UpdateRW ->
// m_bIsActive=1 sesudah sink frame. Tanpa cek
// null m_pRwObject (quirk: crash marker used
// ber-obj null, tidak diskrip); frame
// null/sentinel diteruskan apa adanya. Isi
// seberang sink (UpdateRW/frame-update RW
// sungguhan) tidak diklaim.
//
// Bukti badan (TERAMATI disasm/dynsym/relokasi
// libGTASA.so ab39a4ce di samptest, alamat+
// ukuran sama ledger; hash terkunci 12527bfd
// BELUM TERBUKTI untuk rincian slot ini +
// kompilasi NDK clang -O2/-O3 -fPIC TU rev
// 3dMarkers.cpp: Update 136 byte, badan
// setara): orig 0x6E504C: GOT ms_fTimeStep
// (GLOB_DAT 0x84CE50 -> 0xBDC580),
// m_angleDiamond (0x84C390 -> 0xCFD268),
// m_aMarkerArray (0x8513D0 -> 0xCFBB60) dimuat
// sekali sebelum loop; ldr s0 step, ldr s1
// angle, fmadd s0,s0,#5.0,s1, str angle; loop
// 32: ldrb used+0x62 cbz lewati; x0=marker bl
// PLT CMatrix::UpdateRW (JUMP_SLOT 0x844648);
// ldr x8,[marker,#0x50] sesudah sink; ldr
// x0,[x8,#8]; bl PLT RwFrameUpdateObjects
// (0x842078); strb 1 [marker,#0x63]; marker +=
// 0xB8. Rev sama persis modulo prolog dan
// penghitung loop berbasis byte (0x1700 turun
// 0xB8 vs orig hitung 32) -- urutan load/store/
// sink identik, fmadd sama. Tanpa divergensi
// terbukti, tanpa fix source.
// Sink GOT diganti perekam kedua DSO (rev dicoba
// nama rev_ + nama polos, semua slot bernama itu
// dipatch dan dipulihkan sesudah case, kode lain
// pemakai slot tidak jalan selama case; setup
// gagal eksplisit bila slot/global rev hilang
// atau fn orig bukan base+alamat ledger persis).
// Global orig di-seed in-place base+0xCFBB60/
// 0xCFD268/0xBDC580, rev via revNamedFn
// rev__ZN10C3dMarkers14m_aMarkerArrayE/
// rev__ZN10C3dMarkers14m_angleDiamondE/
// rev__ZN6CTimer12ms_fTimeStepE (preseden
// wave115/116). Asimetri dinyatakan: alamat
// storage global + fabrikasi obj/frame berbeda
// antar sisi secara inheren, perekam hanya
// mencatat indeks/tag fabrikasi + bit float
// persis. Oracle log+state persis + model-check
// hadir/absen per skrip; hash state menormalkan
// slot m_pRwObject (pointer antar sisi beda),
// penyimpangan pointer dicatat terpisah.
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit (sekali per skrip): 11 di
// UpdateRW marker0: m_pRwObject=OBJ7 +
// [OBJ0+8]=FRAME9 (argumen frame = FRAME7,
// reload obj sesudah sink), m_bIsActive0=119
// (ditimpa 1 sesudah sink frame), m_bIsUsed0=0
// (tetap lanjut), angle/step=999 (bertahan,
// tidak ada store angle sesudah loop),
// m_bIsUsed5=1 (marker kemudian ikut),
// m_bIsUsed6=0 (marker kemudian dilewati --
// used di-reload tiap marker); 12 di sink frame
// pertama: m_bIsActive0=119 (ditimpa 1),
// m_bIsUsed1=0 (dilewati), angle=999 bertahan;
// 13 reentransi Update di UpdateRW (angle
// bertambah lagi di panggilan bersarang, marker
// yang sama diproses ulang); 14 reentransi
// Update di sink frame. Jadwal/reload lain
// tidak diskrip; preset sink tidak ada (kedua
// sink void, hasil tidak ada yang diteruskan).
//
// Yang ditolak gelombang ini: C3dMarkers::
// PlaceMarkerSet 72 (tail direct-bl PlaceMarker
// 2172 jalan asli, bukan sink GOT), LoadMarker
// 136 (forward direct-bl helper loadClump),
// PlaceMarkerCone 216 (direct-bl PlaceMarker +
// kamera global), Init 584 / Render 492 /
// PlaceMarker 2172 / draw-draw, C3dMarker::
// AddMarker 384 / Render 712 /
// UpdateZCoordinate 212 (banyak sink + global
// clump/timer, mahal), jpeg_fdct_float 444 /
// jpeg_make_c_derived_tbl 644 (saudara case
// tak-terlihat, mahal), NvCreateTextureFrom
// HHDDSImage 432 (mahal), Models tersisa 20
// baris jangan paksa, kantong kecil sisa
// (gate/skeleton/dtor 4-16 byte, CCheat 8-byte,
// Rs* stub, RenderQueue/CFileLoader/Interior
// SetupPeds-UpdatePeds 132 direct-bl), dan sisa
// daftar hindari wave39-141 utuh (CCheat,
// NVEvent/AppEventHandler/RsEventHandler,
// RwIm2D/CFont, jpeg controller/wrapper,
// deflate/trees, png_image, mpg123, OpenAL/OAL,
// NvAPKInit/Size/Close, RQ draw/texture-target-
// shader/rqInit/SwapBuffers, CdStream/
// CStreaming sebagai klaim, EmuRenderTarget/
// barstate/ImplShader/EmuShader/ES2Shader,
// InteriorShop/BreakObject/clouds/fluff,
// Rs*/skeleton, baintogl/basprigl,
// RQES2Texture/Shader, CGlass/C3dMarkers selain
// Update ini/CMirrors, im3dpipe, callback
// traversal Clump/Ped/Models, CustomBuilding
// gate, RwRenderState, OpenGLLights,
// CShadowCamera D1/D2, TextureDatabaseRuntime/
// Entry, PlantMgr/PostEffects/WaterLevel,
// CFileLoader, CAEAudioHardware, p2core, MP3Bank,
// AEStream, ColStore/IplStore, Shopping, D0
// deleting-dtor, CRope/CRopes, CCollision sisa,
// CAEPedSpeech, Interior_c/Group, CPlayerInfo,
// Fire/Projectile/Coronas/InteriorOffice, Main/
// Entity/Renderer/World, Roadsign/MobileMenu,
// nested Init/Fx Init, loader Init_overlay, sisa
// besar CObject/CCarCtrl/CCamera/CCam/
// CVehicleModelInfo/Models/Vehicle/Audio/Radio,
// LoadPathSplines, CWeapon/CShadows/CPhysical/
// CAEVehicleAudioEntity mahal, CopyObjectsCB,
// CMemoryMgr::InternalRealloc, CGridRef::Init,
// CPad::UpdatePads/Update, TexelToColor8888,
// SecuromStateDisplay, DoGameState, AND_System
// Initialize, CAEStreamingChannel, CAESound
// Manager::Service, nvGetSystemCapabilities,
// MenuScreen, CPlayerSkin, CAEStreamThread,
// TextureDatabaseEntry, CPlantColEntEntry,
// C3dMarker selain DeleteMarkerObject wave141,
// DrawBorderAroundTexture/GetShadowRwTexture,
// StalacAlloc/textureCompare, CSpecialFX::Render/
// Render2DFXs, CCoronas reflections, CUserDisplay::
// Process, CTempColModels::Shutdown,
// HandleSwimWake, FlowScreen::OnBack, CFileMgr::
// CloseFile gate, CAEStaticChannel::SetAudioBuffer,
// IsOnScreen, CGrassRenderer::FlushTriPlantBuffer
// gate, DrawTriPlants, ES2BindActiveTextures,
// customCarPipelineSetupAtomicCB, IdleThread/
// Render_BeforeClouds, RxHeapGetGlobalHeap,
// RwRasterSetKeepCPU, ResetBlend/InvalidateRState,
// PerformanceWarning, Breakable*, HasLoadTask/
// AddLoaderTask, RenderStuffInBuffer/CPlaneTrails::
// Render, CSkidmarks::Shutdown, SurfaceInfos_c::
// Init, Fx_c::Init, GetModelFromName,
// CCollisionPlugin::SetModelInfo,
// CCustomBuildingRenderer gate, emu_Shutdown,
// RQ_CheckError/OS_DebugBreak,
// pluginSpecMatStreamReadCB, CreateCustomOpenGL
// ObjPipe, RemoveEscalatorsForEntity,
// _rwRenderPipelineOpen/Close, gate/skeleton/
// orkestrasi murni, dtor/ctor keluarga hindari,
// kantong wave92-141 tuntas per simbol diambil).
// Kandidat berikutnya: audit ulang sisa 1.340
// ala wave92/111/114/117-142; jpeg_fdct_float
// 444 + jpeg_make_c_derived_tbl 644 +
// NvCreateTextureFromHHDDSImage 432 tetap
// kandidat mahal case tak-terlihat, Models
// tersisa 20 baris jangan paksa. Simbol besar
// berikut tetap keluarga hindari: CCamera::
// CamControl 13048, NVEventJNIInit 8912,
// CCarCtrl::GenerateOneRandomCar 7656,
// CPlayerInfo::Process 7420, CCam::
// Process_FollowPed_SA 7152, CEscalator::Update
// 1988.
//
// Unchecked: m_pRwObject null pada marker used
// (orig+rev sama-sama men-deref [obj+8] sesudah
// UpdateRW, crash -- tidak diskrip), isi
// seberang sink tidak diklaim, payload NaN
// fmadd hanya A/B sama (tidak di-model-check).
// Slot GOT + global rev di DSO terkunci 12527bfd
// belum teruji (setup gagal eksplisit bila
// hilang), dynamic-init libdtrev dineuter infra,
// fabrikasi di-seed per skrip jadi tidak
// bergantung padanya.
//
// Klaim file ini: 1 simbol, 1 case, `reversed`,
// dipanggil literal di body case-nya:
//   w142_c3dmarkers_update
//     _ZN10C3dMarkers6UpdateEv
//     0x6E504C
//
// BELUM TERBUKTI: file ini belum dijalankan di
// perangkat (ADB offline saat ditulis); verified
// tidak naik karena file ini ditulis. Integrator:
// regen cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py; case yang
// lulus menaikkan tepat simbol daftarnya.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace wave142 {

constexpr size_t kMarkerStride = 0xB8;
constexpr size_t kMarkerSize = 32 * kMarkerStride;

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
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
template <typename T> void wr(void* p, size_t off, T v) {
    std::memcpy(static_cast<unsigned char*>(p) + off, &v, sizeof v);
}
template <typename T> T rd(const void* p, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const unsigned char*>(p) + off,
                sizeof v);
    return v;
}
unsigned char* g_markers[2] = {nullptr, nullptr};
float* g_angle[2] = {nullptr, nullptr};
float* g_step[2] = {nullptr, nullptr};
int g_side = 0;
void* g_claimFn[2] = {nullptr, nullptr};
int g_cur = -1;

struct Fixture {
    alignas(8) unsigned char obj[32][0x10];
    alignas(8) unsigned char frame[32][0x10];
};
alignas(8) static Fixture g_fix[2];

unsigned char* markerAt(int side, int i) {
    return g_markers[side] + (size_t)i * kMarkerStride;
}
std::string tagPtr(const void* p) {
    if (!p) return "null";
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    if (v < 0x1000) return "null+" + num((long long)v);
    if (v >= 0x1000 && v < 0x1100)
        return "SENTINEL+" + num((long long)(v - 0x1000));
    uintptr_t base = reinterpret_cast<uintptr_t>(g_markers[g_side]);
    if (v >= base && v < base + kMarkerSize) {
        size_t off = (size_t)(v - base);
        return "MARKER" + num((long long)(off / kMarkerStride)) +
               "+" + num((long long)(off % kMarkerStride));
    }
    Fixture& F = g_fix[g_side];
    for (int i = 0; i < 32; ++i) {
        uintptr_t b = reinterpret_cast<uintptr_t>(F.obj[i]);
        if (v >= b && v < b + 0x10)
            return "OBJ" + num(i) + "+" + num((long long)(v - b));
        b = reinterpret_cast<uintptr_t>(F.frame[i]);
        if (v >= b && v < b + 0x10)
            return "FRAME" + num(i) + "+" + num((long long)(v - b));
    }
    return "BADPTR";
}
int markerIndex(const void* p) {
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    uintptr_t base = reinterpret_cast<uintptr_t>(g_markers[g_side]);
    if (v < base || v >= base + kMarkerSize) return -1;
    size_t off = (size_t)(v - base);
    if (off % kMarkerStride) return -2;
    return (int)(off / kMarkerStride);
}
std::string angleStep() {
    return "angle=" + hex32(rd<uint32_t>(g_angle[g_side], 0)) +
           ",step=" + hex32(rd<uint32_t>(g_step[g_side], 0));
}

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
};
Preset g_pre;
int g_updCount = 0, g_frameCount = 0;

void seedBase(int side) {
    Fixture& F = g_fix[side];
    for (int i = 0; i < 32; ++i) {
        unsigned char* m = markerAt(side, i);
        for (size_t j = 0; j < kMarkerStride; ++j)
            m[j] = (unsigned char)(0x30 + i + j);
        for (size_t j = 0; j < 0x10; ++j) {
            F.obj[i][j] = (unsigned char)(0x50 + i + j);
            F.frame[i][j] = (unsigned char)(0x60 + i + j);
        }
        wr<void*>(F.obj[i], 0x8, F.frame[i]);
        wr<void*>(m, 0x50, F.obj[i]);
        m[0x62] = 0; // m_bIsUsed
        m[0x63] = 7; // m_bIsActive preset bukan 0/1
    }
    wr<uint32_t>(g_angle[side], 0, 0);
    wr<uint32_t>(g_step[side], 0, 0);
    g_cur = -1;
}
void setUsed(int i, unsigned v) {
    markerAt(g_side, i)[0x62] = (unsigned char)v;
}
void setActive(int i, unsigned v) {
    markerAt(g_side, i)[0x63] = (unsigned char)v;
}
void setAngleBits(uint32_t v) { wr<uint32_t>(g_angle[g_side], 0, v); }
void setStepBits(uint32_t v) { wr<uint32_t>(g_step[g_side], 0, v); }

std::string hashMarkers() {
    static unsigned char buf[kMarkerSize];
    std::memcpy(buf, g_markers[g_side], kMarkerSize);
    for (int i = 0; i < 32; ++i)
        std::memset(buf + (size_t)i * kMarkerStride + 0x50, 0, 8);
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < kMarkerSize; ++i) {
        h ^= buf[i];
        h *= 1099511628211ull;
    }
    return hex64(h);
}
void dumpState() {
    Fixture& F = g_fix[g_side];
    std::string used = "[", active = "[", obj = "[";
    bool fu = true, fa = true, fo = true;
    for (int i = 0; i < 32; ++i) {
        unsigned char* m = markerAt(g_side, i);
        if (m[0x62]) {
            if (!fu) used += ",";
            fu = false;
            used += num(i) + ":" + num(m[0x62]);
        }
        if (m[0x63] != 7) {
            if (!fa) active += ",";
            fa = false;
            active += num(i) + ":" + num(m[0x63]);
        }
        void* op = rd<void*>(m, 0x50);
        if (op != F.obj[i]) {
            if (!fo) obj += ",";
            fo = false;
            obj += num(i) + ":" + tagPtr(op);
        }
    }
    out("state upd=" + num(g_updCount) +
        " frame=" + num(g_frameCount) + " " + angleStep() +
        " used=" + used + "] active=" + active + "] obj=" + obj +
        "] hash=" + hashMarkers());
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali): lihat
// header 11-14.
void maybeMutate(int atMode) {
    if (g_pre.mutated || g_pre.mutateMode != atMode) return;
    g_pre.mutated = true;
    Fixture& F = g_fix[g_side];
    out("mutasi(mode=" + num(atMode) + ")");
    switch (atMode) {
    case 11:
        wr<void*>(markerAt(g_side, 0), 0x50, F.obj[7]);
        wr<void*>(F.obj[0], 0x8, F.frame[9]);
        setActive(0, 119);
        setUsed(0, 0);
        setAngleBits(0x4479c000u); // 999
        setStepBits(0x4479c000u);
        setUsed(5, 1);
        setActive(5, 0);
        setUsed(6, 0);
        break;
    case 12:
        setActive(0, 119);
        setUsed(1, 0);
        setAngleBits(0x4479c000u); // 999
        break;
    case 13:
    case 14:
        reinterpret_cast<void (*)()>(g_claimFn[g_side])();
        out("reentransi-kembali");
        break;
    default:
        break;
    }
}
void rec_updateRW(void* m) {
    ++g_updCount;
    int idx = markerIndex(m);
    g_cur = idx;
    std::string line = "CMatrix::UpdateRW[sink](marker=" + num(idx);
    if (idx >= 0) {
        unsigned char* mk = markerAt(g_side, idx);
        line += ",used=" + num(mk[0x62]) +
                ",active=" + num(mk[0x63]);
    } else {
        line += ",ptr=" + tagPtr(m);
    }
    out(line + "," + angleStep() + ")");
    maybeMutate(11);
    maybeMutate(13);
}
void rec_frameUpdateObjects(void* frame) {
    ++g_frameCount;
    std::string line = "RwFrameUpdateObjects[sink](frame=" +
                       tagPtr(frame) + ",cur=" + num(g_cur);
    if (g_cur >= 0) {
        unsigned char* mk = markerAt(g_side, g_cur);
        line += ",used=" + num(mk[0x62]) +
                ",active=" + num(mk[0x63]);
    }
    out(line + "," + angleStep() + ")");
    maybeMutate(12);
    maybeMutate(14);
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
    auto norm = [&](uintptr_t p) { return p >= base ? p : base + p; };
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
                reinterpret_cast<const Elf64_Rela*>(ranges[r] + off);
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
    // Semua global fabrikasi disimpan/dipulihkan utuh.
    unsigned char savedMarkers[2][kMarkerSize];
    uint32_t savedAngle[2] = {0, 0};
    uint32_t savedStep[2] = {0, 0};
    bool saved = false;
    ~Sides() {
        for (auto& p : patches) p.restore();
        if (saved) {
            for (int i = 0; i < 2; ++i) {
                std::memcpy(g_markers[i], savedMarkers[i],
                            kMarkerSize);
                wr<uint32_t>(g_angle[i], 0, savedAngle[i]);
                wr<uint32_t>(g_step[i], 0, savedStep[i]);
            }
        }
    }
};

bool setup(dt::Ctx& c, Sides& s, void* fn[2]) {
    const char* mangled = "_ZN10C3dMarkers6UpdateEv";
    fn[0] = c.origFn(mangled);
    fn[1] = c.revFn(mangled);
    if (!fn[0] || !fn[1]) {
        c.check(false, mangled);
        return false;
    }
    g_claimFn[0] = fn[0];
    g_claimFn[1] = fn[1];
    uintptr_t base = dsoBase(fn[0]);
    bool ok = base != 0 &&
              reinterpret_cast<uintptr_t>(fn[0]) == base + 0x6E504Cu;
    c.check(ok, "w142 orig C3dMarkers::Update alamat ledger");
    if (!ok) return false;
    g_markers[0] =
        reinterpret_cast<unsigned char*>(base + 0xCFBB60);
    g_angle[0] = reinterpret_cast<float*>(base + 0xCFD268);
    g_step[0] = reinterpret_cast<float*>(base + 0xBDC580);
    g_markers[1] = static_cast<unsigned char*>(
        c.revNamedFn("rev__ZN10C3dMarkers14m_aMarkerArrayE"));
    g_angle[1] = static_cast<float*>(
        c.revNamedFn("rev__ZN10C3dMarkers14m_angleDiamondE"));
    g_step[1] = static_cast<float*>(
        c.revNamedFn("rev__ZN6CTimer12ms_fTimeStepE"));
    ok = g_markers[1] && g_angle[1] && g_step[1];
    c.check(ok, "w142 global rev fabrikasi");
    if (!ok) return false;
    for (int i = 0; i < 2; ++i) {
        std::memcpy(s.savedMarkers[i], g_markers[i], kMarkerSize);
        s.savedAngle[i] = rd<uint32_t>(g_angle[i], 0);
        s.savedStep[i] = rd<uint32_t>(g_step[i], 0);
    }
    s.saved = true;
    auto patchName = [&](int side, const std::string& name,
                         void* value, int& found) {
        for (void** slot : findGotSlots(fn[side], name.c_str())) {
            ++found;
            bool dup = false;
            for (auto& p : s.patches)
                if (p.slot == slot) dup = true;
            if (dup) continue;
            s.patches.emplace_back();
            if (!s.patches.back().apply(slot, value)) ok = false;
        }
    };
    auto patchBoth = [&](const char* name, void* value,
                         const char* what) {
        for (int side = 0; side < 2; ++side) {
            int found = 0;
            if (side)
                patchName(side, std::string("rev_") + name, value,
                          found);
            patchName(side, name, value, found);
            c.check(found >= 1, what);
            if (found < 1) ok = false;
        }
    };
    patchBoth("_ZNK7CMatrix8UpdateRWEv",
              reinterpret_cast<void*>(&rec_updateRW),
              "w142 slot GOT CMatrix::UpdateRW");
    patchBoth("_Z20RwFrameUpdateObjectsP7RwFrame",
              reinterpret_cast<void*>(&rec_frameUpdateObjects),
              "w142 slot GOT RwFrameUpdateObjects");
    c.check(ok, "w142 GOT patch update");
    return ok;
}

template <typename Fn>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const std::vector<std::string>& absent, const char* what,
            Fn&& fn) {
    std::vector<std::string> logs[2];
    for (int side = 0; side < 2; ++side) {
        g_side = side;
        g_out.clear();
        g_pre = Preset{};
        g_updCount = g_frameCount = 0;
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

void runUpdate(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side) {
        reinterpret_cast<void (*)()>(fn[side])();
        out("kembali");
        dumpState();
    };
    // Kosong: angle=fmadd(2,5,10)=20, tanpa sink,
    // active preset 7 semua marker tidak disentuh.
    script(c,
           {"state upd=0 frame=0 angle=41a00000,step=40000000 "
            "used=[] active=[] obj=[]"},
           {"BADPTR", "CMatrix::UpdateRW[sink]",
            "RwFrameUpdateObjects[sink]"},
           "w142 update kosong", [&](int side) {
               setAngleBits(0x41200000u); // 10
               setStepBits(0x40000000u);  // 2
               call(side);
           });
    // Campuran: used 1/2/255 di marker 0/1/31,
    // urutan sink persis, active jadi 1 hanya yang
    // used; angle fmadd fused persis bit (mul+add
    // terpisah memberi c3a4f92c, fused c3a4f92d).
    script(c,
           {"CMatrix::UpdateRW[sink](marker=0,used=1,active=0,"
            "angle=c3a4f92d,step=3fcd87e6)",
            "RwFrameUpdateObjects[sink](frame=FRAME0+0,cur=0,"
            "used=1,active=0,",
            "CMatrix::UpdateRW[sink](marker=1,used=2,active=9,",
            "RwFrameUpdateObjects[sink](frame=FRAME1+0,cur=1,",
            "CMatrix::UpdateRW[sink](marker=31,used=255,active=0,",
            "RwFrameUpdateObjects[sink](frame=FRAME31+0,cur=31,",
            "state upd=3 frame=3 angle=c3a4f92d,step=3fcd87e6 "
            "used=[0:1,1:2,31:255] active=[0:1,1:1,31:1] obj=[]"},
           {"BADPTR", "marker=2,", "c3a4f92c"},
           "w142 update campuran fmadd", [&](int side) {
               setAngleBits(0xc3a8fcd4u);
               setStepBits(0x3fcd87e6u);
               setUsed(0, 1);
               setActive(0, 0);
               setUsed(1, 2);
               setActive(1, 9);
               setUsed(31, 255);
               setActive(31, 0);
               call(side);
           });
    // Frame null/sentinel diteruskan apa adanya
    // (badan tak men-deref frame); angle/step nol.
    script(c,
           {"RwFrameUpdateObjects[sink](frame=null,cur=3,",
            "RwFrameUpdateObjects[sink](frame=SENTINEL+0,cur=4,",
            "state upd=2 frame=2 angle=00000000,step=00000000"},
           {"BADPTR"}, "w142 update frame null sentinel",
           [&](int side) {
               Fixture& F = g_fix[side];
               setUsed(3, 1);
               setActive(3, 0);
               wr<void*>(F.obj[3], 0x8, nullptr);
               setUsed(4, 1);
               setActive(4, 0);
               wr<void*>(F.obj[4], 0x8,
                         reinterpret_cast<void*>(uintptr_t(0x1000)));
               call(side);
           });
    // Dua panggilan: angle terakumulasi per
    // panggilan dengan step segar; used diganti
    // di antara panggilan.
    script(c,
           {"state upd=1 frame=1 angle=40700000,step=3f000000",
            "CMatrix::UpdateRW[sink](marker=3,used=1,active=0,"
            "angle=40200000,step=be800000)",
            "state upd=2 frame=2 angle=40200000,step=be800000 "
            "used=[3:1] active=[2:1,3:1]"},
           {"BADPTR"}, "w142 update dua panggilan",
           [&](int side) {
               setAngleBits(0x3fa00000u); // 1.25
               setStepBits(0x3f000000u);  // 0.5
               setUsed(2, 1);
               setActive(2, 0);
               call(side);
               setStepBits(0xbe800000u); // -0.25
               setUsed(2, 0);
               setUsed(3, 1);
               setActive(3, 0);
               call(side);
           });
    // Mutasi 11: reload obj sesudah UpdateRW
    // (frame=FRAME7 bukan FRAME9/FRAME0), used
    // marker kemudian di-reload, angle mutasi
    // bertahan, active0 ditimpa 1.
    script(c,
           {"mutasi(mode=11)",
            "RwFrameUpdateObjects[sink](frame=FRAME7+0,cur=0,"
            "used=0,active=119,angle=4479c000,step=4479c000)",
            "CMatrix::UpdateRW[sink](marker=5,used=1,active=0,",
            "state upd=2 frame=2 angle=4479c000,step=4479c000 "
            "used=[5:1] active=[0:1,5:1] obj=[0:OBJ7+0]"},
           {"BADPTR", "frame=FRAME9+0", "frame=FRAME0+0",
            "marker=6,"},
           "w142 update mutasi updaterw", [&](int side) {
               setAngleBits(0x41200000u); // 10
               setStepBits(0x40000000u);  // 2
               setUsed(0, 1);
               setActive(0, 0);
               setUsed(6, 1);
               setActive(6, 0);
               g_pre.mutateMode = 11;
               call(side);
           });
    // Mutasi 12: di sink frame pertama; active0
    // ditimpa 1 sesudah sink, used1=0 dilewati,
    // angle mutasi bertahan.
    script(c,
           {"mutasi(mode=12)",
            "state upd=1 frame=1 angle=4479c000,step=40000000 "
            "used=[0:1] active=[0:1]"},
           {"BADPTR", "marker=1,"},
           "w142 update mutasi frame", [&](int side) {
               setAngleBits(0x41200000u); // 10
               setStepBits(0x40000000u);  // 2
               setUsed(0, 1);
               setActive(0, 0);
               setUsed(1, 1);
               setActive(1, 0);
               g_pre.mutateMode = 12;
               call(side);
           });
    // Mutasi 13: reentransi di UpdateRW marker0;
    // angle 10->20 luar, 20->30 bersarang, marker
    // 0/2 diproses bersarang lalu luar lanjut.
    script(c,
           {"mutasi(mode=13)", "reentransi-kembali",
            "CMatrix::UpdateRW[sink](marker=0,used=1,active=0,"
            "angle=41f00000,step=40000000)",
            "state upd=4 frame=4 angle=41f00000,step=40000000 "
            "used=[0:1,2:1] active=[0:1,2:1]"},
           {"BADPTR"}, "w142 update reentransi updaterw",
           [&](int side) {
               setAngleBits(0x41200000u); // 10
               setStepBits(0x40000000u);  // 2
               setUsed(0, 1);
               setActive(0, 0);
               setUsed(2, 1);
               setActive(2, 0);
               g_pre.mutateMode = 13;
               call(side);
           });
    // Mutasi 14: reentransi di sink frame marker0;
    // store active0 luar sesudah bersarang.
    script(c,
           {"mutasi(mode=14)", "reentransi-kembali",
            "state upd=4 frame=4 angle=41f00000,step=40000000 "
            "used=[0:1,2:1] active=[0:1,2:1]"},
           {"BADPTR"}, "w142 update reentransi frame",
           [&](int side) {
               setAngleBits(0x41200000u); // 10
               setStepBits(0x40000000u);  // 2
               setUsed(0, 1);
               setActive(0, 0);
               setUsed(2, 1);
               setActive(2, 0);
               g_pre.mutateMode = 14;
               call(side);
           });
    // Bit ekstrem: fmadd(0,5,-0)=+0; fmadd(inf,5,1)
    // =inf; fmadd(-inf,5,inf)=NaN hanya A/B sama;
    // denormal fmadd(1ulp,5,1ulp)=6ulp persis.
    script(c,
           {"state upd=0 frame=0 angle=00000000,step=00000000",
            "state upd=0 frame=0 angle=7f800000,step=7f800000",
            "state upd=0 frame=0 angle=00000006,step=00000001"},
           {"BADPTR", "CMatrix::UpdateRW[sink]"},
           "w142 update bit ekstrem", [&](int side) {
               setAngleBits(0x80000000u); // -0
               setStepBits(0x00000000u);
               call(side);
               setAngleBits(0x3f800000u); // 1
               setStepBits(0x7f800000u);  // inf
               call(side);
               setAngleBits(0x7f800000u); // inf
               setStepBits(0xff800000u);  // -inf
               call(side);
               setAngleBits(0x00000001u);
               setStepBits(0x00000001u);
               call(side);
           });
}

} // namespace wave142

// ------------------------------------------------------------- case
DT_TEST(wave142, w142_c3dmarkers_update,
        "_ZN10C3dMarkers6UpdateEv") {
    using namespace wave142;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn)) return;
    runUpdate(c, fn);
}
