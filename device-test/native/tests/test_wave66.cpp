// Differential A/B wave 66: upgrade parsial gelombang 36 --
// cluster RenderWare/plugin sisa kecil lintas slice
// (8 simbol, 260 byte: openGLImmInstanceNode,
// CVisibilityPlugins::IsClumpVisible, RpWorldSectorRender,
// CCarFXRenderer::Initialise, ForceVehiclePipeOnAtomicCB,
// _rwCameraValClose, openGLSubmitNoLightNodeInit,
// Get2DEffectAtomicCallback).
// HEAD cb76794 (wave65), verified 12.636/18.265.
//
// Asal parsial: proposals/renderware/core-pipe-driver.md
// memberi openGLImmInstanceNode + openGLSubmitNoLightNodeInit
// P (node_def; body submit = emu GL) dan _rwCameraValClose P
// (state LogoRaster global); world.md memberi
// RpWorldSectorRender bisa (tail-call renderCallBack dunia
// kini); rwstuff-visibility.md memberi IsClumpVisible P
// (tail-call pointer slot clump yang high-half-nya tertimpa
// alpha) dan mencatat Get2DEffectAtomicCallback di luar
// slice-nya; pipes-custom.md memberi CCarFXRenderer::
// Initialise B (CreatePipe Rx belum terbukti);
// saveloadetc/07 memberi ForceVehiclePipeOnAtomicCB parsial.
// Alasan itu gugur dengan perekam GOT pola wave37-65: 19 sink
// wajib + 3 sink opsional (RwImageAllocatePixels/Copy/
// Resample, hanya cabang mismatch _rwCameraValOpen yang
// tidak diambil skrip) diganti perekam preset/queue lewat
// slot GOT di kedua DSO (kandidat nama mangled ledger +
// awalan "rev_" untuk sisi rev; semua slot yang ditemukan
// dipatch), dan 3 global data (RwEngineInstance,
// CVisibilityPlugins::ms_clumpPluginOffset,
// g2dEffectPluginOffset) dialihkan lewat slot GOT-nya ke
// storage fabrikasi per sisi. Setup per case hanya mematch
// sink/global mask case itu, jadi slot yang hilang hanya
// menggagalkan case terkait. State statik TU yang tidak
// punya slot GOT (openGLImmPool, openGLPrimConvTbl,
// LogoRaster) tidak di-poke langsung: ia di-seed/dibuktikan
// lewat fungsi tetangga aslinya yang TIDAK diklaim file ini
// -- openGLSubmitNoLightNode sebagai probe baca pool+tabel
// (emu_gl* perekam), _rwCameraValOpen sebagai seeder
// LogoRaster (RwImage*/RwRaster* perekam). Klaim tetap hanya
// simbol yang dipanggil literal pada cabang pembentuk
// badannya; probe/seeder tidak masuk DT_TEST. Tidak ada
// engine/world/clump/atomic/pool/raster hidup: semua yang
// disentuh badan adalah log perekam + storage fabrikasi
// (engine currentWorld+0x08, world renderCallBack+0x98,
// atomic geometry+0x30, pool numElements+0x00/elements+0x08/
// stash.flags+0x18/ltm+0x20/primType+0x60/indices+0x68/
// numIndices+0x70, vertex stride 0x24 colour+0x18 uv+0x1C,
// RwImage width+0x04/height+0x08/depth+0x0C/stride+0x10/
// cpPixels+0x18). Semantik perekam yang memutasi dinyatakan
// eksplisit: RwImageCreate perekam menulis width/height/
// depth dari argumennya ke fixture image,
// RwImageFindRasterFormat perekam menulis preset
// width/height/depth/flags ke out-param-nya, callback
// visibility/sector fabrikasi mengembalikan queue preset.
// Perekam lain hanya mencatat / mengembalikan queue preset.
// Perilaku di seberang sink (isi CreatePipe/CustomCarPipe-
// AtomicSetup/emu_gl/RwImage sungguhan, isi pool sesudah
// submit sungguhan) bukan badan fungsi-fungsi ini dan tidak
// diklaim; model-check hadir+absen per skrip memastikan
// kedua sisi yang sama-sama no-op/gagal seeding tidak lulus
// diam-diam.
//
// Ditolak: seluruh daftar hindari wave39-65 tetap:
// CCheat, NVEvent, RwIm2D/CFont, jpeg, deflate, png_image,
// mpg123, OpenAL/OAL, NvAPK, RQ, CdStream/CStreaming,
// EmuRenderTarget/barstate/ImplShader/EmuShader,
// InteriorShop/BreakObject/clouds/fluff, Rs*/skeleton,
// baintogl, RQES2, CGlass/C3dMarkers/CMirrors, im3dpipe,
// callback traversal Clump/Ped/Models, CustomBuilding,
// RwRenderState, OpenGLLights, CShadowCamera/
// RealTimeShadow/specialfx, TextureDatabaseRuntime,
// PlantMgr/PostEffects/WaterLevel, Grass, CarPlate,
// CFileLoader, CAEAudioHardware, p2core, ProcObjects,
// MP3Bank, AEStream, ColStore/IplStore, Shopping, D0,
// CRope/CRopes, CCollision, CAEPedSpeech, Interior_c/Group,
// CPlayerInfo, Fire/Projectile/Coronas/InteriorOffice,
// Events/Main/Entity/Renderer/World, HandObject/
// PedModelInfo/ClumpLoad/Roadsign/MobileMenu, nested Init,
// loader Init_overlay, sisa CObject/CCarCtrl/CCamera/CCam/
// CVehicleModelInfo/Models/Vehicle/Audio/Radio besar,
// LoadPathSplines, CWeapon/CShadows/CPhysical/
// CAEVehicleAudioEntity mahal, CopyObjectsCB,
// DoFade/AppEvent/Pump/TemporaryFPS, MaterialUpdateUVAnimCB,
// LoadPedStats, CloseFile gate, SurfaceInfos/UserDisplay/
// FileMgrInit/PedStatsInit, GetNearestDistance, SetupLighting,
// LoadIniFile/PlaceNameProcess, Render_BeforeClouds,
// PlayerSkin/Skidmarks Shutdown gate, RemoveRefsForAtomic,
// ShCam CB, DeleteMarkerObject. (CCustomCarEnvMapPipeline
// di sini hanya sink perekam CreatePipe, bukan klaim
// CustomBuilding; emu_gl* hanya sink probe submit.)
// Pembanding termurah dinilai ulang dari ledger: sesudah
// wave65 tidak ada class >=8 sisa di luar daftar hindari
// (semua class >=8 termurah -- CPostEffects 440,
// CClumpModelInfo callback 576, CAEAudioHardware 752,
// CStreaming 760, EmuShader 828, CObject 864, CFileLoader
// 924, CWaterLevel 960, CEntity 1.000, CPlayerInfo 1.064,
// CVehicleModelInfo 1.084, OALSource 1.100, Interior 1.240+,
// CGlass 1.376, CRenderer 1.432, CEventHandler 1.612,
// CWorld 1.720, CPlantMgr 2.524, CAEPedSpeech 2.940,
// C3dMarkers 3.048, CShadows 3.428, CPhysical 3.500,
// CCamera 3.744, CAEVehicleAudioEntity 4.288, CCam 9.636,
// CClouds 10.488 -- masuk daftar hindari), jadi cluster
// lintas slice 8 simbol terkecil yang jujur adalah cluster
// ini 8/260 (20+20+24+28+36+44+44+44). Yang lebih kecil/
// setara ditolak satu-satu: customCarPipelineSetupAtomicCB
// 4 (proposal B: jangan klaim, tail-call saja),
// cBuoyancy D2 8 (dtor kosong), __on_dlclose 12 + atexit 24
// (return saja / ambiguitas dlsym libc),
// _rwOpenGLRasterRenderFast/Scaled/Render 12/24/24 (wrapper
// ke OpenGLRasterRenderFunc 1.460 byte: quad RQ tidak bisa,
// klaim wrapper menuntut badan penuh -- bukan murah jujur),
// GetThiz/AND_GetObj/GetJavaVM (NVEvent), GetGTA3ImgSize
// (CdStream), GetModelFromName 20 (Models), emu_Shutdown 24
// (Emu), CloseFile 28 gate, RenderQueue::Finish 36 (RQ),
// _rwRenderPipelineClose 36 (p2core), OS_DebugBreak 36
// (trap), nv_set_attrib_by_index 36 (GL tanpa konteks,
// observasi lemah), PerformanceWarning 40 (printf saja),
// textureCompare 40 (gate dibuang wave22), MoveTexturesCB
// 44 (callback FileLoader). Berikutnya sesudah cluster ini:
// CTimeCycle::Update 48, _rwOpenGLRasterClear 52,
// NVCompressFlush 52, CMemoryMgr::GetSizeOfHoles 56
// (heap _ZL belum-init, lemah), FakeCalloc 64,
// rwDestroyEntry 68, CBuilding::ReplaceWithNewModel 76.
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp dengan
// regex gen_includes.py saat file ini ditulis: sisa
// belum-terklaim 1.721 baris / 1.697 nama unik, klaim
// qualified hanya menutup baris alamatnya; sesudah file ini
// 1.713 baris / 1.689 nama), dipanggil literal di body
// case-nya pada cabang pembentuk badannya:
//   w66_imm_instance  openGLImmInstanceNode 0x276B0C
//   w66_clump_visible IsClumpVisible 0x6FB9AC
//   w66_sector_render RpWorldSectorRender 0x2C59A8
//   w66_carfx_init    CCarFXRenderer::Initialise 0x38B080
//   w66_force_vehicle ForceVehiclePipeOnAtomicCB 0x5511BC
//   w66_camera_close  _rwCameraValClose 0x26E42C
//   w66_node_init     openGLSubmitNoLightNodeInit 0x27703C
//   w66_2deffect_cb   Get2DEffectAtomicCallback 0x6F50A0
//
// Cakupan cabang:
// - openGLImmInstanceNode: self null/fixture diabaikan,
//   return 1; params->dataParam poolA tersimpan terbukti
//   probe submit merender vertex poolA walau params probe
//   menunjuk poolB; simpan poolB mengganti pool probe
//   (linelist non-indexed, pasangan vertex); pool indexed
//   trilist (urutan indeks, tanpa texcoord saat flags bit0
//   mati); ltm identity-flag tidak push, ltm biasa
//   push+pop membungkus glBegin/glEnd.
// - IsClumpVisible: offset plugin 0x40/0/0x80 dibaca dari
//   global fabrikasi, callback di clump+offset dipanggil
//   dengan clump itu (decoy di offset tetangga tidak
//   dipanggil), return callback diteruskan utuh (0/1/7).
// - RpWorldSectorRender: currentWorld dari engine+0x08,
//   renderCallBack world+0x98 dipanggil dengan sector
//   (decoy +0x90/+0xA0 tidak dipanggil), return callback
//   diteruskan (sector/null/world).
// - CCarFXRenderer::Initialise: CreatePipe 0 -> false,
//   1/2/-1 -> true (boolify !=0).
// - ForceVehiclePipeOnAtomicCB: CustomCarPipeAtomicSetup
//   dipanggil dengan atomic (termasuk null), data
//   null/fixture diabaikan, return atomic utuh.
// - _rwCameraValClose: LogoRaster null -> tanpa destroy;
//   sesudah _rwCameraValOpen seeder (image 128x64x32,
//   stride 512, format cocok, raster dibuat+SetFromImage+
//   image dihancurkan) Close menghancurkan raster tepat
//   sekali lalu null (Close kedua senyap); rasterCreate
//   null -> tanpa SetFromImage dan Close senyap; Open
//   kedua saat sudah terbuka senyap, Close tetap sekali.
// - openGLSubmitNoLightNodeInit: nodeDef null/fixture
//   diabaikan, return 1; tabel terbukti probe submit
//   primType 0..6 -> glBegin 0,1,3,4,5,6,0, primType 0/6
//   jalur error _rwerror(0x25)+RwErrorSet{0,preset},
//   primType 1..5 tanpa vertex hanya glBegin/glEnd;
//   Init ulang menulis tabel yang sama.
// - Get2DEffectAtomicCallback: offset plugin 0x48/0 dari
//   global fabrikasi; plugin null / count 0 -> return
//   atomic, *data utuh; count 3 / -1 -> *data=atomic,
//   return null.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada di
// salah satu DSO (panggilan langsung / nama slot di luar
// kandidat), setup case terkait gagal eksplisit: klaim
// tidak diturunkan ke bukti state-akhir saja dan simbol
// tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT ke-19 sink wajib + 3 global di kedua
// DSO dan nama slot rev-nya belum terverifikasi tanpa run;
// urutan case mengasumsikan fork-per-case framework untuk
// state LogoRaster awal null (skrip dalam case ini sendiri
// berurutan deterministik). Integrator: regen
// cases.inc/ledger.inc lewat device-test/tools/
// gen_includes.py. Case yang lulus menaikkan tepat simbol
// daftarnya; tidak ada yang verified karena ditulis.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <vector>

namespace wave66 {

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string fbits(float f) {
    uint32_t b;
    std::memcpy(&b, &f, sizeof b);
    char buf[16];
    std::snprintf(buf, sizeof buf, "0x%08X", b);
    return buf;
}
template <typename T> T rd(const void* p, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const char*>(p) + off, sizeof v);
    return v;
}
template <typename T> void wr(void* p, size_t off, T v) {
    std::memcpy(static_cast<char*>(p) + off, &v, sizeof v);
}

enum {
    kAtomicGeometry = 0x30,
    kEngineWorld = 0x08,
    kWorldRenderCB = 0x98,
    kPoolNumElements = 0x00,   // uint16
    kPoolElements = 0x08,
    kPoolFlags = 0x18,
    kPoolLtm = 0x20,
    kPoolPrimType = 0x60,
    kPoolIndices = 0x68,
    kPoolNumIndices = 0x70,
    kVertexStride = 0x24,
    kVertexColour = 0x18,
    kVertexUv = 0x1C,
    kMatrixFlags = 0x0C,
    kImageWidth = 0x04,
    kImageHeight = 0x08,
    kImageDepth = 0x0C,
    kImageStride = 0x10,
    kImagePixels = 0x18,
};

struct Fixture {
    alignas(16) unsigned char clump[0x100];
    alignas(16) unsigned char atomic[0xB0];
    alignas(16) unsigned char geometry[0x100];
    alignas(16) unsigned char plugin[0x40];
    alignas(16) unsigned char sector[0xF0];
    alignas(16) unsigned char world[0xB0];
    alignas(16) unsigned char engine[0x20];
    alignas(16) unsigned char params[0x10];
    alignas(16) unsigned char poolA[0x78];
    alignas(16) unsigned char poolB[0x78];
    alignas(16) unsigned char vertsA[4 * kVertexStride];
    alignas(16) unsigned char vertsB[4 * kVertexStride];
    alignas(16) uint16_t indices[8];
    alignas(16) unsigned char matrix[0x40];
    alignas(16) unsigned char image[0x28];
    alignas(16) unsigned char raster[0x50];
    alignas(16) unsigned char dataSlot[0x10];
    void* enginePtr = nullptr;   // RwEngineInstance value
    int32_t clumpOffset = 0;     // ms_clumpPluginOffset
    int32_t effectOffset = 0;    // g2dEffectPluginOffset
};
Fixture g_fix[2];
int g_side = 0;

std::string tagPtr(const void* p) {
    if (!p) return "null";
    Fixture& F = g_fix[g_side];
    const unsigned char* q = static_cast<const unsigned char*>(p);
    struct Range {
        const unsigned char* base;
        size_t n;
        const char* name;
    };
    const Range ranges[] = {
        {F.clump, sizeof F.clump, "CLUMP"},
        {F.atomic, sizeof F.atomic, "ATOMIC"},
        {F.geometry, sizeof F.geometry, "GEOMETRY"},
        {F.plugin, sizeof F.plugin, "PLUGIN"},
        {F.sector, sizeof F.sector, "SECTOR"},
        {F.world, sizeof F.world, "WORLD"},
        {F.engine, sizeof F.engine, "ENGINE"},
        {F.params, sizeof F.params, "PARAMS"},
        {F.poolA, sizeof F.poolA, "POOLA"},
        {F.poolB, sizeof F.poolB, "POOLB"},
        {F.vertsA, sizeof F.vertsA, "VERTSA"},
        {F.vertsB, sizeof F.vertsB, "VERTSB"},
        {reinterpret_cast<const unsigned char*>(F.indices),
         sizeof F.indices, "INDICES"},
        {F.matrix, sizeof F.matrix, "MATRIX"},
        {F.image, sizeof F.image, "IMAGE"},
        {F.raster, sizeof F.raster, "RASTER"},
        {F.dataSlot, sizeof F.dataSlot, "DATA"},
    };
    for (const Range& r : ranges) {
        if (q < r.base || q >= r.base + r.n) continue;
        size_t sub = q - r.base;
        std::string t = r.name;
        if (sub) {
            char buf[32];
            std::snprintf(buf, sizeof buf, "+0x%zx", sub);
            t += buf;
        }
        return t;
    }
    return "BADPTR";
}

// ------------------------------------------------------- preset sink
struct Queue {
    std::vector<long long> v;
    size_t i = 0;
    bool armed = false;
    void set(std::vector<long long> vals) {
        v = vals;
        i = 0;
        armed = true;
    }
    long long next(long long def, std::string& mark) {
        if (!armed) return def;
        if (i >= v.size()) { mark = ":EMPTY"; return def; }
        return v[i++];
    }
};
struct Preset {
    Queue visibilityRet;
    Queue sectorRetPick;  // 0=null, 1=SECTOR, 2=WORLD
    Queue createPipe;
    Queue rwError;
    Queue imagePick;      // 0=null, 1=IMAGE
    Queue rasterPick;     // 0=null, 1=RASTER
    int32_t fmtW = 128, fmtH = 64, fmtDepth = 32, fmtFlags = 0x123;
};
Preset g_pre;
void resetRun() {
    g_out.clear();
    g_pre = Preset{};
}
long long qnext(Queue& q, long long def, std::string& mark) {
    return q.next(def, mark);
}

// ---------------------------------------------------------- perekam
int32_t rec_VisibilityCB(void* clump) {
    std::string mark;
    long long ret = qnext(g_pre.visibilityRet, 0, mark);
    out("visibilityCB(" + tagPtr(clump) + ")->" + num(ret) + mark);
    return (int32_t)ret;
}
void* rec_SectorCB(void* sector) {
    std::string mark;
    long long pick = qnext(g_pre.sectorRetPick, 0, mark);
    Fixture& F = g_fix[g_side];
    void* ret = pick == 1 ? (void*)F.sector
                          : (pick == 2 ? (void*)F.world : nullptr);
    out("renderCallBack(" + tagPtr(sector) + ")->" + tagPtr(ret) +
        mark);
    return ret;
}
void* rec_DecoyCB(void* p) {
    out("DECOY(" + tagPtr(p) + ")");
    return nullptr;
}
int32_t rec_CreatePipe() {
    std::string mark;
    long long ret = qnext(g_pre.createPipe, 0, mark);
    out("CCustomCarEnvMapPipeline::CreatePipe()->" + num(ret) +
        mark);
    return (int32_t)ret;
}
void rec_CustomCarSetup(void* atomic) {
    out("CCarFXRenderer::CustomCarPipeAtomicSetup(" +
        tagPtr(atomic) + ")");
}
void rec_GlMatrixMode(uint32_t mode) {
    out("emu_glMatrixMode(" + num(mode) + ")");
}
void rec_GlPushMatrix(float* m) {
    out("emu_glPushAndLoadMatrix(" + tagPtr(m) + ")");
}
void rec_GlPopMatrix() { out("emu_glPopMatrix()"); }
void rec_GlBegin(uint32_t mode) {
    out("emu_glBegin(" + num(mode) + ")");
}
void rec_GlEnd() { out("emu_glEnd()"); }
void rec_GlColor(const uint8_t* v) {
    out("emu_glColor4ubv(" + tagPtr(v) + "=" +
        (v ? num(v[0]) + "," + num(v[1]) + "," + num(v[2]) + "," +
                 num(v[3])
           : std::string("null")) +
        ")");
}
void rec_GlTexCoord(const float* v) {
    out("emu_glTexCoord2fv(" + tagPtr(v) + "=" +
        (v ? fbits(v[0]) + "," + fbits(v[1]) : std::string("null")) +
        ")");
}
void rec_GlVertex(const float* v) {
    out("emu_glVertex3fv(" + tagPtr(v) + "=" +
        (v ? fbits(v[0]) + "," + fbits(v[1]) + "," + fbits(v[2])
           : std::string("null")) +
        ")");
}
int32_t rec_RwError(int32_t code, ...) {
    std::string mark;
    long long ret = qnext(g_pre.rwError, 0, mark);
    out("_rwerror(" + num(code) + ")->" + num(ret) + mark);
    return (int32_t)ret;
}
void* rec_RwErrorSet(void* err) {
    out("RwErrorSet(plugin=" +
        (err ? num(rd<int32_t>(err, 0)) : std::string("null")) +
        ",code=" +
        (err ? num(rd<int32_t>(err, 4)) : std::string("null")) +
        ")");
    return err;
}
void* rec_ImageCreate(int32_t w, int32_t h, int32_t depth) {
    std::string mark;
    long long pick = qnext(g_pre.imagePick, 1, mark);
    Fixture& F = g_fix[g_side];
    void* ret = pick == 1 ? (void*)F.image : nullptr;
    out("RwImageCreate(" + num(w) + "," + num(h) + "," + num(depth) +
        ")->" + tagPtr(ret) + mark);
    if (ret) {
        wr<int32_t>(F.image, kImageWidth, w);
        wr<int32_t>(F.image, kImageHeight, h);
        wr<int32_t>(F.image, kImageDepth, depth);
    }
    return ret;
}
void* rec_ImageFindFormat(void* image, int32_t type, int32_t* w,
                          int32_t* h, int32_t* depth,
                          int32_t* flags) {
    out("RwImageFindRasterFormat(" + tagPtr(image) + "," +
        num(type) + ",stride=" +
        (image ? num(rd<int32_t>(image, kImageStride))
               : std::string("null")) +
        ",pixels=" +
        (image ? tagPtr(rd<void*>(image, kImagePixels))
               : std::string("null")) +
        ")");
    if (w) *w = g_pre.fmtW;
    if (h) *h = g_pre.fmtH;
    if (depth) *depth = g_pre.fmtDepth;
    if (flags) *flags = g_pre.fmtFlags;
    return image;
}
void* rec_ImageGamma(void* image) {
    out("RwImageGammaCorrect(" + tagPtr(image) + ")");
    return image;
}
void* rec_RasterCreate(int32_t w, int32_t h, int32_t depth,
                       int32_t flags) {
    std::string mark;
    long long pick = qnext(g_pre.rasterPick, 1, mark);
    void* ret = pick == 1 ? (void*)g_fix[g_side].raster : nullptr;
    out("RwRasterCreate(" + num(w) + "," + num(h) + "," +
        num(depth) + "," + num(flags) + ")->" + tagPtr(ret) + mark);
    return ret;
}
void* rec_RasterSetFromImage(void* raster, void* image) {
    out("RwRasterSetFromImage(" + tagPtr(raster) + "," +
        tagPtr(image) + ")");
    return raster;
}
int32_t rec_ImageDestroy(void* image) {
    out("RwImageDestroy(" + tagPtr(image) + ")");
    return 1;
}
int32_t rec_RasterDestroy(void* raster) {
    out("RwRasterDestroy(" + tagPtr(raster) + ")");
    return 1;
}
int32_t rec_ImageAllocPixels(void* image) {
    out("RwImageAllocatePixels(" + tagPtr(image) + ")");
    return 1;
}
void* rec_ImageCopy(void* dst, const void* src) {
    out("RwImageCopy(" + tagPtr(dst) + "," + tagPtr(src) + ")");
    return dst;
}
void* rec_ImageResample(void* dst, const void* src) {
    out("RwImageResample(" + tagPtr(dst) + "," + tagPtr(src) + ")");
    return dst;
}

void seedVerts(unsigned char* verts, float base, uint8_t colour) {
    for (int i = 0; i < 4; ++i) {
        unsigned char* v = verts + i * kVertexStride;
        wr<float>(v, 0, base + (float)i);
        wr<float>(v, 4, base + 10.0f + (float)i);
        wr<float>(v, 8, base + 20.0f + (float)i);
        v[kVertexColour] = (uint8_t)(colour + i);
        v[kVertexColour + 1] = (uint8_t)(colour + 40 + i);
        v[kVertexColour + 2] = (uint8_t)(colour + 80 + i);
        v[kVertexColour + 3] = 255;
        wr<float>(v, kVertexUv, 0.25f * (float)(i + 1));
        wr<float>(v, kVertexUv + 4, 0.5f * (float)(i + 1));
    }
}
void seedPool(unsigned char* pool, void* verts, uint16_t numElements,
              uint32_t flags, uint32_t primType) {
    wr<uint16_t>(pool, kPoolNumElements, numElements);
    wr<void*>(pool, kPoolElements, verts);
    wr<uint32_t>(pool, kPoolFlags, flags);
    wr<void*>(pool, kPoolLtm, nullptr);
    wr<uint32_t>(pool, kPoolPrimType, primType);
    wr<void*>(pool, kPoolIndices, nullptr);
    wr<uint32_t>(pool, kPoolNumIndices, 0);
}

void seedBase(int side) {
    g_side = side;
    Fixture& F = g_fix[side];
    std::memset(static_cast<void*>(&F), 0x5A, sizeof F);
    F.enginePtr = F.engine;
    wr<void*>(F.engine, kEngineWorld, F.world);
    wr<void*>(F.world, kWorldRenderCB - 8,
              reinterpret_cast<void*>(&rec_DecoyCB));
    wr<void*>(F.world, kWorldRenderCB,
              reinterpret_cast<void*>(&rec_SectorCB));
    wr<void*>(F.world, kWorldRenderCB + 8,
              reinterpret_cast<void*>(&rec_DecoyCB));
    F.clumpOffset = 0x40;
    wr<void*>(F.clump, 0x38,
              reinterpret_cast<void*>(&rec_DecoyCB));
    wr<void*>(F.clump, 0x40,
              reinterpret_cast<void*>(&rec_VisibilityCB));
    wr<void*>(F.clump, 0x48,
              reinterpret_cast<void*>(&rec_DecoyCB));
    F.effectOffset = 0x48;
    wr<void*>(F.atomic, kAtomicGeometry, F.geometry);
    wr<void*>(F.geometry, 0x48, F.plugin);
    wr<int32_t>(F.plugin, 0, 3);
    seedVerts(F.vertsA, 1.0f, 10);
    seedVerts(F.vertsB, 100.0f, 100);
    seedPool(F.poolA, F.vertsA, 3, 1, 3);
    seedPool(F.poolB, F.vertsB, 4, 0, 1);
    const uint16_t idx[8] = {2, 0, 1, 1, 2, 0, 3, 3};
    std::memcpy(F.indices, idx, sizeof idx);
    wr<uint32_t>(F.matrix, kMatrixFlags, 0);
    wr<void*>(F.params, 0, F.poolA);
    wr<void*>(F.dataSlot, 0, F.world);
}

uint64_t hashBytes(uint64_t h, const void* p, size_t n) {
    const unsigned char* q = static_cast<const unsigned char*>(p);
    for (size_t i = 0; i < n; ++i) {
        h ^= q[i];
        h *= 1099511628211ULL;
    }
    return h;
}
std::string stateStr(int side) {
    Fixture& F = g_fix[side];
    // Hash hanya region tanpa lane pointer (alamat fixture
    // beda antar sisi); lane cpPixels image dilewati.
    uint64_t h = 1469598103934665603ULL;
    h = hashBytes(h, F.plugin, sizeof F.plugin);
    h = hashBytes(h, F.sector, sizeof F.sector);
    h = hashBytes(h, F.vertsA, sizeof F.vertsA);
    h = hashBytes(h, F.vertsB, sizeof F.vertsB);
    h = hashBytes(h, F.indices, sizeof F.indices);
    h = hashBytes(h, F.matrix, sizeof F.matrix);
    h = hashBytes(h, F.image, kImagePixels);
    h = hashBytes(h, F.raster, sizeof F.raster);
    char hbuf[32];
    std::snprintf(hbuf, sizeof hbuf, "0x%016llX",
                  (unsigned long long)h);
    return "state(clumpOffset=" + num(F.clumpOffset) +
           ",effectOffset=" + num(F.effectOffset) +
           ",data=" + tagPtr(rd<void*>(F.dataSlot, 0)) +
           ",pluginCount=" + num(rd<int32_t>(F.plugin, 0)) +
           ",image=" + num(rd<int32_t>(F.image, kImageWidth)) +
           "x" + num(rd<int32_t>(F.image, kImageHeight)) + "x" +
           num(rd<int32_t>(F.image, kImageDepth)) +
           ",stride=" + num(rd<int32_t>(F.image, kImageStride)) +
           ",hash=" + hbuf + ")";
}

// ------------------------------------------------------- GOT perekam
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

constexpr uint32_t kM_imm = 1u << 0;
constexpr uint32_t kM_clump = 1u << 1;
constexpr uint32_t kM_sector = 1u << 2;
constexpr uint32_t kM_carfx = 1u << 3;
constexpr uint32_t kM_force = 1u << 4;
constexpr uint32_t kM_camera = 1u << 5;
constexpr uint32_t kM_nodeinit = 1u << 6;
constexpr uint32_t kM_effect = 1u << 7;
constexpr uint32_t kM_submit = kM_imm | kM_nodeinit;

struct Sink {
    const char* name;
    void* fn;
    uint32_t mask;
    bool optional;
};
const Sink kSinks[] = {
    {"_Z16emu_glMatrixModej",
     reinterpret_cast<void*>(&rec_GlMatrixMode), kM_submit, false},
    {"_Z23emu_glPushAndLoadMatrixPf",
     reinterpret_cast<void*>(&rec_GlPushMatrix), kM_submit, false},
    {"_Z15emu_glPopMatrixv",
     reinterpret_cast<void*>(&rec_GlPopMatrix), kM_submit, false},
    {"_Z11emu_glBeginj",
     reinterpret_cast<void*>(&rec_GlBegin), kM_submit, false},
    {"_Z9emu_glEndv",
     reinterpret_cast<void*>(&rec_GlEnd), kM_submit, false},
    {"_Z15emu_glColor4ubvPKh",
     reinterpret_cast<void*>(&rec_GlColor), kM_submit, false},
    {"_Z17emu_glTexCoord2fvPKf",
     reinterpret_cast<void*>(&rec_GlTexCoord), kM_submit, false},
    {"_Z15emu_glVertex3fvPKf",
     reinterpret_cast<void*>(&rec_GlVertex), kM_submit, false},
    {"_Z8_rwerroriz",
     reinterpret_cast<void*>(&rec_RwError), kM_submit, false},
    {"_Z10RwErrorSetP7RwError",
     reinterpret_cast<void*>(&rec_RwErrorSet), kM_submit, false},
    {"_ZN24CCustomCarEnvMapPipeline10CreatePipeEv",
     reinterpret_cast<void*>(&rec_CreatePipe), kM_carfx, false},
    {"_ZN14CCarFXRenderer24CustomCarPipeAtomicSetupEP8RpAtomic",
     reinterpret_cast<void*>(&rec_CustomCarSetup), kM_force, false},
    {"_Z13RwImageCreateiii",
     reinterpret_cast<void*>(&rec_ImageCreate), kM_camera, false},
    {"_Z23RwImageFindRasterFormatP7RwImageiPiS1_S1_S1_",
     reinterpret_cast<void*>(&rec_ImageFindFormat), kM_camera,
     false},
    {"_Z19RwImageGammaCorrectP7RwImage",
     reinterpret_cast<void*>(&rec_ImageGamma), kM_camera, false},
    {"_Z14RwRasterCreateiiii",
     reinterpret_cast<void*>(&rec_RasterCreate), kM_camera, false},
    {"_Z20RwRasterSetFromImageP8RwRasterP7RwImage",
     reinterpret_cast<void*>(&rec_RasterSetFromImage), kM_camera,
     false},
    {"_Z14RwImageDestroyP7RwImage",
     reinterpret_cast<void*>(&rec_ImageDestroy), kM_camera, false},
    {"_Z15RwRasterDestroyP8RwRaster",
     reinterpret_cast<void*>(&rec_RasterDestroy), kM_camera, false},
    {"_Z21RwImageAllocatePixelsP7RwImage",
     reinterpret_cast<void*>(&rec_ImageAllocPixels), kM_camera,
     true},
    {"_Z11RwImageCopyP7RwImagePKS_",
     reinterpret_cast<void*>(&rec_ImageCopy), kM_camera, true},
    {"_Z15RwImageResampleP7RwImagePKS_",
     reinterpret_cast<void*>(&rec_ImageResample), kM_camera, true},
};

struct DataSlot {
    const char* name;
    void* value[2];
    uint32_t mask;
};
const DataSlot kData[] = {
    {"RwEngineInstance", {&g_fix[0].enginePtr, &g_fix[1].enginePtr},
     kM_sector},
    {"_ZN18CVisibilityPlugins20ms_clumpPluginOffsetE",
     {&g_fix[0].clumpOffset, &g_fix[1].clumpOffset}, kM_clump},
    {"g2dEffectPluginOffset",
     {&g_fix[0].effectOffset, &g_fix[1].effectOffset}, kM_effect},
};

using NodeFn = int32_t (*)(void*, const void*);
using NodeInitFn = int32_t (*)(void*);
using ClumpVisFn = int32_t (*)(void*);
using SectorFn = void* (*)(void*);
using BoolFn = bool (*)();
using AtomicCbFn = void* (*)(void*, void*);
using VoidFn = void (*)();
struct Fns {
    NodeFn imm[2];
    ClumpVisFn clumpVis[2];
    SectorFn sector[2];
    BoolFn carfx[2];
    AtomicCbFn force[2];
    VoidFn cameraClose[2];
    NodeInitFn nodeInit[2];
    AtomicCbFn effect[2];
    // Probe/seeder tetangga, tidak diklaim:
    NodeFn submit[2];
    VoidFn cameraOpen[2];
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_ZL21openGLImmInstanceNodeP14RxPipelineNodePK19RxPipelineNodeParam",
                f.imm[0], f.imm[1]) ||
        !c.pair("_ZN18CVisibilityPlugins14IsClumpVisibleEP7RpClump",
                f.clumpVis[0], f.clumpVis[1]) ||
        !c.pair("_Z19RpWorldSectorRenderP13RpWorldSector",
                f.sector[0], f.sector[1]) ||
        !c.pair("_ZN14CCarFXRenderer10InitialiseEv", f.carfx[0],
                f.carfx[1]) ||
        !c.pair("_ZL26ForceVehiclePipeOnAtomicCBP8RpAtomicPv",
                f.force[0], f.force[1]) ||
        !c.pair("_Z17_rwCameraValClosev", f.cameraClose[0],
                f.cameraClose[1]) ||
        !c.pair("_ZL27openGLSubmitNoLightNodeInitP16RxNodeDefinition",
                f.nodeInit[0], f.nodeInit[1]) ||
        !c.pair("_Z25Get2DEffectAtomicCallbackP8RpAtomicPv",
                f.effect[0], f.effect[1]))
        return false;
    // Probe/seeder hanya di-pair case yang memakainya.
    if ((want & kM_submit) &&
        !c.pair("_ZL23openGLSubmitNoLightNodeP14RxPipelineNodePK19RxPipelineNodeParam",
                f.submit[0], f.submit[1]))
        return false;
    if ((want & kM_camera) &&
        !c.pair("_Z16_rwCameraValOpenv", f.cameraOpen[0],
                f.cameraOpen[1]))
        return false;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = reinterpret_cast<void*>(f.sector[side]);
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
            if (side)
                patchSlots(side, std::string("rev_") + sink.name,
                           sink.fn, found);
            patchSlots(side, sink.name, sink.fn, found);
            if (!sink.optional) {
                c.check(found,
                        (std::string("w66 slot GOT ") +
                         (side ? "rev " : "orig ") + sink.name)
                            .c_str());
                if (!found) ok = false;
            }
        }
        for (const DataSlot& d : kData) {
            if (!(d.mask & want)) continue;
            bool found = false;
            if (side)
                patchSlots(side, std::string("rev_") + d.name,
                           d.value[side], found);
            patchSlots(side, d.name, d.value[side], found);
            c.check(found,
                    (std::string("w66 slot GOT data ") +
                     (side ? "rev " : "orig ") + d.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w66 GOT patch sink+global rw-plugin");
    return ok;
}

template <typename F>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const std::vector<std::string>& absent, const char* what,
            F&& fn) {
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

} // namespace wave66

// ------------------------------------------------------------- cases
DT_TEST(wave66, w66_imm_instance,
        "_ZL21openGLImmInstanceNodeP14RxPipelineNodePK19RxPipelineNodeParam") {
    using namespace wave66;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_imm)) return;
    // Simpan poolA, probe submit dengan params poolB: vertex
    // poolA (trilist 3, texcoord) yang keluar.
    script(c,
           {"imm->1", "submit->1",
            "emu_glVertex3fv(VERTSA=" + fbits(1.0f),
            "emu_glTexCoord2fv(VERTSA+0x1c=" + fbits(0.25f),
            "emu_glColor4ubv(VERTSA+0x18=10,50,90,255)"},
           {"VERTSB", "emu_glPushAndLoadMatrix"},
           "w66 imm simpan poolA probe poolB",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.params, 0, F.poolA);
               out("imm->" + num(f.imm[side](nullptr, F.params)));
               wr<void*>(F.params, 0, F.poolB);
               out("submit->" +
                   num(f.submit[side](F.clump, F.params)));
               out(stateStr(side));
           });
    // Simpan poolB (linelist 4 vertex = 2 pasangan, tanpa
    // texcoord), self fixture diabaikan.
    script(c,
           {"imm->1", "emu_glVertex3fv(VERTSB=" + fbits(100.0f),
            "emu_glVertex3fv(VERTSB+0x6c=" + fbits(103.0f)},
           {"VERTSA", "emu_glTexCoord2fv"},
           "w66 imm simpan poolB linelist",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.params, 0, F.poolB);
               out("imm->" + num(f.imm[side](F.clump, F.params)));
               out("submit->" + num(f.submit[side](nullptr, nullptr)));
               out(stateStr(side));
           });
    // Pool indexed trilist: urutan indeks 2,0,1,1,2,0.
    script(c,
           {"emu_glVertex3fv(VERTSA+0x48=" + fbits(3.0f),
            "emu_glVertex3fv(VERTSA=" + fbits(1.0f)},
           {"emu_glTexCoord2fv"},
           "w66 imm pool indexed",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint32_t>(F.poolA, kPoolFlags, 0);
               wr<void*>(F.poolA, kPoolIndices, F.indices);
               wr<uint32_t>(F.poolA, kPoolNumIndices, 6);
               wr<void*>(F.params, 0, F.poolA);
               out("imm->" + num(f.imm[side](nullptr, F.params)));
               out("submit->" + num(f.submit[side](nullptr, nullptr)));
               out(stateStr(side));
           });
    // ltm identity-flag: tanpa push/pop; ltm biasa: push+pop.
    script(c, {"imm->1", "emu_glEnd()"},
           {"emu_glPushAndLoadMatrix", "emu_glPopMatrix"},
           "w66 imm ltm identity",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint32_t>(F.matrix, kMatrixFlags, 0x20000);
               wr<void*>(F.poolA, kPoolLtm, F.matrix);
               wr<void*>(F.params, 0, F.poolA);
               out("imm->" + num(f.imm[side](nullptr, F.params)));
               out("submit->" + num(f.submit[side](nullptr, nullptr)));
               out(stateStr(side));
           });
    script(c,
           {"emu_glPushAndLoadMatrix(MATRIX)", "emu_glPopMatrix()"},
           {},
           "w66 imm ltm push pop",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.poolA, kPoolLtm, F.matrix);
               wr<void*>(F.params, 0, F.poolA);
               out("imm->" + num(f.imm[side](nullptr, F.params)));
               out("submit->" + num(f.submit[side](nullptr, nullptr)));
               out(stateStr(side));
           });
}

DT_TEST(wave66, w66_clump_visible,
        "_ZN18CVisibilityPlugins14IsClumpVisibleEP7RpClump") {
    using namespace wave66;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_clump)) return;
    auto run = [&](auto&& tweak) {
        return [&, tweak](int side) {
            tweak(side);
            out("visible->" + num(f.clumpVis[side](g_fix[side].clump)));
            out(stateStr(side));
        };
    };
    script(c, {"visibilityCB(CLUMP)->1", "visible->1"}, {"DECOY"},
           "w66 clump offset40 ret1",
           run([](int) { g_pre.visibilityRet.set({1}); }));
    script(c, {"visibilityCB(CLUMP)->0", "visible->0"}, {"DECOY"},
           "w66 clump offset40 ret0",
           run([](int) { g_pre.visibilityRet.set({0}); }));
    script(c, {"visibilityCB(CLUMP)->7", "visible->7"}, {"DECOY"},
           "w66 clump offset0 ret7",
           run([](int side) {
               Fixture& F = g_fix[side];
               F.clumpOffset = 0;
               wr<void*>(F.clump, 0,
                         reinterpret_cast<void*>(&rec_VisibilityCB));
               g_pre.visibilityRet.set({7});
           }));
    script(c, {"visibilityCB(CLUMP)->1", "visible->1"}, {"DECOY"},
           "w66 clump offset80",
           run([](int side) {
               Fixture& F = g_fix[side];
               F.clumpOffset = 0x80;
               wr<void*>(F.clump, 0x80,
                         reinterpret_cast<void*>(&rec_VisibilityCB));
               g_pre.visibilityRet.set({1});
           }));
}

DT_TEST(wave66, w66_sector_render,
        "_Z19RpWorldSectorRenderP13RpWorldSector") {
    using namespace wave66;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_sector)) return;
    auto run = [&](long long pick) {
        return [&, pick](int side) {
            g_pre.sectorRetPick.set({pick});
            out("sector->" +
                tagPtr(f.sector[side](g_fix[side].sector)));
            out(stateStr(side));
        };
    };
    script(c, {"renderCallBack(SECTOR)->SECTOR", "sector->SECTOR"},
           {"DECOY"}, "w66 sector ret sector", run(1));
    script(c, {"renderCallBack(SECTOR)->null", "sector->null"},
           {"DECOY"}, "w66 sector ret null", run(0));
    script(c, {"renderCallBack(SECTOR)->WORLD", "sector->WORLD"},
           {"DECOY"}, "w66 sector ret world", run(2));
}

DT_TEST(wave66, w66_carfx_init,
        "_ZN14CCarFXRenderer10InitialiseEv") {
    using namespace wave66;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_carfx)) return;
    auto run = [&](long long preset) {
        return [&, preset](int side) {
            g_pre.createPipe.set({preset});
            out("init->" + num(f.carfx[side]() ? 1 : 0));
            out(stateStr(side));
        };
    };
    script(c, {"CreatePipe()->0", "init->0"}, {},
           "w66 carfx pipe0 false", run(0));
    script(c, {"CreatePipe()->1", "init->1"}, {},
           "w66 carfx pipe1 true", run(1));
    script(c, {"CreatePipe()->2", "init->1"}, {},
           "w66 carfx pipe2 true", run(2));
    script(c, {"CreatePipe()->-1", "init->1"}, {},
           "w66 carfx pipe-1 true", run(-1));
}

DT_TEST(wave66, w66_force_vehicle,
        "_ZL26ForceVehiclePipeOnAtomicCBP8RpAtomicPv") {
    using namespace wave66;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_force)) return;
    script(c,
           {"CustomCarPipeAtomicSetup(ATOMIC)", "force->ATOMIC"}, {},
           "w66 force atomic data null",
           [&](int side) {
               out("force->" + tagPtr(f.force[side](
                                     g_fix[side].atomic, nullptr)));
               out(stateStr(side));
           });
    script(c,
           {"CustomCarPipeAtomicSetup(ATOMIC)", "force->ATOMIC"}, {},
           "w66 force atomic data fixture",
           [&](int side) {
               out("force->" +
                   tagPtr(f.force[side](g_fix[side].atomic,
                                        g_fix[side].dataSlot)));
               out(stateStr(side));
           });
    script(c,
           {"CustomCarPipeAtomicSetup(null)", "force->null"}, {},
           "w66 force atomic null",
           [&](int side) {
               out("force->" + tagPtr(f.force[side](
                                     nullptr, g_fix[side].dataSlot)));
               out(stateStr(side));
           });
}

DT_TEST(wave66, w66_camera_close, "_Z17_rwCameraValClosev") {
    using namespace wave66;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_camera)) return;
    // Urutan state LogoRaster: null -> open -> close -> close.
    script(c,
           {"close-null", "RwImageCreate(128,64,32)->IMAGE",
            "RwImageFindRasterFormat(IMAGE,4,stride=512,pixels=BADPTR)",
            "RwImageGammaCorrect(IMAGE)",
            "RwRasterCreate(128,64,32,291)->RASTER",
            "RwRasterSetFromImage(RASTER,IMAGE)",
            "RwImageDestroy(IMAGE)", "RwRasterDestroy(RASTER)",
            "close-again"},
           {"RwImageAllocatePixels", "RwImageResample"},
           "w66 camera close open close close",
           [&](int side) {
               f.cameraClose[side]();
               out("close-null");
               g_pre.imagePick.set({1});
               g_pre.rasterPick.set({1});
               f.cameraOpen[side]();
               out("opened");
               f.cameraClose[side]();
               out("closed");
               f.cameraClose[side]();
               out("close-again");
               out(stateStr(side));
           });
    // RasterCreate null: tanpa SetFromImage, Close senyap;
    // lalu open normal + close menghancurkan sekali.
    script(c,
           {"RwRasterCreate(128,64,32,291)->null", "close-nullraster",
            "RwRasterDestroy(RASTER)"},
           {"RwRasterSetFromImage(RASTER,IMAGE)\nclose-nullraster"},
           "w66 camera raster null lalu normal",
           [&](int side) {
               g_pre.imagePick.set({1});
               g_pre.rasterPick.set({0});
               f.cameraOpen[side]();
               out("opened-null");
               f.cameraClose[side]();
               out("close-nullraster");
               g_pre.imagePick.set({1});
               g_pre.rasterPick.set({1});
               f.cameraOpen[side]();
               out("opened");
               f.cameraClose[side]();
               out("closed");
               out(stateStr(side));
           });
    // Open kedua saat sudah terbuka: senyap total.
    script(c, {"opened", "open-again", "RwRasterDestroy(RASTER)"},
           {},
           "w66 camera open dua kali",
           [&](int side) {
               g_pre.imagePick.set({1});
               g_pre.rasterPick.set({1});
               f.cameraOpen[side]();
               out("opened");
               f.cameraOpen[side]();
               out("open-again");
               f.cameraClose[side]();
               out("closed");
               out(stateStr(side));
           });
}

DT_TEST(wave66, w66_node_init,
        "_ZL27openGLSubmitNoLightNodeInitP16RxNodeDefinition") {
    using namespace wave66;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_nodeinit)) return;
    // Init lalu probe tabel primType 0..6 lewat submit
    // (pool tanpa vertex; 0/6 jalur error).
    script(c,
           {"init->1", "emu_glBegin(0)", "emu_glBegin(1)",
            "emu_glBegin(3)", "emu_glBegin(4)", "emu_glBegin(5)",
            "emu_glBegin(6)", "_rwerror(37)->4660",
            "RwErrorSet(plugin=0,code=4660)"},
           {"emu_glVertex3fv"},
           "w66 nodeinit tabel 0..6",
           [&](int side) {
               Fixture& F = g_fix[side];
               out("init->" + num(f.nodeInit[side](nullptr)));
               seedPool(F.poolA, F.vertsA, 0, 0, 0);
               wr<void*>(F.params, 0, F.poolA);
               out("imm->" + num(f.imm[side](nullptr, F.params)));
               g_pre.rwError.set({4660, 4660});
               for (uint32_t p = 0; p <= 6; ++p) {
                   wr<uint32_t>(F.poolA, kPoolPrimType, p);
                   out("prim=" + num(p) + " submit->" +
                       num(f.submit[side](nullptr, nullptr)));
               }
               out(stateStr(side));
           });
    // Init ulang dengan nodeDef fixture: tabel sama.
    script(c, {"init->1", "emu_glBegin(4)"}, {"_rwerror"},
           "w66 nodeinit ulang prim3",
           [&](int side) {
               Fixture& F = g_fix[side];
               out("init->" + num(f.nodeInit[side](F.dataSlot)));
               seedPool(F.poolA, F.vertsA, 0, 0, 3);
               wr<void*>(F.params, 0, F.poolA);
               out("imm->" + num(f.imm[side](nullptr, F.params)));
               out("submit->" + num(f.submit[side](nullptr, nullptr)));
               out(stateStr(side));
           });
}

DT_TEST(wave66, w66_2deffect_cb,
        "_Z25Get2DEffectAtomicCallbackP8RpAtomicPv") {
    using namespace wave66;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_effect)) return;
    auto run = [&](auto&& tweak) {
        return [&, tweak](int side) {
            tweak(side);
            Fixture& F = g_fix[side];
            void* ret = f.effect[side](F.atomic, F.dataSlot);
            out("cb->" + tagPtr(ret));
            out(stateStr(side));
        };
    };
    script(c, {"cb->null", "data=ATOMIC", "pluginCount=3"}, {},
           "w66 2deffect count3 match", run([](int) {}));
    script(c, {"cb->ATOMIC", "data=WORLD"}, {},
           "w66 2deffect plugin null",
           run([](int side) {
               wr<void*>(g_fix[side].geometry, 0x48, nullptr);
           }));
    script(c, {"cb->ATOMIC", "data=WORLD", "pluginCount=0"}, {},
           "w66 2deffect count0",
           run([](int side) {
               wr<int32_t>(g_fix[side].plugin, 0, 0);
           }));
    script(c, {"cb->null", "data=ATOMIC", "pluginCount=-1"}, {},
           "w66 2deffect count-1 match",
           run([](int side) {
               wr<int32_t>(g_fix[side].plugin, 0, -1);
           }));
    script(c, {"cb->null", "data=ATOMIC"}, {},
           "w66 2deffect offset0",
           run([](int side) {
               Fixture& F = g_fix[side];
               F.effectOffset = 0;
               wr<void*>(F.geometry, 0, F.plugin);
           }));
}
