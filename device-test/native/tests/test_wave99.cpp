// Differential A/B wave 99: upgrade parsial gelombang 69 --
// kantong blanket-avoid Grass/CarPlate/BreakObject/
// CCollisionPlugin/FileMgrInit/PlayerSkin yang terlewat:
// 15 simbol, 2532 byte (CPPTriPlantBuffer::Flush 128,
// ChangeCurrentPlantModelsSet 132, GetPPTriPlantPtr 144,
// IncreaseBufferIndex 144; CCustomCarPlateMgr::Initialise
// 228, SetupClump 64, SetupClumpAfterVehicleUpgrade 64,
// SetupMaterialPlateTexture 84, CreatePlateTexture 580,
// LoadPlatecharsetDat 372; BreakManager_c::Render 136,
// Add 76; CCollisionPlugin::PluginAttach 96;
// CFileMgr::Initialise 132; CPlayerSkin::GetSkinTexture
// 152). HEAD fcf0536 (wave98), verified 12.636/18.265
// (69,18%). Ukuran: 548+1392+212+96+132+152 = 2532.
//
// Audit ulang (ledger + regex DT_TEST gen_includes.py +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.471 baris / 1.447 nama unik, semuanya
// `reversed`; sesudah file ini 1.456 / 1.432. Wave98
// menunjuk CCredits::RenderCredits 24804 (616 pasangan
// TheText.Get/PrintCreditText + CFont blanket-avoid,
// mahal per simbol) sebagai kandidat berikutnya, tetapi
// audit ulang menemukan kantong ini jauh lebih murah per
// simbol. Asal parsial: proposals/renderware/
// pipes-custom.md memberi keempat CPPTriPlantBuffer tier
// B ("subset tanpa flush; flush=DrawTriPlants+rand
// reseed dikecualikan"); proposals/worldaudio/
// 03-world-postfx-sprite.md memberi keenam
// CCustomCarPlateMgr tier P (TXD/raster lock, walk
// clump fake+CreatePlateTexture, parse file DATA);
// proposals/saveloadetc/06-entity-break-proc.md memberi
// BreakManager_c::Render/Add parsial (semua slot
// nonaktif hanya render-state; Add delegasi Init);
// proposals/coremath/g04-fileloader.md memberi
// CFileMgr::Initialise tier T (OS archive/ZIP/amazon);
// daftar hindari wave39-98 memuatnya sebagai
// blanket-avoid "Grass", "CarPlate", "BreakObject",
// "CCollision", "FileMgrInit", dan CPlayerSkin::
// GetSkinTexture terlewat sesudah Initialise-nya
// diklaim wave63 (Shutdown 16 ditolak skeleton di sana).
// Alasan itu gugur per simbol oleh infra GOT-recorder
// wave37-98, dengan alasan baru eksplisit: badan
// kelimabelasnya hanya membaca field fabrikasi
// (plant count +0x00/set +0xD08/tabel +0xD10, texture
// raster +0x00/nama +0x20/filter +0x60, raster stride
// +0x24/privateFlags +0x40, material texture +0x00,
// atomic geometry +0x30, break slot aktif +0x01 stride
// 0x28), bercabang atas guard/flag/preset sink, dan
// memanggil sink PLT biasa. Hal yang dulu tampak
// menghalangi dinilai ulang eksplisit: (1) flush plant
// BUKAN sekadar dicatat draw-nya: rand perekam preset
// membuktikan urutan rand()->DrawTriPlants(count,tabel
// set/null bila set>3 unsigned)->count=0->srand(seed
// yang sama), jadi reseed yang dulu mengecualikan jalur
// flush kini oracle persis; argumen matrix ke-4
// DrawTriPlants SENGAJA tidak dicatat karena badan asli
// membiarkan registernya tak terisi (TERAMATI di
// PPTriPlantBuffer.cpp, callee mengabaikannya) --
// mencatatnya akan membandingkan sampah register, bukan
// badan; (2) traversal RpClumpForAllAtomics/
// RpGeometryForAllMaterials perekam menjalankan callback
// statik internal badan (SetCustomCarPlateCB/
// SetCarPlateMatCB dan varian upgrade, SENGAJA TIDAK
// diklaim, ditag urutan kemunculan pertama per run) atas
// atomic/material fabrikasi bernama carplate/carpback/
// lain/null dengan semantik RW dinyatakan di bawah,
// sehingga CreatePlateTexture internal, penggantian
// material, dan propagasi pPlateMaterial terbukti, bukan
// hanya log panggilan; strcasecmp SENGAJA TIDAK dipatch
// (libc sama kedua sisi atas nama fabrikasi); (3) statik
// file-scope CarPlate tanpa slot GOT
// (pLockedCharsetRaster/currentCarPlateDesign/
// pPlateMaterial) tidak dialihkan: ia di-seed oleh badan
// Initialise/Setup itu sendiri yang dijalankan dulu per
// skrip (perekam RwRasterLock mengembalikan raster
// terkunci fabrikasi berpola), lalu log dibersihkan
// sebelum panggilan yang dibandingkan -- state internal
// kedua sisi lahir dari badan masing-masing, bukan dari
// seeder tak-diklaim; global berkelas (pCharsetTex/
// pPlatebackTexTab/WeatherRegion int16/m_txdSlot/
// gString/fileDataArea) dialihkan lewat slot GOT ke
// storage fabrikasi per sisi; (4) LoadPlatecharsetDat
// tidak butuh file DATA asli: SetDir/OpenFile/CloseFile/
// LoadLine perekam preset (baris fabrikasi disalin per
// panggilan karena strtok badan memutasinya; strtok/
// atoi libc asli kedua sisi), jadi parser, clamp
// komponen, quirk file tak ditutup pada <3 token, dan
// terminator ";the end" persis terbukti; (5)
// BreakManager_c::Add memanggil GetFirstFreeSlot satu TU
// (sudah ter-klaim gelombang lain, tidak diklaim ulang,
// tidak dipatch: pencarian slot bebas adalah badan
// bersama yang dijalankan kedua sisi atas array
// fabrikasi) dan BreakObject_c::Init perekam preset di
// seberangnya; (6) PluginAttach mendaftarkan enam
// callback statik internal (tidak diklaim, ditag urutan)
// ke perekam RpClumpRegisterPlugin(Stream) -- identitas
// callback yang berbeda-beda dan hasil registrasi yang
// diabaikan badan terlihat dari log; (7) CFileMgr::
// Initialise tidak butuh arsip OS/ZIP asli:
// OS_FileGetArchiveName perekam mengembalikan salinan
// malloc nama preset (free badan adalah libc asli),
// ZIP_FileCreate/AddStorage/OS_ServiceAppCommand/
// AddAmazonFiles perekam preset. Sink wajib lain diganti
// perekam preset lewat slot GOT di kedua DSO (kandidat
// nama mangled ledger + awalan "rev_" untuk sisi rev;
// semua slot yang ditemukan dipatch). Setup per case
// hanya mematch sink/global mask case itu, jadi slot
// yang hilang hanya menggagalkan case terkait. Klaim
// hanya simbol yang dipanggil literal pada cabang
// pembentuk badannya.
//
// Yang ditolak gelombang ini: sisa daftar hindari
// wave39-98 utuh (CCheat, NVEvent, RwIm2D/CFont sebagai
// klaim, deflate/trees, NvAPKInit/Size/Close, RQ draw/
// texture-target-shader/rqInit/SwapBuffers, CdStream/
// CStreaming sebagai klaim, EmuRenderTarget/barstate/
// ImplShader/EmuShader/ES2Shader, InteriorShop/
// clouds/fluff, baintogl/basprigl, RQES2Texture/Shader,
// C3dMarkers sebagai klaim, im3dpipe sebagai klaim,
// CustomBuilding, RwRenderState sebagai klaim,
// OpenGLLights, CShadowCamera/RealTimeShadow/specialfx
// sebagai klaim, TextureDatabaseRuntime/Entry, PlantMgr
// sebagai klaim, CarPlate/Grass/BreakObject/CCollision/
// FileMgrInit di luar simbol file ini, CAEAudioHardware
// sebagai klaim, p2core, ProcObjects, MP3Bank, AEStream
// sebagai klaim, ColStore/IplStore, Shopping, CRope/
// CRopes, CAEPedSpeech, CPlayerInfo, Fire/Projectile/
// Coronas sebagai klaim, Main/Entity/Renderer/World
// sebagai klaim, HandObject/PedModelInfo/Roadsign/
// MobileMenu, nested Init/Fx Init, loader Init_overlay,
// sisa besar CObject/CCarCtrl/CCamera/CCam/
// CVehicleModelInfo/Vehicle/Audio/Radio, LoadPathSplines,
// CWeapon/CPhysical/CAEVehicleAudioEntity mahal,
// CopyObjectsCB, CMemoryMgr::InternalRealloc, CGridRef::
// Init, CPad::UpdatePads/Update, TexelToColor8888,
// SecuromStateDisplay, DoGameState,
// AND_SystemInitialize, CAEStreamingChannel,
// CAESoundManager::Service, nvGetSystemCapabilities,
// gate/skeleton kecil wave61-98, dtor 4/8-byte + D0/
// gate Shutdown, __cxx_global_array_dtor/
// _GLOBAL__sub_I/fragmen e843419/Java_ JNI, Rs*/
// skeleton ret, RQ/emu/ES2/OpenGL GL hidup, jpeg/
// png_image/mpg123/OpenAL/OAL state mesin, NvAPK/
// NVEvent JNI/EGL hidup, CStreaming/CFileLoader loader
// gate/cache, Interior_c/Group, CPostEffects/
// CWaterLevel/CGlass/CMirrors/CShadows render hidup,
// callback traversal Ped/Models lain). Yang lebih murah
// dari kantong ini ditolak per simbol: CCollisionPlugin::
// SetModelInfo 12 (satu store global tanpa cabang,
// skeleton), CFileMgr::CloseFile 28 (gate satu sink,
// ditolak eksplisit wave63-65), CPlayerSkin::Shutdown 16
// (skeleton, wave63) + RenderFrontendSkinEdit 284
// (deref clump null, trap), CCustomBuildingRenderer::
// Initialise 36/Shutdown 20 (CustomBuilding blanket,
// delegasi gate), MenuScreen::OnBack 80 (MobileMenu),
// CProjectile ctor/D0 + CTaskComplexProstituteSolicit
// dtor (dtor/Projectile), CIdleCam (Camera), RenderQueue
// (RQ), CAEStreamThread (AEStream), CCheat,
// CCustomBuildingPipeline, OALSource,
// TextureDatabaseEntry, ES2Texture, CHAndObject,
// ProcObjectMan_c, CFont, CShadowCamera. Penolakan
// "Grass/CarPlate/BreakObject/CCollision/FileMgrInit"
// sebagai keluarga gugur hanya per simbol dengan alasan
// di atas. CCredits::RenderCredits 24804 dinilai dan
// ditolak gelombang ini: satu simbol 24804 byte jauh
// lebih mahal per simbol dari kantong ini (15 simbol/
// 2532 byte) -- kandidat berikutnya nilai ulang kantong
// CCustomBuildingPipeline 4/648, CFont 7/1920, atau
// CHAndObject/ProcObjectMan_c per simbol sebelum
// CCredits.
//
// Semantik perekam yang memutasi dinyatakan eksplisit:
// RpClumpForAllAtomics/RpGeometryForAllMaterials perekam
// mengiterasi atomic/material fabrikasi preset, memanggil
// callback badan per entri, berhenti + mengembalikan
// null saat callback mengembalikan null (semantik RW),
// selain itu mengembalikan clump/geometry (clump null =
// tanpa iterasi); RwRasterLock perekam mengembalikan
// buffer fabrikasi (charset berpola byte (i*7+3)&0xFF,
// tujuan sentinel 0xEE) atau null preset; RwTextureRead
// mengembalikan texture fabrikasi per nama;
// LoadLine menyalin baris preset berikutnya ke buffer
// fabrikasi; OS_FileGetArchiveName mengembalikan salinan
// malloc; BreakObject_c::Init perekam menulis m_active=1
// pada slotnya bila preset sukses; rand perekam
// mengembalikan antrean preset. Perekam lain hanya
// mencatat argumen persis (pointer ditag nama
// fabrikasinya, callback statik ditag urutan) dan
// mengembalikan preset. Tidak ada TXD/raster/texture/
// clump/material/arsip/file/grass/break hidup: semua
// yang disentuh badan adalah log perekam + storage
// fabrikasi. Perilaku di seberang sink (isi DrawTriPlants,
// TXD pool, raster RW, registry plugin, ZIP/OS, isi
// BreakObject sesudah Init/Render) bukan badan
// fungsi-fungsi ini dan tidak diklaim; model-check
// hadir+absen per skrip memastikan kedua sisi yang
// sama-sama no-op tidak lulus diam-diam. Cabang yang
// sengaja tidak dibandingkan: RwTextureRead null pada
// Initialise CarPlate (deref filter tanpa guard), baris
// kosong LoadPlatecharsetDat (atoi(null)), design >2
// selain 0xFF (baca tabel di luar batas), nama null
// GetSkinTexture (strcmp null), dan matrix DrawTriPlants
// (register tak terisi, dinyatakan di atas).
//
// Klaim file ini: 15 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// ledger/status-overrides.csv + seluruh
// native/tests/*.cpp dengan regex gen_includes.py saat
// file ini ditulis: sisa belum-terklaim 1.471 baris /
// 1.447 nama unik; sesudah file ini 1.456 baris /
// 1.432 nama), dipanggil literal di body case-nya pada
// cabang pembentuk badannya:
//   w99_plant_buffer   CPPTriPlantBuffer::Flush 0x38EDD0
//                      CPPTriPlantBuffer::
//                      ChangeCurrentPlantModelsSet
//                      0x38EBA8
//                      CPPTriPlantBuffer::
//                      GetPPTriPlantPtr 0x38EC2C
//                      CPPTriPlantBuffer::
//                      IncreaseBufferIndex 0x38ECBC
//   w99_plate_init     CCustomCarPlateMgr::Initialise
//                      0x6C863C
//                      CCustomCarPlateMgr::
//                      CreatePlateTexture 0x6C8B14
//                      CCustomCarPlateMgr::
//                      SetupMaterialPlateTexture
//                      0x6C8AC0
//   w99_plate_setup    CCustomCarPlateMgr::SetupClump
//                      0x6C892C
//                      CCustomCarPlateMgr::
//                      SetupClumpAfterVehicleUpgrade
//                      0x6C89A4
//   w99_plate_load     CCustomCarPlateMgr::
//                      LoadPlatecharsetDat 0x6C8D58
//   w99_break_manager  BreakManager_c::Render 0x53B028
//                      BreakManager_c::Add 0x53B0B0
//   w99_collision_plugin CCollisionPlugin::PluginAttach
//                      0x3A3C38
//   w99_filemgr_init   CFileMgr::Initialise 0x4D282C
//   w99_skin_texture   CPlayerSkin::GetSkinTexture
//                      0x6D59C4
//
// Cakupan cabang:
// - Plant: Flush kosong/negatif tanpa sink, flush isi
//   (rand/draw tab set/srand seed sama/count nol), set
//   7/-1 tabel null; Change set sama, set beda kosong/
//   negatif, set beda isi flush tabel lama; GetPtr di
//   bawah/di batas 33, kosong num besar, count 32 num 0,
//   count -1; Increase set beda, di bawah 32, tepat 32,
//   overshoot draw >32, inc negatif.
// - PlateInit: slot 9/-1, filter 0x3301/0x3302, global
//   terisi, lock sukses/gagal; Create sukses (hash glyph
//   8 char persis, privateFlags, filter byte), raster
//   create null, charset raster null, lock tujuan null,
//   locked null, stride nol; SetupMaterial null/create
//   gagal/sukses SetTexture+Destroy.
// - PlateSetup: carplate+carpback+null+lain dua geometry
//   (return material carplate terakhir), design 0xFF
//   region, tanpa carplate return null, atomics kosong;
//   upgrade material null, ganti carplate + carpback
//   design/0xFF, clump null.
// - PlateLoad: komentar+2 baris+token ekstra+terminator,
//   EOF, <3 token tanpa CloseFile, clamp 300/-1.
// - Break: render-state lima persis + slot aktif
//   0/2/63, tak ada aktif, drawLast 0; Add slot bebas
//   pertama Init sukses/gagal, semua aktif.
// - Plugin: dua registrasi id 0x253F2FA enam callback
//   statik berbeda, hasil registrasi diabaikan.
// - FileMgr: dua ZIP+amazon, ZIP null, amazon bit0.
// - Skin: texture ketemu, fallback skins\name.bmp,
//   nama kosong dan $$"" ke generic, gString persis.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada
// di salah satu DSO (panggilan langsung / nama slot di
// luar kandidat, termasuk rand/srand, DrawTriPlants,
// dan global berkelas), setup case terkait gagal
// eksplisit: klaim tidak diturunkan ke bukti state-akhir
// saja dan simbol tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT sink wajib + global di kedua DSO
// dan nama slot rev-nya belum terverifikasi tanpa run.
// Integrator: regen cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py. Case yang lulus
// menaikkan tepat simbol daftarnya; tidak ada yang
// verified karena ditulis.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <cmath>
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

namespace wave99 {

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
std::string fnum(float v) {
    if (std::isnan(v)) return "nan";
    if (std::isinf(v)) return v > 0 ? "inf" : "-inf";
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.6f", (double)v);
    return buf;
}
std::string hexnum(unsigned long long v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "0x%llx", v);
    return buf;
}

// Texture: 0 charset, 1..3 plateback, 4 created,
// 5 carplate, 6 carpback, 7 other, 8 CARPLATE, 9 skin.
// Material: 0 matPlate, 1 matBack, 2 matNone, 3 matOther,
// 4 matPlate2, 5 matBack2, 6 matUpgrade, 7 matTarget.
const char* const kTexTag[10] = {
    "charsetTex", "plateback1", "plateback2", "plateback3",
    "createdTex", "texCarplate", "texCarpback", "texOther",
    "texCarplate2", "skinTex"};
const char* const kMatTag[8] = {"matPlate", "matBack",
                                "matNone",  "matOther",
                                "matPlate2", "matBack2",
                                "matUpgrade", "matTarget"};

struct Fixture {
    alignas(16) unsigned char plant[0xD30];
    void* plantTabs[4][2];
    void* otherTab[2];
    alignas(16) unsigned char textures[10][0x68];
    alignas(16) unsigned char rasters[3][0x48];
    alignas(16) unsigned char materials[8][0x28];
    alignas(16) unsigned char geometries[2][0x40];
    alignas(16) unsigned char atomics[2][0xA8];
    alignas(16) unsigned char clump[0x60];
    alignas(16) unsigned char breakSelf[0xA00];
    alignas(16) unsigned char breakObject[0x40];
    float velocity[3];
    alignas(16) unsigned char zipA[0x20];
    alignas(16) unsigned char zipB[0x20];
    unsigned char lockedPixels[32768];
    unsigned char dstPixels[4096];
    char lineBuf[256];
    uint32_t datBuf[8];
    char gString[256];
    void* charsetTexPtr;
    void* platebackTab[3];
    int16_t weatherRegion;
    uint32_t txdSlot;
    int32_t fileDataArea;
};
Fixture g_fix[2];
int g_side = 0;

struct Preset {
    std::vector<int32_t> randQueue;
    size_t randIdx = 0;
    int32_t findSlot = 9;
    int32_t lockCharsetNull = 0;
    int32_t lockDestNull = 0;
    int32_t rasterCreateNull = 0;
    int32_t textureCreateNull = 0;
    int32_t skinTexFound = 1;
    int32_t atomicCount = 2;
    int32_t matMode = 0; // 0 full, 1 no-carplate, 3 one geom
    std::vector<std::string> lines;
    size_t lineIdx = 0;
    int32_t breakInitResult = 1;
    int32_t pluginResult = 0;
    int32_t pluginStreamResult = 0;
    int32_t zipResult[2] = {1, 2}; // 0 null, 1 zipA, 2 zipB
    size_t zipIdx = 0;
    int32_t amazonResult = 1;
};
Preset g_pre;

void* g_staticCb[8] = {};
int g_staticCbCount = 0;

std::string tagPtr(const void* p) {
    if (!p) return "null";
    Fixture& F = g_fix[g_side];
    if (p == F.plant) return "plant";
    if (p == F.plant + 8) return "plantBuffer";
    for (int i = 0; i < 4; ++i)
        if (p == F.plantTabs[i]) return "plantTab" + num(i);
    if (p == F.otherTab) return "otherTab";
    for (int i = 0; i < 10; ++i)
        if (p == F.textures[i]) return kTexTag[i];
    for (int i = 0; i < 3; ++i)
        if (p == F.rasters[i])
            return i == 0 ? "charsetRaster"
                          : (i == 1 ? "createdRaster"
                                    : "otherRaster");
    for (int i = 0; i < 8; ++i)
        if (p == F.materials[i]) return kMatTag[i];
    for (int i = 0; i < 2; ++i) {
        if (p == F.geometries[i]) return "geom" + num(i);
        if (p == F.atomics[i]) return "atomic" + num(i);
    }
    if (p == F.clump) return "clump";
    if (p == F.breakSelf) return "breakSelf";
    if (p == F.breakObject) return "breakObject";
    if (p == F.velocity) return "velocity";
    if (p == F.zipA) return "zipA";
    if (p == F.zipB) return "zipB";
    if (p == F.lockedPixels) return "lockedPixels";
    if (p == F.dstPixels) return "dstPixels";
    if (p == F.datBuf) return "datBuf";
    // Break slot di dalam breakSelf (stride 0x28).
    const char* base = reinterpret_cast<const char*>(F.breakSelf);
    const char* q = static_cast<const char*>(p);
    if (q >= base && q < base + 0xA00 &&
        (q - base) % 0x28 == 0)
        return "breakSlot" + num((q - base) / 0x28);
    return "other";
}
std::string tagCb(const void* p) {
    if (!p) return "null";
    for (int i = 0; i < g_staticCbCount; ++i)
        if (p == g_staticCb[i]) return "staticCb" + num(i);
    if (g_staticCbCount < 8) {
        g_staticCb[g_staticCbCount] = const_cast<void*>(p);
        return "staticCb" + num(g_staticCbCount++);
    }
    return "cb?";
}
std::string tagData(const void* p) {
    if (!p) return "null";
    std::string t = tagPtr(p);
    if (t != "other") return t;
    // Data teks plat: catat isi string-nya.
    return std::string("\"") +
           std::string(static_cast<const char*>(p), 8) + "\"";
}

void resetRun() {
    g_out.clear();
    g_staticCbCount = 0;
    for (int i = 0; i < 8; ++i) g_staticCb[i] = nullptr;
}

// ---------------------------------------------------------- recorders
int32_t rec_Rand() {
    int32_t r = g_pre.randIdx < g_pre.randQueue.size()
                    ? g_pre.randQueue[g_pre.randIdx++]
                    : 777;
    out("rand()->" + num(r));
    return r;
}
void rec_Srand(uint32_t seed) {
    out("srand(" + num((long long)seed) + ")");
}
int32_t rec_DrawTriPlants(void* plants, int32_t count, void* tab,
                          void* /*matrix: register tak terisi di
                                     badan asli, dinyatakan*/) {
    out("DrawTriPlants(" + tagPtr(plants) + "," + num(count) +
        "," + tagPtr(tab) + ",matrix=ignored)");
    return 1;
}

int32_t rec_FindTxdSlot(const char* name) {
    out(std::string("FindTxdSlot(\"") + (name ? name : "null") +
        "\")->" + num(g_pre.findSlot));
    return g_pre.findSlot;
}
void rec_PushCurrentTxd() { out("PushCurrentTxd()"); }
void rec_SetCurrentTxd(int32_t slot, const char* dbname) {
    out("SetCurrentTxd(" + num(slot) + "," +
        (dbname ? std::string("\"") + dbname + "\""
                : std::string("null")) +
        ")");
}
void rec_PopCurrentTxd() { out("PopCurrentTxd()"); }
void* rec_RwTextureRead(const char* name, const char* mask) {
    Fixture& F = g_fix[g_side];
    void* r = nullptr;
    std::string n = name ? name : "null";
    if (n == "platecharset") r = F.textures[0];
    else if (n == "plateback1") r = F.textures[1];
    else if (n == "plateback2") r = F.textures[2];
    else if (n == "plateback3") r = F.textures[3];
    else if (g_pre.skinTexFound) r = F.textures[9];
    out("RwTextureRead(\"" + n + "\"," +
        (mask ? std::string("\"") + mask + "\""
              : std::string("null")) +
        ")->" + tagPtr(r));
    return r;
}
void rec_RwTextureDestroy(void* tex) {
    out("RwTextureDestroy(" + tagPtr(tex) + ")");
}
void* rec_RwRasterCreate(int32_t w, int32_t h, int32_t depth,
                         int32_t flags) {
    Fixture& F = g_fix[g_side];
    void* r = g_pre.rasterCreateNull ? nullptr
                                     : (void*)F.rasters[1];
    out("RwRasterCreate(" + num(w) + "," + num(h) + "," +
        num(depth) + "," + hexnum((uint32_t)flags) + ")->" +
        tagPtr(r));
    return r;
}
void rec_RwRasterDestroy(void* raster) {
    out("RwRasterDestroy(" + tagPtr(raster) + ")");
}
void* rec_RwRasterLock(void* raster, uint8_t mip, int32_t mode) {
    Fixture& F = g_fix[g_side];
    void* r = nullptr;
    if (raster == F.rasters[0] && !g_pre.lockCharsetNull)
        r = F.lockedPixels;
    if (raster == F.rasters[1] && !g_pre.lockDestNull)
        r = F.dstPixels;
    if (!raster && !g_pre.lockCharsetNull) r = F.lockedPixels;
    out("RwRasterLock(" + tagPtr(raster) + "," + num(mip) + "," +
        num(mode) + ")->" + tagPtr(r));
    return r;
}
void rec_RwRasterUnlock(void* raster) {
    out("RwRasterUnlock(" + tagPtr(raster) + ")");
}
void* rec_RwTextureCreate(void* raster) {
    Fixture& F = g_fix[g_side];
    void* r = g_pre.textureCreateNull ? nullptr
                                      : (void*)F.textures[4];
    out("RwTextureCreate(" + tagPtr(raster) + ")->" + tagPtr(r));
    return r;
}
void rec_RwTextureSetName(void* tex, const char* name) {
    out("RwTextureSetName(" + tagPtr(tex) + ",\"" +
        std::string(name ? name : "null", name ? 8 : 4) + "\")");
}
void* rec_RpMaterialSetTexture(void* mat, void* tex) {
    out("RpMaterialSetTexture(" + tagPtr(mat) + "," +
        tagPtr(tex) + ")");
    return mat;
}
using AtomicCb = void* (*)(void*, void*);
using MaterialCb = void* (*)(void*, void*);
void* rec_ForAllAtomics(void* clump, AtomicCb cb, void* data) {
    Fixture& F = g_fix[g_side];
    out("RpClumpForAllAtomics(" + tagPtr(clump) + "," +
        tagCb(reinterpret_cast<const void*>(cb)) + "," +
        tagData(data) + ")");
    if (!clump) {
        out("RpClumpForAllAtomics(null)->null tanpa iterasi");
        return nullptr;
    }
    for (int i = 0; i < g_pre.atomicCount && i < 2; ++i) {
        void* r = cb(F.atomics[i], data);
        if (!r) {
            out("RpClumpForAllAtomics(" + tagPtr(clump) +
                ")->null stop@atomic" + num(i));
            return nullptr;
        }
    }
    out("RpClumpForAllAtomics(" + tagPtr(clump) + ")->" +
        tagPtr(clump));
    return clump;
}
void* rec_ForAllMaterials(void* geom, MaterialCb cb, void* data) {
    Fixture& F = g_fix[g_side];
    out("RpGeometryForAllMaterials(" + tagPtr(geom) + "," +
        tagCb(reinterpret_cast<const void*>(cb)) + "," +
        tagData(data) + ")");
    int gi = geom == F.geometries[1] ? 1 : 0;
    // Daftar material preset per geometry/mode.
    int mats[4];
    int n = 0;
    if (gi == 0) {
        if (g_pre.matMode == 1) {
            mats[n++] = 1; mats[n++] = 2; mats[n++] = 3;
        } else {
            mats[n++] = 0; mats[n++] = 1;
            mats[n++] = 2; mats[n++] = 3;
        }
    } else {
        if (g_pre.matMode == 1) {
            mats[n++] = 5;
        } else {
            mats[n++] = 4; mats[n++] = 5;
        }
    }
    for (int k = 0; k < n; ++k) {
        void* r = cb(F.materials[mats[k]], data);
        if (!r) {
            out("RpGeometryForAllMaterials(" + tagPtr(geom) +
                ")->null stop@" + kMatTag[mats[k]]);
            return nullptr;
        }
    }
    out("RpGeometryForAllMaterials(" + tagPtr(geom) + ")->" +
        tagPtr(geom));
    return geom;
}
void rec_ReplaceMaterial(void* geom, void* oldMat, void* newMat) {
    out("RpGeometryReplaceOldMaterialWithNewMaterial(" +
        tagPtr(geom) + "," + tagPtr(oldMat) + "," +
        tagPtr(newMat) + ")");
}

void rec_SetDir(const char* dir) {
    out(std::string("CFileMgr::SetDir(\"") + (dir ? dir : "null") +
        "\")");
}
uint64_t rec_OpenFile(const char* name, const char* mode) {
    out(std::string("CFileMgr::OpenFile(\"") +
        (name ? name : "null") + "\",\"" + (mode ? mode : "null") +
        "\")->4660");
    return 4660;
}
int32_t rec_CloseFile(uint64_t file) {
    out("CFileMgr::CloseFile(" + num((long long)file) + ")->0");
    return 0;
}
char* rec_LoadLine(uint64_t file) {
    Fixture& F = g_fix[g_side];
    if (g_pre.lineIdx >= g_pre.lines.size()) {
        out("CFileLoader::LoadLine(" + num((long long)file) +
            ")->null");
        return nullptr;
    }
    const std::string& line = g_pre.lines[g_pre.lineIdx++];
    std::strncpy(F.lineBuf, line.c_str(), sizeof F.lineBuf - 1);
    F.lineBuf[sizeof F.lineBuf - 1] = '\0';
    out("CFileLoader::LoadLine(" + num((long long)file) +
        ")->\"" + line + "\"");
    return F.lineBuf;
}

int32_t rec_RenderStateSet(int32_t state, void* value) {
    out("RwRenderStateSet(" + num(state) + "," +
        num((long long)reinterpret_cast<uintptr_t>(value)) +
        ")->1");
    return 1;
}
void rec_BreakRender(void* self, uint8_t drawLast) {
    out("BreakObject_c::Render(" + tagPtr(self) + "," +
        num(drawLast) + ")");
}
uint8_t rec_BreakInit(void* self, void* object, void* velocity,
                      float velScale, int32_t type) {
    // Mutasi dinyatakan: sukses menandai slot aktif.
    if (g_pre.breakInitResult) wr<uint8_t>(self, 0x01, 1);
    out("BreakObject_c::Init(" + tagPtr(self) + "," +
        tagPtr(object) + "," + tagPtr(velocity) + "," +
        fnum(velScale) + "," + num(type) + ")->" +
        num(g_pre.breakInitResult));
    return (uint8_t)g_pre.breakInitResult;
}

int32_t rec_RegisterPlugin(int32_t size, uint32_t pluginId,
                           void* ctor, void* dtor, void* copy) {
    out("RpClumpRegisterPlugin(" + num(size) + "," +
        hexnum(pluginId) + "," + tagCb(ctor) + "," + tagCb(dtor) +
        "," + tagCb(copy) + ")->" + num(g_pre.pluginResult));
    return g_pre.pluginResult;
}
int32_t rec_RegisterPluginStream(uint32_t pluginId, void* read,
                                 void* write, void* getSize) {
    out("RpClumpRegisterPluginStream(" + hexnum(pluginId) + "," +
        tagCb(read) + "," + tagCb(write) + "," + tagCb(getSize) +
        ")->" + num(g_pre.pluginStreamResult));
    return g_pre.pluginStreamResult;
}

char* rec_ArchiveName(int32_t archive) {
    std::string name = "archive" + num(archive) + ".zip";
    char* copy = static_cast<char*>(std::malloc(name.size() + 1));
    std::memcpy(copy, name.c_str(), name.size() + 1);
    out("OS_FileGetArchiveName(" + num(archive) + ")->\"" + name +
        "\"");
    return copy;
}
void* rec_ZipCreate(const char* name) {
    Fixture& F = g_fix[g_side];
    int32_t choice = g_pre.zipIdx < 2 ? g_pre.zipResult[g_pre.zipIdx++]
                                      : 0;
    void* r = choice == 1 ? (void*)F.zipA
                          : (choice == 2 ? (void*)F.zipB : nullptr);
    out(std::string("ZIP_FileCreate(\"") + (name ? name : "null") +
        "\")->" + tagPtr(r));
    return r;
}
void rec_ZipAddStorage(void* zip) {
    out("ZIP_AddStorage(" + tagPtr(zip) + ")");
}
int32_t rec_ServiceAppCommand(const char* cmd, const char* arg) {
    out(std::string("OS_ServiceAppCommand(\"") +
        (cmd ? cmd : "null") + "\",\"" + (arg ? arg : "null") +
        "\")->" + num(g_pre.amazonResult));
    return g_pre.amazonResult;
}
void rec_AddAmazonFiles(bool flag) {
    out(std::string("AddAmazonFiles(") + (flag ? "1" : "0") + ")");
}

void seedBase(int side) {
    Fixture& F = g_fix[side];
    std::memset(&F, 0, sizeof F);
    g_pre = Preset{};
    // Plant: tabel fabrikasi per set.
    for (int i = 0; i < 4; ++i) {
        F.plantTabs[i][0] = F.atomics[0];
        wr<void*>(F.plant, 0xD10 + i * 8, F.plantTabs[i]);
    }
    // Texture/raster/material fabrikasi.
    const char* texNames[10] = {"platecharset", "plateback1",
                                "plateback2",   "plateback3",
                                "created",      "carplate",
                                "carpback",     "other",
                                "CARPLATE",     "skin"};
    for (int i = 0; i < 10; ++i) {
        wr<void*>(F.textures[i], 0x00,
                  i == 0 ? (void*)F.rasters[0] : (void*)F.rasters[2]);
        std::strncpy(reinterpret_cast<char*>(F.textures[i]) + 0x20,
                     texNames[i], 31);
        wr<uint32_t>(F.textures[i], 0x60,
                     i == 0 ? 0x11111111u
                            : (i <= 3 ? 0x22222222u : 0xAABBCCDDu));
    }
    wr<int32_t>(F.rasters[0], 0x24, 128); // charset stride
    wr<uint16_t>(F.rasters[0], 0x40, 0x1111);
    wr<int32_t>(F.rasters[1], 0x24, 256); // created stride
    wr<uint16_t>(F.rasters[1], 0x40, 0x00F0);
    wr<int32_t>(F.rasters[2], 0x24, 64);
    const int matTex[8] = {5, 6, -1, 7, 8, 6, 9, -1};
    for (int i = 0; i < 8; ++i)
        wr<void*>(F.materials[i], 0x00,
                  matTex[i] >= 0 ? (void*)F.textures[matTex[i]]
                                 : nullptr);
    for (int i = 0; i < 2; ++i)
        wr<void*>(F.atomics[i], 0x30, F.geometries[i]);
    for (size_t i = 0; i < sizeof F.lockedPixels; ++i)
        F.lockedPixels[i] = (unsigned char)((i * 7 + 3) & 0xFF);
    std::memset(F.dstPixels, 0xEE, sizeof F.dstPixels);
    for (int i = 0; i < 8; ++i) F.datBuf[i] = 0xDEADBEEFu;
    std::strcpy(F.gString, "sentinel");
    F.weatherRegion = 2;
    F.txdSlot = 7;
    F.fileDataArea = 7;
    F.velocity[0] = 1.0f;
    F.velocity[1] = 2.0f;
    F.velocity[2] = 3.0f;
}
void setPlant(int side, int32_t count, int32_t set) {
    Fixture& F = g_fix[side];
    wr<int32_t>(F.plant, 0x00, count);
    wr<int32_t>(F.plant, 0xD08, set);
}
void dumpPlant() {
    Fixture& F = g_fix[g_side];
    out("state plantCount=" + num(rd<int32_t>(F.plant, 0x00)) +
        " plantSet=" + num(rd<int32_t>(F.plant, 0xD08)));
}
void dumpPlateGlobals() {
    Fixture& F = g_fix[g_side];
    out("state charsetTex=" + tagPtr(F.charsetTexPtr) +
        " plateback=" + tagPtr(F.platebackTab[0]) + "," +
        tagPtr(F.platebackTab[1]) + "," +
        tagPtr(F.platebackTab[2]) + " charsetFilter=" +
        hexnum(rd<uint32_t>(F.textures[0], 0x60)) +
        " backFilter=" + hexnum(rd<uint32_t>(F.textures[1], 0x60)));
}
void dumpDst() {
    Fixture& F = g_fix[g_side];
    uint32_t hash = 2166136261u;
    for (size_t i = 0; i < sizeof F.dstPixels; ++i) {
        hash ^= F.dstPixels[i];
        hash *= 16777619u;
    }
    out("state dstHash=" + hexnum(hash) + " createdFlags=" +
        hexnum(rd<uint16_t>(F.rasters[1], 0x40)) +
        " createdFilter=" +
        hexnum(rd<uint32_t>(F.textures[4], 0x60)));
}
void dumpDat() {
    Fixture& F = g_fix[g_side];
    std::string s = "state dat";
    for (int i = 0; i < 4; ++i) s += " " + hexnum(F.datBuf[i]);
    out(s);
}
void dumpBreak() {
    Fixture& F = g_fix[g_side];
    std::string s = "state breakActive";
    int shown = 0;
    for (int i = 0; i < 64; ++i)
        if (F.breakSelf[i * 0x28 + 1]) {
            s += " " + num(i);
            ++shown;
        }
    if (!shown) s += " none";
    out(s);
}
void setBreakActive(int side, int idx) {
    g_fix[side].breakSelf[idx * 0x28 + 1] = 1;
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
    ~Sides() { for (auto& p : patches) p.restore(); }
};

constexpr uint32_t kM_plant = 1u << 0;
constexpr uint32_t kM_plateInit = 1u << 1;
constexpr uint32_t kM_plateSetup = 1u << 2;
constexpr uint32_t kM_plateLoad = 1u << 3;
constexpr uint32_t kM_break = 1u << 4;
constexpr uint32_t kM_plugin = 1u << 5;
constexpr uint32_t kM_filemgr = 1u << 6;
constexpr uint32_t kM_skin = 1u << 7;
constexpr uint32_t kM_plate = kM_plateInit | kM_plateSetup;

struct Sink {
    const char* name;
    const char* alt;
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_ZN14CGrassRenderer13DrawTriPlantsEP10PPTriPlantiPP8RpAtomicP11RwMatrixTag",
     nullptr, reinterpret_cast<void*>(&rec_DrawTriPlants), kM_plant},
    {"rand", nullptr, reinterpret_cast<void*>(&rec_Rand), kM_plant},
    {"srand", nullptr, reinterpret_cast<void*>(&rec_Srand), kM_plant},
    {"_ZN9CTxdStore11FindTxdSlotEPKc", nullptr,
     reinterpret_cast<void*>(&rec_FindTxdSlot), kM_plate},
    {"_ZN9CTxdStore14PushCurrentTxdEv", nullptr,
     reinterpret_cast<void*>(&rec_PushCurrentTxd),
     kM_plate | kM_skin},
    {"_ZN9CTxdStore13SetCurrentTxdEiPKc", nullptr,
     reinterpret_cast<void*>(&rec_SetCurrentTxd),
     kM_plate | kM_skin},
    {"_ZN9CTxdStore13PopCurrentTxdEv", nullptr,
     reinterpret_cast<void*>(&rec_PopCurrentTxd), kM_plate | kM_skin},
    {"_Z13RwTextureReadPKcS0_", nullptr,
     reinterpret_cast<void*>(&rec_RwTextureRead),
     kM_plate | kM_skin},
    {"_Z16RwTextureDestroyP9RwTexture", nullptr,
     reinterpret_cast<void*>(&rec_RwTextureDestroy), kM_plate},
    {"_Z15RwRasterCreateiiii", nullptr,
     reinterpret_cast<void*>(&rec_RwRasterCreate), kM_plate},
    {"_Z15RwRasterDestroyP8RwRaster", nullptr,
     reinterpret_cast<void*>(&rec_RwRasterDestroy), kM_plate},
    {"_Z12RwRasterLockP8RwRasterhi", nullptr,
     reinterpret_cast<void*>(&rec_RwRasterLock), kM_plate},
    {"_Z14RwRasterUnlockP8RwRaster", nullptr,
     reinterpret_cast<void*>(&rec_RwRasterUnlock), kM_plate},
    {"_Z15RwTextureCreateP8RwRaster", nullptr,
     reinterpret_cast<void*>(&rec_RwTextureCreate), kM_plate},
    {"_Z16RwTextureSetNameP9RwTexturePKc", nullptr,
     reinterpret_cast<void*>(&rec_RwTextureSetName), kM_plate},
    {"_Z20RpMaterialSetTextureP10RpMaterialP9RwTexture", nullptr,
     reinterpret_cast<void*>(&rec_RpMaterialSetTexture), kM_plate},
    {"_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_",
     nullptr, reinterpret_cast<void*>(&rec_ForAllAtomics),
     kM_plateSetup},
    {"_Z25RpGeometryForAllMaterialsP10RpGeometryPFP10RpMaterialS2_PvES3_",
     nullptr, reinterpret_cast<void*>(&rec_ForAllMaterials),
     kM_plateSetup},
    {"_Z43RpGeometryReplaceOldMaterialWithNewMaterialP10RpGeometryP10RpMaterialS2_",
     nullptr, reinterpret_cast<void*>(&rec_ReplaceMaterial),
     kM_plateSetup},
    {"_ZN8CFileMgr6SetDirEPKc", nullptr,
     reinterpret_cast<void*>(&rec_SetDir), kM_plateLoad},
    {"_ZN8CFileMgr8OpenFileEPKcS1_", nullptr,
     reinterpret_cast<void*>(&rec_OpenFile), kM_plateLoad},
    {"_ZN8CFileMgr9CloseFileEy", nullptr,
     reinterpret_cast<void*>(&rec_CloseFile), kM_plateLoad},
    {"_ZN11CFileLoader8LoadLineEy", nullptr,
     reinterpret_cast<void*>(&rec_LoadLine), kM_plateLoad},
    {"_Z16RwRenderStateSet13RwRenderStatePv", nullptr,
     reinterpret_cast<void*>(&rec_RenderStateSet), kM_break},
    {"_ZN13BreakObject_c6RenderEh", nullptr,
     reinterpret_cast<void*>(&rec_BreakRender), kM_break},
    {"_ZN13BreakObject_c4InitEP7CObjectP5RwV3dfi", nullptr,
     reinterpret_cast<void*>(&rec_BreakInit), kM_break},
    {"_Z21RpClumpRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE", nullptr,
     reinterpret_cast<void*>(&rec_RegisterPlugin), kM_plugin},
    {"_Z27RpClumpRegisterPluginStreamjPFP8RwStreamS0_iPviiEPFS0_S0_iPKviiEPFiS5_iiE",
     nullptr, reinterpret_cast<void*>(&rec_RegisterPluginStream),
     kM_plugin},
    {"_Z21OS_FileGetArchiveName13OSFileArchive", nullptr,
     reinterpret_cast<void*>(&rec_ArchiveName), kM_filemgr},
    {"_Z14ZIP_FileCreatePKc", nullptr,
     reinterpret_cast<void*>(&rec_ZipCreate), kM_filemgr},
    {"_Z14ZIP_AddStorageP7ZIPFile", nullptr,
     reinterpret_cast<void*>(&rec_ZipAddStorage), kM_filemgr},
    {"_Z20OS_ServiceAppCommandPKcS0_", nullptr,
     reinterpret_cast<void*>(&rec_ServiceAppCommand), kM_filemgr},
    {"_Z14AddAmazonFilesb", nullptr,
     reinterpret_cast<void*>(&rec_AddAmazonFiles), kM_filemgr},
};

struct Fns {
    void* fn[15][2];
};
const char* const kClaimNames[15] = {
    "_ZN17CPPTriPlantBuffer27ChangeCurrentPlantModelsSetEi",
    "_ZN17CPPTriPlantBuffer16GetPPTriPlantPtrEi",
    "_ZN17CPPTriPlantBuffer19IncreaseBufferIndexEii",
    "_ZN17CPPTriPlantBuffer5FlushEv",
    "_ZN18CCustomCarPlateMgr10InitialiseEv",
    "_ZN18CCustomCarPlateMgr10SetupClumpEP7RpClumpPch",
    "_ZN18CCustomCarPlateMgr29SetupClumpAfterVehicleUpgradeEP7RpClumpP10RpMaterialh",
    "_ZN18CCustomCarPlateMgr25SetupMaterialPlateTextureEP10RpMaterialPch",
    "_ZN18CCustomCarPlateMgr18CreatePlateTextureEPch",
    "_ZN18CCustomCarPlateMgr19LoadPlatecharsetDatEPKcPhii",
    "_ZN14BreakManager_c6RenderEh",
    "_ZN14BreakManager_c3AddEP7CObjectP5RwV3dfi",
    "_ZN16CCollisionPlugin12PluginAttachEv",
    "_ZN8CFileMgr10InitialiseEv",
    "_ZN11CPlayerSkin14GetSkinTextureEPKc",
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    for (int i = 0; i < 15; ++i) {
        f.fn[i][0] = c.origFn(kClaimNames[i]);
        f.fn[i][1] = c.revFn(kClaimNames[i]);
        if (!f.fn[i][0] || !f.fn[i][1]) {
            c.check(false, kClaimNames[i]);
            return false;
        }
    }
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = f.fn[0][side];
        for (void** slot : findGotSlots(anchor, name.c_str())) {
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
            if (!(sink.mask & want)) continue;
            bool found = false;
            if (side) {
                patchSlots(side, std::string("rev_") + sink.name,
                           sink.fn, found);
                if (sink.alt)
                    patchSlots(side, std::string("rev_") + sink.alt,
                               sink.fn, found);
            }
            patchSlots(side, sink.name, sink.fn, found);
            if (sink.alt) patchSlots(side, sink.alt, sink.fn, found);
            c.check(found,
                    (std::string("w99 slot GOT ") +
                     (side ? "rev " : "orig ") + sink.name)
                        .c_str());
            if (!found) ok = false;
        }
        struct Global {
            const char* name;
            const char* alt;
            void* value;
            uint32_t mask;
        };
        Fixture& F = g_fix[side];
        const Global globals[] = {
            {"_ZN18CCustomCarPlateMgr12pCharsetTexE", nullptr,
             (void*)&F.charsetTexPtr, kM_plate},
            {"_ZN18CCustomCarPlateMgr18pPlatebackTexTabE", nullptr,
             (void*)F.platebackTab, kM_plate},
            {"_ZN8CWeather13WeatherRegionE", nullptr,
             (void*)&F.weatherRegion, kM_plateSetup},
            {"_ZN8CFileMgr12fileDataAreaE", nullptr,
             (void*)&F.fileDataArea, kM_filemgr},
            {"_ZN11CPlayerSkin9m_txdSlotE", nullptr,
             (void*)&F.txdSlot, kM_skin},
            {"gString", "_Z7gString", (void*)F.gString, kM_skin},
        };
        for (const Global& g : globals) {
            if (!(g.mask & want)) continue;
            bool found = false;
            if (side) {
                patchSlots(side, std::string("rev_") + g.name,
                           g.value, found);
                if (g.alt)
                    patchSlots(side, std::string("rev_") + g.alt,
                               g.value, found);
            }
            patchSlots(side, g.name, g.value, found);
            if (g.alt) patchSlots(side, g.alt, g.value, found);
            c.check(found,
                    (std::string("w99 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w99 GOT patch sink+global kantong blanket");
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

} // namespace wave99

// ------------------------------------------------------------- cases
DT_TEST(wave99, w99_plant_buffer,
        "_ZN17CPPTriPlantBuffer5FlushEv",
        "_ZN17CPPTriPlantBuffer27ChangeCurrentPlantModelsSetEi",
        "_ZN17CPPTriPlantBuffer16GetPPTriPlantPtrEi",
        "_ZN17CPPTriPlantBuffer19IncreaseBufferIndexEii") {
    using namespace wave99;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_plant)) return;
    using ChangeFn = void (*)(void*, int32_t);
    using GetPtrFn = void* (*)(void*, int32_t);
    using IncreaseFn = void (*)(void*, int32_t, int32_t);
    using FlushFn = void (*)(void*);
    auto runGet = [&](int side, int32_t count, int32_t set,
                      int32_t n) {
        Fixture& F = g_fix[side];
        setPlant(side, count, set);
        void* r = reinterpret_cast<GetPtrFn>(f.fn[1][side])(
            F.plant, n);
        long long off =
            (static_cast<char*>(r) -
             reinterpret_cast<char*>(F.plant + 8)) /
            0x68;
        out("result=plantBuffer+" + num(off));
        dumpPlant();
    };
    script(c, {"state plantCount=0 plantSet=2"},
           {"DrawTriPlants", "rand()"},
           "w99 plant flush kosong tanpa sink", [&](int side) {
               Fixture& F = g_fix[side];
               setPlant(side, 0, 2);
               reinterpret_cast<FlushFn>(f.fn[3][side])(F.plant);
               dumpPlant();
           });
    script(c, {"state plantCount=-5 plantSet=2"},
           {"DrawTriPlants", "srand"},
           "w99 plant flush negatif tanpa sink", [&](int side) {
               Fixture& F = g_fix[side];
               setPlant(side, -5, 2);
               reinterpret_cast<FlushFn>(f.fn[3][side])(F.plant);
               dumpPlant();
           });
    script(c,
           {"rand()->12345\nDrawTriPlants(plantBuffer,5,"
            "plantTab2,matrix=ignored)\nsrand(12345)",
            "state plantCount=0 plantSet=2"},
           {"plantTab1", "srand(777)"},
           "w99 plant flush isi rand draw srand seed sama",
           [&](int side) {
               Fixture& F = g_fix[side];
               setPlant(side, 5, 2);
               g_pre.randQueue = {12345};
               reinterpret_cast<FlushFn>(f.fn[3][side])(F.plant);
               dumpPlant();
           });
    script(c,
           {"DrawTriPlants(plantBuffer,3,null,matrix=ignored)",
            "srand(99)", "state plantCount=0 plantSet=7"},
           {"plantTab"},
           "w99 plant flush set tujuh tabel null", [&](int side) {
               Fixture& F = g_fix[side];
               setPlant(side, 3, 7);
               g_pre.randQueue = {99};
               reinterpret_cast<FlushFn>(f.fn[3][side])(F.plant);
               dumpPlant();
           });
    script(c,
           {"DrawTriPlants(plantBuffer,3,null,matrix=ignored)",
            "state plantCount=0 plantSet=-1"},
           {"plantTab"},
           "w99 plant flush set negatif tabel null",
           [&](int side) {
               Fixture& F = g_fix[side];
               setPlant(side, 3, -1);
               g_pre.randQueue = {99};
               reinterpret_cast<FlushFn>(f.fn[3][side])(F.plant);
               dumpPlant();
           });
    script(c, {"state plantCount=5 plantSet=2"},
           {"DrawTriPlants", "rand()"},
           "w99 plant change set sama tanpa flush",
           [&](int side) {
               Fixture& F = g_fix[side];
               setPlant(side, 5, 2);
               reinterpret_cast<ChangeFn>(f.fn[0][side])(F.plant, 2);
               dumpPlant();
           });
    script(c, {"state plantCount=0 plantSet=3"},
           {"DrawTriPlants"},
           "w99 plant change set beda kosong hanya simpan",
           [&](int side) {
               Fixture& F = g_fix[side];
               setPlant(side, 0, 1);
               reinterpret_cast<ChangeFn>(f.fn[0][side])(F.plant, 3);
               dumpPlant();
           });
    script(c, {"state plantCount=-2 plantSet=3"},
           {"DrawTriPlants", "srand"},
           "w99 plant change negatif tak direset", [&](int side) {
               Fixture& F = g_fix[side];
               setPlant(side, -2, 1);
               reinterpret_cast<ChangeFn>(f.fn[0][side])(F.plant, 3);
               dumpPlant();
           });
    script(c,
           {"DrawTriPlants(plantBuffer,4,plantTab1,"
            "matrix=ignored)",
            "srand(4242)", "state plantCount=0 plantSet=3"},
           {"plantTab3"},
           "w99 plant change isi flush tabel lama", [&](int side) {
               Fixture& F = g_fix[side];
               setPlant(side, 4, 1);
               g_pre.randQueue = {4242};
               reinterpret_cast<ChangeFn>(f.fn[0][side])(F.plant, 3);
               dumpPlant();
           });
    script(c, {"result=plantBuffer+10",
               "state plantCount=10 plantSet=0"},
           {"DrawTriPlants"},
           "w99 plant getptr di bawah batas", [&](int side) {
               runGet(side, 10, 0, 22);
           });
    script(c,
           {"DrawTriPlants(plantBuffer,10,plantTab0,"
            "matrix=ignored)",
            "result=plantBuffer+0",
            "state plantCount=0 plantSet=0"},
           {"result=plantBuffer+10"},
           "w99 plant getptr batas 33 flush", [&](int side) {
               g_pre.randQueue = {5150};
               runGet(side, 10, 0, 23);
           });
    script(c, {"result=plantBuffer+0",
               "state plantCount=0 plantSet=0"},
           {"DrawTriPlants"},
           "w99 plant getptr kosong num besar", [&](int side) {
               runGet(side, 0, 0, 100);
           });
    script(c, {"result=plantBuffer+32",
               "state plantCount=32 plantSet=0"},
           {"DrawTriPlants"},
           "w99 plant getptr count32 num0", [&](int side) {
               runGet(side, 32, 0, 0);
           });
    script(c, {"result=plantBuffer+-1",
               "state plantCount=-1 plantSet=0"},
           {"DrawTriPlants"},
           "w99 plant getptr count negatif", [&](int side) {
               runGet(side, -1, 0, 100);
           });
    script(c, {"state plantCount=10 plantSet=1"},
           {"DrawTriPlants"},
           "w99 plant increase set beda no-op", [&](int side) {
               Fixture& F = g_fix[side];
               setPlant(side, 10, 1);
               reinterpret_cast<IncreaseFn>(f.fn[2][side])(
                   F.plant, 2, 30);
               dumpPlant();
           });
    script(c, {"state plantCount=31 plantSet=1"},
           {"DrawTriPlants"},
           "w99 plant increase di bawah 32", [&](int side) {
               Fixture& F = g_fix[side];
               setPlant(side, 10, 1);
               reinterpret_cast<IncreaseFn>(f.fn[2][side])(
                   F.plant, 1, 21);
               dumpPlant();
           });
    script(c,
           {"DrawTriPlants(plantBuffer,32,plantTab1,"
            "matrix=ignored)",
            "state plantCount=0 plantSet=1"},
           {},
           "w99 plant increase tepat 32 flush", [&](int side) {
               Fixture& F = g_fix[side];
               setPlant(side, 10, 1);
               g_pre.randQueue = {6006};
               reinterpret_cast<IncreaseFn>(f.fn[2][side])(
                   F.plant, 1, 22);
               dumpPlant();
           });
    script(c,
           {"DrawTriPlants(plantBuffer,40,plantTab1,"
            "matrix=ignored)",
            "srand(7007)", "state plantCount=0 plantSet=1"},
           {},
           "w99 plant increase overshoot draw 40", [&](int side) {
               Fixture& F = g_fix[side];
               setPlant(side, 30, 1);
               g_pre.randQueue = {7007};
               reinterpret_cast<IncreaseFn>(f.fn[2][side])(
                   F.plant, 1, 10);
               dumpPlant();
           });
    script(c, {"state plantCount=5 plantSet=1"},
           {"DrawTriPlants"},
           "w99 plant increase inc negatif", [&](int side) {
               Fixture& F = g_fix[side];
               setPlant(side, 10, 1);
               reinterpret_cast<IncreaseFn>(f.fn[2][side])(
                   F.plant, 1, -5);
               dumpPlant();
           });
}

DT_TEST(wave99, w99_plate_init,
        "_ZN18CCustomCarPlateMgr10InitialiseEv",
        "_ZN18CCustomCarPlateMgr18CreatePlateTextureEPch",
        "_ZN18CCustomCarPlateMgr25SetupMaterialPlateTextureEP10RpMaterialPch") {
    using namespace wave99;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_plateInit)) return;
    using InitFn = uint8_t (*)();
    using CreateFn = void* (*)(char*, uint8_t);
    using SetupMatFn = void* (*)(void*, char*, uint8_t);
    auto seedPlate = [&](int side) {
        (void)side;
        reinterpret_cast<InitFn>(f.fn[4][side])();
        resetRun();
    };
    script(c,
           {"FindTxdSlot(\"vehicle\")->9\nPushCurrentTxd()\n"
            "SetCurrentTxd(9,null)\n"
            "RwTextureRead(\"platecharset\",null)->charsetTex",
            "RwTextureRead(\"plateback3\",null)->plateback3\n"
            "PopCurrentTxd()\n"
            "RwRasterLock(charsetRaster,0,2)->lockedPixels",
            "result=1",
            "state charsetTex=charsetTex "
            "plateback=plateback1,plateback2,plateback3 "
            "charsetFilter=0x11113301 backFilter=0x22223302"},
           {"RwRasterCreate"},
           "w99 plate initialise slot9 lock sukses",
           [&](int side) {
               uint8_t r = reinterpret_cast<InitFn>(f.fn[4][side])();
               out("result=" + num(r));
               dumpPlateGlobals();
           });
    script(c,
           {"SetCurrentTxd(-1,null)",
            "RwRasterLock(charsetRaster,0,2)->null", "result=0",
            "state charsetTex=charsetTex"},
           {},
           "w99 plate initialise slot minus lock gagal",
           [&](int side) {
               g_pre.findSlot = -1;
               g_pre.lockCharsetNull = 1;
               uint8_t r = reinterpret_cast<InitFn>(f.fn[4][side])();
               out("result=" + num(r));
               dumpPlateGlobals();
           });
    script(c,
           {"RwRasterCreate(64,16,32,0x1504)->createdRaster",
            "RwRasterLock(createdRaster,0,5)->dstPixels",
            "RwRasterUnlock(createdRaster)",
            "RwTextureCreate(createdRaster)->createdTex",
            "RwTextureSetName(createdTex,\"AB12CD34\")",
            "result=createdTex",
            "state dstHash=0x4692fdc5 createdFlags=0x2f0 "
            "createdFilter=0xaabbcc01"},
           {"RwRasterDestroy"},
           "w99 plate create glyph hash persis", [&](int side) {
               seedPlate(side);
               char text[] = "AB12CD34";
               void* r = reinterpret_cast<CreateFn>(f.fn[8][side])(
                   text, 2);
               out(std::string("result=") + tagPtr(r));
               dumpDst();
           });
    script(c,
           {"RwRasterCreate(64,16,32,0x1504)->null",
            "result=null"},
           {"RwRasterLock", "RwTextureCreate"},
           "w99 plate create raster null", [&](int side) {
               seedPlate(side);
               g_pre.rasterCreateNull = 1;
               char text[] = "AB12CD34";
               void* r = reinterpret_cast<CreateFn>(f.fn[8][side])(
                   text, 0);
               out(std::string("result=") + tagPtr(r));
               dumpDst();
           });
    script(c,
           {"RwRasterDestroy(createdRaster)", "result=null"},
           {"RwRasterLock(createdRaster", "RwTextureCreate"},
           "w99 plate create charset raster null",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.textures[0], 0x00, nullptr);
               seedPlate(side);
               char text[] = "AB12CD34";
               void* r = reinterpret_cast<CreateFn>(f.fn[8][side])(
                   text, 0);
               out(std::string("result=") + tagPtr(r));
           });
    script(c,
           {"RwRasterLock(createdRaster,0,5)->null",
            "RwRasterDestroy(createdRaster)", "result=null"},
           {"RwTextureCreate"},
           "w99 plate create lock tujuan null", [&](int side) {
               seedPlate(side);
               g_pre.lockDestNull = 1;
               char text[] = "AB12CD34";
               void* r = reinterpret_cast<CreateFn>(f.fn[8][side])(
                   text, 0);
               out(std::string("result=") + tagPtr(r));
           });
    script(c,
           {"RwRasterLock(createdRaster,0,5)->dstPixels",
            "RwRasterDestroy(createdRaster)", "result=null"},
           {"RwTextureCreate", "RwRasterUnlock"},
           "w99 plate create locked charset null",
           [&](int side) {
               g_pre.lockCharsetNull = 1;
               seedPlate(side);
               char text[] = "AB12CD34";
               void* r = reinterpret_cast<CreateFn>(f.fn[8][side])(
                   text, 0);
               out(std::string("result=") + tagPtr(r));
           });
    script(c,
           {"RwRasterDestroy(createdRaster)", "result=null"},
           {"RwTextureCreate"},
           "w99 plate create stride charset nol", [&](int side) {
               Fixture& F = g_fix[side];
               seedPlate(side);
               wr<int32_t>(F.rasters[0], 0x24, 0);
               char text[] = "AB12CD34";
               void* r = reinterpret_cast<CreateFn>(f.fn[8][side])(
                   text, 0);
               out(std::string("result=") + tagPtr(r));
           });
    script(c, {"result=null"}, {"RwRasterCreate"},
           "w99 plate setupmaterial null", [&](int side) {
               seedPlate(side);
               char text[] = "AB12CD34";
               void* r = reinterpret_cast<SetupMatFn>(f.fn[7][side])(
                   nullptr, text, 1);
               out(std::string("result=") + tagPtr(r));
           });
    script(c, {"result=null"}, {"RpMaterialSetTexture"},
           "w99 plate setupmaterial create gagal",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedPlate(side);
               g_pre.rasterCreateNull = 1;
               char text[] = "AB12CD34";
               void* r = reinterpret_cast<SetupMatFn>(f.fn[7][side])(
                   F.materials[7], text, 1);
               out(std::string("result=") + tagPtr(r));
           });
    script(c,
           {"RpMaterialSetTexture(matTarget,createdTex)",
            "RwTextureDestroy(createdTex)", "result=matTarget",
            "state dstHash=0x4692fdc5"},
           {},
           "w99 plate setupmaterial sukses", [&](int side) {
               Fixture& F = g_fix[side];
               seedPlate(side);
               char text[] = "AB12CD34";
               void* r = reinterpret_cast<SetupMatFn>(f.fn[7][side])(
                   F.materials[7], text, 1);
               out(std::string("result=") + tagPtr(r));
               dumpDst();
           });
}

DT_TEST(wave99, w99_plate_setup,
        "_ZN18CCustomCarPlateMgr10SetupClumpEP7RpClumpPch",
        "_ZN18CCustomCarPlateMgr29SetupClumpAfterVehicleUpgradeEP7RpClumpP10RpMaterialh") {
    using namespace wave99;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_plateSetup)) return;
    using InitFn = uint8_t (*)();
    using SetupFn = void* (*)(void*, char*, uint8_t);
    using UpgradeFn = uint8_t (*)(void*, void*, uint8_t);
    auto seedPlate = [&](int side) {
        reinterpret_cast<InitFn>(f.fn[4][side])();
        resetRun();
    };
    script(c,
           {"RpClumpForAllAtomics(clump,staticCb0,"
            "\"AB12CD34\")",
            "RpGeometryForAllMaterials(geom0,staticCb1,"
            "\"AB12CD34\")",
            "RpMaterialSetTexture(matPlate,createdTex)",
            "RpMaterialSetTexture(matBack,plateback3)",
            "RpMaterialSetTexture(matPlate2,createdTex)",
            "RpMaterialSetTexture(matBack2,plateback3)",
            "result=matPlate2"},
           {"RpGeometryReplaceOldMaterialWithNewMaterial"},
           "w99 plate setupclump carplate carpback dua geom",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedPlate(side);
               char text[] = "AB12CD34";
               void* r = reinterpret_cast<SetupFn>(f.fn[5][side])(
                   F.clump, text, 2);
               out(std::string("result=") + tagPtr(r));
               dumpDst();
           });
    script(c,
           {"RpMaterialSetTexture(matBack,plateback2)",
            "result=matPlate2"},
           {"plateback1)", "plateback3)"},
           "w99 plate setupclump design ff region3",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedPlate(side);
               F.weatherRegion = 3;
               char text[] = "AB12CD34";
               void* r = reinterpret_cast<SetupFn>(f.fn[5][side])(
                   F.clump, text, 0xFF);
               out(std::string("result=") + tagPtr(r));
           });
    script(c,
           {"RpMaterialSetTexture(matBack,plateback1)",
            "result=null"},
           {"RwRasterCreate", "matPlate,"},
           "w99 plate setupclump tanpa carplate", [&](int side) {
               Fixture& F = g_fix[side];
               seedPlate(side);
               g_pre.matMode = 1;
               char text[] = "AB12CD34";
               void* r = reinterpret_cast<SetupFn>(f.fn[5][side])(
                   F.clump, text, 0);
               out(std::string("result=") + tagPtr(r));
           });
    script(c, {"result=null"},
           {"RpGeometryForAllMaterials", "RwRasterCreate"},
           "w99 plate setupclump atomics kosong", [&](int side) {
               Fixture& F = g_fix[side];
               seedPlate(side);
               g_pre.atomicCount = 0;
               char text[] = "AB12CD34";
               void* r = reinterpret_cast<SetupFn>(f.fn[5][side])(
                   F.clump, text, 0);
               out(std::string("result=") + tagPtr(r));
           });
    script(c, {"result=0"}, {"RpClumpForAllAtomics"},
           "w99 plate upgrade material null", [&](int side) {
               Fixture& F = g_fix[side];
               seedPlate(side);
               uint8_t r = reinterpret_cast<UpgradeFn>(f.fn[6][side])(
                   F.clump, nullptr, 0);
               out("result=" + num(r));
           });
    script(c,
           {"RpClumpForAllAtomics(clump,staticCb0,null)",
            "RpGeometryForAllMaterials(geom0,staticCb1,geom0)",
            "RpGeometryReplaceOldMaterialWithNewMaterial("
            "geom0,matPlate,matUpgrade)",
            "RpMaterialSetTexture(matBack,plateback1)",
            "RpGeometryReplaceOldMaterialWithNewMaterial("
            "geom1,matPlate2,matUpgrade)",
            "result=1"},
           {"RwRasterCreate"},
           "w99 plate upgrade ganti carplate design0",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedPlate(side);
               uint8_t r = reinterpret_cast<UpgradeFn>(f.fn[6][side])(
                   F.clump, F.materials[6], 0);
               out("result=" + num(r));
           });
    script(c,
           {"RpMaterialSetTexture(matBack,plateback3)",
            "result=1"},
           {"plateback1)"},
           "w99 plate upgrade design ff region1", [&](int side) {
               Fixture& F = g_fix[side];
               seedPlate(side);
               F.weatherRegion = 1;
               uint8_t r = reinterpret_cast<UpgradeFn>(f.fn[6][side])(
                   F.clump, F.materials[6], 0xFF);
               out("result=" + num(r));
           });
    script(c,
           {"RpClumpForAllAtomics(null,staticCb0,null)",
            "RpClumpForAllAtomics(null)->null tanpa iterasi",
            "result=1"},
           {"RpGeometryForAllMaterials"},
           "w99 plate upgrade clump null", [&](int side) {
               Fixture& F = g_fix[side];
               seedPlate(side);
               uint8_t r = reinterpret_cast<UpgradeFn>(f.fn[6][side])(
                   nullptr, F.materials[6], 0);
               out("result=" + num(r));
           });
}

DT_TEST(wave99, w99_plate_load,
        "_ZN18CCustomCarPlateMgr19LoadPlatecharsetDatEPKcPhii") {
    using namespace wave99;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_plateLoad)) return;
    using LoadFn = uint8_t (*)(const char*, uint8_t*, int32_t,
                               int32_t);
    script(c,
           {"CFileMgr::SetDir(\"DATA\")",
            "CFileMgr::OpenFile(\"plate.dat\",\"r\")->4660",
            "CFileMgr::SetDir(\"\")",
            "CFileLoader::LoadLine(4660)->\";comment\"",
            "CFileLoader::LoadLine(4660)->\"255 128 0\"",
            "CFileLoader::LoadLine(4660)->\"300 -1 16 extra\"",
            "CFileLoader::LoadLine(4660)->\";the end\"",
            "CFileMgr::CloseFile(4660)->0", "result=1",
            "state dat 0x800080ff 0x8010ffff 0xdeadbeef "
            "0xdeadbeef"},
           {"LoadLine(4660)->\"9 9 9\""},
           "w99 plate load komentar clamp terminator",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.lines = {";comment", "255 128 0",
                              "300 -1 16 extra", ";the end",
                              "9 9 9"};
               uint8_t r = reinterpret_cast<LoadFn>(f.fn[9][side])(
                   "plate.dat",
                   reinterpret_cast<uint8_t*>(F.datBuf), 111, 222);
               out("result=" + num(r));
               dumpDat();
           });
    script(c,
           {"CFileLoader::LoadLine(4660)->\"1 2 3\"",
            "CFileLoader::LoadLine(4660)->null",
            "CFileMgr::CloseFile(4660)->0", "result=1",
            "state dat 0x80030201 0xdeadbeef"},
           {},
           "w99 plate load eof", [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.lines = {"1 2 3"};
               uint8_t r = reinterpret_cast<LoadFn>(f.fn[9][side])(
                   "x.dat", reinterpret_cast<uint8_t*>(F.datBuf),
                   0, 0);
               out("result=" + num(r));
               dumpDat();
           });
    script(c,
           {"CFileLoader::LoadLine(4660)->\"10 20\"",
            "result=0", "state dat 0xdeadbeef 0xdeadbeef"},
           {"CFileMgr::CloseFile"},
           "w99 plate load kurang tiga token file terbuka",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.lines = {"10 20", "1 2 3"};
               uint8_t r = reinterpret_cast<LoadFn>(f.fn[9][side])(
                   "x.dat", reinterpret_cast<uint8_t*>(F.datBuf),
                   0, 0);
               out("result=" + num(r));
               dumpDat();
           });
    script(c,
           {"CFileLoader::LoadLine(4660)->\";the end \"",
            "state dat 0x80000000 0xdeadbeef", "result=1"},
           {},
           "w99 plate load terminator tak persis komentar",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.lines = {";the end ", "0 0 0", ";the end"};
               uint8_t r = reinterpret_cast<LoadFn>(f.fn[9][side])(
                   "x.dat", reinterpret_cast<uint8_t*>(F.datBuf),
                   0, 0);
               out("result=" + num(r));
               dumpDat();
           });
}

DT_TEST(wave99, w99_break_manager,
        "_ZN14BreakManager_c6RenderEh",
        "_ZN14BreakManager_c3AddEP7CObjectP5RwV3dfi") {
    using namespace wave99;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_break)) return;
    using RenderFn = void (*)(void*, uint8_t);
    using AddFn = uint8_t (*)(void*, void*, void*, float, int32_t);
    script(c,
           {"RwRenderStateSet(12,1)->1\nRwRenderStateSet(10,5)"
            "->1\nRwRenderStateSet(11,6)->1\n"
            "RwRenderStateSet(14,1)->1\nRwRenderStateSet(8,0)"
            "->1",
            "BreakObject_c::Render(breakSlot0,1)",
            "BreakObject_c::Render(breakSlot2,1)",
            "BreakObject_c::Render(breakSlot63,1)",
            "state breakActive 0 2 63"},
           {"breakSlot1", "breakSlot62"},
           "w99 break render slot aktif drawlast1",
           [&](int side) {
               Fixture& F = g_fix[side];
               setBreakActive(side, 0);
               setBreakActive(side, 2);
               setBreakActive(side, 63);
               reinterpret_cast<RenderFn>(f.fn[10][side])(
                   F.breakSelf, 1);
               dumpBreak();
           });
    script(c, {"RwRenderStateSet(8,0)->1",
               "state breakActive none"},
           {"BreakObject_c::Render"},
           "w99 break render tak ada aktif", [&](int side) {
               Fixture& F = g_fix[side];
               reinterpret_cast<RenderFn>(f.fn[10][side])(
                   F.breakSelf, 0);
               dumpBreak();
           });
    script(c,
           {"BreakObject_c::Init(breakSlot1,breakObject,"
            "velocity,2.500000,3)->1",
            "result=1", "state breakActive 0 1"},
           {"breakSlot2"},
           "w99 break add slot bebas pertama sukses",
           [&](int side) {
               Fixture& F = g_fix[side];
               setBreakActive(side, 0);
               uint8_t r = reinterpret_cast<AddFn>(f.fn[11][side])(
                   F.breakSelf, F.breakObject, F.velocity, 2.5f, 3);
               out("result=" + num(r));
               dumpBreak();
           });
    script(c,
           {"BreakObject_c::Init(breakSlot0,breakObject,"
            "velocity,-1.250000,0)->0",
            "result=0", "state breakActive none"},
           {},
           "w99 break add init gagal", [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.breakInitResult = 0;
               uint8_t r = reinterpret_cast<AddFn>(f.fn[11][side])(
                   F.breakSelf, F.breakObject, F.velocity, -1.25f,
                   0);
               out("result=" + num(r));
               dumpBreak();
           });
    script(c, {"result=0"}, {"BreakObject_c::Init"},
           "w99 break add semua aktif", [&](int side) {
               Fixture& F = g_fix[side];
               for (int i = 0; i < 64; ++i)
                   setBreakActive(side, i);
               uint8_t r = reinterpret_cast<AddFn>(f.fn[11][side])(
                   F.breakSelf, F.breakObject, F.velocity, 1.0f, 1);
               out("result=" + num(r));
           });
}

DT_TEST(wave99, w99_collision_plugin,
        "_ZN16CCollisionPlugin12PluginAttachEv") {
    using namespace wave99;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_plugin)) return;
    using AttachFn = uint8_t (*)();
    script(c,
           {"RpClumpRegisterPlugin(0,0x253f2fa,staticCb0,"
            "staticCb1,staticCb2)->0",
            "RpClumpRegisterPluginStream(0x253f2fa,staticCb3,"
            "staticCb4,staticCb5)->0",
            "result=1"},
           {"staticCb6"},
           "w99 plugin attach enam callback", [&](int side) {
               uint8_t r =
                   reinterpret_cast<AttachFn>(f.fn[12][side])();
               out("result=" + num(r));
           });
    script(c,
           {"RpClumpRegisterPlugin(0,0x253f2fa,staticCb0,"
            "staticCb1,staticCb2)->-7",
            "RpClumpRegisterPluginStream(0x253f2fa,staticCb3,"
            "staticCb4,staticCb5)->9",
            "result=1"},
           {},
           "w99 plugin attach hasil registrasi diabaikan",
           [&](int side) {
               g_pre.pluginResult = -7;
               g_pre.pluginStreamResult = 9;
               uint8_t r =
                   reinterpret_cast<AttachFn>(f.fn[12][side])();
               out("result=" + num(r));
           });
}

DT_TEST(wave99, w99_filemgr_init,
        "_ZN8CFileMgr10InitialiseEv") {
    using namespace wave99;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_filemgr)) return;
    using InitFn = void (*)();
    auto dumpArea = [&](int side) {
        out("state fileDataArea=" +
            num(g_fix[side].fileDataArea));
    };
    script(c,
           {"OS_FileGetArchiveName(1)->\"archive1.zip\"",
            "ZIP_FileCreate(\"archive1.zip\")->zipA",
            "ZIP_AddStorage(zipA)",
            "OS_FileGetArchiveName(2)->\"archive2.zip\"",
            "ZIP_FileCreate(\"archive2.zip\")->zipB",
            "ZIP_AddStorage(zipB)",
            "OS_ServiceAppCommand(\"IsAmazonBuild\",\"\")->1",
            "AddAmazonFiles(0)", "state fileDataArea=0"},
           {},
           "w99 filemgr init dua zip amazon", [&](int side) {
               reinterpret_cast<InitFn>(f.fn[13][side])();
               dumpArea(side);
           });
    script(c,
           {"ZIP_FileCreate(\"archive1.zip\")->null",
            "ZIP_AddStorage(zipB)",
            "OS_ServiceAppCommand(\"IsAmazonBuild\",\"\")->0",
            "state fileDataArea=0"},
           {"ZIP_AddStorage(zipA)", "AddAmazonFiles"},
           "w99 filemgr init zip pertama null bukan amazon",
           [&](int side) {
               g_pre.zipResult[0] = 0;
               g_pre.amazonResult = 0;
               reinterpret_cast<InitFn>(f.fn[13][side])();
               dumpArea(side);
           });
    script(c,
           {"OS_ServiceAppCommand(\"IsAmazonBuild\",\"\")->2",
            "state fileDataArea=0"},
           {"AddAmazonFiles"},
           "w99 filemgr init amazon bit0 nol", [&](int side) {
               g_pre.amazonResult = 2;
               reinterpret_cast<InitFn>(f.fn[13][side])();
               dumpArea(side);
           });
    script(c,
           {"OS_ServiceAppCommand(\"IsAmazonBuild\",\"\")->-1",
            "AddAmazonFiles(0)"},
           {},
           "w99 filemgr init amazon minus satu", [&](int side) {
               g_pre.amazonResult = -1;
               reinterpret_cast<InitFn>(f.fn[13][side])();
               dumpArea(side);
           });
}

DT_TEST(wave99, w99_skin_texture,
        "_ZN11CPlayerSkin14GetSkinTextureEPKc") {
    using namespace wave99;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_skin)) return;
    using SkinFn = void* (*)(const char*);
    auto dumpSkin = [&](int side) {
        Fixture& F = g_fix[side];
        out(std::string("state gString=\"") + F.gString +
            "\" txdSlot=" + num((long long)F.txdSlot));
    };
    script(c,
           {"PushCurrentTxd()\nSetCurrentTxd(7,null)\n"
            "RwTextureRead(\"cj\",null)->skinTex\nPopCurrentTxd()",
            "result=skinTex", "state gString=\"sentinel\""},
           {"skins"},
           "w99 skin texture ketemu", [&](int side) {
               void* r = reinterpret_cast<SkinFn>(f.fn[14][side])(
                   "cj");
               out(std::string("result=") + tagPtr(r));
               dumpSkin(side);
           });
    script(c,
           {"RwTextureRead(\"cj\",null)->null", "result=null",
            "state gString=\"skins\\cj.bmp\" txdSlot=7"},
           {"generic"},
           "w99 skin texture fallback skins", [&](int side) {
               g_pre.skinTexFound = 0;
               void* r = reinterpret_cast<SkinFn>(f.fn[14][side])(
                   "cj");
               out(std::string("result=") + tagPtr(r));
               dumpSkin(side);
           });
    script(c,
           {"result=null",
            "state gString=\"models\\generic\\player.bmp\""},
           {"skins\\"},
           "w99 skin texture nama kosong generic",
           [&](int side) {
               g_pre.skinTexFound = 0;
               void* r = reinterpret_cast<SkinFn>(f.fn[14][side])(
                   "");
               out(std::string("result=") + tagPtr(r));
               dumpSkin(side);
           });
    script(c,
           {"result=null",
            "state gString=\"models\\generic\\player.bmp\""},
           {"skins\\"},
           "w99 skin texture nama khusus generic",
           [&](int side) {
               g_pre.skinTexFound = 0;
               void* r = reinterpret_cast<SkinFn>(f.fn[14][side])(
                   "$$\"\"");
               out(std::string("result=") + tagPtr(r));
               dumpSkin(side);
           });
}
