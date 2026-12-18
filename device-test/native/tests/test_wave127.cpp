// Differential A/B wave 127: pasangan callback material
// plat kandidat wave126 -- SetCarPlateMatCB 240 byte
// 0x6C8ECC + SetCarPlateMatAfterUpgradeCB 208 byte
// 0x6C8FBC (TU Renderer/CustomCarPlateMgr.cpp, rev
// CustomCarPlateMgrFree.cpp) = 2 simbol, 448 byte,
// 2 badan, 2 case. HEAD ba5e1eb (wave126), verified
// 12.636/18.265 (69,18%), cases 15.290.
//
// Audit (ledger + regex DT_TEST gen_includes.py, klaim
// qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.374 baris / 1.350 nama unik /
// 895.832 byte, semuanya `reversed`; sesudah file ini
// 1.372 / 1.348 / 895.384, cases 15.290 -> 15.292.
// Rekonsiliasi: klaim DT_TEST menutup 16.891 baris
// (12.636 verified + 4.255 reversed menunggu lulus
// perangkat); sesudah file ini 16.893 (12.636 +
// 4.257). World/Streaming 205/141.592 -> 203/141.144.
// Kantong wave92-126 tuntas per simbol diambil.
//
// Kenapa jujur, bukan callback/traversal/gate murni:
// kedua klaim dipanggil literal langsung (bukan lewat
// RpClumpForAllAtomics/RpGeometryForAllMaterials, yang
// tidak diklaim/dipakai di sini), dan seluruh perilaku
// badannya teramati persis: guard texture null, urutan
// + short-circuit dua strcasecmp literal-pertama
// ("carplate" lalu "carpback" atas texture->name
// +0x20), cabang carplate/carpback/lain, state global
// design/pPlateMaterial, dan sink GOT kedua DSO.
// SetCarPlateMatCB carplate menyimpan pPlateMaterial
// SEBELUM helper direct-bl CreatePlateTexture 580
// (sudah terklaim wave99, `reversed` menunggu
// perangkat, TIDAK diklaim ulang di sini) yang jalan
// asli kedua sisi atas fabrikasi charset/pLocked --
// sink raster/texture helper (RwRasterCreate/Destroy/
// Lock/Unlock, RwTextureCreate/SetName) perekam GOT,
// hasil glyph teramati hash pixels + privateFlags +
// filter byte; plate non-null -> RpMaterialSetTexture
// lalu RwTextureDestroy, null -> keduanya absen tapi
// pPlateMaterial tetap tersimpan. Carpback kedua
// klaim: design byte, 0xFF -> WeatherRegion int16
// (1->2, 2->0, 3->1, 4->1, lain->0, shift packed
// 0x01010002), indeks pPlatebackTexTab tak-tercek,
// RpMaterialSetTexture. AfterUpgrade carplate:
// RpGeometryReplaceOldMaterialWithNewMaterial(data,
// material, pPlateMaterial) sink GOT, tanpa helper.
// Perilaku di seberang sink (isi RW texture/material/
// geometry) tidak diklaim; divergensi helper sendiri
// akan menggagalkan case ini tapi TIDAK menaikkan
// CreatePlateTexture -- integrator hanya menaikkan
// dua simbol daftar di bawah.
//
// Bukti badan (TERAMATI disasm libGTASA.so ab39a4ce
// di samptest, alamat+ukuran sama ledger; hash
// terkunci 12527bfd BELUM TERBUKTI untuk rincian slot
// ini + kompilasi NDK clang -O2 -fPIC TU rev
// CustomCarPlateMgrFree.cpp dan CustomCarPlateMgr.cpp,
// badan rev setara modulo penjadwalan):
// - SetCarPlateMatCB: x19=material, ldr x8,[x19]
//   texture, cbz -> kembali; x21=texture+0x20;
//   strcasecmp PLT 0x2215B0 (JUMP_SLOT 0x841B88
//   strcasecmp@LIBC) ("carplate" 0x763526, x21),
//   cbz w0 -> carplate; strcasecmp ("carpback"
//   0x76352F, x21), cbnz w0 -> kembali. Carpback:
//   ldrb design adrp 0xCC7ED0, cmp 0xFF; WeatherRegion
//   GOT 0x84EF18 (GLOB_DAT 0xD216F6) ldrsh, -1,
//   cmp 3 b.hi -> 0, selain itu lsr packed >>((r-1)*8);
//   and 0xFF; pPlatebackTexTab GOT 0x850990
//   (GLOB_DAT 0xCC7E98) ldr [x9,w8,uxtw #3];
//   RpMaterialSetTexture PLT 0x218FE0 (JUMP_SLOT
//   0x83D8A0). Carplate: w1=ldrb design, x0=data,
//   str material -> pPlateMaterial adrp 0xCC7ED8,
//   bl langsung 0x6C8B14 CreatePlateTexture (tanpa
//   GOT, tidak bisa dipatch -- jalan asli), cbz ->
//   kembali; SetTexture(material,plate);
//   RwTextureDestroy PLT 0x228C80 (JUMP_SLOT
//   0x8456F0). Kembali material selalu.
// - SetCarPlateMatAfterUpgradeCB: guard/nama/carpback
//   identik; carplate ldr x2 pPlateMaterial adrp,
//   x0=data, x1=material,
//   RpGeometryReplaceOldMaterialWithNewMaterial PLT
//   0x226A10 (JUMP_SLOT 0x8445B8); kembali material.
// - Helper CreatePlateTexture (jalan asli, bukan
//   klaim): RwRasterCreate(64,16,32,0x1504) PLT
//   0x21A980 (JUMP_SLOT 0x83E570), null -> null;
//   pCharsetTex GOT 0x84DC28 (GLOB_DAT 0xCC7E90)
//   ->raster, null -> RwRasterDestroy PLT 0x21A780
//   (0x83E470) + null; RwRasterLock(raster,0,5) PLT
//   0x2318D0 (0x849D18); pLockedCharsetRaster adrp
//   0xCC7EC8 null / stride charset+0x24 nol / stride
//   raster+0x24 nol -> destroy + null (tanpa unlock);
//   salin glyph 8 char (tabel rodata 0x763540/
//   0x763820, di luar 0x20..0x7A offset 0x4800);
//   RwRasterUnlock PLT 0x229DB0 (0x845F88),
//   privateFlags+0x40 |= 0x200 (ldrh/strh);
//   RwTextureCreate PLT 0x21F950 (0x840D58), null ->
//   null (raster bocor); RwTextureSetName PLT
//   0x225FC0 (0x844090) (texture,text); filter+0x60
//   strb 1. Rev helper sama urutan sink/guard modulo
//   penjadwalan; stride rev ldr w (orig ldrsw) --
//   stride negatif divergensi helper, tidak diskrip.
// - Rev klaim: Free.cpp global asm-label _ZL16.../
//   _ZL28... (T) + _ZL21currentCarPlateDesign/
//   _ZL14pPlateMaterial (B) terglobalisasi rev_;
//   salinan anonim Mgr.cpp bernama
//   _ZN12_GLOBAL__N_116SetCarPlateMatCB... dst badan
//   semantik sama, bukan nama yang sama, jadi tidak
//   ada duplikat nama qualified/pairAt -- rev_
//   deterministik menunjuk badan Free. ASIMETRI STATE
//   dinyatakan: orig design/pPlateMaterial/pLocked
//   satu TU adrp in-place (base+0xCC7ED0/0xCC7ED8/
//   0xCC7EC8, simpan-pulihkan); rev design/
//   pPlateMaterial storage ekspor Free
//   (rev__ZL21.../rev__ZL14...), pLocked storage
//   anonim Mgr terglobalisasi karena nama unik
//   (rev__ZN12_GLOBAL__N_120pLockedCharsetRasterE,
//   dicek sumber: satu-satunya definisi nama itu;
//   CustomRoadsignMgr memakai _ZL20... berbeda),
//   pCharsetTex/pPlatebackTexTab/WeatherRegion
//   storage ekspor kedua sisi (orig dlsym dynsym,
//   rev rev__ZN...). Design/pPlate anonim Mgr
//   terpisah dari Free dan tidak dibaca klaim/helper
//   di sini -- integrasi shared-state SetupClump ->
//   callback (konflik tercatat di
//   CustomCarPlateMgrFree.h) TIDAK terbukti file ini,
//   masuk unchecked. Seed per skrip menulis storage
//   yang benar-benar dibaca badan masing-masing sisi;
//   asumsi alamat/ekspor salah -> setup/model-check
//   gagal eksplisit, bukan lulus diam-diam. Gate
//   strcasecmp kata-penuh cbz/cbnz w0 kedua sisi
//   (disasm rev sama), tanpa asimetri bit0.
// Setup gagal eksplisit bila ekspor rev_ klaim/global
// atau slot GOT sink wajib hilang di salah satu DSO
// (nama polos + awalan rev_ di sisi rev), atau fn orig
// bukan base+alamat ledger persis.
//
// Fabrikasi per sisi: material[3] 0x40 (texture +0x00),
// tex[2]/backTex[3]/charsetTex/createdTex 0x80 (raster
// +0x00, name +0x20, filter +0x60), charsetRaster/
// createdRaster 0x60 (stride +0x24, privateFlags
// +0x40), geometry 0x40, plateText 32, lockedCharset
// 0x8000 pola (i*7+3)&0xFF, pixels 0x2000 sentinel
// 0xEE; stride charset 128 / raster 256 (ekstensi
// glyph maks < buffer, src/dst tak tumpang tindih).
// Seed pola sama kedua sisi, oracle log+state persis
// (hash ternormalisasi penunjuk, lane penunjuk tidak
// di-hash) + model-check hadir/absen per skrip.
// Perekam strcasecmp menghitung diff ASCII
// case-insensitive persis (magnitudo libc asli tak
// dispesifikasi; klaim hanya menguji nol, tanda sama
// untuk ASCII -- non-ASCII/locale unchecked) dan
// mencatat kedua argumen; perekam SetTexture
// menerapkan material.texture=argumen sesudah
// mencatat; perekam RasterCreate mencatat design+
// pPlateMaterial saat helper masuk (membuktikan simpan
// sebelum helper); perekam lain hanya mencatat +
// nilai preset. Argumen design ke helper tidak
// teramati (helper mengabaikannya kedua sisi) --
// muat w1 klaim masuk unchecked, bukan diklaim sama.
//
// Semantik perekam yang memutasi dinyatakan eksplisit
// (sekali per skrip): 11 RasterCreate mengubah
// design=0xFF/weather=1/pPlateMaterial=MAT1 sesudah
// mencatat (klaim tidak membaca ulang/memulihkan);
// 12 SetTexture reentransi memanggil klaim sekali
// bersarang (MAT1 carpback) sesudah menerapkan;
// 13 strcasecmp pertama mengganti nama tex0 jadi
// "carpback" sesudah menghitung (compare kedua
// melihatnya); 21 ReplaceOld mengubah
// pPlateMaterial=MAT1/design=0 sesudah mencatat;
// 22 ReplaceOld reentransi klaim bersarang MAT1
// carpback. Jadwal/reload/gate lain tidak diskrip;
// preset sink hanya nilai nyata teramati (null/
// penunjuk fabrikasi, hasil SetTexture dibuang klaim).
//
// Yang ditolak gelombang ini: saudara
// SetCustomCarPlateCB 56 0x6C896C +
// SetCustomCarPlateAfterUpgradeCB 52 0x6C89E4
// (traversal murni: RpGeometryForAllMaterials(
// atomic->geometry, callback, data/geometry) tanpa
// cabang/state sendiri selain muat geometry+0x30,
// kembali atomic -- callback-nya yang diklaim di
// sini), CreatePlateTexture 580 sebagai klaim ulang
// (sudah terklaim wave99, di sini helper jalan asli),
// design carpback >2 selain 0xFF (baca
// pPlatebackTexTab di luar batas, tak diskrip), dan
// sisa daftar hindari wave39-126 utuh (CCheat,
// NVEvent/AppEventHandler/RsEventHandler, RwIm2D/
// CFont render-print, jpeg controller/wrapper,
// deflate/trees, png_image, mpg123, OpenAL/OAL,
// NvAPKInit/Size/Close, RQ draw/texture-target-
// shader/rqInit/SwapBuffers, CdStream/CStreaming
// sebagai klaim, EmuRenderTarget/barstate/
// ImplShader/EmuShader/ES2Shader, InteriorShop/
// BreakObject/clouds/fluff, Rs*/skeleton, baintogl/
// basprigl, RQES2Texture/Shader sebagai klaim,
// CGlass/C3dMarkers/CMirrors, im3dpipe sebagai
// klaim, callback traversal Clump/Ped/Models,
// CustomBuilding renderer gate, RwRenderState
// sebagai klaim, OpenGLLights, CShadowCamera D1/D2,
// TextureDatabaseRuntime/Entry, PlantMgr/PostEffects/
// WaterLevel, CFileLoader, CAEAudioHardware sebagai
// klaim, p2core, MP3Bank, AEStream, ColStore/
// IplStore, Shopping, D0 deleting-dtor, CRope/CRopes,
// CCollision sisa, CAEPedSpeech, Interior_c/Group,
// CPlayerInfo, Fire/Projectile/Coronas/InteriorOffice,
// Main/Entity/Renderer/World, Roadsign/MobileMenu,
// nested Init/Fx Init, loader Init_overlay, sisa
// besar CObject/CCarCtrl/CCamera/CCam/
// CVehicleModelInfo/Models/Vehicle/Audio/Radio,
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
// Render2DFXs, CCoronas reflections, CUserDisplay::
// Process, CTempColModels::Shutdown, HandleSwimWake,
// FlowScreen::OnBack, CFileMgr::CloseFile gate,
// CAEStaticChannel::SetAudioBuffer, IsOnScreen,
// CGrassRenderer::FlushTriPlantBuffer gate,
// DrawTriPlants sebagai klaim, ES2BindActiveTextures,
// customCarPipelineSetupAtomicCB, IdleThread/
// Render_BeforeClouds, RxHeapGetGlobalHeap,
// RwRasterSetKeepCPU, ResetBlend/InvalidateRState,
// PerformanceWarning, Breakable*, HasLoadTask/
// AddLoaderTask, RenderStuffInBuffer/CPlaneTrails::
// Render, CSkidmarks::Shutdown, SurfaceInfos_c::Init,
// Fx_c::Init, GetModelFromName, CCollisionPlugin::
// SetModelInfo, CCustomBuildingRenderer gate,
// emu_Shutdown, RQ_CheckError/OS_DebugBreak,
// pluginSpecMatStreamReadCB, CreateCustomOpenGLObjPipe,
// RemoveEscalatorsForEntity, _rwRenderPipelineOpen/
// Close, stub e843419 fragmen displaced, gate/
// skeleton/orkestrasi murni, dtor/ctor keluarga
// hindari, kantong wave92-126 tuntas per simbol
// diambil).
// Kandidat berikutnya: audit kantong sisa 1.372 ala
// wave92/111/114/117-126 per sink/state; saudara
// traversal 56/52 tetap ditolak, jangan paksa bila
// gate/orkestrasi murni. Simbol besar berikut tetap
// keluarga hindari: CCamera::CamControl 13048,
// NVEventJNIInit 8912, CCarCtrl::GenerateOneRandomCar
// 7656, CPlayerInfo::Process 7420, CCam::
// Process_FollowPed_SA 7152, CEscalator::Update 1988.
//
// Unchecked: material null (deref texture tanpa
// guard), data null/sentinel pada carplate (helper
// membaca text[0..7] tanpa guard), pCharsetTex null
// (helper deref ->raster), nama texture tanpa NUL
// dalam 32 byte / non-ASCII (strcasecmp membaca
// lewat / locale), design carpback 3..0xFE (indeks
// tabel di luar batas), stride negatif helper
// (asimetri ldrsw/ldr di atas), argumen design w1 ke
// helper (diabaikan helper), integrasi shared-state
// SetupClump/SetupClumpAfterVehicleUpgrade ke badan
// Free (asimetri state di atas), isi seberang sink
// tidak diklaim, slot GOT/alamat global di DSO
// terkunci 12527bfd belum teruji (setup gagal
// eksplisit bila hilang/bergeser), dynamic-init
// libdtrev dineuter infra, fabrikasi+global di-seed
// per skrip jadi tidak bergantung padanya.
//
// Klaim file ini: 2 simbol, 2 case, `reversed`,
// dipanggil literal di body case-nya:
//   w127_setcarplatemat  SetCarPlateMatCB 0x6C8ECC
//   w127_setcarplateupgrade
//                        SetCarPlateMatAfterUpgradeCB
//                        0x6C8FBC
//
// BELUM TERBUKTI: file ini belum dijalankan di
// perangkat (ADB offline saat ditulis); verified
// tidak naik karena file ini ditulis. Integrator:
// regen cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py; case yang lulus
// menaikkan tepat simbol daftarnya.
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

namespace wave127 {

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
std::string hex32(uint32_t v) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "%08x", v);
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
std::string logStr(const char* s) {
    if (!s) return "null";
    std::string r = "\"";
    for (int i = 0; i < 64 && s[i]; ++i) {
        unsigned char ch = static_cast<unsigned char>(s[i]);
        if (ch >= 0x20 && ch < 0x7F && ch != '"' && ch != '\\') {
            r += static_cast<char>(ch);
        } else {
            char buf[8];
            std::snprintf(buf, sizeof buf, "\\x%02x", ch);
            r += buf;
        }
    }
    return r + "\"";
}

struct Fixture {
    alignas(8) unsigned char material[3][0x40];
    alignas(8) unsigned char tex[2][0x80];
    alignas(8) unsigned char backTex[3][0x80];
    alignas(8) unsigned char charsetTex[0x80];
    alignas(8) unsigned char createdTex[0x80];
    alignas(8) unsigned char charsetRaster[0x60];
    alignas(8) unsigned char createdRaster[0x60];
    alignas(8) unsigned char geometry[0x40];
    alignas(8) unsigned char plateText[32];
    alignas(8) unsigned char locked[0x8000];
    alignas(8) unsigned char pixels[0x2000];
};
alignas(8) static Fixture g_fix[2];
int g_side = 0;
int g_which = 0;
void* g_claimFn[2] = {nullptr, nullptr};

std::string tagPtr(const void* p) {
    if (!p) return "null";
    Fixture& F = g_fix[g_side];
    for (int i = 0; i < 3; ++i) {
        if (p == F.material[i]) return "MAT" + num(i);
        if (p == F.backTex[i]) return "BACK" + num(i);
    }
    for (int i = 0; i < 2; ++i)
        if (p == F.tex[i]) return "TEX" + num(i);
    if (p == F.charsetTex) return "CHARSET";
    if (p == F.createdTex) return "NEWTEX";
    if (p == F.charsetRaster) return "CHRASTER";
    if (p == F.createdRaster) return "NEWRASTER";
    if (p == F.geometry) return "GEO";
    if (p == F.plateText) return "TEXT";
    if (p == F.locked) return "LOCKED";
    if (p == F.pixels) return "PIXELS";
    return "BADPTR";
}
void* ptrByTag(int tag) {
    Fixture& F = g_fix[g_side];
    switch (tag) {
    case 1: return F.material[0];
    case 2: return F.createdTex;
    case 3: return F.backTex[0];
    case 4: return F.tex[0];
    default: return nullptr;
    }
}

// ------------------------------------------------------- global sisi
struct SideState {
    uint8_t* design = nullptr;
    void** pPlate = nullptr;
    void** pLocked = nullptr;
    void** pCharset = nullptr;
    void** plateback = nullptr; // [3]
    int16_t* weather = nullptr;
    uint8_t savedDesign = 0;
    void* savedPPlate = nullptr;
    void* savedPLocked = nullptr;
    void* savedPCharset = nullptr;
    void* savedPlateback[3] = {nullptr, nullptr, nullptr};
    int16_t savedWeather = 0;
    bool saved = false;
};
SideState g_ss[2];

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    bool rasterCreateNull = false;
    bool lockNull = false;
    bool textureCreateNull = false;
    int setTexRetTag = 0; // hasil sink dibuang klaim
};
Preset g_pre;
struct Counts {
    int cmp = 0, setTex = 0, texDestroy = 0, rasterCreate = 0;
    int rasterDestroy = 0, rasterLock = 0, rasterUnlock = 0;
    int textureCreate = 0, setName = 0, replace = 0;
};
Counts g_cnt;

void setTexName(int side, int texIdx, const char* name) {
    unsigned char* t = g_fix[side].tex[texIdx];
    std::memset(t + 0x20, 0, 32);
    size_t n = std::strlen(name);
    if (n > 31) n = 31;
    std::memcpy(t + 0x20, name, n);
}
void setPlateText(int side, const char* text, size_t n) {
    std::memset(g_fix[side].plateText, 0,
                sizeof g_fix[side].plateText);
    std::memcpy(g_fix[side].plateText, text, n);
}

void seedBase(int side) {
    Fixture& F = g_fix[side];
    for (int i = 0; i < 3; ++i) {
        std::memset(F.material[i], 0x10 + i, sizeof F.material[i]);
        std::memset(F.backTex[i], 0x40 + i, sizeof F.backTex[i]);
        std::memset(F.backTex[i] + 0x20, 0, 32);
        std::memcpy(F.backTex[i] + 0x20, "plateback", 9);
        F.backTex[i][0x29] = static_cast<unsigned char>('1' + i);
    }
    for (int i = 0; i < 2; ++i)
        std::memset(F.tex[i], 0x20 + i, sizeof F.tex[i]);
    std::memset(F.charsetTex, 0x50, sizeof F.charsetTex);
    std::memset(F.createdTex, 0x60, sizeof F.createdTex);
    std::memset(F.charsetRaster, 0x70, sizeof F.charsetRaster);
    std::memset(F.createdRaster, 0x80, sizeof F.createdRaster);
    std::memset(F.geometry, 0x90, sizeof F.geometry);
    for (size_t i = 0; i < sizeof F.locked; ++i)
        F.locked[i] = static_cast<unsigned char>((i * 7 + 3) & 0xFF);
    std::memset(F.pixels, 0xEE, sizeof F.pixels);
    // material -> texture (MAT2 null)
    wr<void*>(F.material[0], 0x00, F.tex[0]);
    wr<void*>(F.material[1], 0x00, F.tex[1]);
    wr<void*>(F.material[2], 0x00, nullptr);
    setTexName(side, 0, "other");
    setTexName(side, 1, "carpback");
    wr<void*>(F.charsetTex, 0x00, F.charsetRaster);
    std::memset(F.charsetTex + 0x20, 0, 32);
    std::memcpy(F.charsetTex + 0x20, "platecharset", 12);
    wr<void*>(F.createdTex, 0x00, nullptr);
    std::memset(F.createdTex + 0x20, 0, 32);
    wr<uint32_t>(F.createdTex, 0x60, 0xAABBCCDDu);
    wr<int32_t>(F.charsetRaster, 0x24, 128); // stride
    wr<int32_t>(F.createdRaster, 0x24, 256); // stride
    wr<uint16_t>(F.createdRaster, 0x40, 0x1234); // privateFlags
    setPlateText(side, "AB12CD34", 8);
    // global yang dibaca badan sisi ini
    SideState& S = g_ss[side];
    *S.design = 0;
    *S.pPlate = F.material[2];
    *S.pLocked = F.locked;
    *S.pCharset = F.charsetTex;
    for (int i = 0; i < 3; ++i) S.plateback[i] = F.backTex[i];
    *S.weather = 1;
}
void dumpState() {
    Fixture& F = g_fix[g_side];
    SideState& S = g_ss[g_side];
    out("state cmp=" + num(g_cnt.cmp) +
        " setTex=" + num(g_cnt.setTex) +
        " texDestroy=" + num(g_cnt.texDestroy) +
        " rasterCreate=" + num(g_cnt.rasterCreate) +
        " rasterDestroy=" + num(g_cnt.rasterDestroy) +
        " rasterLock=" + num(g_cnt.rasterLock) +
        " rasterUnlock=" + num(g_cnt.rasterUnlock) +
        " textureCreate=" + num(g_cnt.textureCreate) +
        " setName=" + num(g_cnt.setName) +
        " replace=" + num(g_cnt.replace) +
        " design=" + num(*S.design) +
        " pPlate=" + tagPtr(*S.pPlate) +
        " pLocked=" + tagPtr(*S.pLocked) +
        " pCharset=" + tagPtr(*S.pCharset) +
        " back=[" + tagPtr(S.plateback[0]) + "," +
        tagPtr(S.plateback[1]) + "," + tagPtr(S.plateback[2]) +
        "] weather=" + num(*S.weather) +
        " matTex=[" + tagPtr(rd<void*>(F.material[0], 0)) + "," +
        tagPtr(rd<void*>(F.material[1], 0)) + "," +
        tagPtr(rd<void*>(F.material[2], 0)) + "]" +
        " newRasterFlags=" +
        hex32(rd<uint16_t>(F.createdRaster, 0x40)) +
        " newRasterStride=" +
        num(rd<int32_t>(F.createdRaster, 0x24)) +
        " newTexFilter=" + hex32(rd<uint32_t>(F.createdTex, 0x60)) +
        " pixelsHash=" + hashBytes(F.pixels, sizeof F.pixels) +
        " lockedHash=" + hashBytes(F.locked, sizeof F.locked));
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali):
// 11 RasterCreate: design/weather/pPlate diubah
// 12 SetTexture: reentransi klaim MAT1 carpback
// 13 strcasecmp pertama: nama tex0 -> "carpback"
// 21 ReplaceOld: pPlate/design diubah
// 22 ReplaceOld: reentransi klaim MAT1 carpback
void nestedClaim(const char* what) {
    Fixture& F = g_fix[g_side];
    void* data = g_which == 0
                     ? static_cast<void*>(F.plateText)
                     : static_cast<void*>(F.geometry);
    out(std::string("reentransi-") + what);
    void* inner = reinterpret_cast<void* (*)(void*, void*)>(
        g_claimFn[g_side])(F.material[1], data);
    out(std::string("reentransi-") + what +
        "-kembali=" + tagPtr(inner));
}
int rec_Strcasecmp(const char* a, const char* b) {
    ++g_cnt.cmp;
    int diff = 0;
    for (int i = 0;; ++i) {
        unsigned char ca = static_cast<unsigned char>(a[i]);
        unsigned char cb = static_cast<unsigned char>(b[i]);
        if (ca >= 'A' && ca <= 'Z') ca += 32;
        if (cb >= 'A' && cb <= 'Z') cb += 32;
        if (ca != cb || ca == 0) {
            diff = static_cast<int>(ca) - static_cast<int>(cb);
            break;
        }
    }
    out("strcasecmp[sink](" + logStr(a) + "," + logStr(b) +
        ")->" + num(diff));
    if (!g_pre.mutated && g_pre.mutateMode == 13) {
        g_pre.mutated = true;
        setTexName(g_side, 0, "carpback");
        out("mutasi-strcasecmp(mode=13)");
    }
    return diff;
}
void* rec_SetTexture(void* material, void* texture) {
    ++g_cnt.setTex;
    out("RpMaterialSetTexture[sink](material=" + tagPtr(material) +
        ",texture=" + tagPtr(texture) + ")");
    wr<void*>(material, 0x00, texture);
    if (!g_pre.mutated && g_pre.mutateMode == 12) {
        g_pre.mutated = true;
        nestedClaim("settexture(mode=12)");
    }
    return ptrByTag(g_pre.setTexRetTag);
}
void rec_TextureDestroy(void* texture) {
    ++g_cnt.texDestroy;
    out("RwTextureDestroy[sink](texture=" + tagPtr(texture) + ")");
}
void* rec_RasterCreate(int w, int h, int depth, int flags) {
    ++g_cnt.rasterCreate;
    SideState& S = g_ss[g_side];
    out("RwRasterCreate[sink](" + num(w) + "," + num(h) + "," +
        num(depth) + "," + num(flags) + ") design=" +
        num(*S.design) + " pPlate=" + tagPtr(*S.pPlate));
    if (!g_pre.mutated && g_pre.mutateMode == 11) {
        g_pre.mutated = true;
        *S.design = 0xFF;
        *S.weather = 1;
        *S.pPlate = g_fix[g_side].material[1];
        out("mutasi-rastercreate(mode=11)");
    }
    if (g_pre.rasterCreateNull) return nullptr;
    return g_fix[g_side].createdRaster;
}
void rec_RasterDestroy(void* raster) {
    ++g_cnt.rasterDestroy;
    out("RwRasterDestroy[sink](raster=" + tagPtr(raster) + ")");
}
void* rec_RasterLock(void* raster, int mip, int mode) {
    ++g_cnt.rasterLock;
    out("RwRasterLock[sink](raster=" + tagPtr(raster) +
        ",mip=" + num(mip) + ",mode=" + num(mode) + ")");
    if (g_pre.lockNull) return nullptr;
    return g_fix[g_side].pixels;
}
void rec_RasterUnlock(void* raster) {
    ++g_cnt.rasterUnlock;
    out("RwRasterUnlock[sink](raster=" + tagPtr(raster) + ")");
}
void* rec_TextureCreate(void* raster) {
    ++g_cnt.textureCreate;
    out("RwTextureCreate[sink](raster=" + tagPtr(raster) + ")");
    if (g_pre.textureCreateNull) return nullptr;
    return g_fix[g_side].createdTex;
}
void rec_TextureSetName(void* texture, const char* name) {
    ++g_cnt.setName;
    out("RwTextureSetName[sink](texture=" + tagPtr(texture) +
        ",name=" + logStr(name) + ")");
}
void rec_ReplaceOld(void* geometry, void* oldMat, void* newMat) {
    ++g_cnt.replace;
    out("RpGeometryReplaceOldMaterialWithNewMaterial[sink]"
        "(geometry=" +
        tagPtr(geometry) + ",old=" + tagPtr(oldMat) +
        ",new=" + tagPtr(newMat) + ")");
    if (!g_pre.mutated && g_pre.mutateMode == 21) {
        g_pre.mutated = true;
        SideState& S = g_ss[g_side];
        *S.pPlate = g_fix[g_side].material[1];
        *S.design = 0;
        out("mutasi-replaceold(mode=21)");
    } else if (!g_pre.mutated && g_pre.mutateMode == 22) {
        g_pre.mutated = true;
        nestedClaim("replaceold(mode=22)");
    }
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
// Pulihkan global kedua sisi sesudah case (tulis memori
// saja, tanpa panggilan sink).
struct Guard {
    bool active = false;
    ~Guard() {
        if (!active) return;
        for (int side = 0; side < 2; ++side) {
            SideState& S = g_ss[side];
            if (!S.saved) continue;
            *S.design = S.savedDesign;
            *S.pPlate = S.savedPPlate;
            *S.pLocked = S.savedPLocked;
            *S.pCharset = S.savedPCharset;
            for (int i = 0; i < 3; ++i)
                S.plateback[i] = S.savedPlateback[i];
            *S.weather = S.savedWeather;
            S.saved = false;
        }
    }
};

bool setup(dt::Ctx& c, Sides& s, Guard& guard, void* fn[2],
           int which) {
    g_which = which;
    const char* mangled =
        which == 0 ? "_ZL16SetCarPlateMatCBP10RpMaterialPv"
                   : "_ZL28SetCarPlateMatAfterUpgradeCBP10RpMaterialPv";
    const unsigned addr = which == 0 ? 0x6C8ECCu : 0x6C8FBcu;
    fn[0] = c.origFn(mangled);
    fn[1] = c.revFn(mangled);
    if (!fn[0] || !fn[1]) {
        c.check(false, mangled);
        return false;
    }
    g_claimFn[0] = fn[0];
    g_claimFn[1] = fn[1];
    bool ok = true;
    // Orig: adrp in-place dari base DSO; fn wajib tepat
    // base+alamat ledger agar offset global sah.
    Dl_info info{};
    uintptr_t base = 0;
    if (dladdr(fn[0], &info) && info.dli_fbase)
        base = reinterpret_cast<uintptr_t>(info.dli_fbase);
    c.check(base != 0 &&
                reinterpret_cast<uintptr_t>(fn[0]) == base + addr,
            "w127 orig base+alamat ledger");
    if (!base || reinterpret_cast<uintptr_t>(fn[0]) != base + addr)
        return false;
    {
        SideState& S = g_ss[0];
        S.design = reinterpret_cast<uint8_t*>(base + 0xCC7ED0);
        S.pPlate = reinterpret_cast<void**>(base + 0xCC7ED8);
        S.pLocked = reinterpret_cast<void**>(base + 0xCC7EC8);
        S.pCharset = static_cast<void**>(
            c.origFn("_ZN18CCustomCarPlateMgr11pCharsetTexE"));
        S.plateback = static_cast<void**>(
            c.origFn("_ZN18CCustomCarPlateMgr16pPlatebackTexTabE"));
        S.weather = static_cast<int16_t*>(
            c.origFn("_ZN8CWeather13WeatherRegionE"));
    }
    {
        SideState& S = g_ss[1];
        S.design = static_cast<uint8_t*>(
            c.revFn("_ZL21currentCarPlateDesign"));
        S.pPlate = static_cast<void**>(c.revFn("_ZL14pPlateMaterial"));
        S.pLocked = static_cast<void**>(
            c.revFn("_ZN12_GLOBAL__N_120pLockedCharsetRasterE"));
        S.pCharset = static_cast<void**>(
            c.revFn("_ZN18CCustomCarPlateMgr11pCharsetTexE"));
        S.plateback = static_cast<void**>(
            c.revFn("_ZN18CCustomCarPlateMgr16pPlatebackTexTabE"));
        S.weather = static_cast<int16_t*>(
            c.revFn("_ZN8CWeather13WeatherRegionE"));
    }
    for (int side = 0; side < 2; ++side) {
        SideState& S = g_ss[side];
        if (!S.design || !S.pPlate || !S.pLocked || !S.pCharset ||
            !S.plateback || !S.weather) {
            c.check(false, side == 0 ? "w127 global orig"
                                     : "w127 global rev");
            ok = false;
            continue;
        }
        S.savedDesign = *S.design;
        S.savedPPlate = *S.pPlate;
        S.savedPLocked = *S.pLocked;
        S.savedPCharset = *S.pCharset;
        for (int i = 0; i < 3; ++i)
            S.savedPlateback[i] = S.plateback[i];
        S.savedWeather = *S.weather;
        S.saved = true;
    }
    if (!ok) return false;
    guard.active = true;
    auto patchName = [&](int side, const std::string& name,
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
    auto patchBoth = [&](const char* name, void* value,
                         const char* what) {
        for (int side = 0; side < 2; ++side) {
            bool found = false;
            if (side)
                patchName(side, std::string("rev_") + name, value,
                          found);
            patchName(side, name, value, found);
            c.check(found, what);
            if (!found) ok = false;
        }
    };
    patchBoth("strcasecmp",
              reinterpret_cast<void*>(&rec_Strcasecmp),
              "w127 slot GOT strcasecmp");
    patchBoth("_Z20RpMaterialSetTextureP10RpMaterialP9RwTexture",
              reinterpret_cast<void*>(&rec_SetTexture),
              "w127 slot GOT RpMaterialSetTexture");
    patchBoth("_Z16RwTextureDestroyP9RwTexture",
              reinterpret_cast<void*>(&rec_TextureDestroy),
              "w127 slot GOT RwTextureDestroy");
    patchBoth("_Z14RwRasterCreateiiii",
              reinterpret_cast<void*>(&rec_RasterCreate),
              "w127 slot GOT RwRasterCreate");
    patchBoth("_Z15RwRasterDestroyP8RwRaster",
              reinterpret_cast<void*>(&rec_RasterDestroy),
              "w127 slot GOT RwRasterDestroy");
    patchBoth("_Z12RwRasterLockP8RwRasterhi",
              reinterpret_cast<void*>(&rec_RasterLock),
              "w127 slot GOT RwRasterLock");
    patchBoth("_Z14RwRasterUnlockP8RwRaster",
              reinterpret_cast<void*>(&rec_RasterUnlock),
              "w127 slot GOT RwRasterUnlock");
    patchBoth("_Z15RwTextureCreateP8RwRaster",
              reinterpret_cast<void*>(&rec_TextureCreate),
              "w127 slot GOT RwTextureCreate");
    patchBoth("_Z16RwTextureSetNameP9RwTexturePKc",
              reinterpret_cast<void*>(&rec_TextureSetName),
              "w127 slot GOT RwTextureSetName");
    patchBoth("_Z43RpGeometryReplaceOldMaterialWithNewMaterial"
              "P10RpGeometryP10RpMaterialS2_",
              reinterpret_cast<void*>(&rec_ReplaceOld),
              "w127 slot GOT ReplaceOldMaterial");
    c.check(ok, which == 0 ? "w127 GOT patch setcarplatemat"
                           : "w127 GOT patch setcarplateupgrade");
    return ok;
}

template <typename SetupFn, typename RunFn>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const std::vector<std::string>& absent, const char* what,
            SetupFn&& setupFn, RunFn&& runFn) {
    std::vector<std::string> logs[2];
    for (int side = 0; side < 2; ++side) {
        g_side = side;
        g_out.clear();
        g_pre = Preset{};
        g_cnt = Counts{};
        seedBase(side);
        setupFn(side);
        runFn(side);
        dumpState();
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

void callClaim(void* fn[2], int side, int matIdx, void* data) {
    Fixture& F = g_fix[side];
    SideState& S = g_ss[side];
    out("panggil material=" + tagPtr(F.material[matIdx]) +
        " data=" + tagPtr(data) + " design=" + num(*S.design) +
        " weather=" + num(*S.weather) +
        " pPlate=" + tagPtr(*S.pPlate));
    void* r = reinterpret_cast<void* (*)(void*, void*)>(fn[side])(
        F.material[matIdx], data);
    out("kembali=" + tagPtr(r));
}

void runMat(dt::Ctx& c, void* fn[2]) {
    auto noSetup = [](int) {};
    // Texture null: kembali material, tanpa sink,
    // pPlateMaterial lama (MAT2) utuh.
    script(c,
           {"panggil material=MAT2 data=TEXT", "kembali=MAT2",
            "state cmp=0 setTex=0", "pPlate=MAT2"},
           {"strcasecmp[sink]", "RwRasterCreate[sink]"},
           "w127 mat texture null", noSetup,
           [&](int side) {
               callClaim(fn, side, 2, g_fix[side].plateText);
           });
    // Nama lain + awalan/kelebihan: dua compare per
    // panggilan, tanpa cabang, pPlate utuh.
    script(c,
           {"strcasecmp[sink](\"carplate\",\"other\")",
            "strcasecmp[sink](\"carpback\",\"other\")",
            "strcasecmp[sink](\"carplate\",\"carplateX\")",
            "strcasecmp[sink](\"carpback\",\"carplat\")",
            "kembali=MAT0", "state cmp=6 setTex=0",
            "pPlate=MAT2"},
           {"RwRasterCreate[sink]", "RpMaterialSetTexture[sink]"},
           "w127 mat nama lain",
           [](int side) { setTexName(side, 0, "other"); },
           [&](int side) {
               Fixture& F = g_fix[side];
               callClaim(fn, side, 0, F.plateText);
               setTexName(side, 0, "carplateX");
               callClaim(fn, side, 0, F.plateText);
               setTexName(side, 0, "carplat");
               callClaim(fn, side, 0, F.plateText);
           });
    // Carplate sukses mixed-case: simpan pPlate dulu
    // (teramati di RasterCreate), helper jalan asli,
    // SetTexture+Destroy, hasil SetTexture dibuang.
    script(c,
           {"strcasecmp[sink](\"carplate\",\"CaRpLaTe\")->0",
            "RwRasterCreate[sink](64,16,32,5380) design=1 "
            "pPlate=MAT0",
            "RwRasterLock[sink](raster=NEWRASTER,mip=0,mode=5)",
            "RwRasterUnlock[sink](raster=NEWRASTER)",
            "RwTextureCreate[sink](raster=NEWRASTER)",
            "RwTextureSetName[sink](texture=NEWTEX,"
            "name=\"AB12CD34\")",
            "RpMaterialSetTexture[sink](material=MAT0,"
            "texture=NEWTEX)",
            "RwTextureDestroy[sink](texture=NEWTEX)",
            "kembali=MAT0",
            "state cmp=1 setTex=1 texDestroy=1 rasterCreate=1 "
            "rasterDestroy=0 rasterLock=1 rasterUnlock=1 "
            "textureCreate=1 setName=1 replace=0 design=1 "
            "pPlate=MAT0",
            "matTex=[NEWTEX,TEX1,null]",
            "newRasterFlags=00001434", "newTexFilter=aabbcc01"},
           {"\"carpback\"", "BADPTR", "ReplaceOld"},
           "w127 mat carplate sukses",
           [](int side) {
               setTexName(side, 0, "CaRpLaTe");
               *g_ss[side].design = 1;
               g_pre.setTexRetTag = 3;
           },
           [&](int side) {
               callClaim(fn, side, 0, g_fix[side].plateText);
           });
    // Carplate teks di luar rentang glyph: fallback
    // offset helper, nama SetName byte persis.
    script(c,
           {"name=\"\\x01\\x7f\\x80\\xffAZ0 \"",
            "RwTextureDestroy[sink](texture=NEWTEX)",
            "kembali=MAT0", "pPlate=MAT0"},
           {"BADPTR"},
           "w127 mat carplate glyph fallback",
           [](int side) {
               setTexName(side, 0, "carplate");
               const char text[8] = {'\x01', '\x7f', '\x80',
                                     '\xff', 'A',    'Z',
                                     '0',    ' '};
               setPlateText(side, text, 8);
           },
           [&](int side) {
               callClaim(fn, side, 0, g_fix[side].plateText);
           });
    // Helper gagal: RasterCreate null.
    script(c,
           {"RwRasterCreate[sink](64,16,32,5380) design=2 "
            "pPlate=MAT0",
            "kembali=MAT0", "rasterCreate=1 rasterDestroy=0 "
            "rasterLock=0",
            "pPlate=MAT0", "matTex=[TEX0,TEX1,null]"},
           {"RwRasterLock[sink]", "RpMaterialSetTexture[sink]",
            "RwTextureDestroy[sink]"},
           "w127 mat rastercreate null",
           [](int side) {
               setTexName(side, 0, "carplate");
               *g_ss[side].design = 2;
               g_pre.rasterCreateNull = true;
           },
           [&](int side) {
               callClaim(fn, side, 0, g_fix[side].plateText);
           });
    // Helper gagal: charset raster null -> destroy,
    // tanpa lock.
    script(c,
           {"RwRasterDestroy[sink](raster=NEWRASTER)",
            "kembali=MAT0", "rasterDestroy=1 rasterLock=0",
            "pPlate=MAT0"},
           {"RwRasterLock[sink]", "RpMaterialSetTexture[sink]"},
           "w127 mat charset raster null",
           [](int side) {
               setTexName(side, 0, "carplate");
               wr<void*>(g_fix[side].charsetTex, 0x00, nullptr);
           },
           [&](int side) {
               callClaim(fn, side, 0, g_fix[side].plateText);
           });
    // Helper gagal: lock null / pLocked null / stride
    // nol (tiga panggilan, preset diubah antar
    // panggilan, fabrikasi di-seed ulang tiap panggilan
    // lewat setup manual di run).
    script(c,
           {"RwRasterLock[sink](raster=NEWRASTER,mip=0,mode=5)",
            "RwRasterDestroy[sink](raster=NEWRASTER)",
            "rasterCreate=3 rasterDestroy=3 rasterLock=3 "
            "rasterUnlock=0 textureCreate=0",
            "pPlate=MAT0"},
           {"RwRasterUnlock[sink]", "RpMaterialSetTexture[sink]",
            "RwTextureDestroy[sink]"},
           "w127 mat helper lock locked stride gagal",
           [](int side) { setTexName(side, 0, "carplate"); },
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.lockNull = true;
               callClaim(fn, side, 0, F.plateText);
               g_pre.lockNull = false;
               *g_ss[side].pLocked = nullptr;
               callClaim(fn, side, 0, F.plateText);
               *g_ss[side].pLocked = F.locked;
               wr<int32_t>(F.charsetRaster, 0x24, 0);
               callClaim(fn, side, 0, F.plateText);
           });
    // Helper gagal: stride raster tujuan nol +
    // TextureCreate null (unlock+flags tetap, tanpa
    // SetName/SetTexture/Destroy).
    script(c,
           {"RwRasterUnlock[sink](raster=NEWRASTER)",
            "RwTextureCreate[sink](raster=NEWRASTER)",
            "rasterCreate=2 rasterDestroy=1 rasterLock=2 "
            "rasterUnlock=1 textureCreate=1 setName=0",
            "newRasterFlags=00001434", "pPlate=MAT0"},
           {"RwTextureSetName[sink]",
            "RpMaterialSetTexture[sink]",
            "RwTextureDestroy[sink]"},
           "w127 mat stride tujuan texturecreate gagal",
           [](int side) { setTexName(side, 0, "carplate"); },
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.createdRaster, 0x24, 0);
               callClaim(fn, side, 0, F.plateText);
               wr<int32_t>(F.createdRaster, 0x24, 256);
               g_pre.textureCreateNull = true;
               callClaim(fn, side, 0, F.plateText);
           });
    // Carpback design langsung 0/1/2 mixed-case.
    script(c,
           {"strcasecmp[sink](\"carpback\",\"CaRpBaCk\")->0",
            "RpMaterialSetTexture[sink](material=MAT0,"
            "texture=BACK0)",
            "texture=BACK1)", "texture=BACK2)",
            "state cmp=6 setTex=3", "pPlate=MAT2",
            "matTex=[BACK2,TEX1,null]"},
           {"RwRasterCreate[sink]", "BADPTR"},
           "w127 mat carpback design langsung",
           [](int side) { setTexName(side, 0, "CaRpBaCk"); },
           [&](int side) {
               Fixture& F = g_fix[side];
               for (int d = 0; d < 3; ++d) {
                   *g_ss[side].design = static_cast<uint8_t>(d);
                   callClaim(fn, side, 0, F.plateText);
               }
           });
    // Carpback design 0xFF: WeatherRegion
    // 1->2,2->0,3->1,4->1,0->0,5->0,-1->0.
    script(c,
           {"texture=BACK2)", "texture=BACK0)",
            "texture=BACK1)", "state cmp=14 setTex=7",
            "design=255", "weather=-1",
            "matTex=[BACK0,TEX1,null]"},
           {"RwRasterCreate[sink]", "BADPTR"},
           "w127 mat carpback weather region",
           [](int side) {
               setTexName(side, 0, "carpback");
               *g_ss[side].design = 0xFF;
           },
           [&](int side) {
               Fixture& F = g_fix[side];
               const int16_t regions[7] = {1, 2, 3, 4, 0, 5, -1};
               for (int16_t r : regions) {
                   *g_ss[side].weather = r;
                   callClaim(fn, side, 0, F.plateText);
               }
           });
    // Mutasi RasterCreate: global berubah di tengah
    // helper, klaim tidak membaca ulang/memulihkan.
    script(c,
           {"RwRasterCreate[sink](64,16,32,5380) design=0 "
            "pPlate=MAT0",
            "mutasi-rastercreate(mode=11)",
            "RpMaterialSetTexture[sink](material=MAT0,"
            "texture=NEWTEX)",
            "design=255 pPlate=MAT1", "weather=1"},
           {"BADPTR"},
           "w127 mat mutasi rastercreate",
           [](int side) {
               setTexName(side, 0, "carplate");
               g_pre.mutateMode = 11;
           },
           [&](int side) {
               callClaim(fn, side, 0, g_fix[side].plateText);
           });
    // Reentransi SetTexture: klaim bersarang MAT1
    // carpback design 2 di tengah carplate luar.
    script(c,
           {"RpMaterialSetTexture[sink](material=MAT0,"
            "texture=NEWTEX)",
            "reentransi-settexture(mode=12)",
            "RpMaterialSetTexture[sink](material=MAT1,"
            "texture=BACK2)",
            "reentransi-settexture(mode=12)-kembali=MAT1",
            "RwTextureDestroy[sink](texture=NEWTEX)",
            "kembali=MAT0", "matTex=[NEWTEX,BACK2,null]"},
           {"BADPTR"},
           "w127 mat reentransi settexture",
           [](int side) {
               setTexName(side, 0, "carplate");
               *g_ss[side].design = 2;
               g_pre.mutateMode = 12;
           },
           [&](int side) {
               callClaim(fn, side, 0, g_fix[side].plateText);
           });
    // Mutasi strcasecmp: nama berubah sesudah compare
    // pertama, compare kedua cocok carpback.
    script(c,
           {"strcasecmp[sink](\"carplate\",\"other\")",
            "mutasi-strcasecmp(mode=13)",
            "strcasecmp[sink](\"carpback\",\"carpback\")->0",
            "RpMaterialSetTexture[sink](material=MAT0,"
            "texture=BACK1)",
            "kembali=MAT0"},
           {"RwRasterCreate[sink]", "BADPTR"},
           "w127 mat mutasi strcasecmp",
           [](int side) {
               setTexName(side, 0, "other");
               *g_ss[side].design = 1;
               g_pre.mutateMode = 13;
           },
           [&](int side) {
               callClaim(fn, side, 0, g_fix[side].plateText);
           });
    // Urutan carplate -> carpback -> null dalam satu
    // skrip: pPlate akhir MAT0, hitungan akumulasi.
    script(c,
           {"RwTextureDestroy[sink](texture=NEWTEX)",
            "texture=BACK0)", "kembali=MAT2",
            "state cmp=3 setTex=2 texDestroy=1",
            "pPlate=MAT0"},
           {"BADPTR"},
           "w127 mat urutan tiga panggilan",
           [](int side) { setTexName(side, 0, "carplate"); },
           [&](int side) {
               Fixture& F = g_fix[side];
               callClaim(fn, side, 0, F.plateText);
               callClaim(fn, side, 1, F.plateText);
               callClaim(fn, side, 2, F.plateText);
           });
}

void runUpgrade(dt::Ctx& c, void* fn[2]) {
    auto noSetup = [](int) {};
    // Texture null: tanpa sink, pPlate utuh.
    script(c,
           {"panggil material=MAT2 data=GEO", "kembali=MAT2",
            "state cmp=0 setTex=0", "replace=0", "pPlate=MAT2"},
           {"strcasecmp[sink]", "ReplaceOld"},
           "w127 upgrade texture null", noSetup,
           [&](int side) {
               callClaim(fn, side, 2, g_fix[side].geometry);
           });
    // Nama lain: dua compare, tanpa replace/set.
    script(c,
           {"strcasecmp[sink](\"carplate\",\"other\")",
            "strcasecmp[sink](\"carpback\",\"other\")",
            "kembali=MAT0", "state cmp=2 setTex=0",
            "replace=0"},
           {"ReplaceOld", "RpMaterialSetTexture[sink]"},
           "w127 upgrade nama lain", noSetup,
           [&](int side) {
               callClaim(fn, side, 0, g_fix[side].geometry);
           });
    // Carplate mixed-case: ReplaceOld(GEO,MAT0,MAT2),
    // tanpa helper, pPlate tidak berubah.
    script(c,
           {"strcasecmp[sink](\"carplate\",\"CARPLATE\")->0",
            "RpGeometryReplaceOldMaterialWithNewMaterial[sink]"
            "(geometry=GEO,old=MAT0,new=MAT2)",
            "kembali=MAT0", "state cmp=1 setTex=0",
            "replace=1", "pPlate=MAT2",
            "matTex=[TEX0,TEX1,null]"},
           {"\"carpback\"", "RwRasterCreate[sink]", "BADPTR"},
           "w127 upgrade carplate replace",
           [](int side) { setTexName(side, 0, "CARPLATE"); },
           [&](int side) {
               callClaim(fn, side, 0, g_fix[side].geometry);
           });
    // Carplate data null + pPlate null diteruskan
    // apa adanya ke sink.
    script(c,
           {"panggil material=MAT0 data=null",
            "(geometry=null,old=MAT0,new=null)",
            "kembali=MAT0", "replace=1", "pPlate=null"},
           {"BADPTR"},
           "w127 upgrade carplate null diteruskan",
           [](int side) {
               setTexName(side, 0, "carplate");
               *g_ss[side].pPlate = nullptr;
           },
           [&](int side) { callClaim(fn, side, 0, nullptr); });
    // Carpback design langsung + 0xFF weather.
    script(c,
           {"texture=BACK2)", "texture=BACK2)",
            "texture=BACK0)", "state cmp=6 setTex=3",
            "replace=0", "matTex=[BACK0,TEX1,null]"},
           {"ReplaceOld", "RwRasterCreate[sink]", "BADPTR"},
           "w127 upgrade carpback design weather",
           [](int side) { setTexName(side, 0, "carpback"); },
           [&](int side) {
               Fixture& F = g_fix[side];
               *g_ss[side].design = 2;
               callClaim(fn, side, 0, F.geometry);
               *g_ss[side].design = 0xFF;
               *g_ss[side].weather = 1;
               callClaim(fn, side, 0, F.geometry);
               *g_ss[side].weather = 0;
               callClaim(fn, side, 0, F.geometry);
           });
    // Mutasi ReplaceOld: global berubah sesudah sink,
    // kembali tetap material.
    script(c,
           {"(geometry=GEO,old=MAT0,new=MAT2)",
            "mutasi-replaceold(mode=21)", "kembali=MAT0",
            "design=0 pPlate=MAT1"},
           {"BADPTR"},
           "w127 upgrade mutasi replaceold",
           [](int side) {
               setTexName(side, 0, "carplate");
               *g_ss[side].design = 2;
               g_pre.mutateMode = 21;
           },
           [&](int side) {
               callClaim(fn, side, 0, g_fix[side].geometry);
           });
    // Reentransi ReplaceOld: klaim bersarang MAT1
    // carpback design 1.
    script(c,
           {"(geometry=GEO,old=MAT0,new=MAT2)",
            "reentransi-replaceold(mode=22)",
            "RpMaterialSetTexture[sink](material=MAT1,"
            "texture=BACK1)",
            "reentransi-replaceold(mode=22)-kembali=MAT1",
            "kembali=MAT0", "matTex=[TEX0,BACK1,null]"},
           {"BADPTR"},
           "w127 upgrade reentransi replaceold",
           [](int side) {
               setTexName(side, 0, "carplate");
               *g_ss[side].design = 1;
               g_pre.mutateMode = 22;
           },
           [&](int side) {
               callClaim(fn, side, 0, g_fix[side].geometry);
           });
    // Urutan carplate -> carpback -> lain.
    script(c,
           {"(geometry=GEO,old=MAT0,new=MAT2)",
            "texture=BACK0)", "state cmp=5 setTex=1",
            "replace=1", "pPlate=MAT2"},
           {"BADPTR"},
           "w127 upgrade urutan tiga panggilan",
           [](int side) { setTexName(side, 0, "carplate"); },
           [&](int side) {
               Fixture& F = g_fix[side];
               callClaim(fn, side, 0, F.geometry);
               callClaim(fn, side, 1, F.geometry);
               setTexName(side, 0, "other");
               callClaim(fn, side, 0, F.geometry);
           });
}

} // namespace wave127

// ------------------------------------------------------------- case
DT_TEST(wave127, w127_setcarplatemat,
        "_ZL16SetCarPlateMatCBP10RpMaterialPv") {
    using namespace wave127;
    Sides sides;
    Guard guard;
    void* fn[2];
    if (!setup(c, sides, guard, fn, 0)) return;
    runMat(c, fn);
}
DT_TEST(wave127, w127_setcarplateupgrade,
        "_ZL28SetCarPlateMatAfterUpgradeCBP10RpMaterialPv") {
    using namespace wave127;
    Sides sides;
    Guard guard;
    void* fn[2];
    if (!setup(c, sides, guard, fn, 1)) return;
    runUpgrade(c, fn);
}
