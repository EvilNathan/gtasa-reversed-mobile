// Differential A/B wave 71: upgrade parsial gelombang 41 --
// cluster sisa kecil lintas slice termurah berikutnya
// (8 simbol, 1480 byte: WaterCreatureManager_c::Exit,
// RtCharsetCreate, OS_TimeAccurate,
// CMissionTextOffsets::Load,
// CUpsideDownCarCheck::IsCarUpsideDown(int), OS_TimeMS,
// CPopulation::ManageDummy, CBugstarInterface::RecvData).
// HEAD 204d783 (wave70), verified 12.636/18.265.
//
// Asal parsial: proposals/pedvehicle/10-groups-scanners.md
// memberi WaterCreatureManager_c::Exit parsial (pool
// creature + world); proposals/renderware/
// skin-hanim-tools.md memberi RtCharsetCreate P;
// proposals/library2/01-oswrapper-core.md +
// fclass/oswrapper-android.md memberi OS_TimeAccurate
// parsial (jam dinding/JNI); proposals/saveloadetc/
// 07-entity-collision-misc-population.md +
// pedvehicle/09-population-decision.md memberi
// CPopulation::ManageDummy parsial (jalur convert tidak
// dicakup). CMissionTextOffsets::Load,
// CUpsideDownCarCheck::IsCarUpsideDown(int), OS_TimeMS dan
// CBugstarInterface::RecvData tidak punya tier proposal
// terdeteksi: badan reversed-nya hanya menyentuh
// Read_old + object (Core/MissionTextOffsets.cpp), pool
// kendaraan global + vtable kendaraan
// (Control/UpsideDownCarCheck.cpp), inti AccurateNow yang
// sama dengan OS_TimeAccurate (L42AndMisc.cpp), resp.
// vtable network + operator new[]/delete
// (Bugstar/BugstarInterface.cpp), jadi alasan parsialnya
// adalah state global/sink yang sama. Semua alasan itu
// gugur dengan perekam GOT pola wave37-70: 19 sink wajib
// diganti perekam preset/queue lewat slot GOT di kedua
// DSO (kandidat nama mangled ledger + awalan "rev_" untuk
// sisi rev; gettimeofday/malloc/free/_Znam/_ZdlPv adalah
// nama yang sama di kedua DSO; semua slot yang ditemukan
// dipatch) dan 5 global data (g_waterCreatureMan sebagai
// basis manager global, CObject::nNoTempObjects sebagai
// variabel uint16, _rtgBuffer sebagai basis buffer,
// base_time sebagai variabel double,
// CPools::ms_pVehiclePool sebagai variabel pointer,
// CGame::currArea sebagai variabel uint32 -- enam
// sebenarnya, dihitung ulang di bawah) dialihkan lewat
// slot GOT-nya ke storage fabrikasi per sisi. Setup per
// case hanya mematch sink/global mask case itu, jadi slot
// yang hilang hanya menggagalkan case terkait. Klaim
// tetap hanya simbol yang dipanggil literal pada cabang
// pembentuk badannya; RtCharsetSetColors yang di-inline/
// dipanggil internal oleh RtCharsetCreate di kedua sisi
// TIDAK diklaim terpisah, tetapi perilakunya (flush,
// image, palette, ekspansi glyph) teramati lewat badan
// Create. Tidak ada creature/texture/jam/file/kendaraan/
// dummy/network hidup: semua yang disentuh badan adalah
// log perekam + storage fabrikasi (creature
// m_prev+0x00/m_next+0x08/m_pObject+0x10, list
// head+0x00/tail+0x08/count+0x10, manager pool+0x2400/
// list+0x2418, image stride+0x10/cpPixels+0x18/
// palette+0x20, _rtgBuffer initialised+0x00/charSet+0x08,
// offsets entries+0x000/NumberOfEntries+0x960, pool
// storage+0x00, kendaraan type+0x734/mat+0x18/
// bikeWheels+0xA08/autoWheels+0xB94 stride 0xC68,
// matrix zz+0x28, dummy flags+0x28/model+0x32/area+0x4B,
// bugstar network+0x08/socket+0x14, vtable network
// RecvBytes slot 5, vtable object deleting-dtor slot 1,
// vtable kendaraan CanPedStepOutCar slot 58).
// Semantik perekam yang memutasi dinyatakan eksplisit:
// List_c RemoveItem/AddItem/RemoveAll menjalankan
// semantik list reversed-nya (unlink tanpa membersihkan
// link item, prepend, zero; return count lama resp. 0),
// RwImageAllocatePixels memasang stride/cpPixels/palette
// fabrikasi, gettimeofday menulis tv preset,
// CFileMgr::Read_old menulis pola byte preset,
// RecvBytes menulis word/payload preset (termasuk quirk
// payload menimpa variabel pointer pemanggil),
// operator new[] mengembalikan buffer fabrikasi;
// perekam lain hanya mencatat / mengembalikan queue
// preset. Perilaku di seberang sink (isi list/texture/
// jam/file/kendaraan/network sungguhan) bukan badan
// fungsi-fungsi ini dan tidak diklaim; model-check
// hadir+absen per skrip memastikan kedua sisi yang
// sama-sama no-op/gagal seeding tidak lulus diam-diam.
// Statik AccurateNow (last_current_time/lastPrint) tidak
// dialihkan: tiap skrip waktu mulai dengan panggilan
// tv_usec sah yang menetapkan last_current_time, jadi
// cabang tv_usec tak sah sesudahnya deterministik tanpa
// mengklaim nilai awal statik; lastPrint tak teramati
// dan tidak diklaim.
//
// Ditolak: seluruh daftar hindari wave39-70 tetap
// (CCheat, NVEvent, RwIm2D/CFont, jpeg, deflate,
// png_image, mpg123, OpenAL/OAL, NvAPK, RQ,
// CdStream/CStreaming, EmuRenderTarget/barstate/
// ImplShader/EmuShader/ES2Shader, InteriorShop/
// BreakObject/clouds/fluff, Rs*/skeleton, baintogl,
// RQES2, CGlass/C3dMarkers/CMirrors, im3dpipe, callback
// traversal Clump/Ped/Models, CustomBuilding,
// RwRenderState, OpenGLLights, CShadowCamera/
// RealTimeShadow/specialfx, TextureDatabaseRuntime/
// Entry, PlantMgr/PostEffects/WaterLevel, Grass,
// CarPlate, CFileLoader, CAEAudioHardware, p2core,
// ProcObjects, MP3Bank, AEStream, ColStore/IplStore,
// Shopping, D0, CRope/CRopes, CCollision, CAEPedSpeech,
// Interior_c/Group, CPlayerInfo, Fire/Projectile/
// Coronas/InteriorOffice, Events/Main/Entity/Renderer/
// World, HandObject/PedModelInfo/ClumpLoad/Roadsign/
// MobileMenu, nested Init/Fx Init, loader Init_overlay,
// sisa CObject/CCarCtrl/CCamera/CCam/CVehicleModelInfo/
// Models/Vehicle/Audio/Radio besar, LoadPathSplines,
// CWeapon/CShadows/CPhysical/CAEVehicleAudioEntity
// mahal, CopyObjectsCB, DoFade/AppEvent/Pump/
// TemporaryFPS, MaterialUpdateUVAnimCB, LoadPedStats,
// CloseFile gate, SurfaceInfos/UserDisplay/FileMgrInit/
// PedStatsInit, GetNearestDistance, SetupLighting,
// LoadIniFile/PlaceNameProcess, Render_BeforeClouds,
// PlayerSkin/Skidmarks Shutdown gate, RemoveRefsForAtomic,
// ShCam CB, DeleteMarkerObject,
// customCarPipelineSetupAtomicCB, cBuoyancy D2,
// on_dlclose/atexit, rwOpenGLRasterRender wrapper,
// GetModelFromName, emu_*, RenderQueue,
// rwRenderPipelineClose, OS_DebugBreak, nv_set_attrib,
// PerformanceWarning, textureCompare, MoveTexturesCB,
// NVCompressFlush gate, TheGame/Render2dStuffAfterFade,
// ResetEnvMap/SetReflMap/SetEnvMapTexture,
// SetCustomCarPlate/SetupClump, StopThread/UnlockLists/
// android_start_playback/null_start_playback/aluHandle/
// SetRTPriority, Java WarMedia/JNI, InitializeShaderCloset,
// Interior_c::Furnish, SurfaceInfos Init,
// setMatColourAndTextureCB, RenderMenus/InitialiseGame,
// DoRWStuffEndOfFrame, Menu/FlowScreen OnBack, Entity
// UpdateRpHAnim, StalacAlloc gate, PedModelInfo SetClump,
// SpecialFX Shutdown, BrightLights/ShinyTexts,
// Im3DDestroyPlatform, DrawStored, CLines, rxPipelineClose,
// UseReducedMaterialListCB, Im2DRenderQuad,
// android_sigaction, RpClumpGtaCancelStream,
// BreakableDestructor, IdleCam Run, ComputePedToFlee,
// RwGrabScreen, CdStreamSync/ProcSurfaceInfo, EventHandler/
// IsOnScreen/NVThreadSpawnJNI/global_array_dtor,
// PlayerSkin/Projectile, Breakable/CheckForPump/
// SetTargetCoords, CFire/UserDisplay/OALBuffer,
// RenderBuffer, CPed CreateDeadPedMoney/tr_tally).
// Pembanding termurah dinilai ulang dari ledger: sesudah
// wave70 tidak ada class >=8 sisa di luar daftar hindari,
// jadi cluster lintas slice 8 simbol terkecil yang jujur
// adalah cluster ini 8/1480
// (172+176+176+188+188+192+192+196). Yang setara/lebih
// kecil di antara anggotanya ditolak satu-satu:
// CAEAudioHardware/CEscalator(fluff)/CFileLoader/CFont/
// CWeapon/CdStream/Interior_c/NVEvent/RQ 172, CCoronas/
// CustomBuilding/EventHandler/CFileLoader/D0/HasLoadTask
// (MP3Bank)/RQ 176, CCheat/CCollision/CRenderer/
// CSpecialFX/CVehicle/EmuShader/NVEvent 180,
// CShadowCamera/FurnitureManager Init/PluginAttach(Main)/
// TextureDatabaseEntry/PlantMgr/emu/jpeg 184,
// CAEAudioHardware/CustomCarEnvMap/CPostEffects/Shopping/
// CStreaming/RxPipelineExecute(p2core)/global-dtor/
// opensl(OpenAL)/jpeg 188, EventHandler/CFileLoader/
// CGlass/CWorld/FileWriteEndian(texdb) 192,
// CustomBuilding/CEventKnockOffBike(Events)/
// DestroyVehicleAndDriverAndPassengers(Vehicle)/
// StartThread(OpenAL) 196; CKeyArray::Load 196 setara
// CBugstarInterface::RecvData dan jadi kandidat
// berikutnya bersama CEventHandler 192 yang ditolak di
// atas. Berikutnya sesudah cluster ini:
// CKeyArray::Load 196, CTrainNode::
// GetLightingFromCollision 200,
// CVisibilityPlugins::CalculateFadingAtomicAlpha 200.
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp
// dengan regex gen_includes.py saat file ini ditulis:
// sisa belum-terklaim 1.681 baris / 1.657 nama unik,
// klaim qualified hanya menutup baris alamatnya; sesudah
// file ini 1.673 baris / 1.649 nama), dipanggil literal
// di body case-nya pada cabang pembentuk badannya:
//   w71_water_exit  WaterCreatureManager_c::Exit
//                   0x6B7FEC
//   w71_charset     RtCharsetCreate 0x28AC78
//   w71_time_acc    OS_TimeAccurate 0x31FA84
//   w71_mission     CMissionTextOffsets::Load 0x66D2A8
//   w71_upside      CUpsideDownCarCheck::
//                   IsCarUpsideDown(int) 0x3F0A08
//   w71_time_ms     OS_TimeMS 0x321F68
//   w71_manage_dummy CPopulation::ManageDummy 0x5CD784
//   w71_bug_recv    CBugstarInterface::RecvData
//                   0x49E42C
//
// Cakupan cabang:
// - Exit: list kosong hanya RemoveAll pool `this`;
//   dua creature: RemoveItem/AddItem pada list/pool
//   GLOBAL (bukan `this`), CWorld::Remove selalu
//   (termasuk object null), delete hanya object
//   non-null, m_pObject dinullkan, nNoTempObjects--
//   per creature termasuk yang null, pool `this`
//   di-RemoveAll terakhir, urutan prepend pool global.
// - RtCharsetCreate: fore/back null -> _rwerror
//   (0x80000016) + RwErrorSet{0,code}, null; raster
//   create null -> null; sukses: flush hanya bila
//   _rtgBuffer targeted, image 128x128x8, palette
//   [back,fore], ekspansi 91 glyph LSB-first tile 9x15
//   stride perekam 160 (2.439 bit set + celah stale =
//   10.634 byte nonzero), SetFromImage, ImageDestroy,
//   return raster; alloc gagal dan image-create gagal
//   -> flush-if-target lagi + RasterDestroy + null.
// - OS_TimeAccurate: current-base_time, tv_usec sah
//   termasuk tepat 1000000, tv_usec >1000000 dan
//   negatif memakai frac(last)+0.00033 berurutan,
//   return gettimeofday diabaikan.
// - CMissionTextOffsets::Load: entries=size/12,
//   Read_old(file,this,entries*12) hasil diabaikan,
//   *offset += entries*12 (sisa size%12 dibuang),
//   NumberOfEntries=(uint16)entries disimpan terakhir
//   termasuk overrun 201 entri menimpa field itu;
//   argumen trailing diabaikan. Entries >0xFFFF hang
//   di asli dan tidak diuji.
// - IsCarUpsideDown(int): index=carId>>8 (byte rendah
//   diabaikan), `this` null tidak disentuh, zz<0
//   lolos tanpa syarat roda, 0<=zz<0.3 butuh roda
//   kontak <4 (automobile +0xB94, bike +0xA08, tipe
//   lain roda=0 quirk), zz tepat 0.3 dan NaN gagal,
//   CanPedStepOutCar(false) hanya bit rendahnya
//   (return 3 lolos, 2 gagal), tanpa panggilan vtable
//   pada jalur gagal geometri.
// - OS_TimeMS: Fcvtzu(AccurateNow*1000) trunc,
//   cabang tv_usec tak sah, negatif -> 0, >uint32 ->
//   saturasi 4294967295.
// - ManageDummy: area !=13 dan !=currArea berhenti,
//   bit flags 0x80 mati berhenti, area 13/currArea +
//   bit menyala + jarak matrix < FindDummyDistForModel
//   -> ConvertToRealObject(dummy) perekam; jarak tepat
//   ambang dan NaN tidak convert. Isi convert bukan
//   badan fungsi ini dan tidak diklaim.
// - RecvData: word pertama 0 -> output utuh; nonzero
//   -> new[](size), *size=size, payload ditulis ke
//   `data` sendiri (menimpa variabel pointer, quirk),
//   word ekor 0 membiarkan hasil, word ekor nonzero
//   -> operator delete(*data) bila non-null lalu
//   *data=null,*size=0; hasil RecvBytes diabaikan.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada di
// salah satu DSO (panggilan langsung / nama slot di luar
// kandidat), setup case terkait gagal eksplisit: klaim
// tidak diturunkan ke bukti state-akhir saja dan simbol
// tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT ke-19 sink wajib + 6 global di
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
#include <vector>

namespace wave71 {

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
std::string fnum(double v, const char* fmt) {
    char buf[64];
    std::snprintf(buf, sizeof buf, fmt, v);
    return buf;
}

enum {
    kManagerPool = 0x2400,
    kManagerList = 0x2418,
    kCreaturePrev = 0x00,
    kCreatureNext = 0x08,
    kCreatureObject = 0x10,
    kListHead = 0x00,
    kListTail = 0x08,
    kListCount = 0x10,
    kImageStride = 0x10,
    kImagePixels = 0x18,
    kImagePalette = 0x20,
    kRtgInitialised = 0x00,
    kRtgCharSet = 0x08,
    kOffsetsNum = 0x960,
    kPoolStorage = 0x00,
    kVehicleStride = 0xC68,
    kVehicleMat = 0x18,
    kVehicleType = 0x734,
    kBikeWheels = 0xA08,
    kAutoWheels = 0xB94,
    kMatrixZz = 0x28,
    kDummyTranslate = 0x08,
    kDummyMat = 0x18,
    kDummyFlags = 0x28,
    kDummyModel = 0x32,
    kDummyArea = 0x4B,
    kMatrixTx = 0x30,
    kBugNetwork = 0x08,
    kBugSocket = 0x14,
    kStride = 160,
};

struct Fixture {
    alignas(16) unsigned char manager[0x2438];
    alignas(16) unsigned char gmanager[0x2438];
    alignas(16) unsigned char creatures[3][0x48];
    alignas(16) unsigned char objects[3][0x40];
    void* vtable[8];
    uint16_t nTemp = 0;
    alignas(16) unsigned char raster[0x40];
    alignas(16) unsigned char other[0x40];
    alignas(16) unsigned char image[0x28];
    alignas(16) unsigned char pixels[kStride * 128];
    alignas(16) uint32_t palette[256];
    uint32_t fore = 0;
    uint32_t back = 0;
    alignas(16) unsigned char rtgBuffer[0x28];
    double baseTime = 0.0;
    alignas(16) unsigned char offsets[0x1200];
    uint32_t offsetVar = 0;
    alignas(16) unsigned char pool[0x20];
    void* poolPtr = nullptr;
    alignas(16) unsigned char vehicles[3 * kVehicleStride];
    alignas(16) unsigned char matrices[3][0x50];
    void* vehicleVtable[64];
    alignas(16) unsigned char dummy[0x80];
    alignas(16) unsigned char dummyMatrix[0x50];
    uint32_t currArea = 0;
    alignas(16) unsigned char bugIface[0xE8];
    alignas(16) unsigned char network[0x40];
    void* netVtable[8];
    alignas(16) unsigned char bugBuf[64];
    void* dataVar = nullptr;
    uint32_t sizeVar = 0;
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
        {F.manager, sizeof F.manager, "MANAGER"},
        {F.gmanager, sizeof F.gmanager, "GMANAGER"},
        {F.creatures[0], sizeof F.creatures, "CREATURES"},
        {F.objects[0], sizeof F.objects, "OBJECTS"},
        {F.raster, sizeof F.raster, "RASTER"},
        {F.other, sizeof F.other, "OTHER"},
        {F.image, sizeof F.image, "IMAGE"},
        {F.pixels, sizeof F.pixels, "PIXELS"},
        {reinterpret_cast<const unsigned char*>(F.palette),
         sizeof F.palette, "PALETTE"},
        {F.rtgBuffer, sizeof F.rtgBuffer, "RTGBUFFER"},
        {F.offsets, sizeof F.offsets, "OFFSETS"},
        {F.pool, sizeof F.pool, "POOL"},
        {F.vehicles, sizeof F.vehicles, "VEHICLES"},
        {F.matrices[0], sizeof F.matrices, "MATRICES"},
        {F.dummy, sizeof F.dummy, "DUMMY"},
        {F.dummyMatrix, sizeof F.dummyMatrix, "DUMMYMATRIX"},
        {F.bugIface, sizeof F.bugIface, "BUGIFACE"},
        {F.network, sizeof F.network, "NETWORK"},
        {F.bugBuf, sizeof F.bugBuf, "BUGBUF"},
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
    Queue rasterPick;  // 0=null, 1=RASTER
    Queue imagePick;   // 0=null, 1=IMAGE
    Queue allocPick;   // 0=null, 1=IMAGE
    Queue errorCode;
    std::vector<long long> tvSec, tvUsec, tvRet;
    size_t tvIdx = 0;
    Queue readRet;
    Queue canStep;
    int canStepCalls = 0;
    std::vector<float> dummyDist;
    size_t dummyDistIdx = 0;
    Queue recvWords;
    Queue recvPayloadMode; // 0=bytes, 1=BUGBUF ptr, 2=zeros
    std::string recvPayload;
    int recvCalls = 0;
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
int32_t rec_ListRemoveItem(void* list, void* item) {
    void* next = rd<void*>(item, kCreatureNext);
    void* prev = rd<void*>(item, kCreaturePrev);
    if (next) wr<void*>(next, kCreaturePrev, prev);
    else wr<void*>(list, kListTail, prev);
    if (prev) wr<void*>(prev, kCreatureNext, next);
    else wr<void*>(list, kListHead, next);
    int32_t old = rd<int32_t>(list, kListCount);
    wr<int32_t>(list, kListCount, old - 1);
    out("List_c::RemoveItem(" + tagPtr(list) + "," + tagPtr(item) +
        ")->" + num(old));
    return old;
}
int32_t rec_ListAddItem(void* list, void* item) {
    void* oldHead = rd<void*>(list, kListHead);
    wr<void*>(list, kListHead, item);
    wr<void*>(item, kCreaturePrev, nullptr);
    wr<void*>(item, kCreatureNext, oldHead);
    if (oldHead) wr<void*>(oldHead, kCreaturePrev, item);
    else wr<void*>(list, kListTail, item);
    int32_t old = rd<int32_t>(list, kListCount);
    wr<int32_t>(list, kListCount, old + 1);
    out("List_c::AddItem(" + tagPtr(list) + "," + tagPtr(item) +
        ")->" + num(old));
    return old;
}
int32_t rec_ListRemoveAll(void* list) {
    wr<int32_t>(list, kListCount, 0);
    wr<void*>(list, kListHead, nullptr);
    wr<void*>(list, kListTail, nullptr);
    out("List_c::RemoveAll(" + tagPtr(list) + ")->0");
    return 0;
}
void rec_WorldRemove(void* entity) {
    out("CWorld::Remove(" + tagPtr(entity) + ")");
}
void rec_DeleteObject(void* obj) {
    out("deleteObject(" + tagPtr(obj) + ")");
}
int32_t rec_RwError(int32_t code, ...) {
    std::string mark;
    long long ret = qnext(g_pre.errorCode, 0, mark);
    out("_rwerror(" + unum((uint32_t)code) + ")->" + num(ret) +
        mark);
    return (int32_t)ret;
}
void rec_RwErrorSet(void* err) {
    out("RwErrorSet(plugin=" + num(rd<int32_t>(err, 0)) +
        ",code=" + num(rd<int32_t>(err, 4)) + ")");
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
int32_t rec_RasterDestroy(void* raster) {
    out("RwRasterDestroy(" + tagPtr(raster) + ")->1");
    return 1;
}
void* rec_ImageCreate(int32_t w, int32_t h, int32_t depth) {
    std::string mark;
    long long pick = qnext(g_pre.imagePick, 1, mark);
    void* ret = pick == 1 ? (void*)g_fix[g_side].image : nullptr;
    out("RwImageCreate(" + num(w) + "," + num(h) + "," +
        num(depth) + ")->" + tagPtr(ret) + mark);
    return ret;
}
void* rec_ImageAlloc(void* image) {
    std::string mark;
    long long pick = qnext(g_pre.allocPick, 1, mark);
    void* ret = nullptr;
    if (pick == 1 && image) {
        Fixture& F = g_fix[g_side];
        wr<int32_t>(image, kImageStride, kStride);
        wr<void*>(image, kImagePixels, F.pixels);
        wr<void*>(image, kImagePalette, F.palette);
        ret = image;
    }
    out("RwImageAllocatePixels(" + tagPtr(image) + ")->" +
        tagPtr(ret) + mark);
    return ret;
}
void* rec_SetFromImage(void* raster, void* image) {
    out("RwRasterSetFromImage(" + tagPtr(raster) + "," +
        tagPtr(image) + ")");
    return raster;
}
int32_t rec_ImageDestroy(void* image) {
    out("RwImageDestroy(" + tagPtr(image) + ")->1");
    return 1;
}
int32_t rec_BufferFlush() {
    out("RtCharsetBufferFlush()->1");
    return 1;
}
int32_t rec_GetTimeOfDay(void* tv, void* tz) {
    size_t i = g_pre.tvIdx++;
    long long sec = i < g_pre.tvSec.size() ? g_pre.tvSec[i] : 0;
    long long usec = i < g_pre.tvUsec.size() ? g_pre.tvUsec[i] : 0;
    long long ret = i < g_pre.tvRet.size() ? g_pre.tvRet[i] : 0;
    std::string mark = i < g_pre.tvSec.size() ? "" : ":EMPTY";
    if (tv) {
        wr<long long>(tv, 0, sec);
        wr<long long>(tv, 8, usec);
    }
    out("gettimeofday(sec=" + num(sec) + ",usec=" + num(usec) +
        ",tz=" + std::string(tz ? "SET" : "null") + ")->" +
        num(ret) + mark);
    return (int32_t)ret;
}
int32_t rec_ReadOld(unsigned long long file, void* buf,
                    int32_t size) {
    std::string mark;
    long long ret = qnext(g_pre.readRet, 0, mark);
    if (buf && size > 0) {
        unsigned char* dst = static_cast<unsigned char*>(buf);
        for (int32_t i = 0; i < size; ++i)
            dst[i] = (unsigned char)((i * 7 + 1) & 0xFF);
    }
    out("CFileMgr::Read_old(" + unum(file) + "," + tagPtr(buf) +
        "," + num(size) + ")->" + num(ret) + mark);
    return (int32_t)ret;
}
int32_t rec_CanStep(void* vehicle, int32_t arg) {
    std::string mark;
    long long ret = qnext(g_pre.canStep, 1, mark);
    ++g_pre.canStepCalls;
    out("CanPedStepOutCar(" + tagPtr(vehicle) + "," + num(arg) +
        ")->" + num(ret) + mark);
    return (int32_t)ret;
}
float rec_FindDummyDist(int32_t model) {
    size_t i = g_pre.dummyDistIdx++;
    float ret = i < g_pre.dummyDist.size() ? g_pre.dummyDist[i]
                                           : 80.0f;
    std::string mark = i < g_pre.dummyDist.size() ? "" : ":EMPTY";
    out("CPopulation::FindDummyDistForModel(" + num(model) +
        ")->" + fnum(ret, "%.1f") + mark);
    return ret;
}
void rec_ConvertDummy(void* dummy) {
    out("CPopulation::ConvertToRealObject(" + tagPtr(dummy) + ")");
}
int32_t rec_RecvBytes(void* network, int32_t sock, void* dest,
                      unsigned long size) {
    Fixture& F = g_fix[g_side];
    int call = g_pre.recvCalls++;
    std::string destTag =
        dest == (void*)&F.dataVar ? "DATAVAR"
        : tagPtr(dest) == "BADPTR" ? "STACK"
                                   : tagPtr(dest);
    if (call == 1) {
        std::string mark;
        long long mode = qnext(g_pre.recvPayloadMode, 2, mark);
        if (dest && mode == 0 && !g_pre.recvPayload.empty())
            std::memcpy(dest, g_pre.recvPayload.data(),
                        g_pre.recvPayload.size());
        else if (dest && mode == 1)
            wr<void*>(dest, 0, F.bugBuf);
        else if (dest && mode == 2)
            std::memset(dest, 0, size);
        out("RecvBytes(" + tagPtr(network) + ",sock=" + num(sock) +
            "," + destTag + "," + unum(size) + ")->123" + mark);
    } else {
        std::string mark;
        long long word = qnext(g_pre.recvWords, 0, mark);
        if (dest) wr<uint32_t>(dest, 0, (uint32_t)word);
        out("RecvBytes(" + tagPtr(network) + ",sock=" + num(sock) +
            "," + destTag + "," + unum(size) + ")->123 word=" +
            num(word) + mark);
    }
    return 123;
}
void* rec_NewArray(unsigned long long size) {
    void* ret = g_fix[g_side].bugBuf;
    out("operator new[](" + unum(size) + ")->" + tagPtr(ret));
    return ret;
}
void rec_Delete(void* p) {
    out("operator delete(" + tagPtr(p) + ")");
}

void seedBase(int side) {
    g_side = side;
    Fixture& F = g_fix[side];
    std::memset(static_cast<void*>(&F), 0x5A, sizeof F);
    for (int i = 0; i < 8; ++i) F.vtable[i] = nullptr;
    F.vtable[1] = reinterpret_cast<void*>(&rec_DeleteObject);
    for (int i = 0; i < 64; ++i) F.vehicleVtable[i] = nullptr;
    F.vehicleVtable[58] = reinterpret_cast<void*>(&rec_CanStep);
    for (int i = 0; i < 8; ++i) F.netVtable[i] = nullptr;
    F.netVtable[5] = reinterpret_cast<void*>(&rec_RecvBytes);
    F.nTemp = 10;
    for (int i = 0; i < 3; ++i)
        wr<void*>(F.creatures[i], kCreatureObject, nullptr);
    F.fore = 0xAABBCCDDu;
    F.back = 0x11223344u;
    wr<int32_t>(F.rtgBuffer, kRtgInitialised, 0);
    wr<void*>(F.rtgBuffer, kRtgCharSet, F.other);
    F.baseTime = 0.0;
    F.offsetVar = 100;
    wr<uint16_t>(F.offsets, kOffsetsNum, 77);
    F.poolPtr = F.pool;
    wr<void*>(F.pool, kPoolStorage, F.vehicles);
    wr<void*>(F.pool, 0x08, F.other); // flags, tak dibaca jalur ini
    F.currArea = 3;
    wr<void*>(F.bugIface, kBugNetwork, F.network);
    wr<uint32_t>(F.bugIface, kBugSocket, 0x1234);
    wr<void*>(F.network, 0, F.netVtable);
    F.dataVar = F.other;
    F.sizeVar = 777;
}

void seedList(unsigned char* manager, int listOff, void* head,
              void* tail, int32_t count) {
    unsigned char* list = manager + listOff;
    wr<void*>(list, kListHead, head);
    wr<void*>(list, kListTail, tail);
    wr<int32_t>(list, kListCount, count);
}
std::string listState(const unsigned char* manager, int listOff) {
    const unsigned char* list = manager + listOff;
    return "(head=" + tagPtr(rd<void*>(list, kListHead)) +
           ",tail=" + tagPtr(rd<void*>(list, kListTail)) +
           ",count=" + num(rd<int32_t>(list, kListCount)) + ")";
}
std::string waterState(int side) {
    Fixture& F = g_fix[side];
    return "water(gList" + listState(F.gmanager, kManagerList) +
           ",gPool" + listState(F.gmanager, kManagerPool) +
           ",thisPool" + listState(F.manager, kManagerPool) +
           ",nTemp=" + num(F.nTemp) + ",c0obj=" +
           tagPtr(rd<void*>(F.creatures[0], kCreatureObject)) +
           ",c1obj=" +
           tagPtr(rd<void*>(F.creatures[1], kCreatureObject)) + ")";
}
std::string charsetState(int side) {
    Fixture& F = g_fix[side];
    int nonzero = 0;
    for (unsigned char b : F.pixels)
        if (b) ++nonzero;
    char buf[160];
    std::snprintf(buf, sizeof buf,
                  "charset(pal0=%08x,pal1=%08x,pal2=%08x,"
                  "nonzero=%d,pix11=%d,pix12=%d,pix13=%d,"
                  "pix117r2=%d)",
                  F.palette[0], F.palette[1], F.palette[2], nonzero,
                  F.pixels[1 * kStride + 11],
                  F.pixels[1 * kStride + 12],
                  F.pixels[1 * kStride + 13],
                  F.pixels[2 * kStride + 117]);
    return buf;
}
std::string missionState(int side, int sumBytes) {
    Fixture& F = g_fix[side];
    long long sum = 0;
    for (int i = 0; i < sumBytes; ++i) sum += F.offsets[i];
    return "mission(offset=" + num(F.offsetVar) + ",num=" +
           num(rd<uint16_t>(F.offsets, kOffsetsNum)) + ",sum=" +
           num(sum) + ",byte964=" + num(F.offsets[0x964]) + ")";
}
std::string bugState(int side) {
    Fixture& F = g_fix[side];
    unsigned char bytes[5];
    std::memcpy(bytes, &F.dataVar, 5);
    std::string s = "bug(data=" + tagPtr(F.dataVar) +
                    ",size=" + num(F.sizeVar) + ",bytes=[";
    for (int i = 0; i < 5; ++i) {
        if (i) s += ",";
        s += num(bytes[i]);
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

constexpr uint32_t kM_exit = 1u << 0;
constexpr uint32_t kM_charset = 1u << 1;
constexpr uint32_t kM_timeAcc = 1u << 2;
constexpr uint32_t kM_mission = 1u << 3;
constexpr uint32_t kM_upside = 1u << 4;
constexpr uint32_t kM_timeMs = 1u << 5;
constexpr uint32_t kM_manage = 1u << 6;
constexpr uint32_t kM_bug = 1u << 7;

struct Sink {
    const char* name;
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_ZN6List_c10RemoveItemEP10ListItem_c",
     reinterpret_cast<void*>(&rec_ListRemoveItem), kM_exit},
    {"_ZN6List_c7AddItemEP10ListItem_c",
     reinterpret_cast<void*>(&rec_ListAddItem), kM_exit},
    {"_ZN6List_c9RemoveAllEv",
     reinterpret_cast<void*>(&rec_ListRemoveAll), kM_exit},
    {"_ZN6CWorld6RemoveEP7CEntity",
     reinterpret_cast<void*>(&rec_WorldRemove), kM_exit},
    {"_Z8_rwerroriz", reinterpret_cast<void*>(&rec_RwError),
     kM_charset},
    {"_Z10RwErrorSetP7RwError",
     reinterpret_cast<void*>(&rec_RwErrorSet), kM_charset},
    {"_Z14RwRasterCreateiiii",
     reinterpret_cast<void*>(&rec_RasterCreate), kM_charset},
    {"_Z15RwRasterDestroyP8RwRaster",
     reinterpret_cast<void*>(&rec_RasterDestroy), kM_charset},
    {"_Z13RwImageCreateiii",
     reinterpret_cast<void*>(&rec_ImageCreate), kM_charset},
    {"_Z21RwImageAllocatePixelsP7RwImage",
     reinterpret_cast<void*>(&rec_ImageAlloc), kM_charset},
    {"_Z20RwRasterSetFromImageP8RwRasterP7RwImage",
     reinterpret_cast<void*>(&rec_SetFromImage), kM_charset},
    {"_Z14RwImageDestroyP7RwImage",
     reinterpret_cast<void*>(&rec_ImageDestroy), kM_charset},
    {"_Z20RtCharsetBufferFlushv",
     reinterpret_cast<void*>(&rec_BufferFlush), kM_charset},
    {"gettimeofday", reinterpret_cast<void*>(&rec_GetTimeOfDay),
     kM_timeAcc | kM_timeMs},
    {"_ZN8CFileMgr8Read_oldEyPci",
     reinterpret_cast<void*>(&rec_ReadOld), kM_mission},
    {"_ZN11CPopulation21FindDummyDistForModelEi",
     reinterpret_cast<void*>(&rec_FindDummyDist), kM_manage},
    {"_ZN11CPopulation19ConvertToRealObjectEP12CDummyObject",
     reinterpret_cast<void*>(&rec_ConvertDummy), kM_manage},
    {"_Znam", reinterpret_cast<void*>(&rec_NewArray), kM_bug},
    {"_ZdlPv", reinterpret_cast<void*>(&rec_Delete), kM_bug},
};

struct Vec3 {
    float x, y, z;
};
using ExitFn = void (*)(void*);
using CharsetFn = void* (*)(const void*, const void*);
using AccurateFn = double (*)();
using MissionFn = void (*)(void*, uint32_t, unsigned long long,
                           uint32_t*, int32_t);
using UpsideFn = uint8_t (*)(void*, int32_t);
using TimeMsFn = uint32_t (*)();
using ManageFn = void (*)(void*, const Vec3*);
using BugFn = void (*)(void*, void**, uint32_t*);
struct Fns {
    ExitFn exitFn[2];
    CharsetFn charset[2];
    AccurateFn accurate[2];
    MissionFn mission[2];
    UpsideFn upside[2];
    TimeMsFn timeMs[2];
    ManageFn manage[2];
    BugFn bug[2];
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_ZN22WaterCreatureManager_c4ExitEv", f.exitFn[0],
                f.exitFn[1]) ||
        !c.pair("_Z15RtCharsetCreatePK6RwRGBAS1_", f.charset[0],
                f.charset[1]) ||
        !c.pair("_Z15OS_TimeAccuratev", f.accurate[0],
                f.accurate[1]) ||
        !c.pair("_ZN19CMissionTextOffsets4LoadEjyPji",
                f.mission[0], f.mission[1]) ||
        !c.pair("_ZN19CUpsideDownCarCheck15IsCarUpsideDownEi",
                f.upside[0], f.upside[1]) ||
        !c.pair("_Z9OS_TimeMSv", f.timeMs[0], f.timeMs[1]) ||
        !c.pair("_ZN11CPopulation11ManageDummyEP6CDummyRK7CVector",
                f.manage[0], f.manage[1]) ||
        !c.pair("_ZN17CBugstarInterface8RecvDataEPPvPj", f.bug[0],
                f.bug[1]))
        return false;
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = reinterpret_cast<void*>(f.exitFn[side]);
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
                    (std::string("w71 slot GOT ") +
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
            {"_Z18g_waterCreatureMan",
             (void*)g_fix[side].gmanager, kM_exit},
            {"_ZN7CObject14nNoTempObjectsE",
             (void*)&g_fix[side].nTemp, kM_exit},
            {"_rtgBuffer", (void*)g_fix[side].rtgBuffer,
             kM_charset},
            {"base_time", (void*)&g_fix[side].baseTime,
             kM_timeAcc | kM_timeMs},
            {"_ZN6CPools15ms_pVehiclePoolE",
             (void*)&g_fix[side].poolPtr, kM_upside},
            {"_ZN5CGame8currAreaE", (void*)&g_fix[side].currArea,
             kM_manage},
        };
        for (const Global& g : globals) {
            if (!(g.mask & want)) continue;
            bool found = false;
            if (side)
                patchSlots(side, std::string("rev_") + g.name,
                           g.value, found);
            patchSlots(side, g.name, g.value, found);
            c.check(found,
                    (std::string("w71 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w71 GOT patch sink+global sisa-kecil");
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

} // namespace wave71

// ------------------------------------------------------------- cases
DT_TEST(wave71, w71_water_exit,
        "_ZN22WaterCreatureManager_c4ExitEv") {
    using namespace wave71;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_exit)) return;
    script(c,
           {"List_c::RemoveAll(MANAGER+0x2400)->0",
            "water(gList(head=CREATURES,tail=CREATURES,count=9),"
            "gPool(head=OTHER,tail=OTHER,count=8),"
            "thisPool(head=null,tail=null,count=0),nTemp=10"},
           {"RemoveItem", "CWorld::Remove", "deleteObject"},
           "w71 exit list kosong hanya removeall pool this",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedList(F.manager, kManagerList, nullptr, nullptr,
                        0);
               seedList(F.manager, kManagerPool, F.creatures[2],
                        F.creatures[2], 7);
               seedList(F.gmanager, kManagerList, F.creatures[0],
                        F.creatures[0], 9);
               seedList(F.gmanager, kManagerPool, F.other, F.other,
                        8);
               f.exitFn[side](F.manager);
               out(waterState(side));
           });
    script(c,
           {"List_c::RemoveItem(GMANAGER+0x2418,CREATURES)->2",
            "List_c::AddItem(GMANAGER+0x2400,CREATURES)->0",
            "CWorld::Remove(OBJECTS)", "deleteObject(OBJECTS)",
            "List_c::RemoveItem(GMANAGER+0x2418,CREATURES+0x48)"
            "->1",
            "List_c::AddItem(GMANAGER+0x2400,CREATURES+0x48)->1",
            "CWorld::Remove(null)",
            "List_c::RemoveAll(MANAGER+0x2400)->0",
            "water(gList(head=null,tail=null,count=0),"
            "gPool(head=CREATURES+0x48,tail=CREATURES,count=2),"
            "thisPool(head=null,tail=null,count=0),nTemp=8,"
            "c0obj=null,c1obj=null)"},
           {"BADPTR", "RemoveItem(MANAGER"},
           "w71 exit dua creature global delete null tetap dec",
           [&](int side) {
               Fixture& F = g_fix[side];
               unsigned char* c0 = F.creatures[0];
               unsigned char* c1 = F.creatures[1];
               wr<void*>(c0, kCreaturePrev, nullptr);
               wr<void*>(c0, kCreatureNext, c1);
               wr<void*>(c0, kCreatureObject, F.objects[0]);
               wr<void*>(F.objects[0], 0, F.vtable);
               wr<void*>(c1, kCreaturePrev, c0);
               wr<void*>(c1, kCreatureNext, nullptr);
               wr<void*>(c1, kCreatureObject, nullptr);
               seedList(F.manager, kManagerList, c0, c1, 2);
               seedList(F.manager, kManagerPool, F.creatures[2],
                        F.creatures[2], 7);
               seedList(F.gmanager, kManagerList, c0, c1, 2);
               seedList(F.gmanager, kManagerPool, nullptr, nullptr,
                        0);
               f.exitFn[side](F.manager);
               out(waterState(side));
           });
}

DT_TEST(wave71, w71_charset, "_Z15RtCharsetCreatePK6RwRGBAS1_") {
    using namespace wave71;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_charset)) return;
    script(c,
           {"_rwerror(2147483670)->4660",
            "RwErrorSet(plugin=0,code=4660)", "ret=null",
            "ret2=null"},
           {"RwRasterCreate", "BADPTR"},
           "w71 charset warna null error tanpa raster",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.errorCode.set({4660, 4660});
               out("ret=" + tagPtr(f.charset[side](nullptr,
                                                   &F.back)));
               out("ret2=" + tagPtr(f.charset[side](&F.fore,
                                                    nullptr)));
           });
    script(c,
           {"RwRasterCreate(128,128,0,4)->null", "ret=null"},
           {"RwImageCreate", "RtCharsetBufferFlush"},
           "w71 charset raster gagal null",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.rasterPick.set({0});
               out("ret=" + tagPtr(f.charset[side](&F.fore,
                                                   &F.back)));
           });
    script(c,
           {"RwRasterCreate(128,128,0,4)->RASTER",
            "RtCharsetBufferFlush()->1",
            "RwImageCreate(128,128,8)->IMAGE",
            "RwImageAllocatePixels(IMAGE)->IMAGE",
            "RwRasterSetFromImage(RASTER,IMAGE)",
            "RwImageDestroy(IMAGE)->1", "ret=RASTER",
            "charset(pal0=11223344,pal1=aabbccdd,pal2=5a5a5a5a,"
            "nonzero=10634,pix11=0,pix12=1,pix13=1,pix117r2=1)"},
           {"RwRasterDestroy", "BADPTR"},
           "w71 charset sukses flush targeted glyph palette",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.rtgBuffer, kRtgInitialised, 1);
               wr<void*>(F.rtgBuffer, kRtgCharSet, F.raster);
               g_pre.rasterPick.set({1});
               g_pre.imagePick.set({1});
               g_pre.allocPick.set({1});
               out("ret=" + tagPtr(f.charset[side](&F.fore,
                                                   &F.back)));
               out(charsetState(side));
           });
    script(c,
           {"RwImageAllocatePixels(IMAGE)->null",
            "RwImageDestroy(IMAGE)->1",
            "RwRasterDestroy(RASTER)->1", "ret=null"},
           {"RwRasterSetFromImage", "BADPTR"},
           "w71 charset alloc gagal flush lagi destroy raster",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.rtgBuffer, kRtgInitialised, 1);
               wr<void*>(F.rtgBuffer, kRtgCharSet, F.raster);
               g_pre.rasterPick.set({1});
               g_pre.imagePick.set({1});
               g_pre.allocPick.set({0});
               out("ret=" + tagPtr(f.charset[side](&F.fore,
                                                   &F.back)));
           });
    script(c,
           {"RwImageCreate(128,128,8)->null",
            "RwRasterDestroy(RASTER)->1", "ret=null"},
           {"RwImageDestroy", "RwImageAllocatePixels"},
           "w71 charset image gagal tanpa destroy image",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int32_t>(F.rtgBuffer, kRtgInitialised, 1);
               wr<void*>(F.rtgBuffer, kRtgCharSet, F.raster);
               g_pre.rasterPick.set({1});
               g_pre.imagePick.set({0});
               out("ret=" + tagPtr(f.charset[side](&F.fore,
                                                   &F.back)));
           });
}

DT_TEST(wave71, w71_time_acc, "_Z15OS_TimeAccuratev") {
    using namespace wave71;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_timeAcc)) return;
    script(c,
           {"gettimeofday(sec=100,usec=500000,tz=null)->-1",
            "acc=90.250000", "acc=91.250330", "acc=92.250660",
            "acc=93.750000"},
           {"tz=SET", ":EMPTY"},
           "w71 timeaccurate base usec sah tak sah berurutan",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.baseTime = 10.25;
               g_pre.tvSec = {100, 101, 102, 103};
               g_pre.tvUsec = {500000, 1000001, -1, 1000000};
               g_pre.tvRet = {-1, 0, 0, 0};
               for (int i = 0; i < 4; ++i)
                   out("acc=" +
                       fnum(f.accurate[side](), "%.6f"));
           });
}

DT_TEST(wave71, w71_mission, "_ZN19CMissionTextOffsets4LoadEjyPji") {
    using namespace wave71;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_mission)) return;
    script(c,
           {"CFileMgr::Read_old(424242,OFFSETS,36)->-77",
            "mission(offset=136,num=3,sum=4446,byte964=90)"},
           {"BADPTR"},
           "w71 mission tiga entri sisa dibuang hasil diabaikan",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.readRet.set({-77});
               f.mission[side](F.offsets, 37, 424242, &F.offsetVar,
                               999);
               out(missionState(side, 36));
           });
    script(c,
           {"CFileMgr::Read_old(0,OFFSETS,0)->0",
            "mission(offset=100,num=0,sum=0,byte964=90)"},
           {"BADPTR"},
           "w71 mission size di bawah satu entri num nol",
           [&](int side) {
               Fixture& F = g_fix[side];
               f.mission[side](F.offsets, 11, 0, &F.offsetVar, -5);
               out(missionState(side, 0));
           });
    script(c,
           {"CFileMgr::Read_old(7,OFFSETS,2412)->0",
            "mission(offset=2512,num=201,sum=307178,byte964=189)"},
           {"BADPTR"},
           "w71 mission overrun 201 num disimpan terakhir",
           [&](int side) {
               Fixture& F = g_fix[side];
               f.mission[side](F.offsets, 2412, 7, &F.offsetVar,
                               0);
               out(missionState(side, 2412));
           });
}

DT_TEST(wave71, w71_upside,
        "_ZN19CUpsideDownCarCheck15IsCarUpsideDownEi") {
    using namespace wave71;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_upside)) return;
    auto seedVehicle = [](int side, int idx, int32_t type, float zz,
                          uint8_t bikeWheels, uint8_t autoWheels) {
        Fixture& F = g_fix[side];
        unsigned char* v = F.vehicles + idx * kVehicleStride;
        wr<void*>(v, 0, F.vehicleVtable);
        wr<int32_t>(v, kVehicleType, type);
        wr<void*>(v, kVehicleMat, F.matrices[idx]);
        wr<float>(F.matrices[idx], kMatrixZz, zz);
        v[kBikeWheels] = bikeWheels;
        v[kAutoWheels] = autoWheels;
    };
    script(c,
           {"CanPedStepOutCar(VEHICLES+0xc68,0)->3", "ret=1",
            "calls=1", "CanPedStepOutCar(VEHICLES+0xc68,0)->2",
            "ret=0", "calls=2", "ret2=0", "calls2=2"},
           {"BADPTR"},
           "w71 upside zz negatif band roda bit rendah vtable",
           [&](int side) {
               // this null: badan tidak menyentuh this.
               seedVehicle(side, 1, 0, -0.5f, 0, 99);
               g_pre.canStep.set({3, 2});
               out("ret=" + num(f.upside[side](nullptr,
                                               (1 << 8) | 0xAB)));
               out("calls=" + num(g_pre.canStepCalls));
               seedVehicle(side, 1, 0, 0.2f, 0, 3);
               out("ret=" + num(f.upside[side](nullptr,
                                               (1 << 8) | 0xAB)));
               out("calls=" + num(g_pre.canStepCalls));
               seedVehicle(side, 1, 0, 0.2f, 0, 4);
               out("ret2=" + num(f.upside[side](nullptr,
                                                (1 << 8) | 0xAB)));
               out("calls2=" + num(g_pre.canStepCalls));
           });
    script(c,
           {"ret=1", "ret2=1", "ret3=0", "ret4=0", "calls=2"},
           {"BADPTR"},
           "w71 upside bike tipe lain ambang nan byte rendah",
           [&](int side) {
               seedVehicle(side, 2, 9, 0.29f, 2, 99);
               g_pre.canStep.set({3, 3});
               out("ret=" + num(f.upside[side](nullptr, 2 << 8)));
               // Byte rendah beda, kendaraan sama; tipe lain
               // roda kontak 0 sehingga band zz lolos.
               seedVehicle(side, 2, 5, 0.1f, 99, 99);
               out("ret2=" +
                   num(f.upside[side](nullptr, (2 << 8) | 255)));
               seedVehicle(side, 2, 5, 0.3f, 0, 0);
               out("ret3=" + num(f.upside[side](nullptr, 2 << 8)));
               seedVehicle(side, 2, 5, std::nanf(""), 0, 0);
               out("ret4=" + num(f.upside[side](nullptr, 2 << 8)));
               out("calls=" + num(g_pre.canStepCalls));
           });
}

DT_TEST(wave71, w71_time_ms, "_Z9OS_TimeMSv") {
    using namespace wave71;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_timeMs)) return;
    script(c,
           {"ms=2500", "ms=3500", "ms=0", "ms=4294967295"},
           {":EMPTY"},
           "w71 timems trunc usec tak sah negatif saturasi",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.tvSec = {2, 3, 0, 0};
               g_pre.tvUsec = {500000, 2000000, 0, 0};
               g_pre.tvRet = {0, 0, 0, 0};
               F.baseTime = 0.0;
               out("ms=" + unum(f.timeMs[side]()));
               out("ms=" + unum(f.timeMs[side]()));
               F.baseTime = 100.0;
               out("ms=" + unum(f.timeMs[side]()));
               F.baseTime = -5000000.0;
               out("ms=" + unum(f.timeMs[side]()));
           });
}

DT_TEST(wave71, w71_manage_dummy,
        "_ZN11CPopulation11ManageDummyEP6CDummyRK7CVector") {
    using namespace wave71;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_manage)) return;
    auto seedDummy = [](int side, uint8_t area, uint8_t flags,
                        int16_t model, bool useMat, float x,
                        float y, float z) {
        Fixture& F = g_fix[side];
        unsigned char* d = F.dummy;
        d[kDummyArea] = area;
        d[kDummyFlags] = flags;
        wr<int16_t>(d, kDummyModel, model);
        wr<float>(d, kDummyTranslate + 0, useMat ? 10000.0f : x);
        wr<float>(d, kDummyTranslate + 4, useMat ? 10000.0f : y);
        wr<float>(d, kDummyTranslate + 8, useMat ? 10000.0f : z);
        if (useMat) {
            wr<float>(F.dummyMatrix, kMatrixTx + 0, x);
            wr<float>(F.dummyMatrix, kMatrixTx + 4, y);
            wr<float>(F.dummyMatrix, kMatrixTx + 8, z);
            wr<void*>(d, kDummyMat, F.dummyMatrix);
        } else {
            wr<void*>(d, kDummyMat, nullptr);
        }
    };
    script(c, {"done=1"},
           {"FindDummyDistForModel", "ConvertToRealObject"},
           "w71 managedummy area beda bit mati berhenti",
           [&](int side) {
               Vec3 pos{0.0f, 0.0f, 0.0f};
               seedDummy(side, 5, 0x80, 4242, false, 0, 0, 0);
               f.manage[side](g_fix[side].dummy, &pos);
               seedDummy(side, 3, 0x00, 4242, false, 0, 0, 0);
               f.manage[side](g_fix[side].dummy, &pos);
               out("done=1");
           });
    script(c,
           {"CPopulation::FindDummyDistForModel(4242)->80.0",
            "CPopulation::ConvertToRealObject(DUMMY)"},
           {"BADPTR"},
           "w71 managedummy area13 matrix dekat convert",
           [&](int side) {
               Vec3 pos{30.0f, 40.0f, 0.0f};
               seedDummy(side, 13, 0x80, 4242, true, 0, 0, 0);
               g_pre.dummyDist = {80.0f};
               f.manage[side](g_fix[side].dummy, &pos);
           });
    script(c,
           {"CPopulation::FindDummyDistForModel(4242)->80.0",
            "done=1"},
           {"ConvertToRealObject"},
           "w71 managedummy tepat ambang nan tidak convert",
           [&](int side) {
               seedDummy(side, 3, 0xFF, 4242, false, 0, 0, 0);
               g_pre.dummyDist = {80.0f, 80.0f};
               Vec3 pos{80.0f, 0.0f, 0.0f};
               f.manage[side](g_fix[side].dummy, &pos);
               Vec3 nanPos{std::nanf(""), 0.0f, 0.0f};
               f.manage[side](g_fix[side].dummy, &nanPos);
               out("done=1");
           });
}

DT_TEST(wave71, w71_bug_recv,
        "_ZN17CBugstarInterface8RecvDataEPPvPj") {
    using namespace wave71;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_bug)) return;
    script(c,
           {"RecvBytes(NETWORK,sock=4660,STACK,4)->123 word=0",
            "bug(data=OTHER,size=777)"},
           {"operator new", "DATAVAR"},
           "w71 bugrecv word nol output utuh",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.recvWords.set({0});
               f.bug[side](F.bugIface, &F.dataVar, &F.sizeVar);
               out("bug(data=" + tagPtr(F.dataVar) +
                   ",size=" + num(F.sizeVar) + ")");
           });
    script(c,
           {"RecvBytes(NETWORK,sock=4660,STACK,4)->123 word=5",
            "operator new[](5)->BUGBUF",
            "RecvBytes(NETWORK,sock=4660,DATAVAR,5)->123",
            "RecvBytes(NETWORK,sock=4660,STACK,4)->123 word=0",
            "bug(data=BADPTR,size=5,bytes=[65,66,67,68,69])"},
           {"operator delete"},
           "w71 bugrecv payload menimpa variabel pointer",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.recvWords.set({5, 0});
               g_pre.recvPayloadMode.set({0});
               g_pre.recvPayload = "ABCDE";
               f.bug[side](F.bugIface, &F.dataVar, &F.sizeVar);
               out(bugState(side));
           });
    script(c,
           {"operator new[](8)->BUGBUF",
            "RecvBytes(NETWORK,sock=4660,DATAVAR,8)->123",
            "RecvBytes(NETWORK,sock=4660,STACK,4)->123 word=9",
            "operator delete(BUGBUF)",
            "bug(data=null,size=0,bytes=[0,0,0,0,0])"},
           {"BADPTR"},
           "w71 bugrecv word ekor nonzero delete nullkan",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.recvWords.set({8, 9});
               g_pre.recvPayloadMode.set({1});
               f.bug[side](F.bugIface, &F.dataVar, &F.sizeVar);
               out(bugState(side));
           });
    script(c,
           {"operator new[](4)->BUGBUF",
            "bug(data=BADPTR,size=4,bytes=[0,0,0,0,90])"},
           {"operator delete"},
           "w71 bugrecv payload nol word ekor nol",
           [&](int side) {
               Fixture& F = g_fix[side];
               // Byte kelima dataVar dinormalkan sebelum
               // panggilan; payload 4 byte menimpa sisanya.
               std::memset(&F.dataVar, 0x5A, 8);
               g_pre.recvWords.set({4, 0});
               g_pre.recvPayloadMode.set({2});
               f.bug[side](F.bugIface, &F.dataVar, &F.sizeVar);
               out(bugState(side));
           });
}
