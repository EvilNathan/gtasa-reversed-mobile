// Differential A/B wave 143: audit ulang sisa
// sesudah wave142 menilai ulang kantong
// blanket-label/saudara TU/fungsi bebas/callback
// literal/dtor-ctor non-gate dan jujur --
// CopyCameraRasterScanlineToTexture (168, fungsi
// bebas, TU asal jpeg/jpeg.cpp, rev
// source/library/jpeg/L07Jpeg.cpp) = 1 simbol,
// 168 byte, 1 badan, 1 case. HEAD f27cf98
// (wave142), verified 12.636/18.265 (69,18%),
// cases 15.324.
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis):
// sisa belum-terklaim 1.340 baris / 1.316 nama
// unik / 891.284 byte, semuanya `reversed`;
// sesudah file ini 1.339 / 1.315 / 891.116,
// cases 15.324 -> 15.325. Rekonsiliasi: klaim
// DT_TEST menutup 16.925 baris (12.636 verified
// + 4.289 reversed menunggu lulus perangkat);
// sesudah file ini 16.926 (12.636 + 4.290).
// Library/CRT 195 -> 194. Case tak-terlihat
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
// perekam GOT kedua DSO + fabrikasi raster/dst
// per sisi + global scanline/pDst di-seed
// in-place per sisi (disimpan/dipulihkan utuh
// sesudah case). Bukan jpeg controller/wrapper:
// badan tidak menyentuh jpeg struct/state sama
// sekali, hanya loop konversi piksel bebas --
// untuk i di [start,end) unsigned (cmp w2,w3
// b.hs, start>=end termasuk start=0xFFFFFFFF
// kosong tanpa deref raster): CRGBA ctor
// (scanline[4i], [4i+1], [4i+2], 0xFF; byte
// [4i+3] diabaikan) -> format =
// raster[0x2E]<<8 dimuat ULANG sesudah ctor tiap
// piksel -> RwRGBAToPixel(&rgba, format) ->
// *(uint32*)pDst = hasil sink (pDst dimuat ulang
// sesudah sink) -> pDst += 4. Argumen kedua
// (int) tidak dibaca. Kembali 1 tanpa syarat.
// Tanpa cek null raster/pDst pada loop non-
// kosong (quirk: crash, tidak diskrip); isi
// seberang sink (ctor CRGBA/RwRGBAToPixel
// sungguhan) tidak diklaim -- perekam ctor
// menulis 4 byte rgba persis argumennya dan
// perekam piksel membaca byte itu, jadi yang
// teramati adalah argumen/urutan/reload badan
// klaim, bukan isi kedua sink.
//
// Bukti badan (TERAMATI disasm/dynsym/relokasi
// libGTASA.so ab39a4ce di samptest, alamat+
// ukuran sama ledger; hash terkunci 12527bfd
// BELUM TERBUKTI untuk rincian slot ini +
// kompilasi NDK clang -O2 -fPIC TU rev
// L07Jpeg.cpp: badan 0x94 byte, setara):
// orig 0x573F14: cmp w2,w3 b.hs keluar; pDst
// GOT 0x850840 (GLOB_DAT -> 0xC55BA0) dimuat
// sekali sebagai alamat global, scanline adrp
// 0xC87BC0 in-place; loop: ldrb r/g/b
// [scanline+4i..+2], w4=0xFF, bl PLT CRGBA::C1
// (JUMP_SLOT 0x844D70, _ZN5CRGBAC1Ehhhh);
// ldrb [raster,#0x2E], lsl #8, bl PLT
// RwRGBAToPixel (JUMP_SLOT 0x843A88,
// _Z13RwRGBAToPixelP6RwRGBAi); ldr pDst, str
// w0,[pDst], ldr pDst lagi, +4, str pDst;
// hitung mundur end-start; w0=1. Rev sama persis
// modulo penjadwalan dan store post-index
// tunggal (str w0,[x8],#4 lalu str x8,[pDst] --
// reload pDst kedua orig tanpa panggilan di
// antaranya, tak teramati beda) dan nama sink
// piksel rev _Z13RwRGBAToPixelP5CRGBAi (CRGBA
// vs RwRGBA, kedua nama dicoba di kedua DSO).
// Tanpa divergensi terbukti, tanpa fix source.
// Sink GOT diganti perekam kedua DSO (rev dicoba
// nama rev_ + nama polos, semua slot bernama itu
// dipatch dan dipulihkan sesudah case, kode lain
// pemakai slot tidak jalan selama case; setup
// gagal eksplisit bila slot/global rev hilang
// atau fn orig bukan base+alamat ledger persis).
// Global orig di-seed in-place base+0xC87BC0
// (scanline 0xA00) dan base+0xC55BA0 (pDst), rev
// via revNamedFn rev__ZL18jpegScanlineBuffer /
// rev_pDst (preseden wave115/116/142). Asimetri
// dinyatakan: alamat storage global + fabrikasi
// raster/dst berbeda antar sisi secara inheren,
// perekam hanya mencatat tag/offset fabrikasi +
// byte/word persis. Oracle log+state persis +
// model-check hadir/absen per skrip.
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit (sekali per skrip): 11 di CRGBA ctor
// pertama: format raster=0x34 (format piksel
// pertama jadi 0x3400 -- dimuat sesudah ctor),
// scanline piksel berikutnya diganti, pDst=
// dst+0x40 (store pertama ke sana); 12 di
// RwRGBAToPixel pertama: pDst=dst+0x80 (store
// sesudah sink ke alamat baru -- reload pDst),
// format raster=0x56 dan scanline berikutnya
// diganti (piksel berikutnya melihat keduanya);
// 13 reentransi klaim di RwRGBAToPixel pertama
// (piksel bersarang i=10 menulis di pDst saat
// itu dan memajukannya, store luar sesudahnya
// menimpa kata berikutnya). Jadwal/reload lain
// tidak diskrip; preset sink hanya nilai kembali
// RwRGBAToPixel (urutan preset per skrip,
// disimpan kata-per-kata ke dst apa adanya).
//
// Yang ditolak gelombang ini: saudara
// SetCustomCarPlateCB 56 + AfterUpgradeCB 52
// (traversal murni, ditolak wave127),
// CObject::CObject C1/C2 64 (gate: base ctor
// PLT + direct-bl Init), CHud::Initialise 244 /
// RenderEffects 236 / Render2dStuff 296 /
// FrontendIdle 304 (orkestrasi sink murni),
// OutputShaderCode 260 (RQES2Shader, lebih
// mahal dari klaim ini), CDecisionMakerTypes::
// LoadEventIndices 288 (lebih mahal, sscanf),
// WorldSectorRender 304 (traversal callback
// sektor), CPedStats::Initialise 144 (direct-bl
// LoadPedStats/LoadDefaultDecisionMaker),
// FurnitureManager_c::Init 184 (loop pool +
// direct-bl LoadFurniture), _CalcDistanceSqrTo
// Entity 184 (PlantMgr, wave138),
// GetNearestDistanceOfPedSphere 204 (Camera),
// openglDefaultAtomicReinstanceCB 64 /
// pipeline init 80/88 / DrawStored 116
// (pipeline), InitializeShaderCloset 64
// (ImplShader), RemoveRefsForAtomic 16 /
// GetGTA3ImgSize 12 (forwarding gate),
// jpeg_fdct_float 444 / jpeg_make_c_derived_tbl
// 644 (saudara case tak-terlihat, mahal),
// NvCreateTextureFromHHDDSImage 432 (mahal),
// Models tersisa 20 baris jangan paksa, kantong
// kecil sisa (gate/skeleton/dtor D0 4-112 byte,
// CCheat 8-byte, Rs* stub, RenderQueue/
// CFileLoader/Interior SetupPeds-UpdatePeds 132
// direct-bl), dan sisa daftar hindari
// wave39-142 utuh (CCheat, NVEvent/
// AppEventHandler/RsEventHandler, RwIm2D/CFont,
// jpeg controller/wrapper, deflate/trees,
// png_image, mpg123, OpenAL/OAL, NvAPKInit/Size/
// Close, RQ draw/texture-target-shader/rqInit/
// SwapBuffers, CdStream/CStreaming sebagai
// klaim, EmuRenderTarget/barstate/ImplShader/
// EmuShader/ES2Shader, InteriorShop/BreakObject/
// clouds/fluff, Rs*/skeleton, baintogl/basprigl,
// RQES2Texture/Shader, CGlass/C3dMarkers/
// CMirrors, im3dpipe, callback traversal
// Clump/Ped/Models, CustomBuilding gate,
// RwRenderState, OpenGLLights, CShadowCamera
// D1/D2, TextureDatabaseRuntime/Entry, PlantMgr/
// PostEffects/WaterLevel, CFileLoader,
// CAEAudioHardware, p2core, MP3Bank, AEStream,
// ColStore/IplStore, Shopping, D0 deleting-dtor,
// CRope/CRopes, CCollision sisa, CAEPedSpeech,
// Interior_c/Group, CPlayerInfo, Fire/
// Projectile/Coronas/InteriorOffice, Main/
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
// kantong wave92-142 tuntas per simbol diambil).
// Kandidat berikutnya: audit ulang sisa 1.339
// ala wave92/111/114/117-143; OutputShaderCode
// 260 / LoadEventIndices 288 / WorldSectorRender
// 304 dinilai ulang per sink/state,
// jpeg_fdct_float 444 + jpeg_make_c_derived_tbl
// 644 + NvCreateTextureFromHHDDSImage 432 tetap
// kandidat mahal case tak-terlihat, Models
// tersisa 20 baris jangan paksa. Simbol besar
// berikut tetap keluarga hindari: CCamera::
// CamControl 13048, NVEventJNIInit 8912,
// CCarCtrl::GenerateOneRandomCar 7656,
// CPlayerInfo::Process 7420, CCam::
// Process_FollowPed_SA 7152, CEscalator::Update
// 1988.
//
// Unchecked: raster null / pDst null pada loop
// non-kosong (orig+rev sama-sama men-deref,
// crash -- tidak diskrip), start/end yang
// membaca scanline di luar 0xA00 atau menulis
// dst di luar fabrikasi, isi seberang sink
// tidak diklaim. Slot GOT + global rev di DSO
// terkunci 12527bfd belum teruji (setup gagal
// eksplisit bila hilang), dynamic-init libdtrev
// dineuter infra, fabrikasi di-seed per skrip
// jadi tidak bergantung padanya.
//
// Klaim file ini: 1 simbol, 1 case, `reversed`,
// dipanggil literal di body case-nya:
//   w143_copy_camera_scanline
//     _Z33CopyCameraRasterScanlineToTextureP8RwRasterijj
//     0x573F14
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

namespace wave143 {

constexpr size_t kScanSize = 0xA00;
constexpr size_t kDstSize = 0x100;
constexpr size_t kRasterSize = 0x40;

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
unsigned char* g_scan[2] = {nullptr, nullptr};
unsigned char** g_pDst[2] = {nullptr, nullptr};
int g_side = 0;
void* g_claimFn[2] = {nullptr, nullptr};

struct Fixture {
    alignas(8) unsigned char raster[kRasterSize];
    alignas(8) unsigned char dst[kDstSize];
};
alignas(8) static Fixture g_fix[2];

std::string tagPtr(const void* p) {
    if (!p) return "null";
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    if (v < 0x1000) return "null+" + num((long long)v);
    if (v >= 0x1000 && v < 0x1100)
        return "SENTINEL+" + num((long long)(v - 0x1000));
    Fixture& F = g_fix[g_side];
    uintptr_t b = reinterpret_cast<uintptr_t>(F.dst);
    if (v >= b && v < b + kDstSize)
        return "DST+" + num((long long)(v - b));
    b = reinterpret_cast<uintptr_t>(F.raster);
    if (v >= b && v < b + kRasterSize)
        return "RASTER+" + num((long long)(v - b));
    b = reinterpret_cast<uintptr_t>(g_scan[g_side]);
    if (v >= b && v < b + kScanSize)
        return "SCAN+" + num((long long)(v - b));
    return "BADPTR";
}

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    uint32_t pixel[8] = {0xa5000000u, 0xa5000001u, 0xa5000002u,
                         0xa5000003u, 0xa5000004u, 0xa5000005u,
                         0xa5000006u, 0xa5000007u};
};
Preset g_pre;
int g_ctorCount = 0, g_pixelCount = 0;

void seedBase(int side) {
    Fixture& F = g_fix[side];
    for (size_t j = 0; j < kScanSize; ++j)
        g_scan[side][j] = (unsigned char)(0x10 + (j * 37) % 0xC0);
    for (size_t j = 0; j < kRasterSize; ++j)
        F.raster[j] = (unsigned char)(0x40 + j);
    F.raster[0x2E] = 0x12;
    for (size_t j = 0; j < kDstSize; ++j)
        F.dst[j] = (unsigned char)(0xE0 + (j % 0x10));
    *g_pDst[side] = F.dst;
}
void setPixel(int i, unsigned r, unsigned g, unsigned b,
              unsigned x) {
    unsigned char* s = g_scan[g_side] + (size_t)i * 4;
    s[0] = (unsigned char)r;
    s[1] = (unsigned char)g;
    s[2] = (unsigned char)b;
    s[3] = (unsigned char)x;
}
std::string hashBytes(const unsigned char* p, size_t n) {
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; ++i) {
        h ^= p[i];
        h *= 1099511628211ull;
    }
    return hex64(h);
}
void dumpState() {
    Fixture& F = g_fix[g_side];
    std::string words = "[";
    bool first = true;
    for (size_t off = 0; off < kDstSize; off += 4) {
        uint32_t w = rd<uint32_t>(F.dst, off);
        // Kata pola seed: byte E0..E3 berulang.
        if (w == 0xe3e2e1e0u) continue;
        if (!first) words += ",";
        first = false;
        words += num((long long)off) + ":" + hex32(w);
    }
    out("state ctor=" + num(g_ctorCount) +
        " pixel=" + num(g_pixelCount) +
        " pDst=" + tagPtr(*g_pDst[g_side]) +
        " fmt=" + num(F.raster[0x2E]) + " dst=" + words +
        "] hashDst=" + hashBytes(F.dst, kDstSize) +
        " hashScan=" + hashBytes(g_scan[g_side], kScanSize) +
        " hashRaster=" + hashBytes(F.raster, kRasterSize));
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali): lihat
// header 11-13.
void maybeMutate(int atMode) {
    if (g_pre.mutated || g_pre.mutateMode != atMode) return;
    g_pre.mutated = true;
    Fixture& F = g_fix[g_side];
    out("mutasi(mode=" + num(atMode) + ")");
    switch (atMode) {
    case 11:
        F.raster[0x2E] = 0x34;
        setPixel(1, 0x71, 0x72, 0x73, 0x74);
        *g_pDst[g_side] = F.dst + 0x40;
        break;
    case 12:
        *g_pDst[g_side] = F.dst + 0x80;
        F.raster[0x2E] = 0x56;
        setPixel(1, 0x81, 0x82, 0x83, 0x84);
        break;
    case 13: {
        using Fn = int (*)(void*, int, unsigned, unsigned);
        int r = reinterpret_cast<Fn>(g_claimFn[g_side])(
            F.raster, 0, 10, 11);
        out("reentransi-kembali ret=" + num(r));
        break;
    }
    default:
        break;
    }
}
void rec_crgbaCtor(void* self, unsigned r, unsigned g, unsigned b,
                   unsigned a) {
    ++g_ctorCount;
    unsigned char* p = static_cast<unsigned char*>(self);
    p[0] = (unsigned char)r;
    p[1] = (unsigned char)g;
    p[2] = (unsigned char)b;
    p[3] = (unsigned char)a;
    out("CRGBA::C1[sink](r=" + num(r & 0xFF) +
        ",g=" + num(g & 0xFF) + ",b=" + num(b & 0xFF) +
        ",a=" + num(a & 0xFF) +
        ",pDst=" + tagPtr(*g_pDst[g_side]) + ")");
    maybeMutate(11);
}
uint32_t rec_rgbaToPixel(const void* rgba, int format) {
    const unsigned char* p =
        static_cast<const unsigned char*>(rgba);
    uint32_t ret = g_pre.pixel[g_pixelCount & 7];
    ++g_pixelCount;
    out("RwRGBAToPixel[sink](rgba=" + num(p[0]) + "," + num(p[1]) +
        "," + num(p[2]) + "," + num(p[3]) +
        ",format=" + hex32((uint32_t)format) +
        ",pDst=" + tagPtr(*g_pDst[g_side]) +
        ")->" + hex32(ret));
    maybeMutate(12);
    maybeMutate(13);
    return ret;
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
    unsigned char savedScan[2][kScanSize];
    unsigned char* savedPDst[2] = {nullptr, nullptr};
    bool saved = false;
    ~Sides() {
        for (auto& p : patches) p.restore();
        if (saved) {
            for (int i = 0; i < 2; ++i) {
                std::memcpy(g_scan[i], savedScan[i], kScanSize);
                *g_pDst[i] = savedPDst[i];
            }
        }
    }
};

bool setup(dt::Ctx& c, Sides& s, void* fn[2]) {
    const char* mangled =
        "_Z33CopyCameraRasterScanlineToTextureP8RwRasterijj";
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
              reinterpret_cast<uintptr_t>(fn[0]) == base + 0x573F14u;
    c.check(ok, "w143 orig CopyCameraScanline alamat ledger");
    if (!ok) return false;
    g_scan[0] =
        reinterpret_cast<unsigned char*>(base + 0xC87BC0);
    g_pDst[0] =
        reinterpret_cast<unsigned char**>(base + 0xC55BA0);
    g_scan[1] = static_cast<unsigned char*>(
        c.revNamedFn("rev__ZL18jpegScanlineBuffer"));
    g_pDst[1] = static_cast<unsigned char**>(
        c.revNamedFn("rev_pDst"));
    ok = g_scan[1] && g_pDst[1];
    c.check(ok, "w143 global rev fabrikasi");
    if (!ok) return false;
    for (int i = 0; i < 2; ++i) {
        std::memcpy(s.savedScan[i], g_scan[i], kScanSize);
        s.savedPDst[i] = *g_pDst[i];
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
    auto patchBoth = [&](const std::vector<const char*>& names,
                         void* value, const char* what) {
        for (int side = 0; side < 2; ++side) {
            int found = 0;
            for (const char* name : names) {
                if (side)
                    patchName(side, std::string("rev_") + name,
                              value, found);
                patchName(side, name, value, found);
            }
            c.check(found >= 1, what);
            if (found < 1) ok = false;
        }
    };
    patchBoth({"_ZN5CRGBAC1Ehhhh"},
              reinterpret_cast<void*>(&rec_crgbaCtor),
              "w143 slot GOT CRGBA::C1");
    // Nama sink piksel beda antar sisi (RwRGBA orig,
    // CRGBA rev); kedua nama dicoba di kedua DSO.
    patchBoth({"_Z13RwRGBAToPixelP6RwRGBAi",
               "_Z13RwRGBAToPixelP5CRGBAi"},
              reinterpret_cast<void*>(&rec_rgbaToPixel),
              "w143 slot GOT RwRGBAToPixel");
    c.check(ok, "w143 GOT patch scanline");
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
        g_ctorCount = g_pixelCount = 0;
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

void runScanline(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side, void* raster, int unused,
                    unsigned start, unsigned end) {
        using Fn = int (*)(void*, int, unsigned, unsigned);
        int r = reinterpret_cast<Fn>(fn[side])(raster, unused,
                                               start, end);
        out("kembali ret=" + num(r));
        dumpState();
    };
    auto raster = [&](int side) -> void* {
        return g_fix[side].raster;
    };
    // Kosong: start=end, start>end, dan
    // start=0xFFFFFFFF (unsigned hs) -- tanpa sink,
    // raster null tidak di-deref, pDst utuh.
    script(c,
           {"kembali ret=1",
            "state ctor=0 pixel=0 pDst=DST+0 fmt=18 dst=[]"},
           {"BADPTR", "CRGBA::C1[sink]", "RwRGBAToPixel[sink]"},
           "w143 scanline kosong", [&](int side) {
               call(side, nullptr, 0, 5, 5);
               call(side, nullptr, -1, 7, 3);
               call(side, nullptr, 123, 0xFFFFFFFFu, 1);
           });
    // Dasar: 3 piksel, byte ke-4 diabaikan, format
    // 0x12<<8, kata dst = preset sink berurutan.
    script(c,
           {"CRGBA::C1[sink](r=1,g=2,b=3,a=255,pDst=DST+0)",
            "RwRGBAToPixel[sink](rgba=1,2,3,255,"
            "format=00001200,pDst=DST+0)->a5000000",
            "CRGBA::C1[sink](r=17,g=18,b=19,a=255,pDst=DST+8)",
            "state ctor=3 pixel=3 pDst=DST+12 fmt=18 "
            "dst=[0:a5000000,4:a5000001,8:a5000002]"},
           {"BADPTR"}, "w143 scanline dasar", [&](int side) {
               setPixel(0, 1, 2, 3, 0xEE);
               setPixel(1, 4, 5, 6, 0xEE);
               setPixel(2, 17, 18, 19, 0xEE);
               call(side, raster(side), 0, 0, 3);
           });
    // Offset start + format 0xFF + argumen kedua
    // diabaikan + preset ekstrem disimpan apa adanya.
    script(c,
           {"RwRGBAToPixel[sink](rgba=32,33,34,255,"
            "format=0000ff00,pDst=DST+0)->00000000",
            "state ctor=2 pixel=2 pDst=DST+8 fmt=255 "
            "dst=[0:00000000,4:ffffffff]"},
           {"BADPTR"}, "w143 scanline offset preset ekstrem",
           [&](int side) {
               g_fix[side].raster[0x2E] = 0xFF;
               setPixel(2, 32, 33, 34, 35);
               setPixel(3, 36, 37, 38, 39);
               g_pre.pixel[0] = 0x00000000u;
               g_pre.pixel[1] = 0xFFFFFFFFu;
               g_pre.pixel[2] = 0x80000000u;
               call(side, raster(side), -7, 2, 4);
           });
    // Piksel terakhir buffer scanline (i=639,
    // byte 2556..2558 dari 0xA00) + pDst awal
    // bukan nol.
    script(c,
           {"CRGBA::C1[sink](r=201,g=202,b=203,a=255,"
            "pDst=DST+16)",
            "state ctor=1 pixel=1 pDst=DST+20 fmt=18 "
            "dst=[16:a5000000]"},
           {"BADPTR"}, "w143 scanline batas buffer",
           [&](int side) {
               setPixel(639, 201, 202, 203, 204);
               *g_pDst[side] = g_fix[side].dst + 16;
               call(side, raster(side), 0, 639, 640);
           });
    // Mutasi 11 di ctor pertama: format dimuat
    // sesudah ctor (0x3400), store pertama ke
    // pDst baru DST+64, piksel berikutnya dari
    // scanline hasil mutasi.
    script(c,
           {"mutasi(mode=11)",
            "RwRGBAToPixel[sink](rgba=1,2,3,255,"
            "format=00003400,pDst=DST+64)->a5000000",
            "CRGBA::C1[sink](r=113,g=114,b=115,a=255,"
            "pDst=DST+68)",
            "state ctor=2 pixel=2 pDst=DST+72 fmt=52 "
            "dst=[64:a5000000,68:a5000001]"},
           {"BADPTR", "format=00001200"},
           "w143 scanline mutasi ctor", [&](int side) {
               setPixel(0, 1, 2, 3, 0xEE);
               setPixel(1, 4, 5, 6, 0xEE);
               g_pre.mutateMode = 11;
               call(side, raster(side), 0, 0, 2);
           });
    // Mutasi 12 di sink piksel pertama: store
    // sesudah sink ke pDst baru DST+128 (reload),
    // piksel berikutnya format+scanline baru.
    script(c,
           {"mutasi(mode=12)",
            "CRGBA::C1[sink](r=129,g=130,b=131,a=255,"
            "pDst=DST+132)",
            "RwRGBAToPixel[sink](rgba=129,130,131,255,"
            "format=00005600,pDst=DST+132)->a5000001",
            "state ctor=2 pixel=2 pDst=DST+136 fmt=86 "
            "dst=[128:a5000000,132:a5000001]"},
           {"BADPTR"}, "w143 scanline mutasi piksel",
           [&](int side) {
               setPixel(0, 1, 2, 3, 0xEE);
               setPixel(1, 4, 5, 6, 0xEE);
               g_pre.mutateMode = 12;
               call(side, raster(side), 0, 0, 2);
           });
    // Mutasi 13 reentransi di sink piksel pertama:
    // piksel bersarang i=10 menulis DST+0 dan
    // memajukan pDst, store luar menimpa DST+4,
    // piksel luar kedua DST+8.
    script(c,
           {"mutasi(mode=13)", "reentransi-kembali ret=1",
            "CRGBA::C1[sink](r=160,g=161,b=162,a=255,"
            "pDst=DST+0)",
            "state ctor=3 pixel=3 pDst=DST+12 fmt=18 "
            "dst=[0:a5000001,4:a5000000,8:a5000002]"},
           {"BADPTR"}, "w143 scanline reentransi",
           [&](int side) {
               setPixel(0, 1, 2, 3, 0xEE);
               setPixel(1, 4, 5, 6, 0xEE);
               setPixel(10, 160, 161, 162, 163);
               g_pre.mutateMode = 13;
               call(side, raster(side), 0, 0, 2);
           });
    // Dua panggilan: pDst berlanjut antar
    // panggilan, format diganti di antaranya.
    script(c,
           {"state ctor=1 pixel=1 pDst=DST+4 fmt=18 "
            "dst=[0:a5000000]",
            "format=00007f00",
            "state ctor=2 pixel=2 pDst=DST+8 fmt=127 "
            "dst=[0:a5000000,4:a5000001]"},
           {"BADPTR"}, "w143 scanline dua panggilan",
           [&](int side) {
               setPixel(0, 1, 2, 3, 0xEE);
               setPixel(1, 4, 5, 6, 0xEE);
               call(side, raster(side), 0, 0, 1);
               g_fix[side].raster[0x2E] = 0x7F;
               call(side, raster(side), 0, 1, 2);
           });
}

} // namespace wave143

// ------------------------------------------------------------- case
DT_TEST(wave143, w143_copy_camera_scanline,
        "_Z33CopyCameraRasterScanlineToTextureP8RwRasterijj") {
    using namespace wave143;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn)) return;
    runScanline(c, fn);
}
