// Differential A/B wave 145: audit ulang sisa
// sesudah wave144 menilai ulang kandidat bernama
// wave144 per sink/state dan jujur --
// RwGrabScreen (140, fungsi bebas, TU asal
// Core/Main.cpp, rev source/game/Core/
// MainFree.cpp) = 1 simbol, 140 byte, 1 badan,
// 1 case. HEAD 6903189 (wave144), verified
// 12.636/18.265 (69,18%), cases 15.326.
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis):
// sisa belum-terklaim 1.338 baris / 1.314 nama
// unik / 890.856 byte, semuanya `reversed`;
// sesudah file ini 1.337 / 1.313 / 890.716,
// cases 15.326 -> 15.327. Rekonsiliasi: klaim
// DT_TEST menutup 16.927 baris (12.636 verified
// + 4.291 reversed menunggu lulus perangkat);
// sesudah file ini 16.928 (12.636 + 4.292).
// Case tak-terlihat regex (string-concatenation
// tanpa koma, temuan wave139) diperiksa ulang:
// hanya 4 case (jpeg_huffman_dct_helpers,
// wanted_crimes, generic_matrix_blend,
// w77_nv_texture); simbolnya yang masih belum
// terklaim regex hanya jpeg_fdct_float 444,
// jpeg_make_c_derived_tbl 644, dan
// NvCreateTextureFromHHDDSImage 432 -- tidak ada
// yang diklaim gelombang ini, dan simbol di
// bawah tidak ada di case tak-terlihat mana pun.
// Simbol tepat 1 baris ledger.
//
// Kenapa jujur, bukan gate/orkestrasi murni atau
// keluarga hindari: dipanggil literal langsung
// dan seluruh badan teramati persis di sink
// perekam GOT kedua DSO + fabrikasi kamera/
// image/nama per sisi. Bukan orkestrasi Main:
// badan tidak menyentuh state/global Main sama
// sekali, hanya utilitas screenshot bebas --
// image = RsGrabScreen(camera); image null ->
// kembali 0 tanpa menyentuh filename (filename
// null aman pada cabang ini, diskrip); selain
// itu strcpy(buf, filename) ke buffer stack ->
// ok = RtBMPImageWrite(image, buf) != 0 ->
// RwImageDestroy(image) -> kembali ok (0/1,
// nilai sink lain termasuk negatif/2/INT32_MIN
// jadi 1). Kamera tidak pernah di-deref badan
// (kamera null diteruskan ke sink, diskrip).
// Tanpa cek null filename pada cabang image
// ada (quirk: crash di strcpy, tidak diskrip);
// buf stack tanpa cek panjang (orig ruang buf
// sp+8..canary sp+0x108 = 256 byte, rev
// buf[264] -- ambang overflow beda di wilayah
// UB, tidak diskrip; batas aman bersama 255
// persis diskrip). Isi seberang sink
// (RsGrabScreen/RtBMPImageWrite/RwImageDestroy
// sungguhan) tidak diklaim -- perekam strcpy
// menerapkan semantik libc persis (salin +
// NUL, kembali dst; hasil kembali tidak dibaca
// badan), perekam lain hanya mencatat tag
// fabrikasi + byte persis dan mengembalikan
// preset, jadi yang teramati adalah argumen/
// urutan/konversi badan klaim.
//
// Bukti badan (TERAMATI disasm/dynsym/relokasi
// libGTASA.so ab39a4ce di samptest, alamat+
// ukuran sama ledger; hash terkunci 12527bfd
// BELUM TERBUKTI untuk rincian slot ini +
// kompilasi NDK clang -O2 -fPIC TU rev
// MainFree.cpp: badan 0x6C byte, setara):
// orig 0x4D7B8C: frame 0x140, canary, filename
// x20; bl PLT RsGrabScreen (JUMP_SLOT
// 0x847968, _Z12RsGrabScreenP8RwCamera), cbz
// image -> w20=0; strcpy(sp+8, filename)
// (JUMP_SLOT 0x846CD8), RtBMPImageWrite(image,
// sp+8) (0x846DD8, _Z15RtBMPImageWriteP7RwImage
// PKc), cmp x0,#0, cset w20,ne, RwImageDestroy
// (image) (0x848798, _Z14RwImageDestroyP7RwImage),
// kembali w20. Rev sama persis modulo canary
// (rev tanpa stack-protector pada kompilasi
// pembanding) dan cmp w0 vs cmp x0 (preset
// perekam int32 sesuai ABI RwBool, bit atas
// tidak diskrip) -- urutan sink/store identik.
// Tanpa divergensi terbukti pada wilayah
// terdefinisi, tanpa fix source (kapasitas buf
// 256 vs 264 di atas wilayah UB saja).
// Sink GOT diganti perekam kedua DSO (rev dicoba
// nama rev_ + nama polos, semua slot bernama itu
// dipatch dan dipulihkan sesudah case, kode lain
// pemakai slot tidak jalan selama case; kode
// test sendiri tidak memakai strcpy selama
// case; setup gagal eksplisit bila slot hilang
// atau fn orig bukan base+alamat ledger
// persis). Asimetri dinyatakan: alamat buf
// stack + fabrikasi kamera/image/nama berbeda
// antar sisi secara inheren, perekam hanya
// mencatat tag CAM/IMAGE/BUF + byte persis
// (escape; nama panjang len+hash+kepala/ekor).
// Oracle log+state persis + model-check
// hadir/absen per skrip. Preset sink antrean
// per skrip, ditangkap perekam saat masuk
// sebelum mutasi (hasil luar tidak digeser
// panggilan bersarang).
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit (sekali per skrip): 11 di
// RsGrabScreen pertama: filename diganti
// sebelum strcpy (buf hasil mutasi); 12 di
// strcpy pertama: filename diganti sebelum
// salin perekam (buf hasil mutasi); 16 di
// strcpy pertama: NUL disisipkan di tengah
// filename sebelum salin (buf terpotong); 13
// di RtBMPImageWrite pertama: filename diganti
// sesudah buf tersalin (buf tetap asli, state
// nama berubah); 17 di RwImageDestroy pertama:
// filename diganti (tanpa efek ke kembali);
// 14 reentransi klaim di RtBMPImageWrite
// pertama (panggilan bersarang penuh sebelum
// destroy luar, hasil bersarang dicatat); 15
// reentransi klaim di RsGrabScreen pertama
// (bersarang selesai sebelum strcpy luar).
// Jadwal/reload lain tidak diskrip.
//
// Yang ditolak gelombang ini:
// CEntity::UpdateRpHAnim 80 /
// PreRenderForGlassWindow 84 (metode state
// Entity), CWaterLevel::Shutdown 96 (state
// tekstur global), HDEmptyOutputBuffer 100 /
// HDFillInputBuffer 104 (callback jpeg +
// handle global + buffer 0x32000),
// SetIfInteriorIplIsRequired 108 (IplStore),
// CProjectileInfo::RemoveNotAdd 112 (dispatch
// Projectile), JPegCompressScreenToFile 120 /
// ToBuffer 128 (direct-bl JPegCompressScreen
// se-TU), BufferFillInputBuffer 128 (memcpy
// 0x32000), C3dMarkers::LoadMarker 136
// (streaming + vtable), CShadows::
// SetRenderModeForShadowType 148 (dispatch
// render-state murni), SetTargetCoords 156
// (EmuRenderTarget + gradeBlur),
// ClumpAtomicGtaStreamRead 268 (8 sink stream),
// CDecisionMakerTypes::LoadEventIndices 288
// (sink file + sscanf tanpa cek batas, ditolak
// wave144 tanpa alasan baru), WorldSectorRender
// 304 (traversal callback, ditolak wave144
// tanpa alasan baru), HeapFreeBlocksNewEntry
// 220 (p2core), MOB_ConfigValueStr_KeyStr 200
// (OpenAL), CreateCarColourTexture 248
// (CFileLoader), saudara SetCustomCarPlateCB
// 56 + AfterUpgradeCB 52 (traversal murni,
// ditolak wave127), CObject::CObject C1/C2 64
// (gate: base ctor PLT + direct-bl Init),
// CHud::Initialise 244 / RenderEffects 236 /
// Render2dStuff 296 / FrontendIdle 304
// (orkestrasi sink murni), CPedStats::
// Initialise 144 (direct-bl LoadPedStats/
// LoadDefaultDecisionMaker), FurnitureManager
// _c::Init 184 (loop pool + direct-bl
// LoadFurniture), _CalcDistanceSqrToEntity 184
// (PlantMgr, wave138),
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
// wave39-144 utuh (CCheat, NVEvent/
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
// ColStore/IplStore, Shopping, D0
// deleting-dtor, CRope/CRopes, CCollision sisa,
// CAEPedSpeech, Interior_c/Group, CPlayerInfo,
// Fire/Projectile/Coronas/InteriorOffice, Main/
// Entity/Renderer/World selain utilitas bebas
// ini, Roadsign/MobileMenu, nested Init/Fx
// Init, loader Init_overlay, sisa besar
// CObject/CCarCtrl/CCamera/CCam/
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
// kantong wave92-144 tuntas per simbol diambil).
// Kandidat berikutnya: audit ulang sisa 1.337
// ala wave92/111/114/117-145;
// SetRenderModeForShadowType 148 /
// SetTargetCoords 156 / ClumpAtomicGtaStreamRead
// 268 dinilai ulang per sink/state,
// LoadEventIndices 288 / WorldSectorRender 304
// tetap ditolak tanpa alasan baru,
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
// Unchecked: filename null saat image ada
// (orig+rev sama-sama crash di strcpy -- tidak
// diskrip), filename melebihi 255 (overflow
// buf stack/canary -- tidak diskrip), isi
// seberang sink tidak diklaim. Slot GOT rev di
// DSO terkunci 12527bfd belum teruji (setup
// gagal eksplisit bila hilang), dynamic-init
// libdtrev dineuter infra, fabrikasi di-seed
// per skrip jadi tidak bergantung padanya.
//
// Klaim file ini: 1 simbol, 1 case, `reversed`,
// dipanggil literal di body case-nya:
//   w145_rw_grab_screen
//     _Z12RwGrabScreenP8RwCameraPc
//     0x4D7B8C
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

namespace wave145 {

constexpr size_t kNameSize = 0x400;
constexpr size_t kObjSize = 0x100;

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string hex64(uint64_t v) {
    char buf[24];
    std::snprintf(buf, sizeof buf, "%016llx",
                  (unsigned long long)v);
    return buf;
}
std::string escapeBytes(const unsigned char* p, size_t n) {
    std::string s = "\"";
    for (size_t i = 0; i < n; ++i) {
        unsigned char ch = p[i];
        if (ch == '\n') s += "\\n";
        else if (ch == '\r') s += "\\r";
        else if (ch == '\t') s += "\\t";
        else if (ch == '"') s += "\\\"";
        else if (ch == '\\') s += "\\\\";
        else if (ch >= 0x20 && ch <= 0x7E) s += (char)ch;
        else {
            char buf[8];
            std::snprintf(buf, sizeof buf, "\\x%02x", ch);
            s += buf;
        }
    }
    return s + "\"";
}
size_t cstrLen(const char* p) {
    size_t n = 0;
    while (p[n]) ++n;
    return n;
}
std::string hashBytes(const unsigned char* p, size_t n) {
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; ++i) {
        h ^= p[i];
        h *= 1099511628211ull;
    }
    return hex64(h);
}
// String panjang: len+hash+kepala/ekor persis.
std::string describe(const char* p) {
    size_t n = cstrLen(p);
    const unsigned char* u =
        reinterpret_cast<const unsigned char*>(p);
    if (n <= 64) return escapeBytes(u, n);
    return "len=" + num((long long)n) +
           " hash=" + hashBytes(u, n) +
           " head=" + escapeBytes(u, 16) +
           " tail=" + escapeBytes(u + n - 16, 16);
}

alignas(8) static unsigned char g_cam[2][kObjSize];
alignas(8) static unsigned char g_image[2][kObjSize];
alignas(8) static unsigned char g_name[2][kNameSize];
alignas(8) static unsigned char g_camNested[kObjSize];
alignas(8) static unsigned char g_imageNested[kObjSize];
alignas(8) static unsigned char g_nameNested[kNameSize];
int g_side = 0;
void* g_claimFn[2] = {nullptr, nullptr};

struct Preset {
    // Antrean hasil RsGrabScreen: 0=null,
    // 1=IMAGE sisi ini, 2=IMAGE-NESTED.
    std::vector<int> grabQueue;
    size_t grabIdx = 0;
    // Antrean hasil RtBMPImageWrite (int32).
    std::vector<int32_t> bmpQueue;
    size_t bmpIdx = 0;
    int mutateMode = 0;
    bool mutated = false;
};
Preset g_pre;
int g_grabCount = 0, g_strcpyCount = 0, g_bmpCount = 0,
    g_destroyCount = 0;

std::string tag(const void* p) {
    if (!p) return "null";
    if (p == g_cam[g_side]) return "CAM";
    if (p == g_camNested) return "CAM-NESTED";
    if (p == g_image[g_side]) return "IMAGE";
    if (p == g_imageNested) return "IMAGE-NESTED";
    return "asing";
}
void seedName(int side, const std::string& content) {
    std::memset(g_name[side], 0, kNameSize);
    std::memcpy(g_name[side], content.data(),
                content.size() + 1);
}
void dumpState() {
    out("state grab=" + num(g_grabCount) +
        " strcpy=" + num(g_strcpyCount) +
        " bmp=" + num(g_bmpCount) +
        " destroy=" + num(g_destroyCount) +
        " nama=" + describe((const char*)g_name[g_side]) +
        " hashNama=" + hashBytes(g_name[g_side], kNameSize));
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali): lihat
// header 11-17. Preset ditangkap saat masuk,
// sebelum mutasi.
void maybeMutate(int atMode) {
    if (g_pre.mutated || g_pre.mutateMode != atMode) return;
    g_pre.mutated = true;
    unsigned char* s = g_name[g_side];
    out("mutasi(mode=" + num(atMode) + ")");
    switch (atMode) {
    case 11: // di RsGrabScreen: nama diganti
    case 12: // di strcpy sebelum salin
    case 13: // di RtBMP sesudah buf tersalin
    case 17: { // di RwImageDestroy
        const char* repl = "mut.bmp";
        std::memset(s, 0, kNameSize);
        std::memcpy(s, repl, cstrLen(repl) + 1);
        break;
    }
    case 16: // NUL di tengah nama sebelum salin
        s[2] = 0;
        break;
    case 14: // reentransi di RtBMPImageWrite
    case 15: { // reentransi di RsGrabScreen
        const char* inner = "nested.bmp";
        std::memset(g_nameNested, 0, kNameSize);
        std::memcpy(g_nameNested, inner,
                    cstrLen(inner) + 1);
        using Fn = int32_t (*)(void*, char*);
        int32_t ret = reinterpret_cast<Fn>(g_claimFn[g_side])(
            g_camNested, (char*)g_nameNested);
        out("reentransi-kembali ret=" + num(ret));
        break;
    }
    default:
        break;
    }
}
void* rec_grab(void* camera) {
    ++g_grabCount;
    int preset = g_pre.grabIdx < g_pre.grabQueue.size()
                     ? g_pre.grabQueue[g_pre.grabIdx++]
                     : 0;
    out("RsGrabScreen[sink](camera=" + tag(camera) +
        ",preset=" + num(preset) + ")");
    maybeMutate(11);
    maybeMutate(15);
    if (preset == 1) return g_image[g_side];
    if (preset == 2) return g_imageNested;
    return nullptr;
}
char* rec_strcpy(char* dst, const char* src) {
    ++g_strcpyCount;
    out("strcpy[sink](dst=BUF,src=" + describe(src) + ")");
    maybeMutate(12);
    maybeMutate(16);
    size_t i = 0;
    while (src[i]) { dst[i] = src[i]; ++i; }
    dst[i] = 0;
    return dst;
}
int32_t rec_bmp(void* image, const char* filename) {
    ++g_bmpCount;
    int32_t preset = g_pre.bmpIdx < g_pre.bmpQueue.size()
                         ? g_pre.bmpQueue[g_pre.bmpIdx++]
                         : 0;
    out("RtBMPImageWrite[sink](image=" + tag(image) +
        ",nama=" + describe(filename) +
        ",preset=" + num(preset) + ")");
    maybeMutate(13);
    maybeMutate(14);
    return preset;
}
void rec_destroy(void* image) {
    ++g_destroyCount;
    out("RwImageDestroy[sink](image=" + tag(image) + ")");
    maybeMutate(17);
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

bool setup(dt::Ctx& c, Sides& s, void* fn[2]) {
    const char* mangled = "_Z12RwGrabScreenP8RwCameraPc";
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
              reinterpret_cast<uintptr_t>(fn[0]) == base + 0x4D7B8Cu;
    c.check(ok, "w145 orig RwGrabScreen alamat ledger");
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
    patchBoth({"_Z12RsGrabScreenP8RwCamera"},
              reinterpret_cast<void*>(&rec_grab),
              "w145 slot GOT RsGrabScreen");
    patchBoth({"strcpy"}, reinterpret_cast<void*>(&rec_strcpy),
              "w145 slot GOT strcpy");
    patchBoth({"_Z15RtBMPImageWriteP7RwImagePKc"},
              reinterpret_cast<void*>(&rec_bmp),
              "w145 slot GOT RtBMPImageWrite");
    patchBoth({"_Z14RwImageDestroyP7RwImage"},
              reinterpret_cast<void*>(&rec_destroy),
              "w145 slot GOT RwImageDestroy");
    c.check(ok, "w145 GOT patch grab-screen");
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
        g_grabCount = g_strcpyCount = g_bmpCount =
            g_destroyCount = 0;
        std::memset(g_cam[side], 0xC0 + side, kObjSize);
        std::memset(g_image[side], 0x10 + side, kObjSize);
        std::memset(g_camNested, 0xC9, kObjSize);
        std::memset(g_imageNested, 0x19, kObjSize);
        std::memset(g_name[side], 0, kNameSize);
        std::memset(g_nameNested, 0, kNameSize);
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

void runGrabScreen(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side, const std::string& content,
                    bool nullName = false, bool nullCam = false) {
        seedName(side, content);
        using Fn = int32_t (*)(void*, char*);
        int32_t ret = reinterpret_cast<Fn>(fn[side])(
            nullCam ? nullptr : (void*)g_cam[side],
            nullName ? nullptr : (char*)g_name[side]);
        out("kembali ret=" + num(ret));
        dumpState();
    };
    // Grab null: kembali 0, filename tidak
    // disentuh (null pun aman pada cabang ini).
    script(c,
           {"RsGrabScreen[sink](camera=CAM,preset=0)",
            "kembali ret=0",
            "state grab=2 strcpy=0 bmp=0 destroy=0"},
           {"strcpy[sink]", "RtBMPImageWrite[sink]",
            "RwImageDestroy[sink]"},
           "w145 grab null", [&](int side) {
               g_pre.grabQueue = {0, 0};
               call(side, "a.bmp");
               call(side, "b.bmp", true);
           });
    // Dasar: urutan grab/strcpy/bmp/destroy,
    // buf = nama persis, kembali 1.
    script(c,
           {"RsGrabScreen[sink](camera=CAM,preset=1)",
            "strcpy[sink](dst=BUF,src=\"shot.bmp\")",
            "RtBMPImageWrite[sink](image=IMAGE,"
            "nama=\"shot.bmp\",preset=1)",
            "RwImageDestroy[sink](image=IMAGE)",
            "kembali ret=1",
            "state grab=1 strcpy=1 bmp=1 destroy=1"},
           {}, "w145 grab dasar", [&](int side) {
               g_pre.grabQueue = {1};
               g_pre.bmpQueue = {1};
               call(side, "shot.bmp");
           });
    // Konversi hasil bmp != 0: 0->0, 2/-1/
    // INT32_MIN/INT32_MAX -> 1; destroy selalu.
    script(c,
           {"preset=0)", "preset=2)", "preset=-1)",
            "preset=-2147483648)", "preset=2147483647)",
            "state grab=5 strcpy=5 bmp=5 destroy=5"},
           {}, "w145 grab konversi bmp", [&](int side) {
               g_pre.grabQueue = {1, 1, 1, 1, 1};
               g_pre.bmpQueue = {0, 2, -1, INT32_MIN,
                                 INT32_MAX};
               call(side, "a.bmp");
               call(side, "a.bmp");
               call(side, "a.bmp");
               call(side, "a.bmp");
               call(side, "a.bmp");
           });
    // Kamera null diteruskan apa adanya; nama
    // kosong, byte tinggi/kontrol, dan batas
    // aman bersama 255 persis.
    script(c,
           {"RsGrabScreen[sink](camera=null,preset=1)",
            "nama=\"\"",
            "nama=\"\\x01\\x80\\xff.bmp\"",
            "nama=len=255",
            "state grab=4 strcpy=4 bmp=4 destroy=4"},
           {}, "w145 grab kamera null + nama batas",
           [&](int side) {
               g_pre.grabQueue = {1, 1, 1, 1};
               g_pre.bmpQueue = {1, 1, 1, 1};
               call(side, "x.bmp", false, true);
               call(side, "");
               std::string hi = std::string("\x01\x80\xff", 3) +
                                ".bmp";
               call(side, hi);
               call(side, std::string(251, 'a') + ".bmp");
           });
    // Mutasi 11 di RsGrabScreen pertama: nama
    // diganti sebelum strcpy.
    script(c,
           {"mutasi(mode=11)",
            "strcpy[sink](dst=BUF,src=\"mut.bmp\")",
            "nama=\"mut.bmp\""},
           {"src=\"asli.bmp\""}, "w145 grab mutasi grab",
           [&](int side) {
               g_pre.grabQueue = {1};
               g_pre.bmpQueue = {1};
               g_pre.mutateMode = 11;
               call(side, "asli.bmp");
           });
    // Mutasi 12 di strcpy pertama: nama diganti
    // sebelum salin perekam.
    script(c,
           {"mutasi(mode=12)",
            "strcpy[sink](dst=BUF,src=\"asli.bmp\")",
            "RtBMPImageWrite[sink](image=IMAGE,"
            "nama=\"mut.bmp\",preset=1)"},
           {"nama=\"asli.bmp\""}, "w145 grab mutasi strcpy",
           [&](int side) {
               g_pre.grabQueue = {1};
               g_pre.bmpQueue = {1};
               g_pre.mutateMode = 12;
               call(side, "asli.bmp");
           });
    // Mutasi 16 NUL di tengah nama saat strcpy:
    // buf terpotong di NUL.
    script(c,
           {"mutasi(mode=16)",
            "RtBMPImageWrite[sink](image=IMAGE,"
            "nama=\"ab\",preset=1)"},
           {"nama=\"abcd.bmp\""}, "w145 grab mutasi NUL",
           [&](int side) {
               g_pre.grabQueue = {1};
               g_pre.bmpQueue = {1};
               g_pre.mutateMode = 16;
               call(side, "abcd.bmp");
           });
    // Mutasi 13 di RtBMP pertama: nama diganti
    // sesudah buf tersalin (buf tetap asli).
    script(c,
           {"mutasi(mode=13)",
            "nama=\"asli.bmp\"",
            "state grab=1 strcpy=1 bmp=1 destroy=1 "
            "nama=\"mut.bmp\""},
           {}, "w145 grab mutasi bmp", [&](int side) {
               g_pre.grabQueue = {1};
               g_pre.bmpQueue = {1};
               g_pre.mutateMode = 13;
               call(side, "asli.bmp");
           });
    // Mutasi 17 di RwImageDestroy pertama: nama
    // diganti, kembali tidak terpengaruh.
    script(c,
           {"mutasi(mode=17)", "kembali ret=1",
            "nama=\"mut.bmp\""},
           {}, "w145 grab mutasi destroy",
           [&](int side) {
               g_pre.grabQueue = {1};
               g_pre.bmpQueue = {1};
               g_pre.mutateMode = 17;
               call(side, "asli.bmp");
           });
    // Mutasi 14 reentransi di RtBMP pertama:
    // bersarang penuh (grab/strcpy/bmp/destroy
    // nested, hasil bmp nested 0 -> ret 0)
    // sebelum destroy luar; preset luar yang
    // ditangkap saat masuk tetap 1.
    script(c,
           {"mutasi(mode=14)",
            "RsGrabScreen[sink](camera=CAM-NESTED,preset=2)",
            "strcpy[sink](dst=BUF,src=\"nested.bmp\")",
            "RtBMPImageWrite[sink](image=IMAGE-NESTED,"
            "nama=\"nested.bmp\",preset=0)",
            "RwImageDestroy[sink](image=IMAGE-NESTED)",
            "reentransi-kembali ret=0",
            "RwImageDestroy[sink](image=IMAGE)",
            "kembali ret=1",
            "state grab=2 strcpy=2 bmp=2 destroy=2"},
           {}, "w145 grab reentransi bmp",
           [&](int side) {
               g_pre.grabQueue = {1, 2};
               g_pre.bmpQueue = {1, 0};
               g_pre.mutateMode = 14;
               call(side, "asli.bmp");
           });
    // Mutasi 15 reentransi di RsGrabScreen
    // pertama: bersarang selesai sebelum strcpy
    // luar; image luar preset yang ditangkap
    // saat masuk.
    script(c,
           {"mutasi(mode=15)",
            "RsGrabScreen[sink](camera=CAM-NESTED,preset=2)",
            "reentransi-kembali ret=1",
            "strcpy[sink](dst=BUF,src=\"asli.bmp\")",
            "RtBMPImageWrite[sink](image=IMAGE,"
            "nama=\"asli.bmp\",preset=1)",
            "state grab=2 strcpy=2 bmp=2 destroy=2"},
           {}, "w145 grab reentransi grab",
           [&](int side) {
               g_pre.grabQueue = {1, 2};
               g_pre.bmpQueue = {1, 1};
               g_pre.mutateMode = 15;
               call(side, "asli.bmp");
           });
    // Dua panggilan: image lalu null, hitungan
    // kumulatif persis.
    script(c,
           {"kembali ret=1", "kembali ret=0",
            "state grab=2 strcpy=1 bmp=1 destroy=1"},
           {}, "w145 grab dua panggilan",
           [&](int side) {
               g_pre.grabQueue = {1, 0};
               g_pre.bmpQueue = {1};
               call(side, "a.bmp");
               call(side, "b.bmp");
           });
}

} // namespace wave145

// ------------------------------------------------------------- case
DT_TEST(wave145, w145_rw_grab_screen,
        "_Z12RwGrabScreenP8RwCameraPc") {
    using namespace wave145;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn)) return;
    runGrabScreen(c, fn);
}
