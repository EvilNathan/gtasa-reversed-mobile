// Differential A/B wave 69: upgrade parsial gelombang 39 --
// cluster sisa kecil lintas slice termurah berikutnya
// (8 simbol, 988 byte: test, RwRasterReadMaskedRaster,
// _rxOpenGLReinstance, WaterCreature_c::Exit,
// CPathFind::LoadPathFindData(int), RenderEnd,
// _rwgetcurrenttime, RenderBegin).
// HEAD 78bf0f9 (wave68), verified 12.636/18.265.
//
// Asal parsial: proposals/renderware/core-pipe-driver.md
// memberi RwRasterReadMaskedRaster P (pencarian file via
// format palsu; raster-create dispatch);
// proposals/renderware/world.md memberi
// _rxOpenGLReinstance "bisa" sebagai dispatch instanceCB
// pencatat tapi belum ada adapter-nya;
// proposals/pedvehicle/10-groups-scanners.md memberi
// WaterCreature_c::Exit parsial (entity/matrix/anim
// creature); proposals/platform/06-pathfind-vehrec.md
// memberi LoadPathFindData(int) PARSIAL (wrapper file:
// sprintf gString, RwStreamOpen, CTimer Suspend/Resume,
// butuh file sintetis); proposals/saveloadetc/
// 06-entity-break-proc.md + library2/10-fx-sisa.md memberi
// RenderBegin/RenderEnd parsial (RW raster/render state
// hidup, flush GL). test() dan _rwgetcurrenttime tidak
// punya tier proposal terdeteksi: badan reversed-nya
// (source/game/Core/ProtCheck.cpp, OsIntf.cpp) hanya
// memanggil slot engine compare / time+ctime+slot string,
// jadi alasan parsialnya adalah state engine/jam dinding
// yang sama. Semua alasan itu gugur dengan perekam GOT
// pola wave37-68: 19 sink wajib diganti perekam
// preset/queue lewat slot GOT di kedua DSO (kandidat nama
// mangled ledger + awalan "rev_" untuk sisi rev; sprintf/
// time/ctime adalah nama libc yang sama di kedua DSO;
// semua slot yang ditemukan dipatch), 4 slot fungsi
// engine (RwEngineInstance+0x210 compare, +0xB8
// rasterSetFromImage, +0x220 strlen, +0x1E0 strcpy) diisi
// perekam di blok engine fabrikasi, callback
// _rxOpenGLReinstance adalah argumen perekam langsung,
// delete m_pObject adalah virtual vtable slot 1
// fabrikasi (slot lain decoy), dan 13 global data
// (RwEngineInstance sebagai variabel pointer,
// g_waterCreatureMan sebagai basis object,
// CObject::nNoTempObjects sebagai variabel uint16,
// gString/TempVertexBuffer sebagai basis array,
// g_pRaster/g_pMatrix/g_pVertex3d sebagai variabel
// pointer, g_rwFlags/g_numTris/g_numVertices sebagai
// variabel skalar) dialihkan lewat slot GOT-nya ke
// storage fabrikasi per sisi. Setup per case hanya
// mematch sink/global mask case itu, jadi slot yang
// hilang hanya menggagalkan case terkait. Klaim tetap
// hanya simbol yang dipanggil literal pada cabang
// pembentuk badannya. Tidak ada file/raster/mesh/creature/
// stream/render-state/jam hidup: semua yang disentuh
// badan adalah log perekam + storage fabrikasi (image
// width+0x04/height+0x08, meshHeader numMeshes+0x04,
// creature m_pObject+0x10, manager list+0x2418/
// pool+0x2400). Semantik perekam yang memutasi dinyatakan
// eksplisit: perekam sprintf benar-benar memformat ke
// buffer fabrikasi, RwRenderStateGet menulis preset
// current, time menulis preset *t, strlen/strcpy engine
// menghitung/menyalin string preset; perekam lain hanya
// mencatat / mengembalikan queue preset (compare,
// readMasked, rasterCreate, instanceCB, streamOpen,
// transform, ctime). Perilaku di seberang sink (isi
// compare/readMasked/rasterCreate/list/world-remove/
// timer/stream/transform/render-state/time/ctime
// sungguhan) bukan badan fungsi-fungsi ini dan tidak
// diklaim; model-check hadir+absen per skrip memastikan
// kedua sisi yang sama-sama no-op/gagal seeding tidak
// lulus diam-diam.
//
// Ditolak: seluruh daftar hindari wave39-68 tetap (CCheat,
// NVEvent, RwIm2D/CFont, jpeg, deflate, png_image, mpg123,
// OpenAL/OAL, NvAPK, RQ, CdStream/CStreaming,
// EmuRenderTarget/barstate/ImplShader/EmuShader/ES2Shader,
// InteriorShop/BreakObject/clouds/fluff, Rs*/skeleton,
// baintogl, RQES2, CGlass/C3dMarkers/CMirrors, im3dpipe,
// callback traversal Clump/Ped/Models, CustomBuilding,
// RwRenderState, OpenGLLights, CShadowCamera/
// RealTimeShadow/specialfx, TextureDatabaseRuntime/Entry,
// PlantMgr/PostEffects/WaterLevel, Grass, CarPlate,
// CFileLoader, CAEAudioHardware, p2core, ProcObjects,
// MP3Bank, AEStream, ColStore/IplStore, Shopping, D0,
// CRope/CRopes, CCollision, CAEPedSpeech, Interior_c/Group,
// CPlayerInfo, Fire/Projectile/Coronas/InteriorOffice,
// Events/Main/Entity/Renderer/World, HandObject/
// PedModelInfo/ClumpLoad/Roadsign/MobileMenu, nested Init/
// Fx Init, loader Init_overlay, sisa CObject/CCarCtrl/
// CCamera/CCam/CVehicleModelInfo/Models/Vehicle/Audio/
// Radio besar, LoadPathSplines, CWeapon/CShadows/CPhysical/
// CAEVehicleAudioEntity mahal, CopyObjectsCB,
// DoFade/AppEvent/Pump/TemporaryFPS, MaterialUpdateUVAnimCB,
// LoadPedStats, CloseFile gate, SurfaceInfos/UserDisplay/
// FileMgrInit/PedStatsInit, GetNearestDistance, SetupLighting,
// LoadIniFile/PlaceNameProcess, Render_BeforeClouds,
// PlayerSkin/Skidmarks Shutdown gate, RemoveRefsForAtomic,
// ShCam CB, DeleteMarkerObject, customCarPipelineSetupAtomicCB,
// cBuoyancy D2, on_dlclose/atexit, rwOpenGLRasterRender
// wrapper, GetModelFromName, emu_*, RenderQueue::Finish,
// rwRenderPipelineClose, OS_DebugBreak, nv_set_attrib,
// PerformanceWarning, textureCompare, MoveTexturesCB,
// NVCompressFlush gate, TheGame/Render2dStuffAfterFade,
// ResetEnvMap/SetReflMap, SetCustomCarPlate/SetupClump,
// StopThread/UnlockLists/android_start_playback/
// null_start_playback, Java WarMedia/JNI,
// InitializeShaderCloset, Interior_c::Furnish,
// SurfaceInfos Init, setMatColourAndTextureCB,
// RenderMenus/InitialiseGame, DoRWStuffEndOfFrame,
// Menu/FlowScreen OnBack, Entity UpdateRpHAnim,
// StalacAlloc gate, PedModelInfo SetClump,
// SpecialFX Shutdown). Catatan: sink CWorld::Remove dan
// RwRenderStateGet/Set di sini hanya perekam, bukan klaim
// World/RwRenderState. Pembanding termurah dinilai ulang
// dari ledger: sesudah wave68 tidak ada class >=8 sisa di
// luar daftar hindari, jadi cluster lintas slice 8 simbol
// terkecil yang jujur adalah cluster ini 8/988
// (112+112+112+120+120+128+140+144). Yang setara/lebih
// kecil di antara anggotanya ditolak satu-satu:
// CBrightLights/CShinyTexts RenderOutGeometryBuffer 112
// (specialfx), _rwIm3DDestroyPlatformRenderPipelines 112
// (im3dpipe), DrawStored 116 (emu_*), CLines 116 (im3d),
// _rxPipelineClose 120 (p2core), aluHandleDisconnect/
// SetRTPriority 120 (OpenAL), SetEnvMapTexture 120
// (CustomBuilding), UseReducedMaterialListCB 120
// (callback Models), Im2DRenderQuad 120 (RealTimeShadow),
// android_sigaction 124 (NVEvent), RpClumpGtaCancelStream
// 124 (CStreaming/ClumpLoad), BreakableDestructor 124
// (BreakObject), CIdleCam::Run 136 (sisa CCam),
// CEventHandler::ComputePedToFleeResponse 140 (Events),
// RwGrabScreen 140 (Main), RenderQueue Kill/Initialize
// 132/144 (RQ), CdStreamSync 144, Grass buffer 128-144,
// ProcSurfaceInfo_c::Exit 144 (ProcObjects),
// CPedStats::Initialise 144 (PedStatsInit). Berikutnya
// sesudah cluster ini: OS_GetDateTime 148,
// WaterCreatureManager_c::CanAddWaterCreatureAtPos 148,
// AND_CurrentThreadAffinityMask 156,
// CTheCarGenerators::Process 156, HashFile 160,
// CSkidmarks::Init 160, SetBones 168, COccluder::NearCamera
// 168, WaterCreatureManager_c::Exit 172, RtCharsetCreate
// 176, OS_TimeAccurate 176.
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp dengan
// regex gen_includes.py saat file ini ditulis: sisa
// belum-terklaim 1.697 baris / 1.673 nama unik, klaim
// qualified hanya menutup baris alamatnya; sesudah file ini
// 1.689 baris / 1.665 nama), dipanggil literal di body
// case-nya pada cabang pembentuk badannya:
//   w69_test          test() 0x70BA74
//   w69_raster_masked RwRasterReadMaskedRaster 0x27285C
//   w69_reinstance    _rxOpenGLReinstance 0x2CD6CC
//   w69_water_exit    WaterCreature_c::Exit 0x6B7470
//   w69_path_load     CPathFind::LoadPathFindData(int)
//                     0x3DB474
//   w69_render_end    RenderEnd 0x436E20
//   w69_get_time      _rwgetcurrenttime 0x254A8C
//   w69_render_begin  RenderBegin 0x436C48
//
// Cakupan cabang:
// - test: compare engine+0x210("This is a test", literal
//   sama) tepat 1x per panggilan, return compare diabaikan
//   (0 dan -7).
// - RwRasterReadMaskedRaster: image ada -> create(width,
//   height,0,0), raster ada -> engine+0xB8(raster,image,0)
//   hasil diabaikan, destroy image, return raster; create
//   null -> tanpa engine+0xB8, destroy tetap, return null
//   (dimensi negatif/nol diteruskan); image null -> tanpa
//   create/destroy, return null.
// - _rxOpenGLReinstance: CB null -> return 1 tanpa deref
//   meshHeader; numMeshes=0 -> return 1 tanpa CB; 3 mesh
//   -> CB(object, mesh+i*0x58, dl, 1) berurutan, semua
//   sukses return 1; CB gagal di mesh ke-2 -> return 0,
//   mesh ke-3 tidak disentuh.
// - WaterCreature_c::Exit: RemoveItem(list global,this)
//   lalu AddItem(pool global,this), CWorld::Remove(obj),
//   obj ada -> virtual delete slot 1, m_pObject=null,
//   nNoTempObjects-- ; obj null -> Remove(null) tetap,
//   tanpa delete, decrement wrap 0 -> 65535.
// - LoadPathFindData(int): Suspend, sprintf gString
//   "data\paths\nodes<region>.dat", RwStreamOpen(2,1,
//   gString), overload(stream,region) dengan this sama,
//   RwStreamClose(stream,null) selalu (termasuk stream
//   null), Resume; region 3/-1/123456789.
// - RenderEnd: numTris=0 early return (state decoy utuh);
//   numTris!=0 -> RwIm3DTransform(TempVertexBuffer,
//   numTris*3, g_pMatrix, g_rwFlags), hasil ada ->
//   RenderPrimitive(3)+RwIm3DEnd, hasil null -> tanpa
//   keduanya; counter/ptr direset di kedua jalur,
//   numTris negatif -> count uint32 wrap.
// - _rwgetcurrenttime: time(&t) return diabaikan,
//   ctime(&t) null -> return null tanpa strlen; strlen <
//   (uint32)bufSiz-1 -> strcpy engine + return buffer
//   (termasuk quirk bufSiz=0 threshold wrap), tepat sama
//   -> return null, buffer decoy utuh tanpa strcpy.
// - RenderBegin: g_pMatrix/g_rwFlags/g_pRaster disimpan,
//   counter nol, g_pVertex3d=TempVertexBuffer,
//   RwRenderStateGet(1,&current); current!=raster ->
//   Set(1,raster), current==raster (termasuk null==null)
//   -> tanpa Set.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada di
// salah satu DSO (panggilan langsung / nama slot di luar
// kandidat), setup case terkait gagal eksplisit: klaim
// tidak diturunkan ke bukti state-akhir saja dan simbol
// tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT ke-19 sink wajib + 13 global di
// kedua DSO dan nama slot rev-nya belum terverifikasi
// tanpa run. Integrator: regen cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py. Case yang lulus
// menaikkan tepat simbol daftarnya; tidak ada yang
// verified karena ditulis.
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

namespace wave69 {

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

enum {
    kImageWidth = 0x04,
    kImageHeight = 0x08,
    kMeshNumMeshes = 0x04,
    kMeshStride = 0x58,
    kCreatureObject = 0x10,
    kManagerPool = 0x2400,
    kManagerList = 0x2418,
    kEngineSetRaster = 0xB8,
    kEngineStrcpy = 0x1E0,
    kEngineCompare = 0x210,
    kEngineStrlen = 0x220,
};

struct Fixture {
    alignas(16) unsigned char engine[0x300];
    void* enginePtr = nullptr;
    alignas(16) unsigned char image[0x40];
    alignas(16) unsigned char raster[0x40];
    alignas(16) unsigned char other[0x40];
    alignas(16) unsigned char object[0x40];
    alignas(16) unsigned char meshHeader[0x20];
    alignas(16) unsigned char meshes[4 * kMeshStride];
    alignas(16) unsigned char creature[0x48];
    alignas(16) unsigned char manager[0x2438];
    alignas(16) unsigned char creatureObject[0x40];
    alignas(16) void* vtable[8];
    uint16_t noTempVar = 0;
    alignas(16) unsigned char pathThis[0x40];
    alignas(16) unsigned char stream[0x40];
    alignas(16) char gString[256];
    alignas(16) char name[0x40];
    alignas(16) char mask[0x40];
    alignas(16) char timeBuf[64];
    alignas(16) char ctimeStr[64];
    alignas(16) unsigned char tempVerts[0x40];
    alignas(16) unsigned char matrix[0x40];
    void* pRasterVar = nullptr;
    void* pMatrixVar = nullptr;
    void* pVertexVar = nullptr;
    uint32_t rwFlagsVar = 0;
    int32_t numTrisVar = 0;
    int32_t numVerticesVar = 0;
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
        {F.engine, sizeof F.engine, "ENGINE"},
        {F.image, sizeof F.image, "IMAGE"},
        {F.raster, sizeof F.raster, "RASTER"},
        {F.other, sizeof F.other, "OTHER"},
        {F.object, sizeof F.object, "OBJECT"},
        {F.meshHeader, sizeof F.meshHeader, "MESHHEADER"},
        {F.meshes, sizeof F.meshes, "MESHES"},
        {F.creature, sizeof F.creature, "CREATURE"},
        {F.manager, sizeof F.manager, "MANAGER"},
        {F.creatureObject, sizeof F.creatureObject, "CREATUREOBJ"},
        {reinterpret_cast<const unsigned char*>(F.vtable),
         sizeof F.vtable, "VTABLE"},
        {F.pathThis, sizeof F.pathThis, "PATHTHIS"},
        {F.stream, sizeof F.stream, "STREAM"},
        {reinterpret_cast<const unsigned char*>(F.gString),
         sizeof F.gString, "GSTRING"},
        {reinterpret_cast<const unsigned char*>(F.name),
         sizeof F.name, "NAME"},
        {reinterpret_cast<const unsigned char*>(F.mask),
         sizeof F.mask, "MASK"},
        {reinterpret_cast<const unsigned char*>(F.timeBuf),
         sizeof F.timeBuf, "TIMEBUF"},
        {reinterpret_cast<const unsigned char*>(F.ctimeStr),
         sizeof F.ctimeStr, "CTIMESTR"},
        {F.tempVerts, sizeof F.tempVerts, "TEMPVERTS"},
        {F.matrix, sizeof F.matrix, "MATRIX"},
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
    Queue compareRet;
    Queue readPick;      // 0=null, 1=IMAGE
    Queue rasterPick;    // 0=null, 1=RASTER
    Queue engineSetRet;
    Queue instanceRet;
    Queue streamPick;    // 0=null, 1=STREAM
    Queue transformPick; // 0=null, 1=TEMPVERTS
    Queue currentPick;   // 0=null, 1=RASTER, 2=OTHER
    Queue timeRet;
    Queue ctimePick;     // 0=null, 1=CTIMESTR
    long long timeValue = 0;
};
Preset g_pre;
int g_compareCalls = 0;
void resetRun() {
    g_out.clear();
    g_pre = Preset{};
    g_compareCalls = 0;
}
long long qnext(Queue& q, long long def, std::string& mark) {
    return q.next(def, mark);
}

// ---------------------------------------------------------- perekam
int32_t rec_Compare(const char* a, const char* b) {
    std::string mark;
    long long ret = qnext(g_pre.compareRet, 0, mark);
    ++g_compareCalls;
    out(std::string("engineCompare(") + (a ? a : "null") + "," +
        (b ? b : "null") + ")->" + num(ret) + mark);
    return (int32_t)ret;
}
void* rec_ReadMasked(const char* name, const char* mask) {
    std::string mark;
    long long pick = qnext(g_pre.readPick, 1, mark);
    void* ret = pick == 1 ? (void*)g_fix[g_side].image : nullptr;
    out(std::string("RwImageReadMaskedImage(") +
        (name ? name : "null") + "," + (mask ? mask : "null") +
        ")->" + tagPtr(ret) + mark);
    return ret;
}
void* rec_RasterCreate(int32_t w, int32_t h, int32_t d, int32_t f) {
    std::string mark;
    long long pick = qnext(g_pre.rasterPick, 1, mark);
    void* ret = pick == 1 ? (void*)g_fix[g_side].raster : nullptr;
    out("RwRasterCreate(" + num(w) + "," + num(h) + "," + num(d) +
        "," + num(f) + ")->" + tagPtr(ret) + mark);
    return ret;
}
int32_t rec_EngineSetRaster(void* raster, void* image, int32_t arg) {
    std::string mark;
    long long ret = qnext(g_pre.engineSetRet, 1, mark);
    out("engineSetFromImage(" + tagPtr(raster) + "," +
        tagPtr(image) + "," + num(arg) + ")->" + num(ret) + mark);
    return (int32_t)ret;
}
int32_t rec_ImageDestroy(void* image) {
    out("RwImageDestroy(" + tagPtr(image) + ")");
    return 1;
}
int32_t rec_InstanceCB(void* object, void* mesh, int32_t dl,
                       int32_t re) {
    std::string mark;
    long long ret = qnext(g_pre.instanceRet, 1, mark);
    out("instanceCB(" + tagPtr(object) + "," + tagPtr(mesh) + "," +
        num(dl) + "," + num(re) + ")->" + num(ret) + mark);
    return (int32_t)ret;
}
int32_t rec_RemoveItem(void* list, void* item) {
    out("List_c::RemoveItem(" + tagPtr(list) + "," + tagPtr(item) +
        ")");
    return 1;
}
int32_t rec_AddItem(void* list, void* item) {
    out("List_c::AddItem(" + tagPtr(list) + "," + tagPtr(item) + ")");
    return 1;
}
void rec_WorldRemove(void* entity) {
    out("CWorld::Remove(" + tagPtr(entity) + ")");
}
void rec_DeleteObject(void* self) {
    out("DeleteObject(" + tagPtr(self) + ")");
}
void rec_Decoy(void* p) { out("DECOY(" + tagPtr(p) + ")"); }
void rec_TimerSuspend() { out("CTimer::Suspend()"); }
void rec_TimerResume() { out("CTimer::Resume()"); }
int32_t rec_Sprintf(char* buf, const char* fmt, int32_t arg) {
    int32_t len = std::snprintf(buf, 256, fmt, arg);
    out("sprintf(" + tagPtr(buf) + "," + fmt + "," + num(arg) +
        ")->" + num(len) + " [" + buf + "]");
    return len;
}
void* rec_StreamOpen(int32_t type, int32_t access, const void* name) {
    std::string mark;
    long long pick = qnext(g_pre.streamPick, 1, mark);
    void* ret = pick == 1 ? (void*)g_fix[g_side].stream : nullptr;
    out("RwStreamOpen(" + num(type) + "," + num(access) + "," +
        (name ? static_cast<const char*>(name) : "null") + ")->" +
        tagPtr(ret) + mark);
    return ret;
}
void rec_LoadOverload(void* self, void* stream, int32_t region) {
    out("LoadPathFindData(stream)(" + tagPtr(self) + "," +
        tagPtr(stream) + "," + num(region) + ")");
}
void rec_StreamClose(void* stream, void* arg) {
    out("RwStreamClose(" + tagPtr(stream) + "," + tagPtr(arg) + ")");
}
void* rec_Transform(void* verts, uint32_t count, void* matrix,
                    uint32_t flags) {
    std::string mark;
    long long pick = qnext(g_pre.transformPick, 1, mark);
    void* ret = pick == 1 ? (void*)g_fix[g_side].tempVerts
                           : nullptr;
    out("RwIm3DTransform(" + tagPtr(verts) + "," + unum(count) +
        "," + tagPtr(matrix) + "," + unum(flags) + ")->" +
        tagPtr(ret) + mark);
    return ret;
}
int32_t rec_Primitive(int32_t prim) {
    out("RwIm3DRenderPrimitive(" + num(prim) + ")");
    return 1;
}
int32_t rec_Im3DEnd() {
    out("RwIm3DEnd()");
    return 1;
}
long long rec_Time(long long* t) {
    std::string mark;
    long long ret = qnext(g_pre.timeRet, g_pre.timeValue, mark);
    if (t) *t = g_pre.timeValue;
    out(std::string("time(") + (t ? "ptr" : "null") + ")->" +
        num(ret) + mark);
    return ret;
}
char* rec_Ctime(long long* t) {
    std::string mark;
    long long pick = qnext(g_pre.ctimePick, 1, mark);
    char* ret = pick == 1 ? g_fix[g_side].ctimeStr : nullptr;
    out("ctime(" + num(t ? *t : -1) + ")->" + tagPtr(ret) + mark);
    return ret;
}
uint32_t rec_Strlen(const char* s) {
    uint32_t len = s ? (uint32_t)std::strlen(s) : 0;
    out(std::string("engineStrlen(") + (s ? s : "null") + ")->" +
        unum(len));
    return len;
}
char* rec_Strcpy(char* dst, const char* src) {
    out("engineStrcpy(" + tagPtr(dst) + "," +
        (src ? src : "null") + ")");
    if (dst && src) std::strcpy(dst, src);
    return dst;
}
int32_t rec_RenderStateGet(int32_t state, void** value) {
    std::string mark;
    long long pick = qnext(g_pre.currentPick, 0, mark);
    void* cur = pick == 1 ? (void*)g_fix[g_side].raster
                : pick == 2 ? (void*)g_fix[g_side].other
                            : nullptr;
    if (value) *value = cur;
    out("RwRenderStateGet(" + num(state) + ")->" + tagPtr(cur) +
        mark);
    return 1;
}
int32_t rec_RenderStateSet(int32_t state, void* value) {
    out("RwRenderStateSet(" + num(state) + "," + tagPtr(value) +
        ")");
    return 1;
}

void seedBase(int side) {
    g_side = side;
    Fixture& F = g_fix[side];
    std::memset(static_cast<void*>(&F), 0x5A, sizeof F);
    F.enginePtr = F.engine;
    wr<void*>(F.engine, kEngineCompare,
              reinterpret_cast<void*>(&rec_Compare));
    wr<void*>(F.engine, kEngineSetRaster,
              reinterpret_cast<void*>(&rec_EngineSetRaster));
    wr<void*>(F.engine, kEngineStrlen,
              reinterpret_cast<void*>(&rec_Strlen));
    wr<void*>(F.engine, kEngineStrcpy,
              reinterpret_cast<void*>(&rec_Strcpy));
    wr<int32_t>(F.image, kImageWidth, 64);
    wr<int32_t>(F.image, kImageHeight, 32);
    wr<uint16_t>(F.meshHeader, kMeshNumMeshes, 3);
    wr<void*>(F.creature, kCreatureObject, F.creatureObject);
    for (int i = 0; i < 8; ++i)
        F.vtable[i] = reinterpret_cast<void*>(&rec_Decoy);
    F.vtable[1] = reinterpret_cast<void*>(&rec_DeleteObject);
    wr<void*>(F.creatureObject, 0, F.vtable);
    F.noTempVar = 5;
    std::strcpy(F.gString, "DECOY");
    std::strcpy(F.name, "foo.png");
    std::strcpy(F.mask, "mask.png");
    std::strcpy(F.timeBuf, "DECOYBUF");
    std::strcpy(F.ctimeStr, "abc");
    F.pRasterVar = F.other;
    F.pMatrixVar = F.matrix;
    F.pVertexVar = F.other;
    F.rwFlagsVar = 0x1234;
    F.numTrisVar = 7;
    F.numVerticesVar = 21;
}

std::string renderState(int side) {
    Fixture& F = g_fix[side];
    return "render(raster=" + tagPtr(F.pRasterVar) +
           ",matrix=" + tagPtr(F.pMatrixVar) +
           ",vertex=" + tagPtr(F.pVertexVar) +
           ",flags=" + unum(F.rwFlagsVar) +
           ",tris=" + num(F.numTrisVar) +
           ",verts=" + num(F.numVerticesVar) + ")";
}
std::string waterState(int side) {
    Fixture& F = g_fix[side];
    return "water(obj=" +
           tagPtr(rd<void*>(F.creature, kCreatureObject)) +
           ",count=" + unum(F.noTempVar) + ")";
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

constexpr uint32_t kM_test = 1u << 0;
constexpr uint32_t kM_raster = 1u << 1;
constexpr uint32_t kM_reinstance = 1u << 2;
constexpr uint32_t kM_water = 1u << 3;
constexpr uint32_t kM_path = 1u << 4;
constexpr uint32_t kM_renderEnd = 1u << 5;
constexpr uint32_t kM_time = 1u << 6;
constexpr uint32_t kM_renderBegin = 1u << 7;

struct Sink {
    const char* name;
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_Z22RwImageReadMaskedImagePKcS0_",
     reinterpret_cast<void*>(&rec_ReadMasked), kM_raster},
    {"_Z14RwRasterCreateiiii",
     reinterpret_cast<void*>(&rec_RasterCreate), kM_raster},
    {"_Z14RwImageDestroyP7RwImage",
     reinterpret_cast<void*>(&rec_ImageDestroy), kM_raster},
    {"_ZN6List_c10RemoveItemEP10ListItem_c",
     reinterpret_cast<void*>(&rec_RemoveItem), kM_water},
    {"_ZN6List_c7AddItemEP10ListItem_c",
     reinterpret_cast<void*>(&rec_AddItem), kM_water},
    {"_ZN6CWorld6RemoveEP7CEntity",
     reinterpret_cast<void*>(&rec_WorldRemove), kM_water},
    {"_ZN6CTimer7SuspendEv",
     reinterpret_cast<void*>(&rec_TimerSuspend), kM_path},
    {"_ZN6CTimer6ResumeEv",
     reinterpret_cast<void*>(&rec_TimerResume), kM_path},
    {"sprintf", reinterpret_cast<void*>(&rec_Sprintf), kM_path},
    {"_Z12RwStreamOpen12RwStreamType18RwStreamAccessTypePKv",
     reinterpret_cast<void*>(&rec_StreamOpen), kM_path},
    {"_ZN9CPathFind16LoadPathFindDataEP8RwStreami",
     reinterpret_cast<void*>(&rec_LoadOverload), kM_path},
    {"_Z13RwStreamCloseP8RwStreamPv",
     reinterpret_cast<void*>(&rec_StreamClose), kM_path},
    {"_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj",
     reinterpret_cast<void*>(&rec_Transform), kM_renderEnd},
    {"_Z21RwIm3DRenderPrimitive15RwPrimitiveType",
     reinterpret_cast<void*>(&rec_Primitive), kM_renderEnd},
    {"_Z9RwIm3DEndv", reinterpret_cast<void*>(&rec_Im3DEnd),
     kM_renderEnd},
    {"time", reinterpret_cast<void*>(&rec_Time), kM_time},
    {"ctime", reinterpret_cast<void*>(&rec_Ctime), kM_time},
    {"_Z16RwRenderStateGet13RwRenderStatePv",
     reinterpret_cast<void*>(&rec_RenderStateGet), kM_renderBegin},
    {"_Z16RwRenderStateSet13RwRenderStatePv",
     reinterpret_cast<void*>(&rec_RenderStateSet), kM_renderBegin},
};

using VoidFn = void (*)();
using RasterFn = void* (*)(const char*, const char*);
using InstanceCB = int32_t (*)(void*, void*, int32_t, int32_t);
using ReinstanceFn = int32_t (*)(void*, void*, void*, int32_t,
                                 InstanceCB);
using ThisFn = void (*)(void*);
using PathFn = void (*)(void*, int32_t);
using TimeFn = char* (*)(char*, int32_t);
using BeginFn = void (*)(void*, void*, uint32_t);
struct Fns {
    VoidFn test[2];
    RasterFn rasterMasked[2];
    ReinstanceFn reinstance[2];
    ThisFn waterExit[2];
    PathFn pathLoad[2];
    VoidFn renderEnd[2];
    TimeFn getTime[2];
    BeginFn renderBegin[2];
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_Z4testv", f.test[0], f.test[1]) ||
        !c.pair("_Z24RwRasterReadMaskedRasterPKcS0_",
                f.rasterMasked[0], f.rasterMasked[1]) ||
        !c.pair("_Z19_rxOpenGLReinstancePvPK12RpMeshHeaderP24"
                "RxOpenGLMeshInstanceDataiPFiS_S4_iiE",
                f.reinstance[0], f.reinstance[1]) ||
        !c.pair("_ZN15WaterCreature_c4ExitEv", f.waterExit[0],
                f.waterExit[1]) ||
        !c.pair("_ZN9CPathFind16LoadPathFindDataEi", f.pathLoad[0],
                f.pathLoad[1]) ||
        !c.pair("_Z9RenderEndv", f.renderEnd[0], f.renderEnd[1]) ||
        !c.pair("_Z17_rwgetcurrenttimePci", f.getTime[0],
                f.getTime[1]) ||
        !c.pair("_Z11RenderBeginP8RwRasterP11RwMatrixTagj",
                f.renderBegin[0], f.renderBegin[1]))
        return false;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = reinterpret_cast<void*>(f.test[side]);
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
                    (std::string("w69 slot GOT ") +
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
            // Variabel pointer: slot menunjuk storage
            // variabel fabrikasi (isinya blok engine).
            {"RwEngineInstance", (void*)&g_fix[side].enginePtr,
             kM_test | kM_raster | kM_time},
            // Object/array: slot menunjuk basis fabrikasi.
            {"g_waterCreatureMan", (void*)g_fix[side].manager,
             kM_water},
            {"_ZN7CObject14nNoTempObjectsE",
             (void*)&g_fix[side].noTempVar, kM_water},
            {"gString", (void*)g_fix[side].gString, kM_path},
            {"TempVertexBuffer", (void*)g_fix[side].tempVerts,
             kM_renderEnd | kM_renderBegin},
            {"g_pRaster", (void*)&g_fix[side].pRasterVar,
             kM_renderBegin},
            {"g_pMatrix", (void*)&g_fix[side].pMatrixVar,
             kM_renderEnd | kM_renderBegin},
            {"g_pVertex3d", (void*)&g_fix[side].pVertexVar,
             kM_renderEnd | kM_renderBegin},
            {"g_rwFlags", (void*)&g_fix[side].rwFlagsVar,
             kM_renderEnd | kM_renderBegin},
            {"g_numTris", (void*)&g_fix[side].numTrisVar,
             kM_renderEnd | kM_renderBegin},
            {"g_numVertices", (void*)&g_fix[side].numVerticesVar,
             kM_renderEnd | kM_renderBegin},
        };
        for (const Global& g : globals) {
            if (!(g.mask & want)) continue;
            bool found = false;
            if (side)
                patchSlots(side, std::string("rev_") + g.name,
                           g.value, found);
            patchSlots(side, g.name, g.value, found);
            c.check(found,
                    (std::string("w69 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w69 GOT patch sink+global sisa-kecil");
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

} // namespace wave69

// ------------------------------------------------------------- cases
DT_TEST(wave69, w69_test, "_Z4testv") {
    using namespace wave69;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_test)) return;
    script(c,
           {"engineCompare(This is a test,This is a test)->0",
            "calls=1",
            "engineCompare(This is a test,This is a test)->-7",
            "calls=2"},
           {"BADPTR", "calls=3"},
           "w69 test compare sekali return diabaikan",
           [&](int side) {
               g_pre.compareRet.set({0, -7});
               f.test[side]();
               out("calls=" + num(g_compareCalls));
               f.test[side]();
               out("calls=" + num(g_compareCalls));
           });
}

DT_TEST(wave69, w69_raster_masked,
        "_Z24RwRasterReadMaskedRasterPKcS0_") {
    using namespace wave69;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_raster)) return;
    script(c,
           {"RwImageReadMaskedImage(foo.png,mask.png)->IMAGE",
            "RwRasterCreate(64,32,0,0)->RASTER",
            "engineSetFromImage(RASTER,IMAGE,0)->0",
            "RwImageDestroy(IMAGE)", "ret=RASTER"},
           {"BADPTR"}, "w69 raster masked sukses set hasil diabaikan",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.readPick.set({1});
               g_pre.rasterPick.set({1});
               g_pre.engineSetRet.set({0});
               out("ret=" +
                   tagPtr(f.rasterMasked[side](F.name, F.mask)));
           });
    script(c,
           {"RwRasterCreate(-3,0,0,0)->null",
            "RwImageDestroy(IMAGE)", "ret=null"},
           {"engineSetFromImage"},
           "w69 raster create null tanpa set destroy tetap",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.image, kImageWidth, -3);
               wr<int32_t>(F.image, kImageHeight, 0);
               g_pre.readPick.set({1});
               g_pre.rasterPick.set({0});
               out("ret=" +
                   tagPtr(f.rasterMasked[side](F.name, F.mask)));
           });
    script(c,
           {"RwImageReadMaskedImage(foo.png,mask.png)->null",
            "ret=null"},
           {"RwRasterCreate", "RwImageDestroy", "engineSetFromImage"},
           "w69 raster image null langsung null",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.readPick.set({0});
               out("ret=" +
                   tagPtr(f.rasterMasked[side](F.name, F.mask)));
           });
}

DT_TEST(wave69, w69_reinstance,
        "_Z19_rxOpenGLReinstancePvPK12RpMeshHeaderP24RxOpenGLMeshInstanceDataiPFiS_S4_iiE") {
    using namespace wave69;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_reinstance)) return;
    script(c,
           {"instanceCB(OBJECT,MESHES,7,1)->1",
            "instanceCB(OBJECT,MESHES+0x58,7,1)->1",
            "instanceCB(OBJECT,MESHES+0xb0,7,1)->1", "ret=1"},
           {"MESHES+0x108", "BADPTR"},
           "w69 reinstance tiga mesh stride 0x58",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.instanceRet.set({1, 1, 1});
               out("ret=" + num(f.reinstance[side](
                                F.object, F.meshHeader, F.meshes, 7,
                                &rec_InstanceCB)));
           });
    script(c,
           {"instanceCB(OBJECT,MESHES,0,1)->1",
            "instanceCB(OBJECT,MESHES+0x58,0,1)->0", "ret=0"},
           {"MESHES+0xb0"},
           "w69 reinstance cb gagal berhenti",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.instanceRet.set({1, 0, 1});
               out("ret=" + num(f.reinstance[side](
                                F.object, F.meshHeader, F.meshes, 0,
                                &rec_InstanceCB)));
           });
    script(c, {"ret=1", "ret2=1"}, {"instanceCB"},
           "w69 reinstance cb null dan numMeshes nol",
           [&](int side) {
               Fixture& F = g_fix[side];
               out("ret=" + num(f.reinstance[side](
                                F.object, nullptr, F.meshes, 1,
                                nullptr)));
               wr<uint16_t>(F.meshHeader, kMeshNumMeshes, 0);
               out("ret2=" + num(f.reinstance[side](
                                 F.object, F.meshHeader, F.meshes, 1,
                                 &rec_InstanceCB)));
           });
}

DT_TEST(wave69, w69_water_exit, "_ZN15WaterCreature_c4ExitEv") {
    using namespace wave69;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_water)) return;
    script(c,
           {"List_c::RemoveItem(MANAGER+0x2418,CREATURE)",
            "List_c::AddItem(MANAGER+0x2400,CREATURE)",
            "CWorld::Remove(CREATUREOBJ)",
            "DeleteObject(CREATUREOBJ)",
            "water(obj=null,count=4)"},
           {"DECOY", "BADPTR"},
           "w69 water exit urutan delete decrement",
           [&](int side) {
               f.waterExit[side](g_fix[side].creature);
               out(waterState(side));
           });
    script(c,
           {"List_c::RemoveItem(MANAGER+0x2418,CREATURE)",
            "CWorld::Remove(null)",
            "water(obj=null,count=65535)"},
           {"DeleteObject", "DECOY"},
           "w69 water exit obj null decrement wrap",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.creature, kCreatureObject, nullptr);
               F.noTempVar = 0;
               f.waterExit[side](F.creature);
               out(waterState(side));
           });
}

DT_TEST(wave69, w69_path_load,
        "_ZN9CPathFind16LoadPathFindDataEi") {
    using namespace wave69;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_path)) return;
    script(c,
           {"CTimer::Suspend()",
            "[data\\paths\\nodes3.dat]",
            "RwStreamOpen(2,1,data\\paths\\nodes3.dat)->STREAM",
            "LoadPathFindData(stream)(PATHTHIS,STREAM,3)",
            "RwStreamClose(STREAM,null)", "CTimer::Resume()",
            "gString=data\\paths\\nodes3.dat"},
           {"DECOY", "BADPTR"},
           "w69 path load region tiga stream ada",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.streamPick.set({1});
               f.pathLoad[side](F.pathThis, 3);
               out(std::string("gString=") + F.gString);
           });
    script(c,
           {"[data\\paths\\nodes-1.dat]",
            "RwStreamOpen(2,1,data\\paths\\nodes-1.dat)->null",
            "LoadPathFindData(stream)(PATHTHIS,null,-1)",
            "RwStreamClose(null,null)", "CTimer::Resume()"},
           {"STREAM)"},
           "w69 path load stream null close tetap",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.streamPick.set({0});
               f.pathLoad[side](F.pathThis, -1);
           });
    script(c,
           {"[data\\paths\\nodes123456789.dat]",
            "LoadPathFindData(stream)(PATHTHIS,STREAM,123456789)"},
           {}, "w69 path load region besar",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.streamPick.set({1});
               f.pathLoad[side](F.pathThis, 123456789);
           });
}

DT_TEST(wave69, w69_render_end, "_Z9RenderEndv") {
    using namespace wave69;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_renderEnd)) return;
    script(c,
           {"RwIm3DTransform(TEMPVERTS,6,MATRIX,4660)->TEMPVERTS",
            "RwIm3DRenderPrimitive(3)", "RwIm3DEnd()",
            "render(raster=OTHER,matrix=MATRIX,vertex=TEMPVERTS,"
            "flags=4660,tris=0,verts=0)"},
           {"BADPTR"}, "w69 render end flush sukses reset",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.numTrisVar = 2;
               g_pre.transformPick.set({1});
               f.renderEnd[side]();
               out(renderState(side));
           });
    script(c,
           {"RwIm3DTransform(TEMPVERTS,9,MATRIX,4660)->null",
            "tris=0,verts=0"},
           {"RwIm3DRenderPrimitive", "RwIm3DEnd"},
           "w69 render end transform null reset tetap",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.numTrisVar = 3;
               g_pre.transformPick.set({0});
               f.renderEnd[side]();
               out(renderState(side));
           });
    script(c,
           {"render(raster=OTHER,matrix=MATRIX,vertex=OTHER,"
            "flags=4660,tris=0,verts=21)"},
           {"RwIm3DTransform"},
           "w69 render end nol early return decoy utuh",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.numTrisVar = 0;
               f.renderEnd[side]();
               out(renderState(side));
           });
    script(c,
           {"RwIm3DTransform(TEMPVERTS,4294967290,MATRIX,4660)"
            "->TEMPVERTS",
            "tris=0,verts=0"},
           {}, "w69 render end tris negatif count wrap",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.numTrisVar = -2;
               g_pre.transformPick.set({1});
               f.renderEnd[side]();
               out(renderState(side));
           });
}

DT_TEST(wave69, w69_get_time, "_Z17_rwgetcurrenttimePci") {
    using namespace wave69;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_time)) return;
    script(c,
           {"time(ptr)->-1", "ctime(1700000000)->CTIMESTR",
            "engineStrlen(abc)->3", "engineStrcpy(TIMEBUF,abc)",
            "ret=TIMEBUF", "buf=abc"},
           {"DECOYBUF"},
           "w69 gettime muat copy return buffer time diabaikan",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.timeValue = 1700000000LL;
               g_pre.timeRet.set({-1});
               g_pre.ctimePick.set({1});
               out("ret=" + tagPtr(f.getTime[side](F.timeBuf, 5)));
               out(std::string("buf=") + F.timeBuf);
           });
    script(c,
           {"engineStrlen(abc)->3", "ret=null", "buf=DECOYBUF"},
           {"engineStrcpy"},
           "w69 gettime tepat sama gagal decoy utuh",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.timeValue = 42;
               g_pre.ctimePick.set({1});
               out("ret=" + tagPtr(f.getTime[side](F.timeBuf, 4)));
               out(std::string("buf=") + F.timeBuf);
           });
    script(c, {"ctime(42)->null", "ret=null", "buf=DECOYBUF"},
           {"engineStrlen", "engineStrcpy"},
           "w69 gettime ctime null tanpa strlen",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.timeValue = 42;
               g_pre.ctimePick.set({0});
               out("ret=" + tagPtr(f.getTime[side](F.timeBuf, 64)));
               out(std::string("buf=") + F.timeBuf);
           });
    script(c,
           {"engineStrcpy(TIMEBUF,abc)", "ret=TIMEBUF", "buf=abc"},
           {"DECOYBUF"},
           "w69 gettime bufSiz nol threshold wrap copy",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.timeValue = 42;
               g_pre.ctimePick.set({1});
               out("ret=" + tagPtr(f.getTime[side](F.timeBuf, 0)));
               out(std::string("buf=") + F.timeBuf);
           });
}

DT_TEST(wave69, w69_render_begin,
        "_Z11RenderBeginP8RwRasterP11RwMatrixTagj") {
    using namespace wave69;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_renderBegin)) return;
    script(c,
           {"RwRenderStateGet(1)->OTHER",
            "RwRenderStateSet(1,RASTER)",
            "render(raster=RASTER,matrix=MATRIX,vertex=TEMPVERTS,"
            "flags=9,tris=0,verts=0)"},
           {"BADPTR"}, "w69 render begin current beda set",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.currentPick.set({2});
               f.renderBegin[side](F.raster, F.matrix, 9);
               out(renderState(side));
           });
    script(c,
           {"RwRenderStateGet(1)->RASTER",
            "render(raster=RASTER,matrix=null,vertex=TEMPVERTS,"
            "flags=0,tris=0,verts=0)"},
           {"RwRenderStateSet"},
           "w69 render begin current sama tanpa set",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.currentPick.set({1});
               f.renderBegin[side](F.raster, nullptr, 0);
               out(renderState(side));
           });
    script(c,
           {"RwRenderStateGet(1)->null",
            "render(raster=null,matrix=MATRIX,vertex=TEMPVERTS,"
            "flags=4294967295,tris=0,verts=0)"},
           {"RwRenderStateSet"},
           "w69 render begin raster null current null tanpa set",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.currentPick.set({0});
               f.renderBegin[side](nullptr, F.matrix, 0xFFFFFFFFu);
               out(renderState(side));
           });
}
