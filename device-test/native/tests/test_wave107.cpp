// Differential A/B wave 107: upgrade parsial gelombang 77 --
// kantong CRealTimeShadowManager yang ditunjuk wave106:
// Update 648 + DoShadowThisFrame 236 +
// GetRealTimeShadow 168 = 3 simbol, 1052 byte, 351
// byte/simbol. HEAD 0de23bd (wave106), verified
// 12.636/18.265 (69,18%).
//
// Audit ulang (ledger + regex DT_TEST gen_includes.py, klaim
// qualified mangled@alamat dihitung per baris, +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.414 baris / 1.390 nama unik, semuanya
// `reversed`; sesudah file ini 1.411 / 1.387, cases
// 15.252 -> 15.255. Kantong nominal lebih murah semuanya
// sudah ditolak wave106 dan penolakannya TIDAK gugur
// gelombang ini (CCustomBuildingRenderer gate delegasi,
// MenuScreen dtor/MobileMenu,
// CTaskComplexProstituteSolicit/CProjectile dtor,
// RenderQueue RQ, CPlayerSkin skeleton/trap,
// CAEStreamThread AEStream, CCheat, OALSource/OALBuffer
// OpenAL state, TextureDatabaseEntry, ES2Texture,
// CAEStaticChannel, CPlantColEntEntry PlantMgr,
// CTaskComplexPlayHandSignalAnim dtor, CColStore 314
// quadtree/pool statik + CStreaming loader gate/cache,
// C3dMarker 344 specialfx blanket, CAEAudioHardware 345
// blanket, CShadowCamera D1/D2 4-byte duplikat). Sesudah
// kantong ini: CPedModelInfo non-D0 4/1456 = 364,
// CRealTimeShadow non-gate 3/1168 = 389,
// CCredits::RenderCredits 24804 satu simbol.
//
// Asal parsial: proposals/worldaudio/04-world-shadows-
// weather.md memberi ketiganya tier parsial (Update:
// quality=0 early, jalur penuh 40 shadow/kamera fake lebar
// raster 512/256/16, qsort slot 1..39, fade/return,
// StoreRealTimeShadow+Update dispatch; DoShadowThisFrame/
// GetRealTimeShadow: link existing langsung, jalur alokasi
// bergantung SetShadowedObject fake physical, quirk slot
// bebas terakhir menang) dan daftar hindari wave39-106
// memuatnya sebagai blanket "RealTimeShadow/specialfx
// sebagai klaim". Alasan baru eksplisit penolakan itu
// gugur per simbol: seluruh permukaan di seberang ketiga
// badan adalah sink dispatch yang bisa diganti perekam
// lewat slot GOT kedua DSO persis pola wave37-106 --
// qsort (perekam benar-benar menginvokasi comparator yang
// diterimanya, yang di-tag terhadap CamDistComp ter-
// resolve per sisi dan membaca TheCamera fabrikasi, lalu
// mengurutkan dengan insertion-sort deterministik yang
// dinyatakan eksplisit; algoritma qsort libc di seberang
// sink tidak diklaim), CShadows::StoreRealTimeShadow,
// CRealTimeShadow::Update dan
// CRealTimeShadow::SetShadowedObject (dua sink internal
// ini badannya sendiri belum diklaim di sini:
// SetShadowedObject/Update masuk kantong CRealTimeShadow
// non-gate berikutnya). Global dialihkan ke storage
// fabrikasi per sisi lewat slot GOT:
// MobileSettings::settings (quality +0xD8), TheCamera
// (posisi comparator), CTimeCycle::m_CurrentStoredValue +
// enam array displacement/front/side. Yang tersisa sebagai
// badan ketiga fungsi persis teramati: gate quality
// (Update hanya ==0, Do non-player hanya ==2, Get tanpa
// gate quality, player-ped bypass), koleksi kamera bucket
// lebar raster (>=257 / lain / ==16 ke offset 0/4/12),
// qsort hanya slot 1..39 dengan comparator CamDistComp,
// pemberian 4 kamera kelas-512 pertama ke kendaraan
// pertama lalu sisa kamera berurutan ke slot tanpa kamera,
// fade naik hanya slot 0..11+usedThisFrame (cap 100) dan
// turun 10 selainnya (lantai 0), return saat fade 0
// (termasuk tidak membersihkan link bila m_initialised=0),
// dispatch StoreRealTimeShadow dengan enam float
// CTimeCycle[stored] dan Update shadow hanya bila Store
// true, m_updatingShadows true selama loop dan
// usedThisFrame dibersihkan semua di akhir, tes player-ped
// (type&7==3 dan int32 +0x720==0, load +0x720 hanya ped),
// link existing Do (used=1, fade utuh) vs Get yang
// mengabaikannya, alokasi slot 0 player (menimpa penghuni)
// vs slot bebas TERAKHIR 1..39 non-player, hasil
// SetShadowedObject diabaikan, link physical+0x190 ditulis
// sesudah sink, dan store uint16 1 atas
// usedThisFrame+fadeVal. Perilaku di seberang sink
// (algoritma qsort libc, isi StoreRealTimeShadow,
// SetShadowedObject/Update shadow asli, CamDistComp
// sebagai klaim) bukan badan ketiga fungsi ini dan tidak
// diklaim; CamDistComp/ReturnRealTimeShadow/ctor/dtor/
// Init/Exit/ReInit manager sudah diklaim gelombang lain
// dan hanya jadi comparator/efek state di sini.
//
// Distribusi bucket kamera yang dibandingkan hanya empat
// yang mengisi penuh array stack cameras[40] tanpa
// overflow: 4/8/28, 40/0/0, 12/0/28, 4/36/0 (kelas
// >=257/lain/==16). Distribusi lain dan kamera/slot null
// pada jalur penuh sengaja TIDAK dibandingkan: badan
// meninggalkan slot stack tak terinisialisasi yang
// kemudian diserahkan ke shadow (atau menulis melewati
// array), jadi oracle-nya sampah stack, bukan output
// badan. Cabang shadow tanpa kamera sesudah assignment
// karena itu tidak teramati dengan aman dan tidak diklaim
// ter-cover; slot/kamera null hanya dibandingkan pada
// early-return quality=0 yang tidak men-deref-nya.
//
// Yang ditolak gelombang ini: sisa daftar hindari
// wave39-106 utuh (CCheat, NVEvent, RwIm2D sebagai klaim,
// CFont render/print di luar wave102, deflate/trees,
// NvAPKInit/Size/Close, RQ draw/texture-target-shader/
// rqInit/SwapBuffers, CdStream/CStreaming sebagai klaim,
// EmuRenderTarget/barstate/ImplShader/EmuShader/
// ES2Shader, InteriorShop/clouds/fluff, baintogl/
// basprigl, RQES2Texture/Shader, C3dMarkers sebagai
// klaim, im3dpipe sebagai klaim, CustomBuilding di luar
// wave100, RwRenderState sebagai klaim, OpenGLLights,
// RealTimeShadow/specialfx sebagai klaim di luar file ini
// (termasuk CRealTimeShadow SetShadowedObject/Update/
// Render + DrawBorderAroundTexture gate 8-byte),
// TextureDatabaseRuntime/Entry, PlantMgr sebagai klaim,
// CarPlate/Grass/BreakObject/CCollision/FileMgrInit di
// luar wave99, CAEAudioHardware sebagai klaim, p2core,
// MP3Bank, AEStream sebagai klaim, ColStore/IplStore,
// Shopping, CRope/CRopes, CAEPedSpeech, CPlayerInfo,
// Fire/Projectile/Coronas sebagai klaim, Main/Entity/
// Renderer/World sebagai klaim, PedModelInfo/Roadsign/
// MobileMenu, nested Init/Fx Init, loader Init_overlay,
// sisa besar CObject/CCarCtrl/CCamera/CCam/
// CVehicleModelInfo/Vehicle/Audio/Radio, LoadPathSplines,
// CWeapon/CPhysical/CAEVehicleAudioEntity mahal,
// CopyObjectsCB, CMemoryMgr::InternalRealloc, CGridRef::
// Init, CPad::UpdatePads/Update, TexelToColor8888,
// SecuromStateDisplay, DoGameState, AND_SystemInitialize,
// CAEStreamingChannel, CAESoundManager::Service,
// nvGetSystemCapabilities, gate/skeleton kecil wave61-106,
// dtor 4/8-byte + D0/gate Shutdown, __cxx_global_array_dtor/
// _GLOBAL__sub_I/fragmen e843419/Java_ JNI, Rs*/skeleton
// ret, RQ/emu/ES2/OpenGL GL hidup, jpeg/png_image/mpg123/
// OpenAL/OAL state mesin, NvAPK/NVEvent JNI/EGL hidup,
// CStreaming/CFileLoader loader gate/cache, Interior_c/
// Group, CPostEffects/CWaterLevel/CGlass/CMirrors/
// CShadows render hidup, callback traversal Ped/Models
// lain, CHandObject D0 di luar wave101, CIdleCam/CCam sisa
// di luar wave103, ProcSurfaceInfo_c::AddObject/AddObjects
// spawn di luar wave104, CPed D0 di luar wave105,
// CShadowCamera di luar wave106).
// Kandidat berikutnya: CPedModelInfo non-D0 4/1456
// (364/simbol) sebelum CRealTimeShadow non-gate 3/1168
// (389/simbol; SetShadowedObject+Update+Render, sink
// DrawOutlineBorder/ShadowRasterRender/SetFrustum/
// SetCenter + g_realTimeShadowMan harus terbukti per
// simbol) dan CCredits::RenderCredits 24804.
//
// Semantik perekam yang memutasi dinyatakan eksplisit:
// qsort perekam mengurutkan elemen 8-byte dengan
// insertion-sort (key disalin, geser selama
// comp(&arr[j],&key)>0) sambil mencatat jumlah+urutan
// hasil comparator, dan pada skrip mutasi mengganti
// quality=0 + lebar raster0=999 sesudah sort (koleksi
// kamera dan gate quality sudah terjadi sebelum sort);
// StoreRealTimeShadow perekam pada skrip mutasi mengganti
// m_CurrentStoredValue 3->5 dan quality=0 sesudah
// panggilan pertama (float dibaca per shadow, quality
// tidak dibaca ulang); CRealTimeShadow::Update perekam
// pada skrip mutasi menulis used=0xEE/fade=0x66 pada
// panggilan pertama (used dibersihkan badan di akhir,
// fade tidak ditulis ulang); SetShadowedObject perekam
// selalu menulis shadow->m_pPhysical=physical (store
// pertama sink aslinya, dinyatakan sebagai model sink,
// bukan klaim badan alokasi) dan pada skrip mutasi juga
// menimpa link physical=sentinel, used=0xEE, fade=0x77,
// m_initialised=0 sebelum badan menulis link+uint16-nya.
// Perekam lain hanya mencatat argumen persis (shadow/
// physical/kamera ditag identitas fixture); tidak ada
// shadow/kamera/physical/RW hidup -- semua yang disentuh
// badan adalah log perekam + manager/shadow/kamera/
// raster/physical/global fabrikasi. Model-check hadir+
// absen per skrip memastikan kedua sisi yang sama-sama
// no-op tidak lulus diam-diam. Cabang yang sengaja tidak
// dibandingkan: distribusi bucket/kamera null/slot null
// jalur penuh di atas, indeks stored di luar array
// fabrikasi (unchecked), physical null pada Do/Get
// (di-deref tanpa cek), lebar raster dari raster null.
//
// Klaim file ini: 3 simbol, 3 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// ledger/status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis: sisa
// belum-terklaim 1.414 baris / 1.390 nama unik; sesudah
// file ini 1.411 baris / 1.387 nama), dipanggil literal di
// body case-nya pada cabang pembentuk badannya:
//   w107_rtshadowman_update CRealTimeShadowManager::Update
//                           0x6DCC30
//   w107_rtshadowman_do     CRealTimeShadowManager::
//                           DoShadowThisFrame 0x6DCFD8
//   w107_rtshadowman_get    CRealTimeShadowManager::
//                           GetRealTimeShadow 0x6DD0C4
//
// Cakupan cabang:
// - Update: quality 0 early (slot sentinel tak disentuh,
//   updating utuh) vs 1/2/3/-1 jalan; bucket 4/8/28 +
//   40/0/0 + 12/0/28 + 4/36/0 dengan lebar 512/257/10000/
//   300/258, 256/255/17/15/0/-1/128/64, 16 dan kamera awal
//   terpermutasi; qsort slot 1..39 (null semua, jarak sama
//   terbalik penuh, monoton naik, campuran null/jarak
//   turun, posisi matrix vs translate physical+TheCamera);
//   4 kendaraan pertama vs kendaraan kelima vs kendaraan
//   langka (sisa kamera 512 ke non-kendaraan); fade
//   89/90/127/-5/0/85 naik, 10/11/100/50 turun, slot12
//   used diabaikan, physical null fade utuh; return fade0
//   initialised 1 (link dibersihkan) vs 0 (link utuh);
//   Store true/false/alternate/mod-3, float stored 3->5
//   mutasi, shadow Update hanya Store true + mutasinya,
//   updating=1 di log sink, used dibersihkan semua.
// - Do: gate quality non-player 0/1/3/-1 vs 2 (termasuk
//   link existing tidak disentuh saat gate), player
//   quality0 slot0 menimpa penghuni, ped +0x720 nonzero,
//   type byte 3/0x0B/2/0xFF, link existing used saja,
//   slot bebas terakhir 38 (bukan 1, bukan 0), tanpa slot
//   bebas, hanya slot0 bebas, initialised 0/255,
//   SetShadowedObject false diabaikan + mutasi sink
//   ditimpa link/uint16, pad shadow utuh.
// - Get: link existing diabaikan + quality0 tetap alokasi,
//   player slot0 return, tanpa slot bebas/hanya slot0/
//   initialised0 return null link utuh, slot bebas
//   terakhir, initialised2, mutasi sink ditimpa.
//
// Kalau slot GOT sink/global wajib case mana pun tidak ada
// di salah satu DSO (panggilan langsung / nama slot di luar
// kandidat), setup case itu gagal eksplisit: klaim tidak
// diturunkan ke bukti state-akhir saja dan simbol tetap
// reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT sink wajib + global di kedua DSO dan
// nama slot rev-nya belum terverifikasi tanpa run.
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

namespace wave107 {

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
std::string hex8(unsigned v) {
    char buf[8];
    std::snprintf(buf, sizeof buf, "%02x", v & 0xFFu);
    return buf;
}

// Layout TERAMATI source/game/Renderer/
// RealTimeShadowManager.{h,cpp} + RealTimeShadow.h +
// ShadowCamera.h: manager 0x170 (initialised +0, slot[40]
// +8, updating +0x148, kamera embedded +0x150/+0x160);
// CRealTimeShadow 0x50 (physical +0, used +8, fade +9,
// kamera +0x10); CShadowCamera 0x10 (RwCamera +0, tekstur
// +8); RwCamera raster +0x80; RwRaster width +0x18;
// CPhysical type byte +0x5A, link shadow +0x190, field
// player-ped +0x720, posisi matrix ptr +0x18 (translate
// matrix+0x30) atau translate +0x8; settings quality
// int32 +0xD8.
struct Fixture {
    alignas(16) unsigned char manager[0x170];
    alignas(16) unsigned char shadows[40][0x50];
    alignas(16) unsigned char shadowCams[40][0x10];
    alignas(16) unsigned char rwCams[40][0x90];
    alignas(16) unsigned char rasters[40][0x20];
    alignas(16) unsigned char textures[40][0x10];
    alignas(16) unsigned char physicals[44][0x800];
    alignas(16) unsigned char matrices[44][0x40];
    alignas(16) unsigned char settings[0x100];
    alignas(16) unsigned char theCamera[0x40];
    alignas(16) unsigned char camMatrix[0x40];
    uint32_t stored;
    float dispX[8];
    float dispY[8];
    float frontX[8];
    float frontY[8];
    float sideX[8];
    float sideY[8];
};
Fixture g_fix[2];
int g_side = 0;
void* g_camDist[2] = {nullptr, nullptr};

int g_storeMode = 0; // 0 true, 1 false, 2 alternate, 3 id%3
int g_storeCalls = 0;
int g_shadowUpdateCalls = 0;
bool g_shadowUpdateNull = false;
int g_setMode = 0; // 0 true, 1 false, 2 alternate
int g_setCalls = 0;
int g_qsortCalls = 0;
bool g_qsortMutate = false;
bool g_storeMutate = false;
bool g_shadowUpdateMutate = false;
bool g_setMutate = false;

std::string tagPtr(const void* p) {
    if (!p) return "null";
    if (p == reinterpret_cast<const void*>((uintptr_t)0x5EED))
        return "sentinel";
    if (p == g_camDist[g_side]) return "camdist";
    Fixture& F = g_fix[g_side];
    if (p == F.manager) return "manager";
    if (p == F.manager + 0x10) return "slots+1";
    for (int i = 0; i < 40; ++i) {
        if (p == F.shadows[i]) return "shadow" + num(i);
        if (p == F.shadowCams[i]) return "cam" + num(i);
        if (p == F.rwCams[i]) return "rwCam" + num(i);
        if (p == F.rasters[i]) return "raster" + num(i);
        if (p == F.textures[i]) return "texture" + num(i);
    }
    for (int i = 0; i < 44; ++i) {
        if (p == F.physicals[i]) return "phys" + num(i);
        if (p == F.matrices[i]) return "matrix" + num(i);
    }
    if (p == F.settings) return "settings";
    if (p == F.theCamera) return "theCamera";
    if (p == F.camMatrix) return "camMatrix";
    return "other";
}
int physId(const void* p) {
    Fixture& F = g_fix[g_side];
    for (int i = 0; i < 44; ++i)
        if (p == F.physicals[i]) return i;
    return -1;
}
int shadowId(const void* p) {
    Fixture& F = g_fix[g_side];
    for (int i = 0; i < 40; ++i)
        if (p == F.shadows[i]) return i;
    return -1;
}

void resetRun() { g_out.clear(); }

// ---------------------------------------------------------- recorders
void rec_qsort(void* base, size_t nmemb, size_t size,
               int (*compar)(const void*, const void*)) {
    Fixture& F = g_fix[g_side];
    ++g_qsortCalls;
    out("qsort[sink](base=" + tagPtr(base) +
        ",count=" + num((long long)nmemb) +
        ",size=" + num((long long)size) +
        ",comp=" + tagPtr(reinterpret_cast<const void*>(compar)) +
        ",updating=" + hex8(F.manager[0x148]) +
        ",quality=" + num(rd<int32_t>(F.settings, 0xD8)) + ")");
    if (size > 64) {
        out("qsortRet(size>64)");
        return;
    }
    // Model sink eksplisit: insertion-sort deterministik,
    // comparator yang diterima benar-benar diinvokasi.
    std::string seq;
    int calls = 0;
    unsigned char key[64];
    unsigned char* arr = static_cast<unsigned char*>(base);
    for (size_t i = 1; i < nmemb; ++i) {
        std::memcpy(key, arr + i * size, size);
        long long j = (long long)i - 1;
        while (j >= 0) {
            int r = compar(arr + (size_t)j * size, key);
            ++calls;
            seq += r < 0 ? '-' : r > 0 ? '+' : '0';
            if (r > 0) {
                std::memcpy(arr + (size_t)(j + 1) * size,
                            arr + (size_t)j * size, size);
                --j;
            } else {
                break;
            }
        }
        std::memcpy(arr + (size_t)(j + 1) * size, key, size);
    }
    std::string order;
    if (base == F.manager + 0x10) {
        for (size_t i = 0; i < nmemb; ++i) {
            if (i) order += ",";
            order += tagPtr(rd<void*>(base, i * size));
        }
    }
    out("qsortRet(calls=" + num(calls) + ",seq=" + seq +
        ",order=[" + order + "])");
    if (g_qsortMutate) {
        wr<int32_t>(F.settings, 0xD8, 0);
        wr<int32_t>(F.rasters[0], 0x18, 999);
    }
}
bool rec_store(void* phys, float a, float b, float c2, float d,
               float e, float f) {
    Fixture& F = g_fix[g_side];
    ++g_storeCalls;
    int id = physId(phys);
    bool ret = g_storeMode == 0   ? true
               : g_storeMode == 1 ? false
               : g_storeMode == 2 ? (g_storeCalls % 2 == 1)
                                  : (id % 3 != 0);
    void* link = rd<void*>(phys, 0x190);
    int sid = shadowId(link);
    out("CShadows::StoreRealTimeShadow[sink](" + tagPtr(phys) +
        ",(" + fnum(a) + "," + fnum(b) + "," + fnum(c2) + "," +
        fnum(d) + "," + fnum(e) + "," + fnum(f) + ")" +
        ",link=" + tagPtr(link) +
        ",fade=" +
        (sid >= 0 ? num((int)(int8_t)F.shadows[sid][9])
                  : std::string("-")) +
        ",updating=" + hex8(F.manager[0x148]) + ")->" +
        (ret ? "true" : "false"));
    if (g_storeMutate && g_storeCalls == 1) {
        F.stored = 5;
        wr<int32_t>(F.settings, 0xD8, 0);
    }
    return ret;
}
void* rec_shadowUpdate(void* shadow) {
    Fixture& F = g_fix[g_side];
    ++g_shadowUpdateCalls;
    int sid = shadowId(shadow);
    out("CRealTimeShadow::Update[sink](" + tagPtr(shadow) +
        ",phys=" + tagPtr(rd<void*>(shadow, 0)) +
        ",cam=" + tagPtr(rd<void*>(shadow, 0x10)) +
        ",used=" + num(F.shadows[sid < 0 ? 0 : sid][8]) +
        ",fade=" +
        num((int)(int8_t)F.shadows[sid < 0 ? 0 : sid][9]) +
        ",updating=" + hex8(F.manager[0x148]) + ")->" +
        (g_shadowUpdateNull || sid < 0
             ? std::string("null")
             : "texture" + num(sid)));
    if (g_shadowUpdateMutate && g_shadowUpdateCalls == 1 &&
        sid >= 0) {
        F.shadows[sid][8] = 0xEE;
        F.shadows[sid][9] = 0x66;
    }
    if (g_shadowUpdateNull || sid < 0) return nullptr;
    return F.textures[sid];
}
bool rec_setShadowed(void* shadow, void* phys) {
    Fixture& F = g_fix[g_side];
    ++g_setCalls;
    bool ret = g_setMode == 0   ? true
               : g_setMode == 1 ? false
                                : (g_setCalls % 2 == 1);
    int sid = shadowId(shadow);
    out("CRealTimeShadow::SetShadowedObject[sink](" +
        tagPtr(shadow) + "," + tagPtr(phys) +
        ",linkBefore=" + tagPtr(rd<void*>(phys, 0x190)) +
        ",shadowPhysBefore=" + tagPtr(rd<void*>(shadow, 0)) +
        ",usedBefore=" +
        num(F.shadows[sid < 0 ? 0 : sid][8]) +
        ",fadeBefore=" +
        num((int)(int8_t)F.shadows[sid < 0 ? 0 : sid][9]) +
        ")->" + (ret ? "true" : "false") + ",setPhys" +
        (g_setMutate ? ",mutate" : ""));
    // Model sink eksplisit: store pertama sink aslinya.
    wr<void*>(shadow, 0, phys);
    if (g_setMutate) {
        wr<void*>(phys, 0x190,
                  reinterpret_cast<void*>((uintptr_t)0x5EED));
        if (sid >= 0) {
            F.shadows[sid][8] = 0xEE;
            F.shadows[sid][9] = 0x77;
        }
        F.manager[0] = 0;
    }
    return ret;
}

// ------------------------------------------------------------- seeding
void seedBase(int side) {
    Fixture& F = g_fix[side];
    std::memset(&F, 0, sizeof F);
    F.manager[0] = 1;
    for (int i = 0; i < 0x20; ++i)
        F.manager[0x150 + i] = (unsigned char)(0xE0 + i);
    for (int i = 0; i < 40; ++i) {
        wr<void*>(F.manager, 8 + (size_t)i * 8, (void*)F.shadows[i]);
        wr<void*>(F.shadows[i], 0, (void*)F.physicals[i]);
        F.shadows[i][8] = 1;
        F.shadows[i][9] = 50;
        for (int k = 0xA; k < 0x10; ++k)
            F.shadows[i][k] = (unsigned char)(0xA0 + i);
        wr<void*>(F.shadows[i], 0x10, (void*)F.shadowCams[i]);
        wr<void*>(F.shadowCams[i], 0, (void*)F.rwCams[i]);
        wr<void*>(F.shadowCams[i], 8, (void*)F.textures[i]);
        wr<void*>(F.rwCams[i], 0x80, (void*)F.rasters[i]);
        int32_t w = i < 4 ? 512 : i < 12 ? 256 : 16;
        wr<int32_t>(F.rasters[i], 0x18, w);
        wr<int32_t>(F.rasters[i], 0x1C, 100 + i);
    }
    for (int i = 0; i < 44; ++i) {
        wr<float>(F.physicals[i], 8, (float)(i + 1));
        wr<float>(F.physicals[i], 0xC, 0.0f);
        wr<float>(F.physicals[i], 0x10, 0.0f);
        F.physicals[i][0x5A] = 0;
        wr<void*>(F.physicals[i], 0x190,
                  i < 40 ? (void*)F.shadows[i] : nullptr);
        wr<int32_t>(F.physicals[i], 0x720, 7);
        wr<float>(F.matrices[i], 0x30, 100.0f + (float)i);
    }
    wr<int32_t>(F.settings, 0xD8, 2);
    F.stored = 3;
    for (int k = 0; k < 8; ++k) {
        F.dispX[k] = 10.5f + (float)k;
        F.dispY[k] = 20.5f + (float)k;
        F.frontX[k] = 30.5f + (float)k;
        F.frontY[k] = 40.5f + (float)k;
        F.sideX[k] = 50.5f + (float)k;
        F.sideY[k] = 60.5f + (float)k;
    }
    g_storeMode = 0;
    g_storeCalls = 0;
    g_shadowUpdateCalls = 0;
    g_shadowUpdateNull = false;
    g_setMode = 0;
    g_setCalls = 0;
    g_qsortCalls = 0;
    g_qsortMutate = false;
    g_storeMutate = false;
    g_shadowUpdateMutate = false;
    g_setMutate = false;
}
void setQuality(int side, int32_t q) {
    wr<int32_t>(g_fix[side].settings, 0xD8, q);
}
void setShadowPhys(int side, int sid, int pid) {
    Fixture& F = g_fix[side];
    wr<void*>(F.shadows[sid], 0,
              pid < 0 ? nullptr : (void*)F.physicals[pid]);
}
void setShadowState(int side, int sid, int used, int fade) {
    Fixture& F = g_fix[side];
    F.shadows[sid][8] = (unsigned char)used;
    F.shadows[sid][9] = (unsigned char)(int8_t)fade;
}
void setPhys(int side, int pid, int typeByte, int32_t field720,
             int linkShadow) {
    Fixture& F = g_fix[side];
    F.physicals[pid][0x5A] = (unsigned char)typeByte;
    wr<int32_t>(F.physicals[pid], 0x720, field720);
    void* link = linkShadow == -2
                     ? reinterpret_cast<void*>((uintptr_t)0x5EED)
                     : linkShadow < 0 ? nullptr
                                      : (void*)F.shadows[linkShadow];
    wr<void*>(F.physicals[pid], 0x190, link);
}
void setPhysPos(int side, int pid, float x, float y, float z,
                bool useMatrix) {
    Fixture& F = g_fix[side];
    if (useMatrix) {
        wr<void*>(F.physicals[pid], 0x18, (void*)F.matrices[pid]);
        wr<float>(F.matrices[pid], 0x30, x);
        wr<float>(F.matrices[pid], 0x34, y);
        wr<float>(F.matrices[pid], 0x38, z);
        wr<float>(F.physicals[pid], 8, 999.0f);
    } else {
        wr<void*>(F.physicals[pid], 0x18, nullptr);
        wr<float>(F.physicals[pid], 8, x);
        wr<float>(F.physicals[pid], 0xC, y);
        wr<float>(F.physicals[pid], 0x10, z);
    }
}
void setCamPos(int side, float x, float y, float z, bool useMatrix) {
    Fixture& F = g_fix[side];
    if (useMatrix) {
        wr<void*>(F.theCamera, 0x18, (void*)F.camMatrix);
        wr<float>(F.camMatrix, 0x30, x);
        wr<float>(F.camMatrix, 0x34, y);
        wr<float>(F.camMatrix, 0x38, z);
        wr<float>(F.theCamera, 8, 999.0f);
    } else {
        wr<void*>(F.theCamera, 0x18, nullptr);
        wr<float>(F.theCamera, 8, x);
        wr<float>(F.theCamera, 0xC, y);
        wr<float>(F.theCamera, 0x10, z);
    }
}
// pattern: 0=4/8/28, 1=40/0/0, 2=12/0/28, 3=4/36/0
void setWidths(int side, int pattern) {
    Fixture& F = g_fix[side];
    const int c0 = pattern == 1 ? 40 : pattern == 2 ? 12 : 4;
    const int c1 = pattern == 0 ? 8 : pattern == 3 ? 36 : 0;
    const int32_t w0[5] = {512, 257, 10000, 300, 258};
    const int32_t w1[8] = {256, 255, 17, 15, 0, -1, 128, 64};
    for (int i = 0; i < 40; ++i) {
        int32_t w = i < c0 ? w0[i % 5]
                    : i < c0 + c1 ? w1[(i - c0) % 8]
                                  : 16;
        wr<int32_t>(F.rasters[i], 0x18, w);
    }
}
void permuteCameras(int side) {
    Fixture& F = g_fix[side];
    for (int i = 0; i < 40; ++i)
        wr<void*>(F.shadows[i], 0x10,
                  (void*)F.shadowCams[(13 * i + 5) % 40]);
}
void dumpManager() {
    Fixture& F = g_fix[g_side];
    std::string slots;
    for (int i = 0; i < 40; ++i) {
        if (i) slots += ",";
        slots += tagPtr(rd<void*>(F.manager, 8 + (size_t)i * 8));
    }
    std::string emb;
    for (int i = 0; i < 0x20; ++i) emb += hex8(F.manager[0x150 + i]);
    out("mgr init=" + num(F.manager[0]) +
        " updating=" + hex8(F.manager[0x148]) +
        " quality=" + num(rd<int32_t>(F.settings, 0xD8)) +
        " stored=" + num(F.stored) + " slots=[" + slots +
        "] emb=" + emb);
}
void dumpSlots() {
    Fixture& F = g_fix[g_side];
    for (int base = 0; base < 40; base += 10) {
        std::string s = "slots" + num(base) + "-" +
                        num(base + 9) + ":";
        for (int i = base; i < base + 10; ++i) {
            void* shadow = rd<void*>(F.manager, 8 + (size_t)i * 8);
            int sid = shadowId(shadow);
            s += " [" + num(i) + "]=" + tagPtr(shadow);
            if (sid >= 0) {
                s += "/" + tagPtr(rd<void*>(shadow, 0)) +
                     "/u" + num(F.shadows[sid][8]) + "/f" +
                     num((int)(int8_t)F.shadows[sid][9]) + "/" +
                     tagPtr(rd<void*>(shadow, 0x10));
            }
        }
        out(s);
    }
}
void dumpPhys(const std::vector<int>& ids) {
    Fixture& F = g_fix[g_side];
    std::string s = "phys:";
    for (int id : ids) {
        s += " [" + num(id) + "]=link " +
             tagPtr(rd<void*>(F.physicals[id], 0x190)) +
             " type" + num(F.physicals[id][0x5A]) + " f720=" +
             num(rd<int32_t>(F.physicals[id], 0x720));
    }
    out(s);
}
void dumpShadowBytes(int sid) {
    Fixture& F = g_fix[g_side];
    std::string s;
    for (int k = 8; k < 0x10; ++k) s += hex8(F.shadows[sid][k]);
    out("shadow" + num(sid) + "Bytes8-f=" + s);
}
void dumpCounts() {
    out("counts qsort=" + num(g_qsortCalls) +
        " store=" + num(g_storeCalls) +
        " shadowUpdate=" + num(g_shadowUpdateCalls) +
        " setShadowed=" + num(g_setCalls));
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

constexpr uint32_t kM_update = 1u << 0;
constexpr uint32_t kM_do = 1u << 1;
constexpr uint32_t kM_get = 1u << 2;

struct Sink {
    const char* name;
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"qsort", reinterpret_cast<void*>(&rec_qsort), kM_update},
    {"_ZN8CShadows19StoreRealTimeShadowEP9CPhysicalffffff",
     reinterpret_cast<void*>(&rec_store), kM_update},
    {"_ZN15CRealTimeShadow6UpdateEv",
     reinterpret_cast<void*>(&rec_shadowUpdate), kM_update},
    {"_ZN15CRealTimeShadow17SetShadowedObjectEP9CPhysical",
     reinterpret_cast<void*>(&rec_setShadowed), kM_do | kM_get},
};

struct Fns {
    void* fn[3][2];
};
const char* const kClaimNames[3] = {
    "_ZN22CRealTimeShadowManager6UpdateEv",
    "_ZN22CRealTimeShadowManager17DoShadowThisFrameEP9CPhysical",
    "_ZN22CRealTimeShadowManager17GetRealTimeShadowEP9CPhysical",
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    for (int i = 0; i < 3; ++i) {
        f.fn[i][0] = c.origFn(kClaimNames[i]);
        f.fn[i][1] = c.revFn(kClaimNames[i]);
        if (!f.fn[i][0] || !f.fn[i][1]) {
            c.check(false, kClaimNames[i]);
            return false;
        }
    }
    // Identitas comparator per sisi untuk tag qsort.
    g_camDist[0] =
        c.origFn("_ZN22CRealTimeShadowManager11CamDistCompEPKvS1_");
    g_camDist[1] =
        c.revFn("_ZN22CRealTimeShadowManager11CamDistCompEPKvS1_");
    if ((want & kM_update) && (!g_camDist[0] || !g_camDist[1])) {
        c.check(false, "w107 resolve CamDistComp");
        return false;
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
    auto patchName = [&](int side, const char* name, void* value,
                         bool& found) {
        if (!name) return;
        if (side)
            patchSlots(side, std::string("rev_") + name, value,
                       found);
        patchSlots(side, name, value, found);
    };
    for (int side = 0; side < 2; ++side) {
        for (const Sink& sink : kSinks) {
            if (!(sink.mask & want)) continue;
            bool found = false;
            patchName(side, sink.name, sink.fn, found);
            c.check(found,
                    (std::string("w107 slot GOT ") +
                     (side ? "rev " : "orig ") + sink.name)
                        .c_str());
            if (!found) ok = false;
        }
        Fixture& F = g_fix[side];
        struct Global {
            const char* name;
            void* value;
            uint32_t mask;
        };
        const Global globals[] = {
            {"_ZN14MobileSettings8settingsE", (void*)F.settings,
             kM_update | kM_do | kM_get},
            {"TheCamera", (void*)F.theCamera, kM_update},
            {"_ZN10CTimeCycle20m_CurrentStoredValueE",
             (void*)&F.stored, kM_update},
            {"_ZN10CTimeCycle22m_fShadowDisplacementXE",
             (void*)F.dispX, kM_update},
            {"_ZN10CTimeCycle22m_fShadowDisplacementYE",
             (void*)F.dispY, kM_update},
            {"_ZN10CTimeCycle15m_fShadowFrontXE", (void*)F.frontX,
             kM_update},
            {"_ZN10CTimeCycle15m_fShadowFrontYE", (void*)F.frontY,
             kM_update},
            {"_ZN10CTimeCycle14m_fShadowSideXE", (void*)F.sideX,
             kM_update},
            {"_ZN10CTimeCycle14m_fShadowSideYE", (void*)F.sideY,
             kM_update},
        };
        for (const Global& g : globals) {
            if (!(g.mask & want)) continue;
            bool found = false;
            patchName(side, g.name, g.value, found);
            c.check(found,
                    (std::string("w107 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w107 GOT patch sink+global CRealTimeShadowManager");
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

} // namespace wave107

// ------------------------------------------------------------- cases
DT_TEST(wave107, w107_rtshadowman_update,
        "_ZN22CRealTimeShadowManager6UpdateEv") {
    using namespace wave107;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_update)) return;
    using Fn = void (*)(void*);
    auto call = [&](int side) {
        reinterpret_cast<Fn>(f.fn[0][side])(g_fix[side].manager);
        dumpManager();
        dumpSlots();
        dumpCounts();
    };
    script(c,
           {"mgr init=1 updating=a5 quality=0",
            "counts qsort=0 store=0 shadowUpdate=0 setShadowed=0"},
           {"qsort[sink]", "StoreRealTimeShadow[sink]",
            "CRealTimeShadow::Update[sink]"},
           "w107 update quality0 early slot sentinel",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.manager[0x148] = 0xA5;
               for (int i = 0; i < 40; ++i)
                   wr<void*>(F.manager, 8 + (size_t)i * 8,
                             reinterpret_cast<void*>(
                                 (uintptr_t)(0x5EED + i)));
               setQuality(side, 0);
               call(side);
           });
    script(c,
           {"qsort[sink](base=slots+1,count=39,size=8,comp=camdist,"
            "updating=00,quality=2)",
            "qsortRet(calls=38,seq=" + std::string(38, '0') +
                ",order=[shadow1,shadow2,shadow3",
            "slots0-9:[0]=shadow0/null/u0/f-20/cam0 "
            "[1]=shadow1/null/u0/f-19/cam1",
            "counts qsort=1 store=0 shadowUpdate=0"},
           {"StoreRealTimeShadow[sink]",
            "CRealTimeShadow::Update[sink]"},
           "w107 update physical null semua kamera identitas",
           [&](int side) {
               for (int i = 0; i < 40; ++i) {
                   setShadowPhys(side, i, -1);
                   setShadowState(side, i, i % 2, i - 20);
               }
               setWidths(side, 0);
               call(side);
           });
    script(c,
           {"qsortRet(calls=741,seq=++++",
            "slots=[shadow0,shadow39,shadow38,shadow37,shadow36",
            "slots0-9:[0]=shadow0/phys0/u0/f90/cam3 "
            "[1]=shadow39/phys39/u0/f90/cam2 "
            "[2]=shadow38/phys38/u0/f90/cam1 "
            "[3]=shadow37/phys37/u0/f90/cam0 "
            "[4]=shadow36/phys36/u0/f90/cam5",
            "counts qsort=1 store=40 shadowUpdate=20"},
           {},
           "w107 update kendaraan semua jarak sama terbalik",
           [&](int side) {
               for (int i = 0; i < 40; ++i) {
                   setPhys(side, i, i % 3 == 0 ? 0x0A : 2, 7, i);
                   setPhysPos(side, i, 3.0f, 4.0f, 0.0f, false);
                   setShadowState(side, i, 1, 80);
               }
               setWidths(side, 0);
               permuteCameras(side);
               g_storeMode = 2;
               call(side);
           });
    script(c,
           {"CShadows::StoreRealTimeShadow[sink](phys0,(13.500000,"
            "23.500000,33.500000,43.500000,53.500000,63.500000),"
            "link=shadow0,fade=99,updating=01)->false",
            "CShadows::StoreRealTimeShadow[sink](phys1,(15.500000,"
            "25.500000,35.500000,45.500000,55.500000,65.500000),"
            "link=shadow1,fade=100,updating=01)->true",
            "CRealTimeShadow::Update[sink](shadow1,phys=phys1,"
            "cam=cam5,used=1,fade=100,updating=01)->texture1",
            "slots0-9:[0]=shadow0/phys0/u0/f99/cam4 "
            "[1]=shadow1/phys1/u0/f102/cam5 "
            "[2]=shadow2/phys2/u0/f100/cam0 "
            "[3]=shadow3/phys3/u0/f5/cam6 "
            "[4]=shadow4/null/u0/f0/cam7 "
            "[5]=shadow5/phys5/u0/f21/cam1 "
            "[6]=shadow6/phys6/u0/f1/cam8 "
            "[7]=shadow7/phys7/u0/f10/cam9 "
            "[8]=shadow8/null/u0/f0/cam10 "
            "[9]=shadow9/phys9/u0/f90/cam2",
            "[12]=shadow12/null/u0/f0/cam13",
            "[14]=shadow14/phys14/u0/f67/cam15",
            "counts qsort=1 store=36 shadowUpdate=24",
            "quality=0 stored=5"},
           {"StoreRealTimeShadow[sink](phys4,",
            "StoreRealTimeShadow[sink](phys8,",
            "StoreRealTimeShadow[sink](phys12,",
            "StoreRealTimeShadow[sink](phys15,",
            "CRealTimeShadow::Update[sink](shadow0,"},
           "w107 update fade return store mutasi matrix",
           [&](int side) {
               const int used[16] = {1, 1, 1, 1, 0, 1, 0, 1,
                                     0, 1, 0, 1, 1, 1, 1, 0};
               const int fade[16] = {89, 90, 127, -5, 10, 11, 11, 0,
                                     0, 80, 100, 85, 10, 100, 77, 0};
               for (int i = 0; i < 40; ++i) {
                   int typeByte = i == 2    ? 2
                                  : i == 5  ? 0x0A
                                  : i == 9  ? 0xF2
                                  : i == 20 ? 2
                                  : i == 1  ? 3
                                  : i % 4 == 0 ? 7
                                               : 0;
                   setPhys(side, i, typeByte, i == 1 ? 9 : 7, i);
                   setPhysPos(side, i, (float)(i + 1), 0.0f, 0.0f,
                              i == 5);
                   if (i < 16)
                       setShadowState(side, i, used[i], fade[i]);
                   else
                       setShadowState(side, i, 0, 50);
               }
               setCamPos(side, 0.0f, 0.0f, 0.0f, true);
               setWidths(side, 0);
               g_storeMode = 3;
               g_storeMutate = true;
               g_shadowUpdateMutate = true;
               call(side);
               dumpPhys({0, 4, 8, 12, 14, 15});
           });
    script(c,
           {"mgr init=0 updating=00 quality=1",
            "slots0-9:[0]=shadow0/phys0/u0/f0/cam0",
            "phys: [0]=link shadow0 type0 f720=7 "
            "[4]=link shadow4",
            "counts qsort=1 store=28 shadowUpdate=28"},
           {"StoreRealTimeShadow[sink](phys0,",
            "StoreRealTimeShadow[sink](phys11,"},
           "w107 update initialised0 return tak membersihkan",
           [&](int side) {
               g_fix[side].manager[0] = 0;
               for (int i = 0; i < 40; ++i)
                   setShadowState(side, i, 0, i < 12 ? 10 : 20);
               setWidths(side, 0);
               setQuality(side, 1);
               call(side);
               dumpPhys({0, 4, 11, 12});
           });
    script(c,
           {"slots0-9:[0]=shadow0/phys0/u0/f50/cam5 "
            "[1]=shadow1/phys1/u0/f50/cam17 "
            "[2]=shadow2/phys2/u0/f50/cam18",
            "slots0-9:[0]=shadow0/phys0/u0/f50/cam5 "
            "[1]=shadow1/phys1/u0/f50/cam1 "
            "[2]=shadow2/phys2/u0/f50/cam4",
            "slots0-9:[0]=shadow0/phys0/u0/f50/cam3 "
            "[1]=shadow1/phys1/u0/f50/cam5 "
            "[2]=shadow2/phys2/u0/f50/cam2",
            "counts qsort=1 store=40 shadowUpdate=40"},
           {},
           "w107 update distribusi bucket 40 12 4-36",
           [&](int side) {
               for (int pattern = 1; pattern <= 3; ++pattern) {
                   if (pattern > 1) seedBase(side);
                   for (int i = 0; i < 40; ++i) {
                       bool vehicle =
                           i == 0 || i == 2 || i == 4 || i == 6 ||
                           i == 8;
                       setPhys(side, i, vehicle ? 2 : 0, 7, i);
                       setShadowState(side, i, 0, 60);
                   }
                   setWidths(side, pattern);
                   permuteCameras(side);
                   call(side);
               }
           });
    script(c,
           {"slots0-9:[0]=shadow0/phys0/u0/f50/cam2 "
            "[1]=shadow1/phys1/u0/f50/cam3",
            "[10]=shadow10/phys10/u0/f50/cam0",
            "[20]=shadow20/phys20/u0/f50/cam1",
            "counts qsort=1 store=40 shadowUpdate=40"},
           {},
           "w107 update kendaraan langka sisa kamera 512",
           [&](int side) {
               for (int i = 0; i < 40; ++i) {
                   setPhys(side, i, i == 10 || i == 20 ? 2 : 0, 7,
                           i);
                   setShadowState(side, i, 0, 60);
               }
               setWidths(side, 0);
               g_shadowUpdateNull = true;
               call(side);
           });
    script(c,
           {"slots=[shadow0,shadow39,shadow37,shadow35,shadow33",
            "qsortRet(calls=399,seq=-",
            "counts qsort=1 store=20 shadowUpdate=20"},
           {"StoreRealTimeShadow[sink](phys2,",
            "StoreRealTimeShadow[sink](phys38,"},
           "w107 update campuran null jarak turun",
           [&](int side) {
               for (int i = 0; i < 40; ++i) {
                   if (i % 2 == 1) {
                       setPhysPos(side, i, (float)(100 - i), 0.0f,
                                  0.0f, false);
                       setShadowState(side, i, 0, 30);
                   } else {
                       setShadowPhys(side, i, -1);
                       setShadowState(side, i, 1, 77);
                   }
               }
               setWidths(side, 0);
               call(side);
           });
    script(c,
           {"quality=3", "quality=-1",
            "counts qsort=1 store=0 shadowUpdate=0"},
           {"StoreRealTimeShadow[sink]"},
           "w107 update quality 3 negatif mutasi qsort",
           [&](int side) {
               for (int i = 0; i < 40; ++i)
                   setShadowPhys(side, i, -1);
               setWidths(side, 0);
               g_qsortMutate = true;
               setQuality(side, 3);
               call(side);
               seedBase(side);
               for (int i = 0; i < 40; ++i)
                   setShadowPhys(side, i, -1);
               setWidths(side, 0);
               setQuality(side, -1);
               call(side);
           });
}

DT_TEST(wave107, w107_rtshadowman_do,
        "_ZN22CRealTimeShadowManager17DoShadowThisFrameEP9CPhysical") {
    using namespace wave107;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_do)) return;
    using Fn = void (*)(void*, void*);
    auto call = [&](int side, int pid) {
        reinterpret_cast<Fn>(f.fn[1][side])(g_fix[side].manager,
                                            g_fix[side].physicals[pid]);
        dumpManager();
        dumpSlots();
        dumpPhys({0, 7, 38, 39, 40});
        dumpCounts();
    };
    script(c,
           {"[7]=shadow7/phys7/u0/f44/cam7",
            "[7]=shadow7/phys7/u1/f44/cam7",
            "counts qsort=0 store=0 shadowUpdate=0 setShadowed=0"},
           {"SetShadowedObject[sink]"},
           "w107 do gate quality link existing",
           [&](int side) {
               setPhys(side, 40, 0, 7, 7);
               setShadowState(side, 7, 0, 44);
               const int32_t qs[4] = {0, 1, 3, -1};
               for (int32_t q : qs) {
                   setQuality(side, q);
                   call(side, 40);
               }
               setQuality(side, 2);
               call(side, 40);
           });
    script(c,
           {"CRealTimeShadow::SetShadowedObject[sink](shadow0,"
            "phys40,linkBefore=null,shadowPhysBefore=phys0,"
            "usedBefore=171,fadeBefore=-37)->true,setPhys",
            "[0]=shadow0/phys40/u1/f0/cam0",
            "phys: [0]=link shadow0 type0 f720=7",
            "[40]=link shadow0 type3 f720=0",
            "counts qsort=0 store=0 shadowUpdate=0 setShadowed=1"},
           {},
           "w107 do player quality0 slot0 menimpa",
           [&](int side) {
               setPhys(side, 40, 3, 0, -1);
               setShadowState(side, 0, 171, -37);
               setQuality(side, 0);
               call(side, 40);
               dumpShadowBytes(0);
           });
    script(c,
           {"CRealTimeShadow::SetShadowedObject[sink](shadow38,"
            "phys40,linkBefore=null,shadowPhysBefore=null,"
            "usedBefore=171,fadeBefore=-37)->false,setPhys,mutate",
            "[38]=shadow38/phys40/u1/f0/cam38",
            "[40]=link shadow38 type2 f720=7",
            "mgr init=0"},
           {"SetShadowedObject[sink](shadow1,",
            "SetShadowedObject[sink](shadow0,"},
           "w107 do slot bebas terakhir false mutasi",
           [&](int side) {
               setShadowPhys(side, 0, -1);
               setShadowPhys(side, 1, -1);
               setShadowPhys(side, 38, -1);
               setShadowState(side, 38, 171, -37);
               setPhys(side, 40, 2, 7, -1);
               g_setMode = 1;
               g_setMutate = true;
               setQuality(side, 2);
               call(side, 40);
           });
    script(c,
           {"[40]=link null type0 f720=7",
            "counts qsort=0 store=0 shadowUpdate=0 setShadowed=0",
            "SetShadowedObject[sink](shadow0,phys40",
            "mgr init=255"},
           {},
           "w107 do tanpa slot bebas initialised",
           [&](int side) {
               setPhys(side, 40, 0, 7, -1);
               setQuality(side, 2);
               call(side, 40); // semua slot terisi
               seedBase(side);
               setShadowPhys(side, 0, -1);
               setPhys(side, 40, 0, 7, -1);
               setQuality(side, 2);
               call(side, 40); // hanya slot0 bebas, non-player
               seedBase(side);
               g_fix[side].manager[0] = 0;
               setPhys(side, 40, 3, 0, -1);
               setQuality(side, 0);
               call(side, 40); // player tapi tak initialised
               seedBase(side);
               g_fix[side].manager[0] = 255;
               setPhys(side, 40, 3, 0, -1);
               setQuality(side, 0);
               call(side, 40); // initialised nonzero
           });
    script(c,
           {"[40]=link shadow0 type11 f720=0",
            "[40]=link null type3 f720=1",
            "[40]=link shadow39 type3 f720=1",
            "[40]=link shadow39 type3 f720=-1",
            "[40]=link shadow39 type255 f720=0",
            "[40]=link shadow39 type2 f720=0"},
           {},
           "w107 do varian type byte field720",
           [&](int side) {
               struct Var {
                   int typeByte;
                   int32_t field720;
                   int32_t quality;
               };
               const Var vars[6] = {{0x0B, 0, 0},  {3, 1, 1},
                                    {3, 1, 2},     {3, -1, 2},
                                    {0xFF, 0, 2},  {2, 0, 2}};
               for (int v = 0; v < 6; ++v) {
                   if (v > 0) seedBase(side);
                   for (int i = 1; i < 40; ++i)
                       setShadowPhys(side, i, -1);
                   setPhys(side, 40, vars[v].typeByte,
                           vars[v].field720, -1);
                   setQuality(side, vars[v].quality);
                   call(side, 40);
               }
           });
    script(c,
           {"[5]=shadow5/phys5/u1/f-20/cam5",
            "shadow5Bytes8-f=01ec" "a5a5a5a5a5a5"},
           {"SetShadowedObject[sink]"},
           "w107 do link existing pad utuh",
           [&](int side) {
               setPhys(side, 40, 0, 7, 5);
               setShadowState(side, 5, 0, -20);
               setQuality(side, 2);
               call(side, 40);
               dumpShadowBytes(5);
           });
}

DT_TEST(wave107, w107_rtshadowman_get,
        "_ZN22CRealTimeShadowManager17GetRealTimeShadowEP9CPhysical") {
    using namespace wave107;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_get)) return;
    using Fn = void* (*)(void*, void*);
    auto call = [&](int side, int pid) {
        void* ret = reinterpret_cast<Fn>(f.fn[2][side])(
            g_fix[side].manager, g_fix[side].physicals[pid]);
        out("ret=" + tagPtr(ret));
        dumpManager();
        dumpSlots();
        dumpPhys({0, 7, 38, 39, 40});
        dumpCounts();
    };
    script(c,
           {"CRealTimeShadow::SetShadowedObject[sink](shadow39,"
            "phys40,linkBefore=shadow7,shadowPhysBefore=null,"
            "usedBefore=171,fadeBefore=-37)->true,setPhys",
            "ret=shadow39", "[40]=link shadow39 type0 f720=7",
            "[39]=shadow39/phys40/u1/f0/cam39"},
           {"SetShadowedObject[sink](shadow7,"},
           "w107 get link existing diabaikan quality0",
           [&](int side) {
               setShadowPhys(side, 39, -1);
               setShadowState(side, 39, 171, -37);
               setPhys(side, 40, 0, 7, 7);
               setQuality(side, 0);
               call(side, 40);
           });
    script(c,
           {"ret=shadow0", "[0]=shadow0/phys40/u1/f0/cam0",
            "->false,setPhys"},
           {},
           "w107 get player slot0 false diabaikan",
           [&](int side) {
               setPhys(side, 40, 3, 0, -1);
               g_setMode = 1;
               setQuality(side, 1);
               call(side, 40);
           });
    script(c,
           {"ret=null", "[40]=link shadow7 type0 f720=7",
            "[40]=link sentinel type3 f720=0",
            "counts qsort=0 store=0 shadowUpdate=0 setShadowed=0"},
           {"SetShadowedObject[sink]"},
           "w107 get null tanpa slot initialised0",
           [&](int side) {
               setPhys(side, 40, 0, 7, 7);
               call(side, 40); // semua slot terisi
               seedBase(side);
               setShadowPhys(side, 0, -1);
               setPhys(side, 40, 0, 7, 7);
               call(side, 40); // hanya slot0 bebas
               seedBase(side);
               g_fix[side].manager[0] = 0;
               setPhys(side, 40, 3, 0, -2);
               call(side, 40); // tak initialised
           });
    script(c,
           {"ret=shadow39", "mgr init=2",
            "[40]=link shadow39 type3 f720=5"},
           {"SetShadowedObject[sink](shadow1,"},
           "w107 get slot bebas terakhir initialised2",
           [&](int side) {
               g_fix[side].manager[0] = 2;
               setShadowPhys(side, 1, -1);
               setShadowPhys(side, 39, -1);
               setPhys(side, 40, 3, 5, -1);
               setQuality(side, 0);
               call(side, 40);
           });
    script(c,
           {"ret=shadow38", "[38]=shadow38/phys40/u1/f0/cam38",
            "[40]=link shadow38 type2 f720=7", "mgr init=0"},
           {},
           "w107 get mutasi sink ditimpa",
           [&](int side) {
               setShadowPhys(side, 38, -1);
               setShadowState(side, 38, 171, -37);
               setPhys(side, 40, 2, 7, -1);
               g_setMutate = true;
               call(side, 40);
               dumpShadowBytes(38);
           });
}
