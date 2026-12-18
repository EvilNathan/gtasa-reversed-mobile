// Differential A/B wave 141: audit ulang sisa
// sesudah wave140 menilai ulang dua kandidat
// bernama wave140 dan keduanya jujur --
// C3dMarker::DeleteMarkerObject (68, blanket
// C3dMarkers, TU source/game/Renderer/
// Marker3d.cpp) + Im2DRenderQuad (120, fungsi
// bebas, TU source/game/Renderer/
// RealTimeShadowFree.cpp) = 2 simbol, 188 byte,
// 2 badan, 2 case. HEAD 196334c (wave140),
// verified 12.636/18.265 (69,18%), cases 15.321.
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis):
// sisa belum-terklaim 1.343 baris / 1.319 nama
// unik / 891.600 byte, semuanya `reversed`;
// sesudah file ini 1.341 / 1.317 / 891.412,
// cases 15.321 -> 15.323. Rekonsiliasi: klaim
// DT_TEST menutup 16.922 baris (12.636 verified
// + 4.286 reversed menunggu lulus perangkat);
// sesudah file ini 16.924 (12.636 + 4.288).
// World/Streaming 197 -> 195. Case tak-terlihat
// regex (string-concatenation tanpa koma, temuan
// wave139) diperiksa ulang: hanya 4 case
// (jpeg_huffman_dct_helpers, wanted_crimes,
// generic_matrix_blend, w77_nv_texture);
// simbolnya yang masih belum terklaim regex
// hanya jpeg_fdct_float 444,
// jpeg_make_c_derived_tbl 644, dan
// NvCreateTextureFromHHDDSImage 432 -- tidak ada
// yang diklaim gelombang ini, dan kedua simbol
// di bawah tidak ada di case tak-terlihat mana
// pun. Tiap simbol tepat 1 baris ledger.
//
// Kenapa jujur, bukan gate/orkestrasi murni atau
// keluarga hindari: keduanya dipanggil literal
// langsung dan seluruh badan teramati persis di
// sink perekam GOT kedua DSO + fabrikasi
// marker/obj/frame per sisi. DeleteMarkerObject
// bukan traversal C3dMarkers (Place*/Render/
// Update/Init tidak diklaim): obj=m_pRwObject
// +0x50 dibaca dulu, m_nIdentifier+0x68=0,
// m_nStartTime+0x78=0, dword+0x60=0x101
// (m_nType=0x101, m_bIsUsed=m_bIsActive=0),
// frame=[obj+8] dimuat SEBELUM sink pertama,
// RpAtomicDestroy(obj) -> RwFrameDestroy(frame
// pramuat) -> m_pRwObject=0 sesudah kedua sink
// (sink melihat objPtr masih terisi). Tanpa cek
// null m_pRwObject (quirk: crash slot bebas,
// tidak diskrip). Im2DRenderQuad bukan
// RwIm2D/CFont pipeline: bangun 4 vertex
// RwOpenGLVertex stride 0x1C di stack
// (x,y,z,rhw,colour=0xFFFFFFFF,s,t) urutan
// tristrip (x1,y1),(x1,y2),(x2,y1),(x2,y2), UV
// (uv,uv),(uv,uv+1),(uv+1,uv),(uv+1,uv+1) dengan
// uv+1 satu fadd float, sink
// RwIm2DRenderPrimitive_BUGFIX(4,verts,4),
// hasil sink dibuang, kembali 1 tanpa syarat.
// Isi seberang sink (destroy RW sungguhan /
// render primitif) tidak diklaim.
//
// Bukti badan (TERAMATI disasm/dynsym/relokasi
// libGTASA.so ab39a4ce di samptest, alamat+
// ukuran sama ledger; hash terkunci 12527bfd
// BELUM TERBUKTI untuk rincian slot ini +
// kompilasi NDK clang -O2 -fPIC kedua TU rev:
// delete 68, quad 120 byte):
// - delete orig 0x6E7460: ldr x0,[this,#0x50];
//   mov w8,#0x101; str xzr [this,#0x68]; str wzr
//   [this,#0x78]; str w8,[this,#0x60]; ldr
//   x20,[x0,#8]; bl PLT RpAtomicDestroy (JUMP_SLOT
//   0x83DBB0); mov x0,x20; bl PLT RwFrameDestroy
//   (0x83E7A0); str xzr [this,#0x50]. Rev sama
//   persis modulo penjadwalan store sentinel
//   (semua store sebelum sink pertama, sink
//   melihat state sama).
// - quad orig 0x6DBE74: sub sp,#0x80; stp s0,s1
//   [sp]; stp s0,s3 [sp,#0x1c]; fmov s0,#1.0;
//   mov w8,#-1; fadd s0,s6,s0; w0=4; x1=sp; w2=4;
//   sisa vertex stp/str persis urutan di atas;
//   bl PLT RwIm2DRenderPrimitive_BUGFIX
//   (0x83E738); w0=1; ret. Rev sama persis modulo
//   penjadwalan/pilihan register fadd. Tanpa
//   divergensi terbukti, tanpa fix source.
// Sink GOT diganti perekam kedua DSO (rev dicoba
// nama rev_ + nama polos, semua slot bernama itu
// dipatch dan dipulihkan sesudah case, kode lain
// pemakai slot tidak jalan selama case; setup
// gagal eksplisit bila slot hilang di salah satu
// sisi atau fn orig bukan base+alamat ledger
// persis). Oracle log+state persis + model-check
// hadir/absen per skrip; vertex quad dicatat
// sebagai 7 kata hex per vertex (bit float
// persis, bukan desimal).
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit (sekali per skrip): 11 RpAtomicDestroy
// menimpa id/start/dword+0x60 dan m_pRwObject=
// OBJ2 (RwFrameDestroy tetap frame pramuat, store
// akhir menimpa obj=0, field lain bertahan); 12
// RpAtomicDestroy menimpa [obj+8]=FRAME2 (argumen
// RwFrameDestroy tetap FRAME pramuat --
// reload-vs-reuse); 13 RwFrameDestroy menimpa
// id/dword/m_pRwObject (obj ditimpa 0 sesudah
// sink, sisanya bertahan); 14 reentransi
// DeleteMarkerObject di RpAtomicDestroy (obj
// masih terisi saat masuk bersarang, destroy
// ganda teramati); 15 reentransi di
// RwFrameDestroy; 21 sink primitif menimpa kata
// vertex stack (badan tak membaca ulang, kembali
// tetap 1); 22 reentransi Im2DRenderQuad di sink
// primitif. Jadwal/reload lain tidak diskrip;
// preset sink hanya nilai kembali primitif yang
// dibuang klaim apa adanya.
//
// Yang ditolak gelombang ini: C3dMarkers::
// PlaceMarkerSet 72 (tail direct-bl PlaceMarker
// 2172 jalan asli, bukan sink GOT), LoadMarker
// 136 (forward direct-bl helper loadClump),
// PlaceMarkerCone 216 (direct-bl PlaceMarker +
// kamera global), C3dMarker::AddMarker 384 /
// Render 712 / UpdateZCoordinate 212 (banyak
// sink + global clump/timer, mahal), C3dMarkers::
// Update 128 (jujur potensial: m_angleDiamond +=
// ms_fTimeStep*5 lalu 32 marker m_aMarkerArray
// stride 0xB8, sink CMatrix::UpdateRW +
// RwFrameUpdateObjects -- tetapi fabrikasi array
// global 5.888 byte di-seed in-place kedua sisi,
// kandidat berikut, bukan termurah), Init 584 /
// Render 492 / PlaceMarker 2172 / draw-draw,
// jpeg_fdct_float 444 / jpeg_make_c_derived_tbl
// 644 (saudara case tak-terlihat, mahal), Models
// tersisa 20 baris jangan paksa, dan sisa daftar
// hindari wave39-140 utuh (CCheat, NVEvent/
// AppEventHandler/RsEventHandler, RwIm2D/CFont,
// jpeg controller/wrapper, deflate/trees,
// png_image, mpg123, OpenAL/OAL, NvAPKInit/Size/
// Close, RQ draw/texture-target-shader/rqInit/
// SwapBuffers, CdStream/CStreaming sebagai
// klaim, EmuRenderTarget/barstate/ImplShader/
// EmuShader/ES2Shader, InteriorShop/BreakObject/
// clouds/fluff, Rs*/skeleton, baintogl/basprigl,
// RQES2Texture/Shader, CGlass/C3dMarkers selain
// DeleteMarkerObject ini/CMirrors, im3dpipe,
// callback traversal Clump/Ped/Models,
// CustomBuilding gate, RwRenderState,
// OpenGLLights, CShadowCamera D1/D2,
// TextureDatabaseRuntime/Entry, PlantMgr/
// PostEffects/WaterLevel, CFileLoader, CAEAudio
// Hardware, p2core, MP3Bank, AEStream, ColStore/
// IplStore, Shopping, D0 deleting-dtor, CRope/
// CRopes, CCollision sisa, CAEPedSpeech,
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
// C3dMarker selain DeleteMarkerObject ini,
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
// kantong wave92-140 tuntas per simbol diambil).
// Kandidat berikutnya: audit ulang sisa 1.341
// ala wave92/111/114/117-141; bernama jujur
// terdekat C3dMarkers::Update 128 (fabrikasi
// array global, lihat di atas) untuk dinilai
// ulang, jpeg_fdct_float 444 +
// jpeg_make_c_derived_tbl 644 tetap kandidat
// mahal case tak-terlihat, Models tersisa 20
// baris jangan paksa. Simbol besar berikut
// tetap keluarga hindari: CCamera::CamControl
// 13048, NVEventJNIInit 8912, CCarCtrl::
// GenerateOneRandomCar 7656, CPlayerInfo::
// Process 7420, CCam::Process_FollowPed_SA
// 7152, CEscalator::Update 1988.
//
// Unchecked: m_pRwObject null/sentinel pada
// DeleteMarkerObject (orig+rev sama-sama
// men-deref [obj+8], crash -- tidak diskrip),
// marker null, isi seberang sink tidak diklaim.
// Slot GOT rev di DSO terkunci 12527bfd belum
// teruji (setup gagal eksplisit bila hilang),
// dynamic-init libdtrev dineuter infra,
// fabrikasi di-seed per skrip jadi tidak
// bergantung padanya.
//
// Klaim file ini: 2 simbol, 2 case, `reversed`,
// dipanggil literal di body case-nya:
//   w141_c3dmarker_delete_marker_object
//     _ZN9C3dMarker18DeleteMarkerObjectEv
//     0x6E7460
//   w141_im2d_render_quad
//     _Z14Im2DRenderQuadfffffff
//     0x6DBE74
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

namespace wave141 {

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
std::string hashBytes(const unsigned char* p, size_t n) {
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; ++i) {
        h ^= p[i];
        h *= 1099511628211ull;
    }
    return hex64(h);
}
float fbits(uint32_t v) {
    float f;
    std::memcpy(&f, &v, sizeof f);
    return f;
}

struct Fixture {
    alignas(8) unsigned char marker[0xB8];
    alignas(8) unsigned char obj[0x80];
    alignas(8) unsigned char frame[0x40];
    alignas(8) unsigned char obj2[0x80];
    alignas(8) unsigned char frame2[0x40];
};
alignas(8) static Fixture g_fix[2];
int g_side = 0;
int g_which = 0;
void* g_claimFn[2] = {nullptr, nullptr};

std::string tagPtr(const void* p) {
    if (!p) return "null";
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    if (v < 0x1000) return "null+" + num((long long)v);
    if (v >= 0x1000 && v < 0x1100)
        return "SENTINEL+" + num((long long)(v - 0x1000));
    Fixture& F = g_fix[g_side];
    auto region = [&](const void* base, size_t n,
                      const char* name) -> std::string {
        uintptr_t b = reinterpret_cast<uintptr_t>(base);
        if (v >= b && v <= b + n)
            return std::string(name) + "+" +
                   num((long long)(v - b));
        return "";
    };
    std::string s;
    if (!(s = region(F.marker, sizeof F.marker, "MARKER")).empty())
        return s;
    if (!(s = region(F.obj, sizeof F.obj, "OBJ")).empty()) return s;
    if (!(s = region(F.frame, sizeof F.frame, "FRAME")).empty())
        return s;
    if (!(s = region(F.obj2, sizeof F.obj2, "OBJ2")).empty())
        return s;
    if (!(s = region(F.frame2, sizeof F.frame2, "FRAME2")).empty())
        return s;
    return "BADPTR";
}

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    int primQueue[4] = {0, 0, 0, 0};
    int primIdx = 0;
};
Preset g_pre;
int g_atomicCount = 0, g_frameCount = 0, g_primCount = 0;

void seedBase(int side) {
    Fixture& F = g_fix[side];
    for (size_t i = 0; i < sizeof F.marker; ++i)
        F.marker[i] = (unsigned char)(0xA0 + i);
    for (size_t i = 0; i < sizeof F.obj; ++i)
        F.obj[i] = (unsigned char)(0x50 + i);
    for (size_t i = 0; i < sizeof F.frame; ++i)
        F.frame[i] = (unsigned char)(0x60 + i);
    for (size_t i = 0; i < sizeof F.obj2; ++i)
        F.obj2[i] = (unsigned char)(0x70 + i);
    for (size_t i = 0; i < sizeof F.frame2; ++i)
        F.frame2[i] = (unsigned char)(0x78 + i);
    wr<void*>(F.obj, 0x8, F.frame);
    wr<void*>(F.obj2, 0x8, F.frame2);
    wr<void*>(F.marker, 0x50, F.obj);
    wr<uint64_t>(F.marker, 0x68, 0x1122334455667788ull);
    wr<uint32_t>(F.marker, 0x78, 0xAABBCCDDu);
    wr<uint32_t>(F.marker, 0x60, 0xDEADBEEFu);
}
std::string markerFields() {
    Fixture& F = g_fix[g_side];
    return "id=" + hex64(rd<uint64_t>(F.marker, 0x68)) +
           ",start=" + hex32(rd<uint32_t>(F.marker, 0x78)) +
           ",dword=" + num(rd<uint32_t>(F.marker, 0x60)) +
           ",objPtr=" + tagPtr(rd<void*>(F.marker, 0x50));
}
void dumpState() {
    Fixture& F = g_fix[g_side];
    out("state atomic=" + num(g_atomicCount) +
        " frame=" + num(g_frameCount) +
        " prim=" + num(g_primCount) + " " + markerFields() +
        " objFrame=" + tagPtr(rd<void*>(F.obj, 0x8)) +
        " obj2Frame=" + tagPtr(rd<void*>(F.obj2, 0x8)) +
        " hash=" + hashBytes(F.marker, sizeof F.marker) + "/" +
        hashBytes(F.obj, sizeof F.obj) + "/" +
        hashBytes(F.frame, sizeof F.frame));
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali): lihat
// header 11-15 (delete), 21-22 (quad).
void maybeMutate(int atMode, void* verts) {
    if (g_pre.mutated || g_pre.mutateMode != atMode) return;
    g_pre.mutated = true;
    Fixture& F = g_fix[g_side];
    out("mutasi(mode=" + num(atMode) + ")");
    switch (atMode) {
    case 11:
        wr<uint64_t>(F.marker, 0x68, 0xA5A5A5A5A5A5A5A5ull);
        wr<uint32_t>(F.marker, 0x78, 0x5A5A5A5Au);
        wr<uint32_t>(F.marker, 0x60, 0x12345678u);
        wr<void*>(F.marker, 0x50, F.obj2);
        break;
    case 12:
        wr<void*>(F.obj, 0x8, F.frame2);
        break;
    case 13:
        wr<uint64_t>(F.marker, 0x68, 0xA5A5A5A5A5A5A5A5ull);
        wr<uint32_t>(F.marker, 0x60, 0x12345678u);
        wr<void*>(F.marker, 0x50, F.obj2);
        break;
    case 14:
    case 15:
        reinterpret_cast<void (*)(void*)>(g_claimFn[g_side])(
            F.marker);
        out("reentransi-kembali");
        break;
    case 21:
        if (verts) {
            wr<uint32_t>(verts, 0, 0xDEADBEEFu);
            wr<uint32_t>(verts, 0x1C * 3 + 0x18, 0xCAFEBABEu);
        }
        break;
    case 22: {
        using QuadFn = int (*)(float, float, float, float, float,
                               float, float);
        int r = reinterpret_cast<QuadFn>(g_claimFn[g_side])(
            9.0f, 8.0f, 7.0f, 6.0f, 0.75f, 0.25f, 2.0f);
        out("reentransi-kembali ret=" + num(r));
        break;
    }
    default:
        break;
    }
}
void rec_RpAtomicDestroy(void* obj) {
    ++g_atomicCount;
    out("RpAtomicDestroy[sink](obj=" + tagPtr(obj) + "," +
        markerFields() + ")");
    maybeMutate(11, nullptr);
    maybeMutate(12, nullptr);
    maybeMutate(14, nullptr);
}
void rec_RwFrameDestroy(void* frame) {
    ++g_frameCount;
    out("RwFrameDestroy[sink](frame=" + tagPtr(frame) + "," +
        markerFields() + ")");
    maybeMutate(13, nullptr);
    maybeMutate(15, nullptr);
}
int rec_RwIm2DRenderPrimitive(int prim, void* verts, int n) {
    ++g_primCount;
    int ret = g_pre.primIdx < 4 ? g_pre.primQueue[g_pre.primIdx++]
                                : 0;
    std::string line = "RwIm2DRenderPrimitive_BUGFIX[sink](prim=" +
                       num(prim) + ",n=" + num(n);
    if (!verts) {
        line += ",verts=null";
    } else {
        for (int i = 0; i < 4; ++i) {
            line += ",v" + num(i) + "=";
            for (int j = 0; j < 7; ++j) {
                if (j) line += ",";
                line += hex32(rd<uint32_t>(
                    verts, (size_t)i * 0x1C + (size_t)j * 4));
            }
        }
    }
    line += ")->" + num(ret);
    out(line);
    maybeMutate(21, verts);
    maybeMutate(22, verts);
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
    ~Sides() {
        for (auto& p : patches) p.restore();
    }
};

bool setup(dt::Ctx& c, Sides& s, void* fn[2], int which) {
    g_which = which;
    const char* mangled =
        which == 0 ? "_ZN9C3dMarker18DeleteMarkerObjectEv"
                   : "_Z14Im2DRenderQuadfffffff";
    const uintptr_t ledgerAddr =
        which == 0 ? 0x6E7460u : 0x6DBE74u;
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
              reinterpret_cast<uintptr_t>(fn[0]) == base + ledgerAddr;
    c.check(ok, which == 0
                    ? "w141 orig DeleteMarkerObject alamat ledger"
                    : "w141 orig Im2DRenderQuad alamat ledger");
    if (!ok) return false;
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
    if (which == 0) {
        patchBoth("_Z15RpAtomicDestroyP8RpAtomic",
                  reinterpret_cast<void*>(&rec_RpAtomicDestroy),
                  "w141 slot GOT RpAtomicDestroy");
        patchBoth("_Z14RwFrameDestroyP7RwFrame",
                  reinterpret_cast<void*>(&rec_RwFrameDestroy),
                  "w141 slot GOT RwFrameDestroy");
    } else {
        patchBoth(
            "_Z28RwIm2DRenderPrimitive_BUGFIX15RwPrimitiveTypeP14"
            "RwOpenGLVertexi",
            reinterpret_cast<void*>(&rec_RwIm2DRenderPrimitive),
            "w141 slot GOT RwIm2DRenderPrimitive_BUGFIX");
    }
    c.check(ok, which == 0 ? "w141 GOT patch delete"
                           : "w141 GOT patch quad");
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
        g_atomicCount = g_frameCount = g_primCount = 0;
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

void runDelete(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side) {
        reinterpret_cast<void (*)(void*)>(fn[side])(
            g_fix[side].marker);
        out("kembali");
        dumpState();
    };
    // Dasar: id/start/dword dibersihkan sebelum
    // sink, objPtr masih terisi di kedua sink,
    // frame pramuat, obj=0 sesudah kedua sink.
    script(c,
           {"RpAtomicDestroy[sink](obj=OBJ+0,"
            "id=0000000000000000,start=00000000,dword=257,"
            "objPtr=OBJ+0)",
            "RwFrameDestroy[sink](frame=FRAME+0,"
            "id=0000000000000000,start=00000000,dword=257,"
            "objPtr=OBJ+0)",
            "state atomic=1 frame=1 prim=0 "
            "id=0000000000000000,start=00000000,dword=257,"
            "objPtr=null objFrame=FRAME+0"},
           {"BADPTR", "RwIm2DRenderPrimitive_BUGFIX[sink]"},
           "w141 delete dasar", [&](int side) { call(side); });
    // Frame null/sentinel diteruskan apa adanya
    // (badan tak men-deref frame).
    script(c,
           {"RwFrameDestroy[sink](frame=null,",
            "RwFrameDestroy[sink](frame=SENTINEL+0,",
            "state atomic=2 frame=2", "objPtr=null"},
           {"BADPTR"}, "w141 delete frame null sentinel",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.obj, 0x8, nullptr);
               call(side);
               seedBase(side);
               wr<void*>(F.obj, 0x8,
                         reinterpret_cast<void*>(uintptr_t(0x1000)));
               call(side);
           });
    // Pakai ulang: objek kedua sesudah seed ulang
    // field, destroy berurutan OBJ2/FRAME2.
    script(c,
           {"RpAtomicDestroy[sink](obj=OBJ2+0,",
            "RwFrameDestroy[sink](frame=FRAME2+0,",
            "state atomic=2 frame=2", "objPtr=null"},
           {"BADPTR"}, "w141 delete pakai ulang",
           [&](int side) {
               Fixture& F = g_fix[side];
               call(side);
               wr<void*>(F.marker, 0x50, F.obj2);
               wr<uint64_t>(F.marker, 0x68, 42);
               wr<uint32_t>(F.marker, 0x78, 7);
               wr<uint32_t>(F.marker, 0x60, 3);
               call(side);
           });
    // Mutasi 11: field+objPtr ditimpa di
    // RpAtomicDestroy; frame tetap pramuat, store
    // akhir obj=0, field mutasi bertahan.
    script(c,
           {"mutasi(mode=11)",
            "RwFrameDestroy[sink](frame=FRAME+0,"
            "id=a5a5a5a5a5a5a5a5,start=5a5a5a5a,"
            "dword=305419896,objPtr=OBJ2+0)",
            "id=a5a5a5a5a5a5a5a5,start=5a5a5a5a,"
            "dword=305419896,objPtr=null"},
           {"BADPTR", "frame=FRAME2+0"},
           "w141 delete mutasi atomic",
           [&](int side) {
               g_pre.mutateMode = 11;
               call(side);
           });
    // Mutasi 12: [obj+8] ditimpa di sink pertama;
    // argumen frame tetap pramuat (reload-vs-reuse).
    script(c,
           {"mutasi(mode=12)",
            "RwFrameDestroy[sink](frame=FRAME+0,",
            "objFrame=FRAME2+0", "objPtr=null"},
           {"BADPTR", "frame=FRAME2+0"},
           "w141 delete mutasi frame ptr",
           [&](int side) {
               g_pre.mutateMode = 12;
               call(side);
           });
    // Mutasi 13: field+objPtr ditimpa di
    // RwFrameDestroy; store obj=0 sesudah sink.
    script(c,
           {"mutasi(mode=13)",
            "id=a5a5a5a5a5a5a5a5,start=00000000,"
            "dword=305419896,objPtr=null",
            "state atomic=1 frame=1"},
           {"BADPTR"}, "w141 delete mutasi frame",
           [&](int side) {
               g_pre.mutateMode = 13;
               call(side);
           });
    // Mutasi 14: reentransi di RpAtomicDestroy
    // (obj masih terisi, destroy ganda).
    script(c,
           {"mutasi(mode=14)", "reentransi-kembali",
            "state atomic=2 frame=2", "objPtr=null"},
           {"BADPTR"}, "w141 delete reentransi atomic",
           [&](int side) {
               g_pre.mutateMode = 14;
               call(side);
           });
    // Mutasi 15: reentransi di RwFrameDestroy.
    script(c,
           {"mutasi(mode=15)", "reentransi-kembali",
            "state atomic=2 frame=2", "objPtr=null"},
           {"BADPTR"}, "w141 delete reentransi frame",
           [&](int side) {
               g_pre.mutateMode = 15;
               call(side);
           });
}

void runQuad(dt::Ctx& c, void* fn[2]) {
    using QuadFn = int (*)(float, float, float, float, float, float,
                           float);
    auto call = [&](int side, float x1, float y1, float x2,
                    float y2, float z, float rhw, float uv) {
        int r = reinterpret_cast<QuadFn>(fn[side])(x1, y1, x2, y2, z,
                                                   rhw, uv);
        out("kembali ret=" + num(r));
        dumpState();
    };
    // Dasar: urutan tristrip + UV persis bit,
    // colour ffffffff, prim=4 n=4, kembali 1.
    script(c,
           {"RwIm2DRenderPrimitive_BUGFIX[sink](prim=4,n=4,"
            "v0=3fc00000,40200000,3e800000,3f000000,ffffffff,"
            "3e000000,3e000000,"
            "v1=3fc00000,40900000,3e800000,3f000000,ffffffff,"
            "3e000000,3f900000,"
            "v2=40600000,40200000,3e800000,3f000000,ffffffff,"
            "3f900000,3e000000,"
            "v3=40600000,40900000,3e800000,3f000000,ffffffff,"
            "3f900000,3f900000)->0",
            "kembali ret=1", "state atomic=0 frame=0 prim=1"},
           {"BADPTR", "RpAtomicDestroy[sink]"},
           "w141 quad dasar", [&](int side) {
               call(side, 1.5f, 2.5f, 3.5f, 4.5f, 0.25f, 0.5f,
                    0.125f);
           });
    // Hasil sink dibuang: -7/12345 tetap kembali
    // 1; uv=-1 -> uv+1=+0; -0.0 dipertahankan.
    script(c,
           {"v0=80000000,bfc00000,be800000,3f800000,ffffffff,"
            "bf800000,bf800000",
            "v3=00000000,40000000,be800000,3f800000,ffffffff,"
            "00000000,00000000)->-7",
            ")->12345", "kembali ret=1", "prim=2"},
           {"BADPTR"}, "w141 quad hasil sink dibuang",
           [&](int side) {
               g_pre.primQueue[0] = -7;
               g_pre.primQueue[1] = 12345;
               call(side, -0.0f, -1.5f, 0.0f, 2.0f, -0.25f, 1.0f,
                    -1.0f);
               call(side, -0.0f, -1.5f, 0.0f, 2.0f, -0.25f, 1.0f,
                    -1.0f);
           });
    // Bit ekstrem diteruskan: NaN payload/inf/
    // denormal di koordinat, uv=inf -> uv+1=inf;
    // uv=NaN hanya A/B sama (payload fadd tak
    // di-model-check).
    script(c,
           {"v0=7fc00001,7f800000,ffc12345,00000000,ffffffff,"
            "7f800000,7f800000",
            "v2=00000001,ff800000,ffc12345,00000000,ffffffff,"
            "7f800000,7f800000",
            "kembali ret=1", "prim=2"},
           {"BADPTR"}, "w141 quad bit ekstrem",
           [&](int side) {
               call(side, fbits(0x7fc00001u), fbits(0x7f800000u),
                    fbits(0x00000001u), fbits(0xff800000u),
                    fbits(0xffc12345u), 0.0f, fbits(0x7f800000u));
               call(side, 1.0f, 2.0f, 3.0f, 4.0f, 0.5f, 0.25f,
                    fbits(0x7fc00001u));
           });
    // uv besar: 2^24+1 membulat ke 2^24 persis.
    script(c,
           {"v0=3f800000,40000000,3f000000,3e800000,ffffffff,"
            "4b800000,4b800000",
            "v3=40400000,40800000,3f000000,3e800000,ffffffff,"
            "4b800000,4b800000",
            "kembali ret=1"},
           {"BADPTR"}, "w141 quad uv besar",
           [&](int side) {
               call(side, 1.0f, 2.0f, 3.0f, 4.0f, 0.5f, 0.25f,
                    16777216.0f);
           });
    // Mutasi 21: sink menimpa vertex stack; badan
    // tak membaca ulang, kembali tetap 1.
    script(c,
           {"mutasi(mode=21)", "kembali ret=1", "prim=1"},
           {"BADPTR"}, "w141 quad mutasi vertex",
           [&](int side) {
               g_pre.mutateMode = 21;
               call(side, 1.5f, 2.5f, 3.5f, 4.5f, 0.25f, 0.5f,
                    0.125f);
           });
    // Mutasi 22: reentransi quad di sink (argumen
    // bersarang 9,8,7,6 uv=2 -> uv+1=3).
    script(c,
           {"mutasi(mode=22)",
            "v0=41100000,41000000,3f400000,3e800000,ffffffff,"
            "40000000,40000000",
            "v3=40e00000,40c00000,3f400000,3e800000,ffffffff,"
            "40400000,40400000",
            "reentransi-kembali ret=1", "kembali ret=1",
            "prim=2"},
           {"BADPTR"}, "w141 quad reentransi",
           [&](int side) {
               g_pre.mutateMode = 22;
               call(side, 1.5f, 2.5f, 3.5f, 4.5f, 0.25f, 0.5f,
                    0.125f);
           });
}

} // namespace wave141

// ------------------------------------------------------------- case
DT_TEST(wave141, w141_c3dmarker_delete_marker_object,
        "_ZN9C3dMarker18DeleteMarkerObjectEv") {
    using namespace wave141;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn, 0)) return;
    runDelete(c, fn);
}
DT_TEST(wave141, w141_im2d_render_quad,
        "_Z14Im2DRenderQuadfffffff") {
    using namespace wave141;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn, 1)) return;
    runQuad(c, fn);
}
