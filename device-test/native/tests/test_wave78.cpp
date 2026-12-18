// Differential A/B wave 78: upgrade parsial gelombang 48 --
// cluster sisa kecil lintas slice termurah berikutnya
// (8 simbol, 3776 byte: SurfaceInfos_c::LoadAdhesiveLimits,
// FreeListCreate, CAESmoothFadeThread::Service,
// OS_ThreadLaunch, CCarGenerator::CheckForBlockage,
// CAEAudioEnvironment::GetPositionRelativeToCamera(CVector*,
// CVector*), NvCreateTextureFromDDSEx,
// CCustomCarEnvMapPipeline::CreatePipe).
// HEAD 01f647b (wave77), verified 12.636/18.265.
//
// Asal parsial: coremath/g05-cworld.md LoadAdhesiveLimits B
// (file data\surface.dat hidup), renderware/core-pipe-
// driver.md FreeListCreate P (statik _ZL via RwFreeListCreate/
// memory-open), worldaudio/09-audio-radio-stream-bank.md
// SmoothFadeThread::Service parsial (source OAL + jam hidup),
// library2/01-oswrapper-core.md + fclass/oswrapper-android.md
// OS_ThreadLaunch parsial (thread/JNI hidup), pedvehicle/
// 06-bikes-special.md CheckForBlockage parsial (modelInfo col
// + sektor world hidup), worldaudio GetPositionRelativeTo-
// Camera parsial (TheCamera + player hidup; overload
// CPlaceable* sudah wave64, ini overload CVector*),
// library2/04-nv-libs.md NvCreateTextureFromDDSEx Parsial
// (fixture DDS + upload GL tak teramati), renderware/
// pipes-custom.md CreatePipe B (pipeline + pool 4096/1024/
// 4096 hidup). Semua alasan itu gugur dengan perekam GOT
// pola wave37-77: 37 sink wajib diganti perekam preset/queue
// lewat slot GOT di kedua DSO (kandidat nama mangled ledger
// + awalan "rev_" untuk sisi rev; malloc/strcpy/pthread_*/
// sched_*/gl*/operator new/delete nama libc/GL/C++ yang sama
// di kedua DSO; operator delete/delete[] diterima bentuk
// sized atau unsized; semua slot yang ditemukan dipatch)
// dan 9 global data dialihkan lewat slot GOT-nya ke storage
// fabrikasi per sisi (RwEngineInstance pointer-cell,
// g_numSoundChannelsUsed, CModelInfo::ms_modelInfoPtrs,
// TheCamera, NVLogError pointer-fungsi, ObjPipeline + 3
// pointer pool CustomCarEnvMap). Setup per case hanya
// mematch sink/global mask case itu, jadi slot yang hilang
// hanya menggagalkan case terkait. Klaim tetap hanya simbol
// yang dipanggil literal pada cabang pembentuk badannya.
//
// Statik tanpa GOT: FreeListsEnabled/_freeListList/
// _masterFreeListPtr/_masterFreeList (TU bamemory) tidak
// dialihkan; dibuktikan lewat seeder/probe asli tak-diklaim
// _rwFreeListEnable + _rwMemoryOpen (reset daftar + master
// in-place per sisi sebelum tiap skrip), _rwMemoryClose
// (master null untuk jalur rwmalloc struct) dan probe
// RwFreeListDestroy sesudahnya (unlink dari _freeListList +
// free blok/struct teramati lewat perekam). Panggilan
// internal CreateTexture/LoadTextureFromDDSData di dalam
// NvCreateTextureFromDDSEx dan CMatrix assign/dtor di dalam
// GetPositionRelativeToCamera TIDAK dipatch: badan masing-
// masing sisi jalan dan teramati lewat perekam gl* + nilai
// out, tanpa mengklaimnya dari case pemanggil. sscanf/
// log10/pow/memset libc/libm yang sama di kedua sisi jalan
// apa adanya. Tidak ada file/thread/source OAL/kamera/
// world/GL/pipeline hidup: semua yang disentuh badan adalah
// log perekam + storage fabrikasi (tabel adhesive 36 float
// + area overflow, RwFreeList entrySize+0x00/entriesPerBlock
// +0x04/heapSize+0x08/alignment+0x0C/blockList+0x10/flags
// +0x20/link+0x28, engine memoryFuncs+0x248/memoryAlloc
// +0x268/memoryFree+0x270, FadeRequest stride 0x28 source
// +0x00/startVol+0x08/finishVol+0x0C/volDiff+0x10/
// currentVol+0x14/shouldStop+0x18/duration+0x1A/state+0x1C/
// timeRequested+0x20 di this+0x08, m_currentTime+0xA10,
// OALSource sourceId+0x0C/type+0x10/posOffset+0x30/
// curVolume+0x34/curState+0x38/wasStopped+0x3C, handle
// thread name+0x00/data+0x20/tid+0x28/attr+0x30/done+0x68/
// running+0x69/affinity+0x6C, spawn handle+0x00/entry+0x08/
// name+0x10, generator nX+0x04/nY+0x06/nZ+0x08/flags+0x0D,
// modelInfo colModel+0x30, colModel minZ+0x08/maxZ+0x14/
// radius+0x24, entity m_pMat+0x18/transformZ+0x10/
// modelIndex+0x32, kamera m_pMat+0x18/transform+0x08/
// ActiveCam+0x5F/Cams+0x178 stride 0x228 Mode+0x0E/
// m_cameraMatrix+0x970, NVHHDDSImage width+0x00..alpha+0x24/
// dataBlock+0x28/data+0x30/size+0x330, pool CPool objects
// +0x00/flags+0x08/size+0x10/freeIndex+0x14/owns+0x18).
// Semantik perekam yang memutasi dinyatakan eksplisit:
// LoadLine mengembalikan salinan baris preset per sisi,
// rwmalloc/memoryAlloc/operator new/new[]/malloc memberi
// blok fabrikasi berpola (0x5A/0x3C) atau null preset,
// OALSource::SetVolume menulis curVolume, GetVolume/
// GetCurrentTimeInMilliseconds mengembalikan preset queue
// (termasuk bit tinggi waktu untuk membuktikan truncasi
// uint32), pthread_attr_init menulis pola attr,
// getschedparam/getstacksize menulis preset, pthread_create
// menulis tid preset hanya saat sukses dan mencatat isi
// spawn block + identitas entry (NVThreadSpawnProc/
// ANDRunThread per sisi, tak-diklaim), FindObjectsKinda-
// Colliding mengisi count+entities preset, FindPlayerPed
// mengembalikan ped fabrikasi/null preset, NVHHDDSLoad
// mengembalikan image fabrikasi/null preset, glGenTextures
// menulis id preset, CreateCustomOpenGLObjPipe mengembalikan
// pointer fabrikasi/null preset, perekam lain hanya
// mencatat/mengembalikan preset. Perilaku di seberang sink
// (file/thread/suara/GL/pipeline sungguhan) bukan badan
// fungsi-fungsi ini dan tidak diklaim; model-check hadir+
// absen per skrip memastikan kedua sisi yang sama-sama
// no-op/gagal seeding tidak lulus diam-diam.
//
// Ditolak: seluruh daftar hindari wave39-77 tetap (CCheat,
// NVEvent, RwIm2D/CFont, jpeg, deflate/trees, png_image,
// mpg123, OpenAL/OAL sebagai klaim, NvAPKInit/Size/Close,
// RQ draw/texture-target-shader/rqInit/SwapBuffers,
// CdStream/CStreaming, EmuRenderTarget/barstate/ImplShader/
// EmuShader/ES2Shader, InteriorShop/BreakObject/clouds/
// fluff, Rs*/skeleton, baintogl/basprigl, RQES2Texture/
// Shader, CGlass/C3dMarkers/CMirrors, im3dpipe, callback
// traversal Clump/Ped/Models, CustomBuilding, RwRenderState,
// OpenGLLights, CShadowCamera/RealTimeShadow/specialfx,
// TextureDatabaseRuntime/Entry, PlantMgr/PostEffects/
// WaterLevel, Grass, CarPlate, CFileLoader, CAEAudioHardware
// sebagai klaim, p2core, ProcObjects, MP3Bank, AEStream,
// ColStore/IplStore, Shopping, D0 deleting-dtor, CRope/
// CRopes, CCollision, CAEPedSpeech, Interior_c/Group,
// CPlayerInfo, Fire/Projectile/Coronas/InteriorOffice,
// Events/Main/Entity/Renderer/World, HandObject/
// PedModelInfo/ClumpLoad/Roadsign/MobileMenu, nested Init/
// Fx Init, loader Init_overlay, sisa besar CObject/CCarCtrl/
// CCamera/CCam/CVehicleModelInfo/Models/Vehicle/Audio/Radio,
// LoadPathSplines, CWeapon/CShadows/CPhysical/
// CAEVehicleAudioEntity mahal, CopyObjectsCB, CMemoryMgr::
// InternalRealloc, CGridRef::Init, CPad::UpdatePads, gate/
// skeleton kecil yang sudah ditolak wave61-77 di header
// file-file itu). Pembanding termurah dinilai ulang dari
// ledger sesudah wave77: cluster ini 8/3776
// (452+464+464+468+476+480+480+492) adalah 8 simbol jujur
// terkecil berikutnya; yang setara/lebih kecil di antara
// anggotanya ditolak satu-satu: CEntity/barstate/OAL 452,
// CEntity/CStreaming/EmuRenderTarget 456, MP3Bank/
// PedModelInfo 460, InteriorGroup 464, InteriorGroup/
// InteriorShop 468, CAEPedSpeech/CRenderer/CShadows/
// CStreaming/mpg123/Interior 472, CFont/CWeapon 476,
// CProjectile/CWorld/mpg123 480, CFileLoader/CPhysical/
// CWorld/InteriorOffice 484, _rxOpenGL p2core 488,
// C3dMarkers/CWeapon 492. Berikutnya sesudah cluster ini
// untuk dinilai kejujurannya: CPathFind::
// FindNodeClosestInRegion 500, CCustomCarEnvMapPipeline::
// CustomPipeInstanceCB 504, CFileMgr::ReadLine 516,
// CAccidentManager::ReportAccident 520 (sesudah yang ditolak
// 496-512: BreakObject/CAEVehicleAudioEntity/CCamera/
// CCarCtrl/CSpecialFX/_rxOpenGL, Fire/CStreaming, CObject
// dtor/alc/opengl CB, CCamera/CEntity/CShadows/CWorld/
// alSource, CShadows/NVEvent).
//
// Klaim file ini: 8 simbol, 8 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp dengan
// regex gen_includes.py saat file ini ditulis: sisa belum-
// terklaim 1.626 baris / 1.602 nama unik, klaim qualified
// hanya menutup baris alamatnya; sesudah file ini 1.618
// baris / 1.594 nama), dipanggil literal di body case-nya
// pada cabang pembentuk badannya:
//   w78_adhesive      SurfaceInfos_c::LoadAdhesiveLimits
//                     0x4FFDB8
//   w78_freelist      FreeListCreate 0x27F2D8
//   w78_smooth_fade   CAESmoothFadeThread::Service 0x48302C
//   w78_thread_launch OS_ThreadLaunch 0x321B78
//   w78_blockage      CCarGenerator::CheckForBlockage
//                     0x68FF24
//   w78_env_getpos    CAEAudioEnvironment::
//                     GetPositionRelativeToCamera(CVector*,
//                     CVector*) 0x46C2E0
//   w78_nv_dds_ex     NvCreateTextureFromDDSEx 0x32B128
//   w78_create_pipe   CCustomCarEnvMapPipeline::CreatePipe
//                     0x38D88C
//
// Cakupan cabang:
// - LoadAdhesiveLimits: SetDir("")/OpenFile surface.dat rb/
//   CloseFile handle preset persis, baris pertama null,
//   komentar ';' + baris kosong dilewati, 6 baris segitiga
//   bawah token '-' dan '-1.5' jadi 0, tab/spasi campuran,
//   mirror transpose persis, sel tak tersentuh sentinel utuh,
//   baris ke-7 overflow ke area sesudah tabel tanpa bound
//   check.
// - FreeListCreate: seeder enable+open per skrip, in-place
//   flags 3 alignment 16 entry dibulatkan heapSize persis
//   2 blok urutan link kepala + bitmap nol + probe destroy,
//   alignment 0 jadi 4 heap struct via memoryAlloc flags 2
//   blok 0, FreeListsEnabled 0 mengabaikan preallocate,
//   memoryAlloc null kembali null, rwmalloc gagal blok ke-2
//   in-place (blok pertama di-free, struct tak di-free,
//   field tertulis utuh), sesudah _rwMemoryClose jalur
//   rwmalloc struct 0x38 sukses + gagal blok struct di-free
//   via rwfree.
// - SmoothFade Service: waktu preset bit tinggi truncasi
//   uint32 ke m_currentTime, cancelled dengan/tanpa source
//   (global berkurang walau null, Release hanya bila ada),
//   idle/active-null/future dilewati, selesai volume dekat
//   vs jauh, shouldStop preloop UnqueueBuffers+alSourceStop
//   +posOffset/curState/wasStopped persis vs static tanpa
//   unqueue, berjalan ratio log10/pow currentVol persis,
//   slot 63 ikut terpindai.
// - OS_ThreadLaunch: malloc 0x70/0x18/0x30 urutan persis,
//   nama null jadi AppThread tapi setname tetap null, nama
//   panjang overflow name[0x20] + strncpy spawn 31 persis,
//   prioritas Low/Normal/High/Max/default dari min/max
//   preset, attr init/getstacksize/getschedparam/
//   setschedparam urutan persis, spawn handle/entry
//   ANDRunThread/nama, pthread_create entry
//   NVThreadSpawnProc sukses tid tertulis vs gagal spawn
//   di-free tid tetap 0, setschedparam+setname tetap jalan
//   sesudah gagal, handle/data field persis.
// - CheckForBlockage: count 0 dan negatif kembali 0, radius
//   colModel vs null 2.0, posisi nX/nY/nZ *0.125 persis,
//   flag FindObjects persis, terblokir entity pertama,
//   entity jauh dilewati lalu terblokir kedua, batas high
//   sama-dengan tidak terblokir, entity mat vs transform,
//   bit flags generator lain utuh saat bWait diset.
// - GetPositionRelativeToCamera: position null out utuh
//   tanpa FindPlayerPed, mode 0/15/16 listener kamera-
//   2*up, mode lain player null faktor 0, jarak clamp
//   tengah/atas/bawah/NaN faktor persis, mode -1/17 cabang
//   lain, ActiveCam 2, posisi kamera/player mat vs
//   transform, out==position alias, quirk tanda out.x.
// - NvCreateTextureFromDDSEx: glGetError dibuang dulu,
//   NVHHDDSLoad flip truncasi nonzero->1, load null kembali
//   0 tanpa delete, sukses 2D/cube out-param truncasi +
//   null dilewati, delete[] dataBlock hanya bila ada +
//   operator delete image selalu, error GL akhir
//   NVLogError pesan Ex persis vs tanpa error tanpa log.
// - CreatePipe: pipeline null kembali 0 tanpa alokasi pool
//   global pool utuh sentinel, sukses alokasi operator
//   new/new[] ukuran+urutan persis pool 4096/1024/4096
//   field/flags (flag[1] bit rendah pola utuh, flag[0] dan
//   flag[2..] 0x80, m_bDealWithNoMemory pola utuh), global
//   ObjPipeline+3 pool tertulis, panggilan kedua menimpa.
//
// Kalau slot GOT sink/global wajib mana pun tidak ada di
// salah satu DSO (panggilan langsung / nama slot di luar
// kandidat), setup case terkait gagal eksplisit: klaim
// tidak diturunkan ke bukti state-akhir saja dan simbol
// tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja, jangan build/run/commit);
// keberadaan slot GOT ke-37 sink wajib + 9 global di kedua
// DSO dan nama slot rev-nya belum terverifikasi tanpa run.
// Integrator: regen cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py. Case yang lulus
// menaikkan tepat simbol daftarnya; tidak ada yang verified
// karena ditulis.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <limits>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace wave78 {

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
    std::snprintf(buf, sizeof buf, "%.4f", (double)v);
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
std::string hashBytes(const unsigned char* p, size_t n) {
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; ++i) {
        h ^= p[i];
        h *= 1099511628211ull;
    }
    char buf[32];
    std::snprintf(buf, sizeof buf, "%016llx",
                  (unsigned long long)h);
    return buf;
}

struct Fixture {
    alignas(16) unsigned char surface[0xA60];
    char lineBufs[16][256];
    alignas(16) unsigned char engine[0x280];
    void* enginePtr = nullptr;
    alignas(16) unsigned char memFuncsArg[0x20];
    alignas(16) unsigned char freeStruct[0x38];
    alignas(16) unsigned char heapStruct[0x38];
    alignas(16) unsigned char blocks[4][0x600];
    alignas(16) unsigned char fade[0xA20];
    alignas(16) unsigned char sources[8][0x40];
    int32_t numChannels = 0;
    alignas(16) unsigned char threadArena[0x400];
    int32_t threadOff = 0;
    alignas(16) unsigned char generator[0x20];
    void* modelPtrs[512];
    alignas(16) unsigned char modelInfos[8][0x80];
    alignas(16) unsigned char colModels[8][0x40];
    alignas(16) unsigned char entities[8][0x40];
    alignas(16) unsigned char entityMats[8][0x40];
    alignas(16) unsigned char camera[0x9C0];
    alignas(16) unsigned char cameraMat[0x40];
    alignas(16) unsigned char ped[0x40];
    alignas(16) unsigned char pedMat[0x40];
    float outVec[3];
    float posVec[3];
    alignas(16) unsigned char image[0x7B0];
    alignas(16) unsigned char imgData[96 * 16];
    alignas(16) unsigned char dataBlock[64];
    void* nvLogPtr = nullptr;
    int32_t outW = 0;
    int32_t outH = 0;
    uint8_t outAlpha = 0;
    uint8_t outCube = 0;
    alignas(16) unsigned char pipeArena[0x28000];
    int32_t pipeOff = 0;
    void* objPipePtr = nullptr;
    void* envPoolPtr = nullptr;
    void* atmPoolPtr = nullptr;
    void* specPoolPtr = nullptr;
    alignas(16) unsigned char other[0x40];
};
Fixture g_fix[2];
int g_side = 0;
void* g_spawnProc[2] = {nullptr, nullptr};
void* g_andRun[2] = {nullptr, nullptr};
void* g_lastSpawn = nullptr;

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
        {F.surface, sizeof F.surface, "SURFACE"},
        {reinterpret_cast<const unsigned char*>(F.lineBufs),
         sizeof F.lineBufs, "LINEBUF"},
        {F.engine, sizeof F.engine, "ENGINE"},
        {F.memFuncsArg, sizeof F.memFuncsArg, "MEMFUNCS"},
        {F.freeStruct, sizeof F.freeStruct, "FREESTRUCT"},
        {F.heapStruct, sizeof F.heapStruct, "HEAPSTRUCT"},
        {F.blocks[0], sizeof F.blocks, "BLOCKS"},
        {F.fade, sizeof F.fade, "FADE"},
        {F.sources[0], sizeof F.sources, "SOURCES"},
        {F.threadArena, sizeof F.threadArena, "TARENA"},
        {F.generator, sizeof F.generator, "GENERATOR"},
        {reinterpret_cast<const unsigned char*>(F.modelPtrs),
         sizeof F.modelPtrs, "MODELPTRS"},
        {F.modelInfos[0], sizeof F.modelInfos, "MODELINFO"},
        {F.colModels[0], sizeof F.colModels, "COLMODEL"},
        {F.entities[0], sizeof F.entities, "ENTITIES"},
        {F.entityMats[0], sizeof F.entityMats, "ENTITYMAT"},
        {F.camera, sizeof F.camera, "CAMERA"},
        {F.cameraMat, sizeof F.cameraMat, "CAMMAT"},
        {F.ped, sizeof F.ped, "PED"},
        {F.pedMat, sizeof F.pedMat, "PEDMAT"},
        {reinterpret_cast<const unsigned char*>(F.outVec),
         sizeof F.outVec, "OUTVEC"},
        {reinterpret_cast<const unsigned char*>(F.posVec),
         sizeof F.posVec, "POSVEC"},
        {F.image, sizeof F.image, "IMAGE"},
        {F.imgData, sizeof F.imgData, "IMGDATA"},
        {F.dataBlock, sizeof F.dataBlock, "DATABLOCK"},
        {F.pipeArena, sizeof F.pipeArena, "PARENA"},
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
    std::vector<std::string> lines;
    size_t lineIdx = 0;
    Queue rwMallocPick; // -1=null, else indeks BLOCKS
    Queue memAllocPick; // 0=null, 1=HEAPSTRUCT
    uint64_t curTime = 1000;
    std::vector<float> volQueue;
    size_t volIdx = 0;
    Queue threadRc;
    int32_t schedMin = 10;
    int32_t schedMax = 50;
    int32_t schedPrio = 7;
    int32_t findCount = 0;
    std::vector<int> findEntities;
    int32_t playerPick = 0; // 0=null, 1=PED
    Queue glError;
    Queue texId;
    int32_t loadPick = 1; // 0=null, 1=IMAGE
    int32_t pipePick = 1; // 0=null, 1=OTHER
};
Preset g_pre;
void resetRun() {
    g_out.clear();
    g_pre = Preset{};
    g_lastSpawn = nullptr;
}
long long qnext(Queue& q, long long def, std::string& mark) {
    return q.next(def, mark);
}
std::string strArg(const char* s) {
    if (!s) return "null";
    return std::string("\"") + s + "\"";
}

// ---------------------------------------------------------- perekam
void rec_SetDir(const char* dir) {
    out("CFileMgr::SetDir(" + strArg(dir) + ")");
}
uint64_t rec_OpenFile(const char* name, const char* mode) {
    out("CFileMgr::OpenFile(" + strArg(name) + "," +
        strArg(mode) + ")->0x1234");
    return 0x1234;
}
char* rec_LoadLine(uint64_t file) {
    Fixture& F = g_fix[g_side];
    if (g_pre.lineIdx >= g_pre.lines.size()) {
        out("CFileLoader::LoadLine(" + unum(file) + ")->null");
        return nullptr;
    }
    size_t idx = g_pre.lineIdx++;
    std::string line = g_pre.lines[idx];
    char* buf = F.lineBufs[idx % 16];
    std::memset(buf, 0x5A, 256);
    std::memcpy(buf, line.c_str(), line.size() + 1);
    out("CFileLoader::LoadLine(" + unum(file) + ")->" +
        strArg(buf));
    return buf;
}
int32_t rec_CloseFile(uint64_t file) {
    out("CFileMgr::CloseFile(" + unum(file) + ")->7");
    return 7;
}
void* rec_RwMalloc(size_t size) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long pick = qnext(g_pre.rwMallocPick, 0, mark);
    void* ret = nullptr;
    if (pick >= 0 && pick < 4) {
        ret = F.blocks[pick];
        std::memset(ret, 0x5A, 0x600);
    }
    out("rwmalloc(" + unum(size) + ")->" + tagPtr(ret) + mark);
    return ret;
}
void rec_RwFree(void* p) { out("rwfree(" + tagPtr(p) + ")"); }
void* rec_RwRealloc(void* p, size_t size) {
    out("rwrealloc(" + tagPtr(p) + "," + unum(size) + ")->null");
    return nullptr;
}
void* rec_RwCalloc(size_t n, size_t size) {
    out("rwcalloc(" + unum(n) + "," + unum(size) + ")->null");
    return nullptr;
}
void* rec_MemAlloc(void* master) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long pick = qnext(g_pre.memAllocPick, 1, mark);
    void* ret = pick ? (void*)F.heapStruct : nullptr;
    if (ret) std::memset(ret, 0x5A, 0x38);
    out("memoryAlloc(" + tagPtr(master) + ")->" + tagPtr(ret) +
        mark);
    return ret;
}
void* rec_MemFree(void* master, void* entry) {
    out("memoryFree(" + tagPtr(master) + "," + tagPtr(entry) +
        ")->" + tagPtr(master));
    return master;
}
uint64_t rec_GetTime() {
    out("CAEAudioUtility::GetCurrentTimeInMilliseconds()->" +
        unum(g_pre.curTime));
    return g_pre.curTime;
}
float rec_GetVolume(void* self) {
    float v = 0.0f;
    std::string mark;
    if (g_pre.volIdx < g_pre.volQueue.size())
        v = g_pre.volQueue[g_pre.volIdx++];
    else
        mark = ":EMPTY";
    out("OALSource::GetVolume(" + tagPtr(self) + ")->" +
        fnum(v) + mark);
    return v;
}
void rec_SetVolume(void* self, float volume) {
    out("OALSource::SetVolume(" + tagPtr(self) + "," +
        fnum(volume) + ")");
    wr<float>(self, 0x34, volume);
}
void rec_Unqueue(void* self) {
    out("OALSource::UnqueueBuffers(" + tagPtr(self) + ")");
}
void rec_AlSourceStop(uint32_t source) {
    out("alSourceStop(" + unum(source) + ")");
}
void rec_Release(void* self) {
    out("OALBase::Release(" + tagPtr(self) + ")");
}
uint32_t rec_DummyThreadFn(void* arg) {
    out("dummyThreadFn(" + tagPtr(arg) + ")");
    return 0;
}
void* rec_Malloc(size_t size) {
    Fixture& F = g_fix[g_side];
    int32_t off = (F.threadOff + 15) & ~15;
    void* ret = F.threadArena + off;
    std::memset(ret, 0x5A, size);
    F.threadOff = off + (int32_t)size;
    out("malloc(" + unum(size) + ")->" + tagPtr(ret));
    return ret;
}
void rec_Free(void* p) { out("free(" + tagPtr(p) + ")"); }
char* rec_Strcpy(char* dst, const char* src) {
    out("strcpy(" + tagPtr(dst) + "," + strArg(src) + ")");
    size_t n = std::strlen(src) + 1;
    std::memcpy(dst, src, n);
    return dst;
}
char* rec_Strncpy(char* dst, const char* src, size_t n) {
    out("strncpy(" + tagPtr(dst) + "," + strArg(src) + "," +
        unum(n) + ")");
    size_t i = 0;
    for (; i < n && src[i]; ++i) dst[i] = src[i];
    for (; i < n; ++i) dst[i] = 0;
    return dst;
}
int32_t rec_AttrInit(void* attr) {
    out("pthread_attr_init(" + tagPtr(attr) + ")->0");
    std::memset(attr, 0xA5, 0x38);
    return 0;
}
int32_t rec_AttrGetStack(void* attr, size_t* size) {
    out("pthread_attr_getstacksize(" + tagPtr(attr) +
        ")->8388608");
    *size = 8388608;
    return 0;
}
int32_t rec_SchedMin(int32_t policy) {
    out("sched_get_priority_min(" + num(policy) + ")->" +
        num(g_pre.schedMin));
    return g_pre.schedMin;
}
int32_t rec_SchedMax(int32_t policy) {
    out("sched_get_priority_max(" + num(policy) + ")->" +
        num(g_pre.schedMax));
    return g_pre.schedMax;
}
int32_t rec_AttrGetSched(void* attr, void* param) {
    out("pthread_attr_getschedparam(" + tagPtr(attr) + ")->prio=" +
        num(g_pre.schedPrio));
    wr<int32_t>(param, 0, g_pre.schedPrio);
    return 0;
}
int32_t rec_AttrSetSched(void* attr, const void* param) {
    out("pthread_attr_setschedparam(" + tagPtr(attr) +
        ",prio=" + num(rd<int32_t>(param, 0)) + ")->0");
    return 0;
}
std::string fnTag(void* fn) {
    if (fn == g_spawnProc[g_side]) return "NVThreadSpawnProc";
    if (fn == g_andRun[g_side]) return "ANDRunThread";
    if (fn == reinterpret_cast<void*>(&rec_DummyThreadFn))
        return "dummyThreadFn";
    return "BADFN";
}
int32_t rec_PthreadCreate(void* tid, void* attr, void* entry,
                          void* arg) {
    Fixture& F = g_fix[g_side];
    std::string mark;
    long long rc = qnext(g_pre.threadRc, 0, mark);
    g_lastSpawn = arg;
    const unsigned char* spawn =
        static_cast<const unsigned char*>(arg);
    out("pthread_create(" + tagPtr(tid) + "," + tagPtr(attr) +
        "," + fnTag(entry) + ",spawn(handle=" +
        tagPtr(rd<void*>(spawn, 0x00)) + ",entry=" +
        fnTag(rd<void*>(spawn, 0x08)) + ",nameHex=" +
        hexBytes(spawn + 0x10, 0x20) + "))->" + num(rc) + mark);
    if (rc == 0) wr<uint64_t>(tid, 0, 0xABC);
    (void)F;
    return (int32_t)rc;
}
int32_t rec_PthreadSetSched(uint64_t tid, int32_t policy,
                            const void* param) {
    out("pthread_setschedparam(" + unum(tid) + "," + num(policy) +
        ",prio=" + num(rd<int32_t>(param, 0)) + ")->0");
    return 0;
}
int32_t rec_PthreadSetName(uint64_t tid, const char* name) {
    out("pthread_setname_np(" + unum(tid) + "," + strArg(name) +
        ")->0");
    return 0;
}
void rec_FindObjects(const float* pos, float radius, bool dist2D,
                     int16_t* count, int16_t maxCount,
                     void** entities, bool buildings, bool vehicles,
                     bool peds, bool objects, bool dummies) {
    Fixture& F = g_fix[g_side];
    out("CWorld::FindObjectsKindaColliding(pos=(" + fnum(pos[0]) +
        "," + fnum(pos[1]) + "," + fnum(pos[2]) + "),radius=" +
        fnum(radius) + ",dist2D=" + num(dist2D ? 1 : 0) +
        ",max=" + num(maxCount) + ",flags=" +
        num(buildings ? 1 : 0) + num(vehicles ? 1 : 0) +
        num(peds ? 1 : 0) + num(objects ? 1 : 0) +
        num(dummies ? 1 : 0) + ")->count=" +
        num(g_pre.findCount));
    *count = (int16_t)g_pre.findCount;
    for (size_t i = 0; i < g_pre.findEntities.size() && i < 8; ++i)
        entities[i] = F.entities[g_pre.findEntities[i]];
}
void* rec_FindPlayerPed(int32_t idx) {
    Fixture& F = g_fix[g_side];
    void* ret = g_pre.playerPick ? (void*)F.ped : nullptr;
    out("FindPlayerPed(" + num(idx) + ")->" + tagPtr(ret));
    return ret;
}
uint32_t rec_GlGetError() {
    std::string mark;
    long long v = qnext(g_pre.glError, 0, mark);
    out("glGetError()->" + num(v) + mark);
    return (uint32_t)v;
}
void rec_GlGenTextures(int32_t n, uint32_t* textures) {
    std::string mark;
    long long v = qnext(g_pre.texId, 4242, mark);
    if (textures && n > 0) textures[0] = (uint32_t)v;
    out("glGenTextures(" + num(n) + ")->" + num(v) + mark);
}
void rec_GlBindTexture(uint32_t target, uint32_t texture) {
    out("glBindTexture(" + unum(target) + "," + unum(texture) +
        ")");
}
void rec_GlCompressed(uint32_t target, int32_t level,
                      int32_t format, int32_t w, int32_t h,
                      int32_t border, int32_t size,
                      const void* data) {
    out("glCompressedTexImage2D(" + unum(target) + "," +
        num(level) + "," + num(format) + "," + num(w) + "," +
        num(h) + "," + num(border) + "," + num(size) + "," +
        tagPtr(data) + ")");
}
void rec_GlTexImage(uint32_t target, int32_t level,
                    int32_t internal, int32_t w, int32_t h,
                    int32_t border, uint32_t format, uint32_t type,
                    const void* data) {
    out("glTexImage2D(" + unum(target) + "," + num(level) + "," +
        num(internal) + "," + num(w) + "," + num(h) + "," +
        num(border) + "," + unum(format) + "," + unum(type) +
        "," + tagPtr(data) + ")");
}
void rec_GlTexParam(uint32_t target, uint32_t pname, float value) {
    out("glTexParameterf(" + unum(target) + "," + unum(pname) +
        "," + fnum(value) + ")");
}
void rec_NvLogError(const char* msg, const char* extra) {
    out("NVLogError(" + strArg(msg) + "," + strArg(extra) + ")");
}
void* rec_NvLoad(const char* path, int32_t flip) {
    Fixture& F = g_fix[g_side];
    void* ret = g_pre.loadPick ? (void*)F.image : nullptr;
    out("NVHHDDSLoad(" + strArg(path) + "," + num(flip) + ")->" +
        tagPtr(ret));
    return ret;
}
void rec_DeleteArray(void* p, size_t size) {
    (void)size;
    out("operator delete[](" + tagPtr(p) + ")");
}
void rec_Delete(void* p, size_t size) {
    (void)size;
    out("operator delete(" + tagPtr(p) + ")");
}
void* rec_ObjPipe() {
    Fixture& F = g_fix[g_side];
    void* ret = g_pre.pipePick ? (void*)F.other : nullptr;
    out("CCustomCarEnvMapPipeline::CreateCustomOpenGLObjPipe()->" +
        tagPtr(ret));
    return ret;
}
void* rec_OpNew(size_t size) {
    Fixture& F = g_fix[g_side];
    int32_t off = (F.pipeOff + 15) & ~15;
    void* ret = F.pipeArena + off;
    std::memset(ret, 0x3C, size);
    F.pipeOff = off + (int32_t)size;
    out("operator new(" + unum(size) + ")->" + tagPtr(ret));
    return ret;
}
void* rec_OpNewArray(size_t size) {
    Fixture& F = g_fix[g_side];
    int32_t off = (F.pipeOff + 15) & ~15;
    void* ret = F.pipeArena + off;
    std::memset(ret, 0x3C, size);
    F.pipeOff = off + (int32_t)size;
    out("operator new[](" + unum(size) + ")->" + tagPtr(ret));
    return ret;
}

void seedBase(int side) {
    g_side = side;
    Fixture& F = g_fix[side];
    std::memset(static_cast<void*>(&F), 0x5A, sizeof F);
    for (int i = 0; i < 52; ++i)
        wr<float>(F.surface, (size_t)i * 4, -777.0f);
    F.enginePtr = F.engine;
    auto seedMemFuncs = [](unsigned char* base) {
        wr<void*>(base, 0x00, reinterpret_cast<void*>(&rec_RwMalloc));
        wr<void*>(base, 0x08, reinterpret_cast<void*>(&rec_RwFree));
        wr<void*>(base, 0x10,
                  reinterpret_cast<void*>(&rec_RwRealloc));
        wr<void*>(base, 0x18,
                  reinterpret_cast<void*>(&rec_RwCalloc));
    };
    seedMemFuncs(F.engine + 0x248);
    seedMemFuncs(F.memFuncsArg);
    wr<void*>(F.engine, 0x268,
              reinterpret_cast<void*>(&rec_MemAlloc));
    wr<void*>(F.engine, 0x270,
              reinterpret_cast<void*>(&rec_MemFree));
    for (int i = 0; i < 64; ++i) {
        unsigned char* req = F.fade + 0x08 + i * 0x28;
        wr<void*>(req, 0x00, nullptr);
        wr<float>(req, 0x08, 0.0f);
        wr<float>(req, 0x0C, 0.0f);
        wr<float>(req, 0x10, 0.0f);
        wr<float>(req, 0x14, 0.0f);
        wr<uint8_t>(req, 0x18, 0);
        wr<uint16_t>(req, 0x1A, 0);
        wr<int32_t>(req, 0x1C, 0);
        wr<uint32_t>(req, 0x20, 0);
    }
    wr<uint32_t>(F.fade, 0xA10, 111);
    F.numChannels = 10;
    for (int i = 0; i < 8; ++i) {
        wr<uint32_t>(F.sources[i], 0x0C, (uint32_t)(100 + i));
        wr<int32_t>(F.sources[i], 0x10, 1);
        wr<uint32_t>(F.sources[i], 0x30, 55);
        wr<float>(F.sources[i], 0x34, 9.0f);
        wr<int32_t>(F.sources[i], 0x38, 0x1012);
        wr<uint8_t>(F.sources[i], 0x3C, 0);
    }
    F.threadOff = 0;
    wr<int16_t>(F.generator, 0x04, 80);
    wr<int16_t>(F.generator, 0x06, -40);
    wr<int16_t>(F.generator, 0x08, 16);
    wr<uint8_t>(F.generator, 0x0D, 0xA0);
    for (int i = 0; i < 512; ++i) F.modelPtrs[i] = nullptr;
    for (int i = 0; i < 8; ++i) {
        wr<void*>(F.modelInfos[i], 0x30, F.colModels[i]);
        wr<float>(F.colModels[i], 0x08, -1.0f);
        wr<float>(F.colModels[i], 0x14, 1.0f);
        wr<float>(F.colModels[i], 0x24, 3.0f);
        wr<void*>(F.entities[i], 0x18, nullptr);
        wr<float>(F.entities[i], 0x10, 2.0f);
        wr<int16_t>(F.entities[i], 0x32, (int16_t)(20 + i));
        F.modelPtrs[20 + i] = F.modelInfos[1 + (i % 7)];
    }
    F.modelPtrs[5] = F.modelInfos[0];
    wr<void*>(F.camera, 0x18, nullptr);
    wr<float>(F.camera, 0x08, 100.0f);
    wr<float>(F.camera, 0x0C, 200.0f);
    wr<float>(F.camera, 0x10, 30.0f);
    wr<uint8_t>(F.camera, 0x5F, 0);
    for (int i = 0; i < 3; ++i)
        wr<int16_t>(F.camera, 0x178 + i * 0x228 + 0x0E, 1);
    const float matVals[12] = {1, 2, 3, 0, 4, 5, 6, 0,
                               7, 8, 9, 0};
    for (int i = 0; i < 12; ++i)
        wr<float>(F.camera, 0x970 + (size_t)i * 4, matVals[i]);
    wr<void*>(F.ped, 0x18, nullptr);
    wr<float>(F.ped, 0x08, 103.0f);
    wr<float>(F.ped, 0x0C, 204.0f);
    wr<float>(F.ped, 0x10, 30.0f);
    F.outVec[0] = 777.0f;
    F.outVec[1] = 888.0f;
    F.outVec[2] = 999.0f;
    F.posVec[0] = 110.0f;
    F.posVec[1] = 210.0f;
    F.posVec[2] = 40.0f;
    for (int i = 0; i < 96; ++i) {
        wr<void*>(F.image, 0x30 + (size_t)i * 8,
                  F.imgData + i * 16);
        wr<int32_t>(F.image, 0x330 + (size_t)i * 4, 1000 + i);
    }
    wr<void*>(F.image, 0x28, F.dataBlock);
    F.nvLogPtr = reinterpret_cast<void*>(&rec_NvLogError);
    F.outW = -11;
    F.outH = -22;
    F.outAlpha = 0xEE;
    F.outCube = 0xDD;
    F.pipeOff = 0;
    F.objPipePtr = nullptr;
    F.envPoolPtr = F.other;
    F.atmPoolPtr = F.other;
    F.specPoolPtr = F.other;
}
void seedImage(int side, int32_t w, int32_t h, int32_t compressed,
               int32_t numMipmaps, int32_t cubemap,
               int32_t format, int32_t alpha) {
    Fixture& F = g_fix[side];
    wr<int32_t>(F.image, 0x00, w);
    wr<int32_t>(F.image, 0x04, h);
    wr<int32_t>(F.image, 0x08, 4);
    wr<int32_t>(F.image, 0x0C, 0x1401);
    wr<int32_t>(F.image, 0x10, 4);
    wr<int32_t>(F.image, 0x14, compressed);
    wr<int32_t>(F.image, 0x18, numMipmaps);
    wr<int32_t>(F.image, 0x1C, cubemap);
    wr<int32_t>(F.image, 0x20, format);
    wr<int32_t>(F.image, 0x24, alpha);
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

constexpr uint32_t kM_surface = 1u << 0;
constexpr uint32_t kM_freelist = 1u << 1;
constexpr uint32_t kM_smooth = 1u << 2;
constexpr uint32_t kM_thread = 1u << 3;
constexpr uint32_t kM_blockage = 1u << 4;
constexpr uint32_t kM_getpos = 1u << 5;
constexpr uint32_t kM_nvdds = 1u << 6;
constexpr uint32_t kM_createpipe = 1u << 7;

struct Sink {
    const char* name;
    const char* alt; // kandidat nama kedua, boleh null
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_ZN8CFileMgr6SetDirEPKc", nullptr,
     reinterpret_cast<void*>(&rec_SetDir), kM_surface},
    {"_ZN8CFileMgr8OpenFileEPKcS1_", nullptr,
     reinterpret_cast<void*>(&rec_OpenFile), kM_surface},
    {"_ZN11CFileLoader8LoadLineEy", nullptr,
     reinterpret_cast<void*>(&rec_LoadLine), kM_surface},
    {"_ZN8CFileMgr9CloseFileEy", nullptr,
     reinterpret_cast<void*>(&rec_CloseFile), kM_surface},
    {"_ZN15CAEAudioUtility28GetCurrentTimeInMillisecondsEv",
     nullptr, reinterpret_cast<void*>(&rec_GetTime), kM_smooth},
    {"_ZN9OALSource9GetVolumeEv", nullptr,
     reinterpret_cast<void*>(&rec_GetVolume), kM_smooth},
    {"_ZN9OALSource9SetVolumeEf", nullptr,
     reinterpret_cast<void*>(&rec_SetVolume), kM_smooth},
    {"_ZN9OALSource14UnqueueBuffersEv", nullptr,
     reinterpret_cast<void*>(&rec_Unqueue), kM_smooth},
    {"alSourceStop", nullptr,
     reinterpret_cast<void*>(&rec_AlSourceStop), kM_smooth},
    {"_ZN7OALBase7ReleaseEv", nullptr,
     reinterpret_cast<void*>(&rec_Release), kM_smooth},
    {"malloc", nullptr, reinterpret_cast<void*>(&rec_Malloc),
     kM_thread},
    {"free", nullptr, reinterpret_cast<void*>(&rec_Free),
     kM_thread},
    {"strcpy", nullptr, reinterpret_cast<void*>(&rec_Strcpy),
     kM_thread},
    {"strncpy", nullptr, reinterpret_cast<void*>(&rec_Strncpy),
     kM_thread},
    {"pthread_attr_init", nullptr,
     reinterpret_cast<void*>(&rec_AttrInit), kM_thread},
    {"pthread_attr_getstacksize", nullptr,
     reinterpret_cast<void*>(&rec_AttrGetStack), kM_thread},
    {"sched_get_priority_min", nullptr,
     reinterpret_cast<void*>(&rec_SchedMin), kM_thread},
    {"sched_get_priority_max", nullptr,
     reinterpret_cast<void*>(&rec_SchedMax), kM_thread},
    {"pthread_attr_getschedparam", nullptr,
     reinterpret_cast<void*>(&rec_AttrGetSched), kM_thread},
    {"pthread_attr_setschedparam", nullptr,
     reinterpret_cast<void*>(&rec_AttrSetSched), kM_thread},
    {"pthread_create", nullptr,
     reinterpret_cast<void*>(&rec_PthreadCreate), kM_thread},
    {"pthread_setschedparam", nullptr,
     reinterpret_cast<void*>(&rec_PthreadSetSched), kM_thread},
    {"pthread_setname_np", nullptr,
     reinterpret_cast<void*>(&rec_PthreadSetName), kM_thread},
    {"_ZN6CWorld25FindObjectsKindaCollidingERK7CVectorfbPss"
     "PP7CEntitybbbbb",
     nullptr, reinterpret_cast<void*>(&rec_FindObjects),
     kM_blockage},
    {"_Z13FindPlayerPedi", nullptr,
     reinterpret_cast<void*>(&rec_FindPlayerPed), kM_getpos},
    {"glGetError", nullptr,
     reinterpret_cast<void*>(&rec_GlGetError), kM_nvdds},
    {"_Z11NVHHDDSLoadPKci", nullptr,
     reinterpret_cast<void*>(&rec_NvLoad), kM_nvdds},
    {"glGenTextures", nullptr,
     reinterpret_cast<void*>(&rec_GlGenTextures), kM_nvdds},
    {"glBindTexture", nullptr,
     reinterpret_cast<void*>(&rec_GlBindTexture), kM_nvdds},
    {"glCompressedTexImage2D", nullptr,
     reinterpret_cast<void*>(&rec_GlCompressed), kM_nvdds},
    {"glTexImage2D", nullptr,
     reinterpret_cast<void*>(&rec_GlTexImage), kM_nvdds},
    {"glTexParameterf", nullptr,
     reinterpret_cast<void*>(&rec_GlTexParam), kM_nvdds},
    {"_ZdaPv", "_ZdaPvm",
     reinterpret_cast<void*>(&rec_DeleteArray), kM_nvdds},
    {"_ZdlPv", "_ZdlPvm", reinterpret_cast<void*>(&rec_Delete),
     kM_nvdds},
    {"_ZN24CCustomCarEnvMapPipeline25CreateCustomOpenGLObjPipeEv",
     nullptr, reinterpret_cast<void*>(&rec_ObjPipe),
     kM_createpipe},
    {"_Znwm", nullptr, reinterpret_cast<void*>(&rec_OpNew),
     kM_createpipe},
    {"_Znam", nullptr, reinterpret_cast<void*>(&rec_OpNewArray),
     kM_createpipe},
};

using SurfaceFn = void (*)(void*);
using FreeListFn = void* (*)(uint32_t, uint32_t, uint32_t, uint32_t,
                             void*);
using SmoothFn = void (*)(void*);
using ThreadFn = void* (*)(void*, void*, uint32_t, const char*,
                           int32_t, int32_t);
using BlockageFn = int32_t (*)(void*, int32_t);
using GetPosFn = void (*)(float*, float*);
using NvDdsFn = uint32_t (*)(const char*, uint8_t, uint8_t, int32_t*,
                             int32_t*, uint8_t*, uint8_t*);
using CreatePipeFn = int32_t (*)();
using MemOpenFn = int32_t (*)(const void*);
using FreeEnableFn = void (*)(int32_t);
using FreeDestroyFn = int32_t (*)(void*);
using MemCloseFn = void (*)();
struct Fns {
    SurfaceFn surface[2];
    FreeListFn freelist[2];
    SmoothFn smooth[2];
    ThreadFn thread[2];
    BlockageFn blockage[2];
    GetPosFn getpos[2];
    NvDdsFn nvdds[2];
    CreatePipeFn createpipe[2];
    // Seeder/probe asli tak-diklaim untuk statik bamemory +
    // identitas entry thread.
    MemOpenFn memOpen[2];
    FreeEnableFn freeEnable[2];
    FreeDestroyFn freeDestroy[2];
    MemCloseFn memClose[2];
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    if (!c.pair("_ZN14SurfaceInfos_c18LoadAdhesiveLimitsEv",
                f.surface[0], f.surface[1]) ||
        !c.pair("_ZL14FreeListCreatejjjjP10RwFreeList",
                f.freelist[0], f.freelist[1]) ||
        !c.pair("_ZN19CAESmoothFadeThread7ServiceEv",
                f.smooth[0], f.smooth[1]) ||
        !c.pair("_Z15OS_ThreadLaunchPFjPvES_jPKci16OSThreadPriority",
                f.thread[0], f.thread[1]) ||
        !c.pair("_ZN13CCarGenerator16CheckForBlockageEi",
                f.blockage[0], f.blockage[1]) ||
        !c.pair("_ZN19CAEAudioEnvironment27GetPositionRelativeTo"
                "CameraEP7CVectorS1_",
                f.getpos[0], f.getpos[1]) ||
        !c.pair("_Z24NvCreateTextureFromDDSExPKchhPiS1_PhS2_",
                f.nvdds[0], f.nvdds[1]) ||
        !c.pair("_ZN24CCustomCarEnvMapPipeline10CreatePipeEv",
                f.createpipe[0], f.createpipe[1]) ||
        !c.pair("_Z13_rwMemoryOpenPK17RwMemoryFunctions",
                f.memOpen[0], f.memOpen[1]) ||
        !c.pair("_Z17_rwFreeListEnablei", f.freeEnable[0],
                f.freeEnable[1]) ||
        !c.pair("_Z17RwFreeListDestroyP10RwFreeList",
                f.freeDestroy[0], f.freeDestroy[1]) ||
        !c.pair("_Z14_rwMemoryClosev", f.memClose[0],
                f.memClose[1]))
        return false;
    void* spawnProc[2];
    void* andRun[2];
    if (!c.pair("_ZL17NVThreadSpawnProcPv", spawnProc[0],
                spawnProc[1]) ||
        !c.pair("_Z12ANDRunThreadPv", andRun[0], andRun[1]))
        return false;
    g_spawnProc[0] = spawnProc[0];
    g_spawnProc[1] = spawnProc[1];
    g_andRun[0] = andRun[0];
    g_andRun[1] = andRun[1];
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = reinterpret_cast<void*>(f.surface[side]);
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
            const char* names[2] = {sink.name, sink.alt};
            for (const char* nm : names) {
                if (!nm) continue;
                if (side)
                    patchSlots(side, std::string("rev_") + nm,
                               sink.fn, found);
                patchSlots(side, nm, sink.fn, found);
            }
            c.check(found,
                    (std::string("w78 slot GOT ") +
                     (side ? "rev " : "orig ") + sink.name)
                        .c_str());
            if (!found) ok = false;
        }
        struct Global {
            const char* name;
            void* value;
            uint32_t mask;
        };
        Fixture& F = g_fix[side];
        const Global globals[] = {
            {"RwEngineInstance", (void*)&F.enginePtr, kM_freelist},
            {"g_numSoundChannelsUsed", (void*)&F.numChannels,
             kM_smooth},
            {"_ZN10CModelInfo16ms_modelInfoPtrsE",
             (void*)F.modelPtrs, kM_blockage},
            {"TheCamera", (void*)F.camera, kM_getpos},
            {"NVLogError", (void*)&F.nvLogPtr, kM_nvdds},
            {"_ZN24CCustomCarEnvMapPipeline11ObjPipelineE",
             (void*)&F.objPipePtr, kM_createpipe},
            {"_ZN24CCustomCarEnvMapPipeline24m_gEnvMapPipeMatData"
             "PoolE",
             (void*)&F.envPoolPtr, kM_createpipe},
            {"_ZN24CCustomCarEnvMapPipeline24m_gEnvMapPipeAtmData"
             "PoolE",
             (void*)&F.atmPoolPtr, kM_createpipe},
            {"_ZN24CCustomCarEnvMapPipeline25m_gSpecMapPipeMatData"
             "PoolE",
             (void*)&F.specPoolPtr, kM_createpipe},
        };
        for (const Global& g : globals) {
            if (!(g.mask & want)) continue;
            bool found = false;
            if (side)
                patchSlots(side, std::string("rev_") + g.name,
                           g.value, found);
            patchSlots(side, g.name, g.value, found);
            c.check(found,
                    (std::string("w78 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w78 GOT patch sink+global sisa-kecil");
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

} // namespace wave78

// ------------------------------------------------------------- cases
DT_TEST(wave78, w78_adhesive,
        "_ZN14SurfaceInfos_c18LoadAdhesiveLimitsEv") {
    using namespace wave78;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_surface)) return;
    auto tableState = [](Fixture& F) {
        std::string t = "table=[";
        for (int i = 0; i < 52; ++i) {
            if (i) t += ",";
            t += fnum(rd<float>(F.surface, (size_t)i * 4));
        }
        return t + "]";
    };
    script(c,
           {"CFileMgr::SetDir(\"\")",
            "CFileMgr::OpenFile(\"data\\\\surface.dat\",\"rb\")"
            "->0x1234",
            "CFileLoader::LoadLine(4660)->null",
            "CFileMgr::CloseFile(4660)->7", "-777.0000"},
           {"BADPTR", ":EMPTY"},
           "w78 adhesive baris pertama null tabel utuh",
           [&](int side) {
               Fixture& F = g_fix[side];
               f.surface[side](F.surface);
               out(tableState(F));
           });
    script(c,
           {"LoadLine(4660)->\"; komentar\"",
            "LoadLine(4660)->\"\"", "table=[1.5000,-777.0000"},
           {"BADPTR", ":EMPTY"},
           "w78 adhesive komentar kosong lalu satu baris",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.lines = {"; komentar", "", "RUBBER 1.5"};
               f.surface[side](F.surface);
               out(tableState(F));
           });
    script(c,
           {"table=[1.0000,2.0000,0.0000,4.0000,0.0000,6.0000,"
            "2.0000,2.5000,3.0000,0.0000,5.5000,0.0000,"
            "0.0000,3.0000,3.5000,4.5000,0.0000,0.0000,"
            "4.0000,0.0000,4.5000,4.5000,5.0000,0.0000,"
            "0.0000,5.5000,0.0000,5.0000,5.5000,0.0000,"
            "6.0000,0.0000,0.0000,0.0000,0.0000,6.5000,"
            "-777.0000"},
           {"BADPTR", ":EMPTY"},
           "w78 adhesive enam baris segitiga mirror token strip",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.lines = {
                   "RUBBER 1.0",
                   "HARD\t2.0 2.5",
                   "ROAD - 3.0 3.5",
                   "LOOSE 4.0 -1.5 4.5 4.5",
                   "SAND - 5.5 - 5.0 5.5",
                   "WET 6.0 - - - - 6.5",
               };
               f.surface[side](F.surface);
               out(tableState(F));
           });
    script(c,
           {"7.0000,7.0000,7.0000,7.0000,7.0000,7.0000,7.0000,-777.0000"},
           {"BADPTR", ":EMPTY"},
           "w78 adhesive baris ketujuh overflow tanpa bound",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.lines = {
                   "A 1", "B 2 2", "C 3 3 3", "D 4 4 4 4",
                   "E 5 5 5 5 5", "F 6 6 6 6 6 6",
                   "G 7 7 7 7 7 7 7",
               };
               f.surface[side](F.surface);
               out(tableState(F));
           });
}

DT_TEST(wave78, w78_freelist,
        "_ZL14FreeListCreatejjjjP10RwFreeList") {
    using namespace wave78;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_freelist)) return;
    auto seedOpen = [&](int side, int32_t enabled) {
        Fixture& F = g_fix[side];
        f.freeEnable[side](1);
        int32_t rc = f.memOpen[side](F.memFuncsArg);
        out("seeder _rwMemoryOpen->" + num(rc));
        if (!enabled) f.freeEnable[side](0);
    };
    auto listState = [](const char* label, const void* p) {
        if (!p) {
            out(std::string(label) + "=null");
            return;
        }
        out(std::string(label) + "(" + tagPtr(p) +
            ",entrySize=" + unum(rd<uint32_t>(p, 0x00)) +
            ",perBlock=" + num(rd<int32_t>(p, 0x04)) +
            ",heapSize=" + unum(rd<uint32_t>(p, 0x08)) +
            ",align=" + unum(rd<uint32_t>(p, 0x0C)) +
            ",blockNext=" + tagPtr(rd<void*>(p, 0x10)) +
            ",blockPrev=" + tagPtr(rd<void*>(p, 0x18)) +
            ",flags=" + unum(rd<uint32_t>(p, 0x20)) +
            ",linkNext=" + tagPtr(rd<void*>(p, 0x28)) +
            ",linkPrev=" + tagPtr(rd<void*>(p, 0x30)) + ")");
    };
    auto blockState = [](const char* label, const unsigned char* b,
                         size_t heap) {
        out(std::string(label) + "(" + tagPtr(b) + ",next=" +
            tagPtr(rd<void*>(b, 0x00)) +
            ",prev=" + tagPtr(rd<void*>(b, 0x08)) +
            ",bitmap=" + hexBytes(b + 0x10, heap) + ")");
    };
    script(c,
           {"seeder _rwMemoryOpen->1", "rwmalloc(353)->BLOCKS",
            "rwmalloc(353)->BLOCKS+0x600",
            "list(FREESTRUCT,entrySize=32,perBlock=10,heapSize=2,"
            "align=16,blockNext=BLOCKS+0x600,blockPrev=BLOCKS,"
            "flags=3",
            "block0(BLOCKS,next=FREESTRUCT+0x10,"
            "prev=BLOCKS+0x600,bitmap=0000)",
            "block1(BLOCKS+0x600,next=BLOCKS,"
            "prev=FREESTRUCT+0x10,bitmap=0000)",
            "probe RwFreeListDestroy->1", "rwfree(BLOCKS+0x600)",
            "rwfree(BLOCKS)"},
           {"memoryAlloc", "memoryFree", ":EMPTY"},
           "w78 freelist in-place dua blok probe destroy",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedOpen(side, 1);
               g_pre.rwMallocPick.set({0, 1});
               void* lst = f.freelist[side](20, 10, 16, 2,
                                            F.freeStruct);
               listState("list", lst);
               blockState("block0", F.blocks[0], 2);
               blockState("block1", F.blocks[1], 2);
               int32_t rc = f.freeDestroy[side](lst);
               out("probe RwFreeListDestroy->" + num(rc));
           });
    script(c,
           {"memoryAlloc(BADPTR)->HEAPSTRUCT",
            "list(HEAPSTRUCT,entrySize=16,perBlock=7,heapSize=2,"
            "align=4,blockNext=HEAPSTRUCT+0x10,"
            "blockPrev=HEAPSTRUCT+0x10,flags=2",
            "probe RwFreeListDestroy->1",
            "memoryFree(BADPTR,HEAPSTRUCT)"},
           {"rwmalloc", "rwfree", ":EMPTY"},
           "w78 freelist heap alignment nol blok nol",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedOpen(side, 1);
               g_pre.memAllocPick.set({1});
               void* lst = f.freelist[side](13, 7, 0, 0, nullptr);
               listState("list", lst);
               int32_t rc = f.freeDestroy[side](lst);
               out("probe RwFreeListDestroy->" + num(rc));
               (void)F;
           });
    script(c,
           {"list(FREESTRUCT,entrySize=8,perBlock=4,heapSize=2,"
            "align=8,blockNext=FREESTRUCT+0x10,"
            "blockPrev=FREESTRUCT+0x10,flags=3"},
           {"rwmalloc", "memoryAlloc", ":EMPTY"},
           "w78 freelist disabled abaikan preallocate",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedOpen(side, 0);
               void* lst = f.freelist[side](8, 4, 8, 3,
                                            F.freeStruct);
               listState("list", lst);
               int32_t rc = f.freeDestroy[side](lst);
               out("probe RwFreeListDestroy->" + num(rc));
           });
    script(c,
           {"memoryAlloc(BADPTR)->null", "list=null"},
           {"rwmalloc", ":EMPTY"},
           "w78 freelist memoryAlloc null kembali null",
           [&](int side) {
               seedOpen(side, 1);
               g_pre.memAllocPick.set({0});
               void* lst = f.freelist[side](8, 4, 8, 1, nullptr);
               listState("list", lst);
           });
    script(c,
           {"rwmalloc(89)->BLOCKS", "rwmalloc(89)->null",
            "list=null", "rwfree(BLOCKS)",
            "struct(FREESTRUCT,entrySize=16,perBlock=4,"
            "heapSize=2,align=8",
            "flags=3"},
           {"memoryFree", ":EMPTY"},
           "w78 freelist gagal blok kedua in-place",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedOpen(side, 1);
               g_pre.rwMallocPick.set({0, -1});
               void* lst = f.freelist[side](16, 4, 8, 2,
                                            F.freeStruct);
               listState("list", lst);
               listState("struct", F.freeStruct);
           });
    script(c,
           {"seeder _rwMemoryClose", "rwmalloc(56)->BLOCKS",
            "list(BLOCKS,entrySize=16,perBlock=4,heapSize=2,"
            "align=8,blockNext=BLOCKS+0x600,blockPrev=BLOCKS+0x600,"
            "flags=2",
            "probe RwFreeListDestroy->1", "rwfree(BLOCKS+0x600)",
            "rwfree(BLOCKS)"},
           {"memoryAlloc", "memoryFree", ":EMPTY"},
           "w78 freelist sesudah close struct rwmalloc",
           [&](int side) {
               seedOpen(side, 1);
               f.memClose[side]();
               out("seeder _rwMemoryClose");
               g_pre.rwMallocPick.set({0, 1});
               void* lst = f.freelist[side](16, 4, 8, 1, nullptr);
               listState("list", lst);
               int32_t rc = f.freeDestroy[side](lst);
               out("probe RwFreeListDestroy->" + num(rc));
           });
}

DT_TEST(wave78, w78_smooth_fade,
        "_ZN19CAESmoothFadeThread7ServiceEv") {
    using namespace wave78;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_smooth)) return;
    auto seedReq = [](Fixture& F, int idx, int32_t state,
                      void* source, float startVol, float finishVol,
                      float volDiff, float currentVol, uint8_t stop,
                      uint16_t duration, uint32_t requested) {
        unsigned char* req = F.fade + 0x08 + idx * 0x28;
        wr<void*>(req, 0x00, source);
        wr<float>(req, 0x08, startVol);
        wr<float>(req, 0x0C, finishVol);
        wr<float>(req, 0x10, volDiff);
        wr<float>(req, 0x14, currentVol);
        wr<uint8_t>(req, 0x18, stop);
        wr<uint16_t>(req, 0x1A, duration);
        wr<int32_t>(req, 0x1C, state);
        wr<uint32_t>(req, 0x20, requested);
    };
    auto stateLog = [](Fixture& F) {
        std::string t = "state(time=" +
                        unum(rd<uint32_t>(F.fade, 0xA10)) +
                        ",channels=" + num(F.numChannels);
        for (int i = 0; i < 64; ++i) {
            const unsigned char* req = F.fade + 0x08 + i * 0x28;
            int32_t st = rd<int32_t>(req, 0x1C);
            if (st == 0 && !rd<void*>(req, 0x00)) continue;
            t += ",req" + num(i) + "(state=" + num(st) +
                 ",src=" + tagPtr(rd<void*>(req, 0x00)) +
                 ",cur=" + fnum(rd<float>(req, 0x14)) + ")";
        }
        for (int i = 0; i < 8; ++i) {
            t += ",src" + num(i) + "(vol=" +
                 fnum(rd<float>(F.sources[i], 0x34)) +
                 ",posOff=" + unum(rd<uint32_t>(F.sources[i], 0x30)) +
                 ",curState=" + num(rd<int32_t>(F.sources[i], 0x38)) +
                 ",stopped=" +
                 unum(rd<uint8_t>(F.sources[i], 0x3C)) + ")";
        }
        out(t + ")");
    };
    script(c,
           {"GetCurrentTimeInMilliseconds()->4294968296",
            "state(time=1000,channels=10"},
           {"GetVolume", "SetVolume", "Release", "BADPTR",
             ":EMPTY"},
           "w78 smooth semua idle truncasi waktu",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.curTime = 4294967296ull + 1000;
               f.smooth[side](F.fade);
               stateLog(F);
           });
    script(c,
           {"OALBase::Release(SOURCES)", "channels=7",
            "req2(state=1,src=null,cur=1.0000)"},
           {"GetVolume", "SetVolume", "BADPTR", ":EMPTY"},
           "w78 smooth cancelled idle active-null future",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.curTime = 1000;
               seedReq(F, 0, 2, F.sources[0], 0, 0, 0, 0, 0, 10,
                       0);
               seedReq(F, 1, 2, nullptr, 0, 0, 0, 0, 0, 10, 0);
               seedReq(F, 2, 1, nullptr, 0, 5, 5, 1, 0, 10, 0);
               seedReq(F, 3, 1, F.sources[1], 0, 5, 5, 1, 0, 10,
                       2000);
               seedReq(F, 63, 2, nullptr, 0, 0, 0, 0, 0, 10, 0);
               f.smooth[side](F.fade);
               stateLog(F);
           });
    script(c,
           {"OALSource::GetVolume(SOURCES)->-5.0050",
            "OALSource::SetVolume(SOURCES,-3.0000)",
            "OALSource::GetVolume(SOURCES+0x40)->0.0000",
            "channels=8"},
           {"alSourceStop", "UnqueueBuffers", "BADPTR", ":EMPTY"},
           "w78 smooth selesai dekat diterapkan jauh dibuang",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.curTime = 1000;
               g_pre.volQueue = {-5.005f, 0.0f};
               seedReq(F, 0, 1, F.sources[0], -10, -3, 7, -5, 0,
                       500, 500);
               seedReq(F, 1, 1, F.sources[1], -10, -3, 7, -5, 0,
                       500, 0);
               f.smooth[side](F.fade);
               stateLog(F);
           });
    script(c,
           {"OALSource::SetVolume(SOURCES,-20.0000)",
            "OALSource::UnqueueBuffers(SOURCES)",
            "alSourceStop(100)",
            "OALSource::SetVolume(SOURCES+0x40,-20.0000)",
            "alSourceStop(101)", "channels=8",
            "src0(vol=-20.0000,posOff=0,curState=4116,stopped=1)"},
           {"BADPTR", ":EMPTY"},
           "w78 smooth shouldStop preloop vs static",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.curTime = 1000;
               g_pre.volQueue = {0.0f, 0.0f};
               wr<int32_t>(F.sources[0], 0x10, 2);
               wr<int32_t>(F.sources[1], 0x10, 1);
               seedReq(F, 0, 1, F.sources[0], -10, -20, -10, -5,
                       1, 500, 0);
               seedReq(F, 1, 1, F.sources[1], -10, -20, -10, -5,
                       1, 500, 0);
               f.smooth[side](F.fade);
               stateLog(F);
           });
    script(c,
           {"OALSource::SetVolume(SOURCES,0.2376)",
            "req0(state=1,src=SOURCES,cur=0.2376)",
            "channels=10"},
           {"GetVolume", "Release", "BADPTR", ":EMPTY"},
           "w78 smooth berjalan ratio log10 pow",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.curTime = 1250;
               seedReq(F, 0, 1, F.sources[0], -10, 10, 20, -10,
                       0, 1000, 1000);
               f.smooth[side](F.fade);
               stateLog(F);
           });
}

DT_TEST(wave78, w78_thread_launch,
        "_Z15OS_ThreadLaunchPFjPvES_jPKci16OSThreadPriority") {
    using namespace wave78;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_thread)) return;
    auto handleState = [](void* handle) {
        const unsigned char* h =
            static_cast<const unsigned char*>(handle);
        out("handle(" + tagPtr(handle) + ",nameHex=" +
            hexBytes(h, 0x20) + ",data=" +
            tagPtr(rd<void*>(h, 0x20)) +
            ",tid=" + unum(rd<uint64_t>(h, 0x28)) +
            ",attrHash=" + hashBytes(h + 0x30, 0x38) +
            ",done=" + unum(rd<uint8_t>(h, 0x68)) +
            ",running=" + unum(rd<uint8_t>(h, 0x69)) +
            ",affinity=" + num(rd<int32_t>(h, 0x6C)) + ")");
        const unsigned char* data = rd<unsigned char*>(h, 0x20);
        out("data(fn=" + fnTag(rd<void*>(data, 0x00)) +
            ",arg=" + tagPtr(rd<void*>(data, 0x08)) +
            ",value=" + tagPtr(rd<void*>(data, 0x10)) + ")");
    };
    script(c,
           {"malloc(112)->TARENA", "malloc(24)->TARENA+0x70",
            "strcpy(TARENA,\"Worker\")",
            "pthread_attr_init(TARENA+0x30)->0",
            "sched_get_priority_min(0)->10",
            "sched_get_priority_max(0)->50",
            "pthread_attr_getschedparam(TARENA+0x30)->prio=7",
            "pthread_attr_setschedparam(TARENA+0x30,prio=36)->0",
            "malloc(48)->TARENA+0x90",
            "pthread_create(TARENA+0x28,TARENA+0x30,"
            "NVThreadSpawnProc,spawn(handle=TARENA,"
            "entry=ANDRunThread",
            "pthread_setschedparam(2748,0,prio=36)->0",
            "pthread_setname_np(2748,\"Worker\")->0",
            "data(fn=dummyThreadFn,arg=OTHER,value=null)"},
           {"free(", "BADPTR", "BADFN", ":EMPTY"},
           "w78 thread normal prioritas normal sukses",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.threadRc.set({0});
               void* handle = f.thread[side](
                   reinterpret_cast<void*>(&rec_DummyThreadFn),
                   F.other, 3, "Worker", 99, 1);
               handleState(handle);
           });
    script(c,
           {"strcpy(TARENA,\"AppThread\")",
            "pthread_attr_setschedparam(TARENA+0x30,prio=10)->0",
            "pthread_setname_np(2748,null)->0"},
           {"BADPTR", "BADFN", ":EMPTY"},
           "w78 thread nama null prioritas low",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.threadRc.set({0});
               void* handle = f.thread[side](
                   reinterpret_cast<void*>(&rec_DummyThreadFn),
                   F.other, 0, nullptr, 0, 0);
               handleState(handle);
           });
    script(c,
           {"pthread_attr_setschedparam(TARENA+0x30,prio=42)->0",
            "pthread_create", ")->11", "free(TARENA+0x90)",
            "pthread_setschedparam(0,0,prio=42)->0",
            "pthread_setname_np(0,\"High\")->0", "tid=0"},
           {"BADPTR", "BADFN", ":EMPTY"},
           "w78 thread prioritas high create gagal",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.threadRc.set({11});
               void* handle = f.thread[side](
                   reinterpret_cast<void*>(&rec_DummyThreadFn),
                   F.other, 1, "High", 0, 2);
               handleState(handle);
           });
    script(c,
           {"pthread_attr_setschedparam(TARENA+0x30,prio=50)->0"},
           {"BADPTR", "BADFN", ":EMPTY"},
           "w78 thread prioritas max",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.threadRc.set({0});
               void* handle = f.thread[side](
                   reinterpret_cast<void*>(&rec_DummyThreadFn),
                   F.other, 0, "Max", 0, 3);
               handleState(handle);
           });
    script(c,
           {"pthread_attr_setschedparam(TARENA+0x30,prio=7)->0"},
           {"BADPTR", "BADFN", ":EMPTY"},
           "w78 thread prioritas default param utuh",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.threadRc.set({0});
               void* handle = f.thread[side](
                   reinterpret_cast<void*>(&rec_DummyThreadFn),
                   F.other, 0, "Def", 0, 99);
               handleState(handle);
           });
    script(c,
           {"strncpy(TARENA+0xa0,\"ABCDEFGHIJKLMNOPQRSTUVWXYZ"
            "0123456789\",31)"},
           {"BADPTR", "BADFN", ":EMPTY"},
           "w78 thread nama panjang overflow",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.threadRc.set({0});
               void* handle = f.thread[side](
                   reinterpret_cast<void*>(&rec_DummyThreadFn),
                   F.other, 2,
                   "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789", 0, 1);
               handleState(handle);
           });
}

DT_TEST(wave78, w78_blockage,
        "_ZN13CCarGenerator16CheckForBlockageEi") {
    using namespace wave78;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_blockage)) return;
    auto run = [&](int side, int32_t model) {
        Fixture& F = g_fix[side];
        int32_t ret = f.blockage[side](F.generator, model) & 0xFF;
        out("ret=" + num(ret) + ",flags0D=" +
            hexBytes(F.generator + 0x0D, 1));
    };
    script(c,
           {"FindObjectsKindaColliding(pos=(10.0000,-5.0000,"
            "2.0000),radius=3.0000,dist2D=1,max=8,flags=01100)"
            "->count=0",
            "ret=0,flags0D=a0"},
           {"BADPTR", ":EMPTY"},
           "w78 blockage count nol",
           [&](int side) {
               g_pre.findCount = 0;
               run(side, 5);
           });
    script(c,
           {"radius=2.0000", "->count=-3", "ret=0,flags0D=a0"},
           {"BADPTR", ":EMPTY"},
           "w78 blockage colmodel null count negatif",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.modelInfos[0], 0x30, nullptr);
               g_pre.findCount = -3;
               run(side, 5);
           });
    script(c,
           {"->count=1", "ret=1,flags0D=a1"},
           {"BADPTR", ":EMPTY"},
           "w78 blockage terblokir entity pertama",
           [&](int side) {
               g_pre.findCount = 1;
               g_pre.findEntities = {0};
               run(side, 5);
           });
    script(c,
           {"->count=2", "ret=1,flags0D=a1"},
           {"BADPTR", ":EMPTY"},
           "w78 blockage jauh dilewati lalu terblokir",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<float>(F.entities[0], 0x10, -10.0f);
               g_pre.findCount = 2;
               g_pre.findEntities = {0, 1};
               run(side, 5);
           });
    script(c,
           {"->count=1", "ret=0,flags0D=a0"},
           {"BADPTR", ":EMPTY"},
           "w78 blockage batas high sama tidak terblokir",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<float>(F.entities[0], 0x10, 5.0f);
               g_pre.findCount = 1;
               g_pre.findEntities = {0};
               run(side, 5);
           });
    script(c,
           {"->count=1", "ret=1,flags0D=a1"},
           {"BADPTR", ":EMPTY"},
           "w78 blockage entity mat z",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<void*>(F.entities[0], 0x18, F.entityMats[0]);
               wr<float>(F.entityMats[0], 0x38, 2.0f);
               wr<float>(F.entities[0], 0x10, -10.0f);
               g_pre.findCount = 1;
               g_pre.findEntities = {0};
               run(side, 5);
           });
}

DT_TEST(wave78, w78_env_getpos,
        "_ZN19CAEAudioEnvironment27GetPositionRelativeToCameraEP7CVectorS1_") {
    using namespace wave78;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_getpos)) return;
    auto outState = [](Fixture& F) {
        out("out=(" + fnum(F.outVec[0]) + "," + fnum(F.outVec[1]) +
            "," + fnum(F.outVec[2]) + ")");
    };
    script(c,
           {"out=(777.0000,888.0000,999.0000)"},
           {"FindPlayerPed", "BADPTR", ":EMPTY"},
           "w78 getpos position null out utuh",
           [&](int side) {
               Fixture& F = g_fix[side];
               f.getpos[side](F.outVec, nullptr);
               outState(F);
           });
    script(c,
           {"out=(-8.0000,304.0000,484.0000)"},
           {"FindPlayerPed", "BADPTR", ":EMPTY"},
           "w78 getpos mode 15 listener minus dua up",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<int16_t>(F.camera, 0x178 + 0x0E, 15);
               f.getpos[side](F.outVec, F.posVec);
               outState(F);
           });
    script(c,
           {"FindPlayerPed(-1)->null",
            "out=(0.0000,150.0000,240.0000)"},
           {"BADPTR", ":EMPTY"},
           "w78 getpos mode lain player null faktor nol",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.playerPick = 0;
               f.getpos[side](F.outVec, F.posVec);
               outState(F);
           });
    script(c,
           {"FindPlayerPed(-1)->PED",
            "out=(2.0000,111.5000,179.0000)"},
           {"BADPTR", ":EMPTY"},
           "w78 getpos player jauh clamp atas",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.playerPick = 1;
               f.getpos[side](F.outVec, F.posVec);
               outState(F);
           });
    script(c,
           {"out=(1.0000,130.7500,209.5000)"},
           {"BADPTR", ":EMPTY"},
           "w78 getpos player dekat clamp tengah",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.playerPick = 1;
               wr<float>(F.ped, 0x08, 100.75f);
               wr<float>(F.ped, 0x0C, 200.0f);
               f.getpos[side](F.outVec, F.posVec);
               outState(F);
           });
    script(c,
           {"out=(0.0000,150.0000,240.0000)"},
           {"BADPTR", ":EMPTY"},
           "w78 getpos player sangat dekat clamp bawah",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.playerPick = 1;
               wr<float>(F.ped, 0x08, 100.25f);
               wr<float>(F.ped, 0x0C, 200.0f);
               f.getpos[side](F.outVec, F.posVec);
               outState(F);
           });
    script(c,
           {"out=(2.0000,111.5000,179.0000)"},
           {"BADPTR", ":EMPTY"},
           "w78 getpos player NaN faktor setengah mode negatif",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.playerPick = 1;
               wr<int16_t>(F.camera, 0x178 + 0x0E, -1);
               wr<float>(F.ped, 0x08,
                         std::numeric_limits<float>::quiet_NaN());
               f.getpos[side](F.outVec, F.posVec);
               outState(F);
           });
    script(c,
           {"out=(-8.0000,304.0000,484.0000)"},
           {"FindPlayerPed", "BADPTR", ":EMPTY"},
           "w78 getpos ActiveCam dua mode enam belas mat kamera",
           [&](int side) {
               Fixture& F = g_fix[side];
               wr<uint8_t>(F.camera, 0x5F, 2);
               wr<int16_t>(F.camera, 0x178 + 2 * 0x228 + 0x0E, 16);
               wr<void*>(F.camera, 0x18, F.cameraMat);
               wr<float>(F.cameraMat, 0x30, 100.0f);
               wr<float>(F.cameraMat, 0x34, 200.0f);
               wr<float>(F.cameraMat, 0x38, 30.0f);
               wr<float>(F.camera, 0x08, -999.0f);
               f.getpos[side](F.outVec, F.posVec);
               outState(F);
           });
    script(c,
           {"out=(0.0000,150.0000,240.0000)"},
           {"BADPTR", ":EMPTY"},
           "w78 getpos out alias position player mat",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.playerPick = 1;
               wr<void*>(F.ped, 0x18, F.pedMat);
               wr<float>(F.pedMat, 0x30, 100.0f);
               wr<float>(F.pedMat, 0x34, 200.0f);
               wr<float>(F.pedMat, 0x38, 30.0f);
               f.getpos[side](F.posVec, F.posVec);
               out("out=(" + fnum(F.posVec[0]) + "," +
                   fnum(F.posVec[1]) + "," + fnum(F.posVec[2]) +
                   ")");
           });
}

DT_TEST(wave78, w78_nv_dds_ex,
        "_Z24NvCreateTextureFromDDSExPKchhPiS1_PhS2_") {
    using namespace wave78;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_nvdds)) return;
    auto outState = [](Fixture& F, uint32_t ret) {
        out("ret=" + unum(ret) + ",outW=" + num(F.outW) +
            ",outH=" + num(F.outH) +
            ",outAlpha=" + unum(F.outAlpha) +
            ",outCube=" + unum(F.outCube));
    };
    script(c,
           {"glGetError()->0",
            "NVHHDDSLoad(\"tex.dds\",1)->null", "ret=0,outW=-11"},
           {"glGenTextures", "operator delete", "BADPTR",
             ":EMPTY"},
           "w78 nvdds load null flip nonzero",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.glError.set({0});
               g_pre.loadPick = 0;
               uint32_t ret = f.nvdds[side]("tex.dds", 2, 1,
                                            &F.outW, &F.outH,
                                            &F.outAlpha,
                                            &F.outCube);
               outState(F, ret);
           });
    script(c,
           {"NVHHDDSLoad(\"a.dds\",0)->IMAGE",
            "glGenTextures(1)->4242", "glBindTexture(3553,4242)",
            "glCompressedTexImage2D(3553,0,33776,64,32,0,1000,"
            "IMGDATA)",
            "operator delete[](DATABLOCK)",
            "operator delete(IMAGE)",
            "ret=4242,outW=64,outH=32,outAlpha=1,outCube=0"},
           {"NVLogError", "BADPTR", ":EMPTY"},
           "w78 nvdds sukses 2d compressed",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedImage(side, 64, 32, 1, 1, 0, 33776, 5);
               g_pre.glError.set({0, 0});
               g_pre.texId.set({4242});
               uint32_t ret = f.nvdds[side]("a.dds", 0, 0,
                                            &F.outW, &F.outH,
                                            &F.outAlpha,
                                            &F.outCube);
               outState(F, ret);
           });
    script(c,
           {"glBindTexture(34067,77)",
            "NVLogError(\"NvCreateTextureFromDDSEx error\",\"\")",
            "ret=77,outW=-11,outH=-22,outAlpha=238,outCube=1"},
           {"operator delete[]", "BADPTR", ":EMPTY"},
           "w78 nvdds cube error log datablock null out null",
           [&](int side) {
               Fixture& F = g_fix[side];
               seedImage(side, 16, 16, 0, 1, 3, 6408, 0);
               wr<void*>(F.image, 0x28, nullptr);
               g_pre.glError.set({0, 1280});
               g_pre.texId.set({77});
               uint32_t ret = f.nvdds[side]("cube.dds", 1, 1,
                                            nullptr, nullptr,
                                            nullptr, &F.outCube);
               outState(F, ret);
           });
}

DT_TEST(wave78, w78_create_pipe,
        "_ZN24CCustomCarEnvMapPipeline10CreatePipeEv") {
    using namespace wave78;
    Sides s; Fns f;
    if (!setup(c, s, f, kM_createpipe)) return;
    auto poolState = [](const char* label, void* pool) {
        if (!pool || pool == (void*)g_fix[g_side].other) {
            out(std::string(label) + "=" + tagPtr(pool));
            return;
        }
        const unsigned char* p =
            static_cast<const unsigned char*>(pool);
        const unsigned char* flags = rd<unsigned char*>(p, 0x08);
        int32_t size = rd<int32_t>(p, 0x10);
        out(std::string(label) + "(" + tagPtr(pool) +
            ",objects=" + tagPtr(rd<void*>(p, 0x00)) +
            ",flags=" + tagPtr(flags) + ",size=" + num(size) +
            ",freeIndex=" + num(rd<int32_t>(p, 0x14)) +
            ",owns=" + unum(rd<uint8_t>(p, 0x18)) +
            ",deal=" + unum(rd<uint8_t>(p, 0x19)) +
            ",flagHead=" + hexBytes(flags, 8) +
            ",flagHash=" + hashBytes(flags, (size_t)size) + ")");
    };
    auto globalsState = [&](Fixture& F) {
        out("globals(objPipe=" + tagPtr(F.objPipePtr) + ")");
        poolState("envPool", F.envPoolPtr);
        poolState("atmPool", F.atmPoolPtr);
        poolState("specPool", F.specPoolPtr);
    };
    script(c,
           {"CreateCustomOpenGLObjPipe()->null", "ret=0",
            "globals(objPipe=null)", "envPool=OTHER",
            "atmPool=OTHER", "specPool=OTHER"},
           {"operator new", "BADPTR", ":EMPTY"},
           "w78 createpipe pipeline null tanpa alokasi",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.pipePick = 0;
               int32_t ret = f.createpipe[side]();
               out("ret=" + num(ret));
               globalsState(F);
           });
    script(c,
           {"CreateCustomOpenGLObjPipe()->OTHER",
            "operator new(32)->PARENA",
            "operator new[](65536)->PARENA+0x20",
            "operator new[](4096)->PARENA+0x10020",
            "operator new(32)->PARENA+0x11020",
            "operator new[](12288)->PARENA+0x11040",
            "operator new[](1024)->PARENA+0x14040",
            "operator new(32)->PARENA+0x14440",
            "operator new[](65536)->PARENA+0x14460",
            "operator new[](4096)->PARENA+0x24460",
            "ret=1", "globals(objPipe=OTHER)",
            "envPool(PARENA,objects=PARENA+0x20,"
            "flags=PARENA+0x10020,size=4096,freeIndex=-1,owns=1,"
            "deal=60,flagHead=80bc808080808080",
            "atmPool(PARENA+0x11020,objects=PARENA+0x11040,"
            "flags=PARENA+0x14040,size=1024,freeIndex=-1,owns=1,"
            "deal=60,flagHead=80bc808080808080",
            "specPool(PARENA+0x14440,objects=PARENA+0x14460,"
            "flags=PARENA+0x24460,size=4096,freeIndex=-1,owns=1,"
            "deal=60,flagHead=80bc808080808080"},
           {"BADPTR", ":EMPTY"},
           "w78 createpipe sukses tiga pool",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.pipePick = 1;
               int32_t ret = f.createpipe[side]();
               out("ret=" + num(ret));
               globalsState(F);
           });
    script(c,
           {"ret1=1", "ret2=1", "globals(objPipe=OTHER)"},
           {"BADPTR", ":EMPTY"},
           "w78 createpipe panggilan kedua menimpa global",
           [&](int side) {
               Fixture& F = g_fix[side];
               g_pre.pipePick = 1;
               int32_t ret1 = f.createpipe[side]();
               out("ret1=" + num(ret1));
               int32_t ret2 = f.createpipe[side]();
               out("ret2=" + num(ret2));
               globalsState(F);
           });
}
