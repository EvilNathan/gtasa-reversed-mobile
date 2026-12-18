// Differential A/B wave 125: pasangan GrassRenderer
// yang ditolak wave124 dinilai per sink --
// CGrassRenderer::AddTriPlant 364 byte 0x38EA3C +
// setMatColourAndTextureCB 68 byte 0x38F324 (TU
// PC_GrassRenderer.cpp) = 2 simbol, 432 byte, 2 badan,
// 2 case. HEAD da83a1a (wave124), verified
// 12.636/18.265 (69,18%), cases 15.286.
//
// Audit (ledger + regex DT_TEST gen_includes.py, klaim
// qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.378 baris / 1.354 nama unik /
// 896.380 byte, semuanya `reversed`; sesudah file ini
// 1.376 / 1.352 / 895.948, cases 15.286 -> 15.288.
// Rekonsiliasi: klaim DT_TEST menutup 16.887 baris
// (12.636 verified + 4.251 reversed menunggu lulus
// perangkat); sesudah file ini 16.889 (12.636 +
// 4.253). RenderWare 226/99.748 -> 224/99.316.
// Kantong wave92-124 tuntas per simbol diambil.
//
// Kenapa sekarang jujur, bukan mahal seperti ditolak
// wave124: flush AddTriPlant memang direct-bl ke
// DrawTriPlants 1000 byte (helper jalan asli kedua
// sisi, TIDAK diklaim di sini), tetapi semua sink di
// bawah DrawTriPlants adalah GOT kedua DSO dan bisa
// perekam: rand/srand, Fx_c::GetFxQuality,
// RpGeometryForAllMaterials, RpMaterialSetTexture
// (lewat callback), RwFrameTranslate, RwMatrixUpdate;
// renderCallBack adalah penunjuk fabrikasi di atomic.
// Tanaman jauh membuat flush murah (skip sesudah
// GetFxQuality, tab boleh null), tanaman dekat
// num_plants kecil dengan operand dyadic eksak
// membuat jalur gambar teramati bit-persis (srand
// seed, warna material, callback, posisi translate,
// lane modelling termutasi skala/wind, render CB).
// setMatColourAndTextureCB statik lokal terjangkau
// langsung (orig base+alamat ledger, rev
// rev__ZL... terglobalisasi build) dan state
// _pPlantTexture-nya di-seed non-null lewat flush
// setup tak-tercatat, jadi cabang sama/beda texture
// dua-duanya teramati terhadap nilai nyata, bukan
// hanya null awal.
//
// Bukti badan (TERAMATI disasm libGTASA.so ab39a4ce
// di samptest, alamat+ukuran sama ledger; hash
// terkunci 12527bfd BELUM TERBUKTI untuk rincian slot
// ini + kompilasi NDK clang -O2 -fPIC TU rev
// GrassRenderer.cpp, kedua badan rev setara modulo
// penjadwalan dan dua asimetri di bawah):
// - AddTriPlant: buffer statik adrp 0x8EAC50
//   (index +0x00, slot 0x68 mulai +0x08, set +0xD08,
//   tab[4] +0xD10). Set beda -> flush inline (index<1
//   lewati; tab set<=3 ? tab[set] : null; rand();
//   bl DrawTriPlants(buffer+8,index,tab,x3 sampah
//   diabaikan Draw); index=0; srand(nilai rand)),
//   lalu set=argumen. Index>=32 -> flush sama (tab
//   dari argumen set). Salin plant 0x64 byte ke
//   slot[index] (orig memcpy PLT 0x21BD80, rev salin
//   inline q-reg -- asimetri dinyatakan, memcpy
//   TIDAK dipatch/dilog, salinan teramati lewat
//   flush berikutnya; tail padding 0x64..0x67 tidak
//   tersalin dan tak teramati). Set masih sama ->
//   index++ (orig memakai index cache pra-salin,
//   rev memuat ulang -- beda hanya bila index
//   termutasi selama salin, tak terjangkau tanpa
//   patch memcpy/alias buffer), index lama>=31 ->
//   flush ketiga. Tiga flush inline terpisah di
//   badan, ketiganya diskrip termasuk tab null.
// - setMatColourAndTextureCB: color material+0x08 =
//   *(uint32*)data persis, texture material+0x00
//   dibandingkan _pPlantTexture adrp 0x8EB980, beda
//   -> bl PLT RpMaterialSetTexture(material,
//   _pPlantTexture), kembali material apa pun hasil
//   sink. Rev badan sama urutan muat/simpan modulo
//   penjadwalan.
// - DrawTriPlants helper: GetFxQuality per tanaman
//   sebelum skip jauh, srand((uint32)seed) hanya
//   tanaman tak-skip, _pPlantTexture=texture_ptr
//   sebelum RpGeometryForAllMaterials(geometry,
//   setMatColourAndTextureCB, &color stack),
//   instans rand/rand (+3 rand bila terlalu dekat),
//   RwFrameTranslate(frame,pos,0), skala/wind lane
//   modelling frame+0x20/0x34/0x40/0x44/0x48,
//   RwMatrixUpdate(frame+0x20), renderCallBack
//   (atomic). TEMUAN helper (bukan klaim): pengali
//   warna orig TERAMATI bukan intensity -- w12 =
//   clamp((float)(uint32)bit-s0,255) dengan s0 seed
//   atau alpha-fade, jadi 255 untuk seed/fade
//   normal, byte intensity termuat tapi tak terpakai;
//   rev memakai intensity. Skrip flush memakai
//   intensity=255 agar divergensi helper Draw (1000
//   byte, belum terklaim) tidak mengaburkan klaim
//   AddTriPlant; perilaku Draw di luar yang teramati
//   skrip ini tidak diklaim.
// Setup gagal eksplisit bila ekspor rev_ klaim,
// helper Add/Flush/Set/GetPlantModelsTab, simbol
// data global kamera/wind/close/far/g_fx, atau slot
// GOT sink wajib hilang di salah satu DSO (nama polos
// + awalan rev_ di sisi rev).
//
// Fabrikasi+state per sisi: plant/plant2/far 0x68,
// tab[4][4], atomic/frame/geometry 16 pasang
// (set*4+model, jadi pilihan tab teramati),
// material[2], tex[3]; seed pola sama kedua sisi,
// oracle log+state persis (lane bit-persis, hash
// ternormalisasi penunjuk) + model-check
// hadir/absen per skrip. Global adrp/GOT in-place
// (m_vecCameraPos/m_windBending/m_closeDist/
// m_farDist) + tab[4] disimpan, di-seed per skrip,
// dipulihkan akhir case; buffer index/set dan
// _pPlantTexture tak diekspor jadi tak bisa
// disimpan/dipulihkan -- dinormalisasi per skrip
// lewat helper FlushTriPlantBuffer + AddTriPlant
// tak-tercatat ke index=0/set awal (dan
// _pPlantTexture=tex pilihan untuk case callback),
// akhir case index di-flush 0, set/_pPlantTexture
// tertinggal nilai skrip terakhir (fork per case).
// Asumsi awal index=0 dari ctor orig/BSS rev
// (dynamic-init libdtrev dineuter infra); bila
// salah, normalisasi pertama menggambar isi basi
// dan model-check/crash gagal eksplisit, bukan
// lulus diam-diam. Perekam saat tak-mencatat
// (normalisasi) berperilaku tetap: rand nilai tetap,
// quality 2, sink lain hanya menerapkan texture.
//
// Semantik perekam yang memutasi dinyatakan eksplisit:
// RpMaterialSetTexture selalu menerapkan
// material.texture=argumen sesudah mencatat;
// RpGeometryForAllMaterials (case Add) memanggil
// callback asli sekali dengan material[0]+data stack
// Draw lalu mencatat hasil callback. Mode mutasi
// sekali: geometry mengubah m_farDist/m_vecCameraPos
// sesudah callback (tanaman berikutnya jadi skip
// jauh); RwFrameTranslate mengubah lane modelling
// sebelum skala Draw membacanya; RpMaterialSetTexture
// (case callback) mengubah warna material+data
// sesudah menerapkan texture. Reentransi perekam
// GetFxQuality memanggil AddTriPlant sekali di
// tengah flush untuk mencapai cabang flush pra-salin
// index>=32 dan cabang set-berubah-sesudah-salin
// (tak terjangkau lewat panggilan biasa); jadwal/
// reload lain tidak diskrip. Perekam lain hanya
// mencatat + nilai kembali preset (urutan rand/
// quality preset per skrip; srand perekam tidak
// menggerakkan urutan rand perekam, dinyatakan).
//
// Yang ditolak gelombang ini: DrawTriPlants 1000
// sebagai klaim (helper direct-bl di sini saja),
// FlushTriPlantBuffer 40 gate hindari (hanya helper
// normalisasi tak-tercatat, bukan klaim),
// CPPTriPlantBuffer::* sudah terklaim wave99,
// emu_Shutdown 24 orkestrasi, RQ_CheckError 32 +
// OS_DebugBreak 36 gate trap, pluginSpecMatStream-
// ReadCB 312 + CreateCustomOpenGLObjPipe 188,
// RemoveEscalatorsForEntity 300,
// _rwRenderPipelineOpen 52/Close 36 gate p2, dan
// sisa daftar hindari wave39-124 utuh (CCheat,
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
// ES2BindActiveTextures, customCarPipelineSetup-
// AtomicCB, IdleThread/Render_BeforeClouds,
// RxHeapGetGlobalHeap, RwRasterSetKeepCPU,
// ResetBlend/InvalidateRState, PerformanceWarning,
// Breakable*, HasLoadTask/AddLoaderTask,
// RenderStuffInBuffer/CPlaneTrails::Render mahal,
// gate/skeleton/orkestrasi murni, dtor/ctor keluarga
// hindari, kantong wave92-124 tuntas per simbol
// diambil).
// Kandidat berikutnya: audit kantong sisa 1.376 ala
// wave92/111/114/117-124 (mis. stub e843419 8 byte,
// GetGTA3ImgSize 12, RemoveRefsForAtomic 16,
// MoveTexturesCB 44, SetAtomicPipeCB 72,
// SetCarPlateMatCB 240 dinilai per sink/state);
// jangan paksa bila gate/orkestrasi murni. Simbol
// besar berikut tetap keluarga hindari:
// CCamera::CamControl 13048, NVEventJNIInit 8912,
// CCarCtrl::GenerateOneRandomCar 7656,
// CPlayerInfo::Process 7420, CCam::
// Process_FollowPed_SA 7152, CEscalator::Update 1988.
//
// Unchecked: plant null (salin 0x64 deref tanpa
// guard), material/data null callback (muat tanpa
// guard), index negatif/plant alias slot buffer
// (buffer tak diekspor, tak terjangkau fabrikasi),
// seed negatif/NaN + intensity!=255 (divergensi
// helper Draw di atas), texture sentinel callback
// hanya dibandingkan tak didereferensi, slot GOT
// sink di DSO terkunci 12527bfd belum teruji (setup
// gagal eksplisit bila hilang), dynamic-init
// libdtrev dineuter infra.
//
// Klaim file ini: 2 simbol, 2 case, `reversed`,
// dipanggil literal di body case-nya:
//   w125_addtriplant    CGrassRenderer::AddTriPlant
//                       0x38EA3C
//   w125_setmatcolour   setMatColourAndTextureCB
//                       0x38F324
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
#include <initializer_list>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace wave125 {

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
template <typename T> T rd(const void* p, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const unsigned char*>(p) + off,
                sizeof v);
    return v;
}
template <typename T> void wr(void* p, size_t off, T v) {
    std::memcpy(static_cast<unsigned char*>(p) + off, &v, sizeof v);
}
std::string hashBytes(const unsigned char* p, size_t n) {
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; ++i) {
        h ^= p[i];
        h *= 1099511628211ull;
    }
    return hex64(h);
}
std::string lanes(const void* p, int n) {
    std::string s = "[";
    for (int i = 0; i < n; ++i) {
        if (i) s += ",";
        s += hex32(rd<uint32_t>(p, (size_t)i * 4));
    }
    return s + "]";
}

struct Fixture {
    alignas(8) unsigned char plant[0x68];
    alignas(8) unsigned char plant2[0x68];
    alignas(8) unsigned char far[0x68];
    alignas(8) void* tab[4][4];
    alignas(8) unsigned char atomic[16][0xA8];
    alignas(8) unsigned char frame[16][0xC8];
    alignas(8) unsigned char geometry[16][0x20];
    alignas(8) unsigned char material[2][0x18];
    alignas(8) unsigned char tex[3][0x10];
    alignas(8) unsigned char colorData[0x10];
};
alignas(8) static Fixture g_fix[2];
int g_side = 0;
void* g_gfx[2] = {nullptr, nullptr};
void* g_addFn[2] = {nullptr, nullptr};
bool g_invokeCB = true;

std::string tagPtr(const void* p) {
    if (!p) return "null";
    if (p == g_gfx[g_side]) return "GFX";
    Fixture& F = g_fix[g_side];
    if (p == F.plant) return "PLANT";
    if (p == F.plant2) return "PLANT2";
    if (p == F.far) return "FAR";
    if (p == F.colorData) return "COLORDATA";
    if (p == F.colorData + 8) return "COLORDATA+8";
    for (int i = 0; i < 4; ++i)
        if (p == &F.tab[i][0]) return "TAB" + num(i);
    for (int i = 0; i < 16; ++i) {
        if (p == F.atomic[i]) return "ATOMIC" + num(i);
        if (p == F.frame[i]) return "FRAME" + num(i);
        if (p == F.frame[i] + 0x20) return "MATRIX" + num(i);
        if (p == F.geometry[i]) return "GEOMETRY" + num(i);
    }
    for (int i = 0; i < 2; ++i) {
        if (p == F.material[i]) return "MATERIAL" + num(i);
        if (p == F.material[i] + 8)
            return "MATERIAL" + num(i) + "+8";
    }
    for (int i = 0; i < 3; ++i)
        if (p == F.tex[i]) return "TEX" + num(i);
    return "BADPTR";
}

void* rec_Render(void* atomic);

void makePlant(unsigned char* p, float cx, float cy, float cz,
               uint16_t model, uint16_t numPlants, int texIdx,
               uint32_t color, float seed) {
    Fixture& F = g_fix[g_side];
    std::memset(p, 0x5A, 0x68);
    auto v3 = [&](size_t off, float x, float y, float z) {
        wr<float>(p, off, x);
        wr<float>(p, off + 4, y);
        wr<float>(p, off + 8, z);
    };
    v3(0x00, 0.f, 0.f, 0.f);  // V1
    v3(0x0C, 4.f, 0.f, 0.f);  // V2
    v3(0x18, 0.f, 4.f, 0.f);  // V3
    v3(0x24, cx, cy, cz);     // center
    wr<uint16_t>(p, 0x30, model);
    wr<uint16_t>(p, 0x32, numPlants);
    wr<float>(p, 0x34, 2.f);   // scale.x
    wr<float>(p, 0x38, 0.5f);  // scale.y
    wr<void*>(p, 0x40, texIdx >= 0 ? (void*)F.tex[texIdx] : nullptr);
    wr<uint32_t>(p, 0x48, color);
    p[0x4C] = 255;  // intensity (lihat temuan helper)
    p[0x4D] = 0x77; // intensity_var tak dibaca
    wr<float>(p, 0x50, seed);
    wr<float>(p, 0x54, 0.f); // scale_var_xy
    wr<float>(p, 0x58, 0.f); // scale_var_z
    wr<float>(p, 0x5C, 2.f); // wind_bend_scale
    wr<float>(p, 0x60, 0.f); // wind_bend_var
    wr<uint32_t>(p, 0x64, 0xDEADBEEFu); // tail tak tersalin
}
uint32_t rgba(uint32_t r, uint32_t g, uint32_t b, uint32_t a) {
    return r | (g << 8) | (b << 16) | (a << 24);
}

void seedBase(int side) {
    g_side = side;
    Fixture& F = g_fix[side];
    makePlant(F.plant, 1.f, 1.f, 0.f, 0, 1, 0,
              rgba(128, 64, 32, 200), 16.f);
    makePlant(F.plant2, 2.f, 0.f, 0.f, 1, 1, 1,
              rgba(255, 0, 128, 255), 32.f);
    makePlant(F.far, 100.f, 0.f, 0.f, 0, 1, 0,
              rgba(10, 20, 30, 40), 64.f);
    for (int s = 0; s < 4; ++s)
        for (int m = 0; m < 4; ++m)
            F.tab[s][m] = F.atomic[s * 4 + m];
    for (int i = 0; i < 16; ++i) {
        std::memset(F.atomic[i], 0xA0 + i, sizeof F.atomic[i]);
        wr<void*>(F.atomic[i], 0x08, F.frame[i]);
        wr<void*>(F.atomic[i], 0x30, F.geometry[i]);
        wr<void*>(F.atomic[i], 0x70,
                  reinterpret_cast<void*>(&rec_Render));
        std::memset(F.frame[i], 0xB0 + i, sizeof F.frame[i]);
        wr<float>(F.frame[i], 0x20, 1.f);  // modelling.right.x
        wr<float>(F.frame[i], 0x34, 1.f);  // modelling.up.y
        wr<float>(F.frame[i], 0x40, 9.f);  // modelling.at.x
        wr<float>(F.frame[i], 0x44, 9.f);  // modelling.at.y
        wr<float>(F.frame[i], 0x48, 1.f);  // modelling.at.z
        std::memset(F.geometry[i], 0xC0 + i,
                    sizeof F.geometry[i]);
    }
    for (int i = 0; i < 2; ++i) {
        std::memset(F.material[i], 0xD0 + i,
                    sizeof F.material[i]);
        wr<void*>(F.material[i], 0x00, F.tex[i]);
        wr<uint32_t>(F.material[i], 0x08, 0x11223344u + i);
    }
    for (int i = 0; i < 3; ++i)
        std::memset(F.tex[i], 0xE0 + i, sizeof F.tex[i]);
    std::memset(F.colorData, 0xF0, sizeof F.colorData);
    wr<uint32_t>(F.colorData, 0x00, 0x04030201u);
}

// ------------------------------------------------- global/helper sisi
struct SideState {
    void* flushFn = nullptr;
    void* setTabFn = nullptr;
    void* getTabFn = nullptr;
    float* cam = nullptr;   // 3 lane
    float* wind = nullptr;
    float* closeDist = nullptr;
    float* farDist = nullptr;
    // simpanan pulih
    float savedCam[3] = {0, 0, 0};
    float savedWind = 0, savedClose = 0, savedFar = 0;
    void* savedTab[4] = {nullptr, nullptr, nullptr, nullptr};
    bool saved = false;
};
SideState g_ss[2];

void seedGlobals(int side) {
    SideState& S = g_ss[side];
    S.cam[0] = 0.f;
    S.cam[1] = 0.f;
    S.cam[2] = 0.f;
    *S.wind = 0.25f;
    *S.closeDist = 0.f;
    *S.farDist = 10.f;
}
void setTabs(int side) {
    SideState& S = g_ss[side];
    Fixture& F = g_fix[side];
    for (int i = 0; i < 4; ++i)
        reinterpret_cast<uint8_t (*)(uint32_t, void*)>(
            S.setTabFn)((uint32_t)i, &F.tab[i][0]);
}
std::string modelling(int i) {
    Fixture& F = g_fix[g_side];
    return "[rx=" + hex32(rd<uint32_t>(F.frame[i], 0x20)) +
           ",uy=" + hex32(rd<uint32_t>(F.frame[i], 0x34)) +
           ",at=" + hex32(rd<uint32_t>(F.frame[i], 0x40)) + "/" +
           hex32(rd<uint32_t>(F.frame[i], 0x44)) + "/" +
           hex32(rd<uint32_t>(F.frame[i], 0x48)) + "]";
}
struct Counts {
    int rand = 0, srand = 0, quality = 0, geometry = 0;
    int setTex = 0, translate = 0, matrixUpd = 0, render = 0;
};
Counts g_cnt;

void dumpState() {
    Fixture& F = g_fix[g_side];
    SideState& S = g_ss[g_side];
    std::string tabs;
    for (int i = 0; i < 4; ++i) {
        if (i) tabs += ",";
        tabs += tagPtr(reinterpret_cast<void* (*)(uint32_t)>(
            S.getTabFn)((uint32_t)i));
    }
    out("state rand=" + num(g_cnt.rand) +
        " srand=" + num(g_cnt.srand) +
        " quality=" + num(g_cnt.quality) +
        " geometry=" + num(g_cnt.geometry) +
        " setTex=" + num(g_cnt.setTex) +
        " translate=" + num(g_cnt.translate) +
        " matrixUpd=" + num(g_cnt.matrixUpd) +
        " render=" + num(g_cnt.render) + " tabs=[" + tabs + "]" +
        " mat0=" + tagPtr(rd<void*>(F.material[0], 0)) + "/" +
        hex32(rd<uint32_t>(F.material[0], 8)) +
        " mat1=" + tagPtr(rd<void*>(F.material[1], 0)) + "/" +
        hex32(rd<uint32_t>(F.material[1], 8)) +
        " modelling0=" + modelling(0) +
        " modelling1=" + modelling(1) +
        " modelling4=" + modelling(4) +
        " modelling5=" + modelling(5) +
        " cam=" + lanes(S.cam, 3) +
        " wind=" + hex32(rd<uint32_t>(S.wind, 0)) +
        " close=" + hex32(rd<uint32_t>(S.closeDist, 0)) +
        " far=" + hex32(rd<uint32_t>(S.farDist, 0)) +
        " hash=" + hashBytes(F.plant, sizeof F.plant) + "/" +
        hashBytes(F.plant2, sizeof F.plant2) + "/" +
        hashBytes(F.far, sizeof F.far) + "/" +
        hashBytes(F.colorData, sizeof F.colorData));
}

// ---------------------------------------------------------- perekam
struct Preset {
    bool recording = false;
    int quality = 2;
    std::vector<int> qualitySeq;
    size_t qualityIdx = 0;
    std::vector<int> randSeq;
    size_t randIdx = 0;
    bool mutateGeom = false, mutatedGeom = false;
    bool mutateTranslate = false, mutatedTranslate = false;
    bool mutateSetTex = false, mutatedSetTex = false;
    int reenterMode = 0; // 1=set sama 2=set9 3=set7
    bool reentered = false;
};
Preset g_pre;

int rec_Rand() {
    if (!g_pre.recording) return 0x11111111;
    int v = g_pre.randIdx < g_pre.randSeq.size()
                ? g_pre.randSeq[g_pre.randIdx++]
                : 0x40000000;
    ++g_cnt.rand;
    out("rand[sink]()->" + hex32((uint32_t)v));
    return v;
}
void rec_Srand(unsigned seed) {
    if (!g_pre.recording) return;
    ++g_cnt.srand;
    out("srand[sink](" + hex32(seed) + ")");
}
int rec_Quality(void* self) {
    if (!g_pre.recording) return 2;
    int v = g_pre.qualityIdx < g_pre.qualitySeq.size()
                ? g_pre.qualitySeq[g_pre.qualityIdx++]
                : g_pre.quality;
    ++g_cnt.quality;
    out("GetFxQuality[sink](" + tagPtr(self) + ")->" + num(v));
    if (g_pre.reenterMode && !g_pre.reentered) {
        g_pre.reentered = true;
        uint32_t set = g_pre.reenterMode == 1   ? 0u
                       : g_pre.reenterMode == 2 ? 9u
                                                : 7u;
        out("reenter-add(set=" + num((long long)set) + ")");
        reinterpret_cast<void (*)(void*, uint32_t)>(
            g_addFn[g_side])(g_fix[g_side].far, set);
        out("reenter-done");
    }
    return v;
}
void* rec_Geometry(void* geom, void* cb, void* data) {
    if (!g_pre.recording) return geom;
    ++g_cnt.geometry;
    out("RpGeometryForAllMaterials[sink](" + tagPtr(geom) +
        ",cb=" + std::string(cb ? "CB" : "null") +
        ",color=" + hex32(rd<uint32_t>(data, 0)) + ")");
    if (g_invokeCB && cb) {
        Fixture& F = g_fix[g_side];
        void* ret = reinterpret_cast<void* (*)(void*, void*)>(cb)(
            F.material[0], data);
        out("cb-ret=" + tagPtr(ret) + " mat0=" +
            tagPtr(rd<void*>(F.material[0], 0)) + "/" +
            hex32(rd<uint32_t>(F.material[0], 8)));
    }
    if (g_pre.mutateGeom && !g_pre.mutatedGeom) {
        g_pre.mutatedGeom = true;
        SideState& S = g_ss[g_side];
        *S.farDist = 1.f;
        S.cam[0] = 100.f;
        out("mutasi-geometry(far=1,camx=100)");
    }
    return geom;
}
void* rec_SetTex(void* mat, void* tex) {
    if (g_pre.recording) {
        ++g_cnt.setTex;
        out("RpMaterialSetTexture[sink](" + tagPtr(mat) + "," +
            tagPtr(tex) + ")");
    }
    wr<void*>(mat, 0x00, tex); // terapkan selalu
    if (g_pre.recording && g_pre.mutateSetTex &&
        !g_pre.mutatedSetTex) {
        g_pre.mutatedSetTex = true;
        Fixture& F = g_fix[g_side];
        wr<uint32_t>(mat, 0x08, 0xFFFFFFFFu);
        wr<uint32_t>(F.colorData, 0x00, 0x55667788u);
        out("mutasi-settex(matcolor=ffffffff,data=55667788)");
    }
    return mat;
}
void* rec_Translate(void* frame, const void* pos, int combine) {
    if (!g_pre.recording) return frame;
    ++g_cnt.translate;
    out("RwFrameTranslate[sink](" + tagPtr(frame) + "," +
        lanes(pos, 3) + "," + num(combine) + ")");
    if (g_pre.mutateTranslate && !g_pre.mutatedTranslate) {
        g_pre.mutatedTranslate = true;
        wr<float>(frame, 0x20, 16.f);
        wr<float>(frame, 0x48, 16.f);
        out("mutasi-translate(rx=16,atz=16)");
    }
    return frame;
}
void* rec_MatrixUpdate(void* mat) {
    if (!g_pre.recording) return mat;
    ++g_cnt.matrixUpd;
    // mat = frame+0x20; lane modelling relatif frame.
    const unsigned char* fr =
        static_cast<const unsigned char*>(mat) - 0x20;
    out("RwMatrixUpdate[sink](" + tagPtr(mat) + ",rx=" +
        hex32(rd<uint32_t>(fr, 0x20)) +
        ",uy=" + hex32(rd<uint32_t>(fr, 0x34)) +
        ",at=" + hex32(rd<uint32_t>(fr, 0x40)) + "/" +
        hex32(rd<uint32_t>(fr, 0x44)) + "/" +
        hex32(rd<uint32_t>(fr, 0x48)) + ")");
    return mat;
}
void* rec_Render(void* atomic) {
    if (g_pre.recording) {
        ++g_cnt.render;
        out("renderCallBack[sink](" + tagPtr(atomic) + ")");
    }
    return atomic;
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
// Pulihkan global/tab + flush index 0 sesudah case
// (dideklarasikan sesudah Sides agar jalan duluan,
// perekam masih terpatch saat flush pulih).
struct Guard {
    bool active = false;
    ~Guard() {
        if (!active) return;
        g_pre = Preset{};
        for (int side = 0; side < 2; ++side) {
            g_side = side;
            SideState& S = g_ss[side];
            if (!S.saved) continue;
            seedBase(side);
            setTabs(side);
            seedGlobals(side);
            reinterpret_cast<void (*)()>(S.flushFn)();
            S.cam[0] = S.savedCam[0];
            S.cam[1] = S.savedCam[1];
            S.cam[2] = S.savedCam[2];
            *S.wind = S.savedWind;
            *S.closeDist = S.savedClose;
            *S.farDist = S.savedFar;
            for (int i = 0; i < 4; ++i)
                reinterpret_cast<uint8_t (*)(uint32_t, void*)>(
                    S.setTabFn)((uint32_t)i, S.savedTab[i]);
            S.saved = false;
        }
    }
};

bool setup(dt::Ctx& c, Sides& s, void* fn[2], int which) {
    const char* mangled =
        which == 0
            ? "_ZN14CGrassRenderer11AddTriPlantEP10PPTriPlantj"
            : "_ZL24setMatColourAndTextureCBP10RpMaterialPv";
    fn[0] = c.origFn(mangled);
    fn[1] = c.revFn(mangled);
    if (!fn[0] || !fn[1]) {
        c.check(false, mangled);
        return false;
    }
    bool ok = true;
    for (int side = 0; side < 2; ++side) {
        auto resolve = [&](const char* name) -> void* {
            return side == 0 ? c.origFn(name) : c.revFn(name);
        };
        SideState& S = g_ss[side];
        g_addFn[side] =
            resolve("_ZN14CGrassRenderer11AddTriPlantEP10PPTriPlantj");
        S.flushFn =
            resolve("_ZN14CGrassRenderer19FlushTriPlantBufferEv");
        S.setTabFn = resolve(
            "_ZN14CGrassRenderer17SetPlantModelsTabEjPP8RpAtomic");
        S.getTabFn =
            resolve("_ZN14CGrassRenderer17GetPlantModelsTabEj");
        S.cam = static_cast<float*>(
            resolve("_ZN14CGrassRenderer14m_vecCameraPosE"));
        S.wind = static_cast<float*>(
            resolve("_ZN14CGrassRenderer13m_windBendingE"));
        S.closeDist = static_cast<float*>(
            resolve("_ZN14CGrassRenderer11m_closeDistE"));
        S.farDist = static_cast<float*>(
            resolve("_ZN14CGrassRenderer9m_farDistE"));
        g_gfx[side] = resolve("g_fx");
        if (!g_addFn[side] || !S.flushFn || !S.setTabFn ||
            !S.getTabFn || !S.cam || !S.wind || !S.closeDist ||
            !S.farDist || !g_gfx[side]) {
            c.check(false, side == 0 ? "w125 helper/global orig"
                                     : "w125 helper/global rev");
            ok = false;
            continue;
        }
        S.savedCam[0] = S.cam[0];
        S.savedCam[1] = S.cam[1];
        S.savedCam[2] = S.cam[2];
        S.savedWind = *S.wind;
        S.savedClose = *S.closeDist;
        S.savedFar = *S.farDist;
        for (int i = 0; i < 4; ++i)
            S.savedTab[i] =
                reinterpret_cast<void* (*)(uint32_t)>(S.getTabFn)(
                    (uint32_t)i);
        S.saved = true;
    }
    if (!ok) return false;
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
    patchBoth("rand", reinterpret_cast<void*>(&rec_Rand),
              "w125 slot GOT rand");
    patchBoth("srand", reinterpret_cast<void*>(&rec_Srand),
              "w125 slot GOT srand");
    patchBoth("_ZN4Fx_c12GetFxQualityEv",
              reinterpret_cast<void*>(&rec_Quality),
              "w125 slot GOT GetFxQuality");
    patchBoth("_Z25RpGeometryForAllMaterialsP10RpGeometryPFP10RpMaterialS2_PvES3_",
              reinterpret_cast<void*>(&rec_Geometry),
              "w125 slot GOT RpGeometryForAllMaterials");
    patchBoth("_Z20RpMaterialSetTextureP10RpMaterialP9RwTexture",
              reinterpret_cast<void*>(&rec_SetTex),
              "w125 slot GOT RpMaterialSetTexture");
    patchBoth("_Z16RwFrameTranslateP7RwFramePK5RwV3d15RwOpCombineType",
              reinterpret_cast<void*>(&rec_Translate),
              "w125 slot GOT RwFrameTranslate");
    patchBoth("_Z14RwMatrixUpdateP11RwMatrixTag",
              reinterpret_cast<void*>(&rec_MatrixUpdate),
              "w125 slot GOT RwMatrixUpdate");
    c.check(ok, which == 0 ? "w125 GOT patch addtriplant"
                           : "w125 GOT patch setmatcolour");
    return ok;
}

// Normalisasi tak-tercatat ke index=0/set=startSet
// (+ _pPlantTexture=tex[setupTex] bila >=0), lalu
// setupFn, rekam runFn, dump state.
template <typename SetupFn, typename RunFn>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const std::vector<std::string>& absent, const char* what,
            uint32_t startSet, int setupTex, SetupFn&& setupFn,
            RunFn&& runFn) {
    std::vector<std::string> logs[2];
    for (int side = 0; side < 2; ++side) {
        g_side = side;
        g_out.clear();
        g_pre = Preset{};
        g_cnt = Counts{};
        seedBase(side);
        setTabs(side);
        seedGlobals(side);
        Fixture& F = g_fix[side];
        SideState& S = g_ss[side];
        auto addHelper = [&](void* p, uint32_t set) {
            reinterpret_cast<void (*)(void*, uint32_t)>(
                g_addFn[side])(p, set);
        };
        reinterpret_cast<void (*)()>(S.flushFn)();
        addHelper(F.far, startSet);
        reinterpret_cast<void (*)()>(S.flushFn)();
        if (setupTex >= 0) {
            makePlant(F.plant, 1.f, 1.f, 0.f, 0, 0, setupTex,
                      rgba(1, 2, 3, 4), 16.f);
            addHelper(F.plant, 0);
            addHelper(F.far, 1); // flush: _pPlantTexture=tex
            reinterpret_cast<void (*)()>(S.flushFn)();
            addHelper(F.far, startSet);
            reinterpret_cast<void (*)()>(S.flushFn)();
            seedBase(side); // fabrikasi bersih lagi
            setTabs(side);
            seedGlobals(side);
        }
        setupFn(side);
        g_pre.recording = true;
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

void setRand(std::initializer_list<int> seq) {
    g_pre.randSeq.assign(seq);
}

void runAdd(dt::Ctx& c, void* fn[2]) {
    g_invokeCB = true;
    auto add = [&](int side, void* p, uint32_t set) {
        out("add(" + tagPtr(p) + ",set=" +
            hex32(set) + ")");
        reinterpret_cast<void (*)(void*, uint32_t)>(fn[side])(p,
                                                              set);
    };
    // Dasar: dua dekat set sama tanpa sink, ganti set
    // flush gambar keduanya, lalu flush jauh.
    script(c,
           {"add(PLANT,set=00000000)", "add(PLANT2,set=00000000)",
            "tengah rand=0 quality=0",
            "rand[sink]()->12345678",
            "GetFxQuality[sink](GFX)->2",
            "srand[sink](00000010)",
            "RpGeometryForAllMaterials[sink](GEOMETRY0,cb=CB,"
            "color=c81f3f7f)",
            "cb-ret=MATERIAL0 mat0=TEX0/c81f3f7f",
            "RwFrameTranslate[sink](FRAME0,[40000000,3f800000,"
            "00000000],0)",
            "RwFrameTranslate[sink](FRAME0,[3f800000,40000000,"
            "00000000],0)",
            "srand[sink](00000020)",
            "RpGeometryForAllMaterials[sink](GEOMETRY1,cb=CB,"
            "color=ff7f00fe)",
            "RpMaterialSetTexture[sink](MATERIAL0,TEX1)",
            "cb-ret=MATERIAL0 mat0=TEX1/ff7f00fe",
            "RwFrameTranslate[sink](FRAME1,[00000000,00000000,"
            "00000000],0)",
            "srand[sink](12345678)",
            "state rand=16 srand=3 quality=4 geometry=2 "
            "setTex=1 translate=3 matrixUpd=3 render=3",
            "modelling0=[rx=40800000,uy=40800000,at=3f000000/"
            "3f000000/3e800000]",
            "modelling1=[rx=40000000,uy=40000000,at=3f000000/"
            "3f000000/3f000000]"},
           {"BADPTR", "RpMaterialSetTexture[sink](MATERIAL0,TEX0)"},
           "w125 add dasar flush dekat jauh", 0, -1,
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint16_t>(F.plant, 0x32, 2); // num_plants
               setRand({0x12345678,
                        0x40000000, 0x20000000, 0x40000000,
                        0x20000000, 0x60000000,
                        0x60000000, 0x40000000, 0x20000000,
                        0x40000000, 0x40000000,
                        0, 0, 0, 0, 0});
           },
           [&](int side) {
               Fixture& F = g_fix[side];
               add(side, F.plant, 0);
               add(side, F.plant2, 0);
               out("tengah rand=" + num(g_cnt.rand) +
                   " quality=" + num(g_cnt.quality));
               add(side, F.far, 1);
               add(side, F.far, 1);
               add(side, F.plant, 2);
           });
    // Set >3 / 0xFFFFFFFF: tab null, flush index0
    // tanpa rand, flush jauh hanya quality.
    script(c,
           {"add(FAR,set=00000007)", "add(FAR,set=ffffffff)",
            "state rand=3 srand=3 quality=5 geometry=0 "
            "setTex=0 translate=0 matrixUpd=0 render=0",
            "tabs=[TAB0,TAB1,TAB2,TAB3]"},
           {"BADPTR", "RpGeometryForAllMaterials"},
           "w125 add set besar tab null", 0, -1,
           [&](int) { setRand({0x11110000, 0x22220000, 0x33330000}); },
           [&](int side) {
               Fixture& F = g_fix[side];
               add(side, F.far, 7);
               add(side, F.far, 7);
               add(side, F.far, 0);
               add(side, F.far, 0xFFFFFFFFu);
               add(side, F.far, 0xFFFFFFFFu);
               add(side, F.far, 3);
           });
    // Penuh 32: tanaman ke-32 dekat memicu flush
    // pasca-inkremen, index reset terbukti add berikut.
    script(c,
           {"add-far-x31", "rand[sink]()->0badf00d",
            "RpGeometryForAllMaterials[sink](GEOMETRY0,cb=CB,"
            "color=c81f3f7f)",
            "srand[sink](0badf00d)",
            "state rand=7 srand=3 quality=33 geometry=1 "
            "setTex=0 translate=1 matrixUpd=1 render=1"},
           {"BADPTR"},
           "w125 add penuh32 flush reset", 0, -1,
           [&](int) {
               setRand({0x0BADF00D, 0x40000000, 0x20000000,
                        0x40000000, 0x20000000, 0x60000000,
                        0x44440000});
           },
           [&](int side) {
               Fixture& F = g_fix[side];
               out("add-far-x31");
               for (int i = 0; i < 31; ++i)
                   reinterpret_cast<void (*)(void*, uint32_t)>(
                       fn[side])(F.far, 0);
               add(side, F.plant, 0);
               add(side, F.far, 0);
               add(side, F.far, 1);
           });
    // Flush pra-salin index>=32 lewat reentransi
    // perekam quality di tengah flush penuh.
    script(c,
           {"reenter-add(set=0)", "reenter-done",
            "state rand=3 srand=3 quality=65 geometry=0"},
           {"BADPTR", "RpGeometryForAllMaterials"},
           "w125 add flush pra-salin reentransi", 0, -1,
           [&](int) {
               g_pre.reenterMode = 1;
               setRand({0x11110000, 0x22220000, 0x33330000});
           },
           [&](int side) {
               Fixture& F = g_fix[side];
               out("add-far-x31");
               for (int i = 0; i < 31; ++i)
                   reinterpret_cast<void (*)(void*, uint32_t)>(
                       fn[side])(F.far, 0);
               add(side, F.far, 0);
               add(side, F.far, 0);
               add(side, F.far, 1);
           });
    // Set berubah sesudah salin (reentransi set9 di
    // tengah flush penuh): inkremen dilewati, terbukti
    // flush akhir hanya 1 tanaman.
    script(c,
           {"reenter-add(set=9)", "reenter-done",
            "state rand=3 srand=3 quality=65 geometry=0"},
           {"BADPTR", "RpGeometryForAllMaterials"},
           "w125 add set berubah sesudah salin", 0, -1,
           [&](int) {
               g_pre.reenterMode = 2;
               setRand({0x11110000, 0x22220000, 0x33330000});
           },
           [&](int side) {
               Fixture& F = g_fix[side];
               out("add-far-x31");
               for (int i = 0; i < 31; ++i)
                   reinterpret_cast<void (*)(void*, uint32_t)>(
                       fn[side])(F.far, 0);
               add(side, F.far, 0);
               add(side, F.far, 9);
               add(side, F.far, 0);
           });
    // Penuh set7 + reentransi set7: flush pasca-
    // inkremen dan pra-salin dua-duanya tab null.
    script(c,
           {"reenter-add(set=7)", "reenter-done",
            "state rand=2 srand=2 quality=64 geometry=0"},
           {"BADPTR", "RpGeometryForAllMaterials"},
           "w125 add penuh set7 tab null", 7, -1,
           [&](int) {
               g_pre.reenterMode = 3;
               setRand({0x11110000, 0x22220000});
           },
           [&](int side) {
               Fixture& F = g_fix[side];
               out("add-far-x31");
               for (int i = 0; i < 31; ++i)
                   reinterpret_cast<void (*)(void*, uint32_t)>(
                       fn[side])(F.far, 7);
               add(side, F.far, 7);
           });
    // Quality rendah + fade alpha + instans terlalu
    // dekat (3 rand ekstra, tanpa translate/render).
    script(c,
           {"GetFxQuality[sink](GFX)->1",
            "RpGeometryForAllMaterials[sink](GEOMETRY0,cb=CB,"
            "color=321f3f7f)",
            "GetFxQuality[sink](GFX)->2",
            "RpGeometryForAllMaterials[sink](GEOMETRY1,cb=CB,"
            "color=ff7f00fe)",
            "RwFrameTranslate[sink](FRAME1,[41000000,40800000,"
            "00000000],0)",
            "state rand=11 srand=3 quality=2 geometry=2 "
            "setTex=1 translate=1 matrixUpd=1 render=1"},
           {"BADPTR", "RwFrameTranslate[sink](FRAME0"},
           "w125 add quality rendah fade dekat", 0, -1,
           [&](int side) {
               Fixture& F = g_fix[side];
               SideState& S = g_ss[side];
               *S.closeDist = 8.f;
               makePlant(F.plant, 20.f, 0.f, 0.f, 0, 1, 0,
                         rgba(128, 64, 32, 200), 16.f);
               wr<float>(F.plant2, 0x0C, 16.f); // V2.x
               wr<float>(F.plant2, 0x1C, 16.f); // V3.y
               makePlant(F.plant2, 0.f, 0.f, 0.f, 1, 1, 1,
                         rgba(255, 0, 128, 255), 32.f);
               wr<float>(F.plant2, 0x0C, 16.f);
               wr<float>(F.plant2, 0x1C, 16.f);
               g_pre.qualitySeq = {1, 2};
               setRand({0x12345678,
                        0x40000000, 0x20000000, 0, 0, 0,
                        0x40000000, 0x20000000, 0x40000000,
                        0x20000000, 0x60000000});
           },
           [&](int side) {
               Fixture& F = g_fix[side];
               add(side, F.plant, 0);
               add(side, F.plant2, 0);
               add(side, F.far, 1);
           });
    // Mutasi perekam: geometry mengubah far/kamera
    // (tanaman kedua skip), translate mengubah lane
    // modelling sebelum skala.
    script(c,
           {"mutasi-geometry(far=1,camx=100)",
            "mutasi-translate(rx=16,atz=16)",
            "RwMatrixUpdate[sink](MATRIX0,rx=42000000,"
            "uy=40000000,at=3f000000/3f000000/41000000)",
            "state rand=11 srand=2 quality=2 geometry=1 "
            "setTex=0 translate=2 matrixUpd=2 render=2",
            "modelling0=[rx=42800000,uy=40800000,at=3f000000/"
            "3f000000/40800000]",
            "far=3f800000"},
           {"BADPTR", "GEOMETRY1", "RpMaterialSetTexture"},
           "w125 add mutasi perekam geometry translate", 0, -1,
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint16_t>(F.plant, 0x32, 2);
               g_pre.mutateGeom = true;
               g_pre.mutateTranslate = true;
               setRand({0x12345678,
                        0x40000000, 0x20000000, 0x40000000,
                        0x20000000, 0x60000000,
                        0x60000000, 0x40000000, 0x20000000,
                        0x40000000, 0x40000000});
           },
           [&](int side) {
               Fixture& F = g_fix[side];
               add(side, F.plant, 0);
               add(side, F.plant2, 0);
               add(side, F.far, 1);
           });
}

void runSetMat(dt::Ctx& c, void* fn[2]) {
    g_invokeCB = false;
    auto cb = [&](int side, void* mat, void* data) {
        void* ret = reinterpret_cast<void* (*)(void*, void*)>(
            fn[side])(mat, data);
        out("cb(" + tagPtr(mat) + "," + tagPtr(data) +
            ")->" + tagPtr(ret) + " mat=" +
            tagPtr(rd<void*>(mat, 0)) + "/" +
            hex32(rd<uint32_t>(mat, 8)));
    };
    // _pPlantTexture=TEX0 hasil seed flush: sama tanpa
    // sink, beda sink lalu sama lagi.
    script(c,
           {"cb(MATERIAL0,COLORDATA)->MATERIAL0 mat=TEX0/"
            "04030201",
            "RpMaterialSetTexture[sink](MATERIAL0,TEX0)",
            "cb(MATERIAL0,COLORDATA)->MATERIAL0 mat=TEX0/"
            "ff00ff00",
            "state rand=0 srand=0 quality=0 geometry=0 "
            "setTex=1"},
           {"BADPTR"},
           "w125 setmat sama beda sama", 0, 0,
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.material[0], 0x00, F.tex[0]);
           },
           [&](int side) {
               Fixture& F = g_fix[side];
               cb(side, F.material[0], F.colorData);
               wr<void*>(F.material[0], 0x00, F.tex[1]);
               wr<uint32_t>(F.colorData, 0x00, 0xFF00FF00u);
               cb(side, F.material[0], F.colorData);
               cb(side, F.material[0], F.colorData);
           });
    // _pPlantTexture=TEX1: texture null dan TEX2
    // dua-duanya beda, warna 0 dan FF persis.
    script(c,
           {"RpMaterialSetTexture[sink](MATERIAL0,TEX1)",
            "cb(MATERIAL0,COLORDATA)->MATERIAL0 mat=TEX1/"
            "00000000",
            "RpMaterialSetTexture[sink](MATERIAL1,TEX1)",
            "cb(MATERIAL1,COLORDATA)->MATERIAL1 mat=TEX1/"
            "ffffffff",
            "setTex=2"},
           {"BADPTR"},
           "w125 setmat null tex2", 0, 1,
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.material[0], 0x00, nullptr);
               wr<void*>(F.material[1], 0x00, F.tex[2]);
           },
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint32_t>(F.colorData, 0x00, 0u);
               cb(side, F.material[0], F.colorData);
               wr<uint32_t>(F.colorData, 0x00, 0xFFFFFFFFu);
               cb(side, F.material[1], F.colorData);
           });
    // Alias data==material+8: salin ke diri sendiri.
    script(c,
           {"cb(MATERIAL1,MATERIAL1+8)->MATERIAL1 mat=TEX0/"
            "aabbccdd",
            "setTex=0"},
           {"BADPTR", "RpMaterialSetTexture"},
           "w125 setmat alias data warna", 0, 0,
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.material[1], 0x00, F.tex[0]);
               wr<uint32_t>(F.material[1], 0x08, 0xAABBCCDDu);
           },
           [&](int side) {
               Fixture& F = g_fix[side];
               cb(side, F.material[1], F.material[1] + 8);
           });
    // Mutasi perekam SetTexture: warna material+data
    // berubah sesudah salin, panggilan kedua menyalin
    // data baru dan texture sudah sama.
    script(c,
           {"RpMaterialSetTexture[sink](MATERIAL0,TEX2)",
            "mutasi-settex(matcolor=ffffffff,data=55667788)",
            "cb(MATERIAL0,COLORDATA)->MATERIAL0 mat=TEX2/"
            "ffffffff",
            "cb(MATERIAL0,COLORDATA)->MATERIAL0 mat=TEX2/"
            "55667788",
            "setTex=1"},
           {"BADPTR"},
           "w125 setmat mutasi perekam", 0, 2,
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.material[0], 0x00, F.tex[0]);
               wr<uint32_t>(F.colorData, 0x00, 0x11223344u);
               g_pre.mutateSetTex = true;
           },
           [&](int side) {
               Fixture& F = g_fix[side];
               cb(side, F.material[0], F.colorData);
               cb(side, F.material[0], F.colorData);
           });
    // Texture sentinel tak-valid: hanya dibandingkan.
    script(c,
           {"RpMaterialSetTexture[sink](MATERIAL0,TEX0)",
            "cb(MATERIAL0,COLORDATA)->MATERIAL0 mat=TEX0/"
            "04030201",
            "setTex=1"},
           {"BADPTR"},
           "w125 setmat texture sentinel", 0, 0,
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.material[0], 0x00,
                         reinterpret_cast<void*>(uintptr_t(0x1000)));
           },
           [&](int side) {
               Fixture& F = g_fix[side];
               cb(side, F.material[0], F.colorData);
           });
}

} // namespace wave125

// ------------------------------------------------------------- case
DT_TEST(wave125, w125_addtriplant,
        "_ZN14CGrassRenderer11AddTriPlantEP10PPTriPlantj") {
    using namespace wave125;
    Sides sides;
    Guard guard;
    void* fn[2];
    if (!setup(c, sides, fn, 0)) return;
    guard.active = true;
    runAdd(c, fn);
}
DT_TEST(wave125, w125_setmatcolour,
        "_ZL24setMatColourAndTextureCBP10RpMaterialPv") {
    using namespace wave125;
    Sides sides;
    Guard guard;
    void* fn[2];
    if (!setup(c, sides, fn, 1)) return;
    guard.active = true;
    runSetMat(c, fn);
}
