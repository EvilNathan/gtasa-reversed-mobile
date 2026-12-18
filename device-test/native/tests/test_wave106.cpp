// Differential A/B wave 106: upgrade parsial gelombang 76 --
// kantong CShadowCamera non-dtor yang ditunjuk wave105:
// Update(RpClump) 580 + InvertRaster 292 +
// DrawOutlineBorder 516 + Update(RpAtomic) 184 +
// MakeGradientRaster 416 + ApplyAlphaMapToRaster 136 +
// ShadowRasterRender 360 + RasterResample 328 +
// RasterGradient 320 = 9 simbol, 3132 byte, 348
// byte/simbol. HEAD bf670ee (wave105), verified
// 12.636/18.265 (69,18%).
//
// Audit ulang (ledger + regex DT_TEST gen_includes.py, klaim
// qualified mangled@alamat dihitung per baris, +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.423 baris / 1.399 nama unik, semuanya
// `reversed`; sesudah file ini 1.414 / 1.390, cases
// 15.243 -> 15.252. Nominal kantong ini 285/simbol hanya
// bila dua baris dtor D1/D2 4-byte duplikat ikut terhitung;
// dtor tetap di daftar hindari, jadi angka jujur 348/simbol
// -- tetap termurah berikutnya yang penolakannya gugur:
// kantong nominal lebih murah semuanya sudah ditolak
// wave105 dan penolakannya TIDAK gugur gelombang ini
// (CCustomBuildingRenderer gate delegasi, MenuScreen
// dtor/MobileMenu, CTaskComplexProstituteSolicit/
// CProjectile dtor, RenderQueue RQ, CPlayerSkin skeleton/
// trap, CAEStreamThread AEStream, CCheat, OALSource/
// OALBuffer OpenAL state, TextureDatabaseEntry, ES2Texture,
// CAEStaticChannel, CPlantColEntEntry PlantMgr,
// CTaskComplexPlayHandSignalAnim dtor, CColStore 314
// quadtree/pool statik + CStreaming loader gate/cache,
// C3dMarker 344 specialfx blanket, CAEAudioHardware 345
// blanket). Sesudah kantong ini: CRealTimeShadowManager
// 3/1052 = 351, CPedModelInfo non-D0 4/1456 = 364,
// CRealTimeShadow non-gate 3/1168 = 389,
// CCredits::RenderCredits 24804 satu simbol.
//
// Asal parsial: proposals/worldaudio/04-world-shadows-
// weather.md memberi kesembilan simbol ini tier parsial
// (Update: BeginUpdate pipe GL, minimum clear-white +
// early-return + flag geometry; InvertRaster/
// DrawOutlineBorder/MakeGradientRaster/ShadowRasterRender/
// RasterResample/RasterGradient: butuh stub penyalin vertex;
// ApplyAlphaMapToRaster: modul image + raster berpiksel
// fake) dan daftar hindari wave39-105 memuatnya sebagai
// blanket "CShadowCamera/RealTimeShadow/specialfx sebagai
// klaim". Alasan baru eksplisit penolakan itu gugur per
// simbol: seluruh permukaan di seberang kesembilan badan
// adalah sink dispatch yang bisa diganti perekam lewat
// slot GOT kedua DSO persis pola wave37-105 -- CRGBA ctor,
// RwCameraClear/BeginUpdate/EndUpdate, RwRenderStateSet,
// CVisibilityPlugins::SetupVehicleVariables, GetFirstAtomic,
// RpClumpForAllAtomics, GetAnimHierarchyFromSkinClump,
// RpHAnimHierarchyGetMatrixArray, RpHAnimIDGetIndex,
// RwMatrixTranslate/Rotate, RwFrameUpdateObjects,
// CPedIntelligence::GetTaskJetPack,
// CTaskSimpleJetPack::RenderJetPack,
// AtomicDefaultRenderCallBack, RwIm2DGetNearScreenZ,
// RwIm2DRenderPrimitive/IndexedPrimitive/Line_BUGFIX,
// RwImageCreate/AllocatePixels/SetFromRaster/MakeMask/
// Destroy, RwRasterSetFromImage, plus sink internal
// CShadowCamera::InvertRaster (di case Update x2 +
// ApplyAlphaMapToRaster) dan DrawOutlineBorder (di case
// Update(RpClump)) yang badannya sendiri diklaim literal di
// case-nya masing-masing. Perekam Im2D MENYALIN array
// vertex (count dari argumen) persis ekstensi yang
// disyaratkan proposal, jadi isi vertex yang ditulis badan
// adalah oracle, bukan hanya id+skalar stub rw2. Callback
// statik shCamStdClumpRenderCB/VehicleCB di dalam
// Update(RpClump) bukan permukaan tak-teramati: perekam
// RpClumpForAllAtomics benar-benar menginvokasi callback
// yang diterimanya pada atomic fabrikasi berskrip (flag
// bit2 + render-callback other/null/low-detail), sehingga
// swap-ke-default, gate kendaraan, dan restore callback
// teramati; Update(RpAtomic) memanggil callback yang sama
// langsung. Global dialihkan ke storage fabrikasi per sisi
// lewat slot GOT: carLodLerp (ditulis 1.0 jalur kendaraan),
// CPedIK::YaxisIK (sumbu rotate fabrikasi), RwEngineInstance
// (rantai kamera global ShadowRasterRender). Yang tersisa
// sebagai badan kesembilan fungsi persis teramati: urutan
// gate + dispatch, mask flag geometry 0xFFFFFF13 (clump)
// vs 0xFFFFFF03 (atomic) + restore sesudah InvertRaster,
// boneId 3 vs 0x18 dari animId 0x2E, GetTaskJetPack dipanggil
// dua kali dan hasil panggilan kedua yang dirender, rumus
// vertex/rhw/nearZ per vertex, state render persis urutan,
// alpha gradient 128-step trunc uint8, quirk u=0xFFFFFFFF
// ShadowRasterRender, RasterResample width kedua sumbu,
// RasterGradient swap raster + restore walau BeginUpdate
// gagal + UV quirk v2 (0,1), return raster/kamera/argumen
// persis. Perilaku di seberang sink (pipe GL BeginUpdate,
// hasil raster/image asli, render atomic/clump asli, isi
// InvertRaster/DrawOutlineBorder saat jadi sink internal)
// bukan badan kesembilan fungsi ini dan tidak diklaim.
// CShadowCamera D1/D2 tetap di daftar hindari.
//
// Lane vertex yang TIDAK ditulis badan (u/v InvertRaster/
// DrawOutlineBorder/MakeGradientRaster; v0.v + v1.x
// RasterGradient, TERAMATI di source) sengaja dimask "x" di
// log perekam: isinya sampah stack, bukan output badan,
// dan membandingkannya akan mengklaim perilaku di seberang
// sink. Semua lane yang ditulis dibandingkan persis.
//
// Yang ditolak gelombang ini: sisa daftar hindari
// wave39-105 utuh (CCheat, NVEvent, RwIm2D sebagai klaim,
// CFont render/print di luar wave102, deflate/trees,
// NvAPKInit/Size/Close, RQ draw/texture-target-shader/
// rqInit/SwapBuffers, CdStream/CStreaming sebagai klaim,
// EmuRenderTarget/barstate/ImplShader/EmuShader/
// ES2Shader, InteriorShop/clouds/fluff, baintogl/
// basprigl, RQES2Texture/Shader, C3dMarkers sebagai
// klaim, im3dpipe sebagai klaim, CustomBuilding di luar
// wave100, RwRenderState sebagai klaim, OpenGLLights,
// RealTimeShadow/specialfx sebagai klaim di luar file ini,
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
// nvGetSystemCapabilities, gate/skeleton kecil wave61-105,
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
// CShadowCamera D1/D2 di luar file ini).
// Kandidat berikutnya: nilai ulang CRealTimeShadowManager
// 3/1052 (351/simbol; slot shadow/kamera fake di seberang
// sink harus terbukti per simbol) sebelum CPedModelInfo
// non-D0 4/1456, CRealTimeShadow non-gate 3/1168, dan
// CCredits::RenderCredits 24804.
//
// Semantik perekam yang memutasi dinyatakan eksplisit:
// BeginUpdate perekam pada skrip mutasi mengganti flag
// geometry / dimensi raster / raster kamera sesudah log
// (membuktikan nilai yang dibaca sebelum vs sesudah
// dispatch dan restore RasterGradient menimpa mutasi);
// InvertRaster sink perekam mengganti flag geometry
// (restore Update(RpClump) menimpanya, sedangkan restore
// Update(RpAtomic) sudah terjadi sebelum InvertRaster
// sehingga mutasi bertahan -- urutan itu sendiri oracle); RwRenderStateSet perekam
// mengganti dimensi raster global + coords sesudah panggilan
// pertama ShadowRasterRender (dimensi/coords dibaca sebelum
// state); GetFirstAtomic perekam mengganti flag geometry
// (savedFlags dibaca sesudahnya); RwImageCreate perekam
// mengganti dimensi raster (pointer raster tersimpan yang
// dipakai sesudahnya); GetTaskJetPack perekam memberi task
// berbeda pada panggilan kedua; RwIm2DGetNearScreenZ
// perekam pada skrip sequence memberi nilai berbeda per
// panggilan (InvertRaster memanggilnya per vertex).
// Perekam lain hanya mencatat argumen persis (this/kamera/
// raster/atomic/entitas ditag identitas fixture, vertex
// disalin); tidak ada kamera/raster/clump/ped/image/RW
// hidup -- semua yang disentuh badan adalah log perekam +
// shadowCamera/camera/raster/clump/atomic/geometry/ped/
// matriks/global fabrikasi. Model-check hadir+absen per
// skrip memastikan kedua sisi yang sama-sama no-op tidak
// lulus diam-diam. Cabang yang sengaja tidak dibandingkan:
// kamera null pada fungsi yang men-deref-nya tanpa cek
// (InvertRaster/DrawOutlineBorder/Update/ShadowRasterRender/
// RasterGradient/ApplyAlphaMapToRaster), raster/argumen
// null yang di-deref (RasterGradient argumen, raster kamera
// InvertRaster), entryIndex anim di luar fixture ped,
// lane vertex tak-tertulis di atas.
//
// Klaim file ini: 9 simbol, 9 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// ledger/status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis: sisa
// belum-terklaim 1.423 baris / 1.399 nama unik; sesudah
// file ini 1.414 baris / 1.390 nama), dipanggil literal di
// body case-nya pada cabang pembentuk badannya:
//   w106_shadow_update_clump  CShadowCamera::Update
//                             (RpClump) 0x6DB428
//   w106_shadow_invert        CShadowCamera::InvertRaster
//                             0x6DB6F8
//   w106_shadow_outline       CShadowCamera::
//                             DrawOutlineBorder 0x6DB81C
//   w106_shadow_update_atomic CShadowCamera::Update
//                             (RpAtomic) 0x6DBA20
//   w106_shadow_make_gradient CShadowCamera::
//                             MakeGradientRaster 0x6DBAD8
//   w106_shadow_apply_alpha   CShadowCamera::
//                             ApplyAlphaMapToRaster 0x6DBC84
//   w106_shadow_raster_render CShadowCamera::
//                             ShadowRasterRender 0x6DBD0C
//   w106_shadow_resample      CShadowCamera::RasterResample
//                             0x6DBEF4
//   w106_shadow_gradient      CShadowCamera::RasterGradient
//                             0x6DC04C
//
// Cakupan cabang:
// - UpdateClump: BeginUpdate gagal (kendaraan+ped, tanpa
//   dispatch lanjutan), non-kendaraan ped null (mask
//   geometry, callback std other/null, Invert+Outline
//   hitam, restore), kendaraan (state 20 1->2,
//   SetupVehicleVariables, carLodLerp=1, callback vehicle
//   flag/callback gate), ped clump null, ped anim biasa
//   (bone 0x18, salin matriks hierarchy, jetpack absen),
//   ped anim 0x2E entryIndex negatif (bone 3, translate+
//   rotate Yaxis, jetpack hasil panggilan kedua, ForAll
//   ped clump), mutasi Begin/GetFirstAtomic/Invert.
// - UpdateAtomic: BeginUpdate gagal, sukses mask 0x03,
//   callback other/null, mutasi Invert, tanpa render state.
// - Invert: dimensi 128x64/0/negatif, rhw denom 4/0/-2,
//   nearZ sequence per vertex, urutan state.
// - Outline: warna packed, size 128/0/negatif, tinggi
//   diabaikan, 4 quad indexed + indeks, return raster.
// - MakeGradient: kamera null, tinggi 0/negatif (nearZ
//   tetap dipanggil), BeginUpdate gagal, tinggi 4/1/3
//   alpha trunc, mutasi dimensi di BeginUpdate.
// - ApplyAlpha: raster null, image null, sukses urutan
//   image, dimensi 0/negatif diteruskan, mutasi di Create.
// - ShadowRender: coords eksplisit/null default, negatif/
//   >1, raster global 0, raster sendiri null, mutasi
//   state, return raster global.
// - Resample: kamera null, BeginUpdate gagal, sukses
//   width kedua sumbu, width 0 NaN/negatif -0, source
//   null, mutasi width di BeginUpdate.
// - Gradient: swap terbukti di BeginUpdate, BeginUpdate
//   gagal restore, UV quirk, width 0/negatif, oldRaster
//   null, mutasi raster kamera di BeginUpdate ditimpa
//   restore, return argumen.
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

namespace wave106 {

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
std::string hex32(uint32_t v) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "%08x", v);
    return buf;
}

// Layout TERAMATI source/game/Renderer/ShadowCamera.cpp:
// CShadowCamera 0x10 (kamera 0, tekstur 8); RwCamera frame
// +8, raster +0x80, penyebut rhw float +0xA8, far +0xAC;
// RwRaster width +0x18 height +0x1C; RpAtomic flag byte +2,
// geometry +0x30 (flags +0x10), render callback +0x70;
// RpClump frame +8 (matriks frame +0x20); CPed skin clump
// +0x20, intelligence +0x538, clump +0x650, entri anim
// +0x730 stride 0x20, entryIndex int8 +0x8DC; vertex
// RwOpenGLVertex stride 0x1C (x,y,z,rhw,colour,u,v).
struct Fixture {
    alignas(16) unsigned char shadow[0x10];
    alignas(16) unsigned char camera[0xC0];
    alignas(16) unsigned char frame[0x80];
    alignas(16) unsigned char raster[0x40];
    alignas(16) unsigned char raster2[0x40];
    alignas(16) unsigned char texture[0x80];
    alignas(16) unsigned char globalCamera[0xC0];
    alignas(16) unsigned char globalRaster[0x40];
    alignas(16) unsigned char engineGlobals[0x10];
    void* engineVar;
    alignas(16) unsigned char clump[0x40];
    alignas(16) unsigned char clumpFrame[0x80];
    alignas(16) unsigned char atomics[3][0x80];
    alignas(16) unsigned char geometry[0x20];
    alignas(16) unsigned char ped[0x900];
    alignas(16) unsigned char pedClump[0x40];
    alignas(16) unsigned char pedFrame[0x80];
    alignas(16) unsigned char skinClump[0x40];
    alignas(16) unsigned char hierarchy[0x40];
    alignas(16) unsigned char matrices[0x40 * 4];
    alignas(16) unsigned char intelligence[0x40];
    alignas(16) unsigned char task[0x40];
    alignas(16) unsigned char task2[0x40];
    alignas(16) unsigned char image[0x40];
    float yaxis[3];
    float carLod;
    float coords[4];
};
Fixture g_fix[2];
int g_side = 0;
void* g_defaultResolved[2] = {nullptr, nullptr};
void* g_lowDetail[2] = {nullptr, nullptr};

bool g_beginOk = true;
float g_nearZ = 0.5f;
bool g_nearZSeq = false;
int g_nearZCalls = 0;
bool g_imageOk = true;
int g_jetpackMode = 0; // 0 null, 1 task->task2, 2 task->null
int g_jetpackCalls = 0;
int32_t g_idIndex = 2;
int g_vertMask = 0; // 0 semua, 1 u/v mask, 2 gradient mask
std::vector<std::vector<int>> g_forAllQueue;
size_t g_forAllCall = 0;
bool g_beginMutateGeom = false;
bool g_beginMutateDims = false;
bool g_beginMutateCamRaster = false;
bool g_invertMutateGeom = false;
bool g_stateMutateGlobal = false;
bool g_getFirstMutateGeom = false;
bool g_createImageMutateDims = false;

std::string tagPtr(const void* p);
void* rec_AtomicDefault(void* atomic);

std::string tagPtr(const void* p) {
    if (!p) return "null";
    if (p == reinterpret_cast<const void*>(&rec_AtomicDefault) ||
        p == g_defaultResolved[g_side])
        return "defaultCb";
    if (p == g_lowDetail[g_side]) return "lowDetailCb";
    Fixture& F = g_fix[g_side];
    if (p == F.shadow) return "shadow";
    if (p == F.camera) return "camera";
    if (p == F.frame) return "frame";
    if (p == F.raster) return "raster";
    if (p == F.raster2) return "raster2";
    if (p == F.texture) return "texture";
    if (p == F.globalCamera) return "globalCamera";
    if (p == F.globalRaster) return "globalRaster";
    if (p == F.engineGlobals) return "engineGlobals";
    if (p == F.clump) return "clump";
    if (p == F.clumpFrame) return "clumpFrame";
    for (int i = 0; i < 3; ++i)
        if (p == F.atomics[i]) return "atomic" + num(i);
    if (p == F.geometry) return "geometry";
    if (p == F.ped) return "ped";
    if (p == F.pedClump) return "pedClump";
    if (p == F.pedFrame) return "pedFrame";
    if (p == F.pedFrame + 0x20) return "pedFrameMat";
    if (p == F.skinClump) return "skinClump";
    if (p == F.hierarchy) return "hierarchy";
    if (p == F.matrices) return "matrices";
    if (p == F.intelligence) return "intelligence";
    if (p == F.task) return "task";
    if (p == F.task2) return "task2";
    if (p == F.image) return "image";
    if (p == F.yaxis) return "yaxis";
    if (p == F.coords) return "coords";
    return "other";
}

void resetRun() { g_out.clear(); }

std::string vertsLog(const void* verts, int32_t count) {
    std::string s;
    for (int32_t i = 0; i < count; ++i) {
        const unsigned char* v =
            static_cast<const unsigned char*>(verts) + (size_t)i * 0x1C;
        if (i) s += ",";
        bool maskU = g_vertMask == 1;
        bool hexU0 = g_vertMask == 3 && i == 0;
        bool maskV = g_vertMask == 1 ||
                     (g_vertMask == 2 && i == 0);
        bool maskX = g_vertMask == 2 && i == 1;
        s += "v" + num(i) + "=(" +
             (maskX ? std::string("x") : fnum(rd<float>(v, 0))) + "," +
             fnum(rd<float>(v, 4)) + "," + fnum(rd<float>(v, 8)) +
             "," + fnum(rd<float>(v, 12)) + "," +
             hex32(rd<uint32_t>(v, 16)) + "," +
             (maskU ? std::string("x")
                    : hexU0 ? hex32(rd<uint32_t>(v, 20))
                            : fnum(rd<float>(v, 20))) +
             "," +
             (maskV ? std::string("x") : fnum(rd<float>(v, 24))) +
             ")";
    }
    return s;
}

// ---------------------------------------------------------- recorders
void rec_CRgba(void* self, uint8_t r, uint8_t g, uint8_t b,
               uint8_t a) {
    unsigned char* p = static_cast<unsigned char*>(self);
    p[0] = r;
    p[1] = g;
    p[2] = b;
    p[3] = a;
    out("CRGBA::CRGBA[sink](" + num(r) + "," + num(g) + "," +
        num(b) + "," + num(a) + ")");
}
void rec_CameraClear(void* cam, void* colour, int32_t mode) {
    const unsigned char* p = static_cast<const unsigned char*>(colour);
    out("RwCameraClear[sink](" + tagPtr(cam) + ",(" + num(p[0]) +
        "," + num(p[1]) + "," + num(p[2]) + "," + num(p[3]) + ")," +
        num(mode) + ")");
}
void* rec_BeginUpdate(void* cam) {
    Fixture& F = g_fix[g_side];
    out("RwCameraBeginUpdate[sink](" + tagPtr(cam) +
        ",camRaster=" + tagPtr(rd<void*>(cam, 0x80)) + ")->" +
        (g_beginOk ? tagPtr(cam) : std::string("null")));
    if (g_beginMutateGeom)
        wr<uint32_t>(F.geometry, 0x10, 0x12345678u);
    if (g_beginMutateDims) {
        wr<int32_t>(F.raster, 0x18, 999);
        wr<int32_t>(F.raster, 0x1C, 888);
        wr<int32_t>(F.raster2, 0x18, 777);
    }
    if (g_beginMutateCamRaster)
        wr<void*>(F.camera, 0x80, (void*)F.texture);
    return g_beginOk ? cam : nullptr;
}
void rec_EndUpdate(void* cam) {
    out("RwCameraEndUpdate[sink](" + tagPtr(cam) + ")");
}
void rec_RenderStateSet(int32_t id, void* value) {
    Fixture& F = g_fix[g_side];
    uintptr_t v = reinterpret_cast<uintptr_t>(value);
    out("RwRenderStateSet[sink](" + num(id) + "," +
        (v < 0x10000 ? num((long long)v) : tagPtr(value)) + ")");
    if (g_stateMutateGlobal) {
        g_stateMutateGlobal = false;
        wr<int32_t>(F.globalRaster, 0x18, 999);
        wr<int32_t>(F.globalRaster, 0x1C, 888);
        F.coords[0] = 9.0f;
    }
}
void rec_SetupVehicle(void* clump) {
    out("CVisibilityPlugins::SetupVehicleVariables[sink](" +
        tagPtr(clump) + ")");
}
void* rec_GetFirstAtomic(void* clump) {
    Fixture& F = g_fix[g_side];
    out("GetFirstAtomic[sink](" + tagPtr(clump) + ")->atomic0");
    if (g_getFirstMutateGeom)
        wr<uint32_t>(F.geometry, 0x10, 0x0BADF00Du);
    return F.atomics[0];
}
void* rec_ForAllAtomics(void* clump, void* (*cb)(void*, void*),
                        void* data) {
    Fixture& F = g_fix[g_side];
    out("RpClumpForAllAtomics[sink](" + tagPtr(clump) +
        ",cb,data=" + tagPtr(data) +
        ",geomFlags=" + hex32(rd<uint32_t>(F.geometry, 0x10)) + ")");
    if (g_forAllCall < g_forAllQueue.size()) {
        for (int idx : g_forAllQueue[g_forAllCall]) {
            void* atomic = F.atomics[idx];
            void* ret = cb(atomic, data);
            out("cbRet(" + tagPtr(atomic) + ")->" + tagPtr(ret) +
                ",cbAfter=" + tagPtr(rd<void*>(atomic, 0x70)));
        }
    }
    ++g_forAllCall;
    return clump;
}
void* rec_GetAnimHierarchy(void* skin) {
    out("GetAnimHierarchyFromSkinClump[sink](" + tagPtr(skin) +
        ")->hierarchy");
    return g_fix[g_side].hierarchy;
}
void* rec_MatrixArray(void* hier) {
    out("RpHAnimHierarchyGetMatrixArray[sink](" + tagPtr(hier) +
        ")->matrices");
    return g_fix[g_side].matrices;
}
int32_t rec_IdGetIndex(void* hier, int32_t bone) {
    out("RpHAnimIDGetIndex[sink](" + tagPtr(hier) + ",bone=" +
        num(bone) + ")->" + num(g_idIndex));
    return g_idIndex;
}
void rec_MatrixTranslate(void* mat, const float* off,
                         int32_t combine) {
    out("RwMatrixTranslate[sink](" + tagPtr(mat) + ",(" +
        fnum(off[0]) + "," + fnum(off[1]) + "," + fnum(off[2]) +
        ")," + num(combine) + ")");
}
void rec_MatrixRotate(void* mat, const float* axis, float angle,
                      int32_t combine) {
    out("RwMatrixRotate[sink](" + tagPtr(mat) + "," +
        tagPtr(axis) + "=(" + fnum(axis[0]) + "," + fnum(axis[1]) +
        "," + fnum(axis[2]) + ")," + fnum(angle) + "," +
        num(combine) + ")");
}
void rec_FrameUpdateObjects(void* frame) {
    out("RwFrameUpdateObjects[sink](" + tagPtr(frame) + ")");
}
void* rec_GetTaskJetPack(void* intel) {
    Fixture& F = g_fix[g_side];
    ++g_jetpackCalls;
    void* ret = nullptr;
    if (g_jetpackMode == 1)
        ret = g_jetpackCalls == 1 ? (void*)F.task : (void*)F.task2;
    if (g_jetpackMode == 2 && g_jetpackCalls == 1)
        ret = F.task;
    out("CPedIntelligence::GetTaskJetPack[sink](" + tagPtr(intel) +
        ",call=" + num(g_jetpackCalls) + ")->" + tagPtr(ret));
    return ret;
}
void rec_RenderJetPack(void* task, void* ped) {
    out("CTaskSimpleJetPack::RenderJetPack[sink](" + tagPtr(task) +
        "," + tagPtr(ped) + ")");
}
void* rec_AtomicDefault(void* atomic) {
    out("AtomicDefaultRenderCallBack[sink](" + tagPtr(atomic) +
        ",flags=" + num(static_cast<const unsigned char*>(atomic)[2]) +
        ",cb=" + tagPtr(rd<void*>(atomic, 0x70)) +
        ",geomFlags=" +
        hex32(rd<uint32_t>(g_fix[g_side].geometry, 0x10)) + ")");
    return atomic;
}
float rec_NearZ() {
    ++g_nearZCalls;
    float v = g_nearZSeq ? g_nearZ + 0.25f * (float)g_nearZCalls
                         : g_nearZ;
    out("RwIm2DGetNearScreenZ[sink](call=" + num(g_nearZCalls) +
        ")->" + fnum(v));
    return v;
}
void rec_Im2DPrim(int32_t type, void* verts, int32_t count) {
    out("RwIm2DRenderPrimitive_BUGFIX[sink](type=" + num(type) +
        ",count=" + num(count) + "," + vertsLog(verts, count) + ")");
}
void rec_Im2DIndexed(int32_t type, void* verts, int32_t count,
                     const uint16_t* idx, int32_t icount) {
    std::string indices;
    for (int32_t i = 0; i < icount; ++i) {
        if (i) indices += ",";
        indices += num(idx[i]);
    }
    out("RwIm2DRenderIndexedPrimitive_BUGFIX[sink](type=" +
        num(type) + ",count=" + num(count) + "," +
        vertsLog(verts, count) + ",idx=[" + indices + "])");
}
void rec_Im2DLine(void* verts, int32_t count, int32_t i0,
                  int32_t i1) {
    out("RwIm2DRenderLine_BUGFIX[sink](count=" + num(count) + "," +
        vertsLog(verts, count) + ",i=" + num(i0) + "," + num(i1) +
        ")");
}
void* rec_ImageCreate(int32_t w, int32_t h, int32_t depth) {
    Fixture& F = g_fix[g_side];
    out("RwImageCreate[sink](" + num(w) + "," + num(h) + "," +
        num(depth) + ")->" + (g_imageOk ? "image" : "null"));
    if (g_createImageMutateDims) {
        wr<int32_t>(F.raster, 0x18, 999);
        wr<int32_t>(F.raster, 0x1C, 888);
    }
    return g_imageOk ? (void*)F.image : nullptr;
}
void rec_ImageAlloc(void* img) {
    out("RwImageAllocatePixels[sink](" + tagPtr(img) + ")");
}
void rec_ImageSetFromRaster(void* img, void* raster) {
    out("RwImageSetFromRaster[sink](" + tagPtr(img) + "," +
        tagPtr(raster) + ")");
}
void rec_ImageMakeMask(void* img) {
    out("RwImageMakeMask[sink](" + tagPtr(img) + ")");
}
void rec_RasterSetFromImage(void* raster, void* img) {
    out("RwRasterSetFromImage[sink](" + tagPtr(raster) + "," +
        tagPtr(img) + ")");
}
void rec_ImageDestroy(void* img) {
    out("RwImageDestroy[sink](" + tagPtr(img) + ")");
}
void rec_InvertSink(void* self) {
    Fixture& F = g_fix[g_side];
    out("CShadowCamera::InvertRaster[sink](" + tagPtr(self) + ")");
    if (g_invertMutateGeom)
        wr<uint32_t>(F.geometry, 0x10, 0xDEADBEEFu);
}
void* rec_OutlineSink(void* self, const unsigned char* colour) {
    Fixture& F = g_fix[g_side];
    out("CShadowCamera::DrawOutlineBorder[sink](" + tagPtr(self) +
        ",(" + num(colour[0]) + "," + num(colour[1]) + "," +
        num(colour[2]) + "," + num(colour[3]) + "))->raster");
    return F.raster;
}

// ------------------------------------------------------------- seeding
void seedBase(int side) {
    Fixture& F = g_fix[side];
    std::memset(&F, 0, sizeof F);
    wr<void*>(F.shadow, 0, (void*)F.camera);
    wr<void*>(F.shadow, 8, (void*)F.texture);
    wr<void*>(F.camera, 8, (void*)F.frame);
    wr<void*>(F.camera, 0x80, (void*)F.raster);
    wr<float>(F.camera, 0xA8, 4.0f); // rhw = 0.25
    wr<float>(F.camera, 0xAC, 100.0f);
    wr<int32_t>(F.raster, 0x18, 128);
    wr<int32_t>(F.raster, 0x1C, 64);
    wr<int32_t>(F.raster2, 0x18, 32);
    wr<int32_t>(F.raster2, 0x1C, 16);
    wr<void*>(F.globalCamera, 0x80, (void*)F.globalRaster);
    wr<float>(F.globalCamera, 0xA8, 2.0f); // rhw global = 0.5
    wr<int32_t>(F.globalRaster, 0x18, 200);
    wr<int32_t>(F.globalRaster, 0x1C, 100);
    wr<void*>(F.engineGlobals, 0, (void*)F.globalCamera);
    F.engineVar = F.engineGlobals;
    wr<void*>(F.clump, 8, (void*)F.clumpFrame);
    for (int i = 0; i < 3; ++i) {
        wr<void*>(F.atomics[i], 0x30, (void*)F.geometry);
        wr<void*>(F.atomics[i], 0x70,
                  reinterpret_cast<void*>((uintptr_t)0x5EED));
    }
    wr<uint32_t>(F.geometry, 0x10, 0xFFFFFFFFu);
    wr<void*>(F.ped, 0x20, (void*)F.skinClump);
    wr<void*>(F.ped, 0x538, (void*)F.intelligence);
    wr<void*>(F.ped, 0x650, (void*)F.pedClump);
    wr<void*>(F.pedClump, 8, (void*)F.pedFrame);
    for (int i = 0; i < 64; ++i)
        wr<float>(F.matrices, (size_t)i * 4, (float)i + 0.5f);
    for (int i = 0; i < 16; ++i)
        wr<float>(F.pedFrame, 0x20 + (size_t)i * 4, -1.0f);
    F.yaxis[0] = 0.0f;
    F.yaxis[1] = 1.0f;
    F.yaxis[2] = 0.0f;
    F.carLod = 0.25f;
    F.coords[0] = 0.25f;
    F.coords[1] = 0.5f;
    F.coords[2] = 0.75f;
    F.coords[3] = 1.0f;
    g_beginOk = true;
    g_nearZ = 0.5f;
    g_nearZSeq = false;
    g_nearZCalls = 0;
    g_imageOk = true;
    g_jetpackMode = 0;
    g_jetpackCalls = 0;
    g_idIndex = 2;
    g_vertMask = 0;
    g_forAllQueue.clear();
    g_forAllCall = 0;
    g_beginMutateGeom = false;
    g_beginMutateDims = false;
    g_beginMutateCamRaster = false;
    g_invertMutateGeom = false;
    g_stateMutateGlobal = false;
    g_getFirstMutateGeom = false;
    g_createImageMutateDims = false;
}
// cbKind: 0 other, 1 null, 2 lowDetail sisi ini, 3 default sisi ini
void setAtomic(int side, int idx, uint8_t flags, int cbKind) {
    Fixture& F = g_fix[side];
    F.atomics[idx][2] = flags;
    void* cb = reinterpret_cast<void*>((uintptr_t)0x5EED);
    if (cbKind == 1) cb = nullptr;
    if (cbKind == 2) cb = g_lowDetail[side];
    if (cbKind == 3) cb = g_defaultResolved[side];
    wr<void*>(F.atomics[idx], 0x70, cb);
}
void dumpState() {
    Fixture& F = g_fix[g_side];
    out("state shadowCam=" + tagPtr(rd<void*>(F.shadow, 0)) +
        " tex=" + tagPtr(rd<void*>(F.shadow, 8)) +
        " camRaster=" + tagPtr(rd<void*>(F.camera, 0x80)) +
        " rasterDim=" + num(rd<int32_t>(F.raster, 0x18)) + "x" +
        num(rd<int32_t>(F.raster, 0x1C)) +
        " geomFlags=" + hex32(rd<uint32_t>(F.geometry, 0x10)) +
        " atomic0Cb=" + tagPtr(rd<void*>(F.atomics[0], 0x70)) +
        " carLod=" + fnum(F.carLod) +
        " pedMat0=" + fnum(rd<float>(F.pedFrame, 0x20)) +
        " pedMat15=" + fnum(rd<float>(F.pedFrame, 0x5C)));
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

constexpr uint32_t kM_uclump = 1u << 0;
constexpr uint32_t kM_uatomic = 1u << 1;
constexpr uint32_t kM_invert = 1u << 2;
constexpr uint32_t kM_outline = 1u << 3;
constexpr uint32_t kM_makegrad = 1u << 4;
constexpr uint32_t kM_apply = 1u << 5;
constexpr uint32_t kM_shadow = 1u << 6;
constexpr uint32_t kM_resample = 1u << 7;
constexpr uint32_t kM_grad = 1u << 8;

struct Sink {
    const char* name;
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_ZN5CRGBAC1Ehhhh", reinterpret_cast<void*>(&rec_CRgba),
     kM_uclump | kM_uatomic},
    {"_Z13RwCameraClearP8RwCameraP6RwRGBAi",
     reinterpret_cast<void*>(&rec_CameraClear),
     kM_uclump | kM_uatomic},
    {"_Z19RwCameraBeginUpdateP8RwCamera",
     reinterpret_cast<void*>(&rec_BeginUpdate),
     kM_uclump | kM_uatomic | kM_makegrad | kM_resample | kM_grad},
    {"_Z17RwCameraEndUpdateP8RwCamera",
     reinterpret_cast<void*>(&rec_EndUpdate),
     kM_uclump | kM_uatomic | kM_makegrad | kM_resample | kM_grad},
    {"_Z16RwRenderStateSet13RwRenderStatePv",
     reinterpret_cast<void*>(&rec_RenderStateSet),
     kM_uclump | kM_invert | kM_outline | kM_makegrad | kM_shadow |
         kM_resample | kM_grad},
    {"_ZN18CVisibilityPlugins21SetupVehicleVariablesEP7RpClump",
     reinterpret_cast<void*>(&rec_SetupVehicle), kM_uclump},
    {"_Z14GetFirstAtomicP7RpClump",
     reinterpret_cast<void*>(&rec_GetFirstAtomic), kM_uclump},
    {"_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_",
     reinterpret_cast<void*>(&rec_ForAllAtomics), kM_uclump},
    {"_Z29GetAnimHierarchyFromSkinClumpP7RpClump",
     reinterpret_cast<void*>(&rec_GetAnimHierarchy), kM_uclump},
    {"_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy",
     reinterpret_cast<void*>(&rec_MatrixArray), kM_uclump},
    {"_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi",
     reinterpret_cast<void*>(&rec_IdGetIndex), kM_uclump},
    {"_Z17RwMatrixTranslateP11RwMatrixTagPK5RwV3d15RwOpCombineType",
     reinterpret_cast<void*>(&rec_MatrixTranslate), kM_uclump},
    {"_Z14RwMatrixRotateP11RwMatrixTagPK5RwV3df15RwOpCombineType",
     reinterpret_cast<void*>(&rec_MatrixRotate), kM_uclump},
    {"_Z20RwFrameUpdateObjectsP7RwFrame",
     reinterpret_cast<void*>(&rec_FrameUpdateObjects), kM_uclump},
    {"_ZNK16CPedIntelligence14GetTaskJetPackEv",
     reinterpret_cast<void*>(&rec_GetTaskJetPack), kM_uclump},
    {"_ZN18CTaskSimpleJetPack13RenderJetPackEP4CPed",
     reinterpret_cast<void*>(&rec_RenderJetPack), kM_uclump},
    {"_Z27AtomicDefaultRenderCallBackP8RpAtomic",
     reinterpret_cast<void*>(&rec_AtomicDefault),
     kM_uclump | kM_uatomic},
    {"_Z20RwIm2DGetNearScreenZv",
     reinterpret_cast<void*>(&rec_NearZ),
     kM_invert | kM_outline | kM_makegrad | kM_shadow |
         kM_resample | kM_grad},
    {"_Z28RwIm2DRenderPrimitive_BUGFIX15RwPrimitiveTypeP14RwOpenGLVertexi",
     reinterpret_cast<void*>(&rec_Im2DPrim),
     kM_invert | kM_shadow | kM_resample | kM_grad},
    {"_Z35RwIm2DRenderIndexedPrimitive_BUGFIX15RwPrimitiveTypeP14RwOpenGLVertexiPti",
     reinterpret_cast<void*>(&rec_Im2DIndexed), kM_outline},
    {"_Z23RwIm2DRenderLine_BUGFIXP14RwOpenGLVertexiii",
     reinterpret_cast<void*>(&rec_Im2DLine), kM_makegrad},
    {"_Z13RwImageCreateiii",
     reinterpret_cast<void*>(&rec_ImageCreate), kM_apply},
    {"_Z21RwImageAllocatePixelsP7RwImage",
     reinterpret_cast<void*>(&rec_ImageAlloc), kM_apply},
    {"_Z20RwImageSetFromRasterP7RwImageP8RwRaster",
     reinterpret_cast<void*>(&rec_ImageSetFromRaster), kM_apply},
    {"_Z15RwImageMakeMaskP7RwImage",
     reinterpret_cast<void*>(&rec_ImageMakeMask), kM_apply},
    {"_Z20RwRasterSetFromImageP8RwRasterP7RwImage",
     reinterpret_cast<void*>(&rec_RasterSetFromImage), kM_apply},
    {"_Z14RwImageDestroyP7RwImage",
     reinterpret_cast<void*>(&rec_ImageDestroy), kM_apply},
    {"_ZN13CShadowCamera12InvertRasterEv",
     reinterpret_cast<void*>(&rec_InvertSink),
     kM_uclump | kM_uatomic | kM_apply},
    {"_ZN13CShadowCamera17DrawOutlineBorderERK6RwRGBA",
     reinterpret_cast<void*>(&rec_OutlineSink), kM_uclump},
};

struct Fns {
    void* fn[9][2];
};
const char* const kClaimNames[9] = {
    "_ZN13CShadowCamera6UpdateEP7RpClumpbP4CPed",
    "_ZN13CShadowCamera12InvertRasterEv",
    "_ZN13CShadowCamera17DrawOutlineBorderERK6RwRGBA",
    "_ZN13CShadowCamera6UpdateEP8RpAtomic",
    "_ZN13CShadowCamera18MakeGradientRasterEv",
    "_ZN13CShadowCamera21ApplyAlphaMapToRasterEv",
    "_ZN13CShadowCamera18ShadowRasterRenderEP5RwV2d",
    "_ZN13CShadowCamera14RasterResampleEP8RwRaster",
    "_ZN13CShadowCamera14RasterGradientEP8RwRaster",
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    for (int i = 0; i < 9; ++i) {
        f.fn[i][0] = c.origFn(kClaimNames[i]);
        f.fn[i][1] = c.revFn(kClaimNames[i]);
        if (!f.fn[i][0] || !f.fn[i][1]) {
            c.check(false, kClaimNames[i]);
            return false;
        }
    }
    // Identitas callback per sisi untuk tag + gate low-detail.
    g_defaultResolved[0] =
        c.origFn("_Z27AtomicDefaultRenderCallBackP8RpAtomic");
    g_defaultResolved[1] =
        c.revFn("_Z27AtomicDefaultRenderCallBackP8RpAtomic");
    g_lowDetail[0] = c.origFn(
        "_ZN18CVisibilityPlugins30RenderVehicleReallyLowDetailCBEP8RpAtomic");
    g_lowDetail[1] = c.revFn(
        "_ZN18CVisibilityPlugins30RenderVehicleReallyLowDetailCBEP8RpAtomic");
    if ((want & (kM_uclump | kM_uatomic)) &&
        (!g_defaultResolved[0] || !g_defaultResolved[1] ||
         !g_lowDetail[0] || !g_lowDetail[1])) {
        c.check(false, "w106 resolve callback default/lowDetail");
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
                    (std::string("w106 slot GOT ") +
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
            {"carLodLerp", (void*)&F.carLod, kM_uclump},
            {"_ZN6CPedIK7YaxisIKE", (void*)F.yaxis, kM_uclump},
            {"RwEngineInstance", (void*)&F.engineVar, kM_shadow},
        };
        for (const Global& g : globals) {
            if (!(g.mask & want)) continue;
            bool found = false;
            patchName(side, g.name, g.value, found);
            c.check(found,
                    (std::string("w106 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w106 GOT patch sink+global CShadowCamera");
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

} // namespace wave106

// ------------------------------------------------------------- cases
DT_TEST(wave106, w106_shadow_update_clump,
        "_ZN13CShadowCamera6UpdateEP7RpClumpbP4CPed") {
    using namespace wave106;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_uclump)) return;
    using Fn = void* (*)(void*, void*, bool, void*);
    auto call = [&](int side, bool vehicle, bool ped) {
        void* ret = reinterpret_cast<Fn>(f.fn[0][side])(
            g_fix[side].shadow, g_fix[side].clump, vehicle,
            ped ? (void*)g_fix[side].ped : nullptr);
        out("ret=" + tagPtr(ret));
        dumpState();
    };
    script(c,
           {"CRGBA::CRGBA[sink](255,255,255,0)\n"
            "RwCameraClear[sink](camera,(255,255,255,0),3)\n"
            "RwCameraBeginUpdate[sink](camera,camRaster=raster)"
            "->null",
            "ret=camera", "carLod=0.250000"},
           {"RwRenderStateSet", "SetupVehicleVariables",
            "GetFirstAtomic", "RpClumpForAllAtomics",
            "InvertRaster[sink]", "DrawOutlineBorder[sink]",
            "RwCameraEndUpdate", "GetTaskJetPack"},
           "w106 uclump BeginUpdate gagal kendaraan ped",
           [&](int side) {
               g_beginOk = false;
               call(side, true, true);
           });
    script(c,
           {"RwRenderStateSet[sink](14,0)\n"
            "GetFirstAtomic[sink](clump)->atomic0\n"
            "RpClumpForAllAtomics[sink](clump,cb,data=null,"
            "geomFlags=ffffff13)",
            "AtomicDefaultRenderCallBack[sink](atomic0,flags=0,"
            "cb=defaultCb,geomFlags=ffffff13)",
            "cbRet(atomic0)->atomic0,cbAfter=other",
            "cbRet(atomic1)->atomic1,cbAfter=defaultCb",
            "CShadowCamera::InvertRaster[sink](shadow)\n"
            "CShadowCamera::DrawOutlineBorder[sink](shadow,"
            "(0,0,0,255))->raster\n"
            "RwCameraEndUpdate[sink](camera)",
            "ret=camera", "geomFlags=ffffffff", "carLod=0.250000"},
           {"SetupVehicleVariables", "RwRenderStateSet[sink](20,",
            "GetTaskJetPack", "RenderJetPack"},
           "w106 uclump nonkendaraan ped null callback std",
           [&](int side) {
               setAtomic(side, 1, 0, 1); // cb null
               g_forAllQueue = {{0, 1}};
               call(side, false, false);
           });
    script(c,
           {"RwRenderStateSet[sink](14,0)\n"
            "RwRenderStateSet[sink](20,1)\n"
            "CVisibilityPlugins::SetupVehicleVariables[sink]"
            "(clump)\nGetFirstAtomic[sink](clump)->atomic0",
            "AtomicDefaultRenderCallBack[sink](atomic0,flags=4,"
            "cb=other",
            "cbRet(atomic1)->atomic1,cbAfter=lowDetailCb",
            "cbRet(atomic2)->atomic2,cbAfter=other",
            "DrawOutlineBorder[sink](shadow,(0,0,0,255))->raster\n"
            "RwRenderStateSet[sink](20,2)\n"
            "RwCameraEndUpdate[sink](camera)",
            "carLod=1.000000", "geomFlags=ffffffff"},
           {"AtomicDefaultRenderCallBack[sink](atomic1",
            "AtomicDefaultRenderCallBack[sink](atomic2",
            "GetTaskJetPack"},
           "w106 uclump kendaraan gate callback vehicle",
           [&](int side) {
               setAtomic(side, 0, 4, 0);
               setAtomic(side, 1, 4, 2); // lowDetail
               setAtomic(side, 2, 0, 0);
               g_forAllQueue = {{0, 1, 2}};
               call(side, true, false);
           });
    script(c,
           {"CPedIntelligence::GetTaskJetPack[sink](intelligence,"
            "call=1)->task\n"
            "CPedIntelligence::GetTaskJetPack[sink](intelligence,"
            "call=2)->null\n"
            "CShadowCamera::InvertRaster[sink](shadow)"},
           {"RenderJetPack", "GetAnimHierarchyFromSkinClump",
            "RpClumpForAllAtomics[sink](pedClump"},
           "w106 uclump ped clump null jetpack kedua null",
           [&](int side) {
               wr<void*>(g_fix[side].ped, 0x650, nullptr);
               g_jetpackMode = 2;
               g_forAllQueue = {{0}};
               call(side, false, true);
           });
    script(c,
           {"GetAnimHierarchyFromSkinClump[sink](skinClump)"
            "->hierarchy\n"
            "RpHAnimHierarchyGetMatrixArray[sink](hierarchy)"
            "->matrices\n"
            "RpHAnimIDGetIndex[sink](hierarchy,bone=24)->2\n"
            "RwFrameUpdateObjects[sink](pedFrame)",
            "GetTaskJetPack[sink](intelligence,call=1)->null",
            "RpClumpForAllAtomics[sink](pedClump,cb,data=null",
            "pedMat0=32.500000 pedMat15=47.500000"},
           {"RwMatrixTranslate", "RwMatrixRotate", "RenderJetPack",
            "call=2"},
           "w106 uclump ped anim biasa bone 24 salin matriks",
           [&](int side) {
               g_fix[side].ped[0x8DC] = 2;
               wr<uint32_t>(g_fix[side].ped, 0x730 + 0x40, 0x10);
               g_forAllQueue = {{0}, {1}};
               call(side, false, true);
           });
    script(c,
           {"RpHAnimIDGetIndex[sink](hierarchy,bone=3)->1\n"
            "RwMatrixTranslate[sink](pedFrameMat,(0.100000,"
            "-0.150000,0.000000),1)\n"
            "RwMatrixRotate[sink](pedFrameMat,yaxis=(0.000000,"
            "1.000000,0.000000),90.000000,1)\n"
            "RwFrameUpdateObjects[sink](pedFrame)",
            "CTaskSimpleJetPack::RenderJetPack[sink](task2,ped)",
            "RpClumpForAllAtomics[sink](pedClump,cb,data=null",
            "cbRet(atomic2)->atomic2,cbAfter=defaultCb",
            "pedMat0=16.500000 pedMat15=31.500000"},
           {"RenderJetPack[sink](task,"},
           "w106 uclump ped anim jetpack bone 3 hasil kedua",
           [&](int side) {
               g_fix[side].ped[0x8DC] = 0xFF; // entryIndex -1
               wr<uint32_t>(g_fix[side].ped, 0x730 - 0x20, 0x2E);
               g_idIndex = 1;
               g_jetpackMode = 1;
               setAtomic(side, 2, 0, 1);
               g_forAllQueue = {{0}, {2}};
               call(side, false, true);
           });
    script(c,
           {"geomFlags=12345610", "geomFlags=12345678",
            "geomFlags=0badf001", "geomFlags=0badf00d"},
           {"geomFlags=deadbeef"},
           "w106 uclump mutasi Begin GetFirst Invert restore",
           [&](int side) {
               g_forAllQueue = {{0}, {0}};
               g_beginMutateGeom = true;
               g_invertMutateGeom = true;
               call(side, false, false);
               g_beginMutateGeom = false;
               g_invertMutateGeom = false;
               g_getFirstMutateGeom = true;
               call(side, false, false);
           });
}

DT_TEST(wave106, w106_shadow_invert,
        "_ZN13CShadowCamera12InvertRasterEv") {
    using namespace wave106;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_invert)) return;
    using Fn = void (*)(void*);
    auto call = [&](int side) {
        reinterpret_cast<Fn>(f.fn[1][side])(g_fix[side].shadow);
        dumpState();
    };
    script(c,
           {"RwRenderStateSet[sink](6,0)\n"
            "RwRenderStateSet[sink](1,0)\n"
            "RwRenderStateSet[sink](12,1)\n"
            "RwRenderStateSet[sink](10,10)\n"
            "RwRenderStateSet[sink](11,1)\n"
            "RwIm2DRenderPrimitive_BUGFIX[sink](type=4,count=4,"
            "v0=(-10.000000,-10.000000,0.500000,0.250000,"
            "ffffffff,x,x),"
            "v1=(-10.000000,74.000000,0.500000,0.250000,"
            "ffffffff,x,x),"
            "v2=(138.000000,-10.000000,0.500000,0.250000,"
            "ffffffff,x,x),"
            "v3=(138.000000,74.000000,0.500000,0.250000,"
            "ffffffff,x,x))\n"
            "RwRenderStateSet[sink](6,1)\n"
            "RwRenderStateSet[sink](10,5)\n"
            "RwRenderStateSet[sink](11,6)"},
           {},
           "w106 invert 128x64 urutan state vertex",
           [&](int side) {
               g_vertMask = 1;
               call(side);
           });
    script(c,
           {"v3=(10.000000,10.000000,0.500000,inf,ffffffff,x,x)",
            "v0=(-10.000000,-10.000000,0.500000,-0.500000,"
            "ffffffff,x,x)",
            "v3=(-10.000000,5.000000,0.500000,-0.500000,"
            "ffffffff,x,x)"},
           {},
           "w106 invert dimensi 0 negatif rhw inf negatif",
           [&](int side) {
               g_vertMask = 1;
               wr<int32_t>(g_fix[side].raster, 0x18, 0);
               wr<int32_t>(g_fix[side].raster, 0x1C, 0);
               wr<float>(g_fix[side].camera, 0xA8, 0.0f);
               call(side);
               wr<int32_t>(g_fix[side].raster, 0x18, -20);
               wr<int32_t>(g_fix[side].raster, 0x1C, -5);
               wr<float>(g_fix[side].camera, 0xA8, -2.0f);
               call(side);
           });
    script(c,
           {"v0=(-10.000000,-10.000000,0.750000,",
            "v1=(-10.000000,74.000000,1.000000,",
            "v2=(138.000000,-10.000000,1.250000,",
            "v3=(138.000000,74.000000,1.500000,"},
           {},
           "w106 invert nearZ per vertex sequence",
           [&](int side) {
               g_vertMask = 1;
               g_nearZSeq = true;
               call(side);
           });
}

DT_TEST(wave106, w106_shadow_outline,
        "_ZN13CShadowCamera17DrawOutlineBorderERK6RwRGBA") {
    using namespace wave106;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_outline)) return;
    using Fn = void* (*)(void*, const unsigned char*);
    auto call = [&](int side, unsigned char r, unsigned char g,
                    unsigned char b, unsigned char a) {
        const unsigned char colour[4] = {r, g, b, a};
        void* ret = reinterpret_cast<Fn>(f.fn[2][side])(
            g_fix[side].shadow, colour);
        out("ret=" + tagPtr(ret));
        dumpState();
    };
    script(c,
           {"RwRenderStateSet[sink](6,0)\n"
            "RwRenderStateSet[sink](12,0)\n"
            "RwRenderStateSet[sink](1,0)\n"
            "RwIm2DRenderIndexedPrimitive_BUGFIX[sink](type=3,"
            "count=4,"
            "v0=(-1.500000,-1.500000,0.500000,0.250000,"
            "04030201,x,x),"
            "v1=(129.500000,-1.500000,0.500000,0.250000,"
            "04030201,x,x),"
            "v2=(129.500000,1.500000,0.500000,0.250000,"
            "04030201,x,x),"
            "v3=(-1.500000,1.500000,0.500000,0.250000,"
            "04030201,x,x),idx=[0,1,2,0,2,3])",
            "v0=(-1.500000,126.500000,0.500000,0.250000,"
            "04030201,x,x)",
            "v2=(129.500000,129.500000,0.500000,0.250000,"
            "04030201,x,x)",
            "RwRenderStateSet[sink](6,1)\n"
            "RwRenderStateSet[sink](12,1)",
            "ret=raster"},
           {},
           "w106 outline 128 warna packed 4 quad",
           [&](int side) {
               g_vertMask = 1;
               wr<int32_t>(g_fix[side].raster, 0x1C, 7);
               call(side, 1, 2, 3, 4);
           });
    script(c,
           {"v1=(1.500000,-1.500000,0.500000,0.250000,"
            "00000000,x,x)",
            "v0=(-1.500000,-1.500000,0.500000,-0.500000,"
            "ffffffff,x,x)",
            "v2=(-1.500000,-1.500000,0.500000,-0.500000,"
            "ffffffff,x,x)",
            "ret=raster"},
           {},
           "w106 outline size 0 negatif tinggi diabaikan",
           [&](int side) {
               g_vertMask = 1;
               wr<int32_t>(g_fix[side].raster, 0x18, 0);
               wr<int32_t>(g_fix[side].raster, 0x1C, 999);
               call(side, 0, 0, 0, 0);
               wr<int32_t>(g_fix[side].raster, 0x18, -3);
               wr<float>(g_fix[side].camera, 0xA8, -2.0f);
               call(side, 255, 255, 255, 255);
           });
}

DT_TEST(wave106, w106_shadow_update_atomic,
        "_ZN13CShadowCamera6UpdateEP8RpAtomic") {
    using namespace wave106;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_uatomic)) return;
    using Fn = void* (*)(void*, void*);
    auto call = [&](int side, int idx) {
        void* ret = reinterpret_cast<Fn>(f.fn[3][side])(
            g_fix[side].shadow, g_fix[side].atomics[idx]);
        out("ret=" + tagPtr(ret) + " atomicCb=" +
            tagPtr(rd<void*>(g_fix[side].atomics[idx], 0x70)));
        dumpState();
    };
    script(c,
           {"RwCameraClear[sink](camera,(255,255,255,0),3)",
            "RwCameraBeginUpdate[sink](camera,camRaster=raster)"
            "->null",
            "ret=camera atomicCb=other", "geomFlags=ffffffff"},
           {"RwRenderStateSet", "AtomicDefaultRenderCallBack",
            "InvertRaster[sink]", "RwCameraEndUpdate"},
           "w106 uatomic BeginUpdate gagal",
           [&](int side) {
               g_beginOk = false;
               call(side, 0);
           });
    script(c,
           {"AtomicDefaultRenderCallBack[sink](atomic0,flags=0,"
            "cb=defaultCb,geomFlags=ffffff03)\n"
            "CShadowCamera::InvertRaster[sink](shadow)\n"
            "RwCameraEndUpdate[sink](camera)\n"
            "ret=camera atomicCb=other",
            "AtomicDefaultRenderCallBack[sink](atomic1,flags=0,"
            "cb=defaultCb,geomFlags=ffffff03)",
            "ret=camera atomicCb=defaultCb",
            "geomFlags=ffffffff"},
           {"RwRenderStateSet", "RpClumpForAllAtomics"},
           "w106 uatomic mask 03 callback other null",
           [&](int side) {
               setAtomic(side, 1, 0, 1);
               call(side, 0);
               call(side, 1);
           });
    // Restore flag di Update(RpAtomic) terjadi SEBELUM
    // InvertRaster (beda dari Update(RpClump)): mutasi
    // perekam Invert bertahan di state akhir.
    script(c,
           {"geomFlags=12345600", "geomFlags=deadbeef"},
           {"geomFlags=12345678"},
           "w106 uatomic mutasi Begin Invert sesudah restore",
           [&](int side) {
               g_beginMutateGeom = true;
               g_invertMutateGeom = true;
               call(side, 0);
           });
}

DT_TEST(wave106, w106_shadow_make_gradient,
        "_ZN13CShadowCamera18MakeGradientRasterEv") {
    using namespace wave106;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_makegrad)) return;
    using Fn = void* (*)(void*);
    auto call = [&](int side) {
        void* ret =
            reinterpret_cast<Fn>(f.fn[4][side])(g_fix[side].shadow);
        out("ret=" + tagPtr(ret));
        dumpState();
    };
    script(c, {"ret=null"}, {"RwIm2DGetNearScreenZ",
                             "RwCameraBeginUpdate",
                             "RwRenderStateSet", "RenderLine"},
           "w106 makegrad kamera null",
           [&](int side) {
               g_vertMask = 1;
               wr<void*>(g_fix[side].shadow, 0, nullptr);
               call(side);
           });
    script(c,
           {"RwIm2DGetNearScreenZ[sink](call=1)->0.500000\n"
            "ret=null",
            "RwIm2DGetNearScreenZ[sink](call=2)->0.500000\n"
            "ret=null"},
           {"RwCameraBeginUpdate", "RwRenderStateSet", "RenderLine"},
           "w106 makegrad tinggi 0 negatif nearZ tetap",
           [&](int side) {
               g_vertMask = 1;
               wr<int32_t>(g_fix[side].raster, 0x1C, 0);
               call(side);
               wr<int32_t>(g_fix[side].raster, 0x1C, -5);
               call(side);
           });
    script(c,
           {"RwCameraBeginUpdate[sink](camera,camRaster=raster)"
            "->null\nret=raster"},
           {"RwRenderStateSet", "RenderLine", "RwCameraEndUpdate"},
           "w106 makegrad BeginUpdate gagal return raster",
           [&](int side) {
               g_vertMask = 1;
               g_beginOk = false;
               wr<int32_t>(g_fix[side].raster, 0x1C, 4);
               call(side);
           });
    script(c,
           {"RwRenderStateSet[sink](1,0)\n"
            "RwRenderStateSet[sink](6,0)\n"
            "RwRenderStateSet[sink](12,0)\n"
            "RwRenderStateSet[sink](11,1)\n"
            "RwRenderStateSet[sink](10,10)\n"
            "RwRenderStateSet[sink](7,1)\n"
            "RwIm2DRenderLine_BUGFIX[sink](count=2,"
            "v0=(0.000000,0.000000,0.500000,0.250000,"
            "80808080,x,x),"
            "v1=(128.000000,0.000000,0.500000,0.250000,"
            "80808080,x,x),i=0,1)",
            "70707070", "60606060", "50505050",
            "v0=(0.000000,4.000000,0.500000,0.250000,"
            "40404040,x,x)",
            "RwRenderStateSet[sink](6,1)\n"
            "RwRenderStateSet[sink](11,6)\n"
            "RwRenderStateSet[sink](10,5)\n"
            "RwRenderStateSet[sink](7,2)\n"
            "RwCameraEndUpdate[sink](camera)\nret=raster"},
           {},
           "w106 makegrad tinggi 4 alpha step 16",
           [&](int side) {
               g_vertMask = 1;
               wr<int32_t>(g_fix[side].raster, 0x1C, 4);
               call(side);
           });
    script(c,
           {"80808080", "40404040", "6a6a6a6a", "55555555",
            "v1=(0.000000,0.000000,", "v1=(-10.000000,3.000000,"},
           {},
           "w106 makegrad tinggi 1 dan 3 trunc alpha",
           [&](int side) {
               g_vertMask = 1;
               wr<int32_t>(g_fix[side].raster, 0x18, 0);
               wr<int32_t>(g_fix[side].raster, 0x1C, 1);
               call(side);
               wr<int32_t>(g_fix[side].raster, 0x18, -10);
               wr<int32_t>(g_fix[side].raster, 0x1C, 3);
               call(side);
           });
    script(c,
           {"v1=(10.000000,2.000000,", "rasterDim=999x888",
            "ret=raster"},
           {"v1=(999.000000"},
           "w106 makegrad mutasi dimensi di BeginUpdate",
           [&](int side) {
               g_vertMask = 1;
               wr<int32_t>(g_fix[side].raster, 0x18, 10);
               wr<int32_t>(g_fix[side].raster, 0x1C, 2);
               g_beginMutateDims = true;
               call(side);
           });
}

DT_TEST(wave106, w106_shadow_apply_alpha,
        "_ZN13CShadowCamera21ApplyAlphaMapToRasterEv") {
    using namespace wave106;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_apply)) return;
    using Fn = void (*)(void*);
    auto call = [&](int side) {
        reinterpret_cast<Fn>(f.fn[5][side])(g_fix[side].shadow);
        dumpState();
    };
    script(c, {"camRaster=null"},
           {"RwImageCreate", "InvertRaster[sink]"},
           "w106 apply raster null",
           [&](int side) {
               wr<void*>(g_fix[side].camera, 0x80, nullptr);
               call(side);
           });
    script(c, {"RwImageCreate[sink](128,64,32)->null"},
           {"RwImageAllocatePixels", "InvertRaster[sink]",
            "RwImageSetFromRaster", "RwImageMakeMask",
            "RwRasterSetFromImage", "RwImageDestroy"},
           "w106 apply image null",
           [&](int side) {
               g_imageOk = false;
               call(side);
           });
    script(c,
           {"RwImageCreate[sink](128,64,32)->image\n"
            "RwImageAllocatePixels[sink](image)\n"
            "CShadowCamera::InvertRaster[sink](shadow)\n"
            "RwImageSetFromRaster[sink](image,raster)\n"
            "RwImageMakeMask[sink](image)\n"
            "RwRasterSetFromImage[sink](raster,image)\n"
            "RwImageDestroy[sink](image)",
            "rasterDim=999x888", "RwImageCreate[sink](0,-5,32)"},
           {},
           "w106 apply sukses urutan mutasi dimensi",
           [&](int side) {
               g_createImageMutateDims = true;
               call(side);
               g_createImageMutateDims = false;
               wr<int32_t>(g_fix[side].raster, 0x18, 0);
               wr<int32_t>(g_fix[side].raster, 0x1C, -5);
               call(side);
           });
}

DT_TEST(wave106, w106_shadow_raster_render,
        "_ZN13CShadowCamera18ShadowRasterRenderEP5RwV2d") {
    using namespace wave106;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_shadow)) return;
    using Fn = void* (*)(void*, float*);
    auto call = [&](int side, bool coords) {
        void* ret = reinterpret_cast<Fn>(f.fn[6][side])(
            g_fix[side].shadow,
            coords ? g_fix[side].coords : nullptr);
        out("ret=" + tagPtr(ret) + " globalDim=" +
            num(rd<int32_t>(g_fix[side].globalRaster, 0x18)) + "x" +
            num(rd<int32_t>(g_fix[side].globalRaster, 0x1C)) +
            " coords0=" + fnum(g_fix[side].coords[0]));
        dumpState();
    };
    script(c,
           {"RwRenderStateSet[sink](11,1)\n"
            "RwRenderStateSet[sink](10,2)\n"
            "RwRenderStateSet[sink](9,2)\n"
            "RwRenderStateSet[sink](1,raster)\n"
            "RwIm2DGetNearScreenZ[sink](call=1)->0.500000\n"
            "RwIm2DRenderPrimitive_BUGFIX[sink](type=4,count=4,"
            "v0=(50.000000,50.000000,0.500000,0.500000,"
            "ffffffff,ffffffff,0.000000),"
            "v1=(50.000000,100.000000,0.500000,0.500000,"
            "ffffffff,0.000000,1.000000),"
            "v2=(150.000000,50.000000,0.500000,0.500000,"
            "ffffffff,1.000000,0.000000),"
            "v3=(150.000000,100.000000,0.500000,0.500000,"
            "ffffffff,1.000000,1.000000))\n"
            "RwRenderStateSet[sink](11,6)\n"
            "RwRenderStateSet[sink](10,5)",
            "ret=globalRaster"},
           {},
           "w106 shadowrender coords eksplisit u ffffffff",
           [&](int side) {
               g_vertMask = 3;
               call(side, true);
           });
    script(c,
           {"v0=(166.000000,2.000000,", "v1=(166.000000,17.000000,",
            "v2=(196.000000,2.000000,", "v3=(196.000000,17.000000,",
            "ret=globalRaster"},
           {},
           "w106 shadowrender coords null default",
           [&](int side) {
               g_vertMask = 3;
               call(side, false);
           });
    script(c,
           {"RwRenderStateSet[sink](1,null)",
            "v0=(-100.000000,200.000000,",
            "v3=(300.000000,-100.000000,", "ret=globalRaster"},
           {},
           "w106 shadowrender coords negatif raster sendiri null",
           [&](int side) {
               g_vertMask = 3;
               wr<void*>(g_fix[side].camera, 0x80, nullptr);
               g_fix[side].coords[0] = -0.5f;
               g_fix[side].coords[1] = 2.0f;
               g_fix[side].coords[2] = 1.5f;
               g_fix[side].coords[3] = -1.0f;
               call(side, true);
           });
    script(c,
           {"v0=(50.000000,50.000000,", "globalDim=999x888",
            "coords0=9.000000", "ret=globalRaster"},
           {"v0=(2250.000000"},
           "w106 shadowrender mutasi state dimensi coords",
           [&](int side) {
               g_vertMask = 3;
               g_stateMutateGlobal = true;
               call(side, true);
           });
}

DT_TEST(wave106, w106_shadow_resample,
        "_ZN13CShadowCamera14RasterResampleEP8RwRaster") {
    using namespace wave106;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_resample)) return;
    using Fn = void* (*)(void*, void*);
    auto call = [&](int side, bool source) {
        void* ret = reinterpret_cast<Fn>(f.fn[7][side])(
            g_fix[side].shadow,
            source ? (void*)g_fix[side].raster2 : nullptr);
        out("ret=" + tagPtr(ret));
        dumpState();
    };
    script(c, {"ret=null shadowCam=null"},
           {"RwCameraBeginUpdate", "RwRenderStateSet",
            "RenderPrimitive"},
           "w106 resample kamera null",
           [&](int side) {
               wr<void*>(g_fix[side].shadow, 0, nullptr);
               call(side, true);
           });
    script(c,
           {"RwCameraBeginUpdate[sink](camera,camRaster=raster)"
            "->null\nret=raster"},
           {"RwRenderStateSet", "RenderPrimitive",
            "RwCameraEndUpdate"},
           "w106 resample BeginUpdate gagal",
           [&](int side) {
               g_beginOk = false;
               call(side, true);
           });
    script(c,
           {"RwRenderStateSet[sink](10,2)\n"
            "RwRenderStateSet[sink](11,1)\n"
            "RwRenderStateSet[sink](6,0)\n"
            "RwRenderStateSet[sink](9,2)\n"
            "RwRenderStateSet[sink](1,raster2)\n"
            "RwIm2DGetNearScreenZ[sink](call=1)->0.500000\n"
            "RwIm2DRenderPrimitive_BUGFIX[sink](type=4,count=4,"
            "v0=(0.000000,0.000000,0.500000,0.250000,"
            "ffffffff,0.000000,0.000000),"
            "v1=(0.000000,128.000000,0.500000,0.250000,"
            "ffffffff,0.000000,1.000000),"
            "v2=(128.000000,0.000000,0.500000,0.250000,"
            "ffffffff,1.000000,0.000000),"
            "v3=(128.000000,128.000000,0.500000,0.250000,"
            "ffffffff,1.000000,1.000000))\n"
            "RwRenderStateSet[sink](6,1)\n"
            "RwRenderStateSet[sink](10,5)\n"
            "RwRenderStateSet[sink](11,6)\n"
            "RwCameraEndUpdate[sink](camera)\nret=raster"},
           {},
           "w106 resample sukses width kedua sumbu",
           [&](int side) { call(side, true); });
    script(c,
           {"v0=(0.000000,0.000000,0.500000,0.250000,"
            "ffffffff,nan,nan)",
            "RwRenderStateSet[sink](1,null)",
            "v0=(0.000000,0.000000,0.500000,0.250000,"
            "ffffffff,-0.000000,-0.000000)",
            "v3=(-128.000000,-128.000000,0.500000,0.250000,"
            "ffffffff,1.000000,1.000000)"},
           {},
           "w106 resample width 0 NaN negatif source null",
           [&](int side) {
               wr<int32_t>(g_fix[side].raster, 0x18, 0);
               call(side, true);
               wr<int32_t>(g_fix[side].raster, 0x18, -128);
               call(side, false);
           });
    script(c,
           {"v3=(10.000000,10.000000,", "rasterDim=999x888",
            "ret=raster"},
           {"v3=(999.000000"},
           "w106 resample mutasi width di BeginUpdate",
           [&](int side) {
               wr<int32_t>(g_fix[side].raster, 0x18, 10);
               g_beginMutateDims = true;
               call(side, true);
           });
}

DT_TEST(wave106, w106_shadow_gradient,
        "_ZN13CShadowCamera14RasterGradientEP8RwRaster") {
    using namespace wave106;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_grad)) return;
    using Fn = void* (*)(void*, void*);
    auto call = [&](int side) {
        void* ret = reinterpret_cast<Fn>(f.fn[8][side])(
            g_fix[side].shadow, g_fix[side].raster2);
        out("ret=" + tagPtr(ret) + " raster2Width=" +
            num(rd<int32_t>(g_fix[side].raster2, 0x18)));
        dumpState();
    };
    script(c,
           {"RwCameraBeginUpdate[sink](camera,camRaster=raster2)"
            "->camera\n"
            "RwRenderStateSet[sink](10,1)\n"
            "RwRenderStateSet[sink](11,3)\n"
            "RwRenderStateSet[sink](6,0)\n"
            "RwRenderStateSet[sink](9,2)\n"
            "RwRenderStateSet[sink](1,raster)\n"
            "RwIm2DGetNearScreenZ[sink](call=1)->0.500000\n"
            "RwIm2DRenderPrimitive_BUGFIX[sink](type=4,count=4,"
            "v0=(0.000000,0.000000,0.500000,0.250000,"
            "ffffffff,0.000000,x),"
            "v1=(x,32.000000,0.500000,0.250000,"
            "ffffffff,0.000000,1.000000),"
            "v2=(32.000000,0.000000,0.500000,0.250000,"
            "ffffffff,0.000000,1.000000),"
            "v3=(32.000000,32.000000,0.500000,0.250000,"
            "ffffffff,1.000000,1.000000))\n"
            "RwRenderStateSet[sink](6,1)\n"
            "RwRenderStateSet[sink](10,5)\n"
            "RwRenderStateSet[sink](11,6)\n"
            "RwCameraEndUpdate[sink](camera)",
            "ret=raster2", "camRaster=raster"},
           {},
           "w106 gradient swap UV quirk restore",
           [&](int side) {
               g_vertMask = 2;
               call(side);
           });
    script(c,
           {"RwCameraBeginUpdate[sink](camera,camRaster=raster2)"
            "->null\nret=raster2",
            "camRaster=raster"},
           {"RwRenderStateSet", "RenderPrimitive",
            "RwCameraEndUpdate"},
           "w106 gradient BeginUpdate gagal restore",
           [&](int side) {
               g_vertMask = 2;
               g_beginOk = false;
               call(side);
           });
    script(c,
           {"RwRenderStateSet[sink](1,null)",
            "v3=(0.000000,0.000000,", "camRaster=null",
            "v3=(-32.000000,-32.000000,", "camRaster=raster"},
           {},
           "w106 gradient width 0 negatif oldRaster null",
           [&](int side) {
               g_vertMask = 2;
               wr<void*>(g_fix[side].camera, 0x80, nullptr);
               wr<int32_t>(g_fix[side].raster2, 0x18, 0);
               call(side);
               wr<void*>(g_fix[side].camera, 0x80,
                         (void*)g_fix[side].raster);
               wr<int32_t>(g_fix[side].raster2, 0x18, -32);
               call(side);
           });
    script(c,
           {"v3=(32.000000,32.000000,", "raster2Width=777",
            "camRaster=raster", "ret=raster2"},
           {"camRaster=texture", "v3=(777.000000"},
           "w106 gradient mutasi Begin ditimpa restore",
           [&](int side) {
               g_vertMask = 2;
               g_beginMutateDims = true;
               g_beginMutateCamRaster = true;
               call(side);
           });
}
