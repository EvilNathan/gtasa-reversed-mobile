// Differential A/B wave 74: upgrade parsial gelombang 44 --
// cluster sisa kecil lintas slice termurah berikutnya
// (8 simbol, 2604 byte: CLines::ImmediateLine2D,
// CPlaceName::Process,
// CWeather::SetWeatherToAppropriateTypeNow, RenderAddTri,
// ApplyPanelDamageToCar,
// CCustomCarEnvMapPipeline::DestroyPipe,
// RtTileDefaultArchive, CPlaneTrail::Render).
// HEAD 56b81c9 (wave73), verified 12.636/18.265.
//
// Asal parsial: proposals/worldaudio/05-world-markers-fx.md
// ImmediateLine2D F1/Im2D (vertex saja, urutan render-state
// tak teramati), coremath/g08-cwanted.md CPlaceName::Process
// (butuh ped/zona/HUD asli), worldaudio/
// 04-world-shadows-weather.md SetWeatherToAppropriateTypeNow
// + CPlaneTrail::Render (statics/player-coors/TempVertex-
// Buffer bersama), library2/10-fx-sisa.md RenderAddTri
// (non-flush saja, flush GL dikecualikan), renderware/
// pipes-custom.md DestroyPipe B (subset pool/pipe null),
// skin-hanim-tools.md RtTileDefaultArchive P (struct arsip
// sintetis, stream tulis belum), ApplyPanelDamageToCar
// belum terklasifikasi proposal (notifikasi panel kendaraan
// asli). Semua alasan itu gugur dengan perekam GOT pola
// wave37-73: 17 sink wajib diganti perekam preset/queue
// lewat slot GOT di kedua DSO (kandidat nama mangled ledger
// + awalan "rev_" untuk sisi rev; semua slot yang ditemukan
// dipatch) dan 26 global data dialihkan lewat slot GOT-nya
// ke storage fabrikasi per sisi (LinesVertexBuffer, Players,
// PlayerInFocus, currArea, Old/New/ForcedWeatherType,
// WeatherRegion, 5 WeatherTypesList*, g_pRaster/g_pMatrix/
// g_pVertex3d/g_rwFlags/g_numTris/g_numVertices,
// TempVertexBuffer, ObjPipeline + 3 pool env-map,
// TrailIndices, CTimer::m_snTimeInMilliseconds). Setup per
// case hanya mematch sink/global mask case itu, jadi slot
// yang hilang hanya menggagalkan case terkait. Klaim tetap
// hanya simbol yang dipanggil literal pada cabang pembentuk
// badannya; UpdateWeatherRegion/FindWeatherTypesList yang
// di-inline orig dan dipanggil rev TIDAK dipatch/direkam:
// badan rev-nya deterministik dari pos preset + WeatherRegion
// fabrikasi, jadi region/type teramati adalah bukti kedua
// sisi. PoolDestroy DestroyPipe juga inline di kedua sisi,
// dibuktikan lewat log operator delete[]/delete + state
// pool. memset RtTileDefaultArchive tidak dipatch: libc
// yang sama, hasil nol teramati di buffer fabrikasi. Tidak
// ada kamera/ped/zona/cuaca/GL/kendaraan/pool/stream/trail
// hidup: semua yang disentuh badan adalah log perekam +
// storage fabrikasi (vertex garis stride 0x1C x/y+0x00
// colour+0x10, Players stride 0x1D8 pPed+0x00, ped flag
// kendaraan +0x585/matrix+0x18/translate+0x08/vehicle
// +0x708, matrix t+0x30, place pNavZone+0x00/Timer+0x08,
// zone TextLabel+0x08, vertex tri/trail stride 0x24
// pos+0x00/colour+0x18/u+0x1C/v+0x20, panel word car
// +0x76C, pool objects+0x00/flags+0x08/size+0x10/owns
// +0x18, archive aspectCrop+0x00/stream+0x10/width+0x18/
// tileWidth+0x20/tileHeight+0x24/tilesX+0x28/bufferSize
// +0x30/aspectWidth+0x34/aspectHeight+0x38/buffer+0x40,
// image stride+0x10/cpPixels+0x18, trail points+0x00
// stride 12/times+0xC0). Semantik perekam yang memutasi
// dinyatakan eksplisit: GetPositionRelativeToOutsideWorld
// menambah offset preset ke pos, FindSmallestZoneForPosition
// mengembalikan zona fabrikasi preset (atau null),
// GetTranslatedName mengembalikan nama fabrikasi per zona,
// FindPlayerCoors mengembalikan pos preset, RwIm3DTransform
// mengembalikan buffer/null preset, SetPanelDamage/
// SetBumperDamage boleh menulis ulang panel word (membuktikan
// word dimuat ulang tiap panel), RwStreamWrite mencatat isi
// buffer sebelum memset badan; perekam lain hanya mencatat.
// Perilaku di seberang sink (render-state/GL sungguhan,
// zona/HUD sungguhan, cuaca pemain, kerusakan panel, pool/
// pipeline, isi stream) bukan badan fungsi-fungsi ini dan
// tidak diklaim; model-check hadir+absen per skrip
// memastikan kedua sisi yang sama-sama no-op/gagal seeding
// tidak lulus diam-diam.
//
// Ditolak: seluruh daftar hindari wave39-73 tetap
// (CCheat, NVEvent, RwIm2D/CFont sebagai keluarga renderer
// hidup -- ImmediateLine2D di sini hanya badan CLines-nya
// dengan kedua sink Im2D/render-state direkam, jpeg,
// deflate, png_image, mpg123, OpenAL/OAL, NvAPK, RQ,
// CdStream/CStreaming, Emu/Impl/ES2Shader, InteriorShop/
// BreakObject/clouds/fluff, Rs*/skeleton, baintogl,
// RQES2, CGlass/C3dMarkers/CMirrors, im3dpipe, callback
// traversal, CustomBuilding, RwRenderState sebagai badan,
// OpenGLLights, CShadowCamera/RealTimeShadow/specialfx,
// TextureDatabase, PlantMgr/PostEffects/WaterLevel, Grass,
// CarPlate, CFileLoader, CAEAudioHardware, p2core,
// ProcObjects, MP3Bank, AEStream, ColStore/IplStore,
// Shopping, D0, CRope, CCollision, CAEPedSpeech, Interior,
// CPlayerInfo, Fire/Projectile/Coronas, Events/Main/Entity/
// Renderer/World, HandObject/PedModelInfo/ClumpLoad/
// Roadsign/MobileMenu, nested Init, loader Init_overlay,
// sisa besar CObject/CCarCtrl/CCamera/CCam/ModelInfo/
// Models/Vehicle/Audio/Radio, LoadPathSplines, CWeapon/
// CShadows/CPhysical mahal, CopyObjectsCB, gate/skeleton
// kecil yang sudah ditolak wave61-73 di header file-file
// itu). Pembanding termurah dinilai ulang dari ledger:
// sesudah wave73 tidak ada class >=8 sisa di luar daftar
// hindari, jadi cluster lintas slice 8 simbol terkecil yang
// jujur adalah cluster ini 8/2604
// (312+312+320+328+328+332+336+336). Yang setara/lebih
// kecil di antara anggotanya ditolak satu-satu:
// CAEStaticChannel/OAL + CTaskComplexPlayHandSignalAnim
// dtor D1/D2 alias satu alamat (vtable/base-dtor statik
// tanpa slot GOT untuk dialihkan) 308, openglMatFXDual-
// RenderMP callback GL/alc_init/alc_deinit OAL/
// pluginSpecMatStreamReadCB TextureDatabase tier C 312,
// CCarCtrl/CMirrors 316, load_file nv_libs (NvFOpen/AAsset
// hidup di seberang sink, keluarga nv)/CStreaming/CCarCtrl/
// CWorld/CShadowCamera 320, ES2Shader/alcCaptureCloseDevice
// OAL/CStreaming/CAEPedAudioEntity Audio/Main
// DoRWStuffStartOfFrame_Horizon/CWeapon 324,
// RxRenderStateVectorLoadDriverState RwRenderState/
// png_image_write_to_file/NVThreadSpawnProc/CShadowCamera
// 328, RQ_Command/CTempColModels::Shutdown ColStore/CWorld
// 332, CEventGunAimedAt Events/CAEAudioHardware/jpeg
// sep_upsample/CGlass 336. Berikutnya sesudah cluster ini:
// RtCharsetBufferFlush 340, CPed::DeadPedMakesTyresBloody
// 344, CAESound::SetPosition 360 (sesudah yang ditolak
// 340-356: callback GL lighting/CCheat/PostEffects, CCarCtrl/
// VehicleModelInfo/CRenderer/CMirrors, CAEPedSpeech/CWorld/
// CWeapon, OALBuffer/CStreaming/CFileLoader).
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis:
// sisa belum-terklaim 1.657 baris / 1.633 nama unik,
// klaim qualified hanya menutup baris alamatnya; sesudah
// file ini 1.649 baris / 1.625 nama), dipanggil literal
// di body case-nya pada cabang pembentuk badannya:
//   w74_lines2d      CLines::ImmediateLine2D 0x6D2C48
//   w74_place_proc   CPlaceName::Process 0x504A40
//   w74_weather_now  CWeather::
//                    SetWeatherToAppropriateTypeNow 0x6F2510
//   w74_render_tri   RenderAddTri 0x436CD8
//   w74_panel_damage ApplyPanelDamageToCar 0x5391AC
//   w74_destroy_pipe CCustomCarEnvMapPipeline::
//                    DestroyPipe 0x38DA78
//   w74_tile_archive RtTileDefaultArchive 0x2B7FFC
//   w74_plane_render CPlaneTrail::Render 0x6CA5E4
//
// Cakupan cabang:
// - ImmediateLine2D: state 8=1,6=0,12=1,10=5,11=6,9=2,1=0
//   berurutan, vertex x/y float + byte warna kedua ujung
//   (z/rhw/s/t basi utuh terbukti di log sink), RenderLine
//   (buffer,2,0,1), restore asimetris 12=0,6=1,8=1 saja.
// - CPlaceName::Process: pos ped (translate/matrix,
//   kendaraan bila flag) + offset outside-world diteruskan
//   ke FindSmallestZoneForPosition(pos,0); zona null ->
//   pNavZone null, Timer 250 (bukan 0), SetZoneName(null,0)
//   tanpa GetTranslatedName; zona sama/label sama di luar/
//   zona beda di dalam (currArea!=0) -> keep, Timer turun
//   jenuh di 0, nama dari pNavZone lama; zona+label beda
//   di luar -> pNavZone=zona baru, Timer 250, nama zona
//   baru; PlayerInFocus memilih slot Players kedua.
// - SetWeatherToAppropriateTypeNow: FindPlayerCoors(-1),
//   region Vegas/Desert/SF/LA/default + batas x=1000 bukan
//   Vegas/Desert, Forced=-1, Old=New=byte pertama daftar
//   region itu (daftar fabrikasi beda per region).
// - RenderAddTri: 3 vertex pos+warna truncasi uint8, UV
//   hanya bila g_pRaster, ptr maju 3 vertex, counter +3/+1;
//   flush oldTris>4093 atau oldVertices>=2042 ->
//   Transform(buffer,(tris)*3,matrix,flags), primitif 3 +
//   End hanya bila transform non-null, counter/ptr reset
//   walau transform null; batas 4093/2041 tidak flush.
// - ApplyPanelDamageToCar: nibble panel 0..6 beda ditulis
//   sebelum notifikasi (word teramati di log sink),
//   SetPanelDamage 0/1/4, SetBumperDamage 5/6, panel 2/3
//   tanpa notifikasi, flag diteruskan, word sama/nibble
//   di atas panel 6 utuh tanpa sink, notifikasi yang
//   menulis ulang word memengaruhi panel berikutnya
//   (word dimuat ulang tiap panel).
// - DestroyPipe: pool owns+size>=1 delete[] objects lalu
//   flags (yang null dilewati) + pointer di-nol-kan, owns=0
//   tanpa delete[] tapi tetap di-nol-kan, size<1 array
//   tidak dibebaskan/dinolkan, delete pool selalu bila ada,
//   ObjPipeline non-null _rxPipelineDestroy + null, semua
//   global akhir null, panggilan kedua tanpa sink.
// - RtTileDefaultArchive: data null -> return image tanpa
//   sink; salin BGR per tile (dst offset x*tileWidth*3,
//   stride dst width*3, stride src image.stride), crop
//   aspectWidth memutus kolom sesudah pixel pemicu tertulis,
//   aspectHeight memutus baris sesudah baris pemicu,
//   tilesX<=x/tileHeight<1 tanpa salin; bukan tile terakhir
//   (tilesX-1>x) return tanpa tulis, tile terakhir
//   RwStreamWrite(stream,buffer,bufferSize) isi teramati
//   lalu buffer di-memset nol, return image selalu.
// - CPlaneTrail::Render: alpha*110 trunc 0 (termasuk NaN)
//   return tanpa expire/draw; age>=30001 expire di tempat
//   walau count<2 tanpa draw, added 0 dilewati, age 30000
//   vertex alpha 0, fade min((30000-age)/10000,1), warna
//   putih alpha byte trunc (negatif wrap), pos vertex,
//   count>=2 state 12=1,10=5,11=6,1=0 lalu Transform
//   (buffer,count,null,0x18), indexed primitif 1 indices
//   count*2-2 + End hanya bila transform non-null.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada di
// salah satu DSO (panggilan langsung / nama slot di luar
// kandidat), setup case terkait gagal eksplisit: klaim
// tidak diturunkan ke bukti state-akhir saja dan simbol
// tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT ke-17 sink wajib + 26 global di
// kedua DSO dan nama slot rev-nya belum terverifikasi
// tanpa run. Integrator: regen cases.inc/ledger.inc
// lewat device-test/tools/gen_includes.py. Case yang
// lulus menaikkan tepat simbol daftarnya; tidak ada yang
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

namespace wave74 {

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string unum(unsigned long long v) { return std::to_string(v); }
template <typename T> T rd(const void* p, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const char*>(p) + off, sizeof v);
    return v;
}
template <typename T> void wr(void* p, size_t off, T v) {
    std::memcpy(static_cast<char*>(p) + off, &v, sizeof v);
}
std::string fnum(float v) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.1f", (double)v);
    return buf;
}
std::string hex32(uint32_t v) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "0x%08x", v);
    return buf;
}
std::string hexBytes(const unsigned char* p, size_t n) {
    std::string s;
    for (size_t i = 0; i < n; ++i) {
        char buf[4];
        std::snprintf(buf, sizeof buf, "%02x", p[i]);
        s += buf;
    }
    return s;
}

struct Fixture {
    alignas(16) unsigned char linesBuf[2 * 0x1C];
    alignas(16) unsigned char players[2 * 0x1D8];
    uint8_t playerInFocus = 0;
    int32_t currArea = 0;
    alignas(16) unsigned char ped[0x720];
    alignas(16) unsigned char vehicle[0x720];
    alignas(16) unsigned char matrix[0x40];
    alignas(16) unsigned char placeObj[0x10];
    alignas(16) unsigned char zoneA[0x20];
    alignas(16) unsigned char zoneB[0x20];
    uint16_t nameA[4];
    uint16_t nameB[4];
    int16_t oldWeather = 0;
    int16_t newWeather = 0;
    int16_t forcedWeather = 0;
    int16_t weatherRegion = 0;
    int8_t listDefault[64];
    int8_t listLA[64];
    int8_t listSF[64];
    int8_t listVegas[64];
    int8_t listDesert[64];
    void* rasterPtr = nullptr;
    void* matrixPtr = nullptr;
    void* vertexPtr = nullptr;
    uint32_t rwFlags = 0;
    int32_t numTris = 0;
    int32_t numVertices = 0;
    alignas(16) unsigned char triBuf[8 * 0x24];
    alignas(16) unsigned char rasterObj[0x20];
    alignas(16) unsigned char matrixObj[0x20];
    alignas(16) unsigned char car[0x780];
    void* objPipeline = nullptr;
    void* poolPtrs[3];
    alignas(16) unsigned char pools[3 * 0x20];
    alignas(16) unsigned char poolObjs[3 * 16];
    uint8_t poolFlagBufs[3 * 16];
    alignas(16) unsigned char pipeObj[0x20];
    alignas(16) unsigned char image[0x28];
    alignas(16) unsigned char pixels[256];
    alignas(16) unsigned char archive[0x48];
    alignas(16) unsigned char dstBuf[256];
    alignas(16) unsigned char streamObj[0x20];
    alignas(16) unsigned char trail[0x100];
    uint16_t trailIndices[32];
    uint32_t timerMs = 0;
    alignas(16) unsigned char other[0x40];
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
        {F.linesBuf, sizeof F.linesBuf, "LINESBUF"},
        {F.players, sizeof F.players, "PLAYERS"},
        {F.ped, sizeof F.ped, "PED"},
        {F.vehicle, sizeof F.vehicle, "VEHICLE"},
        {F.matrix, sizeof F.matrix, "MATRIX"},
        {F.placeObj, sizeof F.placeObj, "PLACE"},
        {F.zoneA, sizeof F.zoneA, "ZONEA"},
        {F.zoneB, sizeof F.zoneB, "ZONEB"},
        {reinterpret_cast<const unsigned char*>(F.nameA),
         sizeof F.nameA, "NAMEA"},
        {reinterpret_cast<const unsigned char*>(F.nameB),
         sizeof F.nameB, "NAMEB"},
        {F.triBuf, sizeof F.triBuf, "TRIBUF"},
        {F.rasterObj, sizeof F.rasterObj, "RASTER"},
        {F.matrixObj, sizeof F.matrixObj, "MATRIXOBJ"},
        {F.car, sizeof F.car, "CAR"},
        {F.pools, sizeof F.pools, "POOLS"},
        {F.poolObjs, sizeof F.poolObjs, "POOLOBJS"},
        {F.poolFlagBufs, sizeof F.poolFlagBufs, "POOLFLAGS"},
        {F.pipeObj, sizeof F.pipeObj, "PIPE"},
        {F.image, sizeof F.image, "IMAGE"},
        {F.pixels, sizeof F.pixels, "PIXELS"},
        {F.archive, sizeof F.archive, "ARCHIVE"},
        {F.dstBuf, sizeof F.dstBuf, "DSTBUF"},
        {F.streamObj, sizeof F.streamObj, "STREAM"},
        {F.trail, sizeof F.trail, "TRAIL"},
        {reinterpret_cast<const unsigned char*>(F.trailIndices),
         sizeof F.trailIndices, "INDICES"},
        {F.other, sizeof F.other, "OTHER"},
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
    Queue zonePick;      // 0=null, 1=ZONEA, 2=ZONEB
    Queue coors;         // x,y,z per FindPlayerCoors
    Queue transformPick; // 0=null, 1=TRIBUF
    Queue panelMutate;   // -1=keep, else panel word preset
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
int32_t rec_RenderStateSet(int32_t state, void* value) {
    out("RwRenderStateSet(" + num(state) + "," +
        unum(reinterpret_cast<uintptr_t>(value)) + ")->1");
    return 1;
}
int32_t rec_Im2DRenderLine(void* verts, int32_t numVerts,
                           int32_t v1, int32_t v2) {
    std::string s = "RwIm2DRenderLine_BUGFIX(" + tagPtr(verts) +
                    "," + num(numVerts) + "," + num(v1) + "," +
                    num(v2) + ") verts=[";
    for (int i = 0; i < 2; ++i) {
        const unsigned char* v =
            static_cast<const unsigned char*>(verts) + i * 0x1C;
        if (i) s += ";";
        s += "(" + fnum(rd<float>(v, 0x00)) + "," +
             fnum(rd<float>(v, 0x04)) + ",z=" +
             fnum(rd<float>(v, 0x08)) + ",rhw=" +
             fnum(rd<float>(v, 0x0C)) + ",colour=" +
             hexBytes(v + 0x10, 4) + ",s=" +
             fnum(rd<float>(v, 0x14)) + ",t=" +
             fnum(rd<float>(v, 0x18)) + ")";
    }
    out(s + "]->1");
    return 1;
}
void rec_GetPosRel(float* pos) {
    // Semantik perekam: offset outside-world preset.
    pos[0] += 10.0f;
    pos[1] -= 20.0f;
    pos[2] += 5.0f;
    out("CEntryExitManager::GetPositionRelativeToOutsideWorld"
        "(pos=" +
        fnum(pos[0]) + "," + fnum(pos[1]) + "," + fnum(pos[2]) +
        ")");
}
void* rec_FindZone(const float* pos, uint8_t flag) {
    std::string mark;
    long long pick = qnext(g_pre.zonePick, 0, mark);
    void* ret = pick == 1 ? (void*)g_fix[g_side].zoneA
                : pick == 2 ? (void*)g_fix[g_side].zoneB
                            : nullptr;
    out("CTheZones::FindSmallestZoneForPosition(pos=" +
        fnum(pos[0]) + "," + fnum(pos[1]) + "," + fnum(pos[2]) +
        "," + num(flag) + ")->" + tagPtr(ret) + mark);
    return ret;
}
void* rec_GetTranslatedName(void* zone) {
    void* ret = zone == (void*)g_fix[g_side].zoneB
                    ? (void*)g_fix[g_side].nameB
                    : (void*)g_fix[g_side].nameA;
    out("CZone::GetTranslatedName(" + tagPtr(zone) + ")->" +
        tagPtr(ret));
    return ret;
}
void rec_SetZoneName(void* name, uint8_t force) {
    out("CHud::SetZoneName(" + tagPtr(name) + "," + num(force) +
        ")");
}
struct Vec { float x, y, z; };
Vec rec_FindPlayerCoors(int32_t id) {
    std::string mark;
    long long x = qnext(g_pre.coors, 0, mark);
    long long y = qnext(g_pre.coors, 0, mark);
    long long z = qnext(g_pre.coors, 0, mark);
    out("FindPlayerCoors(" + num(id) + ")->(" + num(x) + "," +
        num(y) + "," + num(z) + ")" + mark);
    return {(float)x, (float)y, (float)z};
}
void* rec_Im3DTransform(void* verts, uint32_t count, void* matrix,
                        uint32_t flags) {
    std::string mark;
    long long pick = qnext(g_pre.transformPick, 1, mark);
    void* ret = pick == 1 ? (void*)g_fix[g_side].triBuf : nullptr;
    out("RwIm3DTransform(" + tagPtr(verts) + "," + unum(count) +
        "," + tagPtr(matrix) + "," + unum(flags) + ")->" +
        tagPtr(ret) + mark);
    return ret;
}
int32_t rec_Im3DRenderPrimitive(int32_t prim) {
    out("RwIm3DRenderPrimitive(" + num(prim) + ")->1");
    return 1;
}
int32_t rec_Im3DRenderIndexed(int32_t prim, void* indices,
                              int32_t count) {
    out("RwIm3DRenderIndexedPrimitive(" + num(prim) + "," +
        tagPtr(indices) + "," + num(count) + ")->1");
    return 1;
}
int32_t rec_Im3DEnd() {
    out("RwIm3DEnd()->1");
    return 1;
}
void rec_PanelDamage(void* car, int32_t panel, uint8_t flag,
                     const char* what) {
    std::string mark;
    long long mutate = qnext(g_pre.panelMutate, -1, mark);
    out(std::string(what) + "(" + tagPtr(car) + "," + num(panel) +
        "," + num(flag) + ") word=" +
        hex32(rd<uint32_t>(car, 0x76C)) + mark);
    if (mutate != -1) wr<uint32_t>(car, 0x76C, (uint32_t)mutate);
}
void rec_SetPanelDamage(void* car, int32_t panel, uint8_t flag) {
    rec_PanelDamage(car, panel, flag, "CAutomobile::SetPanelDamage");
}
void rec_SetBumperDamage(void* car, int32_t panel, uint8_t flag) {
    rec_PanelDamage(car, panel, flag,
                    "CAutomobile::SetBumperDamage");
}
void rec_DeleteArray(void* p) {
    out("operator delete[](" + tagPtr(p) + ")");
}
void rec_Delete(void* p) {
    out("operator delete(" + tagPtr(p) + ")");
}
void rec_PipelineDestroy(void* pipe) {
    out("_rxPipelineDestroy(" + tagPtr(pipe) + ")");
}
void* rec_StreamWrite(void* stream, const void* buf, uint32_t len) {
    out("RwStreamWrite(" + tagPtr(stream) + "," + tagPtr(buf) +
        "," + unum(len) + ") bytes=" +
        hexBytes(static_cast<const unsigned char*>(buf),
                 len <= 64 ? len : 64) +
        "->" + tagPtr(stream));
    return stream;
}

void seedBase(int side) {
    g_side = side;
    Fixture& F = g_fix[side];
    std::memset(static_cast<void*>(&F), 0x5A, sizeof F);
    F.playerInFocus = 0;
    F.currArea = 0;
    wr<void*>(F.players, 0x00, F.ped);
    wr<void*>(F.players, 0x1D8, F.ped);
    F.ped[0x585] = 0;
    wr<void*>(F.ped, 0x18, nullptr);
    wr<void*>(F.ped, 0x708, F.vehicle);
    wr<float>(F.ped, 0x08, 100.0f);
    wr<float>(F.ped, 0x0C, 200.0f);
    wr<float>(F.ped, 0x10, 30.0f);
    F.vehicle[0x585] = 0;
    wr<void*>(F.vehicle, 0x18, nullptr);
    wr<float>(F.vehicle, 0x08, 400.0f);
    wr<float>(F.vehicle, 0x0C, 500.0f);
    wr<float>(F.vehicle, 0x10, 60.0f);
    wr<void*>(F.placeObj, 0x00, nullptr);
    wr<uint16_t>(F.placeObj, 0x08, 0);
    wr<uint64_t>(F.zoneA, 0x08, 0x1111);
    wr<uint64_t>(F.zoneB, 0x08, 0x2222);
    F.oldWeather = 99;
    F.newWeather = 98;
    F.forcedWeather = 97;
    F.weatherRegion = 77;
    std::memset(F.listDefault, 0, sizeof F.listDefault);
    std::memset(F.listLA, 0, sizeof F.listLA);
    std::memset(F.listSF, 0, sizeof F.listSF);
    std::memset(F.listVegas, 0, sizeof F.listVegas);
    std::memset(F.listDesert, 0, sizeof F.listDesert);
    F.listDefault[0] = 40;
    F.listLA[0] = 41;
    F.listSF[0] = 42;
    F.listVegas[0] = 43;
    F.listDesert[0] = 44;
    F.rasterPtr = nullptr;
    F.matrixPtr = F.matrixObj;
    F.vertexPtr = F.triBuf;
    F.rwFlags = 0x1234;
    F.numTris = 0;
    F.numVertices = 0;
    F.objPipeline = nullptr;
    for (int i = 0; i < 3; ++i) F.poolPtrs[i] = nullptr;
    wr<void*>(F.image, 0x18, F.pixels);
    wr<int32_t>(F.image, 0x10, 16);
    for (int i = 0; i < 32; ++i)
        F.trailIndices[i] = (uint16_t)(i / 2 + (i % 2));
    F.timerMs = 0;
}
std::string placeState(int side) {
    Fixture& F = g_fix[side];
    return "place(pNav=" + tagPtr(rd<void*>(F.placeObj, 0x00)) +
           ",timer=" + num(rd<uint16_t>(F.placeObj, 0x08)) + ")";
}
std::string weatherState(int side) {
    Fixture& F = g_fix[side];
    return "weather(region=" + num(F.weatherRegion) +
           ",forced=" + num(F.forcedWeather) +
           ",old=" + num(F.oldWeather) +
           ",new=" + num(F.newWeather) + ")";
}
std::string triState(int side, int firstVert, int count) {
    Fixture& F = g_fix[side];
    std::string s = "tri(ptr=" + tagPtr(F.vertexPtr) +
                    ",tris=" + num(F.numTris) +
                    ",verts=" + num(F.numVertices) + ",v=[";
    for (int i = 0; i < count; ++i) {
        const unsigned char* v =
            F.triBuf + (firstVert + i) * 0x24;
        if (i) s += ";";
        s += "(" + fnum(rd<float>(v, 0x00)) + "," +
             fnum(rd<float>(v, 0x04)) + "," +
             fnum(rd<float>(v, 0x08)) + ",colour=" +
             hex32(rd<uint32_t>(v, 0x18)) + ",uv=" +
             fnum(rd<float>(v, 0x1C)) + "," +
             fnum(rd<float>(v, 0x20)) + ")";
    }
    return s + "])";
}
std::string destroyState(int side) {
    Fixture& F = g_fix[side];
    std::string s = "destroy(pipe=" + tagPtr(F.objPipeline);
    for (int i = 0; i < 3; ++i) {
        const unsigned char* pool = F.pools + i * 0x20;
        s += ",pool" + num(i) + "=" + tagPtr(F.poolPtrs[i]) +
             "(objs=" + tagPtr(rd<void*>(pool, 0x00)) +
             ",flags=" + tagPtr(rd<void*>(pool, 0x08)) + ")";
    }
    return s + ")";
}
std::string dstState(int side, size_t n) {
    return "dst=" + hexBytes(g_fix[side].dstBuf, n);
}
std::string trailState(int side, int count) {
    Fixture& F = g_fix[side];
    std::string s = "trail(times=[";
    for (int i = 0; i < 16; ++i) {
        if (i) s += ";";
        s += unum(rd<uint32_t>(F.trail, 0xC0 + i * 4));
    }
    s += "],v=[";
    for (int i = 0; i < count; ++i) {
        const unsigned char* v = F.triBuf + i * 0x24;
        if (i) s += ";";
        s += "(" + fnum(rd<float>(v, 0x00)) + "," +
             fnum(rd<float>(v, 0x04)) + "," +
             fnum(rd<float>(v, 0x08)) + ",colour=" +
             hex32(rd<uint32_t>(v, 0x18)) + ")";
    }
    return s + "])";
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

constexpr uint32_t kM_lines = 1u << 0;
constexpr uint32_t kM_place = 1u << 1;
constexpr uint32_t kM_weather = 1u << 2;
constexpr uint32_t kM_tri = 1u << 3;
constexpr uint32_t kM_panel = 1u << 4;
constexpr uint32_t kM_destroy = 1u << 5;
constexpr uint32_t kM_tile = 1u << 6;
constexpr uint32_t kM_plane = 1u << 7;

struct Sink {
    const char* name;
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_Z16RwRenderStateSet13RwRenderStatePv",
     reinterpret_cast<void*>(&rec_RenderStateSet),
     kM_lines | kM_plane},
    {"_Z23RwIm2DRenderLine_BUGFIXP14RwOpenGLVertexiii",
     reinterpret_cast<void*>(&rec_Im2DRenderLine), kM_lines},
    {"_ZN17CEntryExitManager33GetPositionRelativeToOutside"
     "WorldER7CVector",
     reinterpret_cast<void*>(&rec_GetPosRel), kM_place},
    {"_ZN9CTheZones27FindSmallestZoneForPositionEPK7CVectorh",
     reinterpret_cast<void*>(&rec_FindZone), kM_place},
    {"_ZN5CZone17GetTranslatedNameEv",
     reinterpret_cast<void*>(&rec_GetTranslatedName), kM_place},
    {"_ZN4CHud11SetZoneNameEPth",
     reinterpret_cast<void*>(&rec_SetZoneName), kM_place},
    {"_Z15FindPlayerCoorsi",
     reinterpret_cast<void*>(&rec_FindPlayerCoors), kM_weather},
    {"_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj",
     reinterpret_cast<void*>(&rec_Im3DTransform),
     kM_tri | kM_plane},
    {"_Z21RwIm3DRenderPrimitive15RwPrimitiveType",
     reinterpret_cast<void*>(&rec_Im3DRenderPrimitive), kM_tri},
    {"_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti",
     reinterpret_cast<void*>(&rec_Im3DRenderIndexed), kM_plane},
    {"_Z9RwIm3DEndv", reinterpret_cast<void*>(&rec_Im3DEnd),
     kM_tri | kM_plane},
    {"_ZN11CAutomobile14SetPanelDamageE7ePanelsb",
     reinterpret_cast<void*>(&rec_SetPanelDamage), kM_panel},
    {"_ZN11CAutomobile15SetBumperDamageE7ePanelsb",
     reinterpret_cast<void*>(&rec_SetBumperDamage), kM_panel},
    {"_ZdaPv", reinterpret_cast<void*>(&rec_DeleteArray),
     kM_destroy},
    {"_ZdlPv", reinterpret_cast<void*>(&rec_Delete), kM_destroy},
    {"_Z18_rxPipelineDestroyP10RxPipeline",
     reinterpret_cast<void*>(&rec_PipelineDestroy), kM_destroy},
    {"_Z13RwStreamWriteP8RwStreamPKvj",
     reinterpret_cast<void*>(&rec_StreamWrite), kM_tile},
};

using LinesFn = void (*)(int32_t, int32_t, int32_t, int32_t,
                         uint8_t, uint8_t, uint8_t, uint8_t,
                         uint8_t, uint8_t, uint8_t, uint8_t);
using PlaceFn = void (*)(void*);
using WeatherFn = void (*)();
using TriFn = void (*)(float, float, float, float, float, float,
                       float, float, float, float, float, float,
                       float, float, float, int32_t, int32_t,
                       int32_t, int32_t, int32_t, int32_t, int32_t,
                       int32_t, int32_t, int32_t, int32_t, int32_t);
using PanelFn = void (*)(uint32_t, void*, uint8_t);
using DestroyFn = void (*)();
using TileFn = void* (*)(void*, int32_t, int32_t, void*);
using PlaneFn = void (*)(void*, float);
struct Fns {
    LinesFn lines[2];
    PlaceFn place[2];
    WeatherFn weather[2];
    TriFn tri[2];
    PanelFn panel[2];
    DestroyFn destroy[2];
    TileFn tile[2];
    PlaneFn plane[2];
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_ZN6CLines15ImmediateLine2DEiiiihhhhhhhh",
                f.lines[0], f.lines[1]) ||
        !c.pair("_ZN10CPlaceName7ProcessEv", f.place[0],
                f.place[1]) ||
        !c.pair("_ZN8CWeather30SetWeatherToAppropriateTypeNowEv",
                f.weather[0], f.weather[1]) ||
        !c.pair("_Z12RenderAddTri"
                "fffffffffffffffiiiiiiiiiiii",
                f.tri[0], f.tri[1]) ||
        !c.pair("_Z21ApplyPanelDamageToCarjP11CAutomobileb",
                f.panel[0], f.panel[1]) ||
        !c.pair("_ZN24CCustomCarEnvMapPipeline11DestroyPipeEv",
                f.destroy[0], f.destroy[1]) ||
        !c.pair("_Z20RtTileDefaultArchiveP7RwImageiiPv",
                f.tile[0], f.tile[1]) ||
        !c.pair("_ZN11CPlaneTrail6RenderEf", f.plane[0],
                f.plane[1]))
        return false;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = reinterpret_cast<void*>(f.lines[side]);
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
            c.check(found,
                    (std::string("w74 slot GOT ") +
                     (side ? "rev " : "orig ") + sink.name)
                        .c_str());
            if (!found) ok = false;
        }
        struct Global {
            const char* name;
            void* value;
            uint32_t mask;
        };
        const Global globals[] = {
            {"LinesVertexBuffer", (void*)g_fix[side].linesBuf,
             kM_lines},
            {"_ZN6CWorld7PlayersE", (void*)g_fix[side].players,
             kM_place},
            {"_ZN6CWorld13PlayerInFocusE",
             (void*)&g_fix[side].playerInFocus, kM_place},
            {"_ZN5CGame8currAreaE", (void*)&g_fix[side].currArea,
             kM_place},
            {"_ZN8CWeather14OldWeatherTypeE",
             (void*)&g_fix[side].oldWeather, kM_weather},
            {"_ZN8CWeather14NewWeatherTypeE",
             (void*)&g_fix[side].newWeather, kM_weather},
            {"_ZN8CWeather17ForcedWeatherTypeE",
             (void*)&g_fix[side].forcedWeather, kM_weather},
            {"_ZN8CWeather13WeatherRegionE",
             (void*)&g_fix[side].weatherRegion, kM_weather},
            {"WeatherTypesListDefault",
             (void*)g_fix[side].listDefault, kM_weather},
            {"WeatherTypesListLA", (void*)g_fix[side].listLA,
             kM_weather},
            {"WeatherTypesListSF", (void*)g_fix[side].listSF,
             kM_weather},
            {"WeatherTypesListVegas",
             (void*)g_fix[side].listVegas, kM_weather},
            {"WeatherTypesListDesert",
             (void*)g_fix[side].listDesert, kM_weather},
            {"g_pRaster", (void*)&g_fix[side].rasterPtr, kM_tri},
            {"g_pMatrix", (void*)&g_fix[side].matrixPtr, kM_tri},
            {"g_pVertex3d", (void*)&g_fix[side].vertexPtr, kM_tri},
            {"g_rwFlags", (void*)&g_fix[side].rwFlags, kM_tri},
            {"g_numTris", (void*)&g_fix[side].numTris, kM_tri},
            {"g_numVertices", (void*)&g_fix[side].numVertices,
             kM_tri},
            {"TempVertexBuffer", (void*)g_fix[side].triBuf,
             kM_tri | kM_plane},
            {"_ZN24CCustomCarEnvMapPipeline11ObjPipelineE",
             (void*)&g_fix[side].objPipeline, kM_destroy},
            {"_ZN24CCustomCarEnvMapPipeline24m_gEnvMapPipeMat"
             "DataPoolE",
             (void*)&g_fix[side].poolPtrs[0], kM_destroy},
            {"_ZN24CCustomCarEnvMapPipeline24m_gEnvMapPipeAtm"
             "DataPoolE",
             (void*)&g_fix[side].poolPtrs[1], kM_destroy},
            {"_ZN24CCustomCarEnvMapPipeline25m_gSpecMapPipeMat"
             "DataPoolE",
             (void*)&g_fix[side].poolPtrs[2], kM_destroy},
            {"TrailIndices", (void*)g_fix[side].trailIndices,
             kM_plane},
            {"_ZN6CTimer22m_snTimeInMillisecondsE",
             (void*)&g_fix[side].timerMs, kM_plane},
        };
        for (const Global& g : globals) {
            if (!(g.mask & want)) continue;
            bool found = false;
            if (side)
                patchSlots(side, std::string("rev_") + g.name,
                           g.value, found);
            patchSlots(side, g.name, g.value, found);
            c.check(found,
                    (std::string("w74 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w74 GOT patch sink+global sisa-kecil");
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

} // namespace wave74

// ------------------------------------------------------------- cases
DT_TEST(wave74, w74_lines2d,
        "_ZN6CLines15ImmediateLine2DEiiiihhhhhhhh") {
    using namespace wave74;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_lines)) return;
    auto seedStale = [](int side) {
        Fixture& F = g_fix[side];
        for (int i = 0; i < 2; ++i) {
            unsigned char* v = F.linesBuf + i * 0x1C;
            wr<float>(v, 0x08, 7.0f);
            wr<float>(v, 0x0C, 8.0f);
            wr<float>(v, 0x14, 9.0f);
            wr<float>(v, 0x18, 10.0f);
        }
    };
    script(c,
           {"RwRenderStateSet(8,1)->1", "RwRenderStateSet(6,0)->1",
            "RwRenderStateSet(12,1)->1", "RwRenderStateSet(10,5)->1",
            "RwRenderStateSet(11,6)->1", "RwRenderStateSet(9,2)->1",
            "RwRenderStateSet(1,0)->1",
            "RwIm2DRenderLine_BUGFIX(LINESBUF,2,0,1) verts=["
            "(10.0,20.0,z=7.0,rhw=8.0,colour=01020304,s=9.0,"
            "t=10.0);(300.0,-5.0,z=7.0,rhw=8.0,"
            "colour=05060708,s=9.0,t=10.0)]->1",
            "RwRenderStateSet(12,0)->1", "RwRenderStateSet(6,1)->1"},
           {"BADPTR"},
           "w74 lines2d state vertex restore asimetris",
           [&](int side) {
               seedStale(side);
               f.lines[side](10, 20, 300, -5, 1, 2, 3, 4, 5, 6, 7,
                             8);
           });
    script(c,
           {"verts=[(-1.0,0.0,z=7.0,rhw=8.0,colour=ff000080,"
            "s=9.0,t=10.0);(0.0,-2.0,z=7.0,rhw=8.0,"
            "colour=00ff40ff,s=9.0,t=10.0)]"},
           {"BADPTR"},
           "w74 lines2d koordinat negatif warna penuh",
           [&](int side) {
               seedStale(side);
               f.lines[side](-1, 0, 0, -2, 255, 0, 0, 128, 0, 255,
                             64, 255);
           });
}

DT_TEST(wave74, w74_place_proc, "_ZN10CPlaceName7ProcessEv") {
    using namespace wave74;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_place)) return;
    auto seedPlace = [](int side, void* pNav, uint16_t timer,
                        int32_t area) {
        Fixture& F = g_fix[side];
        wr<void*>(F.placeObj, 0x00, pNav);
        wr<uint16_t>(F.placeObj, 0x08, timer);
        F.currArea = area;
    };
    script(c,
           {"GetPositionRelativeToOutsideWorld(pos=110.0,180.0,"
            "35.0)",
            "FindSmallestZoneForPosition(pos=110.0,180.0,35.0,0)"
            "->null",
            "CHud::SetZoneName(null,0)",
            "place(pNav=null,timer=250)"},
           {"GetTranslatedName", "BADPTR", ":EMPTY"},
           "w74 place zona null timer jadi 250",
           [&](int side) {
               seedPlace(side, g_fix[side].zoneA, 77, 0);
               g_pre.zonePick.set({0});
               f.place[side](g_fix[side].placeObj);
               out(placeState(side));
           });
    script(c,
           {"CZone::GetTranslatedName(ZONEA)->NAMEA",
            "CHud::SetZoneName(NAMEA,0)",
            "place(pNav=ZONEA,timer=2)"},
           {"BADPTR", ":EMPTY"},
           "w74 place zona sama keep timer turun",
           [&](int side) {
               seedPlace(side, g_fix[side].zoneA, 3, 0);
               g_pre.zonePick.set({1});
               f.place[side](g_fix[side].placeObj);
               out(placeState(side));
           });
    script(c,
           {"FindSmallestZoneForPosition(pos=110.0,180.0,35.0,0)"
            "->ZONEB",
            "CZone::GetTranslatedName(ZONEA)->NAMEA",
            "place(pNav=ZONEA,timer=0)"},
           {"GetTranslatedName(ZONEB)", "BADPTR", ":EMPTY"},
           "w74 place label sama keep timer jenuh nol",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedPlace(side, F.zoneA, 0, 0);
               wr<uint64_t>(F.zoneB, 0x08, 0x1111);
               g_pre.zonePick.set({2});
               f.place[side](F.placeObj);
               out(placeState(side));
           });
    script(c,
           {"GetPositionRelativeToOutsideWorld(pos=1010.0,1980.0,"
            "55.0)",
            "CZone::GetTranslatedName(ZONEB)->NAMEB",
            "CHud::SetZoneName(NAMEB,0)",
            "place(pNav=ZONEB,timer=250)"},
           {"BADPTR", ":EMPTY"},
           "w74 place switch kendaraan matrix focus kedua",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedPlace(side, F.zoneA, 9, 0);
               F.playerInFocus = 1;
               F.ped[0x585] = 1;
               wr<void*>(F.vehicle, 0x18, F.matrix);
               wr<float>(F.matrix, 0x30, 1000.0f);
               wr<float>(F.matrix, 0x34, 2000.0f);
               wr<float>(F.matrix, 0x38, 50.0f);
               g_pre.zonePick.set({2});
               f.place[side](F.placeObj);
               out(placeState(side));
           });
    script(c,
           {"CZone::GetTranslatedName(ZONEA)->NAMEA",
            "place(pNav=ZONEA,timer=0)"},
           {"GetTranslatedName(ZONEB)", "BADPTR", ":EMPTY"},
           "w74 place zona beda di dalam ruangan keep",
           [&](int side) {
               seedPlace(side, g_fix[side].zoneA, 1, 2);
               g_pre.zonePick.set({2});
               f.place[side](g_fix[side].placeObj);
               out(placeState(side));
           });
}

DT_TEST(wave74, w74_weather_now,
        "_ZN8CWeather30SetWeatherToAppropriateTypeNowEv") {
    using namespace wave74;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_weather)) return;
    auto run = [&](int side, long long x, long long y) {
        g_pre.coors.set({x, y, 0});
        f.weather[side]();
        out(weatherState(side));
    };
    script(c,
           {"FindPlayerCoors(-1)->(1500,1000,0)",
            "weather(region=3,forced=-1,old=43,new=43)"},
           {"BADPTR", ":EMPTY"}, "w74 weather region vegas",
           [&](int side) { run(side, 1500, 1000); });
    script(c, {"weather(region=4,forced=-1,old=44,new=44)"},
           {"BADPTR", ":EMPTY"}, "w74 weather region desert",
           [&](int side) { run(side, 0, 1500); });
    script(c, {"weather(region=2,forced=-1,old=42,new=42)"},
           {"BADPTR", ":EMPTY"}, "w74 weather region sf",
           [&](int side) { run(side, -2000, 0); });
    script(c, {"weather(region=1,forced=-1,old=41,new=41)"},
           {"BADPTR", ":EMPTY"}, "w74 weather region la",
           [&](int side) { run(side, 1000, -1000); });
    script(c,
           {"weather(region=0,forced=-1,old=40,new=40)"},
           {"BADPTR", ":EMPTY"},
           "w74 weather default dan batas x seribu",
           [&](int side) {
               run(side, 0, 0);
               Fixture& F = g_fix[side];
               F.oldWeather = 99;
               F.newWeather = 98;
               F.forcedWeather = 97;
               F.weatherRegion = 77;
               run(side, 1000, 2000);
           });
}

DT_TEST(wave74, w74_render_tri,
        "_Z12RenderAddTrifffffffffffffffiiiiiiiiiiii") {
    using namespace wave74;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_tri)) return;
    auto seedTri = [](int side, bool raster, int32_t tris,
                      int32_t verts, int startVert) {
        Fixture& F = g_fix[side];
        F.rasterPtr = raster ? (void*)F.rasterObj : nullptr;
        F.numTris = tris;
        F.numVertices = verts;
        F.vertexPtr = F.triBuf + startVert * 0x24;
        for (int i = 0; i < 8; ++i) {
            unsigned char* v = F.triBuf + i * 0x24;
            wr<float>(v, 0x1C, 9.0f);
            wr<float>(v, 0x20, 8.0f);
        }
    };
    auto callTri = [&](int side) {
        f.tri[side](1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f,
                    8.0f, 9.0f, 0.1f, 0.2f, 0.3f, 0.4f, 0.5f,
                    0.6f, 300, -1, 16, 255, 1, 2, 3, 4, 5, 6, 7,
                    8);
    };
    script(c,
           {"tri(ptr=TRIBUF+0x90,tris=11,verts=33,v=["
            "(1.0,2.0,3.0,colour=0xff10ff2c,uv=0.1,0.2);"
            "(4.0,5.0,6.0,colour=0x04030201,uv=0.3,0.4);"
            "(7.0,8.0,9.0,colour=0x08070605,uv=0.5,0.6)])"},
           {"RwIm3DTransform", "BADPTR"},
           "w74 tri raster uv warna truncasi tanpa flush",
           [&](int side) {
               seedTri(side, true, 10, 30, 1);
               callTri(side);
               out(triState(side, 1, 3));
           });
    script(c,
           {"RwIm3DTransform(TRIBUF,12285,MATRIXOBJ,4660)->TRIBUF",
            "RwIm3DRenderPrimitive(3)->1", "RwIm3DEnd()->1",
            "tri(ptr=TRIBUF,tris=0,verts=0,v=["
            "(1.0,2.0,3.0,colour=0xff10ff2c,uv=9.0,8.0)"},
           {"BADPTR", ":EMPTY"},
           "w74 tri flush tris raster null uv basi",
           [&](int side) {
               seedTri(side, false, 4094, 0, 0);
               g_pre.transformPick.set({1});
               callTri(side);
               out(triState(side, 0, 3));
           });
    script(c,
           {"RwIm3DTransform(TRIBUF,3,MATRIXOBJ,4660)->null",
            "tri(ptr=TRIBUF,tris=0,verts=0,"},
           {"RenderPrimitive", "RwIm3DEnd", "BADPTR", ":EMPTY"},
           "w74 tri flush vertices transform null tetap reset",
           [&](int side) {
               seedTri(side, true, 0, 2042, 0);
               g_pre.transformPick.set({0});
               callTri(side);
               out(triState(side, 0, 3));
           });
    script(c, {"tri(ptr=TRIBUF+0x6c,tris=4094,verts=2044,"},
           {"RwIm3DTransform", "BADPTR"},
           "w74 tri batas bawah tidak flush",
           [&](int side) {
               seedTri(side, true, 4093, 2041, 0);
               callTri(side);
               out(triState(side, 0, 3));
           });
}

DT_TEST(wave74, w74_panel_damage,
        "_Z21ApplyPanelDamageToCarjP11CAutomobileb") {
    using namespace wave74;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_panel)) return;
    auto seedCar = [](int side, uint32_t word) {
        wr<uint32_t>(g_fix[side].car, 0x76C, word);
    };
    auto wordState = [](int side) {
        out("word=" +
            hex32(rd<uint32_t>(g_fix[side].car, 0x76C)));
    };
    script(c,
           {"CAutomobile::SetPanelDamage(CAR,0,1) "
            "word=0x00000001",
            "CAutomobile::SetPanelDamage(CAR,1,1) "
            "word=0x00000021",
            "CAutomobile::SetPanelDamage(CAR,4,1) "
            "word=0x00054321",
            "CAutomobile::SetBumperDamage(CAR,5,1) "
            "word=0x00654321",
            "CAutomobile::SetBumperDamage(CAR,6,1) "
            "word=0x07654321",
            "word=0x07654321"},
           {"SetPanelDamage(CAR,2", "SetPanelDamage(CAR,3",
            "BADPTR", ":EMPTY"},
           "w74 panel semua nibble notifikasi urut",
           [&](int side) {
               seedCar(side, 0);
               g_pre.panelMutate.set({-1, -1, -1, -1, -1});
               f.panel[side](0x7654321, g_fix[side].car, 1);
               wordState(side);
           });
    script(c, {"word=0x07654321"},
           {"SetPanelDamage", "SetBumperDamage", "BADPTR"},
           "w74 panel word sama tanpa sink",
           [&](int side) {
               seedCar(side, 0x7654321);
               f.panel[side](0x7654321, g_fix[side].car, 0);
               wordState(side);
           });
    script(c,
           {"CAutomobile::SetPanelDamage(CAR,0,0) "
            "word=0x00000001",
            "word=0x00000021"},
           {"SetPanelDamage(CAR,1", "BADPTR", ":EMPTY"},
           "w74 panel notifikasi menulis ulang word",
           [&](int side) {
               seedCar(side, 0);
               g_pre.panelMutate.set({0x21});
               f.panel[side](0x21, g_fix[side].car, 0);
               wordState(side);
           });
    script(c, {"word=0x11111111"},
           {"SetPanelDamage", "SetBumperDamage", "BADPTR"},
           "w74 panel nibble atas diabaikan",
           [&](int side) {
               seedCar(side, 0x1111111);
               f.panel[side](0xF1111111u, g_fix[side].car, 1);
               wordState(side);
           });
}

DT_TEST(wave74, w74_destroy_pipe,
        "_ZN24CCustomCarEnvMapPipeline11DestroyPipeEv") {
    using namespace wave74;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_destroy)) return;
    auto seedPool = [](int side, int idx, int32_t size, bool owns,
                       bool objs, bool flags) {
        Fixture& F = g_fix[side];
        unsigned char* pool = F.pools + idx * 0x20;
        F.poolPtrs[idx] = pool;
        wr<void*>(pool, 0x00,
                  objs ? (void*)(F.poolObjs + idx * 16) : nullptr);
        wr<void*>(pool, 0x08,
                  flags ? (void*)(F.poolFlagBufs + idx * 16)
                        : nullptr);
        wr<int32_t>(pool, 0x10, size);
        pool[0x18] = owns ? 1 : 0;
    };
    script(c,
           {"operator delete[](POOLOBJS)",
            "operator delete[](POOLFLAGS)",
            "operator delete(POOLS)",
            "operator delete(POOLS+0x20)",
            "operator delete(POOLS+0x40)",
            "_rxPipelineDestroy(PIPE)",
            "destroy(pipe=null,pool0=null(objs=null,flags=null),"
            "pool1=null(objs=POOLOBJS+0x10,flags=POOLFLAGS+0x10),"
            "pool2=null(objs=null,flags=null))"},
           {"BADPTR"},
           "w74 destroy owns size nol owns nol pipe",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedPool(side, 0, 5, true, true, true);
               seedPool(side, 1, 0, true, true, true);
               seedPool(side, 2, 3, false, true, true);
               F.objPipeline = F.pipeObj;
               f.destroy[side]();
               out(destroyState(side));
               f.destroy[side]();
           });
    script(c,
           {"destroy(pipe=null,pool0=null(objs=POOLOBJS,"
            "flags=POOLFLAGS)"},
           {"operator delete", "_rxPipelineDestroy", "BADPTR"},
           "w74 destroy semua null tanpa sink",
           [&](int side) {
               seedPool(side, 0, 5, true, true, true);
               g_fix[side].poolPtrs[0] = nullptr;
               f.destroy[side]();
               out(destroyState(side));
           });
    script(c,
           {"operator delete[](POOLFLAGS)",
            "operator delete(POOLS)"},
           {"delete[](POOLOBJS)", "_rxPipelineDestroy", "BADPTR"},
           "w74 destroy objects null flags saja",
           [&](int side) {
               seedPool(side, 0, 2, true, false, true);
               f.destroy[side]();
               out(destroyState(side));
           });
}

DT_TEST(wave74, w74_tile_archive,
        "_Z20RtTileDefaultArchiveP7RwImageiiPv") {
    using namespace wave74;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_tile)) return;
    auto seedTile = [](int side, int32_t crop, int32_t width,
                       int32_t tileW, int32_t tileH, int32_t tilesX,
                       int32_t bufSize, int32_t aspectW,
                       int32_t aspectH) {
        Fixture& F = g_fix[side];
        std::memset(F.dstBuf, 0xEE, sizeof F.dstBuf);
        for (int i = 0; i < 256; ++i) F.pixels[i] = (uint8_t)i;
        wr<int32_t>(F.archive, 0x00, crop);
        wr<void*>(F.archive, 0x10, F.streamObj);
        wr<int32_t>(F.archive, 0x18, width);
        wr<int32_t>(F.archive, 0x20, tileW);
        wr<int32_t>(F.archive, 0x24, tileH);
        wr<int32_t>(F.archive, 0x28, tilesX);
        wr<int32_t>(F.archive, 0x30, bufSize);
        wr<int32_t>(F.archive, 0x34, aspectW);
        wr<int32_t>(F.archive, 0x38, aspectH);
        wr<void*>(F.archive, 0x40, F.dstBuf);
    };
    script(c, {"ret=IMAGE"},
           {"RwStreamWrite", "BADPTR"},
           "w74 tile data null return image",
           [&](int side) {
               out("ret=" +
                   tagPtr(f.tile[side](g_fix[side].image, 0, 0,
                                       nullptr)));
           });
    script(c,
           {"ret=IMAGE",
            "dst=020100060504eeeeeeeeeeeeeeee121110161514"},
           {"RwStreamWrite", "BADPTR"},
           "w74 tile salin bgr bukan terakhir",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedTile(side, 0, 4, 2, 2, 2, 24, 0, 0);
               out("ret=" +
                   tagPtr(f.tile[side](F.image, 0, 0, F.archive)));
               out(dstState(side, 24));
           });
    script(c,
           {"RwStreamWrite(STREAM,DSTBUF,24) bytes="
            "eeeeeeeeeeee020100060504eeeeeeeeeeee121110161514",
            "ret=IMAGE", "dst=000000000000000000000000"},
           {"BADPTR"},
           "w74 tile terakhir tulis lalu memset nol",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedTile(side, 0, 4, 2, 2, 2, 24, 0, 0);
               out("ret=" +
                   tagPtr(f.tile[side](F.image, 1, 0, F.archive)));
               out(dstState(side, 12));
           });
    script(c, {"ret=IMAGE"},
           {"RwStreamWrite", "BADPTR"},
           "w74 tile crop aspek kolom dan baris",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedTile(side, 1, 12, 4, 3, 3, 108, 5, 3);
               out("ret=" +
                   tagPtr(f.tile[side](F.image, 1, 1, F.archive)));
               // dst offset 12, 3 pixel BGR, sisa baris EE;
               // baris kedua dst offset 48, baris ketiga utuh.
               out("row0=" + hexBytes(F.dstBuf + 12, 12));
               out("row1=" + hexBytes(F.dstBuf + 48, 12));
               out("row2=" + hexBytes(F.dstBuf + 84, 12));
           });
    script(c,
           {"RwStreamWrite(STREAM,DSTBUF,12) bytes="
            "eeeeeeeeeeeeeeeeeeeeeeee", "ret=IMAGE"},
           {"BADPTR"},
           "w74 tile x di luar salin lewati tetap tulis",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedTile(side, 0, 4, 2, 2, 1, 12, 0, 0);
               out("ret=" +
                   tagPtr(f.tile[side](F.image, 5, 0, F.archive)));
               seedTile(side, 0, 4, 2, 0, 2, 12, 0, 0);
               out("ret2=" +
                   tagPtr(f.tile[side](F.image, 0, 0, F.archive)));
               out(dstState(side, 6));
           });
}

DT_TEST(wave74, w74_plane_render, "_ZN11CPlaneTrail6RenderEf") {
    using namespace wave74;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_plane)) return;
    auto seedTrail = [](int side, uint32_t now) {
        Fixture& F = g_fix[side];
        F.timerMs = now;
        for (int i = 0; i < 16; ++i) {
            wr<float>(F.trail, i * 12 + 0, 100.0f + i);
            wr<float>(F.trail, i * 12 + 4, 200.0f + i);
            wr<float>(F.trail, i * 12 + 8, 300.0f + i);
            wr<uint32_t>(F.trail, 0xC0 + i * 4, 0);
        }
        for (int i = 0; i < 8; ++i) {
            unsigned char* v = F.triBuf + i * 0x24;
            wr<uint32_t>(v, 0x18, 0xDEADBEEF);
        }
    };
    auto setTime = [](int side, int idx, uint32_t t) {
        wr<uint32_t>(g_fix[side].trail, 0xC0 + idx * 4, t);
    };
    script(c, {"trail(times=[1;0;0;0;0;0;0;0;0;0;0;0;0;0;0;0]"},
           {"RwRenderStateSet", "RwIm3DTransform", "BADPTR"},
           "w74 plane alpha nol dan nan tanpa expire",
           [&](int side) {
               seedTrail(side, 100000);
               setTime(side, 0, 1);
               f.plane[side](g_fix[side].trail, 0.0f);
               f.plane[side](g_fix[side].trail, NAN);
               out(trailState(side, 0));
           });
    script(c,
           {"trail(times=[0;0;99900;0;0;0;0;0;0;0;0;0;0;0;0;0],"
            "v=[(102.0,202.0,302.0,colour=0x6effffff)])"},
           {"RwRenderStateSet", "RwIm3DTransform", "BADPTR"},
           "w74 plane expire count satu tanpa draw",
           [&](int side) {
               seedTrail(side, 100000);
               setTime(side, 0, 69999);
               setTime(side, 2, 99900);
               f.plane[side](g_fix[side].trail, 1.0f);
               out(trailState(side, 1));
           });
    script(c,
           {"RwRenderStateSet(12,1)->1",
            "RwRenderStateSet(10,5)->1",
            "RwRenderStateSet(11,6)->1", "RwRenderStateSet(1,0)->1",
            "RwIm3DTransform(TRIBUF,4,null,24)->TRIBUF",
            "RwIm3DRenderIndexedPrimitive(1,INDICES,6)->1",
            "RwIm3DEnd()->1",
            "v=[(100.0,200.0,300.0,colour=0x6effffff);"
            "(101.0,201.0,301.0,colour=0x6effffff);"
            "(102.0,202.0,302.0,colour=0x37ffffff);"
            "(103.0,203.0,303.0,colour=0x00ffffff)]"},
           {"BADPTR", ":EMPTY"},
           "w74 plane fade expire draw penuh",
           [&](int side) {
               seedTrail(side, 50000);
               setTime(side, 0, 50000);
               setTime(side, 1, 30000);
               setTime(side, 2, 25000);
               setTime(side, 3, 20000);
               setTime(side, 4, 19999);
               g_pre.transformPick.set({1});
               f.plane[side](g_fix[side].trail, 1.0f);
               out(trailState(side, 4));
           });
    script(c,
           {"RwIm3DTransform(TRIBUF,2,null,24)->null",
            "colour=0x92ffffff"},
           {"RenderIndexedPrimitive", "RwIm3DEnd", "BADPTR",
            ":EMPTY"},
           "w74 plane alpha negatif transform null",
           [&](int side) {
               seedTrail(side, 50000);
               setTime(side, 0, 50000);
               setTime(side, 1, 50000);
               g_pre.transformPick.set({0});
               f.plane[side](g_fix[side].trail, -1.0f);
               out(trailState(side, 2));
           });
}
